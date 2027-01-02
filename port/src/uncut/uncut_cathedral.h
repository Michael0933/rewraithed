/*
 * -uncut: the webs in the sounding pipes of the Silenced Cathedral (uncut_cathedral_pipes.c). The lock of the
 * Pinnacle asks for them (uncut_pinnacle_pipes.c), and its scene shows their rooms (uncut_pipe_views.h).
 */
#ifndef REWRAITHED_UNCUT_CATHEDRAL_H
#define REWRAITHED_UNCUT_CATHEDRAL_H

#include "uncut_stage.h"

#define CATHEDRAL_WEBS  9
#define CATHEDRAL_EVENT 9       /* of the seven rooms with a web, and of the one with the reed */
#define PIPE_WEB_ID     7480    /* UniqueID of the first web, */
#define PIPE_SOUND_ID   7491    /* and of the first pipe's sound marker */

/* The room of web `i`. `variable` gets the one of the room's event CATHEDRAL_EVENT that is 1 when the web is gone. */
const char *cathedral_web(int i, int *variable);

/* Words that set variable `variable` of the room's event `event` to the number of webs that are gone. They leave `there`
 * of the stage at another room. */
void cathedral_count(Stage *s, int event, int variable);

/* The sound marker of a pipe, at its web. A web in a pipe lets the note waver an octave lower, with two sounds. The pipes of the
 * seven rooms have a fourth sound, the breath of a pipe that gets free. */
enum { PIPE_CLEAR, PIPE_CHOKED, PIPE_CHOKED_TOO, PIPE_SOUNDS, PIPE_BREATH = PIPE_SOUNDS };

/* the notes of the Pinnacle's four pipes. A marker has four sounds at most */
#define ORGAN_PIPES     4
extern const short organ_note[ORGAN_PIPES];

/* `note` is the pitch of the clear sound, from that of the disc's sample. `cathy38` is the disc's, with its bank. 1, or 0. */
int add_pipe_sounds(Drm *d, long id, const short at[3], int note, Drm *cathy38, Bank *bank, const Bank *cathy38Bank);

/* the note of the pipe with web `i` */
int cathedral_note(int i);

/* April's sound of a burning web gets a free number, in the object and in the bank of each room that has a web. The disc
 * has another sound and another wave with April's numbers. `april` is the bank of an April room with a web. 1, or 0. */
int name_web_sound(Drm *web);
int add_web_sound(Bank *bank, const Bank *april);

/* what a pipe does in this visit: a variable of its room, HEARD_AT and the one after it. PIPE_OPENS: its web burns, and it has no sound */
enum { SILENT, CHOKES, PIPE_OPENS, CLEAR };
#define HEARD_AT        3

/* The game moves the marker of a pipe in the seven rooms to a place beside Raziel (uncut_pipe_sound.c). This is as far as one hears it
 * there. The way through the rooms can be longer than the 16 bits of a place */
#define PIPE_REACH      6000

#define BURN_TIME       60      /* the frames of the web's clip, and a little more */

#define PIPE_CHOKES(marker) SOUND(marker, PIPE_CHOKED, ATTR_START), END, SOUND(marker, PIPE_CHOKED_TOO, ATTR_START), END
#define PIPE_ENDS_CHOKING(marker)   SOUND(marker, PIPE_CHOKED, ATTR_STOP), END, SOUND(marker, PIPE_CHOKED_TOO, ATTR_STOP), END
#define PIPE_CLEARS(marker) PIPE_ENDS_CHOKING(marker), SOUND(marker, PIPE_CLEAR, ATTR_START), END

/* What the blast of web `i` has more, with its UniqueIDs: Raziel's place, and the two paths of the first camera. SCENE_SOUND is a
 * marker with the second voice of its note, and with the two gusts of the last web */
enum { SCENE_PLACE, SCENE_CAMERA, SCENE_TARGET, SCENE_SOUND, SCENE_OBJECTS = SCENE_SOUND };
enum { SECOND_VOICE, GUST_LOW, GUST_HIGH };
#define BLAST_ID(i, what)   (7560 + 4 * (i) + (what))

/* The event of the seven rooms through which its script and uncut_pipe_blast.c talk. Variables 0 and 1: what the blast of the
 * room's first and second web does. Variable 2: the step of the scene. All are for this visit only */
#define BLAST_EVENT     11
#define STEP_AT         2
enum
{
    NO_BLAST,
    BLAST_COMES,                /* the web burns */
    BLAST_ASKS,                 /* it is gone. The game answers with NO_BLAST or BLAST_GOES */
    BLAST_GOES,                 /* for one frame, in which those who wait for their return are there again */
    BLAST_PLAYS
};
enum
{
    NO_STEP,
    BLOWS,                      /* dust comes out of the pipe, until the next step */
    LOOKS,                      /* the camera goes to one of them. The game answers with FILMS or NOBODY */
    FILMS,
    NOBODY,
    HE_DIES,
    ALL_DIE,                    /* the game goes on to ENDS when his soul is out of the picture */
    ENDS
};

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
