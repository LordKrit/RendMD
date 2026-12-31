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

#include "b_local.h"
#include "w_saber.h"
#include "ai_main.h"
#include "teams.h"
#include "g_public.h"
#include "anims.h"
#include <math.h>
#include "g_team.h"
#include "b_public.h"
#include "surfaceflags.h"
#include "bg_vehicles.h"
#include "bg_weapons.h"
#include <string.h>
#include "g_local.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include <assert.h>
#include <qcommon/q_color.h>
#include "bg_saga.h"
#include "g_things.h"
#include <qcommon/q_string.h>
#include "bg_public.h"
#include "game/md_force.h"
extern void ForceShootLightning(gentity_t* self);
extern void G_AngerAlert(const gentity_t* self);
extern void G_LetGoOfLedge(const gentity_t* ent);
extern qboolean PlayerisResistingForceThrow(const gentity_t* player, gentity_t* attacker);
extern void PushDamage(gentity_t* self, gentity_t* enemy, vec3_t location, const int damageLevel);
extern void RepulseDamage(gentity_t* self, gentity_t* enemy, vec3_t location, const int damageLevel);
extern void WP_FireDestruction(gentity_t* ent, const int force_level);
extern void WP_ForceArcDamage(gentity_t* self, const int dmg, const qboolean crack);
extern void WP_ForceArcGrab(const gentity_t* self, const gentity_t* main, const forcePowers_t power);
extern void WP_ForceArcHold(gentity_t* self, const forcePowers_t power);
extern void WP_ForceArcRelease(const gentity_t* self);
extern int WP_GetVelocityForForceJump(gentity_t* self, vec3_t jumpVel, const usercmd_t* ucmd);
extern void WP_GraspChokeAnim(const gentity_t* self, gentity_t* ent, const int parts);

#define METROID_JUMP 1
//NEEDED FOR MIND-TRICK on NPCS=========================================================
extern void NPC_PlayConfusionSound(gentity_t* self);
extern void npc_jedi_play_confusion_sound(const gentity_t* self);
extern void BG_ReduceSaberMishapLevel(playerState_t* ps);
extern void G_ReflectMissileAuto(const gentity_t* ent, gentity_t* missile, vec3_t forward);
extern void g_reflect_missile_bot(const gentity_t* ent, gentity_t* missile, vec3_t forward);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void Boba_EndWristMissile(const gentity_t* self, int which_missile);
extern bot_state_t* botstates[MAX_CLIENTS];
extern void player_Freeze(const gentity_t* self);
extern void Player_CheckFreeze(const gentity_t* self);
extern qboolean PM_ForceUsingSaberAnim(int anim);
extern qboolean PM_InWallHoldMove(int anim);
extern void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward);

int speedLoopSound = 0;
int rageLoopSound = 0;
int protectLoopSound = 0;
int absorbLoopSound = 0;
int seeLoopSound = 0;
int ysalamiriLoopSound = 0;
int darkstasisLoopSound = 0;

#define FORCE_SPEED_DURATION_FORCE_LEVEL_1 1500.0f
#define FORCE_SPEED_DURATION_FORCE_LEVEL_2 2000.0f
#define FORCE_SPEED_DURATION_FORCE_LEVEL_3 10000.0f

int ForceShootDrain(gentity_t* self);

gentity_t* G_PreDefSound(vec3_t org, const int pdSound)
{
	gentity_t* te = G_TempEntity(org, EV_PREDEFSOUND);
	te->s.eventParm = pdSound;
	VectorCopy(org, te->s.origin);

	return te;
}

static qboolean CheckPushItem(const gentity_t* ent)
{
	if (!ent->item)
		return qfalse;

	if (ent->item->giType == IT_AMMO ||
		ent->item->giType == IT_HEALTH ||
		ent->item->giType == IT_ARMOR ||
		ent->item->giType == IT_HOLDABLE)
	{
		return qtrue; // these don't have placeholders
	}

	if (ent->item->giType == IT_WEAPON
		|| g_pushitems.integer == 2 && ent->item->giType == IT_TEAM || ent->item->giType == IT_POWERUP)
	{
		// check for if dropped item
		if (ent->r.svFlags & EF_DROPPEDWEAPON)
		{
			return qtrue; // these don't have placeholders
		}
		if (ent->flags & FL_DROPPED_ITEM)
		{
			return qtrue; // these don't have placeholders
		}
	}

	return qfalse;
}

const int forcePowerMinRank[NUM_FORCE_POWER_LEVELS][NUM_FORCE_POWERS] = //0 == neutral
{
	{
		999, //FP_HEAL,//instant
		999, //FP_LEVITATION,//hold/duration
		999, //FP_SPEED,//duration
		999, //FP_PUSH,//hold/duration
		999, //FP_PULL,//hold/duration
		999, //FP_TELEPATHY,//instant
		999, //FP_GRIP,//hold/duration
		999, //FP_LIGHTNING,//hold/duration
		999, //FP_RAGE,//duration
		999, //FP_PROTECT,//duration
		999, //FP_ABSORB,//duration
		999, //FP_TEAM_HEAL,//instant
		999, //FP_TEAM_FORCE,//instant
		999, //FP_DRAIN,//hold/duration
		999, //FP_SEE,//duration
		999, //FP_SABER_OFFENSE,
		999, //FP_SABER_DEFENSE,
		999, //FP_SABERTHROW,
		999, //FP_STASIS
		999, //FP_DESTRUCTION
		999, //FP_GRASP
		999, //FP_REPULSE
		999, //FP_LIGHTNING_STRIKE
		999, //FP_FEAR
		999, //FP_DEADLYSIGHT
		999, //FP_BLAST
		999, //FP_INSANITY
		999, //FP_BLINDING
		999, //FP_DARK_STASIS
		999 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		0, //FP_SABER_OFFENSE,
		0, //FP_SABER_DEFENSE,
		0, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		5, //FP_SABER_OFFENSE,
		5, //FP_SABER_DEFENSE,
		5, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	},
	{
		10, //FP_HEAL,//instant
		0, //FP_LEVITATION,//hold/duration
		0, //FP_SPEED,//duration
		0, //FP_PUSH,//hold/duration
		0, //FP_PULL,//hold/duration
		10, //FP_TELEPATHY,//instant
		15, //FP_GRIP,//hold/duration
		10, //FP_LIGHTNING,//hold/duration
		15, //FP_RAGE,//duration
		15, //FP_PROTECT,//duration
		15, //FP_ABSORB,//duration
		10, //FP_TEAM_HEAL,//instant
		10, //FP_TEAM_FORCE,//instant
		10, //FP_DRAIN,//hold/duration
		5, //FP_SEE,//duration
		10, //FP_SABER_OFFENSE,
		10, //FP_SABER_DEFENSE,
		10, //FP_SABERTHROW,
		10, //FP_STASIS
		15, //FP_DESTRUCTION
		15, //FP_GRASP
		10, //FP_REPULSE
		10, //FP_LIGHTNING_STRIKE
		15, //FP_FEAR
		15, //FP_DEADLYSIGHT
		10, //FP_BLAST
		15, //FP_INSANITY
		10, //FP_BLINDING
		10, //FP_DARK_STASIS
		5 //FP_PROJECTION
		//NUM_FORCE_POWERS
	}
};

static const int mindTrickTime[NUM_FORCE_POWER_LEVELS] = { 0, 5000, 10000, 15000 };
static const int mindTrickTimeSP[NUM_FORCE_POWER_LEVELS] = { 0, 10000, 15000, 30000 }; // SP's, for fear too

float forcePushCone[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	1.0f,
	0.8f,
	0.6f
};

float forcePullCone[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	1.0f,
	1.0f,
	0.8f
};

static const float forceSpeedValue[NUM_FORCE_POWER_LEVELS] =
{
	1.0f, //none
	0.75f,
	0.5f,
	0.25f
};

// SP's Force speed and rage slow the world down (0.75 / 0.5 / 0.25 of its speed, rage a level later) and leave the player as
// he is (bg_pmove.c BG_ForceMoveMod). With SP's numbers for the Force, and only in a SOLO mission (dennis 2026-12-24): in no
// other game does anything here touch the time. There speed makes him 1.7 times as fast, for as long as SP's player has it.
// This is the scale the world gets while he uses the power, and what it takes of the power's time (NPCs: as SP)
float WP_ForceWorldScale(const gentity_t* self, const forcePowers_t power)
{
	const int lvl = self->client->ps.fd.forcePowerLevel[power] - (power == FP_RAGE ? 1 : 0);

	if (lvl < FORCE_LEVEL_1 || self->s.number < MAX_CLIENTS && (!bg_spForce || !G_SlowMoPlayer(self) || !G_MissionSolo()))
	{
		return 1.0f;
	}
	return forceSpeedValue[lvl > FORCE_LEVEL_3 ? FORCE_LEVEL_3 : lvl];
}

// how long a power keeps his hand busy: as short as ever where Force speed slows the world down (SP)
static int WP_HandTime(const gentity_t* self, const int msec)
{
	return (int)(msec / BG_ForceAnimMod(self->client->ps.fd.forcePowersActive, -1));
}

// SP: a power's gesture takes the whole body only of who stands quite still, neither ducked nor knocked down
static int WP_CastParts(const gentity_t* self)
{
	return !PM_InKnockDown(&self->client->ps) && !(self->client->ps.pm_flags & PMF_DUCKED)
		&& !VectorLengthSquared(self->client->ps.velocity) ? SETANIM_BOTH : SETANIM_TORSO;
}

// both hands are free: no weapon, fists or the saber put out
static qboolean WP_BareHands(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;

	return ps->weapon == WP_NONE || ps->weapon == WP_MELEE || ps->weapon == WP_SABER && BG_SabersOff(ps) ? qtrue : qfalse;
}

// SP (ForceRepulse): only Starkiller's push in the air with free hands goes all around him. MP's other game types: everybody's, and
// a pull too
static qboolean WP_ThrowRepulses(const gentity_t* self, const qboolean pull)
{
	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE || !WP_BareHands(self))
	{
		return qfalse;
	}
	return !bg_spForce || !pull && (self->client->NPC_class == CLASS_GALEN
		|| self->s.number < MAX_CLIENTS && self->client->ps.animStyle == ANIMSTYLE_GALEN_MAREK) ? qtrue : qfalse;
}

// SP: a push, stasis, destruction and blast come out of both hands when they are free (in the air with airAnim, -1: as on the
// ground), out of the left one when he holds a weapon or stands there held by somebody
static int WP_PushClip(const gentity_t* self, const int airAnim)
{
	if (!WP_BareHands(self))
	{
		return BOTH_FORCEPUSH;
	}
	if (airAnim != -1 && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return airAnim;
	}
	if (self->client->ps.fd.forceGripBeingGripped > level.time)
	{
		return BOTH_FORCEPUSH;
	}
	return G_EntAnims(self)[BOTH_DUAL_PUSH].numFrames > 0 ? BOTH_DUAL_PUSH : BOTH_2HANDPUSH; // (Raven's, for an anim set without SP's)
}

// (2026-12-27, md_force.h) SP: the pose of a power that he holds, or its gesture, a figure's own one for its stance
void WP_ForcePoseAnim(gentity_t* self, const int anim, const int moreFlags)
{
	const playerState_t* ps = &self->client->ps;
	const animation_t* animations = G_EntAnims(self);
	const int parts = BG_ForcePoseParts(ps, animations, anim, moreFlags & SETANIM_FLAG_RESTART ? qtrue : qfalse);

	G_SetAnim(self, &self->client->pers.cmd, parts, BG_ForceClip(ps, animations, anim),
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | moreFlags, 0);
}

// SP (WP_ForceGripReleaseAnim): the arm comes back as the grasp ends, or as he reached out for nobody
static void WP_GripReleaseAnim(gentity_t* self)
{
	if (BG_UnstyleAnim(self->client->ps.torsoAnim) != BOTH_FORCEGRIP_HOLD)
	{
		return;
	}
	const int release = BG_GripRelease(&self->client->ps, G_EntAnims(self)); // (the grasp's, where he held with that)

	if (BG_HasForceClip(&self->client->ps, G_EntAnims(self), release))
	{
		WP_ForcePoseAnim(self, release, 0);
	}
	else
	{
		G_SetAnim(self, NULL, SETANIM_BOTH, BOTH_FORCEGRIP_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
}

// SP: weaponTime alone keeps him from the next power. The arm that still holds the lightning, a drain or a grip up doesn't, nor does
// the one that comes back from it
qboolean WP_HandFree(const gentity_t* self)
{
	const int hand = self->client->ps.forceHandExtend;

	return hand == HANDEXTEND_NONE || (bg_spForce || self->s.number >= MAX_CLIENTS)
		&& (hand == HANDEXTEND_FORCE_HOLD || hand == HANDEXTEND_WEAPONREADY) ? qtrue : qfalse;
}

// he holds the key of the lightning or a drain, or his script does
static qboolean WP_HoldsForceKey(const gentity_t* self, const forcePowers_t power)
{
	const usercmd_t* cmd = &self->client->pers.cmd;

	return self->client->ps.fd.forcePowersActive & 1 << power && (self->client->forcePowersForced & 1 << power
		|| cmd->buttons & (power == FP_LIGHTNING ? BUTTON_FORCE_LIGHTNING : BUTTON_FORCE_DRAIN)
		|| cmd->buttons & BUTTON_FORCEPOWER && self->client->ps.fd.forcePowerSelected == power) ? qtrue : qfalse;
}

// The clips his arm goes out with for the lightning above level 1 and holds it. qtrue: they are the figure's own (md_force.h)
static qboolean WP_LightningClips(const gentity_t* self, int* start, int* hold)
{
	const playerState_t* ps = &self->client->ps;
	const qboolean both_hands = ps->fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2 && WP_BareHands(self) ? qtrue : qfalse;

	*start = both_hands ? BOTH_FORCE_2HANDEDLIGHTNING_START : BOTH_FORCELIGHTNING_START;
	*hold = both_hands ? BOTH_FORCE_2HANDEDLIGHTNING_HOLD : BOTH_FORCELIGHTNING_HOLD;
	return (!both_hands || ps->animStyle == ANIMSTYLE_PALPATINE) && BG_HasForceClip(ps, G_EntAnims(self), BOTH_FORCELIGHTNING_START)
		? qtrue : qfalse;
}

// SP: while he holds the key of the lightning or a drain its pose is back on his arms in the same frame, whatever else he begins
// with them, a figure's own one as long as the lightning goes on. That one starts anew
static qboolean WP_PoseGoesOn(gentity_t* self)
{
	int start = 0, hold = 0;

	if (self->client->ps.forceHandExtend != HANDEXTEND_FORCE_HOLD || !WP_HandFree(self))
	{
		return qfalse;
	}
	if (WP_HoldsForceKey(self, FP_DRAIN))
	{
		return qtrue;
	}
	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING))
	{
		return qfalse;
	}
	if (WP_LightningClips(self, &start, &hold))
	{
		if (!G_ScriptForcesTorsoAnim(self->s.number))
		{
			WP_ForcePoseAnim(self, start, SETANIM_FLAG_RESTART);
		}
		return qtrue;
	}
	return WP_HoldsForceKey(self, FP_LIGHTNING);
}

// The hand is away from the power that it holds. SP: a push, a pull or the saber he catches doesn't end the lightning or a drain. It runs on
// for its time, and his arm goes up again if he still holds the key, or presses it anew
static qboolean WP_HandLeftPower(gentity_t* self, const forcePowers_t power)
{
	playerState_t* ps = &self->client->ps;

	if (ps->forceHandExtend == HANDEXTEND_FORCE_HOLD)
	{
		return qfalse;
	}
	if (!bg_spForce && self->s.number < MAX_CLIENTS || ps->forceHandExtend != HANDEXTEND_NONE
		&& ps->forceHandExtend != HANDEXTEND_FORCEPUSH && ps->forceHandExtend != HANDEXTEND_FORCEPULL
		&& ps->forceHandExtend != HANDEXTEND_SABERCATCH)
	{
		return qtrue;
	}
	if (WP_HoldsForceKey(self, power))
	{
		ps->forceHandExtend = HANDEXTEND_FORCE_HOLD;
		ps->forceHandExtendTime = level.time + 20000;
	}
	return qfalse;
}

// A power that he held is over, his hand comes back. SP: while it holds another one too only its clip plays, and none when he reaches
// out for somebody already
static void WP_HandComesBack(gentity_t* self, const forcePowers_t power)
{
	playerState_t* ps = &self->client->ps;

	if (ps->forceHandExtend != HANDEXTEND_FORCE_HOLD)
	{
		return;
	}
	if (bg_spForce || self->s.number >= MAX_CLIENTS)
	{
		const int pose = BG_UnstyleAnim(ps->torsoAnim);

		if (ps->fd.forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_DRAIN))
		{
			if (power == FP_DRAIN && pose == BOTH_FORCE_DRAIN_HOLD)
			{
				WP_ForcePoseAnim(self, BOTH_FORCE_DRAIN_RELEASE, 0);
			}
			else if (power == FP_LIGHTNING && (pose == BOTH_FORCELIGHTNING_HOLD || pose == BOTH_FORCELIGHTNING_START))
			{
				WP_ForcePoseAnim(self, BOTH_FORCELIGHTNING_RELEASE, 0);
			}
			else if (power == FP_LIGHTNING && (pose == BOTH_FORCE_2HANDEDLIGHTNING_HOLD || pose == BOTH_FORCE_2HANDEDLIGHTNING_START))
			{
				WP_ForcePoseAnim(self, BOTH_FORCE_2HANDEDLIGHTNING_RELEASE, 0);
			}
			return;
		}
		if (power != FP_GRIP && pose == BOTH_FORCEGRIP_HOLD)
		{
			ps->forceHandExtend = HANDEXTEND_NONE;
			return;
		}
	}
	ps->forceHandExtendTime = 0;
}

// SP (WP_ForceGripReachAnim, WP_ForceGripReachEnd): he reaches out for nobody. The standard pose is over in a quarter of a second, a
// figure's own one lasts as long as he may hold somebody: his arm comes back by itself then
static int gripReachTime[MAX_GENTITIES];

static void WP_GripReachAnim(gentity_t* self, const int pose)
{
	if (WP_PoseGoesOn(self))
	{
		return; // (his arm holds the lightning or a drain)
	}
	WP_ForcePoseAnim(self, pose, 0);
	// (the grasp's start is shorter than that: out of its end)
	gripReachTime[self->s.number] = !BG_HasForceClip(&self->client->ps, G_EntAnims(self), pose) ? 0
		: level.time + (MD_GraspAnim(self->client->ps.torsoAnim) == MD_GRASP_START ? Q_min(500, self->client->ps.torsoTimer - 50) : 500);
}

static void WP_GripReachEnd(gentity_t* self)
{
	int* until = &gripReachTime[self->s.number];

	if (!*until)
	{
		return;
	}
	if (self->client->ps.fd.forcePowersActive & (1 << FP_GRIP | 1 << FP_GRASP) || *until > level.time + 500) // (or from another map)
	{
		*until = 0;
	}
	else if (*until <= level.time)
	{
		*until = 0;
		WP_GripReleaseAnim(self);
	}
}

// SP (ForceThrow_MD): the gesture of a push or a pull is chosen once, at the throw, and starts anew each time. The hand is busy for
// msec, the rest of the clip plays on. Returns the clip's time
static int WP_ThrowGesture(gentity_t* self, const int hand, const int want, const int msec)
{
	playerState_t* ps = &self->client->ps;
	const int anim = BG_ForceClip(ps, G_EntAnims(self), want); // (2026-12-27: a figure's own one for its stance, out of one hand)
	const qboolean poses = WP_PoseGoesOn(self);
	int clip_time = 0;

	if (poses)
	{
		// (SP: his arm stays with the lightning or the drain, only the legs show the throw)
		const animation_t* clip = &G_EntAnims(self)[anim];

		clip_time = (clip->numFrames - 1) * abs(clip->frameLerp);
		if (WP_CastParts(self) == SETANIM_BOTH && !(ps->legsAnim == ps->torsoAnim && ps->legsTimer > 0))
		{
			G_SetAnim(self, NULL, SETANIM_LEGS, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART, 0);
		}
	}
	else
	{
		ps->forceHandExtend = hand;
		ps->forceHandExtendTime = level.time + WP_HandTime(self, msec);
		if (!G_ScriptForcesTorsoAnim(self->s.number))
		{
			G_SetAnim(self, NULL, WP_CastParts(self), anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART, 0);
		}
		clip_time = Q_max(0, ps->torsoTimer);
	}
	ps->saberMove = ps->saberBounceMove = LS_READY;
	ps->saberBlocked = BLOCKED_NONE;
	if (bg_spForce || self->s.eType == ET_NPC)
	{
		ps->weaponTime = WP_HandTime(self, msec); // (SP: it runs out with his commands, bg_pmove.c PM_Weapon)
	}

	// his hands glow until half a second after the clip
	const int glow = level.time + clip_time + 500;

	ps->powerups[PW_DISINT_4] = ps->powerups[PW_FORCE_PUSH] = glow;
	ps->powerups[PW_PULL] = hand == HANDEXTEND_FORCEPULL ? glow : 0;
	if (anim == BOTH_DUAL_PUSH || anim == BOTH_2HANDPUSH)
	{
		ps->powerups[PW_FORCE_PUSH_RHAND] = glow;
	}
	else if (anim == BOTH_FORCE_REPULSE && !bg_spForce)
	{
		ps->powerups[PW_INVINCIBLE] = level.time + 2650; // MP's own: nobody can hurt him
	}
	return clip_time;
}

// SP (ForceThrow_MD): the sound of a push by the Force he had before it
static const char* WP_PushSound(const gentity_t* self, const int force)
{
	if (self->NPC)
	{
		return force < 50 ? "sound/weapons/force/pushlow.mp3" : "sound/weapons/force/push.mp3";
	}
	if (force < 30 || PM_InKnockDown(&self->client->ps))
	{
		return "sound/weapons/force/pushlow.mp3";
	}
	if (force > 50 && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return "sound/weapons/force/pushhard.mp3";
	}
	return force > 90 ? "sound/weapons/force/push_md.mp3" : "sound/weapons/force/push.mp3";
}

// SP: protect, absorb, rage and seeing take the whole body at level 1, and he can do nothing else until the pose is over
// (bg_pmove.c BG_InForcePose, NPCs: ClientThink_real). From level 2 on he goes on running
void WP_PowerPose(gentity_t* self, const forcePowers_t power, const int anim)
{
	playerState_t* ps = &self->client->ps;
	const qboolean whole = ps->fd.forcePowerLevel[power] < FORCE_LEVEL_2 ? qtrue : qfalse;

	if (whole && ps->groundEntityNum != ENTITYNUM_NONE)
	{
		VectorClear(ps->velocity);
	}
	G_SetAnim(self, &self->client->pers.cmd, whole ? SETANIM_BOTH : SETANIM_TORSO, anim,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	ps->weaponTime = ps->torsoTimer;
	if (whole)
	{
		ps->pm_flags |= PMF_TIME_KNOCKBACK;
		ps->pm_time = ps->torsoTimer;
		if (self->NPC)
		{
			self->painDebounceTime = level.time + ps->torsoTimer;
		}
	}
	ps->saberMove = ps->saberBounceMove = LS_READY;
	ps->saberBlocked = BLOCKED_NONE;
}

// SP: the wave of the hand of the mind trick, fear, insanity and blinding. anim -1: his hand is busy without it
static void WP_MindTrickGesture(gentity_t* self, const int anim)
{
	if (anim != -1)
	{
		WP_ForcePoseAnim(self, anim, SETANIM_FLAG_RESTART);
	}
	self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
	self->client->ps.saberBlocked = BLOCKED_NONE;
	self->client->ps.weaponTime = WP_HandTime(self, 1000);
}

#define SK_DP_FORFORCE		.5f	//determines the number of DP points players get for each skill point dedicated to Force Powers.

void DetermineDodgeMax(const gentity_t* ent)
{
	//sets the maximum number of dodge points this player should have.  This is based on their skill point allocation.
	int i = 0;
	int skillCount = 0;
	float dodgeMax = 0;

	assert(ent && ent->client);

	if (ent->client->ps.isJediMaster)
	{
		//jedi masters have much more DP and don't actually have skills.
		ent->client->ps.stats[STAT_MAX_DODGE] = 100;
		return;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		//players get a initial DP bonus.
		dodgeMax = 50;
	}

	//force powers
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (ent->client->ps.fd.forcePowerLevel[i])
		{
			//has points in this skill
			for (skillCount = FORCE_LEVEL_1; skillCount <= ent->client->ps.fd.forcePowerLevel[i]; skillCount++)
			{
				dodgeMax += bgForcePowerCost[i][skillCount] * SK_DP_FORFORCE;
			}
		}
	}

	// Additional skills (SK_*) add nothing for now. The old code read their cost from
	// bgForcePowerCost[i + NUM_FORCE_POWERS], but that table only has NUM_FORCE_POWERS rows, so every
	// skill read garbage from past the end of the array (into bg_itemlist).
	// TODO: add a real skill cost table here if skills should raise max dodge
	// (styles SK_BLUESTYLE..SK_STAFFSTYLE used SK_DP_FORFORCE, the rest SK_DP_FORMERC).

	ent->client->ps.stats[STAT_MAX_DODGE] = (int)dodgeMax;
}
void WP_InitForcePowers(gentity_t* ent)
{
	int i = 0, last_fp_known = -1;
	qboolean warn_client = qfalse, did_event = qfalse;

	char userinfo[MAX_INFO_STRING] = { 0 }, forcePowers[FORCEPOWERS_MAX_LEN + 1] = { 0 }, readBuf[FORCEPOWERS_MAX_LEN + 1] = { 0 };

	// if server has no max rank, default to max (50)
	if (g_maxForceRank.integer <= 0 || g_maxForceRank.integer >= NUM_FORCE_MASTERY_LEVELS)
	{
		// prevent user from being dumb
		trap->Cvar_Set("g_maxForceRank", va("%i", FORCE_MASTERY_JEDI_MASTER));
		trap->Cvar_Update(&g_maxForceRank);
	}

	if (!ent || !ent->client)
		return;

	ent->client->ps.fd.saberAnimLevel = ent->client->sess.saberLevel;

	if (ent->client->ps.fd.saberAnimLevel < FORCE_LEVEL_1 || ent->client->ps.fd.saberAnimLevel > FORCE_LEVEL_3)
		ent->client->ps.fd.saberAnimLevel = FORCE_LEVEL_1;

	// so that the client configstring is already modified with this when we need it
	if (!speedLoopSound)
		speedLoopSound = G_SoundIndex("sound/weapons/force/speedloop.wav");
	if (!rageLoopSound)
		rageLoopSound = G_SoundIndex("sound/weapons/force/rageloop.wav");
	if (!absorbLoopSound)
		absorbLoopSound = G_SoundIndex("sound/weapons/force/absorbloop.wav");
	if (!protectLoopSound)
		protectLoopSound = G_SoundIndex("sound/weapons/force/protectloop.wav");
	if (!darkstasisLoopSound)
		darkstasisLoopSound = G_SoundIndex("sound/weapons/force/Darkstasisloop.wav");
	if (!seeLoopSound)
		seeLoopSound = G_SoundIndex("sound/weapons/force/seeloop.wav");
	if (!ysalamiriLoopSound)
		ysalamiriLoopSound = G_SoundIndex("sound/player/nullifyloop.wav");

	if (ent->s.eType == ET_NPC)
		return;

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		ent->client->ps.fd.forcePowerLevel[i] = 0;
		ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
	}

	ent->client->ps.fd.forcePowerSelected = -1;
	ent->client->ps.fd.forceSide = 0;

	// if in siege, then use the powers for this class, and skip all this nonsense.
	if (level.gametype == GT_SIEGE && ent->client->siegeClass != -1)
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			ent->client->ps.fd.forcePowerLevel[i] = bgSiegeClasses[ent->client->siegeClass].forcePowerLevels[i];
			if (!ent->client->ps.fd.forcePowerLevel[i])
				ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
			else
				ent->client->ps.fd.forcePowersKnown |= 1 << i;
		}

		// bring up the class selection menu
		if (!ent->client->sess.setForce)
			trap->SendServerCommand(ent - g_entities, "scl");
		ent->client->sess.setForce = qtrue;
		DetermineDodgeMax(ent);

		return;
	}

	//rwwFIXMEFIXME: Temp
	if (ent->s.eType == ET_NPC && ent->s.number >= MAX_CLIENTS)
		Q_strncpyz(userinfo, "forcepowers\\7-1-333003000313003120", sizeof userinfo);
	else
		trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);

	Q_strncpyz(forcePowers, Info_ValueForKey(userinfo, "forcepowers"), sizeof forcePowers);

	if (strlen(forcePowers) < DEFAULT_FORCEPOWERS_LEN || strlen(forcePowers) > FORCEPOWERS_MAX_LEN)
	{
		Q_strncpyz(forcePowers, DEFAULT_FORCEPOWERS, sizeof forcePowers);
		trap->SendServerCommand(ent - g_entities,
			"print \"" S_COLOR_RED "Invalid forcepowers string, setting default\n\"");
	}

	//if it's a bot just copy the info directly from its personality
	if (ent->r.svFlags & SVF_BOT && botstates[ent->s.number])
		Q_strncpyz(forcePowers, botstates[ent->s.number]->forceinfo, sizeof forcePowers);

	if (g_forceBasedTeams.integer)
	{
		if (ent->client->sess.sessionTeam == TEAM_RED)
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), FORCE_DARKSIDE, level.gametype,
				g_forcePowerDisable.integer);
		else if (ent->client->sess.sessionTeam == TEAM_BLUE)
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), FORCE_LIGHTSIDE, level.gametype,
				g_forcePowerDisable.integer);
		else
			warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
				HasSetSaberOnly(), 0, level.gametype, g_forcePowerDisable.integer);
	}
	else
		warn_client = !BG_LegalizedForcePowers(forcePowers, sizeof forcePowers, g_maxForceRank.integer,
			HasSetSaberOnly(), 0, level.gametype, g_forcePowerDisable.integer);

	//rww - parse through the string manually and eat out all the appropriate data
	i = 0;
	int i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '-')
	{
		readBuf[i_r] = forcePowers[i];
		i_r++;
		i++;
	}
	readBuf[i_r] = 0;
	//THE RANK
	ent->client->ps.fd.forceRank = atoi(readBuf);
	i++;

	i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '-')
	{
		readBuf[i_r] = forcePowers[i];
		i_r++;
		i++;
	}
	readBuf[i_r] = 0;
	//THE SIDE
	ent->client->ps.fd.forceSide = atoi(readBuf);
	i++;

	if (level.gametype != GT_SIEGE && ent->r.svFlags & SVF_BOT && ent->client->ps.weapon == WP_SABER && botstates[ent
		->s.number])
	{
		// hmm..I'm going to cheat here.
		const int oldI = i;
		i_r = 0;

		while (forcePowers[i] && forcePowers[i] != '\n' && i_r < NUM_FORCE_POWERS)
		{
			if (ent->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				if (i_r == FP_ABSORB)
				{
					forcePowers[i] = '3';
				}
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					// cheat and give them more stuff
					if (i_r == FP_HEAL)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_PROTECT)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TELEPATHY)
					{
						forcePowers[i] = '3';
					}
				}
			}
			else if (ent->client->ps.fd.forceSide == FORCE_DARKSIDE)
			{
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					if (i_r == FP_GRIP)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_LIGHTNING)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_RAGE)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_DRAIN)
					{
						forcePowers[i] = '3';
					}
				}
			}

			if (i_r == FP_PUSH)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_PULL)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SABER_DEFENSE)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SPEED)
			{
				forcePowers[i] = '1';
			}

			i++;
			i_r++;
		}
		i = oldI;
	}
	else if (level.gametype != GT_SIEGE && level.gametype == GT_TEAM && ent->r.svFlags & SVF_BOT && ent->client->ps.
		weapon == WP_SABER && botstates[ent->s.number])
	{
		// hmm..I'm going to cheat here.
		const int oldI = i;
		i_r = 0;

		while (forcePowers[i] && forcePowers[i] != '\n' && i_r < NUM_FORCE_POWERS)
		{
			if (ent->client->ps.fd.forceSide == FORCE_LIGHTSIDE)
			{
				if (i_r == FP_ABSORB)
				{
					forcePowers[i] = '3';
				}
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					// cheat and give them more stuff
					if (i_r == FP_HEAL)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_PROTECT)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TELEPATHY)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TEAM_HEAL)
					{
						forcePowers[i] = '3';
					}
				}
			}
			else if (ent->client->ps.fd.forceSide == FORCE_DARKSIDE)
			{
				if (botstates[ent->s.number]->settings.skill >= 4)
				{
					if (i_r == FP_GRIP)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_LIGHTNING)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_RAGE)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_DRAIN)
					{
						forcePowers[i] = '3';
					}
					else if (i_r == FP_TEAM_FORCE)
					{
						forcePowers[i] = '3';
					}
				}
			}

			if (i_r == FP_PUSH)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_PULL)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SABER_DEFENSE)
			{
				forcePowers[i] = '3';
			}
			else if (i_r == FP_SPEED)
			{
				forcePowers[i] = '1';
			}

			i++;
			i_r++;
		}
		i = oldI;
	}

	i_r = 0;
	while (forcePowers[i] && forcePowers[i] != '\n' &&
		i_r < NUM_FORCE_POWERS)
	{
		readBuf[0] = forcePowers[i];
		readBuf[1] = 0;

		ent->client->ps.fd.forcePowerLevel[i_r] = atoi(readBuf);
		if (ent->client->ps.fd.forcePowerLevel[i_r])
		{
			ent->client->ps.fd.forcePowersKnown |= 1 << i_r;
		}
		else
		{
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i_r);
		}
		i++;
		i_r++;
	}
	//THE POWERS

	if (ent->s.eType != ET_NPC)
	{
		if (HasSetSaberOnly())
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FREE_SABER);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 1;
		}
		else
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FREE_SABER);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 0;
		}

		if (g_forcePowerDisable.integer)
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FORCE_DISABLE);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 1;
		}
		else
		{
			gentity_t* te = G_TempEntity(vec3_origin, EV_SET_FORCE_DISABLE);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = 0;
		}
	}

	if (ent->s.eType == ET_NPC || ent->r.svFlags & SVF_BOT)
		ent->client->sess.setForce = qtrue;
	else if (level.gametype == GT_SIEGE)
	{
		if (!ent->client->sess.setForce)
		{
			ent->client->sess.setForce = qtrue;
			// bring up the class selection menu
			trap->SendServerCommand(ent - g_entities, "scl");
		}
	}
	else
	{
		// (Missions: a SOLO player is in the game at once, his join menu comes after the intro, 2026-12-24)
		if ((warn_client || !ent->client->sess.setForce)
			&& (ent->client->sess.sessionTeam == TEAM_SPECTATOR || !G_MissionJoinMenuLater(ent)))
		{
			// the client's rank is too high for the server and has been autocapped, so tell them
			if (level.gametype != GT_HOLOCRON && level.gametype != GT_JEDIMASTER)
			{
				did_event = qtrue;

				if (!(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC)
				{
					if (!g_teamAutoJoin.integer)
					{
						// make them a spectator so they can set their powerups up without being bothered.
						ent->client->sess.sessionTeam = TEAM_SPECTATOR;
						ent->client->sess.spectatorState = SPECTATOR_FREE;
						ent->client->sess.spectatorClient = 0;

						// --- REQUIRED spectator reset to prevent out-of-bounds ---
						ent->client->ps.pm_type = PM_SPECTATOR;
						ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

						VectorClear(ent->client->ps.velocity);
						ent->client->ps.pm_flags = 0;
						ent->client->ps.pm_time = 0;

						// Clear collision box
						VectorClear(ent->r.mins);
						VectorClear(ent->r.maxs);
						ent->r.contents = 0;

						// Safe spectator spawn
						VectorCopy(level.intermission_origin, ent->client->ps.origin);
						VectorCopy(level.intermission_angle, ent->client->ps.viewangles);

						// (2026-12-10: unlinked, as a spectator always is - SpectatorThink unlinks him every frame. Linked here,
						// with the box just cleared and r.currentOrigin not yet set, he stood in the world as a point at the
						// map's origin until his first frame: a mover there found him and, as his spawn spot was taken by
						// another player, crushed him - a player joining bespin_undercity died in the force powers menu)
						trap->UnlinkEntity((sharedEntity_t*)ent);
						// ----------------------------------------------------------

						ent->client->pers.teamState.state = TEAM_BEGIN;
						trap->SendServerCommand(ent - g_entities, "spc"); // Fire up the profile menu
					}
				}

				// event isn't very reliable, I made it a string. This way I can send it to just one client also,
				//	as opposed to making a broadcast event.
				trap->SendServerCommand(ent->s.number,
					va("nfr %i %i %i", g_maxForceRank.integer, 1, ent->client->sess.sessionTeam));
				// arg1 is new max rank, arg2 is non-0 if force menu should be shown, arg3 is the current team
			}
			ent->client->sess.setForce = qtrue;
		}

		if (!did_event)
			trap->SendServerCommand(ent->s.number,
				va("nfr %i %i %i", g_maxForceRank.integer, 0, ent->client->sess.sessionTeam));

		// the server has one or more force powers disabled and the client is using them in his config
	}

	// Missions (g_missionCharForce): a player has the force powers of the character he plays, as in SP - not his own
	// setup (g_client.c G_MissionCharacterForce)
	G_MissionCharacterForce(ent);

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (ent->client->ps.fd.forcePowersKnown & 1 << i && !ent->client->ps.fd.forcePowerLevel[i])
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
		else if (i != FP_SABER_OFFENSE && i != FP_SABER_DEFENSE && i != FP_SABERTHROW)
			last_fp_known = i;
	}

	if (ent->client->ps.fd.forcePowersKnown & ent->client->sess.selectedFP)
		ent->client->ps.fd.forcePowerSelected = ent->client->sess.selectedFP;

	if (!(ent->client->ps.fd.forcePowersKnown & 1 << ent->client->ps.fd.forcePowerSelected))
	{
		if (last_fp_known != -1)
			ent->client->ps.fd.forcePowerSelected = last_fp_known;
		else
			ent->client->ps.fd.forcePowerSelected = 0;
	}

	for (/*i=0*/; i < NUM_FORCE_POWERS; i++)
		ent->client->ps.fd.forcePowerBaseLevel[i] = ent->client->ps.fd.forcePowerLevel[i];
	ent->client->ps.fd.forceUsingAdded = 0;
	DetermineDodgeMax(ent);
}

void WP_SpawnInitForcePowers(gentity_t* ent)
{
	ent->client->ps.saberAttackChainCount = MISHAPLEVEL_NONE;

	ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;

	int i = 0;

	while (i < NUM_FORCE_POWERS)
	{
		if (ent->client->ps.fd.forcePowersActive & 1 << i)
		{
			WP_ForcePowerStop(ent, i);
		}

		i++;
	}

	ent->client->ps.fd.forceDeactivateAll = 0;

	ent->client->ps.fd.blockPoints = ent->client->ps.fd.blockPointsMax = BLOCK_POINTS_MAX;
	ent->client->ps.fd.forcePower = ent->client->ps.fd.forcePowerMax = FORCE_POWER_MAX;
	ent->client->ps.fd.forcePowerRegenDebounceTime = level.time;
	ent->client->ps.fd.BlockPointsRegenDebounceTime = level.time;
	ent->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
	ent->client->ps.fd.forceMindtrickTargetIndex = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex2 = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex3 = 0;
	ent->client->ps.fd.forceMindtrickTargetIndex4 = 0;

	if (!ent->client->ps.fd.BlockPointRegenRate)
	{
		ent->client->ps.fd.BlockPointRegenRate = 100;
	}

	ent->client->ps.holocronBits = 0;

	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		ent->client->ps.holocronsCarried[i] = 0;
		i++;
	}

	if (level.gametype == GT_HOLOCRON)
	{
		i = 0;
		while (i < NUM_FORCE_POWERS)
		{
			ent->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			i++;
		}

		if (HasSetSaberOnly())
		{
			if (ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] < FORCE_LEVEL_1)
			{
				ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = FORCE_LEVEL_1;
			}
			if (ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
			{
				ent->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_1;
			}
		}
	}

	i = 0;

	while (i < NUM_FORCE_POWERS)
	{
		ent->client->ps.fd.forcePowerDebounce[i] = 0;
		ent->client->ps.fd.forcePowerDuration[i] = 0;

		i++;
	}

	ent->client->ps.fd.forceJumpZStart = 0;
	ent->client->ps.fd.forceJumpCharge = 0;
	ent->client->ps.fd.forceJumpSound = 0;
	ent->client->ps.fd.forceGripDamageDebounceTime = 0;
	ent->client->ps.fd.forceGripBeingGripped = 0;
	ent->client->ps.fd.forceGripCripple = 0;
	ent->client->ps.fd.forceGripUseTime = 0;
	ent->client->ps.fd.forceGripSoundTime = 0;
	ent->client->ps.fd.forceGripStarted = 0;
	ent->client->ps.fd.forceHealTime = 0;
	ent->client->ps.fd.forceHealAmount = 0;
	ent->client->ps.fd.forceRageRecoveryTime = 0;
	ent->client->ps.fd.forceSpeedRecoveryTime = 0;
	ent->client->ps.fd.forceDrainEntNum = ENTITYNUM_NONE;
	ent->client->ps.fd.forceDrainTime = 0;

	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		if (ent->client->ps.fd.forcePowersKnown & 1 << i &&
			!ent->client->ps.fd.forcePowerLevel[i])
		{
			//make sure all known powers are cleared if we have level 0 in them
			ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
		}

		i++;
	}

	if (level.gametype == GT_SIEGE &&
		ent->client->siegeClass != -1)
	{
		//Then use the powers for this class.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			ent->client->ps.fd.forcePowerLevel[i] = bgSiegeClasses[ent->client->siegeClass].forcePowerLevels[i];

			if (!ent->client->ps.fd.forcePowerLevel[i])
			{
				ent->client->ps.fd.forcePowersKnown &= ~(1 << i);
			}
			else
			{
				ent->client->ps.fd.forcePowersKnown |= 1 << i;
			}
			i++;
		}
	}
}

static qboolean is_merc(const gentity_t* ent)
{
	if (!ent->client)
	{
		return qfalse;
	}

	if (ent->client->skillLevel[SK_JETPACK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_PISTOL])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BLASTER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_THERMAL])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_ROCKET])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BACTA])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_FLAMETHROWER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_BOWCASTER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_FORCEFIELD])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_CLOAK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_SEEKER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_SENTRY])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_DETPACK])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_REPEATER])
	{
		return qtrue;
	}
	if (ent->client->skillLevel[SK_DISRUPTOR])
	{
		return qtrue;
	}

	return qfalse;
}

// (2026-12-16) as SP: an NPC his .npc file or a script made immune to the Force (scriptFlags SCF_NO_FORCE: Yoda, Snoke,
// the Emperor, a "forceUser", a script's SET_NO_FORCE). SP's powers each skip him (wp_saber.cpp ForceGrip, ForceDrain2,
// ForceFear, ForceDarkStasis, ForceGrasp, ForceTelepathy), push / pull, lightning and stasis while no camera runs. MP
// only kept it for the mind trick.
qboolean WP_NPCNoForce(const gentity_t* ent, const forcePowers_t forcePower)
{
	if (!ent || !ent->NPC || ent->s.number < MAX_CLIENTS || !(ent->NPC->scriptFlags & SCF_NO_FORCE))
	{
		return qfalse;
	}
	switch (forcePower)
	{
	case FP_PUSH:
	case FP_PULL:
	case FP_STASIS:
		return in_camera ? qfalse : qtrue;
	case FP_LIGHTNING: // (2026-12-23) in a cutscene too, as SP's ForceLightningDamage: only his reaction is left out there
	case FP_GRIP:
	case FP_DRAIN:
	case FP_TELEPATHY:
	case FP_FEAR:
	case FP_DARK_STASIS:
	case FP_GRASP:
		return qtrue;
	default:
		return qfalse;
	}
}

extern qboolean WP_IsScriptInvisible(const gentity_t* ent); // w_saber.c
// as SP: may these droids' shield or closed shell keep the grip or the grasp out? Only when it reaches for them: one that is held
// already stays held (in SP it does not think meanwhile, so it raises no shield; here it does - 2026-12-25)
static qboolean WP_DroidShutOut(const gentity_t* attacker, const gentity_t* other, const forcePowers_t forcePower)
{
	if (!other->client || forcePower != FP_GRIP && forcePower != FP_GRASP)
	{
		return qfalse;
	}
	switch (other->client->NPC_class)
	{
	case CLASS_ASSASSIN_DROID:
		break;
	case CLASS_DROIDEKA:
	case CLASS_SENTRY:
	case CLASS_MARK2:
		if (other->health <= 0)
		{
			return qfalse; // (a wreck)
		}
		break;
	default:
		return qfalse;
	}
	if (!attacker || !attacker->client)
	{
		return qtrue;
	}
	if (forcePower == FP_GRASP)
	{
		return attacker->client->graspEntityNum != other->s.number + 1 && !G_ForceGraspable(attacker, other) ? qtrue : qfalse;
	}
	return !(attacker->client->ps.fd.forcePowersActive & 1 << FP_GRIP
		&& attacker->client->ps.fd.forceGripentity_num == other->s.number) && !G_ForceCrushable(attacker, other) ? qtrue : qfalse;
}

// do SP's rules say whether he can be gripped or grasped? An NPC always, a player where SP's Force counts
static qboolean WP_HeldAsSP(const gentity_t* held)
{
	return bg_spForce || held->s.number >= MAX_CLIENTS ? qtrue : qfalse;
}

int ForcePowerUsableOn(const gentity_t* attacker, const gentity_t* other, const forcePowers_t forcePower)
{
	if (!other)                     // FIX 1: prevent NULL dereference
		return 0;

	if (WP_IsScriptInvisible(other))
		return 0; // (2026-12-22, as SP: hidden by a script, he is not there: no power works on him, no resisting either)

	if (WP_NPCNoForce(other, forcePower))
		return 0; // (2026-12-16) immune to the Force, as SP

	if ((forcePower == FP_GRIP || forcePower == FP_GRASP) && !g_friendlyFire.integer && attacker && attacker->client
		&& attacker != other && attacker->s.number < MAX_CLIENTS && other->client && other->s.number < MAX_CLIENTS
		&& OnSameTeam(attacker, other))
		return 0; // (2026-12-30) without friendly fire nobody picks up a team mate (one in the air could be, below)

	if (other->client && other->client->NPC_class == CLASS_ASSASSIN_DROID && forcePower == FP_DRAIN)
		return 0; // (2026-12-23) as SP: he cannot be drained

	if (WP_DroidShutOut(attacker, other, forcePower))
		return 0; // (2026-12-25) as SP: a droid behind its shield or in its closed shell

	if (other->client && (other->client->repulseChargeStart || other->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION)))
		return 0; // charging Force Repulse (2026-10-12), Dark Stasis (2026-10-27) or Force Projection (2026-11-09) active: no power works on him, DH

	if (other->client && other->client->pullAttackTime > level.time && (forcePower == FP_GRIP || forcePower == FP_GRASP))
		return 0; // as SP: in a pull attack nobody is gripped, neither who pulls nor who flies

	if (other->client &&            // FIX 2: safe to dereference now
		(other->client->ps.inAirAnim ||
			other->client->ps.groundEntityNum == ENTITYNUM_NONE))
	{
		return 1;
	}

	if (other->client && BG_HasYsalamiri(level.gametype, &other->client->ps))
		return 0;

	if (attacker && attacker->client &&
		!BG_CanUseFPNow(level.gametype, &attacker->client->ps, level.time, forcePower))
		return 0;

	if (other->client &&
		is_merc(other) &&
		other->client->ps.fd.forcePowerLevel[FP_SEE] >= FORCE_LEVEL_1)
		return 1;

	if (attacker && attacker->client && attacker->client->ps.duelInProgress)
		return 0;

	if (other->client && other->client->ps.duelInProgress)
		return 0;

	if (other->client &&
		(other->client->ps.fd.saberAnimLevel == SS_DESANN || other->client->ps.fd.saberAnimLevel == SS_BLASTER) && // SS_BLASTER
		other->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
		return 0;

	if (WP_HeldAsSP(other))
	{
		// (SP: who has only learned Absorb is as open to a mind trick or a grip as everybody else)
	}
	else if (forcePower == FP_TELEPATHY && other->client)
	{
		switch (other->client->ps.fd.forcePowerLevel[FP_ABSORB])
		{
		case FORCE_LEVEL_5:
		case FORCE_LEVEL_4:
		case FORCE_LEVEL_3:
			return 0;

		case FORCE_LEVEL_2:
			if (!WalkCheck(other) && PM_RunningAnim(other->client->ps.legsAnim))
				return 0;
			break;

		case FORCE_LEVEL_1:
			if (!WalkCheck(other))
				return 0;
			break;

		default:
			break;
		}
	}
	else if (forcePower == FP_GRIP && other->client)
	{
		switch (other->client->ps.fd.forcePowerLevel[FP_ABSORB])
		{
		case FORCE_LEVEL_1:
			if (!WalkCheck(other))
				return 1;
			break;

		case FORCE_LEVEL_2:
			if (other->client->ps.inAirAnim ||
				other->client->ps.groundEntityNum == ENTITYNUM_NONE)
				return 1;
			break;

		case FORCE_LEVEL_3:
		case FORCE_LEVEL_4:
		case FORCE_LEVEL_5:
			return 0;

		default:
			return 1;
		}
	}

	if (other->client && forcePower == FP_PUSH)
	{
		if (other->client->ps.stats[STAT_HEALTH] <= 0 ||
			other->client->ps.eFlags & EF_DEAD)
			return 0;
	}
	else if (other->client && forcePower == FP_PULL)
	{
		if (g_AllowKnockDownPull.integer == 0 &&
			BG_InKnockDown(other->client->ps.legsAnim))
			return 0;

		if (other->client->ps.stats[STAT_HEALTH] <= 0 ||
			other->client->ps.eFlags & EF_DEAD)
			return 0;
	}

	if (other->client &&
		other->s.eType == ET_NPC &&
		other->s.NPC_class == CLASS_VEHICLE)
	{
		if (forcePower == FP_LIGHTNING)
			return 1;
		return 0;
	}

	if (other->client &&
		other->s.eType == ET_NPC &&
		level.gametype == GT_SIEGE)
	{
		return 0;
	}

	return 1;
}

void WP_ForcePowerStart(const gentity_t* self, const forcePowers_t forcePower, int overrideAmt)
{
	//activate the given force power
	int duration = 0;
	qboolean hearable = qfalse;
	float hearDist = 0;

	if (!WP_ForcePowerAvailable(self, forcePower, overrideAmt))
	{
		return;
	}

	//hearable and hearDist are merely for the benefit of bots, and not related to if a sound is actually played.
	//If duration is set, the force power will assume to be timer-based.
	switch ((int)forcePower)
	{
	case FP_HEAL:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_LEVITATION:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SPEED:
		hearable = qtrue;
		hearDist = 256;
		if (bg_spForce)
		{
			duration = (int)(10000 * WP_ForceWorldScale(self, FP_SPEED)); // (SP: ten seconds of the player's own time)
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_1;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_2;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = FORCE_SPEED_DURATION_FORCE_LEVEL_3;
		}
		else //shouldn't get here
		{
			break;
		}

		if (overrideAmt)
		{
			duration = overrideAmt;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PUSH:
		hearable = qtrue;
		hearDist = 256;
		break;
	case FP_PULL:
		hearable = qtrue;
		hearDist = 256;
		break;
	case FP_TELEPATHY:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = 20000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = 25000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = 30000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_GRIP:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		self->client->ps.powerups[PW_DISINT_4] = level.time + 60000;
		break;
	case FP_LIGHTNING:
		hearable = qtrue;
		hearDist = 512;
		duration = overrideAmt;
		overrideAmt = 0;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		self->client->ps.activeForcePass = self->client->ps.fd.forcePowerLevel[FP_LIGHTNING];
		break;
	case FP_RAGE:
		hearable = qtrue;
		hearDist = 256;
		if (bg_spForce)
		{
			duration = (int)(10000 * WP_ForceWorldScale(self, FP_RAGE));
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = 8000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = 14000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = 20000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PROTECT:
		hearable = qtrue;
		hearDist = 256;
		duration = bg_spForce ? 5000 + 5000 * Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[forcePower])
			: 20000; // (SP: 10, 15, 20 s)
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_ABSORB:
		hearable = qtrue;
		hearDist = 256;
		duration = 20000;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_TEAM_HEAL:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_TEAM_FORCE:
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DRAIN:
		hearable = qtrue;
		hearDist = 256;
		duration = overrideAmt;
		overrideAmt = 0;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SEE:
		hearable = qtrue;
		hearDist = 256;
		if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_1)
		{
			duration = bg_spForce ? 5000 : 10000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_2)
		{
			duration = bg_spForce ? 10000 : 20000;
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] == FORCE_LEVEL_3)
		{
			duration = bg_spForce ? 20000 : 30000;
		}
		else //shouldn't get here
		{
			break;
		}

		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	case FP_GRASP:
	case FP_REPULSE:
		// held powers (the ported SP powers): run while the force key is held
		hearable = qtrue;
		hearDist = 256;
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DEADLYSIGHT:
		hearable = qtrue;
		hearDist = 256;
		duration = 1000 * self->client->ps.fd.forcePowerLevel[forcePower];
		if (bg_spForce)
		{
			duration = duration > 2000 ? 1100 : duration > 1000 ? 900 : 600;
		}
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_DARK_STASIS:
		// on as long as its victims are held (sjeDarkStasisTime): the caster's red screen (cgame)
		hearable = qtrue;
		hearDist = 512;
		duration = (1000 + 1000 * Com_Clampi(0, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[forcePower])) * (bg_spForce ? 2 : 1);
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_PROJECTION:
		// the caster is untouchable while his copy fights (ForceProjection)
		hearable = qtrue;
		hearDist = 512;
		duration = (2500 + 2500 * Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[forcePower]))
			* (bg_spForce ? 2 : 1); // 5 / 7.5 / 10 s, SP 10 / 15 / 20 s
		self->client->ps.fd.forcePowersActive |= 1 << forcePower;
		break;
	case FP_STASIS:
	case FP_DESTRUCTION:
	case FP_LIGHTNING_STRIKE:
	case FP_FEAR:
	case FP_BLAST:
	case FP_INSANITY:
	case FP_BLINDING:
		hearable = qtrue;
		hearDist = 512;
		break;
	default:
		break;
	}

	if (duration)
	{
		self->client->ps.fd.forcePowerDuration[forcePower] = level.time + duration;
	}
	else
	{
		self->client->ps.fd.forcePowerDuration[forcePower] = 0;
	}

	if (hearable)
	{
		self->client->ps.otherSoundLen = hearDist;
		self->client->ps.otherSoundTime = level.time + 100;
	}

	self->client->ps.fd.forcePowerDebounce[forcePower] = 0;

	if ((int)forcePower == FP_SPEED && self->client->ps.fd.forcePowerLevel[FP_SPEED] > FORCE_LEVEL_2)
	{
		// The same as SP: remember when force speed 3 started, a force long leap must start within 500ms of it
		// (bg_pmove.c). Sent to the client too (msg.cpp), so the leap is predicted.
		self->client->ps.fd.forcePowerDebounce[FP_SPEED] = level.time;
	}

	if ((int)forcePower == FP_SPEED && overrideAmt)
	{
		WP_ForcePowerDrain(&self->client->ps, forcePower, overrideAmt * 0.025);
	}
	else if (bg_spForce ? forcePower != FP_HEAL : (int)forcePower != FP_GRIP && (int)forcePower != FP_DRAIN)
	{
		//grip and drain drain as damage is done (with SP's numbers it is healing that costs nothing to start)
		WP_ForcePowerDrain(&self->client->ps, forcePower, overrideAmt);
	}
	G_RunForceWorldScale(); // (speed and rage)
}

static void wp_add_to_client_bitflags(gentity_t* ent, const int entNum)
{
	if (!ent)
	{
		return;
	}

	if (entNum > 47)
	{
		ent->s.trickedentindex4 |= (1 << (entNum - 48));
	}
	else if (entNum > 31)
	{
		ent->s.trickedentindex3 |= (1 << (entNum - 32));
	}
	else if (entNum > 15)
	{
		ent->s.trickedentindex2 |= (1 << (entNum - 16));
	}
	else
	{
		ent->s.trickedentindex |= (1 << entNum);
	}
}

void ForceTeamHeal(const gentity_t* self)
{
	float radius = 256;
	int i = 0;
	int numpl = 0;
	int pl[MAX_CLIENTS] = { 0 };
	int healthadd = 0;
	gentity_t* te = NULL;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TEAM_HEAL))
	{
		return;
	}

	if (self->client->ps.fd.forcePowerDebounce[FP_TEAM_HEAL] >= level.time)
	{
		return;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL] == FORCE_LEVEL_2)
	{
		radius *= 1.5;
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL] == FORCE_LEVEL_3)
	{
		radius *= 2;
	}

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && self != ent && OnSameTeam(self, ent) && ent->client->ps.stats[STAT_HEALTH] < ent->
			client->ps.stats[STAT_MAX_HEALTH] && ent->client->ps.stats[STAT_HEALTH] > 0 && ForcePowerUsableOn(
				self, ent, FP_TEAM_HEAL) &&
			trap->InPVS(self->client->ps.origin, ent->client->ps.origin))
		{
			vec3_t a = { 0 };
			VectorSubtract(self->client->ps.origin, ent->client->ps.origin, a);

			if (VectorLength(a) <= radius)
			{
				pl[numpl] = i;
				numpl++;
			}
		}

		i++;
	}

	if (numpl < 1)
	{
		return;
	}

	if (numpl == 1)
	{
		healthadd = 50;
	}
	else if (numpl == 2)
	{
		healthadd = 33;
	}
	else
	{
		healthadd = 25;
	}

	self->client->ps.fd.forcePowerDebounce[FP_TEAM_HEAL] = level.time + 2000;
	i = 0;

	while (i < numpl)
	{
		if (g_entities[pl[i]].client->ps.stats[STAT_HEALTH] > 0 &&
			g_entities[pl[i]].health > 0)
		{
			g_entities[pl[i]].client->ps.stats[STAT_HEALTH] += healthadd;
			if (g_entities[pl[i]].client->ps.stats[STAT_HEALTH] > g_entities[pl[i]].client->ps.stats[STAT_MAX_HEALTH])
			{
				g_entities[pl[i]].client->ps.stats[STAT_HEALTH] = g_entities[pl[i]].client->ps.stats[STAT_MAX_HEALTH];
			}

			g_entities[pl[i]].health = g_entities[pl[i]].client->ps.stats[STAT_HEALTH];

			//At this point we know we got one, so add him into the collective event client bitflag
			if (!te)
			{
				te = G_TempEntity(self->client->ps.origin, EV_TEAM_POWER);
				te->s.eventParm = 1; //eventParm 1 is heal, eventParm 2 is force regen

				//since we had an extra check above, do the drain now because we got at least one guy
				WP_ForcePowerDrain(&self->client->ps, FP_TEAM_HEAL,
					forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_TEAM_HEAL]][FP_TEAM_HEAL]);
			}

			wp_add_to_client_bitflags(te, pl[i]);
			//Now cramming it all into one event.. doing this many g_sound events at once was a Bad Thing.
		}
		i++;
	}
}

void ForceTeamForceReplenish(const gentity_t* self)
{
	float radius = 256;
	int i = 0;
	int numpl = 0;
	int pl[MAX_CLIENTS] = { 0 };
	int poweradd = 0;
	gentity_t* te = NULL;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TEAM_FORCE))
	{
		return;
	}

	if (self->client->ps.fd.forcePowerDebounce[FP_TEAM_FORCE] >= level.time)
	{
		return;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE] == FORCE_LEVEL_2)
	{
		radius *= 1.5;
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE] == FORCE_LEVEL_3)
	{
		radius *= 2;
	}

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && self != ent && OnSameTeam(self, ent) && ent->client->ps.fd.forcePower < 100 &&
			ForcePowerUsableOn(self, ent, FP_TEAM_FORCE) &&
			trap->InPVS(self->client->ps.origin, ent->client->ps.origin))
		{
			vec3_t a = { 0 };
			VectorSubtract(self->client->ps.origin, ent->client->ps.origin, a);

			if (VectorLength(a) <= radius)
			{
				pl[numpl] = i;
				numpl++;
			}
		}

		i++;
	}

	if (numpl < 1)
	{
		return;
	}

	if (numpl == 1)
	{
		poweradd = 50;
	}
	else if (numpl == 2)
	{
		poweradd = 33;
	}
	else
	{
		poweradd = 25;
	}
	self->client->ps.fd.forcePowerDebounce[FP_TEAM_FORCE] = level.time + 2000;

	WP_ForcePowerDrain(&self->client->ps, FP_TEAM_FORCE,
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_TEAM_FORCE]][FP_TEAM_FORCE]);

	i = 0;

	while (i < numpl)
	{
		g_entities[pl[i]].client->ps.fd.forcePower += poweradd;
		if (g_entities[pl[i]].client->ps.fd.forcePower > g_entities[pl[i]].client->ps.fd.forcePowerMax)
		{
			g_entities[pl[i]].client->ps.fd.forcePower = g_entities[pl[i]].client->ps.fd.forcePowerMax;
		}

		//At this point we know we got one, so add him into the collective event client bitflag
		if (!te)
		{
			te = G_TempEntity(self->client->ps.origin, EV_TEAM_POWER);
			te->s.eventParm = 2; //eventParm 1 is heal, eventParm 2 is force regen
		}

		wp_add_to_client_bitflags(te, pl[i]);
		//Now cramming it all into one event.. doing this many g_sound events at once was a Bad Thing.

		i++;
	}
}

static qboolean IsHybrid(const gentity_t* ent)
{
	qboolean jedi = qfalse, merc = qfalse;

	if (ent->client->ps.fd.forcePowersKnown & 1 << FP_SEE)
	{
		jedi = qtrue;
	}

	if (ent->client->skillLevel[SK_JETPACK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_PISTOL])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BLASTER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_THERMAL])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ROCKET])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BACTA])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FLAMETHROWER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_BOWCASTER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FORCEFIELD])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CLOAK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SEEKER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SENTRY])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DETPACK])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_REPEATER])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DISRUPTOR])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ACROBATICS])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_TUSKEN_RIFLE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_GRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SMOKEGRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_FLASHGRENADE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CRYOBAN])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_EMP])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_VEHICLE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_EOPIE])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_TAUNTAUN])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_SWOOP])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_DROIDEKA])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_RANCOR])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_CONCUSSION])
	{
		merc = qtrue;
	}
	else if (ent->client->skillLevel[SK_ELECTROPULSE])
	{
		merc = qtrue;
	}

	if (jedi && merc)
	{
		return qtrue;
	}

	return qfalse;
}

static qboolean WP_CounterForce(const gentity_t* attacker, const gentity_t* defender, const int attackPower)
{
	if (BG_IsUsingHeavyWeap(&defender->client->ps))
	{
		//can't block force powers while using heavy weapons
		return qfalse;
	}

	if (!(defender->client->ps.fd.forcePowersKnown & 1 << attackPower) && !(defender->client->ps.fd.forcePowersKnown &
		1 << FP_ABSORB))
	{
		//doesn't have absorb or same power as the attack power.
		return qfalse;
	}

	//determine ability difference
	int abilityDef = attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
		attackPower];

	if (abilityDef > attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
		FP_ABSORB])
	{
		//defender's absorb ability is stronger than their attackPower ability, use that instead.
		abilityDef = attacker->client->ps.fd.forcePowerLevel[attackPower] - defender->client->ps.fd.forcePowerLevel[
			FP_ABSORB];
	}

	if (abilityDef >= 2)
	{
		//defender is largely weaker than the attacker (2 levels)
		if (!WalkCheck(defender) || defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			//can't block much stronger Force power while running or in mid-air
			return qfalse;
		}
	}
	else if (abilityDef >= 1)
	{
		//defender is slightly weaker than their attacker
		if (defender->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			return qfalse;
		}
	}

	if (PM_SaberInBrokenParry(defender->client->ps.saberMove))
	{
		//can't block while stunned
		return qfalse;
	}

	if (BG_InSlowBounce(&defender->client->ps) && defender->client->ps.userInt3 & 1 << FLAG_OLDSLOWBOUNCE)
	{
		//can't block lightning while in the heavier slow bounces.
		return qfalse;
	}

	if (defender->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF)
	{
		//can't block if we're too off balance.
		return qfalse;
	}

	if (defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		//can't block if we're too off balance.
		return qfalse;
	}
	if (defender->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT
		&& (attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER
	{
		//can't block if we're too off balance and they are using Juyo's perk
		return qfalse;
	}
	if (defender->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//can block force while using forceHandExtend.
		return qtrue;
	}

	if (!(defender->client->buttons & BUTTON_BLOCK))
	{
		if (defender->r.svFlags & SVF_BOT || defender->s.eType == ET_NPC)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (IsHybrid(defender))
	{
		defender->client->ps.userInt3 |= 1 << FLAG_BLOCKING;
		defender->client->ps.ManualBlockingTime = level.time + 1000;
	}
	return qtrue;
}

// (2026-12-23) NPCs whose blade a grip or a grasp has put out: lit again when he is free (WP_ForcePowersUpdate). Forgotten when
// a script puts the blade out itself (Q3_SetSaberActive).
static int gripPutOut[MAX_GENTITIES]; // the time, 0 = not by a grip

void WP_GripPutOut(const gentity_t* ent, const qboolean byGrip)
{
	gripPutOut[ent->s.number] = byGrip && ent->NPC ? level.time : 0;
}

static qboolean WP_ChokeClip(const int anim)
{
	const int clip = BG_UnstyleAnim(anim);

	return clip == BOTH_CHOKE1 || clip == BOTH_CHOKE3 || clip == BOTH_CHOKE4 ? qtrue : qfalse;
}

// SP: whom a grip holds reaches for his throat, at level 1 with his arms only, lifted up with all of him. In a cutscene with one
// hand, with both when he holds no weapon, however much health he has. arc: one of the others a level 3 grip holds
void WP_GripChokeAnim(gentity_t* held, const int lvl, const qboolean arc)
{
	const playerState_t* ps = &held->client->ps;
	const qboolean lifted = lvl > FORCE_LEVEL_1 ? qtrue : qfalse;
	int anim = BOTH_CHOKE1;

	if (held->health < 1 || held->client->NPC_class == CLASS_VEHICLE || ps->weapon == WP_SABER && !BG_SabersOff(ps)
		|| ps->forceHandExtend == HANDEXTEND_CHOKE)
	{
		return; // (his blade goes out first; the crack of a level 2 or 3 grip, bg_pmove.c PM_Weapon plays it)
	}
	if (in_camera && !arc)
	{
		anim = ps->weapon == WP_NONE || ps->weapon == WP_MELEE ? BOTH_CHOKE1 : BOTH_CHOKE3;
	}
	else if (!lifted)
	{
		anim = held->health > 50 ? BOTH_CHOKE3 : BOTH_CHOKE1;
	}
	else if (held->health > (arc ? 30 : 50))
	{
		anim = held->health > (arc ? 50 : 70) ? BOTH_CHOKE4 : BOTH_CHOKE3;
	}
	G_SetAnim(held, NULL, lifted ? SETANIM_BOTH : SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
}

// SP: let go, he holds his throat for half a second a level longer (with a saber 200 ms, who pushed himself free not at all), his
// legs are his own at once. Until then he can do nothing else: an NPC never, a player in missions (bg_pmove.c BG_InForcePose)
void WP_ChokeEnd(gentity_t* held, const int lvl)
{
	playerState_t* ps = &held->client->ps;
	const int hold = ps->fd.forcePowerDebounce[FP_PUSH] > level.time ? 0 : lvl * (ps->weapon == WP_SABER ? 200 : 500);

	if (held->health < 1)
	{
		return;
	}
	if (WP_ChokeClip(ps->torsoAnim) && ps->torsoTimer > hold)
	{
		ps->torsoTimer = hold;
	}
	if (WP_ChokeClip(ps->legsAnim) || ps->legsAnim == BOTH_SWIM_IDLE1)
	{
		ps->legsTimer = 0;
		if (hold && (held->NPC || bg_spForce))
		{
			ps->pm_time = ps->torsoTimer;
			ps->pm_flags |= PMF_TIME_KNOCKBACK;
			if (held->NPC)
			{
				held->painDebounceTime = level.time + ps->torsoTimer;
			}
		}
	}
	if (ps->forceHandExtend == HANDEXTEND_CHOKE && ps->forceHandExtendTime > level.time + hold)
	{
		ps->forceHandExtendTime = level.time + hold;
	}
	if (held->NPC && !(held->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
	{
		held->NPC->nextBStateThink = level.time + hold;
	}
}

// the same for the main one of a grip or a grasp: he wakes the others up (SP)
static void WP_LetGo(gentity_t* held, const int lvl)
{
	WP_ChokeEnd(held, lvl);
	if (held->NPC && held->health > 0)
	{
		G_AngerAlert(held);
	}
}

static qboolean G_GripCorpseClassOk(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE:
	case CLASS_GALAKMECH:
		return qfalse;
	default:
		return qtrue;
	}
}

static qboolean WP_GripHeldByOtherMP(const gentity_t* self, int num);

static qboolean ForceGripCorpse(const gentity_t* self, vec3_t from, vec3_t to)
{
	trace_t tr = { 0 };
	gentity_t* body = NULL;

	if (self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT || self->NPC)
	{
		return qfalse; // players only: bots and NPCs keep their grip for the living
	}
	trap->Trace(&tr, from, NULL, NULL, to, self->s.number, MASK_PLAYERSOLID | CONTENTS_CORPSE, qfalse, 0, 0);
	if (tr.fraction >= 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	body = &g_entities[tr.entityNum];
	if (!body->client || body->health > 0 || !G_CorpsePushable(body) || !G_GripCorpseClassOk(body)
		|| body->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	if (WP_GripHeldByOtherMP(self, body->s.number))
	{// somebody else is already holding it - by Grip or (DH 2026-12-04) by Grasp: two held it and tugged it between
	 // them, and a cut gave the upper half to both
		return qfalse;
	}
	self->client->ps.fd.forceGripentity_num = body->s.number;
	self->client->gripTargetSpawn = body->client->ps.persistant[PERS_SPAWN_COUNT] + 1; // (DoGripAction: not after a respawn)
	body->client->ps.fd.forceGripStarted = level.time;
	self->client->ps.fd.forceGripDamageDebounceTime = 0;
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 5000;
	return qtrue;
}

// DH 2026-12-03 (as single player b811e6f + ff4e2e2): a dead body held by Force Grip or Force Grasp tells the clients
// so (FLAG_RAGHELD in its userInt3): their ragdoll lets it hang by the head and swing (cg_players.c CG_RagGripSwing).
// Marked every frame it is held, taken off a little after the last (WP_RagHeldExpire, every server frame).
static int s_ragHeldUntil[MAX_GENTITIES];

static void WP_RagHeldMark(gentity_t* body)
{
	if (g_ragGripHang.integer && body && body->client && body->s.number >= 0 && body->s.number < MAX_GENTITIES)
	{
		body->client->ps.userInt3 |= 1 << FLAG_RAGHELD;
		s_ragHeldUntil[body->s.number] = level.time + 150;
	}
}

void WP_RagHeldExpire(void)
{
	int i;
	for (i = 0; i < level.num_entities && i < MAX_GENTITIES; i++)
	{
		gentity_t* body = &g_entities[i];
		if (!body->inuse || !body->client || !(body->client->ps.userInt3 & 1 << FLAG_RAGHELD))
		{
			continue;
		}
		if (s_ragHeldUntil[i] <= level.time || s_ragHeldUntil[i] > level.time + 1000 || body->health > 0)
		{
			body->client->ps.userInt3 &= ~(1 << FLAG_RAGHELD);
			s_ragHeldUntil[i] = 0;
		}
	}
}

// held: the body goes to a spot in front of the gripper (further with the grip level) and floats there
static void DoGripCorpse(gentity_t* self, gentity_t* body, const forcePowers_t forcePower)
{
	vec3_t eye = { 0 }, fwd = { 0 }, goal = { 0 }, vel = { 0 };
	const int lvl = self->client->ps.fd.forcePowerLevel[forcePower]; // (Grip or Grasp: DH 2026-12-03)
	const float reach = lvl >= FORCE_LEVEL_3 ? 160.0f : lvl == FORCE_LEVEL_2 ? 128.0f : 96.0f;
	float len = 0;
	vec3_t box_mins = { 0 }, box_maxs = { 0 };

	if (!G_CorpsePushable(body) || Distance(body->client->ps.origin, self->client->ps.origin) > MAX_GRIP_DISTANCE)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}
	// DH 2026-12-15: a body of the physics that the grip leads (g_ragphys.c) is moved with the small box round its
	// origin, as single player's pmove moves it (G_JoltRagLeadBox) - its own box takes in its limbs as they lie and
	// reaches into the floor: from there no trace below moved it, a gripped body lay where it lay
	if (!G_JoltRagLeadBox(body, box_mins, box_maxs))
	{
		VectorCopy(body->r.mins, box_mins);
		VectorCopy(body->r.maxs, box_maxs);
	}
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	if (g_ragGripHang.integer)
	{
		// DH 2026-12-03 (as single player's grip: the held one's HEAD goes to the hold point, aimed 10 degrees over the
		// view from the raised hand): a held dead body hangs by its head there (the clients' ragdoll, cg_players.c
		// CG_RagGripSwing), its origin a little under it. Its origin used to go 16 under the view: it hung low, the
		// feet in the floor.
		vec3_t angles = { 0 };
		VectorCopy(self->client->ps.viewangles, angles);
		angles[PITCH] -= 10.0f;
		AngleVectors(angles, fwd, NULL, NULL);
		VectorCopy(eye, goal);
		goal[2] -= 12.0f; // (his raised hand)
		VectorMA(goal, reach, fwd, goal);
		goal[2] -= 8.0f;
	}
	else
	{
		AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
		VectorMA(eye, reach, fwd, goal);
		goal[2] -= 16.0f; // the body's origin is about its middle: it hangs at chest height
	}
	if (goal[2] < eye[2] - 40.0f)
	{
		goal[2] = eye[2] - 40.0f; // lifted first (DH 2026-12-03): looking at a body on the floor, the spot lay in the floor
	}
	{
		// a dead body can lie a little in the floor (its box is the standing figure's, round where the death pose put its
		// origin): pmove cannot move it from there, the grip held it and nothing moved - from where it is free (DH 2026-12-03)
		trace_t tr = { 0 };
		int lift = 0;
		trap->Trace(&tr, body->client->ps.origin, box_mins, box_maxs, body->client->ps.origin, body->s.number,
			MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
		for (lift = 4; lift <= 24 && (tr.startsolid || tr.allsolid); lift += 4)
		{
			vec3_t up = { 0 };
			VectorCopy(body->client->ps.origin, up);
			up[2] += (float)lift;
			trap->Trace(&tr, up, box_mins, box_maxs, up, body->s.number, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(up, body->client->ps.origin);
				G_SetOrigin(body, up);
				trap->LinkEntity((sharedEntity_t*)body);
			}
		}
	}
	{
		// DH 2026-12-15 (as single player's grip, G_JoltRagLeadPoint): a body of the physics hangs by its head (or by what is
		// left of its trunk) - the way to the hold point is measured from where that is led, not from the origin: the
		// origin of a body that lay is a way off its head, and the head stayed where it lay
		vec3_t place = { 0 };
		if (G_JoltRagLeadPoint(body, place))
		{
			goal[2] += 8.0f; // (the hold point itself: the origin was to hang a little under it)
			VectorSubtract(goal, place, vel);
		}
		else
		{
			VectorSubtract(goal, body->client->ps.origin, vel);
		}
	}
	len = VectorLength(vel);
	VectorScale(vel, 8.0f, vel); // reach it in about 1/8 s
	if (len * 8.0f > 500.0f)
	{
		VectorScale(vel, 500.0f / (len * 8.0f), vel);
	}
	vel[2] += 40.0f; // offsets one frame of gravity, so it does not sag
	VectorCopy(vel, body->client->ps.velocity);
	body->client->ps.groundEntityNum = ENTITYNUM_NONE;
	body->client->ps.eFlags |= EF_RAG;
	if (body->s.eType == ET_NPC)
	{
		// a dead NPC's own move does not carry it - its speed is gone by then, the grip held it and nothing moved: it is
		// moved here, with its own trace, as a held part is (once per server frame; DH 2026-12-03)
		static int s_corpseGripTime[MAX_GENTITIES];
		int ms = level.time - s_corpseGripTime[body->s.number];
		if (ms != 0)
		{
			trace_t tr = { 0 };
			vec3_t next = { 0 };
			if (ms < 0 || ms > 100)
			{
				ms = 50;
			}
			s_corpseGripTime[body->s.number] = level.time;
			VectorMA(body->client->ps.origin, ms * 0.001f, vel, next);
			trap->Trace(&tr, body->client->ps.origin, box_mins, box_maxs, next, body->s.number,
				MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, body->client->ps.origin);
				VectorCopy(tr.endpos, body->r.currentOrigin);
				G_JoltRagLedPlace(body, body->r.currentOrigin); // (a ragdoll of the physics: where it hangs)
				trap->LinkEntity((sharedEntity_t*)body);
			}
		}
	}
	WP_RagHeldMark(body);
}

// DH 2026-12-03 (as single player wp_saber.cpp WP_GripFindLimb / WP_GripHoldLimb / WP_GripDropLimb, 41fed04, 40ed9b2,
// 81b7b11, fca98d6, 6f2a5ae, 9ef728a): Force Grip and Force Grasp take a cut-off body part, or a dead body, that lies
// near his aim when no one living is straight ahead - the parts are small and lie on the floor, a body's box is low.
// A part is lifted first (never under his hand while held), held over where it lay at levels 1 / 2, carried with the
// view at level 3 at the distance it had when it was taken; let go, it flies on where it was going, tumbling.
// g_gripParts 0 = as before (parts are not gripped, a body only by the straight trace).
extern qboolean G_LimbIsPartMP(const gentity_t* ent); // g_combat.c
extern void G_LimbHoldMP(gentity_t* limb, const vec3_t to);
extern void G_LimbDropMP(gentity_t* limb);
extern int G_LimbBodyPointsMP(const gentity_t* ent, vec3_t* out, int most); // g_limbbody.c

// is this part or body held by someone else's Grip or Grasp?
static qboolean WP_GripHeldByOtherMP(const gentity_t* self, const int num)
{
	int i;
	for (i = 0; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		const gentity_t* other = &g_entities[i];
		if (other == self || !other->inuse || !other->client)
		{
			continue;
		}
		if ((other->client->ps.fd.forcePowersActive & 1 << FP_GRIP && other->client->ps.fd.forceGripentity_num == num)
			|| (other->client->ps.fd.forcePowersActive & 1 << FP_GRASP && other->client->graspEntityNum == num + 1))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the part or dead body nearest to his crosshair, within about 20 degrees and the grip's reach, in sight; of two that lie
// as good as on it together, one well behind the other, the one in front. A part by its origin; a body by its middle and
// four points round it at the floor (where it lies is the client's ragdoll: the server does not know its limbs).
// DH 2026-12-15 (as single player 9ef728a, g_gripCutBodies 1): a part by its origin AND every point of its body
// (g_limbbody.c) - it is found wherever on it he aims, not only at its cut end; a dead body that is a ragdoll of the
// physics (g_ragphys.c, the default) by its pelvis, thighs, shins, feet, chest and head as they lie - the legs of a body
// cut through the trunk lie well away from its middle. The clients' own ragdoll: round its middle, as before.
static gentity_t* WP_GripFindNearMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	static int near_list[MAX_GENTITIES];
	gentity_t* found[48] = { 0 };
	float found_dot[48] = { 0 }, found_dist[48] = { 0 };
	int found_count = 0, num = 0, e = 0, f = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	gentity_t* best = NULL;
	float best_dot = 0.0f, best_dist = 0.0f;

	if (!g_gripParts.integer || self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT || self->NPC)
	{
		return NULL; // players only: bots and NPCs keep their grip for the living (as the body grip)
	}
	for (e = 0; e < 3; e++)
	{
		mins[e] = eye[e] - MAX_GRIP_DISTANCE;
		maxs[e] = eye[e] + MAX_GRIP_DISTANCE;
	}
	num = trap->EntitiesInBox(mins, maxs, near_list, MAX_GENTITIES);
	for (e = 0; e < num && found_count < 48; e++)
	{
		gentity_t* ent = &g_entities[near_list[e]];
		vec3_t points[20] = { { 0 } };
		int count = 0, p = 0;
		float own_dot = 0.94f, own_dist = 0.0f;
		qboolean own = qfalse;
		if (ent == self || !ent->inuse || ent->s.eFlags & EF_NODRAW || WP_GripHeldByOtherMP(self, ent->s.number))
		{
			continue;
		}
		if (!ent->client)
		{
			if (!G_LimbIsPartMP(ent))
			{
				continue;
			}
			VectorCopy(ent->r.currentOrigin, points[0]);
			count = 1;
			if (g_gripCutBodies.integer)
			{
				count += G_LimbBodyPointsMP(ent, points + 1, 16);
			}
		}
		else
		{
			if (ent->health > 0 || !G_CorpsePushable(ent) || !G_GripCorpseClassOk(ent) || ent->client->ps.m_iVehicleNum
				|| (ent->NPC && ent->NPC->scriptFlags & SCF_NO_FORCE))
			{
				continue;
			}
			count = g_gripCutBodies.integer ? G_JoltRagPoints(ent, points, 20) : 0;
		}
		if (!count)
		{
			const float floor_z = ent->r.currentOrigin[2] + ent->r.mins[2] + 6.0f;
			VectorCopy(ent->r.currentOrigin, points[0]);
			for (p = 1; p < 6; p++)
			{
				VectorCopy(ent->r.currentOrigin, points[p]);
				points[p][2] = floor_z;
			}
			points[2][0] += 24.0f;
			points[3][0] -= 24.0f;
			points[4][1] += 24.0f;
			points[5][1] -= 24.0f;
			count = 6;
		}
		for (p = 0; p < count; p++)
		{
			trace_t tr = { 0 };
			vec3_t dir = { 0 }, see = { 0 };
			float dist = 0.0f;
			if (VectorCompare(points[p], vec3_origin))
			{
				continue; // (a part of the physics' body that has not been placed yet)
			}
			VectorSubtract(points[p], eye, dir);
			dist = VectorNormalize(dir);
			if (dist > MAX_GRIP_DISTANCE || dist < 1.0f || DotProduct(dir, fwd) <= own_dot)
			{
				continue;
			}
			// seen? (looked for a little above it; a sight line that ends within a hand's width of it has not ended at a wall)
			VectorCopy(points[p], see);
			see[2] += 4.0f;
			trap->Trace(&tr, eye, NULL, NULL, see, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != ent->s.number && Distance(tr.endpos, see) > 8.0f)
			{
				continue; // behind a wall
			}
			own = qtrue;
			own_dot = DotProduct(dir, fwd);
			own_dist = dist;
		}
		if (own)
		{
			found[found_count] = ent;
			found_dot[found_count] = own_dot;
			found_dist[found_count] = own_dist;
			found_count++;
		}
	}
	for (f = 0; f < found_count; f++)
	{
		if (!best || found_dot[f] > best_dot)
		{
			best = found[f];
			best_dot = found_dot[f];
			best_dist = found_dist[f];
		}
	}
	if (best)
	{
		const float best_angle = acosf(best_dot > 1.0f ? 1.0f : best_dot);
		float front_dist = best_dist - 32.0f; // (bodies in a heap are not "behind one another")
		for (f = 0; f < found_count; f++)
		{
			const float angle = acosf(found_dot[f] > 1.0f ? 1.0f : found_dot[f]);
			if (angle <= best_angle + DEG2RAD(2.5f) && found_dist[f] < front_dist)
			{
				best = found[f];
				front_dist = found_dist[f];
			}
		}
	}
	return best;
}

// a part held by Force Grip or Force Grasp, every frame it is held (the level of the power that holds it)
// (genericValue3 = the last frame it was moved, genericValue4 = its distance from his hand when taken, pos2 = where it lay)
static void DoGripLimbMP(gentity_t* self, gentity_t* limb, const forcePowers_t forcePower)
{
	const int lvl = self->client->ps.fd.forcePowerLevel[forcePower];
	vec3_t eye = { 0 }, fwd = { 0 }, hand = { 0 }, to = { 0 };

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	if (!G_LimbIsPartMP(limb) || Distance(limb->r.currentOrigin, eye) > MAX_GRIP_DISTANCE * 1.5f)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}
	VectorCopy(eye, hand);
	hand[2] -= 12.0f; // (his raised hand)
	if (level.time - limb->genericValue3 > 100 || level.time < limb->genericValue3)
	{
		// the first frame of this hold: its distance (level 3 keeps it - the distance of the moment shrinks as it is
		// lifted and the part crept towards him), and where it lay
		float dist = Distance(hand, limb->r.currentOrigin);
		dist = dist > 256.0f ? 256.0f : dist < 128.0f ? 128.0f : dist;
		limb->genericValue4 = (int)dist;
		VectorCopy(limb->r.currentOrigin, limb->pos2);
	}
	if (lvl > FORCE_LEVEL_2)
	{
		VectorMA(hand, (float)limb->genericValue4, fwd, to);
	}
	else
	{
		VectorCopy(limb->pos2, to);
	}
	if (to[2] < hand[2])
	{
		to[2] = hand[2]; // lifted first: never under his hand while it is held
	}
	G_LimbHoldMP(limb, to);
	limb->s.heldByClient = self->s.number < MAX_CLIENTS ? self->s.number + 1 : 0; // (the clients' limp joints: a held part's
	// swing dies down, cg_limbbody.c; a client number only: the field has 6 bits, DH 2026-12-04)
}

// Force Grip takes the part or dead body near his aim (WP_GripFindNearMP)
static qboolean WP_GripTakeNearMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	gentity_t* near_ent = WP_GripFindNearMP(self, eye, fwd);
	if (!near_ent)
	{
		return qfalse;
	}
	self->client->ps.fd.forceGripentity_num = near_ent->s.number;
	self->client->gripTargetSpawn = near_ent->client ? near_ent->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
	if (near_ent->client)
	{
		near_ent->client->ps.fd.forceGripStarted = level.time;
	}
	else
	{
		near_ent->genericValue3 = 0; // (DoGripLimbMP: the first frame of the hold)
	}
	self->client->ps.fd.forceGripDamageDebounceTime = 0;
	self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
	self->client->ps.forceHandExtendTime = level.time + 5000;
	return qtrue;
}

// --- DH 2026-12-08, as single player: what lies or stands in a map (g_things.c: a pick-up item, a crate, a model that
// falls) is taken by Force Grip and Force Grasp too, when there is no one living, no part and no body to take. Held as
// a part is held: lifted where it lay at level 1 and 2, carried with the view at level 3. ---

// a thing held by Force Grip or Force Grasp, every frame it is held (the level of the power that holds it)
static void DoGripThingMP(gentity_t* self, gentity_t* thing, const forcePowers_t forcePower)
{
	vec3_t eye = { 0 }, fwd = { 0 }, hand = { 0 };

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	VectorCopy(eye, hand);
	hand[2] -= 12.0f; // (his raised hand)
	if (!G_ThingHoldGrip(thing, self, eye, hand, fwd, self->client->ps.fd.forcePowerLevel[forcePower] > FORCE_LEVEL_2 ? qtrue : qfalse))
	{
		WP_ForcePowerStop(self, forcePower); // gone (picked up, broken), out of reach, behind a wall
	}
}

// the thing near his aim, taken (NULL: there is none he can have)
static gentity_t* WP_GripTakeThingMP(const gentity_t* self, const vec3_t eye, const vec3_t fwd)
{
	gentity_t* thing = G_ThingFindAim(self, eye, fwd, MAX_GRIP_DISTANCE);
	return thing && G_ThingTake(thing, self) ? thing : NULL;
}

static qboolean SJE_MindImmune(const gentity_t* ent);

// his enemy: an NPC's is whom his AI fights, a player's whom his figure looks at (as PM_Enemy in bg_saber.c)
static gentity_t* WP_EnemyOf(const gentity_t* self)
{
	const playerState_t* ps = &self->client->ps;
	gentity_t* foe = self->enemy;

	if (self->s.number < MAX_CLIENTS)
	{
		foe = ps->hasLookTarget && ps->lookTarget >= MAX_CLIENTS && ps->lookTarget < ENTITYNUM_WORLD
			&& g_entities[ps->lookTarget].s.teamowner != NPCTEAM_PLAYER ? &g_entities[ps->lookTarget] : NULL;
	}
	return foe && foe->inuse && foe->client && foe->health > 0 ? foe : NULL;
}

// SP: he reaches for his enemy when he is near, in front of him and in sight, however he aims
static gentity_t* WP_HoldsEnemySP(const gentity_t* self, const float reach)
{
	gentity_t* foe = bg_spForce || self->s.number >= MAX_CLIENTS ? WP_EnemyOf(self) : NULL;
	trace_t tr = { 0 };
	vec3_t eye = { 0 };

	if (!foe || foe->message || self->flags & FL_NO_KNOCKBACK // (not for who carries a key)
		|| Distance(foe->r.currentOrigin, self->r.currentOrigin) >= reach)
	{
		return NULL;
	}
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	if (!InFront(foe->r.currentOrigin, eye, self->client->ps.viewangles, self->s.number < MAX_CLIENTS ? 0.2f : 0.5f))
	{
		return NULL;
	}
	trap->Trace(&tr, eye, NULL, NULL, foe->r.currentOrigin, self->s.number, MASK_SHOT, qfalse, 0, 0);
	return tr.fraction == 1.0f || tr.entityNum == foe->s.number ? foe : NULL;
}

// SP: these can't be lifted: monsters, armour, droids the grip can't crush, who is in the middle of a force jump or at a mounted gun
static qboolean WP_NotLiftedSP(const gentity_t* self, const gentity_t* held, const forcePowers_t power)
{
	return held->client->ps.fd.forceJumpZStart || held->client->ps.weapon == WP_EMPLACED_GUN || SJE_MindImmune(held)
		&& !(power == FP_GRIP ? G_ForceCrushable(self, held) : G_ForceGraspable(self, held)) ? qtrue : qfalse;
}

// SP: nobody grips or grasps the great ones
static qboolean WP_GreatOneSP(const gentity_t* held)
{
	switch (held->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_KYLE:
	case CLASS_TAVION:
	case CLASS_LUKE:
	case CLASS_YODA:
		return held->NPC ? qtrue : qfalse;
	default:
		return qfalse;
	}
}

// SP: they push the hand's owner away, and so does every other Jedi or Reborn when he is only at level 1
static qboolean WP_PushesHandAwaySP(const gentity_t* held, const int lvl)
{
	static const char* const names[] =
	{
		"Yoda", "T_Yoda", "md_Yoda", "md_yoda_ep2", "md_yoda_ot", "md_yoda_hr", "T_Palpatine_sith", "md_palpatine",
		"md_sidious", "md_sidious_ep2", "md_sidious_ep3_red", "md_pal_mof"
	};

	if (!held->NPC)
	{
		return qfalse;
	}
	for (size_t i = 0; held->NPC_type && i < ARRAY_LEN(names); i++)
	{
		if (!Q_stricmp(names[i], held->NPC_type))
		{
			return qtrue;
		}
	}
	switch (held->client->NPC_class)
	{
	case CLASS_REBORN:
	case CLASS_BOC:
	case CLASS_SHADOWTROOPER:
	case CLASS_ALORA:
	case CLASS_JEDI:
	case CLASS_AHSOKA:
	case CLASS_PROJECTION:
	case CLASS_GROGU:
		return held->NPC->rank > RANK_CIVILIAN && lvl < FORCE_LEVEL_2 ? qtrue : qfalse;
	case CLASS_GALEN:
		return qtrue;
	case CLASS_JEDIMASTER:
		return held->client->ps.fd.blockPoints > BLOCKPOINTS_THIRTY || held->NPC->aiFlags2 & NPCAI2_FORCE_USER ? qtrue : qfalse;
	default:
		return WP_GreatOneSP(held) || held->NPC->aiFlags2 & NPCAI2_FORCE_USER ? qtrue : qfalse;
	}
}

// SP: a living one keeps the grip or the grasp off (a script's grip doesn't ask). A friend can be held while there is no enemy
static qboolean WP_WardsOffHoldSP(const gentity_t* self, gentity_t* held, const forcePowers_t power)
{
	const int lvl = self->client->ps.fd.forcePowerLevel[power];
	const gentity_t* foe = WP_EnemyOf(self);

	if (OnSameTeam(self, held) && (held->NPC ? foe && held != foe : !g_friendlyFire.integer)
		|| WP_NotLiftedSP(self, held, power) && !G_BeastMayBeHeld(held, lvl)) // (a rancor is not lifted, but held: g_forcebeast.c)
	{
		return qtrue;
	}
	if (WP_PushesHandAwaySP(held, lvl))
	{
		jedi_play_deflect_sound(held);
		ForceThrow(held, qfalse);
		return qtrue;
	}
	return WP_AbsorbConversion(held, held->client->ps.fd.forcePowerLevel[FP_ABSORB], power, lvl, forcePowerNeeded[lvl][power]) != -1
		? qtrue : qfalse; // (only an Absorb that runs)
}

// SP's WP_ForceArcCanHold: can the arc of a level 3 grip or grasp catch this one too?
qboolean WP_ForceArcHoldsSP(const gentity_t* self, const gentity_t* ent, const forcePowers_t power)
{
	return !ent->NPC || !WP_GreatOneSP(ent) && !WP_NotLiftedSP(self, ent, power) && !OnSameTeam(self, ent) && !ent->message
		&& !(ent->client->playerTeam == self->client->playerTeam && ent->client->playerTeam == NPCTEAM_PLAYER) // (his side in the Missions)
		&& !(ent->flags & FL_NO_KNOCKBACK) ? qtrue : qfalse;
}

// (2026-12-30) how far away the arc catches the others: in Team FFA and the Missions only half as far as the one he aims at, there
// he had half a fight in the air with one grip
float WP_ForceArcReach(void)
{
	const float reach = MAX_GRIP_DISTANCE;

	return level.gametype == GT_TEAM || level.gametype == GT_SINGLE_PLAYER ? (reach > 384.0f ? reach * 0.5f : 192.0f) : reach;
}

// SP: who grips or grasps puts out his hand, whether somebody is there or not, and can do nothing else for the next moments. Where
// SP's rules don't count he tries again in every frame: his arm stays out as long as he holds the key
static void WP_ReachesOut(const gentity_t* self, const forcePowers_t power)
{
	playerState_t* ps = &self->client->ps;
	const qboolean sp = bg_spForce || self->s.number >= MAX_CLIENTS ? qtrue : qfalse;

	self->client->graspStartTime = level.time; // (the grip's too)
	if (!G_ScriptForcesTorsoAnim(self->s.number))
	{
		WP_GripReachAnim(&g_entities[self->s.number], power == FP_GRIP ? BOTH_FORCEGRIP_HOLD : BG_GraspPose(ps, G_EntAnims(self), 100));
		if (!sp)
		{
			ps->torsoTimer = Q_max(ps->torsoTimer, 100);
			if (ps->legsAnim == ps->torsoAnim) // (a clip of his own for the whole body)
			{
				ps->legsTimer = Q_max(ps->legsTimer, ps->torsoTimer);
			}
		}
	}
	if (sp)
	{
		ps->saberMove = LS_READY;
		ps->saberBlocked = BLOCKED_NONE;
		ps->weaponTime = power == FP_GRIP ? 2000 : 1000;
	}
}

// SP: above level 1 he can do nothing else as long as he holds somebody, nor for a second after he has let go; at level 1 only for the
// first moments. But his saber can be thrown at any time: it flies into the one he holds (w_saber.c WP_SaberThrowGripAim)
static void WP_HoldKeepsBusy(gentity_t* self, const usercmd_t* cmd, const int lvl)
{
	playerState_t* ps = &self->client->ps;
	const qboolean sp = bg_spForce || self->s.number >= MAX_CLIENTS ? qtrue : qfalse;
	const int busy = !sp ? 300 : lvl > FORCE_LEVEL_1 ? 1000 : 0;

	if (cmd->buttons & BUTTON_ALT_ATTACK && !(cmd->buttons & BUTTON_ATTACK) && ps->weapon == WP_SABER && !ps->saberInFlight
		&& !(self->client->saber[0].saberFlags & SFL_NOT_THROWABLE) && (sp || ps->weaponTime <= busy))
	{
		ps->weaponTime = 0;
	}
	else if (busy && (sp || ps->weaponTime < busy))
	{
		ps->weaponTime = busy;
	}
}

void ForceGrip(const gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t tfrom = { 0 }, tto = { 0 }, fwd = { 0 };

	if (self->health <= 0)
	{
		return;
	}

	if (!WP_HandFree(self))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->client->ps.userInt3 & 1 << FLAG_PREBLOCK)
	{
		return;
	}

	if (self->client->ps.weaponTime > 0 && (!PM_SaberInParry(self->client->ps.saberMove) || !(self->client->ps.userInt3
		& 1 << FLAG_PREBLOCK)))
	{
		return;
	}

	if (self->client->ps.fd.forceGripUseTime > level.time)
	{
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.forcePower < 75)
		{
			return;
		}
	}

	if (!WP_ForcePowerUsable(self, FP_GRIP) || bg_spForce && self->client->ps.fd.forcePower < 26)
	{
		return;
	}
	WP_ReachesOut(self, FP_GRIP);

	VectorCopy(self->client->ps.origin, tfrom);
	tfrom[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	tto[0] = tfrom[0] + fwd[0] * MAX_GRIP_DISTANCE;
	tto[1] = tfrom[1] + fwd[1] * MAX_GRIP_DISTANCE;
	tto[2] = tfrom[2] + fwd[2] * MAX_GRIP_DISTANCE;

	// (2026-12-22) a grip a script orders is choreography, as SP (scripted_grip): it takes his enemy when he is there and in
	// sight, and the one gripped does not resist it
	const qboolean scripted = self->client->forcePowersForced & 1 << FP_GRIP ? qtrue : qfalse;
	gentity_t* gun = scripted ? NULL : G_ForceCrushGunAim(self);
	if (gun)
	{
		// (2026-12-23) as SP, a gun he looks at is crushed where it hangs (G_ForceCrushGunThink)
		self->client->ps.fd.forceGripentity_num = gun->s.number;
		self->client->gripTargetSpawn = 0;
		self->client->ps.fd.forceGripDamageDebounceTime = 0;
		self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
		self->client->ps.forceHandExtendTime = level.time + 5000;
		G_ForceCrushGunStart(gun);
		return;
	}
	if (scripted && self->enemy && self->enemy->inuse && self->enemy->client
		&& Distance(tfrom, self->enemy->r.currentOrigin) < MAX_GRIP_DISTANCE
		&& InFront(self->enemy->r.currentOrigin, self->client->ps.origin, self->client->ps.viewangles, 0.5f))
	{
		VectorCopy(self->enemy->r.currentOrigin, tto);
	}

	const gentity_t* foe = scripted ? NULL : WP_HoldsEnemySP(self, MAX_GRIP_DISTANCE);
	if (foe)
	{
		tr.entityNum = foe->s.number;
	}
	else
	{
		trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
	}

	gentity_t* living = !scripted && tr.fraction != 1.0f && tr.entityNum != ENTITYNUM_NONE && g_entities[tr.entityNum].client
		&& g_entities[tr.entityNum].health > 0 && WP_HeldAsSP(&g_entities[tr.entityNum]) ? &g_entities[tr.entityNum] : NULL;
	if (living && (!ForcePowerUsableOn(self, living, FP_GRIP) || WP_WardsOffHoldSP(self, living, FP_GRIP)))
	{
		// SP: whoever is alive and can't be held ends it, he doesn't reach for a body or a thing instead
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
		return;
	}

	if (tr.fraction != 1.0 &&
		tr.entityNum != ENTITYNUM_NONE &&
		g_entities[tr.entityNum].client &&
		!g_entities[tr.entityNum].client->ps.fd.forceGripCripple &&
		g_entities[tr.entityNum].client->ps.fd.forceGripBeingGripped < level.time &&
		(scripted || living || ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_GRIP)
			&& !WP_CounterForce(self, &g_entities[tr.entityNum], FP_GRIP)
			&& (g_friendlyFire.integer || !OnSameTeam(self, &g_entities[tr.entityNum]))))
		//don't grip someone who's still crippled
	{
		if (g_entities[tr.entityNum].s.number < MAX_CLIENTS && g_entities[tr.entityNum].client->ps.m_iVehicleNum)
		{
			//a player on a vehicle
			const gentity_t* vehEnt = &g_entities[g_entities[tr.entityNum].client->ps.m_iVehicleNum];
			if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
			{
				if (vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
					vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
				{
					//push the guy off
					vehEnt->m_pVehicle->m_pVehicleInfo->Eject(vehEnt->m_pVehicle,
						(bgEntity_t*)&g_entities[tr.entityNum], qfalse);
				}
			}
		}
		self->client->ps.fd.forceGripentity_num = tr.entityNum;
		self->client->gripTargetSpawn = g_entities[tr.entityNum].client->ps.persistant[PERS_SPAWN_COUNT] + 1;
		WP_ForceArcGrab(self, &g_entities[tr.entityNum], FP_GRIP); // level 3: the others in the arc too
		g_entities[tr.entityNum].client->ps.fd.forceGripStarted = level.time;
		self->client->gripLiftZ = g_entities[tr.entityNum].client->ps.origin[2] + 48;
		if (!scripted && G_ForceCrushable(self, &g_entities[tr.entityNum]))
		{
			G_ForceCrushStart(&g_entities[tr.entityNum]); // a droid is crushed (2026-12-23)
		}
		self->client->ps.fd.forceGripDamageDebounceTime = 0;

		self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
		self->client->ps.forceHandExtendTime = level.time + 5000;
	}
	else if (WP_GripTakeNearMP(self, tfrom, fwd))
	{// nobody alive straight ahead: a cut-off part or a dead body near his aim (DH 2026-12-03)
	}
	else if (ForceGripCorpse(self, tfrom, tto))
	{// nobody alive in reach: a body (Jace 2026-11-04)
	}
	else
	{
		const gentity_t* thing = WP_GripTakeThingMP(self, tfrom, fwd);
		if (thing)
		{// nobody and no body: a thing near his aim (DH 2026-12-08)
			self->client->ps.fd.forceGripentity_num = thing->s.number;
			self->client->gripTargetSpawn = 0;
			self->client->ps.fd.forceGripDamageDebounceTime = 0;
			self->client->ps.forceHandExtend = HANDEXTEND_FORCE_HOLD;
			self->client->ps.forceHandExtendTime = level.time + 5000;
		}
		else
		{
			self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
		}
	}
}

void ForceDashAnimDash(gentity_t* self)
{
	const int setAnimOverride = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;

	if (self->client->pers.cmd.rightmove > 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_R, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.rightmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_L, setAnimOverride, 0);
	}
	else if (self->client->pers.cmd.forwardmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_B, setAnimOverride, 0);
	}
	else
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_DASH_F, setAnimOverride, 0);
	}
}

void ForceSeeing(gentity_t* self)
{
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_SEE)
	{
		WP_ForcePowerStop(self, FP_SEE);
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_SEE))
	{
		return;
	}

	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	WP_ForcePowerStart(self, FP_SEE, 0);

	if (self->client->ps.saberLockTime < level.time && !PM_InKnockDown(&self->client->ps))
	{
		WP_PowerPose(self, FP_SEE, BOTH_FORCE_DRAIN_HOLD);
	}

	G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/see.wav"));
	G_Sound(self, TRACK_CHANNEL_5, seeLoopSound);
}

#define	DESTRUCTION_RANGE				150

static int ForceShootDestruction(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t forward = { 0 };
	int numDrained = 0;

	if (self->health <= 0)
	{
		return 0;
	}

	if (self->client->ps.fd.forcePower < 85)
	{
		return 0;
	}

	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
	{
		vec3_t center = { 0 };
		vec3_t mins = { 0 };
		vec3_t maxs = { 0 };
		vec3_t v = { 0 };
		const float radius = MAX_DRAIN_DISTANCE;
		static gentity_t* entity_list[MAX_GENTITIES];
		static int iEntityList[MAX_GENTITIES];
		int i = 0;

		VectorCopy(self->client->ps.origin, center);
		for (i = 0; i < 3; i++)
		{
			mins[i] = center[i] - radius;
			maxs[i] = center[i] + radius;
		}
		const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

		i = 0;
		while (i < num_listed_entities)
		{
			entity_list[i] = &g_entities[iEntityList[i]];

			i++;
		}

		for (int e = 0; e < num_listed_entities; e++)
		{
			vec3_t size = { 0 };
			vec3_t ent_org = { 0 };
			vec3_t dir = { 0 };
			float dot = 0.0f;
			const gentity_t* traceEnt = entity_list[e];

			if (!traceEnt)
				continue;
			if (traceEnt == self)
				continue;
			if (!traceEnt->inuse)
				continue;
			if (!traceEnt->takedamage)
				continue;
			if (traceEnt->health <= 0) //no torturing corpses
				continue;
			if (!traceEnt->client)
				continue;
			if (!traceEnt->client->ps.fd.forcePower)
				continue;
			if (OnSameTeam(self, traceEnt) && !g_friendlyFire.integer)
				continue;
			//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
			// find the distance from the edge of the bounding box
			for (i = 0; i < 3; i++)
			{
				if (center[i] < traceEnt->r.absmin[i])
				{
					v[i] = traceEnt->r.absmin[i] - center[i];
				}
				else if (center[i] > traceEnt->r.absmax[i])
				{
					v[i] = center[i] - traceEnt->r.absmax[i];
				}
				else
				{
					v[i] = 0;
				}
			}

			VectorSubtract(traceEnt->r.absmax, traceEnt->r.absmin, size);
			VectorMA(traceEnt->r.absmin, 0.5, size, ent_org);

			//see if they're in front of me
			//must be within the forward cone
			VectorSubtract(ent_org, center, dir);
			VectorNormalize(dir);
			if ((dot = DotProduct(dir, forward)) < 0.5)
				continue;

			//must be close enough
			const float dist = VectorLength(v);
			if (dist >= radius)
			{
				continue;
			}

			//in PVS?
			if (!traceEnt->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
			{
				//must be in PVS
				continue;
			}

			//Now check and see if we can actually hit it
			trap->Trace(&tr, self->client->ps.origin, vec3_origin, vec3_origin, ent_org, self->s.number, MASK_SHOT,
				qfalse, 0, 0);
			if (tr.fraction < 1.0f && tr.entityNum != traceEnt->s.number)
			{
				//must have clear LOS
				continue;
			}

			// ok, we are within the radius, add us to the incoming list
			if (dist >= DESTRUCTION_RANGE)
			{
				WP_FireDestruction(self, self->client->ps.fd.forcePowerLevel[FP_DRAIN]);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/destruction.mp3"));
				WP_ForcePowerDrain(&self->client->ps, FP_DRAIN, 50);
			}
			numDrained = 1;
		}
	}

	self->client->ps.activeForcePass = self->client->ps.fd.forcePowerLevel[FP_DRAIN] + FORCE_LEVEL_3;

	self->client->ps.fd.forcePowerRegenDebounceTime = level.time + 500;

	return numDrained;
}

static void ForceJumpCharge(gentity_t* self, usercmd_t* ucmd)
{
	//I guess this is unused now. Was used for the "charge" jump type.
	const float forceJumpChargeInterval = forceJumpStrength[0] / (FORCE_JUMP_CHARGE_TIME / FRAMETIME);

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!self->client->ps.fd.forceJumpCharge && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}

	if (self->client->ps.fd.forcePower < forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][
		FP_LEVITATION])
	{
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
		return;
	}

	if (!self->client->ps.fd.forceJumpCharge)
	{
		self->client->ps.fd.forceJumpAddTime = 0;
	}

	if (self->client->ps.fd.forceJumpAddTime >= level.time)
	{
		return;
	}

	//need to play sound
	if (!self->client->ps.fd.forceJumpCharge)
	{
		G_Sound(self, TRACK_CHANNEL_1, G_SoundIndex("sound/weapons/force/jumpbuild.wav"));
	}

	//Increment
	if (self->client->ps.fd.forceJumpAddTime < level.time)
	{
		self->client->ps.fd.forceJumpCharge += forceJumpChargeInterval * 50;
		self->client->ps.fd.forceJumpAddTime = level.time + 500;
	}

	//clamp to max strength for current level
	if (self->client->ps.fd.forceJumpCharge > forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]])
	{
		self->client->ps.fd.forceJumpCharge = forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]];
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
	}

	//clamp to max available force power
	if (self->client->ps.fd.forceJumpCharge / forceJumpChargeInterval / (FORCE_JUMP_CHARGE_TIME / FRAMETIME) *
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][FP_LEVITATION] > self->client->ps.fd.
		forcePower)
	{
		//can't use more than you have
		G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
		self->client->ps.fd.forceJumpCharge = self->client->ps.fd.forcePower * forceJumpChargeInterval / (
			FORCE_JUMP_CHARGE_TIME / FRAMETIME);
	}
}

void ForceJump(gentity_t* self, const usercmd_t* ucmd)
{
	vec3_t jumpVel = { 0 };

	if (self->client->ps.fd.forcePowerDuration[FP_LEVITATION] > level.time)
	{
		return;
	}
	if (!WP_ForcePowerUsable(self, FP_LEVITATION))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->s.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}
	if (self->health <= 0)
	{
		return;
	}

	if (self->client->pers.botclass == BCLASS_MANDOLORIAN
		|| self->client->pers.botclass == BCLASS_BOBAFETT
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		Boba_FlyStart(self);
	}

	self->client->fjDidJump = qtrue;

	const float forceJumpChargeInterval = forceJumpStrength[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]] / (
		FORCE_JUMP_CHARGE_TIME / FRAMETIME);

	WP_GetVelocityForForceJump(self, jumpVel, ucmd);

	//FIXME: sound effect
	self->client->ps.fd.forceJumpZStart = self->client->ps.origin[2]; //remember this for when we land
	VectorCopy(jumpVel, self->client->ps.velocity);

	WP_ForcePowerStart(self, FP_LEVITATION,
		self->client->ps.fd.forceJumpCharge / forceJumpChargeInterval / (FORCE_JUMP_CHARGE_TIME /
			FRAMETIME) * forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_LEVITATION]][
				FP_LEVITATION]);
	self->client->ps.fd.forceJumpCharge = 0;
	self->client->ps.forceJumpFlip = qtrue;

	// We've just jumped, we're not gonna be on the ground in the following frames.
	// This makes sure npc's wont trigger the ForceJump function multiple times before detecting that they have left the ground.
	self->client->ps.groundEntityNum = ENTITYNUM_NONE;
}

static void WP_AddAsMindtricked(forcedata_t* fd, const int entNum)
{
	if (!fd)
	{
		return;
	}

	if (entNum > 47)
	{
		fd->forceMindtrickTargetIndex4 |= (1 << (entNum - 48));
	}
	else if (entNum > 31)
	{
		fd->forceMindtrickTargetIndex3 |= (1 << (entNum - 32));
	}
	else if (entNum > 15)
	{
		fd->forceMindtrickTargetIndex2 |= (1 << (entNum - 16));
	}
	else
	{
		fd->forceMindtrickTargetIndex |= (1 << entNum);
	}
}

// the NPC team a mind trick reads its user as (2026-11-19): an NPC's own; in a mission a player is SP's player
// (NPCTEAM_PLAYER, or the side the map's scripts put him on: G_MissionSideTeam): his session team is free (0), so every NPC, his allies too, counted as an enemy and a charmed one
// turned neutral; in the team modes red stands for the Imperials (NPCTEAM_ENEMY) and blue for the Rebels
// (NPCTEAM_PLAYER), as the level 3 turn below has them; in the other modes free, as before
static int WP_MindTrickUserTeam(const gentity_t* self)
{
	if (self->NPC)
	{
		return self->client->playerTeam;
	}
	if (G_IsMission())
	{
		return G_MissionSideTeam();
	}
	return self->client->sess.sessionTeam;
}

// Does the trick turn him to the player's side? SP: from level 3, and who can't fight, Tuskens and Noghri are only confused
static qboolean WP_MindTrickTurns(const gentity_t* self, const gentity_t* victim)
{
	return self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && (!bg_spForce || victim->s.weapon != WP_NONE
		&& victim->client->NPC_class != CLASS_TUSKEN && victim->client->NPC_class != CLASS_NOGHRI) ? qtrue : qfalse;
}

static qboolean ForceTelepathyCheckDirectNPCTarget(gentity_t* self, trace_t* tr, qboolean* tookPower)
{
	qboolean targetLive = qfalse;
	vec3_t tfrom = { 0 }, tto = { 0 }, fwd = { 0 };
	// A Mission: SP's reach (WP_ForceTelepathy) - 2048 from the eye, and through what can be seen through. The three
	// that a Mission needs tricked stand behind a pane or far off (the jailer of doom_detention, the officer of
	// cairn_assembly, the ugnaught of bespin_undercity): half the trick distance, stopped by glass, never got to them.
	const qboolean mission = G_IsMission();
	const float reach = mission ? 2048.0f : MAX_TRICK_DISTANCE / 2;

	//Check for a direct usage on NPCs first
	VectorCopy(self->client->ps.origin, tfrom);
	tfrom[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
	tto[0] = tfrom[0] + fwd[0] * reach;
	tto[1] = tfrom[1] + fwd[1] * reach;
	tto[2] = tfrom[2] + fwd[2] * reach;

	trap->Trace(tr, tfrom, NULL, NULL, tto, self->s.number, mission ? MASK_OPAQUE | CONTENTS_BODY : MASK_PLAYERSOLID,
		qfalse, 0, 0);

	if (tr->entityNum == ENTITYNUM_NONE
		|| tr->fraction == 1.0f
		|| tr->allsolid
		|| tr->startsolid)
	{
		return qfalse;
	}

	gentity_t* traceEnt = &g_entities[tr->entityNum];

	if (traceEnt->NPC && traceEnt->NPC->scriptFlags & SCF_NO_FORCE)
	{
		return qfalse;
	}

	if (traceEnt && traceEnt->client)
	{
		switch (traceEnt->client->NPC_class)
		{
		case CLASS_GALAKMECH: //cant grip him, he's in armor
		case CLASS_ATST: //much too big to grip!
			//no droids either
		case CLASS_PROBE:
		case CLASS_GONK:
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_MOUSE:
		case CLASS_SEEKER:
		case CLASS_REMOTE:
		case CLASS_PROTOCOL:
		case CLASS_ASSASSIN_DROID:
		case CLASS_OBJECT:
		case CLASS_SABER_DROID:
		case CLASS_BOBAFETT:
		case CLASS_MANDALORIAN:
		case CLASS_JANGO:
		case CLASS_JANGODUAL:
		case CLASS_DROIDEKA:
			break;
		case CLASS_RANCOR:
			targetLive = traceEnt->spawnflags & 1 ? qfalse : qtrue;
			break;
		default:
			targetLive = qtrue;
			break;
		}
	}

	if (traceEnt->s.number < MAX_CLIENTS)
	{
		//a regular client
		return qfalse;
	}

	if (targetLive && traceEnt->NPC && (!mission || traceEnt->health > 0))
	{
		//hit an organic non-player
		vec3_t eyeDir = { 0 };
		if (G_ActivateBehavior(traceEnt, BSET_MINDTRICK))
		{
			//activated a script on him
			//FIXME: do the visual sparkles effect on their heads, still?
			WP_ForcePowerStart(self, FP_TELEPATHY, 0);
		}
		else if (traceEnt->client->playerTeam != WP_MindTrickUserTeam(self))
		{
			//an enemy
			int override = 0;
			if (traceEnt->NPC->scriptFlags & SCF_NO_MIND_TRICK)
			{
			}
			else if (traceEnt->s.weapon != WP_SABER && traceEnt->client->NPC_class != CLASS_REBORN)
			{
				//haha!  Jedi aren't easily confused!
				if (WP_MindTrickTurns(self, traceEnt))
				{
					if (bg_spForce) // (SP: this costs more)
					{
						if (self->client->ps.fd.forcePower < 50)
						{
							return qfalse;
						}
						override = 50;
					}
					//turn them to our side
					//if mind trick 3 and aiming at an enemy need more force power
					if (traceEnt->s.weapon != WP_NONE)
					{
						//don't charm people who aren't capable of fighting... like ugnaughts and droids
						int newPlayerTeam = 0, newEnemyTeam = 0;

						if (traceEnt->enemy)
						{
							G_ClearEnemy(traceEnt);
						}
						if (traceEnt->NPC)
						{
							traceEnt->client->leader = self;
						}
						//FIXME: maybe pick an enemy right here?
						if (self->NPC)
						{
							//NPC
							newPlayerTeam = self->client->playerTeam;
							newEnemyTeam = self->client->enemyTeam;
						}
						else
						{
							//client/bot
							if (G_IsMission())
							{
								//a mission's player: on his side, as SP (2026-11-19)
								newPlayerTeam = G_MissionSideTeam();
								newEnemyTeam = G_MissionSideEnemy();
							}
							else if (self->client->sess.sessionTeam == TEAM_BLUE)
							{
								//rebel
								newPlayerTeam = NPCTEAM_PLAYER;
								newEnemyTeam = NPCTEAM_ENEMY;
							}
							else if (self->client->sess.sessionTeam == TEAM_RED)
							{
								//imperial
								newPlayerTeam = NPCTEAM_ENEMY;
								newEnemyTeam = NPCTEAM_PLAYER;
							}
							else
							{
								//neutral - wasn't attack anyone
								newPlayerTeam = NPCTEAM_NEUTRAL;
								newEnemyTeam = NPCTEAM_NEUTRAL;
							}
						}
						//store these for retrieval later
						traceEnt->genericValue1 = traceEnt->client->playerTeam;
						traceEnt->genericValue2 = traceEnt->client->enemyTeam;
						traceEnt->genericValue3 = traceEnt->s.teamowner;
						//set the new values
						traceEnt->client->playerTeam = newPlayerTeam;
						traceEnt->client->enemyTeam = newEnemyTeam;
						traceEnt->s.teamowner = newPlayerTeam;
						traceEnt->NPC->charmedTime = level.time + (bg_spForce ? mindTrickTimeSP : mindTrickTime)[self->client->ps.fd.forcePowerLevel[
							FP_TELEPATHY]];
					}
				}
				else
				{
					//just confuse them
					//somehow confuse them?  Set don't fire to true for a while?  Drop their aggression?  Maybe just take their enemy away and don't let them pick one up for a while unless shot?
					traceEnt->NPC->confusionTime = level.time + (bg_spForce ? mindTrickTimeSP : mindTrickTime)[self->client->ps.fd.forcePowerLevel[
						FP_TELEPATHY]]; //confused for about 10 seconds

					NPC_PlayConfusionSound(traceEnt);
					if (traceEnt->enemy)
					{
						G_ClearEnemy(traceEnt);
					}
				}
			}
			else
			{
				npc_jedi_play_confusion_sound(traceEnt);
			}
			WP_ForcePowerStart(self, FP_TELEPATHY, override);
		}
		else if (traceEnt->client->playerTeam == WP_MindTrickUserTeam(self))
		{
			//an ally
			//maybe just have him look at you?  Respond?  Take your enemy?
			if (traceEnt->client->ps.pm_type < PM_DEAD && traceEnt->NPC != NULL && !(traceEnt->NPC->scriptFlags &
				SCF_NO_RESPONSE))
			{
				NPC_UseResponse(traceEnt, self, qfalse);
				WP_ForcePowerStart(self, FP_TELEPATHY, 1);
			}
		} //NOTE: no effect on TEAM_NEUTRAL?
		AngleVectors(traceEnt->client->renderInfo.eyeAngles, eyeDir, NULL, NULL);
		VectorNormalize(eyeDir);
		G_PlayEffectID(G_EffectIndex("force/force_touch"), traceEnt->client->renderInfo.eyePoint, eyeDir);
		WP_MindTrickGesture(self, BOTH_MINDTRICK1);
	}
	else
	{
		if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_1 && tr->fraction * 2048 > 64)
		{
			//don't create a diversion less than 64 from you of if at power level 1
			//use distraction anim instead
			G_PlayEffectID(G_EffectIndex("force/force_touch"), tr->endpos, tr->plane.normal);
			AddSoundEvent(self, tr->endpos, 512, AEL_SUSPICIOUS, qtrue, qtrue);
			AddSightEvent(self, tr->endpos, 512, AEL_SUSPICIOUS, 50);
			WP_ForcePowerStart(self, FP_TELEPATHY, 0);
			*tookPower = qtrue;
		}
		WP_MindTrickGesture(self, BOTH_MINDTRICK2); // SP: another wave of the hand for the diversion, a droid or a dead man
	}
	return qtrue;
}

const int STASIS_TIME = 5000;
const int STASISJEDI_TIME = 2500;

void ForceTelepathy(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t tto = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 }, fwdangles = { 0 }, forward = { 0 }, right = { 0 }, center = { 0 };
	float vision_arc = 0;
	float radius = MAX_TRICK_DISTANCE;
	qboolean took_power = qfalse;

	if (self->health <= 0)
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (!WP_HandFree(self))
	{
		return;
	}

	if (self->client->ps.weapon == WP_TURRET)
	{
		return;
	}

	if (self->client->ps.weaponTime >= 800) // (SP: he has just done one)
	{
		return;
	}

	if (self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG])
	{
		//can't mind trick while carrying the flag
		return;
	}

	if (self->client->ps.forceAllowDeactivateTime < level.time &&
		self->client->ps.fd.forcePowersActive & 1 << FP_TELEPATHY)
	{
		WP_ForcePowerStop(self, FP_TELEPATHY);
		return;
	}

	if (!WP_ForcePowerUsable(self, FP_TELEPATHY))
	{
		return;
	}

	BG_ClearRocketLock(&self->client->ps);

	if (ForceTelepathyCheckDirectNPCTarget(self, &tr, &took_power))
	{
		//hit an NPC directly
		self->client->ps.forceAllowDeactivateTime = level.time + 1500;

		if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/force_stasis.mp3"));
		}
		else
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
		}
		return;
	}
	if (G_IsMission())
	{
		return; // as SP: only whom or what he looks at. The rest below tricks everybody around him, for players who fight each other
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_2)
	{
		vision_arc = 180;
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_3)
	{
		vision_arc = 360;
		radius = MAX_TRICK_DISTANCE * 2.0f;
	}

	VectorCopy(self->client->ps.viewangles, fwdangles);
	AngleVectors(fwdangles, forward, right, NULL);
	VectorCopy(self->client->ps.origin, center);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] == FORCE_LEVEL_1)
	{
		if (tr.fraction != 1.0 &&
			tr.entityNum != ENTITYNUM_NONE &&
			g_entities[tr.entityNum].inuse &&
			g_entities[tr.entityNum].client &&
			g_entities[tr.entityNum].client->pers.connected &&
			g_entities[tr.entityNum].client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			WP_AddAsMindtricked(&self->client->ps.fd, tr.entityNum);
			if (!took_power)
			{
				WP_ForcePowerStart(self, FP_TELEPATHY, 0);
			}

			if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/force_stasis.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
			}
			WP_MindTrickGesture(self, BOTH_MINDTRICK1);
			return;
		}
		return;
	}
	static int entity_list[MAX_GENTITIES];
	int e = 0;
	qboolean gotatleastone = qfalse;
	vec3_t dir = { 0, 0, 1 };

	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	while (e < num_listed_entities)
	{
		gentity_t* ent = &g_entities[entity_list[e]];

		if (ent)
		{
			vec3_t a = { 0 };
			vec3_t thispush_org = { 0 };
			//not in the arc, don't consider it
			if (ent->client)
			{
				VectorCopy(ent->client->ps.origin, thispush_org);
			}
			else
			{
				VectorCopy(ent->s.pos.trBase, thispush_org);
			}
			VectorCopy(self->client->ps.origin, tto);
			tto[2] += self->client->ps.viewheight;
			VectorSubtract(thispush_org, tto, a);
			vectoangles(a, a);

			if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.eType == ET_MISSILE && ent->s.eType != TR_STATIONARY)
			{
				vec3_t dir2_me = { 0 };
				VectorSubtract(self->r.currentOrigin, ent->r.currentOrigin, dir2_me);
				const float missilemovement = DotProduct(ent->s.pos.trDelta, dir2_me);

				if (missilemovement >= 0)
				{
					G_StasisMissile(self, ent, forward);
				}
			}
			if (!ent->client)
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (!In_field_of_vision(self->client->ps.viewangles, vision_arc, a))
			{
				//only bother with arc rules if the victim is a client
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (!ForcePowerUsableOn(self, ent, FP_TELEPATHY))
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
			else if (OnSameTeam(self, ent))
			{
				entity_list[e] = ENTITYNUM_NONE;
			}
		}
		ent = &g_entities[entity_list[e]];

		if (ent && ent != self && ent->client)
		{
			gotatleastone = qtrue;
			WP_AddAsMindtricked(&self->client->ps.fd, ent->s.number);

			if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.weapon != WP_SABER)
			{
				ent->client->frozenTime = level.time + STASIS_TIME;
				ent->client->ps.userInt3 |= 1 << FLAG_FROZEN;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_UP;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_DOWN;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_RIGHT;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_LEFT;
				ent->client->viewLockTime = level.time + STASIS_TIME;
				ent->client->ps.legsTimer = ent->client->ps.torsoTimer = level.time + STASIS_TIME;
				G_SetAnim(ent, NULL, SETANIM_BOTH, WeaponReadyAnim[ent->client->ps.weapon], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 500);
				ent->client->ps.saberMove = ent->client->ps.saberBounceMove = LS_READY;
				//don't finish whatever saber anim you may have been in
				ent->client->ps.saberBlocked = BLOCKED_NONE;
				player_Freeze(ent);
			}
			else if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2 && ent->s.weapon == WP_SABER &&
				ent->client->ps.fd.forcePower <= 75)
			{
				ent->client->frozenTime = level.time + STASISJEDI_TIME;
				ent->client->ps.userInt3 |= 1 << FLAG_FROZEN;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_UP;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_DOWN;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_RIGHT;
				ent->client->ps.stats[STAT_VIEWLOCK] |= LOCK_LEFT;
				ent->client->viewLockTime = level.time + STASISJEDI_TIME;
				ent->client->ps.legsTimer = ent->client->ps.torsoTimer = level.time + STASISJEDI_TIME;
				G_SetAnim(ent, NULL, SETANIM_BOTH, WeaponReadyAnim[ent->client->ps.weapon], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
				G_AddEvent(ent, EV_STASIS, DirToByte(dir));
				ent->client->ps.saberMove = ent->client->ps.saberBounceMove = LS_READY;
				//don't finish whatever saber anim you may have been in
				ent->client->ps.saberBlocked = BLOCKED_NONE;
				player_Freeze(ent);
			}
			else
			{
				if (ent->client->ps.userInt3 |= 1 << FLAG_FROZEN)
				{
					ent->client->ps.userInt3 &= ~(1 << FLAG_FROZEN);
				}
				Player_CheckFreeze(ent);
				G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD, 0);
			}
		}
		e++;
	}

	if (!gotatleastone)
	{
		return; // nobody there: as in SP nothing happens
	}
	self->client->ps.forceAllowDeactivateTime = level.time + 1500;

	if (!took_power)
	{
		WP_ForcePowerStart(self, FP_TELEPATHY, 0);
	}
	if (self->client->ps.fd.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_2)
	{
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/force_stasis.mp3"));
	}
	else
	{
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distract.wav"));
	}
	WP_MindTrickGesture(self, BOTH_MINDTRICK1);
}

static void GEntity_UseFunc(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	GlobalUse(self, other, activator);
}

// (2026-12-14) SP's push rules name the pusher by his NPC class or NPC file. An MP player has neither: he is named
// by his class (pers.botclass, from his model - Palpatine is a Sith lord there), Grogu by his model name, as he
// has no player class. wideList: the list SP uses against a player target (ShouldPlayerResistForceThrow), else
// the shorter one it uses against an NPC target (Desann, a Sith lord, Vader, Yoda)
static qboolean WP_StrongPusher(const gentity_t* pusher, const qboolean wideList)
{
	if (!pusher || !pusher->client)
	{
		return qfalse;
	}
	if (pusher->s.eType == ET_NPC || pusher->NPC)
	{
		const int npcClass = pusher->client->NPC_class;
		const char* npcType = pusher->NPC_type;

		if (npcClass == CLASS_DESANN || npcClass == CLASS_SITHLORD || npcClass == CLASS_VADER
			|| npcType && !Q_stricmp("Yoda", npcType))
		{
			return qtrue;
		}
		return wideList && (npcClass == CLASS_GROGU
			|| npcType && (!Q_stricmp("T_Yoda", npcType) || !Q_stricmp("jedi_kdm1", npcType)
				|| !Q_stricmp("RebornBoss", npcType) || !Q_stricmp("T_Palpatine_sith", npcType))) ? qtrue : qfalse;
	}
	switch (pusher->client->pers.botclass)
	{
	case BCLASS_DESANN:
	case BCLASS_SITHLORD:
	case BCLASS_VADER:
	case BCLASS_YODA:
		return qtrue;
	default:
		break;
	}
	return wideList && !Q_stricmpn(pusher->client->modelname, "grogu", 5) ? qtrue : qfalse;
}

// (2026-12-14) SP WP_ForceKnockdown: "desann always knocks down, unless you're Luke" - as SP's code has it, Desann
// and a Sith lord always, Vader unless the target is Luke
qboolean WP_PushAlwaysKnocksDown(const gentity_t* pusher, const gentity_t* target)
{
	if (!pusher || !pusher->client || !target || !target->client)
	{
		return qfalse;
	}
	const qboolean npcPusher = pusher->s.eType == ET_NPC || pusher->NPC ? qtrue : qfalse;
	const qboolean npcTarget = target->s.eType == ET_NPC || target->NPC ? qtrue : qfalse;

	if (npcPusher ? pusher->client->NPC_class == CLASS_DESANN || pusher->client->NPC_class == CLASS_SITHLORD
		: pusher->client->pers.botclass == BCLASS_DESANN || pusher->client->pers.botclass == BCLASS_SITHLORD)
	{
		return qtrue;
	}
	if (npcPusher ? pusher->client->NPC_class == CLASS_VADER : pusher->client->pers.botclass == BCLASS_VADER)
	{
		return (npcTarget ? target->client->NPC_class == CLASS_LUKE : target->client->pers.botclass == BCLASS_LUKE)
			? qfalse : qtrue;
	}
	return qfalse;
}

static qboolean ShouldPlayerResistForceThrow(const gentity_t* self, const gentity_t* thrower, const qboolean pull)
{
	int power_use = 0;

	if (self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return 0;
	}

	if (self->client->ps.weaponTime > 0)
	{
		return 0;
	}

	if (self->health <= 0)
	{
		return 0;
	}

	if (self->client->ps.powerups[PW_DISINT_4] > level.time)
	{
		return 0;
	}

	if (PM_KnockDownAnimExtended(self->client->ps.legsAnim) || PM_KnockDownAnimExtended(self->client->ps.torsoAnim))
	{
		return 0;
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		//don't throw saber when in special attack (alt+attack)
		return 0;
	}

	if (!WP_CounterForce(thrower, self, pull ? FP_PULL : FP_PUSH))
	{
		//wasn't able to counter due to generic counter issue
		return 0;
	}

	if (!WP_ForcePowerUsable(self, FP_ABSORB))
	{
		return 0;
	}

	if (!InFront(thrower->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.3f))
	{
		//not facing the attacker
		return 0;
	}

	if (self->client->ps.weaponstate == WEAPON_CHARGING ||
		self->client->ps.weaponstate == WEAPON_CHARGING_ALT)
	{
		//don't auto defend when charging a weapon
		return 0;
	}

	if (level.gametype == GT_SIEGE &&
		pull &&
		thrower && thrower->client)
	{
		//in siege, pull will affect people if they are not facing you, so they can't run away so much
		vec3_t d = { 0 };

		VectorSubtract(thrower->client->ps.origin, self->client->ps.origin, d);
		vectoangles(d, d);

		const float a = AngleSubtract(d[YAW], self->client->ps.viewangles[YAW]);

		if (a > 60.0f || a < -60.0f)
		{
			//if facing more than 60 degrees away they cannot defend
			return 0;
		}
	}

	if (pull)
	{
		power_use = FP_PULL;
	}
	else
	{
		power_use = FP_PUSH;
	}

	if (!WP_ForcePowerUsable(self, power_use))
	{
		return 0;
	}

	// (2026-12-14) SP: only a 30 % chance of resisting a push / pull from Desann, a Sith lord, Vader, Grogu, Yoda,
	// jedi_kdm1, the Reborn boss or Palpatine
	if (WP_StrongPusher(thrower, qtrue) && Q_irand(0, 2) > 0)
	{
		return 0;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//you cannot counter a push/pull if you're in the air
		return 0;
	}

	self->client->ps.powerups[PW_MEDITATE] = level.time + self->client->ps.torsoTimer + 3000;
	return 1;
}

qboolean G_InGetUpAnim(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}

	switch (ps->torsoAnim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}

	return qfalse;
}

void G_LetGoOfWall(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
	ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	if (PM_InReboundJump(ent->client->ps.legsAnim)
		|| PM_InReboundHold(ent->client->ps.legsAnim))
	{
		ent->client->ps.legsTimer = 0;
	}
	if (PM_InReboundJump(ent->client->ps.torsoAnim)
		|| PM_InReboundHold(ent->client->ps.torsoAnim))
	{
		ent->client->ps.torsoTimer = 0;
	}
}

float forcePushPullRadius[NUM_FORCE_POWER_LEVELS] =
{
	0, //none
	384, //256,
	448, //384,
	512
};

//what a push, a pull or a Force Repulse does with the one it meets, the SP way (wp_saber.cpp ForceThrow)
typedef enum
{
	THROW_DEFAULT, //a player where MP's own rules count
	THROW_IGNORE, //leave this one alone
	THROW_RESIST, //counter it
	THROW_DOWN_HARD, //down hard where he stands, he doesn't see it coming
	THROW_DOWN, //down where he stands, out of a saber lock too
	THROW_SHOVE //thrown away, and down
} forceThrowReaction_t;

// (2026-12-16) SP's WP_ForceThrowHazardTrooper: a living hazard trooper isn't thrown by push or pull. Level 1: he
// notices you; level 2: he stops for 1.5-2.5 s and says so; level 3: he staggers too (a few steps back, or forward).
static void WP_ForceThrowHazardTrooper(gentity_t* self, gentity_t* trooper, const qboolean pull)
{
	if (!self || !self->client || !trooper || !trooper->client)
	{
		return;
	}
	const int level_used = self->client->ps.fd.forcePowerLevel[pull ? FP_PULL : FP_PUSH];

	//all levels: see effect on them, they notice us
	trooper->client->pushEffectTime = level.time + 600;

	if (level_used > FORCE_LEVEL_1)
	{
		//level 2: they stop for a couple seconds and make a sound
		trooper->painDebounceTime = level.time + Q_irand(1500, 2500);
		G_AddVoiceEvent(trooper, Q_irand(EV_PUSHED1, EV_PUSHED3), Q_irand(1000, 3000));
		if (trooper->NPC)
		{
			NPC_PainBy(trooper, self, 0, MOD_MELEE);
		}

		if (level_used > FORCE_LEVEL_2)
		{
			//level 3: they actually play a pushed anim and stumble a bit
			vec3_t haz_angles = { 0, trooper->r.currentAngles[YAW], 0 };
			int anim;
			if (InFront(self->r.currentOrigin, trooper->r.currentOrigin, haz_angles, 0.0f))
			{
				//I'm in front of him
				anim = pull ? BOTH_PAIN4 : BOTH_PAIN1;
			}
			else
			{
				//I'm behind him
				anim = pull ? BOTH_PAIN1 : BOTH_PAIN4;
			}
			//BOTH_PAIN1: a couple of steps back; BOTH_PAIN4: a stumble forward
			AngleVectors(haz_angles, trooper->client->ps.velocity, NULL, NULL);
			VectorScale(trooper->client->ps.velocity, anim == BOTH_PAIN1 ? -40.0f : 80.0f, trooper->client->ps.velocity);
			trooper->client->ps.pm_flags |= PMF_TIME_NOFRICTION;
			NPC_SetAnim(trooper, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			trooper->painDebounceTime += trooper->client->ps.torsoTimer;
			trooper->client->ps.pm_time = trooper->client->ps.torsoTimer;
		}
		if (trooper->NPC && trooper->NPC->shotTime < trooper->painDebounceTime)
		{
			trooper->NPC->shotTime = trooper->painDebounceTime;
		}
		trooper->client->ps.weaponTime = trooper->painDebounceTime - level.time;
	}
	else if (trooper->NPC
		&& !trooper->enemy //not mad at anyone
		&& trooper->client->playerTeam != self->client->playerTeam //not on our team
		&& !(trooper->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY) //not locked on an enemy
		&& !(trooper->NPC->scriptFlags & SCF_IGNORE_ENEMIES) //not ignoring enemies
		&& !(self->flags & FL_NOTARGET)) //I'm not in notarget
	{
		//level 1: no pain reaction, but they should still notice
		G_SetEnemy(trooper, self);
	}
}

/*
SP's rule which player braces against a push, a pull or a repulse (ShouldPlayerResistForceThrow, PlayerisResistingForceThrow): he stands free
and faces the thrower, and he holds the Force block, or has his saber or fists and pushes himself or is lucky, the more his own power is
above the thrower's. A master gets through two times out of three
*/
static qboolean WP_PlayerResistsThrowSP(gentity_t* self, gentity_t* thrower, const forcePowers_t power)
{
	playerState_t* ps = &self->client->ps;
	const forcePowers_t own = power == FP_PULL ? FP_PULL : FP_PUSH;
	const int torso = BG_UnstyleAnim(ps->torsoAnim);

	if (self->health <= 0)
	{
		return qfalse;
	}
	if (self->client->repulseChargeStart || ps->fd.forcePowersActive & 1 << FP_DARK_STASIS)
	{
		return qtrue; //nothing moves him while he charges these
	}
	if (ps->fd.forceRageRecoveryTime >= level.time || ps->groundEntityNum == ENTITYNUM_NONE
		|| ps->fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1
		|| torso == BOTH_FORCEGRIP_HOLD || torso == BOTH_FORCE_DRAIN_GRAB_START || torso == BOTH_FORCE_DRAIN_GRAB_HOLD
		|| PM_InKnockDown(ps) || BG_KnockDownAnim(ps->legsAnim) || BG_KnockDownAnim(ps->torsoAnim) || PM_StaggerAnim(ps->torsoAnim)
		|| PM_SaberInKata(ps->saberMove) || PM_InKataAnim(ps->torsoAnim) || ps->saberLockTime >= level.time
		|| ps->weaponTime > 0 || ps->forceHandExtend != HANDEXTEND_NONE //(SP: a busy hand is weaponTime too)
		|| !InFront(thrower->r.currentOrigin, self->r.currentOrigin, ps->viewangles, 0.3f))
	{
		return qfalse;
	}
	if (power != FP_REPULSE && (Manual_Forceblocking(self) || self->flags & FL_NOTARGET || self->client->noclip))
	{
		return qtrue;
	}
	if (ps->weapon != WP_SABER && ps->weapon != WP_MELEE || WP_StrongPusher(thrower, qtrue) && Q_irand(0, 2) > 0)
	{
		return qfalse;
	}
	return ps->powerups[PW_FORCE_PUSH] > level.time || self->flags & FL_NOTARGET || self->client->noclip
		|| Q_irand(0, Q_max(0, ps->fd.forcePowerLevel[own] - thrower->client->ps.fd.forcePowerLevel[own]) * 2 + 1) > 0 ? qtrue : qfalse;
}

// SP (wp_saber.cpp WP_ForceThrowable): whom no push, pull or repulse moves: the big ones, whoever sits at a gun or inside a machine,
// and a friend while one fights somebody else
static qboolean WP_ThrowCannotMove(const gentity_t* self, const gentity_t* target, const forcePowers_t power)
{
	if (target->client->pullAttackTime > level.time)
	{
		return qtrue; // in a pull attack: he pulls, or he flies
	}
	if (target->NPC && PM_TooHeavyToPull(target->client->NPC_class) && (target->client->NPC_class != CLASS_MARK1 || power == FP_PULL
		|| self->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3))
	{
		return qtrue;
	}
	return target->s.eFlags & EF_NODRAW || target->client->ps.weapon == WP_EMPLACED_GUN
		|| self->enemy && self->enemy != target && OnSameTeam(self, target) ? qtrue : qfalse;
}

// SP (PM_CheckPullAttack, WP_ForceThrowable): what only the server knows of the one a pull attack may bring to the blade. A player
// is no such victim (SP has none), he is pulled the ordinary way
qboolean WP_MayPullAttack(const gentity_t* self, const gentity_t* target)
{
	return target->client && target->health > 0 && (!target->NPC || target->client->ps.saberLockTime <= level.time
		&& !WP_ThrowCannotMove(self, target, FP_PULL) && !WP_NPCNoForce(target, FP_PULL) && !WP_IsScriptInvisible(target)
		&& !BG_HasYsalamiri(level.gametype, &target->client->ps)) ? qtrue : qfalse;
}

// SP (ForceThrow, G_TryingPullAttack): will this pull become the pull attack in his next move, because he held the attack already?
// (client->buttons: his command before this one. With both keys in one command the pull itself comes first, as in SP)
static qboolean WP_PullAttackAhead(const gentity_t* self)
{
	if (!bg_spForce || self->s.number >= MAX_CLIENTS || !(self->client->buttons & BUTTON_ATTACK)
		|| self->client->ps.weapon != WP_SABER || self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN)
	{
		return qfalse;
	}

	const int target = PM_PullAttackTarget(&self->client->ps);

	return target >= MAX_CLIENTS && target != ENTITYNUM_NONE ? qtrue : qfalse;
}

// SP (PM_CheckPullAttack): a player's pull attack begins, clip is its animation. An NPC flies to the blade until it ends
// (g_active.c G_PullAttack); one without the clip for that stays where he is
void WP_StartPullAttack(gentity_t* self, gentity_t* victim, const int clip)
{
	const int length = BG_AnimLength(self->localAnimIndex, clip);
	vec3_t facing = { 0 };

	if (!victim->NPC || victim->client->NPC_class == CLASS_VEHICLE)
	{
		return;
	}
	facing[YAW] = victim->client->ps.viewangles[YAW];
	NPC_SetAnim(victim, SETANIM_BOTH, InFront(self->client->ps.origin, victim->r.currentOrigin, facing, 0.0f) ? BOTH_PULLED_INAIR_F
		: BOTH_PULLED_INAIR_B, SETANIM_FLAG_OVERRIDE);
	victim->client->ps.legsTimer = victim->client->ps.torsoTimer = length;
	self->client->pullAttackTime = victim->client->pullAttackTime = level.time + length;
	self->client->pullAttackEntNum = victim->s.number;
	victim->client->pullAttackEntNum = self->s.number;
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
}

// Absorb takes a repulse like a push in SP, MP's function (WP_AbsorbConversion) knows only the push
static forcePowers_t WP_ThrowAbsorbedAs(const forcePowers_t power)
{
	return power == FP_REPULSE ? FP_PUSH : power;
}

// SP: Kyle, as the boss at the end of kor2, now and then pulls your saber out of your hand
static qboolean WP_KyleWantsSaber(gentity_t* self, const forcePowers_t power)
{
	return power == FP_PULL && self->client->NPC_class == CLASS_KYLE && self->spawnflags & 1 && TIMER_Done(self, "kyleTakesSaber")
		? qtrue : qfalse;
}

static forceThrowReaction_t WP_ForceThrowReaction(gentity_t* target, gentity_t* self, const forcePowers_t power)
{
	const qboolean player = target->s.number < MAX_CLIENTS ? qtrue : qfalse;
	const int level_used = self->client->ps.fd.forcePowerLevel[power];
	playerState_t* ps = &target->client->ps;

	if (player ? !bg_spForce : !target->NPC)
	{
		return THROW_DEFAULT;
	}

	//nobody braces against a throw that a script orders, nor against Kyle when he is after a saber, a guard or a
	//worn-out Jedi master
	const qboolean no_resist = self->client->forcePowersForced & 1 << power || WP_KyleWantsSaber(self, power)
		|| self->client->NPC_class == CLASS_GUARD || jedi_jedi_master_low(self) ? qtrue : qfalse;
	const qboolean faces = InFront(self->r.currentOrigin, target->r.currentOrigin, ps->viewangles, 0.3f);

	//who faces the thrower and has Absorb on braces against it, with Absorb 3 he doesn't even do that. The same for a droid too heavy
	//to be thrown
	if (faces && !no_resist)
	{
		const int absorb = ps->fd.forcePowerLevel[FP_ABSORB];

		if (WP_AbsorbConversion(target, absorb, WP_ThrowAbsorbedAs(power), level_used, forcePowerNeeded[level_used][power]) != -1
			|| !player && (target->client->NPC_class == CLASS_ASSASSIN_DROID || target->client->NPC_class == CLASS_DROIDEKA))
		{
			return absorb > FORCE_LEVEL_2 ? THROW_IGNORE : THROW_RESIST;
		}
	}

	if (player)
	{
		if (!no_resist && WP_PlayerResistsThrowSP(target, self, power)
			&& (power == FP_REPULSE || ps->saberFatigueChainCount < MISHAPLEVEL_HEAVY))
		{
			return THROW_RESIST;
		}
	}
	else if (target->NPC->jumpState == JS_JUMPING)
	{
		//don't interrupt a scripted jump
		target->forcePushTime = level.time + 600;
		return THROW_IGNORE;
	}
	else if (jedi_waiting_ambush(target) || power != FP_REPULSE && PM_SaberInBrokenParry(ps->saberMove)
		|| target->client->NPC_class == CLASS_GUARD || jedi_jedi_master_low(target))
	{
		return THROW_DOWN_HARD;
	}

	//Jedi don't get pushed, they resist as long as they aren't already attacking and are on the ground. Against
	//a player's throw they have two tries
	if ((self->s.number < MAX_CLIENTS && Q_irand(0, 2) || Q_irand(0, 2))
		&& target->health > 0
		&& ps->weapon == WP_SABER
		&& ps->fd.forceRageRecoveryTime < level.time
		&& (!WP_StrongPusher(self, qfalse) || !Q_irand(0, 2)) //only 30% chance of resisting a Desann push
		&& ps->groundEntityNum != ENTITYNUM_NONE
		&& faces
		&& (ps->powerups[PW_FORCE_PUSH] > level.time || !player && ps->weaponTime <= 0))
	{
		if (ps->saberLockTime > level.time)
		{
			//they're in a lock
			if (ps->saberLockEnemy != self->s.number || power == FP_PULL || level_used < FORCE_LEVEL_3
				|| ps->fd.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2)
			{
				//not in a lock with me, or my push is too weak
				return THROW_IGNORE;
			}
			self->painDebounceTime = 0;
			self->client->ps.weaponTime = 500;
		}

		const int resist_chance = Q_irand(0, !player && g_npcspskill.integer == 1 ? 3 : 2);

		if (no_resist || power != FP_PULL && level_used > FORCE_LEVEL_2 && !resist_chance && ps->fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3)
		{
			//a level 3 push can even knock down a jedi
			return PM_InKnockDown(ps) ? THROW_IGNORE : THROW_DOWN;
		}
		return THROW_RESIST;
	}

	//okay, everyone else
	return THROW_SHOVE;
}

// (2026-12-16) SP's G_KnockOffVehicle: a push or pull throws a rider off any vehicle, out the side the push goes to -
// pushed from the front he goes out the back, pulled from the front out the front, from the side to the other side
static void G_KnockOffVehicle(gentity_t* rider, const gentity_t* self, const qboolean pull)
{
	vec3_t rider_angles = { 0 }, f_dir = { 0 }, r_dir = { 0 }, dir_to_me = { 0 };

	if (!rider || !rider->client)
	{
		return;
	}
	Vehicle_t* p_veh = G_IsRidingVehicle(rider);
	if (!p_veh || !p_veh->m_pVehicleInfo)
	{
		return;
	}

	VectorCopy(rider->r.currentAngles, rider_angles);
	rider_angles[PITCH] = 0;
	AngleVectors(rider_angles, f_dir, r_dir, NULL);
	VectorSubtract(self->r.currentOrigin, rider->r.currentOrigin, dir_to_me);
	dir_to_me[2] = 0;
	VectorNormalize(dir_to_me);
	const float f_dot = DotProduct(f_dir, dir_to_me);
	if (f_dot >= 0.5f)
	{
		//I'm in front of them: pull them forward, push them back
		p_veh->m_EjectDir = pull ? VEH_EJECT_FRONT : VEH_EJECT_REAR;
	}
	else if (f_dot <= -0.5f)
	{
		//I'm behind them: pull them back, push them forward
		p_veh->m_EjectDir = pull ? VEH_EJECT_REAR : VEH_EJECT_FRONT;
	}
	else if (DotProduct(r_dir, dir_to_me) >= 0.0f)
	{
		//to the right of them: pull them right, push them left
		p_veh->m_EjectDir = pull ? VEH_EJECT_RIGHT : VEH_EJECT_LEFT;
	}
	else
	{
		//to the left of them: pull them left, push them right
		p_veh->m_EjectDir = pull ? VEH_EJECT_LEFT : VEH_EJECT_RIGHT;
	}
	//now forcibly eject them
	p_veh->m_pVehicleInfo->Eject(p_veh, (bgEntity_t*)rider, qtrue);
}

// SP's WP_DropWeapon for an NPC whose gun a force pull yanks away (wp_saber.cpp, 2026-11-19): it flies towards the
// puller, he's left with nothing (a thermal thrower with his fists); MP's TossClientWeapon is a player's (his ammo pool)
static void WP_NPCDropWeapon(gentity_t* dropper, const vec3_t pull_vec)
{
	const int old_weap = dropper->client->ps.weapon;
	const int replace_weap = old_weap == WP_THERMAL ? WP_MELEE : WP_NONE;
	vec3_t org = { 0 }, vel = { 0 };

	if (level.gametype == GT_SIEGE || old_weap <= WP_NONE || old_weap >= WP_NUM_WEAPONS)
	{
		return;
	}
	gitem_t* item = BG_FindItemForWeapon(old_weap);
	if (!item)
	{
		return;
	}

	VectorCopy(dropper->client->ps.origin, org);
	org[2] += 24.0f;
	VectorScale(pull_vec, 3.0f, vel); // (SP: the pull vector, not normalized, times 3)
	if (VectorLength(vel) > 1200.0f)
	{
		VectorNormalize(vel);
		VectorScale(vel, 1200.0f, vel);
	}
	if (vel[2] < 150.0f)
	{
		vel[2] = 150.0f; // not dropped down on you
	}

	gentity_t* weapon = LaunchItem(item, org, vel);
	if (weapon)
	{
		weapon->s.generic1 = dropper->s.number; // he can't grab it straight back
		weapon->s.powerups = level.time + 1500;
		weapon->forcePushTime = level.time + 600;
	}

	BG_TakeWeapon(dropper->client->ps.stats, old_weap);
	if (replace_weap != WP_NONE)
	{
		BG_GiveWeapon(dropper->client->ps.stats, replace_weap);
	}
	ChangeWeapon(dropper, replace_weap);
	dropper->client->ps.weapon = replace_weap;
	dropper->s.weapon = replace_weap;
	if (dropper->NPC)
	{
		dropper->NPC->last_ucmd.weapon = replace_weap;
	}
}

// SP: the repulse in the air does a repulse's harm, everything else a push's, a pull none (MP's other game types: fists as a repulse)
static void WP_ThrowDamage(gentity_t* self, gentity_t* target, vec3_t spot, const qboolean pull, const int damage_level)
{
	if (WP_ThrowRepulses(self, pull) || !bg_spForce && self->client->ps.weapon == WP_MELEE)
	{
		RepulseDamage(self, target, spot, damage_level);
	}
	else if (!pull)
	{
		PushDamage(self, target, spot, damage_level);
	}
}

// SP (wp_saber.cpp ForceThrow): the boss Kyle takes his saber, then both stand there for a moment
static qboolean WP_KyleTakesSaber(gentity_t* self, gentity_t* target, const vec3_t pull_dir)
{
	playerState_t* ps = &target->client->ps;
	vec3_t throw_vec = { 0 };

	if (!WP_KyleWantsSaber(self, FP_PULL) || self->client->ps.fd.forcePowerLevel[FP_PULL] < FORCE_LEVEL_3 || ps->weapon != WP_SABER
		|| ps->saberInFlight || !ps->saberEntityNum || PM_InOnGroundAnim(ps->legsAnim))
	{
		return qfalse;
	}
	VectorScale(pull_dir, 10.0f, throw_vec);
	if (!WP_saberKnockOutOfHand(&g_entities[ps->saberEntityNum], target, throw_vec))
	{
		return qfalse;
	}
	NPC_SetAnim(target, SETANIM_BOTH, BOTH_LOSE_SABER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	ps->torsoTimer += 500;
	ps->pm_time = ps->weaponTime = ps->torsoTimer;
	ps->pm_flags |= PMF_TIME_KNOCKBACK;
	ps->saberMove = LS_NONE;
	VectorClear(ps->velocity);

	self->client->ps.pm_time = self->client->ps.weaponTime = 2000;
	self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	self->painDebounceTime = level.time + 2000;
	VectorClear(self->client->ps.velocity);
	TIMER_Set(self, "kyleTakesSaber", Q_irand(60000, 180000)); //don't do this again for a while
	G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT3), Q_irand(8000, 12000));
	return qtrue;
}

// SP: his gun flies out of his hand along vec, three times as fast; not that of those who never let go of it
static void WP_LosesGun(gentity_t* target, const vec3_t vec)
{
	vec3_t vel = { 0 };

	if (target->NPC && target->NPC->scriptFlags & SCF_DONT_FLEE)
	{
		return; //can't run after it, so doesn't drop it
	}
	switch (target->client->ps.weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_MELEE:
	case WP_CONCUSSION:
		return;
	default:
		break;
	}
	if (target->s.number < MAX_CLIENTS)
	{
		VectorScale(vec, 3.0f, vel);
		vel[2] = Q_max(vel[2], 150.0f); //not dropped down on you
		const float speed = VectorNormalize(vel);
		TossClientWeapon(target, vel, Q_min(speed, 1200.0f));
		return;
	}
	switch (target->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_ROCKETTROOPER:
	case CLASS_VEHICLE:
	case CLASS_BOBAFETT:
	case CLASS_MANDALORIAN:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
	case CLASS_TUSKEN:
	case CLASS_HAZARD_TROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
		return;
	default:
		WP_NPCDropWeapon(target, vec);
		break;
	}
}

// SP: a Pull 2 yanks the gun away from whoever faces me
static void WP_PullTakesGun(const gentity_t* self, gentity_t* target, const vec3_t pull_vec)
{
	if (target->client->ps.weapon != WP_THERMAL
		&& InFront(self->client->ps.origin, target->client->ps.origin, target->client->ps.viewangles, 0.0f))
	{
		WP_LosesGun(target, pull_vec);
	}
}

// SP: whom he grips or grasps at level 3 drops his gun, it falls before his feet. A droid's gun is a part of him
static void WP_HeldDropsGun(const gentity_t* self, gentity_t* held, const forcePowers_t power)
{
	vec3_t angles = { 0 }, vec = { 0 };

	if (!held->client || held->health < 1 || self->client->ps.fd.forcePowerLevel[power] < FORCE_LEVEL_3
		|| (power == FP_GRIP ? G_ForceCrushing(held) && held->client->NPC_class != CLASS_BATTLEDROID : WP_GraspDroid(self, held)))
	{
		return;
	}
	VectorSet(angles, 0, held->client->ps.viewangles[YAW], 0);
	AngleVectors(angles, vec, NULL, NULL);
	VectorSet(vec, vec[0] * 50, vec[1] * 50, 70);
	WP_LosesGun(held, vec);
}

/*
SP's shove (wp_saber.cpp ForceThrow): G_Throw takes him off the ground and locks his moves for a moment, the harder the better the power is
and with free hands, a repulse the longer it was charged. Flying into something then hurts (g_active.c G_NPCPmoveImpacts). One who carries
a key goes down where he stands
*/
static void WP_ForceThrowShove(gentity_t* self, gentity_t* target, const forcePowers_t power, const float strength)
{
	const qboolean pull = power == FP_PULL ? qtrue : qfalse;
	const int level_used = self->client->ps.fd.forcePowerLevel[power];
	const qboolean unarmed = WP_BareHands(self) && (self->client->ps.weapon != WP_SABER || !PM_InKnockDown(&self->client->ps))
		? qtrue : qfalse;
	float knockback = 0.0f;
	vec3_t push_dir = { 0 };

	if (target->NPC && (target->message || target->flags & FL_NO_KNOCKBACK))
	{
		WP_ForceKnockdown(target, self, pull, qfalse, qfalse);
		return;
	}

	if (pull)
	{
		VectorSubtract(self->client->ps.origin, target->client->ps.origin, push_dir);
		if (WP_KyleTakesSaber(self, target, push_dir))
		{
			return;
		}
		if (level_used > FORCE_LEVEL_1)
		{
			WP_PullTakesGun(self, target, push_dir);
		}
		knockback = VectorNormalize(push_dir);
		if (knockback > 300.0f)
		{
			knockback = 300.0f;
		}
		if (level_used < FORCE_LEVEL_3)
		{
			knockback /= 3.0f;
		}
	}
	else
	{
		VectorSubtract(target->client->ps.origin, self->client->ps.origin, push_dir);
		knockback = 200.0f - VectorNormalize(push_dir);
		if (power != FP_REPULSE)
		{
			G_Sound(target, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		}
		if (knockback < 100.0f)
		{
			knockback = 100.0f;
		}
		if (power == FP_REPULSE)
		{
			//weak at level 1, three times as hard at level 3
			if (level_used < FORCE_LEVEL_2)
			{
				knockback /= 3.0f;
			}
			else if (level_used > FORCE_LEVEL_2)
			{
				knockback *= 3.0f;
			}
		}
		else if (level_used < FORCE_LEVEL_2)
		{
			knockback /= unarmed ? 2.0f : 3.0f;
		}
		else if (level_used == FORCE_LEVEL_2)
		{
			knockback = unarmed ? 125.0f : 100.0f;
		}
		else
		{
			knockback = unarmed ? 225.0f : 175.0f; // superpush
		}
	}

	// his absorb takes some of it
	int mod_power_level = WP_AbsorbConversion(target, target->client->ps.fd.forcePowerLevel[FP_ABSORB],
		WP_ThrowAbsorbedAs(power), level_used, forcePowerNeeded[level_used][power]);
	if (target->client->NPC_class == CLASS_ASSASSIN_DROID || target->client->NPC_class == CLASS_HAZARD_TROOPER
		|| target->client->NPC_class == CLASS_DROIDEKA)
	{
		mod_power_level = 0; // divides throw by 10
	}
	if (mod_power_level != -1)
	{
		if (!mod_power_level)
		{
			knockback /= 10.0f;
		}
		else if (mod_power_level == 1)
		{
			knockback /= 6.0f;
		}
		else
		{
			knockback /= 2.0f;
		}
	}
	knockback *= strength;

	// actually push / pull him
	G_Throw(target, push_dir, knockback);
	target->forcePuller = self->s.number; // (he doesn't hurt me when pulled into me)
	if (target->client->ps.groundEntityNum != ENTITYNUM_NONE && target->client->ps.velocity[2] < knockback)
	{
		// on the ground: shoved up some
		target->client->ps.velocity[2] = knockback;
	}

	if (target->health > 0)
	{
		// the hard knockdown only for a hard push: over 100, over 150 against a player or by a level 1 push against somebody without it
		const float hard_at = target->s.number < MAX_CLIENTS
			|| level_used < FORCE_LEVEL_2 && target->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_1 ? 150.0f : 100.0f;

		WP_ForceKnockdown(target, self, pull, !pull && knockback > hard_at ? qtrue : qfalse, qfalse);
	}
	target->forcePushTime = level.time + 600; // let the push effect last for 600 ms
	if (bg_spMoves && target->s.number < MAX_CLIENTS)
	{// a player can't do anything so long either, or until he lands (this way his client knows it as well)
		target->client->ps.pm_time = 600;
		target->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
}

// he lets go of me
static void WP_StopsHoldingMe(gentity_t* holder, const gentity_t* me)
{
	const playerState_t* ps = &holder->client->ps;

	if (ps->fd.forcePowersActive & 1 << FP_GRIP && ps->fd.forceGripentity_num == me->s.number)
	{
		WP_ForcePowerStop(holder, FP_GRIP);
		me->client->ps.fd.forceGripBeingGripped = 0;
		holder->client->ps.fd.forceGripUseTime = level.time + 1000;
	}
	if (ps->fd.forcePowersActive & 1 << FP_GRASP && holder->client->graspEntityNum == me->s.number + 1)
	{
		WP_ForcePowerStop(holder, FP_GRASP);
	}
	if (holder->NPC && holder->enemy == me && ps->fd.forcePowersActive & 1 << FP_DRAIN)
	{
		WP_ForcePowerStop(holder, FP_DRAIN);
	}
}

/*
The SP way of a push, a pull or a repulse (with the strength of its charge, else 1) with one of those it meets: every NPC, and where SP's
Force counts (bg_spForce) every player too. More than THROW_RESIST: he was thrown down, the harm is the caller's
*/
static forceThrowReaction_t WP_ForceThrowSP(gentity_t* self, gentity_t* target, const forcePowers_t power, const float strength)
{
	const qboolean pull = power == FP_PULL ? qtrue : qfalse;

	if ((target->NPC || bg_spForce) && WP_ThrowCannotMove(self, target, power))
	{
		return THROW_IGNORE;
	}
	if (target->NPC)
	{
		if (self->s.number < MAX_CLIENTS)
		{
			//an NPC who holds or drains a player stops that, whatever he does about the push
			WP_StopsHoldingMe(target, self);
		}
		if (Rosh_BeingHealed(target))
		{
			return THROW_IGNORE;
		}
		if (target->client->NPC_class == CLASS_HAZARD_TROOPER && target->health > 0)
		{
			//living hazard troopers resist push/pull
			WP_ForceThrowHazardTrooper(self, target, pull);
			return THROW_IGNORE;
		}
	}

	const forceThrowReaction_t reaction = WP_ForceThrowReaction(target, self, power);
	if (reaction == THROW_DEFAULT || reaction == THROW_IGNORE)
	{
		return reaction;
	}
	if (reaction == THROW_RESIST)
	{
		WP_ResistForcePush(target, self, qfalse);
		target->client->ps.saberMove = target->client->ps.saberBounceMove = LS_READY;
		//don't finish whatever saber anim you may have been in
		target->client->ps.saberBlocked = BLOCKED_NONE;
		return reaction;
	}

	//he goes down, and if that kills him it's my kill
	WP_StopsHoldingMe(target, self);
	target->client->ps.otherKiller = self->s.number;
	target->client->ps.otherKillerTime = level.time + 5000;
	target->client->ps.otherKillerDebounceTime = level.time + 100;
	target->client->otherKillerMOD = MOD_UNKNOWN;
	target->client->otherKillerVehWeapon = 0;
	target->client->otherKillerWeaponType = WP_NONE;
	target->client->pushEffectTime = level.time + 600;

	if (reaction == THROW_SHOVE)
	{
		G_KnockOffVehicle(target, self, pull);
		WP_ForceThrowShove(self, target, power, strength);
	}
	else
	{
		WP_ForceKnockdown(target, self, pull, reaction == THROW_DOWN_HARD ? qtrue : qfalse, reaction == THROW_DOWN ? qtrue : qfalse);
	}
	return reaction;
}

extern void G_LimbForceMP(const gentity_t* self, gentity_t* limb, qboolean pull); // g_combat.c (g_limbPhysics)
// As SP: a func_static that is used by a force push / pull and has an NPC_targetname is for that one alone - the
// steps of kor1 and the pillar of kor2 are named for "player", so that a cultist's push does not work them. SP's
// player is the one "player"; in a Mission that name is the lead's, and every player may.
static qboolean ForceThrow_StaticIsForMe(const gentity_t* stat, const gentity_t* self)
{
	if (!stat->NPC_targetname || !stat->NPC_targetname[0])
	{
		return qtrue;
	}
	if (self->s.number < MAX_CLIENTS && !Q_stricmp(stat->NPC_targetname, "player"))
	{
		return qtrue;
	}
	return self->targetname && !Q_stricmp(stat->NPC_targetname, self->targetname) ? qtrue : qfalse;
}

// SP's ForceThrow (wp_saber.cpp WP_ForceThrowable) also tosses the physics objects (a misc_model_breakable with
// "gravity", taspir2's crates: think G_RunObject) and breaks glass. MP's filters let neither through (2026-12-07, Missions)
static qboolean ForceThrow_SPObject(const gentity_t* ent, const gentity_t* self)
{
	return ent->think == G_RunObject || G_ThingPushable(ent, self) || ent->r.svFlags & SVF_GLASS_BRUSH ? qtrue : qfalse;
}

// SP: nobody pushes or pulls what is his own, his shots or his thrown saber. Only his thermal detonators
static qboolean ForceThrow_OwnShot(const gentity_t* ent, const gentity_t* pusher)
{
	return (bg_spForce || pusher->s.number >= MAX_CLIENTS) && ent->r.ownerNum == pusher->s.number && ent->s.weapon != WP_THERMAL ? qtrue : qfalse;
}

// (2026-12-16) SP's push / pull check: an NPC immune to the Force stands his ground - a saber user resists as a Jedi
// does, anyone else braces against it; not a guard, nor a Jedi master low on force (SP jedi_jedi_master_low)
static void WP_NoForcePushResist(gentity_t* self, gentity_t* ent)
{
	if (!WP_NPCNoForce(ent, FP_PUSH) || !ent->client || ent->health <= 0 || ent->client->ps.eFlags & EF_DEAD
		|| ent->client->ps.pm_type == PM_DEAD || PM_DeathCinAnim(ent->client->ps.legsAnim))
	{
		return;
	}
	if (ent->client->NPC_class == CLASS_GUARD || jedi_jedi_master_low(ent))
	{
		return;
	}
	if (ent->s.weapon == WP_SABER)
	{
		WP_ResistForcePush(ent, self, qtrue);
	}
	else
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_AFLAG_PACE);
	}
	ent->client->ps.powerups[PW_MEDITATE] = level.time + ent->client->ps.torsoTimer + 5000;
}

// SP (WP_ForceThrowable): whoever holds him he reaches with a push without looking at him
static qboolean ForceThrow_HoldsMe(const gentity_t* ent, const gentity_t* self)
{
	return ent->client && (ent->client->ps.fd.forcePowersActive & 1 << FP_GRIP && ent->client->ps.fd.forceGripentity_num == self->s.number
		|| ent->client->graspEntityNum == self->s.number + 1) ? qtrue : qfalse;
}

/*
SP's cone and reach of push and pull (wp_saber.c, bg_spForce): at push level 2 and pull level 3 whoever stands within 37 degrees of
the line of sight, at push level 3 within 53, else only what he looks right at. Missiles are easier to catch, and so is an enemy
who has him in the grip. For crates and other objects it counts in every game type
*/
static qboolean ForceThrow_ReachesSP(const gentity_t* self, const gentity_t* ent, const qboolean pull, const float cone,
	const float dot, const float dist, const float radius, const qboolean lookedAt)
{
	const qboolean missile = ent->s.eType == ET_MISSILE ? qtrue : qfalse;
	const qboolean holdsMe = !pull && ForceThrow_HoldsMe(ent, self) ? qtrue : qfalse;

	if (cone < 1.0f)
	{
		return dot >= (missile || holdsMe ? cone - 0.3f : cone) && dist < radius ? qtrue : qfalse;
	}
	if (missile)
	{
		return dot >= 0.75f && dist < 192.0f ? qtrue : qfalse;
	}
	return (lookedAt || holdsMe) && dist < radius ? qtrue : qfalse;
}

/*
Is the way to the middle of what he pushes or pulls free? As in SP (MASK_FORCE_PUSH) his eyes look for it and only the map, doors and the like
stand in the way: a crate or somebody in front does not, so a row of crates flies as a whole. That goes for crates and other objects in every
game type, for people where SP's Force counts (bg_spForce). Else they give each other cover
*/
static qboolean ForceThrow_WayIsFree(trace_t* tr, const gentity_t* self, const gentity_t* ent, const vec3_t middle)
{
	const qboolean as_sp = bg_spForce || ForceThrow_SPObject(ent, self) ? qtrue : qfalse;
	vec3_t eye = { 0 };

	if (!as_sp)
	{
		trap->Trace(tr, self->client->ps.origin, vec3_origin, vec3_origin, middle, self->s.number, MASK_SHOT, qfalse, 0, 0);
		if (tr->fraction >= 1.0f || tr->entityNum == ent->s.number)
		{
			return qtrue;
		}
		//try from eyes too before you give up
	}
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	trap->Trace(tr, eye, vec3_origin, vec3_origin, middle, self->s.number, as_sp ? MASK_OPAQUE | CONTENTS_SOLID : MASK_SHOT,
		qfalse, 0, 0);
	return tr->fraction >= 1.0f || tr->entityNum == ent->s.number ? qtrue : qfalse;
}

/*
As in SP: a physics object or a crate is tossed away from him or drawn to him by its mass, harder the nearer it is; at power level 3 at the
enemy in front of him. strength: how far a Force Repulse was charged, 1 for a push or a pull
*/
static void ForceThrow_TossObject(gentity_t* self, gentity_t* object, const qboolean pull, const int power_level, const float strength)
{
	const gentity_t* enemy = self->enemy && self->enemy->inuse && self->enemy->health > 0 ? self->enemy : NULL;
	vec3_t objectDir, objectKvel;
	vec3_t selfAngles = { 0 }, enemyAngles = { 0 };
	float objectKnockback = pull ? 0 : 200;
	float objectMass = object->physicsBounce ? object->physicsBounce : 200;
	qboolean atEnemy = qfalse;

	selfAngles[YAW] = self->client->ps.viewangles[YAW];
	if (enemy)
	{
		if (enemy->client)
		{
			enemyAngles[YAW] = enemy->client->ps.viewangles[YAW];
		}
		else
		{
			VectorCopy(enemy->r.currentAngles, enemyAngles);
		}
		atEnemy = power_level > FORCE_LEVEL_2
			&& InFront(object->r.currentOrigin, self->r.currentOrigin, selfAngles, 0.25f)
			&& InFront((float*)enemy->r.currentOrigin, self->r.currentOrigin, selfAngles, 0.75f)
			&& (self->NPC && Q_irand(0, RANK_CAPTAIN) < self->NPC->rank || self->s.number < MAX_CLIENTS)
			? qtrue : qfalse;
	}
	if (pull)
	{
		if (atEnemy && !InFront(object->r.currentOrigin, (float*)enemy->r.currentOrigin, enemyAngles, -0.25f))
		{
			//the object is behind him: pull it into him
			VectorSubtract(enemy->r.currentOrigin, object->r.currentOrigin, objectDir);
		}
		else
		{
			VectorSubtract(self->r.currentOrigin, object->r.currentOrigin, objectDir);
		}
		objectKnockback += VectorNormalize(objectDir);
		if (objectKnockback > 200)
		{
			objectKnockback = 200;
		}
	}
	else
	{
		if (atEnemy && InFront(object->r.currentOrigin, (float*)enemy->r.currentOrigin, enemyAngles, 0.25f))
		{
			//the object is in front of him: push it at him
			VectorSubtract(enemy->r.currentOrigin, object->r.currentOrigin, objectDir);
		}
		else
		{
			VectorSubtract(object->r.currentOrigin, self->r.currentOrigin, objectDir);
		}
		objectKnockback -= VectorNormalize(objectDir);
		if (objectKnockback < 100)
		{
			objectKnockback = 100;
		}
	}
	objectKnockback *= strength;
	VectorCopy(object->r.currentOrigin, object->s.pos.trBase);
	object->s.pos.trTime = level.time; // move a bit on the very first frame
	if (object->s.pos.trType != TR_INTERPOLATE)
	{
		object->s.pos.trType = TR_GRAVITY;
	}
	if (objectMass < 50)
	{
		objectMass = 50;
	}
	if (g_gravity.value > 0)
	{
		VectorScale(objectDir, g_knockback.value * objectKnockback / objectMass * 0.8f, objectKvel);
		objectKvel[2] = objectDir[2] * g_knockback.value * objectKnockback / objectMass * 1.5f;
	}
	else
	{
		VectorScale(objectDir, g_knockback.value * objectKnockback / objectMass, objectKvel);
	}
	VectorAdd(object->s.pos.trDelta, objectKvel, object->s.pos.trDelta);
	if (g_gravity.value > 0 && object->s.pos.trDelta[2] < objectKnockback)
	{
		object->s.pos.trDelta[2] = objectKnockback;
	}
	object->forcePushTime = level.time + 600; // let the push effect last for 600 ms
	object->forcePuller = self->s.number;
	AddSightEvent(self, object->r.currentOrigin, 128, AEL_SUSPICIOUS, 0);
}

void ForceThrow(gentity_t* self, qboolean pull)
{
	//shove things in front of you away
	float dist = 0.0f;
	gentity_t* ent = NULL;
	static int entity_list[MAX_GENTITIES];
	static gentity_t* push_target[MAX_GENTITIES];
	int num_listed_entities = 0;
	static vec3_t mins, maxs;
	static vec3_t v;
	int i = 0, e = 0;
	int ent_count = 0;
	int radius = 1024; //since it's view-based now. //350;
	int power_level = 0;
	int vision_arc = 0;
	int push_power = 0;
	static vec3_t center, ent_org, size;
	static vec3_t forward, right, dir;
	static vec3_t fwdangles = { 0 };
	float dot1 = 0.0f;
	float cone = 0.0f;
	static trace_t tr;
	static vec3_t thispush_org;
	static vec3_t tfrom, tto, fwd;
	int power_use = 0;
	qboolean i_grip = qfalse;
	int damage_level = FORCE_LEVEL_0;

	vision_arc = 0;

	// SP: only the pause below keeps him from the next throw, it starts over the gesture of the last
	const int hand = self->client->ps.forceHandExtend;
	const qboolean again = bg_spForce && (hand == HANDEXTEND_FORCEPUSH || hand == HANDEXTEND_FORCEPULL) ? qtrue : qfalse;

	if (!WP_HandFree(self) && !again && (hand != HANDEXTEND_KNOCKDOWN || !G_InGetUpAnim(&self->client->ps))
		&& !(self->client->ps.fd.forcePowersActive & 1 << FP_GRIP))
	{
		return;
	}

	if (PM_InLedgeMove(self->client->ps.legsAnim))
	{
		return;
	}

	if (self->health <= 0 || self->client->pullAttackTime > level.time) // (SP: not in a pull attack either)
	{
		return;
	}

	if (bg_spForce && (self->client->ps.fd.forcePowerDebounce[FP_PUSH] > level.time
		|| self->client->ps.fd.forcePowerDebounce[FP_PULL] > level.time))
	{
		return; // (set below)
	}

	if (PM_SaberInKata(self->client->ps.saberMove))
	{
		return;
	}

	if (PM_SaberInnonblockableAttack(self->client->ps.torsoAnim))
	{
		return;
	}

	if (PM_InGetUp(&self->client->ps)
		|| PM_InForceGetUp(&self->client->ps)
		|| PM_InKnockDown(&self->client->ps)
		|| PM_KnockDownAnim(self->client->ps.legsAnim)
		|| PM_KnockDownAnim(self->client->ps.torsoAnim)
		|| PM_StaggerAnim(self->client->ps.torsoAnim))
	{
		return;
	}

	if (self->client->ps.saberLockTime > level.time)
	{
		if (pull || self->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3)
		{
			//this can be a way to break out
			return;
		}
		//else, I'm breaking my half of the saberlock
		self->client->ps.saberLockTime = 0;
		self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
	}

	if (pull)
	{
		power_use = FP_PULL;
		cone = forcePullCone[self->client->ps.fd.forcePowerLevel[FP_PULL]];
	}
	else
	{
		power_use = FP_PUSH;
		cone = forcePushCone[self->client->ps.fd.forcePowerLevel[FP_PUSH]];
	}

	// SP's reach (wp_saber.c): 384, 448 and 512 units, a little more for Starkiller's blast in the air. For crates and other objects it
	// counts in every game type
	const float radius_sp = forcePushPullRadius[Com_Clampi(0, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[power_use])]
		+ (WP_ThrowRepulses(self, pull) ? 64.0f : 0.0f);

	if (bg_spForce)
	{
		radius = (int)radius_sp;
	}

	if (!WP_ForcePowerUsable(self, power_use))
	{
		return;
	}

	if (self->r.svFlags & SVF_BOT && self->client->ps.weapon == WP_SABER) //npc force use limit
	{
		if (self->client->ps.fd.blockPoints < 75 || self->client->ps.fd.forcePower < 75)
		{
			return;
		}
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
	{
		WP_ForcePowerStop(self, FP_GRIP);
		i_grip = qtrue;
	}

	damage_level = self->client->ps.groundEntityNum != ENTITYNUM_NONE || !WP_BareHands(self) ? FORCE_LEVEL_1
		: self->client->ps.fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_3 ? FORCE_LEVEL_2 : FORCE_LEVEL_3;

	if (self->client->ps.legsAnim == BOTH_KNOCKDOWN3
		|| self->client->ps.torsoAnim == BOTH_FORCE_GETUP_F1 && self->client->ps.torsoTimer > 400
		|| self->client->ps.torsoAnim == BOTH_FORCE_GETUP_F2 && self->client->ps.torsoTimer > 900
		|| self->client->ps.torsoAnim == BOTH_GETUP3 && self->client->ps.torsoTimer > 500
		|| self->client->ps.torsoAnim == BOTH_GETUP4 && self->client->ps.torsoTimer > 300
		|| self->client->ps.torsoAnim == BOTH_GETUP5 && self->client->ps.torsoTimer > 500)
	{
		//we're face-down, so we'd only be force-push/pulling the floor
		return;
	}

	const int force_before = self->client->ps.fd.forcePower;
	int clip_time = Q_max(0, self->client->ps.torsoTimer);

	// SP: with the attack held a pull on somebody in the crosshair becomes the pull attack, it costs nothing and pulls nobody else
	const qboolean pull_attack = pull && WP_PullAttackAhead(self) ? qtrue : qfalse;

	if (!pull_attack)
	{
		WP_ForcePowerStart(self, power_use, bg_spForce ? 5 : 0); // (SP: 5 points if nobody is there, the rest below)
	}

	//make sure this plays and that you cannot press fire for about 1 second after this
	if (pull)
	{
		//RACC - force pull
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/pull.wav"));
		if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN)
		{
			self->client->ps.powerups[PW_DISINT_4] = self->client->ps.forceHandExtendTime + 200;
			self->client->ps.powerups[PW_PULL] = self->client->ps.powerups[PW_DISINT_4];
		}
		else
		{
			clip_time = WP_ThrowGesture(self, HANDEXTEND_FORCEPULL, BOTH_FORCEPULL, bg_spForce ? 200 : 600);
		}
	}
	else
	{
		//RACC - Force Push
		G_Sound(self, CHAN_BODY, G_SoundIndex(WP_PushSound(self, force_before)));
		if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN)
		{
			if (G_InGetUpAnim(&self->client->ps))
			{
				//RACC - Force Pushed while in get up animation.
				if (self->client->ps.forceDodgeAnim > 4)
				{
					self->client->ps.forceDodgeAnim -= 8;
				}
				self->client->ps.forceDodgeAnim += 8;
				//special case, play push on upper torso, but keep playing current knockdown anim on legs
			}
			self->client->ps.powerups[PW_DISINT_4] = level.time + 1100;
			self->client->ps.powerups[PW_PULL] = 0;
		}
		else
		{
			clip_time = WP_ThrowGesture(self, HANDEXTEND_FORCEPUSH,
				WP_PushClip(self, WP_ThrowRepulses(self, pull) ? BOTH_FORCE_REPULSE : -1), 650);
		}
	}
	if (bg_spForce || !pull)
	{
		// SP: the pause until the next throw, an NPC's is short. Who pushes himself out of a grip doesn't hold his throat any
		// longer (WP_ChokeEnd)
		self->client->ps.fd.forcePowerDebounce[power_use] = level.time + (self->NPC ? 200 : clip_time + 500);
	}

	if (pull_attack)
	{
		self->client->ps.fd.forcePowerDebounce[FP_PULL] = level.time + 100;
		return; // (his next move does it: PM_CheckPullAttack)
	}

	VectorCopy(self->client->ps.viewangles, fwdangles);
	AngleVectors(fwdangles, forward, right, NULL);
	VectorCopy(self->client->ps.origin, center);

	for (i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	if (pull)
	{
		power_level = self->client->ps.fd.forcePowerLevel[FP_PULL];
		push_power = 256 * self->client->ps.fd.forcePowerLevel[FP_PULL];
	}
	else
	{
		power_level = self->client->ps.fd.forcePowerLevel[FP_PUSH];
		push_power = 256 * self->client->ps.fd.forcePowerLevel[FP_PUSH];
	}

	if (!power_level)
	{
		//Shouldn't have made it here..
		return;
	}

	if (power_level == FORCE_LEVEL_2)
	{
		vision_arc = 60;
	}
	else if (power_level == FORCE_LEVEL_3)
	{
		vision_arc = 180;
	}
	if (bg_spForce&& cone < 1.0f)
	{
		vision_arc = cone > 0.7f ? 74 : 107; // as wide as SP's cone (ForceThrow_ReachesSP)
	}

	int aimed_num = ENTITYNUM_NONE; // level 1: what he aims at

	if (power_level == FORCE_LEVEL_1)
	{
		//can only push/pull targeted things at level 1
		VectorCopy(self->client->ps.origin, tfrom);
		tfrom[2] += self->client->ps.viewheight;
		AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
		tto[0] = tfrom[0] + fwd[0] * (bg_spForce ? radius : radius / 2);
		tto[1] = tfrom[1] + fwd[1] * (bg_spForce ? radius : radius / 2);
		tto[2] = tfrom[2] + fwd[2] * (bg_spForce ? radius : radius / 2);

		// the map's crate he aims at is an entity first (g_things.c), as far as single player's push reaches at level 1
		G_ThingStaticsCone(self, tfrom, tfrom, fwd, 384.0f, 1.0f);

		trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID | CONTENTS_TRIGGER, qfalse, 0, 0);

		if (tr.fraction != 1.0 &&
			tr.entityNum != ENTITYNUM_NONE)
		{
			if (!g_entities[tr.entityNum].client && g_entities[tr.entityNum].s.eType == ET_NPC)
			{
				//g2animent
				if (g_entities[tr.entityNum].s.genericenemyindex < level.time)
				{
					g_entities[tr.entityNum].s.genericenemyindex = level.time + 2000;
				}
			}
			num_listed_entities = 0;
			entity_list[num_listed_entities] = tr.entityNum;
			aimed_num = tr.entityNum;

			if (pull)
			{
				if (!ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_PULL))
				{
					WP_NoForcePushResist(self, &g_entities[tr.entityNum]);
					return;
				}
			}
			else
			{
				if (!ForcePowerUsableOn(self, &g_entities[tr.entityNum], FP_PUSH))
				{
					WP_NoForcePushResist(self, &g_entities[tr.entityNum]);
					return;
				}
			}

			// if a CONTENTS_TRIGGER was traced, must be an item
			if (g_entities[tr.entityNum].r.contents == CONTENTS_TRIGGER && g_entities[tr.entityNum].s.eType != ET_ITEM)
				return;

			num_listed_entities++;
		}
		else if (!bg_spForce) // (SP catches a missile without aiming at something, and whoever holds him)
		{
			//didn't get anything, so just
			return;
		}

		//now check for brush based force moveable objects.
		{
			int i1 = 0;
			int func_num = 0;
			// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
			static int func_list[MAX_GENTITIES];
			gentity_t* funcEnt = NULL;

			func_num = trap->EntitiesInBox(mins, maxs, func_list, MAX_GENTITIES);

			if (num_listed_entities <= 0 && !bg_spForce)
				return;

			for (i1 = 0; i1 < func_num; i1++)
			{
				funcEnt = &g_entities[func_list[i1]];
				if (funcEnt->s.number != tr.entityNum && (!funcEnt->client
					|| bg_spForce && !pull && ForceThrow_HoldsMe(funcEnt, self) && ForcePowerUsableOn(self, funcEnt, FP_PUSH)))
				{
					//we have one, add it to the actual push list.
					entity_list[num_listed_entities] = funcEnt->s.number;
					num_listed_entities++;
				}
			}
		}
	}
	else
	{
		gentity_t* aiming_at = NULL;
		{
			// the map's crates it reaches are entities first (g_things.c) - with single player's reach and cone
			// (wp_saber.cpp forcePushPullRadius, forcePushCone, forcePullCone)
			static const float static_reach[4] = { 0.0f, 384.0f, 448.0f, 512.0f };
			static const float static_push_cone[4] = { 1.0f, 1.0f, 0.8f, 0.6f };
			static const float static_pull_cone[4] = { 1.0f, 1.0f, 1.0f, 0.8f };
			const int static_level = power_level < 0 ? 0 : power_level > 3 ? 3 : power_level;
			vec3_t static_eye = { 0 };
			VectorCopy(self->client->ps.origin, static_eye);
			static_eye[2] += self->client->ps.viewheight;
			G_ThingStaticsCone(self, static_eye, center, forward, static_reach[static_level],
				pull ? static_pull_cone[static_level] : static_push_cone[static_level]);
			if (!pull)
			{
				G_ForcePushBeasts(self, static_eye, forward, static_reach[static_level], static_push_cone[static_level], power_level);
			}
		}
		num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

		e = 0;

		while (e < num_listed_entities)
		{
			ent = &g_entities[entity_list[e]];

			if (!ent->client && ent->s.eType == ET_NPC)
			{
				//g2animent
				if (ent->s.genericenemyindex < level.time)
				{
					ent->s.genericenemyindex = level.time + 2000;
				}
			}
			if (Q_stricmp(ent->classname, "sentryGun") == 0)
			{
				VectorCopy(self->client->ps.origin, tfrom);
				tfrom[2] += self->client->ps.viewheight;
				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				tto[0] = tfrom[0] + fwd[0] * (bg_spForce ? radius : radius / 2);
				tto[1] = tfrom[1] + fwd[1] * (bg_spForce ? radius : radius / 2);
				tto[2] = tfrom[2] + fwd[2] * (bg_spForce ? radius : radius / 2);

				trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

				if (tr.fraction != 1.0 &&
					tr.entityNum != ENTITYNUM_NONE)
				{
					if (!g_entities[tr.entityNum].client && g_entities[tr.entityNum].s.eType == ET_NPC)
					{
						//g2animent
						if (g_entities[tr.entityNum].s.genericenemyindex < level.time)
						{
							g_entities[tr.entityNum].s.genericenemyindex = level.time + 2000;
						}
					}
					aiming_at = &g_entities[tr.entityNum];
					if (ent == aiming_at) //Looking at the sentry...so deactivate for 10 seconds
						ent->nextthink = level.time + 5000;
				}
			}

			if (ent)
			{
				if (ent->client)
				{
					VectorCopy(ent->client->ps.origin, thispush_org);
				}
				else
				{
					VectorCopy(ent->s.pos.trBase, thispush_org);
				}
			}

			if (ent)
			{
				vec3_t a = { 0 };
				if (G_CorpsePushable(ent))
				{// a body in its ragdoll window: G_ForceThrowCorpses
					entity_list[e] = ENTITYNUM_NONE;
					e++;
					continue;
				}
				//not in the arc, don't consider it
				VectorCopy(self->client->ps.origin, tto);
				tto[2] += self->client->ps.viewheight;
				VectorSubtract(thispush_org, tto, a);
				vectoangles(a, a);

				if (ent->client && !In_field_of_vision(self->client->ps.viewangles, vision_arc, a) &&
					ForcePowerUsableOn(self, ent, power_use))
				{
					//only bother with arc rules if the victim is a client
					entity_list[e] = ENTITYNUM_NONE;
				}
				else if (ent->client)
				{
					if (pull)
					{
						if (!ForcePowerUsableOn(self, ent, FP_PULL))
						{
							if (In_field_of_vision(self->client->ps.viewangles, vision_arc, a))
							{
								WP_NoForcePushResist(self, ent);
							}
							entity_list[e] = ENTITYNUM_NONE;
						}
					}
					else
					{
						if (!ForcePowerUsableOn(self, ent, FP_PUSH))
						{
							if (In_field_of_vision(self->client->ps.viewangles, vision_arc, a))
							{
								WP_NoForcePushResist(self, ent);
							}
							entity_list[e] = ENTITYNUM_NONE;
						}
					}
				}
			}
			e++;
		}
	}

	// the bodies in their ragdoll window
	G_ForceThrowCorpses(self, pull, radius, vision_arc);

	// SP's forward_ent (wp_saber.cpp ForceThrow): what the crosshair is right on. It needs no line of sight to the centre of
	// its box below - a force door set in its frame (kor1, yavin2, t1_surprise) has that centre behind the frame, so MP
	// never moved it - and a SOLITARY func_static is only pushed / pulled when it is this one
	gentity_t* forwardEnt = NULL;
	{
		trace_t forwardTrace;
		vec3_t forwardFrom, forwardDir, forwardEnd;

		VectorCopy(self->client->ps.origin, forwardFrom);
		forwardFrom[2] += self->client->ps.viewheight;
		AngleVectors(self->client->ps.viewangles, forwardDir, NULL, NULL);
		VectorMA(forwardFrom, radius, forwardDir, forwardEnd);
		trap->Trace(&forwardTrace, forwardFrom, vec3_origin, vec3_origin, forwardEnd, self->s.number,
			MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
		if (forwardTrace.entityNum < ENTITYNUM_WORLD)
		{
			forwardEnt = &g_entities[forwardTrace.entityNum];
		}
	}

	//REPULSE ########################################################################## IN THE AIR PUSH
	if (WP_ThrowRepulses(self, pull))
	{
		if (pull)
		{
			for (e = 0; e < num_listed_entities; e++)
			{
				if (entity_list[e] != ENTITYNUM_NONE &&
					entity_list[e] >= 0 &&
					entity_list[e] < MAX_GENTITIES)
				{
					ent = &g_entities[entity_list[e]];
				}
				else
				{
					ent = NULL;
				}

				if (!ent)
					continue;
				if (ent == self || ForceThrow_OwnShot(ent, self))
					continue;
				if (ent->client && OnSameTeam(ent, self))
				{
					continue;
				}
				if (!ent->inuse)
					continue;
				if (ent->s.eType != ET_MISSILE)
				{
					if (ent->s.eType != ET_ITEM)
					{
						if (Q_stricmp("func_button", ent->classname) == 0)
						{
							//we might push it
							if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
							{
								//not force-pushable, never pullable
								continue;
							}
						}
						else
						{
							if (ent->s.eFlags & EF_NODRAW)
							{
								continue;
							}
							if (!ent->client)
							{
								if (Q_stricmp("lightsaber", ent->classname) != 0)
								{
									//not a lightsaber
									if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
									{
										//not a force-usable door
										if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1
											/*F_PUSH*/) && !(ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
										{
											//not a force-usable func_static
											if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
											{
												//not a limb
												continue;
											}
										}
									}
									else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
									{
										//not at rest
										continue;
									}
								}
							}
							else if (ent->client->NPC_class == CLASS_GALAKMECH
								|| ent->client->NPC_class == CLASS_ATST
								|| ent->client->NPC_class == CLASS_RANCOR)
							{
								//can't push ATST or Galak or Rancor
								continue;
							}
						}
					}
				}
				else
				{
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
					{
						//can't force-push/pull stuck missiles (detpacks, tripmines)
						continue;
					}
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
					{
						//only thermal detonators can be pushed once stopped
						continue;
					}
				}

				//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
				// find the distance from the edge of the bounding box
				for (i = 0; i < 3; i++)
				{
					if (center[i] < ent->r.absmin[i])
					{
						v[i] = ent->r.absmin[i] - center[i];
					}
					else if (center[i] > ent->r.absmax[i])
					{
						v[i] = center[i] - ent->r.absmax[i];
					}
					else
					{
						v[i] = 0;
					}
				}

				VectorSubtract(ent->r.absmax, ent->r.absmin, size);
				VectorMA(ent->r.absmin, 0.5, size, ent_org);

				VectorSubtract(ent_org, center, dir);
				VectorNormalize(dir);
				if ((dot1 = DotProduct(dir, forward)) < 0.6)
					continue;

				dist = VectorLength(v);

				//Now check and see if we can actually deflect it
				//method1
				//if within a certain range, deflect it
				if (dist >= radius)
				{
					continue;
				}
				if (ForceThrow_SPObject(ent, self)
					&& !ForceThrow_ReachesSP(self, ent, pull, cone, dot1, dist, radius_sp, ent == forwardEnt ? qtrue : qfalse))
				{
					continue;
				}

				//in PVS?
				if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
				{
					//must be in PVS
					continue;
				}

				//really should have a clear LOS to this thing...
				if (!ForceThrow_WayIsFree(&tr, self, ent, ent_org) && ent != forwardEnt)
				{
					continue;
				}

				// ok, we are within the radius, add us to the incoming list
				push_target[ent_count] = ent;
				ent_count++;
			}
		}
		else
		{
			for (e = 0; e < num_listed_entities; e++)
			{
				if (entity_list[e] != ENTITYNUM_NONE &&
					entity_list[e] >= 0 &&
					entity_list[e] < MAX_GENTITIES)
				{
					ent = &g_entities[entity_list[e]];
				}
				else
				{
					ent = NULL;
				}

				if (!ent)
					continue;
				if (ent == self || ForceThrow_OwnShot(ent, self))
					continue;
				if (ent->client && OnSameTeam(ent, self))
				{
					continue;
				}
				if (!ent->inuse)
					continue;
				if (ent->s.eType != ET_MISSILE)
				{
					if (g_pushitems.integer || ent->s.eType != ET_ITEM)
					{
						if (Q_stricmp("func_button", ent->classname) == 0)
						{
							//we might push it
							if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
							{
								//not force-pushable, never pullable
								continue;
							}
						}
						else
						{
							if (ent->s.eFlags & EF_NODRAW)
							{
								continue;
							}
							if (!ent->client)
							{
								if (!g_pushitems.integer)
								{
									if (Q_stricmp("lightsaber", ent->classname) != 0)
									{
										//not a lightsaber
										if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
										{
											//not a force-usable door
											if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1)
												&& !(ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
											{
												//not a force-usable func_static
												if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
												{
													//not a limb
													continue;
												}
											}
										}
										else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
										{
											//not at rest
											continue;
										}
									}
								}
							}
							else if (ent->client->NPC_class == CLASS_GALAKMECH
								|| ent->client->NPC_class == CLASS_ATST
								|| ent->client->NPC_class == CLASS_SBD
								|| ent->client->NPC_class == CLASS_RANCOR
								|| ent->client->NPC_class == CLASS_WAMPA
								|| ent->client->NPC_class == CLASS_SAND_CREATURE)
							{
								//can't push ATST or Galak or Rancor
								continue;
							}
						}
					}
				}
				else
				{
					//RACC - Missiles
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
					{
						//can't force-push/pull stuck missiles (detpacks, tripmines)
						continue;
					}
					if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
					{
						//only thermal detonators can be pushed once stopped
						continue;
					}
				}

				//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
				// find the distance from the edge of the bounding box
				for (i = 0; i < 3; i++)
				{
					if (center[i] < ent->r.absmin[i])
					{
						v[i] = ent->r.absmin[i] - center[i];
					}
					else if (center[i] > ent->r.absmax[i])
					{
						v[i] = center[i] - ent->r.absmax[i];
					}
					else
					{
						v[i] = 0;
					}
				}

				VectorSubtract(ent->r.absmax, ent->r.absmin, size);
				VectorMA(ent->r.absmin, 0.5, size, ent_org);

				VectorSubtract(ent_org, center, dir);
				VectorNormalize(dir);

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					if (cone < 1.0f)
					{
						//must be within the forward cone
						if (ent->client && !pull
							&& ent->client->ps.fd.forceGripentity_num == self->s.number)
						{
							//this is the guy that's force-gripping me, use a wider cone regardless of force power level
							if ((dot1 = DotProduct(dir, forward)) < cone - 0.3f)
								continue;
						}
						else if (ent->s.eType == ET_MISSILE)
						{
							//missiles are easier to force-push, never require direct trace (FIXME: maybe also items and general physics objects)
							if ((dot1 = DotProduct(dir, forward)) < cone - 0.3f)
								continue;
						}
						else if ((dot1 = DotProduct(dir, forward)) < cone)
						{
							continue;
						}
					}
					else if (ent->s.eType == ET_MISSILE)
					{
						//a missile and we're at force level 1... just use a small cone, but not ridiculously small
						if ((dot1 = DotProduct(dir, forward)) < 0.75f)
						{
							continue;
						}
					}
				}

				dist = VectorLength(v);

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//if within a certain range, deflect it
					if (ent->s.eType == ET_MISSILE && cone >= 1.0f)
					{
						//smaller radius on missile checks at force push 1
						if (dist >= 192)
						{
							continue;
						}
					}
					else if (dist >= radius)
					{
						continue;
					}
				}
				else if (dist >= radius)
				{
					continue;
				}
				if (dist >= radius_sp && ForceThrow_SPObject(ent, self))
				{
					continue;
				}

				if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
				{
					//must be in PVS
					continue;
				}

				//really should have a clear LOS to this thing...
				if (!ForceThrow_WayIsFree(&tr, self, ent, ent_org) && ent != forwardEnt)
				{
					continue;
				}

				// ok, we are within the radius, add us to the incoming list
				push_target[ent_count] = ent;
				ent_count++;
			}
		}
	}
	else // ON THE GROUND ################################## NORMAL PUSH
	{
		for (e = 0; e < num_listed_entities; e++)
		{
			if (entity_list[e] != ENTITYNUM_NONE &&
				entity_list[e] >= 0 &&
				entity_list[e] < MAX_GENTITIES)
			{
				ent = &g_entities[entity_list[e]];
			}
			else
			{
				ent = NULL;
			}

			if (!ent)
				continue;
			if (ent == self || ForceThrow_OwnShot(ent, self))
				continue;
			if (ent->client && OnSameTeam(ent, self))
			{
				continue;
			}
			if (!ent->inuse)
				continue;
			if (ent->s.eType != ET_MISSILE)
			{
				if (ent->s.eType != ET_ITEM)
				{
					if (Q_stricmp("func_button", ent->classname) == 0)
					{
						//we might push it
						if (pull || !(ent->spawnflags & SPF_BUTTON_FPUSHABLE))
						{
							//not force-pushable, never pullable
							continue;
						}
					}
					else
					{
						if (ent->s.eFlags & EF_NODRAW)
						{
							continue;
						}
						if (!ent->client)
						{
							if (Q_stricmp("lightsaber", ent->classname) != 0)
							{
								//not a lightsaber
								if (Q_stricmp("func_door", ent->classname) != 0 || !(ent->spawnflags & 2))
								{
									//not a force-usable door
									if (Q_stricmp("func_static", ent->classname) != 0 || !(ent->spawnflags & 1) && !(
										ent->spawnflags & 2) || ent->spawnflags & 32/*SOLITARY*/)
									{
										//not a force-usable func_static
										if (Q_stricmp("limb", ent->classname) && (!g_limbPhysics.integer || Q_stricmp("playerlimb", ent->classname)) && !ForceThrow_SPObject(ent, self))
										{
											//not a limb
											continue;
										}
									}
								}
								else if (ent->moverState != MOVER_POS1 && ent->moverState != MOVER_POS2)
								{
									//not at rest
									continue;
								}
							}
						}
						else if (ent->client->NPC_class == CLASS_GALAKMECH
							|| ent->client->NPC_class == CLASS_ATST
							|| ent->client->NPC_class == CLASS_RANCOR)
						{
							//can't push ATST or Galak or Rancor
							continue;
						}
					}
				}
			}
			else
			{
				if (ent->s.pos.trType == TR_STATIONARY && ent->s.eFlags & EF_MISSILE_STICK)
				{
					//can't force-push/pull stuck missiles (detpacks, tripmines)
					continue;
				}
				if (ent->s.pos.trType == TR_STATIONARY && ent->s.weapon != WP_THERMAL)
				{
					//only thermal detonators can be pushed once stopped
					continue;
				}
			}

			//this is all to see if we need to start a saber attack, if it's in flight, this doesn't matter
			// find the distance from the edge of the bounding box
			for (i = 0; i < 3; i++)
			{
				if (center[i] < ent->r.absmin[i])
				{
					v[i] = ent->r.absmin[i] - center[i];
				}
				else if (center[i] > ent->r.absmax[i])
				{
					v[i] = center[i] - ent->r.absmax[i];
				}
				else
				{
					v[i] = 0;
				}
			}

			VectorSubtract(ent->r.absmax, ent->r.absmin, size);
			VectorMA(ent->r.absmin, 0.5, size, ent_org);

			VectorSubtract(ent_org, center, dir);
			VectorNormalize(dir);
			dot1 = DotProduct(dir, forward);
			dist = VectorLength(v);
			if (bg_spForce || ForceThrow_SPObject(ent, self))
			{
				if (!ForceThrow_ReachesSP(self, ent, pull, cone, dot1, dist, radius_sp,
					ent == forwardEnt || ent->s.number == aimed_num ? qtrue : qfalse))
				{
					continue;
				}
			}
			else if (dot1 < 0.6 || dist >= radius)
			{
				continue;
			}

			//in PVS?
			if (!ent->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
			{
				//must be in PVS
				continue;
			}

			//really should have a clear LOS to this thing...
			if (!ForceThrow_WayIsFree(&tr, self, ent, ent_org) && ent != forwardEnt)
			{
				continue;
			}

			// ok, we are within the radius, add us to the incoming list
			push_target[ent_count] = ent;
			ent_count++;
		}
	}

	// SP: a SOLITARY force-usable func_static (sf 32: kor1's button puzzle) is only pushed / pulled when looked right at,
	// and then nothing else is (it's left out of the lists above). NPC_targetname: only that one may
	if (forwardEnt && !forwardEnt->client && forwardEnt->classname && !Q_stricmp("func_static", forwardEnt->classname)
		&& forwardEnt->spawnflags & (1 | 2) && forwardEnt->spawnflags & 32
		&& ForceThrow_StaticIsForMe(forwardEnt, self))
	{
		push_target[0] = forwardEnt;
		ent_count = 1;
	}

	if (ent_count && bg_spForce)
	{
		// SP: 15 points, at level 3 for everybody he throws (level 2 push: 10 each), up to 50
		const int lvl = self->client->ps.fd.forcePowerLevel[power_use];
		const int cost = lvl > FORCE_LEVEL_2 ? 15 * ent_count : lvl > FORCE_LEVEL_1 && !pull ? 10 * ent_count : 15;

		WP_ForcePowerDrain(&self->client->ps, power_use, Com_Clampi(15, 50, cost) - 5);
	}

	if (ent_count)
	{
		int x = 0;
		int push_power_mod = 0;
		//method1:
		for (x = 0; x < ent_count; x++)
		{
			int mod_power_level = power_level;

			push_power = 256 * mod_power_level;

			if (push_target[x]->client)
			{
				VectorCopy(push_target[x]->client->ps.origin, thispush_org);
			}
			else
			{
				VectorCopy(push_target[x]->s.origin, thispush_org);
			}

			if (push_target[x]->client)
			{
				vec3_t push_dir = { 0 };
				qboolean was_wall_grabbing = qfalse;
				qboolean can_pull_weapon = qtrue;
				float dir_len = 0;

				if (push_target[x]->client->ps.pm_flags & PMF_STUCK_TO_WALL)
				{
					//no resistance if stuck to wall
					was_wall_grabbing = qtrue;

					if (PM_InLedgeMove(push_target[x]->client->ps.legsAnim))
					{
						G_LetGoOfLedge(push_target[x]);
					}
					else
					{
						G_LetGoOfWall(push_target[x]);
					}
				}

				push_power_mod = push_power;

				//NPCs, and in missions players too, get it the SP way
				const forceThrowReaction_t reaction = WP_ForceThrowSP(self, push_target[x], power_use, 1.0f);
				if (reaction != THROW_DEFAULT)
				{
					if (reaction > THROW_RESIST && push_target[x]->health > 0)
					{
						WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
					}
					continue;
				}

				//switched to more logical wasWallGrabbing toggle.
				if (!was_wall_grabbing && ShouldPlayerResistForceThrow(push_target[x], self, pull) ||
					PlayerisResistingForceThrow(push_target[x], self)
					&& push_target[x]->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY)
				{
					//racc - player blocked the throw.
					WP_ResistForcePush(push_target[x], self, qfalse);
					push_target[x]->client->ps.saberMove = push_target[x]->client->ps.saberBounceMove = LS_READY;
					push_target[x]->client->ps.saberBlocked = BLOCKED_NONE;
					continue;
				}

				G_KnockOffVehicle(push_target[x], self, pull);

				//shove them
				if (pull)
				{
					VectorSubtract(self->client->ps.origin, thispush_org, push_dir);

					if (push_target[x]->client && VectorLength(push_dir) <= 256)
					{
						if (!OnSameTeam(self, push_target[x]) &&
							push_target[x]->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY)
						{
							can_pull_weapon = qfalse;
						}
						if (!OnSameTeam(self, push_target[x]) && can_pull_weapon)
						{
							// pull the weapon out of the player's hand.
							VectorCopy(self->client->ps.origin, tfrom);
							tfrom[2] += self->client->ps.viewheight;
							AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
							tto[0] = tfrom[0] + fwd[0] * (bg_spForce ? radius : radius / 2);
							tto[1] = tfrom[1] + fwd[1] * (bg_spForce ? radius : radius / 2);
							tto[2] = tfrom[2] + fwd[2] * (bg_spForce ? radius : radius / 2);

							trap->Trace(&tr, tfrom, NULL, NULL, tto, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

							if (tr.fraction != 1.0
								&& tr.entityNum == push_target[x]->s.number)
							{
								vec3_t vecnorm = { 0 };
								vec3_t uorg = { 0 };
								VectorCopy(self->client->ps.origin, uorg);
								uorg[2] += 64;

								VectorSubtract(uorg, thispush_org, vecnorm);
								VectorNormalize(vecnorm);

								TossClientWeapon(push_target[x], vecnorm, 500);
							}
						}
					}
				}
				else
				{
					VectorSubtract(thispush_org, self->client->ps.origin, push_dir);
				}

				if (!dir_len)
				{
					dir_len = VectorLength(push_dir);
				}

				VectorNormalize(push_dir);

				if (push_target[x]->client)
				{
					//escape a force grip if we're in one
					if (self->client->ps.fd.forceGripBeingGripped > level.time)
					{
						//force the enemy to stop gripping me if I managed to push him
						if (push_target[x]->client->ps.fd.forceGripentity_num == self->s.number)
						{
							WP_ForcePowerStop(push_target[x], FP_GRIP);
							self->client->ps.fd.forceGripBeingGripped = 0;
							push_target[x]->client->ps.fd.forceGripUseTime = level.time + 1000;
							//since we just broke out of it..
						}
					}

					push_target[x]->client->ps.otherKiller = self->s.number;
					push_target[x]->client->ps.otherKillerTime = level.time + 5000;
					push_target[x]->client->ps.otherKillerDebounceTime = level.time + 100;
					push_target[x]->client->otherKillerMOD = MOD_UNKNOWN;
					push_target[x]->client->otherKillerVehWeapon = 0;
					push_target[x]->client->otherKillerWeaponType = WP_NONE;

					push_power_mod -= dir_len * 0.7;

					if (push_power_mod < 100)
					{
						push_power_mod = 100;
					}

					if (push_power_mod > 250)
					{
						//got pushed hard, get knockdown or knocked off a animals or speeders if riding one.
						if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f)
						{
							//can only do a knockdown if running
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else if (push_target[x]->client->ps.m_iVehicleNum && dir_len <= 128.0f)
						{
							//a player on a vehicle
							gentity_t* vehEnt = &g_entities[push_target[x]->client->ps.m_iVehicleNum];

							if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
							{
								if (vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
									vehEnt->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
								{
									//push the guy off
									vehEnt->m_pVehicle->m_pVehicleInfo->Eject(
										vehEnt->m_pVehicle, (bgEntity_t*)push_target[x], qfalse);
								}
							}
						}
					}
					//full body push effect
					push_target[x]->client->pushEffectTime = level.time + 600;

					// (2026-12-14) SP WP_ForceKnockdown: a push / pull from Desann or a Sith lord, or from Vader on
					// anyone but Luke, always knocks down - walking, blocking or a gunner's stance don't save from it
					const qboolean always_knockdown = WP_PushAlwaysKnocksDown(self, push_target[x]);

					if (!pull)
					{
						if (!always_knockdown
							&& (WalkCheck(push_target[x])
								|| push_target[x]->client->ps.fd.blockPoints >= BLOCKPOINTS_HALF && push_target[x]->client->
								pers.cmd.buttons & BUTTON_BLOCK
								|| push_target[x]->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_HEAVYER && !
								BG_IsUsingHeavyWeap(&push_target[x]->client->ps)
								&& InFront(push_target[x]->client->ps.origin, self->client->ps.origin,
									self->client->ps.viewangles, -0.7f)))
						{
							WP_ResistForcePush(push_target[x], self, qfalse);
							push_target[x]->client->ps.saberMove = push_target[x]->client->ps.saberBounceMove = LS_READY;
							//don't finish whatever saber anim you may have been in
							push_target[x]->client->ps.saberBlocked = BLOCKED_NONE;
						}
						else if (PM_SaberInBrokenParry(push_target[x]->client->ps.saberMove) && dir_len <= 64.0f)
						{
							//do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 200;

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f && !WalkCheck(
							push_target[x]))
						{
							//can only do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 250;

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else if (!InFront(push_target[x]->r.currentOrigin, self->r.currentOrigin,
							self->client->ps.viewangles, 0.3f) && !WalkCheck(push_target[x]))
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
							push_power_mod = 200;

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
					}
					else if (pull)
					{
						if (!always_knockdown
							&& (WalkCheck(push_target[x])
								|| push_target[x]->client->ps.fd.blockPoints >= BLOCKPOINTS_HALF && push_target[x]->client->
								pers.cmd.buttons & BUTTON_BLOCK
								|| push_target[x]->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_HEAVYER && !
								BG_IsUsingHeavyWeap(&push_target[x]->client->ps)
								&& InFront(push_target[x]->client->ps.origin, self->client->ps.origin,
									self->client->ps.viewangles, -0.7f)))
						{
							WP_ResistForcePush(push_target[x], self, qfalse);
							push_target[x]->client->ps.saberMove = push_target[x]->client->ps.saberBounceMove = LS_READY;
							//don't finish whatever saber anim you may have been in
							push_target[x]->client->ps.saberBlocked = BLOCKED_NONE;
						}
						else if (PM_SaberInBrokenParry(push_target[x]->client->ps.saberMove) && dir_len <= 64.0f)
						{
							//do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else if (BG_KnockDownable(&push_target[x]->client->ps) && dir_len <= 128.0f && !WalkCheck(
							push_target[x]))
						{
							//can only do a knockdown if fairly close
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 250;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else if (!InFront(push_target[x]->r.currentOrigin, self->r.currentOrigin,
							self->client->ps.viewangles, 0.3f) && !WalkCheck(push_target[x]))
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
						else
						{
							G_Knockdown(push_target[x], self, push_dir, 300, qtrue);
							push_power_mod = 200;
							G_Sound(push_target[x], CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));

							WP_ThrowDamage(self, push_target[x], tr.endpos, pull, damage_level);
						}
					}

					if (i_grip)
					{
						push_power_mod *= 4;
					}

					push_target[x]->client->ps.velocity[0] = push_dir[0] * push_power_mod;
					push_target[x]->client->ps.velocity[1] = push_dir[1] * push_power_mod;

					if ((int)push_target[x]->client->ps.velocity[2] == 0)
					{
						//if not going anywhere vertically, boost them up a bit
						push_target[x]->client->ps.velocity[2] = push_dir[2] * push_power_mod + 200;

						if (push_target[x]->client->ps.velocity[2] < 128)
						{
							push_target[x]->client->ps.velocity[2] = 128;
						}
					}
					else
					{
						push_target[x]->client->ps.velocity[2] = push_dir[2] * push_power_mod;
					}
				}
			}
			else if (push_target[x]->classname && !Q_stricmp("playerlimb", push_target[x]->classname))
			{
				// DH 2026-11-30 (g_limbPhysics): a cut-off body part is thrown away or drawn in. (The filter above let only
				// the classname "limb" through - single player's; a part here is a "playerlimb".)
				G_LimbForceMP(self, push_target[x], pull);
			}
			else if (push_target[x]->r.svFlags & SVF_GLASS_BRUSH)
			{
				// SP: break the glass - the pane looked right at, the harder the closer
				trace_t glassTrace;
				vec3_t glassFrom, glassFwd, glassEnd, glassDir;
				float glassDamage = 800;

				VectorCopy(self->client->ps.origin, glassFrom);
				glassFrom[2] += self->client->ps.viewheight;
				AngleVectors(self->client->ps.viewangles, glassFwd, NULL, NULL);
				VectorMA(glassFrom, radius, glassFwd, glassEnd);
				trap->Trace(&glassTrace, glassFrom, vec3_origin, vec3_origin, glassEnd, self->s.number, MASK_SHOT, qfalse, 0,
					0);
				if (glassTrace.entityNum != push_target[x]->s.number || glassTrace.fraction == 1.0f || glassTrace.allsolid
					|| glassTrace.startsolid)
				{
					//must be pointing right at it
					continue;
				}
				if (pull)
				{
					VectorSubtract(glassFrom, glassTrace.endpos, glassDir);
				}
				else
				{
					VectorSubtract(glassTrace.endpos, glassFrom, glassDir);
				}
				glassDamage -= VectorNormalize(glassDir);
				if (glassDamage < 200)
				{
					glassDamage = 200;
				}
				VectorScale(glassDir, glassDamage, glassDir);
				G_Damage(push_target[x], self, self, glassDir, glassTrace.endpos, (int)glassDamage, 0, MOD_UNKNOWN);
			}
			else if (push_target[x]->think == G_RunObject || G_ThingPushed(push_target[x], self))
			{
				ForceThrow_TossObject(self, push_target[x], pull, self->client->ps.fd.forcePowerLevel[FP_PUSH], 1.0f);
			}
			else if (push_target[x]->s.eType == ET_MISSILE &&
				push_target[x]->s.pos.trType != TR_STATIONARY && (push_target[x]->s.pos.trType != TR_INTERPOLATE ||
					push_target[x]->s.weapon != WP_THERMAL))
				//rolling and stationary thermal detonators are dealt with below
			{
				if (pull)
				{
					//deflect rather than reflect?
				}
				else
				{
					if (self->r.svFlags & SVF_BOT)
					{
						g_reflect_missile_bot(self, push_target[x], forward);
					}
					else
					{
						G_ReflectMissileAuto(self, push_target[x], forward);
					}
				}
			}
			else if (g_pushitems.integer && CheckPushItem(push_target[x]))
			{
				if (push_target[x]->flags & FL_DROPPED_ITEM)
				{
					//dropped items keep their own think (G_FreeEntity, Team_DroppedFlagThink, ...),
					//they have no spawn spot to go back to
				}
				else if (push_target[x]->item->giType == IT_TEAM)
				{
					push_target[x]->nextthink = level.time + CTF_FLAG_RETURN_TIME;
					push_target[x]->think = ResetItem; //incase it falls off a cliff
				}
				else
				{
					push_target[x]->nextthink = level.time + 30000;
					push_target[x]->think = ResetItem; //incase it falls off a cliff
				}

				if (pull)
				{
					//pull the item
					push_target[x]->s.pos.trType = TR_GRAVITY;
					push_target[x]->s.apos.trType = TR_GRAVITY;
					VectorScale(forward, -650.0f, push_target[x]->s.pos.trDelta);
					VectorScale(forward, -650.0f, push_target[x]->s.apos.trDelta);
					push_target[x]->s.pos.trTime = level.time; // move a bit on the very first frame
					push_target[x]->s.apos.trTime = level.time; // move a bit on the very first frame
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.pos.trBase);
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.apos.trBase);
					push_target[x]->flags |= FL_BOUNCE_HALF; //gentity flag, not an EF_ flag
				}
				else
				{
					push_target[x]->s.pos.trType = TR_GRAVITY;
					push_target[x]->s.apos.trType = TR_GRAVITY;
					VectorScale(forward, 650.0f, push_target[x]->s.pos.trDelta);
					VectorScale(forward, 650.0f, push_target[x]->s.apos.trDelta);
					push_target[x]->s.pos.trTime = level.time; // move a bit on the very first frame
					push_target[x]->s.apos.trTime = level.time; // move a bit on the very first frame
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.pos.trBase);
					VectorCopy(push_target[x]->r.currentOrigin, push_target[x]->s.apos.trBase);
					push_target[x]->flags |= FL_BOUNCE_HALF; //gentity flag, not an EF_ flag
				}
			}
			else if (!Q_stricmp("func_static", push_target[x]->classname))
			{
				//force-usable func_static
				if (!ForceThrow_StaticIsForMe(push_target[x], self))
				{
					// not for me
				}
				else if (!pull && push_target[x]->spawnflags & 1/*F_PUSH*/)
				{
					GEntity_UseFunc(push_target[x], self, self);
				}
				else if (pull && push_target[x]->spawnflags & 2/*F_PULL*/)
				{
					GEntity_UseFunc(push_target[x], self, self);
				}
			}
			else if (!Q_stricmp("func_door", push_target[x]->classname) && push_target[x]->spawnflags & 2)
			{
				vec3_t end = { 0 };
				//push/pull the door
				vec3_t pos1 = { 0 }, pos2 = { 0 };
				vec3_t trFrom = { 0 };

				VectorCopy(self->client->ps.origin, trFrom);
				trFrom[2] += self->client->ps.viewheight;

				AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
				VectorNormalize(forward);
				VectorMA(trFrom, radius, forward, end);
				trap->Trace(&tr, trFrom, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
				if (tr.entityNum != push_target[x]->s.number || tr.fraction == 1.0 || tr.allsolid || tr.startsolid)
				{
					//must be pointing right at it
					continue;
				}

				if (VectorCompare(vec3_origin, push_target[x]->s.origin))
				{
					//does not have an origin brush, so pos1 & pos2 are relative to world origin, need to calc center
					VectorSubtract(push_target[x]->r.absmax, push_target[x]->r.absmin, size);
					VectorMA(push_target[x]->r.absmin, 0.5, size, center);
					if (push_target[x]->spawnflags & 1 && push_target[x]->moverState == MOVER_POS1)
					{
						//if at pos1 and started open, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
						VectorSubtract(center, push_target[x]->pos1, center);
					}
					else if (!(push_target[x]->spawnflags & 1) && push_target[x]->moverState == MOVER_POS2)
					{
						//if at pos2, make sure we get the center where it *started* because we're going to add back in the relative values pos1 and pos2
						VectorSubtract(center, push_target[x]->pos2, center);
					}
					VectorAdd(center, push_target[x]->pos1, pos1);
					VectorAdd(center, push_target[x]->pos2, pos2);
				}
				else
				{
					//actually has an origin, pos1 and pos2 are absolute
					VectorCopy(push_target[x]->r.currentOrigin, center);
					VectorCopy(push_target[x]->pos1, pos1);
					VectorCopy(push_target[x]->pos2, pos2);
				}

				if (Distance(pos1, trFrom) < Distance(pos2, trFrom))
				{
					//pos1 is closer
					if (push_target[x]->moverState == MOVER_POS1)
					{
						//at the closest pos
						if (pull)
						{
							//trying to pull, but already at closest point, so screw it
							continue;
						}
					}
					else if (push_target[x]->moverState == MOVER_POS2)
					{
						//at farthest pos
						if (!pull)
						{
							//trying to push, but already at farthest point, so screw it
							continue;
						}
					}
				}
				else
				{
					//pos2 is closer
					if (push_target[x]->moverState == MOVER_POS1)
					{
						//at the farthest pos
						if (!pull)
						{
							//trying to push, but already at farthest point, so screw it
							continue;
						}
					}
					else if (push_target[x]->moverState == MOVER_POS2)
					{
						//at closest pos
						if (pull)
						{
							//trying to pull, but already at closest point, so screw it
							continue;
						}
					}
				}
				GEntity_UseFunc(push_target[x], self, self);
			}
			else if (Q_stricmp("func_button", push_target[x]->classname) == 0)
			{
				//pretend you pushed it
				Touch_Button(push_target[x], self, NULL);
			}
		}
	}

	//attempt to break any leftover grips
	//if we're still in a current grip that wasn't broken by the push, it will still remain
	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	if (self->client->ps.fd.forceGripBeingGripped > level.time)
	{
		self->client->ps.fd.forceGripBeingGripped = 0;
	}
}

extern void G_StasisMissile(gentity_t* ent, gentity_t* missile, vec3_t forward);

#define SJE_FP_STUN_BOTH_FLAGS	(SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART)

static const int sjeStasisTime[NUM_FORCE_POWER_LEVELS] = { 0, 2000, 3000, 4000 };		// SP 3/6/9 s, bg_spForce
static const int sjeStasisJediTime[NUM_FORCE_POWER_LEVELS] = { 0, 1000, 1500, 2000 };	// SP 2/4/6 s
static const int sjeStasisRadius[NUM_FORCE_POWER_LEVELS] = { 0, 512, 1024, 2048 };
static const int sjeStrikeRadius[NUM_FORCE_POWER_LEVELS] = { 0, 128, 256, 512 };
static const int sjeStrikeDamage[NUM_FORCE_POWER_LEVELS] = { 0, 10, 20, 30 };
static const int sjeRepulseRadius[NUM_FORCE_POWER_LEVELS] = { 0, 384, 448, 512 };
static const int sjePlayerStunTime[NUM_FORCE_POWER_LEVELS] = { 0, 1000, 1500, 2000 };	// fear / insanity / blinding on players
static vec3_t sjeFxUp = { 0, 0, 1 };

// the caster's level of a power, 0 .. FORCE_LEVEL_3 (the tables here are indexed by it)
static int SJE_Level(const gentity_t* self, const forcePowers_t fp)
{
	return Com_Clampi(0, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[fp]);
}

static qboolean SJE_PowerReady(gentity_t* self, const forcePowers_t fp)
{
	if (!self->client || self->health <= 0)
	{
		return qfalse;
	}
	if (self->client->ps.fd.forcePowerDebounce[fp] > level.time
		|| self->client->ps.saberLockTime > level.time
		|| self->client->ps.userInt3 & 1 << FLAG_FROZEN
		|| self->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	return WP_ForcePowerUsable(self, fp);
}

static void SJE_EyePoint(const gentity_t* self, vec3_t eye, vec3_t fwd)
{
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
}

// play an effect at org pointing along dir (G_PlayEffectID takes angles: the cgame AngleVectors them)
static void SJE_EffectDir(const char* fx, vec3_t org, const vec3_t dir)
{
	vec3_t ang = { 0 };

	vectoangles(dir, ang);
	G_PlayEffectID(G_EffectIndex(fx), org, ang);
}

// the caster's left hand (the force hand) on the server's skeleton, else his eye
static void SJE_HandPoint(gentity_t* self, vec3_t out)
{
	vec3_t fwd = { 0 };

	SJE_EyePoint(self, out, fwd);
	if (self->ghoul2)
	{
		const int bolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
		if (bolt >= 0)
		{
			G_GetBoltPosition(self, bolt, out, 0);
		}
	}
}

// the caster's cast anim, sound and hand effect
static void SJE_CastAnim(gentity_t* self, const int anim, const char* sound, const char* handFx)
{
	// (2026-12-27) the figure's own clip for its stance (md_force.h)
	G_SetAnim(self, NULL, WP_CastParts(self), BG_ForceClip(&self->client->ps, G_EntAnims(self), anim), SJE_FP_STUN_BOTH_FLAGS, 0);
	self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
	self->client->ps.saberBlocked = BLOCKED_NONE;
	const int busy = WP_HandTime(self, bg_spForce ? 1000 : 600);
	if (self->client->ps.weaponTime < busy)
	{
		self->client->ps.weaponTime = busy;
	}
	if (sound)
	{
		G_Sound(self, CHAN_BODY, G_SoundIndex(sound));
	}
	if (handFx)
	{
		G_PlayBoltedEffect(G_EffectIndex(handFx), self, "*l_hand");
	}
}

// SP: stasis, destruction and blast
static void WP_PushCast(gentity_t* self, const int airAnim, const char* sound, const char* handFx)
{
	const int anim = WP_PushClip(self, airAnim);

	SJE_CastAnim(self, anim, sound, handFx);
	if (anim != BOTH_FORCEPUSH)
	{
		G_PlayBoltedEffect(G_EffectIndex(handFx), self, "*r_hand");
	}
}

// classes the mind powers (fear / insanity / blinding) and grasp don't work on: droids, walkers, big beasts
static qboolean SJE_MindImmune(const gentity_t* ent)
{
	if (!ent->client)
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_GALAKMECH:
	case CLASS_ATST:
	case CLASS_PROBE:
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
	case CLASS_PROTOCOL:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
	case CLASS_HAZARD_TROOPER:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_VEHICLE:
		return qtrue;
	default:
		return qfalse;
	}
}

// a living client the caster may use an offensive power on
qboolean SJE_ValidEnemy(const gentity_t* self, const gentity_t* ent, const forcePowers_t fp)
{
	if (!ent || ent == self || !ent->inuse || !ent->client || ent->health <= 0
		|| ent->client->ps.eFlags & EF_DEAD || ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	if (ent->s.eType != ET_NPC && OnSameTeam(self, ent) && !g_friendlyFire.integer)
	{
		return qfalse;
	}
	if (ent->s.eType == ET_NPC && ent->client->NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	return ForcePowerUsableOn(self, ent, fp) ? qtrue : qfalse;
}

// Force Absorb soaks up a power: no effect, the target gets force back (as MP absorb does for grip / lightning)
static qboolean SJE_Absorbed(gentity_t* target, const forcePowers_t fp, const int casterLevel)
{
	if (!target->client || !(target->client->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		|| target->client->ps.fd.forcePowerLevel[FP_ABSORB] < casterLevel)
	{
		return qfalse;
	}
	target->client->ps.fd.forcePower += forcePowerNeeded[casterLevel][fp] / 2;
	if (target->client->ps.fd.forcePower > target->client->ps.fd.forcePowerMax)
	{
		target->client->ps.fd.forcePower = target->client->ps.fd.forcePowerMax;
	}
	G_Sound(target, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
	return qtrue;
}

static qboolean SJE_ClearShot(const gentity_t* self, const gentity_t* ent);

// the first living entity on the line of sight (players, NPCs) within range: dead bodies are looked through. Nobody
// on the line: the living client nearest to it (within about 20 degrees, in clear view), so a slightly missed aim
// still finds the target
static gentity_t* SJE_SightTarget(gentity_t* self, const float range)
{
	trace_t tr = { 0 };
	vec3_t eye = { 0 }, start = { 0 }, fwd = { 0 }, end = { 0 };
	int skip = self->s.number;

	SJE_EyePoint(self, eye, fwd);
	VectorCopy(eye, start);
	VectorMA(eye, range, fwd, end);
	for (int tries = 0; tries < 4; tries++)
	{
		trap->Trace(&tr, start, NULL, NULL, end, skip, MASK_SHOT, qfalse, 0, 0);
		if (tr.entityNum >= ENTITYNUM_WORLD) // (startsolid: the eye is inside the target at point-blank range - still him)
		{
			break;
		}
		gentity_t* hit = &g_entities[tr.entityNum];
		if (!hit->client || hit->health > 0)
		{
			return hit;
		}
		// a corpse: go on behind it
		VectorCopy(tr.endpos, start);
		skip = hit->s.number;
	}

	gentity_t* best = NULL;
	float bestDot = 0.94f;
	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		vec3_t dir = { 0 };

		if (ent == self || !ent->inuse || !ent->client || ent->health <= 0
			|| ent->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, eye, dir);
		if (VectorNormalize(dir) > range)
		{
			continue;
		}
		const float dot = DotProduct(dir, fwd);
		if (dot > bestDot && SJE_ClearShot(self, ent))
		{
			bestDot = dot;
			best = ent;
		}
	}
	return best;
}

// clear line from the caster's eye to the entity's centre (dead bodies don't block it)
static qboolean SJE_ClearShot(const gentity_t* self, const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t eye = { 0 }, fwd = { 0 }, center = { 0 };

	SJE_EyePoint(self, eye, fwd);
	if (eye[0] >= ent->r.absmin[0] && eye[0] <= ent->r.absmax[0] && eye[1] >= ent->r.absmin[1] && eye[1] <= ent->r.absmax[1]
		&& eye[2] >= ent->r.absmin[2] && eye[2] <= ent->r.absmax[2])
	{
		return qtrue; // point-blank: the eye is inside him
	}
	VectorAdd(ent->r.absmin, ent->r.absmax, center);
	VectorScale(center, 0.5f, center);
	trap->Trace(&tr, eye, NULL, NULL, center, self->s.number, MASK_SHOT & ~CONTENTS_CORPSE, qfalse, 0, 0);
	return tr.fraction == 1.0f || tr.entityNum == ent->s.number ? qtrue : qfalse;
}

// freeze a client (the MP freeze of mind trick 3 / the cryoban grenade: no move, look or weapon; g_active.c lifts it)
static void SJE_Freeze(gentity_t* ent, const int duration)
{
	gclient_t* cl = ent->client;

	if (cl->ps.userInt3 & 1 << FLAG_FROZEN && cl->frozenTime > level.time + duration)
	{
		return; // already frozen longer
	}
	cl->frozenTime = level.time + duration;
	cl->ps.userInt3 |= 1 << FLAG_FROZEN;
	cl->ps.stats[STAT_VIEWLOCK] |= LOCK_UP | LOCK_DOWN | LOCK_RIGHT | LOCK_LEFT;
	cl->viewLockTime = level.time + duration;
	VectorClear(cl->ps.velocity);
	cl->ps.legsTimer = cl->ps.torsoTimer = duration;
	cl->ps.weaponTime = duration;
	Jetpack_Off(ent);
}

// a short "can't act" stun on a player (fear / insanity / blinding): weapon and force locked, a stagger anim
static void SJE_PlayerStun(gentity_t* ent, const int duration, const int anim)
{
	gclient_t* cl = ent->client;

	G_SetAnim(ent, NULL, SETANIM_TORSO, anim, SJE_FP_STUN_BOTH_FLAGS, 0);
	cl->ps.torsoTimer = duration;
	if (cl->ps.weaponTime < duration)
	{
		cl->ps.weaponTime = duration;
	}
	cl->ps.fd.forcePowerDebounce[FP_PUSH] = level.time + duration; // no instant counter-push
	cl->ps.fd.forcePowerDebounce[FP_PULL] = level.time + duration;
}

// ------------------------------------------------------------------------------------------------------------------
// FP_STASIS: freeze people in front (L3: everyone in a wide cone, L1/L2: the one under the crosshair)
// ------------------------------------------------------------------------------------------------------------------
static void SJE_StasisOne(gentity_t* self, gentity_t* ent, const int lvl)
{
	if (!SJE_ValidEnemy(self, ent, FP_STASIS) || SJE_Absorbed(ent, FP_STASIS, lvl))
	{
		return;
	}
	const qboolean saberUser = ent->client->ps.weapon == WP_SABER && !BG_SabersOff(&ent->client->ps);
	if (saberUser && ent->client->ps.fd.forcePower > 75)
	{
		// a strong Jedi shrugs it off (SP: saber users with more than 75 force)
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
		return;
	}
	SJE_Freeze(ent, bg_spForce ? (saberUser ? 2000 : 3000) * lvl : saberUser ? sjeStasisJediTime[lvl] : sjeStasisTime[lvl]);
	SJE_EffectDir("force/pushblur", ent->client->ps.origin, sjeFxUp);
	if (ent->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(ent, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

void ForceStasis(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_STASIS))
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_STASIS);
	const float radius = sjeStasisRadius[lvl];

	WP_ForcePowerStart(self, FP_STASIS, 0);
	WP_PushCast(self, BOTH_FORCE_REPULSE, "sound/weapons/force/force_stasis.mp3", "force/pushblur"); // MD: MD SP's stasis sound
	self->client->ps.fd.forcePowerDebounce[FP_STASIS] = level.time + (bg_spForce ? self->client->ps.torsoTimer + 500 : 1500);

	if (lvl >= FORCE_LEVEL_3)
	{
		static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
		vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 };

		SJE_EyePoint(self, eye, fwd);
		for (int i = 0; i < 3; i++)
		{
			mins[i] = self->client->ps.origin[i] - radius;
			maxs[i] = self->client->ps.origin[i] + radius;
		}
		const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int e = 0; e < num; e++)
		{
			gentity_t* ent = &g_entities[list[e]];
			vec3_t dir = { 0 };

			if (ent->inuse && ent->s.eType == ET_MISSILE && ent->s.pos.trType != TR_STATIONARY && ent->r.ownerNum != self->s.number)
			{
				// a missile in the cone flying at him: held in the air (as SP; g_missile.c keeps its flight for later)
				vec3_t toMe = { 0 };
				VectorSubtract(ent->r.currentOrigin, eye, dir);
				VectorSubtract(self->client->ps.origin, ent->r.currentOrigin, toMe);
				if (VectorNormalize(dir) <= radius && DotProduct(dir, fwd) >= 0.5f
					&& DotProduct(ent->s.pos.trDelta, toMe) >= 0.0f && SJE_ClearShot(self, ent))
				{
					G_StasisMissile(self, ent, fwd);
				}
				continue;
			}
			if (!ent->client || ent == self)
			{
				continue;
			}
			VectorSubtract(ent->client->ps.origin, eye, dir);
			if (VectorNormalize(dir) > radius || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
			{
				continue;
			}
			SJE_StasisOne(self, ent, lvl);
		}
		return;
	}
	gentity_t* target = SJE_SightTarget(self, radius);
	if (target)
	{
		SJE_StasisOne(self, target, lvl);
	}
}

extern qboolean WP_SaberParseParms(const char* saber_name, saberInfo_t* saber);

gentity_t* g_projectionCaster = NULL; // NPC_stats.c: the copy being spawned takes this player's look

static const char* const sjeProjectionNpc[NUM_FORCE_POWER_LEVELS] =
{
	"projection_close", "projection_close", "projection_near", "projection_far"
};
static const float sjeProjectionDist[NUM_FORCE_POWER_LEVELS] = { 96, 96, 192, 256 };

qboolean G_IsForceProjection(const gentity_t* ent)
{
	return ent && ent->client && ent->NPC && ent->NPC_type && !Q_stricmpn(ent->NPC_type, "projection_", 11)
		? qtrue : qfalse;
}

// (2026-12-20) Whose side a copy is on. In a mission (GT_SINGLE_PLAYER) it is on the players' side, as SP's copy is on
// the player's team (code/game NPC_utils.c G_ValidEnemy): it fights the map's enemies and rampaging creatures and
// leaves the other players, their allies (Jan, Chewbacca ...) and the neutrals alone. As a team of its own it went
// for the allies too, and it stood over every kill with its saber off (the Jedi AI's gloat, not for the players'
// team). Everywhere else it is a team of its own that fights anyone but its caster and (team games) his team mates.
static void SJE_ProjectionSide(gentity_t* copy)
{
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		copy->client->playerTeam = copy->s.teamowner = G_MissionSideTeam();
		copy->client->enemyTeam = G_MissionSideEnemy();
	}
	else
	{
		copy->client->playerTeam = copy->s.teamowner = NPCTEAM_SOLO;
		copy->client->enemyTeam = NPCTEAM_FREE;
	}
}

// the copy is gone: killed and disintegrated (as the charged disruptor shot), no corpse left standing
static void SJE_ProjectionVanish(gentity_t* copy)
{
	if (copy->health > 0)
	{
		G_Damage(copy, NULL, NULL, NULL, copy->r.currentOrigin, 100000, DAMAGE_NO_PROTECTION | DAMAGE_NO_KNOCKBACK,
			MOD_UNKNOWN);
	}
	if (copy->inuse && copy->client && copy->health <= 0)
	{
		copy->client->ps.eFlags |= EF_DISINTEGRATION;
		VectorCopy(copy->r.currentOrigin, copy->client->ps.lastHitLoc);
		VectorClear(copy->client->ps.velocity);
		copy->r.contents = 0;
	}
}

// every frame for a copy (WP_ForcePowersUpdate); qtrue when it went
static qboolean SJE_ProjectionThink(gentity_t* copy)
{
	gentity_t* caster = copy->parent;

	if (copy->health <= 0)
	{
		return qfalse;
	}
	if (!caster || !caster->inuse || !caster->client || caster->client->pers.connected != CON_CONNECTED
		|| caster->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		SJE_ProjectionVanish(copy); // its caster left
		return qtrue;
	}

	if (!(caster->client->ps.fd.forcePowersActive & 1 << FP_PROJECTION))
	{
		SJE_ProjectionVanish(copy); // the power's time is up: it disintegrates (DH)
		return qtrue;
	}

	// stays his (NPC_Begin and the NPC file don't know about him)
	copy->s.NPC_class = CLASS_PROJECTION; // the cgame draws its caster's blade colours (SJE_SpawnProjection)
	copy->s.otherentityNum2 = caster->s.number;
	copy->client->leader = caster;
	SJE_ProjectionSide(copy);

	// (2026-12-22, Jace: "the projected copy of the player is not attacking") it fights on its own. On the players' side in
	// a mission NPC_Begin made it an ally who follows his leader: he leaves the enemies to the player and only joins in
	// after up to 5 s (NPC_senses.c, G_CheckSaberAllyAttackDelay) - half its life or all of it
	if (copy->NPC->behaviorState == BS_FOLLOW_LEADER || copy->NPC->defaultBehavior == BS_FOLLOW_LEADER
		|| copy->NPC->behaviorState == BS_STAND_GUARD) // (g_noAutoFollow 1)
	{
		copy->NPC->defaultBehavior = copy->NPC->behaviorState = BS_DEFAULT;
		copy->NPC->tempBehavior = BS_DEFAULT;
		if (copy->NPC->goalEntity == caster)
		{
			copy->NPC->goalEntity = NULL; // it was on its way back to him
		}
	}
	copy->NPC->scriptFlags |= SCF_CHASE_ENEMIES | SCF_LOOK_FOR_ENEMIES;
	if (copy->enemy && copy->enemy->client && copy->enemy->s.eFlags & EF_NODRAW)
	{
		G_ClearEnemy(copy); // (a script keeps him hidden until his scene)
	}

	// never goes for its caster or (team games) his team mates, whatever made it angry (a hit, a sound)
	// (2026-12-20) nor, in a mission, for anyone on the players' side (a stray shot of an ally made him its enemy)
	if (copy->enemy && copy->enemy->client && (copy->enemy == caster
		|| level.gametype >= GT_TEAM && copy->enemy->s.number < MAX_CLIENTS && OnSameTeam(caster, copy->enemy)
		|| level.gametype == GT_SINGLE_PLAYER && (copy->enemy->s.number < MAX_CLIENTS
			|| (int)copy->enemy->client->playerTeam == G_MissionSideTeam())))
	{
		G_ClearEnemy(copy);
	}

	if (!TIMER_Done(copy, "projectionFade"))
	{
		return qfalse;
	}
	TIMER_Set(copy, "projectionFade", 250);

	if (copy->health > 1)
	{
		copy->health--;
		copy->client->ps.stats[STAT_HEALTH] = copy->health;
		return qfalse;
	}
	SJE_ProjectionVanish(copy);
	return qtrue;
}

static qboolean SJE_ProjectionSpot(const gentity_t* self, const vec3_t fwd, const vec3_t right, const float dist,
	vec3_t spot)
{
	const vec3_t mins = { -15, -15, DEFAULT_MINS_2 };
	const vec3_t maxs = { 15, 15, DEFAULT_MAXS_2 };
	vec3_t start = { 0 }, eye = { 0 }, ends[5] = { 0 };
	trace_t tr = { 0 };

	VectorCopy(self->client->ps.origin, start);
	start[2] += 8; // off the floor a bit
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;

	VectorMA(start, dist, fwd, ends[0]); // in front, a little to the left
	VectorMA(ends[0], -8, right, ends[0]);
	VectorMA(start, dist * 0.5f, fwd, ends[1]); // half as far in front
	VectorMA(start, 48, right, ends[2]); // right
	VectorMA(start, -48, right, ends[3]); // left
	VectorMA(start, -48, fwd, ends[4]); // behind

	for (int i = 0; i < 5; i++)
	{
		vec3_t down = { 0 }, mid = { 0 };

		// a clear way there for a body
		trap->Trace(&tr, start, mins, maxs, ends[i], self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
		{
			continue;
		}

		// down onto the floor with the same box (no copy over a drop)
		VectorCopy(tr.endpos, spot);
		VectorCopy(spot, down);
		down[2] -= 128;
		trap->Trace(&tr, spot, mins, maxs, down, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue;
		}
		VectorCopy(tr.endpos, spot);

		// the body fits there (NPC clip too), and the caster can see the spot
		trap->Trace(&tr, spot, mins, maxs, spot, self->s.number, MASK_NPCSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			continue;
		}
		VectorCopy(spot, mid);
		mid[2] += 24;
		trap->Trace(&tr, eye, NULL, NULL, mid, self->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.fraction < 1.0f)
		{
			continue;
		}
		return qtrue;
	}
	return qfalse;
}

static void SJE_SpawnProjection(gentity_t* self)
{
	const int lvl = Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[FP_PROJECTION]);
	vec3_t angles = { 0, 0, 0 }, fwd = { 0 }, right = { 0 }, spot = { 0 };

	angles[YAW] = self->client->ps.viewangles[YAW];
	AngleVectors(angles, fwd, right, NULL);

	if (!SJE_ProjectionSpot(self, fwd, right, sjeProjectionDist[lvl], spot))
	{
		return; // no room
	}

	// one copy at a time
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* old = &g_entities[i];

		if (old->inuse && old->parent == self && old->health > 0 && G_IsForceProjection(old))
		{
			SJE_ProjectionVanish(old);
		}
	}

	gentity_t* spawner = G_Spawn();
	if (!spawner)
	{
		return;
	}
	G_SetOrigin(spawner, spot);
	VectorCopy(spot, spawner->s.origin);
	spawner->s.angles[YAW] = angles[YAW];
	spawner->NPC_type = G_NewString(sjeProjectionNpc[lvl]);
	spawner->count = 1; // NPC_Spawn_Do frees the spawner
	spawner->delay = 0;
	trap->LinkEntity((sharedEntity_t*)spawner);

	g_projectionCaster = self;
	gentity_t* copy = NPC_Spawn_Do(spawner);
	g_projectionCaster = NULL;

	if (!copy || !copy->client)
	{
		return;
	}

	copy->parent = self;
	copy->client->leader = self;
	SJE_ProjectionSide(copy);

	// his sabers and saber skill
	for (int s = 0; s < MAX_SABERS; s++)
	{
		if (self->client->saber[s].name[0])
		{
			WP_SaberParseParms(self->client->saber[s].name, &copy->client->saber[s]);
			if (s == 0)
			{
				copy->s.npcSaber1 = G_ModelIndex(va("@%s", self->client->saber[s].name));
			}
			else
			{
				copy->s.npcSaber2 = G_ModelIndex(va("@%s", self->client->saber[s].name));
			}
		}
	}
	copy->client->ps.fd.forcePowersKnown |= self->client->ps.fd.forcePowersKnown & (1 << FP_SABER_OFFENSE | 1 << FP_SABER_DEFENSE);
	copy->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE];
	copy->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE];
	copy->client->saberStylesKnown |= self->client->saberStylesKnown;

	// for the cgame: a copy (s.NPC_class CLASS_PROJECTION; the server's client->NPC_class stays CLASS_JEDI for the AI)
	// of client s.otherentityNum2, whose blade colours it draws (SJE_ProjectionThink keeps them set)
	copy->s.NPC_class = CLASS_PROJECTION;
	copy->s.otherentityNum2 = self->s.number;

	TIMER_Set(copy, "projectionFade", 250);
}

void ForceProjection(gentity_t* self)
{
	if (!self->client || self->NPC)
	{
		return;
	}
	if (self->client->ps.fd.forcePowersActive & 1 << FP_PROJECTION)
	{
		// pressed again: ends it once it has run 1 s (its copy then disintegrates, SJE_ProjectionThink)
		const int total = (2500 + 2500 * Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, self->client->ps.fd.forcePowerLevel[FP_PROJECTION]))
			* (bg_spForce ? 2 : 1);
		if (self->client->ps.fd.forcePowerDuration[FP_PROJECTION] - level.time < total - 1000)
		{
			WP_ForcePowerStop(self, FP_PROJECTION);
		}
		return;
	}
	if (!SJE_PowerReady(self, FP_PROJECTION) || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		return;
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		WP_ForcePowerStop(self, FP_RAGE);
	}

	WP_ForcePowerStart(self, FP_PROJECTION, 0);
	// nobody sees him while it lasts (DH): his entity only goes to his own client, bots skip him
	// (pass_standard_enemy_checks), NPCs can't target him (FL_NOTARGET); WP_ForcePowerStop undoes it
	self->r.svFlags |= SVF_SINGLECLIENT;
	self->r.singleClient = self->s.number;
	if (!PM_InKnockDown(&self->client->ps))
	{
		WP_PowerPose(self, FP_PROJECTION, BOTH_FORCE_ABSORB);
	}
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/projection.mp3"));
	self->flags |= FL_NOTARGET; // WP_ForcePowerStop takes it off

	SJE_SpawnProjection(self);

	// the NPCs that were after him lose him (G_ValidEnemy drops a FL_NOTARGET enemy too, this is at once)
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* npc = &g_entities[i];

		if (npc->inuse && npc->NPC && npc->client && npc->enemy == self)
		{
			G_ClearEnemy(npc);
		}
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DARK_STASIS (dark side, 2026-10-27): the repulse throw without the lift, and the rage sounds. Every enemy (players,
// bots, NPCs - saber users too) and every flying missile in an arc around the caster is held in stasis, drawn red
// (FLAG_DARKSTASIS); the caster's screen is tinted red while it lasts (cgame). Level 1 = 120 degrees in front, level 2
// = 180 degrees, level 3 = all round. Force Absorb soaks it up. As SJE SP / MD SP (ForceDarkStasis in wp_saber.cpp),
// with the MP stasis times.
// ------------------------------------------------------------------------------------------------------------------
static const int sjeDarkStasisTime[NUM_FORCE_POWER_LEVELS] = { 0, 2000, 3000, 4000 };	// SP 4/6/8 s
static const int sjeDarkStasisRadius[NUM_FORCE_POWER_LEVELS] = { 0, 512, 768, 1024 };
static const float sjeDarkStasisArc[NUM_FORCE_POWER_LEVELS] = { 1.0f, 0.5f, 0.0f, -1.1f };	// smallest dot with the flat view

static void SJE_DarkStasisOne(gentity_t* self, gentity_t* ent, const int lvl)
{
	if (!SJE_ValidEnemy(self, ent, FP_DARK_STASIS) || SJE_Absorbed(ent, FP_DARK_STASIS, lvl))
	{
		return;
	}
	SJE_Freeze(ent, sjeDarkStasisTime[lvl] * (bg_spForce ? 2 : 1));
	ent->client->ps.userInt3 |= 1 << FLAG_DARKSTASIS; // g_active.c clears it with the freeze
	if (d_slowmoaction.integer && G_SlowMoPlayer(self))
	{
		G_StartStasisEffect_FORCE_LEVEL_2(self, 0, 1000, 0.0f, 0); // (2026-12-16) SP ForceDarkStasis: he caught someone
	}
	G_PlayBoltedEffect(G_EffectIndex("force/rage2"), ent, "thoracic");
	if (ent->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(ent, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

void ForceDarkStasis(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DARK_STASIS) || self->client->ps.fd.forcePowersActive & 1 << FP_DARK_STASIS)
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_DARK_STASIS);
	const float radius = sjeDarkStasisRadius[lvl];
	const float minDot = sjeDarkStasisArc[lvl];
	const vec3_t flatAngles = { 0.0f, self->client->ps.viewangles[YAW], 0.0f };
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, viewFwd = { 0 }, fwd = { 0 };

	WP_ForcePowerStart(self, FP_DARK_STASIS, 0);

	BG_KeepStyleAnim(BOTH_FORCE_REPULSE); // SP: the same clip for every figure (Galen has a Repulse of his own)
	if (self->client->ps.fd.forcePowerLevel[FP_DARK_STASIS] == FORCE_LEVEL_1) // level 1 devide by 3
	{
		SJE_CastAnim(self, BOTH_FORCE_REPULSE, "sound/weapons/force/DarkStasis1.mp3", "force/drain_hand");
	}
	else if (self->client->ps.fd.forcePowerLevel[FP_DARK_STASIS] == FORCE_LEVEL_2) // level 2 devide by 3
	{
		SJE_CastAnim(self, BOTH_FORCE_REPULSE, "sound/weapons/force/DarkStasis2.mp3", "force/drain_hand");
	}
	else
	{
		SJE_CastAnim(self, BOTH_FORCE_REPULSE, "sound/weapons/force/DarkStasis3.mp3", "force/drain_hand");
	}
	BG_KeepStyleAnim(-1);

	G_PlayBoltedEffect(G_EffectIndex("force/drain_hand"), self, "*r_hand");
	if (!(self->client->ps.fd.forcePowersActive & (1 << FP_RAGE | 1 << FP_ABSORB)))
	{
		G_Sound(self, TRACK_CHANNEL_3, darkstasisLoopSound); // WP_ForcePowerStop mutes it
	}
	self->client->ps.saberMove = self->client->ps.saberBounceMove = LS_READY;
	self->client->ps.saberBlocked = BLOCKED_NONE;
	// no attacking until the throw is over (BG_SetAnimFinal keeps every other torso anim off it till then)
	if (self->client->ps.weaponTime < WP_HandTime(self, 1000))
	{
		self->client->ps.weaponTime = WP_HandTime(self, 1000);
	}
	if (self->client->ps.weaponTime < self->client->ps.torsoTimer)
	{
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
	}

	// the arc is around the caster, whatever way the view is pitched
	SJE_EyePoint(self, eye, viewFwd);
	AngleVectors(flatAngles, fwd, NULL, NULL);
	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t v = { 0 }, center = { 0 }, dir = { 0 };

		if (!ent->inuse || ent == self)
		{
			continue;
		}
		// the distance from the edge of its box
		for (int i = 0; i < 3; i++)
		{
			if (self->client->ps.origin[i] < ent->r.absmin[i])
			{
				v[i] = ent->r.absmin[i] - self->client->ps.origin[i];
			}
			else if (self->client->ps.origin[i] > ent->r.absmax[i])
			{
				v[i] = self->client->ps.origin[i] - ent->r.absmax[i];
			}
		}
		if (VectorLength(v) >= radius)
		{
			continue;
		}
		VectorAdd(ent->r.absmin, ent->r.absmax, center);
		VectorScale(center, 0.5f, center);
		VectorSubtract(center, self->client->ps.origin, dir);
		dir[2] = 0.0f;
		if (VectorNormalize(dir) > 0.0f && DotProduct(dir, fwd) < minDot)
		{
			continue; // outside the arc
		}
		if (ent->s.eType == ET_MISSILE)
		{
			// every flying missile but his own: held in the air (g_missile.c keeps its flight for later)
			if (ent->s.pos.trType != TR_STATIONARY && ent->r.ownerNum != self->s.number && SJE_ClearShot(self, ent))
			{
				G_StasisMissile(self, ent, viewFwd);
			}
			continue;
		}
		if (!ent->client || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		SJE_DarkStasisOne(self, ent, lvl);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DESTRUCTION / FP_BLAST: a force projectile (SP: rocket_proj with the concussion / repeater alt look)
// ------------------------------------------------------------------------------------------------------------------
static void SJE_FireForceProjectile(gentity_t* self, const qboolean blast)
{
	const int lvl = SJE_Level(self, blast ? FP_BLAST : FP_DESTRUCTION);
	vec3_t eye = { 0 }, fwd = { 0 };

	SJE_EyePoint(self, eye, fwd);
	VectorMA(eye, 16, fwd, eye);
	gentity_t* missile = CreateMissile(eye, fwd, blast ? 1200 * lvl : 600 + 600 * lvl, 10000, self, blast);

	missile->classname = "rocket_proj";
	missile->s.weapon = blast ? WP_REPEATER : WP_CONCUSSION;
	if (!blast)
	{
		// (2026-12-14) Force Destruction's missile carries SP's force projectile flag (wp_saber.cpp
		// ForceDestruction): the clients draw its own shot and impact by it (cg_ents.c, CG_MissileHitWall), not a
		// concussion shot's - whose impact wants a smoke effect missing in the assets ("invalid effect ID 0", 5 a
		// cast) - and the Jedi treat it as SP's do (w_saber.c). Blast stays without: MP draws it as a repeater shot
		missile->s.powerups |= 1 << PW_FORCE_PROJECTILE;
	}
	missile->mass = blast ? 20 : 10;
	if (blast)
	{
		VectorSet(missile->r.maxs, 1, 1, 1);
		missile->damage = 20 * lvl;
		missile->splashDamage = 20 * lvl;
		missile->splashRadius = 80 * (1 + lvl) / 2;
		missile->dflags = DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_REPEATER_ALT;
		missile->splashMethodOfDeath = MOD_REPEATER_ALT_SPLASH;
		missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	}
	else
	{
		VectorSet(missile->r.maxs, 3, 3, 3);
		missile->damage = 40 * (1 + lvl) / 2;
		missile->splashDamage = 30 * (1 + lvl) / 2;
		missile->splashRadius = 160 * (1 + lvl) / 2;
		if (bg_spForce)
		{
			// SP (wp_saber.c WP_FireDestruction): all the Force a player has goes into it
			const int damage = self->s.number < MAX_CLIENTS ? 100 * self->client->ps.fd.forcePower * lvl
				: 30 + 30 * Com_Clampi(0, 2, g_npcspskill.integer);

			missile->damage = damage * (1 + lvl) / 2;
			missile->splashDamage = 80 * (1 + lvl) / 2;
			missile->splashRadius = 260 * (1 + lvl) / 3;
		}
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_CONC;
		missile->splashMethodOfDeath = MOD_CONC;
		missile->clipmask = MASK_SHOT;
	}
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->bounceCount = 0;
}

void ForceDestruction(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DESTRUCTION))
	{
		return;
	}
	WP_PushCast(self, -1, "sound/weapons/force/destruct.mp3", "force/drain_hand"); // MD: MD SP's sound
	SJE_FireForceProjectile(self, qfalse); // (before he pays for it: with SP's numbers it goes by the Force he has)
	WP_ForcePowerStart(self, FP_DESTRUCTION, 0);
	self->client->ps.fd.forcePowerDebounce[FP_DESTRUCTION] = level.time + (bg_spForce ? self->client->ps.torsoTimer + 4000 : 3500);
}

static void ForceBlast(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_BLAST))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_BLAST, 0);
	WP_PushCast(self, -1, "sound/weapons/force/blast.wav", "force/invin");
	self->client->ps.fd.forcePowerDebounce[FP_BLAST] = level.time + (bg_spForce ? self->client->ps.torsoTimer + 1500 : 1500);
	SJE_FireForceProjectile(self, qtrue);
}

// ------------------------------------------------------------------------------------------------------------------
// FP_LIGHTNING_STRIKE: a lightning bolt into everything in a cone in front (128 / 256 / 512)
// ------------------------------------------------------------------------------------------------------------------
// SP: a droid only stands under power, the others take it like a blow, and who has a saber loses it over that
static void WP_Struck(gentity_t* self, gentity_t* ent, const vec3_t dir)
{
	playerState_t* ps = &ent->client->ps;
	const qboolean down = PM_InKnockDown(ps) || PM_CrouchAnim(ps->legsAnim) ? qtrue : qfalse;
	const qboolean stands = !down && ps->groundEntityNum != ENTITYNUM_NONE ? qtrue : qfalse;
	qboolean fett = qfalse;

	ps->electrifyTime = level.time + (ent->client->NPC_class == CLASS_VEHICLE ? 600 : 4000); // (a fighter spins out of control)
	if (ent->NPC)
	{
		TIMER_Set(ent, "stunned", 4000); // (SP: PW_STUNNED, he can't fire)
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_GALAKMECH: // his shield and his armor are gone
		ps->stats[STAT_ARMOR] = 0;
		ps->powerups[PW_GALAK_SHIELD] = 0;
		return;
	case CLASS_OBJECT:
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
	case CLASS_VEHICLE:
		return;
	case CLASS_BOBAFETT:
	case CLASS_MANDALORIAN:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
		fett = qtrue;
		Boba_FlyStop(ent);
		break;
	default:
		break;
	}
	if (ps->weapon == WP_SABER && !ps->saberInFlight && !BG_SabersOff(ps))
	{
		ps->saberHolstered = 2;
		WP_GripPutOut(ent, qtrue); // (an NPC lights it again, WP_ForcePowersUpdate)
		G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));
	}
	if (ent->health <= 50)
	{
		if (stands || !down && (fett || ps->weapon == WP_SABER))
		{
			G_Knockdown(ent, self, dir, 80, qfalse);
		}
	}
	else if (stands)
	{
		G_SetAnim(ent, NULL, SETANIM_TORSO, Q_irand(BOTH_PAIN2, BOTH_PAIN3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	Jetpack_Off(ent);
}

void ForceLightningStrike(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_LIGHTNING_STRIKE))
	{
		return;
	}
	const int lvl = SJE_Level(self, FP_LIGHTNING_STRIKE);
	const float radius = sjeStrikeRadius[lvl];
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 }, end = { 0 }, hand = { 0 }, bolt = { 0 };
	trace_t tr = { 0 };

	WP_ForcePowerStart(self, FP_LIGHTNING_STRIKE, 0);
	SJE_CastAnim(self, BOTH_FORCELIGHTNING, "sound/weapons/force/strike.wav", "force/strike_flare");
	if (bg_spForce)
	{
		self->client->ps.weaponTime = self->client->ps.torsoTimer;
	}
	self->client->ps.fd.forcePowerDebounce[FP_LIGHTNING_STRIKE] = level.time + (bg_spForce ? self->client->ps.torsoTimer + 500 : 1000);

	SJE_EyePoint(self, eye, fwd);
	// the bolt goes from his hand to the point under the crosshair (the eye's line, as the hits are found)
	VectorMA(eye, radius, fwd, end);
	trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
	SJE_HandPoint(self, hand);
	VectorSubtract(tr.endpos, hand, bolt);
	if (VectorNormalize(bolt) < 1.0f)
	{
		VectorCopy(fwd, bolt);
	}
	SJE_EffectDir("env/yellow_lightning", hand, bolt);

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t dir = { 0 };

		if (ent == self || !ent->inuse || !ent->takedamage)
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, eye, dir);
		if (VectorNormalize(dir) > radius || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		if (ent->client && !SJE_ValidEnemy(self, ent, FP_LIGHTNING_STRIKE))
		{
			continue;
		}
		{
			vec3_t back = { 0 };
			VectorScale(dir, -1.0f, back);
			SJE_EffectDir("tusken/hit", ent->r.currentOrigin, back);
		}
		if (ent->client)
		{
			if (SJE_Absorbed(ent, FP_LIGHTNING_STRIKE, lvl))
			{
				continue;
			}
			// a Jedi blocking with the saber facing the bolt parries it (SP)
			if (ent->client->ps.weapon == WP_SABER && !BG_SabersOff(&ent->client->ps)
				&& ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK
				&& InFront(self->client->ps.origin, ent->client->ps.origin, ent->client->ps.viewangles, 0.0f))
			{
				const int style = ent->client->ps.fd.saberAnimLevel;

				SJE_EffectDir("saber/fizz", ent->client->ps.origin, dir);
				G_SetAnim(ent, NULL, SETANIM_TORSO, style == SS_DUAL ? BOTH_P6_S6_T_ : style == SS_STAFF ? BOTH_P7_S7_T_
					: BOTH_P1_S1_T_, SETANIM_AFLAG_PACE, 0);
				ent->client->ps.weaponTime = Q_irand(300, 600);
				continue;
			}
			if (ent->client->ps.weapon == WP_SABER && (PM_SuperBreakLoseAnim(ent->client->ps.torsoAnim)
				|| PM_SuperBreakWinAnim(ent->client->ps.torsoAnim) || PM_SaberInSpecialAttack(ent->client->ps.torsoAnim)
				|| PM_InSpecialJump(ent->client->ps.torsoAnim)))
			{
				continue; // SP: it goes past him in a special move
			}
			WP_Struck(self, ent, dir);
		}
		G_Damage(ent, self, self, dir, ent->r.currentOrigin, sjeStrikeDamage[lvl], DAMAGE_DEATH_KNOCKBACK,
			MOD_FORCE_LIGHTNING);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_FEAR / FP_INSANITY / FP_BLINDING: one target under the crosshair (2048). NPCs lose their enemy for a while
// (fear and blinding: confused; insanity 3: fights for the caster's side), players are stunned shortly.
// ------------------------------------------------------------------------------------------------------------------
// is there anything at all before him, a wall or somebody
static qboolean WP_AnythingAhead(const gentity_t* self, const float range)
{
	trace_t tr = { 0 };
	vec3_t eye = { 0 }, fwd = { 0 }, end = { 0 };

	SJE_EyePoint(self, eye, fwd);
	VectorMA(eye, range, fwd, end);
	trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_OPAQUE | CONTENTS_BODY, qfalse, 0, 0);
	return tr.fraction < 1.0f && !tr.startsolid && !tr.allsolid ? qtrue : qfalse;
}

// SP: the one it gets to holds his head, msec longer than the clip goes
static void WP_FrightPose(gentity_t* ent, const int msec)
{
	G_SetAnim(ent, NULL, SETANIM_LEGS, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_NORMAL, 0);
	G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	ent->client->ps.torsoTimer += msec;
	ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
}

static void SJE_MindPower(gentity_t* self, const forcePowers_t fp)
{
	if (!SJE_PowerReady(self, fp))
	{
		return;
	}
	const int lvl = SJE_Level(self, fp);
	const char* fx = fp == FP_BLINDING ? "force/invin" : "force/drain_hand";
	// MD: insanity has no MD SP sound - the mind trick's
	const char* castSound = fp == FP_INSANITY ? "sound/weapons/force/distract.wav" : "sound/weapons/force/fear.mp3";
	gentity_t* target = SJE_SightTarget(self, 2048);

	if (!target && !WP_AnythingAhead(self, 2048))
	{
		return; // SP: nothing there, nothing happens
	}
	self->client->ps.fd.forcePowerDebounce[fp] = level.time + 1000;
	if (!target || !target->client || SJE_MindImmune(target) || !SJE_ValidEnemy(self, target, fp))
	{
		// nobody to work on. SP: the two others still cost their force, but only fear waves the hand, and that is free
		if (fp != FP_FEAR)
		{
			WP_ForcePowerStart(self, fp, 0);
			WP_MindTrickGesture(self, -1);
			return;
		}
		WP_MindTrickGesture(self, BOTH_MINDTRICK1);
		if (!target || !target->NPC)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/fearfail.mp3"));
		}
		return;
	}
	WP_ForcePowerStart(self, fp, 0);
	WP_MindTrickGesture(self, BOTH_MINDTRICK1);
	G_Sound(self, CHAN_BODY, G_SoundIndex(castSound));
	G_PlayBoltedEffect(G_EffectIndex(fx), target, "cranium");

	if (SJE_Absorbed(target, fp, lvl))
	{
		return;
	}
	if (target->s.eType == ET_NPC && target->NPC)
	{
		// Jedi resist (SP CanBeFeared: almost always at level 1, rarely at 3)
		if (target->client->ps.weapon == WP_SABER && Q_irand(0, lvl == FORCE_LEVEL_3 ? 1 : lvl == FORCE_LEVEL_2 ? 20 : 1000))
		{
			npc_jedi_play_confusion_sound(target);
			return;
		}
		if (fp == FP_INSANITY && lvl == FORCE_LEVEL_3 && !target->NPC->charmedTime
			&& (int)target->client->playerTeam != G_MissionSideTeam())
		{
			// dark charm: fights on the caster's side for a while (as mind trick's charm; G_CheckCharmed reverts it)
			target->genericValue1 = target->client->playerTeam;
			target->genericValue2 = target->client->enemyTeam;
			target->genericValue3 = target->s.teamowner;
			target->client->playerTeam = G_MissionSideTeam(); // (NPCTEAM_PLAYER outside the missions)
			target->client->enemyTeam = G_MissionSideEnemy();
			target->s.teamowner = G_MissionSideTeam();
			target->NPC->charmedTime = level.time + (bg_spForce ? mindTrickTimeSP : mindTrickTime)[lvl];
			G_ClearEnemy(target);
			WP_FrightPose(target, 200);
			return;
		}
		target->NPC->confusionTime = level.time + (bg_spForce ? mindTrickTimeSP : mindTrickTime)[lvl];
		if (target->enemy)
		{
			G_ClearEnemy(target);
		}
		// (the two others hold him as long as they work)
		WP_FrightPose(target, fp == FP_FEAR ? 200 : (bg_spForce ? mindTrickTimeSP : mindTrickTime)[lvl]);
		if (fp == FP_FEAR)
		{
			G_AddVoiceEvent(target, Q_irand(EV_GIVEUP1, EV_GIVEUP4), 2000);
		}
		else
		{
			NPC_PlayConfusionSound(target);
		}
		return;
	}
	// players (and bots): a short stun
	SJE_PlayerStun(target, sjePlayerStunTime[lvl], fp == FP_FEAR ? BOTH_COWER1 : BOTH_SONICPAIN_HOLD);
}

void ForceFear(gentity_t* self)
{
	SJE_MindPower(self, FP_FEAR);
}

static void ForceInsanity(gentity_t* self)
{
	SJE_MindPower(self, FP_INSANITY);
}

static void ForceBlinding(gentity_t* self)
{
	SJE_MindPower(self, FP_BLINDING);
}

// ------------------------------------------------------------------------------------------------------------------
// FP_DEADLYSIGHT: for a short time everyone the caster looks at (cone, in sight) takes damage
// ------------------------------------------------------------------------------------------------------------------
static void ForceDeadlySight(gentity_t* self)
{
	if (!SJE_PowerReady(self, FP_DEADLYSIGHT))
	{
		return;
	}
	WP_ForcePowerStart(self, FP_DEADLYSIGHT, 0);
	self->client->deadlySightNextTick = level.time;
	if (!PM_InKnockDown(&self->client->ps))
	{
		// SP: with the whole body at level 1, at level 3 his hand is busy until the pose is over
		const int lvl = SJE_Level(self, FP_DEADLYSIGHT);

		if (lvl < FORCE_LEVEL_2 && self->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorClear(self->client->ps.velocity);
		}
		G_SetAnim(self, NULL, lvl < FORCE_LEVEL_2 ? SETANIM_BOTH : SETANIM_TORSO, BOTH_FORCE_DRAIN_HOLD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		if (lvl > FORCE_LEVEL_2)
		{
			self->client->ps.weaponTime = self->client->ps.torsoTimer;
		}
	}
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/rageloop.wav"));
	self->client->ps.fd.forcePowerDebounce[FP_DEADLYSIGHT] = level.time + (bg_spForce ? self->client->ps.torsoTimer + 5000 : 5000);
	G_PlayBoltedEffect(G_EffectIndex("force/rage2"), self, "cranium");
	// (its loop sound: g_active.c G_SetClientSound)
}

static void SJE_DeadlySightRun(gentity_t* self)
{
	static const int tick[NUM_FORCE_POWER_LEVELS] = { 0, 250, 200, 150 };
	static const int radius[NUM_FORCE_POWER_LEVELS] = { 0, 1024, 1536, 2048 };
	static const int damage[NUM_FORCE_POWER_LEVELS] = { 0, 2, 4, 6 };
	const int lvl = SJE_Level(self, FP_DEADLYSIGHT);

	if (self->client->deadlySightNextTick > level.time)
	{
		return;
	}
	self->client->deadlySightNextTick = level.time + tick[lvl];

	vec3_t eye = { 0 }, fwd = { 0 };
	SJE_EyePoint(self, eye, fwd);
	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		vec3_t dir = { 0 };

		if (!SJE_ValidEnemy(self, ent, FP_DEADLYSIGHT))
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, eye, dir);
		if (VectorNormalize(dir) > radius[lvl] || DotProduct(dir, fwd) < 0.5f || !SJE_ClearShot(self, ent))
		{
			continue;
		}
		G_Damage(ent, self, self, NULL, ent->client->ps.origin, damage[lvl], DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
		G_PlayBoltedEffect(G_EffectIndex("volumetric/black_smoke"), ent, "cranium");
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_GRASP: hold someone (L1 in place, L2 lifted, L3 carried in front) without hurting him, while the key is held.
// L3 or a saber user: the weapon goes off. Uses MP grip's float movement, not its choke.
// ------------------------------------------------------------------------------------------------------------------
// his arm stays out while he holds someone. 2026-12-22: while his saber is thrown too, as in single player - its pull pose
// (bg_saber.c PM_WeaponLightsaber) leaves a force pose alone as long as that has 300 ms or more to go
static void SJE_GraspPose(gentity_t* self)
{
	playerState_t* ps = &self->client->ps;
	const qboolean thrown = ps->weapon == WP_SABER && ps->saberInFlight ? qtrue : qfalse;
	// (his own game runs ahead of this timer on a slow line, and his arm must not come down there)
	const int left = MD_GraspAnim(ps->torsoAnim) == MD_GRASP_START && !thrown ? 100 : 350;

	if (BG_UnstyleAnim(ps->torsoAnim) != BOTH_FORCEGRIP_HOLD || ps->torsoTimer < left)
	{
		WP_ForcePoseAnim(self, BG_GraspPose(ps, G_EntAnims(self), left), 0);
		if (MD_GraspAnim(ps->torsoAnim) == MD_GRASP_START)
		{
			return; // (2026-12-27: the arm comes up first where he has clips of his own for that; the hold follows)
		}
		ps->torsoTimer = 450;
		if (ps->legsAnim == ps->torsoAnim)
		{
			ps->legsTimer = ps->torsoTimer;
		}
	}
}

// every squeeze costs 3 points, in MP once a second; in SP the next one comes sooner at level 3, and sooner for a player
static void WP_Squeezed(gentity_t* self, const forcePowers_t power, const int victim)
{
	WP_ForcePowerDrain(&self->client->ps, power, 3);
	self->client->ps.fd.forcePowerDebounce[power] = level.time + (!bg_spForce ? 1000 : victim < MAX_CLIENTS ? Q_irand(100, 600)
		: self->client->ps.fd.forcePowerLevel[power] > FORCE_LEVEL_2 ? Q_irand(150, 750) : Q_irand(250, 1000));
}

// SP holds him from the hand he stretches out to the hanging one's head. The server knows no bones, so these are the heights of SP's
// clips: the hand a little above his eyes (the grasp's below them), the head a little lower than on who stands
static void WP_HoldPoints(const gentity_t* self, const gentity_t* held, vec3_t hand, vec3_t head)
{
	VectorCopy(self->client->ps.origin, hand);
	hand[2] += self->client->ps.viewheight + (self->client->graspEntityNum == held->s.number + 1 ? -5 : 5);
	VectorCopy(held->client->ps.origin, head);
	head[2] += held->client->ps.viewheight - 4;
}

// SP: at level 2 or 3 he lets go when a wall comes between his hand and the other one's head (nobody who only walks between them
// counts), at level 2 also when he looks away or the other one is too far off
static qboolean WP_LosesHoldSP(const gentity_t* self, const gentity_t* held, const int lvl)
{
	vec3_t hand = { 0 }, head = { 0 };
	trace_t tr = { 0 };

	if (lvl < FORCE_LEVEL_2)
	{
		return qfalse;
	}
	WP_HoldPoints(self, held, hand, head);
	if (lvl < FORCE_LEVEL_3 && (Distance(hand, head) > MAX_GRIP_DISTANCE
		|| !InFront(held->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.3f)))
	{
		return qtrue;
	}
	trap->Trace(&tr, hand, NULL, NULL, head, ENTITYNUM_NONE, MASK_OPAQUE | CONTENTS_SOLID, qfalse, 0, 0);
	return tr.startsolid || tr.allsolid || tr.fraction < 1.0f ? qtrue : qfalse;
}

// SP: level 2 holds him up (48 units above where he was), level 3 carries him 128 to 256 units before the hand along with the view
static void WP_CarrySP(const gentity_t* self, gentity_t* held, const int lvl, const float lift_z)
{
	playerState_t* held_ps = &held->client->ps;
	vec3_t angles = { 0 }, dir = { 0 }, hand = { 0 }, head = { 0 }, move = { 0 };

	held_ps->forceGripChangeMovetype = PM_FLOAT;
	if (lvl < FORCE_LEVEL_3 || held->message || held->flags & FL_NO_KNOCKBACK) // (message: he carries a key)
	{
		VectorSet(held_ps->velocity, 0, 0, lift_z - held_ps->origin[2]);
		return;
	}
	WP_HoldPoints(self, held, hand, head);
	VectorCopy(self->client->ps.viewangles, angles);
	angles[PITCH] -= 10;
	AngleVectors(angles, dir, NULL, NULL);
	VectorMA(hand, Com_Clamp(128, 256, Distance(hand, head)), dir, move);
	VectorSubtract(move, head, move);
	if (held->s.number >= MAX_CLIENTS)
	{
		// (a player is not thrown around like an NPC)
		const float dist = VectorNormalize(move) / 3.0f;

		VectorScale(move, dist < 2.0f ? 0.0f : dist * dist, move);
	}
	VectorCopy(move, held_ps->velocity);
}

// SP: let go, he flies on, but not too fast, and gets his breath back for half a second a level (with a saber sooner)
static void WP_LetGoSP(const int lvl, playerState_t* held)
{
	const float speed = VectorLength(held->velocity);

	if (speed > 500 && lvl > FORCE_LEVEL_1)
	{
		VectorScale(held->velocity, 500 / speed, held->velocity);
	}
	if (held->fd.forceGripBeingGripped > level.time)
	{
		held->fd.forceGripBeingGripped = level.time + lvl * (held->weapon == WP_SABER ? 200 : 500);
	}
}

static void ForceGrasp(gentity_t* self)
{
	const qboolean sp = bg_spForce || self->s.number >= MAX_CLIENTS ? qtrue : qfalse;

	if (self->client->graspEntityNum || !SJE_PowerReady(self, FP_GRASP) || sp && self->client->ps.weaponTime > 0
		|| sp && self->client->ps.fd.forcePower < 26)
	{
		return;
	}
	if (self->client->ps.weaponTime <= 0)
	{
		WP_ReachesOut(self, FP_GRASP);
	}
	const int lvl = SJE_Level(self, FP_GRASP);
	gentity_t* target = WP_HoldsEnemySP(self, MAX_GRIP_DISTANCE);
	if (!target)
	{
		target = SJE_SightTarget(self, MAX_GRIP_DISTANCE);
	}

	if (!target || !target->client || target->health <= 0)
	{
		// no one living in sight: a cut-off body part or a dead body near his aim (DH 2026-12-03, as single player 81b7b11)
		vec3_t eye = { 0 }, fwd = { 0 };
		gentity_t* near_ent = NULL;
		SJE_EyePoint(self, eye, fwd);
		near_ent = WP_GripFindNearMP(self, eye, fwd);
		if (near_ent)
		{
			WP_ForcePowerStart(self, FP_GRASP, bg_spForce ? 10 : 0);
			self->client->graspEntityNum = near_ent->s.number + 1;
			self->client->graspTargetSpawn = near_ent->client ? near_ent->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
			self->client->graspStartTime = level.time;
			self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
			if (!near_ent->client)
			{
				near_ent->genericValue3 = 0; // (DoGripLimbMP: the first frame of the hold)
			}
			G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));
			return;
		}
		near_ent = WP_GripTakeThingMP(self, eye, fwd);
		if (near_ent)
		{
			// nor a part or a body: a thing near his aim (DH 2026-12-08)
			WP_ForcePowerStart(self, FP_GRASP, bg_spForce ? 10 : 0);
			self->client->graspEntityNum = near_ent->s.number + 1;
			self->client->graspTargetSpawn = 0;
			self->client->graspStartTime = level.time;
			self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + 1000;
			G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));
			return;
		}
	}
	if (!target || !target->client || !SJE_ValidEnemy(self, target, FP_GRASP) || (WP_HeldAsSP(target)
		? WP_WardsOffHoldSP(self, target, FP_GRASP)
		: SJE_MindImmune(target) && !G_BeastMayBeHeld(target, lvl) || SJE_Absorbed(target, FP_GRASP, lvl)))
	{
		return;
	}
	if (!WP_HeldAsSP(target) && target->client->ps.weapon == WP_SABER && !BG_SabersOff(&target->client->ps)
		&& target->client->ps.fd.forcePowerLevel[FP_PUSH] > lvl)
	{
		// a stronger Jedi pushes it away (as SP: his push against our grasp, WP_GetsFreeSP)
		G_Sound(target, CHAN_AUTO, G_SoundIndex("sound/weapons/force/absorbhit.mp3"));
		return;
	}
	WP_DropProtectionSP(self);
	WP_ForcePowerStart(self, FP_GRASP, bg_spForce ? 10 : 0);
	self->client->graspEntityNum = target->s.number + 1;
	self->client->graspTargetSpawn = target->client ? target->client->ps.persistant[PERS_SPAWN_COUNT] + 1 : 0;
	WP_ForceArcGrab(self, target, FP_GRASP); // level 3: the others in the arc too
	self->client->graspStartTime = level.time;
	self->client->graspLiftZ = target->client->ps.origin[2] + 48;
	self->client->ps.fd.forcePowerDebounce[FP_GRASP] = level.time + (bg_spForce && lvl < FORCE_LEVEL_2 ? 250 : 1000);
	G_EntitySound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_grasp.mp3"));

	if (bg_spForce)
	{
		WP_HeldDropsGun(self, target, FP_GRASP);
	}
	if (lvl >= FORCE_LEVEL_3 || target->client->ps.weapon == WP_SABER)
	{
		if (target->client->ps.weapon == WP_SABER && !BG_SabersOff(&target->client->ps))
		{
			target->client->ps.saberHolstered = 2;
			WP_GripPutOut(target, qtrue);
			G_Sound(target, CHAN_WEAPON, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));
		}
	}
	if (target->s.eType == ET_NPC)
	{
		G_AddVoiceEvent(target, Q_irand(EV_PUSHED1, EV_PUSHED3), 2000);
	}
}

static void SJE_GraspRelease(gentity_t* self)
{
	WP_ForceArcRelease(self); // the level 3 arc's others go too
	if (self->client->graspEntityNum)
	{
		gentity_t* target = &g_entities[self->client->graspEntityNum - 1];
		if (target->inuse && target->client)
		{
			target->client->ps.forceGripChangeMovetype = PM_NORMAL;
			if (bg_spForce)
			{
				WP_LetGoSP(SJE_Level(self, FP_GRASP), &target->client->ps);
			}
			else
			{
				target->client->ps.fd.forceGripBeingGripped = 0;
			}
			if (VectorLength(target->client->ps.velocity) > 500)
			{
				VectorNormalize(target->client->ps.velocity);
				VectorScale(target->client->ps.velocity, 500, target->client->ps.velocity);
			}
			WP_LetGo(target, SJE_Level(self, FP_GRASP));
		}
		else if (!G_ThingGripEnd(target, self)) // a held thing flies on (DH 2026-12-08)
		{
			G_LimbDropMP(target); // a held part flies on (DH 2026-12-03)
		}
	}
	self->client->graspEntityNum = 0;
	WP_GripReleaseAnim(self);
}

// SP: an NPC does not think as long as he is held
static void WP_HeldStopsThinking(const gentity_t* held)
{
	if (held->NPC && !(held->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
	{
		held->NPC->nextBStateThink = level.time + 2000;
	}
}

// as SP: a player who is held looks at who holds him and has him as his enemy, an NPC is turned to face him from level 2 on
static void WP_LooksAtHolder(gentity_t* held, gentity_t* holder, const int lvl)
{
	vec3_t angles = { 0 }, dir = { 0 };

	if (held->s.number < MAX_CLIENTS && holder->NPC)
	{
		held->enemy = holder;
	}
	WP_LookAtFoe(held, holder);
	WP_HeldStopsThinking(held);
	if (!held->NPC || lvl < FORCE_LEVEL_2)
	{
		return;
	}
	VectorCopy(holder->client->ps.viewangles, angles);
	angles[PITCH] -= 10;
	AngleVectors(angles, dir, NULL, NULL);
	vectoangles(dir, angles);
	held->NPC->desiredYaw = AngleNormalize180(angles[YAW] + 180);
	held->NPC->desiredPitch = -angles[PITCH];
	SaveNPCGlobals();
	SetNPCGlobals(held);
	NPC_UpdateAngles(qtrue, qtrue);
	held->NPC->last_ucmd.angles[PITCH] = NPCS.ucmd.angles[PITCH];
	held->NPC->last_ucmd.angles[YAW] = NPCS.ucmd.angles[YAW];
	held->NPC->last_ucmd.angles[ROLL] = NPCS.ucmd.angles[ROLL];
	RestoreNPCGlobals();
}

// SP: whom he can't hold on to: one who flies about fast, the Fetts, who fly away at one squeeze in four, or who pushes himself free
static qboolean WP_GetsFreeSP(gentity_t* self, gentity_t* held, const forcePowers_t power)
{
	playerState_t* held_ps = &held->client->ps;

	if (held->NPC && self->client->ps.fd.forcePowerDebounce[power] < level.time && !Q_irand(0, 3)
		&& (held->client->NPC_class == CLASS_BOBAFETT || held->client->NPC_class == CLASS_MANDALORIAN
			|| held->client->NPC_class == CLASS_JANGO || held->client->NPC_class == CLASS_JANGODUAL
			|| held->client->NPC_class == CLASS_ROCKETTROOPER))
	{
		WP_ForcePowerStop(self, power);
		held_ps->fd.forceGripBeingGripped = 0;
		held_ps->velocity[2] = 250;
		G_AddEvent(held, EV_JUMP, 0);
		JET_FlyStart(held);
		return qtrue;
	}
	if (held->client->moveType == MT_FLYSWIM && VectorLength(held_ps->velocity) > 300)
	{
		WP_ForcePowerStop(self, power);
		return qtrue;
	}
	return WP_PushesFreeSP(self, held, power);
}

// SP: "boss" Kyle doesn't hold a man for long, one squeeze in three he tosses him aside
static qboolean WP_KyleToss(gentity_t* self, gentity_t* held, const forcePowers_t power)
{
	vec3_t right = { 0 };

	if (!self->NPC || self->client->NPC_class != CLASS_KYLE || !(self->spawnflags & 1) || held->health < 1 || Q_irand(0, 2))
	{
		return qfalse;
	}
	const qboolean left = Q_irand(0, 1) ? qtrue : qfalse;

	AngleVectors(self->client->ps.viewangles, NULL, right, NULL);
	TIMER_Set(self, power == FP_GRIP ? "gripping" : "grasping", -level.time);
	WP_ForcePowerStop(self, power);
	self->client->ps.forceHandExtend = HANDEXTEND_NONE; // (the hand that held him goes on in the toss)
	G_SetAnim(self, NULL, SETANIM_BOTH, left ? BOTH_TOSS1 : BOTH_TOSS2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	VectorScale(right, left ? -1500.0f : 1500.0f, held->client->ps.velocity);
	G_Knockdown(held, self, right, 500, qfalse);
	// and stands there for a couple of seconds
	self->client->ps.weaponTime = self->client->ps.torsoTimer + 2000;
	self->painDebounceTime = level.time + self->client->ps.weaponTime;
	VectorClear(self->client->ps.velocity);
	return qtrue;
}

static void SJE_GraspRun(gentity_t* self, const usercmd_t* cmd)
{
	const int lvl = SJE_Level(self, FP_GRASP);
	const qboolean sp = bg_spForce || self->s.number >= MAX_CLIENTS ? qtrue : qfalse;
	// SP: at level 1 it lasts five seconds, whether he holds the key or not, and his arm comes down again after the first moments
	const qboolean by_itself = sp && lvl < FORCE_LEVEL_2 ? qtrue : qfalse;
	const qboolean let_go = !by_itself && (!(cmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_GRASP)
		? qtrue : qfalse;
	gentity_t* target = self->client->graspEntityNum ? &g_entities[self->client->graspEntityNum - 1] : NULL;
	vec3_t eye = { 0 }, fwd = { 0 }, to = { 0 };

	if (target && self->client->graspTargetSpawn && target->client
		&& target->client->ps.persistant[PERS_SPAWN_COUNT] + 1 != self->client->graspTargetSpawn)
	{
		// DH 2026-12-04: the one he holds has respawned (taken dead, or died in the hold): the hold ends. It went over
		// to the living player - the body he held stays behind as a copy -, who was held without being aimed at.
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	if (target && (G_LimbIsPartMP(target) || (target->client && target->health <= 0) || (!target->client && G_ThingInHand(self, target))))
	{
		// a cut-off body part or a dead body (DH 2026-12-03), a thing (DH 2026-12-08): held as Force Grip holds it, while
		// the key is held
		if (self->s.number >= MAX_CLIENTS || self->r.svFlags & SVF_BOT)
		{
			// DH 2026-12-04: players only (as Force Grip's corpse branch, DoGripAction): an NPC or bot whose living
			// target died in his Grasp lets it go
			WP_ForcePowerStop(self, FP_GRASP);
			return;
		}
		WP_ForceArcRelease(self); // (DH 2026-12-04: the level 3 arc's others go - the one they were caught with has died or
		// been cut; they floated stiff until he let go, and level 3 has no time limit)
		if (let_go || self->client->ps.fd.forcePower < 1
			|| lvl == FORCE_LEVEL_1 && level.time - self->client->graspStartTime > 5000)
		{
			WP_ForcePowerStop(self, FP_GRASP);
			return;
		}
		if (self->client->ps.fd.forcePowerDebounce[FP_GRASP] < level.time)
		{
			WP_Squeezed(self, FP_GRASP, target->s.number);
		}
		if (!by_itself || MD_GraspAnim(self->client->ps.torsoAnim))
		{
			SJE_GraspPose(self);
		}
		if (sp)
		{
			WP_HoldKeepsBusy(self, cmd, lvl);
		}
		if (G_LimbIsPartMP(target))
		{
			DoGripLimbMP(self, target, FP_GRASP);
		}
		else if (!target->client)
		{
			DoGripThingMP(self, target, FP_GRASP);
		}
		else if (G_CorpsePushable(target))
		{
			DoGripCorpse(self, target, FP_GRASP);
		}
		else
		{
			WP_ForcePowerStop(self, FP_GRASP);
		}
		return;
	}
	if (!target || !target->client || let_go
		|| !SJE_ValidEnemy(self, target, FP_GRASP) || self->client->ps.fd.forcePower < 1
		|| lvl == FORCE_LEVEL_1 && level.time - self->client->graspStartTime > 5000)
	{
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	SJE_EyePoint(self, eye, fwd);
	VectorSubtract(target->client->ps.origin, self->client->ps.origin, to);
	if (bg_spForce ? WP_LosesHoldSP(self, target, lvl)
		|| lvl < FORCE_LEVEL_2 && target->client->ps.groundEntityNum == ENTITYNUM_NONE && target->client->moveType != MT_FLYSWIM
		: VectorLength(to) > MAX_GRIP_DISTANCE || !SJE_ClearShot(self, target)
		|| lvl < FORCE_LEVEL_3 && !InFront(target->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.3f))
	{
		WP_ForcePowerStop(self, FP_GRASP);
		return;
	}
	if (bg_spForce && !WP_GraspDroid(self, target) && WP_GetsFreeSP(self, target, FP_GRASP))
	{
		return;
	}
	if (sp && (PM_SaberInAttack(self->client->ps.saberMove) || PM_SaberInStart(self->client->ps.saberMove)))
	{
		WP_ForcePowerStop(self, FP_GRASP); // (SP: he strikes, and lets go of him)
		return;
	}
	if (WP_HeldAsSP(target)
		&& !WP_AbsorbConversion(target, target->client->ps.fd.forcePowerLevel[FP_ABSORB], FP_GRASP, lvl, forcePowerNeeded[lvl][FP_GRASP]))
	{
		WP_ForcePowerStop(self, FP_GRASP); // (an Absorb at least as strong that runs now)
		return;
	}
	if (self->client->ps.fd.forcePowerDebounce[FP_GRASP] < level.time)
	{
		WP_Squeezed(self, FP_GRASP, target->s.number);
		if (WP_KyleToss(self, target, FP_GRASP))
		{
			return;
		}
	}
	if (!by_itself || MD_GraspAnim(self->client->ps.torsoAnim))
	{
		SJE_GraspPose(self);
	}
	WP_HoldKeepsBusy(self, cmd, lvl);

	if (G_ForceBeast(target))
	{// (2026-12-30) as the grip: held where he stands (g_forcebeast.c)
		if (!G_BeastHeld(self, target, lvl, qfalse))
		{
			WP_ForcePowerStop(self, FP_GRASP);
		}
		return;
	}

	Jetpack_Off(target);
	WP_LooksAtHolder(target, self, lvl);
	WP_ForceArcHold(self, FP_GRASP); // the level 3 arc's others
	target->client->ps.fd.forceGripBeingGripped = level.time + 1000;
	target->client->ps.otherKiller = self->s.number;
	target->client->ps.otherKillerTime = level.time + 5000;
	target->client->ps.otherKillerDebounceTime = level.time + 100;
	if (target->client->ps.weaponTime < 300)
	{
		target->client->ps.weaponTime = 300;
	}
	// BOTH_CHOKE4 over and over while held (Jace 2026-10-29; was BOTH_PULLED_INAIR_F at levels 2 / 3)
	WP_GraspChokeAnim(self, target, lvl > FORCE_LEVEL_1 ? SETANIM_BOTH : SETANIM_TORSO);
	if (lvl == FORCE_LEVEL_1)
	{
		return; // held where he is (grip 1's movement)
	}
	if (bg_spForce)
	{
		WP_CarrySP(self, target, lvl, self->client->graspLiftZ);
		return;
	}
	target->client->ps.forceGripChangeMovetype = PM_FLOAT;
	if (target->client->ps.forceGripMoveInterval < level.time)
	{
		vec3_t goal = { 0 }, vel = { 0 };

		if (lvl == FORCE_LEVEL_2)
		{
			VectorCopy(target->client->ps.origin, goal);
			goal[2] = self->client->graspLiftZ; // lifted up, as high as in SP (2026-12-23: 48 above where he just was, so it was 160)
		}
		else
		{
			// carried in front of the caster (SP: 128..256 units along the view, aimed a bit low)
			const float dist = Com_Clamp(128.0f, 256.0f, VectorLength(to));
			VectorMA(eye, dist, fwd, goal);
		}
		VectorSubtract(goal, target->client->ps.origin, vel);
		const float len = VectorNormalize(vel);
		VectorScale(vel, len < 16 ? 8 : len < 64 ? 128 : len < 128 ? 256 : 512, target->client->ps.velocity);
		target->client->ps.forceGripMoveInterval = level.time + 300;
	}
}

// ------------------------------------------------------------------------------------------------------------------
// FP_REPULSE: charge while the key is held (no moving), push everyone around away on release. The longer the charge,
// the harder (SP: > 0.5 s level 1, > 1.25 s level 2, > 2.5 s level 3 damage).
// ------------------------------------------------------------------------------------------------------------------
// The release (DH 2026-10-12, as The Force Unleashed): the throw anim starts at once, the blast (sound, effect, shake, the
// push) comes at its throw frame - the hands fly apart at frame 11 of BOTH_FORCE_REPULSE (_humanoid.gla) - and its strength
// follows the charge time (a tap is the weakest, a full g_repulseMaxCharge charge the strongest). The saber goes out
// while charging and comes back on after the throw if it was on (players, bots, NPCs).
#define REPULSE_THROW_ANIM	BOTH_FORCE_REPULSE
#define REPULSE_HOVER_AFTER_BLAST	175 // ms he still floats after the blast (SJE_RepulseRelease)
#define REPULSE_THROW_FRAME	11

static void ForceRepulse(gentity_t* self)
{
	if (self->client->repulseChargeStart || !SJE_PowerReady(self, FP_REPULSE)
		|| bg_spForce && self->client->ps.fd.forcePower < 40)
	{
		return;
	}
	WP_DropProtectionSP(self);
	WP_ForcePowerStart(self, FP_REPULSE, bg_spForce ? 1 : 0); // (SP: the blast costs, not the start)
	self->client->repulseChargeStart = level.time;
	if (bg_spForce)
	{
		// (2026-12-27) as SP (WP_ForcePowersUpdate): untouchable until two seconds after the pose he starts with, also if he
		// lets go at once
		self->client->ps.powerups[PW_INVINCIBLE] = level.time + BG_AnimLength(self->localAnimIndex, BOTH_FORCE_PROTECT_FAST) + 2000;
	}
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsecharge.mp3")); // as SP; the charge loop: g_active.c G_SetClientSound

	// the saber goes out (its normal off sound) while charging
	self->client->repulseRelightTime = 0;
	self->client->repulseSaberHolster = -1;
	if (self->client->ps.weapon == WP_SABER && self->client->ps.saberHolstered != 2 && !self->client->ps.saberInFlight)
	{
		self->client->repulseSaberHolster = self->client->ps.saberHolstered;
		self->client->ps.saberHolstered = 2;
		if (self->client->saber[0].soundOff)
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[0].soundOff);
		}
		if (self->client->saber[1].soundOff && self->client->saber[1].model[0])
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[1].soundOff);
		}
	}
}

// 0 (a tap) .. 1 (a full g_repulseMaxCharge charge)
static float SJE_RepulseChargeFrac(const int chargeTime)
{
	return Com_Clamp(0.0f, 1.0f, chargeTime / (Com_Clamp(1.5f, 4.0f, g_repulseMaxCharge.value) * 1000.0f));
}

// the release: the throw anim now, the blast at its throw frame, the saber back on when the anim is over
static void SJE_RepulseRelease(gentity_t* self, const int chargeTime)
{
	int throwDelay = 0, animLength = 0;

	// floating (the charge lifted him): the whole body throws
	G_SetAnim(self, NULL, self->client->ps.groundEntityNum == ENTITYNUM_NONE ? SETANIM_BOTH : SETANIM_TORSO, REPULSE_THROW_ANIM,
		SJE_FP_STUN_BOTH_FLAGS, 0);
	if (self->localAnimIndex >= 0 && self->localAnimIndex < MAX_ANIM_FILES && G_EntAnims(self)
		&& G_EntAnims(self)[REPULSE_THROW_ANIM].numFrames > REPULSE_THROW_FRAME)
	{
		const animation_t* anim = &G_EntAnims(self)[REPULSE_THROW_ANIM];
		throwDelay = abs(anim->frameLerp) * REPULSE_THROW_FRAME;
		animLength = abs(anim->frameLerp) * anim->numFrames;
	}
	self->client->ps.weaponTime = throwDelay + 100 > 650 ? throwDelay + 100 : 650;
	self->client->repulseBlastTime = level.time + (throwDelay > 0 ? throwDelay : 1);
	self->client->repulseBlastCharge = chargeTime;
	self->client->repulseRelightTime = level.time + (animLength > throwDelay ? animLength : throwDelay + 1);
	// he floats on through the throw and comes down a moment after the blast (DH 2026-10-13, as The Force Unleashed 2;
	// never longer than 1.5 s): SJE_SPPowerStop keeps the networked FP_REPULSE bit on, so pmove (PM_RepulseHover) and
	// the client's prediction keep him up, SJE_RepulsePending ends it
	self->client->repulseHoverEnd = (throwDelay < 1325 ? self->client->repulseBlastTime : level.time + 1325) + REPULSE_HOVER_AFTER_BLAST;
}

static void SJE_RepulseThrow(gentity_t* self, const int chargeTime);

// per frame (WP_ForcePowersUpdate): the blast at the throw frame, then the saber back on
static void SJE_RepulsePending(gentity_t* self)
{
	gclient_t* client = self->client;

	// released: the float through the throw ends a moment after the blast, at once when dead or knocked down
	if (client->repulseHoverEnd && (level.time >= client->repulseHoverEnd || self->health <= 0
		|| client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN))
	{
		client->repulseHoverEnd = 0;
		if (!client->repulseChargeStart)
		{
			client->ps.fd.forcePowersActive &= ~(1 << FP_REPULSE);
		}
	}
	if (self->health <= 0)
	{
		client->repulseBlastTime = client->repulseRelightTime = 0;
		return;
	}
	if (client->repulseBlastTime && level.time >= client->repulseBlastTime)
	{
		client->repulseBlastTime = 0;
		SJE_RepulseThrow(self, client->repulseBlastCharge);
	}
	if (client->repulseRelightTime && level.time >= client->repulseRelightTime)
	{
		client->repulseRelightTime = 0;
		if (client->repulseSaberHolster >= 0 && client->ps.weapon == WP_SABER && client->ps.saberHolstered == 2
			&& !client->ps.saberInFlight && !client->repulseChargeStart)
		{
			client->ps.saberHolstered = client->repulseSaberHolster;
			if (client->saber[0].soundOn)
			{
				G_Sound(self, CHAN_AUTO, client->saber[0].soundOn);
			}
			if (client->saber[1].soundOn && client->saber[1].model[0])
			{
				G_Sound(self, CHAN_AUTO, client->saber[1].soundOn);
			}
		}
		client->repulseSaberHolster = -1;
	}
}

// the blast (at the throw frame): sound, effect (cgame: the repulse refraction while EF_BODYPUSH is on during the throw
// anim), shake and the push, all scaled by the charge time
static void SJE_RepulseThrow(gentity_t* self, const int chargeTime)
{
	const int lvl = SJE_Level(self, FP_REPULSE);
	const float chargeFrac = SJE_RepulseChargeFrac(chargeTime);
	const float strength = 0.4f + 0.6f * chargeFrac;
	// damage steps as before (> 2.5 / 1.25 / 0.5 s of the old 3.5 s), as fractions of g_repulseMaxCharge
	const int damage = chargeFrac > 2500.0f / 3500.0f ? 50 : chargeFrac > 1250.0f / 3500.0f ? 25 : chargeFrac > 500.0f / 3500.0f ? 10 : 0;
	const float radius = sjeRepulseRadius[lvl] * (0.6f + 0.4f * chargeFrac);
	static int list[MAX_GENTITIES]; // static: 16 KB (C6262)
	vec3_t mins = { 0 }, maxs = { 0 }, eye = { 0 }, fwd = { 0 };

	if (bg_spForce)
	{
		if (self->client->ps.fd.forcePower < forcePowerNeeded[lvl][FP_REPULSE])
		{
			return;
		}
		WP_ForcePowerDrain(&self->client->ps, FP_REPULSE, 0);
	}
	G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/repulsepush.mp3")); // MD: MD SP's sound
	SJE_EffectDir("force/pushblur", self->client->ps.origin, sjeFxUp);
	G_ScreenShake(self->client->ps.origin, NULL, 1.0f + 3.0f * chargeFrac, 500 + (int)(400 * chargeFrac), qfalse);
	self->client->pushEffectTime = level.time + 600; // EF_BODYPUSH: cgame draws the repulse refraction (throw anim)
	self->client->ps.fd.forcePowerDebounce[FP_REPULSE] = bg_spForce ? 0 : level.time + 1500;

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->client->ps.origin[i] - radius;
		maxs[i] = self->client->ps.origin[i] + radius;
	}
	SJE_EyePoint(self, eye, fwd);
	G_ThingStaticsCone(self, eye, self->client->ps.origin, fwd, radius, -1.0f); // (as SP: the map's crates it reaches are entities first)
	G_ForcePushBeasts(self, eye, fwd, radius, -1.0f, FORCE_LEVEL_3);
	const int num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[list[e]];
		vec3_t dir = { 0 }, middle = { 0 };
		trace_t tr = { 0 };

		if (ent == self || !ent->inuse)
		{
			continue;
		}
		if (ent->s.eType == ET_MISSILE && ent->r.ownerNum != self->s.number && ent->s.pos.trType != TR_STATIONARY)
		{
			// missiles flying around are thrown away from the caster
			VectorSubtract(ent->r.currentOrigin, self->client->ps.origin, dir);
			if (VectorNormalize(dir) <= radius)
			{
				const float speed = VectorLength(ent->s.pos.trDelta);
				EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
				VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
				VectorScale(dir, speed, ent->s.pos.trDelta);
				ent->s.pos.trTime = level.time;
				ent->r.ownerNum = self->s.number;
			}
			continue;
		}
		VectorAdd(ent->r.absmin, ent->r.absmax, middle);
		VectorScale(middle, 0.5f, middle);
		if (ent->think == G_RunObject || G_ThingPushable(ent, self))
		{
			// as SP: a physics object or a crate (g_things.c) is tossed away, harder the longer the charge
			for (int i = 0; i < 3; i++)
			{
				const float at = self->client->ps.origin[i];
				dir[i] = at < ent->r.absmin[i] ? ent->r.absmin[i] - at : at > ent->r.absmax[i] ? at - ent->r.absmax[i] : 0.0f;
			}
			if (VectorLength(dir) < radius && ForceThrow_WayIsFree(&tr, self, ent, middle)
				&& (ent->think == G_RunObject || G_ThingPushed(ent, self)))
			{
				ForceThrow_TossObject(self, ent, qfalse, lvl, strength);
			}
			continue;
		}
		if (!SJE_ValidEnemy(self, ent, FP_REPULSE))
		{
			continue;
		}
		VectorSubtract(ent->client->ps.origin, self->client->ps.origin, dir);
		const float dist = VectorNormalize(dir);
		if (dist > radius || !(bg_spForce ? ForceThrow_WayIsFree(&tr, self, ent, middle) : SJE_ClearShot(self, ent)))
		{
			continue;
		}
		if (ent->NPC || bg_spForce)
		{
			// the SP way
			if (WP_ForceThrowSP(self, ent, FP_REPULSE, strength) > THROW_RESIST && damage && ent->health > 0)
			{
				G_Damage(ent, self, self, dir, ent->client->ps.origin, damage, DAMAGE_NO_KNOCKBACK, MOD_UNKNOWN);
			}
			continue;
		}
		if (SJE_Absorbed(ent, FP_REPULSE, lvl))
		{
			continue;
		}
		const qboolean armed = ent->client->ps.weapon != WP_NONE && ent->client->ps.weapon != WP_MELEE;
		float kb = lvl == FORCE_LEVEL_3 ? armed ? 175 : 225 : lvl == FORCE_LEVEL_2 ? armed ? 100 : 125
			: (200 - dist > 100 ? 200 - dist : 100) / (armed ? 3 : 2);
		if (ent->client->NPC_class == CLASS_ASSASSIN_DROID || ent->client->NPC_class == CLASS_HAZARD_TROOPER
			|| ent->client->NPC_class == CLASS_DROIDEKA)
		{
			kb /= 10;
		}
		kb *= strength; // the charge time
		VectorMA(ent->client->ps.velocity, kb * 3, dir, ent->client->ps.velocity);
		if (ent->client->ps.velocity[2] < kb)
		{
			ent->client->ps.velocity[2] = kb;
		}
		ent->client->ps.otherKiller = self->s.number;
		ent->client->ps.otherKillerTime = level.time + 5000;
		ent->client->ps.otherKillerDebounceTime = level.time + 100;
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/weapons/force/pushed.mp3"));
		if (kb > 150 || ent->s.eType == ET_NPC && lvl >= FORCE_LEVEL_2 && kb > 100)
		{
			G_Knockdown(ent, self, dir, 300, qtrue);
		}
		if (damage)
		{
			G_Damage(ent, self, self, dir, ent->client->ps.origin, damage, DAMAGE_NO_KNOCKBACK, MOD_UNKNOWN);
		}
	}
}

static void SJE_RepulseRun(gentity_t* self, const usercmd_t* cmd)
{
	if (!self->client->repulseChargeStart)
	{// released, floating through the throw (the bit is kept on for pmove): SJE_RepulsePending ends it
		return;
	}
	if (!(cmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_REPULSE
		|| self->client->ps.fd.forcePower < (bg_spForce ? 60 : 1)) // (SP: the power's 30 and 30 more)
	{
		WP_ForcePowerStop(self, FP_REPULSE); // releases the push
		return;
	}
	// the charge lasts at most g_repulseMaxCharge seconds (1.5 - 4, default 2.5): then it goes off even with the key held (DH 2026-10-12,
	// The Force Unleashed). While charging he floats (bg_pmove PM_RepulseHover) and is untouchable (G_Damage,
	// G_Knockdown, ForcePowerUsableOn).
	if (level.time - self->client->repulseChargeStart >= (int)(Com_Clamp(1.5f, 4.0f, g_repulseMaxCharge.value) * 1000.0f))
	{
		WP_ForcePowerStop(self, FP_REPULSE);
		return;
	}
	// charging: no walking (bg_pmove.c PmoveSingle), the protect-fast anim on the whole body, in the air on the upper body, a
	// little force now and then (SP)
	const qboolean floats = self->client->ps.groundEntityNum == ENTITYNUM_NONE ? qtrue : qfalse;

	G_SetAnim(self, NULL, floats ? SETANIM_TORSO : SETANIM_BOTH,
		BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	if (self->client->ps.torsoTimer < 100)
	{
		self->client->ps.torsoTimer = 100;
	}
	if (!floats && self->client->ps.legsTimer < 100)
	{
		self->client->ps.legsTimer = 100;
	}
	self->client->ps.velocity[0] = self->client->ps.velocity[1] = 0;
	if (self->client->ps.weaponTime < 100)
	{
		self->client->ps.weaponTime = 100;
	}
	for (int i = WP_CommandsSP(self); i > 0; i--)
	{
		if (!Q_irand(0, 4))
		{
			WP_ForcePowerDrain(&self->client->ps, FP_REPULSE, 1);
		}
	}
}

// per frame for the active ported powers (from wp_force_power_run)
static void SJE_SPPowerRun(gentity_t* self, const forcePowers_t fp, const usercmd_t* cmd)
{
	switch ((int)fp)
	{
	case FP_GRASP:
		if (self->client->graspEntityNum > 0 && self->client->graspEntityNum <= ENTITYNUM_WORLD)
		{
			AddSightEvent(self, g_entities[self->client->graspEntityNum - 1].r.currentOrigin, 128, AEL_DISCOVERED, 20);
		}
		SJE_GraspRun(self, cmd);
		break;
	case FP_REPULSE:
		SJE_RepulseRun(self, cmd);
		break;
	case FP_DEADLYSIGHT:
		SJE_DeadlySightRun(self);
		break;
	default:
		break;
	}
}

// WP_ForcePowerStop for the ported powers
static void SJE_SPPowerStop(gentity_t* self, const forcePowers_t fp)
{
	switch ((int)fp)
	{
	case FP_GRASP:
		SJE_GraspRelease(self);
		break;
	case FP_REPULSE:
		if (self->client->repulseChargeStart)
		{
			const int charge = level.time - self->client->repulseChargeStart;
			self->client->repulseChargeStart = 0;
			if (self->health > 0)
			{
				SJE_RepulseRelease(self, charge); // the blast follows at the throw frame (SJE_RepulsePending)
				// still floating until a moment after the blast: the networked bit stays on for pmove's PM_RepulseHover
				self->client->ps.fd.forcePowersActive |= 1 << FP_REPULSE;
			}
		}
		break;
	case FP_DEADLYSIGHT:
		break;
	default:
		break;
	}
}
// ==================================================================================================================

void WP_ForcePowerStop(gentity_t* self, const forcePowers_t forcePower)
{
	const int was_active = self->client->ps.fd.forcePowersActive;

	self->client->ps.fd.forcePowersActive &= ~(1 << forcePower);

	switch ((int)forcePower)
	{
	case FP_HEAL:
		self->client->ps.fd.forceHealAmount = 0;
		self->client->ps.fd.forceHealTime = 0;
		if (bg_spForce && self->client->ps.fd.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2)
		{
			// SP: up from the meditation he healed in
			const int parts = (self->client->ps.legsAnim == BOTH_FORCEHEAL_START ? SETANIM_LEGS : 0)
				| (self->client->ps.torsoAnim == BOTH_FORCEHEAL_START ? SETANIM_TORSO : 0);
			if (parts)
			{
				G_SetAnim(self, NULL, parts, BOTH_FORCEHEAL_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
		}
		break;
	case FP_LEVITATION:
		break;
	case FP_SPEED:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_2 - 50], CHAN_VOICE);
		}
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			self->client->ps.fd.forceSpeedRecoveryTime = level.time + 1500; //recover for 1.5 seconds
		}
		else
		{
			self->client->ps.fd.forceSpeedRecoveryTime = level.time + 1000; //recover for 1 seconds
		}
		break;
	case FP_PUSH:
		break;
	case FP_PULL:
		break;
	case FP_TELEPATHY:
		if (was_active & 1 << forcePower)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/force/distractstop.wav"));
		}
		self->client->ps.fd.forceMindtrickTargetIndex = 0;
		self->client->ps.fd.forceMindtrickTargetIndex2 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex3 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex4 = 0;
		break;
	case FP_SEE:
		if (was_active & 1 << FP_SEE)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_5 - 50], CHAN_VOICE);
		}
		break;
	case FP_GRIP:
		// (SP: when the next squeeze would have come)
		self->client->ps.fd.forceGripUseTime = bg_spForce ? self->client->ps.fd.forcePowerDebounce[FP_GRIP] : level.time + 3000;
		WP_ForceArcRelease(self); // the level 3 arc's others go too
		if (self->client->ps.fd.forcePowerLevel[forcePower] > FORCE_LEVEL_1 &&
			g_entities[self->client->ps.fd.forceGripentity_num].client &&
			g_entities[self->client->ps.fd.forceGripentity_num].health > 0 &&
			g_entities[self->client->ps.fd.forceGripentity_num].inuse &&
			level.time - g_entities[self->client->ps.fd.forceGripentity_num].client->ps.fd.forceGripStarted > 500)
		{
			//if we had our throat crushed in for more than half a second, gasp for air when we're let go
			if (was_active & 1 << forcePower)
			{
				G_EntitySound(&g_entities[self->client->ps.fd.forceGripentity_num], CHAN_VOICE,
					G_SoundIndex("*gasp.wav"));
			}
		}

		if (g_entities[self->client->ps.fd.forceGripentity_num].client &&
			g_entities[self->client->ps.fd.forceGripentity_num].inuse)
		{
			gentity_t* heldEnt = &g_entities[self->client->ps.fd.forceGripentity_num];
			playerState_t* held = &heldEnt->client->ps;

			G_ForceCrushEnd(heldEnt);
			held->forceGripChangeMovetype = PM_NORMAL;
			if (bg_spForce)
			{
				WP_LetGoSP(self->client->ps.fd.forcePowerLevel[FP_GRIP], held);
			}
			if (was_active & 1 << forcePower)
			{
				WP_LetGo(heldEnt, self->client->ps.fd.forcePowerLevel[FP_GRIP]);
			}
		}

		WP_HandComesBack(self, FP_GRIP);

		if (self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD)
		{
			G_ForceCrushGunEnd(&g_entities[self->client->ps.fd.forceGripentity_num]); // (2026-12-23)
		}
		if (self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD
			&& !G_ThingGripEnd(&g_entities[self->client->ps.fd.forceGripentity_num], self)) // a held thing flies on (DH 2026-12-08)
		{
			G_LimbDropMP(&g_entities[self->client->ps.fd.forceGripentity_num]); // a held part flies on (DH 2026-12-03)
		}
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;

		self->client->ps.powerups[PW_DISINT_4] = 0;
		break;
	case FP_LIGHTNING:
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			//don't do it again for 3 seconds, minimum... FIXME: this should be automatic once regeneration is slower (normal)
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 3000;
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + (bg_spForce ? 1000 : 1500); // (SP: a second)
		}
		WP_HandComesBack(self, FP_LIGHTNING);

		self->client->ps.activeForcePass = 0;
		break;
	case FP_PROJECTION:
		self->flags &= ~FL_NOTARGET;
		self->r.svFlags &= ~SVF_SINGLECLIENT; // seen again
		if (was_active & 1 << forcePower)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/items/respawn1.wav"));
			// 5 - 10 s before the next copy (MD 9 SP's projectToggleTime)
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + Q_irand(5000, 10000);
		}
		break;
	case FP_DARK_STASIS:
		// its rage loop (rage and absorb have their own on this track)
		if (was_active & 1 << forcePower
			&& !(self->client->ps.fd.forcePowersActive & (1 << FP_RAGE | 1 << FP_ABSORB)))
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 1000;
		break;
	case FP_RAGE:
		if (bg_spForce)
		{
			// SP: ten seconds at every level, less what was left of the rage when it is cut short
			self->client->ps.fd.forceRageRecoveryTime = level.time + 10000
				- Q_max(self->client->ps.fd.forcePowerDuration[forcePower] - level.time, 0);
		}
		else if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			self->client->ps.fd.forceRageRecoveryTime = level.time + 10000; //recover for 10 seconds
		}
		else
		{
			self->client->ps.fd.forceRageRecoveryTime = level.time + 5000; //recover for 5 seconds
		}

		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		break;
	case FP_ABSORB:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		if (was_active & 1 << forcePower && self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2
			&& self->client->ps.torsoAnim == BOTH_FORCE_ABSORB)
		{
			// SP: free again if it was cut short in its pose (WP_PowerPose)
			self->client->ps.weaponTime = 0;
			self->client->ps.pm_time = 0;
			self->client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
			if (self->NPC)
			{
				self->painDebounceTime = 0;
			}
		}
		break;
	case FP_PROTECT:
		if (was_active & 1 << forcePower)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_3 - 50], CHAN_VOICE);
		}
		break;
	case FP_DRAIN:
		if (self->client->ps.fd.forcePowerLevel[forcePower] < FORCE_LEVEL_2)
		{
			//don't do it again for 3 seconds, minimum...
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 3000;
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + (bg_spForce ? 1000 : 1500);
		}

		WP_HandComesBack(self, FP_DRAIN);

		self->client->ps.activeForcePass = 0;
		break;
	case FP_GRASP:
	case FP_REPULSE:
	case FP_DEADLYSIGHT:
		SJE_SPPowerStop(self, forcePower);
		break;
	default:
		break;
	}
	G_RunForceWorldScale(); // (speed and rage)
}

/*
SP's grip (wp_saber.c wp_force_power_run, FP_GRIP): it lasts as long as he holds the button and has Force left, at level 1 five
seconds. It hurts every now and then, 3, 6 or 9 each time (wp_force_power_run below takes 3 points and sets the next time).
Level 2 lifts the held one a bit, level 3 carries him along with the view.
*/
static void DoGripActionSP(gentity_t* self, gentity_t* held, const int absorbed, const qboolean scripted, const qboolean crush)
{
	playerState_t* ps = &self->client->ps;
	playerState_t* held_ps = &held->client->ps;
	const int lvl = Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, ps->fd.forcePowerLevel[FP_GRIP]);
	const qboolean squeeze = ps->fd.forcePowerDebounce[FP_GRIP] < level.time ? qtrue : qfalse;

	if (lvl < FORCE_LEVEL_2 && (!scripted && level.time - held_ps->fd.forceGripStarted > 5000
		|| held_ps->groundEntityNum == ENTITYNUM_NONE && held->client->moveType != MT_FLYSWIM))
	{
		WP_ForcePowerStop(self, FP_GRIP);
		return;
	}
	if (!scripted && !crush && WP_GetsFreeSP(self, held, FP_GRIP))
	{
		return;
	}

	ps->forceHandExtendTime = level.time + 1000;
	held_ps->fd.forceGripBeingGripped = level.time + 1000;

	if (squeeze)
	{
		const int damage = absorbed == -1 ? 3 * lvl : absorbed == FORCE_LEVEL_1 ? lvl : 2 * lvl;

		if (!crush)
		{
			held->painDebounceTime = 0;
			G_Damage(held, self, self, NULL, NULL, damage, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);
			if (held->health > 20 && held->health < 50 && held->client->NPC_class != CLASS_OBJECT)
			{
				G_EntitySound(held, CHAN_BODY, G_SoundIndex("sound/weapons/force/gripdeath.mp3"));
			}
		}
		WP_ForceArcDamage(self, damage, qfalse); // the level 3 arc's others: the same
		if (held->health < 1 || !scripted && WP_KyleToss(self, held, FP_GRIP))
		{
			return;
		}
	}

	if (!crush)
	{
		WP_GripChokeAnim(held, lvl, qfalse);
	}
	if (lvl < FORCE_LEVEL_2)
	{
		return;
	}
	if (lvl > FORCE_LEVEL_2)
	{
		WP_ForceArcHold(self, FP_GRIP);
	}

	held_ps->otherKiller = self->s.number;
	held_ps->otherKillerTime = level.time + 5000;
	held_ps->otherKillerDebounceTime = level.time + 100;
	held->client->otherKillerMOD = MOD_UNKNOWN;
	held->client->otherKillerVehWeapon = 0;
	held->client->otherKillerWeaponType = WP_NONE;
	WP_CarrySP(self, held, lvl, self->client->gripLiftZ);
}

static void DoGripAction(gentity_t* self, const forcePowers_t forcePower)
{
	trace_t tr = { 0 };
	vec3_t a = { 0 };

	self->client->dangerTime = level.time;
	self->client->ps.eFlags &= ~EF_INVULNERABLE;
	self->client->invulnerableTimer = 0;

	gentity_t* gripEnt = &g_entities[self->client->ps.fd.forceGripentity_num];

	if (G_ForceCrushingGun(gripEnt))
	{// (2026-12-23) a gun: until it is gone, out of his sight or behind him
		if (!InFront(gripEnt->r.currentOrigin, self->client->ps.origin, self->client->ps.viewangles, 0.3f)
			|| !G_ForceCrushGunSeen(self, gripEnt)
			|| !G_ForceCrushGunThink(self, gripEnt, self->client->ps.fd.forcePowerLevel[FP_GRIP]))
		{
			WP_ForcePowerStop(self, forcePower);
		}
		return;
	}

	if (G_LimbIsPartMP(gripEnt))
	{// a cut-off body part (DH 2026-12-03)
		WP_ForceArcRelease(self); // (DH 2026-12-04: the arc's others go - the one they were caught with was cut, see below)
		DoGripLimbMP(self, gripEnt, forcePower);
		return;
	}

	if (!gripEnt->client && G_ThingInHand(self, gripEnt))
	{// a thing (DH 2026-12-08)
		WP_ForceArcRelease(self);
		DoGripThingMP(self, gripEnt, forcePower);
		return;
	}

	if (self->client->gripTargetSpawn && gripEnt->inuse && gripEnt->client
		&& gripEnt->client->ps.persistant[PERS_SPAWN_COUNT] + 1 != self->client->gripTargetSpawn)
	{// DH 2026-12-04: the one he holds has respawned (taken dead, or died in the grip): the hold ends - it went over to the
	 // living player, who was then gripped without being aimed at (the body he held stays behind as a copy)
		WP_ForcePowerStop(self, forcePower);
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;
		return;
	}

	if (gripEnt && gripEnt->inuse && gripEnt->client && gripEnt->health <= 0 && self->s.number < MAX_CLIENTS
		&& !(self->r.svFlags & SVF_BOT) && G_CorpsePushable(gripEnt))
	{// a gripped body (Jace 2026-11-04)
		WP_ForceArcRelease(self); // (DH 2026-12-04: the level 3 arc's others go when the one they were caught with dies -
		// they floated stiff until he let go: the arc is held only on the living path below)
		DoGripCorpse(self, gripEnt, forcePower);
		return;
	}

	const qboolean scripted = self->client->forcePowersForced & 1 << FP_GRIP ? qtrue : qfalse; // (2026-12-22) see ForceGrip;
	// the script lets go: no squeeze and no end after 4 s for these (as SP: the student held up in kor1 until somebody comes)

	if (!gripEnt || !gripEnt->client || !gripEnt->inuse || gripEnt->health < 1 || !scripted && !ForcePowerUsableOn(
		self, gripEnt, FP_GRIP))
	{
		WP_ForcePowerStop(self, forcePower);
		self->client->ps.fd.forceGripentity_num = ENTITYNUM_NONE;

		if (gripEnt && gripEnt->client && gripEnt->inuse)
		{
			gripEnt->client->ps.forceGripChangeMovetype = PM_NORMAL;
		}
		return;
	}

	VectorSubtract(gripEnt->client->ps.origin, self->client->ps.origin, a);

	trap->Trace(&tr, self->client->ps.origin, NULL, NULL, gripEnt->client->ps.origin, self->s.number, MASK_PLAYERSOLID,
		qfalse, 0, 0);

	int grip_level = scripted ? -1 : WP_AbsorbConversion(gripEnt, gripEnt->client->ps.fd.forcePowerLevel[FP_ABSORB], FP_GRIP,
		self->client->ps.fd.forcePowerLevel[FP_GRIP],
		forcePowerNeeded[self->client->ps.fd.forcePowerLevel[FP_GRIP]][FP_GRIP]);

	const int absorbed = grip_level;
	if (grip_level == -1)
	{
		grip_level = self->client->ps.fd.forcePowerLevel[FP_GRIP];
	}

	if (!grip_level)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	// (SP: at level 1 he chokes wherever his holder goes)
	if (bg_spForce ? WP_LosesHoldSP(self, gripEnt, self->client->ps.fd.forcePowerLevel[FP_GRIP])
		: VectorLength(a) > MAX_GRIP_DISTANCE)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (!bg_spForce &&
		!InFront(gripEnt->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.9f) &&
		grip_level < FORCE_LEVEL_3)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (!bg_spForce && tr.fraction != 1.0f &&
		tr.entityNum != gripEnt->s.number /*&&
		gripLevel < FORCE_LEVEL_3*/)
	{
		WP_ForcePowerStop(self, forcePower);
		return;
	}

	if (G_ForceBeast(gripEnt))
	{// (2026-12-30) a rancor, a wampa, an AT-ST: too heavy to be lifted or choked, but he is held where he stands (g_forcebeast.c)
		const int held = G_BeastHeld(self, gripEnt, grip_level, qtrue);

		if (!held)
		{
			WP_ForcePowerStop(self, forcePower);
			return;
		}
		self->client->ps.forceHandExtendTime = level.time + 1000;
		if (held > 1)
		{
			WP_Squeezed(self, FP_GRIP, gripEnt->s.number);
		}
		return;
	}

	const qboolean crush = G_ForceCrushing(gripEnt); // (2026-12-23) a droid is not choked, its limbs give way

	if (!bg_spForce && self->client->ps.fd.forcePowerDebounce[FP_GRIP] < level.time)
	{
		//2 damage per second while choking, resulting in 10 damage total (not including The Squeeze<tm>)
		self->client->ps.fd.forcePowerDebounce[FP_GRIP] = level.time + 1000;
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000; // (2026-12-22: before the first damage. NPC_Pain
		// asks for it, so an NPC flinched for a second before he reached for his throat; in SP he does that at once)
		if (!crush)
		{
			G_Damage(gripEnt, self, self, NULL, NULL, 2, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);
			if (gripEnt->health > 20 && gripEnt->health < 50 && gripEnt->client->NPC_class != CLASS_OBJECT)
			{
				// he does not last much longer (as SP)
				G_EntitySound(gripEnt, CHAN_BODY, G_SoundIndex("sound/weapons/force/gripdeath.mp3"));
			}
		}
		WP_ForceArcDamage(self, 2, qfalse); // the level 3 arc's others: the same
		if (!scripted && WP_KyleToss(self, gripEnt, FP_GRIP))
		{
			return;
		}
	}

	WP_LooksAtHolder(gripEnt, self, self->client->ps.fd.forcePowerLevel[FP_GRIP]);
	Jetpack_Off(gripEnt); //make sure the guy being gripped has his jetpack off.

	if (Boba_Flying(gripEnt))
	{
		Boba_FlyStop(gripEnt);
	}

	if (crush && !G_ForceCrushThink(self, gripEnt, grip_level))
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = 0;
		WP_ForcePowerStop(self, forcePower); // a wreck: it drops
		return;
	}

	if (bg_spForce)
	{
		DoGripActionSP(self, gripEnt, absorbed, scripted, crush);
		return;
	}

	if (!crush)
	{
		WP_GripChokeAnim(gripEnt, grip_level, qfalse);
	}

	if (grip_level == FORCE_LEVEL_1)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 5000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		return;
	}

	if (grip_level == FORCE_LEVEL_2)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;

		if (gripEnt->client->ps.forceGripMoveInterval < level.time)
		{
			gripEnt->client->ps.velocity[2] = 30;

			gripEnt->client->ps.forceGripMoveInterval = level.time + 300;
			//only update velocity every 300ms, so as to avoid heavy bandwidth usage
		}

		gripEnt->client->ps.otherKiller = self->s.number;
		gripEnt->client->ps.otherKillerTime = level.time + 5000;
		gripEnt->client->ps.otherKillerDebounceTime = level.time + 100;
		gripEnt->client->otherKillerMOD = MOD_UNKNOWN;
		gripEnt->client->otherKillerVehWeapon = 0;
		gripEnt->client->otherKillerWeaponType = WP_NONE;

		gripEnt->client->ps.forceGripChangeMovetype = PM_FLOAT;

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 3000 && !self->client->ps.fd.
			forceGripDamageDebounceTime)
		{
			//if we managed to lift him into the air for 2 seconds, give him a crack
			self->client->ps.fd.forceGripDamageDebounceTime = 1;
			if (crush)
			{
				return;
			}
			G_Damage(gripEnt, self, self, NULL, NULL, 20, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);

			//Must play custom sounds on the actual entity. Don't use G_Sound (it creates a temp entity for the sound)
			G_EntitySound(gripEnt, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));

			gripEnt->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			gripEnt->client->ps.forceHandExtendTime = level.time + 2000;

			if (gripEnt->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
			{
				//choking, so don't let him keep gripping himself
				WP_ForcePowerStop(gripEnt, FP_GRIP);
			}
		}
		else if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 4000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		return;
	}

	if (grip_level == FORCE_LEVEL_3)
	{
		gripEnt->client->ps.fd.forceGripBeingGripped = level.time + 1000;
		WP_ForceArcHold(self, FP_GRIP); // the level 3 arc's others

		gripEnt->client->ps.otherKiller = self->s.number;
		gripEnt->client->ps.otherKillerTime = level.time + 5000;
		gripEnt->client->ps.otherKillerDebounceTime = level.time + 100;
		gripEnt->client->otherKillerMOD = MOD_UNKNOWN;
		gripEnt->client->otherKillerVehWeapon = 0;
		gripEnt->client->otherKillerWeaponType = WP_NONE;

		gripEnt->client->ps.forceGripChangeMovetype = PM_FLOAT;

		if (gripEnt->client->ps.forceGripMoveInterval < level.time)
		{
			vec3_t nvel = { 0 };
			vec3_t start_o = { 0 };
			vec3_t fwd_o = { 0 };
			vec3_t fwd = { 0 };

			VectorCopy(gripEnt->client->ps.origin, start_o);
			AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
			fwd_o[0] = self->client->ps.origin[0] + fwd[0] * 128;
			fwd_o[1] = self->client->ps.origin[1] + fwd[1] * 128;
			fwd_o[2] = self->client->ps.origin[2] + fwd[2] * 128;
			fwd_o[2] += 16;
			VectorSubtract(fwd_o, start_o, nvel);

			const float nv_len = VectorLength(nvel);

			if (nv_len < 16)
			{
				//within x units of desired spot
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 8;
				gripEnt->client->ps.velocity[1] = nvel[1] * 8;
				gripEnt->client->ps.velocity[2] = nvel[2] * 8;
			}
			else if (nv_len < 64)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 128;
				gripEnt->client->ps.velocity[1] = nvel[1] * 128;
				gripEnt->client->ps.velocity[2] = nvel[2] * 128;
			}
			else if (nv_len < 128)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 256;
				gripEnt->client->ps.velocity[1] = nvel[1] * 256;
				gripEnt->client->ps.velocity[2] = nvel[2] * 256;
			}
			else if (nv_len < 200)
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 512;
				gripEnt->client->ps.velocity[1] = nvel[1] * 512;
				gripEnt->client->ps.velocity[2] = nvel[2] * 512;
			}
			else
			{
				VectorNormalize(nvel);
				gripEnt->client->ps.velocity[0] = nvel[0] * 700;
				gripEnt->client->ps.velocity[1] = nvel[1] * 700;
				gripEnt->client->ps.velocity[2] = nvel[2] * 700;
			}

			gripEnt->client->ps.forceGripMoveInterval = level.time + 300;
			//only update velocity every 300ms, so as to avoid heavy bandwidth usage
		}

		if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 3000 && !self->client->ps.fd.
			forceGripDamageDebounceTime)
		{
			//if we managed to lift him into the air for 2 seconds, give him a crack
			self->client->ps.fd.forceGripDamageDebounceTime = 1;
			WP_ForceArcDamage(self, 40, qtrue); // the level 3 arc's others: the same squeeze
			if (crush)
			{
				return;
			}
			G_Damage(gripEnt, self, self, NULL, NULL, 40, DAMAGE_NO_ARMOR, MOD_FORCE_DARK);

			//Must play custom sounds on the actual entity. Don't use G_Sound (it creates a temp entity for the sound)
			G_EntitySound(gripEnt, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));

			gripEnt->client->ps.forceHandExtend = HANDEXTEND_CHOKE;
			gripEnt->client->ps.forceHandExtendTime = level.time + 2000;

			if (gripEnt->client->ps.fd.forcePowersActive & 1 << FP_GRIP)
			{
				//choking, so don't let him keep gripping himself
				WP_ForcePowerStop(gripEnt, FP_GRIP);
			}
		}
		else if (!scripted && level.time - gripEnt->client->ps.fd.forceGripStarted > 4000)
		{
			WP_ForcePowerStop(self, forcePower);
		}
	}
}

qboolean G_IsMindTricked(const forcedata_t* fd, const int client)
{
	int checkIn = 0;
	int sub = 0;

	if (!fd)
	{
		return qfalse;
	}

	const int trickIndex1 = fd->forceMindtrickTargetIndex;
	const int trickIndex2 = fd->forceMindtrickTargetIndex2;
	const int trickIndex3 = fd->forceMindtrickTargetIndex3;
	const int trickIndex4 = fd->forceMindtrickTargetIndex4;

	if (client > 47)
	{
		checkIn = trickIndex4;
		sub = 48;
	}
	else if (client > 31)
	{
		checkIn = trickIndex3;
		sub = 32;
	}
	else if (client > 15)
	{
		checkIn = trickIndex2;
		sub = 16;
	}
	else
	{
		checkIn = trickIndex1;
	}

	if (checkIn & (1 << (client - sub)))
	{
		return qtrue;
	}

	return qfalse;
}

static void RemoveTrickedEnt(forcedata_t* fd, const int client)
{
	if (!fd)
	{
		return;
	}

	if (client > 47)
	{
		fd->forceMindtrickTargetIndex4 &= ~(1 << (client - 48));
	}
	else if (client > 31)
	{
		fd->forceMindtrickTargetIndex3 &= ~(1 << (client - 32));
	}
	else if (client > 15)
	{
		fd->forceMindtrickTargetIndex2 &= ~(1 << (client - 16));
	}
	else
	{
		fd->forceMindtrickTargetIndex &= ~(1 << client);
	}
}

extern int g_LastFrameTime;

static void WP_UpdateMindtrickEnts(gentity_t* self)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		if (G_IsMindTricked(&self->client->ps.fd, i))
		{
			const gentity_t* ent = &g_entities[i];

			if (!ent || !ent->client || !ent->inuse || ent->health < 1 ||
				ent->client->ps.fd.forcePowersActive & 1 << FP_SEE)
			{
				RemoveTrickedEnt(&self->client->ps.fd, i);
			}
			else if (level.time - self->client->dangerTime < g_TimeSinceLastFrame * 4)
			{
				//Untrick this entity if the tricker (self) fires while in his fov
				if (trap->InPVS(ent->client->ps.origin, self->client->ps.origin) &&
					org_visible(ent->client->ps.origin, self->client->ps.origin, ent->s.number))
				{
					RemoveTrickedEnt(&self->client->ps.fd, i);
				}
			}
			else if (BG_HasYsalamiri(level.gametype, &ent->client->ps))
			{
				RemoveTrickedEnt(&self->client->ps.fd, i);
			}
		}

		i++;
	}

	if (!self->client->ps.fd.forceMindtrickTargetIndex &&
		!self->client->ps.fd.forceMindtrickTargetIndex2 &&
		!self->client->ps.fd.forceMindtrickTargetIndex3 &&
		!self->client->ps.fd.forceMindtrickTargetIndex4)
	{
		//everyone who we had tricked is no longer tricked, so stop the power
		WP_ForcePowerStop(self, FP_TELEPATHY);
	}
	else if (self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG])
	{
		WP_ForcePowerStop(self, FP_TELEPATHY);
	}
}

#define FORCE_DEBOUNCE_TIME 50 // sv_fps 20 = 50msec frametime, basejka balance/timing

// Force lightning drain (DH 2026-11-02): held lightning used to cost forcePowerNeeded (2 / 5 / 8 points at level 1 / 2
// / 3) every 50 ms, up to 160 points a second. g_lightningDrainRate = force points a second while lightning is held
// (default 8, every level); 0 = the old cost.
// SP: with both hands it hurts twice as much and costs twice as much
qboolean WP_TwoHandedLightning(const gentity_t* self)
{
	const int anim = self->client->ps.torsoAnim;

	if (anim == BOTH_FORCE_2HANDEDLIGHTNING_OLD || anim == BOTH_FORCE_2HANDEDLIGHTNING_NEW)
	{
		return qtrue;
	}
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_FORCE_2HANDEDLIGHTNING:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE:
		return qtrue;
	default:
		return qfalse;
	}
}

// (2026-12-26) SP runs a player's Force once for each client command, that is once per picture of his PC. What has no timer of its
// own there goes with it: each command is a shot of lightning, or a point of drain. Here both run every 50 ms: for how many
// commands. 1 = MP's own rule, and the NPCs' (they think every 50 ms in SP too)
int WP_CommandsSP(const gentity_t* self)
{
	return bg_spForce && self->s.number < MAX_CLIENTS && !(self->r.svFlags & SVF_BOT)
		? Com_Clampi(1, 20, self->client->force.commands) : 1;
}

static void WP_LightningDrainMP(gentity_t* self, const forcePowers_t forcePower)
{
	static float drain_acc[MAX_GENTITIES];
	const int num = self->s.number;
	int drain = 0;

	if (g_lightningDrainRate.value <= 0.0f || num < 0 || num >= MAX_GENTITIES)
	{
		WP_ForcePowerDrain(&self->client->ps, forcePower, 0);
		return;
	}
	drain_acc[num] += g_lightningDrainRate.value * (float)FORCE_DEBOUNCE_TIME / 1000.0f
		* (bg_spForce && WP_TwoHandedLightning(self) ? 2.0f : 1.0f);
	drain = (int)drain_acc[num];
	if (drain > 0)
	{
		drain_acc[num] -= (float)drain;
		WP_ForcePowerDrain(&self->client->ps, forcePower, drain);
	}
}

static int FlamethrowerDebounceTime = 0;
#define FLAMETHROWERDEBOUNCE		50

// SP looks at its timers every 50 ms ("time < level.time"): how long msec there is where the server runs faster
static int WP_SPTime(const int msec)
{
	return (msec / 50 + 1) * 50 - 1;
}

// SP: who grips, grasps or drains somebody or gathers a repulse drops his own protection
void WP_DropProtectionSP(gentity_t* self)
{
	static const forcePowers_t protection[] = { FP_PROTECT, FP_ABSORB, FP_PROJECTION };

	for (int i = 0; bg_spForce && i < 3; i++)
	{
		if (self->client->ps.fd.forcePowersActive & 1 << protection[i])
		{
			WP_ForcePowerStop(self, protection[i]);
		}
	}
}

// SP: an NPC with the Force may push himself out of a grip, grasp or drain, sooner the better he is and the harder the game. Out of
// grip and grasp he tries it with every command of the player, with an NPC's every 50 ms; who can't push gets it for this one time,
// and nobody has it any more afterwards (WP_ForceForceThrow)
qboolean WP_PushesFreeSP(gentity_t* self, gentity_t* victim, const forcePowers_t power)
{
	playerState_t* ps = &victim->client->ps;
	const int skill = Com_Clampi(0, 3, g_npcspskill.integer);
	const qboolean held = power != FP_DRAIN ? qtrue : qfalse;
	int tries = !held || self->s.number < MAX_CLIENTS && !(self->r.svFlags & SVF_BOT)
		|| level.time % 50 < level.time - level.previousTime ? 1 : 0;

	if (!victim->NPC || victim->health < 1 || (held ? !ps->fd.forcePowersKnown || jedi_cultist_destroyer(victim)
		|| victim->client->NPC_class != CLASS_REBORN && (ps->weapon != WP_SABER || ps->fd.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_1
			|| victim->client->NPC_class == CLASS_GUARD || jedi_jedi_master_low(victim))
		: !(ps->fd.forcePowersKnown & 1 << FP_PUSH)))
	{
		return qfalse;
	}
	if (held)
	{
		tries *= WP_CommandsSP(self);
	}
	while (tries > 0 && Q_irand(0, Q_max(0, held ? 100 - victim->NPC->stats.evasion * 8 - skill * 20
		: 100 - victim->NPC->stats.evasion * 10 - skill * 12)))
	{
		tries--;
	}
	if (tries < 1)
	{
		return qfalse;
	}
	ps->fd.forceGripBeingGripped = 0;
	ps->forceHandExtend = HANDEXTEND_NONE;
	if (!held)
	{
		ForceThrow(victim, qfalse); // (before the hold ends: nobody braces against a push while his hand is out for the other one)
		WP_ForcePowerStop(self, power);
		self->client->ps.fd.forcePowerDebounce[FP_DRAIN] = level.time + 4000;
		return qtrue;
	}
	ps->fd.forcePowersKnown |= 1 << FP_PUSH;
	ps->fd.forcePowerLevel[FP_PUSH] = Q_max(ps->fd.forcePowerLevel[FP_PUSH], FORCE_LEVEL_1);
	ForceThrow(victim, qfalse);
	ps->fd.forcePowersKnown &= ~(1 << FP_PUSH);
	ps->fd.forcePowerLevel[FP_PUSH] = FORCE_LEVEL_0;
	WP_ForcePowerStop(self, power);
	return qtrue;
}

// the most health he gets at one go (SP FP_MaxForceHeal)
int WP_MostHealSP(const gentity_t* self)
{
	return self->s.number >= MAX_CLIENTS ? 50 : 75 - 25 * Com_Clampi(0, 2, g_npcspskill.integer);
}

// SP's healing (wp_saber.c wp_force_power_run): 4 points for 1 health on hard, 2 on medium, 3 on easy, step by step, up to
// 25, 50 or 75 health at one go. Below level 3 an attack or a hit ends it, at level 1 a step too.
static void WP_HealRunSP(gentity_t* self, const usercmd_t* cmd)
{
	const int level_heal = self->client->ps.fd.forcePowerLevel[FP_HEAL];
	const int skill = Com_Clampi(0, 2, g_npcspskill.integer);
	const int most = WP_MostHealSP(self);
	const int max_health = self->client->ps.stats[STAT_MAX_HEALTH];

	if (self->health < 1 || self->client->ps.fd.forceHealAmount >= most || self->health >= max_health
		|| level_heal < FORCE_LEVEL_3 && (cmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)
			|| self->painDebounceTime > level.time || self->client->ps.weaponTime && self->client->ps.weapon != WP_NONE)
		|| level_heal < FORCE_LEVEL_2 && (cmd->rightmove || cmd->forwardmove || cmd->upmove > 0))
	{
		WP_ForcePowerStop(self, FP_HEAL);
		return;
	}
	if (self->client->ps.fd.forceHealTime >= level.time)
	{
		return;
	}
	if (self->client->ps.fd.forcePower < 4)
	{
		WP_ForcePowerStop(self, FP_HEAL);
		return;
	}
	const int heal = Q_min(self->s.number < MAX_CLIENTS ? 3 - skill : 1, max_health - self->health);

	self->health += heal;
	self->client->ps.stats[STAT_HEALTH] = self->health;
	self->client->ps.fd.forceHealAmount += heal;
	self->client->ps.fd.forceHealTime = level.time + WP_SPTime(level_heal > FORCE_LEVEL_2 ? 50 : 200);
	WP_ForcePowerDrain(&self->client->ps, FP_HEAL, 4);
}

// SP: lightning of level 1 is one burst. His hand goes out for it once and he can't hold it out, whether he keeps the key pressed or not
qboolean WP_ShortLightning(const gentity_t* self)
{
	return (bg_spForce || self->s.number >= MAX_CLIENTS) && self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] < FORCE_LEVEL_2 ? qtrue : qfalse;
}

// SP (ForceLightning): the lightning above level 1 breaks off his swing, and he can strike or shoot again when the clip is over that
// his arm goes out with, while the lightning goes on. (The clip comes with his next move: PM_LightningPose, PM_OwnForceHold)
void WP_LightningBegins(gentity_t* self)
{
	playerState_t* ps = &self->client->ps;
	const animation_t* clips = G_EntAnims(self);
	int start = 0, hold = 0;

	if (WP_ShortLightning(self) || !bg_spForce && self->s.number < MAX_CLIENTS)
	{
		return;
	}
	const qboolean own = WP_LightningClips(self, &start, &hold);
	const animation_t* clip = &clips[BG_ForceClip(ps, clips, own ? start : hold)];

	ps->saberMove = ps->saberBounceMove = LS_READY;
	ps->saberBlocked = BLOCKED_NONE;
	ps->weaponTime = (clip->numFrames - 1) * abs(clip->frameLerp);
}

static void wp_force_power_run(gentity_t* self, const forcePowers_t forcePower, const usercmd_t* cmd)
{
	switch ((int)forcePower)
	{
	case FP_HEAL:
		if (bg_spForce)
		{
			WP_HealRunSP(self, cmd);
			break;
		}
		if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_1)
		{
			if (self->client->ps.velocity[0] || self->client->ps.velocity[1] || self->client->ps.velocity[2])
			{
				WP_ForcePowerStop(self, forcePower);
				break;
			}
		}

		if (self->health < 1 || self->client->ps.stats[STAT_HEALTH] < 1)
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forceHealTime > level.time)
		{
			break;
		}
		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH])
		{
			//rww - we might start out over max_health and we don't want force heal taking us down to 100 or whatever max_health is
			WP_ForcePowerStop(self, forcePower);
			break;
		}
		self->client->ps.fd.forceHealTime = level.time + 1000;
		self->health++;
		self->client->ps.fd.forceHealAmount++;

		if (self->health > self->client->ps.stats[STAT_MAX_HEALTH]) // Past max health
		{
			self->health = self->client->ps.stats[STAT_MAX_HEALTH];
			WP_ForcePowerStop(self, forcePower);
		}

		if (self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_1 && self->client->ps.fd.forceHealAmount >= 25
			||
			self->client->ps.fd.forcePowerLevel[FP_HEAL] == FORCE_LEVEL_2 && self->client->ps.fd.forceHealAmount >=
			33)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		break;
	case FP_SPEED:
		//This is handled in PM_WalkMove and PM_StepSlideMove
		if (self->client->holdingObjectiveItem >= MAX_CLIENTS
			&& self->client->holdingObjectiveItem < ENTITYNUM_WORLD)
		{
			if (g_entities[self->client->holdingObjectiveItem].genericValue15)
			{
				//disables force powers
				WP_ForcePowerStop(self, forcePower);
			}
		}
		break;
	case FP_GRIP:
		if (self->client->ps.forceHandExtend != HANDEXTEND_FORCE_HOLD)
		{
			WP_ForcePowerStop(self, FP_GRIP);
			break;
		}

		if (!bg_spForce && self->client->ps.fd.forcePowerDebounce[FP_PULL] < level.time)
		{
			//This is sort of not ideal. Using the debounce value reserved for pull for this because pull doesn't need it.
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			self->client->ps.fd.forcePowerDebounce[FP_PULL] = level.time + 100;
		}

		if (self->client->ps.fd.forcePower < 1)
		{
			WP_ForcePowerStop(self, FP_GRIP);
			break;
		}

		if (self->client->ps.fd.forceGripentity_num >= 0 && self->client->ps.fd.forceGripentity_num < ENTITYNUM_WORLD)
		{
			// who sees him hang there looks for the one who holds him (as SP, 2026-12-24; grasp and drain too)
			AddSightEvent(self, g_entities[self->client->ps.fd.forceGripentity_num].r.currentOrigin, 128, AEL_DISCOVERED, 20);
		}
		DoGripAction(self, forcePower);
		if (bg_spForce && self->client->ps.fd.forcePowersActive & 1 << FP_GRIP
			&& self->client->ps.fd.forcePowerDebounce[FP_GRIP] < level.time)
		{
			WP_Squeezed(self, FP_GRIP, self->client->ps.fd.forceGripentity_num);
		}
		if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP && (bg_spForce || self->s.number >= MAX_CLIENTS))
		{
			WP_HoldKeepsBusy(self, cmd, self->client->ps.fd.forcePowerLevel[FP_GRIP]);
		}
		break;
	case FP_LEVITATION:
		if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !self->client->ps.fd.forceJumpZStart ||
			PM_InLedgeMove(self->client->ps.legsAnim) || PM_InWallHoldMove(self->client->ps.legsAnim))
		{
			//done with jump
			WP_ForcePowerStop(self, forcePower);
		}
		break;
	case FP_RAGE:
		if (self->health < 1)
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}
		if (self->client->ps.forceRageDrainTime < level.time)
		{
			int addTime = 400;

			self->health -= 2;

			if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_1)
			{
				addTime = bg_spForce ? WP_SPTime(100) : 150;
			}
			else if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_2)
			{
				addTime = bg_spForce ? WP_SPTime(250) : 300;
			}
			else if (self->client->ps.fd.forcePowerLevel[FP_RAGE] == FORCE_LEVEL_3)
			{
				addTime = bg_spForce ? WP_SPTime(500) : 450;
			}
			self->client->ps.forceRageDrainTime = level.time + addTime;
		}

		if (bg_spForce && self->health < 2)
		{
			// SP: the rage goes on at the last point of health, and nothing kills him while it does
			self->health = 1;
			self->client->ps.powerups[PW_INVINCIBLE] = level.time + self->client->ps.torsoTimer + 2000;
		}
		else if (self->health < 1)
		{
			self->health = 1;
			WP_ForcePowerStop(self, forcePower);
		}

		self->client->ps.stats[STAT_HEALTH] = self->health;

		break;
	case FP_DRAIN:
		if (WP_HandLeftPower(self, FP_DRAIN))
		{
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_1)
		{
			//higher than level 1
			if (cmd->buttons & BUTTON_FORCE_DRAIN || cmd->buttons & BUTTON_FORCEPOWER && self->client->ps.fd.
				forcePowerSelected == FP_DRAIN)
			{
				//holding it keeps it going
				self->client->ps.fd.forcePowerDuration[FP_DRAIN] = level.time + 500;
			}
		}
		// OVERRIDEFIXME
		if (!WP_ForcePowerAvailable(self, forcePower, 0) || self->client->ps.fd.forcePowerDuration[FP_DRAIN] < level.
			time ||
			self->client->ps.fd.forcePower < (bg_spForce ? 1 : 25)) // (SP: until it is used up)
		{
			WP_ForcePowerStop(self, forcePower);
		}
		else
		{
			// Never catch up more than one shot. The debounce is only kept current while WP_ForcePowersUpdate runs to
			// the end with the power off; after it returned early for a while (bot not allowed force, grip, Boba
			// wrist laser...) with the power on, this loop fired every missed 50 ms shot in one frame - a 31-bot MP
			// match spawned ~3,900 temp entities (stun / effect / sound events) at once: "G_Spawn: no free entities".
			if (self->client->force.drainDebounce < level.time - FORCE_DEBOUNCE_TIME * 2)
			{
				self->client->force.drainDebounce = level.time - FORCE_DEBOUNCE_TIME;
			}
			while (self->client->force.drainDebounce < level.time)
			{
				ForceShootDrain(self);
				self->client->force.commands = 0;
				self->client->force.drainDebounce += FORCE_DEBOUNCE_TIME;
			}

			if (!bg_spForce && self->client->ps.fd.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
			{
				ForceShootDestruction(self);
			}
		}
		break;
	case FP_LIGHTNING:
		if (!in_camera && !WP_ShortLightning(self) && WP_HandLeftPower(self, FP_LIGHTNING))
		{
			//Animation for hand extend doesn't end with hand out, so we have to limit lightning intervals by animation intervals (once hand starts to go in in animation, lightning should stop)
			WP_ForcePowerStop(self, forcePower);
			break;
		}

		if (self->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
		{
			//higher than level 1
			if (cmd->buttons & BUTTON_FORCE_LIGHTNING || cmd->buttons & BUTTON_FORCEPOWER && self->client->ps.fd.
				forcePowerSelected == FP_LIGHTNING)
			{
				//holding it keeps it going
				self->client->ps.fd.forcePowerDuration[FP_LIGHTNING] = level.time + 500;
			}
		}

		// as SP it runs until the force is used up (SP's WP_ForcePowerAvailable: below the power's cost, 1); it stopped
		// below 25 here (Raven's MP rule). WP_ForcePowerAvailable can't end it in MP: a running power always counts as
		// available (DH 2026-12-12: like SP in all MP modes)
		if (!WP_ForcePowerAvailable(self, forcePower, 0)
			|| self->client->ps.fd.forcePower < forcePowerNeeded[self->client->ps.fd.forcePowerLevel[forcePower]][forcePower])
		{
			WP_ForcePowerStop(self, forcePower);
		}
		else
		{
			// never catch up more than one shot (see FP_DRAIN above)
			if (self->client->force.lightningDebounce < level.time - FORCE_DEBOUNCE_TIME * 2)
			{
				self->client->force.lightningDebounce = level.time - FORCE_DEBOUNCE_TIME;
			}
			while (self->client->force.lightningDebounce < level.time)
			{
				ForceShootLightning(self);
				WP_LightningDrainMP(self, forcePower);

				if (!(self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN)) // (a drain at the same time counts them too, below)
				{
					self->client->force.commands = 0;
				}
				self->client->force.lightningDebounce += FORCE_DEBOUNCE_TIME;
			}
		}
		break;
	case FP_TELEPATHY:
		if (self->client->holdingObjectiveItem >= MAX_CLIENTS
			&& self->client->holdingObjectiveItem < ENTITYNUM_WORLD
			&& g_entities[self->client->holdingObjectiveItem].genericValue15)
		{
			//if force hindered can't mindtrick whilst carrying a siege item
			WP_ForcePowerStop(self, FP_TELEPATHY);
		}
		else
		{
			WP_UpdateMindtrickEnts(self);
		}
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	case FP_PROTECT:
		if (!bg_spForce && self->client->ps.fd.forcePowerDebounce[forcePower] < level.time)
		{
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			if (self->client->ps.fd.forcePower < 1)
			{
				WP_ForcePowerStop(self, forcePower);
			}

			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 300;
		}
		break;
	case FP_ABSORB:
		if (!bg_spForce && self->client->ps.fd.forcePowerDebounce[forcePower] < level.time)
		{
			WP_ForcePowerDrain(&self->client->ps, forcePower, 1);
			if (self->client->ps.fd.forcePower < 1)
			{
				WP_ForcePowerStop(self, forcePower);
			}

			self->client->ps.fd.forcePowerDebounce[forcePower] = level.time + 600;
		}
		break;
	case FP_GRASP:
	case FP_REPULSE:
	case FP_DEADLYSIGHT:
		SJE_SPPowerRun(self, forcePower, cmd);
		break;
	default:
		break;
	}
}

static int WP_DoSpecificPower(gentity_t* self, const usercmd_t* ucmd, const forcePowers_t forcepower)
{
	int powerSucceeded = 1;

	// OVERRIDEFIXME
	if (!WP_ForcePowerAvailable(self, forcepower, 0))
	{
		return 0;
	}

	switch (forcepower)
	{
	case FP_HEAL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceHeal(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_LEVITATION:
		//if leave the ground by some other means, cancel the force jump so we don't suddenly jump when we land.

		if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			self->client->ps.fd.forceJumpCharge = 0;
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			//This only happens if the groundEntityNum == ENTITYNUM_NONE when the button is actually released
		}
		else
		{
			//still on ground, so jump
			ForceJump(self, ucmd);
		}
		break;
	case FP_SPEED:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceSpeed(self, 0);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_GRIP:
		if (self->client->ps.fd.forceGripentity_num == ENTITYNUM_NONE)
		{
			ForceGrip(self);
		}

		if (self->client->ps.fd.forceGripentity_num != ENTITYNUM_NONE)
		{
			if (!(self->client->ps.fd.forcePowersActive & 1 << FP_GRIP))
			{
				WP_DropProtectionSP(self);
				WP_ForcePowerStart(self, FP_GRIP, 0);
				if (bg_spForce)
				{
					// SP: the first squeeze (he paid 20 points above, wp_force_power_run)
					self->client->ps.fd.forcePowerDebounce[FP_GRIP] = level.time
						+ (self->client->ps.fd.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2 ? 250 : 1000);
					WP_HeldDropsGun(self, &g_entities[self->client->ps.fd.forceGripentity_num], FP_GRIP);
				}
				else
				{
					WP_ForcePowerDrain(&self->client->ps, FP_GRIP, GRIP_DRAIN_AMOUNT);
				}
			}
		}
		else
		{
			powerSucceeded = 0;
		}
		break;
	case FP_LIGHTNING:
		ForceLightning(self);
		break;
	case FP_PUSH:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease && !(self->r.svFlags & SVF_BOT))
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceThrow(self, qfalse);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_PULL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceThrow(self, qtrue);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TELEPATHY:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTelepathy(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_RAGE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceRage(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_PROTECT:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceProtect(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_ABSORB:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceAbsorb(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TEAM_HEAL:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTeamHeal(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_TEAM_FORCE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceTeamForceReplenish(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_DRAIN:
		ForceDrain(self);
		break;
	case FP_SEE:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		ForceSeeing(self);
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_GRASP:
		// held: catch someone, then hold him while the key is held (SJE_GraspRun)
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_GRASP))
		{
			ForceGrasp(self);
		}
		if (!self->client->graspEntityNum)
		{
			powerSucceeded = 0;
		}
		break;
	case FP_REPULSE:
		// held: charge while the key is held, push on release (SJE_RepulseRun / SJE_SPPowerStop)
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_REPULSE))
		{
			if (self->client->ps.fd.forceButtonNeedRelease)
			{
				powerSucceeded = 0;
				break;
			}
			ForceRepulse(self);
			// (once it began. With too little Force it begins as soon as he has enough, as in SP)
			self->client->ps.fd.forceButtonNeedRelease = !bg_spForce || self->client->repulseChargeStart ? 1 : 0;
		}
		break;
	case FP_STASIS:
	case FP_DESTRUCTION:
	case FP_LIGHTNING_STRIKE:
	case FP_FEAR:
	case FP_DEADLYSIGHT:
	case FP_BLAST:
	case FP_INSANITY:
	case FP_BLINDING:
	case FP_DARK_STASIS:
	case FP_PROJECTION:
		powerSucceeded = 0; //always 0 for nonhold powers
		if (self->client->ps.fd.forceButtonNeedRelease)
		{
			//need to release before we can use nonhold powers again
			break;
		}
		switch ((int)forcepower)
		{
		case FP_STASIS:
			ForceStasis(self);
			break;
		case FP_DESTRUCTION:
			ForceDestruction(self);
			break;
		case FP_LIGHTNING_STRIKE:
			ForceLightningStrike(self);
			break;
		case FP_FEAR:
			ForceFear(self);
			break;
		case FP_DEADLYSIGHT:
			if (!(self->client->ps.fd.forcePowersActive & 1 << FP_DEADLYSIGHT))
			{
				ForceDeadlySight(self);
			}
			break;
		case FP_BLAST:
			ForceBlast(self);
			break;
		case FP_INSANITY:
			ForceInsanity(self);
			break;
		case FP_DARK_STASIS:
			ForceDarkStasis(self);
			break;
		case FP_PROJECTION:
			ForceProjection(self);
			break;
		default:
			ForceBlinding(self);
			break;
		}
		self->client->ps.fd.forceButtonNeedRelease = 1;
		break;
	case FP_SABER_OFFENSE:
		break;
	case FP_SABER_DEFENSE:
		break;
	case FP_SABERTHROW:
		break;
	default:
		break;
	}

	return powerSucceeded;
}

static void FindGenericEnemyIndex(const gentity_t* self)
{
	//Find another client that would be considered a threat.
	int i = 0;
	const gentity_t* besten = NULL;
	float blen = 99999999.9f;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->s.number != self->s.number && ent->health > 0 && !OnSameTeam(self, ent) && ent->
			client->ps.pm_type != PM_INTERMISSION && ent->client->ps.pm_type != PM_SPECTATOR)
		{
			vec3_t a = { 0 };
			VectorSubtract(ent->client->ps.origin, self->client->ps.origin, a);
			const float tlen = VectorLength(a);

			if (tlen < blen &&
				InFront(ent->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.8f) &&
				org_visible(self->client->ps.origin, ent->client->ps.origin, self->s.number))
			{
				blen = tlen;
				besten = ent;
			}
		}

		i++;
	}

	if (!besten)
	{
		return;
	}

	self->client->ps.genericEnemyIndex = besten->s.number;
}

static void SeekerDroneUpdate(gentity_t* self)
{
	vec3_t org = { 0 }, elevated = { 0 }, dir = { 0 }, a = { 0 };
	float angle = 0.0f;
	trace_t tr = { 0 };

	if (!(self->client->ps.eFlags & EF_SEEKERDRONE))
	{
		self->client->ps.genericEnemyIndex = -1;
		return;
	}

	if (self->health < 1)
	{
		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		a[ROLL] = 0;
		a[YAW] = 0;
		a[PITCH] = 1;

		G_PlayEffect(EFFECT_SPARK_EXPLOSION, org, a);

		self->client->ps.eFlags &= ~EF_SEEKERDRONE;
		self->client->ps.genericEnemyIndex = -1;

		return;
	}

	if (self->client->ps.droneExistTime >= level.time &&
		self->client->ps.droneExistTime < level.time + 5000)
	{
		self->client->ps.genericEnemyIndex = 1024 + self->client->ps.droneExistTime;
		if (self->client->ps.droneFireTime < level.time)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/laser_trap/warning.wav"));
			self->client->ps.droneFireTime = level.time + 100;
		}
		return;
	}
	if (self->client->ps.droneExistTime < level.time)
	{
		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		float prefig = (self->client->ps.droneExistTime - level.time) / 80;

		if (prefig > 55)
		{
			prefig = 55;
		}
		else if (prefig < 1)
		{
			prefig = 1;
		}

		elevated[2] -= 55 - prefig;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		a[ROLL] = 0;
		a[YAW] = 0;
		a[PITCH] = 1;

		G_PlayEffect(EFFECT_SPARK_EXPLOSION, org, a);

		self->client->ps.eFlags &= ~EF_SEEKERDRONE;
		self->client->ps.genericEnemyIndex = -1;

		return;
	}

	if (self->client->ps.genericEnemyIndex == -1)
	{
		self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
	}

	if (self->client->ps.genericEnemyIndex == ENTITYNUM_NONE || self->client->ps.genericEnemyIndex == -1)
	{
		FindGenericEnemyIndex(self);
	}

	if (self->client->ps.genericEnemyIndex != ENTITYNUM_NONE && self->client->ps.genericEnemyIndex != -1)
	{
		gentity_t* en = &g_entities[self->client->ps.genericEnemyIndex];

		VectorCopy(self->client->ps.origin, elevated);
		elevated[2] += 40;

		/* Use floating point mod to avoid integer truncation from level.time/12 & 255 */
		angle = fmodf((float)level.time / 12.0f, 256.0f) * (M_PI * 2.0f) / 255.0f; //magical numbers make magic happen
		dir[0] = cos(angle) * 20;
		dir[1] = sin(angle) * 20;
		dir[2] = cos(angle) * 5;
		VectorAdd(elevated, dir, org);

		//org is now where the thing should be client-side because it uses the same time-based offset
		if (self->client->ps.droneFireTime < level.time)
		{
			trap->Trace(&tr, org, NULL, NULL, en->client->ps.origin, -1, MASK_SOLID, qfalse, 0, 0);

			if (tr.fraction == 1 && !tr.startsolid && !tr.allsolid)
			{
				vec3_t endir = { 0 };
				VectorSubtract(en->client->ps.origin, org, endir);
				VectorNormalize(endir);

				WP_FireGenericBlasterMissile(self, org, endir, 0, 15, 2000, MOD_BLASTER);
				G_SoundAtLoc(org, CHAN_WEAPON, G_SoundIndex("sound/weapons/bryar/fire.wav"));

				self->client->ps.droneFireTime = level.time + Q_irand(400, 700);
			}
		}

		if (!en || !en->client)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (en->s.number == self->s.number)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (en->health < 1)
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else if (OnSameTeam(self, en))
		{
			self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
		}
		else
		{
			if (!InFront(en->client->ps.origin, self->client->ps.origin, self->client->ps.viewangles, 0.8f))
			{
				self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
			}
			else if (!org_visible(self->client->ps.origin, en->client->ps.origin, self->s.number))
			{
				self->client->ps.genericEnemyIndex = ENTITYNUM_NONE;
			}
		}
	}
}

static void HolocronUpdate(gentity_t* self)
{
	//keep holocron status updated in holocron mode
	int i = 0;
	int noHRank = 0;

	if (noHRank < FORCE_LEVEL_0)
	{
		noHRank = FORCE_LEVEL_0;
	}
	if (noHRank > FORCE_LEVEL_3)
	{
		noHRank = FORCE_LEVEL_3;
	}

	trap->Cvar_Update(&g_maxHolocronCarry);

	while (i < NUM_FORCE_POWERS)
	{
		if (self->client->ps.holocronsCarried[i])
		{
			//carrying it, make sure we have the power
			self->client->ps.holocronBits |= 1 << i;
			self->client->ps.fd.forcePowersKnown |= 1 << i;
			self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
		}
		else
		{
			//otherwise, make sure the power is cleared from us
			self->client->ps.fd.forcePowerLevel[i] = 0;
			if (self->client->ps.holocronBits & 1 << i)
			{
				self->client->ps.holocronBits -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersKnown & 1 << i && i != FP_LEVITATION && i != FP_SABER_OFFENSE)
			{
				self->client->ps.fd.forcePowersKnown -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION && i != FP_SABER_OFFENSE)
			{
				WP_ForcePowerStop(self, i);
			}

			if (i == FP_LEVITATION)
			{
				if (noHRank >= FORCE_LEVEL_1)
				{
					self->client->ps.fd.forcePowerLevel[i] = noHRank;
				}
				else
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
				}
			}
			else if (i == FP_SABER_OFFENSE)
			{
				self->client->ps.fd.forcePowersKnown |= 1 << i;

				if (noHRank >= FORCE_LEVEL_1)
				{
					self->client->ps.fd.forcePowerLevel[i] = noHRank;
				}
				else
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
				}

				//make sure that the player's saber stance is reset so they can't continue to use that stance when they don't have the skill for it anymore.
				if (self->client->saber[0].model[0] && self->client->saber[1].model[0])
				{
					//dual
					self->client->ps.fd.saber_anim_levelBase = self->client->ps.fd.saberAnimLevel = self->client->ps.fd.
						saberDrawAnimLevel = SS_DUAL;
				}
				else if (self->client->saber[0].saberFlags & SFL_TWO_HANDED)
				{
					//staff
					self->client->ps.fd.saberAnimLevel = self->client->ps.fd.saberDrawAnimLevel = SS_STAFF;
				}
				else
				{
					self->client->ps.fd.saber_anim_levelBase = self->client->ps.fd.saberAnimLevel = self->client->ps.fd.
						saberDrawAnimLevel = SS_MEDIUM;
				}
			}
			else
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			}
		}

		i++;
	}

	if (HasSetSaberOnly())
	{
		//if saberonly, we get these powers no matter what (still need the holocrons for level 3)
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] < FORCE_LEVEL_1)
		{
			self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = FORCE_LEVEL_1;
		}
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_1)
		{
			self->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_1;
		}
	}
}

static void HolocronUpdate_GiftMode(gentity_t* self)
{
	int i = 0;

	if (!self || !self->client)
	{
		return;
	}

	// Enforce g_maxHolocronGift
	trap->Cvar_Update(&g_maxHolocronGift);

	int carrying = 0;
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (self->client->ps.holocronsCarried[i])
		{
			carrying++;
		}
	}

	// If carrying too many, drop lowest index
	if (g_maxHolocronGift.integer && carrying > g_maxHolocronGift.integer)
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (self->client->ps.holocronsCarried[i])
			{
				// Drop this holocron
				self->client->ps.holocronsCarried[i] = 0;
				// Power cleanup will be handled below via holocronBits
				break;
			}
		}
	}

	// Update powers based on carried holocrons, without touching base powers
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		const qboolean carryingHolocron = (self->client->ps.holocronsCarried[i] != 0);
		const qboolean alreadyKnown = ((self->client->ps.fd.forcePowersKnown & (1 << i)) != 0);
		const qboolean holoFlag = ((self->client->ps.holocronBits & (1 << i)) != 0);

		if (carryingHolocron)
		{
			// If we didn't know this power before, mark it as holocron‑only
			if (!alreadyKnown)
			{
				self->client->ps.holocronBits |= (1 << i);
				self->client->ps.fd.forcePowersKnown |= (1 << i);
			}

			// Boost to at least level 3 (or leave higher if something else set it)
			if (self->client->ps.fd.forcePowerLevel[i] < FORCE_LEVEL_3)
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
			}
		}
		else
		{
			// Not carrying a holocron of this type
			if (holoFlag)
			{
				// This power existed *only* because of a holocron → remove it
				self->client->ps.holocronBits &= ~(1 << i);
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
				self->client->ps.fd.forcePowersActive &= ~(1 << i);
				self->client->ps.fd.forcePowerLevel[i] = 0;
			}
			// If holoFlag is not set, this power came from the base config → leave it alone
		}
	}
}

static void JediMasterUpdate(gentity_t* self)
{
	//keep jedi master status updated for JM gametype
	int i = 0;

	trap->Cvar_Update(&g_maxHolocronCarry);

	trap->Cvar_Update(&g_maxHolocronGift);

	while (i < NUM_FORCE_POWERS)
	{
		if (self->client->ps.isJediMaster)
		{
			self->client->ps.fd.forcePowersKnown |= 1 << i;
			self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;

			if (i == FP_TEAM_HEAL || i == FP_TEAM_FORCE ||
				i == FP_DRAIN || i == FP_ABSORB)
			{
				//team powers are useless in JM, absorb is too because no one else has powers to absorb. Drain is just
				//relatively useless in comparison, because its main intent is not to heal, but rather to cripple others
				//by draining their force at the same time. And no one needs force in JM except the JM himself.
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
				self->client->ps.fd.forcePowerLevel[i] = 0;
			}

			if (i == FP_TELEPATHY)
			{
				//this decision was made because level 3 mindtrick allows the JM to just hide too much, and no one else has force
				//sight to counteract it. Since the JM himself is the focus of gameplay in this mode, having him hidden for large
				//durations is indeed a bad thing.
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_2;
			}
		}
		else
		{
			if (self->client->ps.fd.forcePowersKnown & 1 << i && i != FP_LEVITATION)
			{
				self->client->ps.fd.forcePowersKnown -= 1 << i;
			}

			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION)
			{
				WP_ForcePowerStop(self, i);
			}

			if (i == FP_LEVITATION)
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_1;
			}
			else
			{
				self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_0;
			}
		}

		i++;
	}
}

qboolean WP_HasForcePowers(const playerState_t* ps)
{
	if (ps != NULL)
	{
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (ps->fd.forcePowerLevel[i] > FORCE_LEVEL_0)
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

//try a special roll getup move
static qboolean G_SpecialRollGetup(gentity_t* self)
{
	//fixme: currently no knockdown will actually land you on your front... so froll's are pretty useless at the moment.
	qboolean rolled = qfalse;

	if ( /*!self->client->pers.cmd.upmove &&*/
		self->client->pers.cmd.rightmove > 0 &&
		!self->client->pers.cmd.forwardmove)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_R,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*!self->client->pers.cmd.upmove &&*/
		self->client->pers.cmd.rightmove < 0 &&
		!self->client->pers.cmd.forwardmove)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_L,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*self->client->pers.cmd.upmove > 0 &&*/
		!self->client->pers.cmd.rightmove &&
		self->client->pers.cmd.forwardmove > 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_F,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if ( /*self->client->pers.cmd.upmove > 0 &&*/
		!self->client->pers.cmd.rightmove &&
		self->client->pers.cmd.forwardmove < 0)
	{
		G_SetAnim(self, &self->client->pers.cmd, SETANIM_BOTH, BOTH_GETUP_BROLL_B,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		rolled = qtrue;
	}
	else if (self->client->pers.cmd.upmove)
	{
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
		}
		else
		{
			//holding it
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
		}
		self->client->ps.forceDodgeAnim = 2;
		self->client->ps.forceHandExtendTime = level.time + 500;
	}

	if (rolled)
	{
		G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
	}

	return rolled;
}
void Flamethrower_Fire(gentity_t* self);
extern qboolean Bot_Is_Allowed_to_use_force(gentity_t* ent);

// (2026-12-22) the force powers a script makes him use (SET_FORCE_LIGHTNING, SET_FORCE_GRIP ...), as SP's
// WP_CheckForcedPowers: the held ones through their button until the script ends them, the others once
static void WP_CheckForcedPowers(gentity_t* self, usercmd_t* ucmd)
{
	const int held = BUTTON_FORCEGRIP | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN;

	if (!self->client->forcePowersForced)
	{
		return;
	}
	for (int power = FP_FIRST; power < NUM_FORCE_POWERS; power++)
	{
		if (!(self->client->forcePowersForced & 1 << power))
		{
			continue;
		}
		switch (power)
		{
		case FP_GRIP:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCEGRIP;
			continue;
		case FP_LIGHTNING:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCE_LIGHTNING;
			continue;
		case FP_DRAIN:
			ucmd->buttons = ucmd->buttons & ~(held | BUTTON_ATTACK | BUTTON_ALT_ATTACK) | BUTTON_FORCE_DRAIN;
			continue;
		case FP_HEAL:
			ForceHeal(self);
			break;
		case FP_SPEED:
			ForceSpeed(self, 0);
			break;
		case FP_PUSH:
		case FP_PULL:
			ForceThrow(self, power == FP_PULL ? qtrue : qfalse);
			break;
		case FP_TELEPATHY:
			ForceTelepathy(self);
			break;
		case FP_RAGE:
			ForceRage(self);
			break;
		case FP_PROTECT:
			ForceProtect(self);
			break;
		case FP_ABSORB:
			ForceAbsorb(self);
			break;
		case FP_DESTRUCTION:
			ForceDestruction(self);
			break;
		case FP_STASIS:
			ForceStasis(self);
			break;
		case FP_DEADLYSIGHT:
			ForceDeadlySight(self);
			break;
		case FP_PROJECTION:
			ForceProjection(self);
			break;
		case FP_DARK_STASIS:
			ForceDarkStasis(self);
			break;
		case FP_BLAST:
			ForceBlast(self);
			break;
		default:
			break;
		}
		self->client->forcePowersForced &= ~(1 << power);
	}
}

// SP's refill (wp_saber.c WP_ForcePowersUpdate): a point every 150 ms while no power is in use, also when he runs, jumps or
// fights; more when he rests or crouches, slowly while he holds the block
static void WP_ForceRefillSP(gentity_t* self)
{
	playerState_t* ps = &self->client->ps;
	const int rate = self->NPC && self->NPC->forceRegenRate > 0 ? self->NPC->forceRegenRate : 100;
	int wait = rate;

	if (ps->fd.forcePowerRegenDebounceTime >= level.time)
	{
		return;
	}
	WP_ForcePowerRegenerate(self, (self->NPC && self->NPC->forceRegenAmount > 0 ? self->NPC->forceRegenAmount : 1)
		* (ps->powerups[PW_FORCE_BOON] ? 3 : 1));

	if (ps->fd.forcePower > BLOCKPOINTS_FATIGUE)
	{
		ps->userInt3 &= ~(1 << FLAG_FATIGUED);
	}
	if (self->s.number >= MAX_CLIENTS)
	{
		wait += ps->fd.forceRageRecoveryTime >= level.time ? rate : ps->saberInFlight ? 2000 : 0;
	}
	else if (!PM_InKnockDown(ps) && WalkCheck(self) && ps->weaponTime <= 0 && ps->groundEntityNum != ENTITYNUM_NONE
		&& !PM_SaberInBounce(ps->saberMove) && !PM_SaberInMassiveBounce(ps->torsoAnim)
		&& ps->legsAnim != BOTH_ROLL_STAB && ps->torsoAnim != BOTH_ROLL_STAB)
	{
		if (PM_RestAnim(ps->legsAnim))
		{
			WP_ForcePowerRegenerate(self, 4);
			BG_ReduceSaberMishapLevel(ps);
			ps->powerups[PW_MEDITATE] = level.time + ps->torsoTimer + 3000;
		}
		else if (PM_CrouchAnim(ps->legsAnim))
		{
			WP_ForcePowerRegenerate(self, 2);
			BG_ReduceSaberMishapLevel(ps);
		}
		else
		{
			wait += ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK ? 2000 : ps->powerups[PW_CLOAKED] ? rate : 0;
		}
	}
	ps->fd.forcePowerRegenDebounceTime = level.time + WP_SPTime(wait);
}

// his arm still holds the pose of a grip, the lightning or a drain: the release clip comes first (bg_pmove.c PM_ReleaseForceHold)
static qboolean WP_InForceHoldPose(const gentity_t* self)
{
	switch (BG_UnstyleAnim(self->client->ps.torsoAnim))
	{
	case BOTH_FORCELIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCELIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_DRAIN_HOLD:
	case BOTH_FORCEGRIP_HOLD:
		return qtrue;
	default:
		return qfalse;
	}
}

// SP: the lightning and a drain run for their time (forcePowerDuration), at level 1 whether he holds the key or not, above it
// for half a second after he let go of it
static qboolean WP_RunsOn(const gentity_t* self, const forcePowers_t power)
{
	return (bg_spForce || self->s.number >= MAX_CLIENTS) && self->client->ps.fd.forcePowerDuration[power] > level.time ? qtrue : qfalse;
}

// SP (G_CheckClampUcmd): who lies on the ground or is getting up presses no key, so he neither grips nor holds on
static qboolean WP_LiesWithoutKeys(const gentity_t* self)
{
	return (bg_spForce || self->s.number >= MAX_CLIENTS) && PM_InKnockDown(&self->client->ps) ? qtrue : qfalse;
}

void WP_ForcePowersUpdate(gentity_t* self, usercmd_t* ucmd)
{
	usercmd_t no_keys = { 0 };
	// (these game types have rules of their own for the refill)
	const qboolean sp_refill = bg_spForce && level.gametype != GT_HOLOCRON && level.gametype != GT_JEDIMASTER
		&& level.gametype != GT_SIEGE ? qtrue : qfalse;
	qboolean using_force = qfalse;
	int i = 0;
	int prepower = 0;

	//see if any force powers are running
	if (!self)
	{
		return;
	}

	if (!self->client)
	{
		return;
	}

	// (2026-12-27) the light that comes with PW_MEDITATE, as SP: only while he has more than 80 Force
	self->client->ps.powerups[PW_MEDITATE_LIGHT] = self->client->ps.powerups[PW_MEDITATE] > level.time
		&& self->client->ps.fd.forcePower > 80 ? self->client->ps.powerups[PW_MEDITATE] : 0;

	// a Repulse blast due at its throw frame, the saber back on after the throw
	SJE_RepulsePending(self);

	// a Force Projection copy fades away
	if (G_IsForceProjection(self) && SJE_ProjectionThink(self))
	{
		return; // gone
	}

	if (self->r.svFlags & SVF_BOT && !Bot_Is_Allowed_to_use_force(self))
	{
		return;
	}

	if (self->client->ps.pm_flags & PMF_FOLLOW)
	{
		//not a "real" game client, it's a spectator following someone
		return;
	}
	if (self->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}

	// (SP: a power in use, as far as the refill goes)
	const qboolean pulling = bg_spForce && self->s.number < MAX_CLIENTS
		&& self->client->ps.fd.forcePowerDebounce[FP_PULL] > level.time ? qtrue : qfalse;

	//The stance in relation to power level is no longer applicable with the crazy new akimbo/staff stances.
	if (!self->client->ps.fd.saberAnimLevel)
	{
		self->client->ps.fd.saberAnimLevel = FORCE_LEVEL_1;
	}

	if (self->client->ps.fd.forcePowerSelected < 0 || self->client->ps.fd.forcePowerSelected >= NUM_FORCE_POWERS)
	{
		//bad
		self->client->ps.fd.forcePowerSelected = 0;
	}
	if (self->client->ps.fd.forcePower <= self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD)
	{
		//Pop the Fatigued flag
		self->client->ps.userInt3 |= 1 << FLAG_FATIGUED;
	}

	if ((self->client->sess.selectedFP != self->client->ps.fd.forcePowerSelected ||
		self->client->sess.saberLevel != self->client->ps.fd.saberAnimLevel) &&
		!(self->r.svFlags & SVF_BOT))
	{
		if (self->client->sess.updateUITime < level.time)
		{
			//a bit hackish, but we don't want the client to flood with userinfo updates if they rapidly cycle
			//through their force powers or saber attack levels

			self->client->sess.selectedFP = self->client->ps.fd.forcePowerSelected;
			self->client->sess.saberLevel = self->client->ps.fd.saberAnimLevel;
		}
	}

	if (!g_LastFrameTime)
	{
		g_LastFrameTime = level.time;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN)
	{
		self->client->ps.zoomFov = 0;
		self->client->ps.zoomMode = 0;
		self->client->ps.zoomLocked = qfalse;
		self->client->ps.zoomTime = 0;
	}

	if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN &&
		self->client->ps.forceHandExtendTime >= level.time)
	{
		self->client->ps.saberMove = 0;
		self->client->ps.saberBlocking = 0;
		self->client->ps.saberBlocked = 0;
		self->client->ps.weaponTime = 0;
		self->client->ps.weaponstate = WEAPON_READY;
	}
	else if (self->client->ps.forceHandExtend != HANDEXTEND_NONE &&
		self->client->ps.forceHandExtendTime < level.time)
	{
		if (self->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN &&
			!self->client->ps.forceDodgeAnim)
		{
			if (self->health < 1 || self->client->ps.eFlags & EF_DEAD)
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else if (G_SpecialRollGetup(self))
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else
			{
				//hmm.. ok.. no more getting up on your own, you've gotta push something, unless..
				if (level.time - self->client->ps.forceHandExtendTime > 4000)
				{
					//4 seconds elapsed, I guess they're too dumb to push something to get up!
					if (self->client->pers.cmd.upmove &&
						self->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)
					{
						//force getup
						if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
						{
							//short burst
							G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
						}
						else
						{
							//holding it
							G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
						}
						self->client->ps.forceDodgeAnim = 2;
						self->client->ps.forceHandExtendTime = level.time + 500;
					}
					else if (self->client->ps.quickerGetup)
					{
						G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
						self->client->ps.forceDodgeAnim = 3;
						self->client->ps.forceHandExtendTime = level.time + 500;
						self->client->ps.velocity[2] = 300;
					}
					else
					{
						self->client->ps.forceDodgeAnim = 1;
						self->client->ps.forceHandExtendTime = level.time + 1000;
					}
				}
			}
			self->client->ps.quickerGetup = qfalse;
		}
		else if (self->client->ps.forceHandExtend == HANDEXTEND_POSTTHROWN)
		{
			if (self->health < 1 || self->client->ps.eFlags & EF_DEAD)
			{
				self->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
			else if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !self->client->ps.forceDodgeAnim)
			{
				self->client->ps.forceDodgeAnim = 1;
				self->client->ps.forceHandExtendTime = level.time + 1000;
				G_EntitySound(self, CHAN_VOICE, G_SoundIndex("*jump1.wav"));
				self->client->ps.velocity[2] = 100;
			}
			else if (!self->client->ps.forceDodgeAnim)
			{
				self->client->ps.forceHandExtendTime = level.time + 100;
			}
			else
			{
				self->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
			}
		}
		else if (self->client->ps.forceHandExtend == HANDEXTEND_DODGE
			|| (bg_spForce || self->s.eType == ET_NPC) && (self->client->ps.forceHandExtend == HANDEXTEND_FORCEPUSH
				|| self->client->ps.forceHandExtend == HANDEXTEND_FORCEPULL
				|| self->client->ps.forceHandExtend == HANDEXTEND_FORCE_HOLD && !WP_InForceHoldPose(self)))
		{
			//don't do the HANDEXTEND_WEAPONREADY since it screws up our saber block code.
			//(in missions he is ready at once after a push, a pull or a power he held too, as in SP, an NPC in every game)
			self->client->ps.forceHandExtend = HANDEXTEND_NONE;
		}
		else
		{
			self->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
		}
	}

	if (level.gametype == GT_HOLOCRON)
	{
		HolocronUpdate(self);
	}
	else
	{
		HolocronUpdate_GiftMode(self);
	}

	if (level.gametype == GT_JEDIMASTER)
	{
		JediMasterUpdate(self);
	}

	SeekerDroneUpdate(self);

	if (self->client->ps.powerups[PW_FORCE_BOON])
	{
		prepower = self->client->ps.fd.forcePower;
	}

	if (self && self->client && (BG_HasYsalamiri(level.gametype, &self->client->ps) ||
		self->client->ps.fd.forceDeactivateAll || self->client->tempSpectate >= level.time))
	{
		//has ysalamiri->. or we want to forcefully stop all his active powers
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION)
			{
				WP_ForcePowerStop(self, i);
			}

			i++;
		}

		if (self->client->tempSpectate >= level.time)
		{
			self->client->ps.fd.forcePower = 100;
			self->client->ps.fd.forceRageRecoveryTime = 0;
			self->client->ps.fd.forceSpeedRecoveryTime = 0;
		}

		self->client->ps.fd.forceDeactivateAll = 0;

		if (self->client->ps.fd.forceJumpCharge)
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			self->client->ps.fd.forceJumpCharge = 0;
		}
	}
	else
	{
		//otherwise just do a check through them all to see if they need to be stopped for any reason.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			if (self->client->ps.fd.forcePowersActive & 1 << i && i != FP_LEVITATION &&
				!BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, i))
			{
				WP_ForcePowerStop(self, i);
			}

			i++;
		}
	}

	if (self->client->ps.powerups[PW_FORCE_ENLIGHTENED_LIGHT] || self->client->ps.powerups[PW_FORCE_ENLIGHTENED_DARK])
	{
		//enlightenment
		if (!self->client->ps.fd.forceUsingAdded)
		{
			i = 0;

			while (i < NUM_FORCE_POWERS)
			{
				self->client->ps.fd.forcePowerBaseLevel[i] = self->client->ps.fd.forcePowerLevel[i];

				if (!force_power_dark_light[i] ||
					self->client->ps.fd.forceSide == force_power_dark_light[i])
				{
					self->client->ps.fd.forcePowerLevel[i] = FORCE_LEVEL_3;
					self->client->ps.fd.forcePowersKnown |= 1 << i;
				}

				i++;
			}

			self->client->ps.fd.forceUsingAdded = 1;
		}
	}
	else if (self->client->ps.fd.forceUsingAdded)
	{
		//we don't have enlightenment but we're still using enlightened powers, so clear them back to how they should be.
		i = 0;

		while (i < NUM_FORCE_POWERS)
		{
			self->client->ps.fd.forcePowerLevel[i] = self->client->ps.fd.forcePowerBaseLevel[i];
			if (!self->client->ps.fd.forcePowerLevel[i])
			{
				if (self->client->ps.fd.forcePowersActive & 1 << i)
				{
					WP_ForcePowerStop(self, i);
				}
				self->client->ps.fd.forcePowersKnown &= ~(1 << i);
			}

			i++;
		}

		self->client->ps.fd.forceUsingAdded = 0;
	}

	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_TELEPATHY))
	{
		//clear the mindtrick index values
		self->client->ps.fd.forceMindtrickTargetIndex = 0;
		self->client->ps.fd.forceMindtrickTargetIndex2 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex3 = 0;
		self->client->ps.fd.forceMindtrickTargetIndex4 = 0;
	}

	if (self->health < 1)
	{
		self->client->ps.fd.forceGripBeingGripped = 0;
	}

	if (self->client->ps.fd.forceGripBeingGripped > level.time)
	{
		self->client->ps.fd.forceGripCripple = 1;

		//keep the saber off during this period
		if (self->client->ps.weapon == WP_SABER && !BG_SabersOff(&self->client->ps))
		{
			Cmd_ToggleSaber_f(self);
			if (self->client->ps.saberHolstered)
			{
				WP_GripPutOut(self, qtrue);
			}
		}
	}
	else
	{
		// (2026-12-26) or half a second after the lightning strike put it out (WP_Struck)
		const qboolean freed = gripPutOut[self->s.number]
			&& (self->client->ps.fd.forceGripCripple || gripPutOut[self->s.number] < level.time - 500) ? qtrue : qfalse;
		if (self->client->ps.fd.forceGripCripple || gripPutOut[self->s.number] < level.time - 500)
		{
			// (the level 3 arc and the grasp put the blade out a frame before he counts as gripped)
			WP_GripPutOut(self, qfalse);
		}
		self->client->ps.fd.forceGripCripple = 0;

		// (2026-12-23) free again, and his enemy is still there: he lights the blade the grip had put out. The AI only lights it
		// on its way to the enemy or to strike; within 128 units it did neither and kept its distance unarmed, up to 18 s
		if (freed && self->NPC && self->health > 0 && self->enemy && self->enemy->inuse && self->enemy->health > 0
			&& !in_camera && self->NPC->behaviorState != BS_CINEMATIC)
		{
			WP_ActivateSaber(self);
		}
	}

	if (self->client->ps.fd.forceJumpSound)
	{
		if (self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			//short burst
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
		}
		else
		{
			//holding it
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEJUMP);
		}
		self->client->ps.fd.forceJumpSound = 0;
	}

	if (self->client->ps.fd.forceGripCripple)
	{
		if (self->client->ps.fd.forceGripSoundTime < level.time)
		{
			G_PreDefSound(self->client->ps.origin, PDSOUND_FORCEGRIP);
			self->client->ps.fd.forceGripSoundTime = level.time + 1000;
		}
	}

	if (self->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
	{
		self->client->ps.powerups[PW_SPEED] = level.time + 100;
	}

	if (self->health <= 0)
	{
		//if dead, deactivate any active force powers
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (self->client->ps.fd.forcePowerDuration[i] || self->client->ps.fd.forcePowersActive & 1 << i)
			{
				WP_ForcePowerStop(self, i);
				self->client->ps.fd.forcePowerDuration[i] = 0;
			}
		}
		goto powersetcheck;
	}

	WP_GripReachEnd(self);

	if (WP_LiesWithoutKeys(self))
	{
		no_keys = *ucmd;
		no_keys.buttons = 0;
		ucmd = &no_keys;
	}
	WP_CheckForcedPowers(self, ucmd);

	if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		self->client->fjDidJump = qfalse;
	}

	if (self->client->ps.fd.forceJumpCharge && self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->
		fjDidJump)
	{
		//this was for the "charge" jump method... I guess
		if (ucmd->upmove < 10 && (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected !=
			FP_LEVITATION))
		{
			G_MuteSound(self->client->ps.fd.killSoundEntIndex[TRACK_CHANNEL_1 - 50], CHAN_VOICE);
			self->client->ps.fd.forceJumpCharge = 0;
		}
	}

#ifndef METROID_JUMP
	else if ((ucmd->upmove > 10) && (self->client->ps.pm_flags & PMF_JUMP_HELD) && self->client->ps.groundTime && (level.time - self->client->ps.groundTime) > 150 && !BG_HasYsalamiri(level.gametype, &self->client->ps) && BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, FP_LEVITATION))
	{//just charging up
		ForceJumpCharge(self, ucmd);
	}
	else if (ucmd->upmove < 10 && self->client->ps.groundEntityNum == ENTITYNUM_NONE && self->client->ps.fd.forceJumpCharge)
	{
		self->client->ps.pm_flags &= ~(PMF_JUMP_HELD);
	}
#endif

	if (!(self->client->ps.pm_flags & PMF_JUMP_HELD) && self->client->ps.fd.forceJumpCharge)
	{
		if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_LEVITATION)
		{
			WP_DoSpecificPower(self, ucmd, FP_LEVITATION);
		}
	}

	if (self->client->flameTime > level.time)
	{
		//flamethrower is active, flip active flamethrower flag
		if (self->client->ps.jetpackFuel < 15)
		{
			//not enough gas, turn it off.
			self->client->flameTime = 0;
			self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
		}
		else
		{
			//fire flamethrower
			self->client->ps.PlayerEffectFlags |= 1 << PEF_FLAMING;
			self->client->ps.forceHandExtend = HANDEXTEND_FLAMETHROWER_HOLD;
			self->client->ps.forceHandExtendTime = level.time + 100;

			if (FlamethrowerDebounceTime == level.time //someone already advanced the timer this frame
				|| level.time - FlamethrowerDebounceTime >= FLAMETHROWERDEBOUNCE)
			{
				G_Sound(self, CHAN_WEAPON, G_SoundIndex("sound/effects/fireburst"));
				Flamethrower_Fire(self);
				FlamethrowerDebounceTime = level.time;

				if (!(self->r.svFlags & SVF_BOT))
				{
					self->client->ps.jetpackFuel -= FLAMETHROWER_FUELCOST;
				}
			}
		}
	}
	else
	{
		self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
	}

	if (self->client->pers.botclass == BCLASS_MANDOLORIAN
		|| self->client->pers.botclass == BCLASS_JANGO_NOJP
		|| self->client->pers.botclass == BCLASS_BOBAFETT
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
		|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		//Boba Fett
		if (ucmd->buttons & BUTTON_FORCEGRIP)
		{
			//start wrist laser
			Boba_FireWristMissile(self, BOBA_MISSILE_LASER);
			return;
		}
		if (self->client->ps.fd.forcePowerDuration[FP_GRIP])
		{
			Boba_EndWristMissile(self, BOBA_MISSILE_LASER);
			return;
		}
	}
	else if (ucmd->buttons & BUTTON_FORCEGRIP)
	{
		//grip is one of the powers with its own button.. if it's held, call the specific grip power function.
		WP_DoSpecificPower(self, ucmd, FP_GRIP);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_GRIP
			&& !(bg_spForce && self->client->ps.fd.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)) // (SP: it runs for its time)
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_GRIP)
			{
				WP_ForcePowerStop(self, FP_GRIP);
			}
		}
	}

	if ((IsPressingDashButton(self) == qtrue))
	{// Dash is also a power with its own button,so just check if the button is being held and call the function if it is.
		if (self->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_0)
		{
			ForceSpeedDash(self);
		}
		else
		{
			ForceSpeedHop(self);
		}
	}

	if (ucmd->buttons & BUTTON_FORCE_LIGHTNING)
	{
		//lightning
		WP_DoSpecificPower(self, ucmd, FP_LIGHTNING);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING
			&& !WP_RunsOn(self, FP_LIGHTNING))
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_LIGHTNING)
			{
				WP_ForcePowerStop(self, FP_LIGHTNING);
			}
		}
	}

	if (ucmd->buttons & BUTTON_FORCE_DRAIN)
	{
		//drain
		WP_DoSpecificPower(self, ucmd, FP_DRAIN);
	}
	else
	{
		//see if we're using it generically.. if not, stop.
		if (self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN
			&& !WP_RunsOn(self, FP_DRAIN))
		{
			if (!(ucmd->buttons & BUTTON_FORCEPOWER) || self->client->ps.fd.forcePowerSelected != FP_DRAIN)
			{
				WP_ForcePowerStop(self, FP_DRAIN);
			}
		}
	}

	if (ucmd->buttons & BUTTON_FORCEPOWER &&
		BG_CanUseFPNow(level.gametype, &self->client->ps, level.time, self->client->ps.fd.forcePowerSelected))
	{
		if (self->client->ps.fd.forcePowerSelected == FP_LEVITATION)
			ForceJumpCharge(self, ucmd);
		else
		{
			WP_DoSpecificPower(self, ucmd, self->client->ps.fd.forcePowerSelected);
		}
	}
	else
	{
		self->client->ps.fd.forceButtonNeedRelease = 0;
	}

	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (self->client->ps.fd.forcePowerDuration[i])
		{
			if (self->client->ps.fd.forcePowerDuration[i] < level.time)
			{
				if (self->client->ps.fd.forcePowersActive & 1 << i)
				{
					//turn it off
					WP_ForcePowerStop(self, i);
				}
				self->client->ps.fd.forcePowerDuration[i] = 0;
			}
		}
		if (self->client->ps.fd.forcePowersActive & 1 << i)
		{
			if (i != FP_REPULSE || self->client->repulseChargeStart) // (after the release the bit only keeps him up, SJE_RepulsePending)
			{
				using_force = qtrue;
			}
			wp_force_power_run(self, i, ucmd);
		}
	}

	if (!(self->client->ps.fd.forcePowersActive & (1 << FP_DRAIN | 1 << FP_LIGHTNING)))
	{
		self->client->force.commands = 0;
	}
	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_DRAIN))
	{
		self->client->force.drainDebounce = level.time;
	}
	if (!(self->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING))
	{
		self->client->force.lightningDebounce = level.time;
	}
	if (self->client->ps.saberInFlight)
	{
		const int saberEntNum = self->client->ps.saberEntityNum;

		// Valid entity index? (0 = player, ignore)
		if (saberEntNum > 0 && saberEntNum < ENTITYNUM_NONE)
		{
			gentity_t* saberEnt = &g_entities[saberEntNum];

			// Saber is still flying (linear trajectory)
			if (saberEnt->s.pos.trType == TR_LINEAR && !sp_refill)
			{
				using_force = qtrue;
			}
		}
	}
	if (PM_ForceUsingSaberAnim(self->client->ps.torsoAnim)
		|| sp_refill && PM_SaberInnonblockableAttack(self->client->ps.torsoAnim))
	{
		using_force = qtrue;
	}

	const qboolean is_holding_block_button_and_attack = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button = ((self->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	if (sp_refill)
	{
		if (!using_force && !pulling)
		{
			WP_ForceRefillSP(self);
		}
	}
	else if (!using_force
		&& !PM_InKnockDown(&self->client->ps)
		&& WalkCheck(self)
		&& self->client->ps.weaponTime <= 0
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// regen loop: 1 point per half-second baseline
		while (self->client->ps.fd.forcePowerRegenDebounceTime < level.time)
		{
			int regenAmount = 0;
			int regenDelay = 0;

			// --- Special gametype: Holocron ---
			if (level.gametype == GT_HOLOCRON && !g_maxHolocronCarry.value)
			{
				int holoregen = 0;
				for (int i = 0; i < NUM_FORCE_POWERS; i++)
				{
					if (self->client->ps.holocronsCarried[i])
						holoregen++;
				}
				regenAmount = holoregen;
			}
			else
			{
				// --- Normal regen rules ---
				if (self->client->ps.powerups[PW_FORCE_BOON])
				{
					regenAmount = 6;
				}
				else if (self->client->ps.isJediMaster && level.gametype == GT_JEDIMASTER)
				{
					regenAmount = 4;
				}
				else if (PM_RestAnim(self->client->ps.legsAnim))
				{
					regenAmount = 10;
					BG_ReduceSaberMishapLevel(&self->client->ps);
					self->client->ps.powerups[PW_MEDITATE] =
						level.time + self->client->ps.torsoTimer + 3000;
				}
				else if (PM_CrouchAnim(self->client->ps.legsAnim))
				{
					regenAmount = 8;
					BG_ReduceSaberMishapLevel(&self->client->ps);
				}
				else if (is_holding_block_button || is_holding_block_button_and_attack)
				{
					regenAmount = 1;
					regenDelay = 2000;
				}
				else if (self->client->ps.saberInFlight)
				{
					regenAmount = 1;
					regenDelay = 2000;
				}
				else if (PM_SaberInAttack(self->client->ps.saberMove)
					|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
					|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
					|| PM_SaberInParry(self->client->ps.saberMove)
					|| PM_SaberInReturn(self->client->ps.saberMove))
				{
					regenAmount = 1;
					regenDelay = 4000;
				}
				else if (self->client->pers.botclass == BCLASS_FORCE_DARK_NO_SABER
					|| self->client->pers.botclass == BCLASS_FORCE_LIGHT_NO_SABER)
				{
					regenAmount = 5;
				}
				else
				{
					regenAmount = 0;
				}
			}

			// Apply the regen
			WP_ForcePowerRegenerate(self, regenAmount);

			// --- Apply regen delay (gametype‑dependent) ---
			if (regenDelay == 0)
			{
				// default regen delay rules
				if (level.gametype == GT_SIEGE)
				{
					if (self->client->holdingObjectiveItem &&
						g_entities[self->client->holdingObjectiveItem].inuse &&
						g_entities[self->client->holdingObjectiveItem].genericValue15)
					{
						regenDelay = 7000;
					}
					else if (self->client->siegeClass != -1 &&
						(bgSiegeClasses[self->client->siegeClass].classflags & (1 << CFL_FASTFORCEREGEN)))
					{
						regenDelay = Q_max(g_forceRegenTime.integer * 0.2f, 1);
					}
					else
					{
						regenDelay = Q_max(g_forceRegenTime.integer, 1);
					}
				}
				else if (level.gametype == GT_POWERDUEL &&
					self->client->sess.duelTeam == DUELTEAM_LONE)
				{
					if (duel_fraglimit.integer)
					{
						float scale = 0.6f + (0.3f * (float)self->client->sess.wins /
							(float)duel_fraglimit.integer);
						regenDelay = Q_max(g_forceRegenTime.integer * scale, 1);
					}
					else
					{
						regenDelay = Q_max(g_forceRegenTime.integer * 0.7f, 1);
					}
				}
				else
				{
					regenDelay = Q_max(g_forceRegenTime.integer, 1);
				}
			}

			self->client->ps.fd.forcePowerRegenDebounceTime += regenDelay;
		}

		// Cancel fatigue if FP is high enough
		if (self->client->ps.fd.forcePower >
			self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD)
		{
			self->client->ps.userInt3 &= ~(1 << FLAG_FATIGUED);
		}
	}
	else
	{
		// Reset regen timer when using force or unable to regen
		self->client->ps.fd.forcePowerRegenDebounceTime = level.time;
	}

	if (self->client->DodgeDebounce < level.time
		&& !BG_InSlowBounce(&self->client->ps) && !PM_SaberInBrokenParry(self->client->ps.saberMove)
		&& !PM_InKnockDown(&self->client->ps) && self->client->ps.forceHandExtend != HANDEXTEND_DODGE
		&& self->client->ps.saberLockTime < level.time //not in a saber lock.
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE //can't regen while in the air.
		&& WalkCheck(self))
	{
		if (self->client->ps.fd.forcePower > self->client->ps.fd.forcePowerMax * FATIGUEDTHRESHHOLD + 1
			&& self->client->ps.stats[STAT_DODGE] < self->client->ps.stats[STAT_MAX_DODGE])
		{
			//you have enough fatigue to transfer to Dodge
			if (self->client->ps.stats[STAT_MAX_DODGE] - self->client->ps.stats[STAT_DODGE] < DODGE_FATIGUE)
			{
				self->client->ps.stats[STAT_DODGE] = self->client->ps.stats[STAT_MAX_DODGE];
			}
			else
			{
				self->client->ps.stats[STAT_DODGE] += DODGE_FATIGUE;
			}
			self->client->ps.fd.forcePower--;
		}

		self->client->DodgeDebounce = level.time + g_dodgeRegenTime.integer;
	}

	// SP: tiredness goes once a second and only while he does not hold block (g_active.c ClientTimerActions), which MP does as
	// well. This second way (g_mishapRegenTime) went on through his swings and behind his block
	if (!bg_spSaber && self->client->MishapDebounce < level.time
		&& !BG_InSlowBounce(&self->client->ps) && !PM_SaberInBrokenParry(self->client->ps.saberMove)
		&& !PM_InKnockDown(&self->client->ps) && self->client->ps.forceHandExtend != HANDEXTEND_DODGE
		&& self->client->ps.saberLockTime < level.time //not in a saber lock.
		&& self->client->ps.groundEntityNum != ENTITYNUM_NONE) //can't regen while in the air.
	{
		if (self->client->ps.saberFatigueChainCount > MISHAPLEVEL_NONE)
		{
			self->client->ps.saberFatigueChainCount--;
		}

		if (self->client->ps.weapon == WP_SABER)
		{
			//saberer regens slower since they use MP differently
			if (self->client->ps.fd.saberAnimLevel == SS_MEDIUM)
			{
				//yellow style is more "centered" and recovers MP faster.
				self->client->MishapDebounce = level.time + g_mishapRegenTime.integer * .75;
			}
			else
			{
				self->client->MishapDebounce = level.time + g_mishapRegenTime.integer;
			}
		}
		else
		{
			//gunner regen faster
			self->client->MishapDebounce = level.time + g_mishapRegenTime.integer / 5;
		}
	}

powersetcheck:

	if (prepower && self->client->ps.fd.forcePower < prepower)
	{
		int dif = (prepower - self->client->ps.fd.forcePower) / 2;
		if (dif < 1)
		{
			dif = 1;
		}

		self->client->ps.fd.forcePower = prepower - dif;
	}
}

void WP_NPCBlockPointsRegen(const gentity_t* ent)
{
	static int next_point[MAX_GENTITIES];
	gclient_t* client = ent->client;
	const int n = ent->s.number;

	if (!client || n < 0 || n >= MAX_GENTITIES || client->ps.fd.blockPoints >= BLOCK_POINTS_MAX)
	{
		return;
	}
	if (ent->flags & FL_BLOCKPOINTMODE)
	{
		client->ps.fd.blockPoints = BLOCK_POINTS_MAX;
		return;
	}
	if (next_point[n] - level.time > 2000)
	{
		// a time left over from an earlier map (level.time restarted)
		next_point[n] = 0;
	}
	if (level.time < next_point[n])
	{
		return;
	}
	next_point[n] = level.time + 2000;

	if (!PM_SaberInMassiveBounce(client->ps.torsoAnim)
		&& !BG_InSlowBounce(&client->ps)
		&& !PM_InKnockDown(&client->ps)
		&& !PM_SaberInBrokenParry(client->ps.saberMove)
		&& client->ps.saberBlockingTime < level.time)
	{
		client->ps.fd.blockPoints++;
	}
}