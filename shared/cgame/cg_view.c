#include "game/shr_names.h"
#include "cgame/cgi_names.h"

#ifdef SP_GAME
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

// cg_view.c -- setup all the parameters (position, angle, etc)
// for a 3D rendering

// this line must stay at top so the whole PCH thing works...
#include "cgame/cg_headers.h"
#include "q_profile.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include <g_local.h>
#include "cgame/FxSystem.h"
#include "cgame/cg_camera.h"
#include <rd-common/tr_types.h>
#include <g_functions.h>
#include <surfaceflags.h>
#include <anims.h>
#include <weapons.h>
#include <statindex.h>
#include <cmath>
#include <teams.h>
#include <string.h>
#include <qcommon/q_string.h>
#include "cgame/cg_local.h"

static bool CG_InCutscene()
{
	if (in_camera || player_locked)
	{
		return true;
	}
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].classname
		&& !Q_stricmp("misc_camera", g_entities[view_ent].classname);
}
#include <ghoul2_shared.h>
#include <g_shared.h>
#include <cstdlib>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>
#include <bg_public.h>

#define MASK_CAMERACLIP (MASK_SOLID)
constexpr auto CAMERA_SIZE = 4;

float cg_zoomFov;
extern qboolean CG_OnMovingPlat(const playerState_t* ps);

extern float BG_VehicleModernTurnRate(const Vehicle_t* p_veh, float speed); // (SpeederNPC.cpp)

static const Vehicle_t* CG_SpeederModernRide()
{
	if (!g_entities[0].client)
	{
		return nullptr;
	}
	const Vehicle_t* p_veh = G_IsRidingVehicle(&g_entities[0]);
	if (p_veh && p_veh->m_pPilot == &g_entities[0] && BG_VehicleModern(p_veh)
		&& (p_veh->m_pVehicleInfo->type != VH_FIGHTER || g_fighterArcade && g_fighterArcade->integer))
	{
		return p_veh;
	}
	return nullptr;
}

// (2026-12-14) The vehicle camera, the same in MP (cg_view.c). The vehicle's own camera (.veh cameraRange,
// cameraVertOffset, cameraPitchOffset, cameraHorzOffset) stays the base, and on top of it:
//  - cg_vehCamPreset 1: the player's camera preset - its range against the normal one (80 .. 90 = the vehicle's range),
//    its height, pitch and side offset against the normal camera's; 0 = the vehicle's camera alone
//  - cg_vehCamDistance (the "vehcam" command steps it): x the range, 0.5 .. 3
//  - for the pilot (every vehicle with a speed, any controls): the chase camera pulls back and widens its view with speed,
//    more in a boost, with a short kick when the speed jumps (a spring arm), a small shake in a boost and a lean into
//    the vehicle's bank. cg_vehCamFx x all of it (0 = a still camera), cg_vehCamShake, cg_vehCamRoll (part of the bank).
// Per type: x cameraRange further back at top speed, + at boost speed, + kick; then degrees wider the same way.
// Walkers: none (slow, no boost).
static constexpr float vehCamSpeederScales[6] = { 0.12f, 0.25f, 0.20f, 6.0f, 10.0f, 5.0f };
static constexpr float vehCamAnimalScales[6] = { 0.08f, 0.15f, 0.12f, 4.0f, 8.0f, 3.0f };
static constexpr float vehCamFighterScales[6] = { 0.10f, 0.25f, 0.20f, 4.0f, 10.0f, 5.0f };
constexpr float VEH_CAM_SPEED_EASE = 0.45f; // s: about how long the camera takes to follow a change of speed
constexpr float VEH_CAM_BOOST_EASE = 0.35f; // s: the same for the boost
constexpr float VEH_CAM_ROLL_EASE = 0.2f; // s: the same for the lean
#else
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

// cg_view.c -- setup all the parameters (position, angle, etc)
// for a 3D rendering
#include "cgame/cg_local.h"
#include "game/bg_saga.h"

#define MASK_CAMERACLIP (MASK_SOLID|CONTENTS_PLAYERCLIP)
#define CAMERA_SIZE	4

#define LONG_LEAP_CAMERA_RANGE	70.0f	// force long leap: this much further back
#define LONG_LEAP_CAMERA_DROP	16.0f	// and aimed this much lower (the body, not above the head)
#define LONG_LEAP_CAMERA_SPEED	4.0f	// easing in and out: 1 / 4 s

#define MEDITATE_CAMERA_RETURN	6.0f	// after meditating the camera swings back behind the player in about 1 / 6 s

/*
=================
CG_TestGun_f

Replaces the current view weapon with the given model
=================
*/
void CG_TestGun_f(void)
{
	CG_TestModel_f();
	cg.testGun = qtrue;
	cg.testModelEntity.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;
}

static void CG_AddTestModel(void)
{
	// re-register the model, because the level may have changed
	cg.testModelEntity.hModel = trap->R_RegisterModel(cg.testModelName);
	if (!cg.testModelEntity.hModel)
	{
		trap->Print("Can't register model\n");
		return;
	}

	// if testing a gun, set the origin reletive to the view origin
	if (cg.testGun)
	{
		VectorCopy(cg.refdef.vieworg, cg.testModelEntity.origin);
		VectorCopy(cg.refdef.viewaxis[0], cg.testModelEntity.axis[0]);
		VectorCopy(cg.refdef.viewaxis[1], cg.testModelEntity.axis[1]);
		VectorCopy(cg.refdef.viewaxis[2], cg.testModelEntity.axis[2]);

		// allow the position to be adjusted
		for (int i = 0; i < 3; i++)
		{
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[0][i] * cg_gunX.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[1][i] * cg_gunY.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[2][i] * cg_gunZ.value;
		}
	}

	cgi_R_AddRefEntityToScene(&cg.testModelEntity);
}

#define CAMERA_DAMP_INTERVAL	50

#include "game/md_camerawall.h"

extern qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y);
static vec3_t cameramins = { -CAMERA_SIZE, -CAMERA_SIZE, -CAMERA_SIZE };
static vec3_t cameramaxs = { CAMERA_SIZE, CAMERA_SIZE, CAMERA_SIZE };
vec3_t camerafwd, cameraup;

vec3_t cameraFocusAngles, cameraFocusLoc;
// kjk Q-0016: how far the aim point was pulled in by a wall or ceiling this frame
static vec3_t cameraTargetClip;
vec3_t cameraIdealTarget, cameraIdealLoc;
vec3_t cameraCurTarget = { 0, 0, 0 }, cameraCurLoc = { 0, 0, 0 };
vec3_t cameraOldLoc = { 0, 0, 0 }, cameraNewLoc = { 0, 0, 0 };
int cameraLastFrame = 0;

float cameraLastYaw = 0;
float cameraStiffFactor = 0.0f;

/*
===============
Notes on the camera viewpoint in and out...

cg.refdef.vieworg
--at the start of the function holds the player actor's origin (center of player model).
--it is set to the final view location of the camera at the end of the camera code.
cg.refdef.viewangles
--at the start holds the client's view angles
--it is set to the final view angle of the camera at the end of the camera code.

===============
*/

extern qboolean gCGHasFallVector;
extern vec3_t gCGFallVector;

/*
===============
Cinematic camera blends (from MovieDuels SP): the gunner aim camera (CF_AIMINGGUN) and the saber lock camera
(CF_SABERLOCKING). Each blend goes from 0 = normal third-person camera to 1 = cinematic camera over
CAMERA_BLEND_MS (eased in and out) instead of switching in one frame. The camera is not damped while a blend
is above 0: the blend already eases it, and damping on top made it trail behind and then snap into place.
===============
*/
// CAMERA_BLEND_MS and the aiming camera's angle, pitch, shoulder, vert and range: bg_public.h (the game rebuilds the
// camera for the aim of a player's guns, g_aimConverge)
#define AIM_CAMERA_FOV			60.0f	// closer FOV
#define AIM_CAMERA_ALPHA		1.0f	// fully visible player

// the saber lock camera: the same as SP's (cg_view.cpp cameraBlendFields, 2026-11-09, DH: the MP one was not the same):
// it swings 40.5 to the side and looks down a little, closer and with a narrow FOV (MP had angle 0, pitch 0, side -25.5,
// the normal range and cg_saberlockfov 60). cg_saberlockfov still sets the undersized gunner camera's FOV.
#define SABERLOCK_CAMERA_ANGLE	40.5f
#define SABERLOCK_CAMERA_PITCH	-11.25f
#define SABERLOCK_CAMERA_HORZ	-12.5f
#define SABERLOCK_CAMERA_VERT	-15.5f
#define SABERLOCK_CAMERA_RANGE	82.5f
#define SABERLOCK_CAMERA_FOV	40.5f

// Force Grasp camera (Jace 2026-11-05): a side view like the saber lock's, but pulled back with the normal FOV so the
// player and everyone held (lifted) can be seen
#define GRASP_CAMERA_ANGLE		25.0f
#define GRASP_CAMERA_PITCH		0.0f
#define GRASP_CAMERA_HORZ		-10.0f
#define GRASP_CAMERA_VERT		12.0f
#define GRASP_CAMERA_RANGE		140.0f	// the FOV stays cg_fov

static float cg_aimBlend = 0.0f;
static float cg_saberLockBlend = 0.0f;
static float cg_graspBlend = 0.0f;
static int cg_cameraBlendLastTime = 0;
static float CG_StepCameraBlend(float blend, const qboolean wanted, const float step);

static void CG_UpdateCameraBlends(void)
{
	// clamp the step so a time jump (map load, pause) doesn't skip the blend
	int msec = cg.time - cg_cameraBlendLastTime;
	if (msec < 0 || msec > 100)
	{
		msec = 0;
	}
	cg_cameraBlendLastTime = cg.time;
	const float step = msec / CAMERA_BLEND_MS;
	const SHR_bool can_blend = cg.predictedPlayerState.stats[STAT_HEALTH] > 0 && !cg.predictedPlayerState.m_iVehicleNum;

	if (!cg.renderingThirdPerson || !g_AimingCinematicCamera.integer)
	{
		cg_aimBlend = 0.0f; // first person or camera option off: no blending
	}
	else
	{
		cg_aimBlend = CG_StepCameraBlend(cg_aimBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN), step);
	}

	if (!cg.renderingThirdPerson || !g_saberLockCinematicCamera.integer)
	{
		cg_saberLockBlend = 0.0f;
	}
	else
	{
		cg_saberLockBlend = CG_StepCameraBlend(cg_saberLockBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING), step);
	}

	// Force Grasp camera: while the player holds someone with Force Grasp (same option as the saber lock camera)
	if (!cg.renderingThirdPerson || !g_saberLockCinematicCamera.integer)
	{
		cg_graspBlend = 0.0f;
	}
	else
	{
		cg_graspBlend = CG_StepCameraBlend(cg_graspBlend, can_blend && !(cg.predictedPlayerState.communicatingflags
			& (1 << CF_SABERLOCKING)) && cg.predictedPlayerState.fd.forcePowersActive & (1 << FP_GRASP), step);
	}
}

static qboolean CG_CameraBlending(void)
{
	return cg_aimBlend > 0.0f || cg_saberLockBlend > 0.0f || cg_graspBlend > 0.0f;
}
static float CG_CameraBlendEase(const float blend);

// from the normal camera value to the aiming camera value
static float CG_AimBlendValue(const float normal, const float aimed)
{
	return normal + (aimed - normal) * CG_CameraBlendEase(cg_aimBlend);
}

// from the (normal or aiming) camera value to the saber lock camera value
static float CG_SaberLockBlendValue(const float value, const float locked)
{
	return value + (locked - value) * CG_CameraBlendEase(cg_saberLockBlend);
}

// from the (normal / aiming / saber lock) camera value to the Force Grasp camera value
static float CG_GraspBlendValue(const float value, const float grasp)
{
	return value + (grasp - value) * CG_CameraBlendEase(cg_graspBlend);
}

// the player's own third-person alpha (cg_players.c)
float CG_CameraBlendAlpha(const float alpha)
{
	return CG_AimBlendValue(alpha, AIM_CAMERA_ALPHA);
}

float CG_PredictedHalfWidth(void);

// The aiming camera's sideways offset (viewaxis[1] points left, so negative = over the right shoulder):
// cg_aimShoulder x AIM_CAMERA_SHOULDER, scaled by the player's size (bbox half width against a normal 15, stand
// height against 40, model scale) so a big model gets a bigger shift. cg_aimShoulder 0 = the old centred camera.
static float CG_AimShoulderOffset(const float normal)
{
	return BG_AimShoulderOffset(normal, cg_aimShoulder.value, CG_PredictedHalfWidth(),
		cg.predictedPlayerState.standheight, cg.predictedPlayerState.iModelScale); // the game's the same (2026-12-21)
}

// The camera at the player's own dead body, when the physics moves it (a Jolt ragdoll): over its hips. The body's origin
// is no measure there: it is where the model has to be drawn for its pelvis to lie on the hips, which can be under the
// floor, and the dead's view height is 12 (MP 16) below it. The camera started inside the floor and came out under the map.
// qfalse: no such body, 'focus' stays.
extern qboolean CG_JoltRagHips(const centity_t* cent, vec3_t hips); // cg_joltrag.c
#define CAMERA_BODY_RISE	12.0f

// (2026-12-08) The sand creature that has the local player in its mouth, or NULL. SP has camera rules of its own for
// this victim (cg_view.cpp, EF_HELD_BY_SAND_CREATURE): the view from in front of the creature, high above the sand,
// measured from the creature - its victim is pulled under the ground. MP had the rancor's rules only, so the camera
// stayed behind a player who went into the sand.
static const centity_t* CG_HeldBySandCreature(void)
{
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg.snap->ps.lookTarget >= 0 && cg.snap->ps.lookTarget < ENTITYNUM_WORLD
		&& cg_entities[cg.snap->ps.lookTarget].currentState.eType == ET_NPC
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_SAND_CREATURE)
	{
		return &cg_entities[cg.snap->ps.lookTarget];
	}
	return NULL;
}

// (2026-12-15) The wampa (NPC or player) that has the local player in its hand, or NULL. SP has camera rules of its own
// for this victim (cg_view.cpp, EF_HELD_BY_WAMPA): it looks at a point below his eyes, from 120 x the wampa's size.
static const centity_t* CG_HeldByWampa(void)
{
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg.snap->ps.lookTarget >= 0 && cg.snap->ps.lookTarget < ENTITYNUM_WORLD)
	{
		const int num = cg.snap->ps.lookTarget;
		const centity_t* monster = &cg_entities[num];

		if (monster->currentState.eType == ET_NPC
			? monster->currentState.NPC_class == CLASS_WAMPA
			: num < MAX_CLIENTS && !Q_stricmpn(cgs.clientinfo[num].modelName, "wampa", 5))
		{
			return monster;
		}
	}
	return NULL;
}

// (2026-12-14) The vehicle camera, the same in SP (cg_view.cpp). The vehicle's own camera (.veh cameraRange,
// cameraVertOffset, cameraPitchOffset, cameraHorzOffset) stays the base, and on top of it:
//  - cg_vehCamPreset 1: the player's camera preset - its range against the normal one (80 .. 90 = the vehicle's range),
//    its height, pitch and side offset against the normal camera's; 0 = the vehicle's camera alone
//  - cg_vehCamDistance (the "vehcam" command steps it): x the range, 0.5 .. 3
//  - for the pilot (every vehicle with a speed, any controls): the chase camera pulls back and widens its view with speed,
//    more in a boost, with a short kick when the speed jumps (a spring arm), a small shake in a boost and a lean into
//    the vehicle's bank. cg_vehCamFx x all of it (0 = a still camera), cg_vehCamShake, cg_vehCamRoll (part of the bank).
// Per type: x cameraRange further back at top speed, + at boost speed, + kick; then degrees wider the same way.
// Walkers: none (slow, no boost).
static const float vehCamSpeederScales[6] = { 0.12f, 0.25f, 0.20f, 6.0f, 10.0f, 5.0f };
static const float vehCamAnimalScales[6] = { 0.08f, 0.15f, 0.12f, 4.0f, 8.0f, 3.0f };
static const float vehCamFighterScales[6] = { 0.10f, 0.25f, 0.20f, 4.0f, 10.0f, 5.0f };
#define VEH_CAM_SPEED_EASE	0.45f	// s: about how long the camera takes to follow a change of speed
#define VEH_CAM_BOOST_EASE	0.35f	// s: the same for the boost
#define VEH_CAM_ROLL_EASE	0.2f	// s: the same for the lean
#endif
static float vehCamSpeed = 0.0f, vehCamSpeedRate = 0.0f; // 0 .. 1: eased part of the top speed, and its rate (1/s)
static float vehCamBoost = 0.0f, vehCamBoostRate = 0.0f; // 0 .. 1: eased part of the way from top to boost speed
static float vehCamRoll = 0.0f, vehCamRollRate = 0.0f; // degrees: the eased lean
static int vehCamTime = 0;

#ifdef SP_GAME
// the vehicle the player rides, if it sets the camera (cameraOverride)
static const Vehicle_t* CG_VehCamRide()
{
	if (!g_entities[0].client)
	{
		return nullptr;
	}
	const Vehicle_t* p_veh = G_IsRidingVehicle(&g_entities[0]);
	if (!p_veh || !p_veh->m_pVehicleInfo || !p_veh->m_pVehicleInfo->cameraOverride || !p_veh->m_pParentEntity)
	{
		return nullptr;
	}
	return p_veh;
}
#else
extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, Vehicle_t* p_veh);

// the vehicle the player rides, if it sets the camera (cameraOverride)
static const centity_t* CG_VehCamRide(void)
{
	const centity_t* p_veh;

	if (!cg.snap || !cg.predictedPlayerState.m_iVehicleNum)
	{
		return NULL;
	}
	p_veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
	if (!p_veh->m_pVehicle || !p_veh->m_pVehicle->m_pVehicleInfo || !p_veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
	{
		return NULL;
	}
	return p_veh;
}
#endif

static const float* CG_VehCamScales(const vehicleInfo_t* info)
{
	switch (info->type)
	{
	case VH_SPEEDER:
		return vehCamSpeederScales;
	case VH_ANIMAL:
		return vehCamAnimalScales;
	case VH_FIGHTER:
		return vehCamFighterScales;
	default:
		return NULL;
	}
}

// the speed effects' scales while the player pilots the vehicle, else none
#ifdef SP_GAME
static const float* CG_VehCamPilotScales()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
	if (!p_veh || p_veh->m_pPilot != &g_entities[0])
	{
		return nullptr;
	}
	return CG_VehCamScales(p_veh->m_pVehicleInfo);
}
#else
static const float* CG_VehCamPilotScales(void)
{
	const centity_t* p_veh = CG_VehCamRide();

	if (!p_veh || cg.predictedPlayerState.generic1) //a passenger
	{
		return NULL;
	}
	return CG_VehCamScales(p_veh->m_pVehicle->m_pVehicleInfo);
}
#endif

// a critically damped spring toward the target (no overshoot of its own); ease = about the time it takes
static float CG_VehCamEase(const float cur, const float target, float* rate, const float ease, const float dt)
{
	const float omega = 2.0f / ease;
	const float x = omega * dt;
	const float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
	const float change = cur - target;
	const float step = (*rate + omega * change) * dt;
	*rate = (*rate - omega * step) * e;
	return target + (change + step) * e;
}

static void CG_VehCamUpdate(void)
{
#ifdef SP_GAME
	if (cg.time == vehCamTime)
	{
		return;
	}
#else
	const centity_t* p_veh;
	float speed_frac = 0.0f, boost_frac = 0.0f, roll = 0.0f;
#endif
	const float dt = vehCamTime && cg.time > vehCamTime ? (cg.time - vehCamTime) * 0.001f : 0.0f;

#ifdef SP_GAME
	vehCamTime = cg.time;
	const Vehicle_t* p_veh = CG_VehCamRide();
	float speed_frac = 0.0f, boost_frac = 0.0f, roll = 0.0f;
	if (p_veh)
	{
		const vehicleInfo_t* info = p_veh->m_pVehicleInfo;
		if (CG_VehCamPilotScales() && p_veh->m_pParentEntity->client)
		{
			const float speed = p_veh->m_pParentEntity->client->ps.speed;
#else
	if (cg.time == vehCamTime)
	{
		return;
	}
	vehCamTime = cg.time;
	p_veh = CG_VehCamRide();
	if (p_veh)
	{
		const vehicleInfo_t* info = p_veh->m_pVehicle->m_pVehicleInfo;
		if (CG_VehCamPilotScales())
		{
			const float speed = cg.predictedVehicleState.speed;
#endif
			if (info->speedMax > 0.0f)
			{
				speed_frac = Com_Clamp(0.0f, 1.0f, speed / info->speedMax);
			}
			if (info->turboSpeed > info->speedMax)
			{
				boost_frac = Com_Clamp(0.0f, 1.0f, (speed - info->speedMax) / (info->turboSpeed - info->speedMax));
			}
		}
		// a part of the bank, by its sine: a ship on its side or upside down never turns the picture over
#ifdef SP_GAME
		roll = cg_vehCamRoll.value * RAD2DEG(sinf(DEG2RAD(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles[ROLL])));
#else
		roll = cg_vehCamRoll.value * RAD2DEG(sinf(DEG2RAD(p_veh->lerpAngles[ROLL])));
#endif
	}
	if (dt > 0.0f && dt < 0.5f)
	{
		vehCamSpeed = CG_VehCamEase(vehCamSpeed, speed_frac, &vehCamSpeedRate, VEH_CAM_SPEED_EASE, dt);
		vehCamBoost = CG_VehCamEase(vehCamBoost, boost_frac, &vehCamBoostRate, VEH_CAM_BOOST_EASE, dt);
		vehCamRoll = CG_VehCamEase(vehCamRoll, roll, &vehCamRollRate, VEH_CAM_ROLL_EASE, dt);
	}
	else
	{
		vehCamSpeed = speed_frac;
		vehCamBoost = boost_frac;
		vehCamRoll = roll;
		vehCamSpeedRate = vehCamBoostRate = vehCamRollRate = 0.0f;
	}
		}

// the kick: from the springs' rate, so a jump of speed (a boost) pulls the camera out a little further at first
static float CG_VehCamPunch(void)
{
	return Com_Clamp(-0.5f, 1.0f, (vehCamSpeedRate + vehCamBoostRate) * 0.5f);
}

static float CG_VehCamFxScale(void)
{
	return Com_Clamp(0.0f, 2.0f, cg_vehCamFx.value);
}

// how far the player's preset moves a vehicle's camera: by its range against a normal 80 (x 1 .. 3)
#ifdef SP_GAME
static float CG_VehCamSizeScale(const Vehicle_t * p_veh)
{
	return Com_Clamp(1.0f, 3.0f, p_veh->m_pVehicleInfo->cameraRange / 80.0f);
}
#else
static float CG_VehCamSizeScale(const centity_t * p_veh)
{
	return Com_Clamp(1.0f, 3.0f, p_veh->m_pVehicle->m_pVehicleInfo->cameraRange / 80.0f);
}
#endif

// x the vehicle's camera range: the player's preset and vehcam distance, the pilot's speed
static float CG_VehCamRangeScale(void)
{
#ifndef SP_GAME
	float scale;
	const float* k;
#endif
	CG_VehCamUpdate();
	if (!CG_VehCamRide())
	{
		return 1.0f;
	}
#ifdef SP_GAME
	float scale = Com_Clamp(0.5f, 3.0f, cg_vehCamDistance.value);
#else
	scale = Com_Clamp(0.5f, 3.0f, cg_vehCamDistance.value);
#endif
	if (cg_vehCamPreset.integer)
	{
		// the preset's range against the normal one (80 .. 90 = x 1): Far 150 = x 1.36, Very Far 250 = x 1.85
		const float range = cg_thirdPersonRange.value;
		const float ratio = range > 90.0f ? range / 90.0f : range < 80.0f ? (range > 1.0f ? range / 80.0f : 0.0125f) : 1.0f;
		scale *= Com_Clamp(0.5f, 2.5f, powf(ratio, 0.6f));
	}
#ifdef SP_GAME
	const float* k = CG_VehCamPilotScales();
#else
	k = CG_VehCamPilotScales();
#endif
	if (k)
	{
		scale *= 1.0f + CG_VehCamFxScale() * (k[0] * vehCamSpeed + k[1] * vehCamBoost + k[2] * CG_VehCamPunch());
	}
	return scale;
}

// degrees wider for the pilot's speed
static float CG_VehCamFov(void)
{
#ifdef SP_GAME
	CG_VehCamUpdate();
	const float* k = CG_VehCamPilotScales();
#else
	const float* k;

	CG_VehCamUpdate();
	k = CG_VehCamPilotScales();
#endif
	if (!k)
	{
		return 0.0f;
	}
	return CG_VehCamFxScale() * (k[3] * vehCamSpeed + k[4] * vehCamBoost + k[5] * CG_VehCamPunch());
}

// the player's preset on the vehicle camera's height, side offset and pitch (cg_vehCamPreset)
#ifdef SP_GAME
static float CG_VehCamVertAdd()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
#else
static float CG_VehCamVertAdd(void)
{
	const centity_t* p_veh = CG_VehCamRide();
#endif
	if (!p_veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, (cg_thirdPersonVertOffset.value - 16.0f) * CG_VehCamSizeScale(p_veh));
}

#ifdef SP_GAME
static float CG_VehCamHorzAdd()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
#else
static float CG_VehCamHorzAdd(void)
{
	const centity_t* p_veh = CG_VehCamRide();
#endif
	if (!p_veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, cg_thirdPersonHorzOffset.value * CG_VehCamSizeScale(p_veh));
}

static float CG_VehCamPitchAdd(void)
{
	if (!CG_VehCamRide() || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-20.0f, 20.0f, cg_thirdPersonPitchOffset.value);
}

// about -1 .. 1 from three sines (6.8, 11.3, 18 Hz): no beat the eye picks up
static float CG_VehCamWobble(const float t, const float seed)
{
	return 0.5f * sinf(t * 71.0f + seed) + 0.3f * sinf(t * 113.1f + seed * 2.3f) + 0.2f * sinf(t * 42.7f + seed * 0.7f);
}

// the lean into the bank and the boost's shake, on the final view angles (only the picture: the aim does not use them)
static void CG_VehCamTilt(vec3_t angles)
{
#ifdef SP_GAME
	CG_VehCamUpdate();
	const float fx = CG_VehCamFxScale();
	if (!CG_VehCamRide() || fx <= 0.0f)
	{
		return;
	}
	angles[ROLL] += fx * vehCamRoll;
#else
	const centity_t* veh;
	const float fx = CG_VehCamFxScale();

	CG_VehCamUpdate();
	veh = CG_VehCamRide();
	if (!veh || fx <= 0.0f)
	{
		return;
	}
	if (!BG_UnrestrainedPitchRoll(&cg.predictedPlayerState, veh->m_pVehicle))
	{
		// (a ship flown with bg_fighterAltControl rolls the view itself)
		angles[ROLL] += fx * vehCamRoll;
	}
#endif
	if (CG_VehCamPilotScales())
	{
		const float punch = CG_VehCamPunch();
		const float amp = Com_Clamp(0.0f, 2.0f, cg_vehCamShake.value) * fx
			* (0.25f * vehCamBoost + 0.6f * (punch > 0.0f ? punch : 0.0f)); // degrees
		if (amp > 0.001f)
		{
			const float t = (cg.time % 100000) * 0.001f;
			angles[PITCH] += amp * CG_VehCamWobble(t, 0.0f);
			angles[YAW] += 0.6f * amp * CG_VehCamWobble(t, 1.7f);
			angles[ROLL] += 1.2f * amp * CG_VehCamWobble(t, 3.1f);
		}
	}
}

// (2026-12-14) "vehcam": the vehicle camera's distance (cg_vehCamDistance) - steps normal, far, very far, close; or
// "vehcam <0.5 .. 3>". For a key: bind <key> vehcam
void CG_VehicleCam_f(void)
{
#ifdef SP_GAME
	static constexpr float steps[4] = { 1.0f, 1.35f, 1.75f, 0.8f };
#else
	static const float steps[4] = { 1.0f, 1.35f, 1.75f, 0.8f };
#endif
	static const char* names[4] = { "normal", "far", "very far", "close" };
#ifdef SP_GAME
	float value;
#else
	const char* name = "custom";
	float value;
	int i;
#endif
	if (cgi_Argc() > 1)
	{
		value = Com_Clamp(0.5f, 3.0f, (float)(atof(CG_Argv(1))));
	}
	else
	{
		int nearest = 0;
#ifdef SP_GAME
		for (int i = 1; i < 4; i++)
		{
#else
		for (i = 1; i < 4; i++)
		{
#endif
			if (fabsf(steps[i] - cg_vehCamDistance.value) < fabsf(steps[nearest] - cg_vehCamDistance.value))
			{
				nearest = i;
			}
		}
		value = steps[(nearest + 1) % 4];
		}
#ifdef SP_GAME
	const char* name = "custom";
#endif
	for (int i = 0; i < 4; i++)
	{
		if (fabsf(steps[i] - value) < 0.001f)
		{
			name = names[i];
		}
	}
	cgi_Cvar_Set("cg_vehCamDistance", va("%.2f", value));
	cgi_Cvar_Update(&cg_vehCamDistance); // (a second "vehcam" in the same frame steps on from here)
#ifdef SP_GAME
	CG_Printf("Vehicle camera: %s (x%.2f)\n", name, value);
	CG_CenterPrint(va("Vehicle camera: %s", name), static_cast<int>(SCREEN_HEIGHT * 0.3f));
	}

/*
=============================================================================

  MODEL TESTING

The viewthing and gun positioning tools from Q2 have been integrated and
enhanced into a single model testing facility.

Model viewing can begin with either "testmodel <modelname>" or "testgun <modelname>".

The names must be the full pathname after the basedir, like
"models/weapons/v_launch/tris.md3" or "players/male/tris.md3"

Testmodel will create a fake entity 100 units in front of the current view
position, directly facing the viewer.  It will remain immobile, so you can
move around it to view it from different angles.

Testgun will cause the model to follow the player around and supress the real
view weapon model.  The default frame 0 of most guns is completely off screen,
so you will probably have to cycle a couple frames to see it.

"nextframe", "prevframe", "nextskin", and "prevskin" commands will change the
frame or skin of the testmodel.  These are bound to F5, F6, F7, and F8 in
q3default.cfg.

If a gun is being tested, the "gun_x", "gun_y", and "gun_z" variables will let
you adjust the positioning.

Note that none of the model testing features update while the game is paused, so
it may be convenient to test with deathmatch set to 1 so that bringing down the
console doesn't pause the game.

=============================================================================
*/

/*
Ghoul2 Insert Start
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestG2Model_f()
{
	vec3_t angles{};

	memset(&cg.testModelEntity, 0, sizeof cg.testModelEntity);
	const auto ghoul2 = new CGhoul2Info_v;
	cg.testModelEntity.ghoul2 = ghoul2;
	if (cgi_Argc() < 2)
	{
		return;
	}

	Q_strncpyz(cg.testModelName, CG_Argv(1), MAX_QPATH);
	cg.testModelEntity.hModel = cgi_R_RegisterModel(cg.testModelName);

	cg.testModel = gi.G2API_InitGhoul2Model(*cg.testModelEntity.ghoul2, cg.testModelName, cg.testModelEntity.hModel,
		NULL_HANDLE, NULL_HANDLE, 0, 0);
	cg.testModelEntity.radius = 100.0f;

	if (cgi_Argc() == 3)
	{
		cg.testModelEntity.backlerp = atof(CG_Argv(2));
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (!cg.testModelEntity.hModel)
	{
		CG_Printf("Can't register model\n");
		return;
	}

	VectorMA(cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin);

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis(angles, cg.testModelEntity.axis);
}

void CG_ListModelSurfaces_f()
{
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_ListSurfaces(&ghoul2[cg.testModel]);
}

void CG_ListModelBones_f()
{
	// test to see if we got enough args
	if (cgi_Argc() < 2)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_ListBones(&ghoul2[cg.testModel], atoi(CG_Argv(1)));
}

void CG_TestModelSurfaceOnOff_f()
{
	// test to see if we got enough args
	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_SetSurfaceOnOff(&ghoul2[cg.testModel], CG_Argv(1), atoi(CG_Argv(2)));
}

void CG_TestModelSetAnglespre_f()
{
	vec3_t angles{};

	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	angles[0] = atof(CG_Argv(2));
	angles[1] = atof(CG_Argv(3));
	angles[2] = atof(CG_Argv(4));
	gi.G2API_SetBoneAngles(&ghoul2[cg.testModel], CG_Argv(1), angles, BONE_ANGLES_PREMULT, POSITIVE_X, POSITIVE_Z,
		POSITIVE_Y, nullptr, 0, 0);
}

void CG_TestModelSetAnglespost_f()
{
	vec3_t angles{};

	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	angles[0] = atof(CG_Argv(2));
	angles[1] = atof(CG_Argv(3));
	angles[2] = atof(CG_Argv(4));
	gi.G2API_SetBoneAngles(&ghoul2[cg.testModel], CG_Argv(1), angles, BONE_ANGLES_POSTMULT, POSITIVE_X, POSITIVE_Z,
		POSITIVE_Y, nullptr, 0, 0);
}

void CG_TestModelAnimate_f()
{
	char boneName[100] = {};
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	strcpy(boneName, CG_Argv(1));
	gi.G2API_SetBoneAnim(&ghoul2[cg.testModel], boneName, atoi(CG_Argv(2)), atoi(CG_Argv(3)), BONE_ANIM_OVERRIDE_LOOP,
		atof(CG_Argv(4)), cg.time, -1, -1);
}
#else
	Com_Printf("Vehicle camera: %s (x%.2f)\n", name, value);
	CG_CenterPrint(va("Vehicle camera: %s", name), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH);
}
#endif

/*
Ghoul2 Insert End
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestModel_f(void)
{
#ifdef SP_GAME
	vec3_t angles{};
#else
	vec3_t angles = { 0 };
#endif

	memset(&cg.testModelEntity, 0, sizeof cg.testModelEntity);
	if (cgi_Argc() < 2)
	{
		return;
	}

	Q_strncpyz(cg.testModelName, CG_Argv(1), MAX_QPATH);
	cg.testModelEntity.hModel = cgi_R_RegisterModel(cg.testModelName);

	if (cgi_Argc() == 3)
	{
		cg.testModelEntity.backlerp = atof(CG_Argv(2));
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (!cg.testModelEntity.hModel)
	{
		SHR_CG_Printf("Can't register model\n");
		return;
	}

	VectorMA(cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin);

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.SHR_refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis(angles, cg.testModelEntity.axis);
#ifndef SP_GAME
	cg.testGun = qfalse;
#endif
}

void CG_TestModelNextFrame_f(void)
{
	cg.testModelEntity.frame++;
	SHR_CG_Printf("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelPrevFrame_f(void)
{
	cg.testModelEntity.frame--;
	if (cg.testModelEntity.frame < 0)
	{
		cg.testModelEntity.frame = 0;
	}
	SHR_CG_Printf("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelNextSkin_f(void)
{
	cg.testModelEntity.skinNum++;
	SHR_CG_Printf("skin %i\n", cg.testModelEntity.skinNum);
}

void CG_TestModelPrevSkin_f(void)
{
	cg.testModelEntity.skinNum--;
	if (cg.testModelEntity.skinNum < 0)
	{
		cg.testModelEntity.skinNum = 0;
	}
	SHR_CG_Printf("skin %i\n", cg.testModelEntity.skinNum);
}

#ifdef SP_GAME
static void CG_AddTestModel(void)
{
	cgi_R_AddRefEntityToScene(&cg.testModelEntity);
}

//============================================================================

/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
void CG_CalcVrect()
{
	constexpr int size = 100;

	cg.refdef.width = static_cast<double>(cgs.glconfig.vidWidth) * size * 0.01;
	cg.refdef.height = static_cast<double>(cgs.glconfig.vidHeight) * size * 0.01;

	// the whole screen stays whole, also with an odd size (Windows at 150%: 1707 x 1067): RendMD took one pixel less
	// for a view in a window and left out the blades, the dust, the heat and SMAA
	if (size < 100)
	{
		cg.refdef.width &= ~1;
		cg.refdef.height &= ~1;
	}

	cg.refdef.x = (static_cast<double>(cgs.glconfig.vidWidth) - cg.refdef.width) * 0.5;
	cg.refdef.y = (static_cast<double>(cgs.glconfig.vidHeight) - cg.refdef.height) * 0.5;
}

//==============================================================================
//==============================================================================
constexpr auto CAMERA_DAMP_INTERVAL = 50;

constexpr auto CAMERA_CROUCH_NUDGE = 6;

#include "game/md_camerawall.h"
static vec3_t cameramins = { -CAMERA_SIZE, -CAMERA_SIZE, -CAMERA_SIZE };
static vec3_t cameramaxs = { CAMERA_SIZE, CAMERA_SIZE, CAMERA_SIZE };
vec3_t camerafwd, cameraup, camerahorizdir;

vec3_t cameraFocusAngles, cameraFocusLoc;
// kjk Q-0016: how far the aim point was pulled in by a wall or ceiling this frame
static vec3_t cameraTargetClip;
vec3_t cameraIdealTarget, cameraIdealLoc;
vec3_t cameraCurTarget = { 0, 0, 0 }, cameraCurLoc = { 0, 0, 0 };
vec3_t cameraOldLoc = { 0, 0, 0 }, cameraNewLoc = { 0, 0, 0 };
int cameraLastFrame = 0;

float cameraLastYaw = 0;
float cameraStiffFactor = 0.0f;

/*
===============
Notes on the camera viewpoint in and out...

cg.refdef.vieworg
--at the start of the function holds the player actor's origin (center of player model).
--it is set to the final view location of the camera at the end of the camera code.
cg.refdefViewAngles
--at the start holds the client's view angles
--it is set to the final view angle of the camera at the end of the camera code.

===============
*/

/*
===============
CG_CalcIdealThirdPersonViewTarget

===============
*/
#define LONG_LEAP_CAMERA_RANGE	70.0f	// force long leap: this much further back
#define LONG_LEAP_CAMERA_DROP	16.0f	// and aimed this much lower (the body, not above the head)
#define LONG_LEAP_CAMERA_SPEED	4.0f	// easing in and out: 1 / 4 s
#else
//============================================================================

/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
void CG_CalcVrect(void)
{
	int size = 0;

	// the intermission should allways be full screen
	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		size = 100;
	}
	else
	{
		// bound normal viewsize
		if (cg_viewsize.integer < 30)
		{
			trap->Cvar_Set("cg_viewsize", "30");
			trap->Cvar_Update(&cg_viewsize);
			size = 30;
		}
		else if (cg_viewsize.integer > 100)
		{
			trap->Cvar_Set("cg_viewsize", "100");
			trap->Cvar_Update(&cg_viewsize);
			size = 100;
		}
		else
		{
			size = cg_viewsize.integer;
		}
	}
	cg.refdef.width = cgs.glconfig.vidWidth * size / 100;
	cg.refdef.height = cgs.glconfig.vidHeight * size / 100;

	// the whole screen stays whole, also with an odd size, see above
	if (size < 100)
	{
		cg.refdef.width &= ~1;
		cg.refdef.height &= ~1;
	}

	cg.refdef.x = (cgs.glconfig.vidWidth - cg.refdef.width) / 2;
	cg.refdef.y = (cgs.glconfig.vidHeight - cg.refdef.height) / 2;
}
#endif

/*
===============
CG_LongLeapCameraBlend

0..1: how far the third person camera has eased into the force long leap view (the leap and its landing slide).
In the flying pose the body lies below the usual (head height) camera, so the camera moves back and aims lower.
As MP; off with g_longLeapCinematic 1 (SP's spinning slow motion camera instead).
===============
*/
static float CG_LongLeapCameraBlend(void)
{
	static float blend = 0.0f;
	static int lastTime = 0;
	const int anim = cg.predictedPlayerState.legsAnim;
	const qboolean leaping = (qboolean)(cg.renderingThirdPerson
#ifdef SP_GAME
		&& !(g_longLeapCinematic && g_longLeapCinematic->integer)
		&& (anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCELONGLEAP_ATTACK || anim == BOTH_FORCELONGLEAP_ATTACK2
			|| anim == BOTH_FORCELONGLEAP_LAND || anim == BOTH_FORCELONGLEAP_LAND2
			|| anim == BOTH_FORCEJUMPDASH_START || anim == BOTH_FORCEJUMPDASH_ATTACK || anim == BOTH_FORCEJUMPDASH_LAND));
#else
		&& (anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCELONGLEAP_ATTACK || anim == BOTH_FORCELONGLEAP_ATTACK2
			|| anim == BOTH_FORCELONGLEAP_LAND || anim == BOTH_FORCELONGLEAP_LAND2
			|| anim == BOTH_FORCEJUMPDASH_START || anim == BOTH_FORCEJUMPDASH_ATTACK || anim == BOTH_FORCEJUMPDASH_LAND));
#endif

	if (cg.time != lastTime)
	{
		float step = (cg.time - lastTime) * 0.001f * LONG_LEAP_CAMERA_SPEED;

		if (step < 0.0f || step > 1.0f)
		{// map change, pause
			step = 1.0f;
		}
		lastTime = cg.time;
		blend += leaping ? step : -step;
		if (blend < 0.0f)
		{
			blend = 0.0f;
		}
		else if (blend > 1.0f)
		{
			blend = 1.0f;
		}
	}
	return blend;
}

#ifdef SP_GAME
// (DH 2026-12-02) Third person: a step up moves the box at once and the camera's target with it. At normal speed nothing
// smoothed that (cg.stepChange is only fed while timescale is under 1; cg_smoothPlayerPos spreads a step over three
// or four frames). Up a flight of 16-unit steps the picture jolted with every step - and since the foot IK holds
// the figure's pelvis back at a step, the figure bobbed in the picture ("die Kamera shaked so beim Hochlaufen", DH).
// The part of a rise that no upward speed explains (on world ground) is taken off the camera's target and given
// back at 0.55 times his speed over the ground (at least 40 units a second); at most 32 units.
//   cg_thirdPersonStepSmooth 1 (0 = as before; +2 = a line per frame)
static vmCvar_t cg_thirdPersonStepSmooth;
#endif

// (SP cg_view.cpp, DH 2026-12-02) Third person: a step up moves the box at once and the camera's target with it. In MP
// only the first-person view smooths a step (CG_StepOffset); up a flight of 16-unit steps the third-person picture
// jolted with every step - and since the foot IK holds the figure's pelvis back at a step, the figure bobbed in the
// picture. The part of a rise that no upward speed explains (on world ground) is taken off the camera's target and
// given back at 0.55 times his speed over the ground (at least 40 units a second); at most 32 units.
//   cg_thirdPersonStepSmooth 1 (0 = as before; +2 = a line per frame)
static float CG_ThirdPersonStepHold(void)
{
#ifdef SP_GAME
	static qboolean registered = qfalse;
#endif
	static float hold = 0.0f, last_z = 0.0f;
	static int last_time = 0;
#ifdef SP_GAME
	if (!registered)
	{
		cgi_Cvar_Register(&cg_thirdPersonStepSmooth, "cg_thirdPersonStepSmooth", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
#endif
	if (cg.time == last_time)
	{
		return cg_thirdPersonStepSmooth.integer & 1 ? hold : 0.0f; // asked again in the same frame
	}
#ifdef SP_GAME
	cgi_Cvar_Update(&cg_thirdPersonStepSmooth);
#endif
	const playerState_t* ps = &cg.predictedPlayerState;
	const int dt = cg.time - last_time;
	float rise = 0.0f;
#ifdef SP_GAME
	if (!cg_thirdPersonStepSmooth.integer || last_time == 0 || dt <= 0 || dt > 200 || in_camera || ps->pm_type != PM_NORMAL)
	{
#else
	if (!cg_thirdPersonStepSmooth.integer || last_time == 0 || dt <= 0 || dt > 200 || ps->pm_type != PM_NORMAL)
	{
#endif
		hold = 0.0f;
	}
	else
	{
		const float seconds = (float)(dt) * 0.001f;
		rise = ps->origin[2] - last_z - ps->velocity[2] * seconds;
		if (ps->groundEntityNum == ENTITYNUM_WORLD && rise > 0.5f && rise < 24.0f)
		{
			hold += rise;
			if (hold > 32.0f)
			{
				hold = 32.0f;
			}
		}
		// given back at 0.55 times his speed over the ground (a flight of stairs half as high as long: the camera
		// climbs it evenly, with no lag left over), at least 40 units a second
		float back = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]) * 0.55f;
		if (back < 40.0f)
		{
			back = 40.0f;
		}
		hold -= back * seconds;
		if (hold < 0.0f)
		{
			hold = 0.0f;
		}
	}
	last_z = ps->origin[2];
	last_time = cg.time;
	if (cg_thirdPersonStepSmooth.integer & 2)
	{
		Com_Printf("KAMSTUFE t %d z %.1f rise %.1f hold %.1f on %d\n", cg.time, ps->origin[2], rise, hold, cg_thirdPersonStepSmooth.integer & 1);
	}
	return cg_thirdPersonStepSmooth.integer & 1 ? hold : 0.0f;
	}

#ifdef SP_GAME
// The camera at the player's own dead body, when the physics moves it (a Jolt ragdoll): over its hips. The body's origin
// is no measure there: it is where the model has to be drawn for its pelvis to lie on the hips, which can be under the
// floor, and the dead's view height is 12 (MP 16) below it. The camera started inside the floor and came out under the map.
// qfalse: no such body, 'focus' stays.
extern qboolean G_JoltRagHips(const gentity_t * ent, int time, vec3_t hips); // g_ragphys
#define CAMERA_BODY_RISE	12.0f
#endif

static qboolean CG_BodyFocus(vec3_t focus)
{
	vec3_t hips = { 0 }, up = { 0 };
	trace_t trace;
	const int num = cg.snap->ps.clientNum;
#ifdef SP_GAME
	if (cg.snap->ps.stats[STAT_HEALTH] > 0 || num < 0 || num >= MAX_CLIENTS || !G_JoltRagHips(&g_entities[num], cg.time, hips))
	{
#else
	if (cg.snap->ps.stats[STAT_HEALTH] > 0 || num < 0 || num >= MAX_CLIENTS || !CG_JoltRagHips(&cg_entities[num], hips))
	{
#endif
		return qfalse;
	}
	VectorCopy(hips, up);
	up[2] += CAMERA_BODY_RISE + CAMERA_SIZE;
	CG_Trace(&trace, hips, vec3_origin, vec3_origin, up, num, MASK_CAMERACLIP);
	VectorCopy(trace.startsolid ? up : trace.endpos, focus);
	focus[2] -= CAMERA_SIZE;
	return qtrue;
	}

#ifdef SP_GAME
static void CG_CalcIdealThirdPersonViewTarget(void)
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}

	// Initialize IdealTarget
	const qboolean uses_view_entity =
		(cg.snap->ps.viewEntity && cg.snap->ps.viewEntity < ENTITYNUM_WORLD) ? qtrue : qfalse;

	VectorCopy(cg.refdef.vieworg, cameraFocusLoc);

	if (uses_view_entity == qtrue)
	{
		const gentity_t* gent = &g_entities[cg.snap->ps.viewEntity];

		if (gent->client &&
			(gent->client->NPC_class == CLASS_GONK ||
				gent->client->NPC_class == CLASS_INTERROGATOR ||
				gent->client->NPC_class == CLASS_SENTRY ||
				gent->client->NPC_class == CLASS_PROBE ||
				gent->client->NPC_class == CLASS_MOUSE ||
				gent->client->NPC_class == CLASS_R2D2 ||
				gent->client->NPC_class == CLASS_R5D2))
		{
			// Droids use a generic offset
			cameraFocusLoc[2] += 4;
			VectorCopy(cameraFocusLoc, cameraIdealTarget);
			return;
		}

		if (gent->client && (gent->client->ps.pm_flags & PMF_DUCKED && gent->client->ps.groundEntityNum != ENTITYNUM_NONE))
		{// if the player is crouched and on the ground, nudge the camera down a bit so it doesn't clip into the ground
			cameraFocusLoc[2] -= CAMERA_CROUCH_NUDGE * 4;
		}

		if (cg.snap->ps.eFlags & EF_MEDITATING)
		{
			cameraFocusLoc[2] -= CAMERA_CROUCH_NUDGE * 4;
		}
	}

	// Add in the new viewheight
	cameraFocusLoc[2] += cg.predictedPlayerState.viewheight;
	if (uses_view_entity == qfalse)
	{
		cameraFocusLoc[2] -= CG_ThirdPersonStepHold(); // (DH) a step up comes into the picture smoothly
		CG_BodyFocus(cameraFocusLoc);
	}

	if (cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += 192;
	}
	else if (cg.snap->ps.eFlags & EF_HELD_BY_WAMPA)
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] -= 48;
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_VOF)
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		//(2026-12-14) + the player's camera preset in a vehicle (cg_vehCamPreset)
		cameraIdealTarget[2] += cg.overrides.thirdPersonVertOffset + CG_VehCamVertAdd();
	}
	else if (cg.renderingThirdPerson &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING)) &&
		cg_saberLockCinematicCamera.integer && !CG_InCutscene())
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] -= 15.5f;
	}
	else if (cg.renderingThirdPerson &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN)) &&
		cg_AimingCinematicCamera.integer)
	{
		vec3_t forward = {};
		AngleVectors(cg.refdefViewAngles, forward, NULL, NULL);

		// Shorter forward distance so we don't zoom into the back of the head
		VectorMA(cameraFocusLoc, 64.0f, forward, cameraIdealTarget);
	}
	else
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += cg_thirdPersonVertOffset.value - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP;
	}

	// Crouch tweak
	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{ // if the player is crouched and on the ground, nudge the camera up a bit so it doesn't clip into the ground
		vec3_t nudgepos = {};
		trace_t trace;

		VectorCopy(cameraFocusLoc, nudgepos);
		nudgepos[2] += CAMERA_CROUCH_NUDGE;

		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, nudgepos,
			uses_view_entity ? cg.snap->ps.viewEntity : cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);

		if (trace.fraction < 1.0f)
		{
			VectorCopy(trace.endpos, cameraFocusLoc);
		}
		else
		{
			VectorCopy(nudgepos, cameraFocusLoc);
		}
	}

	// Meditation tweak
	if (cg.snap->ps.eFlags & EF_MEDITATING)
	{
		vec3_t nudgepos = {};
		trace_t trace;

		VectorCopy(cameraFocusLoc, nudgepos);
		nudgepos[2] += CAMERA_CROUCH_NUDGE;

		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, nudgepos,
			uses_view_entity ? cg.snap->ps.viewEntity : cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);

		if (trace.fraction < 1.0f)
		{
			VectorCopy(trace.endpos, cameraFocusLoc);
		}
		else
		{
			VectorCopy(nudgepos, cameraFocusLoc);
		}
	}
}

/*
===============
CG_CalcIdealThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewLocation(void)
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}

	const qboolean doing_dash_action =
		(cg.predictedPlayerState.communicatingflags & (1 << CF_DASHING)) ? qtrue : qfalse;

	// Override: explicit range
	if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_RNG)
	{
		//(2026-12-14) a vehicle: x the player's preset and vehcam distance, the pilot's chase camera pulls back with speed
		VectorMA(cameraIdealTarget, -cg.overrides.thirdPersonRange * CG_VehCamRangeScale(), camerafwd, cameraIdealLoc);
	}
	// Held by rancor
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_RANCOR) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		VectorMA(cameraIdealTarget,
			-180.0f * cg_entities[cg.snap->ps.clientNum].gent->activator->s.modelScale[0],
			camerafwd,
			cameraIdealLoc);
	}
	// Held by wampa
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_WAMPA) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator &&
		cg_entities[cg.snap->ps.clientNum].gent->activator->inuse)
	{
		VectorMA(cameraIdealTarget,
			-120.0f * cg_entities[cg.snap->ps.clientNum].gent->activator->s.modelScale[0],
			camerafwd,
			cameraIdealLoc);
	}
	// Held by sand creature
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const int sandEnt =
			cg_entities[cg.snap->ps.clientNum].gent->activator->s.number;

		VectorMA(cg_entities[sandEnt].lerpOrigin,
			-180.0f,
			camerafwd,
			cameraIdealLoc);
	}
	// Default third‑person range
	else
	{
		VectorMA(cameraIdealTarget, -(cg_thirdPersonRange.value + CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_RANGE), camerafwd, cameraIdealLoc);
	}

	// Force speed camera modulation
	if (doing_dash_action == qfalse &&
		cg.renderingThirdPerson &&
		(cg.snap->ps.forcePowersActive & (1 << FP_SPEED)) &&
		player->client->ps.forcePowerDuration[FP_SPEED])
	{
		const float time_left =
			player->client->ps.forcePowerDuration[FP_SPEED] - cg.time;

		const float length =
			FORCE_SPEED_DURATION *
			forceSpeedValue[FP_TableLevel(player->client->ps.forcePowerLevel[FP_SPEED])];

		const float amt =
			forceSpeedRangeMod[FP_TableLevel(player->client->ps.forcePowerLevel[FP_SPEED])];

		if (time_left < 500.0f)
		{
			// Start going back
			VectorMA(cameraIdealLoc, (time_left / 500.0f) * amt, camerafwd, cameraIdealLoc);
		}
		else if ((length - time_left) < 1000.0f)
		{
			// Start zooming in
			VectorMA(cameraIdealLoc, ((length - time_left) / 1000.0f) * amt, camerafwd, cameraIdealLoc);
		}
		else
		{
			VectorMA(cameraIdealLoc, amt, camerafwd, cameraIdealLoc);
		}
	}
}
#else
/*
===============
CG_CalcTargetThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewTarget(void)
{
	// ----------------------------------------------------------------------
	// Initialize camera focus location
	// ----------------------------------------------------------------------
	if (gCGHasFallVector == qtrue)
	{
		VectorCopy(gCGFallVector, cameraFocusLoc);
	}
	else
	{
		VectorCopy(cg.refdef.vieworg, cameraFocusLoc);
	}

	// Add in the new viewheight (eye height)
	cameraFocusLoc[2] += cg.snap->ps.viewheight;
	if (gCGHasFallVector == qfalse)
	{
		cameraFocusLoc[2] -= CG_ThirdPersonStepHold(); // a step up comes into the picture smoothly (SP)
		CG_BodyFocus(cameraFocusLoc);
	}

	// Base ideal target starts at focus location
	VectorCopy(cameraFocusLoc, cameraIdealTarget);

	if (CG_HeldBySandCreature())
	{
		// as SP: look at a point high above the victim
		cameraIdealTarget[2] += 192;
		return;
	}
	if (CG_HeldByWampa())
	{
		// as SP: look at a point below his eyes (he hangs in its hand)
		cameraIdealTarget[2] -= 48;
		return;
	}

	// ----------------------------------------------------------------------
	// Local aiming offsets (MP does NOT have cg.overrides)
	// ----------------------------------------------------------------------
	float localVertOffset = cg_thirdPersonVertOffset.value;

	// ----------------------------------------------------------------------
	// Vehicle camera overrides
	// ----------------------------------------------------------------------
	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];

		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			if (veh->m_pVehicle->m_pVehicleInfo->cameraPitchDependantVertOffset)
			{
				if (cg.snap->ps.viewangles[PITCH] > 0.0f)
				{
					localVertOffset = 130.0f + cg.predictedPlayerState.viewangles[PITCH] * -10.0f;
					if (localVertOffset < -170.0f)
					{
						localVertOffset = -170.0f;
					}
				}
				else if (cg.snap->ps.viewangles[PITCH] < 0.0f)
				{
					localVertOffset = 130.0f + cg.predictedPlayerState.viewangles[PITCH] * -5.0f;
					if (localVertOffset > 130.0f)
					{
						localVertOffset = 130.0f;
					}
				}
				else
				{
					localVertOffset = 30.0f;
				}
			}
			else
			{
				//(2026-12-14) + the player's camera preset (cg_vehCamPreset)
				localVertOffset = veh->m_pVehicle->m_pVehicleInfo->cameraVertOffset + CG_VehCamVertAdd();
			}
		}
		else if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo &&
			veh->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
		{
			localVertOffset = 0.0f;
		}
	}
	// ----------------------------------------------------------------------
	// Oversized / undersized gunner flags
	// ----------------------------------------------------------------------
	else if (cg.renderingThirdPerson == qtrue &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER)))
	{
		localVertOffset = 30.0f;
	}
	else if (cg.renderingThirdPerson == qtrue &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER)))
	{
		localVertOffset = 0.0f;
	}
	// ----------------------------------------------------------------------
	// Saber lock / aiming cinematic camera (also while it blends in or out)
	// ----------------------------------------------------------------------
	else if (CG_CameraBlending())
	{
		localVertOffset = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(
			localVertOffset - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP, AIM_CAMERA_VERT), SABERLOCK_CAMERA_VERT),
			GRASP_CAMERA_VERT);
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += localVertOffset;
		return;
	}

	// ----------------------------------------------------------------------
	// Default vertical offset
	// ----------------------------------------------------------------------
	VectorCopy(cameraFocusLoc, cameraIdealTarget);
	cameraIdealTarget[2] += localVertOffset - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP;
}

// (2026-10-13) cg_fighterCamTight: the pilot of a fighter gets a closer chase camera (x this of the vehicle's
// cameraRange) that does not swing out sideways and back when strafing
#define FIGHTER_CAM_TIGHT_RANGE	0.8f
static qboolean CG_FighterCamTight(const centity_t * veh)
{
	return (qboolean)(cg_fighterCamTight.integer
		&& veh && veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo
		&& veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER
		&& !cg.predictedPlayerState.generic1); //the pilot, not a passenger
}

// ------------------------------------------------------------------------------------------------------------------
// (2026-12-16) SP's slow motion camera (cg_ents.cpp CG_MatrixEffect / CG_StasisEffect): while the server's slow motion
// runs (g_combat.c G_StartMatrixEffect, EV_MATRIX_EFFECT) the matrix effect circles the third person camera around the
// player once a spin, dips it and pulls it back; with MEF_LOOK_AT_ENEMY it turns towards the enemy. The timescale is
// the server's.
// ------------------------------------------------------------------------------------------------------------------
static struct
{
	qboolean active;
	int kind;
	int focus;
	int enemy;
	int start;
	int length;
	int flags;
	float effectTime;
} cg_matrixEffect;

typedef struct
{
	qboolean ang, pof, rng;
	float angle, pitch, range;
} cgMatrixCam_t;

void CG_MatrixEffectEvent(const entityState_t * es)
{
	if (es->time2 <= 0)
	{
		cg_matrixEffect.active = qfalse; // the server ended it
		return;
	}
	cg_matrixEffect.active = qtrue;
	cg_matrixEffect.kind = es->generic1;
	cg_matrixEffect.focus = es->otherEntityNum;
	cg_matrixEffect.enemy = es->otherentityNum2;
	cg_matrixEffect.start = es->time;
	cg_matrixEffect.length = es->time2;
	cg_matrixEffect.flags = (int)es->angles2[2];
	cg_matrixEffect.effectTime = es->angles2[1] > 0.0f ? es->angles2[1] : 1000.0f;
}

// this frame's camera changes (SP's cg.overrides): none while no slow motion runs
static qboolean CG_MatrixCamera(cgMatrixCam_t * cam)
{
	memset(cam, 0, sizeof * cam);
	if (!cg_matrixEffect.active)
	{
		return qfalse;
	}
	const float total = (float)(cg.time - cg_matrixEffect.start);
	if (total > cg_matrixEffect.length || cg.intermissionStarted || total < 0.0f)
	{
		cg_matrixEffect.active = qfalse;
		return qfalse;
	}
	const float effect_time = cg_matrixEffect.effectTime;
	const int flags = cg_matrixEffect.flags;
	const float elapsed = flags & MEF_MULTI_SPIN ? fmodf(total, effect_time) : total; // (as SP: only a multi spin starts over)

	if (flags & MEF_LOOK_AT_ENEMY && cg_matrixEffect.enemy >= 0 && cg_matrixEffect.enemy < ENTITYNUM_WORLD
		&& cg_matrixEffect.focus >= 0 && cg_matrixEffect.focus < ENTITYNUM_WORLD)
	{
		vec3_t to_enemy, to_enemy_angles;
		const float half = effect_time / 2.0f;
		float x = 1.0f;

		VectorSubtract(cg_entities[cg_matrixEffect.focus].lerpOrigin, cg_entities[cg_matrixEffect.enemy].lerpOrigin,
			to_enemy);
		vectoangles(to_enemy, to_enemy_angles);
		cam->ang = qtrue;
		cam->angle = AngleNormalize180(to_enemy_angles[YAW] - cg_entities[cg_matrixEffect.focus].lerpAngles[YAW] + 145.0f);
		if (elapsed > half)
		{
			x -= (elapsed - half) / half;
		}
		cam->angle *= x;
	}
	if (cg_matrixEffect.kind != MATRIX_KIND_MATRIX)
	{
		return qtrue; // a stasis effect: no spin, dip or pull back
	}
	if (!(flags & MEF_NO_SPIN))
	{
		cam->ang = qtrue;
		cam->angle = 360.0f * elapsed / effect_time;
		if (flags & MEF_REVERSE_SPIN)
		{
			cam->angle *= -1.0f;
		}
	}
	if (!(flags & MEF_NO_VERTBOB))
	{
		cam->pof = qtrue;
		cam->pitch = cg_thirdPersonPitchOffset.value;
		if (elapsed < effect_time * 0.33f)
		{
			cam->pitch -= 30.0f * elapsed / (effect_time * 0.33f);
		}
		else if (elapsed > effect_time * 0.66f)
		{
			cam->pitch -= 30.0f * (effect_time - elapsed) / (effect_time * 0.33f);
		}
		else
		{
			cam->pitch -= 30.0f;
		}
	}
	if (!(flags & MEF_NO_RANGEVAR))
	{
		cam->rng = qtrue;
		cam->range = cg_thirdPersonRange.value;
		if (elapsed < effect_time * 0.33f)
		{
			cam->range += 80.0f * elapsed / (effect_time * 0.33f);
		}
		else if (elapsed > effect_time * 0.66f)
		{
			cam->range += 80.0f * (effect_time - elapsed) / (effect_time * 0.33f);
		}
		else
		{
			cam->range += 80.0f;
		}
	}
	return qtrue;
}

/*
===============
CG_CalcTargetThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewLocation(void)
{
	float length = cg_thirdPersonRange.value;

	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			//override the range with what the vehicle wants it to be
			length = veh->m_pVehicle->m_pVehicleInfo->cameraRange;
			if (CG_FighterCamTight(veh))
			{
				//(2026-10-13) closer, and steady when strafing
				length *= FIGHTER_CAM_TIGHT_RANGE;
			}
			else if (veh->playerState->hackingTime)
			{
				length += fabs((float)veh->playerState->hackingTime / MAX_STRAFE_TIME) * 100.0f;
			}
			//(2026-12-14) x the player's preset and vehcam distance, the pilot's chase camera pulls back with speed
			length *= CG_VehCamRangeScale();
		}
	}

	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_RANCOR)
		//only possibility for now, may add Wampa and sand creature later
	{
		//stay back
		length = 120.0f;
	}
	else if (CG_HeldBySandCreature())
	{
		// as SP: the camera stands in front of the creature, measured from the creature itself
		VectorMA(CG_HeldBySandCreature()->lerpOrigin, -180.0f, camerafwd, cameraIdealLoc);
		return;
	}
	else if (CG_HeldByWampa())
	{
		// as SP: 120 x the wampa's size back from that point
		const float time_left = CG_HeldByWampa()->modelScale[0] > 0.0f ? CG_HeldByWampa()->modelScale[0] : 1.0f;
		VectorMA(cameraIdealTarget, -120.0f * time_left, camerafwd, cameraIdealLoc);
		return;
	}

	// force long leap: further back, so the whole (flying) body is seen
	length += CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_RANGE;

	if (CG_CameraBlending())
	{
		length = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(length, AIM_CAMERA_RANGE),
			SABERLOCK_CAMERA_RANGE), GRASP_CAMERA_RANGE);
	}

	{
		cgMatrixCam_t matrix_cam;
		if (CG_MatrixCamera(&matrix_cam) && matrix_cam.rng)
		{
			length = matrix_cam.range; // (2026-12-16) SP's slow motion pulls the camera back
		}
	}

	VectorMA(cameraIdealTarget, -length, camerafwd, cameraIdealLoc);
}
#endif

static void CG_ResetThirdPersonViewDamp(void)
{
	trace_t trace;

	// Cap the pitch within reasonable limits
	if (cameraFocusAngles[PITCH] > 89.0)
	{
		cameraFocusAngles[PITCH] = 89.0;
	}
	else if (cameraFocusAngles[PITCH] < -89.0)
	{
		cameraFocusAngles[PITCH] = -89.0;
	}

	AngleVectors(cameraFocusAngles, camerafwd, NULL, cameraup);

	// Set the cameraIdealTarget
	CG_CalcIdealThirdPersonViewTarget();

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();

	// Now, we just set everything to the new positions.
	VectorCopy(cameraIdealLoc, cameraCurLoc);
	VectorCopy(cameraIdealTarget, cameraCurTarget);

	// First thing we do is trace from the first person viewpoint out to the new target location.
#ifdef SP_GAME
	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum,
		MASK_CAMERACLIP);
#else
	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.snap->ps.clientNum, MASK_CAMERACLIP);
#endif
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurTarget);
	}

	// Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
#ifdef SP_GAME
	CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum,
		MASK_CAMERACLIP);
#else
	CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.snap->ps.clientNum, MASK_CAMERACLIP);
#endif
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurLoc);
	}

	cameraLastFrame = cg.time;
	cameraLastYaw = cameraFocusAngles[YAW];
	cameraStiffFactor = 0.0f;
}

// This is called every frame.
static void CG_UpdateThirdPersonTargetDamp(void)
{
	trace_t trace;

	// Set the cameraIdealTarget
	// Automatically get the ideal target, to avoid jittering.
	CG_CalcIdealThirdPersonViewTarget();

#ifdef SP_GAME
	const playerState_t* veh_ps = CG_MyVehiclePS(); // hyperspace time is on the vehicle (MP: predictedVehicleState)
	if (veh_ps && veh_ps->hyperSpaceTime
		&& cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
#else
	if (cg.predictedVehicleState.hyperSpaceTime
		&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME)
	{
#endif
		//hyperspacing, no damp
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
#ifdef SP_GAME
	else if (CG_OnMovingPlat(&cg.snap->ps))
	{
		//if moving on a plat, camera is *tight*
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg.thisFrameTeleport || cg.predictedPlayerState.m_iVehicleNum)
	{
		//in a vehicle the target does not lag behind either, as in MP (the camera itself is not damped there: a
		//damped target trailing a fast ship made the view jump about)
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_TDP)
	{
		if (cg.overrides.thirdPersonTargetDamp >= 1.0)
		{
			// No damping.
			VectorCopy(cameraIdealTarget, cameraCurTarget);
		}
		else
		{
			float ratio = 0.0f;
			vec3_t targetdiff = {};
			// Calculate the difference from the current position to the new one.
			VectorSubtract(cameraIdealTarget, cameraCurTarget, targetdiff);

			// Now we calculate how much of the difference we cover in the time allotted.
			// The equation is (Damp)^(time)
			const float dampfactor = 1.0 - cg.overrides.thirdPersonTargetDamp;
			// We must exponent the amount LEFT rather than the amount bled off
			const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
				static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".

			// Note that since there are a finite number of "practical" delta millisecond values possible,
			// the ratio should be initialized into a chart ultimately.
			if (cg_smoothCamera.integer)
				ratio = powf(dampfactor, dtime);
			else
				ratio = Q_powf(dampfactor, dtime);

			// This value is how much distance is "left" from the ideal.
			VectorMA(cameraIdealTarget, -ratio, targetdiff, cameraCurTarget);
		}
	}
	else if (cg_thirdPersonTargetDamp.value >= 1.0) //||cg.thisFrameTeleport)
	{
#else
	else if (cg_thirdPersonTargetDamp.value >= 1.0 || cg.thisFrameTeleport || cg.predictedPlayerState.m_iVehicleNum
		|| CG_CameraBlending())
	{
#endif
		// No damping.
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg_thirdPersonTargetDamp.value >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t targetdiff = { 0 };
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealTarget, cameraCurTarget, targetdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		const float dampfactor = 1.0 - cg_thirdPersonTargetDamp.value;
		// We must exponent the amount LEFT rather than the amount bled off
#ifdef SP_GAME
		const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
			static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".
#else
		const float dtime = (float)(cg.time - cameraLastFrame) / (timescale.value > 0.0f ? timescale.value : 1.0f)
			* (1.0 / (float)CAMERA_DAMP_INTERVAL); // (in real time, as SP)
#endif

		// Note that since there are a finite number of "practical" delta millisecond values possible,
		// the ratio should be initialized into a chart ultimately.
		if (cg_smoothCamera.integer)
			ratio = powf(dampfactor, dtime);
		else
			ratio = Q_powf(dampfactor, dtime);

		// This value is how much distance is "left" from the ideal.
		VectorMA(cameraIdealTarget, -ratio, targetdiff, cameraCurTarget);
		/////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

	// Now we trace to see if the new location is cool or not.

	// First thing we do is trace from the first person viewpoint out to the new target location.
	VectorClear(cameraTargetClip);
#ifdef SP_GAME
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE
		&& cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		//if being held by a sand creature, trace from his actual origin, since we could be underground or otherwise in solid once he eats us
		CG_Trace(&trace, cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number].lerpOrigin,
			cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	}
	else
	{
		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);
	}
#else
	// (held by a sand creature, as SP: from the creature's place - its victim may be under the ground, in solid)
	CG_Trace(&trace, CG_HeldBySandCreature() ? CG_HeldBySandCreature()->lerpOrigin : cameraFocusLoc, cameramins,
		cameramaxs, cameraCurTarget, cg.snap->ps.clientNum, MASK_CAMERACLIP);
#endif
	if (trace.fraction < 1.0)
	{
		VectorSubtract(trace.endpos, cameraCurTarget, cameraTargetClip);
		VectorCopy(trace.endpos, cameraCurTarget);
	}

	// Note that previously there was an upper limit to the number of physics traces that are done through the world
	// for the sake of camera collision, since it wasn't calced per frame.  Now it is calculated every frame.
	// This has the benefit that the camera is a lot smoother now (before it lerped between tested points),
	// however two full volume traces each frame is a bit scary to think about.
	}

#ifdef SP_GAME
// This can be called every interval, at the user's discretion.
static int camWaterAdjust = 0;
#endif

// This can be called every interval, at the user's discretion.
static void CG_UpdateThirdPersonCameraDamp(void)
{
	trace_t trace;
#ifndef SP_GAME
	float thirdPersonCameraDamp = cg_thirdPersonCameraDamp.value;
#endif

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();
	// kjk Q-0016: back off from the aim point as it is (under a low ceiling), not from where it would be
	// with nothing in the way, so the camera stays behind the player instead of being pulled into the back.
	VectorAdd(cameraIdealLoc, cameraTargetClip, cameraIdealLoc);

	// First thing we do is calculate the appropriate damping factor for the camera.
	float dampfactor = 0.0f;

#ifdef SP_GAME
	const playerState_t* veh_ps = CG_MyVehiclePS(); // hyperspace time is on the vehicle (MP: predictedVehicleState)
	if (veh_ps && veh_ps->hyperSpaceTime
		&& cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing - don't damp camera
		dampfactor = 1.0f;
	}
	else if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//in a vehicle the camera does not lag behind, as in MP (it fell back as far again as its range in a turbo)
		dampfactor = 1.0f;
	}
	else if (CG_OnMovingPlat(&cg.snap->ps))
	{
		//if moving on a plat, camera is *tight*
		dampfactor = 1.0f;
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_CDP)
	{
		if (cg.overrides.thirdPersonCameraDamp != 0.0f)
		{
#else
	if (cg.predictedVehicleState.hyperSpaceTime
		&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing - don't damp camera
		dampfactor = 1.0f;
	}
	else if (CG_CameraBlending())
	{
		//saber lock / aiming camera: the blend eases it
		dampfactor = 1.0f;
	}
	else if (cg_thirdPersonCameraDamp.value != 0.0)
	{
		float dFactor = 0.0f;

		if (!cg.predictedPlayerState.m_iVehicleNum)
		{
			dFactor = cg_thirdPersonCameraDamp.value;
		}
		else
		{
			dFactor = 1.0f;
		}
#endif
		// Note that the camera pitch has already been capped off to 89.
		float pitch = Q_fabs(cameraFocusAngles[PITCH]);

		// The higher the pitch, the larger the factor, so as you look up, it damps a lot less.
		pitch /= 115.0f;
#ifdef SP_GAME
		dampfactor = (1.0 - cg.overrides.thirdPersonCameraDamp) * (pitch * pitch);

		dampfactor += cg.overrides.thirdPersonCameraDamp;
	}
		}
	else if (cg_thirdPersonCameraDamp.value != 0.0f)
	{
		// Note that the camera pitch has already been capped off to 89.
		float pitch = Q_fabs(cameraFocusAngles[PITCH]);

		// The higher the pitch, the larger the factor, so as you look up, it damps a lot less.
		pitch /= 115.0f;
		dampfactor = (1.0 - cg_thirdPersonCameraDamp.value) * (pitch * pitch);

		dampfactor += cg_thirdPersonCameraDamp.value;
#else
		dampfactor = (1.0 - dFactor) * (pitch * pitch);

		dampfactor += dFactor;
#endif

		// Now we also multiply in the stiff factor, so that faster yaw changes are stiffer.
		if (cameraStiffFactor > 0.0f)
		{
			// The cameraStiffFactor is how much of the remaining damp below 1 should be shaved off, i.e. approach 1 as stiffening increases.
			dampfactor += (1.0 - dampfactor) * cameraStiffFactor;
		}
		}

#ifdef SP_GAME
	if (dampfactor >= 1.0) //||cg.thisFrameTeleport)
	{
#else
	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER))
	{
		thirdPersonCameraDamp = 1;
	}

	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER))
	{
		thirdPersonCameraDamp = 1;
	}

	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDJEDI))
	{
		thirdPersonCameraDamp = 1;
	}

	if (dampfactor >= 1.0 || cg.thisFrameTeleport)
	{
#endif
		// No damping.
		VectorCopy(cameraIdealLoc, cameraCurLoc);
	}
	else if (dampfactor >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t locdiff = { 0 };
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealLoc, cameraCurLoc, locdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		dampfactor = 1.0 - dampfactor; // We must exponent the amount LEFT rather than the amount bled off

#ifdef SP_GAME
		const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
			static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".
#else
		const float dtime = (float)(cg.time - cameraLastFrame) / (timescale.value > 0.0f ? timescale.value : 1.0f)
			* (1.0 / (float)CAMERA_DAMP_INTERVAL); // (in real time, as SP)
#endif

		// Note that since there are a finite number of "practical" delta millisecond values possible,
		// the ratio should be initialized into a chart ultimately.
		if (cg_smoothCamera.integer)
			ratio = powf(dampfactor, dtime);
		else
			ratio = Q_powf(dampfactor, dtime);

		// This value is how much distance is "left" from the ideal.
		VectorMA(cameraIdealLoc, -ratio, locdiff, cameraCurLoc);
		/////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

#ifdef SP_GAME
	// Now we trace from the first person viewpoint to the new view location, to make sure there is nothing in the way between the user and the camera...
	//	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	// (OLD) Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE
		&& cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		//if being held by a sand creature, trace from his actual origin, since we could be underground or otherwise in solid once he eats us
		CG_Trace(&trace, cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number].lerpOrigin,
			cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	}
	else
	{
		CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);
#else
	// Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	// (held by a sand creature, as SP: from the creature's place)
	CG_Trace(&trace, CG_HeldBySandCreature() ? CG_HeldBySandCreature()->lerpOrigin : cameraCurTarget, cameramins,
		cameramaxs, cameraCurLoc, cg.snap->ps.clientNum, MASK_CAMERACLIP);

	if (trace.fraction < 1.0)
	{
		if (trace.entityNum < ENTITYNUM_WORLD &&
			cg_entities[trace.entityNum].currentState.solid == SOLID_BMODEL &&
			cg_entities[trace.entityNum].currentState.eType == ET_MOVER)
		{
			//get a different position for movers -rww
			centity_t* mover = &cg_entities[trace.entityNum];

			//this is absolutely hackiful, since we calc view values before we add packet ents and lerp,
			//if we hit a mover we want to update its lerp pos and force it when we do the trace against
			//it.
			if (mover->currentState.pos.trType != TR_STATIONARY &&
				mover->currentState.pos.trType != TR_LINEAR)
			{
				const int curTr = mover->currentState.pos.trType;
				vec3_t curTrB = { 0 };

				VectorCopy(mover->currentState.pos.trBase, curTrB);

				//calc lerporigin for this client frame
				CG_CalcEntityLerpPositions(mover);

				//force the calc'd lerp to be the base and say we are stationary so we don't try to extrapolate
				//out further.
				mover->currentState.pos.trType = TR_STATIONARY;
				VectorCopy(mover->lerpOrigin, mover->currentState.pos.trBase);

				//retrace
				CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.snap->ps.clientNum,
					MASK_CAMERACLIP);

				//copy old data back in
				mover->currentState.pos.trType = (trType_t)curTr;
				VectorCopy(curTrB, mover->currentState.pos.trBase);
#endif
			}
			if (trace.fraction < 1.0f)
			{
				//still hit it, so take the proper trace endpos and use that.
				VectorCopy(trace.endpos, cameraCurLoc);
#ifndef SP_GAME
			}
		}
		else
		{
			VectorCopy(trace.endpos, cameraCurLoc);
		}
#endif
	}

	// Note that previously there was an upper limit to the number of physics traces that are done through the world
	// for the sake of camera collision, since it wasn't calced per frame.  Now it is calculated every frame.
	// This has the benefit that the camera is a lot smoother now (before it lerped between tested points),
	// however two full volume traces each frame is a bit scary to think about.
	}

#ifdef SP_GAME
// Cinematic camera blends (from MovieDuels): the gunner aim camera (CF_AIMINGGUN) and the saber lock camera
// (CF_SABERLOCKING). Each blend goes from 0 = normal third-person camera to 1 = cinematic camera over
// CAMERA_BLEND_MS (eased in and out) instead of switching in one frame. The camera values are written into
// cg.overrides; the overrides that were there before (the game's own, e.g. a vehicle camera) are kept aside,
// used as the normal values, and put back when both blends are back at 0.
static constexpr float CAMERA_BLEND_MS = 250.0f;
static constexpr int CAMERA_BLEND_OVERRIDES = CG_OVERRIDE_3RD_PERSON_ANG | CG_OVERRIDE_3RD_PERSON_APH |
CG_OVERRIDE_3RD_PERSON_POF | CG_OVERRIDE_3RD_PERSON_HOF | CG_OVERRIDE_3RD_PERSON_VOF | CG_OVERRIDE_3RD_PERSON_CDP |
CG_OVERRIDE_3RD_PERSON_TDP | CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_FOV;

struct cameraBlendField_t
{
	int bit;
	float overrides_t::* field;
	const vmCvar_t* normal; // value without an override (nullptr: a damping, switched off during the blends)
	float aim; // aiming camera
	float lock; // saber lock camera
	bool lockSets; // false: the saber lock camera keeps this value
	float grasp; // Force Grasp camera (Jace 2026-11-05): pulled back, normal FOV, so the player and the held are seen
	bool graspSets; // false: the Force Grasp camera keeps this value
};

static const cameraBlendField_t cameraBlendFields[] =
{
	{ CG_OVERRIDE_3RD_PERSON_ANG, &overrides_t::thirdPersonAngle, &cg_thirdPersonAngle, 0.0f, 40.5f, true, 25.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_APH, &overrides_t::thirdPersonAlpha, &cg_thirdPersonAlpha, 1.0f, 1.0f, false, 1.0f, false },
	{ CG_OVERRIDE_3RD_PERSON_POF, &overrides_t::thirdPersonPitchOffset, &cg_thirdPersonPitchOffset, 0.0f, -11.25f, true, 0.0f, false },
	{ CG_OVERRIDE_3RD_PERSON_HOF, &overrides_t::thirdPersonHorzOffset, &cg_thirdPersonHorzOffset, -20.0f, -25.5f, true, -10.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_VOF, &overrides_t::thirdPersonVertOffset, &cg_thirdPersonVertOffset, 4.0f, -15.5f, true, 12.0f, true },
	// No damping during the whole blend: the blend already eases the camera. Blending the damping
	// too made the camera trail behind and then snap into place when it reached 1.
	{ CG_OVERRIDE_3RD_PERSON_CDP, &overrides_t::thirdPersonCameraDamp, nullptr, 1.0f, 1.0f, true, 1.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_TDP, &overrides_t::thirdPersonTargetDamp, nullptr, 1.0f, 1.0f, true, 1.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_RNG, &overrides_t::thirdPersonRange, &cg_thirdPersonRange, 50.0f, 82.5f, true, 140.0f, true },
	{ CG_OVERRIDE_FOV, &overrides_t::fov, &cg_fov, 60.0f, 31.0f, true, 0.0f, false },
};

static constexpr float AIM_CAMERA_SHOULDER = 24.0f; // right-shoulder shift of a normal-sized model (cg_aimShoulder 1)

// The aiming camera's sideways offset (viewaxis[1] points left, so negative = over the right shoulder):
// cg_aimShoulder x AIM_CAMERA_SHOULDER, scaled by the player's size (bbox half width and height against the default
// player bbox, model scale) so a big model gets a bigger shift. cg_aimShoulder 0 = the old centred camera.
static float CG_AimShoulderOffset(const float normal)
{
	if (cg_aimShoulder.value <= 0.0f)
	{
		return normal;
	}
	float scale = 1.0f;
	const gentity_t* player = cg.snap ? &g_entities[cg.snap->ps.clientNum] : nullptr;
	if (player && player->client && DEFAULT_MAXS_0 > 0.0f)
	{
		// the largest of: width and height against the default player bbox, model scale
		scale = Q_max(player->maxs[0] / DEFAULT_MAXS_0, player->maxs[2] / static_cast<float>(DEFAULT_MAXS_2));
		if (player->s.modelScale[2] > scale)
		{
			scale = player->s.modelScale[2];
		}
	}
	scale = Q_min(3.0f, Q_max(0.5f, scale));
	return normal - AIM_CAMERA_SHOULDER * cg_aimShoulder.value * scale;
}

static float cg_aimBlend = 0.0f;
static float cg_saberLockBlend = 0.0f;
static float cg_graspBlend = 0.0f;
static int cg_cameraBlendLastTime = 0;
static bool cg_cameraBlendOwned = false; // the blends have written into cg.overrides
static overrides_t cg_cameraBlendSaved; // the overrides without the blends
static overrides_t cg_cameraBlendWritten; // what the blends wrote last frame
#endif

static float CG_StepCameraBlend(float blend, const SHR_bool wanted, const float step)
{
#ifdef SP_GAME
	blend = wanted ? Q_min(1.0f, blend + step) : Q_max(0.0f, blend - step);
	if (wanted && blend <= 0.0f)
	{
#else
	if (wanted)
	{
		blend += step;
		if (blend > 1.0f)
		{
			blend = 1.0f;
		}
		else if (blend <= 0.0f)
		{
#endif
			blend = 0.001f; // start blending on the first frame
#ifndef SP_GAME
		}
	}
	else
	{
		blend -= step;
		if (blend < 0.0f)
		{
			blend = 0.0f;
		}
#endif
	}
	return blend;
	}

static float CG_CameraBlendEase(const float blend)
{
	return blend * blend * (3.0f - 2.0f * blend); // smoothstep: eases in and out
}

#ifdef SP_GAME
static float CG_CameraBlendLerp(const float normal, const float cinematic, const float s)
{
	return normal + (cinematic - normal) * s;
}

static bool CG_SaberLockCamera()
{
	if (CG_InCutscene())
	{
		return false; // a cutscene: normal camera, even if the saber lock is still running
	}
	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return true;
	}
	// an NPC the player controls has the lock in its own playerState
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].client
		&& g_entities[view_ent].client->ps.communicatingflags & (1 << CF_SABERLOCKING);
}

// the Force Grasp camera: while the player (or an NPC he controls) holds someone with Force Grasp (Jace 2026-11-05)
static bool CG_GraspCamera()
{
	if (CG_SaberLockCamera())
	{
		return false;
	}
	if (cg.predictedPlayerState.forcePowersActive & (1 << FP_GRASP))
	{
		return true;
	}
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].client
		&& g_entities[view_ent].client->ps.forcePowersActive & (1 << FP_GRASP);
}

// Whatever the game changed in the overrides since the blends last wrote them is what it wants without the blends.
static void CG_CameraBlendTakeGameChanges()
{
	for (const cameraBlendField_t& f : cameraBlendFields)
	{
		if ((cg.overrides.active ^ cg_cameraBlendWritten.active) & f.bit
			|| cg.overrides.*f.field != cg_cameraBlendWritten.*f.field)
		{
			cg_cameraBlendSaved.active = (cg_cameraBlendSaved.active & ~f.bit) | (cg.overrides.active & f.bit);
			cg_cameraBlendSaved.*f.field = cg.overrides.*f.field;
		}
	}
}

static void CG_UpdateCameraBlends(void)
{
	// clamp the step so a time jump (map or save load) doesn't skip the blend
	int msec = cg.time - cg_cameraBlendLastTime;
	if (msec < 0 || msec > 100)
	{
		msec = 0;
	}
	cg_cameraBlendLastTime = cg.time;
	const float step = msec / CAMERA_BLEND_MS;
	const SHR_bool can_blend = cg.predictedPlayerState.stats[STAT_HEALTH] > 0 && !cg.predictedPlayerState.m_iVehicleNum;

	if (!cg.renderingThirdPerson || !cg_AimingCinematicCamera.integer)
	{
		cg_aimBlend = 0.0f; // first person or camera option off: no blending
	}
	else
	{
		cg_aimBlend = CG_StepCameraBlend(cg_aimBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN), step);
	}

	if (!cg_saberLockCinematicCamera.integer)
	{
		cg_saberLockBlend = 0.0f;
	}
	else
	{
		cg_saberLockBlend = CG_StepCameraBlend(cg_saberLockBlend, can_blend && CG_SaberLockCamera(), step);
	}

	// Force Grasp camera (same option as the saber lock camera)
	if (!cg_saberLockCinematicCamera.integer)
	{
		cg_graspBlend = 0.0f;
	}
	else
	{
		cg_graspBlend = CG_StepCameraBlend(cg_graspBlend, can_blend && CG_GraspCamera(), step);
	}

	if (CG_InCutscene())
	{
		// a cutscene: straight back to the normal camera, no blend out (changelog 357)
		cg_aimBlend = 0.0f;
		cg_saberLockBlend = 0.0f;
		cg_graspBlend = 0.0f;
	}

	if (cg_aimBlend <= 0.0f && cg_saberLockBlend <= 0.0f && cg_graspBlend <= 0.0f)
	{
		if (cg_cameraBlendOwned)
		{
			// back to normal: put the overrides back as they were without the blends
			CG_CameraBlendTakeGameChanges();
			for (const cameraBlendField_t& f : cameraBlendFields)
			{
				cg.overrides.*f.field = cg_cameraBlendSaved.*f.field;
			}
			cg.overrides.active = (cg.overrides.active & ~CAMERA_BLEND_OVERRIDES) | (cg_cameraBlendSaved.active & CAMERA_BLEND_OVERRIDES);
			cg_cameraBlendOwned = false;
		}
		return;
	}

	if (!cg_cameraBlendOwned)
	{
		cg_cameraBlendSaved = cg.overrides;
		cg_cameraBlendOwned = true;
	}
	else
	{
		CG_CameraBlendTakeGameChanges();
	}

	// each value goes from the normal setting (0) to the aiming setting and then to the saber lock setting
	const float aim = CG_CameraBlendEase(cg_aimBlend);
	const float lock = CG_CameraBlendEase(cg_saberLockBlend);
	const float grasp = CG_CameraBlendEase(cg_graspBlend);
	for (const cameraBlendField_t& f : cameraBlendFields)
	{
		if (f.normal == nullptr)
		{
			cg.overrides.*f.field = f.aim;
		}
		else
		{
			float value = cg_cameraBlendSaved.active & f.bit ? cg_cameraBlendSaved.*f.field : f.normal->value;
			// the side shift: over the right shoulder, sized to the model (cg_aimShoulder), from cg_aimCamHorzOffset, not the
			// preset's cg_thirdPersonHorzOffset, so the aiming camera is the same on every camera preset (DH 2026-11-04)
			const float aim_value = f.bit == CG_OVERRIDE_3RD_PERSON_HOF ? CG_AimShoulderOffset(cg_aimCamHorzOffset.value) : f.aim;
			value = CG_CameraBlendLerp(value, aim_value, aim);
			if (f.lockSets)
			{
				value = CG_CameraBlendLerp(value, f.lock, lock);
			}
			if (f.graspSets)
			{
				value = CG_CameraBlendLerp(value, f.grasp, grasp);
			}
			cg.overrides.*f.field = value;
		}
	}
	cg.overrides.active |= CAMERA_BLEND_OVERRIDES;
	cg_cameraBlendWritten = cg.overrides;
}

/*
===============
CG_OffsetThirdPersonView

===============
*/

#define MEDITATE_CAMERA_RETURN	6.0f	// after meditating the camera swings back behind the player in about 1 / 6 s

/*
===============
CG_MeditateCameraOrbit

While meditating (the meditate anims, not their ends) the mouse orbits the third person camera around the player:
the game holds the view angles there (PM_LockAngles, the body keeps facing), so the orbit is the mouse movement since
the meditation began, read from the user commands. Afterwards the camera swings back behind the player. (As MP.)
===============
*/
extern qboolean CG_PlayerMeditating();
#endif

/*
===============
CG_MeditateCameraOrbit

While meditating (the meditate anims, not their ends) the mouse orbits the third person camera around the player:
pmove holds the view angles there (the body keeps facing), so the orbit is the mouse movement since the meditation
began, read from the user commands. Afterwards the camera swings back behind the player.
The same while spectating and following a player in third person (PMF_FOLLOW): the view angles are the followed
player's, so the spectator's own mouse orbits the camera around him (and the orbit stays while following, also when
switching to the next player). When the follow ends the camera swings back as after meditating.
===============
*/
static void CG_MeditateCameraOrbit(float* yaw, float* pitch)
{
	static qboolean active = qfalse;
	static short startYaw, startPitch;
	static float orbitYaw = 0.0f, orbitPitch = 0.0f;
	static int lastTime = 0;
#ifdef SP_GAME
	// the game's meditate state (as CG_CheckModifyUCmd, cg_predict.cpp, which stops resetting the mouse input to the
	// held view at the same frame), not the snapshot's: else the camera snapped back when meditating ended
	const qboolean meditating = static_cast<qboolean>(cg.renderingThirdPerson && CG_PlayerMeditating());
#else
	const int anim = cg.predictedPlayerState.legsAnim;
	const qboolean following = (qboolean)(cg.renderingThirdPerson && cg.snap
		&& cg.snap->ps.pm_flags & PMF_FOLLOW); // spectator following a player
	const qboolean meditating = (qboolean)(following || cg.renderingThirdPerson
		&& cg.predictedPlayerState.stats[STAT_HEALTH] > 0
		&& (anim == BOTH_MEDITATE || anim == BOTH_MEDITATE1 || anim == BOTH_MEDITATE_SABER));
#endif
	usercmd_t cmd = { 0 };

	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), &cmd);

	if (meditating)
	{
		if (!active)
		{
			active = qtrue;
			startYaw = (short)(cmd.angles[YAW] - ANGLE2SHORT(orbitYaw));
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		orbitYaw = SHORT2ANGLE((short)(cmd.angles[YAW] - startYaw));
		orbitPitch = SHORT2ANGLE((short)(cmd.angles[PITCH] - startPitch));
		// keep the camera between below the chin and above the head
		if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] > 70.0f)
		{
			orbitPitch = 70.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		else if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] < -60.0f)
		{
			orbitPitch = -60.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
	}
	else
	{
		float step = (cg.time - lastTime) * 0.001f * MEDITATE_CAMERA_RETURN;

		if (step < 0.0f || step > 1.0f)
		{// map change, pause
			step = 1.0f;
		}
		active = qfalse;
		orbitYaw = AngleNormalize180(orbitYaw);
		orbitYaw -= orbitYaw * step;
		orbitPitch -= orbitPitch * step;
		if (fabs(orbitYaw) < 0.1f && fabs(orbitPitch) < 0.1f)
		{
			orbitYaw = orbitPitch = 0.0f;
		}
	}
	lastTime = cg.time;

	*yaw += orbitYaw;
	*pitch += orbitPitch;
}

#ifdef SP_GAME
static void CG_OffsetThirdPersonView(void)
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}

	vec3_t diff = {};

	CG_UpdateCameraBlends();

	camWaterAdjust = 0;
#else
/*
===============`
CG_OffsetThirdPersonView

===============
*/
extern qboolean BG_UnrestrainedPitchRoll(const playerState_t * ps, Vehicle_t * p_veh);

static void CG_OffsetThirdPersonView(void)
{
	vec3_t diff = { 0 };

	float horz = cg_thirdPersonHorzOffset.value;
	float thirdPersonAngle = cg_thirdPersonAngle.value;
	float thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value;

	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			//override the range with what the vehicle wants it to be
			horz = veh->m_pVehicle->m_pVehicleInfo->cameraHorzOffset + CG_VehCamHorzAdd(); // (2026-12-14) + preset
			if (veh->playerState->hackingTime && !CG_FighterCamTight(veh)) // (2026-10-13) tight: no sideways swing
			{
				horz += (float)veh->playerState->hackingTime / MAX_STRAFE_TIME * -80.0f;
			}
		}
	}
#endif
	cameraStiffFactor = 0.0f;

	// Set camera viewing direction.
	VectorCopy(cg.SHR_refdefViewAngles, cameraFocusAngles);

#ifdef SP_GAME
	// Held by rancor
	if ((cg.snap->ps.eFlags & EF_HELD_BY_RANCOR) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const centity_t* monster =
			&cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number];
#else
	// if dead, look at killer
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_RANCOR)
		//only possibility for now, may add Wampa and sand creature later
	{
		//being held
		const centity_t* monster = &cg_entities[cg.snap->ps.lookTarget];
#endif

		VectorSet(cameraFocusAngles,
			0,
			AngleNormalize180(monster->lerpAngles[YAW] + 180),
			0);
		//make the look angle the vector from his mouth to me
	}
#ifdef SP_GAME
	// Held by sand creature
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const centity_t* monster =
			&cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number];

		VectorSet(cameraFocusAngles,
			0,
			AngleNormalize180(monster->lerpAngles[YAW] + 180),
			0);

		cameraFocusAngles[PITCH] = 0.0f;
	}
	// Riding vehicle
	else if (G_IsRidingVehicle(&g_entities[0]))
	{
		if (!CG_SpeederModernRide())
		{
			cameraFocusAngles[YAW] =
				cg_entities[g_entities[0].owner->s.number].lerpAngles[YAW];
		}
		else
		{
			//(2026-12-14) the view's yaw, as MP: the angles here came from the vehicle (CG_CalcViewValues), so the
			//camera still followed the vehicle - on a swoop up to 22 degrees behind the view in a turn
			cameraFocusAngles[YAW] = cg.predictedPlayerState.viewangles[YAW];
		}
		//(2026-12-12) else g_vehicleModernControls: the camera looks where the view looks (the mouse), as MP - swoops,
		//walkers, animals, and fighters with g_fighterArcade (their camera's pitch came from the view already, its yaw
		//from the ship: it lagged behind the aim sideways only)

		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
		{
			cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		}
		else
		{
			cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
		}
		//(2026-12-14) the vehicle's camera pitch (.veh cameraPitchOffset: set for it, but not added here; MP adds it) and
		//the player's preset (cg_vehCamPreset)
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_POF)
		{
			cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
		}
		cameraFocusAngles[PITCH] += CG_VehCamPitchAdd();
	}
	// Dead
	else if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		if (MatrixMode)
		{
			if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
			{
				cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
			}
			else
			{
				cameraFocusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
				cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
			}
		}
		else
		{
			cameraFocusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
		}
	}
	// Saber lock or aiming cinematic camera (also while it is still blending in or out)
	else if (cg.renderingThirdPerson && (cg_saberLockBlend > 0.0f || cg_aimBlend > 0.0f || cg_graspBlend > 0.0f))
	{
		cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
	}
	// Normal third‑person angle
	else
	{
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
		{
			cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		}
		else
		{
			cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
		}
		CG_MeditateCameraOrbit(&cameraFocusAngles[YAW], &cameraFocusAngles[PITCH]);

		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_POF)
		{
			cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
		}
		else
		{
			cameraFocusAngles[PITCH] += cg_thirdPersonPitchOffset.value;
		}
	}

	// First‑person saber handling
	if ((cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE) &&
		cg.renderingThirdPerson == qfalse)
	{
		vec3_t org = {}, view_dir = {};

		VectorCopy(cg_entities[0].gent->client->renderInfo.eyePoint, org);

		const float blend = 1.0f - fabs(cg.refdefViewAngles[PITCH]) / 90.0f;

		AngleVectors(cg.refdefViewAngles, view_dir, NULL, NULL);
		VectorMA(org, -8, view_dir, org);
		VectorScale(org, 1.0f - blend, org);
		VectorMA(org, blend, cg.refdef.vieworg, cg.refdef.vieworg);

		return;
#else
	else if (CG_HeldBySandCreature())
	{
		// as SP: level, from in front of the creature
		VectorSet(cameraFocusAngles, 0, AngleNormalize180(CG_HeldBySandCreature()->lerpAngles[YAW] + 180), 0);
	}
	else if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		cgMatrixCam_t matrix_cam;
		cameraFocusAngles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		if (CG_MatrixCamera(&matrix_cam))
		{
			// (2026-12-16) SP: in slow motion the camera circles the dead player
			cameraFocusAngles[YAW] += matrix_cam.ang ? matrix_cam.angle : cg_thirdPersonAngle.value;
		}
	}
	// Saber lock / aiming cinematic camera (also while it blends in or out)
	else if (CG_CameraBlending())
	{
		thirdPersonAngle = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonAngle, AIM_CAMERA_ANGLE),
			SABERLOCK_CAMERA_ANGLE), GRASP_CAMERA_ANGLE);
		thirdPersonPitchOffset = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonPitchOffset,
			AIM_CAMERA_PITCH), SABERLOCK_CAMERA_PITCH), GRASP_CAMERA_PITCH);

		cameraFocusAngles[YAW] += thirdPersonAngle;
		cameraFocusAngles[PITCH] += thirdPersonPitchOffset;
	}
	else
	{
		// Add in the third Person Angle.
		cgMatrixCam_t matrix_cam; // (2026-12-16) SP's slow motion turns and dips the camera
		CG_MatrixCamera(&matrix_cam);
		cameraFocusAngles[YAW] += matrix_cam.ang ? matrix_cam.angle : cg_thirdPersonAngle.value;
		CG_MeditateCameraOrbit(&cameraFocusAngles[YAW], &cameraFocusAngles[PITCH]);
		{
			float pitchOffset = matrix_cam.pof ? matrix_cam.pitch : cg_thirdPersonPitchOffset.value;
			if (cg.snap && cg.snap->ps.m_iVehicleNum)
			{
				const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
				if (veh->m_pVehicle &&
					veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
				{
					//override the range with what the vehicle wants it to be
					if (veh->m_pVehicle->m_pVehicleInfo->cameraPitchDependantVertOffset)
					{
						if (cg.snap->ps.viewangles[PITCH] > 0)
						{
							pitchOffset = cg.predictedPlayerState.viewangles[PITCH] * -0.75;
						}
						else if (cg.snap->ps.viewangles[PITCH] < 0)
						{
							pitchOffset = cg.predictedPlayerState.viewangles[PITCH] * -0.75;
						}
						else
						{
							pitchOffset = 0;
						}
					}
					else
					{
						pitchOffset = veh->m_pVehicle->m_pVehicleInfo->cameraPitchOffset + CG_VehCamPitchAdd(); // (2026-12-14) + preset
					}
				}
			}
			cameraFocusAngles[PITCH] += pitchOffset;
		}
#endif
	}

	// Reset dampers if time jumped
	if (cameraLastFrame == 0 || cameraLastFrame > cg.time)
	{
		CG_ResetThirdPersonViewDamp();
	}
	else
	{
		// Clamp pitch
#ifndef SP_GAME
		// (not in a vehicle that can roll/pitch without restriction)
		//FIXME: when pitch >= 90 or <= -90, camera rotates oddly... need to CrossProduct not just vectoangles
		if (!cg.predictedPlayerState.m_iVehicleNum
			|| !BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
#endif
		{
			if (cameraFocusAngles[PITCH] > 89.0f)
			{
				cameraFocusAngles[PITCH] = 89.0f;
			}
			else if (cameraFocusAngles[PITCH] < -89.0f)
			{
				cameraFocusAngles[PITCH] = -89.0f;
			}
		}

		AngleVectors(cameraFocusAngles, camerafwd, NULL, cameraup);

		float deltayaw = fabs(cameraFocusAngles[YAW] - cameraLastYaw);

		if (deltayaw > 180.0f)
		{
			// Normalize this angle so that it is between 0 and 180.
			deltayaw = fabs(deltayaw - 360.0f);
		}

		cameraStiffFactor =
			deltayaw / (float)(cg.time - cameraLastFrame);

		if (cameraStiffFactor < 1.0f)
		{
			cameraStiffFactor = 0.0f;
		}
		else if (cameraStiffFactor > 2.5f)
		{
			cameraStiffFactor = 0.75f;
		}
		else
		{
			// 1 to 2 scales from 0.0 to 0.5
			cameraStiffFactor = (cameraStiffFactor - 1.0f) * 0.5f;
		}

		cameraLastYaw = cameraFocusAngles[YAW];

		// Move the target to the new location.
		CG_UpdateThirdPersonTargetDamp();
		CG_UpdateThirdPersonCameraDamp();
	}

	// Compute view angles from camera position
	VectorSubtract(cameraCurTarget, cameraCurLoc, diff);

#ifdef SP_GAME
	const float dist = VectorNormalize(diff);

	if (dist < 1.0f)
	{
		VectorCopy(camerafwd, diff);
	}

	vectoangles(diff, cg.SHR_refdefViewAngles);

	// Horizontal offset
	float horz = 0.0f;
	if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_HOF)
	{
		horz = cg.overrides.thirdPersonHorzOffset;
	}
	else if (CG_VehCamRide())
	{
		//(2026-12-14) a vehicle: its own side offset (.veh cameraHorzOffset, as MP) and the player's preset
		horz = CG_VehCamRide()->m_pVehicleInfo->cameraHorzOffset + CG_VehCamHorzAdd();
	}
	else
	{
		horz = cg_thirdPersonHorzOffset.value;
	}

	// (2026-12-23) the side shift is for the picture only: the damping of the next frame goes on from behind him. It started from
	// the shifted place, shifted it again, and with cg_thirdPersonCameraDamp below 1 the camera ran round and round him.
	vec3_t behindLoc = {};
	VectorCopy(cameraCurLoc, behindLoc);

	if (fabs(horz) > 0.0001f)
	{
#else
		{
			const float dist = VectorNormalize(diff);
			//under normal circumstances, should never be 0.00000 and so on.
			if (!dist || (diff[0] == 0 || diff[1] == 0))
			{
				//must be hitting something, need some value to calc angles, so use cam forward
				VectorCopy(camerafwd, diff);
			}
		}
		vectoangles(diff, cg.SHR_refdefViewAngles);

		// Temp: just move the camera to the side a bit
		// (2026-12-23) the side shift is for the picture only: the damping of the next frame goes on from behind him. It started from
		// the shifted place, shifted it again, and with cg_thirdPersonCameraDamp below 1 the camera ran round and round him.
		vec3_t behindLoc = { 0 };
		VectorCopy(cameraCurLoc, behindLoc);

		if (CG_CameraBlending())
		{
			//saber lock / aiming camera (first, so the shoulder shift works for every model: the oversized / undersized
			//gunner and undersized Jedi branches that came before it only applied cg_thirdPersonHorzOffset, as below)
			//the aiming camera's side offset from cg_aimCamHorzOffset, not the preset's cg_thirdPersonHorzOffset: the same on every
			//camera preset (DH 2026-11-04)
			horz = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(horz,
				CG_AimShoulderOffset(cg_aimCamHorzOffset.value)), SABERLOCK_CAMERA_HORZ), GRASP_CAMERA_HORZ);
		}
		if (horz != 0.0f)
		{
#endif
			// build view axis from final view angles
			// (2026-12-23) the preset's side offset too stops at a wall: the Battlefront camera went up to 20 units into it
			AnglesToAxis(cg.SHR_refdefViewAngles, cg.refdef.viewaxis);

			// (2026-12-23) as far as the wall beside it, as in multiplayer: it was pulled up to the player's back there
			CameraWall_SideStep(CG_Trace, cameraCurTarget, cameraCurLoc, cg.refdef.viewaxis[1], horz,
				cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
		}

#ifdef SP_GAME
		// (DH 2026-12-11) A map can have empty space that its compiler sealed off as "outside the level" although no
		// wall is there (duel_tfu_tie_hangar: behind the west wall of the broken ship). The camera trace finds nothing
		// to stop at and goes in, but seen from such a spot the server sends no entities (crates, bodies, NPCs, the TIE
		// fighters all vanish) and the walls show black holes. Pull the camera back along its line to the aim point
		// until it is in the level again.
		if (!gi.inPVS(cameraCurLoc, cameraCurTarget) && gi.inPVS(cameraCurTarget, cameraCurTarget))
		{
			vec3_t in_level = {}, cut_off = {}, mid = {}, back = {};
			VectorCopy(cameraCurTarget, in_level);
			VectorCopy(cameraCurLoc, cut_off);
			for (int i = 0; i < 10; i++)
			{
				VectorAdd(in_level, cut_off, mid);
				VectorScale(mid, 0.5f, mid);
				if (gi.inPVS(mid, cameraCurTarget))
				{
					VectorCopy(mid, in_level);
				}
				else
				{
					VectorCopy(mid, cut_off);
				}
			}
			// and the size of the camera box further in, so it does not look through the edge of that space
			VectorSubtract(cameraCurTarget, in_level, back);
			const float room = VectorNormalize(back);
			VectorMA(in_level, room < CAMERA_SIZE ? room : static_cast<float>(CAMERA_SIZE), back, cameraCurLoc);
		}

		// Copy final camera position
		VectorCopy(cameraCurLoc, cg.refdef.vieworg);
		if (fabs(horz) > 0.0001f)
		{
			VectorCopy(behindLoc, cameraCurLoc);
		}

		// Water adjustment
		if (camWaterAdjust)
		{
			cg.refdef.vieworg[2] += camWaterAdjust;
		}

		cameraLastFrame = cg.time;
	}
#else
		// ...and of course we should copy the new view location to the proper spot too.
		VectorCopy(cameraCurLoc, cg.refdef.vieworg);
		if (!cg.predictedPlayerState.m_iVehicleNum)
		{
			VectorCopy(behindLoc, cameraCurLoc); // (no damping in a vehicle, and its crosshair needs the place of the picture)
		}

		cameraLastFrame = cg.time;
	}
#endif

//==============================================================================

//==============================================================================
//==============================================================================
// this causes a compiler bug on mac MrC compiler
static void CG_StepOffset(void)
{
	// smooth out stair climbing
	const int time_delta = cg.time - cg.stepTime;
	if (time_delta < STEP_TIME)
	{
		cg.refdef.vieworg[2] -= cg.stepChange
			* (STEP_TIME - time_delta) / STEP_TIME;
	}
}

#ifdef SP_GAME
/*
===============
CG_OffsetFirstPersonView

===============
*/
extern int PM_AnimLength(const int index, const animNumber_t anim);

static void CG_OffsetFirstPersonView(const qboolean first_person_saber)
{
#else
void CG_GetVehicleCamPos(vec3_t camPos)
{
	VectorCopy(cg.refdef.vieworg, camPos);
}

/*
===============
CG_OffsetFirstPersonView

===============
*/
static void CG_OffsetFirstPersonView(void)
{
#endif
	float bob = 0.0f;
	float delta = 0.0f;
	float speed = 0.0f;
	float f = 0.0f;
	vec3_t predicted_velocity = { 0 };
	int time_delta = 0;

#ifdef SP_GAME
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}
#endif

	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		return;
	}

	float* origin = cg.refdef.vieworg;
	float* angles = cg.SHR_refdefViewAngles;

	// If dead, fix the angle and don't add any kick.
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		angles[ROLL] = 40.0f;
		angles[PITCH] = -15.0f;
		angles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		origin[2] += cg.predictedPlayerState.viewheight;
		CG_BodyFocus(origin);
		return;
	}

#ifdef SP_GAME
	// Knockdown / get‑up tilt.
	if (g_entities[0].client && PM_InKnockDown(&g_entities[0].client->ps))
	{
		float perc = 0.0f;
		const float anim_len = (float)PM_AnimLength(
			g_entities[0].client->clientInfo.animFileIndex,
			(animNumber_t)g_entities[0].client->ps.legsAnim);

		if (PM_InGetUp(&g_entities[0].client->ps) ||
			PM_InForceGetUp(&g_entities[0].client->ps))
		{
			// Start righting the view.
			perc = (float)g_entities[0].client->ps.legsAnimTimer / anim_len * 2.0f;
		}
		else
		{
			// Tilt the view.
			perc = (anim_len - (float)g_entities[0].client->ps.legsAnimTimer) / anim_len * 2.0f;
		}

		if (perc > 1.0f)
		{
			perc = 1.0f;
		}

		angles[ROLL] = perc * 40.0f;
		angles[PITCH] = perc * -15.0f;
	}

	// Add angles based on weapon kick.
	int kick_time = cg.time - cg.kick_time;
	if (kick_time < 800)
	{
		float kick_perc = 0.0f;
		if (kick_time <= 200)
		{
			// Winding up.
			kick_perc = (float)kick_time / 200.0f;
		}
		else
		{
			// Returning to normal.
			kick_time = 800 - kick_time;
			kick_perc = (float)kick_time / 600.0f;
#else
	// add angles based on weapon kick
	int kickTime = cg.time - cg.kick_time;
	if (kickTime < 800)
	{
		//kicks are always 1 second long.  Deal with it.
		float kick_perc = 0.0f;
		if (kickTime <= 200)
		{
			//winding up
			kick_perc = kickTime / 200.0f;
		}
		else
		{
			//returning to normal
			kickTime = 800 - kickTime;
			kick_perc = kickTime / 600.0f;
#endif
		}
		VectorMA(angles, kick_perc, cg.kick_angles, angles);
	}

	// Add angles based on damage kick.
	if (cg.damageTime)
	{
#ifdef SP_GAME
		float ratio = (float)(cg.time - cg.damageTime);
#else
		float ratio = cg.time - cg.damageTime;
#endif
		if (ratio < DAMAGE_DEFLECT_TIME)
		{
			ratio /= DAMAGE_DEFLECT_TIME;
			angles[PITCH] += ratio * cg.v_dmg_pitch;
			angles[ROLL] += ratio * cg.v_dmg_roll;
		}
		else
		{
			ratio = 1.0f - (ratio - DAMAGE_DEFLECT_TIME) / DAMAGE_RETURN_TIME;
			if (ratio > 0.0f)
			{
				angles[PITCH] += ratio * cg.v_dmg_pitch;
				angles[ROLL] += ratio * cg.v_dmg_roll;
			}
		}
	}

	// Add angles based on velocity.
	VectorCopy(cg.predictedPlayerState.velocity, predicted_velocity);

	delta = DotProduct(predicted_velocity, cg.refdef.viewaxis[0]);
#ifdef SP_GAME
	angles[PITCH] += delta * cg_runpitch.value;
#else
	angles[PITCH] += delta * cg_runPitch.value;
#endif

	delta = DotProduct(predicted_velocity, cg.refdef.viewaxis[1]);
#ifdef SP_GAME
	angles[ROLL] -= delta * cg_runroll.value;
#else
	angles[ROLL] -= delta * cg_runRoll.value;
#endif

	// Add angles based on bob.

	// Make sure the bob is visible even at low speeds.
	speed = (cg.xyspeed > 200.0f) ? cg.xyspeed : 200.0f;

#ifdef SP_GAME
	delta = cg.bobfracsin * cg_bobpitch.value * speed;
#else
	delta = cg.bobfracsin * cg_bobPitch.value * speed;
#endif

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{// if crouching, accentuate the pitch
		delta *= 3.0f; // crouching
		angles[PITCH] += delta;
#ifdef SP_GAME
		delta = cg.bobfracsin * cg_bobroll.value * speed;
#else
		delta = cg.bobfracsin * cg_bobRoll.value * speed;
#endif
	}

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{ // if crouching, accentuate the roll
		delta *= 3.0f; // crouching accentuates roll
	}

#ifdef SP_GAME
	if (cg.snap
		&& ((cg.snap->ps.eFlags & EF_MEDITATING) != 0))
	{
		delta *= 3.0f; // meditating: same treatment as crouch
		angles[PITCH] += delta;
		delta = cg.bobfracsin * cg_bobroll.value * speed;
	}

	if (cg.snap
		&& ((cg.snap->ps.eFlags & EF_MEDITATING) != 0))
	{
		delta *= 3.0f; // meditating accentuates roll
	}

	if (cg.bobcycle & 1)
	{
		delta = -delta;
	}
	angles[ROLL] += delta;

	//===================================

	// First‑person view height (unless first‑person saber override).
	if (first_person_saber == qfalse)
	{
		if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
		{
			if (&g_entities[cg.snap->ps.viewEntity] &&
				g_entities[cg.snap->ps.viewEntity].client &&
				g_entities[cg.snap->ps.viewEntity].client->ps.viewheight)
			{
				origin[2] += g_entities[cg.snap->ps.viewEntity].client->ps.viewheight;
			}
			else
			{
				origin[2] += 4.0f; // fallback
			}
		}
		else
		{
#else
	if (cg.bobcycle & 1)
		delta = -delta;
	angles[ROLL] += delta;
#endif

	//===================================

	// add view height
	origin[2] += cg.predictedPlayerState.viewheight;
#ifdef SP_GAME
		}
	}
#endif

	// Smooth out duck height changes.
	time_delta = cg.time - cg.duckTime;
	if (time_delta < DUCK_TIME)
	{
#ifdef SP_GAME
		cg.refdef.vieworg[2] -= cg.duckChange *
			(float)(DUCK_TIME - time_delta) / (float)DUCK_TIME;
	}

	// Add bob height.
	bob = cg.bobfracsin * cg.xyspeed * cg_bobup.value;
#else
		cg.refdef.vieworg[2] -= cg.duckChange
			* (DUCK_TIME - time_delta) / DUCK_TIME;
		}

	// add bob height
	bob = cg.bobfracsin * cg.xyspeed * cg_bobUp.value;
#endif
	if (bob > 6.0f)
	{
		bob = 6.0f;
	}
	origin[2] += bob;

#ifdef SP_GAME
	// Add fall height.
	delta = (float)(cg.time - cg.landTime);
#else
	// add fall height
	delta = cg.time - cg.landTime;
#endif
	if (delta < LAND_DEFLECT_TIME)
	{
		f = delta / LAND_DEFLECT_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	}
	else if (delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME)
	{
		delta -= LAND_DEFLECT_TIME;
		f = 1.0f - delta / LAND_RETURN_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	}

	// Add step offset.
	CG_StepOffset();

#ifdef SP_GAME
	// Lean offset.
	if (cg.snap->ps.leanofs != 0)
	{
		vec3_t right = {};

		cg.refdefViewAngles[2] += (float)cg.snap->ps.leanofs / 2.0f;
		AngleVectors(cg.refdefViewAngles, NULL, right, NULL);
		VectorMA(cg.refdef.vieworg, (float)cg.snap->ps.leanofs, right, cg.refdef.vieworg);
	}

	// Neck pivot (disabled).
	}
#else
	// add kick offset

	VectorAdd(origin, cg.kick_origin, origin);

	// Neck pivot (disabled).
}

static void CG_OffsetFighterView(void)
{
	vec3_t vehFwd = { 0 }, vehRight = { 0 }, vehUp = { 0 }, backDir = { 0 };
	vec3_t camOrg = { 0 }, camBackOrg = { 0 };
	float horzOffset = cg_thirdPersonHorzOffset.value;
	float vertOffset = cg_thirdPersonVertOffset.value;
	float pitchOffset = cg_thirdPersonPitchOffset.value;
	const float yawOffset = cg_thirdPersonAngle.value;
	float range = cg_thirdPersonRange.value;
	trace_t trace = { 0 };
	const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

	AngleVectors(cg.refdef.viewangles, vehFwd, vehRight, vehUp);

	if (veh->m_pVehicle &&
		veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
	{
		//override the horizontal offset with what the vehicle wants it to be
		horzOffset = veh->m_pVehicle->m_pVehicleInfo->cameraHorzOffset;
		vertOffset = veh->m_pVehicle->m_pVehicleInfo->cameraVertOffset;
		//NOTE: no yaw offset?
		pitchOffset = veh->m_pVehicle->m_pVehicleInfo->cameraPitchOffset;
		range = veh->m_pVehicle->m_pVehicleInfo->cameraRange;
		if (CG_FighterCamTight(veh))
		{
			//(2026-10-13) closer, and steady when strafing
			range *= FIGHTER_CAM_TIGHT_RANGE;
		}
		else if (veh->playerState->hackingTime)
		{
			horzOffset += (float)veh->playerState->hackingTime / MAX_STRAFE_TIME * -80.0f;
			range += fabs((float)veh->playerState->hackingTime / MAX_STRAFE_TIME) * 100.0f;
		}
		//(2026-12-14) the player's preset and vehcam distance, the pilot's speed (as the chase camera)
		range *= CG_VehCamRangeScale();
		horzOffset += CG_VehCamHorzAdd();
		vertOffset += CG_VehCamVertAdd();
		pitchOffset += CG_VehCamPitchAdd();
	}

	//Set camera viewing position
	VectorMA(cg.refdef.vieworg, horzOffset, vehRight, camOrg);
	VectorMA(camOrg, vertOffset, vehUp, camOrg);

	//trace to that pos
	CG_Trace(&trace, cg.refdef.vieworg, cameramins, cameramaxs, camOrg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction < 1.0)
	{
		VectorCopy(trace.endpos, camOrg);
	}

	// Set camera viewing direction.
	cg.refdef.viewangles[YAW] += yawOffset;
	cg.refdef.viewangles[PITCH] += pitchOffset;

	//Now bring the cam back from that pos and angles at range
	AngleVectors(cg.refdef.viewangles, backDir, NULL, NULL);
	VectorScale(backDir, -1, backDir);

	VectorMA(camOrg, range, backDir, camBackOrg);

	//trace to that pos
	CG_Trace(&trace, camOrg, cameramins, cameramaxs, camBackOrg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	VectorCopy(trace.endpos, camOrg);

	//FIXME: do we need to smooth the org?
	// ...and of course we should copy the new view location to the proper spot too.
	VectorCopy(camOrg, cg.refdef.vieworg);
}

//======================================================================

#define	WAVE_AMPLITUDE	1
#define	WAVE_FREQUENCY	0.4
#endif

// who sits or kneels feels a drug or a stun less
#define CG_SITS_OR_KNEELS(anim) ((anim) == BOTH_MEDITATE \
	|| (anim) == BOTH_MEDITATE_SABER \
	|| (anim) == BOTH_CROUCH1 \
	|| (anim) == BOTH_CROUCH3 \
	|| (anim) == BOTH_CROUCH4 \
	|| (anim) == BOTH_CROUCH1IDLE \
	|| (anim) == BOTH_STAND_TO_KNEEL \
	|| (anim) == BOTH_KNEES2TO1)

/*
====================
CG_CalcFovFromX

Calcs Y FOV from given X FOV
====================
*/
qboolean CG_CalcFOVFromX(float fov_x)
{
	qboolean inwater = qfalse;

	if (cg_fovAspectAdjust.integer)
	{
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
#ifdef SP_GAME
		constexpr float base_aspect = 0.75f; // 3/4
#else
		const float base_aspect = 0.75f; // 3/4
#endif
		const float aspect = (float)(cgs.glconfig.vidWidth) / (float)(cgs.glconfig.vidHeight);
		const float desired_fov = fov_x;

		fov_x = atan(tan(desired_fov * M_PI / 360.0f) * base_aspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

#ifdef SP_GAME
	cg.refdef.viewContents = 0;
	if (gi.totalMapContents() & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
#endif

		// as SP: a camera in water, slime or lava sees it sway (cg_draw.c draws the colour by viewContents)
		cg.refdef.viewContents = CG_PointContents(cg.refdef.vieworg, -1);
#ifdef SP_GAME
	}
#endif
	if (cg.refdef.viewContents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		const float v = WAVE_AMPLITUDE * sin(phase);
		fov_x += v;
		fov_y -= v;
		inwater = qtrue;
	}
	else
	{
		inwater = qfalse;
	}

	// see if we are drugged by an interrogator.  We muck with the FOV here, a bit later, after viewangles are calc'ed, I muck with those too.
	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = (float)(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

		if (CG_SITS_OR_KNEELS(cg.snap->ps.legsAnim))
		{
			fov_x += 25.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 5.0f * perc;
		}
		else if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_ABSORB)
		{
			fov_x += 15.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 2.0f * perc;
		}
		else
		{
			fov_x += 45.0f * perc;
			fov_y -= cos(cg.time * 0.0018f) * 15.0f * perc;
		}
	}

	if (cg.stunnedTime > 0 && cg.stunnedTime > cg.time)
	{
		const float perc = (float)(cg.stunnedTime - cg.time) / 2500.0f; // goes for 2.5 seconds

		if (CG_SITS_OR_KNEELS(cg.snap->ps.legsAnim))
		{
			fov_x += 25.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 5.0f * perc;
		}
		else if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_ABSORB)
		{
			fov_x += 15.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 2.0f * perc;
		}
		else
		{
			fov_x += 45.0f * perc;
			fov_y -= cos(cg.time * 0.0018f) * 15.0f * perc;
		}
	}

	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	return inwater;
}

#ifdef SP_GAME
float CG_ForceSpeedFOV()
{
	float fov = 0.0f;
	const float time_left = player->client->ps.forcePowerDuration[FP_SPEED] - cg.time;
	const float length = FORCE_SPEED_DURATION * forceSpeedValue[FP_TableLevel(player->client->ps.forcePowerLevel[FP_SPEED])];
	const float amt = forceSpeedFOVMod[FP_TableLevel(player->client->ps.forcePowerLevel[FP_SPEED])];
	if (time_left < 500)
	{
		//start going back
		fov = cg_fov.value + time_left / 500 * amt;
	}
	else if (length - time_left < 1000)
	{
		//start zooming in
		fov = cg_fov.value + (length - time_left) / 1000 * amt;
	}
	else
	{
		//stay at this FOV
		fov = cg_fov.value + amt;
	}
	return fov;
}
#endif

// ---------------------------------------------------------------------------------------------------------------
// Sprint camera (2026-11-01, DH; ported from SJE): while sprinting the view widens by cg_sprintFov degrees, eased
// in and out over cg_sprintFovTime ms (the original: +20 over 300 ms). Not while zoomed, dead or in a cutscene. 0 = off.
// ---------------------------------------------------------------------------------------------------------------
static float cgSprintBlend = 0.0f;
static int cgSprintBlendTime = 0;

static float CG_SprintFovAdd(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	qboolean sprinting = ps->PlayerEffectFlags & 1 << PEF_SPRINTING ? qtrue : qfalse;

	if (cg_sprintFov.value == 0.0f)
	{
		cgSprintBlend = 0.0f;
		return 0.0f;
	}
#ifdef SP_GAME
	if (in_camera || cg.zoomMode || ps->stats[STAT_HEALTH] <= 0)
	{
#else
	if (ps->pm_type == PM_SPECTATOR || ps->pm_type == PM_INTERMISSION || ps->zoomMode || ps->stats[STAT_HEALTH] <= 0)
	{
#endif
		sprinting = qfalse;
	}
	if (cgSprintBlendTime != cg.time)
	{
		float step = 1.0f;

		if (cg_sprintFovTime.value > 0.0f && cg.time > cgSprintBlendTime && cg.time - cgSprintBlendTime < 1000)
		{
			step = (float)(cg.time - cgSprintBlendTime) / cg_sprintFovTime.value;
		}
		cgSprintBlend += sprinting ? step : -step;
		if (cgSprintBlend < 0.0f)
		{
			cgSprintBlend = 0.0f;
		}
		else if (cgSprintBlend > 1.0f)
		{
			cgSprintBlend = 1.0f;
		}
		cgSprintBlendTime = cg.time;
	}
	// smoothstep, so it eases in and out
	return cg_sprintFov.value * cgSprintBlend * cgSprintBlend * (3.0f - 2.0f * cgSprintBlend);
	}

#ifdef SP_GAME
/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
static qboolean CG_CalcFov(void)
{
	float fov_x{};
	const qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		fov_x = 80;
	}
	else if (cg.snap
		&& cg.snap->ps.viewEntity > 0
		&& cg.snap->ps.viewEntity < ENTITYNUM_WORLD
		&& (!cg.renderingThirdPerson || g_entities[cg.snap->ps.viewEntity].e_DieFunc == dieF_camera_die))
	{
		// if in entity camera view, use a special FOV
		if (&g_entities[cg.snap->ps.viewEntity] &&
			g_entities[cg.snap->ps.viewEntity].NPC)
		{
			fov_x = g_entities[cg.snap->ps.viewEntity].NPC->stats.hfov;
			//sanity-cap?
			if (fov_x > 120)
			{
				fov_x = 120;
			}
			else if (fov_x < 10)
			{
				fov_x = 10;
			}
		}
		else
		{
			if (cg.overrides.active & CG_OVERRIDE_FOV)
			{
				fov_x = cg.overrides.fov;
			}
			else
			{
				fov_x = 120;
			}
		}
	}
	else if (!doing_dash_action &&
		(!cg.zoomMode || cg.zoomMode > 2) &&
		cg.snap->ps.forcePowersActive & 1 << FP_SPEED && player->client->ps.forcePowerDuration[FP_SPEED])
	{
		fov_x = CG_ForceSpeedFOV();
	}
	else
	{
		// user selectable
		if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			fov_x = cg.overrides.fov;
		}
		else if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
		//(2026-12-14) a vehicle's pilot: a little wider with speed, more in a boost (cg_vehCamFx)
		fov_x += CG_VehCamFov();
		if (fov_x < 1)
		{
			fov_x = 1;
		}
		else if (fov_x > 160)
		{
			fov_x = 160;
		}

		// Disable zooming when in third person
		if (cg.zoomMode && cg.zoomMode < 3)// light amp goggles do none of the zoom silliness
		{
			if (!cg.zoomLocked)
			{
				if (cg.zoomMode == 1)
				{
					// binoculars zooming either in or out
					cg_zoomFov += cg.zoomDir * cg.frametime * 0.05f;
				}
				else
				{
					// disruptor zooming in faster
					cg_zoomFov -= cg.frametime * 0.075f;
				}

				// Clamp zoomFov
				const float actual_fov = cg.overrides.active & CG_OVERRIDE_FOV ? cg.overrides.fov : cg_fov.value;
				if (cg_zoomFov < MAX_ZOOM_FOV)
				{
					cg_zoomFov = MAX_ZOOM_FOV;
				}
				else if (cg_zoomFov > actual_fov)
				{
					cg_zoomFov = actual_fov;
				}
				else
				{
					//still zooming
					static int zoom_sound_time = 0;

					if (zoom_sound_time < cg.time)
					{
						sfxHandle_t snd = 0;

						if (cg.zoomMode == 1)
						{
							snd = cgs.media.zoomLoop;
						}
						else
						{
							snd = cgs.media.disruptorZoomLoop;
						}

						// huh?  This could probably just be added as a looping sound??
						cgi_S_StartSound(cg.refdef.vieworg, ENTITYNUM_WORLD, CHAN_LOCAL, snd);
						zoom_sound_time = cg.time + 150;
					}
				}
			}

			fov_x = cg_zoomFov;
		}
		else
		{
			const float f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			// the zoom-out ease is for the first person view; back in third person it narrowed the
			// camera behind the player's head and then swung it out (closing the binoculars)
			if (f <= 1.0 && !cg.renderingThirdPerson)
			{
				fov_x = cg_zoomFov + f * (fov_x - cg_zoomFov);
			}

			// sprint camera (2026-11-01, ported from SJE)
			fov_x += CG_SprintFovAdd();
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	return CG_CalcFOVFromX(fov_x);
}
#else
// ---------------------------------------------------------------------------------------------------------------
// (2026-12-16) SP's CG_ForceSpeedFOV: force speed widens the view by 20 / 30 / 40 degrees (its level), eased in over
// its first second and out over its last half second. The cgame times its length (w_force.c FORCE_SPEED_DURATION_*)
// from when it starts; stopped sooner, it eases out over half a second from where it was.
// ---------------------------------------------------------------------------------------------------------------
static const float cgSpeedFovMod[NUM_FORCE_POWER_LEVELS] = { 0.0f, 20.0f, 30.0f, 40.0f };
static const float cgSpeedFovLength[NUM_FORCE_POWER_LEVELS] = { 0.0f, 1500.0f, 2000.0f, 10000.0f };
static int cgSpeedFovStart = 0;
static int cgSpeedFovStop = 0;
static float cgSpeedFovLast = 0.0f;

static float CG_ForceSpeedFovAdd(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const int lvl = ps->fd.forcePowerLevel[FP_SPEED];

	if (ps->fd.forcePowersActive & 1 << FP_SPEED && lvl > FORCE_LEVEL_0 && lvl < NUM_FORCE_POWER_LEVELS
		&& !ps->zoomMode && ps->stats[STAT_HEALTH] > 0 && ps->pm_type != PM_SPECTATOR && ps->pm_type != PM_INTERMISSION)
	{
		if (!cgSpeedFovStart || cgSpeedFovStart > cg.time)
		{
			cgSpeedFovStart = cg.time;
		}
		const float since = (float)(cg.time - cgSpeedFovStart);
		const float left = (bg_spForce ? 10000.0f * bg_worldScale : cgSpeedFovLength[lvl]) - since;
		const float amt = cgSpeedFovMod[lvl];
		float add;
		if (left < 500.0f)
		{
			//start going back
			add = (left > 0.0f ? left : 0.0f) / 500.0f * amt;
		}
		else if (since < 1000.0f)
		{
			//start zooming in
			add = since / 1000.0f * amt;
		}
		else
		{
			//stay at this FOV
			add = amt;
		}
		cgSpeedFovLast = add;
		cgSpeedFovStop = cg.time;
		return add;
	}
	cgSpeedFovStart = 0;
	if (cgSpeedFovLast > 0.0f && cg.time >= cgSpeedFovStop && cg.time - cgSpeedFovStop < 500)
	{
		return cgSpeedFovLast * (1.0f - (float)(cg.time - cgSpeedFovStop) / 500.0f);
	}
	cgSpeedFovLast = 0.0f;
	return 0.0f;
}

/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
float zoomFov; //this has to be global client-side

static qboolean CG_CalcFov(void)
{
	float fov_x = 0.0f;
	int inwater = 0;
	float actual_fov = 0.0f;

	float thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value;
	float thirdPersonRange = cg_thirdPersonRange.value;

	if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
		|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
		&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
		&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
	{
		actual_fov = cg_truefov.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER))
	{
		thirdPersonPitchOffset = 50.0f;
		thirdPersonRange = 100.0f;
		actual_fov = cg_oversizedview.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER))
	{
		thirdPersonPitchOffset = 10.0f;
		thirdPersonRange = 70.0f;
		actual_fov = cg_saberlockfov.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDJEDI))
	{
		thirdPersonRange = 100.0f;
		actual_fov = cg_oversizedview.value;
	}
	else if (cg.renderingThirdPerson && CG_CameraBlending())
	{
		//saber lock / aiming camera (also while it blends in or out)
		actual_fov = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(cg_fov.value, AIM_CAMERA_FOV), SABERLOCK_CAMERA_FOV),
			cg_fov.value);
	}
	else
	{
		//(2026-12-14) a vehicle's pilot: a little wider with speed, more in a boost (cg_vehCamFx)
		actual_fov = cg_fov.value + CG_VehCamFov();
	}

	if (actual_fov < 1)
	{
		actual_fov = 1;
	}
	if (actual_fov > 180)
	{
		actual_fov = 180;
	}

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		fov_x = 80; //90;
	}
	else
	{
		// user selectable
		if (cgs.dmflags & DF_FIXED_FOV)
		{
			// dmflag to prevent wide fov for all clients
			fov_x = 80; //90;
		}
		else
		{
			fov_x = actual_fov;
			if (fov_x < 1)
			{
				fov_x = 1;
			}
			else if (fov_x > 160)
			{
				fov_x = 160;
			}
		}

		if (CG_ViewEntityNum())
		{
			// through an NPC's eyes (SP: the NPC's own field of view, at most 120 - what every droid of NPCs.cfg has)
			// or through a security camera (SP: 120); through a panel's gun 90 (SP: panel_turret_think, 2026-12-12)
			fov_x = cg_entities[cg.snap->ps.viewEntity].currentState.eType != ET_NPC
				&& cg_entities[cg.snap->ps.viewEntity].currentState.weapon == WP_TURRET ? 90 : 120;
		}

		if (cg.predictedPlayerState.zoomMode == 2)
		{
			//binoculars
			if (zoomFov > 40.0f)
			{
				zoomFov -= cg.frametime * 0.075f;

				if (zoomFov < 40.0f)
				{
					zoomFov = 40.0f;
				}
				else if (zoomFov > actual_fov)
				{
					zoomFov = actual_fov;
				}
			}

			fov_x = zoomFov;
		}
		else if (cg.predictedPlayerState.zoomMode)
		{
			if (!cg.predictedPlayerState.zoomLocked)
			{
				if (zoomFov > 50)
				{
					//Now starting out at nearly half zoomed in
					zoomFov = 50;
				}
				zoomFov -= cg.frametime * 0.035f; //0.075f;

				if (zoomFov < MAX_ZOOM_FOV)
				{
					zoomFov = MAX_ZOOM_FOV;
				}
				else if (zoomFov > actual_fov)
				{
					zoomFov = actual_fov;
				}
				else
				{
					// Still zooming
					static int zoomSoundTime = 0;

					if (zoomSoundTime < cg.time || zoomSoundTime > cg.time + 10000)
					{
						trap->S_StartSound(cg.refdef.vieworg, ENTITYNUM_WORLD, CHAN_LOCAL, cgs.media.disruptorZoomLoop);
						zoomSoundTime = cg.time + 300;
					}
				}
			}

			if (zoomFov < MAX_ZOOM_FOV)
			{
				zoomFov = 50; // hack to fix zoom during vid restart
			}
			fov_x = zoomFov;
		}
		else
		{
			zoomFov = 80;

			const float f = (cg.time - cg.predictedPlayerState.zoomTime) / ZOOM_OUT_TIME;
			if (f <= 1.0)
			{
				fov_x = cg.predictedPlayerState.zoomFov + f * (fov_x - cg.predictedPlayerState.zoomFov);
			}

			// sprint camera (2026-11-01, ported from SJE); force speed's (as SP, 2026-12-16) - the wider of the two
			{
				const float sprint_add = CG_SprintFovAdd();
				const float speed_add = CG_ForceSpeedFovAdd();
				fov_x += speed_add > sprint_add ? speed_add : sprint_add;
			}
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	if (cg_fovAspectAdjust.integer)
	{
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	// warp if underwater
	cg.refdef.viewContents = CG_PointContents(cg.refdef.vieworg, -1);
	if (cg.refdef.viewContents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		const float v = WAVE_AMPLITUDE * sin(phase);
		fov_x += v;
		fov_y -= v;
		inwater = qtrue;
	}
	else
	{
		inwater = qfalse;
	}

	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	if (cg.predictedPlayerState.zoomMode)
	{
		cg.zoomSensitivity = zoomFov / actual_fov;
	}
	else if (!cg.zoomed)
	{
		cg.zoomSensitivity = 1;
	}
	else
	{
		cg.zoomSensitivity = cg.refdef.fov_y / 75.0;
	}

	return inwater;
}
#endif

/*
===============
CG_DamageBlendBlob

===============
*/
static void CG_DamageBlendBlob(void)
{
	refEntity_t ent = SHR_ZERO;

	if (!cg.damageValue)
	{
		return;
	}

#ifdef SP_GAME
	constexpr int max_time = DAMAGE_TIME;
#else
	const int max_time = DAMAGE_TIME;
#endif
	const int t = cg.time - cg.damageTime;
	if (t <= 0 || t >= max_time)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);
	ent.reType = RT_SPRITE;
	ent.renderfx = RF_FIRST_PERSON;

	VectorMA(cg.refdef.vieworg, 8, cg.refdef.viewaxis[0], ent.origin);
	VectorMA(ent.origin, cg.damageX * -8, cg.refdef.viewaxis[1], ent.origin);
	VectorMA(ent.origin, cg.damageY * 8, cg.refdef.viewaxis[2], ent.origin);

	ent.radius = cg.damageValue * 3 * (1.0 - (float)(t) / max_time);

#ifdef SP_GAME
	ent.customShader = cgs.media.damageBlendBlobShader;
#else
	if (cg.snap->ps.damageType == 0)
	{
		//pure health
		ent.customShader = cgs.media.viewPainShader;
#endif
		ent.shaderRGBA[0] = 180 * (1.0 - (float)(t) / max_time);
		ent.shaderRGBA[1] = 50 * (1.0 - (float)(t) / max_time);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)(t) / max_time);
		ent.shaderRGBA[3] = 255;
#ifndef SP_GAME
	}
	else if (cg.snap->ps.damageType == 1)
	{
		//pure shields
		ent.customShader = cgs.media.viewPainShader_Shields;
		ent.shaderRGBA[0] = 50 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[1] = 180 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[3] = 255;
	}
	else
	{
		//shields and health
		ent.customShader = cgs.media.viewPainShader_ShieldsAndHealth;
		ent.shaderRGBA[0] = 180 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[1] = 180 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)t / max_time);
		ent.shaderRGBA[3] = 255;
	}
#endif

	cgi_R_AddRefEntityToScene(&ent);
}

#ifdef SP_GAME
/*
====================
CG_SaberClashFlare
====================
*/
extern int g_saberFlashTime;
extern vec3_t g_saberFlashPos;
extern qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y);
#endif

void CG_SaberClashFlare(void)
{
#ifdef SP_GAME
	constexpr int max_time = 150;

	const int t = cg.time - g_saberFlashTime;
#else
	const int max_time = 150;
	vec3_t dif = { 0 };
	vec4_t color = { 0 };
	int x = 0, y = 0;
	trace_t tr = { 0 };

	const int t = cg.time - cg_saberFlashTime;
#endif

	if (t <= 0 || t >= max_time)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

#ifdef SP_GAME
	vec3_t dif = {};

	// Don't do clashes for things that are behind us
	VectorSubtract(g_saberFlashPos, cg.refdef.vieworg, dif);
#else
	// Don't do clashes for things that are behind us
	VectorSubtract(cg_saberFlashPos, cg.refdef.vieworg, dif);
#endif

	if (DotProduct(dif, cg.refdef.viewaxis[0]) < 0.2)
	{
		return;
	}

#ifdef SP_GAME
	trace_t tr;

	CG_Trace(&tr, cg.refdef.vieworg, nullptr, nullptr, g_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}

	// RGBA: R_SetColor reads 4 floats. This was a vec3_t, so the alpha came from past the end of
	// the array (ASan stack-buffer-overflow on every saber clash flare).
	const vec4_t color = { 0.8f, 0.8f, 0.8f, 1.0f };
	int x = 0, y = 0;
#else
	CG_Trace(&tr, cg.refdef.vieworg, NULL, NULL, cg_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}
#endif
	float len = VectorNormalize(dif);

	// clamp to a known range
	if (len > 800)
	{
		len = 800;
	}

	const float v = (1.0f - (float)(t) / max_time) * ((1.0f - len / 800.0f) * 2.0f + 0.35f);

#ifdef SP_GAME
	CG_WorldCoordToScreenCoord(g_saberFlashPos, &x, &y);

	cgi_R_SetColor(color);

	CG_DrawPic(x - v * 300 * cgs.widthRatioCoef, y - v * 300,
		v * 600 * cgs.widthRatioCoef, v * 600,
		cgi_R_RegisterShader("gfx/effects/saberFlare"));
#else
	if (!CG_WorldCoordToScreenCoord(cg_saberFlashPos, &x, &y))
	{
		return;
	}

	// as SP's cgs.widthRatioCoef: the 640x480 virtual screen is stretched on wide screens, so narrow the
	// width to keep the flare round
	float width_ratio_coef = 1.0f;
	if (cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0)
	{
		width_ratio_coef = (float)(SCREEN_WIDTH * cgs.glconfig.vidHeight) / (float)(SCREEN_HEIGHT * cgs.glconfig.vidWidth);
	}

	VectorSet4(color, 0.8f, 0.8f, 0.8f, 1.0f);
	cgi_R_SetColor(color);

	CG_DrawPic(x - v * 300 * width_ratio_coef, y - v * 300, v * 600 * width_ratio_coef, v * 600,
		trap->R_RegisterShader("gfx/effects/saberFlare"));

	trap->R_SetColor(NULL);
#endif
}

#ifdef SP_GAME
/*
===============
CG_WalkerViewOrigin

What the camera of a walker's pilot looks at. The pilot sits on the driver tag in the walker's head, and the head
rocks from side to side and up and down with every step: a camera that looks at the pilot rocks with it. It looks
at where the head is on average instead - the tag's place relative to the walker, smoothed over a good second.
A walker also goes up a step all at once, as anything that walks here does; the camera follows that over a moment
(as it does for a player on foot) instead of jumping with it.
===============
*/
constexpr auto WALKER_VIEW_SMOOTH_MSEC = 1200.0f;
constexpr auto WALKER_STEP_SMOOTH_MSEC = 140.0f;
constexpr auto WALKER_STEP_MAX = 48.0f; // a change in height beyond this is no step (a fall, a lift): follow at once

static void CG_WalkerViewOrigin(const centity_t * walker, const qboolean boarding, const vec3_t pilot_org, vec3_t view_org)
{
#else
int cg_actionCamLastTime = 0;
vec3_t cg_actionCamLastPos;

//action cam routine -rww
static qboolean CG_ThirdPersonActionCam(void)
{
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];
	const clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];
	trace_t tr = { 0 };
	vec3_t positionDir = { 0 };
	vec3_t desiredAngles = { 0 };
	vec3_t desiredPos = { 0 };
	vec3_t v = { 0 };
	const float smoothFactor = 0.1f * timescale.value;

	if (!cent->ghoul2)
	{
		//if we don't have a g2 instance this frame for whatever reason then do nothing
		return qfalse;
	}

	if (cent->currentState.weapon != WP_SABER)
	{
		//just being safe, should not ever happen
		return qfalse;
	}

	if (cg.time - ci->saber[0].blade[0].trail.lastTime > 300)
	{
		//too long since we last got the blade position
		return qfalse;
	}

	//get direction from base to ent origin
	VectorSubtract(ci->saber[0].blade[0].trail.base, cent->lerpOrigin, positionDir);
	VectorNormalize(positionDir);

	//position the cam based on the direction and saber position
	VectorMA(cent->lerpOrigin, cg_thirdPersonRange.value * 2, positionDir, desiredPos);

	//trace to the desired pos to see how far that way we can actually go before we hit something
	//the endpos will be valid for our desiredpos no matter what
	CG_Trace(&tr, cent->lerpOrigin, NULL, NULL, desiredPos, cent->currentState.number, MASK_SOLID);
	VectorCopy(tr.endpos, desiredPos);

	if (cg.time - cg_actionCamLastTime > 300)
	{
		//do a third person offset first and grab the initial point from that
		CG_OffsetThirdPersonView();
		VectorCopy(cg.refdef.vieworg, cg_actionCamLastPos);
	}

	cg_actionCamLastTime = cg.time;

	//lerp the vieworg to the desired pos from the last valid
	VectorSubtract(desiredPos, cg_actionCamLastPos, v);

	if (VectorLength(v) > 64.0f)
	{
		//don't bother moving yet if not far from the last pos
		for (int i = 0; i < 3; i++)
		{
			cg_actionCamLastPos[i] = cg_actionCamLastPos[i] + v[i] * smoothFactor;
			cg.refdef.vieworg[i] = cg_actionCamLastPos[i];
		}
	}
	else
	{
		VectorCopy(cg_actionCamLastPos, cg.refdef.vieworg);
	}

	//Make sure the point is alright
	CG_Trace(&tr, cent->lerpOrigin, NULL, NULL, cg.refdef.vieworg, cent->currentState.number, MASK_SOLID);
	VectorCopy(tr.endpos, cg.refdef.vieworg);

	VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, positionDir);
	vectoangles(positionDir, desiredAngles);

	//just set the angles for now
	VectorCopy(desiredAngles, cg.refdef.viewangles);
	return qtrue;
}

vec3_t cg_lastTurretViewAngles = { 0 };

static qboolean CG_CheckPassengerTurretView(void)
{
	if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
		&& cg.predictedPlayerState.generic1) //as a passenger
	{
		//passenger in a vehicle
		const centity_t* vehCent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (vehCent->m_pVehicle
			&& vehCent->m_pVehicle->m_pVehicleInfo
			&& vehCent->m_pVehicle->m_pVehicleInfo->maxPassengers)
		{
			//a vehicle capable of carrying passengers
			for (int turretNum = 0; turretNum < MAX_VEHICLE_TURRETS; turretNum++)
			{
				if (vehCent->m_pVehicle->m_pVehicleInfo->turret[turretNum].iAmmoMax)
				{
					// valid turret
					if (vehCent->m_pVehicle->m_pVehicleInfo->turret[turretNum].passengerNum == cg.predictedPlayerState.
						generic1)
					{
						//I control this turret
						//Ah, crap, just look around freely... below method is way too wiggy
						VectorCopy(cg.predictedPlayerState.origin, cg.refdef.vieworg);
						VectorCopy(cg.predictedPlayerState.viewangles, cg.refdef.viewangles);
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
void CG_EmplacedView(vec3_t angles);
extern void CGCam_UpdateSmooth(vec3_t origin);
extern void CGCam_UpdateShake(vec3_t origin, vec3_t angles);
extern void CGCam_RenderScene(void);
void CGCam_UpdateFade(void);

/*
===============
CG_WalkerViewOrigin

What the camera of a walker's pilot looks at. The pilot sits on the driver tag in the walker's head, and the head
rocks from side to side and up and down with every step: a camera that looks at the pilot rocks with it. It looks
at where the head is on average instead - the tag's place relative to the walker, smoothed over a good second.
A walker also goes up a step all at once; the camera follows that over a moment instead of jumping with it.
(The same as in SP.)
===============
*/
#define WALKER_VIEW_SMOOTH_MSEC	1200.0f
#define WALKER_STEP_SMOOTH_MSEC	140.0f
#define WALKER_STEP_MAX			48.0f	// a change in height beyond this is no step (a fall, a lift): follow at once
#define WALKER_VIEW_JUMP		64.0f	// the pilot moved this far against the walker at once: he is getting in
#define WALKER_VIEW_RANGE		512.0f	// further than this from the walker, its position is not to be trusted

static void CG_WalkerViewOrigin(const int walker_num, const vec3_t walker_org, const float walker_yaw,
	const vec3_t pilot_org, vec3_t view_org)
{
#endif
	static int last_walker = ENTITYNUM_NONE;
	static int last_time = 0;
	static vec3_t smoothed = { 0.0f, 0.0f, 0.0f }; // the pilot from the walker's origin: forward, right, up
	static float smoothed_height = 0.0f; // of the walker

#ifdef SP_GAME
	const vec3_t yaw_angles = { 0.0f, walker->lerpAngles[YAW], 0.0f };
	vec3_t fwd = {}, right = {}, delta = {}, local = {};
#else
	vec3_t yaw_angles = { 0 }, fwd = { 0 }, right = { 0 }, delta = { 0 }, local = { 0 }, change = { 0 };
	const int elapsed = cg.time - last_time;

	VectorSubtract(pilot_org, walker_org, delta);
	if (VectorLength(delta) > WALKER_VIEW_RANGE)
	{
		last_walker = ENTITYNUM_NONE;
		VectorCopy(pilot_org, view_org);
		return;
	}

	VectorSet(yaw_angles, 0.0f, walker_yaw, 0.0f);
#endif

	AngleVectors(yaw_angles, fwd, right, NULL);
#ifdef SP_GAME
	VectorSubtract(pilot_org, walker->lerpOrigin, delta);
#endif
	VectorSet(local, DotProduct(delta, fwd), DotProduct(delta, right), delta[2]);

#ifdef SP_GAME
	const int elapsed = cg.time - last_time;
	if (last_walker != walker->currentState.number || boarding || elapsed < 0 || elapsed > 500 || cg.thisFrameTeleport)
	{
		//getting in (the pilot is not on the tag yet), or a loaded game: start from where the pilot is
		VectorCopy(local, smoothed);
		smoothed_height = walker->lerpOrigin[2];
#else
	VectorSubtract(local, smoothed, change);

	if (last_walker != walker_num || elapsed < 0 || elapsed > 500 || cg.thisFrameTeleport
		|| VectorLength(change) > WALKER_VIEW_JUMP)
	{
		//just got in, or a new map: start from where the pilot is
		VectorCopy(local, smoothed);
		smoothed_height = walker_org[2];
#endif
	}
	else
	{
		const float frac = 1.0f - expf(-(float)(elapsed) / WALKER_VIEW_SMOOTH_MSEC);
#ifndef SP_GAME
		int i = 0;
#endif
		for (int i = 0; i < 3; i++)
		{
			smoothed[i] += (local[i] - smoothed[i]) * frac;
		}

#ifdef SP_GAME
		if (fabsf(walker->lerpOrigin[2] - smoothed_height) > WALKER_STEP_MAX)
		{
			smoothed_height = walker->lerpOrigin[2];
		}
		else
		{
			smoothed_height += (walker->lerpOrigin[2] - smoothed_height)
				* (1.0f - expf(-static_cast<float>(elapsed) / WALKER_STEP_SMOOTH_MSEC));
		}
	}
	last_walker = walker->currentState.number;
	last_time = cg.time;

	VectorMA(walker->lerpOrigin, smoothed[0], fwd, view_org);
#else
		if (fabsf(walker_org[2] - smoothed_height) > WALKER_STEP_MAX)
		{
			smoothed_height = walker_org[2];
		}
		else
		{
			smoothed_height += (walker_org[2] - smoothed_height)
				* (1.0f - expf(-(float)elapsed / WALKER_STEP_SMOOTH_MSEC));
		}
	}
	last_walker = walker_num;
	last_time = cg.time;

	VectorMA(walker_org, smoothed[0], fwd, view_org);
#endif
	VectorMA(view_org, smoothed[1], right, view_org);
	view_org[2] = smoothed_height + smoothed[2];
}

#ifndef SP_GAME
/*
-------------------------
The view through another entity (ps.viewEntity: the script command SET_VIEWENTITY, a droid the player steers; as SP)

The server sends the entity and what can be seen from it. The view is at its eyes. An NPC turns by this player's
mouse: its view angles are his command angles plus the delta_angles of his own player state (the server keeps them the
same as the NPC's, g_active.c G_SetViewEntity), so the view follows the mouse at once, as his own view does.
-------------------------
*/
int CG_ViewEntityNum(void)
{
	if (cg.snap && cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD
		&& cg_entities[cg.snap->ps.viewEntity].currentValid && cg.snap->ps.pm_type != PM_INTERMISSION)
	{
		return cg.snap->ps.viewEntity;
	}
	return 0;
}

static void CG_ViewEntityView(void)
{
	const centity_t* cent = &cg_entities[cg.snap->ps.viewEntity];

	VectorCopy(cent->lerpOrigin, cg.refdef.vieworg);
	VectorCopy(cent->lerpAngles, cg.refdef.viewangles);

	if (cent->currentState.eType == ET_NPC)
	{
		const int solid = cent->currentState.solid;

		if (solid && solid != SOLID_BMODEL)
		{
			// its eyes: the top of its box and the usual offset (bg_pmove.c gives an NPC that view height; the box comes
			// packed in its entity state, as for the prediction's traces)
			cg.refdef.vieworg[2] += (float)((solid >> 16 & 255) - 32 + STANDARD_VIEWHEIGHT_OFFSET);
		}
		if (!cg.demoPlayback && !(cg.snap->ps.pm_flags & PMF_FOLLOW))
		{
			usercmd_t cmd = { 0 };

			trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);
			for (int i = 0; i < 3; i++)
			{
				// (bg_pmove.c PM_UpdateViewAngles)
				short temp = (short)(cmd.angles[i] + cg.snap->ps.delta_angles[i]);

				if (i == PITCH)
				{
					if (temp > 16000)
					{
						temp = 16000;
					}
					else if (temp < -16000)
					{
						temp = -16000;
					}
				}
				cg.refdef.viewangles[i] = SHORT2ANGLE(temp);
			}
		}
		cg.refdef.viewangles[ROLL] = 0;
	}
	AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
}

#endif

/*
Down in a mission and waiting for a revive (g_target.c G_MissionDownThink, FLAG_DOWNED): the body lies still - the
pmove holds his view angles (PM_AdjustAnglesForKnockdown) - but he may look around (the team, 2026-12-13). Only the
camera turns: what the mouse or the stick has turned since he went down is added to the camera's angles, never to the
player's. Up again (or dead), the camera swings back to where he looks.
(2026-12-25, dennis) The same for the one who kneels reviving him, in SP and MP: his view angles are held for as long as
BOTH_CONSOLE1 is held on him (g_combat.c G_NPCReviveThink, g_target.c G_MissionDownThink).
*/
#ifdef SP_GAME
extern qboolean G_PlayerReviving(); // g_combat.c
#endif
// (2026-12-30) He hangs on a ledge, or flies in a force jump dash or a long leap: his body keeps its direction there, but he may look
// around. This also keeps the camera where it was when the ledge turns him to the wall.
static qboolean CG_LooksAround(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;

	if (!cg.snap || in_camera || ps->stats[STAT_HEALTH] <= 0 || ps->pm_type != PM_NORMAL
#ifndef SP_GAME
		|| cg.snap->ps.pm_flags & PMF_FOLLOW || cg.demoPlayback || ps->m_iVehicleNum
#endif
		)
	{
		return qfalse;
	}
#ifdef SP_GAME
	switch (ps->legsAnim)
#else
	switch (BG_UnstyleAnim(ps->legsAnim))
#endif
	{
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEJUMPDASH_LAND:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCELONGLEAP_LAND:
	case BOTH_FORCELONGLEAP_LAND2:
		return qtrue;
	default:
		return PM_InLedgeMove(ps->legsAnim);
	}
}

static void CG_DownedLook(void)
{
	static qboolean wasDown = qfalse;
	static float look[2] = { 0.0f, 0.0f }; // PITCH, YAW: the camera's offset from his held view angles
	static int lastAngles[2] = { 0, 0 };
	static float lastView[2] = { 0.0f, 0.0f }; // his view angles a frame ago
	static int lastTime = 0;
	usercmd_t cmd = { 0 };
#ifdef SP_GAME
	float* angles = cg.refdefViewAngles;
	const qboolean isDown = !in_camera && G_PlayerReviving() ? qtrue : qfalse;
#else
	float* angles = cg.refdef.viewangles;
	const qboolean held = cgs.gametype == GT_SINGLE_PLAYER
		&& cg.predictedPlayerState.torsoAnim == BOTH_CONSOLE1 && cg.predictedPlayerState.torsoTimer > 0 ? qtrue : qfalse;
	// (a console he has to hold USE at plays the same anim: there the view stays held, as SP, until the anim is over)
	static qboolean atConsole = qfalse;
	atConsole = held && (atConsole || cg.predictedPlayerState.hackingTime) ? qtrue : qfalse;
	const qboolean isReviving = held && !atConsole ? qtrue : qfalse;
	const qboolean isDown = cg.snap && !(cg.snap->ps.pm_flags & PMF_FOLLOW) && !cg.demoPlayback && !in_camera
		&& (isReviving || cg.predictedPlayerState.userInt3 & 1 << FLAG_DOWNED)
		&& cg.predictedPlayerState.stats[STAT_HEALTH] > 0 ? qtrue : qfalse;
#endif

	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), &cmd);
	const float view[2] = { angles[PITCH], angles[YAW] };
	const qboolean isFree = !isDown && cg.time - lastTime >= 0 && cg.time - lastTime < 500 && CG_LooksAround() ? qtrue : qfalse;
	if (isFree)
	{
		// the camera goes with the mouse or the stick: what his held body did not follow of it is the offset
		look[PITCH] += SHORT2ANGLE((short)(cmd.angles[PITCH] - lastAngles[PITCH])) - AngleSubtract(view[PITCH], lastView[PITCH]);
		look[YAW] = AngleNormalize180(look[YAW] + SHORT2ANGLE((short)(cmd.angles[YAW] - lastAngles[YAW]))
			- AngleSubtract(view[YAW], lastView[YAW]));
	}
	lastView[PITCH] = view[PITCH];
	lastView[YAW] = view[YAW];
	lastTime = cg.time;
	if (isDown || isFree)
	{
		if (isFree)
		{
			// (above)
		}
		else if (wasDown)
		{
			look[PITCH] += SHORT2ANGLE((short)(cmd.angles[PITCH] - lastAngles[PITCH]));
			look[YAW] = AngleNormalize180(look[YAW] + SHORT2ANGLE((short)(cmd.angles[YAW] - lastAngles[YAW])));
		}
		else
		{
			look[PITCH] = look[YAW] = 0.0f;
		}
		// (up and down as far as the third person camera goes)
		const float pitch = AngleNormalize180(angles[PITCH]);
		if (pitch + look[PITCH] > 80.0f)
		{
			look[PITCH] = 80.0f - pitch;
		}
		else if (pitch + look[PITCH] < -80.0f)
		{
			look[PITCH] = -80.0f - pitch;
		}
	}
	else if (look[PITCH] || look[YAW])
	{
		// back to his own view in a moment
		const float keep = 1.0f - cg.frametime / 150.0f;
		if (keep <= 0.0f || fabsf(look[PITCH]) < 0.5f && fabsf(look[YAW]) < 0.5f)
		{
			look[PITCH] = look[YAW] = 0.0f;
		}
		else
		{
			look[PITCH] *= keep;
			look[YAW] *= keep;
		}
	}
	wasDown = isDown;
	lastAngles[PITCH] = cmd.angles[PITCH];
	lastAngles[YAW] = cmd.angles[YAW];
	angles[PITCH] += look[PITCH];
	angles[YAW] = AngleNormalize360(angles[YAW] + look[YAW]);
}

// (2026-12-23) the last step, with the angles, the shakes and the field of view of this picture
static void CG_KeepPictureOutOfWalls(void)
{
	char z_near[32] = { 0 };

	if (!cg.renderingThirdPerson)
	{
		return;
	}
	SHR_Cvar_VariableStringBuffer("r_znear", z_near, sizeof z_near);
	CameraWall_KeepPictureOut(CG_Trace, cg.refdef.vieworg, cg.refdef.viewaxis, cg.refdef.fov_x, cg.refdef.fov_y,
		Com_Clamp(1.0f, 16.0f, atof(z_near)), cg.predictedPlayerState.clientNum, MASK_SOLID);
}

/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
static qboolean CG_CalcViewValues(void)
{
#ifdef SP_GAME
	playerState_t* ps = nullptr;
	qboolean view_ent_is_cam = qfalse;
#endif

	memset(&cg.refdef, 0, sizeof cg.refdef);

	// calculate size of 3D view
	CG_CalcVrect();

#ifdef SP_GAME
	if (cg.snap->ps.viewEntity != 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD &&
		g_entities[cg.snap->ps.viewEntity].client)
	{
		ps = &g_entities[cg.snap->ps.viewEntity].client->ps;
	}
	else
	{
		ps = &cg.predictedPlayerState;
	}
#ifndef FINAL_BUILD
	trap_Com_SetOrgAngles(ps->origin, ps->viewangles);
#endif
#else
	playerState_t* ps = &cg.predictedPlayerState;
#endif
	// intermission view
	if (ps->pm_type == PM_INTERMISSION)
	{
		VectorCopy(ps->origin, cg.refdef.vieworg);
#ifdef SP_GAME
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
#else
		VectorCopy(ps->viewangles, cg.refdef.viewangles);
#endif
		AnglesToAxis(cg.SHR_refdefViewAngles, cg.refdef.viewaxis);
#ifndef SP_GAME
		return CG_CalcFov();
	}

	if (CG_ViewEntityNum())
	{
		// through another entity's eyes
		CG_ViewEntityView();
#endif
		return CG_CalcFov();
	}

	cg.bobcycle = (ps->bobCycle & 128) >> 7;
	cg.bobfracsin = fabs(sin((ps->bobCycle & 127) / 127.0 * M_PI));
	cg.xyspeed = sqrt(ps->velocity[0] * ps->velocity[0] +
		ps->velocity[1] * ps->velocity[1]);

#ifdef SP_GAME
	const Vehicle_t* riding = G_IsRidingVehicle(&g_entities[0]);
	if (riding)
	{
		if (riding->m_pVehicleInfo && riding->m_pVehicleInfo->type == VH_WALKER)
		{
			CG_WalkerViewOrigin(&cg_entities[g_entities[0].owner->s.number], static_cast<qboolean>(riding->m_iBoarding != 0),
				ps->origin, cg.refdef.vieworg);
		}
		else
		{
#else
	if (cg.xyspeed > 270)
	{
		cg.xyspeed = 270;
	}

	const qboolean manningTurret = CG_CheckPassengerTurretView();
	if (!manningTurret)
	{
#endif
		//not manning a turret on a vehicle
		VectorCopy(ps->origin, cg.refdef.vieworg);
#ifdef SP_GAME
	}
	VectorCopy(cg_entities[g_entities[0].owner->s.number].lerpAngles, cg.refdefViewAngles);
	if (!(ps->eFlags & EF_NODRAW))
	{
		//riding it, not *inside* it
		//let us look up & down
		// (2026-12-14) fully, as MP (was * 0.2f: SP's camera followed the look up / down only by a fifth)
		cg.refdefViewAngles[PITCH] = cg_entities[ps->clientNum].lerpAngles[PITCH];
	}
		}
	else if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		//in an entity camera view
		{
			VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpOrigin, cg.refdef.vieworg);
		}
		VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpAngles, cg.refdefViewAngles);
		if (!Q_stricmp("misc_camera", g_entities[cg.snap->ps.viewEntity].classname) || g_entities[cg.snap->ps.
			viewEntity].s.weapon == WP_TURRET)
		{
			view_ent_is_cam = qtrue;
		}
		}
	else if (cg.renderingThirdPerson && !cg.zoomMode && cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ENT)
	{
		//different center, same angle
		VectorCopy(cg_entities[cg.overrides.thirdPersonEntity].lerpOrigin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
		}
	else
	{
		//player's center and angles
		VectorCopy(ps->origin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
		CG_DownedLook(); // (he revives someone: the camera turns, his body doesn't)
#else
		if (cg.predictedPlayerState.m_iVehicleNum && !cg.predictedPlayerState.generic1)
		{
			//the pilot of a walker: not the rocking driver tag, but where it is on average
			const centity_t* walker = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
			if (walker->m_pVehicle && walker->m_pVehicle->m_pVehicleInfo
				&& walker->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			{
				CG_WalkerViewOrigin(cg.predictedPlayerState.m_iVehicleNum, cg.predictedVehicleState.origin,
					cg.predictedVehicleState.viewangles[YAW], ps->origin, cg.refdef.vieworg);
			}
		}
		if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
			&& BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
			//can roll/pitch without restriction
		{
			//use the vehicle's viewangles to render view!
			VectorCopy(cg.predictedVehicleState.viewangles, cg.refdef.viewangles);
		}
		else
		{
			VectorCopy(ps->viewangles, cg.refdef.viewangles);
		}
		}
	VectorCopy(cg.refdef.viewangles, cg_lastTurretViewAngles);
	CG_DownedLook();

	if (cg_cameraOrbit.integer)
	{
		if (cg.time > cg.nextOrbitTime)
		{
			cg.nextOrbitTime = cg.time + cg_cameraOrbitDelay.integer;
			cg_thirdPersonAngle.value += cg_cameraOrbit.value;
		}
#endif
	}

	// add error decay
	if (cg_errorDecay.value > 0)
	{
		const int t = cg.time - cg.predictedErrorTime;
		const float f = (cg_errorDecay.value - t) / cg_errorDecay.value;
		if (f > 0 && f < 1)
		{
			VectorMA(cg.refdef.vieworg, f, cg.predictedError, cg.refdef.vieworg);
		}
		else
		{
			cg.predictedErrorTime = 0;
		}
	}

#ifdef SP_GAME
	if ((cg.renderingThirdPerson || cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE)
		&& !cg.zoomMode
		&& !view_ent_is_cam)
	{
		// back away from character
		//		if ( cg_thirdPerson.integer == CG_CAM_ABOVE)
		//		{			`
		//			CG_OffsetThirdPersonOverheadView();
		//		}
		//		else
		//		{
		// First person saber
		if (!cg.renderingThirdPerson)
		{
			if (cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE)
			{
				vec3_t dir = {};
				CG_OffsetFirstPersonView(qtrue);
				cg.refdef.vieworg[2] += 32;
				AngleVectors(cg.refdefViewAngles, dir, nullptr, nullptr);
				VectorMA(cg.refdef.vieworg, -2, dir, cg.refdef.vieworg);
			}
		}
		CG_OffsetThirdPersonView();
		//		}
	}
	else
	{
		// offset for local bobbing and kicks
		CG_OffsetFirstPersonView(qfalse);
		const centity_t* player_cent = &cg_entities[0];
		if (player_cent && player_cent->gent && player_cent->gent->client)
		{
			VectorCopy(cg.refdef.vieworg, player_cent->gent->client->renderInfo.eyePoint);
			VectorCopy(cg.refdefViewAngles, player_cent->gent->client->renderInfo.eyeAngles);
			if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
			{
				//in an entity camera view
				if (cg_entities[cg.snap->ps.viewEntity].gent->client)
				{
					//looking through a client's eyes
					VectorCopy(cg.refdef.vieworg,
						cg_entities[cg.snap->ps.viewEntity].gent->client->renderInfo.eyePoint);
					VectorCopy(cg.refdefViewAngles,
						cg_entities[cg.snap->ps.viewEntity].gent->client->renderInfo.eyeAngles);
				}
				else
				{
					//looking through a regular ent's eyes
					VectorCopy(cg.refdef.vieworg, cg_entities[cg.snap->ps.viewEntity].lerpOrigin);
					VectorCopy(cg.refdefViewAngles, cg_entities[cg.snap->ps.viewEntity].lerpAngles);
				}
			}
			VectorCopy(player_cent->gent->client->renderInfo.eyePoint, player_cent->gent->client->renderInfo.headPoint);
			if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//not in entity cam
				player_cent->gent->client->renderInfo.headPoint[2] -= 8;
			}
#else
	if (cg.snap->ps.weapon == WP_EMPLACED_GUN &&
		cg.snap->ps.emplacedIndex)
	{
		//constrain the view properly for emplaced guns
		CG_EmplacedView(cg_entities[cg.snap->ps.emplacedIndex].currentState.angles);
	}

	CG_UpdateCameraBlends();

	{
		if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
			&& BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
			//can roll/pitch without restriction
		{
			//use the vehicle's viewangles to render view!
			CG_OffsetFighterView();
		}
		else if (cg.renderingThirdPerson)
		{
			// back away from character
			if (cg_thirdPersonSpecialCam.integer &&
				PM_SaberInSpecial(cg.snap->ps.saberMove))
			{
				//the action cam
				if (!CG_ThirdPersonActionCam())
				{
					//couldn't do it for whatever reason, resort back to third person then
					CG_OffsetThirdPersonView();
				}
			}
			else
			{
				CG_OffsetThirdPersonView();
			}
		}
		else
		{
			// offset for local bobbing and kicks
			CG_OffsetFirstPersonView();
		}
	}
	// the server's weather shakes the view while the player is outside (SP: fx_rain's OUTSIDE_SHAKE, g_main.cpp
	// WE_IsShaking -> CGCam_Shake(0.45, 100) every frame; t1_rail's ride on the train in the storm), every 50 ms as SP
	{
		static int nextOutsideShake = 0;
		if (cgs.serverWeather.outsideShake && (cg.time >= nextOutsideShake || cg.time < nextOutsideShake - 1000)
			&& BG_WeatherPointOutside(cg.predictedPlayerState.origin, cg.predictedPlayerState.clientNum))
		{
			CGCam_Shake(0.45f, 100);
			nextOutsideShake = cg.time + 50;
#endif
		}
	}

	//VectorCopy( cg.refdef.vieworg, cgRefdefVieworg );
	// shake the camera if necessary
	CGCam_UpdateSmooth(cg.refdef.vieworg);
	CGCam_UpdateShake(cg.refdef.vieworg, cg.SHR_refdefViewAngles);

	// see if we are drugged by an interrogator.  We muck with the angles here, just a bit earlier, we mucked with the FOV
	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = (float)(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

		if (CG_SITS_OR_KNEELS(cg.snap->ps.legsAnim))
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_ABSORB)
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	if (cg.stunnedTime > 0 && cg.stunnedTime > cg.time)
	{
		const float perc = (float)(cg.stunnedTime - cg.time) / 2500.0f; // goes for 2.5 seconds

		if (CG_SITS_OR_KNEELS(cg.snap->ps.legsAnim))
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.SHR_forcePowersActive & 1 << FP_ABSORB)
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.SHR_refdefViewAngles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.SHR_refdefViewAngles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	//(2026-12-14) a vehicle: the lean into its bank and the boost's shake (cg_vehCamFx, cg_vehCamRoll, cg_vehCamShake)
	if (cg.renderingThirdPerson)
	{
		CG_VehCamTilt(cg.SHR_refdefViewAngles);
	}

	// position eye relative to origin
	AnglesToAxis(cg.SHR_refdefViewAngles, cg.refdef.viewaxis);

	if (cg.hyperspace)
	{
		cg.refdef.rdflags |= RDF_NOWORLDMODEL | RDF_HYPERSPACE;
	}

	// field of view
	const qboolean in_water = CG_CalcFov();
	CG_KeepPictureOutOfWalls();
	return in_water;
		}

/*
=====================
CG_PowerupTimerSounds
=====================
*/
static void CG_PowerupTimerSounds(void)
{
	// powerup timers going away
#ifdef SP_GAME
	for (const int time : cg.snap->ps.powerups)
	{
		if (time > 0 && time < cg.time)
		{
			// add any special powerup expiration sounds here
			//			switch( i )
			//			{
			//			case PW_WEAPON_OVERCHARGE:
			//				cgi_S_StartSound( NULL, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.overchargeEndSound );
			//				break;
			//			}
		}
	}
}

/*
==============
CG_DrawSkyBoxPortal
==============
*/
extern void cgi_CM_SnapPVS(vec3_t origin, byte * buffer);

static void CG_DrawSkyBoxPortal()
{
	const char* cstr = nullptr;

	cstr = CG_ConfigString(CS_SKYBOXORG);

	if (!cstr || !strlen(cstr))
	{
		// no skybox in this map
		return;
	}

	refdef_t backuprefdef = cg.refdef;

	// 3D skybox parallax (misc_skyportal_orient, see G_AppendSkyboxOrient): " ori x y z scale" at the end
	vec3_t skyOriPos = { 0.0f, 0.0f, 0.0f };
	float skyOriScale = 0.0f;
	const char* skyOri = strstr(cstr, " ori ");
	const qboolean haveSkyOri = (skyOri && sscanf(skyOri + 5, "%f %f %f %f", &skyOriPos[0], &skyOriPos[1],
		&skyOriPos[2], &skyOriScale) == 4 && skyOriScale != 0.0f) ? qtrue : qfalse;

	// asdf
	COM_BeginParseSession();
#else
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		const int t = cg.snap->ps.powerups[i];
		if (t <= cg.time)
		{
			continue;
		}
		if (t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME)
		{
			continue;
		}
		if ((t - cg.time) / POWERUP_BLINK_TIME != (t - cg.oldTime) / POWERUP_BLINK_TIME)
		{
		}
	}
}

/*
==============
CG_DrawSkyBoxPortal
==============
*/
extern qboolean cg_skyOri;
extern vec3_t cg_skyOriPos;
extern float cg_skyOriScale;
extern qboolean cg_noFogOutsidePortal;

static void CG_DrawSkyBoxPortal(const char* cstr)
{
	refdef_t backuprefdef = cg.refdef;

	COM_BeginParseSession("CG_DrawSkyBoxPortal");
#endif
	const char* token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		SHR_CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[0] = atof(token);

	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		SHR_CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[1] = atof(token);

	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		SHR_CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[2] = atof(token);

#ifndef SP_GAME
	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	float fov_x = atoi(token);

	if (!fov_x)
	{
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
			&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
			&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
	}
#endif

	// setup fog the first time, ignore this part of the configstring after that
	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		SHR_CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog state\n");
	}

#ifdef SP_GAME
	if (atoi(token))
	{
		// this camera has fog
		token = COM_ParseExt(&cstr, qfalse);
		if (!VALIDSTRING(token))
		{
			CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[0]\n");
		}

		token = COM_ParseExt(&cstr, qfalse);
		if (!VALIDSTRING(token))
		{
			CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[1]\n");
		}

		token = COM_ParseExt(&cstr, qfalse);
		if (!VALIDSTRING(token))
		{
			CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[2]\n");
		}

		COM_ParseExt(&cstr, qfalse);
		COM_ParseExt(&cstr, qfalse);
	}

	COM_EndParseSession();
	/*
		static float lastfov = cg_zoomFov;	// for transitions back from zoomed in modes
		float fov_x;
		float fov_y;
		float x;
		float f = 0;

		if ( cg.predictedPlayerState.pm_type == PM_INTERMISSION )
		{
			// if in intermission, use a fixed value
			fov_x = (cg.overrides.active&CG_OVERRIDE_FOV) ? cg.overrides.fov : cg_fov.value;
		}
		else
		{
			if (cg.zoomMode)
			{
				fov_x = cg_zoomFov;
			}
			else
			{
				fov_x = (cg.overrides.active&CG_OVERRIDE_FOV) ? cg.overrides.fov : cg_fov.value;
				if ( fov_x < 1 )
				{
					fov_x = 1;
				}
				else if ( fov_x > 160 )
				{
					fov_x = 160;
				}
			}

			// do smooth transitions for zooming
			if (cg.zoomMode)
			{ //zoomed/zooming in
				f = ( cg.time - cg.zoomTime ) / (float)ZOOM_OUT_TIME;
				if ( f > 1.0 ) {
					fov_x = cg_zoomFov;
				} else {
					fov_x = fov_x + f * ( cg_zoomFov - fov_x );
				}
				lastfov = fov_x;
			}
			else
			{ //zooming out
				f = ( cg.time - cg.zoomTime ) / (float)ZOOM_OUT_TIME;
				if ( f > 1.0 ) {
					fov_x = fov_x;
				} else {
					fov_x = cg_zoomFov + f * ( fov_x - cg_zoomFov);
				}
			}
		}

		x = cg.refdef.width / tan( fov_x / 360 * M_PI );
		fov_y = atan2( cg.refdef.height, x );
		fov_y = fov_y * 360 / M_PI;

		cg.refdef.fov_x = fov_x;
		cg.refdef.fov_y = fov_y;
	*/
	//inherit fov and axis from whatever the player is doing (regular, camera overrides or zoomed, whatever)
	if (!cg.hyperspace)
	{
		CG_AddPacketEntities(qtrue); //rww - There was no proper way to put real entities inside the portal view before.
		//This will put specially flagged entities in the render.
		//Add effects flagged to play only in portals
		theFxScheduler.AddScheduledEffects(true);
#else
	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
	}
	else
	{
		float f = 0.0f;
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
			&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
			&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
		if (fov_x < 1)
		{
			fov_x = 1;
		}
		else if (fov_x > 160)
		{
			fov_x = 160;
		}

		if (cg.predictedPlayerState.zoomMode)
		{
			fov_x = zoomFov;
		}

		// do smooth transitions for zooming
		if (cg.predictedPlayerState.zoomMode)
		{
			//zoomed/zooming in
			f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			if (f > 1.0)
			{
				fov_x = zoomFov;
			}
			else
			{
				fov_x = fov_x + f * (zoomFov - fov_x);
			}
		}
		else
		{
			//zooming out
			f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			if (f <= 1.0)
			{
				fov_x = zoomFov + f * (fov_x - zoomFov);
			}

			// sprint camera (2026-11-01, ported from SJE): the sky portal widens with the main view
			fov_x += CG_SprintFovAdd();
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	if (cg_fovAspectAdjust.integer) {
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	// (2026-12-22) as SP: in a cutscene the sky portal has the camera's field of view, the one the refdef has already. With
	// the player's cg_fov the background (cliffs, ships in the windows) did not come closer when the camera zoomed in
	if (!in_camera)
	{
		cg.refdef.fov_x = fov_x;
		cg.refdef.fov_y = fov_y;
#endif
	}

	cg.refdef.rdflags |= RDF_SKYBOXPORTAL; //mark portal scene specialness
	cg.refdef.rdflags |= RDF_DRAWSKYBOX; //drawk portal skies

#ifdef SP_GAME
	if (haveSkyOri)
	{
		// move the portal camera with the player, as MP's cgame does
		vec3_t dif = {};
		VectorSubtract(backuprefdef.vieworg, skyOriPos, dif);
		VectorMA(cg.refdef.vieworg, skyOriScale, dif, cg.refdef.vieworg);
	}

	cgi_CM_SnapPVS(cg.refdef.vieworg, cg.refdef.areamask); //fill in my areamask for this view origin
#else
	cg.refdef.time = cg.time;

	if (!cg.hyperspace)
	{
		//rww - also had to add this to add effects being rendered in portal sky areas properly.
		trap->FX_AddScheduledEffects(qtrue);
	}

	CG_AddPacketEntities(qtrue); //rww - There was no proper way to put real entities inside the portal view before.
	//This will put specially flagged entities in the render.

	if (cg_skyOri)
	{
		//ok, we want to orient the sky refdef vieworg based on the normal vieworg's relation to the ori pos
		vec3_t dif = { 0 };

		VectorSubtract(backuprefdef.vieworg, cg_skyOriPos, dif);
		VectorScale(dif, cg_skyOriScale, dif);
		VectorAdd(cg.refdef.vieworg, dif, cg.refdef.vieworg);
	}

	if (cg_noFogOutsidePortal)
	{
		//make sure no fog flag is stripped first, and make sure it is set on the normal refdef
		cg.refdef.rdflags &= ~RDF_NOFOG;
		backuprefdef.rdflags |= RDF_NOFOG;
	}
#endif
	// draw the skybox
	cgi_R_RenderScene(&cg.refdef);

	cg.refdef = backuprefdef;
	}

#ifdef SP_GAME
//----------------------------
static void CG_RunEmplacedWeapon()
{
	const gentity_t* player = &g_entities[0],
		* gun = player->owner;

	// Override the camera when we are locked onto the gun.
	if (player
		&& gun
		&& !gun->bounceCount //not an eweb
		&& player->s.eFlags & EF_LOCKED_TO_WEAPON)
	{
		// don't let the player try and change this
		cg.renderingThirdPerson = qtrue;

		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
		VectorCopy(gun->pos2, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, -20.0f, gun->pos3, cg.refdef.vieworg);
		if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
		{
			VectorMA(cg.refdef.vieworg, 35.0f, gun->pos4, cg.refdef.vieworg);
		}
	}
}
#else
/*
=====================
CG_AddBufferedSound
=====================
*/
void CG_AddBufferedSound(const sfxHandle_t sfx)
{
	if (!sfx)
		return;
	cg.soundBuffer[cg.soundBufferIn] = sfx;
	cg.soundBufferIn = (cg.soundBufferIn + 1) % MAX_SOUNDBUFFER;
	if (cg.soundBufferIn == cg.soundBufferOut)
	{
		cg.soundBufferOut++;
	}
}

/*
=====================
CG_PlayBufferedSounds
=====================
*/
static void CG_PlayBufferedSounds(void)
{
	if (cg.soundTime < cg.time)
	{
		if (cg.soundBufferOut != cg.soundBufferIn && cg.soundBuffer[cg.soundBufferOut])
		{
			trap->S_StartLocalSound(cg.soundBuffer[cg.soundBufferOut], CHAN_ANNOUNCER);
			cg.soundBuffer[cg.soundBufferOut] = 0;
			cg.soundBufferOut = (cg.soundBufferOut + 1) % MAX_SOUNDBUFFER;
			cg.soundTime = cg.time + 750;
		}
	}
}

static void CG_UpdateSoundTrackers(void)
{
	for (int num = 0; num < ENTITYNUM_NONE; num++)
	{
		centity_t* cent = &cg_entities[num];

		if (cent && cent->currentState.eFlags & EF_SOUNDTRACKER && cent->currentState.number == num)
			//make sure the thing is valid at least.
		{
			//keep sound for this entity updated in accordance with its attached entity at all times
			if (cg.snap && cent->currentState.trickedentindex == cg.snap->ps.clientNum)
			{
				//this is actually the player, so center the sound origin right on top of us
				VectorCopy(cg.refdef.vieworg, cent->lerpOrigin);
				trap->S_UpdateEntityPosition(cent->currentState.number, cent->lerpOrigin);
			}
			else
			{
				trap->S_UpdateEntityPosition(cent->currentState.number,
					cg_entities[cent->currentState.trickedentindex].lerpOrigin);
			}
		}

		if (cent->currentState.number == num)
		{
			//update all looping sounds..
			CG_S_UpdateLoopingSounds(num);
		}
	}
}

//=========================================================================

/*
================================
Screen Effect stuff starts here
================================
*/

cgscreffects_t cgScreenEffects;

static void CG_SE_UpdateMusic(void)
{
	if (cgScreenEffects.music_volume_multiplier < 0.1)
	{
		cgScreenEffects.music_volume_multiplier = 1.0;
		return;
	}

	if (cgScreenEffects.music_volume_time < cg.time)
	{
		if (cgScreenEffects.music_volume_multiplier != 1.0f || cgScreenEffects.music_volume_set)
		{
			char musMultStr[512] = { 0 };

			cgScreenEffects.music_volume_multiplier += 0.1f;
			if (cgScreenEffects.music_volume_multiplier > 1.0f)
			{
				cgScreenEffects.music_volume_multiplier = 1.0f;
			}

			Com_sprintf(musMultStr, sizeof musMultStr, "%f", cgScreenEffects.music_volume_multiplier);
			trap->Cvar_Set("s_musicMult", musMultStr);

			if (cgScreenEffects.music_volume_multiplier == 1.0f)
			{
				cgScreenEffects.music_volume_set = qfalse;
			}
			else
			{
				cgScreenEffects.music_volume_time = cg.time + 200;
			}
		}

		return;
	}

	if (!cgScreenEffects.music_volume_set)
	{
		//if the volume_time is >= cg.time, we should have a volume multiplier set
		char musMultStr[512] = { 0 };

		Com_sprintf(musMultStr, sizeof musMultStr, "%f", cgScreenEffects.music_volume_multiplier);
		trap->Cvar_Set("s_musicMult", musMultStr);
		cgScreenEffects.music_volume_set = qtrue;
	}
}

/*
=================
CG_CalcScreenEffects

Currently just for screen shaking (and music volume management)
=================
*/
static void CG_CalcScreenEffects(void)
{
	CG_SE_UpdateMusic();
}

void CG_DoCameraShake(vec3_t origin, const float intensity, const int radius, const int time)
{
	//FIXME: When exactly is the vieworg calculated in relation to the rest of the frame?s

	vec3_t dir = { 0 };

	VectorSubtract(cg.refdef.vieworg, origin, dir);
	const float dist = VectorNormalize(dir);

	//Use the dir to add kick to the explosion

	if (dist > radius)
		return;

	const float intensityScale = 1 - dist / (float)radius;
	const float realIntensity = intensity * intensityScale;

	CGCam_Shake(realIntensity, time);
}

void CGCam_SetMusicMult(float multiplier, const int duration)
{
	if (multiplier < 0.1f)
	{
		multiplier = 0.1f;
	}

	if (multiplier > 1.0f)
	{
		multiplier = 1.0f;
	}

	cgScreenEffects.music_volume_multiplier = multiplier;
	cgScreenEffects.music_volume_time = cg.time + duration;
	cgScreenEffects.music_volume_set = qfalse;
}

/*
================================
Screen Effect stuff ends here
================================
*/

/*
=================
CG_EmplacedView

Keep view reasonably constrained in relation to gun -rww
=================
*/

void CG_EmplacedView(vec3_t angles)
{
	float yaw = 0.0f;

	int override = BG_EmplacedView(cg.refdef.viewangles, angles, &yaw,
		cg_entities[cg.snap->ps.emplacedIndex].currentState.origin2[0]);

	if (override)
	{
		cg.refdef.viewangles[YAW] = yaw;
		AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);

		if (override == 2)
		{
			trap->SetClientForceAngle(cg.time + 5000, cg.refdef.viewangles);
		}
	}

	//we want to constrain the predicted player state viewangles as well
	override = BG_EmplacedView(cg.predictedPlayerState.viewangles, angles, &yaw,
		cg_entities[cg.snap->ps.emplacedIndex].currentState.origin2[0]);
	if (override)
	{
		cg.predictedPlayerState.viewangles[YAW] = yaw;
	}
}

//specially add cent's for automap
static void CG_AddRefentForAutoMap(const centity_t * cent)
{
	refEntity_t ent = { 0 };
	vec3_t flat = { 0 };

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return;
	}

	memset(&ent, 0, sizeof(refEntity_t));
	ent.reType = RT_MODEL;

	VectorCopy(cent->lerpAngles, flat);
	flat[PITCH] = flat[ROLL] = 0.0f;

	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(flat, ent.angles);
	AnglesToAxis(flat, ent.axis);

	if (cent->ghoul2 &&
		(cent->currentState.eType == ET_PLAYER ||
			cent->currentState.eType == ET_NPC ||
			cent->currentState.modelGhoul2))
	{
		//using a ghoul2 model
		ent.ghoul2 = cent->ghoul2;
		ent.radius = cent->currentState.g2radius;

		if (!ent.radius)
		{
			ent.radius = 64.0f;
		}
	}
	else
	{
		//then assume a standard indexed model
		ent.hModel = cgs.game_models[cent->currentState.modelIndex];
	}

	trap->R_AddRefEntityToScene(&ent);
}

//add all entities that would be on the radar
static void CG_AddRadarAutomapEnts(void)
{
	int i = 0;

	//first add yourself
	CG_AddRefentForAutoMap(&cg_entities[cg.predictedPlayerState.clientNum]);

	while (i < cg.radarEntityCount)
	{
		CG_AddRefentForAutoMap(&cg_entities[cg.radarEntities[i]]);
		i++;
	}
}

/*
================
CG_DrawAutoMap

Draws the automap scene. -rww
================
*/
float cg_autoMapZoom = 512.0f;
float cg_autoMapZoomMainOffset = 0.0f;
vec3_t cg_autoMapAngle = { 90.0f, 0.0f, 0.0f };
autoMapInput_t cg_autoMapInput;
int cg_autoMapInputTime = 0;
#define	SIDEFRAME_WIDTH			16
#define	SIDEFRAME_HEIGHT		32

static void CG_DrawAutoMap(void)
{
	refdef_t refdef = { 0 };
	trace_t tr = { 0 };
	vec3_t fwd = { 0 };
	int vWidth = 0, vHeight = 0;

	if (!r_autoMap.integer)
	{
		//don't do anything then
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		//don't show when dead
		return;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] ==
		TEAM_SPECTATOR)
	{
		//don't show when spec
		return;
	}

	const clientInfo_t* local = &cgs.clientinfo[cg.predictedPlayerState.clientNum];
	if (!local->infoValid)
	{
		//don't show if bad ci
		return;
	}

	if (cgs.gametype < GT_TEAM)
	{
		//don't show in non-team gametypes
		return;
	}

	if (cg_autoMapInputTime >= cg.time)
	{
		if (cg_autoMapInput.up)
		{
			cg_autoMapZoom -= cg_autoMapInput.up;
			if (cg_autoMapZoom < cg_autoMapZoomMainOffset + 64.0f)
			{
				cg_autoMapZoom = cg_autoMapZoomMainOffset + 64.0f;
			}
		}

		if (cg_autoMapInput.down)
		{
			cg_autoMapZoom += cg_autoMapInput.down;
			if (cg_autoMapZoom > cg_autoMapZoomMainOffset + 4096.0f)
			{
				cg_autoMapZoom = cg_autoMapZoomMainOffset + 4096.0f;
			}
		}

		if (cg_autoMapInput.yaw)
		{
			cg_autoMapAngle[YAW] += cg_autoMapInput.yaw;
		}

		if (cg_autoMapInput.pitch)
		{
			cg_autoMapAngle[PITCH] += cg_autoMapInput.pitch;
		}

		if (cg_autoMapInput.goToDefaults)
		{
			cg_autoMapZoom = 512.0f;
			VectorSet(cg_autoMapAngle, 90.0f, 0.0f, 0.0f);
		}
	}

	memset(&refdef, 0, sizeof refdef);

	refdef.rdflags = RDF_NOWORLDMODEL | RDF_AUTOMAP;

	VectorCopy(cg.predictedPlayerState.origin, refdef.vieworg);
	VectorCopy(cg_autoMapAngle, refdef.viewangles);

	//scale out in the direction of the view angles base on the zoom factor
	AngleVectors(refdef.viewangles, fwd, 0, 0);
	VectorMA(refdef.vieworg, -cg_autoMapZoom, fwd, refdef.vieworg);

	AnglesToAxis(refdef.viewangles, refdef.viewaxis);

	refdef.fov_x = 50;
	refdef.fov_y = 50;

	//guess this doesn't need to be done every frame, but eh
	trap->R_GetRealRes(&vWidth, &vHeight);

	//set scaling values so that the 640x480 will result at 1.0/1.0
	const float hScale = vWidth / 640.0f;
	const float vScale = vHeight / 480.0f;

	const float x = r_autoMapX.value;
	const float y = r_autoMapY.value;
	const float w = r_autoMapW.value;
	const float h = r_autoMapH.value;

	refdef.x = x * hScale;
	refdef.y = y * vScale;
	refdef.width = w * hScale;
	refdef.height = h * vScale;

	CG_DrawPic(x - SIDEFRAME_WIDTH, y, SIDEFRAME_WIDTH, h, cgs.media.wireframeAutomapFrame_left);
	CG_DrawPic(x + w, y, SIDEFRAME_WIDTH, h, cgs.media.wireframeAutomapFrame_right);
	CG_DrawPic(x - SIDEFRAME_WIDTH, y - SIDEFRAME_HEIGHT, w + SIDEFRAME_WIDTH * 2, SIDEFRAME_HEIGHT,
		cgs.media.wireframeAutomapFrame_top);
	CG_DrawPic(x - SIDEFRAME_WIDTH, y + h, w + SIDEFRAME_WIDTH * 2, SIDEFRAME_HEIGHT,
		cgs.media.wireframeAutomapFrame_bottom);

	refdef.time = cg.time;

	trap->R_ClearScene();
	CG_AddRadarAutomapEnts();

	if (cg.predictedPlayerState.m_iVehicleNum &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].currentState.eType == ET_NPC &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].currentState.NPC_class == CLASS_VEHICLE &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
	{
		//constantly adjust to current height
		trap->R_AutomapElevationAdjustment(cg.predictedPlayerState.origin[2]);
	}
	else
	{
		vec3_t player_maxs = { 0 };
		vec3_t player_mins = { 0 };
		//Trace down and set the ground elevation as the main automap elevation point
		VectorSet(player_mins, -15, -15, DEFAULT_MINS_2);
		VectorSet(player_maxs, 15, 15, DEFAULT_MAXS_2);

		VectorCopy(cg.predictedPlayerState.origin, fwd);
		fwd[2] -= 4096.0f;
		CG_Trace(&tr, cg.predictedPlayerState.origin, player_mins, player_maxs, fwd, cg.predictedPlayerState.clientNum,
			MASK_SOLID);

		if (!tr.startsolid && !tr.allsolid)
		{
			trap->R_AutomapElevationAdjustment(tr.endpos[2]);
		}
	}
	trap->R_RenderScene(&refdef);
}

//=========================================================================

/*
**  Frustum code
*/

// some culling bits
typedef struct plane_s
{
	vec3_t normal;
	float dist;
} plane_t;

static plane_t frustum[4];

//
//	CG_SetupFrustum
//
static void CG_SetupFrustum(void)
{
	float ang = cg.refdef.fov_x / 180 * M_PI * 0.5f;
	float xs = sin(ang);
	float xc = cos(ang);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[0].normal);
	VectorMA(frustum[0].normal, xc, cg.refdef.viewaxis[1], frustum[0].normal);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[1].normal);
	VectorMA(frustum[1].normal, -xc, cg.refdef.viewaxis[1], frustum[1].normal);

	ang = cg.refdef.fov_y / 180 * M_PI * 0.5f;
	xs = sin(ang);
	xc = cos(ang);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[2].normal);
	VectorMA(frustum[2].normal, xc, cg.refdef.viewaxis[2], frustum[2].normal);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[3].normal);
	VectorMA(frustum[3].normal, -xc, cg.refdef.viewaxis[2], frustum[3].normal);

	for (int i = 0; i < 4; i++)
	{
		frustum[i].dist = DotProduct(cg.refdef.vieworg, frustum[i].normal);
	}
}

qboolean CG_CullPointAndRadius(const vec3_t pt, const float radius)
{
	// check against frustum planes
	for (int i = 0; i < 4; i++)
	{
		const plane_t* frust = &frustum[i];

		if (DotProduct(pt, frust->normal) - frust->dist < -radius)
		{
			return qtrue;
		}
	}

	return qfalse;
}
#endif

//=========================================================================
#ifdef SP_GAME
static qboolean Holding_Gun_And_Walking(const gentity_t * self)
{
#else
static qboolean Holding_Gun_And_Walking(void)
{
#endif
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

#ifdef SP_GAME
	if (holding_walking_button)
	{
		switch (self->client->ps.weapon)
		{
#else
	const centity_t* self = &cg_entities[cg.snap->ps.clientNum];

	if (holding_walking_button)
	{
		switch (self->currentState.weapon)
		{
#endif
		case WP_MELEE:
		case WP_STUN_BATON:
#ifdef SP_GAME
		case WP_BLASTER_PISTOL:
#else
		case WP_BRYAR_PISTOL:
#endif
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
#ifdef SP_GAME
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
		case WP_BRYAR_PISTOL:
		case WP_EMPLACED_GUN:
		case WP_DROIDEKA:
		case WP_SBD_BLASTER:
		case WP_WRIST_BLASTER:
		case WP_DUAL_PISTOL:
		case WP_DUAL_CLONEPISTOL:
		case WP_BOT_LASER:
		case WP_TURRET:
		case WP_TIE_FIGHTER:
		case WP_RAPID_FIRE_CONC:
		case WP_JAWA:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_SCEPTER:
		case WP_NOGHRI_STICK:
#endif
		case WP_BATTLEDROID:
		case WP_THEFIRSTORDER:
		case WP_CLONECARBINE:
		case WP_REBELBLASTER:
		case WP_CLONERIFLE:
		case WP_CLONECOMMANDO:
		case WP_Z6_ROTARY_CANNON:
#ifndef SP_GAME
		case WP_NOGHRI_STICK:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_WRIST_BLASTER: // (SP's list, 2026-12-15)
#endif
		case WP_REBELRIFLE:
		case WP_REY:
		case WP_JANGO:
		case WP_BOBA:
		case WP_CLONEPISTOL:

#ifndef SP_GAME
		case WP_BRYAR_OLD:
		case WP_EMPLACED_GUN:
		case WP_TURRET:
#endif

			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
	}

	return qfalse;
		}

#ifdef SP_GAME
static qboolean Holding_Gun_And_Walking_And_Blocking(const gentity_t * self)
{
#else
static qboolean Holding_Gun_And_Walking_And_Blocking(void)
{
#endif
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;
	const qboolean holding_block_button = (cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) ? qtrue : qfalse;
#ifndef SP_GAME
	const centity_t* self = &cg_entities[cg.snap->ps.clientNum];
#endif

	if (holding_block_button && holding_walking_button)
	{
#ifdef SP_GAME
		switch (self->client->ps.weapon)
		{
#else
		switch (self->currentState.weapon)
		{
#endif
		case WP_MELEE:
		case WP_STUN_BATON:
#ifdef SP_GAME
		case WP_BLASTER_PISTOL:
#else
		case WP_BRYAR_PISTOL:
#endif
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
#ifdef SP_GAME
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
		case WP_BRYAR_PISTOL:
		case WP_EMPLACED_GUN:
		case WP_DROIDEKA:
		case WP_SBD_BLASTER:
		case WP_WRIST_BLASTER:
		case WP_DUAL_PISTOL:
		case WP_DUAL_CLONEPISTOL:
		case WP_BOT_LASER:
		case WP_TURRET:
		case WP_TIE_FIGHTER:
		case WP_RAPID_FIRE_CONC:
		case WP_JAWA:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_SCEPTER:
		case WP_NOGHRI_STICK:
#endif
		case WP_BATTLEDROID:
		case WP_THEFIRSTORDER:
		case WP_CLONECARBINE:
		case WP_REBELBLASTER:
		case WP_CLONERIFLE:
		case WP_CLONECOMMANDO:
		case WP_Z6_ROTARY_CANNON:
#ifndef SP_GAME
		case WP_NOGHRI_STICK:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_WRIST_BLASTER: // (SP's list, 2026-12-15)
#endif
		case WP_REBELRIFLE:
		case WP_REY:
		case WP_JANGO:
		case WP_BOBA:
		case WP_CLONEPISTOL:
#ifndef SP_GAME
		case WP_BRYAR_OLD:
		case WP_EMPLACED_GUN:
		case WP_TURRET:
#endif
			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
		}

	return qfalse;
	}

#ifdef SP_GAME
static qboolean Holding_Saber_And_Its_Turned_Off(const gentity_t * self)
{
#else
static qboolean Holding_Saber_And_Its_Turned_Off(void)
{
#endif
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
#ifdef SP_GAME
		if ((cg.snap->ps.weapon == WP_SABER) && (!cg.snap->ps.SaberActive()))
		{
#else
		if ((cg.snap->ps.weapon == WP_SABER) && (cg.snap->ps.saberHolstered)) // saber is off
		{
#endif
			return qtrue;
		}
		}

	return qfalse;
	}

#ifdef SP_GAME
static qboolean Holding_Saber_And_Its_Turned_On(const gentity_t * self)
{
#else
static qboolean Holding_Saber_And_Its_Turned_On(void)
{
#endif
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
#ifdef SP_GAME
		if ((cg.snap->ps.weapon == WP_SABER) && (cg.snap->ps.SaberActive()))
		{
#else
		if ((cg.snap->ps.weapon == WP_SABER) && (!cg.snap->ps.saberHolstered)) // saber is active
		{
#endif
			return qtrue;
		}
		}

	return qfalse;
	}

#ifdef SP_GAME
/*
=================
CG_VehicleStickLook

How fast a stick turns the view in a vehicle, as a fraction of its speed on foot (cg_vehicleStickPitch/Yaw).
A stick is bound to the look keys, so it is either at rest or turning at full speed. To make small corrections
possible, a turn starts at a part of its speed and comes up to all of it over cg_vehicleStickEaseIn milliseconds.
=================
*/
constexpr auto STICK_EASE_START = 0.35f; // the part of its speed a turn starts at;
constexpr auto STICK_TURN_GAP = 120; // msec without turning after which the next turn is a new one;

static void CG_VehicleStickLook(float* pitch_scale, float* yaw_scale)
{
	static int last_angle[2] = { 0, 0 };
	static int turn_start[2] = { 0, 0 };
	static int turn_time[2] = { 0, 0 };
	const float full_speed[2] = { cg_vehicleStickPitch.value, cg_vehicleStickYaw.value };
	float* const scale[2] = { pitch_scale, yaw_scale };
	usercmd_t cmd = {};

	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), &cmd);

	for (int axis = PITCH; axis <= YAW; axis++)
	{
		float frac = 1.0f;

		if (cg.time < turn_time[axis])
		{
			//a new level, a loaded game: time started again
			turn_time[axis] = turn_start[axis] = 0;
		}
		if (cmd.angles[axis] != last_angle[axis])
		{
			//turning
			if (cg.time - turn_time[axis] > STICK_TURN_GAP)
			{
				turn_start[axis] = cg.time;
			}
			turn_time[axis] = cg.time;
			last_angle[axis] = cmd.angles[axis];
		}

		if (cg_vehicleStickEaseIn.value > 0.0f)
		{
			if (cg.time - turn_time[axis] > STICK_TURN_GAP)
			{
				frac = STICK_EASE_START;
			}
			else
			{
				float eased = static_cast<float>(cg.time - turn_start[axis]) / cg_vehicleStickEaseIn.value;
				if (eased > 1.0f)
				{
					eased = 1.0f;
				}
				frac = STICK_EASE_START + (1.0f - STICK_EASE_START) * eased;
			}
		}

		*scale[axis] = Com_Clamp(0.02f, 2.0f, full_speed[axis]) * frac;
	}
}

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/
extern void CG_BuildSolidList();
extern void CG_ClearHealthBarEnts();
extern void CG_ClearBlockPointBarEnts();
extern void CG_ClearFatiguePointBarEnts();
#endif

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/
static qboolean cg_rangedFogging = qfalse; //so we know if we should go back to normal fog
#ifdef SP_GAME
void CG_DrawActiveFrame(const int server_time, const stereoFrame_t stereo_view)
{
	PROFILE_ZONE("cgame DrawActiveFrame");
	// Tracks whether the view is considered "in water" for audio and fog.
	qboolean inwater = qfalse;

	// Update global client time for this frame.
	cg.time = server_time;

	// Update configuration variables.
	CG_UpdateCvars();

	// If we are only updating the screen as a loading pacifier,
	// don't even try to read snapshots.
	if (cg.infoScreenText[0] != '\0')
	{
		CG_DrawInformation();
		return;
	}

	// Clear any per‑frame HUD entity lists.
	CG_ClearHealthBarEnts();
	CG_ClearBlockPointBarEnts();
	CG_ClearFatiguePointBarEnts();

	// Update light styles (flickers, pulses, etc.).
	CG_RunLightStyles();

	// Any looped sounds will be respecified as entities are added to the render list.
	cgi_S_ClearLoopingSounds();

	// Clear all the render lists.
	cgi_R_ClearScene();

	// Build the list of solid entities for collision/visibility.
	CG_BuildSolidList();

	// Set up cg.snap and possibly cg.nextSnap.
	CG_ProcessSnapshots();

	// If we haven't received any snapshots yet, all we can draw is the information screen.
	if (cg.snap == NULL)
	{
		return;
	}

	// Make sure the lagometerSample and frame timing isn't done twice when in stereo.
	if (stereo_view != STEREO_RIGHT)
	{
		cg.frametime = cg.time - cg.oldTime;
		cg.oldTime = cg.time;
		CG_ClothWindZones();	// SJE cg_clothFans: the map's pushers blow mesh cloth (sent to the renderer when they change)
	}

	// Make sure the FX helper has the updated time.
	theFxHelper.AdjustTime(cg.frametime);

	// -------------------------------------------------------------------------
	// Force speed / matrix‑mode handling and mouse sensitivity scaling.
	// -------------------------------------------------------------------------

	// Default to no active force powers if the centity_t->gent or client is missing.
	int fp_active = 0;
	if (cg_entities[0].gent != NULL && cg_entities[0].gent->client != NULL)
	{
		fp_active = cg_entities[0].gent->client->ps.forcePowersActive;
	}

	// Matrix mode is active if either FP_SPEED or FP_RAGE is active.
	const qboolean matrix_mode =
		(fp_active & ((1 << FP_SPEED) | (1 << FP_RAGE))) ? qtrue : qfalse;

	// Base mouse speed scaling: FOV‑based, optionally slowed by matrix mode.
	float speed = cg.refdef.fov_y / 75.0f *
		(matrix_mode == qtrue ? 1.0f : cg_timescale.value);

	// Track transitions into force speed to trigger a camera smoothing effect.
	static qboolean was_force_speed = qfalse;
	const qboolean is_force_speed =
		(fp_active & (1 << FP_SPEED)) ? qtrue : qfalse;

	if (is_force_speed == qtrue && was_force_speed == qfalse)
	{
		// Entering force speed: smooth the camera.
		CGCam_Smooth(0.75f, 5000);
	}
	was_force_speed = is_force_speed;

	// Optional per‑vehicle mouse sensitivity overrides.
	float mPitchOverride = 0.0f;
	float mYawOverride = 0.0f;
	float keyPitchScale = 0.0f; // the look keys, which a stick is bound to (0 = five times the mouse override)
	float keyYawScale = 0.0f;

	if (cg.snap->ps.clientNum == 0 && cg_scaleVehicleSensitivity.integer != 0)
	{
		// If the player is locked to a weapon, slow mouse movement.
		if (cg_entities[0].gent != NULL &&
			(cg_entities[0].gent->s.eFlags & EF_LOCKED_TO_WEAPON))
		{
			speed *= 0.25f;
		}

		const Vehicle_t* p_veh = NULL;

		// Mouse turns slower when riding a vehicle.
		if (g_entities[0].client != NULL)
		{
			p_veh = G_IsRidingVehicle(&g_entities[0]);
		}

		// (2026-10-13) responsive fighter flight (g_fighterArcade): the aim moves at the normal mouse / look speed and the
		// ship follows it at its own turn rate (FighterNPC.cpp), as MP; the slowed-down mouse was the lag here
		const auto fighterArcade = static_cast<qboolean>(p_veh != NULL && p_veh->m_pVehicleInfo != NULL
			&& p_veh->m_pVehicleInfo->type == VH_FIGHTER && g_fighterArcade && g_fighterArcade->integer);
		// (2026-12-12) modern handling (g_vehicleModernControls) of swoops, walkers, animals: the same - the view moves at
		// the normal mouse speed and the vehicle turns toward it (SpeederNPC.cpp, WalkerNPC.cpp, AnimalNPC.cpp); the
		// .veh mouseYaw ran the mouse at 17 % (swoop 0.0038), 14 % (AT-ST 0.003), 27 % (tauntaun 0.006)
		const auto speederModern = static_cast<qboolean>(p_veh != NULL && CG_SpeederModernRide() == p_veh);

		if (p_veh != NULL && p_veh->m_pVehicleInfo != NULL && !fighterArcade && !speederModern)
		{
			float speed_frac = speed / (p_veh->m_pVehicleInfo->speedMax * 0.75f);

			if (speed_frac < 0.25f)
			{
				speed_frac = 0.25f;
			}
			else if (speed_frac > 1.0f)
			{
				speed_frac = 1.0f;
			}

			// Pitch override.
			if (p_veh->m_pVehicleInfo->mousePitch != 0.0f)
			{
				if (in_joystick->integer == 0)
				{
					if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
					{
						mPitchOverride = p_veh->m_pVehicleInfo->mousePitch * speed_frac;
					}
					else
					{
						mPitchOverride = p_veh->m_pVehicleInfo->mousePitch;
					}
				}
				else
				{
					mPitchOverride = 0.08f;
				}
			}

			// Yaw override.
			if (p_veh->m_pVehicleInfo->mouseYaw != 0.0f)
			{
				if (in_joystick->integer == 0)
				{
					if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
					{
						mYawOverride = p_veh->m_pVehicleInfo->mouseYaw * speed_frac;
					}
					else
					{
						mYawOverride = p_veh->m_pVehicleInfo->mouseYaw;
					}
				}
				else
				{
					mYawOverride = 0.08f;
				}
			}
		}
	}

	// In a vehicle the stick has a speed of its own: the mouse overrides above are not made for it.
	const float vehicle_pitch_override = mPitchOverride;
	const float vehicle_yaw_override = mYawOverride;
	const auto vehicle_look = static_cast<qboolean>(mPitchOverride != 0.0f || mYawOverride != 0.0f);

	// ---------------------------------------------------------
	// Precision mode for joystick: slow aim when WALK held
	// ---------------------------------------------------------

	if (cg.snap->ps.clientNum == 0 && (in_joystick->integer && cg_scaleJoystickSensitivity.integer))
	{
		if (Holding_Gun_And_Walking(&g_entities[0]))
		{
			mPitchOverride = 0.05f; //slow down the pitch
			mYawOverride = 0.05f; //slow down the yaw
		}
		if (Holding_Gun_And_Walking_And_Blocking(&g_entities[0]))
		{
			mPitchOverride = 0.025f; //slow down the pitch for aiming guns
			mYawOverride = 0.025f; //slow down the yaw  for aiming guns
		}
		if (Holding_Saber_And_Its_Turned_On(&g_entities[0]))
		{
			mPitchOverride = 0.10f; // faster up and downpitch for saber combat
			mYawOverride = 0.10f; // faster side to side yaw for saber dueling
		}
		if (Holding_Saber_And_Its_Turned_Off(&g_entities[0]))
		{
			mPitchOverride = 0.10f; //slow down the pitch
			mYawOverride = 0.10f; //slow down the yaw
		}
	}

	if (vehicle_look && in_joystick->integer
		&& mPitchOverride == vehicle_pitch_override && mYawOverride == vehicle_yaw_override) // no precision mode
	{
		CG_VehicleStickLook(&keyPitchScale, &keyYawScale);
		if (!mPitchOverride)
		{
			keyPitchScale = 0.0f;
		}
		if (!mYawOverride)
		{
			keyYawScale = 0.0f;
		}
	}

	// (2026-10-13) tell the client when the player pilots a fighter: there a controller flies it (cl_fighterPad)
	{
		static int lastFighterPilot = -1;
		const Vehicle_t* pilotVeh = g_entities[0].client != NULL ? G_IsRidingVehicle(&g_entities[0]) : NULL;
		const int fighterPilot = pilotVeh != NULL && pilotVeh->m_pVehicleInfo != NULL
			&& pilotVeh->m_pVehicleInfo->type == VH_FIGHTER && pilotVeh->m_pPilot == &g_entities[0] ? 1 : 0;
#else
float cg_linearFogOverride = 0.0f; //designer-specified override for linear fogging style

extern qboolean cgQueueLoad;
extern void CG_ActualLoadDeferredPlayers(void);
extern void CG_AutoLoadDeferredPlayers(void);

static int cg_siegeClassIndex = -2;
extern int CinematicNum;
extern int CinematicStart;
extern qboolean cg_joinMenu;
extern qhandle_t CinematicCrawlShader;
extern float CinematicCrawlTime;
extern int CinematicCrawlLast;
extern sfxHandle_t CinematicCrawlTheme;

/*
The opening text crawl (2026-12-20, Jace). In SP the video "video/jk0101_sw.roq" (kejim_post, yavin1) holds its last
picture, the stars, while the client draws the crawl over it and plays the theme (code/client/cl_cin.cpp: PlayCinematic,
CIN_AddTextCrawl). MP played the video only: the logo, then stars, over after 17 seconds. Here it is SP's crawl with
SP's numbers: it starts TC_DELAY after the video and all of it ends at TC_STOPTIME, fading over its last 2.5 seconds.
Its clock is real time at the game's time scale, as the video's own (cl_cin.cpp). Any key skips it as any video.
*/
#define TC_PLANE_WIDTH	250
#define TC_PLANE_NEAR	90
#define TC_PLANE_FAR	715
#define TC_PLANE_TOP	0
#define TC_PLANE_BOTTOM	1100
#define TC_DELAY		9000
#define TC_STOPTIME		81000

static void CG_CinematicTextCrawl(const float ms)
{
	refdef_t refdef;
	polyVert_t verts[4];
	const float st_offset = (ms - TC_DELAY) * 0.000015f - 1.0f;
	float fade_down = 1.0f;

	memset(&refdef, 0, sizeof refdef);
	memset(verts, 0, sizeof verts);

	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	refdef.fov_x = 130;
	refdef.fov_y = 130;
	refdef.x = 0;
	refdef.y = -50;
	refdef.width = cgs.glconfig.vidWidth;
	refdef.height = cgs.glconfig.vidHeight * 2; // deliberately extend off the bottom of the screen
	refdef.time = 0;

	if (ms >= TC_STOPTIME - 2500)
	{
		fade_down = Com_Clamp(0.0f, 1.0f, (TC_STOPTIME - ms) / 2480.0f);
	}
	for (int i = 0; i < 4; i++)
	{
		const float colour = i >= 2 ? fade_down * 0.1f : fade_down; // (the far edge is dark: the text fades into the distance)

		verts[i].modulate[0] = (byte)(255 * colour); // gold
		verts[i].modulate[1] = (byte)(235 * colour);
		verts[i].modulate[2] = (byte)(127 * colour);
		verts[i].modulate[3] = (byte)(255 * fade_down);
	}

	VectorSet(verts[0].xyz, TC_PLANE_NEAR, -TC_PLANE_WIDTH, TC_PLANE_TOP);
	verts[0].st[0] = 1;
	verts[0].st[1] = 1 + st_offset;

	VectorSet(verts[1].xyz, TC_PLANE_NEAR, TC_PLANE_WIDTH, TC_PLANE_TOP);
	verts[1].st[0] = 0;
	verts[1].st[1] = 1 + st_offset;

	VectorSet(verts[2].xyz, TC_PLANE_FAR, TC_PLANE_WIDTH, TC_PLANE_BOTTOM);
	verts[2].st[0] = 0;
	verts[2].st[1] = 0 + st_offset;

	VectorSet(verts[3].xyz, TC_PLANE_FAR, -TC_PLANE_WIDTH, TC_PLANE_BOTTOM);
	verts[3].st[0] = 1;
	verts[3].st[1] = 0 + st_offset;

	trap->R_ClearScene();
	trap->R_AddPolysToScene(CinematicCrawlShader, 4, verts, 1);
	trap->R_RenderScene(&refdef);
}

// the video with the crawl is over or was skipped: the theme stops and the map's own music starts again
void CG_CinematicCrawlEnd(void)
{
	if (!CinematicCrawlShader)
	{
		return;
	}
	CinematicCrawlShader = 0;
	if (!CinematicCrawlTheme)
	{
		trap->S_MuteSound(cg.clientNum, CHAN_MUSIC); // (the theme is playing)
	}
	CinematicCrawlTheme = 0;
	CG_StartMusic(qtrue);
}

void CG_ClearHeadBarEnts(void);

extern float BG_VehicleModernTurnRate(const Vehicle_t * p_veh, float speed);

// (2026-12-21) g_aimConverge: the server rebuilds my camera to aim my guns at the middle of my screen (g_weapon.c
// G_PlayerAimRay). It gets my view with a gun in hand (third or first person: with a saber or the fists it is always
// third, and zoomed always first, which the server knows) and my camera settings through the userinfo (cg_camView),
// sent only when they change: the view is taken only while a gun is in my hand (the saber in between changes nothing).
static void CG_UpdateCamView(void)
{
	static int gun_view = -1;
	const playerState_t* ps = &cg.predictedPlayerState;
	char info[128];

	if (cg.demoPlayback || !cg.snap)
	{
		return;
	}
	if (BG_PlayerAimsGun(ps->weapon) && !ps->zoomMode && !ps->m_iVehicleNum && !ps->emplacedIndex
		&& ps->stats[STAT_HEALTH] > 0 && ps->persistant[PERS_TEAM] != TEAM_SPECTATOR && ps->pm_type != PM_SPECTATOR
		&& !(cg.snap->ps.pm_flags & PMF_FOLLOW) && !in_camera && !CG_ViewEntityNum())
	{
		gun_view = cg.renderingThirdPerson ? 1 : 0;
	}
	else if (gun_view < 0)
	{
		gun_view = cg_thirdPerson.integer ? 1 : 0;
	}
	Com_sprintf(info, sizeof info, "%i %g %g %g %g %g %g %g %i", gun_view, cg_thirdPersonRange.value,
		cg_thirdPersonVertOffset.value, cg_thirdPersonHorzOffset.value, cg_thirdPersonAngle.value,
		cg_thirdPersonPitchOffset.value, cg_aimCamHorzOffset.value, cg_aimShoulder.value,
		g_AimingCinematicCamera.integer ? 1 : 0);
	if (strcmp(info, cg_camView.string))
	{
		trap->Cvar_Set("cg_camView", info);
		trap->Cvar_Update(&cg_camView);
	}
}

void CG_DrawActiveFrame(const int server_time, const stereoFrame_t stereo_view, const qboolean demoPlayback)
{
	const char* cstr = NULL;
	float speed_frac = cg.zoomSensitivity;

	// the weapon wheel (ui) greys out the weapons the player doesn't have: his weapon bits, when they change
	if (cg.snap)
	{
		static int wheelWeapons = -1;
		static int wheelWeapons2 = -1; // weapons 32-63 (STAT_WEAPONS2)
		if (wheelWeapons != cg.snap->ps.stats[STAT_WEAPONS] || wheelWeapons2 != cg.snap->ps.stats[STAT_WEAPONS2])
		{
			wheelWeapons = cg.snap->ps.stats[STAT_WEAPONS];
			wheelWeapons2 = cg.snap->ps.stats[STAT_WEAPONS2];
			trap->Cvar_Set("ui_wheelweapons", va("%i", wheelWeapons));
			trap->Cvar_Set("ui_wheelweapons2", va("%i", wheelWeapons2));
		}
	}
	static centity_t* veh = NULL;
	qboolean inwater = qfalse;
	float mYawOverride = 0.0f;
	float mPitchOverride = 0.0f;

	if (cgQueueLoad)
	{
		//do this before you start messing around with adding ghoul2 ref ents and crap
		CG_ActualLoadDeferredPlayers();
		cgQueueLoad = qfalse;
	}
	else
	{
		CG_AutoLoadDeferredPlayers();
	}

	cg.time = server_time;
	cg.demoPlayback = demoPlayback;

	CG_ClearHeadBarEnts(); // the bars over the heads: CG_Player adds this frame's (cg_draw.c)

	if (cg_joinMenu && !(trap->Key_GetCatcher() & KEYCATCH_UI))
	{
		cg_joinMenu = qfalse;
	}
	if (cg.snap && !cg_joinMenu && ui_myteam.integer != cg.snap->ps.persistant[PERS_TEAM])
	{
		trap->Cvar_Set("ui_myteam", va("%i", cg.snap->ps.persistant[PERS_TEAM]));
	}
	if (cgs.gametype == GT_SIEGE &&
		cg.snap &&
		cg_siegeClassIndex != cgs.clientinfo[cg.snap->ps.clientNum].siegeIndex)
	{
		cg_siegeClassIndex = cgs.clientinfo[cg.snap->ps.clientNum].siegeIndex;
		if (cg_siegeClassIndex == -1)
		{
			trap->Cvar_Set("ui_mySiegeClass", "<none>");
		}
		else
		{
			trap->Cvar_Set("ui_mySiegeClass", bgSiegeClasses[cg_siegeClassIndex].name);
		}
	}

	// update cvars
	CG_UpdateCvars();

	// if we are only updating the screen as a loading
	// pacifier, don't even try to read snapshots
	if (cg.infoScreenText[0] != 0)
	{
		CG_DrawInformation();
		return;
	}

	trap->FX_AdjustTime(cg.time);

	CG_RunLightStyles();

	// any looped sounds will be respecified as entities
	// are added to the render list
	cgi_S_ClearLoopingSounds();

	// clear all the render lists
	cgi_R_ClearScene();

	// set up cg.snap and possibly cg.nextSnap
	CG_ProcessSnapshots();

	trap->ROFF_UpdateEntities();

	// if we haven't received any snapshots yet, all
	// we can draw is the information screen
	if (!cg.snap || cg.snap->snapFlags & SNAPFLAG_NOT_ACTIVE)
	{
		CG_DrawInformation();
		return;
	}

	void CG_BryarFrame(void); // cg_weapons.c
	CG_BryarFrame(); // Kyle Katarn's gun is the bryar: its icons and first person model

	// the MD wheel (cg_weapons.c): its pointer from this frame's turn, its buttons; while it is open the turn is slow
	// and the moves carry its state (the weapon byte's top bits)
	CG_MDWheel_Frame();

	// (2026-12-21) the direct force binds' selection (cg_consolecmds.c): every frame, before it goes into the usercmd. It
	// ran only from CG_DrawForceSelect, which the MD HUDs (g_SerenityJediEngineHudMode 2 / 3, 3 the default) never draw:
	// the old selection never came back, and the plain Use Force key did the bound power from then on
	CG_ForceBind_Frame();

	// let the client system know what our weapon and zoom settings are
	if (cg.snap && cg.snap->ps.saberLockTime > cg.time)
	{
		speed_frac = 0.01f;
	}
	else if (cg.predictedPlayerState.weapon == WP_EMPLACED_GUN)
	{
		//lower sens for emplaced guns and vehicles
		speed_frac = 0.2f;
	}
	{
		if (cg.predictedPlayerState.m_iVehicleNum)
		{
			veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		}
		if (veh &&
			veh->currentState.eType == ET_NPC &&
			veh->currentState.NPC_class == CLASS_VEHICLE &&
			veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
			bg_fighterAltControl.integer)
		{
			if (in_joystick.integer)
			{
				mPitchOverride = 0.08f;
				mYawOverride = 0.08f;
			}
			trap->SetUserCmdValue(cg.weaponSelect | CG_MDWheel_CmdFlags(), speed_frac * CG_MDWheel_SensitivityScale(), mPitchOverride, mYawOverride, 0.0f, cg.forceSelect, cg.itemSelect, qtrue);
			veh = NULL;
			//this is done because I don't want an extra assign each frame because I am so perfect and super efficient.
		}
		else
		{
			// ---------------------------------------------------------
			// Precision mode for joystick: slow aim when WALK held
			//
			if ((in_joystick.integer && cg_scaleJoystickSensitivity.integer))
			{ // scale sensitivity based on joystick settings
				if (Holding_Gun_And_Walking())
				{
					mPitchOverride = 0.05f; //slow down the pitch
					mYawOverride = 0.05f; //slow down the yaw
				}
				if (Holding_Gun_And_Walking_And_Blocking())
				{
					mPitchOverride = 0.022f; //slow down the pitch for aiming guns
					mYawOverride = 0.022f; //slow down the yaw  for aiming guns
				}
				if (Holding_Saber_And_Its_Turned_On())
				{
					mPitchOverride = 0.07f; // faster up and downpitch for saber combat
					mYawOverride = 0.07f; // faster side to side yaw for saber dueling
				}
				if (Holding_Saber_And_Its_Turned_Off())
				{
					mPitchOverride = 0.07f; //slow down the pitch
					mYawOverride = 0.07f; //slow down the yaw
				}
			}

			trap->SetUserCmdValue(cg.weaponSelect | CG_MDWheel_CmdFlags(), speed_frac * CG_MDWheel_SensitivityScale(), mPitchOverride, mYawOverride, 0.0f, cg.forceSelect, cg.itemSelect, qfalse);
		}
	}

	// (2026-10-13) tell the client when the player pilots a fighter: there a controller flies it (cl_fighterPad)
	{
		static int lastFighterPilot = -1;
		const centity_t* pilotVeh = cg.predictedPlayerState.m_iVehicleNum
			? &cg_entities[cg.predictedPlayerState.m_iVehicleNum] : NULL;
		const int fighterPilot = pilotVeh && pilotVeh->m_pVehicle && pilotVeh->m_pVehicle->m_pVehicleInfo
			&& pilotVeh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER
			&& !cg.predictedPlayerState.generic1 ? 1 : 0;
#endif

		if (fighterPilot != lastFighterPilot)
		{
			cgi_Cvar_Set("cl_fighterPilot", fighterPilot ? "1" : "0");
			lastFighterPilot = fighterPilot;
		}

#ifdef SP_GAME
		// (2026-12-12) g_vehicleModernControls: tell the client the turn rate of the modern vehicle the player pilots, now
		// at its speed, and what it is ("<deg/s> <1: has a boost, 2: a fighter>", "0": none) - the turn keys and a
		// controller's sticks steer at it (cl_input.cpp), so it keeps up with the view whatever turns it (as MP)
#else
	}

	// (2026-12-12) g_vehicleModernControls: tell the client the turn rate of the modern vehicle the player pilots, now at
	// its speed, and what it is ("<deg/s> <1: has a boost, 2: a fighter>", "0": none) - the turn keys and a controller's
	// sticks steer at it (cl_input.cpp), so it keeps up with the view whatever turns it
	{
#endif
		static char lastVehiclePilot[32] = "-";
		char vehiclePilot[32] = "0";
#ifdef SP_GAME
		if (pilotVeh != NULL && pilotVeh->m_pVehicleInfo != NULL && pilotVeh->m_pPilot == &g_entities[0]
			&& pilotVeh->m_pParentEntity != NULL && pilotVeh->m_pParentEntity->client != NULL)
		{
			const float rate = BG_VehicleModernTurnRate(pilotVeh,
				static_cast<float>(pilotVeh->m_pParentEntity->client->ps.speed));

			if (rate > 0.0f)
			{
				Com_sprintf(vehiclePilot, sizeof vehiclePilot, "%d %d", static_cast<int>(rate + 0.5f),
					pilotVeh->m_pVehicleInfo->type == VH_FIGHTER ? 2 : pilotVeh->m_pVehicleInfo->turboSpeed > 0.0f ? 1 : 0);
#else
		const centity_t* pilotVeh = cg.predictedPlayerState.m_iVehicleNum
			? &cg_entities[cg.predictedPlayerState.m_iVehicleNum] : NULL;

		if (pilotVeh && pilotVeh->m_pVehicle && pilotVeh->m_pVehicle->m_pVehicleInfo && !cg.predictedPlayerState.generic1)
		{
			const vehicleInfo_t* info = pilotVeh->m_pVehicle->m_pVehicleInfo;
			const float rate = BG_VehicleModernTurnRate(pilotVeh->m_pVehicle, cg.predictedVehicleState.speed);

			if (rate > 0.0f)
			{
				Com_sprintf(vehiclePilot, sizeof vehiclePilot, "%d %d", (int)(rate + 0.5f),
					info->type == VH_FIGHTER ? 2 : info->turboSpeed > 0.0f ? 1 : 0);
#endif
			}
		}
		if (strcmp(vehiclePilot, lastVehiclePilot) != 0)
		{
			cgi_Cvar_Set("cl_vehiclePilot", vehiclePilot);
			Q_strncpyz(lastVehiclePilot, vehiclePilot, sizeof lastVehiclePilot);
		}
			}

#ifdef SP_GAME
	// the radial wheel: the mouse turn moves its pointer (a slower turn while it is open)
	CG_MDWheel_Frame();
	speed *= CG_MDWheel_SensitivityScale();

	// Send weapon selection, speed, and mouse overrides to the engine.
	cgi_SetUserCmdValue(cg.weaponSelect, speed, mPitchOverride, mYawOverride, keyPitchScale, keyYawScale);

	// This counter will be bumped for every valid scene we generate.
	cg.clientFrame++;

	// Update cg.predictedPlayerState based on usercmds and snapshots.
	CG_PredictPlayerState();

	// Being held by a sand creature cancels zoom.
	if (cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		cg.zoomMode = 0;
	}

	// -------------------------------------------------------------------------
	// Decide on third‑person vs first‑person rendering.
	// -------------------------------------------------------------------------

	qboolean third_person = qfalse;

	// Base conditions for third person.
	if (cg_thirdPerson.integer != 0 ||
		cg.snap->ps.stats[STAT_HEALTH] <= 0 ||
		(cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE))
	{
		third_person = qtrue;
	}
	else
	{
		// NPC class‑based third person (ATST, DROIDEKA, etc.).
		if (g_entities[0].client != NULL)
		{
			if (g_entities[0].client->NPC_class == CLASS_ATST ||
				g_entities[0].client->NPC_class == CLASS_DROIDEKA)
			{
				third_person = qtrue;
			}
		}

		// Weapon‑based third person rules.
		if (third_person == qfalse)
		{
			const int weapon = cg.snap->ps.weapon;

			// Saber/melee in third person unless forced first‑person saber is active.
			if ((weapon == WP_SABER || weapon == WP_MELEE) && cg_fpls.integer == 0)
			{
				third_person = qtrue;
			}
			// Emplaced gun in third person unless locked to weapon.
			else if (weapon == WP_EMPLACED_GUN &&
				!(cg.snap->ps.eFlags & EF_LOCKED_TO_WEAPON))
			{
				third_person = qtrue;
			}
			// Tusken rifle / Noghri stick special attack third person when trueguns is off.
			else if (cg_trueguns.integer == 0 &&
				(weapon == WP_TUSKEN_RIFLE || weapon == WP_NOGHRI_STICK) &&
				cg.snap->ps.torsoAnim >= BOTH_TUSKENATTACK1 &&
				cg.snap->ps.torsoAnim <= BOTH_TUSKENATTACK3)
			{
				third_person = qtrue;
			}
		}
	}

	// Saber/melee inversion rules.
	if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 2 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force third person for sabers/melee if cg_trueinvertsaber == 2.
		third_person = qtrue;
	}
	else if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 1 &&
		cg_thirdPerson.integer == 0 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force third person when normally first person.
		third_person = qtrue;
	}
	else if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 1 &&
		cg_thirdPerson.integer != 0 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force first person when normally third person.
		third_person = qfalse;
	}

	// Zoomed characters should never do third person stuff.
	if (cg.zoomMode != 0)
	{
		third_person = qfalse;
	}

	cg.renderingThirdPerson = (third_person == qtrue) ? qtrue : qfalse;

	// -------------------------------------------------------------------------
	// Camera / view calculation.
	// -------------------------------------------------------------------------

	if (CG_InCutscene())
	{
		// the scripted camera and misc_camera views skip the third person camera code, so put the camera overrides
		// back to normal here (a cutscene that starts during a saber lock, changelog 357)
		CG_UpdateCameraBlends();
	}

	if (in_camera)
	{
		// The scripted camera takes over the view.
		CGCam_RenderScene();
	}
	else
	{
		// Finish any fading that was happening.
		CGCam_UpdateFade();

		// Build cg.refdef (view origin, angles, FOV, etc.).
		inwater = CG_CalcViewValues();
	}

	// Zoom‑based fog handling.
	if (cg.zoomMode != 0)
	{
#else
	// this counter will be bumped for every valid scene we generate
	cg.clientFrame++;

	// (dennis 2026-12-24) a video ends on any key, as in SP, not only on use or attack. The engine takes the keys while
	// cl_gameVideo is 1 and makes it 2 at a press (cl_keys.cpp). qtrue at first: a map left during a video turned it on.
	static qboolean video_keys = qtrue;
	if (InCinematic)
	{
		char video_key[8] = { 0 };

		trap->Cvar_VariableStringBuffer("cl_gameVideo", video_key, sizeof video_key);
		// not in its first 1.2 seconds, as in SP (SCR_StopCinematic)
		const qboolean third_person = atoi(video_key) == 2 && trap->Milliseconds() - CinematicStart >= 1200 ? qtrue : qfalse;
		if (!third_person && atoi(video_key) != 1)
		{
			trap->Cvar_Set("cl_gameVideo", "1");
		}
		video_keys = qtrue;

		//button presses skip the cutscene.
		if (third_person)
		{
			//do nothing so we will skip the cutscene later
		}
		else if (CinematicCrawlShader)
		{
			// (2026-12-20) the video with the text crawl: it holds its last picture, so it ends by the crawl's clock
			const int now = trap->Milliseconds();

			CinematicCrawlTime += (float)(now - CinematicCrawlLast) * timescale.value;
			CinematicCrawlLast = now;
			if (CinematicCrawlTime < TC_STOPTIME)
			{
				if (CinematicCrawlTheme && !(trap->Key_GetCatcher() & KEYCATCH_UI))
				{
					// (on a channel of its own, so that CG_CinematicCrawlEnd can stop it)
					trap->S_StartSound(NULL, cg.clientNum, CHAN_MUSIC, CinematicCrawlTheme);
					CinematicCrawlTheme = 0;
				}
				trap->CIN_RunCinematic(CinematicNum);
				trap->CIN_DrawCinematic(CinematicNum);
				if (CinematicCrawlTime >= TC_DELAY)
				{
					CG_CinematicTextCrawl(CinematicCrawlTime);
				}
				return;
			}
		}
		else if (trap->CIN_RunCinematic(CinematicNum))
		{
			//roq file running
			trap->CIN_DrawCinematic(CinematicNum);
			return;
		}

		//roq completed
		// (2026-12-20: stopped before its number is cleared. It stopped video 0 whatever was playing, so a skipped video
		// stayed open - and one that holds its last picture would never close)
		trap->CIN_StopCinematic(CinematicNum);
		CinematicNum = 0;
		InCinematic = qfalse;
		CG_CinematicCrawlEnd();
		trap->SendClientCommand("EndCinematic");
	}
	if (video_keys)
	{
		trap->Cvar_Set("cl_gameVideo", "0");
		video_keys = qfalse;
	}

	// Force speed and rage slow the world down in a SOLO mission (bg_pmove.c); a kill's slow motion is something else
	bg_worldScale = bg_spForce && !cg_matrixEffect.active && timescale.value > 0.0f && timescale.value < 1.0f
		? timescale.value : 1.0f;

	// update cg.predictedPlayerState
	CG_PredictPlayerState();

	// saber block target lock: turns the view to the locked enemy while block is held (g_saberTargetLock)
	CG_SaberTargetLock();
	// vehicle target lock: steers the vehicle to the locked enemy while block is held (g_vehicleTargetLock)
	CG_VehicleTargetLock();
	// gun target lock: pulls a gun's aim onto the enemy nearest the crosshair (g_gunTargetLock)
	CG_GunTargetLock();

	// decide on third person view
	cg.renderingThirdPerson = cg_thirdPerson.integer || cg.snap->ps.stats[STAT_HEALTH] <= 0;

	if (cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		if (cg.predictedPlayerState.weapon == WP_EMPLACED_GUN && cg.predictedPlayerState.emplacedIndex)
		{
			//force third person for e-web and emplaced use
			cg.renderingThirdPerson = 1;
		}
		// (2026-12-16) as SP (cg_view.cpp): a saber or the fists are seen from outside. SP turns that round only with
		// its first person saber (cg_fpls, then cg_trueinvertsaber), which MP doesn't have (cg_xcvar.h). MP applied
		// cg_trueinvertsaber anyway: with cg_thirdPerson 1 - which cg_gunAutoFirst sets on drawing the saber - the saber
		// was seen in first person.
		else if (cg.predictedPlayerState.fallingToDeath || cg.predictedPlayerState.m_iVehicleNum
			|| cg.predictedPlayerState.weapon == WP_SABER || cg.predictedPlayerState.weapon == WP_MELEE)
		{
			cg.renderingThirdPerson = 1;
		}
		else if (cg.snap->ps.zoomMode)
		{
			//always force first person when zoomed
			cg.renderingThirdPerson = 0;
		}
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		//always first person for spec
		cg.renderingThirdPerson = 0;
	}

	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		cg.renderingThirdPerson = 0;
	}

	if (CG_HeldBySandCreature())
	{
		// as SP: its victim is always seen from outside (the server ends his zoom at the grab)
		cg.renderingThirdPerson = 1;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW && !cg.snap->ps.zoomMode)
	{
		//spectator following a player: always third person, so the mouse can orbit the camera around him
		//(CG_MeditateCameraOrbit), also with cg_thirdPerson 0 (a zoomed player is still seen through his scope)
		cg.renderingThirdPerson = 1;
	}

	if (CG_ViewEntityNum())
	{
		// through another entity's eyes (a droid he steers): his own body is drawn where it stands, as SP
		cg.renderingThirdPerson = 1;
	}

	CG_UpdateCamView(); // the server's aim of my guns (g_aimConverge, 2026-12-21)

	//cutscene camera renderer
	if (in_camera)
	{
		// The camera takes over the view
		CGCam_RenderScene();
		// (as SP: the refdef is complete with that. CG_CalcFov came after it here and put the player's own field of view,
		// cg_fov, in the place of the script's: no zoom of any cutscene showed, all were 80 wide; 2026-12-22)
		inwater = cg.refdef.viewContents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA) ? qtrue : qfalse;
	}
	else
	{
		//Finish any fading that was happening
		CGCam_UpdateFade();
		// build cg.refdef
		inwater = CG_CalcViewValues();
	}

	CG_SetupFrustum();

	if (cg_linearFogOverride)
	{
		trap->R_SetRangedFog(-cg_linearFogOverride);
	}
	else if (cg.predictedPlayerState.zoomMode)
	{
#endif
		// Zooming with binoculars or sniper: set the fog range based on the zoom level.
		cg_rangedFogging = qtrue;
		// Smaller FOV means less fog between the view and cull distance.
		cgi_R_SetRangeFog(cg.refdef.fov_x * 64.0f);
	}
	else if (cg_rangedFogging == qtrue)
	{
		// Disable ranged fog when no longer zoomed.
		cg_rangedFogging = qfalse;
		cgi_R_SetRangeFog(0.0f);
	}

#ifdef SP_GAME
	// Stamp the current time into the refdef for shaders/effects.
	cg.refdef.time = cg.time;

	// Draw any skybox portals.
	CG_DrawSkyBoxPortal();

	// Emplaced weapon logic may completely override the camera.
	CG_RunEmplacedWeapon();

	// First‑person damage blend blobs, done after AnglesToAxis.
	if (cg.renderingThirdPerson == qfalse)
	{
#else
	cstr = CG_ConfigString(CS_SKYBOXORG);

	if (cstr && cstr[0])
	{
		//we have a skyportal
		CG_DrawSkyBoxPortal(cstr);
	}

	CG_CalcScreenEffects();

	// first person blend blobs, done after AnglesToAxis
	if (!cg.renderingThirdPerson && cg.predictedPlayerState.pm_type != PM_SPECTATOR)
	{
#endif
		CG_DamageBlendBlob();
	}

	// -------------------------------------------------------------------------
	// Build the render lists.
	// -------------------------------------------------------------------------

	if (cg.hyperspace == qfalse)
	{
		// After calcViewValues, so predicted player state is correct.
		CG_AddPacketEntities(qfalse); // adter calcViewValues, so predicted player state is correct
		CG_AddMarks();
#ifdef SP_GAME
		CG_DrawMiscEnts();
	}

	//check for opaque water
	// this game does not have opaque water
	if (0)
	{
		vec3_t	camTest = {};
		VectorCopy(cg.refdef.vieworg, camTest);
		camTest[2] += 6;
		if (!(CG_PointContents(camTest, 0) & CONTENTS_SOLID) && !gi.inPVS(cg.refdef.vieworg, camTest))
		{//crossed visible line into another room
			cg.refdef.vieworg[2] -= 6;
		}
		else
		{
			VectorCopy(cg.refdef.vieworg, camTest);
			camTest[2] -= 6;
			if (!(CG_PointContents(camTest, 0) & CONTENTS_SOLID) && !gi.inPVS(cg.refdef.vieworg, camTest))
			{
				cg.refdef.vieworg[2] += 6;
			}
		}
	}
	{//actual view org and server's view org don't match and aren't same PVS, rebuild the areamask
		cgi_CM_SnapPVS(cg.refdef.vieworg, cg.snap->areamask);
	}

	// Don't draw the in‑view weapon when in camera mode or certain special cases.
	if (in_camera == qfalse &&
		cg_pano.integer == 0 &&
		cg.snap->ps.weapon != WP_SABER &&
		(cg.snap->ps.viewEntity == 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD))
	{
		CG_AddViewWeapon(&cg.predictedPlayerState);
	}
	else if (cg.snap->ps.viewEntity != 0 &&
		cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		if (g_entities[cg.snap->ps.viewEntity].client != NULL &&
			g_entities[cg.snap->ps.viewEntity].NPC != NULL)
		{
			CG_AddViewWeapon(&g_entities[cg.snap->ps.viewEntity].client->ps);
		}
	}

	// Add all effects unless frozen.
	if (cg.hyperspace == qfalse && fx_freeze.integer < 2)
	{
		theFxScheduler.AddScheduledEffects(false);
	}
#else
	}
	if (!in_camera && !CG_InServerCamera() && !CG_ViewEntityNum()) // (no gun in a cutscene, nor through a droid's eyes)
	{
		CG_AddViewWeapon(&cg.predictedPlayerState);
	}
	if (cg.laGoggles && cg.snap && cg.snap->ps.stats[STAT_HEALTH] > 0 && cg.snap->ps.pm_type != PM_SPECTATOR
		&& cg.snap->ps.pm_type != PM_INTERMISSION)
	{
		// Missions, the light amp goggles (2026-12-13): SP's renderer draws the world full bright with them; MP's have
		// no such pass, so a wide greenish light at my eyes shows what is around me in the dark
		trap->R_AddLightToScene(cg.refdef.vieworg, 2200.0f, 0.55f, 1.0f, 0.55f);
	}

	if (!cg.hyperspace)
	{
		trap->FX_AddScheduledEffects(qfalse);
	}

	// add buffered sounds
	CG_PlayBufferedSounds();
#endif

	// Finish up the rest of the refdef.
	if (cg.testModelEntity.hModel)
	{
		CG_AddTestModel();
	}

	if (cg.hyperspace == qfalse)
	{
		CG_AddLocalEntities();
	}

#ifdef SP_GAME
	// Copy areamask from snapshot into refdef.
#else
	cg.refdef.time = cg.time;
#endif
	memcpy(cg.refdef.areamask, cg.snap->areamask, sizeof(cg.refdef.areamask));
#ifdef SP_GAME
	// -------------------------------------------------------------------------
	// Audio spatialization.
	// -------------------------------------------------------------------------

	// This is done from the vieworg to get origin for non‑attenuated sounds.
	cgi_S_UpdateAmbientSet(CG_ConfigString(CS_AMBIENT_SET), cg.refdef.vieworg);
	CG_WeatherSounds(); // rain, wind ... (cg_weathersound.c)
	CG_SaberContactSounds(); // blades that touch (cg_sabercontact.c)
#else
	// warning sounds when powerup is wearing off
	CG_PowerupTimerSounds();

	// if there are any entities flagged as sound trackers and attached to other entities, update their sound pos
	CG_UpdateSoundTrackers();

	if (gCGHasFallVector)
	{
		vec3_t lookAng = { 0 };

		VectorSubtract(cg.snap->ps.origin, cg.refdef.vieworg, lookAng);
		VectorNormalize(lookAng);
		vectoangles(lookAng, lookAng);

		VectorCopy(gCGFallVector, cg.refdef.vieworg);
		AnglesToAxis(lookAng, cg.refdef.viewaxis);
	}

	//This is done from the vieworg to get origin for non-attenuated sounds
	cstr = CG_ConfigString(CS_GLOBAL_AMBIENT_SET);

	if (cstr && cstr[0])
	{
		trap->S_UpdateAmbientSet(cstr, cg.refdef.vieworg);
	}
	CG_WeatherSounds(); // rain, wind ... (cg_weathersound.c)
	CG_SaberContactSounds(); // blades that touch (cg_sabercontact.c)
#endif

	// update audio positions
	cgi_S_Respatialize(cg.snap->ps.clientNum, cg.refdef.vieworg, cg.refdef.viewaxis, inwater);

#ifdef SP_GAME
	// Warning sounds when powerup is wearing off.
	CG_PowerupTimerSounds();

	// -------------------------------------------------------------------------
	// Panorama capture mode.
	// -------------------------------------------------------------------------

	if (cg_pano.integer != 0)
	{
		// Grab a panorama: hide the 2D and rotate the view.
		cg.levelShot = qtrue;
		VectorClear(cg.refdefViewAngles);
		cg.refdefViewAngles[YAW] =
			-360.0f * (float)cg_pano.integer / (float)cg_panoNumShots.integer;
		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
		CG_DrawActive(stereo_view);
		cg.levelShot = qfalse;
	}
	else
	{
		// Actually issue the rendering calls.
		CG_DrawActive(stereo_view);
	}
	}
#else
	// make sure the lagometerSample and frame timing isn't done twice when in stereo
	if (stereo_view != STEREO_RIGHT)
	{
		cg.frametime = cg.time - cg.oldTime;
		if (cg.frametime < 0)
		{
			cg.frametime = 0;
		}
		cg.oldTime = cg.time;
		CG_AddLagometerFrameInfo();
	}
	if (timescale.value != cg_timescaleFadeEnd.value)
	{
		if (timescale.value < cg_timescaleFadeEnd.value)
		{
			timescale.value += cg_timescaleFadeSpeed.value * (float)cg.frametime / 1000;
			if (timescale.value > cg_timescaleFadeEnd.value)
				timescale.value = cg_timescaleFadeEnd.value;
		}
		else
		{
			timescale.value -= cg_timescaleFadeSpeed.value * (float)cg.frametime / 1000;
			if (timescale.value < cg_timescaleFadeEnd.value)
				timescale.value = cg_timescaleFadeEnd.value;
		}
		if (cg_timescaleFadeSpeed.value && atoi(Info_ValueForKey(CG_ConfigString(CS_SYSTEMINFO), "sv_cheats"))) // (2026-12-24) his own setting: no way round the cheats
		{
			trap->Cvar_Set("timescale", va("%f", timescale.value));
		}
	}

	// actually issue the rendering calls
	CG_DrawActive(stereo_view);

	CG_DrawAutoMap();

	if (cg_stats.integer)
	{
		trap->Print("cg.clientFrame:%i\n", cg.clientFrame);
	}
		}
#endif

//Checks to see if the current camera position is valid based on the last known safe location.  If it's not safe, place
//the camera at the last position safe location
void CheckCameraLocation(vec3_t oldeye_origin)
{
	trace_t trace;

	CG_Trace(&trace, oldeye_origin, cameramins, cameramaxs, cg.refdef.vieworg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cg.refdef.vieworg);
	}
}