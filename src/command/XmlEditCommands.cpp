#include "command/XmlEditCommands.h"

#include <utility>

namespace {

// Undo restores the modified flag observed before execute(), so undoing every
// edit returns the document to a clean state.
void restoreModifiedFlag(IXmlEditor& editor, bool wasModified) {
    if (wasModified) {
        editor.markModified();
    }
    else {
        editor.markSaved();
    }
}

} // namespace

XmlInsertBeforeCommand::XmlInsertBeforeCommand(
    IXmlEditor& editor,
    std::string tagName,
    std::string newId,
    std::string targetId,
    std::string text
) : editor(editor),
    tagName(std::move(tagName)),
    newId(std::move(newId)),
    targetId(std::move(targetId)),
    text(std::move(text)) {
}

void XmlInsertBeforeCommand::execute() {
    wasModified = editor.isModified();
    editor.insertBefore(tagName, newId, targetId, text);
}

void XmlInsertBeforeCommand::undo() {
    // The node this command created is the whole inverse: drop it again.
    editor.detachElement(newId);
    restoreModifiedFlag(editor, wasModified);
}

XmlAppendChildCommand::XmlAppendChildCommand(
    IXmlEditor& editor,
    std::string tagName,
    std::string newId,
    std::string parentId,
    std::string text
) : editor(editor),
    tagName(std::move(tagName)),
    newId(std::move(newId)),
    parentId(std::move(parentId)),
    text(std::move(text)) {
}

void XmlAppendChildCommand::execute() {
    wasModified = editor.isModified();
    editor.appendChild(tagName, newId, parentId, text);
}

void XmlAppendChildCommand::undo() {
    editor.detachElement(newId);
    restoreModifiedFlag(editor, wasModified);
}

XmlEditIdCommand::XmlEditIdCommand(
    IXmlEditor& editor,
    std::string oldId,
    std::string newId
) : editor(editor),
    oldId(std::move(oldId)),
    newId(std::move(newId)) {
}

void XmlEditIdCommand::execute() {
    wasModified = editor.isModified();
    editor.editId(oldId, newId);
}

void XmlEditIdCommand::undo() {
    editor.editId(newId, oldId);
    restoreModifiedFlag(editor, wasModified);
}

XmlEditTextCommand::XmlEditTextCommand(
    IXmlEditor& editor,
    std::string elementId,
    std::string newText
) : editor(editor),
    elementId(std::move(elementId)),
    newText(std::move(newText)) {
}

void XmlEditTextCommand::execute() {
    wasModified = editor.isModified();
    // Only this element's text is captured, not the document.
    oldText = editor.textOf(elementId);
    editor.editText(elementId, newText);
}

void XmlEditTextCommand::undo() {
    editor.editText(elementId, oldText);
    restoreModifiedFlag(editor, wasModified);
}

XmlDeleteCommand::XmlDeleteCommand(IXmlEditor& editor, std::string elementId)
    : editor(editor), elementId(std::move(elementId)) {
}

void XmlDeleteCommand::execute() {
    wasModified = editor.isModified();
    // Detaching returns the subtree plus where it sat, which is exactly the
    // inverse data a deletion needs.
    removed = editor.detachElement(elementId);
}

void XmlDeleteCommand::undo() {
    editor.reattach(removed);
    restoreModifiedFlag(editor, wasModified);
}
