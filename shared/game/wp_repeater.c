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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/b_local.h"
#include "game/wp_saber.h"
#include "game/w_local.h"
#else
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
#define REPEATER_ALT_SPLASH_RAD_SIEGE	80
#define SPW_REPEATER_VEL			1600
#define SPW_REPEATER_DAMAGE			10
extern vec3_t forward, vright, up;
#endif

//-------------------
//	Heavy Repeater
//-------------------

//---------------------------------------------------------
static void WP_RepeaterMainFire(gentity_t* ent, vec3_t dir)
//---------------------------------------------------------
{
#ifdef SP_GAME
	vec3_t start = {};
	int damage = weaponData[WP_REPEATER].damage;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
	//make sure our start point isn't on the other side of a wall

	WP_MissileTargetHint(ent, start, dir);

	gentity_t* missile = CreateMissile(start, dir, REPEATER_VELOCITY, 10000, ent);
#else
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(REPEATER_NPC_DAMAGE_EASY, REPEATER_NPC_DAMAGE_NORMAL, REPEATER_NPC_DAMAGE_HARD)
		: WP_SPW(ent, REPEATER_DAMAGE, SPW_REPEATER_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, dir, WP_SPA(ent, REPEATER_VELOCITY, SPW_REPEATER_VEL), 10000, ent, qfalse);
#endif

	missile->classname = "repeater_proj";
	missile->s.weapon = WP_REPEATER;

#ifdef SP_GAME
	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = REPEATER_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = REPEATER_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = REPEATER_NPC_DAMAGE_HARD;
		}
	}
#endif

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_REPEATER;
#ifdef SP_GAME
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
#else
	missile->clipmask = MASK_SHOT;
#endif

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_RepeaterAltFire(gentity_t* ent)
//---------------------------------------------------------
{
#ifdef SP_GAME
	vec3_t start = {};
	int damage = weaponData[WP_REPEATER].altDamage;
	gentity_t* missile = nullptr;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
	//make sure our start point isn't on the other side of a wall

	if (ent->client && ent->client->NPC_class == CLASS_GALAKMECH)
	{
		missile = CreateMissile(start, ent->client->hiddenDir, ent->client->hiddenDist, 10000, ent, qtrue);
	}
	else
	{
		WP_MissileTargetHint(ent, start, forward_vec);
		missile = CreateMissile(start, forward_vec, REPEATER_ALT_VELOCITY, 10000, ent, qtrue);
	}
#else
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(REPEATER_ALT_NPC_DAMAGE_EASY, REPEATER_ALT_NPC_DAMAGE_NORMAL, REPEATER_ALT_NPC_DAMAGE_HARD)
		: REPEATER_ALT_DAMAGE;

	gentity_t* missile = CreateMissile(muzzle, forward, REPEATER_ALT_VELOCITY, 10000, ent, qtrue);
#endif

	missile->classname = "repeater_alt_proj";
	missile->s.weapon = WP_REPEATER;

#ifdef SP_GAME
	missile->mass = 10;

	if (ent->client && ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FIFTEEN)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = REPEATER_ALT_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = REPEATER_ALT_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = REPEATER_ALT_NPC_DAMAGE_HARD;
		}
#else
	if (ent->client->ps.BlasterAttackChainCount > WP_SPW(ent, BLASTERMISHAPLEVEL_HALF, BLASTERMISHAPLEVEL_FULL))
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
	}

	VectorSet(missile->SHR_maxs, REPEATER_ALT_SIZE, REPEATER_ALT_SIZE, REPEATER_ALT_SIZE);
	VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);
	missile->s.pos.trType = TR_GRAVITY;
	missile->s.pos.trDelta[2] += 40.0f; //give a slight boost in the upward direction

	missile->damage = damage;
#ifdef SP_GAME
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_REPEATER_ALT;
	missile->splashMethodOfDeath = MOD_REPEATER_ALT;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->splashDamage = weaponData[WP_REPEATER].altSplashDamage;
	missile->splashRadius = weaponData[WP_REPEATER].altSplashRadius;
#else
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_REPEATER_ALT;
	missile->splashMethodOfDeath = MOD_REPEATER_ALT_SPLASH;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = REPEATER_ALT_SPLASH_DAMAGE;
	if (level.gametype == GT_SIEGE)
		// we've been having problems with this being too hyper-potent because of it's radius
	{
		missile->splashRadius = REPEATER_ALT_SPLASH_RAD_SIEGE;
	}
	else
	{
		missile->splashRadius = REPEATER_ALT_SPLASH_RADIUS;
	}
#endif

	// we don't want it to bounce forever
	missile->bounceCount = 8;
	}

//---------------------------------------------------------
#ifdef SP_GAME
void WP_FireRepeater(gentity_t * ent, const qboolean alt_fire)
{
	vec3_t angs = {};

	vectoangles(forward_vec, angs);

	if (!ent)
		return;

	if (!ent->client)   // FIX: prevent NULL client dereference
		return;

	if (alt_fire)
	{
		WP_RepeaterAltFire(ent);
	}
	else
	{
		vec3_t dir = {};

		if (ent->client->NPC_class == CLASS_VEHICLE)
		{
			// no inherent aim screw up
		}
		else if (NPC_IsNotHavingEnoughForceSight(ent))
		{
			if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
			{
				if (PM_RunningAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FULL)
				{
					angs[PITCH] += Q_flrand(-1.5f, 1.5f) * RUNNING_SPREAD;
					angs[YAW] += Q_flrand(-1.5f, 1.5f) * RUNNING_SPREAD;
				}
				else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF)
				{
					angs[PITCH] += Q_flrand(-1.2f, 1.2f) * WALKING_SPREAD;
					angs[YAW] += Q_flrand(-1.2f, 1.2f) * WALKING_SPREAD;
				}
				else
				{
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * REPEATER_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * REPEATER_SPREAD;
				}
			}
			else
			{
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * REPEATER_NPC_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * REPEATER_NPC_SPREAD;
			}
		}

		AngleVectors(angs, dir, nullptr, nullptr);
		WP_RepeaterMainFire(ent, dir);
	}
}
#else
void WP_FireRepeater(gentity_t * ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	vec3_t angs = { 0 };

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FireRepeater: ent->client is NULL\n");
		return;
	}

	vectoangles(forward, angs);

	if (alt_fire)
	{
		WP_RepeaterAltFire(ent);
	}
	else
	{
		vec3_t dir = { 0 };

		if (WP_MissionNPCSpread(ent, angs, SPW_NPC_RAPID_SPREAD) || WP_MissionPlayerSpread(ent, angs, SPW_RUN_ALT_SPREAD,
			SPW_WALK_ALT_SPREAD, SPW_STAND_RAPID_SPREAD, BLASTERMISHAPLEVEL_HALF))
		{
			// Missions: SP's
		}
		else if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
		{
			// no inherent aim screw up
		}
		else if (NPC_IsNotHavingEnoughForceSight(ent))
		{
			// force sight 2+ gives perfect aim
			if (G_WeaponPlayerAim(ent))
			{
				if (PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue || g_entities[ent->s.number].client->IsAiming == qtrue)
				{
					// firing position
					angs[PITCH] += Q_flrand(-0.0f, 0.0f);
					angs[YAW] += Q_flrand(-0.0f, 0.0f);
				}
				else
				{
					if (PM_RunningAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// running or very fatigued
						angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
						angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
					}
					else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// walking or fatigued a bit
						angs[PITCH] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
						angs[YAW] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
					}
					else
					{
						// just standing
						angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
						angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
					}
				}
			}
			else
			{
				// add some slop to the fire direction for NPCs
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
			}
		}

		AngleVectors(angs, dir, NULL, NULL);

		WP_RepeaterMainFire(ent, dir);
	}
}
#endif