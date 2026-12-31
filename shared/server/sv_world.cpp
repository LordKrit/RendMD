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

// world.c -- world query functions

#include "server/exe_headers.h"
#include "qcommon/cm_local.h"
#include "qcommon/q_turnedbox.h"

/*
Ghoul2 Insert Start
*/

#if !defined(GHOUL2_SHARED_H_INC)
#include "game/ghoul2_shared.h"	//for CGhoul2Info_v
#endif
#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif
#if !defined (MINIHEAP_H_INC)
#include "qcommon/MiniHeap.h"
#endif

#ifdef _DEBUG
#include <float.h>
#endif //_DEBUG
/*
Ghoul2 Insert End
*/
/*
================
SV_ClipHandleForEntity

Returns a headnode that can be used for testing or clipping to a
given entity.  If the entity is a bsp model, the headnode will
be returned, otherwise a custom box tree will be constructed.
================
*/
clipHandle_t SV_ClipHandleForEntity(const gentity_t* ent)
{
	if (ent->bmodel)
	{
		// explicit hulls in the BSP model
		return CM_InlineModel(ent->s.modelindex);
	}

	// create a temp tree from bounding box sizes
	return CM_TempBoxModel(ent->mins, ent->maxs); //, ent->contents );
}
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

// world.c -- world query functions

#include "server/server.h"
#include "game/ghoul2_shared.h"
#include "qcommon/cm_public.h"
#include "qcommon/q_turnedbox.h"

/*
================
SV_clip_handleForEntity

Returns a headnode that can be used for testing or clipping to a
given entity.  If the entity is a bsp model, the headnode will
be returned, otherwise a custom box tree will be constructed.
================
*/
clipHandle_t SV_clip_handleForEntity(const sharedEntity_t* ent)
{
	if (ent->r.bmodel)
	{
		// explicit hulls in the BSP model
		return CM_InlineModel(ent->s.modelIndex);
	}
	if (ent->r.svFlags & SVF_CAPSULE)
	{
		// create a temp capsule from bounding box sizes
		return CM_TempBoxModel(ent->r.mins, ent->r.maxs, qtrue);
	}

	// create a temp tree from bounding box sizes
	return CM_TempBoxModel(ent->r.mins, ent->r.maxs, qfalse);
}
#endif

/*
===============================================================================

ENTITY CHECKING

To avoid linearly searching through lists of entities during environment testing,
the world is carved up with an evenly spaced, axially aligned bsp tree.  Entities
are kept in chains either at the final leafs, or at the first node that splits
them, which prevents having to deal with multiple fragments of a single entity.

===============================================================================
*/

using worldSector_t = struct worldSector_s
{
	int axis; // -1 = leaf node
	float dist;
	worldSector_s* children[2];
	svEntity_t* entities;
};

#ifdef SP_GAME
constexpr auto AREA_DEPTH = 8;
constexpr auto AREA_NODES = 1024;
#else
#define	AREA_DEPTH	4
#define	AREA_NODES	64
#endif

worldSector_t sv_worldSectors[AREA_NODES];
int sv_numworldSectors;

/*
===============
SV_CreateworldSector

Builds a uniformly subdivided tree for the given world size
===============
*/
worldSector_t* SV_CreateworldSector(const int depth, vec3_t mins, vec3_t maxs)
{
	vec3_t size;
	vec3_t mins1, maxs1, mins2, maxs2;

	worldSector_t* anode = &sv_worldSectors[sv_numworldSectors];
	sv_numworldSectors++;

	if (depth == AREA_DEPTH)
	{
		anode->axis = -1;
		anode->children[0] = anode->children[1] = nullptr;
		return anode;
	}

	VectorSubtract(maxs, mins, size);
	if (size[0] > size[1])
	{
		anode->axis = 0;
	}
	else
	{
		anode->axis = 1;
	}

	anode->dist = 0.5 * (maxs[anode->axis] + mins[anode->axis]);
	VectorCopy(mins, mins1);
	VectorCopy(mins, mins2);
	VectorCopy(maxs, maxs1);
	VectorCopy(maxs, maxs2);

	maxs1[anode->axis] = mins2[anode->axis] = anode->dist;

	anode->children[0] = SV_CreateworldSector(depth + 1, mins2, maxs2);
	anode->children[1] = SV_CreateworldSector(depth + 1, mins1, maxs1);

	return anode;
}

/*
===============
SV_ClearWorld

===============
*/
#ifdef SP_GAME
void SV_ClearWorld()
{
	vec3_t mins, maxs;

	memset(sv_worldSectors, 0, sizeof(sv_worldSectors));
#else
void SV_ClearWorld(void)
{
	vec3_t mins, maxs;

	Com_Memset(sv_worldSectors, 0, sizeof sv_worldSectors);
#endif
	sv_numworldSectors = 0;

	// get world map bounds
	const clipHandle_t h = CM_InlineModel(0);
	CM_ModelBounds(h, mins, maxs);
	SV_CreateworldSector(0, mins, maxs);
}

/*
===============
SV_UnlinkEntity

===============
*/
#ifdef SP_GAME
void SV_UnlinkEntity(gentity_t * g_ent)
{
	// this should never be called with a freed entity
	if (!g_ent->inuse)
	{
		return;
	}
#else
void SV_UnlinkEntity(sharedEntity_t * g_ent)
{
#endif

	svEntity_t* ent = SV_SvEntityForGentity(g_ent);

#ifdef SP_GAME
	g_ent->linked = qfalse;
#else
	g_ent->r.linked = qfalse;
#endif

	worldSector_t* ws = ent->worldSector;
	if (!ws)
	{
		return; // not linked in anywhere
	}
	ent->worldSector = nullptr;

	if (ws->entities == ent)
	{
		ws->entities = ent->nextEntityInWorldSector;
		return;
	}

	for (svEntity_t* scan = ws->entities; scan; scan = scan->nextEntityInWorldSector)
	{
		if (scan->nextEntityInWorldSector == ent)
		{
			scan->nextEntityInWorldSector = ent->nextEntityInWorldSector;
			return;
		}
	}

	Com_Printf("WARNING: SV_UnlinkEntity: not found in worldSector\n");
}

// (DH 2026-12-11) A map can have open space that its compiler wrongly sealed off as "outside the level"
// (duel_tfu_tie_hangar: the floor north of the broken ship, a BSP leaf with area -1). Seen from there no entity is sent
// while the world still draws in full, and an entity in it is sent to no one: every player, NPC and crate vanished
// while he or it was in there. Such a point is moved to the nearest point round it that is in the level and in plain
// sight of it (here for an entity that touches no leaf of the level; the eye or camera of a snapshot: CG_GetCameraPos in
// the game module). Inside a wall (noclip) as before.
static qboolean SV_PointInLevel(const vec3_t point)
{
	const int leafnum = CM_PointLeafnum(point);
	return static_cast<qboolean>(CM_LeafArea(leafnum) >= 0 && CM_LeafCluster(leafnum) >= 0);
}

#ifdef SP_GAME
static void SV_ViewPointInLevel(vec3_t point)
{
#else
void SV_ViewPointInLevel(vec3_t point)
{
#endif
	if (SV_PointInLevel(point) || CM_PointContents(point, 0) & MASK_SOLID)
	{
		return;
	}
	static const float ring[] = { 16.0f, 32.0f, 48.0f, 64.0f, 96.0f, 128.0f, 192.0f, 256.0f };
	static const float dirs[10][3] = {
		{ 1.0f, 0.0f, 0.0f },{ -1.0f, 0.0f, 0.0f },{ 0.0f, 1.0f, 0.0f },{ 0.0f, -1.0f, 0.0f },
		{ 0.707f, 0.707f, 0.0f },{ -0.707f, 0.707f, 0.0f },{ 0.707f, -0.707f, 0.0f },{ -0.707f, -0.707f, 0.0f },
		{ 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	for (const float radius : ring)
	{
		for (const auto& dir : dirs)
		{
			vec3_t test;
			VectorMA(point, radius, dir, test);
			if (!SV_PointInLevel(test))
			{
				continue;
			}
			trace_t trace;
#ifdef SP_GAME
			CM_BoxTrace(&trace, point, test, vec3_origin, vec3_origin, 0, MASK_SOLID);
#else
			CM_BoxTrace(&trace, point, test, vec3_origin, vec3_origin, 0, MASK_SOLID, qfalse);
#endif
			if (trace.startsolid || trace.fraction < 1.0f)
			{
				continue;
			}
			VectorCopy(test, point);
			return;
		}
	}
}

/*
===============
SV_LinkEntity

===============
*/
#ifdef SP_GAME
constexpr auto MAX_TOTAL_ENT_LEAFS = 128;

void SV_LinkEntity(gentity_t * g_ent)
{
#else
#define MAX_TOTAL_ENT_LEAFS		128

void SV_LinkEntity(sharedEntity_t * g_ent)
{
#endif
	int leafs[MAX_TOTAL_ENT_LEAFS];
	int i = 0;
	int lastLeaf = 0;

#ifdef SP_GAME
	// this should never be called with a freed entity
	if (!g_ent->inuse)
	{
		return;
	}
#endif

	svEntity_t* ent = SV_SvEntityForGentity(g_ent);

	if (ent->worldSector)
	{
		SV_UnlinkEntity(g_ent); // unlink from old position
	}

	// encode the size into the entityState_t for client prediction
#ifdef SP_GAME
	if (g_ent->bmodel)
	{
#else
	if (g_ent->r.bmodel)
	{
#endif
		g_ent->s.solid = SOLID_BMODEL; // a solid_box will never create this value
	}
#ifdef SP_GAME
	else if (g_ent->contents & (CONTENTS_SOLID | CONTENTS_BODY))
	{
		// assume that x/y are equal and symetric
		i = g_ent->maxs[0];
		if (i < 1)
			i = 1;
		if (i > 255)
			i = 255;

		// z is not symetric
		int j = (-g_ent->mins[2]);
		if (j < 1)
			j = 1;
		if (j > 255)
			j = 255;

		// and z maxs can be negative...
		int k = (g_ent->maxs[2] + 32);
#else
	else if (g_ent->r.contents & (CONTENTS_SOLID | CONTENTS_BODY))
	{
		// assume that x/y are equal and symetric
		i = g_ent->r.maxs[0];
		if (i < 1)
			i = 1;
		if (i > 255)
			i = 255;

		// z is not symetric
		int j = -g_ent->r.mins[2];
		if (j < 1)
			j = 1;
		if (j > 255)
			j = 255;

		// and z maxs can be negative...
		int k = g_ent->r.maxs[2] + 32;
#endif
		if (k < 1)
			k = 1;
		if (k > 255)
			k = 255;

		g_ent->s.solid = (k << 16) | (j << 8) | i;
#ifdef SP_GAME
	}
	else
	{
		g_ent->s.solid = 0;
	}

	// get the position
	const float* origin = g_ent->currentOrigin;
	const float* angles = g_ent->currentAngles;

	// set the abs box
	if (g_ent->bmodel && (angles[0] || angles[1] || angles[2]))
	{
		// expand for rotation
		const float max = RadiusFromBounds(g_ent->mins, g_ent->maxs);
		for (int i1 = 0; i1 < 3; i1++)
		{
			g_ent->absmin[i1] = origin[i1] - max;
			g_ent->absmax[i1] = origin[i1] + max;
		}
	}
	else
	{
		// normal
		VectorAdd(origin, g_ent->mins, g_ent->absmin);
		VectorAdd(origin, g_ent->maxs, g_ent->absmax);
	}

	// because movement is clipped an epsilon away from an actual edge,
	// we must fully check even when bounding boxes don't quite touch
	g_ent->absmin[0] -= 1;
	g_ent->absmin[1] -= 1;
	g_ent->absmin[2] -= 1;
	g_ent->absmax[0] += 1;
	g_ent->absmax[1] += 1;
	g_ent->absmax[2] += 1;
#else
		if (g_ent->s.solid == SOLID_BMODEL)
		{
			//yikes, this would make everything explode violently.
			g_ent->s.solid = k << 16 | j << 8 | i - 1;
		}
	}
	else
	{
		g_ent->s.solid = 0;
	}

	// get the position
	const float* origin = g_ent->r.currentOrigin;
	const float* angles = g_ent->r.currentAngles;

	// set the abs box
	if (g_ent->r.bmodel && (angles[0] || angles[1] || angles[2]))
	{
		const float max = RadiusFromBounds(g_ent->r.mins, g_ent->r.maxs);
		for (i = 0; i < 3; i++)
		{
			g_ent->r.absmin[i] = origin[i] - max;
			g_ent->r.absmax[i] = origin[i] + max;
		}
	}
	else
	{
		// normal
		VectorAdd(origin, g_ent->r.mins, g_ent->r.absmin);
		VectorAdd(origin, g_ent->r.maxs, g_ent->r.absmax);
	}

	// because movement is clipped an epsilon away from an actual edge,
	// we must fully check even when bounding boxes don't quite touch
	g_ent->r.absmin[0] -= 1;
	g_ent->r.absmin[1] -= 1;
	g_ent->r.absmin[2] -= 1;
	g_ent->r.absmax[0] += 1;
	g_ent->r.absmax[1] += 1;
	g_ent->r.absmax[2] += 1;
#endif

	// link to PVS leafs
	ent->numClusters = 0;
	ent->lastCluster = 0;
	ent->areanum = -1;
	ent->areanum2 = -1;

	//get all leafs, including solids
#ifdef SP_GAME
	const int num_leafs = CM_BoxLeafnums(g_ent->absmin, g_ent->absmax,
		leafs, MAX_TOTAL_ENT_LEAFS, &lastLeaf);
#else
	const int num_leafs = CM_BoxLeafnums(g_ent->r.absmin, g_ent->r.absmax,
		leafs, MAX_TOTAL_ENT_LEAFS, &lastLeaf);
#endif

	// if none of the leafs were inside the map, the
	// entity is outside the world and can be considered unlinked
	if (!num_leafs)
	{
		return;
	}

	// set areas, even from clusters that don't fit in the entity array
	for (i = 0; i < num_leafs; i++)
	{
		const int area = CM_LeafArea(leafs[i]);
		if (area != -1)
		{
			// doors may legally straggle two areas,
			// but nothing should evern need more than that
			if (ent->areanum != -1 && ent->areanum != area)
			{
				if (ent->areanum2 != -1 && ent->areanum2 != area && sv.state == SS_LOADING)
				{
					Com_DPrintf("Object %i touching 3 areas at %f %f %f\n",
						g_ent->s.number,
#ifdef SP_GAME
						g_ent->absmin[0], g_ent->absmin[1], g_ent->absmin[2]);
#else
						g_ent->r.absmin[0], g_ent->r.absmin[1], g_ent->r.absmin[2]);
#endif
				}
				ent->areanum2 = area;
			}
			else
			{
				ent->areanum = area;
			}
		}
	}

	// store as many explicit clusters as we can
	ent->numClusters = 0;
	for (i = 0; i < num_leafs; i++)
	{
		const int cluster = CM_LeafCluster(leafs[i]);
		if (cluster != -1)
		{
			ent->clusternums[ent->numClusters++] = cluster;
			if (ent->numClusters == MAX_ENT_CLUSTERS)
			{
				break;
			}
		}
	}

	// store off a last cluster if we need to
	if (i != num_leafs)
	{
		ent->lastCluster = CM_LeafCluster(lastLeaf);
	}

	// (DH) touching no leaf of the level (space the map wrongly sealed off): take the area round it
	if (ent->areanum == -1 && ent->numClusters == 0)
	{
		vec3_t centre;
#ifdef SP_GAME
		VectorAdd(g_ent->absmin, g_ent->absmax, centre);
#else
		VectorAdd(g_ent->r.absmin, g_ent->r.absmax, centre);
#endif
		VectorScale(centre, 0.5f, centre);
		SV_ViewPointInLevel(centre);
		const int centre_leaf = CM_PointLeafnum(centre);
		if (CM_LeafArea(centre_leaf) >= 0 && CM_LeafCluster(centre_leaf) >= 0)
		{
			ent->areanum = CM_LeafArea(centre_leaf);
			ent->clusternums[ent->numClusters++] = CM_LeafCluster(centre_leaf);
		}
	}

#ifndef SP_GAME
	g_ent->r.linkcount++;
#endif

	// find the first world sector node that the ent's box crosses
	worldSector_t* node = sv_worldSectors;
	while (true)
	{
		if (node->axis == -1)
			break;
#ifdef SP_GAME
		if (g_ent->absmin[node->axis] > node->dist)
			node = node->children[0];
		else if (g_ent->absmax[node->axis] < node->dist)
			node = node->children[1];
#else
		if (g_ent->r.absmin[node->axis] > node->dist)
			node = node->children[0];
		else if (g_ent->r.absmax[node->axis] < node->dist)
			node = node->children[1];
#endif
		else
			break; // crosses the node
	}

	// link it in
	ent->worldSector = node;
	ent->nextEntityInWorldSector = node->entities;
	node->entities = ent;

#ifdef SP_GAME
	g_ent->linked = qtrue;
#else
	g_ent->r.linked = qtrue;
#endif
	}

/*
============================================================================

AREA QUERY

Fills in a list of all entities who's absmin / absmax intersects the given
bounds.  This does NOT mean that they actually touch in the case of bmodels.
============================================================================
*/
#ifdef SP_GAME
using areaParms_t = struct
{
#else
using areaParms_t = struct areaParms_s
{
#endif
	const float* mins;
	const float* maxs;
#ifdef SP_GAME
	gentity_t** list;
#else
	int* list;
#endif
	int count, maxcount;
};

/*
====================
SV_AreaEntities_r

====================
*/
#ifdef SP_GAME
static void SV_AreaEntities_r(const worldSector_t* node, areaParms_t* ap)
{
	svEntity_t* next = nullptr;

	for (const svEntity_t* check = node->entities; check; check = next)
	{
#else
void SV_AreaEntities_r(const worldSector_t * node, areaParms_t * ap)
{
	svEntity_t* next = nullptr;

	for (svEntity_t* check = node->entities; check; check = next)
	{
#endif
		next = check->nextEntityInWorldSector;

#ifdef SP_GAME
		gentity_t* gcheck = SV_GEntityForSvEntity(check);

		if (gcheck->absmin[0] > ap->maxs[0]
			|| gcheck->absmin[1] > ap->maxs[1]
			|| gcheck->absmin[2] > ap->maxs[2]
			|| gcheck->absmax[0] < ap->mins[0]
			|| gcheck->absmax[1] < ap->mins[1]
			|| gcheck->absmax[2] < ap->mins[2])
		{
#else
		const sharedEntity_t* gcheck = SV_GEntityForSvEntity(check);

		if (gcheck->r.absmin[0] > ap->maxs[0]
			|| gcheck->r.absmin[1] > ap->maxs[1]
			|| gcheck->r.absmin[2] > ap->maxs[2]
			|| gcheck->r.absmax[0] < ap->mins[0]
			|| gcheck->r.absmax[1] < ap->mins[1]
			|| gcheck->r.absmax[2] < ap->mins[2])
		{
#endif
			continue;
		}

		if (ap->count == ap->maxcount)
		{
#ifdef SP_GAME
			Com_DPrintf("SV_AreaEntities: reached maxcount (%d)\n", ap->maxcount);
			return;
		}

		ap->list[ap->count] = gcheck;
#else
			Com_DPrintf("SV_AreaEntities: MAXCOUNT\n");
			return;
		}

		ap->list[ap->count] = check - sv.svEntities;
#endif
		ap->count++;
	}

	if (node->axis == -1)
	{
		return; // terminal node
	}

	// recurse down both sides
	if (ap->maxs[node->axis] > node->dist)
	{
		SV_AreaEntities_r(node->children[0], ap);
	}
	if (ap->mins[node->axis] < node->dist)
	{
		SV_AreaEntities_r(node->children[1], ap);
	}
}

/*
================
SV_AreaEntities
================
*/
#ifdef SP_GAME
int SV_AreaEntities(const vec3_t mins, const vec3_t maxs, gentity_t * *elist, const int maxcount)
{
#else
int SV_AreaEntities(const vec3_t mins, const vec3_t maxs, int* elist, const int maxcount)
{
#endif
	areaParms_t ap{};

	ap.mins = mins;
	ap.maxs = maxs;
	ap.list = elist;
	ap.count = 0;
	ap.maxcount = maxcount;

	SV_AreaEntities_r(sv_worldSectors, &ap);

	return ap.count;
}

/*
===============
SV_SectorList_f
===============
*/
void SV_SectorList_f()
{
	for (int i = 0; i < AREA_NODES; i++)
	{
		const worldSector_t* sec = &sv_worldSectors[i];

		int c = 0;
		for (const svEntity_t* ent = sec->entities; ent; ent = ent->nextEntityInWorldSector)
		{
			c++;
		}
		Com_Printf("sector %i: %i entities\n", i, c);
	}
}

//===========================================================================
#ifdef SP_GAME
struct moveclip_t
{
	vec3_t boxmins = { 0, 0, 0 }, boxmaxs = { 0, 0, 0 }; // enclose the test object along entire move
	const float* mins = NULL;
	const float* maxs = NULL; // size of the moving object
	/*
	Ghoul2 Insert Start
	*/
	vec3_t start = { 0, 0, 0 };
	/*
	Ghoul2 Insert End
	*/
	vec3_t end = { 0, 0, 0 };
	int passEntityNum = ENTITYNUM_NONE;
	int contentmask = 0;
	/*
	Ghoul2 Insert Start
	*/
	EG2_Collision eG2TraceType = G2_NOCOLLIDE;
	int useLod = 0;
#else
using moveclip_t = struct moveclip_s
{
	vec3_t boxmins, boxmaxs; // enclose the test object along entire move
	const float* mins;
	const float* maxs; // size of the moving object
	/*
	Ghoul2 Insert Start
	*/
	vec3_t start;

	vec3_t end;

	int pass_entity_num;
	int contentmask;
	int capsule;

	int traceFlags;
	int useLod;
#endif
	trace_t trace; // make sure nothing goes under here for Ghoul2 collision purposes
	/*
	Ghoul2 Insert End
	*/
};

// does a figure count as one of the living for the movement of figures (CONTENTS_FIGUREMOVE)? 1 yes, 0 no: dead, or (SP) knocked
// down and lying as a ragdoll (PMF_RAG_LYING - the living walk through him as through the dead, DH 2026-12-11)
static int SV_WalksAlive(const playerState_t* ps)
{
#ifdef SP_GAME
	return ps->stats[STAT_HEALTH] > 0 && !(ps->pm_flags & PMF_RAG_LYING) ? 1 : 0;
#else
	return ps->stats[STAT_HEALTH] > 0 ? 1 : 0;
#endif
}

#ifdef SP_GAME
/*
====================
SV_ClipMoveToEntities

====================
*/
static void SV_ClipMoveToEntities(moveclip_t* clip)
{
	// Move large arrays off stack → static scratch (SV is single-threaded)
	static gentity_t* touchlist[MAX_GENTITIES];

	gentity_t* owner = NULL;
	trace_t trace;
	trace_t old_trace;

	// Safety: validate input
	if (clip == NULL)
	{
		Com_Printf("SV_ClipMoveToEntities: NULL clip pointer\n");
		return;
	}
#else
// The mask an entity's box is traced with. Its box counts as CONTENTS_BODY; a trace that asks for CONTENTS_THINGBOX meets the
// box of a solid thing that is no figure as solid (DH 2026-12-11: a body lies on a crate - the client's ragdolls, cg_predict.c
// CG_ClipMoveToEntities, which goes by the same eType).
static int SV_BoxMask(const sharedEntity_t * touch, const int contentmask)
{
	return contentmask & CONTENTS_THINGBOX && !touch->r.bmodel && touch->s.eType == ET_GENERAL ? contentmask | CONTENTS_BODY
		: contentmask;
}

/*
====================
SV_ClipToEntity

====================
*/
void SV_ClipToEntity(trace_t * trace, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int entityNum, const int contentmask, const int capsule)
{
	const sharedEntity_t* touch = SV_GentityNum(entityNum);

	Com_Memset(trace, 0, sizeof(trace_t));

	// if it doesn't have any brushes of a type we
	// are looking for, ignore it
	if (!(contentmask & touch->r.contents))
	{
		trace->fraction = 1.0;
		return;
	}

	// might intersect, so do an exact clip
	const int box_mask = SV_BoxMask(touch, contentmask);
	turnedBox_t turned;
	if (!touch->r.bmodel && TB_Make(&turned, touch->r.currentOrigin, touch->r.mins, touch->r.maxs, touch->s.userVec1,
		touch->s.userVec2))
	{
		// a thing the physics turned: its box as it lies (qcommon/q_turnedbox.h)
		TB_Trace(trace, start, end, mins ? mins : vec3_origin, maxs ? maxs : vec3_origin, &turned, CONTENTS_BODY, box_mask);
	}
	else
	{
		const clipHandle_t clip_handle = SV_clip_handleForEntity(touch);

		const float* origin = touch->r.currentOrigin;
		const float* angles = touch->r.currentAngles;

		if (!touch->r.bmodel)
		{
			angles = vec3_origin; // boxes don't rotate
		}

		CM_TransformedBoxTrace(trace, start, end,
			mins, maxs, clip_handle, box_mask,
			origin, angles, capsule);
	}

	if (trace->fraction < 1)
	{
		trace->entityNum = touch->s.number;
	}
}

/*
====================
SV_ClipMoveToEntities

====================
*/
static void SV_ClipMoveToEntities(moveclip_t * clip)
{
	static int touchlist[MAX_GENTITIES];
	int passEnt = 0;
	trace_t trace, old_trace = { 0 };
	int thisOwnerShared = 1;
#endif

	// Collect entities potentially intersecting the swept box
	const int num = SV_AreaEntities(clip->boxmins, clip->boxmaxs, touchlist, MAX_GENTITIES);

#ifdef SP_GAME
	// Resolve owner of the pass entity, if any
	gentity_t* passEnt = NULL;
	if (clip->passEntityNum != ENTITYNUM_NONE)
	{
		passEnt = SV_GentityNum(clip->passEntityNum);
		if (passEnt != NULL)
		{
			owner = passEnt->owner;
		}
	}
	// a figure's own movement (CONTENTS_FIGUREMOVE in the mask): is the figure that moves alive (1) or a body (0)? (one
	// knocked down who lies as a ragdoll is a body here: PMF_RAG_LYING)
	const int moverAlive = clip->contentmask & CONTENTS_FIGUREMOVE && passEnt != NULL && passEnt->client != NULL
		? SV_WalksAlive(passEnt->client) : -1;

	for (int i = 0; i < num; i++)
	{
		if (clip->trace.allsolid == qtrue)
		{
			return;
		}

		gentity_t* touch = touchlist[i];
		if (touch == NULL)
		{
			continue;
		}

		// --------------------------------------------------------------------
		// Ignore entities we should not collide with
		// --------------------------------------------------------------------
		if (clip->passEntityNum != ENTITYNUM_NONE)
		{
			// Don't clip against the pass entity itself
			if (touch->s.number == clip->passEntityNum)
			{
				continue;
			}

			// Don't clip against missiles owned by the pass entity
			if (touch->owner != NULL && touch->owner->s.number == clip->passEntityNum)
			{
				continue;
			}

			// Don't clip against the owner itself
			if (owner == touch)
			{
				continue;
			}

			// Don't clip against other missiles from the same owner
			if (owner != NULL && touch->owner == owner)
			{
				continue;
			}
		}

		// --------------------------------------------------------------------
		// Content mask filter
		// --------------------------------------------------------------------
		if ((clip->contentmask & touch->contents) == 0)
		{
			continue;
		}

		// a living figure and a body do not block each other's movement (CONTENTS_FIGUREMOVE, DH 2026-12-11): the living
		// walk through the dead, as in multiplayer - their feet step onto the body (foot IK). Two bodies, two living figures:
		// as ever.
		if (moverAlive >= 0 && touch->client != NULL && SV_WalksAlive(touch->client) != moverAlive)
		{
			continue;
		}

		// --------------------------------------------------------------------
		// Exact box trace against this entity
		// --------------------------------------------------------------------
		// (an entity's box counts as CONTENTS_BODY; a trace that asks for CONTENTS_THINGBOX - a ragdoll's - meets the box
		// of a solid thing that is no figure as solid: a body lies on a crate)
		int box_mask = clip->contentmask;
		if (box_mask & CONTENTS_THINGBOX && touch->bmodel == qfalse && touch->client == NULL && touch->contents & CONTENTS_SOLID)
		{
			box_mask |= CONTENTS_BODY;
		}
		turnedBox_t turned;
		if (touch->bmodel == qfalse && TB_Make(&turned, touch->currentOrigin, touch->mins, touch->maxs, touch->s.userVec1,
			touch->s.userVec2))
		{
			// a thing the physics turned: its box as it lies (qcommon/q_turnedbox.h)
			trace = trace_t();
#else
	if (clip->pass_entity_num != ENTITYNUM_NONE)
	{
		passEnt = SV_GentityNum(clip->pass_entity_num)->r.ownerNum;
		if (passEnt == ENTITYNUM_NONE)
		{
			passEnt = -1;
		}
	}
	else
	{
		passEnt = -1;
	}

	if (SV_GentityNum(clip->pass_entity_num)->r.svFlags & SVF_OWNERNOTSHARED)
	{
		thisOwnerShared = 0;
	}

	// a figure's own movement (CONTENTS_FIGUREMOVE in the mask), as SP: is the figure that moves alive (1) or a body (0)?
	const playerState_t* mover = clip->contentmask & CONTENTS_FIGUREMOVE && clip->pass_entity_num != ENTITYNUM_NONE
		? SV_GentityNum(clip->pass_entity_num)->playerState : NULL;

	for (int i = 0; i < num; i++)
	{
		if (clip->trace.allsolid)
		{
			return;
		}
		sharedEntity_t* touch = SV_GentityNum(touchlist[i]);

		// see if we should ignore this entity
		if (clip->pass_entity_num != ENTITYNUM_NONE)
		{
			if (touchlist[i] == clip->pass_entity_num)
			{
				continue; // don't clip against the pass entity
			}
			if (touch->r.ownerNum == clip->pass_entity_num)
			{
				if (touch->r.svFlags & SVF_OWNERNOTSHARED)
				{
					// (a Mission's shots carry CONTENTS_SHOTCLIP as well, as SP's do: it is still a shot)
					if ((clip->contentmask & ~CONTENTS_SHOTCLIP) != (MASK_SHOT | CONTENTS_LIGHTSABER) &&
						(clip->contentmask & ~CONTENTS_SHOTCLIP) != (MASK_SHOT))
					{
						//it's not a laser hitting the other "missile", don't care then
						continue;
					}
				}
				else
				{
					continue; // don't clip against own missiles
				}
			}
			if (touch->r.ownerNum == passEnt &&
				!(touch->r.svFlags & SVF_OWNERNOTSHARED) &&
				thisOwnerShared)
			{
				continue; // don't clip against other missiles from our owner
			}

			if (touch->s.eType == ET_MISSILE &&
				!(touch->r.svFlags & SVF_OWNERNOTSHARED) &&
				touch->r.ownerNum == passEnt)
			{
				//blah, hack
				continue;
			}
		}

		// if it doesn't have any brushes of a type we
		// are looking for, ignore it
		if (!(clip->contentmask & touch->r.contents))
		{
			continue;
		}

		if (((clip->contentmask & ~CONTENTS_SHOTCLIP) == (MASK_SHOT | CONTENTS_LIGHTSABER) || (clip->contentmask & ~
			CONTENTS_SHOTCLIP) == MASK_SHOT) && (touch->r.
				contents > 0 && touch->r.contents & CONTENTS_NOSHOT))
		{
			continue;
		}

		// a living figure and a body do not block each other's movement (CONTENTS_FIGUREMOVE)
		if (mover && touch->playerState && SV_WalksAlive(touch->playerState) != SV_WalksAlive(mover))
		{
			continue;
		}

		// might intersect, so do an exact clip
		const int box_mask = SV_BoxMask(touch, clip->contentmask);
		turnedBox_t turned;
		if (!touch->r.bmodel && TB_Make(&turned, touch->r.currentOrigin, touch->r.mins, touch->r.maxs, touch->s.userVec1,
			touch->s.userVec2))
		{
			// a thing the physics turned: its box as it lies (qcommon/q_turnedbox.h)
			Com_Memset(&trace, 0, sizeof trace);
#endif
			TB_Trace(&trace, clip->start, clip->end, clip->mins, clip->maxs, &turned, CONTENTS_BODY, box_mask);
		}
		else
		{
#ifdef SP_GAME
			const clipHandle_t clip_handle = SV_ClipHandleForEntity(touch);

			const float* origin = touch->currentOrigin;
			const float* angles = touch->currentAngles;

			// Non-bmodels do not rotate
			if (touch->bmodel == qfalse)
			{
				angles = vec3_origin;
			}

#ifdef __MACOS__
			CM_TransformedBoxTrace(&trace, (float*)clip->start, (float*)clip->end,
				(float*)clip->mins, (float*)clip->maxs,
				clip_handle, box_mask,
				origin, angles);
#else
			CM_TransformedBoxTrace(&trace, clip->start, clip->end,
				clip->mins, clip->maxs,
				clip_handle, box_mask,
				origin, angles);
#endif
		}

		old_trace = clip->trace;

		// --------------------------------------------------------------------
		// Merge allsolid / startsolid state
		// --------------------------------------------------------------------
		if (trace.allsolid == qtrue)
		{
			if (clip->trace.allsolid == qfalse)
			{
				clip->trace.entityNum = touch->s.number;
			}
			clip->trace.allsolid = qtrue;
			trace.entityNum = touch->s.number;
		}
		else if (trace.startsolid == qtrue)
		{
			if (clip->trace.startsolid == qfalse)
			{
				clip->trace.entityNum = touch->s.number;
			}
			clip->trace.startsolid = qtrue;
			trace.entityNum = touch->s.number;
		}

		// --------------------------------------------------------------------
		// Keep the closest hit
		// --------------------------------------------------------------------
		if (trace.fraction < clip->trace.fraction)
		{
			const qboolean oldStart = clip->trace.startsolid;

			trace.entityNum = touch->s.number;
			clip->trace = trace;

			if (oldStart == qtrue)
			{
				clip->trace.startsolid = qtrue;
			}
		}

		// --------------------------------------------------------------------
		// Ghoul2 collision refinement
		// --------------------------------------------------------------------
		if (trace.entityNum == touch->s.number &&
			clip->eG2TraceType != G2_NOCOLLIDE &&
			touch->ghoul2.size() &&
			(touch->contents & CONTENTS_LIGHTSABER) == 0)
		{
			int old_trace_rec_size = 0;
			int new_trace_rec_size = 0;

			// Count existing collision records
			for (int z = 0; z < MAX_G2_COLLISIONS; z++)
			{
				if (clip->trace.G2CollisionMap[z].mEntityNum != -1)
				{
					old_trace_rec_size++;
				}
			}

			// Compute radius for Ghoul2 collision
			const float radius = (clip->maxs[0] - clip->mins[0]) * 0.5f;

			// Use client state if present
			if (touch->client != NULL)
			{
				vec3_t world_angles{};
				world_angles[PITCH] = 0.0f;
				world_angles[YAW] = touch->client->legsYaw;
				world_angles[ROLL] = 0.0f;

				re.G2API_CollisionDetect(
					clip->trace.G2CollisionMap,
					touch->ghoul2,
					world_angles,
					touch->svFlags & SVF_USE_CURRENT_ORIGIN ? touch->currentOrigin : touch->client->origin, // (a held body hangs elsewhere)
					sv.time,
					touch->s.number,
					clip->start,
					clip->end,
					touch->s.modelScale,
					G2VertSpaceServer,
					clip->eG2TraceType,
					clip->useLod,
					radius);
			}
			else
			{
				re.G2API_CollisionDetect(
					clip->trace.G2CollisionMap,
					touch->ghoul2,
					touch->currentAngles,
					touch->currentOrigin,
					sv.time,
					touch->s.number,
					clip->start,
					clip->end,
					touch->s.modelScale,
					G2VertSpaceServer,
					clip->eG2TraceType,
					clip->useLod,
					radius);
			}

			// Count new collision records
			for (int z = 0; z < MAX_G2_COLLISIONS; z++)
			{
				if (clip->trace.G2CollisionMap[z].mEntityNum != -1)
				{
					new_trace_rec_size++;
				}
			}

			// If Ghoul2 did not add any new hits, restore previous trace
			if (new_trace_rec_size == old_trace_rec_size)
			{
				clip->trace = old_trace;
			}
			else
			{
				qboolean found = qfalse;

				for (int z = 0; z < MAX_G2_COLLISIONS; z++)
				{
					if (clip->trace.G2CollisionMap[z].mEntityNum == touch->s.number)
					{
						clip->trace.plane.normal[0] = clip->trace.G2CollisionMap[z].mCollisionNormal[0];
						clip->trace.plane.normal[1] = clip->trace.G2CollisionMap[z].mCollisionNormal[1];
						clip->trace.plane.normal[2] = clip->trace.G2CollisionMap[z].mCollisionNormal[2];
						found = qtrue;
						break;
					}
				}

				if (found == qfalse)
				{
					Com_Printf("SV_ClipMoveToEntities: Ghoul2 collision normal not found for ent %d\n",
						touch->s.number);
				}
				else
				{
					const float len = VectorLength(clip->trace.plane.normal);
					if (len <= 0.1f)
					{
						Com_Printf("SV_ClipMoveToEntities: Ghoul2 collision normal too small for ent %d\n",
							touch->s.number);
					}
				}
			}
		}
	}
		}

/*
==================
SV_Trace

Moves the given mins/maxs volume through the world from start to end.
passEntityNum and entities owned by passEntityNum are explicitly not checked.
==================
*/
/*
Ghoul2 Insert Start
*/
void SV_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int passEntityNum, const int contentmask, const EG2_Collision eG2TraceType, const int useLod)
{
	/*
	Ghoul2 Insert End
	*/
#ifdef _DEBUG
	assert(
		!Q_isnan(start[0]) && !Q_isnan(start[1]) && !Q_isnan(start[2]) && !Q_isnan(end[0]) && !Q_isnan(end[1]) && !
		Q_isnan(end[2]));
#endif// _DEBUG
#else
			const clipHandle_t clip_handle = SV_clip_handleForEntity(touch);

			float* origin = touch->r.currentOrigin;
			float* angles = touch->r.currentAngles;

			if (!touch->r.bmodel)
			{
				angles = vec3_origin; // boxes don't rotate
			}

			CM_TransformedBoxTrace(&trace, clip->start, clip->end,
				clip->mins, clip->maxs, clip_handle, box_mask,
				origin, angles, clip->capsule);
}

		if (clip->traceFlags & G2TRFLAG_DOGHOULTRACE)
		{
			// keep these older variables around for a bit, incase we need to replace them in the Ghoul2 Collision check
			old_trace = clip->trace;
		}

		if (trace.allsolid)
		{
			clip->trace.allsolid = qtrue;
			trace.entityNum = touch->s.number;
		}
		else if (trace.startsolid)
		{
			clip->trace.startsolid = qtrue;
			trace.entityNum = touch->s.number;

			//rww - added this because we want to get the number of an ent even if our trace starts inside it.
			clip->trace.entityNum = touch->s.number;
		}

		if (trace.fraction < clip->trace.fraction)
		{
			// make sure we keep a startsolid from a previous trace
			const byte oldStart = clip->trace.startsolid;

			trace.entityNum = touch->s.number;
			clip->trace = trace;
			clip->trace.startsolid = static_cast<qboolean>(static_cast<unsigned>(clip->trace.startsolid) | static_cast<
				unsigned>(oldStart));
		}
		/*
		Ghoul2 Insert Start
		*/
		//rww - since this is multiplayer and we don't have the luxury of violating networking rules in horrible ways,
		//this must be done somewhat differently.
		if (clip->traceFlags & G2TRFLAG_DOGHOULTRACE && trace.entityNum == touch->s.number && touch->ghoul2 && (clip->
			traceFlags & G2TRFLAG_HITCORPSES || !(touch->s.eFlags & EF_DEAD)))
		{
			//standard behavior will be to ignore g2 col on dead ents, but if traceFlags is set to allow, then we'll try g2 col on EF_DEAD people too.
			static G2Trace_t G2Trace;
			vec3_t vec_out;
			float radius = 0.0f;
			int new_trace_rec_size = 0;
			int z = -1;

			if (clip->mins[0] ||
				clip->maxs[0])
			{
				radius = (clip->maxs[0] - clip->mins[0]) / 2.0f;
			}

			if (clip->traceFlags & G2TRFLAG_THICK)
			{
				//if using this flag, make sure it's at least 1.0f
				if (radius < 1.0f)
				{
					radius = 1.0f;
				}
			}

			memset(&G2Trace, 0, sizeof G2Trace);
			while (new_trace_rec_size < MAX_G2_COLLISIONS)
			{
				G2Trace[new_trace_rec_size].mEntityNum = -1;
				new_trace_rec_size++;
			}

			if (touch->s.number < MAX_CLIENTS)
			{
				VectorCopy(touch->s.apos.trBase, vec_out);
			}
			else
			{
				VectorCopy(touch->r.currentAngles, vec_out);
			}
			vec_out[ROLL] = vec_out[PITCH] = 0;

			//I would think that you could trace from trace.endpos instead of clip->start, but that causes it to miss sometimes.. Not sure what it's off, but if it could be done like that, it would probably
			//be faster.
#ifndef FINAL_BUILD
			if (sv_showghoultraces->integer)
			{
				Com_Printf("Ghoul2 trace   lod=%1d   length=%6.0f   to %s\n", clip->useLod, Distance(clip->start, clip->end), re->G2API_GetModelName(*(CGhoul2Info_v*)touch->ghoul2, 0));
			}
#endif

			if (com_optvehtrace &&
				com_optvehtrace->integer &&
				touch->s.eType == ET_NPC &&
				touch->s.NPC_class == CLASS_VEHICLE &&
				touch->m_pVehicle)
			{
				//for vehicles cache the transform data.
				re->G2API_CollisionDetectCache(G2Trace, *static_cast<CGhoul2Info_v*>(touch->ghoul2), vec_out,
					touch->r.currentOrigin, sv.time, touch->s.number, clip->start, clip->end,
					touch->modelScale, G2VertSpaceServer, 0, clip->useLod, radius);
			}
			else
			{
				re->G2API_CollisionDetect(G2Trace, *static_cast<CGhoul2Info_v*>(touch->ghoul2), vec_out,
					touch->r.currentOrigin, sv.time, touch->s.number, clip->start, clip->end,
					touch->modelScale, G2VertSpaceServer, 0, clip->useLod, radius);
			}

			new_trace_rec_size = 0;
			while (new_trace_rec_size < MAX_G2_COLLISIONS)
			{
				if (G2Trace[new_trace_rec_size].mEntityNum == touch->s.number)
				{
					//ok, valid
					z = new_trace_rec_size;
					break;
				}
				if (G2Trace[new_trace_rec_size].mEntityNum == -1)
				{
					//there should not be any after the first -1
					break;
				}
				new_trace_rec_size++;
			}

			if (z == -1)
			{
				//Well then, put the trace back to the old one.
				clip->trace = old_trace;
			}
			else
			{
				//Otherwise, set the endpos/normal/etc. to the model location hit instead of leaving it out in space.
				VectorCopy(G2Trace[z].mCollisionPosition, clip->trace.endpos);
				VectorCopy(G2Trace[z].mCollisionNormal, clip->trace.plane.normal);

				if (clip->traceFlags & G2TRFLAG_GETSURFINDEX)
				{
					//we have requested that surfaceFlags be stomped over with the g2 hit surface index.
					if (clip->trace.entityNum == G2Trace[z].mEntityNum)
					{
						clip->trace.surfaceFlags = G2Trace[z].mSurfaceIndex;
					}
				}
			}
		}
		/*
		Ghoul2 Insert End
		*/
	}
}

/*
==================
SV_Trace

Moves the given mins/maxs volume through the world from start to end.
pass_entity_num and entities owned by pass_entity_num are explicitly not checked.
==================
*/
/*
Ghoul2 Insert Start
*/
void SV_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int passEntityNum, const int contentmask, const int capsule, const int traceFlags, const int useLod)
{
#endif
	/*
	Ghoul2 Insert End
	*/
	moveclip_t clip;

	if (!mins)
	{
		mins = vec3_origin;
	}
	if (!maxs)
	{
		maxs = vec3_origin;
	}

#ifdef SP_GAME
	memset(&clip, 0, sizeof(moveclip_t) - sizeof(clip.trace.G2CollisionMap));

	// clip to world
	//NOTE: this will stop not only on static architecture but also entity brushes such as
	//doors, etc.  This prevents us from being able to shorten the trace so that we can
	//ignore all ents past this endpoint... perhaps need to check the entityNum in this
	//BoxTrace or have it not clip against entity brushes here.
	CM_BoxTrace(&clip.trace, start, end, mins, maxs, 0, contentmask);
#else
	Com_Memset(&clip, 0, sizeof(moveclip_t));

	// clip to world
	CM_BoxTrace(&clip.trace, start, end, mins, maxs, 0, contentmask, capsule);
#endif
	clip.trace.entityNum = clip.trace.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	if (clip.trace.fraction == 0)
	{
		// blocked immediately by the world
		*results = clip.trace;
		return; // blocked immediately by the world
	}

	clip.contentmask = contentmask;
	/*
	Ghoul2 Insert Start
	*/
	VectorCopy(start, clip.start);
#ifdef SP_GAME
	clip.eG2TraceType = eG2TraceType;
	clip.useLod = useLod;
	/*
	Ghoul2 Insert End
	*/
	//Shorten the trace to the size of the trace until it hit the world
	VectorCopy(clip.trace.endpos, clip.end);
	//remember the current completion fraction
	const float world_frac = clip.trace.fraction;
	//set the fraction back to 1.0 for the trace vs. entities
	clip.trace.fraction = 1.0f;

	//VectorCopy( end, clip.end );
	// create the bounding box of the entire move
	// we can limit it to the part of the move not
	// already clipped off by the world, which can be
	// a significant savings for line of sight and shot traces
	clip.passEntityNum = passEntityNum;

	{
		clip.mins = mins;
		clip.maxs = maxs;
	}
#else
	clip.traceFlags = traceFlags;
	clip.useLod = useLod;
	/*
	Ghoul2 Insert End
	*/
	VectorCopy(end, clip.end);
	clip.mins = mins;
	clip.maxs = maxs;
	clip.pass_entity_num = passEntityNum;
	clip.capsule = capsule;
#endif

	// create the bounding box of the entire move
	// we can limit it to the part of the move not
	// already clipped off by the world, which can be
	// a significant savings for line of sight and shot traces
	for (int i = 0; i < 3; i++)
	{
		if (end[i] > start[i])
		{
			clip.boxmins[i] = clip.start[i] + clip.mins[i] - 1;
			clip.boxmaxs[i] = clip.end[i] + clip.maxs[i] + 1;
		}
		else
		{
			clip.boxmins[i] = clip.end[i] + clip.mins[i] - 1;
			clip.boxmaxs[i] = clip.start[i] + clip.maxs[i] + 1;
		}
	}

	// clip to other solid entities
	SV_ClipMoveToEntities(&clip);

#ifdef SP_GAME
	//scale the trace back down by the previous fraction
	clip.trace.fraction *= world_frac;
#endif
	* results = clip.trace;

	/*
	addtime:
		endMS = Sys_Milliseconds ();

		timeInTrace += endMS - startMS;
	*/
}

/*
=============
SV_PointContents
=============
*/
int SV_PointContents(const vec3_t p, const int passEntityNum)
{
#ifdef SP_GAME
	// Static to avoid 32 KB stack usage
	static gentity_t* touch[MAX_GENTITIES];
#else
	// static, off the stack (C6262; 16 KB): filled by SV_AreaEntities before it is read; nothing below calls back
	// into the game module or this function, and the server runs on the main thread only
	static int touch[MAX_GENTITIES];
#endif

	// Base contents from world
	int contents = CM_PointContents(p, 0);

	// Collect entities touching this point
	const int num = SV_AreaEntities(p, p, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
#ifdef SP_GAME
		const gentity_t* hit = touch[i];
		if (hit == NULL)
		{
			continue;
		}

		// Skip the pass entity
		if (hit->s.number == passEntityNum)
		{
			continue;
		}

		// a thing the physics turned: its box as it lies (qcommon/q_turnedbox.h)
		turnedBox_t turned;
		if (hit->bmodel == qfalse && TB_Make(&turned, hit->currentOrigin, hit->mins, hit->maxs, hit->s.userVec1, hit->s.userVec2))
		{
#else
		if (touch[i] == passEntityNum)
		{
			continue;
		}
		const sharedEntity_t* hit = SV_GentityNum(touch[i]);
		// a thing the physics turned: its box as it lies (qcommon/q_turnedbox.h)
		turnedBox_t turned;
		if (!hit->r.bmodel && TB_Make(&turned, hit->r.currentOrigin, hit->r.mins, hit->r.maxs, hit->s.userVec1, hit->s.userVec2))
		{
#endif
			if (TB_Inside(&turned, p))
			{
				contents |= CONTENTS_BODY; // (as a box entity's: CM_TempBoxModel)
			}
			continue;
		}

#ifdef SP_GAME
		// Exact transformed contents test
		const clipHandle_t clip_handle = SV_ClipHandleForEntity(hit);

		const int c2 = CM_TransformedPointContents(
			p,
			clip_handle,
			hit->s.origin,
			hit->s.angles
		);
#else
		// might intersect, so do an exact clip
		const clipHandle_t clip_handle = SV_clip_handleForEntity(hit);

		const int c2 = CM_TransformedPointContents(p, clip_handle, hit->r.currentOrigin, hit->r.currentAngles);
#endif

		contents |= c2;
		}

	return contents;
	}