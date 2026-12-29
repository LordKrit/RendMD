/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, MovieDuels contributors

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
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "g_local.h"
#include "bg_local.h"
#include "w_saber.h"
#include "g_things.h"
#include "game/g_grievous.h"
#include "ai_main.h"
extern qboolean WP_SaberLockChance(qboolean fake_lock);
extern void G_SaberSliceSetHit(const gentity_t* victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir, float reach);
#include <string.h>
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include "bg_public.h"
#include "anims.h"
#include <assert.h>
#include "g_public.h"
#include "bg_weapons.h"
#include <qcommon\q_string.h>
#include "b_public.h"
#include <qcommon\q_color.h>
#include "bg_vehicles.h"
#include <math.h>
#include "bg_saga.h"
#include "surfaceflags.h"
#include "teams.h"
extern int G_GetAttackDamageMD(const gentity_t* self, const int min_dmg, const int max_dmg, const float mult_point);
#include "md_fourarmspin.h"
extern void G_PlayerSaberSmash(gentity_t* owner);
extern void G_SaberBounce(const gentity_t* attacker, gentity_t* victim);
extern void WP_BoltBlockStaggerOrStumble(gentity_t* victim);
extern void WP_SaberBodyStuckDamage(gentity_t* saberEnt, gentity_t* saber_owner, gentity_t* body);
extern void WP_SaberBounceOnWallSound(gentity_t* ent, const int saberNum, const int bladeNum);
extern float WP_SaberReturnSpeed(const float dist);
extern void WP_SwingAddHit(const gentity_t* ent, const gentity_t* victim);
extern qboolean WP_SwingAlreadyHit(const gentity_t* ent, const gentity_t* victim);
extern void WP_SwingHitsReset(const gentity_t* ent);
extern int clamp_int(int v, int lo, int hi);
extern void G_BlockLine(vec3_t start, vec3_t end, int color, int time);
extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, int mod);
extern int G_GetHitLocation(const gentity_t* target, vec3_t ppoint);
int saberSpinSound = 0;
void WP_SaberWearHiltTrace(gentity_t* victim, const gentity_t* attacker);
qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern int Jedi_ReCalcParryTime(const gentity_t* self, evasionType_t evasion_type);
//////////////////////////////////////////////////
extern qboolean sab_beh_attack_vs_block(gentity_t* attacker, gentity_t* blocker, int saberNum, int bladeNum, vec3_t hit_loc);
void DebounceSaberImpact(const gentity_t* self, const gentity_t* other_saberer, int rsaber_num, int rblade_num, int sabimpactentity_num);
extern qboolean PM_CrouchingAnim(int anim);
extern int SabBeh_AnimateMassiveDualSlowBounce(int anim);
extern int SabBeh_AnimateMassiveStaffSlowBounce(int anim);
extern qboolean PM_SaberInFullDamageMove(const playerState_t* ps, int anim_index);
extern qboolean sab_beh_block_vs_attack(gentity_t* blocker, gentity_t* attacker, int saberNum, int bladeNum, vec3_t hit_loc);
extern qboolean BG_HopAnim(int anim);
extern qboolean PM_SaberInOverHeadSlash(saberMoveName_t saberMove);
extern qboolean PM_SaberInBackAttack(saberMoveName_t saberMove);
void WP_thrownSaberTouch(gentity_t* saberent, gentity_t* other, const trace_t* trace);
qboolean WP_SaberCanBlockThrownSaber(gentity_t* self, vec3_t point, qboolean projectile);
void G_Beskar_Attack_Bounce(const gentity_t* self, gentity_t* other);

qboolean WP_saberCheckKnockdown_Thrown(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other);
qboolean WP_saberCheckKnockdown_Smashed(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other, int damage);

void G_PlayReaction(
	gentity_t* ent,
	const saberReactionSet_t* set,
	qboolean slowDual,
	qboolean slowStaff)
{
	if (PM_InGetUp(&ent->client->ps) || PM_InForceGetUp(&ent->client->ps))
		return;

	const int style = ent->client->ps.fd.saberAnimLevel;
	const int idx = Q_irand(0, set->count - 1);

	const int* anims =
		(style == SS_DUAL) ? set->dual :
		(style == SS_BLASTER && set->blasterUsesDual) ? set->dual : // SS_BLASTER
		(style == SS_STAFF) ? set->staff :
		(style == SS_MEDIUM) ? set->medium :
		(style == SS_STRONG) ? set->strong :
		((style == SS_DESANN || style == SS_BLASTER)) ? set->desann : // SS_BLASTER
		(style == SS_TAVION) ? set->tavion :
		set->fast; // fallback for SS_NONE + SS_FAST

	const int anim = anims[idx];

	// SP G_PlayStaggerAnim: a stagger / stumble during a kata plays on the whole body (2026-11-03, parity batch 5); the
	// stagger / stumble callers are the ones passing slowDual (SabBeh_AnimateMassiveDualSlowBounce only looks the anim up)
	G_SetAnim(ent, &ent->client->pers.cmd, slowDual && PM_SaberInKata(ent->client->ps.saberMove) ? SETANIM_BOTH : SETANIM_TORSO, anim,
		SETANIM_AFLAG_PACE, 0);

	if (PM_SaberInMassiveBounce(ent->client->ps.torsoAnim))
	{
		ent->client->ps.saberMove = LS_NONE;
		ent->client->ps.saberBlocked = BLOCKED_NONE;
		ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
		ent->client->MassiveBounceAnimTime = ent->client->ps.torsoTimer + level.time;
	}
	else if (!in_camera)
	{
		ent->client->ps.saberMove = LS_READY;
	}

	if (style == SS_DUAL && slowDual)
		SabBeh_AnimateMassiveDualSlowBounce(anim);
	else if (style == SS_STAFF && slowStaff)
		SabBeh_AnimateMassiveStaffSlowBounce(anim);
}
static const int bounce_dual[7] = {
	BOTH_B6_BL___, BOTH_B6_BR___, BOTH_B6_TL___, BOTH_B6_TR___,
	BOTH_B6_T____, BOTH_B6__L___, BOTH_B6__R___
};

static const int bounce_staff[7] = {
	BOTH_B7_BL___, BOTH_B7_BR___, BOTH_B7_TL___, BOTH_B7_TR___,
	BOTH_B7_T____, BOTH_B7__L___, BOTH_B7__R___
};

static const int bounce_fast[7] = {
	BOTH_B1_BL___, BOTH_B1_BR___, BOTH_B1_TL___, BOTH_B1_TR___,
	BOTH_B1_T____, BOTH_B1__L___, BOTH_B1__R___
};

static const int bounce_medium[7] = {
	BOTH_B2_BL___, BOTH_B2_BR___, BOTH_B2_TL___, BOTH_B2_TR___,
	BOTH_B2_T____, BOTH_B2__L___, BOTH_B2__R___
};

static const int bounce_strong[7] = {
	BOTH_B3_BL___, BOTH_B3_BR___, BOTH_B3_TL___, BOTH_B3_TR___,
	BOTH_B3_T____, BOTH_B3__L___, BOTH_B3__R___
};

static const int bounce_desann[7] = {
	BOTH_B4_BL___, BOTH_B4_BR___, BOTH_B4_TL___, BOTH_B4_TR___,
	BOTH_B4_T____, BOTH_B4__L___, BOTH_B4__R___
};

static const int bounce_tavion[7] = {
	BOTH_B5_BL___, BOTH_B5_BR___, BOTH_B5_TL___, BOTH_B5_TR___,
	BOTH_B5_T____, BOTH_B5__L___, BOTH_B5__R___
};

static const saberReactionSet_t REACT_BOUNCE = {
	bounce_fast,
	bounce_medium,
	bounce_strong,
	bounce_desann,
	bounce_tavion,
	bounce_dual,
	bounce_staff,
	7
};

static const int stag_dual[8] = {
	BOTH_V6_BR_S6, BOTH_V6__R_S6, BOTH_V6_TR_S6, BOTH_V6_T__S6,
	BOTH_V6_TL_S6, BOTH_V6__L_S6, BOTH_V6_BL_S6, BOTH_V6_B__S6
};

static const int stag_staff[8] = {
	BOTH_V7_BR_S7, BOTH_V7__R_S7, BOTH_V7_TR_S7, BOTH_V7_T__S7,
	BOTH_V7_TL_S7, BOTH_V7__L_S7, BOTH_V7_BL_S7, BOTH_V7_B__S7
};

static const int stag_fast[8] = {
	BOTH_V1_BR_S1, BOTH_V1__R_S1, BOTH_V1_TR_S1, BOTH_V1_T__S1,
	BOTH_V1_TL_S1, BOTH_V1__L_S1, BOTH_V1_BL_S1, BOTH_V1_B__S1
};

static const saberReactionSet_t REACT_STAGGER_ATTACK = {
	stag_fast, stag_fast, stag_fast, stag_fast, stag_fast,
	stag_dual, stag_staff,
	8
};

static const int knock_dual[6] = {
	BOTH_K6_S6_T_, BOTH_K6_S6_TR, BOTH_K6_S6_TL,
	BOTH_K6_S6_BL, BOTH_K6_S6_B_, BOTH_K6_S6_BR
};

static const int knock_staff[6] = {
	BOTH_K7_S7_T_, BOTH_K7_S7_TR, BOTH_K7_S7_TL,
	BOTH_K7_S7_BL, BOTH_K7_S7_B_, BOTH_K7_S7_BR
};

static const int knock_fast[6] = {
	BOTH_K1_S1_T_, BOTH_K1_S1_TR_OLD, BOTH_K1_S1_TL_OLD,
	BOTH_K1_S1_BL, BOTH_K1_S1_B_, BOTH_K1_S1_BR
};

static const saberReactionSet_t REACT_KNOCKAWAY = {
	knock_fast, knock_fast, knock_fast, knock_fast, knock_fast,
	knock_dual, knock_staff,
	6,
	qtrue // SS_BLASTER
};

static const int stag_hit[7] = {
	BOTH_BASHED1,
	BOTH_H1_S1_T_,
	BOTH_H1_S1_TR,
	BOTH_H1_S1_TL,
	BOTH_H1_S1_BL,
	BOTH_H1_S1_B_,
	BOTH_H1_S1_BR
};

static const int stumble_base[7] = {
	BOTH_BASHED1,
	BOTH_PAIN3,
	BOTH_PAIN2,
	BOTH_PAIN15,
	BOTH_PAIN12,
	BOTH_PAIN5,
	BOTH_PAIN7
};

static const saberReactionSet_t REACT_STUMBLE = {
	stumble_base, stumble_base, stumble_base, stumble_base, stumble_base,
	stumble_base, stumble_base,
	7
};

const saberReactionSet_t REACT_STAGGER_HIT = {
	stag_hit, stag_hit, stag_hit, stag_hit, stag_hit,
	stag_hit, stag_hit,
	7
};

void g_bounce_attacker(gentity_t* atk)
{
	G_PlayReaction(atk, &REACT_BOUNCE, qfalse, qfalse);
}

void g_fatigue_bp_knockaway(gentity_t* blocker)
{
	G_PlayReaction(blocker, &REACT_KNOCKAWAY, qfalse, qfalse);
}

void G_Stagger(gentity_t* hit_ent)
{
	if (hit_ent->client->ps.saberInFlight)
	{
		return; // SP G_Stagger: not while the saber is thrown
	}
	G_PlayReaction(hit_ent, &REACT_STAGGER_HIT, qtrue, qtrue);
}

// SP: who stands a kick or a throw that would throw others down
void G_MawStagger(gentity_t* hitEnt)
{
	G_PlayReaction(hitEnt, &REACT_STAGGER_HIT, qtrue, qtrue);
}

void G_Stumble(gentity_t* hit_ent)
{
	if (PM_SaberInBashedAnim(hit_ent->client->ps.torsoAnim))
	{
		return; // SP G_Stumble: not again while a bashed anim plays
	}
	G_PlayReaction(hit_ent, &REACT_STUMBLE, qtrue, qfalse);
}

static void G_DebugBlockBoxLines(vec3_t mins, vec3_t maxs, const int duration)
{
	vec3_t start = { 0 };
	vec3_t end = { 0 };

	const float x = maxs[0] - mins[0];
	const float y = maxs[1] - mins[1];

	// top of box
	VectorCopy(maxs, start);
	VectorCopy(maxs, end);
	start[0] -= x;
	G_BlockLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] -= y;
	G_BlockLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] += x;
	G_BlockLine(start, end, 0x00000ff, duration);
	G_BlockLine(start, maxs, 0x00000ff, duration);
	// bottom of box
	VectorCopy(mins, start);
	VectorCopy(mins, end);
	start[0] += x;
	G_BlockLine(start, end, 0x00000ff, duration);
	end[0] = start[0];
	end[1] += y;
	G_BlockLine(start, end, 0x00000ff, duration);
	start[1] = end[1];
	start[0] -= x;
	G_BlockLine(start, end, 0x00000ff, duration);
	G_BlockLine(start, mins, 0x00000ff, duration);
}

//general check for performing certain attacks against others
qboolean G_CanBeEnemy(const gentity_t* self, const gentity_t* enemy)
{
	//ptrs!
	if (!self->inuse || !enemy->inuse || !self->client || !enemy->client)
		return qfalse;

	// no friend, as SP: where an NPC strikes always, a player in SP's missions (two players as long as the server's friendly
	// fire is off)
	if (self->s.eType == ET_NPC ? self->s.NPC_class != CLASS_VEHICLE
		: bg_spMoves && (enemy->s.eType == ET_NPC || !g_friendlyFire.integer))
		return G_KickFoe(self, enemy);

	if (level.gametype < GT_TEAM)
		return qtrue;

	if (g_friendlyFire.integer)
		return qtrue;

	if (OnSameTeam(self, enemy))
		return qfalse;

	return qtrue;
}

//This function gets the attack power which is used to decide broken parries,
//knockaways, and numerous other things. It is not directly related to the
//actual amount of damage done, however. -rww
static QINLINE int g_saber_attack_power(gentity_t* ent, const qboolean attacking)
{
	assert(ent && ent->client);

	int base_level = ent->client->ps.fd.saberAnimLevel;

	if (base_level == SS_BLASTER)
	{
		base_level = SS_DESANN; // SS_BLASTER: Desann's power
	}

	//Give "medium" strength for the two special stances.
	if (base_level == SS_DUAL)
	{
		base_level = 2;
	}
	else if (base_level == SS_STAFF)
	{
		base_level = 2;
	}

	if (attacking)
	{
		//the attacker gets a boost to help penetrate defense.
		//General boost up so the individual levels make a bigger difference.
		base_level *= 2;

		base_level++;

		//Get the "speed" of the swing, roughly, and add more power
		//to the attack based on it.
		if (ent->client->lastSaberStorageTime >= level.time - 50 &&
			ent->client->olderIsValid)
		{
			vec3_t v_sub = { 0 };
			int tolerance_amt = 0;

			//We want different "tolerance" levels for adding in the distance of the last swing
			//to the base power level depending on which stance we are using. Otherwise fast
			//would have more advantage than it should since the animations are all much faster.
			switch (ent->client->ps.fd.saberAnimLevel)
			{
			case SS_STRONG:
				tolerance_amt = 8;
				break;
			case SS_MEDIUM:
				tolerance_amt = 16;
				break;
			case SS_FAST:
				tolerance_amt = 24;
				break;
			default: //dual, staff, etc.
				tolerance_amt = 16;
				break;
			}

			VectorSubtract(ent->client->lastSaberBase_Always, ent->client->olderSaberBase, v_sub);
			int swing_dist = (int)VectorLength(v_sub);

			while (swing_dist > 0)
			{
				//I would like to do something more clever. But I suppose this works, at least for now.
				base_level++;
				swing_dist -= tolerance_amt;
			}
		}

#ifndef FINAL_BUILD
		if (g_saberDebugPrint.integer > 1)
		{
			Com_Printf("Client %i: ATT STR: %i\n", ent->s.number, base_level);
		}
#endif
	}

	if (ent->client->ps.brokenLimbs & 1 << BROKENLIMB_RARM || ent->client->ps.brokenLimbs & 1 <<
		BROKENLIMB_LARM)
	{
		//We're very weak when one of our arms is broken
		base_level *= 0.3;
	}

	//Cap at reasonable values now.
	if (base_level < 1)
	{
		base_level = 1;
	}
	else if (base_level > 16)
	{
		base_level = 16;
	}

	if (level.gametype == GT_POWERDUEL &&
		ent->client->sess.duelTeam == DUELTEAM_LONE)
	{
		//get more power then
		return base_level * 2;
	}
	if (attacking && level.gametype == GT_SIEGE)
	{
		//in siege, saber battles should be quicker and more biased toward the attacker
		return base_level * 3;
	}

	return base_level;
}

void WP_ActivateSaber(gentity_t* self)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->NPC &&
		self->client->ps.forceHandExtend == HANDEXTEND_JEDITAUNT &&
		self->client->ps.forceHandExtendTime - level.time > 200)
	{
		//if we're an NPC and in the middle of a taunt then stop it
		self->client->ps.forceHandExtend = HANDEXTEND_NONE;
		self->client->ps.forceHandExtendTime = 0;
	}
	else if (self->client->ps.fd.forceGripCripple)
	{
		//can't activate saber while being gripped
		return;
	}

	if (self->client->ps.saberHolstered == 2 && self->watertype != CONTENTS_WATER)
	{
		self->client->ps.saberHolstered = 0;
		if (self->client->saber[0].soundOn)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[0].soundOn);
		}

		if (self->client->saber[1].soundOn)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[1].soundOn);
		}
	}
}

#define PROPER_THROWN_VALUE 999 //Ah, well..

void WP_SaberUpdateSelf(gentity_t* ent)
{
	//  ent must exist
	if (!ent)
	{
		return; // cannot free a NULL pointer
	}

	//  check for invalid owner
	if (ent->r.ownerNum == ENTITYNUM_NONE)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	gentity_t* owner = &g_entities[ent->r.ownerNum];

	// validate owner
	if (!owner->inuse || !owner->client)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	playerState_t* ps = &owner->client->ps;

	// Saber is thrown
	if (ps->saberInFlight && owner->health > 0)
	{
		ent->genericValue5 = PROPER_THROWN_VALUE;
		ent->nextthink = level.time;
		return;
	}

	ent->genericValue5 = 0;
	ent->s.saberHolstered = 0; // (WP_LostSaberGoesOut: he has it in his hand)

	// Conditions where saber should NOT block
	const qboolean saberInactive =
		ps->weapon != WP_SABER ||
		(ps->pm_flags & PMF_FOLLOW) ||
		owner->client->sess.sessionTeam == TEAM_SPECTATOR ||
		owner->client->tempSpectate >= level.time ||
		owner->health < 1 ||
		BG_SabersOff(ps) ||
		(!ps->fd.forcePowerLevel[FP_SABER_OFFENSE] && owner->s.eType != ET_NPC);

	if (saberInactive)
	{
		ent->r.contents = 0;
		ent->clipmask = 0;
	}
	else
	{
		// Debug box
		if ((d_saberInfo.integer || g_DebugSaberCombat.integer) &&
			!PM_SaberInAttack(ps->saberMove))
		{
			vec3_t dbg_mins = { 0 }, dbg_maxs = { 0 };
			VectorAdd(ent->r.currentOrigin, ent->r.mins, dbg_mins);
			VectorAdd(ent->r.currentOrigin, ent->r.maxs, dbg_maxs);
			G_DebugBlockBoxLines(dbg_mins, dbg_maxs, 10.0f / (float)sv_fps.integer * 100);
		}

		// Enable saber collision only when owner has recent blade storage
		if (ent->r.contents != CONTENTS_LIGHTSABER)
		{
			if (level.time - owner->client->lastSaberStorageTime <= 200)
			{
				ent->r.contents = CONTENTS_LIGHTSABER;
				ent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
			}
		}
		else
		{
			ent->r.contents = CONTENTS_LIGHTSABER;
			ent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
		}
	}

	trap->LinkEntity((sharedEntity_t*)ent);
	ent->nextthink = level.time;
}

static void WP_SaberGotHit(const gentity_t* self, gentity_t* other, trace_t* trace)
{
	const gentity_t* own = &g_entities[self->r.ownerNum];

	if (!own || !own->client)
	{
	}

	//Do something here..? Was handling projectiles here, but instead they're now handled in their own functions.
}

#define SABER_BOX_SIZE 8.0f
#define SABER_BIG_BOX_SIZE 16.0f

static QINLINE void WP_SetSaberBoxSize(gentity_t* saberent)
{
	assert(saberent && saberent->inuse);

	gentity_t* owner = NULL;

	// Resolve owner
	const int ownerNum = saberent->r.ownerNum;
	if (ownerNum >= 0 && ownerNum < ENTITYNUM_WORLD)
	{
		gentity_t* test = &g_entities[ownerNum];
		if (test->inuse && test->client)
			owner = test;
	}

	if (!owner)
	{
#ifdef _DEBUG
		Com_Printf("^3WARNING:^7 Saber entity %d has no valid owner (ownerNum=%d)\n",
			saberent->s.number, saberent->r.ownerNum);
#endif
		return;
	}

	const qboolean dualSabers = (owner->client->saber[1].model[0] != 0);

	// Helper: zero the blocking box
#define ZERO_BOX() \
        VectorSet(saberent->r.mins, 0, 0, 0); \
        VectorSet(saberent->r.maxs, 0, 0, 0)

	// Helper: default big box
#define DEFAULT_BOX() \
        VectorSet(saberent->r.mins, -SABER_BOX_SIZE, -SABER_BOX_SIZE, -SABER_BOX_SIZE); \
        VectorSet(saberent->r.maxs,  SABER_BIG_BOX_SIZE, SABER_BIG_BOX_SIZE, SABER_BIG_BOX_SIZE)

	// Determine forced blocking blades
	qboolean alwaysBlock[MAX_SABERS][MAX_BLADES] = { qfalse };
	qboolean forceBlock = qfalse;

	if (PM_SaberInBrokenParry(owner->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(owner->client->ps.torsoAnim))
	{
		for (int s = 0; s < MAX_SABERS; s++)
		{
			if (s > 0 && !dualSabers)
				continue;

			const saberInfo_t* saber = &owner->client->saber[s];

			if (saber->saberFlags2 & SFL2_ALWAYS_BLOCK)
			{
				for (int b = 0; b < saber->numBlades; b++)
				{
					alwaysBlock[s][b] = qtrue;
					forceBlock = qtrue;
				}
			}

			if (saber->bladeStyle2Start > 0 &&
				(saber->saberFlags2 & SFL2_ALWAYS_BLOCK2))
			{
				for (int b = saber->bladeStyle2Start; b < saber->numBlades; b++)
				{
					alwaysBlock[s][b] = qtrue;
					forceBlock = qtrue;
				}
			}
		}

		if (!forceBlock)
		{
			ZERO_BOX();
			return;
		}
	}

	// Storage timeout checks
	if (level.time - owner->client->lastSaberStorageTime > 200)
	{
		DEFAULT_BOX();
		return;
	}

	if (owner->client->saber &&
		level.time - owner->client->saber[0].blade[0].storageTime > 100)
	{
		DEFAULT_BOX();
		return;
	}

	// Holster logic
	const int holstered = owner->client->ps.saberHolstered;

	if (dualSabers || owner->client->saber[0].numBlades > 1)
	{
		if (holstered > 1)
		{
			ZERO_BOX();
			return;
		}
	}
	else
	{
		if (holstered > 0)
		{
			ZERO_BOX();
			return;
		}
	}

	// Begin box expansion
	VectorCopy(saberent->r.currentOrigin, saberent->r.mins);
	VectorCopy(saberent->r.currentOrigin, saberent->r.maxs);

	for (int axis = 0; axis < 3; axis++)
	{
		for (int s = 0; s < MAX_SABERS; s++)
		{
			const saberInfo_t* saber = &owner->client->saber[s];
			if (!saber->model[0])
				break;

			if (dualSabers && holstered == 1 && s == 1)
				continue;

			for (int b = 0; b < saber->numBlades; b++)
			{
				if (b > 0 && !dualSabers && saber->numBlades > 1 && holstered == 1)
					break;

				if (forceBlock && !alwaysBlock[s][b])
					continue;

				vec3_t org = { 0 }, tip = { 0 };
				VectorCopy(saber->blade[b].muzzlePoint, org);
				VectorMA(org, saber->blade[b].lengthMax, saber->blade[b].muzzleDir, tip);

				if (org[axis] < saberent->r.mins[axis]) saberent->r.mins[axis] = org[axis];
				if (tip[axis] < saberent->r.mins[axis]) saberent->r.mins[axis] = tip[axis];

				if (org[axis] > saberent->r.maxs[axis]) saberent->r.maxs[axis] = org[axis];
				if (tip[axis] > saberent->r.maxs[axis]) saberent->r.maxs[axis] = tip[axis];
			}
		}
	}

	// Convert world-space extents to local-space extents
	VectorSubtract(saberent->r.mins, saberent->r.currentOrigin, saberent->r.mins);
	VectorSubtract(saberent->r.maxs, saberent->r.currentOrigin, saberent->r.maxs);
}

void wp_saber_init_blade_data(const gentity_t* ent)
{
	gentity_t* saberent = NULL;
	int i = 0;

	while (i < level.num_entities)
	{
		//make sure there are no other saber entities floating around that think they belong to this client.
		gentity_t* check_ent = &g_entities[i];

		if (check_ent->inuse && check_ent->neverFree &&
			check_ent->r.ownerNum == ent->s.number &&
			check_ent->classname && check_ent->classname[0] &&
			!Q_stricmp(check_ent->classname, "lightsaber"))
		{
			if (saberent)
			{
				//already have one
				check_ent->neverFree = qfalse;
				check_ent->think = G_FreeEntity;
				check_ent->nextthink = level.time;
			}
			else
			{
				//hmm.. well then, take it as my own.
				//free the bitch but don't issue a kg2 to avoid overflowing clients.
				check_ent->s.modelGhoul2 = 0;
				G_FreeEntity(check_ent);

				//now init it manually and reuse this ent slot.
				G_InitGentity(check_ent);
				saberent = check_ent;
			}
		}

		i++;
	}

	//We do not want the client to have any real knowledge of the entity whatsoever. It will only
	//ever be used on the server.
	if (!saberent)
	{
		//ok, make one then
		saberent = G_Spawn();
	}
	ent->client->ps.saberEntityNum = ent->client->saberStoredIndex = saberent->s.number;
	saberent->classname = "lightsaber";

	saberent->neverFree = qtrue; //the saber being removed would be a terrible thing.

	saberent->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	saberent->r.ownerNum = ent->s.number;

	saberent->clipmask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	WP_SetSaberBoxSize(saberent);

	saberent->mass = 10;

	saberent->s.eFlags |= EF_NODRAW;
	saberent->r.svFlags |= SVF_NOCLIENT;

	saberent->s.modelGhoul2 = 1;
	//should we happen to be removed (we belong to an NPC and he is removed) then
	//we want to attempt to remove our g2 instance on the client in case we had one.

	saberent->touch = WP_SaberGotHit;

	saberent->think = WP_SaberUpdateSelf;
	saberent->genericValue5 = 0;
	saberent->nextthink = level.time + 50;

	saberSpinSound = G_SoundIndex("sound/weapons/saber/saberspin.wav");
}

#define LOOK_DEFAULT_SPEED	0.15f

static QINLINE qboolean G_CheckLookTarget(const gentity_t* ent, vec3_t look_angles, float* looking_speed)
{
	if (ent->s.eType == ET_NPC &&
		ent->s.m_iVehicleNum &&
		ent->s.NPC_class != CLASS_VEHICLE)
	{
		//an NPC bolted to a vehicle should just look around randomly
		if (TIMER_Done(ent, "lookAround"))
		{
			ent->NPC->shootAngles[YAW] = flrand(0, 360);
			TIMER_Set(ent, "lookAround", Q_irand(500, 3000));
		}
		VectorSet(look_angles, 0, ent->NPC->shootAngles[YAW], 0);
		return qtrue;
	}
	//Now calc head angle to lookTarget, if any
	if (ent->client->renderInfo.lookTarget >= 0 && ent->client->renderInfo.lookTarget < ENTITYNUM_WORLD)
	{
		vec3_t look_dir = { 0 }, look_org = { 0 }, eye_org = { 0 };

		if (ent->client->renderInfo.lookMode == LM_ENT)
		{
			const gentity_t* look_cent = &g_entities[ent->client->renderInfo.lookTarget];
			if (look_cent)
			{
				if (look_cent != ent->enemy)
				{
					//We turn heads faster than headbob speed, but not as fast as if watching an enemy
					*looking_speed = LOOK_DEFAULT_SPEED;
				}
				if (look_cent->client)
				{
					VectorCopy(look_cent->client->renderInfo.eyePoint, look_org);
				}
				else if (look_cent->inuse && !VectorCompare(look_cent->r.currentOrigin, vec3_origin))
				{
					VectorCopy(look_cent->r.currentOrigin, look_org);
				}
				else
				{
					//at origin of world
					return qfalse;
				}
				//Look in dir of lookTarget
			}
		}
		else if (ent->client->renderInfo.lookMode == LM_INTEREST && ent->client->renderInfo.lookTarget > -1 && ent->
			client->renderInfo.lookTarget < MAX_INTEREST_POINTS)
		{
			VectorCopy(level.interestPoints[ent->client->renderInfo.lookTarget].origin, look_org);
		}
		else
		{
			return qfalse;
		}

		VectorCopy(ent->client->renderInfo.eyePoint, eye_org);

		VectorSubtract(look_org, eye_org, look_dir);

		vectoangles(look_dir, look_angles);

		for (int i = 0; i < 3; i++)
		{
			look_angles[i] = AngleNormalize180(look_angles[i]);
			ent->client->renderInfo.eyeAngles[i] = AngleNormalize180(ent->client->renderInfo.eyeAngles[i]);
		}
		AnglesSubtract(look_angles, ent->client->renderInfo.eyeAngles, look_angles);
		return qtrue;
	}

	return qfalse;
}

//rww - attempted "port" of the SP version which is completely client-side and
//uses illegal gentity access. I am trying to keep this from being too
//bandwidth-intensive.
//This is primarily droid stuff I guess, I'm going to try to handle all humanoid
//NPC stuff in with the actual player stuff if possible.
void NPC_SetBoneAngles(gentity_t* ent, const char* bone, vec3_t angles);

static QINLINE void G_G2NPCAngles(gentity_t* ent, matrix3_t legs, vec3_t angles)
{
	//===========================
	// Safety: validate pointers
	//===========================
	if (!ent)
	{
		return; // cannot operate on NULL entity
	}

	if (!ent->client)
	{
		return; // no client data → nothing to animate
	}

	//===========================
	// Only certain NPC classes use this logic
	//===========================
	const int npcClass = ent->client->NPC_class;

	if (npcClass != CLASS_PROBE &&
		npcClass != CLASS_R2D2 &&
		npcClass != CLASS_R5D2 &&
		npcClass != CLASS_ATST)
	{
		return; // other classes do not use this bone‑angle logic
	}

	//===========================
	// Local working variables
	//===========================
	vec3_t trailing_legs_angles = { 0.0f, 0.0f, 0.0f };
	vec3_t look_angles = { 0 };
	vec3_t view_angles = { 0 };

	const char* cranium_bone = "cranium";

	//===========================
	// Determine base angles
	//===========================
	if (ent->s.eType == ET_NPC &&
		ent->s.m_iVehicleNum != 0 &&
		ent->s.NPC_class != CLASS_VEHICLE)
	{
		// NPC bolted to a vehicle uses full body angles
		VectorCopy(ent->r.currentAngles, angles);
	}
	else
	{
		// Otherwise use view yaw only
		VectorCopy(ent->client->ps.viewangles, angles);
		angles[PITCH] = 0.0f;
	}

	//===========================
	// Prepare view → look angles
	//===========================
	VectorCopy(ent->client->ps.viewangles, view_angles);
	view_angles[PITCH] *= 0.5f; // droids pitch slower
	VectorCopy(view_angles, look_angles);

	//===========================
	// AT‑ST special torso pitch
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// (2026-12-20, Jace: "AT ST bugging out. The head turns in the wrong way") only the body's pitch here, half the
		// view's, no yaw (as the original and SP, cg_players.cpp). Its yaw came along: the cgame draws the whole walker
		// turned to its yaw already (cg_players.c CG_G2PlayerAngles), so the cockpit was turned by the world yaw once
		// more (walking at a player at yaw 135 it looked to the side), and it could not tilt down at an enemy at its feet
		vec3_t body_pitch = { view_angles[PITCH], 0.0f, 0.0f };
		NPC_SetBoneAngles(ent, "thoracic", body_pitch);
	}

	// Droids cannot roll or pitch their head
	look_angles[PITCH] = 0.0f;
	look_angles[ROLL] = 0.0f;

	//===========================
	// AT‑ST trailing legs logic
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// (2026-12-20) its legs are where the cgame draws them, at its yaw (SP's CG_ATSTLegsYaw lets them trail behind;
		// MP's cgame turns the whole walker): the head below turns relative to them, as SP's does to its legs. With yaw
		// 0 here it got the world yaw as its turn
		trailing_legs_angles[YAW] = ent->client->ps.viewangles[YAW];
		AnglesToAxis(trailing_legs_angles, legs);
	}
	else
	{
		// FIXME: original comment preserved
		// needs proper legs.yawing handling
	}

	//===========================
	// Look‑target smoothing
	//===========================
	{
		float looking_speed = 0.3f;
		const qboolean looking = (G_CheckLookTarget(ent, look_angles, &looking_speed)) ? qtrue : qfalse;

		// Droids cannot pitch or roll
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;

		if (looking == qtrue)
		{
			// Keep smoothing active for 1 second after losing target
			ent->client->renderInfo.lookingDebounceTime = level.time + 1000;
		}
	}

	//===========================
	// Smooth head turning
	//===========================
	if (ent->client->renderInfo.lookingDebounceTime > level.time)
	{
		vec3_t old_look_angles = { 0 };
		VectorCopy(ent->client->renderInfo.lastHeadAngles, old_look_angles);

		// Normalize yaw
		look_angles[YAW] = AngleNormalize180(look_angles[YAW]);

		// Lerp toward new yaw
		if (VectorCompare(old_look_angles, look_angles) == qfalse)
		{
			look_angles[YAW] =
				old_look_angles[YAW] +
				(look_angles[YAW] - old_look_angles[YAW]) * 0.4f;
		}

		// Store for next frame
		VectorCopy(look_angles, ent->client->renderInfo.lastHeadAngles);
	}
	else
	{
		// No smoothing needed
		VectorCopy(look_angles, ent->client->renderInfo.lastHeadAngles);
	}

	//===========================
	// Final yaw adjustments
	//===========================
	if (npcClass == CLASS_ATST)
	{
		// AT‑ST head yaw relative to leg yaw
		VectorCopy(ent->client->ps.viewangles, look_angles);
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;
		look_angles[YAW] -= trailing_legs_angles[YAW];
	}
	else
	{
		// Other droids: yaw relative to body yaw
		look_angles[PITCH] = 0.0f;
		look_angles[ROLL] = 0.0f;
		look_angles[YAW] -= ent->client->ps.viewangles[YAW];
	}

	//===========================
	// Apply final head angles
	//===========================
	NPC_SetBoneAngles(ent, cranium_bone, look_angles);
}

static QINLINE void G_G2PlayerAngles(gentity_t* ent, matrix3_t legs, vec3_t legs_angles)
{
	qboolean t_pitching = qfalse,
		t_yawing = qfalse,
		l_yawing = qfalse;
	float t_yaw_angle = ent->client->ps.viewangles[YAW],
		t_pitch_angle = 0,
		l_yaw_angle = ent->client->ps.viewangles[YAW];

	const int ci_legs = ent->client->ps.legsAnim;
	const int ci_torso = ent->client->ps.torsoAnim;

	vec3_t lerp_org = { 0 }, lerp_ang = { 0 };

	if (ent->s.eType == ET_NPC && ent->client)
	{
		//sort of hacky, but it saves a pretty big load off the server
		int i = 0;

		//If no real clients are in the same PVS then don't do any of this stuff, no one can see him anyway!
		while (i < MAX_CLIENTS)
		{
			const gentity_t* clEnt = &g_entities[i];

			if (clEnt && clEnt->inuse && clEnt->client &&
				trap->InPVS(clEnt->client->ps.origin, ent->client->ps.origin))
			{
				//this client can see him
				break;
			}

			i++;
		}

		if (i == MAX_CLIENTS)
		{
			//no one can see him, just return
			return;
		}
	}

	VectorCopy(ent->client->ps.origin, lerp_org);
	VectorCopy(ent->client->ps.viewangles, lerp_ang);

	if (BG_BendsToView(&ent->s, ent->localAnimIndex))
	{
		vec3_t tur_angles = { 0 };
		// (as SP and as the clients draw them: the creatures and droids with skeletons of their own too)
		vec3_t look_angles = { 0 };
		const entityState_t* emplaced = NULL;
		const int motion_bolt = BG_AnimSetIsHumanoidLike(ent->localAnimIndex) ? ent->client->renderInfo.motionBolt
			: trap->G2API_AddBolt(ent->ghoul2, 0, "Motion");
		const qboolean rancor = BG_SkeletonClass(ent->s.NPC_class, ent->localAnimIndex) == CLASS_RANCOR ? qtrue : qfalse;
		entityState_t* es = &ent->s;
		entityState_t still = { 0 };

		if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
		{
			// the traces and bolts of the game take a figure to stand at its view's yaw (sv_world.cpp): on such a skeleton
			// the legs stay there, only the back and the head bend. The clients turn its legs the way it goes
			still = ent->s;
			VectorClear(still.pos.trDelta);
			es = &still;
		}

		if (ent->client->ps.hasLookTarget)
		{
			vec3_t look_from = { 0 };
			VectorCopy(ent->client->ps.origin, look_from);
			if (rancor)
			{
				look_from[2] += ent->r.maxs[2] * 0.6f; // (for the bend of its back, BG_RancorBackPitch)
			}
			else if (!g_entities[ent->client->ps.lookTarget].client)
			{
				look_from[2] += ent->client->ps.viewheight; // (a thing, a marker: from his eyes)
			}
			VectorSubtract(g_entities[ent->client->ps.lookTarget].r.currentOrigin, look_from, look_angles);
			vectoangles(look_angles, look_angles);
			ent->client->lookTime = level.time + 1000;
		}
		else
		{
			VectorCopy(ent->client->ps.viewangles, look_angles); // (it was his place on the map)
		}
		if (!rancor)
		{
			// up and down the head goes half of the view's way, as SP (BG_G2PlayerAngles takes the whole view off again)
			look_angles[PITCH] = AngleNormalize180(ent->client->ps.viewangles[PITCH]) * 1.5f;
		}

		if (ent->client->ps.emplacedIndex)
		{
			emplaced = &g_entities[ent->client->ps.emplacedIndex].s;
		}

		BG_G2PlayerAngles(ent->ghoul2, motion_bolt, es, level.time, lerp_org, lerp_ang,
			legs,
			legs_angles, &t_yawing, &t_pitching, &l_yawing, &t_yaw_angle, &t_pitch_angle, &l_yaw_angle,
			FRAMETIME,
			tur_angles,
			ent->modelScale, ci_legs, ci_torso, &ent->client->corrTime, look_angles,
			ent->client->lastHeadAngles,
			ent->client->lookTime, emplaced, NULL, ent->client->ps.ManualBlockingFlags, ent->localAnimIndex);

		if (ent->client->ps.heldByClient && ent->client->ps.heldByClient <= MAX_CLIENTS)
		{
			//then put our arm in this client's hand
			//is index+1 because index 0 is valid.
			const int held_by_index = ent->client->ps.heldByClient - 1;
			gentity_t* other = &g_entities[held_by_index];
			int l_hand_bolt = 0;

			if (other && other->inuse && other->client && other->ghoul2)
			{
				l_hand_bolt = trap->G2API_AddBolt(other->ghoul2, 0, "*l_hand");
			}
			else
			{
				//they left the game, perhaps?
				ent->client->ps.heldByClient = 0;
				return;
			}

			if (l_hand_bolt)
			{
				mdxaBone_t boltMatrix = { 0 };
				vec3_t bolt_org = { 0 };
				vec3_t t_angles = { 0 };

				VectorCopy(other->client->ps.viewangles, t_angles);
				t_angles[PITCH] = t_angles[ROLL] = 0;

				trap->G2API_GetBoltMatrix(other->ghoul2, 0, l_hand_bolt, &boltMatrix, t_angles,
					other->client->ps.origin,
					level.time, 0, other->modelScale);
				bolt_org[0] = boltMatrix.matrix[0][3];
				bolt_org[1] = boltMatrix.matrix[1][3];
				bolt_org[2] = boltMatrix.matrix[2][3];

				BG_IK_MoveArm(ent->ghoul2, l_hand_bolt, level.time, &ent->s, G_EntAnims(ent), ent->client->ps.torsoAnim/*BOTH_DEAD1*/,
					bolt_org, &ent->client->ikStatus,
					ent->client->ps.origin, ent->client->ps.viewangles, ent->modelScale, 500, qfalse);
			}
		}
		else if (ent->client->ikStatus)
		{
			//make sure we aren't IKing if we don't have anyone to hold onto us.
			int l_hand_bolt = 0;

			if (ent && ent->inuse)
			{
				if (ent->client && ent->ghoul2)
				{
					l_hand_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_hand");
				}
				else
				{
					//This shouldn't happen, but just in case it does, we'll have a failsafe.
					ent->client->ikStatus = qfalse;
				}
			}

			if (l_hand_bolt)
			{
				BG_IK_MoveArm(ent->ghoul2, l_hand_bolt, level.time, &ent->s, G_EntAnims(ent),
					ent->client->ps.torsoAnim/*BOTH_DEAD1*/, vec3_origin, &ent->client->ikStatus,
					ent->client->ps.origin, ent->client->ps.viewangles, ent->modelScale, 500, qtrue);
			}
		}
	}
	else if (ent->m_pVehicle && ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	{
		vec3_t look_angles = { 0 };

		VectorCopy(ent->client->ps.viewangles, legs_angles);
		legs_angles[PITCH] = 0;
		AnglesToAxis(legs_angles, legs);

		VectorCopy(ent->client->ps.viewangles, look_angles);
		look_angles[YAW] = look_angles[ROLL] = 0;
		if (BG_VehicleModern(ent->m_pVehicle) && ent->m_pVehicle->m_pPilot && ent->m_pVehicle->m_pPilot->playerState)
		{
			//(2026-12-12) g_vehicleModernControls: the head also turns toward the pilot's view, as far as lookYaw - the
			//muzzles go with it (WalkerNPC.c; the cgame turns the head it draws the same way, cg_players.c)
			look_angles[YAW] = BG_WalkerHeadYaw(ent->m_pVehicle->m_pVehicleInfo,
				ent->m_pVehicle->m_pPilot->playerState->viewangles[YAW], ent->client->ps.viewangles[YAW]);
		}

		BG_G2ATSTAngles(ent->ghoul2, level.time, look_angles);
	}
	else if (ent->NPC)
	{
		//an NPC not using a humanoid skeleton, do special angle stuff.
		if (ent->s.eType == ET_NPC &&
			ent->s.NPC_class == CLASS_VEHICLE &&
			ent->m_pVehicle &&
			ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			//fighters actually want to take pitch and roll into account for the axial angles
			VectorCopy(ent->client->ps.viewangles, legs_angles);
			AnglesToAxis(legs_angles, legs);
		}
		else
		{
			G_G2NPCAngles(ent, legs, legs_angles);
		}
	}
}

#define SABER_NO_DAMAGE 0
#define SABER_NONATTACK_DAMAGE 1
#define SABER_TRANSITION_DAMAGE 2

static float calc_trace_fraction(vec3_t start, vec3_t end, vec3_t endpos)
{
	const float fulldist = VectorDistance(start, end);
	const float dist = VectorDistance(start, endpos);

	if (fulldist > 0)
	{
		if (dist > 0)
		{
			return dist / fulldist;
		}
		return 0;
	}
	//I'm going to let it return 1 when the EndPos = End = Start
	return 1;
}

extern qboolean G_SaberSliceFleshAt(gentity_t* ent, int model_index, const vec3_t point); // g_combat.c

// the yaw a man's figure was posed with on the server: his legs' (WP_SaberPositionUpdate), his view's when nobody posed him
static float WP_FigureYaw(const gentity_t* ent)
{
	const renderInfo_t* ri = &ent->client->renderInfo;

	return level.time - ri->mPCalcTime <= 100 ? ri->legsYaw : ent->client->ps.viewangles[YAW];
}

static QINLINE qboolean G_G2TraceCollide(trace_t* tr, vec3_t last_valid_start, vec3_t last_valid_end,
	vec3_t trace_mins,
	vec3_t trace_maxs)
{
	//Hit the ent with the normal trace, try the collision trace.
	G2Trace_t g2_trace = { 0 };
	int t_n = 0;
	float f_radius = 0;

	if (!d_saberGhoul2Collision.integer)
	{
		return qfalse;
	}

	if (!g_entities[tr->entityNum].inuse)
	{
		//don't do perpoly on corpses.
		return qfalse;
	}

	if (trace_mins[0] ||
		trace_mins[1] ||
		trace_mins[2] ||
		trace_maxs[0] ||
		trace_maxs[1] ||
		trace_maxs[2])
	{
		f_radius = (trace_maxs[0] - trace_mins[0]) / 2.0f;
	}

	memset(&g2_trace, 0, sizeof g2_trace);

	while (t_n < MAX_G2_COLLISIONS)
	{
		g2_trace[t_n].mEntityNum = -1;
		t_n++;
	}
	gentity_t* g2_hit = &g_entities[tr->entityNum];

	if (g2_hit && g2_hit->inuse && g2_hit->ghoul2)
	{
		vec3_t angles = { 0 };
		vec3_t g2_hit_origin = { 0 };

		angles[ROLL] = angles[PITCH] = 0;

		if (g2_hit->client)
		{
			VectorCopy(g2_hit->client->ps.origin, g2_hit_origin);
			angles[YAW] = WP_FigureYaw(g2_hit); // (as SP: the view's yaw turned a man who walks sideways away from his figure)
		}
		else
		{
			VectorCopy(g2_hit->r.currentOrigin, g2_hit_origin);
			angles[YAW] = g2_hit->r.currentAngles[YAW];
		}

		if (com_optvehtrace.integer &&
			g2_hit->s.eType == ET_NPC &&
			g2_hit->s.NPC_class == CLASS_VEHICLE &&
			g2_hit->m_pVehicle)
		{
			trap->G2API_CollisionDetectCache(g2_trace, g2_hit->ghoul2, angles, g2_hit_origin, level.time,
				g2_hit->s.number,
				last_valid_start, last_valid_end, g2_hit->modelScale, 0,
				g_g2TraceLod.integer,
				f_radius);
		}
		else
		{
			trap->G2API_CollisionDetect(g2_trace, g2_hit->ghoul2, angles, g2_hit_origin, level.time, g2_hit->s.number,
				last_valid_start, last_valid_end, g2_hit->modelScale, 0, g_g2TraceLod.integer,
				f_radius);
		}

		// DH 2026-12-03 (as SP: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl
		// da nichts mehr ist"): a hit on flesh the cuts of this body took away is no hit - it is only there unseen
		// (g_combat.c G_SaberSliceFleshAt; g_saberSliceGone 0 = as before). The nearest record that is flesh counts.
		int flesh_rec = 0;
		while (flesh_rec < MAX_G2_COLLISIONS && g2_trace[flesh_rec].mEntityNum == g2_hit->s.number && g2_hit->saberSliceCount > 0
			&& !G_SaberSliceFleshAt(g2_hit, g2_trace[flesh_rec].mModelindex, g2_trace[flesh_rec].mCollisionPosition))
		{
			flesh_rec++;
		}
		if (flesh_rec >= MAX_G2_COLLISIONS || g2_trace[flesh_rec].mEntityNum != g2_hit->s.number)
		{
			tr->fraction = 1.0f;
			tr->entityNum = ENTITYNUM_NONE;
			tr->startsolid = 0;
			tr->allsolid = 0;
			return qfalse;
		}
		//The ghoul2 trace result matches, so copy the collision position into the trace endpos and send it back.
		VectorCopy(g2_trace[flesh_rec].mCollisionPosition, tr->endpos);
		VectorCopy(g2_trace[flesh_rec].mCollisionNormal, tr->plane.normal);
		tr->fraction = calc_trace_fraction(last_valid_start, last_valid_end, tr->endpos);

		if (g2_hit->client)
		{
			g2_hit->client->g2LastSurfaceHit = g2_trace[flesh_rec].mSurfaceIndex;
			g2_hit->client->g2LastSurfaceTime = level.time;
			g2_hit->client->g2LastSurfaceModel = g2_trace[flesh_rec].mModelindex;
		}
		return qtrue;
	}

	return qfalse;
}

// Returns qtrue if point P lies inside triangle ABC (barycentric method)
static qboolean PointInTriangle_Barycentric(
	const vec3_t P,
	const vec3_t A,
	const vec3_t B,
	const vec3_t C)
{
	vec3_t v0 = { 0 }, v1 = { 0 }, v2 = { 0 };
	VectorSubtract(B, A, v0);
	VectorSubtract(C, A, v1);
	VectorSubtract(P, A, v2);

	float dot00 = DotProduct(v0, v0);
	float dot01 = DotProduct(v0, v1);
	float dot02 = DotProduct(v0, v2);
	float dot11 = DotProduct(v1, v1);
	float dot12 = DotProduct(v1, v2);

	float denom = dot00 * dot11 - dot01 * dot01;
	if (denom == 0.0f)
	{
		// Degenerate triangle (zero area)
		return qfalse;
	}

	float invDenom = 1.0f / denom;
	float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
	float v = (dot00 * dot12 - dot01 * dot02) * invDenom;

	return (u >= 0.0f && v >= 0.0f && (u + v) <= 1.0f);
}

typedef struct saber_face_s
{
	vec3_t v1;
	vec3_t v2;
	vec3_t v3;
} saber_face_t;

// build faces around blade for collision checking -rww
static void g_build_saber_faces(
	const vec3_t base,
	const vec3_t tip,
	float radius,
	const vec3_t fwd,
	const vec3_t right,
	int* f_num,
	saber_face_t** f_list)
{
	static saber_face_t faces[12];
	int i = 0;
	const float* d1 = NULL;
	const float* d2 = NULL;
	vec3_t inv_fwd = { 0 };
	vec3_t inv_right = { 0 };

	VectorCopy(fwd, inv_fwd);
	VectorInverse(inv_fwd);
	VectorCopy(right, inv_right);
	VectorInverse(inv_right);

	while (i < 8)
	{
		if (i < 2)
		{
			// "left" surface
			d1 = fwd;
			d2 = inv_right;
		}
		else if (i < 4)
		{
			// "right" surface
			d1 = fwd;
			d2 = right;
		}
		else if (i < 6)
		{
			// "front" surface
			d1 = right;
			d2 = fwd;
		}
		else
		{
			// "back" surface
			d1 = right;
			d2 = inv_fwd;
		}

		// first triangle for this surface
		VectorMA(base, radius / 3.0f, d1, faces[i].v1);
		VectorMA(faces[i].v1, radius / 3.0f, d2, faces[i].v1);

		VectorMA(tip, radius / 3.0f, d1, faces[i].v2);
		VectorMA(faces[i].v2, radius / 3.0f, d2, faces[i].v2);

		VectorMA(tip, -radius / 3.0f, d1, faces[i].v3);
		VectorMA(faces[i].v3, radius / 3.0f, d2, faces[i].v3);

		i++;

		// second triangle for this surface
		VectorMA(tip, -radius / 3.0f, d1, faces[i].v1);
		VectorMA(faces[i].v1, radius / 3.0f, d2, faces[i].v1);

		VectorMA(base, radius / 3.0f, d1, faces[i].v2);
		VectorMA(faces[i].v2, radius / 3.0f, d2, faces[i].v2);

		VectorMA(base, -radius / 3.0f, d1, faces[i].v3);
		VectorMA(faces[i].v3, radius / 3.0f, d2, faces[i].v3);

		i++;
	}

	// top surface
	// face 1
	VectorMA(tip, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, -radius / 3.0f, right, faces[i].v1);

	VectorMA(tip, radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, radius / 3.0f, right, faces[i].v2);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, -radius / 3.0f, right, faces[i].v3);

	i++;

	// face 2
	VectorMA(tip, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, radius / 3.0f, right, faces[i].v1);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, -radius / 3.0f, right, faces[i].v2);

	VectorMA(tip, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, radius / 3.0f, right, faces[i].v3);

	i++;

	// bottom surface
	// face 1
	VectorMA(base, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, -radius / 3.0f, right, faces[i].v1);

	VectorMA(base, radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, radius / 3.0f, right, faces[i].v2);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, -radius / 3.0f, right, faces[i].v3);

	i++;

	// face 2
	VectorMA(base, radius / 3.0f, fwd, faces[i].v1);
	VectorMA(faces[i].v1, radius / 3.0f, right, faces[i].v1);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v2);
	VectorMA(faces[i].v2, -radius / 3.0f, right, faces[i].v2);

	VectorMA(base, -radius / 3.0f, fwd, faces[i].v3);
	VectorMA(faces[i].v3, radius / 3.0f, right, faces[i].v3);

	i++;

	*f_num = i;        // always 12
	*f_list = faces;
}

// collision utility function -rww
// Builds a normalized plane equation from three points: Ax + By + Cz + D = 0
static void g_sab_col_calc_plane_eq(
	const vec3_t x,
	const vec3_t y,
	const vec3_t z,
	float* plane_eq)
{
	// Original unnormalized plane equation
	plane_eq[0] = x[1] * (y[2] - z[2]) + y[1] * (z[2] - x[2]) + z[1] * (x[2] - y[2]);
	plane_eq[1] = x[2] * (y[0] - z[0]) + y[2] * (z[0] - x[0]) + z[2] * (x[0] - y[0]);
	plane_eq[2] = x[0] * (y[1] - z[1]) + y[0] * (z[1] - x[1]) + z[0] * (x[1] - y[1]);
	plane_eq[3] = -(x[0] * (y[1] * z[2] - z[1] * y[2]) +
		y[0] * (z[1] * x[2] - x[1] * z[2]) +
		z[0] * (x[1] * y[2] - y[1] * x[2]));

	// Normalize the normal (A,B,C) and adjust D accordingly
	vec3_t n = { 0 };
	VectorSet(n, plane_eq[0], plane_eq[1], plane_eq[2]);

	float len = VectorLength(n);
	if (len > 0.0f)
	{
		float invLen = 1.0f / len;

		n[0] *= invLen;
		n[1] *= invLen;
		n[2] *= invLen;

		plane_eq[0] = n[0];
		plane_eq[1] = n[1];
		plane_eq[2] = n[2];

		// Recompute D so that the plane still passes through x
		plane_eq[3] = -DotProduct(n, x);
	}
}

// Collision utility function – returns which side of a plane a point lies on.
static int g_sab_col_point_relative_to_plane(
	const vec3_t pos,
	float* side,
	const float* plane_eq)
{
	*side = plane_eq[0] * pos[0] +
		plane_eq[1] * pos[1] +
		plane_eq[2] * pos[2] +
		plane_eq[3];

	if (*side > 0.0f)
		return 1;

	if (*side < 0.0f)
		return -1;

	return 0;
}

// Do actual collision check using generated saber "faces"
static qboolean g_saber_face_collision_check(
	int f_num,
	saber_face_t* f_list,
	const vec3_t atk_start,
	const vec3_t atk_end,
	vec3_t atk_mins,
	vec3_t atk_maxs,
	vec3_t impact_point)
{
	float side = 0.0f, side2 = 0.0f, dist = 0.0f;
	vec3_t dir = { 0 };

	// If mins/maxs are zero, give the saber a default thickness
	if (VectorCompare(atk_mins, vec3_origin) &&
		VectorCompare(atk_maxs, vec3_origin))
	{
		VectorSet(atk_mins, -1.0f, -1.0f, -1.0f);
		VectorSet(atk_maxs, 1.0f, 1.0f, 1.0f);
	}

	// Direction of the saber sweep
	VectorSubtract(atk_end, atk_start, dir);

	for (int i = 0; i < f_num; i++, f_list++)
	{
		float plane_eq[4] = { 0 };
		g_sab_col_calc_plane_eq(f_list->v1, f_list->v2, f_list->v3, plane_eq);

		int side_start = g_sab_col_point_relative_to_plane(atk_start, &side, plane_eq);
		int side_end = g_sab_col_point_relative_to_plane(atk_end, &side2, plane_eq);

		// No crossing of this face's plane
		if (side_start == side_end)
		{
			continue;
		}

		// plane_eq[0..2] is already a normalized normal
		vec3_t plane_normal = { 0 };
		VectorSet(plane_normal, plane_eq[0], plane_eq[1], plane_eq[2]);

		side2 = DotProduct(plane_normal, dir);
		if (side2 == 0.0f)
		{
			// Parallel to plane, skip
			continue;
		}

		dist = side / side2;

		vec3_t point = { 0 };
		VectorMA(atk_start, -dist, dir, point);

		// ---- Option A: conservative thickness test ----
		// 1) Center point
		if (PointInTriangle_Barycentric(point, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(point, impact_point);
			return qtrue;
		}

		// 2) Point offset by atk_mins
		vec3_t p_min = { 0 };
		VectorAdd(point, atk_mins, p_min);
		if (PointInTriangle_Barycentric(p_min, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(p_min, impact_point);
			return qtrue;
		}

		// 3) Point offset by atk_maxs
		vec3_t p_max = { 0 };
		VectorAdd(point, atk_maxs, p_max);
		if (PointInTriangle_Barycentric(p_max, f_list->v1, f_list->v2, f_list->v3))
		{
			VectorCopy(p_max, impact_point);
			return qtrue;
		}
	}

	return qfalse;
}

// Copies all the important data from one trace_t to another.
// Please note that this doesn't transfer ALL of the trace_t data.
static void trace_copy(const trace_t* a, trace_t* b)
{
	b->allsolid = a->allsolid;
	b->contents = a->contents;
	VectorCopy(a->endpos, b->endpos);
	b->entityNum = a->entityNum;
	b->fraction = a->fraction;
	// This is the only thing that's ever really used from the plane data.
	VectorCopy(a->plane.normal, b->plane.normal);
	b->startsolid = a->startsolid;
	b->surfaceFlags = a->surfaceFlags;
}

// Reset the trace to be "blank".
static void trace_clear(trace_t* tr, const vec3_t end)
{
	tr->fraction = 1.0f;
	VectorCopy(end, tr->endpos);
	tr->entityNum = ENTITYNUM_NONE;
}

// check for collision of 2 blades -rww
qboolean WP_SaberIsOff(const gentity_t* self, int saberNum);
qboolean WP_BladeIsOff(const gentity_t* self, int saberNum, int bladeNum);

static qboolean g_saber_collide(
	gentity_t* atk,
	gentity_t* def,
	vec3_t atk_start,
	vec3_t atk_end,
	vec3_t atk_mins,
	vec3_t atk_maxs,
	trace_t* tr)
{
	// Must have a valid defending client with sabers
	if (!def || !def->inuse || !def->client)
	{
		trace_clear(tr, atk_end);
		return qfalse;
	}

	if (def->client->ps.saberHolstered == 2)
	{
		// No sabers on.
		trace_clear(tr, atk_end);
		return qfalse;
	}

	for (int i = 0; i < MAX_SABERS; i++)
	{
		if (WP_SaberIsOff(def, i))
		{
			// Saber is off and can't be used.
			continue;
		}

		if (!def->client->saber[i].model ||
			!def->client->saber[i].model[0])
		{
			continue;
		}

		// Go through each blade on the defender's sabers
		for (int j = 0; j < def->client->saber[i].numBlades; j++)
		{
			if (WP_BladeIsOff(def, i, j))
			{
				// This particular blade is turned off.
				continue;
			}

			const bladeInfo_t* blade = &def->client->saber[i].blade[j];

			if (level.time - blade->storageTime >= 200)
			{
				// Blade data too old, skip.
				continue;
			}

			vec3_t tip = { 0 };
			vec3_t base = { 0 };
			vec3_t right = { 0 };
			vec3_t fwd = { 0 };
			vec3_t v = { 0 };

			// Recently updated: first get base and tip of blade
			VectorCopy(blade->muzzlePoint, base);
			VectorMA(base, blade->lengthMax, blade->muzzleDir, tip);

			// Now get relative angles between the points
			VectorSubtract(tip, base, v);
			vectoangles(v, v);
			AngleVectors(v, NULL, right, fwd);

			// Now build collision faces for this blade
			int           f_num = 0;
			saber_face_t* f_list = NULL;
			g_build_saber_faces(base, tip, blade->radius * 4.0f, fwd, right, &f_num, &f_list);

			if (f_num <= 0)
			{
				continue;
			}

			if (g_saber_face_collision_check(f_num, f_list,
				atk_start, atk_end,
				atk_mins, atk_maxs,
				tr->endpos))
			{
				// Collided: determine the plane of impact for the viewlocking stuff.
				vec3_t result = { 0 };

				tr->fraction = calc_trace_fraction(atk_start, atk_end, tr->endpos);

				G_FindClosestPointOnLineSegment(base, tip, tr->endpos, result);
				VectorSubtract(tr->endpos, result, result);
				VectorCopy(result, tr->plane.normal);

				if (atk && atk->client)
				{
					atk->client->lastSaberCollided = i;
					atk->client->lastBladeCollided = j;
				}

				return qtrue;
			}
		}
	}

	trace_clear(tr, atk_end);
	return qfalse;
}

int BasicWeaponBlockCosts[MOD_MAX] =
{
	-1, //MOD_UNKNOWN,
	-1, //MOD_STUN_BATON,
	-1, //MOD_MELEE,
	20, //MOD_SABER,
	20, //MOD_BRYAR_PISTOL,
	10, //MOD_BRYAR_PISTOL_ALT,
	20, //MOD_BLASTER,
	20, //MOD_TURBLAST,
	20, //MOD_DISRUPTOR,
	20, //MOD_DISRUPTOR_SPLASH,
	20, //MOD_DISRUPTOR_SNIPER,
	20, //MOD_BOWCASTER,
	20, //MOD_REPEATER,
	20, //MOD_REPEATER_ALT,
	20, //MOD_REPEATER_ALT_SPLASH,
	20, //MOD_DEMP2,
	20, //MOD_DEMP2_ALT,
	20, //MOD_FLECHETTE,
	20, //MOD_FLECHETTE_ALT_SPLASH,
	20, //MOD_ROCKET,
	20, //MOD_ROCKET_SPLASH,
	20, //MOD_ROCKET_HOMING,
	20, //MOD_ROCKET_HOMING_SPLASH,
	20, //MOD_THERMAL,
	20, //MOD_THERMAL_SPLASH,
	20, //MOD_TRIP_MINE_SPLASH,
	20, //MOD_TIMED_MINE_SPLASH,
	20, //MOD_DET_PACK_SPLASH,
	-1, //MOD_VEHICLE,
	20, //MOD_CONC,
	20, //MOD_CONC_ALT,
	-1, //MOD_FORCE_DARK,
	20, //MOD_SENTRY,
	-1, //MOD_WATER,
	-1, //MOD_SLIME,
	-1, //MOD_LAVA,
	-1, //MOD_CRUSH,
	-1, //MOD_TELEFRAG,
	-1, //MOD_FALLING,
	-1, //MOD_SUICIDE,
	-1, //MOD_TARGET_LASER,
	-1, //MOD_TRIGGER_HURT,
	-1, //MOD_TEAM_CHANGE,
	-1, //MOD_COLLISION,
	-1, //MOD_VEH_EXPLOSION,
	20, //MOD_SEEKER,
	20, //MOD_ELECTROCUTE,
	-1, //MOD_SPECTATE,
	20, //MOD_HEADSHOT,
	20, //MOD_BODYSHOT,
	20, //MOD_FORCE_LIGHTNING,
	-1, //MOD_BURNING,
	-1, //MOD_GAS,

	//MOD_MAX
};

qboolean wp_using_dual_saber_as_primary(const playerState_t* ps);

// NPC / bot block (g_saberNPCBlockBox 1, SJE SP item 287 rounds 4 + 7, MP port 2026-11-09; DH: swings stopped at an
// invisible box round the NPC, with no parry anim). An NPC parried every saber hit and a bot 80% of them the moment the
// swing touched their collision box (wider than the body), even when no parry anim could play. Now an NPC / bot that
// isn't swinging itself blocks only if it can show a parry right now; if it can't, the swing goes on to the model
// (ghoul2 collision) and hits. 0 = the old blocks.
static qboolean WP_SaberAIBlocker(const gentity_t* ent)
{
	return ent && ent->client && ((ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent)) || (ent->r.svFlags & SVF_BOT))
		? qtrue : qfalse;
}

// Can this NPC / bot play a parry anim now? The parry anim code's own checks (as SJE SP WP_SaberNPCCanShowParry).
static qboolean WP_SaberAICanShowParry(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (ps->weaponstate == WEAPON_DROPPING || ps->weaponstate == WEAPON_RAISING)
	{
		return qfalse;
	}
	if (PM_SaberInAttack(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove)
		|| PM_SaberInBounce(ps->saberMove)
		|| PM_SaberInBrokenParry(ps->saberMove)
		|| PM_SaberInKnockaway(ps->saberMove)
		|| PM_SuperBreakLoseAnim(ps->torsoAnim)
		|| PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInMassiveBounce(ps->torsoAnim)
		|| PM_SaberInBashedAnim(ps->torsoAnim)
		|| PM_InRoll(ps)
		|| BG_InKnockDown(ps->legsAnim)
		|| BG_InKnockDown(ps->torsoAnim)
		|| PM_InKnockDown(ps))
	{
		return qfalse;
	}
	return ps->fd.blockPoints > BLOCKPOINTS_FAIL && ps->fd.forcePower > BLOCKPOINTS_DANGER ? qtrue : qfalse;
}

// The in-hand saber swing of atk reached self: with g_saberNPCBlockBox an NPC / bot that isn't swinging (a clash of two
// swings is handled as before) and can't show a parry doesn't block it.
static qboolean WP_SaberAINoParryShown(const gentity_t* self, const gentity_t* atk)
{
	if (!g_saberNPCBlockBox.integer || !WP_SaberAIBlocker(self) || !atk || !atk->client
		|| atk->client->ps.weapon != WP_SABER || atk->client->ps.saberInFlight)
	{
		return qfalse;
	}
	if (PM_SaberInAttack(self->client->ps.saberMove) || PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
	{
		return qfalse;
	}
	if (WP_SaberAICanShowParry(self))
	{
		return qfalse;
	}
	if (g_DebugSaberCombat.integer && WP_SaberAIBlocker(self) && !(atk->r.svFlags & SVF_BOT) && atk->s.number < MAX_CLIENTS)
	{
		Com_Printf(S_COLOR_MAGENTA"%d no block: %s can't show a parry (BP %d)\n", level.time,
			self->NPC_type ? self->NPC_type : self->client->pers.netname, self->client->ps.fd.blockPoints);
	}
	return qtrue;
}

// (2026-12-23) Does the blade that strikes meet a blade of the one it strikes? SP's rule for an NPC's parry
// (WP_SaberDamageForTrace with WP_SabersIntersect and WP_SabersDistance): the two cross on their way since the last frame,
// or they are close. MP's server never sets blade[].length: lengthMax, and the check whether the blade is on.
#define SABER_EXTRAPOLATE_DIST 16.0f // (as SP)
#define SABER_SWING_PIECE 0.33f
#define SABER_SP_FRAME_MS 50
extern void sab_beh_blade_touched(gentity_t* blocker, gentity_t* attacker, vec3_t hit_loc);
extern qboolean tri_tri_intersect(vec3_t V0, vec3_t V1, vec3_t V2, vec3_t U0, vec3_t U1, vec3_t U2);

// SP's rules for a blade: for NPCs always, for players where SP's saber rules count
static qboolean WP_SaberAsSP(const gentity_t* ent)
{
	return ent->s.eType == ET_NPC || bg_spSaber && !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

// SP looks at the blades once in each frame (sv_fps 20), at an NPC's when he has thought. So do MP's fighters where SP's rules
// count: a blade that looks more often is blocked more often, too
static qboolean WP_SaberLooksAsSP(const gentity_t* ent)
{
	return !ent->client->ps.saberInFlight && WP_SaberAsSP(ent) ? qtrue : qfalse;
}

// where the blade was one frame of SP ago
static void WP_SaberBladeBefore(const gentity_t* ent, const bladeInfo_t* blade, vec3_t base, vec3_t blade_dir)
{
	const int frame_ms = level.time - level.previousTime;
	const float frames = !WP_SaberLooksAsSP(ent) && frame_ms > 0 && frame_ms < SABER_SP_FRAME_MS ? (float)SABER_SP_FRAME_MS / frame_ms : 1.0f;

	VectorAdvance(blade->muzzlePoint, frames, blade->muzzlePointOld, base);
	VectorAdvance(blade->muzzleDir, frames, blade->muzzleDirOld, blade_dir);
	VectorNormalize(blade_dir);
}

static void WP_SaberBladeSweep(const gentity_t* ent, const bladeInfo_t* blade, vec3_t base, vec3_t tip, vec3_t base_next, vec3_t tip_next)
{
	vec3_t dir = { 0 }, dir_old = { 0 };

	WP_SaberBladeBefore(ent, blade, base, dir_old);
	VectorSubtract(blade->muzzlePoint, base, dir);
	VectorNormalize(dir);
	VectorMA(blade->muzzlePoint, SABER_EXTRAPOLATE_DIST, dir, base_next);

	VectorMA(base, blade->lengthMax, dir_old, tip);
	VectorMA(base_next, blade->lengthMax, blade->muzzleDir, tip_next);
	VectorSubtract(tip_next, tip, dir);
	VectorNormalize(dir);
	VectorMA(tip_next, SABER_EXTRAPOLATE_DIST, dir, tip_next);
}

// (as SP: the first blade of each)
static float WP_SabersDistance(const gentity_t* ent1, const gentity_t* ent2)
{
	const bladeInfo_t* blade1 = &ent1->client->saber[0].blade[0];
	const bladeInfo_t* blade2 = &ent2->client->saber[0].blade[0];
	vec3_t base1, tip1, base2, tip2, point1, point2;

	VectorCopy(blade1->muzzlePoint, base1);
	VectorMA(base1, blade1->lengthMax, blade1->muzzleDir, tip1);
	VectorCopy(blade2->muzzlePoint, base2);
	VectorMA(base2, blade2->lengthMax, blade2->muzzleDir, tip2);
	return ShortestLineSegBewteen2LineSegs(base1, tip1, base2, tip2, point1, point2);
}

// The box SP puts round the saber of one who can block (WP_SaberUpdateMD, for NPCs WP_SaberUpdateJKA): round its blades, or an NPC who stands
// there blocking has his whole body covered. (g_saberNPCBlockBox: an NPC's is tight)
static qboolean WP_SaberSPBox(const gentity_t* def, vec3_t mins, vec3_t maxs)
{
	const playerState_t* ps = &def->client->ps;
	const qboolean npc = WP_SaberAIBlocker(def), tight = npc && g_saberNPCBlockBox.integer ? qtrue : qfalse;
	const qboolean shows = !tight || WP_SaberAICanShowParry(def) ? qtrue : qfalse;
	float least = ps->saberBlocked != BLOCKED_NONE ? 32.0f : 16.0f;
	const qboolean blocks = ps->saberBlocking && !PM_InKnockDown(ps) && !PM_SuperBreakLoseAnim(ps->torsoAnim) ? qtrue : qfalse;
	qboolean any = qfalse;
	vec3_t mid = { 0 }, size;

	if (blocks && ps->weaponTime <= 0 && shows && (npc ? ps->ManualBlockingFlags & 1 << MBF_NPCBLOCKING
		: ps->saberBlocking == BLK_WIDE && ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK))
	{
		const float more = tight ? 0.0f : 8.0f;
		vec3_t angles = { 0, ps->viewangles[YAW], 0 }, forward;

		AngleVectors(angles, forward, NULL, NULL);
		VectorMA(def->r.currentOrigin, tight ? 0.0f : 12.0f, forward, mid);
		VectorSet(mins, mid[0] - 16.0f - more, mid[1] - 16.0f - more, mid[2] + def->r.mins[2] - more); // (SP's players are 32 wide)
		VectorSet(maxs, mid[0] + 16.0f + more, mid[1] + 16.0f + more, mid[2] + def->r.maxs[2] + more);
		return qtrue;
	}
	if (tight)
	{
		least = shows ? least * 0.5f : 4.0f;
	}
	if (!blocks)
	{
		least = 0.0f; // (he can't: only a blade that always blocks does, alwaysBlock in its file)
	}
	VectorSet(size, least, least, least);
	for (int i = 0; i < MAX_SABERS; i++)
	{
		for (int j = 0; j < def->client->saber[i].numBlades; j++)
		{
			const saberInfo_t* saber = &def->client->saber[i];
			const bladeInfo_t* blade = &saber->blade[j];

			if (!saber->model[0] || WP_SaberIsOff(def, i) || WP_BladeIsOff(def, i, j)
				|| !blocks && !(saber->saberFlags2 & (WP_SaberBladeUseSecondBladeStyle(saber, j) ? SFL2_ALWAYS_BLOCK2 : SFL2_ALWAYS_BLOCK)))
			{
				continue;
			}
			any = qtrue;
			VectorMA(blade->muzzlePoint, blade->lengthMax * 0.5f, blade->muzzleDir, mid); // (the last blade's, as SP)
			for (int k = 0; k < 3; k++)
			{
				size[k] = Q_max(size[k], fabsf(blade->muzzleDir[k]) * blade->lengthMax * 0.5f + (tight ? 4.0f : 8.0f));
			}
		}
	}
	VectorSubtract(mid, size, mins);
	VectorAdd(mid, size, maxs);
	return any; // (else SP's box is a point)
}

#define REALTRACE_MISS          0 // didn't hit anything
#define REALTRACE_HIT           1 // hit object normally
#define REALTRACE_SABERBLOCKHIT 2 // hit a player
#define REALTRACE_HIT_WORLD     3 // hit world
#define REALTRACE_LOST          4 // it comes to nothing at a blade

int g_real_trace(gentity_t* attacker, trace_t* tr, vec3_t start, vec3_t mins, vec3_t maxs, vec3_t end, int passEntityNum, int contentmask,
	int rSaberNum, int rBladeNum);

// What becomes of a point of a blade at the saber of one who can block, as SP (WP_SaberDamageForTrace)
enum
{
	BLADE_PASSED, // it goes past it, on to the body
	BLADE_STOPPED, // and the whole blade with it
	BLADE_LOST // it comes to nothing
};

#define SABER_LOOK_MAX 16

// what a trace of a blade has met
typedef struct
{
	trace_t tr;
	int result; // REALTRACE_
	vec3_t from, to;
	float half, part; // half of the blade's thickness, the part of its way until there
	int surface, model; // where on a body
} saberHit_t;

// One look at a blade, as SP does it (WP_SaberDamageTrace): the hilt, a point every 12 units up the blade and its tip go their way
// since the last look, a fast swing in pieces, so that its arc doesn't get flat. Each of them meets the box round the saber of one who
// can block, a body or the wall by itself. A saber can stop the whole blade after a part of its way (1 = none does)
typedef struct
{
	gentity_t* atk;
	int saber_num, blade_num;
	float half;
	qboolean bodies, lost, wall, over;
	struct
	{
		gentity_t* def;
		vec3_t mins, maxs;
		float dist;
		int blow;
	} sabers[SABER_LOOK_MAX];
	saberHit_t hits[SABER_LOOK_MAX];
	int num_sabers, num_hits;
	gentity_t* stopped_by;
	vec3_t place;
	float part;
} saberLook_t;

// Where a point's way gets into a box, as the engine traces it
#define WAY_INSIDE (-1.0f) // it never leaves it
#define WAY_LEAVES 1.5f // it starts in it
#define WAY_MISSES 2.0f

static float WP_SaberWayToBox(const vec3_t from, const vec3_t way, const vec3_t mins, const vec3_t maxs, const float half)
{
	float in = 0.0f, out = 1.0f;

	for (int i = 0; i < 3; i++)
	{
		const float speed = fabsf(way[i]) > 0.001f ? way[i] : 0.001f;
		const float t1 = (mins[i] - half - from[i]) / speed, t2 = (maxs[i] + half - from[i]) / speed;

		in = Q_max(in, Q_min(t1, t2));
		out = Q_min(out, Q_max(t1, t2));
	}
	return in > out ? WAY_MISSES : in > 0.0f ? in : out < 1.0f ? WAY_LEAVES : WAY_INSIDE;
}

static void WP_SaberTurnBlade(const vec3_t dir_old, const vec3_t dir, const float part, vec3_t result)
{
	vec3_t before, after;

	vectoangles(dir_old, before);
	vectoangles(dir, after);
	for (int i = 0; i < 3; i++)
	{
		before[i] = LerpAngle(before[i], after[i], part);
	}
	AngleVectors(before, result, NULL, NULL);
}

static int WP_SaberWayMeets(const saberLook_t* look, trace_t* tr, vec3_t from, vec3_t end, const float half)
{
	vec3_t mins = { -half, -half, -half }, maxs = { half, half, half };

	return g_real_trace(look->atk, tr, from, mins, maxs, end, look->atk->s.number, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT,
		look->saber_num, look->blade_num);
}

// The way of one point. Of a saber's box and a body behind it the engine takes the one that it never leaves, then the one it gets to first,
// the saber when both are alike (SV_ClipMoveToEntities). A body counts only when its model is hit
static void WP_SaberWay(saberLook_t* look, vec3_t from, const vec3_t to, const float further)
{
	float half = look->half, first = WAY_MISSES, other = WAY_MISSES;
	int at = 0, met = REALTRACE_MISS;
	vec3_t way, end;
	trace_t tr = { 0 };
	const gentity_t* ent;

	VectorSubtract(to, from, way);
	VectorNormalize(way);
	VectorMA(to, further, way, end);
	VectorSubtract(end, from, way);
	for (int i = 0; i < look->num_sabers; i++)
	{
		const float part = WP_SaberWayToBox(from, way, look->sabers[i].mins, look->sabers[i].maxs, half);

		if (part < first)
		{
			first = part;
			at = i;
		}
	}
	if (look->bodies)
	{
		met = WP_SaberWayMeets(look, &tr, from, end, half);
		if (met != REALTRACE_MISS)
		{
			ent = &g_entities[tr.entityNum];
			other = tr.entityNum < ENTITYNUM_WORLD && ent->client ? WP_SaberWayToBox(from, way, ent->r.absmin, ent->r.absmax, half - 1.0f)
				: tr.allsolid ? WAY_INSIDE : tr.startsolid ? WAY_LEAVES : tr.fraction;
		}
	}

	if (first < WAY_MISSES && !(met == REALTRACE_HIT_WORLD && tr.fraction <= 0.0f)
		&& (first < 0.0f || (first > 1.0f ? other >= WAY_LEAVES || met == REALTRACE_HIT_WORLD : first <= other && other != WAY_LEAVES)))
	{
		if (look->sabers[at].blow != BLADE_PASSED)
		{
			if (look->sabers[at].blow == BLADE_STOPPED && (first < 0.0f || first > 1.0f || first < look->part))
			{
				look->stopped_by = look->sabers[at].def;
				if (first > 0.0f && first <= 1.0f)
				{
					VectorMA(from, first, way, look->place);
					look->part = first;
				}
				else
				{
					const float path = VectorLength(way);

					VectorCopy(first > 1.0f ? end : from, look->place);
					look->part = path > 0.0f ? Q_min(look->part, look->sabers[at].dist / path) : 0.0f;
				}
			}
			look->lost = qtrue;
			return;
		}
		if (look->bodies && half > 0.0f)
		{
			half = 0.0f; // (once more past all the sabers, for SP as a line)
			met = WP_SaberWayMeets(look, &tr, from, end, half);
		}
	}
	if (met == REALTRACE_MISS || tr.fraction >= 1.0f && !tr.startsolid)
	{
		return;
	}

	saberHit_t* hit = look->hits;

	ent = &g_entities[tr.entityNum];
	while (hit < look->hits + look->num_hits && hit->tr.entityNum != tr.entityNum)
	{
		hit++;
	}
	if (hit == look->hits + SABER_LOOK_MAX)
	{
		return;
	}
	if (hit == look->hits + look->num_hits)
	{
		look->num_hits++;
		hit->tr = tr;
		hit->result = met;
		hit->half = half;
		VectorCopy(from, hit->from);
		VectorCopy(end, hit->to);
		if (ent->client)
		{
			hit->surface = ent->client->g2LastSurfaceHit;
			hit->model = ent->client->g2LastSurfaceModel;
		}
	}
	hit->part = tr.fraction;
	if (met == REALTRACE_HIT_WORLD)
	{
		hit->part = -1.0f; // (its marks and sparks come whatever stops the blade)
		look->wall = qtrue;
	}
	else if (ent->ghoul2 ? half <= 0.0f && DotProduct(way, tr.plane.normal) > 0.0f : tr.startsolid) // (a line from inside of the body)
	{
		hit->part = 0.0f;
	}
	if (ent->r.contents & CONTENTS_LIGHTSABER || ent->client && !WP_SaberAsSP(ent))
	{
		look->over = qtrue; // (who blocks by MP's rules is asked once)
	}
}

static void WP_SaberLook(saberLook_t* look)
{
	const gentity_t* atk = look->atk;
	const bladeInfo_t* blade = &atk->client->saber[look->saber_num].blade[look->blade_num];
	const float length = blade->lengthMax;
	const int arms = atk->client->ps.torsoAnim;
	vec3_t base_old, dir_old, tip_old, base, dir, tip, from, to;
	float turn, piece, done = 0.0f;

	WP_SaberBladeBefore(atk, blade, base_old, dir_old);
	VectorCopy(blade->muzzlePoint, base);
	VectorCopy(blade->muzzleDir, dir);
	VectorMA(base_old, length, dir_old, tip_old);
	VectorMA(base, length, dir, tip);
	if (VectorCompare(base_old, base) && VectorCompare(dir_old, dir))
	{
		WP_SaberWay(look, base, tip, 0.0f);
		return;
	}

	WP_SaberWay(look, base_old, base, SABER_EXTRAPOLATE_DIST);
	if (look->part < 1.0f)
	{
		WP_SaberTurnBlade(dir_old, dir, look->part, dir);
		VectorAdvance(base_old, look->part, base, base);
		VectorMA(base, length, dir, tip);
	}
	turn = PM_SaberInAttack(atk->client->ps.saberMove) || PM_SaberInSpecialAttack(arms) || PM_SpinningSaberAnim(arms) || PM_InSpecialJump(arms)
		? DotProduct(dir_old, dir) : 1.0f;
	piece = fabsf(turn) < 1.0f - SABER_SWING_PIECE ? SABER_SWING_PIECE / (1.0f - turn) : 1.0f;
	do
	{
		const float next = Q_min(done + piece, 1.0f);
		vec3_t base1, dir1, base2, dir2;

		WP_SaberTurnBlade(dir_old, dir, done, dir1);
		WP_SaberTurnBlade(dir_old, dir, next, dir2);
		VectorAdvance(base_old, done, base, base1);
		VectorAdvance(base_old, next, base, base2);
		for (float up = 8.0f; up < length && !look->over; up += 12.0f)
		{
			VectorMA(base1, up, dir1, from);
			VectorMA(base2, up, dir2, to);
			WP_SaberWay(look, from, to, SABER_EXTRAPOLATE_DIST);
			if (look->part < 1.0f)
			{
				VectorAdvance(base_old, look->part, blade->muzzlePoint, base);
				VectorMA(base, length, dir2, tip);
				WP_SaberTurnBlade(dir1, dir2, look->part, dir2);
			}
			if (look->wall)
			{
				break;
			}
		}
		done += piece;
	} while (done < 1.0f && look->part >= 1.0f && !look->wall && !look->over);
	if (!look->over)
	{
		WP_SaberWay(look, tip_old, tip, 0.0f);
	}
}

// How thick a blade is for SP, half of it: a player's, his friends' and a boss's 2 units, the others' are a line
static float WP_SaberHalfThick(const gentity_t* atk, const int rSaberNum, const int rBladeNum)
{
	saberInfo_t* saber = &atk->client->saber[rSaberNum];

	if (saber->saberFlags2 & (WP_SaberBladeUseSecondBladeStyle(saber, rBladeNum) ? SFL2_NO_BLADE2 : SFL2_NO_BLADE))
	{
		return saber->blade[rBladeNum].radius; // (a stick)
	}
	return atk->s.eType != ET_NPC || atk->client->playerTeam == NPCTEAM_PLAYER || atk->client->NPC_class == CLASS_SHADOWTROOPER
		|| atk->client->NPC_class == CLASS_ALORA || atk->NPC && atk->NPC->aiFlags & NPCAI_BOSS_CHARACTER ? 2.0f : 0.0f;
}

static void WP_SaberLookStart(saberLook_t* look, gentity_t* atk, const int rSaberNum, const int rBladeNum, const qboolean bodies)
{
	memset(look, 0, sizeof *look);
	look->atk = atk;
	look->saber_num = rSaberNum;
	look->blade_num = rBladeNum;
	look->bodies = bodies;
	look->half = WP_SaberHalfThick(atk, rSaberNum, rBladeNum);
	look->part = 1.0f;
}

// The saber of one who can block: how close the blades are now and whether they crossed since the last look
static void WP_SaberLookAt(saberLook_t* look, gentity_t* def)
{
	const float close_dist = g_saberRealisticCombat.integer ? 6.0f : 12.0f + g_npcspskill.integer * 4.0f;
	const float dist = WP_SabersDistance(look->atk, def);
	qboolean cross = qfalse;
	vec3_t base1, tip1, base_next1, tip_next1, base2, tip2, base_next2, tip_next2;

	if (look->num_sabers == SABER_LOOK_MAX || !WP_SaberSPBox(def, look->sabers[look->num_sabers].mins, look->sabers[look->num_sabers].maxs))
	{
		return;
	}

	WP_SaberBladeSweep(look->atk, &look->atk->client->saber[look->saber_num].blade[look->blade_num], base1, tip1, base_next1, tip_next1);
	for (int i = 0; i < MAX_SABERS; i++)
	{
		if (!def->client->saber[i].model[0] || WP_SaberIsOff(def, i))
		{
			continue;
		}
		for (int j = 0; j < def->client->saber[i].numBlades; j++)
		{
			if (WP_BladeIsOff(def, i, j))
			{
				continue;
			}
			WP_SaberBladeSweep(def, &def->client->saber[i].blade[j], base2, tip2, base_next2, tip_next2);
			if (tri_tri_intersect(base1, tip1, base_next1, base2, tip2, base_next2)
				|| tri_tri_intersect(base1, tip1, base_next1, base2, tip2, tip_next2)
				|| tri_tri_intersect(base1, tip1, tip_next1, base2, tip2, base_next2)
				|| tri_tri_intersect(base1, tip1, tip_next1, base2, tip2, tip_next2))
			{
				cross = qtrue;
			}
		}
	}
	look->sabers[look->num_sabers].def = def;
	look->sabers[look->num_sabers].dist = dist;
	look->sabers[look->num_sabers++].blow = !cross && dist > close_dist || WP_SaberAINoParryShown(def, look->atk) ? BLADE_PASSED
		: dist < (8.0f + g_npcspskill.value) * 4.0f && (cross || dist < (4.0f + g_npcspskill.value) * 2.0f) ? BLADE_STOPPED : BLADE_LOST;
}

#define SABER_MEET_RANGE 200.0f

// everybody near who can block by SP's rules, be his body in the blade's way or not
static void WP_SaberLookNear(saberLook_t* look)
{
	const gentity_t* atk = look->atk;
	static int near_ents[MAX_GENTITIES]; // static: 16 KB off the stack (C6262)
	vec3_t mins, maxs;

	if (in_camera)
	{
		return; // (a scene has its own rules)
	}
	for (int i = 0; i < 3; i++)
	{
		mins[i] = atk->r.currentOrigin[i] - SABER_MEET_RANGE;
		maxs[i] = atk->r.currentOrigin[i] + SABER_MEET_RANGE;
	}
	const int num_ents = trap->EntitiesInBox(mins, maxs, near_ents, MAX_GENTITIES);

	for (int i = 0; i < num_ents; i++)
	{
		gentity_t* def = &g_entities[near_ents[i]];

		if (def != atk && def->inuse && def->client && def->health > 0 && def->client->ps.weapon == WP_SABER
			&& WP_SaberLooksAsSP(def) && !BG_SabersOff(&def->client->ps)
			&& (!atk->client->ps.duelInProgress && !def->client->ps.duelInProgress || atk->client->ps.duelIndex == def->s.number))
		{
			WP_SaberLookAt(look, def);
		}
	}
}

// what becomes of a blow at one saber, whole
static int WP_SaberAtBlade(gentity_t* atk, const int rSaberNum, const int rBladeNum, gentity_t* def)
{
	static saberLook_t look; // static: 35 KB off the stack (C6262)

	WP_SaberLookStart(&look, atk, rSaberNum, rBladeNum, qfalse);
	WP_SaberLookAt(&look, def);
	WP_SaberLook(&look);
	return look.part < 1.0f ? BLADE_STOPPED : look.lost ? BLADE_LOST : BLADE_PASSED;
}

// SP's place of a parry, which picks its pose, for one who blocks by MP's rules
static void WP_SaberParryPlace(gentity_t* atk, const int rSaberNum, const int rBladeNum, gentity_t* def, vec3_t place)
{
	static saberLook_t look; // static: 35 KB off the stack (C6262)

	WP_SaberLookStart(&look, atk, rSaberNum, rBladeNum, qfalse);
	WP_SaberLookAt(&look, def);
	look.sabers[0].blow = BLADE_STOPPED;
	WP_SaberLook(&look);
	if (look.stopped_by)
	{
		VectorCopy(look.place, place);
	}
}

// Is this a blow that a blade can stop? For SP (WP_SaberDamageTrace) it is from the first to the last moment of a move, a kick's too,
// for MP only from its windup to its end
static qboolean WP_SaberIsBlow(const gentity_t* atk)
{
	const playerState_t* ps = &atk->client->ps;

	if (!WP_SaberLooksAsSP(atk))
	{
		return PM_SaberInFullDamageMove(ps, atk->localAnimIndex);
	}
	return ps->weaponstate == WEAPON_FIRING && ps->saberBlocked == BLOCKED_NONE && ps->saberLockTime <= level.time
		&& (PM_SaberInSpecialAttack(ps->torsoAnim) || PM_SaberInAttack(ps->saberMove) && PM_InAnimForSaberMove(ps->torsoAnim, ps->saberMove))
		? qtrue : qfalse;
}

// Does his blade hurt now? For SP it does in the clip of a special move without an attack, too: an NPC who kicks or slaps out of his
// stance, nobody parries that. Not in a kick that is a saber move, and not a player's while he holds block
static qboolean WP_SaberHurts(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	if (!WP_SaberLooksAsSP(self) || !bg_spSaber)
	{
		return WP_SaberIsBlow(self) && !PM_KickMove(ps->saberMove) && !PM_KickingAnim(ps->legsAnim) && !PM_KickingAnim(ps->torsoAnim) ? qtrue : qfalse;
	}
	if (PM_KickMove(ps->saberMove) || self->s.eType != ET_NPC && (ps->saberBlockingTime > level.time
		|| ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK | 1 << MBF_PERFECTBLOCKING)))
	{
		return qfalse;
	}
	return WP_SaberIsBlow(self) || ps->saberBlocked == BLOCKED_NONE && ps->saberLockTime <= level.time && PM_SaberInSpecialAttack(ps->torsoAnim)
		? qtrue : qfalse;
}

// Between two attacks or back from one his blade is no blow, but another one parries it (a player's and an NPC's alike)
static qboolean WP_SaberTouches(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	return ps->weaponstate == WEAPON_FIRING && ps->saberBlocked == BLOCKED_NONE && ps->saberLockTime <= level.time
		&& PM_SaberInTransitionAny(ps->saberMove) && PM_InAnimForSaberMove(ps->torsoAnim, ps->saberMove) ? qtrue : qfalse;
}

// Who parries a blow that meets his blade, as SP (hit_owner_defending). From the blade of another, one who swings, it bounces off
static qboolean WP_SaberParries(const gentity_t* def)
{
	const playerState_t* ps = &def->client->ps;

	return def->s.eType == ET_NPC || ps->saberMove == LS_READY || PM_SaberInParry(ps->saberMove) || ps->saberBlockingTime > level.time
		|| ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK | 1 << MBF_PERFECTBLOCKING) ? qtrue : qfalse;
}

#define SABER_BLOW_LOST (-1) // (he needn't block it, and it doesn't get to him)
static int wp_saber_must_block(gentity_t* self, const gentity_t* atk, const qboolean check_b_box_block, vec3_t point, const int rSaberNum, const int rBladeNum)
{
	if (!self || !self->client || !atk)
	{
		return 0;
	}

	if (atk && atk->s.eType == ET_MISSILE &&
		(atk->s.weapon == WP_ROCKET_LAUNCHER ||
			atk->s.weapon == WP_THERMAL ||
			atk->s.weapon == WP_TRIP_MINE ||
			atk->s.weapon == WP_DET_PACK ||
			atk->methodOfDeath == MOD_REPEATER_ALT ||
			atk->methodOfDeath == MOD_CONC ||
			atk->methodOfDeath == MOD_CONC_ALT ||
			atk->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH))
	{
		//can't block this stuff with a saber
		return 0;
	}

	// Blade against blade, where SP's rules count (not in a scene: it has its own sparks): his saber was asked before his body
	if (atk->client && atk->client->ps.weapon == WP_SABER && !atk->client->ps.saberInFlight && WP_SaberLooksAsSP(self) && !in_camera
		&& !(atk->NPC && atk->NPC->behaviorState == BS_CINEMATIC))
	{
		return !WP_SaberLooksAsSP(atk) && rSaberNum >= 0 && rBladeNum >= 0 && self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps)
			&& WP_SaberAtBlade(&g_entities[atk->s.number], rSaberNum, rBladeNum, self) == BLADE_LOST ? SABER_BLOW_LOST : 0;
	}

	if (self && self->client && self->client->MassiveBounceAnimTime > level.time)
	{
		return 0;
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		return 0;
	}

	if (WP_SaberAINoParryShown(self, atk))
	{// g_saberNPCBlockBox: an NPC / bot blocks a swing only with a parry anim (2026-11-09)
		return 0;
	}

	// no saber in hand, nothing to block with - checked before the bots' cheat-block below, which let any bot (a
	// stormtrooper with a blaster too) block 80% of the saber hits
	if (self->client->ps.weapon != WP_SABER)
	{
		return 0;
	}
	if ((!self->client->ps.saberEntityNum || self->client->ps.saberInFlight)
		&& !wp_using_dual_saber_as_primary(&self->client->ps))
	{//our saber is dropped or in flight
		return 0;
	}

	if (!(((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)))
	{
		// NPCs never hold the block button: as SP (wp_saber_must_block), they parry any hit they can
		if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
		{
			if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim)
				|| PM_SaberInBashedAnim(self->client->ps.torsoAnim)
				|| BG_InGrappleMove(self->client->ps.torsoAnim)
				|| PM_SaberInBrokenParry(self->client->ps.saberMove)
				|| PM_KickMove(self->client->ps.saberMove)
				|| BG_FullBodyTauntAnim(self->client->ps.torsoAnim))
			{
				return 0;
			}
			return self->client->ps.saberHolstered < 2 ? 1 : 0;
		}
		// Bots cheat-block here
		if (self->r.svFlags & SVF_BOT)
		{// 20% chance to check blocking, 80% is blocking
			if (!Q_irand(0, 4))
			{
				return manual_saberblocking(self);
			}
			else
			{
				return 1;
			}
		}
		return 0;
	}

	if (BG_InGrappleMove(self->client->ps.torsoAnim))
	{
		//you can't block while doing a melee move.
		return 0;
	}

	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		//you've been stunned from a broken parry
		return 0;
	}

	if (PM_KickMove(self->client->ps.saberMove))
	{
		return 0;
	}

	if (BG_FullBodyTauntAnim(self->client->ps.torsoAnim))
	{
		return 0;
	}

	if (self->client->ps.weapon != WP_SABER ||
		self->client->ps.weapon == WP_NONE ||
		self->client->ps.weapon == WP_MELEE) //saber not here
	{
		return 0;
	}

	if (self->client->ps.weapon == WP_SABER) //saber not here
	{
		if (!self->client->ps.saberEntityNum || self->client->ps.saberInFlight)
		{
			//our saber is currently dropped or in flight.
			if (!wp_using_dual_saber_as_primary(&self->client->ps))
			{
				//don't have a saber to block with
				return 0;
			}
		}
	}

	if (self->client->ps.weaponstate == WEAPON_RAISING)
	{
		// Bots cheat-block here
		if (self->r.svFlags & SVF_BOT)
		{// 20% chance to check blocking, 80% is blocking
			if (!Q_irand(0, 4))
			{
				return manual_saberblocking(self);
			}
			else
			{
				return 1;
			}
		}
		return 0;
	}

	if (!WalkCheck(self) &&
		(self->client->ps.fd.forcePowersActive & (1 << FP_SPEED)))
	{
		return 0;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block while knocked down or getting up from knockdown.
		return 0;
	}

	if (atk && atk->client && atk->client->ps.weapon == WP_SABER)
	{
		//player is attacking with saber
		if (!PM_SaberInNonIdleDamageMove(&atk->client->ps, atk->localAnimIndex))
		{
			// Bots cheat-block here
			if (self->r.svFlags & SVF_BOT)
			{// 20% chance to check blocking, 80% is blocking
				if (!Q_irand(0, 4))
				{
					return manual_saberblocking(self);
				}
				else
				{
					return 1;
				}
			}
			return 0;
		}

		if ((atk->client->ps.saberMove == LS_A_LUNGE ||
			atk->client->ps.saberMove == LS_SPINATTACK ||
			atk->client->ps.saberMove == LS_SPINATTACK_DUAL ||
			atk->client->ps.saberMove == LS_SPINATTACK_GRIEV ||
			atk->client->ps.saberMove == LS_GRIEVOUS_SPECIAL) &&
			(self->client->ps.userInt3 & (1 << FLAG_FATIGUED)))
		{
			//saber attacker, we can't block lunge attacks while fatigued.
			return 0;
		}

		if (PM_SuperBreakWinAnim(atk->client->ps.torsoAnim) &&
			self->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
		{
			//can't block super breaks when in critical fp.
			return 0;
		}

		// Can't block while running and hit from behind or mid-swing
		if (!WalkCheck(self) &&
			(!InFront(atk->client->ps.origin,
				self->client->ps.origin,
				self->client->ps.viewangles,
				-0.7f) ||
				PM_SaberInAttack(self->client->ps.saberMove) ||
				PM_SaberInStart(self->client->ps.saberMove)))
		{
			return 0;
		}
	}

	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) || PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return 0;
	}

	// allow for blocking behind our backs
	if (!InFront(point, self->client->ps.origin, self->client->ps.viewangles, -0.7f))
	{
		return 1;
	}

	if (!check_b_box_block)
	{
		//don't do the additional checkBBoxBlock checks.  As such, we're safe to saber block.
		return 1;
	}

	if (atk &&
		atk->client &&
		atk->client->ps.weapon == WP_SABER &&
		PM_SuperBreakWinAnim(atk->client->ps.torsoAnim))
	{
		//never box block saberlock super break wins, it looks weird.
		return 0;
	}

	if (VectorCompare(point, vec3_origin))
	{
		//no hit position given, can't do blade movement check.
		return 0;
	}

	if (atk && atk->client && rSaberNum != -1 && rBladeNum != -1)
	{
		vec3_t saber_move_dir = { 0 };
		vec3_t dir_to_body = { 0 };
		vec3_t body_max = { 0 };
		vec3_t body_min = { 0 };
		vec3_t closest_body_point = { 0 };
		//player attacker, if they are here they're using their saber to attack.
		//Check to make sure that we only block the blade if it is moving towards the player

		//create a line seqment thru the center of the player.
		VectorCopy(self->client->ps.origin, body_min);
		VectorCopy(self->client->ps.origin, body_max);

		body_max[2] += self->r.maxs[2];
		body_min[2] += self->r.mins[2]; // mins[2] is negative (the feet)

		//find dirToBody
		G_FindClosestPointOnLineSegment(body_min, body_max, point, closest_body_point);

		VectorSubtract(closest_body_point, point, dir_to_body);

		//find current saber movement direction of the attacker
		VectorSubtract(atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint,
			atk->client->saber[rSaberNum].blade[rBladeNum].muzzlePointOld, saber_move_dir);

		if (DotProduct(dir_to_body, saber_move_dir) < 0)
		{
			//saber is moving away from defender
			return 0;
		}
	}

	return 1;
}

int wp_player_must_dodge(const gentity_t* self, const gentity_t* shooter)
{
	if (in_camera)
	{
		return qfalse;
	}

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (!(self->client->ps.fd.forcePowersKnown & 1 << FP_SABER_DEFENSE))
	{
		//doesn't have saber defense
		return qfalse;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_CHOKE || self->client->ps.fd.forceGripCripple
		|| BG_InGrappleMove(self->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(self->client->ps.torsoAnim))
	{
		if (BG_HopAnim(self->client->ps.legsAnim) //in dodge hop
			|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
			&& self->client->ps.userInt3 & 1 << FLAG_DODGEROLL)
		{
			//already doing a dodge
			return qtrue;
		}
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.fd.forcePower < FATIGUE_DODGE)
	{
		//Not enough dodge
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass == BCLASS_SBD ||
			self->client->pers.botclass == BCLASS_BATTLEDROID ||
			self->client->pers.botclass == BCLASS_DROIDEKA ||
			self->client->pers.botclass == BCLASS_PROTOCOL ||
			self->client->pers.botclass == BCLASS_JAWA))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (self->client->ps.weaponTime > 0 || self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_BRYAR_OLD)
	{
		return qfalse;
	}

	//check for private duel conditions
	if (shooter && shooter->client)
	{
		if (shooter->client->ps.duelInProgress && shooter->client->ps.duelIndex != self->s.number)
		{
			//enemy client is in duel with someone else.
			return qfalse;
		}

		if (self->client->ps.duelInProgress && self->client->ps.duelIndex != shooter->s.number)
		{
			//we're in a duel with someone else.
			return qfalse;
		}
	}

	if (self->NPC
		&& (self->client->NPC_class == CLASS_STORMTROOPER ||
			self->client->NPC_class == CLASS_STORMCOMMANDO ||
			self->client->NPC_class == CLASS_SWAMPTROOPER ||
			self->client->NPC_class == CLASS_CLONETROOPER ||
			self->client->NPC_class == CLASS_IMPWORKER ||
			self->client->NPC_class == CLASS_IMPERIAL ||
			self->client->NPC_class == CLASS_BATTLEDROID ||
			self->client->NPC_class == CLASS_SBD ||
			self->client->NPC_class == CLASS_SABER_DROID ||
			self->client->NPC_class == CLASS_SBD ||
			self->client->NPC_class == CLASS_ASSASSIN_DROID ||
			self->client->NPC_class == CLASS_GONK ||
			self->client->NPC_class == CLASS_MOUSE ||
			self->client->NPC_class == CLASS_PROBE ||
			self->client->NPC_class == CLASS_PROTOCOL ||
			self->client->NPC_class == CLASS_R2D2 ||
			self->client->NPC_class == CLASS_R5D2 ||
			self->client->NPC_class == CLASS_SEEKER ||
			self->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (!WalkCheck(self)
		|| PM_SaberInAttack(self->client->ps.saberMove)
		|| PM_SaberInStart(self->client->ps.saberMove))
	{
		if (self->NPC)
		{
			//can't Dodge saber swings while running or in swing.
			return qtrue;
		}
		return qfalse;
	}

	if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse;
	}

	return qtrue;
}
int WP_SaberMustDisruptorBlock(gentity_t* self, const gentity_t* atk, const qboolean check_b_box_block, vec3_t point,
	const int rSaberNum, const int rBladeNum)
{
	// (a bot too: SP has no bots, a computer saberist is an NPC there - 2026-12-14)
	const qboolean npc = self && self->client && ((self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
		|| (self->r.svFlags & SVF_BOT)) ? qtrue : qfalse;
	const qboolean saber_ready = self && self->client && self->client->ps.weapon == WP_SABER
		&& !BG_SabersOff(&self->client->ps) && !self->client->ps.saberInFlight ? qtrue : qfalse;

	if (!self || !self->client || !atk)
	{
		return 0;
	}

	if (atk->s.eType == ET_MISSILE
		&& (atk->s.weapon == WP_ROCKET_LAUNCHER ||
			atk->s.weapon == WP_THERMAL ||
			atk->s.weapon == WP_TRIP_MINE ||
			atk->s.weapon == WP_DET_PACK ||
			atk->methodOfDeath == MOD_CONC ||
			atk->methodOfDeath == MOD_CONC_ALT ||
			atk->methodOfDeath == MOD_REPEATER_ALT ||
			atk->methodOfDeath == MOD_FLECHETTE_ALT_SPLASH))
	{
		//can't block this stuff with a saber
		return 0;
	}

	if (!((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		//an NPC just parries it with the saber on and in hand
		return npc && saber_ready ? 1 : 0;
	}

	if (PM_SaberInBrokenParry(self->client->ps.saberMove)
		|| BG_InGrappleMove(self->client->ps.torsoAnim)
		|| PM_KickMove(self->client->ps.saberMove))
	{
		//stunned from a broken parry, or in a melee move / kick
		return 0;
	}
	if (self->client->ps.weapon != WP_SABER || self->client->ps.saberInFlight)
	{
		//saber not here
		return 0;
	}
	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block while knocked down or getting up from knockdown.
		return 0;
	}
	if (self->client->ps.fd.blockPoints < WP_SaberBlockCost(self, atk, point))
	{
		//not the block points for it (an NPC parries anyway)
		return npc && saber_ready ? 1 : 0;
	}
	return 1;
}

// Number of objects that a RealTrace can passthru when the ghoul2 trace fails.
#define MAX_REAL_PASSTHRU 8

// Default marker for empty slots.
#define REALTRACEDATADEFAULT -2

// Structure for storing temporarily removed entity contents.
typedef struct content_s
{
	int content;
	int entNum;
} content_t;

// Storage for passthrough entity content.
static content_t real_trace_content[MAX_REAL_PASSTHRU];

// ------------------------------------------------------------
// Initialize passthrough table
// ------------------------------------------------------------
static void init_real_trace_content(void)
{
	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		real_trace_content[i].content = REALTRACEDATADEFAULT;
		real_trace_content[i].entNum = REALTRACEDATADEFAULT;
	}
}

// ------------------------------------------------------------
// Add an entity to passthrough list and blank its contents
// Returns qtrue on success, qfalse if table is full
// ------------------------------------------------------------
static qboolean add_real_trace_content(const int entityNum)
{
	// Never blank out the world or "none"
	if (entityNum == ENTITYNUM_WORLD || entityNum == ENTITYNUM_NONE)
	{
		return qtrue;
	}

	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		if (real_trace_content[i].content == REALTRACEDATADEFAULT &&
			real_trace_content[i].entNum == REALTRACEDATADEFAULT)
		{
			// Found an empty slot — store original data
			real_trace_content[i].entNum = entityNum;
			real_trace_content[i].content = g_entities[entityNum].r.contents;

			// Blank the entity's contents so the next trace can pass through it
			g_entities[entityNum].r.contents = 0;
			return qtrue;
		}
	}

	// No free slots
	return qfalse;
}

//Restored all the entities that have been blanked out in the RealTrace
static void restore_real_trace_content(void)
{
	for (int i = 0; i < MAX_REAL_PASSTHRU; i++)
	{
		if (real_trace_content[i].entNum != REALTRACEDATADEFAULT)
		{
			if (real_trace_content[i].content != REALTRACEDATADEFAULT)
			{
				g_entities[real_trace_content[i].entNum].r.contents = real_trace_content[i].content;

				//Let's clean things out to be sure.
				real_trace_content[i].entNum = REALTRACEDATADEFAULT;
				real_trace_content[i].content = REALTRACEDATADEFAULT;
			}
			else
			{
				//
			}
		}
		else
		{
			//This data slot is blank.  This should mean that the rest are empty as well.
			break;
		}
	}
}

// Finish a real trace: restore content, classify result, and copy the closest trace.
static int finish_real_trace(trace_t* results, const trace_t* closest_trace, const vec3_t end)
{
	// Restore all entities we blanked out during real trace.
	restore_real_trace_content();

	// No hit: closest endpos is exactly the requested end.
	if (VectorCompare(closest_trace->endpos, end))
	{
		trace_clear(results, end);
		return REALTRACE_MISS;
	}

	// Hit the world.
	if (closest_trace->entityNum == ENTITYNUM_WORLD)
	{
		trace_copy(closest_trace, results);
		return REALTRACE_HIT_WORLD;
	}

	// Hit a client (player/NPC).
	if (closest_trace->entityNum >= 0 && closest_trace->entityNum < MAX_GENTITIES)
	{
		const gentity_t* current_ent = &g_entities[closest_trace->entityNum];

		if (current_ent && current_ent->inuse && current_ent->client)
		{
			trace_copy(closest_trace, results);
			return REALTRACE_SABERBLOCKHIT;
		}
	}

	// Hit some other entity.
	trace_copy(closest_trace, results);
	return REALTRACE_HIT;
}

// (2026-12-22, as SP's WP_IsScriptInvisible) an NPC a script has hidden (SET_INVISIBLE: the actors of a later scene) is not
// there: his blade hits nothing, neither he nor his blade can be hit. In MP a blow into the empty air clashed with the
// blade of an actor nobody saw (md_egg2_jedi).
qboolean WP_IsScriptInvisible(const gentity_t* ent)
{
	return ent && ent->inuse && ent->client && ent->s.number >= MAX_CLIENTS && ent->s.eFlags & EF_NODRAW ? qtrue : qfalse;
}

int g_real_trace(
	gentity_t* attacker,
	trace_t* tr,
	vec3_t start,
	vec3_t mins,
	vec3_t maxs,
	vec3_t end,
	int passEntityNum,
	int contentmask,
	int rSaberNum,
	int rBladeNum
)
{
	vec3_t current_start = { 0 };
	trace_t closest_trace = { 0 };
	float closest_fraction = 1.1f;

	const qboolean atk_is_saberer =
		(attacker && attacker->client && attacker->client->ps.weapon == WP_SABER);

	init_real_trace_content();

	if (atk_is_saberer)
	{
		attacker->client->lastSaberCollided = -1;
		attacker->client->lastBladeCollided = -1;
	}

	trace_clear(&closest_trace, end);
	VectorCopy(start, current_start);

	for (int misses = 0; misses < MAX_REAL_PASSTHRU; misses++)
	{
		vec3_t current_end_pos = { 0 };

		trap->Trace(
			tr,
			current_start,
			mins,
			maxs,
			end,
			passEntityNum,
			contentmask,
			qfalse,
			0,
			0
		);

		VectorCopy(tr->endpos, current_end_pos);
		const int current_entity_num = tr->entityNum;

		if (tr->startsolid)
		{
			VectorCopy(current_start, tr->endpos);
		}

		// No hit at all
		if (tr->entityNum == ENTITYNUM_NONE)
		{
			if (!VectorCompare(start, current_start))
			{
				tr->fraction = calc_trace_fraction(start, end, tr->endpos);
			}

			if (tr->fraction < closest_fraction)
			{
				trace_copy(tr, &closest_trace);
			}

			return finish_real_trace(tr, &closest_trace, end);
		}

		gentity_t* current_ent = &g_entities[tr->entityNum];
		const gentity_t* blade_owner = current_ent->inuse && !current_ent->client && current_ent->r.contents & CONTENTS_LIGHTSABER
			&& current_ent->r.contents != -1 && current_ent->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[current_ent->r.ownerNum] : NULL;

		// hidden by a script: the blade goes through him and through his blade (2026-12-22, as SP). Where SP's rules count the look
		// at the blade has asked the saber (WP_SaberLookNear)
		if (WP_IsScriptInvisible(current_ent) || blade_owner && WP_IsScriptInvisible(blade_owner)
			|| atk_is_saberer && !attacker->client->ps.saberInFlight && rSaberNum >= 0 && !in_camera
			&& blade_owner && blade_owner->client && WP_SaberLooksAsSP(blade_owner))
		{
			trace_clear(tr, end);
			if (!add_real_trace_content(current_entity_num))
			{
				break;
			}
			continue;
		}

		// Saber block logic
		if (current_ent->inuse && current_ent->client)
		{
			const int blocks = attacker ? wp_saber_must_block(current_ent, attacker, qtrue, tr->endpos, rSaberNum, rBladeNum) : 0;

			if (blocks == SABER_BLOW_LOST)
			{
				trace_clear(tr, end);
				return REALTRACE_LOST;
			}
			if (blocks)
			{
				if (!VectorCompare(start, current_start))
				{
					tr->fraction = calc_trace_fraction(start, end, tr->endpos);
				}

				if (tr->fraction < closest_fraction)
				{
					restore_real_trace_content();
					tr->entityNum = current_ent->client->saberStoredIndex;
					return REALTRACE_SABERBLOCKHIT;
				}

				return finish_real_trace(tr, &closest_trace, end);
			}

			// Ghoul2 collision
			if (G_G2TraceCollide(tr, current_start, end, mins, maxs))
			{
				WP_SaberWearHiltTrace(current_ent, attacker); // breakable saber staffs: a hit on the hilt
			}
		}
		else if ((current_ent->r.contents & CONTENTS_LIGHTSABER) &&
			current_ent->r.contents != -1 &&
			current_ent->inuse)
		{
			// Saber vs saber collision
			gentity_t* saber_owner = &g_entities[current_ent->r.ownerNum];

			g_saber_collide(
				atk_is_saberer ? attacker : NULL,
				saber_owner,
				current_start,
				end,
				mins,
				maxs,
				tr
			);
		}
		else if (tr->entityNum < ENTITYNUM_WORLD)
		{
			// Ghoul2 or normal entity
			if (current_ent->inuse && current_ent->ghoul2)
			{
				G_G2TraceCollide(tr, current_start, end, mins, maxs);
			}
			else
			{
				if (!VectorCompare(start, current_start))
				{
					tr->fraction = calc_trace_fraction(start, end, tr->endpos);
				}

				if (tr->fraction < closest_fraction)
				{
					trace_copy(tr, &closest_trace);
				}

				return finish_real_trace(tr, &closest_trace, end);
			}
		}
		else
		{
			// Hit world
			if (!VectorCompare(start, current_start))
			{
				tr->fraction = calc_trace_fraction(start, end, tr->endpos);
			}

			if (tr->fraction < closest_fraction)
			{
				trace_copy(tr, &closest_trace);
			}

			return finish_real_trace(tr, &closest_trace, end);
		}

		// Update closest trace
		// (2026-12-23) the box was hit, but not the model in it (G_G2TraceCollide: "nothing", fraction 1): that is no hit,
		// for the second body on the way as for the first. It got the fraction of its box and so was a hit on nothing: a
		// bolt ended in the air over two bodies lying together, and nothing behind them could be hit.
		if (tr->entityNum != ENTITYNUM_NONE && !VectorCompare(start, current_start))
		{
			tr->fraction = calc_trace_fraction(start, end, tr->endpos);
		}

		if (tr->fraction < closest_fraction)
		{
			trace_copy(tr, &closest_trace);
			closest_fraction = tr->fraction;
		}

		// Add passthrough content
		if (!add_real_trace_content(current_entity_num))
		{
			break;
		}

		VectorCopy(current_end_pos, current_start);
	}

	return finish_real_trace(tr, &closest_trace, end);
}
int victimentity_num[MAX_SABER_VICTIMS];
static qboolean victimHitEffectDone[MAX_SABER_VICTIMS];
float totalDmg[MAX_SABER_VICTIMS];
static vec3_t dmgDir[MAX_SABER_VICTIMS];
static vec3_t dmgSpot[MAX_SABER_VICTIMS];
static qboolean dismemberDmg[MAX_SABER_VICTIMS];
static int saberKnockbackFlags[MAX_SABER_VICTIMS];
int numVictims = 0;

static void WP_SaberClearDamage(void)
{
	// Only entries [0, numVictims) are ever read (WP_SaberApplyDamage loops i < numVictims),
	// so only those need clearing - not all MAX_SABER_VICTIMS (8192) entries, ~360 KB, for
	// every lit saber every server frame.
	for (int ven = 0; ven < numVictims && ven < MAX_SABER_VICTIMS; ven++)
	{
		victimentity_num[ven] = ENTITYNUM_NONE;
		victimHitEffectDone[ven] = qfalse;
		totalDmg[ven] = 0;
		VectorClear(dmgDir[ven]);
		VectorClear(dmgSpot[ven]);
		dismemberDmg[ven] = qfalse;
		saberKnockbackFlags[ven] = 0;
	}
	numVictims = 0;
}

static void wp_saber_specific_do_hit(const gentity_t* self, const int saberNum, const int bladeNum, const gentity_t* victim, vec3_t impactpoint, const vec3_t hit_normal, const vec3_t blade_dir, const int dmg)
{
	qboolean is_droid = qfalse;

	if (victim->client)
	{
		const class_t npc_class = victim->client->NPC_class;

		if (npc_class == CLASS_SEEKER
			|| npc_class == CLASS_PROBE
			|| npc_class == CLASS_MOUSE
			|| npc_class == CLASS_SBD
			|| npc_class == CLASS_BATTLEDROID
			|| npc_class == CLASS_DROIDEKA
			|| npc_class == CLASS_GONK
			|| npc_class == CLASS_R2D2
			|| npc_class == CLASS_R5D2
			|| npc_class == CLASS_REMOTE
			|| npc_class == CLASS_MARK1
			|| npc_class == CLASS_MARK2
			|| npc_class == CLASS_PROTOCOL
			|| npc_class == CLASS_INTERROGATOR
			|| npc_class == CLASS_ATST
			|| npc_class == CLASS_SENTRY)
		{
			// special droid only behaviors
			is_droid = qtrue;
		}
	}

	gentity_t* te = G_TempEntity(impactpoint, EV_SABER_HIT);

	if (te)
	{
		te->s.otherEntityNum = victim->s.number;
		te->s.otherentityNum2 = self->s.number;
		te->s.weapon = saberNum;
		te->s.legsAnim = bladeNum;

		VectorCopy(impactpoint, te->s.origin);
		// a real direction for the hit effect (it was -impactpoint, the negated world position): the surface
		// normal of the hit, else back along the blade (the cgame only uses angles as the effect direction)
		VectorCopy(hit_normal, te->s.angles);
		if (!VectorNormalize(te->s.angles))
		{
			VectorScale(blade_dir, -1, te->s.angles);
		}

		if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
		{
			//don't let it play with no direction
			te->s.angles[1] = 1;
		}

		if (!is_droid && (victim->client || victim->s.eType == ET_NPC || victim->s.eType == ET_BODY))
		{
			if (dmg < 5)
			{
				te->s.eventParm = 3;
			}
			else if (dmg < 20)
			{
				te->s.eventParm = 2;
			}
			else
			{
				te->s.eventParm = 1;
			}
		}
		else
		{
			if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[saberNum], bladeNum)
				&& self->client->saber[saberNum].saberFlags2 & SFL2_NO_CLASH_FLARE)
			{
				//don't do clash flare
			}
			else if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[saberNum], bladeNum)
				&& self->client->saber[saberNum].saberFlags2 & SFL2_NO_CLASH_FLARE2)
			{
				//don't do clash flare
			}
			else
			{
				if (dmg > SABER_NONATTACK_DAMAGE)
				{
					//I suppose I could tie this into the saberblock event, but I'm tired of adding flags to that thing.
					gentity_t* te_s = G_TempEntity(te->s.origin, EV_SABER_CLASHFLARE);
					VectorCopy(te->s.origin, te_s->s.origin);
				}
				te->s.eventParm = 0;
			}
		}
	}
}
/*
=================
WP_SaberWallEffect

The effect of a blade that a wall stops, as in SP (WP_SaberDamageTrace): the client takes the saber's own hitOtherEffect,
which the server doesn't load, or else the one that belongs to event_parm (SABERHIT_EVPARM_WALL_...). No clash flare. (2026-12-27)
=================
*/
static void WP_SaberWallEffect(const gentity_t* self, const int saber_num, const int blade_num, trace_t* tr,
	const vec3_t blade_dir, const int event_parm)
{
	const saberType_t type = self->client->saber[saber_num].type;

	if (blade_num != 0 && (type == SABER_BROAD || type == SABER_SAI || type == SABER_CLAW))
	{
		return; // only the first blade of these shows effects (SP: g_saberNoEffects)
	}

	gentity_t* te = G_TempEntity(tr->endpos, EV_SABER_HIT);

	te->s.otherEntityNum = ENTITYNUM_NONE; // nobody was hit
	te->s.otherentityNum2 = self->s.number;
	te->s.weapon = saber_num;
	te->s.legsAnim = blade_num;
	te->s.eventParm = event_parm;
	VectorCopy(tr->endpos, te->s.origin);
	VectorCopy(tr->plane.normal, te->s.angles);
	if (VectorCompare(te->s.angles, vec3_origin))
	{
		VectorScale(blade_dir, -1, te->s.angles); // (the trace started in the wall)
	}
}

// a player's blade scratches the wall: a guard hears and sees it (SP: WP_SaberDamageTrace)
static void WP_SaberWallHeard(gentity_t* self)
{
	static int heard_time[MAX_CLIENTS] = { 0 };

	if (self->s.number < MAX_CLIENTS && heard_time[self->s.number] != level.time)
	{
		heard_time[self->s.number] = level.time;
		AddSoundEvent(self, self->r.currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
		AddSightEvent(self, self->r.currentOrigin, 256, AEL_DISCOVERED, 50);
	}
}

// A blade held up in defense that comes to a wall is pushed back, as in SP (WP_SaberDamageTrace): for a player who stands
// still with block and walk held and has hardly any block points left. The way of the blade as SP traces it (WP_SaberDamageForTrace)
static qboolean WP_SaberWallPushesBack(gentity_t* self, const int saber_num, const int blade_num)
{
	playerState_t* ps = &self->client->ps;
	const bladeInfo_t* blade = &self->client->saber[saber_num].blade[blade_num];
	const vec3_t mins = { -2, -2, -2 }, maxs = { 2, 2, 2 }; // (SP: SABER_RADIUS_DAMAGE_DIST)
	vec3_t base = { 0 }, tip = { 0 }, base_next = { 0 }, tip_next = { 0 };

	if (!(ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) || !(self->client->buttons & BUTTON_WALKING)
		|| self->r.svFlags & SVF_BOT || self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self)
		|| ps->fd.blockPoints >= BLOCKPOINTS_DANGER || ps->saberLockTime > level.time || PM_SaberInAttackPure(ps->saberMove)
		|| PM_CrouchAnim(ps->legsAnim) || PM_WalkingAnim(ps->legsAnim) || PM_RunningAnim(ps->legsAnim))
	{
		return qfalse;
	}

	WP_SaberBladeSweep(self, blade, base, tip, base_next, tip_next);
	VectorSubtract(tip, base, tip);
	VectorSubtract(tip_next, base_next, tip_next);
	for (float part = 0.0f; part < 1.0f; part += (part > 0.0f ? 12.0f : 8.0f) / blade->lengthMax)
	{
		trace_t tr = { 0 };
		vec3_t from = { 0 }, to = { 0 };

		VectorMA(base, part, tip, from);
		VectorMA(base_next, part, tip_next, to);
		trap->Trace(&tr, from, mins, maxs, to, self->s.number, MASK_SHOT | CONTENTS_LIGHTSABER, qfalse, 0, 0);
		if (tr.entityNum == ENTITYNUM_WORLD)
		{
			WP_SaberWallHeard(self);
			// SP keeps the place of the hit only when blades bounce off walls (the setting or this saber's flag). Without
			// that its effect lands at the map's zero point, where nobody sees it: none here
			if ((g_SaberBounceOnWalls.integer || self->client->saber[saber_num].saberFlags & SFL_BOUNCE_ON_WALLS)
				&& ps->saberBlocked != BLOCKED_ATK_BOUNCE)
			{
				WP_SaberWallEffect(self, saber_num, blade_num, &tr, blade->muzzleDir, SABERHIT_EVPARM_WALL_REFLECT);
			}
			ps->saberBlocked = BLOCKED_ATK_BOUNCE;
			ps->saberBounceMove = LS_D1_BR + (saberMoveData[ps->saberMove].startQuad - Q_BR);
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean saberDoClashEffect = qfalse;
static vec3_t saberClashPos = { 0 };
static vec3_t saberClashNorm = { 0 };
static int saberClashEventParm = 1;
static int saberClashOther = -1; //the clientNum for the other player involved in the saber clash.
static int saberClashBlocker = ENTITYNUM_NONE; //the blocker, sent in otherEntityNum for the cgame's perfect-block effect
static QINLINE void G_SetViewLock(const gentity_t* self, vec3_t impact_pos, vec3_t impact_normal);
static QINLINE void G_SetViewLockDebounce(const gentity_t* self);

static void WP_SaberDoClash(const gentity_t* self, const int saberNum, const int bladeNum)
{
	if (saberDoClashEffect)
	{
		gentity_t* te = G_TempEntity(saberClashPos, EV_SABER_BLOCK);
		VectorCopy(saberClashPos, te->s.origin);
		VectorCopy(saberClashNorm, te->s.angles);
		te->s.eventParm = saberClashEventParm;
		te->s.otherEntityNum = saberClashBlocker; // unused by old cgames for this event
		te->s.otherentityNum2 = self->s.number;
		te->s.weapon = saberNum;
		te->s.legsAnim = bladeNum;

		if (saberClashOther != -1 && PM_SaberInParry(g_entities[saberClashOther].client->ps.saberMove))
		{
			const gentity_t* other_owner = &g_entities[saberClashOther];

			G_SetViewLock(self, saberClashPos, saberClashNorm);
			G_SetViewLockDebounce(self);

			G_SetViewLock(other_owner, saberClashPos, saberClashNorm);
			G_SetViewLockDebounce(other_owner);
		}
	}
	saberDoClashEffect = qfalse;
}

static QINLINE void G_SetViewLockDebounce(const gentity_t* self)
{
	if (!WalkCheck(self))
	{
		//running pauses you longer
		self->client->viewLockTime = level.time + 500;
	}
	else if (PM_SaberInParry(G_GetParryForBlock(self->client->ps.saberBlocked)) //normal block (not a parry)
		|| !PM_SaberInKnockaway(self->client->ps.saberMove) //didn't parry
		&& self->client->ps.stats[STAT_HEALTH] < self->client->ps.stats[STAT_MAX_HEALTH] * .50)
	{
		//normal block or attacked with less than %50HP
		self->client->viewLockTime = level.time + 300;
	}
	else
	{
		self->client->viewLockTime = level.time;
	}
}

static QINLINE void G_SetViewLock(const gentity_t* self, vec3_t impact_pos, vec3_t impact_normal)
{
	//Sets the view/movement lock flags based on the given information
	vec3_t cross = { 0 };
	vec3_t length = { 0 };
	vec3_t forward = { 0 };
	vec3_t right = { 0 };
	vec3_t up = { 0 };

	if (!self || !self->client)
	{
		return;
	}

	//Since this is the only function that sets/unsets these flags.  We need to clear them
	//all before messing with them.  Otherwise we end up with all the flags piling up until
	//they are cleared.
	self->client->ps.stats[STAT_VIEWLOCK] = 0;

	if (VectorCompare(impact_normal, vec3_origin)
		|| self->client->ps.saberInFlight)
	{
		//bad impact surface normal or our saber is in flight
		return;
	}

	//find the impact point in terms of the player origin
	VectorSubtract(impact_pos, self->client->ps.origin, length);

	//Check for very low hits.  If it's very close to the lower bbox edge just skip view/move locking.
	//This is to prevent issues with many of the saber moves touching the ground naturally.
	if (length[2] < .8 * self->r.mins[2])
	{
		return;
	}

	CrossProduct(length, impact_normal, cross);

	if (cross[0] > 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_UP;
	}
	else if (cross[0] < 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_DOWN;
	}

	if (cross[2] > 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_RIGHT;
	}
	else if (cross[2] < 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_LEFT;
	}

	//Movement lock

	//Forward
	AngleVectors(self->client->ps.viewangles, forward, right, up);
	if (DotProduct(length, forward) < 0)
	{
		//lock backwards
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVEBACK;
	}
	else if (DotProduct(length, forward) > 0)
	{
		//lock forwards
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVEFORWARD;
	}

	if (DotProduct(length, right) < 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVELEFT;
	}
	else if (DotProduct(length, right) > 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVERIGHT;
	}

	if (DotProduct(length, up) > 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVEDOWN;
	}
	else if (DotProduct(length, up) < 0)
	{
		self->client->ps.stats[STAT_VIEWLOCK] |= LOCK_MOVEUP;
	}
}

void AnimateStun(gentity_t* self, gentity_t* inflictor, vec3_t impact)
{
	//place self into a stunned state.
	if (self->client->ps.weapon != WP_SABER)
	{
		//knock them down instead
		G_Knockdown(self, inflictor, vec3_origin, 50, qtrue);
	}
	else if (!PM_SaberInBrokenParry(self->client->ps.saberMove) && !PM_InKnockDown(&self->client->ps))
	{
		if (!PM_SaberInParry(G_GetParryForBlock(self->client->ps.saberBlocked)))
		{
			//not already in a parry position, get one
			// as SP (g_SerenityJediEngineMode): players the MD parry poses, NPCs the plain ones
			if (self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self))
			{
				WP_SaberBlockNonRandom_MD(self, impact, qfalse);
			}
			else
			{
				WP_SaberBlockNonRandom(self, impact, qfalse);
			}
		}

		self->client->ps.saberMove = PM_BrokenParryForParry(G_GetParryForBlock(self->client->ps.saberBlocked));
		self->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;

		//make pain noise
		if (npc_is_dark_jedi(self))
		{
			// Do taunt/anger...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
		else if (npc_is_light_jedi(self))
		{
			// Do taunt...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
		else
		{
			// Do taunt/anger...
			const int call_out = Q_irand(0, 3);

			switch (call_out)
			{
			case 0:
			default:
				G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
				break;
			case 1:
				G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER1), 3000);
				break;
			case 2:
				G_AddVoiceEvent(self, Q_irand(EV_COMBAT1, EV_COMBAT3), 3000);
				break;
			case 3:
				G_AddVoiceEvent(self, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				break;
			}
		}
	}
}

// the saber goes on a bolt block with almost no block points, as SP (wp_saber.cpp): dropped on the easier skills,
// knocked out of the hand from g_npcspskill 2 (SP's g_spskill). It was 75 % knocked away, 25 % dropped (2026-12-14)
void WP_BoltBlockDisarm(gentity_t* victim)
{
	const int saber_ent_num = victim->client->ps.saberEntityNum;

	if (saber_ent_num > 0 && saber_ent_num < ENTITYNUM_WORLD)
	{
		vec3_t throw_dir = { 0, 0, 350 };

		if (g_npcspskill.integer < 2)
		{
			WP_SaberDisarmed(&g_entities[saber_ent_num], victim, throw_dir);
		}
		else
		{
			WP_saberKnockOutOfHand(&g_entities[saber_ent_num], victim, throw_dir);
		}
	}
}
qboolean WP_BrokenBoltBlockKnockBack(gentity_t* victim)
{
	if (!victim || !victim->client)
	{
		return qfalse;
	}

	// only on low block points (as SP): this staggered on every call, and a bolt that glanced off the blade of someone
	// not blocking called it every time
	if (victim->s.weapon != WP_SABER || BG_SabersOff(&victim->client->ps)
		|| victim->client->ps.fd.blockPoints > BLOCKPOINTS_TWENTYFIVE)
	{
		return qfalse;
	}

	WP_BoltBlockStaggerOrStumble(victim);

	// Very low block points: the saber goes too
	if (victim->client->ps.fd.blockPoints <= BLOCKPOINTS_TEN)
	{
		// the saber goes, as SP (by skill, WP_BoltBlockDisarm)
		WP_BoltBlockDisarm(victim);

		// Pain event
		G_AddEvent(victim, EV_PAIN, victim->health);
	}

	return qtrue;
}

static void DoNormalDodge(gentity_t* self, const int dodge_anim)
{
	//have self go into the given dodgeAnim
	//Our own happy way of forcing an anim:
	self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
	self->client->ps.forceDodgeAnim = dodge_anim;
	self->client->ps.forceHandExtendTime = level.time + 300;
	self->client->ps.weaponTime = 300;
	self->client->ps.saberMove = LS_NONE;

	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
}

qboolean DodgeRollCheck(const gentity_t* self, const int dodge_anim, vec3_t forward, vec3_t right)
{
	//checks to see if there's a cliff in the direction that dodgeAnim would travel.
	vec3_t mins = { 0 }, maxs = { 0 }, traceto_mod = { 0 }, tracefrom_mod = { 0 }, move_dir = { 0 };
	trace_t tr = { 0 };
	int dodge_distance = 200; //how far away do we do the scans.

	//determine which direction we're traveling in.
	if (dodge_anim == BOTH_ROLL_F ||
		dodge_anim == BOTH_ROLL_F1 ||
		dodge_anim == BOTH_ROLL_F2 ||
		dodge_anim == BOTH_HOP_F)
	{
		//forward rolls
		VectorCopy(forward, move_dir);
	}
	else if (dodge_anim == BOTH_ROLL_B || dodge_anim == BOTH_HOP_B)
	{
		//backward rolls
		VectorCopy(forward, move_dir);
		VectorScale(move_dir, -1, move_dir);
	}
	else if (dodge_anim == BOTH_GETUP_BROLL_R
		|| dodge_anim == BOTH_GETUP_FROLL_R
		|| dodge_anim == BOTH_ROLL_R
		|| dodge_anim == BOTH_HOP_R)
	{
		//right rolls
		VectorCopy(right, move_dir);
	}
	else if (dodge_anim == BOTH_GETUP_BROLL_L
		|| dodge_anim == BOTH_GETUP_FROLL_L
		|| dodge_anim == BOTH_ROLL_L
		|| dodge_anim == BOTH_HOP_L)
	{
		//left rolls
		VectorCopy(right, move_dir);
		VectorScale(move_dir, -1, move_dir);
	}
	else
	{
		return qfalse;
	}

	if (dodge_anim == BOTH_HOP_L || dodge_anim == BOTH_HOP_R)
	{
		//left/right hops are shorter
		dodge_distance = 120;
	}

	//set up the trace positions
	VectorCopy(self->client->ps.origin, tracefrom_mod);
	VectorMA(tracefrom_mod, dodge_distance, move_dir, traceto_mod);

	mins[0] = -15;
	mins[1] = -15;
	mins[2] = -10; //was -18, changed because bots were hopping over the flag stands
	//on ctf1
	maxs[0] = 15;
	maxs[1] = 15;
	maxs[2] = 32;

	//check for solids/or players in the way.
	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, self->client->ps.clientNum, MASK_PLAYERSOLID, qfalse, 0,
		0);

	if (tr.fraction != 1 || tr.startsolid)
	{
		//something is in the way.
		return qfalse;
	}

	VectorCopy(traceto_mod, tracefrom_mod);

	//check for 20+ feet drops
	traceto_mod[2] -= 200;

	trap->Trace(&tr, tracefrom_mod, mins, maxs, traceto_mod, self->client->ps.clientNum, MASK_SOLID, qfalse, 0, 0);
	if (tr.fraction == 1 && !tr.startsolid)
	{
		//CLIFF!
		return qfalse;
	}

	const int contents = trap->PointContents(tr.endpos, -1);
	if (contents & (CONTENTS_SLIME | CONTENTS_LAVA))
	{
		//the fall point is inside something we don't want to fall to
		return qfalse;
	}

	return qtrue;
}
//Returns qfalse if hit effects/damage is still suppose to be applied.
qboolean G_DoDodge(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc, int* dmg, const int mod)
{
	// 2026-11-10 (audit): null check moved up, it came after the first use
	if (!self || !self->client || !self->inuse || self->health <= 0)
	{
		return qfalse;
	}
	if (BG_MissionWeaponsSP())
	{
		// (2026-12-25) SP has no such dodge: there a bolt or a blast that reaches somebody hurts him. In a mission a player
		// with a gun in his hand took nothing from most of them, his own rocket at his feet included
		return qfalse;
	}

	int dodge_anim = -1;
	int dpcost = BasicWeaponBlockCosts[mod];
	const int saved_dmg = *dmg;
	qboolean no_action = qfalse;

	if (in_camera)
	{
		return qfalse;
	}

	if (self->NPC &&
		(self->client->NPC_class == CLASS_STORMTROOPER
			|| self->client->NPC_class == CLASS_STORMCOMMANDO
			|| self->client->NPC_class == CLASS_SWAMPTROOPER
			|| self->client->NPC_class == CLASS_CLONETROOPER
			|| self->client->NPC_class == CLASS_IMPWORKER
			|| self->client->NPC_class == CLASS_IMPERIAL
			|| self->client->NPC_class == CLASS_SABER_DROID
			|| self->client->NPC_class == CLASS_ASSASSIN_DROID
			|| self->client->NPC_class == CLASS_GONK
			|| self->client->NPC_class == CLASS_MOUSE
			|| self->client->NPC_class == CLASS_PROBE
			|| self->client->NPC_class == CLASS_PROTOCOL
			|| self->client->NPC_class == CLASS_R2D2
			|| self->client->NPC_class == CLASS_R5D2
			|| self->client->NPC_class == CLASS_SEEKER
			|| self->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (dpcost == -1)
	{
		//can't dodge this.
		return qfalse;
	}

	if (self->client->ps.stats[STAT_DODGE] < 30)
	{
		//Not enough dodge
		return qfalse;
	}

	//check for private duel conditions
	if (shooter && shooter->client)
	{
		if (shooter->client->ps.duelInProgress && shooter->client->ps.duelIndex != self->s.number)
		{
			//enemy client is in duel with someone else.
			return qfalse;
		}

		if (self->client->ps.duelInProgress && self->client->ps.duelIndex != shooter->s.number)
		{
			//we're in a duel with someone else.
			return qfalse;
		}
	}

	if (BG_HopAnim(self->client->ps.legsAnim) //in dodge hop
		|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
		&& self->client->ps.userInt3 & 1 << FLAG_DODGEROLL //in dodge roll
		|| mod != MOD_SABER && self->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//already doing a dodge
		return qtrue;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE
		&& mod != MOD_REPEATER_ALT_SPLASH
		&& mod != MOD_FLECHETTE_ALT_SPLASH
		&& mod != MOD_ROCKET_SPLASH
		&& mod != MOD_ROCKET_HOMING_SPLASH
		&& mod != MOD_THERMAL_SPLASH
		&& mod != MOD_TRIP_MINE_SPLASH
		&& mod != MOD_TIMED_MINE_SPLASH
		&& mod != MOD_DET_PACK_SPLASH)
	{
		//can't dodge direct fire in mid-air
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps)
		|| BG_InRoll(&self->client->ps, self->client->ps.legsAnim)
		|| BG_InKnockDown(self->client->ps.legsAnim))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_CHOKE || self->client->ps.fd.forceGripCripple
		|| BG_InGrappleMove(self->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (mod == MOD_MELEE)
	{
		//don't dodge melee attacks for now.
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (self->client->ps.weapon == WP_SABER)
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && PM_CrouchingAnim(self->client->ps.legsAnim))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->client->ps.weapon == WP_SABER && PM_SaberInAttack(self->client->ps.saberMove))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (self->r.svFlags & SVF_BOT
		&& self->client->ps.weapon == WP_SABER
		&& self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
		// if your not a mando or jedi or low FP then you cant dodge
	{
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->ps.weapon != WP_SABER &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_FORCE_DARK_NO_SABER &&
			self->client->pers.botclass != BCLASS_FORCE_LIGHT_NO_SABER &&
			self->client->pers.botclass != BCLASS_BOBAFETT)
		|| self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
		// if your not a mando or jedi or low FP then you cant dodge
	{
		return qfalse;
	}

	if (self->client->ps.fd.forcePower < FATIGUE_DODGE && !(self->r.svFlags & SVF_BOT))
	{
		//Not enough dodge
		return qfalse;
	}

	if (mod == MOD_SABER && shooter && shooter->client)
	{
		//special saber moves have special effects.
		if (shooter->client->ps.saberMove == LS_A_LUNGE
			|| shooter->client->ps.saberMove == LS_SPINATTACK
			|| shooter->client->ps.saberMove == LS_SPINATTACK_DUAL
			|| shooter->client->ps.saberMove == LS_SPINATTACK_GRIEV)
		{
			//attacker is doing lunge special
			if (self->client->ps.userInt3 & 1 << FLAG_FATIGUED)
			{
				//can't dodge a lunge special while fatigued
				return qfalse;
			}
		}

		if (PM_SuperBreakWinAnim(shooter->client->ps.torsoAnim) && self->client->ps.fd.forcePower < 50)
		{
			//can't block super breaks if we're low on DP.
			return qfalse;
		}

		if (!WalkCheck(self)
			|| PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInStart(self->client->ps.saberMove))
		{
			if (self->NPC)
			{
				//can't Dodge saber swings while running or in swing.
				return qtrue;
			}
			return qfalse;
		}
	}

	if (*dmg <= DODGE_MINDAM && mod != MOD_REPEATER)
	{
		dpcost = (int)(dpcost * ((float)*dmg / DODGE_MINDAM));
		no_action = qtrue;
	}
	else if (self->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//you're already dodging but you got hit again.
		dpcost = 0;
	}

	if (mod == MOD_DISRUPTOR_SNIPER && shooter && shooter->client)
	{
		int damage = 0;

		if (shooter->genericValue6 <= 10)
		{
			damage = 10;
		}
		else if (shooter->genericValue6 <= 25)
		{
			damage = 20;
		}
		else if (shooter->genericValue6 < 59)
		{
			damage = 50;
		}
		else if (shooter->genericValue6 == 60)
		{
			damage = 100;
		}

		if (self->client->ps.stats[STAT_DODGE] > damage)
		{
			dpcost = damage;
		}
		else
		{
			return qfalse;
		}
	}

	if (dpcost < self->client->ps.stats[STAT_DODGE])
	{
		G_DodgeDrain(self, shooter, dpcost);
	}
	else if (dpcost != 0 && self->client->ps.stats[STAT_DODGE])
	{
		//still have enough DP for a partial dodge.
		//Scale damage as is appropriate
		*dmg = (int)(*dmg * (self->client->ps.stats[STAT_DODGE] / (float)dpcost));
		G_DodgeDrain(self, shooter, self->client->ps.stats[STAT_DODGE]);
	}
	else
	{
		//not enough DP left
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT) //bots only get 1
	{
		if (self->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			self->client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)
		{
			PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
		}
		else
		{
			PM_AddFatigue(&self->client->ps, FATIGUE_DODGEINGBOT);
		}
	}
	else
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (no_action)
	{
		return qtrue;
	}

	if (mod == MOD_REPEATER_ALT_SPLASH
		|| mod == MOD_FLECHETTE_ALT_SPLASH
		|| mod == MOD_ROCKET_SPLASH
		|| mod == MOD_ROCKET_HOMING_SPLASH
		|| mod == MOD_THERMAL_SPLASH
		|| mod == MOD_TRIP_MINE_SPLASH
		|| mod == MOD_TIMED_MINE_SPLASH
		|| mod == MOD_DET_PACK_SPLASH
		|| mod == MOD_ROCKET)
	{
		//splash damage dodge, dodged by throwing oneself away from the blast into a knockdown
		vec3_t blow_back_dir = { 0 };
		int blow_back_power = saved_dmg;
		VectorSubtract(self->client->ps.origin, dmg_origin, blow_back_dir);
		VectorNormalize(blow_back_dir);

		if (blow_back_power > 1000)
		{
			//clamp blow back power level
			blow_back_power = 1000;
		}
		blow_back_power *= 2;
		G_Throw(self, blow_back_dir, blow_back_power);
		G_Knockdown(self, shooter, blow_back_dir, 600, qtrue);
		return qtrue;
	}

	/*===========================================================================
	doing a positional dodge for direct hit damage (like sabers or blaster bolts)
	===========================================================================*/
	if (hit_loc == -1)
	{
		//Use the last surface impact data as the hit location
		if (d_saberGhoul2Collision.integer && self->client
			&& self->client->g2LastSurfaceModel == G2MODEL_PLAYER
			&& self->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(self->ghoul2, self->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(self, hit_surface, &hit_loc, dmg_origin, vec3_origin, vec3_origin, MOD_SABER);
			}
		}
		else
		{
			//ok, that didn't work.  Try the old math way.
			hit_loc = G_GetHitLocation(self, dmg_origin);
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = level.time + 30000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		}
		break;

	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = BOTH_DODGE_B;
		}
		break;
	case HL_WAIST:
		if (self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			self->client->ps.eFlags |= EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.fd.forceJumpCharge = 280;
			self->client->jetPackTime = (self->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_L, BOTH_DODGE_R);
		}
		break;
	case HL_ARM_RT:
	case HL_HAND_RT:
		dodge_anim = BOTH_DODGE_L;
		break;
	case HL_ARM_LT:
	case HL_HAND_LT:
		dodge_anim = BOTH_DODGE_R;
		break;
	case HL_HEAD:
		dodge_anim = BOTH_CROUCHDODGE;
		break;
	default:
		return qfalse;
	}

	if (dodge_anim != -1)
	{
		if (self->client->ps.forceHandExtend != HANDEXTEND_DODGE && !PM_InKnockDown(&self->client->ps))
		{
			//do a simple dodge
			DoNormalDodge(self, dodge_anim);
		}
		else
		{
			//can't just do a simple dodge
			int rolled = 0;
			vec3_t tangles = { 0 };
			vec3_t forward = { 0 };
			vec3_t right = { 0 };
			vec3_t impactpoint = { 0 };
			int x = 0;
			int fall_check_max = 0;

			VectorSubtract(dmg_origin, self->client->ps.origin, impactpoint);
			VectorNormalize(impactpoint);

			VectorSet(tangles, 0, self->client->ps.viewangles[YAW], 0);

			AngleVectors(tangles, forward, right, NULL);

			const float fdot = DotProduct(impactpoint, forward);
			const float rdot = DotProduct(impactpoint, right);

			if (PM_InKnockDown(&self->client->ps))
			{
				//ground dodge roll
				fall_check_max = 2;
				if (rdot < 0)
				{
					//Right
					if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| self->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| self->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_R;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_R;
					}
				}
				else
				{
					//left
					if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| self->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| self->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_L;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_L;
					}
				}
			}
			else
			{
				//normal Dodge rolls.
				fall_check_max = 4;
				if (fabs(fdot) > fabs(rdot))
				{
					//Forward/Back
					if (fdot < 0)
					{
						//Forward
						rolled = BOTH_HOP_F;
					}
					else
					{
						//Back
						rolled = BOTH_HOP_B;
					}
				}
				else
				{
					//Right/Left
					if (rdot < 0)
					{
						//Right
						rolled = BOTH_HOP_R;
					}
					else
					{
						//Left
						rolled = BOTH_HOP_L;
					}
				}
			}

			for (x = 0; x < fall_check_max; x++)
			{
				//check for a valid rolling direction..namely someplace where we
				//won't roll off cliffs
				if (DodgeRollCheck(self, rolled, forward, right))
				{
					//passed check
					break;
				}

				//otherwise, rotate to try the next possible direction
				//reset to start of possible moves if we're at the end of the list
				//for the perspective roll type.
				if (rolled == BOTH_GETUP_BROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_L;
				}
				else if (rolled == BOTH_GETUP_BROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_R;
				}
				else if (rolled == BOTH_GETUP_FROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_L;
				}
				else if (rolled == BOTH_GETUP_FROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_R;
				}
				else if (rolled == BOTH_ROLL_R)
				{
					//reset to start of the possible normal roll directions
					if (self->client->ps.weapon == WP_SABER)
					{
						rolled = BOTH_ROLL_F;
					}
					else if (self->client->ps.weapon == WP_MELEE)
					{
						rolled = BOTH_ROLL_F2;
					}
					else
					{
						rolled = BOTH_ROLL_F;
					}
				}
				else if (rolled == BOTH_HOP_R)
				{
					//reset to the start of possible hop directions
					rolled = BOTH_HOP_F;
				}
				else
				{
					//just advance the roll move
					rolled++;
				}
			}

			if (x == fall_check_max)
			{
				//we don't have a valid position to dodge roll to. just do a normal dodge
				DoNormalDodge(self, dodge_anim);
			}
			else
			{
				//ok, we can do the dodge hops/rolls
				if (PM_InKnockDown(&self->client->ps)
					|| BG_HopAnim(rolled))
				{
					//ground dodge roll
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				else
				{
					//normal dodge roll
					self->client->ps.legsTimer = 0;
					self->client->ps.legsAnim = 0;
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 150);
					G_AddEvent(self, EV_ROLL, 0);
					self->r.maxs[2] = self->client->ps.crouchheight;
					self->client->ps.viewheight = DEFAULT_VIEWHEIGHT;
					self->client->ps.pm_flags &= ~PMF_DUCKED;
					self->client->ps.pm_flags |= PMF_ROLLING;
				}

				//set the dodge roll flag
				self->client->ps.userInt3 |= 1 << FLAG_DODGEROLL;

				//set weapontime
				self->client->ps.weaponTime = self->client->ps.torsoTimer;

				//clear out the old dodge move.
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
				self->client->ps.forceDodgeAnim = 0;
				self->client->ps.forceHandExtendTime = 0;
				self->client->ps.saberMove = LS_NONE;
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
			}
		}
		return qtrue;
	}
	return qfalse;
}

qboolean G_DoSaberDodge(gentity_t* dodger, gentity_t* attacker, vec3_t dmg_origin, int hit_loc, int* dmg, const int mod)
{
	// 2026-11-10 (audit): null check moved up, it came after the first use
	if (!dodger || !dodger->client || !dodger->inuse || dodger->health <= 0)
	{
		return qfalse;
	}

	int dodge_anim = -1;
	int dpcost = BasicWeaponBlockCosts[MOD_SABER];
	const int saved_dmg = *dmg;
	qboolean no_action = qfalse;

	if (in_camera)
	{
		return qfalse;
	}

	if (dodger->NPC &&
		(dodger->client->NPC_class == CLASS_STORMTROOPER
			|| dodger->client->NPC_class == CLASS_STORMCOMMANDO
			|| dodger->client->NPC_class == CLASS_SWAMPTROOPER
			|| dodger->client->NPC_class == CLASS_CLONETROOPER
			|| dodger->client->NPC_class == CLASS_IMPWORKER
			|| dodger->client->NPC_class == CLASS_IMPERIAL
			|| dodger->client->NPC_class == CLASS_SABER_DROID
			|| dodger->client->NPC_class == CLASS_ASSASSIN_DROID
			|| dodger->client->NPC_class == CLASS_GONK
			|| dodger->client->NPC_class == CLASS_MOUSE
			|| dodger->client->NPC_class == CLASS_PROBE
			|| dodger->client->NPC_class == CLASS_PROTOCOL
			|| dodger->client->NPC_class == CLASS_R2D2
			|| dodger->client->NPC_class == CLASS_R5D2
			|| dodger->client->NPC_class == CLASS_SEEKER
			|| dodger->client->NPC_class == CLASS_INTERROGATOR))
	{
		// don't get Dodge.
		return qfalse;
	}

	if (dpcost == -1)
	{
		//can't dodge this.
		return qfalse;
	}

	//check for private duel conditions
	if (attacker && attacker->client)
	{
		if (attacker->client->ps.duelInProgress && attacker->client->ps.duelIndex != dodger->s.number)
		{
			//enemy client is in duel with someone else.
			return qfalse;
		}

		if (dodger->client->ps.duelInProgress && dodger->client->ps.duelIndex != attacker->s.number)
		{
			//we're in a duel with someone else.
			return qfalse;
		}
	}

	if (BG_HopAnim(dodger->client->ps.legsAnim) //in dodge hop
		|| BG_InRoll(&dodger->client->ps, dodger->client->ps.legsAnim)
		&& dodger->client->ps.userInt3 & 1 << FLAG_DODGEROLL //in dodge roll
		|| mod != MOD_SABER && dodger->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//already doing a dodge
		return qtrue;
	}

	if (dodger->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge direct fire in mid-air
		return qfalse;
	}

	if (PM_InKnockDown(&dodger->client->ps)
		|| BG_InRoll(&dodger->client->ps, dodger->client->ps.legsAnim)
		|| BG_InKnockDown(dodger->client->ps.legsAnim))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (dodger->client->ps.forceHandExtend == HANDEXTEND_CHOKE || dodger->client->ps.fd.forceGripCripple
		|| BG_InGrappleMove(dodger->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(dodger->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (dodger->client->ps.legsAnim == BOTH_MEDITATE || dodger->client->ps.legsAnim == BOTH_MEDITATE_SABER)
	{//can't dodge while meditating.
		return qfalse;
	}

	if (dodger->client->ps.weapon == WP_SABER && ((dodger->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (dodger->client->ps.weapon == WP_SABER && PM_CrouchingAnim(dodger->client->ps.legsAnim))
	{
		return qfalse; //dont do if we are already blocking
	}

	if (!(dodger->client->pers.cmd.buttons & BUTTON_USE) && !(dodger->r.svFlags & SVF_BOT))
	{
		return qfalse;
	}

	if (dodger->r.svFlags & SVF_BOT //A bot
		&& dodger->client->ps.weapon == WP_SABER // with a saber
		&& (dodger->client->ps.fd.blockPoints <= FATIGUE_DODGEINGBOT ||
			dodger->client->ps.fd.forcePower <= FATIGUE_DODGEINGBOT ||
			dodger->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY))// if your low then you cant dodge
	{
		return qfalse;
	}

	if ((dodger->r.svFlags & SVF_BOT
		&& dodger->client->ps.weapon != WP_SABER
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN1
		&& dodger->client->pers.botclass != BCLASS_MANDOLORIAN2
		&& dodger->client->pers.botclass != BCLASS_BOBAFETT))// if your not a mando or jedi then you cant dodge
	{
		return qfalse;
	}

	if (dodger->r.svFlags & SVF_BOT
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
		&& dodger->client->pers.botclass == BCLASS_MANDOLORIAN2
		&& dodger->client->pers.botclass == BCLASS_BOBAFETT && dodger->client->ps.fd.forcePower <= FATIGUE_DODGEINGBOT)// if your a mando low FP then you cant dodge
	{
		return qfalse;
	}

	if (dodger->client->ps.fd.forcePower < dpcost + FATIGUE_DODGEING && !(dodger->r.svFlags & SVF_BOT)) //player
	{
		//Not enough dodge
		return qfalse;
	}

	if (mod == MOD_SABER && attacker && attacker->client)
	{
		//special saber moves have special effects.
		if (attacker->client->ps.saberMove == LS_A_LUNGE
			|| attacker->client->ps.saberMove == LS_SPINATTACK
			|| attacker->client->ps.saberMove == LS_SPINATTACK_DUAL
			|| attacker->client->ps.saberMove == LS_SPINATTACK_GRIEV)
		{
			//attacker is doing lunge special
			if (dodger->client->ps.userInt3 & 1 << FLAG_FATIGUED)
			{
				//can't dodge a lunge special while fatigued
				return qfalse;
			}
		}

		if (PM_SuperBreakWinAnim(attacker->client->ps.torsoAnim) && dodger->client->ps.fd.forcePower < 50)
		{
			//can't block super breaks if we're low on DP.
			return qfalse;
		}

		if (!WalkCheck(dodger)
			|| PM_SaberInAttack(dodger->client->ps.saberMove)
			|| PM_SaberInStart(dodger->client->ps.saberMove))
		{
			return qfalse;
		}
	}

	if (*dmg <= DODGE_MINDAM && mod == MOD_SABER)
	{
		dpcost = (int)(dpcost * ((float)*dmg / DODGE_MINDAM));
		no_action = qtrue;
	}
	else if (dodger->client->ps.forceHandExtend == HANDEXTEND_DODGE)
	{
		//you're already dodging but you got hit again.
		dpcost = 0;
	}

	if (dodger->r.svFlags & SVF_BOT) //bots only get 1
	{
		PM_AddFatigue(&dodger->client->ps, FATIGUE_DODGEINGBOT);
	}
	else
	{
		PM_AddFatigue(&dodger->client->ps, dpcost);
	}

	if (no_action)
	{
		return qtrue;
	}

	if (mod == MOD_REPEATER_ALT_SPLASH
		|| mod == MOD_FLECHETTE_ALT_SPLASH
		|| mod == MOD_ROCKET_SPLASH
		|| mod == MOD_ROCKET_HOMING_SPLASH
		|| mod == MOD_THERMAL_SPLASH
		|| mod == MOD_TRIP_MINE_SPLASH
		|| mod == MOD_TIMED_MINE_SPLASH
		|| mod == MOD_DET_PACK_SPLASH
		|| mod == MOD_ROCKET)
	{
		//splash damage dodge, dodged by throwing oneself away from the blast into a knockdown
		vec3_t blow_back_dir = { 0 };
		int blow_back_power = saved_dmg;
		VectorSubtract(dodger->client->ps.origin, dmg_origin, blow_back_dir);
		VectorNormalize(blow_back_dir);

		if (blow_back_power > 1000)
		{
			//clamp blow back power level
			blow_back_power = 1000;
		}
		blow_back_power *= 2;
		G_Throw(dodger, blow_back_dir, blow_back_power);
		G_Knockdown(dodger, attacker, blow_back_dir, 600, qtrue);
		return qtrue;
	}

	/*===========================================================================
	doing a positional dodge for direct hit damage (like sabers or blaster bolts)
	===========================================================================*/
	if (hit_loc == -1)
	{
		//Use the last surface impact data as the hit location
		if (d_saberGhoul2Collision.integer && dodger->client
			&& dodger->client->g2LastSurfaceModel == G2MODEL_PLAYER
			&& dodger->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(dodger->ghoul2, dodger->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(dodger, hit_surface, &hit_loc, dmg_origin, vec3_origin, vec3_origin, MOD_SABER);
			}
		}
		else
		{
			//ok, that didn't work.  Try the old math way.
			hit_loc = G_GetHitLocation(dodger, dmg_origin);
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = level.time + 30000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		}
		break;

	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_BACK:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = BOTH_DODGE_B;
		}
		break;
	case HL_WAIST:
		if (dodger->client->pers.botclass == BCLASS_MANDOLORIAN
			|| dodger->client->pers.botclass == BCLASS_BOBAFETT
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| dodger->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			dodger->client->jetPackOn = qtrue;
			dodger->client->ps.eFlags |= EF_JETPACK_ACTIVE;
			dodger->client->ps.eFlags |= EF_JETPACK_FLAMING;
			dodger->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(dodger);
			dodger->client->ps.fd.forceJumpCharge = 280;
			dodger->client->jetPackTime = (dodger->client->jetPackTime + level.time) / 2 + 10000;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_L, BOTH_DODGE_R);
		}
		break;
	case HL_ARM_RT:
	case HL_HAND_RT:
		dodge_anim = BOTH_DODGE_L;
		break;
	case HL_ARM_LT:
	case HL_HAND_LT:
		dodge_anim = BOTH_DODGE_R;
		break;
	case HL_HEAD:
		dodge_anim = BOTH_CROUCHDODGE;
		break;
	default:
		return qfalse;
	}

	if (dodge_anim != -1)
	{
		if (dodger->client->ps.forceHandExtend != HANDEXTEND_DODGE && !PM_InKnockDown(&dodger->client->ps))
		{
			//do a simple dodge
			DoNormalDodge(dodger, dodge_anim);
		}
		else
		{
			//can't just do a simple dodge
			int rolled = 0;
			vec3_t tangles = { 0 };
			vec3_t forward = { 0 };
			vec3_t right = { 0 };
			vec3_t impactpoint = { 0 };
			int x = 0;
			int fall_check_max = 0;

			VectorSubtract(dmg_origin, dodger->client->ps.origin, impactpoint);
			VectorNormalize(impactpoint);

			VectorSet(tangles, 0, dodger->client->ps.viewangles[YAW], 0);

			AngleVectors(tangles, forward, right, NULL);

			const float fdot = DotProduct(impactpoint, forward);
			const float rdot = DotProduct(impactpoint, right);

			if (PM_InKnockDown(&dodger->client->ps))
			{
				//ground dodge roll
				fall_check_max = 2;
				if (rdot < 0)
				{
					//Right
					if (dodger->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| dodger->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| dodger->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_R;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_R;
					}
				}
				else
				{
					//left
					if (dodger->client->ps.legsAnim == BOTH_KNOCKDOWN3
						|| dodger->client->ps.legsAnim == BOTH_KNOCKDOWN5
						|| dodger->client->ps.legsAnim == BOTH_LK_DL_ST_T_SB_1_L)
					{
						rolled = BOTH_GETUP_FROLL_L;
					}
					else
					{
						rolled = BOTH_GETUP_BROLL_L;
					}
				}
			}
			else
			{
				//normal Dodge rolls.
				fall_check_max = 4;
				if (fabs(fdot) > fabs(rdot))
				{
					//Forward/Back
					if (fdot < 0)
					{
						//Forward
						rolled = BOTH_HOP_F;
					}
					else
					{
						//Back
						rolled = BOTH_HOP_B;
					}
				}
				else
				{
					//Right/Left
					if (rdot < 0)
					{
						//Right
						rolled = BOTH_HOP_R;
					}
					else
					{
						//Left
						rolled = BOTH_HOP_L;
					}
				}
			}

			for (x = 0; x < fall_check_max; x++)
			{
				//check for a valid rolling direction..namely someplace where we
				//won't roll off cliffs
				if (DodgeRollCheck(dodger, rolled, forward, right))
				{
					//passed check
					break;
				}

				//otherwise, rotate to try the next possible direction
				//reset to start of possible moves if we're at the end of the list
				//for the perspective roll type.
				if (rolled == BOTH_GETUP_BROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_L;
				}
				else if (rolled == BOTH_GETUP_BROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_BROLL_R;
				}
				else if (rolled == BOTH_GETUP_FROLL_R)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_L;
				}
				else if (rolled == BOTH_GETUP_FROLL_L)
				{
					//there's only two possible evasions in this mode.
					rolled = BOTH_GETUP_FROLL_R;
				}
				else if (rolled == BOTH_ROLL_R)
				{
					//reset to start of the possible normal roll directions
					if (dodger->client->ps.weapon == WP_SABER)
					{
						rolled = BOTH_ROLL_F;
					}
					else if (dodger->client->ps.weapon == WP_MELEE)
					{
						rolled = BOTH_ROLL_F2;
					}
					else
					{
						rolled = BOTH_ROLL_F;
					}
				}
				else if (rolled == BOTH_HOP_R)
				{
					//reset to the start of possible hop directions
					rolled = BOTH_HOP_F;
				}
				else
				{
					//just advance the roll move
					rolled++;
				}
			}

			if (x == fall_check_max)
			{
				//we don't have a valid position to dodge roll to. just do a normal dodge
				DoNormalDodge(dodger, dodge_anim);
			}
			else
			{
				//ok, we can do the dodge hops/rolls
				if (PM_InKnockDown(&dodger->client->ps)
					|| BG_HopAnim(rolled))
				{
					//ground dodge roll
					G_SetAnim(dodger, &dodger->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				else
				{
					//normal dodge roll
					dodger->client->ps.legsTimer = 0;
					dodger->client->ps.legsAnim = 0;
					G_SetAnim(dodger, &dodger->client->pers.cmd, SETANIM_BOTH, rolled,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 150);
					G_AddEvent(dodger, EV_ROLL, 0);
					dodger->r.maxs[2] = dodger->client->ps.crouchheight;
					dodger->client->ps.viewheight = DEFAULT_VIEWHEIGHT;
					dodger->client->ps.pm_flags &= ~PMF_DUCKED;
					dodger->client->ps.pm_flags |= PMF_ROLLING;
				}

				//set the dodge roll flag
				dodger->client->ps.userInt3 |= 1 << FLAG_DODGEROLL;

				//set weapontime
				dodger->client->ps.weaponTime = dodger->client->ps.torsoTimer;

				//clear out the old dodge move.
				dodger->client->ps.forceHandExtend = HANDEXTEND_NONE;
				dodger->client->ps.forceDodgeAnim = 0;
				dodger->client->ps.forceHandExtendTime = 0;
				dodger->client->ps.saberMove = LS_NONE;
				G_Sound(dodger, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
			}
		}
		return qtrue;
	}
	return qfalse;
}

int hit_loc[MAX_SABER_VICTIMS];

static qboolean WP_SaberTryStickInBodyDmg(gentity_t* owner, gentity_t* victim, int damage);
extern qboolean WP_SaberThrowerIsYoda(const gentity_t* owner);
extern qboolean WP_SaberBodyCanStick(const gentity_t* owner, const gentity_t* victim);
extern void WP_SaberBodyNoCutThisHit(const gentity_t* victim);
// The saber move each attacker had at the last swing check. A change to an attack, start or transition move begins
// a new swing (see WP_SaberPositionUpdate).
static short swingLastMove[MAX_GENTITIES];

// ------------------------------------------------------------
// SP's saber damage rules on MP's scale (2026-11-03, parity batch 6, DH option A). MP keeps one damage value per hit at
// its own level (normal 35 / 50 / 70 by g_saberRealisticCombat 0 / 1 / 2, kill moves 200); on top of that, as SP's
// WP_SaberApplyDamageMD: a stab-down kills (the victim's health + armor), and a special attack that isn't a kill move
// does SP's per-style damage range for it, scaled by how close the hit is to the attack anim's peak (SP
// G_GetAttackDamageMD) and rescaled from SP's level to MP's by MP normal hit / SP normal hit (35/10, 50/25, 70/30),
// never more than a kill move. g_saberRealisticCombat 3+ stays MP's own.
// ------------------------------------------------------------
static qboolean G_SPStabDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
		return qtrue;
	default:
		return qfalse;
	}
}

/*
Missions: a player's thrown saber does to an NPC without a saber what one throw does in SP (2026-12-23). There the blade stays
in the body and cuts every 50 ms, a hundred each time: two or three cuts before a man reels out of it, ten to thirteen on a
hazard trooper or a rancor (measured). MP's saber drops at the first touch, so that one does them all, whether the blade finds
him first (CheckSaberDamage, it was 50) or the saber itself (WP_CheckThrownSaberDamaged, 30). Saber users parry it in both
games. How it flies stays MP's.
*/
#define SABER_THROWN_CUT_DAMAGE(thrower) ((int)ceilf(100.0f * (thrower)->client->saber[0].damageScale))

static int WP_ThrownSaberCuts(const gentity_t* saber_owner, const gentity_t* victim)
{
	if (!G_IsMission() || saber_owner->s.number >= MAX_CLIENTS || saber_owner->r.svFlags & SVF_BOT
		|| !victim->client || victim->s.eType != ET_NPC || victim->s.weapon == WP_SABER || victim->health <= 0)
	{
		return 0;
	}
	switch (victim->client->NPC_class)
	{
	case CLASS_VEHICLE:
		return 0;
	case CLASS_HAZARD_TROOPER:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
		return 10;
	default:
		return 2;
	}
}

static void WP_ThrownSaberCutBody(gentity_t* saber_owner, gentity_t* victim, vec3_t dir, vec3_t point, const int cuts, int dflags)
{
	if (!(dflags & (DAMAGE_SABER_KNOCKBACK1 | DAMAGE_SABER_KNOCKBACK1_B2)))
	{
		dflags |= DAMAGE_NO_KNOCKBACK; // (as SP's)
	}
	for (int cut = 0; cut < cuts && victim->inuse && victim->client && victim->health > 0; cut++)
	{
		if (cut || cuts > 2)
		{
			// only the first cut can meet an arm or a hand, the others go through the body (and SP knows no places on the
			// big ones): no less damage for the place
			victim->client->g2LastSurfaceTime = 0;
		}
		G_Damage(victim, saber_owner, saber_owner, dir, point, SABER_THROWN_CUT_DAMAGE(saber_owner), dflags, MOD_SABER);
	}
	saber_owner->client->ps.saberAttackWound = level.time + 500; // (this throw is done with him)
}

// where on the model it hits: along its way, and if that passes beside the body, towards its middle at the saber's height.
// (The box trace to his origin found the hip or a leg, whatever was hit.) qfalse: the box it is
static qboolean WP_ThrownSaberModelPoint(const gentity_t* saberent, const gentity_t* victim, trace_t* tr)
{
	vec3_t blade_mins = { -8.0f, -8.0f, -8.0f };
	vec3_t blade_maxs = { 8.0f, 8.0f, 8.0f };
	vec3_t way = { 0 }, from = { 0 }, to = { 0 };
	trace_t model = *tr;

	VectorCopy(saberent->s.pos.trDelta, way);
	if (VectorNormalize(way) > 0.0f)
	{
		VectorMA(saberent->r.currentOrigin, -32.0f, way, from);
		VectorMA(saberent->r.currentOrigin, 96.0f, way, to);
		model.entityNum = victim->s.number;
		if (G_G2TraceCollide(&model, from, to, blade_mins, blade_maxs))
		{
			*tr = model;
			return qtrue;
		}
	}
	VectorCopy(saberent->r.currentOrigin, from);
	VectorCopy(victim->client->ps.origin, to);
	to[2] = Com_Clamp(victim->r.absmin[2] + 8.0f, victim->r.absmax[2] - 8.0f, from[2]);
	model = *tr;
	model.entityNum = victim->s.number;
	if (G_G2TraceCollide(&model, from, to, blade_mins, blade_maxs))
	{
		*tr = model;
		return qtrue;
	}
	return qfalse;
}

// SP's damage range (realistic 0 / 1 / 2: min, max) for the special attack self is doing, on MP's scale (sp: on SP's own)
static int G_SPSpecialAttackDamage(const gentity_t* self, const qboolean sp)
{
	static const float toMP[3] = { 35.0f / 10.0f, 50.0f / 25.0f, 70.0f / 30.0f };
	static const int leap[3][2] = { { 23, 45 },{ 30, 60 },{ 60, 100 } };
	static const int kataStrong[3][2] = { { 30, 60 },{ 40, 80 },{ 50, 100 } };
	static const int kataMedium[3][2] = { { 20, 40 },{ 25, 50 },{ 30, 60 } };
	static const int kataFast[3][2] = { { 11, 30 },{ 15, 35 },{ 20, 40 } };
	static const int kataStaff[3][2] = { { 26, 45 },{ 35, 60 },{ 50, 70 } };
	static const int backStrong[3][2] = { { 30, 56 },{ 40, 75 },{ 50, 100 } };
	static const int backStaff[3][2] = { { 26, 40 },{ 35, 50 },{ 50, 70 } };
	static const int overMedium[3][2] = { { 20, 60 },{ 20, 70 },{ 20, 80 } };
	static const int overFast[3][2] = { { 10, 50 },{ 10, 50 },{ 10, 50 } };
	static const int overStaff[3][2] = { { 30, 50 },{ 35, 60 },{ 40, 70 } };
	static const int rollStab[3][2] = { { 23, 45 },{ 30, 60 },{ 50, 80 } };
	static const int lungeStab[3][2] = { { 10, 30 },{ 30, 60 },{ 40, 80 } };
	static const int other[3][2] = { { 20, 40 },{ 50, 120 },{ 75, 180 } };
	const int level = g_saberRealisticCombat.integer < 0 ? 0 : g_saberRealisticCombat.integer > 2 ? 2 : g_saberRealisticCombat.integer;
	const int style = self->client->ps.fd.saberAnimLevel;
	const int anim = self->client->ps.torsoAnim;
	const int move = self->client->ps.saberMove;
	const qboolean strong = style == SS_STRONG || style == SS_DESANN ? qtrue : qfalse;
	const qboolean fast = style == SS_FAST || style == SS_TAVION ? qtrue : qfalse;
	const int(*range)[2] = other;
	float mult = 0.5f;

	if (anim == BOTH_FORCELONGLEAP_ATTACK || anim == BOTH_FORCEJUMPDASH_ATTACK)
	{
		range = leap;
	}
	else if (PM_SaberInKata((saberMoveName_t)move))
	{
		range = strong ? kataStrong : style == SS_MEDIUM ? kataMedium : fast ? kataFast : kataStaff;
	}
	else if (PM_SaberInBackAttack((saberMoveName_t)move))
	{
		range = strong || style == SS_BLASTER ? backStrong : style == SS_MEDIUM ? kataMedium : fast ? kataFast : backStaff;
	}
	else if (PM_SaberInOverHeadSlash((saberMoveName_t)move))
	{
		range = strong || style == SS_BLASTER ? backStrong : style == SS_MEDIUM ? overMedium : fast ? overFast : overStaff;
	}
	else if (move == LS_ROLL_STAB)
	{
		range = rollStab;
	}
	else if (move == LS_A_LUNGE)
	{
		range = lungeStab;
	}
	else
	{
		mult = 0.65f;
	}

	const float scale = sp ? 1.0f : toMP[level];
	const int dmg = G_GetAttackDamageMD(self, (int)(range[level][0] * scale), (int)(range[level][1] * scale), mult);
	return dmg > SABER_MAXHITDAMAGE ? SABER_MAXHITDAMAGE : dmg;
}

static qboolean WP_SPThrownSaberKnockawayTarget(const gentity_t* ent);
static void WP_SPThrownSaberKnockaway(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* boss, vec3_t pos, vec3_t normal);

// is victim the monster (wampa, rancor) that holds self in its hand
static qboolean WP_HeldByVictim(const gentity_t* self, const gentity_t* victim)
{
	return self->client && victim && self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER && self->client->ps.hasLookTarget
		&& self->client->ps.lookTarget == victim->s.number ? qtrue : qfalse;
}

// (SP) an actor whose blade a script lets touch others: SET_SABERCOLLISIONS, BOTH_CIN_16 / 17
qboolean G_InCinematicSaberAnim(const gentity_t* self)
{
	return self->NPC && self->NPC->behaviorState == BS_CINEMATIC
		&& (self->client->saberCollisions || self->client->ps.torsoAnim == BOTH_CIN_16
			|| self->client->ps.torsoAnim == BOTH_CIN_17) ? qtrue : qfalse;
}

// SP moves a fighter between two looks at his blade: a blow that was stopped is over by then. MP's server looks more often than
// its NPCs move (every 50 ms): one blow was parried up to eleven times, and cost its block points each time
static int saber_stopped[MAX_GENTITIES]; // when somebody last blocked this one's blow

static qboolean WP_SaberBlowOver(const gentity_t* self)
{
	const int last = saber_stopped[self->s.number];

	return last < level.time && level.time < last + SABER_SP_FRAME_MS * 3 / 2 && self->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE
		&& !self->client->ps.saberInFlight
		&& !(WP_SaberAsSP(self) && PM_SaberInSpecialAttack(self->client->ps.torsoAnim)) ? qtrue : qfalse; // (it goes on after a block)
}

// SP's harm of a blow (WP_SaberApplyDamage) instead of MP's own 35, 50 or 70 for a swing and 200 for a special move: players where
// SP's saber rules count and the NPCs they fight there. A swing never kills an NPC who has 30 health or more
static int WP_SaberSPHarm(gentity_t* self, const gentity_t* victim, const int dmg, int* dflags)
{
	static const int npc[3] = { 10, 25, 30 }, others[3] = { 5, 15, 35 };
	const int real = Q_max(g_saberRealisticCombat.integer, 0), anim = self->client->ps.torsoAnim;

	if (!PM_SaberInSpecialAttack(anim))
	{
		if (real > 2)
		{
			return Com_Clampi(50, 100, dmg);
		}
		if (victim->NPC && victim->health >= 30)
		{
			*dflags |= DAMAGE_NO_KILL;
			return npc[real];
		}
		return others[real];
	}
	if (victim->s.weapon != WP_SABER || !victim->client)
	{
		return Com_Clampi(25, real ? 100 : 75, dmg);
	}
	if (G_SPStabDownAnim(anim))
	{
		const int kill = victim->health + victim->client->ps.stats[STAT_ARMOR]; // (it kills)

		return Q_max(kill, real ? 80 : 60);
	}
	return G_SPSpecialAttackDamage(self, qtrue);
}

// ... times what the blade's file says (damageScale). dmg: MP's own harm, which has that already, plain: without it
static int WP_SaberHarm(gentity_t* self, const int saber_num, const int blade_num, const gentity_t* victim, const int plain, const int dmg, int* dflags)
{
	const saberInfo_t* saber = &self->client->saber[saber_num];

	if (!bg_spSaber || self->r.svFlags & SVF_BOT || dmg <= SABER_NONATTACK_DAMAGE
		|| g_saberdebug.integer || PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		return dmg;
	}
	return (int)ceilf((float)WP_SaberSPHarm(self, victim, plain, dflags) * g_saberDamageScale.value
		* (WP_SaberBladeUseSecondBladeStyle(saber, blade_num) ? saber->damageScale2 : saber->damageScale));
}

// SP's blade is stopped where it meets the one of somebody who blocks, be his body in its way or not. MP asked only the one
// whose body (or blade itself) the trace had reached. On its way to a blow or back from one it is parried too, once in each
// frame of SP (sab_beh_blade_touched)
static gentity_t* WP_SaberStoppedBy(gentity_t* atk, const int rSaberNum, const int rBladeNum, vec3_t place)
{
	const playerState_t* ps = &atk->client->ps;
	const qboolean strikes = WP_SaberIsBlow(atk);
	static saberLook_t look; // static: 35 KB off the stack (C6262)

	if (ps->saberInFlight || !strikes && (!PM_SaberInTransitionAny(ps->saberMove)
		|| ps->weaponstate != WEAPON_FIRING || ps->saberBlocked != BLOCKED_NONE || ps->saberLockTime > level.time
		|| level.time < atk->client->saberTouchTime + SABER_SP_FRAME_MS && level.time >= atk->client->saberTouchTime))
	{
		return NULL;
	}
	WP_SaberLookStart(&look, atk, rSaberNum, rBladeNum, qfalse);
	WP_SaberLookNear(&look);
	WP_SaberLook(&look);
	if (look.part >= 1.0f)
	{
		return NULL;
	}
	if (!strikes)
	{
		atk->client->saberTouchTime = level.time;
	}
	VectorCopy(look.place, place);
	return look.stopped_by;
}

// the smash down on the floor (its blast comes where the blade gets there)
static qboolean WP_SaberSmashes(const gentity_t* self)
{
	const int arms = self->client->ps.torsoAnim;

	return PM_StyleSaberAnimToBase(arms, SS_DESANN) == BOTH_SMASHDOWN_SINGLE
		|| arms == BOTH_SMASHDOWN_STAFF
		|| arms == BOTH_SMASHDOWN_DUAL ? qtrue : qfalse;
}

static qboolean WP_SaberMeets(gentity_t* self, const int rSaberNum, const int rBladeNum, const saberHit_t* met, const qboolean blow,
	const qboolean hurts, const gentity_t* stopped_by);

// a blade that strikes knocks what it reaches of the things of the physics world into the way it goes, once a swing
static void WP_SaberKnockThings(const gentity_t* self, const int rSaberNum, const int rBladeNum, const vec3_t from, const vec3_t to)
{
	const bladeInfo_t* swung = &self->client->saber[rSaberNum].blade[rBladeNum];
	vec3_t tip_now = { 0 }, tip_before = { 0 }, swing = { 0 };

	VectorMA(swung->muzzlePoint, swung->lengthMax, swung->muzzleDir, tip_now);
	VectorMA(swung->muzzlePointOld, swung->lengthMax, swung->muzzleDirOld, tip_before);
	VectorSubtract(tip_now, tip_before, swing);
	if (VectorLengthSquared(swing) < 1.0f)
	{
		VectorSubtract(to, from, swing); // (a stab: along the blade)
		VectorNormalize(swing);
	}
	G_ThingSaberBlade(self, from, to, swing);
}

// SP's strike: who can block answers first where the blades meet, and takes the harm away from himself. Then everybody is hurt whom a point of the
// blade has met before that
static void WP_SaberStrike(gentity_t* self, const int rSaberNum, const int rBladeNum, const qboolean blow, qboolean hurts)
{
	const bladeInfo_t* blade = &self->client->saber[rSaberNum].blade[rBladeNum];
	playerState_t* ps = &self->client->ps;
	int safe = ENTITYNUM_NONE;
	static saberLook_t look; // static: 35 KB off the stack (C6262). Nothing it does strikes again in the same call
	vec3_t tip;

	VectorMA(blade->muzzlePoint, blade->lengthMax, blade->muzzleDir, tip);
	if (blow || hurts || PM_SaberInTransition(ps->saberMove))
	{
		WP_SaberKnockThings(self, rSaberNum, rBladeNum, blade->muzzlePoint, tip);
	}
	WP_SaberLookStart(&look, self, rSaberNum, rBladeNum, qtrue);
	WP_SaberLookNear(&look);
	WP_SaberLook(&look);
	if (look.part < 1.0f && (blow || !hurts)) // (who kicks out of his stance: his blade is stopped, but nobody parries it)
	{
		const int blocked = ps->saberEventFlags & SEF_BLOCKED;
		saberHit_t stop;

		memset(&stop, 0, sizeof stop);
		stop.result = REALTRACE_SABERBLOCKHIT;
		stop.tr.fraction = 0.5f;
		stop.tr.entityNum = look.stopped_by->client->saberStoredIndex;
		VectorCopy(look.place, stop.tr.endpos);
		VectorCopy(blade->muzzlePoint, stop.from);
		VectorCopy(tip, stop.to);
		ps->saberEventFlags &= ~SEF_BLOCKED;
		WP_SaberMeets(self, rSaberNum, rBladeNum, &stop, blow, hurts, look.stopped_by);
		if (ps->saberEventFlags & SEF_BLOCKED && g_saberRealisticCombat.integer < 2)
		{
			safe = look.stopped_by->s.number;
		}
		ps->saberEventFlags |= blocked;
		if (ps->saberLockTime > level.time)
		{
			return;
		}
		hurts = hurts && PM_SaberInFullDamageMove(ps, self->localAnimIndex) ? qtrue : qfalse;
	}
	for (int i = 0; i < look.num_hits; i++)
	{
		if (look.hits[i].part < look.part && look.hits[i].tr.entityNum != safe)
		{
			gclient_t* victim = g_entities[look.hits[i].tr.entityNum].client;

			if (victim) // (the first point of the blade that found him counts, as SP)
			{
				victim->g2LastSurfaceHit = look.hits[i].surface;
				victim->g2LastSurfaceModel = look.hits[i].model;
			}
			WP_SaberMeets(self, rSaberNum, rBladeNum, &look.hits[i], blow, hurts, NULL);
		}
	}
}

static QINLINE qboolean CheckSaberDamage(gentity_t* self, const int rSaberNum, const int rBladeNum, vec3_t saber_start, vec3_t saber_end, const int trMask)
{
	trace_t tr = { 0 };
	vec3_t saber_tr_mins = { 0 }, saber_tr_maxs = { 0 };
	int self_saber_level = 0;
	saberHit_t met;

	// --- NULL SAFETY ---
	// This function assumes self and self->client are valid.
	// Adding these checks prevents crashes without changing gameplay.
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (WP_IsScriptInvisible(self))
	{
		return qfalse; // (hidden by a script: his blade hits nothing)
	}

	if (rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
		&& WP_SaberStuckInBody(&g_entities[self->client->ps.saberEntityNum]))
	{//the thrown saber is stuck in a body: its blade does no damage (Yoda's repeats its hit by itself, WP_SaberBallisticsThink)
		return qfalse;
	}

	if (WP_SaberLooksAsSP(self) && (self->client->ps.torsoAnim == BOTH_A7_HILT || self->client->ps.torsoAnim == BOTH_SLAP_L || self->client->ps.torsoAnim == BOTH_SLAP_R))
	{
		return qfalse; // (as SP: he strikes with the hilt or the hand, the blade does nothing)
	}

	// --- BOUNDS SAFETY ---
	// Prevent invalid saber index access.
	if (rSaberNum < 0 || rSaberNum >= MAX_SABERS ||
		rBladeNum < 0 || rBladeNum >= MAX_BLADES)
	{
		return qfalse;
	}

	// --- READABILITY IMPROVEMENT ---
	// Extracted constants for clarity.
	float saber_box_size = d_saberBoxTraceSize.value;
	const float hilt_radius = self->client->saber[rSaberNum].blade[rBladeNum].radius * 1.2f;
	const qboolean self_is_holding_block_button = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean self_active_blocking = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean self_m_blocking = ((self->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) ? qtrue : qfalse;

	// --- INITIALIZE TRACE STRUCT ---
	// Prevents undefined values in unused fields.
	Com_Memset(&tr, 0, sizeof(tr)); // make startsolid and entityNum well-defined

	// ------------------------------------------------------------
	// SECTION 2 — Saber-off logic, event flag resets, saber level,
	//              and saber trace box sizing
	// ------------------------------------------------------------

	// If sabers are off OR saberEntityNum is zero while not dual-wielding,
	// the original code returns qtrue to avoid interpolation issues.
	// Behaviour preserved exactly.
	if (BG_SabersOff(&self->client->ps) ||
		(!self->client->ps.saberEntityNum &&
			self->client->ps.fd.saber_anim_levelBase != SS_DUAL))
	{
		self->client->ps.saberBlocked = BLOCKED_NONE;
		return qtrue;
	}

	if (WP_SaberWallPushesBack(self, rSaberNum, rBladeNum))
	{
		return qtrue;
	}

	// Player-only logic
	// This clears saber event flags when attacking or when no events should persist.
	if (self->s.number < MAX_CLIENTS)
	{
		if (PM_SaberInAttack(self->client->ps.saberMove))
		{
			// Ensure the player is considered attacking, not blocking.
			self->client->ps.saberEventFlags &= ~SEF_PARRIED;
			self->client->ps.saberEventFlags &= ~SEF_DEFLECTED;
		}

		// Clear all saber event flags.
		self->client->ps.saberEventFlags &= ~SEF_EVENTS;
	}

	if (WP_SaberBlowOver(self))
	{
		return qtrue;
	}

	if (WP_SaberLooksAsSP(self) && level.time - self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime < 100)
	{
		const qboolean blow = WP_SaberIsBlow(self), hurts = WP_SaberHurts(self);

		if (blow || hurts || WP_SaberTouches(self))
		{
			WP_SaberStrike(self, rSaberNum, rBladeNum, blow, hurts);
			return qtrue;
		}
	}

	// Saber attack power level (unchanged behaviour)
	self_saber_level = g_saber_attack_power(self, WP_SaberAttacking(self));

	// ------------------------------------------------------------
	// SABER BLADE BOX SIZE CALCULATION
	// This determines the bounding box used for saber traces.
	// Behaviour preserved exactly; only formatting and clarity improved.
	// ------------------------------------------------------------

	if (WP_SaberLooksAsSP(self))
	{
		const float half = WP_SaberHalfThick(self, rSaberNum, rBladeNum);

		VectorSet(saber_tr_mins, -half, -half, -half);
		VectorSet(saber_tr_maxs, half, half, half);
	}
	else if (self->client->ps.weaponTime <= 0)
	{
		// No active attack → no extended trace box.
		VectorClear(saber_tr_mins);
		VectorClear(saber_tr_maxs);
	}
	else if (self_is_holding_block_button ||
		self_active_blocking ||
		self_m_blocking ||
		PM_SaberInFullDamageMove(&self->client->ps, self->localAnimIndex))
	{
		// Blocking or full-damage moves use a larger trace box.
		saber_box_size += (d_saberBoxTraceSize.value + hilt_radius * 0.5f) * 3.0f;

		VectorSet(saber_tr_mins,
			-saber_box_size,
			-saber_box_size,
			-saber_box_size);

		VectorSet(saber_tr_maxs,
			saber_box_size * 3,
			saber_box_size * 3,
			saber_box_size * 4);
	}
	else
	{
		// Normal attack trace box.
		saber_box_size += self->client->saber[rSaberNum].blade[rBladeNum].radius * 0.5f;

		VectorSet(saber_tr_mins,
			-saber_box_size,
			-saber_box_size,
			-saber_box_size);

		VectorSet(saber_tr_maxs,
			saber_box_size * 3,
			saber_box_size * 3,
			saber_box_size * 3);
	}

	// ------------------------------------------------------------
	// SECTION 3 — Real trace call and early hit/miss handling
	// ------------------------------------------------------------

	// Perform the actual saber trace.
	// NOTE: g_real_trace now correctly takes const vec3_t parameters,
	// so this call is 100% warning‑free.
	const gentity_t* stopped_by = WP_SaberLooksAsSP(self) ? NULL : WP_SaberStoppedBy(self, rSaberNum, rBladeNum, tr.endpos);

	if (stopped_by)
	{
		tr.fraction = 0.5f;
		tr.entityNum = stopped_by->client->saberStoredIndex;
	}
	const int real_trace_result = stopped_by ? REALTRACE_SABERBLOCKHIT : g_real_trace(
		self,
		&tr,
		saber_start,
		saber_tr_mins,
		saber_tr_maxs,
		saber_end,
		self->s.number,
		trMask,
		rSaberNum,
		rBladeNum
	);

	// If we missed entirely or only hit the world, treat it as a non‑blocked swing.
	// (his bounce off a block stays asked for, as in SP: it was forgotten here before he moved, and he swung on)
	if (real_trace_result == REALTRACE_MISS && !WP_SaberSmashes(self)) // (a smash: the floor and world checks below)
	{
		return qtrue;
	}
	if (real_trace_result == REALTRACE_LOST)
	{
		return qtrue;
	}

	// If the trace reached full length without hitting anything solid.
	if (tr.fraction == 1.0f && !tr.startsolid)
	{
		return qfalse;
	}

	met.tr = tr;
	met.result = real_trace_result;
	met.half = (saber_tr_maxs[0] - saber_tr_mins[0]) * 0.5f;
	VectorCopy(saber_start, met.from);
	VectorCopy(saber_end, met.to);
	return WP_SaberMeets(self, rSaberNum, rBladeNum, &met, WP_SaberIsBlow(self), WP_SaberHurts(self), stopped_by);
}

// What a blade does to that which it has met: harm, parries, marks and bounces. SP's strike says what the blade was at before somebody answered it
static qboolean WP_SaberMeets(gentity_t* self, const int rSaberNum, const int rBladeNum, const saberHit_t* met, const qboolean blow,
	const qboolean hurts, const gentity_t* stopped_by)
{
	const int real_trace_result = met->result;
	trace_t tr = met->tr;
	vec3_t dir = { 0 }, saber_start, saber_end;
	int dmg = 0;
	qboolean idle_damage = qfalse;
	qboolean did_hit = qfalse;
	qboolean passthru = qfalse;
	int sabimpactdebounce = 0;
	int sabimpactentity_num = 0;
	qboolean saber_hit_wall = qfalse;
	gentity_t* blocker = NULL;
	int hasBounceFlag = (self->client->saber[rSaberNum].saberFlags & SFL_BOUNCE_ON_WALLS) ? 1 : 0;
	int cvarBounce = (g_SaberBounceOnWalls.integer != 0) ? 1 : 0;
	int inAttackPure = PM_SaberInAttackPure(self->client->ps.saberMove) ? 1 : 0;
	int isJumpMove = (self->client->ps.saberMove == LS_A_JUMP_T__B_ || self->client->ps.saberMove == LS_A_JUMP_PALP_) ? 1 : 0;
	const qboolean isSmashTorso = WP_SaberSmashes(self);
	// (2026-12-27) the start and the end of a special move, in which its blade meets others and walls but hurts nobody, as SP: NPCs, and
	// players where SP's saber rules count. The clip's number stood here for his set of clips: a special hurt from first to last
	const int partialDamage = WP_SaberAsSP(self) && BG_SaberInPartialDamageMove(&self->client->ps, self->localAnimIndex) ? 1 : 0;
	const qboolean saber_in_kill_move = PM_SaberInKillMove(self->client->ps.saberMove);

	VectorCopy(met->from, saber_start);
	VectorCopy(met->to, saber_end);

	// ------------------------------------------------------------
	// INITIAL DAMAGE DETERMINATION
	// Behaviour preserved exactly; only structure and readability improved.
	// ------------------------------------------------------------

	// Case 1: Saber is thrown and has hit something.
	if (self->client->ps.saberInFlight &&
		rSaberNum == 0 &&
		self->client->ps.saberAttackWound < level.time)
	{
		dmg = SABER_NORHITDAMAGE;
	}
	// Case 2: Full damage moves
	else if (blow || hurts || PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		static const int plain[4] = { SABER_MINHITDAMAGE, SABER_NORHITDAMAGE, SABER_SJEHITDAMAGE, SABER_MAXHITDAMAGE };
		const int real = Com_Clampi(0, 3, g_saberRealisticCombat.integer);

		if (!hurts && !PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
		{
			dmg = SABER_NO_DAMAGE;
		}
		else if (saber_in_kill_move)
		{
			dmg = real > 2 ? SABER_KILLDAMAGE : SABER_MAXHITDAMAGE;
		}
		else if (self->client->ps.saberMove == LS_PULL_ATTACK_STAB)
		{
			dmg = SABER_NORHITDAMAGE;
		}
		else
		{
			dmg = g_saberdebug.integer ? SABER_DEBUGTDAMAGE : plain[real];
		}
	}
	// Case 3: Transition damage moves
	else if (PM_SaberInTransitionDamageMove(&self->client->ps))
	{
		dmg = SABER_NONATTACK_DAMAGE;
		idle_damage = qtrue;
	}
	// Case 4: Blocking (no damage)
	else if ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK | 1 << MBF_PERFECTBLOCKING) ||
		self->client->ps.saberManualBlockingTime > level.time) &&
		!PM_SaberInSpecialAttack(self->client->ps.torsoAnim) &&
		!(self->r.svFlags & SVF_BOT))
	{
		dmg = SABER_NO_DAMAGE;
		idle_damage = qtrue;
	}
	// Case 5: Idle damage
	else
	{
		dmg = SABER_NONATTACK_DAMAGE;
		idle_damage = qtrue;
	}

	if (stopped_by)
	{
		dmg = Q_max(dmg, SABER_NONATTACK_DAMAGE);
		idle_damage = blow ? qfalse : qtrue;
	}

	// ------------------------------------------------------------
	// EARLY EXIT IF DAMAGE IS ZERO
	// ------------------------------------------------------------
	if (!dmg)
	{
		// If we hit a client or a saber blade, treat as a hit.
		if (tr.entityNum < MAX_CLIENTS ||
			(g_entities[tr.entityNum].inuse &&
				(g_entities[tr.entityNum].r.contents & CONTENTS_LIGHTSABER)))
		{
			return qtrue;
		}

		return qfalse;
	}

	// SP WP_SaberDamageForTrace: a thrown saber hitting one of SP's bosses, or its saber, is knocked away (parity batch 8)
	if (self->client->ps.saberInFlight && rSaberNum == 0 && self->client->ps.saberEntityNum > 0
		&& self->client->ps.saberEntityNum < ENTITYNUM_WORLD && tr.entityNum < ENTITYNUM_WORLD)
	{
		const gentity_t* hit = &g_entities[tr.entityNum];
		const gentity_t* boss = hit->client ? hit
			: hit->r.contents & CONTENTS_LIGHTSABER && hit->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[hit->r.ownerNum] : NULL;
		if (boss && boss != self && WP_SPThrownSaberKnockawayTarget(boss))
		{
			WP_SPThrownSaberKnockaway(&g_entities[self->client->ps.saberEntityNum], self, boss, tr.endpos, tr.plane.normal);
			return qfalse;
		}
	}

	// SP's damage rules on MP's scale (G_SPSpecialAttackDamage above): a stab-down kills, a special attack that isn't a
	// kill move does SP's per-style, peak-timed damage (realistic 0-2; kicks, the pull stab and debug damage untouched)
	if (dmg > SABER_NONATTACK_DAMAGE && g_saberRealisticCombat.integer <= 2 && !g_saberdebug.integer
		&& PM_SaberInFullDamageMove(&self->client->ps, self->localAnimIndex)
		&& !PM_KickMove(self->client->ps.saberMove) && self->client->ps.saberMove != LS_PULL_ATTACK_STAB)
	{
		const gentity_t* victim = tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : NULL;
		if (G_SPStabDownAnim(self->client->ps.torsoAnim))
		{
			if (victim && victim->client && victim->health > 0)
			{
				const int kill_dmg = victim->health + victim->client->ps.stats[STAT_ARMOR];
				dmg = kill_dmg > SABER_MAXHITDAMAGE ? kill_dmg : SABER_MAXHITDAMAGE;
			}
		}
		else if (!saber_in_kill_move && PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
		{
			dmg = G_SPSpecialAttackDamage(self, qfalse);
		}
	}

	// ------------------------------------------------------------
	// SECTION 4 — Damage scaling, limb penalties, class bonuses,
	//              direction vector, and wall-hit detection
	// ------------------------------------------------------------

	const int plain = dmg;

	// If this is a real damaging hit (not idle damage), apply global and saber-specific scaling.
	if (dmg > SABER_NONATTACK_DAMAGE)
	{
		// Global damage scale
		dmg = (int)(dmg * g_saberDamageScale.value);

		// Saber-specific damage scale (primary blade)
		if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].damageScale != 1.0f)
		{
			dmg = (int)ceilf(dmg * self->client->saber[rSaberNum].damageScale);
		}
		// Saber-specific damage scale (secondary blade)
		else if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].damageScale2 != 1.0f)
		{
			dmg = (int)ceilf(dmg * self->client->saber[rSaberNum].damageScale2);
		}

		// Broken limb penalty
		if ((self->client->ps.brokenLimbs & (1 << BROKENLIMB_RARM)) ||
			(self->client->ps.brokenLimbs & (1 << BROKENLIMB_LARM)))
		{
			dmg = (int)(dmg * 0.3f);

			// Ensure minimum damage stays above idle threshold
			if (dmg <= SABER_NONATTACK_DAMAGE)
			{
				dmg = SABER_NONATTACK_DAMAGE + 1;
			}
		}
	}

	// Jedi Master bonus (double damage)
	if (dmg > SABER_NONATTACK_DAMAGE && self->client->ps.isJediMaster)
	{
		dmg *= 2;
	}

	// Siege class bonus (double damage)
	if (dmg > SABER_NONATTACK_DAMAGE &&
		level.gametype == GT_SIEGE &&
		self->client->siegeClass != -1 &&
		(bgSiegeClasses[self->client->siegeClass].classflags & (1 << CFL_MORESABERDMG)))
	{
		dmg *= 2;
	}

	// The blade of a cutscene's actor who is not striking touches another one and nothing happens, as SP (WP_SaberDamageTrace:
	// contact counts only in WEAPON_FIRING). Two actors who hold their blades crossed were thrown out of the script's
	// animation into a broken parry, with a clash flare over the whole picture (2026-12-22). The same for the blade of a
	// player whom the scene keeps out of the picture: he stands where an actor stands, and touches him a moment before the
	// camera is on. Sparks, sound and flare, but still no parry, when the script asks for them (SP G_InCinematicSaberAnim:
	// SET_SABERCOLLISIONS, BOTH_CIN_16 / 17)
	const gentity_t* touched = tr.entityNum >= 0 && tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : NULL;
	if (touched && !touched->client && touched->r.contents & CONTENTS_LIGHTSABER && touched->r.ownerNum >= 0
		&& touched->r.ownerNum < ENTITYNUM_WORLD)
	{
		touched = &g_entities[touched->r.ownerNum]; // (the blade's own entity)
	}
	// An actor who is struck does not parry either (SP: G_NPCCinematicNoBlock in the parries), but the blow sparks.
	const qboolean scene_touch = idle_damage && (in_camera || G_NPCCinematicNoBlock(self))
		|| G_NPCCinematicNoBlock(touched) ? qtrue : qfalse;
	const qboolean scene_wanted = scene_touch && G_InCinematicSaberAnim(self) ? qtrue : qfalse;
	const qboolean scene_sparks = scene_wanted || !idle_damage ? qtrue : qfalse;

	// ------------------------------------------------------------
	// Direction vector for knockback and damage application
	// ------------------------------------------------------------
	VectorSubtract(saber_end, saber_start, dir);
	VectorNormalize(dir);

	// ------------------------------------------------------------
	// Wall hit detection
	// ------------------------------------------------------------

	gentity_t* hitEnt = &g_entities[tr.entityNum];

	if (real_trace_result == REALTRACE_HIT_WORLD ||
		tr.entityNum == ENTITYNUM_WORLD ||
		tr.entityNum < 0 ||
		tr.entityNum >= MAX_GENTITIES ||
		tr.startsolid != 0 || //this still crashes the game when i smashdown on breakable objects.
		(tr.entityNum >= 0 && tr.entityNum < MAX_GENTITIES &&
			g_entities[tr.entityNum].s.eType == ET_TERRAIN))
	{
		// world/wall hit
		self->client->ps.saberEventFlags |= SEF_HITWALL;
		saber_hit_wall = qtrue;
	}
	else
	{
		if (hitEnt->takedamage ||
			hitEnt->s.eType == ET_MOVER ||
			hitEnt->s.modelindex ||
			hitEnt->s.eType == ET_ITEM ||
			hitEnt->s.eType == ET_GENERAL)
		{
			// breakable / interactive object
			self->client->ps.saberEventFlags |= SEF_HITOBJECT;
			saber_hit_wall = qfalse;
		}
		else
		{
			// fallback to wall behavior
			self->client->ps.saberEventFlags |= SEF_HITWALL;
			saber_hit_wall = qtrue;
		}
	}
	if (saber_hit_wall)
	{
		WP_SaberWallHeard(self);
	}

	// A thing of the physics world (g_thingPhysics 2; the team 2026-12-13: "physics objects also lack saber interaction"):
	// a blade that strikes knocks what it reaches into the way the blade goes - one of the map's own crates becomes a
	// thing first. Not an idle blade that touches it. (By the blade's line: this trace starts in solid at a crate he
	// stands at.) Not a thrown saber (Jace 2026-12-18: it bounces off a crate, sticks in it or breaks it as before the
	// physics)
	if (dmg > SABER_NONATTACK_DAMAGE && !self->client->ps.saberInFlight && !WP_SaberLooksAsSP(self)) // (SP's strike has done it)
	{
		WP_SaberKnockThings(self, rSaberNum, rBladeNum, saber_start, saber_end);
	}

	// ------------------------------------------------------------
	// CASE 1 — Hit a damageable entity (player or NPC)
	// ------------------------------------------------------------
	if (hitEnt->takedamage &&
		(hitEnt->health > 0 || !(hitEnt->s.eFlags & EF_DISINTEGRATION)) &&
		tr.entityNum != self->s.number &&
		hitEnt->inuse)
	{
		blocker = hitEnt;

		// Duel protection: cannot hit someone not in your duel
		if (hitEnt->client &&
			hitEnt->client->ps.duelInProgress &&
			hitEnt->client->ps.duelIndex != self->s.number)
		{
			return qfalse;
		}

		if (self->client->ps.duelInProgress &&
			self->client->ps.duelIndex != hitEnt->s.number)
		{
			return qfalse;
		}

		// Check if the defender must block this attack
		if (wp_saber_must_block(blocker, self, qfalse, tr.endpos, rSaberNum, rBladeNum) > 0)
		{
			// Debug print (unchanged behaviour)
			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_CYAN "Players Blocking starts here 1\n");
			}

			// Defender blocks → attacker is parried
			did_hit = qfalse;

			if (!scene_touch)
			{
				if (!self->client->ps.saberInFlight)
				{
					WP_SaberParryPlace(self, rSaberNum, rBladeNum, blocker, tr.endpos);
				}
				// Blocker performs parry behaviour
				sab_beh_block_vs_attack(blocker, self, rSaberNum, rBladeNum, tr.endpos);

				// Attacker bounces off the block
				sab_beh_attack_vs_block(self, blocker, rSaberNum, rBladeNum, tr.endpos);
			}
			else if (!scene_sparks)
			{
				blocker = NULL;
			}
		}
		else
		{
			// Defender did NOT block → this is a real hit
			did_hit = qtrue;
			blocker = NULL;
		}
	}

	// ------------------------------------------------------------
	// CASE 2 — Hit a lightsaber blade (saber-on-saber collision)
	// ------------------------------------------------------------
	else if ((hitEnt->r.contents & CONTENTS_LIGHTSABER) &&
		hitEnt->r.contents != -1 &&
		hitEnt->inuse)
	{
		blocker = &g_entities[hitEnt->r.ownerNum];

		// Invalid saber owner → ignore
		if (!blocker->inuse || !blocker->client)
		{
			return qfalse;
		}

		// Duel protection
		if (blocker->client->ps.duelInProgress &&
			blocker->client->ps.duelIndex != self->s.number)
		{
			return qfalse;
		}

		if (self->client->ps.duelInProgress &&
			self->client->ps.duelIndex != blocker->s.number)
		{
			return qfalse;
		}

		// Saber is thrown and we hit it → deactivate it
		if (blocker->client->ps.saberInFlight &&
			!wp_using_dual_saber_as_primary(&blocker->client->ps))
		{
			WP_saberCheckKnockdown_Smashed(hitEnt, blocker, self, dmg);
			blocker = NULL;
		}
		else if (real_trace_result == REALTRACE_SABERBLOCKHIT || real_trace_result == REALTRACE_HIT)
		{
			if (stopped_by && (idle_damage || !WP_SaberParries(blocker)))
			{
				sab_beh_blade_touched(blocker, self, tr.endpos);
			}
			// Fake saber hit used for bounding-box saber blocking
			// (the script's sparks come whenever the blades cross, as SP: "cinematic saber anims always intersect")
			else if (scene_wanted || stopped_by || wp_saber_must_block(blocker, self, qfalse, tr.endpos, -1, -1) > 0)
			{
				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "REALTRACE Blocking starts here 1\n");
				}

				did_hit = qfalse;

				if (!scene_touch)
				{
					if (!self->client->ps.saberInFlight && !stopped_by)
					{
						WP_SaberParryPlace(self, rSaberNum, rBladeNum, blocker, tr.endpos);
					}
					// Blocker parries
					sab_beh_block_vs_attack(blocker, self, rSaberNum, rBladeNum, tr.endpos);

					// Attacker bounces
					sab_beh_attack_vs_block(self, blocker, rSaberNum, rBladeNum, tr.endpos);
				}
				else if (!scene_sparks)
				{
					blocker = NULL;
				}
			}
			else
			{
				did_hit = qtrue;
				blocker = NULL;
			}
		}
	}

	// ------------------------------------------------------------
	// CASE 3 — Hit the world (wall, terrain)
	// ------------------------------------------------------------
	else if (real_trace_result == REALTRACE_HIT_WORLD)
	{
		did_hit = qtrue;
		blocker = NULL;
	}

	// ------------------------------------------------------------
	// CASE 4 — Missed entirely
	// ------------------------------------------------------------
	else if (real_trace_result == REALTRACE_MISS)
	{
		did_hit = qfalse;
		blocker = NULL;
	}

	// ------------------------------------------------------------
	// SABER IMPACT DEBOUNCE LOGIC
	// Prevents repeated hits on the same entity too quickly.
	// ------------------------------------------------------------

	if (blocker && !idle_damage)
	{
		saber_stopped[self->s.number] = level.time;
	}
	sabimpactdebounce = idle_damage ?
		g_saberDmgDelay_Idle.integer :
		WP_SaberLooksAsSP(self) && (blocker || hitEnt->takedamage) ? 0 :
		g_saberDmgDelay_Wound.integer;

	sabimpactentity_num = blocker ?
		blocker->client->ps.saberEntityNum :
		tr.entityNum;

	// If we recently hit this same entity/blade, skip
	if (self->client->sabimpact[rSaberNum][rBladeNum].entityNum == sabimpactentity_num &&
		level.time - self->client->sabimpact[rSaberNum][rBladeNum].Debounce < sabimpactdebounce)
	{
		// If last impact was saber-on-saber
		if (self->client->sabimpact[rSaberNum][rBladeNum].bladeNum != -1 ||
			self->client->sabimpact[rSaberNum][rBladeNum].saberNum != -1)
		{
			if (blocker &&
				self->client->sabimpact[rSaberNum][rBladeNum].bladeNum == self->client->lastBladeCollided &&
				self->client->sabimpact[rSaberNum][rBladeNum].saberNum == self->client->lastSaberCollided)
			{
				return qtrue;
			}
		}
		else
		{
			// Last impact was this saber
			return qtrue;
		}
	}

	// ------------------------------------------------------------
	// SABER CLASH EFFECT SETUP
	// ------------------------------------------------------------
	if (blocker)
	{
		saberDoClashEffect = qtrue;
		VectorCopy(tr.endpos, saberClashPos);
		VectorCopy(tr.plane.normal, saberClashNorm);
		saberClashBlocker = blocker->s.number;
		// MD SP plays the good-parry effect when the blocker's block points (mode 1) or force power (mode 2)
		// are above half; the cgame takes mode 2's, the mode MP always plays in
		saberClashEventParm = SABERBLOCK_EVPARM_BLOCK | SABERBLOCK_EVPARM_HAS_BLOCKER;
		if (blocker->client->ps.fd.blockPoints > BLOCKPOINTS_HALF)
		{
			saberClashEventParm |= SABERBLOCK_EVPARM_GOODPARRY_BP;
		}
		if (blocker->client->ps.fd.forcePower > BLOCKPOINTS_HALF)
		{
			saberClashEventParm |= SABERBLOCK_EVPARM_GOODPARRY_FP;
		}

		// Only lock view if one player is in an attack move
		if (!idle_damage || PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
		{
			saberClashOther = blocker->s.number;
		}
		else
		{
			saberClashOther = -1;
		}
	}
	// ------------------------------------------------------------
	// SECTION 6 — Damage application, beskar, knockback, bounce logic
	// ------------------------------------------------------------

	if (did_hit && partialDamage && (hitEnt->client || hitEnt->takedamage)
		&& !(self->client->ps.fd.forcePowersActive & 1 << FP_SPEED))
	{
		return qfalse;
	}
	if (did_hit &&
		(!OnSameTeam(self, hitEnt) || g_friendlySaber.integer))
	{
		int dflags = 0;
		gentity_t* victim = hitEnt;

		// --------------------------------------------------------
		// SINGLE-HIT ENFORCEMENT
		// --------------------------------------------------------
		// Checked first (bug fix 2026-11-10, as SP): the dodge, beskar bounce, hit-confirm and interrupt rules below must
		// happen once per victim per swing. They ran before this check, i.e. on every frame of contact.
		// not the monster that holds him (as SP): his hang attack never starts a new swing, so after the first touch
		// every later slash from its hand skipped it
		if (WP_SwingAlreadyHit(self, victim) && !WP_HeldByVictim(self, victim))
		{
			if (!PM_SaberInKata(self->client->ps.saberMove) &&
				!PM_SaberInKillMove(self->client->ps.saberMove) &&
				self->client->ps.saberLockTime < level.time)
			{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
				// Already hit this player with this saber swing → skip
				if (g_HitTracking.integer && (victim->r.svFlags & SVF_BOT || victim->NPC))
				{
					Com_Printf(S_COLOR_RED "Single-hit enforcement: skip if already damaged this swing\n");
				}
				DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
				return qtrue;
			}
		}

		// Random index for beskar impact sound
		const int index = Q_irand(1, 3);

		dmg = WP_SaberHarm(self, rSaberNum, rBladeNum, victim, plain, dmg, &dflags);

		// --------------------------------------------------------
		// SABER DODGE CHECK
		// --------------------------------------------------------
		if (dmg <= SABER_NONATTACK_DAMAGE ||
			G_DoSaberDodge(victim, self, tr.endpos, -1, &dmg, MOD_SABER))
		{
			self->client->ps.saberIdleWound = level.time + 350;

			// Add saber impact debounce
			DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
			return qtrue;
		}

		// --------------------------------------------------------
		// BESKAR ARMOUR HANDLING
		// --------------------------------------------------------
		if ((victim->flags & FL_SABERDAMAGE_RESIST) && !Q_irand(0, 1))
		{
			dflags |= DAMAGE_NO_DAMAGE;

			G_Beskar_Attack_Bounce(self, victim);
			G_Sound(victim, CHAN_BODY, G_SoundIndex(va("sound/weapons/impacts/beskar_impact%d.mp3", index)));
		}

		// Perfect parry (SJE SP item 287, MP port 2026-11-09; DH: a perfect parry costs block points, never shield). The
		// perfect block code (sab_beh_attack_vs_block / sab_beh_block_vs_attack, w_saberblocking.c) takes the attacker's
		// block points, gives the riposte window (g_saberPerfectParry) and clears the damage of the parried hit. A second
		// perfect parry here zeroed every hit while the ATTACKER's own perfect-block timing flag was up, took 10 shield
		// (STAT_ARMOR) from him and stunned him 350 ms: removed. The defender's flag is only read now, so a hit on a
		// perfect-blocking defender doesn't count for the hit-confirm.
		const qboolean perfectParry = victim->client &&
			(victim->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0 ? qtrue : qfalse;
		// Hit-confirm chain boost (g_saberHitConfirm, default 0 since 2026-11-09): landing a hit speeds up the next
		// chain swing
		if (g_saberHitConfirm.integer && !perfectParry && !(dflags & DAMAGE_NO_DAMAGE) && victim->client)
		{
			// reduce weaponTime to let the next swing chain faster
			self->client->ps.weaponTime = (int)(self->client->ps.weaponTime * 0.5f);
			if (self->client->ps.weaponTime < 50)
				self->client->ps.weaponTime = 50;
		}

		// Startup wind-up interrupt (g_saberHitConfirm, default 0 since 2026-11-09): a hit on a victim who is starting
		// an attack bypasses armor and cancels his swing
		if (g_saberHitConfirm.integer &&
			victim->client &&
			!perfectParry &&
			PM_SaberInAttack(victim->client->ps.saberMove) &&
			victim->client->ps.weaponstate == WEAPON_FIRING)
		{
			dflags |= DAMAGE_NO_ARMOR;
			victim->client->ps.saberAttackChainCount = 0;
			victim->client->ps.saberMove = LS_READY;
			victim->client->ps.weaponstate = WEAPON_IDLE;
		}

		// --------------------------------------------------------
		// DISMEMBERMENT FLAGS
		// --------------------------------------------------------
		// a blunt weapon (saber file "noDismemberment") cuts a dead NPC no further. The test was the wrong way round: only
		// those weapons did, and no normal blade could, as it can in SP (2026-12-23)
		if (!WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].saberFlags2 & SFL2_NO_DISMEMBERMENT)
		{
			dflags |= DAMAGE_NO_DISMEMBER;
		}

		if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum) &&
			self->client->saber[rSaberNum].saberFlags2 & SFL2_NO_DISMEMBERMENT2)
		{
			dflags |= DAMAGE_NO_DISMEMBER;
		}

		// --------------------------------------------------------
		// KNOCKBACK FLAGS
		// --------------------------------------------------------
		if (WP_SaberBladeUseSecondBladeStyle(&self->client->saber[rSaberNum], rBladeNum))
		{
			if (self->client->saber[rSaberNum].knockbackScale2 > 0.0f)
			{
				dflags |= rSaberNum < 1 ? DAMAGE_SABER_KNOCKBACK1_B2 : DAMAGE_SABER_KNOCKBACK2_B2;
			}
		}
		else if (self->client->saber[rSaberNum].knockbackScale > 0.0f)
		{
			dflags |= rSaberNum < 1 ? DAMAGE_SABER_KNOCKBACK1 : DAMAGE_SABER_KNOCKBACK2;
		}

		// --------------------------------------------------------
		// WALL DAMAGE SCALING (unchanged)
		// --------------------------------------------------------
		if (!victim->client && !bg_spSaber) // (SP has no scale for them)
		{
			float damage = dmg * g_saberWallDamageScale.value;
			dmg = (int)damage;
		}

		// --------------------------------------------------------
		// CAMERA SHAKE + SABER BOUNCE (heavy hits only)
		// --------------------------------------------------------
		if (dmg >= SABER_TRANSITION_DAMAGE)
		{
			if (!(self->r.svFlags & SVF_BOT) && victim->health >= 1)
			{
				CGCam_BlockShakeMP(self->s.origin, self, 0.25f, 100);
				G_SaberBounce(self, victim);
			}
		}

		// --------------------------------------------------------
		// Tracking damage to player
		// --------------------------------------------------------

		if (!PM_SaberInKata(self->client->ps.saberMove) &&
			!PM_SaberInKillMove(self->client->ps.saberMove) &&
			self->client->ps.saberLockTime < level.time)
		{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
			if (g_HitTracking.integer && (victim->r.svFlags & SVF_BOT || victim->NPC))
			{
				Com_Printf(S_COLOR_RED "Tracking damage to player %d\n", victim->s.number);
			}
			WP_SwingAddHit(self, victim);
		}

		// --------------------------------------------------------
		// APPLY DAMAGE
		// --------------------------------------------------------
		const qboolean vic_was_alive = victim->health > 0 ? qtrue : qfalse;
		const int vic_health_before = victim->health;
		// Only a wall or the floor: no person, no blade and nothing that can break (asked before the damage, a breakable
		// can be gone after it). saber_hit_wall alone is also set when the trace starts inside a person or a breakable.
		const qboolean only_wall = saber_hit_wall && !victim->client && !victim->takedamage
			&& !(victim->r.contents & CONTENTS_LIGHTSABER) ? qtrue : qfalse;
		if (vic_was_alive && rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
			&& WP_SaberBodyCanStick(self, victim))
		{// the thrown saber sticks in the body if this hit kills: a normal death, no saber cut or ragdoll (DH 2026-11-01)
			WP_SaberBodyNoCutThisHit(victim);
		}
		{
			// the blade and its swing, so a killing hit can cut the body where the blade touched (g_combat.c G_SaberSlice)
			const bladeInfo_t* blade = &self->client->saber[rSaberNum].blade[rBladeNum];
			const float len = blade->lengthMax > 0.0f ? blade->lengthMax : 40.0f;
			vec3_t tip = { 0 }, tip_old = { 0 }, swing = { 0 };
			VectorMA(blade->muzzlePoint, len, blade->muzzleDir, tip);
			VectorMA(blade->muzzlePointOld, len, blade->muzzleDirOld, tip_old);
			VectorSubtract(tip, tip_old, swing);
			if (VectorLengthSquared(swing) < 1.0f && self->client->olderIsValid)
			{
				VectorSubtract(self->client->lastSaberBase_Always, self->client->olderSaberBase, swing);
			}
			G_SaberSliceSetHit(victim, tr.endpos, swing, dir, met->half);
		}
		// SP WP_SaberDamageTrace (no cap when victim->activator == ent): the wampa NPC that holds him takes his blade's
		// damage uncapped - the first slash from its hand kills it (1731 measured in SP on its 450 health) and takes
		// its right arm off (G_Damage, AI_Wampa.c G_WampaHeldDeath). MP capped it at 50: it only let go (2026-12-16)
		if (WP_HeldByVictim(self, victim) && victim->s.number >= MAX_CLIENTS && victim->client
			&& victim->client->NPC_class == CLASS_WAMPA && !(dflags & DAMAGE_NO_DAMAGE))
		{
			dmg = 1731;
		}
		const int cuts = self->client->ps.saberInFlight && rSaberNum == 0 && !(dflags & DAMAGE_NO_DAMAGE)
			&& self->client->ps.saberAttackWound < level.time ? WP_ThrownSaberCuts(self, victim) : 0; // (missions)
		if (cuts)
		{
			dmg = SABER_THROWN_CUT_DAMAGE(self);
			WP_ThrownSaberCutBody(self, victim, dir, tr.endpos, cuts, dflags);
		}
		else
		{
			G_Damage(victim, self, self, dir, tr.endpos, dmg, dflags, MOD_SABER);
		}

		if (vic_was_alive && rSaberNum == 0 && self->client->ps.saberInFlight && self->client->ps.saberEntityNum
			&& (victim->health <= 0 || (victim->health < vic_health_before && WP_SaberThrowerIsYoda(self))))
		{// the thrown saber killed (or Yoda's throw did damage): it sticks in the body
			WP_SaberTryStickInBodyDmg(self, victim, dmg);
		}

		// Saber-specific hit behaviour. Not for a wall or the floor: as in SP they only get the marks, sparks and the wall
		// sound (cgame, CG_SaberWallSound), no flash and no bang (2026-12-27).
		// Nor where the held spin with four sabers brushes something that can break (2026-12-26: ten times a second)
		if (isSmashTorso == qfalse && !only_wall && !(saber_hit_wall && MD_FourArmSpinAnim(self->client->ps.torsoAnim)))  // suppress normal hit FX during smashdown floor impact
		{
			wp_saber_specific_do_hit(self, rSaberNum, rBladeNum, victim, tr.endpos, tr.plane.normal, dir, dmg);
		}

		// If the victim died, prevent saber bounce passthrough (the world always has 0 health: no blade ever bounced off a wall)
		if (victim->health <= 0 && !isSmashTorso && !only_wall)
		{
			passthru = qtrue;
		}

		// --------------------------------------------------------
		// EVENT FLAGS FOR JEDI AI
		// --------------------------------------------------------
		if (victim->client)
		{
			if (self->enemy && self->enemy == victim)
			{
				self->client->ps.saberEventFlags |= SEF_HITENEMY;
			}
			else
			{
				self->client->ps.saberEventFlags |= SEF_HITOBJECT;
			}
		}
	}

	// ------------------------------------------------------------
	// SABER-IN-FLIGHT SPECIAL CASE
	// ------------------------------------------------------------
	if (self->client->ps.saberInFlight &&
		!wp_using_dual_saber_as_primary(&self->client->ps))
	{
		WP_saberCheckKnockdown_Smashed(&g_entities[self->client->ps.saberEntityNum], self, blocker, dmg);
	}
	else
	{
		// --------------------------------------------------------
		// SABER LOCK CHANCE
		// --------------------------------------------------------
		if (blocker && blocker->inuse && blocker->client)
		{
			if (dmg > SABER_NONATTACK_DAMAGE ||
				PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
			{
				if (WP_SaberLockChance(qfalse)) // 2026-11-10: g_saberLockRandomNess (w_saberblocking.c), with g_saberLockFactor
				{
					if (WP_SabersCheckLock(self, blocker))
					{
						self->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
						self->client->ps.saberBlocked = BLOCKED_NONE;
						blocker->client->ps.saberBlocked = BLOCKED_NONE;

						DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
						return qtrue;
					}
				}
			}
		}

		// --------------------------------------------------------
		// SABER BOUNCE LOGIC
		// --------------------------------------------------------
		if (!passthru)
		{
			if (saber_hit_wall)
			{
				// Bounce on wall if allowed - a floor does not bounce (as SP: a swing into the floor goes on as when the
				// bounce is off)
				if (!hitEnt->client && !hitEnt->takedamage && (hasBounceFlag || cvarBounce == 1) &&
					(inAttackPure || isJumpMove) &&
					(tr.startsolid || tr.plane.normal[2] < MIN_WALK_NORMAL))
				{
					WP_SaberBounceOnWallSound(self, rSaberNum, rBladeNum);
					if (self->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE) // (once for each bounce)
					{
						WP_SaberWallEffect(self, rSaberNum, rBladeNum, &tr, dir, SABERHIT_EVPARM_WALL_BOUNCE);
					}
					self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
					self->client->ps.saberBounceMove =
						LS_D1_BR + (saberMoveData[self->client->ps.saberMove].startQuad - Q_BR);
				}
				else if ((isSmashTorso == qtrue) && (partialDamage == qfalse))
				{
					if (self->client->ps.saberSmashTriggered == qfalse)
					{
						G_PlayerSaberSmash(self);
						self->client->ps.saberSmashTriggered = qtrue;
					}
				}
			}
			else
			{
				// Normal bounce (not idle)
				if (!idle_damage && !WP_SaberLooksAsSP(self) && // if this is idle damage, don't bounce (SP's rules: sab_beh_attack_vs_block)
					(!PM_SaberInNonIdleDamageMove(&self->client->ps, self->localAnimIndex))) // if this is a full damage move, don't bounce
				{
					if (!(self->client->ps.saberLockTime >= level.time || // if this is a saber lock, don't bounce
						(blocker && blocker->inuse && blocker->client && !PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) && // if the defender is not in a non-idle damage move, don't bounce
							blocker->client->ps.saberBlocked == BLOCKED_NONE))) // if the defender is not blocking, don't bounce
					{
						self->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE; // bounce off the defender
					}
				}
			}
		}
	}

	// ------------------------------------------------------------
	// DEFENDER ANIMATIONS
	// ------------------------------------------------------------
	if (blocker && blocker->inuse && blocker->client)
	{
		// If the defender was in a damaging move, not in a saberlock,
		// and the attacker reacted (or was in an attack move),
		// then the defender should also bounce.
		if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) &&
			blocker->client->ps.saberLockTime < level.time &&
			(self->client->ps.saberBlocked != BLOCKED_NONE || !idle_damage))
		{
			blocker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
		}
	}

	// ------------------------------------------------------------
	// FINAL: Add saber impact debounce and return
	// ------------------------------------------------------------
	DebounceSaberImpact(self, blocker, rSaberNum, rBladeNum, sabimpactentity_num);
	return qtrue;
}
evasionType_t jedi_saber_block_go(gentity_t* self, usercmd_t* cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t* incoming,
	float dist);
void NPC_SetLookTarget(const gentity_t* self, int entNum, int clear_time);
int BlockedforQuad(int quad);
int InvertQuad(int quad);

extern void SetNPCGlobals(gentity_t* ent);
extern void SaveNPCGlobals(void);
extern void RestoreNPCGlobals(void);

// as SP (NPC.c G_JediInNormalAI): the behavior states the Jedi AI fights in
static qboolean wp_npc_in_normal_ai(const gentity_t* ent)
{
	bState_t b_state;

	if (!ent->NPC)
	{
		return qfalse;
	}
	b_state = ent->NPC->tempBehavior != BS_DEFAULT ? ent->NPC->tempBehavior
		: ent->NPC->behaviorState == BS_DEFAULT ? ent->NPC->defaultBehavior : ent->NPC->behaviorState;

	switch (b_state)
	{
	case BS_STAND_GUARD:
	case BS_PATROL:
	case BS_STAND_AND_SHOOT:
	case BS_HUNT_AND_KILL:
	case BS_INVESTIGATE:
	case BS_DEFAULT:
	case BS_FOLLOW_LEADER:
	case BS_FOLLOW_OVERRIDE:
		return qtrue;
	default:
		return qfalse;
	}
}

// as SP (g_active.c, g_cinematicblocking 1): an NPC doesn't autoblock while a camera cutscene
// runs or while it is in BS_CINEMATIC (MP has no SET_AUTOBLOCKING_OFF script flag)
qboolean G_NPCCinematicNoBlock(const gentity_t* ent)
{
	if (!ent || !ent->client || !ent->NPC || ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
	{
		return qfalse;
	}
	return in_camera || ent->NPC->behaviorState == BS_CINEMATIC ? qtrue : qfalse;
}

// a saber flying at him, as SP ("lightsaber": its owner's, in flight, on, the owner alive unless realistic combat 2+)
static qboolean wp_npc_thrown_saber(const gentity_t* ent, const gentity_t* owner)
{
	return !ent->client && !(ent->s.eFlags & EF_NODRAW) && owner && owner->inuse && owner->client
		&& owner->client->ps.saberEntityNum == ent->s.number && owner->client->ps.saberInFlight
		&& !BG_SabersOff(&owner->client->ps) && (owner->health > 0 || g_saberRealisticCombat.integer >= 2)
		? qtrue : qfalse;
}

// SP: "!ent->owner || !OnSameTeam(self, ent->owner)" - NPC teams are playerTeam (MP's OnSameTeam knows no NPC teams)
static qboolean wp_npc_not_ally(const gentity_t* self, const gentity_t* owner)
{
	return !owner || !owner->client || owner->client->playerTeam != self->client->playerTeam ? qtrue : qfalse;
}

// the same for a player: his team in a team game, an NPC of his side
static qboolean wp_missile_from_friend(const gentity_t* self, const gentity_t* missile)
{
	const gentity_t* owner = missile->r.ownerNum >= 0 && missile->r.ownerNum < ENTITYNUM_WORLD
		? &g_entities[missile->r.ownerNum] : NULL;
	return owner && (owner->s.eType == ET_NPC ? !wp_npc_not_ally(self, owner) : OnSameTeam(self, owner)) ? qtrue : qfalse;
}

static void wp_saber_start_missile_block_check_npc(gentity_t* self)
{
	gentity_t* incoming = NULL;
	static int entity_list[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 };
	const float radius = 256;
	vec3_t forward = { 0 }, fwdangles = { 0 };
	trace_t trace = { 0 };
	vec3_t trace_to = { 0 }, ent_dir = { 0 };
	qboolean dodge_only_sabers = qfalse;
	const int npc_class = self->client->NPC_class;
	const qboolean boba_like = npc_class == CLASS_BOBAFETT || npc_class == CLASS_MANDALORIAN || npc_class == CLASS_JANGO
		|| npc_class == CLASS_JANGODUAL ? qtrue : qfalse;
	float closest_dist;
	int num_listed_entities, i, e;

	if (self->NPC->scriptFlags & SCF_IGNORE_ALERTS)
	{
		//don't react to things flying at me...
		return;
	}
	if (self->health <= 0)
	{
		//dead don't try to block (NOTE: actual deflection happens in missile code)
		return;
	}
	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block when knocked down
		return;
	}
	if (PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) || PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		//can't block while in break anim
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		return;
	}

	if (npc_class == CLASS_ROCKETTROOPER)
	{
		if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//must be in air
			return;
		}
		if (Q_irand(0, Q_max(0, 4 - g_npcspskill.integer * 2)))
		{
			//easier level guys do this less
			return;
		}
		if (Q_irand(0, 3))
		{
			//base level: 25% chance of looking for something to dodge
			if (Q_irand(0, 1))
			{
				//dodge sabers twice as frequently as other projectiles
				dodge_only_sabers = qtrue;
			}
			else
			{
				return;
			}
		}
	}

	if (boba_like)
	{
		//Boba doesn't dodge quite as much
		if (Q_irand(0, Q_max(0, 2 - g_npcspskill.integer)))
		{
			//easier level guys do this less
			return;
		}
	}

	if (!boba_like
		&& (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
		&& (npc_class != CLASS_ROCKETTROOPER || self->NPC->rank < RANK_LT))
	{
		// (SP's lean + force speed exception here is the player's)
		if (self->client->ps.weapon != WP_SABER
			|| self->client->ps.saberInFlight
			|| self->client->saber[0].saberFlags & SFL_NOT_ACTIVE_BLOCKING)
		{
			return;
		}
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
		{
			//you have not the SKILLZ
			return;
		}
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
		{
			//can't block while already blocking
			return;
		}
		if (self->client->ps.fd.forcePowersActive & (1 << FP_LIGHTNING | 1 << FP_LIGHTNING_STRIKE | 1 << FP_DRAIN
			| 1 << FP_PUSH | 1 << FP_GRIP | 1 << FP_GRASP))
		{
			//can't block while zapping, draining, shoving or gripping
			return;
		}
	}

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, forward, NULL, NULL);

	for (i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}

	num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	closest_dist = radius;

	for (e = 0; e < num_listed_entities; e++)
	{
		gentity_t* ent = &g_entities[entity_list[e]];
		gentity_t* owner;
		vec3_t dir = { 0 }, missile_dir = { 0 };
		float dist;

		if (ent == self || !ent->inuse || ent->r.ownerNum == self->s.number)
		{
			continue;
		}
		owner = ent->r.ownerNum >= 0 && ent->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[ent->r.ownerNum] : NULL;

		if (dodge_only_sabers && !wp_npc_thrown_saber(ent, owner))
		{
			//only care about thrown sabers
			continue;
		}
		// (2026-12-23) a saber knocked out of a hand is a missile too (WP_saberKnockDown), also while it lies on the floor:
		// the duelists around it parried it like a shot, three times a second. SP reacts to a saber in flight only
		if ((ent->s.eType != ET_MISSILE && !(ent->s.eFlags & EF_MISSILE_STICK) || ent->s.weapon == WP_SABER)
			&& !wp_npc_thrown_saber(ent, owner))
		{
			//not a normal projectile, not a lightsaber flying at me
			continue;
		}

		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, dir);
		dist = VectorNormalize(dir);

		if (ent->s.weapon == WP_THERMAL)
		{
			//thermal detonator!
			if (dist < ent->splashRadius)
			{
				if (ent->nextthink < level.time + 600
					&& ent->count
					&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
					&& (ent->s.pos.trType == TR_STATIONARY
						|| ent->s.pos.trType == TR_INTERPOLATE
						|| DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE
						|| !WP_ForcePowerUsable(self, FP_PUSH)))
				{
					//TD is close enough to hurt me, I'm on the ground and the thing is at rest or behind me and about to blow up, or I don't have force-push so force-jump!
					self->client->ps.fd.forceJumpCharge = 480;
				}
				else if (!boba_like
					&& (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
					&& npc_class != CLASS_ROCKETTROOPER && npc_class != CLASS_GUARD)
				{
					if (wp_npc_not_ally(self, owner))
					{
						ForceThrow(self, qfalse);
					}
				}
			}
			continue;
		}
		// (a turret's bolt has a little splash in MP, but it is a blaster bolt: blocked like one, see the player's check)
		if (ent->splashDamage && ent->splashRadius && !(ent->s.powerups & 1 << PW_FORCE_PROJECTILE)
			&& Q_stricmp(ent->classname ? ent->classname : "", "turret_proj")
			&& !boba_like && npc_class != CLASS_ROCKETTROOPER)
		{
			//exploding missile, a normal Jedi (Boba, Mandalorians, Jango and rocket troopers avoid it like any shot)
			if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK
				&& (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER))
			{
				//a placed explosive like a tripmine or detpack
				if (InFOV3(ent->r.currentOrigin, self->client->renderInfo.eyePoint, self->client->ps.viewangles, 90, 90)
					&& G_ClearLOS4(self, ent))
				{
					//in front of me and I can see it: make the gesture, take it off the wall and toss it
					vec3_t throw_dir = { 0 };
					ForceThrow(self, qfalse);
					ent->s.pos.trType = TR_GRAVITY;
					ent->s.eType = ET_MISSILE;
					ent->s.eFlags &= ~EF_MISSILE_STICK;
					ent->flags |= FL_BOUNCE_HALF;
					AngleVectors(ent->r.currentAngles, throw_dir, NULL, NULL);
					VectorMA(ent->r.currentOrigin, ent->r.maxs[0] + 4, throw_dir, ent->r.currentOrigin);
					VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
					VectorScale(throw_dir, 300, ent->s.pos.trDelta);
					ent->s.pos.trDelta[2] += 150;
					VectorMA(ent->s.pos.trDelta, 800, dir, ent->s.pos.trDelta);
					ent->s.pos.trTime = level.time; // move a bit on the very first frame
					VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
					ent->r.ownerNum = self->s.number;
					// make it explode, but with less damage
					ent->splashDamage /= 3;
					ent->splashRadius /= 3;
					ent->nextthink = level.time + Q_irand(500, 3000);
				}
			}
			else if (dist < ent->splashRadius && npc_class != CLASS_GUARD
				&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& (DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE || !WP_ForcePowerUsable(self, FP_PUSH)))
			{
				//NPCs try to evade it
				self->client->ps.fd.forceJumpCharge = 480;
			}
			else if ((npc_class != CLASS_REBORN || self->s.weapon == WP_SABER) && npc_class != CLASS_GUARD)
			{
				//else, try to force-throw it away
				if (wp_npc_not_ally(self, owner))
				{
					ForceThrow(self, qfalse);
				}
			}
			//otherwise, can't block it, so we're screwed
			continue;
		}

		if (ent->s.weapon != WP_SABER)
		{
			//only block shots coming from in front
			if (DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE)
			{
				continue;
			}
		} //NPCs always try to block sabers coming from behind!

		//see if they're heading towards me
		VectorCopy(ent->s.pos.trDelta, missile_dir);
		VectorNormalize(missile_dir);
		if (DotProduct(dir, missile_dir) > 0)
		{
			continue;
		}

		if (dist < closest_dist)
		{
			VectorCopy(self->r.currentOrigin, trace_to);
			trace_to[2] = self->r.absmax[2] - 4;
			trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number, ent->clipmask,
				qfalse, 0, 0);
			if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
				trace.entityNum != self->client->ps.saberEntityNum)
			{
				//okay, try one more check
				VectorNormalize2(ent->s.pos.trDelta, ent_dir);
				VectorMA(ent->r.currentOrigin, radius, ent_dir, trace_to);
				trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number,
					ent->clipmask, qfalse, 0, 0);
				if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
					trace.entityNum != self->client->ps.saberEntityNum)
				{
					//can't hit me, ignore it
					continue;
				}
			}
			if (!self->enemy && owner && owner->inuse)
			{
				if (owner->health >= 0 && (!owner->client || owner->client->playerTeam != self->client->playerTeam))
				{
					G_SetEnemy(self, owner);
				}
			}
			closest_dist = dist;
			incoming = ent;
		}
	}

	if (incoming)
	{
		// the Jedi AI below reads the NPC globals (NPCS.NPCInfo): this runs before the NPC's own think
		SaveNPCGlobals();
		SetNPCGlobals(self);
		if (jedi_waiting_ambush(self))
		{
			jedi_ambush(self);
		}
		if ((boba_like || npc_class == CLASS_ROCKETTROOPER)
			&& self->client->ps.eFlags2 & EF2_FLYING
			&& incoming->methodOfDeath != MOD_ROCKET_HOMING)
		{
			//a hovering Boba Fett, not a tracking rocket
			if (!Q_irand(0, 1))
			{
				//strafe
				self->NPC->standTime = 0;
				self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
			}
			if (!Q_irand(0, 1))
			{
				//go up/down
				TIMER_Set(self, "heightChange", Q_irand(1000, 3000));
				self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
			}
		}
		else if (npc_class != CLASS_ROCKETTROOPER
			&& jedi_saber_block_go(self, &self->NPC->last_ucmd, NULL, NULL, incoming, 0.0f) != EVASION_NONE)
		{
			//make sure to turn on your saber if it's not on
			if (!boba_like
				&& (npc_class != CLASS_REBORN || self->s.weapon == WP_SABER)
				&& (npc_class != CLASS_GROGU || self->s.weapon == WP_SABER)
				&& self->s.weapon == WP_SABER)
			{
				WP_ActivateSaber(self);
			}
		}
		RestoreNPCGlobals();
	}
}
// ---- end NPC pre-block -----------------------------------------------------------------------------------------
extern qboolean G_IsMindTricked(const forcedata_t* fd, int client); // w_force.c
extern int G_FindLocalInterestPoint(gentity_t* self); // NPC_senses.c

/*
2026-12-26: a player's head turns to what is near him, as SP (g_active.c: ClientThink_real, G_ValidateLookEnemy,
G_ChooseLookEnemy, G_FindLookItem): to the enemy that matters most within 256 units, else to a point of interest of the map,
else to a thing he can take. That enemy becomes his enemy: his followers go for it, and an NPC fights otherwise against
somebody who is after it (enemy->enemy). In MP only the one who held a block with his saber looked at anybody.
Other than in SP the players of the other side count too. They are only looked at.
*/
static qboolean WP_LookEnemyValid(gentity_t* self, const vec3_t eyes, gentity_t* enemy)
{
	if (!enemy || enemy == self || !enemy->inuse || !enemy->client || enemy->flags & FL_NOTARGET || enemy->s.eFlags & EF_NODRAW)
	{
		return qfalse;
	}
	if (enemy->s.eType == ET_NPC)
	{
		if (self->client->playerTeam != NPCTEAM_FREE && enemy->client->playerTeam == self->client->playerTeam
			|| self->client->ps.m_iVehicleNum == enemy->s.number)
		{
			return qfalse; // on his side, or what he rides
		}
		if (enemy->health <= 0 && !enemy->message // (one with a key is looked at for good)
			&& (enemy->corpsePushUntil - 2000 < level.time // dead for more than 3 seconds (set at the death, 5 seconds ahead)
				|| !InFront(enemy->r.currentOrigin, self->r.currentOrigin, self->client->ps.viewangles, 0.2f)))
		{
			return qfalse;
		}
	}
	else if (enemy->s.eType != ET_PLAYER || enemy->health <= 0 || OnSameTeam(self, enemy)
		|| enemy->client->sess.sessionTeam == TEAM_SPECTATOR || enemy->client->ps.pm_flags & PMF_FOLLOW
		|| enemy->client->ps.powerups[PW_CLOAKED] || G_IsMindTricked(&enemy->client->ps.fd, self->s.number)) // (he can't see him)
	{
		return qfalse;
	}
	// behind him or behind something: only when he is close
	return InFront(enemy->r.currentOrigin, self->r.currentOrigin, self->client->ps.viewangles, 0.0f) && G_ClearLOS3(self, eyes, enemy)
		|| DistanceHorizontalSquared(enemy->r.currentOrigin, self->r.currentOrigin) <= 65536
		&& fabs(enemy->r.currentOrigin[2] - self->r.currentOrigin[2]) <= 384 ? qtrue : qfalse;
}

// a player looks for a second at who hits or holds him and at whom he hits, but never at a player he can't see
void WP_LookAtFoe(const gentity_t* self, const gentity_t* foe)
{
	if (self->s.number < MAX_CLIENTS && (foe->NPC || !foe->client->ps.powerups[PW_CLOAKED]
		&& !G_IsMindTricked(&foe->client->ps.fd, self->s.number)))
	{
		NPC_SetLookTarget(self, foe->s.number, level.time + 1000);
	}
}

static int WP_FindLookItem(gentity_t* self, const vec3_t eyes, const vec3_t forward, const int* near_ents, const int num, const float radius)
{
	const saberInfo_t* sabers = self->client->saber;
	float best = 0.0f;
	int look = ENTITYNUM_NONE;

	for (int i = 0; i < num; i++)
	{
		const gentity_t* ent = &g_entities[near_ents[i]];
		vec3_t dir = { 0 };
		// (a mission's keys and the holocrons of the Force training are no items in MP)
		const qboolean key = ent->classname && !Q_stricmp(ent->classname, "item_security_key") ? qtrue : qfalse;

		if (!ent->item && !key && (!ent->classname || Q_stricmpn(ent->classname, "holocron_force", 14)))
		{
			continue;
		}
		if (ent->s.eFlags & EF_NODRAW || ent->r.svFlags & SVF_NOCLIENT || ent->spawnflags & 4 // (4: only for NPCs)
			|| ent->item && !BG_CanItemBeGrabbed(level.gametype, &ent->s, &self->client->ps)
			|| ent->item && ent->item->giType == IT_WEAPON && ent->item->giTag == WP_SABER
			&& (sabers[1].model[0] || sabers[0].saberFlags & SFL_TWO_HANDED) // no hand is free for it
			|| !trap->InPVS(self->r.currentOrigin, ent->r.currentOrigin) || !G_ClearLOS3(self, eyes, ent))
		{
			continue;
		}
		// how close it is and how far in front
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, dir);
		float rating = 1.0f - VectorNormalize(dir) / radius;
		rating *= DotProduct(forward, dir);
		if (key)
		{
			rating *= 2.0f;
		}
		if (rating > best)
		{
			best = rating;
			look = ent->s.number;
		}
	}
	return look;
}

static void WP_PlayerLookTarget(gentity_t* self, const usercmd_t* ucmd)
{
	static int near_ents[MAX_GENTITIES];
	const float radius = 256.0f;
	renderInfo_t* ri = &self->client->renderInfo;
	const playerState_t* ps = &self->client->ps;
	const vec3_t yaw_angles = { 0.0f, ps->viewangles[YAW], 0.0f };
	vec3_t eyes = { 0 }, forward = { 0 }, mins = { 0 }, maxs = { 0 };
	gentity_t* enemy = NULL;
	float best = 0.0f;
	int look = ENTITYNUM_NONE;

	if (ps->saberLockTime > level.time && ps->saberLockEnemy != ENTITYNUM_NONE)
	{
		NPC_SetLookTarget(self, ps->saberLockEnemy, level.time + 1000);
	}
	if (ri->lookTargetClearTime >= level.time || self->health <= 0 || self->enemy && ps->saberMove == LS_A_BACKSTAB)
	{
		return; // he keeps what he looks at
	}
	VectorCopy(ps->origin, eyes);
	eyes[2] += ps->viewheight;
	AngleVectors(yaw_angles, forward, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, near_ents, MAX_GENTITIES);

	if (!WP_LookEnemyValid(self, eyes, self->enemy))
	{
		self->enemy = NULL;
	}
	for (int i = 0; i < num; i++)
	{
		gentity_t* ent = &g_entities[near_ents[i]];
		vec3_t dir = { 0 };

		if (!ent->client || !trap->InPVS(self->r.currentOrigin, ent->r.currentOrigin) || !WP_LookEnemyValid(self, eyes, ent)
			|| !G_ClearLOS3(self, eyes, ent))
		{
			continue;
		}
		// how close he is and how far in front
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, dir);
		float rating = 1.0f - VectorNormalize(dir) / radius;
		rating *= DotProduct(forward, dir) + 1.0f;
		if (ent->health <= 0)
		{
			if (ucmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
			{
				continue; // no bodies while he fights
			}
			rating *= ent->message ? 0.5f : 0.1f;
		}
		if (ent->s.weapon == WP_SABER)
		{
			rating *= 2.0f;
		}
		if (ent->enemy == self)
		{
			rating *= 2.0f;
		}
		else if (ent->NPC && ent->NPC->blockedSpeechDebounceTime > level.time - 6000)
		{
			// he has noticed him lately
			rating *= ent->NPC->blockedSpeechDebounceTime > level.time + 4000 ? 1.5f
				: 1.0f + ((float)(ent->NPC->blockedSpeechDebounceTime - level.time) + 6000.0f) / 20000.0f;
		}
		if (rating > best)
		{
			best = rating;
			enemy = ent;
		}
	}
	if (!enemy)
	{
		enemy = self->enemy;
	}
	else if (enemy->s.eType == ET_NPC)
	{
		self->enemy = enemy;
	}

	if (enemy)
	{
		look = enemy->s.number;
		ri->lookTargetClearTime = level.time + 1000; // no other for a second
	}
	else
	{
		const int point = G_FindLocalInterestPoint(self);
		look = point != ENTITYNUM_NONE ? level.interestPoints[point].entNum
			: WP_FindLookItem(self, eyes, forward, near_ents, num, radius);
	}
	if (ri->lookTarget != look)
	{
		NPC_SetLookTarget(self, look, level.time + 1000);
	}
}

void wp_saber_start_missile_block_check(gentity_t* self, usercmd_t* ucmd)
{
	qboolean swing_block = qfalse;
	qboolean closest_swing_block = qfalse; //default setting makes the compiler happy.
	int swing_block_quad = Q_T;
	int closest_swing_quad = Q_T;
	float dist = 0.0f;
	gentity_t* ent = NULL, * incoming = NULL;
	static int entity_list[MAX_GENTITIES];
	int num_listed_entities = 0;
	int i = 0, e = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	float closest_dist = 0.0f, radius = 256;
	vec3_t forward = { 0 }, fwdangles = { 0 };
	trace_t trace = { 0 };
	vec3_t trace_to = { 0 }, ent_dir = { 0 };
	qboolean do_full_routine = qtrue;
	// a real player, and one who plays by SP's rules of the saber fight. What a bot does stays as it was
	const qboolean player = self && self->s.number < MAX_CLIENTS && !(self->r.svFlags & SVF_BOT) ? qtrue : qfalse;
	const qboolean sp_player = player && bg_spSaber ? qtrue : qfalse;

	if (!self || !self->client)
	{
		return;
	}

	//keep this updated even if we don't get below
	if (!(self->client->ps.eFlags2 & EF2_HELD_BY_MONSTER))
	{
		//lookTarget is set by and to the monster that's holding you, no other operations can change that
		self->client->ps.hasLookTarget = qfalse;

		// the look target of an NPC (a script's SET_LOOK_TARGET, his AI) and of a player (WP_PlayerLookTarget): the
		// clients turn the head to it by these two (CG_G2PlayerAngles), as SP's CG_CheckLookTarget does. The lines that did
		// it sat below all the returns (no saber, block not held, ...). Only what the clients know the place of
		if (self->s.eType == ET_PLAYER)
		{
			WP_PlayerLookTarget(self, ucmd);
		}
		int look_num = self->client->renderInfo.lookTarget;
		if (self->client->NPC_class == CLASS_RANCOR)
		{
			// SP (CG_G2PlayerAngles): a rancor bends its back to its enemy (BG_RancorBackPitch), but not while it holds
			// somebody (count) and not to a wall it is after
			look_num = self->enemy && self->enemy->inuse && !self->count && self->enemy->s.solid != SOLID_BMODEL
				? self->enemy->s.number : ENTITYNUM_NONE;
		}
		if (BG_BendsToView(&self->s, self->localAnimIndex)
			&& look_num >= 0 && look_num < ENTITYNUM_WORLD && look_num != self->s.number)
		{
			const gentity_t* look_ent = &g_entities[look_num];

			// (or a script's marker, camera, ship ... that every client gets: Q3_LookTarget. A player's items lie in his view)
			if (look_ent->inuse && (look_ent->client
				|| look_ent->r.linked && (look_ent->r.svFlags & SVF_BROADCAST || self->s.eType == ET_PLAYER)
				&& !(look_ent->r.svFlags & SVF_NOCLIENT) && !VectorCompare(look_ent->r.currentOrigin, vec3_origin)))
			{
				self->client->ps.hasLookTarget = qtrue;
				self->client->ps.lookTarget = look_ent->s.number;
			}
		}
	}

	// an NPC: SP's NPC check above, in its normal AI and not in a cutscene, as SP (g_active.cpp). The block key test
	// below sent every NPC away (2026-12-14)
	if (self->s.eType == ET_NPC && self->NPC && !G_ControlledByPlayer(self) && !(self->r.svFlags & SVF_BOT))
	{
		if (wp_npc_in_normal_ai(self) && !G_NPCCinematicNoBlock(self))
		{
			wp_saber_start_missile_block_check_npc(self);
		}
		return;
	}
	if (self->client->ps.weapon != WP_SABER) //saber not here
	{
		return;
	}
	else if (self->client->ps.weapon == WP_SABER && BG_SabersOff(&self->client->ps))
	{
		//saber not currently in use or available, attempt to use our hands instead.
		do_full_routine = qfalse;
	}
	else if (self->client->ps.weapon == WP_SABER && self->client->ps.saberInFlight)
	{
		//saber not currently in use or available, attempt to use our hands instead.
		do_full_routine = qfalse;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
	{
		//you have not the SKILLZ
		do_full_routine = qfalse;
	}

	if (!(self->r.svFlags & SVF_BOT) && !((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0))
	{
		return;
	}

	//don't do this if already attacking!
	if (self->s.eType == ET_PLAYER
		&& (ucmd->buttons & BUTTON_ATTACK
			|| PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			|| PM_SaberInTransitionAny(self->client->ps.saberMove)))
	{
		do_full_routine = qfalse;
	}
	if (sp_player && !do_full_routine)
	{
		// SP's player leaves here: he pushes no explosives away without his saber in his hand or while he attacks
		return;
	}

	if (!WalkCheck(self)
		&& (PM_SaberInAttack(self->client->ps.saberMove)
			|| PM_SaberInStart(self->client->ps.saberMove)))
	{
		//this was put in to help bolts stop swings a bit. I dont know why it helps but it does :p
		do_full_routine = qfalse;
	}
	else if (self->client->ps.fd.forcePowersActive & (1 << FP_LIGHTNING | 1 << FP_LIGHTNING_STRIKE | 1 << FP_DRAIN
		| 1 << FP_PUSH | 1 << FP_GRIP | 1 << FP_GRASP))
	{
		//can't block while zapping, draining, shoving or gripping
		do_full_routine = qfalse;
	}

	//you should be able to update block positioning if you're already in a block.
	if (self->client->ps.weaponTime > 0 && !PM_SaberInParry(self->client->ps.saberMove))
	{
		//don't autoblock while busy with stuff
		return;
	}

	if (self->client->saber[0].saberFlags & SFL_NOT_ACTIVE_BLOCKING)
	{
		//can't actively block with this saber type
		return;
	}

	if (self->health <= 0)
	{
		//dead don't try to block (NOTE: actual deflection happens in missile code)
		return;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		//can't block when knocked down
		return;
	}
	if (PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) || PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		//can't block while in break anim
		return;
	}

	// the player's pre-block as SP (wp_saber.cpp wp_saber_start_missile_block_check_md): sabers on, block held. This
	// was "sabers off && not Boba || botclass != A || != B || != C" - always true: no player ever got the pre-block pose
	// (2026-12-14). A bot gets it like an NPC in SP: without the block key, by SP's NPC block rule (below)
	if (self->s.eType != ET_NPC && BG_SabersOff(&self->client->ps))
	{
		//player doesn't auto-activate
		do_full_routine = qfalse;
	}

	//leaving it now.
	if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
	{
		//can't block while gripping (FIXME: or should it break the grip?  Pain should break the grip, I think...)
		do_full_routine = qfalse;
	}

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, forward, NULL, NULL);

	for (i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}

	num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	closest_dist = radius;

	for (e = 0; e < num_listed_entities; e++)
	{
		float dot1 = 0.0f;
		vec3_t dir = { 0 };
		ent = &g_entities[entity_list[e]];
		swing_block = qfalse;

		if (ent == self)
			continue;

		if (ent->r.ownerNum == self->s.number)
			continue;
		if (!ent->inuse)
			continue;
		if (ent->s.eType != ET_MISSILE && !(ent->s.eFlags & EF_MISSILE_STICK)
			|| ent->s.weapon == WP_SABER) // (2026-12-23: one knocked out of a hand is a missile, but not flying at him)
		{
			//not a normal projectile
			gentity_t* p_owner = NULL;

			if (ent->r.ownerNum < 0 || ent->r.ownerNum >= ENTITYNUM_WORLD)
			{
				//not going to be a client then.
				continue;
			}

			p_owner = &g_entities[ent->r.ownerNum];

			if (!p_owner->inuse || !p_owner->client)
			{
				continue; //not valid cl owner
			}

			if (!p_owner->client->ps.saberEntityNum ||
				p_owner->client->ps.saberEntityNum != ent->s.number)
			{
				//the saber is knocked away and/or not flying actively, or this ent is not the cl's saber ent at all
				continue;
			}
			// 2026-12-27: as SP, a player's blade goes by itself to a saber flying at him, not to a swing near him. SP's
			// test for swings looks at the blocker's own move, and one who swings himself has left above. MP looked at the
			// other one's move: who held block near a fighter jumped from one parry into the next
			if (!(self->r.svFlags & SVF_BOT) && !wp_npc_thrown_saber(ent, p_owner))
			{
				continue;
			}
			//allow the blocking of normal saber swings
			if (!p_owner->client->ps.saberInFlight)
			{
				if (!(self->r.svFlags & SVF_BOT))
				{
					// 2026-12-27: as SP, a player's blade goes up for a swing that is at him (CheckSaberDamage), not for one near
					// him. The same parry began again every other turn, beside a fighter killed in his swing without end
					continue;
				}
				//active saber blade, treat differently.
				swing_block = qtrue;
				if (PM_SaberInNonIdleDamageMove(&p_owner->client->ps, p_owner->localAnimIndex))
				{
					//attacking
					swing_block_quad = InvertQuad(saberMoveData[p_owner->client->ps.saberMove].startQuad);
				}
				else if (PM_SaberInStart(p_owner->client->ps.saberMove)
					|| PM_SaberInTransition(p_owner->client->ps.saberMove))
				{
					//preparing to attack
					swing_block_quad = InvertQuad(saberMoveData[p_owner->client->ps.saberMove].endQuad);
				}
				else
				{
					//not attacking
					continue;
				}
			}

			//If we get here then it's ok to be treated as a thrown saber, I guess.
		}
		else
		{
			if (ent->s.pos.trType == TR_STATIONARY && self->s.eType == ET_PLAYER)
			{
				//nothing you can do with a stationary missile if you're the player
				continue;
			}
		}

		//see if they're in front of me
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, dir);
		dist = VectorNormalize(dir);

		if (dist > 150 && swing_block)
		{
			//don't block swings that are too far away.
			continue;
		}

		//handle detpacks, proximity mines and tripmines
		if (ent->s.weapon == WP_THERMAL)
		{
			//thermal detonator!
			// a human player doesn't push thermals away, as SP (self->NPC only, wp_saber.cpp; bots as before, 2026-12-14)
			if (self->r.svFlags & SVF_BOT && dist < ent->splashRadius && !OnSameTeam(&g_entities[ent->r.ownerNum], self))
			{
				if (dist < ent->splashRadius &&
					ent->nextthink < level.time + 600 &&
					ent->count &&
					self->client->ps.groundEntityNum != ENTITYNUM_NONE &&
					(ent->s.pos.trType == TR_STATIONARY ||
						ent->s.pos.trType == TR_INTERPOLATE ||
						(dot1 = DotProduct(dir, forward)) < SABER_REFLECT_MISSILE_CONE))
				{
					//TD is close enough to hurt me, I'm on the ground and the thing is at rest or behind me and about to blow up, or I don't have force-push so force-jump!
					if (self->client->pers.botclass == BCLASS_BOBAFETT
						|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
						|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
					{
						//jump out of the way
						self->client->ps.fd.forceJumpCharge = 480;
						PM_AddFatigue(&self->client->ps, FORCE_LONGJUMP_POWER);
					}
				}
				else if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
					&& self->client->pers.botclass != BCLASS_BOBAFETT
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
				else if (self->r.svFlags & SVF_BOT && self->client->ps.fd.forcePowerLevel[FP_PUSH] > 1)
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
			}
			continue;
		}
		// (a turret's bolt has a little splash, but it is a blaster bolt: blocked like one, not pushed away as an
		// explosive - 2026-12-12, Jace; SP's turret bolts have no splash at all)
		if (ent->splashDamage && ent->splashRadius && !(ent->s.powerups & 1 << PW_FORCE_PROJECTILE)
			&& Q_stricmp(ent->classname ? ent->classname : "", "turret_proj"))
		{
			//exploding missile
			if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
			{
				//a placed explosive like a tripmine or detpack
				if (InFOV3(ent->r.currentOrigin, self->client->renderInfo.eyePoint, self->client->ps.viewangles, 90, 90))
				{
					//in front of me
					if (G_ClearLOS4(self, ent))
					{
						//can see it
						vec3_t throw_dir = { 0 };
						//make the gesture
						if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
							&& self->client->pers.botclass != BCLASS_BOBAFETT
							&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
							&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
						{
							ForceThrow(self, qfalse);
							PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
						}
						//take it off the wall and toss it
						ent->s.pos.trType = TR_GRAVITY;
						ent->s.eType = ET_MISSILE;
						ent->s.eFlags &= ~EF_MISSILE_STICK;
						ent->flags |= FL_BOUNCE_HALF;
						AngleVectors(ent->r.currentAngles, throw_dir, NULL, NULL);
						VectorMA(ent->r.currentOrigin, ent->r.maxs[0] + 4, throw_dir, ent->r.currentOrigin);
						VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
						VectorScale(throw_dir, 300, ent->s.pos.trDelta);
						ent->s.pos.trDelta[2] += 150;
						VectorMA(ent->s.pos.trDelta, 800, dir, ent->s.pos.trDelta);
						ent->s.pos.trTime = level.time; // move a bit on the very first frame
						VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
						ent->r.ownerNum = self->s.number;
						// make it explode, but with less damage
						ent->splashDamage /= 3;
						ent->splashRadius /= 3;
						ent->nextthink = level.time + Q_irand(500, 3000);
					}
				}
			}
			else if (!sp_player // (as SP: a player pushes one that comes from behind too)
				&& dist < ent->splashRadius
				&& self->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& DotProduct(dir, forward) < SABER_REFLECT_MISSILE_CONE)
			{
				//try to evade it
				if (self->client->pers.botclass == BCLASS_BOBAFETT
					|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
					|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
				{
					//jump out of the way
					self->client->ps.fd.forceJumpCharge = 480;
					PM_AddFatigue(&self->client->ps, FORCE_LONGJUMP_POWER);
				}
			}
			else if (((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
				&& self->client->pers.botclass != BCLASS_BOBAFETT
				&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
				&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
			{
				if (player && self->client->ps.fd.forcePowerLevel[FP_PUSH] == 1 && dist >= 192)
				{
					//player with push 1 has to wait until it's closer otherwise the push misses
				}
				else if (sp_player && wp_missile_from_friend(self, ent))
				{
					// SP leaves a friend's rocket alone
				}
				else
				{
					ForceThrow(self, qfalse);
					PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
				}
			}
			else if (self->r.svFlags & SVF_BOT && self->client->ps.fd.forcePowerLevel[FP_PUSH] > 1)
			{
				ForceThrow(self, qfalse);
				PM_AddFatigue(&self->client->ps, FORCE_DEFLECT_PUSH);
			}
			//otherwise, can't block it, so we're screwed
			continue;
		}

		if (!do_full_routine)
		{
			//don't care about the rest then
			continue;
		}

		if (ent->s.weapon != WP_SABER)
		{
			//only block shots coming from behind
			if ((dot1 = DotProduct(dir, forward)) < SABER_REFLECT_MISSILE_CONE)
				continue;
		}

		//see if they're heading towards me
		if (!swing_block)
		{
			float dot2 = 0.0f;
			vec3_t missile_dir = { 0 };
			VectorCopy(ent->s.pos.trDelta, missile_dir);
			VectorNormalize(missile_dir);
			if ((dot2 = DotProduct(dir, missile_dir)) > 0)
				continue;
		}

		if (dist < closest_dist)
		{
			VectorCopy(self->r.currentOrigin, trace_to);
			trace_to[2] = self->r.absmax[2] - 4;
			trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number, ent->clipmask,
				qfalse, 0, 0);
			if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
				trace.entityNum != self->client->ps.saberEntityNum)
			{
				//okay, try one more check
				VectorNormalize2(ent->s.pos.trDelta, ent_dir);
				VectorMA(ent->r.currentOrigin, radius, ent_dir, trace_to);
				trap->Trace(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, trace_to, ent->s.number,
					ent->clipmask, qfalse, 0, 0);
				if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f && trace.entityNum != self->s.number &&
					trace.entityNum != self->client->ps.saberEntityNum)
				{
					//can't hit me, ignore it
					continue;
				}
			}
			if (self->s.eType == ET_NPC)
			{
				//An NPC
				if (self->NPC && !self->enemy && ent->r.ownerNum < ENTITYNUM_WORLD) // (a shot thrown back in a mission is nobody's)
				{
					gentity_t* owner = &g_entities[ent->r.ownerNum];
					if (owner->health >= 0 && (!owner->client || owner->client->playerTeam != self->client->playerTeam))
					{
						G_SetEnemy(self, owner);
					}
				}
			}
			//FIXME: if NPC, predict the intersection between my current velocity/path and the missile's, see if it intersects my bounding box (+/-saberLength?), don't try to deflect unless it does?
			closest_dist = dist;
			incoming = ent;
			closest_swing_block = swing_block;
			closest_swing_quad = swing_block_quad;
		}
	}

	if (!do_full_routine)
	{
		//then we're done now
		return;
	}

	if (incoming)
	{
		if (self->NPC)
		{
			if (jedi_waiting_ambush(self))
			{
				jedi_ambush(self);
			}
			if (self->client->NPC_class == CLASS_BOBAFETT
				|| self->client->pers.botclass == BCLASS_BOBAFETT
				|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
				|| self->client->pers.botclass == BCLASS_MANDOLORIAN2
				&& self->client->ps.eFlags2 & EF2_FLYING //moveType == MT_FLYSWIM
				&& incoming->methodOfDeath != MOD_ROCKET_HOMING)
			{
				//a hovering Boba Fett, not a tracking rocket
				if (!Q_irand(0, 1))
				{
					//strafe
					self->NPC->standTime = 0;
					self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
				}
				if (!Q_irand(0, 1))
				{
					//go up/down
					TIMER_Set(self, "heightChange", Q_irand(1000, 3000));
					self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + Q_irand(1000, 2000);
				}
			}
			else if (jedi_saber_block_go(self, &self->NPC->last_ucmd, NULL, NULL, incoming, 0.0f) != EVASION_NONE)
			{
				//make sure to turn on your saber if it's not on
				if (self->client->NPC_class != CLASS_BOBAFETT
					&& self->client->NPC_class != CLASS_ROCKETTROOPER
					&& self->client->NPC_class != CLASS_REBORN
					&& self->client->pers.botclass != BCLASS_BOBAFETT
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN1
					&& self->client->pers.botclass != BCLASS_MANDOLORIAN2)
				{
					if (self->s.weapon == WP_SABER)
					{
						WP_ActivateSaber(self);
					}
				}
			}
		}
		else //player
		{
			// the one blocking is self, as SP (wp_saber.cpp). This was incoming->r.ownerNum - the shooter: the player got
			// no block pose before the bolt, the shooting NPC's saberBlocked was set, and a shooter without a client (a
			// turret) was a NULL client (2026-12-14)
			gentity_t* blocker = self;
			gentity_t* shooter = incoming->r.ownerNum >= 0 && incoming->r.ownerNum < ENTITYNUM_WORLD
				? &g_entities[incoming->r.ownerNum] : NULL;

			if (self->client && self->client->ps.saberHolstered == 2)
			{
				WP_ActivateSaber(self);
			}
			if (closest_swing_block && blocker->health > 0)
			{
				blocker->client->ps.saberBlocked = BlockedforQuad(closest_swing_quad);
				blocker->client->ps.userInt3 |= 1 << FLAG_PREBLOCK;
			}
			else if (blocker->health > 0 && (((blocker->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)
				|| (blocker->r.svFlags & SVF_BOT ? WP_ComputerSaberistBlocking(blocker) // (a bot: SP's NPC block rule, 2026-12-14)
					: (blocker->client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING) != 0)))
			{
				WP_SaberBlockNonRandom(blocker, incoming->r.currentOrigin, qtrue); // as SP
			}
			else
			{
				vec3_t diff = { 0 }, start = { 0 }, end = { 0 };
				VectorSubtract(incoming->r.currentOrigin, self->r.currentOrigin, diff);
				float scale = VectorLength(diff);
				VectorNormalize2(incoming->s.pos.trDelta, ent_dir);
				VectorMA(incoming->r.currentOrigin, scale, ent_dir, start);
				VectorCopy(self->r.currentOrigin, end);
				end[2] += self->r.maxs[2] * 0.75f;
				trap->Trace(&trace, start, incoming->r.mins, incoming->r.maxs, end, incoming->s.number, MASK_SHOT, qfalse, 0, 0);

				jedi_dodge_evasion(self, shooter, &trace, HL_NONE);
			}
			// the shooter becomes his enemy, as SP (the bolt block aims there); incoming->owner is never set for an MP
			// missile, so this never happened (2026-12-14)
			if (shooter && shooter->inuse && shooter->client && (!self->enemy || self->enemy->s.weapon != WP_SABER))
			{
				self->enemy = shooter;
				NPC_SetLookTarget(self, shooter->s.number, level.time + 1000);
			}
		}
	}
}

// SP (WP_SaberDamageForTrace): a thrown saber that hits one of these living bosses, or a shielded target, is knocked
// away (dropped) instead of hurting or being blocked. MP: NPCs only (players and bots keep MP's block / knockdown rules).
extern void jedi_play_deflect_sound(const gentity_t* self);
static void WP_saberKnockDown(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other);
static qboolean WP_SPThrownSaberKnockawayTarget(const gentity_t* ent)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->s.eType != ET_NPC)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_SITHLORD:
	case CLASS_VADER:
	case CLASS_LUKE:
	case CLASS_BOBAFETT:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
		return qtrue;
	default:
		break;
	}
	if (ent->NPC_type && !Q_stricmp("Yoda", ent->NPC_type))
	{
		return qtrue;
	}
	return ent->client->ps.powerups[PW_GALAK_SHIELD] > 0 ? qtrue : qfalse;
}

// SP WP_SaberKnockaway: the thrown saber is knocked away (block effect, the boss's deflect sound) and falls; the thrower
// has to get it back
static void WP_SPThrownSaberKnockaway(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* boss,
	vec3_t pos, vec3_t normal)
{
	gentity_t* te = G_TempEntity(pos, EV_SABER_BLOCK);
	VectorCopy(pos, te->s.origin);
	VectorCopy(normal, te->s.angles);

	if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
		te->s.angles[1] = 1;

	te->s.eventParm = SABERBLOCK_EVPARM_BLOCK;
	te->s.weapon = 0; // saberNum
	te->s.legsAnim = 0; // bladeNum
	te->s.otherEntityNum = ENTITYNUM_NONE;
	te->s.otherentityNum2 = saber_owner->s.number;

	if (d_saberCombat.integer)
	{
		Com_Printf(S_COLOR_MAGENTA "WP_SaberKnockaway: thrown saber of %d knocked away by %d\n", saber_owner->s.number, boss->s.number);
	}
	jedi_play_deflect_sound(boss);
	WP_saberKnockDown(saberent, saber_owner, boss);
	saber_owner->client->ps.saberAttackWound = level.time + 500;
}

#define SABER_THROWN_HIT_DAMAGE 30

static QINLINE qboolean WP_CheckThrownSaberDamaged(gentity_t* saberent,
	gentity_t* saber_owner,
	gentity_t* ent,
	const int  dist,
	const int  returning,
	const qboolean no_d_check)
{
	vec3_t    vecsub = { 0 };
	float     veclen = 0.0f;
	gentity_t* te = NULL;

	if (!saber_owner || !saber_owner->client)
		return qfalse;

	if (saber_owner->client->ps.saberAttackWound > level.time)
		return qfalse;

	// ============================================================
	//  HIT A CLIENT
	// ============================================================
	if (ent &&
		ent->client &&
		ent->inuse &&
		!WP_IsScriptInvisible(ent) && // (2026-12-22, as SP: hidden by a script)
		ent->s.number != saber_owner->s.number &&
		ent->health > 0 &&
		ent->takedamage &&
		trap->InPVS(ent->client->ps.origin, saberent->r.currentOrigin) &&
		ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
		(ent->client->pers.connected || ent->s.eType == ET_NPC))
	{
		// Duel checks
		if (ent->client->ps.duelInProgress &&
			ent->client->ps.duelIndex != saber_owner->s.number)
		{
			return qfalse;
		}

		if (saber_owner->client->ps.duelInProgress &&
			saber_owner->client->ps.duelIndex != ent->s.number)
		{
			return qfalse;
		}

		// Distance check
		VectorSubtract(saberent->r.currentOrigin, ent->client->ps.origin, vecsub);
		veclen = VectorLength(vecsub);

		if (veclen < dist)
		{
			trace_t tr = { 0 };
			// Slightly expanded trace box ONLY for saber‑blocking
			static const vec3_t blockMins = { -16.0f, -16.0f, -16.0f };
			static const vec3_t blockMaxs = { 16.0f,  16.0f,  16.0f };

			trap->Trace(&tr,
				saberent->r.currentOrigin,
				blockMins,
				blockMaxs,
				ent->client->ps.origin,
				saberent->s.number,
				MASK_SHOT,
				qfalse,
				0,
				0);

			if (tr.fraction == 1.0f || tr.entityNum == ent->s.number)
			{
				if (WP_SPThrownSaberKnockawayTarget(ent))
				{
					WP_SPThrownSaberKnockaway(saberent, saber_owner, ent, tr.endpos, tr.plane.normal);
					return qfalse;
				}

				// Try to block
				if (WP_SaberCanBlockThrownSaber(ent, tr.endpos, qtrue))
				{
					wp_saber_block_non_random_missile(ent, tr.endpos, qfalse);
					// Blocked
					te = G_TempEntity(tr.endpos, EV_SABER_BLOCK);
					VectorCopy(tr.endpos, te->s.origin);
					VectorCopy(tr.plane.normal, te->s.angles);

					if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
						te->s.angles[1] = 1;

					te->s.eventParm = SABERBLOCK_EVPARM_BLOCK;
					te->s.weapon = 0; // saberNum
					te->s.legsAnim = 0; // bladeNum
					// the thrower's saber (custom effects, no-clash-flare flags); was left 0 = client 0.
					// No blocker: SP plays no perfect-block / good-parry effect on a thrown-saber knockaway.
					te->s.otherEntityNum = ENTITYNUM_NONE;
					te->s.otherentityNum2 = saber_owner->s.number;

					if (WP_saberCheckKnockdown_Thrown(saberent, saber_owner, &g_entities[tr.entityNum]))
					{
						// Knocked out of the air
						return qfalse;
					}

					if (!returning)
					{
						// Return to owner if blocked
						WP_thrownSaberTouch(saberent, saberent, NULL);
					}

					saber_owner->client->ps.saberAttackWound = level.time + 500;
					return qfalse;
				}
				else
				{
					// Good hit
					vec3_t dir = { 0 };
					int    dflags = 0;
					const int cuts = returning ? 0 : WP_ThrownSaberCuts(saber_owner, ent); // (missions)

					if (cuts)
					{
						WP_ThrownSaberModelPoint(saberent, ent, &tr);
					}

					VectorSubtract(tr.endpos, saberent->r.currentOrigin, dir);
					VectorNormalize(dir);

					if (!dir[0] && !dir[1] && !dir[2])
						dir[1] = 1;

					if (saber_owner->client->saber[0].saberFlags2 & SFL2_NO_DISMEMBERMENT)
						dflags |= DAMAGE_NO_DISMEMBER;

					if (saber_owner->client->saber[0].knockbackScale > 0.0f)
						dflags |= DAMAGE_SABER_KNOCKBACK1;

					const int dmg = cuts ? SABER_THROWN_CUT_DAMAGE(saber_owner)
						: (saber_owner->client->ps.isJediMaster)
						? saberent->damage * 2
						: returning ? saberent->damage : WP_SaberHarm(saber_owner, 0, 0, ent, saberent->damage, saberent->damage, &dflags);

					const qboolean vic_was_alive = ent->health > 0 ? qtrue : qfalse;
					const int vic_health_before = ent->health;
					if (vic_was_alive && !returning && WP_SaberBodyCanStick(saber_owner, ent))
					{// the throw sticks in the body if this hit kills: a normal death, no saber cut or ragdoll (DH 2026-11-01)
						WP_SaberBodyNoCutThisHit(ent);
					}
					if (cuts)
					{
						WP_ThrownSaberCutBody(saber_owner, ent, dir, tr.endpos, cuts, dflags);
					}
					else
					{
						G_Damage(ent, saber_owner, saber_owner, dir, tr.endpos, dmg, dflags, MOD_SABER);
					}
					// the throw killed (or Yoda's throw did damage): the saber sticks in the body (and doesn't go back to the owner below)
					const qboolean stuck_in_body = vic_was_alive && !returning
						&& (ent->health <= 0 || (ent->health < vic_health_before && WP_SaberThrowerIsYoda(saber_owner)))
						? WP_SaberTryStickInBodyDmg(saber_owner, ent, dmg) : qfalse;

					te = G_TempEntity(tr.endpos, EV_SABER_HIT);
					te->s.otherEntityNum = ent->s.number;
					te->s.otherentityNum2 = saber_owner->s.number;
					te->s.weapon = 0; // saberNum
					te->s.legsAnim = 0; // bladeNum
					VectorCopy(tr.endpos, te->s.origin);
					VectorCopy(tr.plane.normal, te->s.angles);

					if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
						te->s.angles[1] = 1;

					te->s.eventParm = 1;

					if (!returning && !stuck_in_body)
					{
						// Return to owner after hit
						WP_thrownSaberTouch(saberent, saberent, NULL);
					}

					saber_owner->client->ps.saberAttackWound = level.time + 500;
				}
			}
		}
	}
	// ============================================================
	//  HIT A NON‑CLIENT
	// ============================================================
	else if (ent &&
		!ent->client &&
		ent->inuse &&
		ent->takedamage &&
		ent->health > 0 &&
		ent->s.number != saber_owner->s.number &&
		ent->s.number != saberent->s.number &&
		(no_d_check || trap->InPVS(ent->r.currentOrigin, saberent->r.currentOrigin)))
	{
		if (no_d_check)
		{
			veclen = 0.0f;
		}
		else
		{
			VectorSubtract(saberent->r.currentOrigin, ent->r.currentOrigin, vecsub);
			veclen = VectorLength(vecsub);
		}

		if (veclen < dist)
		{
			trace_t tr = { 0 };
			vec3_t  ent_origin = { 0 };

			if (ent->s.eType == ET_MOVER)
			{
				VectorSubtract(ent->r.absmax, ent->r.absmin, ent_origin);
				VectorMA(ent->r.absmin, 0.5f, ent_origin, ent_origin);
				VectorAdd(ent->r.absmin, ent->r.absmax, ent_origin);
				VectorScale(ent_origin, 0.5f, ent_origin);
			}
			else
			{
				VectorCopy(ent->r.currentOrigin, ent_origin);
			}

			trap->Trace(&tr,
				saberent->r.currentOrigin,
				NULL,
				NULL,
				ent_origin,
				saberent->s.number,
				MASK_SHOT,
				qfalse,
				0,
				0);

			if (tr.fraction == 1.0f || tr.entityNum == ent->s.number)
			{
				vec3_t dir = { 0 };
				int    dflags = 0;

				VectorSubtract(tr.endpos, ent_origin, dir);
				VectorNormalize(dir);

				if (saber_owner->client->saber[0].saberFlags2 & SFL2_NO_DISMEMBERMENT)
					dflags |= DAMAGE_NO_DISMEMBER;

				if (saber_owner->client->saber[0].knockbackScale > 0.0f)
					dflags |= DAMAGE_SABER_KNOCKBACK1;

				const int dmg = (ent->s.eType == ET_NPC) ? 40 : 5;
				G_Damage(ent, saber_owner, saber_owner, dir, tr.endpos, dmg, dflags, MOD_SABER);

				te = G_TempEntity(tr.endpos, EV_SABER_HIT);
				te->s.otherEntityNum = ENTITYNUM_NONE; // no throw damage link
				te->s.otherentityNum2 = saber_owner->s.number;
				te->s.weapon = 0; // saberNum
				te->s.legsAnim = 0; // bladeNum
				VectorCopy(tr.endpos, te->s.origin);
				VectorCopy(tr.plane.normal, te->s.angles);

				if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
					te->s.angles[1] = 1;

				if (ent->s.eType == ET_MOVER)
				{
					if (saber_owner &&
						saber_owner->client &&
						(saber_owner->client->saber[0].saberFlags2 & SFL2_NO_CLASH_FLARE))
					{
						// No clash flare
						G_FreeEntity(te);
					}
					else
					{
						gentity_t* te_s = G_TempEntity(te->s.origin, EV_SABER_CLASHFLARE);
						VectorCopy(te->s.origin, te_s->s.origin);
						te->s.eventParm = 0;
					}
				}
				else
				{
					te->s.eventParm = 1;
				}

				if (!returning)
				{
					// Return to owner after hit
					WP_thrownSaberTouch(saberent, saberent, NULL);
				}

				saber_owner->client->ps.saberAttackWound = level.time + 500;
			}
		}
	}

	return qtrue;
}

static QINLINE void WP_saberMoveBack(gentity_t* ent)
{
	vec3_t origin = { 0 }, old_org = { 0 };

	ent->s.pos.trType = TR_LINEAR;

	VectorCopy(ent->r.currentOrigin, old_org);
	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	//Get current angles?
	EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);

	VectorCopy(origin, ent->r.currentOrigin);
}

static void SaberBounceSound(gentity_t* self, gentity_t* other, trace_t* trace)
{
	VectorCopy(self->r.currentAngles, self->s.apos.trBase);
	self->s.apos.trBase[PITCH] = 90;
}

static void DeadSaberThink(gentity_t* saberent)
{
	if (saberent->s.owner != ENTITYNUM_NONE && g_entities[saberent->s.owner].s.eFlags & EF_DEAD)
	{
		saberent->s.owner = ENTITYNUM_NONE;
	}
	if (saberent->speed < level.time)
	{
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	G_RunObject(saberent);
}

static void MakeDeadSaber(const gentity_t* ent)
{
	//spawn a "dead" saber entity here so it looks like the saber fell out of the air.
	//This entity will remove itself after a very short time period.
	vec3_t startorg = { 0 };
	vec3_t startang = { 0 };
	const gentity_t* owner = NULL;
	//trace stuct used for determining if it's safe to spawn at current location
	trace_t tr = { 0 };

	if (level.gametype == GT_JEDIMASTER)
	{
		return;
	}

	gentity_t* saberent = G_Spawn();

	VectorCopy(ent->r.currentOrigin, startorg);
	VectorCopy(ent->r.currentAngles, startang);

	saberent->classname = "deadsaber";

	saberent->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	saberent->r.ownerNum = ent->s.number;

	saberent->clipmask = MASK_PLAYERSOLID;
	saberent->r.contents = CONTENTS_TRIGGER; //0;

	VectorSet(saberent->r.mins, -3.0f, -3.0f, -1.5f);
	VectorSet(saberent->r.maxs, 3.0f, 3.0f, 1.5f);

	saberent->touch = SaberBounceSound;

	saberent->think = DeadSaberThink;
	saberent->nextthink = level.time;

	trap->Trace(&tr, startorg, saberent->r.mins, saberent->r.maxs, startorg, saberent->s.number, saberent->clipmask,
		qfalse, 0, 0);
	if (tr.startsolid || tr.fraction != 1)
	{
		//bad position, try popping our origin up a bit
		startorg[2] += 20;
		trap->Trace(&tr, startorg, saberent->r.mins, saberent->r.maxs, startorg, saberent->s.number, saberent->clipmask,
			qfalse, 0, 0);
		if (tr.startsolid || tr.fraction != 1)
		{
			//still no luck, try using our owner's origin
			owner = &g_entities[ent->r.ownerNum];
			if (owner->inuse && owner->client)
			{
				G_SetOrigin(saberent, owner->client->ps.origin);
			}
		}
	}

	VectorCopy(startorg, saberent->s.pos.trBase);
	VectorCopy(startang, saberent->s.apos.trBase);

	VectorCopy(startorg, saberent->s.origin);
	VectorCopy(startang, saberent->s.angles);

	VectorCopy(startorg, saberent->r.currentOrigin);
	VectorCopy(startang, saberent->r.currentAngles);

	saberent->s.apos.trType = TR_GRAVITY;
	saberent->s.apos.trDelta[0] = Q_irand(200, 800);
	saberent->s.apos.trDelta[1] = Q_irand(200, 800);
	saberent->s.apos.trDelta[2] = Q_irand(200, 800);
	saberent->s.apos.trTime = level.time - 50;

	saberent->s.pos.trType = TR_GRAVITY;
	saberent->s.pos.trTime = level.time - 50;
	saberent->flags = FL_BOUNCE_HALF;
	if (ent->r.ownerNum >= 0 && ent->r.ownerNum < ENTITYNUM_WORLD)
	{
		owner = &g_entities[ent->r.ownerNum];

		if (owner->inuse && owner->client &&
			owner->client->saber[0].model[0])
		{
			WP_SaberAddG2Model(saberent, owner->client->saber[0].model, owner->client->saber[0].skin);
			saberent->s.owner = owner->s.number;
		}
		else
		{
			G_FreeEntity(saberent);
			return;
		}
	}

	saberent->s.modelGhoul2 = 1;
	saberent->s.g2radius = 20;

	saberent->s.eType = ET_MISSILE;
	saberent->s.weapon = WP_SABER;

	saberent->speed = level.time + 4000;

	saberent->bounceCount = 12;

	//fall off in the direction the real saber was headed
	VectorCopy(ent->s.pos.trDelta, saberent->s.pos.trDelta);

	WP_saberMoveBack(saberent);
	saberent->s.pos.trType = TR_GRAVITY;

	trap->LinkEntity((sharedEntity_t*)saberent);
}

#define MAX_LEAVE_TIME 2000
#define MAX_PLAYER_LEAVE_TIME 1500

static void DownedSaberThink(gentity_t* saberent)
{
	qboolean not_disowned = qfalse;
	qboolean pull_back = qfalse;

	saberent->nextthink = level.time;

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (!saber_own ||
		!saber_own->inuse ||
		!saber_own->client ||
		saber_own->client->sess.sessionTeam == TEAM_SPECTATOR ||
		saber_own->client->ps.pm_flags & PMF_FOLLOW)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (saber_own->client->ps.saberEntityNum)
	{
		if (saber_own->client->ps.saberEntityNum == saberent->s.number)
		{
			//owner shouldn't have this set if we're thinking in here. Must've fallen off a cliff and instantly respawned or something.
			not_disowned = qtrue;
		}
		else
		{
			//This should never happen, but just in case..
			assert(!"ULTRA BAD THING");
			MakeDeadSaber(saberent);

			saberent->think = G_FreeEntity;
			saberent->nextthink = level.time;
			return;
		}
	}

	if (not_disowned || saber_own->health < 1 || !saber_own->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		//He's dead, just go back to our normal saber status
		saber_own->client->ps.saberEntityNum = saber_own->client->saberStoredIndex;

#ifdef _DEBUG
		if (saber_own->client->saberStoredIndex != saberent->s.number)
		{
			//I'm paranoid.
			saberent->think = G_FreeEntity;
			saberent->nextthink = level.time;
			return;
		}
#endif

		WP_saberReactivate(saberent, saber_own);

		if (saber_own->health < 1)
		{
			saber_own->client->ps.saberInFlight = qfalse;
			MakeDeadSaber(saberent);
		}

		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;

		if (saber_own->health > 0)
		{
			//only set this if he's alive. If dead we want to reflect the lack of saber on the corpse, as he died with his saber out.
			saber_own->client->ps.saberInFlight = qfalse;
			WP_SaberRemoveG2Model(saberent);
		}
		saber_own->client->ps.saberEntityState = 0;
		saber_own->client->ps.saberThrowDelay = level.time + 500;
		saber_own->client->ps.saberCanThrow = qfalse;

		return;
	}

	if (saber_own->s.eType == ET_NPC && level.time - saber_own->client->saberKnockedTime <= MAX_LEAVE_TIME)
	{// SP: he takes it back as soon as he wants to (Jedi_Attack), 2.5 seconds after he lost it, with no wall between
		if (saberent->s.pos.trType == TR_STATIONARY && saber_own->client->pers.cmd.buttons & BUTTON_ATTACK
			&& level.time >= saber_own->client->saberKnockedTime - 500 // (it is set 3 seconds ahead)
			&& !PM_SaberInBrokenParry(saber_own->client->ps.saberMove)
			&& saber_own->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			trace_t tr = { 0 };

			trap->Trace(&tr, saberent->r.currentOrigin, saberent->r.mins, saberent->r.maxs, saberent->pos1, // his hand
				saber_own->s.number, MASK_SOLID, qfalse, 0, 0);
			pull_back = !tr.allsolid && !tr.startsolid && tr.fraction == 1.0f ? qtrue : qfalse;
		}
	}
	else if (((level.time - saber_own->client->saberKnockedTime > MAX_PLAYER_LEAVE_TIME
		&& (saber_own->client->pers.cmd.buttons & BUTTON_ATTACK)) || (saberent->s.pos.trType == TR_STATIONARY
			&& ((saber_own->client->pers.cmd.buttons & BUTTON_ATTACK) || saber_own->client->ps.forceHandExtend == HANDEXTEND_SABERPULL)))
		&& !(saber_own->r.svFlags & SVF_BOT))
	{
		pull_back = qtrue;
	}
	else if (saber_own->r.svFlags & SVF_BOT)
	{
		// 2026-11-10 (audit): "if (saber_own->client->ps.fd.saberAnimLevel != SS_DUAL && level.time - saber_own->client->s...)" had the same code in both branches; kept one
		pull_back = qtrue;
	}
	else if (level.time - saber_own->client->saberKnockedTime > MAX_LEAVE_TIME)
	{
		pull_back = qtrue;
	}
	if (saber_own->flags & FL_NO_SABER_RETURN && saber_own->s.eType == ET_NPC)
	{// a script keeps this NPC's saber on the floor (SET_NO_SABER_RETURN, as SP's FL_NO_SABER_RETURN)
		pull_back = qfalse;
	}

	if (pull_back)
	{
		//Get going back to the owner.
		saber_own->client->ps.saberEntityNum = saber_own->client->saberStoredIndex;

#ifdef _DEBUG
		if (saber_own->client->saberStoredIndex != saberent->s.number)
		{
			//I'm paranoid.
			saber_own->client->saberStoredIndex = saber_own->client->ps.saberEntityNum = saberent->s.number;
		}
#endif
		WP_saberReactivate(saberent, saber_own);

		saberent->touch = WP_SaberGotHit;

		saberent->think = WP_saberBackToOwner;
		saberent->speed = 0;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.contents = CONTENTS_LIGHTSABER;

		G_Sound(saber_own, CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
		//reset the angle physics so we don't have don't have weird spinning on return
		VectorCopy(saberent->r.currentAngles, saberent->s.apos.trBase);
		VectorClear(saberent->s.apos.trDelta);
		saberent->s.apos.trType = TR_STATIONARY;

		return;
	}

	// since when it lies still, as SP: until then he holds the pull pose (PM_ThrownSaberMoves), then an NPC fetches it (Jedi_Attack).
	// Asked before G_RunObject, which lets it fall anew in every frame
	if (!saberent->aimDebounceTime && saberent->s.pos.trType == TR_STATIONARY)
	{
		saberent->aimDebounceTime = level.time;
	}

	G_RunObject(saberent);
	saberent->nextthink = level.time;
}

static void WP_SaberBallisticsThink(gentity_t* saberEnt);

// Do SP's rules count for his thrown saber? (For NPCs always)
static qboolean WP_SPSaberThrow(const gentity_t* self)
{
	return bg_spForce || self->s.number >= MAX_CLIENTS ? qtrue : qfalse;
}

// The blade of the saber he lost goes out, where SP's rules count as soon as it begins to fall (WP_SaberDrop). A second one in his
// hand stays lit, as in SP. In other game types it goes out with it, when a thrown one hits the floor.
// Everybody sees in the saber's own s.saberHolstered that its blade is out: 1, or 2 if his second one went out with it
static void WP_LostSaberGoesOut(gentity_t* saberent, gentity_t* owner)
{
	const gclient_t* client = owner->client;
	playerState_t* ps = &owner->client->ps;
	// (saberHolstered 1: only one is lit, the one in his hand if he has lost the other)
	const qboolean second = client->saber[1].model[0] && (!ps->saberHolstered
		|| ps->saberHolstered == 1 && ps->saberInFlight && !ps->saberEntityNum) ? qtrue : qfalse;
	const qboolean stays = WP_SPSaberThrow(owner) ? second
		: ps->fd.saberAnimLevel == SS_DUAL && saberent->think != WP_SaberBallisticsThink ? qtrue : qfalse;

	if (saberent->s.saberHolstered)
	{
		return;
	}
	saberent->s.saberHolstered = second && !stays ? 2 : 1;
	ps->saberHolstered = stays ? 1 : 2;

	if (client->saber[0].soundOff)
	{
		G_Sound(saberent, CHAN_BODY, client->saber[0].soundOff);
	}
	if (second && !stays && client->saber[1].soundOff)
	{
		G_Sound(owner, CHAN_BODY, client->saber[1].soundOff);
	}
}

// He has his saber back: it flew into his hand, or he took it out of a wall or up from the floor. As SP (WP_SaberCatch): his arms get
// the clip once and it plays to its end, an NPC draws with his whole body. Where SP's rules count his hand is free at once, for
// a strike or the next throw; in other game types MP's short pause stays
static void WP_SaberCaught(gentity_t* self, gentity_t* saberent)
{
	playerState_t* ps = &self->client->ps;
	const saberInfo_t* sabers = self->client->saber;
	const qboolean npc = self->s.number >= MAX_CLIENTS ? qtrue : qfalse;
	const qboolean bot = self->r.svFlags & SVF_BOT ? qtrue : qfalse;
	const int out = saberent->s.saberHolstered; // was its blade out? (WP_LostSaberGoesOut)
	const qboolean two = ps->fd.saberAnimLevel == SS_DUAL || ps->fd.saberAnimLevel == SS_STAFF || out == 2 ? qtrue : qfalse;

	if (ps->saberFatigueChainCount >= (npc ? MISHAPLEVEL_TEN : MISHAPLEVEL_HUDFLASH))
	{
		ps->saberFatigueChainCount = MISHAPLEVEL_LIGHT;
	}
	if (bot || npc || ps->fd.blockPoints < BLOCKPOINTS_TWENTYFIVE)
	{
		WP_BlockPointsRegenerate(self, BLOCKPOINTS_TWENTYFIVE);
	}
	if (bot)
	{
		WP_ForcePowerRegenerate(self, BLOCKPOINTS_TWENTYFIVE);
	}

	ps->saberInFlight = qfalse;
	ps->saberEntityState = 0;

	if (bot)
	{
		ps->saberMove = LS_READY;
		ps->saberBlocked = BLOCKED_NONE;
		// (2026-11-09, DH: bots freeze for a few seconds after catching their thrown saber) No second draw 1.2 s after the catch and
		// no style switch with the put away clip 2.5 s after it: the bot AI picks its style in the fight
		self->client->botPendingFlags &= ~(BOT_SABER_PENDING_MASK | BOT_PENDING_STAND_ANIM);
	}

	if (WP_SPSaberThrow(self))
	{
		if (ps->forceHandExtend == HANDEXTEND_SABERPULL)
		{
			ps->forceHandExtend = HANDEXTEND_NONE;
		}
	}
	else
	{
		ps->saberCanThrow = qfalse;
		ps->saberThrowDelay = level.time + 300;
		if (ps->forceHandExtend == HANDEXTEND_SABERPULL)
		{
			ps->forceHandExtend = HANDEXTEND_SABERCATCH;
			ps->forceHandExtendTime = level.time + 200;
		}
	}

	// The one he caught is lit again. His second saber stays as it was; the one that went out with it a player lights himself where
	// SP's rules count. A staff thrown with one blade keeps it at that
	if (sabers[1].model[0])
	{
		if (out)
		{
			ps->saberHolstered = out == 2 ? WP_SPSaberThrow(self) && !npc && !bot : ps->saberHolstered == 2;
		}
	}
	else if (out || !(sabers[0].saberFlags & SFL_SINGLE_BLADE_THROWABLE))
	{
		ps->saberHolstered = 0;
	}
	saberent->s.saberHolstered = 0;
	self->client->saberLit = !out; // (if it was out he draws it, PM_SaberInHand)
	if (out && sabers[0].soundOn)
	{
		G_Sound(self, CHAN_WEAPON, sabers[0].soundOn);
	}

	BG_KeepStyleAnim(BOTH_STAND1TO2); // (the plain one, not a figure's own)
	G_SetAnim(self, NULL, SETANIM_TORSO, two ? BOTH_SABERTHROW1STOP : BOTH_STAND1TO2, SETANIM_AFLAG_PACE | SETANIM_FLAG_OVERRIDE, 0);
	if (npc)
	{
		G_SetAnim(self, NULL, SETANIM_BOTH, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	BG_KeepStyleAnim(-1);
}

static void DrownedSaberTouch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	//similar to SaberBounceSound but the saber's owners can also pick up their saber by crouching or rolling over it
	VectorCopy(self->r.currentAngles, self->s.apos.trBase);
	self->s.apos.trBase[PITCH] = 90;

	//be able to pick up a dead saber by crouching/rolling over it while on the ground or by catching it mid-air.
	if (other->s.number != self->r.ownerNum || !other || !other->client)
	{
		//not our owner, or our owner is bad, ignore touch
		return;
	}

	if (self->s.pos.trType == TR_STATIONARY //saber isn't bouncing around.
		//and in a roll or crouching
		&& (BG_InRoll(&other->client->ps, other->client->ps.legsAnim) || PM_CrouchAnim(other->client->ps.legsAnim)))
	{
		other->client->ps.saberEntityNum = other->client->saberStoredIndex;

#ifdef _DEBUG
		if (other->client->saberStoredIndex != self->s.number)
		{
			//I'm paranoid.
			assert(!"Bad saber index!!!");
		}
#endif
		WP_saberReactivate(self, other);

		self->r.contents = CONTENTS_LIGHTSABER;

		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));

		WP_SaberCaught(other, self);

		self->touch = WP_SaberGotHit;

		self->think = WP_SaberUpdateSelf;
		self->genericValue5 = 0;
		self->nextthink = level.time + 50;
		WP_SaberRemoveG2Model(self);
	}
}

// (2026-12-19) the thrown saber's spin, by g_overpoweredsaberthrow - the thrower's own (his userinfo) overrides the
// server's, players only (an NPC has no userinfo): 1 spins it flat (on its Y axis, JKA style), 0 end over end (its X axis).
// A staff always spins flat. Set at the throw, at a reactivation and when it falls - the throw and the fall had kept their
// own end over end spin, and the reactivation zeroed the flat spin it had just set: the setting did nothing
static void WP_SaberThrowSpin(gentity_t* saberent, const gentity_t* saber_owner)
{
	int speed;

	saberent->s.apos.trType = TR_LINEAR;
	VectorClear(saberent->s.apos.trDelta);
	if (!saber_owner || !saber_owner->client)
	{
		return;
	}
	if (saber_owner->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		saberent->s.apos.trDelta[1] = 800;
		return;
	}
	switch (saber_owner->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
	{
	default:
	case FORCE_LEVEL_1:
		speed = 600;
		break;
	case FORCE_LEVEL_2:
		speed = 800;
		break;
	case FORCE_LEVEL_3:
		speed = 1000;
		break;
	}
	const int throw_style = saber_owner->s.number < MAX_CLIENTS && saber_owner->client->pers.saberThrowStyle >= 0
		? saber_owner->client->pers.saberThrowStyle
		: g_overpoweredsaberthrow.integer;
	saberent->s.apos.trDelta[throw_style == 1 ? 1 : 0] = (float)speed;
}

void WP_saberReactivate(gentity_t* saberent, gentity_t* saber_owner)
{
	saberent->s.saberInFlight = qtrue;

	if (saberent->s.saberHolstered && saber_owner->client->ps.saberHolstered == 1)
	{// only the one in his hand was lit. This one is still out (its own s.saberHolstered), until he has it again (WP_SaberCaught)
		saber_owner->client->ps.saberHolstered = 0;
	}

	WP_SaberThrowSpin(saberent, saber_owner);

	saberent->s.pos.trType = TR_LINEAR;
	saberent->s.eType = ET_GENERAL;
	saberent->s.eFlags = 0;
	saberent->s.otherentityNum2 = 0;
	VectorClear(saberent->s.angles2); // out of a body it was stuck in
	saberent->s.modelGhoul2 = 127;

	saberent->parent = saber_owner;

	saberent->genericValue5 = 0;

	WP_SetSaberBoxSize(saberent);

	saberent->touch = WP_thrownSaberTouch;

	saberent->s.weapon = WP_SABER;

	saber_owner->client->ps.saberEntityState = 1;

	trap->LinkEntity((sharedEntity_t*)saberent);
}

#define SABER_BOTRETRIEVE_DELAY 1500
#define SABER_RETRIEVE_DELAY    3000   // Players wait 3 seconds before retrieval
#define SABER_STUCK_TIME        6000   // SP's SES_STUCK_TIME: a player's saber stuck in a wall falls out after 6 seconds

static void WP_saberKnockDown(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other)
{
	trace_t tr = { 0 };

	// ------------------------------------------------------------
	// Saber is no longer attached to the player
	// ------------------------------------------------------------
	WP_LostSaberGoesOut(saberent, saber_owner);
	saber_owner->client->ps.saberEntityNum = 0;
	saberent->aimDebounceTime = 0; // (it falls)
	saberent->s.otherentityNum2 = 0;
	VectorClear(saberent->s.angles2); // out of a body it was stuck in

	// Bots retrieve faster than players
	if (saber_owner->r.svFlags & SVF_BOT)
	{
		saber_owner->client->saberKnockedTime = level.time + SABER_BOTRETRIEVE_DELAY;
	}
	else
	{
		saber_owner->client->saberKnockedTime = level.time + SABER_RETRIEVE_DELAY;
	}

	// ------------------------------------------------------------
	// Setup collision and bounding box
	// ------------------------------------------------------------
	saberent->clipmask = MASK_SOLID;

	if (saber_owner->client->ps.fd.saberAnimLevel != SS_DUAL)
	{
		saberent->r.contents = CONTENTS_TRIGGER;
	}

	VectorSet(saberent->r.mins, -3.0f, -3.0f, -1.5f);
	VectorSet(saberent->r.maxs, 3.0f, 3.0f, 1.5f);

	// ------------------------------------------------------------
	// Ensure saber is not spawned inside geometry
	// ------------------------------------------------------------
	trap->Trace(&tr, saberent->r.currentOrigin, saberent->r.mins, saberent->r.maxs,
		saberent->r.currentOrigin, saberent->s.number, saberent->clipmask,
		qfalse, 0, 0);

	if (tr.startsolid || tr.fraction != 1.0f)
	{
		saberent->r.currentOrigin[2] += 20.0f;
		G_SetOrigin(saberent, saberent->r.currentOrigin);

		trap->Trace(&tr, saberent->r.currentOrigin, saberent->r.mins, saberent->r.maxs,
			saberent->r.currentOrigin, saberent->s.number, saberent->clipmask,
			qfalse, 0, 0);

		if (tr.startsolid || tr.fraction != 1.0f)
		{
			G_SetOrigin(saberent, saber_owner->client->ps.origin);
		}
	}

	// ------------------------------------------------------------
	// Angular velocity (spin)
	// ------------------------------------------------------------
	saberent->s.apos.trType = TR_GRAVITY;
	saberent->s.apos.trDelta[0] = Q_irand(200, 800);
	saberent->s.apos.trDelta[1] = Q_irand(200, 800);
	saberent->s.apos.trDelta[2] = Q_irand(200, 800);
	saberent->s.apos.trTime = level.time - 50;

	// ------------------------------------------------------------
	// Linear physics
	// ------------------------------------------------------------
	saberent->s.pos.trType = TR_GRAVITY;
	saberent->s.pos.trTime = level.time - 50;

	saberent->flags |= FL_BOUNCE_HALF;

	// ------------------------------------------------------------
	// Ghoul2 model setup
	// ------------------------------------------------------------
	WP_SaberAddG2Model(saberent,
		saber_owner->client->saber[0].model,
		saber_owner->client->saber[0].skin);

	saberent->s.modelGhoul2 = 1;
	saberent->s.g2radius = 20;

	// ------------------------------------------------------------
	// Entity classification
	// ------------------------------------------------------------
	saberent->s.eType = ET_MISSILE;
	saberent->s.weapon = WP_SABER;

	saberent->speed = level.time + 4000;

	// ------------------------------------------------------------
	// FIXED: Saber stops bouncing after 3 impacts
	// ------------------------------------------------------------
	saberent->bounceCount = 3;

	// ------------------------------------------------------------
	// NEW FIX: Stop spinning once bounceCount is exhausted
	// ------------------------------------------------------------
	// This prevents the saber from spinning forever on the floor.
	VectorClear(saberent->s.apos.trDelta);
	saberent->s.apos.trType = TR_STATIONARY;

	saberent->s.owner = saber_owner->s.number;

	saberent->s.loopSound = 0;
	saberent->s.loopIsSoundset = qfalse;

	saberent->r.svFlags &= ~SVF_NOCLIENT;

	// ------------------------------------------------------------
	// Saber behaviour callbacks
	// ------------------------------------------------------------
	saberent->touch = DrownedSaberTouch;
	saberent->think = DownedSaberThink;
	saberent->nextthink = level.time;

	// ------------------------------------------------------------
	// If knocked by someone else, deflect in their facing direction
	// ------------------------------------------------------------
	if (saber_owner != other && other->inuse && other->client)
	{
		vec3_t other_fwd = { 0 };
		const float deflect_speed = 200.0f;

		AngleVectors(other->client->ps.viewangles, other_fwd, NULL, NULL);

		saberent->s.pos.trDelta[0] = other_fwd[0] * deflect_speed;
		saberent->s.pos.trDelta[1] = other_fwd[1] * deflect_speed;
		saberent->s.pos.trDelta[2] = other_fwd[2] * deflect_speed;
	}

	trap->LinkEntity((sharedEntity_t*)saberent);
}

//sort of a silly macro I guess. But if I change anything in here I'll probably want it to be everywhere.
#define SABERINVALID (!saberent || !saberOwner || !other || !saberent->inuse || !saberOwner->inuse || !other->inuse || !saberOwner->client || !other->client || !saberOwner->client->ps.saberEntityNum || saberOwner->client->ps.saberLockTime > (level.time-100))

void WP_SaberRemoveG2Model(gentity_t* saberent)
{
	if (saberent->ghoul2)
	{
		trap->G2API_RemoveGhoul2Models(&saberent->ghoul2);
	}
}

void WP_SaberAddG2Model(gentity_t* saberent, const char* saber_model, const qhandle_t saber_skin)
{
	WP_SaberRemoveG2Model(saberent);
	if (saber_model && saber_model[0])
	{
		saberent->s.modelIndex = G_ModelIndex(saber_model);
	}
	else
	{
		saberent->s.modelIndex = G_ModelIndex(DEFAULT_SABER_MODEL);
	}
	//FIXME: use customSkin?
	trap->G2API_InitGhoul2Model(&saberent->ghoul2, saber_model, saberent->s.modelIndex, saber_skin, 0, 0, 0);
}

// (2026-12-23) SP's grace time (its WP_SaberDisarmed): whoever is worn out keeps his saber the first time, that only starts
// the clock (10 s on g_npcspskill 0, else 8 s). Worn out again after it ran out, and before the same time has gone by once
// more, he loses it. qtrue: he keeps it now. (MP started a clock that had run out again: nobody ever lost it.)
qboolean WP_SaberDisarmProtected(gentity_t* self)
{
	playerState_t* ps = &self->client->ps;
	const int protect_ms = g_npcspskill.integer <= 0 ? 10000 : 8000;

	if (!ps->saberDisarmProtectTime || level.time - ps->saberDisarmProtectTime > protect_ms
		|| ps->saberDisarmProtectTime - level.time > protect_ms) // (from before a restart of the map)
	{
		ps->saberDisarmProtectTime = level.time + protect_ms;
	}
	if (ps->saberDisarmProtectTime > level.time)
	{
		self->client->pers.cmd.buttons &= ~BUTTON_ATTACK; // no strike at once
		return qtrue;
	}
	ps->saberDisarmProtectTime = 0; // the next time starts it anew
	return qfalse;
}

qboolean WP_SaberDisarmed(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity)
{
	if (!saberent || !saber_owner ||
		!saberent->inuse || !saber_owner->inuse ||
		!saber_owner->client)
	{
		return qfalse;
	}

	// Saber entity index 0 is valid, so check < 0 for invalid
	if (saber_owner->client->ps.saberEntityNum < 0)
	{
		return qfalse;
	}

	// Must have a recently updated saber base
	if (level.time - saber_owner->client->lastSaberStorageTime > 150)
	{
		return qfalse;
	}

	// Recently in saberlock? Don't disarm.
	if (saber_owner->client->ps.saberLockTime > level.time - 100)
	{
		return qfalse;
	}

	// Not disarmable at all
	if (saber_owner->client->saber[0].saberFlags & SFL_NOT_DISARMABLE)
	{
		return qfalse;
	}

	// If velocity is zero, don't bother
	if (VectorCompare(velocity, vec3_origin))
	{
		return qfalse;
	}

	if (!G_IsMission() && saber_owner->s.eType != ET_NPC)
	{// outside Missions players and bots keep the saber here, as before
		saber_owner->client->pers.cmd.buttons &= ~BUTTON_ATTACK;
		return qtrue;
	}
	if (WP_SaberDisarmProtected(saber_owner))
	{
		return qtrue;
	}
	return WP_saberKnockOutOfHand(saberent, saber_owner, velocity);
}

//Make the saber go flying directly out of the owner's hand in the specified direction
qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity)
{
	if (!saberent || !saber_owner ||
		!saberent->inuse || !saber_owner->inuse ||
		!saber_owner->client)
	{
		return qfalse;
	}

	if (!saber_owner->client->ps.saberEntityNum)
	{
		//already gone
		return qfalse;
	}

	if (level.time - saber_owner->client->lastSaberStorageTime > 50)
	{
		//must have a reasonably updated saber base pos
		return qfalse;
	}

	if (saber_owner->client->ps.saberLockTime > level.time - 100)
	{
		return qfalse;
	}
	if (saber_owner->client->saber[0].saberFlags & SFL_NOT_DISARMABLE)
	{
		return qfalse;
	}

	saber_owner->client->ps.saberInFlight = qtrue;
	saber_owner->client->ps.saberEntityState = 1;

	saberent->s.saberInFlight = qfalse; //qtrue;

	saberent->s.pos.trType = TR_LINEAR;
	saberent->s.eType = ET_GENERAL;
	saberent->s.eFlags = 0;

	WP_SaberAddG2Model(saberent, saber_owner->client->saber[0].model, saber_owner->client->saber[0].skin);

	saberent->s.modelGhoul2 = 127;

	saberent->parent = saber_owner;

	saberent->damage = SABER_THROWN_HIT_DAMAGE;
	saberent->methodOfDeath = MOD_SABER;
	saberent->splashMethodOfDeath = MOD_SABER;
	saberent->s.solid = 2;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	saberent->genericValue5 = 0;

	VectorSet(saberent->r.mins, -24.0f, -24.0f, -8.0f);
	VectorSet(saberent->r.maxs, 24.0f, 24.0f, 8.0f);

	saberent->s.genericenemyindex = saber_owner->s.number + 1024;
	saberent->s.weapon = WP_SABER;

	saberent->genericValue5 = 0;

	G_SetOrigin(saberent, saber_owner->client->lastSaberBase_Always); //use this as opposed to the right hand bolt,
	//because I don't want to risk reconstructing the skel again to get it here. And it isn't worth storing.
	WP_saberKnockDown(saberent, saber_owner, saber_owner);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
	saber_owner->client->ps.ManualBlockingFlags &= ~(1 << MBF_BLOCKWALKING);
	saber_owner->client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
	saber_owner->client->ps.ManualBlockingTime = 0; //Blocking time 1 on
	saber_owner->client->ps.ManualMBlockingTime = 0;
	VectorCopy(velocity, saberent->s.pos.trDelta); //override the velocity on the knocked away saber.

	//don't pull it back on the next frame
	if (saber_owner->client && level.time - saber_owner->client->saberKnockedTime <= MAX_LEAVE_TIME)
	{
		saber_owner->client->pers.cmd.buttons &= ~BUTTON_ATTACK;
	}

	WP_BlockPointsRegenerate(saber_owner, BLOCKPOINTS_FATIGUE); //BP Reward blocker

	return qtrue;
}

// SET_SABER_ORIGIN on an NPC (SP's WP_SetSaberOrigin): his saber leaves the hand and drops at this place - the saber
// on the floor of a cutscene. It lies as one knocked out of his hand: he gets it back after a moment (DownedSaberThink)
// unless the script also set SET_NO_SABER_RETURN. One that already lies somewhere is moved there
void WP_SetSaberOriginNPC(gentity_t* self, vec3_t new_org)
{
	gentity_t* saberent;

	if (!self || !self->client || self->s.eType != ET_NPC)
	{
		return;
	}
	if (self->client->ps.saberEntityNum > 0 && self->client->ps.saberEntityNum < ENTITYNUM_WORLD)
	{
		if (self->client->ps.saberInFlight)
		{// thrown and on its way
			return;
		}
		saberent = &g_entities[self->client->ps.saberEntityNum];
		// WP_saberKnockOutOfHand starts it at the blade's last stored place and wants that one fresh; the place is set below
		self->client->lastSaberStorageTime = level.time;
		if (!WP_saberKnockOutOfHand(saberent, self, vec3_origin))
		{
			return;
		}
	}
	else
	{
		saberent = &g_entities[self->client->saberStoredIndex];
		if (!self->client->saberStoredIndex || !saberent->inuse || saberent->think != DownedSaberThink)
		{// he has no saber, or it is not lying around
			return;
		}
	}
	G_SetOrigin(saberent, new_org);
	saberent->s.pos.trType = TR_GRAVITY; // falls to the floor from there
	saberent->s.pos.trTime = level.time;
	trap->LinkEntity((sharedEntity_t*)saberent);
}

//Knock the saber out of the hands of saberOwner using the net momentum between saberOwner and others net momentum
qboolean WP_ButterFingers(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other, const trace_t* tr)
{
	vec3_t svelocity = { 0 }, ovelocity = { 0 };
	vec3_t sswing = { 0 }, oswing = { 0 };
	vec3_t dir = { 0 };

	VectorClear(svelocity);
	VectorClear(ovelocity);
	VectorClear(sswing);
	VectorClear(oswing);

	if (!saber_owner->client->olderIsValid || level.time - saber_owner->client->lastSaberStorageTime >= 200
		|| !saber_owner->client->ps.saberEntityNum || saber_owner->client->ps.saberInFlight)
	{
		//old or bad saberOwner data or you don't have a saber in your hand.  We're kind of screwed so just return.
		return qfalse;
	}
	VectorSubtract(saber_owner->client->lastSaberBase_Always, saber_owner->client->olderSaberBase, sswing);
	VectorAdd(saber_owner->client->ps.velocity, sswing, sswing);

	if (other && other->client && other->inuse)
	{
		if (other->client->olderIsValid && level.time - other->client->lastSaberStorageTime >= 200
			&& other->client->ps.saberEntityNum && !other->client->ps.saberInFlight)
		{
			VectorSubtract(other->client->lastSaberBase_Always, other->client->olderSaberBase, oswing);
			VectorCopy(other->client->ps.velocity, ovelocity);
			VectorAdd(ovelocity, oswing, oswing);
		}
		else if (other->client->ps.velocity)
		{
			VectorCopy(other->client->ps.velocity, oswing);
		}
	}
	else
	{
		//No useable client data....ok  Let's try just bouncing off of the impact surface then.
		//scale things back a bit for realism.
		VectorScale(sswing, SABER_ELASTIC_RATIO, sswing);

		if (DotProduct(tr->plane.normal, sswing) > 0)
		{
			//weird impact as the saber is moving away from the impact plane.  Oh well.
			VectorScale(tr->plane.normal, -VectorLength(sswing), oswing);
		}
		else
		{
			VectorScale(tr->plane.normal, VectorLength(sswing), oswing);
		}
	}

	if (DotProduct(sswing, oswing) > 0)
	{
		VectorSubtract(oswing, sswing, dir);
	}
	else
	{
		VectorAdd(oswing, sswing, dir);
	}
	//don't pull it back on the next frame
	if (level.time - saber_owner->client->saberKnockedTime <= MAX_LEAVE_TIME)
	{
		saber_owner->client->buttons &= ~BUTTON_ATTACK;
	}

	return WP_saberKnockOutOfHand(saberent, saber_owner, dir);
}

extern qboolean BG_InExtraDefenseSaberMove(int move);

//Called upon an enemy actually slashing into a thrown saber
qboolean WP_saberCheckKnockdown_Smashed(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other,
	const int damage)
{
	if (SABERINVALID)
	{
		return qfalse;
	}

	if (!saberOwner->client->ps.saberInFlight)
	{
		//can only do this if the saber is already actually in flight
		return qfalse;
	}

	if (other
		&& other->inuse
		&& other->client
		&& BG_InExtraDefenseSaberMove(other->client->ps.saberMove))
	{
		//make sure the blow was strong enough
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}

	if (damage > 10)
	{
		//make sure the blow was strong enough
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}
	return qtrue;
}

//Called upon blocking a thrown saber. If the throw level compared to the blocker's defense level
//is inferior, or equal and a random factor is met, then the saber will be tossed to the ground.
qboolean WP_saberCheckKnockdown_Thrown(gentity_t* saberent, gentity_t* saberOwner, const gentity_t* other)
{
	qboolean toss_it = qfalse;

	if (SABERINVALID)
	{
		return qfalse;
	}

	const int defen_level = other->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	const int throw_level = saberOwner->client->ps.fd.forcePowerLevel[FP_SABERTHROW];

	if (defen_level > throw_level)
	{
		toss_it = qtrue;
	}
	else if (defen_level == throw_level && Q_irand(1, 10) <= 4)
	{
		toss_it = qtrue;
	}

	if (toss_it)
	{
		WP_saberKnockDown(saberent, saberOwner, other);
		return qtrue;
	}

	return qfalse;
}

void WP_saberBackToOwner(gentity_t* saberent)
{
	gentity_t* saber_owner = &g_entities[saberent->r.ownerNum];
	vec3_t dir = { 0 };

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (!saber_owner->inuse ||
		!saber_owner->client ||
		saber_owner->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		MakeDeadSaber(saberent);
		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (!WP_SPSaberThrow(saber_owner))
	{// (SP: his hands are free, he can push, pull or kick while it comes back)
		saber_owner->client->ps.forceHandExtend = HANDEXTEND_SABERPULL;
	}

	if (saber_owner->health < 1 ||
		!saber_owner->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		if (saber_owner->client &&
			saber_owner->client->saber[0].soundOff)
		{
			G_Sound(saberent, CHAN_AUTO, saber_owner->client->saber[0].soundOff);
		}

		MakeDeadSaber(saberent);

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->r.contents = CONTENTS_LIGHTSABER;
		WP_SetSaberBoxSize(saberent);
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;
		WP_SaberRemoveG2Model(saberent);

		saber_owner->client->ps.saberInFlight = qfalse;
		saber_owner->client->ps.saberEntityState = 0;
		saber_owner->client->ps.saberThrowDelay = level.time + 500;
		saber_owner->client->ps.saberCanThrow = qfalse;

		return;
	}

	assert(saber_owner->client->ps.saberEntityNum == saberent->s.number ||
		saber_owner->client->saberStoredIndex == saberent->s.number);

	saber_owner->client->ps.saberEntityNum = saberent->s.number;
	saberent->r.contents = CONTENTS_LIGHTSABER;

	VectorSubtract(saberent->pos1, saberent->r.currentOrigin, dir);
	const float owner_len = VectorLength(dir);

	if (saberent->speed < level.time)
	{
		float base_speed = 0.0f;

		VectorNormalize(dir);

		WP_saberMoveBack(saberent);
		VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);

		// (Jace 2026-12-17) 700, slowing down to 100 for the last metre (WP_SaberReturnSpeed) - everyone the same, each frame
		base_speed = WP_SaberReturnSpeed(owner_len);
		saberent->speed = level.time;
		VectorScale(dir, base_speed, saberent->s.pos.trDelta);

		saberent->s.pos.trTime = level.time;
	}

	if (saber_owner->client->ps.saberEntityNum == saberent->s.number)
	{
		if (!(saber_owner->client->saber[0].saberFlags & SFL_RETURN_DAMAGE) ||
			saber_owner->client->ps.saberHolstered || saberent->s.saberHolstered)
		{
			saberent->s.saberInFlight = qfalse;
		}

		saberent->s.loopSound = saberent->s.saberHolstered ? 0 : saber_owner->client->saber[0].soundLoop;
		saberent->s.loopIsSoundset = qfalse;

		// SABER CATCH
		if (owner_len <= 32)
		{
			G_Sound(saberent, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));

			WP_SaberCaught(saber_owner, saberent);

			saberent->touch = WP_SaberGotHit;
			saberent->think = WP_SaberUpdateSelf;
			saberent->genericValue5 = 0;
			saberent->nextthink = level.time + 50;
			WP_SaberRemoveG2Model(saberent);
			return;
		}

		WP_saberMoveBack(saberent);
	}

	saberent->nextthink = level.time;
}

void thrownSaberBallistics(gentity_t* saberEnt, const gentity_t* saber_own, qboolean stuck);
static void WP_SaberThrowComeBack(gentity_t* saberent, gentity_t* saber_own);

void WP_thrownSaberTouch(gentity_t* saberent, gentity_t* other, const trace_t* trace)
{
	gentity_t* hit_ent = other;
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (other && other->s.number == saberent->r.ownerNum)
	{
		return;
	}
	if (saber_own->s.number < MAX_CLIENTS)
	{
		// they hear and see a player's thrown saber hit something (SP: WP_SaberImpact, 2026-12-24)
		AddSoundEvent(saber_own, saberent->r.currentOrigin, 128, AEL_DISCOVERED, qfalse, qfalse);
		AddSightEvent(saber_own, saberent->r.currentOrigin, 256, AEL_DISCOVERED, 50);
	}
	if (other &&
		g_saberscanstickinwall.integer && // SP's on/off for the wall stick
		!g_sabermustreturn.integer && // SP: no wall stick when the saber must return
		!(saber_own->r.svFlags & SVF_BOT) && // players' sabers only (this tested the world entity)
		other->s.number == ENTITYNUM_WORLD &&
		saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2) // SP: level 2 or more (2026-12-15)
	{
		// Reject floors and ceilings
		if (trace->plane.normal[2] >= 0.8f || trace->plane.normal[2] <= -0.8f)
		{
			// too horizontal to stick
		}
		else
		{
			// Blade direction is the UP vector, not forward
			vec3_t bladeDir = { 0 };
			AngleVectors(saberent->r.currentAngles, NULL, NULL, bladeDir);

			// Wall normal points OUT of the wall → invert it
			vec3_t wallInward = { 0 };
			VectorScale(trace->plane.normal, -1.0f, wallInward);

			// Blade must be pointing INTO the wall (SP's 0.35, 2026-12-15)
			if (DotProduct(bladeDir, wallInward) > 0.35f)
			{
				thrownSaberBallistics(saberent, saber_own, qtrue);
				return;
			}
		}
	}

	if (other && other->r.ownerNum < MAX_CLIENTS &&
		other->r.contents & CONTENTS_LIGHTSABER &&
		g_entities[other->r.ownerNum].client &&
		g_entities[other->r.ownerNum].inuse)
	{
		hit_ent = &g_entities[other->r.ownerNum];
	}

	//we'll skip the dist check, since we don't really care about that (we just hit it physically)
	void (*think_before)(gentity_t*) = saberent->think;
	WP_CheckThrownSaberDamaged(saberent, &g_entities[saberent->r.ownerNum], hit_ent, 256, 0, qtrue);
	if (WP_SaberStuckInBody(saberent) || saberent->think != think_before)
	{//the throw killed and the saber stuck in the body, or the hit already sent it down / back to its owner
		//(WP_CheckThrownSaberDamaged calls this again for that: no second knockdown)
		return;
	}
	VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);
	VectorCopy(saberent->r.currentAngles, saberent->s.apos.trBase);

	if (saber_own->r.svFlags & SVF_BOT && level.time - saber_own->client->saberKnockedTime > SABER_BOTRETRIEVE_DELAY)
	{
		WP_saberReactivate(saberent, saber_own);

		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_saberBackToOwner;
		saberent->speed = 0;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		saberent->r.contents = CONTENTS_LIGHTSABER;
	}
	else if (g_sabermustreturn.integer && !(saber_own->r.svFlags & SVF_BOT))
	{
		// SP g_sabermustreturn 1: a player's saber that hits a wall or another saber comes back instead of dropping
		WP_SaberThrowComeBack(saberent, saber_own);
	}
	else
	{
		WP_saberKnockDown(saberent, saber_own, saber_own);
	}
}

#define SABER_MAX_THROW_DISTANCE 1000

#define SABER_THROW_SP_DIST1	256.0f	// as far as saber throw 1 reaches in SP

// Send the thrown saber back to its owner's hand (as the bots' release below, without their retrieve delay).
// (Jace 2026-12-17, as MD9 SP WP_SaberReturn in its modes 1 and 2) with g_sabermustreturn 0 a player can't call his
// thrown saber back while his Force is under 5, his block points under 12, or he holds block: it flies on (and ends
// on the floor) until he can
static qboolean WP_SaberThrowCantComeBack(const gentity_t* saber_own)
{
	const playerState_t* ps = &saber_own->client->ps;

	if (g_sabermustreturn.integer || saber_own->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}
	return ps->fd.forcePower < 5 || ps->fd.blockPoints < 12
		|| ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK) ? qtrue : qfalse;
}

static void WP_SaberThrowComeBack(gentity_t* saberent, gentity_t* saber_own)
{
	if (WP_SaberThrowCantComeBack(saber_own))
	{
		return; // (it flies on)
	}
	saberent->s.eFlags &= ~EF_MISSILE_STICK;
	WP_saberReactivate(saberent, saber_own);
	saberent->touch = WP_SaberGotHit;
	saberent->think = WP_saberBackToOwner;
	saberent->speed = 0;
	saberent->genericValue5 = 0;
	saberent->nextthink = level.time;
	saberent->r.contents = CONTENTS_LIGHTSABER;
}

// DH 2026-11-01 (TFU: lift an enemy with grip, throw the saber into him): while my grip / grasp holds an enemy the
// thrown saber flies at his chest, not where the crosshair is (g_saberThrowGripAim 0 = old). dir_out = from -> chest
static qboolean WP_SaberThrowGripAim(const gentity_t* self, const vec3_t from, vec3_t dir_out)
{
	const gentity_t* target = NULL;
	vec3_t chest = { 0 }, dir = { 0 };

	if (!g_saberThrowGripAim.integer || !self->client)
	{
		return qfalse;
	}
	if (self->client->ps.fd.forcePowersActive & (1 << FP_GRIP)
		&& self->client->ps.fd.forceGripentity_num >= 0 && self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD)
	{
		target = &g_entities[self->client->ps.fd.forceGripentity_num];
	}
	else if (self->client->ps.fd.forcePowersActive & (1 << FP_GRASP)
		&& self->client->graspEntityNum > 0 && self->client->graspEntityNum <= ENTITYNUM_WORLD)
	{
		target = &g_entities[self->client->graspEntityNum - 1];
	}
	if (!target || target == self || !target->inuse || !target->client || target->health <= 0)
	{
		return qfalse;
	}
	VectorCopy(target->r.currentOrigin, chest);
	chest[2] += target->r.maxs[2] * 0.5f;
	VectorSubtract(chest, from, dir);
	if (VectorNormalize(dir) < 1.0f)
	{
		return qfalse;
	}
	VectorCopy(dir, dir_out);
	return qtrue;
}

// WP_SaberThrowShouldDrop (Jace 2026-12-17): a player's thrown saber flies by MP's own rules again (SP's flight,
// WP_SaberThrowSPFlight, is gone). Where it ends - let go, level 3 out of Force, as far as its level throws - with
// g_sabermustreturn 0 at saber throw 2 and 3 it falls to the ground, but only once it is past where saber throw 1
// turns back (256 from the eyes): closer, it comes back. Level 1 and g_sabermustreturn 1: it comes back. Players
// only - bots keep their own rules. The same in SJE + MD9, SP + MP.
static qboolean WP_SaberThrowShouldDrop(const gentity_t* saberent, const gentity_t* saber_own)
{
	vec3_t eye = { 0 };

	if (g_sabermustreturn.integer || !saber_own->client
		|| saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_2)
	{
		return qfalse;
	}
	VectorCopy(saber_own->client->ps.origin, eye);
	eye[2] += saber_own->client->ps.viewheight;
	return Distance(eye, saberent->r.currentOrigin) >= SABER_THROW_SP_DIST1 ? qtrue : qfalse;
}

// the end of a player's throw: it falls, or comes back to his hand (WP_SaberThrowShouldDrop)
static void WP_SaberThrowPlayerEnd(gentity_t* saberent, gentity_t* saber_own)
{
	if (WP_SaberThrowShouldDrop(saberent, saber_own))
	{
		G_RunObject(saberent);
		thrownSaberBallistics(saberent, saber_own, qfalse);
	}
	else
	{
		WP_SaberThrowComeBack(saberent, saber_own);
	}
}

static void WP_saberFirstThrown(gentity_t* saberent)
{
	vec3_t v_sub = { 0 };
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (saberent->r.ownerNum == ENTITYNUM_NONE)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (!saber_own ||
		!saber_own->inuse ||
		!saber_own->client ||
		saber_own->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		MakeDeadSaber(saberent);

		saberent->think = G_FreeEntity;
		saberent->nextthink = level.time;
		return;
	}

	if (saber_own->health < 1 || !saber_own->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		//He's dead, just go back to our normal saber status
		saberent->touch = WP_SaberGotHit;
		saberent->think = WP_SaberUpdateSelf;
		saberent->genericValue5 = 0;
		saberent->nextthink = level.time;

		if (saber_own->client &&
			saber_own->client->saber[0].soundOff)
		{
			G_Sound(saberent, CHAN_AUTO, saber_own->client->saber[0].soundOff);
		}
		MakeDeadSaber(saberent);

		saberent->r.svFlags |= SVF_NOCLIENT;
		saberent->r.contents = CONTENTS_LIGHTSABER;
		WP_SetSaberBoxSize(saberent);
		saberent->s.loopSound = 0;
		saberent->s.loopIsSoundset = qfalse;
		WP_SaberRemoveG2Model(saberent);

		saber_own->client->ps.saberInFlight = qfalse;
		saber_own->client->ps.saberEntityState = 0;
		saber_own->client->ps.saberThrowDelay = level.time + 500;
		saber_own->client->ps.saberCanThrow = qfalse;

		return;
	}

	if (BG_HasYsalamiri(level.gametype, &saber_own->client->ps))
	{
		thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (!BG_CanUseFPNow(level.gametype, &saber_own->client->ps, level.time, FP_SABERTHROW))
	{
		thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	VectorSubtract(saber_own->client->ps.origin, saberent->r.currentOrigin, v_sub);
	const float v_len = VectorLength(v_sub);

	if (v_len >= 300 && saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] == FORCE_LEVEL_1)
	{
		if (!(saber_own->r.svFlags & SVF_BOT))
		{
			// saber throw level 1 at its full distance: a player's comes back (as SP)
			WP_SaberThrowComeBack(saberent, saber_own);
			goto runMin;
		}
		thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (v_len >= SABER_MAX_THROW_DISTANCE * saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW])
	{
		if (!(saber_own->r.svFlags & SVF_BOT))
		{
			WP_SaberThrowPlayerEnd(saberent, saber_own); // as far as its level throws: falls or comes back (2026-12-17)
			goto runMin;
		}
		thrownSaberBallistics(saberent, saber_own, qfalse);
		goto runMin;
	}

	if (!(saber_own->client->pers.cmd.buttons & BUTTON_ALT_ATTACK) && !(saber_own->r.svFlags & SVF_BOT))
	{
		// a player let go: falls or comes back (WP_SaberThrowShouldDrop, 2026-12-17)
		WP_SaberThrowPlayerEnd(saberent, saber_own);
		goto runMin;
	}
	if (!(saber_own->client->pers.cmd.buttons & BUTTON_ALT_ATTACK))
	{
		//we want to pull the saber back.
		if (saber_own->r.svFlags & SVF_BOT)
		{
			saberent->s.eFlags &= ~EF_MISSILE_STICK;

			WP_saberReactivate(saberent, saber_own);

			saberent->touch = WP_SaberGotHit;

			if (level.time - saber_own->client->saberKnockedTime > SABER_BOTRETRIEVE_DELAY)
			{
				saberent->think = WP_saberBackToOwner;
			}
			else
			{
				G_RunObject(saberent);
				thrownSaberBallistics(saberent, saber_own, qfalse);
			}
			saberent->speed = 0;
			saberent->genericValue5 = 0;
			saberent->nextthink = level.time;

			saberent->r.contents = CONTENTS_LIGHTSABER;
		}
	}

	if (saber_own->client->ps.fd.forcePowerDebounce[FP_SABERTHROW] < level.time
		&& saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
	{
		// the flight at level 3 costs. SP: a point every 100 ms, as long as he has 10; MP: 2 a second, to the last one
		const qboolean sp = WP_SPSaberThrow(saber_own);
		playerState_t* ps = &saber_own->client->ps;
		qboolean spent = sp && ps->fd.forcePower < 10 ? qtrue : qfalse;

		if (!spent)
		{
			WP_ForcePowerDrain(ps, FP_SABERTHROW, sp ? 1 : 2);
			spent = !sp && ps->fd.forcePower < 1 ? qtrue : qfalse;
		}
		ps->fd.forcePowerDebounce[FP_SABERTHROW] = level.time + (sp ? 99 : 1000);

		if (spent && !(saber_own->r.svFlags & SVF_BOT))
		{
			// a player's throw out of Force: falls or comes back (WP_SaberThrowShouldDrop, 2026-12-17)
			WP_SaberThrowPlayerEnd(saberent, saber_own);
			goto runMin;
		}
	}

	// we don't want to have any physical control over the thrown saber's path. basejka code.
	//bots need this!
	if (saber_own->r.svFlags & SVF_BOT && saberent->speed < level.time)
	{
		vec3_t fwd = { 0 }, trace_from = { 0 }, trace_to = { 0 }, dir = { 0 };
		trace_t tr = { 0 };

		AngleVectors(saber_own->client->ps.viewangles, fwd, 0, 0);

		VectorCopy(saber_own->client->ps.origin, trace_from);
		trace_from[2] += saber_own->client->ps.viewheight;

		VectorCopy(trace_from, trace_to);
		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			trace_to[0] += fwd[0] * 300;
			trace_to[1] += fwd[1] * 300;
			trace_to[2] += fwd[2] * 300;
		}
		else
		{
			//
		}

		if (level.time > SABER_BOTRETRIEVE_DELAY)
		{
			WP_saberMoveBack(saberent);
		}

		VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);

		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			//if highest saber throw rank, we can direct the saber toward players directly by looking at them
			trap->Trace(&tr, trace_from, NULL, NULL, trace_to, saber_own->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		}
		else
		{
			trap->Trace(&tr, trace_from, NULL, NULL, trace_to, saber_own->s.number, MASK_SOLID, qfalse, 0, 0);
		}

		VectorSubtract(tr.endpos, saberent->r.currentOrigin, dir);

		VectorNormalize(dir);

		VectorScale(dir, 500, saberent->s.pos.trDelta);
		saberent->s.pos.trTime = level.time;

		if (saber_own->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3)
		{
			//we'll treat them to a quicker update rate if their throw rank is high enough
			saberent->speed = level.time + 300;
		}
		else
		{
			saberent->speed = level.time + 400;
		}
	}
	// holding an enemy with grip / grasp: the thrown saber keeps flying into him while he is lifted (DH 2026-11-01)
	if (!(saber_own->r.svFlags & SVF_BOT) && saberent->think == WP_saberFirstThrown
		&& saberent->s.pos.trType == TR_LINEAR && !(saberent->s.eFlags & EF_MISSILE_STICK))
	{
		vec3_t aim = { 0 };
		if (WP_SaberThrowGripAim(saber_own, saberent->r.currentOrigin, aim))
		{
			float speed = VectorLength(saberent->s.pos.trDelta);
			if (speed < 400.0f)
			{
				speed = 400.0f;
			}
			VectorCopy(saberent->r.currentOrigin, saberent->s.pos.trBase);
			VectorScale(aim, speed, saberent->s.pos.trDelta);
			// 2026-12-22: from here on since the last frame. With level.time it was where it is now, in every frame: the saber
			// hung in the air beside the hand and never came to the one he holds
			saberent->s.pos.trTime = level.previousTime;
		}
	}
runMin:
	G_RunObject(saberent);
}

void UpdateClientRenderBolts(gentity_t* self, vec3_t render_origin, vec3_t render_angles)
{
	mdxaBone_t boltMatrix = { 0 };
	renderInfo_t* ri = &self->client->renderInfo;

	if (!self->ghoul2)
	{
		VectorCopy(self->client->ps.origin, ri->headPoint);
		VectorCopy(self->client->ps.origin, ri->handRPoint);
		VectorCopy(self->client->ps.origin, ri->handLPoint);
		VectorCopy(self->client->ps.origin, ri->torsoPoint);
		VectorCopy(self->client->ps.origin, ri->crotchPoint);
		VectorCopy(self->client->ps.origin, ri->footRPoint);
		VectorCopy(self->client->ps.origin, ri->footLPoint);
	}
	else
	{
		//head
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->headBolt, &boltMatrix, render_angles, render_origin, level.time,
			NULL, self->modelScale);
		ri->headPoint[0] = boltMatrix.matrix[0][3];
		ri->headPoint[1] = boltMatrix.matrix[1][3];
		ri->headPoint[2] = boltMatrix.matrix[2][3];

		//right hand
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->handRPoint[0] = boltMatrix.matrix[0][3];
		ri->handRPoint[1] = boltMatrix.matrix[1][3];
		ri->handRPoint[2] = boltMatrix.matrix[2][3];

		//left hand
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handLBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->handLPoint[0] = boltMatrix.matrix[0][3];
		ri->handLPoint[1] = boltMatrix.matrix[1][3];
		ri->handLPoint[2] = boltMatrix.matrix[2][3];

		//chest
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->torsoBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->torsoPoint[0] = boltMatrix.matrix[0][3];
		ri->torsoPoint[1] = boltMatrix.matrix[1][3];
		ri->torsoPoint[2] = boltMatrix.matrix[2][3];

		//crotch
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->crotchBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->crotchPoint[0] = boltMatrix.matrix[0][3];
		ri->crotchPoint[1] = boltMatrix.matrix[1][3];
		ri->crotchPoint[2] = boltMatrix.matrix[2][3];

		//right foot
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footRBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->footRPoint[0] = boltMatrix.matrix[0][3];
		ri->footRPoint[1] = boltMatrix.matrix[1][3];
		ri->footRPoint[2] = boltMatrix.matrix[2][3];

		//left foot
		trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footLBolt, &boltMatrix, render_angles, render_origin,
			level.time,
			NULL, self->modelScale);
		ri->footLPoint[0] = boltMatrix.matrix[0][3];
		ri->footLPoint[1] = boltMatrix.matrix[1][3];
		ri->footLPoint[2] = boltMatrix.matrix[2][3];
	}

	self->client->renderInfo.boltValidityTime = level.time;
}

static void UpdateClientRenderinfo(gentity_t* self, vec3_t render_origin, vec3_t render_angles)
{
	renderInfo_t* ri = &self->client->renderInfo;
	if (ri->mPCalcTime < level.time)
	{
		//We're just going to give rough estimates on most of this stuff,
		//it's not like most of it matters.

		if (self->ghoul2 &&
			self->ghoul2 != ri->lastG2)
		{
			//the g2 instance changed, so update all the bolts.
			//rwwFIXMEFIXME: Base on skeleton used? Assuming humanoid currently.
			ri->lastG2 = self->ghoul2;

			if (BG_AnimSetIsHumanoidLike(self->localAnimIndex))
			{
				ri->headBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*head_eyes");
				ri->handRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_hand");
				ri->handLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
				ri->torsoBolt = trap->G2API_AddBolt(self->ghoul2, 0, "thoracic");
				ri->crotchBolt = trap->G2API_AddBolt(self->ghoul2, 0, "pelvis");
				ri->footRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_leg_foot");
				ri->footLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_leg_foot");
				ri->motionBolt = trap->G2API_AddBolt(self->ghoul2, 0, "Motion");
				ri->elbowLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_arm_elbow");
				ri->elbowRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_arm_elbow");
				ri->kneeRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*hips_r_knee");
			}
			else
			{
				ri->headBolt = -1;
				ri->handRBolt = -1;
				ri->handLBolt = -1;
				ri->torsoBolt = -1;
				ri->crotchBolt = -1;
				ri->footRBolt = -1;
				ri->footLBolt = -1;
				ri->motionBolt = -1;
				ri->elbowLBolt = -1;
				ri->elbowRBolt = -1;
				ri->kneeRBolt = -1;
			}

			ri->lastG2 = self->ghoul2;
		}

		VectorCopy(self->client->ps.viewangles, self->client->renderInfo.eyeAngles);

		//we'll just say the legs/torso are whatever the first frame of our current anim is.
		ri->torsoFrame = G_EntAnims(self)[self->client->ps.torsoAnim].firstFrame;
		ri->legsFrame = G_EntAnims(self)[self->client->ps.legsAnim].firstFrame;
		if (g_debugServerSkel.integer)
		{
			//Alright, I was doing this, but it's just too slow to do every frame.
			//From now on if we want this data to be valid we're going to have to make a verify call for it before
			//accessing it. I'm only doing this now if we want to debug the server skel by drawing lines from bolt
			//positions every frame.
			mdxaBone_t boltMatrix = { 0 };

			if (!self->ghoul2)
			{
				VectorCopy(self->client->ps.origin, ri->headPoint);
				VectorCopy(self->client->ps.origin, ri->handRPoint);
				VectorCopy(self->client->ps.origin, ri->handLPoint);
				VectorCopy(self->client->ps.origin, ri->torsoPoint);
				VectorCopy(self->client->ps.origin, ri->crotchPoint);
				VectorCopy(self->client->ps.origin, ri->footRPoint);
				VectorCopy(self->client->ps.origin, ri->footLPoint);
			}
			else
			{
				//head
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->headBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->headPoint[0] = boltMatrix.matrix[0][3];
				ri->headPoint[1] = boltMatrix.matrix[1][3];
				ri->headPoint[2] = boltMatrix.matrix[2][3];

				//right hand
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->handRPoint[0] = boltMatrix.matrix[0][3];
				ri->handRPoint[1] = boltMatrix.matrix[1][3];
				ri->handRPoint[2] = boltMatrix.matrix[2][3];

				//left hand
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handLBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->handLPoint[0] = boltMatrix.matrix[0][3];
				ri->handLPoint[1] = boltMatrix.matrix[1][3];
				ri->handLPoint[2] = boltMatrix.matrix[2][3];

				//chest
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->torsoBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->torsoPoint[0] = boltMatrix.matrix[0][3];
				ri->torsoPoint[1] = boltMatrix.matrix[1][3];
				ri->torsoPoint[2] = boltMatrix.matrix[2][3];

				//crotch
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->crotchBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->crotchPoint[0] = boltMatrix.matrix[0][3];
				ri->crotchPoint[1] = boltMatrix.matrix[1][3];
				ri->crotchPoint[2] = boltMatrix.matrix[2][3];

				//right foot
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footRBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->footRPoint[0] = boltMatrix.matrix[0][3];
				ri->footRPoint[1] = boltMatrix.matrix[1][3];
				ri->footRPoint[2] = boltMatrix.matrix[2][3];

				//left foot
				trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->footLBolt, &boltMatrix, render_angles, render_origin,
					level.time, NULL, self->modelScale);
				ri->footLPoint[0] = boltMatrix.matrix[0][3];
				ri->footLPoint[1] = boltMatrix.matrix[1][3];
				ri->footLPoint[2] = boltMatrix.matrix[2][3];
			}

			//Now draw the skel for debug
			G_TestLine(ri->headPoint, ri->torsoPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->handRPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->handLPoint, 0x000000ff, 50);
			G_TestLine(ri->torsoPoint, ri->crotchPoint, 0x000000ff, 50);
			G_TestLine(ri->crotchPoint, ri->footRPoint, 0x000000ff, 50);
			G_TestLine(ri->crotchPoint, ri->footLPoint, 0x000000ff, 50);
		}

		//muzzle point calc (we are going to be cheap here)
		VectorCopy(ri->muzzlePoint, ri->muzzlePointOld);
		VectorCopy(self->client->ps.origin, ri->muzzlePoint);
		VectorCopy(ri->muzzleDir, ri->muzzleDirOld);
		AngleVectors(self->client->ps.viewangles, ri->muzzleDir, 0, 0);
		ri->mPCalcTime = level.time;

		VectorCopy(self->client->ps.origin, ri->eyePoint);
		ri->eyePoint[2] += self->client->ps.viewheight;
	}
}

static void G_PunchSomeMofos(gentity_t* ent)
{
	trace_t tr = { 0 };
	const renderInfo_t* ri = &ent->client->renderInfo;
	int boltIndex = 0;

	if (ent->client->ps.torsoAnim == BOTH_MELEE1 ||
		ent->client->ps.torsoAnim == BOTH_MELEE3 ||
		ent->client->ps.torsoAnim == BOTH_MELEE_L ||
		ent->client->ps.torsoAnim == BOTH_MELEE_R)
	{
		boltIndex = ri->handLBolt;
	}
	else
	{
		boltIndex = ri->handRBolt;
	}

	if (boltIndex != -1)
	{
		vec3_t hand = { 0 };
		vec3_t maxs = { 0 };
		vec3_t mins = { 0 };
		//safety check, this shouldn't ever not be valid
		G_GetBoltPosition(ent, boltIndex, hand, 0);

		//Set bbox size
		VectorSet(maxs, 6, 6, 6);
		VectorScale(maxs, -1, mins);

		trap->Trace(&tr, ent->client->ps.origin, mins, maxs, hand, ent->s.number, MASK_SHOT, qfalse,
			G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
			g_g2TraceLod.integer);

		if (tr.fraction != 1)
		{
			//hit something
			vec3_t forward = { 0 };
			gentity_t* tr_ent = &g_entities[tr.entityNum];

			VectorSubtract(hand, ent->client->ps.origin, forward);
			VectorNormalize(forward);

			//Prevent punches from hitting the same entity more than once
			if (ent->client->jediKickTime > level.time)
			{
				if (tr.entityNum == ent->client->jediKickIndex)
				{
					//we are hitting the same ent we last hit in this same anim, don't hit it again
					return;
				}
			}
			ent->client->jediKickIndex = tr.entityNum;
			ent->client->jediKickTime = level.time + ent->client->ps.torsoTimer;

			G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

			if (tr_ent->takedamage && tr_ent->client)
			{
				//special duel checks
				if (tr_ent->client->ps.duelInProgress &&
					tr_ent->client->ps.duelIndex != ent->s.number)
				{
					return;
				}

				if (ent->client &&
					ent->client->ps.duelInProgress &&
					ent->client->ps.duelIndex != tr_ent->s.number)
				{
					return;
				}

				tr_ent->client->ps.otherKiller = ent->s.number;
				tr_ent->client->ps.otherKillerDebounceTime = level.time + 10000;
				tr_ent->client->ps.otherKillerTime = level.time + 10000;
				tr_ent->client->otherKillerMOD = MOD_MELEE;
				tr_ent->client->otherKillerVehWeapon = 0;
				tr_ent->client->otherKillerWeaponType = WP_NONE;
			}

			if (tr_ent->takedamage)
			{
				//damage them, do more damage if we're in the second right hook
				int dmg = MELEE_SWING1_DAMAGE;

				if (ent->client && ent->client->ps.torsoAnim == BOTH_MELEE2)
				{
					//do a tad bit more damage on the second swing
					dmg = MELEE_SWING2_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_GRAN)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_CHEWIE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_WOOKIE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_WOOKIEMELEE)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_SBD)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_WOOKIE_SLAP)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_MELEEUP)
				{
					//do a tad bit more damage IF WOOKIE CLASS // SERENITY
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}

				if (G_HeavyMelee(ent))
				{
					//2x damage for heavy melee class
					dmg *= 2;
				}

				G_Damage(tr_ent, ent, ent, forward, tr.endpos, dmg, DAMAGE_NO_ARMOR, MOD_MELEE);
			}
		}
	}
}

static QINLINE qboolean G_PrettyCloseIGuess(float a, const float b, const float tolerance)
{
	if (a - b < tolerance &&
		a - b > -tolerance)
	{
		return qtrue;
	}

	return qfalse;
}

static void G_GrabSomeMofos(gentity_t* self)
{
	renderInfo_t* ri = &self->client->renderInfo;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t flatAng = { 0 };
	vec3_t pos = { 0 };
	vec3_t grabMins = { 0 }, grabMaxs = { 0 };
	trace_t trace = { 0 };

	if (!self->ghoul2 || ri->handRBolt == -1)
	{ //no good
		return;
	}

	VectorSet(flatAng, 0.0f, self->client->ps.viewangles[1], 0.0f);
	trap->G2API_GetBoltMatrix(self->ghoul2, 0, ri->handRBolt, &boltMatrix, flatAng, self->client->ps.origin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, pos);

	VectorSet(grabMins, -4.0f, -4.0f, -4.0f);
	VectorSet(grabMaxs, 4.0f, 4.0f, 4.0f);

	//trace from my origin to my hand, if we hit anyone then get 'em
	trap->Trace(&trace, self->client->ps.origin, grabMins, grabMaxs, pos, self->s.number, MASK_SHOT, qfalse, G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES, g_g2TraceLod.integer);

	if (trace.fraction != 1.0f && trace.entityNum < ENTITYNUM_WORLD)
	{
		gentity_t* grabbed = &g_entities[trace.entityNum];

		if (grabbed->inuse && (grabbed->s.eType == ET_PLAYER || grabbed->s.eType == ET_NPC) &&
			grabbed->client && grabbed->health > 0 &&
			G_CanBeEnemy(self, grabbed) &&
			G_PrettyCloseIGuess(grabbed->client->ps.origin[2], self->client->ps.origin[2], 4.0f) &&
			(!BG_InGrappleMove(grabbed->client->ps.torsoAnim) || grabbed->client->ps.torsoAnim == BOTH_KYLE_GRAB) &&
			(!BG_InGrappleMove(grabbed->client->ps.legsAnim) || grabbed->client->ps.legsAnim == BOTH_KYLE_GRAB))
		{ //grabbed an active player/npc
			int tortureAnim = -1;
			int correspondingAnim = -1;

			if (self->client->pers.cmd.forwardmove > 0)
			{ //punch grab
				tortureAnim = BOTH_KYLE_PA_1;
				correspondingAnim = BOTH_PLAYER_PA_1;
			}
			else if (self->client->pers.cmd.forwardmove < 0)
			{ //knee-throw
				tortureAnim = BOTH_KYLE_PA_2;
				correspondingAnim = BOTH_PLAYER_PA_2;
			}
			else
			{ //head lock
				tortureAnim = BOTH_KYLE_PA_3;
				correspondingAnim = BOTH_PLAYER_PA_3;
			}

			if (tortureAnim == -1 || correspondingAnim == -1)
			{
				if (self->client->ps.torsoTimer < 300 && !self->client->grappleState)
				{ //you failed to grab anyone, play the "failed to grab" anim
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
					{ //providing the anim set succeeded..
						self->client->ps.weaponTime = self->client->ps.torsoTimer;
					}
				}
				return;
			}

			self->client->grappleIndex = grabbed->s.number;
			self->client->grappleState = 1;

			grabbed->client->grappleIndex = self->s.number;
			grabbed->client->grappleState = 20;

			//time to crack some heads
			G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, tortureAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			if (self->client->ps.torsoAnim == tortureAnim)
			{ //providing the anim set succeeded..
				self->client->ps.weaponTime = self->client->ps.torsoTimer;
			}

			G_SetAnim(grabbed, &grabbed->client->pers.cmd, SETANIM_BOTH, correspondingAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			if (grabbed->client->ps.torsoAnim == correspondingAnim)
			{ //providing the anim set succeeded..
				if (grabbed->client->ps.weapon == WP_SABER)
				{ //turn it off
					if (!BG_SabersOff(&grabbed->client->ps))
					{
						grabbed->client->ps.saberHolstered = 2;
						if (grabbed->client->saber[0].soundOff)
						{
							G_Sound(grabbed, CHAN_AUTO, grabbed->client->saber[0].soundOff);
						}
						if (grabbed->client->saber[1].soundOff &&
							grabbed->client->saber[1].model[0])
						{
							G_Sound(grabbed, CHAN_AUTO, grabbed->client->saber[1].soundOff);
						}
					}
				}
				if (grabbed->client->ps.torsoTimer < self->client->ps.torsoTimer)
				{ //make sure they stay in the anim at least as long as the grabber
					grabbed->client->ps.torsoTimer = self->client->ps.torsoTimer;
				}
				grabbed->client->ps.weaponTime = grabbed->client->ps.torsoTimer;
			}
		}
	}

	if (self->client->ps.torsoTimer < 300 && !self->client->grappleState)
	{ //you failed to grab anyone, play the "failed to grab" anim
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
		{ //providing the anim set succeeded..
			self->client->ps.weaponTime = self->client->ps.torsoTimer;
		}
	}
}

extern void G_LimbSaberSweep(const gentity_t* owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old, float dt);

// SP's WP_SaberDamageTrace: an enemy who stands nearer than the hilt of his first saber is pushed away. A player is pushed only
// by a Desann, a Vader, a Sith Lord, a Grogu or a Luke.
// blade_origin: where WP_SaberPositionUpdate puts him for his blade
static void WP_SaberPushAway(gentity_t* self, const vec3_t blade_origin)
{
	const saberInfo_t* saber = &self->client->saber[0];
	const int torso = self->client->ps.torsoAnim;
	const int move = self->client->ps.saberMove;
	const int npc_class = self->client->NPC_class;
	const int msec = level.time - saber->blade[0].storageTime;
	vec3_t hilt = { 0 };
	vec3_t dir = { 0 };
	trace_t tr = { 0 };

	if (msec <= 0 || msec > 100 // (his blade has just lit up)
		|| self->health <= 0 || self->client->ps.saberLockTime > level.time || G_InCinematicSaberAnim(self)
		|| torso == BOTH_A7_HILT || torso == BOTH_SLAP_L || torso == BOTH_SLAP_R || torso == BOTH_CIN_70 || torso == BOTH_CIN_50
		|| torso == BOTH_MD_CIN_1
		|| PM_SuperBreakLoseAnim(torso)
		|| in_camera && self->s.number < MAX_CLIENTS) // (a player whom the scene keeps out of the picture)
	{
		return;
	}
	if (saber->saberFlags2 & (WP_SaberBladeUseSecondBladeStyle(saber, 0) ? SFL2_NO_IDLE_EFFECT2 : SFL2_NO_IDLE_EFFECT)
		&& (self->client->ps.saberBlocked > BLOCKED_NONE
			|| !PM_SaberInAttack(move) && !PM_SaberInSpecialAttack(torso) && !PM_SaberInTransitionAny(move)))
	{
		return; // a blade that does nothing while it rests
	}

	VectorSubtract(blade_origin, self->client->ps.origin, dir);
	VectorSubtract(saber->blade[0].muzzlePointOld, dir, hilt);
	const float reach = Distance(hilt, self->r.currentOrigin);
	trap->Trace(&tr, self->r.currentOrigin, vec3_origin, vec3_origin, hilt, self->s.number,
		MASK_SHOT & ~(CONTENTS_CORPSE | CONTENTS_ITEM), qfalse, 0, 0);
	if (reach < 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return;
	}

	gentity_t* foe = &g_entities[tr.entityNum];
	const qboolean pushes_players = !in_camera && (npc_class == CLASS_DESANN || npc_class == CLASS_VADER
		|| npc_class == CLASS_SITHLORD || npc_class == CLASS_LUKE
		|| npc_class == CLASS_GROGU) ? qtrue : qfalse;
	if (!foe->client || foe->health <= 0 || foe->client->playerTeam == self->client->playerTeam
		|| foe->s.number < MAX_CLIENTS && !pushes_players
		|| foe->client->NPC_class == CLASS_RANCOR || foe->client->NPC_class == CLASS_ATST
		|| foe->client->NPC_class == CLASS_WAMPA || foe->client->NPC_class == CLASS_SAND_CREATURE
		|| foe->client->NPC_class == CLASS_VEHICLE
		|| foe->client->ps.saberLockTime > level.time
		|| foe->message // (he carries a security key)
		|| foe->flags & FL_NO_KNOCKBACK
		|| foe->NPC && foe->NPC->jumpState == JS_JUMPING
		|| PM_InKnockDown(&foe->client->ps) || G_InCinematicSaberAnim(foe)
		|| PM_SuperBreakLoseAnim(foe->client->ps.legsAnim) || PM_SuperBreakLoseAnim(foe->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(foe->client->ps.legsAnim) || PM_SuperBreakWinAnim(foe->client->ps.torsoAnim)
		|| PM_LockedAnim(foe->client->ps.legsAnim) || PM_LockedAnim(foe->client->ps.torsoAnim))
	{
		return;
	}

	VectorSubtract(tr.endpos, self->r.currentOrigin, dir);
	const float push = (reach - VectorNormalize(dir)) / reach * 200.0f * msec / 50.0f; // (SP: once every 50 ms)
	dir[2] = 0;

	VectorMA(foe->client->ps.velocity, push, dir, foe->client->ps.velocity);
	foe->client->ps.pm_time = 200;
	foe->client->ps.pm_flags |= PMF_TIME_NOFRICTION;
	if (d_combatinfo.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf("%s pushing away %s at %s\n", self->NPC_type ? self->NPC_type : self->client->pers.netname,
			foe->NPC_type ? foe->NPC_type : foe->client->pers.netname, vtos(foe->client->ps.velocity));
	}
}

// SP: a new style waits only while a swing is on its way, in the way back and out of a parry he has it at once
qboolean WP_StyleCanChange(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	return ps->weaponTime <= 0 || ps->saberMove <= LS_PUTAWAY || bg_spMoves && !(self->r.svFlags & SVF_BOT)
		&& !PM_SaberInStart(ps->saberMove) && !PM_SaberInTransition(ps->saberMove) && !PM_SaberInAttack(ps->saberMove) ? qtrue : qfalse;
}

void WP_SaberPositionUpdate(gentity_t* self, usercmd_t* ucmd)
{
	//rww - keep the saber position as updated as possible on the server so that we can try to do realistic-looking contact stuff
	//Note that this function also does the majority of working in maintaining the server g2 client instance (updating angles/anims/etc)
	static int saberReturnTime[MAX_CLIENTS]; // when a swing's return played last
	gentity_t* mySaber = NULL;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t properAngles = { 0 }, properOrigin = { 0 };
	vec3_t boltAngles = { 0 }, boltOrigin = { 0 };
	vec3_t end = { 0 };
	vec3_t legAxis[3] = { 0 };
	vec3_t rawAngles = { 0 };
	int returnAfterUpdate = 0;
	int saberNum = 0;
	qboolean clientOverride = qfalse;
	gentity_t* vehEnt = NULL;
	float turned = 0.0f;

	const qboolean self_is_holding_block_button = ((self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;

#ifdef _DEBUG
	if (g_disableServerG2.integer)
	{
		return;
	}
#endif

	if (self && self->inuse && self->client)
	{
		if (self->client->saberCycleQueue)
		{
			self->client->ps.fd.saberDrawAnimLevel = self->client->saberCycleQueue;
		}
		else
		{
			self->client->ps.fd.saberDrawAnimLevel = self->client->ps.fd.saberAnimLevel;
		}
	}

	// (2026-12-27) No clip from stance to stance after a swing: SP changes the style as the blade comes back, his arms are busy then
	if (self && self->client && self->s.number < MAX_CLIENTS && PM_SaberInReturn(self->client->ps.saberMove))
	{
		saberReturnTime[self->s.number] = level.time;
	}

	if (self &&
		self->inuse &&
		self->client &&
		self->client->saberCycleQueue &&
		(WP_StyleCanChange(self) || self->health < 1))
	{
		//we cycled attack levels while we were busy, so update now that we aren't (even if that means we're dead)
		const int old_level = self->client->ps.fd.saberAnimLevel;
		self->client->ps.fd.saberAnimLevel = self->client->saberCycleQueue;
		if (self->s.number >= MAX_CLIENTS || level.time - saberReturnTime[self->s.number] > 100)
		{
			G_StanceSwitchClip(self, old_level, self->client->saberCycleQueue); // (2026-12-27) if he stands (md_stance.h)
		}
		self->client->saberCycleQueue = 0;
	}

	if (!self ||
		!self->inuse ||
		!self->client ||
		!self->ghoul2 ||
		!g2SaberInstance)
	{
		return;
	}

	if (ucmd->buttons & BUTTON_THERMALTHROW)
	{
		//player wants to snap throw a grenade
		if (self->client->ps.weaponTime <= 0 //not currently using a weapon
			&& BG_HasWeapon(self->client->ps.stats, WP_THERMAL) && self->client->ps.ammo[AMMO_THERMAL] > 0)
			//have a thermal
		{
			//throw!
			self->s.weapon = WP_THERMAL; //temp switch weapons so we can toss it.
			self->client->ps.weaponChargeTime = level.time - 450; //throw at medium power
			FireWeapon(self, qfalse);
			self->s.weapon = self->client->ps.weapon; //restore weapon
			self->client->ps.weaponTime = weaponData[WP_THERMAL].fireTime;
			self->client->ps.ammo[AMMO_THERMAL]--;
			G_SetAnim(self, NULL, SETANIM_TORSO, BOTH_MELEE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}

	if (PM_PunchAnim(self->client->ps.torsoAnim))
	{
		G_PunchSomeMofos(self);
	}
	else if (self->s.number < MAX_CLIENTS && (self->s.weapon == WP_NOGHRI_STICK || self->s.weapon == WP_TUSKEN_RIFLE
		|| self->s.weapon == WP_TUSKEN_STAFF) && G_TuskenAttackAnimDamage(self))
	{
		// as SP: a player's staff hits along its whole length in the middle of the swing (an NPC's: his AI)
		if (self->s.weapon == WP_NOGHRI_STICK)
		{
			Noghri_StickTracenew(self);
		}
		else
		{
			Tusken_StaffTracenew(self);
		}
	}
	else if (G_LimbsStrike(self))
	{
		//do some kick traces and stuff if we're in the appropriate anim
		G_KickSomeMofos(self);
	}
	else if (self->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{//try to grab someone
		G_GrabSomeMofos(self);
	}
	else if (self->client->grappleState)
	{
		gentity_t* grappler = &g_entities[self->client->grappleIndex];

		if (!grappler->inuse || !grappler->client || grappler->client->grappleIndex != self->s.number ||
			!BG_InGrappleMove(grappler->client->ps.torsoAnim) || !BG_InGrappleMove(grappler->client->ps.legsAnim) ||
			!BG_InGrappleMove(self->client->ps.torsoAnim) || !BG_InGrappleMove(self->client->ps.legsAnim) ||
			!self->client->grappleState || !grappler->client->grappleState ||
			grappler->health < 1 || self->health < 1 ||
			!G_PrettyCloseIGuess(self->client->ps.origin[2], grappler->client->ps.origin[2], 4.0f))
		{
			self->client->grappleState = 0;

			//Special case for BOTH_KYLE_PA_3 This don't look correct otherwise.
			if (self->client->ps.torsoAnim == BOTH_KYLE_PA_3 && (self->client->ps.torsoTimer > 100 ||
				self->client->ps.legsTimer > 100))
			{
				self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_STAND1, SETANIM_FLAG_OVERRIDE, 0);
				self->client->ps.weaponTime = self->client->ps.torsoTimer = 0;
			}
			else if ((BG_InGrappleMove(self->client->ps.torsoAnim) && self->client->ps.torsoTimer > 100) ||
				(BG_InGrappleMove(self->client->ps.legsAnim) && self->client->ps.legsTimer > 100))
			{ //if they're pretty far from finishing the anim then shove them into another anim
				self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
				G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
				{ //providing the anim set succeeded..
					self->client->ps.weaponTime = self->client->ps.torsoTimer;
				}
			}
		}
		else
		{
			vec3_t grapAng = { 0 };

			VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, grapAng);

			if (VectorLength(grapAng) > 64.0f)
			{ //too far away, break it off
				if ((BG_InGrappleMove(self->client->ps.torsoAnim) && self->client->ps.torsoTimer > 100) ||
					(BG_InGrappleMove(self->client->ps.legsAnim) && self->client->ps.legsTimer > 100))
				{
					self->client->grappleState = 0;

					self->client->ps.torsoTimer = self->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
					G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_MISS, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					if (self->client->ps.torsoAnim == BOTH_KYLE_MISS)
					{ //providing the anim set succeeded..
						self->client->ps.weaponTime = self->client->ps.torsoTimer;
					}
				}
			}
			else
			{
				vectoangles(grapAng, grapAng);
				SetClientViewAngle(self, grapAng);

				if (self->client->grappleState >= 20)
				{ //grapplee
					//try to position myself at the correct distance from my grappler
					float idealDist = 0.0f;
					vec3_t gFwd = { 0 }, idealSpot = { 0 };
					trace_t trace = { 0 };

					// 2026-11-10 (audit): "if (grappler->client->ps.torsoAnim == BOTH_KYLE_PA_1)" had the same code in both branches; kept one
					{ //head lock
						idealDist = 46.0f;
					}

					AngleVectors(grappler->client->ps.viewangles, gFwd, 0, 0);
					VectorMA(grappler->client->ps.origin, idealDist, gFwd, idealSpot);

					trap->Trace(&trace, self->client->ps.origin, self->r.mins, self->r.maxs, idealSpot, self->s.number, self->clipmask, qfalse, 0, 0);
					if (!trace.startsolid && !trace.allsolid && trace.fraction == 1.0f)
					{ //go there
						G_SetOrigin(self, idealSpot);
						VectorCopy(idealSpot, self->client->ps.origin);
					}
				}
				else if (self->client->grappleState >= 1)
				{ //grappler
					if (grappler->client->ps.weapon == WP_SABER)
					{ //make sure their saber is shut off
						if (!BG_SabersOff(&grappler->client->ps))
						{
							grappler->client->ps.saberHolstered = 2;
							if (grappler->client->saber[0].soundOff)
							{
								G_Sound(grappler, CHAN_AUTO, grappler->client->saber[0].soundOff);
							}
							if (grappler->client->saber[1].soundOff &&
								grappler->client->saber[1].model[0])
							{
								G_Sound(grappler, CHAN_AUTO, grappler->client->saber[1].soundOff);
							}
						}
					}

					//check for smashy events
					if (self->client->ps.torsoAnim == BOTH_KYLE_PA_1)
					{ //grab punch
						if (self->client->grappleState == 1)
						{ //smack
							if (self->client->ps.torsoTimer < 3400)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 10, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 2)
						{ //smack!
							if (self->client->ps.torsoTimer < 2550)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 10, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else
						{ //SMACK!
							if (self->client->ps.torsoTimer < 1300)
							{
								vec3_t tossDir = { 0 };

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 30, 0, MOD_MELEE);

								self->client->grappleState = 0;

								VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, tossDir);
								VectorNormalize(tossDir);
								VectorScale(tossDir, 250.0f, tossDir);
								tossDir[2] = 200.0f;

								VectorAdd(grappler->client->ps.velocity, tossDir, grappler->client->ps.velocity);

								if (grappler->health > 0)
								{ //if still alive knock them down
									//grappler->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
									//No more Yeeting them across the map
									G_Knockdown(grappler, self, tossDir, 300, qtrue);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

									grappler->client->ps.forceHandExtendTime = level.time + 500;

									//Count as kill for attacker if the other player falls to his death.
									grappler->client->ps.otherKiller = self->s.number;
									grappler->client->ps.otherKillerTime = level.time + 8000;
									grappler->client->ps.otherKillerDebounceTime = level.time + 100;
								}
							}
						}
					}
					else if (self->client->ps.torsoAnim == BOTH_KYLE_PA_2)
					{ //knee throw
						if (self->client->grappleState == 1)
						{ //knee to the face
							if (self->client->ps.torsoTimer < 3200)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 20, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 2)
						{ //smashed on the ground
							if (self->client->ps.torsoTimer < 2000)
							{
								//don't do damage on this one, it would look very freaky if they died
								G_EntitySound(grappler, CHAN_VOICE, G_SoundIndex("*pain100.wav"));
								self->client->grappleState++;
							}
						}
						else
						{ //and another smash
							if (self->client->ps.torsoTimer < 1000)
							{
								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 30, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoTimer = 500;
									SetClientViewAngle(grappler, grapAng);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
									grappler->client->grappleState = 0;
								}
								else
								{ //override death anim
									SetClientViewAngle(grappler, grapAng);
									grappler->client->ps.torsoAnim = BOTH_DEADFLOP1;
									grappler->client->ps.legsAnim = BOTH_DEADFLOP1;
								}

								self->client->grappleState = 0;
							}
						}
					}
					else if (self->client->ps.torsoAnim == BOTH_KYLE_PA_3)
					{//Head Lock
						if ((self->client->grappleState == 1 && self->client->ps.torsoTimer < 5034) ||
							(self->client->grappleState == 2 && self->client->ps.torsoTimer < 3965))
						{//choke noises
							self->client->grappleState++;
						}
						else if (self->client->grappleState == 3)
						{ //throw to ground
							if (self->client->ps.torsoTimer < 2379)
							{
								int grapplerAnim = grappler->client->ps.torsoAnim;
								int grapplerTime = grappler->client->ps.torsoTimer;

								G_Damage(grappler, self, self, NULL, self->client->ps.origin, 50, 0, MOD_MELEE);

								//it might try to put them into a pain anim or something, so override it back again
								if (grappler->health > 0)
								{
									grappler->client->ps.torsoAnim = grapplerAnim;
									grappler->client->ps.torsoTimer = grapplerTime;
									grappler->client->ps.legsAnim = grapplerAnim;
									grappler->client->ps.legsTimer = grapplerTime;
									grappler->client->ps.weaponTime = grapplerTime;
								}
								else
								{//he bought it.  Make sure it looks right.
									//set the correct exit player angle
									SetClientViewAngle(grappler, grapAng);

									grappler->client->ps.torsoAnim = BOTH_DEADFLOP1;
									grappler->client->ps.legsAnim = BOTH_DEADFLOP1;
								}
								self->client->grappleState++;
							}
						}
						else if (self->client->grappleState == 4)
						{
							if (self->client->ps.torsoTimer < 758)
							{
								vec3_t tossDir = { 0 };

								VectorSubtract(grappler->client->ps.origin, self->client->ps.origin, tossDir);
								VectorNormalize(tossDir);
								VectorScale(tossDir, 250.0f, tossDir);
								tossDir[2] = 200.0f;

								VectorAdd(grappler->client->ps.velocity, tossDir, grappler->client->ps.velocity);

								if (grappler->health > 0)
								{//racc - knock this mofo down
									grappler->client->ps.torsoTimer = 500;
									//grappler->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
									//No more Yeeting them across the map
									G_Knockdown(grappler, self, tossDir, 300, qtrue);
									grappler->client->ps.torsoTimer = grappler->client->ps.legsTimer = 0; // MD: BG_SetAnim keeps a locked grapple anim (PM_LockedAnim) while it has time left, so end it for this one to play
									G_SetAnim(grappler, &grappler->client->pers.cmd, SETANIM_BOTH, BOTH_KNOCKDOWN3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

									grappler->client->ps.forceHandExtendTime = level.time + 500;
									grappler->client->grappleState = 0;

									//Count as kill for attacker if the other player falls to his death.
									grappler->client->ps.otherKiller = self->s.number;
									grappler->client->ps.otherKillerTime = level.time + 8000;
									grappler->client->ps.otherKillerDebounceTime = level.time + 100;
								}
							}
						}
					}
					else
					{ //?
					}
				}
			}
		}
	}

	//If this is a listen server (client+server running on same machine),
	//then lets try to steal the skeleton/etc data off the client instance
	//for this entity to save us processing time.
	clientOverride = trap->G2API_OverrideServer(self->ghoul2);

	saberNum = self->client->ps.saberEntityNum;

	if (!saberNum)
	{
		saberNum = self->client->saberStoredIndex;
	}

	if (!saberNum)
	{
		returnAfterUpdate = 1;
		goto nextStep;
	}

	mySaber = &g_entities[saberNum];

	if (self->health < 1)
	{
		//we don't want to waste precious CPU time calculating saber positions for corpses. But we want to avoid the saber ent position lagging on spawn, so..
		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && (mySaber->r.contents & CONTENTS_LIGHTSABER || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{
			//Since we haven't got a bolt position, place it on top of the player origin.
			VectorCopy(self->client->ps.origin, mySaber->r.currentOrigin);
		}
	}

	if (PM_SuperBreakWinAnim(self->client->ps.torsoAnim))
	{
		self->client->ps.weaponstate = WEAPON_FIRING;
	}
	if (self->client->ps.weapon != WP_SABER ||
		self->client->ps.weaponstate == WEAPON_RAISING ||
		self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->health < 1)
	{
		if (!self->client->ps.saberInFlight)
		{
			returnAfterUpdate = 1;
		}
	}

	if (self->client->ps.saberThrowDelay < level.time)
	{
		if (self->client->saber[0].saberFlags & SFL_NOT_THROWABLE)
		{
			//cant throw it normally!
			if (self->client->saber[0].saberFlags & SFL_SINGLE_BLADE_THROWABLE)
			{
				//but can throw it if only have 1 blade on
				if (self->client->saber[0].numBlades > 1
					&& self->client->ps.saberHolstered == 1)
				{
					//have multiple blades and only one blade on
					self->client->ps.saberCanThrow = qtrue; //qfalse;
					//huh? want to be able to throw then right?
				}
				else
				{
					//multiple blades on, can't throw
					self->client->ps.saberCanThrow = qfalse;
				}
			}
			else
			{
				//never can throw it
				self->client->ps.saberCanThrow = qfalse;
			}
		}
		else
		{
			//can throw it!
			self->client->ps.saberCanThrow = qtrue;
		}
	}
nextStep:
	VectorCopy(self->client->ps.origin, properOrigin);

	if (!WP_SaberAsSP(self))
	{
		//try to predict the origin based on velocity so it's more like what the client is seeing
		const float* vel = self->client->ps.velocity;
		vec3_t way = { 0 };

		VectorCopy(vel, way);
		VectorNormalize(way);
		VectorMA(properOrigin, Q_min(70.0f, (fabsf(vel[0]) + fabsf(vel[1]) + fabsf(vel[2])) * 1.6f / sv_fps.value), way, properOrigin);
	}
	else if (self->s.eType == ET_NPC && level.time > self->client->prevviewtime && level.time <= self->client->prevviewtime + 100)
	{// SP looks at the blades of the last picture: he has moved and turned since then
		VectorCopy(self->client->prevorigin, properOrigin);
		turned = AngleSubtract(self->client->prevviewangle[YAW], self->client->ps.viewangles[YAW]);
	}

	properAngles[0] = 0;
	if (self->s.number < MAX_CLIENTS && self->client->ps.m_iVehicleNum)
	{
		vehEnt = &g_entities[self->client->ps.m_iVehicleNum];
		if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
		{
			properAngles[1] = vehEnt->m_pVehicle->m_vOrientation[YAW];
		}
		else
		{
			properAngles[1] = self->client->ps.viewangles[YAW];
			vehEnt = NULL;
		}
	}
	else
	{
		properAngles[1] = self->client->ps.viewangles[YAW];
	}
	properAngles[2] = 0;

	AnglesToAxis(properAngles, legAxis);

	UpdateClientRenderinfo(self, properOrigin, properAngles);

	if (!clientOverride && !G_JoltRagged(self))
	{ //if we get the client instance we don't need to do this
		// (DH 2026-12-12: not on a ragdoll of the physics - g_ragphys.c turns its spine as its parts lie)
		G_G2PlayerAngles(self, legAxis, properAngles);
	}
	properAngles[YAW] += turned;

	if (vehEnt)
	{
		properAngles[1] = vehEnt->m_pVehicle->m_vOrientation[YAW];
	}
	self->client->renderInfo.legsYaw = properAngles[YAW] - turned; // (WP_FigureYaw)

	if (returnAfterUpdate && saberNum)
	{ //We don't even need to do GetBoltMatrix if we're only in here to keep the g2 server instance in sync
		//but keep our saber entity in sync too, just copy it over our origin.

		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && ((mySaber->r.contents & CONTENTS_LIGHTSABER) || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{ //Since we haven't got a bolt position, place it on top of the player origin.
			VectorCopy(self->client->ps.origin, mySaber->r.currentOrigin);
		}

		goto finalUpdate;
	}

	if (returnAfterUpdate)
	{
		goto finalUpdate;
	}

	//We'll get data for blade 0 first no matter what it is and stick them into
	//the constant ("_Always") values. Later we will handle going through each blade.
	trap->G2API_GetBoltMatrix(self->ghoul2, 1, 0, &boltMatrix, properAngles, properOrigin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, boltOrigin);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, boltAngles);

	//immediately store these values so we don't have to recalculate this again
	if (self->client->lastSaberStorageTime && level.time - self->client->lastSaberStorageTime < 200)
	{
		//alright
		VectorCopy(self->client->lastSaberBase_Always, self->client->olderSaberBase);
		self->client->olderIsValid = qtrue;
	}
	else
	{
		self->client->olderIsValid = qfalse;
	}

	VectorCopy(boltOrigin, self->client->lastSaberBase_Always);
	VectorCopy(boltAngles, self->client->lastSaberDir_Always);
	self->client->lastSaberStorageTime = level.time;

	VectorCopy(boltAngles, rawAngles);

	VectorMA(boltOrigin, self->client->saber[0].blade[0].lengthMax, boltAngles, end);

	if (self->client->ps.saberEntityNum)
	{
		//I guess it's good to keep the position updated even when contents are 0
		if (mySaber && (mySaber->r.contents & CONTENTS_LIGHTSABER || mySaber->r.contents == 0) && !self->client->ps.saberInFlight)
		{
			//place it roughly in the middle of the saber..
			VectorMA(boltOrigin, self->client->saber[0].blade[0].lengthMax, boltAngles, mySaber->r.currentOrigin);
		}
	}

	boltAngles[YAW] = self->client->ps.viewangles[YAW];

	if (self->client->ps.saberInFlight)
	{
		//do the thrown-saber stuff
		gentity_t* saberent = &g_entities[saberNum];

		if (saberent)
		{
			if (!self->client->ps.saberEntityState && self->client->ps.saberEntityNum)
			{
				vec3_t startorg = { 0 }, startang = { 0 }, dir = { 0 };

				VectorCopy(boltOrigin, saberent->r.currentOrigin);

				VectorCopy(boltOrigin, startorg);
				VectorCopy(boltAngles, startang);

				startang[0] = 90;
				//Instead of this we'll sort of fake it and slowly tilt it down on the client via
				//a per frame method (which doesn't actually affect where or how the saber hits)

				saberent->r.svFlags &= ~SVF_NOCLIENT;
				VectorCopy(startorg, saberent->s.pos.trBase);
				VectorCopy(startang, saberent->s.apos.trBase);

				VectorCopy(startorg, saberent->s.origin);
				VectorCopy(startang, saberent->s.angles);

				saberent->s.saberInFlight = qtrue;

				WP_SaberThrowSpin(saberent, self); // (g_overpoweredsaberthrow)

				saberent->s.pos.trType = TR_LINEAR;
				saberent->s.eType = ET_GENERAL;
				saberent->s.eFlags = 0;

				WP_SaberAddG2Model(saberent, self->client->saber[0].model, self->client->saber[0].skin);

				saberent->s.modelGhoul2 = 127;

				saberent->parent = self;

				self->client->ps.saberEntityState = 1;
				// SP: an NPC backs away from an enemy who is nearer than this, as long as his saber flies out
				self->client->ps.saberEntityDist = self->client->ps.fd.forcePowerLevel[FP_SABERTHROW] > FORCE_LEVEL_1 ? 400.0f : 256.0f;

				//Projectile stuff:
				AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
				WP_SaberThrowGripAim(self, startorg, dir); // holding an enemy with grip / grasp: thrown into him (DH 2026-11-01)

				saberent->nextthink = level.time + FRAMETIME;
				saberent->think = WP_saberFirstThrown;

				saberent->damage = SABER_THROWN_HIT_DAMAGE;
				saberent->methodOfDeath = MOD_SABER;
				saberent->splashMethodOfDeath = MOD_SABER;
				saberent->s.solid = 2;
				saberent->r.contents = CONTENTS_LIGHTSABER;

				saberent->genericValue5 = 0;

				VectorSet(saberent->r.mins, SABERMINS_X, SABERMINS_Y, SABERMINS_Z);
				VectorSet(saberent->r.maxs, SABERMAXS_X, SABERMAXS_Y, SABERMAXS_Z);

				saberent->s.genericenemyindex = self->s.number + 1024;

				saberent->touch = WP_thrownSaberTouch;

				saberent->s.weapon = WP_SABER;

				VectorScale(dir, 400, saberent->s.pos.trDelta);
				saberent->s.pos.trTime = level.time;

				if (self->client->saber[0].spinSound)
				{
					saberent->s.loopSound = self->client->saber[0].spinSound;
				}
				else
				{
					saberent->s.loopSound = saberSpinSound;
				}
				saberent->s.loopIsSoundset = qfalse;

				self->client->dangerTime = level.time;
				self->client->ps.eFlags &= ~EF_INVULNERABLE;
				self->client->invulnerableTimer = 0;

				trap->LinkEntity((sharedEntity_t*)saberent);
			}
			else if (self->client->ps.saberEntityNum) //only do this stuff if your saber is active and has not been knocked out of the air.
			{
				VectorCopy(boltOrigin, saberent->pos1);
				trap->LinkEntity((sharedEntity_t*)saberent);

				if (saberent->think == WP_saberBackToOwner)
				{// SP: 25 less every 50 ms on the way back, and never farther than the saber is
					self->client->ps.saberEntityState = SES_RETURNING;
					self->client->ps.saberEntityDist = Com_Clamp(0.0f, Distance(boltOrigin, saberent->r.currentOrigin),
						self->client->ps.saberEntityDist - 0.5f * (level.time - self->client->prevviewtime));
				}

				if (saberent->genericValue5 == PROPER_THROWN_VALUE)
				{
					//return to the owner now, this is a bad state to be in for here..
					saberent->genericValue5 = 0;
					saberent->think = WP_SaberUpdateSelf;
					saberent->nextthink = level.time;
					WP_SaberRemoveG2Model(saberent);

					self->client->ps.saberInFlight = qfalse;
					self->client->ps.saberEntityState = 0;
					self->client->ps.saberThrowDelay = level.time + 500;
					self->client->ps.saberCanThrow = qfalse;
				}
			}
			else
			{// it lies somewhere
				VectorCopy(boltOrigin, saberent->pos1);
				self->client->ps.saberEntityDist = 0.0f;
			}
		}
	}

	if (!BG_SabersOff(&self->client->ps))
	{
		int rSaberNum = 0;
		int rBladeNum = 0;
		gentity_t* saberent = &g_entities[saberNum];

		if (!self->client->ps.saberInFlight && saberent)
		{
			saberent->r.svFlags |= SVF_NOCLIENT;
			saberent->r.contents = CONTENTS_LIGHTSABER;
			WP_SetSaberBoxSize(saberent);
			saberent->s.loopSound = 0;
			saberent->s.loopIsSoundset = qfalse;
		}

		if (self->client->ps.saberLockTime > level.time && self->client->ps.saberEntityNum)
		{
			while (rSaberNum < MAX_SABERS)
			{
				rBladeNum = 0;
				while (rBladeNum < self->client->saber[rSaberNum].numBlades)
				{
					//Don't bother updating the bolt for each blade for this, it's just a very rough fallback method for during saberlocks
					VectorCopy(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].trail.base);
					VectorCopy(end, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip);
					self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime = level.time;

					rBladeNum++;
				}

				rSaberNum++;
			}
			self->client->hasCurrentPosition = qtrue;

			self->client->ps.saberBlocked = BLOCKED_NONE;

			goto finalUpdate;
		}

		//reset it in case we used it for cycling before
		rSaberNum = rBladeNum = 0;

		if (self->client->ps.saberInFlight)
		{
			//if saber is thrown then only do the standard stuff for the left hand saber
			if (!self->client->ps.saberEntityNum)
			{
				//however, if saber is not in flight but rather knocked away, our left saber is off, and thus we may do nothing.
				rSaberNum = 1; //was 2?
			}
			else
			{
				//thrown saber still in flight, so do damage
				rSaberNum = 0; //was 1?
			}
		}

		// Reset hit tracking when a new swing begins
		if (!PM_SaberInKata(self->client->ps.saberMove) &&
			!PM_SaberInKillMove(self->client->ps.saberMove) &&
			self->client->ps.saberLockTime < level.time)
		{ // If we already hit this entity, and we're not in a kata or kill move, don't hit again
			// Bug fix 2026-11-10 (as SP): a new swing also begins when the attacker goes into a new attack, start or transition
			// move. saberAttackSequence (the torso anim) is only saved on the WEAPON_FIRING path of PM_WeaponLightsaber, and
			// never while the block button is held. Moves set before that path returns (spin, leap, roll-stab and pull
			// attacks, the chain on attack release) kept the old sequence, so the new swing did no damage to an enemy the old
			// swing had already hit.
			const int swing_move = self->client->ps.saberMove;
			const qboolean new_swing_move = swing_move != swingLastMove[self->s.number]
				&& (PM_SaberInAttack(swing_move) || PM_SaberInStart(swing_move) || PM_SaberInTransition(swing_move)) ? qtrue : qfalse;
			if (self->client->ps.saberAttackSequence != self->client->saberLastAttackSequence || new_swing_move)
			{
				if (g_HitTracking.integer && !(self->r.svFlags & SVF_BOT) && !(self->NPC))
				{
					Com_Printf(S_COLOR_RED "Reset hit tracking when a new swing begins\n");
				}
				WP_SwingHitsReset(self);
				self->client->saberLastAttackSequence = self->client->ps.saberAttackSequence;
			}
		}

		swingLastMove[self->s.number] = (short)self->client->ps.saberMove;

		WP_SaberClearDamage();
		saberDoClashEffect = qfalse;

		const int look_now = self->s.eType == ET_NPC ? self->nextthink : level.time / SABER_SP_FRAME_MS; // (his thoughts, SP's frames)
		const qboolean look = !WP_SaberLooksAsSP(self) || look_now != self->client->saberLookTime ? qtrue : qfalse;

		self->client->saberLookTime = look_now;

		//Now cycle through each saber and each blade on the saber and do damage traces.
		while (look && rSaberNum < MAX_SABERS)
		{
			if (!self->client->saber[rSaberNum].model[0])
			{
				rSaberNum++;
				continue;
			}

			//for now I'm keeping a broken right arm swingable, it will just look and act damaged
			//but still be useable

			if (rSaberNum == 1 && self->client->ps.brokenLimbs & 1 << BROKENLIMB_LARM)
			{
				//don't to saber 1 if the left arm is broken
				break;
			}
			if (rSaberNum == 1 && self->client->ps.m_iVehicleNum)
			{
				// (2026-12-14) as SP: a rider has no second saber (cg_players.c CG_RiderSecondSaber): its
				// blades do nothing while he rides
				break;
			}
			if (rSaberNum > 0
				&& self->client->saber[1].model
				&& self->client->saber[1].model[0]
				&& self->client->ps.saberHolstered == 1
				&& (!self->client->ps.saberInFlight || self->client->ps.saberEntityNum))
			{
				//don't to saber 2 if it's off
				break;
			}
			rBladeNum = 0;
			while (rBladeNum < self->client->saber[rSaberNum].numBlades)
			{
				//update muzzle data for the blade
				VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePointOld);
				VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDirOld);

				if (!(g_Enhanced_saberTweaks.integer & SABERTWEAK_TWOBLADEDEFLECTFIX)
					&& rBladeNum > 0 //more than one blade
					&& !self->client->saber[1].model[0] //not using dual blades
					&& self->client->saber[rSaberNum].numBlades > 1 //using a multi-bladed saber
					&& self->client->ps.saberHolstered == 1) //
				{
					//don't to extra blades if they're off
					break;
				}
				//get the new data
				//then update the bolt pos/dir. rblade_num corresponds to the bolt index because blade bolts are added in order.
				if (rSaberNum == 0 && self->client->ps.saberInFlight)
				{
					if (!self->client->ps.saberEntityNum || g_entities[self->client->ps.saberEntityNum].s.saberHolstered)
					{
						//dropped it... shouldn't get here, but... Or it comes back with its blade out
						rSaberNum++;
						rBladeNum = 0;
						continue;
					}
					gentity_t* saberEnt = &g_entities[self->client->ps.saberEntityNum];
					vec3_t saber_org = { 0 }, saber_angles = { 0 };
					if (!saberEnt
						|| !saberEnt->inuse
						|| !saberEnt->ghoul2)
					{
						//wtf?
						rSaberNum++;
						rBladeNum = 0;
						continue;
					}
					if (saberent->s.saberInFlight)
					{
						//spinning
						EvaluateTrajectory(&saberEnt->s.pos, level.time + 50, saber_org);
						EvaluateTrajectory(&saberEnt->s.apos, level.time + 50, saber_angles);
					}
					else
					{
						//coming right back
						vec3_t saber_dir = { 0 };
						EvaluateTrajectory(&saberEnt->s.pos, level.time, saber_org);
						VectorSubtract(self->r.currentOrigin, saber_org, saber_dir);
						vectoangles(saber_dir, saber_angles);
					}
					trap->G2API_GetBoltMatrix(saberEnt->ghoul2, 0, rBladeNum, &boltMatrix, saber_angles, saber_org, level.time, NULL, self->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint);
					BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir);
					VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, boltOrigin);
					VectorMA(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].lengthMax, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, end);
				}
				else
				{
					// (Grievous with four arms: the second blade is the one of the hilt in the rear hand)
					const int rearHilt = G_FourArmsHiltSlot(self, rSaberNum, rBladeNum);
					trap->G2API_GetBoltMatrix(self->ghoul2, rearHilt >= 0 ? rearHilt : rSaberNum + 1, rearHilt >= 0 ? 0 : rBladeNum, &boltMatrix, properAngles, properOrigin, level.time, NULL, self->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint);
					BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir);
					VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].muzzlePoint, boltOrigin);
					VectorMA(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].lengthMax, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, end);
				}

				if (self->client->ps.saberHolstered != 2)
				{
					// DH 2026-12-03 (as single player): a swung blade throws the cut-off body parts it goes through (g_limbPhysics)
					const bladeInfo_t* sweep_blade = &self->client->saber[rSaberNum].blade[rBladeNum];
					const int sweep_ms = level.time - sweep_blade->storageTime;
					if (sweep_ms > 0 && sweep_ms <= 100 && sweep_blade->lengthMax > 0.0f)
					{
						vec3_t sweep_tip = { 0 }, sweep_tip_old = { 0 };
						VectorMA(sweep_blade->muzzlePoint, sweep_blade->lengthMax, sweep_blade->muzzleDir, sweep_tip);
						VectorMA(sweep_blade->muzzlePointOld, sweep_blade->lengthMax, sweep_blade->muzzleDirOld, sweep_tip_old);
						G_LimbSaberSweep(self, sweep_blade->muzzlePoint, sweep_tip, sweep_tip_old, sweep_ms * 0.001f);
					}
				}
				if (rSaberNum == 0 && rBladeNum == 0 && !self->client->ps.saberInFlight)
				{
					WP_SaberPushAway(self, properOrigin);
				}
				self->client->saber[rSaberNum].blade[rBladeNum].storageTime = level.time;

				if (self->client->hasCurrentPosition && d_saberInterpolate.integer == 1)
				{
					if (self->client->ps.weaponTime <= 0)
					{
						//don't bother doing the extra stuff unless actually attacking. This is in attempt to save CPU.
						CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
					}
					else if (d_saberInterpolate.integer == 1)
					{
						int trMask = CONTENTS_LIGHTSABER | CONTENTS_BODY;
						int s_n = 0;
						qboolean gotHit = qfalse;
						qboolean clientUnlinked[MAX_CLIENTS] = { 0 };
						qboolean skipSaberTrace = qfalse;

						if (!g_saberTraceSaberFirst.integer)
						{
							skipSaberTrace = qtrue;
						}
						else if (g_saberTraceSaberFirst.integer >= 2 &&
							level.gametype != GT_DUEL &&
							level.gametype != GT_POWERDUEL &&
							!self->client->ps.duelInProgress)
						{
							//if value is >= 2, and not in a duel, skip
							skipSaberTrace = qtrue;
						}

						if (skipSaberTrace)
						{
							//skip the saber-contents-only trace and get right to the full trace
							trMask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT;
						}
						else
						{
							while (s_n < MAX_CLIENTS)
							{
								if (g_entities[s_n].inuse && g_entities[s_n].client && g_entities[s_n].r.linked &&
									g_entities[s_n].health > 0 && g_entities[s_n].r.contents & CONTENTS_BODY)
								{
									//Take this mask off before the saber trace, because we want to hit the saber first
									g_entities[s_n].r.contents &= ~CONTENTS_BODY;
									clientUnlinked[s_n] = qtrue;
								}
								else
								{
									clientUnlinked[s_n] = qfalse;
								}
								s_n++;
							}
						}

						while (!gotHit)
						{
							if (!CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, trMask))
							{
								vec3_t oldSaberStart = { 0 };
								vec3_t oldSaberEnd = { 0 };
								vec3_t saberAngleNow = { 0 };
								vec3_t saberAngleBefore = { 0 };
								float delta_x = 0.0f;
								float delta_y = 0.0f;
								float delta_z = 0.0f;

								if (level.time - self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime > 100)
								{
									//no valid last pos, use current
									VectorCopy(boltOrigin, oldSaberStart);
									VectorCopy(end, oldSaberEnd);
								}
								else
								{
									//trace from last pos
									VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].trail.base, oldSaberStart);
									VectorCopy(self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, oldSaberEnd);
								}

								VectorSubtract(oldSaberEnd, oldSaberStart, saberAngleBefore);
								vectoangles(saberAngleBefore, saberAngleBefore);

								VectorSubtract(end, boltOrigin, saberAngleNow);
								vectoangles(saberAngleNow, saberAngleNow);

								delta_x = AngleDelta(saberAngleBefore[0], saberAngleNow[0]);
								delta_y = AngleDelta(saberAngleBefore[1], saberAngleNow[1]);
								delta_z = AngleDelta(saberAngleBefore[2], saberAngleNow[2]);

								if ((delta_x != 0 || delta_y != 0 || delta_z != 0) && delta_x < 180 && delta_y < 180 &&
									delta_z < 180 && (PM_SaberInAttack(self->client->ps.saberMove) ||
										PM_SaberInTransition(self->client->ps.saberMove)))
								{
									vec3_t saber_sub_base = { 0 };
									vec3_t saber_mid_end = { 0 };
									vec3_t saber_mid_point = { 0 };
									vec3_t saber_mid_angle = { 0 };
									vec3_t saber_mid_dir = { 0 };
									//don't go beyond here if we aren't attacking/transitioning or the angle is too large.
									//and don't bother if the angle is the same
									saber_mid_angle[0] = saberAngleBefore[0] + delta_x / 2;
									saber_mid_angle[1] = saberAngleBefore[1] + delta_y / 2;
									saber_mid_angle[2] = saberAngleBefore[2] + delta_z / 2;

									//Now that I have the angle, I'll just say the base for it is the difference between the two start
									//points (even though that's quite possibly completely false)
									VectorSubtract(boltOrigin, oldSaberStart, saber_sub_base);
									saber_mid_point[0] = boltOrigin[0] + saber_sub_base[0] * 0.5;
									saber_mid_point[1] = boltOrigin[1] + saber_sub_base[1] * 0.5;
									saber_mid_point[2] = boltOrigin[2] + saber_sub_base[2] * 0.5;

									AngleVectors(saber_mid_angle, saber_mid_dir, 0, 0);
									saber_mid_end[0] = saber_mid_point[0] + saber_mid_dir[0] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;
									saber_mid_end[1] = saber_mid_point[1] + saber_mid_dir[1] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;
									saber_mid_end[2] = saber_mid_point[2] + saber_mid_dir[2] * self->client->saber[rSaberNum].blade[rBladeNum].lengthMax;

									//I'll just trace straight out and not even trace between positions to save speed.
									if (CheckSaberDamage(self, rSaberNum, rBladeNum, saber_mid_point, saber_mid_end, trMask))
									{
										gotHit = qtrue;
									}
								}
							}
							else
							{
								gotHit = qtrue;
							}

							if (g_saberTraceSaberFirst.integer)
							{
								s_n = 0;
								while (s_n < MAX_CLIENTS)
								{
									if (clientUnlinked[s_n])
									{
										//Make clients clip properly again.
										if (g_entities[s_n].inuse && g_entities[s_n].health > 0)
										{
											g_entities[s_n].r.contents |= CONTENTS_BODY;
										}
									}
									s_n++;
								}
							}

							if (!gotHit)
							{
								if (trMask != (MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
								{
									trMask = MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT;
								}
								else
								{
									gotHit = qtrue; //break out of the loop
								}
							}
						}
					}
					else if (d_saberInterpolate.integer) //anything but 0 or 1, use the old plain method.
					{
						if (!CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
						{
							CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
						}
					}
				}
				else if (self->client->hasCurrentPosition && d_saberInterpolate.integer == 2)
				{
					//Super duper interplotation system
					if (level.time - self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime < 100 && !WP_SaberLooksAsSP(self) &&
						(WP_SaberIsBlow(self) || self_is_holding_block_button))
					{
						vec3_t olddir = { 0 };
						float dist = (d_saberBoxTraceSize.value + self->client->saber[rSaberNum].blade[rBladeNum].radius) * 0.5f;
						VectorSubtract(self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, self->client->saber[rSaberNum].blade[rBladeNum].trail.base, olddir);
						VectorNormalize(olddir);

						//start off by firing a trace down the old saber position to see if it's still inside something.
						if (CheckSaberDamage(self, rSaberNum, rBladeNum, self->client->saber[rSaberNum].blade[rBladeNum].trail.base, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
						{
							//saber was still in something at it's previous position, just check damage there.
						}
						else
						{
							//fire a series of traces thru the space the saber moved thru where it moved during the last frame.
							//This is done linearly so it's not going to 100% accurately reflect the normally curved movement
							//of the saber.
							while (dist < self->client->saber[rSaberNum].blade[rBladeNum].lengthMax)
							{
								vec3_t startpos = { 0 };
								vec3_t endpos = { 0 };
								//set new blade position
								VectorMA(boltOrigin, dist, self->client->saber[rSaberNum].blade[rBladeNum].muzzleDir, endpos);

								//set old blade position
								VectorMA(self->client->saber[rSaberNum].blade[rBladeNum].trail.base, dist, olddir, startpos);

								if (CheckSaberDamage(self, rSaberNum, rBladeNum, startpos, endpos, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT))
								{
									//saber hit something, that's good enough for us!
									break;
								}

								//didn't hit anything, slide down the blade a bit and try again.
								dist += d_saberBoxTraceSize.value + self->client->saber[rSaberNum].blade[rBladeNum].radius;
							}
						}
					}
					else
					{
						//out of date blade position data or not in full damage move,
						//just do a single ghoul2 trace to keep the CPU useage down.
						CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
					}
				}
				else
				{
					CheckSaberDamage(self, rSaberNum, rBladeNum, boltOrigin, end, MASK_PLAYERSOLID | CONTENTS_LIGHTSABER | MASK_SHOT);
				}

				VectorCopy(boltOrigin, self->client->saber[rSaberNum].blade[rBladeNum].trail.base);
				VectorCopy(end, self->client->saber[rSaberNum].blade[rBladeNum].trail.tip);
				self->client->saber[rSaberNum].blade[rBladeNum].trail.lastTime = level.time;
				self->client->hasCurrentPosition = qtrue;

				//do hit effects
				WP_SaberDoClash(self, rSaberNum, rBladeNum);

				rBladeNum++;
			}

			rSaberNum++;
		}

		if (mySaber && mySaber->inuse)
		{
			trap->LinkEntity((sharedEntity_t*)mySaber);
		}

		if (!self->client->ps.saberInFlight)
		{
			self->client->ps.saberEntityState = 0;
		}
	}
finalUpdate:

	//Update the previous frame viewangle storage.
	VectorCopy(self->client->ps.viewangles, self->client->prevviewangle);
	VectorCopy(self->client->ps.origin, self->client->prevorigin);
	self->client->prevviewtime = level.time;

	if (self->client->viewLockTime < level.time)
	{
		self->client->ps.stats[STAT_VIEWLOCK] = 0;
	}

	if (clientOverride)
	{
		//if we get the client instance we don't even need to bother setting anims and stuff
		return;
	}

	// a swing at its own speed (PM_SaberStartTransAnim), as SP and every client play it: slowed down here to 0.8 of it, the
	// blade that hits and blocks was behind the one that is seen and never came to the end of its way
	G_UpdateClientAnims(self, level.time);
}

// an NPC's block, as SP (wp_saber.cpp Manual_NPCSaberblocking, 2026-12-14): saber on and in hand, on the ground, not
// knocked down, rolling, in a taunt, kata, special attack or jump, a stagger or a super break, not gripped, no cutscene
// camera, not a guard. (SP's drained / grasped tests have no MP state.)
qboolean wp_npc_saber_blocking(const gentity_t* defender)
{
	const playerState_t* ps = &defender->client->ps;

	if (ps->weapon != WP_SABER || BG_SabersOff(ps) || ps->saberInFlight)
	{
		return qfalse;
	}
	if (BG_IsAlreadyinTauntAnim(ps->torsoAnim)
		|| ps->fd.forceGripBeingGripped > level.time
		|| PM_SaberInKata(ps->saberMove)
		|| defender->client->NPC_class == CLASS_GUARD
		|| in_camera)
	{
		return qfalse;
	}
	if (defender->health <= 1
		|| BG_InKnockDown(ps->legsAnim)
		|| BG_InKnockDown(ps->torsoAnim)
		|| PM_InRoll(ps)
		|| PM_SuperBreakLoseAnim(ps->torsoAnim)
		|| PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_SaberInMassiveBounce(ps->torsoAnim)
		|| PM_SaberInBashedAnim(ps->torsoAnim)
		|| PM_InSpecialJump(ps->torsoAnim)
		|| ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}
	return qtrue;
}

// a computer saberist's block against bolts and beams, as SP (wp_saber.cpp Manual_NPCSaberblocking, 2026-12-14): an
// NPC by its flag (set every frame by that rule), a bot by the same rule (SP has no bots: there it is an NPC). A bot's
// MBF_NPCBLOCKING stays MP's (Manual_NPCSaberblocking): his saber-vs-saber block
qboolean WP_ComputerSaberistBlocking(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	if (ent->r.svFlags & SVF_BOT)
	{
		return wp_npc_saber_blocking(ent);
	}
	return (ent->client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING) != 0 ? qtrue : qfalse;
}

// can this NPC take a kick or slap standing, as SP (wp_saber.cpp BotCanAbsorbKick, 2026-12-22): hit from the front, on the
// ground, able to defend with a saber, and not lying, rolling, attacking, kicking, jumping or losing a saber lock. SP asks
// neither for a slow walk nor for block points: a tired NPC only staggers instead of flipping back. A bot has its own rule
qboolean WP_NPCAbsorbsKick(const gentity_t* defender, const vec3_t push_dir)
{
	vec3_t p_l_angles = { 0 }, p_l_fwd = { 0 };

	if (!defender || !defender->client)
	{
		return qfalse;
	}

	if (defender->r.svFlags & SVF_BOT)
	{
		return defender->client->ps.ManualBlockingFlags & 1 << MBF_NPCKICKBLOCK && BotCanAbsorbKick(defender, push_dir) ? qtrue : qfalse;
	}

	if (defender->s.eType != ET_NPC || !defender->NPC || G_ControlledByPlayer(defender) || G_NPCCinematicNoBlock(defender))
	{
		return qfalse;
	}

	const playerState_t* ps = &defender->client->ps;

	if (defender->health <= 1
		|| BG_InKnockDown(ps->legsAnim)
		|| BG_InKnockDown(ps->torsoAnim)
		|| PM_InRoll(ps)
		|| BG_InFlipBack(ps->torsoAnim)
		|| PM_SuperBreakLoseAnim(ps->torsoAnim)
		|| PM_SuperBreakWinAnim(ps->torsoAnim)
		|| PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->torsoAnim)
		|| PM_SaberInBounce(ps->saberMove)
		|| PM_SaberInKnockaway(ps->saberMove)
		|| PM_SaberInBrokenParry(ps->saberMove)
		|| PM_KickMove(ps->saberMove)
		|| WP_SaberAttacking(defender)
		|| BG_InGrappleMove(ps->torsoAnim)
		|| ps->fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
		|| ps->eFlags2 & EF2_FLYING
		|| ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return qfalse;
	}

	VectorSet(p_l_angles, 0, ps->viewangles[YAW], 0);
	AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);

	return DotProduct(p_l_fwd, push_dir) > 0.2f ? qfalse : qtrue; // not from behind
}

//missile blocks// ============================================================
//  ANIMATION TABLES
// ============================================================

// Back block
static const int block_back_sp[8] =
{
	BOTH_P1_S1_B1_, // fast
	BOTH_P1_S1_B1_,
	BOTH_P1_S1_B1_,
	BOTH_P1_S1_B1_,
	BOTH_P1_S1_B1_,
	BOTH_P1_S1_B1_,
	BOTH_P6_S1_B1_, // dual
	BOTH_P7_S1_B1_  // staff
};

// High right
static const int block_high_right_sp[8] =
{
	BOTH_P1_S1_TR, BOTH_P1_S1_TR, BOTH_P1_S1_TR, BOTH_P1_S1_TR,
	BOTH_P1_S1_TR, BOTH_P1_S1_TR,
	BOTH_P6_S6_TR, // dual
	BOTH_P7_S7_TR  // staff
};

// High left
static const int block_high_left_sp[8] =
{
	BOTH_P1_S1_TL, BOTH_P1_S1_TL, BOTH_P1_S1_TL, BOTH_P1_S1_TL,
	BOTH_P1_S1_TL, BOTH_P1_S1_TL,
	BOTH_P6_S6_TL, // dual
	BOTH_P7_S7_TL  // staff
};

// High center
static const int block_high_center_sp[8] =
{
	BOTH_P1_S1_T_, BOTH_P1_S1_T_, BOTH_P1_S1_T_, BOTH_P1_S1_T_,
	BOTH_P1_S1_T_, BOTH_P1_S1_T_,
	BOTH_P6_S6_T_, // dual
	BOTH_P7_S7_T_  // staff
};

// Low right
static const int block_low_right_sp[8] =
{
	BOTH_P1_S1_TR, BOTH_P1_S1_TR, BOTH_P1_S1_TR, BOTH_P1_S1_TR,
	BOTH_P1_S1_TR, BOTH_P1_S1_TR,
	BOTH_P6_S6_TR,
	BOTH_P7_S7_TR
};

// Low left
static const int block_low_left_sp[8] =
{
	BOTH_P1_S1_TL, BOTH_P1_S1_TL, BOTH_P1_S1_TL, BOTH_P1_S1_TL,
	BOTH_P1_S1_TL, BOTH_P1_S1_TL,
	BOTH_P6_S6_TL,
	BOTH_P7_S7_TL
};

// Low center
static const int block_low_center_sp[8] =
{
	BOTH_P1_S1_T_, BOTH_P1_S1_T_, BOTH_P1_S1_T_, BOTH_P1_S1_T_,
	BOTH_P1_S1_T_, BOTH_P1_S1_T_,
	BOTH_P6_S6_T_,
	BOTH_P7_S7_T_
};

// Back‑right
static const int block_back_right_sp[8] =
{
	BOTH_P1_S1_BR, BOTH_P1_S1_BR, BOTH_P1_S1_BR, BOTH_P1_S1_BR,
	BOTH_P1_S1_BR, BOTH_P1_S1_BR,
	BOTH_P6_S6_BR,
	BOTH_P7_S7_BR
};

// Back‑left
static const int block_back_left_sp[8] =
{
	BOTH_P1_S1_BL, BOTH_P1_S1_BL, BOTH_P1_S1_BL, BOTH_P1_S1_BL,
	BOTH_P1_S1_BL, BOTH_P1_S1_BL,
	BOTH_P6_S6_BL,
	BOTH_P7_S7_BL
};
static qboolean WP_BotFallbackBlock(gentity_t* self)
{
	return (self->health > 0 &&
		(self->r.svFlags & SVF_BOT) &&
		self->client->ps.weapon == WP_SABER);
}

static void WP_PlayBlockAnim(gentity_t* self, const int* table)
{
	const int style = clamp_int(self->client->ps.fd.saberAnimLevel, 0, SS_STAFF);
	const int anim = table[style];

	G_SetAnim(self, &self->client->pers.cmd, SETANIM_TORSO, anim, SETANIM_AFLAG_PACE, 0);
	self->client->ps.weaponTime = Q_irand(300, 600);
}

// ============================================================
//  MAIN FUNCTION (CLEANED)
// ============================================================

qboolean wp_saber_block_non_random_missile(gentity_t* self, vec3_t hitloc, const qboolean missileBlock)
{
	if (!self || !self->client || !hitloc)
		return qfalse;

	// Compute directional info
	vec3_t cl_eye = { 0 }, diff = { 0 }, right = { 0 }, fwdangles = { 0 };
	VectorCopy(self->client->ps.origin, cl_eye);
	cl_eye[2] += self->client->ps.viewheight;

	VectorSubtract(hitloc, cl_eye, diff);
	const float zdiff = diff[2];
	diff[2] = 0;
	VectorNormalize(diff);

	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const qboolean inFront = InFront(hitloc, self->client->ps.origin, self->client->ps.viewangles, -0.7f);

	// Cannot block during weapon raise/drop
	if (self->client->ps.weaponstate == WEAPON_DROPPING ||
		self->client->ps.weaponstate == WEAPON_RAISING)
	{
		return WP_BotFallbackBlock(self);
	}

	// Cannot block during attack, superbreak, broken parry, knockaway, roll
	if (PM_SaberInAttack(self->client->ps.saberMove) ||
		PM_SuperBreakLoseAnim(self->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(self->client->ps.torsoAnim) ||
		PM_SaberInBrokenParry(self->client->ps.saberMove) ||
		PM_SaberInKnockaway(self->client->ps.saberMove) ||
		BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
		return WP_BotFallbackBlock(self);
	}

	// Cannot block during massive bounce or bashed
	if (PM_SaberInMassiveBounce(self->client->ps.torsoAnim) ||
		PM_SaberInBashedAnim(self->client->ps.torsoAnim))
	{
		return WP_BotFallbackBlock(self);
	}

	// Must have block points and force
	if (self->client->ps.fd.blockPoints <= BLOCKPOINTS_FAIL ||
		self->client->ps.fd.forcePower <= BLOCKPOINTS_DANGER)
	{
		return qfalse;
	}

	// ============================================================
	//  BLOCK DIRECTION SELECTION
	// ============================================================

	if (!inFront)
	{
		WP_PlayBlockAnim(self, block_back_sp);
		self->client->ps.saberBlocked = BLOCKED_BACK;
	}
	else if (zdiff > 0)
	{
		if (rightdot > 0.3f)
			WP_PlayBlockAnim(self, block_high_right_sp);
		else if (rightdot < -0.3f)
			WP_PlayBlockAnim(self, block_high_left_sp);
		else
			WP_PlayBlockAnim(self, block_high_center_sp);
	}
	else if (zdiff > -20)
	{
		if (rightdot > 0.1f)
			WP_PlayBlockAnim(self, block_low_right_sp);
		else if (rightdot < -0.1f)
			WP_PlayBlockAnim(self, block_low_left_sp);
		else
			WP_PlayBlockAnim(self, block_low_center_sp);
	}
	else
	{
		if (rightdot >= 0)
			WP_PlayBlockAnim(self, block_back_right_sp);
		else
			WP_PlayBlockAnim(self, block_back_left_sp);
	}

	// ============================================================
	//  MISSILE BLOCK LOGIC
	// ============================================================

	if (missileBlock)
	{
		self->client->ps.saberBlocked =
			WP_MissileBlockForBlock(self->client->ps.saberBlocked);

		self->client->ps.weaponTime = Q_irand(300, 600);
	}

	// Bot parry timing
	if ((self->r.svFlags & SVF_BOT) &&
		self->client->ps.saberBlocked != BLOCKED_NONE)
	{
		const int t = Jedi_ReCalcParryTime(self, EVASION_PARRY);
		if (self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] < level.time + t)
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + t;
	}

	self->client->ps.userInt3 &= ~(1 << FLAG_PREBLOCK);
	return qtrue;
}

qboolean WP_SaberCanBlockThrownSaber(gentity_t* self, vec3_t point, qboolean projectile)
{
	if (!self || !self->client || !point)
	{
		return qfalse;
	}

	// Must be manually blocking unless bot fallback applies
	if (!(((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)))
	{
		// Bots get a simplified fallback: if saber is active, they can block
		if (self->r.svFlags & SVF_BOT)
		{
			return manual_saberblocking(self) ? qtrue : qfalse;
		}
		return qfalse;
	}

	// Cannot block while in broken parry
	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return qfalse;
	}

	// Saber must be in hand
	if (!self->client->ps.saberEntityNum)
	{
		return qfalse;
	}

	// Saber must be active
	if (BG_SabersOff(&self->client->ps))
	{
		return qfalse;
	}

	// Must be using a saber
	if (self->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	// Cannot block while saber is thrown (your own saber in flight)
	if (self->client->ps.saberInFlight)
	{
		return qfalse;
	}

	// If this is a projectile (thrown saber / missile), run the non-random block logic
	if (projectile == qtrue)
	{
		// This function actually plays the block anim and sets saberBlocked.
		return wp_saber_block_non_random_missile(self, point, qtrue);
	}

	// Non-projectile case: allowed to block, let higher-level code decide anim
	return qtrue;
}

qboolean HasSetSaberOnly(void)
{
	int i = 0;
	int w_disable = 0;

	if (level.gametype == GT_JEDIMASTER)
	{
		//set to 0
		return qfalse;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		w_disable = g_duelWeaponDisable.integer;
	}
	else
	{
		w_disable = g_weaponDisable.integer;
	}

	while (i < WP_NUM_OWNABLE_WEAPONS)
	{
		if (!(WP_MASK_HAS(w_disable, i)) &&
			i != WP_SABER && i != WP_NONE)
		{
			return qfalse;
		}

		i++;
	}

	return qtrue;
}

// The kicks (bg_pmove.c, SP's text): whom one may kick. Between two players the teams decide, SP has no second one
qboolean G_KickFoe(const gentity_t* self, const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS && self->s.number < MAX_CLIENTS)
	{
		return ent->client->sess.sessionTeam == TEAM_SPECTATOR || OnSameTeam(self, ent) ? qfalse : qtrue;
	}
	return ent->client->playerTeam == self->client->playerTeam ? qfalse : qtrue;
}

// SP's G_SetEnemy for whom he kicks. A player's enemy in MP is an NPC he looks at, a bot looks for his own
void WP_SetPlayerEnemy(gentity_t* self, gentity_t* foe)
{
	if (self->s.number >= MAX_CLIENTS)
	{
		G_SetEnemy(self, foe);
	}
	else if (!(self->r.svFlags & SVF_BOT))
	{
		if (foe->s.number >= MAX_CLIENTS)
		{
			self->enemy = foe;
		}
		WP_LookAtFoe(self, foe);
	}
}

// SP's gi.EntitiesInBox: pointers instead of numbers
int G_EntitiesInBox(const vec3_t mins, const vec3_t maxs, gentity_t** list, const int max_count)
{
	static int nums[MAX_GENTITIES];
	const int count = trap->EntitiesInBox(mins, maxs, nums, max_count < MAX_GENTITIES ? max_count : MAX_GENTITIES);

	for (int i = 0; i < count; i++)
	{
		list[i] = &g_entities[nums[i]];
	}
	return count;
}

// (2026-12-14) SP PM_AdjustAnglesForBFKick (bg_pangles.cpp, from G_CheckClampUcmd): in the back-and-front kick turn
// him at the enemy in front, after 850 ms with his back at the one behind, 3 degrees a frame, and hold his view
// meanwhile. MP had this call commented out in G_KickSomeMofos (it never did that kick then).
// Called before pmove (ClientThink_real, as the saber lock's turn): SetClientViewAngle's delta takes this frame
void G_AdjustAnglesForBFKick(gentity_t* self)
{
	static int entity_list[MAX_GENTITIES]; // static: no 16 KB on the stack (as SP)

	if (!self || !self->client || self->health <= 0
		|| PM_StyleSaberAnimToBase(self->client->ps.legsAnim, self->client->ps.fd.saberAnimLevel) != BOTH_A7_KICK_BF)
	{
		return;
	}
	const float elapsed_time = BG_AnimLength(self->localAnimIndex, self->client->ps.legsAnim) - self->client->ps.legsTimer;
	if (elapsed_time >= 1500)
	{
		return;
	}
	const qboolean aim_front = elapsed_time < 850 ? qtrue : qfalse;
	const float radius = self->r.maxs[0] * 3.0f + STAFF_KICK_RANGE + 24.0f;
	vec3_t mins, maxs, fwd_angs, v_fwd;
	float best_dist = Q3_INFINITE, best_dot = -1.1f, best_yaw = Q3_INFINITE;

	VectorSet(fwd_angs, 0.0f, self->client->ps.viewangles[YAW], 0.0f);
	AngleVectors(fwd_angs, v_fwd, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->r.currentOrigin[i] - radius;
		maxs[i] = self->r.currentOrigin[i] + radius;
	}
	const int num_listed = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	for (int e = 0; e < num_listed; e++)
	{
		const gentity_t* ent = &g_entities[entity_list[e]];
		vec3_t to_ent;

		// (SP also aims at one dead for less than 2 s; MP has no time of death on the entity)
		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0 || ent->r.ownerNum == self->s.number
			|| !G_KickFoe(self, ent) || PM_InKnockDown(&ent->client->ps))
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, self->r.currentOrigin, to_ent);
		const float dist = VectorNormalize(to_ent);
		if (dist > radius)
		{
			continue;
		}
		if (!aim_front)
		{	// his back at the one behind
			VectorScale(to_ent, -1.0f, to_ent);
		}
		const float dot = DotProduct(to_ent, v_fwd);
		if (dot < 0.0f)
		{
			continue;
		}
		if (dot > best_dot || best_dot - dot < 0.25f && dist < best_dist - 8.0f)
		{
			best_dot = dot;
			best_dist = dist;
			best_yaw = vectoyaw(to_ent);
		}
	}

	vec3_t angles;
	VectorCopy(self->client->ps.viewangles, angles);
	if (best_yaw != Q3_INFINITE && best_yaw != fwd_angs[YAW])
	{
		const float ang_diff = AngleNormalize180(AngleSubtract(best_yaw, fwd_angs[YAW]));
		if (fabs(ang_diff) <= 3.0f)
		{
			angles[YAW] = best_yaw;
		}
		else
		{
			angles[YAW] += ang_diff > 0.0f ? 3.0f : -3.0f;
		}
	}
	// nobody there: his view is held (as SP)
	SetClientViewAngle(self, angles);
}

static void WP_SaberBallisticsTouch(gentity_t* saberent, const gentity_t* other, trace_t* trace)
{
	//touch function for sabers in ballistics mode
	gentity_t* saber_own = &g_entities[saberent->r.ownerNum];

	if (other && other->s.number == saberent->r.ownerNum)
	{
		//racc - we hit our owner, just ignore it.
		return;
	}

	//knock the saber down after impact.
	WP_saberKnockDown(saberent, saber_own, other);
}

//This is the bounce count used for ballistic sabers.  We watch this value to know
//when to make the switch to a simple dropped saber.
#define BALLISTICSABER_BOUNCECOUNT 10
int s_saberBodyDamage[MAX_GENTITIES]; // by saber entity: the damage that repeats (0 = none, a corpse)
int s_saberBodyNextDamage[MAX_GENTITIES]; // by saber entity: when it next repeats
static qboolean s_saberBodyAlive[MAX_GENTITIES]; // by saber entity: the target was alive when it stuck
static int s_saberBodySpawnCount[MAX_GENTITIES]; // by saber entity: the target client's spawn count then

qboolean WP_SaberStuckInBody(const gentity_t* saberEnt)
{
	return (saberEnt->s.eFlags & EF_MISSILE_STICK) && !VectorCompare(saberEnt->s.angles2, vec3_origin) ? qtrue : qfalse;
}

static void WP_SaberFallFromBody(gentity_t* saberEnt, gentity_t* saber_owner)
{
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: falls out at %i\n", level.time);
	}
	saberEnt->s.otherentityNum2 = 0;
	VectorClear(saberEnt->s.angles2);
	VectorClear(saberEnt->s.pos.trDelta);
	VectorClear(saberEnt->s.apos.trDelta);
	saberEnt->speed = 0;
	WP_saberKnockDown(saberEnt, saber_owner, saber_owner);
	// not picked up: it comes back by itself 5-10 s later (DownedSaberThink: MAX_LEAVE_TIME after saberKnockedTime)
	saber_owner->client->saberKnockedTime = level.time + Q_irand(5000, 10000) - MAX_LEAVE_TIME;
}

// the player's throw killed victim: the saber sticks in the body
qboolean WP_SaberTryStickInBody(gentity_t* owner, gentity_t* victim)
{
	return WP_SaberTryStickInBodyDmg(owner, victim, 0);
}

// as above; Yoda's throw (still the player's, Saber Throw 3) also sticks on a hit that did damage without killing:
// that hit (damage) then repeats until the saber falls out or is taken back (WP_SaberBodyStuckDamage)
static qboolean WP_SaberTryStickInBodyDmg(gentity_t* owner, gentity_t* victim, const int damage)
{
	vec3_t flight = { 0 };

	if (!g_saberscanstickinenemy.integer)
	{//move lock: sabers never stick in an enemy
		return qfalse;
	}
	if (!owner || !owner->client || !victim || victim == owner || !victim->client)
	{
		return qfalse;
	}
	if (owner->s.number >= MAX_CLIENTS || owner->r.svFlags & SVF_BOT)
	{//players only
		return qfalse;
	}
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: throw killed %s\n", victim->classname);
	}
	if (owner->client->ps.fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_3
		|| !owner->client->ps.saberInFlight || !owner->client->ps.saberEntityNum)
	{
		return qfalse;
	}
	gentity_t* saberEnt = &g_entities[owner->client->ps.saberEntityNum];
	if (saberEnt->s.pos.trType != TR_LINEAR || saberEnt->s.eFlags & EF_MISSILE_STICK)
	{//not flying under the throw
		return qfalse;
	}

	// the blade points the way the saber was flying: in at the front, out the back
	VectorCopy(saberEnt->s.pos.trDelta, flight);
	if (VectorNormalize(flight) < 1.0f)
	{
		VectorSubtract(victim->r.currentOrigin, saberEnt->r.currentOrigin, flight);
		if (VectorNormalize(flight) < 0.1f)
		{
			return qfalse;
		}
	}

	thrownSaberBallistics(saberEnt, owner, qtrue);
	saberEnt->s.otherentityNum2 = victim->s.number;
	VectorCopy(flight, saberEnt->s.angles2);
	saberEnt->genericValue14 = level.time + Q_irand(2000, 5000);
	// still alive (Yoda's throw): the hit repeats while it is stuck
	s_saberBodyAlive[saberEnt->s.number] = victim->health > 0 ? qtrue : qfalse;
	s_saberBodyDamage[saberEnt->s.number] = victim->health > 0 && damage > 0 ? damage : 0;
	s_saberBodyNextDamage[saberEnt->s.number] = level.time + SABER_BODY_DAMAGE_INTERVAL;
	s_saberBodySpawnCount[saberEnt->s.number] = victim->s.number < MAX_CLIENTS ? victim->client->ps.persistant[PERS_SPAWN_COUNT] : 0;
	G_SetOrigin(saberEnt, victim->r.currentOrigin);
	trap->LinkEntity((sharedEntity_t*)saberEnt);
	G_Sound(saberEnt, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_impale_sizzle.mp3")); // the impale sizzle, once, as the thrown saber sticks in the body (DH 2026-11-01)

	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("SABER BODY STICK: stuck in %s at %i\n", victim->classname, level.time);
	}
	return qtrue;
}

// the body the saber is stuck in respawned: a client with a new spawn, or a corpse that is alive again
static qboolean WP_SaberBodyRespawned(const gentity_t* saberEnt, const gentity_t* body)
{
	const int n = saberEnt->s.number;
	if (body->s.number < MAX_CLIENTS&& body->client->ps.persistant[PERS_SPAWN_COUNT] != s_saberBodySpawnCount[n])
	{
		return qtrue;
	}
	return !s_saberBodyAlive[n] && body->health > 0 ? qtrue : qfalse;
}

static void WP_SaberBallisticsThink(gentity_t* saberEnt)
{
	//think function for sabers in ballistics mode
	//G_RunObject(saberEnt);

	saberEnt->nextthink = level.time;

	if (saberEnt->r.ownerNum == ENTITYNUM_NONE
		|| !g_entities[saberEnt->r.ownerNum].inuse || !g_entities[saberEnt->r.ownerNum].client)
	{//the owner is gone (left the game): a dead saber, as DownedSaberThink
		MakeDeadSaber(saberEnt);
		saberEnt->think = G_FreeEntity;
		saberEnt->nextthink = level.time;
		return;
	}

	if (WP_SaberStuckInBody(saberEnt))
	{
		gentity_t* saber_owner = &g_entities[saberEnt->r.ownerNum];
		gentity_t* body = &g_entities[saberEnt->s.otherentityNum2];

		if (saber_owner->health <= 0 || level.time >= saberEnt->genericValue14
			|| !body->inuse || !body->client || WP_SaberBodyRespawned(saberEnt, body)) // gone, or respawned
		{
			WP_SaberFallFromBody(saberEnt, saber_owner);
			return;
		}
		// the server keeps it at the body (pickup range); the clients draw it on the chest bone. 2026-12-22: at its chest,
		// when the server's physics moves the body - one that a grip holds hangs up to 80 units behind its entity, and
		// taken back or falling out the saber started there
		{
			vec3_t place = { 0 }, hips = { 0 }, chest = { 0 }, front = { 0 };
			VectorCopy(body->r.currentOrigin, place);
			if (G_JoltRagLies(body, hips, chest, front))
			{
				VectorCopy(chest, place);
			}
			G_SetOrigin(saberEnt, place);
		}
		trap->LinkEntity((sharedEntity_t*)saberEnt);
		// Yoda's throw in a living target: keeps hurting it
		WP_SaberBodyStuckDamage(saberEnt, saber_owner, body);
	}

	if (saberEnt->s.eFlags & EF_MISSILE_STICK)
	{
		vec3_t dir = { 0 };
		gentity_t* saber_owner = &g_entities[saberEnt->r.ownerNum];

		//racc - Apparently pos1 is the hand bolt.
		VectorSubtract(saber_owner->r.currentOrigin, saberEnt->r.currentOrigin, dir);

		const float owner_len = VectorLength(dir);

		if (owner_len <= 32)
		{
			//racc - picked up the saber.
			G_Sound(saberEnt, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));
			WP_SaberCaught(saber_owner, saberEnt);

			saberEnt->s.eFlags &= ~EF_MISSILE_STICK;
			WP_saberReactivate(saberEnt, saber_owner);

			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;

			saberEnt->r.contents = CONTENTS_LIGHTSABER;

			saberEnt->touch = WP_SaberGotHit;

			saberEnt->think = WP_SaberUpdateSelf;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time + 50;
			WP_SaberRemoveG2Model(saberEnt);

			saber_owner->client->ps.saberEntityNum = saber_owner->client->saberStoredIndex;
			return;
		}
		if (saber_owner->client->pers.cmd.buttons & BUTTON_ATTACK
			&& level.time >= saber_owner->client->saberKnockedTime // SP: SES_STUCK_RETRIEVE_DELAY after it stuck (2026-12-15)
			&& !(saber_owner->client->pers.cmd.buttons & BUTTON_BLOCK)
			&& !(saber_owner->r.svFlags & SVF_BOT))
		{
			//we want to pull the saber back.
			saberEnt->s.eFlags &= ~EF_MISSILE_STICK;

			WP_saberReactivate(saberEnt, saber_owner);

			saberEnt->touch = WP_SaberGotHit;

			saberEnt->think = WP_saberBackToOwner;
			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;

			saberEnt->r.contents = CONTENTS_LIGHTSABER;
		}
		else if (level.time - saber_owner->client->saberKnockedTime > (saber_owner->r.svFlags & SVF_BOT
			? MAX_LEAVE_TIME : SABER_STUCK_TIME - SABER_RETRIEVE_DELAY)) // a player's: SP's SES_STUCK_TIME (2026-12-15)
		{
			//We left it too long.  Just have it turn off and fall to the ground.
			VectorClear(saberEnt->s.pos.trDelta);
			VectorClear(saberEnt->s.apos.trDelta);
			saberEnt->speed = 0;
			WP_saberKnockDown(saberEnt, saber_owner, saber_owner);
		}
	}
	else
	{
		//flying thru the air
		gentity_t* saberOwn = &g_entities[saberEnt->r.ownerNum];
		if (saberEnt->bounceCount != BALLISTICSABER_BOUNCECOUNT)
		{
			//we've hit an object and bounced off it, go to dead saber mode
			WP_saberKnockDown(saberEnt, saberOwn, saberOwn);
		}
		else if (!(saberOwn->r.svFlags & SVF_BOT) && saberOwn->health > 0 && saberOwn->client->ps.saberInFlight
			&& saberOwn->client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2
			&& saberOwn->client->pers.cmd.buttons & BUTTON_ATTACK && !(saberOwn->client->pers.cmd.buttons & BUTTON_BLOCK)
			&& !BG_HasYsalamiri(level.gametype, &saberOwn->client->ps)
			&& BG_CanUseFPNow(level.gametype, &saberOwn->client->ps, level.time, FP_SABERTHROW)
			&& !WP_SaberThrowCantComeBack(saberOwn))
		{
			// (Jace 2026-12-18) a player's saber throw 2 / 3 that fell past the point of return: attack before it reaches
			// the floor calls it back to his hand
			WP_saberReactivate(saberEnt, saberOwn);
			saberEnt->touch = WP_SaberGotHit;
			saberEnt->think = WP_saberBackToOwner;
			saberEnt->speed = 0;
			saberEnt->genericValue5 = 0;
			saberEnt->nextthink = level.time;
			saberEnt->r.contents = CONTENTS_LIGHTSABER;
		}
		else
		{
			G_RunObject(saberEnt);
		}
	}
}

void thrownSaberBallistics(gentity_t* saberEnt, const gentity_t* saber_own, const qboolean stuck)
{
	//this function converts the saber from thrown saber that's being held on course by the force into a saber that's just ballastically moving.
	const saberInfo_t* saber1 = BG_MySaber(saber_own->clientNum, 0);

	if (stuck)
	{
		//lightsaber is stuck in something, just hang there.
		VectorClear(saberEnt->s.pos.trDelta);
		VectorClear(saberEnt->s.apos.trDelta);

		//set the sticky eflag
		saberEnt->s.eFlags = EF_MISSILE_STICK;

		//don't move at all.
		saberEnt->s.pos.trType = TR_STATIONARY;
		saberEnt->s.apos.trType = TR_STATIONARY;

		//set the force retrieve timer so we'll know when to pull it out
		//of the object with the force/turn off saber.
		if (saber_own->r.svFlags & SVF_BOT)
		{
			saber_own->client->saberKnockedTime = level.time + SABER_BOTRETRIEVE_DELAY;
		}
		else
		{
			saber_own->client->saberKnockedTime = level.time + SABER_RETRIEVE_DELAY;
		}

		//no more loop sound!
		saberEnt->s.loopSound = saber_own->client->saber[0].soundLoop;
		saberEnt->s.loopIsSoundset = qfalse;

		//don't actually bounce on impact with walls.
		saberEnt->bounceCount = 0;

		// Make sure WP_SaberBallisticsThink runs again
		saberEnt->think = WP_SaberBallisticsThink;
		saberEnt->nextthink = level.time + 50;
	}
	else
	{
		//otherwise, just move by normal ballistic physics
		//spin just like we were in our saber throw.

		// Ballistic movement (gravity + spin)
		WP_SaberThrowSpin(saberEnt, saber_own); // (g_overpoweredsaberthrow)

		//but now gravity has an effect.
		saberEnt->s.pos.trType = TR_GRAVITY;

		//clear the entity flags
		saberEnt->s.eFlags = 0;

		saberEnt->bounceCount = BALLISTICSABER_BOUNCECOUNT;
	}

	//set up for saber style bouncing
	saberEnt->flags |= FL_BOUNCE_HALF;

	//set transect timers and initial positions
	saberEnt->s.apos.trTime = level.time;
	VectorCopy(saberEnt->r.currentAngles, saberEnt->s.apos.trBase);

	saberEnt->s.pos.trTime = level.time;
	VectorCopy(saberEnt->r.currentOrigin, saberEnt->s.pos.trBase);

	if (!stuck && WP_SPSaberThrow(saber_own))
	{
		WP_LostSaberGoesOut(saberEnt, &g_entities[saber_own->s.number]);
	}

	//let the player know that they've lost control of the saber.
	saber_own->client->ps.saberEntityNum = 0;
	saberEnt->aimDebounceTime = stuck ? level.time : 0; // (it sticks, or falls: DownedSaberThink)

	//set the appropriate function pointer stuff
	saberEnt->think = WP_SaberBallisticsThink;
	saberEnt->touch = WP_SaberBallisticsTouch;
	saberEnt->nextthink = level.time + FRAMETIME;

	trap->LinkEntity((sharedEntity_t*)saberEnt);

	//add the saber model to our gentity ghoul2 instance
	WP_SaberAddG2Model(saberEnt, saber_own->client->saber[0].model,
		saber_own->client->saber[0].skin);

	saberEnt->s.modelGhoul2 = 1;
	saberEnt->s.g2radius = 20;

	saberEnt->s.eType = ET_MISSILE;
	saberEnt->s.weapon = WP_SABER;
	saberEnt->s.owner = saber_own->s.number; // the clients draw the blades with the owner's saber (CG_Missile)
	saberEnt->s.otherentityNum2 = 0;
	VectorClear(saberEnt->s.angles2); // not stuck in a body (WP_SaberTryStickInBody sets it after this)
}

void DebounceSaberImpact(const gentity_t* self, const gentity_t* other_saberer, const int rsaber_num,
	const int rblade_num, const int sabimpactentity_num)
{
	//this function adds the necessary denounces for saber impacts so that we can do
	//consistant damage to players

	//add basic saber impact debounce
	self->client->sabimpact[rsaber_num][rblade_num].entityNum = sabimpactentity_num;
	self->client->sabimpact[rsaber_num][rblade_num].Debounce = level.time;

	if (other_saberer)
	{
		//we hit an enemy saber so update our sabimpactdebounce data with that info for us and the enemy.
		self->client->sabimpact[rsaber_num][rblade_num].saberNum = self->client->lastSaberCollided;
		self->client->sabimpact[rsaber_num][rblade_num].bladeNum = self->client->lastBladeCollided;

		if (self->client->lastSaberCollided < 0 || self->client->lastBladeCollided < 0)
		{
			return; // (nobody knows which of his blades it was)
		}
		//Also add this impact to the otherowner so he doesn't do do his behavior rolls twice.
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].entityNum =
			self->client->ps.saberEntityNum;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].Debounce =
			level.time;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].saberNum =
			rsaber_num;
		other_saberer->client->sabimpact[self->client->lastSaberCollided][self->client->lastBladeCollided].bladeNum =
			rblade_num;
	}
	else
	{
		//blank out the saber blade impact stuff since we didn't hit another guy's saber
		self->client->sabimpact[rsaber_num][rblade_num].saberNum = -1;
		self->client->sabimpact[rsaber_num][rblade_num].bladeNum = -1;
	}
}

qboolean WP_SaberIsOff(const gentity_t* self, const int saberNum)
{
	//this function checks to see if a given saber is off.
	switch (self->client->ps.saberHolstered)
	{
	case 0:
		//all sabers on
		return qfalse;

	case 1:
		//one saber off, one saber on, depends on situation.
	{
		//one saber off, one saber on, depends on situation.
		if (self->client->ps.fd.saberAnimLevel == SS_DUAL && self->client->ps.saberInFlight && !self->client->ps.
			saberEntityNum)
		{
			//special case where the secondary blade is lit instead of the primary
			if (saberNum == 0)
			{
				//primary is off
				return qtrue;
			}
			//secondary is on
			return qfalse;
		}
		//the normal case
		if (saberNum == 0)
		{
			//primary is on
			return qfalse;
		}
		//secondary is off
		return qtrue;
	}
	case 2:
		//all sabers off
		return qtrue;
	default:
		return qtrue;
	}
}

qboolean WP_BladeIsOff(const gentity_t* self, const int saberNum, const int bladeNum)
{
	//checks to see if a given saber blade is supposed to be off.  This function does not check to see if the
	//saber or saber blade actually exists.

	//We have this function to account for the special cases with dual sabers where one saber has been dropped.

	if (saberNum > 0)
	{
		//secondary sabers are all on/all off.
		if (WP_SaberIsOff(self, saberNum))
		{
			//blades are all off
			return qtrue;
		}
		//blades are all on
		return qfalse;
	}
	//primary blade
	//based on number of blades on saber
	if (WP_SaberIsOff(self, saberNum)) //This function accounts for the weird saber throw situations.
	{
		//saber is off, all blades are off
		return qtrue;
	}
	//saber is on, secondary blades status is based on saberHolstered value.
	if (bladeNum > 0 && self->client->ps.saberHolstered == 1)
	{
		//secondaries are off
		return qtrue;
	}
	//blade is on.
	return qfalse;
}

qboolean wp_using_dual_saber_as_primary(const playerState_t* ps)
{
	//indicates that the player is in the very special case of using their dual saber
	//as their primary saber when their primary saber is dropped.
	if (ps->fd.saberAnimLevel == SS_DUAL
		&& ps->saberInFlight
		&& ps->saberHolstered)
	{
		return qtrue;
	}

	return qfalse;
}
