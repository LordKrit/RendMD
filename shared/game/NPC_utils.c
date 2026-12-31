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

// NPC_utils for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/NPC_utils.cpp and codemp/game/NPC_utils.c.

#include "game/g_npcshared.h"

//NPC_utils.cpp

#include "game/b_local.h"
#include "game/Q3_Interface.h"
#ifdef SP_GAME
#include "game/g_navigator.h"
#include "cgame/cg_local.h"
#include "game/g_nav.h"
#include "game/g_vehicles.h"
#include "game/teams.h"
#include "game/bg_public.h"
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>
#include "game/b_public.h"
#include <cmath>
#include "game/bstate.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/weapons.h"
#include <icarus/IcarusInterface.h>
#include <rd-common/mdx_format.h>
#include <qcommon/q_string.h>
#else
#include "ghoul2/G2.h"
#endif

int teamNumbers[TEAM_NUM_TEAMS];
int teamStrength[TEAM_NUM_TEAMS];
int teamCounter[TEAM_NUM_TEAMS];

#ifdef SP_GAME
constexpr auto VALID_ATTACK_CONE = 2.0f;	//Degrees
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length = qfalse);
extern void ViewHeightFix(const gentity_t* ent);
extern void subtract_lean_ofs(const gentity_t* ent, vec3_t point);
#else
#define	VALID_ATTACK_CONE	2.0f	//Degrees
extern qboolean G_GunMuzzlePoint(const gentity_t* ent, vec3_t muzzlePoint); // g_weapon.c
#endif

/*
void CalcEntitySpot ( gentity_t *ent, spot_t spot, vec3_t point )

Added: Uses shootAngles if a NPC has them

*/
void CalcEntitySpot(const gentity_t* ent, const spot_t spot, vec3_t point)
{
	vec3_t forward = { 0 }, up = { 0 }, right = { 0 };
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr = { qfalse };

	if (!ent)
	{
		return;
	}
#ifdef SP_GAME
	ViewHeightFix(ent);
#endif
	switch (spot)
	{
	case SPOT_ORIGIN:
		if (VectorCompare(ent->SHR_currentOrigin, vec3_origin))
		{
			//brush
			VectorSubtract(ent->SHR_absmax, ent->SHR_absmin, point); //size
			VectorMA(ent->SHR_absmin, 0.5, point, point);
		}
		else
		{
			VectorCopy(ent->SHR_currentOrigin, point);
		}
		break;

	case SPOT_CHEST:
	case SPOT_HEAD:
		if (ent->client && VectorLengthSquared(ent->client->renderInfo.eyePoint) && (ent->client->ps.viewEntity <= 0 ||
			ent->client->ps.viewEntity >= ENTITYNUM_WORLD))
		{
			//Actual tag_head eyespot!
			//FIXME: Stasis aliens may have a problem here...
			VectorCopy(ent->client->renderInfo.eyePoint, point);
			if (ent->client->NPC_class == CLASS_ATST)
			{
				//adjust up some
				point[2] += 28; //magic number :)
			}
			if (ent->NPC)
			{
				//always aim from the center of my bbox, so we don't wiggle when we lean forward or backwards
				point[0] = ent->SHR_currentOrigin[0];
				point[1] = ent->SHR_currentOrigin[1];
#ifdef SP_GAME
			}
			else if (!ent->s.number)
			{
				subtract_lean_ofs(ent, point);
#endif
			}
		}
		else
		{
			VectorCopy(ent->SHR_currentOrigin, point);
			if (ent->client)
			{
				point[2] += ent->client->ps.viewheight;
			}
		}
		if (spot == SPOT_CHEST && ent->client)
		{
			if (ent->client->NPC_class != CLASS_ATST)
			{
				//adjust up some
				point[2] -= ent->SHR_maxs[2] * 0.2f;
			}
		}
		break;

	case SPOT_HEAD_LEAN:
		if (ent->client && VectorLengthSquared(ent->client->renderInfo.eyePoint) && (ent->client->ps.viewEntity <= 0 ||
			ent->client->ps.viewEntity >= ENTITYNUM_WORLD))
		{
			//Actual tag_head eyespot!
			//FIXME: Stasis aliens may have a problem here...
			VectorCopy(ent->client->renderInfo.eyePoint, point);
			if (ent->client->NPC_class == CLASS_ATST)
			{
				//adjust up some
				point[2] += 28; //magic number :)
			}
			if (ent->NPC)
			{
				//always aim from the center of my bbox, so we don't wiggle when we lean forward or backwards
				point[0] = ent->SHR_currentOrigin[0];
				point[1] = ent->SHR_currentOrigin[1];
#ifdef SP_GAME
			}
			else if (!ent->s.number)
			{
				subtract_lean_ofs(ent, point);
#endif
			}
			//NOTE: automatically takes leaning into account!
		}
		else
		{
			VectorCopy(ent->SHR_currentOrigin, point);
			if (ent->client)
			{
				point[2] += ent->client->ps.viewheight;
			}
		}
		break;

	case SPOT_LEGS:
		VectorCopy(ent->SHR_currentOrigin, point);
		point[2] += ent->SHR_mins[2] * 0.5;
		break;

	case SPOT_WEAPON:
		if (ent->NPC && !VectorCompare(ent->NPC->shootAngles, vec3_origin) && !VectorCompare(
			ent->NPC->shootAngles, ent->client->ps.viewangles))
		{
			AngleVectors(ent->NPC->shootAngles, forward, right, up);
		}
		else
		{
			AngleVectors(ent->client->ps.viewangles, forward, right, up);
		}
#ifdef SP_GAME
		CalcMuzzlePoint(const_cast<gentity_t*>(ent), forward, point, 0);
		//NOTE: automatically takes leaning into account!
		break;

	case SPOT_GROUND:
		// if entity is on the ground, just use it's absmin
		if (ent->s.groundEntityNum != -1)
		{
#else
		if (!G_GunMuzzlePoint(ent, point)) // (as SP: at his gun)
		{
			CalcMuzzlePoint((gentity_t*)ent, forward, right, point);
		}
		//NOTE: automatically takes leaning into account!
		break;

	case SPOT_GROUND:
		// if entity is on the ground, just use it's absmin
		if (ent->s.groundEntityNum != ENTITYNUM_NONE)
		{
#endif
			VectorCopy(ent->SHR_currentOrigin, point);
			point[2] = ent->SHR_absmin[2];
			break;
		}

		// if it is reasonably close to the ground, give the point underneath of it
		VectorCopy(ent->SHR_currentOrigin, start);
		start[2] = ent->SHR_absmin[2];
		VectorCopy(start, end);
		end[2] -= 64;
		SHR_Trace(&tr, start, ent->SHR_mins, ent->SHR_maxs, end, ent->s.number, MASK_PLAYERSOLID);
		if (tr.fraction < 1.0)
		{
			VectorCopy(tr.endpos, point);
			break;
		}

		// otherwise just use the origin
		VectorCopy(ent->SHR_currentOrigin, point);
		break;

	default:
		VectorCopy(ent->SHR_currentOrigin, point);
		break;
		}
	}

//===================================================================================

/*
qboolean NPC_UpdateAngles ( qboolean doPitch, qboolean doYaw )

Added: option to do just pitch or just yaw

Does not include "aim" in it's calculations

FIXME: stop compressing angles into shorts!!!!
*/
/*
qboolean NPC_UpdateAngles ( qboolean doPitch, qboolean doYaw )

Added: option to do just pitch or just yaw

Does not include "aim" in it's calculations

FIXME: stop compressing angles into shorts!!!!
*/
qboolean NPC_UpdateAngles(qboolean doPitch, qboolean doYaw)
{
	float error = 0.0f;
	float decay = 0.0f;
	float targetPitch = 0;
	float targetYaw = 0;
	float yawSpeed = 0.0f;
	qboolean exact = qtrue;

	// if angle changes are locked; just keep the current angles
	// aimTime isn't even set anymore... so this code was never reached, but I need a way to lock NPC's yaw, so instead of making a new SCF_ flag, just use the existing render flag... - dmv
	if (!SHR_NPC->enemy && (level.time < SHR_NPCInfo->aimTime || SHR_NPC->client->renderInfo.renderFlags & RF_LOCKEDANGLE))
	{
		if (doPitch)
			targetPitch = SHR_NPCInfo->lockedDesiredPitch;

		if (doYaw)
			targetYaw = SHR_NPCInfo->lockedDesiredYaw;
	}
	else
	{
		// we're changing the lockedDesired Pitch/Yaw below so it's lost it's original meaning, get rid of the lock flag
		SHR_NPC->client->renderInfo.renderFlags &= ~RF_LOCKEDANGLE;

		if (doPitch)
		{
			targetPitch = SHR_NPCInfo->desiredPitch;
			SHR_NPCInfo->lockedDesiredPitch = SHR_NPCInfo->desiredPitch;
		}

		if (doYaw)
		{
			targetYaw = SHR_NPCInfo->desiredYaw;
			SHR_NPCInfo->lockedDesiredYaw = SHR_NPCInfo->desiredYaw;
		}
	}

	if (SHR_NPC->s.weapon == WP_EMPLACED_GUN)
	{
		// FIXME: this seems to do nothing, actually...
		yawSpeed = 20;
	}
	else
	{
		if (SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER
			&& !SHR_NPC->enemy)
		{
			//just slowly lookin' around
			yawSpeed = 1;
		}
		else
		{
			yawSpeed = SHR_NPCInfo->stats.yawSpeed;
		}
	}

	if (SHR_NPC->s.weapon == WP_SABER && SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_SPEED)
	{
#ifdef SP_GAME
		yawSpeed *= 1.0f / g_timescale->value;
	}

	if (!NPC_IsTrooper(NPC)
		&& NPC->enemy
		&& !G_IsRidingVehicle(NPC)
		&& NPC->client->NPC_class != CLASS_VEHICLE)
	{
		if (NPC->s.weapon == WP_BLASTER_PISTOL ||
			NPC->s.weapon == WP_BLASTER ||
			NPC->s.weapon == WP_BOWCASTER ||
			NPC->s.weapon == WP_REPEATER ||
			NPC->s.weapon == WP_FLECHETTE ||
			NPC->s.weapon == WP_BRYAR_PISTOL ||
			NPC->s.weapon == WP_SBD_BLASTER ||
			NPC->s.weapon == WP_NOGHRI_STICK ||
			NPC->s.weapon == WP_BATTLEDROID ||
			NPC->s.weapon == WP_THEFIRSTORDER ||
			NPC->s.weapon == WP_CLONECARBINE ||
			NPC->s.weapon == WP_REBELBLASTER ||
			NPC->s.weapon == WP_CLONERIFLE ||
			NPC->s.weapon == WP_CLONECOMMANDO ||
			NPC->s.weapon == WP_Z6_ROTARY_CANNON ||
			NPC->s.weapon == WP_WRIST_BLASTER ||
			NPC->s.weapon == WP_REBELRIFLE ||
			NPC->s.weapon == WP_REY ||
			NPC->s.weapon == WP_JANGO ||
			NPC->s.weapon == WP_DUAL_PISTOL ||
			NPC->s.weapon == WP_DUAL_CLONEPISTOL ||
			NPC->s.weapon == WP_DROIDEKA ||
			NPC->s.weapon == WP_BOBA ||
			NPC->s.weapon == WP_CLONEPISTOL ||
			NPC->s.weapon == WP_JAWA)
		{
			yawSpeed *= 10.0f;
		}
#else
		char buf[128] = { 0 };

		trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);

		const float tFVal = atof(buf);

		yawSpeed *= 1.0f / tFVal;
	}

	// (2026-12-22) as SP: a gunner with an enemy (not a trooper of a squad) turns to him ten times as fast
	if (NPCS.NPC->enemy
		&& !NPC_IsTrooper(NPCS.NPC)
		&& !NPCS.NPC->client->ps.m_iVehicleNum
		&& NPCS.NPC->client->NPC_class != CLASS_VEHICLE)
	{
		switch (NPCS.NPC->s.weapon)
		{
		case WP_BRYAR_PISTOL: // SP's blaster pistol, dual pistols and the Jawas' gun too
		case WP_BRYAR_OLD: // SP's super battle droid blaster
		case WP_BLASTER:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_FLECHETTE:
		case WP_NOGHRI_STICK:
		case WP_BATTLEDROID:
		case WP_THEFIRSTORDER:
		case WP_CLONECARBINE:
		case WP_REBELBLASTER:
		case WP_CLONERIFLE:
		case WP_CLONECOMMANDO:
		case WP_Z6_ROTARY_CANNON:
		case WP_WRIST_BLASTER:
		case WP_REBELRIFLE:
		case WP_REY:
		case WP_JANGO:
		case WP_DROIDEKA:
		case WP_BOBA:
		case WP_CLONEPISTOL:
			yawSpeed *= 10.0f;
			break;
		default:
			break;
		}
	}

	if (NPCS.NPCInfo->lookMode)
	{
		//We have a specific kind of looking we are doing, lower the lookMod, slower the yawspeed
		yawSpeed *= (float)NPCS.NPCInfo->lookMode / (float)LT_FULLFACE;
#endif
	}

	if (doYaw)
	{
		// decay yaw error
		error = AngleDelta(SHR_NPC->client->ps.viewangles[YAW], targetYaw);
		if (fabs(error) > MIN_ANGLE_ERROR)
		{
			if (error)
			{
				exact = qfalse;

				decay = 60.0 + yawSpeed * 3;
				decay *= 50.0f / 1000.0f; //msec

				if (error < 0.0)
				{
					error += decay;
					if (error > 0.0)
					{
						error = 0.0;
					}
				}
				else
				{
					error -= decay;
					if (error < 0.0)
					{
						error = 0.0;
					}
				}
			}
		}

		SHR_ucmd.angles[YAW] = ANGLE2SHORT(targetYaw + error) - SHR_client->ps.delta_angles[YAW];
	}

	//FIXME: have a pitchSpeed?
	if (doPitch)
	{
		// decay pitch error
		error = AngleDelta(SHR_NPC->client->ps.viewangles[PITCH], targetPitch);
		if (fabs(error) > MIN_ANGLE_ERROR)
		{
			if (error)
			{
				exact = qfalse;

				decay = 60.0 + yawSpeed * 3;
				decay *= 50.0f / 1000.0f; //msec

				if (error < 0.0)
				{
					error += decay;
					if (error > 0.0)
					{
						error = 0.0;
					}
				}
				else
				{
					error -= decay;
					if (error < 0.0)
					{
						error = 0.0;
					}
				}
			}
		}

		SHR_ucmd.angles[PITCH] = ANGLE2SHORT(targetPitch + error) - SHR_client->ps.delta_angles[PITCH];
	}

	SHR_ucmd.angles[ROLL] = ANGLE2SHORT(SHR_NPC->client->ps.viewangles[ROLL]) - SHR_client->ps.delta_angles[ROLL];

	if (exact && SHR_TaskIDPending(SHR_NPC, TID_ANGLE_FACE))
	{
		SHR_TaskIDComplete(SHR_NPC, TID_ANGLE_FACE);
	}
	return exact;
}

void NPC_AimWiggle(vec3_t enemy_org)
{
	//shoot for somewhere between the head and torso
	//NOTE: yes, I know this looks weird, but it works
	if (SHR_NPCInfo->aimErrorDebounceTime < level.time)
	{
#ifdef SP_GAME
		NPCInfo->aimOfs[0] = 0.3 * Q_flrand(NPC->enemy->mins[0], NPC->enemy->maxs[0]);
		NPCInfo->aimOfs[1] = 0.3 * Q_flrand(NPC->enemy->mins[1], NPC->enemy->maxs[1]);
		if (SHR_NPC->enemy->SHR_maxs[2] > 0)
		{
			NPCInfo->aimOfs[2] = NPC->enemy->maxs[2] * Q_flrand(0.0f, -1.0f);
#else
		NPCS.NPCInfo->aimOfs[0] = 0.3 * flrand(NPCS.NPC->enemy->r.mins[0], NPCS.NPC->enemy->r.maxs[0]);
		NPCS.NPCInfo->aimOfs[1] = 0.3 * flrand(NPCS.NPC->enemy->r.mins[1], NPCS.NPC->enemy->r.maxs[1]);
		if (SHR_NPC->enemy->SHR_maxs[2] > 0)
		{
			NPCS.NPCInfo->aimOfs[2] = NPCS.NPC->enemy->r.maxs[2] * flrand(0.0f, -1.0f);
#endif
		}
		}
	VectorAdd(enemy_org, SHR_NPCInfo->aimOfs, enemy_org);
	}

/*
qboolean NPC_UpdateFiringAngles ( qboolean doPitch, qboolean doYaw )

  Includes aim when determining angles - so they don't always hit...
  */
qboolean NPC_UpdateFiringAngles(qboolean doPitch, qboolean doYaw)
{
	float error = 0.0f, diff = 0.0f;
	float decay = 0.0f;
	float targetPitch = 0;
	float targetYaw = 0;
	qboolean exact = qtrue;

	// if angle changes are locked; just keep the current angles
	if (level.time < SHR_NPCInfo->aimTime)
	{
		if (doPitch)
			targetPitch = SHR_NPCInfo->lockedDesiredPitch;
		if (doYaw)
			targetYaw = SHR_NPCInfo->lockedDesiredYaw;
	}
	else
	{
		if (doPitch)
			targetPitch = SHR_NPCInfo->desiredPitch;
		if (doYaw)
			targetYaw = SHR_NPCInfo->desiredYaw;

		if (doPitch)
			SHR_NPCInfo->lockedDesiredPitch = SHR_NPCInfo->desiredPitch;
		if (doYaw)
			SHR_NPCInfo->lockedDesiredYaw = SHR_NPCInfo->desiredYaw;
	}

	if (SHR_NPCInfo->aimErrorDebounceTime < level.time)
	{
		if (Q_irand(0, 1))
		{
#ifdef SP_GAME
			NPCInfo->lastAimErrorYaw = static_cast<float>(6 - NPCInfo->stats.aim) * Q_flrand(-1, 1);
		}
		if (Q_irand(0, 1))
		{
			NPCInfo->lastAimErrorPitch = static_cast<float>(6 - NPCInfo->stats.aim) * Q_flrand(-1, 1);
#else
			NPCS.NPCInfo->lastAimErrorYaw = (float)(6 - NPCS.NPCInfo->stats.aim) * flrand(-1, 1);
		}
		if (Q_irand(0, 1))
		{
			NPCS.NPCInfo->lastAimErrorPitch = (float)(6 - NPCS.NPCInfo->stats.aim) * flrand(-1, 1);
#endif
		}
		SHR_NPCInfo->aimErrorDebounceTime = level.time + Q_irand(250, 2000);
	}

	if (doYaw)
	{
		// decay yaw diff
		diff = AngleDelta(SHR_NPC->client->ps.viewangles[YAW], targetYaw);

		if (diff)
		{
			exact = qfalse;

			decay = 60.0 + 80.0;
			decay *= 50.0f / 1000.0f; //msec
			if (diff < 0.0)
			{
				diff += decay;
				if (diff > 0.0)
				{
					diff = 0.0;
				}
			}
			else
			{
				diff -= decay;
				if (diff < 0.0)
				{
					diff = 0.0;
				}
			}
		}

		// add yaw error based on NPCInfo->aim value
		error = SHR_NPCInfo->lastAimErrorYaw;

		SHR_ucmd.angles[YAW] = ANGLE2SHORT(targetYaw + diff + error) - SHR_client->ps.delta_angles[YAW];
	}

	if (doPitch)
	{
		// decay pitch diff
		diff = AngleDelta(SHR_NPC->client->ps.viewangles[PITCH], targetPitch);
		if (diff)
		{
			exact = qfalse;

			decay = 60.0 + 80.0;
			decay *= 50.0f / 1000.0f; //msec
			if (diff < 0.0)
			{
				diff += decay;
				if (diff > 0.0)
				{
					diff = 0.0;
				}
			}
			else
			{
				diff -= decay;
				if (diff < 0.0)
				{
					diff = 0.0;
				}
			}
		}

		error = SHR_NPCInfo->lastAimErrorPitch;

		SHR_ucmd.angles[PITCH] = ANGLE2SHORT(targetPitch + diff + error) - SHR_client->ps.delta_angles[PITCH];
	}

	SHR_ucmd.angles[ROLL] = ANGLE2SHORT(SHR_NPC->client->ps.viewangles[ROLL]) - SHR_client->ps.delta_angles[ROLL];

	return exact;
}

//===================================================================================

/*
static void NPC_UpdateShootAngles (vec3_t angles, qboolean doPitch, qboolean doYaw )

Does update angles on shootAngles
*/

void NPC_UpdateShootAngles(vec3_t angles, const qboolean doPitch, const qboolean doYaw)
{
	//FIXME: shoot angles either not set right or not used!
	float error = 0.0f;
	float decay = 0.0f;
	float targetPitch = 0;
	float targetYaw = 0;

	if (doPitch)
		targetPitch = angles[PITCH];
	if (doYaw)
		targetYaw = angles[YAW];

	if (doYaw)
	{
		// decay yaw error
		error = AngleDelta(SHR_NPCInfo->shootAngles[YAW], targetYaw);
		if (error)
		{
			decay = 60.0 + 80.0 * SHR_NPCInfo->stats.aim;
			decay *= 100.0f / 1000.0f; //msec
			if (error < 0.0)
			{
				error += decay;
				if (error > 0.0)
				{
					error = 0.0;
				}
			}
			else
			{
				error -= decay;
				if (error < 0.0)
				{
					error = 0.0;
				}
			}
		}
		SHR_NPCInfo->shootAngles[YAW] = targetYaw + error;
	}

	if (doPitch)
	{
		// decay pitch error
		error = AngleDelta(SHR_NPCInfo->shootAngles[PITCH], targetPitch);
		if (error)
		{
			decay = 60.0 + 80.0 * SHR_NPCInfo->stats.aim;
			decay *= 100.0f / 1000.0f; //msec
			if (error < 0.0)
			{
				error += decay;
				if (error > 0.0)
				{
					error = 0.0;
				}
			}
			else
			{
				error -= decay;
				if (error < 0.0)
				{
					error = 0.0;
				}
			}
		}
		SHR_NPCInfo->shootAngles[PITCH] = targetPitch + error;
	}
}

#ifndef SP_GAME
// the entity whose death script was asked for last (g_combat.c G_Damage: a die function that runs it itself - player_die,
// a breakable's, the E-Web's - is not followed by a second run)
int g_deathScriptEnt = -1;
extern void G_MissionNoteScript(int entNum, const char* script);
#endif

qboolean G_ActivateBehavior(gentity_t * self, const int bset)
{
#ifdef SP_GAME
	auto bSID = static_cast<bState_t>(-1);

	if (!self)
	{
		return qfalse;
#else
	bState_t bSID = -1;

	if (!self)
	{
		return qfalse;
	}
	if (bset == BSET_DEATH)
	{
		g_deathScriptEnt = self->s.number;
#endif
	}

	char* bs_name = self->behaviorSet[bset];

	if (!(VALIDSTRING(bs_name)))
	{
		return qfalse;
	}

	if (self->NPC)
	{
		bSID = (bState_t)(GetIDForString(BSTable, bs_name));
	}

	if (bSID != (bState_t)-1)
	{
		self->NPC->tempBehavior = BS_DEFAULT;
		self->NPC->behaviorState = bSID;
#ifdef SP_GAME
		if (bSID == BS_SEARCH || bSID == BS_WANDER)
		{
			//FIXME: Re implement?
			if (self->waypoint != WAYPOINT_NONE)
			{
				NPC_BSSearchStart(self->waypoint, bSID);
			}
			else
			{
				self->waypoint = NAV::GetNearestNode(self);
				if (self->waypoint != WAYPOINT_NONE)
				{
					NPC_BSSearchStart(self->waypoint, bSID);
				}
			}
		}
	}
	else
	{
		Quake3Game()->DebugPrint(IGameInterface::WL_VERBOSE, "%s attempting to run bSet %s (%s)\n", self->targetname,
			GetStringForID(BSETTable, bset), bs_name);
		Quake3Game()->RunScript(self, bs_name);
#else
	}
	else
	{
		G_MissionNoteScript(self->s.number, bs_name); // (Missions: the script a cutscene comes from, g_target.c)
		if (G_MissionReplayBlocksScript(bs_name))
		{
			return qtrue; // (Missions: a replayed map's first cutscene does not run again, g_ICARUScb.c)
		}
		//make the code handle the case of the scripts directory already being given (MP's or SP's, g_ICARUScb.c)
		trap->ICARUS_RunScript((sharedEntity_t*)self, G_ScriptFileName(bs_name));
#endif
	}
	return qtrue;
	}

/*
=============================================================================

	Extended Functions

=============================================================================
*/
/*
-------------------------
NPC_ValidEnemy
-------------------------
*/
qboolean G_ValidEnemy(const gentity_t * self, const gentity_t * enemy)
{
	//Must be a valid pointer
	if (enemy == NULL)
		return qfalse;

	//Must not be me
	if (enemy == self)
		return qfalse;

	//Must not be deleted
	if (enemy->inuse == qfalse)
		return qfalse;

	//Must be alive
	if (enemy->health <= 0)
		return qfalse;

	//In case they're in notarget mode
	if (enemy->flags & FL_NOTARGET)
		return qfalse;

	//Must be an NPC
	if (enemy->client == NULL)
	{
#ifdef SP_GAME
		if (enemy->svFlags & SVF_NONNPC_ENEMY)
		{
			//still potentially valid
			if (self->client)
			{
				if (enemy->noDamageTeam == self->client->playerTeam)
				{
					return qfalse;
				}
				return qtrue;
			}
			if (enemy->noDamageTeam == self->noDamageTeam)
			{
				return qfalse;
			}
			return qtrue;
		}
		return qfalse;
	}

	// a Force Projection copy (CLASS_PROJECTION, put on the player's team in g_active.cpp) fights everyone who is not
	// on the player's team, whatever side he plays (DH 2026-11-09): enemies, other teams, rampaging creatures; not the
	// neutrals (civilians, droids), not the player, not another copy
	if (!self->client)
	{
#else
		if (enemy->s.eType != ET_NPC)
		{
			//still potentially valid
			if (enemy->alliedTeam == self->client->playerTeam)
			{
				return qfalse;
			}
			return qtrue;
		}
		return qfalse;
	}
	if (enemy->client && enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//don't go after spectators
		return qfalse;
	}
	if (enemy->client && self->client->leader == enemy
		&& (enemy->client->playerTeam != NPCTEAM_FREE || self->client->playerTeam == NPCTEAM_FREE || G_IsForceProjection(self)))
	{
		// (2026-12-22) not when a script has put the player on no team: then everyone attacks him, as in SP, also those who
		// would follow him (md_slt_sith); one he has mind tricked and his Force Projection copy stay on his side
		return qfalse;
	}
	if (enemy->client && self->client->leader && self->client->leader->client && enemy->s.number < MAX_CLIENTS
		&& level.gametype >= GT_TEAM && G_IsForceProjection(self) && OnSameTeam(self->client->leader, enemy))
	{
#endif
		return qfalse; // the team checks below need my client (C6011)
#ifdef SP_GAME
	}

	if (self->client->NPC_class == CLASS_PROJECTION && g_entities[0].client)
	{
		return enemy->s.number != 0 && enemy->client->playerTeam != g_entities[0].client->playerTeam
			&& enemy->client->playerTeam != TEAM_NEUTRAL && enemy->client->NPC_class != CLASS_PROJECTION ? qtrue : qfalse;
#endif
	}

	if (enemy->client->playerTeam == SHR_TEAM_FREE && enemy->s.number < MAX_CLIENTS)
	{
		//An evil player, everyone attacks him
		return qtrue;
	}

	if (self->client->playerTeam == SHR_TEAM_SOLO || enemy->client->playerTeam == SHR_TEAM_SOLO)
	{
		//	A new team which will attack anyone and everyone.
		return qtrue;
#ifdef SP_GAME
	}

	if (self->client->playerTeam == TEAM_PROJECTION
		/*&& (enemy->client->playerTeam != TEAM_PROJECTION && G_ControlledByPlayer(enemy))*/)
	{
		return qfalse;
#endif
	}

	//Can't be on the same team
	if (enemy->client->playerTeam == self->client->playerTeam)
	{
		return qfalse;
	}

	if (enemy->client->playerTeam == self->client->enemyTeam //simplest case: they're on my enemy team
#ifdef SP_GAME
		|| self->client->enemyTeam == TEAM_FREE && enemy->client->NPC_class != self->client->NPC_class
		//I get mad at anyone and this guy isn't the same class as me
		|| enemy->client->NPC_class == CLASS_WAMPA && enemy->enemy //a rampaging wampa
		|| enemy->client->NPC_class == CLASS_RANCOR && enemy->enemy //a rampaging rancor
		|| enemy->client->playerTeam == TEAM_FREE && enemy->client->enemyTeam == TEAM_FREE && enemy->enemy && enemy->
		enemy->client && (enemy->enemy->client->playerTeam == self->client->playerTeam || enemy->enemy->client->
			playerTeam != TEAM_ENEMY && self->client->playerTeam == TEAM_PLAYER)
		//enemy is a rampaging non-aligned creature who is attacking someone on our team or a non-enemy (this last condition is used only if we're a good guy - in effect, we protect the innocent)
		|| self->client->enemyTeam == TEAM_FREE && enemy->client->NPC_class == self->client->NPC_class)
	{
#else
		|| self->client->enemyTeam == NPCTEAM_FREE && enemy->client->NPC_class != self->client->
		NPC_class
		//I get mad at anyone and this guy isn't the same class as me
		|| enemy->client->NPC_class == CLASS_WAMPA && enemy->enemy //a rampaging wampa
		|| enemy->client->NPC_class == CLASS_RANCOR && enemy->enemy //a rampaging rancor
		|| enemy->client->playerTeam == NPCTEAM_FREE && enemy->client->enemyTeam == NPCTEAM_FREE &&
		enemy->enemy
		&& enemy->enemy->client && (enemy->enemy->client->playerTeam == self->client->playerTeam
			|| enemy->enemy->client->playerTeam != NPCTEAM_ENEMY && self->client->playerTeam ==
			NPCTEAM_PLAYER))
	{
#endif
		return qtrue;
	}
	//all other cases = false?
	return qfalse;
	}

/*
-------------------------
ValidEnemy
-------------------------
*/

qboolean NPC_ValidEnemy(const gentity_t * ent)
{
	return G_ValidEnemy(SHR_NPC, ent);
}

#ifdef SP_GAME
/*
-------------------------
NPC_TargetVisible
-------------------------
*/
static qboolean NPC_TargetVisible(const gentity_t * ent)
{
#else
/*
=============================================================================

	Extended Functions

=============================================================================
*/

//rww - special system for sync'ing bone angles between client and server.
void NPC_SetBoneAngles(gentity_t * ent, const char* bone, vec3_t angles)
{
	int* thebone = &ent->s.boneIndex1;
	int* first_free = NULL;
	int i = 0;
	const int boneIndex = G_BoneIndex(bone);
	vec3_t* bone_vector = &ent->s.boneAngles1;
	vec3_t* free_bone_vec = NULL;

	while (thebone)
	{
		if (!*thebone && !first_free)
		{
			//if the value is 0 then this index is clear, we can use it if we don't find the bone we want already existing.
			first_free = thebone;
			free_bone_vec = bone_vector;
		}
		else if (*thebone)
		{
			if (*thebone == boneIndex)
			{
				//this is it
				break;
			}
		}

		switch (i)
		{
		case 0:
			thebone = &ent->s.boneIndex2;
			bone_vector = &ent->s.boneAngles2;
			break;
		case 1:
			thebone = &ent->s.boneIndex3;
			bone_vector = &ent->s.boneAngles3;
			break;
		case 2:
			thebone = &ent->s.boneIndex4;
			bone_vector = &ent->s.boneAngles4;
			break;
		default:
			thebone = NULL;
			bone_vector = NULL;
			break;
		}

		i++;
	}

	if (!thebone)
	{
		//didn't find it, create it
		if (!first_free)
		{
			//no free bones.. can't do a thing then.
			Com_Printf("WARNING: NPC has no free bone indexes\n");
			return;
		}

		thebone = first_free;

		*thebone = boneIndex;
		bone_vector = free_bone_vec;
	}

	//If we got here then we have a vector and an index.

	//Copy the angles over the vector in the entitystate, so we can use the corresponding index
	//to set the bone angles on the client.
	VectorCopy(angles, *bone_vector);

	//Now set the angles on our server instance if we have one.

	if (!ent->ghoul2)
	{
		return;
	}

	const int flags = BONE_ANGLES_POSTMULT;
	const int up = POSITIVE_X;
	const int right = NEGATIVE_Y;
	const int forward = NEGATIVE_Z;

	//first 3 bits is forward, second 3 bits is right, third 3 bits is up
	ent->s.boneOrient = forward | right << 3 | up << 6;

	trap->G2API_SetBoneAngles(ent->ghoul2, 0, bone, angles, flags, up, right, forward, NULL, 100, level.time);
}

//rww - and another method of automatically managing surface status for the client and server at once
#define TURN_ON				0x00000000

//rww - cheap check to see if an armed client is looking in our general direction
qboolean NPC_SomeoneLookingAtMe(const gentity_t * ent)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* pEnt = &g_entities[i];

		if (pEnt && pEnt->inuse && pEnt->client && pEnt->client->sess.sessionTeam != TEAM_SPECTATOR &&
			pEnt->client->tempSpectate < level.time && !(pEnt->client->ps.pm_flags & PMF_FOLLOW) && pEnt->s.weapon !=
			WP_NONE)
		{
			if (trap->InPVS(ent->r.currentOrigin, pEnt->r.currentOrigin))
			{
				if (InFOV(ent, pEnt, 30, 30))
				{
					//I'm in a 30 fov or so cone from this player.. that's enough I guess.
					return qtrue;
				}
			}
		}

		i++;
	}
	return qfalse; // the team checks below need my client (C6011)
}

qboolean NPC_ClearLOS(const vec3_t start, const vec3_t end)
{
	return G_ClearLOS(NPCS.NPC, start, end);
}

qboolean NPC_ClearLOS5(const vec3_t end)
{
	return G_ClearLOS5(NPCS.NPC, end);
}

qboolean NPC_ClearLOS4(gentity_t * ent)
{
	return G_ClearLOS4(NPCS.NPC, ent);
}

qboolean NPC_ClearLOS3(const vec3_t start, gentity_t * ent)
{
	return G_ClearLOS3(NPCS.NPC, start, ent);
}

qboolean NPC_ClearLOS2(gentity_t * ent, const vec3_t end)
{
	return G_ClearLOS2(NPCS.NPC, ent, end);
}

/*
-------------------------
NPC_TargetVisible
-------------------------
*/
static qboolean NPC_TargetVisible(gentity_t * ent)
{
#endif
	//Make sure we're in a valid range
	if (DistanceSquared(ent->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) > SHR_NPCInfo->stats.visrange * SHR_NPCInfo->
		stats.visrange)
		return qfalse;

	//Check our FOV
	if (InFOV(ent, SHR_NPC, SHR_NPCInfo->stats.hfov, SHR_NPCInfo->stats.vfov) == qfalse)
		return qfalse;

	//Check for sight (Force Sight 3 senses through walls)
#ifdef SP_GAME
	if (!NPC_SeesThroughWalls(NPC) && NPC_ClearLOS(ent) == qfalse)
		return qfalse;
#else
	if (!NPC_SeesThroughWalls(NPCS.NPC) && NPC_ClearLOS4(ent) == qfalse)
		return qfalse;
#endif

	return qtrue;
}

/*
-------------------------
NPC_FindNearestEnemy
-------------------------
*/
#ifdef SP_GAME
constexpr auto MAX_RADIUS_ENTS = 256; //NOTE: This can cause entities to be lost;
constexpr auto NEAR_DEFAULT_RADIUS = 256;
#else
#define	MAX_RADIUS_ENTS			256	//NOTE: This can cause entities to be lost
#define NEAR_DEFAULT_RADIUS		256
#endif

static int NPC_FindNearestEnemy(const gentity_t * ent)
{
#ifdef SP_GAME
	// JA:R fix: the old 256-entry list dropped entities in busy scenes; NPC think is
	// serial, so a static full-size list is safe and keeps it off the stack
	static gentity_t* radius_ents[MAX_GENTITIES];
#else
	// JA:R fix: the old 256-entry list dropped entities in busy scenes (props, NPCs).
	// NPC think runs serially, so a static full-size list is safe and keeps it off the stack.
	static int iradius_ents[MAX_GENTITIES];
#endif
	vec3_t mins = { 0 }, maxs = { 0 };
	int nearestEntID = -1;
	float nearestDist = (float)(WORLD_SIZE) * (float)(WORLD_SIZE);
	int numChecks = 0;
	int i = 0;

	//Setup the bbox to search in
	for (i = 0; i < 3; i++)
	{
		mins[i] = ent->SHR_currentOrigin[i] - SHR_NPCInfo->stats.visrange;
		maxs[i] = ent->SHR_currentOrigin[i] + SHR_NPCInfo->stats.visrange;
	}

	//Get a number of entities in a given space
#ifdef SP_GAME
	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, MAX_GENTITIES);

	for (i = 0; i < num_ents; i++)
	{
		const gentity_t* nearest = G_CheckControlledTurretEnemy(ent, radius_ents[i], qtrue);

		//Don't consider self
		if (nearest == ent || nearest == nullptr)
			continue;
#else
	const int num_ents = trap->EntitiesInBox(mins, maxs, iradius_ents, MAX_GENTITIES);

	for (i = 0; i < num_ents; i++)
	{
		gentity_t* nearest = &g_entities[iradius_ents[i]];

		//Don't consider self
		if (nearest == ent)
			continue;

		//JA:R: cheap rejects first - scenery that can't be hurt, or farther than the best so far
		if (!nearest->client && !nearest->takedamage)
			continue;
#endif

		//JA:R: skip the visibility trace for anything farther than the best so far
		if (DistanceSquared(ent->SHR_currentOrigin, nearest->SHR_currentOrigin) >= nearestDist)
			continue;

		//Must be valid
		if (NPC_ValidEnemy(nearest) == qfalse)
			continue;

		numChecks++;
		//Must be visible
		if (NPC_TargetVisible(nearest) == qfalse)
			continue;

		const float distance = DistanceSquared(ent->SHR_currentOrigin, nearest->SHR_currentOrigin);

		//Found one closer to us
		if (distance < nearestDist)
		{
			nearestEntID = nearest->s.number;
			nearestDist = distance;
		}
	}

	return nearestEntID;
	}

/*
-------------------------
NPC_PickEnemyExt
-------------------------
*/
#ifdef SP_GAME
static gentity_t* NPC_PickEnemyExt(const qboolean checkAlerts = qfalse)
{
	//If we've asked for the closest enemy
	const int entID = NPC_FindNearestEnemy(NPC);
#else
static gentity_t* NPC_PickEnemyExt(const qboolean checkAlerts)
{
	//If we've asked for the closest enemy
	const int entID = NPC_FindNearestEnemy(NPCS.NPC);
#endif

	//If we have a valid enemy, use it
	if (entID >= 0)
		return &g_entities[entID];

	if (checkAlerts)
	{
		const int alert_event = NPC_CheckAlertEvents(qtrue, qtrue, -1, qtrue, AEL_DISCOVERED);

		//There is an event to look at
		if (alert_event >= 0)
		{
			const alertEvent_t* event = &level.alertEvents[alert_event];

			//Don't pay attention to our own alerts
#ifdef SP_GAME
			if (event->owner == NPC)
				return nullptr;

			if (event->level >= AEL_DISCOVERED)
			{
				//If it's the player, attack him
				if (event->owner == &g_entities[0])
					return event->owner;

				//If it's on our team, then take its enemy as well
				if (event->owner && event->owner->client && event->owner->client->playerTeam == NPC->client->playerTeam)
					return event->owner->enemy;
#else
			if (event->owner == NPCS.NPC)
				return NULL;

			if (event->level >= AEL_DISCOVERED)
			{
				//If it's a player, attack him (JA:R fix: any client, not just client 0, for co-op)
				if (event->owner && event->owner->s.number < MAX_CLIENTS && event->owner->client && NPC_ValidEnemy(event->owner))
				{
					VectorCopy(event->position, NPCS.NPCInfo->enemyLastSeenLocation);
					NPCS.NPCInfo->enemyLastSeenTime = level.time;
					return event->owner;
				}

				//If it's on our team, then take its enemy as well
				if (event->owner && event->owner->client && event->owner->client->playerTeam == NPCS.NPC->client->playerTeam &&
					NPC_ValidEnemy(event->owner))
					return event->owner->enemy;
#endif
			}
			}
		}

	return NULL;
	}

/*
-------------------------
NPC_CheckPlayerDistance
-------------------------
*/
static qboolean NPC_CheckPlayerDistance(void)
{
#ifndef SP_GAME
	//racc - check for a closer player to the NPC than it's current enemy.
	int ClosestPlayer = -1; //current closest player
#endif
	//Make sure we have an enemy
	if (SHR_NPC->enemy == NULL)
		return qfalse;

#ifdef SP_GAME
	//Only do this for non-players
	if (NPC->enemy->s.number == 0)
		return qfalse;
#else
	// (missions: NPC_MissionCloserEnemy does it, for every kind of NPC and with a margin - this one switched every think
	// for a player a few units closer, back and forth between two at about the same distance)
	if (level.gametype == GT_SINGLE_PLAYER)
		return qfalse;

	float ClosestDistance = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);
#endif

	//must be set up to get mad at player
	if (!SHR_NPC->client || SHR_NPC->client->enemyTeam != SHR_TEAM_PLAYER)
		return qfalse;

#ifdef SP_GAME
	//the player must be a valid enemy (notarget, dead): else G_SetEnemy refuses him but we still returned qtrue
	if (NPC_ValidEnemy(&g_entities[0]) == qfalse)
		return qfalse;

	//Must be within our FOV and in sight, not behind a wall (DH 2026-10-24)
	if (NPC_CheckVisibility(&g_entities[0], CHECK_360 | CHECK_FOV) < VIS_FOV)
		return qfalse;

	const float distance = DistanceSquared(NPC->currentOrigin, NPC->enemy->currentOrigin);

	if (distance > DistanceSquared(NPC->currentOrigin, g_entities[0].currentOrigin))
	{
		G_SetEnemy(NPC, &g_entities[0]);
		return qtrue;
#else
	//go into the scan loop.
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* player = &g_entities[i];

		if (!player->inuse || !player->client
			|| player->client->pers.connected != CON_CONNECTED
			|| player->client->sess.sessionTeam == TEAM_SPECTATOR
			|| player->health < 0
			|| (player->flags & FL_NOTARGET)) // notarget: G_SetEnemy refuses him, but we returned qtrue and kept the old enemy
		{
			//not a good player
			continue;
		}

		//Must be within our FOV and in sight, not behind a wall (DH 2026-10-24)
		if (NPC_CheckVisibility(player, CHECK_360 | CHECK_FOV) < VIS_FOV)
			continue;

		const float distance = DistanceSquared(NPCS.NPC->r.currentOrigin, player->r.currentOrigin);

		if (distance < ClosestDistance)
		{
			//we're closer than the current closest
			ClosestDistance = distance;
			ClosestPlayer = player->s.number;
		}
	}

	if (ClosestPlayer != -1)
	{
		if (ClosestDistance + 128 * 128 < DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin))
		{
			//player has too be reasonably closer than the current enemy
			G_SetEnemy(NPCS.NPC, &g_entities[ClosestPlayer]);
			return qtrue;
		}
#endif
	}

	return qfalse;
	}

#ifndef SP_GAME
/*
-------------------------
NPC_FindEnemy
-------------------------
*/
/*
-------------------------
NPC_MissionCloserEnemy

MP missions (2026-12-12, DH/Jace: "in mp GT_SINGLE_PLAYER the enemy npc,s should attack the closest enemy to them not
the first enemy they see and track im"). An NPC keeps the enemy he has until it dies, gets too far or out of sight
(NPC_CheckEnemy - SP's code, for one player; only the NPC_CheckEnemyExt kinds looked for a closer player, every think
and without a margin). Now an enemy NPC looks again every 1.5 s (spread over the NPCs) and takes a clearly closer enemy
he can see - a player or an NPC on the players' side: 25 % and 64 units closer, once he has had his enemy 3 s.
Not for: a locked enemy (SET_LOCKED_ENEMY, NPCAI2_LOCKEDENEMY), an enemy a script named (SET_ENEMY - "player" only
for a boss: SP's one player, MP gave the first one there is), monsters that hold and eat (rancor, wampa, sand creature:
they go by their own rules), vehicles and their riders, a saber lock or duel, a cinematic, an NPC guarding someone
(defendEnt: he takes that one's enemy), confused / charmed ones.
-------------------------
*/
#define MISSION_ENEMY_CHECK		1500	// ms between looks
#define MISSION_ENEMY_HOLD		3000	// ms he keeps a new enemy at least
#define MISSION_ENEMY_RATIO		0.75f	// the other one at most this far, of the distance to his enemy ...
#define MISSION_ENEMY_MARGIN	64.0f	// ... and at least this much closer

static qboolean NPC_MissionBoss(const gentity_t * ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_LUKE:
	case CLASS_KYLE:
	case CLASS_VADER:
	case CLASS_YODA:
	case CLASS_SITHLORD:
	case CLASS_BOBAFETT:
	case CLASS_GALAKMECH:
		return qtrue;
	default:
		return qfalse;
	}
}

void NPC_MissionCloserEnemy(void)
{
	gentity_t* self = NPCS.NPC;
	gNPC_t* npc = NPCS.NPCInfo;

	if (level.gametype != GT_SINGLE_PLAYER || !self || !self->client || !npc)
	{
		return;
	}

	// when he got the enemy he has (by any way)
	const int enemyNum = self->enemy ? self->enemy->s.number + 1 : 0;
	if (npc->missionEnemy != enemyNum || npc->missionEnemyTime > level.time)
	{
		npc->missionEnemy = enemyNum;
		npc->missionEnemyTime = level.time;
	}
	if (!self->enemy || !self->enemy->inuse || self->enemy->health <= 0
		|| level.time - npc->missionEnemyTime < MISSION_ENEMY_HOLD)
	{
		return;
	}
	if (npc->missionEnemyCheck > level.time + MISSION_ENEMY_CHECK)
	{
		npc->missionEnemyCheck = 0; // (an older level's time)
	}
	if (npc->missionEnemyCheck > level.time)
	{
		return;
	}
	npc->missionEnemyCheck = level.time + MISSION_ENEMY_CHECK - 250 + self->s.number * 37 % 500; // (spread)

	if (self->client->playerTeam == NPCTEAM_PLAYER || self->client->enemyTeam != NPCTEAM_PLAYER
		|| self->client->NPC_class == CLASS_RANCOR || self->client->NPC_class == CLASS_WAMPA
		|| self->client->NPC_class == CLASS_SAND_CREATURE || self->client->NPC_class == CLASS_VEHICLE
		|| self->client->ps.m_iVehicleNum
		|| npc->aiFlags2 & NPCAI2_LOCKEDENEMY || self->r.svFlags & SVF_LOCKEDENEMY
		|| npc->scriptEnemy == enemyNum && (!npc->scriptEnemyAnyPlayer || NPC_MissionBoss(self))
		|| npc->scriptFlags & SCF_IGNORE_ENEMIES
		|| npc->behaviorState == BS_CINEMATIC || npc->tempBehavior == BS_CINEMATIC
		|| npc->defendEnt || npc->confusionTime > level.time || npc->charmedTime > level.time
		|| self->client->ps.saberLockTime > level.time || self->client->ps.duelInProgress)
	{
		return;
	}

	// what may be picked, as NPC_PickEnemy picks the closest: valid, in his PVS, in range for his weapon, seen (in
	// his field of view - not in a battle state - and his sight range)
	int visChecks = CHECK_360 | CHECK_FOV | CHECK_VISRANGE;
	int minVis = VIS_FOV;
	if (npc->behaviorState == BS_STAND_AND_SHOOT || npc->behaviorState == BS_HUNT_AND_KILL)
	{
		visChecks &= ~CHECK_FOV;
		minVis = VIS_360;
	}
	const float enemyDist = Distance(self->r.currentOrigin, self->enemy->r.currentOrigin);
	float bestDist = enemyDist * MISSION_ENEMY_RATIO;
	if (bestDist > enemyDist - MISSION_ENEMY_MARGIN)
	{
		bestDist = enemyDist - MISSION_ENEMY_MARGIN;
	}
	gentity_t* best = NULL;
	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];

		if (other == self || other == self->enemy || !other->inuse || !other->client || other->health <= 0
			|| other->flags & FL_NOTARGET || other->s.eFlags & EF_NODRAW
			|| i < MAX_CLIENTS && (other->client->pers.connected != CON_CONNECTED
				|| other->client->sess.sessionTeam == TEAM_SPECTATOR))
		{
			continue;
		}
		const float dist = Distance(self->r.currentOrigin, other->r.currentOrigin);
		if (dist >= bestDist || !NPC_ValidEnemy(other) || NPC_EnemyTooFar(other, dist * dist, qfalse)
			|| !trap->InPVS(self->r.currentOrigin, other->r.currentOrigin) || NPC_CheckVisibility(other, visChecks) != minVis)
		{
			continue;
		}
		best = other;
		bestDist = dist;
	}
	if (!best)
	{
		return;
	}
	G_SetEnemy(self, best);
	if (self->enemy == best)
	{
		VectorCopy(best->r.currentOrigin, npc->enemyLastSeenLocation);
		npc->enemyLastSeenTime = level.time;
	}
}
#endif

/*
-------------------------
NPC_FindEnemy
-------------------------
*/

static qboolean NPC_FindEnemy(const qboolean checkAlerts)
{
#ifdef SP_GAME
	// 0. Exclusion: STOfficer + STOfficerAlt with flechette must NOT auto-acquire player
	qboolean isOfficerType = qfalse;
	qboolean isOfficerWithFlechette = qfalse;

	if (Q_stricmp(NPC->NPC_type, "STOfficer") == 0 ||
		Q_stricmp(NPC->NPC_type, "STOfficerAlt") == 0)
	{
		isOfficerType = qtrue;
	}

	if (isOfficerType && NPC->client->ps.weapon == WP_FLECHETTE)
	{
		isOfficerWithFlechette = qtrue;
	}

	// 2. Ignore enemies if flagged
	if (NPC->svFlags & SVF_IGNORE_ENEMIES)
	{
#else
	//We're ignoring all enemies for now
	if (NPCS.NPC->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
	{
#endif
		G_ClearEnemy(SHR_NPC);
		return qfalse;
	}

	// 3. Confusion disables enemy acquisition
	if (SHR_NPCInfo->confusionTime > level.time)
	{
		G_ClearEnemy(SHR_NPC);
		return qfalse;
	}

#ifdef SP_GAME
	// 4. Keep locked enemy if valid
	if ((NPC->svFlags & SVF_LOCKEDENEMY) && NPC_ValidEnemy(NPC->enemy))
		return qtrue;

	// 4b. JKA campaign: take the player as soon as he is in sight (except the excluded officers). Only when he is a
	// valid enemy (not notarget, alive, not on our team). This used to run first, before the ignore-enemies, mind
	// trick and locked-enemy checks, and returned qtrue even when G_SetEnemy refused him (notarget), so a notarget
	// player kept being targeted and the old enemy was never dropped.
	if (com_outcast && com_outcast->integer == 0 && !isOfficerWithFlechette)
	{
		gentity_t* player = &g_entities[0];
		if (NPC_ValidEnemy(player) && NPC_CheckVisibility(player, CHECK_PVS | CHECK_360 | CHECK_FOV | CHECK_VISRANGE) >= VIS_FOV)
		{
			G_SetEnemy(NPC, player);
			if (NPC->enemy == player)
			{
				return qtrue;
			}
		}
	}
#else
	//Don't want a new enemy
	if (ValidEnemy(NPCS.NPC->enemy) && NPCS.NPC->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
		return qtrue;

	// 4b. As SP (Jedi Academy's maps, not the officers with a flechette): the player he is after is taken anew at every look
	// while he is in sight, and that takes away a goal that is the enemy himself (G_ClearEnemy). So with the normal
	// tactics, nearer than 150 units (NPC_ShouldUseAdvancedFighting), nobody goes for the player any more: he stands and
	// shoots, or gets a combat point. In MP he walked on until he touched him. (SP leaves any other enemy for the player
	// here as well, MP's NPCs go by who is closest: NPC_MissionCloserEnemy)
	if (com_outcast.integer == 0 && NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS
		&& !(NPCS.NPC->client->ps.weapon == WP_FLECHETTE
			&& (Q_stricmp(NPCS.NPC->NPC_type, "STOfficer") == 0 || Q_stricmp(NPCS.NPC->NPC_type, "STOfficerAlt") == 0))
		&& NPC_ValidEnemy(NPCS.NPC->enemy)
		&& NPC_CheckVisibility(NPCS.NPC->enemy, CHECK_PVS | CHECK_360 | CHECK_FOV | CHECK_VISRANGE) >= VIS_FOV)
	{
		G_SetEnemy(NPCS.NPC, NPCS.NPC->enemy);
		return qtrue;
	}
#endif

	// 5. Player-distance priority (except monsters)
	if (SHR_NPC->client->NPC_class != CLASS_RANCOR &&
		SHR_NPC->client->NPC_class != CLASS_WAMPA &&
		SHR_NPC->client->NPC_class != CLASS_SAND_CREATURE &&
		NPC_CheckPlayerDistance())
	{
		//rancors, wampas & sand creatures don't care if player is closer, they always go with closest
		return qtrue;
	}

	// 6. Unlock enemy if we reach this point
	SHR_ClearLockedEnemy(SHR_NPC);
#ifndef SP_GAME
	NPCS.NPC->r.svFlags &= ~SVF_LOCKEDENEMY;
#endif

	// 7. Keep current enemy if still valid
	if (NPC_ValidEnemy(SHR_NPC->enemy))
		return qtrue;

	// 8. Try to pick a new enemy
	gentity_t* newEnemy = NPC_PickEnemyExt(checkAlerts);

	//if we found one, take it as the enemy
	if (NPC_ValidEnemy(newEnemy))
	{
		G_SetEnemy(SHR_NPC, newEnemy);
		return qtrue;
	}

	// 9. No valid enemy found
	G_ClearEnemy(SHR_NPC);
	return qfalse;
	}

/*
-------------------------
NPC_CheckEnemyExt
-------------------------
*/

qboolean NPC_CheckEnemyExt(const qboolean checkAlerts)
{
	return NPC_FindEnemy(checkAlerts);
}

/*
-------------------------
NPC_FacePosition
-------------------------
*/

qboolean NPC_FacePosition(vec3_t position, const qboolean doPitch)
{
	vec3_t muzzle = { 0 };
#ifdef SP_GAME
	qboolean facing = qtrue;

	//Get the positions
	if (NPC->client && (NPC->client->NPC_class == CLASS_RANCOR || NPC->client->NPC_class == CLASS_WAMPA || NPC->client->
		NPC_class == CLASS_SAND_CREATURE))
	{
#else
	vec3_t angles = { 0 };
	qboolean facing = qtrue;

	// SAFETY FIX: NPC, NPC->client, NPCS.client must exist
	if (NPCS.NPC == NULL || NPCS.NPC->client == NULL || NPCS.client == NULL)
	{
		return qfalse;
	}

	// Get the muzzle/head position depending on NPC class
	if (NPCS.NPC->client->NPC_class == CLASS_RANCOR ||
		NPCS.NPC->client->NPC_class == CLASS_WAMPA)
	{
#endif
		CalcEntitySpot(SHR_NPC, SPOT_ORIGIN, muzzle);
		muzzle[2] += SHR_NPC->SHR_maxs[2] * 0.75f;
	}
#ifdef SP_GAME
	else if (NPC->client && NPC->client->NPC_class == CLASS_GALAKMECH)
	{
#else
	else if (NPCS.NPC->client->NPC_class == CLASS_GALAKMECH)
	{
#endif
		CalcEntitySpot(SHR_NPC, SPOT_WEAPON, muzzle);
	}
	else
	{
		CalcEntitySpot(SHR_NPC, SPOT_HEAD_LEAN, muzzle); //SPOT_HEAD

#ifdef SP_GAME
		if (NPC->client && NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			//*sigh*, look down more
			position[2] -= 32;
		}
	}

	//Find the desired angles
	vec3_t angles = { 0 };
#else
		if (NPCS.NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			// Look down more
			position[2] -= 32;
		}
	}
#endif

	// Compute desired facing angles
	GetAnglesForDirection(muzzle, position, angles);

	SHR_NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);
	SHR_NPCInfo->desiredPitch = AngleNormalize360(angles[PITCH]);

	// AT-ST enemy wobble behaviour
	if (SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->NPC_class == CLASS_ATST)
	{
#ifdef SP_GAME
		// FIXME: this is kind of dumb, but it was the easiest way to get it to look sort of ok
		NPCInfo->desiredYaw += Q_flrand(-5, 5) + sin(level.time * 0.004f) * 7;
		NPCInfo->desiredPitch += Q_flrand(-2, 2);
	}
	//Face that yaw
	NPC_UpdateAngles(qtrue, qtrue);

	//Find the delta between our goal and our current facing
	const float yawDelta = AngleNormalize360(
		NPCInfo->desiredYaw - SHORT2ANGLE(ucmd.angles[YAW] + client->ps.delta_angles[YAW]));

	//See if we are facing properly
	if (fabs(yawDelta) > VALID_ATTACK_CONE)
		facing = qfalse;

	if (doPitch)
	{
#else
		NPCS.NPCInfo->desiredYaw += flrand(-5.0f, 5.0f) + sin(level.time * 0.004f) * 7.0f;
		NPCS.NPCInfo->desiredPitch += flrand(-2.0f, 2.0f);
	}
	//Face that yaw
	NPC_UpdateAngles(qtrue, qtrue);

	// Compute yaw delta between desired and current
	const float currentYaw =
		SHORT2ANGLE(NPCS.ucmd.angles[YAW] + NPCS.client->ps.delta_angles[YAW]);

	const float yawDelta =
		AngleNormalize360(NPCS.NPCInfo->desiredYaw - currentYaw);

	if (fabs(yawDelta) > VALID_ATTACK_CONE)
	{
		facing = qfalse;
	}

	// Pitch check if requested
	if (doPitch == qtrue)
	{
#endif
		//Find the delta between our goal and our current facing
		const float currentAngles = SHORT2ANGLE(SHR_ucmd.angles[PITCH] + SHR_client->ps.delta_angles[PITCH]);
		const float pitchDelta = SHR_NPCInfo->desiredPitch - currentAngles;

#ifdef SP_GAME
		//See if we are facing properly
		if (fabs(pitchDelta) > VALID_ATTACK_CONE)
			facing = qfalse;
#else
		if (fabs(pitchDelta) > VALID_ATTACK_CONE)
		{
			facing = qfalse;
		}
#endif
	}

	return facing;
	}

/*
-------------------------
NPC_FaceEntity
-------------------------
*/

qboolean NPC_FaceEntity(const gentity_t * ent, const qboolean doPitch)
{
	vec3_t ent_pos = { 0 };

	//Get the positions
	CalcEntitySpot(ent, SPOT_HEAD_LEAN, ent_pos);

	return NPC_FacePosition(ent_pos, doPitch);
}

/*
-------------------------
NPC_FaceEnemy
-------------------------
*/
qboolean NPC_FaceEnemy(const qboolean doPitch)
{
	if (SHR_NPC == NULL)
		return qfalse;

	if (SHR_NPC->enemy == NULL)
		return qfalse;

	return NPC_FaceEntity(SHR_NPC->enemy, doPitch);
}

/*
-------------------------
NPC_ClearLookTarget
-------------------------
*/

void NPC_ClearLookTarget(const gentity_t * self)
{
	if (!self->client)
	{
		return;
	}

#ifndef SP_GAME
	if (self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		//lookTarget is set by and to the monster that's holding you, no other operations can change that
		return;
	}
#endif

	self->client->renderInfo.lookTarget = ENTITYNUM_NONE; //ENTITYNUM_WORLD;
	self->client->renderInfo.lookTargetClearTime = 0;
}

/*
-------------------------
NPC_SetLookTarget
-------------------------
*/
void NPC_SetLookTarget(const gentity_t * self, const int entNum, const int clearTime)
{
	if (!self->client)
	{
		return;
	}

#ifndef SP_GAME
	if (self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		//lookTarget is set by and to the monster that's holding you, no other operations can change that
		return;
	}
#endif

	self->client->renderInfo.lookTarget = entNum;
	self->client->renderInfo.lookTargetClearTime = clearTime;
}

/*
-------------------------
NPC_CheckLookTarget
-------------------------
*/
#ifdef SP_GAME
qboolean NPC_CheckLookTarget(const gentity_t * self)
{
	if (!self || !self->client)
		return qfalse;

	const int lt = self->client->renderInfo.lookTarget;

	// Valid index?
	if (lt < 0 || lt >= ENTITYNUM_WORLD)
		return qfalse;

	gentity_t* target = &g_entities[lt];

	// Target must exist and be in use
	if (!target || !target->inuse)
	{
		NPC_ClearLookTarget(self);
		return qfalse;
	}

	// Timed look target expired
	if (self->client->renderInfo.lookTargetClearTime &&
		self->client->renderInfo.lookTargetClearTime < level.time)
	{
		NPC_ClearLookTarget(self);
		return qfalse;
	}

	// If we have an enemy, always look at them instead of a scripted target
	if (target->client && self->enemy && target != self->enemy)
	{
		NPC_ClearLookTarget(self);
		return qfalse;
	}

	return qtrue;
}
#else
qboolean NPC_CheckLookTarget(const gentity_t * self)
{
	if (self->client)
	{
		if (self->client->renderInfo.lookTarget >= 0 && self->client->renderInfo.lookTarget < ENTITYNUM_WORLD)
		{
			//within valid range
			const int lt = self->client->renderInfo.lookTarget;
			if (lt < 0 ||
				lt >= level.num_entities ||
				!g_entities[lt].inuse)
			{
				// handle invalid look target
				NPC_ClearLookTarget(self);
			}
			else if (self->client->renderInfo.lookTargetClearTime
				&& self->client->renderInfo.lookTargetClearTime < level.time)
			{
				// as SP: a look target with a time ends then (it stayed for good)
				NPC_ClearLookTarget(self);
			}
			else if (g_entities[lt].client && self->enemy && &g_entities[lt] != self->enemy)
			{
				// as SP: in a fight he looks at his enemy, not at somebody else
				NPC_ClearLookTarget(self);
			}
			else
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}
#endif

/*
-------------------------
NPC_CheckCharmed
-------------------------
*/

void G_CheckCharmed(gentity_t * self)
{
#ifdef SP_GAME
	if (self
		&& self->client
		&& self->NPC
		&& (self->client->playerTeam == TEAM_PLAYER
			// (2026-12-22) somebody charmed onto the other side (by a player who fights on it) stayed there for good. Not an
			// NPC that has charmedTime for good: a cultist destroyer
			|| self->client->playerTeam == TEAM_ENEMY && self->NPC->charmedTime < Q3_INFINITE)
		&& self->NPC->charmedTime
		&& (self->NPC->charmedTime < level.time || self->health <= 0))
	{
#else
	if (self
		&& self->client
		&& (self->client->playerTeam == NPCTEAM_PLAYER
			// (a Jedi charmed by the players of a mission on the other side, 2026-12-21; not an NPC of that side that has
			// charmedTime for good: a cultist destroyer)
			|| level.gametype == GT_SINGLE_PLAYER && self->NPC && self->NPC->charmedTime < Q3_INFINITE
			&& (int)self->client->playerTeam == G_MissionSideTeam())
		&& self->NPC
		&& self->NPC->charmedTime
		&& (self->NPC->charmedTime < level.time || self->health <= 0))
	{
#endif
		//we were charmed, set us back!
		//NOTE: presumptions here...
		const team_t savTeam = (team_t)self->client->enemyTeam;
		self->client->enemyTeam = self->client->playerTeam;
#ifdef SP_GAME
		self->client->playerTeam = savTeam;
#else
		self->client->playerTeam = (npcteam_t)savTeam;
#endif
		self->client->leader = NULL;
		self->NPC->charmedTime = 0;
		if (self->health > 0)
		{
			if (self->NPC->tempBehavior == BS_FOLLOW_LEADER)
			{
				self->NPC->tempBehavior = BS_DEFAULT;
			}
			G_ClearEnemy(self);
			//say something to let player know you've snapped out of it
			G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
		}
	}
	}

#ifdef SP_GAME
/*
-------------------------
G_FearSides / G_CheckFeared

(2026-12-23) Force Fear makes an NPC a lone fighter against everybody for as long as it lasts (wp_saber.cpp ForceFear).
Nothing kept the sides he had, and G_CheckCharmed only turns back who fights for the player's or the enemy's side: he
stayed everybody's foe for good. The sides are kept now (in the saved game too) and he gets them back when the fear is
over. Asked in NPC_Think for every NPC: the saber users and others with an AI of their own do not ask G_CheckCharmed.
-------------------------
*/
void G_FearSides(gentity_t * self)
{
	if (!self || !self->client || !self->NPC || self->NPC->fearedPlayerTeam)
	{
		return; // (feared again: the sides from before the first time)
	}
	team_t playerTeam = self->client->playerTeam;
	team_t enemyTeam = self->client->enemyTeam;
	if (self->NPC->charmedTime && self->NPC->charmedTime < Q3_INFINITE
		&& (playerTeam == TEAM_PLAYER || playerTeam == TEAM_ENEMY))
	{
		// charmed by a mind trick just now: his own sides are the other way round, and the fear ends the charm
		playerTeam = self->client->enemyTeam;
		enemyTeam = self->client->playerTeam;
	}
	self->NPC->fearedPlayerTeam = playerTeam + 1;
	self->NPC->fearedEnemyTeam = enemyTeam + 1;
}

void G_CheckFeared(gentity_t * self)
{
	if (!self || !self->client || !self->NPC || !self->NPC->fearedPlayerTeam
		|| self->NPC->charmedTime > level.time && self->health > 0)
	{
		return;
	}
	const team_t playerTeam = static_cast<team_t>(self->NPC->fearedPlayerTeam - 1);
	const team_t enemyTeam = static_cast<team_t>(self->NPC->fearedEnemyTeam - 1);
	self->NPC->fearedPlayerTeam = 0;
	self->NPC->fearedEnemyTeam = 0;
	self->NPC->charmedTime = 0;
	// (a side that a script gave him in the meantime stays. Not asked about the enemy side: whom he fought while he was
	// afraid changed it, NPC_CheckEnemy)
	if (self->client->playerTeam == TEAM_SOLO || self->client->playerTeam == TEAM_FREE)
	{
		self->client->playerTeam = playerTeam;
		self->client->enemyTeam = enemyTeam;
	}
	if (self->client->leader && self->client->leader->client
		&& self->client->leader->client->playerTeam != self->client->playerTeam)
	{
		// somebody tricked his mind while he was afraid: he does not follow him any more
		self->client->leader = nullptr;
		if (self->NPC->tempBehavior == BS_FOLLOW_LEADER)
		{
			self->NPC->tempBehavior = BS_DEFAULT;
		}
	}
	if (self->health <= 0)
	{
		return;
	}
	G_ClearEnemy(self);
	// his comrades fought him: nobody drops an enemy because he is on his own side again
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		if (other->inuse && other->NPC && other->client && other->enemy == self
			&& other->client->playerTeam == self->client->playerTeam)
		{
			G_ClearEnemy(other);
		}
	}
	G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 2000);
}

void G_GetBoltPosition(gentity_t * self, const int bolt_index, vec3_t pos, const int modelIndex = 0)
{
	if (!self || !self->ghoul2.size())
	{
		return;
	}
	mdxaBone_t boltMatrix = { 0 };
	const vec3_t angles = { 0, self->currentAngles[YAW], 0 };

	gi.G2API_GetBoltMatrix(self->ghoul2, modelIndex,
		bolt_index,
		&boltMatrix, angles, self->currentOrigin, cg.time ? cg.time : level.time,
		nullptr, self->s.modelScale);
	if (pos)
	{
		vec3_t result = { 0 };
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, result);
		VectorCopy(result, pos);
	}
}
#else
void G_GetBoltPosition(gentity_t * self, const int bolt_index, vec3_t pos, const int modelIndex)
{
	mdxaBone_t boltMatrix = { 0 };
	vec3_t angles = { 0 };

	if (!self || !self->inuse)
	{
		return;
	}

	if (self->client)
	{
		//clients don't actually even keep r.currentAngles maintained
		VectorSet(angles, 0, self->client->ps.viewangles[YAW], 0);
	}
	else
	{
		VectorSet(angles, 0, self->r.currentAngles[YAW], 0);
	}

	if (/*!self || ...haha (sorry, i'm tired)*/ !self->ghoul2)
	{
		return;
	}

	trap->G2API_GetBoltMatrix(self->ghoul2, modelIndex,
		bolt_index,
		&boltMatrix, angles, self->r.currentOrigin, level.time,
		NULL, self->modelScale);
	if (pos)
	{
		vec3_t result = { 0 };
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, result);
		VectorCopy(result, pos);
	}
}
#endif

float NPC_EntRangeFromBolt(const gentity_t * targEnt, const int bolt_index)
{
	vec3_t org = { 0.0f };

	if (!targEnt)
	{
		return Q3_INFINITE;
	}

	G_GetBoltPosition(SHR_NPC, bolt_index, org, 0);

	return Distance(targEnt->SHR_currentOrigin, org);
}

float NPC_EnemyRangeFromBolt(const int bolt_index)
{
	return NPC_EntRangeFromBolt(SHR_NPC->enemy, bolt_index);
}

int G_GetEntsNearBolt(gentity_t * self, gentity_t * *radius_ents, const float radius, const int bolt_index, vec3_t bolt_org)
{
	vec3_t mins = { 0 }, maxs = { 0 };

	//get my handRBolt's position
	vec3_t org = { 0.0f };

	G_GetBoltPosition(self, bolt_index, org, 0);

	VectorCopy(org, bolt_org);

	//Setup the bbox to search in
	for (int i = 0; i < 3; i++)
	{
		mins[i] = bolt_org[i] - radius;
		maxs[i] = bolt_org[i] + radius;
	}

	//Get the number of entities in a given space
#ifdef SP_GAME
	return gi.EntitiesInBox(mins, maxs, radius_ents, 128);
#else
	int ent_nums[128] = { 0 };
	const int num_ents = trap->EntitiesInBox(mins, maxs, ent_nums, 128);
	for (int i = 0; i < num_ents; i++)
	{
		radius_ents[i] = &g_entities[ent_nums[i]];
	}
	return num_ents;
#endif
}

int NPC_GetEntsNearBolt(gentity_t * *radius_ents, const float radius, const int bolt_index, vec3_t bolt_org)
{
	return G_GetEntsNearBolt(SHR_NPC, radius_ents, radius, bolt_index, bolt_org);
}
#ifdef SP_GAME

qboolean rocket_trooper_player(const gentity_t * self)
{
	if (self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self))
	{
		if (self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif

qboolean JET_Flying(const gentity_t * self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
		NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL || self->client->NPC_class ==
		CLASS_ROCKETTROOPER && rocket_trooper_player(self))
	{
		return Boba_Flying(self);
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER && !rocket_trooper_player(self))
	{
		return RT_Flying(self);
	}
	return qfalse;
}

extern void PM_JetpackTakeOff(gentity_t * ent);
#else
	if (self->client->NPC_class == CLASS_BOBAFETT)
	{
		return Boba_Flying(self);
	}
	if (self->client->NPC_class == CLASS_MANDALORIAN
		|| self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL) // (MD SP)
	{
		return Boba_Flying(self);
	}
	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return Boba_Flying(self);
	}
	return qfalse;
}
#endif

void JET_FlyStart(gentity_t * self)
{
	if (!self || !self->client)
	{
		return;
	}
	self->lastInAirTime = level.time;
#ifdef SP_GAME
	const qboolean was_flying = JET_Flying(self);

	if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
		NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL || self->client->NPC_class ==
		CLASS_ROCKETTROOPER && rocket_trooper_player(self))
	{
		Boba_FlyStart(self);
	}
	else if (self->client->NPC_class == CLASS_ROCKETTROOPER && !rocket_trooper_player(self))
	{
		RT_FlyStart(self);
	}
	else
	{
		//
	}
	if (!was_flying && JET_Flying(self))
	{
		// (DH 2026-12-06) the Battlefront 2 take-off (bg_pmove.cpp)
		PM_JetpackTakeOff(self);
	}
}

void jet_fly_stop(gentity_t * self)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->client->NPC_class == CLASS_BOBAFETT ||
		self->client->NPC_class == CLASS_MANDALORIAN ||
		self->client->NPC_class == CLASS_JANGO ||
		self->client->NPC_class == CLASS_JANGODUAL ||
		self->client->NPC_class == CLASS_ROCKETTROOPER && rocket_trooper_player(self))
	{
		Boba_FlyStop(self);
	}
	else if (self->client->NPC_class == CLASS_ROCKETTROOPER && !rocket_trooper_player(self))
	{
		RT_FlyStop(self);
	}
	else
	{
		Boba_FlyStop(self);
	}
}
#else
	if (self->client->NPC_class == CLASS_BOBAFETT)
	{
		Boba_FlyStart(self);
	}
	else if (self->client->NPC_class == CLASS_MANDALORIAN
		|| self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL) // (MD SP)
	{
		Boba_FlyStart(self);
	}
	else if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		const qboolean was_flying = RT_Flying(self);

		RT_FlyStart(self); // as SP: the rocket trooper's own jets (his sounds, no time limit)

		if (!was_flying && RT_Flying(self))
		{
			Jetpack_TakeOffClip(self);
		}
	}
}

void jet_fly_stop(gentity_t * self)
{
	if (!self || !self->client)
	{
		return;
	}
	if (self->client->NPC_class == CLASS_BOBAFETT)
	{
		Boba_FlyStop(self);
	}
	else if (self->client->NPC_class == CLASS_MANDALORIAN
		|| self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL) // (MD SP)
	{
		Boba_FlyStop(self);
	}
	else if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		RT_FlyStop(self); // as SP: his own jets
	}
}
#endif

void NPC_SetSurfaceOnOff(gentity_t * ent, const char* surfaceName, qboolean turnOn)
{
#ifdef SP_GAME
	if (!ent || ent->ghoul2.size() == 0)
		return;

	CGhoul2Info* g2 = &ent->ghoul2[ent->playerModel];
	if (!g2)
		return;

	// Validate surface exists (3 args: g2, name, flags)
	// flags = 0 (no special behaviour)
	if (!gi.G2API_GetSurfaceIndex(g2, surfaceName))
		return;

	// Toggle surface (3 args: g2, name, flags)
	if (turnOn)
	{
		gi.G2API_SetSurfaceOnOff(g2, surfaceName, 0);  // ON = flags = 0
	}
	else
	{
		gi.G2API_SetSurfaceOnOff(g2, surfaceName, G2SURFACEFLAG_OFF);  // OFF flag
	}

	// Update model index for renderer
	g2->mModelindex = ent->s.modelindex;
}
#else
	int i = 0;
	qboolean g2 = qfalse;

	while (i < BG_NUM_TOGGLEABLE_SURFACES && bgToggleableSurfaces[i])
	{
		if (!Q_stricmp(surfaceName, bgToggleableSurfaces[i]))
		{
			//got it
			g2 = qtrue;
			break;
		}
		i++;
	}

	if (!g2)
	{
		Com_Printf("WARNING: Tried to toggle NPC surface that isn't in toggleable surface list (%s)\n", surfaceName);
		return;
	}

	if (turnOn == TURN_ON)
	{
		//Make sure the entitystate values reflect this surface as on now.
		ent->s.surfacesOn |= 1 << i;
		ent->s.surfacesOff &= ~(1 << i);
	}
	else
	{
		//Otherwise make sure they're off.
		ent->s.surfacesOn &= ~(1 << i);
		ent->s.surfacesOff |= 1 << i;
	}

	if (!ent->ghoul2)
	{
		return;
	}

	trap->G2API_SetSurfaceOnOff(ent->ghoul2, surfaceName, turnOn);
}

qboolean InPlayersPVS(vec3_t point)
{
	//checks to see if this point is visible to all the players in the game.
	int Counter = 0;

	for (; Counter < level.maxclients; Counter++)
	{
		const gentity_t* checkEnt = &g_entities[Counter];
		if (!checkEnt->inuse || !checkEnt->client
			|| checkEnt->client->pers.connected == CON_DISCONNECTED
			|| checkEnt->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			//this entity isn't going to be seeing anything
			continue;
		}

		if (trap->InPVS(point, checkEnt->client->ps.origin))
		{
			//can be seen
			return qtrue;
		}
	}

	return qfalse;
}
#endif