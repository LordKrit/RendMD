#include "game/shr_names.h"

#ifdef _CGAME
#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>
#include "game/anims.h"
#include <qcommon/q_math.h>
#include "game/bg_weapons.h"
#include <string.h>
#else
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

//seems to be a compiler bug, it doesn't clean out the #ifdefs between dif-compiles
//or something, so the headers spew errors on these defs from the previous compile.
//this fixes that. -rww

#include "game/g_local.h"

#include "game/g_functions.h"
#include "game/g_vehicles.h"
#include <qcommon/q_platform.h>
#include "game/anims.h"

#define bgEntity_t gentity_t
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
#include "game/g_local.h"

#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>
#include "game/anims.h"
#include <qcommon/q_math.h>
#include "game/bg_weapons.h"
#include <string.h>
#endif

static void RegisterAssets(Vehicle_t* p_veh)
{
#ifndef SP_GAME
	//atst uses turret weapon
	RegisterItem(BG_FindItemForWeapon(WP_TURRET));
#endif
	//atst uses turret weapon
	// PUT SOMETHING HERE...
	//call the standard RegisterAssets now
	g_vehicleInfo[VEHICLE_BASE].RegisterAssets(p_veh);
}

// Like a think or move command, this updates various vehicle properties.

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

#ifdef SP_GAME
constexpr float WALKER_MODERN_TURN_FACTOR = 24.0f; // deg/s per point of turningSpeed (the AT-ST's 5: 120 deg/s, MP's old peak)
constexpr float WALKER_MODERN_TURN_GAIN = 10.0f; // 1/s: the last degrees close smoothly

// a modern walker's turn rate (deg/s) - the turn keys and a controller's stick turn the view at it (SpeederNPC.cpp)
float BG_WalkerModernTurnRate(const Vehicle_t* p_veh)
{
	return p_veh->m_pVehicleInfo->turningSpeed * WALKER_MODERN_TURN_FACTOR;
}
#endif
#endif

// how far a modern walker's head is turned from its legs toward the pilot's view (deg, within lookYaw)
float BG_WalkerHeadYaw(const vehicleInfo_t* info, const float viewYaw, const float bodyYaw)
{
	const float look_yaw = info && info->lookYaw > 0.0f ? info->lookYaw : 0.0f;
	float dif = AngleSubtract(viewYaw, bodyYaw);

	if (dif > look_yaw)
	{
		dif = look_yaw;
	}
	else if (dif < -look_yaw)
	{
		dif = -look_yaw;
	}
	return dif;
}

#ifdef SP_GAME
static void WalkerModernYaw(Vehicle_t* p_veh, const playerState_t* rider_ps, const playerState_t* parent_ps)
{
	const float dt = p_veh->m_fTimeModifier / 60.0f;
	const float rate = p_veh->m_pVehicleInfo->turningSpeed * WALKER_MODERN_TURN_FACTOR;
	float target = rider_ps->viewangles[YAW];

	if (dt <= 0.0f || rate <= 0.0f || !parent_ps)
	{
		return;
	}
	if (!p_veh->m_pVehicleInfo->turnWhenStopped && abs(parent_ps->speed) < 1)
	{
		//standing: the head looks around, the legs turn only to keep the view within its reach
		const float head = BG_WalkerHeadYaw(p_veh->m_pVehicleInfo, target, p_veh->m_vOrientation[YAW]);

		target = AngleNormalize180(target - head);
	}
	p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], target, rate, WALKER_MODERN_TURN_GAIN,
		dt);
}
#else
// (2026-12-12) g_vehicleModernControls (SpeederNPC.c)
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern float BG_VehApproachAngle(float cur, float target, float maxRate, float gain, float dt);
extern void BG_VehModernThrottle(const Vehicle_t* p_veh, playerState_t* ps, float speedInc, float speedIdleDec,
	float speedIdle, float speedMin, qboolean boosting, float* speedMax);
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
#ifdef SP_GAME
	/************************************************************************************/
	/*	BEGIN	Here is where we move the vehicle (forward or back or whatever). BEGIN	*/
	/************************************************************************************/

	//Client sets ucmds and such for speed alterations
	float speed_inc = 0.0f, speed_idle_dec = 0.0f, speed_idle = 0.0f, /*speedIdleAccel, */speed_min = 0.0f, speed_max = 0.0f;
	float fWalkSpeedMax = 0.0f;
#else
	/************************************************************************************/
	/*	BEGIN	Here is where we move the vehicle (forward or back or whatever). BEGIN	*/
	/************************************************************************************/

	// -------------------------------------------------------------------------
	// SAFETY CHECKS (Fixes C6011)
	// -------------------------------------------------------------------------
	if (!p_veh || !p_veh->m_pParentEntity || !p_veh->m_pParentEntity->playerState)
	{
		return; // Cannot process movement safely
	}
#endif
	bgEntity_t* parent = p_veh->m_pParentEntity;
#ifdef SP_GAME
	playerState_t* parent_ps = &parent->client->ps;

	speed_idle_dec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;
	speed_max = p_veh->m_pVehicleInfo->speedMax;

	speed_idle = p_veh->m_pVehicleInfo->speedIdle;
	speed_min = p_veh->m_pVehicleInfo->speedMin;

	if (!p_veh->m_pVehicleInfo->Inhabited(p_veh))
	{
#else
	playerState_t* parent_ps = parent->playerState;

	// -------------------------------------------------------------------------
	// Movement parameters
	// -------------------------------------------------------------------------
	float speed_inc = 0.0f;
	const float speed_idle_dec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;
	float speed_max = p_veh->m_pVehicleInfo->speedMax;

	const float speed_idle = p_veh->m_pVehicleInfo->speedIdle;
	const float speed_min = p_veh->m_pVehicleInfo->speedMin;

	// -------------------------------------------------------------------------
	// Acceleration logic
	// -------------------------------------------------------------------------
	if (!parent_ps->m_iVehicleNum)
	{
#endif
		//drifts to a stop
		speed_inc = speed_idle * p_veh->m_fTimeModifier;
		VectorClear(parent_ps->moveDir);
		parent_ps->speed = 0;
	}
	else
	{
		speed_inc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
	}

	// -------------------------------------------------------------------------
	// Movement input handling
	// -------------------------------------------------------------------------
	if (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0)
	{
		if (BG_VehicleModern(p_veh))
		{
			//(2026-12-12) g_vehicleModernControls: eases into its top speed, brakes harder than it coasts (SpeederNPC.cpp)
			BG_VehModernThrottle(p_veh, parent_ps, speed_inc, speed_idle_dec, speed_idle, speed_min, qfalse, NULL);
		}
		else if (p_veh->m_ucmd.forwardmove > 0 && speed_inc)
		{
			parent_ps->speed += speed_inc;
		}
		else if (p_veh->m_ucmd.forwardmove < 0)
		{
			if (parent_ps->speed > speed_idle)
			{
				parent_ps->speed -= speed_inc;
			}
			else if (parent_ps->speed > speed_min)
			{
				parent_ps->speed -= speed_idle_dec;
			}
		}
		// No input, so coast to stop.
		else if (parent_ps->speed > 0.0f)
		{
			parent_ps->speed -= speed_idle_dec;
			if (parent_ps->speed < 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
		}
		else if (parent_ps->speed < 0.0f)
		{
			parent_ps->speed += speed_idle_dec;
			if (parent_ps->speed > 0.0f)
			{
				parent_ps->speed = 0.0f;
			}
		}
	}
	else
	{
		// No movement input → clamp negative movement
		if (p_veh->m_ucmd.forwardmove < 0)
		{
			p_veh->m_ucmd.forwardmove = 0;
		}
		if (p_veh->m_ucmd.upmove < 0)
		{
			p_veh->m_ucmd.upmove = 0;
		}

		p_veh->m_ucmd.rightmove = 0;
	}

#ifdef SP_GAME
	fWalkSpeedMax = speed_max * 0.275f;
#else
	// -------------------------------------------------------------------------
	// Electrified slowdown
	// -------------------------------------------------------------------------
	if (parent_ps->electrifyTime > pm->cmd.serverTime)
	{
		speed_max *= 0.5f;
	}

	// -------------------------------------------------------------------------
	// Walking speed cap
	// -------------------------------------------------------------------------
	const float fWalkSpeedMax = speed_max * 0.275f;
#endif
	if ((p_veh->m_ucmd.buttons & BUTTON_WALKING) && parent_ps->speed > fWalkSpeedMax)
	{
		parent_ps->speed = fWalkSpeedMax;
	}
	else if (parent_ps->speed > speed_max)
	{
		parent_ps->speed = speed_max;
	}
	else if (parent_ps->speed < speed_min)
	{
		parent_ps->speed = speed_min;
#ifndef SP_GAME
	}

	// -------------------------------------------------------------------------
	// Dead players cannot move
	// -------------------------------------------------------------------------
	if (parent_ps->stats[STAT_HEALTH] <= 0)
	{
		parent_ps->speed = 0;
#endif
	}

	/********************************************************************************/
	/*	END Here is where we move the vehicle (forward or back or whatever). END	*/
	/********************************************************************************/
	}

#ifndef SP_GAME
// (2026-12-12) g_vehicleModernControls, a walker (the AT-ST) a player drives: the mouse moves the view (the camera) and
// the head with it as far as lookYaw left and right - the guns aim where it looks (BG_WalkerHeadYaw: the cgame and the
// game turn its "thoracic" bone, g_weapon.c aims by it) - and the legs turn toward the view at turningSpeed x
// WALKER_MODERN_TURN_FACTOR deg/s, standing too: with turnWhenStopped all the way, without it (the AT-ST) only as far
// as keeps the view within the head's reach. The old: the legs turned only while walking, faster the faster it walked,
// and the guns pointed where the legs did.
#define WALKER_MODERN_TURN_FACTOR	24.0f	// deg/s per point of turningSpeed (the AT-ST's 5: 120 deg/s, the old's peak)
#define WALKER_MODERN_TURN_GAIN		10.0f	// 1/s: the last degrees close smoothly

// a modern walker's turn rate (deg/s) - the turn keys and a controller's stick turn the view at it (SpeederNPC.c)
float BG_WalkerModernTurnRate(const Vehicle_t * p_veh)
{
	return p_veh->m_pVehicleInfo->turningSpeed * WALKER_MODERN_TURN_FACTOR;
}

static void WalkerModernYaw(Vehicle_t * p_veh, const playerState_t * rider_ps, const playerState_t * parent_ps)
{
	const float dt = p_veh->m_fTimeModifier / 60.0f;
	const float rate = p_veh->m_pVehicleInfo->turningSpeed * WALKER_MODERN_TURN_FACTOR;
	float target = rider_ps->viewangles[YAW];

	if (dt <= 0.0f || rate <= 0.0f || !parent_ps)
	{
		return;
	}
	if (!p_veh->m_pVehicleInfo->turnWhenStopped && fabsf(parent_ps->speed) < 1.0f)
	{
		//standing: the head looks around, the legs turn only to keep the view within its reach
		const float head = BG_WalkerHeadYaw(p_veh->m_pVehicleInfo, target, p_veh->m_vOrientation[YAW]);

		target = AngleNormalize180(target - head);
	}
	p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], target, rate, WALKER_MODERN_TURN_GAIN,
		dt);
}

static void WalkerYawAdjust(const Vehicle_t * p_veh, const playerState_t * rider_ps, const playerState_t * parent_ps)
{
	float angDif = AngleSubtract(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW]);

	if (parent_ps && parent_ps->speed)
	{
		float s = parent_ps->speed;
		const float maxDif = p_veh->m_pVehicleInfo->turningSpeed * 1.5f; //magic number hackery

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

#ifdef SP_GAME
	playerState_t* parent_ps = nullptr, * rider_ps = nullptr;

	gentity_t* rider = parent->owner;

	if (!rider || !rider->client)
	{
		rider = parent;
	}
	parent_ps = &parent->client->ps;
	rider_ps = &rider->client->ps;
#else
	const bgEntity_t* rider = NULL;
	if (parent->s.owner != ENTITYNUM_NONE)
	{
		rider = PM_BGEntForNum(parent->s.owner); //&g_entities[parent->r.ownerNum];
	}

	if (!rider)
	{
		rider = parent;
	}

	const playerState_t* parent_ps = parent->playerState;
	const playerState_t* rider_ps = rider->playerState;
#endif

	// If the player is the rider...
	if (rider->s.number < MAX_CLIENTS)
	{
		//FIXME: use the vehicle's turning stat in this calc
		if (BG_VehicleModern(p_veh))
		{
			//(2026-12-12) g_vehicleModernControls
			WalkerModernYaw(p_veh, rider_ps, parent_ps);
		}
		else
		{
#ifdef SP_GAME
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
#else
			WalkerYawAdjust(p_veh, rider_ps, parent_ps);
#endif
		}
		p_veh->m_vOrientation[PITCH] = rider_ps->viewangles[PITCH];
	}
	else
	{
		float turnSpeed = p_veh->m_pVehicleInfo->turningSpeed;
		if (!p_veh->m_pVehicleInfo->turnWhenStopped
			&& !parent_ps->speed) //FIXME: or !p_veh->m_ucmd.forwardmove?
		{
			//can't turn when not moving
			//FIXME: or ramp up to max turnSpeed?
			turnSpeed = 0.0f;
		}

#ifdef SP_GAME
		if (!rider || rider->NPC)
		{
			//help NPCs out some
			turnSpeed *= 2.0f;

			if (parent && parent->client->ps.speed > 200.0f)
			{
#else
		if (rider->s.eType == ET_NPC)
		{
			//help NPCs out some
			turnSpeed *= 2.0f;
			if (parent_ps->speed > 200.0f)
			{
#endif
				turnSpeed += turnSpeed * parent_ps->speed / 200.0f * 0.05f;
			}
		}
		turnSpeed *= p_veh->m_fTimeModifier;

		//default control scheme: strafing turns, mouse look aims
		if (p_veh->m_ucmd.rightmove < 0)
		{
			p_veh->m_vOrientation[YAW] += turnSpeed;
		}
		else if (p_veh->m_ucmd.rightmove > 0)
		{
			p_veh->m_vOrientation[YAW] -= turnSpeed;
		}

		if (p_veh->m_pVehicleInfo->malfunctionArmorLevel && p_veh->m_iArmor <= p_veh->m_pVehicleInfo->
			malfunctionArmorLevel)
		{
			//damaged badly
		}
			}

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
		}

#ifdef _CGAME
//rwwFIXMEFIXME: This is all going to have to be predicted I think, or it will feel awful
//and lagged
void AttachRidersGeneric(const Vehicle_t * p_veh);
#else
// This function makes sure that the vehicle is properly animated.
static void AnimateVehicle(Vehicle_t * p_veh)
{
	animNumber_t anim = FACE_TALK0;
	int i_flags = 0, i_blend = 0;
#ifdef SP_GAME
	auto parent = p_veh->m_pParentEntity;

	// We're dead (boarding is reused here so I don't have to make another variable :-).
	if (parent->health <= 0)
	{
		if (p_veh->m_iBoarding != -999) // Animate the death just once!
		{
			p_veh->m_iBoarding = -999;
			i_flags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			// FIXME! Why do you keep repeating over and over!!?!?!? Bastard!
			//Vehicle_SetAnim( parent, SETANIM_LEGS, BOTH_VT_DEATH1, iFlags, iBlend );
		}
#else
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	// We're dead (boarding is reused here so I don't have to make another variable :-).
	if (parent->health <= 0)
	{
#endif
		/*
		if ( p_veh->m_iBoarding != -999 )	// Animate the death just once!
		{
			p_veh->m_iBoarding = -999;
			iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			// FIXME! Why do you keep repeating over and over!!?!?!? Bastard!
			//Vehicle_SetAnim( parent, SETANIM_LEGS, BOTH_VT_DEATH1, iFlags, i_blend );
		}
		*/
		return;
	}

	// Following is redundant to g_vehicles.c
	//	if ( p_veh->m_iBoarding )
	//	{
	//		//we have no boarding anim
	//		if (p_veh->m_iBoarding < level.time)
	//		{ //we are on now
	//			p_veh->m_iBoarding = 0;
	//		}
	//		else
	//		{
	//			return;
	//		}
	//	}

	// Percentage of maximum speed relative to current speed.
	//float fSpeed = VectorLength( client->ps.velocity );
	const float f_speed_perc_to_max = parent->client->ps.speed / p_veh->m_pVehicleInfo->speedMax;

	// If we're moving...
	if (f_speed_perc_to_max > 0.0f) //fSpeedPercToMax >= 0.85f )
	{
		i_blend = 300;
		i_flags = SETANIM_FLAG_OVERRIDE;

		// NOTE: Mikes suggestion for fixing the stuttering walk (left/right) is to maintain the
		// current frame between animations. I have no clue how to do this and have to work on other
		// stuff so good luck to him :-p AReis

		// If we're walking (or our speed is less than .275%)...
		if (p_veh->m_ucmd.buttons & BUTTON_WALKING || f_speed_perc_to_max < 0.275f)
		{
			anim = BOTH_WALK1;
		}
		// otherwise we're running.
		else
		{
			anim = BOTH_RUN1;
		}
	}
	else
	{
		// Going in reverse...
		if (f_speed_perc_to_max < -0.018f)
		{
			// 2026-12-28: override, as when walking forward; the stand below is held for the length of its clip,
			// with a long idle the walker slid backwards without moving its legs
			i_flags = SETANIM_FLAG_OVERRIDE;
			anim = BOTH_WALKBACK1;
			i_blend = 500;
		}
		else
		{
			// Every once in a while buck or do a different idle...
			i_flags = SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD;
			i_blend = 600;
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->Inhabited(p_veh))
			{
#else
			if (parent->client->ps.m_iVehicleNum)
			{
#endif
				//occupant
				anim = BOTH_STAND1;
			}
			else
			{
				//wide open for you, baby
				anim = BOTH_STAND2;
			}
			}
		}

	Vehicle_SetAnim(parent, SETANIM_LEGS, anim, i_flags, i_blend);
	}
#endif

//rwwFIXMEFIXME: This is all going to have to be predicted I think, or it will feel awful
//and lagged
//on the client this function will only set up the process command funcs
void G_SetWalkerVehicleFunctions(vehicleInfo_t * pVehInfo)
{
#ifndef _CGAME
	pVehInfo->AnimateVehicle = AnimateVehicle;
	pVehInfo->Board = Board;
	pVehInfo->RegisterAssets = RegisterAssets;
#endif
	pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
	pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifdef _CGAME
	pVehInfo->AttachRiders = AttachRidersGeneric;
#endif
}

// Create/Allocate a new Animal Vehicle (initializing it as well).
//this is a BG function too in MP so don't un-bg-compatibilify it -rww
void G_CreateWalkerNPC(Vehicle_t * *p_veh, const char* str_animal_type)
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
	(*p_veh)->m_pVehicleInfo = &g_vehicleInfo[BG_VehicleGetIndex(str_animal_type)];
}