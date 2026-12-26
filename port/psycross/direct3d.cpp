/*
 * The Direct3D 11 renderer: PsyCross's OpenGL renderer, with ANGLE (libEGL.dll
 * and libGLESv2.dll next to the exe) making Direct3D 11 calls of its OpenGL ones.
 * For graphics cards whose OpenGL driver crashes, such as Intel's HD Graphics of
 * 2012 to 2014.
 *
 * ANGLE has OpenGL ES 3.0, not OpenGL 3.3. The few calls that differ are replaced
 * in glad's table when it is loaded, so the code that draws is the same for both.
 */
#include <stdio.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include <SDL.h>

#include "PsyX/PsyX_render.h"
#include "port/direct3d.h"

int g_port_direct3d;

static void (APIENTRY *clearDepthf)(GLfloat depth);
static PFNGLSHADERSOURCEPROC shaderSource;
static PFNGLTEXIMAGE2DPROC texImage2D;
static PFNGLDRAWARRAYSPROC drawArrays;
static bool lines;

static void APIENTRY clear_depth(GLdouble depth)
{
    clearDepthf((GLfloat)depth);
}

/* The shaders are GLSL 1.40, which reads the same in ES 3.00 but for the first
 * line, which has to be the first, and the precisions. */
static void APIENTRY shader_source(GLuint shader, GLsizei count, const GLchar *const *strings, const GLint *lengths)
{
    static const char version[] = "#version 140";
    static const char lowInt[] = "precision lowp  int;";
    std::string text;
    size_t at;

    for (GLsizei i = 0; i < count; i++)
    {
        if ((lengths != NULL) && (lengths[i] >= 0))
        {
            text.append(strings[i], lengths[i]);
        }
        else
        {
            text += strings[i];
        }
    }

    at = text.find(version);

    if (at != std::string::npos)
    {
        text = "#version 300 es\nprecision highp float;\nprecision highp int;\n" + text.substr(at + sizeof(version) - 1);
    }

    while ((at = text.find(lowInt)) != std::string::npos)
    {
        text.erase(at, sizeof(lowInt) - 1);
    }

    const GLchar *source = text.c_str();
    shaderSource(shader, 1, &source, NULL);
}

/* The VRAM texture is two bytes a pixel, kept as floats. ES cannot draw into
 * those; as bytes they are the same values. */
static void APIENTRY tex_image_2d(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height,
    GLint border, GLenum format, GLenum type, const void *pixels)
{
    texImage2D(target, level, (internalFormat == GL_RG32F) ? GL_RG8 : internalFormat, width, height, border, format,
        type, pixels);
}

/* the bound texture's pixels, read through a framebuffer */
static void APIENTRY get_tex_image(GLenum target, GLint level, GLenum format, GLenum type, void *pixels)
{
    static GLuint framebuffer;
    GLint texture = 0;
    GLint bound = 0;
    GLint width = 0;
    GLint height = 0;

    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &bound);

    if (framebuffer == 0)
    {
        glGenFramebuffers(1, &framebuffer);
        glad_glGetTexLevelParameteriv = (PFNGLGETTEXLEVELPARAMETERIVPROC)SDL_GL_GetProcAddress("glGetTexLevelParameterivANGLE");
    }

    if (glad_glGetTexLevelParameteriv != NULL)
    {
        glGetTexLevelParameteriv(target, level, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(target, level, GL_TEXTURE_HEIGHT, &height);
    }

    /* PsyCross reads textures of VRAM's size only */
    if ((width <= 0) || (height <= 0))
    {
        width = VRAM_WIDTH;
        height = VRAM_HEIGHT;
    }

    glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, target, texture, level);
    glReadPixels(0, 0, width, height, format, type, pixels);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, bound);
}

static void *APIENTRY map_buffer(GLenum target, GLenum access)
{
    GLint size = 0;

    glGetBufferParameteriv(target, GL_BUFFER_SIZE, &size);

    return glMapBufferRange(target, 0, size, (access == GL_READ_ONLY) ? GL_MAP_READ_BIT : GL_MAP_WRITE_BIT);
}

static void APIENTRY polygon_mode(GLenum face, GLenum mode)
{
    (void)face;
    lines = (mode == GL_LINE);
}

/* ES has no glPolygonMode: with GL_LINE, the edges of each triangle as lines */
static void APIENTRY draw_arrays(GLenum mode, GLint first, GLsizei count)
{
    static GLuint buffer;
    static GLsizei made;
    const GLsizei triangles = (first + count + 2) / 3;
    GLint bound = 0;

    if (!lines || (mode != GL_TRIANGLES) || (count < 3))
    {
        drawArrays(mode, first, count);
        return;
    }

    if (buffer == 0)
    {
        glGenBuffers(1, &buffer);
    }

    /* the vertex array's own */
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &bound);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer);

    if (triangles > made)
    {
        std::vector<GLuint> corners;

        for (GLuint i = 0; i < (GLuint)triangles * 3; i += 3)
        {
            const GLuint edges[] = { i, i + 1, i + 1, i + 2, i + 2, i };

            corners.insert(corners.end(), edges, edges + 6);
        }

        glBufferData(GL_ELEMENT_ARRAY_BUFFER, corners.size() * sizeof(GLuint), corners.data(), GL_STATIC_DRAW);
        made = triangles;
    }

    /* `first` is the first corner of a triangle: PsyCross draws nothing else */
    glDrawElements(GL_LINES, count / 3 * 6, GL_UNSIGNED_INT, (const void *)(first * 2 * sizeof(GLuint)));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bound);
}

int port_direct3d_prepare(char *problem, int size)
{
    static const char *const files[] = { "libGLESv2.dll", "libEGL.dll" };

    for (const char *file : files)
    {
        void *library = SDL_LoadObject(file);

        if (library == NULL)
        {
            SDL_snprintf(problem, size, "%s", file);
            return 0;
        }

        SDL_UnloadObject(library);
    }

    /* ANGLE, not the driver's own OpenGL ES */
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    SDL_InitSubSystem(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

    return 1;
}

int port_direct3d_load(void)
{
    GLint samples = 0;

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
    {
        return 0;
    }

    clearDepthf = (void (APIENTRY *)(GLfloat))SDL_GL_GetProcAddress("glClearDepthf");
    shaderSource = glad_glShaderSource;
    texImage2D = glad_glTexImage2D;
    drawArrays = glad_glDrawArrays;

    if ((clearDepthf == NULL) || (shaderSource == NULL) || (texImage2D == NULL) || (drawArrays == NULL))
    {
        return 0;
    }

    glad_glClearDepth = clear_depth;
    glad_glShaderSource = shader_source;
    glad_glTexImage2D = tex_image_2d;
    glad_glGetTexImage = get_tex_image;
    glad_glMapBuffer = map_buffer;
    glad_glPolygonMode = polygon_mode;
    glad_glDrawArrays = draw_arrays;

    glGetIntegerv(GL_SAMPLES, &samples);
    printf("[rewraithed] Direct3D 11 renderer, antialiasing samples: %d\n", samples);

    return 1;
}

void port_direct3d_failed(void)
{
    char message[512];

    SDL_snprintf(message, sizeof(message),
        "Direct3D 11 could not be started on this PC:\n%s\n\n"
        "Choose another Renderer in the launcher. Software works on every PC.", SDL_GetError());
    printf("[rewraithed] %s\n", message);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Rewraithed", message, NULL);
    exit(1);
}
