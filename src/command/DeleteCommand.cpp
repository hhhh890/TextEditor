#include "command/DeleteCommand.h"

DeleteCommand::DeleteCommand(
        ITextEditor& editor,
        int line,
        int column,
        int length
    )
    : editor(editor),
      line(line),
      column(column),
      length(length) {
        if (line < 1 ||
            line > static_cast<int>(editor.getLines().size())) {
            throw std::out_of_range("行号越界");
        }

        if (column < 1) {
            throw std::out_of_range("列号越界");
        }

        if (length < 0) {
            throw std::invalid_argument("删除长度不能为负数");
        }

        const std::string& target = editor.getLines()[line - 1];
        const std::size_t index = static_cast<std::size_t>(column - 1);
        const std::size_t count = static_cast<std::size_t>(length);

        if (index > target.size() || count > target.size() - index) {
            throw std::out_of_range("删除范围超出行尾");
        }

        // 暂时按字节保存被删除文本
        text = target.substr(index, count);
    }

void DeleteCommand::execute() {
    editor.remove(line, column, length);
}

void DeleteCommand::undo() {
    editor.insert(line, column, text);
}