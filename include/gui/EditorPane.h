#ifndef GUI_EDITOR_PANE_H
#define GUI_EDITOR_PANE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class ITextView;

namespace gui {

// Unique code points the document actually uses, so the font atlas builds only
// the glyphs this file needs instead of all ~21k CJK ideographs.
std::vector<std::uint32_t> documentCodePoints(const ITextView& view);

struct PaneState {
    std::size_t caretLine = 0;
    std::size_t caretByteColumn = 0;
    std::size_t caretColumnInCodePoints = 1; // 1-based, for the status bar
};

// Filled when the user clicks inside the text area, so the caller can move the
// caret without the pane needing to know about the editing session.
struct PaneResult {
    bool caretRequested = false;
    std::size_t line = 0;
    std::size_t byteColumn = 0;
};

// Draws the document with a line-number gutter, a caret, a status bar and
// scroll-follows-caret behaviour.
void renderEditorPane(
    const ITextView& view,
    const std::string& title,
    bool modified,
    bool readOnly,
    const PaneState& state,
    const std::string& statusMessage,
    PaneResult& result
);

} // namespace gui

#endif
