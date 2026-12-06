
#ifndef MODIFIED_EDITOR_DECORATOR_H
#define MODIFIED_EDITOR_DECORATOR_H

#include "decorator/EditorDecorator.h"

class ModifiedEditorDecorator : public EditorDecorator {
private:
    bool modified = false;

public:
    explicit ModifiedEditorDecorator(
        std::unique_ptr<ITextEditor> editor
    );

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

    bool isModified() const override;

    void markSaved() override;

    void markModified() override;
};

#endif
