
#include "command/InsertCommand.h"

InsertCommand::InsertCommand(
    ITextEditor& editor,
    int line,
    int column,
    const std::string& text
)
    : editor(editor),
      line(line),
      column(column),
      text(text) {
}

void InsertCommand::execute() {
    editor.insert(line, column, text);
}

void InsertCommand::undo() {
    if (text.empty()) {
        return;
    }

    // 删除刚刚插入的文本
    editor.remove(
        line,
        column,
        static_cast<int>(text.size())
    );
}
