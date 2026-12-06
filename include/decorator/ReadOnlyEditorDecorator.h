#ifndef READ_ONLY_EDITOR_DECORATOR_H
#define READ_ONLY_EDITOR_DECORATOR_H

#include "decorator/EditorDecorator.h"

#include <string>

// Rejects every operation that would change the buffer or write the file while
// leaving all reads untouched.
//
// This is what a decorator is actually for: the client keeps using ITextEditor
// and does not branch on the mode, yet the behaviour is added dynamically by
// wrapping the editor once.
class ReadOnlyEditorDecorator : public EditorDecorator {
public:
    explicit ReadOnlyEditorDecorator(std::unique_ptr<ITextEditor> editor);

    bool isReadOnly() const override;

    void save(std::ostream& output) const override;

    void append(const std::string& text) override;
    void removeLastLine() override;
    void insert(
        int line,
        int column,
        const std::string& text
    ) override;
    void remove(
        int line,
        int column,
        int length
    ) override;
    void replace(
        int line,
        int column,
        int length,
        const std::string& text
    ) override;

    std::string eraseRange(int line, int column, int length) override;
};

#endif
