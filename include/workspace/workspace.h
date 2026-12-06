#ifndef WORKSPACE_H
#define WORKSPACE_H

#include "core/IEditor.h"
#include "command/HistoryManager.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Workspace {
private:
    // 管理所有已经打开的文件及其编辑器
    std::map<std::string, std::unique_ptr<IEditor>> editors;

    // 每个打开的文件拥有独立的 Undo/Redo 历史
    std::map<std::string, std::unique_ptr<HistoryManager>> histories;

    // 当前正在操作的文件
    std::string activeFile;

    // 记录文件最近使用顺序
    std::vector<std::string> recentFiles;

    // Create an editor implementation based on the file extension.
    std::unique_ptr<IEditor> createEditor(
        const std::filesystem::path& path,
        AccessMode mode
    );

    // 更新文件的最近使用顺序
    void updateRecentFiles(const std::string& filename);

public:
    Workspace() = default;

    // Resolve a user-supplied path against the default workspace.
    std::filesystem::path resolvePath(const std::string& path) const;

    // 打开文件
    void load(
        const std::string& filename,
        AccessMode mode = AccessMode::ReadWrite
    );

    // 创建并打开一个空文件
    void init(const std::string& filename);

    // 保存指定文件
    void save(const std::string& filename);

    // 保存所有已打开文件
    void saveAll();

    // 关闭文件，discardChanges 表示是否放弃未保存的修改
    bool close(const std::string& filename, bool discardChanges = false);

    // 切换当前活动文件
    void setActiveFile(const std::string& filename);

    // 获取当前活动编辑器
    IEditor* getActiveEditor();

    // 获取指定文件的编辑器
    IEditor* getEditor(const std::string& filename);

    // 获取指定文件的历史管理器
    HistoryManager* getHistoryManager(const std::string& filename);

    // 显示已经打开的文件
    void listEditors() const;

    // 获取当前活动文件名
    const std::string& getActiveFile() const;

    // 执行指定文件的命令
    void executeCommand(
        const std::string& filename,
        std::unique_ptr<ICommand> command
    );

    void undo(const std::string& filename);
    void redo(const std::string& filename);

    // 针对当前活动文件的快捷接口，供命令解析器调用
    void executeActiveCommand(std::unique_ptr<ICommand> command);
    void undoActive();
    void redoActive();
};

#endif