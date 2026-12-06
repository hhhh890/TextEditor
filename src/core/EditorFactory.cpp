#include "core/EditorFactory.h"

#include "core/TextEditor.h"
#include "decorator/ModifiedEditorDecorator.h"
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
    const std::filesystem::path& path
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
        return std::make_unique<XmlEditor>();
    }
    if (extension == ".txt") {
        std::unique_ptr<ITextEditor> textEditor =
            std::make_unique<TextEditor>();
        return std::make_unique<ModifiedEditorDecorator>(
            std::move(textEditor)
        );
    }

    throw std::runtime_error(
        "Unsupported editor file type: " + extension
    );
}
