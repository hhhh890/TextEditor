#include "filesystem/Directory.h"

#include <iostream>
#include <stdexcept>

Directory::Directory(const std::string& name)
    : name(name) {
}

const std::string& Directory::getName() const {
    return name;
}

void Directory::add(
    std::unique_ptr<FileSystemComponent> component
) {
    if (!component) {
        throw std::invalid_argument("组件不能为空");
    }

    children.push_back(std::move(component));
}

bool Directory::isDirectory() const {
    return true;
}

void Directory::display(
    const std::string& prefix,
    bool isLast
) const {
    std::cout << prefix
              << (isLast ? "└── " : "├── ")
              << name << '\n';

    std::string nextPrefix =
        prefix + (isLast ? "    " : "│   ");

    for (std::size_t i = 0; i < children.size(); ++i) {
        bool childIsLast = (i == children.size() - 1);

        children[i]->display(nextPrefix, childIsLast);
    }
}