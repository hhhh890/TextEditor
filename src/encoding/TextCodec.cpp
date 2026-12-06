#include "encoding/TextCodec.h"

#include <cstdint>
#include <stdexcept>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";

} // namespace

namespace TextCodec {

bool isValidUtf8(std::string_view text) noexcept {
    std::size_t i = 0;
    const std::size_t size = text.size();

    while (i < size) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);

        if (lead < 0x80) {
            ++i;
            continue;
        }

        std::size_t extra = 0;
        std::uint32_t code = 0;
        std::uint32_t minimum = 0;

        if ((lead & 0xE0) == 0xC0) {
            extra = 1;
            code = lead & 0x1Fu;
            minimum = 0x80;
        }
        else if ((lead & 0xF0) == 0xE0) {
            extra = 2;
            code = lead & 0x0Fu;
            minimum = 0x800;
        }
        else if ((lead & 0xF8) == 0xF0) {
            extra = 3;
            code = lead & 0x07u;
            minimum = 0x10000;
        }
        else {
            return false;
        }

        if (i + extra >= size) {
            return false;
        }

        for (std::size_t k = 1; k <= extra; ++k) {
            const unsigned char continuation =
                static_cast<unsigned char>(text[i + k]);
            if ((continuation & 0xC0) != 0x80) {
                return false;
            }
            code = (code << 6) | (continuation & 0x3Fu);
        }

        if (code < minimum) {
            return false; // overlong encoding
        }
        if (code > 0x10FFFF) {
            return false; // outside the Unicode range
        }
        if (code >= 0xD800 && code <= 0xDFFF) {
            return false; // lone surrogate
        }

        i += extra + 1;
    }

    return true;
}

std::string toUtf8(std::string_view raw) {
    if (raw.size() >= kUtf8Bom.size() &&
        raw.substr(0, kUtf8Bom.size()) == kUtf8Bom) {
        raw.remove_prefix(kUtf8Bom.size());
    }

    if (raw.empty()) {
        return {};
    }

    if (isValidUtf8(raw)) {
        return std::string(raw);
    }

#ifdef _WIN32
    const int byteCount = static_cast<int>(raw.size());

    const int wideLength = MultiByteToWideChar(
        CP_ACP,
        MB_ERR_INVALID_CHARS,
        raw.data(),
        byteCount,
        nullptr,
        0
    );
    if (wideLength <= 0) {
        throw std::runtime_error(
            "Document is neither valid UTF-8 nor decodable in the system "
            "code page."
        );
    }

    std::wstring wide(static_cast<std::size_t>(wideLength), L'\0');
    MultiByteToWideChar(
        CP_ACP,
        MB_ERR_INVALID_CHARS,
        raw.data(),
        byteCount,
        wide.data(),
        wideLength
    );

    const int utf8Length = WideCharToMultiByte(
        CP_UTF8,
        0,
        wide.data(),
        wideLength,
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (utf8Length <= 0) {
        throw std::runtime_error("Failed to transcode the document to UTF-8.");
    }

    std::string utf8(static_cast<std::size_t>(utf8Length), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        wide.data(),
        wideLength,
        utf8.data(),
        utf8Length,
        nullptr,
        nullptr
    );
    return utf8;
#else
    throw std::runtime_error(
        "Document is not valid UTF-8 and legacy encodings are not supported "
        "on this platform."
    );
#endif
}

} // namespace TextCodec
