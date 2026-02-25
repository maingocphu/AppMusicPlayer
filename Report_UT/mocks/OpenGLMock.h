#ifndef MOCK_OPENGL_H
#define MOCK_OPENGL_H

#include "gmock/gmock.h"
#include <GL/gl.h>

class MockOpenGL {
public:
    virtual ~MockOpenGL() = default;

    MOCK_METHOD(void, glGenTextures, (GLsizei n, GLuint *textures));
    MOCK_METHOD(void, glDeleteTextures, (GLsizei n, const GLuint *textures));
    MOCK_METHOD(void, glBindTexture, (GLenum target, GLuint texture));
    MOCK_METHOD(void, glTexParameteri, (GLenum target, GLenum pname, GLint param));
    MOCK_METHOD(void, glTexImage2D, (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels));
    MOCK_METHOD(void, glTexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels));
};

extern MockOpenGL* g_mockOpenGL;

#endif // MOCK_OPENGL_H
