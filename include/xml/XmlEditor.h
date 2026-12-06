#ifndef XML_EDITOR_H
#define XML_EDITOR_H

#include "xml/IXmlEditor.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class XmlEditor : public IXmlEditor {
public:
    struct Element {
        std::string tagName;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string text;
        Element* parent = nullptr;
        std::vector<std::unique_ptr<Element>> children;
    };

private:
    std::unique_ptr<Element> root;
    std::unordered_map<std::string, Element*> elementsById;
    bool hasLogHeader = false;
    bool modified = false;

    void rebuildIndex();

public:
    XmlEditor();

    void load(std::istream& input) override;
    void save(std::ostream& output) const override;
    void display(std::ostream& output) const override;

    bool isModified() const override;
    void markSaved() override;
    void markModified() override;
    bool isReadOnly() const override;

    void initializeEmpty() override;
    void insertBefore(
        const std::string& tagName,
        const std::string& newId,
        const std::string& targetId,
        const std::string& text
    ) override;
    void appendChild(
        const std::string& tagName,
        const std::string& newId,
        const std::string& parentId,
        const std::string& text
    ) override;
    void editId(
        const std::string& oldId,
        const std::string& newId
    ) override;
    void editText(
        const std::string& elementId,
        const std::string& text
    ) override;
    void deleteElement(const std::string& elementId) override;

    std::string textOf(const std::string& elementId) const override;
    DetachedNode detachElement(const std::string& elementId) override;
    void reattach(const DetachedNode& node) override;
};

#endif
