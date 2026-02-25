// Fake OpenGL stubs to satisfy linker for unit tests
#include <cstdint>

typedef unsigned int GLuint;
typedef unsigned int GLenum;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLubyte;
typedef void GLvoid;

extern "C" {

void glGenTextures(GLsizei n, GLuint* textures) {
    for (GLsizei i = 0; i < n; ++i) {
        textures[i] = i + 1; // Return fake texture IDs
    }
}

void glBindTexture(GLenum, GLuint) {}

void glTexParameteri(GLenum, GLenum, GLint) {}

void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*) {}

void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid*) {}

void glDeleteTextures(GLsizei, const GLuint*) {}

}
