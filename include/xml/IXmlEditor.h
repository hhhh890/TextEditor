#ifndef I_XML_EDITOR_H
#define I_XML_EDITOR_H

#include "core/IEditor.h"

#include <cstddef>
#include <string>

// A subtree that was removed from the document, together with the exact place
// it used to occupy. Undoable commands store this as their inverse data, so a
// deletion costs one subtree instead of one copy of the whole document.
struct DetachedNode {
    std::string parentId;
    std::size_t index = 0;
    std::string fragment;
};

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

    // Read and inverse primitives. Without these a command cannot describe its
    // own inverse and has to fall back to a whole-document snapshot.
    virtual std::string textOf(const std::string& elementId) const = 0;
    virtual DetachedNode detachElement(const std::string& elementId) = 0;
    virtual void reattach(const DetachedNode& node) = 0;
};

#endif
