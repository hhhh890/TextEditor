#include "core/TextEditor.h"
#include "decorator/ReadOnlyEditorDecorator.h"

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

} // namespace

int main() {
    testEditorOwnsItsModifiedState();
    testReadOnlyRejectsEveryMutation();
    testReadOnlyRejectsSaving();
    testReadOnlyStillReads();
    testDecoratorStaysTransparentThroughTheInterface();
    return 0;
}
