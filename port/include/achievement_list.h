#ifndef PORT_ACHIEVEMENT_LIST_H
#define PORT_ACHIEVEMENT_LIST_H

/* The port's own achievements (port/src/achievement_list.c). They have nothing to do
 * with RetroAchievements (port/src/achievements.c). */

/* Their pictures (port/src/achievement_pictures.c): the emblems of the warp gates, the glyphs
 * of the glyph menu, and the medals of their altars. Then objects, April's Reaver, and the Spirit Glyph's medal. */
typedef enum
{
    PICTURE_GATE_UNDER3, PICTURE_GATE_OUT10, PICTURE_GATE_CATHY58, PICTURE_GATE_ADD6,
    PICTURE_GATE_HUBB4, PICTURE_GATE_ORACLE1, PICTURE_GATE_CHRONO17, PICTURE_GATE_CLFPIL3,
    PICTURE_GATE_HUBA8, PICTURE_GATE_STONE15, PICTURE_GATE_FILL3, PICTURE_GATE_CITY6,
    PICTURE_GATE_CATHY62, PICTURE_GLYPH_BLANK, PICTURE_GLYPH_FORCE, PICTURE_GLYPH_STONE,
    PICTURE_GLYPH_SOUND, PICTURE_GLYPH_WATER, PICTURE_GLYPH_FIRE, PICTURE_GLYPH_SUNLIGHT,
    PICTURE_GLYPH_SPIRIT, PICTURE_MEDAL_FIRE, PICTURE_MEDAL_SUNLIGHT, PICTURE_MEDAL_WATER,
    PICTURE_MEDAL_STONE, PICTURE_MEDAL_SOUND, PICTURE_MEDAL_FORCE, PICTURE_MELCHIAH, PICTURE_KAIN,
    PICTURE_ZEPHON, PICTURE_MORLOCK, PICTURE_RAHAB, PICTURE_DUMAH, PICTURE_WORSHIPPER,
    PICTURE_HEALTH, PICTURE_ENERGY, PICTURE_HUNTER, PICTURE_FLAME, PICTURE_SKINNER, PICTURE_RONIN,
    PICTURE_SLUAGH, PICTURE_REAVER_SUNLIGHT, PICTURE_REAVER_WATER, PICTURE_REAVER_STONE,
    PICTURE_REAVER_SPIRIT, PICTURE_REAVER_SOUND, PICTURE_REAVER_SPECTRAL, PICTURE_MEDAL_SPIRIT,
    PICTURE_COUNT
} AchievementPicture;

/* a row of the list of this mode, retail or -uncut */
typedef struct
{
    const char *title, *text;
    int points, hidden, unlocked;
    AchievementPicture picture;
} AchievementRow;

int port_achievement_list_rows(void);
AchievementRow port_achievement_list_row(int row);

/* why nothing unlocks in this session, or NULL */
const char *port_achievement_list_off(void);

/* each frame of play (cutscene_hooks.c) */
void port_achievement_list_frame(void);

/* the player enters a cheat code (DEBUG.c) */
void port_achievement_list_cheat(void);

#endif
