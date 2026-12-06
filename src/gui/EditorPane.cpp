#include "gui/EditorPane.h"

#include "view/ITextView.h"

#include "imgui.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace {

std::uint32_t decodeCodePoint(std::string_view text, std::size_t& index) {
    const unsigned char lead = static_cast<unsigned char>(text[index]);

    if (lead < 0x80) {
        ++index;
        return lead;
    }

    std::size_t extra = 1;
    std::uint32_t code = lead & 0x1Fu;
    if ((lead & 0xF0) == 0xE0) {
        extra = 2;
        code = lead & 0x0Fu;
    }
    else if ((lead & 0xF8) == 0xF0) {
        extra = 3;
        code = lead & 0x07u;
    }

    if (index + extra >= text.size()) {
        // Truncated sequence: consume the rest rather than looping forever.
        index = text.size();
        return lead;
    }

    for (std::size_t k = 1; k <= extra; ++k) {
        const unsigned char continuation =
            static_cast<unsigned char>(text[index + k]);
        if ((continuation & 0xC0) != 0x80) {
            ++index;
            return lead;
        }
        code = (code << 6) | (continuation & 0x3Fu);
    }

    index += extra + 1;
    return code;
}

// Width of one code point as it is drawn. Tabs are expanded to four spaces by
// expandTabs(), so they measure as four spaces here too.
float glyphWidth(std::uint32_t code, std::string_view bytes) {
    if (code == '\t') {
        return ImGui::CalcTextSize("    ").x;
    }

    const std::string piece(bytes);
    return ImGui::CalcTextSize(piece.c_str()).x;
}

float xOfByteColumn(std::string_view text, std::size_t column) {
    float x = 0.0f;
    std::size_t index = 0;

    while (index < text.size() && index < column) {
        const std::size_t start = index;
        const std::uint32_t code = decodeCodePoint(text, index);
        x += glyphWidth(code, text.substr(start, index - start));
    }

    return x;
}

std::size_t byteColumnAtX(std::string_view text, float x) {
    float accumulated = 0.0f;
    std::size_t index = 0;

    while (index < text.size()) {
        const std::size_t start = index;
        const std::uint32_t code = decodeCodePoint(text, index);
        accumulated += glyphWidth(code, text.substr(start, index - start));
        if (accumulated > x) {
            return start;
        }
    }

    return text.size();
}

std::string expandTabs(std::string_view text) {
    if (text.find('\t') == std::string_view::npos) {
        return std::string(text);
    }

    std::string expanded;
    expanded.reserve(text.size() + 8);
    for (char ch : text) {
        if (ch == '\t') {
            expanded.append(4, ' ');
        }
        else {
            expanded.push_back(ch);
        }
    }
    return expanded;
}

} // namespace

namespace gui {

std::vector<std::uint32_t> documentCodePoints(const ITextView& view) {
    std::vector<bool> seen(0x110000u, false);
    std::vector<std::uint32_t> codePoints;

    for (std::size_t i = 0; i < view.lineCount(); ++i) {
        const std::string_view text = view.line(i);
        std::size_t index = 0;

        while (index < text.size()) {
            const std::uint32_t code = decodeCodePoint(text, index);
            if (!seen[code]) {
                seen[code] = true;
                codePoints.push_back(code);
            }
        }
    }

    return codePoints;
}

void renderEditorPane(
    const ITextView& view,
    const std::string& title,
    bool modified,
    bool readOnly,
    const PaneState& state,
    const std::string& statusMessage,
    PaneResult& result
) {
    const std::size_t lineCount = view.lineCount();
    const ImVec4 accent(0.98f, 0.72f, 0.25f, 1.0f);
    const ImVec4 info(0.45f, 0.80f, 1.00f, 1.0f);
    const ImVec4 warning(1.00f, 0.55f, 0.45f, 1.0f);

    // --- title row ---------------------------------------------------------
    ImGui::TextUnformatted(title.c_str());
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("%zu lines", lineCount);
    if (modified) {
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::TextColored(accent, "modified");
    }
    if (readOnly) {
        ImGui::SameLine(0.0f, 12.0f);
        ImGui::TextColored(info, "RO");
    }

    ImGui::Separator();

    // --- document area -----------------------------------------------------
    const float statusHeight = ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild(
        "##document",
        ImVec2(0.0f, -statusHeight),
        true,
        ImGuiWindowFlags_HorizontalScrollbar
    );

    const float lineHeight = ImGui::GetTextLineHeightWithSpacing();
    const float caretTop = static_cast<float>(state.caretLine) * lineHeight;
    const float scrollY = ImGui::GetScrollY();
    const float viewHeight = ImGui::GetContentRegionAvail().y;

    // Keep the caret inside the viewport without fighting the user's scrolling.
    if (caretTop < scrollY) {
        ImGui::SetScrollY(caretTop);
    }
    else if (caretTop + lineHeight > scrollY + viewHeight) {
        ImGui::SetScrollY(caretTop + lineHeight - viewHeight);
    }

    const std::size_t largestLine = std::max<std::size_t>(lineCount, 1);
    const int gutterDigits = std::max<int>(
        3,
        static_cast<int>(std::to_string(largestLine).size())
    );

    const ImVec4 gutterColor =
        ImGui::GetStyle().Colors[ImGuiCol_TextDisabled];
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float caretHeight = ImGui::GetTextLineHeight();

    ImGuiListClipper clipper;
    clipper.Begin(
        static_cast<int>(lineCount),
        ImGui::GetTextLineHeightWithSpacing()
    );

    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
            const std::size_t lineIndex = static_cast<std::size_t>(i);

            ImGui::PushStyleColor(ImGuiCol_Text, gutterColor);
            ImGui::Text("%*d", gutterDigits, i + 1);
            ImGui::PopStyleColor();

            ImGui::SameLine(0.0f, 10.0f);
            const ImVec2 textStart = ImGui::GetCursorScreenPos();

            const std::string_view rawLine = view.line(lineIndex);
            const std::string rendered = expandTabs(rawLine);
            ImGui::TextUnformatted(rendered.c_str());

            if (ImGui::IsItemClicked()) {
                const float clickX =
                    ImGui::GetIO().MousePos.x - ImGui::GetItemRectMin().x;
                result.caretRequested = true;
                result.line = lineIndex;
                result.byteColumn = byteColumnAtX(rawLine, clickX);
            }

            if (lineIndex == state.caretLine) {
                const float caretX =
                    xOfByteColumn(rawLine, state.caretByteColumn);
                drawList->AddRectFilled(
                    ImVec2(textStart.x + caretX, textStart.y),
                    ImVec2(textStart.x + caretX + 2.0f, textStart.y + caretHeight),
                    IM_COL32(255, 210, 90, 255)
                );
            }
        }
    }

    ImGui::EndChild();

    // --- status bar --------------------------------------------------------
    ImGui::TextDisabled(
        "Ln %zu, Col %zu",
        state.caretLine + 1,
        state.caretColumnInCodePoints
    );
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("UTF-8");
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("%zu lines", lineCount);

    if (!statusMessage.empty()) {
        ImGui::SameLine(0.0f, 16.0f);
        ImGui::TextColored(warning, "%s", statusMessage.c_str());
    }
}

} // namespace gui
