#include "game/shr_names.h"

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

#include "game/common_headers.h"
#endif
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

// bg_slidemove.c -- part of bg_pmove functionality
// game and cgame, NOT ui

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"

#ifdef SP_GAME
#include "game/g_vehicles.h"

extern qboolean PM_ClientImpact(const trace_t* trace, qboolean damage_self);

/*
==================
PM_SlideMove

Returns qtrue if the velocity was clipped in some way
==================
*/
constexpr auto MAX_CLIP_PLANES = 5;
extern qboolean PM_GroundSlideOkay(float z_normal);

qboolean PM_SlideMove(const float grav_mod)
{
#else
#ifdef _CGAME
#include "cgame/cg_local.h"
#else
#include "game/g_local.h"
#define SFB_STARTINSOLID 128 // an NPC's spawnflag (as b_local.h)
#endif
#include "game/bg_weapons.h"
#include "game/anims.h"
extern qboolean PM_GroundSlideOkay(const float z_normal);

#ifndef _CGAME
/*

input: origin, velocity, bounds, groundPlane, trace function

output: origin, velocity, impacts, stairup boolean

*/

//do vehicle impact stuff
// slight rearrangement by BTO (VV) so that we only have one namespace include
extern void G_FlyVehicleSurfaceDestruction(gentity_t * veh, const trace_t * trace, int magnitude, qboolean force); //g_vehicle.c
#endif

#define MAX_IMPACT_TURN_ANGLE 45.0f

static void PM_VehicleImpact(bgEntity_t * pEnt, trace_t * trace)
{
	if (!pEnt || !pEnt->m_pVehicle)
		return;
	// See if the vehicle has crashed into the ground.
	Vehicle_t* p_self_veh = pEnt->m_pVehicle;
	float magnitude = VectorLength(pm->ps->velocity) * p_self_veh->m_pVehicleInfo->mass / 50.0f;
	qboolean force_surf_destruction = qfalse;
#ifdef _CGAME
	if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) < 100.0f
		&& pm->ps->velocity[2] > -100.0f)
	{
		{
#else
	gentity_t* hit_ent = trace != NULL ? &g_entities[trace->entityNum] : NULL;

	if (!hit_ent ||
		p_self_veh && p_self_veh->m_pPilot &&
		hit_ent && hit_ent->s.eType == ET_MISSILE && hit_ent->inuse &&
		hit_ent->r.ownerNum == p_self_veh->m_pPilot->s.number
		)
	{
		return;
	}

	if (p_self_veh //I have a vehicle struct
		&& p_self_veh->m_iRemovedSurfaces) //vehicle has bits removed
	{
		//spiralling to our deaths, explode on any solid impact
		if (hit_ent->s.NPC_class == CLASS_VEHICLE)
		{
			//hit another vehicle, explode!
			//Give credit to whoever got me into this death spiral state
			G_DamageFromKiller((gentity_t*)pEnt, (gentity_t*)p_self_veh->m_pParentEntity, hit_ent, pm->ps->origin, 999999,
				DAMAGE_NO_ARMOR, MOD_COLLISION);
			return;
		}
		if (!VectorCompare(trace->plane.normal, vec3_origin)
			&& (trace->entityNum == ENTITYNUM_WORLD || hit_ent->r.bmodel))
		{
			//have a valid hit plane and we hit a solid brush
			vec3_t moveDir = { 0 };
			VectorCopy(pm->ps->velocity, moveDir);
			VectorNormalize(moveDir);
			const float impactDot = DotProduct(moveDir, trace->plane.normal);
			if (impactDot <= -0.7f) //hit rather head-on and hard
			{
				// Just DIE now
				G_DamageFromKiller((gentity_t*)pEnt, (gentity_t*)p_self_veh->m_pParentEntity, hit_ent, pm->ps->origin,
					999999, DAMAGE_NO_ARMOR, MOD_FALLING);
				return;
			}
		}
	}

	if (trace->entityNum < ENTITYNUM_WORLD
		&& hit_ent->s.eType == ET_MOVER
		&& hit_ent->s.apos.trType != TR_STATIONARY //rotating
		&& hit_ent->spawnflags & 16 //IMPACT
		&& Q_stricmp("func_rotating", hit_ent->classname) == 0)
	{
		//hit a func_rotating that is supposed to destroy anything it touches!
		//guarantee the hit will happen, thereby taking off a piece of the ship
		force_surf_destruction = qtrue;
	}
	else if (fabs(pm->ps->velocity[0]) + fabs(pm->ps->velocity[1]) < 100.0f
		&& pm->ps->velocity[2] > -100.0f)
	{
		//we're landing, we're cool
		if (hit_ent && (hit_ent->s.eType == ET_PLAYER || hit_ent->s.eType == ET_NPC) && p_self_veh->m_pVehicleInfo->type ==
			VH_FIGHTER)
		{
			//always smack players
		}
		else
		{
#endif
			return;
		}
	}
	if (p_self_veh &&
		(p_self_veh->m_pVehicleInfo->type == VH_SPEEDER || p_self_veh->m_pVehicleInfo->type == VH_FIGHTER) &&
		//this is kind of weird on tauntauns and atst's..
		(magnitude >= 100 || force_surf_destruction))
	{
		if (pEnt->m_pVehicle->m_iHitDebounce < pm->cmd.serverTime
			|| force_surf_destruction)
		{
#ifdef _CGAME
			//a bit of a hack, may conflict with getting shot, but...
			//FIXME: impact sound and effect should be gotten from g_vehicleInfo...?
			//FIXME: should pass in trace.endpos and trace.plane.normal
			bgEntity_t* hit_ent;
			vec3_t vehUp = { 0 };
#else
			vec3_t vehUp = { 0 };

			qboolean noDamage = qfalse;
#endif

			if (trace && !p_self_veh->m_iRemovedSurfaces && !force_surf_destruction)
			{
				qboolean turnFromImpact = qfalse, turnHitEnt = qfalse;
				float l = pm->ps->speed * 0.5f;
				vec3_t bounceDir = { 0 };
#ifdef _CGAME
				bgEntity_t* hit_ent = PM_BGEntForNum(trace->entityNum);
#endif
				if ((trace->entityNum == ENTITYNUM_WORLD || hit_ent->s.solid == SOLID_BMODEL) //bounce off any brush
					&& !VectorCompare(trace->plane.normal, vec3_origin)) //have a valid plane to bounce off of
				{
					//bounce off in the opposite direction of the impact
					if (p_self_veh->m_pVehicleInfo->type == VH_SPEEDER)
					{
						// (2026-12-14) not when it comes down on a floor it can drive on (DH: "every time I land I brake"): the
						// cut to speed * frametime all but stopped a swoop after every jump or bump; walls and steep slopes still do
						const float floor_normal = p_self_veh->m_pVehicleInfo->maxSlope > 0.0f
							? p_self_veh->m_pVehicleInfo->maxSlope
							: MIN_WALK_NORMAL;
						if (trace->plane.normal[2] < floor_normal)
						{
							pm->ps->speed *= pml.frametime;
						}
						VectorCopy(trace->plane.normal, bounceDir);
					}
					else if (trace->plane.normal[2] >= MIN_LANDING_SLOPE //flat enough to land on
						&& p_self_veh->m_LandTrace.fraction < 1.0f //ground present
						&& pm->ps->speed <= MIN_LANDING_SPEED)
					{
						//could land here, don't bounce off, in fact, return altogether!
						return;
					}
					else
					{
						if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
						{
							turnFromImpact = qtrue;
						}
						VectorCopy(trace->plane.normal, bounceDir);
					}
				}
				else if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
#ifdef _CGAME
					//check for impact with another fighter
					bgEntity_t* hit_ent = PM_BGEntForNum(trace->entityNum);
#endif
					if (hit_ent->s.NPC_class == CLASS_VEHICLE
						&& hit_ent->m_pVehicle
						&& hit_ent->m_pVehicle->m_pVehicleInfo
						&& hit_ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
					{
						//two vehicles hit each other, turn away from the impact
						turnFromImpact = qtrue;
						turnHitEnt = qtrue;
#ifdef _CGAME
						VectorSubtract(pm->ps->origin, hit_ent->s.origin, bounceDir);
#else
						VectorSubtract(pm->ps->origin, hit_ent->r.currentOrigin, bounceDir);
#endif
						VectorNormalize(bounceDir);
					}
				}
				if (turnFromImpact)
				{
					//bounce off impact surf and turn away
					vec3_t push_dir = { 0 }, turnAwayAngles = { 0 }, turnDelta = { 0 };
					vec3_t moveDir = { 0 };
					//bounce
					if (!turnHitEnt)
					{
						//hit wall
						VectorScale(bounceDir, pm->ps->speed * 0.25f / p_self_veh->m_pVehicleInfo->mass, push_dir);
					}
					else
					{
#ifdef _CGAME
						VectorScale(bounceDir, (pm->ps->speed + hit_ent->s.speed) * 0.5f, bounceDir);
#else
						//hit another fighter
						if (hit_ent->client)
						{
							VectorScale(bounceDir, (pm->ps->speed + hit_ent->client->ps.speed) * 0.5f, push_dir);
						}
						else
						{
							VectorScale(bounceDir, (pm->ps->speed + hit_ent->s.speed) * 0.5f, push_dir);
						}
#endif
						VectorScale(push_dir, l / p_self_veh->m_pVehicleInfo->mass, push_dir);
						VectorScale(push_dir, 0.1f, push_dir);
					}
					VectorNormalize2(pm->ps->velocity, moveDir);
					float bounce_dot = DotProduct(moveDir, bounceDir) * -1;
					if (bounce_dot < 0.1f)
					{
						bounce_dot = 0.1f;
					}
					VectorScale(push_dir, bounce_dot, push_dir);
					VectorAdd(pm->ps->velocity, push_dir, pm->ps->velocity);
					//turn
					float turn_divider = p_self_veh->m_pVehicleInfo->mass / 400.0f;
					if (turnHitEnt)
					{
						//don't turn as much when hit another ship
						turn_divider *= 4.0f;
					}
					if (turn_divider < 0.5f)
					{
						turn_divider = 0.5f;
					}
					float turn_strength = magnitude / 2000.0f;
					if (turn_strength < 0.1f)
					{
						turn_strength = 0.1f;
					}
					else if (turn_strength > 2.0f)
					{
						turn_strength = 2.0f;
					}
					//get the angles we are going to turn towards
					vectoangles(bounceDir, turnAwayAngles);
					//get the delta from our current angles to those new angles
					AnglesSubtract(turnAwayAngles, p_self_veh->m_vOrientation, turnDelta);
					//now do pitch
					if (!bounceDir[2])
					{
						//shouldn't be any pitch
					}
					else
					{
						float pitch_turn_strength = turn_strength * turnDelta[PITCH];
						if (pitch_turn_strength > MAX_IMPACT_TURN_ANGLE)
						{
							pitch_turn_strength = MAX_IMPACT_TURN_ANGLE;
						}
						else if (pitch_turn_strength < -MAX_IMPACT_TURN_ANGLE)
						{
							pitch_turn_strength = -MAX_IMPACT_TURN_ANGLE;
						}
						p_self_veh->m_vFullAngleVelocity[PITCH] = AngleNormalize180(
							p_self_veh->m_vOrientation[PITCH] + pitch_turn_strength / turn_divider * p_self_veh->
							m_fTimeModifier);
					}
					//now do yaw
					if (!bounceDir[0]
						&& !bounceDir[1])
					{
						//shouldn't be any yaw
					}
					else
					{
						float yaw_turn_strength = turn_strength * turnDelta[YAW];
						if (yaw_turn_strength > MAX_IMPACT_TURN_ANGLE)
						{
							yaw_turn_strength = MAX_IMPACT_TURN_ANGLE;
						}
						else if (yaw_turn_strength < -MAX_IMPACT_TURN_ANGLE)
						{
							yaw_turn_strength = -MAX_IMPACT_TURN_ANGLE;
						}
						p_self_veh->m_vFullAngleVelocity[ROLL] = AngleNormalize180(
							p_self_veh->m_vOrientation[ROLL] - yaw_turn_strength / turn_divider * p_self_veh->m_fTimeModifier);
					}
#ifdef _CGAME
				}
			}
			// it doesn't look bad though. could just use predicted events, but I'm too lazy.

			if (!trace)   // FIX: prevent NULL dereference
				return;

			hit_ent = PM_BGEntForNum(trace->entityNum);

			if (!hit_ent || hit_ent->s.owner != pEnt->s.number)
			{
#else
					if (turnHitEnt //make the other guy turn and get pushed
						&& hit_ent->client //must be a valid client
						&& !FighterIsLanded(hit_ent->m_pVehicle, &hit_ent->client->ps) //but not if landed
						&& !(hit_ent->spawnflags & 2)) //and not if suspended
					{
						l = hit_ent->client->ps.speed;
						//now bounce *them* away and turn them
						//flip the bounceDir
						VectorScale(bounceDir, -1, bounceDir);
						//do bounce
						VectorScale(bounceDir, (pm->ps->speed + l) * 0.5f, push_dir);
						VectorScale(push_dir, l * 0.5f / hit_ent->m_pVehicle->m_pVehicleInfo->mass, push_dir);
						VectorNormalize2(hit_ent->client->ps.velocity, moveDir);
						bounce_dot = DotProduct(moveDir, bounceDir) * -1;
						if (bounce_dot < 0.1f)
						{
							bounce_dot = 0.1f;
						}
						VectorScale(push_dir, bounce_dot, push_dir);
						VectorAdd(hit_ent->client->ps.velocity, push_dir, hit_ent->client->ps.velocity);
						//turn
						turn_divider = hit_ent->m_pVehicle->m_pVehicleInfo->mass / 400.0f;
						if (turnHitEnt)
						{
							//don't turn as much when hit another ship
							turn_divider *= 4.0f;
						}
						if (turn_divider < 0.5f)
						{
							turn_divider = 0.5f;
						}
						//get the angles we are going to turn towards
						vectoangles(bounceDir, turnAwayAngles);
						//get the delta from our current angles to those new angles
						AnglesSubtract(turnAwayAngles, hit_ent->m_pVehicle->m_vOrientation, turnDelta);
						//now do pitch
						if (!bounceDir[2])
						{
							//shouldn't be any pitch
						}
						else
						{
							float pitch_turn_strength = turn_strength * turnDelta[PITCH];
							if (pitch_turn_strength > MAX_IMPACT_TURN_ANGLE)
							{
								pitch_turn_strength = MAX_IMPACT_TURN_ANGLE;
							}
							else if (pitch_turn_strength < -MAX_IMPACT_TURN_ANGLE)
							{
								pitch_turn_strength = -MAX_IMPACT_TURN_ANGLE;
							}
							hit_ent->m_pVehicle->m_vFullAngleVelocity[PITCH] = AngleNormalize180(
								hit_ent->m_pVehicle->m_vOrientation[PITCH] + pitch_turn_strength / turn_divider * p_self_veh->
								m_fTimeModifier);
						}
						//now do yaw
						if (!bounceDir[0]
							&& !bounceDir[1])
						{
							//shouldn't be any yaw
						}
						else
						{
							float yaw_turn_strength = turn_strength * turnDelta[YAW];
							if (yaw_turn_strength > MAX_IMPACT_TURN_ANGLE)
							{
								yaw_turn_strength = MAX_IMPACT_TURN_ANGLE;
							}
							else if (yaw_turn_strength < -MAX_IMPACT_TURN_ANGLE)
							{
								yaw_turn_strength = -MAX_IMPACT_TURN_ANGLE;
							}
							hit_ent->m_pVehicle->m_vFullAngleVelocity[ROLL] = AngleNormalize180(
								hit_ent->m_pVehicle->m_vOrientation[ROLL] - yaw_turn_strength / turn_divider * p_self_veh->
								m_fTimeModifier);
						}
					}
			}
		}

			if (!hit_ent)
			{
				return;
			}
#endif
			// don't hit your own missiles!
			AngleVectors(p_self_veh->m_vOrientation, NULL, NULL, vehUp);
#ifndef _CGAME
			if (p_self_veh->m_pVehicleInfo->iImpactFX)
			{
				G_AddEvent((gentity_t*)pEnt, EV_PLAY_EFFECT_ID, p_self_veh->m_pVehicleInfo->iImpactFX);
			}
#endif
			pEnt->m_pVehicle->m_iHitDebounce = pm->cmd.serverTime + 200;
#ifdef _CGAME
			trap->FX_PlayEffectID(p_self_veh->m_pVehicleInfo->iImpactFX,
				pm->ps->origin, vehUp, -1, -1, qfalse);
#else
			magnitude /= p_self_veh->m_pVehicleInfo->toughness * 50.0f;

			if (hit_ent && (hit_ent->s.eType != ET_TERRAIN || !(hit_ent->spawnflags & 1) || p_self_veh->m_pVehicleInfo->type
				== VH_FIGHTER))
			{
				//don't damage the vehicle from terrain that doesn't want to damage vehicles
				gentity_t* killer = NULL;

				if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
					//increase the damage...
					float mult = p_self_veh->m_vOrientation[PITCH] * 0.1f;
					if (mult < 1.0f)
					{
						mult = 1.0f;
					}
					if (hit_ent->inuse && hit_ent->takedamage)
					{
						//if the other guy takes damage, don't hurt us a lot for ramming him
						//unless it's a vehicle, then we get 1.5 times damage
						if (hit_ent->s.eType == ET_NPC &&
							hit_ent->s.NPC_class == CLASS_VEHICLE &&
							hit_ent->m_pVehicle)
						{
							mult = 1.5f;
						}
						else
						{
							mult = 0.5f;
						}
					}

					magnitude *= mult;
				}
				p_self_veh->m_iLastImpactDmg = magnitude;
				//FIXME: what about proper death credit to the guy who shot you down?
				//FIXME: actually damage part of the ship that impacted?
				if (hit_ent->s.eType == ET_MISSILE) //missile
				{
					//FIX: NEVER do or take impact damage from a missile...
					noDamage = qtrue;
					if (hit_ent->s.eFlags & EF_JETPACK_ACTIVE && hit_ent->r.ownerNum < MAX_CLIENTS) //valid client owner
					{
						//I ran into a missile and died because of the impact, give credit to the missile's owner (PROBLEM: might this ever accidentally give improper credit to client 0?)
						killer = &g_entities[hit_ent->r.ownerNum];
					}
				}
				if (!noDamage)
				{
					G_Damage((gentity_t*)pEnt, hit_ent, killer != NULL ? killer : hit_ent, NULL, pm->ps->origin,
						magnitude * 5, DAMAGE_NO_ARMOR,
						hit_ent->s.NPC_class == CLASS_VEHICLE ? MOD_COLLISION : MOD_FALLING);
				}

				if (p_self_veh->m_pVehicleInfo->surfDestruction)
				{
					G_FlyVehicleSurfaceDestruction((gentity_t*)pEnt, trace, magnitude, force_surf_destruction);
				}
#endif

				p_self_veh->m_ulFlags |= VEH_CRASHING;
#ifndef _CGAME
			}

			if (hit_ent &&
				hit_ent->inuse &&
				hit_ent->takedamage)
			{
				//damage this guy because we hit him
				float pmult = 1.0f;
				gentity_t* attackEnt = NULL;

				if (hit_ent->s.eType == ET_PLAYER && hit_ent->s.number < MAX_CLIENTS ||
					hit_ent->s.eType == ET_NPC && hit_ent->s.NPC_class != CLASS_VEHICLE)
				{
					//probably a humanoid, or something
					if (p_self_veh->m_pVehicleInfo->type == VH_FIGHTER)
					{
						//player die good.. if me fighter
						pmult = 2000.0f;
					}
					else
					{
						pmult = 40.0f;
					}

					if (hit_ent->client &&
						BG_KnockDownable(&hit_ent->client->ps) &&
						G_CanBeEnemy((gentity_t*)pEnt, hit_ent))
					{
						//smash! The same as SP (DoImpact, g_active.cpp): throw them along the impact direction
						//and play the SP knockdown and getup.
						vec3_t push_dir = { 0 };
						float push = VectorNormalize2(pm->ps->velocity, push_dir) / 50.0f;

						if (hit_ent->s.number < MAX_CLIENTS)
						{
							// If a player was hit don't make it so bad...
							push *= 0.5f;
						}

						hit_ent->client->ps.otherKiller = pEnt->s.number;
						hit_ent->client->ps.otherKillerTime = pm->cmd.serverTime + 5000;
						hit_ent->client->ps.otherKillerDebounceTime = pm->cmd.serverTime + 100;
						hit_ent->client->otherKillerMOD = MOD_COLLISION;
						hit_ent->client->otherKillerVehWeapon = 0;
						hit_ent->client->otherKillerWeaponType = WP_NONE;

						if (!(hit_ent->flags & FL_NO_KNOCKBACK))
						{
							G_Throw(hit_ent, push_dir, push);
						}
						G_Knockdown(hit_ent, (gentity_t*)pEnt, push_dir, push, qtrue);
					}
				}

				if (p_self_veh->m_pPilot)
				{
					attackEnt = (gentity_t*)p_self_veh->m_pPilot;
				}
				else
				{
					attackEnt = (gentity_t*)pEnt;
				}

				int finalD = magnitude * pmult;
				if (finalD < 1)
				{
					finalD = 1;
				}
				if (!noDamage)
				{
					G_Damage(hit_ent, attackEnt, attackEnt, NULL, pm->ps->origin, finalD, 0,
						hit_ent->s.NPC_class == CLASS_VEHICLE ? MOD_COLLISION : MOD_FALLING);
				}
#endif
			}
	}
		}
	}

#ifndef _CGAME
/*
===============
qboolean PM_ClientImpact( trace_t *trace, qboolean damageSelf )

===============
*/
extern void Client_CheckImpactBBrush(gentity_t * self, gentity_t * other);

static qboolean PM_ClientImpact(const trace_t * trace, qboolean damageSelf)
{
	const int otherEntityNum = trace->entityNum;

	if (!pm_entSelf)
	{
		return qfalse;
	}

	if (otherEntityNum >= ENTITYNUM_WORLD)
	{
		if (bg_spMoves && otherEntityNum == ENTITYNUM_WORLD && pm->ps->clientNum < MAX_CLIENTS
			&& VectorLength(pm->ps->velocity) >= 100.0f && pm->ps->lastOnGround + 100 < level.time)
		{
			// a player who is thrown against a wall: the thump and the dust, as in SP (an NPC: G_NPCPmoveImpacts)
			DoImpact((gentity_t*)pm_entSelf, &g_entities[ENTITYNUM_WORLD], qfalse);
		}
		return qfalse;
	}

	const gentity_t* traceEnt = &g_entities[otherEntityNum];

	if (VectorLength(pm->ps->velocity) >= 100 && pm_entSelf->s.NPC_class != CLASS_VEHICLE && pm->ps->lastOnGround + 100
		< level.time)
	{
		Client_CheckImpactBBrush((gentity_t*)pm_entSelf, &g_entities[otherEntityNum]);
	}

	if (!traceEnt
		|| !(traceEnt->r.contents & pm->tracemask))
	{
		//it's dead or not in my way anymore, don't clip against it
		return qtrue;
	}

	return qfalse;
}
#endif

/*
==================
PM_SlideMove

Returns qtrue if the velocity was clipped in some way
==================
*/
#define	MAX_CLIP_PLANES	5

qboolean PM_SlideMove(const qboolean grav_mod)
{
#endif
	int bumpcount = 0;
	int numPlanes = 0;
	vec3_t normal = { 0 }, planes[MAX_CLIP_PLANES] = { 0 };
	vec3_t primal_velocity = { 0 };
	int i = 0;
	trace_t trace;
	vec3_t end_velocity = { 0 };
#ifdef SP_GAME
	qboolean damage_self = qfalse;
	int slide_move_contents = pm->tracemask;

	if (pm->ps->clientNum >= MAX_CLIENTS
		&& !PM_ControlledByPlayer())
	{
		//a non-player client, not an NPC under player control
		if (pml.walking //walking on the ground
			|| pm->ps->groundEntityNum != ENTITYNUM_NONE //in air
			&& PM_InSpecialJump(pm->ps->legsAnim) //in a special jump
			&& !(pm->ps->eFlags & EF_FORCE_GRIPPED) //not being gripped
			&& !(pm->ps->eFlags & EF_FORCE_GRASPED) //not being gripped
			&& !(pm->ps->pm_flags & PMF_TIME_KNOCKBACK)
			&& pm->gent
			&& pm->gent->forcePushTime < level.time) //not being pushed
		{
			//
			// If we're a vehicle, ignore this if we're being driven
			if (!pm->gent //not an game ent
				|| !pm->gent->client //not a client
				|| pm->gent->client->NPC_class != CLASS_VEHICLE //not a vehicle
				|| !pm->gent->m_pVehicle //no vehicle
				|| !pm->gent->m_pVehicle->m_pPilot //no pilot
				|| pm->gent->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS) //pilot is not the player
			{
				//then treat do not enter brushes as SOLID
				slide_move_contents |= CONTENTS_BOTCLIP;
			}
		}
	}

	constexpr int numbumps = 4;
#else
#ifndef _CGAME
	const qboolean damage_self = qtrue;
#endif
	const int numbumps = 4;
#endif

	VectorCopy(pm->ps->velocity, primal_velocity);
	VectorCopy(pm->ps->velocity, end_velocity);

	if (grav_mod)
	{
#ifdef SP_GAME
		if (!(pm->ps->eFlags & EF_FORCE_GRIPPED) && !(pm->ps->eFlags & EF_FORCE_DRAINED) && !(pm->ps->eFlags &
			EF_FORCE_GRASPED))
		{
			end_velocity[2] -= pm->ps->gravity * pml.frametime * grav_mod;
		}
#else
		end_velocity[2] -= pm->ps->gravity * pml.frametime;
#endif
		pm->ps->velocity[2] = (pm->ps->velocity[2] + end_velocity[2]) * 0.5;
		primal_velocity[2] = end_velocity[2];
		if (pml.groundPlane)
		{
			if (PM_GroundSlideOkay(pml.groundTrace.plane.normal[2]))
			{
				// slide along the ground plane
				PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.plane.normal,
					pm->ps->velocity, OVERCLIP);
			}
		}
	}

	float time_left = pml.frametime;

	// never turn against the ground plane
	if (pml.groundPlane)
	{
		numPlanes = 1;
		VectorCopy(pml.groundTrace.plane.normal, planes[0]);
		if (!PM_GroundSlideOkay(planes[0][2]))
		{
			planes[0][2] = 0;
			VectorNormalize(planes[0]);
		}
	}
	else
	{
		numPlanes = 0;
	}

	// never turn against original velocity
	VectorNormalize2(pm->ps->velocity, planes[numPlanes]);
	numPlanes++;

	for (bumpcount = 0; bumpcount < numbumps; bumpcount++)
	{
		vec3_t end = { 0 };
		// calculate position we are trying to move to
		VectorMA(pm->ps->origin, time_left, pm->ps->velocity, end);

		// see if we can make it there
#ifdef SP_GAME
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, slide_move_contents,
			static_cast<EG2_Collision>(0), 0);
		if (trace.contents & CONTENTS_BOTCLIP
			&& slide_move_contents & CONTENTS_BOTCLIP)
		{
			//hit a do not enter brush
			if (trace.allsolid || trace.startsolid) //inside the botclip
			{
				//crap, we're in a do not enter brush, take it out for the remainder of the traces and re-trace this one right now without it
				slide_move_contents &= ~CONTENTS_BOTCLIP;
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, slide_move_contents,
					static_cast<EG2_Collision>(0), 0);
			}
			else if (trace.plane.normal[2] > 0.0f)
			{
				//on top of a do not enter brush, it, just redo this one trace without it
				pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum,
					slide_move_contents & ~CONTENTS_BOTCLIP, static_cast<EG2_Collision>(0), 0);
			}
		}
#else
		pm->trace(&trace, pm->ps->origin, pm->mins, pm->maxs, end, pm->ps->clientNum, pm->tracemask);
#endif

		if (trace.allsolid)
		{
			// entity is completely trapped in another solid
			pm->ps->velocity[2] = 0; // don't build up falling damage, but allow sideways acceleration
			return qtrue;
		}

		if (trace.fraction > 0)
		{
			// actually covered some distance
			VectorCopy(trace.endpos, pm->ps->origin);
		}

		if (trace.fraction == 1)
		{
			break; // moved the entire distance
		}

		// save entity for contact
		PM_AddTouchEnt(trace.entityNum);

#ifdef SP_GAME
		//Hit it
		if (trace.surfaceFlags & SURF_NODAMAGE)
		{
			damage_self = qfalse;
		}
		else if (trace.entityNum == ENTITYNUM_WORLD && trace.plane.normal[2] > 0.5f)
		{
			//if we land on the ground, let falling damage do it's thing itself, otherwise do impact damage
			damage_self = qfalse;
		}
		else
		{
			damage_self = qtrue;
		}

		if (PM_ClientImpact(&trace, damage_self))
		{
			continue;
		}

		if (pm->gent->client &&
			pm->gent->client->NPC_class == CLASS_VEHICLE &&
			trace.plane.normal[2] < pm->gent->m_pVehicle->m_pVehicleInfo->maxSlope
			)
		{
			pm->ps->pm_flags |= PMF_BUMPED;
#else
		if (pm->ps->clientNum >= MAX_CLIENTS)
		{
			bgEntity_t* pEnt = pm_entSelf;

			if (pEnt && pEnt->s.eType == ET_NPC && pEnt->s.NPC_class == CLASS_VEHICLE &&
				pEnt->m_pVehicle)
			{
				//do vehicle impact stuff then
				PM_VehicleImpact(pEnt, &trace);
#ifndef _CGAME
			}
		}
		else
		{
			if (PM_ClientImpact(&trace, damage_self))
			{
				continue;
#endif
			}
#endif
		}

		time_left -= time_left * trace.fraction;

		if (numPlanes >= MAX_CLIP_PLANES)
		{
			// this shouldn't really happen
			VectorClear(pm->ps->velocity);
			return qtrue;
		}

		VectorCopy(trace.plane.normal, normal);

		if (!PM_GroundSlideOkay(normal[2]))
		{
			//wall-running
			//never push up off a sloped wall
			normal[2] = 0;
			VectorNormalize(normal);
		}

		//
		// if this is the same plane we hit before, nudge velocity
		// out along it, which fixes some epsilon issues with
		// non-axial planes
		//
		if (!(pm->ps->pm_flags & PMF_STUCK_TO_WALL))
		{
			//no sliding if stuck to wall!
			for (i = 0; i < numPlanes; i++)
			{
#ifdef SP_GAME
				if (DotProduct(normal, planes[i]) > 0.99)
				{
#else
				if (VectorCompare(normal, planes[i]))
				{
#endif
					//DotProduct( normal, planes[i] ) > 0.99 ) {
					VectorAdd(normal, pm->ps->velocity, pm->ps->velocity);
					break;
				}
				}
			if (i < numPlanes)
			{
				continue;
			}
			}
		VectorCopy(normal, planes[numPlanes]);
		numPlanes++;

		//
		// modify velocity so it parallels all of the clip planes
		//

		// find a plane that it enters
		for (i = 0; i < numPlanes; i++)
		{
			vec3_t end_clip_velocity = { 0 };
			vec3_t clip_velocity = { 0 };
			const float into = DotProduct(pm->ps->velocity, planes[i]);
			if (into >= 0.1)
			{
				continue; // move doesn't interact with the plane
			}

			// see how hard we are hitting things
			if (-into > pml.impactSpeed)
			{
				pml.impactSpeed = -into;
			}

			// slide along the plane
			PM_ClipVelocity(pm->ps->velocity, planes[i], clip_velocity, OVERCLIP);

			// slide along the plane
			PM_ClipVelocity(end_velocity, planes[i], end_clip_velocity, OVERCLIP);

			// see if there is a second plane that the new move enters
			for (int j = 0; j < numPlanes; j++)
			{
				vec3_t dir = { 0 };
				if (j == i)
				{
					continue;
				}
				if (DotProduct(clip_velocity, planes[j]) >= 0.1)
				{
					continue; // move doesn't interact with the plane
				}

				// try clipping the move to the plane
				PM_ClipVelocity(clip_velocity, planes[j], clip_velocity, OVERCLIP);
				PM_ClipVelocity(end_clip_velocity, planes[j], end_clip_velocity, OVERCLIP);

				// see if it goes back into the first clip plane
				if (DotProduct(clip_velocity, planes[i]) >= 0)
				{
					continue;
				}

				// slide the original velocity along the crease
				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				float d = DotProduct(dir, pm->ps->velocity);
				VectorScale(dir, d, clip_velocity);

				CrossProduct(planes[i], planes[j], dir);
				VectorNormalize(dir);
				d = DotProduct(dir, end_velocity);
				VectorScale(dir, d, end_clip_velocity);

				// see if there is a third plane the the new move enters
				for (int k = 0; k < numPlanes; k++)
				{
					if (k == i || k == j)
					{
						continue;
					}
					if (DotProduct(clip_velocity, planes[k]) >= 0.1)
					{
						continue; // move doesn't interact with the plane
					}

					// stop dead at a triple plane interaction
					VectorClear(pm->ps->velocity);
					return qtrue;
				}
			}

			// if we have fixed all interactions, try another move
			VectorCopy(clip_velocity, pm->ps->velocity);
			VectorCopy(end_clip_velocity, end_velocity);
			break;
		}
		}

	if (grav_mod)
	{
		VectorCopy(end_velocity, pm->ps->velocity);
	}

	// don't change velocity if in a timer (FIXME: is this correct?)
	if (pm->ps->pm_time)
	{
		VectorCopy(primal_velocity, pm->ps->velocity);
	}

#ifdef SP_GAME
	return static_cast<qboolean>(bumpcount != 0);
#else
	return bumpcount != 0;
#endif
		}

/*
==================
PM_StepSlideMove

==================
*/
#ifdef SP_GAME
void PM_StepSlideMove(float grav_mod)
{
#else
void PM_StepSlideMove(qboolean grav_mod)
{
#endif
	vec3_t start_o = { 0 }, start_v = { 0 };
	vec3_t down_o = { 0 }, down_v = { 0 };
#ifdef SP_GAME
	vec3_t slide_move = {}, step_up_move = {};
#endif
	trace_t trace;
	vec3_t up = { 0 }, down = { 0 };
	qboolean is_giant = qfalse;
#ifdef SP_GAME
	int step_size = STEPSIZE;
#else
	qboolean skip_step = qfalse;
#endif

	VectorCopy(pm->ps->origin, start_o);
	VectorCopy(pm->ps->velocity, start_v);

	if (PM_InReboundHold(pm->ps->legsAnim))
	{
		grav_mod = 0.0f;
	}

	if (PM_SlideMove(grav_mod) == 0)
	{
		return; // we got exactly where we wanted to go first try
	} //else Bumped into something, see if we can step over it

#ifdef SP_GAME
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_VEHICLE && pm->gent->m_pVehicle->
		m_pVehicleInfo->hoverHeight > 0)
	{
		//Hovering vehicles don't do steps
		//FIXME: maybe make hovering vehicles go up steps, but not down them?
		return;
	}

	if (pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_ATST || pm->gent->client->NPC_class == CLASS_RANCOR))
	{
		is_giant = qtrue;
		if (pm->gent->client->NPC_class == CLASS_RANCOR)
		{
			if (pm->gent->spawnflags & 1)
			{
				step_size = 64; //hack for Mutant Rancor stepping
			}
			else
			{
				step_size = 48; //hack for Rancor stepping
			}
		}
		else
		{
			step_size = 70; //hack for AT-ST stepping, slightly taller than a standing stormtrooper
		}
	}
	else if (pm->maxs[2] <= 0)
	{
		//short little guys can't go up steps... FIXME: just make this a flag for certain NPCs- especially ones that roll?
		step_size = 4;
	}

	//Q3Final addition...
	VectorCopy(start_o, down);
	down[2] -= step_size;
#else
	const bgEntity_t* pEnt = pm_entSelf;

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		if (pEnt && pEnt->s.NPC_class == CLASS_VEHICLE &&
			pEnt->m_pVehicle && pEnt->m_pVehicle->m_pVehicleInfo->hoverHeight > 0)
		{
			return;
		}
	}

	VectorCopy(start_o, down);
	down[2] -= STEPSIZE;
#endif
	SHR_PM_Trace(&trace, start_o, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);
	VectorSet(up, 0, 0, 1);
	// never step up when you still have up velocity
	if (pm->ps->velocity[2] > 0 && (trace.fraction == 1.0 ||
		DotProduct(trace.plane.normal, up) < 0.7))
	{
#ifdef SP_GAME
		return;
	}

	if (!pm->ps->velocity[0] && !pm->ps->velocity[1])
	{
#elif !defined(_CGAME)
		return;
	}

	if (pm->ps->clientNum >= MAX_CLIENTS && pm_entSelf->s.eType == ET_NPC && pm_entSelf->s.NPC_class != CLASS_VEHICLE
		&& pm->ps->pm_type != PM_DEAD && !pm->ps->velocity[0] && !pm->ps->velocity[1])
	{
#endif
		//All our velocity was cancelled sliding
		// (2026-12-23) as SP: a move that was stopped dead is over. The step up went on with it and lifted who only stood:
		// a rancor went up 56 units on the spot and fell down again. Not for bodies (their ragdoll leads them) and not for
		// vehicles, a client moves those itself as well
		return;
	}

	VectorCopy(pm->ps->origin, down_o);
	VectorCopy(pm->ps->velocity, down_v);

	VectorCopy(start_o, up);

#ifdef SP_GAME
	up[2] += step_size;
#else
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		// apply ground friction, even if on ladder
		if (pEnt &&
			(pEnt->s.NPC_class == CLASS_ATST ||
				pEnt->s.NPC_class == CLASS_VEHICLE && pEnt->m_pVehicle && pEnt->m_pVehicle->m_pVehicleInfo->type ==
				VH_WALKER))
		{
			//AT-STs can step high
			up[2] += 66.0f;
			is_giant = qtrue;
		}
		else if (pEnt && pEnt->s.NPC_class == CLASS_RANCOR)
		{
			//also can step up high
			up[2] += 64.0f;
			is_giant = qtrue;
		}
		else
		{
			up[2] += STEPSIZE;
		}
	}
	else
	{
#ifdef _CGAME
		up[2] += STEPSIZE;
#else
		if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT || pm_entSelf->s.eType == ET_NPC)
		{
			// BOTs get off easy - for the sake of lower CPU usage (routing) and looking better in general...
			up[2] += STEPSIZE * 2;
		}
		else
		{
			up[2] += STEPSIZE;
		}
#endif
	}
#endif

	// test the player position if they were a stepheight higher

	SHR_PM_Trace(&trace, start_o, pm->mins, pm->maxs, up, pm->ps->clientNum, pm->tracemask);
#ifdef SP_GAME
	if (trace.allsolid || trace.startsolid || trace.fraction == 0)
	{
#else
	if (trace.allsolid)
	{
#endif
		if (pm->debugLevel)
		{
			Com_Printf("%i:bend can't step\n", c_pmove);
		}
		return; // can't step up
	}

#ifdef SP_GAME
	if (pm->debugLevel)
	{
		G_DebugLine(start_o, trace.endpos, 2000, 0xffffff);
	}
#else
#ifndef _CGAME
	if (trace.startsolid && pm->ps->clientNum >= MAX_CLIENTS && pm_entSelf->s.eType == ET_NPC
		&& g_entities[pm->ps->clientNum].spawnflags & SFB_STARTINSOLID)
	{
		// (2026-12-22) as SP: one the map puts into a solid on purpose stays in it. The step up lifted him out of it:
		// md_toaj_jedi's Luke sat 16 units too high on his crate in the opening, his head out of the picture
		// (2026-12-25) not one who only touches the floor: a map puts its NPCs down at the floor's own height, and that counts
		// as in it. doom_comm's Kyle could not take a step in the intro, the cameras waited for him at the window
		vec3_t above = { 0 };
		trace_t touching = { 0 };

		VectorCopy(start_o, above);
		above[2] += 0.25f;
		pm->trace(&touching, above, pm->mins, pm->maxs, above, pm->ps->clientNum, pm->tracemask);
		if (touching.startsolid || touching.allsolid)
		{
			return;
		}
	}
#endif

	const float step_size = trace.endpos[2] - start_o[2];
#endif

	//===Another slidemove forward================================================================================
	// try slidemove from this position
	VectorCopy(trace.endpos, pm->ps->origin);
	VectorCopy(start_v, pm->ps->velocity);
	/*cantStepUpFwd = */
	PM_SlideMove(grav_mod);
#ifdef SP_GAME
	//===Another slidemove forward================================================================================

	if (pm->debugLevel)
	{
		G_DebugLine(trace.endpos, pm->ps->origin, 2000, 0xffffff);
	}
	//compare the initial slidemove and this slidemove from a step up position
	VectorSubtract(down_o, start_o, slide_move);
	VectorSubtract(trace.endpos, pm->ps->origin, step_up_move);

	if (fabs(step_up_move[0]) < 0.1 && fabs(step_up_move[1]) < 0.1 && VectorLengthSquared(slide_move) >
		VectorLengthSquared(step_up_move))
	{
		//slideMove was better, use it
		VectorCopy(down_o, pm->ps->origin);
		VectorCopy(down_v, pm->ps->velocity);
	}
	else
	{
		qboolean skip_step = qfalse;
#endif
		// push down the final amount
		VectorCopy(pm->ps->origin, down);
		down[2] -= step_size;
		SHR_PM_Trace(&trace, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, pm->tracemask);

#ifdef SP_GAME
		if (pm->debugLevel)
		{
			G_DebugLine(pm->ps->origin, trace.endpos, 2000, 0xffffff);
		}
		if (g_stepSlideFix->integer)
		{
#else
		if (pm->stepSlideFix)
		{
#endif
			if (pm->ps->clientNum < MAX_CLIENTS
				&& trace.plane.normal[2] < MIN_WALK_NORMAL)
			{
				//normal players cannot step up slopes that are too steep to walk on!
				vec3_t stepVec = { 0 };
				//okay, the step up ends on a slope that it too steep to step up onto,
				//BUT:
				//If the step looks like this:
				//  (B)\__
				//        \_____(A)
				//Then it might still be okay, so we figure out the slope of the entire move
				//from (A) to (B) and if that slope is walk-upabble, then it's okay
				VectorSubtract(trace.endpos, down_o, stepVec);
				VectorNormalize(stepVec);
				if (stepVec[2] > 1.0f - MIN_WALK_NORMAL)
				{
#ifdef SP_GAME
					if (pm->debugLevel)
					{
						G_DebugLine(down_o, trace.endpos, 2000, 0x0000ff);
					}
#endif
					skip_step = qtrue;
				}
			}
		}

		if (!trace.allsolid
			&& !skip_step) //normal players cannot step up slopes that are too steep to walk on!
		{
#ifdef SP_GAME
			if (pm->ps->clientNum
				&& is_giant
				&& g_entities[trace.entityNum].client
				&& pm->gent
				&& pm->gent->client
				&& pm->gent->client->NPC_class == CLASS_RANCOR)
			{
				//Rancor don't step on clients
				if (g_stepSlideFix->integer)
				{
					VectorCopy(down_o, pm->ps->origin);
					VectorCopy(down_v, pm->ps->velocity);
				}
				else
				{
					VectorCopy(start_o, pm->ps->origin);
					VectorCopy(start_v, pm->ps->velocity);
				}
			}
			else if (pm->ps->clientNum
				&& is_giant
				&& g_entities[trace.entityNum].client
				&& g_entities[trace.entityNum].client->playerTeam == pm->gent->client->playerTeam)
			{
				//AT-ST's don't step up on allies
				if (g_stepSlideFix->integer)
				{
#else
			if (pm->ps->clientNum >= MAX_CLIENTS //NPC
				&& is_giant
				&& trace.entityNum < MAX_CLIENTS
				&& pEnt
				&& pEnt->s.NPC_class == CLASS_RANCOR)
			{
				//Rancor don't step on clients
				if (pm->stepSlideFix)
				{
#endif
					VectorCopy(down_o, pm->ps->origin);
					VectorCopy(down_v, pm->ps->velocity);
				}
				else
				{
					VectorCopy(start_o, pm->ps->origin);
					VectorCopy(start_v, pm->ps->velocity);
				}
			}
			else
			{
				VectorCopy(trace.endpos, pm->ps->origin);
#ifdef SP_GAME
				if (g_stepSlideFix->integer)
				{
#else
				if (pm->stepSlideFix)
				{
#endif
					if (trace.fraction < 1.0)
					{
						PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
					}
				}
				}
			}
		else
		{
#ifdef SP_GAME
			if (g_stepSlideFix->integer)
			{
#else
			if (pm->stepSlideFix)
			{
#endif
				VectorCopy(down_o, pm->ps->origin);
				VectorCopy(down_v, pm->ps->velocity);
			}
			}
#ifdef SP_GAME
		if (!g_stepSlideFix->integer)
		{
#else
		if (!pm->stepSlideFix)
		{
#endif
			if (trace.fraction < 1.0)
			{
				PM_ClipVelocity(pm->ps->velocity, trace.plane.normal, pm->ps->velocity, OVERCLIP);
#ifdef SP_GAME
			}
#endif
		}
		}

	/*
	if(cantStepUpFwd && pm->ps->origin[2] < start_o[2] + stepSize && pm->ps->origin[2] >= start_o[2])
	{//We bumped into something we could not step up
		pm->ps->pm_flags |= PMF_BLOCKED;
	}
	else
	{//We did step up, clear the bumped flag
	}
	*/
	{
		const float delta = pm->ps->origin[2] - start_o[2];
		if (delta > 2)
		{
			if (delta < 7)
			{
				PM_AddEvent(EV_STEP_4);
			}
			else if (delta < 11)
			{
				PM_AddEvent(EV_STEP_8);
			}
			else if (delta < 15)
			{
				PM_AddEvent(EV_STEP_12);
			}
			else
			{
				PM_AddEvent(EV_STEP_16);
			}
		}
		if (pm->debugLevel)
		{
			Com_Printf("%i:stepped\n", c_pmove);
		}
	}
		}