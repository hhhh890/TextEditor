#include "command/DeleteCommand.h"
#include "command/HistoryManager.h"
#include "command/InsertCommand.h"
#include "core/TextEditor.h"
#include "decorator/ReadOnlyEditorDecorator.h"

#include <cstdio>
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

template <typename Fn>
bool rejected(Fn&& fn) {
    try {
        fn();
    }
    catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

std::unique_ptr<ITextEditor> loadReadOnly(const std::string& content) {
    std::unique_ptr<ITextEditor> inner = std::make_unique<TextEditor>();
    std::istringstream input(content);
    inner->load(input);

    return std::make_unique<ReadOnlyEditorDecorator>(std::move(inner));
}

void testEditorOwnsItsModifiedState() {
    TextEditor editor;
    require(!editor.isModified(), "A fresh editor must start clean.");
    require(!editor.isReadOnly(), "A plain text editor is writable.");

    editor.append("hello");
    require(editor.isModified(), "Appending must mark the document modified.");

    editor.markSaved();
    require(!editor.isModified(), "markSaved must clear the modified flag.");

    editor.insert(1, 1, "x");
    require(
        editor.isModified(),
        "Inserting must mark the document modified again."
    );

    std::istringstream reload("a\nb\n");
    editor.load(reload);
    require(!editor.isModified(), "Loading a document must start clean.");
}

void testReadOnlyRejectsEveryMutation() {
    auto editor = loadReadOnly("first\nsecond\n");

    require(
        editor->isReadOnly(),
        "The decorator must report itself as read-only."
    );
    require(
        rejected([&] { editor->append("third"); }),
        "append must be rejected in read-only mode."
    );
    require(
        rejected([&] { editor->removeLastLine(); }),
        "removeLastLine must be rejected in read-only mode."
    );
    require(
        rejected([&] { editor->insert(1, 1, "x"); }),
        "insert must be rejected in read-only mode."
    );
    require(
        rejected([&] { editor->remove(1, 1, 1); }),
        "remove must be rejected in read-only mode."
    );
    require(
        rejected([&] { editor->replace(1, 1, 1, "x"); }),
        "replace must be rejected in read-only mode."
    );
}

void testReadOnlyRejectsSaving() {
    auto editor = loadReadOnly("payload\n");

    std::ostringstream output;
    require(
        rejected([&] { editor->save(output); }),
        "save must be rejected in read-only mode."
    );
    require(
        output.str().empty(),
        "A rejected save must not write anything."
    );
}

void testReadOnlyStillReads() {
    auto editor = loadReadOnly("first\nsecond\n");

    require(
        editor->getLines().size() == 2,
        "Reads must pass through the decorator."
    );
    require(
        editor->getLines()[1] == "second",
        "Line content must be preserved through the decorator."
    );

    std::ostringstream displayed;
    editor->display(displayed);
    require(
        displayed.str().find("second") != std::string::npos,
        "display must still work in read-only mode."
    );
    require(
        !editor->isModified(),
        "A freshly loaded read-only editor must be clean."
    );
}

void testDecoratorStaysTransparentThroughTheInterface() {
    std::unique_ptr<IEditor> editor = std::make_unique<ReadOnlyEditorDecorator>(
        std::make_unique<TextEditor>()
    );

    // load() initialises the buffer, so it must stay allowed.
    std::istringstream input("payload\n");
    editor->load(input);
    require(
        !editor->isModified(),
        "Loading through the decorator must leave the document clean."
    );

    auto* text = dynamic_cast<ITextEditor*>(editor.get());
    require(
        text != nullptr,
        "The decorator must remain usable as an ITextEditor."
    );
    require(
        text->getLines().size() == 1 && text->getLines()[0] == "payload",
        "Clients holding the base interface must see the real content."
    );
}

void testEraseRangeCrossesLines() {
    TextEditor editor;
    std::istringstream input("ab\ncd\n");
    editor.load(input);

    const std::string removed = editor.eraseRange(1, 2, 3);
    require(
        removed == "b\nc",
        "eraseRange must report exactly the removed bytes."
    );
    require(
        editor.lineCount() == 1,
        "Consuming one line break must merge two lines into one."
    );
    require(
        editor.line(0) == "ad",
        "The remaining text of both lines must be joined."
    );
}

void testInsertCommandUndoSurvivesLineSplit() {
    TextEditor editor;
    std::istringstream input("AB\n");
    editor.load(input);

    HistoryManager history;
    history.executeCommand(
        std::make_unique<InsertCommand>(editor, 1, 2, "\nZ")
    );
    require(
        editor.lineCount() == 2,
        "Inserting a line break must split the line."
    );
    require(editor.line(0) == "A", "The first half must stay on line 1.");
    require(editor.line(1) == "ZB", "The tail must move to line 2.");

    require(history.undo(), "An insert that split a line must be undoable.");
    require(editor.lineCount() == 1, "Undo must rejoin the split line.");
    require(editor.line(0) == "AB", "Undo must restore the original text.");
    require(
        !editor.isModified(),
        "Undoing back to the saved state must clear the modified flag."
    );
}

void testDeleteCommandUndoRestoresAcrossLines() {
    TextEditor editor;
    std::istringstream input("hello\nworld\n");
    editor.load(input);

    HistoryManager history;
    history.executeCommand(
        std::make_unique<DeleteCommand>(editor, 1, 4, 4)
    );
    require(
        editor.lineCount() == 1,
        "A delete spanning a line break must merge the lines."
    );
    require(
        editor.line(0) == "helorld",
        "Only the requested bytes may disappear."
    );

    require(history.undo(), "A cross-line delete must be undoable.");
    require(editor.lineCount() == 2, "Undo must restore the line break.");
    require(
        editor.line(0) == "hello" && editor.line(1) == "world",
        "Undo must restore both lines exactly."
    );
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };

    const TestCase cases[] = {
        {"editor owns its modified state", testEditorOwnsItsModifiedState},
        {"read-only rejects mutations", testReadOnlyRejectsEveryMutation},
        {"read-only rejects saving", testReadOnlyRejectsSaving},
        {"read-only still reads", testReadOnlyStillReads},
        {"decorator stays transparent", testDecoratorStaysTransparentThroughTheInterface},
        {"eraseRange crosses lines", testEraseRangeCrossesLines},
        {"insert undo survives line split", testInsertCommandUndoSurvivesLineSplit},
        {"delete undo restores across lines", testDeleteCommandUndoRestoresAcrossLines},
    };

    for (const TestCase& test : cases) {
        try {
            test.run();
            std::printf("ok    %s\n", test.name);
        }
        catch (const std::exception& error) {
            std::printf("FAIL  %s: %s\n", test.name, error.what());
            return 1;
        }
    }

    std::printf("%d tests passed\n", static_cast<int>(sizeof(cases) / sizeof(cases[0])));
    return 0;
}
