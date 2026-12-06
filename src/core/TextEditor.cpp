
#include "core/TextEditor.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

// 将包含换行符的字符串拆分成多行。
// 例如 "abc\ndef" -> {"abc", "def"}
// "abc\n" -> {"abc", ""}
static std::vector<std::string> splitLines(
    const std::string& text
) {
    std::vector<std::string> result;

    std::size_t start = 0;

    while (true) {
        std::size_t pos = text.find("\n", start);

        if (pos == std::string::npos) {
            result.push_back(text.substr(start));
            break;
        }

        result.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }

    return result;
}

void TextEditor::load(std::istream& input) {
    std::vector<std::string> loadedLines;
    std::string line;
    while (std::getline(input, line)) {
        loadedLines.push_back(line);
    }

    if (input.bad()) {
        throw std::runtime_error("Failed to read text document.");
    }
    lines.swap(loadedLines);
    modified = false;
}

void TextEditor::save(std::ostream& output) const {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) {
            output.put('\n');
        }
        output << lines[i];
    }
}

void TextEditor::display(std::ostream& output) const {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        output << i + 1 << ": " << lines[i] << '\n';
    }
}

// 追加一行
void TextEditor::append(const std::string& text) {
    lines.push_back(text);
    modified = true;
}

void TextEditor::removeLastLine() {
    if (lines.empty()) {
        throw std::out_of_range("没有可删除的行");
    }

    lines.pop_back();
    modified = true;
}

// 插入文本
void TextEditor::insert(
    int line,
    int column,
    const std::string& text
) {
    // 空文本不产生变化
    if (text.empty()) {
        return;
    }

    // 空文件只能在 1:1 插入
    if (lines.empty()) {
        if (line != 1 || column != 1) {
            throw std::out_of_range(
                "空文件只能在 1:1 位置插入"
            );
        }

        lines = splitLines(text);
        modified = true;
        return;
    }

    // 检查行号
    if (line < 1 || line > static_cast<int>(lines.size())) {
        throw std::out_of_range("行号越界");
    }

    std::string& target = lines[line - 1];

    // 检查列号：允许在最后一个字符之后插入
    if (column < 1 ||
        column > static_cast<int>(target.size()) + 1) {
        throw std::out_of_range("列号越界");
    }

    // 转换为 C++ 字符串下标
    std::size_t index = static_cast<std::size_t>(column - 1);

    // 保存插入位置前后的内容
    std::string prefix = target.substr(0, index);
    std::string suffix = target.substr(index);

    // 拆分待插入文本
    std::vector<std::string> inserted = splitLines(text);

    if (inserted.size() == 1) {
        target = prefix + inserted[0] + suffix;
        modified = true;
        return;
    }

    // 第一行接上原文本前缀
    inserted.front() = prefix + inserted.front();

    // 最后一行接上原文本后缀
    inserted.back() += suffix;

    // 用第一行替换原行
    target = inserted.front();

    // 将剩余行插入原行后面
    lines.insert(
        lines.begin() + line,
        inserted.begin() + 1,
        inserted.end()
    );
    modified = true;
}

// 删除字符，不允许跨行
void TextEditor::remove(
    int line,
    int column,
    int length
) {
    if (line < 1 || line > static_cast<int>(lines.size())) {
        throw std::out_of_range("行号越界");
    }

    if (length < 0) {
        throw std::invalid_argument("删除长度不能为负数");
    }

    std::string& target = lines[line - 1];

    if (column < 1 ||
        column > static_cast<int>(target.size()) + 1) {
        throw std::out_of_range("列号越界");
    }

    std::size_t index = static_cast<std::size_t>(column - 1);
    std::size_t count = static_cast<std::size_t>(length);

    if (count > target.size() - index) {
        throw std::out_of_range("删除长度超出行尾");
    }

    target.erase(index, count);
    if (count > 0) {
        modified = true;
    }
}

// 替换字符
void TextEditor::replace(
    int line,
    int column,
    int length,
    const std::string& text
) {
    if (line < 1 || line > static_cast<int>(lines.size())) {
        throw std::out_of_range("行号越界");
    }

    if (length < 0) {
        throw std::invalid_argument("替换长度不能为负数");
    }

    const std::string& target = lines[line - 1];

    if (column < 1 ||
        column > static_cast<int>(target.size()) + 1) {
        throw std::out_of_range("列号越界");
    }

    std::size_t index = static_cast<std::size_t>(column - 1);
    std::size_t count = static_cast<std::size_t>(length);

    if (count > target.size() - index) {
        throw std::out_of_range("替换长度超出行尾");
    }

    // 先删除，再在相同位置插入新文本
    remove(line, column, length);
    insert(line, column, text);
}

// 显示文本
void TextEditor::show(int startLine, int endLine) const {
    if (lines.empty()) {
        return;
    }

    if (startLine < 1 ||
        endLine < startLine ||
        endLine > static_cast<int>(lines.size())) {
        throw std::out_of_range("行号范围越界");
    }

    for (int i = startLine - 1; i < endLine; ++i) {
        std::cout << i + 1 << ": "
                  << lines[i] << "\n";
    }
}

// 修改状态由编辑器自己维护
bool TextEditor::isModified() const {
    return modified;
}

void TextEditor::markSaved() {
    modified = false;
}

void TextEditor::markModified() {
    modified = true;
}

bool TextEditor::isReadOnly() const {
    return false;
}

const std::vector<std::string>& TextEditor::getLines() const {
    return lines;
}

std::string TextEditor::eraseRange(int line, int column, int length) {
    if (length < 0) {
        throw std::invalid_argument("删除长度不能为负数");
    }
    if (line < 1 || line > static_cast<int>(lines.size())) {
        throw std::out_of_range("行号越界");
    }
    if (column < 1 ||
        column > static_cast<int>(lines[line - 1].size()) + 1) {
        throw std::out_of_range("列号越界");
    }
    if (length == 0) {
        return {};
    }

    std::string removed;
    std::size_t currentLine = static_cast<std::size_t>(line - 1);
    std::size_t currentIndex = static_cast<std::size_t>(column - 1);
    std::size_t remaining = static_cast<std::size_t>(length);

    while (remaining > 0) {
        std::string& current = lines[currentLine];
        const std::size_t available = current.size() - currentIndex;

        if (available > 0) {
            const std::size_t take = std::min(available, remaining);
            removed.append(current, currentIndex, take);
            current.erase(currentIndex, take);
            remaining -= take;
            if (remaining == 0) {
                break;
            }
        }

        // The cursor sits at the end of the line: consume the line break, which
        // merges the next line into this one.
        if (currentLine + 1 >= lines.size()) {
            throw std::out_of_range("删除范围超出文档末尾");
        }
        removed.push_back('\n');
        lines[currentLine] += lines[currentLine + 1];
        lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(currentLine + 1));
        --remaining;
    }

    modified = true;
    return removed;
}

std::size_t TextEditor::lineCount() const {
    return lines.size();
}

std::string_view TextEditor::line(std::size_t index) const {
    if (index >= lines.size()) {
        throw std::out_of_range("行号越界");
    }

    return std::string_view(lines[index]);
}