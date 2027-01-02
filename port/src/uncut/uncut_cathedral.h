/*
 * -uncut: the webs in the sounding pipes of the Silenced Cathedral (uncut_cathedral_pipes.c). The lock of the
 * Pinnacle asks for them (uncut_pinnacle_pipes.c), and its scene shows their rooms (uncut_pipe_views.h).
 */
#ifndef REWRAITHED_UNCUT_CATHEDRAL_H
#define REWRAITHED_UNCUT_CATHEDRAL_H

#include "uncut_stage.h"

#define CATHEDRAL_WEBS  9
#define CATHEDRAL_EVENT 9       /* of the seven rooms with a web, and of the one with the reed */
#define PIPE_WEB_ID     7480    /* UniqueID of the first web */

/* The room of web `i`. `variable` gets the one of the room's event CATHEDRAL_EVENT that is 1 when the web is gone. */
const char *cathedral_web(int i, int *variable);

/* Words that set variable `variable` of the room's event `event` to the number of webs that are gone. They leave `there`
 * of the stage at another room. */
void cathedral_count(Stage *s, int event, int variable);

/* The sound marker of a pipe, at its web. A script starts one of the three states, and the game goes on with it. A web in a pipe
 * lets the note waver an octave lower, with two sounds. */
enum { PIPE_CLEAR, PIPE_CHOKED, PIPE_CHOKED_TOO, WEB_BURNS, PIPE_SOUNDS };

/* the notes of the Pinnacle's four pipes. A marker has four sounds at most */
#define ORGAN_PIPES     PIPE_SOUNDS
extern const short organ_note[ORGAN_PIPES];

/* `note` is the pitch of the clear sound, from that of the disc's sample. `cathy38` is the disc's, with its bank. 1, or 0. */
int add_pipe_sounds(Drm *d, long id, const short at[3], int note, Drm *cathy38, Bank *bank, const Bank *cathy38Bank);

/* the note of the pipe with web `i` */
int cathedral_note(int i);

/* what a pipe does in this visit: a variable of its room */
enum { SILENT, CHOKES, CLEAR };

#define BURN_TIME       60      /* the frames of the web's clip, and a little more */

#define PIPE_CHOKES(marker) SOUND(marker, PIPE_CHOKED, ATTR_START), END, SOUND(marker, PIPE_CHOKED_TOO, ATTR_START), END
#define PIPE_ENDS_CHOKING(marker)   SOUND(marker, PIPE_CHOKED, ATTR_STOP), END, SOUND(marker, PIPE_CHOKED_TOO, ATTR_STOP), END
#define PIPE_CLEARS(marker) PIPE_ENDS_CHOKING(marker), SOUND(marker, PIPE_CLEAR, ATTR_START), END

/* 1 after the valve in the Pinnacle's niche: a variable of cathy56, for a stage whose room `there` it is */
#define PINNACLE_EVENT  4
#define PIPES_STARTED   VARIABLE(EVENT_THERE(PINNACLE_EVENT), 0)

/* The same for its organ: the hunt is over, and the pipes are clear. Then for the ending (uncut_ending.h), 0 in older saves */
#define PINNACLE_END    3
#define ORGAN_SOUNDED   VARIABLE(EVENT_THERE(PINNACLE_END), 0)
#define ENDING_PLAYED   VARIABLE(EVENT_THERE(PINNACLE_END), 4)

/* The ending starts, in a room with a web or in cathy56: a condition, with cathy56 as `there`. `webs` is
 * a variable with the number of webs that are gone. Without the ending's rooms only the organ sounds, one time */
#define ENDING_STARTS(webs) \
    webs, NUM(CATHEDRAL_WEBS), AND, IS(PIPES_STARTED, 1), IS(ENDING_PLAYED, 0), HE_IS_HERE, IN_MATERIAL

/* UniqueIDs of those who come in its scene. A save has a place for the dead up to 6655. Nobody can kill the scene's other objects */
#define VAMPIRES        4
#define VAMPIRE_ID      6648

#endif
