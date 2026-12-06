
#include "decorator/ModifiedEditorDecorator.h"

#include <utility>

ModifiedEditorDecorator::ModifiedEditorDecorator(
    std::unique_ptr<ITextEditor> editor
) : EditorDecorator(std::move(editor)) {
}

void ModifiedEditorDecorator::append(
    const std::string& text
) {
    editor->append(text);
    modified = true;
}

void ModifiedEditorDecorator::removeLastLine() {
    editor->removeLastLine();
    modified = true;
}

void ModifiedEditorDecorator::insert(
    int line,
    int column,
    const std::string& text
) {
    editor->insert(line, column, text);

    if (!text.empty()) {
        modified = true;
    }
}

void ModifiedEditorDecorator::remove(
    int line,
    int column,
    int length
) {
    editor->remove(line, column, length);

    if (length > 0) {
        modified = true;
    }
}

void ModifiedEditorDecorator::replace(
    int line,
    int column,
    int length,
    const std::string& text
) {
    editor->replace(line, column, length, text);

    if (length > 0 || !text.empty()) {
        modified = true;
    }
}

bool ModifiedEditorDecorator::isModified() const {
    return modified;
}

void ModifiedEditorDecorator::markSaved() {
    modified = false;
    editor->markSaved();
}

void ModifiedEditorDecorator::markModified() {
    modified = true;
    editor->markModified();
}