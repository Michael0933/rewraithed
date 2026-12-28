/* The functions that GAMELOOP.c calls at its start and in each frame, for tests that do not need them. */
#ifndef REWRAITHED_TEST_QUIET_LOOP_H
#define REWRAITHED_TEST_QUIET_LOOP_H

#include "common.h"
#include "Game/CAMERA.h"
#include "Game/COLLIDE.h"
#include "Game/DEBUG.h"
#include "Game/EVENT.h"
#include "Game/FX.h"
#include "Game/G2/INSTNCG2.h"
#include "Game/LIGHT3D.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/OBTABLE.h"
#include "Game/PIPE3D.h"
#include "Game/PLAN/PLANAPI.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "Game/VM.h"
#include "uncut_daylight.h"

#define NOTHING(function) function { }

NOTHING(void port_daylight_update(void))
NOTHING(void EVENT_DoProcess())
NOTHING(void EVENT_BSPProcess(StreamUnit *unit))
NOTHING(void EVENT_ProcessHints())
NOTHING(void EVENT_ResetAllOneTimeVariables())
NOTHING(void CAMERA_CalcVVClipInfo(Camera *camera))
NOTHING(void CAMERA_Process(Camera *camera))
NOTHING(void COLLIDE_InstanceList(InstanceList *instanceList))
NOTHING(void COLLIDE_InstanceListTerrain(InstanceList *instanceList))
NOTHING(void COLLIDE_InstanceListWithSignals(InstanceList *instanceList))
NOTHING(void DEBUG_Process(GameTracker *gameTracker))
NOTHING(void FX_ProcessList(FXTracker *fxTracker))
NOTHING(void OBTABLE_ClearObjectReferences())
NOTHING(void EVENT_Init())
NOTHING(void G2Instance_BuildTransformsForList(Instance *listHead))
NOTHING(void LIGHT_CalcShadowPositions(GameTracker *gameTracker))
NOTHING(void MONAPI_ProcessGenerator())
NOTHING(void PIPE3D_CalculateWCTransform(CameraCore *cameraCore))
NOTHING(void PIPE3D_InvertTransform(MATRIX *target, MATRIX *source))
NOTHING(void PLANAPI_UpdatePlanningDatabase(GameTracker *gameTracker, Instance *player))
NOTHING(void SAVE_IntroduceBufferIntros())
NOTHING(void VM_ProcessVMObjectList_S(Level *level, Camera *camera))
NOTHING(void VM_Tick(long time))

#endif
