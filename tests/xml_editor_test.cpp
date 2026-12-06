#include "command/HistoryManager.h"
#include "command/XmlEditCommands.h"
#include "xml/XmlEditor.h"

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::string serialize(const IEditor& editor) {
    std::ostringstream output;
    editor.save(output);
    return output.str();
}

XmlEditor loadStore() {
    XmlEditor editor;
    std::istringstream input(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<store id=\"root\"><book id=\"b1\">Old</book></store>"
    );
    editor.load(input);
    return editor;
}

void testAppendChildUndoRedo() {
    XmlEditor editor = loadStore();
    require(!editor.isModified(), "Loading must clear the modified state.");

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlAppendChildCommand>(
        editor, "book", "b2", "root", "New"
    ));
    require(
        serialize(editor).find("id=\"b2\"") != std::string::npos,
        "Appending a child should add it to the serialized tree."
    );
    require(
        editor.isModified(),
        "Executing a command should mark the document modified."
    );

    require(history.undo(), "The append command should be undoable.");
    require(
        serialize(editor).find("id=\"b2\"") == std::string::npos,
        "Undo should drop the node the command appended."
    );
    require(
        !editor.isModified(),
        "Undoing back to the saved state should clear the modified flag."
    );

    require(history.redo(), "The append command should be redoable.");
    require(
        serialize(editor).find("id=\"b2\"") != std::string::npos,
        "Redo should append the node again."
    );
}

void testInsertBeforeUndo() {
    XmlEditor editor = loadStore();
    const std::string original = serialize(editor);

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlInsertBeforeCommand>(
        editor, "note", "n1", "b1", "Before"
    ));
    const std::string afterInsert = serialize(editor);
    require(
        afterInsert.find("id=\"n1\"") < afterInsert.find("id=\"b1\""),
        "insert-before should place the new sibling before the target."
    );

    require(history.undo(), "The insert-before command should be undoable.");
    require(
        serialize(editor) == original,
        "Undo should restore the document to its exact previous form."
    );
}

void testEditTextUndo() {
    XmlEditor editor = loadStore();

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlEditTextCommand>(
        editor, "b1", "A & <B>"
    ));
    require(
        serialize(editor).find("A &amp; &lt;B&gt;") != std::string::npos,
        "Text content should be XML-escaped when serialized."
    );

    require(history.undo(), "The edit-text command should be undoable.");
    require(
        serialize(editor).find(">Old<") != std::string::npos,
        "Undo should restore the text captured before the edit."
    );

    require(history.redo(), "The edit-text command should be redoable.");
    require(
        serialize(editor).find("A &amp; &lt;B&gt;") != std::string::npos,
        "Redo should reapply the new text."
    );
}

void testEditIdUndo() {
    XmlEditor editor = loadStore();
    const std::string original = serialize(editor);

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlEditIdCommand>(
        editor, "b1", "book001"
    ));
    require(
        serialize(editor).find("id=\"book001\"") != std::string::npos,
        "Editing an id should update the serialized attribute."
    );
    require(
        serialize(editor).find("id=\"b1\"") == std::string::npos,
        "The previous id must no longer appear."
    );

    require(history.undo(), "The edit-id command should be undoable.");
    require(
        serialize(editor) == original,
        "Undo should restore the previous id exactly."
    );
}

void testDeleteRestoresSubtreeInPlace() {
    XmlEditor editor;
    std::istringstream input(
        "<root id=\"root\"><a id=\"a\"></a>"
        "<b id=\"b\"><c id=\"c\">Inner</c></b>"
        "<d id=\"d\"></d></root>"
    );
    editor.load(input);
    const std::string original = serialize(editor);

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlDeleteCommand>(editor, "b"));
    require(
        serialize(editor).find("id=\"c\"") == std::string::npos,
        "Deleting an element should remove its whole subtree."
    );
    require(
        serialize(editor).find("id=\"a\"") != std::string::npos,
        "Deleting an element must not touch its siblings."
    );

    require(history.undo(), "The delete command should be undoable.");
    require(
        serialize(editor) == original,
        "Undo should restore the deleted subtree at its original position."
    );
    require(
        !editor.isModified(),
        "Undoing back to the saved state should clear the modified flag."
    );

    require(history.redo(), "The delete command should be redoable.");
    require(
        serialize(editor).find("id=\"c\"") == std::string::npos,
        "Redo should remove the subtree again."
    );
}

void testUndoStackAcrossMixedCommands() {
    XmlEditor editor = loadStore();
    const std::string original = serialize(editor);

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlAppendChildCommand>(
        editor, "note", "n1", "root", "N"
    ));
    history.executeCommand(std::make_unique<XmlEditTextCommand>(
        editor, "b1", "Changed"
    ));
    history.executeCommand(std::make_unique<XmlDeleteCommand>(editor, "n1"));
    require(
        serialize(editor) != original,
        "The mixed edit sequence must change the document."
    );

    while (history.canUndo()) {
        require(history.undo(), "Every mixed command must be undoable.");
    }
    require(
        serialize(editor) == original,
        "Undoing every command must restore the original document."
    );
    require(
        !editor.isModified(),
        "Undoing every command must clear the modified flag."
    );
}

void testXmlRoundTrip() {
    XmlEditor editor = loadStore();
    editor.editId("b1", "book001");
    editor.editText("book001", "A & <B>");
    const std::string serialized = serialize(editor);

    XmlEditor reloaded;
    std::istringstream roundTrip(serialized);
    reloaded.load(roundTrip);
    reloaded.insertBefore("note", "n1", "book001", "Before");
    const std::string afterInsertBefore = serialize(reloaded);
    require(
        afterInsertBefore.find("id=\"n1\"") <
            afterInsertBefore.find("id=\"book001\""),
        "insert-before should preserve sibling order."
    );

    reloaded.deleteElement("book001");
    require(
        serialize(reloaded).find("id=\"book001\"") == std::string::npos,
        "The reloaded ID index should locate and delete the renamed element."
    );
}

void testRejectsDuplicateIds() {
    XmlEditor editor;
    std::istringstream invalid(
        "<root id=\"same\"><child id=\"same\"></child></root>"
    );
    bool rejected = false;
    try {
        editor.load(invalid);
    }
    catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "Duplicate element IDs must be rejected.");
}

} // namespace

int main() {
    testAppendChildUndoRedo();
    testInsertBeforeUndo();
    testEditTextUndo();
    testEditIdUndo();
    testDeleteRestoresSubtreeInPlace();
    testUndoStackAcrossMixedCommands();
    testXmlRoundTrip();
    testRejectsDuplicateIds();
    return 0;
}
