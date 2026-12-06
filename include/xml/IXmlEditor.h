#ifndef I_XML_EDITOR_H
#define I_XML_EDITOR_H

#include "core/IEditor.h"

#include <string>

class IXmlEditor : public IEditor {
public:
    virtual void initializeEmpty() = 0;
    virtual void insertBefore(
        const std::string& tagName,
        const std::string& newId,
        const std::string& targetId,
        const std::string& text
    ) = 0;
    virtual void appendChild(
        const std::string& tagName,
        const std::string& newId,
        const std::string& parentId,
        const std::string& text
    ) = 0;
    virtual void editId(
        const std::string& oldId,
        const std::string& newId
    ) = 0;
    virtual void editText(
        const std::string& elementId,
        const std::string& text
    ) = 0;
    virtual void deleteElement(const std::string& elementId) = 0;
};

#endif
