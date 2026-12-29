/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, MovieDuels contributors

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

#pragma once

// g_npcshared.h -- adapter for NPC code shared by the SP game and the MP game.
//
// Files in shared/game that include this header are built twice: as C++ in the SP game DLL (SP_GAME)
// and as C in the MP game DLL (_GAME). Write them in plain C that is also valid C++ (NULL, no
// nullptr / constexpr / auto / default arguments / overloads) and use the names below where the two
// games differ. The SP code is the master copy: SP behaviour must stay as it was.

#include "game/shr_names.h"

#include "game/b_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#include "game/wp_saber.h"
#include "game/g_navigator.h"
#include "game/g_nav.h"

// SP keeps its NPC globals (NPC, NPCInfo, client, ucmd, enemyVisibility). NPCS holds references to
// them, so shared code can write NPCS.NPC like the MP game does.
struct npcSharedStatic_t
{
	gentity_t*& NPC;
	gNPC_t*& NPCInfo;
	gclient_t*& client;
	usercmd_t& ucmd;
	visibility_t& enemyVisibility;
};
extern npcSharedStatic_t NPCS;

// entity fields
#define SHR_ORG(ent)			((ent)->currentOrigin)
#define SHR_ANG(ent)			((ent)->currentAngles)

// engine calls
#define SHR_SoundOnEnt(ent, chan, path)	G_SoundOnEnt((ent), (chan), (path))
#define SHR_PlayEffectBolted(name, ent, bolt, org, dir) \
	G_PlayEffect(G_EffectIndex(name), (ent)->playerModel, (bolt), (ent)->s.number, (org))

// cvars (SP cvar_t pointers, MP vmCvar_t structs of the same name): SHR_CVAR(g_x).integer

#define SHR_SetShocked(ent, until)	do { (ent)->s.powerups |= 1 << PW_SHOCKED; (ent)->client->ps.powerups[PW_SHOCKED] = (until); } while (0)
// who can't shoot for a moment (WeaponThink): who has just cloaked or uncloaked himself, who is stunned, who is under power
#define SHR_SetUncloaking(ent, msec) ((ent)->client->ps.powerups[PW_UNCLOAKING] = level.time + (msec))
#define SHR_Uncloaking(ent)	((ent)->client->ps.powerups[PW_UNCLOAKING] > level.time)
#define SHR_Stunned(ent)	((ent)->client->ps.powerups[PW_STUNNED])
#define SHR_Shocked(ent)	((ent)->client->ps.powerups[PW_SHOCKED])
// the droideka with its shield (AI_AssassinDroid.c)
#define SHR_IsDroideka(ent) droideka_npc(ent)
#define SHR_DroidekaShieldOn() BubbleShield_TurnOn()
#define SHR_CalcMuzzlePoint(ent, fwd, right, muzzle, lead)	CalcMuzzlePoint((ent), (fwd), (muzzle), (lead))
#define SHR_NAVINFO_INIT		// SP: navInfo_t has its own constructor
extern qboolean PM_InOnGroundAnims(int anim);
#define SHR_InOnGroundAnims(ent)	PM_InOnGroundAnims((ent)->client->ps.legsAnim)	// SP bg_panimate.cpp takes the legs anim
#define SHR_SABERSTYLE(ps)	((ps)->saberAnimLevel)	// SP: the saber stance

// navigation and scripts (SP: game-side navigator and ICARUS; MP: engine)
#define SHR_ReachedEnt(actor, target, radius, flying)	STEER::Reached((actor), (target), (radius), !!(flying))
#define SHR_NPCTALK_DEBUG							(d_npctalk->integer)	// debug print of NPC combat chatter
#define SHR_inPVS(p1, p2)							gi.inPVS((p1), (p2))
#define SHR_IdealDistance							IdealDistance

#define SHR_NAV_GetLastMove(info)		NAV_GetLastMove(info)
#define SHR_TryJumpEnt(goal, xy, z)		NPC_TryJump((goal), (xy), (z))

// the steering under the C names of MP's NPC_steer.c (danger: NAV::GoTo's MaxDangerLevel, SP only; radius: MP only)
#define STEER_Activate(actor)							STEER::Activate(actor)
#define STEER_DeActivate(actor, cmd)					STEER::DeActivate((actor), (cmd))
#define STEER_Stop(actor)								STEER::Stop(actor)
#define STEER_Seek(actor, spot, slowing, weight, speed)	STEER::Seek((actor), (spot), (slowing), (weight), (speed))
#define STEER_Flee(actor, spot, weight)					STEER::Flee((actor), (spot), (weight))
#define STEER_Evade(actor, target)						STEER::Evade((actor), (target))
#define STEER_AvoidCollisions(actor, leader)			STEER::AvoidCollisions((actor), (leader))
#define STEER_Reached(actor, spot, radius)				STEER::Reached((actor), (spot), (radius))
#define STEER_ReachedEnt(actor, target, radius)			STEER::Reached((actor), (target), (radius))
#define SHR_GoalDistance(npcinfo)						((npcinfo)->goalRadius)
#define STEER_GoToPos(actor, spot, radius, avoid)		STEER::GoTo((actor), (spot), (radius), !!(avoid))
#define STEER_GoToEnt(actor, target, radius, avoid)		STEER::GoTo((actor), (target), (radius), !!(avoid))
#define STEER_LastMoveTime(actor)						((actor)->lastMoveTime)
#define STEER_NavToEnt(actor, target, radius, danger)	NAV::GoTo((actor), (target), (danger))
#define STEER_NavToPos(actor, spot, radius, danger)		NAV::GoTo((actor), (spot), (danger))
#define STEER_ClearPath(actor)							NAV::ClearPath(actor)
#define SHR_BSFleeRun()					NPC_BSFlee()	// runs the flee, qtrue while still running away

// fields only SP has (MP: never set)
#define SHR_InsanityTime(npcinfo)	((npcinfo)->insanityTime)
#define SHR_InFOVSpot				InFOV	// InFOV(spot, from, fromAngles, hFOV, vFOV)
#define SHR_MOD_IMPACT				MOD_IMPACT
#define SHR_HELD_BY_RANCOR(ent)		((ent)->client->ps.eFlags & EF_HELD_BY_RANCOR)
#define SHR_HELD_BY_WAMPA(ent)		((ent)->client->ps.eFlags & EF_HELD_BY_WAMPA)
#define SHR_HELD_BY_RANCOR_OR_WAMPA(ent)	(SHR_HELD_BY_RANCOR(ent) || SHR_HELD_BY_WAMPA(ent))
#define SHR_HELD_BY_MONSTER(ent)	((ent)->client->ps.eFlags & (EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR | EF_HELD_BY_SAND_CREATURE))
#define SHR_HL_HEAD					HL_HEAD
#define SHR_HL_WAIST				HL_WAIST

// game functions spelled differently
#define SHR_DeactivateSaber(ent)	WP_DeactivateSaber((ent), qfalse)	// SP: game/wp_saber.h
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern int PM_AnimLength(int index, animNumber_t anim);
#define SHR_ModelIndex			G_ModelIndex
#define SHR_ClearLOSVec(end)			NPC_ClearLOS(end)
#define SHR_ClearLOSStartEnt(start, ent)	NPC_ClearLOS((start), (ent))
#define SHR_ClearLOSEntEnd(ent, end)	NPC_ClearLOS((ent), (end))

// means of death MP spells differently
#define SHR_MOD_ENERGY	MOD_ENERGY

// Ghoul2 (SP: per-model ghoul2 array + bolts cached at spawn; MP: model 0, bolts looked up by name)
#define SHR_Bolt(ent, field, name)				((ent)->field)
#define SHR_BoltField(ent, field)				((ent)->field)	// MP keeps a few in ent->NPC
#else
#include "game/g_nav.h"
#include "game/NPC_steer.h"
#include <stdbool.h>	// SP code uses C++ bool; C99 has it too

#define SHR_ORG(ent)			((ent)->r.currentOrigin)
#define SHR_ANG(ent)			((ent)->r.currentAngles)

#define SHR_SoundOnEnt(ent, chan, path)	G_Sound((ent), (chan), G_SoundIndex(path))
#define SHR_PlayEffectBolted(name, ent, bolt, org, dir)	G_PlayEffectID(G_EffectIndex(name), (org), (dir))

#define SHR_SetShocked(ent, until)	((ent)->client->ps.electrifyTime = (until))	// MP shows the shock this way
#define SHR_SetUncloaking(ent, msec) TIMER_Set((ent), "uncloaking", (msec))
#define SHR_Uncloaking(ent)	(!TIMER_Done((ent), "uncloaking"))
#define SHR_Stunned(ent)	(!TIMER_Done((ent), "stunned"))
#define SHR_Shocked(ent)	((ent)->client->ps.electrifyTime > level.time)
#define SHR_IsDroideka(ent) Droideka_IsNPC(ent)
#define SHR_DroidekaShieldOn() Droideka_ShieldOn(NPCS.NPC)
#ifndef ARMOR_EFFECT_TIME
#define ARMOR_EFFECT_TIME	500	// SP wp_saber.h
#endif
#define SHR_CalcMuzzlePoint(ent, fwd, right, muzzle, lead)	CalcMuzzlePoint((ent), (fwd), (right), (muzzle))
#define SHR_NAVINFO_INIT	= { 0 }	// MP: navInfo_t is a plain C struct, zero it
extern qboolean PM_InOnGroundAnims(const playerState_t* ps, const animation_t* anims);
#define SHR_InOnGroundAnims(ent)	PM_InOnGroundAnims(&(ent)->client->ps, G_EntAnims(ent))	// MP bg_panimate.c takes the playerState + the entity's anim table (AI runs outside Pmove: no pm)
#define SHR_SABERSTYLE(ps)	((ps)->fd.saberAnimLevel)	// MP: the saber stance

// as in SP: nearer than the radius, or the place lies inside his box (2026-12-22: NAV_HitNavGoal let him stop as soon as
// his box touched a box of 12 units around the place, so a scripted figure stood up to 17 units short of his mark; and
// with a radius of the goal's own, often 2 to 8 units, his box did not count and he ran to and fro over the place)
#define SHR_ReachedEnt(actor, target, radius, flying) \
	STEER_ReachedGoal((actor), (target)->r.currentOrigin, (float)((radius) & ~NAVGOAL_USE_RADIUS))
#define SHR_NPCTALK_DEBUG			0	// MP has no d_npctalk cvar
#define SHR_inPVS(p1, p2)			trap->InPVS((p1), (p2))
#define SHR_IdealDistance			IdealDistance

#define SHR_NAV_GetLastMove(info)		NAV_GetLastMove(&(info))
#define SHR_TryJumpEnt(goal, xy, z)		NPC_TryJump_Gent((goal), (xy), (z))
#define STEER_ReachedEnt(actor, target, radius)			STEER_Reached((actor), (target)->r.currentOrigin, (radius))
#define SHR_GoalDistance(npcinfo)						((float)((npcinfo)->goalRadius & ~NAVGOAL_USE_RADIUS))	// MP keeps a flag in it
#define STEER_NavToEnt(actor, target, radius, danger)	NAV_GoToPos((actor), (target)->r.currentOrigin, (radius))
#define STEER_NavToPos(actor, spot, radius, danger)		NAV_GoToPos((actor), (spot), (radius))
#define STEER_ClearPath(actor)							// (MP's nav finds the way anew at each decision)
#define SHR_BSFleeRun()					(NPC_BSFlee(), qtrue)

#define SHR_InsanityTime(npcinfo)	0
#define SHR_InFOVSpot				InFOV3
#define SHR_MOD_IMPACT				MOD_CRUSH
#define SHR_HELD_BY_MONSTER(ent)	((ent)->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)	// MP: one flag for all of them
#define SHR_HELD_BY_RANCOR			SHR_HELD_BY_MONSTER
#define SHR_HELD_BY_WAMPA			SHR_HELD_BY_MONSTER
#define SHR_HELD_BY_RANCOR_OR_WAMPA	SHR_HELD_BY_MONSTER
#define SHR_HL_HEAD					G2_MODELPART_HEAD
#define SHR_HL_WAIST				G2_MODELPART_WAIST
qboolean BG_SabersOff(const playerState_t* ps);
qboolean NPC_TryJump_Gent(gentity_t* goal, float max_xy_dist, float max_z_diff);
int G_GetEntsNearBolt(gentity_t* self, gentity_t** radius_ents, float radius, int bolt_index, vec3_t bolt_org);
int NPC_GetEntsNearBolt(gentity_t** radius_ents, float radius, int bolt_index, vec3_t bolt_org);
void Saboteur_Decloak(gentity_t* self, int uncloak_time);
qboolean NPC_TryJump(void);
void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir);
qboolean G_EntIsBreakable(int entityNum);
void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);

#define SHR_DeactivateSaber(ent)	WP_DeactivateSaber(ent)
int G_GetHitLocation(const gentity_t* target, vec3_t ppoint);
#define SHR_ModelIndex			G_model_index
gitem_t* BG_FindItemForAmmo(const ammo_t ammo);

#define SHR_ClearLOSVec(end)			NPC_ClearLOS5(end)
#define SHR_ClearLOSStartEnt(start, ent)	NPC_ClearLOS3((start), (ent))
#define SHR_ClearLOSEntEnd(ent, end)	NPC_ClearLOS2((ent), (end))

#define SHR_MOD_ENERGY	MOD_BRYAR_PISTOL

#define SHR_Bolt(ent, field, name)				trap->G2API_AddBolt((ent)->ghoul2, 0, (name))
#define SHR_BoltField(ent, field)				((ent)->NPC->field)
#endif
#define SHR_GetBoltPosition(ent, bolt, out)		G_GetBoltPosition((ent), (bolt), (out), 0)
#ifdef SP_GAME
#define SHR_GetBoltMatrix(ent, bolt, matrix, angles, origin) \
	gi.G2API_GetBoltMatrix((ent)->ghoul2, (ent)->playerModel, (bolt), &(matrix), (angles), (origin), \
		(cg.time ? cg.time : level.time), NULL, (ent)->s.modelScale)
#define SHR_SetSurfaceOnOff(ent, name, flags)	gi.G2API_SetSurfaceOnOff(&(ent)->ghoul2[(ent)->playerModel], (name), (flags))
#define SHR_GetSurfaceRenderStatus(ent, name)	gi.G2API_GetSurfaceRenderStatus(&(ent)->ghoul2[(ent)->playerModel], (name))

// callbacks (SP: function enums, MP: pointers)
#define SHR_Die(ent, inflictor, attacker, damage, mod)	GEntity_DieFunc((ent), (inflictor), (attacker), (damage), (mod))
#define SHR_DieEx(ent, inflictor, attacker, damage, mod, dflags, hitloc) \
	GEntity_DieFunc((ent), (inflictor), (attacker), (damage), (mod), (dflags), (hitloc))

// NPC_BSFlee: SP runs the flee and says whether the flee goal was reached; MP's returns nothing and its
// civilians never called it there, so MP counts as reached
#define SHR_BSFleeReached()	NPC_BSFlee()
// SP code that means "the player" (g_entities[0]): MP has no single player, so this is left undefined there and
// such a function keeps the MP game's own version (per-function fallback)
#define SHR_PLAYER0	g_entities[0]

// the player an NPC with no team logic goes for: SP has one player
#define SHR_NearestPlayer(ent)	(&g_entities[0])

// pain callback parameters (other = attacker; inflictor / point / mod / hit_loc exist only in SP) and the
// arguments for passing them on to NPC_Pain
#define SHR_PAIN_PASS self, inflictor, other, point, damage, mod
#define SHR_PAIN_MOD mod
#define SHR_PAIN_HITLOC hit_loc
#define SHR_PAIN_POINT point
#else
#define SHR_GetBoltMatrix(ent, bolt, matrix, angles, origin) \
	trap->G2API_GetBoltMatrix((ent)->ghoul2, 0, (bolt), &(matrix), (angles), (origin), level.time, NULL, (ent)->modelScale)
#define SHR_SetSurfaceOnOff(ent, name, flags)	NPC_SetSurfaceOnOff((ent), (name), (flags))
#define SHR_GetSurfaceRenderStatus(ent, name)	trap->G2API_GetSurfaceRenderStatus((ent)->ghoul2, 0, (name))

#define SHR_Die(ent, inflictor, attacker, damage, mod) \
	do { if ((ent)->die) (ent)->die((ent), (inflictor), (attacker), (damage), (mod)); } while (0)
#define SHR_DieEx(ent, inflictor, attacker, damage, mod, dflags, hitloc)	SHR_Die(ent, inflictor, attacker, damage, mod)

#define SHR_BSFleeReached()	qtrue
// MP co-op: the closest living, connected, non-spectator player (may be NULL)
#define SHR_NearestPlayer(ent)	FindClosestPlayer(SHR_ORG(ent), -1)

#define SHR_PAIN_PASS self, other, damage
#define SHR_PAIN_MOD gPainMOD
#define SHR_PAIN_HITLOC gPainHitLoc
#define SHR_PAIN_POINT gPainPoint
#endif
#define SHR_PAIN_ATTACKER other

// fight reading shared by the NPC Jedi and the MP bots (AI_Utils.c, 2026-11-25)
enum
{
	SHR_MOVE_STILL,
	SHR_MOVE_LINEAR,
	SHR_MOVE_STRAFE,
	SHR_MOVE_CHARGE,
	SHR_MOVE_RETREAT,
	SHR_MOVE_AIR
};
int SHR_ReadMove(const gentity_t* watcher, const gentity_t* target, float lookahead, vec3_t predicted);
int SHR_SwingThreat(const gentity_t* self, const gentity_t* attacker, float reach);
int SHR_CounterSaberStyle(int enemy_style);
