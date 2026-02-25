#include "OpenGLMock.h"

MockOpenGL* g_mockOpenGL = nullptr;

extern "C" {

void glGenTextures(GLsizei n, GLuint *textures) {
    if (g_mockOpenGL) g_mockOpenGL->glGenTextures(n, textures);
    else if (n > 0 && textures) *textures = 1; // Default behavior
}

void glDeleteTextures(GLsizei n, const GLuint *textures) {
    if (g_mockOpenGL) g_mockOpenGL->glDeleteTextures(n, textures);
}

void glBindTexture(GLenum target, GLuint texture) {
    if (g_mockOpenGL) g_mockOpenGL->glBindTexture(target, texture);
}

void glTexParameteri(GLenum target, GLenum pname, GLint param) {
    if (g_mockOpenGL) g_mockOpenGL->glTexParameteri(target, pname, param);
}

void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels) {
    if (g_mockOpenGL) g_mockOpenGL->glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
}

void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels) {
    if (g_mockOpenGL) g_mockOpenGL->glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);
}

} // extern "C"
