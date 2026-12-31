#include "game/shr_names.h"

#ifdef _CGAME
#include "game/bg_public.h"
#include "game/bg_vehicles.h"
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
#include "game/wp_saber.h"
#include "game/bg_public.h"
#include "game/g_shared.h"
#include "game/weapons.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include "game/anims.h"

#define bgEntity_t gentity_t

#include "cgame/cg_local.h"

#include <cassert>
#include <cmath>
extern int PM_AnimLength(const int index, const animNumber_t anim);
#include <qcommon/q_platform.h>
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
#endif

// Update death sequence.
static void DeathUpdate(Vehicle_t* p_veh)
{
	if (level.time >= p_veh->m_iDieTime)
	{
		// If the vehicle is not empty.
		if (p_veh->m_pVehicleInfo->Inhabited(p_veh))
		{
			p_veh->m_pVehicleInfo->EjectAll(p_veh);
		}
		else
		{
			// Waste this sucker.
		}

		// Die now...
		/*		else
				{
					vec3_t	mins, maxs, bottom;
					trace_t	trace;

					if ( p_veh->m_pVehicleInfo->explodeFX )
					{
						G_PlayEffect( p_veh->m_pVehicleInfo->explodeFX, parent->currentOrigin );
						//trace down and place mark
						VectorCopy( parent->currentOrigin, bottom );
						bottom[2] -= 80;
						gi.trace( &trace, parent->currentOrigin, vec3_origin, vec3_origin, bottom, parent->s.number, CONTENTS_SOLID );
						if ( trace.fraction < 1.0f )
						{
							VectorCopy( trace.endpos, bottom );
							bottom[2] += 2;
							G_PlayEffect( "ships/ship_explosion_mark", trace.endpos );
						}
					}

					parent->takedamage = qfalse;//so we don't recursively damage ourselves
					if ( p_veh->m_pVehicleInfo->explosionRadius > 0 && p_veh->m_pVehicleInfo->explosionDamage > 0 )
					{
						VectorCopy( parent->mins, mins );
						mins[2] = -4;//to keep it off the ground a *little*
						VectorCopy( parent->maxs, maxs );
						VectorCopy( parent->currentOrigin, bottom );
						bottom[2] += parent->mins[2] - 32;
						gi.trace( &trace, parent->currentOrigin, mins, maxs, bottom, parent->s.number, CONTENTS_SOLID );
						G_RadiusDamage( trace.endpos, NULL, p_veh->m_pVehicleInfo->explosionDamage, p_veh->m_pVehicleInfo->explosionRadius, NULL, MOD_EXPLOSIVE );//FIXME: extern damage and radius or base on fuel
					}

					parent->e_ThinkFunc = thinkF_G_FreeEntity;
					parent->nextthink = level.time + FRAMETIME;
				}*/
	}
}

// Like a think or move command, this updates various vehicle properties.
static SHR_bool Update(Vehicle_t* p_veh, const usercmd_t* p_ucmd)
{
	return g_vehicleInfo[VEHICLE_BASE].Update(p_veh, p_ucmd);
}
#endif

// (2026-12-12) g_vehicleModernControls (SpeederNPC.cpp), an animal (tauntaun, bantha...) the player rides, as MP
// (codemp/game/AnimalNPC.c): the mouse moves the view (the camera) at its normal speed and the animal turns toward it at
// a rate that falls with speed, standing too; it eases into its top speed, brakes harder than it coasts and its boost
// climbs to its speed and eases back after it. The old: it took the view's yaw at once, the view was set back to it
// every frame (g_vehicles.cpp), the mouse at 27 % (the tauntaun's mouseYaw 0.006), and the boost jumped in one frame
// (2026-12-12) g_vehicleModernControls (SpeederNPC.c), an animal (tauntaun, bantha...) a player rides: it turns toward the
// view (the camera) at a rate that falls with speed - standing too (the old: not at all standing, a slow drift after the
// mouse when slow) - eases into its top speed, brakes harder than it coasts, its boost climbs to its speed and eases
// back after it (the old: both a jump in one frame), and the boost runs on the command time in the game as in the
// cgame (the old game used level.time: a prediction error)
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern float BG_VehApproachAngle(float cur, float target, float maxRate, float gain, float dt);
extern float BG_VehModernTurnRate(const Vehicle_t* p_veh, float speed, float topRate, float slowFactor);
extern void BG_VehModernThrottle(const Vehicle_t* p_veh, playerState_t* ps, float speedInc, float speedIdleDec,
	float speedIdle, float speedMin, qboolean boosting, float* speedMax);
#ifdef SP_GAME
constexpr float ANIMAL_MODERN_TURN_FACTOR = 32.0f; // deg/s at top speed per point of turningSpeed (the tauntaun's 5: 160 deg/s)
constexpr float ANIMAL_MODERN_SLOW_TURN = 1.5f; // x that standing or slow
constexpr float ANIMAL_MODERN_TURN_GAIN = 8.0f; // 1/s: the last degrees close smoothly
#else
#define ANIMAL_MODERN_TURN_FACTOR	32.0f	// deg/s at top speed per point of turningSpeed (the tauntaun's 5: 160 deg/s)
#define ANIMAL_MODERN_SLOW_TURN		1.5f	// x that standing or slow
#define ANIMAL_MODERN_TURN_GAIN		8.0f	// 1/s: the last degrees close smoothly
#endif

// a modern animal's turn rate (deg/s) at this speed - the turn keys and a controller's stick turn the view at it
float BG_AnimalModernTurnRate(const Vehicle_t* p_veh, const float speed)
{
	return BG_VehModernTurnRate(p_veh, speed, p_veh->m_pVehicleInfo->turningSpeed * ANIMAL_MODERN_TURN_FACTOR,
		ANIMAL_MODERN_SLOW_TURN);
}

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
	float speedInc = 0.0f, speedIdleDec = 0.0f, speedIdle = 0.0f, /*speedIdleAccel, */speedMin = 0.0f, speedMax = 0.0f;
	float fWalkSpeedMax = 0.0f;
	int curTime = 0;
	bgEntity_t* parent = p_veh->m_pParentEntity;
#ifdef SP_GAME
	playerState_t* parent_ps = &parent->client->ps;

	curTime = level.time;

	// Bucking so we can't do anything.
	if (p_veh->m_ulFlags & VEH_BUCKING || p_veh->m_ulFlags & VEH_FLYING || p_veh->m_ulFlags & VEH_CRASHING)
	{
		//#ifdef QAGAME //this was in Update above
		//		((gentity_t *)parent)->client->ps.speed = 0;
		//#endif
		parent_ps->speed = 0;
		return;
#else
	playerState_t* parent_ps = parent->playerState;

#ifdef _CGAME
	//FIXME: pass in ucmd?  Not sure if this is reliable...
	curTime = pm->cmd.serverTime;
#else
	curTime = level.time;
#endif
	const qboolean modern = BG_VehicleModern(p_veh);
	if (modern)
	{
		//(2026-12-12) the same clock in the game and in the cgame prediction (the command's time)
		curTime = p_veh->m_ucmd.serverTime;
#endif
	}
	speedIdleDec = p_veh->m_pVehicleInfo->decelIdle * p_veh->m_fTimeModifier;
	speedMax = p_veh->m_pVehicleInfo->speedMax;

	speedIdle = p_veh->m_pVehicleInfo->speedIdle;
	speedMin = p_veh->m_pVehicleInfo->speedMin;
#ifdef SP_GAME
	const qboolean modern = BG_VehicleModern(p_veh);
#endif

	if (p_veh->m_pPilot &&
		p_veh->m_ucmd.buttons & BUTTON_ALT_ATTACK && p_veh->m_pVehicleInfo->turboSpeed)
	{
		if (curTime - p_veh->m_iTurboTime > p_veh->m_pVehicleInfo->turboRecharge)
		{
			p_veh->m_iTurboTime = curTime + p_veh->m_pVehicleInfo->turboDuration;
#ifdef SP_GAME
			if (p_veh->m_pVehicleInfo->soundTurbo)
			{
				G_SoundIndexOnEnt(p_veh->m_pParentEntity, CHAN_AUTO, p_veh->m_pVehicleInfo->soundTurbo);
			}
#endif
			if (!modern)
			{
				parent_ps->speed = p_veh->m_pVehicleInfo->turboSpeed; // Instantly Jump To Turbo Speed
			}
		}
	}

	if (curTime < p_veh->m_iTurboTime)
	{
		speedMax = p_veh->m_pVehicleInfo->turboSpeed;
	}
	else
	{
		speedMax = p_veh->m_pVehicleInfo->speedMax;
	}

#ifdef SP_GAME
	if (!p_veh->m_pVehicleInfo->Inhabited(p_veh))
	{
#else
	if (!parent_ps->m_iVehicleNum)
	{
#endif
		//drifts to a stop
		speedInc = speedIdle * p_veh->m_fTimeModifier;
		VectorClear(parent_ps->moveDir);
		parent_ps->speed = 0;
	}
	else
	{
		speedInc = p_veh->m_pVehicleInfo->acceleration * p_veh->m_fTimeModifier;
	}

	if (parent_ps->speed || parent_ps->groundEntityNum == ENTITYNUM_NONE ||
		p_veh->m_ucmd.forwardmove || p_veh->m_ucmd.upmove > 0)
	{
		if (modern)
		{
			//(2026-12-12) g_vehicleModernControls
			BG_VehModernThrottle(p_veh, parent_ps, speedInc, speedIdleDec, speedIdle, speedMin,
				(qboolean)(curTime < p_veh->m_iTurboTime), &speedMax);
		}
		else if (p_veh->m_ucmd.forwardmove > 0 && speedInc)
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

		/*if ( !p_veh->m_pVehicleInfo->strafePerc
			|| (!g_speederControlScheme->value && !parent->s.number) )
		{//if in a strafe-capable vehicle, clear strafing unless using alternate control scheme
			p_veh->m_ucmd.rightmove = 0;
		}*/
	}

	fWalkSpeedMax = speedMax * 0.275f;
	if (curTime > p_veh->m_iTurboTime && p_veh->m_ucmd.buttons & BUTTON_WALKING && parent_ps->speed > fWalkSpeedMax)
	{
		parent_ps->speed = fWalkSpeedMax;
	}
	else if (parent_ps->speed > speedMax)
	{
		parent_ps->speed = speedMax;
	}
	else if (parent_ps->speed < speedMin)
	{
		parent_ps->speed = speedMin;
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
// ProcessOrientCommands the Vehicle.
static void ProcessOrientCommands(Vehicle_t * p_veh)
{
	/********************************************************************************/
	/*	BEGIN	Here is where make sure the vehicle is properly oriented.	BEGIN	*/
	/********************************************************************************/
	bgEntity_t* parent = p_veh->m_pParentEntity;

#ifdef SP_GAME
	playerState_t /**parent_ps, */* rider_ps = nullptr;

	gentity_t* rider = parent->owner;

	// Bucking so we can't do anything.
	if (p_veh->m_ulFlags & VEH_BUCKING || p_veh->m_ulFlags & VEH_FLYING || p_veh->m_ulFlags & VEH_CRASHING)
	{
		return;
	}

	if (!rider || !rider->client)
	{
		rider = parent;
	}

	rider_ps = &rider->client->ps;

	if (rider)
	{
		if (BG_VehicleModern(p_veh))
		{
			//(2026-12-12) g_vehicleModernControls: turns toward the view at a rate that falls with speed, standing too
			const float dt = p_veh->m_fTimeModifier / 60.0f;
			if (dt > 0.0f)
			{
				p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW], rider_ps->viewangles[YAW],
					BG_VehModernTurnRate(p_veh, static_cast<float>(parent->client->ps.speed),
						p_veh->m_pVehicleInfo->turningSpeed * ANIMAL_MODERN_TURN_FACTOR, ANIMAL_MODERN_SLOW_TURN),
					ANIMAL_MODERN_TURN_GAIN, dt);
			}
		}
		else
		{
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
		}
	}

	/*	speed = VectorLength( parent_ps->velocity );

		// If the player is the rider...
		if ( rider->s.number < MAX_CLIENTS )
		{//FIXME: use the vehicle's turning stat in this calc
			p_veh->m_vOrientation[YAW] = rider_ps->viewangles[YAW];
		}
		else
		{
			float turnSpeed = p_veh->m_pVehicleInfo->turningSpeed;
			if ( !p_veh->m_pVehicleInfo->turnWhenStopped
				&& !parent_ps->speed )//FIXME: or !p_veh->m_ucmd.forwardmove?
			{//can't turn when not moving
				//FIXME: or ramp up to max turnSpeed?
				turnSpeed = 0.0f;
			}
			if ( !rider || rider->NPC )
			{//help NPCs out some
				turnSpeed *= 2.0f;
				if ( parent->client->ps.speed > 200.0f )
				{
					turnSpeed += turnSpeed * parent_ps->speed/200.0f*0.05f;
				}
			}
			turnSpeed *= p_veh->m_fTimeModifier;

			//default control scheme: strafing turns, mouselook aims
			if ( p_veh->m_ucmd.rightmove < 0 )
			{
				p_veh->m_vOrientation[YAW] += turnSpeed;
			}
			else if ( p_veh->m_ucmd.rightmove > 0 )
			{
				p_veh->m_vOrientation[YAW] -= turnSpeed;
			}

			if ( p_veh->m_pVehicleInfo->malfunctionArmorLevel && p_veh->m_iArmor <= p_veh->m_pVehicleInfo->malfunctionArmorLevel )
			{//damaged badly
			}
		}*/

		/********************************************************************************/
		/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
		/********************************************************************************/
}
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

	if (rider && parent_ps && BG_VehicleModern(p_veh))
	{
		//(2026-12-12) g_vehicleModernControls: turns toward the view at a rate that falls with speed, standing too
		const float dt = p_veh->m_fTimeModifier / 60.0f;

		if (dt > 0.0f)
		{
			p_veh->m_vOrientation[YAW] = BG_VehApproachAngle(p_veh->m_vOrientation[YAW],
				rider->playerState->viewangles[YAW], BG_VehModernTurnRate(p_veh, parent_ps->speed,
					p_veh->m_pVehicleInfo->turningSpeed * ANIMAL_MODERN_TURN_FACTOR, ANIMAL_MODERN_SLOW_TURN),
				ANIMAL_MODERN_TURN_GAIN, dt);
		}
		return;
	}

	if (rider && rider->playerState)
	{
		const playerState_t* rider_ps = rider->playerState;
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
		}
	}

	/********************************************************************************/
	/*	END	Here is where make sure the vehicle is properly oriented.	END			*/
	/********************************************************************************/
	}
#endif

#ifndef _CGAME
// This function makes sure that the vehicle is properly animated.

static void AnimateVehicle(Vehicle_t * p_veh)
{
	animNumber_t Anim = BOTH_VT_IDLE;
	int iFlags = SETANIM_FLAG_NORMAL, iBlend = 300;
#endif
#ifdef SP_GAME
	auto pilot = p_veh->m_pPilot;
	auto parent = p_veh->m_pParentEntity;
	float fSpeedPercToMax = 0.0f;

	//pilotPS = (pilot)?(&pilot->client->ps):(0);
	//parent_ps = &parent->client->ps;
	// We're dead (boarding is reused here so I don't have to make another variable :-).
	if (parent->health <= 0)
	{
		if (p_veh->m_iBoarding != -999) // Animate the death just once!
		{
			p_veh->m_iBoarding = -999;
			iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			// FIXME! Why do you keep repeating over and over!!?!?!? Bastard!
			//Vehicle_SetAnim( parent, SETANIM_LEGS, BOTH_VT_DEATH1, iFlags, iBlend );
		}
#elif !defined(_CGAME)
	gentity_t* pilot = (gentity_t*)p_veh->m_pPilot;
	gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;

	// We're dead (boarding is reused here so I don't have to make another variable :-).
	if (parent->health <= 0)
	{
#endif
#ifndef _CGAME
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

	// If they're bucking, play the animation and leave...
	if (parent->client->ps.legsAnim == BOTH_VT_BUCK)
	{
		// Done with animation? Erase the flag.
		if (parent->client->ps.SHR_legsAnimTimer <= 0)
		{
			p_veh->m_ulFlags &= ~VEH_BUCKING;
		}
		else
		{
			return;
		}
	}
	else if (p_veh->m_ulFlags & VEH_BUCKING)
	{
		iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
		Anim = BOTH_VT_BUCK;
		iBlend = 500;
		Vehicle_SetAnim(parent, SETANIM_LEGS, BOTH_VT_BUCK, iFlags, iBlend);
		return;
	}

	// Boarding animation.
	if (p_veh->m_iBoarding != 0)
	{
		// We've just started boarding, set the amount of time it will take to finish boarding.
		if (p_veh->m_iBoarding < 0)
		{
#endif
#ifdef SP_GAME
			int iAnimLen = 0;
#endif

#ifndef _CGAME
			// Boarding from left...
			if (p_veh->m_iBoarding == -1)
			{
				Anim = BOTH_VT_MOUNT_L;
			}
			else if (p_veh->m_iBoarding == -2)
			{
				Anim = BOTH_VT_MOUNT_R;
			}
			else if (p_veh->m_iBoarding == -3)
			{
				Anim = BOTH_VT_MOUNT_B;
			}
#endif

#ifdef SP_GAME
			// Set the delay time (which happens to be the time it takes for the animation to complete).
			// NOTE: Here I made it so the delay is actually 70% (0.7f) of the animation time.
			iAnimLen = PM_AnimLength(parent->client->clientInfo.animFileIndex, Anim) * 0.7f;
#elif !defined(_CGAME)
			// Set the delay time (which happens to be the time it takes for the animation to complete).
			// NOTE: Here I made it so the delay is actually 70% (0.7f) of the animation time.
			const int iAnimLen = BG_AnimLength(parent->localAnimIndex, Anim) * 0.7f;
#endif
#ifndef _CGAME
			p_veh->m_iBoarding = level.time + iAnimLen;

			// Set the animation, which won't be interrupted until it's completed.
			// TODO: But what if he's killed? Should the animation remain persistant???
			iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

			Vehicle_SetAnim(parent, SETANIM_LEGS, Anim, iFlags, iBlend);
			if (pilot)
			{
				Vehicle_SetAnim(pilot, SETANIM_BOTH, Anim, iFlags, iBlend);
			}
			return;
		}
		// Otherwise we're done.
		if (p_veh->m_iBoarding <= level.time)
		{
			p_veh->m_iBoarding = 0;
		}
	}
#endif

#ifdef SP_GAME
	// Percentage of maximum speed relative to current speed.
	//float fSpeed = VectorLength( client->ps.velocity );
	fSpeedPercToMax = parent->client->ps.speed / p_veh->m_pVehicleInfo->speedMax;
#elif !defined(_CGAME)
	// Percentage of maximum speed relative to current speed.
	//float fSpeed = VectorLength( client->ps.velocity );
	const float fSpeedPercToMax = parent->client->ps.speed / p_veh->m_pVehicleInfo->speedMax;
#endif

#ifndef _CGAME
	// Going in reverse...
	if (fSpeedPercToMax < -0.01f)
	{
		Anim = BOTH_VT_WALK_REV;
		iBlend = 600;
	}
	else
	{
#endif
#ifdef SP_GAME
		const bool Turbo = fSpeedPercToMax > 0.0f && level.time < p_veh->m_iTurboTime;
		const bool Walking = fSpeedPercToMax > 0.0f && (p_veh->m_ucmd.buttons & BUTTON_WALKING || fSpeedPercToMax <=
			0.275f);
#elif !defined(_CGAME)
		const qboolean Turbo = fSpeedPercToMax > 0.0f && level.time < p_veh->m_iTurboTime;
		const qboolean Walking = fSpeedPercToMax > 0.0f && (p_veh->m_ucmd.buttons & BUTTON_WALKING || fSpeedPercToMax <=
			0.275f);
#endif
#ifndef _CGAME
		const SHR_bool Running = fSpeedPercToMax > 0.275f;

		// Remove Crashing Flag
		//----------------------
		p_veh->m_ulFlags &= ~VEH_CRASHING;

		if (Turbo)
		{
			// Kicked In Turbo
			iBlend = 50;
			iFlags = SETANIM_FLAG_OVERRIDE;
			Anim = BOTH_VT_TURBO;
		}
		else
		{
			// No Special Moves
			iBlend = 300;
			iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;
			Anim = Walking ? BOTH_VT_WALK_FWD : Running ? BOTH_VT_RUN_FWD : BOTH_VT_IDLE1;
		}
	}
	Vehicle_SetAnim(parent, SETANIM_LEGS, Anim, iFlags, iBlend);
	}

//rwwFIXMEFIXME: This is all going to have to be predicted I think, or it will feel awful
//and lagged
// This function makes sure that the rider's in this vehicle are properly animated.
static void AnimateRiders(Vehicle_t * p_veh)
{
	animNumber_t Anim = BOTH_VT_IDLE;
	int iFlags = 0, iBlend = 0;
#endif
#ifdef SP_GAME
	const auto pilot = p_veh->m_pPilot;
#elif !defined(_CGAME)
	gentity_t* pilot = (gentity_t*)p_veh->m_pPilot;
#endif
#ifndef _CGAME
	const gentity_t* parent = (gentity_t*)p_veh->m_pParentEntity;
#endif

#ifdef SP_GAME
	playerState_t* pilotPS = nullptr;
	float fSpeedPercToMax = 0.0f;

	pilotPS = &p_veh->m_pPilot->client->ps;
#elif !defined(_CGAME)
	const playerState_t* pilotPS = p_veh->m_pPilot->playerState;
#endif
#ifndef _CGAME
	//parent_ps = &p_veh->m_pParentEntity->client->ps;
	// Boarding animation.
	if (p_veh->m_iBoarding != 0)
	{
		return;
	}
#endif

#ifdef SP_GAME
	// Percentage of maximum speed relative to current speed.
	fSpeedPercToMax = parent->client->ps.speed / p_veh->m_pVehicleInfo->speedMax;

	/*	// Going in reverse...
		if ( fSpeedPercToMax < -0.01f )
		{
			Anim = BOTH_VT_WALK_REV;
			iBlend = 600;
			bool		HasWeapon	= ((pilotPS->weapon != WP_NONE) && (pilotPS->weapon != WP_MELEE));
			if (HasWeapon)
			{
				if (p_veh->m_pPilot->s.number<MAX_CLIENTS)
				{
					CG_ChangeWeapon(WP_NONE);
				}

				p_veh->m_pPilot->client->ps.weapon = WP_NONE;
				G_RemoveWeaponModels(p_veh->m_pPilot);
			}
		}
		else
	*/
	{
#elif !defined(_CGAME)
	// Percentage of maximum speed relative to current speed.

	// Going in reverse...
		{
			const float fSpeedPercToMax = parent->client->ps.speed / p_veh->m_pVehicleInfo->speedMax;
#endif
#ifndef _CGAME
			const SHR_bool HasWeapon = pilotPS->weapon != WP_NONE && pilotPS->weapon != WP_MELEE;
			const SHR_bool Attacking = HasWeapon && !!(p_veh->m_ucmd.buttons & BUTTON_ATTACK);
#endif
#ifdef SP_GAME
			bool Right = p_veh->m_ucmd.rightmove > 0;
			bool Left = p_veh->m_ucmd.rightmove < 0;
			const bool Turbo = fSpeedPercToMax > 0.0f && level.time < p_veh->m_iTurboTime;
			const bool Walking = fSpeedPercToMax > 0.0f && (p_veh->m_ucmd.buttons & BUTTON_WALKING || fSpeedPercToMax <=
				0.275f);
#elif !defined(_CGAME)
			qboolean Right = p_veh->m_ucmd.rightmove > 0;
			qboolean Left = p_veh->m_ucmd.rightmove < 0;
			const qboolean Turbo = fSpeedPercToMax > 0.0f && level.time < p_veh->m_iTurboTime;
			const qboolean Walking = fSpeedPercToMax > 0.0f && (p_veh->m_ucmd.buttons & BUTTON_WALKING || fSpeedPercToMax <=
				0.275f);
#endif
#ifndef _CGAME
			const SHR_bool Running = fSpeedPercToMax > 0.275f;
			EWeaponPose WeaponPose = WPOSE_NONE;

			// Remove Crashing Flag
			//----------------------
			p_veh->m_ulFlags &= ~VEH_CRASHING;
#endif

#ifdef SP_GAME
			// Put Away Saber When It Is Not Active
			//--------------------------------------
			if (HasWeapon &&
				(p_veh->m_pPilot->s.number >= MAX_CLIENTS || cg.weaponSelectTime + 500 < cg.time) &&
				(pilotPS->weapon == WP_SABER && (Turbo || !pilotPS->SaberActive())))
			{
				if (p_veh->m_pPilot->s.number < MAX_CLIENTS)
				{
					CG_ChangeWeapon(WP_NONE);
				}

				p_veh->m_pPilot->client->ps.weapon = WP_NONE;
				G_RemoveWeaponModels(p_veh->m_pPilot);
			}

			// Don't Interrupt Attack Anims
			//------------------------------
			if (pilotPS->torsoAnim >= BOTH_VT_ATL_S && pilotPS->torsoAnim <= BOTH_VT_ATF_G)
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
#elif !defined(_CGAME)
			// Put Away Saber When It Is Not Active
			//--------------------------------------

			// Don't Interrupt Attack Anims
			//------------------------------
			if (pilotPS->weaponTime > 0)
			{
				return;
			}

			// Compute The Weapon Pose
			//--------------------------
			if (pilotPS->weapon == WP_BLASTER ||
				pilotPS->weapon == WP_BATTLEDROID ||
				pilotPS->weapon == WP_THEFIRSTORDER ||
				pilotPS->weapon == WP_CLONECARBINE ||
				pilotPS->weapon == WP_REBELBLASTER ||
				pilotPS->weapon == WP_CLONERIFLE ||
				pilotPS->weapon == WP_CLONECOMMANDO ||
				pilotPS->weapon == WP_Z6_ROTARY_CANNON ||
				pilotPS->weapon == WP_REBELRIFLE)
			{
#endif
#ifndef _CGAME
				WeaponPose = WPOSE_BLASTER;
			}
			else if (pilotPS->weapon == WP_SABER)
			{
				if (p_veh->m_ulFlags & VEH_SABERINLEFTHAND && pilotPS->torsoAnim == BOTH_VT_ATL_TO_R_S)
				{
					p_veh->m_ulFlags &= ~VEH_SABERINLEFTHAND;
				}
				if (!(p_veh->m_ulFlags & VEH_SABERINLEFTHAND) && pilotPS->torsoAnim == BOTH_VT_ATR_TO_L_S)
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

				if (Turbo)
				{
#endif
#ifdef SP_GAME
					Right = true;
					Left = false;
#elif !defined(_CGAME)
					Right = qtrue;
					Left = qfalse;
#endif
#ifndef _CGAME
				}

				// Auto Aiming
				//===============================================
				if (!Left && !Right) // Allow player strafe keys to override
				{
#endif

#ifdef SP_GAME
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
#elif !defined(_CGAME)
					if (pilotPS->weapon == WP_SABER && !Left && !Right)
					{
#endif

#ifndef _CGAME
						Left = WeaponPose == WPOSE_SABERLEFT;
						Right = !Left;
					}
						}

				if (Left)
				{
					// Attack Left
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VT_ATL_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VT_ATL_S;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VT_ATR_TO_L_S;
						break;
					default: assert(0);
					}
				}
				else if (Right)
				{
					// Attack Right
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VT_ATR_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VT_ATL_TO_R_S;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VT_ATR_S;
						break;
					default: assert(0);
					}
				}
				else
				{
					// Attack Ahead
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VT_ATF_G;
						break;
					default: assert(0);
					}
				}
				}
			else if (Turbo)
			{
				// Kicked In Turbo
				iBlend = 50;
				iFlags = SETANIM_FLAG_OVERRIDE;
				Anim = BOTH_VT_TURBO;
			}
			else
			{
				// No Special Moves
				iBlend = 300;
				iFlags = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLDLESS;

				if (WeaponPose == WPOSE_NONE)
				{
					if (Walking)
					{
						Anim = BOTH_VT_WALK_FWD;
					}
					else if (Running)
					{
						Anim = BOTH_VT_RUN_FWD;
					}
					else
					{
						Anim = BOTH_VT_IDLE1; //(Q_irand(0,1)==0)?(BOTH_VT_IDLE):(BOTH_VT_IDLE1);
					}
				}
				else
				{
					switch (WeaponPose)
					{
					case WPOSE_BLASTER: Anim = BOTH_VT_IDLE_G;
						break;
					case WPOSE_SABERLEFT: Anim = BOTH_VT_IDLE_SL;
						break;
					case WPOSE_SABERRIGHT: Anim = BOTH_VT_IDLE_SR;
						break;
					default: assert(0);
					}
				}
			} // No Special Moves
			}

	Vehicle_SetAnim(pilot, SETANIM_BOTH, Anim, iFlags, iBlend);
			}
#else
						void AttachRidersGeneric(Vehicle_t * p_veh);
#endif

						//on the client this function will only set up the process command funcs
						void G_SetAnimalVehicleFunctions(vehicleInfo_t * pVehInfo)
						{
#ifndef _CGAME
							// Server‑side behaviour
							pVehInfo->AnimateVehicle = AnimateVehicle;
							pVehInfo->AnimateRiders = AnimateRiders;
							pVehInfo->DeathUpdate = DeathUpdate;
							pVehInfo->Update = Update;
#endif

							// Shared (server + client)
							pVehInfo->ProcessMoveCommands = ProcessMoveCommands;
							pVehInfo->ProcessOrientCommands = ProcessOrientCommands;

#ifdef _CGAME
							pVehInfo->AttachRiders = AttachRidersGeneric;
#endif
						}

						// Create/Allocate a new Animal Vehicle (initializing it as well).
						//this is a BG function too in MP so don't un-bg-compatibilify it -rww
						void G_CreateAnimalNPC(Vehicle_t * *p_veh, const char* str_animal_type)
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