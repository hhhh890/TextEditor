#ifndef EDITOR_FACTORY_H
#define EDITOR_FACTORY_H

#include "core/IEditor.h"

#include <filesystem>
#include <memory>

class EditorFactory {
public:
    static std::unique_ptr<IEditor> create(
        const std::filesystem::path& path,
        AccessMode mode = AccessMode::ReadWrite
    );
    static bool isXmlFile(const std::filesystem::path& path);
};

#endif
