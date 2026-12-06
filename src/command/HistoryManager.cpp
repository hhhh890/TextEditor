#include "command/HistoryManager.h"

#include <stdexcept>

void HistoryManager::executeCommand(
    std::unique_ptr<ICommand> command
) {
    if (!command) {
        throw std::invalid_argument("命令不能为空");
    }

    // 先执行，执行成功后才进入历史栈
    command->execute();

    // 新命令会使原来的重做历史失效
    while (!redoStack.empty()) {
        redoStack.pop();
    }

    undoStack.push(std::move(command));
}

bool HistoryManager::undo() {
    if (undoStack.empty()) {
        return false;
    }

    // 取出最近执行的命令
    undoStack.top()->undo();

    redoStack.push(std::move(undoStack.top()));
    undoStack.pop();

    return true;
}

bool HistoryManager::redo() {
    if (redoStack.empty()) {
        return false;
    }

    // 取出最近撤销的命令
    redoStack.top()->execute();

    // 转移回撤销栈
    undoStack.push(std::move(redoStack.top()));
    redoStack.pop();

    return true;
}

void HistoryManager::clear() {
    while (!undoStack.empty()) {
        undoStack.pop();
    }

    while (!redoStack.empty()) {
        redoStack.pop();
    }
}

bool HistoryManager::canUndo() const {
    return !undoStack.empty();
}

bool HistoryManager::canRedo() const {
    return !redoStack.empty();
}