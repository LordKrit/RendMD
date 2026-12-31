#include "game/shr_names.h"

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

//seems to be a compiler problem, it doesn't clean out the #ifdefs between dif-compiles
//or something, so the headers spew errors on these defs from the previous compile.
//this fixes that. -rww

#include "game/g_local.h"

#include "game/g_vehicles.h"
#include "game/wp_saber.h"
#include "cgame/cg_local.h"

#define bgEntity_t gentity_t
extern void NPC_SetAnim(gentity_t* ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend);
extern void PM_SetAnim(const pmove_t* pm, int set_anim_parts, int anim, int set_anim_flags, int blend_time);
extern int PM_AnimLength(const int index, const animNumber_t anim);

//Alright, actually, most of this file is shared between game and cgame for MP.
//I would like to keep it this way, so when modifying for SP please keep in
//mind the bgEntity restrictions imposed. -rww

constexpr auto STRAFERAM_DURATION = 8;
constexpr auto STRAFERAM_ANGLE = 8;

// (2026-12-12) g_vehicleModernControls: modern (Battlefront II like) handling of the swoops and speeders the player
// pilots, as MP (codemp/game/SpeederNPC.c); 0 = the old handling exactly. AI pilots keep the old handling.
// - the mouse moves the view (the camera) at its normal speed - not the .veh mouseYaw / mousePitch (cg_view.cpp) - and
//   the bike steers toward it at a turn rate that falls with speed: twice the top speed rate standing or slow,
//   turningSpeed x SPEEDER_MODERN_TURN_FACTOR x g_speederTurnScale deg/s at top speed, less again in a boost; the last
//   degrees close smoothly. The old: the bike took the view's yaw at once, the view was set back to the bike every
//   frame (g_vehicles.cpp) and the mouse ran at 17 % (the swoop's mouseYaw 0.0038 against m_yaw 0.022)
// - A/D strafe and grip (bg_pmove.cpp PM_AirMove) instead of the strafe ram (a quick tap: a sideways jump frame by
//   frame); the bike leans into a turn or a strafe and levels out at rates in deg/s (PM_SetVehicleAngles: the old
//   took the lean from the sideways drift in one frame)
// - the throttle eases into top speed and brakes harder than it coasts; the boost climbs to its speed in a moment and
//   eases back down after it (the old: both a jump in one frame); no slide-break stop to 0 when braking in a lean
extern cvar_t* g_vehicleModernControls;
extern cvar_t* g_speederTurnScale;
constexpr float SPEEDER_MODERN_TURN_FACTOR = 48.0f; // deg/s at top speed per point of turningSpeed (the swoops' 5: 240 deg/s)
constexpr float SPEEDER_MODERN_SLOW_TURN = 2.0f; // x that standing or slow: a tight turn at low speed
constexpr float SPEEDER_MODERN_MAX_TURN = 360.0f; // deg/s, the most any speeder turns
constexpr float SPEEDER_MODERN_TURN_GAIN = 10.0f; // 1/s: closes the last degrees to the view in about 1/10 s
constexpr float SPEEDER_MODERN_TOP_TAPER = 0.5f; // the throttle's push at top speed (x acceleration): it eases into top speed
constexpr float SPEEDER_MODERN_BRAKE = 1.5f; // braking (back while going forward) x acceleration
constexpr float SPEEDER_MODERN_BOOST_ACCEL = 3.0f; // the boost climbs to its speed at this x acceleration
constexpr float SPEEDER_MODERN_BOOST_EASE = 1.0f; // after the boost the speed eases back to top speed at this x acceleration
#else
#ifndef _CGAME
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
#include "game/g_local.h"
#endif

#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include "game/anims.h"
#include <qcommon/q_shared.h>
#include "game/bg_weapons.h"
#include <string.h>
#include <qcommon/q_math.h>
#include <math.h>
#include <qcommon/q_platform.h>

extern void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, int setAnimFlags);
extern int BG_GetTime(void);

//Alright, actually, most of this file is shared between game and cgame for MP.
//I would like to keep it this way, so when modifying for SP please keep in
//mind the bgEntity restrictions imposed. -rww

#define	STRAFERAM_DURATION	8
#define	STRAFERAM_ANGLE		8

// (2026-12-12) g_vehicleModernControls: modern (Battlefront II like) handling of the vehicles a player pilots - the
// swoops and speeders here, the walkers (WalkerNPC.c), the animals (AnimalNPC.c) and, with g_fighterArcade, the fighters
// (FighterNPC.c). A server cvar with CVAR_SYSTEMINFO, so the game and the cgame prediction read the same value (as
// g_fighterArcade); 0 = the old handling exactly. AI pilots keep the old handling (AI_Vehicle.c steers by it).
// The swoops and speeders:
// - the mouse moves the view (the camera) at its normal speed and the bike steers toward it at a turn rate that falls
//   with speed: twice the top speed rate standing or slow, turningSpeed x SPEEDER_MODERN_TURN_FACTOR x g_speederTurnScale
//   deg/s at top speed, less again in a boost; the last degrees close smoothly. The old: the bike eased toward the view
//   at a rate that grew with speed - none standing, a slow drift after the mouse when slow (ProcessOrientCommands)
// - A/D strafe and grip: the old slid sideways through every turn (bg_pmove.c PM_AirMove); the bike leans into a turn
//   or a strafe and levels out (PM_SetVehicleAngles)
// - the throttle eases into top speed and brakes harder than it coasts; the boost climbs to its speed in a moment and
//   eases back down after it (the old: both a jump in one frame); no slide-break stop to 0 when braking in a lean; the
//   boost times run on the command time in the game as in the cgame (the old game used level.time: a prediction error)
extern vmCvar_t g_vehicleModernControls;
extern vmCvar_t g_speederTurnScale;
#define SPEEDER_MODERN_TURN_FACTOR	48.0f	// deg/s at top speed per point of turningSpeed (the swoops' 5: 240 deg/s, the old's most)
#define SPEEDER_MODERN_SLOW_TURN	2.0f	// x that standing or slow: a tight turn at low speed
#define SPEEDER_MODERN_MAX_TURN		360.0f	// deg/s, the most any speeder turns
#define SPEEDER_MODERN_TURN_GAIN	10.0f	// 1/s: closes the last degrees to the view in about 1/10 s
#define SPEEDER_MODERN_TOP_TAPER	0.5f	// the throttle's push at top speed (x acceleration): it eases into top speed
#define SPEEDER_MODERN_BRAKE		1.5f	// braking (back while going forward) x acceleration
#define SPEEDER_MODERN_BOOST_ACCEL	3.0f	// the boost climbs to its speed at this x acceleration
#define SPEEDER_MODERN_BOOST_EASE	1.0f	// after the boost the speed eases back to top speed at this x acceleration
#endif

// a vehicle the player drives the modern way: g_vehicleModernControls on and the player its pilot - swoops and
// speeders here, walkers (WalkerNPC.cpp), animals (AnimalNPC.cpp), fighters with g_fighterArcade (FighterNPC.cpp)
qboolean BG_VehicleModern(const Vehicle_t* p_veh)
{
	return (qboolean)(SHR_CVAR_SET(g_vehicleModernControls) && SHR_CVAR(g_vehicleModernControls).integer
		&& p_veh && p_veh->m_pVehicleInfo
		&& (p_veh->m_pVehicleInfo->type == VH_SPEEDER || p_veh->m_pVehicleInfo->type == VH_WALKER
			|| p_veh->m_pVehicleInfo->type == VH_ANIMAL || p_veh->m_pVehicleInfo->type == VH_FIGHTER)
		&& p_veh->m_pPilot
		&& p_veh->m_pPilot->s.number < MAX_CLIENTS);
}

// a swoop / speeder flown the modern way
qboolean BG_SpeederModern(const Vehicle_t* p_veh)
{
	return (qboolean)(BG_VehicleModern(p_veh) && p_veh->m_pVehicleInfo->type == VH_SPEEDER);
}

// turn an angle toward a target at most maxRate deg/s, the last degrees closing smoothly (frame rate independent)
float BG_VehApproachAngle(const float cur, const float target, const float maxRate, const float gain, const float dt)
{
	const float dif = AngleSubtract(target, cur);
	float step = fabsf(dif) * (1.0f - expf(-gain * dt));
	const float max_step = maxRate * dt;

	if (step > max_step)
	{
		step = max_step;
	}
	if (step < 0.01f)
	{
		step = fabsf(dif) < 0.01f ? fabsf(dif) : 0.01f;
	}
	return AngleNormalize180(cur + (dif > 0.0f ? step : -step));
}

// a modern vehicle's turn rate in deg/s at this speed: topRate at top speed, slowFactor x that standing, less again
// above top speed (a boost: wider turns)
float BG_VehModernTurnRate(const Vehicle_t* p_veh, const float speed, const float topRate, const float slowFactor)
{
	const float speed_max = p_veh->m_pVehicleInfo->speedMax > 1.0f ? p_veh->m_pVehicleInfo->speedMax : 1.0f;
	const float s = fabsf(speed);
	float frac = s / speed_max;

#ifdef SP_GAME
	if (frac > 1.0f)
	{
		frac = 1.0f;
	}
	float rate = topRate * (slowFactor + (1.0f - slowFactor) * frac);
#else
	float rate;

	if (frac > 1.0f)
	{
		frac = 1.0f;
	}
	rate = topRate * (slowFactor + (1.0f - slowFactor) * frac);
#endif
	if (s > speed_max)
	{
		//boost: wider turns
		rate *= sqrtf(speed_max / s);
	}
	if (rate > SPEEDER_MODERN_MAX_TURN)
	{
		rate = SPEEDER_MODERN_MAX_TURN;
	}
	return rate > 0.0f ? rate : 0.0f;
}

// the speeder's turn rate in deg/s at this speed (modern handling)
float BG_SpeederModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
	return BG_VehModernTurnRate(p_veh, speed, p_veh->m_pVehicleInfo->turningSpeed * SPEEDER_MODERN_TURN_FACTOR
		* (SHR_CVAR_SET(g_speederTurnScale) ? SHR_CVAR(g_speederTurnScale).value : 1.0f), SPEEDER_MODERN_SLOW_TURN);
}

// (2026-12-12) the top turn rate (deg/s) of a modern vehicle at this speed, 0 when it is not driven the modern way: the
// turn keys and a controller's right stick turn the view at it (the cgame tells the client: cl_vehiclePilot), so the
// vehicle keeps up with the view whatever turns it - mouse, keys or stick (as MP)
extern float BG_WalkerModernTurnRate(const Vehicle_t* p_veh);				// WalkerNPC.cpp
extern float BG_AnimalModernTurnRate(const Vehicle_t* p_veh, float speed);	// AnimalNPC.cpp
extern float BG_FighterArcadeTurnRate(const Vehicle_t* p_veh);				// FighterNPC.cpp
float BG_VehicleModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
	if (!BG_VehicleModern(p_veh))
	{
		return 0.0f;
	}
	switch (p_veh->m_pVehicleInfo->type)
	{
	case VH_SPEEDER:
		return BG_SpeederModernTurnRate(p_veh, speed);
	case VH_WALKER:
		return BG_WalkerModernTurnRate(p_veh);
	case VH_ANIMAL:
		return BG_AnimalModernTurnRate(p_veh, speed);
	case VH_FIGHTER:
		return BG_FighterArcadeTurnRate(p_veh);
	default:
		return 0.0f;
	}
}

// the modern throttle (swoops, speeders, animals, walkers): eases into top speed, brakes harder than it coasts, a boost
// climbs to its speed in a moment and eases back down after it (the old: both a jump in one frame). *speedMax: the speed
// the caller clamps to after this (raised while the speed eases down after a boost) - as MP
void BG_VehModernThrottle(const Vehicle_t* p_veh, playerState_t* ps, const float speedInc, const float speedIdleDec,
	const float speedIdle, const float speedMin, const qboolean boosting, float* speedMax)
{
	const float top_speed = p_veh->m_pVehicleInfo->speedMax;
	float frac = top_speed > 0.0f ? ps->speed / top_speed : 1.0f;

	if (frac < 0.0f)
	{
		frac = 0.0f;
	}
	else if (frac > 1.0f)
	{
		frac = 1.0f;
	}

	if (boosting && p_veh->m_ucmd.forwardmove >= 0 && speedInc)
	{
		//the boost climbs to its speed (clamped by the caller)
		ps->speed += speedInc * SPEEDER_MODERN_BOOST_ACCEL;
	}
	else if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
	{
		//the throttle in proportion: a controller's stick part of the way up wants that part of the top speed (the
		//keys give all of it: the client sends them at full in a modern vehicle, cl_input.cpp)
		const float want = p_veh->m_ucmd.forwardmove >= 127 ? top_speed : top_speed * p_veh->m_ucmd.forwardmove / 127.0f;

		if (ps->speed < want)
		{
			//eases into top speed
			ps->speed += speedInc * (1.0f - (1.0f - SPEEDER_MODERN_TOP_TAPER) * frac * frac);
			if (ps->speed > want)
			{
				ps->speed = want;
			}
		}
		else if (ps->speed > want && ps->speed <= top_speed)
		{
			//stick eased back: coasts down to its speed
			ps->speed -= speedIdleDec;
			if (ps->speed < want)
			{
				ps->speed = want;
			}
		}
	}
	else if (p_veh->m_ucmd.forwardmove < 0)
	{
		if (ps->speed > speedIdle)
		{
			//brakes (in proportion to a controller's stick, the keys: all the way)
			ps->speed -= speedInc * SPEEDER_MODERN_BRAKE
				* (p_veh->m_ucmd.forwardmove <= -127 ? 1.0f : -p_veh->m_ucmd.forwardmove / 127.0f);
			if (ps->speed < speedIdle)
			{
				ps->speed = speedIdle;
			}
		}
		else if (ps->speed > speedMin)
		{
			//backs up
			ps->speed -= speedIdleDec;
		}
	}
	else if (ps->speed > 0.0f)
	{
		ps->speed -= speedIdleDec;
		if (ps->speed < 0.0f)
		{
			ps->speed = 0.0f;
		}
	}
	else if (ps->speed < 0.0f)
	{
		ps->speed += speedIdleDec;
		if (ps->speed > 0.0f)
		{
			ps->speed = 0.0f;
		}
	}

	if (!boosting && ps->speed > top_speed)
	{
		//after a boost: eases back to top speed (the clamp would drop it at once)
		ps->speed -= p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * SPEEDER_MODERN_BOOST_EASE;
		if (ps->speed < top_speed)
		{
			ps->speed = top_speed;
		}
		if (speedMax && *speedMax < ps->speed)
		{
			*speedMax = ps->speed;
		}
	}
}

// how hard a modern speeder turns toward its pilot's view right now, -1 (full right) .. 1 (full left): the rate the
// steering asks for, as a part of the turn rate - for the lean (bg_pmove.cpp)
float BG_SpeederModernTurnFrac(const Vehicle_t* p_veh, const float speed)
{
	const float turn_rate = BG_SpeederModernTurnRate(p_veh, speed);

#ifdef SP_GAME
	if (turn_rate <= 0.0f || !p_veh->m_pPilot || !p_veh->m_pPilot->client)
	{
		return 0.0f;
	}
	float rate = AngleSubtract(p_veh->m_pPilot->client->ps.viewangles[YAW], p_veh->m_vOrientation[YAW])
		* SPEEDER_MODERN_TURN_GAIN;
#else
	float rate;

	if (turn_rate <= 0.0f || !p_veh->m_pPilot || !p_veh->m_pPilot->playerState)
	{
		return 0.0f;
	}
	rate = AngleSubtract(p_veh->m_pPilot->playerState->viewangles[YAW], p_veh->m_vOrientation[YAW])
		* SPEEDER_MODERN_TURN_GAIN;
#endif
	if (rate > turn_rate)
	{
		rate = turn_rate;
	}
	else if (rate < -turn_rate)
	{
		rate = -turn_rate;
	}
	return rate / turn_rate;
}

// the strafe speed (A/D) of a modern speeder, units/s at full stick
float BG_SpeederModernStrafeSpeed(const Vehicle_t* p_veh)
{
	float perc = p_veh->m_pVehicleInfo->strafePerc * 0.6f;

	if (perc > 0.4f)
	{
		perc = 0.4f;
	}
	return perc > 0.0f ? perc * p_veh->m_pVehicleInfo->speedMax : 0.0f;
}

#ifndef _CGAME
#ifdef SP_GAME
bool VEH_StartStrafeRam(Vehicle_t* p_veh, const bool Right)
{
	if (!(p_veh->m_ulFlags & VEH_STRAFERAM))
	{
		const float speed = VectorLength(p_veh->m_pParentEntity->client->ps.velocity);
		if (speed > 400.0f)
		{
			// Compute Pos3
			//--------------
			vec3_t right = {};
			AngleVectors(p_veh->m_vOrientation, nullptr, right, nullptr);
			VectorMA(p_veh->m_pParentEntity->client->ps.velocity, Right ? speed : -speed, right,
				p_veh->m_pParentEntity->pos3);

			p_veh->m_ulFlags |= VEH_STRAFERAM;
			p_veh->m_fStrafeTime = Right ? STRAFERAM_DURATION : -STRAFERAM_DURATION;

			if (p_veh->m_iSoundDebounceTimer < level.time && Q_irand(0, 1) == 0)
			{
				int shift_sound = Q_irand2(1, 10);
				switch (shift_sound)
				{
				case 1:
					shift_sound = p_veh->m_pVehicleInfo->soundShift1;
					break;
				case 2:
					shift_sound = p_veh->m_pVehicleInfo->soundShift2;
					break;
				case 3:
					shift_sound = p_veh->m_pVehicleInfo->soundShift3;
					break;
				case 4:
					shift_sound = p_veh->m_pVehicleInfo->soundShift4;
					break;
				case 5:
					shift_sound = p_veh->m_pVehicleInfo->soundShift5;
					break;
				case 6:
					shift_sound = p_veh->m_pVehicleInfo->soundShift6;
					break;
				case 7:
					shift_sound = p_veh->m_pVehicleInfo->soundShift7;
					break;
				case 8:
					shift_sound = p_veh->m_pVehicleInfo->soundShift8;
					break;
				case 9:
					shift_sound = p_veh->m_pVehicleInfo->soundShift9;
					break;
				case 10:
					shift_sound = p_veh->m_pVehicleInfo->soundShift10;
					break;
				default:;
				}
				if (shift_sound)
				{
					p_veh->m_iSoundDebounceTimer = level.time + Q_irand(1000, 3000);
					G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shift_sound);
				}
			}
			return true;
		}
	}
	return false;
}
#endif

// Like a think or move command, this updates various vehicle properties.
static SHR_bool Update(Vehicle_t* p_veh, const usercmd_t* p_ucmd)
{
#ifdef SP_GAME
	const float speed = VectorLength(p_veh->m_pParentEntity->client->ps.velocity);
#endif

	if (!g_vehicleInfo[VEHICLE_BASE].Update(p_veh, p_ucmd))
	{
#ifdef SP_GAME
		return false;
#else
		return qfalse;
#endif
	}

	// See whether this vehicle should be exploding.
	if (p_veh->m_iDieTime != 0)
	{
		p_veh->m_pVehicleInfo->DeathUpdate(p_veh);
	}

	// Update move direction.
#ifdef SP_GAME
	const auto parent = p_veh->m_pParentEntity;

	if (p_veh->m_ulFlags & VEH_FLYING)
	{
		vec3_t vVehAngles = {};
		VectorSet(vVehAngles, 0, p_veh->m_vOrientation[YAW], 0);
		AngleVectors(vVehAngles, parent->client->ps.moveDir, nullptr, nullptr);
	}
	else
	{
		vec3_t vVehAngles = {};
		VectorSet(vVehAngles, p_veh->m_vOrientation[PITCH], p_veh->m_vOrientation[YAW], 0);
		AngleVectors(vVehAngles, parent->client->ps.moveDir, nullptr, nullptr);
	}

	// Check For A Strafe Ram
	//------------------------
	if (BG_SpeederModern(p_veh))
	{
		//(2026-12-12) g_vehicleModernControls: A/D strafe instead (bg_pmove.cpp PM_AirMove)
		p_veh->m_fStrafeTime = 0;
		p_veh->m_ulFlags &= ~VEH_STRAFERAM;
	}
	else if (!(p_veh->m_ulFlags & VEH_STRAFERAM) && !(p_veh->m_ulFlags & VEH_FLYING))
	{
		// Started A Strafe
		//------------------
		if (p_veh->m_ucmd.rightmove && !p_veh->m_fStrafeTime)
		{
			p_veh->m_fStrafeTime = p_veh->m_ucmd.rightmove > 0 ? level.time : -1 * level.time;
		}

		// Ended A Strafe
		//----------------
		else if (!p_veh->m_ucmd.rightmove && p_veh->m_fStrafeTime)
		{
			// If It Was A Short Burst, Start The Strafe Ram
			//-----------------------------------------------
			if (level.time - abs(p_veh->m_fStrafeTime) < 300)
			{
				if (!VEH_StartStrafeRam(p_veh, p_veh->m_fStrafeTime > 0))
				{
					p_veh->m_fStrafeTime = 0;
				}
			}

			// Otherwise, Clear The Timer
			//----------------------------
			else
			{
				p_veh->m_fStrafeTime = 0;
			}
		}
	}

	// If Currently In A StrafeRam, Check To See If It Is Done (Timed Out)
	//---------------------------------------------------------------------
	else if (!p_veh->m_fStrafeTime)
	{
		p_veh->m_ulFlags &= ~VEH_STRAFERAM;
	}

	// Exhaust Effects Start And Stop When The Accelerator Is Pressed
	//----------------------------------------------------------------
	if (p_veh->m_pVehicleInfo->iExhaustFX)
	{
		// Start It On Each Exhaust Bolt
		//-------------------------------
		if (p_veh->m_ucmd.forwardmove && !(p_veh->m_ulFlags & VEH_ACCELERATORON))
		{
			p_veh->m_ulFlags |= VEH_ACCELERATORON;
			for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_PlayEffect(p_veh->m_pVehicleInfo->iExhaustFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number, parent->currentOrigin, 1, qtrue);
			}
			// accelerate sound when going slow and advancing to speed
			if (speed < 100.0f)
			{
				if (p_veh->m_iSoundDebounceTimer < level.time)
				{
					if (p_veh->m_pVehicleInfo->soundAccelerate)
					{
						p_veh->m_iSoundDebounceTimer = level.time + Q_irand(1000, 3000);
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundAccelerate);
					}
				}
			}
		}

		// Stop It On Each Exhaust Bolt
		//------------------------------
		else if (!p_veh->m_ucmd.forwardmove && p_veh->m_ulFlags & VEH_ACCELERATORON)
		{
			p_veh->m_ulFlags &= ~VEH_ACCELERATORON;
			for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_StopEffect(p_veh->m_pVehicleInfo->iExhaustFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number);
			}

			// braking: one sound per release (it was inside the exhaust loop: one per exhaust at once)
			if (speed > 100.0f && p_veh->m_pVehicleInfo->soundBraking)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundBraking);
			}
		}
		else
		{
			if (p_veh->m_ucmd.forwardmove) // holding forward accelerate and going at speed
			{
				if (speed > 300.0f)
				{
					if (p_veh->m_iSoundDebounceTimer < level.time && Q_irand(0, 1) == 0)
					{
						int shift_sound = Q_irand(1, 10);
						switch (shift_sound)
						{
						case 1:
							shift_sound = p_veh->m_pVehicleInfo->soundShift1;
							break;
						case 2:
							shift_sound = p_veh->m_pVehicleInfo->soundShift2;
							break;
						case 3:
							shift_sound = p_veh->m_pVehicleInfo->soundShift3;
							break;
						case 4:
							shift_sound = p_veh->m_pVehicleInfo->soundShift4;
							break;
						case 5:
							shift_sound = p_veh->m_pVehicleInfo->soundShift5;
							break;
						case 6:
							shift_sound = p_veh->m_pVehicleInfo->soundShift6;
							break;
						case 7:
							shift_sound = p_veh->m_pVehicleInfo->soundShift7;
							break;
						case 8:
							shift_sound = p_veh->m_pVehicleInfo->soundShift8;
							break;
						case 9:
							shift_sound = p_veh->m_pVehicleInfo->soundShift9;
							break;
						case 10:
							shift_sound = p_veh->m_pVehicleInfo->soundShift10;
							break;
						default:;
						}
						if (shift_sound)
						{
							p_veh->m_iSoundDebounceTimer = level.time + Q_irand(1000, 4000);
							G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, shift_sound);
						}
					}
					// (a "return true" here skipped the armor-low flag and armor-gone fire below while cruising)
				}
			}
		}
	}

	if (!(p_veh->m_ulFlags & VEH_ARMORLOW) && p_veh->m_iArmor <= p_veh->m_pVehicleInfo->armor / 3)
	{
		p_veh->m_ulFlags |= VEH_ARMORLOW;
	}

	// Armor Gone Effects (Fire)
	//---------------------------
	if (p_veh->m_pVehicleInfo->iArmorGoneFX)
	{
		if (!(p_veh->m_ulFlags & VEH_ARMORGONE) && p_veh->m_iArmor <= 0)
		{
			p_veh->m_ulFlags |= VEH_ARMORGONE;
			G_PlayEffect(p_veh->m_pVehicleInfo->iArmorGoneFX, parent->playerModel, parent->crotchBolt, parent->s.number,
				parent->currentOrigin, 1, qtrue);
			parent->s.loopSound = G_SoundIndex("sound/vehicles/common/fire_lp.wav");
		}
	}

	return true;
#else
	return qtrue;
#endif
}
#endif

//MP RULE - ALL PROCESSMOVECOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
// ProcessMoveCommands the Vehicle.
static void ProcessMoveCommands(Vehicle_t* p_veh)
{
	/************************************************************************************/
	/*	BEGIN	Here is where we move the vehicle (forward or back or whatever). BEGIN	*/
	/************************************************************************************/
	//Client sets ucmds and such for speed alterations
#ifdef SP_GAME
	float speedInc = 0.0f, speedIdleDec = 0.0f, speedIdle = 0.0f, /*speedIdleAccel, */speedMin = 0.0f, speedMax = 0.0f;
	playerState_t* parent_ps = nullptr;
	int curTime = 0;

	parent_ps = &p_veh->m_pParentEntity->client->ps;
	if (p_veh->m_pPilot)
	{
	}
#else
	float speedInc = 0.0f, speedIdle = 0.0f, speedMin = 0.0f, speedMax = 0.0f;
	int curTime = 0;

	// -------------------------------------------------------------------------
	// FIX: Validate parent entity and playerState before dereferencing
	// -------------------------------------------------------------------------
	if (!p_veh || !p_veh->m_pParentEntity || !p_veh->m_pParentEntity->playerState)
	{
		return; // Cannot process movement safely
	}

	playerState_t* parent_ps = p_veh->m_pParentEntity->playerState;
#endif

	// If we're flying, make us accelerate at 40% (about half) acceleration rate, and restore the pitch
	// to origin (straight) position (at 5% increments).
	if (p_veh->m_ulFlags & VEH_FLYING)
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * 0.4f;
	}
#ifdef SP_GAME
	else if (!p_veh->m_pVehicleInfo->Inhabited(p_veh))
	{
#else
	else if (!parent_ps->m_iVehicleNum)
	{
#endif
		//drifts to a stop
		speedInc = 0;
	}
	else
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
	}

#ifdef SP_GAME
	speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;

	curTime = level.time;
	const qboolean modern = BG_SpeederModern(p_veh);
#else
	const float speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;

#ifdef _CGAME
	curTime = pm->cmd.serverTime;
#else
	curTime = level.time;
#endif
	const qboolean modern = BG_SpeederModern(p_veh);
	if (modern)
	{
		//the same clock in the game and in the cgame prediction (the command's time)
		curTime = p_veh->m_ucmd.serverTime;
	}
#endif

	// Turbo activation
	if (p_veh->m_pPilot &&
		p_veh->m_ucmd.buttons & BUTTON_ALT_ATTACK && p_veh->m_pVehicleInfo->turboSpeed
		)
	{
#ifndef SP_GAME
		if ((parent_ps->electrifyTime > curTime) ||
			(p_veh->m_pPilot->playerState &&
				// fists or a saber, on or off, as SP (old MP: only an unlit saber - alt attack threw a lit one, but no
				// saber is thrown from a vehicle any more; the team, 2026-12-13, t2_trip)
				(p_veh->m_pPilot->playerState->weapon == WP_MELEE ||
					p_veh->m_pPilot->playerState->weapon == WP_SABER)))
		{
#endif
			if (curTime - p_veh->m_iTurboTime > p_veh->m_pVehicleInfo->turboRecharge)
			{
				p_veh->m_iTurboTime = curTime + p_veh->m_pVehicleInfo->turboDuration;
				if (p_veh->m_pVehicleInfo->iTurboStartFX)
				{
					for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
					{
#ifdef SP_GAME
						// Start The Turbo Fx Start
						//--------------------------
						G_PlayEffect(p_veh->m_pVehicleInfo->iTurboStartFX, p_veh->m_pParentEntity->playerModel,
							p_veh->m_iExhaustTag[i], p_veh->m_pParentEntity->s.number,
							p_veh->m_pParentEntity->currentOrigin);

						// Start The Looping Effect
						//--------------------------
						if (p_veh->m_pVehicleInfo->iTurboFX)
						{
							G_PlayEffect(p_veh->m_pVehicleInfo->iTurboFX, p_veh->m_pParentEntity->playerModel,
								p_veh->m_iExhaustTag[i], p_veh->m_pParentEntity->s.number,
								p_veh->m_pParentEntity->currentOrigin, p_veh->m_pVehicleInfo->turboDuration, qtrue);
						}
					}
				}
				if (p_veh->m_pVehicleInfo->soundTurbo)
				{
					int turbo_sound = Q_irand2(1, 4);
					switch (turbo_sound)
					{
					case 1:
						turbo_sound = p_veh->m_pVehicleInfo->soundTurbo;
						break;
					case 2:
						turbo_sound = p_veh->m_pVehicleInfo->soundTurbo2;
						break;
					case 3:
						turbo_sound = p_veh->m_pVehicleInfo->soundTurbo3;
						break;
					case 4:
						turbo_sound = p_veh->m_pVehicleInfo->soundTurbo4;
						break;
					default:;
					}
					if (turbo_sound)
					{
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, turbo_sound);
#elif !defined(_CGAME)
						if (p_veh->m_pParentEntity &&
							p_veh->m_pParentEntity->ghoul2 &&
							p_veh->m_pParentEntity->playerState)
						{
							vec3_t bolt_org = { 0 }, boltDir = { 0 };
							mdxaBone_t boltMatrix = { 0 };

							VectorSet(boltDir, 0.0f,
								p_veh->m_pParentEntity->playerState->viewangles[YAW],
								0.0f);

							trap->G2API_GetBoltMatrix(
								p_veh->m_pParentEntity->ghoul2,
								0,
								p_veh->m_iExhaustTag[i],
								&boltMatrix,
								boltDir,
								p_veh->m_pParentEntity->playerState->origin,
								level.time,
								NULL,
								p_veh->m_pParentEntity->modelScale);

							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, bolt_org);
							BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, boltDir);

							G_PlayEffectID(p_veh->m_pVehicleInfo->iTurboStartFX, bolt_org, boltDir);
						}
#endif
					}
				}
				if (!modern)
				{
					//the old: jump to the boost speed at once (modern: it climbs to it below)
					parent_ps->speed = p_veh->m_pVehicleInfo->turboSpeed; // Instantly Jump To Turbo Speed
#ifndef SP_GAME
				}
#endif
			}
		}
	}

	// Slide Breaking
	if (modern)
	{
		//(2026-12-12) modern: braking in a lean just brakes (the old slide-break cut the speed to 0 in one frame)
		p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
	}
	else if (p_veh->m_ulFlags & VEH_SLIDEBREAKING)
	{
#ifdef SP_GAME
		if (p_veh->m_ucmd.forwardmove >= 0
			|| level.time - p_veh->m_pParentEntity->lastMoveTime > 500
			)
		{
#else
		if (p_veh->m_ucmd.forwardmove >= 0)
		{
#endif
			p_veh->m_ulFlags &= ~VEH_SLIDEBREAKING;
		}
		parent_ps->speed = 0;
		}
	else if (
		curTime > p_veh->m_iTurboTime &&
		!(p_veh->m_ulFlags & VEH_FLYING) &&
		p_veh->m_ucmd.forwardmove < 0 &&
		fabs(p_veh->m_vOrientation[ROLL]) > 25.0f)
	{
		p_veh->m_ulFlags |= VEH_SLIDEBREAKING;
	}

	// Turbo speed vs normal speed
	if (curTime < p_veh->m_iTurboTime)
	{
		speedMax = p_veh->m_pVehicleInfo->turboSpeed;
#ifdef SP_GAME
		if (parent_ps)
		{
#endif
			parent_ps->eFlags |= EF_JETPACK_ACTIVE;
#ifdef SP_GAME
		}
#endif
	}
	else
	{
		speedMax = p_veh->m_pVehicleInfo->speedMax;
#ifdef SP_GAME
		if (parent_ps)
		{
#endif
			parent_ps->eFlags &= ~EF_JETPACK_ACTIVE;
#ifdef SP_GAME
		}
#endif
	}

	speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	speedMin = p_veh->m_pVehicleInfo->speedMin;

#ifdef SP_GAME
	if (modern && (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0))
	{
#else
	// Movement logic
	if (modern && (parent_ps->speed ||
		p_veh->m_ucmd.forwardmove ||
		p_veh->m_ucmd.upmove > 0 ||
		parent_ps->groundEntityNum == ENTITYNUM_NONE))
	{
#endif
		//(2026-12-12) g_vehicleModernControls: the throttle eases into top speed, brakes harder than it coasts; the
		//boost climbs to its speed and eases back down after it (as MP)
		BG_VehModernThrottle(p_veh, parent_ps, speedInc, speedIdleDec, speedIdle, speedMin,
			curTime < p_veh->m_iTurboTime ? qtrue : qfalse, &speedMax);
	}
#ifdef SP_GAME
	else if (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0)
	{
#else
	else if (parent_ps->speed ||
		p_veh->m_ucmd.forwardmove ||
		p_veh->m_ucmd.upmove > 0 ||
		parent_ps->groundEntityNum == ENTITYNUM_NONE)
	{
#endif
		if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
		{
			parent_ps->speed += speedInc;
		}
		else if (p_veh->m_ucmd.forwardmove < 0)
		{
			if (parent_ps->speed > speedIdle)
			{
				parent_ps->speed -= speedInc;
			}
			else if (parent_ps->speed > speedMin)
			{
				parent_ps->speed -= speedIdleDec;
			}
		}
		// No input, so coast to stop.
		else if (parent_ps->speed > 0.0f)
		{
			parent_ps->speed -= speedIdleDec;
			if (parent_ps->speed < 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
		}
		else if (parent_ps->speed < 0.0f)
		{
			parent_ps->speed += speedIdleDec;
			if (parent_ps->speed > 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
#ifdef SP_GAME
		}
	}
	else
	{
		if (!p_veh->m_pVehicleInfo->strafePerc
			|| !g_speederControlScheme->value && !p_veh->m_pParentEntity->s.number)
		{
#endif
			//if in a strafe-capable vehicle, clear strafing unless using alternate control scheme
			//p_veh->m_ucmd.rightmove = 0;
		}
	}

	if (parent_ps->speed > speedMax)
	{
		parent_ps->speed = speedMax;
	}
	else if (parent_ps->speed < speedMin)
	{
		parent_ps->speed = speedMin;
	}

#ifdef SP_GAME
	// In SP, The AI Pilots Can Directly Control The Speed Of Their Bike In Order To
	// Match The Speed Of The Person They Are Trying To Chase
	//-------------------------------------------------------------------------------
	if (p_veh->m_pPilot && p_veh->m_ucmd.buttons & BUTTON_VEH_SPEED)
	{
		parent_ps->speed = ((gentity_t*)p_veh->m_pPilot)->client->ps.speed;
#else
#ifndef _CGAME
	// as SP: an AI pilot can set his bike's speed himself, to keep up with whom he chases (AI_Vehicle.c)
		{
			extern qboolean Pilot_MatchSpeed(const gentity_t * pilot);
			if (p_veh->m_pPilot && Pilot_MatchSpeed((gentity_t*)p_veh->m_pPilot))
			{
				parent_ps->speed = ((gentity_t*)p_veh->m_pPilot)->client->ps.speed;
			}
		}
#endif

		// Electrified slowdown
		if (parent_ps->electrifyTime > curTime)
		{
			parent_ps->speed *= p_veh->m_fTimeModifier / 60.0f;
#endif
		}

		/********************************************************************************/
		/*	END Here is where we move the vehicle (forward or back or whatever). END	*/
		/********************************************************************************/
	}

//MP RULE - ALL PROCESSORIENTCOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
//Oh, and please, use "< MAX_CLIENTS" to check for "player" and not
//"!s.number", this is a universal check that will work for both SP
//and MP. -rww
// ProcessOrientCommands the Vehicle.
static void ProcessOrientCommands(Vehicle_t * p_veh)
{
	/********************************************************************************/
	/*	BEGIN	Here is where make sure the vehicle is properly oriented.	BEGIN	*/
	/********************************************************************************/
	playerState_t* rider_ps = NULL;

#ifdef SP_GAME
	const gentity_t* rider = p_veh->m_pParentEntity->owner;
	if (!rider || !rider->client)
	{
		rider_ps = &p_veh->m_pParentEntity->client->ps;
	}
	else
	{
		rider_ps = &rider->client->ps;
	}

	if (BG_SpeederModern(p_veh) && !(p_veh->m_ulFlags & VEH_OUTOFCONTROL))
	{
		//(2026-12-12) g_vehicleModernControls: steer toward the view at a turn rate that falls with speed, standing
		//and in the air too, frame rate independent (as MP; the old took the view's yaw at once, in the air it spun on)
		const float dt = p_veh->m_fTimeModifier / 60.0f;

		if (dt > 0.0f)
		{
			p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW],
				BG_SpeederModernTurnRate(p_veh, p_veh->m_pParentEntity->client->ps.speed), SPEEDER_MODERN_TURN_GAIN, dt);
		}
	}
	else if (p_veh->m_ulFlags & VEH_FLYING)
	{
		p_veh->m_vOrientation[YAW] += p_veh->m_vAngularVelocity;
	}
	else if (
		p_veh->m_ulFlags & VEH_SLIDEBREAKING || // No Angles Control While Out Of Control
		p_veh->m_ulFlags & VEH_OUTOFCONTROL // No Angles Control While Out Of Control
		)
	{
		// Any ability to change orientation?
	}
	else if (
		p_veh->m_ulFlags & VEH_STRAFERAM // No Angles Control While Strafe Ramming
		)
	{
		if (p_veh->m_fStrafeTime > 0)
		{
			p_veh->m_fStrafeTime--;
			p_veh->m_vOrientation[ROLL] += p_veh->m_fStrafeTime < STRAFERAM_DURATION / 2
				? -STRAFERAM_ANGLE
				: STRAFERAM_ANGLE;
		}
		else if (p_veh->m_fStrafeTime < 0)
		{
			p_veh->m_fStrafeTime++;
			p_veh->m_vOrientation[ROLL] += p_veh->m_fStrafeTime > -STRAFERAM_DURATION / 2
				? STRAFERAM_ANGLE
				: -STRAFERAM_ANGLE;
		}
	}
	else
	{
		p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
	}

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
}
#else
	if (p_veh->m_pPilot)
	{
		rider_ps = p_veh->m_pPilot->playerState;
	}
	else
	{
		rider_ps = p_veh->m_pParentEntity->playerState;
	}
	const playerState_t* parent_ps = p_veh->m_pParentEntity->playerState;
#endif

#ifdef _GAME
	// as SP: an AI swoop pilot points his bike where he looks, moving or not (AI_Vehicle.c); players keep MP's handling
	{
		extern qboolean Pilot_AISteers(const bgEntity_t * pilot);
		if (p_veh->m_pPilot && Pilot_AISteers(p_veh->m_pPilot) && !(p_veh->m_ulFlags & (VEH_SLIDEBREAKING | VEH_OUTOFCONTROL)))
		{
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
			return;
		}
	}
#endif

#ifndef SP_GAME
	if (BG_SpeederModern(p_veh))
	{
		//modern: steer toward the view at a turn rate that falls with speed, standing too (frame rate independent)
		const float dt = p_veh->m_fTimeModifier / 60.0f;

		if (dt > 0.0f && parent_ps)
		{
			p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW],
				BG_SpeederModernTurnRate(p_veh, parent_ps->speed), SPEEDER_MODERN_TURN_GAIN, dt);
			if (parent_ps->electrifyTime > p_veh->m_ucmd.serverTime)
			{
				//do some crazy stuff (as the old)
				p_veh->m_vOrientation[YAW] += sin(p_veh->m_ucmd.serverTime / 1000.0f) * 3.0f * p_veh->m_fTimeModifier;
			}
		}
		return;
	}

	//p_veh->m_vOrientation[YAW] = 0.0f;//rider_ps->viewangles[YAW];
	float angDif = AngleSubtract(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW]);
	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		const float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 4.0f; //magic number hackery
		if (s < 0.0f)
		{
			s = -s;
		}
		angDif *= s / p_veh->m_pVehicleInfo->speedMax;
		if (angDif > maxDif)
		{
			angDif = maxDif;
		}
		else if (angDif < -maxDif)
		{
			angDif = -maxDif;
		}
		p_veh->m_vOrientation[YAW] = AngleNormalize180(
			p_veh->m_vOrientation[YAW] - angDif * (p_veh->m_fTimeModifier * 0.2f));

		if (parent_ps->electrifyTime > pm->cmd.serverTime)
		{
			//do some crazy stuff
			p_veh->m_vOrientation[YAW] += sin(pm->cmd.serverTime / 1000.0f) * 3.0f * p_veh->m_fTimeModifier;
		}
	}

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
	}
#else
	extern void PM_SetAnim(const pmove_t * pm, int set_anim_parts, int anim, int set_anim_flags, int blend_time);
	extern int PM_AnimLength(const int index, const animNumber_t anim);
#endif

#ifndef _CGAME
	// This function makes sure that the vehicle is properly animated.
	static void AnimateVehicle(Vehicle_t * p_veh)
	{}
#endif

#ifdef SP_GAME
	extern void G_StartMatrixEffect(const gentity_t * ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
#endif

	//NOTE NOTE NOTE NOTE NOTE NOTE
	//I want to keep this function BG too, because it's fairly generic already, and it
	//would be nice to have proper prediction of animations. -rww
	// This function makes sure that the rider's in this vehicle are properly animated.
	static void AnimateRiders(Vehicle_t * p_veh)
	{
		animNumber_t Anim = BOTH_VS_IDLE;
#ifdef SP_GAME
		int iFlags = 0, iBlend = 300;
		playerState_t* pilotPS = nullptr;
		int curTime = 0;
#endif

		// Boarding animation.
		if (p_veh->m_iBoarding != 0)
		{
			// We've just started boarding, set the amount of time it will take to finish boarding.
			if (p_veh->m_iBoarding < 0)
			{
#ifdef SP_GAME
				int i_anim_len = 0;
#endif

				// Boarding from left...
				if (p_veh->m_iBoarding == -1)
				{
					Anim = BOTH_VS_MOUNT_L;
				}
				else if (p_veh->m_iBoarding == -2)
				{
					Anim = BOTH_VS_MOUNT_R;
				}
				else if (p_veh->m_iBoarding == -3)
				{
					Anim = BOTH_VS_MOUNTJUMP_L;
				}
				else if (p_veh->m_iBoarding == VEH_MOUNT_THROW_LEFT)
				{
#ifdef SP_GAME
					iBlend = 0;
#endif
					Anim = BOTH_VS_MOUNTTHROW_R;
				}
				else if (p_veh->m_iBoarding == VEH_MOUNT_THROW_RIGHT)
				{
#ifdef SP_GAME
					iBlend = 0;
					Anim = BOTH_VS_MOUNTTHROW_L;
				}

				// Set the delay time (which happens to be the time it takes for the animation to complete).
				// NOTE: Here I made it so the delay is actually 40% (0.4f) of the animation time.
				if (p_veh->m_iBoarding == BOTH_VS_MOUNTJUMP_L)
				{
					i_anim_len = PM_AnimLength(p_veh->m_pPilot->client->clientInfo.animFileIndex, Anim);
				}
				else
				{
					i_anim_len = PM_AnimLength(p_veh->m_pPilot->client->clientInfo.animFileIndex, Anim); // * 0.4f;
				}

				if (p_veh->m_iBoarding != VEH_MOUNT_THROW_LEFT && p_veh->m_iBoarding != VEH_MOUNT_THROW_RIGHT)
				{
					if (p_veh->m_iBoarding == BOTH_VS_MOUNTJUMP_L)
					{
						p_veh->m_iBoarding = level.time + i_anim_len;
					}
					else
					{
						p_veh->m_iBoarding = level.time + i_anim_len * 0.4f;
					}
				}
				else
				{
					p_veh->m_iBoarding = level.time + i_anim_len;
				}
#else
					Anim = BOTH_VS_MOUNTTHROW_L;
			}

				// Set the delay time (which happens to be the time it takes for the animation to complete).
				// NOTE: Here I made it so the delay is actually 40% (0.4f) of the animation time.
				const int i_anim_len = BG_AnimLength(p_veh->m_pPilot->localAnimIndex, Anim) * 0.4f;
				p_veh->m_iBoarding = BG_GetTime() + i_anim_len;
#endif
				// Set the animation, which won't be interrupted until it's completed.
				const int iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

#ifdef SP_GAME
				NPC_SetAnim(p_veh->m_pPilot, SETANIM_BOTH, Anim, iFlags, iBlend);

				if (p_veh->m_pOldPilot)
				{
					PM_AnimLength(p_veh->m_pPilot->client->clientInfo.animFileIndex, BOTH_VS_MOUNTTHROWEE);
					NPC_SetAnim(p_veh->m_pOldPilot, SETANIM_BOTH, BOTH_VS_MOUNTTHROWEE, iFlags, iBlend);
				}
		}

			if (p_veh->m_pOldPilot && p_veh->m_pOldPilot->client->ps.torsoAnimTimer <= 0)
			{
				if (Q_irand(0, player->count) == 0)
				{
					player->count++;
					player->lastEnemy = p_veh->m_pOldPilot;
					G_StartMatrixEffect(player, MEF_LOOK_AT_ENEMY | MEF_NO_RANGEVAR | MEF_NO_VERTBOB | MEF_NO_SPIN, 1000);
				}

				gentity_t* oldPilot = p_veh->m_pOldPilot;
				p_veh->m_pVehicleInfo->Eject(p_veh, p_veh->m_pOldPilot, qtrue); // will set pointer to zero

				// Kill Him
				//----------
				oldPilot->client->noRagTime = -1; // no ragdoll for you
				G_Damage(oldPilot, p_veh->m_pPilot, p_veh->m_pPilot, p_veh->m_pPilot->currentAngles,
					p_veh->m_pPilot->currentOrigin, 1000, 0, MOD_CRUSH);

				// Compute THe Throw Direction As Backwards From The Vehicle's Velocity
				//----------------------------------------------------------------------
				vec3_t throwDir = {};
				VectorScale(p_veh->m_pParentEntity->client->ps.velocity, -1.0f, throwDir);
				VectorNormalize(throwDir);
				throwDir[2] += 0.3f; // up a little

				// Now Throw Him Out
				//-------------------
				G_Throw(oldPilot, throwDir, VectorLength(p_veh->m_pParentEntity->client->ps.velocity) / 10.0f);
				NPC_SetAnim(oldPilot, SETANIM_BOTH, BOTH_DEATHBACKWARD1, SETANIM_FLAG_OVERRIDE, iBlend);
			}

			return;
	}

		pilotPS = &p_veh->m_pPilot->client->ps;
		curTime = level.time;

		{
			const bool HasWeapon = pilotPS->weapon != WP_NONE && pilotPS->weapon != WP_MELEE;
			const bool Attacking = HasWeapon && !!(p_veh->m_ucmd.buttons & BUTTON_ATTACK);
			bool Flying = !!(p_veh->m_ulFlags & VEH_FLYING);
			bool Crashing = !!(p_veh->m_ulFlags & VEH_CRASHING);
			bool Right = p_veh->m_ucmd.rightmove > 0;
			bool Left = p_veh->m_ucmd.rightmove < 0;
			const bool Turbo = curTime < p_veh->m_iTurboTime;
			EWeaponPose WeaponPose = WPOSE_NONE;

			// Remove Crashing Flag
			//----------------------
			p_veh->m_ulFlags &= ~VEH_CRASHING;

			// Put Away Saber When It Is Not Active
			//--------------------------------------
			if (HasWeapon &&
				(p_veh->m_pPilot->s.number >= MAX_CLIENTS || cg.weaponSelectTime + 500 < cg.time) &&
				(Turbo || pilotPS->weapon == WP_SABER && !pilotPS->SaberActive()))
			{
				if (p_veh->m_pPilot->s.number < MAX_CLIENTS)
				{
					p_veh->m_pPilot->client->ps.weapons[WP_NONE] = 1; // Riding means you get WP_NONE
					CG_ChangeWeapon(WP_NONE);
				}

				p_veh->m_pPilot->client->ps.weapon = WP_NONE;
				G_RemoveWeaponModels(p_veh->m_pPilot);
			}

			// Don't Interrupt Attack Anims
			//------------------------------
			if (pilotPS->torsoAnim >= BOTH_VS_ATL_S && pilotPS->torsoAnim <= BOTH_VS_ATF_G)
			{
				float bodyCurrent = 0.0f;
				int bodyEnd = 0;
				if (!!gi.G2API_GetBoneAnimIndex(&p_veh->m_pPilot->ghoul2[p_veh->m_pPilot->playerModel],
					p_veh->m_pPilot->rootBone, level.time, &bodyCurrent, nullptr, &bodyEnd,
					nullptr, nullptr, nullptr))
				{
					if (bodyCurrent <= static_cast<float>(bodyEnd) - 1.5f)
					{
						return;
					}
				}
			}

			// Compute The Weapon Pose
			//--------------------------//PM_WeaponOkOnVehicle
			if (pilotPS->weapon == WP_BLASTER_PISTOL ||
				pilotPS->weapon == WP_BLASTER ||
				pilotPS->weapon == WP_BRYAR_PISTOL ||
				pilotPS->weapon == WP_BOWCASTER ||
				pilotPS->weapon == WP_REPEATER ||
				pilotPS->weapon == WP_DEMP2 ||
				pilotPS->weapon == WP_FLECHETTE ||
				//
				pilotPS->weapon == WP_BATTLEDROID ||
				pilotPS->weapon == WP_THEFIRSTORDER ||
				pilotPS->weapon == WP_CLONECARBINE ||
				pilotPS->weapon == WP_REBELBLASTER ||
				pilotPS->weapon == WP_CLONERIFLE ||
				pilotPS->weapon == WP_CLONECOMMANDO ||
				pilotPS->weapon == WP_Z6_ROTARY_CANNON ||
				pilotPS->weapon == WP_REBELRIFLE ||
				pilotPS->weapon == WP_REY ||
				pilotPS->weapon == WP_JANGO ||
				pilotPS->weapon == WP_BOBA ||
				pilotPS->weapon == WP_CLONEPISTOL ||
				pilotPS->weapon == WP_DUAL_CLONEPISTOL ||
				pilotPS->weapon == WP_DUAL_PISTOL)
			{
				WeaponPose = WPOSE_BLASTER;
			}
			else if (pilotPS->weapon == WP_SABER)
			{
				if (p_veh->m_ulFlags & VEH_SABERINLEFTHAND && pilotPS->torsoAnim == BOTH_VS_ATL_TO_R_S)
				{
					p_veh->m_ulFlags &= ~VEH_SABERINLEFTHAND;
				}
				if (!(p_veh->m_ulFlags & VEH_SABERINLEFTHAND) && pilotPS->torsoAnim == BOTH_VS_ATR_TO_L_S)
				{
					p_veh->m_ulFlags |= VEH_SABERINLEFTHAND;
				}
				WeaponPose = p_veh->m_ulFlags & VEH_SABERINLEFTHAND ? WPOSE_SABERLEFT : WPOSE_SABERRIGHT;
			}

			if (Attacking && WeaponPose)
			{
				// Attack!
				iBlend = 100;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART;

				// Auto Aiming
				//===============================================
				if (!Left && !Right) // Allow player strafe keys to override
				{
					if (p_veh->m_pPilot->enemy)
					{
						vec3_t toEnemy = {};
						vec3_t actorRight = {};

						VectorSubtract(p_veh->m_pPilot->currentOrigin, p_veh->m_pPilot->enemy->currentOrigin, toEnemy);
						/*toEnemyDistance = */
						VectorNormalize(toEnemy);

						AngleVectors(p_veh->m_pParentEntity->currentAngles, nullptr, actorRight, nullptr);
						const float actorRightDot = DotProduct(toEnemy, actorRight);

						if (fabsf(actorRightDot) > 0.5f || pilotPS->weapon == WP_SABER)
						{
							Left = actorRightDot > 0.0f;
							Right = !Left;
						}
						else
						{
							Right = Left = false;
						}
					}
					else
						if (pilotPS->weapon == WP_SABER && !Left && !Right)
						{
							Left = WeaponPose == WPOSE_SABERLEFT;
							Right = !Left;
						}
				}

				if (Left)
				{
					// Attack Left
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VS_ATL_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VS_ATL_S;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VS_ATR_TO_L_S;
						break;
					default: assert(0);
					}
				}
				else if (Right)
				{
					// Attack Right
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VS_ATR_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VS_ATL_TO_R_S;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VS_ATR_S;
						break;
					default: assert(0);
					}
				}
				else
				{
					// Attack Ahead
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VS_ATF_G;
						break;
					default: assert(0);
					}
				}
			}
			else if (Left && p_veh->m_ucmd.buttons & BUTTON_USE)
			{
				// Look To The Left Behind
				iBlend = 400;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
				switch (WeaponPose)
				{
				case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
					break;
				default: Anim = BOTH_VS_LOOKLEFT;
				}
			}
			else if (Right && p_veh->m_ucmd.buttons & BUTTON_USE)
			{
				// Look To The Right Behind
				iBlend = 400;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
				switch (WeaponPose)
				{
				case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
					break;
				default: Anim = BOTH_VS_LOOKRIGHT;
				}
			}
			else if (Turbo)
			{
				// Kicked In Turbo
				iBlend = 50;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;
				Anim = BOTH_VS_TURBO;
			}
			else if (Flying)
			{
				// Off the ground in a jump
				iBlend = 800;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

				switch (WeaponPose)
				{
				case WPOSE_NONE: Anim = BOTH_VS_AIR;
					break;
				case WPOSE_BLASTER: Anim = BOTH_VS_AIR_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_AIR_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_AIR_SR;
					break;
				default: assert(0);
				}
			}
			else if (Crashing)
			{
				// Hit the ground!
				iBlend = 100;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;

				switch (WeaponPose)
				{
				case WPOSE_NONE: Anim = BOTH_VS_LAND;
					break;
				case WPOSE_BLASTER: Anim = BOTH_VS_LAND_G;
					break;
				case WPOSE_SABERLEFT: Anim = BOTH_VS_LAND_SL;
					break;
				case WPOSE_SABERRIGHT: Anim = BOTH_VS_LAND_SR;
					break;
				default: assert(0);
				}
			}
			else
			{
				// No Special Moves
				iBlend = 300;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;

				if (p_veh->m_vOrientation[ROLL] <= -20)
				{
					// Lean Left
					switch (WeaponPose)
					{
					case WPOSE_NONE: Anim = BOTH_VS_LEANL;
						break;
					case WPOSE_BLASTER: Anim = BOTH_VS_LEANL_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VS_LEANL_SL;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VS_LEANL_SR;
						break;
					default: assert(0);
					}
				}
				else if (p_veh->m_vOrientation[ROLL] >= 20)
				{
					// Lean Right
					switch (WeaponPose)
					{
					case WPOSE_NONE: Anim = BOTH_VS_LEANR;
						break;
					case WPOSE_BLASTER: Anim = BOTH_VS_LEANR_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VS_LEANR_SL;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VS_LEANR_SR;
						break;
					default: assert(0);
					}
				}
				else
				{
					// No Lean
					switch (WeaponPose)
					{
					case WPOSE_NONE: Anim = BOTH_VS_IDLE;
						break;
					case WPOSE_BLASTER: Anim = BOTH_VS_IDLE_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VS_IDLE_SL;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VS_IDLE_SR;
						break;
					default: assert(0);
					}
				}
			} // No Special Moves
		} // Going backwards?
		NPC_SetAnim(p_veh->m_pPilot, SETANIM_BOTH, Anim, iFlags, iBlend);
#else
				BG_SetAnim(p_veh->m_pPilot->playerState, bgAllAnims[p_veh->m_pPilot->localAnimIndex].anims,
					SETANIM_BOTH, Anim, iFlags);
	}

			return;
	}

		if (1)
			return;
#endif
	}

#ifdef _CGAME
	void AttachRidersGeneric(const Vehicle_t * p_veh);
#endif

	void G_SetSpeederVehicleFunctions(vehicleInfo_t * pVehInfo)
	{
#ifndef _CGAME
		pVehInfo->AnimateVehicle = AnimateVehicle;
		pVehInfo->AnimateRiders = AnimateRiders;
		pVehInfo->Update = Update;
#endif

		//shared
		pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
		pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifdef _CGAME
		pVehInfo->AttachRiders = AttachRidersGeneric;
#endif
	}

	// Create/Allocate a new Animal Vehicle (initializing it as well).
	void G_CreateSpeederNPC(Vehicle_t * *p_veh, const char* strType)
	{
#ifdef SP_GAME
		* p_veh = static_cast<Vehicle_t*>(gi.Malloc(sizeof(Vehicle_t), TAG_G_ALLOC, qtrue));
#else
#ifdef _CGAME
		if (!*p_veh)
		{
			//only allocate a new one if we really have to
			*p_veh = (Vehicle_t*)BG_Alloc(sizeof(Vehicle_t));
		}
#else
		//these will remain on entities on the client once allocated because the pointer is
		//never stomped. on the server, however, when an ent is freed, the entity struct is
		//memset to 0, so this memory would be lost..
		G_AllocateVehicleObject(p_veh);
#endif
		memset(*p_veh, 0, sizeof(Vehicle_t));
#endif
		(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(strType)];
	}