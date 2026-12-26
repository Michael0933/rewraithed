/* Replaces PsyCross's glad.c in the game: glad's pointers hold the wrappers of the host's
 * functions. cmake/MacOS-game.cmake makes gl_functions.inc. */
#include <stdlib.h>
#include <string.h>

#include "PsyX/common/glad.h"

#include "host.h"

#define GL_FUNCTION(type, name) __typeof__(*(type)0) outside_##name; type glad_##name = outside_##name;
#include "gl_functions.inc"

static void *mapped;

/* A copy, only to read: OpenGL's own address is in the host. */
static void *map_buffer(GLenum target, GLenum access)
{
    GLint size = 0;

    (void)access;
    glGetBufferParameteriv(target, GL_BUFFER_SIZE, &size);
    if ((mapped = malloc((size_t)size)))
    {
        glGetBufferSubData(target, 0, size, mapped);
    }
    return mapped;
}

static GLboolean unmap_buffer(GLenum target)
{
    (void)target;
    free(mapped);
    mapped = NULL;
    return GL_TRUE;
}

static void shader_source(GLuint shader, GLsizei count, const GLchar *const *strings, const GLint *lengths)
{
    size_t size = 1;
    char *text;

    (void)lengths; /* PsyCross gives none */
    for (int i = 0; i < count; i++)
    {
        size += strlen(strings[i]);
    }
    text = calloc(1, size);
    for (int i = 0; i < count; i++)
    {
        strcat(text, strings[i]);
    }
    host_shader_source(shader, text);
    free(text);
}

PFNGLMAPBUFFERPROC glad_glMapBuffer = map_buffer;
PFNGLUNMAPBUFFERPROC glad_glUnmapBuffer = unmap_buffer;
PFNGLSHADERSOURCEPROC glad_glShaderSource = shader_source;

int outside_gladLoadGL(void);
int gladLoadGL(void) { return outside_gladLoadGL(); }

/* Only the Direct3D 11 renderer calls this, and only Windows has that renderer. */
int gladLoadGLLoader(GLADloadproc load)
{
    (void)load;
    return 0;
}
