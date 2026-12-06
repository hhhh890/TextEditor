#ifndef DELETE_COMMAND_H
#define DELETE_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>
#include <stdexcept>

// Deletes `length` bytes at (line, column), crossing line breaks. The removed
// text is captured at execute time and is the command's inverse data.
class DeleteCommand : public ICommand {
private:
    ITextEditor& editor;

    int line;
    int column;
    int length;

    std::string text;

    bool wasModified = false;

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
