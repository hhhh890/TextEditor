
#ifndef REPLACE_COMMAND_H
#define REPLACE_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>

class ReplaceCommand : public ICommand {
private:
    ITextEditor& editor;

    int line;
    int column;
    int length;
    int replaceLength;
    std::string oldText;
    std::string newText;

public:
    ReplaceCommand(
        ITextEditor& editor,
        int line,
        int column,
        int length,
        const std::string& text
    );

    void execute() override;
    void undo() override;
};

#endif
