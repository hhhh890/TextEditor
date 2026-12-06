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
        // Range checks live in eraseRange(): it is the only place that knows
        // how line breaks count towards the length.
        if (length < 0) {
            throw std::invalid_argument("删除长度不能为负数");
        }
    }

void DeleteCommand::execute() {
    wasModified = editor.isModified();
    text = editor.eraseRange(line, column, length);
}

void DeleteCommand::undo() {
    editor.insert(line, column, text);

    if (wasModified) {
        editor.markModified();
    }
    else {
        editor.markSaved();
    }
}
