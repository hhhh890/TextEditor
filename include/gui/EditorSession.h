#ifndef GUI_EDITOR_SESSION_H
#define GUI_EDITOR_SESSION_H

#include <cstddef>
#include <string>

class ITextEditor;
class Workspace;

namespace gui {

// Caret position: 0-based line, byte offset inside that line. The offset always
// sits on a UTF-8 code point boundary because every movement snaps to one.
struct CaretPosition {
    std::size_t line = 0;
    std::size_t column = 0;
};

// Owns the caret and turns editing actions into ICommand objects, so the GUI
// changes the document through exactly the same undoable path as the CLI.
//
// The editing operations below do not touch ImGui, which keeps them unit
// testable; handleInput() (defined in EditorSessionInput.cpp) is the only part
// that reads the keyboard.
class EditorSession {
public:
    EditorSession(Workspace& workspace, ITextEditor& editor);

    // Consume this frame's keyboard input and dispatch to the operations below.
    void handleInput(bool acceptInput);

    void moveLeft();
    void moveRight();
    void moveUp();
    void moveDown();
    void movePage(int pages);
    void moveHome();
    void moveEnd();

    void insertText(const std::string& utf8);
    void backspace();
    void deleteForward();

    void undo();
    void redo();
    void save();

    // Used when the user clicks inside the text area.
    void moveCaretTo(std::size_t line, std::size_t byteColumn);

    const CaretPosition& caret() const;

    // 1-based caret column measured in code points, for the status bar.
    std::size_t caretColumnInCodePoints() const;

    const std::string& statusMessage() const;

private:
    bool rejectIfReadOnly();
    void moveByCodePoint(int direction);
    void moveByLines(int delta);
    void moveToLineEdge(bool toStart);
    void snapColumn();

    Workspace& workspace_;
    ITextEditor& editor_;
    CaretPosition caret_;
    std::string statusMessage_;
};

} // namespace gui

#endif
