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
#define SPW_NPC_STICK_SPREAD		1.8f	// noghri stick, plus what his aim lacks
#define NOGHRI_STICK_VELOCITY		1200
#define NOGHRI_STICK_NPC_DAMAGE		5
#define NOGHRI_STICK_DAMAGE			10 // players and bots (SP: the NPCs do 1/5/10 by skill)
#define NOGHRI_GAS_RADIUS			100 // as SP
extern vec3_t forward, vright, up;
#endif

//---------------------------------------------------------
void WP_FireNoghriStick(gentity_t* ent)
//---------------------------------------------------------
{
	vec3_t dir = { 0 }, angs = { 0 };

#ifdef SP_GAME
	vectoangles(forward_vec, angs);

	if (NPC_IsNotHavingEnoughForceSight(ent))
	{
		//force sight 2+ gives perfect aim
		// add some slop to the main-fire direction
		if (ent->NPC)
		{
#else
	vectoangles(forward, angs);

	if (ent->NPC && WP_MissionNPCSpread(ent, angs, SPW_NPC_STICK_SPREAD + (6 - ent->NPC->currentAim) * 0.25f))
	{
		// Missions: SP's
	}
	else if (ent->s.eType == ET_NPC && ent->NPC && NPC_IsNotHavingEnoughForceSight(ent))
	{
#endif
		// as SP: add some slop to the NPCs' aim (force sight 2+ gives perfect aim)
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * (BLASTER_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f);
			//was 0.5f
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * (BLASTER_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f); //was 0.5f
#ifdef SP_GAME
		}
		else
		{
			// add some slop to the main-fire direction
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
		}
#endif
	}

	AngleVectors(angs, dir, NULL, NULL);

#ifdef SP_GAME
	// FIXME: if temp_org does not have clear trace to inside the bbox, don't shoot!
	constexpr int velocity = 1200;

	WP_TraceSetStart(ent, muzzle);
	//make sure our start point isn't on the other side of a wall

	WP_MissileTargetHint(ent, muzzle, dir);

	gentity_t* missile = CreateMissile(muzzle, dir, velocity, 10000, ent, qfalse);
#else
	gentity_t* missile = CreateMissile(muzzle, dir, NOGHRI_STICK_VELOCITY, 10000, ent, qfalse);
#endif

	missile->classname = "noghri_proj";
	missile->s.weapon = WP_NOGHRI_STICK;

#ifdef SP_GAME
	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			missile->damage = 1;
		}
		else if (g_spskill->integer == 1)
		{
			missile->damage = 5;
		}
		else
		{
			missile->damage = 10;
		}
	}
	else
	{
		missile->damage = 10;
	}

	missile->dflags = DAMAGE_NO_KNOCKBACK;
#else
	missile->damage = WP_MissionNPCShot(ent) ? WP_SPSkillDamage(1, 5, 10) // (Missions: SP's NPC damage, wp_noghri_stick.cpp)
		: ent->s.eType == ET_NPC ? NOGHRI_STICK_NPC_DAMAGE : NOGHRI_STICK_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
#endif
	missile->methodOfDeath = MOD_BLASTER;
#ifdef SP_GAME
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->splashDamage = 0;
	missile->splashRadius = 100;
#else
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = 0;
	missile->splashRadius = NOGHRI_GAS_RADIUS; // the gas cloud's radius
#endif
	missile->splashMethodOfDeath = MOD_GAS;

	//Hmm: maybe spew gas on impact?
}
