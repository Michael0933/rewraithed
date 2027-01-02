/*
 * The language of the menus, hints, subtitles and loading screen. The voices have their own (voices.c).
 *
 *  - The texts are lines of the player's own Remaster (subtitle_files.c). Its list has the
 *    order of the game's own (localstr_t), with a few more lines between.
 *  - The words below are the port's own texts, and what that list does not have, which is
 *    mostly about the memory card.
 *  - A text that is in neither of them stays English.
 *
 * localstr_get and localstr_get_language ask here (LOCALSTR.c, fixups). The name of a save
 * stays the disc's, so the saves are the same in all languages (mcardx.c, fixup).
 */
#include "common.h"
#include "Game/LOCAL/LOCALSTR.h"

#include "language.h"
#include "settings.h"
#include "small_text.h"
#include "subtitle_files.h"

#include <stdio.h>
#include <string.h>

enum
{
    TEXT_SIZE = 120,        /* EVENT_ProcessHints has room for 127 letters */
    NONE = -1               /* no line in the Remaster's list */
};

#define COUNT(array) ((int)(sizeof(array) / sizeof((array)[0])))

/* The first line of the Remaster's list for the game's texts from `id` on. "Done" only leaves a
 * page, so it is "back": the Remaster's own word is that of a finished task in German. */
static const struct { short id, line; } places[] =
{
    { 0, 0 }, { LOCALSTR_done, 3 }, { LOCALSTR_exit_game, 15 }, { LOCALSTR_vibration_on, 53 }, { LOCALSTR_voice, 57 }, { LOCALSTR_Hint0, 181 }, { LOCALSTR_EndOfHintStrings, NONE }
};

/* The port's texts, and those of the game that the Remaster's list does not have. The order of
 * `text` is that of LANGUAGE_*. NULL: the text comes from the game, or from the line. */
static const struct { short id, line; char *text[LANGUAGE_COUNT]; } words[] =
{
    { LOCALSTR_format_card, NONE, { NULL, "formater la carte mémoire", "speicherkarte formatieren", "formatta la memory card", "formatear la tarjeta de memoria" } },
    { LOCALSTR_accessing_card, NONE, { NULL, "lecture de la carte mémoire dans l'emplacement 1", "speicherkarte in steckplatz 1 wird gelesen",
        "lettura della memory card nell'ingresso 1", "leyendo la tarjeta de memoria de la ranura 1" } },
    { LOCALSTR_do_not_remove_card, NONE, { NULL, "ne retirez pas la carte mémoire de l'emplacement 1", "speicherkarte nicht aus steckplatz 1 entfernen",
        "non rimuovere la memory card dall'ingresso 1", "no retires la tarjeta de memoria de la ranura 1" } },
    { LOCALSTR_formatting, NONE, { NULL, "formatage de la carte mémoire", "speicherkarte wird formatiert", "formattazione della memory card", "formateando la tarjeta de memoria" } },
    { LOCALSTR_insert_card, NONE, { NULL, "insérez une carte mémoire dans l'emplacement 1", "bitte speicherkarte in steckplatz 1 einsetzen",
        "inserisci una memory card nell'ingresso 1", "inserta una tarjeta de memoria en la ranura 1" } },
    { LOCALSTR_insert_card_free, NONE, { NULL, "insérez une carte mémoire avec au moins 3 blocs libres dans l'emplacement 1",
        "bitte speicherkarte mit mindestens 3 freien blöcken in steckplatz 1 einsetzen",
        "inserisci una memory card con almeno 3 blocchi liberi nell'ingresso 1",
        "inserta una tarjeta de memoria con al menos 3 bloques libres en la ranura 1" } },
    { LOCALSTR_invalid_card, NONE, { NULL, "carte mémoire non valide", "ungültige speicherkarte", "memory card non valida", "tarjeta de memoria no válida" } },
    { LOCALSTR_no_card, NONE, { NULL, "aucune carte mémoire", "keine speicherkarte vorhanden", "nessuna memory card presente", "no hay tarjeta de memoria" } },
    { LOCALSTR_card_full, NONE, { NULL, "la carte mémoire est pleine", "speicherkarte ist voll", "la memory card è piena", "la tarjeta de memoria está llena" } },
    { LOCALSTR_card_not_enough_blocks, NONE, { NULL, "pas assez de blocs libres", "nicht genug freie blöcke", "blocchi liberi insufficienti", "no hay suficientes bloques libres" } },
    { LOCALSTR_query_overwrite, NONE, { NULL, "écraser la sauvegarde de la carte mémoire dans l'emplacement 1 ?",
        "spielstand auf der speicherkarte in steckplatz 1 überschreiben?",
        "sovrascrivere i dati salvati sulla memory card nell'ingresso 1?",
        "¿sobrescribir la partida guardada en la tarjeta de memoria de la ranura 1?" } },
    { LOCALSTR_try_card_again, NONE, { NULL, "réessayez ou insérez une autre carte mémoire", "bitte erneut versuchen oder andere speicherkarte einsetzen",
        "riprova o inserisci un'altra memory card", "inténtalo de nuevo o inserta otra tarjeta de memoria" } },
    { LOCALSTR_unformatted_card, NONE, { NULL, "carte mémoire non formatée", "unformatierte speicherkarte", "memory card non formattata", "tarjeta de memoria sin formatear" } },
    { LOCALSTR_warning_one, NONE, { NULL, "une sauvegarde de legacy of kain: soul reaver nécessite 3 blocs libres",
        "ein spielstand von legacy of kain: soul reaver braucht 3 freie blöcke",
        "un salvataggio di legacy of kain: soul reaver richiede 3 blocchi liberi",
        "una partida de legacy of kain: soul reaver necesita 3 bloques libres" } },
    { LOCALSTR_Hint52, NONE, { NULL, "chargement", "wird geladen", "caricamento", "cargando" } },
    { LOCALSTR_no_controller, NONE, { NULL, "aucune manette dans le port 1", "kein controller an anschluss 1", "nessun controller nella porta 1", "no hay mando en el puerto 1" } },
    { TEXT_GAME, NONE, { "game", "jeu", "spiel", "gioco", "juego" } },
    { TEXT_CONTROLS, NONE, { "controls", "commandes", "steuerung", "comandi", "controles" } },
    { TEXT_LAYOUT, NONE, { "layout", "configuration", "belegung", "configurazione", "esquema" } },
    { TEXT_MODERN, NONE, { "modern", "moderne", "modern", "moderna", "moderno" } },
    { TEXT_CLASSIC, NONE, { "classic", "classique", "klassisch", "classica", "clásico" } },
    { TEXT_SENSITIVITY, 307, { "sensitivity" } },
    { TEXT_INVERT_X, 309, { "invert horizontal" } },
    { TEXT_INVERT_Y, 308, { "invert vertical" } },
    { TEXT_DAY_NIGHT, 295, { "day/night cycle" } },
    { TEXT_SUBTITLES, 298, { "subtitles" } },
    { TEXT_LANGUAGE, 299, { "language" } },
    { TEXT_ON, 290, { "on" } },
    { TEXT_OFF, 291, { "off" } },
    { TEXT_NO_FILES, NONE, { "no files", "aucun fichier", "keine dateien", "nessun file", "sin archivos" } },
    { TEXT_ACHIEVEMENTS, NONE, { "achievements", "succès", "erfolge", "obiettivi", "logros" } },
    { TEXT_SOUND, NONE, { "sound", "son", "ton", "audio", "sonido" } },
    { TEXT_VOICES, NONE, { "voices", "voix", "sprachausgabe", "doppiaggio", "doblaje" } },
    { TEXT_ICONS, NONE, { "button icons", "icônes", "tastensymbole", "icone dei tasti", "iconos" } },
    { TEXT_KEYBOARD, 84, { "keyboard" } },
    { TEXT_SKIP, NONE, { "skip", "passer", "überspringen", "salta", "omitir" } },
    { TEXT_IMBUE, NONE, { "to imbue", "pour imprégner", "zum durchtränken", "per impregnare", "para impregnar" } },
    { TEXT_HINTS, 293, { "hints" } }
};

static int language, found;
static char texts[TEXT_COUNT][TEXT_SIZE];

int port_language(void)
{
    return language;
}

int port_language_found(void)
{
    return found;
}

char *port_language_text(int id, char *english)
{
    return ((language != LANGUAGE_ENGLISH) && ((unsigned)id < TEXT_COUNT) && (texts[id][0] != '\0')) ? texts[id] : english;
}

/* the row of a text in `words`, or -1 */
static int row_of(int id)
{
    int row = COUNT(words) - 1;

    while ((row >= 0) && (words[row].id != id))
    {
        row--;
    }

    return row;
}

char *port_text(int id)
{
    return port_language_text(id, words[row_of(id)].text[LANGUAGE_ENGLISH]);
}

char *port_language_name(int of)
{
    static const char *const names[LANGUAGE_COUNT] = { "english", "français", "deutsch", "italiano", "español" };
    static char name[16];

    strcpy(name, names[of]);
    port_font_text(name);

    return name;
}

/* --- the texts --- */

static int line_of(int id)
{
    int row = row_of(id), i = COUNT(places) - 1;

    if (row >= 0)
    {
        return words[row].line;
    }

    while (places[i].id > id)
    {
        i--;
    }

    return (places[i].line == NONE) ? NONE : places[i].line + id - places[i].id;
}

/* The button of "@ACT<sign>" as the font has it. Two of the game's hints have another one than the Remaster's. */
static const char *button(int id, char sign)
{
    static const char *const signs = "0123456789abcd";
    static const char *const buttons[] =
    {
        "^", "<", "|", ">", "}", "[", "{", "]", "\x12", "\x11", "\x12+\x14", "\x13", "\x16", "\x12/\x14"
    };
    const char *at = strchr(signs, sign);

    if ((id == LOCALSTR_Hint31) && (sign == '7'))
    {
        return "\x12+\x14 + ]";
    }

    if ((id == LOCALSTR_Hint34) && (sign == '5'))
    {
        return "}";
    }

    return ((sign != '\0') && (at != NULL)) ? buttons[at - signs] : "";
}

static void add(char *text, const char *piece)
{
    strncat(text, piece, TEXT_SIZE - 1 - strlen(text));
}

static void set_text(int id, const char *utf8)
{
    char line[512], *text = texts[id], *at;

    snprintf(line, sizeof(line), "%s", utf8);
    port_font_text(line);

    for (at = line; *at != '\0'; at++)
    {
        if (strncmp(at, "@act", 4) == 0)
        {
            add(text, button(id, at[4]));
            at += (at[4] == '\0') ? 3 : 4;
        }
        else if (*at != '%')        /* the menus print with it */
        {
            add(text, (char[]){ *at, '\0' });
        }
    }

    at = strrchr(text, ':');

    if ((at != NULL) && (at[1] == '\0'))
    {
        *at = '\0';
    }

    if ((id == LOCALSTR_press_start) && (text[0] != '\0'))
    {
        add(text, " start");        /* the Remaster has a picture of the button there */
    }
}

static void load_texts(void)
{
    FILE *file = subtitle_file_strings(language);
    char line[512];
    int number, i;

    memset(texts, 0, sizeof(texts));

    for (i = 0; i < COUNT(words); i++)
    {
        if (words[i].text[language] != NULL)
        {
            set_text(words[i].id, words[i].text[language]);
        }
    }

    for (number = 0; (file != NULL) && (fgets(line, sizeof(line), file) != NULL); number++)
    {
        for (i = 0; i < TEXT_COUNT; i++)
        {
            if (line_of(i) == number)
            {
                set_text(i, line);
            }
        }
    }

    if (file != NULL)
    {
        fclose(file);
    }
}

/* --- the choice --- */

int port_language_use(int wanted)
{
    if ((wanted != LANGUAGE_ENGLISH) && !subtitle_files_get(wanted))
    {
        return 0;
    }

    language = wanted;

    if (language != LANGUAGE_ENGLISH)
    {
        load_texts();
    }

    return 1;
}

void port_language_start(void)
{
    int wanted = (port_settings.language == LANGUAGE_AUTO) ? subtitle_files_language() : port_settings.language, i;

    found = 0;

    for (i = LANGUAGE_ENGLISH + 1; i < LANGUAGE_COUNT; i++)
    {
        found = found || subtitle_files_found(i);
    }

    if (!port_language_use(wanted))
    {
        printf("[rewraithed] the texts are English: %s needs the texts of Soul Reaver 1 & 2 Remastered\n", port_language_names[wanted]);
        port_language_use(LANGUAGE_ENGLISH);
    }
}
