#include "encoding/TextCodec.h"

#include <initializer_list>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::string bytes(std::initializer_list<unsigned char> values) {
    std::string result;
    result.reserve(values.size());
    for (unsigned char value : values) {
        result.push_back(static_cast<char>(value));
    }
    return result;
}

// UTF-8 for 中文
std::string utf8Chinese() {
    return bytes({0xE4, 0xB8, 0xAD, 0xE6, 0x96, 0x87});
}

// GBK for 中文
std::string gbkChinese() {
    return bytes({0xD6, 0xD0, 0xCE, 0xC4});
}

void testAcceptsValidUtf8() {
    require(TextCodec::isValidUtf8(""), "Empty text is valid UTF-8.");
    require(TextCodec::isValidUtf8("ascii"), "ASCII is valid UTF-8.");
    require(
        TextCodec::isValidUtf8(utf8Chinese()),
        "UTF-8 Chinese is valid."
    );
    require(
        TextCodec::toUtf8(utf8Chinese()) == utf8Chinese(),
        "Valid UTF-8 must pass through unchanged."
    );
}

void testRejectsMalformedUtf8() {
    require(
        !TextCodec::isValidUtf8(gbkChinese()),
        "GBK bytes are not valid UTF-8."
    );
    require(
        !TextCodec::isValidUtf8(bytes({0xE4, 0xB8})),
        "A truncated sequence is not valid."
    );
    require(
        !TextCodec::isValidUtf8(bytes({0xC0, 0x80})),
        "An overlong encoding is not valid."
    );
    require(
        !TextCodec::isValidUtf8(bytes({0xED, 0xA0, 0x80})),
        "A lone surrogate is not valid."
    );
    require(
        !TextCodec::isValidUtf8(bytes({0xFF})),
        "A stray 0xFF byte is not valid."
    );
}

void testStripsUtf8Bom() {
    const std::string withBom = bytes({0xEF, 0xBB, 0xBF}) + "abc";
    require(
        TextCodec::toUtf8(withBom) == "abc",
        "A leading UTF-8 BOM must be removed."
    );

    const std::string bomOnly = bytes({0xEF, 0xBB, 0xBF});
    require(
        TextCodec::toUtf8(bomOnly).empty(),
        "A file containing only a BOM becomes empty text."
    );
}

void testTranscodesLegacyInput() {
    const std::string legacy = gbkChinese() + "\n" + "tail";
    const std::string expected = utf8Chinese() + "\n" + "tail";

#ifdef _WIN32
    require(
        TextCodec::toUtf8(legacy) == expected,
        "Legacy CP936 input must be transcoded to UTF-8 and keep newlines."
    );
    require(
        TextCodec::isValidUtf8(TextCodec::toUtf8(legacy)),
        "Transcoding must always produce valid UTF-8."
    );
#else
    bool rejected = false;
    try {
        (void)TextCodec::toUtf8(legacy);
    }
    catch (const std::runtime_error&) {
        rejected = true;
    }
    require(
        rejected,
        "Without a legacy code page, undecodable input must be rejected."
    );
#endif
}

void testEmptyInput() {
    require(
        TextCodec::toUtf8("").empty(),
        "Empty input stays empty."
    );
}

} // namespace

int main() {
    testAcceptsValidUtf8();
    testRejectsMalformedUtf8();
    testStripsUtf8Bom();
    testTranscodesLegacyInput();
    testEmptyInput();
    return 0;
}
