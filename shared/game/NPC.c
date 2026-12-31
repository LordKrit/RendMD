/*
===========================================================================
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

#include "game/shr_names.h"

// NPC for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/NPC.cpp and codemp/game/NPC.c.

#include "game/g_npcshared.h"

// Burning NPCs roll the fire out (2026-11-26, after OpenJK-SWGL's active fire effect, where a roll ends the fire).
// The burn code (wp_saber.cpp / w_saber.c G_BurnPutOut) already puts the fire out when a burning character rolls or
// wades in; an NPC on fire that has a roll now does one: run + crouch + dash, held 400 ms, at most every 1.5 s.
static int npc_burn_roll_until[MAX_GENTITIES];
static int npc_burn_roll_next[MAX_GENTITIES];

static void NPC_BurnRoll(gentity_t* self, usercmd_t* cmd)
{
	const int n = self ? self->s.number : 0;

	if (!self || !self->client || n < 0 || n >= MAX_GENTITIES || self->health <= 0
		|| !(self->client->ps.PlayerEffectFlags & 1 << PEF_BURNING))
	{
		return;
	}
	if (npc_burn_roll_next[n] - level.time > 1500 || npc_burn_roll_until[n] - level.time > 400)
	{
		npc_burn_roll_next[n] = npc_burn_roll_until[n] = 0; // a new map / loaded game
	}
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE || PM_InRoll(&self->client->ps) || self->waterlevel >= 2
		|| !SHR_HasAnimation(self, BOTH_ROLL_F))
	{
		return;
	}
	if (npc_burn_roll_until[n] <= level.time)
	{
		if (npc_burn_roll_next[n] > level.time)
		{
			return;
		}
		npc_burn_roll_until[n] = level.time + 400;
		npc_burn_roll_next[n] = level.time + 1500;
	}
	cmd->forwardmove = 127;
	cmd->rightmove = 0;
	cmd->upmove = -127;
	cmd->buttons &= ~BUTTON_WALKING;
	cmd->buttons |= BUTTON_DASH;
}

// NPCs and bots keep out of a laid det pack's blast (2026-12-03). Any det pack but their own (a teammate's blows
// up just the same): inside its splash radius plus a margin the move is turned straight away from it, unless a wall
// is between them. Called for NPCs (NPC_ExecuteBState, both games) and MP bots (ai_main.c BotUpdateInput).
#define DETPACK_AVOID_MARGIN	64.0f
#define DETPACK_CACHE_MAX		32
static int detpack_cache_time = -1;
static int detpack_cache_num;
static int detpack_cache[DETPACK_CACHE_MAX];

static void G_DetPackCacheUpdate(void)
{
	int i, num;

	if (detpack_cache_time == level.time)
	{
		return;
	}
	detpack_cache_time = level.time;
	detpack_cache_num = 0;
	num = SHR_num_entities;
	for (i = 0; i < num && detpack_cache_num < DETPACK_CACHE_MAX; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent->inuse && !ent->client && ent->s.weapon == WP_DET_PACK && ent->classname
			&& !Q_stricmp(ent->classname, "detpack"))
		{
			detpack_cache[detpack_cache_num++] = i;
		}
	}
}

void G_DetPackAvoidMove(gentity_t* self, usercmd_t* cmd)
{
	const gentity_t* best = NULL;
	float best_dist = 0.0f;
	int i;
	vec3_t away, ang, fwd, right;
	trace_t tr;

	if (!self || !self->client || self->health <= 0 || !cmd)
	{
		return;
	}
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		// in the air: nothing to steer
		return;
	}

	G_DetPackCacheUpdate();
	for (i = 0; i < detpack_cache_num; i++)
	{
		const gentity_t* det = &g_entities[detpack_cache[i]];
		const gentity_t* owner;
		vec3_t d;
		float dist, radius;

		if (!det->inuse || det->s.weapon != WP_DET_PACK)
		{
			continue;
		}
#ifdef SP_GAME
		owner = det->activator ? det->activator : det->owner; // a stuck charge keeps its owner in activator
#else
		owner = det->parent;
#endif
		if (owner == self)
		{
			continue;
		}
		radius = (det->splashRadius > 0 ? det->splashRadius : 200) + DETPACK_AVOID_MARGIN;
		VectorSubtract(SHR_ORG(self), SHR_ORG(det), d);
		if (fabs(d[2]) > radius)
		{
			continue;
		}
		d[2] = 0;
		dist = VectorLength(d);
		if (dist >= radius || best && dist >= best_dist)
		{
			continue;
		}
		best = det;
		best_dist = dist;
	}
	if (!best)
	{
		return;
	}

	SHR_Trace(&tr, SHR_ORG(self), NULL, NULL, SHR_ORG(best), self->s.number, MASK_SOLID);
	if (tr.fraction < 1.0f && tr.entityNum != best->s.number)
	{
		// a wall shields him from it
		return;
	}

	VectorSubtract(SHR_ORG(self), SHR_ORG(best), away);
	away[2] = 0;
	if (VectorNormalize(away) < 1.0f)
	{
		// right on top of it: any way out
		VectorSet(away, 1, 0, 0);
	}
	VectorSet(ang, 0, self->client->ps.viewangles[YAW], 0);
	AngleVectors(ang, fwd, right, NULL);
	{
		const float f = DotProduct(away, fwd);
		const float r = DotProduct(away, right);
		const float big = fabs(f) > fabs(r) ? fabs(f) : fabs(r);
		const float scale = big > 0.01f ? 127.0f / big : 127.0f;

		cmd->forwardmove = (signed char)(f * scale);
		cmd->rightmove = (signed char)(r * scale);
		cmd->buttons &= ~BUTTON_WALKING; // run
	}
}

static void NPC_AvoidDetPacks(void)
{
	if (!NPCS.NPC || !NPCS.NPCInfo || NPCS.NPCInfo->behaviorState == BS_CINEMATIC
		|| NPCS.NPC->client && NPCS.NPC->client->NPC_class == CLASS_VEHICLE)
	{
		return;
	}
	G_DetPackAvoidMove(NPCS.NPC, &NPCS.ucmd);
}

// (2026-12-22) A script hides the actors of a later scene (SET_INVISIBLE) but leaves them on the map. Who had picked such
// an actor as his enemy while he was still seen went on fighting him: md_egg2_jedi's Grievous struck and shot at an
// Obi-Wan nobody saw instead of the player. A hidden figure is no enemy any more: pick another one. Left alone: an enemy
// a script has locked, who rides hidden inside a vehicle, creatures with a victim in their mouth, the scenes' actors.
static void NPC_DropHiddenEnemy(void)
{
	const gentity_t* enemy = NPCS.NPC ? NPCS.NPC->enemy : NULL;

	if (!enemy || !enemy->inuse || !enemy->client || enemy->s.number < MAX_CLIENTS || !(enemy->s.eFlags & EF_NODRAW)
		|| enemy->s.m_iVehicleNum || !NPCS.NPC->client || !NPCS.NPCInfo || NPCS.NPCInfo->behaviorState == BS_CINEMATIC
		|| NPCS.NPC->SHR_svFlags & SVF_LOCKEDENEMY || NPCS.NPC->client->NPC_class == CLASS_RANCOR
		|| NPCS.NPC->client->NPC_class == CLASS_WAMPA || NPCS.NPC->client->NPC_class == CLASS_SAND_CREATURE)
	{
		return;
	}
	G_ClearEnemy(NPCS.NPC);
}

//
// NPC.cpp - generic functions
//

#include "game/b_local.h"
#ifdef SP_GAME
#include "threads/q_profile.h"
#include "game/anims.h"
#include "game/g_functions.h"
#include "game/say.h"
#include "game/Q3_Interface.h"
#include "game/g_vehicles.h"
#include "game/g_pazaak.h"
#include "cgame/cg_local.h"
#include "game/bstate.h"
#include "game/b_public.h"
#include <string.h>
#include <cassert>
#include <cmath>
#include "game/ai.h"
#include "game/bg_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/statindex.h"
#include "game/surfaceflags.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <icarus/IcarusInterface.h>
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
extern void NPC_BSNoClip();
extern void NPC_ApplyRoff();
extern void NPC_CheckPlayerAim();
extern void NPC_CheckAllClear();
extern void Mark1_dying(gentity_t* self);
extern void NPC_BSCinematic();
extern void Boba_Update();
extern bool Boba_Flee();
extern bool Boba_Tactics();
extern void deka_bubble_shield_update();
extern void NPC_BSGM_Default();

//Local Variables
// ai debug cvars
cvar_t* debugNPCAI; // used to print out debug info about the bot AI
cvar_t* debugNPCFreeze; // set to disable bot ai and temporarily freeze them in place
cvar_t* debugNPCName;
cvar_t* d_saberCombat;
cvar_t* d_JediAI;
cvar_t* d_combatinfo;
cvar_t* d_noGroupAI;
cvar_t* d_asynchronousGroupAI;
cvar_t* d_slowmodeath;
cvar_t* g_longLeapCinematic;
cvar_t* d_slowmoaction;
cvar_t* d_SaberactionInfo;
cvar_t* d_blockinfo;
cvar_t* d_attackinfo;
cvar_t* d_saberinfo;

gentity_t* NPC;
#else
#include "game/anims.h"
#include "game/say.h"
#include "game/Q3_Interface.h"
#include "game/ai.h"
#include "game/bg_weapons.h"
#include <math.h>

extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void NPC_BSNoClip(void);
extern void NPC_ApplyRoff(void);
extern void Mark1_dying(gentity_t* self);
extern void NPC_BSCinematic(void);
extern void NPC_BSGM_Default(void);
extern void Boba_Update(void);
extern qboolean Boba_Flee(void);
extern qboolean Boba_TacticsLocked(void);

//Local Variables
npcStatic_t NPCS;
#endif
gNPC_t* NPCInfo;
gclient_t* client;
usercmd_t ucmd;
visibility_t enemyVisibility;

#ifdef SP_GAME
// NPC code shared with the MP game (shared/game/*.c) reaches the globals above as NPCS.NPC etc.
#include "game/g_npcshared.h"
npcSharedStatic_t NPCS = { NPC, NPCInfo, client, ucmd, enemyVisibility };

static bState_t G_CurrentBState(gNPC_t* g_npc);

qboolean NPC_EntityIsBreakable(const gentity_t* ent)
{
	if (ent
		&& ent->inuse
		&& ent->takedamage
		&& ent->classname
		&& ent->classname[0]
		&& ent->s.eType != ET_INVISIBLE
		&& ent->s.eType != ET_PLAYER
		&& !ent->client
		&& G_EntIsBreakable(ent->s.number, ent)
		&& !EntIsGlass(ent)
		&& ent->health > 0
		&& !(ent->svFlags & SVF_PLAYER_USABLE))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc)
{
	if (!npc)
	{
		return qfalse;
	}

	if (self && self->client && NPC_EntityIsBreakable(npc) && npc->health > 0)
	{
		return qtrue;
	}

	if (npc->s.eType == ET_PLAYER)
	{
		if (npc->health <= 0 && (npc->client && npc->client->ps.stats[STAT_HEALTH] <= 0))
		{
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}

	return qtrue;
}
#else
void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
void pitch_roll_for_slope(gentity_t* forwhom, vec3_t pass_slope);
#endif

extern void GM_Dying(gentity_t* self);

#ifndef SP_GAME
extern void NPC_BehaviorSet_HazardTroop(int b_state);
qboolean NPC_IsTrooper(const gentity_t* self)
{
	return self && self->NPC && self->s.weapon && !!(self->NPC->scriptFlags & SCF_NO_GROUPS);
}

// dead droid bodies (G_DroidCorpseDisintegrate): when the body in this slot died, and when DeadThink last ran for it
// (a gap means a new body in the slot)
static int droidDeadSince[MAX_GENTITIES], droidDeadLast[MAX_GENTITIES];

extern void G_JoltRagBox(gentity_t* ent, qboolean fresh); // g_ragphys.c

// (2026-12-23) as SP: a body's box ends 4 above the eyes, where they lie, but never below -8. renderInfo.eyePoint is here
// always the eye height of somebody who stands (w_saber.c) and Pmove gives a dead NPC the standing box, so an unseen box as
// high as he had stood was left over every body: whoever aimed across it aimed at the box, and a gun in it did not shoot
// from its muzzle
static float NPC_BodyTop(gentity_t* ent)
{
	const renderInfo_t* ri = &ent->client->renderInfo;
	float eyes = ri->eyePoint[2];

	if (ent->ghoul2 && ri->lastG2 == ent->ghoul2 && ri->headBolt >= 0)
	{
		vec3_t head = { 0 };

		G_GetBoltPosition(ent, ri->headBolt, head, 0);
		if (head[2] < eyes)
		{
			eyes = head[2];
		}
	}
	const float top = eyes - ent->r.currentOrigin[2] + 4.0f;
	return top < -8.0f ? -8.0f : top;
}
#endif

static void CorpsePhysics(gentity_t* self)
{
	// run the bot through the server like it was a real client
#ifdef SP_GAME
	memset(&ucmd, 0, sizeof ucmd);
	ClientThink(self->s.number, &ucmd);
#else
	memset(&NPCS.ucmd, 0, sizeof NPCS.ucmd);
	ClientThink(self->s.number, &NPCS.ucmd);
#endif
	VectorCopy(self->s.origin, self->s.origin2);
#ifndef SP_GAME
	self->r.maxs[2] = NPC_BodyTop(self); // (Pmove: the standing box again)
	G_JoltRagBox(self, qtrue); // (a ragdoll of the physics: and its parts)
#endif

	if (self->client->NPC_class == CLASS_GALAKMECH)
	{
		GM_Dying(self);
	}

	//FIXME: match my pitch and roll for the slope of my groundPlane
#ifdef SP_GAME
	qboolean sloped = qfalse;
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !(self->flags & FL_DISINTEGRATED))
	{
		//on the ground
		//FIXME: check 4 corners
		pitch_roll_for_slope(self);
		sloped = qtrue;
	}

	if (self->client->NPC_class == CLASS_PROBE && self->health <= 0 && !G_ForceCrushed(self)) // (crushed: G_ForceCrushBox)
	{
		// a dead probe droid has no death anim: it tips over onto its side over 0.7 s (DH 2026-11-16)
		float t = static_cast<float>(level.time - self->s.time) / 700.0f;
		if (t < 0.0f)
		{
			t = 0.0f;
		}
		else if (t > 1.0f)
		{
			t = 1.0f;
		}
		const float tip = 80.0f * t * t;
		self->client->ps.viewangles[ROLL] = (sloped ? self->client->ps.viewangles[ROLL] : 0.0f) + tip;
#else
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !(self->s.eFlags & EF_DISINTEGRATION))
	{
		//on the ground
		//FIXME: check 4 corners
		pitch_roll_for_slope(self, NULL);
#endif
	}

	if (eventClearTime == level.time + ALERT_CLEAR_TIME)
	{
		//events were just cleared out so add me again
		if (!(self->client->ps.eFlags & EF_NODRAW))
		{
			AddSightEvent(self->enemy, self->SHR_currentOrigin, 384, AEL_DISCOVERED, 0.0f);
		}
	}

#ifdef SP_GAME
	if (level.time - self->s.time > 3000)
	{
		//been dead for 3 seconds
		if (!debug_subdivision->integer && !g_saberRealisticCombat->integer)
		{
			//can't be dismembered once dead
			if (self->client->NPC_class != CLASS_PROTOCOL)
			{
				self->client->dismembered = true;
			}
		}
	}
#endif

	if (level.time - self->s.time > 5000)
	{
		//don't turn "nonsolid" until 5 seconds after actual death (the living walk through it at once: CONTENTS_FIGUREMOVE)
		if (self->client->NPC_class != CLASS_MARK1 && self->client->NPC_class != CLASS_INTERROGATOR)
			// The Mark1 & Interrogator stays solid.
		{
			self->SHR_contents = CONTENTS_CORPSE;
		}

		if (self->message)
		{
			self->SHR_contents |= CONTENTS_TRIGGER;
		}
	}
	}

/*
----------------------------------------
NPC_RemoveBody

Determines when it's ok to ditch the corpse
----------------------------------------
*/
#ifdef SP_GAME
constexpr auto REMOVE_DISTANCE = 128;
#define REMOVE_DISTANCE_SQR (REMOVE_DISTANCE * REMOVE_DISTANCE)
extern qboolean InFOVFromPlayerView(const gentity_t * ent, int hFOV, int vFOV);

// corpse removal: true while the player could see this body (or body part), so it is only removed out of view
qboolean G_CorpseSeenByPlayer(const gentity_t * ent)
{
	gentity_t* player = &g_entities[0];
	if (!ent || !player->inuse || !player->client)
	{
		return qfalse;
	}
	if (DistanceSquared(player->currentOrigin, ent->currentOrigin) <= REMOVE_DISTANCE_SQR)
	{
		return qtrue;
	}
	if (InFOVFromPlayerView(ent, 110, 90) && NPC_ClearLOS(player, ent->currentOrigin)) // generous FOV check
	{
		return qtrue;
	}
	return qfalse;
}
#else
#define REMOVE_DISTANCE		128
#define REMOVE_DISTANCE_SQR (REMOVE_DISTANCE * REMOVE_DISTANCE)

extern float DistancetoClosestPlayer(vec3_t position, int enemy_team);
extern qboolean InPlayersFOV(vec3_t position, int enemy_team, int h_fov, int v_fov, qboolean check_clear_los);

// (2026-12-16) SP's G_CorpseSeenByPlayer: true while a player could see this body (closer than 128, or in his view with
// a clear line), so it is only removed out of view - any team's body, as SP
static qboolean G_CorpseSeenByPlayer(gentity_t * ent)
{
	if (!ent)
	{
		return qfalse;
	}
	if (DistancetoClosestPlayer(ent->r.currentOrigin, -1) <= REMOVE_DISTANCE)
	{
		return qtrue;
	}
	return InPlayersFOV(ent->r.currentOrigin, -1, 110, 90, qtrue); // generous FOV check
}
#endif

qboolean G_OkayToRemoveCorpse(gentity_t * self)
{
	//if we're still on a vehicle, we won't remove ourselves until we get ejected
	if (self->client && self->client->NPC_class != CLASS_VEHICLE && self->s.m_iVehicleNum != 0)
	{
		Vehicle_t* p_veh = g_entities[self->s.m_iVehicleNum].m_pVehicle;
		if (p_veh)
		{
#ifdef SP_GAME
			if (!p_veh->m_pVehicleInfo->Eject(p_veh, self, qtrue))
			{
				//dammit, still can't get off the vehicle...
				return qfalse;
			}
		}
		else
		{
			assert(0);
#else
			// eject this corpse (as SP does), not the pilot: a dead passenger/droid ejected the live pilot,
			// and with no pilot it passed NULL
			if (!p_veh->m_pVehicleInfo->Eject(p_veh, (bgEntity_t*)self, qtrue))
			{
				//dammit, still can't get off the vehicle...
				return qfalse;
			}
		}
		else
		{
#endif
			//racc - this is bad.  We're on a vehicle, but the vehicle doesn't exist.
			//assert(0);
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_RED"ERROR: Dead pilot's vehicle removed while corpse was riding it (pilot: %s)???\n", self->targetname);
#endif
		}
	}

	if (self->message)
	{
		//I still have a key
		return qfalse;
	}

#ifdef SP_GAME
	if (IIcarusInterface::GetIcarus()->IsRunning(self->m_iIcarusID))
	{
		//still running a script
		return qfalse;
	}

	if (self->activator
		&& self->activator->client
		&& (self->activator->client->ps.eFlags & EF_HELD_BY_RANCOR
			|| self->activator->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
			|| self->activator->client->ps.eFlags & EF_HELD_BY_WAMPA))
	{
		//still holding a victim?
		return qfalse;
	}

	if (self->client
		&& (self->client->ps.eFlags & EF_HELD_BY_RANCOR
			|| self->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
			|| self->client->ps.eFlags & EF_HELD_BY_WAMPA))
	{
		//being held by a creature
		return qfalse;
	}

	if (self->client
		&& self->client->ps.heldByClient < ENTITYNUM_WORLD)
	{
#else
	if (trap->ICARUS_IsRunning(self->s.number))
	{
		//still running a script
		return qfalse;
	}

	if (self->activator
		&& self->activator->client
		&& self->activator->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		//still holding a victim?
		return qfalse;
	}

	if (self->client
		&& self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		//being held by a creature
		return qfalse;
	}

	if (self->client
		&& self->client->ps.heldByClient)
	{
#endif
		//being dragged
		return qfalse;
	}

	//okay, well okay to remove us...?
	return qtrue;
	}

void NPC_RemoveBody(gentity_t * ent)
{
	ent->nextthink = level.time + FRAMETIME / 2;

	//run physics at 20fps
	CorpsePhysics(ent);

	if (ent->NPC->nextBStateThink <= level.time)
	{
#ifdef SP_GAME
		//run logic at 10 fps
		if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
		{
			IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
		}
#else
		//racc - run logic at 20fps
		trap->ICARUS_MaintainTaskManager(ent->s.number);
#endif
		ent->NPC->nextBStateThink = level.time + FRAMETIME;

		if (!G_OkayToRemoveCorpse(ent))
		{
			return;
		}

		// I don't consider this a hack, it's creative coding . . .
		// I agree, very creative... need something like this for ATST and GALAKMECH too!
		if (ent->client->NPC_class == CLASS_MARK1)
		{
			Mark1_dying(ent);
		}

		// Since these blow up, remove the bounding box.
		if (ent->client->NPC_class == CLASS_REMOTE
			|| ent->client->NPC_class == CLASS_SENTRY
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_INTERROGATOR
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_MARK2)
		{
			G_FreeEntity(ent);
			return;
		}

#ifdef SP_GAME
		//FIXME: don't ever inflate back up?
		ent->maxs[2] = ent->client->renderInfo.eyePoint[2] - ent->currentOrigin[2] + 4;
		if (ent->maxs[2] < -8)
		{
			ent->maxs[2] = -8;
		}
#else
		ent->r.maxs[2] = NPC_BodyTop(ent);
#endif

		if (ent->NPC->aiFlags & NPCAI_HEAL_ROSH)
		{
			//kothos twins' bodies are never removed
			return;
		}

		if (ent->client->NPC_class == CLASS_GALAKMECH)
		{
			//never disappears
			return;
		}

		if (ent->NPC && ent->NPC->timeOfDeath <= level.time)
		{
			ent->NPC->timeOfDeath = level.time + 1000;

			// only remove bodies the player can't see (any team)
			// only remove bodies no player can see (any team, as SP - 2026-12-16)
			ent->nextthink = level.time + FRAMETIME; // try back in a second
			if (G_CorpseSeenByPlayer(ent))
			{
				return;
			}

#ifdef SP_GAME
			//FIXME: there are some conditions - such as heavy combat - in which we want
			//			to remove the bodies... but in other cases it's just weird, like
			//			when they're right behind you in a closed room and when they've been
			//			placed as dead NPCs by a designer...
			//			For now we just assume that a corpse with no enemy was
			//			placed in the map as a corpse
			if (ent->enemy)
			{
#else
				{
#endif
					if (ent->client && ent->client->ps.saberEntityNum > 0 && ent->client->ps.saberEntityNum <
						ENTITYNUM_WORLD)
					{
						gentity_t* saberent = &g_entities[ent->client->ps.saberEntityNum];
						if (saberent)
						{
							G_FreeEntity(saberent);
						}
					}
					G_FreeEntity(ent);
				}
			}
		}
	}

#ifdef SP_GAME
/*
----------------------------------------
NPC_RemoveBody

Determines when it's ok to ditch the corpse
----------------------------------------
*/

// DH 2026-12-02: a droid that was cut apart by a saber stays lying like any cut body (g_droidCutStays 1; 0 = it
// disintegrates / goes at once, as before). A droid that died whole is not meant.
static qboolean G_DroidCutStays(const gentity_t * ent)
{
	static cvar_t* droid_cut_stays = nullptr;
	if (!droid_cut_stays)
	{
		droid_cut_stays = gi.cvar("g_droidCutStays", "1", CVAR_ARCHIVE);
	}
	return static_cast<qboolean>(ent && (droid_cut_stays->integer && ent->saberSliceCount > 0 || G_ForceCrushed(ent)));
}
#endif

/*
----------------------------------------
NPC_RemoveBody

Determines when it's ok to ditch the corpse
----------------------------------------
*/

static int BodyRemovalPadTime(const gentity_t * ent)
{
#ifdef SP_GAME
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");
#endif
	int time = 0;

	if (!ent || !ent->client)
		return 0;

#ifdef SP_GAME
	if (G_DroidCutStays(ent))
	{
#else
	if (g_droidCutStays.integer && ent->saberSliceCount > 0 || G_ForceCrushed(ent))
	{
#endif
		// (a mouse, a gonk, an astromech: their body's time is 0 below - cut apart they lie as long as any other body)
		// a droid that a saber has cut apart stays lying like any cut body (a mouse, a gonk, an astromech: their body's
		// time is 0 below) - DH 2026-12-02, as SP
		return SHR_CVAR(g_corpseRemovalTime).integer <= 0 ? Q3_INFINITE : SHR_CVAR(g_corpseRemovalTime).integer * 1000;
	}

	// team no longer indicates species/race, so in this case we'd use NPC_class, but
	switch (ent->client->NPC_class)
	{
	case CLASS_MOUSE:
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		time = 0;
#ifdef SP_GAME
		break;
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
		if (strcmp(s, "md_gb_jedi") == 0
			|| strcmp(s, "md_gb_sith") == 0
			|| strcmp(s, "md_ga_jedi") == 0
			|| strcmp(s, "md_ga_sith") == 0)
		{
			time = 3000;
		}
		else
		{
			if (g_corpseRemovalTime->integer <= 0)
			{
				time = Q3_INFINITE;
			}
			else
			{
				time = g_corpseRemovalTime->integer * 1000;
			}
		}
#endif
		break;
	default:
		// never go away
		if (SHR_CVAR(g_corpseRemovalTime).integer <= 0)
		{
			time = Q3_INFINITE;
		}
		else
		{
			time = SHR_CVAR(g_corpseRemovalTime).integer * 1000;
		}
		break;
	}

	return time;
	}

/*
----------------------------------------
NPC_RemoveBodyEffect

Effect to be applied when ditching the corpse
----------------------------------------
*/
static void NPC_RemoveBodyEffect(void)
{
	if (!NPCS.NPC || !NPCS.NPC->client || NPCS.NPC->s.eFlags & EF_NODRAW)
		return;

	// team no longer indicates species/race, so in this case we'd use NPC_class, but

	// stub code
	switch (NPCS.NPC->client->NPC_class)
	{
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_INTERROGATOR:
	case CLASS_ATST:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
		break;
	default:
		break;
	}
}

#ifdef SP_GAME
/*
====================================================================
void pitch_roll_for_slope (edict_t *forwhom, vec3_t *slope, vec3_t storeAngles )

MG

This will adjust the pitch and roll of a monster to match
a given slope - if a non-'0 0 0' slope is passed, it will
use that value, otherwise it will use the ground underneath
the monster.  If it doesn't find a surface, it does nothinh\g
and returns.
====================================================================
*/

void pitch_roll_for_slope(gentity_t * forwhom, vec3_t pass_slope, vec3_t store_angles, const qboolean keep_pitch)
{
#else
/*
====================================================================
void pitch_roll_for_slope( gentity_t *forwhom, vec3_t pass_slope )

MG

This will adjust the pitch and roll of a monster to match
a given slope - if a non-'0 0 0' slope is passed, it will
use that value, otherwise it will use the ground underneath
the monster.  If it doesn't find a surface, it does nothing
and returns.
====================================================================
*/

void pitch_roll_for_slope(gentity_t * forwhom, vec3_t pass_slope)
{
#endif
	vec3_t slope = { 0 };
	vec3_t nvf = { 0 }, ovf = { 0 }, ovr = { 0 }, new_angles = { 0, 0, 0 };

	//if we don't have a slope, get one
	if (!pass_slope || VectorCompare(vec3_origin, pass_slope))
	{
		vec3_t endspot = { 0 };
		vec3_t startspot = { 0 };
		trace_t trace = { qfalse };

		VectorCopy(forwhom->SHR_currentOrigin, startspot);
		startspot[2] += forwhom->SHR_mins[2] + 4;
		VectorCopy(startspot, endspot);
		endspot[2] -= 300;
		SHR_Trace(&trace, forwhom->SHR_currentOrigin, vec3_origin, vec3_origin, endspot, forwhom->s.number, MASK_SOLID);

		if (trace.fraction >= 1.0)
			return;

		if (VectorCompare(vec3_origin, trace.plane.normal))
			return;

		VectorCopy(trace.plane.normal, slope);
	}
	else
	{
		VectorCopy(pass_slope, slope);
	}

#ifdef SP_GAME
	float old_pitch = 0;
	if (forwhom->client && forwhom->client->NPC_class == CLASS_VEHICLE)
	{
		//special code for vehicles
		const Vehicle_t* p_veh = forwhom->m_pVehicle;

		vec3_t tempAngles{};
		tempAngles[PITCH] = tempAngles[ROLL] = 0;
		tempAngles[YAW] = p_veh->m_vOrientation[YAW];
		AngleVectors(tempAngles, ovf, ovr, nullptr);
	}
	else
	{
		old_pitch = forwhom->currentAngles[PITCH];
#endif
		AngleVectors(forwhom->SHR_currentAngles, ovf, ovr, NULL);

#ifdef SP_GAME
	}
#endif

	vectoangles(slope, new_angles);
	float pitch = new_angles[PITCH] + 90;
#ifdef SP_GAME
	if (keep_pitch)
	{
		pitch += old_pitch;
	}
#endif
	new_angles[ROLL] = new_angles[PITCH] = 0;

	AngleVectors(new_angles, nvf, NULL, NULL);

	float mod = DotProduct(nvf, ovr);

	if (mod < 0)
		mod = -1;
	else
		mod = 1;

	const float dot = DotProduct(nvf, ovf);

#ifdef SP_GAME
	if (store_angles)
	{
		store_angles[PITCH] = dot * pitch;
		store_angles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
	}
	else if (forwhom->client)
	{
#else
	if (forwhom->client)
	{
#endif
		forwhom->client->ps.viewangles[PITCH] = dot * pitch;
		forwhom->client->ps.viewangles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
		const float oldmins2 = forwhom->SHR_mins[2];
		forwhom->SHR_mins[2] = -24 + 12 * fabs(forwhom->client->ps.viewangles[PITCH]) / 180.0f;
		//FIXME: if it gets bigger, move up
		if (oldmins2 > forwhom->SHR_mins[2])
		{
			//our mins is now lower, need to move up
			//FIXME: trace?
			forwhom->client->ps.origin[2] += oldmins2 - forwhom->SHR_mins[2];
			forwhom->SHR_currentOrigin[2] = forwhom->client->ps.origin[2];
			SHR_LinkEntity(forwhom);
		}
	}
	else
	{
		forwhom->SHR_currentAngles[PITCH] = dot * pitch;
		forwhom->SHR_currentAngles[ROLL] = (1 - Q_fabs(dot)) * pitch * mod;
	}
	}

/*
----------------------------------------
Dead droids (DH 2026-11-16): a droid body the player keeps looking at disintegrates (disruptor effect) about
2-3 s after it died; out of view it is still removed as before. Galak's mech and placed/scripted bodies are left.
----------------------------------------
*/
qboolean G_IsDroidClass(const int npc_class)
{
	switch (npc_class)
	{
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
		return qtrue;
	default:
		return qfalse;
	}
}

#ifdef SP_GAME
static void G_FreeDroidCorpse(gentity_t * ent)
{
	if (ent->client)
	{
		if (ent->client->ps.saberEntityNum > 0 && ent->client->ps.saberEntityNum < ENTITYNUM_WORLD)
		{
			G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
			ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
		}
		ent->client->ps.eFlags |= EF_NODRAW; // (no client: nothing to hide, C6011)
	}
	// freed on its next think, as DeadThink's own removal does (NPC_Think still uses the NPC data this frame)
	ent->e_ThinkFunc = thinkF_G_FreeEntity;
	ent->nextthink = level.time + FRAMETIME;
}

// true when the body is being removed (skip the rest of DeadThink)
static qboolean G_DroidCorpseDisintegrate(gentity_t * ent)
{
	if (!ent->client || !ent->NPC || !G_IsDroidClass(ent->client->NPC_class) || ent->client->ps.eFlags & EF_NODRAW)
	{
		return qfalse;
	}
	if (G_DroidCutStays(ent) && !(ent->flags & FL_DISINTEGRATED))
	{
		return qfalse; // cut apart by a saber: its halves lie, it is removed like any other body (DH 2026-12-02)
	}
	if (ent->flags & FL_DISINTEGRATED)
	{
		// the disintegration has played (2 s): remove the body even if the player still looks at that spot
		if (level.time >= ent->NPC->timeOfDeath && G_OkayToRemoveCorpse(ent))
		{
			G_FreeDroidCorpse(ent);
			return qtrue;
		}
		return qfalse;
	}
	// 2-3 s after death, a little different per body so a row of droids doesn't go all at once
	const int delay = 2000 + ent->s.number * 397 % 1001;
	if (level.time - ent->s.time < delay || ent->NPC->aiFlags & NPCAI_HEAL_ROSH || !G_OkayToRemoveCorpse(ent)
		|| !G_CorpseSeenByPlayer(ent))
	{
		return qfalse;
	}

	ent->flags |= FL_DISINTEGRATED;
	ent->svFlags |= SVF_BROADCAST;
	gentity_t* tent = G_TempEntity(ent->currentOrigin, EV_DISINTEGRATION);
	tent->s.eventParm = PW_DISRUPTION;
	tent->svFlags |= SVF_BROADCAST;
	tent->owner = ent;
	if (ent->playerModel >= 0)
	{
		gi.G2API_PauseBoneAnimIndex(&ent->ghoul2[ent->playerModel], ent->rootBone, cg.time);
		gi.G2API_PauseBoneAnimIndex(&ent->ghoul2[ent->playerModel], ent->motionBone, cg.time);
		gi.G2API_PauseBoneAnimIndex(&ent->ghoul2[ent->playerModel], ent->lowerLumbarBone, cg.time);
	}
	ent->SHR_contents = 0;
	ent->maxs[2] = -8;
	ent->NPC->timeOfDeath = level.time + 2000; // the cgame's disruptor effect length
	return qfalse;
}
#else
#define DROID_CORPSE_NONE 0 // not a droid body we handle: DeadThink as before
#define DROID_CORPSE_GONE 1 // being removed: skip the rest of DeadThink
#define DROID_CORPSE_HOLD 2 // keep the body for now: skip DeadThink's own removal

static qboolean G_DroidCorpseDisintegrate(gentity_t * ent)
{
	int* deadSince = droidDeadSince;
	int* deadLast = droidDeadLast;
	const int num = ent->s.number;

	if (num < 0 || num >= MAX_GENTITIES || !ent->client || !ent->NPC || !G_IsDroidClass(ent->client->NPC_class)
		|| ent->client->ps.eFlags & EF_NODRAW)
	{
		return DROID_CORPSE_NONE;
	}
	if ((g_droidCutStays.integer && ent->saberSliceCount > 0 || G_ForceCrushed(ent)) && !(ent->client->ps.eFlags & EF_DISINTEGRATION))
	{
		return DROID_CORPSE_NONE; // cut apart by a saber: its halves lie, it is removed like any other body (DH 2026-12-02)
	}
	if (!deadSince[num] || deadLast[num] < level.time - 1000 || deadSince[num] > level.time)
	{
		deadSince[num] = level.time;
	}
	deadLast[num] = level.time;

	if (ent->client->ps.eFlags & EF_DISINTEGRATION)
	{
		// the cgame shows the disintegration for 1.5 s, then the body goes
		if (level.time >= ent->NPC->timeOfDeath && G_OkayToRemoveCorpse(ent))
		{
			if (ent->client->ps.saberEntityNum > 0 && ent->client->ps.saberEntityNum < ENTITYNUM_WORLD)
			{
				G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
				ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
			}
			deadSince[num] = 0;
			ent->client->ps.eFlags |= EF_NODRAW;
			ent->think = G_FreeEntity;
			ent->nextthink = level.time + FRAMETIME;
			return DROID_CORPSE_GONE;
		}
		return DROID_CORPSE_HOLD;
	}
	if (ent->NPC->aiFlags & NPCAI_HEAL_ROSH || !G_OkayToRemoveCorpse(ent))
	{
		return DROID_CORPSE_NONE;
	}
	// 2-3 s after death, a little different per body so a row of droids doesn't go all at once
	if (level.time - deadSince[num] < 2000 + num * 397 % 1001)
	{
		return DROID_CORPSE_HOLD;
	}
	ent->client->ps.eFlags |= EF_DISINTEGRATION;
	VectorCopy(ent->client->ps.origin, ent->client->ps.lastHitLoc);
	VectorClear(ent->client->ps.velocity);
	ent->SHR_contents = 0;
	ent->NPC->timeOfDeath = level.time + 1500;
	return DROID_CORPSE_HOLD;
}
#endif

/*
----------------------------------------
DeadThink
----------------------------------------
*/
static void DeadThink(void)
{
#ifdef SP_GAME
	if (G_DroidCorpseDisintegrate(NPC))
	{
		return;
	}
	trace_t trace = { qfalse };
	//HACKHACKHACKHACKHACK
	//We should really have a seperate G2 bounding box (seperate from the physics bbox) for G2 collisions only
	//FIXME: don't ever inflate back up?
	//GAH!  With Ragdoll, they get stuck in the ceiling
	const float old_maxs2 = SHR_NPC->SHR_maxs[2];
	NPC->maxs[2] = NPC->client->renderInfo.eyePoint[2] - NPC->currentOrigin[2] + 4;
	if (NPC->maxs[2] < -8)
	{
		NPC->maxs[2] = -8;
	}
#else
	trace_t trace = { 0 };

	const int droid_corpse = G_DroidCorpseDisintegrate(NPCS.NPC);	if (droid_corpse == DROID_CORPSE_GONE)
	{
		return;
	}

	const float old_maxs2 = SHR_NPC->SHR_maxs[2];

	NPCS.NPC->r.maxs[2] = NPC_BodyTop(NPCS.NPC);
#endif
	if (SHR_NPC->SHR_maxs[2] > old_maxs2)
	{
		//inflating maxs, make sure we're not inflating into solid
		SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, SHR_NPC->SHR_currentOrigin, SHR_NPC->s.number, SHR_NPC->clipmask);
		if (trace.allsolid)
		{
			//must be inflating
			SHR_NPC->SHR_maxs[2] = old_maxs2;
		}
	}

#ifdef SP_GAME
	if (level.time >= NPCInfo->timeOfDeath + BodyRemovalPadTime(NPC))
	{
		if (SHR_NPC->client->ps.eFlags & EF_NODRAW)
		{
			if (!IIcarusInterface::GetIcarus()->IsRunning(NPC->m_iIcarusID))
			{
#else
	//death anim done (or were given a specific amount of time to wait before removal), wait the requisite amount of time them remove
	if (droid_corpse != DROID_CORPSE_HOLD && level.time >= NPCS.NPCInfo->timeOfDeath + BodyRemovalPadTime(NPCS.NPC))
	{
		if (SHR_NPC->client->ps.eFlags & EF_NODRAW)
		{
			if (!trap->ICARUS_IsRunning(NPCS.NPC->s.number))
			{
#endif
				SHR_SET_THINK(SHR_NPC, G_FreeEntity);
				SHR_NPC->nextthink = level.time + FRAMETIME;
			}
		}
		else
		{
			if (G_CorpseSeenByPlayer(SHR_NPC))
			{
				// the player can see the body: check again in half a second (droids would vanish in view)
				// a player can see the body: check again in half a second (as SP's DeadThink, 2026-12-16)
				SHR_NPCInfo->timeOfDeath = level.time + 500 - BodyRemovalPadTime(SHR_NPC);
				CorpsePhysics(SHR_NPC);
				return;
			}
			// Start the body effect first, then delay 400ms before ditching the corpse
			NPC_RemoveBodyEffect();

			SHR_SET_THINK(SHR_NPC, NPC_RemoveBody);
			SHR_NPC->nextthink = level.time + FRAMETIME / 2;

			const class_t npc_class = SHR_NPC->client->NPC_class;
			// check for droids
#ifdef SP_GAME
			if (npc_class == CLASS_ATST || npc_class == CLASS_GONK ||
				npc_class == CLASS_INTERROGATOR || npc_class == CLASS_MARK1 ||
				npc_class == CLASS_MARK2 || npc_class == CLASS_MOUSE ||
				npc_class == CLASS_PROBE || npc_class == CLASS_PROTOCOL ||
				npc_class == CLASS_R2D2 || npc_class == CLASS_R5D2 ||
				npc_class == CLASS_SEEKER || npc_class == CLASS_SENTRY ||
				npc_class == CLASS_SBD || npc_class == CLASS_BATTLEDROID ||
				npc_class == CLASS_DROIDEKA || npc_class == CLASS_OBJECT ||
				npc_class == CLASS_ASSASSIN_DROID || npc_class == CLASS_SABER_DROID)
			{
#else
			if (npc_class == CLASS_SEEKER || npc_class == CLASS_PROBE || npc_class == CLASS_MOUSE ||
				npc_class == CLASS_SBD || npc_class == CLASS_BATTLEDROID || npc_class == CLASS_DROIDEKA ||
				npc_class == CLASS_GONK || npc_class == CLASS_R2D2 || npc_class == CLASS_R5D2 || npc_class ==
				CLASS_REMOTE ||
				npc_class == CLASS_MARK1 || npc_class == CLASS_MARK2 || npc_class == CLASS_PROTOCOL ||
				npc_class == CLASS_INTERROGATOR || npc_class == CLASS_ATST || npc_class == CLASS_SENTRY)
			{
#endif
				// special droid only behaviors
				SHR_NPC->client->ps.eFlags |= EF_NODRAW;
				SHR_NPCInfo->timeOfDeath = level.time + FRAMETIME * 8;
			}
#ifdef SP_GAME
			else
			{
				NPCInfo->timeOfDeath = level.time + FRAMETIME * 4;
			}
#else
			else
				NPCS.NPCInfo->timeOfDeath = level.time + FRAMETIME * 4;
#endif
			}
		return;
		}

	// If the player is on the ground and the resting position contents haven't been set yet...(BounceCount tracks the contents)
	if (SHR_NPC->bounceCount < 0 && SHR_NPC->s.groundEntityNum >= 0)
	{
		// if client is in a nodrop area, make him/her nodraw
		const int contents = SHR_NPC->bounceCount = SHR_PointContents(SHR_NPC->SHR_currentOrigin, -1);

		if (contents & CONTENTS_NODROP)
		{
			SHR_NPC->client->ps.eFlags |= EF_NODRAW;
		}
	}

	CorpsePhysics(SHR_NPC);
	}

/*
===============
SetNPCGlobals

local function to set globals used throughout the AI code
===============
*/
void SetNPCGlobals(gentity_t * ent)
{
	NPCS.NPC = ent;
	NPCS.NPCInfo = ent->NPC;
	NPCS.client = ent->client;
	memset(&NPCS.ucmd, 0, sizeof(usercmd_t));
}

#ifdef SP_GAME
gentity_t* saved_npc;
gNPC_t* saved_npc_info;
gclient_t* saved_client;
usercmd_t saved_ucmd;

void SaveNPCGlobals(void)
{
	saved_npc = NPC;
	saved_npc_info = NPCInfo;
	saved_client = client;
	memcpy(&saved_ucmd, &ucmd, sizeof(usercmd_t));
}

void RestoreNPCGlobals(void)
{
	NPC = saved_npc;
	NPCInfo = saved_npc_info;
	client = saved_client;
	memcpy(&ucmd, &saved_ucmd, sizeof(usercmd_t));
#else
npcStatic_t _saved_NPCS;

void SaveNPCGlobals(void)
{
	memcpy(&_saved_NPCS, &NPCS, sizeof _saved_NPCS);
}

void RestoreNPCGlobals(void)
{
	memcpy(&NPCS, &_saved_NPCS, sizeof _saved_NPCS);
#endif
}

//We MUST do this, other funcs were using NPC illegally when "self" wasn't the global NPC
void ClearNPCGlobals(void)
{
	NPCS.NPC = NULL;
	NPCS.NPCInfo = NULL;
	NPCS.client = NULL;
}

//===============
vec3_t NPCDEBUG_RED = { 1.0, 0.0, 0.0 };
vec3_t NPCDEBUG_GREEN = { 0.0, 1.0, 0.0 };
vec3_t NPCDEBUG_BLUE = { 0.0, 0.0, 1.0 };
vec3_t NPCDEBUG_LIGHT_BLUE = { 0.3f, 0.7f, 1.0 };

#ifdef SP_GAME
void NPC_ShowDebugInfo()
{
	if (showBBoxes)
	{
		gentity_t* found = nullptr;
		vec3_t mins = { 0 }, maxs = { 0 };

		//do player, too
		VectorAdd(player->currentOrigin, player->mins, mins);
		VectorAdd(player->currentOrigin, player->maxs, maxs);
		CG_Cube(mins, maxs, NPCDEBUG_RED, 0.25);
		//do NPCs
		while ((found = G_Find(found, FOFS(classname), "NPC")) != nullptr)
		{
			if (gi.inPVS(found->currentOrigin, g_entities[0].currentOrigin))
			{
				VectorAdd(found->currentOrigin, found->mins, mins);
				VectorAdd(found->currentOrigin, found->maxs, maxs);
				CG_Cube(mins, maxs, NPCDEBUG_RED, 0.25);
			}
		}
	}
}
#endif

static void NPC_ApplyScriptFlags(void)
{
	if (SHR_NPCInfo->scriptFlags & SCF_CROUCHED)
	{
		if (SHR_NPCInfo->charmedTime > level.time && (SHR_ucmd.forwardmove || SHR_ucmd.rightmove))
		{
			//ugh, if charmed and moving, ignore the crouched command
		}
		else
		{
			SHR_ucmd.upmove = -127;
		}
	}

	if (SHR_NPCInfo->scriptFlags & SCF_RUNNING)
	{
		SHR_ucmd.buttons &= ~BUTTON_WALKING;
	}
	else if (SHR_NPCInfo->scriptFlags & SCF_WALKING)
	{
		if (SHR_NPCInfo->charmedTime > level.time && (SHR_ucmd.forwardmove || SHR_ucmd.rightmove))
		{
			//ugh, if charmed and moving, ignore the walking command
		}
		else
		{
			SHR_ucmd.buttons |= BUTTON_WALKING;
		}
	}
	if (SHR_NPCInfo->scriptFlags & SCF_LEAN_RIGHT)
	{
		SHR_ucmd.buttons |= BUTTON_USE;
		SHR_ucmd.rightmove = 127;
		SHR_ucmd.forwardmove = 0;
		SHR_ucmd.upmove = 0;
	}
	else if (SHR_NPCInfo->scriptFlags & SCF_LEAN_LEFT)
	{
		SHR_ucmd.buttons |= BUTTON_USE;
		SHR_ucmd.rightmove = -127;
		SHR_ucmd.forwardmove = 0;
		SHR_ucmd.upmove = 0;
	}

	if (SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE && SHR_ucmd.buttons & BUTTON_ATTACK)
	{
#ifndef SP_GAME
		//Use altfire instead
		// new code so snipers shoot their altfire properly
		if (NPCS.NPC->client->ps.weapon != WP_DISRUPTOR || NPCS.NPC->client->ps.zoomMode == 0)
		{
			NPCS.ucmd.buttons &= ~BUTTON_ATTACK; // if using alt fire, dont use normal fire
			NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
		}

		if (NPCS.NPC->client->ps.weapon == WP_DISRUPTOR && NPCS.NPC->client->ps.zoomMode != 0 && NPCS.NPCInfo->
			attackHold == 0)
		{
			// snipers can use charged shot (SP's take aim for 2 s too: AI_Sniper.c, fly_sound_debounce_time)
			NPCS.NPCInfo->attackHold = 2000;
		}
		// (2026-12-22) as SP: the other guns aren't charged by NPCs, a press is a shot. They held the trigger for 2 s
		// (pistols' alt fire, bowcaster: 5 bolts at once every 3 s; the homing rocket finds its target without: WP_FireRocket)
	}
	else if (NPCS.NPC->client->ps.weapon == WP_DISRUPTOR && !(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE) && NPCS.NPC->
		client->ps.zoomMode != 0)
	{
#endif
		//Use altfire instead
		SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
	}

	// only removes NPC when it's safe too (Player is out of PVS)
	if (SHR_NPCInfo->scriptFlags & SCF_SAFE_REMOVE)
	{
		// take from BSRemove
#ifdef SP_GAME
		if (!gi.inPVS(NPC->currentOrigin, g_entities[0].currentOrigin)) //FIXME: use cg.vieworg?
		{
#else
		if (!InPlayersPVS(NPCS.NPC->r.currentOrigin))
		{
#endif
			//racc - we can be safely removed.
			G_UseTargets2(SHR_NPC, SHR_NPC, SHR_NPC->target3);
			SHR_NPC->s.eFlags |= EF_NODRAW;
#ifdef SP_GAME
			NPC->svFlags &= ~SVF_NPC;
#endif
			SHR_NPC->s.eType = ET_INVISIBLE;
			SHR_NPC->SHR_contents = 0;
			SHR_NPC->health = 0;
			SHR_NPC->targetname = NULL;

			//Disappear in half a second
			SHR_SET_THINK(SHR_NPC, G_FreeEntity);
			SHR_NPC->nextthink = level.time + FRAMETIME;
		} //FIXME: else allow for out of FOV???
#ifndef SP_GAME
		}

	// npcs with thermals must calculate distance to enemy and hold fire properly
	if (NPCS.NPC->client->ps.weapon == WP_THERMAL && NPCS.NPC->enemy)
	{
		// the enemy can be a thing without a client (a turret, a breakable): its place is in r.currentOrigin
		// (2026-12-26) as SP: his throw finds the distance by itself (WP_FireThermalDetonator), so he swings at once
		NPCS.NPCInfo->attackHold = WP_MissionNPCShot(NPCS.NPC) ? 0
			: (int)Distance(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) * 2;
#endif
	}
	}

#ifndef SP_GAME
extern qboolean NAV_FliesByNet(const gentity_t* actor); // NPC_nav.c
#endif

static void NPC_HandleAIFlags(void)
{
	// Update Guys With Jet Packs
	//----------------------------
#ifdef SP_GAME
	if (NPCInfo->scriptFlags & SCF_FLY_WITH_JET)
#else
	// (MP has no script flag left for it) the rocket trooper, but not the one who starts in the air and stays there. The Fetts and
	// Mandalorians: NPC_JetJumpThink, AI_Jedi.c
	if (NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER && Q_stricmp("rockettrooper2Officer", NPCS.NPC->NPC_type))
#endif
	{
		SHR_bool should_fly = !!(SHR_NPCInfo->aiFlags & NPCAI_FLY);
		const SHR_bool is_flying = !!JET_Flying(SHR_NPC);
		SHR_bool is_in_the_air = SHR_NPC->client->ps.groundEntityNum == ENTITYNUM_NONE;

		if (is_flying)
		{
			// Don't Stop Flying Until Near The Ground
			//-----------------------------------------
			if (is_in_the_air)
			{
				vec3_t ground = { 0 };
				trace_t trace = { qfalse };
				VectorCopy(SHR_NPC->SHR_currentOrigin, ground);
				ground[2] -= 60.0f;
				SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, NULL, NULL, ground, SHR_NPC->s.number, SHR_NPC->clipmask);

				is_in_the_air = !trace.allsolid && !trace.startsolid && trace.fraction > 0.9f;
			}

			// If Flying, Remember The Last Time
			//-----------------------------------
			if (is_in_the_air)
			{
				SHR_NPC->lastInAirTime = level.time;
				should_fly = qtrue;
			}

			// Auto Turn Off Jet Pack After 1 Second On The Ground
			//-----------------------------------------------------
			else if (!should_fly && level.time - SHR_NPC->lastInAirTime > 3000)
			{
				SHR_NPCInfo->aiFlags &= ~NPCAI_FLY;
			}
		}

		// If We Should Be Flying And Are Not, Start Er Up
		//-------------------------------------------------
		if (should_fly && !is_flying)
		{
			JET_FlyStart(SHR_NPC); // EVENTUALLY, Remove All Other Calls
		}

		// Otherwise, If Needed, Shut It Off
		//-----------------------------------
		else if (!should_fly && is_flying)
		{
			jet_fly_stop(SHR_NPC); // EVENTUALLY, Remove All Other Calls
		}
	}

#ifndef SP_GAME
	// The Fetts and Mandalorians, as SP: their way over the net leads through the air (NAV_NetFlyToNext, 2026-12-29)
	if (NPCS.NPCInfo->aiFlags & NPCAI_FLY && NAV_FliesByNet(NPCS.NPC) && !JET_Flying(NPCS.NPC))
	{
		JET_FlyStart(NPCS.NPC);
	}
#endif

	//FIXME: make these flags checks a function call like NPC_CheckAIFlagsAndTimers
	if (SHR_NPCInfo->aiFlags & NPCAI_LOST)
	{
		//Print that you need help!
		//FIXME: shouldn't remove this just yet if cg_draw needs it
		SHR_NPCInfo->aiFlags &= ~NPCAI_LOST;

		if (SHR_NPCInfo->goalEntity && SHR_NPCInfo->goalEntity == SHR_NPC->enemy)
		{
			//We can't nav to our enemy
			//Drop enemy and see if we should search for him
			NPC_LostEnemyDecideChase();

			npc_check_speak(SHR_NPC);
		}
	}

	//been told to play a victory sound after a delay
	if (SHR_NPCInfo->greetingDebounceTime && SHR_NPCInfo->greetingDebounceTime < level.time)
	{
		G_AddVoiceEvent(SHR_NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), Q_irand(2000, 4000));
		SHR_NPCInfo->greetingDebounceTime = 0;
	}

	if (SHR_NPCInfo->ffireCount > 0)
	{
		if (SHR_NPCInfo->ffireFadeDebounce < level.time)
		{
			SHR_NPCInfo->ffireCount--;
			SHR_NPCInfo->ffireFadeDebounce = level.time + 3000;
		}
	}
#ifndef SP_GAME

	if (d_patched.integer)
	{
		//use patch-style navigation
		if (NPCS.NPCInfo->consecutiveBlockedMoves > 20)
		{
			//been stuck for a while, try again?
			NPCS.NPCInfo->consecutiveBlockedMoves = 0;
		}
	}
#endif
}

#ifdef SP_GAME
extern void NPC_ObstacleClimb();
#endif

static void NPC_AvoidWallsAndCliffs(void)
{
	/*
		vec3_t	forward, right, testPos, angles, mins;
		trace_t	trace;
		float	fwdDist, rtDist;
		//FIXME: set things like this forward dir once at the beginning
		//of a frame instead of over and over again
		if ( NPCInfo->aiFlags & NPCAI_NO_COLL_AVOID )
		{
			return;
		}

		if ( ucmd.upmove > 0 || NPC->client->ps.groundEntityNum == ENTITYNUM_NONE )
		{//Going to jump or in the air
			return;
		}

		if ( !ucmd.forwardmove && !ucmd.rightmove )
		{
			return;
		}

		if ( fabs( AngleDelta( NPC->currentAngles[YAW], NPCInfo->desiredYaw ) ) < 5.0 )//!ucmd.angles[YAW] )
		{//Not turning much, don't do this
			//NOTE: Should this not happen only if you're not turning AT ALL?
			//	You could be turning slowly but moving fast, so that would
			//	still let you walk right off a cliff...
			//NOTE: Or maybe it is a good idea to ALWAYS do this, regardless
			//	of whether ot not we're turning?  But why would we be walking
			//  straight into a wall or off	a cliff unless we really wanted to?
			return;
		}

		VectorCopy( NPC->mins, mins );
		mins[2] += STEPSIZE;
		angles[YAW] = NPC->client->ps.viewangles[YAW];//Add ucmd.angles[YAW]?
		AngleVectors( angles, forward, right, NULL );
		fwdDist = ((float)ucmd.forwardmove)/16.0f;
		rtDist = ((float)ucmd.rightmove)/16.0f;
		VectorMA( NPC->currentOrigin, fwdDist, forward, testPos );
		VectorMA( testPos, rtDist, right, testPos );
		gi.trace( &trace, NPC->currentOrigin, mins, NPC->maxs, testPos, NPC->s.number, NPC->clipmask );
		if ( trace.allsolid || trace.startsolid || trace.fraction < 1.0 )
		{//Going to bump into something, don't move, just turn
			ucmd.forwardmove = 0;
			ucmd.rightmove = 0;
			return;
		}

		VectorCopy(trace.endpos, testPos);
		testPos[2] -= 128;

		gi.trace( &trace, trace.endpos, mins, NPC->maxs, testPos, NPC->s.number, NPC->clipmask );
		if ( trace.allsolid || trace.startsolid || trace.fraction < 1.0 )
		{//Not going off a cliff
			return;
		}

		//going to fall at least 128, don't move, just turn... is this bad, though?  What if we want them to drop off?
		ucmd.forwardmove = 0;
		ucmd.rightmove = 0;
		return;
	*/
}

static void NPC_CheckAttackScript(void)
{
	if (!(NPCS.ucmd.buttons & BUTTON_ATTACK))
	{
		return;
	}

	G_ActivateBehavior(NPCS.NPC, BSET_ATTACK);
}

static void NPC_CheckAttackHold(void)
{
	vec3_t vec = { 0 };

	// If they don't have an enemy they shouldn't hold their attack anim.
	if (!NPCS.NPC->enemy)
	{
		NPCS.NPCInfo->attackHoldTime = 0;
		return;
	}

	//FIXME: need to tie this into AI somehow?
	VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, vec);
	if (VectorLengthSquared(vec) > NPC_MaxDistSquaredForWeapon())
	{
		NPCS.NPCInfo->attackHoldTime = 0;
	}
	else if (NPCS.NPCInfo->attackHoldTime && NPCS.NPCInfo->attackHoldTime > level.time)
	{
		NPCS.ucmd.buttons |= BUTTON_ATTACK;
	}
	else if (NPCS.NPCInfo->attackHold && NPCS.ucmd.buttons & BUTTON_ATTACK)
	{
		NPCS.NPCInfo->attackHoldTime = level.time + NPCS.NPCInfo->attackHold;
	}
	else
	{
		NPCS.NPCInfo->attackHoldTime = 0;
	}
}

/*
void NPC_KeepCurrentFacing()

Fills in a default ucmd to keep current angles facing
*/
static void NPC_KeepCurrentFacing(void)
{
	if (!NPCS.ucmd.angles[YAW])
	{
		NPCS.ucmd.angles[YAW] = ANGLE2SHORT(NPCS.client->ps.viewangles[YAW]) - NPCS.client->ps.delta_angles[YAW];
	}

	if (!NPCS.ucmd.angles[PITCH])
	{
		NPCS.ucmd.angles[PITCH] = ANGLE2SHORT(NPCS.client->ps.viewangles[PITCH]) - NPCS.client->ps.delta_angles[PITCH];
	}
}

/*
-------------------------
NPC_BehaviorSet_Charmed
-------------------------
*/

static void NPC_BehaviorSet_Charmed(const int b_state)
{
	switch (b_state)
	{
	case BS_FOLLOW_LEADER: //# 40: Follow your leader and shoot any enemies you come across
		NPC_BSFollowLeader();
		break;
	case BS_REMOVE:
		NPC_BSRemove();
		break;
	case BS_SEARCH: //# 43: Using current waypoint as a base, search the immediate branches of waypoints for enemies
		NPC_BSSearch();
		break;
	case BS_WANDER: //# 46: Wander down random waypoint paths
		NPC_BSWander();
		break;
	case BS_FLEE:
		NPC_BSFlee();
		break;
	case BS_FOLLOW_OVERRIDE: //# 40: Follow your leader and shoot any enemies you come across
		NPC_BSFollowLeader();
		break;
	default:
	case BS_DEFAULT: //whatever
		NPC_BSDefault();
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Default
-------------------------
*/

// (2026-12-22) One version for SP and MP. MP's own one sent every rebel, bespin cop, gran, rodian ... on the players' side who
// had an enemy to the Jedi AI, whatever a script had told him to do (follow the leader, advance, flee): such a gunner hardly
// shot at all.
void NPC_BehaviorSet_Default(const int b_state)
{
	switch (b_state)
	{
	case BS_ADVANCE_FIGHT: //head toward captureGoal, shoot anything that gets in the way
		NPC_BSAdvanceFight();
		break;
	case BS_SLEEP: //Follow a path, looking for enemies
		NPC_BSSleep();
		break;
	case BS_FOLLOW_LEADER: //# 40: Follow your leader and shoot any enemies you come across
		NPC_BSFollowLeader();
		break;
	case BS_JUMP: //41: Face navgoal and jump to it.
		NPC_BSJump();
		break;
	case BS_REMOVE:
		NPC_BSRemove();
		break;
	case BS_SEARCH: //# 43: Using current waypoint as a base, search the immediate branches of waypoints for enemies
		NPC_BSSearch();
		break;
	case BS_NOCLIP:
		NPC_BSNoClip();
		break;
	case BS_WANDER: //# 46: Wander down random waypoint paths
		NPC_BSWander();
		break;
	case BS_FLEE:
		NPC_BSFlee();
		break;
	case BS_WAIT:
		NPC_BSWait();
		break;
	case BS_CINEMATIC:
		NPC_BSCinematic();
		break;
	case BS_FOLLOW_OVERRIDE: //# 40: Follow your leader and shoot any enemies you come across
		NPC_BSFollowLeader();
		break;
	default:
	case BS_DEFAULT: //whatever
		NPC_BSDefault();
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Interrogator
-------------------------
*/
static void NPC_BehaviorSet_Interrogator(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSInterrogator_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_ImperialProbe
-------------------------
*/
static void NPC_BehaviorSet_ImperialProbe(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSImperialProbe_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

void NPC_BSSeeker_Default(void);

/*
-------------------------
NPC_BehaviorSet_Seeker
-------------------------
*/
static void NPC_BehaviorSet_Seeker(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
	default:
		NPC_BSSeeker_Default();
		break;
	}
}

void NPC_BSRemote_Default(void);

/*
-------------------------
NPC_BehaviorSet_Remote
-------------------------
*/
static void NPC_BehaviorSet_Remote(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSRemote_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

void NPC_BSSentry_Default(void);

/*
-------------------------
NPC_BehaviorSet_Sentry
-------------------------
*/
static void NPC_BehaviorSet_Sentry(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSSentry_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Grenadier
-------------------------
*/
static void NPC_BehaviorSet_Grenadier(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSGrenadier_Default();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

#ifndef SP_GAME
/*
-------------------------
NPC_BehaviorSet_Tusken
-------------------------
*/
extern void NPC_BSTusken_Default(void);
#endif

/*
-------------------------
NPC_BehaviorSet_Tusken
-------------------------
*/
static void NPC_BehaviorSet_Tusken(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSTusken_Default();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Sniper
-------------------------
*/
static void NPC_BehaviorSet_Sniper(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSSniper_Default();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Stormtrooper
-------------------------
*/

void NPC_BehaviorSet_Stormtrooper(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSST_Default();
		break;

	case BS_INVESTIGATE:
		NPC_BSST_Investigate();
		break;

	case BS_SLEEP:
		NPC_BSST_Sleep();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

#ifdef SP_GAME
static void NPC_BehaviorSet_Object()
{}
#endif

/*
-------------------------
NPC_BehaviorSet_Jedi
-------------------------
*/

static void NPC_BehaviorSet_Jedi(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_INVESTIGATE: //WTF???!!
	case BS_DEFAULT:
		NPC_BSJedi_Default();
		break;

	case BS_FOLLOW_LEADER:
#ifdef SP_GAME
	case BS_FOLLOW_OVERRIDE: //# 40: Follow your leader and shoot any enemies you come across
#endif
		npc_bs_jedi_follow_leader();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Grogu
-------------------------
*/

static void NPC_BehaviorSet_Grogu(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSJedi_Default();
		break;

	case BS_FOLLOW_LEADER:
	case BS_FOLLOW_OVERRIDE: //# 40: Follow your leader and shoot any enemies you come across
		NPC_BSFollowLeader();
		break;

	case BS_INVESTIGATE:
		NPC_BSST_Investigate();
		break;

	case BS_SLEEP:
		NPC_BSST_Sleep();
		break;

	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

#ifdef SP_GAME
qboolean G_JediInNormalAI(const gentity_t * ent)
{
	//NOTE: should match above func's switch!
	//check our b_state
	const bState_t b_state = G_CurrentBState(ent->NPC);
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_INVESTIGATE:
	case BS_DEFAULT:
	case BS_FOLLOW_LEADER:
	case BS_FOLLOW_OVERRIDE:
		return qtrue;
	default:
		break;
	}
	return qfalse;
}
#endif

//qboolean G_JediInNormalAI(const gentity_t* ent)
//{
//	//NOTE: should match above func's switch!
//	//check our b_state
//	const bState_t b_state = G_CurrentBState(ent->NPC);
//	switch (b_state)
//	{
//	case BS_STAND_GUARD:
//	case BS_PATROL:
//	case BS_STAND_AND_SHOOT:
//	case BS_HUNT_AND_KILL:
//	case BS_INVESTIGATE:
//	case BS_DEFAULT:
//	case BS_FOLLOW_LEADER:
//		return qtrue;
//	default: ;
//	}
//	return qfalse;
//}
/*
-------------------------
NPC_BehaviorSet_Droid
-------------------------
*/
static void NPC_BehaviorSet_Droid(const int b_state)
{
	switch (b_state)
	{
	case BS_DEFAULT:
	case BS_STAND_GUARD:
	case BS_PATROL:
		NPC_BSDroid_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Mark1
-------------------------
*/
static void NPC_BehaviorSet_Mark1(const int b_state)
{
	switch (b_state)
	{
	case BS_DEFAULT:
	case BS_STAND_GUARD:
	case BS_PATROL:
		NPC_BSMark1_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Mark2
-------------------------
*/
static void NPC_BehaviorSet_Mark2(const int b_state)
{
	switch (b_state)
	{
	case BS_DEFAULT:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
		NPC_BSMark2_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_ATST
-------------------------
*/
static void NPC_BehaviorSet_ATST(const int b_state)
{
	switch (b_state)
	{
	case BS_DEFAULT:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
		NPC_BSATST_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_MineMonster
-------------------------
*/
static void NPC_BehaviorSet_MineMonster(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSMineMonster_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Howler
-------------------------
*/
static void NPC_BehaviorSet_Howler(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSHowler_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Rancor
-------------------------
*/
static void NPC_BehaviorSet_Rancor(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSRancor_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_Wampa
-------------------------
*/
/*
-------------------------
NPC_BehaviorSet_Wampa
-------------------------
*/
static void NPC_BehaviorSet_Wampa(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSWampa_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

/*
-------------------------
NPC_BehaviorSet_SandCreature
-------------------------
*/
static void NPC_BehaviorSet_SandCreature(const int b_state)
{
	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_DEFAULT:
		NPC_BSSandCreature_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

#ifndef SP_GAME
/*
-------------------------
NPC_BehaviorSet_Droid
-------------------------
*/
// Added 01/21/03 by AReis.
extern void NPC_BSAnimal_Default(void);
#endif

/*
-------------------------
NPC_BehaviorSet_Droid
-------------------------
*/
// Added 01/21/03 by AReis.
static void NPC_BehaviorSet_Animal(const int b_state)
{
	switch (b_state)
	{
	case BS_DEFAULT:
	case BS_STAND_GUARD:
	case BS_PATROL:
		NPC_BSAnimal_Default();
		break;
	default:
		NPC_BehaviorSet_Default(b_state);
		break;
	}
}

#ifdef SP_GAME
/*
-------------------------
NPC_RunBehavior
-------------------------
*/
extern void NPC_BSEmplaced();
extern void NPC_BSRT_Default();
#else
/*
-------------------------
NPC_BehaviorSet_Grogu (SP NPC.cpp)
-------------------------
*/

/*
-------------------------
NPC_RunBehavior
-------------------------
*/
extern void NPC_BSRT_Default(void);
extern void NPC_BSEmplaced(void);
extern void deka_bubble_shield_update(void); //NPC_AI_AssassinDroid.c
extern void NPC_BSSD_Default(void);
#endif
extern void NPC_BSCivilian_Default(int b_state);

#ifdef SP_GAME
extern void NPC_BSSD_Default();
extern void NPC_BehaviorSet_Trooper(int b_state);
extern bool Pilot_MasterUpdate();
extern qboolean G_KeepsOffVehicles(const gentity_t* ent);
extern qboolean NPC_FighterAI();

static void NPC_RunBehavior(const int team, const int b_state)
{
	// flying a fighter (AI_Fighter.cpp: the MP space maps' ships)
	if (NPC_FighterAI())
	{
		return;
	}
	if (b_state == BS_FOLLOW_OVERRIDE)
	{
		NPC_BSFollowLeader();
#else
extern qboolean NPC_FighterAI(void);
extern qboolean Pilot_MasterUpdate(void); // AI_Vehicle.c
extern qboolean G_KeepsOffVehicles(const gentity_t* ent);

static void NPC_RunBehavior(const npcteam_t team, const int b_state)
{
	qboolean dontSetAim = qfalse;

	// flying a fighter (ai_fighter.c: the space maps' empty ships)
	if (NPC_FighterAI())
	{
		return;
	}

	if (NPCS.NPC->s.NPC_class == CLASS_VEHICLE &&
		NPCS.NPC->m_pVehicle)
	{
		//vehicles don't do AI!
		return;
	}
	if (b_state == BS_FOLLOW_OVERRIDE)
	{
		NPC_BSFollowLeader(); // (as SP, before his own way of fighting)
#endif
	}
	if (b_state == BS_CINEMATIC)
	{
		NPC_BSCinematic();
	}
	else if ((SHR_NPCInfo->scriptFlags & SCF_PILOT) && (G_IsRidingVehicle(NPCS.NPC) || !G_KeepsOffVehicles(NPCS.NPC)) && Pilot_MasterUpdate())
	{
		// on a swoop or on the way to one (AI_Vehicle.c, as SP)
		return;
#ifndef SP_GAME
	}
	else if (NPC_JumpBackingUp())
	{
#endif
		//racc - NPC is backing up for a large jump
	}
	else if (!TIMER_Done(SHR_NPC, "DEMP2_StunTime"))
	{
		//we've been stunned by a demp2 shot.
		NPC_UpdateAngles(qtrue, qtrue);
	}
	else if (SHR_NPC->client->ps.weapon == WP_EMPLACED_GUN)
	{
		NPC_BSEmplaced();
		G_CheckCharmed(SHR_NPC);
	}
	else if (SHR_NPC->client->NPC_class == CLASS_HOWLER)
	{
		NPC_BehaviorSet_Howler(b_state);
	}
	else if (jedi_cultist_destroyer(SHR_NPC))
	{
		NPC_BSJedi_Default();
#ifndef SP_GAME
		dontSetAim = qtrue;
#endif
	}
	else if (SHR_NPC->client->NPC_class == CLASS_SABER_DROID)
	{
		//saber droid
		NPC_BSSD_Default();
	}
#ifdef SP_GAME
	else if ((NPC->client->ps.weapon == WP_SABER) ||
		(NPC->client->NPC_class == CLASS_REBORN && NPC->client->ps.weapon == WP_MELEE) ||
		(Calo_Nord(NPC)) ||
		(NPC->client->NPC_class == CLASS_SITHLORD && NPC->client->ps.weapon == WP_MELEE) ||
		(NPC->client->NPC_class == CLASS_SITHLORD && NPC->client->ps.weapon == WP_NONE))
	{
		//jedi
		NPC_BehaviorSet_Jedi(b_state);
#else
	else if (NPCS.NPC->client->ps.weapon == WP_SABER ||
		Calo_Nord(NPCS.NPC) ||
		(NPCS.NPC->client->NPC_class == CLASS_SITHLORD && NPCS.NPC->client->ps.weapon == WP_MELEE) ||
		(NPCS.NPC->client->NPC_class == CLASS_SITHLORD && NPCS.NPC->client->ps.weapon == WP_NONE))
	{
		//jedi (as SP: also Calo Nord and an unarmed / melee Sith lord)
		NPC_BehaviorSet_Jedi(b_state);
		dontSetAim = qtrue;
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_REBORN && NPCS.NPC->client->ps.weapon == WP_MELEE)
	{
		//force-only reborn
		NPC_BehaviorSet_Jedi(b_state);
		dontSetAim = qtrue;
#endif
	}
	else if (SHR_NPC->client->NPC_class == CLASS_GROGU)
	{
		//force-only reborn
		NPC_BehaviorSet_Grogu(b_state);
#ifdef SP_GAME
	}
	else if (NPC->client->NPC_class == CLASS_BOBAFETT
		|| NPC->client->NPC_class == CLASS_MANDALORIAN
		|| NPC->client->NPC_class == CLASS_JANGO
		|| NPC->client->NPC_class == CLASS_JANGODUAL)
	{
#else
		dontSetAim = qtrue;
	}
	else if ((NPCS.NPC->client->NPC_class == CLASS_JEDI ||
		NPCS.NPC->client->NPC_class == CLASS_REBORN ||
		NPCS.NPC->client->NPC_class == CLASS_TAVION) && NPCS.NPC->client->ps.weapon <= WP_SABER)
	{
		//jedi (2026-12-22: not with a gun in his hand, as SP: this AI has no shot in it, so a cultist with a blaster or
		// the commando with his pistols walked up to his enemy and just stood there)
		NPC_BehaviorSet_Jedi(b_state);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_RANCOR)
	{
		NPC_BehaviorSet_Rancor(b_state);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_SAND_CREATURE)
	{
		NPC_BehaviorSet_SandCreature(b_state);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_WAMPA)
	{
		//wampa
		NPC_BSWampa_Default();
		G_CheckCharmed(NPCS.NPC);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_REMOTE)
	{
		NPC_BehaviorSet_Remote(b_state);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_SEEKER)
	{
		NPC_BehaviorSet_Seeker(b_state);
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
		|| NPCS.NPC->client->NPC_class == CLASS_JANGO
		|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL
		|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN && NPC_UseSPParms())
	{
#endif
		//bounty hunter: as SP, update / flee / tactics first (NPC_AI_BobaFett.c)
		// (2026-12-22: in a mission the mandalorians too - SP's CLASS_MANDALORIAN is CLASS_MANDALORIAN here)
		Boba_Update();
		if (SHR_NPCInfo->surrenderTime)
		{
			Boba_Flee();
		}
#ifdef SP_GAME
		else
		{
			if (!Boba_Tactics())
			{
#else
		else if (!Boba_TacticsLocked())
		{
#endif
			if (Boba_Flying(SHR_NPC))
			{
				NPC_BehaviorSet_Seeker(b_state);
			}
			else
			{
				NPC_BehaviorSet_Jedi(b_state);
			}
		}
#ifdef SP_GAME
			}
#else
		dontSetAim = qtrue;
#endif
		}
	else if (SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		//bounty hunter
		if (RT_Flying(SHR_NPC) || SHR_NPC->enemy != NULL)
		{
			NPC_BSRT_Default();
		}
		else
		{
			NPC_BehaviorSet_Stormtrooper(b_state);
		}
		G_CheckCharmed(SHR_NPC);
#ifdef SP_GAME
	}
	else if (NPC->client->NPC_class == CLASS_SBD)
	{
		NPC_BehaviorSet_Stormtrooper(b_state);
	}
	else if (NPC->client->NPC_class == CLASS_RANCOR)
	{
		NPC_BehaviorSet_Rancor(b_state);
	}
	else if (NPC->client->NPC_class == CLASS_SAND_CREATURE)
	{
		NPC_BehaviorSet_SandCreature(b_state);
	}
	else if (NPC->client->NPC_class == CLASS_WAMPA)
	{
		NPC_BehaviorSet_Wampa(b_state);
		G_CheckCharmed(NPC);
#else
		dontSetAim = qtrue;
	}
	else if (NPCS.NPC->client->NPC_class == CLASS_SBD)
	{
		NPC_BehaviorSet_Stormtrooper(b_state); // (as SP: on every team)
	}
	else if (jedi_cultist_destroyer(NPCS.NPC))
	{
		NPC_BSJedi_Default();
#endif
	}
	else if (SHR_NPCInfo->scriptFlags & SCF_FORCED_MARCH)
	{
		//being forced to march
		NPC_BSDefault();
	}
	else if (SHR_NPC->client->ps.weapon == WP_TUSKEN_RIFLE)
	{
		//as SP: a tusken rifle with alt fire is a sniper, else the tusken AI
		if (SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			NPC_BehaviorSet_Sniper(b_state);
#ifdef SP_GAME
			G_CheckCharmed(NPC);
			return;
		}
#else
	}
		else
		{
#endif
			NPC_BehaviorSet_Tusken(b_state);
#ifndef SP_GAME
		}
#endif
		G_CheckCharmed(SHR_NPC);
	}
	else if (SHR_NPC->client->ps.weapon == WP_TUSKEN_STAFF)
	{
		NPC_BehaviorSet_Tusken(b_state);
		G_CheckCharmed(SHR_NPC);
	}
	else if (SHR_NPC->client->ps.weapon == WP_NOGHRI_STICK)
	{
		// (2026-12-22) as SP: a noghri is on nobody's team, so the switch below gave him the idle AI, which forgot its enemy
		NPC_BehaviorSet_Stormtrooper(b_state);
		G_CheckCharmed(SHR_NPC);
	}
#ifdef SP_GAME
	else if (NPC->client->NPC_class == CLASS_OBJECT)
	{
		NPC_BehaviorSet_Object();
	}
	else
	{
		switch (team)
		{
			// not sure if TEAM_ENEMY is appropriate here, I think I should be using NPC_class to check for behavior - dmv
		case TEAM_PROJECTION:
#else
	else if (NPCS.NPC->client->NPC_class == CLASS_GONK || NPCS.NPC->client->NPC_class == CLASS_MOUSE
		|| NPCS.NPC->client->NPC_class == CLASS_R2D2 || NPCS.NPC->client->NPC_class == CLASS_R5D2)
	{
		// MovieDuels: the weaponless droids wander and keep out of fights like SP's (team NEUTRAL there). MP's NPC file
		// parser never reads a team (it looks up "NPCplayerTeam"), so a gonk ran the combat AI: it chased players,
		// "fired" WP_NONE every frame and slid along in anims it does not have.
		NPC_BehaviorSet_Droid(b_state);
	}
	else
	{
		switch (team)
		{
#endif
		case SHR_TEAM_ENEMY:
			// (2026-12-22) charmed by a player who fights on this side: he follows him and turns back in the end, as for a
			// player on the other side (below). He ran this side's own AI here, and nobody looked at the time
			if (SHR_NPCInfo->charmedTime && SHR_NPCInfo->charmedTime < Q3_INFINITE)
			{
				if (SHR_NPCInfo->charmedTime > level.time)
				{
					NPC_BehaviorSet_Charmed(b_state);
				}
				else
				{
					NPC_BehaviorSet_Default(b_state);
				}
				G_CheckCharmed(SHR_NPC);
				return;
			}
			// special cases for enemy droids
			switch (SHR_NPC->client->NPC_class)
			{
#ifndef SP_GAME
			case CLASS_ALORA:
				NPC_BehaviorSet_Jedi(b_state);
				return;
#endif
			case CLASS_ATST:
				NPC_BehaviorSet_ATST(b_state);
				return;
			case CLASS_PROBE:
				NPC_BehaviorSet_ImperialProbe(b_state);
				return;
			case CLASS_REMOTE:
				NPC_BehaviorSet_Remote(b_state);
				return;
			case CLASS_SENTRY:
				NPC_BehaviorSet_Sentry(b_state);
				return;
			case CLASS_INTERROGATOR:
				NPC_BehaviorSet_Interrogator(b_state);
				return;
			case CLASS_MINEMONSTER:
				NPC_BehaviorSet_MineMonster(b_state);
				return;
			case CLASS_HOWLER:
				NPC_BehaviorSet_Howler(b_state);
				return;
			case CLASS_RANCOR:
				NPC_BehaviorSet_Rancor(b_state);
				return;
			case CLASS_SAND_CREATURE:
				NPC_BehaviorSet_SandCreature(b_state);
				return;
#ifndef SP_GAME
				// (2026-12-26) saboteurs, hazard troopers, Reelo, commandos, imperials, rodians, trandoshans and tusken went from
				// here straight to the stormtrooper AI. As SP: they go on below, so hazard troopers fight in their squads, somebody
				// with thermals or bare hands fights like a grenadier, and who has no weapon runs away or gives up
#endif
			case CLASS_MARK1:
				NPC_BehaviorSet_Mark1(b_state);
				return;
			case CLASS_MARK2:
				NPC_BehaviorSet_Mark2(b_state);
				return;
			case CLASS_GALAKMECH:
				NPC_BSGM_Default();
				return;
			default:
				break;
			}

			// (2026-12-23) as SP: this was commented out, the assassin droid never raised his shield in MP
			if (SHR_NPC->client->NPC_class == CLASS_ASSASSIN_DROID)
			{
				bubble_shield_update();
			}

#ifdef SP_GAME
			if (droideka_npc(NPC))
			{
#else
			if (Droideka_IsNPC(NPCS.NPC))
			{
#endif
				// as SP (deka_bubble_shield_update): the droideka's own shield cycle, not the assassin droid's
				deka_bubble_shield_update();
			}

			if (NPC_IsTrooper(SHR_NPC))
			{
#ifdef SP_GAME
				NPC_BehaviorSet_Trooper(b_state);
				return;
			}

			if (NPC->enemy && NPC->client->ps.weapon == WP_NONE && b_state != BS_HUNT_AND_KILL && !Q3_TaskIDPending(
				NPC, TID_MOVE_NAV))
			{
#else
				NPC_BehaviorSet_HazardTroop(b_state); // (SP's hazard trooper squads, NPC_AI_HazardTrooper.c)
				return;
			}

			if (NPCS.NPC->enemy && NPCS.NPC->s.weapon == WP_NONE && b_state != BS_HUNT_AND_KILL && !trap->
				ICARUS_TaskIDPending(
					(sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV))
			{
#endif
				//if in battle and have no weapon, run away, fixme: when in BS_HUNT_AND_KILL, they just stand there
				if (b_state != BS_FLEE)
				{
					NPC_StartFlee(SHR_NPC->enemy, SHR_NPC->enemy->SHR_currentOrigin, AEL_DANGER_GREAT, 5000, 10000);
				}
				else
				{
					NPC_BSFlee();
				}
				return;
			}
			if (SHR_NPC->client->ps.weapon == WP_SABER)
			{
				//special melee exception
				NPC_BehaviorSet_Default(b_state);
				return;
			}
			if (SHR_NPC->client->ps.weapon == WP_DISRUPTOR && SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE)
			{
				//a sniper
				NPC_BehaviorSet_Sniper(b_state);
				return;
			}
			if (SHR_NPC->client->ps.weapon == WP_THERMAL
				|| SHR_NPC->client->ps.weapon == WP_MELEE) //FIXME: separate AI for melee fighters
			{
				//a grenadier
				NPC_BehaviorSet_Grenadier(b_state);
				return;
			}
			if (NPC_CheckSurrender())
			{
				return;
			}
			NPC_BehaviorSet_Stormtrooper(b_state);
			break;

		case SHR_TEAM_NEUTRAL:

			// special cases for enemy droids
			if (SHR_NPC->client->NPC_class == CLASS_PROTOCOL)
			{
				NPC_BehaviorSet_Default(b_state);
			}
			else if (SHR_NPC->client->NPC_class == CLASS_UGNAUGHT || SHR_NPC->client->NPC_class == CLASS_JAWA)
			{
				//others, too?
				NPC_BSCivilian_Default(b_state);
			}
			// Add special vehicle behavior here.
			else if (SHR_NPC->client->NPC_class == CLASS_VEHICLE)
			{
				const Vehicle_t* p_vehicle = SHR_NPC->m_pVehicle;

#ifdef SP_GAME
				if (!p_vehicle->m_pPilot && p_vehicle->m_iBoarding == 0)
				{
#else
				if (p_vehicle && !p_vehicle->m_pPilot && p_vehicle->m_iBoarding == 0)
				{
#endif
					//racc - no pilot
					if (p_vehicle->m_pVehicleInfo->type == VH_ANIMAL)
					{
						//animal vehicles act like animals while not being rode.
						NPC_BehaviorSet_Animal(b_state);
					}
				}
				}

			// Default behaviour for TEAM_NEUTRAL so they aren't treated as droids
			else if (SHR_NPC->client->ps.weapon != WP_NONE)
			{
				//special melee exception
				NPC_BehaviorSet_Default(b_state);
				return;
			}

			else
			{
				// Just one of the average droids
				NPC_BehaviorSet_Droid(b_state);
			}
			break;

		default:
			if (SHR_NPC->client->NPC_class == CLASS_SEEKER)
			{
				NPC_BehaviorSet_Seeker(b_state);
			}
			else
			{
				if (SHR_NPCInfo->charmedTime > level.time)
				{
					NPC_BehaviorSet_Charmed(b_state);
				}
				else
				{
					NPC_BehaviorSet_Default(b_state);
				}
				G_CheckCharmed(SHR_NPC);
#ifndef SP_GAME
				dontSetAim = qtrue;
#endif
			}
			break;
			}
			}
		}

static bState_t G_CurrentBState(gNPC_t * g_npc)
{
	if (g_npc->tempBehavior != BS_DEFAULT)
	{
		//Overrides normal behavior until cleared
		return g_npc->tempBehavior;
	}

	if (g_npc->behaviorState == BS_DEFAULT)
	{
		g_npc->behaviorState = g_npc->defaultBehavior;
	}

	return g_npc->behaviorState;
}

/*
===============
NPC_ExecuteBState

  MCG

NPC Behavior state thinking

===============
*/
#ifdef SP_GAME
extern cvar_t* g_npcChatter;
#else
extern stringID_table_t ClassTable[];
#endif

//---------------------------------------------------------------------------------------------------------------------
// NPC chatter (2026-11-16, DH; after Jedi Knight Galaxies' NPC conversations, NPC_Conversations.cpp; sounds and voice
// sets in ext_data/sje_chatter.dat): two idle NPCs of a voice set standing close together (no enemy, not in a
// script) turn to each other and talk, taking turns with talk animations. Stormtroopers and mercs play a whole little
// dialog; the civilian sets (Rodians, Gran, Trandoshans, Weequay, Jawas, droids...) trade random lines and may mix.
// It stops at once when either sees an enemy, gets hurt or walks off. Only one talk within CHAT_QUIET_RANGE, and
// each NPC looks for a partner only every few seconds (cheap with many NPCs). g_npcChatter 0 = off.
//---------------------------------------------------------------------------------------------------------------------
#define CHATTER_FILE			"ext_data/sje_chatter.dat"
#define MAX_CHAT_SETS			16
#define MAX_CHAT_DIALOGS		16
#define MAX_CHAT_DIALOG_LINES	8
#define MAX_CHAT_LINES			128
#define MAX_CHAT_CLASSES		8
#define MAX_ACTIVE_CHATS		16
#define CHAT_PARTNER_RANGE		128.0f	// JKG: within 128 units
#define CHAT_QUIET_RANGE		1024.0f	// no second talk this close to one going on
#define CHAT_COOLDOWN			45000	// ms before an NPC talks again

typedef struct chatSet_s
{
	char name[32];
	int classes[MAX_CHAT_CLASSES];
	int numClasses;
	char types[MAX_CHAT_CLASSES][32]; // parts of NPC type names (lower case)
	int numTypes;
	char dialog[MAX_CHAT_DIALOGS][MAX_CHAT_DIALOG_LINES][MAX_QPATH];
	int dialogLines[MAX_CHAT_DIALOGS];
	int numDialogs;
	char line[MAX_CHAT_LINES][MAX_QPATH];
	int numLines;
} chatSet_t;

static chatSet_t chatSets[MAX_CHAT_SETS];
static int numChatSets = -1; // -1 = not loaded yet
static int activeChats[MAX_ACTIVE_CHATS]; // entity number + 1 of each talk's leader, 0 = free

static void NPC_ChatterLoad(void)
{
	char* buf = NULL;
#ifdef SP_GAME
	char* file = nullptr;
#endif
	const char* p = NULL;

	numChatSets = 0;
	memset(chatSets, 0, sizeof chatSets);
	memset(activeChats, 0, sizeof activeChats);
#ifdef SP_GAME
	if (gi.FS_ReadFile(CHATTER_FILE, reinterpret_cast<void**>(&file)) <= 0 || !file)
	{
		return;
	}
	buf = file;
#else
	{
		static char chat_buf[65536];
		fileHandle_t f = 0;
		const int len = trap->FS_Open(CHATTER_FILE, &f, FS_READ);

		if (len <= 0 || len >= (int)sizeof chat_buf)
		{
			if (f)
			{
				trap->FS_Close(f);
			}
			return;
		}
		trap->FS_Read(chat_buf, len, f);
		trap->FS_Close(f);
		chat_buf[len] = 0;
		buf = chat_buf;
	}
#endif
	p = buf;
	COM_BeginParseSession(CHATTER_FILE);
	while (p && numChatSets < MAX_CHAT_SETS)
	{
		chatSet_t* cs = &chatSets[numChatSets];
		const char* token = COM_ParseExt(&p, qtrue);

		if (!token[0])
		{
			break;
		}
		Q_strncpyz(cs->name, token, sizeof cs->name);
		token = COM_ParseExt(&p, qtrue);
		if (Q_stricmp(token, "{"))
		{
			break;
		}
		while (1)
		{
			char key[32] = { 0 };

			token = COM_ParseExt(&p, qtrue);
			if (!token[0] || !Q_stricmp(token, "}"))
			{
				break;
			}
			Q_strncpyz(key, token, sizeof key);
			token = COM_ParseExt(&p, qfalse);
			if (!Q_stricmp(key, "classes") || !Q_stricmp(key, "types") || !Q_stricmp(key, "dialog"))
			{
				// a list: space separated (classes, types) or ";" separated (dialog)
				char list[1024] = { 0 };
				char* s = NULL;
				const char sep = !Q_stricmp(key, "dialog") ? ';' : ' ';
				int n = 0;

				Q_strncpyz(list, token, sizeof list);
				s = list;
				while (*s)
				{
					char* e = strchr(s, sep);
					if (e)
					{
						*e = 0;
					}
					if (*s)
					{
						if (!Q_stricmp(key, "classes") && cs->numClasses < MAX_CHAT_CLASSES)
						{
							const int c = GetIDForString(ClassTable, va("CLASS_%s", s));
							if (c >= 0)
							{
								cs->classes[cs->numClasses++] = c;
							}
						}
						else if (!Q_stricmp(key, "types") && cs->numTypes < MAX_CHAT_CLASSES)
						{
							Q_strncpyz(cs->types[cs->numTypes], s, sizeof cs->types[0]);
							Q_strlwr(cs->types[cs->numTypes]);
							cs->numTypes++;
						}
						else if (!Q_stricmp(key, "dialog") && cs->numDialogs < MAX_CHAT_DIALOGS && n < MAX_CHAT_DIALOG_LINES)
						{
							Q_strncpyz(cs->dialog[cs->numDialogs][n], s, MAX_QPATH);
							n++;
						}
					}
					if (!e)
					{
						break;
					}
					s = e + 1;
				}
				if (!Q_stricmp(key, "dialog") && n > 0 && cs->numDialogs < MAX_CHAT_DIALOGS)
				{
					cs->dialogLines[cs->numDialogs++] = n;
				}
			}
			else if (!Q_stricmp(key, "line") && cs->numLines < MAX_CHAT_LINES)
			{
				Q_strncpyz(cs->line[cs->numLines++], token, MAX_QPATH);
			}
		}
		if (cs->numDialogs || cs->numLines)
		{
			numChatSets++;
		}
	}
#ifdef SP_GAME
	gi.FS_FreeFile(file);
#endif
}

// the voice set an NPC talks with, -1 = none (cached in chatSet: 0 = not looked up, else set + 1, -1 = none)
static int NPC_ChatterSet(gentity_t * ent)
{
	int i = 0, j = 0;

	if (ent->chatSet)
	{
		return ent->chatSet > 0 ? ent->chatSet - 1 : -1;
	}
	ent->chatSet = -1;
	for (i = 0; i < numChatSets; i++)
	{
		for (j = 0; j < chatSets[i].numClasses; j++)
		{
			if (ent->client->NPC_class == chatSets[i].classes[j])
			{
				ent->chatSet = i + 1;
				return i;
			}
		}
		for (j = 0; j < chatSets[i].numTypes && ent->NPC_type; j++)
		{
			char type[64] = { 0 };
			Q_strncpyz(type, ent->NPC_type, sizeof type);
			Q_strlwr(type);
			if (strstr(type, chatSets[i].types[j]))
			{
				ent->chatSet = i + 1;
				return i;
			}
		}
	}
	return -1;
}

// can this NPC talk now (idle, alive, no enemy, standing, not scripted)
#ifdef SP_GAME
static qboolean NPC_ChatterFree(const gentity_t * ent)
{
	return ent && ent->inuse && ent->client && ent->NPC && ent->health > 0 && !ent->enemy
		&& ent->NPC->behaviorState != BS_CINEMATIC && VectorLength(ent->client->ps.velocity) <= 16.0f
		&& ent->painDebounceTime < level.time && !G_ControlledByPlayer(ent) ? qtrue : qfalse;
}
#else
static qboolean NPC_ChatterFree(const gentity_t * ent)
{
	return ent && ent->inuse && ent->client && ent->NPC && ent->health > 0 && !ent->enemy
		&& ent->NPC->behaviorState != BS_CINEMATIC && VectorLength(ent->client->ps.velocity) <= 16.0f
		&& ent->painDebounceTime < level.time;
}
#endif

static void NPC_ChatterEnd(gentity_t * ent)
{
	gentity_t* other = ent->chatPartner > 0 ? &g_entities[ent->chatPartner - 1] : NULL;
	int i = 0;

	for (i = 0; i < MAX_ACTIVE_CHATS; i++)
	{
		if (activeChats[i] == ent->s.number + 1 || (other && activeChats[i] == other->s.number + 1))
		{
			activeChats[i] = 0;
		}
	}
	if (other && other->chatPartner == ent->s.number + 1)
	{
		other->chatPartner = 0;
		other->chatNext = level.time + CHAT_COOLDOWN + Q_irand(0, 15000);
	}
	ent->chatPartner = 0;
	ent->chatNext = level.time + CHAT_COOLDOWN + Q_irand(0, 15000);
}

static void NPC_ChatterFace(gentity_t * ent, const gentity_t * other)
{
	vec3_t dir = { 0 }, angles = { 0 };

	VectorSubtract(other->SHR_currentOrigin, ent->SHR_currentOrigin, dir);
	vectoangles(dir, angles);
	ent->NPC->desiredYaw = AngleNormalize360(angles[YAW]);
}

static void NPC_ChatterSay(gentity_t * speaker, const char* sound)
{
	G_SoundOnEnt(speaker, CHAN_VOICE_ATTEN, sound);
	if (SHR_CVAR(g_npcChatter).integer > 1)
	{
		Com_Printf("chatter: %i (%s) says %s\n", speaker->s.number, speaker->NPC_type, sound); // g_npcChatter 2 = debug
	}
	NPC_SetAnim(speaker, SETANIM_TORSO, Q_irand(0, 1) ? BOTH_TALK1 : BOTH_TALK2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

// every NPC think (after its behaviour state)
void NPC_ChatterThink(gentity_t * ent)
{
	gentity_t* other = NULL;
	int set = 0, i = 0;

#ifdef SP_GAME
	if (!(g_npcChatter && g_npcChatter->integer) || !ent || !ent->client || !ent->NPC || in_camera)
	{
#else
	if (!g_npcChatter.integer || !ent || !ent->client || !ent->NPC)
	{
#endif
		return;
	}
	if (numChatSets < 0)
	{
		NPC_ChatterLoad();
	}
	if (!numChatSets)
	{
		return;
	}

	if (ent->chatPartner > 0)
	{
		// talking: the leader (chatRole 1) runs the talk
		other = &g_entities[ent->chatPartner - 1];
		if (!NPC_ChatterFree(ent) || !NPC_ChatterFree(other) || other->chatPartner != ent->s.number + 1
			|| DistanceSquared(ent->SHR_currentOrigin, other->SHR_currentOrigin) > 200.0f * 200.0f)
		{
			NPC_ChatterEnd(ent);
			return;
		}
		NPC_ChatterFace(ent, other);
		if (ent->chatRole != 1 || level.time < ent->chatTime)
		{
			return;
		}
		set = NPC_ChatterSet(ent);
		if (set < 0)
		{
			NPC_ChatterEnd(ent);
			return;
		}
		{
			const chatSet_t* cs = &chatSets[set];
			gentity_t* speaker = ent->chatLine & 1 ? other : ent;
			const chatSet_t* speaker_set = &chatSets[NPC_ChatterSet(speaker) >= 0 ? NPC_ChatterSet(speaker) : set];

			if (ent->chatDialog >= 0)
			{
				if (ent->chatLine >= cs->dialogLines[ent->chatDialog])
				{
					NPC_ChatterEnd(ent);
					return;
				}
				NPC_ChatterSay(speaker, cs->dialog[ent->chatDialog][ent->chatLine]);
			}
			else
			{
				if (ent->chatLine >= ent->chatLines || !speaker_set->numLines)
				{
					NPC_ChatterEnd(ent);
					return;
				}
				NPC_ChatterSay(speaker, speaker_set->line[Q_irand(0, speaker_set->numLines - 1)]);
			}
			ent->chatLine++;
			ent->chatTime = level.time + Q_irand(3500, 6000);
		}
		return;
	}

	// looking for someone to talk to, every few seconds
	if (level.time < ent->chatNext)
	{
		return;
	}
	ent->chatNext = level.time + Q_irand(3000, 5000);
	if (!NPC_ChatterFree(ent) || (set = NPC_ChatterSet(ent)) < 0)
	{
		return;
	}
	for (i = 0; i < MAX_ACTIVE_CHATS; i++)
	{
		const gentity_t* lead = activeChats[i] ? &g_entities[activeChats[i] - 1] : NULL;
		if (lead && (!lead->inuse || lead->chatPartner <= 0))
		{
			activeChats[i] = 0; // a talk that ended without telling us
			continue;
		}
		if (lead && DistanceSquared(lead->SHR_currentOrigin, ent->SHR_currentOrigin) < CHAT_QUIET_RANGE * CHAT_QUIET_RANGE)
		{
			return; // someone is already talking near here
		}
	}
	{
		static gentity_t* near_list[MAX_GENTITIES];
		const int count = G_RadiusList(ent->SHR_currentOrigin, CHAT_PARTNER_RANGE, ent, qtrue, near_list);
		const qboolean scripted = chatSets[set].numDialogs > 0 ? qtrue : qfalse;
		int slot = -1;

		for (i = 0; i < MAX_ACTIVE_CHATS; i++)
		{
			if (!activeChats[i])
			{
				slot = i;
				break;
			}
		}
		if (slot < 0)
		{
			return;
		}
		for (i = 0; i < count; i++)
		{
			int other_set = 0;

			other = near_list[i];
			if (!other || other == ent || !NPC_ChatterFree(other) || other->chatPartner > 0 || other->chatNext > level.time + CHAT_COOLDOWN)
			{
				continue;
			}
			other_set = NPC_ChatterSet(other);
			if (other_set < 0 || (scripted && other_set != set) || (!scripted && chatSets[other_set].numDialogs > 0))
			{
				continue; // troopers / mercs only with their own kind, civilians with any civilians
			}
			// start: this one leads
			ent->chatPartner = other->s.number + 1;
			other->chatPartner = ent->s.number + 1;
			ent->chatRole = 1;
			other->chatRole = 2;
			ent->chatLine = 0;
			ent->chatDialog = scripted ? Q_irand(0, chatSets[set].numDialogs - 1) : -1;
			ent->chatLines = Q_irand(4, 6);
			ent->chatTime = level.time + 500;
			activeChats[slot] = ent->s.number + 1;
			return;
		}
	}
	}

extern void G_CivilianReset(void);

#ifndef SP_GAME
// Bots (ai_main.c bot_social_think, 2026-11-16): a random line of the voice set this bot / NPC has, qfalse = none
qboolean NPC_ChatterRandomLine(gentity_t * ent, char* out, const int out_size)
{
	int set = 0;
	const chatSet_t* cs = NULL;

	if (numChatSets < 0)
	{
		NPC_ChatterLoad();
	}
	if (!ent || !ent->client || (set = NPC_ChatterSet(ent)) < 0)
	{
		return qfalse;
	}
	cs = &chatSets[set];
	if (cs->numLines)
	{
		Q_strncpyz(out, cs->line[Q_irand(0, cs->numLines - 1)], out_size);
		return qtrue;
	}
	if (cs->numDialogs)
	{
		const int d = Q_irand(0, cs->numDialogs - 1);
		Q_strncpyz(out, cs->dialog[d][Q_irand(0, cs->dialogLines[d] - 1)], out_size);
		return qtrue;
	}
	return qfalse;
}
#endif

// a new map: reload the sets (the file may differ per mod) and forget old talks
void NPC_ChatterReset(void)
{
	numChatSets = -1;
}

#ifndef SP_GAME
extern void NPC_WPPatrol_Think(gentity_t * self); // codemp/game/NPC_AI_Path.c
extern void NPC_WPAfterBehavior(gentity_t * self, usercmd_t * cmd); // codemp/game/NPC_AI_Path.c
extern void NPC_MissionCloserEnemy(void); // NPC_utils.c

// SP's tusken rifle shoots with the alt fire and hits with the butt with the main one, MP's the other way round
// (FireWeapon). The AI is SP's: its sniper swung the butt at an enemy across the map and never shot (2026-12-23)
static void NPC_TuskenRifleButtons(usercmd_t * cmd)
{
	const int fire = cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK);

	if (fire && NPCS.NPC->client->ps.weapon == WP_TUSKEN_RIFLE)
	{
		// (the alt fire comes with both buttons, NPC_ApplyScriptFlags)
		cmd->buttons ^= fire;
		cmd->buttons |= fire & BUTTON_ALT_ATTACK ? BUTTON_ATTACK : BUTTON_ALT_ATTACK;
	}
}
#endif

static void NPC_ExecuteBState(const gentity_t * self) //, int msec )
{
#ifndef SP_GAME
	if (self->enemy && self->enemy->client && self->enemy->client->ps.duelInProgress)
	{
		G_ClearEnemy(NPCS.NPC);
	}
#endif
	NPC_HandleAIFlags();

	//FIXME: these next three bits could be a function call, some sort of setup/cleanup func
	//Lookmode must be reset every think cycle
	if (SHR_NPC->delayScriptTime && SHR_NPC->delayScriptTime <= level.time)
	{
		G_ActivateBehavior(SHR_NPC, BSET_DELAYED);
		SHR_NPC->delayScriptTime = 0;
	}

	//Clear this and let b_state set it itself, so it automatically handles changing bStates... but we need a set b_state wrapper func
	SHR_NPCInfo->combatMove = qfalse;

	//Execute our b_state
	const bState_t b_state = G_CurrentBState(SHR_NPCInfo);

#ifndef SP_GAME
	// MP (2026-11-26, after Warzone's NPC_PatrolArea): an idle NPC walks between nearby bot waypoints
	// (g_npcPatrol, codemp/game/NPC_AI_Path.c); it only gives him a goal, his own behaviour walks there
	if (b_state == BS_DEFAULT)
	{
		NPC_WPPatrol_Think(NPCS.NPC);
	}
#endif

	NPC_DropHiddenEnemy(); // (a later scene's actor whom a script has hidden, 2026-12-22)

#ifndef SP_GAME
	// missions: now and then a clearly closer enemy instead of the first one he saw (NPC_utils.c)
	NPC_MissionCloserEnemy();
#endif

	//Pick the proper bstate for us and run it
#ifndef SP_GAME
	if (!NPC_BSRevivePlayer()) // (missions: a downed player he is to revive comes first)
#endif
	{
		NPC_RunBehavior(self->client->playerTeam, b_state);
	}
	NPC_BurnRoll(NPCS.NPC, &NPCS.ucmd); // on fire: roll it out
#ifndef SP_GAME
	NPC_WPAfterBehavior(NPCS.NPC, &NPCS.ucmd); // MP: waits for / rides lifts on his route
#endif

	if (SHR_NPC->enemy)
	{
		if (!SHR_NPC->enemy->inuse)
		{
			//just in case b_state doesn't catch this
			G_ClearEnemy(SHR_NPC);
		}
	}

	if (SHR_NPC->client->ps.saberLockTime && SHR_NPC->client->ps.saberLockEnemy != ENTITYNUM_NONE)
	{
		NPC_SetLookTarget(SHR_NPC, SHR_NPC->client->ps.saberLockEnemy, level.time + 1000);
	}
	else if (!NPC_CheckLookTarget(SHR_NPC))
	{
		if (SHR_NPC->enemy)
		{
			NPC_SetLookTarget(SHR_NPC, SHR_NPC->enemy->s.number, 0);
		}
	}

	if (SHR_NPC->enemy)
	{
		if (SHR_NPC->enemy->flags & FL_DONT_SHOOT)
		{
			SHR_ucmd.buttons &= ~BUTTON_ATTACK;
			SHR_ucmd.buttons &= ~BUTTON_ALT_ATTACK;
		}
		else if (SHR_NPC->client->playerTeam != SHR_TEAM_ENEMY //not an enemy
			&& (SHR_NPC->client->playerTeam != SHR_TEAM_FREE || SHR_NPC->client->NPC_class == CLASS_TUSKEN && Q_irand(0, 4))
			//not a rampaging creature or I'm a tusken and I feel generous (temporarily)
			&& SHR_NPC->enemy->NPC
			&& (SHR_NPC->enemy->NPC->surrenderTime > level.time || SHR_NPC->enemy->NPC->scriptFlags & SCF_FORCED_MARCH))
		{
			//don't shoot someone who's surrendering if you're a good guy
			SHR_ucmd.buttons &= ~BUTTON_ATTACK;
			SHR_ucmd.buttons &= ~BUTTON_ALT_ATTACK;
		}

		if (SHR_client->ps.weaponstate == WEAPON_IDLE)
		{
			SHR_client->ps.weaponstate = WEAPON_READY;
		}
	}
	else
	{
		if (SHR_client->ps.weaponstate == WEAPON_READY)
		{
			SHR_client->ps.weaponstate = WEAPON_IDLE;
		}
	}

#ifdef SP_GAME
	// (not in a gun stance: it holds both halves - g_gunStance)
	if (!(ucmd.buttons & BUTTON_ATTACK) && NPC->attackDebounceTime > level.time && !PM_GunStanceStanding(NPC, &ucmd, nullptr))
	{
#else
	if (!(NPCS.ucmd.buttons & BUTTON_ATTACK) && NPCS.NPC->attackDebounceTime > level.time
		&& !PM_GunStanceStanding(&NPCS.NPC->client->ps, (bgEntity_t*)NPCS.NPC, &NPCS.ucmd, G_EntAnims(NPCS.NPC), NULL)) // (a gun stance holds both halves - bg_gunStance)
	{
#endif
		//We just shot but aren't still shooting, so hold the gun up for a while
		if (SHR_client->ps.weapon == WP_SABER)
		{
			//One-handed
			NPC_SetAnim(SHR_NPC, SETANIM_TORSO, TORSO_WEAPONREADY1, SETANIM_FLAG_NORMAL);
		}
#ifdef SP_GAME
		else if (client->ps.weapon == WP_BRYAR_PISTOL)
#else
		//(MP has one number for all of SP's pistols: the Jawa's own gun and Jedi Outcast's pistol go by who holds them)
		else if (SHR_client->ps.weapon == WP_BRYAR_OLD || SHR_client->ps.weapon == WP_BRYAR_PISTOL
			&& (SHR_client->NPC_class == CLASS_JAWA || SHR_client->NPC_class == CLASS_KYLE))
#endif
		{
			//Sniper pose
			NPC_SetAnim(SHR_NPC, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
		}
#ifdef SP_GAME
		else if (client->ps.weapon == WP_SBD_BLASTER)
		{
			//Sniper pose
			NPC_SetAnim(NPC, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
		}
		else if (client->ps.weapon == WP_JAWA)
		{
			//Sniper pose
			NPC_SetAnim(NPC, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
		}
#endif
	}

	NPC_CheckAttackHold();
	NPC_ApplyScriptFlags();

	// keep out of a laid det pack's blast (2026-12-03)
	NPC_AvoidDetPacks();

	//cliff and wall avoidance
	NPC_AvoidWallsAndCliffs();

	// stuck against something on the way: climb / jump onto it or go round it (g_obstacleClimb, NPC_move.cpp)
	NPC_ObstacleClimb();

	// run the bot through the server like it was a real client
	//=== Save the ucmd for the second no-think Pmove ============================
	SHR_ucmd.serverTime = level.time - 50;
	memcpy(&SHR_NPCInfo->last_ucmd, &SHR_ucmd, sizeof(usercmd_t));
	if (!SHR_NPCInfo->attackHoldTime)
	{
#ifdef SP_GAME
		NPCInfo->last_ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
		//so we don't fire twice in one think
	}
	//============================================================================
	NPC_CheckAttackScript();
#else
		NPCS.NPCInfo->last_ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
		//so we don't fire twice in one think
	}
	//============================================================================
	NPC_CheckAttackScript();
	NPC_TuskenRifleButtons(&NPCS.NPCInfo->last_ucmd);
	NPC_TuskenRifleButtons(&NPCS.ucmd);
#endif
	NPC_KeepCurrentFacing();

	if (!SHR_NPC->next_roff_time || SHR_NPC->next_roff_time < level.time)
	{
		//If we were following a roff, we don't do normal pmoves.
		ClientThink(SHR_NPC->s.number, &SHR_ucmd);
	}
	else
	{
		NPC_ApplyRoff();
	}

	// end of thinking cleanup
	SHR_NPCInfo->touchedByPlayer = NULL;

#ifdef SP_GAME
	NPC_CheckPlayerAim();
	NPC_CheckAllClear();
#endif
}

#ifdef SP_GAME
/*
===============
NPC_Think

Main NPC AI - called once per frame
===============
*/
// SS_BLASTER: an NPC on the blaster saber style shoots its left hand pistol at an enemy out of saber reach
// and in sight - a short burst through the player's own fire path (Walk + Dash: auto aim, clip, anim), then a pause
// (g_saberBlasterAIFire ms on average, shorter for higher ranks; 0 = never) - and reloads (Walk + Dash + Attack) when
// the clip is empty and nobody is in saber reach. Close up it fights with the saber as before.
static constexpr float NPC_BLASTER_SABER_REACH = 128.0f;
static constexpr int NPC_BLASTER_BURST = 300;

static void NPC_SaberBlaster(usercmd_t * cmd)
{
	const gclient_t* client = NPC->client;

	if (!g_saberBlasterAIFire || g_saberBlasterAIFire->integer <= 0 || !client || client->ps.weapon != WP_SABER
		|| client->ps.saberAnimLevel != SS_BLASTER || client->ps.saberInFlight || client->ps.saberLockTime >= level.time)
	{
		return;
	}

	gentity_t* enemy = NPC->enemy;
	const float dist = enemy && enemy->client && enemy->health > 0
		? Distance(NPC->currentOrigin, enemy->currentOrigin) : 99999.0f;

	if (client->ps.ammo[SABERBLASTER_CLIP_SLOT] >= SABERBLASTER_CLIP_SIZE)
	{
		// empty clip: reload, unless someone is close enough to cut it down meanwhile
		if (dist > NPC_BLASTER_SABER_REACH && client->ps.weaponTime <= 0)
		{
			cmd->buttons |= BUTTON_WALKING | BUTTON_DASH | BUTTON_ATTACK;
		}
		return;
	}

	if (dist <= NPC_BLASTER_SABER_REACH || dist >= 99999.0f || !NPC_ClearLOS(enemy))
	{
		return;
	}

	if (TIMER_Done(NPC, "saberBlasterBurst") && TIMER_Done(NPC, "saberBlasterNext"))
	{
		// rank: a captain waits about half as long as a civilian
		const int rank = NPCInfo->rank < RANK_CIVILIAN ? RANK_CIVILIAN : NPCInfo->rank > RANK_CAPTAIN ? RANK_CAPTAIN : NPCInfo->rank;
		const float scale = 1.25f - 0.75f * (rank - RANK_CIVILIAN) / static_cast<float>(RANK_CAPTAIN - RANK_CIVILIAN);
		const int pause = static_cast<int>(g_saberBlasterAIFire->integer * scale);

		TIMER_Set(NPC, "saberBlasterBurst", NPC_BLASTER_BURST);
		TIMER_Set(NPC, "saberBlasterNext", NPC_BLASTER_BURST + Q_irand(pause / 2, pause * 3 / 2));
	}

	if (!TIMER_Done(NPC, "saberBlasterBurst"))
	{
		cmd->buttons |= BUTTON_WALKING | BUTTON_DASH;
		cmd->buttons &= ~BUTTON_ATTACK; // attack held too would reload instead
	}
}

static int NPC_ThinkLodDelay(const gentity_t * npc)
{
	static cvar_t* lod = nullptr;
	if (!lod)
	{
		lod = gi.cvar("g_npcThinkLod", "2048", CVAR_ARCHIVE);
	}
	const gentity_t* player = &g_entities[0];
	if (!lod || lod->value <= 0.0f || in_camera || !player->client || !npc->NPC || !npc->client
		|| npc->enemy == player || npc->NPC->behaviorState == BS_CINEMATIC
		|| npc->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && IIcarusInterface::GetIcarus()->IsRunning(npc->m_iIcarusID)
		|| DistanceSquared(npc->currentOrigin, player->currentOrigin) < lod->value * lod->value)
	{
		return 0;
	}
	// next decision two game frames on; if that frame has the wrong parity for this NPC, one more
	const int frame = level.time / (FRAMETIME / 2) + 2;
	return FRAMETIME / 2 + ((frame + npc->s.number) & 1 ? FRAMETIME / 2 : 0);
}

extern qboolean G_NPCDownThink(gentity_t * npc); // g_combat.cpp (2026-12-17)

#define SHR_NEXT_THINK (level.time + FRAMETIME / 2) // SP's next frame

void NPC_Think(gentity_t * ent) //, int msec )
{
	PROFILE_ZONE("NPC_Think");
	vec3_t old_move_dir = { 0 };

	ent->nextthink = level.time + FRAMETIME / 2;
	NPC_TrailRecord(); // where the players go (NPC_trail.c)

	SetNPCGlobals(ent);

	memset(&ucmd, 0, sizeof ucmd);

	VectorCopy(ent->client->ps.moveDir, old_move_dir);
	VectorClear(ent->client->ps.moveDir);

	if (ent->client->playerTeam == g_entities[0].client->playerTeam &&
		Distance(ent->currentOrigin, g_entities[0].currentOrigin) <= 1024.0f)
	{
		g_entities[0].nearAllies = ent->s.number;
	}

	G_CheckFeared(ent);

	// (2026-12-17) a mission NPC that is down lies there until the player revives it (g_combat.cpp G_NPCDownThink)
	if (G_NPCDownThink(ent))
	{
		ClientThink(ent->s.number, &ucmd);
		VectorCopy(ent->s.origin, ent->s.origin2);
		return;
	}

	// see if NPC ai is frozen
	if (debugNPCFreeze->integer || NPC->svFlags & SVF_ICARUS_FREEZE || ent->client->ps.
		stasisTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		ClientThink(ent->s.number, &ucmd);
		VectorCopy(ent->s.origin, ent->s.origin2);
		return;
	}
	if (debugNPCFreeze->integer || NPC->svFlags & SVF_ICARUS_FREEZE || ent->client->ps.
		stasisJediTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		ClientThink(ent->s.number, &ucmd);
		VectorCopy(ent->s.origin, ent->s.origin2);
		return;
	}

	// sits at a Pazaak match with the player (g_pazaak.cpp): his AI and scripts rest, he keeps facing the player
	if (G_Pazaak_IsNPCPlaying(ent))
	{
		NPC_UpdateAngles(qtrue, qtrue);
		ClientThink(ent->s.number, &ucmd);
#else
// as SP: whoever is far from every player (there: the player) decides only every 100 or 150 ms, his body goes on as it was
static int NPC_ThinkLodDelay(const gentity_t * npc)
{
	const float range = g_npcThinkLod.value;

	if (range <= 0.0f || in_camera || !npc->NPC || !npc->client || npc->enemy && npc->enemy->s.number < MAX_CLIENTS
		|| npc->NPC->behaviorState == BS_CINEMATIC || trap->ICARUS_IsRunning(npc->s.number))
	{
		return 0;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* player = &g_entities[i];

		if (player->inuse && player->client && player->client->pers.connected == CON_CONNECTED
			&& DistanceSquared(npc->r.currentOrigin, player->client->ps.origin) < range * range)
		{
			return 0;
		}
	}
	// next decision two game frames of SP on; if that frame has the wrong parity for this NPC, one more
	const int frame = level.time / (FRAMETIME / 2) + 2;
	return FRAMETIME / 2 + ((frame + npc->s.number) & 1 ? FRAMETIME / 2 : 0);
}

/*
Missions, as SP (NPC_HandleAIFlags, SCF_FLY_WITH_JET): jets a jump has lit go off near the ground, right after a take-off
too, so the jump comes down where it should. He has no weight with them on and went on into the sky. (2026-12-23)
*/

static void NPC_JetJumpThink(void)
{
	vec3_t ground = { 0 };
	trace_t trace = { 0 };

	if (NPCS.NPCInfo->aiFlags & NPCAI_FLY && !NPCS.NPC->enemy && !NPCS.NPCInfo->goalEntity && NAV_FliesByNet(NPCS.NPC))
	{
		NPCS.NPCInfo->aiFlags &= ~NPCAI_FLY; // (nobody to fight and nowhere to go: he comes down)
	}
	if (!NPCS.NPCInfo->jetJump || NPCS.NPCInfo->aiFlags & NPCAI_FLY)
	{
		return; // (NPCAI_FLY: a rocket trooper flies on)
	}
	if (!JET_Flying(NPCS.NPC))
	{
		NPCS.NPCInfo->jetJump = qfalse;
		return;
	}
	VectorCopy(NPCS.NPC->r.currentOrigin, ground);
	ground[2] -= 60.0f;
	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, vec3_origin, vec3_origin, ground, NPCS.NPC->s.number,
		NPCS.NPC->clipmask, qfalse, 0, 0);
	if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
		|| trace.allsolid || trace.startsolid || trace.fraction <= 0.9f)
	{
		NPCS.NPCInfo->jetJump = qfalse;
		jet_fly_stop(NPCS.NPC);
	}
	else if (!NPCS.NPC->enemy && !NPCS.NPCInfo->goalEntity && NPCS.NPCInfo->behaviorState != BS_CINEMATIC && NAV_FliesByNet(NPCS.NPC))
	{
		// (he has no weight with his jets on and would hang there)
		NPCS.NPC->client->ps.velocity[2] = Com_Clamp(-200.0f, 200.0f, NPCS.NPC->client->ps.velocity[2] * 0.7f - 40.0f);
	}
}

/*
===============
NPC_Think

Main NPC AI - called once per frame
===============
*/
extern void G_ScriptHeldAnimThink(gentity_t * ent);

// When this NPC thinks next. SP's game has 20 frames a second and he thinks in each of them: what the AI does per turn
// (turning, single shots, chances) counts on 50 ms. A server's frames are shorter and 50 ms need not be a whole number of
// them: with sv_fps 50 he thought every 60 or 80 ms, so he turned, walked and shot slower than in SP. Now he thinks in the
// first frame after every full 50 ms of the level's time: turns of 40 and 60 ms there, 20 a second everywhere.
static int NPC_NextThink(const gentity_t * ent, const qboolean spread)
{
	const int phase = spread && ent->s.number & 1 ? FRAMETIME / 4 : 0;

	return level.time + FRAMETIME / 2 - (level.time + FRAMETIME / 2 - phase) % (FRAMETIME / 2);
}

#define SHR_NEXT_THINK nextThink

void NPC_Think(gentity_t * ent)
{
	vec3_t old_move_dir = { 0 };
	static qboolean spreadRegistered = qfalse;

	NPC_TrailRecord(); // where the players go (NPC_trail.c)

	// g_npcThinkSpread: every other NPC (by entity number) thinks 25 ms later, so NPCs spawned together don't all
	// think in the same frame. 0 = all at the same time.
	if (!spreadRegistered)
	{
		trap->Cvar_Register(NULL, "g_npcThinkSpread", "1", CVAR_ARCHIVE);
		spreadRegistered = qtrue;
	}
	const int nextThink = NPC_NextThink(ent, trap->Cvar_VariableIntegerValue("g_npcThinkSpread") ? qtrue : qfalse);
	ent->nextthink = nextThink;

	SetNPCGlobals(ent);

	if (ent->NPC && ent->NPC->teamownerIsTeam)
	{
		ent->s.teamowner = ent->client->playerTeam; // (the client's crosshair and radar colour: NPC_spawn.c)
	}

	memset(&NPCS.ucmd, 0, sizeof NPCS.ucmd);

	VectorCopy(ent->client->ps.moveDir, old_move_dir);

	if (ent->s.NPC_class != CLASS_VEHICLE)
	{
		//YOU ARE BREAKING MY PREDICTION. Bad clear.
		VectorClear(ent->client->ps.moveDir);
		// as SP his speed is the one his steering gave him last (NPC_steer.c): BG_AdjustClientSpeed changes it for a move only
		ent->client->ps.speed = ent->client->ps.basespeed;
	}

	if (ent->NPC && ent->client && ent->NPC->charmedTime && ent->NPC->charmedTime < level.time
		&& (ent->client->ps.weapon == WP_SABER || ent->client->NPC_class == CLASS_REBORN))
	{
		// (2026-12-23) the charm of force insanity (level 3) is over. NPC_RunBehavior does not ask this for the saber users:
		// they fought for the other side for good. Only for them, whom the mind trick cannot charm: it stays as it was
		G_CheckCharmed(ent);
	}

	// (2026-12-17) a mission NPC that is down lies there until revived (g_target.c G_MissionDownNPCThink)
	if (d_npcfreeze.value || NPCS.NPC->r.svFlags & SVF_ICARUS_FREEZE || G_MissionDownNPCThink(ent))
	{
		//our AI is frozen.
		NPC_UpdateAngles(qtrue, qtrue);
		ClientThink(ent->s.number, &NPCS.ucmd);
#endif
		VectorCopy(ent->s.origin, ent->s.origin2);
		return;
	}

	if (!ent || !ent->NPC || !ent->client)
	{
		return;
	}

	// dead NPCs have a special think, don't run scripts (for now)
	//FIXME: this breaks deathscripts
	if (ent->health <= 0)
	{
		DeadThink();
#ifdef SP_GAME
		if (NPCInfo->nextBStateThink <= level.time)
		{
			if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
			{
				IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
			}
#else
		// (2026-12-22) one who fell to his death has nextBStateThink at Q3_INFINITE (PM_FallToDeath): his scripts stopped for
		// good, and a cutscene that waited in them never ended
		if (NPCS.NPCInfo->nextBStateThink <= level.time || NPCS.NPCInfo->aiFlags & NPCAI_DIE_ON_IMPACT)
		{
			trap->ICARUS_MaintainTaskManager(ent->s.number);
#endif
		}
		return;
		}

	// TODO! Tauntaun's (and other creature vehicles?) think, we'll need to make an exception here to allow that.

	if (ent->client
		&& ent->client->NPC_class == CLASS_VEHICLE
		//&& self->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER && self->m_pVehicle->m_pVehicleInfo->type != VH_WALKER && self->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL
		&& ent->NPC_type
		&& !ent->m_pVehicle->m_pVehicleInfo->Inhabited(ent->m_pVehicle))
	{
		//empty swoop logic
#ifdef SP_GAME
		if (ent->owner)
		{
			//still have attached owner, check and see if can forget him (so he can use me later)
			vec3_t dir2_owner = { 0 };
			VectorSubtract(ent->owner->currentOrigin, ent->currentOrigin, dir2_owner);

			gentity_t* old_owner = ent->owner;
			ent->owner = nullptr; //clear here for that SpotWouldTelefrag check...?
#else
		if (ent->s.owner != ENTITYNUM_NONE)
		{
			//still have attached owner, check and see if can forget him (so he can use me later)
			vec3_t dir2_owner = { 0 };
			const gentity_t* old_owner = &g_entities[ent->s.owner];

			VectorSubtract(g_entities[ent->s.owner].r.currentOrigin, ent->r.currentOrigin, dir2_owner);

			ent->s.owner = ENTITYNUM_NONE; //clear here for that SpotWouldTelefrag check...?
#endif

			if (VectorLengthSquared(dir2_owner) > 128 * 128
				|| !(ent->clipmask & old_owner->clipmask)
				|| DotProduct(ent->client->ps.velocity, old_owner->client->ps.velocity) < -200.0f && !G_BoundsOverlap(
					ent->SHR_absmin, ent->SHR_absmin, old_owner->SHR_absmin, old_owner->SHR_absmax))
			{
				//all clear, become solid to our owner now
				SHR_LinkEntity(ent);
			}
			else
			{
				//blocked, retain owner
#ifdef SP_GAME
				ent->owner = old_owner;
			}
		}
		}
	if (player->client->ps.viewEntity == ent->s.number)
	{
#else
				ent->s.owner = old_owner->s.number;
	}
	}
	}
	if (G_ViewEntityController(ent)) // (SP: the one player; here whichever player looks through it, g_active.c)
	{
#endif
		//being controlled by player
		if (ent->client)
		{
			//make the noises
			if (TIMER_Done(ent, "patrolNoise") && !Q_irand(0, 20))
			{
				switch (ent->client->NPC_class)
				{
				case CLASS_R2D2: // droid
					G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/r2d2/misc/r2d2talk0%d.wav", Q_irand(1, 3)));
					break;
				case CLASS_R5D2: // droid
					G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/r5d2/misc/r5talk%d.wav", Q_irand(1, 4)));
					break;
				case CLASS_PROBE: // droid
					G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/probe/misc/probetalk%d.wav", Q_irand(1, 3)));
					break;
				case CLASS_MOUSE: // droid
					G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/mouse/misc/mousego%d.wav", Q_irand(1, 3)));
					break;
				case CLASS_GONK: // droid
					G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/gonk/misc/gonktalk%d.wav", Q_irand(1, 2)));
					break;
#ifdef SP_GAME
				default:
					break;
#else
				default:;
#endif
				}
				TIMER_Set(ent, "patrolNoise", Q_irand(2000, 4000));
			}
		}
		//FIXME: might want to at least make sounds or something?
		//NPC_UpdateAngles(qtrue, qtrue);
		//Which ucmd should we send?  Does it matter, since it gets overridden anyway?
		SHR_NPCInfo->last_ucmd.serverTime = level.time - 50;
#ifdef SP_GAME
		ClientThink(NPC->s.number, &ucmd);
#else
		ClientThink(NPCS.NPC->s.number, &NPCS.ucmd);
#endif
		VectorCopy(ent->s.origin, ent->s.origin2);
		return;
	}

#ifndef SP_GAME
	NPC_JetJumpThink();
#endif

	if (SHR_NPCInfo->nextBStateThink <= level.time)
	{
#if	AI_TIMERS
		int	startTime = GetTime(0);
#endif//	AI_TIMERS
#ifdef SP_GAME
		if (NPC->s.eType != ET_PLAYER)
#else
		if (NPCS.NPC->s.eType != ET_NPC)
#endif
		{
			//Something drastic happened in our script
			return;
		}

		if (SHR_NPC->s.weapon == WP_SABER && SHR_SaberActive(&SHR_NPC->client->ps))
		{
			//Jedi think faster
			SHR_NPCInfo->nextBStateThink = level.time + FRAMETIME / 4;
		}
		else
		{
			//Maybe even 200 ms?
			//NPCInfo->nextBStateThink = level.time + FRAMETIME;
			SHR_NPCInfo->nextBStateThink = SHR_NEXT_THINK;
		}
		const int lodDelay = NPC_ThinkLodDelay(SHR_NPC);
		if (lodDelay)
		{
			SHR_NPCInfo->nextBStateThink = SHR_NEXT_THINK + lodDelay;
		}

		//nextthink is set before this so something in here can override it
		NPC_ExecuteBState(ent);
		NPC_ChatterThink(ent); // NPC chatter (2026-11-16)

#if	AI_TIMERS
		int addTime = GetTime(startTime);
		if (addTime > 50)
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"ERROR: NPC number %d, %s %s at %s, weaponnum: %d, using %d of AI time!!!\n", NPC->s.number, NPC->NPC_type, NPC->targetname, vtos(NPC->currentOrigin), NPC->s.weapon, addTime);
#else
			gi.Printf(S_COLOR_RED"ERROR: NPC number %d, %s %s at %s, weaponnum: %d, using %d of AI time!!!\n", NPC->s.number, NPC->NPC_type, NPC->targetname, vtos(NPC->r.currentOrigin), NPC->s.weapon, addTime);
#endif
		}
		AITime += addTime;
#endif//	AI_TIMERS
	}
	else
	{
#ifdef SP_GAME
		if (NPC->client
			&& NPC->client->NPC_class == CLASS_ROCKETTROOPER
			&& (NPC->client->ps.eFlags & EF_FORCE_GRIPPED || NPC->client->ps.eFlags & EF_FORCE_GRASPED)
			&& NPC->client->moveType == MT_FLYSWIM
			&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
#else
		if (NPCS.NPC->client
			&& NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			&& NPCS.NPC->client->ps.fd.forceGripBeingGripped > level.time
			&& NPCS.NPC->client->ps.eFlags2 & EF2_FLYING
			&& NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
#endif
			//reduce velocity
			VectorScale(SHR_NPC->client->ps.velocity, 0.75f, SHR_NPC->client->ps.velocity);
		}
		VectorCopy(old_move_dir, ent->client->ps.moveDir);
		//or use client->pers.lastCommand?
		SHR_NPCInfo->last_ucmd.serverTime = level.time - 50;
		if (!SHR_NPC->next_roff_time || SHR_NPC->next_roff_time < level.time)
		{
			//If we were following a roff, we don't do normal pmoves.
			//FIXME: firing angles (no aim offset) or regular angles?
			NPC_UpdateAngles(qtrue, qtrue);
#ifdef SP_GAME
			memcpy(&ucmd, &NPCInfo->last_ucmd, sizeof(usercmd_t));
			NPC_SaberBlaster(&ucmd); // SS_BLASTER: the left hand pistol out of saber reach
			ClientThink(NPC->s.number, &ucmd);
		}
		else
		{
			NPC_ApplyRoff();
		}
		VectorCopy(ent->s.origin, ent->s.origin2);
		}
	//must update icarus *every* frame because of certain animation completions in the pmove stuff that can leave a 50ms gap between ICARUS animation commands
	if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
	{
		IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
	}
	}

static void NPC_InitAI()
{
	debugNPCAI = gi.cvar("d_npcai", "0", CVAR_CHEAT);
	debugNPCFreeze = gi.cvar("d_npcfreeze", "0", CVAR_ARCHIVE);
	d_JediAI = gi.cvar("d_JediAI", "0", CVAR_CHEAT);
	d_noGroupAI = gi.cvar("d_noGroupAI", "0", CVAR_CHEAT);
	d_asynchronousGroupAI = gi.cvar("d_asynchronousGroupAI", "1", CVAR_CHEAT);
	d_combatinfo = gi.cvar("d_combatinfo", "0", CVAR_ARCHIVE);
	d_SaberactionInfo = gi.cvar("d_SaberactionInfo", "0", CVAR_ARCHIVE);
	d_blockinfo = gi.cvar("d_blockinfo", "0", CVAR_ARCHIVE);
	d_attackinfo = gi.cvar("d_attackinfo", "0", CVAR_ARCHIVE);
	d_saberinfo = gi.cvar("d_saberinfo", "0", CVAR_ARCHIVE);

	//0 = never (BORING)
	//1 = kyle only
	//2 = kyle and last enemy jedi
	//3 = kyle and any enemy jedi
	//4 = kyle and last enemy in a group, special kicks
	//5 = kyle and any enemy
	//6 = also when kyle takes pain or enemy jedi dodges player saber swing or does an acrobatic evasion
	// NOTE : I also create this in UI_Init()
	d_slowmodeath = gi.cvar("d_slowmodeath", "0", CVAR_ARCHIVE); //save this setting
	g_longLeapCinematic = gi.cvar("g_longLeapCinematic", "0", CVAR_ARCHIVE); // force long leap: 1 = SP's spinning slow motion camera, 0 = as MP (camera eases back)

	d_saberCombat = gi.cvar("d_saberCombat", "0", CVAR_CHEAT);

	d_slowmoaction = gi.cvar("d_slowmoaction", "1", CVAR_ARCHIVE); //save this setting
}

/*
==================================
void NPC_InitAnimTable( void )

  Need to initialize this table.
  If someone tried to play an anim
  before table is filled in with
  values, causes tasks that wait for
  anim completion to never finish.
  (frameLerp of 0 * numFrames of 0 = 0)
==================================
*/
static void NPC_InitAnimTable()
{
	for (auto& known_anim_file_set : level.knownAnimFileSets)
	{
		for (auto& animation : known_anim_file_set.animations)
		{
			animation.firstFrame = 0;
			animation.frameLerp = 100;
			animation.numFrames = 0;
		}
	}
}
#else
			memcpy(&NPCS.ucmd, &NPCS.NPCInfo->last_ucmd, sizeof(usercmd_t));
			ClientThink(NPCS.NPC->s.number, &NPCS.ucmd);
}
		else
		{
			NPC_ApplyRoff();
		}
		VectorCopy(ent->s.origin, ent->s.origin2);
	}
	G_ScriptHeldAnimThink(ent); // (a script's held anim stays, as in SP: g_ICARUScb.c)
	//must update icarus *every* frame because of certain animation completions in the pmove stuff that can leave a 50ms gap between ICARUS animation commands
	trap->ICARUS_MaintainTaskManager(ent->s.number);
}
#endif

void NPC_InitGame(void)
{
	NPC_ChatterReset(); // NPC chatter (2026-11-16)
	G_CivilianReset(); // wandering civilians (2026-11-16, NPC_spawn)
#ifdef SP_GAME
	debugNPCName = gi.cvar("d_npc", "", 0);
	NPC_LoadParms();
	NPC_InitAI();
	NPC_InitAnimTable();
	G_ParseAnimFileSet("_humanoid"); //GET THIS CACHED NOW BEFORE CGAME STARTS
}

void NPC_SetAnim(gentity_t * ent, int set_anim_parts, const int anim, const int set_anim_flags, const int i_blend)
{
	// FIXME : once torsoAnim and legsAnim are in the same structure for NCP and Players
	// rename PM_SETAnimFinal to PM_SetAnim and have both NCP and Players call PM_SetAnim

	if (!ent)
	{
		return;
	}

	if (ent->health > 0)
	{
		//don't lock anims if the guy is dead
		if (ent->client->ps.torsoAnimTimer
			&& PM_LockedAnim(ent->client->ps.torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_TORSO;
		}

		if (ent->client->ps.legsAnimTimer
			&& PM_LockedAnim(ent->client->ps.legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_LEGS;
		}
	}

	if (!set_anim_parts)
	{
		return;
	}

	if (ent->client->ps.stasisTime > level.time)
	{
		return;
	}

	if (ent->client->ps.stasisJediTime > level.time)
	{
		return;
	}

	if (ent->client)
	{
		//Players, NPCs
		if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
		{
			if (set_anim_parts & SETANIM_TORSO)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->client->ps.torsoAnim != anim)
				{
					PM_SetTorsoAnimTimer(ent, &ent->client->ps.torsoAnimTimer, 0);
				}
			}
			if (set_anim_parts & SETANIM_LEGS)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->client->ps.legsAnim != anim)
				{
					PM_SetLegsAnimTimer(ent, &ent->client->ps.legsAnimTimer, 0);
				}
			}
		}

		PM_SetAnimFinal(&ent->client->ps.torsoAnim, &ent->client->ps.legsAnim, set_anim_parts, anim, set_anim_flags,
			&ent->client->ps.torsoAnimTimer, &ent->client->ps.legsAnimTimer, ent, i_blend);
	}
	else
	{
		//bodies, etc.
		if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
		{
			if (set_anim_parts & SETANIM_TORSO)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->s.torsoAnim != anim)
				{
					PM_SetTorsoAnimTimer(ent, &ent->s.torsoAnimTimer, 0);
				}
			}
			if (set_anim_parts & SETANIM_LEGS)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->s.legsAnim != anim)
				{
					PM_SetLegsAnimTimer(ent, &ent->s.legsAnimTimer, 0);
				}
			}
		}

		PM_SetAnimFinal(&ent->s.torsoAnim, &ent->s.legsAnim, set_anim_parts, anim, set_anim_flags,
			&ent->s.torsoAnimTimer, &ent->s.legsAnimTimer, ent);
	}
}

qboolean NPC_IsMando(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ROCKETTROOPER:
	case CLASS_BOBAFETT:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
	case CLASS_MANDALORIAN:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}
#else
	NPC_LoadParms();
}

void NPC_SetAnim(gentity_t * ent, const int set_anim_parts, const int anim, const int setAnimFlags)
{
	G_SetAnim(ent, NULL, set_anim_parts, anim, setAnimFlags, 0);
}
#endif

// SP NPC.cpp: the big classes (their parries use the K1 poses in SP's WP_SaberBlockNonRandom_MD)
qboolean NPC_IsOversized(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_WOOKIE:
	case CLASS_SBD:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_VADER:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

#ifndef SP_GAME
qboolean NPC_EntityIsBreakable(const gentity_t * ent)
{
	if (ent
		&& ent->inuse
		&& ent->takedamage
		&& ent->classname
		&& ent->classname[0]
		&& ent->s.eType != ET_INVISIBLE
		&& ent->s.eType != ET_NPC
		&& ent->s.eType != ET_PLAYER
		&& !ent->client
		&& G_EntIsBreakable(ent->s.number)
		&& !EntIsGlass(ent)
		&& ent->health > 0
		&& !(ent->r.svFlags & SVF_PLAYER_USABLE))
	{
		return qtrue;
	}

	return qfalse;
}

qboolean NPC_IsAlive(const gentity_t * self, const gentity_t * npc)
{
	if (!NPCS.NPC)
	{
		return qfalse;
	}

	if (self && self->client && NPC_EntityIsBreakable(NPCS.NPC) && NPCS.NPC->health > 0)
	{
		return qtrue;
	}

	if (NPCS.NPC->s.eType == ET_NPC || NPCS.NPC->s.eType == ET_PLAYER)
	{
		if (NPCS.NPC->client && NPCS.NPC->client->ps.pm_type == PM_SPECTATOR)
		{
			return qfalse;
		}

		if (NPCS.NPC->health <= 0 && (NPCS.NPC->client && NPCS.NPC->client->ps.stats[STAT_HEALTH] <= 0))
		{
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}

	return qtrue;
}
#endif