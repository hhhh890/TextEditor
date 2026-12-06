#include "command/XmlEditCommand.h"

#include <sstream>
#include <stdexcept>
#include <utility>

XmlEditCommand::XmlEditCommand(
    IXmlEditor& editor,
    std::function<void(IXmlEditor&)> operation
) : editor(editor), operation(std::move(operation)) {
    if (!this->operation) {
        throw std::invalid_argument("XML edit operation cannot be empty.");
    }
}

void XmlEditCommand::execute() {
    std::ostringstream snapshot;
    editor.save(snapshot);
    before = snapshot.str();
    hasSnapshot = true;

    operation(editor);
    editor.markModified();
}

void XmlEditCommand::undo() {
    if (!hasSnapshot) {
        throw std::logic_error("Cannot undo an XML command before execution.");
    }

    std::istringstream input(before);
    editor.load(input);
    editor.markModified();
}
