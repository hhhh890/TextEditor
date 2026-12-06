
#include "workspace/workspace.h"

#include "core/EditorFactory.h"
#include "encoding/TextCodec.h"
#include "xml/IXmlEditor.h"
#include "workspace/workspaceConfig.h"
#include "filesystem/FileSystemBuilder.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <iostream>

std::filesystem::path Workspace::resolvePath(
    const std::string& path
) const {
    std::filesystem::path resolved(path);

    if (resolved.empty()) {
        resolved = WorkspaceConfig::getDefaultPath();
    }
    else if (!resolved.is_absolute()) {
        resolved = WorkspaceConfig::getDefaultPath() / resolved;
    }

    return std::filesystem::absolute(resolved).lexically_normal();
}

// 创建一个带修改状态跟踪功能的编辑器
std::unique_ptr<IEditor> Workspace::createEditor(
    const std::filesystem::path& path,
    AccessMode mode
) {
    return EditorFactory::create(path, mode);
}

// 更新文件的最近使用顺序
void Workspace::updateRecentFiles(const std::string& filename) {
    // 如果文件已经存在于最近使用列表中，先删除旧记录
    recentFiles.erase(
        std::remove(recentFiles.begin(), recentFiles.end(), filename),
        recentFiles.end()
    );

    // 将当前文件放到列表最前面
    recentFiles.insert(recentFiles.begin(), filename);
}

// 加载文件
void Workspace::load(const std::string& filename, AccessMode mode) {
    const std::string path = resolvePath(filename).string();

    // 如果文件已经打开，直接切换过去；但打开模式不同时必须明确拒绝，
    // 否则只读实例会被静默复用
    auto existing = editors.find(path);

    if (existing != editors.end()) {
        const bool openedReadOnly = existing->second->isReadOnly();
        if (openedReadOnly != (mode == AccessMode::ReadOnly)) {
            throw std::runtime_error(
                "文件已经以另一种模式打开，请先 close：" + path
            );
        }

        activeFile = path;
        updateRecentFiles(path);
        return;
    }

    // 文件必须已经存在；新建文件请使用 init，不再静默打开一个空文档
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("文件不存在：" + path);
    }

    std::unique_ptr<IEditor> editor = createEditor(path, mode);

    std::ifstream input(path);

    if (!input.is_open()) {
        throw std::runtime_error("无法打开文件：" + path);
    }

    // 文件字节在进入编辑器之前统一归一成 UTF-8：
    // 编辑器、命令层和将来的 GUI 渲染都只需要面对一种编码。
    const std::string raw(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>()
    );

    if (input.bad()) {
        throw std::runtime_error("读取文件失败：" + path);
    }

    std::string normalized;

    try {
        normalized = TextCodec::toUtf8(raw);
    }
    catch (const std::exception& error) {
        throw std::runtime_error(
            "无法识别文件编码（" + path + "）：" + error.what()
        );
    }

    std::istringstream decoded(normalized);
    editor->load(decoded);

    // 文件加载完成，标记为未修改
    editor->markSaved();

    // 为这个文件创建独立的 Undo/Redo 历史管理器
    auto history = std::make_unique<HistoryManager>();

    // 将编辑器和历史管理器交给 Workspace 管理
    editors.emplace(path, std::move(editor));
    histories.emplace(path, std::move(history));

    // 设置当前活动文件
    activeFile = path;

    // 更新最近使用顺序
    updateRecentFiles(path);
}

void Workspace::init(const std::string& filename) {
    const std::filesystem::path path = resolvePath(filename);
    const std::string pathKey = path.string();

    if (editors.find(pathKey) != editors.end()) {
        throw std::runtime_error("文件已经打开：" + pathKey);
    }

    std::error_code ec;

    if (std::filesystem::exists(path, ec)) {
        throw std::runtime_error("文件已存在：" + path.string());
    }

    if (ec) {
        throw std::filesystem::filesystem_error(
            "无法检查文件路径",
            path,
            ec
        );
    }

    if (EditorFactory::isXmlFile(path)) {
        std::unique_ptr<IEditor> editor = createEditor(path, AccessMode::ReadWrite);
        auto* xmlEditor = dynamic_cast<IXmlEditor*>(editor.get());
        if (!xmlEditor) {
            throw std::logic_error(
                "XML editor factory returned an invalid editor."
            );
        }
        xmlEditor->initializeEmpty();
        editor->markModified();

        auto history = std::make_unique<HistoryManager>();
        editors.emplace(pathKey, std::move(editor));
        histories.emplace(pathKey, std::move(history));
        activeFile = pathKey;
        updateRecentFiles(pathKey);
        return;
    }

    // 确保父目录存在，否则首次运行时会创建失败
    std::error_code createEc;
    std::filesystem::create_directories(path.parent_path(), createEc);

    std::ofstream output(
        path,
        std::ios::out | std::ios::binary
    );

    if (!output.is_open()) {
        throw std::runtime_error("无法创建文件：" + path.string());
    }

    output.close();

    if (!output) {
        throw std::runtime_error("创建文件失败：" + path.string());
    }

    load(pathKey);
}

// 保存指定文件
void Workspace::save(const std::string& filename) {
    const std::string path = resolvePath(filename).string();
    auto it = editors.find(path);

    if (it == editors.end()) {
        throw std::runtime_error("文件尚未打开：" + path);
    }

    // 只读文件必须在碰磁盘之前就拒绝，否则截断操作会先毁掉原文件
    if (it->second->isReadOnly()) {
        throw std::runtime_error("文件以只读方式打开，无法保存：" + path);
    }

    // 确保父目录存在，否则保存到新目录时会失败
    std::error_code createEc;
    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path(),
        createEc
    );

    // 先写临时文件再改名：任何写入失败都不会破坏原文件
    const std::string tempPath = path + ".tmp";
    std::ofstream output(
        tempPath,
        std::ios::out | std::ios::trunc | std::ios::binary
    );

    if (!output.is_open()) {
        throw std::runtime_error("无法保存文件：" + tempPath);
    }

    try {
        it->second->save(output);
    }
    catch (...) {
        output.close();
        std::error_code cleanupEc;
        std::filesystem::remove(tempPath, cleanupEc);
        throw;
    }

    output.close();

    if (!output) {
        std::error_code cleanupEc;
        std::filesystem::remove(tempPath, cleanupEc);
        throw std::runtime_error("写入文件失败：" + tempPath);
    }

    std::error_code renameEc;
    std::filesystem::rename(tempPath, path, renameEc);

    if (renameEc) {
        std::error_code cleanupEc;
        std::filesystem::remove(tempPath, cleanupEc);
        throw std::runtime_error("替换文件失败：" + path);
    }

    // 保存成功后，清除修改状态
    it->second->markSaved();
}

// 保存所有已经打开的文件
void Workspace::saveAll() {
    for (const auto& item : editors) {
        save(item.first);
    }
}


// 关闭文件
bool Workspace::close(
    const std::string& filename,
    bool discardChanges
) {
    const std::string path = resolvePath(filename).string();
    auto it = editors.find(path);

    if (it == editors.end()) {
        throw std::runtime_error("文件尚未打开：" + path);
    }

    // 如果文件有未保存的修改，且不允许直接放弃，则拒绝关闭
    if (it->second->isModified() && !discardChanges) {
        return false;
    }

    // 从文件管理表和历史记录表中移除
    editors.erase(it);
    histories.erase(path);

    // 从最近使用列表中移除
    recentFiles.erase(
        std::remove(recentFiles.begin(), recentFiles.end(), path),
        recentFiles.end()
    );

    // 如果关闭的是当前活动文件，切换到最近使用的文件
    if (activeFile == path) {
        if (!recentFiles.empty()) {
            activeFile = recentFiles.front();
        }
        else {
            activeFile.clear();
        }
    }

    return true;
}

// 设置当前活动文件
void Workspace::setActiveFile(const std::string& filename) {
    const std::string path = resolvePath(filename).string();

    if (editors.find(path) == editors.end()) {
        throw std::runtime_error("文件尚未打开：" + path);
    }

    activeFile = path;
    updateRecentFiles(path);
}

// 获取当前活动编辑器
IEditor* Workspace::getActiveEditor() {
    if (activeFile.empty()) {
        return nullptr;
    }

    return getEditor(activeFile);
}

// 获取指定文件的编辑器
IEditor* Workspace::getEditor(const std::string& filename) {
    const std::string path = resolvePath(filename).string();
    auto it = editors.find(path);

    if (it == editors.end()) {
        return nullptr;
    }

    return it->second.get();
}

// 获取指定文件的历史管理器
HistoryManager* Workspace::getHistoryManager(const std::string& filename) {
    const std::string path = resolvePath(filename).string();
    auto it = histories.find(path);

    if (it == histories.end()) {
        return nullptr;
    }

    return it->second.get();
}

// 显示已经打开的文件
void Workspace::listEditors() const {
    if (editors.empty()) {
        std::cout << "当前没有打开的文件。\n";
        return;
    }

    std::cout << "当前打开的文件：\n";

    for (const auto& item : editors) {
        std::cout << (item.first == activeFile ? "* " : "  ")
                  << item.first;

        if (item.second->isModified()) {
            std::cout << " [已修改]";
        }

        std::cout << '\n';
    }
}

// 获取当前活动文件名
const std::string& Workspace::getActiveFile() const {
    return activeFile;
}

void Workspace::executeCommand(
    const std::string& filename,
    std::unique_ptr<ICommand> command
) {
    const std::string path = resolvePath(filename).string();

    if (editors.find(path) == editors.end()) {
        throw std::runtime_error("文件尚未打开：" + path);
    }

    auto history = histories.find(path);

    if (history == histories.end()) {
        throw std::runtime_error("文件的历史管理器不存在：" + path);
    }

    history->second->executeCommand(std::move(command));
}

void Workspace::undo(const std::string& filename) {
    const std::string path = resolvePath(filename).string();
    auto history = histories.find(path);

    if (history == histories.end()) {
        throw std::runtime_error("文件尚未打开或历史管理器不存在：" + path);
    }

    history->second->undo();
}
void Workspace::redo(const std::string& filename) {
    const std::string path = resolvePath(filename).string();
    auto history = histories.find(path);

    if (history == histories.end()) {
        throw std::runtime_error("文件尚未打开或历史管理器不存在：" + path);
    }

    history->second->redo();
}

// 执行当前活动文件的命令
void Workspace::executeActiveCommand(std::unique_ptr<ICommand> command) {
    if (activeFile.empty()) {
        throw std::runtime_error("当前没有活动文件");
    }
    executeCommand(activeFile, std::move(command));
}

// 撤销当前活动文件的最近一次编辑
void Workspace::undoActive() {
    if (activeFile.empty()) {
        throw std::runtime_error("当前没有活动文件");
    }
    undo(activeFile);
}

// 重做当前活动文件最近一次撤销的编辑
void Workspace::redoActive() {
    if (activeFile.empty()) {
        throw std::runtime_error("当前没有活动文件");
    }
    redo(activeFile);
}