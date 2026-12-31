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

#ifdef SP_GAME
#include "game/g_local.h"
#include "game/b_local.h"
#include "game/wp_saber.h"
#include "game/w_local.h"

//---------------------------------------------------------
static void WP_BowcasterMainFire(gentity_t* ent)
{
	// Safety guard for static analysis and future-proofing
	if (!ent || !ent->client)
	{
		return;
	}

	int damage = weaponData[WP_BOWCASTER].damage;
	vec3_t angs = {}, start = {};

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	// NPC damage scaling
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = BOWCASTER_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = BOWCASTER_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = BOWCASTER_NPC_DAMAGE_HARD;
		}
	}

	// Charge level → number of bolts
	int count = (level.time - ent->client->ps.weaponChargeTime) / BOWCASTER_CHARGE_UNIT;

	if (count < 1)
	{
		count = 1;
	}
	else if (count > 5)
	{
		count = 5;
	}

	// Only odd numbers allowed
	if (!(count & 1))
	{
		count--;
	}

	WP_MissileTargetHint(ent, start, forward_vec);

	for (int i = 0; i < count; i++)
	{
		vec3_t dir = {};

		// Randomized velocity
		const float vel = BOWCASTER_VELOCITY *
			(Q_flrand(-1.0f, 1.0f) * BOWCASTER_VEL_RANGE + 1.0f);

		vectoangles(forward_vec, angs);

		// Aim spread logic
		if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
		{
			// Vehicles have perfect aim
		}
		else if (NPC_IsNotHavingEnoughForceSight(ent))
		{
			// Player or player-controlled entity
			if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
			{
				if (PM_RunningAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FULL)
				{
					// Running or very fatigued
					angs[PITCH] += Q_flrand(-1.2f, 1.2f) * RUNNING_SPREAD;
					angs[YAW] += Q_flrand(-1.2f, 1.2f) * RUNNING_SPREAD;
				}
				else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF)
				{
					// Walking or mildly fatigued
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * WALKING_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * WALKING_SPREAD;
				}
				else
				{
					// Standing still
					angs[PITCH] += Q_flrand(-0.5f, 0.5f) * BOWCASTER_MAIN_SPREAD;
					angs[YAW] += Q_flrand(-0.5f, 0.5f) * BOWCASTER_MAIN_SPREAD;
				}
			}
			else
			{
				// NPC aim slop
				angs[PITCH] += Q_flrand(-0.5f, 0.5f) * BLASTER_NPC_SPREAD;
				angs[YAW] += Q_flrand(-0.5f, 0.5f) * BLASTER_NPC_SPREAD;
			}
		}

		AngleVectors(angs, dir, nullptr, nullptr);

		gentity_t* missile = CreateMissile(start, dir, vel, 10000, ent);

		missile->classname = "bowcaster_proj";
#else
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
extern vec3_t forward, vright, up;

//---------------------------------------------------------
static void WP_BowcasterMainFire(gentity_t * ent)
//---------------------------------------------------------
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_BowcasterMainFire: ent->client is NULL\n");
		return;
	}

	int damage = 0, count = 0;
	vec3_t angs = { 0 };

	// Determine charge count
	count = (level.time - ent->client->ps.weaponChargeTime) / BOWCASTER_CHARGE_UNIT;

	if (count < 1)
	{
		count = 1;
	}
	else if (count > 5)
	{
		count = 5;
	}

	if (!(count & 1))
	{
		// if we aren't odd, knock us down a level
		count--;
	}

	// Scale damage based on number of bolts
	if (count <= 1)
	{
		damage = 50;
	}
	else if (count == 2)
	{
		damage = 45;
	}
	else if (count == 3)
	{
		damage = 40;
	}
	else if (count == 4)
	{
		damage = 35;
	}
	else
	{
		damage = 30;
	}

	if (WP_MissionNPCShot(ent))
	{// Missions: every bolt SP's NPC damage (wp_bowcaster.cpp)
		damage = WP_SPSkillDamage(BOWCASTER_NPC_DAMAGE_EASY, BOWCASTER_NPC_DAMAGE_NORMAL, BOWCASTER_NPC_DAMAGE_HARD);
	}
	else if (WP_MissionPlayerShot(ent))
	{
		damage = SPW_BOWCASTER_DAMAGE; // (SP: every bolt the full damage, however many the charge sends)
	}

	for (int i = 0; i < count; i++)
	{
		vec3_t dir = { 0 };

		// create a range of different velocities
		const float vel = WP_SPA(ent, BOWCASTER_VELOCITY, SPW_BOWCASTER_VEL) *
			(Q_flrand(-1.0f, 1.0f) * BOWCASTER_VEL_RANGE + 1.0f);

		vectoangles(forward, angs);

		if (WP_MissionNPCSpread(ent, angs, SPW_NPC_SPREAD) || WP_MissionPlayerSpread(ent, angs, SPW_RUN_SPREAD,
			SPW_WALK_SPREAD, 0.75f, BLASTERMISHAPLEVEL_HALF))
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
				if ((PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue) || g_entities[ent->s.number].client->IsAiming == qtrue)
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

		gentity_t* missile = CreateMissile(muzzle, dir, vel, 10000, ent, qtrue);

		missile->classname = "bowcaster_alt_proj";
#endif
		missile->s.weapon = WP_BOWCASTER;

		VectorSet(missile->SHR_maxs, BOWCASTER_SIZE, BOWCASTER_SIZE, BOWCASTER_SIZE);
		VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);

		missile->damage = damage;
#ifdef SP_GAME
		missile->dflags = DAMAGE_DEATH_KNOCKBACK;
		missile->methodOfDeath = MOD_BOWCASTER;

		missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
		missile->splashDamage = weaponData[WP_BOWCASTER].splashDamage;
		missile->splashRadius = weaponData[WP_BOWCASTER].splashRadius;

		missile->bounceCount = 0;

		ent->client->sess.missionStats.shotsFired++;
	}
}

//---------------------------------------------------------
static void WP_BowcasterAltFire(gentity_t * ent)
//---------------------------------------------------------
{
	vec3_t start = {};
	int damage = weaponData[WP_BOWCASTER].altDamage;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
	//make sure our start point isn't on the other side of a wall

	WP_MissileTargetHint(ent, start, forward_vec);

	gentity_t* missile = CreateMissile(start, forward_vec, BOWCASTER_VELOCITY, 10000, ent, qtrue);

	missile->classname = "bowcaster_alt_proj";
	missile->s.weapon = WP_BOWCASTER;

	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = BOWCASTER_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = BOWCASTER_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = BOWCASTER_NPC_DAMAGE_HARD;
		}
#else
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_BOWCASTER;
		missile->clipmask = MASK_SHOT;

		// we don't want it to bounce
		missile->bounceCount = 0;
	}
}

/*
======================================================================

BOWCASTER

======================================================================
*/

static void WP_BowcasterAltFire(gentity_t * ent)
{
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(BOWCASTER_NPC_DAMAGE_EASY, BOWCASTER_NPC_DAMAGE_NORMAL, BOWCASTER_NPC_DAMAGE_HARD)
		: WP_SPW(ent, BOWCASTER_DAMAGE, SPW_BOWCASTER_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, forward, WP_SPA(ent, BOWCASTER_VELOCITY, SPW_BOWCASTER_VEL), 10000, ent, qfalse);

	missile->classname = "bowcaster_proj";
	missile->s.weapon = WP_BOWCASTER;

	if (ent->client->ps.BlasterAttackChainCount > WP_SPW(ent, BLASTERMISHAPLEVEL_HALF, BLASTERMISHAPLEVEL_FULL))
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
	}

	VectorSet(missile->SHR_maxs, BOWCASTER_SIZE, BOWCASTER_SIZE, BOWCASTER_SIZE);
	VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);

#ifdef SP_GAME
	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FIFTEEN)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	missile->s.eFlags |= EF_BOUNCE;
	missile->bounceCount = 3;

	missile->damage = damage;

	missile->dflags = DAMAGE_DEATH_KNOCKBACK;

	missile->methodOfDeath = MOD_BOWCASTER_ALT;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->splashDamage = weaponData[WP_BOWCASTER].altSplashDamage;
	missile->splashRadius = weaponData[WP_BOWCASTER].altSplashRadius;
}
#else
	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_BOWCASTER;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = BOWCASTER_SPLASH_DAMAGE;
	missile->splashRadius = BOWCASTER_SPLASH_RADIUS;

	missile->flags |= FL_BOUNCE;
	missile->bounceCount = 3;
	}
#endif

//---------------------------------------------------------
void WP_FireBowcaster(gentity_t * ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_BowcasterAltFire(ent);
	}
	else
	{
		WP_BowcasterMainFire(ent);
	}
}