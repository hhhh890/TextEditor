#ifndef WORKSPACE_CONFIG_H
#define WORKSPACE_CONFIG_H

#include <filesystem>

class WorkspaceConfig {
public:
    static const std::filesystem::path& getDefaultPath() {
        static const std::filesystem::path path =
            LR"(E:\cpp项目\c++文本编辑器\TextEditor\work)";

        return path;
    }
};

#endif