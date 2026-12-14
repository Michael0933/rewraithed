/*
 * The US release's debug menu, rebuilt from the July 14 prototype's.
 *
 * The release keeps the debug menu's code (DEBUG_Menu, its line handlers,
 * Square + Circle opening it) but its main menu is empty. A fixup in
 * port/fixups.cmake gives standardMenu (Game/DEBUG.c) the prototype's lines;
 * the pages those lines open, and the actions the release left out (fog,
 * level select, reload, view VRAM), are here. Level select lines are
 * "action with line" lines, so the unit comes from the line itself rather
 * than from DEBUG.c's menu cursor.
 */
#if PORT_RETAIL

#include <string.h>

#include "common.h"
#include "Game/DEBUG.h"
#include "Game/GAMELOOP.h"
#include "Game/STREAM.h"
#include "Game/LIGHT3D.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"

extern DebugMenuLine standardMenu[];
extern unsigned long debugRazielFlags1;
extern unsigned long debugRazielFlags2;
extern long debugFogFar;
extern long debugFogNear;
extern long debugFogRed;
extern long debugFogGrn;
extern long debugFogBlu;
extern long debugHealthLevel;
extern long debugManaLevel;
extern int CameraCenterDelay;

void DEBUG_UpdateHealth(long *var);
void DEBUG_UpdateMana(long *var);
void RAZIEL_DebugHurtRaziel(void);

/* --- actions --- */

static long orgFogFar;
static long orgFogNear;
static long orgFogRed;
static long orgFogGrn;
static long orgFogBlu;

void port_debug_update_fog(long *var)
{
    StreamUnit *unit = FindStreamUnitFromLevel(gameTrackerX.level);

    (void)var;

    if (unit == NULL)
    {
        return;
    }

    gameTrackerX.level->holdFogFar = unit->TargetFogFar = gameTrackerX.level->fogFar = (unsigned short)debugFogFar;
    gameTrackerX.level->holdFogNear = unit->TargetFogNear = gameTrackerX.level->fogNear = (unsigned short)debugFogNear;

    *(int *)&gameTrackerX.level->backColorR = unit->FogColor = (debugFogBlu << 16) | (debugFogGrn << 8) | debugFogRed;

    LIGHT_CalcDQPTable(gameTrackerX.level);
}

void port_debug_fog_load(void)
{
    StreamUnit *unit = FindStreamUnitFromLevel(gameTrackerX.level);

    if (unit == NULL)
    {
        return;
    }

    orgFogFar = debugFogFar = unit->TargetFogFar;
    orgFogNear = debugFogNear = unit->TargetFogNear;
    orgFogBlu = debugFogBlu = (unit->FogColor >> 16) & 0xFF;
    orgFogGrn = debugFogGrn = (unit->FogColor >> 8) & 0xFF;
    orgFogRed = debugFogRed = unit->FogColor & 0xFF;
}

void port_debug_fog_restore(void)
{
    debugFogFar = orgFogFar;
    debugFogNear = orgFogNear;
    debugFogRed = orgFogRed;
    debugFogGrn = orgFogGrn;
    debugFogBlu = orgFogBlu;

    port_debug_update_fog(NULL);
}

void port_debug_reload_level(void)
{
    if (gameTrackerX.levelChange == 0)
    {
        if ((gameTrackerX.streamFlags & 0x200000))
        {
            SAVE_SaveGame();
        }

        gameTrackerX.gameFlags |= 0x1;

        SOUND_ResetAllSound();

        gameTrackerX.levelChange = 1;
        gameTrackerX.levelDone = 4;
    }

    gameTrackerX.gameMode = 0;
}

/* "CATHY 42": the unit's area is the line's first word, its number the
 * line's lower bound */
void port_debug_level_select(GameTracker *gt, DebugMenuLine *line)
{
    char name[32];
    size_t n;

    if (!(gt->controlCommand[0][1] & 0x80))
    {
        return;
    }

    n = strcspn(line->text, " \t\n");

    if (n >= sizeof(name))
    {
        n = sizeof(name) - 1;
    }

    memcpy(name, line->text, n);
    name[n] = '\0';

    if ((gameTrackerX.streamFlags & 0x200000))
    {
        SAVE_SaveGame();
    }

    GAMELOOP_RequestLevelChange(name, (short)line->lower, &gameTrackerX);

    gameTrackerX.levelDone = 4;
    gameTrackerX.gameMode = 0;
}

void port_debug_view_vram(void)
{
    gameTrackerX.gameMode = 7;
}

/* --- pages --- */

#define MENU(text, page)        {DEBUG_LINE_TYPE_MENU, 0, 0, text, (long *)(page), 0}
#define BIT(text, var, mask)    {DEBUG_LINE_TYPE_BIT, 0, 0, text, (long *)(var), mask}
#define ACTION(text, fn)        {DEBUG_LINE_TYPE_ACTION, 0, 0, text, (long *)(fn), 0}
#define UNIT(number, text)      {DEBUG_LINE_TYPE_ACTION_WITH_LINE, number, 0, text, (long *)port_debug_level_select, 0}
#define END                     {DEBUG_LINE_TYPE_ENDLIST, 0, 0, "", &gameTrackerX.debugFlags, 0}

extern DebugMenuLine port_levelSelectMenu[];
extern DebugMenuLine port_level2SelectMenu[];
extern DebugMenuLine port_bossAreasMenu[];
extern DebugMenuLine port_debugRazielMenu[];

DebugMenuLine port_fogMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    {DEBUG_LINE_TYPE_LONG, -1, 0x2CEC, "FOG FAR", &debugFogFar, (intptr_t)port_debug_update_fog},
    {DEBUG_LINE_TYPE_LONG, -1, 0x2CEC, "FOG NEAR", &debugFogNear, (intptr_t)port_debug_update_fog},
    {DEBUG_LINE_TYPE_LONG, 0, 0xFF, "FOG RED", &debugFogRed, (intptr_t)port_debug_update_fog},
    {DEBUG_LINE_TYPE_LONG, 0, 0xFF, "FOG GREEN", &debugFogGrn, (intptr_t)port_debug_update_fog},
    {DEBUG_LINE_TYPE_LONG, 0, 0xFF, "FOG BLUE", &debugFogBlu, (intptr_t)port_debug_update_fog},
    ACTION("RESTORE FOG", port_debug_fog_restore),
    END,
};

DebugMenuLine port_cameraMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    {DEBUG_LINE_TYPE_LONG, 0, 0x400, "Center Delay", (long *)&CameraCenterDelay, 0},
    BIT("Camera Override", &gameTrackerX.debugFlags2, 0x02000000),
    END,
};

DebugMenuLine port_debugHealthSystemMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("RAZIEL MENU...", port_debugRazielMenu),
    {DEBUG_LINE_TYPE_LONG, 1, 4, "HEALTH LEVEL", &debugHealthLevel, (intptr_t)DEBUG_UpdateHealth},
    {DEBUG_LINE_TYPE_LONG, 1, 6, "MANA LEVEL", &debugManaLevel, (intptr_t)DEBUG_UpdateMana},
    BIT("INVINCIBLE", &gameTrackerX.debugFlags2, 0x100000),
    ACTION("HURT RAZIEL", RAZIEL_DebugHurtRaziel),
    END,
};

DebugMenuLine port_debugSpecialAbilitiesMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("RAZIEL MENU...", port_debugRazielMenu),
    BIT("ALL", &debugRazielFlags1, 0x3F),
    BIT("PASS THROUGH BARRIERS", &debugRazielFlags1, 1),
    BIT("WALL CRAWLING", &debugRazielFlags1, 0xB),
    BIT("FORCE", &debugRazielFlags1, 0xF),
    BIT("SOUL REAVER", &debugRazielFlags1, 9),
    BIT("SWIM", &debugRazielFlags1, 0x1F),
    BIT("CONSTRICT", &debugRazielFlags1, 0x3F),
    END,
};

DebugMenuLine port_debugForgedAbilitiesMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("RAZIEL MENU...", port_debugRazielMenu),
    BIT("ALL", &debugRazielFlags1, 0x3FC00),
    BIT("Spectral Reaver", &debugRazielFlags1, 0x400),
    BIT("Material Reaver", &debugRazielFlags1, 0x800),
    BIT("Fire Reaver", &debugRazielFlags1, 0x8000),
    END,
};

DebugMenuLine port_debugGlyphAbilitiesMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("RAZIEL MENU...", port_debugRazielMenu),
    BIT("ALL", &debugRazielFlags1, 0x01FC0000),
    BIT("Sunlight Glyph", &debugRazielFlags1, 0x400000),
    BIT("Water Glyph", &debugRazielFlags1, 0x200000),
    BIT("Fire Glyph", &debugRazielFlags1, 0x800000),
    BIT("Stone Glyph", &debugRazielFlags1, 0x80000),
    BIT("Force Glyph", &debugRazielFlags1, 0x40000),
    BIT("Sound Glyph", &debugRazielFlags1, 0x100000),
    BIT("Plane Shift Glyph", &debugRazielFlags1, 0x01000000),
    END,
};

DebugMenuLine port_debugImbueSoulReaverMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("RAZIEL MENU...", port_debugRazielMenu),
    BIT("Hold Soul Reaver", &debugRazielFlags1, 8),
    BIT("Spectral Reaver", &debugRazielFlags2, 0x400),
    BIT("Material Reaver", &debugRazielFlags2, 0x800),
    BIT("Fire Reaver", &debugRazielFlags2, 0x8000),
    END,
};

DebugMenuLine port_debugRazielMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    MENU("HEALTH SYSTEM    ...", port_debugHealthSystemMenu),
    MENU("Special Abilities...", port_debugSpecialAbilitiesMenu),
    MENU("Forged  Abilities...", port_debugForgedAbilitiesMenu),
    MENU("Glyph   Abilities...", port_debugGlyphAbilitiesMenu),
    MENU("IMBUE SOUL REAVER...", port_debugImbueSoulReaverMenu),
    BIT("SHIFT ANY TIME", &debugRazielFlags1, 0x50),
    END,
};

static DebugMenuLine alukaMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "ALUKA 1"), UNIT(4, "ALUKA 4"), UNIT(6, "ALUKA 6"), UNIT(8, "ALUKA 8"),
    UNIT(12, "ALUKA 12"), UNIT(19, "ALUKA 19"), UNIT(27, "ALUKA 27"), UNIT(29, "ALUKA 29"),
    END,
};

static DebugMenuLine ashVillageMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "NIGHTA 1"), UNIT(2, "NIGHTA 2"), UNIT(4, "NIGHTA 4"), UNIT(3, "NIGHTB 3"), UNIT(5, "NIGHTB 5"),
    END,
};

static DebugMenuLine oracleMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(3, "ORACLE 3"), UNIT(5, "ORACLE 5"), UNIT(10, "ORACLE 10"), UNIT(13, "ORACLE 13"),
    UNIT(15, "ORACLE 15"), UNIT(17, "ORACLE 17"), UNIT(18, "ORACLE 18"), UNIT(22, "ORACLE 22"),
    END,
};

static DebugMenuLine pillarsMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(3, "Pillars 3"), UNIT(4, "Pillars 4"), UNIT(9, "Pillars 9"), UNIT(3, "Tompil 3"),
    END,
};

static DebugMenuLine silencedCathedralMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "Cathy 1"), UNIT(3, "Cathy 3"), UNIT(5, "Cathy 5"), UNIT(8, "Cathy 8"), UNIT(19, "Cathy 19"),
    UNIT(42, "Cathy 42"), UNIT(47, "Cathy 47"), UNIT(49, "Cathy 49"), UNIT(68, "Cathy 68"),
    END,
};

static DebugMenuLine skinnerMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "OUT 1"), UNIT(4, "OUT 4"), UNIT(7, "SKINNR 7"), UNIT(1, "SKINNR 1"), UNIT(9, "SKINNR 9"),
    END,
};

static DebugMenuLine stoneMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "STONE 1"), UNIT(5, "STONE 5"), UNIT(10, "STONE 10"),
    END,
};

static DebugMenuLine sunlightMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "FILL 1"), UNIT(1, "INTVALY 1"), UNIT(1, "SUNRM 1"), UNIT(1, "PISTON 1"), UNIT(1, "HTORM 1"),
    END,
};

static DebugMenuLine tombMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(2, "BOSS 2"), UNIT(1, "TOMB 1"), UNIT(1, "CONECTC 1"), UNIT(1, "Add 1"),
    END,
};

static DebugMenuLine waterMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "TOWER 1"), UNIT(7, "TOWER 7"),
    END,
};

static DebugMenuLine cityMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(2, "CITY 2"), UNIT(9, "CITY 9"), UNIT(14, "CITY 14"),
    END,
};

static DebugMenuLine cliffMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "CLIFF 1"),
    END,
};

static DebugMenuLine underMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "UNDER 1"),
    END,
};

static DebugMenuLine morlockMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "Mrlock 1"),
    END,
};

static DebugMenuLine hubAMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "Huba 1"), UNIT(6, "Huba 6"), UNIT(10, "Huba 10"),
    END,
};

static DebugMenuLine hubBMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "Hubb 1"),
    END,
};

static DebugMenuLine trainingMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(1, "Train 1"), UNIT(7, "Train 7"), UNIT(9, "Train 9"),
    END,
};

static DebugMenuLine darkEdenMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    UNIT(3, "Fire 3"),
    END,
};

static DebugMenuLine anteRoomsMenu[] = {
    MENU("Boss Menu...", port_bossAreasMenu),
    UNIT(12, "Skinnr 12"), UNIT(54, "Cathy 54"), UNIT(2, "Pillars 2"), UNIT(46, "Aluka 46"),
    UNIT(8, "Nightb 8"), UNIT(2, "Chrono 2"),
    END,
};

DebugMenuLine port_bossAreasMenu[] = {
    MENU("More Areas Menu...", port_level2SelectMenu),
    MENU("Anterooms...", anteRoomsMenu),
    UNIT(9, "Skinnr 9"), UNIT(55, "Cathy 55"), UNIT(1, "Pillars 1"), UNIT(6, "Aluka 6"),
    UNIT(3, "Nightb 3"), UNIT(1, "Chrono 1"),
    END,
};

DebugMenuLine port_level2SelectMenu[] = {
    MENU("AREA MENU...", port_levelSelectMenu),
    MENU("City...", cityMenu),
    MENU("Cliff...", cliffMenu),
    MENU("Under...", underMenu),
    MENU("Morlock...", morlockMenu),
    MENU("HubA...", hubAMenu),
    MENU("HubB...", hubBMenu),
    MENU("Training...", trainingMenu),
    MENU("Dark Eden...", darkEdenMenu),
    MENU("Boss Areas...", port_bossAreasMenu),
    END,
};

DebugMenuLine port_levelSelectMenu[] = {
    MENU("MAIN MENU...", standardMenu),
    ACTION("RELOAD CURRENT LEVEL", port_debug_reload_level),
    MENU("Aluka...", alukaMenu),
    MENU("Ash Village...", ashVillageMenu),
    MENU("Oracle's Cave...", oracleMenu),
    MENU("Pillars...", pillarsMenu),
    MENU("Silenced Cathedral...", silencedCathedralMenu),
    MENU("Skinner...", skinnerMenu),
    MENU("Stone Glyph...", stoneMenu),
    MENU("Sunlight Glyph... ", sunlightMenu),
    MENU("Tomb Of Seven...", tombMenu),
    MENU("Water Glyph...", waterMenu),
    MENU("More Areas..", port_level2SelectMenu),
    END,
};

#endif
