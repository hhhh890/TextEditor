#ifndef WORKSPACE_CONFIG_H
#define WORKSPACE_CONFIG_H

#include <filesystem>

class WorkspaceConfig {
public:
    // Resolve the default workspace against the process working directory
    // instead of a hard-coded absolute path, so the project stays portable.
    // Run the editor from the repository root to use <repo>\work.
    static std::filesystem::path getDefaultPath() {
        return std::filesystem::current_path() / "work";
    }
};

#endif
