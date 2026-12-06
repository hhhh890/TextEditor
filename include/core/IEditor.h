#ifndef I_EDITOR_H
#define I_EDITOR_H

#include <iosfwd>

// How a file is opened. A read-only editor rejects every mutation while
// keeping the same interface, so clients do not branch on the mode.
enum class AccessMode {
    ReadWrite,
    ReadOnly
};

class IEditor {
public:
    virtual ~IEditor() = default;

    virtual void load(std::istream& input) = 0;
    virtual void save(std::ostream& output) const = 0;
    virtual void display(std::ostream& output) const = 0;

    virtual bool isModified() const = 0;
    virtual void markSaved() = 0;
    virtual void markModified() = 0;

    // Whether this editor rejects mutations. It is a property of the opened
    // editor rather than of the client, so callers never pass the mode around.
    virtual bool isReadOnly() const = 0;
};

#endif
