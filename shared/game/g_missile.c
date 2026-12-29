/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2019 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "game/g_local.h"
#include "game/g_things.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/bg_local.h"
#include "cgame/cg_local.h"
#include "game/b_local.h"

#ifdef _DEBUG
#include <float.h>
#endif //_DEBUG
#include <rd-common/mdx_format.h>
#include "game/ghoul2_shared.h"
#include "game/g_public.h"
#include "game/statindex.h"
#include "game/anims.h"
#include <string.h>
#include "game/surfaceflags.h"
#include "game/ai.h"
#include "game/teams.h"
#include "game/hitlocs.h"
#include "game/g_shared.h"
#include <qcommon/q_color.h>
#include <cassert>
#include "game/b_public.h"
#include <cgame/cg_camera.h>
#include <qcommon/q_string.h>
#include "game/g_vehicles.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_math.h>
#include "game/weapons.h"
#include "game/bg_public.h"

constexpr auto TASER_DAMAGE = 20;
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker);
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);
extern int WP_SaberMustBoltBlockJKAMode(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
#else
#include "game/w_saber.h"
#include "qcommon/q_shared.h"
#include "game/bg_vehicles.h"
#include "game/b_public.h"
#include <qcommon/q_math.h>
#include "game/bg_weapons.h"
#include "game/bg_public.h"
#include "game/g_public.h"
#include "game/anims.h"
#include "game/surfaceflags.h"
#include <string.h>
#include <qcommon/q_string.h>
#include "game/teams.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_color.h>

#define	MISSILE_PRESTEP_TIME	50

#define TASER_DAMAGE			20
#endif
extern int WP_SaberMustBoltBlock(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
extern qboolean WP_SaberBlockBolt_AMD(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBounceDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
#ifndef SP_GAME
void wp_stasis_missile_blow(gentity_t* ent);
vec3_t g_crosshairWorldCoord = { 0, 0, 0 };
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
extern qboolean WP_BrokenBoltBlockKnockBack(gentity_t* victim);
void WP_HandleBoltBlock(gentity_t* bolt, gentity_t* blocker, trace_t* trace, vec3_t fwd);
extern int G_PickPainAnim(const gentity_t* self, vec3_t point, int hit_loc);
extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, int mod);
#endif
extern qboolean WP_BoltBlockVictimFatigued(gentity_t* victim);
#include "game/g_grievous.h"

#ifdef SP_GAME
extern qboolean wp_bolt_block_victim_reflected(gentity_t* victim);
void WP_HandleBoltBlock(gentity_t* player, gentity_t* bolt, vec3_t forward);
extern void G_BlastDown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength);
constexpr auto MISSILE_PRESTEP_TIME = 50;
extern int G_PickPainAnim(const gentity_t* self, const vec3_t point, int hit_loc);
//-------------------------------------------------------------------------
static void G_MissileBounceEffect(const gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		if (hit_world)
		{
			G_PlayEffect("bowcaster/bounce_wall", org, dir);
		}
		else
		{
			G_PlayEffect("bowcaster/deflect", ent->currentOrigin, dir);
		}
		break;
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
	case WP_SBD_BLASTER:
	case WP_BLASTER_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
	case WP_DROIDEKA:
	case WP_JAWA:
		G_PlayEffect("blaster/deflect", ent->currentOrigin, dir);
		break;
	default:
	{
		gentity_t* tent = G_TempEntity(org, EV_GRENADE_BOUNCE);
		VectorCopy(dir, tent->pos1);
		tent->s.weapon = ent->s.weapon;
	}
	break;
	}
}
#else
/*
 * Safety helper: validate entity index before indexing g_entities.
 * Prevents crashes if an entity's ownerNum is invalid/out of range.
 */
static gentity_t* G_GetEntitySafe(int idx)
{
	if (idx >= 0 && idx < MAX_GENTITIES)
	{
		return &g_entities[idx];
	}
	return NULL;
}
//////////////////// Boltblock new ////////////////////////////////

static void g_manual_block_missile(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// Safety: validate pointers (bug fix)
	if (!ent || !missile)
	{
		return;
	}

	vec3_t bounce_dir = { 0 };

	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	if (ent->client)
	{
		vec3_t missile_dir = { 0 };

		// Use blocker view direction
		AngleVectors(ent->client->ps.viewangles, missile_dir, NULL, NULL);

		// Project missile_dir onto forward
		VectorCopy(missile_dir, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else
	{
		// Fallback: use forward direction
		VectorCopy(forward, bounce_dir);
		VectorNormalize(bounce_dir);
	}

	// Add random slop
	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-1.0f, 1.0f);
	}

	VectorNormalize(bounce_dir);

	// Reapply original speed
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

	// Update trajectory
	missile->s.pos.trTime = level.time;
	VectorCopy(missile->r.currentOrigin, missile->s.pos.trBase);

	// Transfer ownership (except sabers and G2 parts)
	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = ent->s.number;
	}

	// Stop homing on rockets
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->think = NULL;
		missile->nextthink = 0;
	}
}

// The one who shot a bolt (SP's missile->owner; MP keeps him in r.ownerNum), or NULL
static gentity_t* G_BoltShooter(const gentity_t* missile)
{
	if (missile->r.ownerNum >= 0 && missile->r.ownerNum < ENTITYNUM_WORLD && g_entities[missile->r.ownerNum].inuse)
	{
		return &g_entities[missile->r.ownerNum];
	}
	return NULL;
}

// The closest living enemy (by team) in front of self that he can see, else fallback, as SP (AI_Jedi.c
// jedi_find_enemy_in_cone, without its NPC sight event) 2026-12-14
static gentity_t* G_BoltBlockEnemyInCone(const gentity_t* self, gentity_t* fallback, const float min_dot)
{
	static int entity_list[MAX_GENTITIES]; // too big for the stack
	vec3_t forward = { 0 }, mins = { 0 }, maxs = { 0 };
	gentity_t* best_enemy = fallback;
	float best_dist = Q3_INFINITE;

	if (!self || !self->client)
	{
		return fallback;
	}

	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - 1024.0f;
		maxs[i] = self->r.currentOrigin[i] + 1024.0f;
	}
	const int num_listed = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	for (int e = 0; e < num_listed; e++)
	{
		gentity_t* check = &g_entities[entity_list[e]];
		vec3_t dir = { 0 };
		trace_t tr;

		if (check == self || !check->inuse || !check->client || check->health <= 0
			|| check->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		// (MP only: no spectators, no one still connecting)
		if (check->s.number < MAX_CLIENTS && (check->client->pers.connected != CON_CONNECTED
			|| check->client->sess.sessionTeam == TEAM_SPECTATOR))
		{
			continue;
		}
		if (!trap->InPVS(check->r.currentOrigin, self->r.currentOrigin))
		{
			continue;
		}

		VectorSubtract(check->r.currentOrigin, self->r.currentOrigin, dir);
		const float dist = VectorNormalize(dir);

		if (DotProduct(dir, forward) < min_dot)
		{
			continue;
		}

		trap->Trace(&tr, self->r.currentOrigin, vec3_origin, vec3_origin, check->r.currentOrigin, self->s.number,
			MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != check->s.number)
		{
			continue;
		}

		if (dist < best_dist)
		{
			best_dist = dist;
			best_enemy = check;
		}
	}
	return best_enemy;
}

static void G_MissileBounceEffect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		if (hit_world)
		{
			G_PlayEffectID(G_EffectIndex("bowcaster/bounce_wall"), org, dir);
		}
		else
		{
			G_PlayEffectID(G_EffectIndex("bowcaster/deflect"), ent->r.currentOrigin, dir);
		}
		break;
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_REBELRIFLE:
	case WP_REY:
	case WP_JANGO:
	case WP_BOBA:
	case WP_CLONEPISTOL:
	case WP_DROIDEKA:
	case WP_WRIST_BLASTER: // (SP: blaster/deflect for every bolt, 2026-12-15)
		G_PlayEffectID(G_EffectIndex("blaster/deflect"), ent->r.currentOrigin, dir);
		break;
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		G_PlayEffectID(G_EffectIndex("repeater/deflectblock"), ent->r.currentOrigin, dir);
		break;
	default:
	{
		gentity_t* tent = G_TempEntity(org, EV_GRENADE_BOUNCE);
		VectorCopy(org, tent->s.origin);
		VectorCopy(dir, tent->s.angles);
		tent->s.eventParm = 0;
		tent->s.weapon = 0; //saberNum
		tent->s.legsAnim = 0; //bladeNum
	}
	break;
	}
}
#endif

// G_MissileReflectEffect as SP (g_missile.cpp) 2026-12-14: the repeater's bolt too gets "blaster/deflect" (it had
// "repeater/deflectblock"), and only a human player's view shakes (it sent the shake for NPCs too)
void G_MissileReflectEffect(const gentity_t* ent, vec3_t dir)
{
	switch (ent->s.weapon)
	{
	case WP_BOWCASTER:
		SHR_PlayEffect("bowcaster/deflect", ent->SHR_currentOrigin, dir);
		break;
#ifdef SP_GAME
	case WP_BLASTER:
	case WP_BRYAR_PISTOL:
	case WP_SBD_BLASTER:
	case WP_BLASTER_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
	case WP_DROIDEKA:
	case WP_JAWA:
		G_PlayEffect("blaster/deflect", ent->currentOrigin, dir);
		break;
	default:
		SHR_PlayEffect("blaster/deflect", ent->SHR_currentOrigin, dir);
		break;
	}

	if (ent->owner && !ent->owner->NPC)
	{
		CGCam_BlockShakeSP(0.45f, 100);
	}
}

static void G_MissileBounceBeskarEffect(const gentity_t* ent, vec3_t dir)
{
#else
	default:
		SHR_PlayEffect("blaster/deflect", ent->SHR_currentOrigin, dir);
		break;
	}

	// ent is the bolt: shake the view of the one it belongs to now (the blocker), if he is a player
	{
		gentity_t* blocker = G_GetEntitySafe(ent->r.ownerNum);

		if (blocker && blocker->client && blocker->s.number < MAX_CLIENTS && !(blocker->r.svFlags & SVF_BOT))
		{
			CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
		}
	}
}
static void G_MissileBounceBeskarEffect(gentity_t* ent, vec3_t org, vec3_t dir, const qboolean hit_world)
{
#endif
	SHR_PlayEffect("blaster/beskar_impact", ent->SHR_currentOrigin, dir);

#ifdef SP_GAME
	if (ent->owner && !ent->owner->NPC)
	{
		CGCam_BlockShakeSP(0.45f, 100);
	}
}

//-------------------------------------------------------------------------
static void G_MissileStick(gentity_t* missile, gentity_t* other, trace_t* tr)
{
	if (other->NPC || !Q_stricmp(other->classname, "misc_model_breakable"))
	{
		vec3_t velocity = {};

		const int hit_time = level.previousTime + (level.time - level.previousTime) * tr->fraction;

		EvaluateTrajectoryDelta(&missile->s.pos, hit_time, velocity);

		const float dot = DotProduct(velocity, tr->plane.normal);
		G_SetOrigin(missile, tr->endpos);
		VectorMA(velocity, -1.6f * dot, tr->plane.normal, missile->s.pos.trDelta);
		VectorMA(missile->s.pos.trDelta, 10, tr->plane.normal, missile->s.pos.trDelta);
		missile->s.pos.trTime = level.time - 10; // move a bit on the first frame

		// check for stop
		if (tr->entityNum >= 0 && tr->entityNum < ENTITYNUM_WORLD &&
			tr->plane.normal[2] > 0.7 && missile->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			missile->nextthink = level.time + 100;
		}
		else
		{
			// fall till we hit the ground
			missile->s.pos.trType = TR_GRAVITY;
		}

		return; // don't stick yet
	}

	if (missile->e_TouchFunc != touchF_NULL)
	{
		GEntity_TouchFunc(missile, other, tr);
	}

	G_AddEvent(missile, EV_MISSILE_STICK, 0);

	if (other->s.eType == ET_MOVER || other->e_DieFunc == dieF_funcBBrushDie || other->e_DieFunc == dieF_funcGlassDie)
	{
		// movers and breakable brushes need extra info...so sticky missiles can ride lifts and blow up when the thing they are attached to goes away.
		missile->s.groundEntityNum = tr->entityNum;
	}
}

/*
================
G_MissileBouncedoffSaber

Reflect or deflect a missile that has just been blocked by a saber.
Keeps original behaviour, but:
- Adds safety checks (null guards, client guards).
- Cleans structure and removes duplication where safe.
- Documents intent at each step.
================
*/
extern gentity_t* jedi_find_enemy_in_cone(const gentity_t* self, gentity_t* fallback, float minDot);
vec3_t g_crosshairWorldCoord = { 0, 0, 0 };

// The player, or an NPC the player controls
static qboolean G_BoltBlockerIsPlayer(const gentity_t* ent)
{
	return (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) ? qtrue : qfalse;
}
#else
}
#endif

// Who a "goes to enemy" bolt block sends the bolt back at: the enemy (75 %) or an enemy in front, else the one who
// shot it. (With no enemy in front, a bolt from someone you had not targeted fell through to the failed block.)
// Who a "goes to enemy" bolt block sends the bolt back at, as SP (g_missile.cpp G_BoltBlockTarget): the enemy (75 %) or
// the closest enemy in front, else the one who shot it. (MP sent it at the shooter only.) 2026-12-14
static gentity_t* G_BoltBlockTarget(gentity_t* blocker, const gentity_t* missile)
{
#ifdef SP_GAME
	gentity_t* target = (blocker->enemy && Q_irand(0, 3))
		? blocker->enemy
		: jedi_find_enemy_in_cone(blocker, blocker->enemy, 0.3f);

	if (!target && missile->owner && missile->owner != blocker && missile->owner->inuse && missile->owner->health > 0)
	{
		target = missile->owner;
	}
	return target;
}
#else
	gentity_t* enemy = (blocker->enemy && blocker->enemy->inuse) ? blocker->enemy : NULL;
	gentity_t* target = (enemy && Q_irand(0, 3)) ? enemy : G_BoltBlockEnemyInCone(blocker, enemy, 0.3f);
	gentity_t* shooter = G_BoltShooter(missile);

	if (!target && shooter && shooter != blocker && shooter->health > 0)
	{
		target = shooter;
	}
	return target;
}
#endif

// Aim a reflected bolt at the target's chest (every bolt block mode aims there; "goes to enemy" aimed at the head)
// Aim a reflected bolt at the target's chest, as SP (g_missile.cpp G_BoltBlockAimAt) 2026-12-14
static void G_BoltBlockAimAt(const gentity_t* target, const gentity_t* missile, vec3_t bounce_dir)
{
	vec3_t bullseye = { 0 };

	if (target->client)
	{
		CalcEntitySpot(target, SPOT_CHEST, bullseye);
	}
	else
	{
		VectorCopy(target->SHR_currentOrigin, bullseye);
	}
	bullseye[0] += Q_irand(-4, 4);
	bullseye[1] += Q_irand(-4, 4);
	bullseye[2] += Q_irand(-16, 4);

	VectorSubtract(bullseye, missile->SHR_currentOrigin, bounce_dir);
	VectorNormalize(bounce_dir);
}

// Point the player's crosshair is on (the first thing his view hits). g_crosshairWorldCoord was never set anywhere
// (it stayed 0 0 0), so every "towards the crosshair" deflection flew at the map's origin instead.
// The point the player's crosshair is on (the first thing his view hits), as SP (g_missile.cpp
// G_BoltBlockUpdateCrosshair) 2026-12-14
static void G_BoltBlockUpdateCrosshair(const gentity_t* owner)
{
	vec3_t eye = { 0 }, fwd = { 0 }, end = { 0 };
	trace_t tr;

	VectorCopy(owner->client->ps.origin, eye);
	eye[2] += owner->client->ps.viewheight;
	AngleVectors(owner->client->ps.viewangles, fwd, NULL, NULL);
	VectorMA(eye, 8192.0f, fwd, end);
	SHR_Trace(&tr, eye, NULL, NULL, end, owner->s.number, MASK_SHOT);
	VectorCopy(tr.endpos, g_crosshairWorldCoord);
}

#ifdef SP_GAME
/*
 * Add random angular slop to a direction vector.
 * amount is the max absolute offset per component.
 * (Behaviour preserved: same ranges as original call sites.)
 */
static void G_AddRandomSlop(vec3_t dir, float amount)
{
	for (int i = 0; i < 3; i++)
	{
		dir[i] += Q_flrand(-amount, amount);
	}
}

/*
 * Apply extra wildness based on saber move state.
 * Behaviour preserved: same ranges and conditions as original.
 */
static void G_ApplySaberMoveWildness(const gentity_t* owner, vec3_t bounce_dir, float mildAmount, float moderateAmount)
{
	if (!owner || !owner->client)
	{
		return;
	}

	if (!PM_SaberInParry(owner->client->ps.saberMove)
		&& !PM_SaberInReflect(owner->client->ps.saberMove)
		&& !PM_SaberInIdle(owner->client->ps.saberMove))
	{
		// A bit more wild when not in parry/reflect/idle
		if (PM_SaberInAttack(owner->client->ps.saberMove)
			|| PM_SaberInTransitionAny(owner->client->ps.saberMove)
			|| PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
		{
			// Moderately more wild
			G_AddRandomSlop(bounce_dir, moderateAmount);
		}
		else
		{
			// Mildly more wild
			G_AddRandomSlop(bounce_dir, mildAmount);
		}
	}
}

void G_MissileBouncedoffSaber(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// Safety: validate pointers (bug fix)
	if (!ent || !missile)
	{
		return;
	}

	vec3_t    bounce_dir = {};
	qboolean  perfect_reflection = qfalse;
	qboolean  reflected = qfalse;
	gentity_t* owner = ent;

	if (ent->owner)
	{
		owner = ent->owner;
	}

	// Save the original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// Decide if we get a "perfect" reflection (toward enemy/crosshair)
	if (owner && owner->client &&
		(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_2 && !Q_irand(0, 3)))
	{
		perfect_reflection = qtrue;
	}

	// Need saber in-hand for perfect reflection
	if (owner && owner->client && owner->client->ps.saberInFlight)
	{
		perfect_reflection = qfalse;
	}

	// On higher difficulty, must be actively blocking for perfect reflection
	if (owner && owner->client && g_spskill->integer >= 2 &&
		owner->client->ps.saberBlockingTime < level.time)
	{
		perfect_reflection = qfalse;
	}

	// --- Perfect reflection path ---
	if (perfect_reflection)
	{
		if (owner && owner->s.clientNum >= MAX_CLIENTS)
		{
			// NPC: reflect toward current/nearest enemy
			gentity_t* enemy = NULL;

			if (owner->enemy && Q_irand(0, 3))
			{
				// Toward current enemy 75% of the time
				enemy = owner->enemy;
			}
			else
			{
				// Find another enemy in front
				enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
			}

			if (enemy)
			{
				vec3_t bullseye = {};
				CalcEntitySpot(enemy, SPOT_CHEST, bullseye);
				bullseye[0] += Q_irand(-4, 4);
				bullseye[1] += Q_irand(-4, 4);
				bullseye[2] += Q_irand(-16, 4);

				VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);

				// Add wildness based on saber move state
				G_ApplySaberMoveWildness(owner, bounce_dir, 0.4f, 0.6f);

				VectorNormalize(bounce_dir);
				reflected = qtrue;
			}
		}
		else if (owner && owner->client)
		{
			// Player: reflect toward crosshair
			G_BoltBlockUpdateCrosshair(owner);
			VectorSubtract(g_crosshairWorldCoord, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			// Add wildness based on saber move state
			G_ApplySaberMoveWildness(owner, bounce_dir, 0.4f, 0.6f);

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	// --- Non-perfect reflection / generic deflection path ---
	if (!reflected)
	{
		if (owner && owner->s.clientNum >= MAX_CLIENTS)
		{
			// NPC reflection
			if (missile->owner && missile->s.weapon != WP_SABER)
			{
				// Bounce back at original shooter if possible
				VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);
			}
			else
			{
				// Fallback: reflect roughly along incoming direction projected on forward
				vec3_t missile_dir = {};
				VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);

				VectorCopy(missile->s.pos.trDelta, bounce_dir);
				VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
				VectorNormalize(bounce_dir);
			}
		}
		else if (owner && owner->client)
		{
			// Player reflection: bias toward crosshair based on defense level
			vec3_t deflect_dir = {};
			vec3_t missile_dir = {};
			float  force_factor = 0.0f;

			G_BoltBlockUpdateCrosshair(owner);
			VectorSubtract(g_crosshairWorldCoord, missile->currentOrigin, deflect_dir);
			VectorCopy(missile->s.pos.trDelta, missile_dir);

			VectorNormalize(missile_dir);
			VectorNormalize(deflect_dir);

			// Bigger forceFactors make reflected shots go closer to the crosshair
			switch (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE])
			{
			case FORCE_LEVEL_0: // (saber defense 0 fell to default: the best aim)
			case FORCE_LEVEL_1:
				force_factor = 1.0f;
				break;
			case FORCE_LEVEL_2:
				force_factor = 2.0f;
				break;
			default:
				force_factor = 3.0f;
				break;
			}

			VectorMA(missile_dir, force_factor, deflect_dir, bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Non-client owner: just normalize current velocity as a fallback
			VectorCopy(missile->s.pos.trDelta, bounce_dir);
			VectorNormalize(bounce_dir);
		}

		// Add additional wildness based on saber/owner type
		if (owner && owner->client && owner->s.weapon == WP_SABER)
		{
			// Saber reflections
			if (owner->client->ps.saberInFlight)
			{
				// Reflecting off a thrown saber is totally wild
				G_AddRandomSlop(bounce_dir, 0.8f);
			}
			else if (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1)
			{
				// At level 1 or below
				G_AddRandomSlop(bounce_dir, 0.4f);
			}
			else
			{
				// At level 2+
				G_AddRandomSlop(bounce_dir, 0.3f);
			}

			// Extra wildness based on saber move state
			G_ApplySaberMoveWildness(owner, bounce_dir, 0.4f, 0.6f);
		}
		else
		{
			// Some other kind of reflection (non-saber)
			G_AddRandomSlop(bounce_dir, 0.3f);
		}
	}

	// Final normalize and reapply original speed
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif // _DEBUG

	// Update trajectory so it moves immediately after reflection
	missile->s.pos.trTime = level.time - 10;
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);

	// Transfer ownership (except sabers)
	if (missile->s.weapon != WP_SABER)
	{
		// Remember who originally shot this missile
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
	}

	// Stop homing on rockets
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->e_ThinkFunc = thinkF_NULL;
	}
}/*
================
G_ReflectMissileAuto

Automatic missile reflection for NPCs (and saber entities) in SP.

Behaviour:
- High defense skill and saber in-hand:
	- Level 3: always reflect toward an enemy.
	- Level 2: 25% chance to reflect toward an enemy.
	- Level 1: never a “perfect” reflection.
- Otherwise:
	- Try to bounce back toward the shooter.
	- Fall back to a projection-based deflection.
- Adds wildness based on saber state and animations.
- Fixes crash-prone dereferences and adds safety guards.
================
*/
#endif
void G_ReflectMissileAuto(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
#ifdef SP_GAME
	// Safety: validate pointers (bug fix)
	if (!ent || !missile)
	{
		return;
	}

	vec3_t    bounce_dir = {};
	qboolean  reflected = qfalse;
	gentity_t* owner = ent;

	if (ent->owner)
	{
		owner = ent->owner;
	}
#else
	vec3_t bounce_dir = { 0 };

	// Is the blocker the original owner?
	const qboolean reflected = (missile->r.ownerNum == ent->s.number);
#endif

	// Save the original speed
	float speed = VectorNormalize(missile->s.pos.trDelta);

#ifdef SP_GAME
	// --- Perfect reflection toward an enemy (NPC auto-aim) ---
	if (owner && owner->client &&
		!owner->client->ps.saberInFlight &&
		(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_2 ||
			(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_1 && !Q_irand(0, 3))))
	{
		// If high enough defense skill and saber in-hand:
		//  - 100% at level 3
		//  - 25% at level 2
		//  - 0% at level 1
		// reflections are perfectly deflected toward an enemy.
		gentity_t* enemy = NULL;

		if (owner->enemy && Q_irand(0, 3))
		{
			// Toward current enemy 75% of the time
			enemy = owner->enemy;
		}
		else
		{
			// Find another enemy in front
			enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
		}

		if (enemy)
		{
			vec3_t bullseye = {};

			// Aim roughly at the enemy’s head, with some random offset
			CalcEntitySpot(enemy, SPOT_HEAD, bullseye);
			bullseye[0] += Q_irand(-4, 4);
			bullseye[1] += Q_irand(-4, 4);
			bullseye[2] += Q_irand(-16, 4);

			VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			if (!PM_SaberInParry(owner->client->ps.saberMove)
				&& !PM_SaberInReflect(owner->client->ps.saberMove)
				&& !PM_SaberInIdle(owner->client->ps.saberMove))
			{
				// A bit more wild when not in parry/reflect/idle
				if (PM_SaberInAttack(owner->client->ps.saberMove)
					|| PM_SaberInTransitionAny(owner->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
				{
					// Moderately more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
					}
				}
				else
				{
					// Mildly more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
			}

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	// --- Generic reflection / deflection path ---
	if (!reflected)
	{
		if (missile->owner && missile->s.weapon != WP_SABER)
		{
			// Bounce back at the original shooter if possible
			VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
#else
	//
	// Determine base bounce direction
	//
	if (!reflected &&
		missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		// Bounce back toward the original shooter (safe lookup)
		gentity_t* enemy = G_BoltShooter(missile);
		if (enemy)
		{
			VectorSubtract(enemy->r.currentOrigin,
				missile->r.currentOrigin,
				bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Fallback: push forward
			VectorCopy(forward, bounce_dir);
			VectorNormalize(bounce_dir);
		}
	}
	else if (reflected)
	{
		// Push the missile away from the owner, with extra speed
		vec3_t missile_dir = { 0 };

		speed *= 1.5f;

		VectorSubtract(missile->r.currentOrigin,
			ent->r.currentOrigin,
			missile_dir);

		// Project current velocity onto missile_dir
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
#endif
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Fallback: reflect roughly along incoming direction projected on forward
			vec3_t missile_dir = { 0 };

			VectorSubtract(ent->SHR_currentOrigin, missile->SHR_currentOrigin, missile_dir);
			VectorCopy(missile->s.pos.trDelta, bounce_dir);
			VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
			VectorNormalize(bounce_dir);
		}

#ifdef SP_GAME
		if (owner && owner->client && owner->s.weapon == WP_SABER)
		{
			// Saber-based reflection
			if (owner->client->ps.saberInFlight)
			{
				// Reflecting off a thrown saber is totally wild
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.8f, 0.8f);
				}
			}
			else if (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1)
			{
				// At level 1
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
				}
			}
			else
			{
				// At level 2+
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
				}
			}

			if (!PM_SaberInParry(owner->client->ps.saberMove)
				&& !PM_SaberInReflect(owner->client->ps.saberMove)
				&& !PM_SaberInIdle(owner->client->ps.saberMove))
			{
				// A bit more wild when not in parry/reflect/idle
				if (PM_SaberInAttack(owner->client->ps.saberMove)
					|| PM_SaberInTransitionAny(owner->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
				{
					// Really wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
					}
				}
				else
				{
					// Mildly more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
			}
		}
		else
		{
			// Some other kind of reflection (non-saber)
			for (int i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
			}
		}
#else
	//
	// Add small random slop (±0.2)
	//
	for (int i = 0; i < 3; i++)
	{
		bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
#endif
	}

	// Final normalize and reapply original speed
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef SP_GAME
#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif // _DEBUG

	// Update trajectory so it moves immediately after reflection
	missile->s.pos.trTime = level.time - 10;
#else
	missile->s.pos.trTime = level.time;
#endif
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);

#ifdef SP_GAME
	// Transfer ownership (except sabers)
	if (missile->s.weapon != WP_SABER)
	{
		// Remember who originally shot this missile
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
#else
	//
	// Transfer ownership unless it's a saber or model part
	//
	if (missile->s.weapon != WP_SABER &&
		missile->s.weapon != G2_MODEL_PART)
	{
		missile->r.ownerNum = ent->s.number;
#endif
	}

	// Stop homing on rockets
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		SHR_SET_THINK(missile, NULL);
#ifndef SP_GAME
		missile->nextthink = 0;
#endif
	}
}

#ifdef SP_GAME
/*
================
G_ReflectMissileNPC

Automatic missile reflection for NPCs in SP.

Behaviour:
- If high enough defense skill and saber in-hand:
	- Level 3: always reflect toward an enemy.
	- Level 2: 25% chance to reflect toward an enemy.
	- Level 1: never a “perfect” reflection.
- Otherwise:
	- Try to bounce back toward the shooter.
	- Fall back to a projection-based deflection.
- Adds wildness based on saber state and animations.
- Fixes crash-prone dereferences and adds safety guards.
================
*/
void G_ReflectMissileNPC(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// Safety: validate pointers (bug fix)
	if (!ent || !missile)
	{
		return;
	}

	vec3_t    bounce_dir = {};
	qboolean  reflected = qfalse;
	gentity_t* owner = ent;

	if (ent->owner)
	{
		owner = ent->owner;
	}

	// Save the original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// --- Perfect reflection toward an enemy (NPC auto-aim) ---
	if (owner && owner->client &&
		!owner->client->ps.saberInFlight &&
		(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_2 ||
			(owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_1 && !Q_irand(0, 3))))
	{
		// If high enough defense skill and saber in-hand:
		//  - 100% at level 3
		//  - 25% at level 2
		//  - 0% at level 1
		// reflections are perfectly deflected toward an enemy.
		gentity_t* enemy = NULL;

		if (owner->enemy && Q_irand(0, 3))
		{
			// Toward current enemy 75% of the time
			enemy = owner->enemy;
		}
		else
		{
			// Find another enemy in front
			enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
		}

		if (enemy)
		{
			vec3_t bullseye = {};

			// Aim roughly at the enemy’s head, with some random offset
			CalcEntitySpot(enemy, SPOT_HEAD, bullseye);
			bullseye[0] += Q_irand(-4, 4);
			bullseye[1] += Q_irand(-4, 4);
			bullseye[2] += Q_irand(-16, 4);

			VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			if (!PM_SaberInParry(owner->client->ps.saberMove)
				&& !PM_SaberInReflect(owner->client->ps.saberMove)
				&& !PM_SaberInIdle(owner->client->ps.saberMove))
			{
				// A bit more wild when not in parry/reflect/idle
				if (PM_SaberInAttack(owner->client->ps.saberMove)
					|| PM_SaberInTransitionAny(owner->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
				{
					// Moderately more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
					}
				}
				else
				{
					// Mildly more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	// --- Generic reflection / deflection path ---
	if (!reflected)
	{
		if (missile->owner && missile->s.weapon != WP_SABER)
		{
			// Bounce back at the original shooter if possible
			VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Fallback: reflect roughly along incoming direction projected on forward
			vec3_t missile_dir = {};

			VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);
			VectorCopy(missile->s.pos.trDelta, bounce_dir);
			VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
			VectorNormalize(bounce_dir);
		}

		if (owner && owner->client && owner->s.weapon == WP_SABER)
		{
			// Saber-based reflection
			if (owner->client->ps.saberInFlight)
			{
				// Reflecting off a thrown saber is totally wild
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.8f, 0.8f);
				}
			}
			else if (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1)
			{
				// At level 1
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
				}
			}
			else
			{
				// At level 2+
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
				}
			}

			if (!PM_SaberInParry(owner->client->ps.saberMove)
				&& !PM_SaberInReflect(owner->client->ps.saberMove)
				&& !PM_SaberInIdle(owner->client->ps.saberMove))
			{
				// A bit more wild when not in parry/reflect/idle
				if (PM_SaberInAttack(owner->client->ps.saberMove)
					|| PM_SaberInTransitionAny(owner->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
				{
					// Really wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
				else
				{
					// Mildly more wild
					for (int i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}
		}
		else
		{
			// Some other kind of reflection (non-saber)
			for (int i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
			}
		}
	}

	// Final normalize and reapply original speed
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif // _DEBUG

	// Update trajectory so it moves immediately after reflection
	missile->s.pos.trTime = level.time - 10;
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);

	// Transfer ownership (except sabers)
	if (missile->s.weapon != WP_SABER)
	{
		// Remember who originally shot this missile
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
	}

	// Stop homing on rockets
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->e_ThinkFunc = thinkF_NULL;
	}
}

static int G_GetBlockerDefenseLevel(const gentity_t* blocker)
{
	if (!blocker || !blocker->client)
	{
		// Fallback: treat as low-skill defender
		return FORCE_LEVEL_1;
	}
	return blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE];
}

static void G_BoltBlockMissile(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	vec3_t  bounce_dir = {};
	int     i = 0;
	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;
	gentity_t* blocker = ent;
	constexpr int punish = BLOCKPOINTS_TEN;

	// Safety: validate pointers
	if (!ent || !missile)
	{
		return;
	}

	if (ent->owner)
	{
		blocker = ent->owner;
	}

	// If we still don't have a valid blocker or client, bail out with a simple reflect
	if (!blocker || !blocker->client)
	{
		const float speed = VectorNormalize(missile->s.pos.trDelta);
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorNormalize(bounce_dir);
		VectorScale(bounce_dir, speed, missile->s.pos.trDelta);
		missile->s.pos.trTime = level.time - 10;
		VectorCopy(missile->currentOrigin, missile->s.pos.trBase);
		return;
	}

	const qboolean manual_blocking = (blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_0) ? qtrue : qfalse;
	const qboolean manual_proj_blocking = WalkCheck(blocker) ? qtrue : qfalse;
	const qboolean npc_is_blocking = (blocker->client->ps.ManualBlockingFlags & (1 << MBF_JKAMODENPCBLOCKING)) ? qtrue : qfalse;

	// JKA mode works like base JKA: a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too.
	const qboolean keep_swing = (PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (G_BoltBlockerIsPlayer(blocker) // (SP: the buttons are in usercmd, pers.cmd is never filled)
			&& blocker->client->usercmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;

	float slop_factor =
		(FATIGUE_AUTOBOLTBLOCK - 6) *
		(static_cast<float>(FORCE_LEVEL_3) - blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE]) /
		FORCE_LEVEL_3;

	// Save the original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	AngleVectors(blocker->client->ps.viewangles, forward, nullptr, nullptr);

	// Decide reflection mode
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (manual_blocking && manual_proj_blocking && blocker->client->ps.SaberActive())
	{
		bolt_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	// Need saber in-hand and some defense level for these special reflections
	if (blocker->client->ps.saberInFlight ||
		blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
	{
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
	}

	// --- Saber block: reflect toward crosshair ---
	if (saber_block_reflection && !npc_reflection) // GOES TO CROSSHAIR
	{
		vec3_t angs = {};

		if (level.time - blocker->client->ps.ManualblockStartTime < 3000) // Blocking 2 (good)
		{
			vectoangles(forward, angs);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else if (blocker->client->usercmd.forwardmove > 0 /* (">= 0" counted standing still) */)
		{
			// Bad
			slop_factor += Q_irand(1, 5);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else
		{
			// Average
			slop_factor += Q_irand(1, 3);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, nullptr, nullptr);
		}

		VectorCopy(forward, bounce_dir);

		if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_GREEN "JKA Mode Crosshair Deflection\n");
		}

		if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
		{
			// Very low points = bad blocks
			if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
			{
				if (!keep_swing)
				{
					WP_BoltBlockVictimFatigued(blocker);
				}
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBounceMove = LS_NONE;
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
				}
			}
		}
		else
		{
			if (!keep_swing)
			{
				WP_SaberBlockNonRandom(blocker, missile->currentOrigin, qfalse);
			}
		}

		const int force_points_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

		if (blocker->client->ps.forcePower < force_points_used)
		{
			blocker->client->ps.forcePower = 0;
		}
		else
		{
			WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used);
		}

		reflected = qtrue;
	}
	else if (bolt_block_reflection && !npc_reflection) // GOES TO ENEMY
	{
		gentity_t* attacker = G_BoltBlockTarget(blocker, missile);

		if (attacker)
		{
			G_BoltBlockAimAt(attacker, missile, bounce_dir);

			if (!PM_SaberInParry(blocker->client->ps.saberMove)
				&& !PM_SaberInReflect(blocker->client->ps.saberMove)
				&& !PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
					|| blocker->client->ps.forcePower < BLOCKPOINTS_KNOCKAWAY)
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}

			VectorNormalize(bounce_dir);

			if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
			{
				if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
				{
					if (!keep_swing)
					{
						WP_BoltBlockVictimFatigued(blocker);
					}
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}
			}

			const int force_points_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

			if (blocker->client->ps.forcePower < force_points_used)
			{
				blocker->client->ps.forcePower = 0;
			}
			else
			{
				WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used);
			}

			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_GREEN "JKA Mode Bolt Blocking to enemy\n");
			}
			reflected = qtrue;
		}
	}
	else if (npc_reflection && !saber_block_reflection && !bolt_block_reflection) // GOES TO ENEMY
	{
		gentity_t* enemy = G_BoltBlockTarget(blocker, missile);

		if (enemy)
		{
			G_BoltBlockAimAt(enemy, missile, bounce_dir);

			if (!PM_SaberInParry(blocker->client->ps.saberMove)
				&& !PM_SaberInReflect(blocker->client->ps.saberMove)
				&& !PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}

			VectorNormalize(bounce_dir);

			if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
			{
				if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
				{
					if (!keep_swing)
					{
						WP_BoltBlockVictimFatigued(blocker);
					}
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}
			}

			const int force_points_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

			if (blocker->client->ps.forcePower < force_points_used)
			{
				blocker->client->ps.forcePower = 0;
			}
			else
			{
				WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used);
			}

			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_CYAN "JKA Mode G_ReflectMissileNPC\n");
			}
			reflected = qtrue;
		}
	}

	// --- Fallback: generic reflection toward crosshair area ---
	if (!reflected) // GOES TO CROSSHAIR AREA
	{
		if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_CYAN "Saber Not Blocked but Reflected off saber.\n");
		}

		if (blocker->s.clientNum >= MAX_CLIENTS)
		{
			if (missile->owner && missile->s.weapon != WP_SABER)
			{
				VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);
			}
			else
			{
				vec3_t missile_dir = {};
				VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);
				VectorCopy(missile->s.pos.trDelta, bounce_dir);
				VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
				VectorNormalize(bounce_dir);
			}
		}
		else // deflect off at an angle toward crosshair
		{
			vec3_t deflect_dir = {}, missile_dir = {};
			float  force_factor = 0.0f;

			G_BoltBlockUpdateCrosshair(blocker);
			VectorSubtract(g_crosshairWorldCoord, missile->currentOrigin, deflect_dir);
			VectorCopy(missile->s.pos.trDelta, missile_dir);
			VectorNormalize(missile_dir);
			VectorNormalize(deflect_dir);

			// Bigger forceFactors make the reflected shots go closer to the crosshair
			switch (G_GetBlockerDefenseLevel(blocker))
			{
			case FORCE_LEVEL_0: // (saber defense 0 fell to default: the best aim)
			case FORCE_LEVEL_1:
				force_factor = 2.0f;
				break;
			case FORCE_LEVEL_2:
				force_factor = 3.0f;
				break;
			default:
				force_factor = 10.0f;
				break;
			}

			VectorMA(missile_dir, force_factor, deflect_dir, bounce_dir);
			VectorNormalize(bounce_dir);
		}

		if (blocker->client && blocker->s.weapon == WP_SABER)
		{
			if (blocker->client->ps.saberInFlight)
			{
				for (i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.8f, 0.8f);
				}
			}
			else if (blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE] <= FORCE_LEVEL_1)
			{
				for (i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
				}
			}
			else
			{
				for (i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
				}
			}

			if (!PM_SaberInParry(blocker->client->ps.saberMove)
				&& !PM_SaberInReflect(blocker->client->ps.saberMove)
				&& !PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove)
					|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}
		}
		else
		{
			for (i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
			}
		}

		WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, punish);
	}

	// Final normalize and reapply original speed
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif // _DEBUG

	missile->s.pos.trTime = level.time - 10; // move a bit on the very first frame
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);

	if (missile->s.weapon != WP_SABER)
	{
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = blocker;
	}

	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->e_ThinkFunc = thinkF_NULL;
	}
}
#endif

/*
-------------------------
Force Stasis on a missile

The missile stops dead where it is, for STASIS_MISSILE_TIME. Its flight is kept (its velocity, its kind of
trajectory, its think - fuse, homing, life time - and how long that had left, its loop sound). When the time is up it
flies on along its old path at its old speed, its think going on where it stopped. Someone (a player or an NPC)
touching it while it hangs there sets it off: a small blast (STASIS_MISSILE_TOUCH_DAMAGE within
STASIS_MISSILE_TOUCH_RADIUS). Stasis on a missile already held only gives it the full time again.
While held its think is wp_stasis_missile_blow (-> G_StasisMissileThink, every frame). Not saved in savegames: a
missile held at a save is gone after the load.
-------------------------
*/
static qhandle_t stasisLoopSound = 0;
gentity_t* tgt_list[MAX_GENTITIES];

#ifdef SP_GAME
static constexpr int STASIS_MISSILE_TIME = 10000;
static constexpr int STASIS_MISSILE_TOUCH_DAMAGE = 15;
static constexpr float STASIS_MISSILE_TOUCH_RADIUS = 96.0f;
#else
#define STASIS_MISSILE_TIME 10000
#define STASIS_MISSILE_TOUCH_DAMAGE 15
#define STASIS_MISSILE_TOUCH_RADIUS 96.0f
#endif

static int stasis_missile_until[MAX_GENTITIES]; // (0: not held)
static vec3_t stasis_missile_delta[MAX_GENTITIES];
static int stasis_missile_trtype[MAX_GENTITIES];
#ifdef SP_GAME
static int stasis_missile_think[MAX_GENTITIES]; // (thinkFunc_t)
#else
static void (*stasis_missile_think[MAX_GENTITIES])(gentity_t* self);
#endif
static int stasis_missile_think_left[MAX_GENTITIES]; // ms its think had left (-1: none)
static int stasis_missile_loopsound[MAX_GENTITIES];

#ifdef SP_GAME
static qboolean G_MissileInStasis(const gentity_t* missile)
{
	return missile->e_ThinkFunc == thinkF_wp_stasis_missile_blow && stasis_missile_until[missile->s.number]
		? qtrue
		: qfalse;
}

void G_StasisMissile(gentity_t* ent, gentity_t* missile)
{
#else
void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
#endif
	static qboolean registered = qfalse;
	if (!registered)
	{
		stasisLoopSound = G_SoundIndex("sound/effects/blaster_stasis_loop.wav");
		registered = qtrue;
	}
	if (!missile || !missile->inuse)
	{
		return;
	}
	const int n = missile->s.number;
#ifdef SP_GAME
	if (G_MissileInStasis(missile))
	{
#else
	if (missile->think == wp_stasis_missile_blow && stasis_missile_until[n])
	{
#endif
		stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME; // held again: the full time
		return;
	}

	// its flight, to go on with later
	VectorCopy(missile->s.pos.trDelta, stasis_missile_delta[n]);
	stasis_missile_trtype[n] = missile->s.pos.trType;
#ifdef SP_GAME
	stasis_missile_think[n] = missile->e_ThinkFunc;
	stasis_missile_think_left[n] = missile->e_ThinkFunc != thinkF_NULL && missile->nextthink > level.time
		? missile->nextthink - level.time
		: -1;
#else
	stasis_missile_think[n] = missile->think;
	stasis_missile_think_left[n] = missile->think && missile->nextthink > level.time
		? missile->nextthink - level.time
		: -1;
#endif
	stasis_missile_loopsound[n] = missile->s.loopSound;

	// held where it is
	EvaluateTrajectory(&missile->s.pos, level.time, missile->SHR_currentOrigin);
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);
	// trDelta kept as the unit direction (the saved velocity is in stasis_missile_delta): the client draws
	// the bolt along trDelta, a zero one stood it upright. TR_STATIONARY does not move it.
	VectorNormalize(missile->s.pos.trDelta);
	missile->s.pos.trType = TR_STATIONARY;
	missile->s.pos.trTime = level.time;
	SHR_LinkEntity(missile);
	missile->s.loopSound = stasisLoopSound;

	stasis_missile_until[n] = level.time + STASIS_MISSILE_TIME;
	SHR_SET_THINK(missile, wp_stasis_missile_blow);
	missile->nextthink = level.time + FRAMETIME;
}

// someone touched it while held: a small blast
static void G_StasisMissileTouchBlow(gentity_t* missile)
{
#ifdef SP_GAME
	stasis_missile_until[missile->s.number] = 0;
	gentity_t* attacker = missile->owner ? missile->owner : missile;
	G_RadiusDamage(missile->currentOrigin, attacker, STASIS_MISSILE_TOUCH_DAMAGE, STASIS_MISSILE_TOUCH_RADIUS, nullptr,
		MOD_BRYAR);
	G_PlayEffect("sparks/spark_explosion", missile->currentOrigin);
#else
	vec3_t up = { 0.0f, 0.0f, 1.0f };
	gentity_t* attacker = missile->parent ? missile->parent
		: missile->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[missile->r.ownerNum] : missile;
	stasis_missile_until[missile->s.number] = 0;
	missile->takedamage = qfalse;
	G_RadiusDamage(missile->r.currentOrigin, attacker, STASIS_MISSILE_TOUCH_DAMAGE, STASIS_MISSILE_TOUCH_RADIUS, missile,
		missile, MOD_BRYAR_PISTOL);
	G_PlayEffect(EFFECT_SPARK_EXPLOSION, missile->r.currentOrigin, up);
#endif
	G_FreeEntity(missile);
}

// a held missile, every frame: touched (it goes off), or its time up (it flies on)
void G_StasisMissileThink(gentity_t* missile)
{
	const int n = missile->s.number;
	if (!stasis_missile_until[n])
	{
		// (held at a save, loaded: nothing kept of its flight) it goes
		G_FreeEntity(missile); // (nothing kept of its flight)
		return;
	}

	vec3_t mins = { 0 }, maxs = { 0 };
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
#ifdef SP_GAME
	static gentity_t* touch[MAX_GENTITIES];
#else
	static int touch[MAX_GENTITIES];
#endif
	for (int i = 0; i < 3; i++)
	{
		mins[i] = missile->SHR_absmin[i] - 8.0f;
		maxs[i] = missile->SHR_absmax[i] + 8.0f;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = touch[i];
#else
	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];
#endif
		if (hit != missile && hit->inuse && hit->client && hit->health > 0)
		{
			G_StasisMissileTouchBlow(missile);
			return;
		}
	}

	if (level.time < stasis_missile_until[n])
	{
		missile->nextthink = level.time + FRAMETIME;
		return;
	}

	// the time is up: on along its old path, at its old speed
	stasis_missile_until[n] = 0;
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);
	VectorCopy(stasis_missile_delta[n], missile->s.pos.trDelta);
	missile->s.pos.trType = (trType_t)(stasis_missile_trtype[n]);
	missile->s.pos.trTime = level.time;
	missile->s.loopSound = stasis_missile_loopsound[n];
#ifdef SP_GAME
	missile->e_ThinkFunc = static_cast<thinkFunc_t>(stasis_missile_think[n]);
	missile->nextthink = stasis_missile_think_left[n] >= 0 ? level.time + stasis_missile_think_left[n] : 0;
	if (missile->e_ThinkFunc == thinkF_NULL)
	{
		missile->nextthink = 0;
	}
}

// Safe helper: returns FORCE_LEVEL_1 if owner or client is NULL
static int G_GetReflectLevel(const gentity_t* owner)
{
	if (!owner || !owner->client)
	{
		return FORCE_LEVEL_1;
	}
	return owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE];
}

void G_ReflectMissile_JKA(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// --- SAFETY GUARDS ---
	if (!ent || !missile)
	{
		return;
	}

	gentity_t* owner = ent->owner ? ent->owner : ent;

	// If owner has no client, fall back to simple reflection later
	qboolean hasClient = (owner && owner->client) ? qtrue : qfalse;

	vec3_t bounce_dir = {};
	VectorClear(bounce_dir); // Prevents uninitialized use

	qboolean reflected = qfalse;

	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// --- PERFECT REFLECTION (JKA auto-aim) ---
	if (hasClient &&
		!owner->client->ps.saberInFlight &&
		(G_GetReflectLevel(owner) > FORCE_LEVEL_2 ||
			(G_GetReflectLevel(owner) > FORCE_LEVEL_1 && !Q_irand(0, 3))))
	{
		gentity_t* enemy = NULL;

		if (owner->enemy && Q_irand(0, 3))
		{
			enemy = owner->enemy; // 75% toward current enemy
		}
		else
		{
			enemy = jedi_find_enemy_in_cone(owner, owner->enemy, 0.3f);
		}

		if (enemy)
		{
			vec3_t bullseye = {};
			CalcEntitySpot(enemy, SPOT_HEAD, bullseye);

			bullseye[0] += Q_irand(-4, 4);
			bullseye[1] += Q_irand(-4, 4);
			bullseye[2] += Q_irand(-16, 4);

			VectorSubtract(bullseye, missile->currentOrigin, bounce_dir);
			VectorNormalize(bounce_dir);

			// Wildness based on saber state
			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				const float amt = (PM_SaberInAttack(owner->client->ps.saberMove) ||
					PM_SaberInTransitionAny(owner->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
					? 0.2f
					: 0.1f;

				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-amt, amt);
				}
			}

			VectorNormalize(bounce_dir);
			reflected = qtrue;
		}
	}

	// --- GENERIC REFLECTION ---
	if (!reflected)
	{
		if (missile->owner && missile->s.weapon != WP_SABER)
		{
			// Bounce back at shooter
			VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
#else
	missile->think = stasis_missile_think[n];
	missile->nextthink = missile->think && stasis_missile_think_left[n] >= 0
		? level.time + stasis_missile_think_left[n]
		: 0;
}

void g_reflect_missile_bot(const gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	vec3_t bounce_dir = { 0 };
	int isowner = 0;

	if (missile->r.ownerNum == ent->s.number)
	{
		//the original owner is bouncing the missile, so don't try to bounce it back at him
		isowner = 1;
	}

	//save the original speed
	float speed = VectorNormalize(missile->s.pos.trDelta);
	/* Use safe owner lookup; the original code checked the address of g_entities which
	 * is always true and could read out-of-range owner indices. */
	gentity_t* origOwner = G_BoltShooter(missile);
	if (origOwner && missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART && !isowner)
	{
		//bounce back at them if you can
		VectorSubtract(origOwner->r.currentOrigin, missile->r.currentOrigin, bounce_dir);
		VectorNormalize(bounce_dir);
	}
	else if (isowner)
	{
		//in this case, actually push the missile away from me, and since we're giving boost to our own missile by pushing it, up the velocity
		vec3_t missile_dir = { 0 };

		speed *= 1.5;

		VectorSubtract(missile->r.currentOrigin, ent->r.currentOrigin, missile_dir);
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
#endif
			VectorNormalize(bounce_dir);
		}
		else
		{
			// Reflect based on incoming direction
			vec3_t missile_dir = { 0 };
			VectorSubtract(ent->SHR_currentOrigin, missile->SHR_currentOrigin, missile_dir);

			VectorCopy(missile->s.pos.trDelta, bounce_dir);
			VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
			VectorNormalize(bounce_dir);
		}

#ifdef SP_GAME
		// Saber wildness
		if (hasClient && owner->s.weapon == WP_SABER)
		{
			if (owner->client->ps.saberInFlight)
			{
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.8f, 0.8f);
				}
			}
			else if (G_GetReflectLevel(owner) <= FORCE_LEVEL_1)
			{
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
				}
			}
			else
			{
#endif
				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
#ifdef SP_GAME
				}
			}

			if (!PM_SaberInParry(owner->client->ps.saberMove) &&
				!PM_SaberInReflect(owner->client->ps.saberMove) &&
				!PM_SaberInIdle(owner->client->ps.saberMove))
			{
				const float amt = (PM_SaberInAttack(owner->client->ps.saberMove) ||
					PM_SaberInTransitionAny(owner->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(owner->client->ps.torsoAnim))
					? 0.3f
					: 0.1f;

				for (int i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-amt, amt);
				}
			}
		}
		else
		{
			// Non-saber reflection
			for (int i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
			}
		}
#endif
	}

	// --- FINALIZE REFLECTION ---
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef SP_GAME
#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif

	missile->s.pos.trTime = level.time - 10;
#else
	missile->s.pos.trTime = level.time; // move a bit on the very first frame
#endif
	VectorCopy(missile->SHR_currentOrigin, missile->s.pos.trBase);

#ifdef SP_GAME
	// Transfer ownership
	if (missile->s.weapon != WP_SABER)
	{
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = owner;
#else
	if (missile->s.weapon != WP_SABER && missile->s.weapon != G2_MODEL_PART)
	{
		//you are mine, now!
		missile->r.ownerNum = ent->s.number;
#endif
	}

	// Stop homing
	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
#ifdef SP_GAME
		missile->e_ThinkFunc = thinkF_NULL;
	}
}
#else
		//stop homing
		missile->think = 0;
		missile->nextthink = 0;
	}
}
#endif

/*
================
G_BounceMissile

================
*/
void G_BounceMissile(gentity_t* ent, trace_t* trace)
{
	vec3_t velocity = { 0 };

	// reflect the velocity on the trace plane
	const int hitTime = level.previousTime + (level.time - level.previousTime) * trace->fraction;
	EvaluateTrajectoryDelta(&ent->s.pos, hitTime, velocity);
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta);

#ifdef SP_GAME
	if (ent->s.eFlags & EF_BOUNCE_SHRAPNEL)
	{
#else
	if (ent->flags & FL_BOUNCE_SHRAPNEL)
	{
#endif
		VectorScale(ent->s.pos.trDelta, 0.25f, ent->s.pos.trDelta);
		ent->s.pos.trType = TR_GRAVITY;

		// check for stop
		if (trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			G_SetOrigin(ent, trace->endpos);
			ent->nextthink = level.time + 100;
			return;
		}
	}
#ifdef SP_GAME
	else if (ent->s.eFlags & EF_BOUNCE_HALF)
	{
		VectorScale(ent->s.pos.trDelta, 0.5, ent->s.pos.trDelta);

		// check for stop
		if (trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 40)
			//this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			if (ent->s.weapon == WP_THERMAL)
			{
				//roll when you "stop"
				ent->s.pos.trType = TR_INTERPOLATE;
			}
			else
			{
				G_SetOrigin(ent, trace->endpos);
				ent->nextthink = level.time + 500;
				return;
			}
		}

		if (ent->s.weapon == WP_THERMAL)
		{
			ent->has_bounced = qtrue;
		}
	}

	// NEW--It would seem that we want to set our trBase to the trace endpos
	//	and set the trTime to the actual time of impact....
	VectorAdd(trace->endpos, trace->plane.normal, ent->currentOrigin);
	if (hitTime >= level.time)
	{
		//trace fraction must have been 1
		ent->s.pos.trTime = level.time - 10;
	}
	else
	{
		ent->s.pos.trTime = hitTime - 10;
		// this is kinda dumb hacking, but it pushes the missile away from the impact plane a bit
	}

	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	VectorCopy(trace->plane.normal, ent->pos1);

	if (ent->s.weapon != WP_SABER
		&& ent->s.weapon != WP_THERMAL
		&& ent->e_clThinkFunc != clThinkF_CG_Limb
		&& ent->e_ThinkFunc != thinkF_LimbThink)
	{
		//not a saber, bouncing thermal or limb
		//now you can damage the guy you came from
		ent->owner = nullptr;
	}
}

/*
================
G_MissileImpact

================
*/

void NoghriGasCloudThink(gentity_t* self)
{
	self->nextthink = level.time + FRAMETIME;

	AddSightEvent(self->owner, self->currentOrigin, 200, AEL_DANGER, 50);

	if (self->fx_time < level.time)
	{
		const vec3_t up = { 0, 0, 1 };
		SHR_PlayEffect("noghri_stick/gas_cloud", self->SHR_currentOrigin, up);
		self->fx_time = level.time + 250;
	}

	if (level.time - self->s.time <= 2500)
	{
		if (!Q_irand(0, 3 - g_spskill->integer))
		{
			G_RadiusDamage(self->currentOrigin, self->owner, Q_irand(1, 4), self->splashRadius,
				self->owner, self->splashMethodOfDeath);
		}
	}

	if (level.time - self->s.time > 3000)
	{
		G_FreeEntity(self);
	}
}

static void G_SpawnNoghriGasCloud(gentity_t* ent)
{
	ent->freeAfterEvent = qfalse;
	ent->e_TouchFunc = touchF_NULL;

	G_SetOrigin(ent, ent->currentOrigin);
	SHR_SET_THINK(ent, NoghriGasCloudThink);
	ent->nextthink = level.time + FRAMETIME;

	constexpr vec3_t up = { 0, 0, 1 };
	G_PlayEffect("noghri_stick/gas_cloud", ent->currentOrigin, up);

	ent->fx_time = level.time + 250;
	ent->s.time = level.time;
}

static qboolean G_IsBeskarDeflect(const gentity_t* ent, const gentity_t* other)
{
	if (ent == NULL || other == NULL)
	{
		return qfalse;
	}

	if (!(other->flags & FL_DINDJARIN))
	{
		return qfalse;
	}

	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER ||
		ent->methodOfDeath == MOD_REPEATER_ALT ||
		ent->methodOfDeath == MOD_FLECHETTE_ALT ||
		ent->methodOfDeath == MOD_ROCKET ||
		ent->methodOfDeath == MOD_ROCKET_ALT ||
		ent->methodOfDeath == MOD_CONC_ALT ||
		ent->methodOfDeath == MOD_THERMAL ||
		ent->methodOfDeath == MOD_THERMAL_ALT ||
		ent->methodOfDeath == MOD_DEMP2 ||
		ent->methodOfDeath == MOD_DEMP2_ALT ||
		ent->methodOfDeath == MOD_EXPLOSIVE ||
		ent->methodOfDeath == MOD_DETPACK ||
		ent->methodOfDeath == MOD_LASERTRIP ||
		ent->methodOfDeath == MOD_LASERTRIP_ALT ||
		ent->methodOfDeath == MOD_SEEKER ||
		ent->methodOfDeath == MOD_CONC ||
		ent->methodOfDeath == WP_NOGHRI_STICK)
	{
		return qfalse;
	}

	return qtrue;
}

static qboolean G_IsBobaDeflect(const gentity_t* ent, const gentity_t* other)
{
	if (ent == NULL || other == NULL)
	{
		return qfalse;
	}

	if (!(other->flags & FL_BOBAFETT))
	{
		return qfalse;
	}

	if (ent->splashDamage ||
		ent->splashRadius ||
		ent->methodOfDeath == MOD_SABER ||
		ent->methodOfDeath == MOD_REPEATER_ALT ||
		ent->methodOfDeath == MOD_FLECHETTE_ALT ||
		ent->methodOfDeath == MOD_ROCKET ||
		ent->methodOfDeath == MOD_ROCKET_ALT ||
		ent->methodOfDeath == MOD_CONC_ALT ||
		ent->methodOfDeath == MOD_THERMAL ||
		ent->methodOfDeath == MOD_THERMAL_ALT ||
		ent->methodOfDeath == MOD_DEMP2 ||
		ent->methodOfDeath == MOD_DEMP2_ALT ||
		ent->methodOfDeath == MOD_EXPLOSIVE ||
		ent->methodOfDeath == MOD_DETPACK ||
		ent->methodOfDeath == MOD_LASERTRIP ||
		ent->methodOfDeath == MOD_LASERTRIP_ALT ||
		ent->methodOfDeath == MOD_SEEKER ||
		ent->methodOfDeath == MOD_CONC ||
		ent->methodOfDeath == WP_NOGHRI_STICK)
	{
		return qfalse;
	}

	return qtrue;
}

extern qboolean W_AccuracyLoggableWeapon(int weapon, qboolean alt_fire, int mod);

extern void G_LimbBlast(const vec3_t origin, float radius, float strength); // g_combat.cpp (g_limbPhysics)
void G_MissileImpacted(gentity_t* ent, gentity_t* other, vec3_t impact_pos, vec3_t normal, const int hit_loc)
{
	// DH 2026-11-30: a shot that lands next to cut-off body parts makes them jump (an explosive one does it with its
	// splash, G_RadiusDamage)
	if (ent->damage > 0 && !ent->splashDamage)
	{
		G_LimbBlast(impact_pos, 40.0f, ent->damage * 10.0f > 350.0f ? 350.0f : ent->damage * 10.0f);
	}
	// The same for the things of the physics world (the team 2026-12-13: they did not react to a hit): a shot knocks
	// the thing it lands on. (An explosive one throws it with its splash, G_ThingBlast.)
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		vec3_t shot_dir = {};
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, shot_dir);
		G_ThingShot(other, impact_pos, normal, shot_dir, static_cast<float>(ent->damage));
	}
	const qboolean otherValid = (other != NULL) ? qtrue : qfalse;

	const qboolean beskar = G_IsBeskarDeflect(ent, other);
	const qboolean boba_fett = G_IsBobaDeflect(ent, other);

	// impact damage
	if (otherValid && other->takedamage)
	{
		if (ent->damage)
		{
			vec3_t velocity = {};
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);

			if (VectorLength(velocity) == 0.0f)
			{
				velocity[2] = 1.0f; // stepped on a grenade
			}

			const int damage = ent->damage;

			if (other->client)
			{
				const class_t npc_class = other->client->NPC_class;

				// droid shock effect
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
					if (other->client->ps.powerups[PW_SHOCKED] < level.time + 100)
					{
						other->s.powerups |= 1 << PW_SHOCKED;
						other->client->ps.powerups[PW_SHOCKED] = level.time + Q_irand(1500, 2000);
					}
				}
			}

			G_Damage(other, ent, ent->owner, velocity, impact_pos, damage, ent->dflags, ent->methodOfDeath, hit_loc);

			//
			// Universal directional pain animation
			//
			if (other->client &&
				beskar == qfalse &&
				boba_fett == qfalse &&
				other->health > 0 &&
				!PM_PainAnim(other->client->ps.torsoAnim) &&
				!BG_InDeathAnim(other->client->ps.torsoAnim) &&
				!PM_InKataAnim(other->client->ps.legsAnim) &&
				!PM_InKataAnim(other->client->ps.torsoAnim) &&
				!PM_InKnockDown(&other->client->ps) &&
				!PM_SaberInMassiveBounce(other->client->ps.torsoAnim) &&
				!WP_DoingForcedAnimationForForcePowers(other))
			{
				//COOLDOWN CHECK
				if (other->client->painCooldownTime > level.time)
				{
					// Still cooling down → skip pain anim
				}
				else
				{
					int pain_anim = -1;

					if (Q_irand(0, 3)) // 75% chance
					{
						if (PM_CrouchAnim(other->client->ps.legsAnim))
						{
							vec3_t dir = {};
							VectorSubtract(ent->currentOrigin, other->currentOrigin, dir);
							VectorNormalize(dir);

							G_Knockdown(other, ent, dir, 50, qtrue);
						}
						else
						{
							pain_anim = G_PickPainAnim(other, impact_pos, hit_loc);

							int parts = SETANIM_BOTH;
							if (PM_CrouchAnim(other->client->ps.legsAnim) ||
								PM_InCartwheel(other->client->ps.legsAnim))
							{
								parts = SETANIM_LEGS;
							}

							NPC_SetAnim(other, parts, pain_anim,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

							other->client->ps.torsoAnimTimer = 400;
						}
						other->client->painCooldownTime = level.time + 2000;// 2 second cooldown on pain anims
					}
				}
			}

			// DEMP2 special behaviour
			if (ent->s.weapon == WP_DEMP2 && otherValid && other->client)
			{
				if (other->client->NPC_class == CLASS_SABOTEUR)
				{
					Saboteur_Decloak(other, Q_irand(3000, 10000));

					if (ent->methodOfDeath == MOD_DEMP2_ALT && other->NPC)
					{
						other->NPC->aiFlags &= ~NPCAI_SHIELDS;
					}
				}

				if (other->client->NPC_class == CLASS_VEHICLE)
				{
					if (other->m_pVehicle &&
						other->m_pVehicle->m_pVehicleInfo &&
						(other->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
							(other->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
								ent->classname &&
								Q_stricmp("vehicle_proj", ent->classname) == 0)) &&
						!FighterIsLanded(other->m_pVehicle, &other->client->ps) &&
						!(other->spawnflags & 2))
					{
						if (other->client->ps.electrifyTime > level.time)
						{
							other->client->ps.electrifyTime += Q_irand(1500, 2000);
							if (other->client->ps.electrifyTime > level.time + 4000)
							{
								other->client->ps.electrifyTime = level.time + 4000;
							}
						}
						else
						{
							other->client->ps.electrifyTime = level.time + Q_irand(1500, 2000);
						}
					}
				}
				else if (other->client->ps.powerups[PW_CLOAKED])
				{
					player_Decloak(other);
					jedi_decloak(other);

					if (ent->methodOfDeath == MOD_DEMP2_ALT)
					{
						other->client->cloakToggleTime = Q3_INFINITE;
					}
					else
					{
						other->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
					}
				}
			}
		}
	}

	// Impact event (safe even if 'other' is NULL)
	if (otherValid && other->client && other->takedamage)
	{
		G_AddEvent(ent, EV_MISSILE_HIT, DirToByte(normal));
		ent->s.otherEntityNum = other->s.number;
	}
	else
	{
		G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(normal));
		ent->s.otherEntityNum = otherValid ? other->s.number : ENTITYNUM_NONE;
	}

	VectorCopy(normal, ent->pos1);

	if (ent->owner)
	{
		AddSoundEvent(ent->owner, ent->currentOrigin, 256, AEL_SUSPICIOUS, qfalse, qtrue);
		AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED, 75);
	}

	ent->freeAfterEvent = qtrue;
	ent->s.eType = ET_GENERAL;

	VectorCopy(impact_pos, ent->s.pos.trBase);
	G_SetOrigin(ent, impact_pos);

	if (ent->splashDamage)
	{
		// SJE cg_clothMapExplosion: the cgame blows the cloth for this blast from the impact event above (CG_ClothBlast),
		// if the missile's weapon has one there and no vehicle weapon's own impact replaces it (CG_VehicleWeaponImpact):
		// then its radius damage is not a map explosion as well
		extern qboolean g_clothBlastByCgame;
		float clothRadius = 0, clothStrength = 0;
		g_clothBlastByCgame = !(ent->s.otherentityNum2 && g_vehWeaponInfo[ent->s.otherentityNum2].iImpactFX)
			&& CG_ClothBlastSize(ent->s.weapon, ent->alt_fire, &clothRadius, &clothStrength) ? qtrue : qfalse;
		G_RadiusDamage(impact_pos, ent->owner, ent->splashDamage,
			ent->splashRadius, other, ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
		// The blast leaves out what the shot itself hit, that one has had its damage. If it is a thing (a box that was pushed
		// before), it is thrown all the same, as the boxes that still are a part of the map (2026-12-27)
		if (ent->splashMethodOfDeath != MOD_GAS)
		{
			G_ThingBlast(other, impact_pos, static_cast<float>(ent->splashDamage));
		}
	}

	if (ent->s.weapon == WP_NOGHRI_STICK)
	{
		G_SpawnNoghriGasCloud(ent);
	}

	gi.linkentity(ent);
}
#else
	else if (ent->flags & FL_BOUNCE_HALF)
	{
		// (2026-12-25) with SP's numbers a detonator and the flechette's bombs keep half of their speed, as in SP: they came to
		// rest twice as far behind the one they were thrown at. A bomb that lies still goes off half a second later
		const qboolean bomb = ent->think == WP_flechette_alt_blow;
		const qboolean sp_bounce = (bomb || ent->s.weapon == WP_THERMAL) && BG_MissionWeaponsSP();

		VectorScale(ent->s.pos.trDelta, sp_bounce ? 0.5f : 0.65f, ent->s.pos.trDelta);
		if (sp_bounce && bomb && trace->plane.normal[2] > 0.7 && ent->s.pos.trDelta[2] < 40)
		{
			G_SetOrigin(ent, trace->endpos);
			ent->nextthink = level.time + 500;
			return;
		}
		// check for stop
		if (trace->plane.normal[2] > 0.2 && VectorLength(ent->s.pos.trDelta) < 40)
		{
			G_SetOrigin(ent, trace->endpos);
			return;
		}
	}

	if (ent->s.weapon == WP_THERMAL)
	{
		//slight hack for hit sound
		G_Sound(ent, CHAN_BODY, G_SoundIndex(va("sound/weapons/thermal/bounce%i.wav", Q_irand(1, 2))));
	}
	else if (ent->s.weapon == WP_SABER)
	{
		G_Sound(ent, CHAN_BODY, G_SoundIndex(va("sound/weapons/saber/bounce%i.wav", Q_irand(1, 3))));
	}
	else if (ent->s.weapon == G2_MODEL_PART)
	{
		//Limb bounce sound?
	}

	VectorAdd(ent->r.currentOrigin, trace->plane.normal, ent->r.currentOrigin);
	VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;

	if (ent->bounceCount != -5)
	{
		ent->bounceCount--;
	}
}
static void NoghriGasCloudThink(gentity_t* self);

static void G_SpawnNoghriGasCloud(const gentity_t* missile, vec3_t origin)
{
	gentity_t* ent = G_Spawn();
	vec3_t up = { 0, 0, 1 };

	ent->classname = "noghri_gas";
	ent->r.svFlags |= SVF_NOCLIENT;
	ent->parent = missile->parent;
	ent->splashRadius = missile->splashRadius;
	ent->s.time = level.time;
	G_SetOrigin(ent, origin);
	SHR_SET_THINK(ent, NoghriGasCloudThink);
	ent->nextthink = level.time + FRAMETIME;

	G_PlayEffectID(G_EffectIndex("noghri_stick/gas_cloud"), origin, up);
	ent->fx_time = level.time + 250;
}
#endif

//------------------------------------------------
// whose shot it is, and when a thermal goes off
#ifdef SP_GAME
#define MISSILE_OWNER(ent)	(ent)->owner
#define MISSILE_FUSE(ent)	(ent)->delay
#else
#define MISSILE_OWNER(ent)	G_BoltShooter(ent) // (ent->owner is no one here: nobody noticed where a shot landed, 2026-12-24)
#define MISSILE_FUSE(ent)	(ent)->genericValue5
#endif

static void G_MissileAddAlerts(gentity_t* ent)
{
	//Add the event
	if (ent->s.weapon == WP_THERMAL && (MISSILE_FUSE(ent) - level.time < 2000 || ent->s.pos.trType == TR_INTERPOLATE))
	{
		//a thermal about to explode or rolling
		if (MISSILE_FUSE(ent) - level.time < 500)
		{
			//half a second before it explodes!
			AddSoundEvent(MISSILE_OWNER(ent), ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, qfalse, qtrue);
			AddSightEvent(MISSILE_OWNER(ent), ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER_GREAT, 20);
		}
		else
		{
			//2 seconds until it explodes or it's rolling
			AddSoundEvent(MISSILE_OWNER(ent), ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
			AddSightEvent(MISSILE_OWNER(ent), ent->SHR_currentOrigin, ent->splashRadius * 2, AEL_DANGER, 20);
		}
	}
	else
	{
#ifdef SP_GAME
		AddSoundEvent(MISSILE_OWNER(ent), ent->currentOrigin, 128, AEL_DISCOVERED);
#else
		AddSoundEvent(MISSILE_OWNER(ent), ent->r.currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
#endif
		AddSightEvent(MISSILE_OWNER(ent), ent->SHR_currentOrigin, 256, AEL_DISCOVERED, 40);
	}
}

#ifdef SP_GAME
//------------------------------------------------------
static void G_MissileImpact_MD(gentity_t* ent, trace_t* trace, const int hit_loc = HL_NONE)
{
	vec3_t diff = {};

	gentity_t* other = &g_entities[trace->entityNum];

	if (other == ent)
	{
		assert(0 && "missile hit itself!!!");
		return;
	}
	if (trace->plane.normal[0] == 0.0f &&
		trace->plane.normal[1] == 0.0f &&
		trace->plane.normal[2] == 0.0f)
	{
		//model moved into missile in flight probably...
		trace->plane.normal[0] = -ent->s.pos.trDelta[0];
		trace->plane.normal[1] = -ent->s.pos.trDelta[1];
		trace->plane.normal[2] = -ent->s.pos.trDelta[2];
		VectorNormalize(trace->plane.normal);
	}

	if (G_FourArmSpinTurnsBolt(other, ent))
	{
		G_ReflectMissile_JKA(other, ent, trace->plane.normal);
		G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal, qfalse);
		return; // (2026-12-26) General Grievous' held spin with four sabers
	}

	if (ent->owner && (other->takedamage || other->client))
	{
		if (!ent->lastEnemy || ent->lastEnemy == ent->owner)
		{
			//a missile that was not reflected or, if so, still is owned by original owner
			if (LogAccuracyHit(other, ent->owner))
			{
				ent->owner->client->ps.persistant[PERS_ACCURACY_HITS]++;
			}
			if (ent->owner->client && !ent->owner->s.number)
			{
				if (W_AccuracyLoggableWeapon(ent->s.weapon, qfalse, ent->methodOfDeath))
				{
					ent->owner->client->sess.missionStats.hits++;
				}
			}
		}
	}

	// check for bounce
	auto bounce = static_cast<qboolean>(!other->takedamage && ent->s.eFlags & (EF_BOUNCE | EF_BOUNCE_HALF)
		|| (trace->surfaceFlags & SURF_FORCEFIELD || other->flags & FL_SHIELDED)
		&& !ent->splashDamage && !ent->splashRadius && ent->s.weapon != WP_NOGHRI_STICK);

	qboolean beskar = G_IsBeskarDeflect(ent, other);
	qboolean boba_fett = G_IsBobaDeflect(ent, other);

	if (ent->dflags & DAMAGE_HEAVY_WEAP_CLASS)
	{
		// heavy class missiles generally never bounce.
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
	}

	if (other->flags & (FL_DMG_BY_HEAVY_WEAP_ONLY | FL_SHIELDED))
	{
		if (strcmp("misc_ion_cannon", other->classname) == 0 && other->flags & FL_SHIELDED)
		{
			// Anything will bounce off of us.
			bounce = qtrue;
			// Not exactly the debounce time, but rather the impact time for the shield effect...play effect for 1 second
			other->painDebounceTime = level.time + 1000;
		}
	}

	if (ent->s.weapon == WP_DEMP2)
	{
		// demp2 shots can never bounce
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
		// in fact, alt-charge shots will not call the regular impact functions
		if (ent->alt_fire)
		{
			// detonate at the trace end
			VectorCopy(trace->endpos, ent->currentOrigin);
			VectorCopy(trace->plane.normal, ent->pos1);
			DEMP2_AltDetonate(ent);
			return;
		}
	}

	if ((beskar || boba_fett) &&
		other->health > 0 &&
		!PM_PainAnim(other->client->ps.torsoAnim) &&
		!BG_InDeathAnim(other->client->ps.torsoAnim) &&
		!PM_InKataAnim(other->client->ps.legsAnim) &&
		!PM_InKataAnim(other->client->ps.torsoAnim) &&
		!PM_InKnockDown(&other->client->ps) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		bounce = qfalse;
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		if (Q_irand(0, 3))
		{// 75% chance to play pain anim
			if (PM_CrouchAnim(other->client->ps.legsAnim))
			{
				vec3_t dir = {};
				VectorSubtract(ent->currentOrigin, other->currentOrigin, dir);
				VectorNormalize(dir);

				G_Knockdown(other, ent, dir, 50, qtrue);
			}
			else
			{
				NPC_SetAnim(other, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				other->client->ps.torsoAnimTimer = 400;
			}
		}

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		G_MissileBounceBeskarEffect(ent, trace->plane.normal);
		return;
	}

	if (bounce)
	{
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		if (other->NPC)
		{
			G_Damage(other, ent, ent->owner, ent->currentOrigin, ent->s.pos.trDelta, 0, DAMAGE_NO_DAMAGE, MOD_UNKNOWN);
		}

		G_BounceMissile(ent, trace);

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal,
			static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));

		return;
	}

	if (other->NPC)
	{
		if (!other->takedamage && ent->s.eFlags & EF_BOUNCE_SHRAPNEL
			|| trace->surfaceFlags & SURF_FORCEFIELD && !ent->splashDamage && !ent->splashRadius)
		{
			if (!(other->contents & CONTENTS_LIGHTSABER)
				|| g_spskill->integer <= 0 //on easy, it reflects all shots
				|| g_spskill->integer == 1 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2
				//on medium it won't reflect flechette or demp shots
				|| g_spskill->integer >= 2 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2 && ent->s.
				weapon != WP_BOWCASTER && ent->s.weapon != WP_REPEATER)
				//on hard it won't reflect flechette, demp, repeater or bowcaster shots
			{
				G_BounceMissile(ent, trace);

				if (--ent->bounceCount < 0)
				{
					ent->s.eFlags &= ~EF_BOUNCE_SHRAPNEL;
				}
				G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal,
					static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));
				return;
			}
		}
	}
	else
	{
		if (!other->takedamage && ent->s.eFlags & EF_BOUNCE_SHRAPNEL
			|| trace->surfaceFlags & SURF_FORCEFIELD && !ent->splashDamage && !ent->splashRadius)
		{
			if (!(other->contents & CONTENTS_LIGHTSABER))
			{
				G_BounceMissile(ent, trace);

				if (--ent->bounceCount < 0)
				{
					ent->s.eFlags &= ~EF_BOUNCE_SHRAPNEL;
				}
				G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal,
					static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));
				return;
			}
		}
	}

	if ((!other->takedamage || other->client && other->health <= 0)
		&& ent->s.weapon == WP_THERMAL
		&& !ent->alt_fire)
	{
		//rolling thermal det
		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		return;
	}

	// check for sticking
	if (ent->s.eFlags & EF_MISSILE_STICK)
	{
		if (ent->owner)
		{
			//Add the event
			if (ent->s.weapon == WP_TRIP_MINE)
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius / static_cast<float>(2), AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DISCOVERED, 60);
			}
			else
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, 256, AEL_DISCOVERED, 10);
			}
		}

		G_MissileStick(ent, other, trace);
		return;
	}

	if (strcmp(ent->classname, "stun") == 0)
	{
		vec3_t v{};
		gentity_t* nent = G_Spawn();

		if (other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffect("stunBaton/flesh_impact", ent->currentOrigin);
			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			if (other->takedamage && other->client)
			{
				other->client->stunDamage = 20;
				other->client->stunTime = level.time + 500;
				if (other->client->ps.powerups[PW_SHOCKED] < level.time + 100)
				{
					// ... do the effect for a split second for some more feedback
					other->s.powerups |= 1 << PW_SHOCKED;
					other->client->ps.powerups[PW_SHOCKED] = level.time + 6000;
				}
				G_Damage(other, ent, ent, v, ent->currentOrigin, TASER_DAMAGE, DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);

				if (other->client->ps.stats[STAT_HEALTH] <= 0) // if we are dead
				{
					vec3_t spot = {};

					VectorCopy(other->currentOrigin, spot);

					other->flags |= FL_DISINTEGRATED;
					other->svFlags |= SVF_BROADCAST;
					gentity_t* tent = G_TempEntity(spot, EV_DISINTEGRATION);
					tent->s.eventParm = PW_DISRUPTION;
					tent->svFlags |= SVF_BROADCAST;
					tent->owner = other;

					if (other->playerModel >= 0)
					{
						// don't let 'em animate
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->rootBone, level.time);
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->motionBone, level.time);
						gi.G2API_PauseBoneAnimIndex(&other->ghoul2[other->playerModel], other->lowerLumbarBone,
							level.time);
					}

					//not solid anymore
					other->contents = 0;
					other->maxs[2] = -8;

					//need to pad deathtime some to stick around long enough for death effect to play
					if (other->NPC) // the player has no NPC data: killing the player crashed here
					{
						other->NPC->timeOfDeath = level.time + 2000;
					}
				}
				else
				{
					G_BlastDown(other, ent, v, 25);
				}
			}
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffect("impacts/droid_impact1", ent->currentOrigin);
			ent->enemy = nullptr;
		}

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GENERAL;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		gi.linkentity(ent);
		gi.linkentity(nent);

		return;
	}

	if (strcmp(ent->classname, "hook") == 0)
	{
		vec3_t v{};
		gentity_t* nent = G_Spawn();

		if (other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffect("blaster/flesh_impact", ent->currentOrigin);
			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			if (other->takedamage && other->client)
			{
				G_Damage(other, ent, ent, v, ent->currentOrigin, TASER_DAMAGE, DAMAGE_NO_KNOCKBACK, MOD_IMPACT);

				GEntity_PainFunc(other, ent, ent, other->currentOrigin, 0, MOD_IMPACT);

				// the hook yanks him off his feet towards the grappler, as force pull does (MD team)
				if (other->health > 0 && ent->parent && ent->parent->client && other != ent->parent)
				{
					vec3_t pull_dir = {};
					VectorSubtract(ent->parent->currentOrigin, other->currentOrigin, pull_dir);
					pull_dir[2] = 0;
					VectorNormalize(pull_dir);

					G_Knockdown(other, ent->parent, pull_dir, 300, qtrue);

					if (PM_InKnockDown(&other->client->ps))
					{
						// dragged about 5 feet (~60 units) towards the grappler: no ground friction while pm_time runs
						VectorScale(pull_dir, 240.0f, other->client->ps.velocity);
						other->client->ps.velocity[2] = 100.0f;
						other->client->ps.pm_time = 250;
						other->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
				}
			}
			nent->s.otherentityNum2 = other->s.number;

			ent->enemy = other;
			v[0] = other->currentOrigin[0] + (other->mins[0] + other->maxs[0]) * 0.5f;
			v[1] = other->currentOrigin[1] + (other->mins[1] + other->maxs[1]) * 0.5f;
			v[2] = other->currentOrigin[2] + (other->mins[2] + other->maxs[2]) * 0.5f;
			SnapVectorTowards(v, ent->s.pos.trBase); // save net bandwidth
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffect("impacts/droid_impact1", ent->currentOrigin);
			ent->enemy = nullptr;
		}

		SnapVectorTowards(v, ent->s.pos.trBase);

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GENERAL;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		ent->e_ThinkFunc = thinkF_Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		if (!other->takedamage)
		{
			ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
			VectorCopy(ent->currentOrigin, ent->parent->client->ps.lastHitLoc);
		}

		gi.linkentity(ent);
		gi.linkentity(nent);

		return;
	}

	// check for hitting a lightsaber
	if (WP_SaberMustBoltBlock(other, ent, qfalse, trace->endpos, -1, -1)
		&& !WP_DoingForcedAnimationForForcePowers(other))
	{
		//play projectile block animation
		if (other->client && !PM_SaberInAttack(other->client->ps.saberMove)
			|| other->client && (other->client->usercmd.buttons & BUTTON_USE_FORCE
				|| other->client->usercmd.buttons & BUTTON_FORCEGRIP
				|| other->client->usercmd.buttons & BUTTON_DASH
				|| other->client->usercmd.buttons & BUTTON_LIGHTNING_STRIKE
				|| other->client->usercmd.buttons & BUTTON_FORCE_LIGHTNING))
		{
			other->client->ps.weaponTime = 0;
		}

		VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
		VectorNormalize(diff);

		WP_HandleBoltBlock(other, ent, diff);

		if (g_SerenityJediEngineMode->integer == 2)
		{
			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_RED"Advanced MD Mode HandleBoltBlock Blocking\n");
			}
		}
		else
		{
			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_RED"MD Mode HandleBoltBlock Blocking\n");
			}
		}

		// other is the blocker himself here (a body hit), not a saber: other->owner was always NULL, so the block
		// stats and SEF_DEFLECTED (for the Jedi AI) never counted these blocks
		if (!other->s.number)
		{
			other->client->sess.missionStats.saberBlocksCnt++;
		}
		other->client->ps.saberEventFlags |= SEF_DEFLECTED;

		//do the effect, along the bolt's new flight (it was given the hit surface's normal)
		VectorCopy(ent->s.pos.trDelta, diff);
		VectorNormalize(diff);
		G_MissileReflectEffect(ent, diff);

		return;
	}
	if (other->contents & CONTENTS_LIGHTSABER)
	{
		//hit this person's saber, so.. (the block counts below, once it is a block: it counted every bolt that
		// touched the blade, from behind too)
		if (other && other->owner && other->owner->takedamage && other->owner->client &&
			(!ent->splashDamage || !ent->splashRadius) &&
			ent->s.weapon != WP_ROCKET_LAUNCHER &&
			ent->s.weapon != WP_THERMAL &&
			ent->s.weapon != WP_TRIP_MINE &&
			ent->s.weapon != WP_DET_PACK &&
			ent->s.weapon != WP_NOGHRI_STICK &&
			ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT &&
			ent->methodOfDeath != MOD_CONC &&
			ent->methodOfDeath != MOD_CONC_ALT)

		{
			if (!other->owner || !other->owner->client || other->owner->client->ps.saberInFlight
				|| InFront(ent->currentOrigin, other->owner->currentOrigin, other->owner->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE)
				&& !WP_DoingForcedAnimationForForcePowers(other))
			{
				//Jedi cannot block shots from behind!
				VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
				VectorNormalize(diff);

				if (other->owner->client && !PM_SaberInAttack(other->owner->client->ps.saberMove)
					|| other->owner->client && (other->owner->client->usercmd.buttons & BUTTON_USE_FORCE
						|| other->owner->client->usercmd.buttons & BUTTON_FORCEGRIP
						|| other->owner->client->usercmd.buttons & BUTTON_DASH
						|| other->owner->client->usercmd.buttons & BUTTON_LIGHTNING_STRIKE
						|| other->owner->client->usercmd.buttons & BUTTON_FORCE_LIGHTNING))
				{
					other->owner->client->ps.weaponTime = 0;
				}

				WP_HandleBoltBlock(other, ent, diff);

				if (g_SerenityJediEngineMode->integer == 2 || g_DebugSaberCombat->integer)
				{
					if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
					{
						Com_Printf(S_COLOR_ORANGE"Advanced MD Mode ReflectMissileBolt Reflecting\n");
					}
				}
				else
				{
					if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
					{
						Com_Printf(S_COLOR_ORANGE"MD Mode ReflectMissileBolt Reflecting\n");
					}
				}

				if (!other->owner->s.number)
				{
					other->owner->client->sess.missionStats.saberBlocksCnt++;
				}
				other->owner->client->ps.saberEventFlags |= SEF_DEFLECTED;
				//do the effect, along the bolt's new flight
				VectorCopy(ent->s.pos.trDelta, diff);
				VectorNormalize(diff);
				G_MissileReflectEffect(ent, diff);

				return;
			}
		}
		else
		{
			//still do the bounce effect
			G_MissileReflectEffect(ent, trace->plane.normal);
		}
	}
	G_MissileImpacted(ent, other, trace->endpos, trace->plane.normal, hit_loc);
}

static void G_MissileImpactJKA(gentity_t* ent, trace_t* trace, const int hit_loc = HL_NONE)
{
	vec3_t diff = {};

	gentity_t* other = &g_entities[trace->entityNum];

	if (other == ent)
	{
		assert(0 && "missile hit itself!!!");
		return;
	}
	if (trace->plane.normal[0] == 0.0f &&
		trace->plane.normal[1] == 0.0f &&
		trace->plane.normal[2] == 0.0f)
	{
		//model moved into missile in flight probably...
		trace->plane.normal[0] = -ent->s.pos.trDelta[0];
		trace->plane.normal[1] = -ent->s.pos.trDelta[1];
		trace->plane.normal[2] = -ent->s.pos.trDelta[2];
		VectorNormalize(trace->plane.normal);
	}

	if (G_FourArmSpinTurnsBolt(other, ent))
	{
		G_ReflectMissile_JKA(other, ent, trace->plane.normal);
		G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal, qfalse);
		return; // (2026-12-26) General Grievous' held spin with four sabers
	}

	if (ent->owner && (other->takedamage || other->client))
	{
		if (!ent->lastEnemy || ent->lastEnemy == ent->owner)
		{
			//a missile that was not reflected or, if so, still is owned by original owner
			if (LogAccuracyHit(other, ent->owner))
			{
				ent->owner->client->ps.persistant[PERS_ACCURACY_HITS]++;
			}
			if (ent->owner->client && !ent->owner->s.number)
			{
				if (W_AccuracyLoggableWeapon(ent->s.weapon, qfalse, ent->methodOfDeath))
				{
					ent->owner->client->sess.missionStats.hits++;
				}
			}
		}
	}
	// check for bounce
	//OR: if the surfaceParm is has a reflect property (magnetic shielding) and the missile isn't an exploding missile
	auto bounce = static_cast<qboolean>(!other->takedamage && ent->s.eFlags & (EF_BOUNCE | EF_BOUNCE_HALF)
		|| (trace->surfaceFlags & SURF_FORCEFIELD || other->flags & FL_SHIELDED)
		&& !ent->splashDamage && !ent->splashRadius && ent->s.weapon != WP_NOGHRI_STICK);

	qboolean beskar = G_IsBeskarDeflect(ent, other);
	qboolean boba_fett = G_IsBobaDeflect(ent, other);

	if (ent->dflags & DAMAGE_HEAVY_WEAP_CLASS)
	{
		// heavy class missiles generally never bounce.
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
	}

	if (other->flags & (FL_DMG_BY_HEAVY_WEAP_ONLY | FL_SHIELDED))
	{
		// Dumb assumption, but I guess we must be a shielded ion_cannon??  We should probably verify
		// if it's an ion_cannon that's Heavy Weapon only, we don't want to make it shielded do we...?
		if (strcmp("misc_ion_cannon", other->classname) == 0 && other->flags & FL_SHIELDED)
		{
			// Anything will bounce off of us.
			bounce = qtrue;

			// Not exactly the debounce time, but rather the impact time for the shield effect...play effect for 1 second
			other->painDebounceTime = level.time + 1000;
		}
	}

	if (ent->s.weapon == WP_DEMP2)
	{
		// demp2 shots can never bounce
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
		// in fact, alt-charge shots will not call the regular impact functions
		if (ent->alt_fire)
		{
			// detonate at the trace end
			VectorCopy(trace->endpos, ent->currentOrigin);
			VectorCopy(trace->plane.normal, ent->pos1);
			DEMP2_AltDetonate(ent);
			return;
		}
	}

	if ((beskar || boba_fett) &&
		other->health > 0 &&
		!PM_PainAnim(other->client->ps.torsoAnim) &&
		!BG_InDeathAnim(other->client->ps.torsoAnim) &&
		!PM_InKataAnim(other->client->ps.legsAnim) &&
		!PM_InKataAnim(other->client->ps.torsoAnim) &&
		!PM_InKnockDown(&other->client->ps) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		bounce = qfalse;
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		if (Q_irand(0, 3))
		{// 75% chance to play pain anim
			if (PM_CrouchAnim(other->client->ps.legsAnim))
			{
				vec3_t dir = {};
				VectorSubtract(ent->currentOrigin, other->currentOrigin, dir);
				VectorNormalize(dir);

				G_Knockdown(other, ent, dir, 50, qtrue);
			}
			else
			{
				NPC_SetAnim(other, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				other->client->ps.torsoAnimTimer = 400;
			}
		}

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		G_MissileBounceBeskarEffect(ent, trace->plane.normal);
		return;
	}

	if (bounce)
	{
		// Check to see if there is a bounce count
		if (ent->bounceCount)
		{
			// decrement number of bounces and then see if it should be done bouncing
			if (!--ent->bounceCount)
			{
				// He (or she) will bounce no more (after this current bounce, that is).
				ent->s.eFlags &= ~(EF_BOUNCE | EF_BOUNCE_HALF);
			}
		}

		if (other->NPC)
		{
			G_Damage(other, ent, ent->owner, ent->currentOrigin, ent->s.pos.trDelta, 0, DAMAGE_NO_DAMAGE, MOD_UNKNOWN);
		}

		G_BounceMissile(ent, trace);

		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal,
			static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));

		return;
	}

	if (!other->takedamage && ent->s.eFlags & EF_BOUNCE_SHRAPNEL
		|| trace->surfaceFlags & SURF_FORCEFIELD && !ent->splashDamage && !ent->splashRadius)
	{
		if (!(other->contents & CONTENTS_LIGHTSABER)
			|| g_spskill->integer <= 0 //on easy, it reflects all shots
			|| g_spskill->integer == 1 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2
			//on medium it won't reflect flechette or demp shots
			|| g_spskill->integer >= 2 && ent->s.weapon != WP_FLECHETTE && ent->s.weapon != WP_DEMP2 && ent->s.weapon
			!= WP_BOWCASTER && ent->s.weapon != WP_REPEATER)
			//on hard it won't reflect flechette, demp, repeater or bowcaster shots
		{
			G_BounceMissile(ent, trace);

			if (--ent->bounceCount < 0)
			{
				ent->s.eFlags &= ~EF_BOUNCE_SHRAPNEL;
			}
			G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal,
				static_cast<qboolean>(trace->entityNum == ENTITYNUM_WORLD));
			return;
		}
	}

	if ((!other->takedamage || other->client && other->health <= 0)
		&& ent->s.weapon == WP_THERMAL
		&& !ent->alt_fire)
	{
		//rolling thermal det - FIXME: make this an eFlag like bounce & stick!!!
		if (ent->owner)
		{
			G_MissileAddAlerts(ent);
		}
		return;
	}

	// check for sticking
	if (ent->s.eFlags & EF_MISSILE_STICK)
	{
		if (ent->owner)
		{
			//Add the event
			if (ent->s.weapon == WP_TRIP_MINE)
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius / static_cast<float>(2), AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DISCOVERED, 60);
			}
			else
			{
				AddSoundEvent(ent->owner, ent->currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
				AddSightEvent(ent->owner, ent->currentOrigin, 256, AEL_DISCOVERED, 10);
			}
		}

		G_MissileStick(ent, other, trace);
		return;
	}

	// check for hitting a lightsaber
	if (WP_SaberMustBoltBlockJKAMode(other, ent, qfalse, trace->endpos, -1, -1)
		&& !WP_DoingForcedAnimationForForcePowers(other))
	{
		//play projectile block animation
		if (other->client && !PM_SaberInAttack(other->client->ps.saberMove)
			|| other->client && (other->client->usercmd.buttons & BUTTON_USE_FORCE
				|| other->client->usercmd.buttons & BUTTON_FORCEGRIP
				|| other->client->usercmd.buttons & BUTTON_DASH
				|| other->client->usercmd.buttons & BUTTON_LIGHTNING_STRIKE
				|| other->client->usercmd.buttons & BUTTON_FORCE_LIGHTNING))
		{
			other->client->ps.weaponTime = 0;
		}

		VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
		VectorNormalize(diff);

		G_BoltBlockMissile(other, ent, diff);

		if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_RED"G_ReflectMissile_JKA\n");
		}

		// other is the blocker himself here (a body hit), not a saber: other->owner was always NULL, so the block
		// stats and SEF_DEFLECTED (for the Jedi AI) never counted these blocks
		if (!other->s.number)
		{
			other->client->sess.missionStats.saberBlocksCnt++;
		}
		other->client->ps.saberEventFlags |= SEF_DEFLECTED;

		//do the effect, along the bolt's new flight (it was given the hit surface's normal)
		VectorCopy(ent->s.pos.trDelta, diff);
		VectorNormalize(diff);
		G_MissileReflectEffect(ent, diff);

		return;
	}
	if (other && (other->contents & CONTENTS_LIGHTSABER))
	{
		gentity_t* owner = other->owner; // (the block counts below, once it is a block)

		if ((g_spskill->integer <= 0 ||
			(g_spskill->integer == 1 &&
				ent->s.weapon != WP_FLECHETTE &&
				ent->s.weapon != WP_DEMP2) ||
			(g_spskill->integer >= 2 &&
				ent->s.weapon != WP_FLECHETTE &&
				ent->s.weapon != WP_DEMP2 &&
				ent->s.weapon != WP_BOWCASTER &&
				ent->s.weapon != WP_REPEATER)) &&
			(!ent->splashDamage || !ent->splashRadius) &&
			ent->s.weapon != WP_NOGHRI_STICK)
		{
			if (!owner ||
				!owner->client ||
				owner->client->ps.saberInFlight ||
				(InFront(ent->currentOrigin,
					owner->currentOrigin,
					owner->client->ps.viewangles,
					SABER_REFLECT_MISSILE_CONE) &&
					!WP_DoingForcedAnimationForForcePowers(other)))
			{
				int block_chance = 0;

				if (owner && owner->client)
				{
					switch (owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE])
					{
					case FORCE_LEVEL_3: block_chance = 10; break;
					case FORCE_LEVEL_2: block_chance = 3;  break;
					case FORCE_LEVEL_1: block_chance = 1;  break;
					default: break;
					}

					if (block_chance &&
						(owner->client->ps.forcePowersActive & (1 << FP_SPEED)))
					{
						block_chance += owner->client->ps.forcePowerLevel[FP_SPEED] * 2;
					}
				}

				if (Q_irand(0, block_chance))
				{
					vec3_t diff = {};
					VectorSubtract(ent->currentOrigin, other->currentOrigin, diff);
					VectorNormalize(diff);

					G_BoltBlockMissile(other, ent, diff);

					if (owner && owner->client)
					{
						if (!owner->s.number)
						{
							owner->client->sess.missionStats.saberBlocksCnt++;
						}
						owner->client->ps.saberEventFlags |= SEF_DEFLECTED;
					}

					// the effect along the bolt's new flight
					VectorCopy(ent->s.pos.trDelta, diff);
					VectorNormalize(diff);
					G_MissileReflectEffect(ent, diff);
					return;
				}
			}
		}
		else
		{
			G_MissileReflectEffect(ent, trace->plane.normal);
		}
	}

	G_MissileImpacted(ent, other, trace->endpos, trace->plane.normal, hit_loc);
}
#else
/*
=================
G_ClothMapBlast

SJE cg_clothMapExplosion (as SP): radius damage that is not a missile's own blast - an exploding crate, barrel or
breakable, a det pack, a turret, a vehicle, a damaging map effect - blows the capes and robes near it (EV_CLOTH_BLAST,
cg_event.c CG_ClothMapBlast). Lasting damage (gas, fire, lava) and tiny pops are not blasts.
g_clothBlastByCgame: set around the radius damage of a missile whose blast the cgame already sends from its impact
event (G_ClothBlastByCgame); G_RadiusDamage takes it back at once, so an explosion that one sets off (a chain of
crates) is the map's again.
=================
*/
qboolean g_clothBlastByCgame = qfalse;

qboolean G_ClothBlastByCgame(const gentity_t* ent)
{
	float radius, strength;
	return !ent->s.emplacedOwner
		&& BG_ClothBlastSize(ent->s.weapon, ent->s.eFlags & EF_ALT_FIRING ? qtrue : qfalse, &radius, &strength) ? qtrue : qfalse;
}

void G_ClothMapBlast(vec3_t origin, const float damage, const float radius, const int mod)
{
	if (mod == MOD_GAS || mod == MOD_BURNING || mod == MOD_LAVA || damage < 5.0f || radius < 24.0f)
	{
		return;
	}
	gentity_t* te = G_TempEntity(origin, EV_CLOTH_BLAST);
	te->s.origin2[0] = damage;
	te->s.origin2[1] = radius;
}

/*
================
g_explode_missile

Explode a missile without an impact
================
*/
void g_explode_missile(gentity_t* ent)
{
	vec3_t dir = { 0 };
	vec3_t origin = { 0 };

	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	SnapVector(origin);
	G_SetOrigin(ent, origin);

	// we don't have a valid direction, so just point straight up
	dir[0] = dir[1] = 0;
	dir[2] = 1;

	ent->s.eType = ET_GENERAL;
	G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(dir));

	ent->freeAfterEvent = qtrue;

	ent->takedamage = qfalse;
	// splash damage
	if (ent->splashDamage)
	{
		if (ent->s.eType == ET_MISSILE //missile
			&& ent->s.eFlags & EF_JETPACK_ACTIVE //vehicle missile
			&& ent->r.ownerNum < MAX_CLIENTS) //valid client owner
		{
			//set my parent to my owner for purposes of damage credit...
			ent->parent = &g_entities[ent->r.ownerNum];
		}
		g_clothBlastByCgame = G_ClothBlastByCgame(ent);	// not a map explosion: its EV_MISSILE_MISS above blows the cloth
		const qboolean splashHit = G_RadiusDamage(ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius, ent,
			ent, ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
		if (splashHit)
		{
			if (ent->parent)
			{
				g_entities[ent->parent->s.number].client->accuracy_hits++;
			}
			else if (ent->activator)
			{
				g_entities[ent->activator->s.number].client->accuracy_hits++;
			}
		}
	}

	trap->LinkEntity((sharedEntity_t*)ent);
}
#endif

static void G_RunStuckMissile(gentity_t* ent)
{
	if (ent->takedamage)
	{
		if (ent->s.groundEntityNum >= 0 && ent->s.groundEntityNum < ENTITYNUM_WORLD)
		{
			gentity_t* other = &g_entities[ent->s.groundEntityNum];

			if (!VectorCompare(vec3_origin, other->s.pos.trDelta) && other->s.pos.trType != TR_STATIONARY ||
				!VectorCompare(vec3_origin, other->s.apos.trDelta) && other->s.apos.trType != TR_STATIONARY)
			{
				//thing I stuck to is moving or rotating now, kill me
				G_Damage(ent, other, other, NULL, NULL, 99999, 0, MOD_CRUSH);
				return;
			}
		}
	}
	// check think function
	G_RunThink(ent);
}

#ifdef SP_GAME
/*
==================

G_GroundTrace

==================
*/
static int G_GroundTrace(const gentity_t* ent, pml_t* pPml)
{
	vec3_t point{};
	trace_t trace;

	point[0] = ent->currentOrigin[0];
	point[1] = ent->currentOrigin[1];
	point[2] = ent->currentOrigin[2] - 0.25;

	gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, point, ent->s.number, ent->clipmask,
		static_cast<EG2_Collision>(0), 0);
	pPml->groundTrace = trace;

	// do something corrective if the trace starts in a solid...
	if (trace.allsolid)
	{
		pPml->groundPlane = qfalse;
		pPml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// if the trace didn't hit anything, we are in free fall
	if (trace.fraction == 1.0)
	{
		pPml->groundPlane = qfalse;
		pPml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// check if getting thrown off the ground
	if (ent->s.pos.trDelta[2] > 0 && DotProduct(ent->s.pos.trDelta, trace.plane.normal) > 10)
	{
		pPml->groundPlane = qfalse;
		pPml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	// slopes that are too steep will not be considered on ground
	if (trace.plane.normal[2] < MIN_WALK_NORMAL)
	{
		pPml->groundPlane = qtrue;
		pPml->walking = qfalse;
		return ENTITYNUM_NONE;
	}

	pPml->groundPlane = qtrue;
	pPml->walking = qtrue;

	return trace.entityNum;
}

static void G_ClipVelocity(vec3_t in, vec3_t normal, vec3_t out, const float overbounce)
{
	float backoff = DotProduct(in, normal);

	if (backoff < 0)
	{
		backoff *= overbounce;
	}
	else
	{
		backoff /= overbounce;
	}

	for (int i = 0; i < 3; i++)
	{
		const float change = normal[i] * backoff;
		out[i] = in[i] - change;
	}
}

/*
==================

G_RollMissile

reworking the rolling object code,
still needs to stop bobbling up & down,
need to get roll angles right,
and need to maybe make the transfer of velocity happen on impacts?
Also need bounce sound for bounces off a floor.
Also need to not bounce as much off of enemies
Also gets stuck inside thrower if looking down when thrown

==================
*/
constexpr auto MAX_CLIP_PLANES = 5;
constexpr auto BUMPCLIP = 1.5f;

static void G_RollMissile(gentity_t* ent)
{
	int numPlanes = 0;
	vec3_t planes[MAX_CLIP_PLANES]{};
	vec3_t primal_velocity = {};
	int i = 0;
	trace_t trace;
	vec3_t end_velocity = {};
	pml_t objPML;
	float bounceAmt = 0.0f;

	memset(&objPML, 0, sizeof objPML);

	G_GroundTrace(ent, &objPML);

	objPML.frametime = (static_cast<double>(level.time) - level.previousTime) * 0.001;

	constexpr int numbumps = 4;

	VectorCopy(ent->s.pos.trDelta, primal_velocity);

	VectorCopy(ent->s.pos.trDelta, end_velocity);
	end_velocity[2] -= g_gravity->value * objPML.frametime;
	ent->s.pos.trDelta[2] = (ent->s.pos.trDelta[2] + end_velocity[2]) * 0.5;
	primal_velocity[2] = end_velocity[2];
	if (objPML.groundPlane)
	{
		//FIXME: never happens!
		// slide along the ground plane
		G_ClipVelocity(ent->s.pos.trDelta, objPML.groundTrace.plane.normal, ent->s.pos.trDelta, BUMPCLIP);
		VectorScale(ent->s.pos.trDelta, 0.9f, ent->s.pos.trDelta);
	}

	float time_left = objPML.frametime;

	// never turn against the ground plane
	if (objPML.groundPlane)
	{
		numPlanes = 1;
		VectorCopy(objPML.groundTrace.plane.normal, planes[0]);
	}
	else
	{
		numPlanes = 0;
	}

	for (int bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		vec3_t end = {};
		// calculate position we are trying to move to
		VectorMA(ent->currentOrigin, time_left, ent->s.pos.trDelta, end);

		// see if we can make it there
		gi.trace(&trace, ent->currentOrigin, ent->mins, ent->maxs, end, ent->s.number, ent->clipmask, G2_RETURNONHIT,
			10);

		//had to move this up above the trace.allsolid check now that for some reason ghoul2 impacts tell me I'm allsolid?!
		//this needs to be fixed, really
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//hit another ent
			gentity_t* hitEnt = &g_entities[trace.entityNum];

			if (hitEnt && (hitEnt->takedamage || hitEnt->contents & CONTENTS_LIGHTSABER))
			{
				if (g_SerenityJediEngineMode->integer)
				{
					G_MissileImpact_MD(hitEnt, &trace);
				}
				else
				{
					G_MissileImpactJKA(hitEnt, &trace);
				}

				if (ent->s.eType == ET_GENERAL)
				{
					//exploded
					return;
				}
			}
		}

		if (trace.allsolid)
		{
			ent->s.pos.trDelta[2] = 0; // don't build up falling damage, but allow sideways acceleration
			return; // qtrue;
		}

		if (trace.fraction > 0)
		{
			// actually covered some distance
			VectorCopy(trace.endpos, ent->currentOrigin);
		}

		if (trace.fraction == 1)
		{
			break; // moved the entire distance
		}

		time_left -= time_left * trace.fraction;

		if (numPlanes >= MAX_CLIP_PLANES)
		{
			// this shouldn't really happen
			VectorClear(ent->s.pos.trDelta);
			return; // qtrue;
		}

		//
		// if this is the same plane we hit before, nudge velocity
		// out along it, which fixes some epsilon issues with
		// non-axial planes
		//
		for (i = 0; i < numPlanes; i++)
		{
			if (DotProduct(trace.plane.normal, planes[i]) > 0.99)
			{
				VectorAdd(trace.plane.normal, ent->s.pos.trDelta, ent->s.pos.trDelta);
				break;
			}
		}
		if (i < numPlanes)
		{
			continue;
		}
		VectorCopy(trace.plane.normal, planes[numPlanes]);
		numPlanes++;

		//
		// modify velocity so it parallels all of the clip planes
		if (trace.entityNum < ENTITYNUM_WORLD && g_entities[trace.entityNum].client)
		{
			// hit a person, bounce off much less
			bounceAmt = OVERCLIP;
		}
		else
		{
			bounceAmt = BUMPCLIP;
		}

		// find a plane that it enters
		for (i = 0; i < numPlanes; i++)
		{
			vec3_t end_clip_velocity = {};
			vec3_t clip_velocity = {};
			const float into = DotProduct(ent->s.pos.trDelta, planes[i]);
			if (into >= 0.1)
			{
				continue; // move doesn't interact with the plane
			}

			// see how hard we are hitting things
			if (-into > pml.impactSpeed)
			{
				pml.impactSpeed = -into;
			}

			// slide along the plane
			G_ClipVelocity(ent->s.pos.trDelta, planes[i], clip_velocity, bounceAmt);

			// slide along the plane
			G_ClipVelocity(end_velocity, planes[i], end_clip_velocity, bounceAmt);

			// see if there is a second plane that the new move enters
			for (int j = 0; j < numPlanes; j++)
			{
				vec3_t dir = {};
				if (j == i)
				{
					continue;
				}
				if (DotProduct(clip_velocity, planes[j]) >= 0.1)
				{
					continue; // move doesn't interact with the plane
				}

				// try clipping the move to the plane
				G_ClipVelocity(clip_velocity, planes[j], clip_velocity, bounceAmt);
				G_ClipVelocity(end_clip_velocity, planes[j], end_clip_velocity, bounceAmt);

				// see if it goes back into the first clip plane
				if (DotProduct(clip_velocity, planes[i]) >= 0)
				{
					continue;
				}

				// slide the original velocity along the crease
				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				float d = DotProduct(dir, ent->s.pos.trDelta);
				VectorScale(dir, d, clip_velocity);

				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				d = DotProduct(dir, end_velocity);
				VectorScale(dir, d, end_clip_velocity);

				// see if there is a third plane the the new move enters
				for (int k = 0; k < numPlanes; k++)
				{
					if (k == i || k == j)
					{
						continue;
					}
					if (DotProduct(clip_velocity, planes[k]) >= 0.1)
					{
						continue; // move doesn't interact with the plane
					}

					// stop dead at a triple plane interaction
					VectorClear(ent->s.pos.trDelta);
					return; // qtrue;
				}
			}

			// if we have fixed all interactions, try another move
			VectorCopy(clip_velocity, ent->s.pos.trDelta);
			VectorCopy(end_clip_velocity, end_velocity);
			break;
		}
		VectorScale(end_velocity, 0.975f, end_velocity);
	}

	VectorCopy(end_velocity, ent->s.pos.trDelta);
}

/*
================
G_RunMissile

================
*/

void G_RunMissile(gentity_t* ent)
{
	vec3_t old_org = {};
	trace_t tr;
	int tr_hit_loc = HL_NONE;

	if (ent->s.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		//in a sand creature's mouth
		if (ent->activator)
		{
			mdxaBone_t boltMatrix = {};
			// Getting the bolt here
			//in hand
			vec3_t sc_angles = { 0 };
			sc_angles[YAW] = ent->activator->currentAngles[YAW];
			gi.G2API_GetBoltMatrix(ent->activator->ghoul2, ent->activator->playerModel, ent->activator->gutBolt,
				&boltMatrix, sc_angles, ent->activator->currentOrigin,
				cg.time ? cg.time : level.time,
				nullptr, ent->activator->s.modelScale);
			// Storing ent position, bolt position, and bolt axis
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->currentOrigin);
			G_SetOrigin(ent, ent->currentOrigin);
		}
		// check think function
		G_RunThink(ent);
		return;
	}

	if (SHR_IS_THINK(ent, wp_stasis_missile_blow))
	{
		// held by Force Stasis (G_StasisMissile): it neither moves nor hits anything, its think does it all
		G_RunThink(ent);
		return;
	}

	VectorCopy(ent->currentOrigin, old_org);

	// get current position
	if (ent->s.pos.trType == TR_INTERPOLATE)
	{
		//rolling missile?
		G_RollMissile(ent);
		if (ent->s.eType != ET_GENERAL)
		{
			//didn't explode
			VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
			gi.trace(&tr, old_org, ent->mins, ent->maxs, ent->currentOrigin, ent->s.number, ent->clipmask,
				G2_RETURNONHIT, 10);
			if (VectorCompare(ent->s.pos.trDelta, vec3_origin))
			{
				VectorClear(ent->s.apos.trDelta);
			}
			else
			{
				vec3_t ang = {}, fwd_dir = {}, rt_dir = {};

				ent->s.apos.trType = TR_INTERPOLATE;
				VectorSet(ang, 0, ent->s.apos.trBase[1], 0);
				AngleVectors(ang, fwd_dir, rt_dir, nullptr);
				const float speed = VectorLength(ent->s.pos.trDelta) * 4;

				//HMM, this works along an axis-aligned dir, but not along diagonals
				//This is because when roll gets to 90, pitch becomes yaw, and vice-versa
				//Maybe need to just set the angles directly?
				ent->s.apos.trDelta[0] = DotProduct(fwd_dir, ent->s.pos.trDelta);
				ent->s.apos.trDelta[1] = 0; //never spin!
				ent->s.apos.trDelta[2] = DotProduct(rt_dir, ent->s.pos.trDelta);

				VectorNormalize(ent->s.apos.trDelta);
				VectorScale(ent->s.apos.trDelta, speed, ent->s.apos.trDelta);

				ent->s.apos.trTime = level.previousTime;
			}
		}
	}
	else
	{
		vec3_t origin = {};
		EvaluateTrajectory(&ent->s.pos, level.time, origin);
		// trace a line from the previous position to the current position,
		// ignoring interactions with the missile owner
		gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin,
			ent->owner ? ent->owner->s.number : ent->s.number, ent->clipmask, G2_COLLIDE, 10);

		if (tr.entityNum != ENTITYNUM_NONE)
		{
			const gentity_t* other = &g_entities[tr.entityNum];
			// check for hitting a lightsaber
			if (other->contents & CONTENTS_LIGHTSABER)
			{
				//hit a lightsaber bbox
				if (other->owner
					&& other->owner->client
					&& !other->owner->client->ps.saberInFlight
					&& (Q_irand(
						0, other->owner->client->ps.forcePowerLevel[FP_SABER_DEFENSE] * other->owner->client->ps.
						forcePowerLevel[FP_SABER_DEFENSE]) == 0
						|| !InFront(ent->currentOrigin, other->owner->currentOrigin,
							other->owner->client->ps.viewangles, SABER_REFLECT_MISSILE_CONE)))
					//other->owner->s.number == 0 &&
				{
					//Jedi cannot block shots from behind!	//re-trace from here, ignoring the lightsaber
					gi.trace(&tr, tr.endpos, ent->mins, ent->maxs, origin, tr.entityNum, ent->clipmask, G2_RETURNONHIT,
						10);
				}
			}
		}

		VectorCopy(tr.endpos, ent->SHR_currentOrigin);
	}

	// get current angles
	VectorMA(ent->s.apos.trBase, (static_cast<double>(level.time) - ent->s.apos.trTime) * 0.001, ent->s.apos.trDelta, ent->s.apos.trBase);

	//FIXME: Rolling things hitting G2 polys is weird
	///////////////////////////////////////////////////////
	//?	if ( tr.fraction != 1 )
	{
		// did we hit or go near a Ghoul2 model?
		for (auto& i : tr.G2CollisionMap)
		{
			if (i.mEntityNum == -1)
			{
				break;
			}

			CCollisionRecord& coll = i;
			const gentity_t* hitEnt = &g_entities[coll.mEntityNum];

			// process collision records here...
			// make sure we only do this once, not for all the entrance wounds we might generate
			if (coll.mFlags & G2_FRONTFACE/* && !(hitModel)*/ && hitEnt->health)
			{
				if (tr_hit_loc == HL_NONE)
				{
					G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
						gi.G2API_GetSurfaceName(
							&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
							coll.mSurfaceIndex), &tr_hit_loc, coll.mCollisionPosition, nullptr,
						nullptr, ent->methodOfDeath);
				}

				break;
				// NOTE: the way this whole section was working, it would only get inside of this IF once anyway, might as well break out now
			}
		}
	}
	/////////////////////////////////////////////////////////

	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	SHR_LinkEntity(ent);

	if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
	{
		//stuck missiles should check some special stuff
		G_RunStuckMissile(ent);
		return;
	}

	// check think function
	G_RunThink(ent);

	if (ent->s.eType != ET_MISSILE)
	{
		return; // exploded
	}

	if (ent->mass)
	{
		G_MoverTouchPushTriggers(ent, old_org);
	}

	AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED, 75);
	//wakes them up when see a shot passes in front of them
	if (!Q_irand(0, 10))
	{
		//not so often...
		if (ent->splashDamage && ent->splashRadius)
		{
			//I'm an exploder, let people around me know danger is coming
			if (ent->s.weapon == WP_TRIP_MINE)
			{
				//???
			}
			else
			{
				if (ent->s.weapon == WP_ROCKET_LAUNCHER && ent->e_ThinkFunc == thinkF_rocketThink)
				{
					//homing rocket- run like hell!
					AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER_GREAT, 50);
				}
				else
				{
					AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER, 50);
				}
				AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius, AEL_DANGER);
			}
		}
		else
		{
			//makes them run from near misses
			AddSightEvent(ent->owner, ent->currentOrigin, 48, AEL_DANGER, 50);
		}
	}

	if (tr.fraction == 1)
	{
		if (ent->s.weapon == WP_THERMAL && ent->s.pos.trType == TR_INTERPOLATE)
		{
			//a rolling thermal that didn't hit anything
			G_MissileAddAlerts(ent);
		}
		return;
#else
// Where a bolt hit him, as SP's G_RunMissile finds it: the surface of his model. HL_NONE: G_PickPainAnim goes by his box
static int G_BoltHitLocation(gentity_t* target, vec3_t impact_point)
{
	int hit_loc = HL_NONE;

	VectorCopy(impact_point, target->client->ps.lastHitLoc); // (for effects)
	if (target->ghoul2 && target->client->g2LastSurfaceTime == level.time)
	{
		char surface[MAX_QPATH] = { 0 };

		trap->G2API_GetSurfaceName(target->ghoul2, target->client->g2LastSurfaceHit, target->client->g2LastSurfaceModel, surface);
		if (surface[0])
		{
			G_GetHitLocFromSurfName(target, surface, &hit_loc, impact_point, vec3_origin, vec3_origin, MOD_UNKNOWN);
		}
	}
	return hit_loc;
}

/*
================
G_MissileImpact
================
*/

// the noghri stick's dart (from SJE SP's G_SpawnNoghriGasCloud): a cloud of poison gas where it lands
#define NOGHRI_GAS_DAMAGE_TIME	2500
#define NOGHRI_GAS_LIFE			3000

// how often the gas bites: every second time, in missions by the difficulty as SP (one time in 4 / 3 / 2 / always; 2026-12-23)
static qboolean NoghriGasBites(void)
{
	const int skill = g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer;

	return Q_irand(0, G_IsMission() ? 3 - skill : 1) ? qfalse : qtrue;
}

void NoghriGasCloudThink(gentity_t* self)
{
	gentity_t* attacker = self->parent && self->parent->inuse ? self->parent : &g_entities[ENTITYNUM_WORLD];

	self->nextthink = level.time + FRAMETIME;

	if (self->parent && self->parent->inuse)
	{
		AddSightEvent(self->parent, self->r.currentOrigin, 200, AEL_DANGER, 50);
	}

	if (self->fx_time < level.time)
	{
		const vec3_t up = { 0, 0, 1 };

		SHR_PlayEffect("noghri_stick/gas_cloud", self->SHR_currentOrigin, up);
		self->fx_time = level.time + 250;
	}

	if (level.time - self->s.time <= NOGHRI_GAS_DAMAGE_TIME && NoghriGasBites())
	{
		// (as SP: not the one who shot it, 2026-12-26)
		G_RadiusDamage(self->r.currentOrigin, attacker, Q_irand(1, 4), self->splashRadius,
			BG_MissionWeaponsSP() ? attacker : NULL, self, MOD_GAS);
	}

	if (level.time - self->s.time > NOGHRI_GAS_LIFE)
	{
		G_FreeEntity(self);
	}
}

extern void G_LimbBlast(const vec3_t origin, float radius, float strength); // g_combat.c (g_limbPhysics)

// (2026-12-27) After somebody's armour or shield, or a forcefield, has thrown a shot back.
// It goes on from outside his box: in MP it hits him at his skin, inside the box (in SP it stops at the side of the box), and
// from there it hit him again in the next frame, from inside.
// Missions, as SP's G_BounceMissile ("now you can damage the guy you came from"): from now on it is nobody's shot.
static void G_ShotThrownBack(gentity_t* ent, const gentity_t* other)
{
	if (other->s.number < ENTITYNUM_WORLD && !other->r.bmodel)
	{
		vec3_t dir = { 0 };
		float way = 512.0f;

		VectorCopy(ent->s.pos.trDelta, dir);
		VectorNormalize(dir);
		for (int i = 0; i < 3; i++)
		{
			if (dir[i] != 0.0f)
			{
				const float side = dir[i] > 0.0f ? other->r.absmax[i] : other->r.absmin[i];
				const float left = (side - ent->r.currentOrigin[i]) / dir[i];

				if (left < way)
				{
					way = left;
				}
			}
		}

		if (way > 0.0f)
		{
			vec3_t outside = { 0 };
			trace_t tr = { 0 };

			VectorMA(ent->r.currentOrigin, way + 32.0f, dir, outside); // (a bit further: he may run after it)
			trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, outside, other->s.number, ent->clipmask, qfalse, 0, 0);
			VectorCopy(tr.endpos, ent->r.currentOrigin);
			VectorCopy(tr.endpos, ent->s.pos.trBase);
		}
	}

	if (level.gametype == GT_SINGLE_PLAYER && ent->s.weapon != WP_SABER && ent->s.weapon != WP_THERMAL
		&& ent->s.weapon != G2_MODEL_PART)
	{
		ent->r.ownerNum = ENTITYNUM_WORLD;
	}
}

// Missions: a shot thrown back by a shield or a forcefield, as in SP's G_MissileImpact: off the place it hit, with the deflect
// effect. (Nobody notices the shooter by the place where it hit: SP has let him go before it asks for him.)
static void G_MissionBounce(gentity_t* ent, trace_t* trace)
{
	int bounces = ent->bounceCount;
	if (bounces > 0 && !--bounces)
	{
		ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
	}
	G_BounceMissile(ent, trace);
	ent->bounceCount = bounces; // (SP counts a bounce once; G_BounceMissile would count this one again)

	G_MissileBounceEffect(ent, trace->endpos, trace->plane.normal, trace->entityNum == ENTITYNUM_WORLD);
	G_ShotThrownBack(ent, &g_entities[trace->entityNum]);
}

qboolean G_MissileImpact(gentity_t* ent, trace_t* trace)
{
	vec3_t   fwd = { 0 };
	qboolean hit_client = qfalse;
	qboolean is_knocked_saber = qfalse;
	int      missile_dmg = 0;
	gentity_t* other = &g_entities[trace->entityNum];

	// Initial bounce flag (note: mostly overridden by specific logic below)
	qboolean bounce =
		((!other->takedamage && (ent->flags & (FL_BOUNCE | FL_BOUNCE_HALF))) ||
			((trace->surfaceFlags & SURF_FORCEFIELD) || (other->flags & FL_SHIELDED)));

	if (VectorCompare(trace->plane.normal, vec3_origin))
	{
		//model moved into missile in flight probably... (as SP)
		VectorNegate(ent->s.pos.trDelta, trace->plane.normal);
		VectorNormalize(trace->plane.normal);
	}

	//
	// Generic bounce for grenades / bouncing missiles
	//
	if ((!other->takedamage || ent->s.weapon == WP_THERMAL) &&
		(ent->bounceCount > 0 || ent->bounceCount == -5) &&
		(ent->flags & (FL_BOUNCE | FL_BOUNCE_HALF)))
	{
		if (other->takedamage && ent->touch)
		{
			ent->touch(ent, other, trace); // (with SP's numbers a detonator goes off on the one it hits: g_weapon.c ThermalTouch)
		}
		G_BounceMissile(ent, trace);

		if (ent->s.weapon == WP_SABER)
		{
			// Intentionally no event here (commented out in original)
			// G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
		}
		else
		{
			G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
			if (G_BoltShooter(ent))
			{
				G_MissileAddAlerts(ent); // (as SP)
			}
		}

		return qtrue;
	}

	if (G_FourArmSpinTurnsBolt(other, ent))
	{
		AngleVectors(other->client->ps.viewangles, fwd, NULL, NULL);
		g_manual_block_missile(other, ent, fwd);
		G_MissileBounceEffect(ent, ent->r.currentOrigin, fwd, qfalse);
		return qtrue; // (2026-12-26) General Grievous' held spin with four sabers
	}

	//
	// Knocked‑away saber handling
	//
	if (ent->neverFree && ent->s.weapon == WP_SABER && (ent->flags & FL_BOUNCE_HALF))
	{
		// This is a knocked‑away saber
		if ((ent->bounceCount > 0 || ent->bounceCount == -5))
		{
			G_BounceMissile(ent, trace);

			if (ent->bounceCount > 0 && ent->bounceCount < 3)
			{
				G_AddEvent(ent, EV_GRENADE_BOUNCE, 0);
			}

			return qtrue;
		}

		is_knocked_saber = qtrue;
	}

	// Missions (2026-12-10): as SP's G_MissileImpact, every shot without splash bounces off a forcefield surface, with
	// SP's deflect effect - however often it has bounced already. The MP block below lets a shot bounce
	// only while its bounce count lasts (a bolt 8 times) and shows nothing, so the bolts went back unseen from the
	// shields of kejim_post's computer columns (textures/kejim/redfield1, surfaceparm forcefield) and burst at the
	// ninth one. Not the heavy weapons, not the DEMP2 or the noghri stick, as in SP.
	if (level.gametype == GT_SINGLE_PLAYER &&
		(trace->surfaceFlags & SURF_FORCEFIELD) &&
		!ent->splashDamage &&
		!ent->splashRadius &&
		!(ent->dflags & DAMAGE_HEAVY_WEAP_CLASS) &&
		ent->s.weapon != WP_DEMP2 &&
		ent->s.weapon != WP_NOGHRI_STICK)
	{
		G_MissionBounce(ent, trace);
		return qtrue;
	}

	//
	// Forcefield bounce (non‑splash, non‑radius, limited bounces)
	//
	if ((trace->surfaceFlags & SURF_FORCEFIELD) &&
		!ent->splashDamage &&
		!ent->splashRadius &&
		(ent->bounceCount > 0 || ent->bounceCount == -5))
	{
		G_BounceMissile(ent, trace);

		if (ent->bounceCount < 1)
		{
			ent->flags &= ~FL_BOUNCE_SHRAPNEL;
		}

		return qtrue;
	}

	//
	// Duel protection: projectiles cannot affect non‑duel opponents
	//
	if ((other->r.contents & CONTENTS_LIGHTSABER) && !is_knocked_saber)
	{
		const gentity_t* other_owner = G_GetEntitySafe(other->r.ownerNum);

		if (other_owner &&
			other_owner->takedamage &&
			other_owner->client &&
			other_owner->client->ps.duelInProgress &&
			other_owner->client->ps.duelIndex != ent->r.ownerNum)
		{
			goto killProj;
		}
	}
	else if (!is_knocked_saber)
	{
		if (other->takedamage &&
			other->client &&
			other->client->ps.duelInProgress &&
			other->client->ps.duelIndex != ent->r.ownerNum)
		{
			goto killProj;
		}
	}

	//
	// Beskar / Boba special bounce flags
	//
	//only clients: the bounce code below uses other->client
	qboolean beskar =
		(other->client && (other->flags & FL_DINDJARIN) &&
			!ent->splashDamage &&
			!ent->splashRadius &&
			ent->methodOfDeath != MOD_SABER &&
			ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
			ent->methodOfDeath != MOD_ROCKET &&
			ent->methodOfDeath != MOD_ROCKET_SPLASH &&
			ent->methodOfDeath != MOD_CONC_ALT &&
			ent->methodOfDeath != MOD_THERMAL &&
			ent->methodOfDeath != MOD_THERMAL_SPLASH &&
			ent->methodOfDeath != MOD_DEMP2 &&
			ent->methodOfDeath != MOD_DEMP2_ALT &&
			ent->methodOfDeath != MOD_SEEKER &&
			ent->methodOfDeath != MOD_CONC);

	qboolean boba_fett =
		(other->client && (other->flags & FL_BOBAFETT) &&
			!ent->splashDamage &&
			!ent->splashRadius &&
			ent->methodOfDeath != MOD_SABER &&
			ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
			ent->methodOfDeath != MOD_ROCKET &&
			ent->methodOfDeath != MOD_ROCKET_SPLASH &&
			ent->methodOfDeath != MOD_CONC_ALT &&
			ent->methodOfDeath != MOD_THERMAL &&
			ent->methodOfDeath != MOD_THERMAL_SPLASH &&
			ent->methodOfDeath != MOD_DEMP2 &&
			ent->methodOfDeath != MOD_DEMP2_ALT &&
			ent->methodOfDeath != MOD_SEEKER &&
			ent->methodOfDeath != MOD_CONC);

	//
	// Heavy‑weapon missiles: never bounce, no beskar/boba tricks
	//
	if (ent->dflags & DAMAGE_HEAVY_WEAP_CLASS)
	{
		bounce = qfalse;
		beskar = qfalse;
		boba_fett = qfalse;
	}

	const qboolean armour = (beskar || boba_fett) &&
		other->health > 0 &&
		!PM_PainAnim(other->client->ps.torsoAnim) &&
		!BG_InDeathAnim(other->client->ps.torsoAnim) &&
		!PM_InKataAnim(other->client->ps.legsAnim) &&
		!PM_InKataAnim(other->client->ps.torsoAnim) &&
		!PM_InKnockDown(&other->client->ps) &&
		!WP_DoingForcedAnimationForForcePowers(other);

	//
	// Missions (2026-12-27): as SP's G_MissileImpact. Whoever is shielded (Palpatine, an AT-ST, a maglock) throws a shot
	// without splash back off the place it hit, and notices who fired it. Below MP turns it by his view, as if he blocked it
	// with a saber. Not the heavy guns, the DEMP2 and the noghri stick; if his armour turns the shot, that comes first
	//
	if (level.gametype == GT_SINGLE_PLAYER &&
		(other->flags & FL_SHIELDED) &&
		!armour &&
		!ent->splashDamage &&
		!ent->splashRadius &&
		!(ent->dflags & DAMAGE_HEAVY_WEAP_CLASS) &&
		ent->s.weapon != WP_DEMP2 &&
		ent->s.weapon != WP_NOGHRI_STICK &&
		ent->s.weapon != WP_SABER &&
		ent->s.weapon != G2_MODEL_PART &&
		ent->s.weapon != WP_EMPLACED_GUN && // (these guns' shots have no heavy flag in MP)
		ent->s.weapon != WP_TURRET &&
		ent->methodOfDeath != MOD_TURBLAST &&
		ent->methodOfDeath != MOD_VEHICLE &&
		G_BoltShooter(ent))
	{
		if (other->NPC && other->health > 0)
		{
			NPC_PainBy(other, G_BoltShooter(ent), 0, MOD_UNKNOWN);
		}
		G_MissionBounce(ent, trace);
		return qtrue;
	}

	//
	// Targets that only take damage from heavy weapons
	//
	if (other->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
	{
		if (ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_ROCKET &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
			ent->methodOfDeath != MOD_ROCKET_HOMING &&
			ent->methodOfDeath != MOD_THERMAL &&
			ent->methodOfDeath != MOD_THERMAL_SPLASH &&
			ent->methodOfDeath != MOD_TRIP_MINE_SPLASH &&
			ent->methodOfDeath != MOD_TIMED_MINE_SPLASH &&
			ent->methodOfDeath != MOD_DET_PACK_SPLASH &&
			ent->methodOfDeath != MOD_VEHICLE &&
			ent->methodOfDeath != MOD_CONC &&
			ent->methodOfDeath != MOD_CONC_ALT &&
			ent->methodOfDeath != MOD_SABER &&
			ent->methodOfDeath != MOD_TURBLAST &&
			ent->methodOfDeath != MOD_TARGET_LASER)
		{
			if (trace)
			{
				VectorCopy(trace->plane.normal, fwd);
			}
			else
			{
				AngleVectors(other->r.currentAngles, fwd, NULL, NULL);
			}

			g_manual_block_missile(other, ent, fwd);
			G_MissileBounceEffect(ent, ent->r.currentOrigin, fwd, (trace->entityNum == ENTITYNUM_WORLD));
			return qtrue;
		}
	}

	//
	// Shielded targets (non‑heavy, non‑explosive types)
	//
	if ((other->flags & FL_SHIELDED) &&
		!(armour && level.gametype == GT_SINGLE_PLAYER) && // (his armour comes first, as in SP)
		// (2026-12-23) as SP: a DEMP2 shot never bounces, it takes the assassin droid's shield down (in a mission nobody's)
		!(ent->s.weapon == WP_DEMP2 && (level.gametype == GT_SINGLE_PLAYER ||
			(other->client && other->client->NPC_class == CLASS_ASSASSIN_DROID))) &&
		ent->s.weapon != WP_ROCKET_LAUNCHER &&
		ent->s.weapon != WP_THERMAL &&
		ent->s.weapon != WP_TRIP_MINE &&
		ent->s.weapon != WP_DET_PACK &&
		ent->s.weapon != WP_EMPLACED_GUN &&
		ent->methodOfDeath != MOD_REPEATER_ALT &&
		ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
		ent->methodOfDeath != MOD_TURBLAST &&
		ent->methodOfDeath != MOD_VEHICLE &&
		ent->methodOfDeath != MOD_CONC &&
		ent->methodOfDeath != MOD_CONC_ALT &&
		!(ent->dflags & DAMAGE_HEAVY_WEAP_CLASS))
	{
		if (other->client)
		{
			AngleVectors(other->client->ps.viewangles, fwd, NULL, NULL);
		}
		else
		{
			AngleVectors(other->r.currentAngles, fwd, NULL, NULL);
		}

		g_manual_block_missile(other, ent, fwd);
		G_MissileBounceEffect(ent, ent->r.currentOrigin, fwd, (trace->entityNum == ENTITYNUM_WORLD));
		return qtrue;
	}

	//
	// Beskar / Boba Fett bounce handling
	//
	if (armour)
	{
		bounce = qfalse;

		// Handle bounce count
		if (ent->bounceCount)
		{
			if (!--ent->bounceCount)
			{
				ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		if (other->client)
		{
			if (Q_irand(0, 3))
			{// 75% chance to play pain anim
				if (PM_CrouchAnim(other->client->ps.legsAnim))
				{
					vec3_t dir = { 0 };
					VectorSubtract(ent->r.currentOrigin, other->r.currentOrigin, dir);
					VectorNormalize(dir);

					G_Knockdown(other, ent, dir, 50, qtrue);
				}
				else
				{
					G_SetAnim(other, NULL, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					other->client->ps.torsoTimer = 400;
				}
			}
		}

		if (level.gametype != GT_SINGLE_PLAYER && G_BoltShooter(ent)) // (not in SP: see G_MissionBounce)
		{
			G_MissileAddAlerts(ent);
		}

		G_MissileBounceBeskarEffect(ent,
			ent->r.currentOrigin,
			trace->plane.normal,
			(trace->entityNum == ENTITYNUM_WORLD));
		G_ShotThrownBack(ent, other);

		// (2026-12-27) not qfalse: that means "he dodged it" and puts the shot on his other side (G_RunMissile), so it came back
		// into him from behind and hurt him
		return qtrue;
	}

	//
	// Sphere shield bounce (PW_SPHERESHIELDED)
	//
	if (other && other->client && other->client->ps.powerups[PW_SPHERESHIELDED])
	{
		bounce = qfalse;

		if (ent->bounceCount)
		{
			if (!--ent->bounceCount)
			{
				ent->flags &= ~(FL_BOUNCE | FL_BOUNCE_HALF);
			}
		}

		G_BounceMissile(ent, trace);

		G_MissileBounceBeskarEffect(ent,
			ent->r.currentOrigin,
			trace->plane.normal,
			(trace->entityNum == ENTITYNUM_WORLD));
		G_ShotThrownBack(ent, other);

		return qtrue; // (as above)
	}

	//
	// Saber bolt block (primary entry point)
	//
	if (WP_SaberMustBoltBlock(other,
		ent,
		qfalse,
		trace->endpos,
		-1,
		-1) &&
		!WP_DoingForcedAnimationForForcePowers(other))
	{
		// Reset weaponTime if not attacking OR if using force powers
		if (other->client &&
			(!PM_SaberInAttack(other->client->ps.saberMove) ||
				(other->client->pers.cmd.buttons & (BUTTON_FORCEPOWER |
					BUTTON_FORCEGRIP |
					BUTTON_DASH |
					BUTTON_FORCE_LIGHTNING))))
		{
			other->client->ps.weaponTime = 0;
		}

		WP_HandleBoltBlock(ent, other, trace, fwd); // (it sets SEF_DEFLECTED on the blocker: other->owner is no one here)

		return qtrue;
	}

	//
	// Fallback: hit the saber geometry (CONTENTS_LIGHTSABER)
	//
	if ((other->r.contents & CONTENTS_LIGHTSABER) && !is_knocked_saber)
	{
		gentity_t* saber_owner = &g_entities[other->r.ownerNum];

		if (saber_owner->takedamage &&
			saber_owner->client &&
			ent->s.weapon != WP_ROCKET_LAUNCHER &&
			ent->s.weapon != WP_THERMAL &&
			ent->s.weapon != WP_TRIP_MINE &&
			ent->s.weapon != WP_DET_PACK &&
			ent->s.weapon != WP_NOGHRI_STICK && // (as SP)
			ent->methodOfDeath != MOD_REPEATER_ALT &&
			ent->methodOfDeath != MOD_FLECHETTE_ALT_SPLASH &&
			ent->methodOfDeath != MOD_CONC &&
			ent->methodOfDeath != MOD_CONC_ALT)
		{
			// Jedi cannot block shots from behind (as SP; MP reflected any bolt that touched the blade)
			if (saber_owner->client->ps.saberInFlight
				|| InFront(ent->r.currentOrigin, saber_owner->r.currentOrigin, saber_owner->client->ps.viewangles,
					SABER_REFLECT_MISSILE_CONE))
			{
				if (saber_owner->client &&
					(!PM_SaberInAttack(saber_owner->client->ps.saberMove) ||
						(saber_owner->client->pers.cmd.buttons & (BUTTON_FORCEPOWER |
							BUTTON_FORCEGRIP |
							BUTTON_DASH |
							BUTTON_FORCE_LIGHTNING))) &&
					!WP_DoingForcedAnimationForForcePowers(other))
				{
					saber_owner->client->ps.weaponTime = 0;
				}

				WP_HandleBoltBlock(ent, saber_owner, trace, fwd);

				if (saber_owner->client)
				{
					saber_owner->client->ps.saberEventFlags |= SEF_DEFLECTED;
				}

				return qtrue;
			}
		}
		else
		{
			// a shot the saber cannot block: still the deflect effect at the blade, as SP (g_missile.cpp) 2026-12-14
			G_MissileReflectEffect(ent, trace->plane.normal);
		}
	}

	//
	// Missile sticking (trip mines, etc.)
	//
	if (!other->takedamage &&
		(ent->s.eFlags & EF_MISSILE_STICK) &&
		ent->s.weapon != WP_SABER)
	{
		laserTrapStick(ent, trace->endpos, trace->plane.normal);
		G_AddEvent(ent, EV_MISSILE_STICK, 0);
		return qtrue;
	}

	// DH 2026-12-03 (as single player): a shot that lands next to cut-off body parts makes them jump (an explosive one does
	// it with its splash, G_RadiusDamage). Not a saber (DH 2026-12-04): a knocked-away saber that lies on the floor comes
	// here every frame - it blew the parts within 40 units every frame (300) for as long as it lay there.
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		G_LimbBlast(trace->endpos, 40.0f, ent->damage * 10.0f > 350.0f ? 350.0f : ent->damage * 10.0f);
	}
	// The same for the things of the physics world (the team 2026-12-13: they did not react to a hit): a shot knocks
	// the thing it lands on. (An explosive one throws it with its splash, G_ThingBlast.)
	if (ent->damage > 0 && !ent->splashDamage && ent->s.weapon != WP_SABER)
	{
		vec3_t shot_dir = { 0 };
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, shot_dir);
		G_ThingShot(other, trace->endpos, trace->plane.normal, shot_dir, (float)ent->damage);
	}
	//
	// Impact damage (direct hit)
	//
	if (other->takedamage && !is_knocked_saber)
	{
		missile_dmg = ent->damage;

		// Dodge check (player dodge roll)
		if (G_DoDodge(other,
			&g_entities[other->r.ownerNum],
			trace->endpos,
			-1,
			&missile_dmg,
			ent->methodOfDeath))
		{
			return qfalse; // missile continues
		}

		if (missile_dmg)
		{
			vec3_t velocity = { 0 };
			qboolean did_dmg = qfalse;

			gentity_t* ownerEnt = G_GetEntitySafe(ent->r.ownerNum);
			if (ownerEnt && ownerEnt->client && LogAccuracyHit(other, ownerEnt))
			{
				ownerEnt->client->accuracy_hits++;
				hit_client = qtrue;
			}

			EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);

			if (VectorLength(velocity) == 0)
			{
				velocity[2] = 1; // stepped on a grenade
			}

			//
			// Weapon‑specific damage rules
			//
			if (ent->s.weapon == WP_BOWCASTER ||
				ent->s.weapon == WP_FLECHETTE ||
				ent->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (ent->s.weapon == WP_FLECHETTE &&
					(ent->s.eFlags & EF_ALT_FIRING))
				{
					if (ent->think == WP_flechette_alt_blow)
					{
						ent->think(ent);
					}
				}
				else
				{
					G_Damage(other,
						ent,
						&g_entities[ent->r.ownerNum],
						velocity,
						ent->r.currentOrigin,
						missile_dmg,
						DAMAGE_HALF_ABSORB,
						ent->methodOfDeath);
					did_dmg = qtrue;
				}
			}
			else
			{
				gentity_t* owner = G_GetEntitySafe(ent->r.ownerNum);
				float distance = owner ? VectorDistance(owner->r.currentOrigin,
					other->r.currentOrigin) : 999999.0f;

				if (BG_MissionWeaponsSP())
				{
					// Missions with SP's weapon numbers (g_weapon.c WP_MissionPlayerShot): SP has no close range
					// bonus - a shot deals its damage at any distance, a player's and an NPC's alike
					distance = 999999.0f;
				}

				if (distance <= 100.0f)
				{
					G_Damage(other, ent, owner,
						velocity, ent->r.currentOrigin,
						missile_dmg * 2, 0,
						ent->methodOfDeath);
				}
				else if (distance <= 300.0f)
				{
					G_Damage(other, ent, owner,
						velocity, ent->r.currentOrigin,
						missile_dmg * 1.5f, 0,
						ent->methodOfDeath);
				}
				else
				{
					G_Damage(other, ent,
						(owner ? owner : ent),
						velocity, ent->r.currentOrigin,
						missile_dmg, 0,
						ent->methodOfDeath);
				}

				did_dmg = qtrue;
			}

			//
			// Droid electrify feedback
			//
			if (did_dmg && other->client)
			{
				class_t npc_class = other->client->NPC_class;
				bclass_t bot_class = other->client->pers.botclass;

				qboolean is_droid =
					(npc_class == CLASS_SEEKER ||
						npc_class == CLASS_PROBE ||
						npc_class == CLASS_MOUSE ||
						npc_class == CLASS_SBD ||
						npc_class == CLASS_BATTLEDROID ||
						npc_class == CLASS_DROIDEKA ||
						npc_class == CLASS_GONK ||
						npc_class == CLASS_R2D2 ||
						npc_class == CLASS_R5D2 ||
						npc_class == CLASS_MARK1 ||
						npc_class == CLASS_MARK2 ||
						npc_class == CLASS_PROTOCOL ||
						npc_class == CLASS_INTERROGATOR ||
						npc_class == CLASS_ATST ||
						npc_class == CLASS_SENTRY ||
						npc_class == CLASS_OBJECT ||
						npc_class == CLASS_ASSASSIN_DROID ||
						npc_class == CLASS_SABER_DROID);

				qboolean is_bot_droid =
					(bot_class == BCLASS_BATTLEDROID ||
						bot_class == BCLASS_DROIDEKA ||
						bot_class == BCLASS_SBD ||
						bot_class == BCLASS_REMOTE ||
						bot_class == BCLASS_R2D2 ||
						bot_class == BCLASS_R5D2 ||
						bot_class == BCLASS_PROTOCOL);

				if (is_droid || is_bot_droid)
				{
					if (other->client->ps.electrifyTime < level.time + 100)
					{
						other->client->ps.electrifyTime = level.time + Q_irand(1500, 2000);
					}
				}
			}
			//
			// Universal directional pain animation
			//
			if (did_dmg == qtrue &&
				other->client != NULL &&
				beskar == qfalse &&
				boba_fett == qfalse &&
				other->health > 0 &&
				is_knocked_saber == qfalse &&
				other->client->NPC_class != CLASS_VEHICLE && // (no figure: the clip would spoil its own)
				!BG_InDeathAnim(other->client->ps.torsoAnim) &&
				!PM_PainAnim(other->client->ps.torsoAnim) &&
				!PM_InKataAnim(other->client->ps.legsAnim) &&
				!PM_InKataAnim(other->client->ps.torsoAnim) &&
				!PM_InKnockDown(&other->client->ps) &&
				!PM_SaberInMassiveBounce(other->client->ps.torsoAnim) &&
				!WP_DoingForcedAnimationForForcePowers(other))
			{
				//COOLDOWN CHECK
				if (other->client->painCooldownTime > level.time)
				{
					// Still cooling down → skip pain anim
				}
				else
				{
					int pain_anim = -1;

					// 75% chance to play pain animation
					if (Q_irand(0, 3))
					{
						// Crouch = knockdown instead of pain anim
						if (PM_CrouchAnim(other->client->ps.legsAnim))
						{
							vec3_t dir = { 0 };
							VectorSubtract(ent->r.currentOrigin, other->r.currentOrigin, dir);
							VectorNormalize(dir);

							G_Knockdown(other, ent, dir, 50, qtrue);
						}
						else
						{
							vec3_t impact_point = { 0 };

							if (trace != NULL)
							{
								VectorCopy(trace->endpos, impact_point);
							}
							else
							{
								VectorCopy(ent->r.currentOrigin, impact_point);
							}

							const int hit_loc = G_BoltHitLocation(other, impact_point);

							pain_anim = G_PickPainAnim(other, impact_point, hit_loc);

							int parts = SETANIM_BOTH;
							if (PM_CrouchAnim(other->client->ps.legsAnim) ||
								PM_InCartwheel(other->client->ps.legsAnim))
							{
								parts = SETANIM_LEGS;
							}
							if (pain_anim >= 0) // (-1: none for this hit)
							{
								G_SetAnim(other, NULL, parts, pain_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
							}
							other->client->ps.torsoTimer = 400; // (as SP: also without a clip)
						}
						other->client->painCooldownTime = level.time + 2000;// 2 second cooldown on pain anims
					}
				}
			}
		}

		//
		// DEMP2 special effects (vehicles, cloak)
		//
		if (ent->s.weapon == WP_DEMP2)
		{
			if (other->client &&
				other->client->NPC_class == CLASS_VEHICLE)
			{
				if (other->m_pVehicle &&
					other->m_pVehicle->m_pVehicleInfo &&
					(other->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
						(other->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
							ent->classname &&
							Q_stricmp("vehicle_proj", ent->classname) == 0)) &&
					!FighterIsLanded(other->m_pVehicle, &other->client->ps) &&
					!(other->spawnflags & 2))
				{
					if (other->client->ps.electrifyTime > level.time)
					{
						other->client->ps.electrifyTime += Q_irand(200, 500);

						if (other->client->ps.electrifyTime >
							level.time + 4000)
						{
							other->client->ps.electrifyTime =
								level.time + 4000;
						}
					}
					else
					{
						other->client->ps.electrifyTime =
							level.time + Q_irand(200, 500);
					}
				}
			}
			else if (other->client &&
				other->client->ps.powerups[PW_CLOAKED])
			{
				jedi_decloak(other);

				if (ent->methodOfDeath == MOD_DEMP2_ALT)
				{
					other->client->cloakToggleTime = Q3_INFINITE;
				}
				else
				{
					other->client->cloakToggleTime =
						level.time + Q_irand(3000, 10000);
				}
			}
		}
	}
killProj:

	//
	// Grapple / Hook projectile
	//
	if (ent->classname && strcmp(ent->classname, "hook") == 0) // SJE: classname is NULL-checked above
	{
		vec3_t v = { 0 };
		gentity_t* nent = G_Spawn();

		if (other->takedamage || other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffectID(G_EffectIndex("blaster/flesh_impact"),
				trace->endpos, trace->plane.normal);

			if (other->takedamage && other->client)
			{
				vec3_t dummy = { 0 };
				G_Damage(other, ent, ent,
					dummy, ent->r.currentOrigin,
					TASER_DAMAGE,
					DAMAGE_NO_KNOCKBACK,
					MOD_CRUSH);

				// the hook yanks him off his feet towards the grappler, as force pull does (MD team, as SP)
				if (other->health > 0 && ent->parent && ent->parent->client && other != ent->parent
					&& BG_KnockDownable(&other->client->ps))
				{
					vec3_t pull_dir = { 0 };
					VectorSubtract(ent->parent->r.currentOrigin, other->r.currentOrigin, pull_dir);
					pull_dir[2] = 0;
					VectorNormalize(pull_dir);

					G_Knockdown(other, ent->parent, pull_dir, 300, qtrue);

					if (PM_InKnockDown(&other->client->ps))
					{
						// dragged about 5 feet (~60 units) towards the grappler: no ground friction while pm_time runs
						VectorScale(pull_dir, 240.0f, other->client->ps.velocity);
						other->client->ps.velocity[2] = 100.0f;
						other->client->ps.pm_time = 250;
						other->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
				}
			}

			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			// Center of the target
			v[0] = other->r.currentOrigin[0] + (other->r.mins[0] + other->r.maxs[0]) * 0.5f;
			v[1] = other->r.currentOrigin[1] + (other->r.mins[1] + other->r.maxs[1]) * 0.5f;
			v[2] = other->r.currentOrigin[2] + (other->r.mins[2] + other->r.maxs[2]) * 0.5f;

			SnapVectorTowards(v, ent->s.pos.trBase);
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffectID(G_EffectIndex("impacts/droid_impact1"),
				trace->endpos, trace->plane.normal);
			ent->enemy = NULL;
		}

		SnapVectorTowards(v, ent->s.pos.trBase);

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GRAPPLE;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		ent->think = Weapon_HookThink;
		ent->nextthink = level.time + FRAMETIME;

		if (!other->takedamage)
		{
			ent->parent->client->ps.pm_flags |= PMF_GRAPPLE_PULL;
			VectorCopy(ent->r.currentOrigin,
				ent->parent->client->ps.lastHitLoc);
		}

		trap->LinkEntity((sharedEntity_t*)ent);
		trap->LinkEntity((sharedEntity_t*)nent);

		return qfalse;
	}

	//
	// Stun projectile
	//
	if (ent->classname && strcmp(ent->classname, "stun") == 0)
	{
		vec3_t v = { 0 };
		gentity_t* nent = G_Spawn();

		if (other->takedamage || other->client || other->s.eType == ET_MOVER)
		{
			G_PlayEffectID(G_EffectIndex("stunBaton/flesh_impact"),
				trace->endpos, trace->plane.normal);

			nent->s.otherentityNum2 = other->s.number;
			ent->enemy = other;

			if (other->takedamage && other->client)
			{
				const qboolean as_sp = BG_MissionWeaponsSP(); // in missions as SP: half as much, sooner, sparks for longer

				other->client->stunDamage = as_sp ? 20 : 40;
				other->client->stunTime = level.time + (as_sp ? 500 : 1000);

				if (other->client->ps.electrifyTime < level.time + 100)
				{
					other->client->ps.electrifyTime = level.time + (as_sp ? 6000 : 4000);
				}

				vec3_t dummy = { 0 };
				g_disintegratingHit = other->s.number; // (a mission doesn't put him down: below he is gone)
				G_Damage(other, ent, ent,
					dummy, ent->r.currentOrigin,
					TASER_DAMAGE,
					DAMAGE_NO_KNOCKBACK,
					MOD_STUN_BATON);
				g_disintegratingHit = ENTITYNUM_NONE;

				if (other->client->ps.stats[STAT_HEALTH] <= 0)
				{
					VectorClear(other->client->ps.lastHitLoc);
					VectorClear(other->client->ps.velocity);

					other->client->ps.eFlags |= EF_DISINTEGRATION;
					other->r.contents = 0;

					other->think = G_FreeEntity;
					other->nextthink = level.time;
				}
				else
				{
					G_KnockOver(other, nent, v, 25, qtrue);
				}
			}
		}
		else
		{
			VectorCopy(trace->endpos, v);
			G_PlayEffectID(G_EffectIndex("impacts/droid_impact1"),
				trace->endpos, trace->plane.normal);
			ent->enemy = NULL;
		}

		nent->freeAfterEvent = qtrue;
		nent->s.eType = ET_GENERAL;
		ent->s.eType = ET_GENERAL;

		G_SetOrigin(ent, v);
		G_SetOrigin(nent, v);

		trap->LinkEntity((sharedEntity_t*)ent);
		trap->LinkEntity((sharedEntity_t*)nent);

		return qfalse;
	}

	//
	// Impact events (hit, metal, miss)
	//
	if (other->takedamage && other->client && !is_knocked_saber)
	{
		G_AddEvent(ent, EV_MISSILE_HIT, DirToByte(trace->plane.normal));
		ent->s.otherEntityNum = other->s.number;
	}
	else if (trace->surfaceFlags & SURF_METALSTEPS)
	{
		G_AddEvent(ent, EV_MISSILE_MISS_METAL, DirToByte(trace->plane.normal));
	}
	else if (ent->s.weapon != G2_MODEL_PART && !is_knocked_saber)
	{
		G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(trace->plane.normal));
	}

	//
	// Convert missile to impact entity
	//
	if (!is_knocked_saber)
	{
		gentity_t* shooter = G_BoltShooter(ent);

		if (shooter && ent->s.weapon != G2_MODEL_PART)
		{
			// as SP (G_MissileImpacted): those near it hear it land, those who see the place know who shot (2026-12-24)
			AddSoundEvent(shooter, trace->endpos, 256, AEL_SUSPICIOUS, qfalse, qtrue);
			AddSightEvent(shooter, trace->endpos, 512, AEL_DISCOVERED, 75);
		}
		ent->freeAfterEvent = qtrue;
		ent->s.eType = ET_GENERAL;
	}

	SnapVectorTowards(trace->endpos, ent->s.pos.trBase);
	G_SetOrigin(ent, trace->endpos);

	ent->takedamage = qfalse;

	//
	// Splash damage
	//
	if (ent->splashDamage)
	{
		// not a map explosion: its impact event above blows the cloth
		g_clothBlastByCgame = ent->s.weapon != G2_MODEL_PART && !is_knocked_saber ? G_ClothBlastByCgame(ent) : qfalse;
		const qboolean splashHit = G_RadiusDamage(trace->endpos,
			ent->parent,
			ent->splashDamage,
			ent->splashRadius,
			other,
			ent,
			ent->splashMethodOfDeath);
		g_clothBlastByCgame = qfalse;
		// The blast leaves out what the shot itself hit, that one has had its damage. If it is a thing (a box that was pushed
		// before), it is thrown all the same, as the boxes that still are a part of the map (2026-12-27)
		if (ent->splashMethodOfDeath != MOD_GAS)
		{
			G_ThingBlast(other, trace->endpos, (float)ent->splashDamage);
		}
		if (splashHit)
		{
			gentity_t* splashOwner = G_GetEntitySafe(ent->r.ownerNum);
			if (!hit_client && splashOwner && splashOwner->client)
			{
				splashOwner->client->accuracy_hits++;
			}
		}
	}

	if (ent->s.weapon == WP_NOGHRI_STICK && !is_knocked_saber)
	{
		// as SP: the noghri stick's dart leaves a cloud of poison gas
		G_SpawnNoghriGasCloud(ent, trace->endpos);
	}

	//
	// G2 model parts free themselves
	//
	if (ent->s.weapon == G2_MODEL_PART)
	{
		ent->freeAfterEvent = qfalse;
	}

	trap->LinkEntity((sharedEntity_t*)ent);

	return qtrue;
}

// What the others notice of a shot on its way, as SP's G_RunMissile (2026-12-24): it wakes those it passes in front of; they
// run from a near miss and from a rocket or a grenade that comes near them. MP had none of it, a guard only heard the gun
// itself. (A thrown saber: G_CheckSpecialPersistentEvents)
extern void rocketThink(gentity_t* ent);
static void G_MissileFlightAlerts(gentity_t* ent)
{
	gentity_t* shooter = G_BoltShooter(ent);

	if (!shooter || ent->s.eType != ET_MISSILE || ent->s.weapon == G2_MODEL_PART || ent->s.weapon == WP_SABER)
	{
		return;
	}

	AddSightEvent(shooter, ent->r.currentOrigin, 512, AEL_DISCOVERED, 75);
	if (Q_irand(0, 10))
	{
		return; //not so often...
	}
	if (ent->splashDamage && ent->splashRadius)
	{
		if (ent->s.weapon == WP_TRIP_MINE)
		{
			return;
		}
		//I'm an exploder, let people around me know danger is coming (homing rocket- run like hell!)
		AddSightEvent(shooter, ent->r.currentOrigin, ent->splashRadius,
			ent->s.weapon == WP_ROCKET_LAUNCHER && SHR_IS_THINK(ent, rocketThink) ? AEL_DANGER_GREAT : AEL_DANGER, 50);
		AddSoundEvent(shooter, ent->r.currentOrigin, ent->splashRadius, AEL_DANGER, qfalse, qfalse);
	}
	else
	{
		//makes them run from near misses
		AddSightEvent(shooter, ent->r.currentOrigin, 48, AEL_DANGER, 50);
	}
}

/*
================
G_RunMissile
================
*/
extern int g_real_trace(
	gentity_t* attacker,
	trace_t* tr,
	vec3_t start,
	vec3_t mins,
	vec3_t maxs,
	vec3_t end,
	const int pass_entity_num,
	const int contentmask,
	const int rSaberNum,
	const int rBladeNum
);

void G_RunMissile(gentity_t* ent)
{
	if (SHR_IS_THINK(ent, wp_stasis_missile_blow))
	{
		// held by Force Stasis (G_StasisMissile): it neither moves nor hits anything, its think does it all
		G_RunThink(ent);
		return;
	}

	vec3_t origin = { 0 }, ground_spot = { 0 };
	trace_t tr = { 0 };
	int passent = 0;
	qboolean is_knocked_saber = qfalse;

	if (ent->neverFree && ent->s.weapon == WP_SABER && ent->flags & FL_BOUNCE_HALF)
	{
		is_knocked_saber = qtrue;
		if (!(ent->s.eFlags & EF_MISSILE_STICK))
		{
			//only go into gravity mode if we're not stuck to something
			ent->s.pos.trType = TR_GRAVITY;
		}
	}

	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);

	// if this missile bounced off an invulnerability sphere
	if (ent->targetEnt)
	{
		passent = ent->targetEnt->s.number;
	}
	else
	{
		// ignore interactions with the missile owner
		if (ent->r.svFlags & SVF_OWNERNOTSHARED
			&& ent->s.eFlags & EF_JETPACK_ACTIVE)
		{
			//A vehicle missile that should be solid to its owner
			//I don't care about hitting my owner
			passent = ent->s.number;
		}
		else
		{
			passent = ent->r.ownerNum;
		}
	}

	// trace a line from the previous position to the current position
	g_real_trace(ent, &tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, passent, ent->clipmask, -1, -1);

	if (tr.entityNum == ENTITYNUM_NONE && tr.fraction == 1.0f)
	{
		// (2026-12-23) nothing hit, but the trace ends at the box of a body whose model it missed: the bolt is past it. It
		// stayed there for the rest of its flight, so a push or a block looked for it in the wrong place.
		VectorCopy(origin, tr.endpos);
	}

	if (tr.startsolid || tr.allsolid)
	{
		// make sure the tr.entityNum is set to the entity we're stuck in
	}
	else
	{
		VectorCopy(tr.endpos, ent->SHR_currentOrigin);
	}

	if (ent->passThroughNum && tr.entityNum == ent->passThroughNum - 1)
	{
		VectorCopy(origin, ent->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)ent);
		goto passthrough;
	}

	SHR_LinkEntity(ent);
	G_MissileFlightAlerts(ent);

	if (ent->s.weapon == G2_MODEL_PART && !ent->bounceCount)
	{
		vec3_t lower_org = { 0 };
		trace_t tr_g = { 0 };

		VectorCopy(ent->r.currentOrigin, lower_org);
		lower_org[2] -= 1;
		trap->Trace(&tr_g, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, lower_org, passent, ent->clipmask, qfalse, 0,
			0);

		VectorCopy(tr_g.endpos, ground_spot);

		if (!tr_g.startsolid && !tr_g.allsolid && tr_g.entityNum == ENTITYNUM_WORLD)
		{
			ent->s.groundEntityNum = tr_g.entityNum;
		}
		else
		{
			ent->s.groundEntityNum = ENTITYNUM_NONE;
		}
#endif
	}

	if (tr.fraction != 1)
	{
		// never explode or bounce on sky
		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			// If grapple, reset owner
			if (ent->parent && ent->parent->client && ent->parent->client->hook == ent)
			{
				ent->parent->client->hook = NULL;
				ent->parent->client->hookhasbeenfired = qfalse;
				ent->parent->client->fireHeld = qfalse;
			}
			else if (ent->parent && ent->parent->client && ent->parent->client->stun == ent)
			{
				ent->parent->client->stun = NULL;
				ent->parent->client->stunhasbeenfired = qfalse;
				ent->parent->client->stunHeld = qfalse;
			}
#ifdef SP_GAME
			else
			{
				G_FreeEntity(ent);
				return;
			}
		}
	}

	if (g_SerenityJediEngineMode->integer)
	{
		G_MissileImpact_MD(ent, &tr, tr_hit_loc); //Controlled by the player
	}
	else
	{
		G_MissileImpactJKA(ent, &tr, tr_hit_loc);
	}
}
#else
			else if (ent->s.weapon == WP_SABER && ent->isSaberEntity || is_knocked_saber)
			{
				G_RunThink(ent);
				return;
			}
			else if (ent->s.weapon != G2_MODEL_PART)
			{
				G_FreeEntity(ent);
				return;
			}
		}

		if (ent->s.weapon > WP_NONE && ent->s.weapon < WP_NUM_WEAPONS &&
			(tr.entityNum < MAX_CLIENTS || g_entities[tr.entityNum].s.eType == ET_NPC))
		{
			//player or NPC, try making a mark on him
			//copy current pos to s.origin, and current projected to origin2
			VectorCopy(ent->r.currentOrigin, ent->s.origin);
			EvaluateTrajectory(&ent->s.pos, level.time, ent->s.origin2);

			if (VectorCompare(ent->s.origin, ent->s.origin2))
			{
				ent->s.origin2[2] += 2.0f; //whatever, at least it won't mess up.
			}
		}

		if (!G_MissileImpact(ent, &tr))
		{
			//target dodged the damage.
			VectorCopy(origin, ent->r.currentOrigin);
			trap->LinkEntity((sharedEntity_t*)ent);
			return;
		}

		if (tr.entityNum == ent->s.otherEntityNum)
		{
			//if the impact event other and the trace ent match then it's ok to do the g2 mark
			ent->s.trickedentindex = 1;
		}

		if (ent->s.eType != ET_MISSILE && ent->s.weapon != G2_MODEL_PART)
		{
			return; // exploded
		}
	}

passthrough:
	if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
	{
		//stuck missiles should check some special stuff
		G_RunStuckMissile(ent);
		return;
	}

	if (ent->s.weapon == G2_MODEL_PART)
	{
		if (ent->s.groundEntityNum == ENTITYNUM_WORLD)
		{
			ent->s.pos.trType = TR_LINEAR;
			VectorClear(ent->s.pos.trDelta);
			ent->s.pos.trTime = level.time;

			VectorCopy(ground_spot, ent->s.pos.trBase);
			VectorCopy(ground_spot, ent->r.currentOrigin);

			if (ent->s.apos.trType != TR_STATIONARY)
			{
				ent->s.apos.trType = TR_STATIONARY;
				ent->s.apos.trTime = level.time;

				ent->s.apos.trBase[ROLL] = 0;
				ent->s.apos.trBase[PITCH] = 0;
			}
		}
	}

	// check think function after bouncing
	G_RunThink(ent);
}
#endif

// ================================================================
//  SAFE HELPERS (SP-SAFE, NULL-PROOF)
// ================================================================

// Returns qtrue only if entity and its client are valid
static qboolean G_HasClient(const gentity_t* ent)
{
	return (ent && ent->client) ? qtrue : qfalse;
}

// Safe access to defense level (fallback = FORCE_LEVEL_1)
static int G_GetDefenseLevel(const gentity_t* ent)
{
	if (!G_HasClient(ent))
	{
		return FORCE_LEVEL_1;
	}
	return ent->client->ps.SHR_forcePowerLevel[FP_SABER_DEFENSE];
}

// Safe access to blockPoints (fallback = 0)
static int G_GetBlockPoints(const gentity_t* ent)
{
	if (!G_HasClient(ent))
	{
		return 0;
	}
	return ent->client->ps.SHR_blockPoints;
}

// Adds wildness to a direction vector
static void G_AddWildness(vec3_t dir, float amount)
{
	for (int i = 0; i < 3; i++)
	{
		dir[i] += Q_flrand(-amount, amount);
	}
}

#ifdef SP_GAME
// ================================================================
//  MAIN FUNCTION (CLEANED, MODERNIZED, NULL-SAFE)
// ================================================================
static void wp_handle_bolt_block_sje_blockpoints(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// ------------------------------------------------------------
	//  SAFETY GUARDS
	// ------------------------------------------------------------
	if (!ent || !missile)
	{
		return;
	}

	gentity_t* blocker = ent->owner ? ent->owner : ent;

	if (!G_HasClient(blocker))
	{
		// Fallback: simple reflection using current direction
		vec3_t bounce_dir = {};
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorNormalize(bounce_dir);

		const float speed = VectorLength(missile->s.pos.trDelta);
		VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

		missile->s.pos.trTime = level.time - 10;
		VectorCopy(missile->currentOrigin, missile->s.pos.trBase);
		return;
	}

	// ------------------------------------------------------------
	//  INITIAL SETUP
	// ------------------------------------------------------------
	vec3_t bounce_dir = {};
	VectorClear(bounce_dir); // Prevent uninitialized use

	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;

	const int punish = BLOCKPOINTS_TWELVE;

	const qboolean manual_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	const qboolean manual_proj_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	const qboolean npc_is_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse;

	const qboolean accurate_missile_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0) ? qtrue : qfalse;

	float slop_factor = (FATIGUE_AUTOBOLTBLOCK - 6) * ((float)FORCE_LEVEL_3 - G_GetDefenseLevel(blocker)) / FORCE_LEVEL_3;

	// a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too.
	const qboolean keep_swing = (PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (!manual_blocking && G_BoltBlockerIsPlayer(blocker) // not while holding block: block + attack is the
			// bolt block mode, it plays the block poses (SP keeps the buttons in usercmd: pers.cmd is never filled)
			&& blocker->client->usercmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;
	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// Aim forward from blocker
	AngleVectors(blocker->client->ps.viewangles, forward, NULL, NULL);

	// ------------------------------------------------------------
	//  DETERMINE REFLECTION MODE
	// ------------------------------------------------------------
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (manual_blocking && manual_proj_blocking)
	{
		bolt_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (in_joystick->integer && accurate_missile_blocking)
	{
		if (level.time - blocker->client->ps.ManualblockStartTime < 1500)
		{
			saber_block_reflection = qfalse;
			bolt_block_reflection = qtrue;
		}
		else
		{
			saber_block_reflection = qtrue;
			bolt_block_reflection = qfalse;
		}
		npc_reflection = qfalse;
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	// Saber must be in-hand and defense >= 1
	if (blocker->client->ps.saberInFlight ||
		G_GetDefenseLevel(blocker) < FORCE_LEVEL_1)
	{
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
	}

	// ============================================================
	//  SABER BLOCK → CROSSHAIR REFLECTION
	// ============================================================
	if (saber_block_reflection && !npc_reflection)
	{
		vec3_t angs = {};

		if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
		{
			// Good block
			vectoangles(forward, angs);
			AngleVectors(angs, forward, NULL, NULL);
		}
		else if (blocker->client->usercmd.forwardmove > 0 /* (">= 0" counted standing still) */ || (G_GetBlockPoints(blocker) < BLOCKPOINTS_HALF)) // walking or <65
		{
			// Bad block
			if ((G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE))
			{
				slop_factor += Q_irand(3, 5);
			}
			else
			{
				slop_factor += Q_flrand(1.5f, 3.0f);
			}

			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, NULL, NULL);
		}
		else
		{
			// Average block after 6 seconds of blocking
			slop_factor += Q_flrand(0.5f, 1.5f);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, NULL, NULL);
		}

		VectorCopy(forward, bounce_dir);
#else
//=============================================================================

// The blocker's pose for a bolt block, as SP: under 15 block points the fatigued reaction, under 25 the bounce, else the
// block pose (to the crosshair the saber block poses, to an enemy the bolt block poses). 2026-12-14
static void WP_BoltBlockPose(gentity_t* blocker, gentity_t* bolt, const qboolean keep_swing,
	const qboolean to_crosshair)
{
#endif

		// Block animation logic
		if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
		{
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
			{
				WP_BoltBlockVictimFatigued(blocker);
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.saberBounceMove = LS_NONE; // (SP; saberMove threw the move away mid anim)
			}
#ifdef SP_GAME
			else
			{
				if (!keep_swing)
				{
					WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
				}
			}
		}
		else
		{
			if (!keep_swing)
			{
				WP_SaberBlockBolt_AMD(blocker, missile->currentOrigin, qfalse);
			}
		}

		// Block point cost
		int cost = (in_joystick->integer && accurate_missile_blocking) ? 2 : WP_SaberBlockCost(blocker, missile, missile->currentOrigin);
#else
		else if (!keep_swing)
		{
			WP_SaberBounceDirection(blocker, bolt->r.currentOrigin, qfalse);
		}
	}
	else if (!keep_swing)
	{
		if (to_crosshair)
		{
			WP_SaberBlockBolt_AMD(blocker, bolt->r.currentOrigin, qfalse); // saber block poses
		}
		else
		{
			WP_SaberBlockBolt_MD(blocker, bolt->r.currentOrigin, qfalse); // bolt block / NPC poses
		}
	}
}

// What a bolt block costs, as SP: the check and the drain both use the class cost; not enough left: all gone
static void WP_BoltBlockPay(gentity_t* blocker, int cost)
{
#endif

		// the check and the drain both use the class cost (the check used the raw cost)
		cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
		if (G_GetBlockPoints(blocker) < cost)
		{
			blocker->client->ps.SHR_blockPoints = 0;
		}
		else
		{
			WP_BlockPointsDrain(blocker, cost);
#ifdef SP_GAME
		}

		reflected = qtrue;
	}

	// ============================================================
	//  PROJECTILE BLOCK → AIM AT ENEMY
	// ============================================================
	else if (bolt_block_reflection && !npc_reflection)
	{
		gentity_t* attacker = G_BoltBlockTarget(blocker, missile);

		if (attacker)
		{
			G_BoltBlockAimAt(attacker, missile, bounce_dir);

			// Wildness based on saber state
			if (!PM_SaberInIdle(blocker->client->ps.saberMove) || (G_GetBlockPoints(blocker) < BLOCKPOINTS_HALF))
			{
				float amt = (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE) ? 0.3f : 0.1f;

				G_AddWildness(bounce_dir, amt);
			}

			VectorNormalize(bounce_dir);

			// Block animation
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
				{
					WP_BoltBlockVictimFatigued(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}
			}

			// Block point cost
			int cost = WP_SaberBlockCost(blocker, missile, missile->currentOrigin) * 2;

			// the check and the drain both use the class cost (the check used the raw cost)
			cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
			if (G_GetBlockPoints(blocker) < cost)
			{
				blocker->client->ps.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, cost);
			}

			reflected = qtrue;
		}
	}

	// ============================================================
	//  NPC REFLECTION → AIM AT ENEMY
	// ============================================================
	else if (npc_reflection && !saber_block_reflection && !bolt_block_reflection)
	{
		gentity_t* enemy = G_BoltBlockTarget(blocker, missile);

		if (enemy)
		{
			G_BoltBlockAimAt(enemy, missile, bounce_dir);

			// Wildness
			if (!PM_SaberInParry(blocker->client->ps.saberMove) &&
				!PM_SaberInReflect(blocker->client->ps.saberMove) &&
				!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				float amt =
					(PM_SaberInAttack(blocker->client->ps.saberMove) ||
						PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
						PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
					? 0.2f
					: 0.1f;

				G_AddWildness(bounce_dir, amt);
			}

			VectorNormalize(bounce_dir);

			// Block animation
			if (G_GetBlockPoints(blocker) < BLOCKPOINTS_TWENTYFIVE)
			{
				if (G_GetBlockPoints(blocker) < BLOCKPOINTS_FIFTEEN)
				{
					WP_BoltBlockVictimFatigued(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}
			}

			// Block point cost
			int cost = (in_joystick->integer && accurate_missile_blocking) ? 2 : WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

			// the check and the drain both use the class cost (the check used the raw cost)
			cost = WP_ClassBlockPointCost(blocker, cost, qtrue);
			if (G_GetBlockPoints(blocker) < cost)
			{
				blocker->client->ps.blockPoints = 0;
			}
			else
			{
				WP_BlockPointsDrain(blocker, cost);
			}

			reflected = qtrue;
		}
	}

	// ============================================================
	//  GENERIC REFLECTION (NO SPECIAL MODE)
	// ============================================================
	if (!reflected)
	{
		if (blocker->s.clientNum >= MAX_CLIENTS)
		{
			if (missile->owner && missile->s.weapon != WP_SABER)
			{
				VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);
			}
			else
			{
				vec3_t missile_dir = {};
				VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);

				VectorCopy(missile->s.pos.trDelta, bounce_dir);
				VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
				VectorNormalize(bounce_dir);
			}
		}
		else
		{
			vec3_t deflect_dir = {}, missile_dir = {};
			G_BoltBlockUpdateCrosshair(blocker);
			VectorSubtract(g_crosshairWorldCoord, missile->currentOrigin, deflect_dir);

			VectorCopy(missile->s.pos.trDelta, missile_dir);
			VectorNormalize(missile_dir);
			VectorNormalize(deflect_dir);

			float force_factor = 0.0f;
			switch (G_GetDefenseLevel(blocker))
			{
			case FORCE_LEVEL_0: // (saber defense 0 fell to default: the best aim)
			case FORCE_LEVEL_1: force_factor = 2.0f; break;
			case FORCE_LEVEL_2: force_factor = 3.0f; break;
			default:            force_factor = 10.0f; break;
			}

			VectorMA(missile_dir, force_factor, deflect_dir, bounce_dir);
			VectorNormalize(bounce_dir);
		}

		// Saber wildness
		if (blocker->s.weapon == WP_SABER)
		{
			if (blocker->client->ps.saberInFlight)
			{
				G_AddWildness(bounce_dir, 0.8f);
			}
			else
			{
				G_AddWildness(bounce_dir, 0.4f); // (the same at every saber defense level: two branches set 0.4)
			}

			if (!PM_SaberInParry(blocker->client->ps.saberMove) &&
				!PM_SaberInReflect(blocker->client->ps.saberMove) &&
				!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				float amt =
					(PM_SaberInAttack(blocker->client->ps.saberMove) ||
						PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
						PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
					? 0.4f
					: 0.3f; // wilder in an attack, as everywhere else (this was the other way round)

				G_AddWildness(bounce_dir, amt);
			}
		}
		else
		{
			G_AddWildness(bounce_dir, 0.4f);
		}

		WP_BlockPointsDrain(blocker, WP_ClassBlockPointCost(blocker, punish, qtrue));
		wp_bolt_block_victim_reflected(blocker);

		blocker->client->ps.saberBlocked = BLOCKED_NONE;
		blocker->client->ps.saberBounceMove = LS_NONE;
	}

	// ============================================================
	//  FINALIZE REFLECTION
	// ============================================================
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif

	missile->s.pos.trTime = level.time - 10;
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);

	if (missile->s.weapon != WP_SABER)
	{
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = blocker;
	}

	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->e_ThinkFunc = thinkF_NULL;
	}
}
// Handles missile reflection when using FORCE POINTS (MD mode logic)
static void wp_handle_bolt_block_sje_forcepoints(gentity_t* ent, gentity_t* missile, vec3_t forward)
{
	// -----------------------------------------------------------------
	// SAFETY GUARDS
	// -----------------------------------------------------------------
	if (!ent || !missile)
	{
		return;
	}

	gentity_t* blocker = ent->owner ? ent->owner : ent;

	// If we somehow don't have a valid client, fall back to a simple reflect
	if (!blocker || !blocker->client)
	{
		vec3_t bounce_dir = {};
		const float speed = VectorNormalize(missile->s.pos.trDelta);

		// Just keep current direction
		VectorCopy(missile->s.pos.trDelta, bounce_dir);
		VectorNormalize(bounce_dir);
		VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

		missile->s.pos.trTime = level.time - 10;
		VectorCopy(missile->currentOrigin, missile->s.pos.trBase);
		return;
	}

	// -----------------------------------------------------------------
	// INITIAL SETUP
	// -----------------------------------------------------------------
	vec3_t bounce_dir = {};
	int i = 0;
	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;

	constexpr int punish = BLOCKPOINTS_TWELVE;

	const qboolean manual_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	const qboolean manual_proj_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	const qboolean npc_is_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse;

	const qboolean accurate_missile_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0) ? qtrue : qfalse;

	float slop_factor = (FATIGUE_AUTOBOLTBLOCK - 6) * (static_cast<float>(FORCE_LEVEL_3) - blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE]) / FORCE_LEVEL_3;

	// a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too.
	const qboolean keep_swing = (PM_SaberInAttack(blocker->client->ps.saberMove)
		|| PM_SaberInTransitionAny(blocker->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim)
		|| (!manual_blocking && G_BoltBlockerIsPlayer(blocker) // not while holding block: block + attack is the
			// bolt block mode, it plays the block poses (SP keeps the buttons in usercmd: pers.cmd is never filled)
			&& blocker->client->usercmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;

	// Save original speed
	const float speed = VectorNormalize(missile->s.pos.trDelta);

	// Aim from blocker view
	AngleVectors(blocker->client->ps.viewangles, forward, nullptr, nullptr);

	// -----------------------------------------------------------------
	// DETERMINE REFLECTION MODE
	// -----------------------------------------------------------------
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (manual_blocking && manual_proj_blocking)
	{
		bolt_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (in_joystick->integer && accurate_missile_blocking)
	{
		if (level.time - blocker->client->ps.ManualblockStartTime < 1500)
		{
			saber_block_reflection = qfalse;
			bolt_block_reflection = qtrue;
		}
		else
		{
			saber_block_reflection = qtrue;
			bolt_block_reflection = qfalse;
		}
		npc_reflection = qfalse;
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	// Need saber in-hand for perfect reflection
	if (blocker->client->ps.saberInFlight)
	{
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
	}

	// Need at least level 1 defense
	if (blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
	{
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
	}

	// -----------------------------------------------------------------
	// SABER BLOCK → CROSSHAIR REFLECTION
	// -----------------------------------------------------------------
	if (saber_block_reflection && !npc_reflection)
	{
		vec3_t angs = {};

		if (level.time - blocker->client->ps.ManualblockStartTime < 3000)
		{
			// Good block
			vectoangles(forward, angs);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else if (blocker->client->usercmd.forwardmove > 0 /* (">= 0" counted standing still) */)
		{
			// Bad block
			slop_factor += Q_irand(1, 5);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, nullptr, nullptr);
		}
		else
		{
			// Average block
			slop_factor += Q_flrand(0.5f, 1.5f);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, nullptr, nullptr);
		}

		VectorCopy(forward, bounce_dir);

		if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_GREEN "MD Mode Crosshair Deflection\n");
		}

		// Block animation / fatigue logic (using forcePower)
		if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
		{
			if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
			{
				WP_BoltBlockVictimFatigued(blocker);
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBounceMove = LS_NONE;
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
				}
			}
		}
		else
		{
			if (!keep_swing)
			{
				WP_SaberBlockBolt_AMD(blocker, missile->currentOrigin, qfalse);
			}
		}

		// Force point cost
		int force_points_used_used = 0;

		if (in_joystick->integer && accurate_missile_blocking)
		{
			force_points_used_used = 2;
		}
		else
		{
			force_points_used_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin);
		}

		if (blocker->client->ps.forcePower < force_points_used_used)
		{
			blocker->client->ps.forcePower = 0;
		}
		else
		{
			WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used_used);
		}

		reflected = qtrue;
	}
	// -----------------------------------------------------------------
	// PROJECTILE BLOCK → AIM AT ENEMY
	// -----------------------------------------------------------------
	else if (bolt_block_reflection && !npc_reflection)
	{
		gentity_t* attacker = G_BoltBlockTarget(blocker, missile);

		if (attacker)
		{
			G_BoltBlockAimAt(attacker, missile, bounce_dir);

			// Add wildness based on saber state and forcePower
			if (!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove) ||
					PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim) ||
					blocker->client->ps.forcePower < BLOCKPOINTS_KNOCKAWAY)
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}

			VectorNormalize(bounce_dir);

			// Block animation / fatigue logic (using forcePower)
			if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
			{
				if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
				{
					WP_BoltBlockVictimFatigued(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}
			}

			// Force point cost
			int force_points_used_used = 0;

			if (in_joystick->integer && accurate_missile_blocking)
			{
				force_points_used_used = 2;
			}
			else
			{
				force_points_used_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin) * 2;
			}

			if (blocker->client->ps.forcePower < force_points_used_used)
			{
				blocker->client->ps.forcePower = 0;
			}
			else
			{
				WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used_used);
			}

			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_GREEN "MD Mode Bolt Blocking to enemy\n");
			}

			reflected = qtrue;
		}
	}
	// -----------------------------------------------------------------
	// NPC REFLECTION → AIM AT ENEMY
	// -----------------------------------------------------------------
	else if (npc_reflection && !saber_block_reflection && !bolt_block_reflection)
	{
		gentity_t* enemy = G_BoltBlockTarget(blocker, missile);

		if (enemy)
		{
			G_BoltBlockAimAt(enemy, missile, bounce_dir);

			if (!PM_SaberInParry(blocker->client->ps.saberMove) &&
				!PM_SaberInReflect(blocker->client->ps.saberMove) &&
				!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove) ||
					PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.2f, 0.2f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}

			VectorNormalize(bounce_dir);

			if (blocker->client->ps.forcePower < BLOCKPOINTS_TWENTYFIVE)
			{
				if (blocker->client->ps.forcePower < BLOCKPOINTS_FIFTEEN)
				{
					WP_BoltBlockVictimFatigued(blocker);
					blocker->client->ps.saberBlocked = BLOCKED_NONE;
					blocker->client->ps.saberBounceMove = LS_NONE;
				}
				else
				{
					if (!keep_swing)
					{
						WP_SaberBounceDirection(blocker, missile->currentOrigin, qfalse);
					}
				}
			}
			else
			{
				if (!keep_swing)
				{
					WP_SaberBlockBolt_MD(blocker, missile->currentOrigin, qfalse);
				}

				if ((d_blockinfo->integer || g_DebugSaberCombat->integer) &&
					(blocker->NPC && !G_ControlledByPlayer(blocker)))
				{
					gi.Printf(S_COLOR_CYAN "NPC normal MD Bolt Block\n");
				}
			}

			int force_points_used_used = 0;

			force_points_used_used = WP_SaberBlockCost(blocker, missile, missile->currentOrigin);

			if (blocker->client->ps.forcePower < force_points_used_used)
			{
				blocker->client->ps.forcePower = 0;
			}
			else
			{
				WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, force_points_used_used);
			}

			if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
			{
				Com_Printf(S_COLOR_CYAN "MD Mode G_ReflectMissileNPC\n");
			}

			reflected = qtrue;
		}
	}

	// -----------------------------------------------------------------
	// GENERIC REFLECTION (NO SPECIAL MODE) → CROSSHAIR AREA
	// -----------------------------------------------------------------
	if (!reflected)
	{
		if (d_JediAI->integer || d_blockinfo->integer || g_DebugSaberCombat->integer)
		{
			Com_Printf(S_COLOR_CYAN "Saber Not Blocked but Reflected off saber.\n");
		}

		if (blocker->s.clientNum >= MAX_CLIENTS)
		{
			if (missile->owner && missile->s.weapon != WP_SABER)
			{
				VectorSubtract(missile->owner->currentOrigin, missile->currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);
			}
			else
			{
				vec3_t missile_dir = {};

				VectorSubtract(ent->currentOrigin, missile->currentOrigin, missile_dir);
				VectorCopy(missile->s.pos.trDelta, bounce_dir);
				VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
				VectorNormalize(bounce_dir);
			}
		}
		else
		{
			vec3_t deflect_dir = {}, missile_dir = {};
			float force_factor = 0.0f;

			G_BoltBlockUpdateCrosshair(blocker);
			VectorSubtract(g_crosshairWorldCoord, missile->currentOrigin, deflect_dir);
			VectorCopy(missile->s.pos.trDelta, missile_dir);

			VectorNormalize(missile_dir);
			VectorNormalize(deflect_dir);

			switch (blocker->client->ps.forcePowerLevel[FP_SABER_DEFENSE])
			{
			case FORCE_LEVEL_0: // (saber defense 0 fell to default: the best aim)
			case FORCE_LEVEL_1:
				force_factor = 2.0f;
				break;
			case FORCE_LEVEL_2:
				force_factor = 3.0f;
				break;
			default:
				force_factor = 10.0f;
				break;
			}

			VectorMA(missile_dir, force_factor, deflect_dir, bounce_dir);
			VectorNormalize(bounce_dir);
		}

		if (blocker->s.weapon == WP_SABER)
		{
			if (blocker->client->ps.saberInFlight)
			{
				for (i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.8f, 0.8f);
				}
			}
			else
			{
				// (the same at every saber defense level: two branches set 0.4)
				for (i = 0; i < 3; i++)
				{
					bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
				}
			}

			if (!PM_SaberInParry(blocker->client->ps.saberMove) &&
				!PM_SaberInReflect(blocker->client->ps.saberMove) &&
				!PM_SaberInIdle(blocker->client->ps.saberMove))
			{
				if (PM_SaberInAttack(blocker->client->ps.saberMove) ||
					PM_SaberInTransitionAny(blocker->client->ps.saberMove) ||
					PM_SaberInSpecialAttack(blocker->client->ps.torsoAnim))
				{
					// wilder in an attack, as everywhere else (this was the other way round)
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
					}
				}
				else
				{
					for (i = 0; i < 3; i++)
					{
						bounce_dir[i] += Q_flrand(-0.3f, 0.3f);
					}
				}
			}
		}
		else
		{
			for (i = 0; i < 3; i++)
			{
				bounce_dir[i] += Q_flrand(-0.4f, 0.4f);
			}
		}

		WP_ForcePowerDrain(blocker, FP_SABER_DEFENSE, punish);
		wp_bolt_block_victim_reflected(blocker);
		blocker->client->ps.saberBlocked = BLOCKED_NONE;
		blocker->client->ps.saberBounceMove = LS_NONE;
	}

	// -----------------------------------------------------------------
	// FINALIZE REFLECTION
	// -----------------------------------------------------------------
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, missile->s.pos.trDelta);

#ifdef _DEBUG
	assert(!Q_isnan(missile->s.pos.trDelta[0]) &&
		!Q_isnan(missile->s.pos.trDelta[1]) &&
		!Q_isnan(missile->s.pos.trDelta[2]));
#endif

	missile->s.pos.trTime = level.time - 10; // move a bit on the very first frame
	VectorCopy(missile->currentOrigin, missile->s.pos.trBase);

	if (missile->s.weapon != WP_SABER)
	{
		if (!missile->lastEnemy)
		{
			missile->lastEnemy = missile->owner;
		}
		missile->owner = blocker;
	}

	if (missile->s.weapon == WP_ROCKET_LAUNCHER)
	{
		missile->e_ThinkFunc = thinkF_NULL;
	}
}

void WP_HandleBoltBlock(gentity_t* player, gentity_t* bolt, vec3_t forward)
{
	//handles all the behavior needed to saber block a blaster bolt.
	if (g_SerenityJediEngineMode->integer == 2)
	{
		wp_handle_bolt_block_sje_blockpoints(player, bolt, forward);
	}
	else
	{
		wp_handle_bolt_block_sje_forcepoints(player, bolt, forward);
	}
}
#else
	}
}

// The pose goes by where the bolt meets SP's box, 16 units to each side. A player's in MP has 8, there nearly every bolt came
// "from the side". So it goes back along its flight (of length 1 here), and flies off from there too.
static void WP_BoltBackToSPBox(const gentity_t* blocker, gentity_t* bolt)
{
	float back = Distance(bolt->s.pos.trBase, bolt->r.currentOrigin); // (not behind the gun)

	for (int i = 0; i < 3; i++)
	{
		const float dir = bolt->s.pos.trDelta[i];

		if (dir != 0.0f)
		{
			const float side = i == 2 ? (dir > 0.0f ? blocker->r.mins[2] : blocker->r.maxs[2]) : dir > 0.0f ? -16.0f : 16.0f;
			const float way = (bolt->r.currentOrigin[i] - blocker->r.currentOrigin[i] - side) / dir;

			if (way < back)
			{
				back = way;
			}
		}
	}
	if (back > 0.0f)
	{
		VectorMA(bolt->r.currentOrigin, -back, bolt->s.pos.trDelta, bolt->r.currentOrigin);
	}
}

// A saber blocks a bolt (block points), as SP (g_missile.cpp wp_handle_bolt_block_sje_blockpoints) 2026-12-14: holding
// block sends it at the crosshair; block + attack, and an NPC's block, at an enemy's chest (the enemy, the closest enemy
// in front, else the shooter); anything else only glances off the blade - a player's toward his crosshair, an NPC's
// back at the shooter. (MP went by a reflection level: an NPC's block and block + attack went at the shooter, a glance
// went along the view and always staggered, and it set an activator and a blocking cooldown that SP does not have.)
void WP_HandleBoltBlock(gentity_t* bolt, gentity_t* player, trace_t* trace, vec3_t forward)
{
	// Safety: validate pointers
	if (!bolt || !player || !player->client || !trace)
	{
		return;
	}

	vec3_t bounce_dir = { 0 };
	qboolean saber_block_reflection = qfalse;
	qboolean bolt_block_reflection = qfalse;
	qboolean npc_reflection = qfalse;
	qboolean reflected = qfalse;
	const int punish = BLOCKPOINTS_TWELVE;

	// a computer saberist (an NPC nobody steers, a bot) blocks by SP's NPC rule only - SP has no bots, a computer
	// saberist is an NPC there; the block key modes are the players' (2026-12-14)
	const qboolean computer = (player->r.svFlags & SVF_BOT) || (player->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(player))
		? qtrue : qfalse;
	const qboolean manual_blocking = !computer && (player->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0 ? qtrue : qfalse;
	const qboolean manual_proj_blocking = !computer && (player->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0 ? qtrue : qfalse;
	const qboolean npc_is_blocking = WP_ComputerSaberistBlocking(player);
	const qboolean accurate_missile_blocking = !computer && (player->client->ps.ManualBlockingFlags & (1 << MBF_ACCURATEMISSILEBLOCKING)) != 0 ? qtrue : qfalse;

	float slop_factor = (float)(MISHAP_MAXINACCURACY - 6) * (float)(FORCE_LEVEL_3 - G_GetDefenseLevel(player)) / (float)FORCE_LEVEL_3;

	// a bolt that hits the blade during a swing is deflected, but the swing
	// carries on (no parry / bounce / fatigue pose). A player holding attack keeps swinging too.
	const qboolean keep_swing = (PM_SaberInAttack(player->client->ps.saberMove)
		|| PM_SaberInTransitionAny(player->client->ps.saberMove)
		|| PM_SaberInSpecialAttack(player->client->ps.torsoAnim)
		|| (!manual_blocking // not while holding block: block + attack is the bolt block mode, it plays the block poses
			&& !computer && (player->s.number < MAX_CLIENTS || G_ControlledByPlayer(player))
			&& player->client->pers.cmd.buttons & BUTTON_ATTACK)) ? qtrue : qfalse;

	// Save the original speed
	const float speed = VectorNormalize(bolt->s.pos.trDelta);
	WP_BoltBackToSPBox(player, bolt);

	// Aim forward from the blocker
	AngleVectors(player->client->ps.viewangles, forward, NULL, NULL);

	// ------------------------------------------------------------
	//  DETERMINE REFLECTION MODE
	// ------------------------------------------------------------
	if (manual_blocking && !manual_proj_blocking)
	{
		saber_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	if (manual_blocking && manual_proj_blocking)
	{
		bolt_block_reflection = qtrue;
		npc_reflection = qfalse;
	}

	// (walk + block + attack held. SP also asks for in_joystick: on the server that is the host's own
	// controller setting - every client and bot got it from the host, and on a dedicated server never.)
	if (accurate_missile_blocking)
	{
		if (level.time - player->client->ps.ManualblockStartTime < 1500)
		{
			saber_block_reflection = qfalse;
			bolt_block_reflection = qtrue;
		}
		else
		{
			saber_block_reflection = qtrue;
			bolt_block_reflection = qfalse;
		}
		npc_reflection = qfalse;
	}

	if (npc_is_blocking)
	{
		npc_reflection = qtrue;
	}

	// Saber must be in the hand and saber defense >= 1
	if (player->client->ps.saberInFlight || G_GetDefenseLevel(player) < FORCE_LEVEL_1)
	{
		saber_block_reflection = qfalse;
		bolt_block_reflection = qfalse;
		npc_reflection = qfalse;
	}

	// ============================================================
	//  SABER BLOCK -> CROSSHAIR
	// ============================================================
	if (saber_block_reflection && !npc_reflection)
	{
		vec3_t angs = { 0 };

		if (level.time - player->client->ps.ManualblockStartTime < 3000)
		{
			// Good block
			vectoangles(forward, angs);
			AngleVectors(angs, forward, NULL, NULL);
		}
		else if (player->client->pers.cmd.forwardmove > 0 /* (">= 0" counted standing still) */
			|| G_GetBlockPoints(player) < BLOCKPOINTS_HALF)
		{
			// Bad block: walking forward or under half the block points (MP: only under 25, a smaller spread)
			if (G_GetBlockPoints(player) < BLOCKPOINTS_TWENTYFIVE)
			{
				slop_factor += Q_irand(3, 5);
			}
			else
			{
				slop_factor += Q_flrand(1.5f, 3.0f);
			}
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, NULL, NULL);
		}
		else
		{
			// Average block after 3 seconds of blocking
			slop_factor += Q_flrand(0.5f, 1.5f);
			vectoangles(forward, angs);
			angs[PITCH] += Q_flrand(-slop_factor, slop_factor);
			angs[YAW] += Q_flrand(-slop_factor, slop_factor);
			AngleVectors(angs, forward, NULL, NULL);
		}

		VectorCopy(forward, bounce_dir);

		WP_BoltBlockPose(player, bolt, keep_swing, qtrue);
		WP_BoltBlockPay(player, accurate_missile_blocking ? 2 : WP_SaberBlockCost(player, bolt, bolt->r.currentOrigin));

		reflected = qtrue;
	}
	// ============================================================
	//  BLOCK + ATTACK -> AT THE ENEMY
	// ============================================================
	else if (bolt_block_reflection && !npc_reflection)
	{
		gentity_t* target = G_BoltBlockTarget(player, bolt);

		if (target)
		{
			G_BoltBlockAimAt(target, bolt, bounce_dir);

			// Wildness by saber state
			if (!PM_SaberInIdle(player->client->ps.saberMove) || G_GetBlockPoints(player) < BLOCKPOINTS_HALF)
			{
				G_AddWildness(bounce_dir, (G_GetBlockPoints(player) < BLOCKPOINTS_TWENTYFIVE) ? 0.3f : 0.1f);
			}
			VectorNormalize(bounce_dir);

			WP_BoltBlockPose(player, bolt, keep_swing, qfalse);
			WP_BoltBlockPay(player, WP_SaberBlockCost(player, bolt, bolt->r.currentOrigin) * 2);

			reflected = qtrue;
		}
	}
	// ============================================================
	//  NPC BLOCK -> AT THE ENEMY
	// ============================================================
	else if (npc_reflection && !saber_block_reflection && !bolt_block_reflection)
	{
		gentity_t* enemy = G_BoltBlockTarget(player, bolt);

		if (enemy)
		{
			G_BoltBlockAimAt(enemy, bolt, bounce_dir);

			// Wildness
			if (!PM_SaberInParry(player->client->ps.saberMove)
				&& !PM_SaberInReflect(player->client->ps.saberMove)
				&& !PM_SaberInIdle(player->client->ps.saberMove))
			{
				G_AddWildness(bounce_dir, (PM_SaberInAttack(player->client->ps.saberMove)
					|| PM_SaberInTransitionAny(player->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(player->client->ps.torsoAnim)) ? 0.2f : 0.1f);
			}
			VectorNormalize(bounce_dir);

			WP_BoltBlockPose(player, bolt, keep_swing, qfalse);
			// an NPC pays the single cost, as SP (MP: twice)
			WP_BoltBlockPay(player, accurate_missile_blocking ? 2 : WP_SaberBlockCost(player, bolt, bolt->r.currentOrigin));

			reflected = qtrue;
		}
	}

	// ============================================================
	//  NOT A REAL BLOCK: THE BOLT ONLY GLANCES OFF THE BLADE
	// ============================================================
	if (!reflected)
	{
		gentity_t* shooter = G_BoltShooter(bolt);

		if (player->s.number >= MAX_CLIENTS || (player->r.svFlags & SVF_BOT))
		{
			// an NPC (and a bot): back toward the shooter
			if (shooter && shooter != player && bolt->s.weapon != WP_SABER)
			{
				VectorSubtract(shooter->r.currentOrigin, bolt->r.currentOrigin, bounce_dir);
				VectorNormalize(bounce_dir);
			}
			else
			{
				vec3_t missile_dir = { 0 };

				VectorSubtract(player->r.currentOrigin, bolt->r.currentOrigin, missile_dir);
				VectorCopy(bolt->s.pos.trDelta, bounce_dir);
				VectorScale(bounce_dir, DotProduct(forward, missile_dir), bounce_dir);
				VectorNormalize(bounce_dir);
			}
		}
		else
		{
			// a player: between its flight and the point his crosshair is on, the closer the higher his saber defense
			vec3_t deflect_dir = { 0 }, missile_dir = { 0 };
			float force_factor;

			G_BoltBlockUpdateCrosshair(player);
			VectorSubtract(g_crosshairWorldCoord, bolt->r.currentOrigin, deflect_dir);
			VectorCopy(bolt->s.pos.trDelta, missile_dir);
			VectorNormalize(missile_dir);
			VectorNormalize(deflect_dir);

			switch (G_GetDefenseLevel(player))
			{
			case FORCE_LEVEL_0:
			case FORCE_LEVEL_1:
				force_factor = 2.0f;
				break;
			case FORCE_LEVEL_2:
				force_factor = 3.0f;
				break;
			default:
				force_factor = 10.0f;
				break;
			}
			VectorMA(missile_dir, force_factor, deflect_dir, bounce_dir);
			VectorNormalize(bounce_dir);
		}

		// Saber wildness
		if (player->s.weapon == WP_SABER)
		{
			G_AddWildness(bounce_dir, player->client->ps.saberInFlight ? 0.8f : 0.4f);

			if (!PM_SaberInParry(player->client->ps.saberMove)
				&& !PM_SaberInReflect(player->client->ps.saberMove)
				&& !PM_SaberInIdle(player->client->ps.saberMove))
			{
				G_AddWildness(bounce_dir, (PM_SaberInAttack(player->client->ps.saberMove)
					|| PM_SaberInTransitionAny(player->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(player->client->ps.torsoAnim)) ? 0.4f : 0.3f);
			}
		}
		else
		{
			G_AddWildness(bounce_dir, 0.4f);
		}

		if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(player->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "the bolt only glances off the blade\n");
		}

		// the block points first, then the knockback looks at what is left (SP wp_bolt_block_victim_reflected)
		WP_BlockPointsDrain(player, WP_ClassBlockPointCost(player, punish, qtrue));
		WP_BrokenBoltBlockKnockBack(player);

		player->client->ps.saberBlocked = BLOCKED_NONE;
		player->client->ps.saberBounceMove = LS_NONE;
	}
	else if ((d_blockinfo.integer || g_DebugSaberCombat.integer) && !(player->r.svFlags & SVF_BOT))
	{
		Com_Printf(S_COLOR_YELLOW "%s\n", saber_block_reflection ? "GOES TO CROSSHAIR" : "GOES TO ENEMY");
	}

	// ============================================================
	//  FINALIZE
	// ============================================================
	VectorNormalize(bounce_dir);
	VectorScale(bounce_dir, speed, bolt->s.pos.trDelta);

	bolt->s.pos.trTime = level.time - 10; // move a bit on the first frame, as SP
	VectorCopy(bolt->r.currentOrigin, bolt->s.pos.trBase);

	if (bolt->s.weapon != WP_SABER && bolt->s.weapon != G2_MODEL_PART)
	{
		// You are mine now!
		bolt->r.ownerNum = player->s.number;
	}

	if (bolt->s.weapon == WP_ROCKET_LAUNCHER)
	{
		// Stop homing
		bolt->think = NULL;
		bolt->nextthink = 0;
	}

	// Visual effect for the bolt being blocked: on the bolt, along its new flight. (It played at the blocker's feet,
	// with the blocker's weapon's effect - always the blaster one - facing the hit surface's normal.)
	{
		vec3_t new_dir = { 0 };
		VectorCopy(bolt->s.pos.trDelta, new_dir);
		VectorNormalize(new_dir);
		G_MissileReflectEffect(bolt, new_dir);
	}

	// For Jedi AI
	player->client->ps.saberEventFlags |= SEF_DEFLECTED;
}
#endif

gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* stun = G_Spawn();
	stun->classname = "stun";
	stun->nextthink = level.time + 10000;
	SHR_SET_THINK(stun, Weapon_StunFree);
	stun->s.eType = ET_MISSILE;
	stun->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
	stun->s.weapon = WP_STUN_BATON;
#ifdef SP_GAME
	stun->ownerNum = self->s.number;
#else
	stun->r.ownerNum = self->s.number;
#endif
	stun->methodOfDeath = MOD_ELECTROCUTE;
	stun->clipmask = MASK_SHOT;
	stun->parent = self;
#ifdef SP_GAME
	stun->target_ent = nullptr;
#else
	stun->targetEnt = NULL;
#endif
	stun->s.pos.trType = TR_LINEAR;
	stun->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME;
	stun->s.otherEntityNum = self->s.number;
	VectorCopy(start, stun->s.pos.trBase);
	VectorScale(dir, 2000, stun->s.pos.trDelta);
	SnapVector(stun->s.pos.trDelta);
	VectorCopy(start, stun->SHR_currentOrigin);
	self->client->stun = stun;

	return stun;
}

#ifdef SP_GAME
constexpr auto HOOK_PRESTEP_TIME = 50;
#endif
/*
=================
fire_grapple
=================
*/
gentity_t* fire_grapple(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* hook = G_Spawn();
	hook->classname = "hook";
	hook->nextthink = level.time + 10000;
	SHR_SET_THINK(hook, Weapon_HookFree);
	hook->s.eType = ET_MISSILE;
	hook->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
	hook->s.weapon = WP_MELEE;
#ifdef SP_GAME
	hook->ownerNum = self->s.number;
	hook->methodOfDeath = MOD_IMPACT;
	hook->clipmask = MASK_SHOT;
	hook->parent = self;
	hook->target_ent = nullptr;
	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time - HOOK_PRESTEP_TIME;
#else
	hook->r.ownerNum = self->s.number;
	hook->methodOfDeath = MOD_ELECTROCUTE;
	hook->clipmask = MASK_SHOT;
	hook->parent = self;
	hook->targetEnt = NULL;
	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time - MISSILE_PRESTEP_TIME; // move a bit on the very first frame
#endif
	hook->s.otherEntityNum = self->s.number; // use to match beam in client
	VectorCopy(start, hook->s.pos.trBase);
#ifdef SP_GAME
	VectorScale(dir, 1200, hook->s.pos.trDelta);
#else
	VectorScale(dir, g_grapple_shoot_speed.integer, hook->s.pos.trDelta); // lmo scale speed!
#endif
	SnapVector(hook->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, hook->SHR_currentOrigin);
	self->client->hook = hook;

	return hook;
}
