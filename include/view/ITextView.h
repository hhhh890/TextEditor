#ifndef I_TEXT_VIEW_H
#define I_TEXT_VIEW_H

#include <cstddef>
#include <string_view>

// Read-only window onto a text document, meant for renderers.
//
// Deliberately narrow: it exposes lines, not the storage container, so a
// renderer cannot mutate the buffer and cannot depend on how it is stored.
// Decorative state (modified / read-only) lives on IEditor, not here.
class ITextView {
public:
    virtual ~ITextView() = default;

    virtual std::size_t lineCount() const = 0;

    // One line as UTF-8 bytes, without the trailing newline. The returned view
    // stays valid until the buffer is mutated.
    virtual std::string_view line(std::size_t index) const = 0;
};

#endif
