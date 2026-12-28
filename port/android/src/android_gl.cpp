/* OpenGL ES 3 for the game's OpenGL 3.3. The Direct3D 11 renderer runs on ES 3 already (ANGLE), so
 * its replacements in glad's table are used here as they are; this file adds what only the desktop's
 * driver or ANGLE gives. */
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include <SDL.h>
#include "PsyX/common/glad.h"
static int (SDLCALL *const sdl_attribute)(SDL_GLattr, int) = SDL_GL_SetAttribute;
#include "android_host.h"

/* In place of PsyX_render.h, which would include Android's own OpenGL headers over glad's */
#define EMULATOR_H
#define VRAM_WIDTH 1024
#define VRAM_HEIGHT 512
#define printf(...) ((void)0)     /* it names Direct3D */
#include "../../psycross/direct3d.cpp"
#undef printf

/* port/macos/src/inside_gl.c reads mapped buffers through this, which ES does not have */
static void APIENTRY get_buffer_sub_data(GLenum target, GLintptr offset, GLsizeiptr size, void *data)
{
    void *mapped = glMapBufferRange(target, offset, size, GL_MAP_READ_BIT);

    if (mapped != NULL)
    {
        memcpy(data, mapped, (size_t)size);
        glad_glUnmapBuffer(target);
    }
    else
    {
        memset(data, 0, (size_t)size);
    }
}

int android_load_gl(void)
{
    if (!port_direct3d_load())
    {
        SDL_Log("[rewraithed] OpenGL ES: %s", SDL_GetError());
        return 0;
    }
    glad_glGetBufferSubData = get_buffer_sub_data;
    SDL_Log("[rewraithed] %s, %s", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION));
    return 1;
}

/* PsyCross asks for OpenGL 3.3 core, then for lower versions */
int android_gl_attribute(SDL_GLattr attribute, int value)
{
    switch (attribute)
    {
    case SDL_GL_CONTEXT_PROFILE_MASK: value = SDL_GL_CONTEXT_PROFILE_ES; break;
    case SDL_GL_CONTEXT_MAJOR_VERSION: value = 3; break;
    case SDL_GL_CONTEXT_MINOR_VERSION: value = 0; break;
    default: break;
    }
    return sdl_attribute(attribute, value);
}
