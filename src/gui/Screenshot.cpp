#include "gui/Screenshot.h"

#include <GLFW/glfw3.h>

#include <cstdint>
#include <fstream>
#include <vector>

namespace {

void putUint16(std::ofstream& out, std::uint16_t value) {
    out.put(static_cast<char>(value & 0xFFu));
    out.put(static_cast<char>((value >> 8) & 0xFFu));
}

void putUint32(std::ofstream& out, std::uint32_t value) {
    out.put(static_cast<char>(value & 0xFFu));
    out.put(static_cast<char>((value >> 8) & 0xFFu));
    out.put(static_cast<char>((value >> 16) & 0xFFu));
    out.put(static_cast<char>((value >> 24) & 0xFFu));
}

} // namespace

namespace gui {

bool writeFramebufferBmp(const std::string& path, int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }

    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3u;
    const std::size_t padding = (4u - (rowBytes % 4u)) % 4u;
    const std::size_t imageBytes =
        (rowBytes + padding) * static_cast<std::size_t>(height);

    std::vector<unsigned char> pixels(
        rowBytes * static_cast<std::size_t>(height)
    );

    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    // Windows' GL/gl.h only exposes OpenGL 1.1, so GL_BGR is unavailable.
    // Read RGB and swap the channels into BMP's BGR order below.
    glReadPixels(
        0,
        0,
        width,
        height,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }

    const std::uint32_t dataOffset = 14u + 40u;

    out.put('B');
    out.put('M');
    putUint32(out, static_cast<std::uint32_t>(dataOffset + imageBytes));
    putUint16(out, 0);
    putUint16(out, 0);
    putUint32(out, dataOffset);

    putUint32(out, 40);
    putUint32(out, static_cast<std::uint32_t>(width));
    putUint32(out, static_cast<std::uint32_t>(height));
    putUint16(out, 1);   // planes
    putUint16(out, 24);  // bits per pixel
    putUint32(out, 0);   // BI_RGB, no compression
    putUint32(out, static_cast<std::uint32_t>(imageBytes));
    putUint32(out, 2835); // ~72 DPI
    putUint32(out, 2835);
    putUint32(out, 0);
    putUint32(out, 0);

    const unsigned char paddingBytes[3] = {0, 0, 0};
    std::vector<unsigned char> bgrRow(rowBytes);

    for (int y = 0; y < height; ++y) {
        const unsigned char* row =
            pixels.data() + static_cast<std::size_t>(y) * rowBytes;

        for (int x = 0; x < width; ++x) {
            const std::size_t offset = static_cast<std::size_t>(x) * 3u;
            bgrRow[offset + 0] = row[offset + 2];
            bgrRow[offset + 1] = row[offset + 1];
            bgrRow[offset + 2] = row[offset + 0];
        }

        out.write(
            reinterpret_cast<const char*>(bgrRow.data()),
            static_cast<std::streamsize>(rowBytes)
        );
        if (padding > 0) {
            out.write(
                reinterpret_cast<const char*>(paddingBytes),
                static_cast<std::streamsize>(padding)
            );
        }
    }

    out.flush();
    return static_cast<bool>(out);
}

} // namespace gui
