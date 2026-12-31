#ifndef PORT_EVENT_VARIABLE_H
#define PORT_EVENT_VARIABLE_H

/* A variable of an event of the unit with the ID `unit`, which can be out of memory. 0 for a unit that Raziel
 * has not been to (port/src/event_variable.c). */
int port_event_variable(long unit, int event, int variable);

#endif
