#include "gui/EditorSession.h"

#include "core/ITextEditor.h"
#include "workspace/workspace.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// A document backed by a real temporary file: Workspace owns file I/O, so the
// session is exercised against the same path the GUI uses.
class Fixture {
public:
    explicit Fixture(
        const std::string& content,
        AccessMode mode = AccessMode::ReadWrite
    ) : path_(temporaryPath()) {
        std::ofstream out(path_, std::ios::binary | std::ios::trunc);
        out << content;
        out.close();

        if (!out) {
            throw std::runtime_error("could not create the temporary document");
        }

        workspace_.load(path_.string(), mode);

        editor_ = dynamic_cast<ITextEditor*>(workspace_.getActiveEditor());
        if (editor_ == nullptr) {
            throw std::runtime_error("fixture is not a text editor");
        }
    }

    ~Fixture() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;

    Workspace& workspace() {
        return workspace_;
    }

    ITextEditor& editor() {
        return *editor_;
    }

private:
    // Written next to the test executable rather than in the OS temp directory,
    // because the test may run under a sandbox that only allows the workspace.
    static std::filesystem::path temporaryPath() {
        static int counter = 0;
        return std::filesystem::current_path() /
            ("texteditor_session_" + std::to_string(++counter) + ".txt");
    }

    std::filesystem::path path_;
    Workspace workspace_;
    ITextEditor* editor_ = nullptr;
};

void testTypingInsertsAtCaretAndUndoRemovesIt() {
    Fixture fixture("hello\nworld\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.insertText("AB");
    require(
        fixture.editor().line(0) == "ABhello",
        "typing must insert at the caret."
    );
    require(
        session.caret().column == 2,
        "the caret must follow the typed text."
    );
    require(
        fixture.editor().isModified(),
        "editing must mark the document modified."
    );

    session.undo();
    require(
        fixture.editor().line(0) == "hello",
        "undo must remove the typed text."
    );
    require(
        !fixture.editor().isModified(),
        "undoing back to the saved point must clear the modified flag."
    );
}

void testCaretStepsOverMultiByteCharacters() {
    Fixture fixture(u8"中文\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveRight();
    require(
        session.caret().column == 3,
        "one Chinese character is three bytes."
    );

    session.moveRight();
    require(
        session.caret().column == 6,
        "two characters advance six bytes."
    );
    require(
        session.caretColumnInCodePoints() == 3,
        "the reported column must count characters, not bytes."
    );
}

void testBackspaceRemovesWholeCharacter() {
    Fixture fixture(u8"中文\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveEnd();
    session.backspace();

    require(
        fixture.editor().line(0) == u8"中",
        "backspace must remove one code point, not one byte."
    );
    require(
        session.caret().column == 3,
        "the caret must land before the removed character."
    );
}

void testEnterSplitsLineAndUndoRejoins() {
    Fixture fixture("ab\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveRight();
    session.insertText("\n");

    require(
        fixture.editor().lineCount() == 2,
        "Enter must split the line."
    );
    require(
        fixture.editor().line(0) == "a" && fixture.editor().line(1) == "b",
        "the two halves must be correct."
    );
    require(
        session.caret().line == 1 && session.caret().column == 0,
        "the caret must move to the start of the new line."
    );

    session.undo();
    require(
        fixture.editor().lineCount() == 1,
        "undo must rejoin the line."
    );
    require(
        fixture.editor().line(0) == "ab",
        "undo must restore the original text."
    );
}

void testBackspaceAtLineStartJoinsLines() {
    Fixture fixture("ab\ncd\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveCaretTo(1, 0);
    session.backspace();

    require(
        fixture.editor().lineCount() == 1,
        "backspace at line start must join the two lines."
    );
    require(
        fixture.editor().line(0) == "abcd",
        "the joined text must be correct."
    );
    require(
        session.caret().line == 0 && session.caret().column == 2,
        "the caret must land at the join point."
    );

    session.undo();
    require(
        fixture.editor().lineCount() == 2,
        "undo must split the lines again."
    );
    require(
        fixture.editor().line(0) == "ab" && fixture.editor().line(1) == "cd",
        "undo must restore both lines."
    );
}

void testDeleteForwardAtLineEndJoinsLines() {
    Fixture fixture("ab\ncd\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveCaretTo(0, 2);
    session.deleteForward();

    require(
        fixture.editor().lineCount() == 1,
        "Delete at the end of a line must join it with the next line."
    );
    require(
        fixture.editor().line(0) == "abcd",
        "the joined text must be correct."
    );
}

void testVerticalMovementClampsColumn() {
    Fixture fixture("longest\nab\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.moveEnd();
    require(
        session.caret().column == 7,
        "End must reach the end of the first line."
    );

    session.moveDown();
    require(
        session.caret().line == 1,
        "Down must move to the next line."
    );
    require(
        session.caret().column == 2,
        "the column must clamp to the shorter line."
    );
}

void testReadOnlySessionRefusesEdits() {
    Fixture fixture("keep\n", AccessMode::ReadOnly);
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.insertText("x");
    session.backspace();
    session.deleteForward();

    require(
        fixture.editor().line(0) == "keep",
        "a read-only session must not change the document."
    );
    require(
        !session.statusMessage().empty(),
        "a rejected edit must report why."
    );
}

void testSavePersistsEditedContent() {
    Fixture fixture("old\n");
    gui::EditorSession session(fixture.workspace(), fixture.editor());

    session.insertText("new ");
    session.save();

    require(
        !fixture.editor().isModified(),
        "saving must clear the modified flag."
    );

    std::ifstream in(fixture.workspace().getActiveFile(), std::ios::binary);
    const std::string saved(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>()
    );
    require(
        saved == "new old",
        "the saved file must contain the edit."
    );
}

struct TestCase {
    const char* name;
    void (*run)();
};

} // namespace

int main() {
    const TestCase cases[] = {
        {"typing inserts at caret", testTypingInsertsAtCaretAndUndoRemovesIt},
        {"caret steps over multibyte", testCaretStepsOverMultiByteCharacters},
        {"backspace removes a character", testBackspaceRemovesWholeCharacter},
        {"enter splits and undoes", testEnterSplitsLineAndUndoRejoins},
        {"backspace joins lines", testBackspaceAtLineStartJoinsLines},
        {"delete joins lines", testDeleteForwardAtLineEndJoinsLines},
        {"vertical movement clamps", testVerticalMovementClampsColumn},
        {"read-only refuses edits", testReadOnlySessionRefusesEdits},
        {"save persists content", testSavePersistsEditedContent},
    };

    for (const TestCase& test : cases) {
        try {
            test.run();
            std::printf("ok    %s\n", test.name);
        }
        catch (const std::exception& error) {
            std::printf("FAIL  %s: %s\n", test.name, error.what());
            return 1;
        }
    }

    std::printf(
        "%d tests passed\n",
        static_cast<int>(sizeof(cases) / sizeof(cases[0]))
    );
    return 0;
}
