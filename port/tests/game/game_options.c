/*
 * The pages "sound" and "game" of the options menu (game_options.c), in the game's own menu,
 * and the settings file that "game" changes.
 */
#include "common.h"
#include "Game/GAMEPAD.h"
#include "Game/LOCAL/LOCALSTR.h"
#include "Game/MENU/MENU.h"
#include "Game/MENU/MENUDEFS.h"
#include "Game/SOUND.h"
#include "../common/menu_page.h"

#include "game_options.h"
#include "settings.h"

#define PAUSE   6       /* gameMode */
#define LOUDEST 127     /* of gSfxVol, gMusicVol and gVoiceVol */

#include <string.h>
#include <unistd.h>

GameTracker gameTrackerX;
PortSettings port_settings;

static int pad;         /* it can vibrate */
static int uncut, updates, shown, noon;     /* the calls for the light, the cycle at the last one, and the calls for the clock */
static int files, voices, tries;        /* a bit for each language with voices, the one in use, and the calls that change it */
static char ini[] = "/tmp/game_options.XXXXXX";
static const char *path = ini;

const char *port_ini_path(void) { return path; }
int *port_daylight_option(void) { return uncut ? &port_settings.uncutDayNight : &port_settings.dayNight; }
void port_daylight_update(void) { updates++, shown = *port_daylight_option(); }
void SOUND_SetSfxVolume(int newVolume) { gameTrackerX.sound.gSfxVol = newVolume; }
void SOUND_SetMusicVolume(int newVolume) { gameTrackerX.sound.gMusicVol = newVolume; }
void SOUND_SetVoiceVolume(int newVolume) { gameTrackerX.sound.gVoiceVol = newVolume; }
void port_daylight_restore(void) { noon++; }
int port_subtitles_found(void) { return 1; }
int port_voices_found(void) { return files != 0; }
int port_voices(void) { return voices; }
int port_voices_use(int language)
{
    tries++;
    voices = (files & (1 << language)) ? language : voices;
    return (files & (1 << language)) != 0;
}
void port_font_text(char *text) { (void)text; }
unsigned long SndPlay(unsigned int sample) { (void)sample; return 0; }
void MENUFACE_ChangeStateRandomly(int index) { (void)index; }
int GAMEPAD_ControllerIsDualShock(void) { return pad; }
int GAMEPAD_DualShockEnabled(void) { return 1; }
void GAMEPAD_DisplayControllerStatus(int msgY) { (void)msgY; }

char *localstr_get(localstr_t id)
{
    switch (id)
    {
    case LOCALSTR_sound: return "sound";
    case LOCALSTR_music: return "music";
    case LOCALSTR_voice: return "speech";
    case LOCALSTR_vibration_on: return "vibration";
    case LOCALSTR_done: return "done";
    default: return ".";
    }
}

static menu_item_t *line(const char *text)
{
    int i;

    menu_build(&menu);

    for (i = 0; i < menu.nitems; i++)
    {
        if (strcmp(menu.items[i].text, text) == 0)
        {
            return &menu.items[i];
        }
    }

    return NULL;
}

static int press(const char *text, menu_ctrl_t ctrl)
{
    menu_item_t *item = line(text);

    CHECK(item != NULL);
    return item->fn(&gameTrackerX, item->parameter, ctrl);
}

/* The launcher changed the file while the game ran: of it, only the hints change. */
static void test_hints(void)
{
    static const menu_ctrl_t controls[] = { menu_ctrl_left, menu_ctrl_right, menu_ctrl_engage };
    static PortSettings file, before;
    int i;

    port_settings_defaults(&port_settings);
    port_settings_defaults(&file);
    file.vsync = file.subtitles = 0;
    CHECK(port_settings_save(&file, ini));

    for (i = 0; i < COUNT(controls); i++)
    {
        const int was = port_settings.hints;

        CHECK(was == !(i & 1));         /* on at first */
        port_settings_defaults(&before);
        CHECK(port_settings_load(&before, ini));
        CHECK(press(was ? "hints: on" : "hints: off", controls[i]) == 1);
        CHECK((port_settings.hints == !was) && port_settings.vsync && port_settings.subtitles);
        CHECK(line(was ? "hints: off" : "hints: on") != NULL);

        port_settings_defaults(&file);
        CHECK(port_settings_load(&file, ini));
        before.hints = !was;
        CHECK(memcmp(&file, &before, sizeof(file)) == 0);
    }

    CHECK((press("hints: off", menu_ctrl_up) == 0) && !port_settings.hints);
}

/* The launcher changed the file while the game ran. Its other settings stay, also the other game's cycle. */
static void test_switch(int withUncut)
{
    static const menu_ctrl_t controls[] = { menu_ctrl_left, menu_ctrl_right, menu_ctrl_engage };
    static PortSettings file, before;
    int *cycle, *other, i;

    uncut = withUncut;
    port_settings_defaults(&port_settings);
    port_settings_defaults(&file);
    CHECK(!file.dayNight && file.uncutDayNight);
    cycle = port_daylight_option();
    other = uncut ? &port_settings.dayNight : &port_settings.uncutDayNight;
    file.vsync = 0;
    file.controls = CONTROLS_CLASSIC;
    *(uncut ? &file.dayNight : &file.uncutDayNight) ^= 1;
    CHECK(port_settings_save(&file, ini));
    updates = 0;

    for (i = 0; i < COUNT(controls); i++)
    {
        int was = *cycle;
        int others = *other;

        CHECK(line(was ? "day/night cycle: on" : "day/night cycle: off") != NULL);
        port_settings_defaults(&before);
        CHECK(port_settings_load(&before, ini));
        CHECK(press(was ? "day/night cycle: on" : "day/night cycle: off", controls[i]) == 1);
        CHECK((*cycle == !was) && (*other == others) && port_settings.vsync);
        CHECK((updates == i + 1) && (shown == !was));
        CHECK(line(was ? "day/night cycle: off" : "day/night cycle: on") != NULL);

        port_settings_defaults(&file);
        CHECK(port_settings_load(&file, ini));
        *(uncut ? &before.uncutDayNight : &before.dayNight) = !was;
        CHECK(memcmp(&file, &before, sizeof(file)) == 0);
    }

    CHECK((press(*cycle ? "day/night cycle: on" : "day/night cycle: off", menu_ctrl_up) == 0) && (updates == i));
}

static int saved_voices(void)
{
    static PortSettings file;

    port_settings_defaults(&file);
    CHECK(port_settings_load(&file, ini) && (port_settings.voices == file.voices) && (port_settings.language == file.language));

    return file.voices;
}

/* a button of the pad: the line of the cursor after it */
static const char *key(menu_ctrl_t ctrl)
{
    gameTrackerX.controlCommand[0][1] = (ctrl == menu_ctrl_up) ? 1 : 2;
    menu_run(&menu);
    gameTrackerX.controlCommand[0][1] = 0;
    menu_build(&menu);

    return menu.items[menu.stack[menu.nmenus - 1].index].text;
}

static void test_sound(void)
{
    gSoundData *sound = &gameTrackerX.sound;

    port_settings_defaults(&port_settings);
    scenario = "the options have a page for the sound, and no slider";
    sound->gSfxVol = sound->gMusicVol = sound->gVoiceVol = LOUDEST;
    SHOWS_LINES("sound, controls, game, done");
    press_line("sound", menu_ctrl_engage);
    SHOWS_LINES("sound 10, music 10, speech 10, voices: no files, done");
    CHECK((menu.nmenus == 3) && (line("sound")->fn == NULL));
    CHECK(menu.stack[2].index == 1);

    scenario = "each slider changes its own volume";
    press_line("sound", menu_ctrl_left);
    SHOWS_LINES("sound 9, music 10, speech 10, voices: no files, done");
    CHECK((sound->gSfxVol < LOUDEST) && (sound->gMusicVol == LOUDEST) && (sound->gVoiceVol == LOUDEST));
    press_line("sound", menu_ctrl_right);
    press_line("music", menu_ctrl_left);
    SHOWS_LINES("sound 10, music 9, speech 10, voices: no files, done");
    CHECK((sound->gSfxVol == LOUDEST) && (sound->gMusicVol < LOUDEST) && (sound->gVoiceVol == LOUDEST));
    press_line("music", menu_ctrl_right);
    press_line("speech", menu_ctrl_left);
    SHOWS_LINES("sound 10, music 10, speech 9, voices: no files, done");
    CHECK((sound->gSfxVol == LOUDEST) && (sound->gMusicVol == LOUDEST) && (sound->gVoiceVol < LOUDEST));

    scenario = "the cursor stays on its row";
    menu.stack[2].index = 3;
    menu_build(&menu);
    CHECK(menu.stack[2].index == 3);

    scenario = "voices without files: the cursor goes past the row";
    CHECK(strcmp(key(menu_ctrl_down), "done") == 0);
    CHECK(strcmp(key(menu_ctrl_up), "speech 9") == 0);
    CHECK(tries == 0);

    scenario = "the voices have the languages with files, by their own names, and the choice is saved";
    files = (1 << LANGUAGE_ENGLISH) | (1 << LANGUAGE_FRENCH) | (1 << LANGUAGE_SPANISH);
    SHOWS_LINES("sound 10, music 10, speech 9, voices: english, done");
    CHECK(strcmp(key(menu_ctrl_down), "voices: english") == 0);
    press_line("voices", menu_ctrl_engage);
    SHOWS_LINES("sound 10, music 10, speech 9, voices: fran\xC3\xA7" "ais, done");
    CHECK(saved_voices() == LANGUAGE_FRENCH);
    press_line("voices", menu_ctrl_right);
    SHOWS_LINES("sound 10, music 10, speech 9, voices: espa\xC3\xB1ol, done");
    CHECK(saved_voices() == LANGUAGE_SPANISH);
    press_line("voices", menu_ctrl_right);
    CHECK((voices == LANGUAGE_ENGLISH) && (saved_voices() == LANGUAGE_ENGLISH));
    press_line("voices", menu_ctrl_left);
    CHECK(saved_voices() == LANGUAGE_SPANISH);

    scenario = "no copy works any more: English, and the row stays";
    files = 1 << LANGUAGE_ENGLISH;
    press_line("voices", menu_ctrl_right);
    SHOWS_LINES("sound 10, music 10, speech 9, voices: english, done");
    CHECK(saved_voices() == LANGUAGE_ENGLISH);
    CHECK(line("voices: english")->fn(&gameTrackerX, 0, menu_ctrl_up) == 0);

    scenario = "back from the sound to the options";
    press_line("done", menu_ctrl_engage);
    SHOWS_LINES("sound, controls, game, done");
}

/* The row of the vibration comes and goes above the cursor. */
static void test_pad(void)
{
    int *cursor = &menu.stack[1].index;

    scenario = "a pad that is plugged in, and out again, leaves the cursor on the controls";
    *cursor = 2;
    pad = 1;
    SHOWS_LINES("sound, vibration, controls, game, done");
    CHECK(strcmp(menu.items[*cursor].text, "controls") == 0);
    pad = 0;
    SHOWS_LINES("sound, controls, game, done");
    CHECK(strcmp(menu.items[*cursor].text, "controls") == 0);

    scenario = "the cursor on the sound has no row that moves";
    *cursor = 1;
    pad = 1;
    SHOWS_LINES("sound, vibration, controls, game, done");
    CHECK(*cursor == 1);
    pad = 0;
    lines();
}

int main(void)
{
    int f = mkstemp(ini);

    gameTrackerX.gameMode = PAUSE;
    CHECK(f >= 0);
    close(f);
    menu = (menu_t){ .opaque = &gameTrackerX, .nmenus = 1 };
    gameTrackerX.menu = &menu;
    menu_push(&menu, options_menu);
    test_sound();
    test_pad();

    scenario = "the page in the options";
    CHECK(press("game", menu_ctrl_engage) != 0);
    CHECK((menu.nmenus == 3) && (line("game")->fn == NULL));

    scenario = "the game without -uncut";
    test_switch(0);
    scenario = "with -uncut";
    test_switch(1);

    scenario = "the hints";
    test_hints();

    scenario = "a file that cannot be written: the choice counts for this game";
    path = "/no such folder/rewraithed.ini";
    uncut = 0;
    port_settings_defaults(&port_settings);
    CHECK(press("day/night cycle: off", menu_ctrl_engage) == 1);
    CHECK(port_settings.dayNight && shown);

    scenario = "the main menu: no room to change, and a new game starts at noon";
    CHECK(noon == 0);
    updates = 0;
    gameTrackerX.gameMode = 0;
    press("day/night cycle: on", menu_ctrl_engage);
    CHECK((noon == 1) && (updates == 0));

    scenario = "back to the options";
    press("done", menu_ctrl_engage);
    CHECK((menu.nmenus == 2) && (line("controls") != NULL));

    unlink(ini);
    puts("PASS game_options " VARIANT);

    return 0;
}
