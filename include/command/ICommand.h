
#ifndef I_COMMAND_H
#define I_COMMAND_H

class ICommand {
public:
    virtual ~ICommand() = default;

    // 执行命令
    virtual void execute() = 0;

    // 撤销命令
    virtual void undo() = 0;
};

#endif
