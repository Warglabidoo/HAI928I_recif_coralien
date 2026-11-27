#include "Texture.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

namespace {
constexpr uint32_t FOURCC_DXT1 = 0x31545844; // "DXT1"
constexpr uint32_t FOURCC_DXT3 = 0x33545844; // "DXT3"
constexpr uint32_t FOURCC_DXT5 = 0x35545844; // "DXT5"

uint32_t read32(const std::vector<unsigned char>& b, size_t offset) {
    uint32_t v;
    std::memcpy(&v, b.data() + offset, sizeof(v));
    return v; // little-endian, comme le format DDS
}
} // namespace

GLuint loadDDS(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        std::cerr << "[Texture] Impossible d'ouvrir " << path << "\n";
        return 0;
    }
    std::vector<unsigned char> buf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    constexpr size_t HEADER = 128; // "DDS " + 124 octets de header
    if (buf.size() < HEADER || std::memcmp(buf.data(), "DDS ", 4) != 0) {
        std::cerr << "[Texture] " << path << " n'est pas un DDS valide\n";
        return 0;
    }

    unsigned height = read32(buf, 12);
    unsigned width = read32(buf, 16);
    unsigned mipCount = read32(buf, 28);
    uint32_t fourCC = read32(buf, 84);
    if (mipCount == 0) mipCount = 1;

    GLenum format;
    unsigned blockSize;
    switch (fourCC) {
    case FOURCC_DXT1: format = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT; blockSize = 8; break;
    case FOURCC_DXT3: format = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT; blockSize = 16; break;
    case FOURCC_DXT5: format = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT; blockSize = 16; break;
    default:
        std::cerr << "[Texture] Format DDS non supporté dans " << path << "\n";
        return 0;
    }

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    size_t offset = HEADER;
    unsigned level = 0;
    for (; level < mipCount && (width || height); ++level) {
        size_t size = size_t((width + 3) / 4) * ((height + 3) / 4) * blockSize;
        if (offset + size > buf.size()) break; // fichier tronqué
        glCompressedTexImage2D(GL_TEXTURE_2D, level, format, width, height, 0, (GLsizei)size,
                               buf.data() + offset);
        offset += size;
        width = width > 1 ? width / 2 : 1;
        height = height > 1 ? height / 2 : 1;
    }

    if (level == 0) {
        glDeleteTextures(1, &tex);
        return 0;
    }

    // Sans ces paramètres, une texture avec un seul niveau est "incomplète" (noire)
    // car le filtre par défaut attend une chaîne de mipmaps complète.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, level - 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, level > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    return tex;
}

GLuint createTexture2D(int width, int height, GLenum internalFormat, GLenum format, GLenum type,
                       const void* data, bool mipmaps, GLint wrap) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, type, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    if (mipmaps) glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}

void deleteTexture(GLuint& tex) {
    if (tex) glDeleteTextures(1, &tex);
    tex = 0;
}
