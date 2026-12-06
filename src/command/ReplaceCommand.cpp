
#include "command/ReplaceCommand.h"

#include <stdexcept>

ReplaceCommand::ReplaceCommand(
    ITextEditor& editor,
    int line,
    int column,
    int length,
    const std::string& text
)
    : editor(editor),
      line(line),
      column(column),
      length(length),
      newText(text) {

    if (line < 1 ||
        line > static_cast<int>(editor.getLines().size())) {
        throw std::out_of_range("行号越界");
    }

    const std::string& target = editor.getLines()[line - 1];

    // 暂时按字节保存原始文本
    oldText = target.substr(column - 1, length);
}

void ReplaceCommand::execute() {
    editor.replace(line, column, length, newText);
}

void ReplaceCommand::undo() {
    editor.replace(
        line,
        column,
        static_cast<int>(newText.size()),
        oldText
    );
}
