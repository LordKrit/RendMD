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

#include "game/g_npcshared.h"

#ifndef SP_GAME
#define SEEKER_SEEK_RADIUS			1024
#endif
extern gentity_t* CreateMissile(vec3_t org, vec3_t dir, float vel, int life, gentity_t* owner, qboolean alt_fire);

void Seeker_Strafe(void);

#define VELOCITY_DECAY 0.7f

#define MIN_MELEE_RANGE 320

#define MIN_DISTANCE 80
#define MIN_DISTANCE_SQR	( MIN_DISTANCE * MIN_DISTANCE )

#define SEEKER_STRAFE_VEL 100
#define SEEKER_STRAFE_DIS 200
#define SEEKER_UPWARD_PUSH 32

#define SEEKER_FORWARD_BASE_SPEED 10
#define SEEKER_FORWARD_MULTIPLIER 2

#define SEEKER_SEEK_RADIUS 1024

//------------------------------------
void NPC_Seeker_Precache(void)
{
	G_SoundIndex("sound/chars/seeker/misc/fire.wav");
	G_SoundIndex("sound/chars/seeker/misc/hiss.wav");
	G_EffectIndex("env/small_explode");
}

//------------------------------------
void NPC_Seeker_Pain(SHR_PAIN_PARAMS)
{
	if (!(self->SHR_svFlags & SVF_CUSTOM_GRAVITY))
	{
		G_Damage(self, NULL, NULL, vec3_origin, vec3_origin, 999, 0, MOD_FALLING);
	}

	if (!G_ForceCrushing(self)) // (2026-12-23) the Force holds it: it does not get out of the way
	{
		SaveNPCGlobals();
		SetNPCGlobals(self);
		Seeker_Strafe();
		RestoreNPCGlobals();
	}
	NPC_Pain(SHR_PAIN_PASS);
}

//------------------------------------
static void Seeker_MaintainHeight(void)
{
	float dif = 0.0f;

	// Update our angles regardless
	NPC_UpdateAngles(qtrue, qtrue);

	// If we have an enemy, we should try to hover at or a little below enemy eye level
	if (NPCS.NPC->enemy)
	{
		if (TIMER_Done(NPCS.NPC, "heightChange"))
		{
			TIMER_Set(NPCS.NPC, "heightChange", Q_irand(1000, 3000));

			// Find the height difference
			dif = NPCS.NPC->enemy->SHR_currentOrigin[2] + Q_flrand(NPCS.NPC->enemy->SHR_maxs[2] / 2, NPCS.NPC->enemy->SHR_maxs[2] + 8) - NPCS.NPC->SHR_currentOrigin[2];

			float dif_factor = 1.0f;

#ifdef SP_GAME
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
				|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN
				|| NPCS.NPC->client->NPC_class == CLASS_JANGO
				|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
			{
#else
			if (Boba_Class(NPCS.NPC))
			{
#endif
				if (TIMER_Done(NPCS.NPC, "flameTime"))
				{
					dif_factor = 10.0f;
				}
			}

			// cap to prevent dramatic height shifts
			if (fabs(dif) > 2 * dif_factor)
			{
				if (fabs(dif) > 24 * dif_factor)
				{
					dif = dif < 0 ? -24 * dif_factor : 24 * dif_factor;
				}

				NPCS.NPC->client->ps.velocity[2] = (NPCS.NPC->client->ps.velocity[2] + dif) / 2;
			}
#ifdef SP_GAME
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
				|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN
				|| NPCS.NPC->client->NPC_class == CLASS_JANGO
				|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
			{
#else
			if (Boba_Class(NPCS.NPC))
			{
#endif
				NPCS.NPC->client->ps.velocity[2] *= Q_flrand(0.85f, 3.0f);
			}
			}
			}
	else
	{
		const gentity_t* goal = NULL;

		if (NPCS.NPCInfo->goalEntity) // Is there a goal?
		{
			goal = NPCS.NPCInfo->goalEntity;
		}
		else
		{
			goal = NPCS.NPCInfo->lastGoalEntity;
		}
		if (goal)
		{
			dif = goal->SHR_currentOrigin[2] - NPCS.NPC->SHR_currentOrigin[2];

			if (fabs(dif) > 24)
			{
				NPCS.ucmd.upmove = NPCS.ucmd.upmove < 0 ? -4 : 4;
			}
			else
			{
				if (NPCS.NPC->client->ps.velocity[2])
				{
					NPCS.NPC->client->ps.velocity[2] *= VELOCITY_DECAY;

					if (fabs(NPCS.NPC->client->ps.velocity[2]) < 2)
					{
						NPCS.NPC->client->ps.velocity[2] = 0;
					}
				}
			}
		}
	}

	// Apply friction
	if (NPCS.NPC->client->ps.velocity[0])
	{
		NPCS.NPC->client->ps.velocity[0] *= VELOCITY_DECAY;

		if (fabs(NPCS.NPC->client->ps.velocity[0]) < 1)
		{
			NPCS.NPC->client->ps.velocity[0] = 0;
		}
	}

	if (NPCS.NPC->client->ps.velocity[1])
	{
		NPCS.NPC->client->ps.velocity[1] *= VELOCITY_DECAY;

		if (fabs(NPCS.NPC->client->ps.velocity[1]) < 1)
		{
			NPCS.NPC->client->ps.velocity[1] = 0;
		}
	}
		}

//------------------------------------
void Seeker_Strafe(void)
{
	int side = 0;
	vec3_t end = { 0 }, right = { 0 };
	trace_t tr = { qfalse };

	if (Q_flrand(0.0f, 1.0f) > 0.7f || !NPCS.NPC->enemy || !NPCS.NPC->enemy->client)
	{
		// Do a regular style strafe
		AngleVectors(NPCS.NPC->client->renderInfo.eyeAngles, NULL, right, NULL);

		// Pick a random strafe direction, then check to see if doing a strafe would be
		//	reasonably valid
		side = rand() & 1 ? -1 : 1;
		VectorMA(NPCS.NPC->SHR_currentOrigin, SEEKER_STRAFE_DIS * side, right, end);

		SHR_Trace(&tr, NPCS.NPC->SHR_currentOrigin, NULL, NULL, end, NPCS.NPC->s.number, MASK_SOLID);

		// Close enough
		if (tr.fraction > 0.9f)
		{
			float vel = SEEKER_STRAFE_VEL;
			float upPush = SEEKER_UPWARD_PUSH;
#ifdef SP_GAME
			if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN && NPCS.NPC->client->NPC_class != CLASS_JANGO && NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
			{
#else
			if (!Boba_Class(NPCS.NPC))
			{
#endif
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
			else
			{
				vel *= 3.0f;
				upPush *= 4.0f;
			}
			VectorMA(NPCS.NPC->client->ps.velocity, vel * side, right, NPCS.NPC->client->ps.velocity);
			// Add a slight upward push
			NPCS.NPC->client->ps.velocity[2] += upPush;

			NPCS.NPCInfo->standTime = level.time + 1000 + Q_flrand(0.0f, 1.0f) * 500;
			}
		}
	else
	{
		vec3_t dir = { 0 };
		// Do a strafe to try and keep on the side of their enemy
		AngleVectors(NPCS.NPC->enemy->client->renderInfo.eyeAngles, dir, right, NULL);

		// Pick a random side
		side = rand() & 1 ? -1 : 1;
		float st_dis = SEEKER_STRAFE_DIS;

#ifdef SP_GAME
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
			|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN
			|| NPCS.NPC->client->NPC_class == CLASS_JANGO
			|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
		{
#else
		if (Boba_Class(NPCS.NPC))
		{
#endif
			st_dis *= 2.0f;
		}
		VectorMA(NPCS.NPC->enemy->SHR_currentOrigin, st_dis * side, right, end);

		// then add a very small bit of random in front of/behind the player action
		VectorMA(end, Q_flrand(-1.0f, 1.0f) * 25, dir, end);

		SHR_Trace(&tr, NPCS.NPC->SHR_currentOrigin, NULL, NULL, end, NPCS.NPC->s.number, MASK_SOLID);

		// Close enough
		if (tr.fraction > 0.9f)
		{
			VectorSubtract(tr.endpos, NPCS.NPC->SHR_currentOrigin, dir);
			dir[2] *= 0.25; // do less upward change
			const float dis = VectorNormalize(dir);

			// Try to move the desired enemy side
			VectorMA(NPCS.NPC->client->ps.velocity, dis, dir, NPCS.NPC->client->ps.velocity);

			float upPush = SEEKER_UPWARD_PUSH;
#ifdef SP_GAME
			if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
				&& NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN
				&& NPCS.NPC->client->NPC_class != CLASS_JANGO
				&& NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
			{
#else
			if (!Boba_Class(NPCS.NPC))
			{
#endif
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
			else
			{
				upPush *= 4.0f;
			}

			// Add a slight upward push
			NPCS.NPC->client->ps.velocity[2] += upPush;

			NPCS.NPCInfo->standTime = level.time + 2500 + Q_flrand(0.0f, 1.0f) * 500;
			}
		}
		}

//------------------------------------
static void Seeker_Hunt(const qboolean visible, const qboolean advance)
{
	vec3_t forward = { 0 };

	NPC_FaceEnemy(qtrue);

	// If we're not supposed to stand still, pursue the player
	if (NPCS.NPCInfo->standTime < level.time)
	{
		// Only strafe when we can see the player
		if (visible)
		{
			Seeker_Strafe();
			return;
		}
	}

	// If we don't want to advance, stop here
	if (advance == qfalse)
	{
		return;
	}

	// Only try and navigate if the player is visible
	if (visible == qfalse)
	{
		// Move towards our goal
		NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		NPCS.NPCInfo->goalRadius = 24;

		NPC_MoveToGoal(qtrue);
		return;
	}
	VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, forward);
	/*distance = */
	VectorNormalize(forward);

	const float speed = SEEKER_FORWARD_BASE_SPEED + SEEKER_FORWARD_MULTIPLIER * SHR_SPSKILL;
	VectorMA(NPCS.NPC->client->ps.velocity, speed, forward, NPCS.NPC->client->ps.velocity);
}

//------------------------------------
static void Seeker_Fire(void)
{
	vec3_t dir = { 0 }, enemy_org = { 0 }, muzzle = { 0 };

	CalcEntitySpot(NPCS.NPC->enemy, SPOT_HEAD, enemy_org);
	VectorSubtract(enemy_org, NPCS.NPC->SHR_currentOrigin, dir);
	VectorNormalize(dir);

	// move a bit forward in the direction we shall shoot in so that the bolt doesn't poke out the other side of the seeker
	VectorMA(NPCS.NPC->SHR_currentOrigin, 15, dir, muzzle);

	gentity_t* missile = CreateMissile(muzzle, dir, 1000, 10000, NPCS.NPC, qfalse);

	SHR_PlayEffect("blaster/muzzle_flash", NPCS.NPC->SHR_currentOrigin, dir);

	missile->classname = "blaster";
	missile->s.weapon = WP_BLASTER;

	missile->damage = 5;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = SHR_MOD_ENERGY;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
}

//------------------------------------
static void Seeker_Ranged(const qboolean visible, const qboolean advance)
{
#ifdef SP_GAME
	if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
		&& NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN
		&& NPCS.NPC->client->NPC_class != CLASS_JANGO
		&& NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
	{
		if (NPCS.NPC->count > 0)
		{
#else
	if (!Boba_Class(NPCS.NPC))
	{
		if (NPCS.NPC->count > 0 || NPCS.NPC->count == -1)
		{
#endif
			if (TIMER_Done(NPCS.NPC, "attackDelay")) // Attack?
			{
#ifdef SP_GAME
				TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(250, 2000));
				Seeker_Fire();
				NPCS.NPC->count--;
			}
		}
		else
		{
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, 999, 0, MOD_UNKNOWN);
#else
				TIMER_Set(NPCS.NPC, "attackDelay", Q_irand(NPCS.NPC->genericValue1, NPCS.NPC->genericValue2));
				Seeker_Fire();
				if (NPCS.NPC->count != -1)
					NPCS.NPC->count--;
		}
	}
		else
		{
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, NPCS.NPC->health, 0, MOD_UNKNOWN);
#endif
		}
		}

	if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
	{
		Seeker_Hunt(visible, advance);
	}
	}

//------------------------------------
static void Seeker_Attack(void)
{
#ifdef SP_GAME
	if (!NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}

	// Must have an enemy
	if (!NPCS.NPC->enemy || !NPCS.NPC->enemy->inuse)
	{
		return;
	}
#endif

	// Maintain hover height
	Seeker_MaintainHeight();

	// Distance to target
	const float distance = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->enemy->SHR_currentOrigin);

	// Visibility check
	const qboolean visible = SHR_ClearLOSEnt(NPCS.NPC->enemy);

	// Default advance logic
	qboolean advance = (distance > MIN_DISTANCE_SQR) ? qtrue : qfalse;

#ifdef SP_GAME
	// Special classes (jetpack types) keep more distance
	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN ||
		NPCS.NPC->client->NPC_class == CLASS_JANGO ||
		NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
	{
#else
	//dont shoot at dead people
	if (!NPCS.NPC->enemy->inuse || NPCS.NPC->enemy->health <= 0)
	{
		NPCS.NPC->enemy = NULL;
		return;
	}

	if (Boba_Class(NPCS.NPC))
	{
#endif
		advance = (distance > (200.0f * 200.0f)) ? qtrue : qfalse;
	}

	// If we cannot see our target, move to get LOS
	if (visible == qfalse)
	{
#ifdef SP_GAME
		if (NPCS.NPCInfo && (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES))
		{
#else
		if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
		{
#endif
			Seeker_Hunt(visible, advance);
			return;
		}
#ifndef SP_GAME
		NPCS.NPC->enemy = NULL;
		if (NPCS.NPC->client->leader)
			NPCS.NPCInfo->goalEntity = NPCS.NPC->client->leader;
		return;
#endif
		}

	// Otherwise perform ranged attack behaviour
	Seeker_Ranged(visible, advance);
	}

//------------------------------------
static void seeker_find_enemy(void)
{
#ifdef SP_GAME
	if (!NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}
#else
	// ----------------------------------------------------------------------
	// Safety: validate NPC
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Seeker_FindEnemy ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->client == NULL)
	{
		Com_Printf("Seeker_FindEnemy ERROR: NPCS.NPC->client == NULL\n");
		return;
	}

	float bestDis = SEEKER_SEEK_RADIUS * SEEKER_SEEK_RADIUS + 1.0f;
#endif

	float best_dis = SEEKER_SEEK_RADIUS * SEEKER_SEEK_RADIUS + 1.0f;

#ifdef SP_GAME
	vec3_t mins = { 0 }, maxs = { 0 };

	// Move large array off the stack → static storage
	static gentity_t* entity_list[MAX_GENTITIES];

	gentity_t* best = NULL;
#else
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };

	// ----------------------------------------------------------------------
	// Move large array off the stack (fixes MSVC C6262)
	// ----------------------------------------------------------------------
	static int entity_list[MAX_GENTITIES];

	gentity_t* best = NULL;

	// ----------------------------------------------------------------------
	// If owner is using an unsheathed saber → seeker shuts down
	// ----------------------------------------------------------------------
	if (NPCS.NPC->activator != NULL &&
		NPCS.NPC->activator->client != NULL &&
		NPCS.NPC->activator->client->ps.weapon == WP_SABER &&
		NPCS.NPC->activator->client->ps.saberHolstered == qfalse)
	{
		NPCS.NPC->enemy = NULL;
		return;
	}
#endif

	// ----------------------------------------------------------------------
	// Build search box around seeker
	// ----------------------------------------------------------------------
	VectorSet(maxs, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS, SEEKER_SEEK_RADIUS);
	VectorScale(maxs, -1, mins);

#ifdef SP_GAME
	const int num_found = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	for (int i = 0; i < num_found; i++)
	{
		gentity_t* ent = entity_list[i];
		if (!ent || !ent->inuse)
		{
			continue;
		}

		// Skip self
		if (ent->s.number == NPCS.NPC->s.number)
		{
			continue;
		}

		// Must have client + NPC data
		if (!ent->client || !ent->NPC)
		{
			continue;
		}

		// Must be alive
		if (ent->health <= 0)
		{
#else
	VectorAdd(maxs, NPCS.NPC->r.currentOrigin, maxs);
	VectorAdd(mins, NPCS.NPC->r.currentOrigin, mins);

	// ----------------------------------------------------------------------
	// Query entities in box
	// ----------------------------------------------------------------------
	const int num_found =
		trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	// ----------------------------------------------------------------------
	// Evaluate each entity
	// ----------------------------------------------------------------------
	for (int i = 0; i < num_found; i++)
	{
		const int entNum = entity_list[i];

		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* ent = &g_entities[entNum];

		// Skip invalid targets
		if (ent->s.number == NPCS.NPC->s.number ||
			ent->client == NULL ||
			ent->health <= 0 ||
			ent->inuse == qfalse)
		{
			continue;
		}

		// Skip teammates
		if (NPCS.NPC->activator && OnSameTeam(NPCS.NPC->activator, ent) == qtrue)
		{
			continue;
		}

		// Skip owner
		if (NPCS.NPC->activator == ent)
		{
			continue;
		}

		// Skip vehicles
		if (ent->s.NPC_class == CLASS_VEHICLE)
		{
#endif
			continue;
		}

		// Skip same team or neutral
		if (ent->client->playerTeam == NPCS.NPC->client->playerTeam ||
			ent->client->playerTeam == SHR_TEAM_NEUTRAL)
		{
#ifdef SP_GAME
			continue;
		}

		// Must have LOS
		if (!SHR_ClearLOSEnt(ent))
		{
#endif
			continue;
		}

		// Distance check
		const float dis = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, ent->SHR_currentOrigin);

		if (dis <= best_dis)
		{
			best_dis = dis;
#ifdef SP_GAME
			best = ent;
		}
	}

	if (best)
	{
		// Offset seekers around a circle so they don't overlap
		NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.2831853f; // 2π

		NPCS.NPC->enemy = best;
#else
	}

		// Must have LOS
		if (!SHR_ClearLOSEnt(ent))
		{
			continue;
		}

		// Track closest visible enemy
		if (dis <= bestDis)
		{
			bestDis = dis;
			best = ent;
		}
		}

	// ----------------------------------------------------------------------
	// Assign enemy if found
	// ----------------------------------------------------------------------
	if (best)
	{
		if (NPCS.NPC->enemy == NULL)
		{
			NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // ~2π
			NPCS.NPC->enemy = best;
		}
	}

	// ----------------------------------------------------------------------
	// Fly sound debounce logic
	// ----------------------------------------------------------------------
	if (NPCS.NPC->radius > 0)
	{
		if (best != NULL && bestDis <= NPCS.NPC->radius)
		{
			NPCS.NPC->fly_sound_debounce_time =
				level.time +
				(int)floorf(2500.0f * (bestDis / NPCS.NPC->radius)) +
				500;
		}
		else
		{
			NPCS.NPC->fly_sound_debounce_time = -1;
		}
	}
	else if (NPCS.NPC->radius < 0)
	{
		if (best_dis <= -NPCS.NPC->radius)
		{
			NPCS.NPC->fly_sound_debounce_time =
				level.time +
				(int)floorf(2500.0f * (best_dis / -NPCS.NPC->radius)) +
				500;
		}
		else
		{
			NPCS.NPC->fly_sound_debounce_time = -1;
		}
#endif
	}
	}

//------------------------------------
static void Seeker_FollowPlayer(void)
{
#ifdef SP_GAME
	Seeker_MaintainHeight();

	const float dis = DistanceHorizontalSquared(NPCS.NPC->SHR_currentOrigin, g_entities[0].SHR_currentOrigin);
#endif
	//hover around the closest player
	float min_dist_sqr = MIN_DISTANCE_SQR;

#ifdef SP_GAME
	if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN || NPCS.NPC->client->NPC_class == CLASS_JANGO || NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
	{
#else
	gentity_t* target = NULL;

	Seeker_MaintainHeight();

	if (NPCS.NPC->activator && NPCS.NPC->activator->client)
	{
		if (NPCS.NPC->activator->client->remote != NPCS.NPC || NPCS.NPC->activator->health <= 0)
		{
			//have us fall down and explode.
			NPCS.NPC->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
			return;
		}
		target = NPCS.NPCInfo->goalEntity;
		if (!target)
			target = NPCS.NPC->client->leader;
	}
	else
	{
		target = FindClosestPlayer(NPCS.NPC->r.currentOrigin, NPCS.NPC->client->playerTeam);
		if (!target)
		{
			// SP's flies around the player, whatever his side is: the training remote (TEAM_FREE) hung still in the air here
			target = FindClosestPlayer(NPCS.NPC->r.currentOrigin, -1);
		}
	}

	if (!target)
	{
		//in MP it's actually possible that there's no players on our team at the moment.
		return;
	}

	float dis = DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, target->r.currentOrigin);

	if (Boba_Class(NPCS.NPC))
	{
#endif
		if (TIMER_Done(NPCS.NPC, "flameTime"))
		{
			min_dist_sqr = 200 * 200;
		}
	}

	if (dis < min_dist_sqr)
	{
		vec3_t dir = { 0 };
#ifdef SP_GAME
		vec3_t pt{};
		// generally circle the player closely till we take an enemy..this is our target point
		if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT || NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN || NPCS.NPC->client->NPC_class == CLASS_JANGO || NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
		{
			pt[0] = g_entities[0].SHR_currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 250;
			pt[1] = g_entities[0].SHR_currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 250;
#else
		vec3_t pt = { 0 };
		// generally circle the player closely till we take an enemy..this is our target point
		if (Boba_Class(NPCS.NPC))
		{
			pt[0] = target->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 250;
			pt[1] = target->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 250;
#endif
			if (NPCS.NPC->client->jetPackTime < level.time)
			{
#ifdef SP_GAME
				pt[2] = NPCS.NPC->SHR_currentOrigin[2] - 64;
			}
			else
			{
				pt[2] = g_entities[0].SHR_currentOrigin[2] + 200;
			}
		}
		else
		{
			pt[0] = g_entities[0].SHR_currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[1] = g_entities[0].SHR_currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[2] = g_entities[0].SHR_currentOrigin[2] + 40;
#else
				pt[2] = target->r.currentOrigin[2] - 64;
		}
			else
			{
				pt[2] = target->r.currentOrigin[2] + 200;
			}
		}
		else
		{
			pt[0] = target->r.currentOrigin[0] + cos(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[1] = target->r.currentOrigin[1] + sin(level.time * 0.001f + NPCS.NPC->random) * 56;
			pt[2] = target->r.currentOrigin[2] + 40;
#endif
		}

		VectorSubtract(pt, NPCS.NPC->SHR_currentOrigin, dir);
		VectorMA(NPCS.NPC->client->ps.velocity, 0.8f, dir, NPCS.NPC->client->ps.velocity);
	}
	else
	{
#ifdef SP_GAME
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN && NPCS.NPC->client->NPC_class != CLASS_JANGO && NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
		{
#else
		if (!Boba_Class(NPCS.NPC))
		{
#endif
			if (TIMER_Done(NPCS.NPC, "seekerhiss"))
			{
				TIMER_Set(NPCS.NPC, "seekerhiss", 1000 + Q_flrand(0.0f, 1.0f) * 1000);
				SHR_Sound(NPCS.NPC, G_SoundIndex("sound/chars/seeker/misc/hiss"));
			}
		}

		// Hey come back!
#ifdef SP_GAME
		NPCS.NPCInfo->goalEntity = &g_entities[0];
		NPCS.NPCInfo->goalRadius = 32;
		NPC_MoveToGoal(qtrue);
		NPCS.NPC->owner = &g_entities[0];
#else
		NPCS.NPCInfo->goalEntity = target;
		if (target == NPCS.NPC->enemy)
			NPCS.NPCInfo->goalRadius = 60;
		else
			NPCS.NPCInfo->goalRadius = 32;
		if (!NPC_MoveToGoal(qtrue))
		{
			//cant go there on our first try, abort.
			//this really isnt the best way... but if it cant reach the point, it will just sit there doing nothing.
			NPCS.NPCInfo->goalEntity = NPCS.NPC->client->leader;
			//stop chasing the enemy if we were told to, and return to the player
			NPCS.NPCInfo->scriptFlags &= ~SCF_CHASE_ENEMIES;
		}
#endif
		}

	//call this even if we do have an enemy, for enemy proximity detection
	if (NPCS.NPCInfo->enemyCheckDebounceTime < level.time)
	{
		// check twice a second to find a new enemy
		seeker_find_enemy();
		NPCS.NPCInfo->enemyCheckDebounceTime = level.time + 500;
#ifndef SP_GAME
	}

	//play our proximity beep
	if (NPCS.NPC->genericValue3 && NPCS.NPC->fly_sound_debounce_time > 0 && NPCS.NPC->fly_sound_debounce_time < level.
		time)
	{
		G_Sound(NPCS.NPC, CHAN_AUTO, NPCS.NPC->genericValue3);
		NPCS.NPC->fly_sound_debounce_time = -1;
#endif
	}

	NPC_UpdateAngles(qtrue, qtrue);
	}

//------------------------------------
void NPC_BSSeeker_Default(void)
{
	if (in_camera)
	{
#ifdef SP_GAME
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
			&& NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN
			&& NPCS.NPC->client->NPC_class != CLASS_JANGO
			&& NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
		{
#else
		if (!Boba_Class(NPCS.NPC))
		{
#endif
			// cameras make me commit suicide....
			G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, 999, 0, MOD_UNKNOWN);
#ifdef SP_GAME
		}
#else
			return;
		}
	}

	if (!Boba_Class(NPCS.NPC) && NPCS.NPC->activator
		&& NPCS.NPC->activator->health <= 0) // a remote / seeker spawned by a map or the npc command has no owner
	{
		G_Damage(NPCS.NPC, NPCS.NPC, NPCS.NPC, NULL, NULL, NPCS.NPC->health, 0, MOD_UNKNOWN);
		return;
#endif
	}

	if (NPCS.NPC->random == 0.0f)
	{
		// used to offset seekers around a circle so they don't occupy the same spot.  This is not a fool-proof method.
		NPCS.NPC->random = Q_flrand(0.0f, 1.0f) * 6.3f; // roughly 2pi
	}

	if (NPCS.NPC->enemy && NPCS.NPC->enemy->health && NPCS.NPC->enemy->inuse)
	{
#ifdef SP_GAME
		if (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
			&& NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN
			&& NPCS.NPC->client->NPC_class != CLASS_JANGO
			&& NPCS.NPC->client->NPC_class != CLASS_JANGODUAL
			&& (NPCS.NPC->enemy->s.number == 0 || NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_SEEKER))
		{
#else
		if (!Boba_Class(NPCS.NPC)
			&& (NPCS.NPC->enemy == NPCS.NPC->activator || NPCS.NPC->enemy == NPCS.NPC->client->leader || !NPCS.NPC->
				enemy->inuse || NPCS.NPC->health <= 0 ||
				NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_SEEKER))
		{
#endif
			//hacked to never take the player as an enemy, even if the player shoots at it
			NPCS.NPC->enemy = NULL;
		}
		else
		{
			Seeker_Attack();

#ifdef SP_GAME
			if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
				|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN
				|| NPCS.NPC->client->NPC_class == CLASS_JANGO
				|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
			{
				Boba_FireDecide();
			}
			return;
		}
		}
	else if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT
		|| NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN
		|| NPCS.NPC->client->NPC_class == CLASS_JANGO
		|| NPCS.NPC->client->NPC_class == CLASS_JANGODUAL)
	{
#else
			if (Boba_Class(NPCS.NPC))
			{
				Boba_FireDecide();
			}
			//still follow our target, be it a targeted enemy or our owner, but only if we aren't allowed to hunt down enemies.
			if (NPCS.NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)
				return;
	}
	}
	else if (Boba_Class(NPCS.NPC))
	{
#endif
		//boba does a ST patrol if it doesn't have an enemy.
		NPC_BSST_Patrol();
		return;
	}

	// In all other cases, follow the player and look for enemies to take on
	Seeker_FollowPlayer();
}