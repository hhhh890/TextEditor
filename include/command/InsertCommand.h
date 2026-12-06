
#ifndef INSERT_COMMAND_H
#define INSERT_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>

class InsertCommand : public ICommand {
private:
    ITextEditor& editor;

    int line;
    int column;

    std::string text;

public:
    InsertCommand(
        ITextEditor& editor,
        int line,
        int column,
        const std::string& text
    );

    void execute() override;
    void undo() override;
};

#endif
