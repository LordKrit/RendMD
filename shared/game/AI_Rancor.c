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
extern void NPC_BreakerWallWatch(gentity_t* self); // NPC_move.c

void Rancor_SetBolts(const gentity_t* self)
{
	if (self && self->client)
	{
		renderInfo_t* ri = &self->client->renderInfo;

		ri->handRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_hand");
		ri->handLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
		ri->headBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*head_eyes");
		ri->torsoBolt = trap->G2API_AddBolt(self->ghoul2, 0, "jaw_bone");
		// SP's gutBolt: Rancor_Bite looks round its mouth for whom it bites (it had no bolt and looked round its feet)
		ri->crotchBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*head_mouth");
	}
}

static void Rancor_Crush(void)
{
	if (!NPCS.NPC ||
		!NPCS.NPC->client ||
		NPCS.NPC->client->ps.groundEntityNum >= ENTITYNUM_WORLD)
	{
		//nothing to crush
		return;
	}

	gentity_t* crush = &g_entities[NPCS.NPC->client->ps.groundEntityNum];
	if (crush->inuse && crush->client && BG_AnimSetIsHumanoid(crush->localAnimIndex))
	{
		//a humanoid, smash them good.
		G_Damage(crush, NPCS.NPC, NPCS.NPC, NULL, NPCS.NPC->r.currentOrigin, 200, 0, MOD_CRUSH);
	}
}

// The team to ask FindClosestPlayer for. An enemy team of NPCTEAM_FREE means "everybody but my own kind"
// (NPC_ValidEnemy) and no player is ever on team FREE: asked for that team, the mutant's rule "all else failing,
// always go after the player" never found one and he stood where his last victim had died (t3_stamp, 2026-12-13).
static int Rancor_HatedTeam(const gentity_t* self)
{
	return self->client->enemyTeam == NPCTEAM_FREE ? -1 : self->client->enemyTeam;
}

// His size factor, as SP's s.modelScale: MP's gentity modelScale stays 0 unless the NPC file scales him
// (NPC_stats.c), SP's is 1 then. The MP functions below had no scale in their distances, or the raw 0.
static float Rancor_Scale(const int axis)
{
	const float scale = NPCS.NPC->modelScale[axis];

	return scale < 0.001f ? 1.0f : scale;
}
#else
#define Rancor_Scale(axis)	(NPCS.NPC->s.modelScale[axis])
#endif

// These define the working combat range for these suckers
#define MIN_DISTANCE 128

#define MAX_DISTANCE 1024

#define LSTATE_CLEAR 0
#define LSTATE_WAITING 1

#define SPF_RANCOR_MUTANT 1
#define SPF_RANCOR_FASTKILL 2

void Rancor_Attack(float distance, qboolean do_charge, qboolean aim_at_blocked_entity);
/*
-------------------------
NPC_Rancor_Precache
-------------------------
*/
void NPC_Rancor_Precache(void)
{
	for (int i = 1; i < 5; i++)
	{
		G_SoundIndex(va("sound/chars/rancor/snort_%d.wav", i));
	}
	G_SoundIndex("sound/chars/rancor/swipehit.wav");
	G_SoundIndex("sound/chars/rancor/chomp.wav");
}

void NPC_MutantRancor_Precache(void)
{
	G_SoundIndex("sound/chars/rancor/breath_start.wav");
	G_SoundIndex("sound/chars/rancor/breath_loop.wav");
	G_EffectIndex("mrancor/breath");
}

//FIXME: initialize all my timers
static qboolean Rancor_CheckAhead(vec3_t end)
{
	trace_t trace = { qfalse };
#ifndef SP_GAME
	vec3_t bottom = { 0 };
#endif
	int clipmask = NPCS.NPC->clipmask | CONTENTS_BOTCLIP;

	//make sure our goal isn't underground (else the trace will fail)
#ifdef SP_GAME
	const vec3_t bottom = { end[0], end[1], end[2] + NPCS.NPC->SHR_mins[2] };
#else
	VectorSet(bottom, end[0], end[1], end[2] + NPCS.NPC->r.mins[2]);
#endif
	SHR_Trace(&trace, end, vec3_origin, vec3_origin, bottom, NPCS.NPC->s.number, NPCS.NPC->clipmask);
	if (trace.fraction < 1.0f)
	{
		//in the ground, raise it up
		end[2] -= NPCS.NPC->SHR_mins[2] * (1.0f - trace.fraction) - 0.125f;
	}

	SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, end, NPCS.NPC->s.number, clipmask);

	if (trace.startsolid && trace.contents & CONTENTS_BOTCLIP)
	{
		//started inside do not enter, so ignore them
		clipmask &= ~CONTENTS_BOTCLIP;
		SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, end, NPCS.NPC->s.number, clipmask);
	}
	//Do a simple check
	if (trace.allsolid == qfalse && trace.startsolid == qfalse && trace.fraction == 1.0f)
#ifdef SP_GAME
		return qtrue;
#else
	{
		return qtrue;
	}
#endif

	if (trace.entityNum < ENTITYNUM_WORLD
		&& SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
	{
		//breakable brush in our way, break it
		//	NPCInfo->blockedEntity = &g_entities[trace.entityNum];
		return qtrue;
	}

	//Aw screw it, always try to go straight at him if we can at all
#ifdef SP_GAME
	if (trace.fraction >= 0.25f)
		return qtrue;

	//FIXME: if something in the way that's not the world, set blocked ent
	return qfalse;
#else
	return trace.fraction >= 0.25f ? qtrue : qfalse;
#endif
}

/*
-------------------------
Rancor_Idle
-------------------------
*/
static void Rancor_Idle(void)
{
	NPCS.NPCInfo->localState = LSTATE_CLEAR;

	//If we have somewhere to go, then do that
	if (UpdateGoal())
	{
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}
}

static qboolean Rancor_CheckRoar(gentity_t* self)
{
	if (!self->wait)
	{
		//haven't ever gotten mad yet
		self->wait = 1; //do this only once
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		TIMER_Set(self, "rageTime", self->client->ps.SHR_legsAnimTimer);
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Rancor_Patrol
-------------------------
*/
static void Rancor_Patrol(void)
{
	NPCS.NPCInfo->localState = LSTATE_CLEAR;

	//If we have somewhere to go, then do that
	if (UpdateGoal())
	{
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}

	if (NPC_CheckEnemyExt(qtrue) == qfalse)
	{
		Rancor_Idle();
		return;
	}
	Rancor_CheckRoar(NPCS.NPC);
	TIMER_Set(NPCS.NPC, "lookForNewEnemy", Q_irand(5000, 15000));
}

/*
-------------------------
Rancor_Move
-------------------------
*/
static void Rancor_Move(void)
{
	if (NPCS.NPCInfo->localState != LSTATE_WAITING)
	{
		NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;
		NPCS.NPCInfo->goalRadius = NPCS.NPC->SHR_maxs[0] + MIN_DISTANCE * Rancor_Scale(0); // just get us within combat range
		//FIXME: for some reason, if NPC_MoveToGoal fails, it sets my angles to my lastPathAngles, which I don't want
		const float sav_yaw = NPCS.NPCInfo->desiredYaw;

		const SHR_bool sav_walking = !!(NPCS.ucmd.buttons & BUTTON_WALKING);
		if (!NPC_MoveToGoal(qtrue))
		{
#ifndef SP_GAME
			NPCS.NPCInfo->consecutiveBlockedMoves++;
#endif
			//can't macro-nav, just head right for him
			//FIXME: if something in the way that's not the world, set blocked ent
			vec3_t dest = { 0 };
			VectorCopy(NPCS.NPCInfo->goalEntity->SHR_currentOrigin, dest);
			if (Rancor_CheckAhead(dest))
			{
				//use our temp move straight to goal check
				if (!sav_walking)
				{
					NPCS.ucmd.buttons &= ~BUTTON_WALKING; // Unset from MoveToGoal()
				}
				STEER_Activate(NPCS.NPC);
				STEER_Seek(NPCS.NPC, dest, 0.0f, 1.0f, 0.0f);
				STEER_AvoidCollisions(NPCS.NPC, NULL);
				STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
			}
			else
			{
				//all else fails, look at him
				//	gi.Printf("Fail\n");
				NPCS.NPCInfo->lockedDesiredYaw = NPCS.NPCInfo->desiredYaw = sav_yaw;

				if (!NPCS.NPCInfo->blockedEntity && NPCS.NPC->enemy && SHR_InPVS(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->enemy->SHR_currentOrigin))
				{
					//nothing to destroy?  just go straight at goal dest
					qboolean horz_close = qfalse;

					if (!sav_walking)
					{
						NPCS.ucmd.buttons &= ~BUTTON_WALKING; // Unset from MoveToGoal()
					}

					if (DistanceHorizontal(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin) < NPCS.NPC->SHR_maxs[0] + MIN_DISTANCE
						* Rancor_Scale(0))
					{
						//close, just look at him
						horz_close = qtrue;
						NPC_FaceEnemy(qtrue);
					}
					else
					{
						//try to move  towards him
						STEER_Activate(NPCS.NPC);
						STEER_Seek(NPCS.NPC, dest, 0.0f, 1.0f, 0.0f);
						STEER_AvoidCollisions(NPCS.NPC, NULL);
						STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
					}
					//let him know he should attack at random out of frustration?
					if (NPCS.NPCInfo->goalEntity == NPCS.NPC->enemy)
					{
						if (TIMER_Done(NPCS.NPC, "attacking")
							&& TIMER_Done(NPCS.NPC, "frustrationAttack"))
						{
							const float enemyDist = Distance(dest, NPCS.NPC->SHR_currentOrigin);
							if ((!horz_close || !Q_irand(0, 5))
								&& Q_irand(0, 1))
							{
								Rancor_Attack(enemyDist, qtrue, qfalse);
							}
							else
							{
								Rancor_Attack(enemyDist, qfalse, qfalse);
							}
							if (horz_close)
							{
								TIMER_Set(NPCS.NPC, "frustrationAttack", Q_irand(2000, 5000));
							}
							else
							{
								TIMER_Set(NPCS.NPC, "frustrationAttack", Q_irand(5000, 15000));
							}
						}
					}
				}
			}
		}
#ifndef SP_GAME
		else
		{
			NPCS.NPCInfo->consecutiveBlockedMoves = 0;
		}
#endif
	}
}

extern qboolean G_DoDismemberment(gentity_t* self, vec3_t point, int mod, int hit_loc,
	qboolean force);

void Rancor_DropVictim(gentity_t* self)
{
	// ----------------------------------------------------------------------
	// Safety: validate self
	// ----------------------------------------------------------------------
	if (!self)
	{
#ifndef SP_GAME
		Com_Printf("Rancor_DropVictim ERROR: self == NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// If no activator, nothing to drop
	// ----------------------------------------------------------------------
	if (self->activator == NULL)
	{
		self->count = 0;
#endif
		return;
	}

	gentity_t* victim = self->activator;

#ifdef SP_GAME
	if (victim)
	{
		// Clear EF_HELD_BY_RANCOR
		if (victim->client)
		{
			victim->client->ps.eFlags &= ~EF_HELD_BY_RANCOR;
		}

		// Break reciprocal link
		victim->activator = NULL;

		// Victim is dead?
		if (victim->health <= 0)
		{
			if (victim->s.number != 0)
			{
#else
	// ----------------------------------------------------------------------
	// Clear client-held flags if client exists
	// ----------------------------------------------------------------------
	if (victim->client)
	{
		victim->client->ps.eFlags2 &= ~EF2_HELD_BY_MONSTER;
		victim->client->ps.hasLookTarget = qfalse;
		victim->client->ps.lookTarget = ENTITYNUM_NONE;

		victim->client->ps.viewangles[ROLL] = 0;
		SetClientViewAngle(victim, victim->client->ps.viewangles);

		victim->r.currentAngles[PITCH] = 0;
		victim->r.currentAngles[ROLL] = 0;
		G_SetAngles(victim, victim->r.currentAngles);
	}

	// ----------------------------------------------------------------------
	// Handle dead victim
	// ----------------------------------------------------------------------
	if (victim->health <= 0)
	{
#endif
		// Never free player
		if (self->count == 1)
		{
			// In hand → just drop them
			if (victim->client)
			{
				victim->client->ps.SHR_legsAnimTimer = 0;
				victim->client->ps.SHR_torsoAnimTimer = 0;
			}
		}
		else
		{
#ifdef SP_GAME
			G_FreeEntity(victim);
		}
	}
	else
	{
		// NPC corpse
		victim->s.eFlags |= EF_NODRAW;
#endif
		// corpse inside Rancor → hide it
		if (victim->client)
		{
			victim->client->ps.eFlags |= EF_NODRAW;
		}

#ifdef SP_GAME
		victim->clipmask &= ~CONTENTS_BODY;
#endif
	}
			}
		else
		{
			// Victim is alive
			if (victim->NPC)
			{
				// Resume thinking
				victim->NPC->nextBStateThink = level.time;
			}

			// Clear anim timers so they fall naturally
			if (victim->client)
			{
				victim->client->ps.SHR_legsAnimTimer = 0;
				victim->client->ps.SHR_torsoAnimTimer = 0;
			}
			}

			// If the dropped victim was the current enemy, clear it
			if (self->enemy == victim)
			{
				self->enemy = NULL;
			}

			// If victim was the player, apply attack debounce
			if (SHR_IsPlayer(victim))
			{
#ifdef SP_GAME
				TIMER_Set(self, "attackDebounce",
					Q_irand(2000, 4000 + (2 - SHR_SPSKILL) * 2000));
			}

			self->activator = NULL;
		}

		// Reset grab state
		self->count = 0;
	}
#else
				TIMER_Set(self,
					"attackDebounce",
					Q_irand(1000, 2000 + (2 - SHR_SPSKILL_MAX2) * 2000));
}

			// ----------------------------------------------------------------------
			// Final cleanup
			// ----------------------------------------------------------------------
			self->activator = NULL;
			self->count = 0;
}
#endif

static void Rancor_Swing(const int bolt_index, const qboolean try_grab)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT ? 200 : 88;
	const float radius_squared = radius * radius;
	vec3_t bolt_org = { 0 };
	vec3_t origin_up = { 0 };

	VectorCopy(NPCS.NPC->SHR_currentOrigin, origin_up);
	origin_up[2] += NPCS.NPC->SHR_maxs[2] * 0.75f;

	const int num_ents = NPC_GetEntsNearBolt(radius_ents, radius, bolt_index, bolt_org);

	{
		//attacking a breakable brush
		//HMM... maybe always do this?
		//if bolt_org inside a breakable brush, damage it
		trace_t trace = { qfalse };
		SHR_Trace(&trace, NPCS.NPC->pos3, vec3_origin, vec3_origin, bolt_org, NPCS.NPC->s.number, CONTENTS_SOLID | CONTENTS_BODY);
#if defined SP_GAME && !defined FINAL_BUILD
		if (SHR_CVAR(g_bobaDebug).integer > 0)
		{
			G_DebugLine(NPCS.NPC->pos3, bolt_org, 1000, 0x000000ff);
		}
#endif
		//remember pos3 for the trace from last hand pos to current hand pos next time
		VectorCopy(bolt_org, NPCS.NPC->pos3);
		//FIXME: also do a trace TO the bolt from where we are...?
		if (SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
		{
			G_Damage(&g_entities[trace.entityNum], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, 100, 0, MOD_MELEE);
		}
		else
		{
			//fuck, do an actual line trace, I guess...
			SHR_Trace(&trace, origin_up, vec3_origin, vec3_origin, bolt_org, NPCS.NPC->s.number, CONTENTS_SOLID | CONTENTS_BODY);
#if defined SP_GAME && !defined FINAL_BUILD
			if (SHR_CVAR(g_bobaDebug).integer > 0)
			{
				G_DebugLine(origin_up, bolt_org, 1000, 0x000000ff);
			}
#endif
			if (SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
			{
				G_Damage(&g_entities[trace.entityNum], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, 200, 0, MOD_MELEE);
			}
		}
	}

	for (int i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i] == NPCS.NPC)
		{
			//Skip the rancor ent
			continue;
		}

		if (radius_ents[i]->client == NULL)
		{
			//must be a client
			continue;
		}

		if (SHR_HELD_BY_RANCOR_OR_WAMPA(radius_ents[i]))
		{
			//can't be one already being held
			continue;
		}

		if (radius_ents[i]->s.eFlags & EF_NODRAW)
		{
			//not if invisible
			continue;
		}

		if (radius_ents[i]->client->noclip)
		{
			// (2026-12-21) a player in noclip goes through everything: neither grabbed nor thrown (as SP's force
			// powers leave him alone, wp_saber.cpp)
			continue;
		}
		/*
		if ( !radius_ents[i]->contents )
		{//not if non-solid
			continue;
		}
		*/

		if (DistanceSquared(radius_ents[i]->SHR_currentOrigin, bolt_org) <= radius_squared)
		{
			if (!SHR_inPVS(radius_ents[i]->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin))
			{
				//don't grab anything that's in another PVS
				continue;
			}
			if (try_grab
				//&& !skipGrab
				&& NPCS.NPC->count != 1
				//don't have one in hand or in mouth already - FIXME: allow one in hand and any number in mouth!
				&& radius_ents[i]->client->NPC_class != CLASS_RANCOR
				&& radius_ents[i]->client->NPC_class != CLASS_GALAKMECH
				&& radius_ents[i]->client->NPC_class != CLASS_ATST
				&& radius_ents[i]->client->NPC_class != CLASS_GONK
				&& radius_ents[i]->client->NPC_class != CLASS_R2D2
				&& radius_ents[i]->client->NPC_class != CLASS_R5D2
				&& radius_ents[i]->client->NPC_class != CLASS_MARK1
				&& radius_ents[i]->client->NPC_class != CLASS_MARK2
				&& radius_ents[i]->client->NPC_class != CLASS_MOUSE
				&& radius_ents[i]->client->NPC_class != CLASS_PROBE
				&& radius_ents[i]->client->NPC_class != CLASS_SEEKER
				&& radius_ents[i]->client->NPC_class != CLASS_REMOTE
				&& radius_ents[i]->client->NPC_class != CLASS_SENTRY
				&& radius_ents[i]->client->NPC_class != CLASS_INTERROGATOR
#ifndef SP_GAME
				&& radius_ents[i]->client->NPC_class != CLASS_DROIDEKA
#endif
				&& radius_ents[i]->client->NPC_class != CLASS_VEHICLE)
			{
				//grab
				if (NPCS.NPC->count == 2)
				{
					//have one in my mouth, remove him
					TIMER_Remove(NPCS.NPC, "clearGrabbed");
					Rancor_DropVictim(NPCS.NPC);
				}
				NPCS.NPC->enemy = radius_ents[i]; //make him my new best friend
#ifdef SP_GAME
				radius_ents[i]->client->ps.eFlags |= EF_HELD_BY_RANCOR;
				//FIXME: this makes it so that the victim can't hit us with shots!  Just use activator or something
				radius_ents[i]->activator = NPCS.NPC;
				// kind of dumb, but when we are locked to the Rancor, we are owned by it.
#else
				radius_ents[i]->client->ps.eFlags2 |= EF2_HELD_BY_MONSTER;
				radius_ents[i]->client->ps.hasLookTarget = qtrue;
				radius_ents[i]->client->ps.lookTarget = NPCS.NPC->s.number;
#endif
				NPCS.NPC->activator = radius_ents[i]; //remember him
				NPCS.NPC->count = 1; //in my hand
				//wait to attack
				TIMER_Set(NPCS.NPC, "attacking", NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(500, 2500));
#ifdef SP_GAME
				if (radius_ents[i]->health > 0)
				{
					//do pain on enemy
					GEntity_PainFunc(radius_ents[i], NPCS.NPC, NPCS.NPC, radius_ents[i]->SHR_currentOrigin, 0, MOD_CRUSH);
				}
				else if (radius_ents[i]->client)
				{
#else
				if (radius_ents[i]->health > 0 && radius_ents[i]->pain)
				{
					//do pain on enemy
					radius_ents[i]->pain(radius_ents[i], NPCS.NPC, 100);
				}
				else if (radius_ents[i]->client)
				{
					radius_ents[i]->client->ps.forceHandExtend = HANDEXTEND_NONE;
					radius_ents[i]->client->ps.forceHandExtendTime = 0;
#endif
					NPC_SetAnim(radius_ents[i], SETANIM_BOTH, BOTH_SWIM_IDLE1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				}
			else
			{
				//smack
				SHR_Sound(radius_ents[i], G_SoundIndex("sound/chars/rancor/swipehit.wav"));
				//actually push the enemy
				vec3_t push_dir = { 0 };
				if (NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL
					&& radius_ents[i]->s.number >= MAX_CLIENTS)
				{
					G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, radius_ents[i]->health + 1000,
						DAMAGE_NO_KNOCKBACK | DAMAGE_NO_PROTECTION, MOD_MELEE);
				}
				vec3_t angs = { 0 };
				VectorCopy(NPCS.NPC->client->ps.viewangles, angs);
				angs[YAW] += Q_flrand(25, 50);
				angs[PITCH] = Q_flrand(-25, -15);
				AngleVectors(angs, push_dir, NULL, NULL);
				if (radius_ents[i]->client->NPC_class != CLASS_RANCOR
					&& radius_ents[i]->client->NPC_class != CLASS_ATST
					&& !(radius_ents[i]->flags & FL_NO_KNOCKBACK))
				{
					G_Throw(radius_ents[i], push_dir, 250);
					if (radius_ents[i]->health > 0)
					{
						//do pain on enemy
						G_Knockdown(radius_ents[i], NPCS.NPC, push_dir, 100, qtrue);
					}
				}
			}
			}
		}
	}

static void Rancor_Smash(void)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT ? 256 : 128;
	const float half_rad_squared = radius / 2 * (radius / 2);
	const float radius_squared = radius * radius;
	vec3_t bolt_org = { 0 };

	AddSoundEvent(NPCS.NPC, NPCS.NPC->SHR_currentOrigin, 512, AEL_DANGER, qfalse, qtrue);

	const int num_ents = NPC_GetEntsNearBolt(radius_ents, radius, NPCS.NPC->SHR_handLBolt, bolt_org);

	{
		//attacking a breakable brush
		//HMM... maybe always do this?
		//if bolt_org inside a breakable brush, damage it
		trace_t trace = { qfalse };
		SHR_Trace(&trace, bolt_org, vec3_origin, vec3_origin, NPCS.NPC->pos3, NPCS.NPC->s.number, CONTENTS_SOLID | CONTENTS_BODY);
#if defined SP_GAME && !defined FINAL_BUILD
		if (SHR_CVAR(g_bobaDebug).integer > 0)
		{
			G_DebugLine(NPCS.NPC->pos3, bolt_org, 1000, 0x000000ff);
		}
#endif
		//remember pos3 for the trace from last hand pos to current hand pos next time
		VectorCopy(bolt_org, NPCS.NPC->pos3);
		//FIXME: also do a trace TO the bolt from where we are...?
		if (SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
		{
			G_Damage(&g_entities[trace.entityNum], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, 200, 0, MOD_MELEE);
		}
		else
		{
			//fuck, do an actual line trace, I guess...
			SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, vec3_origin, vec3_origin, bolt_org, NPCS.NPC->s.number,
				CONTENTS_SOLID | CONTENTS_BODY);
#if defined SP_GAME && !defined FINAL_BUILD
			if (SHR_CVAR(g_bobaDebug).integer > 0)
			{
				G_DebugLine(NPCS.NPC->SHR_currentOrigin, bolt_org, 1000, 0x000000ff);
			}
#endif
			if (SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
			{
				G_Damage(&g_entities[trace.entityNum], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, 200, 0, MOD_MELEE);
			}
		}
	}

	for (int i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i] == NPCS.NPC)
		{
			//Skip the rancor ent
			continue;
		}

		if (radius_ents[i]->client == NULL)
		{
			//must be a client
			if (SHR_EntIsBreakable(radius_ents[i]->s.number, NPCS.NPC))
			{
				//damage breakables within range, but not as much
				if (!Q_irand(0, 1))
				{
					G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin, 100, 0, MOD_MELEE);
				}
			}
			continue;
		}

		if (SHR_HELD_BY_RANCOR(radius_ents[i]))
		{
			//can't be one being held
			continue;
		}

		if (radius_ents[i]->s.eFlags & EF_NODRAW)
		{
			//not if invisible
			continue;
		}

		const float dist_sq = DistanceSquared(radius_ents[i]->SHR_currentOrigin, bolt_org);
		if (dist_sq <= radius_squared)
		{
			if (dist_sq < half_rad_squared)
			{
				//close enough to do damage, too
				SHR_Sound(radius_ents[i], G_SoundIndex("sound/chars/rancor/swipehit.wav"));
				if (NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL
					&& radius_ents[i]->s.number >= MAX_CLIENTS)
				{
					G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, bolt_org, radius_ents[i]->health + 1000,
						DAMAGE_NO_KNOCKBACK | DAMAGE_NO_PROTECTION, MOD_MELEE);
				}
				else if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT) //FIXME: a flag or something would be better
				{
					//more damage
					G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin, Q_irand(40, 55),
						DAMAGE_NO_KNOCKBACK, MOD_MELEE);
				}
				else
				{
					G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin, Q_irand(10, 25),
						DAMAGE_NO_KNOCKBACK, MOD_MELEE);
				}
			}
			if (radius_ents[i]->health > 0
				&& radius_ents[i]->client
				&& radius_ents[i]->client->NPC_class != CLASS_RANCOR
				&& radius_ents[i]->client->NPC_class != CLASS_ATST)
			{
				if (dist_sq < half_rad_squared
					|| radius_ents[i]->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//within range of my fist or withing ground-shaking range and not in the air
					if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
					{
						G_Knockdown(radius_ents[i], NPCS.NPC, vec3_origin, 500, qtrue);
					}
					else
					{
						G_Knockdown(radius_ents[i], NPCS.NPC, vec3_origin, Q_irand(200, 350), qtrue);
					}
				}
			}
		}
	}
}

static void Rancor_Bite(void)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = 100;
	const float radius_squared = radius * radius;
	vec3_t bolt_org = { 0 };

#ifdef SP_GAME
	const int num_ents = NPC_GetEntsNearBolt(radius_ents, radius, NPCS.NPC->gutBolt, bolt_org);
#else
	const int num_ents = NPC_GetEntsNearBolt(radius_ents, radius, NPCS.NPC->client->renderInfo.crotchBolt, bolt_org);
#endif

	for (int i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i] == NPCS.NPC)
		{
			//Skip the rancor ent
			continue;
		}

		if (radius_ents[i]->client == NULL)
		{
			//must be a client
			continue;
		}

		if (SHR_HELD_BY_RANCOR(radius_ents[i]))
		{
			//can't be one already being held
			continue;
		}

		if (radius_ents[i]->s.eFlags & EF_NODRAW)
		{
			//not if invisible
			continue;
		}

		if (DistanceSquared(radius_ents[i]->SHR_currentOrigin, bolt_org) <= radius_squared)
		{
			if (NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL
				&& radius_ents[i]->s.number >= MAX_CLIENTS)
			{
				G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin,
					radius_ents[i]->health + 1000, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_PROTECTION, MOD_MELEE);
			}
			else if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
			{
				//more damage
				G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin, Q_irand(35, 50),
					DAMAGE_NO_KNOCKBACK, MOD_MELEE);
			}
			else
			{
				G_Damage(radius_ents[i], NPCS.NPC, NPCS.NPC, vec3_origin, radius_ents[i]->SHR_currentOrigin, Q_irand(15, 30),
					DAMAGE_NO_KNOCKBACK, MOD_MELEE);
			}
			if (radius_ents[i]->health <= 0 && radius_ents[i]->client)
			{
				//killed them, chance of dismembering
				if (!Q_irand(0, 1))
				{
					//bite something off
#ifdef SP_GAME
					int hit_loc = 0;
					if (SHR_CVAR(g_dismemberment).integer < 3)
					{
						hit_loc = Q_irand(HL_BACK_RT, HL_HAND_LT);
					}
					else
					{
						hit_loc = Q_irand(HL_WAIST, HL_HEAD);
					}
#else
					const int hit_loc = Q_irand(G2_MODELPART_HEAD, G2_MODELPART_RLEG);
#endif
					if (hit_loc == SHR_HL_HEAD)
					{
						NPC_SetAnim(radius_ents[i], SETANIM_BOTH, BOTH_DEATH17,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (hit_loc == SHR_HL_WAIST)
					{
						NPC_SetAnim(radius_ents[i], SETANIM_BOTH, BOTH_DEATHBACKWARD2,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					//FIXME: the limb should just disappear, cuz I ate it
#ifdef SP_GAME
					radius_ents[i]->client->dismembered = false;
					G_DoDismemberment(radius_ents[i], radius_ents[i]->SHR_currentOrigin, MOD_SABER, hit_loc, qtrue);
#else
					G_Dismember(radius_ents[i], NPCS.NPC, radius_ents[i]->r.currentOrigin, hit_loc);
#endif
				}
			}
			SHR_Sound(radius_ents[i], G_SoundIndex("sound/chars/rancor/chomp.wav"));
		}
	}
}

//------------------------------
void Rancor_Attack(const float distance, const qboolean do_charge, const qboolean aim_at_blocked_entity)
{
#ifdef SP_GAME
	if (!NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}

	// Must have an enemy for most attacks
	gentity_t* enemy = NPCS.NPC->enemy;
	if (!enemy || !enemy->inuse)
	{
		return;
	}
#endif

	// --- PRIMARY ATTACK DECISION -----------------------------------------------------

	if (!TIMER_Exists(NPCS.NPC, "attacking") && TIMER_Done(NPCS.NPC, "attackDebounce"))
	{
#ifdef SP_GAME
		// Holding a victim in mouth
		if (NPCS.NPC->count == 1 && NPCS.NPC->activator)
		{
#else
		if (NPCS.NPC->count == 2 && NPCS.NPC->activator)
		{
		}
		else if (NPCS.NPC->count == 1 && NPCS.NPC->activator)
		{
			//holding enemy
#endif
			gentity_t* victim = NPCS.NPC->activator;

			if ((!(NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL) || victim->s.number < MAX_CLIENTS) &&
				victim->health > 0 &&
				Q_irand(0, 1))
			{
				// Quick bite
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ATTACK1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attack_dmg", 450);
			}
			else
			{
				// Full eat
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ATTACK3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attack_dmg", 900);

				//Make victim scream in fright
				if (victim->health > 0 && victim->client)
				{
					G_AddEvent(victim, Q_irand(EV_DEATH1, EV_DEATH3), 0);
					NPC_SetAnim(victim, SETANIM_TORSO, BOTH_FALLDEATH1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

					if (victim->NPC)
					{
						//no more thinking for you
						TossClientItems(NPCS.NPC);
						victim->NPC->nextBStateThink = Q3_INFINITE;
					}
				}
			}
		}
		// Charge attack
#ifdef SP_GAME
		else if (enemy->health > 0 && do_charge)
		{
#else
		else if (NPCS.NPC->enemy->health > 0 && do_charge)
		{
#endif
			//charge
			if (!Q_irand(0, 3))
			{
				// Charge smash
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ATTACK5, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attack_dmg", 1250);

#ifdef SP_GAME
				if (enemy->s.number == 0)
				{
#else
				if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
				{
#endif
					//don't attack the player again for a bit
					TIMER_Set(NPCS.NPC, "attackDebounce",
						NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(2000, 4000 + (2 - SHR_SPSKILL) * 2000));
				}
				}
			else if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
			{
				// Breath attack
				int breathAnim = BOTH_ATTACK4;
				gentity_t* check_ent = NULL;
				vec3_t center = { 0 };

#ifdef SP_GAME
				if (enemy && enemy->inuse)
				{
					check_ent = enemy;
					VectorCopy(enemy->SHR_currentOrigin, center);
#else
				if (NPCS.NPC->enemy && NPCS.NPC->enemy->inuse)
				{
					check_ent = NPCS.NPC->enemy;
					VectorCopy(NPCS.NPC->enemy->r.currentOrigin, center);
#endif
				}
				else if (NPCS.NPCInfo->blockedEntity && NPCS.NPCInfo->blockedEntity->inuse)
				{
					check_ent = NPCS.NPCInfo->blockedEntity;

					if (VectorCompare(NPCS.NPCInfo->blockedEntity->s.origin, vec3_origin))
					{
#ifdef SP_GAME
						VectorAdd(NPCS.NPCInfo->blockedEntity->SHR_mins, NPCS.NPCInfo->blockedEntity->SHR_maxs, center);
#else
						VectorAdd(NPCS.NPCInfo->blockedEntity->r.absmin, NPCS.NPCInfo->blockedEntity->r.absmax, center);
#endif
						VectorScale(center, 0.5f, center);
					}
					else
					{
						VectorCopy(NPCS.NPCInfo->blockedEntity->s.origin, center);
					}
				}

				if (check_ent)
				{
					float z_rel = center[2] - NPCS.NPC->SHR_currentOrigin[2];
					if (z_rel >= 128.0f * Rancor_Scale(2))
					{
						breathAnim = BOTH_ATTACK7;
					}
					else if (z_rel >= 64.0f * Rancor_Scale(2))
					{
						breathAnim = BOTH_ATTACK6;
					}
				}

				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, breathAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

#ifdef SP_GAME
				G_PlayEffect(G_EffectIndex("mrancor/breath"), NPCS.NPC->playerModel, NPCS.NPC->gutBolt, NPCS.NPC->s.number,
					NPCS.NPC->SHR_currentOrigin, NPCS.NPC->client->ps.SHR_legsAnimTimer - 500, qfalse);
#endif

				TIMER_Set(NPCS.NPC, "breathAttack", NPCS.NPC->client->ps.SHR_legsAnimTimer - 500);
#ifdef SP_GAME
				SHR_SoundOnEnt(NPCS.NPC, CHAN_WEAPON, "sound/chars/rancor/breath_start.wav");
#else
				TIMER_Set(NPCS.NPC, "breathFx", 0);
				G_SoundOnEnt(NPCS.NPC, CHAN_WEAPON, "sound/chars/rancor/breath_start.wav");
#endif
				NPCS.NPC->s.loopSound = G_SoundIndex("sound/chars/rancor/breath_loop.wav");

#ifdef SP_GAME
				if (enemy->s.number == 0)
				{
#else
				if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
				{
#endif
					//don't attack the player again for a bit
					TIMER_Set(NPCS.NPC, "attackDebounce",
						NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(2000, 4000 + (2 - SHR_SPSKILL) * 2000));
				}
				}
			else
			{
#ifdef SP_GAME
				// Standard charge
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_MELEE2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attack_dmg", 1250);

				vec3_t fwd = { 0 };
				const vec3_t yaw_ang = { 0, NPCS.NPC->client->ps.viewangles[YAW], 0 };
#else
				//charge
				vec3_t fwd = { 0 }, yaw_ang = { 0 };
				VectorSet(yaw_ang, 0, NPCS.NPC->client->ps.viewangles[YAW], 0);
#endif
				AngleVectors(yaw_ang, fwd, NULL, NULL);

				VectorScale(fwd, distance * 1.5f, NPCS.NPC->client->ps.velocity);
				NPCS.NPC->client->ps.velocity[2] = 150;
				NPCS.NPC->client->ps.groundEntityNum = ENTITYNUM_NONE;

#ifdef SP_GAME
				if (enemy->s.number == 0)
				{
#else
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_MELEE2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attack_dmg", 1250);

				if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
				{
#endif
					//don't attack the player again for a bit
					TIMER_Set(NPCS.NPC, "attackDebounce",
						NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(2000, 4000 + (2 - SHR_SPSKILL) * 2000));
				}
				}
			}
		// Smash
		else if (!Q_irand(0, 1))
		{
			//smash
			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_MELEE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			TIMER_Set(NPCS.NPC, "attack_dmg", 900);
			VectorCopy(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->pos3); // (SP: the hand's sweep for breakables starts here)
		}
		// Grab attack
		else if ((NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT) ||
			distance >= NPCS.NPC->SHR_maxs[0] + MIN_DISTANCE * Rancor_Scale(0) - 64.0f)
		{
			int grab_anim = BOTH_ATTACK2;
			gentity_t* check_ent = NULL;
			vec3_t center = { 0 };
#ifndef SP_GAME
			gentity_t* enemy = NPCS.NPC->enemy;
#endif

			if ((!aim_at_blocked_entity || !NPCS.NPCInfo->blockedEntity) && enemy && enemy->inuse)
			{
				check_ent = enemy;
				VectorCopy(enemy->SHR_currentOrigin, center);
			}
			else if (NPCS.NPCInfo->blockedEntity && NPCS.NPCInfo->blockedEntity->inuse)
			{
				check_ent = NPCS.NPCInfo->blockedEntity;
				//if it has an origin brush, use it...
				if (VectorCompare(NPCS.NPCInfo->blockedEntity->s.origin, vec3_origin))
				{
					VectorAdd(NPCS.NPCInfo->blockedEntity->SHR_mins, NPCS.NPCInfo->blockedEntity->SHR_maxs, center);
					VectorScale(center, 0.5f, center);
				}
				else
				{
					//use origin brush as center
					VectorCopy(NPCS.NPCInfo->blockedEntity->s.origin, center);
				}
			}

			if (check_ent)
			{
				float z_rel = center[2] - NPCS.NPC->SHR_currentOrigin[2];
				if (z_rel >= 128.0f * Rancor_Scale(2))
				{
					grab_anim = BOTH_ATTACK11;
				}
				else if (z_rel >= 64.0f * Rancor_Scale(2))
				{
					grab_anim = BOTH_ATTACK10;
				}
			}

			NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, grab_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			TIMER_Set(NPCS.NPC, "attack_dmg", 800);

#ifdef SP_GAME
			if (enemy->s.number == 0)
			{
#else
			if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
			{
#endif
				//don't attack the player again for a bit
				TIMER_Set(NPCS.NPC, "attackDebounce",
					NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(2000, 4000 + (2 - SHR_SPSKILL) * 2000));
			}
			//init pos3 for the trace from last hand pos to current hand pos
			VectorCopy(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->pos3);
			}
		else
		{
			// Back up
			NPCS.ucmd.forwardmove = -64;
			return;
		}

		TIMER_Set(NPCS.NPC, "attacking", NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_flrand(0.0f, 1.0f) * 200);
		}

#ifndef SP_GAME
	// Need to do delayed damage since the attack animations encapsulate multiple mini-attacks

	// (2026-12-04) the victim he holds, kept for the whole damage step: killing him (G_Damage) lets go of him and
	// clears NPC->activator - the chomp sound after it then read a NULL entity and the MP server crashed (a rancor
	// map, players joining / a bot kicked). The kill uses the victim's own health (NPC->enemy may be someone else or NULL).
	gentity_t* const victim = NPCS.NPC->activator;
#endif

	// --- DAMAGE WINDOWS --------------------------------------------------------------

	if (TIMER_Done2(NPCS.NPC, "attack_dmg", qtrue))
	{
#ifdef SP_GAME
		float player_dist = 0.0f;
#else
		vec3_t player_dist = { 0 };
#endif

		switch (NPCS.NPC->client->ps.legsAnim)
		{
		case BOTH_MELEE1:
			Rancor_Smash();
#ifdef SP_GAME
			player_dist = NPC_EntRangeFromBolt(player, NPCS.NPC->handLBolt);

			if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
			{
				if (player_dist < 512)
				{
					CGCam_Shake(1.0f * player_dist / 256.0f, 1000);
				}
			}
			else
			{
				if (player_dist < 256)
				{
					CGCam_Shake(1.0f * player_dist / 128.0f, 1000);
				}
			}
#else
			G_GetBoltPosition(NPCS.NPC, NPCS.NPC->client->renderInfo.handLBolt, player_dist, 0);
			CGCam_BlockShakeMP(player_dist, NULL, 0.25f, 100);
#endif
			break;

		case BOTH_MELEE2:
			Rancor_Bite();
			TIMER_Set(NPCS.NPC, "attack_dmg2", 450);
#ifdef SP_GAME
			break;

		case BOTH_ATTACK1:
			if (NPCS.NPC->count == 1 && NPCS.NPC->activator)
			{
				gentity_t* victim = NPCS.NPC->activator;
#else
			CGCam_BlockShakeMP(player_dist, NULL, 0.25f, 100);
			break;
		case BOTH_ATTACK1:
			if (NPCS.NPC->count == 1 && victim)
			{
#endif
				if ((NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL) && victim->s.number >= MAX_CLIENTS)
				{
					G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->SHR_currentOrigin,
						victim->health + 1000,
						DAMAGE_NO_KNOCKBACK | DAMAGE_NO_PROTECTION, MOD_MELEE);
				}
				else if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
				{
					G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->SHR_currentOrigin,
						Q_irand(55, 70), DAMAGE_NO_KNOCKBACK, MOD_MELEE);
				}
				else
				{
					G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->SHR_currentOrigin,
						Q_irand(25, 40), DAMAGE_NO_KNOCKBACK, MOD_MELEE);
				}

				if (victim->health <= 0)
				{
#ifdef SP_GAME
					if (SHR_CVAR(g_dismemberment).integer >= 3)
					{
						victim->client->dismembered = qfalse;
						G_DoDismemberment(victim, victim->SHR_currentOrigin, MOD_SABER, HL_HEAD, qtrue);
					}
#else
					//killed him
					//make it look like we bit his head off
					G_Dismember(victim, NPCS.NPC, victim->r.currentOrigin, G2_MODELPART_HEAD);
					if (victim->client) victim->client->ps.forceHandExtend = HANDEXTEND_NONE;
					if (victim->client) victim->client->ps.forceHandExtendTime = 0;
#endif

					NPC_SetAnim(victim, SETANIM_BOTH, BOTH_SWIM_IDLE1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}

				SHR_Sound(victim, G_SoundIndex("sound/chars/rancor/chomp.wav"));
			}
			break;

		case BOTH_ATTACK2:
		case BOTH_ATTACK10:
		case BOTH_ATTACK11:
			//try to grab
			Rancor_Swing(NPCS.NPC->SHR_handRBolt, qtrue);
#ifdef SP_GAME
			break;

		case BOTH_ATTACK3:
			if (NPCS.NPC->count == 1 && NPCS.NPC->activator)
			{
				gentity_t* victim = NPCS.NPC->activator;

				if (victim->client)
				{
					victim->client->dismembered = qfalse;
					G_DoDismemberment(victim, enemy->SHR_currentOrigin, MOD_SABER, HL_WAIST, qtrue);
				}

				G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->SHR_currentOrigin,
					enemy->health + 1000,
					DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
					MOD_MELEE, HL_NONE);

				if (victim->client)
				{
#else
			G_Sound(NPCS.NPC->activator ? NPCS.NPC->activator : NPCS.NPC, CHAN_AUTO, G_SoundIndex(va("sound/chars/rancor/swipe%d.wav", Q_irand(1, 3)))); // (2026-12-04) no one grabbed: activator is NULL
			break;
		case BOTH_ATTACK3:
			if (NPCS.NPC->count == 1 && victim)
			{
				//cut in half
				if (victim->client)
				{
					G_Dismember(victim, NPCS.NPC, victim->r.currentOrigin, G2_MODELPART_WAIST);
				}
				//KILL
				G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->r.currentOrigin, victim->health + 9999, DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC, MOD_MELEE);

				if (victim->client)
				{
					if (victim->client) victim->client->ps.forceHandExtend = HANDEXTEND_NONE;
					if (victim->client) victim->client->ps.forceHandExtendTime = 0;
#endif
					NPC_SetAnim(victim, SETANIM_BOTH, BOTH_SWIM_IDLE1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}

				TIMER_Set(NPCS.NPC, "attack_dmg2", 1350);
				SHR_Sound(victim, G_SoundIndex("sound/chars/rancor/swipehit.wav"));
				G_AddEvent(victim, EV_JUMP, victim->health);
			}
			break;

#ifdef SP_GAME
		default:
			break;
#else
		default:;
#endif
				}
			}
	else if (TIMER_Done2(NPCS.NPC, "attack_dmg2", qtrue))
	{
		switch (NPCS.NPC->client->ps.legsAnim)
		{
#ifndef SP_GAME
		case BOTH_MELEE1:
			break;
#endif
		case BOTH_MELEE2:
			Rancor_Bite();
			break;

#ifdef SP_GAME
		case BOTH_ATTACK3:
			if (NPCS.NPC->count == 1 && NPCS.NPC->activator)
			{
				gentity_t* victim = NPCS.NPC->activator;
#else
		case BOTH_ATTACK1:
			break;
		case BOTH_ATTACK2:
			break;
		case BOTH_ATTACK3:
			if (NPCS.NPC->count == 1 && victim)
			{
#endif
				//swallow victim
				SHR_Sound(victim, G_SoundIndex("sound/chars/rancor/chomp.wav"));
				//FIXME: sometimes end up with a live one in our mouths?
				//just make sure they're dead
				if (victim->health > 0)
				{
#ifdef SP_GAME
					victim->client->dismembered = qfalse;
					G_DoDismemberment(victim, enemy->SHR_currentOrigin, MOD_SABER, HL_WAIST, qtrue);

					G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->SHR_currentOrigin,
						enemy->health + 1000,
						DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
						MOD_MELEE, HL_NONE);
#else
					//cut in half
					G_Dismember(victim, NPCS.NPC, victim->r.currentOrigin, G2_MODELPART_WAIST);
					//KILL
					G_Damage(victim, NPCS.NPC, NPCS.NPC, vec3_origin, victim->r.currentOrigin, victim->health + 9999, DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC, MOD_MELEE);
					if (victim->client) victim->client->ps.forceHandExtend = HANDEXTEND_NONE;
					if (victim->client) victim->client->ps.forceHandExtendTime = 0;
#endif

					NPC_SetAnim(victim, SETANIM_BOTH, BOTH_SWIM_IDLE1,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

					G_AddEvent(victim, EV_JUMP, victim->health);
#ifndef SP_GAME
				}
				if (victim->client)
				{
					victim->client->ps.eFlags |= EF_NODRAW;
#endif
				}

				NPCS.NPC->count = 2;
				TIMER_Set(NPCS.NPC, "clearGrabbed", 2600);
			}
			break;

#ifdef SP_GAME
		default:
			break;
#else
		default:;
#endif
			}
		}

	// Clear attacking flag at correct time
	TIMER_Done2(NPCS.NPC, "attacking", qtrue);
	}

//----------------------------------
static void Rancor_Combat(void)
{
	if (NPCS.NPC->count)
	{
		//holding my enemy
		NPCS.NPCInfo->enemyLastSeenTime = level.time;
		if (TIMER_Done2(NPCS.NPC, "takingPain", qtrue))
		{
			NPCS.NPCInfo->localState = LSTATE_CLEAR;
		}
		else if (NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL
			&& NPCS.NPC->activator
			&& NPCS.NPC->activator->s.number >= MAX_CLIENTS)
		{
			Rancor_Attack(0, qfalse, qfalse);
		}
		else if (NPCS.NPC->useDebounceTime >= level.time
			&& NPCS.NPC->activator)
		{
			//just sniffing the guy
			if (NPCS.NPC->useDebounceTime <= level.time + 100
				&& NPCS.NPC->client->ps.legsAnim != BOTH_HOLD_DROP)
			{
				//just about done, drop him
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_HOLD_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				TIMER_Set(NPCS.NPC, "attacking",
					NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(500, 1000) * (3 - SHR_SPSKILL));
			}
		}
		else
		{
			if (!NPCS.NPC->useDebounceTime
				&& NPCS.NPC->activator
				&& NPCS.NPC->activator->s.number < MAX_CLIENTS)
			{
				//first time I pick the player, just sniff them
				if (TIMER_Done(NPCS.NPC, "attacking"))
				{
					//ready to attack
					NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_HOLD_SNIFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifndef SP_GAME
					G_Sound(NPCS.NPC, CHAN_AUTO, G_SoundIndex(va("sound/chars/rancor/snort_%d.wav", Q_irand(1, 3))));
#endif
					NPCS.NPC->useDebounceTime = level.time + NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(500, 2000);
				}
			}
			else
			{
				Rancor_Attack(0, qfalse, qfalse);
			}
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	NPCS.NPCInfo->goalRadius = NPCS.NPC->SHR_maxs[0] + MAX_DISTANCE * Rancor_Scale(0); // just get us within combat range

	// If we cannot see our target or we have somewhere to go, then do that
	if (!SHR_ClearLOSEnt(NPCS.NPC->enemy) || UpdateGoal())
	{
		NPCS.NPCInfo->combatMove = qtrue;
		NPCS.NPCInfo->goalEntity = NPCS.NPC->enemy;

		Rancor_Move();
		return;
	}

	NPCS.NPCInfo->enemyLastSeenTime = level.time;
	// Sometimes I have problems with facing the enemy I'm attacking, so force the issue so I don't look dumb
	NPC_FaceEnemy(qtrue);

	const float distance = Distance(NPCS.NPC->SHR_currentOrigin, NPCS.NPC->enemy->SHR_currentOrigin);

	qboolean advance = distance > NPCS.NPC->SHR_maxs[0] + MIN_DISTANCE * Rancor_Scale(0) ? qtrue : qfalse;
	qboolean do_charge = qfalse;

	if (advance)
	{
		//have to get closer
#ifdef SP_GAME
		if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT
			&& (!NPCS.NPC->enemy || !NPCS.NPC->enemy->client))
		{
			//don't do breath attack vs. bbrushes
		}
		else
		{
			vec3_t yaw_only_angles = { 0, NPCS.NPC->SHR_currentAngles[YAW], 0 };
			if (NPCS.NPC->enemy->health > 0
				&& fabs(distance - 250.0f * Rancor_Scale(0)) <= 80.0f * Rancor_Scale(0)
				&& SHR_InFOVSpot(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, yaw_only_angles, 30, 30))
			{
				int chance = 9;
				if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
				{
					//higher chance of doing breath attack
					chance = 5 - SHR_SPSKILL;
				}
#else
		vec3_t yaw_only_angles = { 0 };
		VectorSet(yaw_only_angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);
		if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT && !NPCS.NPC->enemy->client)
		{
			//don't do breath attack vs. bbrushes
		}
		else if (NPCS.NPC->enemy->health > 0
			&& fabs(distance - 250.0f * Rancor_Scale(0)) <= 80.0f * Rancor_Scale(0)
			&& InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, yaw_only_angles, 30, 30))
		{
			//higher chance of doing breath attack (SP)
			const int chance = NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT ? 5 - g_npcspskill.integer : 9;
#endif
			if (!Q_irand(0, chance))
			{
				//go for the charge
				do_charge = qtrue;
				advance = qfalse;
#ifdef SP_GAME
			}
#endif
		}
			}
		}

// (the brackets as SP and the original: without them he walked on in the middle of an attack whenever the enemy
// was out of reach, and the attack's damage step was never run)
if ((advance || NPCS.NPCInfo->localState == LSTATE_WAITING) && TIMER_Done(NPCS.NPC, "attacking"))
// waiting monsters can't attack
{
	if (TIMER_Done2(NPCS.NPC, "takingPain", qtrue))
	{
		NPCS.NPCInfo->localState = LSTATE_CLEAR;
	}
	else
	{
		Rancor_Move();
	}
}
else
{
	Rancor_Attack(distance, do_charge, qfalse);
}
	}

	/*
	-------------------------
	NPC_Rancor_Pain
	-------------------------
	*/
	void NPC_Rancor_Pain(SHR_PAIN_PARAMS)
	{
		qboolean hit_by_rancor = qfalse;

		if (!self || !self->client)
		{
			return;
		}

		if (self->NPC && self->NPC->ignorePain)
		{
			return;
		}

		if (!TIMER_Done(self, "breathAttack"))
		{
			// nothing interrupts breath attack
			return;
		}

		TIMER_Remove(self, "confusionTime");

		if (other && other->client && other->client->NPC_class == CLASS_RANCOR)
		{
			hit_by_rancor = qtrue;
		}

		if (other &&
			other->inuse &&
			other != self->enemy &&
			!(other->flags & FL_NOTARGET))
		{
			int enemy_is_dead =
				(self->enemy && self->enemy->health == 0);

			int enemy_is_rancor =
				(self->enemy &&
					self->enemy->client &&
					self->enemy->client->NPC_class == CLASS_RANCOR);

			qboolean should_switch = qfalse;

			if (!self->count)
			{
				// attacked by player? (any player)
				if (other->s.number < MAX_CLIENTS && !Q_irand(0, 3))
				{
					should_switch = qtrue;
				}
				else if (!self->enemy)
				{
					should_switch = qtrue;
				}
				else if (enemy_is_dead)
				{
					should_switch = qtrue;
				}
				else if (enemy_is_rancor)
				{
					should_switch = qtrue;
				}
				else if (!Q_irand(0, 4))
				{
					// closer than current enemy?
					const float dist_other = DistanceSquared(other->SHR_currentOrigin, self->SHR_currentOrigin);
					const float dist_enemy = DistanceSquared(self->enemy->SHR_currentOrigin, self->SHR_currentOrigin);
					if (dist_other < dist_enemy)
					{
						should_switch = qtrue;
					}
				}

				if (should_switch)
				{
					// if my enemy is dead (or attacked by player) and I'm not still holding/eating someone,
					// turn on the attacker
					self->lastEnemy = self->enemy;
					G_SetEnemy(self, other);

					if (self->enemy != self->lastEnemy)
					{
						// clear this so that we only sniff the player the first time we pick them up
						self->useDebounceTime = 0;
					}

					TIMER_Set(self, "lookForNewEnemy", Q_irand(5000, 15000));

					if (hit_by_rancor)
					{
						// stay mad at this Rancor for 2–5 secs before looking for other enemies
						TIMER_Set(self, "rancorInfight", Q_irand(2000, 5000));
					}
				}
			}
		}

		int holding_live_victim = (self->count == 1 && self->activator != NULL);
		int big_damage = (Q_irand(0, 200) < damage);

		if ((hit_by_rancor || holding_live_victim || big_damage) && // hit by rancor, holding victim, or took a lot
			self->client->ps.legsAnim != BOTH_STAND1TO2 &&
			TIMER_Done(self, "takingPain"))
		{
			if (!Rancor_CheckRoar(self))
			{
				const int legsAnim = self->client->ps.legsAnim;

				if (legsAnim != BOTH_MELEE1 &&
					legsAnim != BOTH_MELEE2 &&
					legsAnim != BOTH_ATTACK2 &&
					legsAnim != BOTH_ATTACK10 &&
					legsAnim != BOTH_ATTACK11)
				{
					// can't interrupt one of the big attack anims
					if (self->health > 100 || hit_by_rancor)
					{
						TIMER_Remove(self, "attacking");

						if (self->NPC)
						{
							VectorCopy(self->NPC->lastPathAngles, self->s.angles);
						}

						if (self->count == 1)
						{
							NPC_SetAnim(self, SETANIM_BOTH, BOTH_PAIN2,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(self, SETANIM_BOTH, BOTH_PAIN1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}

						const int pain_time = self->client->ps.SHR_legsAnimTimer +
							Q_irand(0, 500 * (2 - SHR_SPSKILL_MAX2));
						TIMER_Set(self, "takingPain", pain_time);

						if (self->NPC)
						{
							self->NPC->localState = LSTATE_WAITING;
						}
					}
				}
			}
		}
	}

	static void Rancor_CheckDropVictim(void)
	{
		if (NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL
			&& NPCS.NPC->activator->s.number >= MAX_CLIENTS)
		{
			return;
		}
		const vec3_t mins = { NPCS.NPC->activator->SHR_mins[0] - 1, NPCS.NPC->activator->SHR_mins[1] - 1, 0 };
		const vec3_t maxs = { NPCS.NPC->activator->SHR_maxs[0] + 1, NPCS.NPC->activator->SHR_maxs[1] + 1, 1 };
		const vec3_t start = { NPCS.NPC->activator->SHR_currentOrigin[0], NPCS.NPC->activator->SHR_currentOrigin[1], NPCS.NPC->activator->SHR_absmin[2]
		};
		const vec3_t end = {
			NPCS.NPC->activator->SHR_currentOrigin[0], NPCS.NPC->activator->SHR_currentOrigin[1], NPCS.NPC->activator->SHR_absmax[2] - 1
		};
		trace_t trace = { qfalse };
		SHR_Trace(&trace, start, mins, maxs, end, NPCS.NPC->activator->s.number, NPCS.NPC->activator->clipmask);
		if (!trace.allsolid && !trace.startsolid && trace.fraction >= 1.0f)
		{
			Rancor_DropVictim(NPCS.NPC);
		}
	}

	static qboolean Rancor_AttackBBrush(void)
	{
		trace_t trace = { qfalse };
		vec3_t center = { 0 };
		vec3_t dir2_brush = { 0 };
		const float check_dist = 64.0f; //32.0f;

		if (VectorCompare(NPCS.NPCInfo->blockedEntity->s.origin, vec3_origin))
		{
			//no origin brush, calc center
			VectorAdd(NPCS.NPCInfo->blockedEntity->SHR_mins, NPCS.NPCInfo->blockedEntity->SHR_maxs, center);
			VectorScale(center, 0.5f, center);
		}
		else
		{
			VectorCopy(NPCS.NPCInfo->blockedEntity->s.origin, center);
		}
#ifdef SP_GAME
		if (NAVDEBUG_showCollision)
		{
			CG_DrawEdge(NPCS.NPC->SHR_currentOrigin, center, EDGE_IMPACT_POSSIBLE);
		}
#endif
		center[2] = NPCS.NPC->SHR_currentOrigin[2]; //we can't fly, so let's ignore z diff
		NPC_FacePosition(center, qfalse);
		//see if we're close to it
		VectorSubtract(center, NPCS.NPC->SHR_currentOrigin, dir2_brush);
		const float brush_size = ((NPCS.NPCInfo->blockedEntity->SHR_maxs[0] - NPCS.NPCInfo->blockedEntity->SHR_mins[0]) * 0.5f + (NPCS.NPCInfo->blockedEntity->SHR_maxs[1] - NPCS.NPCInfo->blockedEntity->SHR_mins[1]) * 0.5f) * 0.5f;
		const float dist2_brush = VectorNormalize(dir2_brush) - NPCS.NPC->SHR_maxs[0] - brush_size;
		if (dist2_brush < MIN_DISTANCE * Rancor_Scale(0))
		{
			//close enough to just hit it
			trace.fraction = 0.0f;
			trace.entityNum = NPCS.NPCInfo->blockedEntity->s.number;
		}
		else
		{
			vec3_t end = { 0 };
			VectorMA(NPCS.NPC->SHR_currentOrigin, check_dist, dir2_brush, end);
			SHR_Trace(&trace, NPCS.NPC->SHR_currentOrigin, NPCS.NPC->SHR_mins, NPCS.NPC->SHR_maxs, end, NPCS.NPC->s.number, NPCS.NPC->clipmask);
			if (trace.allsolid || trace.startsolid)
			{
				//wtf?
				NPCS.NPCInfo->blockedEntity = NULL;
				return qfalse;
			}
		}
		if (trace.fraction >= 1.0f //too far away
			|| trace.entityNum != NPCS.NPCInfo->blockedEntity->s.number) //OR blocked by something else
		{
			//keep moving towards it
			NPCS.ucmd.buttons &= ~BUTTON_WALKING; // Unset from MoveToGoal()
			STEER_Activate(NPCS.NPC);
			STEER_Seek(NPCS.NPC, center, 0.0f, 1.0f, 0.0f);
			STEER_AvoidCollisions(NPCS.NPC, NULL);
			STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
		}
		else if (trace.entityNum == NPCS.NPCInfo->blockedEntity->s.number)
		{
			//close enough, smash it!
			Rancor_Attack(trace.fraction * check_dist, qfalse, qtrue); //FIXME: maybe charge at it, smash through?
			TIMER_Remove(NPCS.NPC, "attackDebounce"); //don't wait on these
			NPCS.NPCInfo->enemyLastSeenTime = level.time;
		}
		else
		{
			if (SHR_EntIsBreakable(trace.entityNum, NPCS.NPC))
			{
				//oh, well, smash that, then
				//G_SetEnemy( NPC, &g_entities[trace.entityNum] );
				gentity_t* prevblocked_ent = NPCS.NPCInfo->blockedEntity;
				NPCS.NPCInfo->blockedEntity = &g_entities[trace.entityNum];
				Rancor_Attack(trace.fraction * check_dist, qfalse, qtrue); //FIXME: maybe charge at it, smash through?
				TIMER_Remove(NPCS.NPC, "attackDebounce"); //don't wait on these
				NPCS.NPCInfo->enemyLastSeenTime = level.time;
				NPCS.NPCInfo->blockedEntity = prevblocked_ent;
			}
			else
			{
				NPCS.NPCInfo->blockedEntity = NULL;
				return qfalse;
			}
		}
		return qtrue;
	}

	static void Rancor_FireBreathAttack(void)
	{
		const int damage = Q_irand(10, 15);
		trace_t tr = { qfalse };
		mdxaBone_t boltMatrix = { 0 };
		vec3_t start = { 0 };
		vec3_t end = { 0 };
		vec3_t dir = { 0 };
		const vec3_t trace_mins = { -4, -4, -4 };
		const vec3_t trace_maxs = { 4, 4, 4 };
		const vec3_t ranc_angles = { 0, NPCS.NPC->client->ps.viewangles[YAW], 0 };

#ifdef SP_GAME
		SHR_GetBoltMatrix(NPCS.NPC, NPCS.NPC->gutBolt, boltMatrix, ranc_angles, NPCS.NPC->SHR_currentOrigin);
#else
		const int mouthBolt = trap->G2API_AddBolt(NPCS.NPC->ghoul2, 0, "*head_mouth");

		if (TIMER_Done(NPCS.NPC, "breathFx"))
		{
			G_PlayBoltedEffect(G_EffectIndex("mrancor/breath"), NPCS.NPC, "*head_mouth");
			TIMER_Set(NPCS.NPC, "breathFx", 280);
		}
		if (mouthBolt < 0
			|| !trap->G2API_GetBoltMatrix(NPCS.NPC->ghoul2, 0, mouthBolt, &boltMatrix, ranc_angles, NPCS.NPC->r.currentOrigin,
				level.time, NULL, NPCS.NPC->modelScale))
		{
			return;
		}
#endif

		SHR_GiveMeVector(boltMatrix, ORIGIN, start);
		SHR_GiveMeVector(boltMatrix, NEGATIVE_Z, dir);
		VectorMA(start, 512, dir, end);

#ifdef SP_GAME
		SHR_Trace(&tr, start, trace_mins, trace_maxs, end, NPCS.NPC->s.number, MASK_SHOT);

		gentity_t* traceEnt = &g_entities[tr.entityNum];
		if (tr.entityNum < ENTITYNUM_WORLD
			&& traceEnt->takedamage
			&& traceEnt->client)
		{
			//breath attack only does damage to living things
			G_Damage(traceEnt, NPCS.NPC, NPCS.NPC, dir, tr.endpos, damage * 2,
				DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC | DAMAGE_IGNORE_TEAM, MOD_LAVA, HL_NONE);
		}
		if (tr.fraction < 1.0f)
		{
			//hit something, do radius damage
			G_RadiusDamage(tr.endpos, NPCS.NPC, damage, 250, NPCS.NPC, MOD_LAVA);
#else
		trap->Trace(&tr, start, trace_maxs, trace_mins, end, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);

		if (tr.entityNum < ENTITYNUM_WORLD
			&& g_entities[tr.entityNum].takedamage
			&& g_entities[tr.entityNum].client)
		{
			//breath attack only does damage to living things
			G_Damage(&g_entities[tr.entityNum], NPCS.NPC, NPCS.NPC, dir, tr.endpos, damage * 2,
				DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC | DAMAGE_IGNORE_TEAM, MOD_LAVA);
		}
		if (tr.fraction < 1.0f)
		{
			//hit something, do radius damage
			G_RadiusDamage(tr.endpos, NPCS.NPC, damage, 250, NPCS.NPC, NPCS.NPC, MOD_LAVA);
#endif
		}
		}

	static void Rancor_CheckAnimDamage(void)
	{
		if (NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2
			|| NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK10
			|| NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK11)
		{
			if (NPCS.NPC->client->ps.SHR_legsAnimTimer >= 1200 && NPCS.NPC->client->ps.SHR_legsAnimTimer <= 1350)
			{
				if (Q_irand(0, 2))
				{
					Rancor_Swing(NPCS.NPC->SHR_handRBolt, qfalse);
				}
				else
				{
					Rancor_Swing(NPCS.NPC->SHR_handRBolt, qtrue);
				}
			}
			else if (NPCS.NPC->client->ps.SHR_legsAnimTimer >= 1100 && NPCS.NPC->client->ps.SHR_legsAnimTimer <= 1550)
			{
				Rancor_Swing(NPCS.NPC->SHR_handRBolt, qtrue);
			}
		}
		else if (NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK5)
		{
			if (NPCS.NPC->client->ps.SHR_legsAnimTimer >= 750 && NPCS.NPC->client->ps.SHR_legsAnimTimer <= 1300)
			{
				Rancor_Swing(NPCS.NPC->SHR_handLBolt, qfalse);
			}
			else if (NPCS.NPC->client->ps.SHR_legsAnimTimer >= 1700 && NPCS.NPC->client->ps.SHR_legsAnimTimer <= 2300)
			{
				Rancor_Swing(NPCS.NPC->SHR_handRBolt, qfalse);
			}
		}
	}

	/*
	-------------------------
	NPC_BSRancor_Default
	-------------------------
	*/
	void NPC_BSRancor_Default(void)
	{
		AddSightEvent(NPCS.NPC, NPCS.NPC->SHR_currentOrigin, 1024, AEL_DANGER_GREAT, 50);

#ifndef SP_GAME
		NPC_BreakerWallWatch(NPCS.NPC); // (the big wall between him and the players)
		Rancor_Crush();

		NPCS.NPC->client->ps.eFlags2 &= ~(EF2_USE_ALT_ANIM | EF2_GENERIC_NPC_FLAG);
		if (NPCS.NPC->count)
		{
			//holding someone
			NPCS.NPC->client->ps.eFlags2 |= EF2_USE_ALT_ANIM;
			if (NPCS.NPC->count == 2)
			{
				//in my mouth
				NPCS.NPC->client->ps.eFlags2 |= EF2_GENERIC_NPC_FLAG;
			}
		}
		else
		{
			NPCS.NPC->client->ps.eFlags2 &= ~(EF2_USE_ALT_ANIM | EF2_GENERIC_NPC_FLAG);
		}
		if (NPCS.NPC->enemy || NPCS.NPC->wait)
		{//has an enemy or had one: he stands ready, as SP (PM_Footsteps)
			NPCS.NPC->client->ps.eFlags2 |= EF2_ALERTED;
		}
		else
		{
			NPCS.NPC->client->ps.eFlags2 &= ~EF2_ALERTED;
		}
#endif

		if (NPCS.NPCInfo->blockedEntity && TIMER_Done(NPCS.NPC, "blockedEntityIgnore"))
		{
			if (!TIMER_Exists(NPCS.NPC, "blockedEntityTimeOut"))
			{
				TIMER_Set(NPCS.NPC, "blockedEntityTimeOut", 5000);
			}
			else if (TIMER_Done(NPCS.NPC, "blockedEntityTimeOut"))
			{
				TIMER_Remove(NPCS.NPC, "blockedEntityTimeOut");
				TIMER_Set(NPCS.NPC, "blockedEntityIgnore", 25000);
				NPCS.NPCInfo->blockedEntity = NULL;
			}
		}
		else
		{
			TIMER_Remove(NPCS.NPC, "blockedEntityTimeOut");
			TIMER_Remove(NPCS.NPC, "blockedEntityIgnore");
		}

		Rancor_CheckAnimDamage();

		if (!TIMER_Done(NPCS.NPC, "breathAttack"))
		{
			//doing breath attack, just do damage
			Rancor_FireBreathAttack();
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}
		if (NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK4
			|| NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK6
			|| NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK7)
		{
#ifdef SP_GAME
			G_StopEffect(G_EffectIndex("mrancor/breath"), NPCS.NPC->playerModel, NPCS.NPC->gutBolt, NPCS.NPC->s.number);
#endif
			NPCS.NPC->s.loopSound = 0; // (SP stopped the looping effect here too; MP's runs out by itself)
		}

		if (TIMER_Done2(NPCS.NPC, "clearGrabbed", qtrue))
		{
			Rancor_DropVictim(NPCS.NPC);
		}
		else if ((NPCS.NPC->client->ps.legsAnim == BOTH_PAIN2 || NPCS.NPC->client->ps.legsAnim == BOTH_HOLD_DROP)
			&& NPCS.NPC->count == 1
			&& NPCS.NPC->activator)
		{
			Rancor_CheckDropVictim();
		}
		if (!TIMER_Done(NPCS.NPC, "rageTime"))
		{
			//do nothing but roar first time we see an enemy
			AddSoundEvent(NPCS.NPC, NPCS.NPC->SHR_currentOrigin, 1024, AEL_DANGER_GREAT, qfalse, qfalse);
			NPC_FaceEnemy(qtrue);
			return;
#ifndef SP_GAME
		}
		if (!TIMER_Done(NPCS.NPC, "roartime"))
		{
			G_Sound(NPCS.NPC, CHAN_VOICE, G_SoundIndex(va("sound/chars/rancor/rancor_roar_02.mp3")));
#endif
		}

		if (NPCS.NPCInfo->localState == LSTATE_WAITING
			&& TIMER_Done2(NPCS.NPC, "takingPain", qtrue))
		{
			//was not doing anything because we were taking pain, but pain is done now, so clear it...
			NPCS.NPCInfo->localState = LSTATE_CLEAR;
		}

		if (!TIMER_Done(NPCS.NPC, "confusionTime"))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return;
		}

		if (NPCS.NPC->enemy)
		{
			if (NPCS.NPC->enemy->client //enemy is a client
				&& (NPCS.NPC->enemy->client->NPC_class == CLASS_UGNAUGHT || NPCS.NPC->enemy->client->NPC_class == CLASS_JAWA)
				//enemy is a lowly jawa or ugnaught
				&& NPCS.NPC->enemy->enemy != NPCS.NPC //enemy's enemy is not me
				&& (!NPCS.NPC->enemy->enemy || !NPCS.NPC->enemy->enemy->client || NPCS.NPC->enemy->enemy->client->NPC_class !=
					CLASS_RANCOR)) //enemy's enemy is not a client or is not a rancor (which is as scary as me anyway)
			{
				//they should be scared of ME and no-one else
				G_SetEnemy(NPCS.NPC->enemy, NPCS.NPC);
			}
			if (TIMER_Done(NPCS.NPC, "angrynoise"))
			{
				SHR_SoundOnEnt(NPCS.NPC, CHAN_AUTO, va("sound/chars/rancor/misc/anger%d.wav", Q_irand(1, 3)));

				TIMER_Set(NPCS.NPC, "angrynoise", Q_irand(5000, 10000));
			}
			else
			{
				AddSoundEvent(NPCS.NPC, NPCS.NPC->SHR_currentOrigin, 512, AEL_DANGER_GREAT, qfalse, qfalse);
			}
			if (NPCS.NPC->count == 2 && NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK3)
			{
				//we're still chewing our enemy up
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
			//else, if he's in our hand, we eat, else if he's on the ground, we keep attacking his dead body for a while
			if (NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_RANCOR)
			{
				//got mad at another Rancor, look for a valid enemy
				if (TIMER_Done(NPCS.NPC, "rancorInfight"))
				{
					NPC_CheckEnemyExt(qtrue);
				}
			}
			else if (!NPCS.NPC->count)
			{
				if (NPCS.NPCInfo->blockedEntity)
				{
					//something in our way
					if (!NPCS.NPCInfo->blockedEntity->inuse)
					{
						//was destroyed
						NPCS.NPCInfo->blockedEntity = NULL;
					}
					else
					{
						//a breakable?
						if (SHR_EntIsBreakable(NPCS.NPCInfo->blockedEntity->s.number, NPCS.NPC))
						{
							//breakable brush
							if (!Rancor_AttackBBrush())
							{
								//didn't move inside that func, so call move here...?
								Rancor_Move();
							}
							NPC_UpdateAngles(qtrue, qtrue);
							return;
						}
						//if it's a client and in our way, get mad at it!
						if (NPCS.NPCInfo->blockedEntity != NPCS.NPC->enemy
							&& NPCS.NPCInfo->blockedEntity->client
							&& NPC_ValidEnemy(NPCS.NPCInfo->blockedEntity)
							&& !Q_irand(0, 9))
						{
							G_SetEnemy(NPCS.NPC, NPCS.NPCInfo->blockedEntity);
							//look again in 2-5 secs
							TIMER_Set(NPCS.NPC, "lookForNewEnemy", Q_irand(2000, 5000));
							NPCS.NPCInfo->blockedEntity = NULL;
						}
					}
				}
#ifdef SP_GAME
				if (NPC_ValidEnemy(NPCS.NPC->enemy) == qfalse)
				{
#else
				if (ValidEnemy(NPCS.NPC->enemy) == qfalse)
				{
#endif
					TIMER_Remove(NPCS.NPC, "lookForNewEnemy"); //make them look again right now
					if (!NPCS.NPC->enemy->inuse
						|| level.time - NPCS.NPC->enemy->s.time > Q_irand(10000, 15000)
						|| NPCS.NPC->spawnflags & SPF_RANCOR_FASTKILL) //don't linger on dead bodies
					{
						//it's been a while since the enemy died, or enemy is completely gone, get bored with him
#ifdef SP_GAME
						if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT
							&& player && player->health >= 0)
						{
#else
						gentity_t* player = NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT
							? FindClosestPlayer(NPCS.NPC->r.currentOrigin, Rancor_HatedTeam(NPCS.NPC))
							: NULL;
						if (player && player->health > 0)
						{
#endif
							//all else failing, always go after the player
							NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
							G_SetEnemy(NPCS.NPC, player);
							if (NPCS.NPC->enemy != NPCS.NPC->lastEnemy)
							{
								//clear this so that we only sniff the player the first time we pick them up
								NPCS.NPC->useDebounceTime = 0;
							}
						}
						else
						{
							NPCS.NPC->enemy = NULL;
							Rancor_Patrol();
							NPC_UpdateAngles(qtrue, qtrue);
							return;
						}
						}
					}
				if (TIMER_Done(NPCS.NPC, "lookForNewEnemy"))
				{
					gentity_t* sav_enemy = NPCS.NPC->enemy; //FIXME: what about NPC->lastEnemy?
					NPCS.NPC->enemy = NULL;
					gentity_t* newEnemy = NPC_CheckEnemy((qboolean)(NPCS.NPCInfo->confusionTime < level.time), qfalse,
						qfalse);
					NPCS.NPC->enemy = sav_enemy;
					if (newEnemy && newEnemy != sav_enemy)
					{
						//picked up a new enemy!
						NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
						G_SetEnemy(NPCS.NPC, newEnemy);
						if (NPCS.NPC->enemy != NPCS.NPC->lastEnemy)
						{
							//clear this so that we only sniff the player the first time we pick them up
							NPCS.NPC->useDebounceTime = 0;
						}
						//hold this one for at least 5-15 seconds
						TIMER_Set(NPCS.NPC, "lookForNewEnemy", Q_irand(5000, 15000));
					}
					else
					{
						//look again in 2-5 secs
						TIMER_Set(NPCS.NPC, "lookForNewEnemy", Q_irand(2000, 5000));
					}
				}
				}
			Rancor_Combat();
			if (TIMER_Done(NPCS.NPC, "attacking")
				&& TIMER_Done(NPCS.NPC, "takingpain")
				&& TIMER_Done(NPCS.NPC, "confusionDebounce")
				&& NPCS.NPCInfo->localState == LSTATE_CLEAR
				&& !NPCS.NPC->count)
			{
				//not busy
				if (!NPCS.ucmd.forwardmove
					&& !NPCS.ucmd.rightmove
					&& VectorCompare(NPCS.NPC->client->ps.moveDir, vec3_origin))
				{
					//not moving
					if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000)
					{
						//haven't seen an enemy in a while
						if (!Q_irand(0, 20))
						{
							if (Q_irand(0, 1))
							{
								NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							TIMER_Set(NPCS.NPC, "confusionTime", NPCS.NPC->client->ps.SHR_legsAnimTimer);
							TIMER_Set(NPCS.NPC, "confusionDebounce", NPCS.NPC->client->ps.SHR_legsAnimTimer + Q_irand(4000, 8000));
						}
					}
				}
			}
				}
		else
		{
			if (TIMER_Done(NPCS.NPC, "idlenoise"))
			{
#ifdef SP_GAME
				SHR_SoundOnEnt(NPCS.NPC, CHAN_AUTO, va("sound/chars/rancor/snort_%d.wav", Q_irand(1, 4)));
#else
				G_Sound(NPCS.NPC, CHAN_AUTO, G_SoundIndex(va("sound/chars/rancor/snort_%d.wav", Q_irand(1, 2))));
#endif

				TIMER_Set(NPCS.NPC, "idlenoise", Q_irand(2000, 4000));
				AddSoundEvent(NPCS.NPC, NPCS.NPC->SHR_currentOrigin, 384, AEL_DANGER, qfalse, qfalse);
			}
			if (NPCS.NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES)
			{
				Rancor_Patrol();
#ifdef SP_GAME
				if (!NPCS.NPC->enemy && NPCS.NPC->wait)
				{
					//we've been mad before and can't find an enemy
					if (NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT
						&& player && player->health >= 0)
					{
#else
				if (!NPCS.NPC->enemy && NPCS.NPC->wait && NPCS.NPC->spawnflags & SPF_RANCOR_MUTANT)
				{
					//we've been mad before and can't find an enemy: all else failing, always go after the player
					gentity_t* player = FindClosestPlayer(NPCS.NPC->r.currentOrigin, Rancor_HatedTeam(NPCS.NPC));
					if (player && player->health > 0)
					{
#endif
						//all else failing, always go after the player
						NPCS.NPC->lastEnemy = NPCS.NPC->enemy;
						G_SetEnemy(NPCS.NPC, player);
						if (NPCS.NPC->enemy != NPCS.NPC->lastEnemy)
						{
							//clear this so that we only sniff the player the first time we pick them up
							NPCS.NPC->useDebounceTime = 0;
						}
					}
				}
					}
			else
			{
				Rancor_Idle();
			}
				}

		NPC_UpdateAngles(qtrue, qtrue);
			}