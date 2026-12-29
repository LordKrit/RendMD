#pragma once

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

// bg_local.h -- local definitions for the bg (both games) files

constexpr auto TIMER_LAND = 130;
constexpr auto TIMER_GESTURE = 34 * 66 + 50;

constexpr auto OVERCLIP = 1.001f;

// all of the locals will be zeroed before each
// pmove, just to make damn sure we don't have
// any differences when running on client or server
using pml_t = struct pml_s
{
	// movement orientation
	vec3_t forward = { 0.0f, 0.0f, 0.0f };
	vec3_t right = { 0.0f, 0.0f, 0.0f };
	vec3_t up = { 0.0f, 0.0f, 0.0f };

	// frame timing
	float frametime = 0.0f;
	int   msec = 0;

	// movement state
	qboolean walking = qfalse;
	qboolean groundPlane = qfalse;
	trace_t  groundTrace = {};

	float impactSpeed = 0.0f;

	// previous frame state (explicitly initialized to avoid C26495)
	vec3_t previous_origin = { 0.0f, 0.0f, 0.0f };
	vec3_t previous_velocity = { 0.0f, 0.0f, 0.0f };
	int    previous_waterlevel = 0;
};

extern pmove_t* pm;
extern pml_t pml;

extern int c_pmove;

/*
What the choice of a saber attack asks (bg_panimate.c: PM_SaberAttackForMovement, PM_AttackForEnemyPos and the rest,
bg_pmove.c: the attacks of the NPCs). The text is one for SP and MP: these names are SP's own words here and bg_saber.c's
answers for MP below.
*/
#define SHR_PM_GENT pm->gent
#define SHR_PM_gentity_t gentity_t
#define SHR_PM_CLIENT pm->gent->client
#define SHR_PM_OWNPS pm->gent->client->ps
#define SHR_PM_ORIGIN pm->gent->currentOrigin
#define SHR_PM_MAXS pm->gent->maxs
// his enemy
#define SHR_PM_GetEnemy()
#define SHR_PM_GetEnemyToStab()
#define SHR_PM_ENEMY pm->gent->enemy
#define SHR_PM_ENEMY_OF(ent) (ent)->enemy
#define SHR_PM_LIES(foe) PM_InKnockDownOnGround(&(foe)->client->ps)
#define SHR_PM_GETSUP(foe) PM_InGetUpNoRoll(&(foe)->client->ps)
// who he is
#define SHR_PM_NPC pm->gent->NPC
#define SHR_PM_RANK pm->gent->NPC->rank
#define SHR_PM_IsClass(npcClass) (pm->gent->client->NPC_class == (npcClass))
#define SHR_PM_IS_AI (pm->ps->clientNum && !PM_ControlledByPlayer())
#define SHR_PM_IS_HUMAN (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
#define SHR_PM_WEAPONSLOCKED (pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
#define SHR_PM_StabDownWanted() Jedi_StabDownWanted(pm->gent)
#define SHR_PM_DFAWanted() Jedi_DFAWanted(pm->gent)
#define SHR_PM_SKILL g_spskill->integer
// his sabers
#define SHR_PM_SABER(num) pm->ps->saber[(num)]
#define SHR_PM_DUALSABERS pm->ps->dualSabers
#define SHR_PM_SABER2ON pm->ps->saber[1].Active()
// where he stands, when he stood, what he presses
#define SHR_PM_SINCEGROUND (level.time - pm->ps->lastOnGround)
#define SHR_PM_STOODLATELY(msec) (level.time - pm->ps->lastStationary <= (msec))
#define SHR_PM_InFront(spot, from, angles, threshold) InFront((spot), (from), (angles), (threshold))
#define SHR_PM_THIRDPERSON (cg.renderingThirdPerson && !cg.zoomMode)
#define SHR_PM_SPECIALVIEW (BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode)
#define SHR_PM_TryingKata() G_TryingKataAttack(&pm->cmd)
#define SHR_PM_TryingJumpForward() G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
#define SHR_PM_TryingCartwheel() G_TryingCartwheel(pm->gent, &pm->cmd)
#define SHR_PM_TryingLunge() G_TryingLungeAttack(pm->gent, &pm->cmd)
// what it costs (MP's own prices and leaps: only where SP's rules don't count, never for an NPC)
#define SHR_PM_EnoughPower(cost, mpCost) G_EnoughPowerForSpecialMove(pm->ps->forcePower, (cost))
#define SHR_PM_EnoughPowerLR(playSound) G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR, qfalse, (playSound))
#define SHR_PM_EnoughKataPower(cost) G_EnoughPowerForSpecialMove(pm->ps->forcePower, (cost), qtrue)
#define SHR_PM_EnoughForKata(cost, playSound) G_EnoughPowerForSpecialMove(pm->ps->forcePower, (cost), qtrue, (playSound))
#define SHR_PM_Drain(power, cost) WP_ForcePowerDrain(pm->gent, (power), (cost))
#define SHR_PM_DrainSpecial(power, cost) G_DrainPowerForSpecialMove(pm->gent, (power), (cost))
#define SHR_PM_DrainKata(power, cost) G_DrainPowerForSpecialMove(pm->gent, (power), (cost), qtrue)
#define SHR_PM_OwnCost(power, cost, otherwise)
#define SHR_PM_CanLeap() PM_Can_Do_Kill_Move()
#define SHR_PM_OwnLeap(speed, up)
#define SHR_PM_SetJumpZStart(z) pm->ps->forceJumpZStart = (z)
#define SHR_PM_irand(low, high) Q_irand((low), (high))
// kicks and slaps (whom he kicks when he presses no direction only the server knows)
#define SHR_PM_SERVERENT pm->gent
#define SHR_PM_SERVERFOE pm->gent->enemy
#define SHR_PM_PLAYERONLY (pm->gent && (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent)))
#define SHR_PM_DROIDEKA (pm->gent->client->NPC_class == CLASS_DROIDEKA)
#define SHR_PM_EnemyPresence(dir, radius, tolerance) G_CheckEnemyPresence(pm->gent, (dir), (radius), (tolerance))
#define SHR_KickFoe(self, ent) ((ent)->client->playerTeam != (self)->client->playerTeam)
#define SHR_SetPlayerEnemy(self, foe) G_SetEnemy((self), (foe))
#define SHR_IsVader(ent) ((ent)->client->NPC_class == CLASS_VADER)
#define SHR_MODE2_SABER(ps) (g_SerenityJediEngineMode->integer == 2 && (ps)->weapon == WP_SABER && (ps)->SaberActive())
#define SHR_PM_TIME level.time
#define SHR_STATIC static // (MP calls it from bg_saber.c)
// a saber move starts (PM_SetSaberMove)
#define SHR_PM_HUNG_UP (pm->ps->eFlags & EF_HELD_BY_WAMPA)
#define SHR_PM_RIDES PM_RidingVehicle()
#define SHR_PM_IS_PLAYER (pm->ps->clientNum == 0 || PM_ControlledByPlayer())
#define SHR_PM_SABERLIT (pm->gent && pm->ps->SaberLength() > 1)
#define SHR_PM_BLADE2ON pm->ps->saber[0].blade[1].active
#define SHR_PM_HOLSTER(num) pm->ps->saber[(num)].holsterPlace
#define SHR_PM_SwingSound(swing) WP_SaberSwingSound(pm->gent, 0, (swing))
#define SHR_PM_HasAnim(anim) PM_HasAnimation(pm->gent, (anim))
#define SHR_PM_IS_GALEN(flags) (pm->gent != NULL && pm->gent->client != NULL && pm->gent->client->NPC_class == CLASS_GALEN)
#define SHR_PM_MAULHOLSTER(flags) DarthMaulHolster(pm->gent)
#define SHR_PM_STAFFWEAPON SaberStaffWeapon(pm->gent)
#define SHR_PM_ONTORSO(anim) (pm->ps->torsoAnim == (anim))
#define SHR_LS_LASTPUTAWAY LS_PUTAWAY_YODA
#define SHR_PM_NotTired(chain) (pm->ps->saberFatigueChainCount < (chain))
// the animation styles of the characters
#define SHR_PM_STYLES (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
#define SHR_PM_STYLEFLAGS PM_Animationstyletable(pm)
#define SHR_PM_REALBLOCKING (g_RealisticBlockingMode->integer != 0)
#define SHR_PM_BLOCKSLIGHTNING (g_entities[pm->ps->clientNum].client->IsBlockingLightning == qtrue)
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

#include "game/anims.h"
#include "game/bg_public.h"
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>

// bg_local.h -- local definitions for the bg (both games) files

#define	MIN_WALK_NORMAL	0.7f		// can't walk on very steep slopes

#define	TIMER_LAND		130
#define	TIMER_GESTURE	(34*66+50)

#define	OVERCLIP		1.001f

// all of the locals will be zeroed before each
// pmove, just to make damn sure we don't have
// any differences when running on client or server
typedef struct
{
	vec3_t forward, right, up;
	float frametime;

	int msec;

	qboolean walking;
	qboolean groundPlane;
	trace_t groundTrace;

	float impactSpeed;

	vec3_t previous_origin;
	vec3_t previous_velocity;
	int previous_waterlevel;
} pml_t;

extern pml_t pml;

// movement parameters

extern int c_pmove;

extern qboolean pm_saberBlasterAlt; // SS_BLASTER: alt attack held this pmove

extern int forcePowerNeeded[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS];

//PM anim utility functions:
qboolean PM_SaberInParry(int move);
qboolean PM_SaberInKnockaway(int move);
qboolean PM_SaberInReflect(int move);
qboolean PM_SaberInStart(int move);
qboolean PM_InSaberAnim(const int anim);
qboolean PM_InKnockDown(const playerState_t* ps);
qboolean PM_PainAnim(int anim);
qboolean PM_JumpingAnim(int anim);
qboolean PM_LandingAnim(int anim);
qboolean PM_SwimmingAnim(int anim);
qboolean PM_SpinningAnim(int anim);
qboolean PM_InOnGroundAnim(const int anim);
qboolean PM_InOnGroundAnims(const playerState_t* ps, const animation_t* anims);
qboolean PM_PersonLies(const bgEntity_t* person);
qboolean PM_InRollComplete(const playerState_t* ps, int anim);

int PM_AnimLength(const animNumber_t anim);

int PM_ReadyPoseForSaberAnimLevel(void);
int PM_IdlePoseForsaber_anim_level(void);
int PM_SaberStyleStance(void);
int PM_ReadyPoseForSaberAnimLevelDucked(void);
int PM_BlockingPoseForsaber_anim_levelSingle(void);
int PM_BlockingPoseForsaber_anim_levelDual(void);
int PM_BlockingPoseForsaber_anim_levelStaff(void);

float PM_GroundDistance(void);

#endif

void PM_ClipVelocity(vec3_t in, vec3_t normal, vec3_t out, float overbounce);
void PM_AddTouchEnt(int entityNum);
void PM_AddEvent(int new_event);

#ifdef SP_GAME
qboolean PM_SlideMove(float grav_mod);
void PM_StepSlideMove(float grav_mod);

extern qboolean BG_AllowThirdPersonSpecialMove(const playerState_t* ps);
#else
qboolean PM_SlideMove(qboolean gravity);
void PM_StepSlideMove(qboolean gravity);

void PM_StartTorsoAnim(int anim);
void PM_ContinueLegsAnim(int anim);
void PM_ForceLegsAnim(int anim);

void PM_BeginWeaponChange(int weapon);
void PM_FinishWeaponChange(void);

void PM_SetAnim(int setAnimParts, int anim, int setAnimFlags);
void PM_SetAnimBlend(int setAnimParts, int anim, int setAnimFlags, int blendTime);

void PM_WeaponLightsaber(void);
void PM_SetSaberMove(saberMoveName_t new_move);
void PM_SaberFakeFlagUpdate(int new_move);
void PM_SaberPerfectBlockUpdate(int new_move);

void PM_SetForceJumpZStart(float value);
#ifdef _GAME
void PM_SPJumpZStart(float z); // g_missionSPFall: SP's ps.jumpZStart, kept by the server (bg_pmove.c)
#else
#define PM_SPJumpZStart(z)
#endif

void BG_CycleInven(playerState_t* ps, int direction);

// bg_saber.c: a random number the server and the client's prediction draw alike (in a pmove only: it reads pm)
int PM_irand_timesync(int val1, int val2);

// ---- SP's choice of a saber attack (bg_panimate.c, bg_pmove.c): what its text asks, answered for MP by bg_saber.c. On the
// server for players, bots and NPCs, on a client for the player he predicts ----
#ifdef _CGAME
typedef struct gentity_s gentity_t; // (a client has none: for the prototypes in ai.h)
#include "game/ai.h" // the ranks
#endif

typedef struct pmEnemyClient_s
{
	struct { int legsAnim, groundEntityNum; } ps;
	struct { vec3_t eyePoint; } renderInfo;
	int NPC_class;
	qboolean lies;		// PM_InKnockDownOnGround
	qboolean getsUp;	// PM_InGetUpNoRoll
} pmEnemyClient_t;

typedef struct pmEnemy_s // SP's pm->gent->enemy
{
	struct { int number, weapon; } s;
	const pmEnemyClient_t* client;	// NULL: no living being
	pmEnemyClient_t being;
	int health;
	qboolean inuse, bmodel;
	vec3_t currentOrigin, mins, maxs, absmin, absmax;
} pmEnemy_t;

const pmEnemy_t* PM_Enemy(void);
const pmEnemy_t* PM_EnemyToStab(void);
qboolean PM_FoeBehind(int num);
void PM_KeepEnemyDown(int num);
qboolean PM_EnemyPresence(int dir, float radius, float tolerance);
#ifndef _CGAME
struct gentity_s* PM_ServerFoe(void);
#endif
int PM_NPCRank(void);
const entityState_t* BG_StateOf(int clientNum);
float BG_ScriptTorsoSpeed(int clientNum);
qboolean PM_IsAI(void);
qboolean PM_ControlledByPlayer(void);
qboolean PM_WeaponsLocked(void);
qboolean PM_StabDownWanted(void);
qboolean PM_DFAWanted(void);
int PM_SPSkill(void);
const saberInfo_t* PM_SaberOf(int num);
qboolean PM_DualSabers(void);
qboolean PM_SecondSaberLit(void);
qboolean PM_ThrownSaberInAir(void);
void PM_ThrownSaberPose(void);
void PM_ArmsRunWithSaber(void);
qboolean PM_ThrowSaber(void);
int PM_SinceGround(void);
int PM_SinceGroundSP(void);
qboolean PM_StoodLately(int msec);
qboolean PM_InFront(const vec3_t spot, const vec3_t from, const vec3_t angles, float threshold);
qboolean PM_TryingKata(void);
qboolean PM_TryingJumpForward(void);
qboolean PM_TryingCartwheel(void);
qboolean PM_TryingLunge(void);
qboolean PM_EnoughForSpecial(int cost, qboolean playSound);
void PM_DrainSpecial(forcePowers_t power, int cost);
void PM_DrainKata(forcePowers_t power, int cost);
qboolean PM_NotTired(int chain);
qboolean PM_PayOwnCost(forcePowers_t power, int cost);
qboolean PM_CanLeapAttack(void);
void PM_OwnLeap(float speed, float up);
qboolean PM_SPForce(void);
qboolean PM_SPMoves(void);
int PM_LeapFlags(void);
qboolean PM_SabersAllow(int flag);
qboolean PM_CheckBackflipAttackMove(void);
qboolean PM_InWallHoldMove(int anim);
int PM_Qirand(int low, int high);
int PM_ApplySaberAnimOverride(int anim, saberMoveName_t new_move, animFlags_t flags);
qboolean PM_StaffWeapon(void);
void PM_SaberMoveCosts(saberMoveName_t new_move);
void PM_SaberMoveCounts(saberMoveName_t new_move);
int PM_SaberStandPose(int* blendTime);
void PM_LightSaber(qboolean firstOnly);
qboolean PM_HandsFree(void);
qboolean PM_StandsWithMovingArms(void);
void PM_SaberLightsUp(void);
qboolean PM_SaberGoesIn(void);
#ifndef _CGAME
void PM_SaberInHand(void);
#endif
qboolean PM_HasOwnDraw(void);
void PM_BrokenArmHurts(void);

// SP's numbers of a wall run up (code/game/wp_saber.h)
#define WALL_RUN_UP_BACKFLIP_SPEED (PM_SPMoves() ? -150.0f : -300.0f)
#define MAX_WALL_RUN_Z_NORMAL 0.4f

#define SHR_PM_GENT pm_entSelf
#define SHR_PM_gentity_t const bgEntity_t
#define SHR_PM_CLIENT pm_entSelf->playerState
#define SHR_PM_OWNPS (*pm->ps)
#define SHR_PM_ORIGIN pm->ps->origin
#define SHR_PM_MAXS pm->maxs
#define SHR_PM_GetEnemy() const pmEnemy_t* enemy = PM_Enemy()
#define SHR_PM_GetEnemyToStab() const pmEnemy_t* enemy = PM_EnemyToStab()
#define SHR_PM_ENEMY enemy
#define SHR_PM_ENEMY_OF(ent) enemy
#define SHR_PM_LIES(foe) (foe)->client->lies
#define SHR_PM_GETSUP(foe) (foe)->client->getsUp
#define SHR_PM_NPC (PM_NPCRank() >= 0)
#define SHR_PM_RANK PM_NPCRank()
#define SHR_PM_IsClass(npcClass) (pm_entSelf->s.NPC_class == (npcClass))
#define SHR_PM_IS_AI PM_IsAI() // (a bot too)
#define SHR_PM_IS_HUMAN (!PM_IsAI())
#define SHR_PM_WEAPONSLOCKED PM_WeaponsLocked()
#define SHR_PM_StabDownWanted() PM_StabDownWanted()
#define SHR_PM_DFAWanted() PM_DFAWanted()
#define SHR_PM_SKILL PM_SPSkill()
#define SHR_PM_SABER(num) (*PM_SaberOf(num))
#define SHR_PM_DUALSABERS PM_DualSabers()
#define SHR_PM_SABER2ON PM_SecondSaberLit()
#define SHR_PM_SINCEGROUND PM_SinceGroundSP()
#define SHR_PM_STOODLATELY(msec) PM_StoodLately(msec)
#define SHR_PM_InFront(spot, from, angles, threshold) PM_InFront((spot), (from), (angles), (threshold))
#define SHR_PM_THIRDPERSON (!pm->ps->zoomMode)
#define SHR_PM_SPECIALVIEW (!pm->ps->zoomMode)
#define SHR_PM_TryingKata() PM_TryingKata()
#define SHR_PM_TryingJumpForward() PM_TryingJumpForward()
#define SHR_PM_TryingCartwheel() PM_TryingCartwheel()
#define SHR_PM_TryingLunge() PM_TryingLunge()
#define SHR_PM_EnoughPower(cost, mpCost) PM_EnoughForSpecial((mpCost), qtrue)
#define SHR_PM_EnoughPowerLR(playSound) PM_EnoughForSpecial(SABER_ALT_ATTACK_POWER_LR, (playSound))
#define SHR_PM_EnoughKataPower(cost) (pm->ps->fd.forcePower >= (cost))
#define SHR_PM_EnoughForKata(cost, playSound) BG_EnoughForcePowerForMove((cost), (playSound))
#define SHR_PM_Drain(power, cost) WP_ForcePowerDrain(pm->ps, (power), (cost))
#define SHR_PM_DrainSpecial(power, cost) PM_DrainSpecial((power), (cost))
#define SHR_PM_DrainKata(power, cost) PM_DrainKata((power), (cost))
#define SHR_PM_OwnCost(power, cost, otherwise) if (!PM_PayOwnCost((power), (cost))) return (otherwise)
#define SHR_PM_CanLeap() PM_CanLeapAttack()
#define SHR_PM_OwnLeap(speed, up) PM_OwnLeap((speed), (up))
#define SHR_PM_SetJumpZStart(z) PM_SetForceJumpZStart(z)
#define SHR_PM_irand(low, high) PM_Qirand((low), (high))
#define SHR_PM_SERVERENT ((gentity_t*)pm_entSelf)
#define SHR_PM_SERVERFOE PM_ServerFoe()
#define SHR_PM_PLAYERONLY (!PM_IsAI())
#define SHR_PM_DROIDEKA (pm_entSelf->s.NPC_class == CLASS_DROIDEKA || pm_entSelf->s.botclass == BCLASS_DROIDEKA)
#define SHR_PM_EnemyPresence(dir, radius, tolerance) PM_EnemyPresence((dir), (radius), (tolerance))
#define SHR_KickFoe(self, ent) G_KickFoe((self), (ent))
#define SHR_SetPlayerEnemy(self, foe) WP_SetPlayerEnemy((self), (foe))
#define SHR_IsVader(ent) ((ent)->s.eType == ET_NPC ? (ent)->client->NPC_class == CLASS_VADER : (ent)->client->pers.botclass == BCLASS_VADER)
#define SHR_MODE2_SABER(ps) ((ps)->weapon == WP_SABER && !BG_SabersOff(ps))
#define SHR_PM_TIME pm->cmd.serverTime
#define SHR_STATIC
#define SHR_PM_HUNG_UP (pm->ps->eFlags2 & EF2_HELD_BY_MONSTER)
#define SHR_PM_RIDES (pm->ps->m_iVehicleNum != 0)
#define SHR_PM_IS_PLAYER (!PM_IsAI())
#define SHR_PM_SABERLIT (pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps))
#define SHR_PM_BLADE2ON (!pm->ps->saberHolstered)
#define SHR_PM_HOLSTER(num) BG_SaberHolsterPlace(PM_SaberOf(num))
#define SHR_PM_SwingSound(swing) PM_AddEventWithParm(EV_SABER_ATTACK, (swing) + 1)
#define SHR_PM_HasAnim(anim) (pm_entSelf && BG_HasAnimation(pm_entSelf->localAnimIndex, (anim)))
enum { SWING_FAST, SWING_MEDIUM, SWING_STRONG }; // (SP's swingType_t; cg_event.c plays its sound)
#define SHR_PM_IS_GALEN(flags) ((flags).isGalenMarek || pm_entSelf->s.NPC_class == CLASS_GALEN)
#define SHR_PM_MAULHOLSTER(flags) (flags).isMaul
#define SHR_PM_STAFFWEAPON PM_StaffWeapon()
#define SHR_PM_ONTORSO(anim) (BG_UnstyleAnim(pm->ps->torsoAnim) == BG_UnstyleAnim(anim)) // (PM_SetAnim puts in a character's own clip)
#define SHR_LS_LASTPUTAWAY LS_PUTAWAY
// (SP's names of the places a saber hangs at)
#define HOLSTER_RHIP SABER_HOLSTER_RHIP
#define HOLSTER_RHIPF SABER_HOLSTER_RHIPF
#define HOLSTER_RHIPB SABER_HOLSTER_RHIPB
#define HOLSTER_LHIP SABER_HOLSTER_LHIP
#define HOLSTER_LHIPF SABER_HOLSTER_LHIPF
#define HOLSTER_LHIPB SABER_HOLSTER_LHIPB
#define HOLSTER_BACKU SABER_HOLSTER_BACKU
#define HOLSTER_BACKL SABER_HOLSTER_BACKL
#define HOLSTER_BACK SABER_HOLSTER_BACK
#define SHR_PM_NotTired(chain) PM_NotTired(chain)
#define SHR_PM_STYLES PM_SaberStyleActive()
#define SHR_PM_STYLEFLAGS PM_SaberStyleFlags()
#define SHR_PM_REALBLOCKING PM_RealisticBlocking() // these two only in bg_pmove.c
#define SHR_PM_BLOCKSLIGHTNING PM_IsBlockingLightning()
// SP's own moves of a character's kata: here the same move, his clip comes by PM_ApplySaberAnimOverride
#define LS_A1_SPECIAL_YODA LS_A1_SPECIAL
#define LS_A2_SPECIAL_ANAKIN LS_A2_SPECIAL
#define LS_DUAL_SPIN_PROTECT_GRIEVOUS LS_DUAL_SPIN_PROTECT

qboolean PM_InSecondaryStyle(void);
qboolean PM_NPCRandomDFAAllowed(void);
qboolean PM_CanDoDualDoubleAttacks(void);
qboolean PM_Can_Do_Kill_Move(void);
qboolean PM_CheckFlipOverAttackMove(qboolean check_enemy);
qboolean PM_CheckLungeAttackMove(void);
qboolean PM_SaberKataDone(int curmove, int newmove);
saberMoveName_t PM_AttackForEnemyPos(qboolean allow_fb, qboolean allow_stab_down);
saberMoveName_t PM_AttackMoveForQuad(int quad);
saberMoveName_t PM_NPC_Force_Leap_Attack(void);
saberMoveName_t PM_NPCSaberAttackFromQuad(int quad);
saberMoveName_t PM_NPCSmartDFAMove(void);
saberMoveName_t PM_SaberAttackForMovement(int forwardmove, int rightmove, int curmove);
saberMoveName_t PM_SaberBackflipAttackMove(void);
saberMoveName_t PM_SaberFlipOverAttackMove(void);
saberMoveName_t PM_SaberJumpForwardAttackMove(void);
saberMoveName_t PM_SaberLungeAttackMove(qboolean fallback_to_normal_lunge);
void PM_SetJumped(float height, qboolean force);
#endif

#ifndef SP_GAME
typedef enum
{
	LOCK_VICTORY = 0,	// one side won
	LOCK_STALEMATE,		// neither side won
	LOCK_DRAW			// both fall back
} saberLockResult_t;
#endif
