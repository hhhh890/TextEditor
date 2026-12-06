#include "core/EditorFactory.h"

#include "core/TextEditor.h"
#include "decorator/ReadOnlyEditorDecorator.h"
#include "xml/XmlEditor.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

bool EditorFactory::isXmlFile(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        }
    );
    return extension == ".xml";
}

std::unique_ptr<IEditor> EditorFactory::create(
    const std::filesystem::path& path,
    AccessMode mode
) {
    std::string extension = path.extension().string();
    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        }
    );

    if (extension == ".xml") {
        if (mode == AccessMode::ReadOnly) {
            throw std::runtime_error(
                "Read-only mode is not supported for XML documents yet."
            );
        }
        return std::make_unique<XmlEditor>();
    }
    if (extension == ".txt") {
        std::unique_ptr<ITextEditor> textEditor =
            std::make_unique<TextEditor>();

        if (mode == AccessMode::ReadOnly) {
            return std::make_unique<ReadOnlyEditorDecorator>(
                std::move(textEditor)
            );
        }

        return textEditor;
    }

    throw std::runtime_error(
        "Unsupported editor file type: " + extension
    );
}
