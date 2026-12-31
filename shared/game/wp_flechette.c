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
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/w_local.h"

//---------------------------------------------------------
static void WP_FlechetteMainFire(gentity_t* ent)
{
	if (!ent)                     // FIX 1: prevent NULL dereference
		return;

	vec3_t angs = {}, start = {};
	float damage = weaponData[WP_FLECHETTE].damage, vel = FLECHETTE_VEL;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	// If we aren't the player, we will cut the velocity and damage of the shots
	if (ent->s.number)
	{
		damage *= 0.75f;
		vel *= 0.5f;
	}

	for (int i = 0; i < FLECHETTE_SHOTS; i++)
	{
		vec3_t fwd = {};
		vectoangles(forward_vec, angs);

		if (i == 0 && ent->s.number == 0)
		{
			// first shot is accurate for the player
		}
		else
		{
			if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
			{
				// no aim spread
			}
			else if (ent->client && NPC_IsNotHavingEnoughForceSight(ent))
			{
				if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
				{
					if (PM_RunningAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FULL)
					{
						angs[PITCH] += Q_flrand(-1.5f, 1.5f) * FLECHETTE_SPREAD;
						angs[YAW] += Q_flrand(-1.5f, 1.5f) * FLECHETTE_SPREAD;
					}
					else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF)
					{
						angs[PITCH] += Q_flrand(-1.2f, 1.2f) * FLECHETTE_SPREAD;
						angs[YAW] += Q_flrand(-1.2f, 1.2f) * FLECHETTE_SPREAD;
					}
					else
					{
						angs[PITCH] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
						angs[YAW] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
					}
				}
				else
				{
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
				}
			}
		}

		AngleVectors(angs, fwd, nullptr, nullptr);

		WP_MissileTargetHint(ent, start, fwd);

		gentity_t* missile = CreateMissile(start, fwd, vel, 10000, ent);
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
#define SPW_FLECHETTE_VEL			3500
#define SPW_FLECHETTE_SPREAD		3.0f
#define SPW_FLECHETTE_SHOTS			6
#define SPW_FLECHETTE_NPC_VEL		1750	// an NPC's (wp_flechette.cpp: half of it at any difficulty)
#define SPW_FLECHETTE_NPC_CUT		0.75f	// an NPC's pellet: this much of it (wp_flechette.cpp)
#define SPW_FLECHETTE_DAMAGE		15
#define SPW_FLECHETTE_ALT_DAMAGE	20		// and its splash; the radius is the same (128)
extern void G_StasisMissileThink(gentity_t * missile);
extern gentity_t* ent_list[MAX_GENTITIES];
extern vec3_t forward, vright, up;
extern void touch_NULL(gentity_t * ent, gentity_t * other, trace_t * trace);

/*
======================================================================

FLECHETTE

======================================================================
*/

//---------------------------------------------------------
static void WP_FlechetteMainFire(gentity_t * ent)
//---------------------------------------------------------
{
	vec3_t angs = { 0 };

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FlechetteMainFire: ent->client is NULL\n");
		return;
	}

	const qboolean npc_shot = WP_MissionNPCShot(ent);
	const int shots = WP_SPA(ent, FLECHETTE_SHOTS, SPW_FLECHETTE_SHOTS);

	for (int i = 0; i < shots; i++)
	{
		vec3_t fwd = { 0 };
		vectoangles(forward, angs);

		if (npc_shot || WP_MissionPlayerShot(ent))
		{
			// Missions, as SP: every pellet scatters, but for the first one of a player
			if ((npc_shot || i) && !WP_MissionNPCSpread(ent, angs, SPW_FLECHETTE_SPREAD))
			{
				WP_MissionPlayerSpread(ent, angs, SPW_FLECHETTE_SPREAD * 1.5f, SPW_FLECHETTE_SPREAD * 1.2f,
					SPW_FLECHETTE_SPREAD, BLASTERMISHAPLEVEL_HALF);
			}
		}
		// add some slop to the alt-fire direction
		else if (i != 0)
		{
			// do nothing on the first shot, it will hit the crosshairs
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * FLECHETTE_SPREAD;
		}
		else
		{
			if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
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
		}

		AngleVectors(angs, fwd, NULL, NULL);

		gentity_t* missile = CreateMissile(muzzle, fwd,
			npc_shot ? SPW_FLECHETTE_NPC_VEL : WP_SPW(ent, FLECHETTE_VEL, SPW_FLECHETTE_VEL), 10000, ent, qfalse);
#endif

		missile->classname = "flech_proj";
		missile->s.weapon = WP_FLECHETTE;

		VectorSet(missile->SHR_maxs, FLECHETTE_SIZE, FLECHETTE_SIZE, FLECHETTE_SIZE);
		VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);

#ifdef SP_GAME
		missile->damage = damage;
#else
		missile->damage = npc_shot ? (int)(SPW_FLECHETTE_DAMAGE * SPW_FLECHETTE_NPC_CUT)
			: WP_SPW(ent, FLECHETTE_DAMAGE, SPW_FLECHETTE_DAMAGE);
#endif
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_FLECHETTE;
#ifdef SP_GAME
		missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
		missile->bounceCount = Q_irand(1, 2);
		missile->s.eFlags |= EF_BOUNCE_SHRAPNEL;

		if (ent->client)          // FIX 2: safe client access
			ent->client->sess.missionStats.shotsFired++;
	}
}
#else
		missile->clipmask = MASK_SHOT;

		// we don't want it to bounce forever
		missile->bounceCount = npc_shot ? Q_irand(1, 2) : Q_irand(5, 8); // (SP: 1 or 2)

		missile->flags |= FL_BOUNCE_SHRAPNEL;
	}
}
#endif

//---------------------------------------------------------
#ifdef SP_GAME
void prox_mine_think(gentity_t* ent)
//---------------------------------------------------------
{
#else
static void prox_mine_think(gentity_t * ent)
//---------------------------------------------------------
{
#endif
	qboolean blow = qfalse;

	// if it isn't time to auto-explode, do a small proximity check
	if (ent->delay > level.time)
	{
		const int count = G_RadiusList(ent->SHR_currentOrigin,
#ifdef SP_GAME
			FLECHETTE_MINE_RADIUS_CHECK,
#else
			WP_SPA(ent->activator, FLECHETTE_MINE_RADIUS_CHECK, 200),
#endif
			ent, qtrue, ent_list);

		for (int i = 0; i < count; i++)
		{
			if (ent_list[i]->client && ent_list[i]->health > 0 && ent->activator && ent_list[i]->s.number != ent->
				activator->s.number)
			{
				blow = qtrue;
				break;
			}
		}
	}
	else
	{
		// well, we must die now
		blow = qtrue;
	}

	if (blow)
	{
#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_WP_Explode;
#else
		ent->think = laserTrapExplode;
#endif
		ent->nextthink = level.time + 200;
	}
	else
	{
		// we probably don't need to do this thinking logic very often...maybe this is fast enough?
		ent->nextthink = level.time + 500;
	}
}

#ifdef SP_GAME
//---------------------------------------------------------
void prox_mine_stick(gentity_t * self, gentity_t * other, const trace_t * trace)
//---------------------------------------------------------
{
	// turn us into a generic entity so we aren't running missile code
	self->s.eType = ET_GENERAL;

	self->s.modelindex = G_ModelIndex("models/weapons2/golan_arms/prox_mine.md3");
	self->e_TouchFunc = touchF_NULL;

	self->contents = CONTENTS_SOLID;
	self->takedamage = qtrue;
	self->health = 5;
	self->e_DieFunc = dieF_WP_ExplosiveDie;

	VectorSet(self->maxs, 5, 5, 5);
	VectorScale(self->maxs, -1, self->mins);

	self->activator = self->owner;
	self->owner = nullptr;

	WP_Stick(self, trace);

	self->e_ThinkFunc = thinkF_prox_mine_think;
	self->nextthink = level.time + 450;

	// sticks for twenty seconds, then auto blows.
	self->delay = level.time + 20000;

	gi.linkentity(self);
}

//----------------------------------------------
void WP_flechette_alt_blow(gentity_t * ent)
//----------------------------------------------
{
	EvaluateTrajectory(&ent->s.pos, level.time, ent->currentOrigin);
	// Not sure if this is even necessary, but correct origins are cool?

	G_RadiusDamage(ent->currentOrigin, ent->owner, ent->splashDamage, ent->splashRadius, nullptr, MOD_EXPLOSIVE_SPLASH);
	G_PlayEffect("flechette/alt_blow", ent->currentOrigin);

	G_FreeEntity(ent);
}

extern void G_StasisMissileThink(gentity_t * missile);
#endif
//----------------------------------------------
void wp_stasis_missile_blow(gentity_t * ent)
//----------------------------------------------
{
	// a missile held by Force Stasis, every frame (g_missile.cpp G_StasisMissile): touched it goes off, its time up
	// it flies on
	G_StasisMissileThink(ent);
}

//------------------------------------------------------------------------------
static void WP_CreateFlechetteBouncyThing(vec3_t start, vec3_t fwd, gentity_t * self)
//------------------------------------------------------------------------------
{
#ifdef SP_GAME
	gentity_t* missile = CreateMissile(start, fwd, 950 + Q_flrand(0.0f, 1.0f) * 700, 1500 + Q_flrand(0.0f, 1.0f) * 2000,
		self, qtrue);
#else
	// (Missions: as fast as in SP, 2026-12-23 an NPC's, 2026-12-24 a player's)
	gentity_t* missile = CreateMissile(start, fwd, WP_SPA(self, 700, 950) + Q_flrand(0.0f, 1.0f) * 700,
		1500 + Q_flrand(0.0f, 1.0f) * 2000,
		self, qtrue);
#endif

	SHR_SET_THINK(missile, WP_flechette_alt_blow);

#ifndef SP_GAME
	missile->activator = self;
#endif

	missile->s.weapon = WP_FLECHETTE;
	missile->classname = "flech_alt";
	missile->mass = 4;

	// How 'bout we give this thing a size...
	VectorSet(missile->SHR_mins, -3.0f, -3.0f, -3.0f);
	VectorSet(missile->SHR_maxs, 3.0f, 3.0f, 3.0f);
	missile->clipmask = MASK_SHOT;

#ifdef SP_GAME
	missile->clipmask &= ~CONTENTS_CORPSE;
#else
	missile->touch = touch_NULL;
#endif

	// normal ones bounce, alt ones explode on impact
	missile->s.pos.trType = TR_GRAVITY;

#ifdef SP_GAME
	missile->s.eFlags |= EF_BOUNCE_HALF;

	missile->damage = weaponData[WP_FLECHETTE].altDamage;
	missile->dflags = 0;
	missile->splashDamage = weaponData[WP_FLECHETTE].altSplashDamage;
	missile->splashRadius = weaponData[WP_FLECHETTE].altSplashRadius;
#else
	missile->flags |= FL_BOUNCE_HALF;
	missile->s.eFlags |= EF_ALT_FIRING;

	missile->bounceCount = 50;

	missile->damage = WP_SPA(self, FLECHETTE_ALT_DAMAGE, SPW_FLECHETTE_ALT_DAMAGE);
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->splashDamage = WP_SPA(self, FLECHETTE_ALT_SPLASH_DAM, SPW_FLECHETTE_ALT_DAMAGE);
	missile->splashRadius = FLECHETTE_ALT_SPLASH_RAD;
#endif

	missile->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;

#ifdef SP_GAME
	missile->methodOfDeath = MOD_FLECHETTE_ALT;
	missile->splashMethodOfDeath = MOD_FLECHETTE_ALT;
#else
	missile->methodOfDeath = MOD_FLECHETTE_ALT_SPLASH;
	missile->splashMethodOfDeath = MOD_FLECHETTE_ALT_SPLASH;
#endif

	VectorCopy(start, missile->pos2);
}

//---------------------------------------------------------
static void WP_FlechetteAltFire(gentity_t * self)
//---------------------------------------------------------
{
	vec3_t dir = { 0 }, start = { 0 }, angs = { 0 };

#ifdef SP_GAME
	vectoangles(forward_vec, angs);
	VectorCopy(muzzle, start);

	WP_TraceSetStart(self, start);
#else
	vectoangles(forward, angs);
	VectorCopy(muzzle, start);

	WP_TraceSetStart(self, start, vec3_origin, vec3_origin);
#endif
	//make sure our start point isn't on the other side of a wall

	if (self->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
#ifdef SP_GAME
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
		G_SetAnim(self, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
	}

	for (int i = 0; i < 2; i++)
	{
		vec3_t fwd = { 0 };
		VectorCopy(angs, dir);

		dir[PITCH] -= Q_flrand(0.0f, 1.0f) * 4 + 8; // make it fly upwards
		dir[YAW] += Q_flrand(-1.0f, 1.0f) * 2;
		AngleVectors(dir, fwd, NULL, NULL);

		WP_CreateFlechetteBouncyThing(start, fwd, self);
#ifdef SP_GAME
		self->client->sess.missionStats.shotsFired++;
#endif
	}
}

//---------------------------------------------------------
void WP_FireFlechette(gentity_t * ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_FlechetteAltFire(ent);
	}
	else
	{
		WP_FlechetteMainFire(ent);
	}
}