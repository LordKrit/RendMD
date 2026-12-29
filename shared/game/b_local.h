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

#pragma once

//B_local.h
//re-added by MCG

#include "game/g_local.h"
#ifndef SP_GAME
#include "game/b_public.h"
#endif
#include "game/say.h"

#include "game/ai.h"
#ifdef SP_GAME
#include "game/b_public.h"
#include <qcommon/q_math.h>
#include <string.h>
#endif

#define	AI_TIMERS 0//turn on to see print-outs of AI/nav timing
//
// Navigation susbsystem
//

#define NAVF_DUCK			0x00000001
#define NAVF_JUMP			0x00000002
#define NAVF_HOLD			0x00000004
#define NAVF_SLOW			0x00000008

#define DEBUG_LEVEL_DETAIL	4
#define DEBUG_LEVEL_INFO	3
#define DEBUG_LEVEL_WARNING	2
#define DEBUG_LEVEL_ERROR	1
#define DEBUG_LEVEL_NONE	0

#define MAX_GOAL_REACHED_DIST_SQUARED	256//16 squared
#define MIN_ANGLE_ERROR 0.01f

#define MIN_ROCKET_DIST_SQUARED 16384//128*128
//
// NPC.cpp
//
// ai debug cvars
void SetNPCGlobals(gentity_t* ent);
void SaveNPCGlobals(void);
void RestoreNPCGlobals(void);
#ifdef SP_GAME
extern cvar_t* debugNPCAI; // used to print out debug info about the NPC AI
extern cvar_t* debugNPCFreeze; // set to disable NPC ai and temporarily freeze them in place
extern cvar_t* debugNPCName;
extern cvar_t* d_JediAI;
extern cvar_t* d_saberCombat;
extern cvar_t* d_combatinfo;
extern cvar_t* d_blockinfo;
extern cvar_t* d_attackinfo;
extern cvar_t* d_SaberactionInfo;
extern cvar_t* d_saberinfo;
extern cvar_t* g_DebugSaberCombat;
extern void NPC_Think(gentity_t* ent);
extern void pitch_roll_for_slope(gentity_t* forwhom, vec3_t pass_slope = nullptr, vec3_t store_angles = nullptr,
	qboolean keep_pitch = qfalse);

//NPC_reactions.cpp
extern void NPC_Pain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, vec3_t point, int damage, int mod,
	int hit_loc);
#else
extern void NPC_Think(gentity_t* self);

//NPC_reactions.cpp
extern void NPC_Pain(gentity_t* self, gentity_t* attacker, int damage);
#endif
extern void NPC_Touch(gentity_t* self, gentity_t* other, trace_t* trace);
extern void NPC_Use(gentity_t* self, gentity_t* other, gentity_t* activator);
extern float NPC_GetPainChance(const gentity_t* self, int damage);

//
// NPC_misc.cpp
//
#ifdef SP_GAME
extern void Debug_Printf(const cvar_t* cv, int debug_level, char* fmt, ...);

//MCG - Begin============================================================
//NPC_ai variables - shared by NPC.cpp andf the following modules
extern gentity_t* NPC;
extern gNPC_t* NPCInfo;
extern gclient_t* client;
extern usercmd_t ucmd;
extern visibility_t enemyVisibility;
#else
extern void Debug_Printf(const vmCvar_t* cv, int debug_level, char* fmt, ...);

//MCG - Begin============================================================
//NPC_ai variables - shared by NPC.cpp and the following modules
//OJKFIXME: Should probably construct these at the NPC entry points and pass as arguments to any function that needs them
typedef struct npcStatic_s
{
	gentity_t* NPC;
	gNPC_t* NPCInfo;
	gclient_t* client;
	usercmd_t ucmd;
	visibility_t enemyVisibility;
} npcStatic_t;

extern npcStatic_t NPCS;
#endif

//AI_Default
extern qboolean NPC_CheckInvestigate(int alert_event_num);
extern void NPC_BSIdle(void);
extern void NPC_BSStandGuard(void);
extern void NPC_BSPatrol(void);
extern void NPC_BSRunAndShoot(void);
extern void NPC_BSWait(void);
extern void NPC_BSDefault(void);

//NPC_behavior
extern void NPC_BSAdvanceFight(void);
extern void NPC_BSSleep(void);
#ifndef SP_GAME
extern void NPC_BSFlee(void);
#endif
extern void NPC_BSFollowLeader(void);
extern void NPC_BSJump(void);
extern void NPC_BSRemove(void);
extern void NPC_BSSearch(void);
#ifdef SP_GAME
extern void NPC_BSSearchStart(int home_wp, bState_t b_state);
extern void NPC_BSWander();
extern qboolean NPC_BSFlee();
#else
extern void NPC_BSSearchStart(int homeWp, bState_t b_state);
extern void NPC_BSWander(void);
#endif
extern void NPC_StartFlee(gentity_t* enemy, vec3_t danger_point, int danger_level, int flee_time_min, int flee_time_max);
extern void G_StartFlee(gentity_t* self, gentity_t* enemy, vec3_t danger_point, int danger_level, int flee_time_min,
	int flee_time_max);

//NPC_combat
extern void NPC_ChangeWeapon(int new_weapon);
#ifdef SP_GAME
extern void WeaponThink();
#else
extern void ShootThink(void);
extern void WeaponThink(void);
#endif
extern qboolean CanShoot(const gentity_t* ent, const gentity_t* shooter);
#ifdef SP_GAME
extern gentity_t* NPC_PickEnemy(const gentity_t* closest_to, const int enemy_team, const qboolean check_vis,
	const qboolean find_players_first, const qboolean find_closest);
extern gentity_t* NPC_CheckEnemy(qboolean find_new, qboolean too_far_ok, qboolean set_enemy = qtrue);
#else
extern gentity_t* NPC_PickEnemy(const gentity_t* closestTo, int enemyTeam, qboolean checkVis, qboolean findPlayersFirst,
	qboolean findClosest);
extern gentity_t* NPC_CheckEnemy(qboolean find_new, qboolean too_far_ok, qboolean set_enemy); //setEnemy = qtrue
#endif
extern qboolean NPC_CheckAttack(float scale);
extern qboolean NPC_CheckDefend(float scale);
extern qboolean NPC_CheckCanAttack(float attack_scale);
extern int NPC_AttackDebounceForWeapon(void);
extern qboolean EntIsGlass(const gentity_t* check);
extern qboolean ShotThroughGlass(trace_t* tr, const gentity_t* target, vec3_t spot, int mask);
#ifndef SP_GAME
extern qboolean ValidEnemy(const gentity_t* ent);
#endif
extern void G_ClearEnemy(gentity_t* self);
#ifdef SP_GAME
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
#endif
extern void NPC_LostEnemyDecideChase(void);
extern float NPC_MaxDistSquaredForWeapon(void);
#ifdef SP_GAME
extern int NPC_ShotEntity(const gentity_t* ent, vec3_t impact_pos = nullptr);
extern void npc_check_speak(gentity_t* speaker_npc);

//NPC_formation
#else
extern int NPC_ShotEntity(const gentity_t* ent, vec3_t impactPos); //impactedPos = NULL

//NPC_formation
#endif
extern qboolean NPC_SlideMoveToGoal(void);

#define COLLISION_RADIUS 32
#define NUM_POSITIONS 30

//NPC spawnflags
#define SFB_RIFLEMAN	2
#define SFB_PHASER		4

#define	SFB_CINEMATIC	32
#define	SFB_NOTSOLID	64
#define	SFB_STARTINSOLID 128

#ifdef SP_GAME
#define SFB_TROOPERAI	(1<<9)
#endif

//NPC_goal
extern void SetGoal(gentity_t* goal, float rating);
extern void NPC_ClearGoal(void);
extern void NPC_ReachedGoal(void);
#ifdef SP_GAME
extern qboolean ReachedGoal(gentity_t* goal);
extern gentity_t* UpdateGoal();
#else
extern gentity_t* UpdateGoal(void);
extern qboolean NPC_ClearPathToGoal(gentity_t* goal);
#endif
extern qboolean NPC_MoveToGoal(qboolean tryStraight);

// NPC_trail.c: to a player on a map without waypoints
void NPC_TrailReset(void);
void NPC_TrailRecord(void);
int NPC_TrailWay(gentity_t* self, gentity_t* target, vec3_t spot);
int NPC_TrailSteer(gentity_t* self, gentity_t* target, float radius);
qboolean NPC_TrailClimbing(const gentity_t* self);
#ifndef SP_GAME
qboolean NPC_BSRevivePlayer(void); // NPC_behavior.c
#endif
float NPC_MaxClimb(const gentity_t* ent); // NPC_move.c: the highest wall he gets onto
#ifndef SP_GAME
int NPC_TrailDirection(gentity_t* self, gentity_t* target, vec3_t dir);
#endif


//NPC_move
qboolean NPC_Jumping(void);
qboolean NPC_JumpBackingUp(void);
#ifdef SP_GAME
qboolean NPC_TryJump(gentity_t* goal, float max_xy_dist = 0.0f, float max_z_diff = 0.0f);
qboolean NPC_TryJump(const vec3_t& pos, float max_xy_dist = 0.0f, float max_z_diff = 0.0f);
#endif

//NPC_reactions

//NPC_senses
#define	ALERT_CLEAR_TIME	200
#define CHECK_PVS		1
#define CHECK_360		2
#define CHECK_FOV		4
#define CHECK_SHOOT		8
#define CHECK_VISRANGE	16
extern qboolean CanSee(const gentity_t* ent);
extern qboolean NPC_SeesThroughWalls(const gentity_t* self);
extern qboolean NPC_FollowerMayFight(const gentity_t* enemy);
extern qboolean NPC_FollowerHoldsBack(void);
extern qboolean NPC_FollowerGivesUp(void);
extern void NPC_FollowerThink(void);
extern void NPC_FollowerOrdered(const gentity_t* ally, const gentity_t* enemy);
extern qboolean InFOV(const gentity_t* ent, const gentity_t* from, int hFOV, int vFOV);
#ifdef SP_GAME
extern qboolean InFOV(const vec3_t origin, const gentity_t* from, int hFOV, int vFOV);
extern qboolean InFOV(const vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);
#else
extern qboolean InFOV2(vec3_t origin, const gentity_t* from, int hFOV, int vFOV);
extern qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);
#endif
extern visibility_t NPC_CheckVisibility(const gentity_t* ent, int flags);
extern qboolean InVisrange(const gentity_t* ent);

//NPC_spawn
#ifdef SP_GAME
extern void NPC_Spawn(gentity_t* self);

//NPC_stats
#else
extern void NPC_Spawn(gentity_t* ent, const gentity_t* other, gentity_t* activator);

extern float G_GroundDistance(const gentity_t* self);

//NPC_stats
#endif
extern qboolean NPC_ParseParms(const char* npc_name, gentity_t* npc);
extern void NPC_LoadParms(void);

//NPC_utils
extern int teamNumbers[TEAM_NUM_TEAMS];
extern int teamStrength[TEAM_NUM_TEAMS];
extern int teamCounter[TEAM_NUM_TEAMS];
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
#ifdef SP_GAME
extern qboolean NPC_UpdateAngles(qboolean doPitch, qboolean doYaw);
extern void NPC_UpdateShootAngles(vec3_t angles, qboolean doPitch, qboolean doYaw);
extern qboolean NPC_UpdateFiringAngles(qboolean doPitch, qboolean doYaw);
#else
extern qboolean NPC_UpdateAngles(qboolean do_pitch, qboolean do_yaw);
extern void NPC_UpdateShootAngles(vec3_t angles, qboolean do_pitch, qboolean do_yaw);
extern qboolean NPC_UpdateFiringAngles(qboolean do_pitch, qboolean do_yaw);
#endif
extern qboolean G_ActivateBehavior(gentity_t* self, int bset);
extern void NPC_AimWiggle(vec3_t enemy_org);

#ifdef SP_GAME
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clearTime);

//other modules
extern void CalcMuzzlePoint(gentity_t* ent, vec3_t forward_vec, vec3_t muzzle_point, float lead_in);

//g_combat
extern void ExplodeDeath(gentity_t* self);
extern void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod,
	int d_flags, int hit_loc);
extern void GoExplodeDeath(gentity_t* self, gentity_t* other, gentity_t* activator);
extern float IdealDistance();

//g_client
extern qboolean SpotWouldTelefrag(const gentity_t* spot, team_t checkteam);
#else
//g_squad
extern void NPC_ClearLookTarget(const gentity_t* self);
extern void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);

//g_nav.cpp
extern int NAV_FindClosestWaypointForEnt(gentity_t* ent, int targWp);
extern qboolean nav_check_ahead(const gentity_t* self, vec3_t end, trace_t* trace, int clipmask);

//NPC_combat
extern float IdealDistance();
#endif

//g_utils
extern qboolean G_CheckInSolid(gentity_t* self, qboolean fix);

//MCG - End============================================================

// NPC.cpp
#ifdef SP_GAME
extern void NPC_SetAnim(gentity_t* ent, int set_anim_parts, int anim, int set_anim_flags,
	int i_blend = SETANIM_BLEND_DEFAULT);
extern qboolean NPC_EnemyTooFar(const gentity_t* enemy, float dist, qboolean to_shoot);

// ==================================================================

inline qboolean NPC_ClearLOS(const vec3_t start, const vec3_t end)
{
	return G_ClearLOS(NPC, start, end);
}

inline qboolean NPC_ClearLOS(const vec3_t end)
{
	return G_ClearLOS(NPC, end);
}

inline qboolean NPC_ClearLOS(const gentity_t* ent)
{
	return G_ClearLOS(NPC, ent);
}

inline qboolean NPC_ClearLOS(const vec3_t start, const gentity_t* ent)
{
	return G_ClearLOS(NPC, start, ent);
}

inline qboolean NPC_ClearLOS(const gentity_t* ent, const vec3_t end)
{
	return G_ClearLOS(NPC, ent, end);
}

extern int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoid_position, vec3_t dest_position, int flags,
	float avoid_dist, int ignore_point = -1);
extern int NPC_FindCombatPointRetry(const vec3_t position,
	const vec3_t avoid_position,
	vec3_t dest_position,
	int* cp_flags,
	float avoid_dist,
	int ignore_point);

extern qboolean NPC_ReserveCombatPoint(int combat_point_id);
extern qboolean NPC_FreeCombatPoint(int combat_point_id, qboolean failed = qfalse);
extern qboolean NPC_SetCombatPoint(int combat_point_id);
#else
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern qboolean NPC_EnemyTooFar(const gentity_t* enemy, float dist, qboolean toShoot);

// ==================================================================

//rww - special system for sync'ing bone angles between client and server.
void NPC_SetBoneAngles(gentity_t* ent, const char* bone, vec3_t angles);

//rww - and another method of automatically managing surface status for the client and server at once
void NPC_SetSurfaceOnOff(gentity_t* ent, const char* surfaceName, int surfaceFlags);

extern qboolean NPC_ClearLOS(const vec3_t start, const vec3_t end);
extern qboolean NPC_ClearLOS5(const vec3_t end);
extern qboolean NPC_ClearLOS4(gentity_t* ent);
extern qboolean NPC_ClearLOS3(const vec3_t start, gentity_t* ent);
extern qboolean NPC_ClearLOS2(gentity_t* ent, const vec3_t end);

extern int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoidPosition, vec3_t dest_position, int flags,
	float avoidDist, int ignorePoint); //ignorePoint = -1

extern int NPC_FindCombatPointRetry(const vec3_t position,
	const vec3_t avoidPosition,
	vec3_t dest_position,
	int* cpFlags,
	float avoidDist,
	int ignorePoint);

extern qboolean NPC_ReserveCombatPoint(int combatPointID);
extern qboolean NPC_FreeCombatPoint(int combatPointID, qboolean failed); //failed = qfalse
extern qboolean NPC_SetCombatPoint(int combatPointID);
#endif

#define	CP_ANY			0			//No flags
#define	CP_COVER		0x00000001	//The enemy cannot currently shoot this position
#define CP_CLEAR		0x00000002	//This cover point has a clear shot to the enemy
#define CP_FLEE			0x00000004	//This cover point is marked as a flee point
#define CP_DUCK			0x00000008	//This cover point is marked as a duck point
#define CP_NEAREST		0x00000010	//Find the nearest combat point
#define CP_AVOID_ENEMY	0x00000020	//Avoid our enemy
#define CP_INVESTIGATE	0x00000040	//A special point worth enemy investigation if searching
#define	CP_SQUAD		0x00000080	//Squad path
#define	CP_AVOID		0x00000100	//Avoid supplied position
#define	CP_APPROACH_ENEMY 0x00000200	//Try to get closer to enemy
#define	CP_CLOSEST		0x00000400	//Take the closest combatPoint to the enemy that's available
#define	CP_FLANK		0x00000800	//Pick a combatPoint behind the enemy
#define	CP_HAS_ROUTE	0x00001000	//Pick a combatPoint that we have a route to
#define	CP_SNIPE		0x00002000	//Pick a combatPoint that is marked as a sniper spot
#define	CP_SAFE			0x00004000	//Pick a combatPoint that is not have dangerTime
#define	CP_HORZ_DIST_COLL 0x00008000	//Collect combat points within *horizontal* dist
#define	CP_NO_PVS		0x00010000	//A combat point out of the PVS of enemy pos
#define	CP_RETREAT	 	0x00020000	//Try to get farther from enemy
#define CP_SHORTEST_PATH 0x0004000	//Shortest path from me to combat point to enemy
#define CP_TRYFAR		0x00080000

#define CPF_NONE		0
#define	CPF_DUCK		0x00000001
#define	CPF_FLEE		0x00000002
#define	CPF_INVESTIGATE	0x00000004
#define	CPF_SQUAD		0x00000008
#define	CPF_LEAN		0x00000010
#define	CPF_SNIPE		0x00000020

#define	MAX_COMBAT_POINT_CHECK	32

extern qboolean NPC_ValidEnemy(const gentity_t* ent);
#ifdef SP_GAME
extern qboolean NPC_CheckEnemyExt(qboolean checkAlerts = qfalse);

extern int NPC_CheckAlertEvents(qboolean checkSight, qboolean checkSound, int ignoreAlert = -1,
	qboolean mustHaveOwner = qfalse, int minAlertLevel = AEL_MINOR,
	qboolean onGroundOnly = qfalse);
#else
extern qboolean NPC_CheckEnemyExt(qboolean check_alerts); //checkAlerts = qfalse

extern int NPC_CheckAlertEvents(qboolean checkSight, qboolean checkSound, int ignoreAlert, qboolean mustHaveOwner,
	int minAlertLevel);
//ignoreAlert = -1, mustHaveOwner = qfalse, minAlertLevel = AEL_MINOR
#endif
extern qboolean NPC_CheckForDanger(int alert_event);
extern void G_AlertTeam(const gentity_t* victim, gentity_t* attacker, float radius, float sound_dist);

extern void ClearPlayerAlertEvents(void);

extern qboolean G_BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);

#ifdef SP_GAME
extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal = qfalse,
	int combatPoint = -1,
	gentity_t* targetEnt = nullptr);

extern void NPC_ApplyWeaponFireDelay();

//NPC_FaceXXX suite
extern qboolean NPC_FacePosition(vec3_t position, qboolean doPitch = qtrue);
extern qboolean NPC_FaceEntity(const gentity_t* ent, qboolean doPitch = qtrue);
extern qboolean NPC_FaceEnemy(qboolean doPitch = qtrue);

//Skill level cvar
extern cvar_t* g_spskill;
extern cvar_t* g_attackskill;
extern cvar_t* g_saberLockCinematicCamera;
extern cvar_t* g_AimingCinematicCamera;
#else
extern qboolean NAV_HitNavGoal(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t dest, int radius, qboolean flying);

extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal, int combatPoint, gentity_t* targetEnt);

extern qboolean NAV_ClearPathToPoint(gentity_t* self, vec3_t pmins, vec3_t pmaxs, vec3_t point, int clipmask,
	int ok_to_hit_ent_num);
extern void NPC_ApplyWeaponFireDelay(void);

//NPC_FaceXXX suite
extern qboolean NPC_FacePosition(vec3_t position, qboolean do_pitch); //doPitch = qtrue
extern qboolean NPC_FaceEntity(const gentity_t* ent, qboolean do_pitch); //doPitch = qtrue
extern qboolean NPC_FaceEnemy(qboolean do_pitch); //doPitch = qtrue

//Skill level cvar
extern vmCvar_t g_npcspskill;
#endif

#define	NIF_NONE		0x00000000
#define	NIF_FAILED		0x00000001	//failed to find a way to the goal
#define	NIF_MACRO_NAV	0x00000002	//using macro navigation
#define	NIF_COLLISION	0x00000004	//resolving collision with an entity
#define NIF_BLOCKED		0x00000008	//blocked from moving

/*
-------------------------
struct navInfo_s
-------------------------
*/
#ifdef SP_GAME
using navInfo_t = struct navInfo_s
{
#else
typedef struct navInfo_s
{
#endif
	gentity_t* blocker;
	vec3_t     direction;
	vec3_t     pathDirection;
	float      distance;
	trace_t    trace;
	int        flags;

#ifdef SP_GAME
	// Constructor ensures all members are initialized
	navInfo_s()
		: blocker(nullptr)
		, distance(0.0f)
		, flags(0)
	{
		VectorClear(direction);
		VectorClear(pathDirection);
		memset(&trace, 0, sizeof(trace));
	}
};

extern void NAV_GetLastMove(navInfo_t& info);
#else
} navInfo_t;

extern void NAV_GetLastMove(navInfo_t* info);
#endif
