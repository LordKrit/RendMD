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
#endif
//---------------------------------------------------------
void WP_FireTurboLaserMissile(gentity_t* ent, vec3_t start, vec3_t dir)
//---------------------------------------------------------
{
	const int velocity = ent->mass; //FIXME: externalize

	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, qfalse);

#ifdef SP_GAME
	//use a custom shot effect
	//missile->s.otherentityNum2 = G_EffectIndex( "turret/turb_shot" );
	//use a custom impact effect
	//missile->s.emplacedOwner = G_EffectIndex( "turret/turb_impact" );

	missile->classname = "turbo_proj";
	missile->s.weapon = WP_TIE_FIGHTER;
#else
	//use a custom shot effect
	missile->s.otherentityNum2 = ent->genericValue14;
	//use a custom impact effect
	missile->s.emplacedOwner = ent->genericValue15;

	missile->classname = "turbo_proj";
	missile->s.weapon = WP_TURRET;
#endif

	missile->damage = ent->damage; //FIXME: externalize
	missile->splashDamage = ent->splashDamage; //FIXME: externalize
	missile->splashRadius = ent->splashRadius; //FIXME: externalize

#ifdef SP_GAME
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;

	missile->methodOfDeath = MOD_EMPLACED; //MOD_TURBLAST; //count as a heavy weap
	missile->splashMethodOfDeath = MOD_EMPLACED; //MOD_TURBLAST;// ?SPLASH;
#else
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_TARGET_LASER; //MOD_TURBLAST; //count as a heavy weap
	missile->splashMethodOfDeath = MOD_TARGET_LASER; //MOD_TURBLAST;// ?SPLASH;
#endif
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;

#ifndef SP_GAME
	//set veh as cgame side owner for purpose of fx overrides
	missile->s.owner = ent->s.number;
#endif

	//set veh as cgame side owner for purpose of fx overrides
	//missile->s.owner = ent->s.number;

	//don't let them last forever
	SHR_SET_THINK(missile, G_FreeEntity);
#ifdef SP_GAME
	missile->nextthink = level.time + 10000; //at 20000 speed, that should be more than enough
#else
	missile->nextthink = level.time + 5000; //at 20000 speed, that should be more than enough
#endif
}

#ifdef SP_GAME
// Emplaced Gun
//---------------------------------------------------------
void WP_EmplacedFire(gentity_t* ent)
{
	if (!ent)   // FIX 1: prevent NULL dereference
		return;

	const float damage = weaponData[WP_EMPLACED_GUN].damage * (ent->NPC ? 0.1f : 1.0f);
	const float vel = EMPLACED_VEL * (ent->NPC ? 0.4f : 1.0f);

	WP_MissileTargetHint(ent, muzzle, forward_vec);

	gentity_t* missile = CreateMissile(muzzle, forward_vec, vel, 10000, ent);

	missile->classname = "emplaced_proj";
	missile->s.weapon = WP_EMPLACED_GUN;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
	missile->methodOfDeath = MOD_EMPLACED;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

	// FIX 2: safe owner assignment
	if (ent->client && !(ent->client->ps.eFlags & EF_LOCKED_TO_WEAPON))
	{
		missile->owner = ent;
	}
	else
	{
		missile->owner = ent->owner;   // safe because ent is guaranteed non-null
	}

	if (missile->owner && missile->owner->e_UseFunc == useF_eweb_use)
	{
		missile->alt_fire = qtrue;
	}

	VectorSet(missile->maxs, EMPLACED_SIZE, EMPLACED_SIZE, EMPLACED_SIZE);
	VectorScale(missile->maxs, -1, missile->mins);

	ent->fxID = ~ent->fxID;
}
#endif
