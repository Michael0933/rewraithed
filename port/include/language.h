/* The language of the menus, hints, subtitles and loading screen (port/src/language.c). */
#ifndef REWRAITHED_LANGUAGE_H
#define REWRAITHED_LANGUAGE_H

/* The port's own texts. They come after those of the game, so the first one is LOCALSTR_NUM_ITEMS. */
enum
{
    TEXT_GAME = 110, TEXT_CONTROLS, TEXT_LAYOUT, TEXT_MODERN, TEXT_CLASSIC, TEXT_SENSITIVITY, TEXT_INVERT_X, TEXT_INVERT_Y,
    TEXT_DAY_NIGHT, TEXT_SUBTITLES, TEXT_LANGUAGE, TEXT_ON, TEXT_OFF, TEXT_NO_FILES,
    TEXT_ACHIEVEMENTS, TEXT_SOUND, TEXT_VOICES, TEXT_ICONS, TEXT_KEYBOARD, TEXT_SKIP, TEXT_IMBUE, TEXT_HINTS,
    TEXT_COUNT
};

/* the language of the settings, or the one of the player's Remaster in Steam (pc_main.c) */
void port_language_start(void);

/* Changes to a language (LANGUAGE_*): 0 when it has no files. English needs none. */
int port_language_use(int language);

/* LANGUAGE_*, with the numbers of language_t */
int port_language(void);

/* 0: there is only English */
int port_language_found(void);

/* a text of the game (localstr_t) in this language. `english` when it has none */
char *port_language_text(int id, char *english);

/* a text of the port (TEXT_*) in this language */
char *port_text(int id);

/* a language (LANGUAGE_*) by its own name. It stays until the next call */
char *port_language_name(int language);

#endif
