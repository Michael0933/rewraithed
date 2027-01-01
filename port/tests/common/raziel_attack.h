#ifndef PORT_TESTS_RAZIEL_ATTACK_H
#define PORT_TESTS_RAZIEL_ATTACK_H

/* The game's real ATTACK.c in a test, with the names of RAZIEL.c that it uses. */
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/PHYSICS.h"
#include "Game/PSX/MAIN.h"
#include "Game/RAZCNTRL.h"
#include "Game/REAVER.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "Game/G2/ANMG2ILF.h"
#include "Game/RAZIEL/CONTROL.h"
#include "Game/RAZIEL/HEALTH.h"
#include "Game/RAZIEL/RAZIEL.h"
#include "Game/RAZIEL/RAZLIB.h"
#include "Game/RAZIEL/STEERING.h"
#include "Game/RAZIEL/SWIM.h"

/* RAZIEL.c includes ATTACK.c, which uses these of its names. */
static Player Raziel;
static RazielData *PlayerData;
static long *PadData;
static int PhysicsMode;
static GameTracker *gameTracker;
int ControlFlag;
#ifdef VERSION_RETAIL
#include "Game/RAZIEL/ATTACK.c"
#else
#include "Game/RAZIEL/ATTACK-JLY14.c"
#endif

GameTracker gameTrackerX;

#endif
