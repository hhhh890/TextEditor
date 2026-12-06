#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include "command/ICommand.h"
#include <memory>
#include <stack>

class HistoryManager {
private:
    std::stack<std::unique_ptr<ICommand>> undoStack;
    std::stack<std::unique_ptr<ICommand>> redoStack;

public:
    // 执行新命令并保存到撤销栈
    void executeCommand(std::unique_ptr<ICommand> command);

    // 撤销
    bool undo();

    // 重做
    bool redo();

    // 清空历史
    void clear();

    bool canUndo() const;
    bool canRedo() const;
};

#endif