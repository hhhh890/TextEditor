#include "xml/XmlEditor.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace {

bool isNameStart(char ch) {
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalpha(value) != 0 || ch == '_' || ch == ':';
}

bool isNameCharacter(char ch) {
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || ch == '_' || ch == ':' ||
           ch == '-' || ch == '.';
}

void validateName(const std::string& name) {
    if (name.empty() || !isNameStart(name.front())) {
        throw std::invalid_argument("Invalid XML name: " + name);
    }

    for (char ch : name) {
        if (!isNameCharacter(ch)) {
            throw std::invalid_argument("Invalid XML name: " + name);
        }
    }
}

std::string escapeXml(const std::string& value, bool attribute) {
    std::string escaped;
    for (char ch : value) {
        switch (ch) {
        case '&':
            escaped += "&amp;";
            break;
        case '<':
            escaped += "&lt;";
            break;
        case '>':
            escaped += "&gt;";
            break;
        case '"':
            escaped += attribute ? "&quot;" : "\"";
            break;
        case '\'':
            escaped += attribute ? "&apos;" : "'";
            break;
        default:
            escaped += ch;
            break;
        }
    }
    return escaped;
}

std::string decodeXml(const std::string& value) {
    std::string decoded;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '&') {
            decoded += value[i];
            continue;
        }

        const std::size_t end = value.find(';', i + 1);
        if (end == std::string::npos) {
            throw std::runtime_error("Unterminated XML entity.");
        }

        const std::string entity = value.substr(i, end - i + 1);
        if (entity == "&amp;") {
            decoded += '&';
        }
        else if (entity == "&lt;") {
            decoded += '<';
        }
        else if (entity == "&gt;") {
            decoded += '>';
        }
        else if (entity == "&quot;") {
            decoded += '"';
        }
        else if (entity == "&apos;") {
            decoded += '\'';
        }
        else {
            throw std::runtime_error("Unsupported XML entity: " + entity);
        }
        i = end;
    }
    return decoded;
}

std::string attributeValue(
    const std::vector<std::pair<std::string, std::string>>& attributes,
    const std::string& name
) {
    for (const auto& attribute : attributes) {
        if (attribute.first == name) {
            return attribute.second;
        }
    }
    return {};
}

void setAttribute(
    std::vector<std::pair<std::string, std::string>>& attributes,
    const std::string& name,
    const std::string& value
) {
    for (auto& attribute : attributes) {
        if (attribute.first == name) {
            attribute.second = value;
            return;
        }
    }
    attributes.emplace_back(name, value);
}

class XmlParser {
private:
    const std::string& source;
    std::size_t position = 0;
    std::unordered_set<std::string> ids;

    bool startsWith(const std::string& value) const {
        return source.compare(position, value.size(), value) == 0;
    }

    void skipWhitespace() {
        while (position < source.size() &&
               std::isspace(static_cast<unsigned char>(source[position]))) {
            ++position;
        }
    }

    std::string parseName() {
        if (position >= source.size() || !isNameStart(source[position])) {
            throw std::runtime_error("Expected an XML name.");
        }
        const std::size_t start = position++;
        while (position < source.size() &&
               isNameCharacter(source[position])) {
            ++position;
        }
        return source.substr(start, position - start);
    }

    std::string parseQuotedValue() {
        if (position >= source.size() || source[position] != '"') {
            throw std::runtime_error("XML attribute values must use double quotes.");
        }
        ++position;
        const std::size_t start = position;
        while (position < source.size() && source[position] != '"') {
            ++position;
        }
        if (position == source.size()) {
            throw std::runtime_error("Unterminated XML attribute value.");
        }
        const std::string value = decodeXml(
            source.substr(start, position - start)
        );
        ++position;
        return value;
    }

    std::unique_ptr<XmlEditor::Element> parseElement(
        XmlEditor::Element* parent
    ) {
        if (position >= source.size() || source[position] != '<' ||
            startsWith("</")) {
            throw std::runtime_error("Expected an XML opening element.");
        }
        ++position;

        auto element = std::make_unique<XmlEditor::Element>();
        element->parent = parent;
        element->tagName = parseName();

        while (true) {
            skipWhitespace();
            if (position >= source.size()) {
                throw std::runtime_error("Unterminated XML opening element.");
            }
            if (source[position] == '>') {
                ++position;
                break;
            }
            if (source[position] == '/') {
                throw std::runtime_error("Self-closing XML elements are unsupported.");
            }

            const std::string name = parseName();
            skipWhitespace();
            if (position >= source.size() || source[position] != '=') {
                throw std::runtime_error("Expected '=' after XML attribute name.");
            }
            ++position;
            skipWhitespace();
            const std::string value = parseQuotedValue();
            for (const auto& attribute : element->attributes) {
                if (attribute.first == name) {
                    throw std::runtime_error("Duplicate XML attribute: " + name);
                }
            }
            element->attributes.emplace_back(name, value);
        }

        const std::string id = attributeValue(element->attributes, "id");
        if (id.empty()) {
            throw std::runtime_error("Every XML element must have a non-empty id.");
        }
        if (!ids.insert(id).second) {
            throw std::runtime_error("Element ID already exists: " + id);
        }

        while (position < source.size()) {
            if (startsWith("</")) {
                position += 2;
                const std::string closingName = parseName();
                skipWhitespace();
                if (position >= source.size() || source[position] != '>') {
                    throw std::runtime_error("Malformed XML closing element.");
                }
                ++position;
                if (closingName != element->tagName) {
                    throw std::runtime_error(
                        "Mismatched closing element: " + closingName
                    );
                }
                return element;
            }

            if (source[position] == '<') {
                if (!element->text.empty()) {
                    throw std::runtime_error("Mixed XML content is unsupported.");
                }
                element->children.push_back(parseElement(element.get()));
                continue;
            }

            const std::size_t start = position;
            while (position < source.size() && source[position] != '<') {
                ++position;
            }
            const std::string value = decodeXml(
                source.substr(start, position - start)
            );
            const bool whitespaceOnly = value.find_first_not_of(" \t\r\n") ==
                                        std::string::npos;
            if (!whitespaceOnly) {
                if (!element->children.empty()) {
                    throw std::runtime_error("Mixed XML content is unsupported.");
                }
                element->text += value;
            }
        }

        throw std::runtime_error(
            "Unterminated XML element: " + element->tagName
        );
    }

public:
    explicit XmlParser(const std::string& source) : source(source) {
    }

    std::unique_ptr<XmlEditor::Element> parse(bool& logHeader) {
        if (source.compare(0, 5, "# log") == 0) {
            const std::size_t newline = source.find('\n');
            position = newline == std::string::npos
                ? source.size()
                : newline + 1;
            logHeader = true;
        }

        if (startsWith("<?xml")) {
            const std::size_t end = source.find("?>", position);
            if (end == std::string::npos) {
                throw std::runtime_error("Unterminated XML declaration.");
            }
            position = end + 2;
        }

        skipWhitespace();
        if (position == source.size()) {
            throw std::runtime_error("XML document has no root element.");
        }

        auto root = parseElement(nullptr);
        skipWhitespace();
        if (position != source.size()) {
            throw std::runtime_error("XML document must contain one root element.");
        }
        return root;
    }
};

void serializeElement(
    const XmlEditor::Element& element,
    std::ostream& output,
    std::size_t depth
) {
    const std::string indentation(depth * 2, ' ');
    output << indentation << '<' << element.tagName;
    for (const auto& attribute : element.attributes) {
        output << ' ' << attribute.first << "=\""
               << escapeXml(attribute.second, true) << '"';
    }

    if (element.children.empty()) {
        output << '>' << escapeXml(element.text, false)
               << "</" << element.tagName << ">\n";
        return;
    }

    output << ">\n";
    for (const auto& child : element.children) {
        serializeElement(*child, output, depth + 1);
    }
    output << indentation << "</" << element.tagName << ">\n";
}

void displayElement(
    const XmlEditor::Element& element,
    std::ostream& output,
    std::size_t depth
) {
    const std::string indentation(depth * 2, ' ');
    output << indentation << element.tagName << " [";
    for (std::size_t i = 0; i < element.attributes.size(); ++i) {
        if (i > 0) {
            output << ", ";
        }
        output << element.attributes[i].first << "=\""
               << element.attributes[i].second << '"';
    }
    output << "]\n";
    if (!element.text.empty()) {
        output << indentation << "  \"" << element.text << "\"\n";
    }
    for (const auto& child : element.children) {
        displayElement(*child, output, depth + 1);
    }
}

} // namespace

XmlEditor::XmlEditor() {
    initializeEmpty();
    markSaved();
}

void XmlEditor::load(std::istream& input) {
    const std::string source{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    };
    if (input.bad()) {
        throw std::runtime_error("Failed to read XML document.");
    }

    bool logHeader = false;
    XmlParser parser(source);
    std::unique_ptr<Element> parsedRoot = parser.parse(logHeader);
    root = std::move(parsedRoot);
    hasLogHeader = logHeader;
    rebuildIndex();
    markSaved();
}

void XmlEditor::save(std::ostream& output) const {
    if (hasLogHeader) {
        output << "# log\n";
    }
    output << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    serializeElement(*root, output, 0);
}

void XmlEditor::display(std::ostream& output) const {
    displayElement(*root, output, 0);
}

bool XmlEditor::isModified() const {
    return modified;
}

void XmlEditor::markSaved() {
    modified = false;
}

void XmlEditor::markModified() {
    modified = true;
}

bool XmlEditor::isReadOnly() const {
    return false;
}

void XmlEditor::initializeEmpty() {
    root = std::make_unique<Element>();
    root->tagName = "root";
    root->attributes.emplace_back("id", "root");
    hasLogHeader = false;
    rebuildIndex();
}

void XmlEditor::insertBefore(
    const std::string& tagName,
    const std::string& newId,
    const std::string& targetId,
    const std::string& text
) {
    validateName(tagName);
    if (newId.empty()) {
        throw std::invalid_argument("Element id cannot be empty.");
    }
    if (elementsById.find(newId) != elementsById.end()) {
        throw std::runtime_error("Element ID already exists: " + newId);
    }

    const auto targetIt = elementsById.find(targetId);
    if (targetIt == elementsById.end()) {
        throw std::runtime_error("Target element does not exist: " + targetId);
    }
    Element* target = targetIt->second;
    if (!target->parent) {
        throw std::runtime_error("Cannot insert before the root element.");
    }

    auto inserted = std::make_unique<Element>();
    inserted->tagName = tagName;
    inserted->attributes.emplace_back("id", newId);
    inserted->text = text;
    inserted->parent = target->parent;

    auto& siblings = target->parent->children;
    const auto position = std::find_if(
        siblings.begin(),
        siblings.end(),
        [target](const std::unique_ptr<Element>& child) {
            return child.get() == target;
        }
    );
    siblings.insert(position, std::move(inserted));
    rebuildIndex();
    markModified();
}

void XmlEditor::appendChild(
    const std::string& tagName,
    const std::string& newId,
    const std::string& parentId,
    const std::string& text
) {
    validateName(tagName);
    if (newId.empty()) {
        throw std::invalid_argument("Element id cannot be empty.");
    }
    if (elementsById.find(newId) != elementsById.end()) {
        throw std::runtime_error("Element ID already exists: " + newId);
    }
    const auto parentIt = elementsById.find(parentId);
    if (parentIt == elementsById.end()) {
        throw std::runtime_error("Parent element does not exist: " + parentId);
    }

    Element* parent = parentIt->second;
    if (!parent->text.empty()) {
        throw std::runtime_error(
            "Cannot append a child to an element containing text."
        );
    }
    auto child = std::make_unique<Element>();
    child->tagName = tagName;
    child->attributes.emplace_back("id", newId);
    child->text = text;
    child->parent = parent;
    parent->children.push_back(std::move(child));
    rebuildIndex();
    markModified();
}

void XmlEditor::editId(
    const std::string& oldId,
    const std::string& newId
) {
    const auto elementIt = elementsById.find(oldId);
    if (elementIt == elementsById.end()) {
        throw std::runtime_error("Element does not exist: " + oldId);
    }
    if (elementIt->second == root.get()) {
        throw std::runtime_error("Cannot edit the root element id.");
    }
    if (newId.empty()) {
        throw std::invalid_argument("Element id cannot be empty.");
    }
    if (elementsById.find(newId) != elementsById.end()) {
        throw std::runtime_error("Target ID already exists: " + newId);
    }

    setAttribute(elementIt->second->attributes, "id", newId);
    rebuildIndex();
    markModified();
}

void XmlEditor::editText(
    const std::string& elementId,
    const std::string& text
) {
    const auto elementIt = elementsById.find(elementId);
    if (elementIt == elementsById.end()) {
        throw std::runtime_error("Element does not exist: " + elementId);
    }
    if (!elementIt->second->children.empty() && !text.empty()) {
        throw std::runtime_error(
            "Cannot set text on an element containing child elements."
        );
    }
    elementIt->second->text = text;
    markModified();
}

void XmlEditor::deleteElement(const std::string& elementId) {
    const auto elementIt = elementsById.find(elementId);
    if (elementIt == elementsById.end()) {
        throw std::runtime_error("Element does not exist: " + elementId);
    }
    Element* element = elementIt->second;
    if (!element->parent) {
        throw std::runtime_error("Cannot delete the root element.");
    }

    auto& siblings = element->parent->children;
    const auto position = std::find_if(
        siblings.begin(),
        siblings.end(),
        [element](const std::unique_ptr<Element>& child) {
            return child.get() == element;
        }
    );
    siblings.erase(position);
    rebuildIndex();
    markModified();
}

std::string XmlEditor::textOf(const std::string& elementId) const {
    const auto elementIt = elementsById.find(elementId);
    if (elementIt == elementsById.end()) {
        throw std::runtime_error("Element does not exist: " + elementId);
    }
    return elementIt->second->text;
}

DetachedNode XmlEditor::detachElement(const std::string& elementId) {
    const auto elementIt = elementsById.find(elementId);
    if (elementIt == elementsById.end()) {
        throw std::runtime_error("Element does not exist: " + elementId);
    }

    Element* element = elementIt->second;
    if (!element->parent) {
        throw std::runtime_error("Cannot detach the root element.");
    }

    auto& siblings = element->parent->children;
    const auto position = std::find_if(
        siblings.begin(),
        siblings.end(),
        [element](const std::unique_ptr<Element>& child) {
            return child.get() == element;
        }
    );

    DetachedNode detached;
    detached.parentId = attributeValue(element->parent->attributes, "id");
    detached.index = static_cast<std::size_t>(
        std::distance(siblings.begin(), position)
    );

    std::ostringstream fragment;
    serializeElement(*element, fragment, 0);
    detached.fragment = fragment.str();

    siblings.erase(position);
    rebuildIndex();
    markModified();
    return detached;
}

void XmlEditor::reattach(const DetachedNode& node) {
    const auto parentIt = elementsById.find(node.parentId);
    if (parentIt == elementsById.end()) {
        throw std::runtime_error(
            "Parent element does not exist: " + node.parentId
        );
    }

    XmlParser parser(node.fragment);
    bool logHeader = false;
    std::unique_ptr<Element> subtree = parser.parse(logHeader);

    Element* parent = parentIt->second;
    if (!parent->text.empty()) {
        throw std::runtime_error(
            "Cannot attach a child to an element containing text."
        );
    }

    subtree->parent = parent;
    auto& siblings = parent->children;
    const std::size_t index = std::min(node.index, siblings.size());
    siblings.insert(
        siblings.begin() + static_cast<std::ptrdiff_t>(index),
        std::move(subtree)
    );
    rebuildIndex();
    markModified();
}

void XmlEditor::rebuildIndex() {
    elementsById.clear();
    if (!root) {
        return;
    }

    std::vector<Element*> pending{root.get()};
    while (!pending.empty()) {
        Element* element = pending.back();
        pending.pop_back();
        const std::string id = attributeValue(element->attributes, "id");
        if (id.empty()) {
            throw std::runtime_error("Every XML element must have an id.");
        }
        if (!elementsById.emplace(id, element).second) {
            throw std::runtime_error("Duplicate XML element id: " + id);
        }
        for (auto& child : element->children) {
            child->parent = element;
            pending.push_back(child.get());
        }
    }
}
