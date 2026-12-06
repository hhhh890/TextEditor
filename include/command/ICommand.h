
#ifndef I_COMMAND_H
#define I_COMMAND_H

class ICommand {
public:
    virtual ~ICommand() = default;

    // Ö´ÐÐÃüÁî
    virtual void execute() = 0;

    // ³·ÏúÃüÁî
    virtual void undo() = 0;
};

#endif
