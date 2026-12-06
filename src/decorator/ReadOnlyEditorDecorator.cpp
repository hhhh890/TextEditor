#include "decorator/ReadOnlyEditorDecorator.h"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace {

[[noreturn]] void reject() {
    throw std::runtime_error(
        "This editor is opened read-only; the document cannot be changed."
    );
}

} // namespace

ReadOnlyEditorDecorator::ReadOnlyEditorDecorator(
    std::unique_ptr<ITextEditor> editor
) : EditorDecorator(std::move(editor)) {
}

void ReadOnlyEditorDecorator::save(std::ostream&) const {
    reject();
}

void ReadOnlyEditorDecorator::append(const std::string&) {
    reject();
}

void ReadOnlyEditorDecorator::removeLastLine() {
    reject();
}

void ReadOnlyEditorDecorator::insert(int, int, const std::string&) {
    reject();
}

void ReadOnlyEditorDecorator::remove(int, int, int) {
    reject();
}

void ReadOnlyEditorDecorator::replace(int, int, int, const std::string&) {
    reject();
}

std::string ReadOnlyEditorDecorator::eraseRange(int, int, int) {
    reject();
}

bool ReadOnlyEditorDecorator::isReadOnly() const {
    return true;
}
