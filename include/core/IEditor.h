#ifndef I_EDITOR_H
#define I_EDITOR_H

#include <iosfwd>

class IEditor {
public:
    virtual ~IEditor() = default;

    virtual void load(std::istream& input) = 0;
    virtual void save(std::ostream& output) const = 0;
    virtual void display(std::ostream& output) const = 0;

    virtual bool isModified() const = 0;
    virtual void markSaved() = 0;
    virtual void markModified() = 0;
};

#endif
