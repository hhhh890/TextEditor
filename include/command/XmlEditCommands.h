#ifndef XML_EDIT_COMMANDS_H
#define XML_EDIT_COMMANDS_H

#include "command/ICommand.h"
#include "xml/IXmlEditor.h"

#include <string>

// Each command records only the data required to invert itself. No command
// snapshots the document, so the cost of one undo step is proportional to the
// edit rather than to the size of the whole file.
//
// Every command also remembers the modified flag as it was before execution,
// so undoing back to the saved state clears it again instead of leaving the
// document permanently marked as unsaved.

class XmlInsertBeforeCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::string tagName;
    std::string newId;
    std::string targetId;
    std::string text;
    bool wasModified = false;

public:
    XmlInsertBeforeCommand(
        IXmlEditor& editor,
        std::string tagName,
        std::string newId,
        std::string targetId,
        std::string text
    );

    void execute() override;
    void undo() override;
};

class XmlAppendChildCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::string tagName;
    std::string newId;
    std::string parentId;
    std::string text;
    bool wasModified = false;

public:
    XmlAppendChildCommand(
        IXmlEditor& editor,
        std::string tagName,
        std::string newId,
        std::string parentId,
        std::string text
    );

    void execute() override;
    void undo() override;
};

class XmlEditIdCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::string oldId;
    std::string newId;
    bool wasModified = false;

public:
    XmlEditIdCommand(
        IXmlEditor& editor,
        std::string oldId,
        std::string newId
    );

    void execute() override;
    void undo() override;
};

class XmlEditTextCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::string elementId;
    std::string newText;
    std::string oldText;
    bool wasModified = false;

public:
    XmlEditTextCommand(
        IXmlEditor& editor,
        std::string elementId,
        std::string newText
    );

    void execute() override;
    void undo() override;
};

class XmlDeleteCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::string elementId;
    DetachedNode removed;
    bool wasModified = false;

public:
    XmlDeleteCommand(IXmlEditor& editor, std::string elementId);

    void execute() override;
    void undo() override;
};

#endif
