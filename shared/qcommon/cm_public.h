#pragma once

#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

#include "qcommon/qfiles.h"

qboolean CM_DeleteCachedMap(qboolean b_guaranteed_ok_to_delete);
void CM_LoadMap(const char* name, qboolean clientload, int* checksum, qboolean sub_bsp);
void CM_ClearMap();
int CM_TotalMapContents();
#else
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015,MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

#include "qcommon/q_shared.h"
#include "qcommon/qfiles.h"

void CM_LoadMap(const char* name, qboolean clientload, int* checksum);

void CM_ClearMap(void);
#endif

clipHandle_t CM_InlineModel(int index); // 0 = world, 1 + are bmodels
#ifdef SP_GAME
clipHandle_t CM_TempBoxModel(const vec3_t mins, const vec3_t maxs); //, const int contents );

int CM_ModelContents(clipHandle_t model, int sub_bsp_index);

int CM_NumInlineModels();
#else
clipHandle_t CM_TempBoxModel(const vec3_t mins, const vec3_t maxs, int capsule);

void CM_ModelBounds(clipHandle_t model, vec3_t mins, vec3_t maxs);

int CM_NumInlineModels(void);
#endif
// a brush of the world: its contents set to 'contents' (a thing the map put down is taken out of the world: the game moves it
// from now on - g_things.cpp, misc_model_static), or with 'contents' below 0 back to the map's; the contents it had, -1: no such brush
int CM_BrushContents(int brushNum, int contents);
#ifdef SP_GAME
char* CM_EntityString();
char* CM_SubBSPEntityString(int index);
int CM_LoadSubBSP(const char* name, qboolean clientload);
int CM_FindSubBSP(int modelIndex);
#else
char* CM_EntityString(void);
#endif

// returns an ORed contents mask
int CM_PointContents(const vec3_t p, clipHandle_t model);
int CM_TransformedPointContents(const vec3_t p, clipHandle_t model, const vec3_t origin, const vec3_t angles);

#ifdef SP_GAME
void CM_BoxTrace(trace_t* results, const vec3_t start, const vec3_t end,
	const vec3_t mins, const vec3_t maxs,
	clipHandle_t model, int brushmask);
void CM_TransformedBoxTrace(trace_t* results, const vec3_t start, const vec3_t end,
	const vec3_t mins, const vec3_t maxs,
	clipHandle_t model, int brushmask,
	const vec3_t origin, const vec3_t angles);
#else
void CM_BoxTrace(trace_t* results, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs,
	clipHandle_t model, int brushmask, int capsule);
void CM_TransformedBoxTrace(trace_t* trace, const vec3_t start, const vec3_t end, const vec3_t mins,
	const vec3_t maxs, clipHandle_t model, int brushmask, const vec3_t origin,
	const vec3_t angles, int capsule);
// a box touches the model where it stands, curves included, as SP tests it (Missions' trigger touches, 2026-12-15)
void CM_TransformedBoxContact(trace_t* trace, const vec3_t mins, const vec3_t maxs, clipHandle_t model,
	const vec3_t origin, const vec3_t angles, int capsule);
#endif

byte* CM_ClusterPVS(int cluster);

int CM_PointLeafnum(const vec3_t p);
bool CM_BigActive();	// an open world map (cm_big.cpp)

// only returns non-solid leafs
// overflow if return listsize and if *lastLeaf != list[listsize-1]
#ifdef SP_GAME
int CM_BoxLeafnums(const vec3_t mins, const vec3_t maxs, int* box_list,
	int listsize, int* last_leaf);
#else
int CM_BoxLeafnums(const vec3_t mins, const vec3_t maxs, int* boxList,
	int listsize, int* lastLeaf);
#endif
//rwwRMG - changed to boxList to not conflict with list type

int CM_LeafCluster(int leafnum);
int CM_LeafArea(int leafnum);

void CM_AdjustAreaPortalState(int area1, int area2, qboolean open);
qboolean CM_AreasConnected(int area1, int area2);

int CM_WriteAreaBits(byte* buffer, int area);

#ifdef SP_GAME
//for savegames
void CM_WritePortalState();
void CM_ReadPortalState();

// cm_marks.c

// cm_patch.c
void CM_DrawDebugSurface(void (*draw_poly)(int color, int numPoints, const float* points));
#else
//rwwRMG - added:

// cm_tag.c

// cm_marks.c

// cm_patch.c
void CM_DrawDebugSurface(void (*drawPoly)(int color, int numPoints, const float* points));

// cm_trace.cpp
bool CM_CullWorldBox(const cplane_t* frustum, const vec3pair_t bounds);
#endif
