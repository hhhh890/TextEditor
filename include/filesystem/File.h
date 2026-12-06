#ifndef FILE_H
#define FILE_H

#include "filesystem/FileSystemComponent.h"

class File : public FileSystemComponent {
private:
    std::string name;

public:
    explicit File(const std::string& name);

    const std::string& getName() const override;

    void display(
        const std::string& prefix,
        bool isLast
    ) const override;

    bool isDirectory() const override;
};

#endif