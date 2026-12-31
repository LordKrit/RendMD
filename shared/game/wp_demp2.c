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
#include "game/weapons.h"
#define SPW_DEMP2_VEL				1800
#define SPW_DEMP2_DAMAGE			15
#define SPW_DEMP2_ALT_DAMAGE		15		// the blast's damage to everyone it reaches, whatever the charge (wp_demp2.cpp)
extern vec3_t forward, vright, up;
#endif
//---------------------------------------------------------
static void WP_DEMP2_MainFire(gentity_t* ent)
//---------------------------------------------------------
{
#ifdef SP_GAME
	vec3_t start = {};
	int damage = weaponData[WP_DEMP2].damage;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
	//make sure our start point isn't on the other side of a wall

	WP_MissileTargetHint(ent, start, forward_vec);

	gentity_t* missile = CreateMissile(start, forward_vec, DEMP2_VELOCITY, 10000, ent);
#else
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(DEMP2_NPC_DAMAGE_EASY, DEMP2_NPC_DAMAGE_NORMAL, DEMP2_NPC_DAMAGE_HARD)
		: WP_SPW(ent, DEMP2_DAMAGE, SPW_DEMP2_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, forward, WP_SPA(ent, DEMP2_VELOCITY, SPW_DEMP2_VEL), 10000, ent, qfalse);
#endif

	missile->classname = "demp2_proj";
	missile->s.weapon = WP_DEMP2;

#ifdef SP_GAME
	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = DEMP2_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = DEMP2_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = DEMP2_NPC_DAMAGE_HARD;
		}
	}
#endif

	VectorSet(missile->SHR_maxs, DEMP2_SIZE, DEMP2_SIZE, DEMP2_SIZE);
	VectorScale(missile->SHR_maxs, -1, missile->SHR_mins);

	missile->damage = damage;

	missile->dflags = DAMAGE_DEATH_KNOCKBACK;

	missile->methodOfDeath = MOD_DEMP2;
#ifdef SP_GAME
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
#else
	missile->clipmask = MASK_SHOT;
#endif

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

// NOTE: this is 100% for the demp2 alt-fire effect, so changes to the visual effect will affect game side demp2 code
//--------------------------------------------------
void DEMP2_AltRadiusDamage(gentity_t* ent)
{
#ifdef SP_GAME
	float frac = (level.time - ent->fx_time) / 1300.0f; // synchronize with demp2 effect
#else
	// a mission's blast is SP's (2026-12-24): it grows for 1.3 s, not 0.8, to 200 whatever the charge (it grew to 1.8 times
	// that), hits everybody once, him too, and shocks for 2 s
	const qboolean as_sp = BG_MissionWeaponsSP();
	float frac = (level.time - ent->genericValue5) / (as_sp ? 1300.0f : 800.0f); // (cgame: FX_DEMP2_AltDetonate)

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int iEntityList[MAX_GENTITIES];
#endif
	static gentity_t* entity_list[MAX_GENTITIES];

#ifdef SP_GAME
	int i = 0;
	vec3_t mins{}, maxs{};
	vec3_t v{}, dir = {};
#else
	gentity_t* my_owner = NULL;
	int i = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t v = { 0 }, dir = { 0 };

	if (ent->r.ownerNum >= 0 &&
		ent->r.ownerNum < MAX_GENTITIES)
	{
		my_owner = &g_entities[ent->r.ownerNum];
	}

	if (!my_owner || !my_owner->inuse || !my_owner->client)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}
#endif

	frac *= frac * frac;
	// yes, this is completely ridiculous...but it causes the shell to grow slowly then "explode" at the end

	float radius = frac * 200.0f;

#ifndef SP_GAME
	float fact = as_sp ? 1.0f : ent->count * 0.6f;
	if (fact < 1.0f)
	{
		fact = 1.0f;
	}

	radius *= fact;
#endif
	// 200 is max radius...the model is aprox. 100 units tall...the fx draw code mults. this by 2.

	for (i = 0; i < 3; i++)
	{
		mins[i] = ent->SHR_currentOrigin[i] - radius;
		maxs[i] = ent->SHR_currentOrigin[i] + radius;
	}

#ifdef SP_GAME
	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#else
	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

	for (i = 0; i < num_listed_entities; i++)
	{
		entity_list[i] = &g_entities[iEntityList[i]];
	}
#endif

	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* gent = entity_list[e];

#ifdef SP_GAME
		if (!gent->takedamage || !gent->contents)
		{
#else
		if (!gent || !gent->takedamage || !gent->r.contents)
		{
#endif
			continue;
		}

		// find the distance from the edge of the bounding box
		for (i = 0; i < 3; i++)
		{
			if (ent->SHR_currentOrigin[i] < gent->SHR_absmin[i])
			{
				v[i] = gent->SHR_absmin[i] - ent->SHR_currentOrigin[i];
			}
			else if (ent->SHR_currentOrigin[i] > gent->SHR_absmax[i])
			{
				v[i] = ent->SHR_currentOrigin[i] - gent->SHR_absmax[i];
			}
			else
			{
				v[i] = 0;
			}
		}

		// shape is an ellipsoid, so cut vertical distance in half`
		v[2] *= 0.5f;

		const float dist = VectorLength(v);

		if (dist >= radius)
		{
			// shockwave hasn't hit them yet
			continue;
		}

#ifdef SP_GAME
		if (dist < ent->radius)
		{
#else
		if (as_sp ? dist < ent->radius : dist + 16.0f * ent->count < ent->genericValue6)
		{
#endif
			// shockwave has already hit this thing...
			continue;
		}

		VectorCopy(gent->SHR_currentOrigin, v);
		VectorSubtract(v, ent->SHR_currentOrigin, dir);

		// push the center of mass higher than the origin so players get knocked into the air more
		dir[2] += 12;

#ifdef SP_GAME
		G_Damage(gent, ent, ent->owner, dir, ent->currentOrigin, weaponData[WP_DEMP2].altDamage, DAMAGE_DEATH_KNOCKBACK, ent->splashMethodOfDeath);
#else
		if (gent != my_owner || as_sp)
		{
			G_Damage(gent, my_owner, my_owner, dir, ent->r.currentOrigin,
				ent->damage, DAMAGE_DEATH_KNOCKBACK, ent->splashMethodOfDeath);
#endif

			if (gent->takedamage && gent->client)
			{
#ifdef SP_GAME
				gent->s.powerups |= 1 << PW_SHOCKED;

				if (gent->client->NPC_class == CLASS_VEHICLE &&
					gent->m_pVehicle && (gent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER || gent->m_pVehicle->
						m_pVehicleInfo->type == VH_WALKER))
				{
					//do some extra stuff to speeders/walkers
					gent->client->ps.powerups[PW_SHOCKED] = level.time + Q_irand(3000, 4000);
				}
				else
				{
					//don't do this to fighters
					gent->client->ps.powerups[PW_SHOCKED] = level.time + 2000;
				}

				Saboteur_Decloak(gent, Q_irand(3000, 10000));
#else
				if (gent->client->ps.electrifyTime < level.time)
				{
					if (gent->s.eType == ET_NPC &&
						gent->s.NPC_class == CLASS_VEHICLE &&
						gent->m_pVehicle &&
						(gent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
							gent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER))
					{
						gent->client->ps.electrifyTime = level.time + Q_irand(3000, 4000);
					}
					else if (gent->s.NPC_class != CLASS_VEHICLE ||
						(gent->m_pVehicle &&
							gent->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER))
					{
						gent->client->ps.electrifyTime = level.time + (as_sp ? 2000 : Q_irand(300, 800));
					}
				}
#endif
				if (gent->client->ps.powerups[PW_CLOAKED])
				{
#ifdef SP_GAME
					//disable cloak temporarily
					player_Decloak(gent);
#else
					jedi_decloak(gent);
					gent->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
				}

				if (gent->client->ps.powerups[PW_SPHERESHIELDED])
				{
					Sphereshield_Off(gent);
#endif
					gent->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
				}
			}
		}

#ifdef SP_GAME
		// store the last fraction so that next time around we can test against those things that fall between that last point and where the current shockwave edge is
		ent->radius = radius;
#else
		}

	ent->genericValue6 = radius;
	ent->radius = radius; // (a mission's: not cut to a whole number, whoever stood close was hit up to five times)
#endif

	if (frac < 1.0f)
	{
		// shock is still happening so continue letting it expand
		ent->nextthink = level.time + 50;
	}
	else
	{
#ifdef SP_GAME
		// shock is done - free the entity, otherwise every charged shot stays in use forever
		// and a long fight ends with "G_Spawn: no free entities"
		G_FreeEntity(ent);
#else
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
#endif
	}
		}

//---------------------------------------------------------
void DEMP2_AltDetonate(gentity_t * ent)
//---------------------------------------------------------
{
	G_SetOrigin(ent, ent->SHR_currentOrigin);

#ifdef SP_GAME
	// start the effects, unfortunately, I wanted to do some custom things that I couldn't easily do with the fx system, so part of it uses an event and localEntities
	G_PlayEffect("demp2/altDetonate", ent->currentOrigin, ent->pos1);
	G_AddEvent(ent, EV_DEMP2_ALT_IMPACT, ent->count * 2);

	ent->fx_time = level.time;
	ent->radius = 0;
#else
	if (!ent->pos1[0] && !ent->pos1[1] && !ent->pos1[2])
	{
		//don't play effect with a 0'd out directional vector
		ent->pos1[1] = 1;
	}
	//Let's just save ourself some bandwidth and play both the effect and sphere spawn in 1 event
	gentity_t* ef_ent = G_PlayEffect(EFFECT_EXPLOSION_DEMP2ALT, ent->r.currentOrigin, ent->pos1);

	if (ef_ent)
	{
		ef_ent->s.weapon = ent->count * 2;
	}

	ent->genericValue5 = level.time;
	ent->genericValue6 = 0;
	ent->radius = 0;
#endif
	ent->nextthink = level.time + 50;
	SHR_SET_THINK(ent, DEMP2_AltRadiusDamage);
	ent->s.eType = ET_GENERAL; // make us a missile no longer
}

//---------------------------------------------------------
static void WP_DEMP2_AltFire(gentity_t * ent)
//---------------------------------------------------------
{
#ifdef SP_GAME
	int damage = weaponData[WP_DEMP2].altDamage; // (read the REPEATER's; nothing reads the missile's own number: the blast deals the alt damage itself, DEMP2_AltRadiusDamage)
	vec3_t start = {};
	trace_t tr;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
#else
	int damage = DEMP2_ALT_DAMAGE;
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr;

	VectorCopy(muzzle, start);

	VectorMA(start, DEMP2_ALT_RANGE, forward, end);

	if (ent->client->ps.BlasterAttackChainCount > WP_SPW(ent, BLASTERMISHAPLEVEL_HALF, BLASTERMISHAPLEVEL_FULL))
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
#endif
	//make sure our start point isn't on the other side of a wall

	int count = (level.time - ent->client->ps.weaponChargeTime) /
#ifdef SP_GAME
		DEMP2_CHARGE_UNIT;
#else
		WP_SPA(ent, DEMP2_CHARGE_UNIT, 500.0f);
#endif

#ifndef SP_GAME
	const int origcount = count;
#endif

	if (count < 1)
	{
		count = 1;
	}
	else if (count > 3)
	{
		count = 3;
	}

#ifdef SP_GAME
	damage *= 1 + count * (count - 1); // yields damage of 12,36,84...gives a higher bonus for longer charge

	// the shot can travel a whopping 4096 units in 1 second. Note that the shot will auto-detonate at 4096 units...we'll see if this looks cool or not
	WP_MissileTargetHint(ent, start, forward_vec);
	gentity_t* missile = CreateMissile(start, forward_vec, DEMP2_ALT_RANGE, 1000, ent, qtrue);

	// letting it know what the charge size is.
	missile->count = count;
#else
	float fact = count * 0.8;
	if (fact < 1)
	{
		fact = 1;
	}
	damage *= fact;

	if (!origcount)
	{
		//this was just a tap-fire
		damage = 1;
	}
	if (WP_MissionPlayerShot(ent))
	{
		// SP (wp_demp2.cpp DEMP2_AltRadiusDamage): the blast deals the DEMP2's alt damage, 15, to everyone it reaches,
		// whatever the charge and also on a tap - the charge only makes the shell look thicker. (SP's WP_DEMP2_AltFire works
		// out a charged number as well, but nothing reads it: an alt shot never runs the missile's own impact.)
		damage = SPW_DEMP2_ALT_DAMAGE;
	}

	trap->Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);

	// seen on its way and where it goes off, as SP's shell (2026-12-24)
	AddBeamSightEvents(ent, muzzle, tr.endpos);
	AddSoundEvent(ent, tr.endpos, 256, AEL_SUSPICIOUS, qfalse, qtrue);
	AddSightEvent(ent, tr.endpos, 512, AEL_DISCOVERED, 75);

	gentity_t* missile = G_Spawn();
	G_SetOrigin(missile, tr.endpos);
#endif
	//In SP the impact actually travels as a missile based on the trace fraction, but we're
	//just going to be instant. -rww

	VectorCopy(tr.plane.normal, missile->pos1);

#ifndef SP_GAME
	missile->count = count;
#endif

	missile->classname = "demp2_alt_proj";
	missile->s.weapon = WP_DEMP2;

	SHR_SET_THINK(missile, DEMP2_AltDetonate);
#ifndef SP_GAME
	missile->nextthink = level.time;
#endif

	missile->splashDamage = missile->damage = damage;
#ifdef SP_GAME
	missile->splashMethodOfDeath = missile->methodOfDeath = MOD_DEMP2_ALT;
	missile->splashRadius = weaponData[WP_DEMP2].altSplashRadius;
#else
	// (2026-12-25) missions: as SP's. As the main fire's it counted as a stun hit: 10 damage, and shocked for half a second
	missile->splashMethodOfDeath = missile->methodOfDeath = WP_SPA(ent, MOD_DEMP2, MOD_DEMP2_ALT);
	missile->splashRadius = DEMP2_ALT_SPLASHRADIUS;

	missile->r.ownerNum = ent->s.number;
#endif

	missile->dflags = DAMAGE_DEATH_KNOCKBACK;

#ifdef SP_GAME
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
#else
	missile->clipmask = MASK_SHOT;
#endif

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

//---------------------------------------------------------
void WP_FireDEMP2(gentity_t * ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_DEMP2_AltFire(ent);
	}
	else
	{
		WP_DEMP2_MainFire(ent);
	}
}