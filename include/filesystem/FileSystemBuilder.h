#ifndef FILE_SYSTEM_BUILDER_H
#define FILE_SYSTEM_BUILDER_H

#include "filesystem/Directory.h"

#include <filesystem>
#include <memory>

class FileSystemBuilder {
public:
    static std::unique_ptr<Directory> build(
        const std::filesystem::path& path
    );

private:
    static std::unique_ptr<Directory> buildDirectory(
        const std::filesystem::path& path
    );
};

#endif