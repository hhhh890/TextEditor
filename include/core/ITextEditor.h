#ifndef I_TEXT_EDITOR_H
#define I_TEXT_EDITOR_H

#include "core/IEditor.h"
#include "view/ITextView.h"

#include <string>
#include <vector>

// A text buffer that can also be rendered: every text editor is a view.
class ITextEditor : public IEditor, public ITextView {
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

    // Erases `length` bytes starting at (line, column), crossing line breaks
    // freely (a newline counts as one byte). Returns the removed text, which is
    // exactly the inverse data a caller needs to restore the document.
    virtual std::string eraseRange(int line, int column, int length) = 0;

    virtual const std::vector<std::string>& getLines() const = 0;
};

#endif
