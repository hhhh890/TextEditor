#include "command/HistoryManager.h"
#include "command/XmlEditCommand.h"
#include "xml/XmlEditor.h"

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

void testXmlCommandsAndRoundTrip() {
    XmlEditor editor;
    std::istringstream input(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<store id=\"root\"><book id=\"b1\">Old</book></store>"
    );
    editor.load(input);
    require(!editor.isModified(), "Loading must clear the modified state.");

    HistoryManager history;
    history.executeCommand(std::make_unique<XmlEditCommand>(
        editor,
        [](IXmlEditor& xml) {
            xml.appendChild("book", "b2", "root", "New");
        }
    ));
    require(
        serialize(editor).find("id=\"b2\"") != std::string::npos,
        "Appending a child should add it to the serialized tree."
    );

    require(history.undo(), "The XML append command should be undoable.");
    require(
        serialize(editor).find("id=\"b2\"") == std::string::npos,
        "Undo should restore the document before the command."
    );
    require(history.redo(), "The XML append command should be redoable.");

    editor.editId("b1", "book001");
    editor.editText("book001", "A & <B>");
    const std::string serialized = serialize(editor);
    require(
        serialized.find("A &amp; &lt;B&gt;") != std::string::npos,
        "Text content should be XML-escaped when serialized."
    );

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
    testXmlCommandsAndRoundTrip();
    testRejectsDuplicateIds();
    return 0;
}
