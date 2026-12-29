/*
===========================================================================
Copyright (C) 2026, SerenityJediEngine2027 / MovieDuels contributors

This file is part of the SerenityJediEngine2027 / MovieDuels source code.

This program is free software; you can redistribute it and/or modify it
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

// NPC_trail.c - NPCs follow a player on maps without waypoints (2026-12-25). Built into the SP and the MP game.
//
// Without waypoints an NPC only got to a player he could walk to in a straight clear line; behind the first corner he
// stood still. Here every player leaves a trail of points where he stood on the ground. An NPC who is on his way to a
// player (a follower to his leader, an enemy to his prey) joins the trail at the newest point he can walk to, cuts
// corners where the ground allows it, jumps where the player jumped if he can (force jump) or climbs up there with his
// hands (NPC_move.c NPC_ObstacleClimb), and waits at a lift or a gap if he can't.
// A follower who has lost his player for good is put on the trail behind him, but only while no player sees him go or
// arrive.
// Maps with waypoints are left alone: nothing here runs on them.
//
// g_npcFollowTrail: 1 = on (default), 0 = off (as before).
// g_npcFollowCatchUp: 1 = lost followers are put back on the trail (default), 0 = they never are.

#include "game/g_npcshared.h"

#define TRAIL_POINTS		512		// points kept per player
#define TRAIL_SPACING		40.0f	// a new point after this distance
#define TRAIL_GAP			80.0f	// points further apart than this: he did not walk from one to the other
#define TRAIL_REACHED		28.0f	// an NPC is at a point (flat distance)
#define TRAIL_STEP			16.0f	// length of one step of the walk test (a stair is seldom shorter)
#define TRAIL_DROP			48.0f	// a ledge he takes in passing
#define TRAIL_DROP_FAR		256.0f	// a ledge he only takes because the player did, too
#define TRAIL_JOIN_RANGE	768.0f	// how far away from the trail he can be to join it
#define TRAIL_JOIN_TRIES	8
#define TRAIL_STRAIGHT		700.0f	// nearer than this: is there a straight way to the player?
#define TRAIL_NET_NODES		3		// a map with more waypoints than this has a net (as SP's navigator)
#define TRAIL_STUCK_TIME	6000	// ms without getting anywhere: lost
#define TRAIL_WAIT_TIME		8000	// ms he waits at a gap or a lift
#define TRAIL_FAR_DIST		1500.0f	// or this far behind ...
#define TRAIL_FAR_TIME		4000	// ... for so long
#define TRAIL_CLIMB_FLAT	150.0f	// a wall this near under the next point: he can climb it
#define TRAIL_PUT_MIN		256.0f	// he is not put nearer to a player than this

typedef struct trailPoint_s
{
	vec3_t feet;		// the ground he stood on
	qboolean lift;		// that ground was no part of the world: a lift, a bridge
	qboolean apart;		// he did not come here on his own feet (teleporter, respawn)
} trailPoint_t;

typedef struct trail_s
{
	trailPoint_t points[TRAIL_POINTS];	// a ring: point number n is points[n % TRAIL_POINTS]
	int next;							// number of the next point
	vec3_t lastFeet;					// where he was on the ground last
	qboolean lastLift;
	qboolean onGround;					// he was there at the last look
	qboolean apart;						// the next point has no way from the one before
	qboolean seen;						// lastPos is set
	vec3_t lastPos;
	int lastTime;
} trail_t;

typedef struct trailFollow_s
{
	int target;				// the player he follows
	int point;				// number of the point he walks to, -1 = none
	qboolean straight;		// he can walk to the player himself
	qboolean waiting;		// at a gap or a lift
	int checkTime;			// next look for a better point
	int lastTime;			// last time he asked
	int waitTime;			// waiting since
	int movedTime;			// last time he got on
	vec3_t movedPos;
	int farTime;			// far behind since, 0 = he is not
	int putTime;			// next try to put him back
	int climbPoint;			// he climbs to this point where the player jumped or climbed, -1 = no
	int climbTime;			// last time he did
} trailFollow_t;

static trail_t s_trails[MAX_CLIENTS];
static trailFollow_t s_follow[MAX_GENTITIES];
static int s_recordTime;

#ifdef SP_GAME
extern bool in_camera;
static cvar_t* g_npcFollowTrail;
static cvar_t* g_npcFollowCatchUp;
#define TRAIL_STEER_STOP(actor)						STEER::Stop(actor)
#define TRAIL_STEER_SEEK(actor, spot)				STEER::Seek((actor), (spot), 0.0f, 1.0f, 0.0f)
#define TRAIL_STEER_REACHED(actor, target, radius)	STEER::Reached((actor), (target), (radius))
#define TRAIL_STEER_GOTO(actor, target, radius)		STEER::GoTo((actor), (target), (radius))
#define TRAIL_NPC									NPC
#else
extern qboolean in_camera;
#define TRAIL_NPC									NPCS.NPC
static vmCvar_t g_npcFollowTrail;
static vmCvar_t g_npcFollowCatchUp;
static int s_startTime;
qboolean NPC_TryJump_Pos(const vec3_t pos, float max_xy_dist, float max_z_diff);
#define TRAIL_STEER_STOP(actor)						STEER_Stop(actor)
#define TRAIL_STEER_SEEK(actor, spot)				STEER_Seek((actor), (spot), 0.0f, 1.0f, 0.0f)
#define TRAIL_STEER_REACHED(actor, target, radius)	STEER_Reached((actor), (target)->r.currentOrigin, (radius))
#define TRAIL_STEER_GOTO(actor, target, radius)		STEER_GoToEnt((actor), (target), (radius), qtrue)
#endif

// a new map
void NPC_TrailReset(void)
{
	memset(s_trails, 0, sizeof s_trails);
	memset(s_follow, 0, sizeof s_follow);
	s_recordTime = 0;
}

static qboolean NPC_TrailOn(void)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
#ifdef SP_GAME
		g_npcFollowTrail = gi.cvar("g_npcFollowTrail", "1", CVAR_ARCHIVE);
		g_npcFollowCatchUp = gi.cvar("g_npcFollowCatchUp", "1", CVAR_ARCHIVE);
#else
		trap->Cvar_Register(&g_npcFollowTrail, "g_npcFollowTrail", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&g_npcFollowCatchUp, "g_npcFollowCatchUp", "1", CVAR_ARCHIVE);
#endif
		registered = qtrue;
	}
#ifndef SP_GAME
	else
	{
		trap->Cvar_Update(&g_npcFollowTrail);
		trap->Cvar_Update(&g_npcFollowCatchUp);
	}
#endif
	if (!SHR_CVAR(g_npcFollowTrail).integer)
	{
		return qfalse;
	}
#ifdef SP_GAME
	return NAV::NumWaypoints() <= TRAIL_NET_NODES ? qtrue : qfalse;
#else
	return trap->Nav_GetNumNodes() <= TRAIL_NET_NODES ? qtrue : qfalse;
#endif
}

// ------------------------------------ the players' trails ------------------------------------

static float NPC_TrailFlatDist(const vec3_t a, const vec3_t b)
{
	const float x = a[0] - b[0];
	const float y = a[1] - b[1];

	return sqrtf(x * x + y * y);
}

static qboolean NPC_TrailValid(const trail_t* trail, const int n)
{
	return n >= 0 && n < trail->next && n >= trail->next - TRAIL_POINTS ? qtrue : qfalse;
}

static const trailPoint_t* NPC_TrailPoint(const trail_t* trail, const int n)
{
	return &trail->points[n % TRAIL_POINTS];
}

static void NPC_TrailAdd(trail_t* trail, const vec3_t feet, const qboolean lift)
{
	trailPoint_t* point = &trail->points[trail->next % TRAIL_POINTS];

	VectorCopy(feet, point->feet);
	point->lift = lift;
	point->apart = trail->apart;
	trail->apart = qfalse;
	trail->next++;
}

static qboolean NPC_TrailIsPlayer(const gentity_t* ent)
{
	if (!ent || ent->s.number < 0 || ent->s.number >= MAX_CLIENTS || !ent->inuse || !ent->client || ent->health <= 0)
	{
		return qfalse;
	}
#ifndef SP_GAME
	if (ent->client->pers.connected != CON_CONNECTED || ent->client->sess.sessionTeam == TEAM_SPECTATOR
		|| ent->client->tempSpectate >= level.time)
	{
		return qfalse;
	}
#endif
	return qtrue;
}

static void NPC_TrailRecordPlayer(const gentity_t* ent, trail_t* trail)
{
	const int ground = ent->client->ps.groundEntityNum;
	const int gap = level.time - trail->lastTime;
	const qboolean lift = ground >= 0 && ground < ENTITYNUM_WORLD ? qtrue : qfalse;
	vec3_t feet = { 0 };
	qboolean stands = ent->waterlevel >= 2 ? qtrue : qfalse;

	VectorCopy(ent->SHR_currentOrigin, feet);
	feet[2] += ent->SHR_mins[2];

	if (ground == ENTITYNUM_WORLD)
	{
		stands = qtrue;
	}
	else if (lift)
	{
		// (on a lift that moves there is nothing to walk to later, and nobody walks over heads)
		stands = !g_entities[ground].client && g_entities[ground].s.pos.trType == TR_STATIONARY ? qtrue : qfalse;
	}

	// further than anybody runs or falls since the last look: a teleporter, a respawn
	if (trail->seen && Distance(trail->lastPos, ent->SHR_currentOrigin) > (gap > 1000 ? 64.0f : 200.0f + 2.0f * (float)gap))
	{
		if (trail->onGround && trail->next && Distance(NPC_TrailPoint(trail, trail->next - 1)->feet, trail->lastFeet) > 16.0f)
		{
			NPC_TrailAdd(trail, trail->lastFeet, trail->lastLift); // (up to where he left)
		}
		trail->apart = qtrue;
		trail->onGround = qfalse;
	}
	else if (trail->onGround && !stands && trail->next
		&& Distance(NPC_TrailPoint(trail, trail->next - 1)->feet, trail->lastFeet) > (trail->lastLift ? 4.0f : 16.0f))
	{
		NPC_TrailAdd(trail, trail->lastFeet, trail->lastLift); // where he jumped off, or stood when the lift went
	}

	if (stands)
	{
		const float far_off = trail->next ? Distance(NPC_TrailPoint(trail, trail->next - 1)->feet, feet) : 0.0f;

		if (!trail->next || trail->apart || far_off >= TRAIL_SPACING || !trail->onGround && far_off > 24.0f)
		{
			NPC_TrailAdd(trail, feet, lift);
		}
		VectorCopy(feet, trail->lastFeet);
		trail->lastLift = lift;
	}
	trail->onGround = stands;
	trail->seen = qtrue;
	trail->lastTime = level.time;
	VectorCopy(ent->SHR_currentOrigin, trail->lastPos);
}

// once a frame, from the first NPC who thinks
void NPC_TrailRecord(void)
{
	if (s_recordTime == level.time)
	{
		return;
	}
#ifdef SP_GAME
	if (level.time < s_recordTime)
	{
		NPC_TrailReset();
	}
#else
	if (level.time < s_recordTime || s_startTime != level.startTime)
	{
		NPC_TrailReset();
		s_startTime = level.startTime;
	}
#endif
	s_recordTime = level.time;

	if (in_camera || !NPC_TrailOn())
	{
		return; // (MP holds the players at a cutscene's camera)
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		trail_t* trail = &s_trails[i];

		if (!NPC_TrailIsPlayer(ent) || ent->client->ps.pm_type != PM_NORMAL || ent->s.m_iVehicleNum)
		{
			// dead, gone, a spectator, noclip, on a vehicle: from the next point on it is another trail
			trail->apart = qtrue;
			trail->seen = qfalse;
			trail->onGround = qfalse;
			continue;
		}
		NPC_TrailRecordPlayer(ent, trail);
	}
}

// ------------------------------------ where he can walk ------------------------------------

static qboolean NPC_TrailIsDoor(const int num)
{
	return num >= 0 && num < ENTITYNUM_WORLD && g_entities[num].classname
		&& !Q_stricmp(g_entities[num].classname, "func_door") ? qtrue : qfalse;
}

// a thin line between two places (feet): nothing but doors in the way
static qboolean NPC_TrailNoWall(const gentity_t* self, const vec3_t from, const vec3_t to)
{
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr;

	VectorSet(start, from[0], from[1], from[2] + 32.0f);
	VectorSet(end, to[0], to[1], to[2] + 32.0f);
	SHR_Trace(&tr, start, vec3_origin, vec3_origin, end, self->s.number, self->clipmask & ~CONTENTS_BODY);
	return tr.fraction >= 1.0f || NPC_TrailIsDoor(tr.entityNum) ? qtrue : qfalse;
}

// walks in thought from one place to another, step by step over the ground (places are feet). People don't count, doors
// open. drop = how deep a ledge on the way may be
static qboolean NPC_TrailCanWalk(const gentity_t* self, const vec3_t from, const vec3_t to, const float drop)
{
	const int mask = (self->clipmask & ~CONTENTS_BODY) | CONTENTS_BOTCLIP;
	const float flat = NPC_TrailFlatDist(from, to);
	vec3_t dir = { 0 }, pos = { 0 }, start = { 0 }, end = { 0 };
	vec3_t narrow_mins = { 0 }, narrow_maxs = { 0 };
	trace_t tr;

	VectorSet(narrow_mins, self->SHR_mins[0] * 0.4f, self->SHR_mins[1] * 0.4f, self->SHR_mins[2]);
	VectorSet(narrow_maxs, self->SHR_maxs[0] * 0.4f, self->SHR_maxs[1] * 0.4f, self->SHR_maxs[2]);

	VectorCopy(from, pos);
	pos[2] -= self->SHR_mins[2];

	if (flat >= 8.0f)
	{
		VectorSet(dir, (to[0] - from[0]) / flat, (to[1] - from[1]) / flat, 0.0f);

		if (!NPC_TrailNoWall(self, from, to))
		{
			return qfalse; // most walls show here already
		}

		for (float gone = 0.0f; gone < flat - 1.0f; gone += TRAIL_STEP)
		{
			const float step = flat - gone < TRAIL_STEP ? flat - gone : TRAIL_STEP;
			int contents = 0;

			// ahead, a step above the ground (or on it where the ceiling is low)
			VectorCopy(pos, start);
			start[2] += STEPSIZE;
			VectorMA(start, step, dir, end);
			SHR_Trace(&tr, start, self->SHR_mins, self->SHR_maxs, end, self->s.number, mask);
			if (tr.startsolid || tr.allsolid)
			{
				if (!NPC_TrailIsDoor(tr.entityNum))
				{
					VectorCopy(pos, start);
					start[2] += 1.0f;
					VectorMA(start, step, dir, end);
					SHR_Trace(&tr, start, self->SHR_mins, self->SHR_maxs, end, self->s.number, mask);
				}
			}
			if ((tr.startsolid || tr.allsolid || tr.fraction < 1.0f) && !NPC_TrailIsDoor(tr.entityNum))
			{
				return qfalse;
			}

			// and down to the ground
			VectorCopy(end, start);
			end[2] = pos[2] - drop;
			SHR_Trace(&tr, start, self->SHR_mins, self->SHR_maxs, end, self->s.number, mask);
			if (tr.startsolid || tr.allsolid)
			{
				if (!NPC_TrailIsDoor(tr.entityNum))
				{
					return qfalse;
				}
				start[2] = pos[2]; // (in the door: the floor goes on)
				VectorCopy(start, pos);
				continue;
			}
			contents = SHR_PointContents(tr.endpos, self->s.number);
			if (tr.fraction >= 1.0f && !(contents & CONTENTS_WATER))
			{
				return qfalse;
			}
			if (tr.fraction < 1.0f && tr.plane.normal[2] < 0.7f)
			{
				return qfalse; // too steep to stand on
			}
			VectorCopy(tr.endpos, pos);
			if (tr.fraction < 1.0f)
			{
				// under his middle, too: not along an edge with half a foot on it
				VectorCopy(pos, end);
				end[2] -= drop;
				SHR_Trace(&tr, pos, narrow_mins, narrow_maxs, end, self->s.number, mask);
				if (tr.fraction >= 1.0f)
				{
					return qfalse;
				}
			}
			VectorCopy(tr.endpos, end);
			end[2] += self->SHR_mins[2] + 1.0f;
			if ((contents | SHR_PointContents(end, self->s.number)) & (CONTENTS_LAVA | CONTENTS_SLIME))
			{
				return qfalse;
			}
		}
	}
	return fabsf(pos[2] + self->SHR_mins[2] - to[2]) <= TRAIL_DROP ? qtrue : qfalse;
}

static qboolean NPC_TrailAt(const vec3_t feet, const trailPoint_t* point)
{
	// (all of him on a lift, not beside it)
	return NPC_TrailFlatDist(feet, point->feet) <= (point->lift ? 10.0f : TRAIL_REACHED)
		&& fabsf(feet[2] - point->feet[2]) <= (point->lift ? 10.0f : 40.0f) ? qtrue : qfalse;
}

// the ground of that point is there: a lift may be on the other floor
static qboolean NPC_TrailThere(const trail_t* trail, const int n)
{
	const trailPoint_t* point = NPC_TrailPoint(trail, n);
	vec3_t start = { 0 }, end = { 0 }, mins = { 0 }, maxs = { 0 };
	trace_t tr;

	if (!point->lift)
	{
		return qtrue;
	}
	VectorSet(mins, -15.0f, -15.0f, 0.0f);
	VectorSet(maxs, 15.0f, 15.0f, 8.0f);
	VectorCopy(point->feet, start);
	VectorCopy(point->feet, end);
	start[2] += 4.0f;
	end[2] -= 6.0f;
	SHR_Trace(&tr, start, mins, maxs, end, ENTITYNUM_NONE, CONTENTS_SOLID);
	return tr.fraction < 1.0f && tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD ? qtrue : qfalse;
}

static qboolean NPC_TrailCanReach(const gentity_t* self, const trail_t* trail, const int n, const vec3_t feet, const float drop)
{
	return NPC_TrailThere(trail, n) && NPC_TrailCanWalk(self, feet, NPC_TrailPoint(trail, n)->feet, drop) ? qtrue : qfalse;
}

// the player did not walk from the point before to this one: a jump, a climb, a fall, a lift, a teleporter
static qboolean NPC_TrailGap(const trail_t* trail, const int n)
{
	const float* from = NULL;
	const float* to = NULL;

	if (!NPC_TrailValid(trail, n - 1) || !NPC_TrailValid(trail, n) || NPC_TrailPoint(trail, n)->apart
		|| !NPC_TrailThere(trail, n))
	{
		return qtrue;
	}
	from = NPC_TrailPoint(trail, n - 1)->feet;
	to = NPC_TrailPoint(trail, n)->feet;
	return Distance(from, to) > TRAIL_GAP || to[2] - from[2] > NPC_TrailFlatDist(from, to) * 1.2f + 20.0f ? qtrue : qfalse;
}

// he is at his point: on to the next. Up to the end of the trail, or the next gap
static qboolean NPC_TrailAdvance(const trail_t* trail, trailFollow_t* follow, const vec3_t feet)
{
	qboolean gap = qfalse;

	while (!gap && NPC_TrailValid(trail, follow->point) && NPC_TrailAt(feet, NPC_TrailPoint(trail, follow->point)))
	{
		follow->point++;
		follow->waiting = qfalse;
		gap = follow->point < trail->next && NPC_TrailGap(trail, follow->point) ? qtrue : qfalse;
	}
	return gap;
}

// ------------------------------------ on the trail ------------------------------------

// the newest of the points around him that he can walk to, -1 = none
static int NPC_TrailJoin(const gentity_t* self, const trail_t* trail, const vec3_t feet)
{
	int near_points[TRAIL_JOIN_TRIES] = { 0 };
	float near_dists[TRAIL_JOIN_TRIES] = { 0 };
	int num = 0;

	for (int n = trail->next - 1; NPC_TrailValid(trail, n); n--)
	{
		const trailPoint_t* point = NPC_TrailPoint(trail, n);
		const float dist = Distance(point->feet, feet);
		int k = 0;

		if (dist > TRAIL_JOIN_RANGE || fabsf(point->feet[2] - feet[2]) > TRAIL_DROP_FAR
			|| num == TRAIL_JOIN_TRIES && dist >= near_dists[TRAIL_JOIN_TRIES - 1])
		{
			continue;
		}
		// the nearest few, sorted
		k = num < TRAIL_JOIN_TRIES ? num++ : TRAIL_JOIN_TRIES - 1;
		while (k > 0 && near_dists[k - 1] > dist)
		{
			near_dists[k] = near_dists[k - 1];
			near_points[k] = near_points[k - 1];
			k--;
		}
		near_dists[k] = dist;
		near_points[k] = n;
	}
	for (int tries = 0; tries < num; tries++)
	{
		int newest = 0;

		for (int k = 1; k < num; k++)
		{
			if (near_points[k] > near_points[newest])
			{
				newest = k;
			}
		}
		if (NPC_TrailCanReach(self, trail, near_points[newest], feet, TRAIL_DROP))
		{
			return near_points[newest];
		}
		near_points[newest] = -1;
	}
	return -1;
}

// a newer point than the one he walks to, if he can walk there: he cuts the corner, or leaves out a detour
static int NPC_TrailAhead(const gentity_t* self, const trail_t* trail, const vec3_t feet, const int from)
{
	static const int ahead[] = { 8, 5, 3, 1 };

	// where the player came past here again later
	for (int n = trail->next - 1; n > from + ahead[0] && NPC_TrailValid(trail, n); n--)
	{
		if (Distance(NPC_TrailPoint(trail, n)->feet, feet) < 256.0f)
		{
			if (NPC_TrailCanReach(self, trail, n, feet, TRAIL_DROP))
			{
				return n;
			}
			break;
		}
	}
	for (int i = 0; i < (int)(sizeof ahead / sizeof ahead[0]); i++)
	{
		const int n = from + ahead[i];

		if (NPC_TrailValid(trail, n) && NPC_TrailCanReach(self, trail, n, feet, TRAIL_DROP))
		{
			return n;
		}
	}
	return -1;
}

// he stands on something small that is no part of the world, but not in its middle
static qboolean NPC_TrailLiftMiddle(const gentity_t* self, const vec3_t feet, vec3_t middle)
{
	const int ground = self->client->ps.groundEntityNum;
	const gentity_t* lift = NULL;

	if (ground < MAX_CLIENTS || ground >= ENTITYNUM_WORLD || g_entities[ground].client)
	{
		return qfalse;
	}
	lift = &g_entities[ground];
	if (lift->SHR_absmax[0] - lift->SHR_absmin[0] > 512.0f || lift->SHR_absmax[1] - lift->SHR_absmin[1] > 512.0f)
	{
		return qfalse;
	}
	VectorSet(middle, (lift->SHR_absmin[0] + lift->SHR_absmax[0]) * 0.5f, (lift->SHR_absmin[1] + lift->SHR_absmax[1]) * 0.5f, feet[2]);
	return NPC_TrailFlatDist(feet, middle) > 16.0f && NPC_TrailCanWalk(self, feet, middle, TRAIL_DROP) ? qtrue : qfalse;
}

// over a gap, as the player did. Only who can jump does (SCF_NAV_CAN_JUMP), the others stay
static void NPC_TrailJump(gentity_t* self, const vec3_t landing)
{
#ifdef SP_GAME
	vec3_t landing_pos = { 0 };

	VectorCopy(landing, landing_pos);
	(void)self; // (SP jumps the one who thinks: TRAIL_NPC)
	NPC_TryJump(landing_pos);
#else
	if (NPC_TryJump_Pos(landing, 0, 0) && self->NPC->jumpTime)
	{
		if (level.gametype == GT_SINGLE_PLAYER)
		{
			self->NPC->aiFlags |= NPCAI_JUMP; // (nobody steers him in the air: NPC_MoveToGoal)
		}
		self->client->ps.groundEntityNum = ENTITYNUM_NONE; // (NPC_Jumping takes the ground for the landing)
	}
#endif
}

// where he waits for the ground of point n, or jumps to it: the point before. Not under a lift that comes down: a few back
static int NPC_TrailBefore(const trail_t* trail, const int n)
{
	int before = n - 1;

	if (NPC_TrailValid(trail, before) && NPC_TrailPoint(trail, before)->lift && NPC_TrailThere(trail, before))
	{
		return before; // on the lift: it goes with him
	}
	if (NPC_TrailValid(trail, n) && !NPC_TrailThere(trail, n))
	{
		while (before > n - 4 && !NPC_TrailGap(trail, before)
			&& NPC_TrailFlatDist(NPC_TrailPoint(trail, before)->feet, NPC_TrailPoint(trail, n)->feet) < 80.0f)
		{
			before--;
		}
	}
	return before;
}

// he is there, or can walk there
static qboolean NPC_TrailNearBefore(const gentity_t* self, const trail_t* trail, const int n, const vec3_t feet)
{
	const int before = NPC_TrailBefore(trail, n);

	return NPC_TrailValid(trail, before) && (NPC_TrailAt(feet, NPC_TrailPoint(trail, before))
		|| NPC_TrailCanReach(self, trail, before, feet, TRAIL_DROP)) ? qtrue : qfalse;
}

// somebody stands in his way: a step to the side, round him
static void NPC_TrailRound(const gentity_t* self, const gentity_t* target, const vec3_t feet, vec3_t spot)
{
	vec3_t dir = { 0 }, end = { 0 }, side = { 0 }, to_him = { 0 };
	const gentity_t* other = NULL;
	trace_t tr;
	float left = 0.0f;

	VectorSubtract(spot, feet, dir);
	dir[2] = 0.0f;
	if (VectorNormalize(dir) <= 0.0f)
	{
		return;
	}
	VectorMA(self->SHR_currentOrigin, 48.0f, dir, end);
	SHR_Trace(&tr, self->SHR_currentOrigin, self->SHR_mins, self->SHR_maxs, end, self->s.number, self->clipmask);
	if (tr.fraction >= 1.0f || tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return;
	}
	other = &g_entities[tr.entityNum];
	if (!other->client || other == target)
	{
		return;
	}
	VectorSubtract(other->SHR_currentOrigin, self->SHR_currentOrigin, to_him);
	left = to_him[0] * -dir[1] + to_him[1] * dir[0] > 0.0f ? -1.0f : 1.0f; // (away from his middle)
	for (int i = 0; i < 2; i++, left = -left)
	{
		VectorSet(side, -dir[1] * left, dir[0] * left, 0.0f);
		VectorMA(feet, 16.0f, dir, end);
		VectorMA(end, 40.0f, side, end);
		if (NPC_TrailCanWalk(self, feet, end, TRAIL_DROP))
		{
			VectorCopy(end, spot);
			return;
		}
	}
}

// ------------------------------------ lost followers ------------------------------------

// does any player see an NPC who stands there, or would he be too near?
static qboolean NPC_TrailSeen(const vec3_t feet)
{
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* player = &g_entities[i];
		vec3_t eye = { 0 }, spot = { 0 }, to_spot = { 0 }, fwd = { 0 };
		trace_t tr;

		if (!player->inuse || !player->client)
		{
			continue;
		}
#ifndef SP_GAME
		if (player->client->pers.connected != CON_CONNECTED)
		{
			continue;
		}
#endif
		if (Distance(feet, player->SHR_currentOrigin) < TRAIL_PUT_MIN)
		{
			return qtrue;
		}
		VectorCopy(player->SHR_currentOrigin, eye);
		eye[2] += (float)player->client->ps.viewheight;
		VectorCopy(feet, spot);
		spot[2] += 32.0f;
		if (!SHR_InPVS(eye, spot))
		{
			continue;
		}
		VectorSubtract(spot, eye, to_spot);
		VectorNormalize(to_spot);
		AngleVectors(player->client->ps.viewangles, fwd, NULL, NULL);
		if (DotProduct(to_spot, fwd) < 0.0f)
		{
			continue; // behind him
		}
		for (int k = 0; k < 2; k++)
		{
			SHR_Trace(&tr, eye, vec3_origin, vec3_origin, spot, player->s.number, MASK_OPAQUE);
			if (tr.fraction >= 1.0f)
			{
				return qtrue;
			}
			spot[2] += 28.0f; // (his head)
		}
	}
	return qfalse;
}

static qboolean NPC_TrailPutBack(gentity_t* self, const trail_t* trail, const vec3_t feet, trailFollow_t* follow)
{
	int tries = 0;

	if (NPC_TrailSeen(feet))
	{
		return qfalse;
	}
	for (int n = trail->next - 1; NPC_TrailValid(trail, n) && tries < 16; n -= 4)
	{
		const trailPoint_t* point = NPC_TrailPoint(trail, n);
		vec3_t org = { 0 }, down = { 0 };
		trace_t tr;

		if (Distance(point->feet, trail->lastFeet) < TRAIL_PUT_MIN)
		{
			continue;
		}
		if (n <= follow->point)
		{
			break; // (no nearer than he is)
		}
		tries++;
		VectorCopy(point->feet, org);
		org[2] += 1.0f - self->SHR_mins[2];
		VectorCopy(org, down);
		down[2] -= 32.0f;
		SHR_Trace(&tr, org, self->SHR_mins, self->SHR_maxs, down, self->s.number, self->clipmask);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || point->lift || NPC_TrailSeen(point->feet))
		{
			continue;
		}
		VectorCopy(tr.endpos, org);

		SHR_UnlinkEntity(self);
		VectorCopy(org, self->client->ps.origin);
#ifdef SP_GAME
		G_SetOrigin(self, org);
#else
		VectorCopy(org, self->r.currentOrigin);
#endif
		VectorClear(self->client->ps.velocity);
		self->client->ps.eFlags ^= EF_TELEPORT_BIT;
		SHR_LinkEntity(self);

		follow->point = n;
		return qtrue;
	}
	return qfalse;
}

// ------------------------------------ the way ------------------------------------

// the player went up here: close to a wall the NPC gets onto? (NPC_move.c looks at the wall itself)
static qboolean NPC_TrailCanClimb(const gentity_t* self, const vec3_t feet, const vec3_t landing)
{
	const float rise = landing[2] - feet[2];

	return rise > STEPSIZE && rise <= NPC_MaxClimb(self) && NPC_TrailFlatDist(feet, landing) < TRAIL_CLIMB_FLAT ? qtrue : qfalse;
}

// he is on his way up a wall the player went up (NPC_ObstacleClimb: up at once)
qboolean NPC_TrailClimbing(const gentity_t* self)
{
	const trailFollow_t* follow = &s_follow[self->s.number];

	return follow->climbTime && level.time >= follow->climbTime && level.time - follow->climbTime <= 200 ? qtrue : qfalse;
}

/*
NPC_TrailWay

The NPC wants to get to that player. spot = where to walk now.
0 = nothing to say (a map with waypoints, no trail near him, or he is there): as always
1 = along the trail
2 = there is a straight way to the player himself
-1 = stand still: he waits at a gap or a lift, or has just taken off to jump over it
*/
int NPC_TrailWay(gentity_t* self, gentity_t* target, vec3_t spot)
{
	vec3_t feet = { 0 }, target_feet = { 0 };
	int way = 0;

	if (!self || !self->client || !self->NPC || self != TRAIL_NPC || !NPC_TrailIsPlayer(target) || !NPC_TrailOn()
		|| self->client->moveType == MT_FLYSWIM || self->s.m_iVehicleNum
		|| in_camera || self->NPC->behaviorState == BS_CINEMATIC || self->NPC->tempBehavior == BS_CINEMATIC)
	{
		return 0;
	}
#ifndef SP_GAME
	if (self->client->ps.eFlags2 & EF2_FLYING)
	{
		return 0;
	}
#endif
	trail_t* trail = &s_trails[target->s.number];
	trailFollow_t* follow = &s_follow[self->s.number];
	if (!trail->next)
	{
		return 0;
	}

	VectorCopy(self->SHR_currentOrigin, feet);
	feet[2] += self->SHR_mins[2];
	VectorCopy(target->SHR_currentOrigin, target_feet);
	target_feet[2] += target->SHR_mins[2];
	const float dist = Distance(feet, target_feet);

	if (follow->target != target->s.number || level.time < follow->lastTime || level.time - follow->lastTime > 3000
		|| !follow->lastTime)
	{
		memset(follow, 0, sizeof * follow);
		follow->target = target->s.number;
		follow->point = -1;
		follow->climbPoint = -1;
		follow->movedTime = level.time;
		VectorCopy(feet, follow->movedPos);
	}
	follow->lastTime = level.time;

	if (dist < 110.0f && fabsf(target_feet[2] - feet[2]) < 50.0f && NPC_TrailNoWall(self, feet, target_feet))
	{
		follow->point = -1;
		follow->checkTime = 0;
		follow->waiting = qfalse;
		follow->farTime = 0;
		follow->movedTime = level.time;
		VectorCopy(feet, follow->movedPos);
		return 0;
	}

	// does he get on?
	if (Distance(feet, follow->movedPos) > 64.0f)
	{
		VectorCopy(feet, follow->movedPos);
		follow->movedTime = level.time;
	}
	if (dist < TRAIL_FAR_DIST)
	{
		follow->farTime = 0;
	}
	else if (!follow->farTime)
	{
		follow->farTime = level.time;
	}

	const qboolean in_air = self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->waterlevel < 2 ? qtrue : qfalse;

	if (in_air)
	{
		if (self->NPC->jumpTime)
		{
			return -1; // his own jump: nobody steers him
		}
	}
	else
	{
		qboolean look = level.time >= follow->checkTime ? qtrue : qfalse;

		if (NPC_TrailAdvance(trail, follow, feet))
		{
			look = qtrue;
		}
		if (look)
		{
			follow->checkTime = level.time + 300 + self->s.number % 8 * 20; // (not all of them in the same frame)
			follow->straight = dist < TRAIL_STRAIGHT && target->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& NPC_TrailCanWalk(self, feet, target_feet, TRAIL_DROP) ? qtrue : qfalse;

			if (follow->straight)
			{
				follow->point = trail->next; // (from here on the trail is behind him)
				follow->waiting = qfalse;
			}
			else
			{
				int ahead = -1;

				if (level.time - follow->movedTime > TRAIL_STUCK_TIME / 2 && !follow->waiting)
				{
					follow->point = -1; // he gets nowhere: look round again
				}
				if (!NPC_TrailValid(trail, follow->point))
				{
					follow->point = NPC_TrailJoin(self, trail, feet);
					follow->waiting = qfalse;
					NPC_TrailAdvance(trail, follow, feet);
				}
				if (NPC_TrailValid(trail, follow->point))
				{
					ahead = NPC_TrailAhead(self, trail, feet, follow->point);
				}
				if (ahead >= 0)
				{
					follow->point = ahead;
					follow->waiting = qfalse;
				}
				else if (NPC_TrailValid(trail, follow->point))
				{
					const qboolean gap = NPC_TrailGap(trail, follow->point);
					const float* before = NPC_TrailPoint(trail, follow->point - (gap ? 0 : 1))->feet;

					// no gap, and he comes from the point before: the player walked here, so he can, too
					if (!gap && Distance(feet, before) < 64.0f
						|| NPC_TrailCanReach(self, trail, follow->point, feet, TRAIL_DROP_FAR))
					{
						follow->waiting = qfalse;
					}
					else if (gap && NPC_TrailNearBefore(self, trail, follow->point, feet))
					{
						if (!follow->waiting)
						{
							follow->waiting = qtrue;
							follow->waitTime = level.time;
						}
						else if (level.time - follow->waitTime > TRAIL_WAIT_TIME)
						{
							follow->point = -1; // the lift doesn't come: perhaps there is another way by now
							follow->waiting = qfalse;
						}
					}
					else
					{
						// he was pushed off his way, or a corner is between
						const int other = NPC_TrailJoin(self, trail, feet);

						follow->point = other >= 0 ? other : follow->point;
						follow->waiting = qfalse;
						NPC_TrailAdvance(trail, follow, feet);
					}
				}
			}
		}
	}

	if (follow->straight)
	{
		VectorCopy(target_feet, spot);
		way = 2;
	}
	else if (NPC_TrailValid(trail, follow->point))
	{
		VectorCopy(NPC_TrailPoint(trail, follow->point)->feet, spot);
		way = 1;

		if (follow->waiting && !in_air)
		{
			const int before = NPC_TrailBefore(trail, follow->point);

			way = -1;
			if (follow->climbPoint == follow->point && NPC_TrailThere(trail, follow->point)
				&& NPC_TrailCanClimb(self, feet, NPC_TrailPoint(trail, follow->point)->feet))
			{
				way = 1; // against the wall and up (spot is the point up there)
				follow->climbTime = level.time;
			}
			else if (NPC_TrailLiftMiddle(self, feet, spot))
			{
				way = 1; // on the lift: to its middle, where its trigger is
			}
			else if (NPC_TrailValid(trail, before) && !NPC_TrailPoint(trail, follow->point)->apart)
			{
				if (!NPC_TrailAt(feet, NPC_TrailPoint(trail, before))
					&& NPC_TrailCanReach(self, trail, before, feet, TRAIL_DROP))
				{
					// to where the player jumped off
					VectorCopy(NPC_TrailPoint(trail, before)->feet, spot);
					way = 1;
				}
				else if (NPC_TrailThere(trail, follow->point))
				{
					vec3_t landing = { 0 };

					VectorCopy(NPC_TrailPoint(trail, follow->point)->feet, landing);
					landing[2] -= self->SHR_mins[2];
					NPC_TrailJump(self, landing);
					if (!self->NPC->jumpTime && NPC_TrailCanClimb(self, feet, NPC_TrailPoint(trail, follow->point)->feet))
					{
						follow->climbPoint = follow->point; // he can't jump so far: from the next look on he climbs
					}
				}
			}
		}
	}

	// a follower who is lost
	if (SHR_CVAR(g_npcFollowCatchUp).integer && self->client->leader == target && !self->enemy && !in_air
		&& level.time >= follow->putTime
		&& (level.time - follow->movedTime > TRAIL_STUCK_TIME
			|| follow->farTime && level.time - follow->farTime > TRAIL_FAR_TIME))
	{
		follow->putTime = level.time + 1000;
		if (NPC_TrailPutBack(self, trail, feet, follow))
		{
			follow->straight = qfalse;
			follow->waiting = qfalse;
			follow->checkTime = 0;
			follow->farTime = 0;
			follow->movedTime = level.time;
			VectorCopy(NPC_TrailPoint(trail, follow->point)->feet, follow->movedPos);
			return -1;
		}
	}

	if (way > 0)
	{
		NPC_TrailRound(self, target, feet, spot);
		spot[2] = self->SHR_currentOrigin[2]; // (the ground carries him up and down)
	}
	return way;
}

#ifndef SP_GAME
// the same as a direction, for NPC_GetMoveDirectionAltRoute (dir is only set for 1 and 2)
int NPC_TrailDirection(gentity_t* self, gentity_t* target, vec3_t dir)
{
	vec3_t spot = { 0 }, to_spot = { 0 };
	const int way = NPC_TrailWay(self, target, spot);

	if (way > 0)
	{
		VectorSubtract(spot, self->r.currentOrigin, to_spot);
		if (VectorNormalize(to_spot) <= 0.0f)
		{
			return 0;
		}
		VectorCopy(to_spot, dir);
	}
	return way;
}
#endif

/*
NPC_TrailSteer

The same as a steering force, between STEER_Activate and STEER_DeActivate.
0 = nothing done, 1 = he is on his way, -1 = he stands and waits
*/
int NPC_TrailSteer(gentity_t* self, gentity_t* target, const float radius)
{
	vec3_t spot = { 0 };
	int way = 0;

	if (!target || target->s.number >= MAX_CLIENTS || TRAIL_STEER_REACHED(self, target, radius))
	{
		return 0;
	}
	way = NPC_TrailWay(self, target, spot);
	if (way < 0)
	{
		TRAIL_STEER_STOP(self);
	}
	// (the usual steering slows down before him and goes round others)
	else if (way == 1 || way == 2 && !TRAIL_STEER_GOTO(self, target, radius))
	{
		TRAIL_STEER_SEEK(self, spot);
	}
	return way > 0 ? 1 : way;
}
