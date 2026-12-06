#include "gui/EditorSession.h"

#include "command/DeleteCommand.h"
#include "command/InsertCommand.h"
#include "core/ITextEditor.h"
#include "workspace/workspace.h"

#include <exception>
#include <memory>
#include <string_view>

namespace {

bool isContinuation(unsigned char value) {
    return (value & 0xC0) == 0x80;
}

std::size_t previousCodePointStart(std::string_view text, std::size_t column) {
    if (column == 0 || text.empty()) {
        return 0;
    }

    std::size_t index = column - 1;
    while (index > 0 &&
           isContinuation(static_cast<unsigned char>(text[index]))) {
        --index;
    }
    return index;
}

std::size_t nextCodePointStart(std::string_view text, std::size_t column) {
    if (column >= text.size()) {
        return text.size();
    }

    std::size_t index = column + 1;
    while (index < text.size() &&
           isContinuation(static_cast<unsigned char>(text[index]))) {
        ++index;
    }
    return index;
}

} // namespace

namespace gui {

EditorSession::EditorSession(Workspace& workspace, ITextEditor& editor)
    : workspace_(workspace), editor_(editor) {
}

const CaretPosition& EditorSession::caret() const {
    return caret_;
}

const std::string& EditorSession::statusMessage() const {
    return statusMessage_;
}

std::size_t EditorSession::caretColumnInCodePoints() const {
    if (editor_.lineCount() == 0) {
        return 1;
    }

    const std::string_view text = editor_.line(caret_.line);
    std::size_t count = 0;
    std::size_t index = 0;

    while (index < text.size() && index < caret_.column) {
        index = nextCodePointStart(text, index);
        ++count;
    }

    return count + 1;
}

void EditorSession::moveCaretTo(std::size_t line, std::size_t byteColumn) {
    caret_.line = line;
    caret_.column = byteColumn;
    snapColumn();
}

bool EditorSession::rejectIfReadOnly() {
    if (editor_.isReadOnly()) {
        statusMessage_ = "read-only: editing disabled";
        return true;
    }
    return false;
}

void EditorSession::snapColumn() {
    const std::size_t lineCount = editor_.lineCount();
    if (lineCount == 0) {
        caret_.line = 0;
        caret_.column = 0;
        return;
    }

    if (caret_.line >= lineCount) {
        caret_.line = lineCount - 1;
    }

    const std::string_view text = editor_.line(caret_.line);
    if (caret_.column > text.size()) {
        caret_.column = text.size();
    }

    // Snap down to a code point boundary: the column may come from a click or
    // from a previously longer line.
    while (caret_.column > 0 &&
           caret_.column < text.size() &&
           isContinuation(static_cast<unsigned char>(text[caret_.column]))) {
        --caret_.column;
    }
}

void EditorSession::moveByCodePoint(int direction) {
    if (editor_.lineCount() == 0) {
        return;
    }

    const std::string_view text = editor_.line(caret_.line);

    if (direction < 0) {
        if (caret_.column > 0) {
            caret_.column = previousCodePointStart(text, caret_.column);
        }
        else if (caret_.line > 0) {
            --caret_.line;
            caret_.column = editor_.line(caret_.line).size();
        }
    }
    else {
        if (caret_.column < text.size()) {
            caret_.column = nextCodePointStart(text, caret_.column);
        }
        else if (caret_.line + 1 < editor_.lineCount()) {
            ++caret_.line;
            caret_.column = 0;
        }
    }

    snapColumn();
}

void EditorSession::moveByLines(int delta) {
    const long long target = static_cast<long long>(caret_.line) + delta;

    if (target < 0) {
        caret_.line = 0;
    }
    else if (target >= static_cast<long long>(editor_.lineCount())) {
        caret_.line = editor_.lineCount() == 0
            ? 0
            : editor_.lineCount() - 1;
    }
    else {
        caret_.line = static_cast<std::size_t>(target);
    }

    snapColumn();
}

void EditorSession::moveToLineEdge(bool toStart) {
    if (editor_.lineCount() == 0) {
        return;
    }

    caret_.column = toStart ? 0 : editor_.line(caret_.line).size();
    snapColumn();
}

void EditorSession::moveLeft() {
    moveByCodePoint(-1);
}

void EditorSession::moveRight() {
    moveByCodePoint(1);
}

void EditorSession::moveUp() {
    moveByLines(-1);
}

void EditorSession::moveDown() {
    moveByLines(1);
}

void EditorSession::movePage(int pages) {
    moveByLines(pages * 10);
}

void EditorSession::moveHome() {
    moveToLineEdge(true);
}

void EditorSession::moveEnd() {
    moveToLineEdge(false);
}

void EditorSession::insertText(const std::string& utf8) {
    if (utf8.empty() || rejectIfReadOnly()) {
        return;
    }

    try {
        workspace_.executeActiveCommand(std::make_unique<InsertCommand>(
            editor_,
            static_cast<int>(caret_.line + 1),
            static_cast<int>(caret_.column + 1),
            utf8
        ));
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
        return;
    }

    statusMessage_.clear();

    std::size_t breaks = 0;
    std::size_t afterLastBreak = 0;
    for (std::size_t i = 0; i < utf8.size(); ++i) {
        if (utf8[i] == '\n') {
            ++breaks;
            afterLastBreak = i + 1;
        }
    }

    if (breaks == 0) {
        caret_.column += utf8.size();
    }
    else {
        caret_.line += breaks;
        caret_.column = utf8.size() - afterLastBreak;
    }

    snapColumn();
}

void EditorSession::backspace() {
    if (rejectIfReadOnly() || editor_.lineCount() == 0) {
        return;
    }

    const std::string_view text = editor_.line(caret_.line);

    try {
        if (caret_.column > 0) {
            const std::size_t start =
                previousCodePointStart(text, caret_.column);
            const std::size_t width = caret_.column - start;

            workspace_.executeActiveCommand(std::make_unique<DeleteCommand>(
                editor_,
                static_cast<int>(caret_.line + 1),
                static_cast<int>(start + 1),
                static_cast<int>(width)
            ));

            caret_.column = start;
        }
        else if (caret_.line > 0) {
            const std::size_t previousLength =
                editor_.line(caret_.line - 1).size();

            // One byte at the end of the previous line is its line break.
            workspace_.executeActiveCommand(std::make_unique<DeleteCommand>(
                editor_,
                static_cast<int>(caret_.line),
                static_cast<int>(previousLength + 1),
                1
            ));

            --caret_.line;
            caret_.column = previousLength;
        }
        else {
            return;
        }
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
        return;
    }

    statusMessage_.clear();
    snapColumn();
}

void EditorSession::deleteForward() {
    if (rejectIfReadOnly() || editor_.lineCount() == 0) {
        return;
    }

    const std::string_view text = editor_.line(caret_.line);

    try {
        if (caret_.column < text.size()) {
            const std::size_t end = nextCodePointStart(text, caret_.column);
            const std::size_t width = end - caret_.column;

            workspace_.executeActiveCommand(std::make_unique<DeleteCommand>(
                editor_,
                static_cast<int>(caret_.line + 1),
                static_cast<int>(caret_.column + 1),
                static_cast<int>(width)
            ));
        }
        else if (caret_.line + 1 < editor_.lineCount()) {
            workspace_.executeActiveCommand(std::make_unique<DeleteCommand>(
                editor_,
                static_cast<int>(caret_.line + 1),
                static_cast<int>(text.size() + 1),
                1
            ));
        }
        else {
            return;
        }
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
        return;
    }

    statusMessage_.clear();
    snapColumn();
}

void EditorSession::undo() {
    try {
        workspace_.undoActive();
        statusMessage_.clear();
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
    }

    snapColumn();
}

void EditorSession::redo() {
    try {
        workspace_.redoActive();
        statusMessage_.clear();
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
    }

    snapColumn();
}

void EditorSession::save() {
    try {
        workspace_.save(workspace_.getActiveFile());
        statusMessage_ = "saved";
    }
    catch (const std::exception& error) {
        statusMessage_ = error.what();
    }
}

} // namespace gui
