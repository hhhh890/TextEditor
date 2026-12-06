
#ifndef APPEND_COMMAND_H
#define APPEND_COMMAND_H

#include "command/ICommand.h"
#include "core/ITextEditor.h"

#include <string>

class AppendCommand : public ICommand {
private:
    ITextEditor& editor;
    std::string text;

    // 记录执行前的行数
    std::size_t originalLineCount = 0;

public:
    AppendCommand(ITextEditor& editor, const std::string& text);

    void execute() override;
    void undo() override;
};

#endif
