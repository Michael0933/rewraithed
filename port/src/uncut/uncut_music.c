/*
 * -uncut: pieces of music move from one music file of the discs to another.
 *
 * An area's file gets one or two more sequences. Its control track gets a part that
 * starts and stops them in a boss's room, a glyph's, a forge or the Priestess' hall. A file can get more
 * than one such part. The area's own sequences and samples stay.
 *
 * A forge or a glyph's room that was used plays the theme's second part on each return, and after a load. A file
 * without a second part plays its only piece. No build does this: on the disc a used room has the area's music.
 * The files that have such a theme on the disc get a part for it too (solved_rooms). The music knows from the
 * room's script if it was used (music_change.c).
 *
 * Called from uncut_boss_music.c, uncut_fire_glyph_music.c, uncut_forge_music.c, uncut_glyph_music.c,
 * uncut_priestess_music.c and uncut_solved_music.c.
 * SOUND_ProcessMusicLoad (SOUND.c) loads the files, and AADSQCMD.c runs the control track.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_music.h"
#include "uncut_fire_glyph_music.h"     /* GLYPH_SOLVED */
#include "uncut_forge_music.h"          /* FORGE_SOLVED */
#include "uncut_solved_music.h"

static const MusicFile files[] =
{
    { "aluka1", 43656, 0x9CB7188B, 312, 1340, 6, 63 },          /* May's names of alma and alsp */
    { "alukasp1", 34600, 0x1B209462, 552, 3080, 8, 33 },
    { "alma", 24824, 0x027AF3B6, 232, 1188, 7, 50 },
    { "alsp", 21292, 0x512B956B, 488, 2160, 6, 42 },
    { "ctma", 22544, 0xC9977EE1, 184, 1428, 6, 56 },
    { "ctsp", 24288, 0xCB073C84, 472, 1928, 6, 58 },
    { "knma", 26596, 0x6E554F61, 152, 884, 4, 34 },
    { "knsp", 24724, 0x710E9B6A, 432, 1636, 5, 35 },
    { "mlma", 25508, 0x6B35B8B5, 248, 1708, 7, 37 },
    { "mlsp", 29960, 0x67B14949, 472, 3128, 6, 48 },
    { "pillar1", 38164, 0xEAEEF103, 328, 1428, 5, 30 },         /* May's name of plma */
    { "plma", 14804, 0x89E6BB09, 240, 1340, 4, 42 },
    { "plsp", 19788, 0xDD91E0B3, 472, 3128, 5, 40 },
    { "snsp", 15520, 0xFC89D934, 472, 3128, 4, 40 },
    { "stma", 21880, 0x9EC5C1FC, 160, 1224, 7, 42 },
    { "stsp", 20844, 0xDD534832, 472, 1980, 5, 41 },
    { "ucma", 33328, 0xE7A9887D, 232, 1728, 5, 33 },
    { "ucsp", 31020, 0x1B17E557, 472, 1972, 4, 31 },
    { "undrcty1", 38152, 0xDD57B4A7, 280, 1416, 5, 22 },        /* May's name of ucma */
    { "uwma", 16384, 0xC2B6898F, 192, 1048, 5, 39 },
    { "uwsp", 15532, 0x6E430817, 472, 3128, 4, 40 },
    { "wcma", 25828, 0xEAAC0AE9, 216, 1412, 5, 40 },
    { "wcsp", 25968, 0xDD61550F, 472, 3128, 5, 37 }
};

const SolvedRoom solved_rooms[SOLVED_ROOMS] =
{
    { "alma", FORGE_SOLVED, 24, 25 },           /* the Water Forge and the Force Glyph */
    { "alsp", FORGE_SOLVED, 24 },
    { "ctma", WATER_SOLVED, 42, 43 },           /* the Water Glyph */
    { "ctsp", WATER_SOLVED, 41, 42 },
    { "mlma", SMOKESTACK_SOLVED, 22, 23 },      /* the Spirit Glyph */
    { "mlsp", SMOKESTACK_SOLVED, 31, 32 },
    { "stma", STONE_SOLVED, 23, 24 },           /* the Stone Glyph */
    { "stsp", STONE_SOLVED, 26 },
    { "uwma", GLYPH_SOLVED, 24, 25 },           /* the Sunlight Glyph */
    { "uwsp", GLYPH_SOLVED, 27 }
};

static void music_path(char *path, size_t size, const char *name)
{
    snprintf(path, size, "\\kain2\\music\\%s\\%s.snd", name, name);
}

int load_piece(Piece *p, const char *name, int sequence, UncutReadFile read, void *ctx)
{
    const MusicFile *is = files;
    unsigned long *offset, sum = 0;
    char path[64];
    long size, start, i;

    while (strcmp(is->name, name) != 0)
    {
        is++;
    }

    music_path(path, sizeof(path), name);
    p->is = *is;
    p->file = read(ctx, path, &size);

    if ((p->file == NULL) || (size != is->size))
    {
        return 0;
    }

    for (i = 0; i < size / 4; i++)
    {
        sum += ((unsigned long *)p->file)[i];
    }

    if (sum != is->sum)
    {
        return 0;
    }

    start = is->offsets + (is->sequences + is->labels) * 4;
    offset = (unsigned long *)(p->file + is->offsets) + sequence;
    p->sequence = (AadSequenceHdr *)(p->file + start + offset[0]);
    p->length = ((sequence + 1 < is->sequences) ? (long)offset[1] : size - start) - offset[0];

    return 1;
}

/* --- reading a sequence --- */

/* a command has its number, a note or a control has 0 */
typedef struct
{
    unsigned char *at, *data;           /* data: the event's */
    long tick;
    int status, command;
} Track;

enum
{
    VOLUME = 7,
    PROGRAM = 0xC,                      /* the upper half of the status that sets a channel's program */
    SELECT_SLOT = 1, ASSIGN = 2, TEMPO_OF = 6, START_SLOT = 8, STOP_SLOT = 9, SLOT_VOLUME = 14, LOOP_START = 46, LOOP_END = 47, LABEL = 49, GOTO = 50,
    SET_VARIABLE = 51, ADD_VARIABLE = 53, IF_MORE = 60, IF_BITS = 63, END_TRACK = 68
};

static void open_track(Track *t, const Piece *p, int number)
{
    memset(t, 0, sizeof(*t));
    t->at = (unsigned char *)p->sequence + ((unsigned long *)&p->sequence[1])[number];
}

/* 0: the track's end */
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

void read_notes(Notes *notes, const Piece *p, long end)
{
    int i, k;

    for (i = 0; i < p->sequence->numTracks; i++)
    {
        struct { unsigned char *at; int left; } loop[2];     /* left: turns. 0 never gets to 0 again */
        int volume[16], depth = 0, first = notes->count;        /* volume: a track can have more than one channel */
        Track t;

        for (k = 0; k < COUNT(volume); k++)
        {
            volume[k] = 127;
        }

        open_track(&t, p, i);

        while (next_event(&t) && (t.tick < end))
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
                volume[channel] = t.data[1];
            }
            else if ((kind == 0x9) && (t.data[1] != 0))
            {
                notes->note[notes->count++] = (Note){ t.tick, end - t.tick, channel, t.data[0], (t.data[1] + 1) * (volume[channel] + 1) };
            }
            else if (kind == 0x9)
            {
                for (k = first; k < notes->count; k++)
                {
                    Note *n = &notes->note[k];

                    if ((n->channel == channel) && (n->note == t.data[0]) && (n->at + n->length == end))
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

enum { NOTE_OFF, LOOP, NOTE_ON };      /* the order at one moment: the notes end before the loop does */

void add_note(Theme *t, long at, long length, int program, int note, int velocity)
{
    int i;

    for (i = 0; i < t->events; i++)
    {
        const ThemeEvent *e = &t->event[i];

        if ((e->order == NOTE_ON) && (e->at == at) && (e->program == program) && (e->note == note))
        {
            return;
        }
    }

    t->event[t->events++] = (ThemeEvent){ at, NOTE_ON, program, note, (velocity > 127) ? 127 : velocity };
    t->event[t->events++] = (ThemeEvent){ (at + length > t->loopTo) ? t->loopTo : at + length, NOTE_OFF, program, note, 0 };
}

static int compare_events(const void *a, const void *b)
{
    const ThemeEvent *x = a, *y = b;

    return (x->at != y->at) ? x->at - y->at : (x->order != y->order) ? x->order - y->order :
        (x->program != y->program) ? x->program - y->program : x->note - y->note;
}

void set_program(Piece *p, int from, int to)
{
    Track t;
    int i;

    for (i = 0; i < p->sequence->numTracks; i++)
    {
        open_track(&t, p, i);

        while (next_event(&t))
        {
            if ((t.command == 0) && ((t.status >> 4) == PROGRAM) && (t.data[0] == from))
            {
                t.data[0] = (unsigned char)to;
            }
        }
    }
}

void write_theme(Out *o, Theme *t, const Piece *like, const unsigned char *program, int programs)
{
    const unsigned long track = sizeof(AadSequenceHdr) + 4;
    AadSequenceHdr header = *like->sequence;
    long last = 0;
    int i;

    t->event[t->events++] = (ThemeEvent){ .at = t->loopFrom, .order = LOOP };
    t->event[t->events++] = (ThemeEvent){ .at = t->loopTo, .order = LOOP };
    qsort(t->event, t->events, sizeof(t->event[0]), compare_events);

    o->size = 0;
    header.numTracks = 1;
    put(o, &header, sizeof(header));
    put(o, &track, sizeof(track));

    for (i = 0; i < programs; i++)
    {
        put_delta(o, 0);
        put_byte(o, PROGRAM << 4 | i);
        put_byte(o, program[i]);
    }

    for (i = 0; i < t->events; i++)
    {
        const ThemeEvent *e = &t->event[i];

        if (e->order == LOOP)
        {
            command(o, e->at - last, (e->at == t->loopFrom) ? LOOP_START : LOOP_END, e->at == t->loopFrom, 0, 0, 0);
        }
        else
        {
            put_delta(o, e->at - last);
            put_byte(o, 0x90 | ((const unsigned char *)memchr(program, e->program, programs) - program));
            put_byte(o, e->note);
            put_byte(o, e->velocity);
        }

        last = e->at;
    }

    command(o, BEAT, END_TRACK, 0, 0, 0, 0);
}

static void add_line(Theme *t, const Line *line, const Notes *notes)
{
    const long place = BEAT / 24;
    int k;

    for (k = 0; k < notes->count; k++)
    {
        const Note *n = &notes->note[k];
        const long at = n->at + line->late;

        if ((n->channel == line->channel) && (n->note >= line->low) && (n->note <= line->high) && (at >= line->from * BEAT) && (at < t->loopTo))
        {
            add_note(t, (at + place / 2) / place * place, n->length, line->program, (line->note != 0) ? line->note : n->note + line->steps,
                ((n->loudness * line->loudness + 0x10000) >> 17) - 1);
        }
    }
}

NewSequence write_lines(Out *o, Theme *t, const Line *line, const Notes *notes, const Piece *like)
{
    unsigned char program[16];
    int programs = 0;

    for (; line->loudness != 0; line++)
    {
        if (memchr(program, line->program, programs) == NULL)
        {
            program[programs++] = (unsigned char)line->program;
        }

        add_line(t, line, &notes[line->piece]);
    }

    write_theme(o, t, like, program, programs);

    return (NewSequence){ o->data, o->size };
}

NewSequence cut_piece(Out *o, const Piece *p, const TrackPart *part, int parts)
{
    const unsigned long track = *(const unsigned long *)&p->sequence[1];
    const unsigned char *from = (const unsigned char *)p->sequence;
    int i;

    o->size = 0;
    put(o, from, track);

    for (i = 0; i < parts; i++)
    {
        if (i == parts - 1)
        {
            command(o, part[i - 1].wait, LOOP_START, 1, 0, 0, 0);
        }

        put(o, from + track + part[i].from, part[i].to - part[i].from);
    }

    command(o, part[parts - 1].wait, LOOP_END, 0, 0, 0, 0);
    command(o, BEAT, END_TRACK, 0, 0, 0, 0);

    return (NewSequence){ o->data, o->size };
}

/* --- the areas' files --- */

/* the selected slot plays a sequence */
static void put_start(Out *o, int sequence)
{
    command(o, 0, TEMPO_OF, 1, sequence, 0, 0);
    command(o, 0, ASSIGN, 1, sequence, 0, 0);
    command(o, 0, START_SLOT, 0, 0, 0, 0);
}

/* The part for the control track. The labels of its waits lead here first. In a room
 * with the flag the theme starts, and each "solved" flag counts, as in the disc's files.
 * `origin` is the place that the labels count from. */
static void put_control(Out *o, const MusicArea *area, int sequence, int labels, long origin, unsigned long *label)
{
    enum { SOLVED = 120, BEFORE = 121 };            /* variables. BEFORE: the control track's copy of BATTLE_ROOM */
    enum { START, WAIT, COUNTED, SECOND, STOP, OLD };       /* the new labels */
    int i;

    for (i = 0; (i < COUNT(area->waits)) && (area->waits[i] != 0); i++)
    {
        label[labels + OLD + i] = label[area->waits[i]];
        label[area->waits[i]] = o->size - origin;
        command(o, 0, IF_EQUAL, 3, area->room, 0, labels + OLD + i);

        if (area->counts)
        {
            command(o, 0, IF_EQUAL, 3, SOLVED, 1, labels + COUNTED);
        }

        command(o, 0, area->test, 3, area->variable, area->value, labels + START);
        command(o, 0, GOTO, 1, labels + OLD + i, 0, 0);
    }

    if (area->beat != 0)
    {
        label[labels + OLD + i] = label[area->beat];
        label[area->beat] = o->size - origin;
        command(o, 0, IF_EQUAL, 3, area->room, 0, labels + OLD + i);
        command(o, 0, IF_EQUAL, 3, SOLVED, 0, labels + OLD + i);
        command(o, 0, IF_BITS, 3, 8, 3, labels + OLD + i);      /* 8 has the beats, and 9 the tenths of this one */
        command(o, 0, IF_MORE, 3, 9, 0, labels + OLD + i);
        command(o, 0, GOTO, 1, area->waits[0], 0, 0);
    }

    label[labels + START] = o->size - origin;

    for (i = 3; i > 0; i--)
    {
        command(o, 0, SELECT_SLOT, 1, i, 0, 0);
        command(o, 0, STOP_SLOT, 0, 0, 0, 0);
    }

    if (area->volume != 0)
    {
        command(o, 0, SLOT_VOLUME, 1, area->volume, 0, 0);      /* the area's start sets its own again */
    }

    command(o, 0, SELECT_SLOT, 1, 0, 0, 0);     /* the waits count the theme's beats, so it ends with a bar */
    command(o, 0, TEMPO_OF, 1, sequence, 0, 0);

    if (area->solved)
    {
        command(o, 0, IF_MORE, 3, area->variable, 0, labels + SECOND);
    }

    command(o, 0, SELECT_SLOT, 1, 1, 0, 0);
    put_start(o, sequence);

    label[labels + WAIT] = o->size - origin;
    command(o, 4 * BEAT, IF_EQUAL, 3, SOLVED, 1, labels + COUNTED);
    command(o, 0, IF_EQUAL, 3, area->room, 0, labels + STOP);
    command(o, 0, GOTO, 1, labels + WAIT, 0, 0);

    label[labels + COUNTED] = o->size - origin;
    command(o, 0, ADD_VARIABLE, 2, 1, area->variable, 0);
    command(o, 0, SET_VARIABLE, 2, 0, SOLVED, 0);

    label[labels + SECOND] = o->size - origin;

    if (area->solved)
    {
        command(o, 0, SELECT_SLOT, 1, 1, 0, 0);
        command(o, 0, STOP_SLOT, 0, 0, 0, 0);
        put_start(o, sequence + 1);
        command(o, 0, GOTO, 1, labels + WAIT, 0, 0);
    }
    else
    {
        command(o, 0, area->test, 3, area->variable, area->value, labels + (area->counts ? START : WAIT));
    }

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

#define MAX_LABELS  96

/* The file of the piece with these sequences behind its own, in `o`. `label` gets the file's labels. What the caller puts
 * in `o` then belongs to the control track. end_file ends it. */
static Piece start_file(Out *o, const Piece *control, const NewSequence *music, int count, int newLabels, unsigned long *label)
{
    const MusicFile *is = &control->is;
    const unsigned char *oldLabels = control->file + is->offsets + is->sequences * 4, *old = oldLabels + is->labels * 4;
    long oldSize = control->file + is->size - old, start;
    unsigned long at = (oldSize + 3) & ~3;
    AadSoundBankHdr *header = (AadSoundBankHdr *)o->data;
    Piece made = { .is = *is, .file = o->data };
    int i;

    made.is.sequences += count;
    made.is.labels += newLabels;
    memset(o, 0, sizeof(*o));       /* the bytes between two sequences too */
    put(o, control->file, oldLabels - control->file);
    header->numSequences = made.is.sequences;
    header->numLabels = made.is.labels;
    memcpy(label, oldLabels, is->labels * 4);

    start = o->size + (count + made.is.labels) * 4;
    memcpy(o->data + start, old, oldSize);
    made.sequence = (AadSequenceHdr *)(o->data + start + ((unsigned char *)control->sequence - old));

    for (i = 0; i < count; i++)
    {
        put(o, &at, sizeof(at));
        memcpy(o->data + start + at, music[i].data, music[i].size);
        at += (i + 1 < count) ? (music[i].size + 3) & ~3 : music[i].size;
    }

    o->size = start + at;

    return made;
}

static void end_file(Out *o, Piece *made, const unsigned long *label)
{
    memcpy(o->data + made->is.offsets + made->is.sequences * 4, label, made->is.labels * 4);
    made->is.size = o->size;
}

/* the place in `o` that the labels of the control track count from */
static long origin_of(const Piece *control)
{
    return (unsigned char *)control->sequence - control->file + *(unsigned long *)&control->sequence[1];
}

Piece add_sequences(Out *o, const Piece *control, const MusicArea *area, const NewSequence *music)
{
    unsigned long label[MAX_LABELS] = { 0 };
    Piece made = start_file(o, control, music, area->solved ? 2 : 1, (area->waits[3] != 0) ? 9 : 8, label);

    put_control(o, area, control->is.sequences, control->is.labels, origin_of(&made), label);
    end_file(o, &made, label);

    return made;
}

/* The disc's label that starts the theme leads to a part before it. With a solved puzzle that part has the disc's own
 * commands behind its test of the puzzle. They set up the theme and start its first part, and its second part takes
 * the place of that one at once. Without a second part, the first one plays. */
static Piece add_return(Out *o, const Piece *control, const SolvedRoom *is)
{
    unsigned long label[MAX_LABELS] = { 0 };
    Piece made = start_file(o, control, NULL, 0, 2, label);
    const int old = control->is.labels, wait = old + 1;
    const long origin = origin_of(&made);
    Track t = { .at = o->data + origin + label[is->entry] };
    const unsigned char *from, *end;

    label[old] = label[is->entry];
    label[is->entry] = o->size - origin;
    command(o, 0, IF_EQUAL, 3, is->solved, 0, old);

    while (next_event(&t) && (t.command != IF_EQUAL))
    {
    }

    for (from = end = t.at; next_event(&t) && (t.command != LABEL); end = t.at)
    {
    }

    put(o, from, end - from);
    label[wait] = t.at - o->data - origin;
    command(o, 0, GOTO, 1, (is->second != 0) ? is->second : wait, 0, 0);
    command(o, BEAT, END_TRACK, 0, 0, 0, 0);        /* the sequencer reads some events ahead */
    end_file(o, &made, label);

    return made;
}

void serve_music(const Piece *p, UncutAddFile add, void *ctx)
{
    Out *o = malloc(sizeof(*o));
    Piece made = *p;
    char path[64];
    int i;

    for (i = 0; (i < SOLVED_ROOMS) && (o != NULL); i++)
    {
        if (strcmp(solved_rooms[i].name, p->is.name) == 0)
        {
            made = add_return(o, p, &solved_rooms[i]);
        }
    }

    music_path(path, sizeof(path), made.is.name);
    add(ctx, path, made.file, made.is.size);
    free(o);
}
