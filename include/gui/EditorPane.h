#ifndef GUI_EDITOR_PANE_H
#define GUI_EDITOR_PANE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class ITextView;

namespace gui {

// Width of UTF-8 text measured in display cells: 2 for East Asian wide code
// points, 1 otherwise, tabs expand to four cells. Not a full wcwidth table.
std::size_t displayWidth(std::string_view text);

// Unique code points the document actually uses, so the font atlas builds only
// the glyphs this file needs instead of all ~21k CJK ideographs.
std::vector<std::uint32_t> documentCodePoints(const ITextView& view);

// Draws the document area with a line-number gutter, plus a status bar.
// Read-only for now: keystrokes arrive together with the command layer.
void renderEditorPane(
    const ITextView& view,
    const std::string& title,
    bool modified,
    bool readOnly
);

} // namespace gui

#endif
