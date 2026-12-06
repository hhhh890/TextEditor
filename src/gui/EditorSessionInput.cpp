#include "gui/EditorSession.h"

#include "imgui.h"

#include <cstdint>
#include <string>
#include <vector>

namespace {

// ImGui hands typed characters over as UTF-16 code units, surrogate pairs
// included; the buffer is UTF-8.
void appendUtf8(std::string& out, std::uint32_t code) {
    if (code < 0x80u) {
        out.push_back(static_cast<char>(code));
    }
    else if (code < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (code >> 6)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    }
    else if (code < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (code >> 12)));
        out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    }
    else {
        out.push_back(static_cast<char>(0xF0u | (code >> 18)));
        out.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
    }
}

std::string encodeTypedText(const std::vector<ImWchar>& characters) {
    std::string utf8;

    for (std::size_t i = 0; i < characters.size(); ++i) {
        std::uint32_t code = characters[i];

        if (code >= 0xD800u && code <= 0xDBFFu && i + 1 < characters.size()) {
            const std::uint32_t low = characters[i + 1];
            if (low >= 0xDC00u && low <= 0xDFFFu) {
                code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
                ++i;
            }
        }

        appendUtf8(utf8, code);
    }

    return utf8;
}

} // namespace

namespace gui {

void EditorSession::handleInput(bool acceptInput) {
    if (!acceptInput) {
        return;
    }

    const ImGuiIO& io = ImGui::GetIO();
    const bool control = io.KeyCtrl;

    if (control) {
        if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
            undo();
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
            redo();
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_S, false)) {
            save();
            return;
        }
    }

    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
        moveLeft();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
        moveRight();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) {
        moveUp();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) {
        moveDown();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_PageUp, true)) {
        movePage(-1);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_PageDown, true)) {
        movePage(1);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Home, true)) {
        moveHome();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_End, true)) {
        moveEnd();
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Enter, true) ||
        ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, true)) {
        insertText("\n");
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true)) {
        backspace();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Delete, true)) {
        deleteForward();
    }

    if (control || io.InputQueueCharacters.Size == 0) {
        return;
    }

    std::vector<ImWchar> typed;
    typed.reserve(static_cast<std::size_t>(io.InputQueueCharacters.Size));

    for (int i = 0; i < io.InputQueueCharacters.Size; ++i) {
        const ImWchar character = io.InputQueueCharacters[i];
        if (character >= 32 && character != 127) {
            typed.push_back(character);
        }
    }

    if (!typed.empty()) {
        insertText(encodeTypedText(typed));
    }
}

} // namespace gui
