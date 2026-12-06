#ifndef TEXT_EDITOR_H
#define TEXT_EDITOR_H

#include "core/ITextEditor.h"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

class TextEditor : public ITextEditor {
private:
    std::vector<std::string> lines;
    bool modified = false;

public:
    void load(std::istream& input) override;
    void save(std::ostream& output) const override;
    void display(std::ostream& output) const override;

    void append(const std::string& text) override;
    void removeLastLine() override;
    void insert(int line, int column, const std::string& text) override;
    void remove(int line, int column, int length) override;
    void replace(
        int line,
        int column,
        int length,
        const std::string& text
    ) override;
    void show(int startLine, int endLine) const override;

    std::string eraseRange(int line, int column, int length) override;

    bool isModified() const override;
    void markSaved() override;
    void markModified() override;
    bool isReadOnly() const override;
    const std::vector<std::string>& getLines() const override;

    std::size_t lineCount() const override;
    std::string_view line(std::size_t index) const override;
};

#endif
