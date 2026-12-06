#include "core/IEditor.h"
#include "core/ITextEditor.h"
#include "gui/EditorPane.h"
#include "gui/EditorSession.h"
#include "gui/Screenshot.h"
#include "view/ITextView.h"
#include "workspace/workspace.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <string>

namespace {

struct Options {
    std::string path;
    std::string screenshotPath;
    int frames = -1;
};

bool parseOptions(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        if (argument == "--frames" && i + 1 < argc) {
            options.frames = std::atoi(argv[++i]);
        }
        else if (argument == "--screenshot" && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        }
        else if (!argument.empty() && argument.front() == '-') {
            std::fprintf(stderr, "unknown option: %s\n", argument.c_str());
            return false;
        }
        else if (options.path.empty()) {
            options.path = argument;
        }
        else {
            std::fprintf(stderr, "only one document can be opened for now\n");
            return false;
        }
    }

    return !options.path.empty();
}

// A CJK-capable face is required for Chinese content; the built-in ImGui font
// only covers Latin.
std::string pickFontPath() {
    const char* candidates[] = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/simsun.ttc",
    };

    for (const char* candidate : candidates) {
        std::error_code error;
        if (std::filesystem::exists(candidate, error)) {
            return candidate;
        }
    }

    return {};
}

void onGlfwError(int code, const char* description) {
    std::fprintf(stderr, "glfw error %d: %s\n", code, description);
}

std::string documentTitle(const std::string& resolvedPath) {
    const std::filesystem::path path(resolvedPath);
    const std::string name = path.filename().string();
    return name.empty() ? resolvedPath : name;
}

} // namespace

int main(int argc, char** argv) {
    Options options;

    if (!parseOptions(argc, argv, options)) {
        std::fprintf(
            stderr,
            "usage: TextEditorGui <file> [--frames N] [--screenshot out.bmp]\n"
        );
        return 2;
    }

    Workspace workspace;

    try {
        workspace.load(options.path);
    }
    catch (const std::exception& error) {
        std::fprintf(stderr, "cannot open document: %s\n", error.what());
        return 1;
    }

    IEditor* editor = workspace.getActiveEditor();
    if (editor == nullptr) {
        std::fprintf(stderr, "no active document\n");
        return 1;
    }

    auto* textEditor = dynamic_cast<ITextEditor*>(editor);
    if (textEditor == nullptr) {
        std::fprintf(
            stderr,
            "this document type cannot be edited yet\n"
        );
        return 1;
    }
    ITextView* view = textEditor;

    glfwSetErrorCallback(onGlfwError);
    if (!glfwInit()) {
        std::fprintf(stderr, "failed to initialise GLFW\n");
        return 1;
    }

    const char* glslVersion = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(
        1040,
        700,
        "TextEditor",
        nullptr,
        nullptr
    );
    if (window == nullptr) {
        glfwTerminate();
        std::fprintf(stderr, "failed to create a window\n");
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // keep imgui.ini out of the repository

    const std::string fontPath = pickFontPath();
    if (!fontPath.empty()) {
        // Build the glyph set from the document itself. The "common Chinese"
        // range misses characters such as 辑, and the full CJK range would blow
        // the atlas up to tens of megabytes for a handful of used glyphs.
        ImFontGlyphRangesBuilder builder;
        builder.AddRanges(io.Fonts->GetGlyphRangesDefault());

        for (const std::uint32_t code : gui::documentCodePoints(*view)) {
            if (code <= 0xFFFFu) {
                builder.AddChar(static_cast<ImWchar>(code));
            }
        }

        // The atlas reads this buffer on the first frame, after this scope has
        // already ended, so give it program lifetime.
        static ImVector<ImWchar> glyphRanges;
        builder.BuildRanges(&glyphRanges);

        ImFont* font = io.Fonts->AddFontFromFileTTF(
            fontPath.c_str(),
            18.0f,
            nullptr,
            glyphRanges.Data
        );
        if (font != nullptr) {
            io.FontDefault = font;
        }
    }
    else {
        std::fprintf(
            stderr,
            "no CJK font found; Chinese text will not render\n"
        );
    }

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glslVersion);

    gui::EditorSession session(workspace, *textEditor);

    const std::string title = documentTitle(workspace.getActiveFile());
    int renderedFrames = 0;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const bool focused =
            glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
        session.handleInput(focused);

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin(
            "##root",
            nullptr,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoScrollbar
        );

        gui::PaneState paneState;
        paneState.caretLine = session.caret().line;
        paneState.caretByteColumn = session.caret().column;
        paneState.caretColumnInCodePoints =
            session.caretColumnInCodePoints();

        gui::PaneResult paneResult;
        gui::renderEditorPane(
            *view,
            title,
            editor->isModified(),
            editor->isReadOnly(),
            paneState,
            session.statusMessage(),
            paneResult
        );

        if (paneResult.caretRequested) {
            session.moveCaretTo(paneResult.line, paneResult.byteColumn);
        }

        ImGui::End();
        ImGui::Render();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.06f, 0.06f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        ++renderedFrames;
        const bool lastFrame =
            options.frames > 0 && renderedFrames >= options.frames;

        if (lastFrame && !options.screenshotPath.empty()) {
            if (!gui::writeFramebufferBmp(
                    options.screenshotPath, width, height)) {
                std::fprintf(stderr, "failed to write the screenshot\n");
            }
        }

        glfwSwapBuffers(window);

        if (lastFrame) {
            break;
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
