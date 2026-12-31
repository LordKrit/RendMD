#include "game/g_npcshared.h"

#ifdef SP_GAME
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

//NPC_behavior.cpp
/*
FIXME - MCG:
These all need to make use of the snapshots.  Write something that can look for only specific
things in a snapshot or just go through the snapshot every frame and save the info in case
we need it...
*/

#include "qcommon/q_shared.h"
#include "cgame/cg_local.h"
#include "game/g_navigator.h"
#include "game/Q3_Interface.h"
#include "game/b_local.h"
#include "game/g_functions.h"
#include "game/g_nav.h"
#include <cassert>
#include <cmath>
#include "game/ai.h"
#include "game/anims.h"
#include "game/bg_public.h"
#include "game/bstate.h"
#include "game/b_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <icarus/IcarusInterface.h>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>

extern cvar_t* g_AIsurrender;
static vec3_t NPCDEBUG_BLUE = { 0.0, 0.0, 1.0 };
// -----------------------------------------------------------------------------
// NPCBehaviour_Animationstyletable
// Behaviour-side animation style resolver for NPC entities.
// Cleaned to match final animFlags_t and Animationstyles_t enum.
// -----------------------------------------------------------------------------
static animFlags_t NPCBehaviour_Animationstyletable(const gentity_t* NPC)
{
	animFlags_t flags{};
	if (!NPC || !NPC->client)
	{
		Com_Printf("NPCBehaviour_Animationstyletable: NPC or NPC->client is null\n");
		return flags;
	}

	const int style = NPC->client->animationstyle;

	// Helper macro: match either NPC style or cvar override
#define MATCH(s) (style == (s)) // the character's own style only: g_animationstyle no longer overrides it (DH 2026-11-02)

	if (MATCH(CS_DEFAULT))        flags.isDefault = qtrue;
	if (MATCH(CS_ANAKIN))         flags.isAnakin = qtrue;
	if (MATCH(CS_BATTLEDROID))    flags.isBattleDroid = qtrue;
	if (MATCH(CS_BENKENOBI))      flags.isBenKenobi = qtrue;
	if (MATCH(CS_CAL_KESTIS))     flags.isCalKestis = qtrue;
	if (MATCH(CS_CLONETROOPER))   flags.isCloneTrooper = qtrue;
	if (MATCH(CS_DARKFORCES2))    flags.isDarkForces2 = qtrue;
	if (MATCH(CS_COUNT_DOOKU))    flags.isCountDooku = qtrue;
	if (MATCH(CS_GALEN_MAREK) || MATCH(CS_AHSOKA)) flags.isGalenMarek = qtrue; // Ahsoka moves as he does, with her own clips
	if (MATCH(CS_QUI_GON_JINN))   flags.isQuiGonJinn = qtrue;
	if (MATCH(CS_GRIEVOUS) || MATCH(CS_GRIEVOUS4)) flags.isGrievous = qtrue; // (four arms: with his four-armed clips)
	if (MATCH(CS_JANGO))          flags.isJango = qtrue;
	if (MATCH(CS_KOTOR))          flags.isKotor = qtrue;
	if (MATCH(CS_LUKE_SKYWALKER)) flags.isLukeSkywalker = qtrue;
	if (MATCH(CS_MACE_WINDU))     flags.isMaceWindu = qtrue;
	if (MATCH(CS_MAUL))           flags.isMaul = qtrue;
	if (MATCH(CS_MOVIEDUELS))     flags.isMovieDuels = qtrue;
	if (MATCH(CS_OBIWAN))         flags.isObiWan = qtrue;
	if (MATCH(CS_OBIWAN_EP3))     flags.isObiWanEP3 = qtrue;
	if (MATCH(CS_PALPATINE))      flags.isPalpatine = qtrue;
	if (MATCH(CS_REBELS))         flags.isRebels = qtrue;
	if (MATCH(CS_KYLO_REN))       flags.isKyloRen = qtrue;
	if (MATCH(CS_REY))            flags.isRey = qtrue;
	if (MATCH(CS_VADER))          flags.isVader = qtrue;
	if (MATCH(CS_YODA))           flags.isYoda = qtrue;

#undef MATCH

	return flags;
}
#else
/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015,MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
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

//NPC_behavior.cpp
/*
FIXME - MCG:
These all need to make use of the snapshots.  Write something that can look for only specific
things in a snapshot or just go through the snapshot every frame and save the info in case
we need it...
*/

#include "game/Q3_Interface.h"
extern vec3_t NPCDEBUG_BLUE;
extern void G_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
#endif

/*
 void NPC_BSAdvanceFight ()

Advance towards your captureGoal and shoot anyone you can along the way.
*/
static void NPC_AdvanceFight_Attack(void)
{
	// --- Combat evaluation ---
	vec3_t muzzle = { 0 }, enemy_org = { 0 }, delta = { 0 }, angle_to_enemy = { 0 };
	CalcEntitySpot(SHR_NPC->enemy, SPOT_HEAD, enemy_org);
	CalcEntitySpot(SHR_NPC, SPOT_WEAPON, muzzle);

	VectorSubtract(enemy_org, muzzle, delta);
	vectoangles(delta, angle_to_enemy);
	const float distance = VectorNormalize(delta);

	// Too far?
	if (NPC_EnemyTooFar(SHR_NPC->enemy, distance * distance, qtrue))
		return;

	// Update yaw/pitch toward enemy
	NPC_UpdateShootAngles(angle_to_enemy, qfalse, qtrue);

	// Visibility check
	SHR_NPCInfo->enemyLastVisibility = SHR_enemyVisibility;
	SHR_enemyVisibility = NPC_CheckVisibility(SHR_NPC->enemy, CHECK_FOV); //CHECK_360|//CHECK_PVS|

	if (SHR_enemyVisibility != VIS_FOV)
		return;

	// --- Shot evaluation ---
	trace_t tr = { qfalse };
	vec3_t hitspot = { 0 }, enemy_head = { 0 };
	qboolean attack_ok = qtrue;
	qboolean dead_on = qfalse;
	float attack_scale = 1.0f;

	// First trace: center mass
	SHR_Trace(&tr, muzzle, NULL, NULL, enemy_org, SHR_NPC->s.number, MASK_SHOT);

	const gentity_t* hitEnt = &g_entities[tr.entityNum];
	VectorCopy(tr.endpos, hitspot);
	CalcEntitySpot(SHR_NPC->enemy, SPOT_HEAD, enemy_head);

	if (hitEnt != SHR_NPC->enemy)
	{
		// Try headshot
		attack_scale *= 0.75f;

		SHR_Trace(&tr, muzzle, NULL, NULL, enemy_head, SHR_NPC->s.number, MASK_SHOT);

		hitEnt = &g_entities[tr.entityNum];
		VectorCopy(tr.endpos, hitspot);
	}

	// Friendly fire check
	if (hitEnt != SHR_NPC->enemy &&
		hitEnt->client &&
		SHR_NPC->client->playerTeam &&
		hitEnt->client->playerTeam == SHR_NPC->client->playerTeam)
	{
		attack_ok = qfalse;
	}

	// Dead-on?
	if (hitEnt == SHR_NPC->enemy ||
		(hitEnt->client &&
			SHR_NPC->client->enemyTeam &&
			SHR_NPC->client->enemyTeam == hitEnt->client->playerTeam))
	{
		dead_on = qtrue;
	}

	// Aim error modelling
	if (attack_ok && !dead_on)
	{
		const float max_aim_off = 64.0f;
		vec3_t diff = { 0 };
		VectorSubtract(hitspot, enemy_org, diff);
		float aim_off = VectorLength(diff);

		if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off) //FIXME: use aim value to allow poor aim?
		{
			attack_scale *= 0.75f;

			//see if where we're going to shoot is too far from his head
			VectorSubtract(hitspot, enemy_head, diff);
			aim_off = VectorLength(diff);

			if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off)
				attack_ok = qfalse;
		}

		attack_scale *= (max_aim_off - aim_off + 1.0f) / max_aim_off;
	}

	// Update pitch for final shot
	if (attack_ok)
	{
		VectorSubtract(hitspot, muzzle, delta);
		vectoangles(delta, angle_to_enemy);
		NPC_UpdateShootAngles(angle_to_enemy, qtrue, qfalse);
	}

	// Final aggression check
	if (attack_ok && NPC_CheckAttack(attack_scale))
	{
		//check aggression to decide if we should shoot
		SHR_enemyVisibility = VIS_SHOOT;
		WeaponThink();
	}
}

void NPC_BSAdvanceFight(void)
{
	if (!SHR_NPC || !SHR_NPCInfo)
		return;

	// Maintain capture goal movement
	if (SHR_NPCInfo->captureGoal)
	{
		NPC_SetMoveGoal(SHR_NPC, SHR_NPCInfo->captureGoal->SHR_currentOrigin, 16, qtrue, -1, NULL);
		SHR_NPCInfo->goalTime = level.time + 100000;
	}

	// Update enemy
#ifdef SP_GAME
	NPC_CheckEnemy(qtrue, qfalse);
#else
	NPC_CheckEnemy(qtrue, qfalse, qtrue);
#endif

	if (SHR_NPC->enemy && SHR_NPC->enemy->inuse)
	{
		NPC_AdvanceFight_Attack();
	}
	else
	{
		// No enemy: just keep moving and keep aim stable
		NPC_UpdateShootAngles(SHR_NPC->client->ps.viewangles, qtrue, qtrue);
	}

	// If not moving, capture goal reached (whether he has an enemy or not: a script waits for it)
	if (!SHR_ucmd.forwardmove && !SHR_ucmd.rightmove)
	{
#ifdef SP_GAME
		if (NPC->m_iIcarusID != IIcarusInterface::ICARUS_INVALID)
			Q3_TaskIDComplete(NPC, TID_BSTATE);
#else
		if (trap->ICARUS_IsInitialized(NPCS.NPC->s.number))
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)NPCS.NPC, TID_BSTATE);
#endif
	}
}

void Disappear(gentity_t* self)
{
	self->s.eFlags |= EF_NODRAW;
	SHR_SET_THINK(self, NULL);
	self->nextthink = -1;
}

#ifndef SP_GAME
extern void G_MissionSceneActorLate(gentity_t* npc); // g_ICARUScb.c

extern qboolean NPC_TryJump_Gent(gentity_t* goal, float max_xy_dist, float max_z_diff);

#define SCENE_BLOCKED_JUMP	2000	// SP (g_navigator.cpp STEER::DeActivate): blocked for that long, he tries a jump

/*
A cutscene's actor on his way to his mark (2026-12-21). SP lets whoever has a force jump leap to his mark once his way has
been blocked for two seconds; that is how Qui-Gon comes down from the catwalk in md_dotf (Sith side, stage 4 to 5). Here he
only stood and faced the mark, his script waited for him for good, and the next duel never began.
*/
static void NPC_CinematicMoveToGoal(void)
{
	gentity_t* npc = NPCS.NPC;
	gNPC_t* info = NPCS.NPCInfo;

	if (level.gametype != GT_SINGLE_PLAYER)
	{
		NPC_MoveToGoal(qtrue);
		return;
	}
	if (NPC_Jumping())
	{
		return;
	}
	if (NPC_MoveToGoal(qtrue) || !info->goalEntity)
	{
		info->blockedDebounceTime = 0;
		return;
	}
	if (!info->blockedDebounceTime || info->blockedDebounceTime > level.time)
	{
		info->blockedDebounceTime = level.time;
	}
	else if (level.time - info->blockedDebounceTime > SCENE_BLOCKED_JUMP
		&& npc->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0)
	{
		// (who has a force jump when he spawns has SCF_NAV_CAN_JUMP, as SP; one who got it from a script: for this one jump)
		const int could = info->scriptFlags & SCF_NAV_CAN_JUMP;

		info->scriptFlags |= SCF_NAV_CAN_JUMP;
		if (NPC_TryJump_Gent(info->goalEntity, 0, 0) && info->jumpTime)
		{
			info->blockedDebounceTime = 0;
		}
		if (!could)
		{
			info->scriptFlags &= ~SCF_NAV_CAN_JUMP;
		}
	}
}

void G_ActorEyePoint(const gentity_t* ent, vec3_t point); // g_ICARUScb.c

// the point an actor looks from or at: over the middle of his body, at the height of his eyes in the pose he plays (as SP)
static void NPC_ActorEyes(const gentity_t* ent, vec3_t point)
{
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, point);
	if (ent->client && ent->client->NPC_class != CLASS_ATST)
	{
		vec3_t eyes = { 0 };
		G_ActorEyePoint(ent, eyes);
		point[2] = eyes[2];
	}
}
#endif

void NPC_BSCinematic(void)
{
	if (SHR_NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}
	if (SHR_NPCInfo->scriptFlags & SCF_FIRE_WEAPON_NO_ANIM)
	{
		if (TIMER_Done(SHR_NPC, "NoAnimFireDelay"))
		{
			TIMER_Set(SHR_NPC, "NoAnimFireDelay", NPC_AttackDebounceForWeapon());
			FireWeapon(SHR_NPC, (qboolean)((SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE) != 0));
		}
	}

#ifdef SP_GAME
	if (UpdateGoal())
	{
		//have a goalEntity
		//move toward goal, should also face that goal
		NPC_MoveToGoal(qtrue);
#else
	G_MissionSceneActorLate(NPCS.NPC); // (missions: a shut door bars his way to his mark, 2026-12-21: g_ICARUScb.c)
	if (UpdateGoal())
	{
		//have a goalEntity
		//move toward goal, should also face that goal
		NPC_CinematicMoveToGoal();
#endif
	}

	if (SHR_NPCInfo->watchTarget)
	{
		//have an entity which we want to keep facing
		//NOTE: this will override any angles set by NPC_MoveToGoal
		vec3_t eyes = { 0 }, view_spot = { 0 }, viewvec = { 0 }, viewangles = { 0 };

#ifdef SP_GAME
		CalcEntitySpot(NPC, SPOT_HEAD_LEAN, eyes);
		CalcEntitySpot(NPCInfo->watchTarget, SPOT_HEAD_LEAN, view_spot);
#else
		NPC_ActorEyes(NPCS.NPC, eyes);
		NPC_ActorEyes(NPCS.NPCInfo->watchTarget, view_spot);
#endif

		VectorSubtract(view_spot, eyes, viewvec);

		vectoangles(viewvec, viewangles);

		SHR_NPCInfo->lockedDesiredYaw = SHR_NPCInfo->desiredYaw = viewangles[YAW];
		SHR_NPCInfo->lockedDesiredPitch = SHR_NPCInfo->desiredPitch = viewangles[PITCH];
	}

	NPC_UpdateAngles(qtrue, qtrue);
	}

void NPC_BSWait(void)
{
	NPC_UpdateAngles(qtrue, qtrue);
}

qboolean NPC_CheckInvestigate(const int alert_event_num)
{
	gentity_t* owner = level.alertEvents[alert_event_num].owner;
	const int inv_add = level.alertEvents[alert_event_num].level;
	vec3_t sound_pos = { 0 };
	const float sound_rad = level.alertEvents[alert_event_num].radius;
	const float earshot = SHR_NPCInfo->stats.earshot;

	VectorCopy(level.alertEvents[alert_event_num].position, sound_pos);

	if (!owner)
		return qfalse;

#ifdef SP_GAME
	if (owner->s.eType != ET_PLAYER && owner == NPCInfo->goalEntity)
#else
	if (owner->s.eType != ET_PLAYER && owner->s.eType != ET_NPC && owner == NPCS.NPCInfo->goalEntity)
#endif
		return qfalse;

	if (owner->s.eFlags & EF_NODRAW)
		return qfalse;

	if (owner->flags & FL_NOTARGET)
		return qfalse;

	if (sound_rad < earshot)
		return qfalse;

	if (!SHR_inPVS(sound_pos, SHR_NPC->SHR_currentOrigin))
		return qfalse;

	if (owner->client && owner->client->playerTeam &&
		SHR_NPC->client->playerTeam &&
		owner->client->playerTeam != SHR_NPC->client->playerTeam)
	{
		// If vigilance is high enough, treat as enemy immediately
		if ((float)SHR_NPCInfo->investigateCount >= SHR_NPCInfo->stats.vigilance * 200)
		{
			if (NPC_ValidEnemy(owner))
			{
				//FIXME: run angerscript
				G_SetEnemy(SHR_NPC, owner);
				SHR_NPCInfo->goalEntity = SHR_NPC->enemy;
				SHR_NPCInfo->goalRadius = 12;
				SHR_NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				return qtrue;
			}
		}
		else
		{
			// NEW: turn head toward the sound before deciding to investigate
			vec3_t toSound = { 0 }, lookAngles = { 0 };
			VectorSubtract(sound_pos, SHR_NPC->SHR_currentOrigin, toSound);
			vectoangles(toSound, lookAngles);

			// Assign yaw/pitch to the NPC's desired aim
			SHR_NPC->NPC->desiredYaw = lookAngles[YAW];
			SHR_NPC->NPC->desiredPitch = lookAngles[PITCH];

			// Update torso/head orientation only (no firing)
			NPC_UpdateFiringAngles(qfalse, qfalse);

			SHR_NPCInfo->investigateCount += inv_add;
		}
		//run awakescript
		G_ActivateBehavior(SHR_NPC, BSET_AWAKE);

		SHR_NPCInfo->eventOwner = owner;
		VectorCopy(sound_pos, SHR_NPCInfo->investigateGoal);

		if (SHR_NPCInfo->investigateCount > 20)
			SHR_NPCInfo->investigateDebounceTime = level.time + 10000;
		else
			SHR_NPCInfo->investigateDebounceTime = level.time + SHR_NPCInfo->investigateCount * 500;

		SHR_NPCInfo->tempBehavior = BS_INVESTIGATE;
		return qtrue;
	}

	return qfalse;
}

void NPC_BSSleep(void)
{
#ifdef SP_GAME
	const int alert_event = NPC_CheckAlertEvents(qtrue, qfalse);
#else
	const int alert_event = NPC_CheckAlertEvents(qtrue, qfalse, -1, qfalse, AEL_MINOR);
#endif

	//There is an event to look at
	if (alert_event >= 0)
	{
		G_ActivateBehavior(SHR_NPC, BSET_AWAKE);
	}
}

static SHR_bool NPC_BSFollowLeader_UpdateLeader(void)
{
	//racc - checks the status of our leader.  If the leader is invalid, do some backup behavior.
	if (SHR_NPC->client->leader //have a leader
		&& SHR_NPC->client->leader->s.number < MAX_CLIENTS //player
		&& SHR_NPC->client->leader->client //player is a SHR_client
		&& !SHR_NPC->client->leader->client->pers.enterTime) //player has not finished spawning in yet
	{
		//don't do anything just yet, but don't clear the leader either
#ifdef SP_GAME
		return false;
#else
		return qfalse;
#endif
	}

	if (SHR_NPC->client->leader && SHR_NPC->client->leader->health <= 0)
	{
#ifdef SP_GAME
		SHR_NPC->client->leader = NULL;
#else
		if (NPCS.NPC->client->leader->s.number < MAX_CLIENTS)
		{
			//leader is a player.  Check to look for another player on this
			//team to follow.  Otherwise just wait, we don't want to lose
			//our leader.
			gentity_t* ClosestPlayer = FindClosestPlayer(NPCS.NPC->client->leader->r.currentOrigin,
				NPCS.NPC->client->playerTeam);
			if (ClosestPlayer)
			{
				NPCS.NPC->client->leader = ClosestPlayer;
			}
		}
		else
		{
			SHR_NPC->client->leader = NULL;
		}
#endif
	}

	if (!SHR_NPC->client->leader)
	{
		//ok, stand guard until we find an enemy
		if (SHR_NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
		{
			SHR_NPCInfo->tempBehavior = BS_DEFAULT;
		}
		else
		{
			SHR_NPCInfo->tempBehavior = BS_STAND_GUARD;
			NPC_BSStandGuard();
		}
		if (SHR_NPCInfo->behaviorState == BS_FOLLOW_LEADER)
		{
			SHR_NPCInfo->behaviorState = BS_DEFAULT;
		}
		if (SHR_NPCInfo->defaultBehavior == BS_FOLLOW_LEADER)
		{
			SHR_NPCInfo->defaultBehavior = BS_DEFAULT;
		}
#ifdef SP_GAME
		return false;
	}
	return true;
#else
		return qfalse;
}
	return qtrue;
#endif
}

static void NPC_BSFollowLeader_UpdateEnemy(void)
{
	if (!SHR_NPC->enemy)
	{
		//no enemy, find one
		NPC_CheckEnemy((qboolean)(SHR_NPCInfo->confusionTime < level.time), qfalse, qtrue);
		//don't find new enemy if this is tempbehav
		if (SHR_NPC->enemy)
		{
			//just found one
			SHR_NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			if (!(SHR_NPCInfo->scriptFlags & SCF_IGNORE_ALERTS))
			{
#ifdef SP_GAME
				const int event_id = NPC_CheckAlertEvents(qtrue, qtrue);
#else
				//RACC - check for enemies that you can see thru alerts.
				const int event_id = NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_MINOR);
#endif
				if (event_id > -1 && level.alertEvents[event_id].level >= AEL_SUSPICIOUS && SHR_NPCInfo->scriptFlags &
					SCF_LOOK_FOR_ENEMIES)
				{
					if (!level.alertEvents[event_id].owner ||
						!level.alertEvents[event_id].owner->client ||
						level.alertEvents[event_id].owner->health <= 0 ||
						level.alertEvents[event_id].owner->client->playerTeam != SHR_NPC->client->enemyTeam ||
						!NPC_FollowerMayFight(level.alertEvents[event_id].owner))
					{
						//not an enemy
					}
					else
					{
						//FIXME: what if can't actually see enemy, don't know where he is... should we make them just become very alert and start looking for him?  Or just let combat AI handle this... (act as if you lost him)
						G_SetEnemy(SHR_NPC, level.alertEvents[event_id].owner);
						SHR_NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
						SHR_NPCInfo->enemyLastSeenTime = level.time;
						TIMER_Set(SHR_NPC, "attackDelay", Q_irand(500, 1000));
					}
				}
			}
		}
		if (!SHR_NPC->enemy)
		{
#ifdef SP_GAME
			if (NPC->client->leader
				&& NPC->client->leader->enemy
				&& NPC->client->leader->enemy != NPC
				&& (NPC->client->leader->enemy->client && NPC->client->leader->enemy->client->playerTeam == NPC->client
					->enemyTeam
					|| NPC->client->leader->enemy->svFlags & SVF_NONNPC_ENEMY && NPC->client->leader->enemy->
					noDamageTeam == NPC->client->enemyTeam)
				&& NPC->client->leader->enemy->health > 0
				&& NPC_FollowerMayFight(NPC->client->leader->enemy))
			{
#else
			//racc - still no dice.
			if (NPCS.NPC->client->leader
				&& NPCS.NPC->client->leader->enemy
				&& NPCS.NPC->client->leader->enemy != NPCS.NPC
				&& (NPCS.NPC->client->leader->enemy->client && NPCS.NPC->client->leader->enemy->client->playerTeam ==
					NPCS.NPC->client->enemyTeam)
				&& NPCS.NPC->client->leader->enemy->health > 0
				&& NPC_FollowerMayFight(NPCS.NPC->client->leader->enemy))
			{
#endif
				//racc - our leader has a valid enemy.  Attack them.
				G_SetEnemy(SHR_NPC, SHR_NPC->client->leader->enemy);
				SHR_NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(3000, 10000);
				SHR_NPCInfo->enemyLastSeenTime = level.time;
			}
			}
		}
	else
	{
		//already have an enemy targeted
		if (SHR_NPC->enemy->health <= 0 || SHR_NPC->enemy->flags & FL_NOTARGET || !NPC_FollowerMayFight(SHR_NPC->enemy))
		{
			//dead enemy or can't target this enemy anymore.
			G_ClearEnemy(SHR_NPC);
			if (SHR_NPCInfo->enemyCheckDebounceTime > level.time + 1000)
			{
				//refresh the debounce if it's already fairly active.
				SHR_NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 2000);
			}
		}
		else if (SHR_NPC->client->ps.weapon && SHR_NPCInfo->enemyCheckDebounceTime < level.time)
		{
			//we have a weapon and we need to check for an enemy.
			NPC_CheckEnemy((qboolean)(SHR_NPCInfo->confusionTime < level.time || SHR_NPCInfo->tempBehavior != BS_FOLLOW_LEADER), qfalse, qtrue); //don't find new enemy if this is tempbehav
		}
	}
	}

#ifdef SP_GAME
static bool NPC_BSFollowLeader_AttackEnemy()
{
#else
qboolean NPC_BSFollowLeader_AttackEnemy(void)
{
#endif
	//attack our enemy!
	if (SHR_NPC->client->ps.weapon == WP_SABER) //|| SHR_NPCInfo->confusionTime>level.time )
	{
		//lightsaber user or charmed enemy
		if (SHR_NPCInfo->tempBehavior != BS_FOLLOW_LEADER)
		{
			//not already in a temp b_state
			//go after the guy
			SHR_NPCInfo->tempBehavior = BS_HUNT_AND_KILL;
			NPC_UpdateAngles(qtrue, qtrue);
#ifdef SP_GAME
			return true;
#else
			return qtrue;
#endif
		}
	}

	SHR_enemyVisibility = NPC_CheckVisibility(SHR_NPC->enemy, CHECK_FOV | CHECK_SHOOT); //CHECK_360|CHECK_PVS|

	if (SHR_enemyVisibility > VIS_PVS)
	{
		//face
		vec3_t enemy_org = { 0 }, muzzle = { 0 }, delta = { 0 }, angle_to_enemy = { 0 };

		CalcEntitySpot(SHR_NPC->enemy, SPOT_HEAD, enemy_org);
		NPC_AimWiggle(enemy_org);

		CalcEntitySpot(SHR_NPC, SPOT_WEAPON, muzzle);

		VectorSubtract(enemy_org, muzzle, delta);
		vectoangles(delta, angle_to_enemy);
#ifdef SP_GAME
		VectorNormalize(delta);
#else
		float distanceToEnemy = VectorNormalize(delta);
#endif

		SHR_NPCInfo->desiredYaw = angle_to_enemy[YAW];
		SHR_NPCInfo->desiredPitch = angle_to_enemy[PITCH];
		NPC_UpdateFiringAngles(qtrue, qtrue);

		if (SHR_enemyVisibility >= VIS_SHOOT)
		{
			//shoot
			NPC_AimAdjust(2);
			if (NPC_GetHFOVPercentage(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.viewangles,
				SHR_NPCInfo->stats.hfov) > 0.6f
				&& NPC_GetHFOVPercentage(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.viewangles,
					SHR_NPCInfo->stats.vfov) > 0.5f)
			{
				//actually withing our front cone
				WeaponThink();
			}
		}
		else
		{
			//focus more on aiming
			NPC_AimAdjust(1);
		}
	}
	else
	{
		//defocus aim
		NPC_AimAdjust(-1);
	}
#ifdef SP_GAME
	return false;
#else
	return qfalse;
#endif
}

static SHR_bool NPC_BSFollowLeader_CanAttack(void)
{
	//check to see if we can attack
	return SHR_NPC->enemy
		&& SHR_NPC->client->ps.weapon
		&& !(SHR_NPCInfo->aiFlags & NPCAI_HEAL_ROSH) //Kothos twins never go after their enemy
		;
}

#ifdef SP_GAME
static SHR_bool NPC_BSFollowLeader_InFullBodyAttack(void)
{
	return NPC->client->ps.legsAnim == BOTH_ATTACK1 ||
		(NPC->client->ps.legsAnim == BOTH_ATTACK2 || NPC->client->ps.legsAnim == BOTH_ATTACK2_JANGO || NPC->client->ps.legsAnim == BOTH_ATTACK2_REB || NPC->client->ps.legsAnim == BOTH_ATTACK2_CLO) ||
		NPC->client->ps.legsAnim == BOTH_ATTACK3 ||
		NPC->client->ps.legsAnim == BOTH_ATTACK3_BDROID ||
		NPC->client->ps.legsAnim == BOTH_MELEE1 ||
		NPC->client->ps.legsAnim == BOTH_MELEE2;
}
#else
static SHR_bool NPC_BSFollowLeader_InFullBodyAttack(void)
{
	//check to see if we're melee attacking.  Used to prevent us from accidently hitting
	//our leader I think.
	return NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK1 ||
		NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK2 ||
		NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK3 ||
		NPCS.NPC->client->ps.legsAnim == BOTH_MELEE1 ||
		NPCS.NPC->client->ps.legsAnim == BOTH_MELEE2;
}
#endif

static void NPC_BSFollowLeader_LookAtLeader(void)
{
	//look at our leader
	vec3_t head = { 0 }, leader_head = SHR_ZERO, delta = SHR_ZERO, angle_to_leader = SHR_ZERO;

	CalcEntitySpot(SHR_NPC->client->leader, SPOT_HEAD, leader_head);
	CalcEntitySpot(SHR_NPC, SPOT_HEAD, head);
	VectorSubtract(leader_head, head, delta);
	vectoangles(delta, angle_to_leader);
	VectorNormalize(delta);
	SHR_NPC->NPC->desiredYaw = angle_to_leader[YAW];
	SHR_NPC->NPC->desiredPitch = angle_to_leader[PITCH];

	NPC_UpdateAngles(qtrue, qtrue);
}

// g_allyTactics (2026-11-22, AI audit item 20; archived, 1 = on, 0 = the old behaviour): a following ally
// (NPC_BSFollowLeader) with a player leader (1) steps sideways out of his line of fire when it stands in front of him
// (within 400 units, 40 units of his aim line) while he holds a gun, and (2) shouts a warning and turns on an enemy
// that is close behind him (within 256 units, out of his view, in the ally's sight), at most every 20 s.
static void NPC_FollowLeader_AllyTactics(void)
{
#ifdef SP_GAME
	static cvar_t* g_allyTactics = nullptr;
	if (!g_allyTactics)
	{
#else
	static vmCvar_t g_allyTactics;
	static qboolean registered = qfalse;
	gentity_t* leader = NULL;
	vec3_t fwd = { 0 }, lright = { 0 };
	int lw = 0;

	if (!registered)
	{
#endif
		SHR_CVAR_REGISTER(g_allyTactics, "g_allyTactics", "1", CVAR_ARCHIVE);
#ifdef SP_GAME
	}
	if (!g_allyTactics || !g_allyTactics->integer || !NPC || !NPC->client)
	{
		return;
	}
	gentity_t* leader = NPC->client->leader;
	if (!leader || !leader->client || leader->health <= 0 || (leader->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(leader)))
	{
		return; // only for a player leader
	}
	vec3_t fwd = {}, lright = {};
#else
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&g_allyTactics);
	}
	if (!g_allyTactics.integer || !NPCS.NPC || !NPCS.NPC->client)
	{
		return;
	}
	leader = NPCS.NPC->client->leader;
	if (!leader || !leader->client || leader->health <= 0 || leader->s.number >= MAX_CLIENTS || (leader->r.svFlags & SVF_BOT))
	{
		return; // only for a human player leader
	}
#endif
	AngleVectors(leader->client->ps.viewangles, fwd, lright, NULL);

	// (1) out of the player's line of fire
#ifdef SP_GAME
	const int lw = leader->client->ps.weapon;
#else
	lw = leader->client->ps.weapon;
#endif
	if (lw != WP_NONE && lw != WP_SABER && lw != WP_MELEE)
	{
		vec3_t to_me = { 0 }, closest = { 0 }, off = { 0 };
#ifdef SP_GAME
		VectorSubtract(NPC->currentOrigin, leader->currentOrigin, to_me);
		const float along = DotProduct(to_me, fwd);
#else
		float along = 0;
		VectorSubtract(NPCS.NPC->r.currentOrigin, leader->r.currentOrigin, to_me);
		along = DotProduct(to_me, fwd);
#endif
		if (along > 0.0f && along < 400.0f)
		{
			VectorMA(leader->SHR_currentOrigin, along, fwd, closest);
			VectorSubtract(SHR_NPC->SHR_currentOrigin, closest, off);
			off[2] = 0.0f;
			if (VectorLengthSquared(off) < 40.0f * 40.0f)
			{
				vec3_t want = { 0 }, my_fwd = { 0 }, my_right = { 0 };
#ifndef SP_GAME
				float r = 0, f = 0;
#endif
				VectorScale(lright, DotProduct(off, lright) >= 0.0f ? 1.0f : -1.0f, want);
#ifdef SP_GAME
				AngleVectors(NPC->client->ps.viewangles, my_fwd, my_right, nullptr);
				const float r = DotProduct(want, my_right);
				const float f = DotProduct(want, my_fwd);
				ucmd.rightmove = r > 0.3f ? 127 : r < -0.3f ? -127 : 0;
#else
				AngleVectors(NPCS.NPC->client->ps.viewangles, my_fwd, my_right, NULL);
				r = DotProduct(want, my_right);
				f = DotProduct(want, my_fwd);
				NPCS.ucmd.rightmove = r > 0.3f ? 127 : r < -0.3f ? -127 : 0;
#endif
				SHR_ucmd.forwardmove = f > 0.3f ? 127 : f < -0.3f ? -127 : 0;
#ifndef SP_GAME
				VectorClear(NPCS.NPC->client->ps.moveDir); // (the keys count, not his way to the leader)
#endif
			}
		}
	}

	// (2) "behind you": an enemy close behind the player
	if (TIMER_Done(SHR_NPC, "allyWarn"))
	{
#ifdef SP_GAME
		static gentity_t* list[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 };
		for (int i = 0; i < 3; i++)
		{
#else
		static int list[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 };
		int i = 0, num = 0;
		for (i = 0; i < 3; i++)
		{
#endif
			mins[i] = leader->SHR_currentOrigin[i] - 256.0f;
			maxs[i] = leader->SHR_currentOrigin[i] + 256.0f;
		}
#ifdef SP_GAME
		const int num = gi.EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int i = 0; i < num; i++)
		{
			gentity_t* e = list[i];
			vec3_t to_e = {};
			if (!e || !e->inuse || !e->client || e->health <= 0 || e == NPC || e == leader
				|| e->client->playerTeam != NPC->client->enemyTeam)
			{
#else
		num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int i = 0; i < num; i++)
		{
			gentity_t* e = &g_entities[list[i]];
			vec3_t to_e = { 0 };
			if (!e->inuse || !e->client || e->health <= 0 || e == NPCS.NPC || e == leader
				|| e->client->playerTeam != NPCS.NPC->client->enemyTeam)
			{
#endif
				continue;
			}
			VectorSubtract(e->SHR_currentOrigin, leader->SHR_currentOrigin, to_e);
			if (DotProduct(to_e, fwd) >= 0.0f || !SHR_ClearLOSEnt(e))
			{
				continue;
			}
			G_AddVoiceEvent(SHR_NPC, Q_irand(EV_DETECTED1, EV_DETECTED5), 3000);
			if (!SHR_NPC->enemy)
			{
				G_SetEnemy(SHR_NPC, e);
			}
			TIMER_Set(SHR_NPC, "allyWarn", 20000);
			break;
		}
			}
		}

void NPC_BSFollowLeader(void)
{
	// If In A Jump, Return
	//----------------------
	if (NPC_Jumping())
	{
		return;
	}

	// If There Is No Leader, Return
	//-------------------------------
	if (!NPC_BSFollowLeader_UpdateLeader())
	{
		return;
	}

	// Don't Do Anything Else If In A Full Body Attack
	//-------------------------------------------------
	if (NPC_BSFollowLeader_InFullBodyAttack())
	{
		return;
	}

	// Update The Enemy
	//------------------
	NPC_FollowerThink();
	NPC_BSFollowLeader_UpdateEnemy();

	// Do Any Attacking
	//------------------
	if (NPC_BSFollowLeader_CanAttack() && !NPC_FollowerHoldsBack())
	{
		if (NPC_BSFollowLeader_AttackEnemy())
		{
			return;
		}
	}
#ifndef SP_GAME
	else if (in_camera)
	{
		NPC_UpdateAngles(qtrue, qtrue); // (his leader is at the camera, see below)
	}
#endif
	else
	{
		NPC_BSFollowLeader_LookAtLeader();
	}

	//Don't move toward leader if we're in a full-body attack anim
	const float follow_dist = SHR_NPCInfo->followDist ? SHR_NPCInfo->followDist : 110.0f;

	STEER_Activate(SHR_NPC);
	{
#ifdef SP_GAME
		if (NPC->client->leader->client && NPC->client->leader->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
#else
		// (or on a vehicle. And while a cutscene is shown, the players are held at its camera here (UpdatePlayerCameraPos): he
		// ran to the camera, a prisoner of artus_topside over an edge)
		if (!in_camera && NPCS.NPC->client->leader->client && (NPCS.NPC->client->leader->client->ps.m_iVehicleNum
			|| NPCS.NPC->client->leader->client->ps.groundEntityNum != ENTITYNUM_NONE))
		{
#endif
			// If Too Close, Back Away Some
			//------------------------------
			if (STEER_ReachedEnt(SHR_NPC, SHR_NPC->client->leader, 65.0f))
			{
				STEER_Evade(SHR_NPC, SHR_NPC->client->leader);
			}
			// (on a map without waypoints: along the trail his leader left, NPC_trail.c)
			else if (!NPC_TrailSteer(SHR_NPC, SHR_NPC->client->leader, follow_dist))
			{
				// Attempt To Steer Directly To Our Goal
				//---------------------------------------
				SHR_bool move_success = STEER_GoToEnt(SHR_NPC, SHR_NPC->client->leader, follow_dist, qtrue);

				// Perhaps Not Close Enough?  Try To Use The Navigation Grid
				//-----------------------------------------------------------
				if (!move_success)
				{
					move_success = STEER_NavToEnt(SHR_NPC, SHR_NPC->client->leader, follow_dist, 1.0f);
					if (!move_success)
					{
						STEER_Stop(SHR_NPC);
					}
				}
			}
		}
		else
		{
			STEER_Stop(SHR_NPC);
		}
		}
	STEER_DeActivate(SHR_NPC, &SHR_ucmd);
	NPC_FollowLeader_AllyTactics(); // g_allyTactics (2026-11-22)
	}

#ifdef SP_GAME
constexpr auto APEX_HEIGHT = 200.0f;
#else
#define	APEX_HEIGHT		200.0f
#endif
#ifdef SP_GAME
constexpr auto JUMP_SPEED = 200.0f;
#else
#define	JUMP_SPEED		200.0f
#endif

void NPC_BSJump(void)
{
	vec3_t dir = { 0 }, p1 = { 0 }, p2 = { 0 }, apex = { 0 };
	float time = 0.0f, height = 0.0f, forward = 0.0f, z = 0.0f, xy = 0.0f, dist = 0.0f, apexHeight = 0.0f;

#ifdef SP_GAME
	animFlags_t flags = NPCBehaviour_Animationstyletable(NPC);
#endif

	if (!SHR_NPCInfo->goalEntity)
	{
		//Should have task completed the navgoal
		return;
	}

	if (SHR_NPCInfo->jumpState != JS_JUMPING && SHR_NPCInfo->jumpState != JS_LANDING)
	{
		vec3_t angles = { 0 };
		//Face navgoal
		VectorSubtract(SHR_NPCInfo->goalEntity->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, dir);
		vectoangles(dir, angles);
		SHR_NPCInfo->desiredPitch = SHR_NPCInfo->lockedDesiredPitch = AngleNormalize360(angles[PITCH]);
		SHR_NPCInfo->desiredYaw = SHR_NPCInfo->lockedDesiredYaw = AngleNormalize360(angles[YAW]);
	}

	NPC_UpdateAngles(qtrue, qtrue);
	const float yaw_error = AngleDelta(SHR_NPC->client->ps.viewangles[YAW], SHR_NPCInfo->desiredYaw);
	//We don't really care about pitch here

	switch (SHR_NPCInfo->jumpState)
	{
	case JS_FACING:
		if (yaw_error < MIN_ANGLE_ERROR)
		{
			//Facing it, Start crouching
			NPC_SetAnim(SHR_NPC, SETANIM_LEGS, BOTH_CROUCH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			SHR_NPCInfo->jumpState = JS_CROUCHING;
		}
		break;
	case JS_CROUCHING:
		if (SHR_NPC->client->ps.SHR_legsAnimTimer > 0)
		{
			//Still playing crouching anim
			return;
		}

		//Create a parabola

		if (SHR_NPC->SHR_currentOrigin[2] > SHR_NPCInfo->goalEntity->SHR_currentOrigin[2])
		{
			VectorCopy(SHR_NPC->SHR_currentOrigin, p1);
			VectorCopy(SHR_NPCInfo->goalEntity->SHR_currentOrigin, p2);
		}
		else if (SHR_NPC->SHR_currentOrigin[2] < SHR_NPCInfo->goalEntity->SHR_currentOrigin[2])
		{
			VectorCopy(SHR_NPCInfo->goalEntity->SHR_currentOrigin, p1);
			VectorCopy(SHR_NPC->SHR_currentOrigin, p2);
		}
		else
		{
			VectorCopy(SHR_NPC->SHR_currentOrigin, p1);
			VectorCopy(SHR_NPCInfo->goalEntity->SHR_currentOrigin, p2);
		}

		//z = xy*xy
		VectorSubtract(p2, p1, dir);
		dir[2] = 0;

		//Get xy and z diffs
		xy = VectorNormalize(dir);
		z = p1[2] - p2[2];

		apexHeight = APEX_HEIGHT / 2;

		//FIXME: length of xy will change curve of parabola, need to account for this
		//somewhere... PARA_WIDTH

		z = sqrt(apexHeight + z) - sqrt(apexHeight);

		assert(z >= 0);

		// Don't need to set apex xy if NPC is jumping directly up.
		if (xy > 0.0f)
		{
			xy -= z;
			xy *= 0.5;

			assert(xy > 0);
		}

		VectorMA(p1, xy, dir, apex);
		apex[2] += apexHeight;

		VectorCopy(apex, SHR_NPC->pos1);

		//Now we have the apex, aim for it
		height = apex[2] - SHR_NPC->SHR_currentOrigin[2];
		if (SHR_NPC->client->ps.gravity <= 0 || height <= 0)
		{
			// gravity is still 0 before the NPC's first Pmove: the jump velocity below would be NaN
			return;
		}
		time = sqrt(height / (.5 * SHR_NPC->client->ps.gravity));
		if (!time)
		{
			return;
		}

		// set s.origin2 to the push velocity
		VectorSubtract(apex, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.velocity);
		SHR_NPC->client->ps.velocity[2] = 0;
		dist = VectorNormalize(SHR_NPC->client->ps.velocity);

		forward = dist / time;
		VectorScale(SHR_NPC->client->ps.velocity, forward, SHR_NPC->client->ps.velocity);

		SHR_NPC->client->ps.velocity[2] = time * SHR_NPC->client->ps.gravity;

		SHR_NPCInfo->jumpState = JS_JUMPING;
		//FIXME: jumpsound?
		break;
	case JS_JUMPING:

		if (showBBoxes)
		{
			VectorAdd(SHR_NPC->SHR_mins, SHR_NPC->pos1, p1);
			VectorAdd(SHR_NPC->SHR_maxs, SHR_NPC->pos1, p2);
#ifdef SP_GAME
			CG_Cube(p1, p2, NPCDEBUG_BLUE, 0.5);
#else
			G_Cube(p1, p2, NPCDEBUG_BLUE, 0.5);
#endif
		}

		if (SHR_NPC->s.groundEntityNum != ENTITYNUM_NONE)
		{
			//Landed, start landing anim
			VectorClear(SHR_NPC->client->ps.velocity);

#ifdef SP_GAME
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isAnakin == qtrue)
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1_ANI, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else if (flags.isYoda == qtrue)
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else if (flags.isVader == qtrue)
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else if (flags.isGalenMarek == qtrue)
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else if (flags.isMaul == qtrue)
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
#endif
					NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_LAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
				}
			}
			else
			{
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_LAND1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
#endif
			SHR_NPCInfo->jumpState = JS_LANDING;
		}
		else if (SHR_NPC->client->ps.SHR_legsAnimTimer > 0)
		{
#ifdef SP_GAME
			//Still playing jumping anim
		}
		else
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isAnakin == qtrue)
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1_ANI, SETANIM_FLAG_OVERRIDE);
				}
				else if (flags.isYoda == qtrue)
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1_YODA, SETANIM_FLAG_OVERRIDE);
				}
				else if (flags.isVader == qtrue)
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1_VADER, SETANIM_FLAG_OVERRIDE);
				}
				else if (flags.isGalenMarek == qtrue)
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1_GALEN, SETANIM_FLAG_OVERRIDE);
				}
				else if (flags.isMaul == qtrue)
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1_MAUL, SETANIM_FLAG_OVERRIDE);
#endif
					//Still playing jumping anim
				}
				else
				{
					//still in air, but done with jump anim, play inair anim
					NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
#ifdef SP_GAME
				}
			}
			else
			{
				//still in air, but done with jump anim, play inair anim
				NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_INAIR1, SETANIM_FLAG_OVERRIDE);
			}
#endif
		}
		break;
	case JS_LANDING:
	{
		if (SHR_NPC->client->ps.SHR_legsAnimTimer > 0)
		{
			//Still playing landing anim
			return;
		}
		SHR_NPCInfo->jumpState = JS_WAITING;

		SHR_NPCInfo->goalEntity = UpdateGoal();
		// If he made it to his goal or his task is no longer pending.
		if (!SHR_NPCInfo->goalEntity || !SHR_TaskIDPending(SHR_NPC, TID_MOVE_NAV))
		{
			NPC_ClearGoal();
			SHR_NPCInfo->goalTime = level.time;
			SHR_NPCInfo->aiFlags &= ~NPCAI_MOVING;
			SHR_ucmd.forwardmove = 0;
			SHR_NPC->flags &= ~FL_NO_KNOCKBACK;
			//Return that the goal was reached
			SHR_TaskIDComplete(SHR_NPC, TID_MOVE_NAV);
		}
	}
	break;
	case JS_WAITING:
	default:
		SHR_NPCInfo->jumpState = JS_FACING;
		break;
	}
}

void NPC_BSRemove(void)
{
	NPC_UpdateAngles(qtrue, qtrue);

#ifdef SP_GAME
	if (!gi.inPVS(NPC->currentOrigin, g_entities[0].currentOrigin)) //FIXME: use cg.vieworg?
	{
#else
	if (!InPlayersPVS(NPCS.NPC->r.currentOrigin))
	{
#endif
		//Care about all clients instead of just 0?
		G_UseTargets2(SHR_NPC, SHR_NPC, SHR_NPC->target3);
		SHR_NPC->s.eFlags |= EF_NODRAW;
#ifdef SP_GAME
		NPC->svFlags &= ~SVF_NPC;
#endif
		SHR_NPC->s.eType = ET_INVISIBLE;
		SHR_NPC->SHR_contents = 0;
		SHR_NPC->health = 0;
		SHR_NPC->targetname = NULL;

		//Disappear in half a second
		SHR_SET_THINK(SHR_NPC, G_FreeEntity);
		SHR_NPC->nextthink = level.time + FRAMETIME;
	} //FIXME: else allow for out of FOV???
	}

#ifdef SP_GAME
void NPC_BSSearch(void)
{
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);
#else
// SP NPC_BSSearch: the guard idle at a search point is the character's own with the animation styles on
// (BOTH_GUARD_IDLE1_BDROID / BOTH_GUARD_IDLE1_JANGO), when its anim set has it. SP's other guard idles (wandering,
// the rancor) stay the plain BOTH_GUARD_IDLE1, so this is not a generic style remap.
static int NPC_SearchGuardIdleAnim(const gentity_t * self)
{
	int anim = BOTH_GUARD_IDLE1;

	if (self && self->client)
	{
		const animFlags_t flags = BG_AnimStyleFlags(self->client->ps.animStyle);

		if (flags.isBattleDroid)
		{
			anim = BOTH_GUARD_IDLE1_BDROID;
		}
		else if (flags.isJango)
		{
			anim = BOTH_GUARD_IDLE1_JANGO;
		}
		if (anim != BOTH_GUARD_IDLE1
			&& (self->localAnimIndex < 0 || self->localAnimIndex >= MAX_ANIM_FILES
				|| !G_EntAnims(self)
				|| G_EntAnims(self)[anim].numFrames <= 0))
		{
			anim = BOTH_GUARD_IDLE1;
		}
	}
	return anim;
}

void NPC_BSSearch(void)
{
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);
#endif
	//FIXME: do something with these alerts...?
	//FIXME: do the Stormtrooper alert reaction?  (investigation)
	if (SHR_NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES
		&& SHR_NPC->client->enemyTeam != SHR_TEAM_NEUTRAL)
	{
		//look for enemies
#ifdef SP_GAME
		NPC_CheckEnemy(qtrue, qfalse);
#else
		NPC_CheckEnemy(qtrue, qfalse, qtrue);
#endif
		if (SHR_NPC->enemy)
		{
			//found one
			if (SHR_NPCInfo->tempBehavior == BS_SEARCH)
			{
				//if tempbehavior, set tempbehavior to default
				SHR_NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
#ifdef SP_GAME
				NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				NPC_BSRunAndShoot();
#else
				NPCS.NPCInfo->behaviorState = BS_DEFAULT; //BS_HUNT_AND_KILL;
#endif
			}
			return;
		}
	}

	//FIXME: what if our goalEntity is not NULL and NOT our tempGoal - they must
	//want us to do something else?  If tempBehavior, just default, else set
	//to run and shoot...?

	//FIXME: Reimplement

	if (!SHR_NPCInfo->investigateDebounceTime)
	{
		//On our way to a tempGoal
		float min_goal_reached_dist_squared = 32 * 32;
		vec3_t vec = { 0 };

		//Keep moving toward our tempGoal
		SHR_NPCInfo->goalEntity = SHR_NPCInfo->tempGoal;

		VectorSubtract(SHR_NPCInfo->tempGoal->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, vec);
		if (vec[2] < 24)
		{
			vec[2] = 0;
		}

		if (SHR_NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
		{
			min_goal_reached_dist_squared = 32 * 32; //12*12;
		}

		if (VectorLengthSquared(vec) < min_goal_reached_dist_squared)
		{
			//Close enough, just got there
#ifdef SP_GAME
			NPC->waypoint = NAV::GetNearestNode(NPC);
#else
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);
#endif

			if (SHR_NPCInfo->homeWp == WAYPOINT_NONE || SHR_NPC->waypoint == WAYPOINT_NONE)
			{
				//Heading for or at an invalid waypoint, get out of this b_state
				if (SHR_NPCInfo->tempBehavior == BS_SEARCH)
				{
					//if tempbehavior, set tempbehavior to default
					SHR_NPCInfo->tempBehavior = BS_DEFAULT;
				}
				else
				{
					//if b_state, change to stand guard
					SHR_NPCInfo->behaviorState = BS_STAND_GUARD;
					NPC_BSRunAndShoot();
				}
				return;
			}

			if (SHR_NPC->waypoint == SHR_NPCInfo->homeWp)
			{
				//Just Reached our homeWp, if this is the first time, run your lostenemyscript
				if (SHR_NPCInfo->aiFlags & NPCAI_ENROUTE_TO_HOMEWP)
				{
					SHR_NPCInfo->aiFlags &= ~NPCAI_ENROUTE_TO_HOMEWP;
					G_ActivateBehavior(SHR_NPC, BSET_LOSTENEMY);
				}
			}

			if (!Q_irand(0, 1))
			{
				NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			}
			else
			{
#ifdef SP_GAME
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (NPCBehaviour_Animationstyletable(NPC).isBattleDroid == qtrue)
					{
						NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1_BDROID, SETANIM_FLAG_NORMAL);
					}
					else if (NPCBehaviour_Animationstyletable(NPC).isJango == qtrue)
					{
						NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1_JANGO, SETANIM_FLAG_NORMAL);
					}
					else
					{
						NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
					}
				}
				else
				{
					NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
				}
#else
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, NPC_SearchGuardIdleAnim(NPCS.NPC), SETANIM_FLAG_NORMAL);
#endif
			}
			SHR_NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			NPC_MoveToGoal(qtrue);
		}
	}
	else
	{
		//We're there
		if (SHR_NPCInfo->investigateDebounceTime > level.time)
		{
			//Still waiting around for a bit
			//Turn angles every now and then to look around
			if (SHR_NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
			{
				if (!Q_irand(0, 30))
				{
#ifdef SP_GAME
					// NAV_TODO: What if there are no neighbors?
					vec3_t branch_pos = {}, look_dir = {};

					NAV::GetNodePosition(NAV::ChooseRandomNeighbor(NPCInfo->tempGoal->waypoint), branch_pos);

					VectorSubtract(branch_pos, NPCInfo->tempGoal->currentOrigin, look_dir);
					NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(look_dir) + Q_flrand(-45, 45));
				}
			}
		}
		else
		{
			//Just finished waiting
			NPC->waypoint = NAV::GetNearestNode(NPC);

			if (SHR_NPC->waypoint == SHR_NPCInfo->homeWp)
			{
				// NAV_TODO: What if there are no neighbors?

				const int next_wp = NAV::ChooseRandomNeighbor(NPCInfo->tempGoal->waypoint);
				NAV::GetNodePosition(next_wp, NPCInfo->tempGoal->currentOrigin);
				NPCInfo->tempGoal->waypoint = next_wp;
			}
			else
			{
				//At a branch, so return home
				NAV::GetNodePosition(NPCInfo->homeWp, NPCInfo->tempGoal->currentOrigin);
#else
					const int next_wp = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

					if (next_wp != WAYPOINT_NONE)
					{
						const int branchNum = Q_irand(0, next_wp - 1);

						vec3_t branch_pos = { 0 }, lookDir = { 0 };

						const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->tempGoal->waypoint, branchNum);
						trap->Nav_GetNodePosition(nextWp, branch_pos);

						VectorSubtract(branch_pos, NPCS.NPCInfo->tempGoal->r.currentOrigin, lookDir);
						NPCS.NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(lookDir) + flrand(-45, 45));
					}
			}
		}
	}
		else
		{
			//Just finished waiting
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (SHR_NPC->waypoint == SHR_NPCInfo->homeWp)
			{
				const int next_wp = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

				if (next_wp != WAYPOINT_NONE)
				{
					const int branchNum = Q_irand(0, next_wp - 1);

					const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->homeWp, branchNum);
					trap->Nav_GetNodePosition(nextWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
					NPCS.NPCInfo->tempGoal->waypoint = nextWp;
				}
			}
			else
			{
				//At a branch, so return home
				trap->Nav_GetNodePosition(NPCS.NPCInfo->homeWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
#endif
				SHR_NPCInfo->tempGoal->waypoint = SHR_NPCInfo->homeWp;
			}

			SHR_NPCInfo->investigateDebounceTime = 0;
			//Start moving toward our tempGoal
			SHR_NPCInfo->goalEntity = SHR_NPCInfo->tempGoal;
			NPC_MoveToGoal(qtrue);
		}
}

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
NPC_BSSearchStart
-------------------------
*/

void NPC_BSSearchStart(const int home_wp, const bState_t b_state)
{
	//FIXME: Reimplement
	SHR_NPCInfo->homeWp = home_wp;
	SHR_NPCInfo->tempBehavior = b_state;
	SHR_NPCInfo->aiFlags |= NPCAI_ENROUTE_TO_HOMEWP;
	SHR_NPCInfo->investigateDebounceTime = 0;
#ifdef SP_GAME
	NAV::GetNodePosition(home_wp, NPCInfo->tempGoal->currentOrigin);
#else
	trap->Nav_GetNodePosition(home_wp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
#endif
	SHR_NPCInfo->tempGoal->waypoint = home_wp;
}

/*
-------------------------
NPC_BSNoClip

  Use in extreme circumstances only
-------------------------
*/

void NPC_BSNoClip(void)
{
	if (UpdateGoal())
	{
		vec3_t dir = { 0 }, forward = { 0 }, right = { 0 }, angles = { 0 };
#ifdef SP_GAME
		constexpr vec3_t up = { 0, 0, 1 };
#else
		const vec3_t up = { 0, 0, 1 };
#endif

		VectorSubtract(SHR_NPCInfo->goalEntity->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, dir);

		vectoangles(dir, angles);
		SHR_NPCInfo->desiredYaw = angles[YAW];

		AngleVectors(SHR_NPC->SHR_currentAngles, forward, right, NULL);

		VectorNormalize(dir);

		const float f_dot = DotProduct(forward, dir) * 127;
		const float r_dot = DotProduct(right, dir) * 127;
		const float u_dot = DotProduct(up, dir) * 127;

		SHR_ucmd.forwardmove = floor(f_dot);
		SHR_ucmd.rightmove = floor(r_dot);
		SHR_ucmd.upmove = floor(u_dot);
	}
	else
	{
		//Cut velocity?
		VectorClear(SHR_NPC->client->ps.velocity);
	}

	NPC_UpdateAngles(qtrue, qtrue);
}

#ifdef SP_GAME
void NPC_BSWander(void)
{
	//FIXME: don't actually go all the way to the next waypoint, just move in fits and jerks...?
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);
#else
void NPC_BSWander(void)
{
	//FIXME: don't actually go all the way to the next waypoint, just move in fits and jerks...?
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);
#endif
	//FIXME: do something with these alerts...?
	//FIXME: do the Stormtrooper alert reaction?  (investigation)
	if (SHR_NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES && SHR_NPC->client->enemyTeam != SHR_TEAM_NEUTRAL)
	{
		//look for enemies
#ifdef SP_GAME
		NPC_CheckEnemy(qtrue, qfalse);
#else
		NPC_CheckEnemy(qtrue, qfalse, qtrue);
#endif
		if (SHR_NPC->enemy)
		{
			//found one
			if (SHR_NPCInfo->tempBehavior == BS_WANDER)
			{
				//if tempbehavior, set tempbehavior to default
				SHR_NPCInfo->tempBehavior = BS_DEFAULT;
			}
			else
			{
				//if b_state, change to run and shoot
#ifdef SP_GAME
				NPCInfo->behaviorState = BS_HUNT_AND_KILL;
				NPC_BSRunAndShoot();
			}
			return;
		}
	}

	STEER::Activate(NPC);

	// Are We Doing A Path?
	//----------------------
	bool has_path = NAV::HasPath(NPC);
	if (has_path)
	{
		has_path = NAV::UpdatePath(NPC);
		if (has_path)
		{
			STEER::Path(NPC); // Follow The Path
			STEER::AvoidCollisions(NPC);

			if (NPCInfo->aiFlags & NPCAI_BLOCKED && level.time - NPCInfo->blockedDebounceTime > 1000)
			{
				has_path = false; // find a new one
			}
		}
	}

	if (!has_path)
	{
		// If Debounce Time Has Expired, Choose A New Sub State
		//------------------------------------------------------
		if (NPCInfo->investigateDebounceTime < level.time ||
			NPCInfo->aiFlags & NPCAI_BLOCKED && level.time - NPCInfo->blockedDebounceTime > 1000)
		{
			// Clear Out Flags From The Previous Substate
			//--------------------------------------------
			NPCInfo->aiFlags &= ~NPCAI_OFF_PATH;
			NPCInfo->aiFlags &= ~NPCAI_WALKING;

			// Pick Another Spot
			//-------------------
			const int nextsubstate = Q_irand(0, 10);

			const bool random_path_node = nextsubstate < 9; //(NEXTSUBSTATE<4);

			// Random Path Node
			//------------------
			if (random_path_node)
			{
				// Sometimes, Walk
				//-----------------
				if (Q_irand(0, 1) == 0)
				{
					NPCInfo->aiFlags |= NPCAI_WALKING;
				}

				NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
				NAV::FindPath(NPC, NAV::ChooseRandomNeighbor(NAV::GetNearestNode(NPC)));
			}

			// Pathless Wandering
			//--------------------
			else
			{
				NPCInfo->investigateDebounceTime = level.time + Q_irand(2000, 10000);
				NPC_SetAnim(NPC, SETANIM_BOTH,
					Q_irand(0, 1) == 0 ? BOTH_GUARD_LOOKAROUND1 : BOTH_GUARD_IDLE1,
					SETANIM_FLAG_NORMAL);
			}
		}

		// Ok, So We Don't Have A Path, And Debounce Time Is Still Active, So We Are Either Wandering Or Looking Around
		//--------------------------------------------------------------------------------------------------------------
		else
		{
			if (NPCInfo->aiFlags & NPCAI_OFF_PATH)
			{
				STEER::Wander(NPC);
				STEER::AvoidCollisions(NPC);
			}
			else
			{
				STEER::Stop(NPC);
			}
		}
	}
	STEER::DeActivate(NPC, &ucmd);

	NPC_UpdateAngles(qtrue, qtrue);
}

/*
-------------------------
NPC_BSFlee
-------------------------
*/
extern void WP_DropWeapon(gentity_t * dropper, vec3_t velocity);
#else
				NPCS.NPCInfo->behaviorState = BS_DEFAULT;
}
			return;
}
}
	if (!NPCS.NPCInfo->investigateDebounceTime)
	{
		//Starting out
		float minGoalReachedDistSquared = 64; //32*32;
		vec3_t has_path = { 0 };

		//Keep moving toward our tempGoal
		NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;

		VectorSubtract(NPCS.NPCInfo->tempGoal->r.currentOrigin, NPCS.NPC->r.currentOrigin, has_path);

		if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
		{
			minGoalReachedDistSquared = 64;
		}

		if (VectorLengthSquared(has_path) < minGoalReachedDistSquared)
		{
			//Close enough, just got there
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (!Q_irand(0, 1))
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			}
			else
			{
				NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			//Just got here, so Look around for a while
			NPCS.NPCInfo->investigateDebounceTime = level.time + Q_irand(3000, 10000);
		}
		else
		{
			//Keep moving toward goal
			NPC_MoveToGoal(qtrue);
		}
	}
	else
	{
		//We're there
		if (NPCS.NPCInfo->investigateDebounceTime > level.time)
		{
			//Still waiting around for a bit
			//Turn angles every now and then to look around
			if (NPCS.NPCInfo->tempGoal->waypoint != WAYPOINT_NONE)
			{
				if (!Q_irand(0, 30))
				{
					const int random_path_node = trap->Nav_GetNodeNumEdges(NPCS.NPCInfo->tempGoal->waypoint);

					if (random_path_node != WAYPOINT_NONE)
					{
						const int branchNum = Q_irand(0, random_path_node - 1);

						vec3_t branchPos = { 0 }, lookDir = { 0 };

						const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPCInfo->tempGoal->waypoint, branchNum);
						trap->Nav_GetNodePosition(nextWp, branchPos);

						VectorSubtract(branchPos, NPCS.NPCInfo->tempGoal->r.currentOrigin, lookDir);
						NPCS.NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(lookDir) + flrand(-45, 45));
					}
				}
			}
		}
		else
		{
			//Just finished waiting
			NPCS.NPC->waypoint = NAV_FindClosestWaypointForEnt(NPCS.NPC, WAYPOINT_NONE);

			if (NPCS.NPC->waypoint != WAYPOINT_NONE)
			{
				const int random_path_node = trap->Nav_GetNodeNumEdges(NPCS.NPC->waypoint);

				if (random_path_node != WAYPOINT_NONE)
				{
					const int branchNum = Q_irand(0, random_path_node - 1);

					const int nextWp = trap->Nav_GetNodeEdge(NPCS.NPC->waypoint, branchNum);
					trap->Nav_GetNodePosition(nextWp, NPCS.NPCInfo->tempGoal->r.currentOrigin);
					NPCS.NPCInfo->tempGoal->waypoint = nextWp;
				}

				NPCS.NPCInfo->investigateDebounceTime = 0;
				//Start moving toward our tempGoal
				NPCS.NPCInfo->goalEntity = NPCS.NPCInfo->tempGoal;
				NPC_MoveToGoal(qtrue);
			}
		}
	}

	NPC_UpdateAngles(qtrue, qtrue);
		}
#endif

static qboolean NPC_CanSurrender(void)
{
	if (SHR_NPC->client)
	{
		switch (SHR_NPC->client->NPC_class)
		{
		case CLASS_ATST:
		case CLASS_CLAW:
		case CLASS_DESANN:
#ifdef SP_GAME
		case CLASS_VADER:
		case CLASS_SITHLORD:
		case CLASS_GROGU:
#endif
		case CLASS_FISH:
		case CLASS_FLIER2:
		case CLASS_GALAK:
		case CLASS_GLIDER:
		case CLASS_GONK: // droid
		case CLASS_HOWLER:
		case CLASS_RANCOR:
		case CLASS_SAND_CREATURE:
		case CLASS_WAMPA:
		case CLASS_INTERROGATOR: // droid
		case CLASS_JAN:
		case CLASS_JEDI:
#ifdef SP_GAME
		case CLASS_AHSOKA:
#endif
		case CLASS_KYLE:
		case CLASS_LANDO:
		case CLASS_LIZARD:
		case CLASS_LUKE:
		case CLASS_MARK1: // droid
		case CLASS_MARK2: // droid
		case CLASS_GALAKMECH: // droid
		case CLASS_MINEMONSTER:
		case CLASS_MONMOTHA:
		case CLASS_MORGANKATARN:
		case CLASS_MOUSE: // droid
		case CLASS_MURJJ:
		case CLASS_PROBE: // droid
		case CLASS_PROTOCOL: // droid
		case CLASS_R2D2: // droid
		case CLASS_R5D2: // droid
		case CLASS_REBORN:
		case CLASS_REELO:
		case CLASS_REMOTE:
		case CLASS_SEEKER: // droid
		case CLASS_SENTRY:
		case CLASS_SHADOWTROOPER:
		case CLASS_SWAMP:
		case CLASS_TAVION:
		case CLASS_ALORA:
		case CLASS_TUSKEN:
		case CLASS_BOBAFETT:
#ifdef SP_GAME
		case CLASS_MANDALORIAN:
		case CLASS_JANGO:
		case CLASS_JANGODUAL:
#endif
		case CLASS_ROCKETTROOPER:
		case CLASS_SABER_DROID:
		case CLASS_ASSASSIN_DROID:
		case CLASS_DROIDEKA:
#ifndef SP_GAME
		case CLASS_SBD:
#endif
		case CLASS_HAZARD_TROOPER:
		case CLASS_PLAYER:
#ifdef SP_GAME
		case CLASS_PROJECTION:
		case CLASS_VEHICLE:
		case CLASS_GALEN:
		case CLASS_GUARD:
		case CLASS_YODA:
		case CLASS_BOC:
		case CLASS_JEDIMASTER:
		case CLASS_CALONORD:
#else
		case CLASS_VEHICLE:
		case CLASS_MANDALORIAN:
		case CLASS_WOOKIE:
#endif
			return qfalse;
		default:
			break;
		}
		if (!g_standard_humanoid(SHR_NPC))
		{
			return qfalse;
		}
		if (SHR_NPC->client->ps.weapon == WP_SABER)
		{
			return qfalse;
		}
	}
	if (SHR_NPCInfo)
	{
#ifdef SP_GAME
		if (NPC_IsSJEBoss(NPC))
		{
			return qfalse;
		}
#endif
		if (SHR_NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			return qfalse;
		}
		if (SHR_NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
		{
			return qfalse;
		}
		if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
		{
			return qfalse;
		}
		if (SHR_NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
		{
			return qfalse;
		}
	}
	return qtrue;
}

#ifdef SP_GAME
static void NPC_Surrender()
{
#else
/*
-------------------------
NPC_BSFlee
-------------------------
*/

void NPC_Surrender(void)
{
#endif
	//FIXME: say "don't shoot!" if we weren't already surrendering
	if (SHR_NPC->client->ps.weaponTime || PM_InKnockDown(&SHR_NPC->client->ps))
	{
		return;
	}
	//certain NPC classes should surrender
	if (!NPC_CanSurrender())
	{
		return;
	}
	if (SHR_NPC->s.weapon != WP_NONE &&
		SHR_NPC->s.weapon != WP_MELEE &&
		SHR_NPC->s.weapon != WP_SABER)
	{
#ifdef SP_GAME
		WP_DropWeapon(NPC, nullptr);
#else
		vec3_t tossAngle = { 0 };

		AngleVectors(NPCS.NPC->client->ps.viewangles, tossAngle, NULL, NULL);

		TossClientWeapon(NPCS.NPC, tossAngle, 500);
#endif
	}
	if (SHR_NPCInfo->surrenderTime < level.time - 5000)
	{
		//haven't surrendered for at least 6 seconds, tell them what you're doing
		//FIXME: need real dialogue EV_SURRENDER
		SHR_NPCInfo->blockedSpeechDebounceTime = 0; //make sure we say this
		G_AddVoiceEvent(SHR_NPC, Q_irand(EV_PUSHED1, EV_PUSHED3), 3000);
	}

	// Already Surrendering?  If So, Just Update Animations
	//------------------------------------------------------
	if (SHR_NPCInfo->surrenderTime > level.time)
	{
		if (SHR_NPC->client->ps.torsoAnim == BOTH_COWER1_START && SHR_NPC->client->ps.SHR_torsoAnimTimer <= 100)
		{
			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			SHR_NPCInfo->surrenderTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
		}
		if (SHR_NPC->client->ps.torsoAnim == BOTH_COWER1 && SHR_NPC->client->ps.SHR_torsoAnimTimer <= 100)
		{
			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_COWER1_STOP, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			SHR_NPCInfo->surrenderTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
		}
	}

	// New To The Surrender, So Start The Animation
	//----------------------------------------------
	else
	{
		if (SHR_NPC->client->NPC_class == CLASS_JAWA && SHR_NPC->client->ps.weapon == WP_NONE)
		{
			//an unarmed Jawa is very scared
			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_COWER1, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			//FIXME: stop doing this if decide to take off and run
		}
		else
		{
			// A Big Monster?  OR: Being Tracked By A Homing Rocket?  So Do The Cower Sequence
			//------------------------------------------
			if (SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->NPC_class == CLASS_RANCOR || !TIMER_Done(
				SHR_NPC, "rocketChasing"))
			{
				NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_COWER1_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			}

			// Otherwise, Use The Old Surrender "Arms In Air" Animation
			//----------------------------------------------------------
			else
			{
				NPC_SetAnim(SHR_NPC, SETANIM_TORSO, TORSO_SURRENDER_START, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
				SHR_NPC->client->ps.SHR_torsoAnimTimer = Q_irand(3000, 8000); // Pretend the anim lasts longer
			}
		}
		SHR_NPCInfo->surrenderTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer + 1000;
	}
}

qboolean NPC_CheckSurrender(void)
{
	if (!SHR_CVAR(g_AIsurrender).integer
		&& SHR_NPC->client->NPC_class != CLASS_UGNAUGHT
		&& SHR_NPC->client->NPC_class != CLASS_JAWA)
	{
		//not enabled
		return qfalse;
	}
#ifdef SP_GAME
	if (!Q3_TaskIDPending(NPC, TID_MOVE_NAV) //not scripted to go somewhere
		&& NPC->client->ps.groundEntityNum != ENTITYNUM_NONE //not in the air
		&& !NPC->client->ps.weaponTime && !PM_InKnockDown(&NPC->client->ps) //not firing and not on the ground
		&& NPC->enemy && NPC->enemy->client && NPC->enemy->enemy == NPC && NPC->enemy->s.weapon != WP_NONE && (NPC->
			enemy->s.weapon != WP_MELEE || (NPC->enemy->client->NPC_class == CLASS_RANCOR || NPC->enemy->client->
				NPC_class == CLASS_WAMPA)) //enemy is using a weapon or is a Rancor or Wampa
		&& NPC->enemy->health > 20 && NPC->enemy->painDebounceTime < level.time - 3000 && NPC->enemy->client->ps.
		forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
#else
	if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)NPCS.NPC, TID_MOVE_NAV)
		&& NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
		&& !NPCS.NPC->client->ps.weaponTime && !PM_InKnockDown(&NPCS.NPC->client->ps)
		&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->enemy == NPCS.NPC && NPCS.NPC->enemy->s.weapon
		!= WP_NONE && NPCS.NPC->enemy->s.weapon != WP_STUN_BATON
		&& NPCS.NPC->enemy->health > 20 && NPCS.NPC->enemy->painDebounceTime < level.time - 3000 && NPCS.NPC->enemy->
		client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time - 1000)
	{
#endif
		//don't surrender if scripted to run somewhere or if we're in the air or if we're busy or if we don't have an enemy or if the enemy is not mad at me or is hurt or not a threat or busy being attacked
		//FIXME: even if not in a group, don't surrender if there are other enemies in the PVS and within a certain range?
		if (SHR_NPC->s.weapon != WP_ROCKET_LAUNCHER
			&& SHR_NPC->s.weapon != WP_CONCUSSION
			&& SHR_NPC->s.weapon != WP_REPEATER
			&& SHR_NPC->s.weapon != WP_FLECHETTE
			&& SHR_NPC->s.weapon != WP_SABER)
		{
			//jedi and heavy weapons guys never surrender
			//FIXME: rework all this logic into some orderly fashion!!!
			if (SHR_NPC->s.weapon != WP_NONE)
			{
				//they have a weapon so they'd have to drop it to surrender
				//don't give up unless low on health
				if (SHR_NPC->health > 25 || SHR_NPC->health >= SHR_MAXHEALTH(SHR_NPC))
				{
					//rwwFIXMEFIXME: Keep max health not a ps state?
					return qfalse;
				}
#ifdef SP_GAME
				if (g_crosshairEntNum == NPC->s.number && NPC->painDebounceTime > level.time)
				{
					//if he just shot me, always give up
					//fall through
				}
				else
				{
					//don't give up unless facing enemy and he's very close
					if (!InFOV(player, NPC, 60, 30))
					{
						//I'm not looking at them
						return qfalse;
					}
					if (DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 65536/*256*256*/)
					{
						//they're not close
						return qfalse;
					}
					if (!gi.inPVS(NPC->currentOrigin, player->currentOrigin))
					{
#else
				if (NPC_SomeoneLookingAtMe(NPCS.NPC) && NPCS.NPC->painDebounceTime > level.time)
				{
					//if he just shot me, always give up
					//fall through
				}
				else
				{
					//don't give up unless facing enemy and he's very close
					if (!InFOV(NPCS.NPC->enemy, NPCS.NPC, 60, 30))
					{
						//I'm not looking at them
						return qfalse;
					}
					if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) < 65536/*256*256*/)
					{
						//they're not close
						return qfalse;
					}
					if (!trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
					{
#endif
						//they're not in the same room
						return qfalse;
					}
				}
					}
			if (!SHR_NPCInfo->group || SHR_NPCInfo->group && SHR_NPCInfo->group->numGroup <= 1)
			{
				//I'm alone but I was in a group//FIXME: surrender anyway if just melee or no weap?
#ifdef SP_GAME
				if (NPC->s.weapon == WP_NONE
					//NPC has a weapon
					|| NPC->enemy == player
					// SJE: enemy can be NULL here - guard the two lines below
					|| NPC->enemy && NPC->enemy->s.weapon == WP_SABER && NPC->enemy->client && NPC->enemy->client->ps.
					SaberActive()
					|| NPC->enemy && NPC->enemy->NPC && NPC->enemy->NPC->group && NPC->enemy->NPC->group->numGroup > 2)
				{
					//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
					if (NPC->enemy == player)
					{
						//player is the guy I'm running from
						if (g_crosshairEntNum == NPC->s.number)
						{
#else
				if (NPCS.NPC->s.weapon == WP_NONE
					//NPC has a weapon
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS
					// SJE: enemy can be NULL here (it is tested on the line above) - guard the two lines below
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->ps.
					saberHolstered < 2
					|| NPCS.NPC->enemy && NPCS.NPC->enemy->NPC && NPCS.NPC->enemy->NPC->group && NPCS.NPC->enemy->NPC->group->numGroup > 2)
				{
					//surrender only if have no weapon or fighting a player or jedi or if we are outnumbered at least 3 to 1
					if (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS)
					{
						//player is the guy I'm running from
						if (NPC_SomeoneLookingAtMe(NPCS.NPC))
						{
#endif
							//give up if player is aiming at me
							NPC_Surrender();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
#ifdef SP_GAME
						if (player->s.weapon == WP_SABER)
						{
							//player is using saber
							if (InFOV(NPC, player, 60, 30))
							{
								//they're looking at me
								if (DistanceSquared(NPC->currentOrigin, player->currentOrigin) < 16384/*128*128*/)
								{
									//they're close
									if (gi.inPVS(NPC->currentOrigin, player->currentOrigin))
									{
#else
						if (NPCS.NPC->enemy->s.weapon == WP_SABER)
						{
							//player is using saber
							if (InFOV(NPCS.NPC, NPCS.NPC->enemy, 60, 30))
							{
								//they're looking at me
								if (DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) <
									16384)
								{
									//they're close
									if (trap->InPVS(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
									{
#endif
										//they're in the same room
										NPC_Surrender();
										NPC_UpdateAngles(qtrue, qtrue);
										return qtrue;
									}
								}
							}
						}
									}
					else if (SHR_NPC->enemy)
					{
						//???
						//should NPC's surrender to others?
						if (InFOV(SHR_NPC, SHR_NPC->enemy, 30, 30))
						{
							//they're looking at me
							float max_dist = 64 + SHR_NPC->SHR_maxs[0] * 1.5 + SHR_NPC->enemy->SHR_maxs[0] * 1.5;
							max_dist *= max_dist;
							if (DistanceSquared(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin) < max_dist)
							{
								//they're close
								if (SHR_InPVS(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin))
								{
									//they're in the same room
									//FIXME: should player-team NPCs not fire on surrendered NPCs?
									NPC_Surrender();
									NPC_UpdateAngles(qtrue, qtrue);
									return qtrue;
								}
							}
						}
					}
								}
							}
						}
					}
	return qfalse;
				}

#ifndef SP_GAME
extern void G_SoundOnEnt(gentity_t * ent, soundChannel_t channel, const char* sound_path);
#endif

static void NPC_JawaFleeSound(void)
{
	if (SHR_NPC
		&& SHR_NPC->client
		&& SHR_NPC->client->NPC_class == CLASS_JAWA
		&& !Q_irand(0, 3)
		&& SHR_NPCInfo->blockedSpeechDebounceTime < level.time
		&& !SHR_TaskIDPending(SHR_NPC, TID_CHAN_VOICE))
	{
#ifdef SP_GAME
		//ooteenee!!!!
		//Com_Printf( "ooteenee!!!!\n" );
		G_SoundOnEnt(NPC, CHAN_VOICE, "sound/chars/jawa/misc/ooh-tee-nee.wav");
		SHR_NPCInfo->blockedSpeechDebounceTime = level.time + 2000;
	}
}

extern gentity_t* NPC_SearchForWeapons();

qboolean NPC_BSFlee()
{
#else
		//ooteenee!!!!
		G_SoundOnEnt(NPCS.NPC, CHAN_VOICE, "sound/chars/jawa/misc/ooh-tee-nee.mp3");
		SHR_NPCInfo->blockedSpeechDebounceTime = level.time + 2000;
}
						}

extern gentity_t* NPC_SearchForWeapons(void);

/*
SP's NPC_BSFlee (DH 2026-11-03, NPC parity batch C): flee on the steering layer (NPC_steer.c). Run straight away from
an enemy that is too close, else to the escape point (a combat point away from the enemy, re-chosen every 2.5 s once
reached) or, failing that, to the waypoint farthest from the enemy; on the way pick up a dropped weapon there is a safe
way to; give up (surrender) when it has not got anywhere for 3 s once the panic is over. MP keeps its NPC_CheckGetNewWeapon
at the end.
*/
void NPC_BSFlee(void)
{
#endif
	float enemy_too_close_dist = 50.0f;
	SHR_bool reached_escape_point = qfalse;
	const SHR_bool in_surrender = level.time < SHR_NPCInfo->surrenderTime;

	// Check For Enemies And Alert Events
	//------------------------------------
#ifdef SP_GAME
	NPC_CheckEnemy(qtrue, qfalse);
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER, qfalse);
	if (NPC->enemy && G_ClearLOS(NPC, NPC->enemy))
	{
#else
	NPC_CheckEnemy(qtrue, qfalse, qtrue);
	NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_DANGER);
	if (NPCS.NPC->enemy && NPC_ClearLOS4(NPCS.NPC->enemy))
	{
#endif
		SHR_NPCInfo->enemyLastSeenTime = level.time;
	}
	const SHR_bool enemy_recently_seen = SHR_NPC->enemy && level.time - SHR_NPCInfo->enemyLastSeenTime < 3000;
	if (enemy_recently_seen)
	{
		if (SHR_NPC->enemy->client && SHR_NPC->enemy->client->NPC_class == CLASS_RANCOR)
		{
			enemy_too_close_dist = 400.0f;
		}
		enemy_too_close_dist += SHR_NPC->SHR_maxs[0] + SHR_NPC->enemy->SHR_maxs[0];
	}

	// Look For Weapons To Pick Up
	//-----------------------------
	if (enemy_recently_seen && // Is There An Enemy Near?
		SHR_NPC->client->NPC_class != CLASS_PRISONER && // Prisoners can't pickup weapons
		SHR_NPCInfo->rank > RANK_CIVILIAN && // Neither can civilians
		TIMER_Done(SHR_NPC, "panic") && // Panic causes him to run for a bit, don't pickup weapons
		TIMER_Done(SHR_NPC, "CheckForWeaponToPickup") &&
		G_CanPickUpWeapons(SHR_NPC) //Allowed To Pick Up Dropped Weapons
		)
	{
		gentity_t* found_weap = NPC_SearchForWeapons();

		// Ok, There Is A Weapon!  Try Going To It!
		//------------------------------------------
#ifdef SP_GAME
		if (found_weap && NAV::SafePathExists(NPC->currentOrigin, found_weap->currentOrigin,
			NPC->enemy->currentOrigin, 150.0f))
		{
			NAV::ClearPath(NPC); // Remove Any Old Path
#else
		if (found_weap && NAV_SafePathExists(NPCS.NPC->r.currentOrigin, found_weap->r.currentOrigin,
			NPCS.NPC->enemy->r.currentOrigin, 150.0f))
		{
#endif

			SHR_NPCInfo->goalEntity = found_weap; // Change Our Target Goal
			SHR_NPCInfo->goalRadius = 30.0f; // 30 good enough?

			TIMER_Set(SHR_NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000) * 10);
		}

		// Look Again Soon
		//-----------------
		else
		{
			TIMER_Set(SHR_NPC, "CheckForWeaponToPickup", Q_irand(1000, 5000));
		}
		}

	// If Attempting To Get To An Entity That Is Gone, Clear The Pointer
	//-------------------------------------------------------------------
	if (SHR_NPCInfo->goalEntity
		&& !SHR_TaskIDPending(SHR_NPC, TID_MOVE_NAV)
		&& SHR_NPC->enemy
		&& Distance(SHR_NPCInfo->goalEntity->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin) < enemy_too_close_dist)
	{
		//our goal is too close to our enemy, dump it...
		SHR_NPCInfo->goalEntity = NULL;
	}
	if (SHR_NPCInfo->goalEntity && !SHR_NPCInfo->goalEntity->inuse)
	{
		SHR_NPCInfo->goalEntity = NULL;
	}
	const SHR_bool has_escape_point = SHR_NPCInfo->goalEntity && SHR_NPCInfo->goalRadius != 0.0f;

	STEER_Activate(SHR_NPC);
	{
		// Have We Reached The Escape Point?
		//-----------------------------------
		if (has_escape_point && STEER_ReachedEnt(SHR_NPC, SHR_NPCInfo->goalEntity, SHR_GoalDistance(SHR_NPCInfo)))
		{
			if (SHR_TaskIDPending(SHR_NPC, TID_MOVE_NAV))
			{
				SHR_TaskIDComplete(SHR_NPC, TID_MOVE_NAV);
			}
			reached_escape_point = qtrue;
		}

		// If Super Close To The Enemy, Run In The Other Direction
		//---------------------------------------------------------
		if (enemy_recently_seen &&
			Distance(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) < enemy_too_close_dist)
		{
			STEER_Evade(SHR_NPC, SHR_NPC->enemy);
			STEER_AvoidCollisions(SHR_NPC, NULL);
		}

		// If Already At The Escape Point, Or Surrendering, Don't Move
		//-------------------------------------------------------------
		else if (reached_escape_point || in_surrender)
		{
			STEER_Stop(SHR_NPC);
		}
		else
		{
			SHR_bool move_success = qfalse;
			// Try To Get To The Escape Point
			//--------------------------------
			if (has_escape_point)
			{
				move_success = STEER_GoToEnt(SHR_NPC, SHR_NPCInfo->goalEntity, 1.0f, qtrue);
				if (!move_success)
				{
					move_success = STEER_NavToEnt(SHR_NPC, SHR_NPCInfo->goalEntity, SHR_NPCInfo->goalRadius, 0.3f);
				}
			}

			// Cant Get To The Escape Point, So If There Is An Enemy
			//-------------------------------------------------------
			if (!move_success && enemy_recently_seen)
			{
				// Try To Get To The Farthest Combat Point From Him
				//--------------------------------------------------
#ifdef SP_GAME
				const NAV::TNodeHandle nbr = NAV::ChooseFarthestNeighbor(NPC, NPC->enemy->currentOrigin, 0.25f);
				if (nbr > 0)
				{
					move_success = STEER::GoTo(NPC, NAV::GetNodePosition(nbr), true);
					if (!move_success)
					{
						move_success = NAV::GoTo(NPC, nbr, 0.3f);
					}
				}
#else
				const int nbr = NAV_ChooseFarthestNeighbor(NPCS.NPC, NPCS.NPC->enemy->r.currentOrigin, 0.25f);
				vec3_t nbrPos = { 0 };
				if (nbr > 0 && NAV_NodePosition(nbr, nbrPos))
				{
					move_success = STEER_GoToPos(NPCS.NPC, nbrPos, 1.0f, qtrue);
					if (!move_success)
					{
						move_success = NAV_GoToPos(NPCS.NPC, nbrPos, 16.0f);
					}
				}
#endif
			}

			// If We Still Can't (Or Don't Need To) Move, Just Stop
			//------------------------------------------------------
			if (!move_success)
			{
				STEER_Stop(SHR_NPC);
			}
		}
	}
	STEER_DeActivate(SHR_NPC, &SHR_ucmd);

	// Is There An Enemy Around?
	//---------------------------
#ifdef SP_GAME
	if (enemy_recently_seen)
	{
#else
	if (enemy_recently_seen && NPCS.NPC->enemy) // (MP: still there after the move)
	{
#endif
		// Time To Surrender?
		//--------------------
		if (TIMER_Done(SHR_NPC, "panic"))
		{
			//done panicking, time to realize we're dogmeat, if we haven't been able to flee for a few seconds
			if (level.time - STEER_LastMoveTime(SHR_NPC) > 3000
				&& level.time - SHR_NPCInfo->surrenderTime > 3000) //and haven't just finished surrendering
			{
				NPC_FaceEnemy(qtrue);
				NPC_Surrender();
			}
		}

		// Time To Choose A New Escape Point?
		//------------------------------------
		if ((!has_escape_point || reached_escape_point) && TIMER_Done(SHR_NPC, "FindNewEscapePointDebounce"))
		{
			TIMER_Set(SHR_NPC, "FindNewEscapePointDebounce", 2500);

			const int escape_point = NPC_FindCombatPoint(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE, 128, -1);
			if (escape_point != -1)
			{
				NPC_JawaFleeSound();
				NPC_SetCombatPoint(escape_point);
				NPC_SetMoveGoal(SHR_NPC, level.combatPoints[escape_point].origin, 8, qtrue, escape_point, NULL);
			}
		}
	}

	// If Only Temporarly In Flee, Think About Perhaps Returning To Combat
	//---------------------------------------------------------------------
	if (SHR_NPCInfo->tempBehavior == BS_FLEE &&
		TIMER_Done(SHR_NPC, "flee") &&
		SHR_NPC->s.weapon != WP_NONE &&
		SHR_NPC->s.weapon != WP_MELEE
		)
	{
		SHR_NPCInfo->tempBehavior = BS_DEFAULT;
	}

	// Always Update Angles
	//----------------------
	NPC_UpdateAngles(qtrue, qtrue);
	if (reached_escape_point)
	{
#ifdef SP_GAME
		return qtrue;
	}
	return qfalse;
#else
		return;
	}

	NPC_CheckGetNewWeapon();
#endif
	}

void NPC_StartFlee(gentity_t * enemy, vec3_t danger_point, const int danger_level, const int flee_time_min,
	const int flee_time_max)
{
#ifndef SP_GAME
	int cp = -1;
#endif
	if (SHR_TaskIDPending(SHR_NPC, TID_MOVE_NAV))
	{
		//running somewhere that a script requires us to go, don't interrupt that!
		return;
	}

	if (SHR_NPCInfo->scriptFlags & SCF_DONT_FLEE) // no flee for you
	{
		return;
	}

	//if have a fleescript, run that instead
	if (G_ActivateBehavior(SHR_NPC, BSET_FLEE))
	{
		return;
	}
	//FIXME: play a flee sound?  Appropriate to situation?
	if (enemy)
	{
		NPC_JawaFleeSound();
		G_SetEnemy(SHR_NPC, enemy);
	}

#ifdef SP_GAME
	//FIXME: if don't have a weapon, find nearest one we have a route to and run for it?
	int cp = -1;
#endif

	//FIXME: if don't have a weapon, find nearest one we have a route to and run for it?
	if (danger_level > AEL_DANGER || SHR_NPC->s.weapon == WP_NONE || (!SHR_NPCInfo->group || SHR_NPCInfo->group->numGroup <= 1)
		&& SHR_NPC->health <= 10)
	{
		//IF either great danger OR I have no weapon OR I'm alone and low on health, THEN try to find a combat point out of PVS
		cp = NPC_FindCombatPoint(SHR_NPC->SHR_currentOrigin, danger_point, SHR_NPC->SHR_currentOrigin, CP_COVER | CP_AVOID | CP_HAS_ROUTE | CP_NO_PVS, 128, -1);
	}
	//FIXME: still happens too often...
	if (cp == -1)
	{
		//okay give up on the no PVS thing
		cp = NPC_FindCombatPoint(SHR_NPC->SHR_currentOrigin, danger_point, SHR_NPC->SHR_currentOrigin, CP_COVER | CP_AVOID | CP_HAS_ROUTE, 128, -1);
		if (cp == -1)
		{
			//okay give up on the avoid
			cp = NPC_FindCombatPoint(SHR_NPC->SHR_currentOrigin, danger_point, SHR_NPC->SHR_currentOrigin, CP_COVER | CP_HAS_ROUTE, 128, -1);
			if (cp == -1)
			{
				//okay give up on the cover
				cp = NPC_FindCombatPoint(SHR_NPC->SHR_currentOrigin, danger_point, SHR_NPC->SHR_currentOrigin, CP_HAS_ROUTE, 128, -1);
			}
		}
	}

	//see if we got a valid one
	if (cp != -1)
	{
		//found a combat point
		NPC_SetCombatPoint(cp);
		NPC_SetMoveGoal(SHR_NPC, level.combatPoints[cp].origin, 8, qtrue, cp, NULL);
#ifdef SP_GAME
		NPCInfo->behaviorState = BS_HUNT_AND_KILL;
		NPCInfo->tempBehavior = BS_DEFAULT;
#endif
	}
	else
	{
		//need to just run like hell!
		if (SHR_NPC->s.weapon != WP_NONE)
		{
			return; //let's just not flee?
		}
#ifdef SP_GAME
		//FIXME: other evasion AI?  Duck?  Strafe?  Dodge?
		NPCInfo->tempBehavior = BS_FLEE;
		//Run straight away from here... FIXME: really want to find farthest waypoint/navgoal from this pos... maybe based on alert event radius?
		NPC_SetMoveGoal(NPC, danger_point, 0, qtrue);
		//store the danger point
		VectorCopy(danger_point, NPCInfo->investigateGoal); //FIXME: make a new field for this?
	}

	if (danger_level > AEL_DANGER //geat danger always makes people turn and run
		|| NPC->s.weapon == WP_NONE //melee/unarmed guys turn and run, others keep facing you and shooting
		|| NPC->s.weapon == WP_MELEE
		|| NPC->s.weapon == WP_TUSKEN_STAFF)
	{
#else
		NPC_SetMoveGoal(NPCS.NPC, NPCS.NPC->r.currentOrigin, 0, qtrue, cp, NULL);
	}

	if (danger_level > AEL_DANGER //geat danger always makes people turn and run
		|| NPCS.NPC->s.weapon == WP_NONE //melee/unarmed guys turn and run, others keep facing you and shooting
		|| NPCS.NPC->s.weapon == WP_MELEE) //RAFIXME - impliment weapon?
	{
#endif
		SHR_NPCInfo->tempBehavior = BS_FLEE; //we don't want to do this forever!
	}

	//FIXME: localize this Timer?
	TIMER_Set(SHR_NPC, "attackDelay", Q_irand(500, 2500));
	//FIXME: is this always applicable?
	SHR_NPCInfo->squadState = SQUAD_RETREAT;
	TIMER_Set(SHR_NPC, "flee", Q_irand(flee_time_min, flee_time_max));
	TIMER_Set(SHR_NPC, "panic", Q_irand(1000, 4000)); //how long to wait before trying to nav to a dropped weapon
	TIMER_Set(SHR_NPC, "duck", 0);
}

void G_StartFlee(gentity_t * self, gentity_t * enemy, vec3_t danger_point, const int danger_level,
	const int flee_time_min,
	const int flee_time_max)
{
	if (!self->NPC)
	{
		//player
		return;
	}
	SaveNPCGlobals();
	SetNPCGlobals(self);

	NPC_StartFlee(enemy, danger_point, danger_level, flee_time_min, flee_time_max);

	RestoreNPCGlobals();
}

void NPC_BSEmplaced(void)
{
#ifndef SP_GAME
	qboolean enemyLOS = qfalse;
	qboolean enemyCS = qfalse;
	qboolean faceEnemy = qfalse;
	qboolean shoot = qfalse;
#endif

	//Don't do anything if we're hurt
	if (SHR_NPC->painDebounceTime > level.time)
	{
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

	if (SHR_NPCInfo->scriptFlags & SCF_FIRE_WEAPON)
	{
		WeaponThink();
	}

	//If we don't have an enemy, just idle
#ifdef SP_GAME
	if (NPC_CheckEnemyExt() == qfalse)
	{
#else
	if (NPC_CheckEnemyExt(qfalse) == qfalse)
	{
#endif
		if (!Q_irand(0, 30))
		{
			SHR_NPCInfo->desiredYaw = SHR_NPC->s.angles[1] + Q_irand(-90, 90);
		}
		if (!Q_irand(0, 30))
		{
			SHR_NPCInfo->desiredPitch = Q_irand(-20, 20);
		}
		NPC_UpdateAngles(qtrue, qtrue);
		return;
	}

#ifdef SP_GAME
	qboolean enemyLOS = qfalse;
	qboolean enemyCS = qfalse;
	qboolean faceEnemy = qfalse;
	qboolean shoot = qfalse;
#endif

	if (SHR_ClearLOSEnt(SHR_NPC->enemy))
	{
		vec3_t impact_pos = { 0 };
		enemyLOS = qtrue;

		const int hit = NPC_ShotEntity(SHR_NPC->enemy, impact_pos);
		const gentity_t* hitEnt = &g_entities[hit];

		if (hit == SHR_NPC->enemy->s.number || hitEnt && hitEnt->takedamage)
		{
			//can hit enemy or will hit glass or other minor breakable (or in emplaced gun), so shoot anyway
			enemyCS = qtrue;
			NPC_AimAdjust(2); //adjust aim better longer we have clear shot at enemy
			VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPCInfo->enemyLastSeenLocation);
		}
	}

	if (enemyLOS)
	{
		//FIXME: no need to face enemy if we're moving to some other goal and he's too far away to shoot?
		faceEnemy = qtrue;
	}
	if (enemyCS)
	{
		shoot = qtrue;
	}

	if (faceEnemy)
	{
		//face the enemy
		NPC_FaceEnemy(qtrue);
	}
	else
	{
		//we want to face in the dir we're running
		NPC_UpdateAngles(qtrue, qtrue);
	}

	if (SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		shoot = qfalse;
	}

	if (SHR_NPC->enemy && SHR_NPC->enemy->enemy)
	{
#ifdef SP_GAME
		if (NPC->enemy->s.weapon == WP_SABER && NPC->enemy->enemy->s.weapon == WP_SABER)
		{
#else
		// (2026-12-20) The enemy's enemy need not be a figure. The server crashed here (access violation, crash log of
		// 2026-12-20, map vjun1): a player's enemy pointer still named the slot of an NPC that was gone, and a dropped
		// saber had taken that slot (a saber as its weapon, no client). G_FreeEntity takes such a pointer back now; this
		// check stays for whatever else may get there. SP does not look at the team here at all.
		if (NPCS.NPC->enemy->s.weapon == WP_SABER && NPCS.NPC->enemy->enemy->s.weapon == WP_SABER &&
			NPCS.NPC->enemy->enemy->client &&
			NPCS.NPC->enemy->enemy->client->playerTeam == NPCS.NPC->client->playerTeam)
		{
#endif
			//don't shoot at an enemy jedi who is fighting another jedi, for fear of injuring one or causing rogue blaster deflections (a la Obi Wan/Vader duel at end of ANH)
			shoot = qfalse;
		}
		}
	if (shoot)
	{
		//try to shoot if it's time
		if (!(SHR_NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
		{
			WeaponThink();
		}
	}
	}

#ifndef SP_GAME
/*
NPC_BSRevivePlayer

Missions: a friendly NPC goes to a downed player and revives him (2026-12-25, dennis; g_target.c chooses him,
g_missionNPCReviver). In place of his own behavior: qfalse = that one goes on as always
*/
extern qboolean in_camera;
#define REVIVE_WORK_DIST	72.0f	// (the reach is 96, MISSION_DOWN_RANGE)
#define REVIVE_FIGHT_DIST	192.0f	// an enemy nearer than this he fights first

qboolean NPC_BSRevivePlayer(void)
{
	gentity_t* self = NPCS.NPC;
	gentity_t* downed = G_MissionNPCReviveTarget(self);
	const gentity_t* enemy = self->enemy;
	vec3_t to_him = { 0 };
	trace_t tr;

	if (!downed || in_camera || self->client->ps.saberLockTime > level.time || self->client->ps.weaponTime > 0
		&& self->client->ps.weapon == WP_SABER && Distance(self->client->ps.origin, downed->client->ps.origin) > REVIVE_WORK_DIST)
	{
		G_MissionNPCReviveWork(self, &NPCS.ucmd, NULL);
		return qfalse;
	}
	if (enemy && enemy->inuse && enemy->health > 0
		&& Distance(enemy->r.currentOrigin, self->r.currentOrigin) < REVIVE_FIGHT_DIST && NPC_ClearLOS4(self->enemy))
	{
		G_MissionNPCReviveWork(self, &NPCS.ucmd, NULL);
		return qfalse;
	}
	if (NPC_Jumping())
	{
		return qtrue;
	}

	VectorSubtract(downed->r.currentOrigin, self->r.currentOrigin, to_him);
	if (VectorLength(to_him) < REVIVE_WORK_DIST && self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		trap->Trace(&tr, self->r.currentOrigin, NULL, NULL, downed->r.currentOrigin, self->s.number, CONTENTS_SOLID, qfalse, 0, 0);
		if (tr.fraction >= 1.0f)
		{
			NPCS.ucmd.buttons = 0;
			NPCS.NPCInfo->desiredYaw = AngleNormalize360(vectoyaw(to_him));
			NPCS.NPCInfo->desiredPitch = 0.0f;
			G_MissionNPCReviveWork(self, &NPCS.ucmd, downed);
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	G_MissionNPCReviveWork(self, &NPCS.ucmd, NULL);

	// on the way to him: his own goal stays as it was
	{
		gentity_t* old_goal = NPCS.NPCInfo->goalEntity;
		const int old_radius = NPCS.NPCInfo->goalRadius;

		NPCS.NPCInfo->goalEntity = downed;
		NPCS.NPCInfo->goalRadius = (int)(REVIVE_WORK_DIST * 0.75f);
		NPCS.ucmd.buttons &= ~BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
		NPCS.NPCInfo->goalEntity = old_goal;
		NPCS.NPCInfo->goalRadius = old_radius;
	}
	NPC_UpdateAngles(qtrue, qtrue);
	return qtrue;
}
#endif