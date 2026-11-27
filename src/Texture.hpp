#pragma once
#include <GL/glew.h>
#include <string>

// Charge un .dds (DXT1/DXT3/DXT5, avec ou sans mipmaps). Retourne 0 en cas d'échec.
GLuint loadDDS(const std::string& path);

// Crée une texture 2D à partir de données CPU (utile pour des textures procédurales :
// bruit, splat maps, palettes...). Exemple : createTexture2D(w, h, GL_R32F, GL_RED, GL_FLOAT, data).
GLuint createTexture2D(int width, int height, GLenum internalFormat, GLenum format, GLenum type,
                       const void* data, bool mipmaps = true, GLint wrap = GL_REPEAT);

void deleteTexture(GLuint& tex);
