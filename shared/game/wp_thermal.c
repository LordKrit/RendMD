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
#include "game/w_local.h"
#include <cassert>
#include "game/ghoul2_shared.h"
#include "game/g_shared.h"
#include <cmath>
#include "game/teams.h"
#include "game/g_public.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include "game/weapons.h"
#include <qcommon/q_platform.h>
#else
#include "game/g_things.h"
#include "ghoul2/G2.h" // BONE_ANGLES_POSTMULT (the emplaced gun chair's swivel, 2026-11-18)
#include "game/b_local.h" // AI clips and reloads (2026-11-02): combat points, NPC globals
#include "botlib/be_aas.h"
#include "qcommon/q_shared.h"
#include "game/bg_weapons.h"
#endif
#include "game/bg_public.h"
#include "game/surfaceflags.h"
#ifdef SP_GAME
#include <qcommon/q_string.h>
#include "game/b_public.h"

//---------------------------------------------------------
void thermalDetonatorExplode(gentity_t* ent)
//---------------------------------------------------------
{
	const int thermal_effect = Q_irand(0, 3);

	if (ent->s.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		ent->takedamage = qfalse; // don't allow double deaths!

		G_Damage(ent->activator, ent, ent->owner, vec3_origin, ent->currentOrigin, weaponData[WP_THERMAL].altDamage, 0,
			MOD_EXPLOSIVE);
		G_PlayEffect("thermal/explosion", ent->currentOrigin);
		G_PlayEffect("thermal/shockwave", ent->currentOrigin);

		G_FreeEntity(ent);
	}
	else if (!ent->count)
	{
		G_Sound(ent, G_SoundIndex("sound/weapons/thermal/warning.wav"));
		ent->count = 1;
		ent->nextthink = level.time + 800;
		ent->svFlags |= SVF_BROADCAST; //so everyone hears/sees the explosion?
	}
	else
	{
		vec3_t pos = {};

		VectorSet(pos, ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] + 8);

		ent->takedamage = qfalse; // don't allow double deaths!

		G_RadiusDamage(ent->currentOrigin, ent->owner, weaponData[WP_THERMAL].splashDamage,
			weaponData[WP_THERMAL].splashRadius, nullptr, MOD_EXPLOSIVE_SPLASH);

		if (ent->owner && ent->owner->client->NPC_class == CLASS_JAN && g_SerenityJediEngineMode->integer == 2)
		{
			switch (thermal_effect)
			{
			case 3:
				G_PlayEffect("smoke/smokegrenade", ent->currentOrigin);
				break;
			case 2:
				G_PlayEffect("cryoban/explosion", ent->currentOrigin);
				break;
			case 1:
				G_PlayEffect("flash/faceflash", ent->currentOrigin);
				break;
			default:
				G_PlayEffect("thermal/explosion", ent->currentOrigin);
				break;
			}
		}
		else
		{
			G_PlayEffect("thermal/explosion", ent->currentOrigin);
		}

		G_PlayEffect("thermal/shockwave", ent->currentOrigin);

		G_FreeEntity(ent);
	}
}

//-------------------------------------------------------------------------------------------------------------
void thermal_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
	//-------------------------------------------------------------------------------------------------------------
{
	thermalDetonatorExplode(self);
}
#else
#include <assert.h>
extern gentity_t* WP_FireThermalDetonator(gentity_t* ent, const qboolean alt_fire);
extern vec3_t forward, vright, up;
#endif

//---------------------------------------------------------
#ifdef SP_GAME
qboolean WP_LobFire(const gentity_t* self,
	vec3_t start,
	vec3_t target,
	vec3_t mins,
	vec3_t maxs,
	const int clipmask,
	vec3_t velocity,
	const qboolean trace_path,
	const int ignore_ent_num,
	const int enemy_num,
	float ideal_speed,
	const qboolean must_hit)
{
	// ---------------------------------------------------------------------
	// CONFIGURATION CONSTANTS
	// ---------------------------------------------------------------------
	const float speed_inc = 100.0f;
	constexpr int   max_hits = 7;
	constexpr int   time_step = 500; // ms per trajectory slice
#else
qboolean WP_LobFire(const gentity_t * self, vec3_t start, vec3_t target, vec3_t mins, vec3_t maxs, const int clipmask,
	vec3_t velocity, const qboolean trace_path, const int ignore_ent_num, const int enemy_num,
	float min_speed, float max_speed, float ideal_speed, const qboolean must_hit)
	//---------------------------------------------------------
{
	const float speed_inc = 100.0f;
#endif

	// ---------------------------------------------------------------------
	// INITIALIZATION
	// ---------------------------------------------------------------------
	float best_impact_dist = Q3_INFINITE; //fireSpeed,
#ifdef SP_GAME
	vec3_t shot_vel = {};
	vec3_t fail_case = { 0.0f, 0.0f, 0.0f };
#else
	vec3_t shot_vel = { 0 }, fail_case = { 0 };
#endif
	trace_t trace;
	trajectory_t tr = SHR_ZERO;
	int hit_count = 0;

#ifdef SP_GAME
	// Ensure ideal_speed is valid.
	if (ideal_speed <= 0.0f)
	{
#else
	const int max_hits = 7;

	if (!ideal_speed)
	{
#endif
		ideal_speed = 300.0f;
	}
	else if (ideal_speed < speed_inc)
	{
		ideal_speed = speed_inc;
	}

	float shot_speed = ideal_speed;
	const int skip_num = (int)((ideal_speed - speed_inc) / speed_inc);

#ifndef SP_GAME
	if (!min_speed)
	{
		min_speed = 100;
	}
	if (!max_speed)
	{
		max_speed = 900;
	}
#endif

	// ---------------------------------------------------------------------
	// MAIN ARC‑SEARCH LOOP
	// ---------------------------------------------------------------------
	while (hit_count < max_hits)
	{
		// Compute direction and distance to target.
		vec3_t target_dir = { 0 };
		VectorSubtract(target, start, target_dir);
		const float target_dist = VectorNormalize(target_dir);

		// Compute initial velocity.
		VectorScale(target_dir, shot_speed, shot_vel);

		// Compute travel time and apply gravity compensation.
		float travel_time = target_dist / shot_speed;
#ifdef SP_GAME
		shot_vel[2] += travel_time * 0.5f * g_gravity->value;

		// -----------------------------------------------------------------
		// FIXED BUG:
		// Always store the first computed arc as fail_case.
		// Raven intended this, but their conditional prevented it.
		// This prevents fail_case from remaining {0,0,0}.
		// -----------------------------------------------------------------
		if (hit_count == 0)
		{
			VectorCopy(shot_vel, fail_case);
		}

		// If we are not tracing the path, accept the first arc.
		if (trace_path == qfalse)
		{
			break;
		}

		// -----------------------------------------------------------------
		// PATH TRACING
		// -----------------------------------------------------------------
		qboolean blocked = qfalse;
		vec3_t last_pos = {};
#else
		shot_vel[2] += travel_time * 0.5 * g_gravity.value;

		if (hit_count == 0)
		{
			//save the first (ideal) one as the failCase (fallback value)
			if (!must_hit)
			{
				//default is fine as a return value
				VectorCopy(shot_vel, fail_case);
			}
		}

		if (trace_path)
		{
			vec3_t last_pos = { 0 };
			const int time_step = 500;
			//do a rough trace of the path
			qboolean blocked = qfalse;
#endif

			VectorCopy(start, tr.trBase);
			VectorCopy(shot_vel, tr.trDelta);
			tr.trType = TR_GRAVITY;
			tr.trTime = level.time;

#ifdef SP_GAME
			VectorCopy(start, last_pos);

			// Convert travel time to milliseconds.
			const float travel_ms = travel_time * 1000.0f;

			for (int elapsed = time_step; elapsed < floor(travel_ms) + time_step; elapsed += time_step)
			{
				vec3_t test_pos = {};

				if (static_cast<float>(elapsed) > travel_ms)
				{
					elapsed = static_cast<int>(floor(travel_ms));
#else
			travel_time *= 1000.0f;
			VectorCopy(start, last_pos);

			//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
			for (int elapsed = time_step; elapsed < floor(travel_time) + time_step; elapsed += time_step)
			{
				vec3_t test_pos = { 0 };
				if ((float)elapsed > travel_time)
				{
					//cap it
					elapsed = floor(travel_time);
#endif
				}

				EvaluateTrajectory(&tr, level.time + elapsed, test_pos);

				SHR_Trace(&trace,
					last_pos,
					mins,
					maxs,
					test_pos,
					ignore_ent_num,
					clipmask);

				// Solid collision.
				if (trace.allsolid || trace.startsolid)
				{
					blocked = qtrue;
					break;
				}

				// Hit something.
				if (trace.fraction < 1.0f)
				{
					// Perfect hit: enemy.
					if (trace.entityNum == enemy_num)
					{
						//hit the enemy, that's perfect!
						break;
					}

#ifdef SP_GAME
					// Close enough to target.
					if (trace.plane.normal[2] > 0.7f &&
						DistanceSquared(trace.endpos, target) < 4096.0f)
					{
#else
					if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, target) < 4096)
						//hit within 64 of desired location, should be okay
					{
#endif
						//close enough!
						break;
					}

					// Track best impact distance for fallback.
					const float impact_dist = DistanceSquared(trace.endpos, target);
					if (impact_dist < best_impact_dist)
					{
						best_impact_dist = impact_dist;
						VectorCopy(shot_vel, fail_case);
					}
#ifndef SP_GAME
					blocked = qtrue;
#endif

					// If we hit a breakable enemy entity, store as fallback.
					if (trace.entityNum < ENTITYNUM_WORLD)
					{
						//hit an ent
						const gentity_t* traceEnt = &g_entities[trace.entityNum];
						if (traceEnt != NULL &&
							traceEnt->takedamage &&
							!OnSameTeam(self, traceEnt))
						{
							//hit something breakable, so that's okay
							//we haven't found a clear shot yet so use this as the failcase
							VectorCopy(shot_vel, fail_case);
						}
					}

#ifdef SP_GAME
					blocked = qtrue;
					break;
					}

				// Reached end of arc.
				if (elapsed == static_cast<int>(floor(travel_ms)))
				{
#else
					break;
				}
				if (elapsed == floor(travel_time))
				{
#endif
					//reached end, all clear
					break;
				}

				// Continue tracing.
				VectorCopy(test_pos, last_pos);
				}

			// -----------------------------------------------------------------
			// ADJUST SPEED IF BLOCKED
			// -----------------------------------------------------------------
			if (blocked == qtrue)
			{
				//hit something, adjust speed (which will change arc)
				hit_count++;
				shot_speed = ideal_speed + (hit_count - skip_num) * speed_inc; //from min to max (skipping ideal)

				if (hit_count >= skip_num)
				{
					//skip ideal since that was the first value we tested
					shot_speed += speed_inc; // Skip ideal speed.
#ifndef SP_GAME
				}
			}
			else
			{
				//made it!
				break;
#endif
			}
			}
		else
		{
			// Path is clear — accept this arc.
			break;
		}
				}

	// ---------------------------------------------------------------------
	// FINAL RESULT
	// ---------------------------------------------------------------------
	if (hit_count >= max_hits)
	{
		// Worst case: use best fallback.
		// fail_case is guaranteed valid due to our fix.
		VectorCopy(fail_case, velocity);
		return qfalse;
	}

	// Success: return computed velocity.
	VectorCopy(shot_vel, velocity);
	return qtrue;
			}

#ifdef SP_GAME
//---------------------------------------------------------
void WP_ThermalThink(gentity_t * ent)
//---------------------------------------------------------
{
	qboolean blow = qfalse;

	// Thermal detonators for the player do occasional radius checks and blow up if there are entities in the blast radius
	//	This is done so that the main fire is actually useful as an attack.  We explode anyway after delay expires.

	if (ent->s.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		//blow once creature is underground (done with anim)
		//FIXME: chance of being spit out?  Especially if lots of delay left...
		ent->e_TouchFunc = touchF_NULL; //don't impact on anything
		if (!ent->activator
			|| !ent->activator->client
			|| !ent->activator->client->ps.legsAnimTimer)
		{
			//either something happened to the sand creature or it's done with it's attack anim
			//blow!
			ent->e_ThinkFunc = thinkF_thermalDetonatorExplode;
			ent->nextthink = level.time + Q_irand(50, 2000);
		}
		else
		{
			//keep checking
			ent->nextthink = level.time + TD_THINK_TIME;
		}
		return;
	}
	if (ent->delay > level.time)
	{
		//	Finally, we force it to bounce at least once before doing the special checks, otherwise it's just too easy for the player?
		if (ent->has_bounced)
		{
			const int count = G_RadiusList(ent->currentOrigin, TD_TEST_RAD, ent, qtrue, ent_list);

			for (int i = 0; i < count; i++)
			{
				if (ent_list[i]->s.number == 0)
				{
					// avoid deliberately blowing up next to the player, no matter how close any enemy is..
					//	...if the delay time expires though, there is no saving the player...muwhaaa haa ha
					blow = qfalse;
					break;
				}
				if (ent_list[i]->client
					&& ent_list[i]->client->NPC_class != CLASS_SAND_CREATURE //ignore sand creatures
					&& ent_list[i]->health > 0)
				{
					//FIXME! sometimes the ent_list order changes, so we should make sure that the player isn't anywhere in this list
					blow = qtrue;
				}
			}
		}
	}
	else
	{
		// our death time has arrived, even if nothing is near us
		blow = qtrue;
	}

	if (blow)
	{
		ent->e_ThinkFunc = thinkF_thermalDetonatorExplode;
		ent->nextthink = level.time + 50;
	}
	else
	{
		// we probably don't need to do this thinking logic very often...maybe this is fast enough?
		ent->nextthink = level.time + TD_THINK_TIME;
	}
}

//---------------------------------------------------------
gentity_t* WP_FireThermalDetonator(gentity_t * ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	// Direction and starting point of the throw.
	vec3_t dir = {};
	vec3_t start = {};

	// Damage scaling (NPCs do reduced damage).
	float damage_scale = 1.0f;

	VectorCopy(forward_vec, dir);
	VectorCopy(muzzle, start);

	// Spawn the projectile entity.
	gentity_t* bolt = G_Spawn();
	if (bolt == NULL)
	{
		return NULL;
	}

	bolt->classname = "thermal_detonator";

	// If not the player, cut the damage a bit so we don't get pounded on so much.
	if (ent->s.number != 0)
	{
		damage_scale = TD_NPC_DAMAGE_CUT;
	}

	// Primary fire from the player uses a delayed think; others explode on impact.
	if (alt_fire == qfalse && ent->s.number == 0)
	{
		// Main fire for the player does a little bit of extra thinking.
		bolt->e_ThinkFunc = thinkF_WP_ThermalThink;
		bolt->nextthink = level.time + TD_THINK_TIME;
		bolt->delay = level.time + TD_TIME; // How long 'til she blows.
	}
	else
	{
		bolt->e_ThinkFunc = thinkF_thermalDetonatorExplode;
		bolt->nextthink = level.time + TD_TIME; // How long 'til she blows.
	}

	bolt->mass = 10;

	// Give the projectile a physical size.
	VectorSet(bolt->mins, -4.0f, -4.0f, -4.0f);
	VectorSet(bolt->maxs, 4.0f, 4.0f, 4.0f);

	bolt->clipmask = MASK_SHOT;
	bolt->clipmask &= ~CONTENTS_CORPSE;
	bolt->contents = CONTENTS_SHOTCLIP;

	bolt->takedamage = qtrue;
	bolt->health = 15;
	bolt->e_DieFunc = dieF_thermal_die;

	// Make sure our start point isn't on the other side of a wall.
	WP_TraceSetStart(ent, start);

	// ---------------------------------------------------------------------
	// CHARGE AMOUNT (PLAYER ONLY)
	// ---------------------------------------------------------------------
	float charge_amount = 1.0f; // Default full charge.

	if (ent->client != NULL)
	{
		charge_amount = static_cast<float>(level.time - ent->client->ps.weaponChargeTime);
	}

	// Normalize charge amount by TD_VELOCITY.
	charge_amount /= static_cast<float>(TD_VELOCITY);

	if (charge_amount > 1.0f)
	{
		charge_amount = 1.0f;
	}
	else if (charge_amount < TD_MIN_CHARGE)
	{
		charge_amount = TD_MIN_CHARGE;
	}

	// ---------------------------------------------------------------------
	// THROW SPEED / SHOOTER LOGIC
	// ---------------------------------------------------------------------
	float thrown_speed = static_cast<float>(TD_VELOCITY);

	qboolean this_is_a_shooter = qfalse;
	if (ent->classname != NULL && Q_stricmp("misc_weapon_shooter", ent->classname) == 0)
	{
		this_is_a_shooter = qtrue;
	}

	if (this_is_a_shooter == qtrue)
	{
		// Allow misc_weapon_shooter to override speed via ent->delay.
		if (ent->delay != 0)
		{
			thrown_speed = static_cast<float>(ent->delay);
		}
	}

	// ---------------------------------------------------------------------
	// INITIAL TRAJECTORY
	// ---------------------------------------------------------------------
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->owner = ent;

	VectorScale(dir, thrown_speed * charge_amount, bolt->s.pos.trDelta);

	// Give a little upward boost if the thrower is alive.
	if (ent->health > 0)
	{
		bolt->s.pos.trDelta[2] += 120.0f;

		// -----------------------------------------------------------------
		// NPC / SHOOTER LOBBED FIRE AT ENEMY
		// -----------------------------------------------------------------
		if (((ent->NPC != NULL) ||
			((ent->s.number != 0) && this_is_a_shooter == qtrue)) &&
			ent->enemy != NULL)
		{
			// NPC or misc_weapon_shooter with an enemy.
			// NOTE: We assume the entity is facing this direction.

			vec3_t target = {};
			VectorCopy(ent->enemy->currentOrigin, target);

			// If enemy is not above us, bias slightly short.
			if (target[2] <= start[2])
			{
				vec3_t vec = {};
				VectorSubtract(target, start, vec);
				VectorNormalize(vec);
				VectorMA(target, Q_flrand(0.0f, -32.0f), vec, target); // Throw a little short.
			}

			// Aim error based on NPC aim (if available).
			float aim_error_scale = 0.0f;
			if (ent->NPC != NULL)
			{
				aim_error_scale = static_cast<float>((6 - ent->NPC->currentAim) * 2);
			}

			target[0] += Q_flrand(-5.0f, 5.0f) + Q_flrand(-1.0f, 1.0f) * aim_error_scale;
			target[1] += Q_flrand(-5.0f, 5.0f) + Q_flrand(-1.0f, 1.0f) * aim_error_scale;
			target[2] += Q_flrand(-5.0f, 5.0f) + Q_flrand(-1.0f, 1.0f) * aim_error_scale;

			// Use lob fire to adjust the arc toward the enemy.
			// ideal_speed = 0.0f (use default), must_hit = qfalse (fallback allowed).
			WP_LobFire(ent,
				start,
				target,
				bolt->mins,
				bolt->maxs,
				bolt->clipmask,
				bolt->s.pos.trDelta,
				qtrue,
				ent->s.number,
				ent->enemy->s.number,
				0.0f,
				qfalse);
		}
		// -----------------------------------------------------------------
		// SHOOTER FIRING AT A POSITION (NO ENEMY ENTITY)
		// -----------------------------------------------------------------
		else if (this_is_a_shooter == qtrue &&
			ent->target != NULL &&
			!VectorCompare(ent->pos1, vec3_origin))
		{
			// misc_weapon_shooter firing at a fixed position (pos1).
			// enemy_num is irrelevant here, so pass 0.
			WP_LobFire(ent,
				start,
				ent->pos1,
				bolt->mins,
				bolt->maxs,
				bolt->clipmask,
				bolt->s.pos.trDelta,
				qtrue,
				ent->s.number,
				0,
				0.0f,
				qfalse);
		}
	}

	// ---------------------------------------------------------------------
	// BOUNCE / ALT‑FIRE BEHAVIOUR
	// ---------------------------------------------------------------------
	if (alt_fire == qtrue)
	{
		bolt->alt_fire = qtrue;
	}
	else
	{
		// Normal fire bounces.
		bolt->s.eFlags |= EF_BOUNCE_HALF;
	}

	// Looping sound while in flight.
	bolt->s.loopSound = G_SoundIndex("sound/weapons/thermal/thermloop.wav");

	// Damage setup.
	bolt->damage = weaponData[WP_THERMAL].damage * damage_scale;
	bolt->dflags = 0;
	bolt->splashDamage = weaponData[WP_THERMAL].splashDamage * damage_scale;
	bolt->splashRadius = weaponData[WP_THERMAL].splashRadius;

	// Missile setup.
	bolt->s.eType = ET_MISSILE;
	bolt->svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_THERMAL;

	if (alt_fire == qtrue)
	{
		bolt->methodOfDeath = MOD_THERMAL_ALT;
		bolt->splashMethodOfDeath = MOD_THERMAL_ALT;
	}
	else
	{
		bolt->methodOfDeath = MOD_THERMAL;
		bolt->splashMethodOfDeath = MOD_THERMAL;
	}

	// Initial trajectory timing and position.
	bolt->s.pos.trTime = level.time;
	VectorCopy(start, bolt->s.pos.trBase);

	// Snap velocity for net bandwidth savings.
	SnapVector(bolt->s.pos.trDelta);

	VectorCopy(start, bolt->currentOrigin);
	VectorCopy(start, bolt->pos2);

	return bolt;
}
#endif

//---------------------------------------------------------
gentity_t* WP_DropThermal(gentity_t * ent)
//---------------------------------------------------------
{
#ifdef SP_GAME
	AngleVectors(ent->client->ps.viewangles, forward_vec, vright_vec, up);
	CalcEntitySpot(ent, SPOT_WEAPON, muzzle);
#else
	AngleVectors(ent->client->ps.viewangles, forward, vright, up);
#endif
	return WP_FireThermalDetonator(ent, qfalse);
}