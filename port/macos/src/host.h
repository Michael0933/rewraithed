/* The functions of host.cpp that the game calls (inside.c, inside_gl.c). It also calls SDL, OpenGL
 * and port/linux/src/win32.c. */
#ifndef REWRAITHED_MACOS_HOST_H
#define REWRAITHED_MACOS_HOST_H

#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

void host_current_folder(char *out, int size);
int host_dup2(int from, int to);
void host_local_time(long long time, int *fields);     /* the first nine of struct tm */
void host_keyboard(unsigned char *keys);
int host_audio_open(const void *want, void *have, int callback);
void host_audio_close(int device);
int host_audio_wait(void);                      /* bytes that SDL wants, 0 at the end */
void host_audio_done(const void *samples);
int host_show_picture(struct SDL_Window *window, const void *pixels, int w, int h);     /* RGB888 */
void host_shader_source(unsigned shader, const char *text);
void *host_spawn(char *line);
int host_crack_url(const wchar_t *url, wchar_t *host, int hostSize, wchar_t *path, int pathSize, int *port);

#ifdef __cplusplus
}
#endif

#endif
