#ifndef XML_EDIT_COMMAND_H
#define XML_EDIT_COMMAND_H

#include "command/ICommand.h"
#include "xml/IXmlEditor.h"

#include <functional>
#include <string>

class XmlEditCommand : public ICommand {
private:
    IXmlEditor& editor;
    std::function<void(IXmlEditor&)> operation;
    std::string before;
    bool hasSnapshot = false;

public:
    XmlEditCommand(
        IXmlEditor& editor,
        std::function<void(IXmlEditor&)> operation
    );

    void execute() override;
    void undo() override;
};

#endif
