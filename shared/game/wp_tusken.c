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
#ifdef SP_GAME
#include "game/g_local.h"
#include "game/b_local.h"
#include "game/wp_saber.h"
#include "game/w_local.h"
//---------------------------------------------------------
void WP_FireTuskenRifle(gentity_t* ent)
//---------------------------------------------------------
{
	// SAFETY: ent or ent->client may be NULL in edge cases
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FireTuskenRifle: NULL ent or ent->client\n");
		return;
	}
	vec3_t start = {};
	trace_t tr;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	int ignore = ent->s.number;
	int traces = 0;
	while (traces < 10)
	{
		constexpr float shot_range = 8192;
		vec3_t end = {};
		VectorMA(start, shot_range, forward_vec, end);
		//need to loop this in case we hit a Jedi who dodges the shot
		gi.trace(&tr, start, nullptr, nullptr, end, ignore, MASK_SHOT, G2_RETURNONHIT, 0);

		gentity_t* traceEnt = &g_entities[tr.entityNum];

		if (traceEnt)
		{
#else
#include "game/shr_names.h"
#include "game/g_local.h"
#include "game/g_things.h"
#include "ghoul2/G2.h" // BONE_ANGLES_POSTMULT (the emplaced gun chair's swivel, 2026-11-18)
#include "game/b_local.h" // AI clips and reloads (2026-11-02): combat points, NPC globals
#include "botlib/be_aas.h"
#include "qcommon/q_shared.h"
#include "game/bg_weapons.h"
#include "game/bg_public.h"
#include "game/surfaceflags.h"
#include <assert.h>
#include "game/weapons.h"
#define TUSKEN_SP_WALKING_SPREAD	1.2f
#define TUSKEN_SP_RUNNING_SPREAD	1.3f // SP's spreads (weapons.h; MP's blaster numbers differ)
#define TUSKEN_SP_NPC_SPREAD		1.8f
#define TUSKEN_SP_MAIN_SPREAD		1.0f
extern vec3_t forward, vright, up;

void WP_FireTuskenRifle(gentity_t* ent)
{
	vec3_t start = { 0 }, dir = { 0 }, angs = { 0 };
	trace_t tr;
	int ignore = ent->s.number;
	int traces = 0;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	while (traces < 10)
	{
		vec3_t end = { 0 };
		VectorMA(start, 8192.0f, forward, end);
		//need to loop this in case we hit a Jedi who dodges the shot
		trap->Trace(&tr, start, NULL, NULL, end, ignore, MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction >= 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
		{
			break;
		}
		gentity_t* traceEnt = &g_entities[tr.entityNum];

		if (traceEnt->client)
		{
#endif
			//players can block or dodge disruptor shots.
			if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) && !
				WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
#ifdef SP_GAME
				WP_ForcePowerDrain(traceEnt, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
#else
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
#endif
				//force player into a projective block move.
				WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);

				VectorCopy(tr.endpos, start);
				ignore = tr.entityNum;
				traces++;
				continue;
			}
#ifdef SP_GAME
			if (jedi_disruptor_dodge_evasion(traceEnt, ent, &tr, HL_NONE))
			{
				//act like we didn't even hit him
				VectorCopy(tr.endpos, start);
				ignore = tr.entityNum;
				traces++;
				continue;
			}
		}
		//a Jedi is not dodging this shot
		break;
	}
	//make sure our start point isn't on the other side of a wall

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FIFTEEN)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		//no inherent aim screw up
	}
	else if (NPC_IsNotHavingEnoughForceSight(ent) == qtrue)
	{//force sight 2+ gives perfect aim
		vec3_t angs = {};

		vectoangles(forward_vec, angs); const qboolean is_player_or_controlled = ((ent->s.number < MAX_CLIENTS) || (G_ControlledByPlayer(ent) == qtrue)) ? qtrue : qfalse;

		if (is_player_or_controlled == qtrue)
		{
			if (PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue || g_entities[ent->s.number].client->IsAiming == qtrue)
			{
				angs[PITCH] += Q_flrand(-0.0f, 0.0f);
				angs[YAW] += Q_flrand(-0.0f, 0.0f);
			}
			else
			{
				if (PM_RunningAnim(ent->client->ps.legsAnim) == qtrue ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FULL && g_entities[ent->s.number].client->IsAiming == qfalse)
				{
					angs[PITCH] += Q_flrand(-1.2f, 1.2f) * RUNNING_SPREAD;
					angs[YAW] += Q_flrand(-1.2f, 1.2f) * RUNNING_SPREAD;
				}
				else if (PM_WalkingAnim(ent->client->ps.legsAnim) == qtrue ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && g_entities[ent->s.number].client->IsAiming == qfalse)
				{
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * WALKING_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * WALKING_SPREAD;
				}
				else
				{
					angs[PITCH] += Q_flrand(-0.5f, 0.5f) * BLASTER_MAIN_SPREAD;
					angs[YAW] += Q_flrand(-0.5f, 0.5f) * BLASTER_MAIN_SPREAD;
				}
			}
		}
		else
		{// add some slop to the fire direction for NPC,s
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_NPC_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_NPC_SPREAD;
		}

		AngleVectors(angs, forward_vec, nullptr, nullptr);
	}

	WP_MissileTargetHint(ent, start, forward_vec);

	gentity_t* missile = CreateMissile(start, forward_vec, TUSKEN_RIFLE_VEL, 10000, ent, qfalse);

	missile->classname = "trifle_proj";
	missile->s.weapon = WP_TUSKEN_RIFLE;

	if (ent->s.number < MAX_CLIENTS || g_spskill->integer == 2)
	{
		missile->damage = TUSKEN_RIFLE_DAMAGE_HARD;
	}
	else if (g_spskill->integer > 0)
	{
		missile->damage = TUSKEN_RIFLE_DAMAGE_MEDIUM;
	}
	else
	{
		missile->damage = TUSKEN_RIFLE_DAMAGE_EASY;
	}

	missile->dflags = DAMAGE_DEATH_KNOCKBACK;

	missile->methodOfDeath = MOD_BRYAR; //???

	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}
#else
			// the dodge as MP's beam weapons do it (SP: jedi_disruptor_dodge_evasion, which checks the same in itself)
			if (wp_player_must_dodge(traceEnt, ent) && !WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					traceEnt->r.svFlags & SVF_BOT ? FATIGUE_DODGEINGBOT : FATIGUE_DODGEING);
				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1)))
				{
					jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1);
				}
				//act like we didn't even hit him
				VectorCopy(tr.endpos, start);
				ignore = tr.entityNum;
				traces++;
				continue;
			}
		}
		//a Jedi is not dodging this shot
		break;
	}

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FULL) // (SP's FIFTEEN)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	vectoangles(forward, angs);
	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		//no inherent aim screw up
	}
	else if (NPC_IsNotHavingEnoughForceSight(ent))
	{
		//force sight 2+ gives perfect aim
		if (G_WeaponPlayerAim(ent))
		{
			if (PM_CrouchAnim(ent->client->ps.legsAnim) || ent->client->IsAiming)
			{
				// firing position: no spread
			}
			else if (PM_RunningAnim(ent->client->ps.legsAnim)
				|| (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && !ent->client->IsAiming)) // (SP's FULL)
			{
				angs[PITCH] += Q_flrand(-1.2f, 1.2f) * TUSKEN_SP_RUNNING_SPREAD;
				angs[YAW] += Q_flrand(-1.2f, 1.2f) * TUSKEN_SP_RUNNING_SPREAD;
			}
			else if (PM_WalkingAnim(ent->client->ps.legsAnim)
				|| (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && !ent->client->IsAiming))
			{
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_WALKING_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_WALKING_SPREAD;
			}
			else
			{
				angs[PITCH] += Q_flrand(-0.5f, 0.5f) * TUSKEN_SP_MAIN_SPREAD;
				angs[YAW] += Q_flrand(-0.5f, 0.5f) * TUSKEN_SP_MAIN_SPREAD;
			}
		}
		else
		{
			// add some slop to the fire direction for NPCs
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_NPC_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_NPC_SPREAD;
		}
	}
	AngleVectors(angs, dir, NULL, NULL);

	gentity_t* missile = CreateMissile(start, dir, TUSKEN_RIFLE_VEL, 10000, ent, qtrue);

	missile->classname = "trifle_proj";
	missile->s.weapon = WP_TUSKEN_RIFLE;
	// SP: a player's shot (and every shot on hard) the hard damage, else by the difficulty
	missile->damage = ent->s.number < MAX_CLIENTS || g_npcspskill.integer == 2 ? TUSKEN_RIFLE_DAMAGE_HARD
		: g_npcspskill.integer > 0 ? TUSKEN_RIFLE_DAMAGE_MEDIUM : TUSKEN_RIFLE_DAMAGE_EASY;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_BLASTER; // (SP: MOD_BRYAR - MP keeps its kill message)
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->bounceCount = 8; // as SP: it doesn't bounce forever
}
#endif
