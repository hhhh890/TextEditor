cmake_minimum_required(VERSION 3.16)

project(TextEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core library: shared by every front end (CLI, GUI, tests). No entry point.
add_library(texteditor_core STATIC
    src/core/EditorFactory.cpp
    src/core/TextEditor.cpp
    src/xml/XmlEditor.cpp

    src/decorator/EditorDecorator.cpp
    src/decorator/ReadOnlyEditorDecorator.cpp

    src/workspace/workspace.cpp

    src/command/AppendCommand.cpp
    src/command/DeleteCommand.cpp
    src/command/HistoryManager.cpp
    src/command/InsertCommand.cpp
    src/command/ReplaceCommand.cpp
    src/command/XmlEditCommands.cpp

    src/filesystem/File.cpp
    src/filesystem/Directory.cpp
    src/filesystem/FileSystemBuilder.cpp

    src/encoding/TextCodec.cpp
)

# include/ is part of the core contract, so dependents inherit it.
target_include_directories(texteditor_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Every source file is UTF-8, so tell MSVC instead of letting it guess from the
# system code page. Without this, Chinese literals in a GBK locale would be
# reinterpreted byte by byte.
if(MSVC)
    target_compile_options(texteditor_core PUBLIC /utf-8)
endif()

# Command line front end.
add_executable(TextEditor src/main.cpp)
target_link_libraries(TextEditor PRIVATE texteditor_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(XmlEditorTests tests/xml_editor_test.cpp)
    target_link_libraries(XmlEditorTests PRIVATE texteditor_core)
    add_test(NAME XmlEditorTests COMMAND XmlEditorTests)

    add_executable(TextEditorTests tests/text_editor_test.cpp)
    target_link_libraries(TextEditorTests PRIVATE texteditor_core)
    add_test(NAME TextEditorTests COMMAND TextEditorTests)

    add_executable(EncodingTests tests/encoding_test.cpp)
    target_link_libraries(EncodingTests PRIVATE texteditor_core)
    add_test(NAME EncodingTests COMMAND EncodingTests)

    # The editing session is UI-independent, so it is testable without a window.
    add_executable(EditorSessionTests
        tests/editor_session_test.cpp
        src/gui/EditorSession.cpp
    )
    target_link_libraries(EditorSessionTests PRIVATE texteditor_core)
    add_test(NAME EditorSessionTests COMMAND EditorSessionTests)
endif()

# ---------------------------------------------------------------------------
# ImGui front end (M2: read-only rendering)
# ---------------------------------------------------------------------------
option(TEXTEDITOR_BUILD_GUI "Build the ImGui front end" ON)

if(TEXTEDITOR_BUILD_GUI)
    include(FetchContent)

    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        GIT_SHALLOW TRUE
    )

    # Dear ImGui ships sources but no build system, so its translation units are
    # listed here by hand. Only the GLFW + OpenGL3 backends are needed.
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.90.9
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(glfw imgui)

    add_library(imgui_backend STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(imgui_backend PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    target_link_libraries(imgui_backend PUBLIC glfw)

    add_executable(TextEditorGui
        src/gui/main_gui.cpp
        src/gui/EditorPane.cpp
        src/gui/EditorSession.cpp
        src/gui/EditorSessionInput.cpp
        src/gui/Screenshot.cpp
    )
    target_link_libraries(TextEditorGui PRIVATE texteditor_core imgui_backend)

    if(WIN32)
        target_link_libraries(imgui_backend PUBLIC opengl32)
    endif()
endif()
