#ifndef I_TEXT_EDITOR_H
#define I_TEXT_EDITOR_H

#include "core/IEditor.h"

#include <string>
#include <vector>

class ITextEditor : public IEditor {
public:
    virtual void append(const std::string& text) = 0;
    virtual void removeLastLine() = 0;
    virtual void insert(int line, int column, const std::string& text) = 0;
    virtual void remove(int line, int column, int length) = 0;
    virtual void replace(
        int line,
        int column,
        int length,
        const std::string& text
    ) = 0;
    virtual void show(int startLine, int endLine) const = 0;
    virtual const std::vector<std::string>& getLines() const = 0;
};

#endif
