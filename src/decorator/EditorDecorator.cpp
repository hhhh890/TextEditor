
#include "decorator/EditorDecorator.h"

#include <utility>

EditorDecorator::EditorDecorator(
    std::unique_ptr<ITextEditor> editor
) : editor(std::move(editor)) {
}

void EditorDecorator::load(std::istream& input) {
    // The wrapped editor decides the resulting modified state; a forwarding
    // layer must not impose policy of its own.
    editor->load(input);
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

std::string EditorDecorator::eraseRange(int line, int column, int length) {
    return editor->eraseRange(line, column, length);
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

bool EditorDecorator::isReadOnly() const {
    return editor->isReadOnly();
}

const std::vector<std::string>& EditorDecorator::getLines() const {
    return editor->getLines();
}

std::size_t EditorDecorator::lineCount() const {
    return editor->lineCount();
}

std::string_view EditorDecorator::line(std::size_t index) const {
    return editor->line(index);
}