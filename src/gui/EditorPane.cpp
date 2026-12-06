#include "gui/EditorPane.h"

#include "view/ITextView.h"

#include "imgui.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace {

// Compact East Asian Wide / Fullwidth ranges. Covers CJK, Kana, Hangul and the
// fullwidth forms, which is what this editor actually displays.
bool isWideCodePoint(std::uint32_t code) {
    return (code >= 0x1100 && code <= 0x115F) ||
           (code >= 0x2E80 && code <= 0xA4CF) ||
           (code >= 0xAC00 && code <= 0xD7A3) ||
           (code >= 0xF900 && code <= 0xFAFF) ||
           (code >= 0xFE30 && code <= 0xFE6F) ||
           (code >= 0xFF00 && code <= 0xFF60) ||
           (code >= 0xFFE0 && code <= 0xFFE6) ||
           (code >= 0x20000 && code <= 0x3FFFD);
}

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
        // Truncated sequence: consume what is left rather than looping forever.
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

std::size_t displayWidth(std::string_view text) {
    std::size_t width = 0;
    std::size_t index = 0;

    while (index < text.size()) {
        const std::uint32_t code = decodeCodePoint(text, index);
        if (code == '\t') {
            width += 4;
            continue;
        }
        width += isWideCodePoint(code) ? 2 : 1;
    }

    return width;
}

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
    bool readOnly
) {
    const std::size_t lineCount = view.lineCount();
    const ImVec4 accent(0.98f, 0.72f, 0.25f, 1.0f);
    const ImVec4 info(0.45f, 0.80f, 1.00f, 1.0f);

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

    const std::size_t largestLine = std::max<std::size_t>(lineCount, 1);
    const int gutterDigits = std::max<int>(
        3,
        static_cast<int>(std::to_string(largestLine).size())
    );

    const ImVec4 gutterColor =
        ImGui::GetStyle().Colors[ImGuiCol_TextDisabled];

    ImGuiListClipper clipper;
    clipper.Begin(
        static_cast<int>(lineCount),
        ImGui::GetTextLineHeightWithSpacing()
    );

    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
            ImGui::PushStyleColor(ImGuiCol_Text, gutterColor);
            ImGui::Text("%*d", gutterDigits, i + 1);
            ImGui::PopStyleColor();

            ImGui::SameLine(0.0f, 10.0f);
            const std::string rendered = expandTabs(
                view.line(static_cast<std::size_t>(i))
            );
            ImGui::TextUnformatted(rendered.c_str());
        }
    }

    ImGui::EndChild();

    // --- status bar --------------------------------------------------------
    ImGui::TextDisabled("Ln 1, Col 1");
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("UTF-8");
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::TextDisabled("%zu lines", lineCount);
}

} // namespace gui
