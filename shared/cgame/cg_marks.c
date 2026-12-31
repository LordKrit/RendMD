#include "cgame/cgi_names.h"

#include "game/shr_names.h"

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

// cg_marks.c -- wall marks

#include <string.h>
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include "cgame/cg_local.h"
#include <rd-common/tr_types.h>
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

// cg_marks.c -- wall marks

#include "cgame/cg_local.h"
#include <qcommon/q_shared.h>
#endif
#include "game/md_brushcrates.h"

/*
===================================================================

MARK POLYS

===================================================================
*/

markPoly_t cg_activeMarkPolys; // double linked list
markPoly_t* cg_freeMarkPolys; // single linked list
markPoly_t cg_markPolys[MAX_MARK_POLYS];

#ifndef SP_GAME
static int markTotal;
#endif

/*
===================
CG_InitMarkPolys

This is called at startup and for tournement restarts
===================
*/
void CG_InitMarkPolys(void)
{
	memset(cg_markPolys, 0, sizeof cg_markPolys);

	cg_activeMarkPolys.nextMark = &cg_activeMarkPolys;
	cg_activeMarkPolys.prevMark = &cg_activeMarkPolys;
	cg_freeMarkPolys = cg_markPolys;
	for (int i = 0; i < MAX_MARK_POLYS - 1; i++)
	{
		cg_markPolys[i].nextMark = &cg_markPolys[i + 1];
	}
}

/*
==================
CG_FreeMarkPoly
==================
*/
static void CG_FreeMarkPoly(markPoly_t* le)
{
	// FIX: ensure prevMark is valid
	if (!le->prevMark)
	{
		SHR_CG_Error("CG_FreeLocalEntity: not active");
#ifndef SP_GAME
		return; // prevent null dereference
	}

	// FIX: ensure nextMark is valid before dereferencing
	if (!le->nextMark)
	{
		trap->Error(ERR_DROP, "CG_FreeLocalEntity: corrupted nextMark");
		return;
#endif
	}

	// unlink from active list
	le->prevMark->nextMark = le->nextMark;

#ifdef SP_GAME
	if (le->nextMark)  // SAFETY FIX
	{
#endif
		le->nextMark->prevMark = le->prevMark;
#ifdef SP_GAME
	}
#endif

	// push onto free list
	le->nextMark = cg_freeMarkPolys;
	cg_freeMarkPolys = le;
}

/*
===================
CG_AllocMark

Will allways succeed, even if it requires freeing an old active mark
===================
*/
markPoly_t* CG_AllocMark(void)
{
	if (!cg_freeMarkPolys)
	{
#ifndef SP_GAME
		// no free entities, so free the one at the end of the chain
		// remove the oldest active entity
		if (!cg_activeMarkPolys.prevMark)
		{
			// nothing to free, pool exhausted/corrupted
			return NULL;
		}
#endif
		// no free entities, so free the one at the end of the chain
		const int time = cg_activeMarkPolys.prevMark->time;

		while (cg_activeMarkPolys.prevMark && time == cg_activeMarkPolys.prevMark->time)
		{
			CG_FreeMarkPoly(cg_activeMarkPolys.prevMark);
		}
	}

	// SAFETY FIX: still no free marks?
	if (!cg_freeMarkPolys)
	{
		// nothing to allocate, avoid null dereference
		return NULL;
	}

	markPoly_t* le = cg_freeMarkPolys;
	cg_freeMarkPolys = cg_freeMarkPolys->nextMark;

	memset(le, 0, sizeof(*le));

	// link into the active list
	le->nextMark = cg_activeMarkPolys.nextMark;
	le->prevMark = &cg_activeMarkPolys;
	cg_activeMarkPolys.nextMark->prevMark = le;
	cg_activeMarkPolys.nextMark = le;

	return le;
}

/*
===========================================================================
Marks on things (dennis 2026-12-27: "after a box has been pushed it no longer seems to react to saber impacts", "blaster shots
and explosions don't mark pushed boxes either").

A box that was pushed is no part of the map any more but an entity with a model (g_things.c). The marks, sparks and sounds of a
blade were for the map alone, and its trace goes through an entity's box; and what cuts the marks of blades, shots, explosions
and lightning out of the map (the renderer's MarkFragments) knows the map's own surfaces only - so nothing was seen or heard on
such a box. Here the blade is traced against the model's own triangles, as they are drawn, and the marks are cut out of them.
Such a mark is kept in the model's own space: it goes with the box, however that turns or falls.

The crates of the map next to one that was pushed still stand there, but they are drawn as models too (CG_DrawCrates): their
marks are cut out of those, and stay where they are.
===========================================================================
*/
#define THING_MESHES 256 // models read at a time (each crate has its own)
#define THING_TRIS 32768 // ... and their triangles, all of them
#define THING_REACH 256.0f // units: what is further from its origin than this meets none of its model
#define THING_MARK_BEFORE 32.0f // units: so far before its place a mark finds a surface (as the renderer's MarkFragments) ...
#define THING_MARK_BEHIND 20.0f // ... and so far behind it
#define THING_MARK_OFF 0.1f // units: and lies this far over it
#define THING_MARK_FRAGMENTS 64 // one shot's or explosion's on all things together at most
#define THING_MARK_POINTS 256
#define THING_CLIP_MOST 20 // corners of a polygon while it is cut

typedef struct thingMesh_s
{
	char name[MAX_QPATH];
	int first, count; // its triangles in cg_thingTris (count 0: no md3 this reads)
	float radius; // round its origin
} thingMesh_t;

// what a mark can fall on: all that is between its four sides, before and behind its place
typedef struct markVolume_s
{
	vec3_t into; // the way it is thrown
	vec3_t normals[6]; // (looking in)
	float dists[6];
	vec3_t mins, maxs; // the box round it
} markVolume_t;

static thingMesh_t cg_thingMeshes[THING_MESHES];
static int cg_numThingMeshes = 0;
static vec3_t cg_thingTris[THING_TRIS][3];
static int cg_numThingTris = 0;

static int CG_ThingInt(const unsigned char* md3, const int len, const int at)
{
	int v = 0;
	if (at >= 0 && at <= len - 4)
	{
		memcpy(&v, md3 + at, 4);
	}
	return v;
}

// the triangles of its first frame go to the newest of cg_thingMeshes
static void CG_ThingMeshTake(const unsigned char* md3, const int len)
{
	thingMesh_t* mesh = &cg_thingMeshes[cg_numThingMeshes - 1];
	float most = 0.0f;
	if (!md3 || len < 108 || memcmp(md3, "IDP3", 4) != 0)
	{
		return;
	}
	const int num_surfaces = CG_ThingInt(md3, len, 84);
	int surface = CG_ThingInt(md3, len, 100);
	for (int s = 0; s < num_surfaces && surface > 0 && surface <= len - 108; s++)
	{
		const int num_verts = CG_ThingInt(md3, len, surface + 80);
		const int num_tris = CG_ThingInt(md3, len, surface + 84);
		const int ofs_tris = CG_ThingInt(md3, len, surface + 88);
		const int ofs_xyz = CG_ThingInt(md3, len, surface + 100);
		const int next = CG_ThingInt(md3, len, surface + 104);
		if (num_verts > 0 && num_tris > 0 && ofs_tris > 0 && ofs_xyz > 0
			&& num_verts <= (len - surface) / 8 && num_tris <= (len - surface) / 12
			&& ofs_tris <= len - surface - num_tris * 12 && ofs_xyz <= len - surface - num_verts * 8)
		{
			if (num_tris > THING_TRIS - cg_numThingTris)
			{
				break; // (no room: the rest of it takes no marks)
			}
			for (int t = 0; t < num_tris; t++)
			{
				qboolean whole = qtrue;
				for (int c = 0; c < 3; c++)
				{
					const int v = CG_ThingInt(md3, len, surface + ofs_tris + t * 12 + c * 4);
					short xyz[3] = { 0, 0, 0 };
					if (v < 0 || v >= num_verts)
					{
						whole = qfalse;
						break;
					}
					memcpy(xyz, md3 + surface + ofs_xyz + v * 8, sizeof xyz);
					for (int k = 0; k < 3; k++)
					{
						cg_thingTris[cg_numThingTris][c][k] = xyz[k] * (1.0f / 64.0f);
					}
					const float far_sq = VectorLengthSquared(cg_thingTris[cg_numThingTris][c]);
					most = far_sq > most ? far_sq : most;
				}
				if (whole)
				{
					cg_numThingTris++;
					mesh->count++;
				}
			}
		}
		if (next <= 0 || next > len - surface)
		{
			break;
		}
		surface += next;
	}
	mesh->radius = sqrtf(most);
}

static const thingMesh_t* CG_ThingMesh(const char* name)
{
	const size_t name_len = strlen(name);
	if (name_len < 5 || name_len >= MAX_QPATH || Q_stricmp(name + name_len - 4, ".md3") != 0)
	{
		return NULL;
	}
	for (int i = 0; i < cg_numThingMeshes; i++)
	{
		if (!Q_stricmp(cg_thingMeshes[i].name, name))
		{
			return &cg_thingMeshes[i];
		}
	}
	if (cg_numThingMeshes >= THING_MESHES || cg_numThingTris > THING_TRIS / 4 * 3)
	{
		cg_numThingMeshes = 0; // (full: those still met are read again)
		cg_numThingTris = 0;
	}
	thingMesh_t* mesh = &cg_thingMeshes[cg_numThingMeshes++];
	memset(mesh, 0, sizeof * mesh);
	Q_strncpyz(mesh->name, name, sizeof mesh->name);
	mesh->first = cg_numThingTris;
	CG_ThingModelRead(name, CG_ThingMeshTake);
	return mesh;
}

static int CG_ThingModelIndex(const centity_t* cent)
{
#ifdef SP_GAME
	return cent->currentState.modelindex;
#else
	return cent->currentState.modelIndex;
#endif
}

// the model of an entity marks stay on: a solid one that is no figure, no part of the map and no Ghoul2 model, and does not
// move in itself. NULL: none
static const thingMesh_t* CG_ThingMeshOf(const centity_t* cent)
{
	const entityState_t* es = &cent->currentState;
	const int model_num = CG_ThingModelIndex(cent);
	if (es->eType != ET_GENERAL || !es->solid || es->solid == SOLID_BMODEL || es->eFlags & EF_NODRAW || es->frame
		|| model_num <= 0 || model_num >= MAX_MODELS)
	{
		return NULL;
	}
#ifdef SP_GAME
	if (!cent->gent || !cent->gent->inuse || cent->gent->client || cent->gent->ghoul2.size())
	{
		return NULL;
	}
#else
	if (es->modelGhoul2)
	{
		return NULL;
	}
#endif
	static short found[MAX_MODELS]; // (where it was the last time)
	const char* name = CG_ConfigString(CS_MODELS + model_num);
	const thingMesh_t* mesh = &cg_thingMeshes[found[model_num]];
	if (found[model_num] >= cg_numThingMeshes || Q_stricmp(mesh->name, name) != 0)
	{
		mesh = CG_ThingMesh(name);
		if (!mesh)
		{
			return NULL;
		}
		found[model_num] = (short)(mesh - cg_thingMeshes);
	}
	return mesh->count ? mesh : NULL;
}

// was it a part of the map: one of its crates of brushes, or a model that stood in it (they are drawn with models of such names)?
static qboolean CG_ThingWasMap(const centity_t* cent)
{
	const char* name = CG_ConfigString(CS_MODELS + CG_ThingModelIndex(cent));
	return !Q_stricmpn(name, "models/md_crates/", 17) || !Q_stricmpn(name, "models/md_closed/", 17) ? qtrue : qfalse;
}

// ... one of its crates, and not drawn as a thing yet? Then what marks the map gets there go with it (CG_MarksOntoThing)
static qboolean CG_ThingStillMap(const centity_t* cent)
{
	const char* name = CG_ConfigString(CS_MODELS + CG_ThingModelIndex(cent));
	const char* number = !Q_stricmpn(name, "models/md_crates/", 17) ? strrchr(name, '/') : NULL;
	const int state = number ? CG_CrateState(atoi(number + 1)) : MARK_CRATE_THING;
	return state == MARK_CRATE_MAP || state == MARK_CRATE_MODEL ? qtrue : qfalse;
}

// where it is drawn (cg_ents.c CG_General)
static void CG_ThingPlace(const centity_t* cent, vec3_t axis[3], vec3_t scale)
{
	AnglesToAxis(cent->lerpAngles, axis);
	VectorSet(scale, 1.0f, 1.0f, 1.0f);
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		if (cent->currentState.modelScale[k])
		{
			scale[k] = cent->currentState.modelScale[k];
		}
	}
#else
	if (cent->currentState.iModelScale)
	{
		scale[0] = scale[1] = scale[2] = BG_ModelScale(cent->currentState.iModelScale);
	}
#endif
}

// round its origin, as it is drawn
static float CG_ThingRadius(const thingMesh_t* mesh, const vec3_t scale)
{
	const float wide = scale[0] > scale[1] ? scale[0] : scale[1];
	return mesh->radius * (wide > scale[2] ? wide : scale[2]);
}

static void CG_ThingToWorld(const vec3_t in, const vec3_t origin, vec3_t axis[3], const vec3_t scale, vec3_t out)
{
	VectorCopy(origin, out);
	for (int k = 0; k < 3; k++)
	{
		VectorMA(out, in[k] * scale[k], axis[k], out);
	}
}

static void CG_ThingToLocal(const vec3_t in, const vec3_t origin, vec3_t axis[3], const vec3_t scale, vec3_t out)
{
	vec3_t off = { 0 };
	VectorSubtract(in, origin, off);
	for (int k = 0; k < 3; k++)
	{
		out[k] = DotProduct(off, axis[k]) / scale[k];
	}
}

// the way a triangle looks, of an md3 or of the map (its front is drawn clockwise)
static void CG_ThingTriNormal(const vec3_t a, const vec3_t b, const vec3_t c, vec3_t normal)
{
	vec3_t ab = { 0 }, ac = { 0 };
	VectorSubtract(b, a, ab);
	VectorSubtract(c, a, ac);
	CrossProduct(ac, ab, normal);
}

// where the line 'start' + part * 'way' goes in through the front of a triangle. qfalse: it does not, before 'part'
static qboolean CG_ThingTriHit(vec3_t tri[3], const vec3_t start, const vec3_t way, float* part)
{
	vec3_t normal = { 0 }, at = { 0 }, off = { 0 };
	CG_ThingTriNormal(tri[0], tri[1], tri[2], normal);
	const float down = DotProduct(normal, way);
	if (down >= 0.0f)
	{
		return qfalse; // (from behind, or along it)
	}
	VectorSubtract(tri[0], start, off);
	const float there = DotProduct(normal, off) / down;
	if (there < 0.0f || there >= *part)
	{
		return qfalse;
	}
	VectorMA(start, there, way, at);
	for (int i = 0; i < 3; i++)
	{
		vec3_t edge = { 0 }, to = { 0 }, side = { 0 };
		VectorSubtract(tri[(i + 1) % 3], tri[i], edge);
		VectorSubtract(at, tri[i], to);
		CrossProduct(to, edge, side);
		if (DotProduct(side, normal) < 0.0f)
		{
			return qfalse;
		}
	}
	*part = there;
	return qtrue;
}

// A blade from 'start' to 'end', after its trace 'tr' through the map: is there a thing before what that met? Then 'tr' is
// where the blade goes into its model as it is drawn, and qtrue. 'stop': the part of its way it goes till something ends it (1:
// nothing does) - what always did, and a box that was a part of the map, as it did when it was.
#ifdef SP_GAME
// (Single player's trace ends at the box round a thing: for the moment of a new trace such things have no contents, so that
// what is behind that box is found.)
qboolean CG_ThingBladeTrace(trace_t* tr, const vec3_t start, const vec3_t end, const int skip_number, const int mask, float* stop)
{
	gentity_t* aside[16] = {};
	int contents[16] = {};
	int num_aside = 0;
	qboolean was_map = qtrue; // (all that is set aside so far)
	trace_t behind = *tr;
	while (behind.fraction < 1.0f && behind.entityNum >= 0 && behind.entityNum < ENTITYNUM_WORLD && num_aside < 16
		&& CG_ThingMeshOf(&cg_entities[behind.entityNum]))
	{
		gentity_t* thing = &g_entities[behind.entityNum];
		if (!thing->contents)
		{
			break;
		}
		was_map = was_map && CG_ThingWasMap(&cg_entities[behind.entityNum]) ? qtrue : qfalse;
		aside[num_aside] = thing;
		contents[num_aside++] = thing->contents;
		thing->contents = 0;
		gi.trace(&behind, start, nullptr, nullptr, end, skip_number, mask, static_cast<EG2_Collision>(0), 0);
		if (was_map)
		{
			*tr = behind;
		}
	}
	while (num_aside > 0)
	{
		num_aside--;
		aside[num_aside]->contents = contents[num_aside];
	}
	const float most = behind.fraction;
	*stop = tr->fraction < 1.0f && tr->contents & (CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_SHOTCLIP) ? tr->fraction : 1.0f;
#else
qboolean CG_ThingBladeTrace(trace_t * tr, const vec3_t start, const vec3_t end, float* stop)
{
	const float most = tr->fraction;
	*stop = tr->fraction;
#endif
	vec3_t way = { 0 }, normal = { 0 };
	int hit = ENTITYNUM_NONE;
	float part = most;
	VectorSubtract(end, start, way);
	const float len_sq = VectorLengthSquared(way);
	if (!cg.snap || len_sq < 0.01f)
	{
		return qfalse;
	}
	const float short_of = 0.125f / sqrtf(len_sq); // (a trace stops this short of what it meets)
	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const int number = cg.snap->entities[i].number;
		const centity_t* cent = &cg_entities[number];
		vec3_t axis[3] = { { 0 } }, scale = { 0 }, off = { 0 }, start_in = { 0 }, end_in = { 0 }, way_in = { 0 };
		if (!cent->currentValid)
		{
			continue;
		}
		// how near does the blade come to its origin? (Asked first: only the models of what is near are read.)
		VectorSubtract(cent->lerpOrigin, start, off);
		float nearest = DotProduct(off, way) / len_sq;
		nearest = nearest < 0.0f ? 0.0f : nearest > 1.0f ? 1.0f : nearest;
		VectorMA(off, -nearest, way, off);
		const float away_sq = VectorLengthSquared(off);
		if (away_sq > THING_REACH * THING_REACH)
		{
			continue;
		}
		const thingMesh_t* mesh = CG_ThingMeshOf(cent);
		if (!mesh)
		{
			continue;
		}
		CG_ThingPlace(cent, axis, scale);
		const float reach = CG_ThingRadius(mesh, scale);
		if (away_sq > reach * reach)
		{
			continue;
		}
		CG_ThingToLocal(start, cent->lerpOrigin, axis, scale, start_in);
		CG_ThingToLocal(end, cent->lerpOrigin, axis, scale, end_in);
		VectorSubtract(end_in, start_in, way_in);
		int hit_tri = -1;
		float own = most;
		for (int t = mesh->first; t < mesh->first + mesh->count; t++)
		{
			if (CG_ThingTriHit(cg_thingTris[t], start_in, way_in, &own))
			{
				hit_tri = t;
			}
		}
		if (hit_tri < 0)
		{
			continue;
		}
		if (own < part)
		{
			vec3_t tri[3] = { { 0 } };
			for (int c = 0; c < 3; c++)
			{
				CG_ThingToWorld(cg_thingTris[hit_tri][c], cent->lerpOrigin, axis, scale, tri[c]);
			}
			CG_ThingTriNormal(tri[0], tri[1], tri[2], normal);
			part = own;
			hit = number;
		}
		own = own > short_of ? own - short_of : 0.0f;
		if (own < *stop&& CG_ThingWasMap(cent))
		{
			*stop = own;
		}
	}
	if (hit == ENTITYNUM_NONE || VectorNormalize(normal) <= 0.0f)
	{
		return qfalse;
	}
	tr->fraction = part > short_of ? part - short_of : 0.0f;
	VectorMA(start, tr->fraction, way, tr->endpos);
	VectorCopy(normal, tr->plane.normal);
	tr->plane.dist = DotProduct(tr->endpos, normal);
	tr->startsolid = tr->allsolid = qfalse;
	tr->surfaceFlags = 0;
	tr->contents = CONTENTS_SOLID;
	tr->entityNum = hit;
	return qtrue;
}

// is the entity a trace met such a thing?
qboolean CG_IsMarkThing(const int number)
{
	return number >= 0 && number < ENTITYNUM_WORLD && CG_ThingMeshOf(&cg_entities[number]) ? qtrue : qfalse;
}

// The volume of a mark whose four corners are 'points', thrown along 'projection'. qfalse: they are none
static qboolean CG_MarkVolume(vec3_t points[4], const vec3_t projection, const float before, const float behind, markVolume_t * volume)
{
	vec3_t middle = { 0 };
	memset(volume, 0, sizeof * volume);
	VectorCopy(projection, volume->into);
	if (VectorNormalize(volume->into) <= 0.0f)
	{
		return qfalse;
	}
	ClearBounds(volume->mins, volume->maxs);
	for (int i = 0; i < 4; i++)
	{
		vec3_t out = { 0 };
		VectorMA(middle, 0.25f, points[i], middle);
		VectorMA(points[i], -before, volume->into, out);
		AddPointToBounds(out, volume->mins, volume->maxs);
		VectorMA(points[i], behind, volume->into, out);
		AddPointToBounds(out, volume->mins, volume->maxs);
	}
	for (int i = 0; i < 4; i++)
	{
		vec3_t edge = { 0 };
		VectorSubtract(points[(i + 1) % 4], points[i], edge);
		CrossProduct(edge, volume->into, volume->normals[i]);
		if (VectorNormalize(volume->normals[i]) <= 0.0f)
		{
			return qfalse;
		}
		volume->dists[i] = DotProduct(volume->normals[i], points[i]);
		if (DotProduct(volume->normals[i], middle) < volume->dists[i])
		{
			VectorScale(volume->normals[i], -1.0f, volume->normals[i]);
			volume->dists[i] = -volume->dists[i];
		}
	}
	VectorCopy(volume->into, volume->normals[4]);
	volume->dists[4] = DotProduct(volume->into, middle) - before;
	VectorScale(volume->into, -1.0f, volume->normals[5]);
	volume->dists[5] = -DotProduct(volume->into, middle) - behind;
	return qtrue;
}

// what of 'in' is before the plane goes to 'out'
static int CG_ThingClip(vec3_t * in, const int count, const vec3_t normal, const float dist, vec3_t * out)
{
	int n = 0;
	for (int i = 0; i < count; i++)
	{
		const float* a = in[i];
		const float* b = in[(i + 1) % count];
		const float da = DotProduct(a, normal) - dist;
		const float db = DotProduct(b, normal) - dist;
		if (da >= 0.0f && n < THING_CLIP_MOST)
		{
			VectorCopy(a, out[n]);
			n++;
		}
		if (((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f)) && n < THING_CLIP_MOST)
		{
			const float f = da / (da - db);
			for (int k = 0; k < 3; k++)
			{
				out[n][k] = a[k] + f * (b[k] - a[k]);
			}
			n++;
		}
	}
	return n;
}

// Adds what is in the volume of a model drawn there to the 'num_fragments' of a mark; returns how many it has then
static int CG_MeshMarkFragments(const thingMesh_t * mesh, const vec3_t origin, vec3_t axis[3], const vec3_t scale,
	const markVolume_t * volume, int num_fragments, const int max_points, vec3_t * point_buffer, const int max_fragments,
	markFragment_t * fragments)
{
	const float reach = CG_ThingRadius(mesh, scale);
	int num_points = 0;
	for (int k = 0; k < 3; k++)
	{
		if (origin[k] + reach < volume->mins[k] || origin[k] - reach > volume->maxs[k])
		{
			return num_fragments;
		}
	}
	for (int i = 0; i < num_fragments; i++)
	{
		const int used = fragments[i].firstPoint + fragments[i].numPoints;
		num_points = used > num_points ? used : num_points;
	}
	for (int t = mesh->first; t < mesh->first + mesh->count && num_fragments < max_fragments; t++)
	{
		vec3_t poly[2][THING_CLIP_MOST] = { { { 0 } } }, normal = { 0 };
		int count = 3, now = 0;
		for (int c = 0; c < 3; c++)
		{
			CG_ThingToWorld(cg_thingTris[t][c], origin, axis, scale, poly[0][c]);
		}
		CG_ThingTriNormal(poly[0][0], poly[0][1], poly[0][2], normal);
		if (VectorNormalize(normal) <= 0.0f || DotProduct(normal, volume->into) > -0.5f)
		{
			continue; // (looks another way)
		}
		for (int p = 0; p < 6 && count >= 3; p++)
		{
			count = CG_ThingClip(poly[now], count, volume->normals[p], volume->dists[p], poly[!now]);
			now = !now;
		}
		if (count < 3)
		{
			continue;
		}
		count = count > MAX_VERTS_ON_POLY ? MAX_VERTS_ON_POLY : count;
		if (num_points + count > max_points)
		{
			break;
		}
		fragments[num_fragments].firstPoint = num_points;
		fragments[num_fragments].numPoints = count;
		num_fragments++;
		for (int c = 0; c < count; c++)
		{
			VectorMA(poly[now][c], THING_MARK_OFF, normal, point_buffer[num_points]);
			num_points++;
		}
	}
	return num_fragments;
}

// ... of the map's crates that are drawn so now ('state', CG_CrateState), where they stand
static int CG_CratesMarkFragments(const int state, const markVolume_t * volume, int num_fragments, const int max_points,
	vec3_t * point_buffer, const int max_fragments, markFragment_t * fragments)
{
	const int count = MDC_Count();
	for (int c = 0; c < count && num_fragments < max_fragments; c++)
	{
		const mdCrate_t* crate = MDC_Crate(c);
		vec3_t axis[3] = { { 0 } }, angles = { 0 };
		const vec3_t scale = { 1.0f, 1.0f, 1.0f };
		char name[MAX_QPATH] = { 0 };
		if (!crate || CG_CrateState(c) != state
			|| crate->mins[0] > volume->maxs[0] || crate->maxs[0] < volume->mins[0]
			|| crate->mins[1] > volume->maxs[1] || crate->maxs[1] < volume->mins[1]
			|| crate->mins[2] > volume->maxs[2] || crate->maxs[2] < volume->mins[2])
		{
			continue;
		}
		MDC_ModelName(c, name, sizeof name);
		const thingMesh_t* mesh = CG_ThingMesh(name);
		if (!mesh)
		{
			continue;
		}
		angles[YAW] = crate->yaw;
		AnglesToAxis(angles, axis);
		num_fragments = CG_MeshMarkFragments(mesh, crate->origin, axis, scale, volume, num_fragments, max_points, point_buffer,
			max_fragments, fragments);
	}
	return num_fragments;
}

// As the renderer's MarkFragments, the four corners 'points' thrown along 'projection': what they meet of the map
// ('thing' ENTITYNUM_WORLD), also of its crates that are drawn as models, or of the model of the thing with that number
int CG_MarkFragments(const int thing, vec3_t points[4], const vec3_t projection, const int max_points, vec3_t * point_buffer,
	const int max_fragments, markFragment_t * fragments)
{
	markVolume_t volume;
	int count = 0;
	const qboolean any = CG_MarkVolume(points, projection, THING_MARK_BEFORE, THING_MARK_BEHIND, &volume);
	if (thing == ENTITYNUM_WORLD)
	{
#ifdef SP_GAME
		count = cgi_CM_MarkFragments(4, points, projection, max_points, point_buffer[0], max_fragments, fragments);
#else
		count = trap->R_MarkFragments(4, (const vec3_t*)points, projection, max_points, point_buffer[0], max_fragments, fragments);
#endif
		count = count < 0 ? 0 : count > max_fragments ? max_fragments : count;
		return any ? CG_CratesMarkFragments(MARK_CRATE_MODEL, &volume, count, max_points, point_buffer, max_fragments, fragments)
			: count;
	}
	if (any && CG_IsMarkThing(thing))
	{
		const centity_t* cent = &cg_entities[thing];
		const thingMesh_t* mesh = CG_ThingMeshOf(cent);
		vec3_t axis[3] = { { 0 } }, scale = { 0 };
		CG_ThingPlace(cent, axis, scale);
		if (mesh)
		{
			count = CG_MeshMarkFragments(mesh, cent->lerpOrigin, axis, scale, &volume, 0, max_points, point_buffer, max_fragments,
				fragments);
		}
	}
	return count;
}

// a mark made in the world stays on entity 'number' from now on, where that is now; nothing if it is no thing (a mark on the map)
void CG_MarkOnThing(markPoly_t * mark, const int number)
{
	vec3_t axis[3] = { { 0 } }, scale = { 0 };
	if (!mark || !CG_IsMarkThing(number))
	{
		return;
	}
	const centity_t* cent = &cg_entities[number];
	CG_ThingPlace(cent, axis, scale);
	for (int i = 0; i < mark->poly.numVerts; i++)
	{
		vec3_t in = { 0 };
		CG_ThingToLocal(mark->verts[i].xyz, cent->lerpOrigin, axis, scale, in);
		VectorCopy(in, mark->verts[i].xyz);
	}
	mark->thing = number + 1;
	mark->thingModel = CG_ThingModelIndex(cent);
}

// A mark's polygon and a plane across 'k' (0 to 2), 'limit' out to 'side' (1 or -1): what is on this side of it stays in 'poly',
// what is over it goes to 'over'. Returns how many corners that has
static int CG_MarkCut(polyVert_t * poly, int* count, const int k, const float side, const float limit, polyVert_t * over)
{
	polyVert_t in[THING_CLIP_MOST];
	int num_in = 0, num_over = 0;
	memset(in, 0, sizeof in);
	for (int i = 0; i < *count; i++)
	{
		const polyVert_t* a = &poly[i];
		const polyVert_t* b = &poly[(i + 1) % *count];
		const float da = limit - a->xyz[k] * side;
		const float db = limit - b->xyz[k] * side;
		if (da >= 0.0f && num_in < THING_CLIP_MOST)
		{
			in[num_in++] = *a;
		}
		if (da <= 0.0f && num_over < THING_CLIP_MOST)
		{
			over[num_over++] = *a;
		}
		if (((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f)) && num_in < THING_CLIP_MOST && num_over < THING_CLIP_MOST)
		{
			const float f = da / (da - db);
			polyVert_t edge = *a;
			for (int n = 0; n < 3; n++)
			{
				edge.xyz[n] += f * (b->xyz[n] - a->xyz[n]);
			}
			for (int n = 0; n < 2; n++)
			{
				edge.st[n] += f * (b->st[n] - a->st[n]);
			}
			in[num_in++] = edge;
			over[num_over++] = edge;
		}
	}
	memcpy(poly, in, num_in * sizeof in[0]);
	*count = num_in;
	return num_over;
}

// the way a mark's polygon looks, as long as it is big (twice its area)
static float CG_MarkNormal(const polyVert_t * poly, const int count, vec3_t normal)
{
	VectorClear(normal);
	for (int i = 1; i + 1 < count; i++)
	{
		vec3_t part = { 0 };
		CG_ThingTriNormal(poly[0].xyz, poly[i].xyz, poly[i + 1].xyz, part);
		VectorAdd(normal, part, normal);
	}
	return VectorLength(normal);
}

// One of the map's crates of brushes became entity 'number': the marks on it go with it. (The blow or shot that makes it one
// marks it as a part of the map still; they hung in the air where it had stood.) What of them lies on the crate next to it - the
// map's surfaces can go over several - stays.
void CG_MarksOntoThing(const int number, const vec3_t origin, const float yaw, const vec3_t half)
{
	const float sliver = 0.1f;
	const float on_side = 1.6f; // units: a side of the map's can be a little aslant, the model's is not (md_brushcrates.cpp ON_FACE)
	const vec3_t scale = { 1.0f, 1.0f, 1.0f };
	vec3_t axis[3] = { { 0 } }, angles = { 0 };
	markPoly_t* next = NULL;
	if (number < 0 || number >= ENTITYNUM_WORLD || !cg_activeMarkPolys.nextMark)
	{
		return;
	}
	angles[YAW] = yaw;
	AnglesToAxis(angles, axis);
	for (markPoly_t* mark = cg_activeMarkPolys.nextMark; mark != &cg_activeMarkPolys; mark = next)
	{
		polyVert_t on[THING_CLIP_MOST], over[4][THING_CLIP_MOST];
		int num_over[4] = { 0 };
		vec3_t normal = { 0 };
		int count = mark->poly.numVerts, k = 0;
		next = mark->nextMark;
		if (mark->thing || count < 3 || count > MAX_VERTS_ON_POLY)
		{
			continue;
		}
		memset(on, 0, sizeof on);
		memset(over, 0, sizeof over);
		for (int i = 0; i < count; i++)
		{
			on[i] = mark->verts[i];
			CG_ThingToLocal(mark->verts[i].xyz, origin, axis, scale, on[i].xyz);
		}
		// on that side of the crate that looks the same way? (What is on the floor under it, or on the wall behind it, looks at it.)
		if (CG_MarkNormal(on, count, normal) < sliver)
		{
			continue;
		}
		for (int n = 1; n < 3; n++)
		{
			k = fabsf(normal[n]) > fabsf(normal[k]) ? n : k;
		}
		const float side = normal[k] < 0.0f ? -1.0f : 1.0f;
		qboolean lies_on = qtrue;
		for (int i = 0; i < count; i++)
		{
			if (fabsf(on[i].xyz[k] * side - half[k]) > on_side)
			{
				lies_on = qfalse;
			}
		}
		if (!lies_on)
		{
			continue;
		}
		for (int n = 0; n < 2; n++) // (what goes over the four edges of that side)
		{
			const int across = (k + 1 + n) % 3;
			num_over[n] = CG_MarkCut(on, &count, across, 1.0f, half[across], over[n]);
			num_over[n + 2] = CG_MarkCut(on, &count, across, -1.0f, half[across], over[n + 2]);
		}
		if (CG_MarkNormal(on, count, normal) < sliver)
		{
			continue;
		}
		for (int c = 0; c < 4 && cg_freeMarkPolys; c++)
		{
			if (CG_MarkNormal(over[c], num_over[c], normal) < sliver)
			{
				continue;
			}
			markPoly_t* rest = CG_AllocMark();
			if (!rest)
			{
				break;
			}
			rest->time = mark->time;
			rest->markShader = mark->markShader;
			rest->alphaFade = mark->alphaFade;
			memcpy(rest->color, mark->color, sizeof rest->color);
			rest->poly.numVerts = num_over[c] > MAX_VERTS_ON_POLY ? MAX_VERTS_ON_POLY : num_over[c];
			for (int i = 0; i < rest->poly.numVerts; i++)
			{
				rest->verts[i] = over[c][i];
				CG_ThingToWorld(over[c][i].xyz, origin, axis, scale, rest->verts[i].xyz);
			}
		}
		mark->poly.numVerts = count > MAX_VERTS_ON_POLY ? MAX_VERTS_ON_POLY : count;
		for (int i = 0; i < mark->poly.numVerts; i++)
		{
			mark->verts[i] = on[i];
			mark->verts[i].xyz[k] = side * (half[k] + THING_MARK_OFF);
		}
		mark->thing = number + 1;
		mark->thingModel = CG_ThingModelIndex(&cg_entities[number]);
	}
}

// the corners of a thing's mark where it is now. qfalse: it is not to be seen this frame; 'gone': nor ever again
static qboolean CG_ThingMarkVerts(const markPoly_t * mark, polyVert_t * verts, qboolean * gone)
{
	const centity_t* cent = &cg_entities[mark->thing - 1];
	vec3_t axis[3] = { { 0 } }, scale = { 0 };
	*gone = qfalse;
	if (!cent->currentValid)
	{
		return qfalse;
	}
	if (cent->currentState.eType != ET_GENERAL || CG_ThingModelIndex(cent) != mark->thingModel)
	{
		*gone = qtrue; // (another entity has its number)
		return qfalse;
	}
	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return qfalse;
	}
	CG_ThingPlace(cent, axis, scale);
	for (int i = 0; i < mark->poly.numVerts; i++)
	{
		verts[i] = mark->verts[i];
		CG_ThingToWorld(mark->verts[i].xyz, cent->lerpOrigin, axis, scale, verts[i].xyz);
	}
	return qtrue;
}

// the four corners of a round mark, and its texture's axes (1 and 2; 0 is 'dir')
static void CG_MarkCorners(const vec3_t origin, const vec3_t dir, const float orientation, const float radius, vec3_t axis[3],
	vec3_t points[4])
{
	VectorNormalize2(dir, axis[0]);
	PerpendicularVector(axis[1], axis[0]);
	RotatePointAroundVector(axis[2], axis[0], axis[1], orientation);
	CrossProduct(axis[0], axis[2], axis[1]);
	for (int i = 0; i < 4; i++)
	{
		VectorMA(origin, i == 1 || i == 2 ? radius : -radius, axis[1], points[i]);
		VectorMA(points[i], i >= 2 ? radius : -radius, axis[2], points[i]);
	}
}

// What a shot, an explosion ... leaves on the things and on the crates that are drawn as models (CG_ImpactMark: on the map)
static void CG_ImpactOnThings(const qhandle_t mark_shader, const vec3_t origin, const vec3_t dir, const float orientation,
	const float r, const float g, const float b, const float a, const qboolean alpha_fade, const float radius)
{
	vec3_t axis[3] = { { 0 } }, corners[4] = { { 0 } }, into = { 0 };
	vec3_t points[THING_MARK_POINTS] = { { 0 } };
	markFragment_t fragments[THING_MARK_FRAGMENTS];
	markVolume_t volume;
	const float color[4] = { r * 255.0f, g * 255.0f, b * 255.0f, a * 255.0f };
	const float reach = THING_REACH + THING_MARK_BEFORE + radius * 1.5f;
	int left = THING_MARK_FRAGMENTS;
	if (!cg.snap || radius <= 0.0f)
	{
		return;
	}
	memset(fragments, 0, sizeof fragments);
	CG_MarkCorners(origin, dir, orientation, radius, axis, corners);
	VectorScale(axis[0], -1.0f, into);
	if (!CG_MarkVolume(corners, into, radius < THING_MARK_BEFORE ? radius : THING_MARK_BEFORE, THING_MARK_BEHIND, &volume))
	{
		return;
	}
	for (int e = -1; e < cg.snap->numEntities && left > 0; e++) // (-1: the crates)
	{
		int thing = ENTITYNUM_WORLD, count = 0;
		if (e < 0)
		{
			count = CG_CratesMarkFragments(MARK_CRATE_MODEL, &volume, 0, THING_MARK_POINTS, points, left, fragments);
		}
		else
		{
			vec3_t off = { 0 }, place[3] = { { 0 } }, scale = { 0 };
			thing = cg.snap->entities[e].number;
			const centity_t* cent = &cg_entities[thing];
			VectorSubtract(cent->lerpOrigin, origin, off);
			if (!cent->currentValid || VectorLengthSquared(off) > reach * reach)
			{
				continue;
			}
			const thingMesh_t* mesh = CG_ThingMeshOf(cent);
			if (!mesh || CG_ThingStillMap(cent))
			{
				continue;
			}
			CG_ThingPlace(cent, place, scale);
			count = CG_MeshMarkFragments(mesh, cent->lerpOrigin, place, scale, &volume, 0, THING_MARK_POINTS, points, left, fragments);
		}
		left -= count;
		for (int i = 0; i < count; i++)
		{
			markPoly_t* mark = CG_AllocMark();
			if (!mark)
			{
				return;
			}
			mark->time = cg.time;
			mark->alphaFade = alpha_fade;
			mark->markShader = mark_shader;
			memcpy(mark->color, color, sizeof mark->color);
			mark->poly.numVerts = fragments[i].numPoints;
			for (int j = 0; j < fragments[i].numPoints; j++)
			{
				polyVert_t* v = &mark->verts[j];
				vec3_t delta = { 0 };
				VectorCopy(points[fragments[i].firstPoint + j], v->xyz);
				VectorSubtract(v->xyz, origin, delta);
				v->st[0] = 0.5f + DotProduct(delta, axis[1]) * 0.5f / radius;
				v->st[1] = 0.5f + DotProduct(delta, axis[2]) * 0.5f / radius;
				for (int k = 0; k < 4; k++)
				{
					v->modulate[k] = (byte)color[k];
				}
			}
			CG_MarkOnThing(mark, thing);
		}
	}
}

/*
=================
CG_ImpactMark

origin should be a point within a unit of the plane
dir should be the plane normal

temporary marks will not be stored or randomly oriented, but immediately
passed to the renderer.
=================
*/
#ifdef SP_GAME
constexpr auto MAX_MARK_FRAGMENTS = 128;
constexpr auto MAX_MARK_POINTS = 384;
#else
#define	MAX_MARK_FRAGMENTS	128
#define	MAX_MARK_POINTS		384
#endif

void CG_ImpactMark(const qhandle_t mark_shader, const vec3_t origin, const vec3_t dir, const float orientation,
	const float r,
	const float g, const float b, const float a, const qboolean alpha_fade, const float radius,
	const qboolean temporary)
{
#ifdef SP_GAME
	vec3_t axis[3]{};
	vec3_t original_points[4]{};
	byte colors[4]{};
#else
	matrix3_t axis = { 0 };
	vec3_t original_points[4] = { 0 };
	byte colors[4] = { 0 };
#endif
	int i = 0, j = 0;
	markFragment_t mark_fragments[MAX_MARK_FRAGMENTS] = SHR_ZERO, * mf = NULL;
#ifdef SP_GAME
	vec3_t mark_points[MAX_MARK_POINTS]{};
	vec3_t projection = {};

	if (!cg_addMarks.integer)
	{
#else
	vec3_t mark_points[MAX_MARK_POINTS] = { 0 };
	vec3_t projection = { 0 };

	if (!cg_marks.integer)
	{
		return;
	}
	if (cg_marks.integer == 2)
	{
		trap->R_AddDecalToScene(mark_shader, origin, dir, orientation, r, g, b, a,
			alpha_fade, radius, temporary);
		if (!temporary)
		{
			CG_ImpactOnThings(mark_shader, origin, dir, orientation, r, g, b, a, alpha_fade, radius);
		}
#endif
		return;
	}

	if (radius <= 0)
	{
		SHR_CG_Error("CG_ImpactMark called with <= 0 radius");
	}

	// create the texture axis and the full polygon
	CG_MarkCorners(origin, dir, orientation, radius, axis, original_points);

	const float tex_coord_scale = 0.5 * 1.0 / radius;

	// get the fragments
	VectorScale(dir, -20, projection);
#ifdef SP_GAME
	const int num_fragments = cgi_CM_MarkFragments(4, original_points,
		projection, MAX_MARK_POINTS, mark_points[0],
		MAX_MARK_FRAGMENTS, mark_fragments);
#else
	const int num_fragments = trap->R_MarkFragments(4, (const vec3_t*)original_points, projection, MAX_MARK_POINTS, mark_points[0], MAX_MARK_FRAGMENTS, mark_fragments);
#endif

	colors[0] = r * 255;
	colors[1] = g * 255;
	colors[2] = b * 255;
	colors[3] = a * 255;

	for (i = 0, mf = mark_fragments; i < num_fragments; i++, mf++)
	{
		polyVert_t* v = NULL;
		polyVert_t verts[MAX_VERTS_ON_POLY] = { 0 };

		// we have an upper limit on the complexity of polygons
		// that we store persistantly
		if (mf->numPoints > MAX_VERTS_ON_POLY)
		{
			mf->numPoints = MAX_VERTS_ON_POLY;
		}
		for (j = 0, v = verts; j < mf->numPoints; j++, v++)
		{
			vec3_t delta = { 0 };

			VectorCopy(mark_points[mf->firstPoint + j], v->xyz);

			// Nudge the decal slightly off the surface along the surface normal
			// to reduce z-fighting/flicker when the view changes.
			VectorMA(v->xyz, 0.125f, dir, v->xyz);

			VectorSubtract(v->xyz, origin, delta);
			v->st[0] = 0.5f + DotProduct(delta, axis[1]) * tex_coord_scale;
			v->st[1] = 0.5f + DotProduct(delta, axis[2]) * tex_coord_scale;
#ifdef SP_GAME
			for (int k = 0; k < 4; k++)
			{
				v->modulate[k] = colors[k];
			}
		}

		// if it is a temporary (shadow) mark, add it immediately and forget about it
		if (temporary)
		{
			cgi_R_AddPolyToScene(mark_shader, mf->numPoints, verts);
#else
			for (int k = 0; k < 4; k++)
				v->modulate[k] = colors[k];
		}

		// if it is a temporary (shadow) mark, add it immediately and forget about it
		if (temporary)
		{
			trap->R_AddPolysToScene(mark_shader, mf->numPoints, verts, 1);
#endif
			continue;
		}

		// otherwise save it persistently
		markPoly_t* mark = CG_AllocMark();
		mark->time = cg.time;
		mark->alphaFade = alpha_fade;
		mark->markShader = mark_shader;
		mark->poly.numVerts = mf->numPoints;
		mark->color[0] = colors[0]; //red;
		mark->color[1] = colors[1]; //green;
		mark->color[2] = colors[2]; //blue;
		mark->color[3] = colors[3]; //alpha;
		memcpy(mark->verts, verts, mf->numPoints * sizeof verts[0]);
#ifndef SP_GAME
		markTotal++;
#endif
	}
	// ... and on the things there, which are no part of it
	if (!temporary)
	{
		CG_ImpactOnThings(mark_shader, origin, dir, orientation, r, g, b, a, alpha_fade, radius);
	}
	}

#ifndef SP_GAME
// The mark of an effect - a shot's, an explosion's ... -, before the engine puts it on the map (FxSystem.h AddDecalToScene;
// single player's effects come to CG_ImpactMark themselves). What of it is on things is made here. qtrue: all of it was, for it
// is on one of the map's crates too: it has to go with that one when somebody pushes it, and a mark of the renderer's stays.
qboolean CG_EffectMark(const qhandle_t mark_shader, const vec3_t origin, const vec3_t dir, const float orientation,
	const float r, const float g, const float b, const float a, const qboolean alpha_fade, const float radius)
{
	vec3_t axis[3] = { { 0 } }, corners[4] = { { 0 } }, into = { 0 }, points[THING_CLIP_MOST] = { { 0 } };
	markFragment_t fragment = { 0 };
	markVolume_t volume;
	if (!cg.snap || !cg_marks.integer || radius <= 0.0f || VectorLengthSquared(dir) < 0.25f)
	{
		return qfalse;
	}
	CG_MarkCorners(origin, dir, orientation, radius, axis, corners);
	VectorScale(axis[0], -1.0f, into);
	if (cg_marks.integer != 2 && CG_MarkVolume(corners, into, THING_MARK_BEFORE, THING_MARK_BEHIND, &volume)
		&& CG_CratesMarkFragments(MARK_CRATE_MAP, &volume, 0, THING_CLIP_MOST, points, 1, &fragment))
	{
		CG_ImpactMark(mark_shader, origin, dir, orientation, r, g, b, a, alpha_fade, radius, qfalse);
		return qtrue;
	}
	CG_ImpactOnThings(mark_shader, origin, dir, orientation, r, g, b, a, alpha_fade, radius);
	return qfalse;
}
#endif

/*
===============
CG_AddMarks
===============
*/
#ifdef SP_GAME
constexpr auto MARK_TOTAL_TIME = 10000;
constexpr auto MARK_FADE_TIME = 1000;
#else
#define	MARK_TOTAL_TIME		10000
#define	MARK_FADE_TIME		1000
#endif

void CG_AddMarks(void)
{
	int j = 0;
#ifdef SP_GAME
	markPoly_t* next = nullptr;

	if (!cg_addMarks.integer)
	{
#else
	markPoly_t* next = { 0 };

	if (!cg_marks.integer)
	{
#endif
		return;
	}

	for (markPoly_t* mp = cg_activeMarkPolys.nextMark; mp != &cg_activeMarkPolys; mp = next)
	{
		// grab next now, so if the local entity is freed we
		// still have it
		next = mp->nextMark;

		// see if it is time to completely remove it
		if (cg.time > mp->time + MARK_TOTAL_TIME)
		{
			CG_FreeMarkPoly(mp);
			continue;
		}

		// fade out the energy bursts

		// fade all marks out with time
		const int t = mp->time + MARK_TOTAL_TIME - cg.time;
		if (t < MARK_FADE_TIME)
		{
			const int fade = 255 * t / MARK_FADE_TIME;
			if (mp->alphaFade)
			{
				for (j = 0; j < mp->poly.numVerts; j++)
				{
					mp->verts[j].modulate[3] = fade;
				}
			}
			else
			{
				const float f = (float)(t) / MARK_FADE_TIME;
				for (j = 0; j < mp->poly.numVerts; j++)
				{
					mp->verts[j].modulate[0] = mp->color[0] * f;
					mp->verts[j].modulate[1] = mp->color[1] * f;
					mp->verts[j].modulate[2] = mp->color[2] * f;
				}
			}
		}
		else
		{
			for (j = 0; j < mp->poly.numVerts; j++)
			{
				mp->verts[j].modulate[0] = mp->color[0];
				mp->verts[j].modulate[1] = mp->color[1];
				mp->verts[j].modulate[2] = mp->color[2];
			}
		}

		const polyVert_t* drawn = mp->verts;
		polyVert_t on_thing[MAX_VERTS_ON_POLY];
		if (mp->thing)
		{
			qboolean gone = qfalse;
			if (!CG_ThingMarkVerts(mp, on_thing, &gone))
			{
				if (gone)
				{
					CG_FreeMarkPoly(mp);
				}
				continue;
			}
			drawn = on_thing;
		}

#ifdef SP_GAME
		cgi_R_AddPolyToScene(mp->markShader, mp->poly.numVerts, drawn);
#else
		trap->R_AddPolysToScene(mp->markShader, mp->poly.numVerts, drawn, 1);
#endif
	}
	}