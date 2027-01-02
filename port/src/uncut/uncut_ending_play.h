/*
 * -uncut: the part of the original ending that runs in play (uncut_ending_play.c).
 */
#ifndef REWRAITHED_UNCUT_ENDING_PLAY_H
#define REWRAITHED_UNCUT_ENDING_PLAY_H

/* What a script asks for with <object> .DESTROY: 1, or 0 for a number that is not the ending's */
int port_ending_script(Instance *instance, long number);

/* 1 while the Reaver lights no wall */
int port_ending_is_dark(void);

/* 1 while the game goes to one of its rooms */
int port_ending_comes(void);

void port_ending_frame(void);

#endif
