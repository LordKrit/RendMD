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

#ifdef SP_GAME
#include "game/common_headers.h"

// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file
#include "qcommon/q_shared.h"
#include "game/g_shared.h"
#include "game/bg_local.h"
#include "game/anims.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "ghoul2/ghoul2_gore.h"
#include "game/teams.h"
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include "game/bg_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include <cassert>
#include <rd-common/mdx_format.h>
#include <cmath>
#include "game/b_local.h"
#include <cgame/cg_local.h>
#include <cgame/cg_camera.h>
#include "game/statindex.h"
#include "game/g_functions.h"
#include "game/weapons.h"

// Animation style flags of the player (copy of bg_pmove.cpp PM_Animationstyletable; the builders are
// kept per file on purpose until they are unified)
static animFlags_t PANG_Animationstyletable(const pmove_t* pm)
{
	animFlags_t flags{};
	if (!pm || !pm->gent || !pm->gent->client)
	{
		Com_Printf("PANG_Animationstyletable: pm or pm->gent->client is null\n");
		return flags;
	}

	const int style = pm->gent->client->animationstyle;

	// Helper macro: match either client style or cvar override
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
extern qboolean PM_InKnockDownNoGetup(const playerState_t* ps);
extern qboolean PM_BlockAnim(int anim);
extern qboolean PM_BlockHoldAnim(int anim);
extern qboolean PM_BlockDualAnim(int anim);
extern qboolean PM_BlockHoldDualAnim(int anim);
extern qboolean PM_BlockStaffAnim(int anim);
extern qboolean PM_BlockHoldStaffAnim(int anim);

extern qboolean cg_usingInFrontOf;

void BG_G2SetBoneAngles(const centity_t* cent, const int boneIndex, const vec3_t angles, const int flags,
	const Eorientations up, const Eorientations right, const Eorientations forward,
	qhandle_t* model_list)
{
	if (boneIndex != -1)
	{
		gi.G2API_SetBoneAnglesIndex(&cent->gent->ghoul2[0], boneIndex, angles, flags, up, right, forward, model_list,
			0,
			0);
	}
}

qboolean PM_LockAngles(gentity_t* ent, usercmd_t* ucmd)
{
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, ent->client->ps.viewangles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAnglesToGripper(gentity_t* ent, usercmd_t* ucmd)
{
	if ((ent->client->ps.eFlags & EF_FORCE_GRIPPED
		|| ent->client->ps.eFlags & EF_FORCE_DRAINED
		|| ent->client->ps.eFlags & EF_FORCE_GRASPED)
		&& ent->enemy)
	{
		vec3_t dir = {}, angles = {};

		VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, dir);
		vectoangles(dir, angles);
		angles[PITCH] = AngleNormalize180(angles[PITCH]);
		angles[YAW] = AngleNormalize180(angles[YAW]);
		if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
		{
			//don't clamp angles when looking through a viewEntity
			SetClientViewAngle(ent, angles);
		}
		ucmd->angles[PITCH] = ANGLE2SHORT(angles[PITCH]) - ent->client->ps.delta_angles[PITCH];
		ucmd->angles[YAW] = ANGLE2SHORT(angles[YAW]) - ent->client->ps.delta_angles[YAW];
		return qtrue;
	}
	return qfalse;
}

// Original Jedi Academy wall run, used for Force Levitation levels 0-2.
// Fallen Order wall run (PM_AdjustAngleForWallRun) is only used at Levitation 3.
static qboolean PM_AdjustAngleForWallRunold(gentity_t* ent, usercmd_t* ucmd, const qboolean doMove)
{
	if ((ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT || ent->client->ps.legsAnim == BOTH_WALL_RUN_LEFT)
		&& ent->client->ps.legsAnimTimer > 500)
	{//wall-running and not at end of anim
#else
#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"
#include "ghoul2/G2.h"
#ifdef _CGAME
#include "cgame/cg_local.h"
#else
#include "game/g_local.h"
#endif
#include "game/surfaceflags.h"
#include <assert.h>
#include <qcommon/q_math.h>
#include "game/teams.h"
#include <qcommon/q_platform.h>
#include "game/anims.h"
#include <stdlib.h>
#include <math.h>
#include "game/bg_weapons.h"
#define	JUMP_OFF_WALL_SPEED	200.0f
extern float BG_ForceWallJumpStrength(void);
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean BG_UnrestrainedPitchRoll(const playerState_t * ps, const Vehicle_t * p_veh);
extern qboolean PM_BlockAnim(const int anim);
extern qboolean PM_BlockDualAnim(const int anim);
extern qboolean PM_BlockHoldAnim(const int anim);
extern qboolean PM_BlockHoldDualAnim(const int anim);
extern qboolean PM_BlockHoldStaffAnim(const int anim);
extern qboolean PM_BlockStaffAnim(const int anim);
static qboolean PM_DodgeLeanFirst(const playerState_t * ps, const usercmd_t * cmd);
static qboolean PM_StateInEmplacedChair(const playerState_t * ps);
static qboolean PM_WallRunCanMove(const playerState_t * ps);
extern float forceJumpStrength[NUM_FORCE_POWER_LEVELS];
extern bgEntity_t* pm_entVeh;

// Original Jedi Academy wall run, used for Force Levitation levels 0-2.
// Uses the SP movement (pull to wall + forward push) so MP plays the same as SP.
// Fallen Order wall run (PM_AdjustAngleForWallRun) is only used at Levitation 3.
#ifdef _CGAME
static qboolean PM_AdjustAngleForWallRunold(playerState_t * ent, usercmd_t * ucmd, const qboolean doMove)
{
	if ((ent->legsAnim == BOTH_WALL_RUN_RIGHT || ent->legsAnim == BOTH_WALL_RUN_LEFT) && ent->legsTimer > 500)
	{//wall-running and not at end of anim
#else
static qboolean PM_AdjustAngleForWallRunold(playerState_t * ps, usercmd_t * ucmd, const qboolean doMove)
{
	if ((ps->legsAnim == BOTH_WALL_RUN_RIGHT || ps->legsAnim == BOTH_WALL_RUN_LEFT) && ps->legsTimer > 500)
	{//wall-running and not at end of anim
#endif
#endif
		//stick to wall, if there is one
		vec3_t fwd = { 0 }, rt = { 0 }, trace_to = { 0 };
#ifdef _GAME
		const vec3_t fwd_angles = { 0, ps->viewangles[YAW], 0 };
		const vec3_t maxs = { ps->maxs[0], ps->maxs[1], 24 };
		const vec3_t mins = { ps->mins[0], ps->mins[1], 0 };
#else
#ifdef SP_GAME
		const vec3_t fwd_angles = { 0, ent->client->ps.viewangles[YAW], 0 };
#else
		const vec3_t fwd_angles = { 0, ent->viewangles[YAW], 0 };
#endif
		const vec3_t maxs = { ent->maxs[0], ent->maxs[1], 24 };
		const vec3_t mins = { ent->mins[0], ent->mins[1], 0 };
#endif
		trace_t trace;
		float dist = 0.0f, yaw_adjust = 0.0f;

		AngleVectors(fwd_angles, fwd, rt, NULL);

#ifdef SP_GAME
		if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
		{
#elif defined(_CGAME)
		if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
		{
#else
		if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
		{
#endif
			dist = 128.0f;
			yaw_adjust = -90.0f;
		}
		else
		{
			dist = -128.0f;
			yaw_adjust = 90.0f;
		}
#ifdef SP_GAME
		VectorMA(ent->currentOrigin, dist, rt, trace_to);
		gi.trace(&trace, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#elif defined(_CGAME)
		VectorMA(ent->origin, dist, rt, trace_to);
		pm->trace(&trace, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);
#else
		VectorMA(ps->origin, dist, rt, trace_to);
		pm->trace(&trace, ps->origin, mins, maxs, trace_to, ps->clientNum, MASK_PLAYERSOLID);
#endif

		if (trace.fraction < 1.0f
			&& (trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			trace_t trace2;
			vec3_t trace_to2 = { 0 };
			vec3_t wallRunFwd = { 0 }, wallRunAngles = { 0 };

			wallRunAngles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			AngleVectors(wallRunAngles, wallRunFwd, NULL, NULL);

#ifdef SP_GAME
			VectorMA(ent->currentOrigin, 32.0f, wallRunFwd, trace_to2);
			gi.trace(&trace2, ent->currentOrigin, mins, maxs, trace_to2, ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#elif defined(_CGAME)
			VectorMA(ent->origin, 32.0f, wallRunFwd, trace_to2);
			pm->trace(&trace2, ent->origin, mins, maxs, trace_to2, ent->clientNum, MASK_PLAYERSOLID);
#else
			VectorMA(ps->origin, 32.0f, wallRunFwd, trace_to2);
			pm->trace(&trace2, ps->origin, mins, maxs, trace_to2, ps->clientNum, MASK_PLAYERSOLID);
#endif
			if (trace2.fraction < 1.0f && DotProduct(trace2.plane.normal, wallRunFwd) <= -0.999f)
			{//wall we can't run on in front of us
				trace.fraction = 1.0f;//just a way to get it to kick us off the wall below
			}
		}

		if (trace.fraction < 1.0f
			&& (trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{//still a vertical wall there
#ifdef SP_GAME
			if ((ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent)) ||
				(!player_locked && !PlayerAffectedByStasis()))
			{
				if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
				{
#elif defined(_CGAME)
			const qboolean canMove = PM_WallRunCanMove(ent);

			if (canMove == qtrue)
			{
				if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
				{
#else
			const qboolean canMove = PM_WallRunCanMove(ps);

			if (canMove == qtrue)
			{
				if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
				{
#endif
					ucmd->rightmove = 127;
				}
				else
				{
					ucmd->rightmove = -127;
				}
			}
			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}
#ifdef SP_GAME
			if (ent->NPC)
			{//invalid now
				VectorClear(ent->client->ps.moveDir);
			}
			//make me face perpendicular to the wall
			ent->client->ps.viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];

			if ((ent->s.number && !G_ControlledByPlayer(ent)) ||
				(!player_locked && !PlayerAffectedByStasis()))
			{
				if (doMove == qtrue)
				{
					//push me forward
					float zVel = ent->client->ps.velocity[2];
#else
			//make me face perpendicular to the wall
#ifdef _CGAME
			ent->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			if (ent->viewEntity <= 0 || ent->viewEntity >= ENTITYNUM_WORLD)
			{//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
			}
			ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];
#else
			ps->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			if (ps->viewEntity <= 0 || ps->viewEntity >= ENTITYNUM_WORLD)
			{//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ps, ps->viewangles, ucmd);
			}
			ucmd->angles[YAW] = ANGLE2SHORT(ps->viewangles[YAW]) - ps->delta_angles[YAW];
#endif

			if (canMove == qtrue && doMove == qtrue)
			{
				//push me forward
#ifdef _CGAME
				float zVel = ent->velocity[2];
#else
				float zVel = ps->velocity[2];
#endif
#endif
				if (zVel > forceJumpStrength[FORCE_LEVEL_2] / 2.0f)
				{
					zVel = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
				}
#ifdef SP_GAME
				//pull me toward the wall
				VectorScale(trace.plane.normal, -128.0f, ent->client->ps.velocity);
				if (ent->client->ps.legsAnimTimer > 500)
				{//not at end of anim yet, pushing forward
#elif defined(_CGAME)
				//pull me toward the wall
				VectorScale(trace.plane.normal, -128.0f, ent->velocity);
				if (ent->legsTimer > 500)
				{//not at end of anim yet, pushing forward
#else
				VectorScale(trace.plane.normal, -128.0f, ps->velocity);
				if (ps->legsTimer > 500)
				{//not at end of anim yet, pushing forward
#endif
					float speed = 175.0f;
					if (ucmd->forwardmove < 0)
					{//slower
						speed = 100.0f;
					}
					else if (ucmd->forwardmove > 0)
					{
						speed = 250.0f;//running speed
					}
#ifdef SP_GAME
					VectorMA(ent->client->ps.velocity, speed, fwd, ent->client->ps.velocity);
				}
				ent->client->ps.velocity[2] = zVel;//preserve z velocity
				}
#elif defined(_CGAME)
					VectorMA(ent->velocity, speed, fwd, ent->velocity);
				}
				ent->velocity[2] = zVel;//preserve z velocity
#else
					VectorMA(ps->velocity, speed, fwd, ps->velocity);
			}
				ps->velocity[2] = zVel;//preserve z velocity
#endif
				}
			ucmd->forwardmove = 0;
			return qtrue;
			}
		if (doMove == qtrue)
		{//stop it
#ifdef SP_GAME
			if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ent->client->ps.legsAnim == BOTH_WALL_RUN_LEFT)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
				}
	return qfalse;
			}

qboolean PM_AdjustAngleForWallRun(gentity_t * ent, usercmd_t * ucmd, const qboolean doMove)
{//Jedi Fallen order wall run code, adapted for Jedi Knight: Jedi Academy
	// ----------------------------------------------------------------------
	// Safety:
	// ----------------------------------------------------------------------
	if (!ent || !ent->client)
	{
		Com_Printf("PM_AdjustAngleForWallRun: NULL ent or client\n");
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Force-level-specific wall-run choice
	// ----------------------------------------------------------------------
	const int levitationLevel = ent->client->ps.forcePowerLevel[FP_LEVITATION];

	// Levitation 0-2: original Jedi Academy wall run
	if (((g_SerenityJediEngineMode->integer < 2) || (levitationLevel < FORCE_LEVEL_3)) ||
		(ent->s.number >= MAX_CLIENTS &&
			!G_ControlledByPlayer(ent) &&
			(g_npc_is_smart == nullptr || g_npc_is_smart->integer == 0)))
	{ // Use original wall run for lower levitation levels or non-smart NPCs
#else
#ifdef _CGAME
			if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
			{
#else
			if (ps->legsAnim == BOTH_WALL_RUN_RIGHT)
			{
#endif
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
#ifdef _CGAME
			else if (ent->legsAnim == BOTH_WALL_RUN_LEFT)
			{
#else
			else if (ps->legsAnim == BOTH_WALL_RUN_LEFT)
			{
#endif
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			}
			}
	return qfalse;
	}

qboolean PM_AdjustAngleForWallRun(playerState_t * ent, usercmd_t * ucmd, const qboolean doMove)
{//Jedi Fallen order wall run code, adapted for Jedi Knight: Jedi Academy
	// ----------------------------------------------------------------------
	// Safety:
	// ----------------------------------------------------------------------
	if (!ent)
	{
		Com_Printf("PM_AdjustAngleForWallRun: NULL ps\n");
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Force-level-specific wall-run choice
	// ----------------------------------------------------------------------
	const int levitationLevel = ent->fd.forcePowerLevel[FP_LEVITATION];

	// Levitation 0-2, and NPCs that aren't smart: original Jedi Academy wall run
	if (levitationLevel < FORCE_LEVEL_3
#ifdef _GAME
		|| ent->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() && !g_npc_is_smart.integer
#endif
		)
	{
#endif
		return PM_AdjustAngleForWallRunold(ent, ucmd, doMove);
	}

	// Levitation 3: Fallen Order wall run
	const int minWallRunTime = 50;          // longest usable window
	const float wallRunSpeedBase = 225.0f;  // forward push
	const float wallRunSpeedRun = 300.0f;   // forward push when running

	// ----------------------------------------------------------------------
	// Only operate while wall‑running AND not near end of animation
	// ----------------------------------------------------------------------
#ifdef SP_GAME
	if ((ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT ||
		ent->client->ps.legsAnim == BOTH_WALL_RUN_LEFT) &&
		ent->client->ps.legsAnimTimer > minWallRunTime)
	{
#else
	if ((ent->legsAnim == BOTH_WALL_RUN_RIGHT ||
		ent->legsAnim == BOTH_WALL_RUN_LEFT) &&
		ent->legsTimer > minWallRunTime)
	{
#endif
		//wall-running and not at end of anim
		vec3_t fwd = { 0 }, rt = { 0 }, trace_to = { 0 };
#ifdef SP_GAME
		const vec3_t fwd_angles = { 0, ent->client->ps.viewangles[YAW], 0 };
#else
		const vec3_t fwd_angles = { 0, ent->viewangles[YAW], 0 };
#endif
		const vec3_t maxs = { ent->maxs[0], ent->maxs[1], 24 };
		const vec3_t mins = { ent->mins[0], ent->mins[1], 0 };
		trace_t trace;
		float dist = 0.0f, yaw_adjust = 0.0f;

		AngleVectors(fwd_angles, fwd, rt, NULL);

#ifdef SP_GAME
		if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
		{
#else
		if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
		{
#endif
			dist = 128.0f;
			yaw_adjust = -90.0f;
		}
		else
		{
			dist = -128.0f;
			yaw_adjust = 90.0f;
		}

#ifdef SP_GAME
		VectorMA(ent->currentOrigin, dist, rt, trace_to);

		gi.trace(&trace, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#else
		VectorMA(ent->origin, dist, rt, trace_to);

		pm->trace(&trace, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);
#endif

		// ----------------------------------------------------------------------
		// Check wall validity
		// ----------------------------------------------------------------------
		if (trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			trace_t trace2;
			vec3_t trace_to2 = { 0 };
			vec3_t wallRunFwd = { 0 }, wallRunAngles = { 0 };

			wallRunAngles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			AngleVectors(wallRunAngles, wallRunFwd, NULL, NULL);

#ifdef SP_GAME
			VectorMA(ent->currentOrigin, 32.0f, wallRunFwd, trace_to2);

			gi.trace(&trace2, ent->currentOrigin, mins, maxs, trace_to2, ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#else
			VectorMA(ent->origin, 32.0f, wallRunFwd, trace_to2);

			pm->trace(&trace2, ent->origin, mins, maxs, trace_to2, ent->clientNum, MASK_PLAYERSOLID);
#endif

			if (trace2.fraction < 1.0f &&
				DotProduct(trace2.plane.normal, wallRunFwd) <= -0.999f)
			{
				trace.fraction = 1.0f; //kick off wall
			}
		}

		// ----------------------------------------------------------------------
		// Valid wall found
		// ----------------------------------------------------------------------
		if (trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f))
		{
			//still a vertical wall there
#ifdef SP_GAME
			if ((ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent)) ||
				(!player_locked && !PlayerAffectedByStasis()))
			{
				if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
				{
#else
			if (PM_WallRunCanMove(ent) == qtrue)
			{
				// Maintain right/left movement
				if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
				{
#endif
					ucmd->rightmove = 127;
				}
				else
				{
					ucmd->rightmove = -127;
				}
			}

			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}

#ifdef SP_GAME
			if (ent->NPC)
			{
				VectorClear(ent->client->ps.moveDir);
			}

			//face perpendicular to wall
			ent->client->ps.viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;

			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}

			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];

			// ------------------------------------------------------------------
			// Movement: forward push + wall pull
			// ------------------------------------------------------------------
			if ((ent->s.number && !G_ControlledByPlayer(ent)) ||
				(!player_locked && !PlayerAffectedByStasis()))
			{
				if (doMove == qtrue)
				{
					float zVel = ent->client->ps.velocity[2];
#else
			// Face perpendicular to wall
			ent->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;

			if (ent->viewEntity <= 0 || ent->viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
			}

			ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];

			// ------------------------------------------------------------------
			// Movement: forward push + wall pull
			// ------------------------------------------------------------------
			if (PM_WallRunCanMove(ent) == qtrue)
			{
				if (doMove == qtrue)
				{
					float zVel = ent->velocity[2];
#endif

					if (zVel > forceJumpStrength[FORCE_LEVEL_2] / 2.0f)
					{
						zVel = forceJumpStrength[FORCE_LEVEL_2] / 2.0f;
					}

					// Fallen Order style: hold the height (no falling down the wall), only a slight sink at the end
#ifdef SP_GAME
					if (ent->client->ps.legsAnimTimer - minWallRunTime > WALL_RUN_SINK_TIME)
					{
#else
					if (ent->legsTimer - minWallRunTime > WALL_RUN_SINK_TIME)
					{
#endif
						if (zVel < 0.0f)
						{
							zVel = 0.0f;
						}
					}
					else if (zVel > -WALL_RUN_SINK_SPEED)
					{
						zVel = -WALL_RUN_SINK_SPEED;
					}

					//pull toward wall
#ifdef SP_GAME
					VectorScale(trace.plane.normal, -128.0f, ent->client->ps.velocity);

					if (ent->client->ps.legsAnimTimer > minWallRunTime)
					{
#else
					VectorScale(trace.plane.normal, -128.0f, ent->velocity);

					if (ent->legsTimer > minWallRunTime)
					{
#endif
						//force‑level‑specific forward push
						float speed = wallRunSpeedBase;

						if (ucmd->forwardmove < 0)
						{
							speed = wallRunSpeedBase - 75.0f;
						}
						else if (ucmd->forwardmove > 0)
						{
							speed = wallRunSpeedRun;
						}

#ifdef SP_GAME
						VectorMA(ent->client->ps.velocity, speed, fwd, ent->client->ps.velocity);
					}

					ent->client->ps.velocity[2] = zVel;
#else
						VectorMA(ent->velocity, speed, fwd, ent->velocity);
					}

					ent->velocity[2] = zVel;
#endif
					}
				}

			ucmd->forwardmove = 0;
			return qtrue;
			}

		// ----------------------------------------------------------------------
		// Wall‑run ended → play stop animation
		// ----------------------------------------------------------------------
		if (doMove == qtrue)
		{
#ifdef SP_GAME
			if (ent->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ent->client->ps.legsAnim == BOTH_WALL_RUN_LEFT)
			{
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
			if (ent->legsAnim == BOTH_WALL_RUN_RIGHT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_RIGHT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ent->legsAnim == BOTH_WALL_RUN_LEFT)
			{
				PM_SetAnim(SETANIM_BOTH, BOTH_WALL_RUN_LEFT_STOP,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
			}
			}
		}

	return qfalse;
				}

#ifdef SP_GAME
extern int PM_AnimLength(const int index, const animNumber_t anim);

// Wall-to-wall jump (Fallen Order style): after jumping off a wall-run (the WALL_RUN_*_FLIP), a wall close on the side
// the player flies to starts a new wall-run on it, so wall-runs can be chained across a corridor.
void PM_WallRunChain(gentity_t * ent, const usercmd_t * ucmd)
{
	if (!ent || !ent->client)
	{
		return;
	}

	const int legs_anim = ent->client->ps.legsAnim;
#else
// Wall-to-wall jump (Fallen Order style, as SP PM_WallRunChain): after jumping off a wall-run (the WALL_RUN_*_FLIP),
// a wall close on the side the player flies to starts a new wall-run on it, so wall-runs can be chained.
void PM_WallRunChain(playerState_t * ent, const usercmd_t * ucmd)
{
	const int legs_anim = ent->legsAnim;
#endif
	if (legs_anim != BOTH_WALL_RUN_LEFT_FLIP && legs_anim != BOTH_WALL_RUN_RIGHT_FLIP)
	{
		return;
	}

#ifdef SP_GAME
	if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE
		|| ent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_2
		|| ucmd->forwardmove <= 0)
	{
		return;
	}

	// not while still pushing off the old wall
	const int flip_len = PM_AnimLength(ent->client->clientInfo.animFileIndex, static_cast<animNumber_t>(legs_anim));
	if (ent->client->ps.legsAnimTimer > flip_len - 150)
	{
#else
	if (ent->groundEntityNum != ENTITYNUM_NONE
		|| ent->fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_2
		|| ucmd->forwardmove <= 0)
	{
		return;
	}

	// not while still pushing off the old wall
	if (ent->legsTimer > PM_AnimLength((animNumber_t)legs_anim) - 150)
	{
#endif
		return;
	}

	vec3_t right = { 0 }, trace_to = { 0 };
#ifdef SP_GAME
	const vec3_t fwd_angles = { 0, ent->client->ps.viewangles[YAW], 0 };
#else
	const vec3_t fwd_angles = { 0, ent->viewangles[YAW], 0 };
#endif
	const vec3_t maxs = { ent->maxs[0], ent->maxs[1], 24 };
	const vec3_t mins = { ent->mins[0], ent->mins[1], 0 };
	trace_t trace;

	AngleVectors(fwd_angles, NULL, right, NULL);

	// jumped off a wall on the left = flying to the right, and the other way round
	const qboolean wall_on_right = (qboolean)(legs_anim == BOTH_WALL_RUN_LEFT_FLIP);
#ifdef SP_GAME
	VectorMA(ent->currentOrigin, wall_on_right ? WALL_RUN_CHAIN_DIST : -WALL_RUN_CHAIN_DIST, right, trace_to);

	gi.trace(&trace, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);

	if (trace.fraction < 1.0f && trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, wall_on_right ? BOTH_WALL_RUN_RIGHT : BOTH_WALL_RUN_LEFT,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (ent->client->ps.velocity[2] < 0.0f)
		{
			ent->client->ps.velocity[2] = 0.0f;
		}
		G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
	}
	}

qboolean PM_AdjustAnglesForSpinningFlip(gentity_t * ent, usercmd_t * ucmd, const qboolean angles_only)
{
	float spin_start = 0.0f, spin_end = 0.0f, spin_amt = 0.0f;
	animNumber_t spin_anim = FACE_TALK0;

	if (ent->client->ps.legsAnim == BOTH_JUMPFLIPSTABDOWN)
	{
		spin_anim = BOTH_JUMPFLIPSTABDOWN;
		spin_start = 300.0f; //700.0f;
		spin_end = 1400.0f;
		spin_amt = 180.0f;
	}
	else if (ent->client->ps.legsAnim == BOTH_JUMPFLIPSLASHDOWN1)
	{
		spin_anim = BOTH_JUMPFLIPSLASHDOWN1;
		spin_start = 300.0f; //700.0f;//1500.0f;
		spin_end = 1400.0f; //2300.0f;
		spin_amt = 180.0f;
	}
	else
	{
		if (!angles_only)
		{
			if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
			{
				cg.overrides.active &= ~CG_OVERRIDE_3RD_PERSON_VOF;
				cg.overrides.thirdPersonVertOffset = 0;
			}
		}
		return qfalse;
	}
	const float anim_length = PM_AnimLength(ent->client->clientInfo.animFileIndex, spin_anim);
	const float elapsed_time = anim_length - ent->client->ps.legsAnimTimer;
	//face me
	if (elapsed_time >= spin_start && elapsed_time <= spin_end)
	{
		vec3_t new_angles = {};
		const float spin_length = spin_end - spin_start;
		VectorCopy(ent->client->ps.viewangles, new_angles);
		new_angles[YAW] = ent->angle + spin_amt * (elapsed_time - spin_start) / spin_length;
		if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
		{
			//don't clamp angles when looking through a viewEntity
			SetClientViewAngle(ent, new_angles);
		}
		ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
		ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
		if (angles_only)
		{
			return qtrue;
		}
	}
	else if (angles_only)
	{
		return qfalse;
	}
	//push me
	if (ent->client->ps.legsAnimTimer > 300)
	{
		//haven't landed or reached end of anim yet
		if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent) || !player_locked && !
			PlayerAffectedByStasis())
		{
			vec3_t push_dir = {};
			const vec3_t push_angles = { 0, ent->angle, 0 };
			AngleVectors(push_angles, push_dir, nullptr, nullptr);
			if (DotProduct(ent->client->ps.velocity, push_dir) < 100)
			{
				VectorMA(ent->client->ps.velocity, 10, push_dir, ent->client->ps.velocity);
			}
		}
	}
	//do a dip in the view
	if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		float view_dip = 0.0f;
		if (elapsed_time < anim_length / 2.0f)
		{
			//starting anim
			view_dip = elapsed_time / anim_length * -120.0f;
		}
		else
		{
			//ending anim
			view_dip = (anim_length - elapsed_time) / anim_length * -120.0f;
		}
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_VOF;
		cg.overrides.thirdPersonVertOffset = cg_thirdPersonVertOffset.value + view_dip;
	}
	return qtrue;
}

qboolean PM_AdjustAnglesForBackAttack(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent))
	{
		return qfalse;
	}
	if ((ent->client->ps.saberMove == LS_A_BACK || ent->client->ps.saberMove == LS_A_BACK_CR || ent->client->ps.
		saberMove == LS_A_BACKSTAB)
		&& PM_InAnimForSaberMove(ent->client->ps.torsoAnim, ent->client->ps.saberMove))
	{
		if (ent->client->ps.saberMove != LS_A_BACKSTAB || !ent->enemy || ent->s.number >= MAX_CLIENTS && !
			G_ControlledByPlayer(ent))
		{
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
		}
		else
		{
			//keep player facing away from their enemy
			vec3_t enemy_behind_dir = {};
			VectorSubtract(ent->currentOrigin, ent->enemy->currentOrigin, enemy_behind_dir);
			const float enemy_behind_yaw = AngleNormalize180(vectoyaw(enemy_behind_dir));
			float yaw_error = AngleNormalize180(enemy_behind_yaw - AngleNormalize180(ent->client->ps.viewangles[YAW]));
			if (yaw_error > 1)
			{
				yaw_error = 1;
			}
			else if (yaw_error < -1)
			{
				yaw_error = -1;
			}
			ucmd->angles[YAW] = ANGLE2SHORT(AngleNormalize180(ent->client->ps.viewangles[YAW] + yaw_error)) - ent->
				client
				->ps.delta_angles[YAW];
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
		}
		return qtrue;
	}
	return qfalse;
}

qboolean PM_AdjustAnglesForSaberLock(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.saberLockTime > level.time)
	{
		if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
		{
			//don't clamp angles when looking through a viewEntity
			SetClientViewAngle(ent, ent->client->ps.viewangles);
		}

		ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
		ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
		return qtrue;
	}
	return qfalse;
}

int G_MinGetUpTime(const gentity_t * ent)
{
	// Special animation cases
	if (ent &&
		ent->client &&
		(ent->client->ps.legsAnim == BOTH_PLAYER_PA_3_FLY ||
			ent->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L ||
			ent->client->ps.legsAnim == BOTH_RELEASED))
	{
		return 200;
	}

	// NPC class special cases
	if (ent && ent->client)
	{
		switch (ent->client->NPC_class)
		{
		case CLASS_ALORA:
			return 1000;   // Alora gets up very fast
		case CLASS_STORMTROOPER:
		case CLASS_GUARD:
		case CLASS_STORMCOMMANDO:
			return 100;    // Slow to get up
		default:
			break;
		}
	}

	// Player or player‑controlled entity
	if (ent &&
		ent->client &&
		((ent->s.clientNum < MAX_CLIENTS) || G_ControlledByPlayer(ent)))
	{
		constexpr int get_up_time = PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;

		const int lev = ent->client->ps.forcePowerLevel[FP_LEVITATION];

		if (lev >= FORCE_LEVEL_3)
			return get_up_time + 400;   // 750

		if (lev == FORCE_LEVEL_2)
			return get_up_time + 200;   // 500

		if (lev == FORCE_LEVEL_1)
			return get_up_time + 100;   // 250

		return get_up_time;
	}

	// Default fallback
	return 200;
}

qboolean PM_AdjustAnglesForKnockdown(gentity_t * ent, usercmd_t * ucmd, const qboolean angle_clamp_only)
{
	if (PM_InKnockDown(&ent->client->ps))
	{
		//being knocked down or getting up, can't do anything!
		if (!angle_clamp_only)
		{
			if (!PM_InForceGetUp(&ent->client->ps) && (ent->client->ps.legsAnimTimer > G_MinGetUpTime(ent)
				|| ent->s.number >= MAX_CLIENTS
				|| ent->client->ps.legsAnim == BOTH_GETUP1
				|| ent->client->ps.legsAnim == BOTH_GETUP2
				|| ent->client->ps.legsAnim == BOTH_GETUP3
				|| ent->client->ps.legsAnim == BOTH_GETUP4
				|| ent->client->ps.legsAnim == BOTH_GETUP5))
			{
				//can't get up yet
				ucmd->forwardmove = 0;
				ucmd->rightmove = 0;
			}
			if (ent->NPC)
			{
				VectorClear(ent->client->ps.moveDir);
			}
			//you can jump up out of a knockdown and you get get up into a crouch from a knockdown
			//if (!PM_InForceGetUp(&ent->client->ps) || ent->client->ps.legsAnimTimer > 800 || ent->s.weapon != WP_SABER)
			//{//can only attack if you've started a force-getup and are using the saber
			//	ucmd->buttons = 0;
			//}
			if (ent->health > 0)
			{
				//can only attack if you've started a force-getup and are using the saber
				ucmd->buttons = 0;
			}
		}
		if (!PM_InForceGetUp(&ent->client->ps))
		{
			//can't turn unless in a force getup
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
			return qtrue;
		}
	}
	return qfalse;
}

qboolean PM_AdjustAnglesForDualJumpAttack(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, ent->client->ps.viewangles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAnglesForLongJump(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, ent->client->ps.viewangles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAnglesForGrapple(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, ent->client->ps.viewangles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAngleForWallRunUp(gentity_t * ent, usercmd_t * ucmd, const qboolean doMove)
{
	if (ent->client->ps.legsAnim == BOTH_FORCEWALLRUNFLIP_START)
	{
		//wall-running up
		//stick to wall, if there is one
		vec3_t fwd = {}, trace_to = {};
		const vec3_t fwd_angles = { 0, ent->client->ps.viewangles[YAW], 0 };
		const vec3_t maxs = { ent->maxs[0], ent->maxs[1], 24 };
		const vec3_t mins = { ent->mins[0], ent->mins[1], 0 };
		trace_t trace;
		constexpr float dist = 128;

		AngleVectors(fwd_angles, fwd, nullptr, nullptr);
		VectorMA(ent->currentOrigin, dist, fwd, trace_to);
		gi.trace(&trace, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask,
			static_cast<EG2_Collision>(0), 0);
#else
	VectorMA(ent->origin, wall_on_right ? WALL_RUN_CHAIN_DIST : -WALL_RUN_CHAIN_DIST, right, trace_to);

	pm->trace(&trace, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);

	if (trace.fraction < 1.0f && trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= 0.4f)
	{
		PM_SetAnim(SETANIM_BOTH, wall_on_right ? BOTH_WALL_RUN_RIGHT : BOTH_WALL_RUN_LEFT,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (ent->velocity[2] < 0.0f)
		{
			ent->velocity[2] = 0.0f;
		}
		PM_AddEvent(EV_JUMP);
	}
	}

qboolean PM_AdjustAnglesForKnockdown(playerState_t * ent, usercmd_t * ucmd)
{
	if (PM_InKnockDown(ent))
	{
		//being knocked down or getting up, can't do anything!
		if (!PM_InForceGetUp(ent) && (ent->legsTimer > G_MinGetUpTime(ent)
			|| ent->clientNum >= MAX_CLIENTS
			|| ent->legsAnim == BOTH_GETUP1
			|| ent->legsAnim == BOTH_GETUP2
			|| ent->legsAnim == BOTH_GETUP3
			|| ent->legsAnim == BOTH_GETUP4
			|| ent->legsAnim == BOTH_GETUP5))
		{
			//can't get up yet
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
		}

		if (ent->clientNum >= MAX_CLIENTS)
		{
			VectorClear(ent->moveDir);
		}

		if (!PM_InForceGetUp(ent) || (bg_spMoves || ent->clientNum >= MAX_CLIENTS ||
			(ent->legsTimer > 800 || pm->ps->weapon != WP_SABER) &&
			BG_GetSelfTorsoAnimPoint(ent, pm_entSelf->localAnimIndex) < .9f) && ent->stats[STAT_HEALTH] > 0)
		{
			//can only attack if you've started a force-getup and are using the saber
			ucmd->buttons = 0;
		}
		//allow players to continue to move unless they're actually on lying on the ground.
		if (!PM_InForceGetUp(ent))
		{
			//can't turn unless in a force getup
			if (ent->viewEntity <= 0 || ent->viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->viewangles[PITCH]) - ent->delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];
			return qtrue;
		}
	}
	return qfalse;
}

qboolean PM_AdjustAnglesForLongJump(playerState_t * ent, usercmd_t * ucmd)
{//can't turn
	if (ent->viewEntity <= 0 || ent->viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->viewangles[PITCH]) - ent->delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAngleForWallRunUp(playerState_t * ent, usercmd_t * ucmd, const qboolean doMove)
{
	if (ent->legsAnim == BOTH_FORCEWALLRUNFLIP_START)
	{
		//wall-running up
		//stick to wall, if there is one
		vec3_t fwd = { 0 }, trace_to = { 0 }, mins = { 0 }, maxs = { 0 }, fwdAngles = { 0 };
		trace_t trace;
		const float dist = 128;

		VectorSet(mins, pm->mins[0], pm->mins[1], 0);
		VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24);
		VectorSet(fwdAngles, 0, pm->ps->viewangles[YAW], 0);

		AngleVectors(fwdAngles, fwd, NULL, NULL);
		VectorMA(ent->origin, dist, fwd, trace_to);
		pm->trace(&trace, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);
#endif
		if (trace.fraction > 0.5f)
		{
			//hmm, some room, see if there's a floor right here
			trace_t trace2;
			vec3_t top = { 0 }, bottom = { 0 };
			VectorCopy(trace.endpos, top);
#ifdef SP_GAME
			top[2] += ent->mins[2] * -1 + 4.0f;
			VectorCopy(top, bottom);
			bottom[2] -= 64.0f; //was 32.0f
			gi.trace(&trace2, top, ent->mins, ent->maxs, bottom, ent->s.number, ent->clipmask,
				static_cast<EG2_Collision>(0), 0);
#else
			top[2] += pm->mins[2] * -1 + 4.0f;
			VectorCopy(top, bottom);
			bottom[2] -= 64.0f;
			pm->trace(&trace2, top, pm->mins, pm->maxs, bottom, ent->clientNum, MASK_PLAYERSOLID);
#endif
			if (!trace2.allsolid
				&& !trace2.startsolid
				&& trace2.fraction < 1.0f
				&& trace2.plane.normal[2] > 0.7f) //slope we can stand on
			{
#ifdef SP_GAME
				//cool, do the alt-flip and land on whet ever it is we just scaled up
				VectorScale(fwd, 100, ent->client->ps.velocity);
				ent->client->ps.velocity[2] += 200;
				NPC_SetAnim(ent, SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				ent->client->ps.pm_flags |= PMF_JUMP_HELD;
				ent->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
				ent->client->ps.forcePowersActive |= 1 << FP_LEVITATION;
				G_AddEvent(ent, EV_JUMP, 0);
				ucmd->upmove = 0;
				return qfalse;
			}
		}
		if (ent->client->ps.legsAnimTimer > 0
			&& ucmd->forwardmove > 0
			&& trace.fraction < 1.0f
			&& (trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= MAX_WALL_RUN_Z_NORMAL))
		{
			//still a vertical wall there
			//make sure there's not a ceiling above us!
			trace_t trace2;
			VectorCopy(ent->currentOrigin, trace_to);
			trace_to[2] += 64;
			gi.trace(&trace2, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask,
				static_cast<EG2_Collision>(0), 0);
			if (trace2.fraction < 1.0f)
			{
				//will hit a ceiling, so force jump-off right now
				//NOTE: hits any entity or clip brush in the way, too, not just architecture!
			}
			else
			{
				//all clear, keep going
				//FIXME: don't pull around 90 turns
				//FIXME: simulate stepping up steps here, somehow?
				if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent) || !player_locked && !
					PlayerAffectedByStasis())
				{
					ucmd->forwardmove = 127;
				}
				if (ucmd->upmove < 0)
				{
					ucmd->upmove = 0;
				}
				if (ent->NPC)
				{
					//invalid now
					VectorClear(ent->client->ps.moveDir);
				}
				//make me face the wall
				ent->client->ps.viewangles[YAW] = vectoyaw(trace.plane.normal) + 180;
				if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
				{
					//don't clamp angles when looking through a viewEntity
					SetClientViewAngle(ent, ent->client->ps.viewangles);
				}
				ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
				if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent) || !player_locked && !
					PlayerAffectedByStasis())
				{
					if (doMove)
					{
						//pull me toward the wall
						VectorScale(trace.plane.normal, -128, ent->client->ps.velocity);
						//push me up
						if (ent->client->ps.legsAnimTimer > 200)
						{
							//not at end of anim yet
							constexpr float speed = 300;
							ent->client->ps.velocity[2] = speed; //preserve z velocity
						}
						//pull me toward the wall
						//VectorMA( ent->client->ps.velocity, -128, trace.plane.normal, ent->client->ps.velocity );
					}
				}
				ucmd->forwardmove = 0;
				return qtrue;
			}
		}
		//failed!
		if (doMove)
		{
			//stop it
			VectorScale(fwd, WALL_RUN_UP_BACKFLIP_SPEED, ent->client->ps.velocity);
			ent->client->ps.velocity[2] += 200;
			NPC_SetAnim(ent, SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			ent->client->ps.pm_flags |= PMF_JUMP_HELD;
			ent->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
			ent->client->ps.forcePowersActive |= 1 << FP_LEVITATION;
			G_AddEvent(ent, EV_JUMP, 0);
			ucmd->upmove = 0;
		}
	}
	return qfalse;
}

float G_ForceWallJumpStrength()
{
	return forceJumpStrength[FORCE_LEVEL_3] / 2.5f;
}

qboolean PM_AdjustAngleForWallJump(gentity_t * ent, usercmd_t * ucmd, const qboolean doMove)
{
	if (PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		//Ledge movin'  Let the ledge move function handle it.
		return qfalse;
	}
	if (PM_InReboundJump(ent->client->ps.legsAnim)
		|| PM_InReboundHold(ent->client->ps.legsAnim))
	{
		//hugging wall, getting ready to jump off
		//stick to wall, if there is one
		vec3_t check_dir = {}, trace_to = {};
		const vec3_t fwd_angles = { 0, ent->client->ps.viewangles[YAW], 0 };
		const vec3_t maxs = { ent->maxs[0], ent->maxs[1], 24 };
		const vec3_t mins = { ent->mins[0], ent->mins[1], 0 };
		trace_t trace;
		const float dist = 128;
		float yaw_adjust = 0.0f;
		switch (ent->client->ps.legsAnim)
		{
#else
				//cool, do the alt-flip and land on whetever it is we just scaled up
				VectorScale(fwd, 100, pm->ps->velocity);
				pm->ps->velocity[2] += PM_SPMoves() ? 200 : 400;
				PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->pm_flags |= PMF_JUMP_HELD | PM_LeapFlags();
				PM_AddEvent(EV_JUMP);
				ucmd->upmove = 0;
				return qfalse;
		}
	}

		if ( //ucmd->upmove <= 0 &&
			ent->legsTimer > 0 &&
			ucmd->forwardmove > 0 &&
			trace.fraction < 1.0f &&
			(trace.plane.normal[2] >= 0.0f && trace.plane.normal[2] <= MAX_WALL_RUN_Z_NORMAL))
		{
			//still a vertical wall there
			//make sure there's not a ceiling above us!
			trace_t trace2;
			VectorCopy(ent->origin, trace_to);
			trace_to[2] += 64;
			pm->trace(&trace2, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);
			if (trace2.fraction < 1.0f)
			{
				//will hit a ceiling, so force jump-off right now
				//NOTE: hits any entity or clip brush in the way, too, not just architecture!
			}
			else
			{
				//all clear, keep going
				//FIXME: don't pull around 90 turns
				//FIXME: simulate stepping up steps here, somehow?
				ucmd->forwardmove = 127;
				if (ucmd->upmove < 0)
				{
					ucmd->upmove = 0;
				}
				//make me face the wall
				ent->viewangles[YAW] = vectoyaw(trace.plane.normal) + 180;
				PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
				ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];
				if (1) //aslkfhsakf
				{
					if (doMove)
					{
						//pull me toward the wall
						VectorScale(trace.plane.normal, -128.0f, ent->velocity);
						//push me up
						if (ent->legsTimer > 200)
						{
							//not at end of anim yet
							const float speed = 300;
							ent->velocity[2] = speed; //preserve z velocity
						}
					}
				}
				ucmd->forwardmove = 0;
				return qtrue;
			}
		}
		//failed!
		if (doMove)
		{
			//stop it
			VectorScale(fwd, WALL_RUN_UP_BACKFLIP_SPEED, ent->velocity);
			ent->velocity[2] += 200;
			PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRUNFLIP_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			ent->pm_flags |= PMF_JUMP_HELD | PM_LeapFlags();
			PM_AddEvent(EV_JUMP);
			ucmd->upmove = 0;
		}
}
	return qfalse;
}

qboolean PM_AdjustAngleForWallJump(playerState_t * ent, usercmd_t * ucmd, const qboolean doMove)
{
	if (PM_InLedgeMove(ent->legsAnim))
	{
		//Ledge movin'  Let the ledge move function handle it.
		return qfalse;
	}
	if ((PM_InReboundJump(ent->legsAnim) || PM_InReboundHold(ent->legsAnim))
		&& (PM_InReboundJump(ent->torsoAnim) || PM_InReboundHold(ent->torsoAnim))
		|| pm->ps->pm_flags & PMF_STUCK_TO_WALL)
	{
		//hugging wall, getting ready to jump off
		//stick to wall, if there is one
		vec3_t check_dir = { 0 }, trace_to = { 0 }, mins = { 0 }, maxs = { 0 }, fwd_angles = { 0 };
		trace_t trace;
		const float dist = 128;
		float yaw_adjust = 0.0f;

		VectorSet(mins, pm->mins[0], pm->mins[1], 0);
		VectorSet(maxs, pm->maxs[0], pm->maxs[1], 24);
		VectorSet(fwd_angles, 0, pm->ps->viewangles[YAW], 0);

		switch (ent->legsAnim)
		{
#endif
		case BOTH_FORCEWALLREBOUND_RIGHT:
		case BOTH_FORCEWALLHOLD_RIGHT:
			AngleVectors(fwd_angles, NULL, check_dir, NULL);
			yaw_adjust = -90;
			break;
		case BOTH_FORCEWALLREBOUND_LEFT:
		case BOTH_FORCEWALLHOLD_LEFT:
			AngleVectors(fwd_angles, NULL, check_dir, NULL);
			VectorScale(check_dir, -1, check_dir);
			yaw_adjust = 90;
			break;
		case BOTH_FORCEWALLREBOUND_FORWARD:
		case BOTH_FORCEWALLHOLD_FORWARD:
			AngleVectors(fwd_angles, check_dir, NULL, NULL);
			yaw_adjust = 180;
			break;
		case BOTH_FORCEWALLREBOUND_BACK:
		case BOTH_FORCEWALLHOLD_BACK:
			AngleVectors(fwd_angles, check_dir, NULL, NULL);
			VectorScale(check_dir, -1, check_dir);
			yaw_adjust = 0;
			break;
		default:
			//WTF???
#ifdef SP_GAME
			return qfalse;
		}
		if (ent->client->ps.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
		{
			//uber-skillz
			if (ucmd->upmove > 0)
			{
				//hold on until you let go manually
				if (PM_InReboundHold(ent->client->ps.legsAnim))
				{
					//keep holding
					if (ent->client->ps.legsAnimTimer < 150)
					{
						ent->client->ps.legsAnimTimer = 150;
					}
				}
				else
				{
					//if got to hold part of anim, play hold anim
					if (ent->client->ps.legsAnimTimer <= 300)
					{
						ent->client->ps.SaberDeactivate();
						NPC_SetAnim(ent, SETANIM_BOTH,
							BOTH_FORCEWALLRELEASE_FORWARD + (ent->client->ps.legsAnim -
								BOTH_FORCEWALLHOLD_FORWARD), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 150;
					}
				}
			}
		}
		VectorMA(ent->currentOrigin, dist, check_dir, trace_to);
		gi.trace(&trace, ent->currentOrigin, mins, maxs, trace_to, ent->s.number, ent->clipmask,
			static_cast<EG2_Collision>(0), 0);
		if ( //ucmd->upmove <= 0 &&
			ent->client->ps.legsAnimTimer > 100 &&
			trace.fraction < 1.0f && fabs(trace.plane.normal[2]) <= MAX_WALL_GRAB_SLOPE)
		{
			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}
			if (ent->NPC)
			{
				//invalid now
				VectorClear(ent->client->ps.moveDir);
			}
			//align me to the wall
			ent->client->ps.viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
			if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent) || !player_locked && !
				PlayerAffectedByStasis())
			{
				if (doMove)
				{
					//pull me toward the wall
					VectorScale(trace.plane.normal, -128, ent->client->ps.velocity);
				}
			}
			ucmd->upmove = 0;
			ent->client->ps.pm_flags |= PMF_STUCK_TO_WALL;
			return qtrue;
		}
		if (doMove
			&& ent->client->ps.pm_flags & PMF_STUCK_TO_WALL)
		{
			//jump off
			//push off of it!
			ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
			ent->client->ps.velocity[0] = ent->client->ps.velocity[1] = 0;
			VectorScale(check_dir, -JUMP_OFF_WALL_SPEED, ent->client->ps.velocity);
			ent->client->ps.velocity[2] = G_ForceWallJumpStrength();
			ent->client->ps.pm_flags |= PMF_JUMPING | PMF_JUMP_HELD;
			if (g_SerenityJediEngineMode->integer == 2 && ent->client->ps.forcePowerLevel[FP_LEVITATION] <
				FORCE_LEVEL_3)
			{
				//short burst
				G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
			}
			else
			{
				//holding it
				G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/jump.mp3");
			}
			ent->client->ps.forcePowersActive |= 1 << FP_LEVITATION;
			WP_ForcePowerDrain(ent, FP_LEVITATION, 10);
			if (PM_InReboundHold(ent->client->ps.legsAnim))
			{
				//if was in hold pose, release now
				NPC_SetAnim(ent, SETANIM_BOTH,
					BOTH_FORCEWALLRELEASE_FORWARD + (ent->client->ps.legsAnim - BOTH_FORCEWALLHOLD_FORWARD),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			//no control for half a second
			ent->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			ent->client->ps.pm_time = 500;
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->upmove = 0;
		}
	}
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	return qfalse;
}

qboolean PM_AdjustAnglesForBFKick(gentity_t * self, usercmd_t * ucmd, vec3_t fwd_angs, const qboolean aim_front)
{
	// Large array moved to static to avoid stack overflow
	static gentity_t* entity_list[MAX_GENTITIES];

	if (!self || !self->client)
		return qfalse;

	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t center = {};
	vec3_t v_fwd = {};

	const float radius = (self->maxs[0] * 3.0f) + STAFF_KICK_RANGE + 24.0f;

	float best_dist = Q3_INFINITE;
	float best_dot = -1.1f;
	float best_yaw = Q3_INFINITE;

	// Forward vector from input angles
	AngleVectors(fwd_angs, v_fwd, nullptr, nullptr);

	VectorCopy(self->currentOrigin, center);

	// Build bounding box
	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	// Query entities
	const int num_listed = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	for (int e = 0; e < num_listed; e++)
	{
		gentity_t* ent = entity_list[e];
		if (!ent || ent == self)
			continue;
		if (!ent->inuse || !ent->client)
			continue;
		if (ent->owner == self)
			continue;
		if (ent->client->playerTeam == self->client->playerTeam)
			continue;
		if (PM_InKnockDown(&ent->client->ps))
			continue;

		// Dead too long?
		if (ent->health <= 0 && (level.time - ent->s.time) > 2000)
			continue;

		// Distance check
		vec3_t to_ent = {};
		VectorSubtract(ent->currentOrigin, center, to_ent);
		float dist = VectorNormalize(to_ent);

		if (dist > radius)
			continue;

		// Reverse direction if aiming away
		if (!aim_front)
			VectorScale(to_ent, -1.0f, to_ent);

		float dot = DotProduct(to_ent, v_fwd);
		if (dot < 0.0f)
			continue;

		// Better candidate?
		if (dot > best_dot || (best_dot - dot < 0.25f && dist < best_dist - 8.0f))
		{
			best_dot = dot;
			best_dist = dist;
			best_yaw = vectoyaw(to_ent);
		}
	}

	// If we found someone to aim at
	if (best_yaw != Q3_INFINITE && best_yaw != fwd_angs[YAW])
	{
		AngleNormalize180(best_yaw);
		AngleNormalize180(fwd_angs[YAW]);

		float ang_diff = AngleSubtract(best_yaw, fwd_angs[YAW]);
		AngleNormalize180(ang_diff);

		// Smooth turning
		if (fabs(ang_diff) <= 3.0f)
			self->client->ps.viewangles[YAW] = best_yaw;
		else if (ang_diff > 0.0f)
			self->client->ps.viewangles[YAW] += 3.0f;
		else
			self->client->ps.viewangles[YAW] -= 3.0f;

		// Apply angle unless using a viewEntity
		if (self->client->ps.viewEntity <= 0 || self->client->ps.viewEntity >= ENTITYNUM_WORLD)
			SetClientViewAngle(self, self->client->ps.viewangles);

		ucmd->angles[YAW] =
			ANGLE2SHORT(self->client->ps.viewangles[YAW]) -
			self->client->ps.delta_angles[YAW];

		return qtrue;
	}

	// No target found — lock current angles
	if (self->client->ps.viewEntity <= 0 || self->client->ps.viewEntity >= ENTITYNUM_WORLD)
		SetClientViewAngle(self, self->client->ps.viewangles);

	ucmd->angles[YAW] =
		ANGLE2SHORT(self->client->ps.viewangles[YAW]) -
		self->client->ps.delta_angles[YAW];

	return qtrue;
}

qboolean PM_AdjustAnglesForStabDown(gentity_t * ent, usercmd_t * ucmd)
{
	if (PM_StabDownAnim(ent->client->ps.torsoAnim)
		&& ent->client->ps.torsoAnimTimer)
	{
		//lock our angles
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		const float elapsed_time = PM_AnimLength(ent->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ent->client->ps.torsoAnim)) - ent->client->ps
			.
			torsoAnimTimer;
		//FIXME: scale forwardmove by dist from enemy - none if right next to him (so we don't slide off!)
		if (ent->enemy)
		{
			const float dist2_enemy = DistanceHorizontal(ent->enemy->currentOrigin, ent->currentOrigin);
			if (dist2_enemy > ent->enemy->maxs[0] * 1.5f + ent->maxs[0] * 1.5f)
			{
				ent->client->ps.speed = dist2_enemy * 2.0f;
			}
			else
			{
				ent->client->ps.speed = 0;
			}
		}
		else
		{
			ent->client->ps.speed = 150;
		}
		switch (ent->client->ps.legsAnim)
		{
		case BOTH_STABDOWN:
		case BOTH_STABDOWN_WINDU:
			if (elapsed_time >= 300 && elapsed_time < 900)
			{
				//push forward?
				//FIXME: speed!
				ucmd->forwardmove = 127;
			}
			break;
		case BOTH_STABDOWN_STAFF:
			if (elapsed_time > 400 && elapsed_time < 950)
			{
				//push forward?
				//FIXME: speed!
				ucmd->forwardmove = 127;
			}
			break;
		case BOTH_STABDOWN_DUAL:
			if (elapsed_time >= 300 && elapsed_time < 900)
			{
				//push forward?
				//FIXME: speed!
				ucmd->forwardmove = 127;
			}
			break;
		default:;
		}
		VectorClear(ent->client->ps.moveDir);

		if (ent->enemy //still have a valid enemy
			&& ent->enemy->client //who is a client
			&& (PM_InKnockDownNoGetup(&ent->enemy->client->ps) //enemy still on ground
				|| PM_InGetUpNoRoll(&ent->enemy->client->ps))) //or getting straight up
		{
			//aim at the enemy
			vec3_t enemy_dir = {};
			VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, enemy_dir);
			const float enemy_yaw = AngleNormalize180(vectoyaw(enemy_dir));
			float yaw_error = AngleNormalize180(enemy_yaw - AngleNormalize180(ent->client->ps.viewangles[YAW]));
			if (yaw_error > 1)
			{
				yaw_error = 1;
			}
			else if (yaw_error < -1)
			{
				yaw_error = -1;
			}
			ucmd->angles[YAW] = ANGLE2SHORT(AngleNormalize180(ent->client->ps.viewangles[YAW] + yaw_error)) - ent->
				client
				->ps.delta_angles[YAW];
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
		}
		else
		{
			//can't turn
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
		}
		return qtrue;
	}
	return qfalse;
}

qboolean PM_AdjustAnglesForSpinProtect(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.torsoAnim == BOTH_A6_SABERPROTECT)
	{
		//in the dual spin thing
		if (ent->client->ps.torsoAnimTimer)
		{
			//flatten and lock our angles, pull back camera
			//FIXME: lerp this
			ent->client->ps.viewangles[PITCH] = 0;
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, ent->client->ps.viewangles);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
			return qtrue;
		}
	}
	return qfalse;
}

qboolean PM_AdjustAnglesForWallRunUpFlipAlt(gentity_t * ent, usercmd_t * ucmd)
{
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, ent->client->ps.viewangles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(ent->client->ps.viewangles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(ent->client->ps.viewangles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean PM_AdjustAnglesForHeldByMonster(gentity_t * ent, const gentity_t * monster, usercmd_t * ucmd)
{
	vec3_t new_view_angles = {};
	if (!monster || !monster->client)
	{
		return qfalse;
	}
	VectorScale(monster->client->ps.viewangles, -1, new_view_angles);
	if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
	{
		//don't clamp angles when looking through a viewEntity
		SetClientViewAngle(ent, new_view_angles);
	}
	ucmd->angles[PITCH] = ANGLE2SHORT(new_view_angles[PITCH]) - ent->client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(new_view_angles[YAW]) - ent->client->ps.delta_angles[YAW];
	return qtrue;
}

qboolean G_OkayToLean(const playerState_t * ps, const usercmd_t * cmd, const qboolean interruptOkay)
{
	if ((ps->clientNum < MAX_CLIENTS || G_ControlledByPlayer(&g_entities[ps->clientNum])) //player
		&& ps->groundEntityNum != ENTITYNUM_NONE //on ground
		&& (interruptOkay //okay to interrupt a lean
			&& !PM_CrouchAnim(ps->legsAnim)
			&& PM_DodgeAnim(ps->torsoAnim)
			|| PM_BlockAnim(ps->torsoAnim) || PM_BlockDualAnim(ps->torsoAnim) || PM_BlockStaffAnim(ps->torsoAnim)
			|| PM_MeleeblockAnim(ps->torsoAnim) //already leaning (as SJE: melee block stance)
			|| !ps->weaponTime //not attacking or being prevented from attacking
			&& !ps->legsAnimTimer //not in any held legs anim
			&& !ps->torsoAnimTimer) //not in any held torso anim
		&& !(cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_USE_FORCE | BUTTON_DASH
			| BUTTON_FORCE_DRAIN | BUTTON_FORCEGRIP | BUTTON_REPULSE | BUTTON_FORCEGRASP)) //not trying to attack
		&& !(ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
		&& VectorCompare(ps->velocity, vec3_origin) //not moving
		&& !cg_usingInFrontOf) //use button wouldn't be used for anything else
	{
		return qtrue;
	}
	return qfalse;
}
#else
			pm->ps->pm_flags &= ~PMF_STUCK_TO_WALL;
			return qfalse;
}
		if (pm->ps->fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1) //must have force jump to hold walls
		{
			//uber-skillz
			if (ucmd->upmove > 0)
			{
				//hold on until you let go manually
				if (PM_InReboundHold(ent->legsAnim))
				{
					//keep holding
					if (ent->legsTimer < 150)
					{
						ent->legsTimer = 150;
					}
				}
				else
				{
					//if got to hold part of anim, play hold anim
					if (ent->legsTimer <= 300)
					{
						ent->saberHolstered = 2;
						PM_SetAnim(
							SETANIM_BOTH, BOTH_FORCEWALLRELEASE_FORWARD + (ent->legsAnim - BOTH_FORCEWALLHOLD_FORWARD),
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						ent->legsTimer = ent->torsoTimer = 150;
					}
				}
			}
		}
		VectorMA(ent->origin, dist, check_dir, trace_to);
		pm->trace(&trace, ent->origin, mins, maxs, trace_to, ent->clientNum, MASK_PLAYERSOLID);
		if (ent->legsTimer > 100 &&
			trace.fraction < 1.0f &&
			fabs(trace.plane.normal[2]) <= 0.2f)
		{
			//still a vertical wall there
			if (ucmd->upmove < 0)
			{
				ucmd->upmove = 0;
			}
			//align me to the wall
			ent->viewangles[YAW] = vectoyaw(trace.plane.normal) + yaw_adjust;
			PM_SetPMViewAngle(ent, ent->viewangles, ucmd);
			ucmd->angles[YAW] = ANGLE2SHORT(ent->viewangles[YAW]) - ent->delta_angles[YAW];
			if (1)
			{
				if (doMove)
				{
					//pull me toward the wall
					VectorScale(trace.plane.normal, -128.0f, ent->velocity);
				}
			}
			ucmd->upmove = 0;
			ent->pm_flags |= PMF_STUCK_TO_WALL;
			return qtrue;
		}
		if (doMove
			&& ent->pm_flags & PMF_STUCK_TO_WALL)
		{
			//jump off
			//push off of it!
			ent->pm_flags &= ~PMF_STUCK_TO_WALL;
			ent->velocity[0] = ent->velocity[1] = 0;
			VectorScale(check_dir, -JUMP_OFF_WALL_SPEED, ent->velocity);
			ent->velocity[2] = BG_ForceWallJumpStrength();
			ent->pm_flags |= PMF_JUMPING | PMF_JUMP_HELD;
			ent->fd.forceJumpSound = 1; //this is a stupid thing, i should fix it.
			if (!PM_SPMoves() && ent->origin[2] < ent->fd.forceJumpZStart)
			{
				ent->fd.forceJumpZStart = ent->origin[2];
			}
			//FIXME do I need this?

			WP_ForcePowerDrain(ent, FP_LEVITATION, 10);
			//no control for half a second
			ent->pm_flags |= PMF_TIME_KNOCKBACK;
			ent->pm_time = 500;
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->upmove = PM_SPMoves() ? 0 : 127; // (SP: the key doesn't carry him any higher)

			if (PM_InReboundHold(ent->legsAnim))
			{
				//if was in hold pose, release now
				PM_SetAnim(SETANIM_BOTH, BOTH_FORCEWALLRELEASE_FORWARD + (ent->legsAnim - BOTH_FORCEWALLHOLD_FORWARD),
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
}
	ent->pm_flags &= ~PMF_STUCK_TO_WALL;
	return qfalse;
			}

static qboolean G_OkayToLean(const playerState_t * ps, const usercmd_t * cmd, const qboolean interruptOkay)
{
	if (ps->clientNum < MAX_CLIENTS //player
		&& ps->groundEntityNum != ENTITYNUM_NONE //on ground
		&& (interruptOkay //okay to interrupt a lean
			&& !PM_CrouchAnim(ps->legsAnim)
			&& PM_DodgeAnim(ps->torsoAnim)
			|| PM_BlockAnim(ps->torsoAnim) || PM_BlockDualAnim(ps->torsoAnim) || PM_BlockStaffAnim(ps->torsoAnim)
			|| PM_MeleeblockAnim(ps->torsoAnim) //already leaning
			|| !ps->weaponTime //not attacking or being prevented from attacking
			&& !ps->legsTimer //not in any held legs anim
			&& !ps->torsoTimer) //not in any held torso anim
		&& !(cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_FORCEPOWER |
			BUTTON_DASH | BUTTON_FORCE_DRAIN | BUTTON_FORCEGRIP)) //not trying to attack
		&& !((ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
		&& VectorCompare(ps->velocity, vec3_origin))
	{
		return qtrue;
	}
	return qfalse;
}
#endif

static qboolean G_OkayToDoStandingBlock(const playerState_t * ps, const usercmd_t * uscmd, const qboolean interruptOkay)
{
#ifdef SP_GAME
	if ((ps->clientNum < MAX_CLIENTS || G_ControlledByPlayer(&g_entities[ps->clientNum])) // player
		&& ps->groundEntityNum != ENTITYNUM_NONE // on ground
		&& ((interruptOkay //okay to interrupt a block
			&& !in_camera
			&& !PM_SaberInMassiveBounce(ps->torsoAnim)
			&& !PM_SaberInBashedAnim(ps->torsoAnim)
			&& !PM_InKataAnim(ps->torsoAnim)
			&& (PM_BlockAnim(ps->torsoAnim)
				|| PM_BlockDualAnim(ps->torsoAnim)
				|| PM_BlockStaffAnim(ps->torsoAnim)))
			|| (!ps->weaponTime
				&& !ps->legsAnimTimer
				&& !ps->torsoAnimTimer))
		&& !(uscmd->buttons & (BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_USE_FORCE |
			BUTTON_FORCE_DRAIN | BUTTON_DASH | BUTTON_FORCEGRIP | BUTTON_REPULSE |
			BUTTON_FORCEGRASP | BUTTON_LIGHTNING_STRIKE | BUTTON_PROJECTION))
		&& VectorCompare(ps->velocity, vec3_origin)
		&& !cg_usingInFrontOf)
	{
		return qtrue;
	}

	return qfalse;
}

/*
================
PM_UpdateViewAngles

This can be used as another entry point when only the viewangles
are being updated isntead of a full move

//FIXME: Now that they pmove twice per think, they snap-look really fast
================
*/
void PM_UpdateViewAngles(int saberAnimLevel, playerState_t * ps, usercmd_t * cmd, gentity_t * gent)
{
	short temp = 0;
	float root_pitch = 0, pitch_min = -75, pitch_max = 75, yaw_min = 0, yaw_max = 0, locked_yaw_value = 0;
#else
	if ((ps->clientNum < MAX_CLIENTS) // player
		&& ps->groundEntityNum != ENTITYNUM_NONE // on ground
		&& ((interruptOkay
			&& !in_camera
			&& !PM_SaberInMassiveBounce(ps->torsoAnim)
			&& !PM_SaberInBashedAnim(ps->torsoAnim)
			&& !PM_InKataAnim(ps->torsoAnim)
			&& (PM_BlockAnim(ps->torsoAnim)
				|| PM_BlockDualAnim(ps->torsoAnim)
				|| PM_BlockStaffAnim(ps->torsoAnim)
				|| PM_MeleeblockAnim(ps->torsoAnim)))
			|| (!ps->weaponTime
				&& !ps->legsTimer
				&& !ps->torsoTimer))
		&& !(uscmd->buttons & (BUTTON_ALT_ATTACK | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_DASH | BUTTON_FORCEGRIP))
		&& VectorCompare(ps->velocity, vec3_origin))
	{
		return qtrue;
	}
	return qfalse;
}

void PM_UpdateViewAngles(int saberAnimLevel, playerState_t * ps, const usercmd_t * cmd)
{
	short temp = 0;
#endif
	//just to shut up warnings
	int i = 0;
	vec3_t start = { 0 }, end = { 0 }, tmins = { 0 }, tmaxs = { 0 }, right = { 0 };
	trace_t trace;

#ifdef SP_GAME
	qboolean locked_yaw = qfalse/*, clamped = qfalse*/;

	if (ps->pm_type == PM_INTERMISSION)
	{
#else
	saberInfo_t* saber1 = BG_MySaber(ps->clientNum, 0);

	if (ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPINTERMISSION)
	{
#endif
		return; // no view changes at all
	}

	//TEMP

	if (ps->pm_type != PM_SPECTATOR && ps->stats[STAT_HEALTH] <= 0)
	{
		return; // no view changes at all
	}

#ifdef SP_GAME
	if (ps->stasisTime > level.time)
	{
		return;
	}

	if (ps->stasisJediTime > level.time)
	{
		return;
	}

	if (ps->clientNum != 0 && gent != nullptr && gent->client != nullptr)
	{
		if (gent->client->renderInfo.renderFlags & RF_LOCKEDANGLE)
		{
			pitch_min = 0 - gent->client->renderInfo.headPitchRangeUp - gent->client->renderInfo.torsoPitchRangeUp;
			pitch_max = gent->client->renderInfo.headPitchRangeDown + gent->client->renderInfo.torsoPitchRangeDown;

			yaw_min = 0 - gent->client->renderInfo.headYawRangeLeft - gent->client->renderInfo.torsoYawRangeLeft;
			yaw_max = gent->client->renderInfo.headYawRangeRight + gent->client->renderInfo.torsoYawRangeRight;

			locked_yaw = qtrue;
			locked_yaw_value = gent->client->renderInfo.lockYaw;
		}
		else
		{
			pitch_min = -gent->client->renderInfo.headPitchRangeUp - gent->client->renderInfo.torsoPitchRangeUp;
			pitch_max = gent->client->renderInfo.headPitchRangeDown + gent->client->renderInfo.torsoPitchRangeDown;
		}
	}

	if (ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		// Emplaced guns have different pitch capabilities
		if (gent && gent->owner && gent->owner->e_UseFunc == useF_eweb_use)
		{
			pitch_min = -15;
			pitch_max = 10;
		}
		else
		{
			pitch_min = -35;
			pitch_max = 30;
		}
	}

	// If we're a vehicle, or we're riding a vehicle...?
	if (gent && gent->client && gent->client->NPC_class == CLASS_VEHICLE && gent->m_pVehicle)
	{
		Vehicle_t* p_veh = nullptr;
		p_veh = gent->m_pVehicle;
		// If we're a vehicle...
		if (p_veh->m_pVehicleInfo->Inhabited(p_veh) || p_veh->m_iBoarding != 0 || p_veh->m_pVehicleInfo->type !=
			VH_ANIMAL)
		{
			locked_yaw_value = p_veh->m_vOrientation[YAW];
			yaw_max = yaw_min = 0;
			root_pitch = p_veh->m_vOrientation[PITCH]; //???  what if goes over 90 when add the min/max?
			pitch_max = 0.0f; //p_veh->m_pVehicleInfo->pitchLimit;
			pitch_min = 0.0f; //-pitchMax;
			locked_yaw = qtrue;
		}
		// If we're riding a vehicle...
		else if ((p_veh = G_IsRidingVehicle(gent)) != nullptr)
		{
			if (p_veh->m_pVehicleInfo->type != VH_ANIMAL)
			{
				//animals just turn normally, no clamping
				locked_yaw_value = 0; //gent->owner->client->ps.vehicleAngles[YAW];
				locked_yaw = qtrue;
				yaw_max = p_veh->m_pVehicleInfo->lookYaw;
				yaw_min = -yaw_max;
				if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
					root_pitch = p_veh->m_vOrientation[PITCH];
					//gent->owner->client->ps.vehicleAngles[PITCH];//???  what if goes over 90 when add the min/max?
					pitch_max = p_veh->m_pVehicleInfo->pitchLimit;
					pitch_min = -pitch_max;
				}
				else
				{
					root_pitch = 0;
					//gent->owner->client->ps.vehicleAngles[PITCH];//???  what if goes over 90 when add the min/max?
					pitch_max = p_veh->m_pVehicleInfo->lookPitch;
					pitch_min = -pitch_max;
				}
			}
		}
	}
	else if (gent && gent->client)
	{
		//the pilot of a walker looks up and down as far as its head turns (lookPitch, as in MP). The branch for riders
		//above is never reached - a rider is not a vehicle - and would lock the yaw of every rider if it were.
		const Vehicle_t* riding = G_IsRidingVehicle(gent);
		if (riding && riding->m_pVehicleInfo && riding->m_pVehicleInfo->type == VH_WALKER
			&& riding->m_pVehicleInfo->lookPitch > 0.0f && riding->m_pVehicleInfo->lookPitch < pitch_max)
		{
			pitch_max = riding->m_pVehicleInfo->lookPitch;
			pitch_min = -pitch_max;
		}
	}

	const short pitch_clamp_min = ANGLE2SHORT(root_pitch + pitch_min);
	const short pitch_clamp_max = ANGLE2SHORT(root_pitch + pitch_max);
	const short yaw_clamp_min = ANGLE2SHORT(locked_yaw_value + yaw_min);
	const short yaw_clamp_max = ANGLE2SHORT(locked_yaw_value + yaw_max);
#else
	//don't do any updating during cutscenes
	if (in_camera && ps->clientNum < MAX_CLIENTS)
	{
		return;
	}

	if (ps->stats[STAT_VIEWLOCK])
	{
		short yaw_min = 0;
		//have some sort of lock in place
		if (ps->stats[STAT_VIEWLOCK] & LOCK_UP)
		{
			temp = cmd->angles[PITCH] + ps->delta_angles[PITCH];
			yaw_min = ANGLE2SHORT(ps->viewangles[PITCH]);

			if (temp < yaw_min)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[PITCH] = yaw_min - cmd->angles[PITCH];
			}
		}

		if (ps->stats[STAT_VIEWLOCK] & LOCK_DOWN)
		{
			temp = cmd->angles[PITCH] + ps->delta_angles[PITCH];
			yaw_min = ANGLE2SHORT(ps->viewangles[PITCH]);

			if (temp > yaw_min)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[PITCH] = yaw_min - cmd->angles[PITCH];
			}
		}

		if (ps->stats[STAT_VIEWLOCK] & LOCK_RIGHT)
		{
			temp = cmd->angles[YAW] + ps->delta_angles[YAW];
			yaw_min = ANGLE2SHORT(ps->viewangles[YAW]);

			if (temp < yaw_min)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[YAW] = yaw_min - cmd->angles[YAW];
			}
		}

		if (ps->stats[STAT_VIEWLOCK] & LOCK_LEFT)
		{
			temp = cmd->angles[YAW] + ps->delta_angles[YAW];
			yaw_min = ANGLE2SHORT(ps->viewangles[YAW]);

			if (temp > yaw_min)
			{
				//cancel out the cmd angles with the delta_angles if the resulting sum
				//is in the banned direction
				ps->delta_angles[YAW] = yaw_min - cmd->angles[YAW];
			}
		}
	}

	// circularly clamp the angles with deltas
	const qboolean pitch_clamp_min = PM_StateInEmplacedChair(ps);
#endif

	// circularly clamp the angles with deltas
	for (i = 0; i < 3; i++)
	{
		temp = cmd->angles[i] + ps->delta_angles[i];
#ifdef SP_GAME
		if (i == PITCH)
		{
			//FIXME get this limit from the NPCs stats?
			// don't let the player look up or down more than 90 degrees
			if (temp > pitch_clamp_max)
			{
				ps->delta_angles[i] = pitch_clamp_max - cmd->angles[i] & 0xffff; //& clamp to short
				temp = pitch_clamp_max;
			}
			else if (temp < pitch_clamp_min)
			{
				ps->delta_angles[i] = pitch_clamp_min - cmd->angles[i] & 0xffff; //& clamp to short
				temp = pitch_clamp_min;
			}
		}

		if (i == YAW && locked_yaw)
		{
			//FIXME get this limit from the NPCs stats?
			// don't let the player look up or down more than 90 degrees
			if (temp > yaw_clamp_max)
			{
				ps->delta_angles[i] = yaw_clamp_max - cmd->angles[i] & 0xffff; //& clamp to short
				temp = yaw_clamp_max;
			}
			else if (temp < yaw_clamp_min)
			{
				ps->delta_angles[i] = yaw_clamp_min - cmd->angles[i] & 0xffff; //& clamp to short
				temp = yaw_clamp_min;
#else
		if (pm_entVeh && BG_UnrestrainedPitchRoll(ps, pm_entVeh->m_pVehicle))
		{
			//in a fighter
			if (i == ROLL)
			{
				//get roll from vehicle
				ps->viewangles[ROLL] = pm_entVeh->playerState->viewangles[ROLL];
				continue;
			}
		}
		else
		{
			if (i == PITCH)
			{
				// don't let the player look up or down more than 90 degrees; in an SP emplaced gun chair 35 up and 30
				// down, as SP (bg_pangles.cpp PM_UpdateViewAngles): the chair and he in it pitch with the view
				const short pitch_up = pitch_clamp_min ? (short)(-35.0f * 65536.0f / 360.0f) : -16000;
				const short pitch_down = pitch_clamp_min ? (short)(30.0f * 65536.0f / 360.0f) : 16000;
				if (temp > pitch_down)
				{
					ps->delta_angles[i] = pitch_down - cmd->angles[i];
					temp = pitch_down;
				}
				else if (temp < pitch_up)
				{
					ps->delta_angles[i] = pitch_up - cmd->angles[i];
					temp = pitch_up;
				}
			}
#endif
		}
		ps->viewangles[i] = SHORT2ANGLE(temp);
			}

#ifdef SP_GAME
	else
	{
		ps->viewangles[i] = SHORT2ANGLE(temp);
	}
		}

if (gent
	&& gent->client && gent->client->NPC_class != CLASS_DROIDEKA
	&& gent->client->ps.ManualBlockingFlags & 1 << MBF_MELEEDODGE)
{
	//check leaning
	if (G_OkayToLean(ps, cmd, qtrue) && (cmd->rightmove || cmd->forwardmove)) //pushing a direction
	{
#else
	//manual dodge
	if (ps->ManualBlockingFlags & 1 << MBF_MELEEDODGE)
	{
		//check leaning
		if (G_OkayToLean(ps, &pm->cmd, qtrue) && (cmd->rightmove || cmd->forwardmove)) //pushing a direction
		{
#endif
			int anim = -1;
			if (cmd->rightmove > 0)
			{
				//lean right
				if (cmd->forwardmove > 0)
				{
					//lean forward right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_FR)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_FR;
					}
				}
				else if (cmd->forwardmove < 0)
				{
					//lean backward right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_BR)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_BR;
					}
				}
				else
				{
					//lean right
					if (ps->torsoAnim == BOTH_DODGE_HOLD_R)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_R;
					}
				}
			}
			else if (cmd->rightmove < 0)
			{
				//lean left
				if (cmd->forwardmove > 0)
				{
					//lean forward left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_FL)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_FL;
					}
				}
				else if (cmd->forwardmove < 0)
				{
					//lean backward left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_BL)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_BL;
					}
				}
				else
				{
					//lean left
					if (ps->torsoAnim == BOTH_DODGE_HOLD_L)
					{
						anim = ps->torsoAnim;
					}
					else
					{
						anim = BOTH_DODGE_L;
					}
				}
			}
			else
			{
				//not pressing either side
				if (cmd->forwardmove > 0)
				{
					//lean forward
					if (PM_DodgeAnim(ps->torsoAnim))
					{
						anim = ps->torsoAnim;
					}
#ifdef SP_GAME
					else if (Q_irand(0, 1))
					{
#else
					else if (PM_DodgeLeanFirst(ps, cmd))
					{
#endif
						anim = BOTH_DODGE_FL;
					}
					else
					{
						anim = BOTH_DODGE_FR;
					}
					}
				else if (cmd->forwardmove < 0)
				{
					//lean backward
					if (PM_DodgeAnim(ps->torsoAnim))
					{
						anim = ps->torsoAnim;
					}
#ifdef SP_GAME
					else if (Q_irand(0, 1))
					{
#else
					else if (PM_DodgeLeanFirst(ps, cmd))
					{
#endif
						anim = BOTH_DODGE_B;
					}
					else
					{
						anim = BOTH_DODGE_B;
					}
					}
				}
			if (anim != -1)
			{
				int extra_hold_time = 0;
				if (PM_DodgeAnim(ps->torsoAnim) && !PM_DodgeHoldAnim(ps->torsoAnim))
				{
					//already in a dodge
					//use the hold pose, don't start it all over again
					anim = BOTH_DODGE_HOLD_FL + (anim - BOTH_DODGE_FL);
					extra_hold_time = 300;
				}
#ifdef SP_GAME
				if (anim == pm->ps->torsoAnim)
				{
					if (pm->ps->torsoAnimTimer < 200)
					{
						pm->ps->torsoAnimTimer = 200;
					}
				}
				else
				{
					NPC_SetAnim(gent, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
				if (anim == ps->torsoAnim)
				{
					if (ps->torsoTimer < 200)
					{
						ps->torsoTimer = 200;
					}
				}
				else
				{
					PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
				}
				if (extra_hold_time && ps->SHR_torsoAnimTimer < extra_hold_time)
				{
					ps->SHR_torsoAnimTimer += extra_hold_time;
				}
#ifdef SP_GAME
				if (ps->groundEntityNum != ENTITYNUM_NONE && !cmd->upmove)
				{
					NPC_SetAnim(gent, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
				if (ps->groundEntityNum != ENTITYNUM_NONE && !pm->cmd.upmove)
				{
					PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
					ps->SHR_legsAnimTimer = ps->SHR_torsoAnimTimer;
				}
				else
				{
#ifdef SP_GAME
					NPC_SetAnim(gent, SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
#else
					PM_SetAnim(SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
#endif
				}
				ps->weaponTime = ps->SHR_torsoAnimTimer;
				ps->leanStopDebounceTime = ceil((float)(ps->SHR_torsoAnimTimer) / 50.0f); //20;
				}
				}
#ifdef SP_GAME
		else if (!cg.zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
		{
#else
		else if (!ps->zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
		{
#endif
			//Only lean if holding use button, strafing and not moving forward or back and not jumping
			int leanofs = 0;
			vec3_t viewangles = { 0 };

			if (cmd->rightmove > 0)
			{
				if (ps->leanofs <= 28)
				{
					leanofs = ps->leanofs + 4;
				}
				else
				{
					leanofs = 32;
				}
			}
			else
			{
				if (ps->leanofs >= -28)
				{
					leanofs = ps->leanofs - 4;
				}
				else
				{
					leanofs = -32;
				}
			}

			VectorCopy(ps->origin, start);
			start[2] += ps->viewheight;
			VectorCopy(ps->viewangles, viewangles);
			viewangles[ROLL] = 0;
			AngleVectors(ps->viewangles, NULL, right, NULL);
			VectorNormalize(right);
			right[2] = leanofs < 0 ? 0.25 : -0.25;
			VectorMA(start, leanofs, right, end);
			VectorSet(tmins, -8, -8, -4);
			VectorSet(tmaxs, 8, 8, 4);
#ifdef SP_GAME
			gi.trace(&trace, start, tmins, tmaxs, end, gent->s.number, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0),
				0);
#else
			pm->trace(&trace, start, tmins, tmaxs, end, ps->clientNum, MASK_PLAYERSOLID);
#endif

			ps->leanofs = floor((float)(leanofs)*trace.fraction);

			ps->leanStopDebounceTime = 20;
		}
		else
		{
			if (cmd->forwardmove || cmd->upmove > 0)
			{
#ifdef SP_GAME
				if (pm->ps->legsAnim == LEGS_LEAN_RIGHT1 ||
					pm->ps->legsAnim == LEGS_LEAN_LEFT1)
				{
					pm->ps->legsAnimTimer = 0; //Force it to stop the anim
#else
				if (ps->legsAnim == LEGS_LEAN_RIGHT1 ||
					ps->legsAnim == LEGS_LEAN_LEFT1)
				{
					ps->legsTimer = 0; //Force it to stop the anim
#endif
				}

				if (ps->leanofs > 0)
				{
					ps->leanofs -= 4;
					if (ps->leanofs < 0)
					{
						ps->leanofs = 0;
					}
				}
				else if (ps->leanofs < 0)
				{
					ps->leanofs += 4;
					if (ps->leanofs > 0)
					{
						ps->leanofs = 0;
					}
				}
				}
			}
		}
	else //BUTTON_USE
	{
		if (ps->leanofs > 0)
		{
			ps->leanofs -= 4;
			if (ps->leanofs < 0)
			{
				ps->leanofs = 0;
			}
		}
		else if (ps->leanofs < 0)
		{
			ps->leanofs += 4;
			if (ps->leanofs > 0)
			{
				ps->leanofs = 0;
			}
		}
	}

	//standing block
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer
		&& gent
		&& gent->client
		&& ~gent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK
		&& ~gent->client->ps.ManualBlockingFlags & 1 << MBF_BLOCKWALKING
		&& gent->s.weapon == WP_SABER
		&& pm->ps->SaberActive()
		&& !gent->client->ps.saberInFlight
		&& !PM_KickMove(pm->ps->saberMove)
		&& cmd->forwardmove >= 0
		&& !PM_WalkingOrRunningAnim(pm->ps->legsAnim)
		&& !PM_WalkingOrRunningAnim(pm->ps->torsoAnim)
		&& !(pm->ps->pm_flags & PMF_DUCKED)
		&& pm->ps->blockPoints > BLOCKPOINTS_FAIL
		&& pm->ps->forcePower > BLOCKPOINTS_FAIL
		&& pm->ps->forcePowersKnown & 1 << FP_SABER_DEFENSE)
	{
#else
	if (ps->weapon == WP_SABER
		&& !(ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK)
		&& !BG_SabersOff(ps)
		&& !ps->saberInFlight
		&& !PM_KickMove(ps->saberMove)
		&& cmd->forwardmove >= 0
		&& !PM_WalkingOrRunningAnim(ps->legsAnim)
		&& !PM_WalkingOrRunningAnim(ps->torsoAnim)
		&& !(ps->pm_flags & PMF_DUCKED)
		&& ps->fd.blockPoints > BLOCKPOINTS_FAIL
		&& ps->fd.forcePower > BLOCKPOINTS_FAIL
		&& ps->fd.forcePowersKnown & 1 << FP_SABER_DEFENSE)
	{
#endif
		if (cmd->buttons & BUTTON_BLOCK && !(cmd->buttons & BUTTON_USE) && !(cmd->buttons & BUTTON_WALKING))
		{
			//check leaning
			int anim = -1;

#ifdef SP_GAME
			if (G_OkayToDoStandingBlock(ps, cmd, qtrue)) //pushing a direction
			{
#else
			if (G_OkayToDoStandingBlock(ps, &pm->cmd, qtrue)) //pushing a direction
			{
#endif
				//third person lean
				if (cmd->upmove <= 0)
				{
					if (cmd->rightmove > 0)
					{
						//lean right
						if (saberAnimLevel == SS_DUAL)
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_DUAL)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_R_DUAL;
							}
						}
						else if (saberAnimLevel == SS_STAFF)
						{
#ifndef SP_GAME
							if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
								|| saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_STAFF)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_L_STAFF;
								}
							}
							else
							{
#endif
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_STAFF)
								{
									anim = ps->torsoAnim;
#ifdef SP_GAME
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (PANG_Animationstyletable(pm).isGalenMarek == qtrue)
										{
											anim = BOTH_BLOCK_R_STAFF_GALEN;
										}
										else
										{
											anim = BOTH_BLOCK_R_STAFF;
										}
#endif
									}
									else
									{
										anim = BOTH_BLOCK_R_STAFF;
									}
								}
							}
						else
						{
							if (ps->torsoAnim == BOTH_BLOCK_HOLD_R)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = BOTH_BLOCK_R;
							}
						}
						}
						else if (cmd->rightmove < 0)
						{
							//lean left
							if (saberAnimLevel == SS_DUAL)
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_DUAL)
								{
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_L_DUAL;
								}
							}
							else if (saberAnimLevel == SS_STAFF)
							{
#ifndef SP_GAME
								if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
									|| saber1->type == SABER_SINGLE_ASBACKHAND)) //saber backhand
								{
									if (ps->torsoAnim == BOTH_BLOCK_HOLD_R_STAFF)
									{
										anim = ps->torsoAnim;
									}
									else
									{
										anim = BOTH_BLOCK_R_STAFF;
									}
								}
								else
								{
#endif
									if (ps->torsoAnim == BOTH_BLOCK_HOLD_L_STAFF)
									{
										anim = ps->torsoAnim;
#ifdef SP_GAME
									}
									else
									{
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
											if (PANG_Animationstyletable(pm).isGalenMarek == qtrue)
											{
												anim = BOTH_BLOCK_L_STAFF_GALEN;
											}
											else
											{
												anim = BOTH_BLOCK_L_STAFF;
											}
#endif
										}
										else
										{
											anim = BOTH_BLOCK_L_STAFF;
										}
									}
								}
							else
							{
								if (ps->torsoAnim == BOTH_BLOCK_HOLD_L)
								{
#ifdef SP_GAME
									anim = ps->torsoAnim;
								}
								else
								{
									anim = BOTH_BLOCK_L;
								}
							}
							}
#else
									anim = pm->ps->torsoAnim;
						}
								else
								{
									anim = BOTH_BLOCK_L;
								}
					}
				}
			}
						else if (!cmd->forwardmove && !cmd->rightmove && cmd->buttons & BUTTON_ATTACK && !PM_SPMoves()
#ifdef _CGAME
							// the server has taken attack out of the command while block is held (g_active.c), the client's has it still
							&& !(ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
#endif
							)
						{
							ps->saberBlocked = BLOCKED_TOP;
#endif
						}
						if (anim != -1)
						{
							int extra_hold_time = 0;

							if (saberAnimLevel == SS_DUAL)
							{
								if (PM_BlockDualAnim(ps->torsoAnim) && !PM_BlockHoldDualAnim(ps->torsoAnim))
								{
									//already in a dodge
									//use the hold pose, don't start it all over again
									anim = BOTH_BLOCK_HOLD_L_DUAL + (anim - BOTH_BLOCK_L_DUAL);
									extra_hold_time = 100;
								}
							}
							else if (saberAnimLevel == SS_STAFF)
							{
								if (PM_BlockStaffAnim(ps->torsoAnim) && !PM_BlockHoldStaffAnim(ps->torsoAnim))
								{
									//already in a dodge
									//use the hold pose, don't start it all over again
#ifdef SP_GAME
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (PANG_Animationstyletable(pm).isGalenMarek == qtrue)
										{
											// Galen has no staff hold poses: the base hold pose of the same side (his anims are
											// not next to the base ones in the enum, so no "hold = block + offset" arithmetic)
											anim = (anim == BOTH_BLOCK_R_STAFF_GALEN || anim == BOTH_BLOCK_R_STAFF) ? BOTH_BLOCK_HOLD_R_STAFF : BOTH_BLOCK_HOLD_L_STAFF;
										}
										else
										{
											anim = BOTH_BLOCK_HOLD_L_STAFF + (anim - BOTH_BLOCK_L_STAFF);
										}
									}
									else
									{
										anim = BOTH_BLOCK_HOLD_L_STAFF + (anim - BOTH_BLOCK_L_STAFF);
									}
#else
									anim = BOTH_BLOCK_HOLD_L_STAFF + (anim - BOTH_BLOCK_L_STAFF);
#endif
									extra_hold_time = 100;
								}
							}
							else
							{
								if (PM_BlockAnim(ps->torsoAnim) && !PM_BlockHoldAnim(ps->torsoAnim))
								{
									//already in a dodge
									//use the hold pose, don't start it all over again
									anim = BOTH_BLOCK_HOLD_L + (anim - BOTH_BLOCK_L);
									extra_hold_time = 100;
								}
							}
#ifdef SP_GAME
							if (anim == pm->ps->torsoAnim)
							{
								if (pm->ps->torsoAnimTimer < 100)
								{
									pm->ps->torsoAnimTimer = 100;
								}
							}
							else
							{
								NPC_SetAnim(gent, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
							if (anim == ps->torsoAnim)
							{
								if (ps->torsoTimer < 100)
								{
									ps->torsoTimer = 100;
								}
							}
							else
							{
								PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
							}
							if (extra_hold_time && ps->SHR_torsoAnimTimer < extra_hold_time)
							{
								ps->SHR_torsoAnimTimer += extra_hold_time;
							}
#ifdef SP_GAME
							if (ps->groundEntityNum != ENTITYNUM_NONE && !cmd->upmove)
							{
								NPC_SetAnim(gent, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
							if (ps->groundEntityNum != ENTITYNUM_NONE && !pm->cmd.upmove)
							{
								PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
								ps->SHR_legsAnimTimer = ps->SHR_torsoAnimTimer;
							}
							else
							{
#ifdef SP_GAME
								NPC_SetAnim(gent, SETANIM_TORSO, anim, SETANIM_FLAG_NORMAL);
#else
								PM_SetAnim(SETANIM_TORSO, anim, SETANIM_FLAG_NORMAL);
#endif
							}
							ps->weaponTime = ps->SHR_torsoAnimTimer;
							ps->leanStopDebounceTime = ceil((float)(ps->SHR_torsoAnimTimer) / 50.0f); //20;
							}
							}
#ifdef SP_GAME
					else if (!cg.zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
					{
#else
					else if (!ps->zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
					{
#endif
						//Only lean if holding use button, strafing and not moving forward or back and not jumping
						int leanofs = 0;
						vec3_t viewangles = { 0 };

						if (cmd->rightmove > 0)
						{
							if (ps->leanofs <= 28)
							{
								leanofs = ps->leanofs + 4;
							}
							else
							{
								leanofs = 32;
							}
						}
						else
						{
							if (ps->leanofs >= -28)
							{
								leanofs = ps->leanofs - 4;
							}
							else
							{
								leanofs = -32;
							}
						}

						VectorCopy(ps->origin, start);
						start[2] += ps->viewheight;
						VectorCopy(ps->viewangles, viewangles);
						viewangles[ROLL] = 0;
						AngleVectors(ps->viewangles, NULL, right, NULL);
						VectorNormalize(right);
						right[2] = leanofs < 0 ? 0.25 : -0.25;
						VectorMA(start, leanofs, right, end);
						VectorSet(tmins, -8, -8, -4);
						VectorSet(tmaxs, 8, 8, 4);
#ifdef SP_GAME
						gi.trace(&trace, start, tmins, tmaxs, end, gent->s.number, MASK_PLAYERSOLID,
							static_cast<EG2_Collision>(0), 0);
#else
						pm->trace(&trace, start, tmins, tmaxs, end, ps->clientNum, MASK_PLAYERSOLID);
#endif

						ps->leanofs = floor((float)(leanofs)*trace.fraction);

						ps->leanStopDebounceTime = 20;
					}
					else
					{
						if (cmd->forwardmove || cmd->upmove > 0)
						{
#ifdef SP_GAME
							if (pm->ps->legsAnim == LEGS_LEAN_RIGHT1 || pm->ps->legsAnim == LEGS_LEAN_LEFT1)
							{
								pm->ps->legsAnimTimer = 0; //Force it to stop the anim
#else
							if (ps->legsAnim == LEGS_LEAN_RIGHT1 ||
								ps->legsAnim == LEGS_LEAN_LEFT1)
							{
								ps->legsTimer = 0; //Force it to stop the anim
#endif
							}

							if (ps->leanofs > 0)
							{
								ps->leanofs -= 4;
								if (ps->leanofs < 0)
								{
									ps->leanofs = 0;
								}
							}
							else if (ps->leanofs < 0)
							{
								ps->leanofs += 4;
								if (ps->leanofs > 0)
								{
									ps->leanofs = 0;
								}
							}
							}
						}
					}
				else //BUTTON_USE
				{
					if (ps->leanofs > 0)
					{
						ps->leanofs -= 4;
						if (ps->leanofs < 0)
						{
							ps->leanofs = 0;
						}
					}
					else if (ps->leanofs < 0)
					{
						ps->leanofs += 4;
						if (ps->leanofs > 0)
						{
							ps->leanofs = 0;
#ifdef SP_GAME
						}
					}
				}
					}

			// as SJE: melee block stance (MBF_MELEEBLOCK) - lean into the direction pushed
			if (gent
				&& gent->client && gent->client->NPC_class != CLASS_DROIDEKA
				&& gent->client->ps.ManualBlockingFlags & 1 << MBF_MELEEBLOCK)
			{
				//only in the real meleeblock pmove
				if (cmd->rightmove || cmd->forwardmove) //pushing a direction
				{
					int anim = -1;

					if (cmd->rightmove > 0)
					{
						//lean right
						if (cmd->forwardmove > 0)
						{
							//lean forward right
							if (ps->torsoAnim == MELEE_STANCE_HOLD_RT)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_RT;
							}
						}
						else if (cmd->forwardmove < 0)
						{
							//lean backward right
							if (ps->torsoAnim == MELEE_STANCE_HOLD_BR)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_BR;
							}
						}
						else
						{
							//lean right
							if (ps->torsoAnim == MELEE_STANCE_HOLD_RT)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_RT;
							}
						}
					}
					else if (cmd->rightmove < 0)
					{
						//lean left
						if (cmd->forwardmove > 0)
						{
							//lean forward left
							if (ps->torsoAnim == MELEE_STANCE_HOLD_LT)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_LT;
							}
						}
						else if (cmd->forwardmove < 0)
						{
							//lean backward left
							if (ps->torsoAnim == MELEE_STANCE_HOLD_BL)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_BL;
							}
						}
						else
						{
							//lean left
							if (ps->torsoAnim == MELEE_STANCE_HOLD_LT)
							{
								anim = ps->torsoAnim;
							}
							else
							{
								anim = MELEE_STANCE_LT;
							}
						}
					}
					else
					{
						//not pressing either side
						if (cmd->forwardmove > 0)
						{
							//lean forward
							if (PM_MeleeblockAnim(ps->torsoAnim))
							{
								anim = ps->torsoAnim;
							}
							else if (Q_irand(0, 1))
							{
								anim = MELEE_STANCE_T;
							}
							else
							{
								anim = MELEE_STANCE_T;
							}
						}
						else if (cmd->forwardmove < 0)
						{
							//lean backward
							if (PM_MeleeblockAnim(ps->torsoAnim))
							{
								anim = ps->torsoAnim;
							}
							else if (Q_irand(0, 1))
							{
								anim = MELEE_STANCE_B;
							}
							else
							{
								anim = MELEE_STANCE_B;
							}
						}
					}
					if (anim != -1)
					{
						int extra_hold_time = 0;
						if (PM_MeleeblockAnim(ps->torsoAnim) && !PM_MeleeblockHoldAnim(ps->torsoAnim))
						{
							//already in a dodge
							//use the hold pose, don't start it all over again
							anim = MELEE_STANCE_HOLD_LT + (anim - MELEE_STANCE_LT);
							extra_hold_time = 600;
						}
						if (anim == pm->ps->torsoAnim)
						{
							if (pm->ps->torsoAnimTimer < 600)
							{
								pm->ps->torsoAnimTimer = 600;
							}
						}
						else
						{
							NPC_SetAnim(gent, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						if (extra_hold_time && ps->torsoAnimTimer < extra_hold_time)
						{
							ps->torsoAnimTimer += extra_hold_time;
						}
						if (ps->groundEntityNum != ENTITYNUM_NONE && !cmd->upmove)
						{
							NPC_SetAnim(gent, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							ps->legsAnimTimer = ps->torsoAnimTimer;
						}
						else
						{
							NPC_SetAnim(gent, SETANIM_LEGS, anim, SETANIM_FLAG_NORMAL);
						}
						ps->weaponTime = ps->torsoAnimTimer;
						ps->leanStopDebounceTime = ceil(static_cast<float>(ps->torsoAnimTimer) / 50.0f); //20;
					}
				}
				else if (!cg.zoomMode && cmd->rightmove != 0 && !cmd->forwardmove && cmd->upmove <= 0)
				{
					//Only lean if holding use button, strafing and not moving forward or back and not jumping
					int leanofs = 0;
					vec3_t viewangles = {};

					if (cmd->rightmove > 0)
					{
						if (ps->leanofs <= 28)
						{
							leanofs = ps->leanofs + 4;
						}
						else
						{
							leanofs = 32;
						}
					}
					else
					{
						if (ps->leanofs >= -28)
						{
							leanofs = ps->leanofs - 4;
						}
						else
						{
							leanofs = -32;
						}
					}

					VectorCopy(ps->origin, start);
					start[2] += ps->viewheight;
					VectorCopy(ps->viewangles, viewangles);
					viewangles[ROLL] = 0;
					AngleVectors(ps->viewangles, nullptr, right, nullptr);
					VectorNormalize(right);
					right[2] = leanofs < 0 ? 0.25 : -0.25;
					VectorMA(start, leanofs, right, end);
					VectorSet(tmins, -8, -8, -4);
					VectorSet(tmaxs, 8, 8, 4);
					gi.trace(&trace, start, tmins, tmaxs, end, gent->s.number, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0),
						0);

					ps->leanofs = floor(static_cast<float>(leanofs) * trace.fraction);

					ps->leanStopDebounceTime = 20;
				}
				else
				{
					if (cmd->forwardmove || cmd->upmove > 0)
					{
						if (pm->ps->legsAnim == LEGS_LEAN_RIGHT1 ||
							pm->ps->legsAnim == LEGS_LEAN_LEFT1)
						{
							pm->ps->legsAnimTimer = 0; //Force it to stop the anim
						}

						if (ps->leanofs > 0)
						{
							ps->leanofs -= 4;
							if (ps->leanofs < 0)
							{
								ps->leanofs = 0;
							}
						}
						else if (ps->leanofs < 0)
						{
							ps->leanofs += 4;
							if (ps->leanofs > 0)
							{
								ps->leanofs = 0;
							}
						}
					}
					else //BUTTON_USE
					{
						if (ps->leanofs > 0)
						{
							ps->leanofs -= 4;
							if (ps->leanofs < 0)
							{
								ps->leanofs = 0;
							}
						}
						else if (ps->leanofs < 0)
						{
							ps->leanofs += 4;
							if (ps->leanofs > 0)
							{
								ps->leanofs = 0;
							}
						}
					}
				}
			}

			if (ps->leanStopDebounceTime)
			{
				ps->leanStopDebounceTime -= 1;
				cmd->rightmove = 0;
				cmd->buttons &= ~BUTTON_USE;
			}
						}
#else
			}
		}
	}
	}

			if (ps->leanStopDebounceTime)
			{
				ps->leanStopDebounceTime -= 1;
				pm->cmd.rightmove = 0;
				pm->cmd.buttons &= PM_SPMoves() ? ~BUTTON_USE : ~(BUTTON_USE | BUTTON_BLOCK);
			}
		}

#ifdef _CGAME
		qboolean PM_AdjustAnglesForDualJumpAttack(playerState_t * ent, usercmd_t * ucmd)
		{
#else
		qboolean PM_AdjustAnglesForDualJumpAttack(playerState_t * ps, usercmd_t * ucmd)
		{
#endif
			return qtrue;
		}

		// Which of the two dodge leans straight forward / back (PM_UpdateViewAngles): it was Q_irand, so the server and the
		// client's prediction each drew their own - the dodging player saw one lean and then the server's other one. Now from the
		// command's time and the client, the same on both sides (PM_UpdateViewAngles also runs outside a pmove: not pm).
		static qboolean PM_DodgeLeanFirst(const playerState_t * ps, const usercmd_t * cmd)
		{
			int seed = cmd->serverTime * 31 + ps->clientNum * 1103;
			Q_random(&seed); // mix the seed once
			return Q_random(&seed) >= 0.5f ? qtrue : qfalse;
		}

		// the same for a player state that need not be pm's (the cgame's view angle updates, cg_predict.c)
		static qboolean PM_StateInEmplacedChair(const playerState_t * ps)
		{
			const bgEntity_t* gun = NULL;

			if (!pm || !pm->baseEnt || !ps || ps->emplacedIndex <= 0 || ps->emplacedIndex >= ENTITYNUM_WORLD
				|| ps->weapon != WP_EMPLACED_GUN)
			{
				return qfalse;
			}
			gun = PM_BGEntForNum(ps->emplacedIndex);
			return gun && gun->s.origin2[1] > 0.5f ? qtrue : qfalse;
		}

		// Can this player be moved by the wall run this frame? Bots/NPCs always, players unless frozen.
		// Runs in both game and cgame so client prediction matches the server.
		static qboolean PM_WallRunCanMove(const playerState_t * ps)
		{
#ifndef _CGAME
			if (g_entities[ps->clientNum].r.svFlags & SVF_BOT || (pm_entSelf && pm_entSelf->s.eType == ET_NPC))
			{
				return qtrue;
			}
#endif
			return (ps->userInt3 & 1 << FLAG_FROZEN) ? qfalse : qtrue;
		}
#endif

#ifndef _CGAME
		qboolean PM_AdjustAnglesToPuller(gentity_t * ent, const gentity_t * puller, usercmd_t * ucmd, const qboolean face_away)
		{
			//FIXME: make this more generic and have it actually *tell* the client what cmd angles it should be locked at?
			vec3_t dir = { 0 }, angles = { 0 };

			VectorSubtract(puller->SHR_currentOrigin, ent->SHR_currentOrigin, dir);
			vectoangles(dir, angles);
			angles[PITCH] = AngleNormalize180(angles[PITCH]);
			if (face_away)
			{
				angles[YAW] += 180;
			}
			angles[YAW] = AngleNormalize180(angles[YAW]);
			if (ent->client->ps.viewEntity <= 0 || ent->client->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//don't clamp angles when looking through a viewEntity
				SetClientViewAngle(ent, angles);
			}
			ucmd->angles[PITCH] = ANGLE2SHORT(angles[PITCH]) - ent->client->ps.delta_angles[PITCH];
			ucmd->angles[YAW] = ANGLE2SHORT(angles[YAW]) - ent->client->ps.delta_angles[YAW];
			return qtrue;
		}
#endif