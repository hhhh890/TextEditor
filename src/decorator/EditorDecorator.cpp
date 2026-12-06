
#include "decorator/EditorDecorator.h"

#include <utility>

EditorDecorator::EditorDecorator(
    std::unique_ptr<ITextEditor> editor
) : editor(std::move(editor)) {
}

void EditorDecorator::load(std::istream& input) {
    editor->load(input);
    markSaved();
}

void EditorDecorator::save(std::ostream& output) const {
    editor->save(output);
}

void EditorDecorator::display(std::ostream& output) const {
    editor->display(output);
}

void EditorDecorator::append(const std::string& text) {
    editor->append(text);
}

void EditorDecorator::removeLastLine() {
    editor->removeLastLine();
}

void EditorDecorator::insert(
    int line,
    int column,
    const std::string& text
) {
    editor->insert(line, column, text);
}

void EditorDecorator::remove(
    int line,
    int column,
    int length
) {
    editor->remove(line, column, length);
}

void EditorDecorator::replace(
    int line,
    int column,
    int length,
    const std::string& text
) {
    editor->replace(line, column, length, text);
}

void EditorDecorator::show(int startLine, int endLine) const {
    editor->show(startLine, endLine);
}

bool EditorDecorator::isModified() const {
    return editor->isModified();
}

void EditorDecorator::markSaved() {
    editor->markSaved();
}

void EditorDecorator::markModified() {
    editor->markModified();
}

const std::vector<std::string>& EditorDecorator::getLines() const {
    return editor->getLines();
}