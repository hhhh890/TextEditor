#ifndef DIRECTORY_H
#define DIRECTORY_H

#include "filesystem/FileSystemComponent.h"

#include <memory>
#include <vector>

class Directory : public FileSystemComponent {
private:
    std::string name;

    std::vector<std::unique_ptr<FileSystemComponent>> children;

public:
    explicit Directory(const std::string& name);

    const std::string& getName() const override;

    void add(std::unique_ptr<FileSystemComponent> component);

    void display(
        const std::string& prefix,
        bool isLast
    ) const override;

    bool isDirectory() const override;
};

#endif