#include "filesystem/File.h"

#include <iostream>

File::File(const std::string& name)
    : name(name) {
}

const std::string& File::getName() const {
    return name;
}

void File::display(
    const std::string& prefix,
    bool isLast
) const {
    std::cout << prefix
              << (isLast ? "©¸©¤©¤ " : "©À©¤©¤ ")
              << name << '\n';
}

bool File::isDirectory() const {
    return false;
}