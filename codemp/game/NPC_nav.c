// leave this line at the top of all AI_xxxx.cpp files for PCH reasons...
#include "b_local.h"
#include "NPC_steer.h"
#include "g_nav.h"

/*
-------------------------
SP's navigator in MP (2026-12-26)

A C port of the part of SP's navigator (g_navigator.cpp, NAV) that finds an NPC's way: the net of points and links of a map,
and the way an NPC takes over it.

MP has a net of its own, the engine's (trap->Nav_*): the map's waypoints, with one table of ways for everybody. An NPC here
only looked at it when the straight line to his goal was not free, however far away the goal was. In SP he goes straight only to
what is next to him (NAV_NetSafeToGoTo). To everything else he goes from point to point, on a way of his own that keeps off a
man with a saber and off what he saw blow up. That is why SP's troopers run around the player and sideways, while MP's came
straight at him and stood there.

The net is made once a map (NAV_NetBuild), from the waypoints, navgoals and combat points, with SP's links: the ones the map
maker made, and up to four more for a navgoal or a combat point. SP tries every link with a big and with a man-sized box, and
knows doors, walls that come and go, and what can be broken.

Not in here: jump links (NPC_JumpRoute_Direction has them). Links through the air: NAV_FliesByNet. A map with three points or less has no net,
as in SP.
-------------------------
*/

// SP's numbers (g_navigator.cpp)
#define NET_MAX_POINTS		1024	// NUM_NODES
#define NET_MAX_LINKS		3072	// NUM_EDGES
#define NET_POINT_LINKS		20		// NUM_EDGES_PER_NODE
#define NET_TARGETS			5		// NUM_TARGETS, the last one is a jump
#define NET_MAX_WAY			146		// MAX_PATH_SIZE
#define NET_MAX_USERS		100		// MAX_PATH_USERS
#define NET_MAX_DANGERS		10		// MAX_ALERTS_PER_AGENT
#define NET_DANGER_TIME		10000	// MAX_ALERT_TIME
#define NET_CELLS			32		// NUM_CELLS
#define NET_CELL_POINTS		60		// NUM_NODES_PER_CELL
#define NET_CELL_RANGE		1000.0f	// CELL_RANGE
#define NET_VIEW_RANGE		550.0f	// VIEW_RANGE
#define NET_SAME_FLOOR		60.0f	// Z_CULL_OFFSET, MAX_EDGE_FLOOR_DIST
#define NET_AUTO_LEN		500.0f	// MAX_EDGE_AUTO_LEN
#define NET_AUTO_LINKS		4		// MIN_WAY_NEIGHBORS
#define NET_AUTO_OTHERS		1		// MAX_NONWP_NEIGHBORS
#define NET_NEIGHBOR_LEN	400.0f	// SAFE_NEIGHBORINGPOINT_DIST
#define NET_BIG_RADIUS		60.0f	// SC_LARGE_RADIUS, a rancor
#define NET_BIG_HEIGHT		120.0f	// SC_LARGE_HEIGHT
#define NET_MAN_RADIUS		20.0f	// SC_MEDIUM_RADIUS, a man
#define NET_MAN_HEIGHT		60.0f	// SC_MEDIUM_HEIGHT
#define NET_NO_WAYPOINT		500.0f	// BIAS_NONWAYPOINT
#define NET_DANGER			8000.0f	// BIAS_DANGER

// a link
#define NETL_BIG			0x0001	// a rancor gets through too
#define NETL_DOOR			0x0002	// what stands in it (link->ent): a door,
#define NETL_WALL			0x0004	// a wall that can go,
#define NETL_BREAK			0x0008	// something that breaks
#define NETL_FLY			0x0010	// through the air
#define NETL_JUMP			0x0020
#define NETL_OFF			0x0040	// SP takes it out of the net again: too narrow

// what a door asks for (g_mover.c: MOVER_FORCE_ACTIVATE, MOVER_LOCKED, MOVER_GOODIE, MOVER_PLAYER_USE)
#define NET_DOOR_FORCE		2
#define NET_DOOR_LOCKED		16
#define NET_DOOR_KEY		32
#define NET_DOOR_USE		64

typedef struct
{
	vec3_t pos;
	float radius;
	netPointType_t type;
	qboolean drop; // DROP_TO_FLOOR
	qboolean noAutoLinks;
	qboolean floating;
	int area; // the points that hang together over links which are always open have the same number
	int numLinks;
	short link[NET_POINT_LINKS];
	short other[NET_POINT_LINKS]; // the point at the other end of it
	const char* name;
	const char* target[NET_TARGETS];
} netPoint_t;

typedef struct
{
	short point[2];
	int flags;
	float length;
	int ent; // what stands in it, ENTITYNUM_NONE = nothing
	int entFreeTime; // (its freetime: another entity in that place later is something else)
	int owner; // the trigger that opens the door, or the door
} netLink_t;

typedef struct
{
	vec3_t pos;
	float slowing; // he slows down that far before it
	float reached; // he is there that far before it, squared
	float eta; // he should be there by then
	int point;
} netStep_t;

typedef struct
{
	int entNum;
	int entFreeTime;
	int end; // the point he wants to get to
	qboolean success;
	int lastUse;
	int nextSearch;
	int num;
	netStep_t step[NET_MAX_WAY]; // the last one is where he goes now, 0 is the end
} netUser_t;

typedef struct
{
	int entFreeTime;
	int nearest; // > 0 a point, < 0 a link, 0 nothing
	int last; // the one before
	int time; // looked up again after that
} netPlace_t;

typedef struct
{
	int link;
	float danger;
	int time;
} netDanger_t;

typedef struct
{
	int num;
	float dist;
} netNear_t;

// (0 is no point and no link, as in SP)
static netPoint_t net_point[NET_MAX_POINTS + 1];
static netLink_t net_link[NET_MAX_LINKS + 1];
static int net_points = 0;
static int net_links = 0;
static qboolean net_built = qfalse;
static qboolean net_ready = qfalse;

static int net_areas = 0; // (net_point[].area: 1 .. net_areas)
static short net_areaNow[NET_MAX_POINTS + 1]; // the areas that hang together at the moment, over open doors ...
static int net_areaTime = -1;

static netPlace_t net_place[MAX_GENTITIES];
static netDanger_t net_danger[MAX_GENTITIES][NET_MAX_DANGERS];
static netUser_t net_user[NET_MAX_USERS];
static short net_userOf[MAX_GENTITIES]; // his place in net_user + 1

static netNear_t net_near[NET_MAX_LINKS + 1];

// the search (A*)
static float net_cost[NET_MAX_POINTS + 1]; // from the start to there
static float net_guess[NET_MAX_POINTS + 1]; // that and the straight line from there to the end
static short net_from[NET_MAX_POINTS + 1];
static short net_heapAt[NET_MAX_POINTS + 1]; // its place in the heap, -1 = not in it
static byte net_done[NET_MAX_POINTS + 1];
static short net_heap[NET_MAX_POINTS + 1];
static int net_heapNum = 0;

extern gentity_t* G_FindDoorTrigger(const gentity_t* ent);
extern qboolean G_EntIsBreakable(int entityNum);
extern qboolean FlyingCreature(const gentity_t* ent);

// ------------------------------------ small helpers ------------------------------------

static qboolean NET_IsPoint(const int num)
{
	return num > 0 && num <= net_points && num <= NET_MAX_POINTS ? qtrue : qfalse;
}

static qboolean NET_IsLink(const int num)
{
	return num > 0 && num <= net_links && num <= NET_MAX_LINKS ? qtrue : qfalse;
}

// SP ProjectToLineSeg: the place on the line nearest to pos. Returns how far along it is, 0 = at a, 1 = at b (it may be beyond)
static float NET_OnLine(const vec3_t pos, const vec3_t a, const vec3_t b, vec3_t out)
{
	vec3_t line = { 0 }, to = { 0 };

	VectorSubtract(b, a, line);
	VectorSubtract(pos, a, to);

	const float len = VectorLengthSquared(line);
	const float at = len > 0.0f ? DotProduct(to, line) / len : 0.0f;

	VectorMA(a, at < 0.0f ? 0.0f : at > 1.0f ? 1.0f : at, line, out);
	return at;
}

static float NET_DistToLink(const vec3_t pos, const netLink_t* link)
{
	vec3_t on = { 0 };

	NET_OnLine(pos, net_point[link->point[0]].pos, net_point[link->point[1]].pos, on);
	return Distance(pos, on);
}

// SP ViewTrace, ViewNavTrace (clips: the "do not enter" brushes count too)
static qboolean NET_ViewTrace(const vec3_t from, const vec3_t to, const qboolean clips, trace_t* tr)
{
	trap->Trace(tr, from, vec3_origin, vec3_origin, to, ENTITYNUM_NONE,
		CONTENTS_SOLID | CONTENTS_TERRAIN | CONTENTS_MONSTERCLIP | (clips ? CONTENTS_BOTCLIP : 0), qfalse, 0, 0);
	return !tr->allsolid && !tr->startsolid && tr->fraction == 1.0f ? qtrue : qfalse;
}

// SP MoveTrace. Who starts in a "do not enter" brush may leave it (retry)
static qboolean NET_MoveTrace(const vec3_t from, const vec3_t to, const vec3_t mins, const vec3_t maxs, const int ignore,
	const int mask, const qboolean retry, trace_t* tr)
{
	trap->Trace(tr, from, mins, maxs, to, ignore, mask | CONTENTS_BOTCLIP, qfalse, 0, 0);
	if (retry && (tr->allsolid || tr->startsolid))
	{
		trap->Trace(tr, from, mins, maxs, to, ignore, mask & ~CONTENTS_BOTCLIP, qfalse, 0, 0);
	}
	return !tr->allsolid && !tr->startsolid && tr->fraction == 1.0f ? qtrue : qfalse;
}

// SP ClassifyEntSize
static qboolean NET_IsBig(const gentity_t* ent)
{
	const float low = ent->r.mins[0] < ent->r.mins[1] ? ent->r.mins[0] : ent->r.mins[1];
	const float high = ent->r.maxs[0] > ent->r.maxs[1] ? ent->r.maxs[0] : ent->r.maxs[1];

	return fabsf(low) > NET_MAN_RADIUS || high > NET_MAN_RADIUS || ent->r.maxs[2] > NET_MAN_HEIGHT ? qtrue : qfalse;
}

static int NET_LinkBetween(const int a, const int b)
{
	if (NET_IsPoint(a))
	{
		const netPoint_t* point = &net_point[a];

		for (int i = 0; i < point->numLinks && i < NET_POINT_LINKS; i++)
		{
			if (point->other[i] == b)
			{
				return point->link[i];
			}
		}
	}
	return 0;
}

static int NET_AddLink(const int a, const int b, const int flags)
{
	netPoint_t* from = &net_point[a];
	netPoint_t* to = &net_point[b];

	const int fromAt = from->numLinks;
	const int toAt = to->numLinks;

	if (a == b || net_links >= NET_MAX_LINKS || fromAt >= NET_POINT_LINKS || toAt >= NET_POINT_LINKS)
	{
		return 0;
	}

	const int num = ++net_links;
	netLink_t* link = &net_link[num];

	memset(link, 0, sizeof * link);
	link->point[0] = (short)a;
	link->point[1] = (short)b;
	link->flags = flags;
	link->length = Distance(from->pos, to->pos);
	link->ent = ENTITYNUM_NONE;
	link->owner = ENTITYNUM_NONE;
	from->link[fromAt] = (short)num;
	from->other[fromAt] = (short)b;
	to->link[toAt] = (short)num;
	to->other[toAt] = (short)a;
	from->numLinks = fromAt + 1;
	to->numLinks = toAt + 1;
	return num;
}

static void NET_RemoveLink(const int num)
{
	netLink_t* link = &net_link[num];

	link->flags |= NETL_OFF;
	for (int side = 0; side < 2; side++)
	{
		netPoint_t* point = &net_point[link->point[side]];

		for (int i = 0; i < point->numLinks && i < NET_POINT_LINKS; i++)
		{
			if (point->link[i] == num)
			{
				for (int k = i; k < point->numLinks - 1 && k < NET_POINT_LINKS - 1; k++)
				{
					point->link[k] = point->link[k + 1];
					point->other[k] = point->other[k + 1];
				}
				point->numLinks--;
				break;
			}
		}
	}
}

/*
Who wears a jetpack flies by the net, as in SP (SCF_NAV_CAN_FLY; 2026-12-29): the links through the air are his too. t3_bounty has
about 160 of them, up to its ledges and roofs. Here they were nobody's: Boba only had the jets a jump lights, and those go off
near the ground. (Not the rocket trooper: AI_RocketTrooper.c flies him.)
*/
qboolean NAV_FliesByNet(const gentity_t* actor)
{
	return actor && actor->client && actor->NPC && actor->NPC->scriptFlags & SCF_NAV_CAN_FLY && NPC_UseSPParms()
		&& (actor->client->NPC_class == CLASS_BOBAFETT || actor->client->NPC_class == CLASS_MANDALORIAN
			|| actor->client->NPC_class == CLASS_JANGO || actor->client->NPC_class == CLASS_JANGODUAL) ? qtrue : qfalse;
}

// SP is_valid: can he (nobody = NULL) go over this link now?
static qboolean NET_LinkOpen(const int num, const gentity_t* actor, const qboolean big)
{
	netLink_t* link = &net_link[num];

	if (link->flags & NETL_OFF)
	{
		return qfalse;
	}
	if (actor)
	{
		if (link->flags & NETL_JUMP || link->flags & NETL_FLY && !NAV_FliesByNet(actor) || big && !(link->flags & NETL_BIG))
		{
			return qfalse;
		}
	}
	if (link->ent < 0 || link->ent >= ENTITYNUM_WORLD)
	{
		return qtrue;
	}

	const gentity_t* ent = &g_entities[link->ent];

	if (!ent->inuse || ent->freetime != link->entFreeTime
		|| link->flags & NETL_BREAK && !(ent->r.contents & MASK_NPCSOLID))
	{
		// (SP WayEdgesNowClear: it is broken, or gone)
		link->ent = ENTITYNUM_NONE;
		link->flags &= ~(NETL_DOOR | NETL_WALL | NETL_BREAK);
		return qtrue;
	}
	if (link->flags & NETL_BREAK)
	{
		return actor && actor->NPC && actor->NPC->aiFlags & NPCAI_NAV_THROUGH_BREAKABLES && G_EntIsBreakable(link->ent)
			? qtrue : qfalse;
	}
	if (link->flags & NETL_DOOR)
	{
		const gentity_t* owner = link->owner >= 0 && link->owner < ENTITYNUM_WORLD ? &g_entities[link->owner] : ent;

		if (ent->moverState != (ent->spawnflags & 1 ? MOVER_POS2 : MOVER_POS1))
		{
			return qtrue; // it stands open, or moves
		}
		// shut: does it open for him?
		if (owner->flags & FL_INACTIVE
			|| owner == ent && owner->spawnflags & (NET_DOOR_USE | NET_DOOR_FORCE | NET_DOOR_LOCKED)
			|| owner != ent && owner->spawnflags & (1 /*PLAYERONLY*/ | 4 /*USE_BUTTON*/)
			|| actor && owner->spawnflags & NET_DOOR_KEY)
		{
			return qfalse;
		}
		return qtrue;
	}
	return ent->r.contents & CONTENTS_SOLID ? qfalse : qtrue; // a wall
}

// ------------------------------------ the net ------------------------------------

void NAV_NetClear(void)
{
	net_points = 0;
	net_links = 0;
	net_built = qfalse;
	net_ready = qfalse;
	net_areas = 0;
	net_areaTime = -1;
	memset(net_place, 0, sizeof net_place);
	memset(net_danger, 0, sizeof net_danger);
	memset(net_userOf, 0, sizeof net_userOf);
	for (int i = 0; i < NET_MAX_USERS; i++)
	{
		net_user[i].entNum = ENTITYNUM_NONE;
		net_user[i].lastUse = 0;
	}
}

// SP SpawnedPoint
static void NET_AddPoint(const gentity_t* ent, const vec3_t pos, const netPointType_t type, const float radius)
{
	char* jump = NULL;

	if (net_points >= NET_MAX_POINTS)
	{
		return;
	}

	netPoint_t* point = &net_point[++net_points];

	memset(point, 0, sizeof * point);
	VectorCopy(pos, point->pos);
	point->radius = radius;
	point->type = type;
	point->drop = type == NET_WAYPOINT && ent->spawnflags & 2 ? qtrue : qfalse;
	point->noAutoLinks = ent->spawnflags & 4 ? qtrue : qfalse;
	point->name = ent->targetname;
	point->target[0] = ent->target;
	point->target[1] = ent->target2;
	point->target[2] = ent->target3;
	point->target[3] = ent->target4;
	if (G_SpawnString("targetJump", "", &jump) && jump && jump[0])
	{
		point->target[4] = G_NewString(jump);
	}
}

// a waypoint_navgoal, a point_combat
void NAV_NetSpawnedPoint(const gentity_t* ent, const netPointType_t type)
{
	NET_AddPoint(ent, ent->r.currentOrigin, type, ent->radius);
}

// SP G_CheckInSolid: does a man's box stand free there? A point that hangs over the floor by less than his feet comes up
static qboolean NET_StandsFree(vec3_t pos, const float radius, const float height)
{
	const vec3_t mins = { -radius, -radius, 0.0f };
	const vec3_t maxs = { radius, radius, height };

	for (int i = 0; i < 2; i++)
	{
		trace_t tr = { 0 };
		vec3_t feet = { 0 };

		VectorCopy(pos, feet);
		feet[2] += DEFAULT_MINS_2;
		trap->Trace(&tr, pos, mins, maxs, feet, ENTITYNUM_NONE, MASK_DEADSOLID, qfalse, 0, 0);
		if (tr.allsolid || tr.startsolid)
		{
			return qfalse;
		}
		if (tr.fraction == 1.0f)
		{
			return qtrue;
		}
		if (!i)
		{
			pos[2] = tr.endpos[2] - DEFAULT_MINS_2;
		}
	}
	return qfalse;
}

// SP SP_waypoint, SP_waypoint_small: a waypoint of the map, with the room around it as its radius
void NAV_NetWaypoint(const gentity_t* ent, const qboolean narrow)
{
	const float half = narrow ? 2.0f : 16.0f; // (SP's DEFAULT_MAXS_0)
	float radius = 2.0f;
	vec3_t pos = { 0 };

	VectorCopy(ent->r.currentOrigin, pos);
	if (!narrow && ent->spawnflags & 2)
	{
		pos[2] += 128.0f; // DROP_TO_FLOOR: it comes down when the net is made
	}
	if (!(ent->spawnflags & 1) && !NET_StandsFree(pos, half, DEFAULT_MAXS_2) && !NET_StandsFree(pos, half, CROUCH_MAXS_2))
	{
		return; // in solid
	}
	if (!narrow)
	{
		const vec3_t mins = { -half, -half, DEFAULT_MINS_2 + STEPSIZE };
		const vec3_t maxs = { half, half, DEFAULT_MAXS_2 };

		radius = MAX_RADIUS_CHECK + 1;
		for (int i = 0; i < YAW_ITERATIONS; i++)
		{
			const vec3_t angles = { 0.0f, 360.0f / YAW_ITERATIONS * (float)i, 0.0f };
			vec3_t dir = { 0 }, end = { 0 };
			trace_t tr = { 0 };

			AngleVectors(angles, dir, NULL, NULL);
			VectorMA(pos, radius, dir, end);
			trap->Trace(&tr, pos, mins, maxs, end, ENTITYNUM_NONE, CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP,
				qfalse, 0, 0);
			radius *= tr.fraction;
		}
		radius += half;
	}
	NET_AddPoint(ent, pos, NET_WAYPOINT, radius);
}

// The points a navgoal or a combat point may be linked to by itself, in SP's order: SP has the points in a grid of cells, each
// of them knows the 60 points nearest to its middle
static int NET_CellPoints(const int num, const float mins[2], const float scale[2], short list[NET_CELL_POINTS])
{
	const float* pos = net_point[num].pos;
	const float largest = scale[0] > scale[1] ? scale[0] : scale[1];
	const int range = largest > 0.0f ? (int)(NET_CELL_RANGE / largest) + 1 : NET_CELLS;
	int cell[2] = { 0 };
	float middle[2] = { 0 };
	float dist[NET_CELL_POINTS] = { 0 };
	int have = 0;

	for (int i = 0; i < 2; i++)
	{
		cell[i] = scale[i] > 0.0f && pos[i] > mins[i] ? (int)((pos[i] - mins[i]) / scale[i]) : 0;
		if (cell[i] >= NET_CELLS)
		{
			cell[i] = NET_CELLS - 1;
		}
		middle[i] = ((float)cell[i] + 0.5f) * scale[i] + mins[i];
	}
	for (int k = 1; k <= net_points; k++)
	{
		const float* other = net_point[k].pos;
		qboolean near_it = qtrue;

		for (int i = 0; i < 2; i++)
		{
			int at = scale[i] > 0.0f && other[i] > mins[i] ? (int)((other[i] - mins[i]) / scale[i]) : 0;

			if (at >= NET_CELLS)
			{
				at = NET_CELLS - 1;
			}
			if (abs(at - cell[i]) > range)
			{
				near_it = qfalse;
			}
		}
		if (!near_it)
		{
			continue;
		}

		const float dx = other[0] - middle[0], dy = other[1] - middle[1];
		const float d = dx * dx + dy * dy;
		int at = have;

		while (at > 0 && dist[at - 1] > d)
		{
			at--;
		}
		if (at >= NET_CELL_POINTS)
		{
			continue;
		}
		if (have < NET_CELL_POINTS)
		{
			have++;
		}
		for (int m = have - 1; m > at; m--)
		{
			dist[m] = dist[m - 1];
			list[m] = list[m - 1];
		}
		dist[at] = d;
		list[at] = (short)k;
	}
	return have;
}

// SP: a navgoal or a combat point is linked to up to four points near it
static void NET_AutoLink(const int num, const float mins[2], const float scale[2])
{
	const netPoint_t* at = &net_point[num];
	short list[NET_CELL_POINTS] = { 0 };
	int best[NET_AUTO_LINKS] = { 0 };
	float cost[NET_AUTO_LINKS] = { 0 };
	int highest = 0;
	int others = 0;
	const int have = NET_CellPoints(num, mins, scale, list);

	for (int k = 0; k < have && k < NET_CELL_POINTS; k++)
	{
		const int other = list[k];

		if (!NET_IsPoint(other) || other == num || NET_LinkBetween(num, other))
		{
			continue;
		}

		const netPoint_t* to = &net_point[other];
		const float len = Distance(to->pos, at->pos);

		if (fabsf(to->pos[2] - at->pos[2]) > NET_SAME_FLOOR || len > NET_AUTO_LEN)
		{
			continue;
		}
		if (to->type != NET_WAYPOINT)
		{
			others++;
			if (others > NET_AUTO_OTHERS || len > NET_AUTO_LEN / 2.0f)
			{
				continue;
			}
		}
		if (best[highest] && cost[highest] < len || !trap->InPVS(to->pos, at->pos))
		{
			continue;
		}
		best[highest] = other;
		cost[highest] = len;
		for (int i = 0; i < NET_AUTO_LINKS; i++)
		{
			if (!best[i])
			{
				highest = i;
				break;
			}
			if (cost[i] > cost[highest])
			{
				highest = i;
			}
		}
	}
	for (int i = 0; i < NET_AUTO_LINKS; i++)
	{
		if (NET_IsPoint(best[i]) && !NET_LinkBetween(num, best[i]))
		{
			NET_AddLink(num, best[i], 0);
		}
	}
}

static qboolean NET_IsClass(const gentity_t* ent, const char* name)
{
	return ent->classname && !Q_stricmp(name, ent->classname) ? qtrue : qfalse;
}

// a door and everything that moves with it, open or shut (START_OPEN: its first place is the open one)
static void NET_PutDoor(gentity_t* master, const qboolean open)
{
	const qboolean second = open == (master->spawnflags & 1 ? qfalse : qtrue) ? qtrue : qfalse;

	for (gentity_t* part = master; part; part = part->teamchain)
	{
		VectorCopy(second ? part->pos2 : part->pos1, part->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)part);
	}
}

// SP TestEdge: does a box of this size get from one end to the other? What stands in the way and can go is noted
static qboolean NET_TestLink(const int num, const qboolean big)
{
	netLink_t* link = &net_link[num];
	const netPoint_t* a = &net_point[link->point[0]];
	const netPoint_t* b = &net_point[link->point[1]];
	const float radius = big ? NET_BIG_RADIUS : NET_MAN_RADIUS;
	const int mask = MASK_NPCSOLID & ~CONTENTS_BODY; // (SP makes the NPCs and vehicles empty for it)
	vec3_t mins = { 0 }, maxs = { 0 };
	trace_t tr = { 0 };

	VectorSet(mins, -radius, -radius, 0.0f);
	VectorSet(maxs, radius, radius, big ? NET_BIG_HEIGHT : NET_MAN_HEIGHT);
	link->flags &= ~(NETL_BIG | NETL_DOOR | NETL_WALL | NETL_BREAK);
	link->ent = ENTITYNUM_NONE;
	if (a->type == NET_WAYPOINT && a->radius < radius || b->type == NET_WAYPOINT && b->radius < radius)
	{
		return qfalse;
	}
	if (big)
	{
		link->flags |= NETL_BIG;
	}

	qboolean can_go = NET_MoveTrace(a->pos, b->pos, mins, maxs, ENTITYNUM_NONE, mask, qfalse, &tr);

	if (a->floating || b->floating)
	{
		link->flags |= NETL_FLY;
	}
	if (can_go || tr.startsolid || tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return can_go;
	}

	gentity_t* ent = &g_entities[tr.entityNum];
	int kind = 0;

	if (NET_IsClass(ent, "func_door"))
	{
		gentity_t* master = ent;

		while (master->teammaster && master->flags & FL_TEAMSLAVE)
		{
			master = master->teammaster;
		}

		kind = NETL_DOOR;
		NET_PutDoor(master, qtrue);
		can_go = NET_MoveTrace(a->pos, b->pos, mins, maxs, ENTITYNUM_NONE, mask, qfalse, &tr);
		NET_PutDoor(master, qfalse);
		if (can_go)
		{
			ent = master;
		}
	}
	else if (NET_IsClass(ent, "func_wall") || NET_IsClass(ent, "func_static") || NET_IsClass(ent, "func_usable"))
	{
		kind = NETL_WALL;
		can_go = NET_MoveTrace(a->pos, b->pos, mins, maxs, ent->s.number, mask, qfalse, &tr);
	}
	else if (NET_IsClass(ent, "func_glass") || NET_IsClass(ent, "func_breakable") || NET_IsClass(ent, "misc_model_breakable"))
	{
		kind = NETL_BREAK;
		can_go = qtrue;
	}
	if (!can_go)
	{
		return qfalse;
	}

	link->flags |= kind;
	link->ent = ent->s.number;
	link->entFreeTime = ent->freetime;
	link->owner = ent->s.number;
	if (kind == NETL_DOOR)
	{
		// who opens it: the trigger that targets it, or its own
		const gentity_t* owner;

		if (ent->targetname)
		{
			owner = G_Find(NULL, FOFS(target), ent->targetname);
			if (!owner || !NET_IsClass(owner, "trigger_multiple") && !NET_IsClass(owner, "trigger_once"))
			{
				owner = G_Find(owner ? (gentity_t*)owner : NULL, FOFS(target2), ent->targetname);
				if (owner && !NET_IsClass(owner, "trigger_multiple") && !NET_IsClass(owner, "trigger_once"))
				{
					owner = NULL;
				}
			}
		}
		else
		{
			owner = G_FindDoorTrigger(ent);
		}
		if (owner)
		{
			link->owner = owner->s.number;
		}
	}
	return qtrue;
}

// the points that hang together over links nothing ever stands in
static void NET_FindAreas(void)
{
	static short open[NET_MAX_POINTS + 1];

	net_areas = 0;
	for (int i = 1; i <= net_points; i++)
	{
		net_point[i].area = 0;
	}
	for (int i = 1; i <= net_points; i++)
	{
		int num = 0;

		if (net_point[i].area)
		{
			continue;
		}
		net_point[i].area = ++net_areas;
		open[num++] = (short)i;
		while (num > 0)
		{
			const netPoint_t* at = &net_point[open[--num]];

			for (int k = 0; k < at->numLinks && k < NET_POINT_LINKS; k++)
			{
				netPoint_t* to = &net_point[at->other[k]];

				if (!to->area && net_link[at->link[k]].ent == ENTITYNUM_NONE && num <= NET_MAX_POINTS)
				{
					to->area = net_areas;
					open[num++] = at->other[k];
				}
			}
		}
	}
}

// SP LoadFromEntitiesAndSaveToFile. All points and everything they are tested against stand in the map
void NAV_NetBuild(void)
{
	static byte put[MAX_GENTITIES];
	static vec3_t was[MAX_GENTITIES];
	float mins[2] = { 0 }, maxs[2] = { 0 }, scale[2] = { 0 };
	int off = 0;

	if (net_built)
	{
		return;
	}

	const int start = trap->Milliseconds();

	net_built = qtrue;
	if (net_points <= 3)
	{
		return;
	}
	for (int i = 1; i <= net_points; i++)
	{
		for (int k = 0; k < 2; k++)
		{
			const float at = net_point[i].pos[k];

			mins[k] = i == 1 || at < mins[k] ? at : mins[k];
			maxs[k] = i == 1 || at > maxs[k] ? at : maxs[k];
		}
		net_point[i].numLinks = 0;
	}
	scale[0] = (maxs[0] - mins[0]) / NET_CELLS;
	scale[1] = (maxs[1] - mins[1]) / NET_CELLS;

	// for the tests all doors are shut (SP: the ones that start open), and walls that start off stand there
	memset(put, 0, sizeof put);
	for (int i = MAX_CLIENTS; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse)
		{
			continue;
		}
		if (NET_IsClass(ent, "func_door"))
		{
			put[i] = 1;
			VectorCopy(ent->r.currentOrigin, was[i]);
			VectorCopy(ent->spawnflags & 1 ? ent->pos2 : ent->pos1, ent->r.currentOrigin);
			trap->LinkEntity((sharedEntity_t*)ent);
		}
		else if (ent->spawnflags & 1 && (NET_IsClass(ent, "func_wall") || NET_IsClass(ent, "func_usable")) && !ent->r.contents)
		{
			put[i] = 2;
			ent->r.contents = CONTENTS_SOLID;
			trap->LinkEntity((sharedEntity_t*)ent);
		}
	}

	// the floor
	for (int i = 1; i <= net_points; i++)
	{
		netPoint_t* at = &net_point[i];
		trace_t tr = { 0 };
		vec3_t down = { 0 };

		VectorCopy(at->pos, down);
		down[2] -= NET_SAME_FLOOR * (at->drop ? 2.5f : 1.5f);

		const qboolean in_air = NET_ViewTrace(at->pos, down, qfalse, &tr);

		if (at->drop)
		{
			VectorCopy(tr.endpos, at->pos);
			at->pos[2] += 5.0f;
		}
		else if (in_air && at->type != NET_COMBAT_POINT)
		{
			at->floating = qtrue;
		}
	}

	// the links
	for (int i = 1; i <= net_points; i++)
	{
		const netPoint_t* at = &net_point[i];

		for (int k = 0; k < NET_TARGETS; k++)
		{
			const int jump = k == NET_TARGETS - 1 ? NETL_JUMP : 0;

			if (!at->target[k] || !at->target[k][0])
			{
				continue;
			}
			for (int to = 1; to <= net_points; to++)
			{
				if (to == i || !net_point[to].name || Q_stricmp(net_point[to].name, at->target[k]))
				{
					continue;
				}

				const int have = NET_LinkBetween(i, to);

				if (have)
				{
					net_link[have].flags |= jump;
				}
				else
				{
					NET_AddLink(i, to, jump);
				}
			}
		}
		if (!at->noAutoLinks && at->type != NET_WAYPOINT)
		{
			NET_AutoLink(i, mins, scale);
		}
	}
	for (int i = 1; i <= net_links; i++)
	{
		if (net_link[i].flags & NETL_JUMP)
		{
			net_link[i].flags |= NETL_BIG;
		}
		else if (!NET_TestLink(i, qtrue) && !NET_TestLink(i, qfalse))
		{
			NET_RemoveLink(i);
			off++;
		}
	}
	NET_FindAreas();

	// doors and walls as they were
	for (int i = MAX_CLIENTS; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (put[i] == 1)
		{
			VectorCopy(was[i], ent->r.currentOrigin);
			trap->LinkEntity((sharedEntity_t*)ent);
		}
		else if (put[i] == 2)
		{
			ent->r.contents = 0;
			trap->LinkEntity((sharedEntity_t*)ent);
		}
	}
	net_ready = net_links > off ? qtrue : qfalse;
	if (developer.integer)
	{
		Com_Printf("SP's net: %i points, %i links, %i too narrow, %i areas, %i ms\n", net_points, net_links - off, off, net_areas,
			trap->Milliseconds() - start);
	}
}

// Is there a net on this map? In a mission it is made at the start (NAV_CalculatePaths), else when the first NPC needs it
qboolean NAV_NetReady(void)
{
	if (!net_built && level.time - level.startTime > START_TIME_NAV_CALC)
	{
		NAV_NetBuild();
	}
	return net_ready;
}

// SP InSameRegion: can anybody get from one to the other at the moment?
static qboolean NET_SameArea(int a, int b)
{
	if (!a || !b)
	{
		return qfalse;
	}
	if (a < 0)
	{
		a = NET_IsLink(-a) ? net_link[-a].point[0] : 0;
	}
	if (b < 0)
	{
		b = NET_IsLink(-b) ? net_link[-b].point[0] : 0;
	}
	if (!NET_IsPoint(a) || !NET_IsPoint(b))
	{
		return qfalse;
	}
	if (a == b || net_point[a].area == net_point[b].area)
	{
		return qtrue;
	}
	if (net_areaTime != level.time)
	{
		// the areas behind the doors that open and the walls that are gone
		net_areaTime = level.time;
		for (int i = 0; i <= net_areas && i <= NET_MAX_POINTS; i++)
		{
			net_areaNow[i] = (short)i;
		}
		for (int i = 1; i <= net_links; i++)
		{
			const netLink_t* link = &net_link[i];

			if (link->ent == ENTITYNUM_NONE && net_point[link->point[0]].area == net_point[link->point[1]].area
				|| !NET_LinkOpen(i, NULL, qfalse))
			{
				continue;
			}

			const short from = net_areaNow[net_point[link->point[0]].area];
			const short to = net_areaNow[net_point[link->point[1]].area];

			for (int k = 1; from != to && k <= net_areas && k <= NET_MAX_POINTS; k++)
			{
				if (net_areaNow[k] == from)
				{
					net_areaNow[k] = to;
				}
			}
		}
	}
	return net_areaNow[net_point[a].area] == net_areaNow[net_point[b].area] ? qtrue : qfalse;
}

// takes the nearest one out of the list
static int NET_TakeNearest(int* num)
{
	int best = 0;

	for (int i = 1; i < *num; i++)
	{
		if (net_near[i].dist < net_near[best].dist)
		{
			best = i;
		}
	}

	const int found = net_near[best].num;

	net_near[best] = net_near[--*num];
	return found;
}

// SP GetNearestNode: the point next to a place, or if none is in a clear line the link he stands beside (< 0)
static int NET_Nearest(const vec3_t pos, const int previous, const int goal, const qboolean any_height)
{
	int num = 0;
	trace_t tr = { 0 };

	if (!net_ready)
	{
		return 0;
	}
	for (int i = 1; i <= net_points; i++)
	{
		const netPoint_t* point = &net_point[i];
		const float dz = fabsf(point->pos[2] - pos[2]);
		float dist = DistanceSquared(point->pos, pos);

		if (!any_height)
		{
			if (dz > NET_VIEW_RANGE / 4.0f)
			{
				continue;
			}
			if (dz > 30.0f)
			{
				dist += dz * dz;
			}
		}
		if (dist > NET_VIEW_RANGE * NET_VIEW_RANGE)
		{
			continue;
		}
		if (!point->numLinks)
		{
			dist *= 3.0f;
		}
		if (previous && previous != i)
		{
			if (!NET_SameArea(previous, i))
			{
				dist += 100.0f * 100.0f;
			}
			if (previous > 0 && !NET_LinkBetween(previous, i))
			{
				dist += 200.0f * 200.0f;
			}
		}
		if (goal && goal != i && !NET_SameArea(goal, i))
		{
			dist += 300.0f * 300.0f;
		}
		net_near[num].num = i;
		net_near[num++].dist = dist;
	}
	while (num > 0)
	{
		const int i = NET_TakeNearest(&num);
		const netPoint_t* point = &net_point[i];

		if (DistanceSquared(point->pos, pos) < point->radius * point->radius || NET_ViewTrace(pos, point->pos, qtrue, &tr))
		{
			return i;
		}
	}

	for (int i = 1; i <= net_links; i++)
	{
		const netLink_t* link = &net_link[i];
		vec3_t middle = { 0 };

		if (link->flags & NETL_OFF)
		{
			continue;
		}
		VectorAdd(net_point[link->point[0]].pos, net_point[link->point[1]].pos, middle);
		VectorScale(middle, 0.5f, middle);

		const float dz = fabsf(middle[2] - pos[2]);
		float dist = DistanceSquared(middle, pos);

		if (!any_height)
		{
			if (dz > NET_VIEW_RANGE / 4.0f)
			{
				continue;
			}
			if (dz > 30.0f)
			{
				dist += dz * dz;
			}
		}
		if (dist <= NET_VIEW_RANGE * NET_VIEW_RANGE)
		{
			net_near[num].num = i;
			net_near[num++].dist = dist;
		}
	}
	while (num > 0)
	{
		const int i = NET_TakeNearest(&num);
		const netLink_t* link = &net_link[i];
		vec3_t on = { 0 };
		const float at = NET_OnLine(pos, net_point[link->point[0]].pos, net_point[link->point[1]].pos, on);

		if (at > 0.0f && at < 1.0f && NET_ViewTrace(pos, on, qtrue, &tr))
		{
			return -i;
		}
	}
	return 0;
}

static qboolean NET_Flies(const gentity_t* ent)
{
	return ent->client && (ent->client->moveType == MT_FLYSWIM || ent->client->ps.eFlags2 & EF2_FLYING) ? qtrue : qfalse;
}

static netPlace_t* NET_Place(const gentity_t* ent)
{
	netPlace_t* place = &net_place[ent->s.number];

	if (place->entFreeTime != ent->freetime)
	{
		memset(place, 0, sizeof * place);
		place->entFreeTime = ent->freetime;
	}
	return place;
}

// the same for somebody or something, kept for a second
static int NET_NearestOf(const gentity_t* ent, const qboolean now, const int goal)
{
	netPlace_t* place = NET_Place(ent);

	if (!place->nearest || now || level.time > place->time)
	{
		if (place->nearest)
		{
			place->last = place->nearest;
		}
		place->nearest = NET_Nearest(ent->r.currentOrigin, place->nearest, goal, NET_Flies(ent));
		place->time = level.time + 1000;
	}
	return place->nearest;
}

// beside a link: one of its ends
static int NET_AsPoint(const int num)
{
	if (num < 0)
	{
		return NET_IsLink(-num) ? net_link[-num].point[Q_irand(0, 1)] : 0;
	}
	return num;
}

// Who walks as SP's NPCs, on a map without a net too: all but who flies, a vehicle, and the rancor (his way leads through what he
// breaks: NPC_BreakerRoute_Direction)
qboolean NAV_WalksAsSP(const gentity_t* actor)
{
	return actor && actor->client && actor->NPC && (NAV_FliesByNet(actor) || !NET_Flies(actor) && !FlyingCreature(actor))
		&& !actor->m_pVehicle && actor->client->NPC_class != CLASS_VEHICLE
		&& !(actor->NPC->aiFlags & NPCAI_NAV_THROUGH_BREAKABLES) ? qtrue : qfalse;
}

// Does he go by the net?
qboolean NAV_NetUses(const gentity_t* actor)
{
	return NAV_NetReady() && NAV_WalksAsSP(actor) ? qtrue : qfalse;
}

// SP RegisterDangerSense: he saw or heard something dangerous there, and keeps off the links next to it for a while
void NAV_NetRegisterDanger(const gentity_t* actor, const vec3_t pos, const float radius)
{
	if (!net_ready || !actor || radius <= 0.0f)
	{
		return;
	}

	netDanger_t* list = net_danger[actor->s.number];

	for (int i = 1; i <= net_links; i++)
	{
		if (net_link[i].flags & NETL_OFF)
		{
			continue;
		}

		const float danger = (radius - NET_DistToLink(pos, &net_link[i])) / radius;
		int place = 0;

		if (danger <= 0.0f)
		{
			continue;
		}
		for (int k = 0; k < NET_MAX_DANGERS; k++)
		{
			// (the danger of each goes down with the time)
			const float left = list[k].danger - (float)(level.time - list[k].time) / NET_DANGER_TIME;

			if (list[k].link == i || !list[k].link || left <= 0.0f || list[k].time > level.time)
			{
				place = k;
				break;
			}
			if (left < list[place].danger - (float)(level.time - list[place].time) / NET_DANGER_TIME)
			{
				place = k;
			}
		}
		list[place].link = i;
		list[place].danger = danger * danger;
		list[place].time = level.time;
	}
}

static float NET_LinkDanger(const gentity_t* actor, const int link)
{
	const netDanger_t* list = net_danger[actor->s.number];
	float danger = 0.0f;

	for (int k = 0; k < NET_MAX_DANGERS; k++)
	{
		if (list[k].link == link && list[k].time <= level.time)
		{
			const float left = list[k].danger - (float)(level.time - list[k].time) / NET_DANGER_TIME;

			danger += left > 0.0f ? left : 0.0f;
		}
	}
	return danger;
}

// ------------------------------------ the search ------------------------------------

static void NET_HeapSet(const int at, const int point)
{
	net_heap[at] = (short)point;
	net_heapAt[point] = (short)at;
}

static void NET_HeapUp(const int point)
{
	int at = net_heapAt[point] >= 0 ? net_heapAt[point] : net_heapNum++;

	while (at > 0 && net_guess[point] < net_guess[net_heap[(at - 1) / 2]])
	{
		NET_HeapSet(at, net_heap[(at - 1) / 2]);
		at = (at - 1) / 2;
	}
	NET_HeapSet(at, point);
}

static int NET_HeapTop(void)
{
	const int top = net_heap[0];
	const int last = net_heap[--net_heapNum];

	net_heapAt[top] = -1;
	if (net_heapNum > 0)
	{
		int at = 0;

		for (;;)
		{
			int child = at * 2 + 1;

			if (child + 1 < net_heapNum && net_guess[net_heap[child + 1]] < net_guess[net_heap[child]])
			{
				child++;
			}
			if (child >= net_heapNum || net_guess[net_heap[child]] >= net_guess[last])
			{
				break;
			}
			NET_HeapSet(at, net_heap[child]);
			at = child;
		}
		NET_HeapSet(at, last);
	}
	return top;
}

// SP astar: the shortest way from start to end (net_from: back from the end). A link costs its length, much more where it is
// dangerous, and a bit more if it leads to a navgoal or a combat point
static qboolean NET_Search(const gentity_t* actor, const int start, const int end)
{
	const qboolean big = NET_IsBig(actor);
	const gentity_t* enemy = actor->enemy;
	float keep_off = 0.0f;

	if (enemy && enemy->client)
	{
		if (enemy->client->ps.weapon == WP_SABER)
		{
			keep_off = 200.0f;
		}
		else if (enemy->client->NPC_class == CLASS_RANCOR || enemy->client->NPC_class == CLASS_WAMPA)
		{
			keep_off = 400.0f;
		}
	}
	for (int i = 0; i <= net_points && i <= NET_MAX_POINTS; i++)
	{
		net_done[i] = 0;
		net_from[i] = 0;
		net_heapAt[i] = -1;
	}
	net_heapNum = 0;
	net_cost[start] = 0.0f;
	net_guess[start] = 0.0f;
	NET_HeapUp(start);
	while (net_heapNum > 0)
	{
		const int at = NET_HeapTop();
		const netPoint_t* point = &net_point[at];

		if (at == end)
		{
			return qtrue;
		}
		net_done[at] = 1;
		for (int k = 0; k < point->numLinks && k < NET_POINT_LINKS; k++)
		{
			const int to = point->other[k];
			const int num = point->link[k];
			const netLink_t* link = &net_link[num];

			if (net_done[to] || !NET_LinkOpen(num, actor, big))
			{
				continue;
			}

			float danger = NET_LinkDanger(actor, num);

			if (keep_off > 0.0f)
			{
				const float dist = NET_DistToLink(enemy->r.currentOrigin, link);

				if (dist * dist < keep_off)
				{
					danger += 1.0f;
				}
			}

			const float cost = net_cost[at] + link->length + danger * NET_DANGER
				+ (net_point[to].type != NET_WAYPOINT ? NET_NO_WAYPOINT : 0.0f);

			if (net_heapAt[to] < 0 || cost < net_cost[to])
			{
				net_cost[to] = cost;
				net_guess[to] = cost + Distance(net_point[to].pos, net_point[end].pos);
				net_from[to] = (short)at;
				NET_HeapUp(to);
			}
		}
	}
	return qfalse;
}

static netUser_t* NET_User(const gentity_t* actor, const qboolean make)
{
	const int num = actor->s.number;
	const int have = net_userOf[num] - 1;

	if (have >= 0 && have < NET_MAX_USERS)
	{
		if (net_user[have].entNum == num && net_user[have].entFreeTime == actor->freetime)
		{
			return &net_user[have];
		}
		net_userOf[num] = 0;
	}
	if (!make)
	{
		return NULL;
	}

	// a free one, or that of him who has not looked for a way the longest time
	int place = 0;

	for (int i = 0; i < NET_MAX_USERS; i++)
	{
		if (net_user[i].entNum == ENTITYNUM_NONE)
		{
			place = i;
			break;
		}
		if (net_user[i].lastUse < net_user[place].lastUse)
		{
			place = i;
		}
	}

	netUser_t* user = &net_user[place];

	if (user->entNum >= 0 && user->entNum < MAX_GENTITIES && net_userOf[user->entNum] == place + 1)
	{
		net_userOf[user->entNum] = 0;
	}
	user->entNum = num;
	user->entFreeTime = actor->freetime;
	user->end = 0;
	user->success = qfalse;
	user->nextSearch = 0;
	user->num = 0;
	user->lastUse = level.time;
	net_userOf[num] = (short)(place + 1);
	return user;
}

void NAV_NetClearPath(const gentity_t* actor)
{
	netUser_t* user = NET_User(actor, qfalse);

	if (user)
	{
		user->entNum = ENTITYNUM_NONE;
		user->lastUse = 0;
		net_userOf[actor->s.number] = 0;
	}
}

// SP FindPath
static qboolean NET_FindPath(const gentity_t* actor, int target)
{
	if (!target)
	{
		return qfalse;
	}

	const int start = NET_AsPoint(NET_NearestOf(actor, qtrue, target));

	target = NET_AsPoint(target);
	if (!NET_IsPoint(start) || !NET_IsPoint(target))
	{
		return qfalse;
	}

	netUser_t* user = NET_User(actor, qtrue);

	if (!user)
	{
		return qfalse;
	}
	user->lastUse = level.time;
	if (user->end == target && level.time < user->nextSearch)
	{
		return user->success && user->num > 0 ? qtrue : qfalse;
	}
	user->end = target;
	user->success = qfalse;
	user->num = 0;
	if (!NET_SameArea(start, target))
	{
		return qfalse;
	}
	user->nextSearch = level.time + Q_irand(3000, 6000);
	if (!NET_Search(actor, start, target))
	{
		return qfalse;
	}

	// the points of the way, from its end back to him
	const float low = actor->r.mins[0] < actor->r.mins[1] ? actor->r.mins[0] : actor->r.mins[1];
	const float high = actor->r.maxs[0] > actor->r.maxs[1] ? actor->r.maxs[0] : actor->r.maxs[1];
	float radius = fabsf(low) > high ? fabsf(low) : high;

	if (radius > 20.0f)
	{
		radius = 20.0f;
	}
	for (int at = target; NET_IsPoint(at); at = net_from[at])
	{
		if (user->num >= NET_MAX_WAY)
		{
			user->num = 0; // (as SP: too long)
			return qfalse;
		}

		const netPoint_t* point = &net_point[at];
		netStep_t* step = &user->step[user->num++];
		float reached = point->radius * 0.4f;

		if (reached < radius * 3.0f)
		{
			reached = radius * 3.0f;
		}
		if (point->floating)
		{
			reached = 20.0f;
		}
		if (at == target)
		{
			// he slows down before the last one (SP takes the first point's radius for it, the one he starts from)
			const float first = net_point[start].radius;

			reached = radius > first * 0.15f ? radius : first * 0.15f;
			step->slowing = first * 0.75f > 70.0f ? first * 0.75f : 70.0f;
		}
		else
		{
			step->slowing = 0.0f;
		}
		VectorCopy(point->pos, step->pos);
		step->point = at;
		step->reached = reached * reached;
		step->eta = 0.0f;
		if (at == start)
		{
			break;
		}
	}

	// he does not go back to a point first when he stands beside the way that leads on from it
	for (int i = 0; i < user->num - 1 && i < NET_MAX_WAY - 1; i++)
	{
		vec3_t on = { 0 };
		trace_t tr = { 0 };
		const float at = NET_OnLine(actor->r.currentOrigin, user->step[i].pos, user->step[i + 1].pos, on);
		const float dist = Distance(on, actor->r.currentOrigin);

		if (at > 0.1f && at < 0.9f && (dist < radius || dist < radius * 20.0f
			&& NET_MoveTrace(actor->r.currentOrigin, on, actor->r.mins, actor->r.maxs, actor->s.number, MASK_NPCSOLID, qtrue, &tr)))
		{
			user->num = i + 2;
			VectorCopy(on, user->step[i + 1].pos);
			break;
		}
	}

	// when he should be where (SP: at a quarter of his speed), and where the way turns so sharply that he has to stop
	float speed = (float)actor->NPC->stats.runSpeed;
	float time = (float)level.time;
	vec3_t from = { 0 };

	if (!(actor->NPC->scriptFlags & SCF_RUNNING) && (actor->NPC->scriptFlags & SCF_WALKING
		|| actor->NPC->aiFlags & NPCAI_WALKING || NPCS.ucmd.buttons & BUTTON_WALKING))
	{
		speed = (float)actor->NPC->stats.walkSpeed;
	}
	speed = speed > 1.0f ? speed * 0.001f * 0.25f : 0.001f;
	VectorCopy(actor->r.currentOrigin, from);
	for (int i = user->num - 1; i >= 0; i--)
	{
		netStep_t* step = &user->step[i];
		vec3_t to = { 0 };

		VectorSubtract(step->pos, from, to);
		if (fabsf(to[2]) > NET_SAME_FLOOR && !net_point[step->point].floating) // (up into the air takes its time)
		{
			to[2] = 0.0f;
		}

		const float dist = VectorNormalize(to);

		time += dist / speed;
		step->eta = time;
		if (i > 0 && !net_point[step->point].floating)
		{
			vec3_t on = { 0 };

			VectorSubtract(user->step[i - 1].pos, step->pos, on);
			if (fabsf(on[2]) > NET_SAME_FLOOR)
			{
				on[2] = 0.0f;
			}

			const float next = VectorNormalize(on);
			const float turn = DotProduct(on, to);

			if (next > 150.0f && dist > 150.0f && turn < 0.64f || next > 30.0f && turn < 0.5f)
			{
				step->slowing = net_point[step->point].radius > 40.0f ? net_point[step->point].radius : 40.0f;
			}
		}
		VectorCopy(step->pos, from);
	}
	user->success = qtrue;
	return qtrue;
}

// SP UpdatePath: takes off the points he has reached. qfalse: he needs a new way
static qboolean NET_UpdatePath(const gentity_t* actor, const int target)
{
	netUser_t* user = NET_User(actor, qfalse);
	qboolean reached = qfalse;

	if (!user || !user->success || user->num <= 0 || user->num > NET_MAX_WAY)
	{
		return qfalse;
	}
	while (user->num > 0)
	{
		const netStep_t* step = &user->step[user->num - 1];
		vec3_t to = { 0 };

		VectorSubtract(step->pos, actor->r.currentOrigin, to);
		if (fabsf(to[2]) < NET_SAME_FLOOR)
		{
			to[2] = 0.0f;
		}
		if (VectorLengthSquared(to) >= step->reached)
		{
			break;
		}
		reached = qtrue;
		user->num--;
	}
	if (user->num <= 0 || reached && user->end != target)
	{
		return qfalse;
	}
	if (user->step[user->num - 1].eta < (float)level.time)
	{
		// he should have been there by now: the way there anew
		const int end = user->end;

		user->end = 0;
		if (!NET_FindPath(actor, end))
		{
			user->end = end;
			return qfalse;
		}
	}
	return qtrue;
}

// SP NAV::GoTo and STEER::Path: the next point on his way to somebody or something (target), or to a place (NULL, pos), and how
// far before it he slows down. qfalse: the net has no way for him
qboolean NAV_NetGoTo(const gentity_t* actor, const gentity_t* target, const vec3_t pos, vec3_t point, float* slowing)
{
	if (!net_ready || !actor || !actor->NPC)
	{
		return qfalse;
	}

	int end = target ? NET_NearestOf(target, qtrue, 0) : NET_Nearest(pos, 0, 0, qfalse);

	if (!end && target)
	{
		end = NET_Place(target)->last; // (the last one it was next to)
	}
	end = NET_AsPoint(end);
	if (!NET_IsPoint(end) || !NET_UpdatePath(actor, end) && !NET_FindPath(actor, end))
	{
		return qfalse;
	}

	const netUser_t* user = NET_User(actor, qfalse);

	if (!user || user->num <= 0 || user->num > NET_MAX_WAY)
	{
		return qfalse;
	}
	VectorCopy(user->step[user->num - 1].pos, point);
	*slowing = user->step[user->num - 1].slowing;
	return qtrue;
}

// SP STEER::Path: his next point is in the air, so he flies (his jets go on in NPC_HandleAIFlags), or it is on the ground, so he
// comes down (they go off near the ground, NPC_JetJumpThink)
void NAV_NetFlyToNext(gentity_t* actor)
{
	if (!NAV_FliesByNet(actor))
	{
		return;
	}

	const netUser_t* user = NET_User(actor, qfalse);

	if (!user || user->num <= 0 || user->num > NET_MAX_WAY || !NET_IsPoint(user->step[user->num - 1].point))
	{
		return;
	}
	if (net_point[user->step[user->num - 1].point].floating)
	{
		actor->NPC->aiFlags |= NPCAI_FLY;
	}
	else
	{
		actor->NPC->aiFlags &= ~NPCAI_FLY;
	}
}

// SP STEER::Stop: he stops, and the point next to him is on the ground: no need to fly any longer
void NAV_NetFlyStop(gentity_t* actor)
{
	if (!NAV_FliesByNet(actor) || !(actor->NPC->aiFlags & NPCAI_FLY) || !net_ready)
	{
		return;
	}

	const int nearest = NET_NearestOf(actor, qfalse, 0);

	if (nearest > 0 && NET_IsPoint(nearest) && !net_point[nearest].floating)
	{
		actor->NPC->aiFlags &= ~NPCAI_FLY;
	}
}

// SP OnNeighboringPoints
static qboolean NET_Neighbors(const int a, const int b)
{
	if (a == b)
	{
		return qtrue;
	}
	if (a <= 0 || b <= 0)
	{
		return qfalse;
	}

	const int num = NET_LinkBetween(a, b);

	return num && !(net_link[num].flags & (NETL_JUMP | NETL_FLY)) && net_link[num].length < NET_NEIGHBOR_LEN ? qtrue : qfalse;
}

// SP InSafeRadius: is this place next to one of the two points, or to the link between them?
static qboolean NET_InSafeRadius(const vec3_t pos, const int at, const int other)
{
	if (!NET_IsPoint(at))
	{
		return qfalse;
	}
	if (Distance(pos, net_point[at].pos) < net_point[at].radius)
	{
		return qtrue;
	}
	if (NET_IsPoint(other) && at != other)
	{
		if (Distance(pos, net_point[other].pos) < net_point[other].radius)
		{
			return qtrue;
		}

		const int num = NET_LinkBetween(at, other);

		if (num && !(net_link[num].flags & (NETL_JUMP | NETL_FLY)) && NET_LinkOpen(num, NULL, qfalse))
		{
			return NET_DistToLink(pos, &net_link[num]) < (net_link[num].flags & NETL_BIG ? NET_BIG_RADIUS : NET_MAN_RADIUS)
				? qtrue : qfalse;
		}
	}
	return qfalse;
}

// SP SafeToGoTo: does he go there in a straight line? Only to what is next to him, next to the same point or link of the net, or
// near and in a clear line for a man of his size (looked at every 1.5 s, and good for 2 s)
qboolean NAV_NetSafeToGoTo(const gentity_t* actor, const gentity_t* target, const vec3_t pos)
{
	const float dist = Distance(actor->r.currentOrigin, pos);

	if (dist < 110.0f && fabsf(pos[2] - actor->r.currentOrigin[2]) < 50.0f)
	{
		return qtrue;
	}
	if (dist < 500.0f)
	{
		const int to = target ? NET_NearestOf(target, qfalse, 0) : NET_Nearest(pos, 0, 0, qfalse);
		const int at = NET_NearestOf(actor, qtrue, to);

		if (NET_Neighbors(at, to) && NET_InSafeRadius(actor->r.currentOrigin, at, to) && NET_InSafeRadius(pos, to, at))
		{
			return qtrue;
		}
		if (dist < 400.0f)
		{
			if (!TIMER_Done(actor, "SafeToGoToDURATION"))
			{
				return qtrue;
			}
			if (TIMER_Done(actor, "SafeToGoToCHECK"))
			{
				vec3_t mins = { 0 };
				trace_t tr = { 0 };

				TIMER_Set(actor, "SafeToGoToCHECK", 1500);
				VectorCopy(actor->r.mins, mins);
				mins[2] += STEPSIZE;
				if (NET_MoveTrace(actor->r.currentOrigin, pos, mins, actor->r.maxs, actor->s.number,
					MASK_NPCSOLID & ~CONTENTS_BODY, qtrue, &tr))
				{
					TIMER_Set(actor, "SafeToGoToDURATION", 2000); // (from the next time on)
				}
			}
		}
	}
	return qfalse;
}