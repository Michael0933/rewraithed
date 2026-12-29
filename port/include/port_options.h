/*
 * The options of the command line (port/src/pc_main.c). The letters' size does not matter.
 */
#ifndef REWRAITHED_PORT_OPTIONS_H
#define REWRAITHED_PORT_OPTIONS_H

/* 1 if the option is there */
int port_has_flag(const char *name);

/* the word after the option, or NULL */
const char *port_arg(const char *name);

#endif
