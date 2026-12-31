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

#define bgEntity_t gentity_t

extern cvar_t* g_fighterTurnScale;
constexpr float FIGHTER_ARCADE_TURN_FACTOR = 12.0f; // deg/s per point of turningSpeed x g_fighterTurnScale (MP's old top rate: 0.2 x 60)
constexpr float FIGHTER_ARCADE_TURN_GAIN = 12.0f; // 1/s: closes the last degrees to the aim in about 1/12 s instead of easing in
constexpr float FIGHTER_ARCADE_ROLL_RATE = 270.0f; // deg/s: rolling with the strafe keys / left stick and levelling out again
constexpr float FIGHTER_ARCADE_TURN_BANK = 0.6f; // part of the roll limit the ship banks into a full rate turn
constexpr float FIGHTER_ARCADE_ACCEL_SCALE = 2.0f; // throttle response (speeding up, slowing down) x acceleration
constexpr float FIGHTER_ARCADE_TURBO_ACCEL = 4.0f; // boost acceleration x acceleration (the old: 2)
// (2026-12-12) g_vehicleModernControls (SpeederNPC.cpp) with the arcade flight, as MP: the boost climbs to its speed
// (the old SP: a jump in one frame, MP never jumped) and after it the speed eases back to the top speed (the old: dropped
// to it in one frame), as the swoops' and the animals' boost
constexpr float FIGHTER_MODERN_BOOST_EASE = 2.0f; // x acceleration: easing back to the top speed after a boost
extern void PM_SetAnim(const pmove_t* pm, int set_anim_parts, int anim, int set_anim_flags, int blend_time);
extern void G_VehicleTrace(trace_t* results, const vec3_t start, const vec3_t tMins, const vec3_t tMaxs,
	const vec3_t end, int passEntityNum, int contentmask);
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

#include "game/bg_public.h"
#include "game/bg_vehicles.h"

#ifdef _CGAME
#include "cgame/cg_local.h"
#include "game/anims.h"
#else
#include "game/g_local.h"
#include "game/anims.h"
extern void G_VehicleTrace(trace_t* results, const vec3_t start, const vec3_t tMins, const vec3_t tMaxs,
	const vec3_t end, int pass_entity_num, int contentmask);
#endif
#endif

extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, const Vehicle_t* p_veh);

#ifdef SP_GAME
#define HOVER_CAR(v) ((v)->m_pVehicleInfo && (v)->m_pVehicleInfo->hoverCar)	// .veh key "hoverCar 1", see HoverCarMove
#else
#define HOVER_CAR(v) 0	// single player only so far
#endif

#ifdef SP_GAME
#include "game/b_local.h"

//this stuff has got to be predicted, so..
static bool BG_FighterUpdate(Vehicle_t* p_veh, const usercmd_t* pUcmd, vec3_t trMins, vec3_t trMaxs, const float gravity,
	void (*traceFunc)(trace_t* results, const vec3_t start, const vec3_t lmins, const vec3_t lmaxs,
		const vec3_t end, int passEntityNum, int content_mask))
{
	vec3_t bottom = {};
	// Make sure the riders are not visible or collide able (in an open hover car they are seen).
	if (!p_veh->m_pVehicleInfo->hoverCar || p_veh->m_pVehicleInfo->hideRider)
	{
	p_veh->m_pVehicleInfo->Ghost(p_veh, p_veh->m_pPilot);
	}
	// check the client, not &client->ps (which can never be NULL; a NULL client crashed first)
	if (!p_veh->m_pParentEntity || !p_veh->m_pParentEntity->client)
	{
		Com_Error(ERR_DROP, "NULL client in BG_FighterUpdate (%s)", p_veh->m_pVehicleInfo->name);
	}
	playerState_t* parent_ps = &p_veh->m_pParentEntity->client->ps;
#else
#define FIGHTER_ARCADE_TURN_FACTOR	12.0f	// deg/s per point of turningSpeed x g_fighterTurnScale (the old top rate: 0.2 x 60)
#define FIGHTER_ARCADE_TURN_GAIN	12.0f	// 1/s: closes the last degrees to the aim in about 1/12 s instead of easing in
#define FIGHTER_ARCADE_ROLL_RATE	270.0f	// deg/s: rolling with the strafe keys / left stick and levelling out again
#define FIGHTER_ARCADE_TURN_BANK	0.6f	// part of the roll limit the ship banks into a full rate turn
#define FIGHTER_ARCADE_ACCEL_SCALE	2.0f	// throttle response (speeding up, slowing down) x acceleration
#define FIGHTER_ARCADE_TURBO_ACCEL	4.0f	// boost kick x acceleration (the old: 2)
#define FIGHTER_MODERN_BOOST_EASE	2.0f	// x acceleration: easing back to the top speed after a boost

//this stuff has got to be predicted, so..
qboolean BG_FighterUpdate(Vehicle_t * p_veh, const usercmd_t * pUcmd, vec3_t trMins, vec3_t trMaxs, const float gravity,
	void (*traceFunc)(trace_t * results, const vec3_t start, const vec3_t lmins,
		const vec3_t lmaxs, const vec3_t end, int passEntityNum, int content_mask))
{
	vec3_t bottom = { 0 };
	playerState_t* parent_ps = NULL;

#ifndef _CGAME
	// Make sure the riders are not visible or collide able.
	p_veh->m_pVehicleInfo->Ghost(p_veh, p_veh->m_pPilot);
	for (int i = 0; i < p_veh->m_pVehicleInfo->maxPassengers; i++)
	{
		p_veh->m_pVehicleInfo->Ghost(p_veh, p_veh->m_ppPassengers[i]);
	}
#endif

	parent_ps = p_veh->m_pParentEntity->playerState;

	if (!parent_ps)
	{
		Com_Error(ERR_DROP, "NULL PS in BG_FighterUpdate (%s)", p_veh->m_pVehicleInfo->name);
		return qfalse;
	}
#endif

	// If we have a pilot, take out gravity (it's a flying craft...). A hover car floats without one, too.
	if (p_veh->m_pPilot || HOVER_CAR(p_veh))
	{
		parent_ps->gravity = 0;
#ifdef SP_GAME
		p_veh->m_pParentEntity->svFlags |= SVF_CUSTOM_GRAVITY;
	}
	else
	{
		p_veh->m_pParentEntity->svFlags &= ~SVF_CUSTOM_GRAVITY;
#else
	}
	else
	{
#endif
		if (p_veh->m_pVehicleInfo->gravity)
		{
			parent_ps->gravity = p_veh->m_pVehicleInfo->gravity;
		}
		else
		{
			//it doesn't have gravity specified apparently
			parent_ps->gravity = gravity;
		}
	}

	// Check to see if the fighter has taken off yet (if it's a certain height above ground).
	VectorCopy(parent_ps->origin, bottom);
	bottom[2] -= p_veh->m_pVehicleInfo->landingHeight;

	traceFunc(&p_veh->m_LandTrace, parent_ps->origin, trMins, trMaxs, bottom, p_veh->m_pParentEntity->s.number,
		MASK_NPCSOLID & ~CONTENTS_BODY);

#ifdef SP_GAME
	return true;
#else
	return qtrue;
#endif
}

#ifndef _CGAME
// Like a think or move command, this updates various vehicle properties.
static SHR_bool Update(Vehicle_t * p_veh, const usercmd_t * p_ucmd)
{
#ifdef SP_GAME
	const gentity_t* parent = p_veh->m_pParentEntity;
#endif

	assert(p_veh->m_pParentEntity);

	if (!BG_FighterUpdate(p_veh, p_ucmd, ((gentity_t*)p_veh->m_pParentEntity)->SHR_mins,
		((gentity_t*)p_veh->m_pParentEntity)->SHR_maxs,
		SHR_CVAR(g_gravity).value,
		G_VehicleTrace))
	{
#ifdef SP_GAME
		return false;
#else
		return qfalse;
#endif
	}

	if (!g_vehicleInfo[VEHICLE_BASE].Update(p_veh, p_ucmd))
	{
#ifdef SP_GAME
		return false;
	}

	// Trail Effects Start And Stop When The Accelerator Is Pressed
	// (the exhaust itself is drawn by the cgame, see CG_VehicleEffects)
	//----------------------------------------------------------------
	if (p_veh->m_pVehicleInfo->iExhaustFX)
	{
		// Start It On Each Exhaust Bolt
		//-------------------------------
		if (p_veh->m_ucmd.forwardmove > 0 && !(p_veh->m_ulFlags & VEH_ACCELERATORON))
		{
			p_veh->m_ulFlags |= VEH_ACCELERATORON;
			for (int i = 0; p_veh->m_pVehicleInfo->iTrailFX && i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_PlayEffect(p_veh->m_pVehicleInfo->iTrailFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number, parent->currentOrigin, 1, qtrue);
			}
		}

		// Stop It On Each Exhaust Bolt
		//------------------------------
		else if (p_veh->m_ucmd.forwardmove <= 0 && p_veh->m_ulFlags & VEH_ACCELERATORON)
		{
			p_veh->m_ulFlags &= ~VEH_ACCELERATORON;
			for (int i = 0; p_veh->m_pVehicleInfo->iTrailFX && i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
			{
				G_StopEffect(p_veh->m_pVehicleInfo->iTrailFX, parent->playerModel, p_veh->m_iExhaustTag[i],
					parent->s.number);
			}
		}
		else
		{
			if (p_veh->m_ucmd.forwardmove && p_veh->m_ulFlags & VEH_FLYING)
			{
				for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
				{
					G_PlayEffect(p_veh->m_pVehicleInfo->iTurboFX, parent->playerModel, p_veh->m_iExhaustTag[i],
						parent->s.number, parent->currentOrigin, 1, qtrue);
				}
			}
		}
	}

	return true;
#else
		return qfalse;
}

	return qtrue;
#endif
}

// Board this Vehicle (get on). The first entity to board an empty vehicle becomes the Pilot.
static SHR_bool Board(Vehicle_t* p_veh, bgEntity_t* pEnt)
{
	if (!g_vehicleInfo[VEHICLE_BASE].Board(p_veh, pEnt))
#ifdef SP_GAME
		return false;
#else
		return qfalse;
#endif

	// Set the board wait time (they won't be able to do anything, including getting off, for this amount of time).
	p_veh->m_iBoarding = level.time + 1500;

#ifdef SP_GAME
	return true;
#else
	return qtrue;
#endif
}

// Eject an entity from the vehicle.
static SHR_bool Eject(Vehicle_t* p_veh, bgEntity_t* pEnt, const qboolean force_eject)
{
	if (g_vehicleInfo[VEHICLE_BASE].Eject(p_veh, pEnt, force_eject))
	{
#ifdef SP_GAME
		if (p_veh->m_pVehicleInfo->soundOff)
		{
			G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundOff);
		}
		return true;
	}

	return false;
#else
		return qtrue;
}

	return qfalse;
#endif
}
#endif

//method of decrementing the given angle based on the given taking variable frame times into account
static float PredictedAngularDecrement(const float scale, const float time_mod, const float original_angle)
{
	float fixed_base_dec = original_angle * 0.05f;
	float r = 0.0f;

	if (fixed_base_dec < 0.0f)
	{
		fixed_base_dec = -fixed_base_dec;
	}

	fixed_base_dec *= 1.0f + (1.0f - scale);

	if (fixed_base_dec < 0.1f)
	{
		//don't increment in incredibly small fractions, it would eat up unnecessary bandwidth.
		fixed_base_dec = 0.1f;
	}

	fixed_base_dec *= time_mod * 0.1f;
	if (original_angle > 0.0f)
	{
		//subtract
		r = original_angle - fixed_base_dec;
		if (r < 0.0f)
		{
			r = 0.0f;
		}
	}
	else if (original_angle < 0.0f)
	{
		//add
		r = original_angle + fixed_base_dec;
		if (r > 0.0f)
		{
			r = 0.0f;
		}
	}

	return r;
}

// (2026-10-13) the responsive flight: g_fighterArcade on, a fighter flown by the player (AI pilots keep the old flight)
static qboolean FighterArcade(const Vehicle_t* p_veh)
{
	return (qboolean)(SHR_CVAR_SET(g_fighterArcade) && SHR_CVAR(g_fighterArcade).integer
		&& p_veh->m_pVehicleInfo->type == VH_FIGHTER
		&& p_veh->m_pPilot
		&& p_veh->m_pPilot->s.number < MAX_CLIENTS);
}

// (2026-12-12) the arcade flight's top turn rate (deg/s), 0 without it - the turn keys turn the aim at it (SpeederNPC.cpp)
float BG_FighterArcadeTurnRate(const Vehicle_t* p_veh)
{
#ifdef SP_GAME
	return FighterArcade(p_veh) && g_fighterTurnScale
		? p_veh->m_pVehicleInfo->turningSpeed * g_fighterTurnScale->value * FIGHTER_ARCADE_TURN_FACTOR : 0.0f;
}
#else
	return FighterArcade(p_veh) ? p_veh->m_pVehicleInfo->turningSpeed * g_fighterTurnScale.value * FIGHTER_ARCADE_TURN_FACTOR
		: 0.0f;
}

// (2026-10-13) seconds this vehicle frame stands for (m_fTimeModifier is frametime x 60)
static float FighterFrameSeconds(const Vehicle_t* p_veh)
{
	return p_veh->m_fTimeModifier / 60.0f;
}
#endif

// (2026-10-13) turn an angle toward a target at most maxRate deg/s, the last degrees closing quickly (frame rate independent)
static float FighterArcadeApproach(const float cur, const float target, const float maxRate, const float gain, const float dt)
{
	const float dif = AngleSubtract(target, cur);
	float step = fabsf(dif) * (1.0f - expf(-gain * dt));
	const float maxStep = maxRate * dt;

	if (step > maxStep)
	{
		step = maxStep;
	}
	if (step < 0.01f)
	{
		step = fabsf(dif) < 0.01f ? fabsf(dif) : 0.01f;
	}
	return AngleNormalize180(cur + (dif > 0.0f ? step : -step));
}

#ifndef _CGAME
#ifdef SP_GAME
// ---------------------------------------------------------------- hover cars (2026-12-25): .veh key "hoverCar 1" on a VH_FIGHTER
/*
Sky taxis and airspeeders, as on Coruscant. Not a fighter that must keep flying and has to land, but a car in the air:
  forward / back    faster / brake, then slowly backwards (speedMin below 0); without a key it rolls out and stands in the air
  jump / crouch     up / down
  left / right      sideways, the mouse turns; looking up or down climbs or dives while it moves (pitchLimit)
  alt attack        turboSpeed while held
Standing still or empty it floats: a slow rise and fall, and a little sway. It never drops, has no gear and does not land.
Every other fighter flies as before.
*/
constexpr float HOVERCAR_FLOAT_HEIGHT = 3.6f; // units up and down
constexpr float HOVERCAR_FLOAT_RATE = 1.55f; // radians a second of that
constexpr float HOVERCAR_SWAY = 1.3f; // degrees
constexpr float HOVERCAR_CLIMB = 0.36f; // part of speedMax it rises and sinks with
constexpr float HOVERCAR_SIDE = 0.24f; // and moves sideways with

static qboolean HoverCar(const Vehicle_t* p_veh)
{
	return static_cast<qboolean>(p_veh->m_pVehicleInfo && p_veh->m_pVehicleInfo->hoverCar);
}

static float HoverCarClock(const Vehicle_t* p_veh)
{
	return level.time * 0.001f * HOVERCAR_FLOAT_RATE + p_veh->m_pParentEntity->s.number * 1.7f; // no two in step
}

static void HoverCarMove(Vehicle_t* p_veh, playerState_t* ps)
{
	const vehicleInfo_t* info = p_veh->m_pVehicleInfo;
	const float dt = Com_Clamp(0.0f, 0.1f, p_veh->m_fTimeModifier / 60.0f);
	const qboolean driven = static_cast<qboolean>(p_veh->m_pPilot != nullptr && p_veh->m_iBoarding <= 0);
	const usercmd_t& cmd = p_veh->m_ucmd;
	vec3_t fwd, right, side;

	ps->gravity = 0;
	if (dt <= 0.0f)
	{
		return;
	}
	AngleVectors(p_veh->m_vOrientation, fwd, nullptr, nullptr);
	VectorSet(side, 0.0f, p_veh->m_vOrientation[YAW], 0.0f);
	AngleVectors(side, nullptr, right, nullptr);

	// how fast: accelerations are units per second and 1/60 s, as everywhere in the .veh files
	const float along = DotProduct(ps->velocity, fwd);
	float speed = static_cast<float>(ps->speed);
	const qboolean boost = static_cast<qboolean>(driven && info->turboSpeed > 0.0f && cmd.buttons & BUTTON_ALT_ATTACK && cmd.forwardmove > 0);
	const float top = boost ? info->turboSpeed : info->speedMax;

	if (fabsf(speed) > 80.0f && fabsf(along) < fabsf(speed) * 0.6f)
	{
		// something is in the way: do not push on with the old speed
		speed = along * speed > 0.0f ? along : 0.0f;
	}
	if (driven && cmd.forwardmove > 0)
	{
		const float step = info->acceleration * 60.0f * dt * (speed < 0.0f || boost ? 2.0f : 1.0f);
		speed = speed > top ? Q_max(top, speed - info->braking * 30.0f * dt) : Q_min(top, speed + step);
	}
	else if (driven && cmd.forwardmove < 0)
	{
		const float step = (speed > 0.0f ? info->braking : info->acceleration * 0.5f) * 60.0f * dt;
		speed = speed > 0.0f ? Q_max(0.0f, speed - step) : Q_max(Q_min(0.0f, info->speedMin), speed - step);
	}
	else
	{
		const float step = info->decelIdle * 60.0f * dt;
		speed = speed > 0.0f ? Q_max(0.0f, speed - step) : Q_min(0.0f, speed + step);
	}
	// ps.speed is a whole number: round away from where it was, or small steps would never add up
	const float before = static_cast<float>(ps->speed);
	ps->speed = static_cast<int>(speed > before ? ceilf(speed) : floorf(speed));

	// up, down and sideways come and go softly; standing in the air it floats
	const float calm = 1.0f - Com_Clamp(0.0f, 1.0f, fabsf(speed) / Q_max(1.0f, info->speedMax * 0.4f));
	float up = driven ? Com_Clamp(-1.0f, 1.0f, cmd.upmove / 127.0f) * info->speedMax * HOVERCAR_CLIMB : 0.0f;
	const float aside = driven ? Com_Clamp(-1.0f, 1.0f, cmd.rightmove / 127.0f) * info->speedMax * HOVERCAR_SIDE : 0.0f;
	vec3_t rest;
	VectorMA(ps->velocity, -along, fwd, rest);
	const float blend = 1.0f - expf(-3.2f * dt);
	const float bob = HOVERCAR_FLOAT_HEIGHT * HOVERCAR_FLOAT_RATE * cosf(HoverCarClock(p_veh)) * (0.35f + 0.65f * calm);
	const float wasBob = HOVERCAR_FLOAT_HEIGHT * HOVERCAR_FLOAT_RATE * cosf(HoverCarClock(p_veh) - dt * HOVERCAR_FLOAT_RATE) * (0.35f + 0.65f * calm);
	const float wasUp = rest[2] - wasBob, wasSide = DotProduct(rest, right);

	if (p_veh->m_LandTrace.fraction < 1.0f && up < 0.0f)
	{
		// over a floor it settles down gently and stays a hand's breadth above it
		up *= Com_Clamp(0.0f, 1.0f, (p_veh->m_LandTrace.fraction - 0.12f) * 1.6f);
	}
	else if (p_veh->m_LandTrace.fraction < 0.12f && up <= 0.0f)
	{
		up = 20.0f;
	}
	VectorScale(fwd, speed, ps->velocity);
	VectorMA(ps->velocity, wasSide + (aside - wasSide) * blend, right, ps->velocity);
	ps->velocity[2] += wasUp + (up - wasUp) * blend + bob;

	if (boost)
	{
		ps->eFlags |= EF_JETPACK_ACTIVE; // the cgame draws the turbo exhaust
	}
	else
	{
		ps->eFlags &= ~EF_JETPACK_ACTIVE;
	}
}

static void HoverCarOrient(Vehicle_t* p_veh, const playerState_t* ps, const playerState_t* rider_ps)
{
	const vehicleInfo_t* info = p_veh->m_pVehicleInfo;
	const float dt = Com_Clamp(0.0f, 0.1f, p_veh->m_fTimeModifier / 60.0f);
	const qboolean driven = static_cast<qboolean>(p_veh->m_pPilot != nullptr);
	const float rate = Q_max(20.0f, info->turningSpeed * FIGHTER_ARCADE_TURN_FACTOR);
	const float moving = Com_Clamp(0.0f, 1.0f, fabsf(static_cast<float>(ps->speed)) / Q_max(1.0f, info->speedMax * 0.35f));
	const float clock = HoverCarClock(p_veh), sway = HOVERCAR_SWAY * (1.0f - 0.7f * moving);

	if (dt <= 0.0f)
	{
		return;
	}
	float pitch = 0.0f, roll = 0.0f;
	if (driven)
	{
		const float was = p_veh->m_vOrientation[YAW];
		p_veh->m_vOrientation[YAW] = FighterArcadeApproach(was, rider_ps->viewangles[YAW], rate, 5.0f, dt);
		pitch = Com_Clamp(-info->pitchLimit, info->pitchLimit, AngleNormalize180(rider_ps->viewangles[PITCH])) * moving;
		// leans into the turn, and a little into a move sideways
		roll = -AngleSubtract(p_veh->m_vOrientation[YAW], was) / dt / rate * info->rollLimit * (0.25f + 0.75f * moving)
			+ p_veh->m_ucmd.rightmove / 127.0f * info->rollLimit * 0.35f;
	}
	pitch += sway * 0.6f * sinf(clock * 0.83f + 1.0f);
	roll = Com_Clamp(-info->rollLimit, info->rollLimit, roll) + sway * sinf(clock * 0.61f);
	p_veh->m_vOrientation[PITCH] = FighterArcadeApproach(p_veh->m_vOrientation[PITCH], pitch, 45.0f, 3.5f, dt);
	p_veh->m_vOrientation[ROLL] = FighterArcadeApproach(p_veh->m_vOrientation[ROLL], roll, 90.0f, 3.5f, dt);
}

// (2026-10-13) responsive steering: the ship turns toward the pilot's aim at a fixed rate in deg/s (instead of snapping
// to it while the mouse is slowed down), banks into the turn and rolls with the strafe keys / left stick, levelling out
static void FighterArcadeOrient(Vehicle_t* p_veh, const playerState_t* rider_ps, const qboolean canPitch, const qboolean canRoll)
{
	const float dt = p_veh->m_fTimeModifier / 60.0f; // m_fTimeModifier is frametime x 60
	const float turnRate = p_veh->m_pVehicleInfo->turningSpeed * SHR_CVAR(g_fighterTurnScale).value * FIGHTER_ARCADE_TURN_FACTOR;
	float rollLimit = p_veh->m_pVehicleInfo->rollLimit;

	if (dt <= 0.0f || turnRate <= 0.0f)
	{
		return;
	}

	p_veh->m_vOrientation[YAW] = FighterArcadeApproach(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW], turnRate,
		FIGHTER_ARCADE_TURN_GAIN, dt);
	if (canPitch)
	{
		p_veh->m_vOrientation[PITCH] = FighterArcadeApproach(p_veh->m_vOrientation[PITCH],
			AngleNormalize180(rider_ps->viewangles[PITCH]), turnRate, FIGHTER_ARCADE_TURN_GAIN, dt);
	}
	if (!canRoll)
	{
		return;
	}

	if (rollLimit < 0.0f)
	{
		//no limit
		rollLimit = 90.0f;
	}
	//bank into the turn (turning left, yaw going up, rolls negative as the old flight) ...
	float rollTarget = -AngleSubtract(p_veh->m_vOrientation[YAW], p_veh->m_vPrevOrientation[YAW]) / dt / turnRate
		* rollLimit * FIGHTER_ARCADE_TURN_BANK;
	//... and roll with the strafe keys (right = positive, as the old strafe bank)
	rollTarget += p_veh->m_ucmd.rightmove / 127.0f * rollLimit;
	if (rollTarget > rollLimit)
	{
		rollTarget = rollLimit;
	}
	else if (rollTarget < -rollLimit)
	{
		rollTarget = -rollLimit;
	}
	p_veh->m_vOrientation[ROLL] = FighterArcadeApproach(p_veh->m_vOrientation[ROLL], rollTarget, FIGHTER_ARCADE_ROLL_RATE,
		FIGHTER_ARCADE_TURN_GAIN, dt);
}
#endif

static qboolean FighterIsInSpace(const gentity_t* g_parent)
{
	if (g_parent
		&& g_parent->client
		&& g_parent->client->inSpaceIndex
		&& g_parent->client->inSpaceIndex < ENTITYNUM_WORLD)
	{
		return qtrue;
	}
	return qfalse;
}
#endif

static qboolean FighterOverValidLandingSurface(const Vehicle_t* p_veh)
{
	if (p_veh->m_LandTrace.fraction < 1.0f //ground present
		&& p_veh->m_LandTrace.plane.normal[2] >= MIN_LANDING_SLOPE) //flat enough
		//FIXME: also check for a certain surface flag ... "landing zones"?
	{
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean FighterIsLanded(const Vehicle_t* p_veh, playerState_t* parent_ps)
{
#else
qboolean FighterIsLanded(const Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#endif
	if (FighterOverValidLandingSurface(p_veh)
		&& !parent_ps->speed) //stopped
	{
#ifdef SP_GAME
		parent_ps->speed = 0;
#endif
		return qtrue;
	}
	return qfalse;
}

#ifdef _CGAME
static qboolean FighterIsLanding(Vehicle_t * p_veh, const playerState_t * parent_ps)
{
	if (FighterOverValidLandingSurface(p_veh)

		&& (p_veh->m_ucmd.forwardmove < 0 || p_veh->m_ucmd.upmove < 0) //decelerating or holding crouch button
		&& parent_ps->speed <= MIN_LANDING_SPEED)
		//going slow enough to start landing - was using p_veh->m_pVehicleInfo->speedIdle, but that's still too fast
	{
		return qtrue;
	}
	return qfalse;
}
#else
#ifdef SP_GAME
static qboolean FighterIsLanding(Vehicle_t * p_veh, playerState_t * parent_ps)
{
#else
static qboolean FighterIsLanding(Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#endif
	if (FighterOverValidLandingSurface(p_veh)
		&& p_veh->m_pVehicleInfo->Inhabited(p_veh) //has to have a driver in order to be capable of landing
		&& (p_veh->m_ucmd.forwardmove < 0 || p_veh->m_ucmd.upmove < 0) //decelerating or holding crouch button
		&& parent_ps->speed <= MIN_LANDING_SPEED)
		//going slow enough to start landing - was using p_veh->m_pVehicleInfo->speedIdle, but that's still too fast
	{
#ifdef SP_GAME
		parent_ps->speed = 0;
		return qtrue;
	}
	return qfalse;
}
#else
		return qtrue;
}
	return qfalse;
}
#endif
#endif

static qboolean FighterIsLaunching(Vehicle_t* p_veh, const playerState_t* parent_ps)
{
#ifndef _CGAME
	if (FighterOverValidLandingSurface(p_veh)

		&& p_veh->m_pVehicleInfo->Inhabited(p_veh) //has to have a driver in order to be capable of landing
		&& p_veh->m_ucmd.upmove > 0 //trying to take off
		&& parent_ps->speed <= 200.0f)
		//going slow enough to start landing - was using p_veh->m_pVehicleInfo->speedIdle, but that's still too fast
	{
#else
	if (FighterOverValidLandingSurface(p_veh)

		&& p_veh->m_ucmd.upmove > 0 //trying to take off
		&& parent_ps->speed <= 200.0f)
		//going slow enough to start landing - was using p_veh->m_pVehicleInfo->speedIdle, but that's still too fast
	{
#endif
		return qtrue;
	}
	return qfalse;
	}

static qboolean FighterSuspended(const Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#ifndef _CGAME
	if (!p_veh->m_pPilot //empty
		&& !parent_ps->speed //not moving
		&& p_veh->m_ucmd.forwardmove <= 0 //not trying to go forward for whatever reason
		&& p_veh->m_pParentEntity != NULL
		&& ((gentity_t*)p_veh->m_pParentEntity)->spawnflags & 2) //SUSPENDED spawnflag is on
	{
		return qtrue;
	}
#endif
	return qfalse;
}
//MP RULE - ALL PROCESSMOVECOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
// ProcessMoveCommands the Vehicle.
#define FIGHTER_MIN_TAKEOFF_FRACTION 0.7f

static void ProcessMoveCommands(Vehicle_t * p_veh)
{
	/************************************************************************************/
	/*	BEGIN	Here is where we move the vehicle (forward or back or whatever). BEGIN	*/
	/************************************************************************************/

	//Client sets ucmds and such for speed alterations
#ifdef SP_GAME
	float speedInc = 0.0f, speedIdleDec = 0.0f, speedIdle = 0.0f, speedIdleAccel = 0.0f, speedMin = 0.0f, speedMax = 0.0f;
#else
	float speedMax = 0.0f;
#endif
	bgEntity_t* parent = p_veh->m_pParentEntity;
#ifdef SP_GAME
	qboolean is_landing_or_launching = qfalse;
	int curTime = level.time;

	playerState_t* parent_ps = &parent->client->ps;
#else
	//this function should only be called from pmove.. if it gets called else where,
	//obviously this will explode.
	const int curTime = pm->cmd.serverTime;

	playerState_t* parent_ps = parent->playerState;
#endif

#ifdef SP_GAME
	if (HoverCar(p_veh))
	{
		HoverCarMove(p_veh, parent_ps);
		return;
	}
#endif

	if (parent_ps->hyperSpaceTime && curTime - parent_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//Going to Hyperspace
		//totally override movement
		const float time_frac = (float)(curTime - parent_ps->hyperSpaceTime) / HYPERSPACE_TIME;

		if (time_frac < HYPERSPACE_TELEPORT_FRAC)
		{
			//for first half, instantly jump to top speed!
			if (!(parent_ps->eFlags2 & EF2_HYPERSPACE))
			{
				//waiting to face the right direction, do nothing
				parent_ps->speed = 0.0f;
			}
			else
			{
				if (parent_ps->speed < HYPERSPACE_SPEED)
				{
#ifdef SP_GAME
					//just started hyperspace
					for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
					{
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
								p_veh->m_pParentEntity->currentOrigin, p_veh->m_pVehicleInfo->turboDuration,
								qtrue);
						}
					}
					// play the hyperspace sound once, when the jump starts (as MP does); it restarted every frame
					if (p_veh->m_pVehicleInfo->soundHyper)
					{
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundHyper);
					}
#elif defined(_CGAME)
					//just started hyperspace
					//MIKE: This is going to play the sound twice for the predicting client, I suggest using
					//a predicted event or only doing it game-side. -rich
					//G_EntitySound( ((gentity_t *)(p_veh->m_pParentEntity)), CHAN_LOCAL, p_veh->m_pVehicleInfo->soundHyper );
					trap->S_StartSound(NULL, pm->ps->clientNum, CHAN_LOCAL, p_veh->m_pVehicleInfo->soundHyper);
#endif
				}

				parent_ps->speed = HYPERSPACE_SPEED;
			}
		}
		else
		{
			//slow from top speed to 200...
			parent_ps->speed = 200.0f + (1.0f - time_frac) * (1.0f / HYPERSPACE_TELEPORT_FRAC) * (HYPERSPACE_SPEED -
				200.0f);
			//don't mess with acceleration, just pop to the high velocity
			if (VectorLength(parent_ps->velocity) < parent_ps->speed)
			{
				VectorScale(parent_ps->moveDir, parent_ps->speed, parent_ps->velocity);
			}
		}
		return;
	}
#ifdef SP_GAME
	//Not hyperspacing (any more). A ship that left the trigger before its teleport keeps the flag; clear it, or
	//its next jump would skip turning to face the jump direction.
	parent_ps->eFlags2 &= ~EF2_HYPERSPACE;
#endif

	if (p_veh->m_iDropTime >= curTime)
	{
		//no speed, just drop
		parent_ps->speed = 0.0f;
		parent_ps->gravity = 800;
		return;
	}

#ifdef SP_GAME
	is_landing_or_launching = static_cast<qboolean>(FighterIsLanding(p_veh, parent_ps) ||
		FighterIsLaunching(p_veh, parent_ps));
#else
	const qboolean is_landing_or_launching = FighterIsLanding(p_veh, parent_ps) || FighterIsLaunching(p_veh, parent_ps);
#endif

	// If we are hitting the ground, just allow the fighter to go up and down.
	if (is_landing_or_launching //going slow enough to start landing
		&& (p_veh->m_ucmd.forwardmove <= 0 || p_veh->m_LandTrace.fraction <= FIGHTER_MIN_TAKEOFF_FRACTION))
		//not trying to accelerate away already (or: you are trying to, but not high enough off the ground yet)
	{
		//FIXME: if start to move forward and fly over something low while still going relatively slow, you may try to land even though you don't mean to...
		//float fInvFrac = 1.0f - p_veh->m_LandTrace.fraction;

		if (p_veh->m_ucmd.upmove > 0)
		{
			if (parent_ps->velocity[2] <= 0 && p_veh->m_pVehicleInfo->soundTakeOff)
			{
#ifndef _CGAME
				//taking off for the first time
#ifdef SP_GAME
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTakeOff);
#else
				G_EntitySound((gentity_t*)p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTakeOff);
#endif
#endif
			}
			parent_ps->velocity[2] += p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
			// * ( /*fInvFrac **/ 1.5f );
		}
		else if (p_veh->m_ucmd.upmove < 0)
		{
			parent_ps->velocity[2] -= p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
			// * ( /*fInvFrac **/ 1.8f );
		}
		else if (p_veh->m_ucmd.forwardmove < 0)
		{
			if (p_veh->m_LandTrace.fraction != 0.0f)
			{
				parent_ps->velocity[2] -= p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
			}

			if (p_veh->m_LandTrace.fraction <= FIGHTER_MIN_TAKEOFF_FRACTION)
			{
				parent_ps->velocity[2] = PredictedAngularDecrement(p_veh->m_LandTrace.fraction,
					p_veh->m_fTimeModifier * 5.0f, parent_ps->velocity[2]);

				parent_ps->speed = 0;
			}
		}

		// Make sure they don't pitch as they near the ground.
		p_veh->m_vOrientation[PITCH] = PredictedAngularDecrement(0.7f, p_veh->m_fTimeModifier * 10.0f,
			p_veh->m_vOrientation[PITCH]);

		return;
	}

#ifdef SP_GAME
	// (The exhaust, and the turbo exhaust, are drawn by the cgame: CG_VehicleEffects.)

	//turbo: the jump button, as in MP (it used to want forward held as well)
	if (p_veh->m_pPilot &&
		(p_veh->m_ucmd.upmove > 0 && p_veh->m_pVehicleInfo->turboSpeed))
	{
#else
	if (p_veh->m_ucmd.upmove > 0 && p_veh->m_pVehicleInfo->turboSpeed)
	{
#endif
		if (curTime - p_veh->m_iTurboTime > p_veh->m_pVehicleInfo->turboRecharge)
		{
			p_veh->m_iTurboTime = curTime + p_veh->m_pVehicleInfo->turboDuration;

#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->iTurboStartFX)
			{
				for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
				{
					// Start The Turbo Fx Start
					//--------------------------
					G_PlayEffect(p_veh->m_pVehicleInfo->iTurboStartFX, p_veh->m_pParentEntity->playerModel,
						p_veh->m_iExhaustTag[i], p_veh->m_pParentEntity->s.number,
						p_veh->m_pParentEntity->currentOrigin);
				}
			}
			if (p_veh->m_pVehicleInfo->soundTurbo)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTurbo);
			}
			if (!(FighterArcade(p_veh) && BG_VehicleModern(p_veh)))
			{
				parent_ps->speed = p_veh->m_pVehicleInfo->turboSpeed; // Instantly Jump To Turbo Speed
			}
		}
	}
	speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
#elif defined(_CGAME)
	}
}
#else
			//NOTE: turbo sound can't be part of effect if effect is played on every muzzle!
			if (p_veh->m_pVehicleInfo->soundTurbo)
			{
				G_EntitySound((gentity_t*)p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTurbo);
			}
}
	}
#endif
	const qboolean arcade = FighterArcade(p_veh); // (2026-10-13)
#ifndef SP_GAME
	float speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
#endif
	if (arcade)
	{
		//quicker throttle response
		speedInc *= FIGHTER_ARCADE_ACCEL_SCALE;
	}

	if (curTime < p_veh->m_iTurboTime)
	{
		//going turbo speed
		speedMax = p_veh->m_pVehicleInfo->turboSpeed;
#ifdef SP_GAME
		//double our acceleration (responsive flight: 4 x acceleration)
		speedInc = arcade ? p_veh->m_pVehicleInfo->acceleration * FIGHTER_ARCADE_TURBO_ACCEL * p_veh->m_fTimeModifier
			: speedInc * 2.0f;
#else
		speedInc = p_veh->m_pVehicleInfo->acceleration * (arcade ? FIGHTER_ARCADE_TURBO_ACCEL : 2.0f) * p_veh->m_fTimeModifier;
#endif
		//force us to move forward
		p_veh->m_ucmd.forwardmove = 127;
		//add flag to let cgame know to draw the iTurboFX effect
		parent_ps->eFlags |= EF_JETPACK_ACTIVE;
	}
	else
	{
		//normal max speed
		speedMax = p_veh->m_pVehicleInfo->speedMax;
		if (parent_ps->eFlags & EF_JETPACK_ACTIVE)
		{
			//stop cgame from playing the turbo exhaust effect
			parent_ps->eFlags &= ~EF_JETPACK_ACTIVE;
		}
	}
#ifdef SP_GAME
	speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;
	speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	speedIdleAccel = p_veh->m_pVehicleInfo->accelIdle * p_veh->m_fTimeModifier;
	speedMin = p_veh->m_pVehicleInfo->speedMin;
#else
	float speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;
	const float speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	const float speedIdleAccel = p_veh->m_pVehicleInfo->accelIdle * p_veh->m_fTimeModifier;
	const float speedMin = p_veh->m_pVehicleInfo->speedMin;
#endif

	if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_HEAVY)
	{
		//engine has taken heavy damage
		speedMax *= 0.8f; //at 80% speed
	}
	else if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_BACK_LIGHT)
	{
		//engine has taken light damage
		speedMax *= 0.6f; //at 60% speed
	}

	if (p_veh->m_iRemovedSurfaces
		|| parent_ps->electrifyTime >= curTime)
	{
		//go out of control
		parent_ps->speed += speedInc;
#ifndef _CGAME
		//Why set forwardmove?  PMove code doesn't use it... does it?
		p_veh->m_ucmd.forwardmove = 127;
	}
	else if (FighterSuspended(p_veh, parent_ps))
	{
		parent_ps->speed = 0;
		p_veh->m_ucmd.forwardmove = 0;
	}
	else if (!p_veh->m_pVehicleInfo->Inhabited(p_veh)
		&& parent_ps->speed > 0)
	{
#endif
		//pilot jumped out while we were moving forward (not landing or landed) so just keep the throttle locked
		//Why set forwardmove?  PMove code doesn't use it... does it?
		p_veh->m_ucmd.forwardmove = 127;
	}
	else if ((parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0) && p_veh->m_LandTrace.fraction >= 0.05f)
	{
		if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
		{
			parent_ps->speed += speedInc;
			p_veh->m_ucmd.forwardmove = 127;
		}
		else if (p_veh->m_ucmd.forwardmove < 0 || p_veh->m_ucmd.upmove < 0)
		{
			//decelerating or braking
			if (p_veh->m_ucmd.upmove < 0)
			{
				//braking (trying to land?), slow down faster
				if (p_veh->m_ucmd.forwardmove)
				{
					//decelerator + brakes
					speedInc += p_veh->m_pVehicleInfo->braking;
					speedIdleDec += p_veh->m_pVehicleInfo->braking;
				}
				else
				{
					//just brakes
					speedInc = speedIdleDec = p_veh->m_pVehicleInfo->braking;
				}
			}
			if (parent_ps->speed > speedIdle)
			{
				parent_ps->speed -= speedInc;
			}
			else if (parent_ps->speed > speedMin)
			{
				if (FighterOverValidLandingSurface(p_veh))
				{
					//there's ground below us and we're trying to slow down, slow down faster
					parent_ps->speed -= speedInc;
				}
				else
				{
					parent_ps->speed -= speedIdleDec;
					if (parent_ps->speed < MIN_LANDING_SPEED)
					{
						//unless you can land, don't drop below the landing speed!!!  This way you can't come to a dead stop in mid-air
						parent_ps->speed = MIN_LANDING_SPEED;
					}
				}
			}
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->type == VH_FIGHTER && p_veh->m_pVehicleInfo->Inhabited(p_veh))
			{
#else
			if (p_veh->m_pVehicleInfo->type == VH_FIGHTER)
			{
#endif
				p_veh->m_ucmd.forwardmove = 127;
			}
			else if (speedMin >= 0)
			{
				p_veh->m_ucmd.forwardmove = 0;
			}
			}
		//else not accel, decel or braking
		else if (p_veh->m_pVehicleInfo->throttleSticks)
		{
			//we're using a throttle that sticks at current speed
			if (parent_ps->speed <= MIN_LANDING_SPEED)
			{
				//going less than landing speed
				if (FighterOverValidLandingSurface(p_veh))
				{
					//close to ground and not going very fast
					//slow to a stop if within landing height and not accel/decel/braking
					if (parent_ps->speed > 0)
					{
						//slow down
						parent_ps->speed -= speedIdleDec;
					}
					else if (parent_ps->speed < 0)
					{
						//going backwards, slow down
						parent_ps->speed += speedIdleDec;
					}
				}
				else
				{
					//not over a valid landing surf, but going too slow
					//speed up to idle speed if not over a valid landing surf and not accel/decel/braking
					if (parent_ps->speed < speedIdle)
					{
						parent_ps->speed += speedIdleAccel;
						if (parent_ps->speed > speedIdle)
						{
							parent_ps->speed = speedIdle;
						}
					}
				}
			}
		}
		else
		{
			//then speed up or slow down to idle speed
			//accelerate to cruising speed only, otherwise, just coast
			// If they've launched, apply some constant motion.
			if ((p_veh->m_LandTrace.fraction >= 1.0f //no ground
				|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE) //or can't land on ground below us
				&& speedIdle > 0)
			{
				//not above ground and have an idle speed
				//float fSpeed = p_veh->m_pParentEntity->client->ps.speed;
				if (parent_ps->speed < speedIdle)
				{
					parent_ps->speed += speedIdleAccel;
					if (parent_ps->speed > speedIdle)
					{
						parent_ps->speed = speedIdle;
					}
				}
				else if (parent_ps->speed > 0)
				{
					//slow down
					parent_ps->speed -= speedIdleDec;

					if (parent_ps->speed < speedIdle)
					{
						parent_ps->speed = speedIdle;
					}
				}
			}
			else //either close to ground or no idle speed
			{
				//slow to a stop if no idle speed or within landing height and not accel/decel/braking
				if (parent_ps->speed > 0)
				{
					//slow down
					parent_ps->speed -= speedIdleDec;
				}
				else if (parent_ps->speed < 0)
				{
					//going backwards, slow down
					parent_ps->speed += speedIdleDec;
				}
			}
		}
		}
	else
	{
		if (p_veh->m_ucmd.forwardmove < 0)
		{
			p_veh->m_ucmd.forwardmove = 0;
		}
		if (p_veh->m_ucmd.upmove < 0)
		{
			p_veh->m_ucmd.upmove = 0;
		}

#ifdef SP_GAME
		if (!p_veh->m_pVehicleInfo->strafePerc || !g_speederControlScheme->value && !p_veh->m_pParentEntity->s.number)
		{
			//if in a strafe-capable vehicle, clear strafing unless using alternate control scheme
			p_veh->m_ucmd.rightmove = 0;
		}
	}

	//STRAFING==============================================================================
	if (p_veh->m_pVehicleInfo->strafePerc

		&& p_veh->m_pVehicleInfo->Inhabited(p_veh) //has to have a driver in order to be capable of landing
		&& !p_veh->m_iRemovedSurfaces
		&& parent_ps->electrifyTime < curTime
		&& (p_veh->m_LandTrace.fraction >= 1.0f //no ground
			|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE //can't land here
			|| parent_ps->speed > MIN_LANDING_SPEED) //going too fast to land
		&& p_veh->m_ucmd.rightmove)
	{
#elif defined(_CGAME)
	}

	//STRAFING==============================================================================
	if (p_veh->m_pVehicleInfo->strafePerc

		&& !p_veh->m_iRemovedSurfaces
		&& parent_ps->electrifyTime < curTime
		&& parent_ps->vehTurnaroundTime < curTime
		&& (p_veh->m_LandTrace.fraction >= 1.0f //no ground
			|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE //can't land here
			|| parent_ps->speed > MIN_LANDING_SPEED) //going too fast to land
		&& p_veh->m_ucmd.rightmove)
	{
#else
	}

	//STRAFING==============================================================================
	if (p_veh->m_pVehicleInfo->strafePerc

		&& p_veh->m_pVehicleInfo->Inhabited(p_veh) //has to have a driver in order to be capable of landing
		&& !p_veh->m_iRemovedSurfaces
		&& parent_ps->electrifyTime < curTime
		&& parent_ps->vehTurnaroundTime < curTime
		&& (p_veh->m_LandTrace.fraction >= 1.0f //no ground
			|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE //can't land here
			|| parent_ps->speed > MIN_LANDING_SPEED) //going too fast to land
		&& p_veh->m_ucmd.rightmove)
	{
#endif
		//strafe
		vec3_t v_angles = { 0 }, v_right = { 0 };
		float strafeSpeed = p_veh->m_pVehicleInfo->strafePerc * speedMax * 5.0f;
		VectorCopy(p_veh->m_vOrientation, v_angles);
		v_angles[PITCH] = v_angles[ROLL] = 0;
		AngleVectors(v_angles, NULL, v_right, NULL);

		if (p_veh->m_ucmd.rightmove > 0)
		{
			//strafe right
			//FIXME: this will probably make it possible to cheat and
			//		go faster than max speed if you keep turning and strafing...
#ifdef SP_GAME
			if (p_veh->m_fStrafeTime > -MAX_STRAFE_TIME)
			{
#else
			if (parent_ps->hackingTime > -MAX_STRAFE_TIME)
			{
#endif
				//can strafe right for 2 seconds
				const float curStrafeSpeed = DotProduct(parent_ps->velocity, v_right);
				if (curStrafeSpeed > 0.0f)
				{
					//if > 0, already strafing right
					strafeSpeed -= curStrafeSpeed; //so it doesn't add up
				}
				if (strafeSpeed > 0)
				{
					VectorMA(parent_ps->velocity, strafeSpeed * p_veh->m_fTimeModifier, v_right, parent_ps->velocity);
				}
#ifdef SP_GAME
				p_veh->m_fStrafeTime -= 50 * p_veh->m_fTimeModifier;
			}
			}
		else
		{
			//strafe left
			if (p_veh->m_fStrafeTime < MAX_STRAFE_TIME)
			{
				//can strafe left for 2 seconds
				const float cur_strafe_speed = DotProduct(parent_ps->velocity, v_right);
				if (cur_strafe_speed < 0.0f)
				{
					//if < 0, already strafing left
					strafeSpeed += cur_strafe_speed; //so it doesn't add up
#else
				parent_ps->hackingTime -= 50 * p_veh->m_fTimeModifier;
				}
			}
		else
		{
			//strafe left
			if (parent_ps->hackingTime < MAX_STRAFE_TIME)
			{
				//can strafe left for 2 seconds
				const float curStrafeSpeed = DotProduct(parent_ps->velocity, v_right);
				if (curStrafeSpeed < 0.0f)
				{
					//if < 0, already strafing left
					strafeSpeed += curStrafeSpeed; //so it doesn't add up
#endif
				}
				if (strafeSpeed > 0)
				{
					VectorMA(parent_ps->velocity, -strafeSpeed * p_veh->m_fTimeModifier, v_right, parent_ps->velocity);
				}
#ifdef SP_GAME
				p_veh->m_fStrafeTime += 50 * p_veh->m_fTimeModifier;
#else
				parent_ps->hackingTime += 50 * p_veh->m_fTimeModifier;
#endif
			}
		}
		//strafing takes away from forward speed?  If so, strafePerc above should use speedMax
		//parent_ps->speed *= (1.0f-p_veh->m_pVehicleInfo->strafePerc);
		}
	else //if ( p_veh->m_fStrafeTime )
	{
#ifdef SP_GAME
		if (p_veh->m_fStrafeTime > 0)
		{
			p_veh->m_fStrafeTime -= 50 * p_veh->m_fTimeModifier;
			if (p_veh->m_fStrafeTime < 0)
			{
				p_veh->m_fStrafeTime = 0.0f;
			}
		}
		else if (p_veh->m_fStrafeTime < 0)
		{
			p_veh->m_fStrafeTime += 50 * p_veh->m_fTimeModifier;
			if (p_veh->m_fStrafeTime > 0)
			{
				p_veh->m_fStrafeTime = 0.0f;
#else
		if (parent_ps->hackingTime > 0)
		{
			parent_ps->hackingTime -= 50 * p_veh->m_fTimeModifier;
			if (parent_ps->hackingTime < 0)
			{
				parent_ps->hackingTime = 0.0f;
			}
		}
		else if (parent_ps->hackingTime < 0)
		{
			parent_ps->hackingTime += 50 * p_veh->m_fTimeModifier;
			if (parent_ps->hackingTime > 0)
			{
				parent_ps->hackingTime = 0.0f;
#endif
			}
		}
			}
	//STRAFING==============================================================================
	if (parent_ps->speed > speedMax && arcade && BG_VehicleModern(p_veh) && curTime >= p_veh->m_iTurboTime)
	{
		//(2026-12-12) after a boost: eases back to top speed (also into the engine damage's lower top speed) - with the
		//throttle held too, so this frame's push forward (speedInc, above) is taken back first
		float ease = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier * FIGHTER_MODERN_BOOST_EASE;
		if (p_veh->m_ucmd.forwardmove > 0)
		{
			ease += speedInc;
		}
#ifdef SP_GAME
		parent_ps->speed -= static_cast<int>(ease);
#else
		parent_ps->speed -= ease;
#endif
		if (parent_ps->speed < speedMax)
		{
			parent_ps->speed = speedMax;
		}
	}
	else if (parent_ps->speed > speedMax)
	{
		parent_ps->speed = speedMax;
	}
	else if (parent_ps->speed < speedMin)
	{
		parent_ps->speed = speedMin;
	}

#ifndef _CGAME
	if (p_veh->m_vOrientation[PITCH] * 0.1f > 10.0f)
	{
		//pitched downward, increase speed more and more based on our tilt
		if (FighterIsInSpace((gentity_t*)parent))
		{
			//in space, do nothing with speed base on pitch...
		}
		else
		{
			//really should only do this when on a planet
			float mult = p_veh->m_vOrientation[PITCH] * 0.1f;
			if (mult < 1.0f)
			{
				mult = 1.0f;
			}
			parent_ps->speed = PredictedAngularDecrement(mult, p_veh->m_fTimeModifier * 10.0f, parent_ps->speed);
		}
	}

	if (p_veh->m_iRemovedSurfaces || parent_ps->electrifyTime >= curTime)
	{
		//going down
		if (FighterIsInSpace((gentity_t*)parent))
		{
			//we're in a valid trigger_space brush
			//simulate randomness
			if (!(parent->s.number & 3))
			{
				//even multiple of 3, don't do anything
				parent_ps->gravity = 0;
			}
			else if (!(parent->s.number & 2))
			{
				//even multiple of 2, go up
				parent_ps->gravity = -500.0f;
				parent_ps->velocity[2] = 80.0f;
			}
			else
			{
				//odd number, go down
				parent_ps->gravity = 500.0f;
				parent_ps->velocity[2] = -80.0f;
			}
		}
		else
		{
			//over a planet
			parent_ps->gravity = 500.0f;
			parent_ps->velocity[2] = -80.0f;
		}
	}
	else if (FighterSuspended(p_veh, parent_ps))
	{
		parent_ps->gravity = 0;
	}
	else if ((!parent_ps->speed || parent_ps->speed < speedIdle) && p_veh->m_ucmd.upmove <= 0)
	{
		//slowing down or stopped and not trying to take off
		if (FighterIsInSpace((gentity_t*)parent))
		{
			//we're in space, stopping doesn't make us drift downward
			if (FighterOverValidLandingSurface(p_veh))
			{
				//well, there's something below us to land on, so go ahead and lower us down to it
				parent_ps->gravity = (speedIdle - parent_ps->speed) / 4;
			}
		}
		else
		{
			//over a planet
			parent_ps->gravity = (speedIdle - parent_ps->speed) / 4;
		}
	}
	else
	{
		parent_ps->gravity = 0;
	}
#else
	parent_ps->gravity = 0;
#endif

	/********************************************************************************/
	/*	END Here is where we move the vehicle (forward or back or whatever). END	*/
	/********************************************************************************/
		}

extern void BG_VehicleTurnRateForSpeed(const Vehicle_t * p_veh, float speed, float* mPitchOverride,
	float* mYawOverride);

#ifdef SP_GAME
static void FighterWingMalfunctionCheck(Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#else
static void FighterWingMalfunctionCheck(const Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#endif
	float mPitchOverride = 1.0f;
	float mYawOverride = 1.0f;
	BG_VehicleTurnRateForSpeed(p_veh, parent_ps->speed, &mPitchOverride, &mYawOverride);
	//check right wing damage
	if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_RIGHT_HEAVY)
	{
		//right wing has taken heavy damage
		p_veh->m_vOrientation[ROLL] += (sin(p_veh->m_ucmd.serverTime * 0.001) + 1.0f) * p_veh->m_fTimeModifier *
			mYawOverride * 50.0f;
	}
	else if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_RIGHT_LIGHT)
	{
		//right wing has taken light damage
		p_veh->m_vOrientation[ROLL] += (sin(p_veh->m_ucmd.serverTime * 0.001) + 1.0f) * p_veh->m_fTimeModifier *
			mYawOverride * 12.5f;
	}

	//check left wing damage
	if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_LEFT_HEAVY)
	{
		//left wing has taken heavy damage
		p_veh->m_vOrientation[ROLL] -= (sin(p_veh->m_ucmd.serverTime * 0.001) + 1.0f) * p_veh->m_fTimeModifier *
			mYawOverride * 50.0f;
	}
	else if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_LEFT_LIGHT)
	{
		//left wing has taken light damage
		p_veh->m_vOrientation[ROLL] -= (sin(p_veh->m_ucmd.serverTime * 0.001) + 1.0f) * p_veh->m_fTimeModifier *
			mYawOverride * 12.5f;
	}
}

#ifdef SP_GAME
static void FighterNoseMalfunctionCheck(Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#else
static void FighterNoseMalfunctionCheck(const Vehicle_t * p_veh, const playerState_t * parent_ps)
{
#endif
	float mPitchOverride = 1.0f;
	float mYawOverride = 1.0f;
	BG_VehicleTurnRateForSpeed(p_veh, parent_ps->speed, &mPitchOverride, &mYawOverride);
	//check nose damage
	if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_FRONT_HEAVY)
	{
		//nose has taken heavy damage
		//pitch up and down over time
		p_veh->m_vOrientation[PITCH] += sin(p_veh->m_ucmd.serverTime * 0.001) * p_veh->m_fTimeModifier * mPitchOverride *
			50.0f;
	}
	else if (parent_ps->brokenLimbs & 1 << SHIPSURF_DAMAGE_FRONT_LIGHT)
	{
		//nose has taken heavy damage
		//pitch up and down over time
		p_veh->m_vOrientation[PITCH] += sin(p_veh->m_ucmd.serverTime * 0.001) * p_veh->m_fTimeModifier * mPitchOverride *
			20.0f;
	}
}

#ifdef SP_GAME
static void FighterDamageRoutine(Vehicle_t * p_veh, const playerState_t * parent_ps,
	const playerState_t * rider_ps,
	const qboolean is_dead)
{
#else
static void FighterDamageRoutine(Vehicle_t * p_veh, bgEntity_t * parent, const playerState_t * parent_ps,
	const playerState_t * rider_ps,
	const qboolean is_dead)
{
#endif
	if (!p_veh->m_iRemovedSurfaces)
	{
		//still in one piece
		if (p_veh->m_pParentEntity && is_dead)
		{
			//death spiral
			p_veh->m_ucmd.upmove = 0;
			//FIXME: don't bias toward pitching down when not in space
			if (!(p_veh->m_pParentEntity->s.number % 3))
			{
				//NOT everyone should do this
				p_veh->m_vOrientation[PITCH] += p_veh->m_fTimeModifier;
				if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
				{
					if (p_veh->m_vOrientation[PITCH] > 60.0f)
					{
						p_veh->m_vOrientation[PITCH] = 60.0f;
					}
				}
			}
			else if (!(p_veh->m_pParentEntity->s.number % 2))
			{
				p_veh->m_vOrientation[PITCH] -= p_veh->m_fTimeModifier;
				if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
				{
					if (p_veh->m_vOrientation[PITCH] < -60.0f) // clamp the downward pitch (">" snapped any angle to -60)
					{
						p_veh->m_vOrientation[PITCH] = -60.0f;
					}
				}
			}
			if (p_veh->m_pParentEntity->s.number % 2)
			{
				p_veh->m_vOrientation[YAW] += p_veh->m_fTimeModifier;
				p_veh->m_vOrientation[ROLL] += p_veh->m_fTimeModifier * 4.0f;
			}
			else
			{
				p_veh->m_vOrientation[YAW] -= p_veh->m_fTimeModifier;
				p_veh->m_vOrientation[ROLL] -= p_veh->m_fTimeModifier * 4.0f;
			}
		}
		return;
	}

	//if we get into here we have at least one broken piece
	p_veh->m_ucmd.upmove = 0;

	//if you're off the ground and not suspended, pitch down
	//FIXME: not in space!
	if (p_veh->m_LandTrace.fraction >= 0.1f)
	{
		if (!FighterSuspended(p_veh, parent_ps))
		{
			//p_veh->m_ucmd.forwardmove = 0;
			//FIXME: don't bias towards pitching down when in space...
#ifdef SP_GAME
			if (!(p_veh->m_pParentEntity->s.number % 2))
			{
#else
			if (!(p_veh->m_pParentEntity->s.number % 3))
			{
#endif
				//NOT everyone should do this
				p_veh->m_vOrientation[PITCH] += p_veh->m_fTimeModifier;
				if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
				{
					if (p_veh->m_vOrientation[PITCH] > 60.0f)
					{
						p_veh->m_vOrientation[PITCH] = 60.0f;
					}
				}
			}
#ifdef SP_GAME
			else if (!(p_veh->m_pParentEntity->s.number % 3))
			{
#else
			else if (!(p_veh->m_pParentEntity->s.number % 4))
			{
#endif
				p_veh->m_vOrientation[PITCH] -= p_veh->m_fTimeModifier;
				if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
				{
					if (p_veh->m_vOrientation[PITCH] < -60.0f) // clamp the downward pitch (">" snapped any angle to -60)
					{
						p_veh->m_vOrientation[PITCH] = -60.0f;
					}
				}
			}
			//else: just keep going forward
			}
#ifndef _CGAME
			}
	if (p_veh->m_LandTrace.fraction < 1.0f)
	{
		//if you land at all when pieces of your ship are missing, then die
#ifdef SP_GAME
		auto targ = p_veh->m_pParentEntity;
#else
		gentity_t* targ = (gentity_t*)p_veh->m_pParentEntity;
#endif
		gentity_t* killer = targ;
		G_Damage(targ, killer, killer, vec3_origin, targ->client->ps.origin, 99999, DAMAGE_NO_ARMOR, MOD_SUICIDE);
#endif
	}

	if ((p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C ||
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D) &&
		(p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E ||
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F))
	{
		//wings on both side broken
		float factor = 2.0f;
		if (p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E &&
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F &&
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C &&
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D)
		{
			//all wings broken
			factor *= 2.0f;
		}

#ifdef SP_GAME
		if (!(p_veh->m_pParentEntity->s.number % 4) || !(p_veh->m_pParentEntity->s.number % 5))
		{
#else
		if (!(p_veh->m_pParentEntity->s.number % 2) || !(p_veh->m_pParentEntity->s.number % 6))
		{
#endif
			//won't yaw, so increase roll factor
			factor *= 4.0f;
		}

		p_veh->m_vOrientation[ROLL] += p_veh->m_fTimeModifier * factor; //do some spiraling
		}
	else if (p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C ||
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D)
	{
		//left wing broken
		float factor = 2.0f;
		if (p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C &&
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D)
		{
			//if both are broken..
			factor *= 2.0f;
		}

#ifdef SP_GAME
		if (!(p_veh->m_pParentEntity->s.number % 4) || !(p_veh->m_pParentEntity->s.number % 5))
		{
#else
		if (!(p_veh->m_pParentEntity->s.number % 2) || !(p_veh->m_pParentEntity->s.number % 6))
		{
#endif
			//won't yaw, so increase roll factor
			factor *= 4.0f;
		}

		p_veh->m_vOrientation[ROLL] += factor * p_veh->m_fTimeModifier;
		}
	else if (p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E ||
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F)
	{
		//right wing broken
		float factor = 2.0f;
		if (p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E &&
			p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F)
		{
			//if both are broken..
			factor *= 2.0f;
		}

#ifdef SP_GAME
		if (!(p_veh->m_pParentEntity->s.number % 4) || !(p_veh->m_pParentEntity->s.number % 5))
		{
#else
		if (!(p_veh->m_pParentEntity->s.number % 2) || !(p_veh->m_pParentEntity->s.number % 6))
		{
#endif
			//won't yaw, so increase roll factor
			factor *= 4.0f;
		}

		p_veh->m_vOrientation[ROLL] -= factor * p_veh->m_fTimeModifier;
		}
	}

#ifndef SP_GAME
void FighterYawAdjust(const Vehicle_t * p_veh, const playerState_t * rider_ps, const playerState_t * parent_ps)
{
	float angDif = AngleSubtract(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW]);

	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		const float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 0.8f; //magic number hackery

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
	}
}

void FighterPitchAdjust(const Vehicle_t * p_veh, const playerState_t * rider_ps, const playerState_t * parent_ps)
{
	float angDif = AngleSubtract(p_veh->m_vOrientation[PITCH], rider_ps->viewangles[PITCH]);

	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		const float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 0.8f; //magic number hackery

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
		p_veh->m_vOrientation[PITCH] = AngleNormalize360(
			p_veh->m_vOrientation[PITCH] - angDif * (p_veh->m_fTimeModifier * 0.2f));
	}
}

// (2026-10-13) responsive steering: the ship turns toward the pilot's aim at a fixed rate in deg/s (no easing lag, no
// slower turning at low speed), banks into the turn and rolls with the strafe keys / left stick, levelling out on release
static void FighterArcadeOrient(Vehicle_t * p_veh, const playerState_t * rider_ps, const qboolean canPitch, const qboolean canRoll)
{
	const float dt = FighterFrameSeconds(p_veh);
	const float turnRate = p_veh->m_pVehicleInfo->turningSpeed * SHR_CVAR(g_fighterTurnScale).value * FIGHTER_ARCADE_TURN_FACTOR;
	float rollLimit = p_veh->m_pVehicleInfo->rollLimit;

	if (dt <= 0.0f || turnRate <= 0.0f)
	{
		return;
	}

	p_veh->m_vOrientation[YAW] = FighterArcadeApproach(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW], turnRate,
		FIGHTER_ARCADE_TURN_GAIN, dt);
	if (canPitch)
	{
		p_veh->m_vOrientation[PITCH] = FighterArcadeApproach(p_veh->m_vOrientation[PITCH],
			AngleNormalize180(rider_ps->viewangles[PITCH]), turnRate, FIGHTER_ARCADE_TURN_GAIN, dt);
	}
	if (!canRoll)
	{
		return;
	}

	if (rollLimit < 0.0f)
	{
		//no limit
		rollLimit = 90.0f;
	}
	//bank into the turn (turning left, yaw going up, rolls negative as the old flight) ...
	float rollTarget = -AngleSubtract(p_veh->m_vOrientation[YAW], p_veh->m_vPrevOrientation[YAW]) / dt / turnRate
		* rollLimit * FIGHTER_ARCADE_TURN_BANK;
	//... and roll with the strafe keys (right = positive, as the old strafe bank)
	rollTarget += p_veh->m_ucmd.rightmove / 127.0f * rollLimit;
	if (rollTarget > rollLimit)
	{
		rollTarget = rollLimit;
	}
	else if (rollTarget < -rollLimit)
	{
		rollTarget = -rollLimit;
	}
	p_veh->m_vOrientation[ROLL] = FighterArcadeApproach(p_veh->m_vOrientation[ROLL], rollTarget, FIGHTER_ARCADE_ROLL_RATE,
		FIGHTER_ARCADE_TURN_GAIN, dt);
}
#endif

//MP RULE - ALL PROCESSORIENTCOMMANDS FUNCTIONS MUST BE BG-COMPATIBLE!!!
//If you really need to violate this rule for SP, then use ifdefs.
//By BG-compatible, I mean no use of game-specific data - ONLY use
//stuff available in the MP bgEntity (in SP, the bgEntity is #defined
//as a gentity, but the MP-compatible access restrictions are based
//on the bgEntity structure in the MP codebase) -rww
// ProcessOrientCommands the Vehicle.
static void ProcessOrientCommands(Vehicle_t * p_veh)
{
	/********************************************************************************/
	/*	BEGIN	Here is where make sure the vehicle is properly oriented.	BEGIN	*/
	/********************************************************************************/

	bgEntity_t* parent = p_veh->m_pParentEntity;
	playerState_t* parent_ps = NULL, * rider_ps = NULL;
	float angle_time_mod = 0.0f;
#ifdef SP_GAME
	constexpr float ground_fraction = 0.1f;
#elif !defined(_CGAME)
	const float ground_fraction = 0.1f;
#endif
	float cur_roll = 0.0f;
	qboolean is_dead = qfalse;
	qboolean is_landing_or_landed = qfalse;
	const qboolean arcade = FighterArcade(p_veh); // (2026-10-13)
#ifdef SP_GAME
	int curTime = level.time;

	gentity_t* rider = parent->owner;

	if (!rider || !rider->client)
	{
		rider = parent;
	}

	parent_ps = &parent->client->ps;
	rider_ps = &rider->client->ps;
	is_dead = static_cast<qboolean>(parent_ps->stats[STAT_HEALTH] <= 0);

#ifdef SP_GAME
	if (HoverCar(p_veh) && !is_dead)
	{
		HoverCarOrient(p_veh, parent_ps, rider_ps);
		return;
	}
#endif

	if (parent_ps->hyperSpaceTime
		&& curTime - parent_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//Going to Hyperspace
		VectorCopy(rider_ps->viewangles, p_veh->m_vOrientation);
		VectorCopy(rider_ps->viewangles, parent_ps->viewangles);
		return;
	}
#else
#ifdef _CGAME
	//FIXME: pass in ucmd?  Not sure if this is reliable...
	int curTime = pm->cmd.serverTime;
#else
	int curTime = level.time;
#endif

	const bgEntity_t* rider = NULL;
	if (parent->s.owner != ENTITYNUM_NONE)
	{
		rider = PM_BGEntForNum(parent->s.owner); //&g_entities[parent->r.ownerNum];
	}

	if (!rider)
	{
		rider = parent;
	}

	parent_ps = parent->playerState;
	rider_ps = rider->playerState;
	is_dead = (qboolean)((parent_ps->eFlags & EF_DEAD) != 0);

	if (parent_ps->hyperSpaceTime
		&& curTime - parent_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//Going to Hyperspace
		VectorCopy(rider_ps->viewangles, p_veh->m_vOrientation);
		VectorCopy(rider_ps->viewangles, parent_ps->viewangles);
		return;
	}
#endif

	if (p_veh->m_iDropTime >= curTime)
	{
		//you can only YAW during this
		parent_ps->viewangles[YAW] = p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
		return;
	}

	angle_time_mod = p_veh->m_fTimeModifier;

	if (is_dead || parent_ps->electrifyTime >= curTime ||
		p_veh->m_pVehicleInfo->surfDestruction &&
		p_veh->m_iRemovedSurfaces &&
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_C &&
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_D &&
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_E &&
		p_veh->m_iRemovedSurfaces & SHIPSURF_BROKEN_F)
	{
		//do some special stuff for when all the wings are torn off
#ifdef SP_GAME
		FighterDamageRoutine(p_veh, parent_ps, rider_ps, is_dead);
#else
		FighterDamageRoutine(p_veh, parent, parent_ps, rider_ps, is_dead);
#endif
		p_veh->m_vOrientation[ROLL] = AngleNormalize180(p_veh->m_vOrientation[ROLL]);
		return;
	}

	if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
	{
		p_veh->m_vOrientation[ROLL] = PredictedAngularDecrement(0.95f, angle_time_mod * 2.0f, p_veh->m_vOrientation[ROLL]);
	}

#ifdef SP_GAME
	is_landing_or_landed = static_cast<qboolean>(FighterIsLanding(p_veh, parent_ps) || FighterIsLanded(p_veh, parent_ps));
#else
	is_landing_or_landed = FighterIsLanding(p_veh, parent_ps) || FighterIsLanded(p_veh, parent_ps);
#endif

	if (!is_landing_or_landed)
	{
		//don't do this stuff while landed.. I guess. I don't want ships spinning in place, looks silly.
		int m = 0;

		FighterWingMalfunctionCheck(p_veh, parent_ps);

		while (m < 3)
		{
			const float a_vel_dif = p_veh->m_vFullAngleVelocity[m];

			if (a_vel_dif != 0.0f)
			{
				const float d_for_vel = a_vel_dif * 0.1f * p_veh->m_fTimeModifier;
				if (d_for_vel > 1.0f || d_for_vel < -1.0f)
				{
					p_veh->m_vOrientation[m] += d_for_vel;
					p_veh->m_vOrientation[m] = AngleNormalize180(p_veh->m_vOrientation[m]);
					if (m == PITCH)
					{
						//don't pitch downward into ground even more.
						if (p_veh->m_vOrientation[m] > 90.0f && p_veh->m_vOrientation[m] - d_for_vel < 90.0f)
						{
							p_veh->m_vOrientation[m] = 90.0f;
							p_veh->m_vFullAngleVelocity[m] = -p_veh->m_vFullAngleVelocity[m];
						}
#ifdef SP_GAME
					}
					if (rider_ps)
					{
						rider_ps->viewangles[m] = p_veh->m_vOrientation[m];
#endif
					}
					p_veh->m_vFullAngleVelocity[m] -= d_for_vel;
				}
				else
				{
					p_veh->m_vFullAngleVelocity[m] = 0.0f;
				}
			}

			m++;
		}
	}
	else
	{
		//clear decr/incr angles once landed.
		VectorClear(p_veh->m_vFullAngleVelocity);
	}

	cur_roll = p_veh->m_vOrientation[ROLL];

	// If we're landed, we shouldn't be able to do anything but take off.
	if (is_landing_or_landed //going slow enough to start landing
		&& !p_veh->m_iRemovedSurfaces
		&& parent_ps->electrifyTime < curTime) //not spiraling out of control
	{
		if (parent_ps->speed > 0.0f)
		{
			//Uh... what?  Why?
			if (p_veh->m_LandTrace.fraction < 0.3f)
			{
				p_veh->m_vOrientation[PITCH] = 0.0f;
			}
			else
			{
				p_veh->m_vOrientation[PITCH] = PredictedAngularDecrement(0.83f, angle_time_mod * 10.0f,
					p_veh->m_vOrientation[PITCH]);
			}
		}
		if (p_veh->m_LandTrace.fraction > 0.1f
			|| p_veh->m_LandTrace.plane.normal[2] < MIN_LANDING_SLOPE)
		{
			//off the ground, at least (or not on a valid landing surf)
			// Dampen the turn rate based on the current height.
			if (arcade)
			{
				//(2026-10-13) yaw only, at the responsive rate
				if (parent_ps->speed)
				{
					FighterArcadeOrient(p_veh, rider_ps, qfalse, qfalse);
				}
			}
			else
			{
#ifdef SP_GAME
				p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW]; //*p_veh->m_LandTrace.fraction;
			}
		}
	}
	else if ((p_veh->m_iRemovedSurfaces || parent_ps->electrifyTime >= curTime) //spiralling out of control
		&& (!(p_veh->m_pParentEntity->s.number % 4) || !(p_veh->m_pParentEntity->s.number % 5)))
	{
		//no yaw control
	}
	else if (p_veh->m_pPilot
		&& (p_veh->m_pPilot->s.number < MAX_CLIENTS || p_veh->m_pPilot->client) // the player or an NPC pilot (AI_Fighter.cpp)
		&& parent_ps->speed > 0.0f)
		//&& !( p_veh->m_ucmd.forwardmove > 0 && p_veh->m_LandTrace.fraction != 1.0f ) )
	{
		if (arcade)
		{
			//(SP: before the free pitch / roll below, which the player always has in a fighter here - the ship simply
			//copied the aim, slowed down at the mouse)
			//(2026-10-13) responsive flight: turn to the aim at a fixed rate, roll with the strafe keys
			// If we are not hitting the ground, allow the fighter to pitch (and roll) as the old flight.
			const auto canPitch = static_cast<qboolean>(!FighterOverValidLandingSurface(p_veh)
				|| parent_ps->speed > MIN_LANDING_SPEED);

			FighterArcadeOrient(p_veh, rider_ps, canPitch, canPitch);
			if (canPitch)
			{
				FighterNoseMalfunctionCheck(p_veh, parent_ps);
				cur_roll = p_veh->m_vOrientation[ROLL];
			}
		}
		else if (BG_UnrestrainedPitchRoll(rider_ps, p_veh))
		{
#else
				FighterYawAdjust(p_veh, rider_ps, parent_ps);
		}
	}
}
	else if ((p_veh->m_iRemovedSurfaces || parent_ps->electrifyTime >= curTime) //spiralling out of control
		&& (!(p_veh->m_pParentEntity->s.number % 2) || !(p_veh->m_pParentEntity->s.number % 6)))
	{
		//no yaw control
	}
	else if (p_veh->m_pPilot
		&& (p_veh->m_pPilot->s.number < MAX_CLIENTS || p_veh->m_pPilot->playerState) // a player or an NPC pilot (ai_fighter.c)
		&& parent_ps->speed > 0.0f)
		//&& !( p_veh->m_ucmd.forwardmove > 0 && p_veh->m_LandTrace.fraction != 1.0f ) )
	{
		if (BG_UnrestrainedPitchRoll(rider_ps, p_veh))
		{
#endif
			VectorCopy(rider_ps->viewangles, p_veh->m_vOrientation);
			VectorCopy(rider_ps->viewangles, parent_ps->viewangles);

			cur_roll = p_veh->m_vOrientation[ROLL];

			FighterNoseMalfunctionCheck(p_veh, parent_ps);
		}
#ifdef SP_GAME
		else
		{
			//Actual YAW
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
#else
		else if (arcade)
		{
			//(2026-10-13) responsive flight: turn to the aim at a fixed rate, roll with the strafe keys
			// If we are not hitting the ground, allow the fighter to pitch (and roll) as the old flight.
			const qboolean canPitch = (qboolean)(!FighterOverValidLandingSurface(p_veh)
				|| parent_ps->speed > MIN_LANDING_SPEED);

			FighterArcadeOrient(p_veh, rider_ps, canPitch, canPitch);
			if (canPitch)
			{
				FighterNoseMalfunctionCheck(p_veh, parent_ps);
				cur_roll = p_veh->m_vOrientation[ROLL];
			}
		}
		else
		{
			FighterYawAdjust(p_veh, rider_ps, parent_ps);
#endif

			// If we are not hitting the ground, allow the fighter to pitch up and down.
			if (!FighterOverValidLandingSurface(p_veh)
				|| parent_ps->speed > MIN_LANDING_SPEED)
			{
				float f_yaw_delta = 0.0f;

#ifdef SP_GAME
				p_veh->m_vOrientation[PITCH] = rider_ps->viewangles[PITCH];
#else
				FighterPitchAdjust(p_veh, rider_ps, parent_ps);
#endif

				FighterNoseMalfunctionCheck(p_veh, parent_ps);

				// Adjust the roll based on the turn amount and dampen it a little.
				f_yaw_delta = AngleSubtract(p_veh->m_vOrientation[YAW], p_veh->m_vPrevOrientation[YAW]);
				if (f_yaw_delta > 8.0f)
				{
					f_yaw_delta = 8.0f;
				}
				else if (f_yaw_delta < -8.0f)
				{
					f_yaw_delta = -8.0f;
				}
				cur_roll -= f_yaw_delta;

				cur_roll = PredictedAngularDecrement(0.93f, angle_time_mod * 2.0f, cur_roll);
				//cap it reasonably
				//NOTE: was hardcoded to 40.0f, now using extern data
				if (p_veh->m_pVehicleInfo->rollLimit != -1)
				{
					if (cur_roll > p_veh->m_pVehicleInfo->rollLimit)
					{
						cur_roll = p_veh->m_pVehicleInfo->rollLimit;
					}
					else if (cur_roll < -p_veh->m_pVehicleInfo->rollLimit)
					{
						cur_roll = -p_veh->m_pVehicleInfo->rollLimit;
					}
				}
			}
		}
		}

	// If you are directly impacting the ground, even out your pitch.
	if (is_landing_or_landed)
	{
		//only if capable of landing
		if (!is_dead
			&& parent_ps->electrifyTime < curTime
			&& (!p_veh->m_pVehicleInfo->surfDestruction || !p_veh->m_iRemovedSurfaces))
		{
			//not crashing or spiraling out of control...
			if (p_veh->m_vOrientation[PITCH] > 0)
			{
				p_veh->m_vOrientation[PITCH] = PredictedAngularDecrement(0.2f, angle_time_mod * 10.0f,
					p_veh->m_vOrientation[PITCH]);
			}
			else
			{
				p_veh->m_vOrientation[PITCH] = PredictedAngularDecrement(0.75f, angle_time_mod * 10.0f,
					p_veh->m_vOrientation[PITCH]);
#ifndef _CGAME
			}
		}
	}

	// If no one is in this vehicle and it's up in the sky, pitch it forward as it comes tumbling down.
	if (!p_veh->m_pVehicleInfo->Inhabited(p_veh)
		&& p_veh->m_LandTrace.fraction >= ground_fraction
		&& !FighterIsInSpace((gentity_t*)parent)
		&& !FighterSuspended(p_veh, parent_ps))
	{
		p_veh->m_ucmd.upmove = 0;
		p_veh->m_vOrientation[PITCH] += p_veh->m_fTimeModifier;
		if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
		{
			if (p_veh->m_vOrientation[PITCH] > 60.0f)
			{
				p_veh->m_vOrientation[PITCH] = 60.0f;
#endif
			}
		}
	}

	if (arcade)
	{
		//(2026-10-13) responsive flight: the roll is set already (or levels out as above); no yaw drift from the
		//roll, the ship follows the aim
		p_veh->m_vOrientation[ROLL] = cur_roll;
	}
#ifdef SP_GAME
	else if (!p_veh->m_fStrafeTime)
	{
#else
	else if (!parent_ps->hackingTime)
	{
#endif
		//use that roll
		p_veh->m_vOrientation[ROLL] = cur_roll;
		//NOTE: this seems really backwards...
		if (p_veh->m_vOrientation[ROLL])
		{
			//continually adjust the yaw based on the roll..
			if ((p_veh->m_iRemovedSurfaces || parent_ps->electrifyTime >= curTime) //spiralling out of control
#ifdef SP_GAME
				&& (!(p_veh->m_pParentEntity->s.number % 4) || !(p_veh->m_pParentEntity->s.number % 5)))
			{
#else
				&& (!(p_veh->m_pParentEntity->s.number % 2) || !(p_veh->m_pParentEntity->s.number % 6)))
			{
#endif
				//leave YAW alone
			}
			else
			{
				if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
				{
					p_veh->m_vOrientation[YAW] -= p_veh->m_vOrientation[ROLL] * 0.05f * p_veh->m_fTimeModifier;
				}
			}
			}
		}
	else
	{
		//add in strafing roll, banked the way it goes: a strafe to the left (m_ucmd.rightmove < 0) counts the
		//strafe time up, and a positive roll banks to the right (turning, cur_roll -= yaw delta, banks into the turn)
#ifdef SP_GAME
		const float strafe_roll = -p_veh->m_fStrafeTime / MAX_STRAFE_TIME * p_veh->m_pVehicleInfo->rollLimit;
#else
		const float strafe_roll = -parent_ps->hackingTime / MAX_STRAFE_TIME * p_veh->m_pVehicleInfo->rollLimit;
#endif
		//p_veh->m_pVehicleInfo->bankingSpeed*
		const float strafe_dif = AngleSubtract(strafe_roll, p_veh->m_vOrientation[ROLL]);
		p_veh->m_vOrientation[ROLL] += strafe_dif * 0.1f * p_veh->m_fTimeModifier;
		if (!BG_UnrestrainedPitchRoll(rider_ps, p_veh))
		{
			//cap it reasonably
			if (p_veh->m_pVehicleInfo->rollLimit != -1
				&& !p_veh->m_iRemovedSurfaces
				&& parent_ps->electrifyTime < curTime)
			{
				if (p_veh->m_vOrientation[ROLL] > p_veh->m_pVehicleInfo->rollLimit)
				{
					p_veh->m_vOrientation[ROLL] = p_veh->m_pVehicleInfo->rollLimit;
				}
				else if (p_veh->m_vOrientation[ROLL] < -p_veh->m_pVehicleInfo->rollLimit)
				{
					p_veh->m_vOrientation[ROLL] = -p_veh->m_pVehicleInfo->rollLimit;
				}
			}
		}
	}

	if (p_veh->m_pVehicleInfo->surfDestruction)
	{
#ifdef SP_GAME
		FighterDamageRoutine(p_veh, parent_ps, rider_ps, is_dead);
#else
		FighterDamageRoutine(p_veh, parent, parent_ps, rider_ps, is_dead);
#endif
	}
	p_veh->m_vOrientation[ROLL] = AngleNormalize180(p_veh->m_vOrientation[ROLL]);
	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
	}

#ifdef _CGAME
void AttachRidersGeneric(const Vehicle_t * p_veh);
#else
#ifdef SP_GAME
extern void PM_SetAnim(const pmove_t * pm, int set_anim_parts, int anim, int set_anim_flags, int blend_time);
#endif

// This function makes sure that the vehicle is properly animated.
static void AnimateVehicle(Vehicle_t * p_veh)
{
	int anim = -1;
#ifdef SP_GAME
	constexpr int i_flags = SETANIM_FLAG_NORMAL;
	playerState_t* parent_ps = &p_veh->m_pParentEntity->client->ps;
#else
	const playerState_t* parent_ps = p_veh->m_pParentEntity->playerState;
#endif
	const int curTime = level.time;

#ifdef SP_GAME
	if (HoverCar(p_veh))
	{
		return; // no wings, no gear
	}
#endif
	if (parent_ps->hyperSpaceTime && curTime - parent_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//Going to Hyperspace
		//close the wings (FIXME: makes sense on X-Wing, not Shuttle?)
		if (p_veh->m_ulFlags & VEH_WINGSOPEN)
		{
			p_veh->m_ulFlags &= ~VEH_WINGSOPEN;
			anim = BOTH_WINGS_CLOSE;
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->soundfoilsclose)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundfoilsclose);
			}
#endif
		}
	}
	else
	{
		const qboolean is_landing = FighterIsLanding(p_veh, parent_ps);
		const qboolean is_landed = FighterIsLanded(p_veh, parent_ps);

		// if we're above launch height (way up in the air)...
		if (!is_landing && !is_landed)
		{
			if (!(p_veh->m_ulFlags & VEH_WINGSOPEN))
			{
				p_veh->m_ulFlags |= VEH_WINGSOPEN;
				p_veh->m_ulFlags &= ~VEH_GEARSOPEN;
				anim = BOTH_WINGS_OPEN;

#ifdef SP_GAME
				if (p_veh->m_pVehicleInfo->soundfoilsopen)
				{
					G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_BODY, p_veh->m_pVehicleInfo->soundfoilsopen);
				}
#endif
			}
		}
		// otherwise we're below launch height and still taking off.
		else
		{
			if ((p_veh->m_ucmd.forwardmove < 0 || p_veh->m_ucmd.upmove < 0 || is_landed)
				&& p_veh->m_LandTrace.fraction <= 0.4f
				&& p_veh->m_LandTrace.plane.normal[2] >= MIN_LANDING_SLOPE)
			{
#ifdef SP_GAME
				//already landed or trying to land and close to ground
				// Open gears.

				if (p_veh->m_ulFlags & VEH_WINGSOPEN)
				{
					p_veh->m_ulFlags &= ~VEH_WINGSOPEN;
					anim = BOTH_WINGS_CLOSE;
				}
#endif
				//already landed or trying to land and close to ground
				// Open gears.
				if (!(p_veh->m_ulFlags & VEH_GEARSOPEN))
				{
#ifdef SP_GAME
					if (p_veh->m_pVehicleInfo->soundLand && p_veh->m_pVehicleInfo->Inhabited(p_veh))
					{
						//just landed?
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundLand);
#else
					if (p_veh->m_pVehicleInfo->soundLand)
					{
						//just landed?
						G_EntitySound((gentity_t*)p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundLand);
#endif
					}
					p_veh->m_ulFlags |= VEH_GEARSOPEN;
					anim = BOTH_GEARS_OPEN;
					}
				}
			else
			{
				//trying to take off and almost halfway off the ground
				// Close gears (if they're open).
				if (p_veh->m_ulFlags & VEH_GEARSOPEN)
				{
					p_veh->m_ulFlags &= ~VEH_GEARSOPEN;
					anim = BOTH_GEARS_CLOSE;
#ifdef SP_GAME
					if (p_veh->m_pVehicleInfo->soundTakeOff)
					{
						//just landed?
						G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTakeOff);
					}
#endif
				}
				// If gears are closed, and we are below launch height, close the wings.
				else
				{
					if (p_veh->m_ulFlags & VEH_WINGSOPEN)
					{
						p_veh->m_ulFlags &= ~VEH_WINGSOPEN;
						anim = BOTH_WINGS_CLOSE;
#ifdef SP_GAME
						if (p_veh->m_pVehicleInfo->soundfoilsclose)
						{
							G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_BODY, p_veh->m_pVehicleInfo->soundfoilsclose);
						}
					}
				}
			}
			}
		}

	if (anim != -1)
	{
		constexpr int i_blend = 300;
		NPC_SetAnim(p_veh->m_pParentEntity, SETANIM_BOTH, anim, i_flags, i_blend);
#else
	}
	}
}
	}
	}

	if (anim != -1)
	{
		const int i_blend = SETANIM_FLAG_NORMAL;
		BG_SetAnim(p_veh->m_pParentEntity->playerState, bgAllAnims[p_veh->m_pParentEntity->localAnimIndex].anims, SETANIM_BOTH, anim, i_blend);
#endif
	}
	}

// This function makes sure that the rider's in this vehicle are properly animated.
static void AnimateRiders(Vehicle_t * p_veh)
{
#ifdef SP_GAME
	// in an open hover car the driver sits on the bench: riderAnim of the .veh file, BOTH_SIT1 without one
	if (!HoverCar(p_veh) || p_veh->m_pVehicleInfo->hideRider || !p_veh->m_pPilot || !p_veh->m_pPilot->client)
	{
		return;
	}
	const int anim = p_veh->m_pVehicleInfo->riderAnim > 0 ? p_veh->m_pVehicleInfo->riderAnim : BOTH_SIT1;
	if (p_veh->m_pPilot->client->ps.legsAnim != anim || p_veh->m_pPilot->client->ps.torsoAnim != anim
		|| p_veh->m_pPilot->client->ps.legsAnimTimer < 200)
	{
		NPC_SetAnim(p_veh->m_pPilot, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
	}
	p_veh->m_pPilot->client->ps.legsAnimTimer = p_veh->m_pPilot->client->ps.torsoAnimTimer = 1000;
#endif
}
#endif

void G_SetFighterVehicleFunctions(vehicleInfo_t * pVehInfo)
{
#ifndef _CGAME
	pVehInfo->AnimateVehicle = AnimateVehicle;
	pVehInfo->AnimateRiders = AnimateRiders;
	pVehInfo->Board = Board;
	pVehInfo->Eject = Eject;
	pVehInfo->Update = Update;
#endif
	pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
	pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifdef _CGAME
	pVehInfo->AttachRiders = AttachRidersGeneric;
#endif
}

// Create/Allocate a new Animal Vehicle (initializing it as well).
void G_CreateFighterNPC(Vehicle_t * *p_veh, const char* str_type)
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
	// Allocate the Vehicle.
	//these will remain on entities on the client once allocated because the pointer is
	//never stomped. on the server, however, when an ent is freed, the entity struct is
	//memset to 0, so this memory would be lost..
	G_AllocateVehicleObject(p_veh);
#endif
	memset(*p_veh, 0, sizeof(Vehicle_t));
#endif
	(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(str_type)];
}