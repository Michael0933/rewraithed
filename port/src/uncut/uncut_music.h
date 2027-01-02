/*
 * -uncut: reads the pieces of the discs' music files (uncut_music.c). An area's file gets
 * more sequences, and its control track a part for them.
 */
#ifndef REWRAITHED_UNCUT_MUSIC_H
#define REWRAITHED_UNCUT_MUSIC_H

#include "common.h"
#include "Game/PSX/AADLIB.h"

#include "uncut_image.h"    /* UncutReadFile, UncutAddFile */

#define BEAT        480                 /* ticks. All sequences here have this many */
#define MAX_NOTES   2048                /* more than a piece or a theme has */
#define FILE_MAX    0x20000             /* more than two of the disc's files and Turel's theme */

/* A music file is a header, tables (programs, tones, waves, the sequences' offsets, the
 * labels) and the sequences. These places are for one version of each file, so its size and
 * the sum of its words must fit. Then the file needs no other check. */
typedef struct
{
    const char *name;
    long size;
    unsigned long sum;
    int tones, offsets;                 /* offsets: where that table is, as `tones` */
    int sequences, labels;
} MusicFile;

typedef struct MusicPiece
{
    MusicFile is;
    unsigned char *file;
    AadSequenceHdr *sequence;           /* the piece, with the offsets of its tracks behind it */
    long length;
} Piece;

/* loudness: (velocity + 1) * (the channel's volume + 1) */
typedef struct { long at, length; int channel, note, loudness; } Note;
typedef struct { Note note[MAX_NOTES]; int count; } Notes;
typedef struct { unsigned char data[FILE_MAX]; long size; } Out;

/* a sequence that the port writes: its notes, and the loop that it stays in */
typedef struct { long at; int order, program, note, velocity; } ThemeEvent;
typedef struct
{
    ThemeEvent event[MAX_NOTES * 2 + 2];
    int events;
    long loopFrom, loopTo;
} Theme;

/* A line of a disc's piece gets a program of an area. piece: an index in the caller's notes. low, high: its notes.
 * late: ticks. note: the new note, or 0 for the disc's with these steps. loudness: of 1024, and 0 ends a list.
 * from: the beat where it starts. */
typedef struct { int piece, channel, low, high, late, program, note, steps, loudness, from; } Line;

/* where the control track of an area starts the new sequence, and until when it plays */
typedef struct
{
    int waits[4];               /* the labels where the control track waits: calm, danger, combat, and
                                 * that of Kain's music in rooms with the flag 0x4000. 0: none */
    int restart;                /* the label that starts the area's sequences */
    int room;                   /* the variable of the room's flag */
    int test, variable, value;  /* the theme plays while this is true. Each "solved" flag adds one to the variable */
    int solved;                 /* 1: after that flag the second new sequence plays until Raziel goes out, and on each return */
    int counts;                 /* 1: this part counts the flags before the theme too. The area's own music does not,
                                 * or too late for a skipped scene */
    int volume;                 /* of the new sequences, or 0 for that of the area's first one */
    int beat;                   /* the label where the first wait counts its beats, if it looks for a flag only each 8 beats, or 0.
                                 * In the room it then looks each 4 beats. Not with more than two waits */
} MusicArea;

enum { BATTLE_ROOM = 124, GLYPH_ROOM = 125, FORGE_ROOM = 126 };     /* MusicArea.room. Or PRIESTESS_MUSIC */
enum { IF_EQUAL = 57, IF_LESS = 59 };               /* MusicArea.test */
enum { ALWAYS = 255 };          /* MusicArea.value, with IF_LESS: the theme plays in the room before and after the solving */

/* A file whose own control track has the theme of a room with a puzzle. Solved, the room has the area's music on the
 * disc, and keeps its theme here. */
typedef struct
{
    const char *name;
    int solved;                 /* the variable that says if the puzzle was solved */
    int entry;                  /* the label that starts the theme */
    int second;                 /* the one that plays the part after the solving, or 0: the file has none */
} SolvedRoom;

#define SOLVED_ROOMS    10

extern const SolvedRoom solved_rooms[SOLVED_ROOMS];

/* one more sequence for an area's file */
typedef struct { const void *data; long size; } NewSequence;

/* Bytes of a piece's track, from the start of an event to the start of another. wait: ticks from the last
 * event to the command of the loop behind the part */
typedef struct { int from, to, wait; } TrackPart;

/* A sequence of the file `name`, which is one of the table's. 0 is the control track. Returns 0 for
 * a file of another build, or a damaged one. The caller frees p->file. */
int load_piece(Piece *p, const char *name, int sequence, UncutReadFile read, void *ctx);

/* adds what the piece plays up to the tick `end`, with its loops played out */
void read_notes(Notes *notes, const Piece *p, long end);

/* the first note at a place stays */
void add_note(Theme *t, long at, long length, int program, int note, int velocity);

/* The theme as a sequence of one track, in `o`. Each of the programs has a channel. `like` gives the tempo. */
void write_theme(Out *o, Theme *t, const Piece *like, const unsigned char *program, int programs);

/* The lines as a theme, in `o`, with the notes that `t` has already. The first line that has a note at a place wins.
 * The caller sets the theme's loop. `like` gives the tempo. */
NewSequence write_lines(Out *o, Theme *t, const Line *line, const Notes *notes, const Piece *like);

/* These parts of the piece's track as a sequence, in `o`. Two parts or more, and the last one
 * is a loop. Each part starts with an event that has its status, and the piece has one track. */
NewSequence cut_piece(Out *o, const Piece *p, const TrackPart *part, int parts);

/* the piece has the program `to` where it had `from` */
void set_program(Piece *p, int from, int to);

/* The area's file with the new sequences: two with area->solved, or one. `control` is its control
 * track, and so is what comes back. That one is in `o`, and can get more sequences in another. */
Piece add_sequences(Out *o, const Piece *control, const MusicArea *area, const NewSequence *music);

/* Gives the piece's file to `add`. One of solved_rooms gets its part for the solved puzzle here */
void serve_music(const Piece *p, UncutAddFile add, void *ctx);

#endif
