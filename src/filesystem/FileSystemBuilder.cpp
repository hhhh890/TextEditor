#include "filesystem/FileSystemBuilder.h"
#include "filesystem/File.h"

#include <algorithm>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

std::unique_ptr<Directory> FileSystemBuilder::build(
    const fs::path& path
) {
    std::error_code ec;

    if (!fs::exists(path, ec) || ec) {
        throw fs::filesystem_error(
            "路径不存在或无法访问",
            path,
            ec ? ec : std::make_error_code(
                std::errc::no_such_file_or_directory
            )
        );
    }

    if (!fs::is_directory(path, ec) || ec) {
        throw std::invalid_argument("指定路径不是目录");
    }

    return buildDirectory(path);
}

std::unique_ptr<Directory> FileSystemBuilder::buildDirectory(
    const fs::path& path
) {
    auto directory = std::make_unique<Directory>(
        path.filename().string().empty()
            ? path.root_path().string()
            : path.filename().string()
    );

    std::vector<fs::directory_entry> entries;

    std::error_code ec;

    fs::directory_iterator it(
        path,
        fs::directory_options::skip_permission_denied,
        ec
    );

    if (ec) {
        throw fs::filesystem_error(
            "无法读取目录",
            path,
            ec
        );
    }

    const fs::directory_iterator end;

    while (it != end) {
        entries.push_back(*it);

        it.increment(ec);

        if (ec) {
            throw fs::filesystem_error(
                "遍历目录失败",
                path,
                ec
            );
        }
    }

    // 按名称排序
    std::sort(
        entries.begin(),
        entries.end(),
        [](const fs::directory_entry& a,
           const fs::directory_entry& b) {
            return a.path().filename().string()
                 < b.path().filename().string();
        }
    );

    for (const auto& entry : entries) {
        std::error_code typeError;

        // 符号链接暂时作为普通文件节点显示，不递归进入
        if (entry.is_symlink(typeError)) {
            directory->add(
                std::make_unique<File>(
                    entry.path().filename().string()
                )
            );
            continue;
        }

        if (typeError) {
            throw fs::filesystem_error(
                "无法读取文件类型",
                entry.path(),
                typeError
            );
        }

        if (entry.is_directory(typeError)) {
            if (typeError) {
                throw fs::filesystem_error(
                    "无法判断目录类型",
                    entry.path(),
                    typeError
                );
            }

            // 子目录：递归构建 Directory
            directory->add(
                buildDirectory(entry.path())
            );
        } else {
            if (typeError) {
                throw fs::filesystem_error(
                    "无法判断文件类型",
                    entry.path(),
                    typeError
                );
            }

            // 普通文件：创建 File
            directory->add(
                std::make_unique<File>(
                    entry.path().filename().string()
                )
            );
        }
    }

    return directory;
}