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
    wasModified = editor.isModified();
    editor.insert(line, column, text);
}

void InsertCommand::undo() {
    if (text.empty()) {
        return;
    }

    // Erasing by byte count across lines removes exactly what was inserted.
    // A within-line remove() would throw as soon as the insert split a line.
    editor.eraseRange(line, column, static_cast<int>(text.size()));

    if (wasModified) {
        editor.markModified();
    }
    else {
        editor.markSaved();
    }
}
