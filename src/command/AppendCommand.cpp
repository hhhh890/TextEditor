
#include "command/AppendCommand.h"

#include <stdexcept>

AppendCommand::AppendCommand(
    ITextEditor& editor,
    const std::string& text
)
    : editor(editor), text(text) {
}

void AppendCommand::execute() {
    // 记录执行前的行数
    originalLineCount = editor.getLines().size();

    // 执行追加
    editor.append(text);
}

void AppendCommand::undo() {
    const auto& lines = editor.getLines();

    if (lines.size() != originalLineCount + 1) {
        throw std::runtime_error("无法撤销追加操作");
    }

    editor.removeLastLine();
}

