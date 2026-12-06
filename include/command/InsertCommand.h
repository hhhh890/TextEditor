#ifndef INSERT_COMMAND_H
#define INSERT_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>

// Inserts text at (line, column). The text may contain line breaks; undo erases
// exactly the bytes that were inserted, crossing lines when necessary.
class InsertCommand : public ICommand {
private:
    ITextEditor& editor;

    int line;
    int column;

    std::string text;

    bool wasModified = false;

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
