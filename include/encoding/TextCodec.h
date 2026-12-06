#ifndef TEXT_CODEC_H
#define TEXT_CODEC_H

#include <string>
#include <string_view>

// Normalises document bytes to UTF-8 at the file I/O boundary, so every layer
// above it (editors, commands, rendering) can assume UTF-8.
//
// Policy:
//   * a leading UTF-8 BOM is removed;
//   * bytes that already form valid UTF-8 are used unchanged;
//   * anything else is decoded as the system ANSI code page (CP936 on a
//     Chinese Windows install) and transcoded;
//   * on non-Windows platforms undecodable input is rejected, because no
//     legacy code page table is compiled in.
//
// Saving always writes UTF-8 without a BOM; the buffer is UTF-8 by invariant.
namespace TextCodec {

bool isValidUtf8(std::string_view text) noexcept;

// Returns UTF-8 text. Throws std::runtime_error when the input cannot be
// decoded.
std::string toUtf8(std::string_view raw);

} // namespace TextCodec

#endif
