

#ifndef DELETE_COMMAND_H
#define DELETE_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>
#include <stdexcept>

class DeleteCommand : public ICommand {
private:
    ITextEditor& editor;

    int line;
    int column;
    int length;

    std::string text;

public:
    DeleteCommand(
        ITextEditor& editor,
        int line,
        int column,
        int length
    );

    void execute() override;
    void undo() override;
};

#endif
