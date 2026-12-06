#include "workspace/Workspace.h"

#include "command/AppendCommand.h"
#include "command/InsertCommand.h"
#include "command/DeleteCommand.h"
#include "command/ReplaceCommand.h"
#include "command/XmlEditCommand.h"
#include "core/ITextEditor.h"
#include "filesystem/FileSystemBuilder.h"
#include "xml/IXmlEditor.h"

#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <stdexcept>

static std::string readPathArgument(std::istringstream& input) {
    std::string path;
    std::getline(input >> std::ws, path);

    if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
        path = path.substr(1, path.size() - 2);
    }

    return path;
}

static ITextEditor& requireTextEditor(IEditor* editor) {
    auto* textEditor = dynamic_cast<ITextEditor*>(editor);
    if (!textEditor) {
        throw std::runtime_error(
            "This command is only supported for .txt files."
        );
    }
    return *textEditor;
}

static IXmlEditor& requireXmlEditor(IEditor* editor) {
    auto* xmlEditor = dynamic_cast<IXmlEditor*>(editor);
    if (!xmlEditor) {
        throw std::runtime_error(
            "This command is only supported for .xml files."
        );
    }
    return *xmlEditor;
}

static std::string readOptionalQuotedText(std::istringstream& input) {
    input >> std::ws;
    if (input.peek() == '"') {
        std::string text;
        if (!(input >> std::quoted(text))) {
            throw std::runtime_error("Invalid quoted text argument.");
        }
        return text;
    }

    std::string text;
    std::getline(input, text);
    return text;
}

int main() {
    Workspace workspace;

    std::string input;

    std::cout << "===== 多文件文本编辑器 =====\n";
    std::cout << "输入 help 查看命令\n";

    while (true) {
        std::cout << "\n> ";

        if (!std::getline(std::cin, input)) {
            break;
        }

        std::istringstream iss(input);
        std::string command;

        iss >> command;
        try {
            if (command == "exit") {
                break;
            }

            else if (command == "help") {
                std::cout << "init <path>\nedit <path>\nclose <path>\ndir-tree [path]\n";
                std::cout
                    << "load 文件名\n"
                    << "init 文件名\n"
                    << "edit 文件名\n"
                    << "close 文件名\n"
                    << "editor-list (list)\n"
                    << "dir-tree [路径]\n"
                    << "save 文件名\n"
                    << "append 文本\n"
                    << "insert 行 列 文本\n"
                    << "delete 行 列 长度\n"
                    << "replace 行 列 长度 文本\n"
                    << "show\n"
                    << "insert-before <tag> <newId> <targetId> [\"text\"]\n"
                    << "append-child <tag> <newId> <parentId> [\"text\"]\n"
                    << "edit-id <oldId> <newId>\n"
                    << "edit-text <elementId> [\"text\"]\n"
                    << "xml-tree [file]\n"
                    << "undo\n"
                    << "redo\n"
                    << "list\n"
                    << "exit\n";
            }

            else if (command == "init") {
                const std::string filename = readPathArgument(iss);
                if (filename.empty()) {
                    throw std::runtime_error("A file path is required.");
                }

                workspace.init(filename);
                std::cout << "Editor opened: "
                          << workspace.getActiveFile() << '\n';
            }

            else if (command == "load") {
                const std::string filename = readPathArgument(iss);

                if (filename.empty()) {
                    throw std::runtime_error("请输入文件名");
                }

                workspace.load(filename);
                std::cout << "文件已打开：" << filename << '\n';
            }

            else if (command == "save") {
                std::string filename = readPathArgument(iss);

                if (filename.empty()) {
                    filename = workspace.getActiveFile();
                }

                if (filename.empty()) {
                    throw std::runtime_error("没有活动文件");
                }

                workspace.save(filename);
                std::cout << "保存成功\n";
            }

            else if (command == "edit") {
                const std::string filename = readPathArgument(iss);
                if (filename.empty()) {
                    throw std::runtime_error("A file path is required.");
                }

                workspace.setActiveFile(filename);
                std::cout << "Active file: "
                          << workspace.getActiveFile() << '\n';
            }

            else if (command == "close") {
                const std::string filename = readPathArgument(iss);
                if (filename.empty()) {
                    throw std::runtime_error("A file path is required.");
                }

                if (!workspace.close(filename)) {
                    throw std::runtime_error(
                        "The file has unsaved changes; save it before closing."
                    );
                }

                std::cout << "File closed.\n";
            }

            else if (command == "append") {
                IEditor* editor = workspace.getActiveEditor();

                if (!editor) {
                    throw std::runtime_error("先打开文件");
                }
                ITextEditor& textEditor = requireTextEditor(editor);

                std::string text;
                std::getline(iss >> std::ws, text);

                workspace.executeActiveCommand(
                    std::make_unique<AppendCommand>(textEditor, text)
                );

                std::cout << "添加成功\n";
            }

            else if (command == "insert") {
                IEditor* editor = workspace.getActiveEditor();

                if (!editor) {
                    throw std::runtime_error("先打开文件");
                }
                ITextEditor& textEditor = requireTextEditor(editor);

                int line, column;

                if (!(iss >> line >> column)) {
                    throw std::runtime_error("格式错误：insert 行 列 文本");
                }

                std::string text;
                std::getline(iss >> std::ws, text);

                workspace.executeActiveCommand(
                    std::make_unique<InsertCommand>(
                        textEditor, line, column, text
                    )
                );

                std::cout << "插入成功\n";
            }

            else if (command == "delete") {
                IEditor* editor = workspace.getActiveEditor();

                if (!editor) {
                    throw std::runtime_error("先打开文件");
                }

                if (auto* xmlEditor = dynamic_cast<IXmlEditor*>(editor)) {
                    std::string elementId;
                    if (!(iss >> elementId)) {
                        throw std::runtime_error(
                            "Usage: delete <elementId>"
                        );
                    }
                    workspace.executeActiveCommand(
                        std::make_unique<XmlEditCommand>(
                            *xmlEditor,
                            [elementId](IXmlEditor& target) {
                                target.deleteElement(elementId);
                            }
                        )
                    );
                }
                else {
                    ITextEditor& textEditor = requireTextEditor(editor);
                    int line, column, length;

                    if (!(iss >> line >> column >> length)) {
                        throw std::runtime_error(
                            "Usage: delete <line> <column> <length>"
                        );
                    }

                    workspace.executeActiveCommand(
                        std::make_unique<DeleteCommand>(
                            textEditor, line, column, length
                        )
                    );
                }

                std::cout << "删除成功\n";
            }

            else if (command == "replace") {
                IEditor* editor = workspace.getActiveEditor();

                if (!editor) {
                    throw std::runtime_error("先打开文件");
                }
                ITextEditor& textEditor = requireTextEditor(editor);

                int line, column, length;

                if (!(iss >> line >> column >> length)) {
                    throw std::runtime_error("格式错误：replace 行 列 长度 文本");
                }

                std::string text;
                std::getline(iss >> std::ws, text);

                workspace.executeActiveCommand(
                    std::make_unique<ReplaceCommand>(
                        textEditor, line, column, length, text
                    )
                );
                std::cout << "替换成功\n";
            }

            else if (command == "insert-before" ||
                     command == "append-child") {
                IEditor* editor = workspace.getActiveEditor();
                if (!editor) {
                    throw std::runtime_error("No active file.");
                }
                IXmlEditor& xmlEditor = requireXmlEditor(editor);

                std::string tagName;
                std::string newId;
                std::string referenceId;
                if (!(iss >> tagName >> newId >> referenceId)) {
                    throw std::runtime_error(
                        command == "insert-before"
                            ? "Usage: insert-before <tagName> <newId> <targetId> [\"text\"]"
                            : "Usage: append-child <tagName> <newId> <parentId> [\"text\"]"
                    );
                }
                const std::string text = readOptionalQuotedText(iss);

                if (command == "insert-before") {
                    workspace.executeActiveCommand(
                        std::make_unique<XmlEditCommand>(
                            xmlEditor,
                            [tagName, newId, referenceId, text](
                                IXmlEditor& target
                            ) {
                                target.insertBefore(
                                    tagName, newId, referenceId, text
                                );
                            }
                        )
                    );
                }
                else {
                    workspace.executeActiveCommand(
                        std::make_unique<XmlEditCommand>(
                            xmlEditor,
                            [tagName, newId, referenceId, text](
                                IXmlEditor& target
                            ) {
                                target.appendChild(
                                    tagName, newId, referenceId, text
                                );
                            }
                        )
                    );
                }
            }

            else if (command == "edit-id") {
                IEditor* editor = workspace.getActiveEditor();
                if (!editor) {
                    throw std::runtime_error("No active file.");
                }
                IXmlEditor& xmlEditor = requireXmlEditor(editor);

                std::string oldId;
                std::string newId;
                if (!(iss >> oldId >> newId)) {
                    throw std::runtime_error(
                        "Usage: edit-id <oldId> <newId>"
                    );
                }
                workspace.executeActiveCommand(
                    std::make_unique<XmlEditCommand>(
                        xmlEditor,
                        [oldId, newId](IXmlEditor& target) {
                            target.editId(oldId, newId);
                        }
                    )
                );
            }

            else if (command == "edit-text") {
                IEditor* editor = workspace.getActiveEditor();
                if (!editor) {
                    throw std::runtime_error("No active file.");
                }
                IXmlEditor& xmlEditor = requireXmlEditor(editor);

                std::string elementId;
                if (!(iss >> elementId)) {
                    throw std::runtime_error(
                        "Usage: edit-text <elementId> [\"text\"]"
                    );
                }
                const std::string text = readOptionalQuotedText(iss);
                workspace.executeActiveCommand(
                    std::make_unique<XmlEditCommand>(
                        xmlEditor,
                        [elementId, text](IXmlEditor& target) {
                            target.editText(elementId, text);
                        }
                    )
                );
            }

            else if (command == "xml-tree") {
                const std::string filename = readPathArgument(iss);
                IEditor* editor = filename.empty()
                    ? workspace.getActiveEditor()
                    : workspace.getEditor(filename);
                if (!editor && !filename.empty()) {
                    workspace.load(filename);
                    editor = workspace.getActiveEditor();
                }
                if (!editor) {
                    throw std::runtime_error("No active file.");
                }
                requireXmlEditor(editor);
                editor->display(std::cout);
            }

            else if (command == "show") {
                IEditor* editor = workspace.getActiveEditor();

                if (!editor) {
                    throw std::runtime_error("先打开文件");
                }

                requireTextEditor(editor);
                editor->display(std::cout);
            }
            else if (command == "dir-tree") {
                const std::string path = readPathArgument(iss);

                try {
                    auto root = FileSystemBuilder::build(
                        workspace.resolvePath(path)
                    );
                    root->display("", true);
                }
                catch (const std::exception& e) {
                    std::cerr << "目录树显示失败：" << e.what() << '\n';
                }
            }

            else if (command == "undo") {
                workspace.undoActive();
                std::cout << "撤销完成\n";
            }

            else if (command == "redo") {
                workspace.redoActive();
                std::cout << "重做完成\n";
            }

            else if (command == "list" || command == "editor-list") {
                workspace.listEditors();
            }

            else {
                std::cout << "未知命令，输入 help 查看帮助\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "错误：" << e.what() << '\n';
        }
    }

    std::cout << "编辑器已退出\n";

    return 0;
}