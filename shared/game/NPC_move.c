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

//
// NPC_move.cpp
//

#include "game/b_local.h"
#include "game/g_nav.h"
#ifdef SP_GAME
#include "game/anims.h"
#include "game/g_navigator.h"

navInfo_t frameNavInfo;

constexpr auto APEX_HEIGHT = 200.0f;

static qboolean NPC_TryJump();
// -----------------------------------------------------------------------------
// NPCMove_Animationstyletable
// Movement-side animation style resolver for NPC entities.
// Cleaned to match final animFlags_t and Animationstyles_t enum.
// -----------------------------------------------------------------------------
static animFlags_t NPCMove_Animationstyletable(const gentity_t* NPC)
{
	animFlags_t flags{};
	if (!NPC || !NPC->client)
	{
		Com_Printf("NPCMove_Animationstyletable: NPC or NPC->client is null\n");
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
#include "game/NPC_steer.h"
#include "game/anims.h"
#include "game/bg_public.h"
#include <qcommon/q_platform.h>
#include "game/g_local.h"
#include <qcommon/q_math.h>
#include <qcommon/q_shared.h>

navInfo_t frameNavInfo;

static qboolean NPC_TryJump_Final();

void npc_conversation_animation(void)
{
	// Random animation selection (1–10)
	const int randAnim = Q_irand(1, 10);

	switch (randAnim)
	{
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		NPC_SetAnim(NPCS.NPC,
			SETANIM_TORSO,
			BOTH_TALK2,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;

	case 6:
	case 7:
	case 8:
	case 9:
	default:
		NPC_SetAnim(NPCS.NPC,
			SETANIM_TORSO,
			BOTH_TALK1,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	}
}
#endif

static qboolean NPC_Jump(vec3_t dest, const int goalEntNum)
{
	//FIXME: if land on enemy, knock him down & jump off again
	float bestImpactDist = Q3_INFINITE; //fireSpeed,
#ifdef SP_GAME
	constexpr float minShotSpeed = 30.0f, max_shot_speed = 500.0f;
#else
	const float minShotSpeed = 30.0f, max_shot_speed = 500.0f;
#endif
	qboolean belowBlocked = qfalse, aboveBlocked = qfalse;
	vec3_t targetDir = { 0 }, shotVel = { 0 };
	trace_t trace;
	trajectory_t tr = SHR_ZERO;
	int hitCount = 0, aboveTries = 0, belowTries = 0;
#ifdef SP_GAME
	constexpr int maxHits = 10;
#else
	const int maxHits = 10;
#endif
	vec3_t bottom = { 0 };

	VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, targetDir);
	const float targetDist = VectorNormalize(targetDir);
	//make our shotSpeed reliant on the distance
	float originalShotSpeed = targetDist; //DistanceHorizontal( dest, NPC->currentOrigin )/2.0f;
	if (originalShotSpeed > max_shot_speed)
	{
		originalShotSpeed = max_shot_speed;
	}
	else if (originalShotSpeed < minShotSpeed)
	{
		originalShotSpeed = minShotSpeed;
	}
	float shotSpeed = originalShotSpeed;

	while (hitCount < maxHits)
	{
		vec3_t failCase = { 0 };
		VectorScale(targetDir, shotSpeed, shotVel);
		float travelTime = targetDist / shotSpeed;
		shotVel[2] += travelTime * 0.5 * SHR_NPC->client->ps.gravity;

		if (!hitCount)
		{
			//save the first one as the worst case scenario
			VectorCopy(shotVel, failCase);
		}

		if (qtrue) //tracePath )
		{
			vec3_t lastPos = { 0 };
#ifdef SP_GAME
			constexpr int timeStep = 250;
#else
			const int timeStep = 250;
#endif
			//do a rough trace of the path
			qboolean blocked = qfalse;

			VectorCopy(SHR_NPC->SHR_currentOrigin, tr.trBase);
			VectorCopy(shotVel, tr.trDelta);
			tr.trType = TR_GRAVITY;
			tr.trTime = level.time;
			travelTime *= 1000.0f;
			VectorCopy(SHR_NPC->SHR_currentOrigin, lastPos);

			//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
			for (int elapsedTime = timeStep; elapsedTime < floor(travelTime) + timeStep; elapsedTime += timeStep)
			{
				vec3_t testPos = { 0 };
				if ((float)(elapsedTime) > travelTime)
				{
					//cap it
					elapsedTime = floor(travelTime);
				}
				EvaluateTrajectory(&tr, level.time + elapsedTime, testPos);
				//FUCK IT, always check for do not enter...
				SHR_Trace(&trace, lastPos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, testPos, SHR_NPC->s.number,
					SHR_NPC->clipmask | CONTENTS_BOTCLIP);
				/*
				if ( testPos[2] < lastPos[2]
					&& elapsedTime < floor( travelTime ) )
				{//going down, haven't reached end, ignore botclip
					gi.trace( &trace, lastPos, NPC->mins, NPC->maxs, testPos, NPC->s.number, NPC->clipmask );
				}
				else
				{//going up, check for botclip
					gi.trace( &trace, lastPos, NPC->mins, NPC->maxs, testPos, NPC->s.number, NPC->clipmask|CONTENTS_BOTCLIP );
				}
				*/

				if (trace.allsolid || trace.startsolid)
				{
					//started in solid
					if (NAVDEBUG_showCollision)
					{
#ifdef SP_GAME
						CG_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND);
#else
						G_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND);
#endif
					}
					return qfalse; //you're hosed, dude
				}
				if (trace.fraction < 1.0f)
				{
					//hit something
					if (NAVDEBUG_showCollision)
					{
#ifdef SP_GAME
						CG_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND); // TryJump
#else
						G_DrawEdge(lastPos, trace.endpos, EDGE_RED_TWOSECOND); // TryJump
#endif
					}
					if (trace.entityNum == goalEntNum)
					{
						//hit the enemy, that's bad!
						blocked = qtrue;
						/*
						if ( g_entities[goalEntNum].client && g_entities[goalEntNum].client->ps.groundEntityNum == ENTITYNUM_NONE )
						{//bah, would collide in mid-air, no good
							blocked = qtrue;
						}
						else
						{//he's on the ground, good enough, I guess
							//Hmm, don't want to land on him, though...?
						}
						*/
						break;
					}
					if (trace.contents & CONTENTS_BOTCLIP)
					{
						//hit a do-not-enter brush
						blocked = qtrue;
						break;
					}
					if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, dest) < 4096)
						//hit within 64 of desired location, should be okay
					{
						//close enough!
						break;
					}
					//FIXME: maybe find the extents of this brush and go above or below it on next try somehow?
					const float impactDist = DistanceSquared(trace.endpos, dest);
					if (impactDist < bestImpactDist)
					{
						bestImpactDist = impactDist;
						VectorCopy(shotVel, failCase);
					}
					blocked = qtrue;
					break;
				}
				if (NAVDEBUG_showCollision)
				{
#ifdef SP_GAME
					CG_DrawEdge(lastPos, testPos, EDGE_WHITE_TWOSECOND); // TryJump
#else
					G_DrawEdge(lastPos, testPos, EDGE_WHITE_TWOSECOND); // TryJump
#endif
				}
				if (elapsedTime == floor(travelTime))
				{
					//reached end, all clear
					if (trace.fraction >= 1.0f)
					{
						//hmm, make sure we'll land on the ground...
						//FIXME: do we care how far below ourselves or our dest we'll land?
						VectorCopy(trace.endpos, bottom);
						bottom[2] -= 128;
						SHR_Trace(&trace, trace.endpos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, bottom, SHR_NPC->s.number, SHR_NPC->clipmask);
#ifdef SP_GAME
						if (trace.fraction >= 1.0f)
						{
#else
						if (trace.fraction >= 1.0f || !npc_check_fall_position_ok(NPCS.NPC, trace.endpos))
						{
#endif
							//would fall too far
							blocked = qtrue;
						}
						}
					break;
					}
				//all clear, try next slice
				VectorCopy(testPos, lastPos);
				}
			if (blocked)
			{
#ifdef SP_GAME
				constexpr float speedStep = 50.0f;
#else
				const float speedStep = 50.0f;
#endif
				//hit something, adjust speed (which will change arc)
				hitCount++;
				//alternate back and forth between trying an arc slightly above or below the ideal
				if (hitCount % 2 && !belowBlocked)
				{
					//odd
					belowTries++;
					shotSpeed = originalShotSpeed - belowTries * speedStep;
				}
				else if (!aboveBlocked)
				{
					//even
					aboveTries++;
					shotSpeed = originalShotSpeed + aboveTries * speedStep;
				}
				else
				{
					//can't go any higher or lower
					hitCount = maxHits;
					break;
				}
				if (shotSpeed > max_shot_speed)
				{
					shotSpeed = max_shot_speed;
					aboveBlocked = qtrue;
				}
				else if (shotSpeed < minShotSpeed)
				{
					shotSpeed = minShotSpeed;
					belowBlocked = qtrue;
				}
			}
			else
			{
				//made it!
				break;
			}
			}
		}

	if (hitCount >= maxHits)
	{
		//NOTE: worst case scenario, use the one that impacted closest to the target (or just use the first try...?)
		return qfalse;
		//NOTE: or try failcase?
		//VectorCopy( failCase, NPC->client->ps.velocity );
		//return qtrue;
	}
	VectorCopy(shotVel, SHR_NPC->client->ps.velocity);
	return qtrue;
	}

#ifdef SP_GAME
constexpr auto NPC_JUMP_PREP_BACKUP_DIST = 34.0f;

trace_t mJumpTrace;

static qboolean NPC_CanTryJump(void)
{
	if (!(NPCInfo->scriptFlags & SCF_NAV_CAN_JUMP) || // Can't Jump
		NPCInfo->scriptFlags & SCF_NO_ACROBATICS || // If Can't Jump At All
		level.time < NPCInfo->jumpBackupTime || // If Backing Up, Don't Try The Jump Again
		level.time < NPCInfo->jumpNextCheckTime || // Don't Even Try To Jump Again For This Amount Of Time
		NPCInfo->jumpTime || // Don't Jump If Already Going
		PM_InKnockDown(&NPC->client->ps) || // Don't Jump If In Knockdown
		PM_InRoll(&NPC->client->ps) || // ... Or Roll
		NPC->client->ps.groundEntityNum == ENTITYNUM_NONE // ... Or In The Air
		)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean NPC_TryJump(const vec3_t & pos, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 2000);

		VectorCopy(pos, NPCInfo->jumpDest);

		// Can't Try To Jump At A Point In The Air
		//-----------------------------------------
		{
			vec3_t groundTest = {};
			VectorCopy(pos, groundTest);
			groundTest[2] += NPC->mins[2] * 3;
			gi.trace(&mJumpTrace, NPCInfo->jumpDest, vec3_origin, vec3_origin, groundTest, NPC->s.number, NPC->clipmask,
				static_cast<EG2_Collision>(0), 0);
			if (mJumpTrace.fraction >= 1.0f)
			{
				return qfalse; //no ground = no jump
			}
		}
		NPCInfo->jumpTarget = nullptr;
		NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -450;
		NPCInfo->jumpTime = 0;
		NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}

qboolean NPC_TryJump(gentity_t * goal, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 3000);
#else
#define NPC_JUMP_PREP_BACKUP_DIST 34.0f

trace_t mJumpTrace;

static qboolean NPC_CanTryJump(void)
{
	if (!(NPCS.NPCInfo->scriptFlags & SCF_NAV_CAN_JUMP) || // Can't Jump
		NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS || // If Can't Jump At All
		level.time < NPCS.NPCInfo->jumpBackupTime || // If Backing Up, Don't Try The Jump Again
		level.time < NPCS.NPCInfo->jumpNextCheckTime || // Don't Even Try To Jump Again For This Amount Of Time
		NPCS.NPCInfo->jumpTime || // Don't Jump If Already Going
		PM_InKnockDown(&NPCS.NPC->client->ps) || // Don't Jump If In Knockdown
		BG_InRoll(&NPCS.NPC->client->ps, NPCS.NPC->client->ps.legsAnim) || // ... Or Roll
		NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}
	return qtrue;
}

qboolean NPC_TryJump(void);

void NPC_JumpSound();
void NPC_JumpAnimation();

qboolean NPC_TryJump(void)
{
	//
	vec3_t targetDirection = { 0 };

	// Get The Direction And Distances To The Target
	//-----------------------------------------------
	VectorSubtract(NPCS.NPCInfo->jumpDest, NPCS.NPC->r.currentOrigin, targetDirection);
	targetDirection[2] = 0.0f;
	const float targetDistanceXY = VectorNormalize(targetDirection);
	const float targetDistanceZ = NPCS.NPCInfo->jumpDest[2] - NPCS.NPC->r.currentOrigin[2];

	if (targetDistanceXY > NPCS.NPCInfo->jumpMaxXYDist ||
		targetDistanceZ < NPCS.NPCInfo->jumpMazZDist)
	{
		return qfalse;
	}

	// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
	//-------------------------------------------------------------------------------
	if (TIMER_Done(NPCS.NPC, "jumpBackupDebounce"))
	{
		vec3_t actorProjectedTowardTarget = { 0 };
		VectorMA(NPCS.NPC->r.currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
		trap->Trace(&mJumpTrace, NPCS.NPC->r.currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget,
			NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
		if (mJumpTrace.fraction < 1.0f ||
			mJumpTrace.allsolid ||
			mJumpTrace.startsolid)
		{
			if (NAVDEBUG_showCollision)
			{
				G_DrawEdge(NPCS.NPC->r.currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND);
			}

			NPCS.NPCInfo->jumpBackupTime = level.time + 1000;
			TIMER_Set(NPCS.NPC, "jumpBackupDebounce", 5000);
			return qtrue;
		}
	}

	const qboolean WithinForceJumpRange = fabs(targetDistanceZ) > 0 || targetDistanceXY > 128;

	if (!WithinForceJumpRange)
	{
		return qfalse;
	}

	// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
	//-------------------------------------------------------------------------------------------------------
	if (NPCS.NPCInfo->jumpTarget)
	{
		//racc - We're jumping to an entity
		const float minSafeRadius = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPCInfo->jumpTarget->r.maxs[0] * 1.5f;
		const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

		if (DistanceSquared(NPCS.NPCInfo->jumpDest, NPCS.NPCInfo->jumpTarget->r.currentOrigin) < minSafeRadiusSq)
		{
			vec3_t startPos = { 0 };
			vec3_t groundTest = { 0 };
			VectorCopy(NPCS.NPCInfo->jumpDest, startPos);

			groundTest[2] = NPCS.NPCInfo->jumpDest[2] + (NPCS.NPC->r.mins[2] - 32);

			for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
			{
				NPCS.NPCInfo->jumpSide++;
				if (NPCS.NPCInfo->jumpSide > 7)
				{
					NPCS.NPCInfo->jumpSide = 0;
				}

				switch (NPCS.NPCInfo->jumpSide)
				{
				case 0:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 1:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 2:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 3:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 4:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 5:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 6:
					NPCS.NPCInfo->jumpDest[0] = startPos[0];
					NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 7:
					NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCS.NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
					break;
				default:;
				}

				groundTest[0] = NPCS.NPCInfo->jumpDest[0];
				groundTest[1] = NPCS.NPCInfo->jumpDest[1];

				trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, groundTest,
					NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number,
					NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
				if (mJumpTrace.fraction < 1.0f &&
					!mJumpTrace.allsolid &&
					!mJumpTrace.startsolid)
				{
					break;
				}

				if (NAVDEBUG_showCollision)
				{
					G_DrawEdge(NPCS.NPCInfo->jumpDest, groundTest, EDGE_RED_TWOSECOND);
				}
			}

			// If All Traces Failed, Just Try Going Right Back At The Target Location
			//------------------------------------------------------------------------
			if (mJumpTrace.fraction >= 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				VectorCopy(startPos, NPCS.NPCInfo->jumpDest);
			}
		}
	}

	// Now, Actually Try The Jump To The Dest Target
	//-----------------------------------------------
	if (NPC_Jump(NPCS.NPCInfo->jumpDest,
		NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number))
	{
		// We Made IT!
		//-------------
		NPC_JumpAnimation();
		NPC_JumpSound();

		NPCS.NPC->client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
		NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
		NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;
		NPCS.ucmd.forwardmove = 0;
		NPCS.NPCInfo->jumpTime = 1;

		VectorClear(NPCS.NPC->client->ps.moveDir);
		TIMER_Set(NPCS.NPC, "duck", -level.time);

		return qtrue;
	}
	return qfalse;
}

qboolean NPC_TryJump_Pos(const vec3_t pos, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 2000);

		VectorCopy(pos, NPCS.NPCInfo->jumpDest);

		// Can't Try To Jump At A Point In The Air
		//-----------------------------------------
		{
			vec3_t groundTest = { 0 };
			VectorCopy(pos, groundTest);
			groundTest[2] += NPCS.NPC->r.mins[2] * 3;
			trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, vec3_origin, vec3_origin, groundTest, NPCS.NPC->s.number,
				NPCS.NPC->clipmask, qfalse, 0, 0);
			if (mJumpTrace.fraction >= 1.0f)
			{
				return qfalse; //no ground = no jump
			}
		}
		NPCS.NPCInfo->jumpTarget = 0;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -450;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump_Final();
	}
	return qfalse;
}

qboolean NPC_TryJump_Gent(gentity_t * goal, const float max_xy_dist, const float max_z_diff)
{
	if (NPC_CanTryJump())
	{
		NPCS.NPCInfo->jumpNextCheckTime = level.time + Q_irand(1000, 3000);
#endif

		// Can't Jump At Targets In The Air
		//---------------------------------
		if (goal->client && goal->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return qfalse;
		}
#ifdef SP_GAME
		VectorCopy(goal->currentOrigin, NPCInfo->jumpDest);
		NPCInfo->jumpTarget = goal;
		NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -400;
		NPCInfo->jumpTime = 0;
		NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump();
	}
	return qfalse;
}
#else
		VectorCopy(goal->r.currentOrigin, NPCS.NPCInfo->jumpDest);
		NPCS.NPCInfo->jumpTarget = goal;
		NPCS.NPCInfo->jumpMaxXYDist = max_xy_dist
			? max_xy_dist
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? 1200
			: 750;
		NPCS.NPCInfo->jumpMazZDist = max_z_diff
			? max_z_diff
			: NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER
			? -1000
			: -400;
		NPCS.NPCInfo->jumpTime = 0;
		NPCS.NPCInfo->jumpBackupTime = 0;
		return NPC_TryJump_Final();
	}
	return qfalse;
}
#endif

//do animation for jump
static void NPC_JumpAnimation(void)
{
	int jumpAnim = BOTH_JUMP1;
#ifdef SP_GAME
	int jumpAnim_ANI = BOTH_JUMP1_ANI;
	int jumpAnim_YODA = BOTH_JUMP1_YODA;
	int jumpAnim_VADER = BOTH_JUMP1_VADER;
	int jumpAnim_GALEN = BOTH_JUMP1_GALEN;
	int jumpAnim_MAUL = BOTH_JUMP1_MAUL;

	animFlags_t flags = NPCMove_Animationstyletable(NPC);
#else
	// MD SP (DH 2026-11-03, NPC parity batch D): the other styled jumps / flips / landings come from BG_SetAnim's style
	// remap (bg_panimate.c); these styles always jump with their own BOTH_JUMP1 in SP, flips or not
	const animFlags_t flags = BG_AnimStyleFlags(NPCS.NPC->client->ps.animStyle);
	const qboolean styledJump = flags.isAnakin || flags.isYoda || flags.isVader || flags.isGalenMarek || flags.isMaul
		? qtrue
		: qfalse;
#endif

	if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT || SHR_NPC->client->NPC_class == CLASS_MANDALORIAN || SHR_NPC->client->
		NPC_class == CLASS_JANGO || SHR_NPC->client->NPC_class == CLASS_JANGODUAL
		|| SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPC->s.weapon != WP_SABER
		|| SHR_NPC->client->NPC_class == CLASS_CALONORD && SHR_NPC->s.weapon != WP_SABER
		|| SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER
		|| SHR_NPCInfo->rank != RANK_CREWMAN && SHR_NPCInfo->rank <= RANK_LT_JG)
	{
		//can't do acrobatics
#ifdef SP_GAME
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isVader == qtrue)
			{
				jumpAnim = BOTH_FORCEJUMP1_VADER;
			}
			else if (flags.isPalpatine == qtrue)
			{
				jumpAnim = BOTH_FORCEJUMP1_PAL;
			}
			else
			{
				jumpAnim = BOTH_FORCEJUMP1;
			}
		}
		else
		{
			jumpAnim = BOTH_FORCEJUMP1;
		}
#else
		jumpAnim = BOTH_FORCEJUMP1;
#endif
	}
	else if (SHR_NPC->client->NPC_class != CLASS_HOWLER)
	{
		if (SHR_NPC->client->NPC_class == CLASS_ALORA && Q_irand(0, 3))
		{
			jumpAnim = Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3);
		}
		else
		{
#ifdef SP_GAME
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isAnakin == qtrue)
				{
					jumpAnim = BOTH_FLIP_F_ANI;
				}
				else if (flags.isGalenMarek == qtrue)
				{
					jumpAnim = BOTH_FLIP_F_GALEN;
				}
				else
				{
					jumpAnim = BOTH_FLIP_F;
				}
			}
			else
			{
				jumpAnim = BOTH_FLIP_F;
			}
		}
	}
	if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
	{
		if (flags.isAnakin == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim_ANI, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (flags.isYoda == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (flags.isVader == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (flags.isGalenMarek == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (flags.isMaul == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
#else
			jumpAnim = BOTH_FLIP_F;
		}
	}
	if (styledJump)
	{
		jumpAnim = BOTH_JUMP1; // (the style remap plays BOTH_JUMP1_ANI / _YODA / _VADER / _GALEN / _MAUL)
	}
#endif
	NPC_SetAnim(SHR_NPC, SETANIM_BOTH, jumpAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
}
}
	else
	{
		NPC_SetAnim(NPC, SETANIM_BOTH, jumpAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
#endif
}

#ifndef SP_GAME
//make sound for jump
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
#endif

static void NPC_JumpSound(void)
{
	if (SHR_NPC->client->NPC_class == CLASS_HOWLER)
	{
		//FIXME: can I delay the actual jump so that it matches the anim...?
	}
	else if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT || SHR_NPC->client->NPC_class == CLASS_MANDALORIAN || SHR_NPC->client->
		NPC_class == CLASS_JANGO || SHR_NPC->client->NPC_class == CLASS_JANGODUAL
		|| SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		// does this really need to be here?
		JET_FlyStart(SHR_NPC);
#ifndef SP_GAME
		NPCS.NPCInfo->jetJump = level.gametype == GT_SINGLE_PLAYER && JET_Flying(NPCS.NPC) ? qtrue : qfalse;
#endif
	}
	else
	{
		G_SoundOnEnt(SHR_NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
	}
}

#ifdef SP_GAME
qboolean NPC_TryJump()
{
	vec3_t targetDirection = {};

	// Get The Direction And Distances To The Target
	//-----------------------------------------------
	VectorSubtract(NPCInfo->jumpDest, NPC->currentOrigin, targetDirection);
	targetDirection[2] = 0.0f;
	const float targetDistanceXY = VectorNormalize(targetDirection);
	const float targetDistanceZ = NPCInfo->jumpDest[2] - NPC->currentOrigin[2];

	if (targetDistanceXY > NPCInfo->jumpMaxXYDist ||
		targetDistanceZ < NPCInfo->jumpMazZDist)
	{
		return qfalse;
	}

	// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
	//-------------------------------------------------------------------------------
	if (TIMER_Done(NPC, "jumpBackupDebounce"))
	{
		vec3_t actorProjectedTowardTarget = {};
		VectorMA(NPC->currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
		gi.trace(&mJumpTrace, NPC->currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget, NPC->s.number,
			NPC->clipmask, static_cast<EG2_Collision>(0), 0);
		if (mJumpTrace.fraction < 1.0f ||
			mJumpTrace.allsolid ||
			mJumpTrace.startsolid)
		{
			if (NAVDEBUG_showCollision)
			{
				CG_DrawEdge(NPC->currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND); // TryJump
			}

			// TODO: We may want to test to see if it is safe to back up here?
			NPCInfo->jumpBackupTime = level.time + 1000;
			TIMER_Set(NPC, "jumpBackupDebounce", 5000);
			return qtrue;
		}
	}

	const bool WithinForceJumpRange = fabsf(targetDistanceZ) > 0 || targetDistanceXY > 128;

	if (!WithinForceJumpRange)
	{
		return qfalse;
	}

	// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
	//-------------------------------------------------------------------------------------------------------
	if (NPCInfo->jumpTarget)
	{
		const float minSafeRadius = NPC->maxs[0] * 1.5f + NPCInfo->jumpTarget->maxs[0] * 1.5f;
		const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

		if (DistanceSquared(NPCInfo->jumpDest, NPCInfo->jumpTarget->currentOrigin) < minSafeRadiusSq)
		{
			vec3_t startPos = {};
			vec3_t floorPos{};
			VectorCopy(NPCInfo->jumpDest, startPos);

			floorPos[2] = NPCInfo->jumpDest[2] + (NPC->mins[2] - 32);

			for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
			{
				NPCInfo->jumpSide++;
				if (NPCInfo->jumpSide > 7)
				{
					NPCInfo->jumpSide = 0;
				}

				switch (NPCInfo->jumpSide)
				{
				case 0:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 1:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 2:
					NPCInfo->jumpDest[0] = startPos[0];
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 3:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
					break;
				case 4:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1];
					break;
				case 5:
					NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 6:
					NPCInfo->jumpDest[0] = startPos[0];
					NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
					break;
				case 7:
					NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
					NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
					break;
				default:;
				}

				floorPos[0] = NPCInfo->jumpDest[0];
				floorPos[1] = NPCInfo->jumpDest[1];

				gi.trace(&mJumpTrace, NPCInfo->jumpDest, NPC->mins, NPC->maxs, floorPos,
					NPCInfo->jumpTarget ? NPCInfo->jumpTarget->s.number : NPC->s.number,
					NPC->clipmask | CONTENTS_BOTCLIP, static_cast<EG2_Collision>(0), 0);
				if (mJumpTrace.fraction < 1.0f &&
					!mJumpTrace.allsolid &&
					!mJumpTrace.startsolid)
				{
					break;
				}

				if (NAVDEBUG_showCollision)
				{
					CG_DrawEdge(NPCInfo->jumpDest, floorPos, EDGE_RED_TWOSECOND);
				}
			}

			// If All Traces Failed, Just Try Going Right Back At The Target Location
			//------------------------------------------------------------------------
			if (mJumpTrace.fraction >= 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				VectorCopy(startPos, NPCInfo->jumpDest);
			}
		}
	}

	// Now, Actually Try The Jump To The Dest Target
	//-----------------------------------------------
	if (NPC_Jump(NPCInfo->jumpDest, NPCInfo->jumpTarget ? NPCInfo->jumpTarget->s.number : NPC->s.number))
	{
		// We Made IT!
		//-------------
		NPC_JumpAnimation();
		NPC_JumpSound();

		NPC->client->ps.forceJumpZStart = NPC->currentOrigin[2];
		NPC->client->ps.pm_flags |= PMF_JUMPING;
		NPC->client->ps.weaponTime = NPC->client->ps.torsoAnimTimer;
		NPC->client->ps.forcePowersActive |= 1 << FP_LEVITATION;
		ucmd.forwardmove = 0;
		NPCInfo->jumpTime = 1;

		VectorClear(NPC->client->ps.moveDir);
		TIMER_Set(NPC, "duck", -level.time);

		return qtrue;
	}
	return qfalse;
}
#endif

qboolean NPC_Jumping(void)
{
	//checks to see if we're jumping
	if (SHR_NPCInfo->jumpTime)
	{
#ifdef SP_GAME
		if (!(NPC->client->ps.pm_flags & PMF_JUMPING) //forceJumpZStart )
			&& !(NPC->client->ps.pm_flags & PMF_TRIGGER_PUSHED))
		{
			//landed
			SHR_NPCInfo->jumpTime = 0;
		}
		else
		{
			{
#else
		if (NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//landed
			SHR_NPCInfo->jumpTime = 0;
		}
		else
		{
#endif
			NPC_FacePosition(SHR_NPCInfo->jumpDest, qtrue);
#ifdef SP_GAME
		}
#endif
		return qtrue;
			}
		}
return qfalse;
	}

	qboolean NPC_JumpBackingUp(void)
	{
		//check for and back up before a large jump if we're supposed to.
		if (SHR_NPCInfo->jumpBackupTime)
		{
			if (level.time < SHR_NPCInfo->jumpBackupTime)
			{
#ifdef SP_GAME
				STEER::Activate(NPC);
				STEER::Flee(NPC, NPCInfo->jumpDest);
				STEER::DeActivate(NPC, &ucmd);
#else
				if (level.gametype == GT_SINGLE_PLAYER)
				{
					// missions, as SP: he walks backwards, away from the wall he stands at (he only stood and turned)
					STEER_Activate(NPCS.NPC);
					STEER_Flee(NPCS.NPC, NPCS.NPCInfo->jumpDest, 1.0f);
					STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
				}
#endif
				NPC_FacePosition(SHR_NPCInfo->jumpDest, qtrue);
				NPC_UpdateAngles(qfalse, qtrue);
				return qtrue;
			}

			SHR_NPCInfo->jumpBackupTime = 0;
			return NPC_TryJump();
		}
		return qfalse;
	}

#ifndef SP_GAME
	qboolean NPC_TryJump_Final(void)
	{
		vec3_t targetDirection = { 0 };

		// Get The Direction And Distances To The Target
		//-----------------------------------------------
		VectorSubtract(NPCS.NPCInfo->jumpDest, NPCS.NPC->r.currentOrigin, targetDirection);
		targetDirection[2] = 0.0f;
		const float targetDistanceXY = VectorNormalize(targetDirection);
		const float targetDistanceZ = NPCS.NPCInfo->jumpDest[2] - NPCS.NPC->r.currentOrigin[2];

		if (targetDistanceXY > NPCS.NPCInfo->jumpMaxXYDist ||
			targetDistanceZ < NPCS.NPCInfo->jumpMazZDist)
		{
			return qfalse;
		}

		// Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some
		//-------------------------------------------------------------------------------
		if (TIMER_Done(NPCS.NPC, "jumpBackupDebounce"))
		{
			vec3_t actorProjectedTowardTarget = { 0 };
			VectorMA(NPCS.NPC->r.currentOrigin, NPC_JUMP_PREP_BACKUP_DIST, targetDirection, actorProjectedTowardTarget);
			trap->Trace(&mJumpTrace, NPCS.NPC->r.currentOrigin, vec3_origin, vec3_origin, actorProjectedTowardTarget,
				NPCS.NPC->s.number, NPCS.NPC->clipmask, qfalse, 0, 0);
			if (mJumpTrace.fraction < 1.0f ||
				mJumpTrace.allsolid ||
				mJumpTrace.startsolid)
			{
				if (NAVDEBUG_showCollision)
				{
					G_DrawEdge(NPCS.NPC->r.currentOrigin, actorProjectedTowardTarget, EDGE_RED_TWOSECOND); // TryJump
				}

				NPCS.NPCInfo->jumpBackupTime = level.time + 1000;
				TIMER_Set(NPCS.NPC, "jumpBackupDebounce", 5000);
				return qtrue;
			}
		}

		const qboolean WithinForceJumpRange = (float)fabs(targetDistanceZ) > 0 || targetDistanceXY > 128;

		if (!WithinForceJumpRange)
		{
			return qfalse;
		}

		// If There Is Any Chance That This Jump Will Land On An Enemy, Try 8 Different Traces Around The Target
		//-------------------------------------------------------------------------------------------------------
		if (NPCS.NPCInfo->jumpTarget)
		{
			const float minSafeRadius = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPCInfo->jumpTarget->r.maxs[0] * 1.5f;
			const float minSafeRadiusSq = minSafeRadius * minSafeRadius;

			if (DistanceSquared(NPCS.NPCInfo->jumpDest, NPCS.NPCInfo->jumpTarget->r.currentOrigin) < minSafeRadiusSq)
			{
				vec3_t startPos = { 0 };
				vec3_t floorPos = { 0 };
				VectorCopy(NPCS.NPCInfo->jumpDest, startPos);

				floorPos[2] = NPCS.NPCInfo->jumpDest[2] + (NPCS.NPC->r.mins[2] - 32);

				for (int sideTryCount = 0; sideTryCount < 8; sideTryCount++)
				{
					NPCS.NPCInfo->jumpSide++;
					if (NPCS.NPCInfo->jumpSide > 7)
					{
						NPCS.NPCInfo->jumpSide = 0;
					}

					switch (NPCS.NPCInfo->jumpSide)
					{
					case 0:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1];
						break;
					case 1:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
						break;
					case 2:
						NPCS.NPCInfo->jumpDest[0] = startPos[0];
						NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
						break;
					case 3:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1] + minSafeRadius;
						break;
					case 4:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1];
						break;
					case 5:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] - minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
						break;
					case 6:
						NPCS.NPCInfo->jumpDest[0] = startPos[0];
						NPCS.NPCInfo->jumpDest[1] = startPos[1] - minSafeRadius;
						break;
					case 7:
						NPCS.NPCInfo->jumpDest[0] = startPos[0] + minSafeRadius;
						NPCS.NPCInfo->jumpDest[1] = startPos[1] -= minSafeRadius;
						break;
					default:;
					}

					floorPos[0] = NPCS.NPCInfo->jumpDest[0];
					floorPos[1] = NPCS.NPCInfo->jumpDest[1];

					trap->Trace(&mJumpTrace, NPCS.NPCInfo->jumpDest, NPCS.NPC->r.mins, NPCS.NPC->r.maxs, floorPos,
						NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number,
						NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
					if (mJumpTrace.fraction < 1.0f &&
						!mJumpTrace.allsolid &&
						!mJumpTrace.startsolid)
					{
						break;
					}

					if (NAVDEBUG_showCollision)
					{
						G_DrawEdge(NPCS.NPCInfo->jumpDest, floorPos, EDGE_RED_TWOSECOND);
					}
				}

				// If All Traces Failed, Just Try Going Right Back At The Target Location
				//------------------------------------------------------------------------
				if (mJumpTrace.fraction >= 1.0f ||
					mJumpTrace.allsolid ||
					mJumpTrace.startsolid)
				{
					VectorCopy(startPos, NPCS.NPCInfo->jumpDest);
				}
			}
		}

		// Now, Actually Try The Jump To The Dest Target
		//-----------------------------------------------
		if (NPC_Jump(NPCS.NPCInfo->jumpDest,
			NPCS.NPCInfo->jumpTarget ? NPCS.NPCInfo->jumpTarget->s.number : NPCS.NPC->s.number))
		{
			// We Made IT!
			//-------------
			NPC_JumpAnimation();
			NPC_JumpSound();

			NPCS.NPC->client->ps.fd.forceJumpZStart = NPCS.NPC->r.currentOrigin[2];
			NPCS.NPC->client->ps.weaponTime = NPCS.NPC->client->ps.torsoTimer;
			NPCS.NPC->client->ps.fd.forcePowersActive |= 1 << FP_LEVITATION;
			NPCS.ucmd.forwardmove = 0;
			NPCS.NPCInfo->jumpTime = 1;

			VectorClear(NPCS.NPC->client->ps.moveDir);
			TIMER_Set(NPCS.NPC, "duck", -level.time);

			return qtrue;
		}
		return qfalse;
	}

#endif

	/*
	-------------------------
	NPC_LadderMove
	-------------------------
	*/

	static void NPC_LadderMove(vec3_t dir)
	{
		//FIXME: this doesn't guarantee we're facing ladder
		//ALSO: Need to be able to get off at top
		//ALSO: Need to play an anim
		//ALSO: Need transitionary anims?

		if (dir[2] > 0 || dir[2] < 0 && SHR_NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//Set our movement direction
			SHR_ucmd.upmove = dir[2] > 0 ? 127 : -127;

			//Don't move around on XY
			SHR_ucmd.forwardmove = SHR_ucmd.rightmove = 0;
		}
	}

	/*
	-------------------------
	NPC_GetMoveInformation
	-------------------------
	*/
#ifdef SP_GAME
	inline static qboolean NPC_GetMoveInformation(vec3_t dir, float* distance)
	{
		//NOTENOTE: Use path stacks!

		//Make sure we have somewhere to go
		if (NPCInfo->goalEntity == nullptr)
			return qfalse;
#else
	static QINLINE qboolean NPC_GetMoveInformation(vec3_t dir, float* distance)
	{
		//NOTENOTE: Use path stacks!

		//Make sure we have somewhere to go
		if (NPCS.NPCInfo->goalEntity == NULL)
		{
			return qfalse;
		}

		if (PM_InLedgeMove(NPCS.NPC->client->ps.legsAnim))
		{
			NPCS.ucmd.forwardmove = 64;
		}
#endif

		//Get our move info
		VectorSubtract(SHR_NPCInfo->goalEntity->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, dir);
		*distance = VectorNormalize(dir);

#ifdef SP_GAME
		VectorCopy(NPCInfo->goalEntity->currentOrigin, NPCInfo->blockedTargetPosition);
#else
		VectorCopy(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPCInfo->blockedDest);
#endif

		return qtrue;
	}

	/*
	-------------------------
	NAV_GetLastMove
	-------------------------
	*/
#ifdef SP_GAME
	void NAV_GetLastMove(navInfo_t & info)
	{
		info = frameNavInfo;
	}
#else
	void NAV_GetLastMove(navInfo_t * info)
	{
		*info = frameNavInfo;
	}

	/*
	-------------------------
	NPC_GetMoveDirectionAltRoute
	-------------------------
	*/
	extern int NAVNEW_MoveToGoal(gentity_t * self, navInfo_t * info);
	// no SP nav route: follow the bot route instead (NPC_AI_Path.c, Warzone port)
	extern qboolean NPC_WPRoute_Direction(gentity_t * self, const vec3_t goal, vec3_t dir);
	extern qboolean NAVNEW_AvoidCollision(gentity_t * self, gentity_t * goal, navInfo_t * info, qboolean setBlockedInfo,
		int blockedMovesLimit);

	/*
	-------------------------
	NPC_EdgeEntry_Direction

	Missions, as SP (g_navigator.cpp NAV::GetNearestNode, phase II): an NPC that has a clear way to no waypoint node
	enters the net at the nearest point of a waypoint edge he has a clear way to. MP's net only knows nodes - such an NPC
	stood still for good. t3_stamp's intro: the cultist beside the crates sees neither a node nor his navgoal, the edge
	two steps north of him is free; played alone (the intro is watched) the intro never ended (2026-12-13).
	Called when the net gave no way (NAVNEW_MoveToGoal) and there is no bot route, on the way to a place (not after
	someone): the edges are looked through once a
	second, the nearest few inside EDGE_ENTRY_RANGE are tried with NAV_ClearPathToPoint. qtrue = dir set towards the
	point; qfalse = none (the NPC faces its goal as before), or he stands on it.
	-------------------------
	*/
#define EDGE_ENTRY_RANGE	512.0f
#define EDGE_ENTRY_TRIES	4
#define EDGE_ENTRY_RETRY	1000

	typedef struct edgeEntry_s
	{
		int levelStart; // the map start it was looked up in
		int time;
		qboolean have;
		vec3_t point;
	} edgeEntry_t;

	static edgeEntry_t npc_edge_entry[MAX_GENTITIES];

	static qboolean NPC_EdgeEntry_Direction(gentity_t * self, vec3_t dir)
	{
		if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !self->NPC || self->s.number < 0
			|| self->s.number >= MAX_GENTITIES || self->waypoint != WAYPOINT_NONE
			|| self->client->ps.eFlags2 & EF2_FLYING)
		{
			return qfalse; // (he has a node: the net's own failure, a blocked or missing path. Fliers go straight.)
		}
		if (!self->NPC->goalEntity || self->NPC->goalEntity->client || self->NPC->goalEntity == self->enemy)
		{
			// Only on the way to a place (a script's navgoal, a patrol point). After someone - an enemy, a leader - the
			// AIs have their own ways when the net gives none (straight at him, a jump ...): the rancor, sent to an edge
			// and then straight at his enemy again, went back and forth between the two.
			return qfalse;
		}

		edgeEntry_t* entry = &npc_edge_entry[self->s.number];

		if (entry->levelStart != level.startTime || level.time < entry->time
			|| level.time - entry->time >= EDGE_ENTRY_RETRY)
		{
			float best_dist[EDGE_ENTRY_TRIES] = { 0 };
			vec3_t best_point[EDGE_ENTRY_TRIES] = { 0 };
			int num_best = 0;
			const int num_nodes = trap->Nav_GetNumNodes();

			for (int a = 0; a < num_nodes; a++)
			{
				vec3_t pa = { 0 };
				const int num_edges = trap->Nav_GetNodeNumEdges(a);

				trap->Nav_GetNodePosition(a, pa);
				for (int k = 0; k < num_edges; k++)
				{
					const int b = trap->Nav_GetNodeEdge(a, k);
					vec3_t pb = { 0 }, ab = { 0 }, ap = { 0 }, point = { 0 };

					if (b <= a || b >= num_nodes)
					{
						continue; // (each edge once)
					}
					trap->Nav_GetNodePosition(b, pb);
					VectorSubtract(pb, pa, ab);
					VectorSubtract(self->r.currentOrigin, pa, ap);
					const float len_sq = DotProduct(ab, ab);
					if (len_sq < 1.0f)
					{
						continue;
					}
					const float t = DotProduct(ap, ab) / len_sq;
					if (t <= 0.0f || t >= 1.0f)
					{
						continue; // (as SP: only a point inside the edge - its ends are the nodes, tried before)
					}
					VectorMA(pa, t, ab, point);
					const float dist = Distance(self->r.currentOrigin, point);
					if (dist > EDGE_ENTRY_RANGE)
					{
						continue;
					}
					// keep the nearest few, nearest first
					int at = num_best;
					while (at > 0 && best_dist[at - 1] > dist)
					{
						at--;
					}
					if (at >= EDGE_ENTRY_TRIES)
					{
						continue;
					}
					if (num_best < EDGE_ENTRY_TRIES)
					{
						num_best++;
					}
					for (int m = num_best - 1; m > at; m--)
					{
						best_dist[m] = best_dist[m - 1];
						VectorCopy(best_point[m - 1], best_point[m]);
					}
					best_dist[at] = dist;
					VectorCopy(point, best_point[at]);
				}
			}

			entry->levelStart = level.startTime;
			entry->time = level.time;
			entry->have = qfalse;
			for (int i = 0; i < num_best; i++)
			{
				if (NAV_ClearPathToPoint(self, self->r.mins, self->r.maxs, best_point[i], self->clipmask, ENTITYNUM_NONE))
				{
					VectorCopy(best_point[i], entry->point);
					entry->have = qtrue;
					break;
				}
			}
		}

		if (!entry->have)
		{
			return qfalse;
		}

		vec3_t to = { 0 };

		VectorSubtract(entry->point, self->r.currentOrigin, to);
		to[2] = 0.0f;
		if (VectorNormalize(to) < 8.0f)
		{
			return qfalse; // (he stands on it)
		}
		VectorCopy(to, dir);
		return qtrue;
	}

	/*
	-------------------------
	NPC_BreakerRoute_Direction

	Missions, as SP (g_navigator.cpp): the way of an NPC that walks through breakables (NPCAI_NAV_THROUGH_BREAKABLES: the
	rancors). SP's net knows two things MP's does not: an edge has a size - a big NPC does not get the edges only a man
	fits through - and an edge blocked by a breakable is open to the one who can break it. MP's net fails every edge
	behind a breakable for everybody and sends everybody through every doorway: t3_stamp's rancor stood before his wall
	or at the players' doorway beside it (2026-12-13).
	So such an NPC gets his own route over the net's nodes: an edge counts if SP's large hull (SC_LARGE_RADIUS,
	SC_LARGE_HEIGHT) gets from node to node, or if the first thing in its way is a breakable that is his to break (SP
	TestEdge: "assume they will be cleared later"). He walks into it, NPC_Touch names it, his AI smashes it.
	He gets onto the net at a near node of that route he can walk to, then walks it edge by edge. The traces are
	kept a few seconds, the route is planned every BREAKER_PLAN ms and when he reaches a node.
	Returns 1 = dir set towards the node he walks to; 0 = not his business (the caller asks the net as before);
	-1 = he is after someone and has no such way, or stands at its end: no way (the net's is not his size) - his AI
	goes on as SP's does without a path, straight at his enemy.
	-------------------------
	*/
#define BREAKER_MAX_NODES	1024
#define BREAKER_MAX_EDGES	24
#define BREAKER_RADIUS		60.0f	// SP: SC_LARGE_RADIUS
#define BREAKER_HEIGHT		120.0f	// SP: SC_LARGE_HEIGHT
#define BREAKER_EDGE_KEEP	3000
#define BREAKER_PLAN		500
#define BREAKER_START_TRIES	8
#define BREAKER_GOAL_RANGE	512.0f
#define BREAKER_EDGE_STRAY	256.0f
#define BREAKER_KEEP_START	96.0f
#define BREAKER_NO_WAY		1.0e12f
#define BREAKER_WAIT		3000	// ms without a way before he goes as near as he can
#define BREAKER_REST		10000
#define BREAKER_OTHER		8000

	typedef struct breakerEdge_s
	{
		int time; // 0 = not traced yet
		int hit; // ENTITYNUM_NONE = nothing in the way, ENTITYNUM_WORLD = the world, else the entity
	} breakerEdge_t;

	typedef struct breakerPlan_s
	{
		int levelStart; // the map start it was planned in
		int time;
		qboolean have;
		int node; // the node he walks to
		int from; // the node he left for it (he walks that edge), or WAYPOINT_NONE
		vec3_t point;
		int noWay; // since when there is no way to his goal, 0 = there is one
		int rest; // he got as near as he can: no such way again before this time
		int nextOther; // no look at the other players before this time
	} breakerPlan_t;

	static breakerEdge_t breaker_edges[BREAKER_MAX_NODES][BREAKER_MAX_EDGES];
	static int breaker_edges_level = -1;
	static breakerPlan_t breaker_plan[MAX_GENTITIES];
	static vec3_t breaker_pos[BREAKER_MAX_NODES];
	static float breaker_cost[BREAKER_MAX_NODES];
	static byte breaker_done[BREAKER_MAX_NODES];

	// What stands between two points for SP's large hull: ENTITYNUM_NONE = nothing. Characters do not count (they move).
	static int NPC_BreakerTrace(const vec3_t from, const vec3_t to, const int ignore, const qboolean retryInDoNotEnter)
	{
		const vec3_t mins = { -BREAKER_RADIUS, -BREAKER_RADIUS, 0.0f };
		const vec3_t maxs = { BREAKER_RADIUS, BREAKER_RADIUS, BREAKER_HEIGHT };
		int mask = (MASK_NPCSOLID | CONTENTS_BOTCLIP) & ~CONTENTS_BODY;
		trace_t tr = { 0 };

		trap->Trace(&tr, from, mins, maxs, to, ignore, mask, qfalse, 0, 0);
		if (retryInDoNotEnter && (tr.allsolid || tr.startsolid))
		{
			// (SP MoveTrace: started inside a "do not enter" brush)
			mask &= ~CONTENTS_BOTCLIP;
			trap->Trace(&tr, from, mins, maxs, to, ignore, mask, qfalse, 0, 0);
		}
		if (!tr.allsolid && !tr.startsolid && tr.fraction == 1.0f)
		{
			return ENTITYNUM_NONE;
		}
		return tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD ? tr.entityNum : ENTITYNUM_WORLD;
	}

	static qboolean breaker_wallsStay = qfalse; // (NPC_BreakerWallBetween: a big wall is not his to break)
	static int breaker_lastHit = ENTITYNUM_NONE; // what NPC_BreakerEdgeOpen found on the way it was asked for
	static qboolean NPC_BreakerIsWall(const gentity_t * self, int entNum);

	// SP's G_EntIsBreakable( entityNum, breaker ): a breakable with an NPC_targetname is only that NPC's to break.
	qboolean NPC_BreakerCanBreak(const gentity_t * self, const int entNum)
	{
		if (!G_EntIsBreakable(entNum))
		{
			return qfalse;
		}

		const gentity_t* ent = &g_entities[entNum];

		if (!ent->inuse)
		{
			return qfalse;
		}
		if (ent->NPC_targetname && ent->NPC_targetname[0]
			&& (!self->targetname || Q_stricmp(ent->NPC_targetname, self->targetname)))
		{
			return qfalse;
		}
		return breaker_wallsStay && NPC_BreakerIsWall(self, entNum) ? qfalse : qtrue;
	}

	// Can he walk straight to a point: with his own box (a node may be nearer to a wall than he is wide - near enough
	// counts, as nav_check_ahead has it), or with SP's hull. A breakable of his in the way does not stop him.
	static qboolean NPC_BreakerCanWalkTo(const gentity_t * self, const vec3_t point, const qboolean ownBox)
	{
		if (!ownBox)
		{
			const int hit = NPC_BreakerTrace(self->r.currentOrigin, point, self->s.number, qtrue);

			return hit == ENTITYNUM_NONE || hit != ENTITYNUM_WORLD && NPC_BreakerCanBreak(self, hit) ? qtrue : qfalse;
		}

		vec3_t mins = { 0 };
		int mask = self->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP;
		trace_t tr = { 0 };

		VectorCopy(self->r.mins, mins);
		mins[2] += STEPSIZE;
		trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, point, self->s.number, mask, qfalse, 0, 0);
		if (tr.allsolid || tr.startsolid)
		{
			mask &= ~CONTENTS_BOTCLIP;
			trap->Trace(&tr, self->r.currentOrigin, mins, self->r.maxs, point, self->s.number, mask, qfalse, 0, 0);
		}
		if (tr.allsolid || tr.startsolid)
		{
			return qfalse;
		}
		if (tr.fraction == 1.0f || tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD && NPC_BreakerCanBreak(self, tr.entityNum))
		{
			return qtrue;
		}

		const float dist = Distance(self->r.currentOrigin, point);

		return dist > self->r.maxs[0] && tr.fraction >= 1.0f - self->r.maxs[0] / dist ? qtrue : qfalse;
	}

	// Edge number k of node a (to node b): open to him?
	static qboolean NPC_BreakerEdgeOpen(const gentity_t * self, const int a, const int k, const int b)
	{
		breakerEdge_t* edge = &breaker_edges[a][k];
		const int keep = BREAKER_EDGE_KEEP + (a * 7 + k * 3) % 16 * 125; // (not all of them in one frame)

		if (!edge->time || level.time < edge->time || level.time - edge->time >= keep
			|| edge->hit >= 0 && edge->hit < ENTITYNUM_WORLD
			&& (!g_entities[edge->hit].inuse || !g_entities[edge->hit].r.linked))
		{
			edge->hit = NPC_BreakerTrace(breaker_pos[a], breaker_pos[b], ENTITYNUM_NONE, qfalse);
			edge->time = level.time > 0 ? level.time : 1;
		}
		breaker_lastHit = edge->hit;
		if (edge->hit == ENTITYNUM_NONE)
		{
			return qtrue;
		}
		if (edge->hit == ENTITYNUM_WORLD)
		{
			return qfalse;
		}
		return NPC_BreakerCanBreak(self, edge->hit);
	}

	// The way between two neighbouring nodes: one trace for both directions, kept with the lower node.
	static qboolean NPC_BreakerWayOpen(const gentity_t * self, const int from, const int to)
	{
		const int a = from < to ? from : to;
		const int b = from < to ? to : from;
		int num_edges = trap->Nav_GetNodeNumEdges(a);

		if (num_edges > BREAKER_MAX_EDGES)
		{
			num_edges = BREAKER_MAX_EDGES;
		}
		for (int k = 0; k < num_edges; k++)
		{
			if (trap->Nav_GetNodeEdge(a, k) == b)
			{
				return NPC_BreakerEdgeOpen(self, a, k, b);
			}
		}
		// (listed at the higher node only)
		num_edges = trap->Nav_GetNodeNumEdges(b);
		if (num_edges > BREAKER_MAX_EDGES)
		{
			num_edges = BREAKER_MAX_EDGES;
		}
		for (int k = 0; k < num_edges; k++)
		{
			if (trap->Nav_GetNodeEdge(b, k) == a)
			{
				return NPC_BreakerEdgeOpen(self, b, k, a);
			}
		}
		return qfalse;
	}

	static float NPC_BreakerDistToEdge(const vec3_t point, const vec3_t a, const vec3_t b)
	{
		vec3_t ab = { 0 }, ap = { 0 }, on = { 0 };

		VectorSubtract(b, a, ab);
		VectorSubtract(point, a, ap);
		ab[2] = ap[2] = 0.0f;

		const float len_sq = DotProduct(ab, ab);
		float t = len_sq > 1.0f ? DotProduct(ap, ab) / len_sq : 0.0f;

		if (t < 0.0f)
		{
			t = 0.0f;
		}
		else if (t > 1.0f)
		{
			t = 1.0f;
		}
		VectorMA(a, t, ab, on);
		return DistanceHorizontal(point, on);
	}

	// every node's way length to one of them, over the edges open to him
	static void NPC_BreakerCosts(const gentity_t * self, const int goal_node, const int num_nodes)
	{
		for (int i = 0; i < num_nodes; i++)
		{
			breaker_cost[i] = BREAKER_NO_WAY;
			breaker_done[i] = 0;
		}
		breaker_cost[goal_node] = 0.0f;
		for (;;)
		{
			int at = WAYPOINT_NONE;

			for (int i = 0; i < num_nodes; i++)
			{
				if (!breaker_done[i] && breaker_cost[i] < BREAKER_NO_WAY
					&& (at == WAYPOINT_NONE || breaker_cost[i] < breaker_cost[at]))
				{
					at = i;
				}
			}
			if (at == WAYPOINT_NONE)
			{
				break;
			}
			breaker_done[at] = 1;

			int num_edges = trap->Nav_GetNodeNumEdges(at);

			if (num_edges > BREAKER_MAX_EDGES)
			{
				num_edges = BREAKER_MAX_EDGES;
			}
			for (int k = 0; k < num_edges; k++)
			{
				const int to = trap->Nav_GetNodeEdge(at, k);

				if (to < 0 || to >= num_nodes || to == at || breaker_done[to])
				{
					continue;
				}

				const float cost = breaker_cost[at] + Distance(breaker_pos[at], breaker_pos[to]);

				if (cost < breaker_cost[to] && NPC_BreakerWayOpen(self, to, at))
				{
					breaker_cost[to] = cost;
				}
			}
		}
	}

	// his way to one node of the net. qfalse = there is none for his size
	static qboolean NPC_BreakerPlanTo(const gentity_t * self, const int goal_node, breakerPlan_t * plan, const int num_nodes)
	{
		const qboolean had = plan->levelStart == level.startTime && plan->have ? qtrue : qfalse;
		const int was_node = had ? plan->node : WAYPOINT_NONE;
		const int was_from = had ? plan->from : WAYPOINT_NONE;
		const float arrive = self->r.maxs[0] > 32.0f ? self->r.maxs[0] : 32.0f; // (he may be wider than a node's place)

		plan->levelStart = level.startTime;
		plan->time = level.time;
		plan->have = qfalse;

		if (breaker_edges_level != level.startTime)
		{
			memset(breaker_edges, 0, sizeof breaker_edges);
			breaker_edges_level = level.startTime;
		}

		NPC_BreakerCosts(self, goal_node, num_nodes);

		int stand = WAYPOINT_NONE; // the node of his way he stands on

		if (was_node >= 0 && was_node < num_nodes && breaker_cost[was_node] < BREAKER_NO_WAY)
		{
			if (DistanceHorizontal(self->r.currentOrigin, breaker_pos[was_node]) < arrive)
			{
				stand = was_node;
			}
			else if (was_from >= 0 && was_from < num_nodes && breaker_cost[was_node] < breaker_cost[was_from]
				&& NPC_BreakerDistToEdge(self->r.currentOrigin, breaker_pos[was_from], breaker_pos[was_node])
				< BREAKER_EDGE_STRAY
				&& NPC_BreakerWayOpen(self, was_from, was_node))
			{
				// he walks an edge of his way: on with it
				plan->node = was_node;
				plan->from = was_from;
				VectorCopy(breaker_pos[was_node], plan->point);
				plan->have = qtrue;
				return qtrue;
			}
		}

		if (stand == WAYPOINT_NONE)
		{
			// onto the net: of the nearest nodes with a way, one he can walk to - with his own box, else with SP's hull
			int near_node[BREAKER_START_TRIES] = { 0 };
			float near_dist[BREAKER_START_TRIES] = { 0 };
			int num_near = 0;
			int start = WAYPOINT_NONE;
			float start_dist = 0.0f;

			for (int i = 0; i < num_nodes; i++)
			{
				if (breaker_cost[i] >= BREAKER_NO_WAY)
				{
					continue;
				}

				const float dz = fabsf(breaker_pos[i][2] - self->r.currentOrigin[2]);

				if (dz > 256.0f)
				{
					continue; // (another floor)
				}

				const float dist = DistanceHorizontal(self->r.currentOrigin, breaker_pos[i]) + (dz > 30.0f ? dz : 0.0f);
				int at = num_near;

				while (at > 0 && near_dist[at - 1] > dist)
				{
					at--;
				}
				if (at >= BREAKER_START_TRIES)
				{
					continue;
				}
				if (num_near < BREAKER_START_TRIES)
				{
					num_near++;
				}
				for (int m = num_near - 1; m > at; m--)
				{
					near_dist[m] = near_dist[m - 1];
					near_node[m] = near_node[m - 1];
				}
				near_dist[at] = dist;
				near_node[at] = i;
			}
			for (int pass = 0; pass < 2 && start == WAYPOINT_NONE; pass++)
			{
				// of those, the one with the shortest way over it (the one he was walking to counts as a bit nearer:
				// no turning back and forth between two that are as good)
				float best_total = BREAKER_NO_WAY;

				for (int n = 0; n < num_near; n++)
				{
					const float total = near_dist[n] + breaker_cost[near_node[n]]
						- (near_node[n] == was_node ? BREAKER_KEEP_START : 0.0f);

					if (total < best_total
						&& NPC_BreakerCanWalkTo(self, breaker_pos[near_node[n]], pass == 0 ? qtrue : qfalse))
					{
						best_total = total;
						start = near_node[n];
						start_dist = near_dist[n];
					}
				}
			}
			if (start == WAYPOINT_NONE)
			{
				return qfalse;
			}
			if (start_dist >= arrive)
			{
				plan->node = start;
				plan->from = WAYPOINT_NONE;
				VectorCopy(breaker_pos[start], plan->point);
				plan->have = qtrue;
				return qtrue;
			}
			stand = start;
		}

		// he stands on a node of his way: on to the next one
		if (stand == goal_node)
		{
			return qtrue; // (its end)
		}

		int next = WAYPOINT_NONE;
		float best = BREAKER_NO_WAY;
		int num_edges = trap->Nav_GetNodeNumEdges(stand);

		if (num_edges > BREAKER_MAX_EDGES)
		{
			num_edges = BREAKER_MAX_EDGES;
		}
		for (int k = 0; k < num_edges; k++)
		{
			const int to = trap->Nav_GetNodeEdge(stand, k);

			if (to < 0 || to >= num_nodes || to == stand || breaker_cost[to] >= breaker_cost[stand])
			{
				continue;
			}

			const float cost = breaker_cost[to] + Distance(breaker_pos[stand], breaker_pos[to]);

			if (cost < best && NPC_BreakerWayOpen(self, stand, to))
			{
				best = cost;
				next = to;
			}
		}
		if (next == WAYPOINT_NONE)
		{
			return qfalse;
		}
		plan->node = next;
		plan->from = stand;
		VectorCopy(breaker_pos[next], plan->point);
		plan->have = qtrue;
		return qtrue;
	}

	/*
	As near to his goal as he can get (2026-12-29). A player in a passage he does not fit into has no node with a way for him: he
	stood still until that player came out, and in co-op there is always somebody in there. t3_stamp: the team waited in the
	passage beside the two big walls, or beyond them while the one he was after was still inside, and he never broke through.
	Now, after BREAKER_WAIT ms, he goes to that node of his part of the net that is nearest to his goal, through whatever he can
	break. There he goes on as SP's does without a way, straight at him, and looks again after BREAKER_REST ms.
	*/
	static int NPC_BreakerNearestTo(const gentity_t * self, const vec3_t place, const int num_nodes)
	{
		int own = WAYPOINT_NONE; // the node next to him that he can walk to
		byte tried[BREAKER_START_TRIES] = { 0 };
		int near_node[BREAKER_START_TRIES] = { 0 };
		float near_dist[BREAKER_START_TRIES] = { 0 };
		int num_near = 0;

		for (int i = 0; i < num_nodes; i++)
		{
			const float dz = fabsf(breaker_pos[i][2] - self->r.currentOrigin[2]);

			if (dz > 256.0f)
			{
				continue; // (another floor)
			}

			const float dist = DistanceHorizontal(self->r.currentOrigin, breaker_pos[i]);
			int at = num_near;

			if (num_near >= BREAKER_START_TRIES)
			{
				at = 0;
				for (int n = 1; n < num_near; n++)
				{
					if (near_dist[n] > near_dist[at])
					{
						at = n;
					}
				}
				if (near_dist[at] <= dist)
				{
					continue;
				}
			}
			else
			{
				num_near++;
			}
			near_node[at] = i;
			near_dist[at] = dist;
		}
		for (int k = 0; k < num_near && own == WAYPOINT_NONE; k++)
		{
			int best = -1;

			for (int n = 0; n < num_near; n++)
			{
				if (!tried[n] && (best < 0 || near_dist[n] < near_dist[best]))
				{
					best = n;
				}
			}
			if (best < 0)
			{
				break;
			}
			tried[best] = 1;
			if (NPC_BreakerCanWalkTo(self, breaker_pos[near_node[best]], qtrue)
				|| NPC_BreakerCanWalkTo(self, breaker_pos[near_node[best]], qfalse))
			{
				own = near_node[best];
			}
		}
		if (own == WAYPOINT_NONE)
		{
			return WAYPOINT_NONE;
		}

		// (the edges are open both ways)
		NPC_BreakerCosts(self, own, num_nodes);

		int found = WAYPOINT_NONE;
		float found_dist = 0.0f;

		for (int i = 0; i < num_nodes; i++)
		{
			if (breaker_cost[i] >= BREAKER_NO_WAY)
			{
				continue;
			}

			const float dist = DistanceSquared(breaker_pos[i], place);

			if (found == WAYPOINT_NONE || dist < found_dist)
			{
				found = i;
				found_dist = dist;
			}
		}
		return found;
	}

	static void NPC_BreakerPlan(const gentity_t * self, gentity_t * goal, breakerPlan_t * plan, const int num_nodes)
	{
		if (plan->levelStart != level.startTime)
		{
			plan->noWay = plan->rest = plan->nextOther = 0;
		}

		const breakerPlan_t before = *plan;

		for (int i = 0; i < num_nodes; i++)
		{
			trap->Nav_GetNodePosition(i, breaker_pos[i]);
		}

		// the goal's node: the net's nearest one with a clear way (that test needs a client), else the nearest one
		int goal_node = goal->client
			? trap->Nav_GetNearestNode((sharedEntity_t*)goal, goal->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE)
			: WAYPOINT_NONE;

		if (goal_node < 0 || goal_node >= num_nodes)
		{
			float best = BREAKER_GOAL_RANGE * BREAKER_GOAL_RANGE;

			goal_node = WAYPOINT_NONE;
			for (int i = 0; i < num_nodes; i++)
			{
				const float dist_sq = DistanceSquared(breaker_pos[i], goal->r.currentOrigin);

				if (dist_sq < best)
				{
					best = dist_sq;
					goal_node = i;
				}
			}
		}

		if (goal_node != WAYPOINT_NONE && NPC_BreakerPlanTo(self, goal_node, plan, num_nodes))
		{
			plan->noWay = plan->rest = 0;
			return;
		}

		// no way for his size
		plan->levelStart = level.startTime;
		plan->time = level.time;
		plan->have = qfalse;
		if (!goal->client)
		{
			return;
		}
		if (!plan->noWay || level.time < plan->noWay)
		{
			plan->noWay = level.time > 0 ? level.time : 1;
		}
		if (level.time - plan->noWay < BREAKER_WAIT || level.time < plan->rest)
		{
			return;
		}
		goal_node = NPC_BreakerNearestTo(self, goal->r.currentOrigin, num_nodes);
		if (goal_node != WAYPOINT_NONE)
		{
			plan->have = before.levelStart == level.startTime && before.have ? qtrue : qfalse; // (the edge he walks)
			if (NPC_BreakerPlanTo(self, goal_node, plan, num_nodes) && !plan->have)
			{
				plan->rest = level.time + BREAKER_REST; // he is there
			}
		}
	}

	// Co-op: the player he is after stays where he cannot get to (BREAKER_OTHER ms), but there is another one he has a way to: him then
	static qboolean NPC_BreakerOtherPlayer(gentity_t * self, const gentity_t * goal, breakerPlan_t * plan, const int num_nodes)
	{
		gentity_t* found = NULL;
		float found_dist = 0.0f;

		if (!plan->noWay || level.time - plan->noWay < BREAKER_OTHER || level.time < plan->nextOther || goal != self->enemy
			|| goal->s.number >= MAX_CLIENTS || self->count
			|| self->r.svFlags & SVF_LOCKEDENEMY || self->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
		{
			return qfalse;
		}
		plan->nextOther = level.time + 2000;
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			gentity_t* player = &g_entities[i];

			if (player == goal || !player->inuse || !player->client || player->client->pers.connected != CON_CONNECTED
				|| player->client->sess.sessionTeam == TEAM_SPECTATOR || player->health <= 0 || !G_ValidEnemy(self, player))
			{
				continue;
			}

			const int node = trap->Nav_GetNearestNode((sharedEntity_t*)player, player->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE);
			const float dist = Distance(self->r.currentOrigin, player->r.currentOrigin);

			if (node < 0 || node >= num_nodes || found && dist >= found_dist
				|| NPC_BreakerNearestTo(self, breaker_pos[node], num_nodes) != node)
			{
				continue;
			}
			found = player;
			found_dist = dist;
		}
		if (!found)
		{
			return qfalse;
		}
		plan->noWay = plan->rest = plan->nextOther = 0;
		plan->have = qfalse;
		G_SetEnemy(self, found);
		return qtrue;
	}

	/*
	The big walls only he can break (2026-12-30): t3_stamp, "the mutant rancor never comes through". His way to a wall like that is
	one of many things that has to go right (his enemy, the net, the blocked entity, the swing of a hand), and with a few players
	running about one of them went wrong too often. So the walls are watched: the players are out of his reach and such a wall is
	what closes his part of the map to them. After BREAKER_WALL_WAIT ms he goes to that wall and beats on it until it is gone, and
	if he cannot even get to it, it breaks after BREAKER_WALL_LAST ms.
	*/
#define BREAKER_WALL_WIDE	256.0f	// it is a wall from this size on, less is a crate
#define BREAKER_WALL_HIGH	300.0f
#define BREAKER_WALL_WAIT	7000
#define BREAKER_WALL_LAST	25000
#define BREAKER_WALL_NEAR	700.0f	// so far he goes for it ...
#define BREAKER_WALL_REACH	160.0f	// ... and from here he hits it
#define BREAKER_WALL_AREA	2500.0f	// the players are somewhere near it

	typedef struct breakerWatch_s
	{
		int levelStart;
		int next; // the next look
		int wall; // number of the wall, 0 = none
		int since; // since when it is in his way
		int swing; // his next swing at it
		int hit; // when the swing lands, 0 = none on its way
	} breakerWatch_t;

	static breakerWatch_t breaker_watch[MAX_GENTITIES];

	static float NPC_BreakerBoxGap(const gentity_t * a, const gentity_t * b)
	{
		float gap = 0.0f;

		for (int i = 0; i < 2; i++)
		{
			const float d = a->r.absmin[i] > b->r.absmax[i] ? a->r.absmin[i] - b->r.absmax[i]
				: b->r.absmin[i] > a->r.absmax[i] ? b->r.absmin[i] - a->r.absmax[i] : 0.0f;

			gap += d * d;
		}
		return sqrtf(gap);
	}

	static qboolean NPC_BreakerIsWall(const gentity_t * self, const int entNum)
	{
		if (entNum < MAX_CLIENTS || entNum >= ENTITYNUM_WORLD)
		{
			return qfalse;
		}

		const gentity_t* ent = &g_entities[entNum];

		return ent->inuse && ent->r.linked && ent->r.bmodel && ent->takedamage && ent->health > 0
			&& ent->NPC_targetname && ent->NPC_targetname[0]
			&& self->targetname && !Q_stricmp(ent->NPC_targetname, self->targetname)
			&& (ent->r.absmax[0] - ent->r.absmin[0] >= BREAKER_WALL_WIDE || ent->r.absmax[1] - ent->r.absmin[1] >= BREAKER_WALL_WIDE)
			&& ent->r.absmax[2] - ent->r.absmin[2] >= BREAKER_WALL_HIGH ? qtrue : qfalse;
	}

	// the wall between him and this player, 0 = none
	static int NPC_BreakerWallBetween(const gentity_t * self, const gentity_t * player, const int num_nodes)
	{
		vec3_t from = { 0 }, to = { 0 };
		trace_t tr = { 0 };

		// straight ahead, past his crates
		VectorCopy(self->r.currentOrigin, from);
		from[2] += self->r.maxs[2] * 0.5f;
		VectorCopy(player->r.currentOrigin, to);
		int pass = self->s.number;
		for (int i = 0; i < 4; i++)
		{
			trap->Trace(&tr, from, NULL, NULL, to, pass, CONTENTS_SOLID, qfalse, 0, 0);
			if (tr.fraction == 1.0f || tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD)
			{
				break;
			}
			if (NPC_BreakerIsWall(self, tr.entityNum))
			{
				return tr.entityNum;
			}
			VectorCopy(tr.endpos, from);
			pass = tr.entityNum;
		}
		if (tr.fraction == 1.0f)
		{
			return 0; // he sees him
		}

		// around corners: the part of the net he gets to without breaking a wall, and the wall at its edge nearest to the player
		if (num_nodes < 2 || num_nodes > BREAKER_MAX_NODES)
		{
			return 0;
		}
		if (breaker_edges_level != level.startTime)
		{
			memset(breaker_edges, 0, sizeof breaker_edges);
			breaker_edges_level = level.startTime;
		}
		for (int i = 0; i < num_nodes; i++)
		{
			trap->Nav_GetNodePosition(i, breaker_pos[i]);
		}
		breaker_wallsStay = qtrue;
		const int nearest = NPC_BreakerNearestTo(self, player->r.currentOrigin, num_nodes);
		breaker_wallsStay = qfalse;
		if (nearest == WAYPOINT_NONE)
		{
			return 0;
		}

		const int node = trap->Nav_GetNearestNode((sharedEntity_t*)player, player->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE);

		if (node >= 0 && node < num_nodes && breaker_cost[node] < BREAKER_NO_WAY)
		{
			return 0; // he gets to him as it is
		}

		int found = 0;
		float found_gap = BREAKER_WALL_AREA;

		for (int i = 0; i < num_nodes; i++)
		{
			if (breaker_cost[i] >= BREAKER_NO_WAY)
			{
				continue;
			}

			int num_edges = trap->Nav_GetNodeNumEdges(i);

			if (num_edges > BREAKER_MAX_EDGES)
			{
				num_edges = BREAKER_MAX_EDGES;
			}
			for (int k = 0; k < num_edges; k++)
			{
				const int other = trap->Nav_GetNodeEdge(i, k);

				if (other < 0 || other >= num_nodes || breaker_cost[other] < BREAKER_NO_WAY)
				{
					continue;
				}
				breaker_lastHit = ENTITYNUM_NONE;
				if (!NPC_BreakerWayOpen(self, i, other) || !NPC_BreakerIsWall(self, breaker_lastHit))
				{
					continue;
				}

				const float gap = NPC_BreakerBoxGap(player, &g_entities[breaker_lastHit]);

				if (gap < found_gap)
				{
					found = breaker_lastHit;
					found_gap = gap;
				}
			}
		}
		return found;
	}

	// every frame, before he thinks of anything else (NPC_BSRancor_Default)
	void NPC_BreakerWallWatch(gentity_t * self)
	{
		if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !self->NPC || self->health <= 0
			|| !(self->NPC->aiFlags & NPCAI_NAV_THROUGH_BREAKABLES) || !self->targetname
			|| self->s.number < MAX_CLIENTS || self->s.number >= MAX_GENTITIES)
		{
			return;
		}

		breakerWatch_t* watch = &breaker_watch[self->s.number];

		if (watch->levelStart != level.startTime)
		{
			memset(watch, 0, sizeof * watch);
			watch->levelStart = level.startTime;
		}
		if (self->count || !self->enemy && !self->wait)
		{
			watch->wall = 0; // (he has somebody in his hand, or has not seen anybody yet)
			return;
		}
		if (watch->wall && !NPC_BreakerIsWall(self, watch->wall))
		{
			if (self->NPC->blockedEntity == &g_entities[watch->wall])
			{
				self->NPC->blockedEntity = NULL;
			}
			watch->wall = 0; // it is gone
			watch->next = 0;
		}
		if (level.time >= watch->next)
		{
			const gentity_t* player = self->enemy && self->enemy->s.number < MAX_CLIENTS && self->enemy->client
				&& self->enemy->health > 0 ? self->enemy : FindClosestPlayer(self->r.currentOrigin, -1);
			const int wall = player ? NPC_BreakerWallBetween(self, player, trap->Nav_GetNumNodes()) : 0;

			watch->next = level.time + 1000;
			if (wall != watch->wall)
			{
				watch->wall = wall;
				watch->since = level.time;
				watch->swing = watch->hit = 0;
				if (wall && trap->Cvar_VariableIntegerValue("developer"))
				{
					trap->Print("%s: wall %d is in the way\n", self->targetname, wall);
				}
			}
		}
		if (!watch->wall)
		{
			return;
		}

		gentity_t* wall = &g_entities[watch->wall];
		const int waited = level.time - watch->since;
		const float gap = NPC_BreakerBoxGap(self, wall);

		if (waited < BREAKER_WALL_WAIT)
		{
			return;
		}
		if (waited >= BREAKER_WALL_LAST)
		{
			G_Damage(wall, self, self, NULL, NULL, wall->health + 100, DAMAGE_NO_PROTECTION, MOD_MELEE);
			return;
		}
		if (gap > BREAKER_WALL_NEAR)
		{
			return; // (his way takes him there, or it does not)
		}

		// to the wall (AI_Rancor.c Rancor_AttackBBrush), whatever else was in his way or how long he tried before
		self->NPC->blockedEntity = wall;
		TIMER_Remove(self, "blockedEntityIgnore");
		TIMER_Remove(self, "blockedEntityTimeOut");
		if (gap > BREAKER_WALL_REACH)
		{
			return;
		}
		if (watch->hit && level.time >= watch->hit)
		{
			watch->hit = 0;
			G_Damage(wall, self, self, NULL, NULL, 200, DAMAGE_NO_PROTECTION, MOD_MELEE);
			return;
		}
		if (!watch->hit && level.time >= watch->swing && TIMER_Done(self, "attacking") && TIMER_Done(self, "breathAttack"))
		{
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_MELEE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			TIMER_Set(self, "attacking", self->client->ps.legsTimer);
			TIMER_Remove(self, "takingPain");
			watch->hit = level.time + 900;
			watch->swing = level.time + 1700;
		}
	}

	static int NPC_BreakerRoute_Direction(gentity_t * self, gentity_t * goal, vec3_t dir)
	{
		if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !self->NPC || !goal || !goal->inuse
			|| !(self->NPC->aiFlags & NPCAI_NAV_THROUGH_BREAKABLES)
			|| self->s.number < 0 || self->s.number >= MAX_GENTITIES
			|| self->client->ps.eFlags2 & EF2_FLYING)
		{
			return 0;
		}

		const int num_nodes = trap->Nav_GetNumNodes();

		if (num_nodes < 2 || num_nodes > BREAKER_MAX_NODES)
		{
			return 0; // (no net, or one too big for this)
		}

		breakerPlan_t* plan = &breaker_plan[self->s.number];
		const float arrive = self->r.maxs[0] > 32.0f ? self->r.maxs[0] : 32.0f;

		if (plan->levelStart != level.startTime || level.time < plan->time || level.time - plan->time >= BREAKER_PLAN
			|| plan->have && DistanceHorizontal(self->r.currentOrigin, plan->point) < arrive)
		{
			NPC_BreakerPlan(self, goal, plan, num_nodes);
			if (NPC_BreakerOtherPlayer(self, goal, plan, num_nodes))
			{
				return -1; // (after him from the next time on)
			}
		}

		vec3_t to = { 0 };

		if (plan->have)
		{
			VectorSubtract(plan->point, self->r.currentOrigin, to);
			to[2] = 0.0f;
		}
		if (!plan->have || VectorNormalize(to) < 1.0f)
		{
			// After someone: no way. To a place (a script's navgoal): the net's, as before.
			return goal->client || goal == self->enemy ? -1 : 0;
		}
		VectorCopy(to, dir);
		return 1;
	}

	/*
	-------------------------
	NPC_JumpRoute_Direction

	Missions, as SP (g_navigator.cpp): the way of an NPC who can jump (SCF_NAV_CAN_JUMP) over the map's jump links
	("targetJump", NAV_StoreJumpLinks). For him a jump link is a way like any other, as long as it is, so SP takes the
	shortest way with or without a jump; where a jump link lies on a walking link, it is a jump. The engine's net has no
	such ways (its ranks are one table for everybody), so his own way is searched here over the net's nodes and the jump
	links. Only if there is a jump in it he walks it from here, up to the end of its last jump; else the net has him as
	before. At the point before a jump (reached as in SP: SP's radius) he takes off for its other end with NPC_TryJump, SP's
	jump. (2026-12-22)
	Returns 1 = a direction is set, or he took off (NPCAI_JUMP); 0 = not his business, or no jump in his way (the caller asks
	the net as before); -1 = he stands at the jump and cannot take off yet, or somebody is in his way.
	-------------------------
	*/
#define JUMPNET_MAX_NODES	(MAX_STORED_WAYPOINTS + 64)
#define JUMPNET_MAX_EDGES	24
#define JUMPNET_MAX_PATH	128
#define JUMPNET_NEAR		8
#define JUMPNET_NO_WAY		1.0e12f
#define JUMPNET_RANGE		550.0f	// SP: VIEW_RANGE
#define JUMPNET_STRAIGHT	400.0f	// SP: SafeToGoTo
#define JUMPNET_GROUND		1024.0f	// so far the ground under a straight way is looked at
#define JUMPNET_KEEP		2000	// SP: SafeToGoToDURATION
#define JUMPNET_SAME_FLOOR	60.0f	// SP: Z_CULL_OFFSET, MAX_EDGE_FLOOR_DIST
#define JUMPNET_AUTO_LEN	500.0f	// SP: MAX_EDGE_AUTO_LEN
#define JUMPNET_AUTO_NUM	4		// SP: MIN_WAY_NEIGHBORS
#define JUMPNET_AUTO_MAX	64
#define JUMPNET_PLAN		1000
#define JUMPNET_GIVE_UP		6000	// this long at a jump he cannot do, or this often without getting there ...
#define JUMPNET_TRIES		4
#define JUMPNET_GIVEN_UP	8000	// ... and he walks this long, as if there were none

	typedef struct jumpRoute_s
	{
		int levelStart; // the map start it was planned in
		int nextPlan; // no new search before this time
		int eta; // he should be at the next point by then, else he is planned anew
		int wait; // since when he stands at a jump, 0 = he does not
		int tries; // how often he took off for it
		int gaveUp; // until then he does not try the jump again he could not do
		int num; // points of the way, 0 = none
		int at; // the point he goes to
		int straight; // until then he keeps to his straight way, though it is not clear any more
		int lostTime; // when it was not clear any more, 0 = no such thing
		float lost; // how far his goal was then
		vec3_t straightGoal; // where his goal was
		vec3_t goal; // where his goal was
		short node[JUMPNET_MAX_PATH];
		byte jump[JUMPNET_MAX_PATH]; // he gets there by a jump from the point before
	} jumpRoute_t;

	static jumpRoute_t jump_route[MAX_GENTITIES];
	static int jumpnet_level = -1; // the map start the positions are of
	static int jumpnet_nodes = 0; // nodes of the net
	static int jumpnet_all = 0; // with the navgoals only a jump link knows
	static vec3_t jumpnet_pos[JUMPNET_MAX_NODES];
	static byte jumpnet_link[JUMPNET_MAX_NODES]; // has a jump link
	static float jumpnet_cost[JUMPNET_MAX_NODES];
	static short jumpnet_next[JUMPNET_MAX_NODES];
	static byte jumpnet_jump[JUMPNET_MAX_NODES]; // the way on from here is a jump
	static byte jumpnet_done[JUMPNET_MAX_NODES];
	static short jumpnet_heap[JUMPNET_MAX_NODES]; // the points with a way, not done yet, the one with the shortest on top
	static short jumpnet_heapAt[JUMPNET_MAX_NODES]; // the place of a point in it, -1: not in it
	static int jumpnet_heapNum = 0;
	static int jumpnet_ends[MAX_NAV_JUMP_LINKS][2]; // the jump links as numbers of the nodes above
	static int jumpnet_walk[JUMPNET_AUTO_MAX][2]; // walking links of the navgoals the net does not have
	static int jumpnet_walks = 0;

	extern qboolean NAVNEW_AvoidCollision(gentity_t * self, gentity_t * goal, navInfo_t * info, qboolean setBlockedInfo,
		int blockedMovesLimit);
	extern void NPC_ClearBlocked(const gentity_t * self);

	// somebody for whom this map has jump links
	static qboolean NPC_JumpRoute_Uses(const gentity_t * self)
	{
		const navJumpLink_t* links = NULL;

		return level.gametype == GT_SINGLE_PLAYER && self && self->client && self->NPC
			&& self->NPC->scriptFlags & SCF_NAV_CAN_JUMP
			&& !(self->NPC->scriptFlags & SCF_NO_ACROBATICS)
			&& !(self->client->ps.eFlags2 & EF2_FLYING)
			&& self->s.number >= MAX_CLIENTS && self->s.number < MAX_GENTITIES
			&& NAV_GetJumpLinks(&links) > 0 ? qtrue : qfalse;
	}

	// the ground under a line between two points, at most the first <range> of it (a trace along it alone also goes across
	// a gap)
	static qboolean NPC_JumpRoute_Ground(const vec3_t from, const vec3_t to, const float range)
	{
		const float dist = Distance(from, to);

		for (float at = 64.0f; at < dist - 16.0f && at <= range; at += 64.0f)
		{
			vec3_t top = { 0 }, down = { 0 };
			trace_t tr = { 0 };

			for (int i = 0; i < 3; i++)
			{
				top[i] = from[i] + (to[i] - from[i]) * at / dist;
			}
			VectorCopy(top, down);
			down[2] += DEFAULT_MINS_2 - 48.0f;
			trap->Trace(&tr, top, vec3_origin, vec3_origin, down, ENTITYNUM_NONE, MASK_NPCSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (tr.fraction >= 1.0f)
			{
				return qfalse;
			}
		}
		return qtrue;
	}

	// straight from one point to another on foot (a man's box, as the net's own links)
	static qboolean NPC_JumpRoute_CanWalk(const vec3_t from, const vec3_t to)
	{
		const vec3_t mins = { -15.0f, -15.0f, DEFAULT_MINS_2 + STEPSIZE };
		const vec3_t maxs = { 15.0f, 15.0f, DEFAULT_MAXS_2 };
		const float dist = Distance(from, to);
		const float dz = fabsf(to[2] - from[2]);
		int mask = MASK_NPCSOLID & ~CONTENTS_BODY | CONTENTS_BOTCLIP;
		trace_t tr = { 0 };

		if (dz > 48.0f && dz > DistanceHorizontal(from, to))
		{
			return qfalse; // (too steep)
		}
		trap->Trace(&tr, from, mins, maxs, to, ENTITYNUM_NONE, mask, qfalse, 0, 0);
		if (tr.allsolid || tr.startsolid)
		{
			mask &= ~CONTENTS_BOTCLIP; // (in a "do not enter" brush)
			trap->Trace(&tr, from, mins, maxs, to, ENTITYNUM_NONE, mask, qfalse, 0, 0);
		}
		if (tr.allsolid || tr.startsolid)
		{
			return qfalse;
		}
		// (a point may be nearer to a wall than he is wide: near enough counts, as in nav_check_ahead)
		if (tr.fraction < 1.0f && dist > maxs[0] && tr.fraction < 1.0f - maxs[0] / dist
			&& !(tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD && G_EntIsUnlockedDoor(tr.entityNum)))
		{
			return qfalse;
		}
		return NPC_JumpRoute_Ground(from, to, JUMPNET_RANGE);
	}

	// His goal is in a clear line, but SP would ask the net all the same (STEER::SafeToGoTo): it is too far away, or there is
	// no ground on the way
	static qboolean NPC_JumpRoute_NotStraight(const gentity_t * self, const gentity_t * goal)
	{
		return NPC_JumpRoute_Uses(self) && goal
			&& (Distance(self->r.currentOrigin, goal->r.currentOrigin) > JUMPNET_STRAIGHT
				|| !NPC_JumpRoute_Ground(self->r.currentOrigin, goal->r.currentOrigin, JUMPNET_STRAIGHT)) ? qtrue : qfalse;
	}

	// Should he look for a way with a jump? Not while his straight way is clear, and as in SP (STEER::SafeToGoTo) not for 2 s
	// after that: at the edge of a rise the rise itself cuts the line to a goal below. And a straight way that did not go on
	// is no straight way again until he is nearer than he was: he walked back to the jump's start, had a clear line there,
	// came on to the edge, walked back again ... (md_ladder_votj's spire, 2026-12-23)
	static qboolean NPC_JumpRoute_Wanted(const gentity_t * self, const gentity_t * goal, const qboolean straight)
	{
		if (!NPC_JumpRoute_Uses(self) || !goal)
		{
			return qfalse;
		}

		jumpRoute_t* route = &jump_route[self->s.number];
		const float dist = Distance(self->r.currentOrigin, goal->r.currentOrigin);
		const qboolean clear = straight && !NPC_JumpRoute_NotStraight(self, goal) ? qtrue : qfalse;

		if (Distance(route->straightGoal, goal->r.currentOrigin) > 64.0f || route->straight > level.time + JUMPNET_KEEP
			|| route->lostTime > level.time || route->lostTime && level.time - route->lostTime > 2 * JUMPNET_GIVEN_UP)
		{
			// (another goal, another map start, or long ago)
			route->straight = 0;
			route->lostTime = 0;
		}
		if (clear)
		{
			if (route->lostTime && dist > route->lost - 16.0f)
			{
				return qtrue;
			}
			route->straight = level.time + JUMPNET_KEEP;
			route->lostTime = 0;
			VectorCopy(goal->r.currentOrigin, route->straightGoal);
			return qfalse;
		}
		if (level.time < route->straight)
		{
			if (!route->lostTime)
			{
				route->lostTime = level.time;
				route->lost = dist;
			}
			return qfalse;
		}
		return qtrue;
	}

	// The nodes next to a point, the nearest first, with SP's distance (GetNearestNode: one that is higher or lower counts
	// as further away). Returns how many.
	static int NPC_JumpRoute_Near(const vec3_t point, int node[JUMPNET_NEAR], float dist[JUMPNET_NEAR])
	{
		int num = 0;

		for (int i = 0; i < jumpnet_all; i++)
		{
			const float dz = fabsf(jumpnet_pos[i][2] - point[2]);
			float d = DistanceSquared(jumpnet_pos[i], point);

			if (dz > JUMPNET_RANGE / 4.0f)
			{
				continue;
			}
			if (dz > 30.0f)
			{
				d += dz * dz;
			}
			if (d > JUMPNET_RANGE * JUMPNET_RANGE)
			{
				continue;
			}
			d = sqrtf(d);

			int at = num;

			while (at > 0 && dist[at - 1] > d)
			{
				at--;
			}
			if (at >= JUMPNET_NEAR)
			{
				continue;
			}
			if (num < JUMPNET_NEAR)
			{
				num++;
			}
			for (int m = num - 1; m > at; m--)
			{
				dist[m] = dist[m - 1];
				node[m] = node[m - 1];
			}
			dist[at] = d;
			node[at] = i;
		}
		return num;
	}

	// the net's nodes and the jump links of this map
	static qboolean NPC_JumpRoute_Net(void)
	{
		const navJumpLink_t* links = NULL;
		const int num_links = NAV_GetJumpLinks(&links);
		const int num_nodes = trap->Nav_GetNumNodes();

		if (jumpnet_level == level.startTime && jumpnet_nodes == num_nodes)
		{
			return jumpnet_all > 0 ? qtrue : qfalse;
		}
		jumpnet_level = level.startTime;
		jumpnet_nodes = num_nodes;
		jumpnet_all = 0;
		// (md_toaj_jedi has no waypoints at all, only navgoals with jump links: its howlers have a way too, 2026-12-23)
		if (num_nodes < 0 || num_nodes > MAX_STORED_WAYPOINTS || num_links > MAX_NAV_JUMP_LINKS)
		{
			return qfalse;
		}
		memset(jumpnet_link, 0, sizeof jumpnet_link);
		for (int i = 0; i < num_nodes; i++)
		{
			trap->Nav_GetNodePosition(i, jumpnet_pos[i]);
		}

		int num = num_nodes;

		for (int i = 0; i < num_links; i++)
		{
			for (int side = 0; side < 2; side++)
			{
				int node = links[i].node[side];

				if (node < 0)
				{
					// (a navgoal the net does not have: one of the points before, or a new one)
					node = num_nodes;
					while (node < num && Distance(jumpnet_pos[node], links[i].pos[side]) > 1.0f)
					{
						node++;
					}
					if (node >= JUMPNET_MAX_NODES)
					{
						return qfalse;
					}
					if (node == num)
					{
						VectorCopy(links[i].pos[side], jumpnet_pos[num]);
						num++;
					}
				}
				jumpnet_ends[i][side] = node;
				jumpnet_link[node] = 1;
			}
		}
		jumpnet_all = num;

		// as SP: such a navgoal is linked to the points around it
		jumpnet_walks = 0;
		for (int i = num_nodes; i < num; i++)
		{
			int near_node[JUMPNET_NEAR] = { 0 };
			float near_dist[JUMPNET_NEAR] = { 0 };
			const float* from = jumpnet_pos[i];
			const int num_near = NPC_JumpRoute_Near(from, near_node, near_dist);
			int linked = 0;

			for (int k = 0; k < num_near && linked < JUMPNET_AUTO_NUM && jumpnet_walks < JUMPNET_AUTO_MAX; k++)
			{
				const int other = near_node[k];

				if (other < 0 || other >= JUMPNET_MAX_NODES || other == i)
				{
					continue;
				}
				const float len = other < num_nodes ? JUMPNET_AUTO_LEN : JUMPNET_AUTO_LEN / 2.0f;
				const float* to = jumpnet_pos[other];

				if (Distance(from, to) <= len
					&& fabsf(from[2] - to[2]) <= JUMPNET_SAME_FLOOR
					&& NPC_JumpRoute_CanWalk(from, to))
				{
					jumpnet_walk[jumpnet_walks][0] = i;
					jumpnet_walk[jumpnet_walks][1] = other;
					jumpnet_walks++;
					linked++;
				}
			}
		}
		return qtrue;
	}

	static float NPC_JumpRoute_Radius(const gentity_t * self, const int node)
	{
		// SP (FindPath): three times his own width, at most 60, or 0.4 of the point's radius
		const float own = (self->r.maxs[0] < 20.0f ? self->r.maxs[0] : 20.0f) * 3.0f;
		const float radius = node < jumpnet_nodes ? trap->Nav_GetNodeRadius(node) * 0.40f : 0.0f;

		return own > radius ? own : radius;
	}

	static qboolean NPC_JumpRoute_Reached(const gentity_t * self, const int node, const float more)
	{
		const float* point = jumpnet_pos[node];
		const float dz = fabsf(self->r.currentOrigin[2] - point[2]);
		const float dist = dz < JUMPNET_SAME_FLOOR
			? DistanceHorizontal(self->r.currentOrigin, point) : Distance(self->r.currentOrigin, point);

		return dist < NPC_JumpRoute_Radius(self, node) + more ? qtrue : qfalse;
	}

	static void NPC_JumpRoute_NextPoint(const gentity_t * self, jumpRoute_t * route)
	{
		// SP: a quarter of his run speed, and planned anew if he is not there by then
		const float speed = self->NPC->stats.runSpeed > 60 ? self->NPC->stats.runSpeed : 60.0f;
		const int time = (int)(Distance(self->r.currentOrigin, jumpnet_pos[route->node[route->at]]) / (speed * 0.25f) * 1000.0f);

		route->eta = level.time + (time > 3000 ? time : 3000);
	}

	// (2026-12-23: a heap, as going through all points for each of them took 0.25 ms a plan with 494 of them)
	static qboolean NPC_JumpRoute_Shorter(const int a, const int b)
	{
		return jumpnet_cost[a] < jumpnet_cost[b] || jumpnet_cost[a] == jumpnet_cost[b] && a < b ? qtrue : qfalse;
	}

	static void NPC_JumpRoute_HeapSet(const int at, const int node)
	{
		jumpnet_heap[at] = (short)node;
		jumpnet_heapAt[node] = (short)at;
	}

	// a point that is new in it, or whose way got shorter
	static void NPC_JumpRoute_HeapUp(const int node)
	{
		int at = jumpnet_heapAt[node] >= 0 ? jumpnet_heapAt[node] : jumpnet_heapNum++;

		while (at > 0 && NPC_JumpRoute_Shorter(node, jumpnet_heap[(at - 1) / 2]))
		{
			NPC_JumpRoute_HeapSet(at, jumpnet_heap[(at - 1) / 2]);
			at = (at - 1) / 2;
		}
		NPC_JumpRoute_HeapSet(at, node);
	}

	// takes the point with the shortest way out of it
	static int NPC_JumpRoute_HeapTop(void)
	{
		if (jumpnet_heapNum <= 0)
		{
			return WAYPOINT_NONE;
		}

		const int top = jumpnet_heap[0];
		const int last = jumpnet_heap[--jumpnet_heapNum];

		jumpnet_heapAt[top] = -1;
		if (jumpnet_heapNum > 0)
		{
			int at = 0;

			for (;;)
			{
				int child = at * 2 + 1;

				if (child + 1 < jumpnet_heapNum && NPC_JumpRoute_Shorter(jumpnet_heap[child + 1], jumpnet_heap[child]))
				{
					child++;
				}
				if (child >= jumpnet_heapNum || !NPC_JumpRoute_Shorter(jumpnet_heap[child], last))
				{
					break;
				}
				NPC_JumpRoute_HeapSet(at, jumpnet_heap[child]);
				at = child;
			}
			NPC_JumpRoute_HeapSet(at, last);
		}
		return top;
	}

	// the way from <to> over the neighbouring point <at>, if it is shorter than the one it has
	static void NPC_JumpRoute_Link(const int at, const int to, const qboolean jump)
	{
		if (to < 0 || to >= jumpnet_all || jumpnet_done[to])
		{
			return;
		}

		const float cost = jumpnet_cost[at] + Distance(jumpnet_pos[at], jumpnet_pos[to]);

		// (as long as the walking link between the same two: it is a jump, as in SP)
		if (cost < jumpnet_cost[to] || jump && cost == jumpnet_cost[to])
		{
			if (jump || at >= jumpnet_nodes || to >= jumpnet_nodes || trap->Nav_EdgeFailed(at, to) == -1)
			{
				jumpnet_cost[to] = cost;
				jumpnet_next[to] = (short)at;
				jumpnet_jump[to] = jump ? 1 : 0;
				NPC_JumpRoute_HeapUp(to);
			}
		}
	}

	static void NPC_JumpRoute_Plan(const gentity_t * self, const gentity_t * goal, jumpRoute_t * route)
	{
		int near_node[JUMPNET_NEAR] = { 0 };
		float near_dist[JUMPNET_NEAR] = { 0 };
		const navJumpLink_t* links = NULL;
		const int num_links = NAV_GetJumpLinks(&links);

		route->levelStart = level.startTime;
		route->nextPlan = level.time + JUMPNET_PLAN + self->s.number % 8 * 50; // (not all of them in one frame)
		route->num = 0;
		route->at = 0;
		VectorCopy(goal->r.currentOrigin, route->goal);
		if (!NPC_JumpRoute_Net())
		{
			return;
		}

		// the goal's point: the nearest one from which it is a way on foot
		int num_near = NPC_JumpRoute_Near(goal->r.currentOrigin, near_node, near_dist);
		int goal_node = WAYPOINT_NONE;

		for (int i = 0; i < num_near && goal_node == WAYPOINT_NONE; i++)
		{
			if (NPC_JumpRoute_CanWalk(jumpnet_pos[near_node[i]], goal->r.currentOrigin))
			{
				goal_node = near_node[i];
			}
		}
		if (goal_node == WAYPOINT_NONE)
		{
			if (!num_near)
			{
				return;
			}
			goal_node = near_node[0];
		}

		// every point's way to it
		for (int i = 0; i < jumpnet_all; i++)
		{
			jumpnet_cost[i] = JUMPNET_NO_WAY;
			jumpnet_done[i] = 0;
			jumpnet_next[i] = WAYPOINT_NONE;
			jumpnet_jump[i] = 0;
			jumpnet_heapAt[i] = -1;
		}
		jumpnet_cost[goal_node] = 0.0f;
		jumpnet_heapNum = 0;
		NPC_JumpRoute_HeapUp(goal_node);
		for (int at = NPC_JumpRoute_HeapTop(); at != WAYPOINT_NONE; at = NPC_JumpRoute_HeapTop())
		{
			jumpnet_done[at] = 1;

			int num_edges = at < jumpnet_nodes ? trap->Nav_GetNodeNumEdges(at) : 0;

			if (num_edges > JUMPNET_MAX_EDGES)
			{
				num_edges = JUMPNET_MAX_EDGES;
			}
			for (int k = 0; k < num_edges; k++)
			{
				NPC_JumpRoute_Link(at, trap->Nav_GetNodeEdge(at, k), qfalse);
			}
			for (int k = 0; k < jumpnet_walks; k++)
			{
				if (jumpnet_walk[k][0] == at || jumpnet_walk[k][1] == at)
				{
					NPC_JumpRoute_Link(at, jumpnet_walk[k][jumpnet_walk[k][0] == at ? 1 : 0], qfalse);
				}
			}
			for (int k = 0; jumpnet_link[at] && k < num_links; k++)
			{
				if (jumpnet_ends[k][0] == at || jumpnet_ends[k][1] == at)
				{
					NPC_JumpRoute_Link(at, jumpnet_ends[k][jumpnet_ends[k][0] == at ? 1 : 0], qtrue);
				}
			}
		}

		// his point: the one he stands at, else of those next to him the one with the shortest way over it he can walk to.
		// (At the point before a jump he takes the jump, also where he could go down into the gap: he does not get out of it)
		int start = WAYPOINT_NONE;
		float best = JUMPNET_NO_WAY;

		num_near = NPC_JumpRoute_Near(self->r.currentOrigin, near_node, near_dist);
		for (int i = 0; i < num_near; i++)
		{
			const float total = near_dist[i] + jumpnet_cost[near_node[i]];
			const qboolean at_it = NPC_JumpRoute_Reached(self, near_node[i], 0.0f);

			if (total < best && (at_it || NPC_JumpRoute_CanWalk(self->r.currentOrigin, jumpnet_pos[near_node[i]])))
			{
				best = total;
				start = near_node[i];
			}
			if (at_it && start != WAYPOINT_NONE)
			{
				break;
			}
		}
		if (start == WAYPOINT_NONE)
		{
			return;
		}

		// the way, up to its last jump
		int num = 0, last_jump = 0;

		for (int node = start, jump = 0; node != WAYPOINT_NONE && num < JUMPNET_MAX_PATH; num++)
		{
			route->node[num] = (short)node;
			route->jump[num] = (byte)jump;
			if (jump)
			{
				last_jump = num;
			}
			jump = jumpnet_jump[node];
			node = jumpnet_next[node];
		}
		if (last_jump)
		{
			route->num = last_jump + 1;
			NPC_JumpRoute_NextPoint(self, route);
		}
	}

	// he stands at a jump of the net and tries it, or gave it up a moment ago
	static qboolean NPC_JumpRoute_AtJump(const gentity_t * self)
	{
		const jumpRoute_t* route = &jump_route[self->s.number];

		if (route->levelStart != level.startTime)
		{
			return qfalse;
		}
		return route->num && route->jump[route->at] && level.time <= route->eta || route->gaveUp > level.time ? qtrue : qfalse;
	}

	static int NPC_JumpRoute_Direction(gentity_t * self, gentity_t * goal, navInfo_t * info)
	{
		if (!NPC_JumpRoute_Uses(self) || !goal || !goal->inuse || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return 0;
		}
		// (2026-12-27) a cutscene's actor to a mark that is cut off from the net: no way for SP either. He stands for two seconds,
		// then leaps right to it (NPC_CinematicMoveToGoal). Over the jump link beside him Qui-Gon was down from md_dotf's catwalk
		// before the camera showed him up there
		if ((self->NPC->tempBehavior ? self->NPC->tempBehavior : self->NPC->behaviorState) == BS_CINEMATIC
			&& NAV_CutOffNavgoal(goal->r.currentOrigin))
		{
			return 0;
		}

		jumpRoute_t* route = &jump_route[self->s.number];

		if (route->levelStart != level.startTime || route->nextPlan > level.time + 2 * JUMPNET_GIVEN_UP)
		{
			route->levelStart = level.startTime;
			route->num = 0;
			route->nextPlan = 0;
			route->wait = 0;
			route->tries = 0;
			route->gaveUp = 0;
		}

		// the points he has reached
		qboolean reached = qfalse;

		while (route->num && NPC_JumpRoute_Reached(self, route->node[route->at], 0.0f))
		{
			reached = qtrue;
			if (route->jump[route->at])
			{
				route->wait = 0;
				route->tries = 0;
			}
			if (++route->at >= route->num)
			{
				route->num = 0; // (the last jump is done: the net has him again)
				route->nextPlan = level.time;
			}
			else
			{
				NPC_JumpRoute_NextPoint(self, route);
			}
		}

		// a new way: none yet, he is late, his goal is somewhere else, or he is not where he should take off (he fell)
		if (!route->num ? level.time >= route->nextPlan
			: level.time > route->eta
			|| reached && Distance(route->goal, goal->r.currentOrigin) > 64.0f
			|| Distance(route->goal, goal->r.currentOrigin) > 256.0f && level.time >= route->nextPlan
			|| route->jump[route->at] && level.time >= route->nextPlan
			&& !NPC_JumpRoute_Reached(self, route->node[route->at - 1], 16.0f))
		{
			NPC_JumpRoute_Plan(self, goal, route);
			while (route->num && route->at < route->num - 1
				&& NPC_JumpRoute_Reached(self, route->node[route->at], 0.0f))
			{
				route->at++;
				NPC_JumpRoute_NextPoint(self, route);
			}
		}
		if (!route->num)
		{
			return 0;
		}

		const float* point = jumpnet_pos[route->node[route->at]];

		if (route->jump[route->at])
		{
			if (!NPC_JumpRoute_Reached(self, route->node[route->at - 1], 16.0f))
			{
				return 0; // (not from here: a new way in a moment)
			}
			if (!route->wait)
			{
				route->wait = level.time;
			}
			if (route->tries < JUMPNET_TRIES && NPC_TryJump_Pos(point, 0, 0))
			{
				// off he goes, or he walks backwards first (NPC_JumpBackingUp)
				self->NPC->aiFlags |= NPCAI_JUMP;
				if (self->NPC->jumpTime)
				{
					self->client->ps.groundEntityNum = ENTITYNUM_NONE; // (NPC_Jumping takes the ground for the landing)
					route->wait = 0;
					route->tries++;
				}
				return 1;
			}
			if (route->tries >= JUMPNET_TRIES || level.time - route->wait > JUMPNET_GIVE_UP)
			{
				route->wait = 0;
				route->tries = 0;
				route->num = 0;
				route->nextPlan = route->gaveUp = level.time + JUMPNET_GIVEN_UP;
				return 0;
			}
			return -1;
		}

		// on foot to the next point, around whoever is in the way (as NAVNEW_MoveToGoal)
		navInfo_t walk = *info;

		VectorSubtract(point, self->r.currentOrigin, walk.direction);
		VectorNormalize(walk.direction);
		if (!NAVNEW_AvoidCollision(self, goal, &walk, qtrue, 5))
		{
			self->NPC->aiFlags |= NPCAI_BLOCKED;
			VectorCopy(point, self->NPC->blockedDest);
			return -1;
		}
		NPC_ClearBlocked(self);
		*info = walk;
		return 1;
	}

	/*
	-------------------------
	NPC_NetWay

	SP's navigator (NPC_nav.c), as in SP's NPC_MoveToGoal: he goes straight only to what is next to him, to everything else from
	point to point over the map's net. MP's NPCs went straight whenever the line was free, however far away the goal was. So a
	trooper came right up to a man with a saber and stood there; SP's runs around him and shoots on his way.
	Not for who flies (but who wears a jetpack: NAV_FliesByNet), for vehicles, and for the rancor, who has a way of his own through what he breaks
	(NPC_BreakerRoute_Direction).
	-------------------------
	*/
	typedef enum
	{
		NETWAY_NONE, // the map has no net, he does not use it, or it has no way for him: MP's own ways
		NETWAY_STRAIGHT, // to the goal, it is next to him
		NETWAY_POINT, // to the next point of his way
		NETWAY_TRAIL, // along the trail a player left, or to him (NPC_trail.c)
		NETWAY_BLOCKED // no way, and in a fight he stands there then, as in SP
	} netWay_t;

	static netWay_t netway = NETWAY_NONE;
	static vec3_t netway_point;
	static float netway_slowing = 0.0f; // so far before the point he slows down

	static netWay_t NPC_NetWay(gentity_t * self, const gentity_t * goal)
	{
		if (NAV_NetGoTo(self, goal, goal->r.currentOrigin, netway_point, &netway_slowing))
		{
			NAV_NetFlyToNext(self); // (in the air or on the ground: who wears a jetpack)
			VectorSubtract(netway_point, self->r.currentOrigin, frameNavInfo.direction);
			VectorNormalize(frameNavInfo.direction);
			return NETWAY_POINT;
		}
		return self->enemy && (goal == self->enemy || goal == self->NPC->tempGoal) ? NETWAY_BLOCKED : NETWAY_NONE;
	}

	// a straight way there that MP's own ways would take
	//(2026-12-24: SP never looks at tryStraight. Without it he goes straight on too, but only with ground under the line. It
	//was always the net: a Jedi who hunts, a droid on its way and a wampa went from point to point in the open)
	static qboolean NPC_StraightWay(const qboolean tryStraight)
	{
		return NPC_ClearPathToGoal(NPCS.NPCInfo->goalEntity) && (tryStraight || FlyingCreature(NPCS.NPC)
			|| NPC_JumpRoute_Ground(NPCS.NPC->r.currentOrigin, NPCS.NPCInfo->goalEntity->r.currentOrigin, JUMPNET_GROUND))
			? qtrue : qfalse;
	}

	static qboolean NPC_GetMoveDirectionAltRoute(vec3_t out, const qboolean tryStraight)
	{
		vec3_t angles = { 0 };

		netway = NETWAY_NONE;
		NPCS.NPCInfo->aiFlags &= ~NPCAI_BLOCKED;

		//Clear the struct
		memset(&frameNavInfo, 0, sizeof frameNavInfo);

		//Get our movement, if any
		if (NPC_GetMoveInformation(frameNavInfo.direction, &frameNavInfo.distance) == qfalse)
			return qfalse;

		//For starters
		VectorCopy(frameNavInfo.direction, frameNavInfo.pathDirection);

		//If on a ladder, move appropriately
		if (NPCS.NPC->watertype & CONTENTS_LADDER)
		{
			NPC_LadderMove(frameNavInfo.direction);
			return qtrue;
		}

		//to a player on a map without waypoints: along the trail he left, or straight to him (NPC_trail.c)
		gentity_t* goal = NPCS.NPCInfo->goalEntity;
		const qboolean reached = STEER_Reached(NPCS.NPC, goal->r.currentOrigin,
			(float)(NPCS.NPCInfo->goalRadius & ~NAVGOAL_USE_RADIUS));
		vec3_t trail_dir = { 0 };
		const int trail_way = reached ? 0 : NPC_TrailDirection(NPCS.NPC, goal, trail_dir);

		if (trail_way < 0 && NPCS.NPCInfo->aiFlags & NPCAI_JUMP)
		{
			VectorCopy(frameNavInfo.direction, out);
			return qtrue; // (he has just taken off)
		}

		//SP's net
		const qboolean by_net = !trail_way && NAV_NetUses(NPCS.NPC) ? qtrue : qfalse;

		//SP's STEER::GoTo comes first, on a map without the net too: he goes straight to what is next to him, or near and in a
		//clear line
		if ((trail_way == 2 || !trail_way && NAV_WalksAsSP(NPCS.NPC))
			&& (reached || STEER_SafeToGoTo(NPCS.NPC, goal, goal->r.currentOrigin)))
		{
			netway = NETWAY_STRAIGHT;
		}

		//Attempt a straight move to goal
		//(missions: for a jumper, a clear line over a gap or to somebody far away is no straight way if there is a jump in
		//his way over the net)
		qboolean straight = netway == NETWAY_STRAIGHT || !by_net && !trail_way && NPC_StraightWay(tryStraight) ? qtrue : qfalse;
		const int jumper = NPC_JumpRoute_Wanted(NPCS.NPC, goal, straight)
			? NPC_JumpRoute_Direction(NPCS.NPC, goal, &frameNavInfo) : 0;

		if (jumper)
		{
			netway = NETWAY_NONE;
		}
		else if (by_net || netway == NETWAY_STRAIGHT)
		{
			if (netway == NETWAY_STRAIGHT)
			{
				NAV_NetClearPath(NPCS.NPC);
			}
			else
			{
				netway = NPC_NetWay(NPCS.NPC, goal);
				frameNavInfo.flags |= NIF_MACRO_NAV;
			}
			if (netway == NETWAY_BLOCKED)
			{
				return qfalse;
			}
			if (netway != NETWAY_NONE)
			{
				VectorCopy(frameNavInfo.direction, out);
				return qtrue;
			}
			frameNavInfo.flags &= ~NIF_MACRO_NAV;
			straight = NPC_StraightWay(tryStraight);
		}

		if (trail_way > 0)
		{
			VectorCopy(trail_dir, frameNavInfo.direction);
			VectorMA(NPCS.NPC->r.currentOrigin, 64.0f, trail_dir, netway_point);
			netway = NETWAY_TRAIL;
			frameNavInfo.flags |= NIF_MACRO_NAV;
		}
		else if (!straight || jumper)
		{
			//blocked
			//Can't get straight to goal, use macro nav
			//(missions: a jumper's way over the map's jump links, or a rancor's own way over the net - SP's size and
			//breakable rules - comes before the net's)
			const int breaker = trail_way < 0 ? -1 : jumper ? jumper // (he waits for a lift, or can't jump over a gap)
				: NPC_BreakerRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity, frameNavInfo.direction);

			if (breaker <= 0 && (breaker < 0 || NAVNEW_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE
				&& !NPC_WPRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, frameNavInfo.direction)
				&& !NPC_EdgeEntry_Direction(NPCS.NPC, frameNavInfo.direction)))
			{
				//Can't reach goal, just face
				vectoangles(frameNavInfo.direction, angles);
				NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
				return qfalse;
			}
			//else we are on our way
			frameNavInfo.flags |= NIF_MACRO_NAV;
		}
		else
		{
			//we have no architectural problems, see if there are ents inthe way and try to go around them
			//not blocked
			if (d_altRoutes.integer)
			{
				//try macro nav
				navInfo_t tempInfo = { 0 };
				memcpy(&tempInfo, &frameNavInfo, sizeof tempInfo);
				if (NAVNEW_AvoidCollision(NPCS.NPC, NPCS.NPCInfo->goalEntity, &tempInfo, qtrue, 5) == qfalse)
				{
					//revert to macro nav
					//Can't get straight to goal, dump tempInfo and use macro nav
					const int breaker = NPC_BreakerRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity,
						frameNavInfo.direction);

					if (breaker <= 0 && (breaker < 0 || NAVNEW_MoveToGoal(NPCS.NPC, &frameNavInfo) == WAYPOINT_NONE
						&& !NPC_WPRoute_Direction(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, frameNavInfo.direction)
						&& !NPC_EdgeEntry_Direction(NPCS.NPC, frameNavInfo.direction)))
					{
						//Can't reach goal, just face
						vectoangles(frameNavInfo.direction, angles);
						NPCS.NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
						return qfalse;
					}
					//else we are on our way
					frameNavInfo.flags |= NIF_MACRO_NAV;
				}
				else
				{
					//otherwise, either clear or can avoid
					memcpy(&frameNavInfo, &tempInfo, sizeof frameNavInfo);
				}
			}
			else
			{
				//OR: just give up
				if (NAVNEW_AvoidCollision(NPCS.NPC, NPCS.NPCInfo->goalEntity, &frameNavInfo, qtrue, 30) == qfalse)
				{
					//give up
					return qfalse;
				}
			}
		}

		VectorCopy(frameNavInfo.direction, out);

		return qtrue;
	}

	/*
	-------------------------
	NPC_BlockedJump

	Missions, as SP (g_navigator.cpp, STEER::DeActivate): who can jump (SCF_NAV_CAN_JUMP) and has not got on for 2 s - the net
	has no way to his goal, or somebody stands in his way whom he cannot get around - jumps to where he wants to go: next to his
	goal, or to the next point of his way if he has one. After 8 s without a point of the net near him he tries the last one he
	had, and after 15 s, if no player can see him or that point, he is put there. He only stood and faced his goal, for good.
	Who flies (SCF_NAV_CAN_FLY) does not jump, he is only put there.
	(An actor in a cutscene has his own: NPC_CinematicMoveToGoal.) (2026-12-23)
	Returns qtrue = he took off, or walks backwards first (NPC_JumpBackingUp).
	-------------------------
	*/
#define NPC_BLOCKED_JUMP	2000
#define NPC_BLOCKED_LAST	8000
#define NPC_BLOCKED_PUT		15000
#define NPC_BLOCKED_TRIES	3 // (jumps that did not get him on: he does not hop on the spot for good)

	static qboolean NPC_PlayersPVS(const vec3_t point)
	{
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			const gentity_t* player = &g_entities[i];

			if (player->inuse && player->client && player->client->pers.connected == CON_CONNECTED
				&& trap->InPVS(player->client->ps.origin, point))
			{
				return qtrue;
			}
		}
		return qfalse;
	}

	// SP G_CheckInSolidTeleport
	static qboolean NPC_FitsAt(const gentity_t * self, const vec3_t point)
	{
		vec3_t mins = { 0 }, end = { 0 };
		trace_t tr = { 0 };

		VectorCopy(point, end);
		end[2] += self->r.mins[2];
		VectorCopy(self->r.mins, mins);
		mins[2] = 0.0f;
		trap->Trace(&tr, point, mins, self->r.maxs, end, self->s.number, self->clipmask, qfalse, 0, 0);
		return tr.allsolid || tr.startsolid ? qfalse : qtrue;
	}

	// he is at that point of the net already: to jump there would only be a hop on the spot
	static qboolean NPC_IsAt(const gentity_t * self, const vec3_t point)
	{
		return DistanceHorizontal(point, self->r.currentOrigin) <= 2.0f * self->r.maxs[0]
			&& fabsf(point[2] - self->r.currentOrigin[2]) <= self->r.maxs[2] - self->r.mins[2] ? qtrue : qfalse;
	}

	static qboolean NPC_BlockedJump(const qboolean blocked)
	{
		gentity_t* self = NPCS.NPC;
		gNPC_t* info = NPCS.NPCInfo;
		gentity_t* goal = info->goalEntity;

		if (level.gametype != GT_SINGLE_PLAYER)
		{
			return qfalse;
		}
		if (!blocked || !goal || (info->tempBehavior ? info->tempBehavior : info->behaviorState) == BS_CINEMATIC
			|| Distance(self->r.currentOrigin, goal->r.currentOrigin) < (float)(info->goalRadius & ~NAVGOAL_USE_RADIUS)) // (SP STEER::Reached)
		{
			info->blockedSince = 0;
			return qfalse;
		}
		if (!info->blockedSince || level.time - info->blockedLast > 1000)
		{
			info->blockedSince = level.time; // (or he did something else in between, a fight: from the start again)
			info->blockedJumps = 0;
		}
		info->blockedLast = level.time;

		const int blocked_for = level.time - info->blockedSince;

		if (blocked_for <= NPC_BLOCKED_JUMP || !(info->scriptFlags & (SCF_NAV_CAN_JUMP | SCF_NAV_CAN_FLY)))
		{
			return qfalse;
		}

		vec3_t point = { 0 };
		qboolean back = qfalse, going;

		if (blocked_for > NPC_BLOCKED_LAST && self->lastWaypoint != WAYPOINT_NONE)
		{
			if (self->waypoint != WAYPOINT_NONE)
			{
				trap->Nav_GetNodePosition(self->waypoint, point);
			}
			if (self->waypoint == WAYPOINT_NONE || Distance(point, self->r.currentOrigin) > 150.0f)
			{
				trap->Nav_GetNodePosition(self->lastWaypoint, point);
				back = !NPC_IsAt(self, point);
			}
		}
		if (back)
		{
			if (blocked_for > NPC_BLOCKED_PUT && !NPC_PlayersPVS(point) && !NPC_PlayersPVS(self->r.currentOrigin)
				&& NPC_FitsAt(self, point))
			{
				trap->UnlinkEntity((sharedEntity_t*)self);
				VectorCopy(point, self->client->ps.origin);
				VectorCopy(point, self->r.currentOrigin);
				VectorClear(self->client->ps.velocity);
				self->client->ps.eFlags ^= EF_TELEPORT_BIT;
				trap->LinkEntity((sharedEntity_t*)self);
				self->waypoint = self->lastWaypoint = WAYPOINT_NONE;
				self->noWaypointTime = 0;
				G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.wav");
				return qfalse;
			}
		}
		if (info->blockedJumps >= NPC_BLOCKED_TRIES || NPC_JumpRoute_AtJump(self))
		{
			return qfalse; // (at a jump of the net he has his own tries: one more from there, and he turned round in the air and fell)
		}
		if (back)
		{
			going = NPC_TryJump_Pos(point, 0, 0);
		}
		else if (info->aiFlags & NPCAI_BLOCKED && !NPC_IsAt(self, info->blockedDest))
		{
			going = NPC_TryJump_Pos(info->blockedDest, 0, 0); // (the point of the net he could not get to)
		}
		else
		{
			going = NPC_TryJump_Gent(goal, 0, 0);
		}
		if (going)
		{
			info->aiFlags |= NPCAI_JUMP; // (nobody steers him in the air: NPC_MoveToGoal)
			if (info->jumpTime)
			{
				info->blockedJumps++;
				self->client->ps.groundEntityNum = ENTITYNUM_NONE; // (NPC_Jumping takes the ground for the landing)
			}
		}
		return going;
	}
#endif

	void G_UcmdMoveForDir(const gentity_t * self, usercmd_t * cmd, vec3_t dir)
	{
		vec3_t forward = { 0 }, right = { 0 };

		AngleVectors(self->SHR_currentAngles, forward, right, NULL);

		dir[2] = 0;
		VectorNormalize(dir);
		//NPCs cheat and store this directly because converting movement into a ucmd loses precision
		VectorCopy(dir, self->client->ps.moveDir);

		float fDot = DotProduct(forward, dir) * 127.0f;
		float rDot = DotProduct(right, dir) * 127.0f;
		//Must clamp this because DotProduct is not guaranteed to return a number within -1 to 1, and that would be bad when we're shoving this into a signed byte
		if (fDot > 127.0f)
		{
			fDot = 127.0f;
		}
		if (fDot < -127.0f)
		{
			fDot = -127.0f;
		}
		if (rDot > 127.0f)
		{
			rDot = 127.0f;
		}
		if (rDot < -127.0f)
		{
			rDot = -127.0f;
		}
		cmd->forwardmove = floor(fDot);
		cmd->rightmove = floor(rDot);
	}

	/*
	-------------------------
	NPC_MoveToGoal

	  Now assumes goal is goalEntity, was no reason for it to be otherwise
	-------------------------
	*/
#ifdef SP_GAME
	qboolean NPC_MoveToGoal(qboolean tryStraight) //FIXME: tryStraight not even used!  Stop passing it
	{
#if	AI_TIMERS
		int	startTime = GetTime(0);
#endif//	AI_TIMERS
		// BOTH_PAIN19 is not next to BOTH_PAIN1..18 in anims.h (it was added much later), so "<= BOTH_PAIN19" took in
		// ~1900 anims (stands, walks, runs...) and any NPC with a legs timer left never moved (the bespin_streets R5)
		const int legs_anim = NPC->client->ps.legsAnim;
		if (PM_InKnockDown(&NPC->client->ps) || ((legs_anim >= BOTH_PAIN1 && legs_anim <= BOTH_PAIN18 || legs_anim == BOTH_PAIN19)
			&& NPC->client->ps.legsAnimTimer > 0))
		{
			//If taking full body pain, don't move
			return qtrue;
		}

		if (NPC->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			//If in an emplaced gun, never try to navigate!
			return qtrue;
		}

		if (NPC->s.eFlags & EF_HELD_BY_RANCOR)
		{
			//If in a rancor's hand, never try to navigate!
			return qtrue;
		}
		if (NPC->s.eFlags & EF_HELD_BY_WAMPA)
		{
			//If in a wampa's hand, never try to navigate!
			return qtrue;
		}
		if (NPC->s.eFlags & EF_HELD_BY_SAND_CREATURE)
		{
			//If in a worm's mouth, never try to navigate!
			return qtrue;
		}

		if (NPC->watertype & CONTENTS_LADDER)
		{
			//Do we still want to do this?
			vec3_t dir = {};
			VectorSubtract(NPCInfo->goalEntity->currentOrigin, NPC->currentOrigin, dir);
			VectorNormalize(dir);
			NPC_LadderMove(dir);
		}

		bool moveSuccess = false;
		STEER::Activate(NPC);
		{
			// Attempt To Steer Directly To Our Goal
			//---------------------------------------
			// (to a player on a map without waypoints: along the trail he left, NPC_trail.c)
			const int trail_way = NPC_TrailSteer(NPC, NPCInfo->goalEntity, NPCInfo->goalRadius);

			moveSuccess = trail_way > 0 || trail_way == 0 && STEER::GoTo(NPC, NPCInfo->goalEntity, NPCInfo->goalRadius);

			// Perhaps Not Close Enough?  Try To Use The Navigation Grid
			//-----------------------------------------------------------
			if (!moveSuccess && trail_way == 0)
			{
				moveSuccess = NAV::GoTo(NPC, NPCInfo->goalEntity);
				if (!moveSuccess)
				{
					STEER::Stop(NPC);
				}
			}
		}
		STEER::DeActivate(NPC, &ucmd);

#if	AI_TIMERS
		navTime += GetTime(startTime);
#endif//	AI_TIMERS
		return static_cast<qboolean>(moveSuccess);
	}
#else
#define NAV_TURNED_BACK	500 // he turned back on his way over the net: not again for so long
#define NAV_ON_HIS_WAY	250 // he was on his way over the net at his last decision

	// the way over the net that he took last
	typedef struct netDir_s
	{
		vec3_t dir;
		int time;
	} netDir_t;

	static netDir_t netdirs[MAX_GENTITIES];

	/*
	From the direction that MP's nav has found on it is SP's steering (NPC_steer.c): within a step or two he goes there at the full
	speed of his file, whichever way he looks, and turns meanwhile. He slows down only before the goal itself, within four times
	its radius, and stops at the radius.
	*/
	static void NPC_SteerToGoal(const vec3_t dir)
	{
		gentity_t* npc = NPCS.NPC;
		vec3_t ahead = { 0 };
		navInfo_t way = { 0 };

		NAV_GetLastMove(&way);
		VectorCopy(dir, ahead);

		STEER_Activate(npc);
		if (netway != NETWAY_NONE)
		{
			// SP's navigator (NPC_NetWay)
			const gentity_t* goal = NPCS.NPCInfo->goalEntity;
			const float radius = (float)(NPCS.NPCInfo->goalRadius & ~NAVGOAL_USE_RADIUS);

			if (netway == NETWAY_BLOCKED)
			{
				STEER_Blocked(npc, goal->r.currentOrigin);
				STEER_Stop(npc);
			}
			else if (netway == NETWAY_STRAIGHT && STEER_Reached(npc, goal->r.currentOrigin, radius))
			{
				STEER_Stop(npc);
			}
			else if (netway == NETWAY_TRAIL)
			{
				STEER_Seek(npc, netway_point, 0.0f, 1.0f, 0.0f); // (as SP's NPC_TrailSteer)
			}
			else
			{
				if (netway == NETWAY_STRAIGHT)
				{
					STEER_Persue(npc, goal, radius * 4.0f);
				}
				else
				{
					STEER_Seek(npc, netway_point, netway_slowing, 1.0f, 0.0f);
				}
				STEER_AvoidCollisions(npc, npc->client->leader);
			}
			STEER_DeActivate(npc, &NPCS.ucmd);
			return;
		}
		if (way.flags & NIF_MACRO_NAV)
		{
			netDir_t* last = &netdirs[npc->s.number];
			const int since = level.time - last->time;

			if (since >= 0 && since <= NAV_ON_HIS_WAY && DotProduct(last->dir, dir) < -0.5f)
			{
				// at a waypoint the way over the net can change there and back from one decision to the next: he ran to and fro
				if (!TIMER_Done(npc, "navTurnedBack"))
				{
					VectorCopy(last->dir, ahead);
				}
				else
				{
					TIMER_Set(npc, "navTurnedBack", NAV_TURNED_BACK);
				}
			}
			VectorCopy(ahead, last->dir);
			last->time = level.time;
		}
		// (2026-12-25) a waypoint_navgoal with a radius of its own has a flag in it: with that, everyone within 16384 units was
		// there already and never took a step (doom_comm's Kyle in the intro, he looked to yaw 0 and the scene waited for good)
		if (way.flags & NIF_MACRO_NAV || way.flags & NIF_COLLISION && way.blocker != NPCS.NPCInfo->goalEntity
			|| !STEER_GoToEnt(npc, NPCS.NPCInfo->goalEntity, (float)(NPCS.NPCInfo->goalRadius & ~NAVGOAL_USE_RADIUS), qtrue))
		{
			// over the net, around somebody, or far: along the direction
			VectorMA(npc->r.currentOrigin, 64.0f, ahead, ahead);
			STEER_Seek(npc, ahead, 0.0f, 1.0f, 0.0f);
		}
		STEER_DeActivate(npc, &NPCS.ucmd);
	}

	qboolean NPC_MoveToGoal(qboolean tryStraight) //FIXME: tryStraight not even used!  Stop passing it
	{
		vec3_t dir = { 0.0f, 0.0f, 0.0f }; // SJE: not every path of the move-direction call sets it

#if	AI_TIMERS
		int	startTime = GetTime(0);
#endif//	AI_TIMERS
		const int legs_anim = NPCS.NPC->client->ps.legsAnim;
		if (PM_InKnockDown(&NPCS.NPC->client->ps) || (legs_anim >= BOTH_PAIN1 && legs_anim <= BOTH_PAIN18 || legs_anim == BOTH_PAIN19)
			&& NPCS.NPC->client->ps.legsTimer > 0)
		{
			//If taking full body pain, don't move
			return qtrue;
		}

		if (level.gametype == GT_SINGLE_PLAYER)
		{
			// missions: on a jump link (NPC_JumpRoute_Direction) nobody steers him in the air, as in SP (STEER::DeActivate)
			if (NPCS.NPCInfo->aiFlags & NPCAI_JUMP && NPC_Jumping())
			{
				return qtrue;
			}
			NPCS.NPCInfo->aiFlags &= ~NPCAI_JUMP;
		}

		//Get our movement direction
		const qboolean moving = NPC_GetMoveDirectionAltRoute(dir, tryStraight);
		if (NPC_BlockedJump(!moving))
		{
			return qtrue;
		}
		if (!moving)
		{
			if (netway == NETWAY_BLOCKED && !STEER_Active(NPCS.NPC))
			{
				NPC_SteerToGoal(dir);
			}
			return qfalse;
		}

		if (NPCS.NPCInfo->aiFlags & NPCAI_JUMP)
		{
			// he has just taken off for the other end of a jump link, or backs up for it
			return qtrue;
		}

		if (STEER_Active(NPCS.NPC))
		{
			//he is being steered already and asks for the direction only (NAV_GoToPos)
			vectoangles(dir, NPCS.NPCInfo->lastPathAngles);
		}
		else if (NPCS.NPC->watertype & CONTENTS_LADDER)
		{
			//up or down (NPC_LadderMove), and on towards the goal
			VectorSubtract(NPCS.NPCInfo->goalEntity->r.currentOrigin, NPCS.NPC->r.currentOrigin, dir);
			vectoangles(dir, NPCS.NPCInfo->lastPathAngles);
			NPCS.NPCInfo->desiredPitch = 0.0f;
			NPCS.NPCInfo->desiredYaw = AngleNormalize360(NPCS.NPCInfo->lastPathAngles[YAW]);
			NPCS.NPC->client->ps.speed = NPCS.ucmd.buttons & BUTTON_WALKING ? NPCS.NPCInfo->stats.walkSpeed : NPCS.NPCInfo->stats.runSpeed;
			NPCS.ucmd.forwardmove = 127;
		}
		else
		{
			NPC_SteerToGoal(dir);
		}

#if	AI_TIMERS
		navTime += GetTime(startTime);
#endif//	AI_TIMERS
		return qtrue;
	}
#endif

	/*
	-------------------------
	void NPC_SlideMoveToGoal( void )

	  Now assumes goal is goalEntity, if want to use tempGoal, you set that before calling the func
	-------------------------
	*/
	qboolean NPC_SlideMoveToGoal(void)
	{
		const float saveYaw = SHR_NPC->client->ps.viewangles[YAW];

		SHR_NPCInfo->combatMove = qtrue;

		const qboolean ret = NPC_MoveToGoal(qtrue);

		SHR_NPCInfo->desiredYaw = saveYaw;

		return ret;
	}

	/*
	-------------------------
	NPC_ApplyRoff
	-------------------------
	*/
	void NPC_ApplyRoff(void)
	{
#ifdef SP_GAME
		PlayerStateToEntityState(&NPC->client->ps, &NPC->s);
		VectorCopy(NPC->currentOrigin, NPC->lastOrigin);
#else
		G_NPCLoopSound(NPCS.NPC);
		BG_PlayerStateToEntityState(&NPCS.NPC->client->ps, &NPCS.NPC->s, qfalse);
		// that call marks the entity as a player's (MP only; SP's has no entity type to set). ClientThink_real puts the
		// type back after it, this did not: an NPC that follows a ROFF went to the clients as a player with its entity
		// number as client number, and every client dropped with "Bad clientNum on player entity" (cairn_dock1: the
		// interrogator droid of the prison cutscene).
		NPCS.NPC->s.eType = ET_NPC;
#endif

		// use the precise origin for linking
		SHR_LinkEntity(SHR_NPC);
	}

	qboolean NPC_IsJetpacking(const gentity_t * self)
	{
#ifdef SP_GAME
		if (self->s.eFlags & EF_JETPACK_ACTIVE)
		{
#else
		if (self->s.eFlags & EF_JETPACK_ACTIVE || self->s.eFlags & EF_JETPACK_FLAMING || self->s.eFlags & EF3_JETPACK_HOVER)
		{
#endif
			return qtrue;
		}

		return qfalse;
		}

	qboolean npc_check_fall_position_ok(const gentity_t * npc, vec3_t position)
	{
		trace_t tr;
		vec3_t test_pos = { 0 }, down_pos = SHR_ZERO;
		vec3_t mins = { 0 }, maxs = { 0 };

		if (NPC_IsJetpacking(npc))
		{
			return qtrue;
		}

		VectorSet(mins, -8, -8, -1);
		VectorSet(maxs, 8, 8, 1);

		VectorCopy(position, test_pos);
		VectorCopy(position, down_pos);

		down_pos[2] -= 96.0;

		if (npc->s.groundEntityNum < ENTITYNUM_MAX_NORMAL)
			down_pos[2] -= 192.0;

		test_pos[2] += 48.0;

		SHR_Trace(&tr, test_pos, mins, maxs, down_pos, npc->s.number, MASK_PLAYERSOLID);

		if (tr.entityNum != ENTITYNUM_NONE)
		{
			return qtrue;
		}
		if (tr.fraction == 1.0f)
		{
			return qfalse;
		}

		return qtrue;
	}

#ifdef SP_GAME
	/*
	-------------------------
	NPC_ObstacleClimb

	Obstacle climb (DH 2026-11-12, g_obstacleClimb 1): an NPC who is trying to get somewhere but has stood pressed against
	something for OC_STUCK_TIME looks at what is in his way:
	- a ledge he can get onto (a plain hop up to OC_HOP_HEIGHT, higher with force jump, by his force jump level) he jumps
	  straight up beside it and, once his feet are over the top, on over the edge (straight up first, so he never touches
	  the wall on the way up and the wall grab / rebound never starts);
	- a higher one he jumps up to, grabs its edge and pulls himself up (g_npcLedgeGrab 1);
	- a wall too high, a ledge with no room or no floor on top, or a class that can't jump (droids, beasts, ATST...,
	  SCF_NO_ACROBATICS): he steps round it to the side that is open, or backs off a little for the steering to try again.
	People in the way are left to the normal avoidance, he only climbs toward where he is going (not a sideways strafe in a
	fight), and never in a cutscene, in the air, swimming, on a ladder, flying or while busy with a knockdown or roll.
	Called once a think, just before the ucmd goes to ClientThink.
	-------------------------
	*/
	cvar_t* g_obstacleClimb;

	constexpr float OC_STEP = 18.0f; // pmove step height: anything lower he walks up
	constexpr float OC_STUCK_SPEED = 60.0f; // a moving NPC slower than this is pressed against something
	constexpr int OC_STUCK_TIME = 600; // ms pressed against it before he does something about it
	constexpr float OC_HOP_HEIGHT = 46.0f; // highest ledge a plain jump gets onto (31 up + a step)
	constexpr float OC_PROBE_DIST = 24.0f; // how far ahead he looks for what blocks him
	constexpr float OC_PUSH_SPEED = 200.0f; // speed over the edge once his feet are above it
	constexpr int OC_CLIMB_TIMEOUT = 1800;

	enum
	{
		OC_NONE,
		OC_CLIMB,
		OC_LEDGE, // up to a ledge with his hands (g_npcLedgeGrab)
		OC_SIDESTEP,
		OC_BACKOFF
	};

	enum
	{
		OC_PROBE_CLEAR,
		// nothing solid ahead
		OC_PROBE_PERSON,
		// someone in the way
		OC_PROBE_WALL,
		// something he can't get onto
		OC_PROBE_LEDGE // a ledge he can get onto
	};

	struct obstacleClimb_t
	{
#else
	/*
	-------------------------
	NPC_ObstacleClimb

	Obstacle climb (DH 2026-11-12, g_obstacleClimb 1): an NPC who is trying to get somewhere but has stood pressed against
	something for OC_STUCK_TIME looks at what is in his way:
	- a ledge he can get onto (a plain hop up to OC_HOP_HEIGHT, higher with force jump, by his force jump level) he jumps
	  straight up beside it and, once his feet are over the top, on over the edge (straight up first, so he never touches
	  the wall on the way up and the wall grab / rebound never starts);
	- a higher one he jumps up to, grabs its edge and pulls himself up (g_npcLedgeGrab 1);
	- a wall too high, a ledge with no room or no floor on top, or a class that can't jump (droids, beasts, ATST...,
	  SCF_NO_ACROBATICS): he steps round it to the side that is open, or backs off a little for the steering to try again.
	People in the way are left to the normal avoidance, he only climbs toward where he is going (not a sideways strafe in a
	fight), and never in the air, swimming, on a ladder, flying or while busy with a knockdown or roll.
	Called once a think, just before the NPCS.ucmd goes to ClientThink.
	-------------------------
	*/

#define OC_STEP 18.0f // pmove step height: anything lower he walks up
#define OC_STUCK_SPEED 60.0f // a moving NPC slower than this is pressed against something
#define OC_STUCK_TIME 600 // ms pressed against it before he does something about it
#define OC_HOP_HEIGHT 46.0f // highest ledge a plain jump gets onto (31 up + a step)
#define OC_PROBE_DIST 24.0f // how far ahead he looks for what blocks him
#define OC_PUSH_SPEED 200.0f // speed over the edge once his feet are above it
#define OC_CLIMB_TIMEOUT 1800

	enum
	{
		OC_NONE,
		OC_CLIMB,
		OC_LEDGE, // up to a ledge with his hands (g_npcLedgeGrab)
		OC_SIDESTEP,
		OC_BACKOFF
	};

	// OC_PROBE_* results: g_local.h

	typedef struct
	{
#endif
		int lastSeen;
		int stuckSince;
		int mode;
		int modeStart;
		int modeEnd;
		int nextTry;
		int ledgeFails; // the same for his hands on a ledge
		int climbFails; // climbs in a row that didn't get him up
		int roundTries; // side steps / back offs in a row
		int lastEnd;
		vec3_t dir;
		float topZ;
		float hands; // his hands on the edge, over his feet
		qboolean pushed;
#ifdef SP_GAME
	};
#else
	} obstacleClimb_t;
#endif

	static obstacleClimb_t oc_state[MAX_GENTITIES];

	static qboolean OC_ClassCanJump(const gentity_t * ent)
	{
#ifndef SP_GAME
		if (BG_AnimSetCantJump(ent->localAnimIndex))
		{
			return qfalse; // no jump anim on this skeleton (as pmove)
		}
#endif
		switch (ent->client->NPC_class)
		{
		case CLASS_ATST:
		case CLASS_FISH:
		case CLASS_FLIER2:
		case CLASS_GLIDER:
		case CLASS_GONK:
		case CLASS_RANCOR:
		case CLASS_SAND_CREATURE:
		case CLASS_INTERROGATOR:
		case CLASS_LIZARD:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_GALAKMECH:
		case CLASS_MINEMONSTER:
		case CLASS_MOUSE:
		case CLASS_MURJJ:
		case CLASS_PROBE:
		case CLASS_PROTOCOL:
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_REMOTE:
		case CLASS_SEEKER:
		case CLASS_SENTRY:
		case CLASS_SWAMP:
		case CLASS_VEHICLE:
		case CLASS_SBD:
		case CLASS_BATTLEDROID:
		case CLASS_DROIDEKA:
		case CLASS_OBJECT:
		case CLASS_PROJECTION:
			return qfalse;
		default:
			return qtrue;
		}
	}

	// highest ledge (feet to top) he can get onto
	static float OC_MaxClimb(const gentity_t * ent)
	{
		if (!OC_ClassCanJump(ent) || !ent->NPC || (ent->NPC->scriptFlags & SCF_NO_ACROBATICS) != 0)
		{
			return 0.0f;
		}
		if ((ent->client->ps.SHR_forcePowersKnown & (1 << FP_LEVITATION)) == 0)
		{
			return OC_HOP_HEIGHT;
		}
		// force jump heights (96 / 192 / 384) + a step, less a margin
		const int level = ent->client->ps.SHR_forcePowerLevel[FP_LEVITATION];
		if (level >= 3)
		{
			return 392.0f;
		}
		if (level == 2)
		{
			return 200.0f;
		}
		if (level == 1)
		{
			return 104.0f;
		}
		return OC_HOP_HEIGHT;
	}

#ifdef SP_GAME
#define OC_NPC	NPC
#define OC_UCMD	ucmd
#else
#define OC_NPC	NPCS.NPC
#define OC_UCMD	NPCS.ucmd
#endif

	// NPCs and the ledge grab (2026-12-25, g_npcLedgeGrab 1): what is too high for a hop he climbs as a player does. He jumps
	// up to it - no higher than his hands need - holds on to the edge and pulls himself up (bg_pmove.c PM_CheckGrabModern,
	// PM_CheckMantle). The higher his force jump, the higher the ledge he gets to.
#define OC_JUMP_HEIGHT		30.0f	// how high his feet come with a plain jump
#define OC_HANDS_HEIGHT		76.0f	// his hands on the edge are this high over his feet
#define OC_LEDGE_TIMEOUT	8000	// (the long climb without a wall under the ledge takes about 5 s)

	static qboolean OC_LedgeGrabOn(void)
	{
		static qboolean registered = qfalse;
#ifdef SP_GAME
		static cvar_t* g_npcLedgeGrab = NULL;
		extern cvar_t* g_AllowLedgeGrab;
		extern cvar_t* g_ledgeGrabModern;

		if (!registered)
		{
			g_npcLedgeGrab = gi.cvar("g_npcLedgeGrab", "1", CVAR_ARCHIVE);
			registered = qtrue;
		}
		return g_npcLedgeGrab && g_npcLedgeGrab->integer && g_AllowLedgeGrab && g_AllowLedgeGrab->integer
			&& g_ledgeGrabModern && g_ledgeGrabModern->integer ? qtrue : qfalse;
#else
		static vmCvar_t g_npcLedgeGrab;

		if (!registered)
		{
			trap->Cvar_Register(&g_npcLedgeGrab, "g_npcLedgeGrab", "1", CVAR_ARCHIVE);
			registered = qtrue;
		}
		else
		{
			trap->Cvar_Update(&g_npcLedgeGrab);
		}
		return g_npcLedgeGrab.integer && g_AllowLedgeGrab.integer && g_ledgeGrabModern.integer ? qtrue : qfalse;
#endif
	}

	// how high over his feet he gets hold of an edge, 0 = he has no hands for that
	static float OC_HandsHeight(const gentity_t * ent)
	{
		float scale = 1.0f;

		if (!OC_LedgeGrabOn() || OC_MaxClimb(ent) <= 0.0f)
		{
			return 0.0f;
		}
#ifdef SP_GAME
		if (!PM_HasAnimation(ent, BOTH_LEDGE_GRAB) || !PM_HasAnimation(ent, BOTH_LEDGE_MERCPULL))
		{
			return 0.0f;
		}
		if (ent->s.modelScale[2] > 0.0f)
		{
			scale = ent->s.modelScale[2];
		}
#else
		if (!BG_HasAnimation(ent->localAnimIndex, BOTH_LEDGE_GRAB) || !BG_HasAnimation(ent->localAnimIndex, BOTH_LEDGE_MERCPULL))
		{
			return 0.0f;
		}
		if (ent->client->ps.iModelScale > 0)
		{
			scale = (float)ent->client->ps.iModelScale / 100.0f;
		}
#endif
		return OC_HANDS_HEIGHT * scale;
	}

	// highest ledge (feet to top) he can get his hands on
	static float OC_MaxLedge(const gentity_t * ent)
	{
		const float hands = OC_HandsHeight(ent);
		const float jump = OC_MaxClimb(ent);

		if (hands <= 0.0f)
		{
			return jump;
		}
		// (his force jump, less the step that OC_MaxClimb has in it)
		return hands + (jump > OC_HOP_HEIGHT ? jump - 12.0f : OC_JUMP_HEIGHT) - 4.0f;
	}

	// for NPC_trail.c: the highest wall he gets onto
	float NPC_MaxClimb(const gentity_t * ent)
	{
		const float jump = OC_MaxClimb(ent);
		const float ledge = OC_MaxLedge(ent);

#ifdef SP_GAME
		if (!g_obstacleClimb || !g_obstacleClimb->integer)
#else
		if (!g_obstacleClimb.integer)
#endif
		{
			return 0.0f;
		}
		return jump > ledge ? jump : ledge;
	}

	// for bg_pmove.c: he is on his way up to a ledge, or hangs on it
	qboolean NPC_LedgeClimbing(const int entNum)
	{
		return entNum >= 0 && entNum < MAX_GENTITIES && oc_state[entNum].mode == OC_LEDGE
			&& level.time >= oc_state[entNum].modeStart && level.time - oc_state[entNum].modeStart <= OC_LEDGE_TIMEOUT
			? qtrue : qfalse;
	}

	static void OC_Trace(trace_t * tr, const gentity_t * ent, const vec3_t start, const vec3_t mins, const vec3_t maxs,
		const vec3_t end, const int mask)
	{
		SHR_Trace(tr, start, mins, maxs, end, ent->s.number, mask);
	}

	// is there ground within dist below pos (so a side step or back off doesn't walk him off a cliff)?
#ifdef SP_GAME
	static qboolean OC_GroundBelow(const gentity_t * ent, const vec3_t pos, const float dist)
	{
#else
	qboolean OC_GroundBelow(const gentity_t * ent, const vec3_t pos, const float dist)
	{
#endif
		trace_t tr;
		vec3_t end = { 0 };
		VectorCopy(pos, end);
		end[2] -= dist;
		OC_Trace(&tr, ent, pos, ent->SHR_mins, ent->SHR_maxs, end, ent->clipmask | CONTENTS_BOTCLIP);
		return !tr.startsolid && !tr.allsolid && tr.fraction < 1.0f ? qtrue : qfalse;
	}

	// what blocks him in dir; for a ledge he can get onto (no higher than max_climb) *top_z is its top (feet height)
#ifdef SP_GAME
	static int OC_Probe(const gentity_t * ent, const vec3_t dir, const float max_climb, float* top_z)
	{
#else
	int OC_Probe(const gentity_t * ent, const vec3_t dir, const float max_climb, float* top_z)
	{
#endif
		trace_t tr;
		vec3_t mins = { 0 }, start = { 0 }, end = { 0 };
		const float* org = ent->SHR_currentOrigin;
		const int mask = ent->clipmask | CONTENTS_BOTCLIP; // a do-not-enter brush is a wall too
		const float feet = org[2] + ent->SHR_mins[2];

		// something above step height right in front of him?
		VectorCopy(ent->SHR_mins, mins);
		mins[2] += OC_STEP + 1.0f;
		if (mins[2] >= ent->SHR_maxs[2])
		{
			mins[2] = ent->SHR_maxs[2] - 1.0f;
		}
		VectorMA(org, OC_PROBE_DIST, dir, end);
		OC_Trace(&tr, ent, org, mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			return OC_PROBE_CLEAR;
		}
		if (tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD && g_entities[tr.entityNum].client)
		{
			return OC_PROBE_PERSON;
		}
		if (max_climb <= OC_STEP)
		{
			return OC_PROBE_WALL;
		}
		const float wall_dist = tr.fraction * OC_PROBE_DIST;

		// how high can he rise where he stands?
		VectorCopy(org, end);
		end[2] += max_climb + 4.0f;
		OC_Trace(&tr, ent, org, ent->SHR_mins, ent->SHR_maxs, end, mask);
		if (tr.startsolid || tr.allsolid)
		{
			return OC_PROBE_WALL;
		}
		const float rise = tr.endpos[2] - org[2];

		// lowest height from which he can move across onto a floor on top
		for (int h = 32; h <= (int)(rise); h += 24)
		{
			VectorCopy(org, start);
			start[2] += (float)(h);
			VectorMA(start, wall_dist + ent->SHR_maxs[0] + 8.0f, dir, end);
			OC_Trace(&tr, ent, start, ent->SHR_mins, ent->SHR_maxs, end, mask);
			if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
			{
				continue; // the wall goes higher still
			}
			VectorCopy(end, start);
			end[2] = org[2] + OC_STEP;
			OC_Trace(&tr, ent, start, ent->SHR_mins, ent->SHR_maxs, end, mask);
			if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f)
			{
				return OC_PROBE_WALL; // nothing to stand on up there (a rail with a drop behind it), or too steep
			}
			*top_z = tr.endpos[2] + ent->SHR_mins[2];
			const float dz = *top_z - feet;
			return dz > OC_STEP && dz <= max_climb ? OC_PROBE_LEDGE : OC_PROBE_WALL;
		}
		return OC_PROBE_WALL;
	}

	// an open side (left or right of dir, either first) he can step to, without a drop
#ifdef SP_GAME
	static qboolean OC_FindSideStep(const gentity_t * ent, const vec3_t dir, vec3_t out)
	{
#else
	qboolean OC_FindSideStep(const gentity_t * ent, const vec3_t dir, vec3_t out)
	{
#endif
		trace_t tr;
		vec3_t mins = { 0 }, side = { 0 }, end = { 0 }, start = { 0 };
		const float* org = ent->SHR_currentOrigin;
		const int mask = ent->clipmask | CONTENTS_BOTCLIP;
		const float first = Q_irand(0, 1) ? 1.0f : -1.0f;

		VectorCopy(ent->SHR_mins, mins);
		mins[2] += OC_STEP + 1.0f;
		if (mins[2] >= ent->SHR_maxs[2])
		{
			mins[2] = ent->SHR_maxs[2] - 1.0f;
		}
		for (int i = 0; i < 2; i++)
		{
			const float s = i ? -first : first;
			VectorSet(side, -dir[1] * s, dir[0] * s, 0.0f);
			VectorMA(org, 64.0f, side, end);
			OC_Trace(&tr, ent, org, mins, ent->SHR_maxs, end, mask);
			if (tr.startsolid || tr.allsolid || tr.fraction < 0.5f)
			{
				continue;
			}
			VectorCopy(tr.endpos, start);
			if (!OC_GroundBelow(ent, start, 48.0f))
			{
				continue;
			}
			VectorMA(start, 48.0f, dir, end);
			OC_Trace(&tr, ent, start, mins, ent->SHR_maxs, end, mask);
			if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
			{
				continue;
			}
			VectorCopy(side, out);
			return qtrue;
		}
		return qfalse;
	}

	static void OC_EndMode(obstacleClimb_t * oc)
	{
		oc->mode = OC_NONE;
		oc->stuckSince = 0;
		oc->lastEnd = level.time;
		oc->nextTry = level.time + 300;
	}

	// which way he is trying to go (flat); qfalse if he isn't trying to go anywhere
	static qboolean OC_WantDir(vec3_t out)
	{
		const playerState_t* ps = &SHR_NPC->client->ps;

		if (ps->speed > 0.0f && (SHR_ucmd.forwardmove || SHR_ucmd.rightmove)
			&& (ps->moveDir[0] != 0.0f || ps->moveDir[1] != 0.0f))
		{
			VectorSet(out, ps->moveDir[0], ps->moveDir[1], 0.0f);
		}
		else if (SHR_ucmd.forwardmove || SHR_ucmd.rightmove)
		{
			vec3_t forward = { 0 }, right = { 0 };
			AngleVectors(SHR_NPC->SHR_currentAngles, forward, right, NULL);
			VectorScale(forward, SHR_ucmd.forwardmove, out);
			VectorMA(out, SHR_ucmd.rightmove, right, out);
			out[2] = 0.0f;
		}
#ifdef SP_GAME
		else if (NPCInfo->aiFlags & NPCAI_BLOCKED && NPCInfo->blockedDebounceTime
			&& level.time - NPCInfo->blockedDebounceTime > OC_STUCK_TIME)
		{
			VectorSubtract(NPCInfo->blockedTargetPosition, NPC->currentOrigin, out); // the steering gave up against it
			out[2] = 0.0f;
		}
#endif
		else
		{
			return qfalse;
		}
		return VectorNormalize(out) > 0.1f ? qtrue : qfalse;
	}

	void NPC_ObstacleClimb(void)
	{
		if (!SHR_CVAR_SET(g_obstacleClimb) || !SHR_CVAR(g_obstacleClimb).integer || !SHR_NPC || !SHR_NPC->client || !SHR_NPCInfo)
		{
			return;
		}
		obstacleClimb_t* oc = &oc_state[SHR_NPC->s.number];
		if (!oc->lastSeen || level.time < oc->lastSeen || level.time - oc->lastSeen > 1000)
		{
			memset(oc, 0, sizeof(*oc)); // new NPC in this slot, or a new level / load
		}
		oc->lastSeen = level.time;

		playerState_t* ps = &SHR_NPC->client->ps;
		const qboolean on_ground = ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;

#ifdef SP_GAME
		if (in_camera || NPC->health <= 0 || ps->pm_type != PM_NORMAL
			|| NPC->waterlevel >= 2 || NPC->watertype & CONTENTS_LADDER
			|| NPC->client->moveType == MT_FLYSWIM || NPCInfo->scriptFlags & SCF_NAV_CAN_FLY || NPC_IsJetpacking(NPC)
			|| NPC->s.m_iVehicleNum || NPC->s.eFlags & (EF_LOCKED_TO_WEAPON | EF_HELD_BY_RANCOR | EF_HELD_BY_WAMPA |
				EF_HELD_BY_SAND_CREATURE)
			|| PM_InKnockDown(ps) || PM_InRoll(ps)
			|| NPCInfo->jumpTime || NPCInfo->jumpBackupTime > level.time) // his own jump code is busy
		{
#else
		if (NPCS.NPC->health <= 0 || ps->pm_type != PM_NORMAL
			|| NPCS.NPC->waterlevel >= 2 || NPCS.NPC->watertype & CONTENTS_LADDER
			|| ps->eFlags2 & (EF2_FLYING | EF2_HELD_BY_MONSTER) || NPCS.NPCInfo->scriptFlags & SCF_NAV_CAN_FLY
			|| NPC_IsJetpacking(NPCS.NPC) || NPCS.NPC->s.m_iVehicleNum || ps->emplacedIndex
			|| PM_InKnockDown(ps) || BG_InRoll(ps, ps->legsAnim)
			|| NPCS.NPCInfo->jumpTime || NPCS.NPCInfo->jumpBackupTime > level.time) // his own jump code is busy
		{
#endif
			oc->mode = OC_NONE;
			oc->stuckSince = 0;
			return;
		}

		const float feet = SHR_NPC->SHR_currentOrigin[2] + SHR_NPC->SHR_mins[2];

		switch (oc->mode)
		{
		case OC_LEDGE:
		{
			const qboolean holds = ps->pm_flags & PMF_STUCK_TO_WALL && PM_InLedgeMove(ps->legsAnim) ? qtrue : qfalse;
			const float to_top = oc->topZ - feet;
			vec3_t dir = { 0 };

			if (level.time - oc->modeStart > OC_LEDGE_TIMEOUT || !holds && on_ground && level.time - oc->modeStart > 250)
			{
				oc->ledgeFails = to_top > 4.0f ? oc->ledgeFails + 1 : 0;
				OC_EndMode(oc);
				return;
			}
			OC_UCMD.buttons = 0; // (a kick, a dash or a force power lets go of the ledge)
			OC_UCMD.rightmove = 0;
			OC_UCMD.upmove = 0;
			if (!holds && (to_top > oc->hands * 1.2f || to_top < oc->hands * 0.85f && ps->velocity[2] > 40.0f))
			{
				// the edge is out of his reach: straight up beside the wall
				OC_UCMD.forwardmove = 0;
				VectorClear(ps->moveDir);
				ps->velocity[0] = 0.0f;
				ps->velocity[1] = 0.0f;
			}
			else
			{
				// to the edge, and up
				VectorCopy(oc->dir, dir);
				G_UcmdMoveForDir(OC_NPC, &OC_UCMD, dir);
				OC_UCMD.forwardmove = 127;
				OC_UCMD.rightmove = 0;
				OC_UCMD.upmove = 0;
			}
			if (!holds)
			{
				OC_NPC->NPC->desiredYaw = AngleNormalize360(vectoyaw(oc->dir));
				OC_UCMD.angles[YAW] = ANGLE2SHORT(OC_NPC->NPC->desiredYaw) - ps->delta_angles[YAW];
			}
		}
		return;

		case OC_CLIMB:
			if (level.time - oc->modeStart > OC_CLIMB_TIMEOUT || (on_ground && level.time - oc->modeStart > 250))
			{
				oc->climbFails = feet < oc->topZ - 4.0f ? oc->climbFails + 1 : 0; // up there, or back down where he started
				OC_EndMode(oc);
				return;
			}
			if (!oc->pushed)
			{
				if (feet >= oc->topZ + 1.0f)
				{
					// feet over the top: on over the edge
					ps->velocity[0] = oc->dir[0] * OC_PUSH_SPEED;
					ps->velocity[1] = oc->dir[1] * OC_PUSH_SPEED;
					oc->pushed = qtrue;
				}
				else
				{
					// still rising: straight up, no steering into the wall
					SHR_ucmd.forwardmove = 0;
					SHR_ucmd.rightmove = 0;
					SHR_ucmd.upmove = 0;
					VectorClear(ps->moveDir);
					ps->velocity[0] = 0.0f;
					ps->velocity[1] = 0.0f;
					return;
				}
			}
			{
				vec3_t dir = { 0 };
				VectorCopy(oc->dir, dir);
				G_UcmdMoveForDir(SHR_NPC, &SHR_ucmd, dir);
				SHR_ucmd.upmove = 0;
			}
			return;

		case OC_SIDESTEP:
		case OC_BACKOFF:
			if (level.time >= oc->modeEnd)
			{
				OC_EndMode(oc);
				return;
			}
			{
				vec3_t dir = { 0 };
				VectorCopy(oc->dir, dir);
				G_UcmdMoveForDir(SHR_NPC, &SHR_ucmd, dir);
				SHR_ucmd.upmove = 0;
				if (ps->speed < (float)(SHR_NPCInfo->stats.walkSpeed))
				{
					ps->speed = (float)(SHR_NPCInfo->stats.walkSpeed);
				}
			}
			return;

		default:
			break;
		}

		// pressed against something?
		vec3_t want = { 0 };
		const float hspeed = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);
		if (!on_ground || hspeed >= OC_STUCK_SPEED || !OC_WantDir(want))
		{
			oc->stuckSince = 0;
			if (level.time - oc->lastEnd > 4000)
			{
				oc->climbFails = 0; // he has been moving freely a while
				oc->ledgeFails = 0;
				oc->roundTries = 0;
			}
			return;
		}
		if (!oc->stuckSince)
		{
			oc->stuckSince = level.time;
		}
		// (the player went up here, NPC_trail.c: no need to find out first)
		const qboolean trail_climb = NPC_TrailClimbing(OC_NPC);
		if (level.time - oc->stuckSince < (trail_climb ? OC_STUCK_TIME / 6 : OC_STUCK_TIME) || level.time < oc->nextTry)
		{
			return;
		}
		oc->stuckSince = 0;
		oc->nextTry = level.time + 500;

		// climb only toward where he is going, and not after two climbs that didn't get him up
		const float hands = oc->ledgeFails < 2 ? OC_HandsHeight(OC_NPC) : 0.0f;
		float max_climb = oc->climbFails < 2 ? OC_MaxClimb(SHR_NPC) : 0.0f;
		if (max_climb > 0.0f && hands > 0.0f)
		{
			max_climb = OC_MaxLedge(SHR_NPC);
		}
		if (max_climb > 0.0f && !trail_climb && SHR_NPCInfo->goalEntity && SHR_NPCInfo->goalEntity != SHR_NPC)
		{
			vec3_t to_goal = { 0 };
			VectorSubtract(SHR_NPCInfo->goalEntity->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, to_goal);
			to_goal[2] = 0.0f;
			if (VectorNormalize(to_goal) > 1.0f && DotProduct(to_goal, want) < 0.3f)
			{
				max_climb = 0.0f;
			}
		}

		float top_z = 0.0f;
		const int probe = OC_Probe(SHR_NPC, want, max_climb, &top_z);
		if (probe == OC_PROBE_CLEAR || probe == OC_PROBE_PERSON)
		{
			return;
		}
		if (probe == OC_PROBE_LEDGE && ps->gravity > 0 && hands > 0.0f && top_z - feet > OC_HOP_HEIGHT)
		{
			// up until his hands are at the edge
			const float needs = top_z - feet - hands + 2.0f;
			const float apex = needs > OC_JUMP_HEIGHT - 4.0f ? needs : OC_JUMP_HEIGHT - 4.0f;

			VectorSet(ps->velocity, 0.0f, 0.0f, sqrtf(2.0f * (float)ps->gravity * apex));
			ps->SHR_forceJumpZStart = OC_NPC->SHR_currentOrigin[2];
			ps->pm_flags |= PMF_JUMPING;
			if (apex > OC_JUMP_HEIGHT)
			{
				ps->SHR_forcePowersActive |= 1 << FP_LEVITATION;
				NPC_SetAnim(OC_NPC, SETANIM_BOTH, BOTH_FORCEJUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_SoundOnEnt(OC_NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
			}
			else
			{
				NPC_SetAnim(OC_NPC, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_AddEvent(OC_NPC, EV_JUMP, 0);
			}
			OC_UCMD.forwardmove = 0;
			OC_UCMD.rightmove = 0;
			OC_UCMD.upmove = 0;
			VectorClear(ps->moveDir);
			VectorCopy(want, oc->dir);
			oc->topZ = top_z;
			oc->hands = hands;
			oc->mode = OC_LEDGE;
			oc->modeStart = level.time;
			return;
		}
		if (probe == OC_PROBE_LEDGE && ps->gravity > 0)
		{
			// jump straight up, high enough for his feet to clear the top
			const float apex = top_z + 12.0f - feet;
			ps->velocity[0] = 0.0f;
			ps->velocity[1] = 0.0f;
			ps->velocity[2] = sqrtf(2.0f * (float)(ps->gravity) * apex);
			ps->SHR_forceJumpZStart = SHR_NPC->SHR_currentOrigin[2];
			ps->pm_flags |= PMF_JUMPING;
			if (top_z - feet > OC_HOP_HEIGHT)
			{
				ps->SHR_forcePowersActive |= 1 << FP_LEVITATION;
				NPC_JumpAnimation();
				G_SoundOnEnt(SHR_NPC, CHAN_BODY, "sound/weapons/force/jump.wav");
			}
			else
			{
				NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_JUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_AddEvent(SHR_NPC, EV_JUMP, 0);
			}
			SHR_ucmd.forwardmove = 0;
			SHR_ucmd.rightmove = 0;
			SHR_ucmd.upmove = 0;
			VectorClear(ps->moveDir);
			VectorCopy(want, oc->dir);
			oc->topZ = top_z;
			oc->pushed = qfalse;
			oc->mode = OC_CLIMB;
			oc->modeStart = level.time;
			return;
		}

		// can't get over it: round it, or back off for the steering to try again
		vec3_t side = { 0 };
		if (OC_FindSideStep(SHR_NPC, want, side))
		{
			VectorCopy(side, oc->dir);
			oc->mode = OC_SIDESTEP;
			oc->modeStart = level.time;
			oc->modeEnd = level.time + Q_irand(500, 800);
		}
		else
		{
			vec3_t back = { 0 };
			VectorMA(SHR_NPC->SHR_currentOrigin, -32.0f, want, back);
			if (OC_GroundBelow(SHR_NPC, back, 48.0f))
			{
				VectorScale(want, -1.0f, oc->dir);
				oc->mode = OC_BACKOFF;
				oc->modeStart = level.time;
				oc->modeEnd = level.time + 400;
			}
		}
		if (++oc->roundTries >= 5)
		{
			// he keeps ending up against it: leave it to his normal navigation for a while
			oc->nextTry = level.time + 5000;
			oc->roundTries = 0;
			oc->climbFails = 0;
			oc->ledgeFails = 0;
		}
		}