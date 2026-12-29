/*
 * -uncut: Turel and Dumah have a theme of their own, as the other clan bosses have.
 *
 *  - Turel: from the start of his scene until the end of his death scene. The disc has the
 *    piece two times with other instruments: the bosses' in the spectral realm (alsp) and
 *    Rahab's (alma). Here it gets the instruments of Turel's area.
 *  - Dumah: in his revival scene. The disc has his instruments, and May's disc has the notes.
 *  - Both in the spectral realm: the bosses' piece there.
 *
 * Dumah's fight has the area's music as before, and so has Turel's room before and after
 * his. Each area's music file gets one more sequence, and a part for its control track that
 * starts and stops it. Its samples stay.
 *
 * Called from uncut_files.c at start-up. SOUND_ProcessMusicLoad
 * (SOUND.c) loads the files, and AADSQCMD.c runs the control track.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "uncut_boss_music.h"

#define COUNT(a)    ((int)(sizeof(a) / sizeof((a)[0])))

#define BEAT        480                 /* ticks. All sequences here have this many */
#define QUARTER     (BEAT / 4)
#define LOOP_FROM   (96 * BEAT)         /* Turel's theme plays on from here */
#define LOOP_TO     (192 * BEAT)
#define MAX_NOTES   2048                /* more than a piece or the theme has */
#define FILE_MAX    0x20000             /* more than two of the disc's files and Turel's theme */

enum { ALSP, ALMA, MLMA, MLSP, UCMA, UCSP, UNDRCTY1, FILES };

/* A music file is a header, tables (programs, tones, waves, the sequences' offsets, the
 * labels) and the sequences. These places are for one version of each file, so its size and
 * the sum of its words must fit. Then the file needs no other check. */
static const struct
{
    const char *name;
    long size;
    unsigned long sum;
    int tones, offsets;                 /* offsets: where that table is, as `tones` */
    int sequences, labels;
    int piece;                          /* the sequence that is read here. 0: the control track */
} files[FILES] =
{
    { "alsp", 21292, 0x512B956B, 488, 2160, 6, 42, 4 },
    { "alma", 24824, 0x027AF3B6, 232, 1188, 7, 50, 6 },
    { "mlma", 25508, 0x6B35B8B5, 248, 1708, 7, 37, 0 },
    { "mlsp", 29960, 0x67B14949, 472, 3128, 6, 48, 0 },
    { "ucma", 33328, 0xE7A9887D, 232, 1728, 5, 33, 0 },
    { "ucsp", 31020, 0x1B17E557, 472, 1972, 4, 31, 0 },
    { "undrcty1", 38152, 0xDD57B4A7, 280, 1416, 5, 22, 4 }      /* May's name of ucma */
};

typedef struct
{
    unsigned char *file;
    AadSequenceHdr *sequence;           /* the piece, with the offsets of its tracks behind it */
    long length;
} Piece;

typedef struct { long at, length; int channel, note, loudness; } Note;
typedef struct { Note note[MAX_NOTES]; int count; } Notes;
typedef struct { long at; int order, program, note, velocity; } ThemeEvent;
typedef struct { unsigned char data[FILE_MAX]; long size; } Out;

typedef struct
{
    Piece piece[FILES];
    Notes notes[2];                     /* of ALSP and ALMA */
    ThemeEvent event[MAX_NOTES * 2 + 2];        /* Turel's theme */
    int events;
    Out theme, file;
} Work;

static void music_path(char *path, size_t size, int file)
{
    snprintf(path, size, "\\kain2\\music\\%s\\%s.snd", files[file].name, files[file].name);
}

/* 0 for a file of another build, or a damaged one */
static int load_piece(Piece *p, int file, UncutReadFile read, void *ctx)
{
    unsigned long *offset, sum = 0;
    char path[64];
    long size, start, i;

    music_path(path, sizeof(path), file);
    p->file = read(ctx, path, &size);

    if ((p->file == NULL) || (size != files[file].size))
    {
        return 0;
    }

    for (i = 0; i < size / 4; i++)
    {
        sum += ((unsigned long *)p->file)[i];
    }

    if (sum != files[file].sum)
    {
        return 0;
    }

    start = files[file].offsets + (files[file].sequences + files[file].labels) * 4;
    offset = (unsigned long *)(p->file + files[file].offsets) + files[file].piece;
    p->sequence = (AadSequenceHdr *)(p->file + start + offset[0]);
    p->length = ((files[file].piece + 1 < files[file].sequences) ? (long)offset[1] : size - start) - offset[0];

    return 1;
}

/* --- reading a sequence --- */

enum
{
    PROGRAM = 0xC, VOLUME = 7,
    SELECT_SLOT = 1, ASSIGN = 2, TEMPO_OF = 6, START_SLOT = 8, STOP_SLOT = 9, LOOP_START = 46, LOOP_END = 47, GOTO = 50,
    SET_VARIABLE = 51, ADD_VARIABLE = 53, IF_EQUAL = 57, IF_LESS = 59, END_TRACK = 68
};

typedef struct
{
    unsigned char *at, *data;           /* data: the event's */
    long tick;
    int status, command;                /* command: 0 for a note or a control */
} Track;

static void open_track(Track *t, const Piece *p, int number)
{
    memset(t, 0, sizeof(*t));
    t->at = (unsigned char *)p->sequence + ((unsigned long *)&p->sequence[1])[number];
}

static int next_event(Track *t)
{
    static const char bytes[8] = { 2, 2, 2, 2, 1, 1, 2, 0 };
    unsigned long delta = 0;
    int c;

    do
    {
        c = *t->at++;
        delta = (delta << 7) | (c & 0x7F);
    } while (c & 0x80);

    t->tick += delta & 0xFFFFFF;
    t->command = 0;

    if (*t->at == 0xFF)
    {
        t->command = t->at[1];
        t->data = t->at + 3;
        t->at = t->data + t->at[2];
    }
    else
    {
        t->status = (*t->at & 0x80) ? *t->at++ : t->status;
        t->data = t->at;
        t->at += bytes[(t->status >> 4) & 7];
    }

    return t->command != END_TRACK;
}

/* what the piece plays up to LOOP_TO, with its loops played out */
static void read_notes(Notes *notes, const Piece *p)
{
    int i, k;

    for (i = 0; i < p->sequence->numTracks; i++)
    {
        struct { unsigned char *at; int left; } loop[2];     /* left: turns. 0 never gets to 0 again */
        int depth = 0, volume = 127, first = notes->count;
        Track t;

        open_track(&t, p, i);

        while (next_event(&t) && (t.tick < LOOP_TO))
        {
            int kind = (t.command == 0) ? t.status >> 4 : 0, channel = t.status & 0xF;

            if (t.command == LOOP_START)
            {
                loop[depth].at = t.at;
                loop[depth++].left = t.data[0];
            }
            else if (t.command == LOOP_END)
            {
                if (--loop[depth - 1].left != 0)
                {
                    t.at = loop[depth - 1].at;
                }
                else
                {
                    depth--;
                }
            }
            else if ((kind == 0xB) && (t.data[0] == VOLUME))
            {
                volume = t.data[1];
            }
            else if ((kind == 0x9) && (t.data[1] != 0))
            {
                notes->note[notes->count++] = (Note){ t.tick, LOOP_TO - t.tick, channel, t.data[0], (t.data[1] + 1) * (volume + 1) };
            }
            else if (kind == 0x9)
            {
                for (k = first; k < notes->count; k++)
                {
                    Note *n = &notes->note[k];

                    if ((n->channel == channel) && (n->note == t.data[0]) && (n->at + n->length == LOOP_TO))
                    {
                        n->length = t.tick - n->at;
                        break;
                    }
                }
            }
        }
    }
}

/* --- writing --- */

static void put(Out *o, const void *bytes, long n)
{
    memcpy(o->data + o->size, bytes, n);
    o->size += n;
}

static void put_byte(Out *o, int value)
{
    o->data[o->size++] = (unsigned char)value;
}

static void put_delta(Out *o, long ticks)
{
    int shift;

    for (shift = 21; shift > 0; shift -= 7)
    {
        if ((ticks >> shift) != 0)
        {
            put_byte(o, 0x80 | (ticks >> shift));
        }
    }

    put_byte(o, ticks & 0x7F);
}

/* a command with its `n` data bytes */
static void command(Out *o, long delta, int number, int n, int a, int b, int c)
{
    int data[3] = { a, b, c };
    int i;

    put_delta(o, delta);
    put_byte(o, 0xFF);
    put_byte(o, number);
    put_byte(o, n);

    for (i = 0; i < n; i++)
    {
        put_byte(o, data[i]);
    }
}

/* --- Turel's theme --- */

#define ALL     0xFFFFFFFFFFFFFFFFULL
#define LOW     0x91448A2991448A29ULL   /* the lower one of two notes that take turns */
#define UP_1    0x0000400040004000ULL
#define UP_2    0x4000000000000000ULL

/* Which notes of the disc's two pieces the theme has, and with which program of mlma.
 * The first row that has a note at a place wins. */
static const struct
{
    int piece, channel, only;       /* only: this note, or 0 */
    int from, to;                   /* quarters of a beat */
    int program, note, steps;       /* the new note. 0: the disc's, with these steps */
    int loudness, length;           /* of 1024. Ticks, or 0: the disc's */
    unsigned long long places;      /* a bit for each quarter of a beat, of 16 beats */
} parts[] =
{
    { ALSP, 3, 0, 0, 128, 1, 0, 0, 774, 0, ALL },
    { ALSP, 3, 0, 128, 256, 1, 0, 0, 795, 0, ALL },
    { ALSP, 3, 0, 256, 512, 2, 0, 0, 1058, 0, ALL },
    { ALSP, 3, 0, 512, 640, 1, 0, 0, 795, 0, ALL },
    { ALSP, 3, 0, 640, 768, 2, 0, 0, 1058, 0, ALL },
    { ALSP, 0, 0, 0, 768, 7, 0, -12, 374, 0, ALL },
    { ALMA, 8, 0, 0, 128, 7, 0, 12, 419, 0, ALL },
    { ALMA, 8, 0, 384, 512, 7, 0, 12, 419, 0, ALL },
    { ALSP, 5, 0, 0, 484, 5, 0, -1, 675, 0, ALL },
    { ALSP, 5, 0, 484, 768, 5, 0, -12, 675, 0, ALL },
    { ALSP, 2, 0, 0, 768, 24, 0, 0, 827, 0, ALL },
    { ALSP, 9, 72, 0, 768, 12, 46, 0, 692, 336, ALL },
    { ALSP, 9, 78, 0, 768, 17, 72, 0, 1027, 0, ~(UP_1 | UP_2) },
    { ALSP, 9, 78, 0, 768, 17, 73, 0, 1027, 0, UP_1 },
    { ALSP, 9, 78, 0, 768, 17, 74, 0, 1027, 0, UP_2 },
    { ALSP, 11, 66, 0, 768, 11, 1, 0, 1373, 0, ALL },
    { ALSP, 11, 62, 0, 82, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 62, 83, 466, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 62, 467, 768, 11, 1, 0, 1759, 0, ALL },
    { ALSP, 11, 35, 0, 256, 10, 35, 0, 733, 149, ALL },
    { ALSP, 11, 35, 384, 640, 10, 35, 0, 733, 149, ALL },
    { ALMA, 15, 0, 0, 768, 13, 60, 0, 1418, 0, LOW },
    { ALMA, 15, 0, 0, 768, 13, 72, 0, 1418, 0, ~LOW }
};

/* the drums and the accents that neither piece has */
static const struct { int program, note; long from, step, to, length; int velocity; } rhythms[] =
{
    { 4, 52, BEAT / 2, BEAT, 191 * BEAT, 418, 60 },
    { 3, 10, BEAT * 3 / 2, 2 * BEAT, 191 * BEAT, 542, 80 },
    { 11, 10, BEAT * 39 / 2, 4 * BEAT, 176 * BEAT, 192, 43 },
    { 11, 26, 17 * BEAT, 2 * BEAT, 176 * BEAT, 216, 53 },
    { 17, 62, BEAT / 2, 8 * BEAT, LOOP_TO, 192, 73 },
    { 10, 36, 20 * BEAT, LOOP_TO, LOOP_TO, 192, 68 },
    { 10, 26, 20 * BEAT, LOOP_TO, LOOP_TO, 288, 70 },
    { 10, 35, 116 * BEAT, LOOP_TO, LOOP_TO, 192, 68 },
    { 10, 26, 116 * BEAT, LOOP_TO, LOOP_TO, 288, 69 }
};

enum { NOTE_OFF, LOOP, NOTE_ON };      /* the order at one moment: the notes end before the loop does */

/* the first note at a place stays */
static void add_note(Work *w, long at, long length, int program, int note, int velocity)
{
    int i;

    for (i = 0; i < w->events; i++)
    {
        const ThemeEvent *e = &w->event[i];

        if ((e->order == NOTE_ON) && (e->at == at) && (e->program == program) && (e->note == note))
        {
            return;
        }
    }

    w->event[w->events++] = (ThemeEvent){ at, NOTE_ON, program, note, (velocity > 127) ? 127 : velocity };
    w->event[w->events++] = (ThemeEvent){ (at + length > LOOP_TO) ? LOOP_TO : at + length, NOTE_OFF, program, note, 0 };
}

static int compare_events(const void *a, const void *b)
{
    const ThemeEvent *x = a, *y = b;

    return (x->at != y->at) ? x->at - y->at : (x->order != y->order) ? x->order - y->order :
        (x->program != y->program) ? x->program - y->program : x->note - y->note;
}

/* Turel's theme as a sequence of one track. Each program has a channel. */
static void write_theme(Work *w)
{
    static const unsigned char program[] = { 1, 2, 3, 4, 5, 7, 10, 11, 12, 13, 17, 24 };
    const unsigned long track = sizeof(AadSequenceHdr) + 4;
    AadSequenceHdr header = *w->piece[ALSP].sequence;       /* it has the tempo */
    Out *o = &w->theme;
    long at, last = 0;
    int i, k;

    for (i = 0; i < COUNT(parts); i++)
    {
        const Notes *notes = &w->notes[parts[i].piece];

        for (k = 0; k < notes->count; k++)
        {
            const Note *n = &notes->note[k];
            int place = (n->at + QUARTER / 2) / QUARTER;

            if ((n->channel == parts[i].channel) && ((parts[i].only == 0) || (n->note == parts[i].only)) && (place >= parts[i].from) &&
                (place < parts[i].to) && ((parts[i].places >> (place % 64)) & 1))
            {
                add_note(w, place * QUARTER, (parts[i].length != 0) ? parts[i].length : n->length, parts[i].program,
                    (parts[i].note != 0) ? parts[i].note : n->note + parts[i].steps, ((n->loudness * parts[i].loudness + 0x10000) >> 17) - 1);
            }
        }
    }

    for (i = 0; i < COUNT(rhythms); i++)
    {
        for (at = rhythms[i].from; at < rhythms[i].to; at += rhythms[i].step)
        {
            add_note(w, at, rhythms[i].length, rhythms[i].program, rhythms[i].note, rhythms[i].velocity);
        }
    }

    w->event[w->events++] = (ThemeEvent){ .at = LOOP_FROM, .order = LOOP };
    w->event[w->events++] = (ThemeEvent){ .at = LOOP_TO, .order = LOOP };
    qsort(w->event, w->events, sizeof(w->event[0]), compare_events);

    header.numTracks = 1;
    put(o, &header, sizeof(header));
    put(o, &track, sizeof(track));

    for (i = 0; i < COUNT(program); i++)
    {
        put_delta(o, 0);
        put_byte(o, PROGRAM << 4 | i);
        put_byte(o, program[i]);
    }

    for (i = 0; i < w->events; i++)
    {
        const ThemeEvent *e = &w->event[i];

        if (e->order == LOOP)
        {
            command(o, e->at - last, (e->at == LOOP_FROM) ? LOOP_START : LOOP_END, e->at == LOOP_FROM, 0, 0, 0);
        }
        else
        {
            put_delta(o, e->at - last);
            put_byte(o, 0x90 | ((const unsigned char *)memchr(program, e->program, sizeof(program)) - program));
            put_byte(o, e->note);
            put_byte(o, e->velocity);
        }

        last = e->at;
    }

    command(o, BEAT, END_TRACK, 0, 0, 0, 0);
}

/* --- the spectral piece with the sounds of Dumah's area --- */

/* ucsp has five programs of the piece. The other four are silent there, or have a sound of
 * another pitch. They come from other areas, with the waves that ucsp has too, over
 * programs and tones that no sequence of ucsp uses. */
static void fit_spectral_piece(Work *w)
{
    static const struct { int file, program, tone, tones, newProgram, newTone, wave; } moved[] =
    {
        { MLSP, 1, 1, 2, 4, 5, 1 },
        { ALSP, 3, 5, 1, 3, 7, 2 },
        { ALSP, 27, 46, 2, 5, 8, 15 },
        { ALSP, 39, 78, 1, 39, 70, 9 }
    };
    const Piece *piece = &w->piece[ALSP];
    AadProgramAtr *programs = (AadProgramAtr *)(w->piece[UCSP].file + sizeof(AadSoundBankHdr));
    AadToneAtr *tones = (AadToneAtr *)(w->piece[UCSP].file + files[UCSP].tones);
    Track t;
    int i, k;

    for (i = 0; i < COUNT(moved); i++)
    {
        const unsigned char *from = w->piece[moved[i].file].file;

        programs[moved[i].newProgram] = ((const AadProgramAtr *)(from + sizeof(AadSoundBankHdr)))[moved[i].program];
        programs[moved[i].newProgram].firstTone = moved[i].newTone;
        programs[moved[i].newProgram].numTones = moved[i].tones;

        for (k = 0; k < moved[i].tones; k++)
        {
            tones[moved[i].newTone + k] = ((const AadToneAtr *)(from + files[moved[i].file].tones))[moved[i].tone + k];
            tones[moved[i].newTone + k].waveIndex = moved[i].wave;
        }
    }

    for (i = 0; i < piece->sequence->numTracks; i++)
    {
        open_track(&t, piece, i);

        while (next_event(&t))
        {
            for (k = 0; (k < COUNT(moved)) && (t.command == 0) && ((t.status >> 4) == PROGRAM); k++)
            {
                if (t.data[0] == moved[k].program)
                {
                    t.data[0] = (unsigned char)moved[k].newProgram;
                    break;
                }
            }
        }
    }
}

/* --- the areas' files --- */

typedef struct
{
    int file;
    int waits[3];               /* the labels where the control track waits: calm, danger, combat. 0: none */
    int restart;                /* the label that starts the area's sequences */
    int test, variable, value;  /* the theme plays while this is true */
    int counts;                 /* 1: this part counts the flags before the theme too, as the area's own music does not */
} Area;

/* The part for the control track. The labels of its waits lead here first. In a boss's
 * room the theme starts, and each "solved" flag of the scene counts, as in the disc's
 * files. `origin` is the place that the labels count from. */
static void put_control(Out *o, const Area *area, int sequence, int labels, long origin, unsigned long *label)
{
    enum { SOLVED = 120, BEFORE = 121, BATTLE_ROOM = 124 };     /* variables. BEFORE: the control track's copy of BATTLE_ROOM */
    enum { START, WAIT, COUNTED, STOP, OLD };                   /* the new labels */
    int i;

    for (i = 0; (i < COUNT(area->waits)) && (area->waits[i] != 0); i++)
    {
        label[labels + OLD + i] = label[area->waits[i]];
        label[area->waits[i]] = o->size - origin;
        command(o, 0, IF_EQUAL, 3, BATTLE_ROOM, 0, labels + OLD + i);

        if (area->counts)
        {
            command(o, 0, IF_EQUAL, 3, SOLVED, 1, labels + COUNTED);
        }

        command(o, 0, area->test, 3, area->variable, area->value, labels + START);
        command(o, 0, GOTO, 1, labels + OLD + i, 0, 0);
    }

    label[labels + START] = o->size - origin;

    for (i = 3; i > 0; i--)
    {
        command(o, 0, SELECT_SLOT, 1, i, 0, 0);
        command(o, 0, STOP_SLOT, 0, 0, 0, 0);
    }

    command(o, 0, TEMPO_OF, 1, sequence, 0, 0);
    command(o, 0, ASSIGN, 1, sequence, 0, 0);
    command(o, 0, START_SLOT, 0, 0, 0, 0);
    command(o, 0, SELECT_SLOT, 1, 0, 0, 0);
    command(o, 0, TEMPO_OF, 1, sequence, 0, 0);

    label[labels + WAIT] = o->size - origin;
    command(o, 4 * BEAT, IF_EQUAL, 3, SOLVED, 1, labels + COUNTED);
    command(o, 0, IF_EQUAL, 3, BATTLE_ROOM, 0, labels + STOP);
    command(o, 0, GOTO, 1, labels + WAIT, 0, 0);

    label[labels + COUNTED] = o->size - origin;
    command(o, 0, ADD_VARIABLE, 2, 1, area->variable, 0);
    command(o, 0, SET_VARIABLE, 2, 0, SOLVED, 0);
    command(o, 0, area->test, 3, area->variable, area->value, labels + (area->counts ? START : WAIT));

    label[labels + STOP] = o->size - origin;
    command(o, 0, SELECT_SLOT, 1, 1, 0, 0);
    command(o, 0, STOP_SLOT, 0, 0, 0, 0);

    command(o, 0, SET_VARIABLE, 2, 0, 8, 0);
    command(o, 0, SET_VARIABLE, 2, 0, 9, 0);
    command(o, 0, SET_VARIABLE, 2, 0, BEFORE, 0);
    command(o, 0, SET_VARIABLE, 2, 255, 4, 0);      /* no mood, so the area sets its mix again */
    command(o, 0, GOTO, 1, area->restart, 0, 0);
    command(o, BEAT, END_TRACK, 0, 0, 0, 0);        /* the sequencer reads some events ahead */
}

/* gives `add` the area's file with one more sequence */
static void add_theme(Work *w, const Area *area, const void *music, long size, UncutAddFile add, void *ctx)
{
    enum { NEW_LABELS = 7 };
    const Piece *control = &w->piece[area->file];
    const int sequences = files[area->file].sequences, labels = files[area->file].labels;
    const unsigned char *oldLabels = control->file + files[area->file].offsets + sequences * 4, *old = oldLabels + labels * 4;
    long oldSize = control->file + files[area->file].size - old, start;
    unsigned long label[64] = { 0 }, theme = (oldSize + 3) & ~3;
    Out *o = &w->file;
    AadSoundBankHdr *header = (AadSoundBankHdr *)o->data;
    char path[64];

    o->size = 0;
    put(o, control->file, oldLabels - control->file);
    put(o, &theme, sizeof(theme));
    header->numSequences = sequences + 1;
    header->numLabels = labels + NEW_LABELS;
    memcpy(label, oldLabels, labels * 4);

    start = o->size + header->numLabels * 4;
    memcpy(o->data + start, old, oldSize);
    memcpy(o->data + start + theme, music, size);
    o->size = start + theme + size;
    put_control(o, area, sequences, labels, start + ((unsigned char *)control->sequence - old) + *(unsigned long *)&control->sequence[1], label);
    memcpy(o->data + start - header->numLabels * 4, label, header->numLabels * 4);

    music_path(path, sizeof(path), area->file);
    add(ctx, path, o->data, o->size);
}

int uncut_boss_music(UncutReadFile readMain, UncutReadFile readMay, UncutAddFile add, void *ctx,
                     char *report, size_t reportSize)
{
    static const Area mlma = { MLMA, { 5, 31, 26 }, 25, IF_EQUAL, TUREL_COUNT, 1, 1 };
    static const Area mlsp = { MLSP, { 5, 42, 37 }, 34, IF_EQUAL, TUREL_COUNT, 1, 1 };
    static const Area ucma = { UCMA, { 5 }, 19, IF_EQUAL, 104, 1 };
    static const Area ucsp = { UCSP, { 5, 21 }, 19, IF_LESS, 104, 2 };
    Work *w = calloc(1, sizeof(*w));
    int i, good;

    if (w == NULL)
    {
        snprintf(report, reportSize, "no memory");
        return 0;
    }

    for (i = 0; (i < FILES) && load_piece(&w->piece[i], i, (i == UNDRCTY1) ? readMay : readMain, ctx); i++)
    {
    }

    good = i == FILES;

    if (good)
    {
        const Piece *spectral = &w->piece[ALSP], *may = &w->piece[UNDRCTY1];

        read_notes(&w->notes[ALSP], spectral);
        read_notes(&w->notes[ALMA], &w->piece[ALMA]);
        write_theme(w);
        add_theme(w, &mlma, w->theme.data, w->theme.size, add, ctx);
        add_theme(w, &mlsp, spectral->sequence, spectral->length, add, ctx);
        add_theme(w, &ucma, may->sequence, may->length, add, ctx);
        fit_spectral_piece(w);      /* it changes the piece, so mlsp comes first */
        add_theme(w, &ucsp, spectral->sequence, spectral->length, add, ctx);
        snprintf(report, reportSize, "the themes of Turel and Dumah");
    }
    else
    {
        snprintf(report, reportSize, "no themes for Turel and Dumah: %s is missing or not as expected", files[i].name);
    }

    for (i = 0; i < FILES; i++)
    {
        free(w->piece[i].file);
    }

    free(w);

    return good;
}
