#ifndef FILE_SYSTEM_COMPONENT_H
#define FILE_SYSTEM_COMPONENT_H

#include <string>

class FileSystemComponent {
public:
    virtual ~FileSystemComponent() = default;

    virtual const std::string& getName() const = 0;

    virtual void display(
        const std::string& prefix,
        bool isLast
    ) const = 0;

    virtual bool isDirectory() const = 0;
};

#endif