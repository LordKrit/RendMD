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

#include "game/shr_names.h"

// AI_Jedi for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/AI_Jedi.cpp and codemp/game/NPC_AI_Jedi.c.

#include "game/g_npcshared.h"

#include "game/b_local.h"
#ifdef SP_GAME
#include "game/anims.h"
#include "game/wp_saber.h"
#include "qcommon/tri_coll_test.h"
#include "game/g_navigator.h"
#include "cgame/cg_local.h"
#include "game/g_functions.h"
#include <qcommon/q_math.h>
#include "game/bg_public.h"
#include <qcommon/q_shared.h>
#include <cmath>
#include <cgame/cg_camera.h>
#include "game/ai.h"
#include "game/bstate.h"
#include "game/b_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/hitlocs.h"
#include "game/statindex.h"
#include "game/surfaceflags.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <rd-common/mdx_format.h>
#include <qcommon/q_color.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2019 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

extern int WP_SaberAITurtleTime(const gentity_t* enemy); // wp_saberblocking.cpp, saber read pack (2026-11-22)
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void WP_KnockdownTurret(gentity_t* pas);
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length = qfalse);
extern qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
#else
#include "game/NPC_steer.h"
#include "game/g_nav.h"
#include "game/anims.h"
#include "game/w_saber.h"
extern void G_PosedEyePoint(const gentity_t* ent, vec3_t point); // g_ICARUScb.c

#define	REALIZE_THRESHOLD	0.6f

extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, int mod);

extern int WP_GetVelocityForForceJump(const gentity_t* self, vec3_t jump_vel, const usercmd_t* ucmd);

static int jediSpeechDebounceTime[NPCTEAM_NUM_TEAMS]; //used to stop several jedi from speaking all at once
// playerTeam as an index into it (NPCTEAM_SOLO was past the end of the old TEAM_NUM_TEAMS array)
#define JEDI_SPEECH_TEAM(team) ((unsigned)(team) < NPCTEAM_NUM_TEAMS ? (team) : NPCTEAM_FREE)
//Local state enums
enum
{
	LSTATE_NONE = 0,
	LSTATE_UNDERFIRE,
	LSTATE_INVESTIGATE,
};

enum
{
	BTS_NONE,

	// Attack
	//--------
	BTS_RIFLE,
	// Uses Jedi / Seeker Movement
	BTS_MISSILE,
	// Uses Jedi / Seeker Movement
	BTS_SNIPER,
	// Uses Special Movement Internal To This File
	BTS_FLAMETHROW,
	// Locked In Place
	// Waiting
	//---------
	BTS_AMBUSHWAIT,
	// Goto CP & Wait

	BTS_MAX
};

extern qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc);
extern void AddNPCBlockPointBonus(const gentity_t* self);
// SP's g_SerenityJediEngineMode: MP always uses mode 2 (block points)
int jedi_engine_mode = 2;

// ---- SP top-level declarations (ported) ----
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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2019 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

//Externs

//Locals

/*
-------------------------
jedi_saber_block

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////

/*
-------------------------
npc_bs_jedi_follow_leader
-------------------------
*/

/*
-------------------------
Jedi_Attack
-------------------------
*/

// =====================================================
// Jedi_Attack Cinematic Hybrid System
// =====================================================

// =====================
// Combo Container
// =====================

typedef struct saberCombo_s
{
	qboolean          valid;
	saberMoveName_t  moves[4];
	int               length;
	qboolean          useForcePushFinisher;
} saberCombo_t;

// =====================
// Cinematic Signature Combos
// =====================

// Fast style (agile, mostly directional, occasional acrobatics)
static const saberMoveName_t s_fastSignatureCombos[][4] =
{
	// Pure directional, quick exchanges
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },

	// Directional into light acrobatic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_A_LUNGE,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_FLIP_SLASH,   LS_NONE },

	// Slightly more cinematic: special in the middle, directional close
	{ LS_A_FLIP_STAB, LS_A_R2L, LS_A_T2B,        LS_NONE }
};

// Medium style (balanced, classic Jedi duelist)
static const saberMoveName_t s_mediumSignatureCombos[][4] =
{
	// Core directional chains
	{ LS_A_TL2BR, LS_A_L2R,   LS_A_TR2BL,        LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_A_R2L,          LS_NONE },

	// Directional into a controlled special finisher
	{ LS_A_TL2BR, LS_A_TR2BL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_L2R,   LS_A_R2L,   LS_A_BACKFLIP_ATK, LS_NONE },

	// Slightly more cinematic: special in the middle
	{ LS_A_LUNGE, LS_A_R2L,   LS_A_T2B,          LS_NONE }
};

// Strong style (heavy, aggressive, Sith-like)
static const saberMoveName_t s_strongSignatureCombos[][4] =
{
	// Heavy directional pressure
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,          LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,          LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B,          LS_NONE },

	// Directional into brutal special finisher
	{ LS_A_T2B,   LS_A_BR2TL, LS_SPINATTACK,     LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_A_LUNGE,        LS_NONE },

	// Cinematic: special in the middle, heavy close
	{ LS_A_FLIP_SLASH, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Dual style (flashy, flowing, more specials but still grounded)
static const saberMoveName_t s_dualSignatureCombos[][4] =
{
	// Directional dual chains
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,              LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,              LS_NONE },

	// Dual spin as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_DUAL_SPIN_PROTECT,  LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_SPINATTACK_DUAL,    LS_NONE },

	// Cinematic: special in the middle
	{ LS_SPINATTACK_ALORA, LS_A_R2L, LS_A_T2B,       LS_NONE }
};

// Staff style (wide arcs, Maul-like, a bit more special-heavy)
static const saberMoveName_t s_staffSignatureCombos[][4] =
{
	// Wide directional arcs
	{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },

	// Staff special as finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_STAFF_SOULCAL,  LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_STAFF_SOULCAL,  LS_NONE },

	// Cinematic: special in the middle
	{ LS_STAFF_SOULCAL, LS_A_R2L, LS_A_T2B,      LS_NONE }
};

// Light cinematic pool (shorter, safer)
static const saberMoveName_t s_lightComboPool[][3] =
{
	{ LS_A_L2R,   LS_A_R2L,   LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_NONE },
	{ LS_A_BL2TR, LS_A_BR2TL, LS_NONE },
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE }
};

// Heavy/aggressive pool (longer, riskier)
static const saberMoveName_t s_heavyComboPool[][4] =
{
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,        LS_NONE },
	{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,        LS_NONE },
	{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,        LS_NONE },

	// Occasional cinematic finisher
	{ LS_A_L2R,   LS_A_R2L,   LS_SPINATTACK,   LS_NONE },
	{ LS_A_T2B,   LS_A_BR2TL, LS_A_LUNGE,      LS_NONE }
};

static const saberMoveName_t s_duelistCounterPool[][3] =
{
	{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
	{ LS_A_L2R,   LS_A_T2B,   LS_NONE },
	{ LS_A_TR2BL, LS_A_TL2BR, LS_NONE },

	// Occasional stylish punish
	{ LS_A_LUNGE, LS_A_T2B,   LS_NONE }
};

// =====================
// Counterattack Handler
// =====================
#define AIFLAG_COUNTERATTACK ((1 << 20))
#define AIFLAG_HEAVYCOUNTER ((1 << 21))
#define AIFLAG_RIPOSTE ((1 << 22))
#define AIFLAG_FORCECOUNTER ((1 << 23))
#define AIFLAG_SPINCOUNTER ((1 << 24))

#define	BOBA_FLAMEDURATION			3000

wristWeapon_t missileStates[4] =
{
	{
		BOBA_MISSILE_ROCKET, FP_FIRST, WP_ROCKET_LAUNCHER, qfalse, 1, BOBA_FLAMEDURATION, 150, BOTH_FLAMETHROWER,
		qfalse, qtrue, qtrue
	},
	{
		BOBA_MISSILE_LASER, FP_GRIP, WP_EMPLACED_GUN, qfalse, 5, BOBA_FLAMEDURATION, 150, BOTH_FLAMETHROWER, qfalse,
		qtrue, qtrue
	},
	{ BOBA_MISSILE_DART, FP_FIRST, WP_DISRUPTOR, qfalse, 1, 1500, 200, BOTH_PULL_IMPALE_STAB, qfalse, qfalse, qtrue },
	{ BOBA_MISSILE_VIBROBLADE, FP_DRAIN, WP_MELEE, qfalse, 1, 1000, 100, BOTH_PULL_IMPALE_STAB, qfalse, qfalse, qfalse }
};

////////////////////////////////////////////////////////////////////////////////////////
// Defines
////////////////////////////////////////////////////////////////////////////////////////
#define		BOBA_FLAMEDURATION			3000
#define		BOBA_FLAMETHROWRANGE		128
#define		BOBA_ROCKETRANGEMIN			300
#define		BOBA_ROCKETRANGEMAX			2000
#endif
#ifdef SP_GAME
extern qboolean G_CanKickEntity(const gentity_t* self, const gentity_t* target);
extern saberMoveName_t G_PickAutoKick(const gentity_t* self, const gentity_t* enemy, qboolean store_move);
extern saberMoveName_t g_pick_auto_multi_kick(gentity_t* self, qboolean allow_singles, qboolean store_move);
extern qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, float distScale = 1.0f);

/*
-------------------------
jedi_saber_block

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/
extern cvar_t* g_saberAIDefend; // mode 2: saber NPCs defend first: quick parry re-think, no attack into a swing (2026-11-09)
extern qboolean NPC_IsAlive(const gentity_t* self, const gentity_t* npc);
#else
#define MELEE_DIST_SQUARED 6400

extern qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
extern qboolean NAV_MoveDirSafe(const gentity_t* self, const usercmd_t* cmd, float distScale);

/*
-------------------------
jedi_saber_block

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/
static qboolean enemy_in_striking_range = qfalse;

extern float WP_SpeedOfMissileForWeapon(int wp, qboolean alt_fire);

#define	APEX_HEIGHT		200.0f
#define	JUMP_SPEED		200.0f

extern void RT_FireDecide(void);

#define TWINS_DANGER_DIST_EASY (128.0f*128.0f)
#define TWINS_DANGER_DIST_MEDIUM (192.0f*192.0f)
#define TWINS_DANGER_DIST_HARD (256.0f*256.0f)

extern void WP_Explode(gentity_t* self);

static qboolean jedi_forbidden_kicker(const gentity_t* self);
static qboolean jedi_saber_busy(const gentity_t* self);
void NPC_Jedi_Pain(gentity_t* self, gentity_t* attacker, const int damage);

void Boba_ChangeWeapon(const int wp);
void Boba_FireFlameThrower(gentity_t* self);
static int FP_TableLevel(const int level);
extern qboolean PM_EvasionAnim(const int anim);
extern qboolean PM_EvasionHoldAnim(const int anim);
static qboolean char_is_force_user_attacker(const gentity_t* self);
extern qboolean wp_saber_Off_Dash_Evasion(gentity_t* self, vec3_t hitloc);
#endif
extern qboolean wp_saber_block_check_random(gentity_t* self, vec3_t hitloc);

#ifdef SP_GAME
extern qboolean wp_saber_Off_Dash_Evasion(gentity_t* self, vec3_t hitloc);
extern cvar_t* g_AllowMawKick;
extern cvar_t* g_npcSpecialAttackFreq;

qboolean jedi_forbidden_kicker(const gentity_t* self);
#else
// MP has no "being grasped" / "being drained" flag on the victim (SP EF_FORCE_GRASPED / EF_FORCE_DRAINED)
qboolean jedi_being_grasped(const gentity_t* ent)
{
	if (!ent)
	{
		return qfalse;
	}
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* holder = &g_entities[i];
		if (holder->inuse && holder->client && holder->client->graspEntityNum == ent->s.number + 1)
		{
			return qtrue;
		}
	}
	return qfalse;
}

qboolean jedi_being_drained(const gentity_t* ent)
{
	if (!ent)
	{
		return qfalse;
	}
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* drainer = &g_entities[i];
		if (drainer->inuse && drainer->client && drainer->client->ps.fd.forcePowersActive & 1 << FP_DRAIN
			&& drainer->client->ps.fd.forceDrainEntNum == ent->s.number)
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif

// Difficulty-based special attack helpers
static int jedi_get_kata_cooldown_duration(void)
{
	// Kata cooldown duration based on difficulty
	// Padawan (g_spskill 0): 10-16 seconds (more recovery time)
	// Jedi (g_spskill 1): 7-12 seconds (standard)
	// Jedi Knight / Jedi Master (g_spskill 2): 5-9 seconds (faster attacks)
	switch (SHR_SPSKILL)
	{
	case 0: // Padawan
		return Q_irand(10000, 16000);
	case 1: // Jedi
		return Q_irand(7000, 12000);
	case 2: // Jedi Knight / Jedi Master
	default:
		return Q_irand(5000, 9000);
	}
}

// -----------------------------------------------------------------------------
// Jedi_Animationstyletable
// NPC animation style resolver for Jedi-type entities.
// Cleaned to match the final animFlags_t list and updated Animationstyles_t enum.
// -----------------------------------------------------------------------------
#ifdef SP_GAME
static animFlags_t Jedi_Animationstyletable(const gentity_t* NPC)
{
	animFlags_t flags{};
	if (!NPC || !NPC->client)
	{
		Com_Printf("Jedi_Animationstyletable: NPC or NPC->client is null\n");
		return flags;
	}

	const int style = NPC->client->animationstyle;

	// Helper macro: match either NPC style or cvar override
#define MATCH(s) (style == (s)) // the character's own style only: g_animationstyle no longer overrides it (DH 2026-11-02)

	if (MATCH(CS_DEFAULT))        flags.isDefault = qtrue;
	if (MATCH(CS_ANAKIN))         flags.isAnakin = qtrue;
	if (MATCH(CS_BATTLEDROID))    flags.isBattleDroid = qtrue;
	if (MATCH(CS_BENKENOBI))      flags.isBenKenobi = qtrue;
	if (MATCH(CS_CAL_KESTIS))     flags.isCalKestis = qtrue;
	if (MATCH(CS_CLONETROOPER))   flags.isCloneTrooper = qtrue;
	if (MATCH(CS_DARKFORCES2))    flags.isDarkForces2 = qtrue;
	if (MATCH(CS_COUNT_DOOKU))    flags.isCountDooku = qtrue;
	if (MATCH(CS_GALEN_MAREK) || MATCH(CS_AHSOKA)) flags.isGalenMarek = qtrue; // Ahsoka moves as he does, with her own clips
	if (MATCH(CS_QUI_GON_JINN))   flags.isQuiGonJinn = qtrue;
	if (MATCH(CS_GRIEVOUS) || MATCH(CS_GRIEVOUS4)) flags.isGrievous = qtrue; // (four arms: with his four-armed clips)
	if (MATCH(CS_JANGO))          flags.isJango = qtrue;
	if (MATCH(CS_KOTOR))          flags.isKotor = qtrue;
	if (MATCH(CS_LUKE_SKYWALKER)) flags.isLukeSkywalker = qtrue;
	if (MATCH(CS_MACE_WINDU))     flags.isMaceWindu = qtrue;
	if (MATCH(CS_MAUL))           flags.isMaul = qtrue;
	if (MATCH(CS_MOVIEDUELS))     flags.isMovieDuels = qtrue;
	if (MATCH(CS_OBIWAN))         flags.isObiWan = qtrue;
	if (MATCH(CS_OBIWAN_EP3))     flags.isObiWanEP3 = qtrue;
	if (MATCH(CS_PALPATINE))      flags.isPalpatine = qtrue;
	if (MATCH(CS_REBELS))         flags.isRebels = qtrue;
	if (MATCH(CS_KYLO_REN))       flags.isKyloRen = qtrue;
	if (MATCH(CS_REY))            flags.isRey = qtrue;
	if (MATCH(CS_VADER))          flags.isVader = qtrue;
	if (MATCH(CS_YODA))           flags.isYoda = qtrue;

#undef MATCH

	return flags;
}
#else
animFlags_t Jedi_Animationstyletable(const gentity_t* NPC)
{
	// MP keeps the style in ps.animStyle (bg_public.h animStyle_t)
	return BG_AnimStyleFlags(NPC && NPC->client ? NPC->client->ps.animStyle : ANIMSTYLE_DEFAULT);
}
#endif

// For anims picked at random or by a switch before they are played (melee slaps and kicks): Galen's
// version when the animation style is on, the NPC uses Galen's style and his model has the anim.
static int Jedi_GalenAnim(const gentity_t* self, const int anim)
{
#ifdef SP_GAME
	if (!g_ActivateAnimationStyle || g_ActivateAnimationStyle->integer != 1 || Jedi_Animationstyletable(self).isGalenMarek != qtrue)
	{
#else
	if (!BG_MasterAnimStyleActive() || Jedi_Animationstyletable(self).isGalenMarek != qtrue)
	{
#endif
		return anim;
	}
	int galen_anim = 0;
	switch (anim)
	{
	case BOTH_A7_SLAP_L: galen_anim = BOTH_A7_SLAP_L_GALEN; break;
	case BOTH_A7_SLAP_R: galen_anim = BOTH_A7_SLAP_R_GALEN; break;
	case BOTH_SWEEP_KICK: galen_anim = BOTH_SWEEP_KICK_GALEN; break;
	case BOTH_KICK_F_MD: galen_anim = BOTH_KICK_F_MD_GALEN; break;
	case BOTH_FLYING_KICK: galen_anim = BOTH_FLYING_KICK_GALEN; break;
	default: return anim;
	}
	return SHR_HasAnimation(self, galen_anim) ? galen_anim : anim;
	}

#ifdef SP_GAME
static qboolean enemy_in_striking_range = qfalse;
static int jediSpeechDebounceTime[TEAM_NUM_TEAMS]; //used to stop several jedi from speaking all at once

static qboolean In_field_of_vision(vec3_t viewangles, const float fov, vec3_t angles)
{
#else
//check if said angles are within our fov
int In_field_of_vision(vec3_t viewangles, const float fov, vec3_t angles)
{
#endif
	for (int i = 0; i < 2; i++)
	{
		const float angle = AngleMod(viewangles[i]);
		angles[i] = AngleMod(angles[i]);
		float diff = angles[i] - angle;

		if (angles[i] > angle)
		{
#ifdef SP_GAME
			if (diff > 180.0f)
				diff -= 360.0f;
		}
		else
		{
			if (diff < -180.0f)
				diff += 360.0f;
		}

		if (diff > 0.0f)
		{
			if (diff > fov * 0.5f)
				return qfalse;
		}
		else
		{
			if (diff < -fov * 0.5f)
				return qfalse;
#else
			if (diff > 180.0)
			{
				diff -= 360.0;
			}
		}
		else
		{
			if (diff < -180.0)
			{
				diff += 360.0;
			}
		}
		if (diff > 0.0f)
		{
			if (diff > fov * 0.5)
			{
				return 0;
			}
		}
		else
		{
			if (diff < -fov * 0.5)
			{
				return 0;
			}
#endif
		}
	}

	return qtrue;
}

static qboolean npc_is_sith_lord(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

static qboolean npc_should_not_throw_saber(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
	case CLASS_KYLE:
	case CLASS_LUKE:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

qboolean npc_is_projected(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_PROJECTION:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

qboolean npc_is_light_jedi(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MONMOTHA:
	case CLASS_MORGANKATARN:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

qboolean npc_is_dark_jedi(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ALORA:
	case CLASS_DESANN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_is_jedi(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MORGANKATARN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

static qboolean npc_force_master(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_REBORN:
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

#ifdef SP_GAME
static qboolean npc_is_staff_style(const gentity_t * self)
{
	if (!Q_stricmp("md_magnaguard", self->NPC_type)
		|| !Q_stricmp("md_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_inquisitor_rebels", self->NPC_type)
		|| !Q_stricmp("md_templeguard_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_5thbrother", self->NPC_type)
		|| !Q_stricmp("md_7thsister", self->NPC_type)
		|| !Q_stricmp("md_8thbrother", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels2", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels3", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels4", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels5", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels6", self->NPC_type)
		|| !Q_stricmp("md_jbrute", self->NPC_type)
		|| !Q_stricmp("md_templeguard", self->NPC_type)
		|| !Q_stricmp("md_sidious_tcw", self->NPC_type)
		//
		|| !Q_stricmp("md_maul_tcw_staff", self->NPC_type)
		|| !Q_stricmp("md_maul_solo", self->NPC_type)
		|| !Q_stricmp("md_maul_solo_hood", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_robed", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_hooded", self->NPC_type)
		//
		|| !Q_stricmp("md_savage", self->NPC_type)
		|| !Q_stricmp("md_galen", self->NPC_type)
		|| !Q_stricmp("md_galen_jt", self->NPC_type)
		|| !Q_stricmp("md_galencjr", self->NPC_type)
		|| !Q_stricmp("md_starkiller", self->NPC_type)
		|| !Q_stricmp("md_sithstalker", self->NPC_type)
		|| !Q_stricmp("md_stk_lord", self->NPC_type)
		|| !Q_stricmp("md_stk_tat", self->NPC_type)
		|| !Q_stricmp("darthdesolous", self->NPC_type)
		|| !Q_stricmp("purge_trooper", self->NPC_type)
		|| !Q_stricmp("cal_kestis_staff", self->NPC_type)
		|| !Q_stricmp("md_2ndsister", self->NPC_type)
		|| !Q_stricmp("md_shadowguard", self->NPC_type)
		|| !Q_stricmp("md_ven_dual", self->NPC_type)
		|| !Q_stricmp("md_pguard5", self->NPC_type)
		|| !Q_stricmp("md_mau_dof", self->NPC_type)
		|| !Q_stricmp("md_mau2_dof", self->NPC_type)
		|| !Q_stricmp("md_mau3_dof", self->NPC_type)
		|| !Q_stricmp("md_mag_egg", self->NPC_type)
		|| !Q_stricmp("md_mag_ga", self->NPC_type)
		|| !Q_stricmp("md_ven_ga", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("darthphobos", self->NPC_type)
		|| !Q_stricmp("md_tus5_tc", self->NPC_type)
		|| !Q_stricmp("md_sta_tfu", self->NPC_type)
		|| !Q_stricmp("md_gua1_tfu", self->NPC_type)
		|| !Q_stricmp("md_sta_cs", self->NPC_type)
		|| !Q_stricmp("md_gua_am", self->NPC_type)
		|| !Q_stricmp("md_gua2_am", self->NPC_type)
		|| !Q_stricmp("md_mag_am", self->NPC_type)
		|| !Q_stricmp("md_mag2_am", self->NPC_type)
		|| !Q_stricmp("JediF", self->NPC_type)
		|| !Q_stricmp("JediMaster", self->NPC_type)
		|| !Q_stricmp("jedi_kdm1", self->NPC_type)
		|| !Q_stricmp("jedi_tf1", self->NPC_type)
		|| !Q_stricmp("reborn_staff", self->NPC_type)
		|| !Q_stricmp("reborn_staff2", self->NPC_type)
		|| !Q_stricmp("RebornMasterStaff", self->NPC_type)
		|| !Q_stricmp("md_jed7_jt", self->NPC_type)
		|| !Q_stricmp("md_jed12_jt", self->NPC_type)
		|| !Q_stricmp("md_jed14_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster3_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster5_jt", self->NPC_type)
		|| !Q_stricmp("md_guard_jt", self->NPC_type)
		|| !Q_stricmp("md_guardboss_jt", self->NPC_type)
		|| !Q_stricmp("md_jedibrute_jt", self->NPC_type)
		|| !Q_stricmp("md_maul", self->NPC_type)
		|| !Q_stricmp("md_maul_robed", self->NPC_type)
		|| !Q_stricmp("md_maul_hooded", self->NPC_type)
		|| !Q_stricmp("md_maul_wots", self->NPC_type)
		|| !Q_stricmp("md_vindican", self->NPC_type)
		|| !Q_stricmp("md_vindican_hooded", self->NPC_type)
		|| !Q_stricmp("md_bandon", self->NPC_type)
		|| !Q_stricmp("md_bastila", self->NPC_type)
		|| !Q_stricmp("md_bastila_robed", self->NPC_type)
		|| !Q_stricmp("md_bastila_dark", self->NPC_type))
	{
		//staff only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_is_dual_style(const gentity_t * self)
{
	// holding two sabers (an NPC file's saber2, or a script's SET_SABER2 - e.g. Barriss in the Clone Wars
	// mission): dual, whatever the NPC type. The names below are only the NPCs that start with two.
	if (self->client && self->client->ps.dualSabers)
	{
#else
static qboolean npc_is_staff_style(const gentity_t * self)
{
	if (!Q_stricmp("md_magnaguard", self->NPC_type)
		|| !Q_stricmp("md_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_inquisitor_rebels", self->NPC_type)
		|| !Q_stricmp("md_templeguard_inquisitor", self->NPC_type)
		|| !Q_stricmp("md_5thbrother", self->NPC_type)
		|| !Q_stricmp("md_7thsister", self->NPC_type)
		|| !Q_stricmp("md_8thbrother", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels2", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels3", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels4", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels5", self->NPC_type)
		|| !Q_stricmp("md_maul_rebels6", self->NPC_type)
		|| !Q_stricmp("md_jbrute", self->NPC_type)
		|| !Q_stricmp("md_templeguard", self->NPC_type)
		|| !Q_stricmp("md_sidious_tcw", self->NPC_type)
		//
		|| !Q_stricmp("md_maul_tcw_staff", self->NPC_type)
		|| !Q_stricmp("md_maul_solo", self->NPC_type)
		|| !Q_stricmp("md_maul_solo_hood", self->NPC_type)
		|| !Q_stricmp("md_mau_luke", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_robed", self->NPC_type)
		|| !Q_stricmp("md_mau_luke_hooded", self->NPC_type)
		//
		|| !Q_stricmp("md_savage", self->NPC_type)
		|| !Q_stricmp("md_galen", self->NPC_type)
		|| !Q_stricmp("md_galen_jt", self->NPC_type)
		|| !Q_stricmp("md_galencjr", self->NPC_type)
		|| !Q_stricmp("md_starkiller", self->NPC_type)
		|| !Q_stricmp("md_sithstalker", self->NPC_type)
		|| !Q_stricmp("md_stk_lord", self->NPC_type)
		|| !Q_stricmp("md_stk_tat", self->NPC_type)
		|| !Q_stricmp("darthdesolous", self->NPC_type)
		|| !Q_stricmp("purge_trooper", self->NPC_type)
		|| !Q_stricmp("cal_kestis_staff", self->NPC_type)
		|| !Q_stricmp("md_2ndsister", self->NPC_type)
		|| !Q_stricmp("md_shadowguard", self->NPC_type)
		|| !Q_stricmp("md_ven_dual", self->NPC_type)
		|| !Q_stricmp("md_pguard5", self->NPC_type)
		|| !Q_stricmp("md_mau_dof", self->NPC_type)
		|| !Q_stricmp("md_mau2_dof", self->NPC_type)
		|| !Q_stricmp("md_mau3_dof", self->NPC_type)
		|| !Q_stricmp("md_mag_egg", self->NPC_type)
		|| !Q_stricmp("md_mag_ga", self->NPC_type)
		|| !Q_stricmp("md_ven_ga", self->NPC_type)
		|| !Q_stricmp("darthphobos", self->NPC_type)
		|| !Q_stricmp("md_tus5_tc", self->NPC_type)
		|| !Q_stricmp("md_sta_tfu", self->NPC_type)
		|| !Q_stricmp("md_gua1_tfu", self->NPC_type)
		|| !Q_stricmp("md_sta_cs", self->NPC_type)
		|| !Q_stricmp("md_gua_am", self->NPC_type)
		|| !Q_stricmp("md_gua2_am", self->NPC_type)
		|| !Q_stricmp("md_mag_am", self->NPC_type)
		|| !Q_stricmp("md_mag2_am", self->NPC_type)
		|| !Q_stricmp("JediF", self->NPC_type)
		|| !Q_stricmp("JediMaster", self->NPC_type)
		|| !Q_stricmp("jedi_kdm1", self->NPC_type)
		|| !Q_stricmp("jedi_tf1", self->NPC_type)
		|| !Q_stricmp("reborn_staff", self->NPC_type)
		|| !Q_stricmp("reborn_staff2", self->NPC_type)
		|| !Q_stricmp("RebornMasterStaff", self->NPC_type)
		|| !Q_stricmp("md_jed7_jt", self->NPC_type)
		|| !Q_stricmp("md_jed12_jt", self->NPC_type)
		|| !Q_stricmp("md_jed14_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster3_jt", self->NPC_type)
		|| !Q_stricmp("md_jedimaster5_jt", self->NPC_type)
		|| !Q_stricmp("md_guard_jt", self->NPC_type)
		|| !Q_stricmp("md_guardboss_jt", self->NPC_type)
		|| !Q_stricmp("md_jedibrute_jt", self->NPC_type)
		|| !Q_stricmp("md_maul", self->NPC_type)
		|| !Q_stricmp("md_maul_robed", self->NPC_type)
		|| !Q_stricmp("md_maul_hooded", self->NPC_type)
		|| !Q_stricmp("md_maul_wots", self->NPC_type)
		|| !Q_stricmp("md_vindican", self->NPC_type)
		|| !Q_stricmp("md_vindican_hooded", self->NPC_type)
		|| !Q_stricmp("md_bandon", self->NPC_type)
		|| !Q_stricmp("md_bastila", self->NPC_type)
		|| !Q_stricmp("md_bastila_robed", self->NPC_type)
		|| !Q_stricmp("md_bastila_dark", self->NPC_type))
	{
		//staff only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_is_dual_style(const gentity_t * self)
{
	// holding two sabers (an NPCS.NPC file's saber2, or a script's SET_SABER2 - e.g. Barriss in the Clone Wars
	// mission): dual, whatever the NPCS.NPC type. The names below are only the NPCs that start with two.
	if (self->client && (self->client->saber[1].model[0] != 0))
	{
#endif
		return qtrue;
	}
	if (!Q_stricmp("md_grievous", self->NPC_type)
		|| !Q_stricmp("md_grievous4", self->NPC_type)
		|| !Q_stricmp("md_grievous_robed", self->NPC_type)
		|| !Q_stricmp("md_clone_assassin", self->NPC_type)
		|| !Q_stricmp("md_jango", self->NPC_type)
		|| !Q_stricmp("md_jango_geo", self->NPC_type)
		|| !Q_stricmp("md_ani_ep2_dual", self->NPC_type)
		|| !Q_stricmp("md_serra", self->NPC_type)
		|| !Q_stricmp("md_ahsoka", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_padawan", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tcw", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_eva", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_totj", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_mortis", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_s7_y_r", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_rebels_poncho", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_tm", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_h_ahs", self->NPC_type)
		|| !Q_stricmp("md_ahsoka_p_ahs", self->NPC_type)
		|| !Q_stricmp("md_ventress", self->NPC_type)
		|| !Q_stricmp("md_ven_ns", self->NPC_type)
		|| !Q_stricmp("md_ven_bh", self->NPC_type)
		|| !Q_stricmp("md_ven_dg", self->NPC_type)
		|| !Q_stricmp("md_asharad", self->NPC_type)
		|| !Q_stricmp("md_asharad_tus", self->NPC_type)
		|| !Q_stricmp("boba_fett", self->NPC_type)
		|| !Q_stricmp("boba_fett_esb", self->NPC_type)
		|| !Q_stricmp("md_pguard4", self->NPC_type)
		|| !Q_stricmp("md_grie_egg", self->NPC_type)
		|| !Q_stricmp("md_grie3_egg", self->NPC_type)
		|| !Q_stricmp("md_grie4_egg", self->NPC_type)
		|| !Q_stricmp("md_fet_ga", self->NPC_type)
		|| !Q_stricmp("md_fet2_ga", self->NPC_type)
		|| !Q_stricmp("md_fet3_ga", self->NPC_type)
		|| !Q_stricmp("md_ven2_ga", self->NPC_type)
		|| !Q_stricmp("md_ket_jt", self->NPC_type)
		|| !Q_stricmp("md_fet_ka", self->NPC_type)
		|| !Q_stricmp("md_fet2_ka", self->NPC_type)
		|| !Q_stricmp("md_clo2_rt", self->NPC_type)
		|| !Q_stricmp("md_clo5_rt", self->NPC_type)
		|| !Q_stricmp("reborn_dual", self->NPC_type)
		|| !Q_stricmp("reborn_dual2", self->NPC_type)
		|| !Q_stricmp("alora_dual", self->NPC_type)
		|| !Q_stricmp("JediTrainer", self->NPC_type)
		|| !Q_stricmp("jedi_zf2", self->NPC_type)
		|| !Q_stricmp("RebornMasterDual", self->NPC_type)
		|| !Q_stricmp("Tavion_scepter", self->NPC_type)
		|| !Q_stricmp("md_jed6_jt", self->NPC_type)
		|| !Q_stricmp("md_jed11_jt", self->NPC_type)
		|| !Q_stricmp("md_jed13_jt", self->NPC_type)
		|| !Q_stricmp("md_jediknight2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran2_jt", self->NPC_type)
		|| !Q_stricmp("md_jediveteran3_jt", self->NPC_type)
		|| !Q_stricmp("md_serra_jt", self->NPC_type)
		|| !Q_stricmp("md_jango_dual", self->NPC_type)
		|| !Q_stricmp("stormie_tfa_riot", self->NPC_type)
		|| !Q_stricmp("armorer", self->NPC_type)
		|| !Q_stricmp("md_malicos", self->NPC_type)
		|| !Q_stricmp("purge_trooper_dual", self->NPC_type)
		|| !Q_stricmp("md_krayt", self->NPC_type)
		|| !Q_stricmp("md_krayt_reborn", self->NPC_type)
		|| !Q_stricmp("md_boc", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw_dual", self->NPC_type)
		|| !Q_stricmp("md_revanr", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask", self->NPC_type)
		|| !Q_stricmp("md_revanr_nomask_nh", self->NPC_type))
	{
		//dual only
		return qtrue;
	}

	return qfalse;
}

static qboolean npc_can_do_slap(void)
{
	if (SHR_NPC->health <= 1
		|| PM_SaberInStart(SHR_NPC->client->ps.saberMove)
		|| PM_SaberInTransition(SHR_NPC->client->ps.saberMove)
		|| BG_InKnockDown(SHR_NPC->client->ps.legsAnim)
		|| BG_InKnockDown(SHR_NPC->client->ps.torsoAnim)
		|| PM_InRoll(&SHR_NPC->client->ps)
		|| PM_SuperBreakLoseAnim(SHR_NPC->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(SHR_NPC->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(SHR_NPC->client->ps.torsoAnim)
		|| PM_InSpecialJump(SHR_NPC->client->ps.torsoAnim)
		|| PM_SaberInBounce(SHR_NPC->client->ps.saberMove)
		|| PM_SaberInKnockaway(SHR_NPC->client->ps.saberMove)
		|| PM_SaberInBrokenParry(SHR_NPC->client->ps.saberMove)
		|| (SHR_CVAR(g_AllowMawKick).integer < 1 && jedi_forbidden_kicker(SHR_NPC))
		|| SHR_NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| SHR_NPC->client->NPC_class == CLASS_YODA)
	{
		return qfalse;
	}

	// Only slap if the enemy is fatigued
#ifdef SP_GAME
	if (NPC->enemy && NPC->enemy->client &&
		((NPC->enemy->client->ps.weapon == WP_SABER && NPC->enemy->client->ps.saberFatigueChainCount <= MISHAPLEVEL_LIGHT) ||
			(NPC->enemy->client->ps.weapon != WP_SABER && NPC->enemy->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_LIGHT) ||
			(g_SerenityJediEngineMode->integer == 2 && NPC->enemy->client->ps.blockPoints > BLOCKPOINTS_KNOCKAWAY) ||
			(g_SerenityJediEngineMode->integer != 2 && NPC->enemy->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY)))
	{
#else
	if (NPCS.NPC->enemy && NPCS.NPC->enemy->client &&
		((NPCS.NPC->enemy->client->ps.weapon == WP_SABER && NPCS.NPC->enemy->client->ps.saberFatigueChainCount <= MISHAPLEVEL_LIGHT) ||
			(NPCS.NPC->enemy->client->ps.weapon != WP_SABER && NPCS.NPC->enemy->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_LIGHT) ||
			(jedi_engine_mode == 2 && NPCS.NPC->enemy->client->ps.fd.blockPoints > BLOCKPOINTS_KNOCKAWAY) ||
			(jedi_engine_mode != 2 && NPCS.NPC->enemy->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY)))
	{
#endif
		return qfalse;
	}

	if (SHR_NPC->client->NPC_class == CLASS_SITHLORD
		|| SHR_NPC->client->NPC_class == CLASS_DESANN
		|| SHR_NPC->client->NPC_class == CLASS_VADER
		|| SHR_NPC->client->NPC_class == CLASS_JEDI
		|| SHR_NPC->client->NPC_class == CLASS_AHSOKA
		|| SHR_NPC->client->NPC_class == CLASS_KYLE
		|| SHR_NPC->client->NPC_class == CLASS_LUKE
		|| SHR_NPC->client->NPC_class == CLASS_MORGANKATARN
		|| SHR_NPC->client->NPC_class == CLASS_REBORN
		|| SHR_NPC->client->NPC_class == CLASS_BOC
		|| SHR_NPC->client->NPC_class == CLASS_GUARD
		|| SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER
		|| SHR_NPC->client->NPC_class == CLASS_TAVION
		|| SHR_NPC->client->NPC_class == CLASS_ALORA
		|| SHR_NPC->client->NPC_class == CLASS_GALEN
		|| SHR_NPC->client->NPC_class == CLASS_PROJECTION
		|| SHR_NPC->client->NPC_class == CLASS_JEDIMASTER)
	{
		return qtrue;
	}

	return qfalse;
	}

void npc_cultist_destroyer_precache(void)
{
	G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
	G_EffectIndex("force/destruction_exp");
}

void npc_shadow_trooper_precache(void)
{
	RegisterItem(SHR_FindItemForAmmo(AMMO_FORCE));
	G_SoundIndex("sound/chars/shadowtrooper/cloak.wav");
	G_SoundIndex("sound/chars/shadowtrooper/decloak.wav");
}

void npc_rosh_dark_precache(void)
{
	G_EffectIndex("force/kothos_recharge.efx");
	G_EffectIndex("force/kothos_beam.efx");
}

void jedi_clear_timers(const gentity_t * ent)
{
	TIMER_Set(ent, "roamTime", 0);
	TIMER_Set(ent, "chatter", 0);
	TIMER_Set(ent, "strafeLeft", 0);
	TIMER_Set(ent, "strafeRight", 0);
	TIMER_Set(ent, "noStrafe", 0);
	TIMER_Set(ent, "walking", 0);
	TIMER_Set(ent, "taunting", 0);
	TIMER_Set(ent, "parryTime", 0);
	TIMER_Set(ent, "parryReCalcTime", 0);
	TIMER_Set(ent, "forceJumpChasing", 0);
	TIMER_Set(ent, "jumpChaseDebounce", 0);
	TIMER_Set(ent, "moveforward", 0);
	TIMER_Set(ent, "moveback", 0);
	TIMER_Set(ent, "movenone", 0);
	TIMER_Set(ent, "moveright", 0);
	TIMER_Set(ent, "moveleft", 0);
	TIMER_Set(ent, "movecenter", 0);
	TIMER_Set(ent, "saberLevelDebounce", 0);
	TIMER_Set(ent, "noRetreat", 0);
	TIMER_Set(ent, "holdLightning", 0);
	TIMER_Set(ent, "gripping", 0);
	TIMER_Set(ent, "draining", 0);
	TIMER_Set(ent, "noturn", 0);
	TIMER_Set(ent, "specialEvasion", 0);
	TIMER_Set(ent, "smackTime", 0);
	TIMER_Set(ent, "TalkTime", 0);
	TIMER_Set(ent, "blocking", 0);
	TIMER_Set(ent, "regenerate", 0);
	TIMER_Set(ent, "TalkTiming", 0);
	TIMER_Set(ent, "noKata", 0);
	TIMER_Set(ent, "kyleTakesSaber", 0);
	TIMER_Set(ent, "grasping", 0);
}

qboolean jedi_cultist_destroyer(const gentity_t * self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}
	if (self->client->NPC_class == CLASS_REBORN
		&& self->s.weapon == WP_MELEE
		&& Q_stricmp("cultist_destroyer", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean jedi_forbidden_kicker(const gentity_t * self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (Q_stricmp("md_gorc", self->NPC_type) == 0
		|| Q_stricmp("md_maw", self->NPC_type) == 0)
	{
		return qtrue;
	}
	return qfalse;
}

void jedi_play_blocked_push_sound(const gentity_t * self)
{
#ifdef SP_GAME
	if (!self->s.number)
	{
#else
	if (self->s.number >= 0 && self->s.number < MAX_CLIENTS)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
#endif
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
#ifndef SP_GAME
		}
#endif
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
#ifndef SP_GAME
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
		}
		else
		{
#endif
			G_AddVoiceEvent(self, EV_PUSHFAIL, 3000);
#ifndef SP_GAME
		}
#endif
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
	}

void jedi_play_deflect_sound(const gentity_t * self)
{
#ifdef SP_GAME
	// a thrown or dropped saber that is knocked away by a blade may have no owner to hit (saberHitEntity
	// ENTITYNUM_NONE / the world: hit_owner NULL): that crashed here (MD team 2026-10-29)
	if (!self || !self->client)
	{
		return;
	}
	if (!self->s.number)
	{
#else
	if (self->s.number >= 0 && self->s.number < MAX_CLIENTS)
	{
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
#endif
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
#ifndef SP_GAME
		}
#endif
	}
	else if (self->health > 0 && self->NPC && self->NPC->blockedSpeechDebounceTime < level.time)
	{
#ifndef SP_GAME
		if (!npc_is_dark_jedi(self))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CHASE1, EV_CHASE3), 2000);
		}
		else
		{
#endif
			G_AddVoiceEvent(self, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 3000);
#ifndef SP_GAME
		}
#endif
		self->NPC->blockedSpeechDebounceTime = level.time + 3000;
	}
	}

void npc_jedi_play_confusion_sound(const gentity_t * self)
{
	if (self->health > 0)
	{
		if (self->client
			&& (self->client->NPC_class == CLASS_ALORA
				|| self->client->NPC_class == CLASS_TAVION
				|| self->client->NPC_class == CLASS_DESANN
				|| self->client->NPC_class == CLASS_SITHLORD
				|| self->client->NPC_class == CLASS_VADER
				|| self->client->NPC_class == CLASS_GALEN))
		{
			G_AddVoiceEvent(self, Q_irand(EV_CONFUSE1, EV_CONFUSE3), 12000);
		}
		else if (Q_irand(0, 1))
		{
#ifdef SP_GAME
			G_AddVoiceEvent(self, Q_irand(EV_TAUNT1, EV_TAUNT5), 12000);
		}
		else
		{
			G_AddVoiceEvent(self, Q_irand(EV_GLOAT1, EV_GLOAT3), 12000);
#else
			G_AddVoiceEvent(self, npc_is_dark_jedi(self) ? Q_irand(EV_TAUNT1, EV_TAUNT3) : Q_irand(EV_ESCAPING1, EV_ESCAPING3), 12000);
		}
		else
		{
			G_AddVoiceEvent(self, npc_is_dark_jedi(self) ? Q_irand(EV_GLOAT1, EV_GLOAT3) : Q_irand(EV_CONFUSE1, EV_CONFUSE3), 12000);
#endif
		}
	}
}

qboolean jedi_stop_knockdown(gentity_t * self, const vec3_t push_dir)
{
	if (self->s.number < MAX_CLIENTS || !self->NPC)
	{
		//only NPCs
		return qfalse;
	}

	if (self->client->ps.SHR_forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1)
	{
		//only force-users
		return qfalse;
	}

	if (self->client->moveType == MT_FLYSWIM)
	{
		//can't knock me down when I'm flying
		return qtrue;
	}

	if (self->NPC && self->NPC->aiFlags & NPCAI_BOSS_CHARACTER)
	{
		//bosses always get out of a knockdown
	}
	else if (Q_irand(0, RANK_CAPTAIN + 5) > self->NPC->rank)
	{
		//lower their rank, the more likely they are fall down
		return qfalse;
	}

	vec3_t p_dir = { 0 }, fwd = { 0 }, right = { 0 };
	const vec3_t ang = { 0, self->SHR_currentAngles[YAW], 0 };
	const int strafe_time = Q_irand(1000, 2000);

	AngleVectors(ang, fwd, right, NULL);
	VectorNormalize2(push_dir, p_dir);
	const float f_dot = DotProduct(p_dir, fwd);
	const float r_dot = DotProduct(p_dir, right);

	//flip or roll with it
#ifdef SP_GAME
	usercmd_t temp_cmd{};
#else
	usercmd_t temp_cmd = { 0 };
#endif
	if (f_dot >= 0.4f)
	{
		temp_cmd.forwardmove = 127;
		TIMER_Set(self, "moveforward", strafe_time);
	}
	else if (f_dot <= -0.4f)
	{
		temp_cmd.forwardmove = -127;
		TIMER_Set(self, "moveback", strafe_time);
	}
	else if (r_dot > 0)
	{
		temp_cmd.rightmove = 127;
		TIMER_Set(self, "strafeRight", strafe_time);
		TIMER_Set(self, "strafeLeft", -1);
	}
	else
	{
		temp_cmd.rightmove = -127;
		TIMER_Set(self, "strafeLeft", strafe_time);
		TIMER_Set(self, "strafeRight", -1);
	}
	G_AddEvent(self, EV_JUMP, 0);

	if (!Q_irand(0, 1))
	{
		//flip
		if (self->client->NPC_class == CLASS_GUARD)
		{
			self->client->ps.SHR_forceJumpCharge = 0; //FIXME: calc this intelligently?
		}
		else
		{
			self->client->ps.SHR_forceJumpCharge = 280; //FIXME: calc this intelligently?
		}
		ForceJump(self, &temp_cmd);
	}
	else
	{
		//roll
		TIMER_Set(self, "duck", strafe_time);
	}
	self->painDebounceTime = 0; //so we do something

	return qtrue;
}

#ifdef SP_GAME
extern void RT_FireDecide();
#endif

//===============================================================================================
//TAVION BOSS
//===============================================================================================
void npc_tavion_scepter_precache(void)
{
	//precashe tavion boss scepter effects
	G_EffectIndex("scepter/beam_warmup.efx");
	G_EffectIndex("scepter/beam.efx");
	G_EffectIndex("scepter/slam_warmup.efx");
	G_EffectIndex("scepter/slam.efx");
	G_EffectIndex("scepter/impact.efx");
	G_SoundIndex("sound/weapons/scepter/loop.wav");
	G_SoundIndex("sound/weapons/scepter/slam_warmup.wav");
	G_SoundIndex("sound/weapons/scepter/beam_warmup.wav");
}

void npc_tavion_sith_sword_precache(void)
{
	//precashe tavion boss sithsword effects
	G_EffectIndex("scepter/recharge.efx");
	G_EffectIndex("scepter/invincibility.efx");
	G_EffectIndex("scepter/sword.efx");
	G_SoundIndex("sound/weapons/scepter/recharge.wav");
}

#ifdef SP_GAME
static void tavion_scepter_damage()
{
	if (!NPC->ghoul2.size()
		|| NPC->weaponModel[1] <= 0)
	{
		return;
	}

	if (NPC->genericBolt1 != -1)
	{
		const int curTime = cg.time ? cg.time : level.time;
#else
void tavion_scepter_damage(void)
{
	//Damage code for tavion's scepter weapon.
	if (!NPCS.NPC->ghoul2 || !(NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER))
	{
		//sanity checks
		return;
	}

	// (2026-12-15) the scepter's tip and the beam's way are the Possessed Tavion bot's (ai_main.c G_ScepterBolt): MP
	// had looked for them on a scepter model of its own (weaponGhoul2[1]) that no NPC ever got
	{
		const int curTime = level.time;
#endif
		qboolean hit = qfalse;
		int last_hit = ENTITYNUM_NONE;
		for (int time = curTime - 25; time <= curTime + 25 && !hit; time += 25)
		{
#ifdef SP_GAME
			mdxaBone_t boltMatrix = { 0 };
#endif
			vec3_t tip = { 0 }, dir = { 0 }, base = { 0 };
#ifdef SP_GAME
			const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };
			trace_t trace = { qfalse };

			gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->weaponModel[1],
				NPC->genericBolt1,
				&boltMatrix, angles, NPC->currentOrigin, time,
				nullptr, NPC->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, base);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_X, dir);
			VectorMA(base, 512, dir, tip);
#ifndef FINAL_BUILD
			if (d_saberCombat->integer > 1)
			{
				G_DebugLine(base, tip, 1000, 0x000000ff);
			}
#endif
			gi.trace(&trace, base, vec3_origin, vec3_origin, tip, NPC->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
#else
			trace_t trace = { qfalse };

			if (!G_ScepterBolt(NPCS.NPC, time, qtrue, base, dir))
			{
				return;
			}
			VectorMA(base, 512, dir, tip);
			trap->Trace(&trace, base, vec3_origin, vec3_origin, tip, NPCS.NPC->s.number, MASK_SHOT, qfalse, 0, 0);
#endif
			if (trace.fraction < 1.0f)
			{
				//hit something
				gentity_t* traceEnt = &g_entities[trace.entityNum];

#ifndef SP_GAME
				//FIXME: too expensive!
				//if ( time == curTime )
				{
#endif

					//UGH
					G_PlayEffect(G_EffectIndex("scepter/impact.efx"), trace.endpos, trace.plane.normal);

#ifndef SP_GAME
				}
#endif

				if (traceEnt->takedamage
					&& trace.entityNum != last_hit
					&& (!traceEnt->client || traceEnt == SHR_NPC->enemy || traceEnt->client->NPC_class != SHR_NPC->client->
						NPC_class))
				{
					//smack
					const int dmg = Q_irand(10, 20) * (SHR_SPSKILL + 1); //NOTE: was 6-12
#ifdef SP_GAME
					G_Damage(traceEnt, NPC, NPC, vec3_origin, trace.endpos, dmg, DAMAGE_NO_KNOCKBACK,
						MOD_SABER); //MOD_MELEE );
#else
					// MOD_FORCE_DARK as the bot's beam (SP: MOD_SABER, which in MP does 4x damage to non Jedi)
					G_Damage(traceEnt, NPCS.NPC, NPCS.NPC, vec3_origin, trace.endpos, dmg, DAMAGE_NO_KNOCKBACK,
						MOD_FORCE_DARK);
#endif
					if (traceEnt->client)
					{
						if (!Q_irand(0, 2))
						{
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_CONFUSE1, EV_CONFUSE2), 10000);
						}
						else
						{
							G_AddVoiceEvent(SHR_NPC, EV_JDETECTED3, 10000);
						}
						G_Throw(traceEnt, dir, Q_flrand(50, 80));
						if (traceEnt->health > 0 && !Q_irand(0, 2)) //FIXME: base on skill!
						{
							//do pain on enemy
							G_Knockdown(traceEnt, SHR_NPC, dir, 300, qtrue);
						}
					}
					hit = qtrue;
					last_hit = trace.entityNum;
				}
			}
		}
	}
}

#ifdef SP_GAME
static void Tavion_ScepterSlam(void)
{
	if (!NPC->ghoul2.size()
		|| NPC->weaponModel[1] <= 0)
	{
		return;
	}

	const int bolt_index = gi.G2API_AddBolt(&NPC->ghoul2[NPC->weaponModel[1]], "*weapon");
	if (bolt_index != -1)
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t handle = { 0 }, bottom = { 0 };
		const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };
		trace_t trace = { qfalse };
		gentity_t* radius_ents[128] = { NULL };
		constexpr float radius = 300.0f;
		constexpr float half_rad = radius / 2;
		int i = 0;
		vec3_t mins{};
		vec3_t maxs{};
		vec3_t ent_dir = { 0 };

		gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->weaponModel[1],
			bolt_index,
			&boltMatrix, angles, NPC->currentOrigin, cg.time ? cg.time : level.time,
			nullptr, NPC->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, handle);
		VectorCopy(handle, bottom);
		bottom[2] -= 128.0f;

		gi.trace(&trace, handle, vec3_origin, vec3_origin, bottom, NPC->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
#else
// ============================================================================
// Tavion_ScepterSlam
//
// Performs Tavion’s scepter slam attack, applying area damage, knockback,
// breakable destruction, and visual effects. Modernized to remove large stack
// allocations (fixing MSVC C6262), add safety checks, explicit qboolean usage,
// and debug prints instead of asserts.
// ============================================================================
static void Tavion_ScepterSlam(void)
{
	// ----------------------------------------------------------------------
	// Safety: validate NPC and weapon ghoul2
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Tavion_ScepterSlam ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->ghoul2 == NULL || NPCS.NPC->client == NULL)
	{
		Com_Printf("Tavion_ScepterSlam ERROR: NPC ghoul2 or client missing\n");
		return;
	}

	if (!(NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER))
	{
		// no scepter (2026-12-15: EF2_SCEPTER, from WP_SCEPTER in her NPC file; MP had looked for a scepter model of
		// its own, weaponGhoul2[1], that no NPC ever got)
		return;
	}

	// ----------------------------------------------------------------------
	// Move large objects off the stack (fixes MSVC C6262)
	// ----------------------------------------------------------------------
	static int radius_ents[MAX_GENTITIES];       // 4096 bytes

	vec3_t handle = { 0 };
	vec3_t angles = { 0 };
	trace_t trace = { qfalse };

	const float radius = 300.0f;
	const float half_rad = radius * 0.5f;

	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	vec3_t ent_dir = { 0 };

	// ----------------------------------------------------------------------
	// Compute bolt matrix
	// ----------------------------------------------------------------------
	// the scepter's handle, as the Possessed Tavion bot's (ai_main.c G_ScepterBolt: the scepter model in her slot 2)
	if (!G_ScepterBolt(NPCS.NPC, level.time, qfalse, handle, NULL))
	{
		return;
	}

	VectorCopy(handle, angles);
	angles[2] -= 128.0f;

	// ----------------------------------------------------------------------
	// Trace downward to find ground impact point
	// ----------------------------------------------------------------------
	trap->Trace(
		&trace,
		handle,
		vec3_origin,
		vec3_origin,
		angles,
		NPCS.NPC->s.number,
		MASK_SHOT,
		qfalse,
		0,
		0);
#endif
	G_PlayEffect(G_EffectIndex("scepter/slam.efx"), trace.endpos, trace.plane.normal);

	//Setup the bbox to search in
	for (int i = 0; i < 3; i++)
	{
		mins[i] = trace.endpos[i] - radius;
		maxs[i] = trace.endpos[i] + radius;
	}

#ifdef SP_GAME
	//Get the number of entities in a given space
	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);

	for (int i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		if (!radius_ents[i]->inuse)
		{
			continue;
		}

		if (radius_ents[i]->flags & FL_NO_KNOCKBACK)
		{
			//don't throw them back
			continue;
		}

		if (radius_ents[i] == NPC)
		{
			//Skip myself
			continue;
		}

		if (radius_ents[i]->client == nullptr)
		{
			//must be a client
			if (G_EntIsBreakable(radius_ents[i]->s.number, NPC))
			{
				//damage breakables within range, but not as much
				G_Damage(radius_ents[i], NPC, NPC, vec3_origin, radius_ents[i]->currentOrigin, 100, 0,
					MOD_EXPLOSIVE_SPLASH);
			}
			continue;
		}

		if (radius_ents[i]->client->ps.eFlags & EF_HELD_BY_RANCOR
			|| radius_ents[i]->client->ps.eFlags & EF_HELD_BY_WAMPA)
		{
			//can't be one being held
			continue;
		}

		VectorSubtract(radius_ents[i]->currentOrigin, trace.endpos, ent_dir);
		const float dist = VectorNormalize(ent_dir);
		if (dist <= radius)
		{
			if (dist < half_rad)
			{
				//close enough to do damage, too
				G_Damage(radius_ents[i], NPC, NPC, vec3_origin, radius_ents[i]->currentOrigin, Q_irand(20, 30),
					DAMAGE_NO_KNOCKBACK, MOD_EXPLOSIVE_SPLASH);
			}
			if (radius_ents[i]->client
				&& radius_ents[i]->client->NPC_class != CLASS_RANCOR
				&& radius_ents[i]->client->NPC_class != CLASS_ATST)
			{
				float throw_str = 0.0f;
				if (SHR_SPSKILL > 1)
				{
					throw_str = 10.0f + (radius - dist) / 2.0f;
					if (throw_str > 150.0f)
					{
						throw_str = 150.0f;
					}
				}
				else
				{
					throw_str = 10.0f + (radius - dist) / 4.0f;
#else
	// ----------------------------------------------------------------------
	// Find entities in radius
	// ----------------------------------------------------------------------
	const int num_ents = trap->EntitiesInBox(mins, maxs, radius_ents, 128);

	for (int i = 0; i < num_ents; i++)
	{
		const int entNum = radius_ents[i];

		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* radius_ent = &g_entities[entNum];

		if (radius_ent->inuse == qfalse)
		{
			continue;
		}

		if (radius_ent == NPCS.NPC)
		{
			continue; // skip self
		}

		// ------------------------------------------------------------------
		// Breakables
		// ------------------------------------------------------------------
		if (radius_ent->client == NULL)
		{
			if (G_EntIsBreakable(radius_ent->s.number) == qtrue)
			{
				G_Damage(radius_ent, NPCS.NPC, NPCS.NPC,
					vec3_origin,
					radius_ent->r.currentOrigin,
					100,
					0,
					MOD_FORCE_DARK); // as the bot's slam (SP: MOD_EXPLOSIVE_SPLASH, which MP doesn't have)
			}
			continue;
		}

		// ------------------------------------------------------------------
		// Held entities cannot be thrown
		// ------------------------------------------------------------------
		if (radius_ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		{
			continue;
		}

		// ------------------------------------------------------------------
		// Compute distance from slam point
		// ------------------------------------------------------------------
		VectorSubtract(radius_ent->r.currentOrigin, trace.endpos, ent_dir);
		const float dist = VectorNormalize(ent_dir);

		if (dist > radius)
		{
			continue;
		}

		// ------------------------------------------------------------------
		// Damage if close enough
		// ------------------------------------------------------------------
		if (dist < half_rad)
		{
			G_Damage(radius_ent, NPCS.NPC, NPCS.NPC,
				vec3_origin,
				radius_ent->r.currentOrigin,
				Q_irand(20, 30),
				DAMAGE_NO_KNOCKBACK,
				MOD_FORCE_DARK); // as the bot's slam (SP: MOD_EXPLOSIVE_SPLASH)
		}

		// ------------------------------------------------------------------
		// Throw non‑heavy NPCs
		// ------------------------------------------------------------------
		if (radius_ent->client->NPC_class != CLASS_RANCOR &&
			radius_ent->client->NPC_class != CLASS_ATST)
		{
			float throw_str = 0.0f;

			if (SHR_SPSKILL > 1)
			{
				throw_str = 10.0f + (radius - dist) * 0.5f;
				if (throw_str > 150.0f)
				{
					throw_str = 150.0f;
				}
			}
			else
			{
				throw_str = 10.0f + (radius - dist) * 0.25f;
#endif
				if (throw_str > 85.0f)
				{
					throw_str = 85.0f;
				}
			}
			ent_dir[2] += 0.1f;
			VectorNormalize(ent_dir);

#ifdef SP_GAME
			G_Throw(radius_ents[i], ent_dir, throw_str);
			if (radius_ents[i]->health > 0)
			{
				if (dist < half_rad ||
					radius_ents[i]->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//within range of my fist or within ground-shaking range and not in the air
					G_Knockdown(radius_ents[i], NPC, vec3_origin, 500, qtrue);
				}
			}
		}
	}
				}
			}
		}

		static void tavion_start_scepter_beam()
		{
			G_PlayEffect(G_EffectIndex("scepter/beam_warmup.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 0, qtrue);
#else
			G_Throw(radius_ent, ent_dir, throw_str);

			if (radius_ent->health > 0)
			{
				if (dist < half_rad ||
					radius_ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					G_Knockdown(radius_ent, NPCS.NPC, vec3_origin, 500, qtrue);
				}
			}
		}
	}
}

void tavion_start_scepter_beam(void)
{
#endif
	//Activate the scepter beam for the current NPC.
	// (2026-12-15) the warmup effect on the scepter's tip is the cgame's, as the beam's (cg_players.c
	// CG_ScepterEffects; SP played it bolted to the tip, which a server effect can't follow)
	G_SoundOnEnt(SHR_NPC, CHAN_ITEM, "sound/weapons/scepter/beam_warmup.wav");
	SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
	NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_SCEPTER_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	SHR_NPC->client->ps.SHR_torsoAnimTimer += 200;
	SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
	SHR_NPC->client->ps.pm_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
	SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(SHR_NPC->client->ps.velocity);
	VectorClear(SHR_NPC->client->ps.moveDir);
}

#ifdef SP_GAME
static void tavion_start_scepter_slam()
{
	G_PlayEffect(G_EffectIndex("scepter/slam_warmup.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 0, qtrue);
#else
void tavion_start_scepter_slam(void)
{
#endif
	// (2026-12-15) the warmup effect on the scepter's tip is the cgame's (cg_players.c CG_ScepterEffects), as the beam's
	G_SoundOnEnt(SHR_NPC, CHAN_ITEM, "sound/weapons/scepter/slam_warmup.wav");
	SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
	NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_TAVION_SCEPTERGROUND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
	SHR_NPC->client->ps.pm_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
	SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	VectorClear(SHR_NPC->client->ps.velocity);
	VectorClear(SHR_NPC->client->ps.moveDir);
	SHR_NPC->count = 0;
}

static void tavion_sith_sword_recharge(void)
{
#ifdef SP_GAME
	if (NPC->client->ps.torsoAnim != BOTH_TAVION_SWORDPOWER
		&& NPC->count
		&& TIMER_Done(NPC, "rechargeDebounce")
		&& NPC->weaponModel[0] != -1)
	{
#else
	if (NPCS.NPC->client->ps.torsoAnim != BOTH_TAVION_SWORDPOWER
		&& NPCS.NPC->count
		&& TIMER_Done(NPCS.NPC, "rechargeDebounce")
		&& NPCS.NPC->client->weaponGhoul2[0])
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t dir = { 0 }, base = { 0 }, angles = { 0 };

		VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);
#endif
		SHR_NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/recharge.wav");
#ifdef SP_GAME
		const int bolt_index = gi.G2API_AddBolt(&NPC->ghoul2[NPC->weaponModel[0]], "*weapon");
#else
		const int bolt_index = trap->G2API_AddBolt(NPCS.NPC->client->weaponGhoul2[0], 0, "*weapon");
#endif
		SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
		NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_TAVION_SWORDPOWER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

#ifdef SP_GAME
		G_PlayEffect(G_EffectIndex("scepter/recharge.efx"), NPC->weaponModel[0], bolt_index, NPC->s.number,
			NPC->currentOrigin, NPC->client->ps.torsoAnimTimer, qtrue);
#else
		//RAFIXME:  This probably needs to be moved to client side.
		trap->G2API_GetBoltMatrix(NPCS.NPC->client->weaponGhoul2[0], 0,
			bolt_index,
			&boltMatrix, angles, NPCS.NPC->r.currentOrigin, level.time,
			NULL, NPCS.NPC->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, base);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, dir);
		G_PlayEffect(G_EffectIndex("scepter/recharge.efx"), base, dir);
#endif
		SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
		SHR_NPC->client->ps.pm_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
		SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		VectorClear(SHR_NPC->client->ps.velocity);
		VectorClear(SHR_NPC->client->ps.moveDir);
		SHR_NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer + 10000;
#ifdef SP_GAME
		G_PlayEffect(G_EffectIndex("scepter/invincibility.efx"), NPC->playerModel, 0, NPC->s.number, NPC->currentOrigin,
			NPC->client->ps.torsoAnimTimer + 10000, qfalse);
#else
		G_PlayEffect(G_EffectIndex("scepter/invincibility.efx"), NPCS.NPC->r.currentOrigin, NPCS.NPC->r.currentAngles);
#endif
		TIMER_Set(SHR_NPC, "rechargeDebounce", SHR_NPC->client->ps.SHR_torsoAnimTimer + 10000 + Q_irand(10000, 20000));
		SHR_NPC->count--;
		//now you have a chance of killing her
		SHR_NPC->flags &= ~FL_UNDYING;
	}
	}

//======================================================================================
//END TAVION BOSS
//======================================================================================

void player_Decloak(gentity_t * self)
{
	if (self && self->client)
	{
		self->flags &= ~FL_NOTARGET;
		if (self->client->ps.powerups[PW_CLOAKED])
		{
			//Uncloak
			self->client->ps.powerups[PW_CLOAKED] = 0;
#ifdef SP_GAME
			self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
#endif
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/decloak.wav");
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
}

static qboolean self_is_gunner(const gentity_t * self)
{
	switch (self->client->ps.weapon)
	{
#ifdef SP_GAME
	case WP_BLASTER_PISTOL:
#else
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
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
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
#ifdef SP_GAME
	case WP_TUSKEN_RIFLE:
#endif
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
#ifdef SP_GAME
	case WP_WRIST_BLASTER:
#endif
	case WP_REBELRIFLE:
	case WP_REY:
	case WP_JANGO:
#ifdef SP_GAME
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
#endif
	case WP_BOBA:
	case WP_CLONEPISTOL:
#ifdef SP_GAME
	case WP_SBD_BLASTER:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
static void player_cloak(gentity_t * self)
{
	if (self && self->client)
	{
		if (self->client->ps.weapon == WP_SABER && !self->client->ps.SaberActive() && !self->client->ps.saberInFlight
			|| self->client->ps.weapon == WP_NONE
			|| self->client->ps.weapon == WP_MELEE
			|| self_is_gunner(self))
		{
			self->flags |= FL_NOTARGET;
		}
		else if (self->client->ps.weapon == WP_SABER && (self->client->ps.SaberActive() || self->client->ps.
			saberInFlight))
		{
			self->flags &= ~FL_NOTARGET;
		}
#else
void player_cloak(gentity_t * self)
{
	if (self)
	{
		self->flags |= FL_NOTARGET;
		if (self->client)
		{
#endif

			if (!self->client->ps.powerups[PW_CLOAKED])
			{
				//cloak
				self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
#ifdef SP_GAME
				self->client->ps.powerups[PW_UNCLOAKING] = level.time + 2000;
#else
				G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/cloak.wav"));
#endif
				self->client->ps.cloakFuel -= 15;
#ifdef SP_GAME
				G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/cloak.wav");
#endif
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifndef SP_GAME
			}
#endif
		}
	}
}

void jedi_cloak(gentity_t * self)
{
	if (self && self->client)
	{
#ifndef SP_GAME
		if (self->s.number < MAX_CLIENTS)
		{// a bot: nobody aims at him now. The enemies of a cloaked NPC still do, as in SP (2026-12-27)
			self->flags |= FL_NOTARGET;
		}
#endif
		if (!self->client->ps.powerups[PW_CLOAKED])
		{
			//cloak
			self->client->ps.powerups[PW_CLOAKED] = Q3_INFINITE;
			SHR_SetUncloaking(self, 2000);
#ifdef SP_GAME
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/cloak.wav");

			if (self->s.clientNum >= MAX_CLIENTS && !self->client->ps.SaberActive())
#else
			G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/cloak.wav"));
			self->client->ps.cloakFuel -= 15;

			// (an NPC has no clientNum yet while he is being spawned: he appears without the gesture, as in SP)
			if ((self->s.number < MAX_CLIENTS || self->s.clientNum >= MAX_CLIENTS)
				&& (self->client->ps.weapon != WP_SABER || BG_SabersOff(&self->client->ps)))
#endif
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

void jedi_decloak(gentity_t * self)
{
	if (self && self->client)
	{
#ifndef SP_GAME
		if (self->s.number < MAX_CLIENTS)
		{
			self->flags &= ~FL_NOTARGET;
		}
#endif
		if (self->client->ps.powerups[PW_CLOAKED])
		{
			//Uncloak
			self->client->ps.powerups[PW_CLOAKED] = 0;
			SHR_SetUncloaking(self, 2000);
#ifdef SP_GAME
			G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/shadowtrooper/decloak.wav");
#else
			G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/shadowtrooper/decloak.wav"));
#endif
			if (self->s.number < MAX_CLIENTS)
			{// (the player. An NPC draws his saber, that takes the cloak off)
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

static void jedi_check_cloak(void)
{
	if (SHR_NPC
		&& SHR_NPC->client
		&& SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER
		&& Q_stricmpn("shadowtrooper", SHR_NPC->NPC_type, 13) == 0)
	{
#ifdef SP_GAME
		if (NPC->client->ps.SaberActive() ||
			NPC->health <= 0 ||
			NPC->client->ps.saberInFlight ||
			NPC->client->ps.eFlags & EF_FORCE_GRIPPED ||
			NPC->client->ps.eFlags & EF_FORCE_DRAINED ||
			NPC->client->ps.eFlags & EF_FORCE_GRASPED ||
			NPC->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			jedi_decloak(SHR_NPC);
		}
		else if (NPC->health > 0
			&& !NPC->client->ps.saberInFlight
			&& !(NPC->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(NPC->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(NPC->client->ps.eFlags & EF_FORCE_GRASPED)
			&& NPC->painDebounceTime < level.time)
		{
#else
		if (SHR_SaberActive(&NPCS.NPC->client->ps) ||
			NPCS.NPC->health <= 0 ||
			NPCS.NPC->client->ps.saberInFlight ||
			(NPCS.NPC->client->ps.fd.forceGripBeingGripped > level.time) ||
			jedi_being_drained(NPCS.NPC) ||
			jedi_being_grasped(NPCS.NPC) ||
			NPCS.NPC->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			jedi_decloak(SHR_NPC);
		}
		else if (NPCS.NPC->health > 0
			&& !NPCS.NPC->client->ps.saberInFlight
			&& !((NPCS.NPC->client->ps.fd.forceGripBeingGripped > level.time))
			&& !(jedi_being_drained(NPCS.NPC))
			&& !(jedi_being_grasped(NPCS.NPC))
			&& NPCS.NPC->painDebounceTime < level.time)
		{
#endif
			//still alive, have saber in hand, not taking pain and not being gripped
			if (!PM_SaberInAttack(SHR_NPC->client->ps.saberMove))
			{
				jedi_cloak(SHR_NPC);
			}
		}
		}
	}

#ifdef SP_GAME
void self_check_cloak(gentity_t * self)
{
	if (self && self->client)
	{
		if (self->health <= 0 ||
			self->client->ps.saberInFlight ||
			self->client->ps.eFlags & EF_FORCE_GRIPPED ||
			self->client->ps.eFlags & EF_FORCE_DRAINED ||
			self->client->ps.eFlags & EF_FORCE_GRASPED ||
			self->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			player_Decloak(self);
		}
		else if (self->health > 0
			&& !self->client->ps.saberInFlight
			&& !(self->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(self->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(self->client->ps.eFlags & EF_FORCE_GRASPED)
			&& self->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			player_cloak(self);
		}
	}
}
#else
void self_check_cloak(gentity_t * self)
{
	if (self && self->client)
	{
		if (self->health <= 0 ||
			self->client->ps.saberInFlight ||
			(self->client->ps.fd.forceGripBeingGripped > level.time) ||
			jedi_being_drained(self) ||
			jedi_being_grasped(self) ||
			self->painDebounceTime > level.time)
		{
			//can't be cloaked if saber is on, or dead or saber in flight or taking pain or being gripped
			player_Decloak(self);
		}
		else if (self->health > 0
			&& !self->client->ps.saberInFlight
			&& !((self->client->ps.fd.forceGripBeingGripped > level.time))
			&& !(jedi_being_drained(self))
			&& !(jedi_being_grasped(self))
			&& self->painDebounceTime < level.time)
		{
			//still alive, have saber in hand, not taking pain and not being gripped
			player_cloak(self);
		}
	}
}
#endif

/*
==========================================================================================
AGGRESSION
==========================================================================================
*/
static void jedi_aggression(const gentity_t * self, const int change)
{
	int upper_threshold = 0, lower_threshold = 0;

	self->NPC->stats.aggression += change;

	if (self->client->playerTeam == SHR_TEAM_PLAYER)
	{
		//good guys are less aggressive
		upper_threshold = 10;
		lower_threshold = 5;
	}
	else
	{
		//bad guys are more aggressive
		if (npc_is_sith_lord(self))
		{
			upper_threshold = 15;
			lower_threshold = 5;
		}
		else
		{
			upper_threshold = 10;
			lower_threshold = 3;
		}
	}

	if (self->NPC->stats.aggression > upper_threshold)
	{
		self->NPC->stats.aggression = upper_threshold;
	}
	else if (self->NPC->stats.aggression < lower_threshold)
	{
		self->NPC->stats.aggression = lower_threshold;
	}
}

static void jedi_aggression_erosion(const int amt)
{
	animFlags_t flags = Jedi_Animationstyletable(SHR_NPC);

	if (TIMER_Done(SHR_NPC, "roamTime"))
	{
		//the longer we're not alerted and have no enemy, the more our aggression goes down
		TIMER_Set(SHR_NPC, "roamTime", Q_irand(2000, 5000));
		jedi_aggression(SHR_NPC, amt);
	}

#ifdef SP_GAME
	if ((g_SerenityJediEngineMode->integer > 1 && NPC->s.weapon == WP_SABER) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0) && NPCInfo->goalEntity)
	{
		if (TIMER_Done(NPC, "DeactivateTime") && NPCInfo->stats.aggression < 4 && NPC->client->ps.SaberActive())
		{
#else
	if ((jedi_engine_mode > 1 && NPCS.NPC->s.weapon == WP_SABER) && (g_npc_is_smart.integer != 0) && NPCS.NPCInfo->goalEntity)
	{
		if (TIMER_Done(NPCS.NPC, "DeactivateTime") && NPCS.NPCInfo->stats.aggression < 4 && SHR_SaberActive(&NPCS.NPC->client->ps))
		{
#endif
			//turn off the saber
			if (!NPC_IsAlive(SHR_NPC, SHR_NPC->enemy))
			{
				//turn off the saber
				WP_DeactivateSaber(SHR_NPC);
#ifdef SP_GAME
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
#else
				if (BG_MasterAnimStyleActive())
				{
#endif
					if (flags.isYoda == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isVader == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isGalenMarek == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isKyloRen == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_REN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isCalKestis == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_CAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isPalpatine == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isCountDooku == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else if (flags.isMaul == qtrue)
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
				else
				{
					NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				G_AddVoiceEvent(SHR_NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
				}
			}
		}

	if (SHR_NPCInfo->stats.aggression < 4
		|| SHR_NPCInfo->stats.aggression < 6 && SHR_NPC->client->NPC_class == CLASS_DESANN
		|| SHR_NPCInfo->stats.aggression < 6 && SHR_NPC->client->NPC_class == CLASS_VADER)
	{
		//turn off the saber
		WP_DeactivateSaber(SHR_NPC);
	}
	}

void NPC_Jedi_RateNewEnemy(const gentity_t * self, const gentity_t * enemy)
{
	float health_aggression = 0.0f;
	float weapon_aggression = 0.0f;

	switch (enemy->s.weapon)
	{
	case WP_SABER:
		health_aggression = (float)(self->health) / 200.0f * 6.0f;
		weapon_aggression = 7; //go after him
		break;
	case WP_BLASTER:
		if (DistanceSquared(self->SHR_currentOrigin, enemy->SHR_currentOrigin) < 65536) //256 squared
		{
			health_aggression = (float)(self->health) / 200.0f * 8.0f;
			weapon_aggression = 8; //go after him
		}
		else
		{
			health_aggression = 8.0f - (float)(self->health) / 200.0f * 8.0f;
			weapon_aggression = 2; //hang back for a second
		}
		break;
	default:
		health_aggression = (float)(self->health) / 200.0f * 8.0f;
		weapon_aggression = 6; //approach
		break;
	}
	//Average these with current aggression
	const int new_aggression = ceil(
		(health_aggression + weapon_aggression + (float)(self->NPC->stats.aggression)) / 3.0f);
	jedi_aggression(self, new_aggression - self->NPC->stats.aggression);

	//don't taunt right away
	TIMER_Set(self, "chatter", Q_irand(4000, 7000));
}

static void jedi_rage(void)
{
	jedi_aggression(SHR_NPC, 10 - SHR_NPCInfo->stats.aggression + Q_irand(-2, 2));
	TIMER_Set(SHR_NPC, "roamTime", 0);
	TIMER_Set(SHR_NPC, "chatter", 0);
	TIMER_Set(SHR_NPC, "walking", 0);
	TIMER_Set(SHR_NPC, "taunting", 0);
	TIMER_Set(SHR_NPC, "jumpChaseDebounce", 0);
	TIMER_Set(SHR_NPC, "movenone", 0);
	TIMER_Set(SHR_NPC, "movecenter", 0);
	TIMER_Set(SHR_NPC, "noturn", 0);
	TIMER_Set(SHR_NPC, "TalkTime", 0);
	TIMER_Set(SHR_NPC, "TalkTiming", 0);
	ForceRage(SHR_NPC);
}

void jedi_rage_stop(const gentity_t * self)
{
	if (self->NPC)
	{
		//calm down and back off
		TIMER_Set(self, "roamTime", 0);
		jedi_aggression(self, Q_irand(-5, 0));
	}
}

/*
==========================================================================================
SPEAKING
==========================================================================================
*/
static qboolean jedi_battle_taunt(void)
{
#ifdef SP_GAME
	if (TIMER_Done(NPC, "chatter")
		&& !Q_irand(0, 3)
		&& NPCInfo->blockedSpeechDebounceTime < level.time
		&& jediSpeechDebounceTime[NPC->client->playerTeam] < level.time)
	{
#else
	if (TIMER_Done(NPCS.NPC, "chatter")
		&& !Q_irand(0, 3)
		&& NPCS.NPCInfo->blockedSpeechDebounceTime < level.time
		&& jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time)
	{
#endif
		int event = -1;
		if (SHR_NPC->enemy
			&& SHR_NPC->enemy->client
			&& (SHR_NPC->enemy->client->NPC_class == CLASS_RANCOR
				|| SHR_NPC->enemy->client->NPC_class == CLASS_WAMPA
				|| SHR_NPC->enemy->client->NPC_class == CLASS_SAND_CREATURE))
		{
			//never taunt these mindless creatures
			//NOTE: howlers?  tusken?  etc?  Only reborn?
		}
		else
		{
			if (SHR_NPC->client->playerTeam == SHR_TEAM_PLAYER
				&& SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->NPC_class == CLASS_JEDI)
			{
				//a jedi fighting a jedi - training
				if (SHR_NPC->client->NPC_class == CLASS_JEDI && SHR_NPCInfo->rank == RANK_COMMANDER)
				{
					//only trainer taunts
					event = EV_TAUNT1;
				}
			}
#ifdef SP_GAME
			else if (NPC->client->playerTeam == TEAM_PROJECTION
				&& NPC->enemy && NPC->enemy->client && NPC->enemy->client->NPC_class == CLASS_PROJECTION)
			{
#else
			else if (NPCS.NPC->client->playerTeam == NPCTEAM_FREE + 1000
				&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->NPC_class == CLASS_PROJECTION)
			{
#endif
				//a jedi fighting a jedi - training
				if (SHR_NPC->client->NPC_class == CLASS_PROJECTION)
				{
					//only trainer taunts
					event = EV_TAUNT1;
				}
			}
			else
			{
				//reborn or a jedi fighting an enemy
#ifdef SP_GAME
				event = Q_irand(EV_TAUNT1, EV_TAUNT5);
#else
				event = Q_irand(EV_TAUNT1, EV_TAUNT3);
#endif
			}
			if (event != -1)
			{
				G_AddVoiceEvent(SHR_NPC, event, 3000);
#ifdef SP_GAME
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time + 6000;
#else
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 6000;
#endif
				if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(SHR_NPC, "chatter", Q_irand(15000, 20000));
				}
				else
				{
					TIMER_Set(SHR_NPC, "chatter", Q_irand(12000, 15000));
				}

				if (SHR_NPC->enemy && SHR_NPC->enemy->NPC && SHR_NPC->enemy->s.weapon == WP_SABER && SHR_NPC->enemy->client && (SHR_NPC->
					enemy->client->NPC_class == CLASS_JEDI || SHR_NPC->enemy->client->NPC_class == CLASS_AHSOKA))
				{
#ifdef SP_GAME
					G_AddVoiceEvent(NPC, Q_irand(EV_TAUNT1, EV_TAUNT5), 12000);
#else
					G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 12000);
#endif
				}
				return qtrue;
			}
			}
		}
	return qfalse;
	}

/*
==========================================================================================
MOVEMENT
==========================================================================================
*/
static qboolean jedi_clear_path_to_spot(vec3_t dest, const int impact_ent_num)
{
	trace_t trace = { qfalse };
	vec3_t mins = { 0 }, end = { 0 }, dir = { 0 };
	float drop = 0.0f;

	//Offset the step height
	VectorSet(mins, SHR_NPC->SHR_mins[0], SHR_NPC->SHR_mins[1], SHR_NPC->SHR_mins[2] + STEPSIZE);

	SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, mins, SHR_NPC->SHR_maxs, dest, SHR_NPC->s.number, SHR_NPC->clipmask);

	//Do a simple check
	if (trace.allsolid || trace.startsolid)
	{
		//inside solid
		return qfalse;
	}

	if (trace.fraction < 1.0f)
	{
		//hit something
		if (impact_ent_num != ENTITYNUM_NONE && trace.entityNum == impact_ent_num)
		{
			//hit what we're going after
			return qtrue;
		}
		return qfalse;
	}

	//otherwise, clear path in a straight line.
	//Now at intervals of my size, go along the trace and trace down STEPSIZE to make sure there is a solid floor.
	VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, dir);
	const float dist = VectorNormalize(dir);
	if (dest[2] > SHR_NPC->SHR_currentOrigin[2])
	{
		//going up, check for steps
		drop = STEPSIZE;
	}
	else
	{
		//going down or level, check for moderate drops
		drop = 64;
	}
	for (float i = SHR_NPC->SHR_maxs[0] * 2; i < dist; i += SHR_NPC->SHR_maxs[0] * 2)
	{
		vec3_t start = { 0 };
		//FIXME: does this check the last spot, too?  We're assuming that should be okay since the enemy is there?
		VectorMA(SHR_NPC->SHR_currentOrigin, i, dir, start);
		VectorCopy(start, end);
		end[2] -= drop;
		SHR_Trace(&trace, start, mins, SHR_NPC->SHR_maxs, end, SHR_NPC->s.number, SHR_NPC->clipmask); //SHR_NPC->mins?
		if (trace.fraction < 1.0f || trace.allsolid || trace.startsolid)
		{
			//good to go
			continue;
		}
		//no floor here! (or a long drop?)
		return qfalse;
	}
	//we made it!
	return qtrue;
}

qboolean NPC_MoveDirClear(const int forwardmove, const int rightmove, const qboolean reset)
{
	vec3_t forward = { 0 }, right = { 0 }, test_pos = { 0 }, angles = { 0 }, mins = { 0 };
	trace_t trace = { qfalse };
	float bottom_max = -STEPSIZE * 4 - 1;

	if (!forwardmove && !rightmove)
	{
		//not even moving
		//gi.Printf( "%d skipping walk-cliff check (not moving)\n", level.time );
		return qtrue;
	}

	if (SHR_ucmd.upmove > 0 || SHR_NPC->client->ps.SHR_forceJumpCharge)
	{
		//Going to jump
		//gi.Printf( "%d skipping walk-cliff check (going to jump)\n", level.time );
		return qtrue;
	}

	if (SHR_NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//in the air
		//gi.Printf( "%d skipping walk-cliff check (in air)\n", level.time );
		return qtrue;
	}

	//FIXME: to really do this right, we'd have to actually do a pmove to predict where we're
	//going to be... maybe this should be a flag and pmove handles it and sets a flag so AI knows
	//NEXT frame?  Or just incorporate current velocity, runspeed and possibly friction?
	VectorCopy(SHR_NPC->SHR_mins, mins);
	mins[2] += STEPSIZE;
	angles[PITCH] = angles[ROLL] = 0;
	angles[YAW] = SHR_NPC->client->ps.viewangles[YAW]; //Add SHR_ucmd.angles[YAW]?
	AngleVectors(angles, forward, right, NULL);
	const float fwd_dist = (float)(forwardmove) / 2.0f;
	const float rt_dist = (float)(rightmove) / 2.0f;
	VectorMA(SHR_NPC->SHR_currentOrigin, fwd_dist, forward, test_pos);
	VectorMA(test_pos, rt_dist, right, test_pos);
	SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number, SHR_NPC->clipmask | CONTENTS_BOTCLIP);
	if (trace.allsolid || trace.startsolid)
	{
		//hmm, trace started inside this brush... how do we decide if we should continue?
		//FIXME: what do we do if we start INSIDE a CONTENTS_BOTCLIP? Try the trace again without that in the clipmask?
		if (reset)
		{
			trace.fraction = 1.0f;
		}
		VectorCopy(test_pos, trace.endpos);
	}
	if (trace.fraction < 0.6)
	{
		//Going to bump into something very close, don't move, just turn
		if (SHR_NPC->enemy && trace.entityNum == SHR_NPC->enemy->s.number || SHR_NPCInfo->goalEntity && trace.entityNum ==
			SHR_NPCInfo->goalEntity->s.number)
		{
			//okay to bump into enemy or goal
			//gi.Printf( "%d bump into enemy/goal okay\n", level.time );
			return qtrue;
		}
		if (reset)
		{
			//actually want to screw with the ucmd
			//gi.Printf( "%d avoiding walk into wall (entnum %d)\n", level.time, trace.entityNum );
			SHR_ucmd.forwardmove = 0;
			SHR_ucmd.rightmove = 0;
			VectorClear(SHR_NPC->client->ps.moveDir);
		}
		return qfalse;
	}

	if (SHR_NPCInfo->goalEntity)
	{
		qboolean enemy_in_air = qfalse;

		if (SHR_NPC->NPC->goalEntity->client)
		{
			if (SHR_NPC->NPC->goalEntity->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				enemy_in_air = qtrue;
			}
		}

		if (SHR_NPCInfo->goalEntity->SHR_currentOrigin[2] < SHR_NPC->SHR_currentOrigin[2])
		{
			//goal is below me, okay to step off at least that far plus stepheight
			if (!enemy_in_air)
			{
				bottom_max += SHR_NPCInfo->goalEntity->SHR_currentOrigin[2] - SHR_NPC->SHR_currentOrigin[2];
			}
		}
	}
	VectorCopy(trace.endpos, test_pos);
	test_pos[2] += bottom_max;

	SHR_Trace(&trace, trace.endpos, mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number, SHR_NPC->clipmask);

	//FIXME:Should we try to see if we can still get to our goal using the waypoint network from this trace.endpos?
	//OR: just put NPC clip brushes on these edges (still fall through when die)

	if (trace.allsolid || trace.startsolid)
	{
		//Not going off a cliff
		//gi.Printf( "%d walk off cliff okay (droptrace in solid)\n", level.time );
		return qtrue;
	}

	if (trace.fraction < 1.0)
	{
		//Not going off a cliff
		//FIXME: what if plane.normal is sloped?  We'll slide off, not land... plus this doesn't account for slide-movement...
		//gi.Printf( "%d walk off cliff okay will hit entnum %d at dropdist of %4.2f\n", level.time, trace.entityNum, (trace.fraction*bottom_max) );
		return qtrue;
	}

	//going to fall at least bottom_max, don't move, just turn... is this bad, though?  What if we want them to drop off?
	if (reset)
	{
		//actually want to screw with the ucmd
		//gi.Printf( "%d avoiding walk off cliff\n", level.time );
		SHR_ucmd.forwardmove *= -1.0; //= 0;
		SHR_ucmd.rightmove *= -1.0; //= 0;
		VectorScale(SHR_NPC->client->ps.moveDir, -1, SHR_NPC->client->ps.moveDir);
	}
	return qfalse;
}

#ifndef SP_GAME
// (2026-12-22) does his step end over an edge, further down than he may drop? (NPC_MoveDirClear refuses walls too)
static qboolean Jedi_StepsOverEdge(void)
{
	vec3_t forward = { 0 }, right = { 0 }, end = { 0 }, mins = { 0 };
	vec3_t angles = { 0 };
	trace_t trace = { 0 };

	if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, NPCS.ucmd.rightmove, qfalse))
	{
		return qfalse;
	}
	VectorCopy(NPCS.NPC->r.mins, mins);
	mins[2] += STEPSIZE;
	angles[YAW] = NPCS.NPC->client->ps.viewangles[YAW];
	AngleVectors(angles, forward, right, NULL);
	VectorMA(NPCS.NPC->r.currentOrigin, NPCS.ucmd.forwardmove / 2.0f, forward, end);
	VectorMA(end, NPCS.ucmd.rightmove / 2.0f, right, end);
	trap->Trace(&trace, NPCS.NPC->r.currentOrigin, mins, NPCS.NPC->r.maxs, end, NPCS.NPC->s.number,
		NPCS.NPC->clipmask | CONTENTS_BOTCLIP, qfalse, 0, 0);
	return trace.allsolid || trace.startsolid || trace.fraction >= 0.6f ? qtrue : qfalse;
}
#endif

/*
-------------------------
jedi_hold_position
-------------------------
*/

static void jedi_hold_position(void)
{
	SHR_NPCInfo->goalEntity = NULL;
}

/*
-------------------------
Jedi_Move
-------------------------
*/

static qboolean Jedi_Move(gentity_t * goal, const qboolean retreat)
{
	navInfo_t info SHR_NAVINFO_INIT;

	// bug fix 2026-11-10: the goal was set AFTER NPC_MoveToGoal (base JKA sets it first). One failed step (or bumping
	// the enemy) runs jedi_hold_position, which clears the goal, and from then on every advance steered to no goal,
	// failed and cleared it again: two NPCs further apart than the close-range walk-in just stood there taunting.
	SHR_NPCInfo->combatMove = qtrue;
	SHR_NPCInfo->goalEntity = goal;

	const qboolean moved = NPC_MoveToGoal(qtrue);

	if (retreat)
	{
		SHR_ucmd.forwardmove *= -1;
		SHR_ucmd.rightmove *= -1;
		VectorScale(SHR_NPC->client->ps.moveDir, -1, SHR_NPC->client->ps.moveDir);
	}

	//Get the move info
#ifdef SP_GAME
	NAV_GetLastMove(info);

	//If we hit our target, then stop and fire!
	if (info.flags & NIF_COLLISION && info.blocker == NPC->enemy)
	{
#else
	NAV_GetLastMove(&info);

	//If we hit our target, then stop and fire!
	// (not on the way back from him: the blocker is looked for in his direction. The goal was gone then, and with a wall
	// behind him the duelist stood still for seconds, where SP's goes at the enemy again (2026-12-22))
	if (!retreat && info.flags & NIF_COLLISION && info.blocker == NPCS.NPC->enemy)
	{
#endif
		jedi_hold_position();
	}

	//If our move failed, then reset
	if (moved == qfalse)
	{
		jedi_hold_position();
	}
	return moved;
	}

static qboolean jedi_hunt(void)
{
	if (SHR_NPCInfo->stats.aggression > 1)
	{
		//approach enemy
		SHR_NPCInfo->combatMove = qtrue;
		if (!(SHR_NPCInfo->scriptFlags & SCF_CHASE_ENEMIES))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
		if (SHR_NPCInfo->goalEntity == NULL)
		{
			//hunt
			SHR_NPCInfo->goalEntity = SHR_NPC->enemy;
		}
		else
		{
			//hunt
			SHR_NPCInfo->goalEntity = SHR_NPC->enemy;
			SHR_NPCInfo->goalRadius = 40.0f;
		}

		if (NPC_MoveToGoal(qfalse))
		{
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
		}
	}
	return qfalse;
}

// ---------------------------------------------------------
// RETREAT MODE STARTS HERE
// ---------------------------------------------------------
static void Jedi_StartBackOff(void)
{
	TIMER_Set(SHR_NPC, "roamTime", -level.time);
	TIMER_Set(SHR_NPC, "strafeLeft", -level.time);
	TIMER_Set(SHR_NPC, "strafeRight", -level.time);
	TIMER_Set(SHR_NPC, "walking", -level.time);
	TIMER_Set(SHR_NPC, "moveforward", -level.time);
	TIMER_Set(SHR_NPC, "movenone", -level.time);
	TIMER_Set(SHR_NPC, "moveright", -level.time);
	TIMER_Set(SHR_NPC, "moveleft", -level.time);
	TIMER_Set(SHR_NPC, "movecenter", -level.time);
	TIMER_Set(SHR_NPC, "moveback", 1000);
	SHR_ucmd.forwardmove = -127;
	SHR_ucmd.rightmove = 0;
	SHR_ucmd.upmove = 0;
	if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
	{
		Com_Printf("%s backing off from spin attack!\n", SHR_NPC->NPC_type);
	}
	TIMER_Set(SHR_NPC, "specialEvasion", 1000);
	TIMER_Set(SHR_NPC, "noRetreat", -level.time);

	if (PM_PainAnim(SHR_NPC->client->ps.legsAnim))
	{
		SHR_NPC->client->ps.SHR_legsAnimTimer = 0;
	}
	VectorClear(SHR_NPC->client->ps.moveDir);
}

// Dash spacing (g_SerenityJediEngineMode 2 + g_saberAITactics, 2026-11-10, as SJE): two dashes are at least 1.5 - 2.5 s
// apart (the two dash-outs could come on two frames in a row), and a dash-in uses the same 2-dash budget as the
// dash-outs (DashOutTime, 10 - 15 s from the first dash), so an NPC can't dash in and straight back out.
static qboolean Jedi_DashTactics(void)
{
#ifdef SP_GAME
	return g_SerenityJediEngineMode->integer == 2 && g_saberAITactics && g_saberAITactics->integer ? qtrue : qfalse;
#else
	return jedi_engine_mode == 2 && g_saberAITactics.integer ? qtrue : qfalse;
#endif
}

static qboolean Jedi_DashGapDone(const gentity_t * self)
{
	return !Jedi_DashTactics() || TIMER_Done(self, "dashGap") ? qtrue : qfalse;
}

static void Jedi_DashGapSet(const gentity_t * self)
{
	if (Jedi_DashTactics())
	{
		TIMER_Set(self, "dashGap", Q_irand(1500, 2500));
	}
}

static qboolean Jedi_DashInAllowed(gentity_t * self)
{
	if (!Jedi_DashTactics())
	{
		return qtrue; // dash-ins as before (DashInTime only)
	}
	if (TIMER_Done(self, "DashOutTime"))
	{
		self->Dash_NPC_Count = 0;
	}
	return self->Dash_NPC_Count < 2 && TIMER_Done(self, "dashGap") ? qtrue : qfalse;
}

static void Jedi_DashInUsed(gentity_t * self)
{
	if (!Jedi_DashTactics())
	{
		return;
	}
	self->Dash_NPC_Count++;
	if (self->Dash_NPC_Count == 1)
	{
		TIMER_Set(self, "DashOutTime", Q_irand(10000, 15000));
	}
	Jedi_DashGapSet(self);
}

static void JediDirectionalDashDodge(gentity_t * NPC, gentity_t * enemy)
{
	// -------------------------------------------------
	// DETERMINE DODGE DIRECTION BASED ON ATTACK ANGLE
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, NULL);

	float rightdot = DotProduct(toEnemy, right);

	if (rightdot > 0.3f)      // left dodge
		SHR_ucmd.rightmove = -64;
	else if (rightdot < -0.3f) // right dodge
		SHR_ucmd.rightmove = 64;
	else                // backward dodge
		SHR_ucmd.forwardmove = -64;   // enemy in front ? backward dodge ONLY

	// -------------------------------------------------
	// VELOCITY BURST
	// -------------------------------------------------

	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		NPC->client->ps.velocity[0] = NPC->client->ps.velocity[0] * 2.0f;
		NPC->client->ps.velocity[1] = NPC->client->ps.velocity[1] * 2.0f;

		// Kill any forward velocity (never dash into enemy)
		float forwardVel = DotProduct(NPC->client->ps.velocity, fwd);
		if (forwardVel > 0.0f)
		{
			vec3_t forwardPush = { 0 };
			VectorScale(fwd, forwardVel, forwardPush);
			VectorSubtract(NPC->client->ps.velocity, forwardPush, NPC->client->ps.velocity);
		}
		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------
		NPC->client->SHR_usercmd.rightmove = SHR_ucmd.rightmove;
		NPC->client->SHR_usercmd.forwardmove = SHR_ucmd.forwardmove;

		// play dash anim (reads usercmd, like the player's dash)
		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// ensure saber state is restored to "ready"
		// set both current and next to avoid races with other logic
		NPC->client->ps.saberMove = NPC->client->SHR_saberMoveNext = LS_READY;
	}
}
// ---------------------------------------------------------
// RETREAT MODE ENDS HERE
// ---------------------------------------------------------

static void JediDirectionalDashAttack(gentity_t * NPC, gentity_t * enemy)
{
	// Safety
	if (NPC == NULL || enemy == NULL || NPC->client == NULL)
	{
		return;
	}

	// -------------------------------------------------
	// DETERMINE ATTACK DIRECTION (TOWARD ENEMY)
	// -------------------------------------------------
	vec3_t toEnemy = { 0 };
	VectorSubtract(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, toEnemy);
	VectorNormalize(toEnemy);

	vec3_t fwd = { 0 }, right = { 0 };
	AngleVectors(NPC->client->ps.viewangles, fwd, right, NULL);

	// Forward dash only (attack intent)
	SHR_ucmd.forwardmove = 127;   // max forward input
	SHR_ucmd.rightmove = 0;

	// -------------------------------------------------
	// VELOCITY BURST TOWARD ENEMY
	// -------------------------------------------------
	if (NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// Strong forward push
		vec3_t dashVel = { 0 };
		VectorScale(toEnemy, 600.0f, dashVel);   // adjust strength as needed

		NPC->client->ps.velocity[0] = dashVel[0];
		NPC->client->ps.velocity[1] = dashVel[1];
		// keep Z velocity unchanged

		// -------------------------------------------------
		// DASH ANIMATION + SOUND
		// -------------------------------------------------
		NPC->client->SHR_usercmd.forwardmove = SHR_ucmd.forwardmove;
		NPC->client->SHR_usercmd.rightmove = SHR_ucmd.rightmove;

		ForceDashAnimDash(NPC);
		G_SoundOnEnt(NPC, CHAN_BODY, "sound/weapons/force/dash.mp3");

		// Saber ready for attack
		NPC->client->ps.saberMove = LS_READY;
		NPC->client->SHR_saberMoveNext = LS_READY;
#ifdef SP_GAME
	}
}

#define JEDI_TRACK_SMART (g_SerenityJediEngineMode->integer > 1 && g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0)
#else
}
	}

#undef JEDI_TRACK_SMART
#define JEDI_TRACK_SMART (jedi_engine_mode > 1 && g_npc_is_smart.integer != 0)
#endif
// (2026-12-21) where this NPC last really SAW its enemy (enemy number + 1, 0 = none): jedi_combat sets
// enemyLastSeenLocation to the enemy every frame, seen or not, so Jedi_Track (no route over waypoints) walked
// straight at him through walls. Not kept in save games: after loading the NPC has to see him again first.
static vec3_t jedi_seen_spot[MAX_GENTITIES];
static int jedi_seen_enemy[MAX_GENTITIES];

static void Jedi_NoteSeenSpot(void)
{
	if (!JEDI_TRACK_SMART || !SHR_NPC->enemy || !SHR_ClearLOSEnt(SHR_NPC->enemy))
	{
		return;
	}
	VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, jedi_seen_spot[SHR_NPC->s.number]);
	jedi_seen_enemy[SHR_NPC->s.number] = SHR_NPC->enemy->s.number + 1;
}

static qboolean Jedi_Track(void)
{
	if (SHR_NPC->s.weapon == WP_SABER && JEDI_TRACK_SMART && SHR_NPC->enemy
		&& jedi_seen_enemy[SHR_NPC->s.number] == SHR_NPC->enemy->s.number + 1)
	{
		//if we're at all interested in fighting, go to where we last saw him (not where he is now)
		if (SHR_NPCInfo->stats.aggression > 1
			&& DistanceSquared(SHR_NPC->SHR_currentOrigin, jedi_seen_spot[SHR_NPC->s.number]) > 32.0f * 32.0f)
		{//approach that spot
			SHR_NPCInfo->combatMove = qtrue;
			NPC_SetMoveGoal(SHR_NPC, jedi_seen_spot[SHR_NPC->s.number], 16, qtrue, -1, NULL);
			if (NPC_MoveToGoal(qfalse))
			{
				NPC_UpdateAngles(qtrue, qtrue);
				return qtrue;
			}
		}
	}
	return qfalse;
}

static qboolean jedi_retreat(void)
{
	if (!TIMER_Done(SHR_NPC, "noRetreat"))
	{
		//don't actually move
		return qfalse;
	}
	return Jedi_Move(SHR_NPC->enemy, qtrue);
}

static qboolean jedi_advance(void)
{
	if (SHR_NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
	{
		return qfalse;
	}
	if (!SHR_NPC->client->ps.saberInFlight)
	{
		SHR_ActivateSaber(SHR_NPC);
	}
	return Jedi_Move(SHR_NPC->enemy, qfalse);
}

#ifdef SP_GAME
extern qboolean WP_SaberBlasterAIKeep(const gentity_t * ent); // wp_saber.cpp, item 371
#endif

static void Jedi_AdjustSaberAnimLevel(const gentity_t * self, int new_level)
{
	if (!self || !self->client)
	{
		return;
	}

	if (WP_SaberBlasterAIKeep(self))
	{//a Kyle NPC stays in SS_BLASTER (g_saberAIBlaster, item 371): pistol out of saber reach, saber close up
		return;
	}
	// (2026-12-21) from here on as SP: the dual and the staff style stay, and he only takes a style he knows (his NPC file and
	// his sabers). He took any style, and past Tavion came the dual and the staff one, which only a hit got him out of.
	if (self->NPC && (self->client->ps.SHR_saberAnimLevel == SS_DUAL || self->client->ps.SHR_saberAnimLevel == SS_STAFF))
	{
		return;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove)
		|| PM_SaberInStart(self->client->ps.saberMove)
		|| PM_SaberInTransition(self->client->ps.saberMove)
		|| BG_InKnockDown(self->client->ps.legsAnim)
		|| BG_InKnockDown(self->client->ps.torsoAnim)
		|| PM_InRoll(&self->client->ps)
		|| PM_SuperBreakLoseAnim(self->client->ps.torsoAnim)
		|| PM_SuperBreakWinAnim(self->client->ps.torsoAnim)
		|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
		|| PM_InSpecialJump(self->client->ps.torsoAnim)
		|| PM_SaberInBounce(self->client->ps.saberMove)
		|| PM_SaberInKnockaway(self->client->ps.saberMove)
		|| PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return;
	}

	// 2026-11-10 (audit): "if (self->client->playerTeam == TEAM_ENEMY)" had the same code in both branches; kept one
	if (!Q_stricmp("cultist_saber_all", self->NPC_type)
		|| !Q_stricmp("cultist_saber_all_throw", self->NPC_type)
		|| !Q_stricmp("md_maul_tcw", self->NPC_type)
		|| !Q_stricmp("md_maul_cyber_tcw", self->NPC_type))
	{
		//use any, regardless of rank, etc.
	}
	else if (!Q_stricmp("cultist_saber", self->NPC_type)
		|| !Q_stricmp("cultist_saber_throw", self->NPC_type))
	{
		//fast only
		self->client->ps.SHR_saberAnimLevel = SS_FAST;
	}
	else if (!Q_stricmp("cultist_saber_med", self->NPC_type)
		|| !Q_stricmp("cultist_saber_med_throw", self->NPC_type))
	{
		//med only
		self->client->ps.SHR_saberAnimLevel = SS_MEDIUM;
	}
	else if (!Q_stricmp("cultist_saber_strong", self->NPC_type)
		|| !Q_stricmp("cultist_saber_strong_throw", self->NPC_type))
	{
		//strong only
		self->client->ps.SHR_saberAnimLevel = SS_STRONG;
	}
	else if (npc_is_dual_style(self))
	{
		//dual only (and stay: the random style picked below used to replace it)
		self->client->ps.SHR_saberAnimLevel = SS_DUAL;
		return;
	}
	else if (npc_is_staff_style(self))
	{
		//staff only (and stay: the random style picked below used to replace it)
		self->client->ps.SHR_saberAnimLevel = SS_STAFF;
		return;
	}
	else
	{
		//use any, regardless of rank, etc.
	}
#ifdef SP_GAME
	if (new_level < SS_FAST)
	{
		Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_STAFF));
	}
	else if (new_level > SS_BLASTER) // SS_BLASTER
	{
		Jedi_AdjustSaberAnimLevel(NPC, Q_irand(SS_FAST, SS_STAFF));
	}
	//use the different attacks, how often they switch and under what circumstances
	if (!(self->client->ps.saberStylesKnown & 1 << new_level))
	{
#else
	if (new_level < SS_FAST || new_level > SS_BLASTER)
	{
		new_level = Q_irand(SS_FAST, SS_STAFF);
	}
	//use the different attacks, how often they switch and under what circumstances
	if (!(self->client->saberStylesKnown & 1 << new_level) || new_level == SS_BLASTER && !G_ValidSaberStyle(self, new_level))
	{
#endif
		//don't know that style, sorry
		return;
	}
	//go ahead and set it
	self->client->ps.SHR_saberAnimLevel = new_level;

#ifdef SP_GAME
	if (d_JediAI->integer || d_combatinfo->integer || g_DebugSaberCombat->integer)
	{
#else
	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
#endif
		switch (self->client->ps.SHR_saberAnimLevel)
		{
		case SS_FAST:
			SHR_Printf(S_COLOR_GREEN"%s Saber Attack Set: fast\n", self->NPC_type);
			break;
		case SS_MEDIUM:
			SHR_Printf(S_COLOR_YELLOW"%s Saber Attack Set: medium\n", self->NPC_type);
			break;
		case SS_STRONG:
			SHR_Printf(S_COLOR_RED"%s Saber Attack Set: strong\n", self->NPC_type);
			break;
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER
			SHR_Printf(S_COLOR_RED"%s Saber Attack Set: desann\n", self->NPC_type);
			break;
		case SS_TAVION:
#ifdef SP_GAME
			gi.Printf(S_COLOR_MAGENTA"%s Saber Attack Set: tavion\n", self->NPC_type);
#else
			Com_Printf(S_COLOR_RED"%s Saber Attack Set: tavion\n", self->NPC_type);
#endif
			break;
		case SS_DUAL:
			SHR_Printf(S_COLOR_CYAN"%s Saber Attack Set: dual\n", self->NPC_type);
			break;
		case SS_STAFF:
			SHR_Printf(S_COLOR_ORANGE"%s Saber Attack Set: staff\n", self->NPC_type);
			break;
		default:;
		}
	}
	}

static void jedi_check_decrease_saberAnimLevel(void)
{
	if (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DUAL || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STAFF)
	{
		return;
	}

#ifdef SP_GAME
	if (!NPC->client->ps.weaponTime && !(ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS)))
	{
#else
	if (!NPCS.NPC->client->ps.weaponTime && !(NPCS.ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER)))
	{
#endif
		//not attacking
		if (TIMER_Done(SHR_NPC, "saberLevelDebounce") && !Q_irand(0, 10))
		{
			if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
				|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
				|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
				|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
				|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
				&& SHR_NPC->client->ps.SHR_saberAnimLevel != SS_STAFF
				&& SHR_NPC->client->ps.SHR_saberAnimLevel != SS_DUAL
				&& !npc_is_staff_style(SHR_NPC)
				&& !npc_is_dual_style(SHR_NPC))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(SHR_NPC, Q_irand(SS_FAST, SS_TAVION));
			}
			TIMER_Set(SHR_NPC, "saberLevelDebounce", Q_irand(3000, 10000));
		}
	}
	else
	{
		TIMER_Set(SHR_NPC, "saberLevelDebounce", Q_irand(1000, 5000));
	}
	}

#ifndef SP_GAME
extern qboolean WP_SaberAITauntWanted(const gentity_t * npc);
extern void WP_SaberAITauntClear(const gentity_t * npc);

extern int WP_SaberAITurtleTime(const gentity_t * enemy); // w_saberblocking.c, saber read pack (2026-11-22)
extern qboolean WP_SaberAIFinisherOn(void);
static qboolean Jedi_MeleeGoodMoment(const gentity_t * enemy);
static qboolean Jedi_MeleeTargetInReach(const gentity_t * self, const gentity_t * enemy, const float reach);
#endif

static qboolean jedi_decide_kick(void)
{
	if (PM_InKnockDown(&SHR_NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InRoll(&SHR_NPC->client->ps))
	{
		return qfalse;
	}
	if (PM_InGetUp(&SHR_NPC->client->ps))
	{
		return qfalse;
	}
	if (SHR_NPC->enemy->s.number < MAX_CLIENTS)
	{
#ifdef SP_GAME
		return qfalse;
#else
		// a player: never (g_saberAITactics 0). With tactics on, only when he turtles or is low on block points, and
		// only when he is really in reach (the callers check G_CanKickEntity as well) (2026-11-09)
		if (!g_saberAITactics.integer
			|| !Jedi_MeleeGoodMoment(NPCS.NPC->enemy)
			|| !Jedi_MeleeTargetInReach(NPCS.NPC, NPCS.NPC->enemy, 72.0f))
		{
			return qfalse;
		}
#endif
	}
	if (SHR_CVAR(g_AllowMawKick).integer < 1 && jedi_forbidden_kicker(SHR_NPC))
	{
		//never kick
		return qfalse;
	}
	if (Q_irand(0, RANK_CAPTAIN + 5) > SHR_NPCInfo->rank && WP_SaberAITurtleTime(SHR_NPC->enemy) < 3000) // turtle break: 3 s+ always
	{
		//low chance, based on rank
		return qfalse;
	}
	if (Q_irand(0, 10) > SHR_NPCInfo->stats.aggression && WP_SaberAITurtleTime(SHR_NPC->enemy) < 3000)
	{
		//the madder the better
		return qfalse;
	}
	if (!TIMER_Done(SHR_NPC, "kickDebounce"))
	{
		//just did one
		return qfalse;
	}
	if (Q_irand(0, 3) == 0) {
		// random chance
		return qfalse;
	}
#ifdef SP_GAME
	if (NPC->enemy && NPC->enemy->client &&
		((NPC->enemy->client->ps.weapon == WP_SABER && NPC->enemy->client->ps.saberFatigueChainCount <= MISHAPLEVEL_LIGHT) ||
			(NPC->enemy->client->ps.weapon != WP_SABER && NPC->enemy->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_LIGHT) ||
			(g_SerenityJediEngineMode->integer == 2 && NPC->enemy->client->ps.blockPoints > BLOCKPOINTS_KNOCKAWAY) ||
			(g_SerenityJediEngineMode->integer != 2 && NPC->enemy->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY)))
	{
#else
	if (NPCS.NPC->enemy && NPCS.NPC->enemy->client &&
		((NPCS.NPC->enemy->client->ps.weapon == WP_SABER && NPCS.NPC->enemy->client->ps.saberFatigueChainCount <= MISHAPLEVEL_LIGHT) ||
			(NPCS.NPC->enemy->client->ps.weapon != WP_SABER && NPCS.NPC->enemy->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_LIGHT) ||
			(jedi_engine_mode == 2 && NPCS.NPC->enemy->client->ps.fd.blockPoints > BLOCKPOINTS_KNOCKAWAY) ||
			(jedi_engine_mode != 2 && NPCS.NPC->enemy->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY)))
	{
#endif
		// enemy is not fatigued
		return qfalse;
	}
	if (SHR_NPC->client->ps.weapon == WP_SABER)
	{
		if (SHR_NPC->client->SHR_saber[0].saberFlags & SFL_NO_KICKS)
		{
			return qfalse;
		}
		if (SHR_CVAR(g_AllowMawKick).integer < 1 && jedi_forbidden_kicker(SHR_NPC))
		{
			return qfalse;
		}
#ifdef SP_GAME
		if (NPC->client->ps.dualSabers && NPC->client->ps.saber[1].saberFlags & SFL_NO_KICKS)
		{
#else
		if ((NPCS.NPC->client->saber[1].model[0] != 0) && NPCS.NPC->client->saber[1].saberFlags & SFL_NO_KICKS)
		{
#endif
			return qfalse;
		}
		if (SHR_NPC->client->SHR_saber[0].saberFlags & SFL_NOT_THROWABLE)
		{
			return qfalse;
		}
		if (PM_SaberInMassiveBounce(SHR_NPC->client->ps.torsoAnim) ||
			PM_SaberInBounce(SHR_NPC->client->ps.saberMove) ||
			PM_SaberInBashedAnim(SHR_NPC->client->ps.torsoAnim) ||
			PM_SaberInAttack(SHR_NPC->client->ps.saberMove) ||
			PM_SaberInStart(SHR_NPC->client->ps.saberMove) ||
			PM_SaberInReturn(SHR_NPC->client->ps.saberMove))
		{
			return qfalse;
		}
		}
	//go for it!
	return qtrue;
	}

#ifdef SP_GAME
static void kyle_grab_enemy(void)
{
	WP_SabersCheckLock2(NPC, NPC->enemy, static_cast<sabersLockMode_t>(Q_irand(LOCK_KYLE_GRAB1, LOCK_KYLE_GRAB2)));
	TIMER_Set(NPC, "grabEnemyDebounce", NPC->client->ps.torsoAnimTimer + Q_irand(6000, 20000));
}

static void npc_grab_player(void)
{
	WP_SabersCheckLock2(NPC, NPC->enemy, static_cast<sabersLockMode_t>(Q_irand(LOCK_KYLE_GRAB1, LOCK_KYLE_GRAB2)));
#else
/*
==========================================================================================
KYLE GRAPPLE CODE
==========================================================================================
*/

static void kyle_grab_enemy(void)
{
	TIMER_Set(NPCS.NPC, "grabEnemyDebounce", NPCS.NPC->client->ps.torsoTimer + Q_irand(4000, 20000));
}

static void npc_grab_player(void)
{
	// SP grabs the player with a saber-lock grab (LOCK_KYLE_GRAB1/2), which MP's saber locks don't have
	kyle_grab_enemy();
#endif
	TIMER_Set(SHR_NPC, "NPC_GrabPlayerDebounce", SHR_NPC->client->ps.SHR_torsoAnimTimer + Q_irand(20000, 30000));
}

static void kyle_try_grab(void)
{
	//have the kyle boss NPC attempt a grab.
	NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	SHR_NPC->client->ps.SHR_torsoAnimTimer += 200;
	SHR_NPC->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
	SHR_NPC->client->ps.saberMove = SHR_NPC->client->SHR_saberMoveNext = LS_READY;
	VectorClear(SHR_NPC->client->ps.velocity);
	VectorClear(SHR_NPC->client->ps.moveDir);
	SHR_ucmd.rightmove = SHR_ucmd.forwardmove = SHR_ucmd.upmove = 0;
	SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
	//WTF?
	SHR_SabersOff(&SHR_NPC->client->ps);
}

static qboolean kyle_can_do_grab(void)
{
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer)
	{
#else
	if (jedi_engine_mode)
	{
#endif
		if (SHR_NPC->client->NPC_class == CLASS_KYLE
			&& SHR_NPC->client->ps.SHR_forcePower > BLOCKPOINTS_FULL
			&& SHR_NPC->client->ps.SHR_blockPoints > BLOCKPOINTS_FULL
			&& SHR_NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_FOUR
			&& SHR_NPCInfo->rank >= RANK_COMMANDER)
		{
			//Boss Kyle
			if (SHR_NPC->enemy && SHR_NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(SHR_NPC, "NPC_GrabPlayerDebounce"))
				{
					//okay to grab again
					if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
#ifdef SP_GAME
						if (!PM_InOnGroundAnim(&NPC->enemy->client->ps))
						{
#else
						if (!PM_InOnGroundAnim(NPCS.NPC->enemy->client->ps.legsAnim))
						{
#endif
							if ((SHR_NPC->client->ps.weaponTime <= 200 || SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !SHR_NPC->client->ps.saberInFlight)
							{
								if (fabs(SHR_NPC->enemy->SHR_currentOrigin[2] - SHR_NPC->SHR_currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
						}
					}
				}
			}
		}
	else
	{
		if (SHR_NPC->client->NPC_class == CLASS_KYLE && SHR_NPC->spawnflags & 1)
		{
			//Boss Kyle
			if (SHR_NPC->enemy && SHR_NPC->enemy->client)
			{
				//have a valid enemy
				if (TIMER_Done(SHR_NPC, "grabEnemyDebounce"))
				{
					//okay to grab again
					if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						//me and enemy are on ground
#ifdef SP_GAME
						if (!PM_InOnGroundAnim(&NPC->enemy->client->ps))
						{
#else
						if (!PM_InOnGroundAnim(NPCS.NPC->enemy->client->ps.legsAnim))
						{
#endif
							if ((SHR_NPC->client->ps.weaponTime <= 200 || SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
								&& !SHR_NPC->client->ps.saberInFlight)
							{
								if (fabs(SHR_NPC->enemy->SHR_currentOrigin[2] - SHR_NPC->SHR_currentOrigin[2]) <= 8.0f)
								{
									//close to same level of ground
									if (DistanceSquared(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) <= 10000.0f)
									{
										return qtrue;
									}
								}
							}
						}
						}
					}
				}
			}
		}
	return qfalse;
	}

#ifdef SP_GAME
constexpr auto MELEE_DIST_SQUARED = 6400;

extern qboolean WP_SaberAITauntWanted(const gentity_t * npc);
extern void WP_SaberAITauntClear(const gentity_t * npc);
#endif

// real reach (origin to origin, about the same height); the AI's enemy_dist is a straight distance minus the saber
// length, so it can't be used for fists and feet
static qboolean Jedi_MeleeTargetInReach(const gentity_t * self, const gentity_t * enemy, const float reach)
{
	if (!self || !enemy)
	{
		return qfalse;
	}
	if (fabs(enemy->SHR_currentOrigin[2] - self->SHR_currentOrigin[2]) > 48.0f)
	{
		return qfalse;
	}
	return DistanceSquared(self->SHR_currentOrigin, enemy->SHR_currentOrigin) <= reach * reach ? qtrue : qfalse;
}

#ifdef SP_GAME
extern int WP_SaberAITurtleTime(const gentity_t * enemy); // wp_saberblocking.cpp, saber read pack (2026-11-22)
extern qboolean WP_SaberAIFinisherOn();
#endif
static qboolean Jedi_MeleeGoodMoment(const gentity_t * enemy)
{
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer != 2 || !g_saberAITactics || !g_saberAITactics->integer
		|| !enemy || !enemy->client)
	{
#else
	if (!g_saberAITactics.integer || !enemy || !enemy->client)
	{
#endif
		return qtrue; // old behaviour
	}
	if (enemy->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(enemy))
	{
		return qtrue; // NPC vs NPC unchanged
	}
	if (enemy->client->ps.SHR_blockPoints < BLOCKPOINTS_THIRTY)
	{
		return qtrue; // worn down: punish him
	}
	return WP_SaberAIEnemyTurtling(enemy);
	}
#ifdef SP_GAME
extern void AddNPCBlockPointBonus(const gentity_t * self);
#endif
/*
===========================
NPC_HandleSlapMelee

Handles all slap/kick melee logic.
Returns:
	qtrue  = slap logic consumed the frame
	qfalse = continue normal combat logic
===========================
*/
static qboolean NPC_HandleSlapMelee(gentity_t * NPC, gentity_t * enemy, int enemyDist)
{
	playerState_t* ps = &NPC->client->ps;

	if (enemy == NULL)
	{
		return qfalse;
	}

#ifdef SP_GAME
	// 2026-11-09 (bug, every mode that slaps, DH): enemyDist is a straight distance minus the saber length, but it was
	// compared with MELEE_DIST_SQUARED (6400, a squared value), so NPCs started slaps - and landed them, knockdown
	// included - from up to 6400 units away. Use the real distance: within 80 units and about the same height.
	(void)enemyDist;
#endif

	// 2026-11-09: enemyDist is a straight distance minus the saber length, but it was compared with MELEE_DIST_SQUARED
	// (6400, a squared value), so NPCs started slaps - and landed them - from up to 6400 units away. Use the real
	// distance instead: within 80 units (MELEE_DIST_SQUARED) and about the same height.
	const qboolean in_reach = Jedi_MeleeTargetInReach(NPC, enemy, 80.0f);

	qboolean in_melee_range = (qboolean)
		(in_reach &&
			(ps->weaponTime == 0) &&
			(PM_InKnockDown(ps) == qfalse));

#ifndef SP_GAME
	(void)enemyDist;
#endif

	qboolean enemy_in_front = (qboolean)
		InFront(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, ps->viewangles, 0.3f);

	qboolean enemy_behind = (qboolean)
		(!enemy_in_front &&
			!InFront(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, ps->viewangles, 0.25f));

	int anim = ps->torsoAnim;

	qboolean in_slap_anim = (qboolean)
		((anim == BOTH_A7_SLAP_R || anim == BOTH_A7_SLAP_R_GALEN) ||
			(anim == BOTH_A7_SLAP_L || anim == BOTH_A7_SLAP_L_GALEN) ||
			anim == BOTH_A7_KICK_B ||
			(anim == BOTH_SWEEP_KICK || anim == BOTH_SWEEP_KICK_GALEN) ||
			anim == BOTH_A7_HILT);

	// ------------------------------------------------------------
	// 1. In a slap/kick this function started: handle the hit every frame (bug, 2026-11-09: it sat behind the 1-in-4
	//    roll of can_slap, so the hit landed late or not at all). Only when he is really in reach and in front, not
	//    already knocked down, and once per swing (the kick trace in g_active can hit with the same anim)
	// ------------------------------------------------------------
	if (in_slap_anim == qtrue && TIMER_Done(NPC, "slapHitWindow") == qfalse)
	{
		if (TIMER_Done(NPC, "smackTime") == qtrue &&
			SHR_NPCInfo->blockedDebounceTime == 0)
		{
			if (in_reach == qtrue && enemy_in_front == qtrue
				&& enemy->client
				&& !PM_InKnockDown(&enemy->client->ps)
				&& TIMER_Done(enemy, "kickedDebounce"))
			{
				vec3_t smack_dir = { 0 };
				VectorSubtract(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, smack_dir);
				smack_dir[2] += 20;
				VectorNormalize(smack_dir);

				// Punch sound
				SHR_Sound(enemy, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

				// Pain sound
				SHR_Sound(enemy, G_SoundIndex(va("sound/chars/%s/misc/pain0%d",
					enemy->NPC_type, Q_irand(1, 3))));

				G_Damage(enemy, NPC, NPC, smack_dir, NPC->SHR_currentOrigin,
					(SHR_SPSKILL + 1) * Q_irand(2, 5),
					DAMAGE_NO_KNOCKBACK, MOD_MELEE);

				WP_AbsorbKick(enemy, NPC, smack_dir);
				TIMER_Set(enemy, "kickedDebounce", 500);

				SHR_NPCInfo->blockedDebounceTime = 1;
			}
		}

		return qtrue;
	}

	// ------------------------------------------------------------
	// 2. can_slap
	// ------------------------------------------------------------
#ifdef SP_GAME
	qboolean can_slap = (qboolean)
		(g_spskill->integer > 1 &&
			g_SerenityJediEngineMode->integer &&
			!in_camera &&
			npc_can_do_slap() &&
			in_melee_range &&
			!(ucmd.buttons & (BUTTON_ATTACK |
				BUTTON_ALT_ATTACK |
				BUTTON_FORCE_FOCUS |
				BUTTON_USE |
				BUTTON_BLOCK |
				BUTTON_FORCE_LIGHTNING |
				BUTTON_FORCEGRIP |
				BUTTON_FORCEGRASP)) &&
			(PM_InKnockDown(ps) == qfalse) &&
			(Q_irand(0, 3) == 0));
#else
	qboolean can_slap = (qboolean)
		(g_npcspskill.integer > 1 &&
			jedi_engine_mode &&
			!in_camera &&
			npc_can_do_slap() &&
			in_melee_range &&
			!(NPCS.ucmd.buttons & (BUTTON_ATTACK |
				BUTTON_ALT_ATTACK |
				BUTTON_FORCEPOWER |
				BUTTON_USE |
				BUTTON_BLOCK |
				BUTTON_FORCE_LIGHTNING |
				BUTTON_FORCEGRIP)) &&
			(PM_InKnockDown(ps) == qfalse) &&
			(Q_irand(0, 3) == 0));
#endif

	if (can_slap == qfalse)
	{
		return qfalse;
	}

	if (in_slap_anim == qtrue)
	{
		// a slap/kick anim started elsewhere: let it play
		return qtrue;
	}

	// ------------------------------------------------------------
	// 3. Not in slap anim - decide which melee attack to start
	// ------------------------------------------------------------
	if (in_melee_range == qfalse)
	{
		return qfalse;
	}

	// FRONT SLAP (mode 2 + g_saberAITactics: only when he turtles or is worn down)
	if (enemy_in_front == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue && Jedi_MeleeGoodMoment(enemy))
		{
			int swing_anim =
				(NPC->health > BLOCKPOINTS_HALF)
				? Q_irand(BOTH_A7_SLAP_L, BOTH_A7_SLAP_R)
				: BOTH_A7_HILT;
			swing_anim = Jedi_GalenAnim(NPC, swing_anim);

			SHR_Sound(enemy, G_SoundIndex(va("sound/weapons/melee/swing%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (ps->SHR_blockPoints > BLOCKPOINTS_THIRTY)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->SHR_torsoAnimTimer + Q_irand(20000, 30000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->SHR_torsoAnimTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->SHR_torsoAnimTimer);
			SHR_NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}
	// BACK KICK
	else if (enemy_behind == qtrue)
	{
		if (TIMER_Done(NPC, "attackDelay") == qtrue)
		{
			// (2026-12-23) one of the two: the 1500 anims between them in anims.h are no kicks
			int swing_anim = Q_irand(0, 1) ? BOTH_A7_KICK_B : BOTH_SWEEP_KICK;
			swing_anim = Jedi_GalenAnim(NPC, swing_anim);

			SHR_Sound(enemy, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
			G_AddVoiceEvent(NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 12000);

			NPC_SetAnim(NPC, SETANIM_BOTH, swing_anim,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (NPC->health > BLOCKPOINTS_HALF)
			{
				TIMER_Set(NPC, "attackDelay",
					ps->SHR_torsoAnimTimer + Q_irand(15000, 20000));
			}
			else
			{
				TIMER_Set(NPC, "attackDelay",
					ps->SHR_torsoAnimTimer + Q_irand(5000, 10000));
			}

			TIMER_Set(NPC, "smackTime", 300);
			TIMER_Set(NPC, "slapHitWindow", ps->SHR_torsoAnimTimer);
			SHR_NPCInfo->blockedDebounceTime = 0;

			return qtrue;
		}
	}

	return qfalse;     // no slap action taken
}

#ifdef SP_GAME
// Recover (g_saberAIRecover 1, g_SerenityJediEngineMode 2 only, 2026-11-09, as SJE: DH: NPCs do what a player would
// do: back off to get health back, meditate for block points when it is safe). A saber NPC low on block points (< 30)
// or on health (<= 1/3, with Force Heal ready) backs off for up to 3-4 s, guard up, until it is 320+ units from its
// enemy; the meditation / heal of Jedi_CombatDistance (sections 4 and 5) then happens there. An enemy that runs it down
// is fought, meditation stops when the enemy comes within 192 units, and it can only start once every 30 s (Padawan)
// down to 15 s (Jedi Master), so it never turns into running away all fight.
extern cvar_t* g_saberAIRecover;
#endif

// Recover (g_saberAIRecover 1, SJE SP item 287, MP port 2026-11-09, DH: NPCs do what a player would do: back off to get
// health back, meditate for block points when it is safe). A saber NPC low on block points (< 30) or on health (<= 1/3,
// with Force Heal ready) backs off for up to 3-4 s, guard up, until it is 320+ units from its enemy; the meditation /
// heal of Jedi_CombatDistance (sections 4 and 5) then happens there. An enemy that runs it down is fought, meditation
// stops when the enemy comes within 192 units, and it can only start once every 30 s (easy) down to 15 s (hardest).
static qboolean Jedi_RecoverBackOff(const int enemy_dist)
{
	playerState_t* ps = &SHR_NPC->client->ps;
	gentity_t* enemy = SHR_NPC->enemy; // not const: InFront takes a plain vec3_t

#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer != 2 || !g_saberAIRecover || !g_saberAIRecover->integer || in_camera
		|| !enemy || !enemy->client || enemy->health <= 0 || ps->weapon != WP_SABER || G_ControlledByPlayer(NPC))
	{
#else
	const int skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);

	if (!g_saberAIRecover.integer || in_camera || !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || G_ControlledByPlayer(NPCS.NPC))
	{
#endif
		return qfalse;
	}

	// meditating and the enemy is coming: get up
	if ((ps->legsAnim == BOTH_MEDITATE_SABER || ps->torsoAnim == BOTH_MEDITATE_SABER) && enemy_dist < 192)
	{
		ps->SHR_legsAnimTimer = 0;
		ps->SHR_torsoAnimTimer = 0;
#ifdef SP_GAME
		ps->eFlags &= ~EF_MEDITATING;
#endif
		ps->powerups[PW_MEDITATE] = 0;
		TIMER_Set(SHR_NPC, "recoverBackOff", -level.time);
		return qfalse;
	}

	if (PM_InKnockDown(ps) || ps->saberLockTime > level.time || ps->saberInFlight || jedi_saber_busy(SHR_NPC))
	{
		return qfalse;
	}

	if (TIMER_Done(SHR_NPC, "recoverBackOff"))
	{
		// not backing off: should it start?
		const qboolean low_bp = ps->SHR_blockPoints < BLOCKPOINTS_THIRTY ? qtrue : qfalse;
		const qboolean low_health = SHR_NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 && ps->SHR_forcePowerLevel[FP_HEAL] > 0
			&& ps->SHR_forcePower >= 25 && TIMER_Done(SHR_NPC, "heal") ? qtrue : qfalse;

		if (!low_bp && !low_health)
		{
			return qfalse;
		}
		if (enemy_dist >= 320 || !TIMER_Done(SHR_NPC, "recoverCooldown"))
		{
			return qfalse;
		}
		TIMER_Set(SHR_NPC, "recoverBackOff", Q_irand(3000, 4000));
#ifdef SP_GAME
		TIMER_Set(NPC, "recoverCooldown", 30000 - 5000 * g_spskill->integer);
#else
		TIMER_Set(NPCS.NPC, "recoverCooldown", 30000 - 5000 * skill);
#endif
		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
			Com_Printf("%s backs off to recover (%s)\n", SHR_NPC->NPC_type, low_bp ? "block points" : "health");
		}
	}

	// backing off
	if (enemy_dist >= 320)
	{
		TIMER_Set(SHR_NPC, "recoverBackOff", -level.time); // far enough: sections 4 / 5 meditate or heal
		return qfalse;
	}
	if (enemy_dist < 96 && InFront(enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, ps->viewangles, 0.3f))
	{
		TIMER_Set(SHR_NPC, "recoverBackOff", -level.time); // run down: stand and fight
		return qfalse;
	}
#ifdef SP_GAME
	if (!ps->SaberActive())
	{
		ps->SaberActivate();
#else
	if (!SHR_SaberActive(ps))
	{
		WP_ActivateSaber(NPCS.NPC);
#endif
	}
	ps->speed = SHR_NPCInfo->stats.runSpeed;
	SHR_ucmd.buttons &= ~BUTTON_WALKING;
	TIMER_Set(SHR_NPC, "noRetreat", -level.time);
	jedi_retreat();
	return qtrue;
	}

// Taunt (g_saberAITactics 1, mode 2 only, 2026-11-09): now and then, like a player would - right after it
// perfect-parried the player or broke his guard, or when the player backs off while it is still healthy. Only at a
// safe distance (128-400), never while either of them swings, and at most once every 20 s.
static qboolean Jedi_TacticalTaunt(const int enemy_dist)
{
	playerState_t* ps = &SHR_NPC->client->ps;
	const gentity_t* enemy = SHR_NPC->enemy;

#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer != 2 || !g_saberAITactics || !g_saberAITactics->integer
		|| in_camera
		|| !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| enemy_dist < 128 || enemy_dist > 400
		|| ps->weaponTime > 0
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps)
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInAttack(enemy->client->ps.saberMove) || PM_SaberInStart(enemy->client->ps.saberMove)
		|| ps->torsoAnim == BOTH_ENGAGETAUNT || ps->torsoAnim == BOTH_ENGAGETAUNT_DOOKU
		|| ps->torsoAnim == BOTH_DUAL_TAUNT || ps->torsoAnim == BOTH_STAFF_TAUNT
		|| !TIMER_Done(NPC, "tacticalTaunt")
		|| !TIMER_Done(NPC, "recoverBackOff"))
	{
		return qfalse;
	}

	qboolean want = WP_SaberAITauntWanted(NPC);

	if (!want && NPC->health > NPC->max_health / 2 && !Q_irand(0, 40))
	{
#else
	qboolean want = qfalse;

	if (!g_saberAITactics.integer
		|| in_camera
		|| !enemy || !enemy->client || enemy->health <= 0
		|| ps->weapon != WP_SABER || !SHR_SaberActive(ps) || ps->saberInFlight
		|| enemy_dist < 128 || enemy_dist > 400
		|| ps->weaponTime > 0
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps)
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInAttack(enemy->client->ps.saberMove) || PM_SaberInStart(enemy->client->ps.saberMove)
		|| ps->torsoAnim == BOTH_ENGAGETAUNT || ps->torsoAnim == BOTH_ENGAGETAUNT_DOOKU || ps->torsoAnim == BOTH_DUAL_TAUNT || ps->torsoAnim == BOTH_STAFF_TAUNT
		|| !TIMER_Done(NPCS.NPC, "tacticalTaunt")
		|| !TIMER_Done(NPCS.NPC, "recoverBackOff"))
	{
		return qfalse;
	}

	want = WP_SaberAITauntWanted(NPCS.NPC);

	if (!want && NPCS.NPC->health > ps->stats[STAT_MAX_HEALTH] / 2 && !Q_irand(0, 40))
	{
#endif
		// he is backing off from me
		vec3_t away = { 0 };
		VectorSubtract(enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, away);
		away[2] = 0;
		VectorNormalize(away);
		if (DotProduct(enemy->client->ps.velocity, away) > 100.0f)
		{
			want = qtrue;
		}
	}

	if (!want)
	{
		return qfalse;
	}

	switch (ps->SHR_saberAnimLevel)
	{
	case SS_DUAL:
		NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	case SS_STAFF:
		NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		break;
	default:
#ifdef SP_GAME
		// MD animation styles: Dooku has his own taunt (as the gesture reply in this file)
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1
			&& Jedi_Animationstyletable(NPC).isCountDooku == qtrue)
		{
			NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
#else
		// MD anim styles: Count Dooku style taunts with his own anim (as the gesture reply)
		NPC_SetAnim(NPCS.NPC, SETANIM_TORSO,
			BG_MasterAnimStyleActive() && Jedi_Animationstyletable(NPCS.NPC).isCountDooku == qtrue
			? BOTH_ENGAGETAUNT_DOOKU : BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
		break;
	}
	G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 3000);
	WP_SaberAITauntClear(SHR_NPC);
	TIMER_Set(SHR_NPC, "tacticalTaunt", Q_irand(20000, 30000));
	if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
	{
		Com_Printf(S_COLOR_YELLOW"Debug: %s taunts\n", SHR_NPC->NPC_type);
	}
	return qfalse; // the taunt is torso only: keep moving / keeping distance as usual
	}

static void Jedi_CombatDistance(const int enemy_dist)
{
	playerState_t* ps = &SHR_NPC->client->ps;
	gentity_t* enemy = SHR_NPC->enemy;

	// ------------------------------------------------------------
	// 1. Destroyer logic
	// ------------------------------------------------------------
	if (jedi_cultist_destroyer(SHR_NPC))
	{
		jedi_advance();
		ps->speed = SHR_NPCInfo->stats.runSpeed;
		SHR_ucmd.buttons &= ~BUTTON_WALKING;
		return;
	}

	// ------------------------------------------------------------
	// 2. Back off from spin attacks
	// ------------------------------------------------------------
	if (enemy_dist < 128 &&
		enemy &&
		enemy->client &&
		((enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
			enemy->client->ps.torsoAnim == BOTH_SPINATTACK7))
	{
		if (Q_irand(-3, SHR_NPCInfo->rank) > RANK_CREWMAN)
		{
			Jedi_StartBackOff();
			return;
		}
	}

	// ------------------------------------------------------------
	// 3. MD retreat from kata or saber throw return
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer &&
		enemy_dist < 128 &&
		!in_camera &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		!PM_SaberInMassiveBounce(ps->torsoAnim) &&
		!PM_SaberInBounce(ps->saberMove) && // bug fix 2026-11-10: was ps->torsoAnim (an anim in a saber-move check, never true)
		!PM_SaberInBashedAnim(ps->torsoAnim) &&
		!PM_InKnockDown(&NPC->client->ps) &&
		InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.7f) &&
		(PM_SaberInKata((saberMoveName_t)enemy->client->ps.saberMove) ||
			(ps->weapon == WP_SABER && (ps->saberInFlight || ps->saberEntityState == SES_RETURNING))))
	{
#else
	if (jedi_engine_mode &&
		enemy_dist < 128 &&
		!in_camera &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		!PM_SaberInMassiveBounce(ps->torsoAnim) &&
		!PM_SaberInBounce(ps->saberMove) && // bug fix 2026-11-10: was ps->torsoAnim (an anim in a saber-move check, never true)
		!PM_SaberInBashedAnim(ps->torsoAnim) &&
		!PM_InKnockDown(&NPCS.NPC->client->ps) &&
		InFront(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, ps->viewangles, 0.7f) &&
		(PM_SaberInKata((saberMoveName_t)enemy->client->ps.saberMove) ||
			(ps->weapon == WP_SABER && (ps->saberInFlight || ps->saberEntityState == SES_RETURNING))))
	{
#endif
		// Reset dash count when cooldown expires
		if (TIMER_Done(SHR_NPC, "DashOutTime"))
		{
			SHR_NPC->Dash_NPC_Count = 0;
		}

		// Allow up to 2 dashes
#ifdef SP_GAME
		if (NPC->Dash_NPC_Count < 2 && NPC->client->ps.forcePower >= 50 &&
			(g_SerenityJediEngineMode->integer > 1) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0) &&
			Jedi_DashGapDone(NPC)) // 2026-11-10: spacing between dashes (mode 2, g_saberAITactics)
		{
#else
		if (NPCS.NPC->Dash_NPC_Count < 2 && NPCS.NPC->client->ps.fd.forcePower >= 50 &&
			(jedi_engine_mode > 1) && (g_npc_is_smart.integer != 0) &&
			Jedi_DashGapDone(NPCS.NPC)) // 2026-11-10: spacing between dashes (mode 2, g_saberAITactics)
		{
#endif
			SHR_NPC->client->ps.SHR_forcePower -= 35;
			JediDirectionalDashDodge(SHR_NPC, enemy);
			SHR_NPC->Dash_NPC_Count++;
			Jedi_DashGapSet(SHR_NPC);

			// The first dash starts the 10 - 15 s window; 2 dashes in it
			if (SHR_NPC->Dash_NPC_Count == 1)
			{
				TIMER_Set(SHR_NPC, "DashOutTime", Q_irand(10000, 15000));
			}

			return;
		}
		else
		{
			// No more dashes → retreat
			Jedi_StartBackOff();
			return;
		}
		}

	// ------------------------------------------------------------
	// 3b. Recover (mode 2, g_saberAIRecover): low on block points or health -> back off to a safe distance first
	// ------------------------------------------------------------
	if (Jedi_RecoverBackOff(enemy_dist))
	{
		return;
	}

	// 3c. Taunt now and then (mode 2, g_saberAITactics)
	Jedi_TacticalTaunt(enemy_dist);

	// ------------------------------------------------------------
	// 4. Regenerate block points (Serenity mode 2)
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer == 2 &&
		enemy_dist > 256 &&
		!in_camera &&
		TIMER_Done(NPC, "regenerate") &&
		NPC_IsAlive(NPC, enemy) &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		ps->weaponTime <= 0 &&
		!npc_is_projected(NPC) &&
		!jedi_saber_busy(NPC))
	{
#else
	if (jedi_engine_mode == 2 &&
		enemy_dist > 256 &&
		!in_camera &&
		TIMER_Done(NPCS.NPC, "regenerate") &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy &&
		enemy->client &&
		ps->weapon == WP_SABER &&
		enemy->s.weapon == WP_SABER &&
		ps->weaponTime <= 0 &&
		!npc_is_projected(NPCS.NPC) &&
		!jedi_saber_busy(NPCS.NPC))
	{
#endif
		if (ps->SHR_blockPoints < BLOCKPOINTS_THIRTY)
		{
			AddNPCBlockPointBonus(SHR_NPC);

			if (SHR_NPC->client->NPC_class == CLASS_SITHLORD ||
				SHR_NPC->client->NPC_class == CLASS_DESANN ||
				SHR_NPC->client->NPC_class == CLASS_VADER ||
				SHR_NPC->client->NPC_class == CLASS_LUKE)
			{
				NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_MEDITATE_SABER,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			TIMER_Set(SHR_NPC, "regenerate", Q_irand(15000, 25000));
			ps->powerups[PW_MEDITATE] = level.time + ps->SHR_torsoAnimTimer + 3000;
#ifdef SP_GAME
			ps->eFlags |= EF_MEDITATING;
		}
	}

	// ------------------------------------------------------------
	// 5. Heal logic
	// ------------------------------------------------------------
	if (TIMER_Done(NPC, "heal") &&
		enemy_dist > 256 &&
		!in_camera &&
		!jedi_saber_busy(NPC) &&
		NPC_IsAlive(NPC, enemy) &&
		ps->forcePowerLevel[FP_HEAL] > 0 &&
		NPC->health > 0 &&
		ps->weaponTime <= 0 &&
		ps->forcePower >= 25 &&
		ps->forcePowerDebounce[FP_HEAL] <= level.time &&
		WP_ForcePowerUsable(NPC, FP_HEAL, 0) &&
		NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 &&
		NPC->client->NPC_class != CLASS_OBJECT &&
		NPC->client->NPC_class != CLASS_PROJECTION &&
		Q_irand(0, 2) == 2)
	{
#else
	}
	}

	// ------------------------------------------------------------
	// 5. Heal logic
	// ------------------------------------------------------------
	if (TIMER_Done(NPCS.NPC, "heal") &&
		enemy_dist > 256 &&
		!in_camera &&
		!jedi_saber_busy(NPCS.NPC) &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		ps->fd.forcePowerLevel[FP_HEAL] > 0 &&
		NPCS.NPC->health > 0 &&
		ps->weaponTime <= 0 &&
		ps->fd.forcePower >= 25 &&
		ps->fd.forcePowerDebounce[FP_HEAL] <= level.time &&
		WP_ForcePowerUsable(NPCS.NPC, FP_HEAL) &&
		NPCS.NPC->health <= ps->stats[STAT_MAX_HEALTH] / 3 &&
		NPCS.NPC->client->NPC_class != CLASS_OBJECT &&
		NPCS.NPC->client->NPC_class != CLASS_PROJECTION &&
		Q_irand(0, 2) == 2)
	{
#endif
		ForceHeal(SHR_NPC);
		TIMER_Set(SHR_NPC, "heal", Q_irand(10000, 15000));

		if (!enemy)
		{
			jedi_aggression_erosion(-1);
		}
	}

	// ------------------------------------------------------------
	// 6. Saber users walk at close range
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer &&
		!in_camera &&
		enemy &&
		enemy_dist < 100 &&
		NPC_IsAlive(NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER &&
		InFront(enemy->currentOrigin, NPC->currentOrigin, ps->viewangles, 0.9f))
	{
#else
	if (jedi_engine_mode &&
		!in_camera &&
		enemy &&
		enemy_dist < 100 &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER &&
		InFront(enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, ps->viewangles, 0.9f))
	{
#endif
		if (enemy_dist < 60 ||
			(enemy_dist < 70 && ps->speed == SHR_NPCInfo->stats.walkSpeed))
		{
			ps->speed = SHR_NPCInfo->stats.walkSpeed;
			SHR_ucmd.buttons |= BUTTON_WALKING;
		}
	}

	// ------------------------------------------------------------
	// 7. Saber style switching (Serenity mode 2)
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer == 2 &&
		!in_camera &&
		enemy &&
		enemy_dist < 200 &&
		NPC_IsAlive(NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER)
	{
#else
	if (jedi_engine_mode == 2 &&
		!in_camera &&
		enemy &&
		enemy_dist < 200 &&
		NPC_IsAlive(NPCS.NPC, enemy) &&
		enemy->s.weapon == WP_SABER &&
		ps->weapon == WP_SABER)
	{
#endif
		if (SHR_NPC->saberPowerTime < level.time)
		{
			SHR_NPC->saberPower = (qboolean)(Q_irand(1, 10) <= 5);
			SHR_NPC->saberPowerTime = level.time + Q_irand(3000, 15000);
		}

		if (ps->SHR_saberAnimLevel != SS_STAFF &&
			ps->SHR_saberAnimLevel != SS_DUAL)
		{
			if (enemy->client->ps.SHR_blockPoints > BLOCKPOINTS_MISSILE &&
				ps->SHR_forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_2)
			{
				if (ps->SHR_saberAnimLevel != SS_STRONG &&
					(ps->SHR_saberAnimLevel != SS_DESANN && ps->SHR_saberAnimLevel != SS_BLASTER) && // SS_BLASTER
					SHR_NPC->saberPower)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, Q_irand(SS_STRONG, SS_DESANN));
				}
			}
			else if (enemy->client->ps.SHR_blockPoints > BLOCKPOINTS_FOURTY &&
				ps->SHR_forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_1)
			{
				if (ps->SHR_saberAnimLevel != SS_MEDIUM)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SS_MEDIUM);
				}
			}
			else
			{
				if (ps->SHR_saberAnimLevel != SS_FAST &&
					ps->SHR_saberAnimLevel != SS_TAVION)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, Q_irand(SS_FAST, SS_DESANN));
				}
			}
		}
	}

	// -----------------------------------------
	// Slap/kick
	// -----------------------------------------
	if (NPC_HandleSlapMelee(SHR_NPC, enemy, enemy_dist) == qtrue)
	{
		// Doing a slap/kick
		return;
	}

	// -----------------------------------------
	// Force power movement locks
	// -----------------------------------------

	if ((SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_GRIP)) &&
		SHR_NPC->client->ps.SHR_forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		// When gripping, don't move — but DO NOT exit the function
		return;
	}

	if (!TIMER_Done(SHR_NPC, "gripping"))
	{
		TIMER_Set(SHR_NPC, "gripping", -level.time);
		TIMER_Set(SHR_NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_GRASP)) &&
		SHR_NPC->client->ps.SHR_forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(SHR_NPC, "grasping"))
	{
		TIMER_Set(SHR_NPC, "grasping", -level.time);
		TIMER_Set(SHR_NPC, "attackDelay", Q_irand(0, 1000));
	}

	if ((SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_DRAIN)) &&
		SHR_NPC->client->ps.SHR_forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_1)
	{
		return;
	}

	if (!TIMER_Done(SHR_NPC, "draining"))
	{
		TIMER_Set(SHR_NPC, "draining", -level.time);
		TIMER_Set(SHR_NPC, "attackDelay", Q_irand(0, 1000));
	}

	if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
		SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
		SHR_NPC->client->NPC_class == CLASS_JANGO ||
		SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
	{
		if (!TIMER_Done(SHR_NPC, "flameTime"))
		{
			if (enemy_dist > 50)
			{
				jedi_advance();
			}
			else if (enemy_dist <= 0)
			{
				jedi_retreat();
			}
		}
		else if (enemy_dist < 200)
		{
			jedi_retreat();
		}
		else if (enemy_dist > 1024)
		{
			jedi_advance();
		}
	}
	else if (SHR_NPC->client->ps.legsAnim == BOTH_ALORA_SPIN_THROW)
	{
		// Don't move at all — but DO NOT exit the function
		return;
	}
	else if (SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{
		if (SHR_NPC->client->ps.SHR_torsoAnimTimer <= 200)
		{
			if (kyle_can_do_grab() &&
				NPC_EnemyRangeFromBolt(SHR_NPC->SHR_handRBolt) <= 72.0f)
			{
#ifdef SP_GAME
				if (g_SerenityJediEngineMode->integer == 2)
				{
#else
				if (jedi_engine_mode == 2)
				{
#endif
					npc_grab_player();
				}
				else
				{
					kyle_grab_enemy();
				}
				return;
				}

			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			SHR_NPC->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
			return;
			}

		// Just sit here
		return;
		}
	else if (SHR_NPC->client->ps.saberInFlight &&
		!PM_SaberInBrokenParry(SHR_NPC->client->ps.saberMove) &&
		SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
	{
		if (enemy_dist < SHR_NPC->client->ps.saberEntityDist)
		{
			jedi_retreat();
		}
		else if (enemy_dist > SHR_NPC->client->ps.saberEntityDist &&
			enemy_dist > 100)
		{
			jedi_advance();
		}

		if (SHR_NPC->client->ps.weapon == WP_SABER &&
			SHR_NPC->client->ps.saberEntityState == SES_LEAVING &&
			SHR_NPC->client->ps.SHR_forcePowerLevel[FP_SABERTHROW] > FORCE_LEVEL_1 &&
			!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_SPEED)) &&
			!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_LIGHTNING)) &&
			!(SHR_NPC->client->ps.saberEventFlags & SEF_INWATER))
		{
			SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
		}

		return;
	}
	else if (!TIMER_Done(SHR_NPC, "taunting"))
	{
		if (enemy_dist <= 64)
		{
			SHR_ucmd.buttons |= BUTTON_ATTACK;

			if (!SHR_NPC->client->ps.saberInFlight)
			{
				SHR_ActivateSaber(SHR_NPC);
			}

			TIMER_Set(SHR_NPC, "taunting", -level.time);
		}
		else if (SHR_NPC->client->ps.torsoAnim == BOTH_GESTURE1 &&
			SHR_NPC->client->ps.SHR_torsoAnimTimer < 2000)
		{
			if (!SHR_NPC->client->ps.saberInFlight)
			{
				SHR_ActivateSaber(SHR_NPC);
			}
		}

		return;
	}
	else if (SHR_NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		if (enemy_dist > 0)
		{
			jedi_advance();
		}

		if (enemy_dist > 128)
		{
			SHR_NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		if (SHR_NPC->enemy->painDebounceTime + 2000 < level.time)
		{
			SHR_NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON;
		}

		TIMER_Set(SHR_NPC, "strafeLeft", -1);
		TIMER_Set(SHR_NPC, "strafeRight", -1);

		return;
	}
	else if (SHR_NPC->enemy->client &&
		SHR_NPC->enemy->s.weapon == WP_SABER &&
		SHR_NPC->enemy->client->ps.saberLockTime > level.time &&
		SHR_NPC->client->ps.saberLockTime < level.time)
	{
		if (enemy_dist < 64)
		{
			jedi_retreat();
		}

		return;
	}
	else if (SHR_NPC->enemy->s.weapon == WP_TURRET &&
		!Q_stricmp("PAS", SHR_NPC->enemy->classname) &&
		SHR_NPC->enemy->s.apos.trType == TR_STATIONARY)
	{
		if (enemy_dist > forcePushPullRadius[FORCE_LEVEL_1] - 16)
		{
			jedi_advance();
		}

		int testlevel = (SHR_NPC->client->ps.SHR_forcePowerLevel[FP_PUSH] < FORCE_LEVEL_1)
			? FORCE_LEVEL_1
			: SHR_NPC->client->ps.SHR_forcePowerLevel[FP_PUSH];

		if (enemy_dist < forcePushPullRadius[FP_TableLevel(testlevel)] - 16)
		{
			if (InFront(SHR_NPC->enemy->SHR_currentOrigin,
				SHR_NPC->client->renderInfo.eyePoint,
				SHR_NPC->client->renderInfo.eyeAngles,
				0.6f))
			{
#ifdef SP_GAME
				WP_KnockdownTurret(NPC);

				if (g_SerenityJediEngineMode->integer)
				{
					if (NPC->client->NPC_class == CLASS_GALEN &&
						(NPC->s.weapon == WP_MELEE ||
							NPC->s.weapon == WP_NONE ||
							(NPC->s.weapon == WP_SABER &&
								!NPC->client->ps.SaberActive())) &&
						NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
					{
						ForceRepulse(NPC, qfalse);
					}
					else
					{
						ForceThrow_MD(NPC, qfalse);
					}
				}
				else
				{
					ForceThrow_JKA(NPC, qfalse);
				}
#else
				// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
				ForceThrow(NPCS.NPC, qfalse);
#endif
			}
		}

		return;
	}
	else if (enemy_dist <= 64
		&& (SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE
			|| !Q_stricmp("Yoda", SHR_NPC->NPC_type)
			&& !Q_irand(0, 10)))
	{
		// can't use saber and they're in striking range
		if (!Q_irand(0, 5) &&
			InFront(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin,
				SHR_NPC->client->ps.viewangles, 0.2f))
		{
#ifdef SP_GAME
			if ((NPCInfo->scriptFlags & SCF_DONT_FIRE ||
				NPC->max_health - NPC->health > NPC->max_health * 0.25f)
				&& WP_ForcePowerUsable(NPC, FP_DRAIN, 20)
				&& !Q_irand(0, 2))
			{
#else
			if ((NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE ||
				NPCS.NPC->client->pers.maxHealth - NPCS.NPC->health > NPCS.NPC->client->pers.maxHealth * 0.25f)
				&& WP_ForcePowerUsable(NPCS.NPC, FP_DRAIN)
				&& !Q_irand(0, 2))
			{
#endif
				TIMER_Set(SHR_NPC, "draining", 3000);
				TIMER_Set(SHR_NPC, "attackDelay", 3000);
				jedi_advance();
				return;
			}

			if (jedi_decide_kick())
			{
				if (g_pick_auto_multi_kick(SHR_NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(SHR_NPC, SHR_NPC->enemy) &&
						G_PickAutoKick(SHR_NPC, SHR_NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(SHR_NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}

#ifdef SP_GAME
			if (g_SerenityJediEngineMode->integer)
			{
				if (NPC->client->NPC_class == CLASS_GALEN &&
					(NPC->s.weapon == WP_MELEE ||
						NPC->s.weapon == WP_NONE ||
						(NPC->s.weapon == WP_SABER &&
							!NPC->client->ps.SaberActive())) &&
					NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					ForceRepulse(NPC, qfalse);
				}
				else
				{
					ForceThrow_MD(NPC, qfalse);
				}
			}
			else
			{
				ForceThrow_JKA(NPC, qfalse);
			}
#else
			// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
			ForceThrow(NPCS.NPC, qfalse);
#endif
			}

		jedi_retreat();
		}
	else if (enemy_dist <= 64
		&& SHR_MAXHEALTH(SHR_NPC) - SHR_NPC->health > SHR_MAXHEALTH(SHR_NPC) * 0.25f
		&& (SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_DRAIN))
		&& WP_ForcePowerAvailable(SHR_NPC, FP_DRAIN, 20)
		&& !Q_irand(0, 10)
		&& InFront(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin,
			SHR_NPC->client->ps.viewangles, 0.2f))
	{
		TIMER_Set(SHR_NPC, "draining", 3000);
		TIMER_Set(SHR_NPC, "attackDelay", 3000);
		jedi_advance();
		return;
	}

	else if (enemy_dist <= -16)
	{
		if (!Q_irand(0, 30) && kyle_can_do_grab())
		{
			kyle_try_grab();
		}

#ifdef SP_GAME
		if (NPC->client->ps.weapons[WP_SCEPTER] && !Q_irand(0, 20))
		{
#else
		if (NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER && !Q_irand(0, 20)) // she holds the scepter (2026-12-15, as SP)
		{
#endif
			tavion_start_scepter_slam();
		}

		if (jedi_decide_kick())
		{
			if (g_pick_auto_multi_kick(SHR_NPC, qfalse, qtrue) != LS_NONE
				|| (G_CanKickEntity(SHR_NPC, SHR_NPC->enemy) &&
					G_PickAutoKick(SHR_NPC, SHR_NPC->enemy, qtrue) != LS_NONE))
			{
				TIMER_Set(SHR_NPC, "kickDebounce", Q_irand(8000, 15000));
			}
		}

		jedi_retreat();
		}
	else if (enemy_dist <= 0)
	{
		if (SHR_NPCInfo->stats.aggression < 4)
		{
			if (!Q_irand(0, 30) && kyle_can_do_grab())
			{
				kyle_try_grab();
			}

#ifdef SP_GAME
			if (NPC->client->ps.weapons[WP_SCEPTER] && !Q_irand(0, 20))
			{
#else
			if (NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER && !Q_irand(0, 20)) // she holds the scepter (2026-12-15, as SP)
			{
#endif
				tavion_start_scepter_slam();
			}

			if (jedi_decide_kick())
			{
				if (g_pick_auto_multi_kick(SHR_NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(SHR_NPC, SHR_NPC->enemy) &&
						G_PickAutoKick(SHR_NPC, SHR_NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(SHR_NPC, "kickDebounce", Q_irand(8000, 15000));
				}
			}

			jedi_retreat();
			}
		}
	else if (enemy_dist > 256)
	{
		qboolean used_force = qfalse;

		if (SHR_NPCInfo->stats.aggression < Q_irand(0, 20)
			&& SHR_NPC->health < SHR_MAXHEALTH(SHR_NPC) * 0.75f
			&& !Q_irand(0, 2))
		{
			if (SHR_NPC->enemy &&
				SHR_NPC->enemy->s.number < MAX_CLIENTS &&
				SHR_NPC->client->NPC_class != CLASS_KYLE &&
				(SHR_NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER ||
					SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER) &&
				Q_irand(0, 3 - SHR_SPSKILL))
			{
				// bosses do this less
			}
#ifdef SP_GAME
			else if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD &&
				NPC->weaponModel[0] != -1)
			{
#else
			else if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD &&
				NPCS.NPC->client->weaponGhoul2[0] != NULL)
			{
#endif
				tavion_sith_sword_recharge();
				used_force = qtrue;
			}
			else if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_HEAL)) &&
				!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_HEAL)) &&
				Q_irand(0, 1))
			{
				ForceHeal(SHR_NPC);
				used_force = qtrue;
			}
			else if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_PROTECT)) &&
				!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_PROTECT)) &&
				Q_irand(0, 1))
			{
				ForceProtect(SHR_NPC);
				used_force = qtrue;
			}
			else if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_ABSORB)) &&
				!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_ABSORB)) &&
				Q_irand(0, 1))
			{
				ForceAbsorb(SHR_NPC);
				used_force = qtrue;
			}
			else if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_RAGE)) &&
				!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_RAGE)) &&
				Q_irand(0, 1))
			{
				jedi_rage();
				used_force = qtrue;
			}
			}
		if (enemy_dist > 384)
		{
#ifdef SP_GAME
			if (!Q_irand(0, 10) &&
				NPCInfo->blockedSpeechDebounceTime < level.time &&
				jediSpeechDebounceTime[NPC->client->playerTeam] < level.time)
			{
#else
			if (!Q_irand(0, 10) &&
				NPCS.NPCInfo->blockedSpeechDebounceTime < level.time &&
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time)
			{
#endif
				if (SHR_ClearLOSEnt(SHR_NPC->enemy))
				{
					G_AddVoiceEvent(SHR_NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 3000);
				}

#ifdef SP_GAME
				jediSpeechDebounceTime[NPC->client->playerTeam] =
					NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
#else
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] =
					NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
#endif
			}
			}

		if (SHR_NPCInfo->stats.aggression > 0)
		{
			if (!used_force)
			{
				if (SHR_NPC->enemy && SHR_NPC->enemy->client &&
					((SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV) ||
						SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7))
				{
					// stay put
				}
				else
				{
					jedi_advance();
				}
			}
		}
		}
	else if (enemy_dist > 50)
	{
		//we're out of striking range and we are allowed to attack
		//first, check some tactical force power decisions
#ifdef SP_GAME
		if (NPC->enemy && NPC->enemy->client &&
			(NPC->enemy->client->ps.eFlags & EF_FORCE_GRIPPED ||
				NPC->enemy->client->ps.eFlags & EF_FORCE_GRASPED))
		{
#else
		if (NPCS.NPC->enemy && NPCS.NPC->enemy->client &&
			((NPCS.NPC->enemy->client->ps.fd.forceGripBeingGripped > level.time) ||
				jedi_being_grasped(NPCS.NPC->enemy)))
		{
#endif
			//They're being gripped, rush them!
			if (SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						jedi_advance();
					}
				}
			}
#ifdef SP_GAME
			if (enemy_dist > 128 && (NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
				&& !Q_irand(0, 5)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.eFlags & EF_FORCE_GRASPED)
		{
#else
			if (enemy_dist > 128 && (NPCS.NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
				&& !Q_irand(0, 5)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
				//throw saber
				SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
		}
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && jedi_being_grasped(NPCS.NPC->enemy))
		{
#endif
			//They're being gripped, rush them!
			if (SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				//they're on the ground, so advance
				if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
				{
					//not parrying
					if (enemy_dist > 200 || !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
					{
						//far away or allowed to use saber
						jedi_advance();
					}
				}
			}
#ifdef SP_GAME
			if (enemy_dist > 128 &&
				(NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
				&& !Q_irand(0, 5)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
				&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
#else
			if (enemy_dist > 128 &&
				(NPCS.NPCInfo->rank >= RANK_LT_JG || WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
				&& !Q_irand(0, 5)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
				&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
				&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
			{
#endif
				//throw saber
				SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
			}
			}
#ifdef SP_GAME
		else if (NPC->enemy && NPC->enemy->client && //valid enemy
			NPC->enemy->client->ps.saberInFlight && NPC->enemy->client->ps.saber[0].Active() && //enemy throwing saber
			!NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPC, FP_GRIP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_spskill->integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCInfo->rank //more likely against harder enemies
			&& InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.time && NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
#else
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && //valid enemy
			NPCS.NPC->enemy->client->ps.saberInFlight && (NPCS.NPC->enemy->client->ps.saberHolstered < 2) && //enemy throwing saber
			!NPCS.NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPCS.NPC, FP_GRIP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_npcspskill.integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCS.NPCInfo->rank //more likely against harder enemies
			&& InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time && NPCS.NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
#endif
				G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
#ifdef SP_GAME
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
#else
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
#endif
				if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(SHR_NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(SHR_NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(SHR_NPC, "gripping", 3000);
			TIMER_Set(SHR_NPC, "attackDelay", 3000);
		}
#ifdef SP_GAME
		else if (NPC->enemy && NPC->enemy->client && //valid enemy
			NPC->enemy->client->ps.saberInFlight && NPC->enemy->client->ps.saber[0].Active() && //enemy throwing saber
			!NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPC, FP_GRASP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_spskill->integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCInfo->rank //more likely against harder enemies
			&& InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin, NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.time && NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
#else
		else if (NPCS.NPC->enemy && NPCS.NPC->enemy->client && //valid enemy
			NPCS.NPC->enemy->client->ps.saberInFlight && (NPCS.NPC->enemy->client->ps.saberHolstered < 2) && //enemy throwing saber
			!NPCS.NPC->client->ps.weaponTime && //I'm not busy
			WP_ForcePowerAvailable(NPCS.NPC, FP_GRASP, 0) && //I can use the power
			!Q_irand(0, 10) && //don't do it all the time, averages to 1 check a second
			Q_irand(0, 6) < g_npcspskill.integer && //more likely on harder diff
			Q_irand(RANK_CIVILIAN, RANK_CAPTAIN) < NPCS.NPCInfo->rank //more likely against harder enemies
			&& InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
		{
			//They're throwing their saber, grip them!
			//taunt
			if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time && NPCS.NPCInfo->
				blockedSpeechDebounceTime < level.time)
			{
#endif
				G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
#ifdef SP_GAME
				jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
#else
				jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime = level.time +
					3000;
#endif
				if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
				{
					TIMER_Set(SHR_NPC, "chatter", 16000);
				}
				else
				{
					TIMER_Set(SHR_NPC, "chatter", 13000);
				}
			}

			//grip
			TIMER_Set(SHR_NPC, "grasping", 3000);
			TIMER_Set(SHR_NPC, "attackDelay", 3000);
		}
		else
		{
			if (SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->ps.SHR_forcePowersActive & 1 << FP_GRIP)
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							jedi_advance();
						}
					}
				}
			}
			else if (SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->ps.SHR_forcePowersActive & 1 << FP_GRASP)
			{
				//They're choking someone, probably an ally, run at them and do some sort of attack
				if (SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//they're on the ground, so advance
					if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (enemy_dist > 200 || !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
						{
							//far away or allowed to use saber
							jedi_advance();
						}
					}
				}
			}

			if (SHR_NPC->client->NPC_class == CLASS_KYLE
				&& SHR_NPC->spawnflags & 1
				&& (SHR_NPC->enemy && SHR_NPC->enemy->client && !SHR_NPC->enemy->client->ps.saberInFlight)
				&& TIMER_Done(SHR_NPC, "kyleTakesSaber")
				&& !Q_irand(0, 20))
			{
#ifdef SP_GAME
				if (g_SerenityJediEngineMode->integer)
				{
					if (NPC->client->NPC_class == CLASS_GALEN
						&& (NPC->s.weapon == WP_MELEE || NPC->s.weapon == WP_NONE || NPC->s.weapon == WP_SABER && !
							NPC->client->ps.SaberActive())
						&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
					{
						ForceRepulse(NPC, qtrue);
					}
					else
					{
						ForceThrow_MD(NPC, qtrue);
					}
				}
				else
				{
					ForceThrow_JKA(NPC, qtrue);
				}
			}
			else if (NPC->client->ps.weapons[WP_SCEPTER]
				&& !Q_irand(0, 20))
			{
#else
				// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
				ForceThrow(NPCS.NPC, qtrue);
			}
			else if (NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER // she holds the scepter (2026-12-15, as SP)
				&& !Q_irand(0, 20))
			{
#endif
				tavion_start_scepter_beam();
				return;
			}
			else
			{
				int chance_scale = 0;
				if (SHR_NPC->client->NPC_class == CLASS_KYLE && SHR_NPC->spawnflags & 1)
				{
					chance_scale = 4;
				}
				else if (SHR_NPC->enemy
					&& SHR_NPC->enemy->s.number < MAX_CLIENTS
					&& (SHR_NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
						|| SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER))
				{
					//hmm, bosses do this less against player
					chance_scale = 8 - SHR_SPSKILL * 2;
				}
				else if ((SHR_NPC->client->NPC_class == CLASS_DESANN || SHR_NPC->client->NPC_class == CLASS_VADER)
					|| !Q_stricmp("Yoda", SHR_NPC->NPC_type)
					|| !Q_stricmp("MD_Yoda", SHR_NPC->NPC_type)
					|| !Q_stricmp("md_yoda_ep2", SHR_NPC->NPC_type)
					|| !Q_stricmp("md_yod_mof", SHR_NPC->NPC_type)
					|| !Q_stricmp("md_yoda_gd", SHR_NPC->NPC_type)
					|| !Q_stricmp("md_yoda_ot", SHR_NPC->NPC_type)
					|| !Q_stricmp("md_yoda_hr", SHR_NPC->NPC_type))
				{
					chance_scale = 1;
				}
				else if (SHR_NPCInfo->rank == RANK_ENSIGN)
				{
					chance_scale = 2;
				}
				else if (SHR_NPCInfo->rank >= RANK_LT_JG)
				{
					chance_scale = 5;
				}
				if (chance_scale
					&& (enemy_dist > Q_irand(100, 200)
						|| (SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE)
						|| (!Q_stricmp("Yoda", SHR_NPC->NPC_type) && !Q_irand(0, 3)))
					&& enemy_dist < 500
					&& ((Q_irand(0, chance_scale * 10) < 5)
						|| (SHR_NPC->enemy
							&& SHR_NPC->enemy->client
							&& SHR_NPC->enemy->client->ps.weapon != WP_SABER
							&& !Q_irand(0, chance_scale))))
				{
					//else, randomly try some kind of attack every now and then
					if ((SHR_NPCInfo->rank == RANK_ENSIGN //old reborn crap
						|| SHR_NPCInfo->rank > RANK_LT_JG) //old reborn crap
						&& (!Q_irand(0, 1) || SHR_NPC->s.weapon != WP_SABER))
					{
#ifdef SP_GAME
						if (WP_ForcePowerUsable(NPC, FP_PULL, 0) && !Q_irand(0, 2))
						{
							if (g_SerenityJediEngineMode->integer)
							{
								if (NPC->client->NPC_class == CLASS_GALEN
									&& (NPC->s.weapon == WP_MELEE || NPC->s.weapon == WP_NONE || NPC->s.weapon ==
										WP_SABER && !
										NPC->client->ps.SaberActive())
									&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
								{
									ForceRepulse(NPC, qtrue);
								}
								else
								{
									ForceThrow_MD(NPC, qtrue);
								}
							}
							else
							{
								ForceThrow_JKA(NPC, qtrue);
							}
#else
						if (WP_ForcePowerUsable(NPCS.NPC, FP_PULL) && !Q_irand(0, 2))
						{
							// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
							ForceThrow(NPCS.NPC, qtrue);
#endif
							//maybe strafe too?
							TIMER_Set(SHR_NPC, "duck", enemy_dist * 3);
							if (Q_irand(0, 1))
							{
								SHR_ucmd.buttons |= BUTTON_ATTACK;
							}
						} /////////  lightning ////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_LIGHTNING, 0)
							&& (NPCInfo->scriptFlags & SCF_DONT_FIRE && char_is_force_user_attacker(NPC) || Q_irand(0, 1)))
						{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_LIGHTNING)
							&& (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE && char_is_force_user_attacker(NPCS.NPC) || Q_irand(0, 1)))
						{
#endif
							ForceLightning(SHR_NPC);
							if (SHR_NPC->client->ps.SHR_forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
							{
								SHR_NPC->client->ps.weaponTime = Q_irand(1000, 3000 + SHR_SPSKILL * 500);
								TIMER_Set(SHR_NPC, "holdLightning", SHR_NPC->client->ps.weaponTime);
							}
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						} ///////////// drain /////////////////////////
#ifdef SP_GAME
						else if (NPC->health < NPC->max_health * 0.75f
							&& Q_irand(FORCE_LEVEL_0, NPC->client->ps.forcePowerLevel[FP_DRAIN]) > FORCE_LEVEL_1
							&& WP_ForcePowerUsable(NPC, FP_DRAIN, 0)
							&& (NPCInfo->scriptFlags & SCF_DONT_FIRE && Q_stricmp("cultist_drain", NPC->NPC_type) ||
								Q_irand(0, 1)))
						{
							ForceDrain2(NPC);
#else
						else if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f
							&& Q_irand(FORCE_LEVEL_0, NPCS.NPC->client->ps.fd.forcePowerLevel[FP_DRAIN]) > FORCE_LEVEL_1
							&& WP_ForcePowerUsable(NPCS.NPC, FP_DRAIN)
							&& (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE && Q_stricmp("cultist_drain", NPCS.NPC->NPC_type) ||
								Q_irand(0, 1)))
						{
							ForceDrain(NPCS.NPC);
#endif
							SHR_NPC->client->ps.weaponTime = Q_irand(1000, 3000 + SHR_SPSKILL * 500);
							TIMER_Set(SHR_NPC, "draining", SHR_NPC->client->ps.weaponTime);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}
						////////////////////  New ForcePowers  ///////////////////////////

						////////////////////  FP_FEAR  //////////////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_FEAR, 0) && Q_irand(0, 2)
							&& NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime < level.time)
						{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_FEAR) && Q_irand(0, 2)
							&& NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
#endif
							ForceFear(SHR_NPC);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}

						/////////////////////  FP_LIGHTNING_STRIKE ////////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_LIGHTNING_STRIKE, 0)
							&& Q_irand(0, 1) && NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime <
							level.time)
						{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_LIGHTNING_STRIKE)
							&& Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime <
							level.time)
						{
#endif
							ForceLightningStrike(SHR_NPC);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_DESTRUCTION  ////////////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_DESTRUCTION, 0)
							&& Q_irand(0, 1) && NPC->enemy && NPC->enemy->client && NPC->enemy->client->ps.stasisTime <
							level.time)
						{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_DESTRUCTION)
							&& Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->client && NPCS.NPC->enemy->client->frozenTime <
							level.time)
						{
#endif
							ForceDestruction(SHR_NPC);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}

#ifdef SP_GAME
						//////////////////////  FP_DARK_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_DARK_STASIS, 0) && !Q_irand(0, 2) && NPC->enemy
							&& NPC->enemy->client && NPC->enemy->client->ps.stasisTime < level.time
							&& DistanceSquared(NPC->enemy->currentOrigin, NPC->currentOrigin) < 512.0f * 512.0f)
						{
							ForceDarkStasis(NPC);
							TIMER_Set(NPC, "attackDelay", NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPC, FP_STASIS, 0) && Q_irand(0, 1) && NPC->enemy && NPC->enemy->
							client && NPC->enemy->client->ps.stasisTime < level.time)
						{
#else
						//////////////////////  FP_STASIS  ////////////////////////////////////
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_STASIS) && Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->
							client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
#endif
							ForceStasis(SHR_NPC);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_STASIS  ////////////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_STASIS, 0) && Q_irand(0, 1) && NPC->enemy && NPC->enemy->
							client && NPC->enemy->client->ps.stasisJediTime < level.time)
						{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_STASIS) && Q_irand(0, 1) && NPCS.NPC->enemy && NPCS.NPC->enemy->
							client && NPCS.NPC->enemy->client->frozenTime < level.time)
						{
#endif
							ForceStasis(SHR_NPC);
							TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
						}

						//////////////////////  FP_GRASP  ////////////////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_GRASP, 0)
							&& NPC->enemy && InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin,
								NPC->client->ps.viewangles, 20, 30)
							&& NPCInfo->stats.aggression > Q_irand(5, 15)
							&& NPC->health < NPC->max_health * 0.75f
							&& !Q_irand(0, 2))
						{
							//taunt
							if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.
								time && NPCInfo->blockedSpeechDebounceTime < level.time)
							{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_GRASP)
							&& NPCS.NPC->enemy && InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30)
							&& NPCS.NPCInfo->stats.aggression > Q_irand(5, 15)
							&& NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.75f
							&& !Q_irand(0, 2))
						{
							//taunt
							if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.
								time && NPCS.NPCInfo->blockedSpeechDebounceTime < level.time)
							{
#endif
								G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
#ifdef SP_GAME
								jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
#else
								jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
#endif
								if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(SHR_NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(SHR_NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(SHR_NPC, "grasping", 3000);
							TIMER_Set(SHR_NPC, "attackDelay", 3000);
						}
						////////////////////  New ForcePowers end ///////////////////////////

						//////////////// FP_GRIP /////////////////////////
#ifdef SP_GAME
						else if (WP_ForcePowerUsable(NPC, FP_GRIP, 0)
							&& NPC->enemy && InFOV(NPC->enemy->currentOrigin, NPC->currentOrigin,
								NPC->client->ps.viewangles, 20, 30))
						{
							//taunt
							if (TIMER_Done(NPC, "chatter") && jediSpeechDebounceTime[NPC->client->playerTeam] < level.
								time && NPCInfo->blockedSpeechDebounceTime < level.time)
							{
#else
						else if (WP_ForcePowerUsable(NPCS.NPC, FP_GRIP)
							&& NPCS.NPC->enemy && InFOV3(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, NPCS.NPC->client->ps.viewangles, 20, 30))
						{
							//taunt
							if (TIMER_Done(NPCS.NPC, "chatter") && jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.
								time && NPCS.NPCInfo->blockedSpeechDebounceTime < level.time)
							{
#endif
								G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 13000);
#ifdef SP_GAME
								jediSpeechDebounceTime[NPC->client->playerTeam] = NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
#else
								jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = NPCS.NPCInfo->blockedSpeechDebounceTime =
									level.time + 3000;
#endif
								if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
								{
									TIMER_Set(SHR_NPC, "chatter", 16000);
								}
								else
								{
									TIMER_Set(SHR_NPC, "chatter", 13000);
								}
							}

							//grip
							TIMER_Set(SHR_NPC, "gripping", 3000);
							TIMER_Set(SHR_NPC, "attackDelay", 3000);
						}
						else
						{
#ifdef SP_GAME
							if (!npc_should_not_throw_saber(NPC) &&
								NPC->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY &&
								enemy_dist > 128 && WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0)
								&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
								&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
								&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
							{
#else
							if (!npc_should_not_throw_saber(NPCS.NPC) &&
								NPCS.NPC->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY &&
								enemy_dist > 128 && WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW)
								&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
								&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
								&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
							{
#endif
								//throw saber
								SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
							}
							}
						}
					else
					{
#ifdef SP_GAME
						if (!npc_should_not_throw_saber(NPC) &&
							NPC->client->ps.forcePower > BLOCKPOINTS_KNOCKAWAY &&
							enemy_dist > 128 && (NPCInfo->rank >= RANK_LT_JG
								|| WP_ForcePowerUsable(NPC, FP_SABERTHROW, 0))
							&& !(NPC->client->ps.forcePowersActive & 1 << FP_SPEED)
							&& !(NPC->client->ps.forcePowersActive & 1 << FP_LIGHTNING)
							&& !(NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
						{
#else
						if (!npc_should_not_throw_saber(NPCS.NPC) &&
							NPCS.NPC->client->ps.fd.forcePower > BLOCKPOINTS_KNOCKAWAY &&
							enemy_dist > 128 && (NPCS.NPCInfo->rank >= RANK_LT_JG
								|| WP_ForcePowerUsable(NPCS.NPC, FP_SABERTHROW))
							&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_SPEED)
							&& !(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING)
							&& !(NPCS.NPC->client->ps.saberEventFlags & SEF_INWATER)) //saber not in water
						{
#endif
							//throw saber
							SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
						}
						}
					}
				//see if we should advance now
				else if (SHR_NPCInfo->stats.aggression > 5)
				{
					//approach enemy
					if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
					{
						//not parrying
						if (!SHR_NPC->enemy || !SHR_NPC->enemy->client || SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
						{
							//they're on the ground, so advance
							if (enemy_dist > 200 || !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
							{
								//far away or allowed to use saber
								jedi_advance();
							}
						}
					}
				}
				else
				{
					//maintain this distance?
					//walk?
				}
							}
						}
							}
	else
	{
		if (!Q_irand(0, 30) && kyle_can_do_grab())
		{
			kyle_try_grab();
			return;
		}

		if (SHR_NPCInfo->stats.aggression < 4)
		{
			if (jedi_decide_kick())
			{
				if (g_pick_auto_multi_kick(SHR_NPC, qfalse, qtrue) != LS_NONE
					|| (G_CanKickEntity(SHR_NPC, SHR_NPC->enemy) &&
						G_PickAutoKick(SHR_NPC, SHR_NPC->enemy, qtrue) != LS_NONE))
				{
					TIMER_Set(SHR_NPC, "kickDebounce", Q_irand(8000, 15000));
					return;
				}
			}

			jedi_retreat();
		}
		else if (SHR_NPCInfo->stats.aggression > 5)
		{
			if (enemy_dist > 0 && !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
			{
				if (TIMER_Done(SHR_NPC, "parryTime") || SHR_NPCInfo->rank > RANK_LT)
				{
					if (!SHR_NPC->enemy->client ||
						SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
					{
						jedi_advance();
					}
				}
			}
		}
	}

	// really mad → rage
	if (enemy_dist > 1024 &&
		SHR_NPCInfo->stats.aggression > Q_irand(5, 15) &&
		SHR_NPC->health < SHR_MAXHEALTH(SHR_NPC) * 0.75f &&
		!Q_irand(0, 2))
	{
		if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_RAGE)) &&
			!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_RAGE)))
		{
			jedi_rage();
		}
	}
						}

static qboolean Jedi_Strafe(const int strafe_time_min, const int strafe_time_max, const int next_strafe_time_min,
	const int next_strafe_time_max, const qboolean walking)
{
	if (jedi_cultist_destroyer(SHR_NPC))
	{
		//never strafe
		return qfalse;
	}
	if (SHR_NPC->client->ps.saberEventFlags & SEF_LOCK_WON && SHR_NPC->enemy && SHR_NPC->enemy->painDebounceTime > level.time)
	{
		//don't strafe if pressing the advantage of winning a saberLock
		return qfalse;
	}
	if (TIMER_Done(SHR_NPC, "strafeLeft") && TIMER_Done(SHR_NPC, "strafeRight"))
	{
		qboolean strafed = qfalse;

		const int strafe_time = Q_irand(strafe_time_min, strafe_time_max);

		if (Q_irand(0, 1))
		{
			if (NPC_MoveDirClear(SHR_ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(SHR_NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(SHR_ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(SHR_NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
		}
		else
		{
			if (NPC_MoveDirClear(SHR_ucmd.forwardmove, 127, qfalse))
			{
				TIMER_Set(SHR_NPC, "strafeRight", strafe_time);
				strafed = qtrue;
			}
			else if (NPC_MoveDirClear(SHR_ucmd.forwardmove, -127, qfalse))
			{
				TIMER_Set(SHR_NPC, "strafeLeft", strafe_time);
				strafed = qtrue;
			}
		}

		if (strafed)
		{
			TIMER_Set(SHR_NPC, "noStrafe", strafe_time + Q_irand(next_strafe_time_min, next_strafe_time_max));
			if (walking)
			{
				//should be a slow strafe
				TIMER_Set(SHR_NPC, "walking", strafe_time);
			}
			return qtrue;
		}
	}
	return qfalse;
}

#ifdef SP_GAME
extern qboolean PM_EvasionAnim(int anim);
extern qboolean PM_EvasionHoldAnim(int anim);

qboolean jedi_disruptor_dodge_evasion(gentity_t * self, gentity_t * shooter, trace_t * tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (g_SerenityJediEngineMode->integer <= 1)
	{
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->client->ps.forcePower < FATIGUE_DODGEINGBOT)
	{
		//must have enough force power
		return qfalse;
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_SBD_BLASTER
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_ATST_MAIN
		|| self->client->ps.weapon == WP_ATST_SIDE)
	{
		return qfalse;
	}

	if (BG_InGrappleMove(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (PM_KickMove(self->client->ps.saberMove))
	{
		return qfalse;
	}

	if (PM_InKnockDown(&self->client->ps))
	{
		return qfalse;
	}

	if (!WalkCheck(self))
	{
		return qfalse;
	}

	if (self->client->NPC_class != CLASS_BOBAFETT &&
		self->client->NPC_class != CLASS_MANDALORIAN &&
		self->client->NPC_class != CLASS_JANGO &&
		self->client->NPC_class != CLASS_JANGODUAL)
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue;
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_WAIST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.SHR_forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_BACK:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.SHR_forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_BL, BOTH_DODGE_BR);
#else
/*
===============================
jedi_disruptor_dodge_evasion

Determines whether the NPC should perform a dodge animation
based on the hit location and attacker.

Behaviour preserved:
- Uses ghoul2 surface hit if available.
- Falls back to mathematical hit-location detection.
- Mandalorians use jetpack evasions.
- Others use dodge animations based on hit_loc.
===============================
*/
qboolean jedi_disruptor_dodge_evasion(gentity_t * self, gentity_t * shooter, vec3_t dmg_origin, int hit_loc)
{
	int dodge_anim = -1;
	qboolean isMando = qfalse;

	/* -------------------------
	   Validate entity
	   ------------------------- */
	if (self == NULL || self->client == NULL)
	{
		return qfalse;
	}

	/* -------------------------
	   Determine hit location
	   ------------------------- */
	if (hit_loc == -1)
	{
		if (d_saberGhoul2Collision.integer != 0 &&
			self->client->g2LastSurfaceModel == G2MODEL_PLAYER &&
			self->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };
			hit_surface[0] = '\0';

			trap->G2API_GetSurfaceName(self->ghoul2,
				self->client->g2LastSurfaceHit,
				0,
				hit_surface);

			if (hit_surface[0] != '\0')
			{
				G_GetHitLocFromSurfName(self,
					hit_surface,
					&hit_loc,
					dmg_origin,
					vec3_origin,
					vec3_origin,
					MOD_SABER);
			}
		}

		/* Fallback */
		if (hit_loc == -1)
		{
			hit_loc = G_GetHitLocation(self, dmg_origin);
		}
	}

	/* -------------------------
	   Mandalorian class check
	   ------------------------- */
	if (self->client->pers.botclass == BCLASS_MANDOLORIAN ||
		self->client->pers.botclass == BCLASS_BOBAFETT ||
		self->client->pers.botclass == BCLASS_MANDOLORIAN1 ||
		self->client->pers.botclass == BCLASS_MANDOLORIAN2)
	{
		isMando = qtrue;
	}

	/* -------------------------
	   Dodge logic by hit_loc
	   ------------------------- */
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
		if (isMando == qtrue)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE | EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.SHR_forceJumpCharge = 280;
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
	case HL_BACK_LT:
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;

	case HL_BACK:
	case HL_CHEST:
	case HL_WAIST:
		if (isMando == qtrue)
		{
			self->client->jetPackOn = qtrue;
			self->client->ps.eFlags |= EF_JETPACK_ACTIVE | EF_JETPACK_FLAMING;
			self->client->ps.eFlags |= EF3_JETPACK_HOVER;
			Boba_FlyStart(self);
			self->client->ps.SHR_forceJumpCharge = 280;
			self->client->jetPackTime =
				((self->client->jetPackTime + level.time) / 2) + 10000;
		}
		else
		{
			if (hit_loc == HL_WAIST)
			{
				dodge_anim = Q_irand(BOTH_DODGE_L, BOTH_DODGE_R);
			}
			else if (hit_loc == HL_CHEST)
			{
				dodge_anim = BOTH_DODGE_B;
			}
			else
			{
				dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
			}
#endif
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
#ifdef SP_GAME
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (PM_EvasionAnim(self->client->ps.torsoAnim) && !PM_EvasionHoldAnim(self->client->ps.torsoAnim))
		{
			//already in a dodge
			//use the hold pose, don't start it all over again
			dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
			extra_hold_time = 200;
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		G_Sound(self, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		if (extra_hold_time && self->client->ps.torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.torsoAnimTimer += extra_hold_time;
		}
		self->client->ps.legsAnimTimer = self->client->ps.torsoAnimTimer;

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			if (self->s.number)
			{
				jedi_aggression(self, 10);
			}
		}

		return qtrue;
	}
	return qfalse;
}

qboolean jedi_npc_disruptor_dodge_evasion(gentity_t * self, gentity_t * shooter, trace_t * tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
#else
		dodge_anim = BOTH_CROUCHDODGE;
		break;

	default:
		return qfalse;
	}

	/* -------------------------
	   Apply dodge animation
	   ------------------------- */
	if (dodge_anim != -1)
	{
		self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
		self->client->ps.forceDodgeAnim = dodge_anim;
		self->client->ps.forceHandExtendTime = level.time + 300;
		self->client->ps.weaponTime = 300;
		self->client->ps.saberMove = LS_NONE;

		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		return qtrue;
	}

	return qfalse;
}

extern qboolean PM_EvasionAnim(const int anim);
extern qboolean PM_EvasionHoldAnim(const int anim);

/*
-------------------------
jedi_npc_disruptor_dodge_evasion

SP's NPC version of the disruptor / concussion shot dodge (DH 2026-11-03, NPC parity batch E): an NPC on the ground
dodges by where the shot would hit (hop for the legs, a dodge to the side / back / front elsewhere); those who can't
flip (SP's list) jump up instead for a hit in the body; it then gets mad at the shooter. g_weapon.c calls this
for NPCs once it has decided the shot is dodged (and drained the force power, as SP's FATIGUE_DODGEING); qfalse: no
NPC dodge, the caller falls back to the player dodge.
-------------------------
*/
qboolean jedi_npc_disruptor_dodge_evasion(gentity_t * self, gentity_t * shooter, vec3_t dmg_origin, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || !self->NPC || self->health <= 0)
	{
#endif
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

#ifdef SP_GAME
	if (self->client->ps.forcePower < FATIGUE_DODGE)
	{
		//must have enough force power
		return qfalse;
	}

	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_SBD_BLASTER
		|| self->client->ps.weapon == WP_EMPLACED_GUN
		|| self->client->ps.weapon == WP_ATST_MAIN
		|| self->client->ps.weapon == WP_ATST_SIDE)
	{
		return qfalse;
	}

	if (self->client->NPC_class != CLASS_BOBAFETT &&
		self->client->NPC_class != CLASS_MANDALORIAN &&
		self->client->NPC_class != CLASS_JANGO &&
		self->client->NPC_class != CLASS_JANGODUAL)
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue;
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}
#else
	if (self->client->ps.weapon == WP_TURRET
		|| self->client->ps.weapon == WP_EMPLACED_GUN) // (MP has no AT-ST weapons)
	{
		return qfalse;
	}

	if (hit_loc == -1 || hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, dmg_origin);
	}

	const qboolean cantFlip = (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL || self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER || self->client->NPC_class == CLASS_ROCKETTROOPER)
		? qtrue
		: qfalse;
#endif

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
		dodge_anim = Q_irand(BOTH_HOP_L, BOTH_HOP_R);
		break;
	case HL_WAIST:
#ifdef SP_GAME
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
#else
	case HL_BACK:
		if (cantFlip)
		{
#endif
			self->client->ps.SHR_forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
		dodge_anim = BOTH_DODGE_BL;
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
		dodge_anim = BOTH_DODGE_BR;
		break;
#ifdef SP_GAME
	case HL_BACK:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		}
		break;
	case HL_CHEST:
		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->client->
			NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
#else
	case HL_CHEST:
		if (cantFlip)
		{
#endif
			self->client->ps.SHR_forceJumpCharge = 280;
		}
		else
		{
			dodge_anim = Q_irand(BOTH_DODGE_BL, BOTH_DODGE_BR);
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
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_FR);
		break;
	default:;
		}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (PM_EvasionAnim(self->client->ps.torsoAnim) && !PM_EvasionHoldAnim(self->client->ps.torsoAnim))
		{
			//already in a dodge
			//use the hold pose, don't start it all over again
			dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
			extra_hold_time = 200;
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		SHR_Sound(self, G_SoundIndex("sound/weapons/melee/swing4.wav"));

		if (extra_hold_time && self->client->ps.SHR_torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.SHR_torsoAnimTimer += extra_hold_time;
		}
		self->client->ps.SHR_legsAnimTimer = self->client->ps.SHR_torsoAnimTimer;

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
#ifdef SP_GAME
			if (self->s.number)
			{
				jedi_aggression(self, 10);
			}
		}

		return qtrue;
	}
	return qfalse;
		}

qboolean jedi_dodge_evasion(gentity_t * self, gentity_t * shooter, trace_t * tr, int hit_loc)
{
	int dodge_anim = -1;

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->client->NPC_class == CLASS_OBJECT)
	{
#else
			jedi_aggression(self, 10);
	}
		return qtrue;
}
	// (a jump up: SP counts that as dodged too only by the anim; here the caller's player dodge does the rest)
	return qfalse;
	}

qboolean jedi_dodge_evasion(gentity_t * self, const gentity_t * shooter, trace_t * tr, const int hit_loc)
{
	int dodge_anim = -1;

	if (in_camera)
	{
		return qfalse;
	}

	if (!self || !self->client || self->health <= 0)
	{
		return qfalse;
	}

	if (self->NPC
		&& (self->client->NPC_class == CLASS_STORMTROOPER ||
			self->client->NPC_class == CLASS_STORMCOMMANDO ||
			self->client->NPC_class == CLASS_SWAMPTROOPER ||
			self->client->NPC_class == CLASS_CLONETROOPER ||
			self->client->NPC_class == CLASS_IMPWORKER ||
			self->client->NPC_class == CLASS_IMPERIAL ||
			self->client->NPC_class == CLASS_SABER_DROID ||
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

	if (self->client->ps.weapon == WP_BRYAR_OLD)
	{
		return qfalse; //dont do
	}

	if (!g_forceDodge.integer)
	{
		return qfalse;
	}

	if (g_forceDodge.integer != 2)
	{
		if (!(self->client->ps.fd.forcePowersActive & 1 << FP_SEE))
		{
			return qfalse;
		}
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

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
#endif
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse; //dont do
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

#ifdef SP_GAME
	if (self->client->ps.pm_time && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (self->enemy == shooter)
	{
		//FIXME: make it so that we are better able to dodge shots from my current enemy
	}
	if (self->s.number)
	{
		//if an NPC, check game skill setting
	}
	else
	{
		//the player
		if (!(self->client->ps.forcePowersActive & 1 << FP_SPEED))
		{
			//not already in speed
			if (!WP_ForcePowerUsable(self, FP_SPEED, 0))
			{
				//make sure we have it and have enough force power
				return qfalse;
			}
		}
		//check force speed power level to determine if I should be able to dodge it
		if (Q_irand(1, 10) > self->client->ps.forcePowerLevel[FP_SPEED])
		{
			//more likely to fail on lower force speed level
			return qfalse;
		}
	}

	if (hit_loc == HL_NONE)
	{
		if (tr)
		{
			for (auto& z : tr->G2CollisionMap)
			{
				if (z.mEntityNum == -1)
				{
					//actually, completely break out of this for loop since nothing after this in the aray should ever be valid either
					continue; //break;//
				}

				CCollisionRecord& coll = z;
				G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
					gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
						coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
					nullptr, nullptr, MOD_UNKNOWN);
				//only want the first
				break;
			}
		}
	}

	switch (hit_loc)
	{
	case HL_NONE:
		return qfalse;

	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_LEG_RT:
	case HL_LEG_LT:
	case HL_WAIST:
	{
		if (!self->s.number)
		{
			//don't force the player to jump
			return qfalse;
		}
		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
		}
		if (self->NPC
			&& (self->NPC->scriptFlags & SCF_NO_ACROBATICS || PM_InKnockDown(&self->client->ps)))
		{
			return qfalse;
		}
		if (self->client
			&& (self->client->ps.forceRageRecoveryTime > level.time || self->client->ps.forcePowersActive & 1 <<
				FP_RAGE))
		{
			//no fancy dodges when raging or recovering
			return qfalse;
		}
		if ((self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN || self->
			client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL) && !Q_irand(0, 1))
		{
			return qfalse; // half the time he dodges
		}

		if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN
			|| self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.forceJumpCharge = 280; //FIXME: calc this intelligently?
		}
		else
		{
			WP_ForcePowerStop(self, FP_GRIP);
			WP_ForcePowerStop(self, FP_GRASP);
		}
		return qtrue;
	}
#else
	if (self->client->ps.forceHandExtend == HANDEXTEND_CHOKE || self->client->ps.fd.forceGripCripple
		|| BG_InGrappleMove(self->client->ps.torsoAnim) > 1)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (BG_IsAlreadyinTauntAnim(self->client->ps.torsoAnim))
	{
		return qfalse;
	}

	if (self->client->ps.weapon == WP_SABER)
	{
		return qfalse; //dont do THIS IS FOR GUNNERS ONLY NOW LIKE SP
	}

	if (PM_InKnockDown(&self->client->ps) ||
		(BG_InRoll(&self->client->ps, self->client->ps.legsAnim) ||
			BG_InKnockDown(self->client->ps.legsAnim)))
	{
		//can't Dodge while knocked down or getting up from knockdown.
		return qfalse;
	}

	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//can't dodge in mid-air
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_BOBAFETT &&
			self->client->pers.botclass != BCLASS_JANGO_NOJP) &&
		self->client->ps.fd.forcePower < FATIGUE_DODGEINGBOT)
	{
		//must have enough force power
		return qfalse;
	}
	if (self->client->ps.fd.forcePower < FATIGUE_DODGE)
	{
		//Not enough dodge
		return qfalse;
	}

	if (self->r.svFlags & SVF_BOT
		&& (self->client->pers.botclass != BCLASS_MANDOLORIAN &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN1 &&
			self->client->pers.botclass != BCLASS_MANDOLORIAN2 &&
			self->client->pers.botclass != BCLASS_JANGO_NOJP &&
			self->client->pers.botclass != BCLASS_BOBAFETT))
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEINGBOT);
	}
	else
	{
		PM_AddFatigue(&self->client->ps, FATIGUE_DODGEING);
	}

	if (self->client->ps.weaponTime > 0 || self->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//in some effect that stops me from moving on my own
		return qfalse;
	}

	if (g_forceDodge.integer == 2)
	{
		if (Q_irand(1, 7) > self->client->ps.fd.forcePowerLevel[FP_SPEED])
		{
			//more likely to fail on lower force speed level
			return qfalse;
		}
		if (!WP_ForcePowerUsable(self, FP_SPEED))
		{
			//make sure we have it and have enough force power
			return qfalse;
		}
		if (self->client->ps.fd.forcePowersActive)
		{
			//for now just don't let us dodge if we're using a force power at all
			return qfalse;
		}
	}
	else
	{
		//We now dodge all the time, but only on level 3
		if (self->client->ps.fd.forcePowerLevel[FP_SEE] < FORCE_LEVEL_3)
		{
			//more likely to fail on lower force sight level
			return qfalse;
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
#endif
	case HL_BACK_RT:
		dodge_anim = BOTH_DODGE_FL;
		break;
	case HL_CHEST_RT:
#ifdef SP_GAME
		dodge_anim = BOTH_DODGE_BL;
#else
		dodge_anim = BOTH_DODGE_FR;
#endif
		break;
	case HL_BACK_LT:
		dodge_anim = BOTH_DODGE_FR;
		break;
	case HL_CHEST_LT:
#ifdef SP_GAME
		dodge_anim = BOTH_DODGE_BR;
		break;
	case HL_BACK:
	case HL_CHEST:
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_R);
#else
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
#endif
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
#ifdef SP_GAME
		dodge_anim = Q_irand(BOTH_DODGE_FL, BOTH_DODGE_BR);
		break;
	default:;
	}

	if (dodge_anim != -1)
	{
		int extra_hold_time = 0;

		if (self->s.number < MAX_CLIENTS)
		{
			//player
			if (self->client->ps.forcePowersActive & 1 << FP_SPEED)
			{
				//in speed
				if (PM_DodgeAnim(self->client->ps.torsoAnim)
					&& !PM_DodgeHoldAnim(self->client->ps.torsoAnim))
				{
					//already in a dodge
					//use the hold pose, don't start it all over again
					dodge_anim = BOTH_DODGE_HOLD_FL + (dodge_anim - BOTH_DODGE_FL);
					extra_hold_time = 200;
				}
			}
		}

		//set the dodge anim we chose
		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //type
		if (extra_hold_time && self->client->ps.torsoAnimTimer < extra_hold_time)
		{
			self->client->ps.torsoAnimTimer += extra_hold_time;
		}
		{
			self->client->ps.legsAnimTimer = self->client->ps.torsoAnimTimer;
		}

		if (self->s.number)
		{
			//NPC
			//maybe force them to stop moving in this case?
			self->client->ps.pm_time = self->client->ps.torsoAnimTimer + Q_irand(100, 1000);
			self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
			//do force speed effect
			self->client->ps.forcePowersActive |= 1 << FP_SPEED;
			self->client->ps.forcePowerDuration[FP_SPEED] = level.time + self->client->ps.torsoAnimTimer;
			//sound
			G_Sound(self, G_SoundIndex("sound/weapons/force/speed.wav"));
		}
		else
		{
			//player
			ForceSpeed(self, 500);
		}

		WP_ForcePowerStop(self, FP_GRIP);
		WP_ForcePowerStop(self, FP_GRASP);

		if (!self->enemy && G_ValidEnemy(self, shooter))
		{
			G_SetEnemy(self, shooter);
			if (self->s.number)
			{
				jedi_aggression(self, 10);
			}
		}
		return qtrue;
	}
	return qfalse;
	}
#else
		dodge_anim = BOTH_CROUCHDODGE;
		break;
	default:
		return qfalse;
}

	if (dodge_anim != -1)
	{
		//Our own happy way of forcing an anim:
		self->client->ps.forceHandExtend = HANDEXTEND_DODGE;
		self->client->ps.forceDodgeAnim = dodge_anim;
		self->client->ps.forceHandExtendTime = level.time + 300;
		self->client->ps.weaponTime = 300;
		self->client->ps.saberMove = LS_NONE;
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/weapons/melee/swing4.wav"));
		return qtrue;
	}
	return qfalse;
}

// (2026-12-23) is there still floor under his way that far on? A wall run ends about a second later in the air, some 200
// units on; less when a wall stops him. dir is level
static qboolean Jedi_FloorAhead(const gentity_t * self, const vec3_t dir)
{
	const vec3_t mins = { -8, -8, 0 }, maxs = { 8, 8, 8 };
	vec3_t start = { 0 }, end = { 0 };
	trace_t trace = { 0 };

	for (float dist = 64.0f; dist <= 256.0f; dist += 64.0f)
	{
		VectorMA(self->r.currentOrigin, dist, dir, start);
		trap->Trace(&trace, self->r.currentOrigin, mins, maxs, start, self->s.number, MASK_SOLID | CONTENTS_MONSTERCLIP,
			qfalse, 0, 0);
		const qboolean wall = trace.fraction < 1.0f ? qtrue : qfalse;

		VectorCopy(trace.endpos, start);
		VectorCopy(start, end);
		end[2] += self->r.mins[2] - 128.0f; // (as deep as he may fall)
		trap->Trace(&trace, start, mins, maxs, end, self->s.number, MASK_SOLID | CONTENTS_MONSTERCLIP, qfalse, 0, 0);
		if (trace.fraction >= 1.0f && !trace.startsolid)
		{
			return qfalse;
		}
		if (wall)
		{
			break;
		}
	}
	return qtrue;
}
#endif

static evasionType_t jedi_check_flip_evasions(gentity_t * self, const float rightdot)
{
	if (!self)
	{
		return EVASION_NONE;
	}

	// No acrobatics flag
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_ACROBATICS))
	{
		return EVASION_NONE;
	}

	if (self->client)
	{
		// Bounty hunters / mandos can't flip
		if (self->client->NPC_class == CLASS_BOBAFETT ||
			self->client->NPC_class == CLASS_MANDALORIAN ||
			self->client->NPC_class == CLASS_JANGO ||
			self->client->NPC_class == CLASS_JANGODUAL)
		{
			return EVASION_NONE;
		}

		// No fancy dodges when raging
		if (self->client->ps.SHR_forceRageRecoveryTime > level.time ||
			(self->client->ps.SHR_forcePowersActive & (1 << FP_RAGE)))
		{
			return EVASION_NONE;
		}
	}

	// Wall-run flip off the wall if already wall-running
	if (self->client &&
		(self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT ||
			self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT))
	{
		vec3_t right = { 0 };
		const vec3_t fwdAngles = { 0, self->client->ps.viewangles[YAW], 0 };
		int anim = -1;

		AngleVectors(fwdAngles, NULL, right, NULL);

#ifdef SP_GAME
		const float animLength = PM_AnimLength(
			self->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(self->client->ps.legsAnim));
#else
		const float animLength = BG_AnimLength(self->localAnimIndex, (animNumber_t)(self->client->ps.legsAnim));
#endif

		if (self->client->ps.legsAnim == BOTH_WALL_RUN_LEFT && rightdot < 0.0f)
		{
			// running on a wall to the left, attack from the left
			if (animLength - self->client->ps.SHR_legsAnimTimer > 400 &&
				self->client->ps.SHR_legsAnimTimer > 400)
			{
				anim = BOTH_WALL_RUN_LEFT_FLIP;
			}
		}
		else if (self->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT && rightdot > 0.0f)
		{
			// running on a wall to the right, attack from the right
			if (animLength - self->client->ps.SHR_legsAnimTimer > 400 &&
				self->client->ps.SHR_legsAnimTimer > 400)
			{
				anim = BOTH_WALL_RUN_RIGHT_FLIP;
			}
		}

		if (anim != -1)
		{
			// flip off the wall
			if (anim == BOTH_WALL_RUN_LEFT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, 150.0f, right, self->client->ps.velocity);
			}
			else if (anim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				self->client->ps.velocity[0] *= 0.5f;
				self->client->ps.velocity[1] *= 0.5f;
				VectorMA(self->client->ps.velocity, -150.0f, right, self->client->ps.velocity);
			}

			int parts = SETANIM_LEGS;
			if (!self->client->ps.weaponTime)
			{
				parts = SETANIM_BOTH;
			}

			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
			G_AddEvent(self, EV_JUMP, 0);

			return EVASION_OTHER;
		}
	}
	// Cartwheels / wall-runs / wall-flips
	else if (self->client &&
		self->NPC && // needed for self->NPC->rank below
		self->client->NPC_class != CLASS_DESANN &&
		self->client->NPC_class != CLASS_VADER &&
		Q_irand(0, 1) &&
		!PM_InRoll(&self->client->ps) &&
		!PM_InKnockDown(&self->client->ps) &&
		!PM_SaberInSpecialAttack(self->client->ps.torsoAnim) &&
		(self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT))
	{
		vec3_t fwd = { 0 }, right = { 0 }, traceto = { 0 };
		const vec3_t fwd_angles = { 0, self->client->ps.viewangles[YAW], 0 };
		const vec3_t maxs = { self->SHR_maxs[0], self->SHR_maxs[1], 24.0f };
		const vec3_t mins = { self->SHR_mins[0], self->SHR_mins[1], self->SHR_mins[2] + STEPSIZE };
		trace_t trace = { qfalse };

		AngleVectors(fwd_angles, fwd, right, NULL);

		int parts = SETANIM_BOTH;
		int anim = 0;
		float speed = 0.0f;
		float check_dist = 0.0f;
		qboolean allow_cart_wheels = qtrue;

		if (self->client->ps.weapon == WP_SABER)
		{
			if (self->client->SHR_saber[0].saberFlags & SFL_NO_CARTWHEELS)
			{
				allow_cart_wheels = qfalse;
			}
#ifdef SP_GAME
			else if (self->client->ps.dualSabers &&
				(self->client->ps.saber[1].saberFlags & SFL_NO_CARTWHEELS))
			{
#else
			else if ((self->client->saber[1].model[0] != 0) &&
				(self->client->saber[1].saberFlags & SFL_NO_CARTWHEELS))
			{
#endif
				allow_cart_wheels = qfalse;
			}
			}

		if (PM_SaberInAttack(self->client->ps.saberMove) ||
			PM_SaberInStart(self->client->ps.saberMove))
		{
			parts = SETANIM_LEGS;
		}

		if (rightdot >= 0.0f)
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_LEFT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_LEFT;
			}
			check_dist = -128.0f;
			speed = -200.0f;
		}
		else
		{
			if (Q_irand(0, 1))
			{
				anim = BOTH_ARIAL_RIGHT;
			}
			else
			{
				anim = BOTH_CARTWHEEL_RIGHT;
			}
			check_dist = 128.0f;
			speed = 200.0f;
		}

		// trace in the direction we want to go
		VectorMA(self->SHR_currentOrigin, check_dist, right, traceto);
		SHR_Trace(&trace, self->SHR_currentOrigin, mins, maxs, traceto, self->s.number,
			CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP);

		if (trace.fraction >= 1.0f &&
			self->client->NPC_class == CLASS_ALORA &&
			allow_cart_wheels)
		{
			// clear ? do cartwheel/arial
			NPC_SetAnim(self, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			self->client->ps.weaponTime = self->client->ps.SHR_legsAnimTimer;

			vec3_t vec_out = { 0 }, jumpRt = { 0 };
			VectorCopy(self->client->ps.viewangles, vec_out);
			vec_out[PITCH] = vec_out[ROLL] = 0.0f;

			AngleVectors(vec_out, NULL, jumpRt, NULL);
			VectorScale(jumpRt, speed, self->client->ps.velocity);

			self->client->ps.SHR_forceJumpCharge = 0;
			self->client->ps.velocity[2] = 200.0f;
			self->client->ps.SHR_forceJumpZStart = self->SHR_currentOrigin[2];
			self->client->ps.pm_flags |= PMF_JUMPING;

			if (self->client->NPC_class == CLASS_BOBAFETT ||
				self->client->NPC_class == CLASS_MANDALORIAN ||
				self->client->NPC_class == CLASS_JANGO ||
				self->client->NPC_class == CLASS_JANGODUAL ||
				(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER) ||
				(self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER))
			{
				G_AddEvent(self, EV_JUMP, 0);
			}
			else
			{
#ifdef SP_GAME
				if (g_SerenityJediEngineMode->integer == 2 &&
					self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
#else
				if (jedi_engine_mode == 2 &&
					self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
				{
#endif
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
				}
				else
				{
					G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
				}
				}

			return EVASION_CARTWHEEL;
			}

		if (!(trace.contents & CONTENTS_BOTCLIP))
		{
			// hit a wall, not a do-not-enter brush
			vec3_t ideal_normal = { 0 };
			VectorSubtract(self->SHR_currentOrigin, traceto, ideal_normal);
			VectorNormalize(ideal_normal);

			const gentity_t* traceEnt = &g_entities[trace.entityNum];
			if ((trace.entityNum < ENTITYNUM_WORLD && traceEnt && traceEnt->s.solid != SOLID_BMODEL) ||
				DotProduct(trace.plane.normal, ideal_normal) > 0.7f)
			{
				float best_check_dist = 0.0f;

				if (DotProduct(self->client->ps.velocity, fwd) < 200.0f)
				{
					// not running forward very fast
					// (2026-12-23: the distance without its sign; to the left it is negative and was always under 32, so he hopped off
					// without a wall beside him)
					if (trace.fraction * fabsf(check_dist) <= 32.0f)
					{
						best_check_dist = check_dist;
					}
					else
					{
						// too far from that wall, check the other side
						check_dist *= -1.0f;
						VectorMA(self->SHR_currentOrigin, check_dist, right, traceto);

						SHR_Trace(&trace, self->SHR_currentOrigin, mins, maxs, traceto, self->s.number,
							CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP);

						// (2026-12-23: without its sign, as above)
						if (trace.fraction * fabsf(check_dist) <= 32.0f)
						{
							best_check_dist = check_dist;
						}
						else
						{
							// neither side has a wall within 32
							return EVASION_NONE;
						}
					}
				}

				// Try wall run
				if (best_check_dist != 0.0f)
				{
					qboolean allow_wall_runs = qtrue;

					if (self->client->ps.weapon == WP_SABER)
					{
						if (self->client->SHR_saber[0].saberFlags & SFL_NO_WALL_RUNS)
						{
							allow_wall_runs = qfalse;
						}
#ifdef SP_GAME
						else if (self->client->ps.dualSabers &&
							(self->client->ps.saber[1].saberFlags & SFL_NO_WALL_RUNS))
						{
							allow_wall_runs = qfalse;
						}
#else
						else if ((self->client->saber[1].model[0] != 0) &&
							(self->client->saber[1].saberFlags & SFL_NO_WALL_RUNS))
						{
							allow_wall_runs = qfalse;
						}
					}

					// (2026-12-23) not beside an edge: he parries there. SP does not look at the floor, but MP's duelists took
					// to the wall twice as often there and many went over the edge from it
					vec3_t way = { self->client->ps.velocity[0], self->client->ps.velocity[1], 0.0f };

					if (allow_wall_runs && (!Jedi_FloorAhead(self, fwd)
						|| VectorNormalize(way) > 50.0f && !Jedi_FloorAhead(self, way)))
					{
						allow_wall_runs = qfalse;
#endif
					}

					if (allow_wall_runs)
					{
						if (best_check_dist > 0.0f)
						{
							anim = BOTH_WALL_RUN_RIGHT;
						}
						else
						{
							anim = BOTH_WALL_RUN_LEFT;
						}

						self->client->ps.velocity[2] = forceJumpStrength[FORCE_LEVEL_2] / 2.25f;

						int set_anim_parts = SETANIM_LEGS;
						if (!self->client->ps.weaponTime)
						{
							set_anim_parts = SETANIM_BOTH;
						}

						NPC_SetAnim(self, set_anim_parts, anim,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						self->client->ps.SHR_forceJumpZStart = self->SHR_currentOrigin[2];
						self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

						if (self->client->NPC_class == CLASS_BOBAFETT ||
							self->client->NPC_class == CLASS_MANDALORIAN ||
							self->client->NPC_class == CLASS_JANGO ||
							self->client->NPC_class == CLASS_JANGODUAL ||
							(self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER) ||
							(self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER))
						{
							G_AddEvent(self, EV_JUMP, 0);
						}
						else
						{
#ifdef SP_GAME
							if (g_SerenityJediEngineMode->integer == 2 &&
								self->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
							{
#else
							if (jedi_engine_mode == 2 &&
								self->client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
							{
#endif
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
							}
							else
							{
								G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/jump.mp3");
							}
							}

						return EVASION_OTHER;
						}
					}
				}
			}
		}

	return EVASION_NONE;
		}

int Jedi_ReCalcParryTime(const gentity_t * self, const evasionType_t evasion_type)
{
	if (!self->client)
	{
		return 0;
	}
	if (SHR_IsPlayer(self))
	{
#ifdef SP_GAME
		if (g_SerenityJediEngineMode->integer < 1)
		{
#else
		if (jedi_engine_mode < 1)
		{
#endif
			return parryDebounce[FP_TableLevel(self->client->ps.SHR_forcePowerLevel[FP_SABER_DEFENSE])];
		}
		}
	else if (self->NPC)
	{
		int base_time = 0;

		if (evasion_type == EVASION_DODGE)
		{
			base_time = self->client->ps.SHR_torsoAnimTimer;
		}
		else if (evasion_type == EVASION_CARTWHEEL)
		{
			base_time = self->client->ps.SHR_torsoAnimTimer;
		}
		else if (self->client->ps.saberInFlight)
		{
			base_time = Q_irand(1, 3) * 50;
		}
		else
		{
#ifdef SP_GAME
			if (true)
			{
#else
			if (qtrue)
			{
#endif
				switch (SHR_SPSKILL)
				{
				case 0:
					base_time = 400;
					break;
				case 1:
					base_time = 200;
					break;
				case 2:
				default:
					base_time = 100;
					break;
				}
			}
#ifdef SP_GAME
			if (g_SerenityJediEngineMode->integer == 2)
			{
#else
			if (jedi_engine_mode == 2)
			{
#endif
				if (SHR_CVAR_SET(g_saberAIDefend) && SHR_CVAR(g_saberAIDefend).integer)
				{// g_saberAIDefend: re-think the parry in 1 - 2 times the skill base (100 - 200 ms at skill 2) instead of
					 // +400 - 800 ms, so the NPC can meet a fast chain of swings and the attacker's fatigue does the work (2026-11-09)
					base_time += Q_irand(0, base_time);
				}
				else
				{
					base_time += 400 * Q_irand(1, 2);
				}
			}
			else
			{
				if (self->client->NPC_class == CLASS_ALORA
					|| self->client->NPC_class == CLASS_SHADOWTROOPER
					|| self->client->NPC_class == CLASS_TAVION
					|| self->client->NPC_class == CLASS_YODA
					|| self->client->NPC_class == CLASS_JEDIMASTER)
				{
					//Tavion & Alora are faster
					base_time = ceil(base_time / 2.0f);
				}
				else
				{
					//force users are kinda slow
					base_time += 400 * Q_irand(1, 2);
				}
			}

			if (evasion_type == EVASION_DUCK || evasion_type == EVASION_DUCK_PARRY)
			{
				base_time += 250; //300;//100;
			}
			else if (evasion_type == EVASION_JUMP || evasion_type == EVASION_JUMP_PARRY)
			{
				base_time += 400; //500;//50;
			}
			else if (evasion_type == EVASION_OTHER)
			{
				base_time += 50; //100;
			}
			else if (evasion_type == EVASION_FJUMP)
			{
				base_time += 300; //400;//100;
			}
			}

		return base_time;
			}
	return 0;
		}

#ifdef SP_GAME
qboolean jedi_saber_busy(const gentity_t * self)
{
#else
static qboolean jedi_saber_busy(const gentity_t * self)
{
#endif
	if (self->client->ps.SHR_torsoAnimTimer > 300
		&& (PM_SaberInAttack(self->client->ps.saberMove) && self->client->ps.SHR_saberAnimLevel == SS_STRONG
			|| PM_SpinningSaberAnim(self->client->ps.torsoAnim)
			|| PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
			|| PM_SaberInBrokenParry(self->client->ps.saberMove)
			|| PM_FlippingAnim(self->client->ps.torsoAnim)
			|| PM_RollingAnim(self->client->ps.torsoAnim)))
	{
		//my saber is not in a parrying position
		return qtrue;
	}
	return qfalse;
}

static qboolean jedi_in_no_ai_anim(const gentity_t * self)
{
	if (!self || !self->client)
	{
		//wtf???
		return qtrue;
	}

	if (SHR_NPCInfo->rank >= RANK_COMMANDER)
	{
		//boss-level guys can multitask, the rest need to chill out during special moves
		return qfalse;
	}

	if (PM_KickingAnim(SHR_NPC->client->ps.legsAnim)
		|| PM_StabDownAnim(SHR_NPC->client->ps.legsAnim)
		|| PM_InAirKickingAnim(SHR_NPC->client->ps.legsAnim)
		|| PM_InRollIgnoreTimer(&SHR_NPC->client->ps)
		|| PM_SaberInKata((saberMoveName_t)(SHR_NPC->client->ps.saberMove))
		|| PM_SuperBreakWinAnim(SHR_NPC->client->ps.torsoAnim)
		|| PM_SuperBreakLoseAnim(SHR_NPC->client->ps.torsoAnim))
	{
		return qtrue;
	}

	switch (self->client->ps.legsAnim)
	{
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FLIP_F:
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_B:
	case BOTH_FLIP_B_ANI:
	case BOTH_FLIP_B_GALEN:
	case BOTH_FLIP_L:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
	case BOTH_DODGE_FL:
	case BOTH_DODGE_FR:
	case BOTH_DODGE_BL:
	case BOTH_DODGE_BR:
	case BOTH_DODGE_L:
	case BOTH_DODGE_R:
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_ROLL_STAB:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_R:
	case BOTH_SLAP_L:
	case BOTH_DASH_L:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R:
	case BOTH_DASH_R_GALEN:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void jedi_check_jump_evasion_safety(usercmd_t * cmd, const evasionType_t evasion_type)
{
	if (evasion_type != EVASION_OTHER //not a FlipEvasion, which does it's own safety checks
		&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		//on terra firma right now
		if (SHR_NPC->client->ps.velocity[2] > 0
			|| SHR_NPC->client->ps.SHR_forceJumpCharge
			|| cmd->upmove > 0)
		{
			//going to jump
			if (!NAV_MoveDirSafe(SHR_NPC, cmd, SHR_NPC->client->ps.speed * 10.0f))
			{
				//we can't jump in the dir we're pushing in
				//cancel the evasion
				SHR_NPC->client->ps.velocity[2] = SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
				cmd->upmove = 0;
				if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
					Com_Printf(S_COLOR_RED"jump not safe, cancelling!");
				}
			}
			else if (SHR_NPC->client->ps.velocity[0] || SHR_NPC->client->ps.velocity[1])
			{
				//sliding
				vec3_t jump_dir = { 0 };
				const float jump_dist = VectorNormalize2(SHR_NPC->client->ps.velocity, jump_dir);
				if (!NAV_DirSafe(SHR_NPC, jump_dir, jump_dist))
				{
					//this jump combined with our momentum would send us into a do not enter brush, so cancel it
					//cancel the evasion
					SHR_NPC->client->ps.velocity[2] = SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
					cmd->upmove = 0;
					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
						Com_Printf(S_COLOR_RED"jump not safe, cancelling!\n");
					}
				}
			}
			if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
				Com_Printf(S_COLOR_GREEN"jump checked, is safe\n");
			}
		}
	}
}

#ifdef SP_GAME
/*
-------------------------
jedi_saber_block

Pick proper block anim

FIXME: Based on difficulty level/enemy saber combat skill, make this decision-making more/less effective

NOTE: always blocking projectiles in this func!

-------------------------
*/

evasionType_t jedi_saber_block_go(gentity_t * self, usercmd_t * cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t * incoming, float dist = 0.0f)
{
#else
evasionType_t jedi_saber_block_go(gentity_t * self, usercmd_t * cmd, vec3_t p_hitloc, vec3_t phit_dir,
	const gentity_t * incoming,
	const float dist) //dist = 0.0f
{
#endif
	vec3_t hitloc = { 0 }, hitdir = { 0 }, diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	int duck_chance = 0;
	int dodge_anim = -1;
	qboolean saber_busy = qfalse;
	evasionType_t evasion_type = EVASION_NONE;

	if (!self || !self->client)
	{
		return EVASION_NONE;
	}

	if (PM_LockedAnim(self->client->ps.torsoAnim)
		&& self->client->ps.SHR_torsoAnimTimer)
	{
		//Never interrupt these...
		return EVASION_NONE;
	}
	if (PM_InSpecialJump(self->client->ps.legsAnim)
		&& PM_SaberInSpecialAttack(self->client->ps.torsoAnim))
	{
		return EVASION_NONE;
	}

	if (jedi_in_no_ai_anim(self))
	{
#ifdef SP_GAME
		return EVASION_NONE;
	}

	if (G_NPCCinematicNoBlock(self))
	{
#endif
		//cutscene / BS_CINEMATIC: no autoblock or dodge (g_cinematicblocking)
		return EVASION_NONE;
	}

	if (!incoming)
	{
		VectorCopy(p_hitloc, hitloc);
		VectorCopy(phit_dir, hitdir);

		if (self->client->ps.saberInFlight)
		{
			//DOH!  do non-saber evasion!
			saber_busy = qtrue;
		}
		else
		{
			saber_busy = jedi_saber_busy(self);
		}
	}
	else
	{
		if (incoming->s.weapon == WP_SABER)
		{
			//flying lightsaber, face it!
		}
		VectorCopy(incoming->SHR_currentOrigin, hitloc);
		VectorNormalize2(incoming->s.pos.trDelta, hitdir);
	}

#ifdef SP_GAME
	VectorSubtract(hitloc, self->client->renderInfo.eyePoint, diff);
#else
	// (2026-12-23) from his eyes in the pose he plays, as SP: MP's renderInfo.eyePoint is always at standing height
	vec3_t eyes = { 0 };
	G_PosedEyePoint(self, eyes);
	VectorSubtract(hitloc, eyes, diff);
#endif
	diff[2] = 0;
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
#ifdef SP_GAME
	const float zdiff = hitloc[2] - self->client->renderInfo.eyePoint[2];
#else
	const float zdiff = hitloc[2] - eyes[2];
#endif

	qboolean do_dodge = qfalse;
	qboolean always_dodge_or_roll = qfalse;
	qboolean npc_can_dodge = qfalse;

	if (self->client->NPC_class == CLASS_BOBAFETT
		|| self->client->NPC_class == CLASS_MANDALORIAN
		|| self->client->NPC_class == CLASS_JANGO
		|| self->client->NPC_class == CLASS_JANGODUAL)
	{
		return EVASION_NONE;
	}
	else
	{
		if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER))
		{
			saber_busy = qtrue;
			always_dodge_or_roll = qtrue;
		}

		//see if we can dodge if need-be
		if (((dist > 16 && (Q_irand(0, 2) || saber_busy))
			|| self->client->ps.saberInFlight
#ifdef SP_GAME
			|| !self->client->ps.SaberActive()
			|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)))
		{
			//either it will miss by a bit (and 25% chance) OR our saber is not in-hand OR saber is off
			if (g_SerenityJediEngineMode->integer)
			{
				if ((self->NPC && (self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT_JG))
					|| (g_SerenityJediEngineMode->integer == 2 && self->client->ps.blockPoints < BLOCKPOINTS_THIRTY)
					|| (g_SerenityJediEngineMode->integer == 1 && self->client->ps.forcePower < BLOCKPOINTS_THIRTY))
				{
#else
			|| !SHR_SaberActive(&self->client->ps)
			|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
			|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)))
		{
			//either it will miss by a bit (and 25% chance) OR our saber is not in-hand OR saber is off
			if (jedi_engine_mode)
			{
				if ((self->NPC && (self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT_JG))
					|| (jedi_engine_mode == 2 && self->client->ps.fd.blockPoints < BLOCKPOINTS_THIRTY)
					|| (jedi_engine_mode == 1 && self->client->ps.fd.forcePower < BLOCKPOINTS_THIRTY))
				{
#endif
					//acrobat or fencer or above
					if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && //on the ground
						!(self->client->ps.pm_flags & PMF_DUCKED) && cmd->upmove >= 0 && TIMER_Done(self, "duck")
						//not ducking
						&& !PM_InRoll(&self->client->ps) //not rolling
						&& !PM_InKnockDown(&self->client->ps) //not knocked down
						&& (self->client->ps.saberInFlight
							|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)
							|| (!PM_SaberInAttack(self->client->ps.saberMove) //not attacking
								&& !PM_SaberInStart(self->client->ps.saberMove) //not starting an attack
								&& !PM_SpinningSaberAnim(self->client->ps.torsoAnim) //not in a saber spin
								&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)))) //not in a special attack
					{
						//need to check all these because it overrides both torso and legs with the dodge
						do_dodge = qtrue;
					}
				}
			}
			else
			{
				if (self->NPC && (self->NPC->rank == RANK_CREWMAN || self->NPC->rank >= RANK_LT_JG))
				{
					//acrobat or fencer or above
					if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && //on the ground
						!(self->client->ps.pm_flags & PMF_DUCKED) && cmd->upmove >= 0 && TIMER_Done(self, "duck")
						//not ducking
						&& !PM_InRoll(&self->client->ps) //not rolling
						&& !PM_InKnockDown(&self->client->ps) //not knocked down
						&& (self->client->ps.saberInFlight
							|| (self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
							|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)
							|| (!PM_SaberInAttack(self->client->ps.saberMove) //not attacking
								&& !PM_SaberInStart(self->client->ps.saberMove) //not starting an attack
								&& !PM_SpinningSaberAnim(self->client->ps.torsoAnim) //not in a saber spin
								&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)))) //not in a special attack
					{
						//need to check all these because it overrides both torso and legs with the dodge
						do_dodge = qtrue;
					}
				}
			}
		}
				}

	if ((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)
		|| (self->s.weapon == WP_SABER && !SHR_SaberActive(&self->client->ps))
		|| (self->s.weapon == WP_SABER && self->client->ps.saberInFlight))
	{
		npc_can_dodge = qtrue;
	}

	// ============================
	// SECTION 2 — Upper-Tier Evasion Logic (Enhanced Blocking Version)
	// ============================

	qboolean do_roll = qfalse;

	// Reduce roll frequency dramatically
	if (((self->client->NPC_class == CLASS_REBORN && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_CALONORD && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_GROGU && self->s.weapon != WP_SABER)
		|| (self->client->NPC_class == CLASS_SITHLORD && self->s.weapon != WP_SABER))
		&& !Q_irand(0, 5))   // was 0–2 ? now much rarer
	{
		do_roll = qtrue;
	}

	if (zdiff >= -5)
	{
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
			// RIGHT-SIDE ATTACK
			// ============================
			if (rightdot > 12 || (rightdot > 3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking over dodging
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback dodge only if absolutely needed
					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_L;
						evasion_type = EVASION_DODGE;
					}
				}

				// small duck chance preserved
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4; // slightly reduced
					}
				}

				if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
#ifdef SP_GAME
					gi.Printf("UR block\n");
#else
					Com_Printf("UR block\n");
#endif
				}
			}

			// ============================
			// LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -12 || (rightdot < -3 && zdiff < 5)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer blocking
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					if (do_dodge && Q_irand(0, 3) && npc_can_dodge)
					{
						dodge_anim = BOTH_DODGE_R;
						evasion_type = EVASION_DODGE;
					}
				}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE && !NPC_IsOversized(self))
				{
					if (zdiff > 5)
					{
						TIMER_Start(self, "duck", Q_irand(500, 1500));
						evasion_type = EVASION_DUCK_PARRY;
					}
					else
					{
						duck_chance = 4;
					}
				}

				if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
#ifdef SP_GAME
					gi.Printf("UL block\n");
				}
			}

			// ============================
			// FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Strong preference for parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
#else
					Com_Printf("UL block\n");
				}
			}

			// ============================
			// FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Strong preference for parry
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
#endif
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;
				}
				else
				{
					// Saber is in flight ? try dash evasion
					if (self->client->ps.saberInFlight)
					{
						if (wp_saber_Off_Dash_Evasion(self, hitloc))
						{
							evasion_type = EVASION_DASH;
							return EVASION_DASH;
						}
					}

					// fallback roll (20% chance)
#ifdef SP_GAME
					if (NPCInfo->stats.evasion >= 3 && Q_irand(0, 4) == 0)
					{
#else
					if (NPCS.NPCInfo->stats.evasion >= 3 && Q_irand(0, 4) == 0)
					{
#endif
						dodge_anim = BOTH_ROLL_B;
						self->client->pers.cmd.forwardmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;
					}
					}

				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					duck_chance = 3; // reduced
				}

				if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
#ifdef SP_GAME
					gi.Printf("TOP block\n");
#else
					Com_Printf("TOP block\n");
#endif
				}
				}
			}
		}
	// ============================
	// SECTION 3 — Mid-Tier Evasion Logic (Cinematic Jedi Master)
	// ============================

	else if (zdiff > -22)
	{
		// --------------------------------
		// Slightly low attack ? possible duck
		// --------------------------------
		if (zdiff < -10)
		{
			if (!NPC_IsOversized(self))
			{
				if (self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					TIMER_Start(self, "duck", Q_irand(500, 1500));
					evasion_type = EVASION_DUCK;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Mid Low Duck\n");
					}
				}
			}
		}

		// --------------------------------
		// Determine dodge allowance based on SJE mode
		// --------------------------------
		int mode = g_SerenityJediEngineMode->integer;
#else
						Com_Printf("[BLOCK] Mid Low Duck\n");
	}
	}
			}
		}

		// --------------------------------
		// Determine dodge allowance based on SJE mode
		// --------------------------------
		int mode = jedi_engine_mode;
#endif
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = qtrue;
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
		case 5: // alias
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse;  // ~9% chance to dodge
			break;
		}

		// --------------------------------
		// Can we dodge or parry?
		// --------------------------------
		if (incoming || !saber_busy || always_dodge_or_roll)
		{
			// ============================
			// MID — RIGHT-SIDE ATTACK
			// ============================
			if (rightdot > 8 || (rightdot > 3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// 1. Prefer parry
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Mid Right Parry\n");
#else
						Com_Printf("[BLOCK] Mid Right Parry\n");
#endif
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				// 3. Dodge
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_L;
					evasion_type = EVASION_DODGE;

					if (SHR_CVAR(d_JediAI).integer)
					{
#ifdef SP_GAME
						gi.Printf("[DODGE] Mid Right Emergency Dodge Left\n");
					}
				}
				// 4. Roll
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#else
						Com_Printf("[DODGE] Mid Right Emergency Dodge Left\n");
				}
			}
				// 4. Roll
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#endif
					dodge_anim = BOTH_ROLL_L;
					self->client->pers.cmd.rightmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (SHR_CVAR(d_JediAI).integer)
					{
#ifdef SP_GAME
						gi.Printf("[ROLL] Mid Right Emergency Roll Left\n");
#else
						Com_Printf("[ROLL] Mid Right Emergency Roll Left\n");
#endif
					}
				}
		}

			// ============================
			// MID — LEFT-SIDE ATTACK
			// ============================
			else if (rightdot < -8 || (rightdot < -3 && zdiff < -11)
				|| (!incoming && fabs(hitdir[2]) < 0.25f))
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Mid Left Parry\n");
#else
						Com_Printf("[BLOCK] Mid Left Parry\n");
#endif
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
				else if (do_dodge && allowDodge && npc_can_dodge)
				{
					dodge_anim = BOTH_DODGE_R;
					evasion_type = EVASION_DODGE;

					if (SHR_CVAR(d_JediAI).integer)
					{
#ifdef SP_GAME
						gi.Printf("[DODGE] Mid Left Emergency Dodge Right\n");
					}
				}
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#else
						Com_Printf("[DODGE] Mid Left Emergency Dodge Right\n");
				}
			}
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#endif
					dodge_anim = BOTH_ROLL_R;
					self->client->pers.cmd.rightmove = 127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (SHR_CVAR(d_JediAI).integer)
					{
#ifdef SP_GAME
						gi.Printf("[ROLL] Mid Left Emergency Roll Right\n");
					}
				}
	}

			// ============================
			// MID — FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
#else
						Com_Printf("[ROLL] Mid Left Emergency Roll Right\n");
				}
			}
}

			// ============================
			// MID — FRONT / OVERHEAD ATTACK
			// ============================
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
#endif
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Mid Front Parry\n");
#else
						Com_Printf("[BLOCK] Mid Front Parry\n");
#endif
					}
				}
				// 2. Saber in flight ? dash immediately
				else if (self->client->ps.saberInFlight)
				{
					if (wp_saber_Off_Dash_Evasion(self, hitloc))
					{
						evasion_type = EVASION_DASH;
						return EVASION_DASH;
					}
				}
#ifdef SP_GAME
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#else
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#endif
					dodge_anim = BOTH_ROLL_B;
					self->client->pers.cmd.forwardmove = -127;
					G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
					evasion_type = EVASION_DODGE;

					if (SHR_CVAR(d_JediAI).integer)
					{
#ifdef SP_GAME
						gi.Printf("[ROLL] Mid Front Emergency Roll Back\n");
#else
						Com_Printf("[ROLL] Mid Front Emergency Roll Back\n");
#endif
					}
				}
				}
			}
}// ============================
 // SECTION 4 — Low / Very-Low Evasion Logic (Cinematic Jedi Master)
 // ============================

	else
	{
		// --------------------------------
		// Determine dodge allowance based on SJE mode
		// --------------------------------
#ifdef SP_GAME
		int mode = g_SerenityJediEngineMode->integer;
#else
		int mode = jedi_engine_mode;
#endif
		qboolean allowDodge = qtrue;

		switch (mode)
		{
		case 0: // vanilla
			allowDodge = qtrue;
			break;

		case 1: // strong blocker
			allowDodge = (Q_irand(0, 4) == 0) ? qtrue : qfalse;   // 20% chance to dodge
			break;

		case 2: // Jedi Master
		case 5: // alias
			allowDodge = (Q_irand(0, 10) == 0) ? qtrue : qfalse; // ~9% chance to dodge
			break;
		}

		// --------------------------------
		// Very low attacks or saber busy ? jump or parry
		// --------------------------------
		if (saber_busy || (zdiff < -36 && (zdiff < -44 || !Q_irand(0, 2))))
		{
			// If airborne ? duck to lift legs
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));
				evasion_type = EVASION_DUCK;

				if ((incoming && self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_DUCK_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Low Air Duck-Parry\n");
					}
				}
			}
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
				{
#else
						Com_Printf("[BLOCK] Low Air Duck-Parry\n");
				}
			}
		}
			else
			{
				// Prefer parry
				if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
				{
#endif
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Low Parry\n");
					}
				}
				else if (NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#else
						Com_Printf("[BLOCK] Low Parry\n");
				}
			}
				else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
				{
#endif
					// Emergency roll if saber cannot block
					if (rightdot > 0)
					{
						dodge_anim = BOTH_ROLL_L;
						self->client->pers.cmd.rightmove = -127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (SHR_CVAR(d_JediAI).integer)
						{
#ifdef SP_GAME
							gi.Printf("[ROLL] Low Emergency Roll Left\n");
#else
							Com_Printf("[ROLL] Low Emergency Roll Left\n");
#endif
						}
					}
					else
					{
						dodge_anim = BOTH_ROLL_R;
						self->client->pers.cmd.rightmove = 127;
						G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
						evasion_type = EVASION_DODGE;

						if (SHR_CVAR(d_JediAI).integer)
						{
#ifdef SP_GAME
							gi.Printf("[ROLL] Low Emergency Roll Right\n");
#else
							Com_Printf("[ROLL] Low Emergency Roll Right\n");
#endif
						}
					}
				}

				// Flip evasions (rare cinematic flips)
				if ((evasion_type = jedi_check_flip_evasions(self, rightdot)) != EVASION_NONE)
				{
#ifdef SP_GAME
					if (d_slowmodeath->integer > 5 && self->enemy && !self->enemy->s.number)
					{
						G_StartMatrixEffect(self);
					}

					if (d_JediAI->integer)
					{
						gi.Printf("[DODGE] Low Flip Evasion\n");
					}
				}
				else if ((incoming && self->s.weapon == WP_SABER && self->client->ps.SaberActive()
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
#else
					if (d_JediAI.integer)
					{
						Com_Printf("[DODGE] Low Flip Evasion\n");
					}
				}
				else if ((incoming && self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
					&& !self->client->ps.saberInFlight)
					|| !saber_busy)
				{
#endif
					// fallback parry
					wp_saber_block_check_random(self, hitloc);
					evasion_type = EVASION_PARRY;

					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
					{
						if (rightdot >= 0)
						{
#ifdef SP_GAME
							gi.Printf("[BLOCK] Low Right Parry\n");
						}
						else
						{
							gi.Printf("[BLOCK] Low Left Parry\n");
						}
					}
				}
				else
				{
					// fallback roll if saber cannot block
					if (NPCInfo->stats.evasion >= 3 && allowDodge)
					{
#else
							Com_Printf("[BLOCK] Low Right Parry\n");
					}
						else
						{
							Com_Printf("[BLOCK] Low Left Parry\n");
						}
				}
	}
				else
				{
					// fallback roll if saber cannot block
					if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
					{
#endif
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (SHR_CVAR(d_JediAI).integer)
							{
#ifdef SP_GAME
								gi.Printf("[ROLL] Low Fallback Roll Left\n");
#else
								Com_Printf("[ROLL] Low Fallback Roll Left\n");
#endif
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (SHR_CVAR(d_JediAI).integer)
							{
#ifdef SP_GAME
								gi.Printf("[ROLL] Low Fallback Roll Right\n");
							}
						}
					}
				}
}
	}
		else
		{
			// --------------------------------
			// Normal low parry (preferred)
			// --------------------------------
			if ((incoming && self->s.weapon == WP_SABER && self->client->ps.SaberActive()
				&& !self->client->ps.saberInFlight)
				|| !saber_busy)
			{
#else
								Com_Printf("[ROLL] Low Fallback Roll Right\n");
			}
		}
	}
}
		}
	}
		else
		{
			// --------------------------------
			// Normal low parry (preferred)
			// --------------------------------
			if ((incoming && self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
				&& !self->client->ps.saberInFlight)
				|| !saber_busy)
			{
#endif
				wp_saber_block_check_random(self, hitloc);
				evasion_type = EVASION_PARRY;

				if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
				{
					if (rightdot >= 0)
					{
#ifdef SP_GAME
						gi.Printf("[BLOCK] Low Right Parry\n");
					}
					else
					{
						gi.Printf("[BLOCK] Low Left Parry\n");
#else
						Com_Printf("[BLOCK] Low Right Parry\n");
					}
					else
					{
						Com_Printf("[BLOCK] Low Left Parry\n");
#endif
					}
				}

				// Thrown saber case
				if (incoming && incoming->s.weapon == WP_SABER)
				{
					if (self->s.weapon == WP_SABER && SHR_SaberActive(&self->client->ps)
						&& !self->client->ps.saberInFlight)
					{
						wp_saber_block_check_random(self, hitloc);
						evasion_type = EVASION_PARRY;

						if (SHR_CVAR(d_JediAI).integer)
						{
#ifdef SP_GAME
							gi.Printf("[BLOCK] Low Thrown Saber Parry\n");
						}
					}
					else if (NPCInfo->stats.evasion >= 3 && allowDodge)
					{
#else
							Com_Printf("[BLOCK] Low Thrown Saber Parry\n");
					}
				}
					else if (NPCS.NPCInfo->stats.evasion >= 3 && allowDodge)
					{
#endif
						if (rightdot > 0)
						{
							dodge_anim = BOTH_ROLL_L;
							self->client->pers.cmd.rightmove = -127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (SHR_CVAR(d_JediAI).integer)
							{
#ifdef SP_GAME
								gi.Printf("[ROLL] Low Thrown Saber Roll Left\n");
#else
								Com_Printf("[ROLL] Low Thrown Saber Roll Left\n");
#endif
							}
						}
						else
						{
							dodge_anim = BOTH_ROLL_R;
							self->client->pers.cmd.rightmove = 127;
							G_SoundOnEnt(self, CHAN_BODY, "sound/player/roll1.wav");
							evasion_type = EVASION_DODGE;

							if (SHR_CVAR(d_JediAI).integer)
							{
#ifdef SP_GAME
								gi.Printf("[ROLL] Low Thrown Saber Roll Right\n");
#else
								Com_Printf("[ROLL] Low Thrown Saber Roll Right\n");
#endif
							}
						}
					}
			}
		}
}
		}

	// ============================
	// SECTION 5 — Finalization & Post-Evasion Handling
	// ============================

	if (evasion_type == EVASION_NONE)
	{
		return EVASION_NONE;
	}

	// ======================================================================
	// see if it's okay to jump
	// ======================================================================
	jedi_check_jump_evasion_safety(cmd, evasion_type);

	// ======================================================================
	// stop taunting / gripping / draining
	// ======================================================================
	TIMER_Set(self, "taunting", 0);

	// stop gripping
	TIMER_Set(self, "grasping", -level.time);
	WP_ForcePowerStop(self, FP_GRASP);

	TIMER_Set(self, "gripping", -level.time);
	WP_ForcePowerStop(self, FP_GRIP);

	// stop draining
	TIMER_Set(self, "draining", -level.time);
	WP_ForcePowerStop(self, FP_DRAIN);

	// ======================================================================
	// dodge animation handling
	// ======================================================================
	if (dodge_anim != -1)
	{
		// dodged
		evasion_type = EVASION_DODGE;

		NPC_SetAnim(self, SETANIM_BOTH, dodge_anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		self->client->ps.weaponTime = self->client->ps.SHR_torsoAnimTimer;

		// force them to stop moving in this case
		self->client->ps.pm_time = self->client->ps.SHR_torsoAnimTimer;

		// dodged, not block
		self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;

#ifdef SP_GAME
		if (d_slowmodeath->integer > 5 && self->enemy && !self->enemy->s.number)
		{
			G_StartMatrixEffect(self);
		}
#endif
	}
	else
	{
		// ==================================================================
		// duck chance
		// ==================================================================
		if (duck_chance)
		{
			if (!Q_irand(0, duck_chance))
			{
				TIMER_Start(self, "duck", Q_irand(500, 1500));

				if (evasion_type == EVASION_PARRY)
				{
					evasion_type = EVASION_DUCK_PARRY;
				}
				else
				{
					evasion_type = EVASION_DUCK;
				}
			}
		}

		// ==================================================================
		// incoming projectile / saber block timing
		// ==================================================================
		if (incoming)
		{
			self->client->ps.saberBlocked =
				WP_MissileBlockForBlock(self->client->ps.saberBlocked);

			self->client->ps.weaponTime = Q_irand(300, 600);
		}
	}

	// ======================================================================
	// recalc parry timing
	// ======================================================================
	const int parry_re_calc_time = Jedi_ReCalcParryTime(self, evasion_type);

	if (self->client->ps.SHR_forcePowerDebounce[FP_SABER_DEFENSE]
		< level.time + parry_re_calc_time)
	{
		self->client->ps.SHR_forcePowerDebounce[FP_SABER_DEFENSE] =
			level.time + parry_re_calc_time;
	}

	return evasion_type;
	}

#ifndef SP_GAME
// (2026-12-23) How long this blade is: MP's server never sets blade[].length, only the client does, for the drawing. With 0
// for every blade no duelist ever saw his enemy's saber coming (Jedi_SaberBlock), as SP's do.
static float Jedi_BladeLength(const gentity_t * ent, const int saberNum, const int bladeNum)
{
	const playerState_t* ps = &ent->client->ps;
	const saberInfo_t* saber = &ent->client->saber[saberNum];

	if (!saber->model[0] || bladeNum >= saber->numBlades || ps->weapon != WP_SABER || BG_SabersOff(ps)
		|| saberNum == 0 && ps->saberInFlight && !ps->saberEntityNum // knocked out of his hand
		|| ps->saberHolstered == 1 && (saberNum > 0 || bladeNum > 0 && !ent->client->saber[1].model[0])) // the second one is off
	{
		return 0.0f;
	}
	return saber->blade[bladeNum].lengthMax;
}
#endif

static evasionType_t jedi_check_evade_special_attacks(void)
{
	if (!SHR_NPC
		|| !SHR_NPC->client)
	{
		return EVASION_NONE;
	}

	if (!SHR_NPC->enemy
		|| SHR_NPC->enemy->health <= 0
		|| !SHR_NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return EVASION_NONE;
	}

	if (SHR_NPC->enemy->s.number >= MAX_CLIENTS)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (SHR_NPC->health <= 10)
	{
		//only do these against player
		return EVASION_NONE;
	}

	if (!TIMER_Done(SHR_NPC, "specialEvasion"))
	{
		//still evading from last time
		return EVASION_NONE;
	}

	if ((SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6 || SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK6_GRIEV)
		|| SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SPINATTACK7)
	{
		//back away from these
#ifdef SP_GAME
		if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)
			|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
			|| NPC->client->NPC_class == CLASS_ALORA
			|| NPC->client->NPC_class == CLASS_JEDIMASTER
			|| Q_irand(0, NPCInfo->rank) > RANK_LT_JG)
		{
#else
		if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
			|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
			|| NPCS.NPC->client->NPC_class == CLASS_ALORA
			|| NPCS.NPC->client->NPC_class == CLASS_JEDIMASTER
			|| Q_irand(0, NPCS.NPCInfo->rank) > RANK_LT_JG)
		{
#endif
			//see if we should back off
			if (InFront(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentAngles, 0.0f))
			{
				//facing me
#ifdef SP_GAME
				float min_safe_dist_sq = NPC->maxs[0] * 1.5f + NPC->enemy->maxs[0] * 1.5f + NPC->enemy->client->ps.
					SaberLength() + 24.0f;
#else
				float min_safe_dist_sq = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPC->enemy->r.maxs[0] * 1.5f + Jedi_BladeLength(NPCS.NPC->enemy, 0, 0) + 24.0f;
#endif
				min_safe_dist_sq *= min_safe_dist_sq;
				if (DistanceSquared(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin) < min_safe_dist_sq)
				{
					//back off!
					Jedi_StartBackOff();
					return EVASION_OTHER;
				}
			}
		}
		}
	else
	{
		//check some other attacks?
		//check roll-stab
#ifdef SP_GAME
		if (NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB
			|| (NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F
				|| NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F1 ||
				NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F2) && (NPC->enemy->client->pers.lastCommand.buttons &
					BUTTON_ATTACK || NPC->enemy->client->ps.pm_flags & PMF_ATTACK_HELD))
		{
			//either already in a roll-stab or may go into one
			if (NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)
				|| NPC->client->NPC_class == CLASS_SHADOWTROOPER
				|| NPC->client->NPC_class == CLASS_JEDIMASTER
				|| NPC->client->NPC_class == CLASS_ALORA
				|| Q_irand(-3, NPCInfo->rank) > RANK_LT_JG)
			{
#else
		if (NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB
			|| (NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F
				|| NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F1 ||
				NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_F2) && (NPCS.NPC->enemy->client->pers.cmd.buttons &
					BUTTON_ATTACK || NPCS.NPC->enemy->client->ps.pm_flags & PMF_ATTACK_HELD))
		{
			//either already in a roll-stab or may go into one
			if (NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER
				|| NPCS.NPC->client->NPC_class == CLASS_SHADOWTROOPER
				|| NPCS.NPC->client->NPC_class == CLASS_JEDIMASTER
				|| NPCS.NPC->client->NPC_class == CLASS_ALORA
				|| Q_irand(-3, NPCS.NPCInfo->rank) > RANK_LT_JG)
			{
#endif
				//see if we should evade
				vec3_t yawOnlyAngles = { 0, SHR_NPC->enemy->SHR_currentAngles[YAW], 0 };
				if (InFront(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, yawOnlyAngles, 0.25f))
				{
					//facing me
#ifdef SP_GAME
					float min_safe_dist_sq = NPC->maxs[0] * 1.5f + NPC->enemy->maxs[0] * 1.5f + NPC->enemy->client->ps.
						SaberLength() + 24.0f;
#else
					float min_safe_dist_sq = NPCS.NPC->r.maxs[0] * 1.5f + NPCS.NPC->enemy->r.maxs[0] * 1.5f + Jedi_BladeLength(NPCS.NPC->enemy, 0, 0) + 24.0f;
#endif
					min_safe_dist_sq *= min_safe_dist_sq;
					const float dist_sq = DistanceSquared(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin);
					if (dist_sq < min_safe_dist_sq)
					{
						//evade!
#ifdef SP_GAME
						auto do_jump = static_cast<qboolean>(NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB ||
							dist_sq
							< 3000.0f); //not much time left, just jump!
#else
						qboolean do_jump = (qboolean)(NPCS.NPC->enemy->client->ps.torsoAnim == BOTH_ROLL_STAB ||
							dist_sq
							< 3000.0f); //not much time left, just jump!
#endif
						if (SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS
							|| !do_jump)
						{
							//roll?
							vec3_t enemy_right = { 0 }, dir2_me = { 0 };

							AngleVectors(yawOnlyAngles, NULL, enemy_right, NULL);
							VectorSubtract(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, dir2_me);
							VectorNormalize(dir2_me);
							const float dot = DotProduct(enemy_right, dir2_me);

							SHR_ucmd.forwardmove = 0;
							TIMER_Start(SHR_NPC, "duck", Q_irand(500, 1500));
							SHR_ucmd.upmove = -127;
							//NOTE: this *assumes* I'm facing him!
							if (dot > 0)
							{
								//I'm to his right
								if (!NPC_MoveDirClear(0, -127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(SHR_NPC, "strafeLeft", Q_irand(500, 1500));
									TIMER_Set(SHR_NPC, "strafeRight", 0);
									SHR_ucmd.rightmove = -127;
									if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
									{
										Com_Printf("%s rolling left from roll-stab!\n", SHR_NPC->NPC_type);
									}
									if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_ROLL_L,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(SHR_NPC, EV_ROLL, 0);
										SHR_NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							else
							{
								//I'm to his left
								if (!NPC_MoveDirClear(0, 127, qfalse))
								{
									//fuck, jump instead
									do_jump = qtrue;
								}
								else
								{
									TIMER_Start(SHR_NPC, "strafeRight", Q_irand(500, 1500));
									TIMER_Set(SHR_NPC, "strafeLeft", 0);
									SHR_ucmd.rightmove = 127;
									if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
									{
										Com_Printf("%s rolling right from roll-stab!\n", SHR_NPC->NPC_type);
									}
									if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
									{
										//fuck it, just force it
										NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_ROLL_R,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										G_AddEvent(SHR_NPC, EV_ROLL, 0);
										SHR_NPC->client->ps.saberMove = LS_NONE;
									}
								}
							}
							if (!do_jump)
							{
								TIMER_Set(SHR_NPC, "specialEvasion", 3000);
								return EVASION_DUCK;
							}
						}
						//didn't roll, do jump
						if (SHR_NPC->s.weapon != WP_SABER
							|| SHR_NPC->client->NPC_class == CLASS_JEDIMASTER)
						{
							//superjump
							SHR_NPC->client->ps.SHR_forceJumpCharge = 320; //FIXME: calc this intelligently
							if (Q_irand(0, 2))
							{
								//make it a backflip
								SHR_ucmd.forwardmove = -127;
								TIMER_Set(SHR_NPC, "roamTime", -level.time);
								TIMER_Set(SHR_NPC, "strafeLeft", -level.time);
								TIMER_Set(SHR_NPC, "strafeRight", -level.time);
								TIMER_Set(SHR_NPC, "walking", -level.time);
								TIMER_Set(SHR_NPC, "moveforward", -level.time);
								TIMER_Set(SHR_NPC, "movenone", -level.time);
								TIMER_Set(SHR_NPC, "moveright", -level.time);
								TIMER_Set(SHR_NPC, "moveleft", -level.time);
								TIMER_Set(SHR_NPC, "movecenter", -level.time);
								TIMER_Set(SHR_NPC, "moveback", Q_irand(500, 1000));
								if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
								{
									Com_Printf("%s backflipping from roll-stab!\n", SHR_NPC->NPC_type);
								}
							}
							else
							{
								if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
								{
									Com_Printf("%s force-jumping over roll-stab!\n", SHR_NPC->NPC_type);
								}
							}
							TIMER_Set(SHR_NPC, "specialEvasion", 3000);
							return EVASION_FJUMP;
						}
						//normal jump
						SHR_ucmd.upmove = 127;
						if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
						{
							Com_Printf("%s jumping over roll-stab!\n", SHR_NPC->NPC_type);
						}
						TIMER_Set(SHR_NPC, "specialEvasion", 2000);
						return EVASION_JUMP;
					}
				}
			}
		}
			}
	return EVASION_NONE;
		}

#ifdef SP_GAME
extern int WPDEBUG_SaberColor(saber_colors_t saber_color);
#endif

static qboolean jedi_saber_block(void)
{
	vec3_t hitloc = { 0 }, saber_tip_old = { 0 }, saber_tip = { 0 }, top = { 0 }, bottom = { 0 }, axis_point = { 0 }, saber_point = { 0 }, dir = { 0 };
	vec3_t point_dir = { 0 }, base_dir = { 0 }, tip_dir = { 0 };
#ifdef SP_GAME
	constexpr vec3_t saber_maxs = { 4, 4, 4 };
	constexpr vec3_t saber_mins = { -4, -4, -4 };
#else
	const vec3_t saber_maxs = { 4, 4, 4 };
	const vec3_t saber_mins = { -4, -4, -4 };
#endif
	float base_dir_perc = 0.0f;
	float dist = 0.0f, best_dist = Q3_INFINITE;
	int closest_saber_num = 0, closest_blade_num = 0;

	if (!TIMER_Done(SHR_NPC, "parryReCalcTime"))
	{
		//can't do our own re-think of which parry to use yet
		return qfalse;
	}

	if (SHR_NPC->client->ps.SHR_forcePowerDebounce[FP_SABER_DEFENSE] > level.time)
	{
		//can't move the saber to another position yet
		return qfalse;
	}

	if (SHR_NPC->enemy->health <= 0 || !SHR_NPC->enemy->client)
	{
		//don't keep blocking him once he's dead (or if not a client)
		return qfalse;
	}

	for (int saberNum = 0; saberNum < MAX_SABERS; saberNum++)
	{
		for (int bladeNum = 0; bladeNum < SHR_NPC->enemy->client->SHR_saber[saberNum].numBlades; bladeNum++)
		{
#ifdef SP_GAME
			if (NPC->enemy->client->ps.saber[saberNum].type != SABER_NONE
				&& NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].length > 0)
			{
				//valid saber and this blade is on
				VectorMA(NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].muzzlePointOld,
					NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].length,
					NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].muzzleDirOld, saber_tip_old);
				VectorMA(NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].muzzlePoint,
					NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].length,
					NPC->enemy->client->ps.saber[saberNum].blade[bladeNum].muzzleDir, saber_tip);
#else
			if (NPCS.NPC->enemy->client->saber[saberNum].type != SABER_NONE
				&& Jedi_BladeLength(NPCS.NPC->enemy, saberNum, bladeNum) > 0)
			{
				//valid saber and this blade is on
				VectorMA(NPCS.NPC->enemy->client->saber[saberNum].blade[bladeNum].muzzlePointOld,
					Jedi_BladeLength(NPCS.NPC->enemy, saberNum, bladeNum),
					NPCS.NPC->enemy->client->saber[saberNum].blade[bladeNum].muzzleDirOld, saber_tip_old);
				VectorMA(NPCS.NPC->enemy->client->saber[saberNum].blade[bladeNum].muzzlePoint,
					Jedi_BladeLength(NPCS.NPC->enemy, saberNum, bladeNum),
					NPCS.NPC->enemy->client->saber[saberNum].blade[bladeNum].muzzleDir, saber_tip);
#endif

				VectorCopy(SHR_NPC->SHR_currentOrigin, top);
				top[2] = SHR_NPC->SHR_absmax[2];
				VectorCopy(SHR_NPC->SHR_currentOrigin, bottom);
				bottom[2] = SHR_NPC->SHR_absmin[2];

				dist = ShortestLineSegBewteen2LineSegs(
					SHR_NPC->enemy->client->SHR_saber[saberNum].blade[bladeNum].muzzlePoint, saber_tip, bottom, top,
					saber_point, axis_point);
				if (dist < best_dist)
				{
					best_dist = dist;
					closest_saber_num = saberNum;
					closest_blade_num = bladeNum;
				}
			}
			}
		}

	if (best_dist > SHR_NPC->SHR_maxs[0] * 5)
	{
		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
			Com_Printf(S_COLOR_RED"enemy saber dist: %4.2f\n", best_dist);
		}
		TIMER_Set(SHR_NPC, "parryTime", -1);
		return qfalse;
	}

	dist = best_dist;

	if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
	{
		Com_Printf(S_COLOR_GREEN"enemy saber dist: %4.2f\n", dist);
	}

	//now use the closest blade for my evasion check
#ifdef SP_GAME
	VectorMA(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzleDirOld, saber_tip_old);
	VectorMA(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length,
		NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].muzzleDir, saber_tip);
#else
	VectorMA(NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld,
		Jedi_BladeLength(NPCS.NPC->enemy, closest_saber_num, closest_blade_num),
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzleDirOld, saber_tip_old);
	VectorMA(NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		Jedi_BladeLength(NPCS.NPC->enemy, closest_saber_num, closest_blade_num),
		NPCS.NPC->enemy->client->saber[closest_saber_num].blade[closest_blade_num].muzzleDir, saber_tip);
#endif

	VectorCopy(SHR_NPC->SHR_currentOrigin, top);
	top[2] = SHR_NPC->SHR_absmax[2];
	VectorCopy(SHR_NPC->SHR_currentOrigin, bottom);
	bottom[2] = SHR_NPC->SHR_absmin[2];

	dist = ShortestLineSegBewteen2LineSegs(
		SHR_NPC->enemy->client->SHR_saber[closest_saber_num].blade[closest_blade_num].muzzlePoint, saber_tip, bottom, top,
		saber_point, axis_point);
	VectorSubtract(saber_point, SHR_NPC->enemy->client->SHR_saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		point_dir);
	const float point_dist = VectorLength(point_dir);

#ifdef SP_GAME
	if (NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length <= 0)
	{
		base_dir_perc = 0.5f;
	}
	else
	{
		base_dir_perc = point_dist / NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].length;
#else
	if (Jedi_BladeLength(NPCS.NPC->enemy, closest_saber_num, closest_blade_num) <= 0)
	{
		base_dir_perc = 0.5f;
	}
	else
	{
		base_dir_perc = point_dist / Jedi_BladeLength(NPCS.NPC->enemy, closest_saber_num, closest_blade_num);
#endif
	}
	VectorSubtract(SHR_NPC->enemy->client->SHR_saber[closest_saber_num].blade[closest_blade_num].muzzlePoint,
		SHR_NPC->enemy->client->SHR_saber[closest_saber_num].blade[closest_blade_num].muzzlePointOld, base_dir);
	VectorSubtract(saber_tip, saber_tip_old, tip_dir);
	VectorScale(base_dir, base_dir_perc, base_dir);
	VectorMA(base_dir, 1.0f - base_dir_perc, tip_dir, dir);
	VectorMA(saber_point, 200, dir, hitloc);

	//get the actual point of impact
	trace_t tr = { qfalse };

	SHR_Trace(&tr, saber_point, saber_mins, saber_maxs, hitloc, SHR_NPC->enemy->s.number, CONTENTS_BODY);

	if (tr.allsolid || tr.startsolid || tr.fraction >= 1.0f)
	{
		vec3_t saber_hit_point = { 0 };
		//estimate
		vec3_t dir2_me = { 0 };
		VectorSubtract(axis_point, saber_point, dir2_me);
		dist = VectorNormalize(dir2_me);

		if (DotProduct(dir, dir2_me) < 0.2f)
		{
			//saber is not swinging in my direction
			TIMER_Set(SHR_NPC, "parryTime", -1);
			return qfalse;
		}
		ShortestLineSegBewteen2LineSegs(saber_point, hitloc, bottom, top, saber_hit_point, hitloc);
	}
	else
	{
		VectorCopy(tr.endpos, hitloc);
#ifdef SP_GAME
	}

	if (d_JediAI->integer)
	{
		G_DebugLine(saber_point, hitloc, FRAMETIME,
			WPDEBUG_SaberColor(NPC->enemy->client->ps.saber[closest_saber_num].blade[closest_blade_num].color));
#endif
	}

	evasionType_t evasion_type = EVASION_NONE;

	if ((evasion_type = jedi_saber_block_go(SHR_NPC, &SHR_ucmd, hitloc, dir, NULL, dist)) != EVASION_NONE)
	{
		if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT
			|| SHR_NPC->client->NPC_class == CLASS_MANDALORIAN
			|| SHR_NPC->client->NPC_class == CLASS_JANGO
			|| SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
		{
			jedi_dodge_evasion(SHR_NPC, NULL, &tr, HL_NONE);
		}
		else
		{
			//did some sort of evasion
			if (evasion_type != EVASION_DODGE)
			{
				//(not dodge)
				if (!SHR_NPC->client->ps.saberInFlight)
				{
					//make sure saber is on
					SHR_ActivateSaber(SHR_NPC);
				}

				//debounce our parry recalc time
				const int parry_re_calc_time = Jedi_ReCalcParryTime(SHR_NPC, evasion_type);

				TIMER_Set(SHR_NPC, "parryReCalcTime", Q_irand(0, parry_re_calc_time));

				if (SHR_CVAR(d_JediAI).integer)
				{
					SHR_Printf("Keep parry choice until: %d\n", level.time + parry_re_calc_time);
				}

				//determine how long to hold this anim
				if (TIMER_Done(SHR_NPC, "parryTime"))
				{
#ifdef SP_GAME
					if (g_SerenityJediEngineMode->integer == 2)
					{
#else
					if (jedi_engine_mode == 2)
					{
#endif
						TIMER_Set(SHR_NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
					}
					else
					{
						if (SHR_NPC->client->NPC_class == CLASS_TAVION
							|| SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER
							|| SHR_NPC->client->NPC_class == CLASS_ALORA)
						{
							TIMER_Set(SHR_NPC, "parryTime", Q_irand(parry_re_calc_time / 2, parry_re_calc_time * 1.5));
						}
						else
						{
							//others hold it longer
							TIMER_Set(SHR_NPC, "parryTime", Q_irand(1, 2) * parry_re_calc_time);
						}
					}
					}
				}
			else
			{
				//dodged
				int dodge_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
				if (SHR_NPCInfo->rank > RANK_LT_JG &&
					(SHR_NPC->client->NPC_class != CLASS_DESANN &&
						SHR_NPC->client->NPC_class != CLASS_VADER))
				{
					//higher-level guys can dodge faster
					dodge_time -= 200;
				}
				TIMER_Set(SHR_NPC, "parryReCalcTime", dodge_time);
				TIMER_Set(SHR_NPC, "parryTime", dodge_time);
			}
			}
		}
	if (evasion_type != EVASION_DUCK_PARRY
		&& evasion_type != EVASION_JUMP_PARRY
		&& evasion_type != EVASION_JUMP
		&& evasion_type != EVASION_DUCK
		&& evasion_type != EVASION_FJUMP
#ifdef SP_GAME
		&& WP_ForcePowerUsable(NPC, FP_LEVITATION, 0))
	{
#else
		&& WP_ForcePowerUsable(NPCS.NPC, FP_LEVITATION))
	{
#endif
		if (jedi_check_evade_special_attacks() != EVASION_NONE)
		{
			//got a new evasion!
			//see if it's okay to jump
			jedi_check_jump_evasion_safety(&SHR_ucmd, evasion_type);
		}
	}
	return qtrue;
	}

qboolean jedi_evasion_roll(gentity_t * ai_ent)
{
	if (ai_ent->enemy->client
		&& ai_ent->enemy->s.weapon == WP_SABER
		&& ai_ent->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}
	if (ai_ent->client->ps.saberEventFlags & SEF_LOCK_WON && ai_ent->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	if (ai_ent->npc_roll_time >= level.time)
	{
		// Already in a roll...
		ai_ent->npc_roll_start = qfalse;
		return qfalse;
	}

	// Init...
	ai_ent->npc_roll_direction = EVASION_ROLL_DIR_NONE;
	ai_ent->npc_roll_start = qfalse;

	qboolean can_roll_back = qfalse;
	qboolean can_roll_left = qfalse;
	qboolean can_roll_right = qfalse;

	trace_t tr = { qfalse };
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 }, start = { 0 }, end = { 0 };
	AngleVectors(ai_ent->SHR_currentAngles, fwd, right, up);

	VectorSet(start, ai_ent->SHR_currentOrigin[0], ai_ent->SHR_currentOrigin[1], ai_ent->SHR_currentOrigin[2] + 24.0);
	VectorMA(start, -128, fwd, end);
	SHR_Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID);

	if (tr.fraction == 1.0 && !npc_check_fall_position_ok(ai_ent, end))
	{
		// We can roll back...
		can_roll_back = qtrue;
	}

	VectorMA(start, -128, right, end);
	SHR_Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID);

	if (tr.fraction == 1.0 && !npc_check_fall_position_ok(ai_ent, end))
	{
		// We can roll back...
		can_roll_left = qtrue;
	}

	VectorMA(start, 128, right, end);
	SHR_Trace(&tr, start, NULL, NULL, end, ai_ent->s.number, MASK_NPCSOLID);

	if (tr.fraction == 1.0 && !npc_check_fall_position_ok(ai_ent, end))
	{
		// We can roll back...
		can_roll_right = qtrue;
	}

	if (can_roll_back && can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 2);

		switch (choice)
		{
		case 2:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_left)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_back && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
			break;
		}

		return qtrue;
	}
	if (can_roll_left && can_roll_right)
	{
		const int choice = Q_irand(0, 1);

		switch (choice)
		{
		case 1:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
			break;
		default:
			ai_ent->npc_roll_time = level.time + 5000;
			ai_ent->npc_roll_start = qtrue;
			ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
			break;
		}

		return qtrue;
	}

	if (can_roll_left)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_LEFT;
		return qtrue;
	}
	if (can_roll_right)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_RIGHT;
		return qtrue;
	}
	if (can_roll_back)
	{
		ai_ent->npc_roll_time = level.time + 5000;
		ai_ent->npc_roll_start = qtrue;
		ai_ent->npc_roll_direction = EVASION_ROLL_DIR_BACK;
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
Jedi_EvasionSaber

defend if other is using saber and attacking me!
-------------------------
*/
static void Jedi_EvasionSaber(vec3_t enemy_movedir, const float enemy_dist, vec3_t enemy_dir)
{
	vec3_t dir_enemy2_me = { 0 };
	int evasion_chance = 30; //only step aside 30% if he's moving at me but not attacking
	qboolean enemy_attacking = qfalse;
	qboolean throwing_saber = qfalse;
	qboolean shooting_lightning = qfalse;

	if (!SHR_NPC->enemy->client)
	{
		return;
	}
	if (SHR_NPC->enemy->client
		&& SHR_NPC->enemy->s.weapon == WP_SABER
		&& SHR_NPC->enemy->client->ps.saberLockTime > level.time)
	{
		//don't try to block/evade an enemy who is in a saberLock
		return;
	}
	if (SHR_NPC->client->ps.saberEventFlags & SEF_LOCK_WON
		&& SHR_NPC->enemy->painDebounceTime > level.time)
	{
		//pressing the advantage of winning a saber lock
		return;
	}

	if (SHR_NPC->enemy->client->ps.saberInFlight && !TIMER_Done(SHR_NPC, "taunting"))
	{
		//if he's throwing his saber, stop taunting
		TIMER_Set(SHR_NPC, "taunting", -level.time);
		if (!SHR_NPC->client->ps.saberInFlight)
		{
			SHR_ActivateSaber(SHR_NPC);
		}
	}

	if (TIMER_Done(SHR_NPC, "parryTime"))
	{
		if (SHR_NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			//wasn't blocked myself
			SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (SHR_NPC->enemy->client->ps.weaponTime && SHR_NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
#ifdef SP_GAME
		if ((!NPC->client->ps.saberInFlight || NPC->client->ps.dualSabers && NPC->client->ps.saber[1].Active()) &&
			jedi_saber_block())
		{
#else
		if ((!NPCS.NPC->client->ps.saberInFlight || (NPCS.NPC->client->saber[1].model[0] != 0) && (NPCS.NPC->client->ps.saberHolstered == 0)) &&
			jedi_saber_block())
		{
#endif
			return;
		}
		}
	else if (jedi_check_evade_special_attacks() != EVASION_NONE)
	{
		return;
	}

	VectorSubtract(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, dir_enemy2_me);
	VectorNormalize(dir_enemy2_me);

	if (SHR_NPC->enemy->client->ps.weaponTime && SHR_NPC->enemy->client->ps.weaponstate == WEAPON_FIRING)
	{
		//enemy is attacking
		enemy_attacking = qtrue;
		evasion_chance = 90;
	}

	if (SHR_NPC->enemy->client->ps.SHR_forcePowersActive & 1 << FP_LIGHTNING
		|| SHR_NPC->enemy->client->ps.SHR_forcePowersActive & 1 << FP_LIGHTNING_STRIKE)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		shooting_lightning = qtrue;
		evasion_chance = 50;
	}

	if (SHR_NPC->enemy->client->ps.saberInFlight
		&& SHR_NPC->enemy->client->ps.saberEntityNum != ENTITYNUM_NONE
		&& SHR_NPC->enemy->client->ps.saberEntityState != SES_RETURNING)
	{
		//enemy is shooting lightning
		enemy_attacking = qtrue;
		throwing_saber = qtrue;
	}

	//FIXME: this needs to take skill and rank(reborn type) into account much more
	if (Q_irand(0, 100) < evasion_chance)
	{
		//check to see if he's coming at me
		float facing_amt = 0.0f;
		if (VectorCompare(enemy_movedir, vec3_origin) || shooting_lightning || throwing_saber)
		{
			//he's not moving (or he's using a ranged attack), see if he's facing me
			vec3_t enemy_fwd = { 0 };
			AngleVectors(SHR_NPC->enemy->client->ps.viewangles, enemy_fwd, NULL, NULL);
			facing_amt = DotProduct(enemy_fwd, dir_enemy2_me);
		}
		else
		{
			//he's moving
			facing_amt = DotProduct(enemy_movedir, dir_enemy2_me);
		}

#ifdef SP_GAME
		if (Q_flrand(0.25, 1) < facing_amt)
		{
#else
		if (flrand(0.25, 1) < facing_amt)
		{
#endif
			//coming at/facing me!
			int which_defense = 0;

			if (SHR_NPC->client->ps.weaponTime
				|| SHR_NPC->client->ps.saberInFlight
				|| (SHR_NPC->client->NPC_class == CLASS_BOBAFETT || SHR_NPC->client->NPC_class == CLASS_MANDALORIAN || SHR_NPC->client->NPC_class == CLASS_JANGO || SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
				|| SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPC->s.weapon != WP_SABER
				|| SHR_NPC->client->NPC_class == CLASS_CALONORD && SHR_NPC->s.weapon != WP_SABER
				|| SHR_NPC->client->NPC_class == CLASS_GROGU && SHR_NPC->s.weapon != WP_SABER
				|| SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				//I'm attacking or recovering from a parry, can only try to strafe/jump right now
				if (Q_irand(0, 10) < SHR_NPCInfo->stats.aggression)
				{
					return;
				}
				which_defense = 100;
			}
			else
			{
				if (shooting_lightning)
				{
					//check for lightning attack
					//only valid defense is strafe and/or jump
					which_defense = 100;
					if (SHR_NPC->s.weapon == WP_SABER)
					{
						jedi_saber_block();
					}
					else
					{
						//already chose one
					}
				}
				else if (throwing_saber)
				{
					//he's thrown his saber!  See if it's coming at me
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };
					const gentity_t* saber = &g_entities[SHR_SaberNum(SHR_NPC->enemy->client)];
					VectorSubtract(SHR_NPC->SHR_currentOrigin, saber->SHR_currentOrigin, saber_dir2_me);
					const float saber_dist = VectorNormalize(saber_dir2_me);
					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);
					if (!Q_irand(0, 3))
					{
						jedi_aggression(SHR_NPC, 1);
					}
					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5)
					{
						//it's heading towards me
						if (saber_dist < 100)
						{
							//it's close
							which_defense = Q_irand(3, 6);
						}
						else if (saber_dist < 200)
						{
							//got some time, yet, try pushing
							which_defense = Q_irand(0, 8);
						}
					}
				}
				if (which_defense)
				{
					if (SHR_NPC->s.weapon == WP_SABER)
					{
						jedi_saber_block();
					}
					else
					{
						jedi_evasion_roll(SHR_NPC);
					}
				}
				else if (enemy_dist > 80 || !enemy_attacking)
				{
					//he's pretty far, or not swinging, just strafe
					if (VectorCompare(enemy_movedir, vec3_origin))
					{
						//if he's not moving, not swinging and far enough away, no evasion necc.
						return;
					}
					if (Q_irand(0, 10) < SHR_NPCInfo->stats.aggression)
					{
						return;
					}
					which_defense = 100;
				}
				else
				{
					//he's getting close and swinging at me
					vec3_t fwd = { 0 };
					//see if I'm facing him
					AngleVectors(SHR_NPC->client->ps.viewangles, fwd, NULL, NULL);
					if (DotProduct(enemy_dir, fwd) < 0.5)
					{
						//I'm not really facing him, best option is to strafe
						which_defense = Q_irand(5, 16);
					}
					else if (enemy_dist < 56)
					{
						//he's very close, maybe we should be more inclined to block or throw
						which_defense = Q_irand(Q_min(SHR_NPCInfo->stats.aggression, 24), 24);
					}
					else
					{
						which_defense = Q_irand(2, 16);
					}
				}
			}

			if (which_defense >= 4 && which_defense <= 12)
			{
				//would try to block
				if (SHR_NPC->client->ps.saberInFlight)
				{
					//can't, saber in not in hand, so fall back to strafe/jump
					which_defense = 100;
				}
			}

			switch (which_defense)
			{
			case 0:
			case 1:
			case 2:
			case 3:
				if (jedi_decide_kick())
				{
					if (g_pick_auto_multi_kick(SHR_NPC, qfalse, qtrue) != LS_NONE
						|| (G_CanKickEntity(SHR_NPC, SHR_NPC->enemy) &&
							G_PickAutoKick(SHR_NPC, SHR_NPC->enemy, qtrue) != LS_NONE))
					{
						TIMER_Set(SHR_NPC, "kickDebounce", Q_irand(8000, 15000));
					}
				}
				else if ((SHR_NPCInfo->rank == RANK_ENSIGN || SHR_NPCInfo->rank > RANK_LT_JG) && TIMER_Done(SHR_NPC, "parryTime"))
				{
#ifdef SP_GAME
					if (g_SerenityJediEngineMode->integer)
					{
						if (NPC->client->NPC_class == CLASS_GALEN
							&& (NPC->s.weapon == WP_MELEE || NPC->s.weapon == WP_NONE || NPC->s.weapon == WP_SABER &&
								!NPC->client->ps.SaberActive())
							&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
						{
							ForceRepulse(NPC, qfalse);
						}
						else
						{
							ForceThrow_MD(NPC, qfalse);
						}
					}
					else
					{
						ForceThrow_JKA(NPC, qfalse);
					}
#else
					// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
					ForceThrow(NPCS.NPC, qfalse);
#endif
				}
				else if (!jedi_saber_block())
				{
					jedi_evasion_roll(SHR_NPC);
				}
				break;
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
				if (SHR_NPC->s.weapon == WP_SABER)
				{
					jedi_saber_block();
				}
				else
				{
					jedi_evasion_roll(SHR_NPC);
				}
				break;
			default:
				if (!Q_irand(0, 5) || !Jedi_Strafe(300, 1000, 0, 1000, qfalse))
				{
					if (shooting_lightning || throwing_saber || enemy_dist < 80)
					{
						if (shooting_lightning || !Q_irand(0, 2) && SHR_NPCInfo->stats.aggression < 4 && TIMER_Done(
							SHR_NPC, "parryTime"))
						{
							if ((SHR_NPCInfo->rank == RANK_ENSIGN || SHR_NPCInfo->rank > RANK_LT_JG) && !shooting_lightning &&
								Q_irand(0, 2))
							{
#ifdef SP_GAME
								if (g_SerenityJediEngineMode->integer)
								{
									if (NPC->client->NPC_class == CLASS_GALEN
										&& (NPC->s.weapon == WP_MELEE || NPC->s.weapon == WP_NONE || NPC->s.weapon ==
											WP_SABER && !NPC->client->ps.SaberActive())
										&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
									{
										ForceRepulse(NPC, qfalse);
									}
									else
									{
										ForceThrow_MD(NPC, qfalse);
									}
								}
								else
								{
									ForceThrow_JKA(NPC, qfalse);
								}
#else
								// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
								ForceThrow(NPCS.NPC, qfalse);
#endif
							}
							else if ((SHR_NPCInfo->rank == RANK_CREWMAN || SHR_NPCInfo->rank > RANK_LT_JG)
								&& !(SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
								&& SHR_NPC->client->ps.SHR_forceRageRecoveryTime < level.time
								&& !(SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_RAGE)
								&& !PM_InKnockDown(&SHR_NPC->client->ps) && SHR_NPC->client->NPC_class != CLASS_GUARD)
							{
								if (SHR_NPC->s.weapon != WP_SABER)
								{
									//i dont have a saber can only try to jump right now
									SHR_NPC->client->ps.SHR_forceJumpCharge = 480;
									TIMER_Set(SHR_NPC, "jumpChaseDebounce", Q_irand(10000, 15000));

									if (Q_irand(0, 2))
									{
										SHR_ucmd.forwardmove = 127;
										VectorClear(SHR_NPC->client->ps.moveDir);
									}
									else
									{
										SHR_ucmd.forwardmove = -127;
										VectorClear(SHR_NPC->client->ps.moveDir);
									}
								}
								else
								{
									if (SHR_NPC->s.weapon == WP_SABER)
									{
										jedi_saber_block();
									}
									else
									{
										jedi_evasion_roll(SHR_NPC);
									}
								}
							}
							else
							{
								if (!jedi_saber_block())
								{
									jedi_evasion_roll(SHR_NPC);
								}
							}
						}
						else if (enemy_attacking && SHR_NPC->s.weapon == WP_SABER)
						{
							jedi_saber_block();
						}
						else
						{
							jedi_evasion_roll(SHR_NPC);
						}
					}
					else if (!jedi_saber_block())
					{
						jedi_evasion_roll(SHR_NPC);
					}
				}
				else if (!jedi_saber_block())
				{
					jedi_evasion_roll(SHR_NPC);
				}
				else
				{
					//strafed
					if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer)
					{
						SHR_Printf("def strafe\n");
					}
					if (!(SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
						&& SHR_NPC->client->ps.SHR_forceRageRecoveryTime < level.time
						&& !(SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_RAGE)
						&& (SHR_NPCInfo->rank == RANK_CREWMAN || SHR_NPCInfo->rank > RANK_LT_JG)
						&& !PM_InKnockDown(&SHR_NPC->client->ps) && SHR_NPC->client->NPC_class != CLASS_GUARD
						&& !Q_irand(0, 5))
					{
						if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT || SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
							SHR_NPC->client->NPC_class == CLASS_JANGO || SHR_NPC->client->NPC_class == CLASS_JANGODUAL
							|| SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPC->s.weapon != WP_SABER
							|| SHR_NPC->client->NPC_class == CLASS_CALONORD && SHR_NPC->s.weapon != WP_SABER
							|| SHR_NPC->client->NPC_class == CLASS_GROGU && SHR_NPC->s.weapon != WP_SABER
							|| SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
						{
							SHR_NPC->client->ps.SHR_forceJumpCharge = 280;
						}
						else
						{
							if (SHR_NPC->s.weapon == WP_SABER)
							{
								jedi_saber_block();
							}
							else
							{
								if (SHR_NPC->client->NPC_class == CLASS_GUARD)
								{
									SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
								}
								else
								{
									SHR_NPC->client->ps.SHR_forceJumpCharge = 320;
								}
							}
						}
						TIMER_Set(SHR_NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
					}
					else if (!jedi_saber_block())
					{
						jedi_evasion_roll(SHR_NPC);
					}
				}
				break;
			}
			TIMER_Set(SHR_NPC, "walking", -level.time);
			TIMER_Set(SHR_NPC, "taunting", -level.time);
		}
		}
	}

/*
==========================================================================================
INTERNAL AI ROUTINES
==========================================================================================
*/
#ifdef SP_GAME
gentity_t* jedi_find_enemy_in_cone(const gentity_t * self, gentity_t * fallback, const float minDot)
{
#else
static gentity_t* jedi_find_enemy_in_cone(const gentity_t * self, gentity_t * fallback, const float minDot)
{
#endif
	// --- Early out: no client, no viewangles, no cone ---
	if (!self || !self->client)
	{
		return fallback;
	}

	// --- Forward direction ---
	vec3_t forward = { 0 };
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);

	// --- Search bounds (1024 radius cube) ---
#ifdef SP_GAME
	vec3_t mins{};
	vec3_t maxs{};
#else
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
#endif

	for (int i = 0; i < 3; i++)
	{
		mins[i] = self->SHR_currentOrigin[i] - 1024.0f;
		maxs[i] = self->SHR_currentOrigin[i] + 1024.0f;
	}

	// --- Large array moved static to avoid stack bloat ---
#ifdef SP_GAME
	static gentity_t* entity_list[MAX_GENTITIES];

	const int numListed = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#else
	static int entity_list[MAX_GENTITIES];

	const int numListed = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#endif

	// Track best enemy found
	gentity_t* bestEnemy = fallback;
	float bestDist = Q3_INFINITE;

	// --- Iterate through all entities in the box ---
	for (int e = 0; e < numListed; e++)
	{
#ifdef SP_GAME
		gentity_t* check = entity_list[e];
#else
		gentity_t* check = &g_entities[entity_list[e]];
#endif

		if (!check)
		{
			continue;
		}
		if (check == self)
		{
			continue;
		}
		if (check->inuse == qfalse)
		{
			continue;
		}
		if (!check->client)
		{
			continue;
		}
		if (check->client->playerTeam != self->client->enemyTeam)
		{
			continue;
		}
		if (check->health <= 0)
		{
			continue;
		}

		// --- PVS check ---
		// (2026-12-21: out of the PVS is out of sight, as in the original; the smart AI made a
		// suspicious sight event here each frame, owned by that unseen enemy, and allies took him as their enemy)
		if (SHR_InPVS(check->SHR_currentOrigin, self->SHR_currentOrigin) == qfalse)
		{
			continue;
		}

		// --- Direction + distance ---
		vec3_t dir = { 0 };
		VectorSubtract(check->SHR_currentOrigin, self->SHR_currentOrigin, dir);
		const float dist = VectorNormalize(dir);

		// --- Cone check ---
		if (DotProduct(dir, forward) < minDot)
		{
			continue;
		}

		// --- Line of sight check ---
		trace_t tr = { qfalse };
		SHR_Trace(&tr,
			self->SHR_currentOrigin,
			vec3_origin,
			vec3_origin,
			check->SHR_currentOrigin,
			self->s.number,
			MASK_SHOT);

		if (tr.fraction < 1.0f && tr.entityNum != check->s.number)
		{
			continue;
		}

		// --- Closest enemy wins ---
		if (dist < bestDist)
		{
			bestDist = dist;
			bestEnemy = check;
		}
	}

	return bestEnemy;
}

#ifdef SP_GAME
void jedi_set_enemy_info(vec3_t enemy_dest, vec3_t enemy_dir, float* enemy_dist, vec3_t enemy_movedir,
	float* enemy_movespeed, const int prediction)
{
#else
// SP's ps.SaberLengthMax(): how far the longest blade he owns reaches, 0 for who has no saber. In MP every NPC without one
// carries Kyle's in his client: gunners and fist fighters took themselves to be 38 units nearer to their enemy than SP's do,
// so they backed off and dodged too early.
static float Jedi_SaberLengthMax(const gentity_t * self)
{
	float longest = 0.0f;

	if (!(self->client->ps.stats[STAT_WEAPONS] & 1 << WP_SABER) && !Q_stricmp(self->client->saber[0].name, DEFAULT_SABER))
	{
		return 0.0f;
	}
	for (int s = 0; s < MAX_SABERS; s++)
	{
		const saberInfo_t* saber = &self->client->saber[s];

		for (int b = 0; saber->model[0] && b < saber->numBlades; b++)
		{
			if (saber->blade[b].lengthMax > longest)
			{
				longest = saber->blade[b].lengthMax;
			}
		}
	}
	return longest;
}

static void jedi_set_enemy_info(vec3_t enemy_dest, vec3_t enemy_dir, float* enemy_dist, vec3_t enemy_movedir,
	float* enemy_movespeed, const int prediction)
{
#endif
	if (!SHR_NPC || !SHR_NPC->enemy)
	{
		//no valid enemy
		return;
	}
	if (!SHR_NPC->enemy->client)
	{
		VectorClear(enemy_movedir);
		*enemy_movespeed = 0;
		VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, enemy_dest);
		enemy_dest[2] += SHR_NPC->enemy->SHR_mins[2] + 24; //get it's origin to a height I can work with
		VectorSubtract(enemy_dest, SHR_NPC->SHR_currentOrigin, enemy_dir);
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		*enemy_dist = VectorNormalize(enemy_dir); // - (NPC->client->ps.saberLengthMax + NPC->maxs[0]*1.5 + 16);
	}
	else
	{
		//see where enemy is headed
		VectorCopy(SHR_NPC->enemy->client->ps.velocity, enemy_movedir);
		*enemy_movespeed = VectorNormalize(enemy_movedir);
		//figure out where he'll be, say, 3 frames from now
		VectorMA(SHR_NPC->enemy->SHR_currentOrigin, *enemy_movespeed * 0.001 * prediction, enemy_movedir, enemy_dest);
		//figure out what dir the enemy's estimated position is from me and how far from the tip of my saber he is
		VectorSubtract(enemy_dest, SHR_NPC->SHR_currentOrigin, enemy_dir); //SHR_NPC->client->renderInfo.muzzlePoint
#ifdef SP_GAME
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		// 2026-11-11 (DH, video: NPC vs NPC saber swings stopped just short of each other): mode 2 leaves out the extra
		// 16 units, so saber NPCs keep a little closer (they back off below this distance) and only swing once in reach
		* enemy_dist = VectorNormalize(enemy_dir) - (NPC->client->ps.SaberLengthMax() + NPC->maxs[0] * 1.5
			+ (g_SerenityJediEngineMode->integer == 2 ? 0 : 16));
#else
		//FIXME: enemy_dist calc needs to include all blade lengths, and include distance from hand to start of blade....
		// 2026-11-11 (DH, video: NPC vs NPC saber swings stopped just short of each other): the extra 16 units are left
		// out, so saber NPCs keep a little closer (they back off below this distance) and only swing once in reach
		* enemy_dist = VectorNormalize(enemy_dir) - (Jedi_SaberLengthMax(NPCS.NPC) + NPCS.NPC->r.maxs[0] * 1.5);
		// MP's player is 8 units to each side, SP's 16: who touches him here stands nearer than anybody can in SP. That
		// counts as SP's touch, else a gunner who pushes against him takes him to be within his reach and stands still
		if (NPCS.NPC->enemy->s.number < MAX_CLIENTS)
		{
			const float touch = 16.0f + NPCS.NPC->r.maxs[0];
			const float apart = Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin);

			if (apart < touch)
			{
				*enemy_dist += touch - apart;
			}
		}
#endif
	}
	//init this to false
	enemy_in_striking_range = qfalse;
	if (*enemy_dist <= 0.0f)
	{
		enemy_in_striking_range = qtrue;
	}
	else
	{
		//if he's too far away, see if he's at least facing us or coming towards us
		if (*enemy_dist <= 32.0f)
		{
			//has to be facing us
			vec3_t e_angles = { 0, SHR_NPC->SHR_currentAngles[YAW], 0 };
			if (SHR_InFOVSpot(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, e_angles, 30, 90))
			{
				//in striking range
				enemy_in_striking_range = qtrue;
			}
		}
		if (*enemy_dist >= 64.0f)
		{
			//we have to be approaching each other
			float v_dot = 0.0f;

			if (!VectorCompare(SHR_NPC->client->ps.velocity, vec3_origin))
			{
				//I am moving, see if I'm moving toward the enemy
				vec3_t e_dir = { 0 };
				VectorSubtract(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, e_dir);
				VectorNormalize(e_dir);
				v_dot = DotProduct(e_dir, SHR_NPC->client->ps.velocity);
			}
			else if (SHR_NPC->enemy->client && !VectorCompare(SHR_NPC->enemy->client->ps.velocity, vec3_origin))
			{
				//I'm not moving, but the enemy is, see if he's moving towards me
				vec3_t me_dir = { 0 };
				VectorSubtract(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, me_dir);
				VectorNormalize(me_dir);
				v_dot = DotProduct(me_dir, SHR_NPC->enemy->client->ps.velocity);
			}
			else
			{
				//neither of us is moving, below check will fail, so just return
				return;
			}
			if (v_dot >= *enemy_dist)
			{
				//moving towards each other
				enemy_in_striking_range = qtrue;
			}
		}
	}
}

void NPC_EvasionSaber(void)
{
	if (SHR_ucmd.upmove <= 0 //not jumping
		&& (!SHR_ucmd.upmove || !SHR_ucmd.rightmove)) //either just ducking or just strafing (i.e.: not rolling
	{
		//see if we need to avoid their saber
		vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
		float enemy_dist = 0.0f, enemy_movespeed = 0.0f;
		//set enemy
		jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
}

#ifdef SP_GAME
extern float WP_SpeedOfMissileForWeapon(int wp, qboolean alt_fire);
#endif

// ============================================================================
// Jedi_FaceEnemy
//
// Updates desired yaw/pitch to face the enemy. Modernized to eliminate
// uninitialized 'angles' (MSVC C6001), add safety checks, explicit qboolean
// usage, and debug prints instead of asserts.
// ============================================================================
static void Jedi_FaceEnemy(const qboolean do_pitch)
{
#ifdef SP_GAME
	vec3_t enemy_eyes = { 0 }, eyes = { 0 }, angles = { 0 };

	// Basic guards
	if (!NPC || !NPC->client || !NPC->enemy || !NPC->enemy->client || !NPCInfo)
	{
		return;
	}

	// If gripping / grasping strongly, keep current view
	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRIP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		NPCInfo->desiredPitch = NPC->client->ps.viewangles[PITCH];
		NPCInfo->desiredYaw = NPC->client->ps.viewangles[YAW];
		return;
	}

	if ((NPC->client->ps.forcePowersActive & (1 << FP_GRASP)) &&
		NPC->client->ps.forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
#else
	vec3_t enemy_eyes = { 0 };
	vec3_t eyes = { 0 };
	vec3_t angles = { 0 };

	// ----------------------------------------------------------------------
	// Safety: validate NPC and enemy
	// ----------------------------------------------------------------------
	if (NPCS.NPC == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC == NULL\n");
		return;
	}

	if (NPCS.NPC->enemy == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC->enemy == NULL\n");
		return;
	}

	if (NPCS.NPC->client == NULL)
	{
		Com_Printf("Jedi_FaceEnemy ERROR: NPCS.NPC->client == NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Initialize angles to current facing (fixes MSVC C6001)
	// ----------------------------------------------------------------------
	VectorCopy(NPCS.NPC->client->ps.viewangles, angles);

	// ----------------------------------------------------------------------
	// Grip override: freeze facing direction
	// ----------------------------------------------------------------------
	if ((NPCS.NPC->client->ps.fd.forcePowersActive & (1 << FP_GRIP)) &&
		NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
#endif
		SHR_NPCInfo->desiredPitch = SHR_NPC->client->ps.viewangles[PITCH];
		SHR_NPCInfo->desiredYaw = SHR_NPC->client->ps.viewangles[YAW];
		return;
	}

	// Get eye positions
	CalcEntitySpot(SHR_NPC, SPOT_HEAD, eyes);
	CalcEntitySpot(SHR_NPC->enemy, SPOT_HEAD, enemy_eyes);
#ifndef SP_GAME
	if (NPCS.NPC->enemy->client && !NPCS.NPC->enemy->NPC)
	{
		G_PosedEyePoint(NPCS.NPC->enemy, enemy_eyes); // (as SP: a player's eyes, not the middle of his body)
	}
#endif

#ifdef SP_GAME
	// Default: face towards enemy
	GetAnglesForDirection(eyes, enemy_eyes, angles);

	// Boba / Mando style leading
	if ((NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPC->client->NPC_class == CLASS_MANDALORIAN ||
		NPC->client->NPC_class == CLASS_JANGO ||
		NPC->client->NPC_class == CLASS_JANGODUAL) &&
		TIMER_Done(NPC, "flameTime") &&
		NPC->s.weapon != WP_NONE &&
		NPC->s.weapon != WP_DISRUPTOR &&
		NPC->s.weapon != WP_SABER && // ? added
		(NPC->s.weapon != WP_ROCKET_LAUNCHER || !(NPCInfo->scriptFlags & SCF_ALT_FIRE)) &&
		NPC->s.weapon != WP_THERMAL &&
		NPC->s.weapon != WP_TRIP_MINE &&
		NPC->s.weapon != WP_DET_PACK &&
		NPC->s.weapon != WP_STUN_BATON &&
		NPC->s.weapon != WP_MELEE)
	{
#else
	// ----------------------------------------------------------------------
	// Boba/Mando leading logic
	// ----------------------------------------------------------------------
	if ((NPCS.NPC->client->NPC_class == CLASS_BOBAFETT ||
		NPCS.NPC->client->NPC_class == CLASS_MANDALORIAN ||
		NPCS.NPC->client->NPC_class == CLASS_JANGO || // (2026-12-25, as SP)
		NPCS.NPC->client->NPC_class == CLASS_JANGODUAL ||
		NPCS.NPC->client->pers.botclass == BCLASS_BOBAFETT ||
		NPCS.NPC->client->pers.botclass == BCLASS_MANDOLORIAN1 ||
		NPCS.NPC->client->pers.botclass == BCLASS_MANDOLORIAN2) &&
		TIMER_Done(NPCS.NPC, "flameTime") == qtrue &&
		NPCS.NPC->s.weapon != WP_NONE &&
		NPCS.NPC->s.weapon != WP_DISRUPTOR &&
		(NPCS.NPC->s.weapon != WP_ROCKET_LAUNCHER ||
			!(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)) &&
		NPCS.NPC->s.weapon != WP_THERMAL &&
		NPCS.NPC->s.weapon != WP_TRIP_MINE &&
		NPCS.NPC->s.weapon != WP_DET_PACK &&
		NPCS.NPC->s.weapon != WP_STUN_BATON &&
		NPCS.NPC->s.weapon != WP_MELEE)
	{
#endif
		// Lead target when injured
		// (2026-12-26: only a target with a client has a speed to lead by; a turret has none, that crashed the game)
		if (SHR_NPC->health < SHR_MAXHEALTH(SHR_NPC) * 0.5f && SHR_NPC->enemy->client)
		{
			const float missile_speed = WP_SpeedOfMissileForWeapon(
				SHR_NPC->s.weapon,
				(qboolean)(SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE));

			if (missile_speed > 0.0f)
			{
				float e_dist = Distance(eyes, enemy_eyes);
				e_dist /= missile_speed; // time to reach target

#ifdef SP_GAME
				VectorMA(enemy_eyes,
					e_dist * Q_flrand(0.95f, 1.25f),
					NPC->enemy->client->ps.velocity,
					enemy_eyes);
#else
				VectorMA(enemy_eyes,
					e_dist * flrand(0.95f, 1.25f),
					NPCS.NPC->enemy->client->ps.velocity,
					enemy_eyes);
			}
		}
	}

	// ----------------------------------------------------------------------
	// Determine facing direction based on animation state
	// ----------------------------------------------------------------------
	if (!NPCS.NPC->client->ps.saberInFlight &&
		(NPCS.NPC->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
			NPCS.NPC->client->ps.legsAnim == BOTH_A2_STABBACK1B ||
			NPCS.NPC->client->ps.legsAnim == BOTH_CROUCHATTACKBACK1 ||
			NPCS.NPC->client->ps.legsAnim == BOTH_ATTACK_BACK))
	{
		// Point away
		GetAnglesForDirection(enemy_eyes, eyes, angles);
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_R)
	{
		// keep enemy to right (fallback angles already initialized)
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_L)
	{
		// keep enemy to left (fallback angles already initialized)
	}
	else if (NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_RL ||
		NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_BF ||
		NPCS.NPC->client->ps.legsAnim == BOTH_A7_KICK_S)
	{
		// ??? (fallback angles already initialized)
	}
	else
	{
#endif

		// Recompute angles with lead
		GetAnglesForDirection(eyes, enemy_eyes, angles);
#ifdef SP_GAME
	}
	}
	}

	// Special facing rules for certain saber moves
	if (!NPC->client->ps.saberInFlight &&
		(NPC->client->ps.legsAnim == BOTH_A2_STABBACK1 ||
			NPC->client->ps.legsAnim == BOTH_CROUCHATTACKBACK1 ||
			NPC->client->ps.legsAnim == BOTH_ATTACK_BACK ||
			NPC->client->ps.legsAnim == BOTH_A7_KICK_B ||
			(NPC->client->ps.legsAnim == BOTH_SWEEP_KICK || NPC->client->ps.legsAnim == BOTH_SWEEP_KICK_GALEN)))
	{
		// Point away from enemy
		GetAnglesForDirection(enemy_eyes, eyes, angles);
#endif
	}

	// Apply yaw
	SHR_NPCInfo->desiredYaw = AngleNormalize360(angles[YAW]);

	// Apply pitch if requested
	if (do_pitch)
	{
		SHR_NPCInfo->desiredPitch = AngleNormalize360(angles[PITCH]);

		if (SHR_NPC->client->ps.saberInFlight)
		{
#ifdef SP_GAME
			NPCInfo->desiredPitch = AngleNormalize360(NPCInfo->desiredPitch + 10.0f);
#else
			NPCS.NPCInfo->desiredPitch += 10.0f;
#endif
		}
	}
}

static void jedi_debounce_direction_changes(void)
{
	if (SHR_ucmd.forwardmove > 0)
	{
		if (!TIMER_Done(SHR_NPC, "moveback") || !TIMER_Done(SHR_NPC, "movenone"))
		{
			SHR_ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (SHR_ucmd.rightmove > 0)
			{
				SHR_ucmd.rightmove = 127;
			}
			else if (SHR_ucmd.rightmove < 0)
			{
				SHR_ucmd.rightmove = -127;
			}
			VectorClear(SHR_NPC->client->ps.moveDir);
			TIMER_Set(SHR_NPC, "moveback", -level.time);
			if (TIMER_Done(SHR_NPC, "movenone"))
			{
				TIMER_Set(SHR_NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(SHR_NPC, "moveforward"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(SHR_NPC, "lastmoveforward"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(SHR_NPC, "moveforward", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(SHR_NPC, "lastmoveforward", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
			//if being forced to move forward, do a full-speed moveforward
			SHR_ucmd.forwardmove = 127;
			VectorClear(SHR_NPC->client->ps.moveDir);
		}
	}
	else if (SHR_ucmd.forwardmove < 0)
	{
		if (!TIMER_Done(SHR_NPC, "moveforward") || !TIMER_Done(SHR_NPC, "movenone"))
		{
			SHR_ucmd.forwardmove = 0;
			//now we have to normalize the total movement again
			if (SHR_ucmd.rightmove > 0)
			{
				SHR_ucmd.rightmove = 127;
			}
			else if (SHR_ucmd.rightmove < 0)
			{
				SHR_ucmd.rightmove = -127;
			}
			VectorClear(SHR_NPC->client->ps.moveDir);
			TIMER_Set(SHR_NPC, "moveforward", -level.time);
			if (TIMER_Done(SHR_NPC, "movenone"))
			{
				TIMER_Set(SHR_NPC, "movenone", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(SHR_NPC, "moveback"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(SHR_NPC, "lastmoveback"))
			{
				const int hold_dir_time = Q_irand(500, 2000);
				TIMER_Set(SHR_NPC, "moveback", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(SHR_NPC, "lastmoveback", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveback
			SHR_ucmd.forwardmove = -127;
			VectorClear(SHR_NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(SHR_NPC, "moveforward"))
	{
		//NOTE: edge checking should stop me if this is bad... but what if it sends us colliding into the enemy?
		SHR_ucmd.forwardmove = 127;
		VectorClear(SHR_NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(SHR_NPC, "moveback"))
	{
		//NOTE: edge checking should stop me if this is bad...
		SHR_ucmd.forwardmove = -127;
		VectorClear(SHR_NPC->client->ps.moveDir);
	}
	//Time-debounce changes in right/left dir
	if (SHR_ucmd.rightmove > 0)
	{
		if (!TIMER_Done(SHR_NPC, "moveleft") || !TIMER_Done(SHR_NPC, "movecenter"))
		{
			SHR_ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (SHR_ucmd.forwardmove > 0)
			{
				SHR_ucmd.forwardmove = 127;
			}
			else if (SHR_ucmd.forwardmove < 0)
			{
				SHR_ucmd.forwardmove = -127;
			}
			VectorClear(SHR_NPC->client->ps.moveDir);
			TIMER_Set(SHR_NPC, "moveleft", -level.time);
			if (TIMER_Done(SHR_NPC, "movecenter"))
			{
				TIMER_Set(SHR_NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(SHR_NPC, "moveright"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(SHR_NPC, "lastmoveright"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(SHR_NPC, "moveright", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(SHR_NPC, "lastmoveright", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveright
			SHR_ucmd.rightmove = 127;
			VectorClear(SHR_NPC->client->ps.moveDir);
		}
	}
	else if (SHR_ucmd.rightmove < 0)
	{
		if (!TIMER_Done(SHR_NPC, "moveright") || !TIMER_Done(SHR_NPC, "movecenter"))
		{
			SHR_ucmd.rightmove = 0;
			//now we have to normalize the total movement again
			if (SHR_ucmd.forwardmove > 0)
			{
				SHR_ucmd.forwardmove = 127;
			}
			else if (SHR_ucmd.forwardmove < 0)
			{
				SHR_ucmd.forwardmove = -127;
			}
			VectorClear(SHR_NPC->client->ps.moveDir);
			TIMER_Set(SHR_NPC, "moveright", -level.time);
			if (TIMER_Done(SHR_NPC, "movecenter"))
			{
				TIMER_Set(SHR_NPC, "movecenter", Q_irand(1000, 2000));
			}
		}
		else if (TIMER_Done(SHR_NPC, "moveleft"))
		{
			//FIXME: should be if it's zero?
			if (TIMER_Done(SHR_NPC, "lastmoveleft"))
			{
				const int hold_dir_time = Q_irand(250, 1500);
				TIMER_Set(SHR_NPC, "moveleft", hold_dir_time);
				//so we don't keep doing this over and over again - new nav stuff makes them coast to a stop, so they could be just slowing down from the last "moveback" timer's ending...
				TIMER_Set(SHR_NPC, "lastmoveleft", hold_dir_time + Q_irand(1000, 2000));
			}
		}
		else
		{
			//NOTE: edge checking should stop me if this is bad...
			//if being forced to move back, do a full-speed moveleft
			SHR_ucmd.rightmove = -127;
			VectorClear(SHR_NPC->client->ps.moveDir);
		}
	}
	else if (!TIMER_Done(SHR_NPC, "moveright"))
	{
		//NOTE: edge checking should stop me if this is bad...
		SHR_ucmd.rightmove = 127;
		VectorClear(SHR_NPC->client->ps.moveDir);
	}
	else if (!TIMER_Done(SHR_NPC, "moveleft"))
	{
		//NOTE: edge checking should stop me if this is bad...
		SHR_ucmd.rightmove = -127;
		VectorClear(SHR_NPC->client->ps.moveDir);
	}
}

// 2026-11-11 (DH): the distance a saber NPC stops pressing in at: body contact (both body radii + 4). Holding at the
// full saber reach (item 314) and then at half of it (item 322) still left the NPCs too far away to land their swings.
static float Jedi_SaberHoldDistance(const gentity_t * self, const gentity_t * enemy)
{
	const float body_contact = self->SHR_maxs[0] + enemy->SHR_maxs[0] + 4.0f;
	return body_contact;
}

// qtrue while the enemy is still farther away than that (flat distance)
static qboolean Jedi_OutsideSaberHoldDistance(const gentity_t * self, const gentity_t * enemy)
{
	vec3_t diff = { 0 };
	VectorSubtract(enemy->SHR_currentOrigin, self->SHR_currentOrigin, diff);
	diff[2] = 0;
	return VectorLength(diff) > Jedi_SaberHoldDistance(self, enemy) ? qtrue : qfalse;
}

// 2026-11-10 (DH: "the npc should stop pressing forward at saberlength distance", videos: the NPC walked into the
// player's body and the fight turned into a shoving match): once the enemy is inside the NPC's saber reach (the same
// reach jedi_set_enemy_info uses for "in striking range": longest blade + 1.5 x body radius + 16), any movement
// toward him is taken out. Strafing, circling and backing off stay. Item 300 made the advance code steer to the
// enemy again, and the close-range "pressure" walk-in (jedi_combat_timers_update, forwardmove 48 every 1-2 s, held
// at full speed for 0.5-2 s by jedi_debounce_direction_changes) never looked at the distance, so it pushed into him.
// Left alone: cultist destroyers (they run in and blow up), stepping into an enemy kick / hilt bash / slap / A6
// attack (base JKA "run into the kick"), the NPC's own kick or grab, and while in the air.
static void Jedi_HoldAtSaberReach(void)
{
#ifdef SP_GAME
	if (!NPC || !NPC->client || !NPC->enemy || !NPC->enemy->client || NPC->enemy->health <= 0)
	{
		return;
	}

	if (!TIMER_Done(NPC, "stabDownGo"))
	{//going in for a ground stab on a downed enemy (item 367)
		return;
	}

	playerState_t* ps = &NPC->client->ps;
	const playerState_t* eps = &NPC->enemy->client->ps;

	if (ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| jedi_cultist_destroyer(NPC)
		|| PM_KickingAnim(ps->legsAnim) || ps->torsoAnim == BOTH_KYLE_GRAB
		|| PM_KickingAnim(eps->legsAnim)
		|| eps->torsoAnim == BOTH_A7_HILT || eps->torsoAnim == BOTH_SLAP_R || eps->torsoAnim == BOTH_SLAP_L
		|| eps->torsoAnim == BOTH_A6_FB || eps->torsoAnim == BOTH_A6_LR)
	{
		return;
	}

	vec3_t to_enemy = { 0 };
	VectorSubtract(NPC->enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float dist = VectorNormalize(to_enemy);
	const float reach = Jedi_SaberHoldDistance(NPC, NPC->enemy); // 2026-11-11 (DH): body contact

	if (dist > reach)
	{
		return;
	}

	qboolean held = qfalse;
#else
	gentity_t* npc = NPCS.NPC;
	playerState_t* ps = NULL;
	const playerState_t* eps = NULL;
	vec3_t to_enemy = { 0 };
	float dist = 0, reach = 0;
	qboolean held = qfalse;

	if (!npc || !npc->client || !npc->enemy || !npc->enemy->client || npc->enemy->health <= 0)
	{
		return;
	}

	if (!TIMER_Done(npc, "stabDownGo"))
	{//going in for a ground stab on a downed enemy (item 367)
		return;
	}

	ps = &npc->client->ps;
	eps = &npc->enemy->client->ps;

	if (ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| jedi_cultist_destroyer(npc)
		|| PM_KickingAnim(ps->legsAnim) || ps->torsoAnim == BOTH_KYLE_GRAB
		|| PM_KickingAnim(eps->legsAnim)
		|| eps->torsoAnim == BOTH_A7_HILT || eps->torsoAnim == BOTH_SLAP_R || eps->torsoAnim == BOTH_SLAP_L
		|| eps->torsoAnim == BOTH_A6_FB || eps->torsoAnim == BOTH_A6_LR)
	{
		return;
	}

	VectorSubtract(npc->enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	dist = VectorNormalize(to_enemy);
	reach = Jedi_SaberHoldDistance(npc, npc->enemy); // 2026-11-11 (DH): body contact

	if (dist > reach)
	{
		return;
	}
#endif

	// nav movement (NPC_MoveToGoal): pmove uses moveDir whenever it is set, whatever the ucmd says
	if (!VectorCompare(ps->moveDir, vec3_origin))
	{
		const float toward = DotProduct(ps->moveDir, to_enemy);
		if (toward > 0.0f)
		{
			VectorMA(ps->moveDir, -toward, to_enemy, ps->moveDir); // keep only the sideways part (slower, not renormalised)
			if (VectorLengthSquared(ps->moveDir) < 0.01f)
			{
				VectorClear(ps->moveDir);
			}
			held = qtrue;
		}
	}

	// ucmd movement
	if (SHR_ucmd.forwardmove || SHR_ucmd.rightmove)
	{
		vec3_t yaw_angles = { 0 }, fwd = { 0 }, right = { 0 }, wish = { 0 };
#ifndef SP_GAME
		float toward = 0;
#endif
		VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
		AngleVectors(yaw_angles, fwd, right, NULL);
		VectorScale(fwd, SHR_ucmd.forwardmove, wish);
		VectorMA(wish, SHR_ucmd.rightmove, right, wish);
		wish[2] = 0;

#ifdef SP_GAME
		const float toward = DotProduct(wish, to_enemy);
		if (toward > 0.0f)
		{
#else
		toward = DotProduct(wish, to_enemy);
		if (toward > 0.0f)
		{
			float fm = 0, rm = 0;
#endif
			VectorMA(wish, -toward, to_enemy, wish);
#ifdef SP_GAME
			float fm = DotProduct(wish, fwd);
			float rm = DotProduct(wish, right);
#else
			fm = DotProduct(wish, fwd);
			rm = DotProduct(wish, right);
#endif
			fm = fm > 127.0f ? 127.0f : (fm < -127.0f ? -127.0f : fm);
			rm = rm > 127.0f ? 127.0f : (rm < -127.0f ? -127.0f : rm);
#ifdef SP_GAME
			ucmd.forwardmove = static_cast<signed char>(fm);
#else
			NPCS.ucmd.forwardmove = (signed char)fm;
#endif
			SHR_ucmd.rightmove = (signed char)(rm);
			held = qtrue;
		}
		}

	if (held)
	{
		// end the "keep moving forward" hold of jedi_debounce_direction_changes too, or it pushes in again next frame
#ifdef SP_GAME
		TIMER_Set(NPC, "moveforward", -level.time);
		if ((d_JediAI->integer || g_DebugSaberCombat->integer) && TIMER_Done(NPC, "holdReachDebug"))
		{
			TIMER_Set(NPC, "holdReachDebug", 1000);
			Com_Printf("Debug: %s holds at saber reach (%.0f of %.0f)\n", NPC->NPC_type, dist, reach);
#else
		TIMER_Set(npc, "moveforward", -level.time);
		if ((d_JediAI.integer || g_DebugSaberCombat.integer) && TIMER_Done(npc, "holdReachDebug"))
		{
			TIMER_Set(npc, "holdReachDebug", 1000);
			Com_Printf("Debug: %s holds at saber reach (%.0f of %.0f)\n", npc->NPC_type, dist, reach);
#endif
		}
		}
	}

void Jedi_TimersApply(void)
{
	//use careful anim/slower movement if not already moving
	if (!SHR_ucmd.forwardmove && !TIMER_Done(SHR_NPC, "walking"))
	{
		SHR_ucmd.buttons |= BUTTON_WALKING;
	}

	if (!TIMER_Done(SHR_NPC, "taunting"))
	{
		SHR_ucmd.buttons |= BUTTON_WALKING;
	}

	if (!SHR_ucmd.rightmove)
	{
		//only if not already strafing
		//FIXME: if enemy behind me and turning to face enemy, don't strafe in that direction, too
		if (!TIMER_Done(SHR_NPC, "strafeLeft"))
		{
			if (SHR_NPCInfo->desiredYaw > SHR_NPC->client->ps.viewangles[YAW] + 60)
			{
				//we want to turn left, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				SHR_ucmd.rightmove = -127;
				VectorClear(SHR_NPC->client->ps.moveDir);
			}
		}
		else if (!TIMER_Done(SHR_NPC, "strafeRight"))
		{
			if (SHR_NPCInfo->desiredYaw < SHR_NPC->client->ps.viewangles[YAW] - 60)
			{
				//we want to turn right, don't apply the strafing
			}
			else
			{
				//go ahead and strafe left
				SHR_ucmd.rightmove = 127;
				VectorClear(SHR_NPC->client->ps.moveDir);
			}
		}
	}

	jedi_debounce_direction_changes();
	Jedi_HoldAtSaberReach(); // 2026-11-10: no pushing into the enemy once he is in saber reach

	if (!TIMER_Done(SHR_NPC, "gripping"))
	{
		//FIXME: what do we do if we ran out of power?  NPC's can't?
		//FIXME: don't keep turning to face enemy or we'll end up spinning around
		SHR_ucmd.buttons |= BUTTON_FORCEGRIP;
	}

	if (!TIMER_Done(SHR_NPC, "grasping"))
	{
		//FIXME: what do we do if we ran out of power?  NPC's can't?
		//FIXME: don't keep turning to face enemy or we'll end up spinning around
#ifdef SP_GAME
		ucmd.buttons |= BUTTON_FORCEGRASP;
#else
		// (the grasp has no key of its own in MP)
		NPCS.ucmd.buttons |= BUTTON_FORCEPOWER;
		NPCS.ucmd.forcesel = FP_GRASP;
#endif
	}

	if (!TIMER_Done(SHR_NPC, "draining"))
	{
		//FIXME: what do we do if we ran out of power?  NPC's can't?
		//FIXME: don't keep turning to face enemy or we'll end up spinning around
		SHR_ucmd.buttons |= BUTTON_FORCE_DRAIN;
	}

	if (!TIMER_Done(SHR_NPC, "holdLightning"))
	{
		//hold down the lightning key
		SHR_ucmd.buttons |= BUTTON_FORCE_LIGHTNING;
	}
}

static void jedi_combat_timers_update(const int enemy_dist)
{
	if (jedi_cultist_destroyer(SHR_NPC) == qtrue)
	{
		// Cultist destroyers just get pushed into max aggression and bail
		jedi_aggression(SHR_NPC, 5);
		return;
	}
#ifdef SP_GAME
	//
	// BLOCK STANCE OVERRIDE
	// If the NPC is in manual block stance, they must face their enemy.
	//
	if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0)
	{
#else
	//
	// BLOCK STANCE OVERRIDE
	// If the NPCS.NPC is in manual block stance, they must face their enemy.
	//
	if ((NPCS.NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0)
	{
#endif
		// Always face the enemy while blocking
		if (SHR_NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}

	//===START MISSING CODE (restored / cleaned movement logic)===========================
	// Periodic roam/aggression adjustment based on enemy weapon and distance
	// Counter-stance (2026-11-25, bot / NPC plan phase 2): every 4-8 s a lieutenant or better may (1 in 3) take the
	// stance that does best against his enemy's (SHR_CounterSaberStyle, AI_Utils.c); single saber against single saber.
	if (TIMER_Done(SHR_NPC, "counterStance"))
	{
		TIMER_Set(SHR_NPC, "counterStance", Q_irand(4000, 8000));
		if (SHR_NPC->enemy && SHR_NPC->enemy->client && SHR_NPC->enemy->client->ps.weapon == WP_SABER
			&& SHR_NPCInfo->rank >= RANK_LT && !Q_irand(0, 2)
			&& npc_is_staff_style(SHR_NPC) == qfalse && npc_is_dual_style(SHR_NPC) == qfalse
			&& !PM_SaberInAttack(SHR_NPC->client->ps.saberMove))
		{
			const int want = SHR_CounterSaberStyle(SHR_SABERSTYLE(&SHR_NPC->enemy->client->ps));

			if (want && want != SHR_SABERSTYLE(&SHR_NPC->client->ps))
			{
				Jedi_AdjustSaberAnimLevel(SHR_NPC, want);
			}
		}
	}

	if (TIMER_Done(SHR_NPC, "roamTime") == qtrue)
	{
		TIMER_Set(SHR_NPC, "roamTime", Q_irand(2000, 5000));

		// Adjust aggression depending on what the enemy is doing
		if (SHR_NPC->enemy != NULL && SHR_NPC->enemy->client != NULL)
		{
			switch (SHR_NPC->enemy->client->ps.weapon)
			{
			case WP_SABER:
#ifdef SP_GAME
				if (NPC->enemy->client->ps.SaberActive() == qfalse)
				{
#else
				if ((SHR_SaberActive(&NPCS.NPC->enemy->client->ps)) == qfalse)
				{
#endif
					// Enemy is standing around with saber off: charge harder
					jedi_aggression(SHR_NPC, 3);
				}
				// 2026-11-09 (bug, all modes, DH): this added +2 aggression every 2-5 s against an enemy with his saber
				// on, so in any saber duel aggression climbed to the cap within seconds and stayed there. At that level
				// Jedi_EvasionSaber never defends (NPCs never block, just swing). Base JKA doesn't do this: aggression
				// against a saber user only moves with what happens in the fight (hits, parries, pain).
				// 2026-11-09 (SJE SP item 287 round 3, DH test: NPCs never block, just swing): this added +2 aggression every
				// 2-5 s against an enemy with his saber on, so in any saber duel aggression climbed to the cap (15, Sith lords
				// 20) within seconds and stayed there. At that level Jedi_EvasionSaber never defends: while the NPC attacks it
				// bails out when Q_irand(0, 10) < aggression (always), and close in it picks Q_irand(aggression, 24), which
				// never lands in the block range 4-12. Raven's code changed nothing here: aggression against a saber user now
				// only moves with what happens in the fight (hits, parries, pain).
				break;

			case WP_BLASTER:
			case WP_BRYAR_PISTOL:
#ifdef SP_GAME
			case WP_SBD_BLASTER:
			case WP_BLASTER_PISTOL:
#endif
			case WP_DISRUPTOR:
			case WP_BOWCASTER:
			case WP_REPEATER:
			case WP_DEMP2:
			case WP_FLECHETTE:
			case WP_ROCKET_LAUNCHER:
			case WP_CONCUSSION:
			case WP_BATTLEDROID:
			case WP_THEFIRSTORDER:
			case WP_CLONECARBINE:
			case WP_REBELBLASTER:
			case WP_CLONERIFLE:
			case WP_CLONECOMMANDO:
			case WP_Z6_ROTARY_CANNON:
#ifdef SP_GAME
			case WP_WRIST_BLASTER:
			case WP_REBELRIFLE:
			case WP_REY:
			case WP_JANGO:
			case WP_DUAL_PISTOL:
			case WP_DUAL_CLONEPISTOL:
			case WP_BOBA:
			case WP_CLONEPISTOL:
			case WP_JAWA:
			case WP_DROIDEKA:
#else
			case WP_REBELRIFLE:
			case WP_REY:
			case WP_JANGO:
			case WP_BOBA:
			case WP_CLONEPISTOL:
			case WP_DROIDEKA:
			case WP_NOGHRI_STICK:
			case WP_TUSKEN_RIFLE:
#endif
				// Blaster logic:
				// 1) If they're not currently shooting at us, we can push in.
				if (SHR_NPC->enemy->attackDebounceTime < level.time)
				{
					jedi_aggression(SHR_NPC, 2);
				}
				// 2) If they're already close, we also push in.
				if (enemy_dist < 256)
				{
					jedi_aggression(SHR_NPC, 2);
				}
				break;

			default:
				break;
				}
			}
		}

	// Always apply forward pressure when not attacking
	if (enemy_dist > 160)
	{
		if (SHR_CVAR(d_JediAI).integer != 0)
		{
#ifdef SP_GAME
			gi.Printf("NPC %s advancing (enemy_dist=%d)\n", NPC->targetname, enemy_dist);
#else
			Com_Printf("NPCS.NPC %s advancing (enemy_dist=%d)\n", NPCS.NPC->targetname, enemy_dist);
#endif
		}
		jedi_advance();

		if (SHR_NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}
	}
	else
	{
		// Mid/close?range behaviour is still gated by the noStrafe timer
		if (TIMER_Done(SHR_NPC, "noStrafe") == qtrue)
		{
			TIMER_Set(SHR_NPC, "noStrafe", Q_irand(1000, 2000));

			// Mid-range: controlled advance
			if (enemy_dist > 80)
			{
				SHR_ucmd.forwardmove = 48;
			}
			// Close range: light pressure + strafing
			else
			{
				if (!Q_irand(0, 4))
				{//start a strafe
					if (Jedi_Strafe(1000, 3000, 0, 4000, qtrue))
					{
						if (SHR_CVAR(d_JediAI).integer)
						{
							SHR_Printf("off strafe\n");
						}
					}
				}
				else if (SHR_NPC->enemy && Jedi_OutsideSaberHoldDistance(SHR_NPC, SHR_NPC->enemy))
				{//postpone any strafing for a while
					// 2026-11-10 (DH): only walk in while he is still farther than the hold distance (2026-11-11: body contact);
					// this walk-in used to run at any distance, even with the NPC already in the enemy's body
					SHR_ucmd.forwardmove = 48;
				}
			}

			// Always face the enemy while advancing/adjusting, if we have one
			if (SHR_NPC->enemy != NULL)
			{
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
			}
		}
	}
	//===END MISSING CODE=================================================================

	// Saber event handling: adjust aggression and saber style based on combat outcomes
	if (SHR_NPC->client->ps.saberEventFlags != 0)
	{
		int newFlags = SHR_NPC->client->ps.saberEventFlags;

		// Parried
		if ((SHR_NPC->client->ps.saberEventFlags & SEF_PARRIED) != 0)
		{
			TIMER_Set(SHR_NPC, "parryTime", -1);

			if (SHR_NPC->enemy != NULL &&
				(SHR_NPC->enemy->client == NULL ||
					PM_SaberInKnockaway(SHR_NPC->enemy->client->ps.saberMove) == qtrue))
			{
				// Enemy is in a bad state: advance
				jedi_aggression(SHR_NPC, 2);

				if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
					|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(SHR_NPC) == qfalse
					&& npc_is_dual_style(SHR_NPC) == qfalse)
				{
					// Use a faster attack style after a good parry
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel - 1);
				}
			}
			else
			{
				if (Q_irand(0, 1) == 0)
				{
					jedi_aggression(SHR_NPC, -1);
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
						|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(SHR_NPC) == qfalse
						&& npc_is_dual_style(SHR_NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel - 1);
					}
				}
			}

			if (SHR_CVAR(d_JediAI).integer != 0 || SHR_CVAR(d_combatinfo).integer != 0 || SHR_CVAR(g_DebugSaberCombat).integer != 0)
			{
				SHR_Printf("(%d) PARRY: aggression %d, no parry until %d\n",
					level.time, SHR_NPCInfo->stats.aggression, SHR_NPC->client->ps.SHR_forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
			}

			newFlags &= ~SEF_PARRIED;
		}

		// Hit enemy
		if (SHR_NPC->client->ps.weaponTime == 0 &&
			(SHR_NPC->client->ps.saberEventFlags & SEF_HITENEMY) != 0)
		{
			if (Q_irand(0, 1) == 0)
			{
				jedi_aggression(SHR_NPC, -1);

				if (SHR_CVAR(d_JediAI).integer != 0)
				{
					SHR_Printf("(%d) HIT: agg %d\n", level.time, SHR_NPCInfo->stats.aggression);
				}

#ifdef SP_GAME
				if (Q_irand(0, 3) == 0 &&
					NPCInfo->blockedSpeechDebounceTime < level.time &&
					jediSpeechDebounceTime[NPC->client->playerTeam] < level.time &&
					NPC->painDebounceTime < level.time - 1000)
				{
#else
				if (Q_irand(0, 3) == 0 &&
					NPCS.NPCInfo->blockedSpeechDebounceTime < level.time &&
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time &&
					NPCS.NPC->painDebounceTime < level.time - 1000)
				{
#endif
					G_AddVoiceEvent(SHR_NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 13000);
#ifdef SP_GAME
					jediSpeechDebounceTime[NPC->client->playerTeam] =
						NPCInfo->blockedSpeechDebounceTime = level.time + 13000;
#else
					jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] =
						NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 13000;
#endif
				}
				}

			if (Q_irand(0, 2) == 0)
			{
				if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
					|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(SHR_NPC) == qfalse
					&& npc_is_dual_style(SHR_NPC) == qfalse)
				{
					// After a successful hit, sometimes go to a heavier style
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel + 1);
				}
			}

			newFlags &= ~SEF_HITENEMY;
			}

		// Blocked while attacking
		if ((SHR_NPC->client->ps.saberEventFlags & SEF_BLOCKED) != 0)
		{
			// 2026-11-10 (DH): no new swing before the enemy has finished his block (Jedi_WaitForBlockCycle)
			TIMER_Set(SHR_NPC, "blockedWait", 1500);

			if (PM_SaberInBrokenParry(SHR_NPC->client->ps.saberMove) == qtrue ||
				SHR_NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
			{
				if (SHR_NPC->client->ps.saberInFlight == qtrue)
				{
					// Lost saber as well
					jedi_aggression(SHR_NPC, -5);
				}
				else
				{
					jedi_aggression(SHR_NPC, -2);
				}

				if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
					|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(SHR_NPC) == qfalse
					&& npc_is_dual_style(SHR_NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel + 1);
				}

				if (SHR_CVAR(d_JediAI).integer != 0 || SHR_CVAR(d_combatinfo).integer != 0 || SHR_CVAR(g_DebugSaberCombat).integer != 0)
				{
					SHR_Printf("(%d) KNOCK-BLOCKED: aggression %d\n",
						level.time, SHR_NPCInfo->stats.aggression);
				}
			}
			else
			{
				if (Q_irand(0, 2) == 0)
				{
					jedi_aggression(SHR_NPC, -1);

					if (SHR_CVAR(d_JediAI).integer != 0 || SHR_CVAR(d_combatinfo).integer != 0 || SHR_CVAR(g_DebugSaberCombat).integer != 0)
					{
						SHR_Printf("(%d) BLOCKED: aggression %d\n",
							level.time, SHR_NPCInfo->stats.aggression);
					}
				}

				if (Q_irand(0, 1) == 0)
				{
					if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
						|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
						|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
						&& npc_is_staff_style(SHR_NPC) == qfalse
						&& npc_is_dual_style(SHR_NPC) == qfalse)
					{
						Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel + 1);
					}
				}
			}

			newFlags &= ~SEF_BLOCKED;
		}

		// Deflected a shot
		if ((SHR_NPC->client->ps.saberEventFlags & SEF_DEFLECTED) != 0)
		{
			newFlags &= ~SEF_DEFLECTED;

			if (Q_irand(0, 3) == 0)
			{
				if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
					|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(SHR_NPC) == qfalse
					&& npc_is_dual_style(SHR_NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel - 1);
				}
			}
		}

		// Hit a wall
		if ((SHR_NPC->client->ps.saberEventFlags & SEF_HITWALL) != 0)
		{
			newFlags &= ~SEF_HITWALL;
		}

		// Hit some other damageable object
		if ((SHR_NPC->client->ps.saberEventFlags & SEF_HITOBJECT) != 0)
		{
			if (Q_irand(0, 3) == 0)
			{
				if ((SHR_NPC->client->ps.SHR_saberAnimLevel == SS_STRONG
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_MEDIUM
					|| (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DESANN || SHR_NPC->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_FAST
					|| SHR_NPC->client->ps.SHR_saberAnimLevel == SS_TAVION)
					&& npc_is_staff_style(SHR_NPC) == qfalse
					&& npc_is_dual_style(SHR_NPC) == qfalse)
				{
					Jedi_AdjustSaberAnimLevel(SHR_NPC, SHR_NPC->client->ps.SHR_saberAnimLevel - 1);
				}
			}

			newFlags &= ~SEF_HITOBJECT;
		}

		// Commit updated saber event flags
		SHR_NPC->client->ps.saberEventFlags = newFlags;
		}
	}

#ifndef SP_GAME
// As SP (ps.taunting, PM_TorsoAnimation): he beckons to his enemy with his whole body. It ends as soon as he moves
static void Jedi_TauntGesture(gentity_t * self)
{
	const playerState_t* ps = &self->client->ps;
	int anim = BOTH_GESTURE1;

	if (self->client->NPC_class == CLASS_ALORA)
	{
		anim = BOTH_ALORA_TAUNT;
	}
	else if (self->client->playerTeam == NPCTEAM_NEUTRAL && BG_HasAnimation(self->localAnimIndex, BOTH_ENGAGETAUNT))
	{
		anim = BG_MasterAnimStyleActive() && Jedi_Animationstyletable(self).isCountDooku == qtrue ? BOTH_ENGAGETAUNT_DOOKU : BOTH_ENGAGETAUNT;
	}
	else if (ps->fd.saberAnimLevel == SS_DUAL && BG_HasAnimation(self->localAnimIndex, BOTH_DUAL_TAUNT))
	{
		anim = BOTH_DUAL_TAUNT;
	}
	else if (ps->fd.saberAnimLevel == SS_STAFF && BG_HasAnimation(self->localAnimIndex, BOTH_STAFF_TAUNT))
	{
		anim = BOTH_STAFF_TAUNT;
	}
	NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}
#endif

static void Jedi_CombatIdle(const int enemy_dist)
{
	if (!TIMER_Done(SHR_NPC, "parryTime"))
	{
		return;
	}
	if (SHR_NPC->client->ps.saberInFlight)
	{
		//don't do this idle stuff if throwing saber
		return;
	}
	if (SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_RAGE
		|| SHR_NPC->client->ps.SHR_forceRageRecoveryTime > level.time)
	{
		//never taunt while raging or recovering from rage
		return;
	}
#ifdef SP_GAME
	if (NPC->client->ps.weapons[WP_SCEPTER])
	{
#else
	if (NPCS.NPC->client->ps.eFlags2 & EF2_SCEPTER) // (2026-12-15, as SP)
	{
#endif
		//never taunt when holding scepter
		return;
	}
	if (SHR_NPC->client->SHR_saber[0].type == SABER_SITH_SWORD)
	{
		//never taunt when holding sith sword
		return;
	}
	if (enemy_dist >= 64)
	{
		int chance = 20;
		if (SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER)
		{
			chance = 10;
		}

		if (Q_irand(2, chance) < SHR_NPCInfo->stats.aggression)
		{
			if (TIMER_Done(SHR_NPC, "chatter"))
			{
#ifdef SP_GAME
				if (enemy_dist > 200
					&& (NPC->client->NPC_class != CLASS_BOBAFETT && NPC->client->NPC_class != CLASS_MANDALORIAN && NPC->
						client->NPC_class != CLASS_JANGO && NPC->client->NPC_class != CLASS_JANGODUAL)
					&& (NPC->client->NPC_class != CLASS_REBORN || NPC->s.weapon == WP_SABER)
					&& (NPC->client->NPC_class != CLASS_CALONORD || NPC->s.weapon == WP_SABER)
					&& (NPC->client->NPC_class != CLASS_SITHLORD || NPC->s.weapon == WP_SABER)
					&& (NPC->client->NPC_class != CLASS_GROGU || NPC->s.weapon == WP_SABER)
					&& NPC->client->NPC_class != CLASS_ROCKETTROOPER
					&& NPC->client->ps.SaberActive()
					&& !Q_irand(0, 5))
				{
#else
				if (enemy_dist > 200
					&& (NPCS.NPC->client->NPC_class != CLASS_BOBAFETT && NPCS.NPC->client->NPC_class != CLASS_MANDALORIAN && NPCS.NPC->
						client->NPC_class != CLASS_JANGO && NPCS.NPC->client->NPC_class != CLASS_JANGODUAL)
					&& (NPCS.NPC->client->NPC_class != CLASS_REBORN || NPCS.NPC->s.weapon == WP_SABER)
					&& (NPCS.NPC->client->NPC_class != CLASS_CALONORD || NPCS.NPC->s.weapon == WP_SABER)
					&& (NPCS.NPC->client->NPC_class != CLASS_SITHLORD || NPCS.NPC->s.weapon == WP_SABER)
					&& (NPCS.NPC->client->NPC_class != CLASS_GROGU || NPCS.NPC->s.weapon == WP_SABER)
					&& NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER
					&& SHR_SaberActive(&NPCS.NPC->client->ps)
					&& !Q_irand(0, 5))
				{
#endif
					//taunt even more, turn off the saber
					if (SHR_NPC->client->ps.SHR_saberAnimLevel != SS_STAFF && SHR_NPC->client->ps.SHR_saberAnimLevel != SS_DUAL)
					{
						//those taunts leave saber on
						WP_DeactivateSaber(SHR_NPC);
					}
					SHR_NPCInfo->stats.aggression = 3;
					if (SHR_NPC->client->playerTeam != SHR_TEAM_PLAYER && !Q_irand(0, 1))
					{
#ifdef SP_GAME
						NPC->client->ps.taunting = level.time + 100;
#else
						Jedi_TauntGesture(NPCS.NPC);
#endif
						TIMER_Set(SHR_NPC, "chatter", Q_irand(12000, 15000));
						TIMER_Set(SHR_NPC, "taunting", 12500);
					}
					else
					{
						jedi_battle_taunt();
						TIMER_Set(SHR_NPC, "taunting", Q_irand(12000, 15000));
					}
				}
				else if (jedi_battle_taunt())
				{
					//FIXME: pick some anims
				}
				}
			}
		}
	}

static qboolean Jedi_DefendFirst(const int enemy_dist)
{
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer != 2 || !g_saberAIDefend || !g_saberAIDefend->integer)
	{
		return qfalse;
	}
	if (!NPC || !NPC->client || NPC->s.weapon != WP_SABER || NPC->client->ps.saberInFlight || !NPC->client->ps.SaberActive())
	{
		return qfalse;
	}
	const gentity_t* enemy = NPC->enemy;
	if (!enemy || !enemy->client || enemy->health <= 0 || enemy->s.weapon != WP_SABER
		|| enemy->client->ps.saberInFlight || !enemy->client->ps.SaberActive())
	{
#else
	static const int hold_chance[4] = { 50, 65, 80, 90 };
	const gentity_t* enemy = NULL;
	const playerState_t* eps = NULL;
	vec3_t enemy_origin = { 0 }, enemy_angles = { 0 };

	if (!g_saberAIDefend.integer)
	{
		return qfalse;
	}
	if (!NPCS.NPC || !NPCS.NPC->client || NPCS.NPC->s.weapon != WP_SABER || NPCS.NPC->client->ps.saberInFlight
		|| !SHR_SaberActive(&NPCS.NPC->client->ps))
	{
		return qfalse;
	}
	enemy = NPCS.NPC->enemy;
	if (!enemy || !enemy->client || enemy->health <= 0 || enemy->s.weapon != WP_SABER
		|| enemy->client->ps.saberInFlight || enemy->client->ps.saberHolstered == 2)
	{
#endif
		return qfalse;
	}
	if (enemy_dist > 48)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (NPC->client->ps.saberRiposteTime > level.time)
	{// riposte window open: take it
		return qfalse;
	}
	const playerState_t* eps = &enemy->client->ps;
#else
	if (NPCS.NPC->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY)
	{// riposte window open: take it
		return qfalse;
	}
	eps = &enemy->client->ps;
#endif
	if (!PM_SaberInAttack(eps->saberMove) && !PM_SaberInStart(eps->saberMove) && !PM_SaberInSpecialAttack(eps->torsoAnim))
	{// he isn't swinging
		return qfalse;
	}
#ifdef SP_GAME
	vec3_t enemy_origin = { 0 }, enemy_angles = { 0 };
#endif
	VectorCopy(enemy->SHR_currentOrigin, enemy_origin);
	VectorCopy(eps->viewangles, enemy_angles);
	if (!InFront(SHR_NPC->SHR_currentOrigin, enemy_origin, enemy_angles, 0.3f))
	{// not swinging at me
		return qfalse;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH || WP_SaberAISpamming(enemy))
	{// a swing spammer (tired, or 4+ swings in 3 s: spam punish): always guard, let his fatigue break him
		return qtrue;
	}
	if (TIMER_Done(SHR_NPC, "defendRoll"))
	{
#ifdef SP_GAME
		static constexpr int hold_chance[4] = { 50, 65, 80, 90 };
#endif
		const int skill = G_DynSkill(SHR_SPSKILL < 0 ? 0 : SHR_SPSKILL > 3 ? 3 : SHR_SPSKILL);
		TIMER_Set(SHR_NPC, "defendRoll", 400);
		if (Q_irand(1, 100) <= hold_chance[skill])
		{
			TIMER_Set(SHR_NPC, "defendHold", 400);
			if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
			{
#ifdef SP_GAME
				gi.Printf("(%d) DEFEND: %s holds guard vs swing (enemy fatigue %d)\n", level.time,
					NPC->NPC_type ? NPC->NPC_type : "npc", eps->saberFatigueChainCount);
#else
				Com_Printf("(%d) DEFEND: %s holds guard vs swing (enemy fatigue %d)\n", level.time,
					NPCS.NPC->NPC_type, eps->saberFatigueChainCount);
#endif
			}
		}
	}
	return TIMER_Done(SHR_NPC, "defendHold") ? qfalse : qtrue;
	}

// 2026-11-10 (mode 2, as SJE; DH: NPCs must not swing spam; a blocked NPC may not swing again before the player has finished his
// block animation cycle). jedi_combat_timers_update starts "blockedWait" (at most 1.5 s) when the NPC's swing was
// blocked (SEF_BLOCKED). While it runs and the enemy is still in his parry, knockaway, reflect or block bounce (or a
// block is about to start), Jedi_AttackDecide does not attack and NPC_BSJedi_Default takes the attack button away.
static qboolean Jedi_EnemyInBlockCycle(const gentity_t * enemy)
{
#ifndef SP_GAME
	const playerState_t* eps = NULL;
#endif
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const playerState_t* eps = &enemy->client->ps;
#else
	eps = &enemy->client->ps;
#endif

	if (eps->saberBlocked != BLOCKED_NONE && eps->saberBlocked != BLOCKED_PARRY_BROKEN)
	{//his block is about to start
		return qtrue;
	}
	return PM_SaberInParry(eps->saberMove) || PM_SaberInKnockaway(eps->saberMove)
		|| PM_SaberInReflect(eps->saberMove) || PM_SaberInBounce(eps->saberMove) ? qtrue : qfalse;
}

static qboolean Jedi_WaitForBlockCycle(void)
{
#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer != 2 || !NPC || !NPC->client || TIMER_Done(NPC, "blockedWait"))
	{
#else
	if (!NPCS.NPC || !NPCS.NPC->client || TIMER_Done(NPCS.NPC, "blockedWait"))
	{
#endif
		return qfalse;
	}
	return Jedi_EnemyInBlockCycle(SHR_NPC->enemy);
	}

static void Jedi_HoldSwingForBlockCycle(void)
{
	if ((SHR_ucmd.buttons & BUTTON_ATTACK) && Jedi_WaitForBlockCycle())
	{
		SHR_ucmd.buttons &= ~BUTTON_ATTACK;

		if ((SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer) && TIMER_Done(SHR_NPC, "blockedWaitDebug"))
		{
			TIMER_Set(SHR_NPC, "blockedWaitDebug", 500);
			SHR_Printf(S_COLOR_GREEN"%s: blocked, waits for the enemy's block to finish\n", SHR_NPC->NPC_type);
		}
	}
}

// g_saberAIRhythm (2026-11-22, AI audit item 8; archived, 1 = on): saber NPCs fight in strings of 2-3 swings, then
// pause 0.7-1.3 s (guard up, footwork) instead of chaining swing after swing, which gives the player the timing
// windows of a movie duel. The canned "cinematic combo" (JediExecuteCombo) wrote all its moves into saberMove in one
// frame, so only the last one counted; with the rhythm on it starts such a string instead. 0 = the old behaviour.
static int jedi_rhythm_move[MAX_GENTITIES];
static int jedi_rhythm_count[MAX_GENTITIES];
static int jedi_rhythm_want[MAX_GENTITIES];

static qboolean Jedi_RhythmOn(void)
{
#ifdef SP_GAME
	static cvar_t* cv = NULL;
	if (!cv)
	{
		SHR_CVAR_REGISTER(cv, "g_saberAIRhythm", "1", CVAR_ARCHIVE);
	}
	return cv && cv->integer && g_SerenityJediEngineMode->integer == 2 ? qtrue : qfalse; // MD 9: mode 2 only, like the other saber AI additions
#else
	static vmCvar_t cv;
	static qboolean registered = qfalse;
	if (!registered)
	{
		SHR_CVAR_REGISTER(cv, "g_saberAIRhythm", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	else
	{
		trap->Cvar_Update(&cv);
	}
	return cv.integer ? qtrue : qfalse;
#endif
}

// qtrue: hold the next swing (the pause after a string of swings)
static qboolean Jedi_RhythmHold(gentity_t * self)
{
	int n = 0, move = 0;

	if (!Jedi_RhythmOn() || !self || !self->client || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	n = self->s.number;
	move = self->client->ps.saberMove;
	if (move != jedi_rhythm_move[n])
	{
		if (PM_SaberInAttack(move))
		{
			jedi_rhythm_count[n]++;
		}
		jedi_rhythm_move[n] = move;
	}
	if (!jedi_rhythm_want[n])
	{
		jedi_rhythm_want[n] = Q_irand(2, 3);
	}
	if (jedi_rhythm_count[n] >= jedi_rhythm_want[n])
	{
		jedi_rhythm_count[n] = 0;
		jedi_rhythm_want[n] = 0;
		TIMER_Set(self, "rhythmPause", Q_irand(700, 1300));
	}
	return TIMER_Done(self, "rhythmPause") ? qfalse : qtrue;
}

static qboolean Jedi_AttackDecide(const int enemy_dist)
{
	if (Jedi_WaitForBlockCycle())
	{//blocked: wait for the enemy's block to finish (2026-11-10)
		return qfalse;
	}

	if (!TIMER_Done(SHR_NPC, "allyJediDelay"))
	{
		return qfalse;
	}

	// Require a valid enemy for the whole routine
	if (!SHR_NPC->enemy)
	{
		return qfalse;
	}

	if (jedi_cultist_destroyer(SHR_NPC))
	{
		// destroyer
		if (enemy_dist <= 32)
		{
			// go boom!
			SHR_NPC->flags |= FL_GODMODE;
			SHR_NPC->takedamage = qfalse;

			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_FORCE_RAGE, SETANIM_FLAG_HOLD | SETANIM_FLAG_OVERRIDE);
			SHR_NPC->client->ps.SHR_forcePowersActive |= (1 << FP_RAGE);
			SHR_NPC->painDebounceTime = SHR_NPC->useDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
			return qtrue;
		}
		return qfalse;
	}

	if (SHR_NPC->enemy->client &&
		SHR_NPC->enemy->s.weapon == WP_SABER &&
		SHR_NPC->enemy->client->ps.saberLockTime > level.time &&
		SHR_NPC->client->ps.saberLockTime < level.time)
	{
		// enemy is in a saberLock and we are not
		return qfalse;
	}

	if (SHR_NPC->client->ps.saberEventFlags & SEF_LOCK_WON)
	{
		// we won a saber lock, press the advantage with an attack!
		int chance = 0;
		if (SHR_NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
		{
			// desann and luke
			chance = 20;
		}
		else if (SHR_NPC->client->NPC_class == CLASS_TAVION ||
			SHR_NPC->client->NPC_class == CLASS_ALORA)
		{
			// tavion
			chance = 10;
		}
		else if (SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER)
		{
			// shadowtrooper
			chance = 10;
		}
		else if (SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPCInfo->rank == RANK_LT_JG)
		{
			// fencer
			chance = 5;
		}
		else
		{
			chance = SHR_NPCInfo->rank;
		}

		if (Q_irand(0, 30) < chance)
		{
			// based on skill with some randomness
			SHR_NPC->client->ps.saberEventFlags &= ~SEF_LOCK_WON; // clear this now that we are using the opportunity
			TIMER_Set(SHR_NPC, "noRetreat", Q_irand(500, 2000));
			SHR_NPC->client->ps.weaponTime = 0;
			SHR_NPCInfo->shotTime = 0;
			SHR_NPC->attackDebounceTime = 0;
			SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
			WeaponThink();
			return qtrue;
		}
	}

#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer < 2)
	{
#else
	if (jedi_engine_mode < 2)
	{
#endif
		if (SHR_NPC->client->NPC_class == CLASS_TAVION ||
			SHR_NPC->client->NPC_class == CLASS_ALORA ||
			SHR_NPC->client->NPC_class == CLASS_YODA ||
			SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
			SHR_NPC->client->NPC_class == CLASS_PROJECTION ||
			SHR_NPC->client->NPC_class == CLASS_BOC ||
			(SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPCInfo->rank == RANK_LT_JG) ||
			(SHR_NPC->client->NPC_class == CLASS_JEDI && SHR_NPCInfo->rank == RANK_COMMANDER))
		{
			// tavion, fencers, jedi trainer are all good at following up a parry with an attack
			if ((PM_SaberInParry(SHR_NPC->client->ps.saberMove) ||
				PM_SaberInKnockaway(SHR_NPC->client->ps.saberMove)) &&
				SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
			{
				// try to attack straight from a parry
				SHR_NPC->client->ps.weaponTime = 0;
				SHR_NPCInfo->shotTime = 0;
				SHR_NPC->attackDebounceTime = 0;
				SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
				Jedi_AdjustSaberAnimLevel(SHR_NPC, SS_FAST); // try to follow-up with a quick attack
				WeaponThink();
				return qtrue;
			}
		}
	}

	if (Jedi_DefendFirst(enemy_dist))
	{// mode 2, g_saberAIDefend: guard against his swing, don't attack into it
		return qfalse;
	}
	if (SHR_NPC->enemy && WP_SaberClashParryHold(SHR_NPC, SHR_NPC->enemy))
	{// SHR_CVAR_SET(g_saberClashParry) (2026-12-12): a run of clashes: guard for his next swing instead of swinging into it
		return qfalse;
	}
	// g_saberAIFinisher (2026-11-22): the enemy is worn down (30 or fewer block points, or fatigue at the HUD flash level):
	// go for the kill straight out of a parry / knockaway
	if (WP_SaberAIFinisherOn() && SHR_NPC->enemy && SHR_NPC->enemy->client
		&& (SHR_NPC->enemy->client->ps.SHR_blockPoints <= BLOCKPOINTS_THIRTY
			|| SHR_NPC->enemy->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
		&& (PM_SaberInParry(SHR_NPC->client->ps.saberMove) || PM_SaberInKnockaway(SHR_NPC->client->ps.saberMove))
		&& SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN
		&& SHR_NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY
		&& !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		SHR_NPC->client->ps.weaponTime = 0;
		SHR_NPCInfo->shotTime = 0;
		SHR_NPC->attackDebounceTime = 0;
		SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
		WeaponThink();
		return qtrue;
	}

	// g_saberAITurtleBreak: a player who has held block for 4.5 s gets a force push (8-12 s apart)
	if (WP_SaberAITurtleTime(SHR_NPC->enemy) >= 4500 && TIMER_Done(SHR_NPC, "turtleBreakPush")
		&& SHR_NPC->client->ps.SHR_forcePowersKnown & 1 << FP_PUSH && enemy_dist < 128
		&& !(SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE))
	{
		TIMER_Set(SHR_NPC, "turtleBreakPush", Q_irand(8000, 12000));
#ifdef SP_GAME
		ForceThrow_MD(NPC, qfalse); // (turtle break only acts in g_SerenityJediEngineMode 2: the MD push)
		return qtrue;
	}
	// g_saberAIRhythm: the pause after a string of 2-3 swings (a riposte window still attacks)
	if (Jedi_RhythmHold(NPC) && NPC->client->ps.saberRiposteTime <= level.time)
	{
		return qfalse;
	}

	if (g_SerenityJediEngineMode->integer > 1 &&
		g_npc_is_smart &&
		g_npc_is_smart->integer != 0 &&
		NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY &&
		NPC->enemy &&
		NPC->enemy->client &&
		NPC->enemy->client->ps.blockPoints > BLOCKPOINTS_HALF)
	{// smart NPCs can try to attack right out of a parry or knockaway if their enemy has high blockpoints
#else
		ForceThrow(NPCS.NPC, qfalse);
		return qtrue;
	}
	// g_saberAIRhythm: the pause after a string of 2-3 swings (a riposte window still attacks)
	if (Jedi_RhythmHold(NPCS.NPC) && !(NPCS.NPC->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY))
	{
		return qfalse;
	}

	if (jedi_engine_mode > 1 &&
		g_npc_is_smart.integer != 0 &&
		NPCS.NPC->client->ps.saberFatigueChainCount < MISHAPLEVEL_HEAVY &&
		NPCS.NPC->enemy &&
		NPCS.NPC->enemy->client &&
		NPCS.NPC->enemy->client->ps.fd.blockPoints > BLOCKPOINTS_HALF)
	{// smart NPCs can try to attack right out of a parry or knockaway if their enemy has high blockpoints
#endif
		if ((PM_SaberInParry(SHR_NPC->client->ps.saberMove) ||
			PM_SaberInKnockaway(SHR_NPC->client->ps.saberMove)) &&
			!npc_is_staff_style(SHR_NPC) &&
			!npc_is_dual_style(SHR_NPC) &&
			SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// try to attack straight from a parry
			SHR_NPC->client->ps.weaponTime = 0;
			SHR_NPCInfo->shotTime = 0;
			SHR_NPC->attackDebounceTime = 0;
			SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
			if (SHR_SPSKILL > 1)
			{// on higher difficulties, try to follow-up with a quick attack
				Jedi_AdjustSaberAnimLevel(SHR_NPC, SS_FAST);
			}
			else
			{// on lower difficulties, just do a normal attack
				Jedi_AdjustSaberAnimLevel(SHR_NPC, Q_irand(SS_FAST, SS_MEDIUM)); // cinematic, harder hit to chew through block points
			}
			WeaponThink();
			return qtrue;
		}
	}

	// try to hit them if we can
	if (!enemy_in_striking_range)
	{
		return qfalse;
	}

	if (!TIMER_Done(SHR_NPC, "parryTime"))
	{
		return qfalse;
	}

	if (SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE)
	{
		// not allowed to attack
		return qfalse;
	}

#ifdef SP_GAME
	if (!(ucmd.buttons & BUTTON_ATTACK) &&
		!(ucmd.buttons & BUTTON_ALT_ATTACK) &&
		!(ucmd.buttons & BUTTON_FORCE_FOCUS))
	{
		if (g_SerenityJediEngineMode->integer > 1 &&
			/*g_spskill->integer > 1 &&*/
			g_npc_is_smart &&
			g_npc_is_smart->integer != 0)
		{
#else
	if (!(NPCS.ucmd.buttons & BUTTON_ATTACK) &&
		!(NPCS.ucmd.buttons & BUTTON_ALT_ATTACK) &&
		!(NPCS.ucmd.buttons & BUTTON_FORCEPOWER))
	{
		if (jedi_engine_mode > 1 &&
			/*g_npcspskill.integer > 1 &&*/
			g_npc_is_smart.integer != 0)
		{
#endif
			// smart NPCs not already attacking
			if (CanShoot(SHR_NPC->enemy, SHR_NPC))
			{
				if (SHR_NPC->s.weapon == WP_SABER)
				{
					// Try to attack
					Jedi_FaceEnemy(qtrue);

					if (!PM_SaberInAttack(SHR_NPC->client->ps.saberMove) && !jedi_saber_busy(SHR_NPC))
					{
						if (SHR_NPC->health <= 30 ||
							SHR_NPC->client->ps.SHR_forcePower < BLOCKPOINTS_THIRTY ||
							SHR_NPC->client->ps.SHR_blockPoints < BLOCKPOINTS_THIRTY)
						{
							// Back away while attacking...
							const int rand = irand(0, 100);

							if (rand < 20)
							{
								SHR_NPC->client->pers.cmd.rightmove = 64;
							}
							else if (rand < 40)
							{
								SHR_NPC->client->pers.cmd.rightmove = -64;
							}

							WeaponThink();

							if (rand > 90)
							{
								// Do a lunge, etc occasionally...
								SHR_NPC->client->pers.cmd.upmove = -127;
								SHR_NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
							}
						}
						else
						{
							const int rand = irand(0, 100);

							jedi_advance();

							if (rand < 20)
							{
								SHR_NPC->client->pers.cmd.rightmove = 64;
							}
							else if (rand < 40)
							{
								SHR_NPC->client->pers.cmd.rightmove = -64;
							}

							WeaponThink();

							if (rand > 90 &&
								SHR_NPC->client->ps.SHR_blockPoints < BLOCKPOINTS_HALF)
							{
								// Do a lunge, etc occasionally...
								SHR_NPC->client->pers.cmd.upmove = -127;
								SHR_NPC->client->pers.cmd.buttons |= BUTTON_ATTACK;
							}
						}
					}
					else
					{
						// Try to attack
						WeaponThink();
					}
				}
				else
				{
					// Try to attack
					if (SHR_NPC->health <= 30 ||
						SHR_NPC->client->ps.SHR_forcePower < BLOCKPOINTS_THIRTY ||
						SHR_NPC->client->ps.SHR_blockPoints < BLOCKPOINTS_THIRTY ||
						SHR_NPC->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HEAVYER)
					{
						// Back away while attacking...
						const int rand = irand(0, 100);

						if (!npc_is_jedi(SHR_NPC) && SHR_NPC->client->ps.weapon != WP_SABER)
						{
							// non Jedi handle their own attack/retreats...
							jedi_retreat();
						}

						if (npc_force_master(SHR_NPC) && SHR_NPC->client->ps.weapon != WP_SABER)
						{
							// non Jedi handle their own attack/retreats...
							jedi_retreat();
						}

						if (rand < 20)
						{
							SHR_NPC->client->pers.cmd.rightmove = 64;
						}
						else if (rand < 40)
						{
							SHR_NPC->client->pers.cmd.rightmove = -64;
						}

						WeaponThink();
					}
				}
			}
		}
		else
		{
			// Try to attack
			WeaponThink();
		}
	}

	if (SHR_ucmd.buttons & BUTTON_ATTACK && !NPC_Jumping())
	{
		// attacking
		if (!SHR_ucmd.rightmove)
		{
			// not already strafing
			if (!Q_irand(0, 3))
			{
				// 25% chance of doing this
				vec3_t right = { 0 }, dir2enemy = { 0 };

				AngleVectors(SHR_NPC->SHR_currentAngles, NULL, right, NULL);
				VectorSubtract(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentAngles, dir2enemy);
				if (DotProduct(right, dir2enemy) > 0)
				{
					// he's to my right, strafe left
					if (NPC_MoveDirClear(SHR_ucmd.forwardmove, -127, qfalse))
					{
						SHR_ucmd.rightmove = -127;
						VectorClear(SHR_NPC->client->ps.moveDir);
					}
				}
				else
				{
					// he's to my left, strafe right
					if (NPC_MoveDirClear(SHR_ucmd.forwardmove, 127, qfalse))
					{
						SHR_ucmd.rightmove = 127;
						VectorClear(SHR_NPC->client->ps.moveDir);
					}
				}
			}
		}
		return qtrue;
	}

	return qfalse;
		}

#ifdef SP_GAME
constexpr auto APEX_HEIGHT = 200.0f;
constexpr auto JUMP_SPEED = 200.0f;
#endif

static qboolean Jedi_Jump(vec3_t dest, const int goal_ent_num)
{
#ifdef SP_GAME
	if (true)
	{
#else
	if (qtrue)
	{
#endif
		float shot_speed = 300, best_impact_dist = Q3_INFINITE; //fireSpeed,
		vec3_t shot_vel = { 0 }, fail_case = { 0 };
		trace_t trace = { qfalse };
		trajectory_t tr = SHR_ZERO;
		int hit_count = 0;
#ifdef SP_GAME
		constexpr int max_hits = 7;
#else
		const int max_hits = 7;
#endif
		vec3_t bottom = { 0 };

		while (hit_count < max_hits)
		{
			vec3_t target_dir = { 0 };
			VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, target_dir);
			const float target_dist = VectorNormalize(target_dir);

			VectorScale(target_dir, shot_speed, shot_vel);
			float travel_time = target_dist / shot_speed;
			shot_vel[2] += travel_time * 0.5 * SHR_NPC->client->ps.gravity;

			if (!hit_count)
			{
				//save the first one as the worst case scenario
				VectorCopy(shot_vel, fail_case);
			}

#ifdef SP_GAME
			if (true)
			{
				vec3_t last_pos = { 0 };
				constexpr int time_step = 500;
#else
			if (qtrue)
			{
				vec3_t last_pos = { 0 };
				const int time_step = 500;
#endif
				//do a rough trace of the path
				qboolean blocked = qfalse;

				VectorCopy(SHR_NPC->SHR_currentOrigin, tr.trBase);
				VectorCopy(shot_vel, tr.trDelta);
				tr.trType = TR_GRAVITY;
				tr.trTime = level.time;
				travel_time *= 1000.0f;
				VectorCopy(SHR_NPC->SHR_currentOrigin, last_pos);

				for (int elapsed_time = time_step; elapsed_time < floor(travel_time) + time_step; elapsed_time +=
					time_step)
				{
					vec3_t test_pos = { 0 };
					if ((float)(elapsed_time) > travel_time)
					{
						//cap it
						elapsed_time = floor(travel_time);
					}
					EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
					if (test_pos[2] < last_pos[2])
					{
						//going down, ignore botclip
						SHR_Trace(&trace, last_pos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number, SHR_NPC->clipmask);
					}
					else
					{
						//going up, check for botclip
						SHR_Trace(&trace, last_pos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number,
							SHR_NPC->clipmask | CONTENTS_BOTCLIP);
					}

					if (trace.allsolid || trace.startsolid)
					{
						blocked = qtrue;
						break;
					}
					if (trace.fraction < 1.0f)
					{
						//hit something
						if (trace.entityNum == goal_ent_num)
						{
							break;
						}
						if (trace.contents & CONTENTS_BOTCLIP)
						{
							//hit a do-not-enter brush
							blocked = qtrue;
							break;
						}
						if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, dest) < 4096)
							//hit within 64 of desired location, should be okay
						{
							//close enough!
							break;
						}
						const float impact_dist = DistanceSquared(trace.endpos, dest);
						if (impact_dist < best_impact_dist)
						{
							best_impact_dist = impact_dist;
							VectorCopy(shot_vel, fail_case);
						}
						blocked = qtrue;
						break;
					}
					if (elapsed_time == floor(travel_time))
					{
						//reached end, all clear
						if (trace.fraction >= 1.0f)
						{
							VectorCopy(trace.endpos, bottom);
							bottom[2] -= 128;
							SHR_Trace(&trace, trace.endpos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, bottom, SHR_NPC->s.number, SHR_NPC->clipmask);
							if (trace.fraction >= 1.0f)
							{
								//would fall too far
								blocked = qtrue;
							}
						}
						break;
					}
					//all clear, try next slice
					VectorCopy(test_pos, last_pos);
				}
				if (blocked)
				{
					hit_count++;
					shot_speed = 300 + (hit_count - 2) * 100;
					if (hit_count >= 2)
					{
						//skip 300 since that was the first value we tested
						shot_speed += 100;
					}
				}
				else
				{
					//made it!
					break;
				}
			}
			}

		if (hit_count >= max_hits)
		{
			VectorCopy(fail_case, SHR_NPC->client->ps.velocity);
		}
		VectorCopy(shot_vel, SHR_NPC->client->ps.velocity);
		}
	return qtrue;
	}

static qboolean Jedi_TryJump(const gentity_t * goal)
{
	animFlags_t flags = Jedi_Animationstyletable(SHR_NPC);

	if (SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		return qfalse;
	}
	if (TIMER_Done(SHR_NPC, "jumpChaseDebounce"))
	{
		if (!goal->client || goal->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (!PM_InKnockDown(&SHR_NPC->client->ps) && !PM_InRoll(&SHR_NPC->client->ps))
			{
				//enemy is on terra firma
				vec3_t goal_diff = { 0 };
				VectorSubtract(goal->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, goal_diff);
				const float goal_z_diff = goal_diff[2];
				goal_diff[2] = 0;
				const float goal_xy_dist = VectorNormalize(goal_diff);
				if (goal_xy_dist < 550 && goal_z_diff > -400)
				{
					qboolean debounce = qfalse;
					if (SHR_NPC->health < 150 && (SHR_NPC->health < 30 && goal_z_diff < 0 || goal_z_diff < -128))
					{
						//don't jump, just walk off... doesn't help with ledges, though
						debounce = qtrue;
					}
					else if (goal_z_diff < 32 && goal_xy_dist < 200)
					{
						//what is their ideal jump height?
						SHR_ucmd.upmove = 127;
						debounce = qtrue;
					}
					else
					{
						if (goal_z_diff > 0 || goal_xy_dist > 128)
						{
							//Fake a force-jump
							//Screw it, just do my own calc & throw
							vec3_t dest = { 0 };
							VectorCopy(goal->SHR_currentOrigin, dest);
							if (goal == SHR_NPC->enemy)
							{
								int side_try = 0;
								while (side_try < 10)
								{
									//FIXME: make it so it doesn't try the same spot again?
									if (Q_irand(0, 1))
									{
										dest[0] += SHR_NPC->enemy->SHR_maxs[0] * 1.25;
									}
									else
									{
										dest[0] += SHR_NPC->enemy->SHR_mins[0] * 1.25;
									}
									if (Q_irand(0, 1))
									{
										dest[1] += SHR_NPC->enemy->SHR_maxs[1] * 1.25;
									}
									else
									{
										dest[1] += SHR_NPC->enemy->SHR_mins[1] * 1.25;
									}
									trace_t trace = { qfalse };
									vec3_t bottom = { 0 };
									VectorCopy(dest, bottom);
									bottom[2] -= 128;
									SHR_Trace(&trace, dest, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, bottom, goal->s.number, SHR_NPC->clipmask);
									if (trace.fraction < 1.0f)
									{
										//hit floor, okay to land here
										break;
									}
									side_try++;
								}
								if (side_try >= 10)
								{
									//screw it, just jump right at him?
									VectorCopy(goal->SHR_currentOrigin, dest);
								}
							}
							if (Jedi_Jump(dest, goal->s.number))
							{
								{
									int jump_anim = 0;
									if ((SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
										SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
										SHR_NPC->client->NPC_class == CLASS_JANGO ||
										SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
										|| (SHR_NPCInfo->rank != RANK_CREWMAN && SHR_NPCInfo->rank <= RANK_LT_JG))
									{
										//can't do acrobatics
#ifdef SP_GAME
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
#else
										if (BG_MasterAnimStyleActive())
										{
#endif
											if (flags.isVader == qtrue)
											{
												jump_anim = BOTH_FORCEJUMP1_VADER;
											}
											else if (flags.isPalpatine == qtrue)
											{
												jump_anim = BOTH_FORCEJUMP1_PAL;
											}
											else
											{
												jump_anim = BOTH_FORCEJUMP1;
											}
										}
										else
										{
											jump_anim = BOTH_FORCEJUMP1;
										}
										}
									else
									{
#ifdef SP_GAME
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
#else
										if (BG_MasterAnimStyleActive())
										{
#endif
											if (flags.isAnakin == qtrue)
											{
												jump_anim = BOTH_FLIP_F_ANI;
											}
											else if (flags.isGalenMarek == qtrue)
											{
												jump_anim = BOTH_FLIP_F_GALEN;
											}
											else
											{
												jump_anim = BOTH_FLIP_F;
											}
										}
										else
										{
											jump_anim = BOTH_FLIP_F;
										}
										}
									NPC_SetAnim(SHR_NPC, SETANIM_BOTH, jump_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									}

								SHR_NPC->client->ps.SHR_forceJumpZStart = SHR_NPC->SHR_currentOrigin[2];
								SHR_NPC->client->ps.pm_flags |= PMF_JUMPING;

								SHR_NPC->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
								SHR_NPC->client->ps.SHR_forcePowersActive |= 1 << FP_LEVITATION;

								if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
									SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
									SHR_NPC->client->NPC_class == CLASS_JANGO ||
									SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
								{
									G_SoundOnEnt(SHR_NPC, CHAN_ITEM, "sound/chars/boba/jeton.wav");
									SHR_NPC->client->jetPackTime = level.time + Q_irand(1000, 3000);
								}
								else
								{
									if (SHR_NPC->client->ps.SHR_forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
									{
										//short burst
										G_SoundOnEnt(SHR_NPC, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
									}
									else
									{
										//holding it
										G_SoundOnEnt(SHR_NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
									}
								}

								TIMER_Set(SHR_NPC, "forceJumpChasing", Q_irand(2000, 3000));
								debounce = qtrue;
									}
								}
							}
					if (debounce)
					{
						//Don't jump again for another 2 to 5 seconds
						TIMER_Set(SHR_NPC, "jumpChaseDebounce", Q_irand(2000, 5000));
						SHR_ucmd.forwardmove = 127;
						VectorClear(SHR_NPC->client->ps.moveDir);
						TIMER_Set(SHR_NPC, "duck", -level.time);
						return qtrue;
					}
						}
					}
				}
			}
	return qfalse;
		}

static qboolean Jedi_Jumping(const gentity_t * goal)
{
	if (!TIMER_Done(SHR_NPC, "forceJumpChasing") && goal)
	{
		//force-jumping at the enemy
#ifdef SP_GAME
		if (!(NPC->client->ps.pm_flags & PMF_JUMPING)
			&& !(NPC->client->ps.pm_flags & PMF_TRIGGER_PUSHED))
		{
#else
		if (!(NPCS.NPC->client->ps.pm_flags & PMF_JUMPING))
		{
#endif
			//landed
			TIMER_Set(SHR_NPC, "forceJumpChasing", 0);
		}
		else
		{
			NPC_FaceEntity(goal, qtrue);
			return qtrue;
		}
		}
	return qfalse;
	}

static void jedi_check_enemy_movement(const float enemy_dist)
{
	if (!SHR_NPC->enemy || !SHR_NPC->enemy->client)
	{
		return;
	}

#ifdef SP_GAME
	if (!(NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(NPC)))
	{
#else
	if (!(NPCS.NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER))
	{
#endif
		if (PM_KickingAnim(SHR_NPC->enemy->client->ps.legsAnim)
			&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
			//FIXME: I'm relatively close to him
			&& (SHR_NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_RL
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_BF
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_A7_KICK_S
				|| SHR_NPC->enemy->enemy && SHR_NPC->enemy->enemy == SHR_NPC)
			)
		{
			//run into the kick!
			SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
			VectorClear(SHR_NPC->client->ps.moveDir);
			jedi_advance();
		}
		else if (SHR_NPC->enemy->client->ps.torsoAnim == BOTH_A7_HILT
			|| SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_R
			|| SHR_NPC->enemy->client->ps.torsoAnim == BOTH_SLAP_L
			&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the hilt bash
			//FIXME : only if in front!
			SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
			VectorClear(SHR_NPC->client->ps.moveDir);
			jedi_advance();
		}
		else if ((SHR_NPC->enemy->client->ps.torsoAnim == BOTH_A6_FB
			|| SHR_NPC->enemy->client->ps.torsoAnim == BOTH_A6_LR)
			&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//run into the attack
			//FIXME : only if on R/L or F/B?
			SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
			VectorClear(SHR_NPC->client->ps.moveDir);
			jedi_advance();
		}
		else if (SHR_NPC->enemy->enemy && SHR_NPC->enemy->enemy == SHR_NPC)
		{
			//enemy is mad at *me*
			if (SHR_NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSLASHDOWN1
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_JUMPFLIPSTABDOWN
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_FLIP_ATTACK7)
			{
				//enemy is flipping over me
				if (Q_irand(0, SHR_NPCInfo->rank) < RANK_LT)
				{
					//be nice and stand still for him...
					SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
					VectorClear(SHR_NPC->client->ps.moveDir);
					SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
					TIMER_Set(SHR_NPC, "strafeLeft", -1);
					TIMER_Set(SHR_NPC, "strafeRight", -1);
					TIMER_Set(SHR_NPC, "noStrafe", Q_irand(500, 1000));
					TIMER_Set(SHR_NPC, "movenone", Q_irand(500, 1000));
					TIMER_Set(SHR_NPC, "movecenter", Q_irand(500, 1000));
				}
			}
			else if (SHR_NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_BACK1
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_RIGHT
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_WALL_FLIP_LEFT
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_LEFT_FLIP
				|| SHR_NPC->enemy->client->ps.legsAnim == BOTH_WALL_RUN_RIGHT_FLIP)
			{
				//he's flipping off a wall
				if (SHR_NPC->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					//still in air
					if (enemy_dist < 256)
					{
						//close
						if (Q_irand(0, SHR_NPCInfo->rank) < RANK_LT)
						{
							//be nice and stand still for him...
							//stop current movement
							SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
							VectorClear(SHR_NPC->client->ps.moveDir);
							SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
							TIMER_Set(SHR_NPC, "strafeLeft", -1);
							TIMER_Set(SHR_NPC, "strafeRight", -1);
							TIMER_Set(SHR_NPC, "noStrafe", Q_irand(500, 1000));
							TIMER_Set(SHR_NPC, "noturn", Q_irand(250, 500) * (3 - SHR_SPSKILL));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							VectorCopy(SHR_NPC->enemy->client->ps.velocity, enemyFwd);
							VectorNormalize(enemyFwd);
							VectorMA(SHR_NPC->enemy->SHR_currentOrigin, -64, enemyFwd, dest);
							VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, dir);
							if (VectorNormalize(dir) > 32)
							{
								G_UcmdMoveForDir(SHR_NPC, &SHR_ucmd, dir);
							}
							else
							{
								TIMER_Set(SHR_NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(SHR_NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
			else if (SHR_NPC->enemy->client->ps.legsAnim == BOTH_A2_STABBACK1)
			{
				//he's stabbing backwards
				if (enemy_dist < 256 && enemy_dist > 64)
				{
					//close
					if (!InFront(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentAngles, 0.0f))
					{
						//behind him
						if (!Q_irand(0, SHR_NPCInfo->rank))
						{
							//be nice and stand still for him...
							//stop current movement
							SHR_ucmd.forwardmove = SHR_ucmd.rightmove = SHR_ucmd.upmove = 0;
							VectorClear(SHR_NPC->client->ps.moveDir);
							SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
							TIMER_Set(SHR_NPC, "strafeLeft", -1);
							TIMER_Set(SHR_NPC, "strafeRight", -1);
							TIMER_Set(SHR_NPC, "noStrafe", Q_irand(500, 1000));

							vec3_t enemyFwd = { 0 }, dest = { 0 }, dir = { 0 };

							AngleVectors(SHR_NPC->enemy->SHR_currentAngles, enemyFwd, NULL, NULL);
							VectorMA(SHR_NPC->enemy->SHR_currentOrigin, -32, enemyFwd, dest);
							VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, dir);
							if (VectorNormalize(dir) > 64)
							{
								G_UcmdMoveForDir(SHR_NPC, &SHR_ucmd, dir);
							}
							else
							{
								TIMER_Set(SHR_NPC, "movenone", Q_irand(500, 1000));
								TIMER_Set(SHR_NPC, "movecenter", Q_irand(500, 1000));
							}
						}
					}
				}
			}
		}
	}
	//FIXME: also:
	//		If enemy doing wall flip, keep running forward
	//		If enemy doing back-attack and we're behind him keep running forward toward his back, don't strafe
	}

static void jedi_check_jumps(void)
{
	if (SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
	{
		SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
		SHR_ucmd.upmove = 0;
		return;
	}
	if (SHR_NPC->client->NPC_class == CLASS_GUARD)
	{
		SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
		SHR_ucmd.upmove = 0;
		return;
	}
	vec3_t jump_vel = { 0, 0, 0 };

	if (SHR_NPC->client->ps.SHR_forceJumpCharge)
	{
		WP_GetVelocityForForceJump(SHR_NPC, jump_vel, &SHR_ucmd);
	}
	else if (SHR_ucmd.upmove > 0)
	{
		VectorCopy(SHR_NPC->client->ps.velocity, jump_vel);
		jump_vel[2] = JUMP_VELOCITY;
	}
	else
	{
		return;
	}

	//NOTE: for now, we clear ucmd.forwardmove & ucmd.rightmove while in air to avoid jumps going awry...
	if (!jump_vel[0] && !jump_vel[1]) //FIXME: && !ucmd.forwardmove && !ucmd.rightmove?
	{
		//we assume a jump straight up is safe
		//gi.Printf( "(%d) jump straight up is safe\n", level.time );
		return;
	}
	//Now predict where this is going
	//in steps, keep evaluating the trajectory until the new z pos is <= than current z pos, trace down from there
	trace_t trace = { qfalse };
	trajectory_t tr = SHR_ZERO;
	vec3_t last_pos = { 0 }, bottom = { 0 };

	VectorCopy(SHR_NPC->SHR_currentOrigin, tr.trBase);
	VectorCopy(jump_vel, tr.trDelta);
	tr.trType = TR_GRAVITY;
	tr.trTime = level.time;
	VectorCopy(SHR_NPC->SHR_currentOrigin, last_pos);

	//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
	for (int elapsed_time = 500; elapsed_time <= 4000; elapsed_time += 500)
	{
		vec3_t test_pos = { 0 };
		EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
		//FIXME: account for PM_AirMove if ucmd.forwardmove and/or ucmd.rightmove is non-zero...
		if (test_pos[2] < last_pos[2])
		{
			//going down, don't check for BOTCLIP
			SHR_Trace(&trace, last_pos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number, SHR_NPC->clipmask); //FIXME: include CONTENTS_BOTCLIP?
		}
		else
		{
			//going up, check for BOTCLIP
			SHR_Trace(&trace, last_pos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, test_pos, SHR_NPC->s.number, SHR_NPC->clipmask | CONTENTS_BOTCLIP);
		}
		if (trace.allsolid || trace.startsolid)
		{
			//WTF?
			//FIXME: what do we do when we start INSIDE the CONTENTS_BOTCLIP?  Do the trace again without that clipmask?
			goto jump_unsafe;
		}
		if (trace.fraction < 1.0f)
		{
			//hit something
			if (trace.contents & CONTENTS_BOTCLIP)
			{
				//hit a do-not-enter brush
				goto jump_unsafe;
			}
			//FIXME: trace through func_glass?
			break;
		}
		VectorCopy(test_pos, last_pos);
	}
	//okay, reached end of jump, now trace down from here for a floor
	VectorCopy(trace.endpos, bottom);
	if (bottom[2] > SHR_NPC->SHR_currentOrigin[2])
	{
		//only care about dist down from current height or lower
		bottom[2] = SHR_NPC->SHR_currentOrigin[2];
	}
	else if (SHR_NPC->SHR_currentOrigin[2] - bottom[2] > 400)
	{
		//whoa, long drop, don't do it!
		//probably no floor at end of jump, so don't jump
		goto jump_unsafe;
	}
	bottom[2] -= 128;
	SHR_Trace(&trace, trace.endpos, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, bottom, SHR_NPC->s.number, SHR_NPC->clipmask);
	if (trace.allsolid || trace.startsolid || trace.fraction < 1.0f)
	{
		//hit ground!
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			//landed on an ent
			const gentity_t* groundEnt = &g_entities[trace.entityNum];
			if (groundEnt->SHR_svFlags & SVF_GLASS_BRUSH)
			{
				//don't land on breakable glass!
				goto jump_unsafe;
			}
		}
		return;
	}
jump_unsafe:
	//probably no floor at end of jump, so don't jump
	//gi.Printf( "(%d) unsafe jump cleared\n", level.time );
	SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
	SHR_ucmd.upmove = 0;
}

#ifdef SP_GAME
extern void RT_JetPackEffect(int duration);
#else
extern qboolean NPC_TryJump_Pos(const vec3_t pos, float max_xy_dist, float max_z_diff);
#endif

void RT_CheckJump(void)
{
	int jump_ent_num = ENTITYNUM_NONE;
	vec3_t jump_pos = { 0, 0, 0 };

	if (!SHR_NPCInfo->goalEntity)
	{
		if (SHR_NPC->enemy)
		{
			//FIXME: debounce this?
			if (TIMER_Done(SHR_NPC, "roamTime")
				&& Q_irand(0, 9))
			{
				//okay to try to find another spot to be
				int cp_flags = CP_CLEAR | CP_HAS_ROUTE; //must have a clear shot at enemy
				const float enemy_dist_sq = DistanceHorizontalSquared(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin);
				//FIXME: base these ranges on weapon
				if (enemy_dist_sq > 2048 * 2048)
				{
					//hmm, close in?
					cp_flags |= CP_APPROACH_ENEMY;
				}
				else if (enemy_dist_sq < 256 * 256)
				{
					//back off!
					cp_flags |= CP_RETREAT;
				}
				int send_flags = cp_flags;
				int cp = NPC_FindCombatPointRetry(SHR_NPC->SHR_currentOrigin,
					SHR_NPC->SHR_currentOrigin,
					SHR_NPC->SHR_currentOrigin,
					&send_flags,
					256,
					SHR_NPCInfo->lastFailedCombatPoint);
				if (cp == -1)
				{
					//try again, no route needed since we can rocket-jump to it!
					cp_flags &= ~CP_HAS_ROUTE;
					cp = NPC_FindCombatPointRetry(SHR_NPC->SHR_currentOrigin,
						SHR_NPC->SHR_currentOrigin,
						SHR_NPC->SHR_currentOrigin,
						&cp_flags,
						256,
						SHR_NPCInfo->lastFailedCombatPoint);
				}
				if (cp != -1)
				{
					NPC_SetMoveGoal(SHR_NPC, level.combatPoints[cp].origin, 8, qtrue, cp, NULL);
				}
				else
				{
					jump_ent_num = SHR_NPC->enemy->s.number;
					VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, jump_pos);
				}
				TIMER_Set(SHR_NPC, "roamTime", Q_irand(3000, 12000));
			}
			else
			{
				jump_ent_num = SHR_NPC->enemy->s.number;
				VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, jump_pos);
			}
		}
		else
		{
			return;
		}
	}
	else
	{
		jump_ent_num = SHR_NPCInfo->goalEntity->s.number;
		VectorCopy(SHR_NPCInfo->goalEntity->SHR_currentOrigin, jump_pos);
	}
	vec3_t vec2_goal = { 0 };
	VectorSubtract(jump_pos, SHR_NPC->SHR_currentOrigin, vec2_goal);
	if (fabs(vec2_goal[2]) < 32)
	{
		//not a big height diff, see how far it is
		vec2_goal[2] = 0;
		if (VectorLengthSquared(vec2_goal) < 256 * 256)
		{
			//too close!  Don't rocket-jump to it...
			return;
		}
	}
	//If we can't get straight at him
	if (!jedi_clear_path_to_spot(jump_pos, jump_ent_num))
	{
		//hunt him down
		if ((SHR_ClearLOSEnt(SHR_NPC->enemy) || SHR_NPCInfo->enemyLastSeenTime > level.time - 500)
			&& SHR_InFOVSpot(jump_pos, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.viewangles, 20, 60))
		{
#ifdef SP_GAME
			if (NPC_TryJump(jump_pos)) // Rocket Trooper
			{
				//just do the jetpack effect for a litte bit
				RT_JetPackEffect(Q_irand(800, 1500));
#else
			if (NPC_TryJump_Pos(jump_pos, 0, 0)) // Rocket Trooper (SP, DH 2026-11-03 NPC parity batch E)
			{
				//just do the jetpack effect for a litte bit
				G_PlayBoltedEffect(G_EffectIndex("rockettrooper/flameNEW"), NPCS.NPC, "*jet1");
				G_PlayBoltedEffect(G_EffectIndex("rockettrooper/flameNEW"), NPCS.NPC, "*jet2");
				G_SoundOnEnt(NPCS.NPC, CHAN_ITEM, "sound/chars/boba/bf_blast-off.wav");
#endif
				return;
			}
			}

		if (jedi_hunt() && !(SHR_NPCInfo->aiFlags & NPCAI_BLOCKED))
		{
			//can macro-navigate to him
			return;
#ifdef SP_GAME
		}
		//try to find a waypoint that can see enemy, jump from there
		if (STEER::HasBeenBlockedFor(NPC, 2000))
		{
			//try to jump to the blockedTargetPosition
			if (NPC_TryJump(NPCInfo->blockedTargetPosition)) // Rocket Trooper
			{
				//just do the jetpack effect for a litte bit
				RT_JetPackEffect(Q_irand(800, 1500));
			}
#endif
		}
		//try to find a waypoint that can see enemy, jump from there
		}
	}

#ifdef SP_GAME
////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////

extern cvar_t* g_saberAIStabDown;
#else
// 2026-11-15 (DH, item 367, g_saberAIStabDown 1, port of the SP change): a saber NPC whose enemy is knocked down goes
// in for the ground stab (LS_STABDOWN*) instead of standing over him. MP only gives the stab for an attack with
// forward and no sideways move while a knocked-down body is up to 164 units in front (PM_CheckStabDown), and NPCs
// mostly took the random quadrant attack instead (bg_saber.c), so it almost never came. A new knockdown is noticed
// after a short reaction time (easiest 0.9 s .. hardest 0.25 s, + 0-0.2 s), one try, then 1.5 - 2.5 s before the next.
static qboolean Jedi_EnemyLyingDown(const playerState_t * eps)
{
	switch (eps->legsAnim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
		return qtrue;
	default:
		return qfalse;
	}
}
#endif

// qtrue while this NPC is going for a ground stab: PM_CheckStabDown and PM_NPCSaberAttackFromQuad then skip
// their rank rolls, and Jedi_HoldAtSaberReach lets him step up to the body
qboolean Jedi_StabDownWanted(gentity_t * self)
{
#ifndef SP_GAME
	if (self && self->r.svFlags & SVF_BOT)
	{// saber bots too (item 368)
		return Bot_StabDownWanted(self->s.number);
	}
#endif
	if (!SHR_CVAR_SET(g_saberAIStabDown) || !SHR_CVAR(g_saberAIStabDown).integer || !self || !self->NPC || !self->client)
	{
		return qfalse;
	}
	return TIMER_Done(self, "stabDownGo") ? qfalse : qtrue;
}

static qboolean Jedi_TryStabDownEnemy(void)
{
#ifdef SP_GAME
	if (!g_saberAIStabDown || !g_saberAIStabDown->integer || !NPC || !NPC->client || !NPCInfo)
	{
		return qfalse;
	}
	if (g_SerenityJediEngineMode->integer != 2)
	{//MD 9: Serenity mode 2 only, like the other saber AI additions
		return qfalse;
	}

	gentity_t* enemy = NPC->enemy;
	playerState_t* ps = &NPC->client->ps;

	if (!enemy || !enemy->client || enemy->health <= 0
		|| !PM_InKnockDownOnGround(&enemy->client->ps) //not lying on the ground
		|| PM_InGetUpNoRoll(&enemy->client->ps) //already getting up
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| (ps->saber[0].saberFlags & SFL_NO_STABDOWN)
		|| (ps->dualSabers && (ps->saber[1].saberFlags & SFL_NO_STABDOWN))
		|| in_camera
		|| (NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| ps->saberLockTime > level.time)
	{
		TIMER_Set(NPC, "stabDownGo", -level.time);
		return qfalse;
	}

	// he has to lie about on my level (PM_CheckStabDown: no more than 20 above me) and not too far away
	const float z_diff = enemy->currentOrigin[2] - NPC->currentOrigin[2];
	vec3_t to_enemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float edge_dist = VectorNormalize(to_enemy) - (NPC->maxs[0] + enemy->maxs[0]);
#else
	gentity_t* npc = NPCS.NPC;
	gentity_t* enemy = NULL;
	playerState_t* ps = NULL;
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	static const int react_time[4] = { 900, 600, 400, 250 };
	int skill = 0;

	if (!g_saberAIStabDown.integer || !npc || !npc->client || !NPCS.NPCInfo)
	{
		return qfalse;
	}

	enemy = npc->enemy;
	ps = &npc->client->ps;

	if (!enemy || !enemy->client || enemy->health <= 0
		|| !Jedi_EnemyLyingDown(&enemy->client->ps)
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| (npc->client->saber[0].saberFlags & SFL_NO_STABDOWN)
		|| (npc->client->saber[1].model[0] && (npc->client->saber[1].saberFlags & SFL_NO_STABDOWN))
		|| in_camera
		|| (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| ps->saberLockTime > level.time
		|| jedi_cultist_destroyer(npc))
	{
		TIMER_Set(npc, "stabDownGo", -level.time);
		return qfalse;
	}

	// he has to lie about on my level and not too far away
	z_diff = enemy->r.currentOrigin[2] - npc->r.currentOrigin[2];
	VectorSubtract(enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (npc->r.maxs[0] + enemy->r.maxs[0]);
#endif

	if (z_diff > 20.0f || z_diff < -48.0f || edge_dist > 256.0f)
	{
#ifdef SP_GAME
		TIMER_Set(NPC, "stabDownGo", -level.time);
		return qfalse;
	}

	// a new knockdown: react after a moment (stabDownSeen runs out 0.3 s after he was last seen down)
	if (TIMER_Done(NPC, "stabDownSeen"))
	{
		static constexpr int react_time[4] = { 900, 600, 400, 250 };
		const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
		TIMER_Set(NPC, "stabDownReact", react_time[skill] + Q_irand(0, 200));
	}
	TIMER_Set(NPC, "stabDownSeen", 300);

	if (!TIMER_Done(NPC, "stabDownReact") || !TIMER_Done(NPC, "stabDownCooldown"))
	{
		return qfalse;
	}

	TIMER_Set(NPC, "stabDownGo", 500);
#else
		TIMER_Set(npc, "stabDownGo", -level.time);
		return qfalse;
}

	// a new knockdown: react after a moment (stabDownSeen runs out 0.3 s after he was last seen down)
	if (TIMER_Done(npc, "stabDownSeen"))
	{
		skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);
		TIMER_Set(npc, "stabDownReact", react_time[skill] + Q_irand(0, 200));
	}
	TIMER_Set(npc, "stabDownSeen", 300);

	if (!TIMER_Done(npc, "stabDownReact") || !TIMER_Done(npc, "stabDownCooldown"))
	{
		return qfalse;
	}

	TIMER_Set(npc, "stabDownGo", 500);
#endif

	// jedi_combat returns right after this, so keep the enemy's last seen spot current here
	VectorCopy(enemy->SHR_currentOrigin, SHR_NPCInfo->enemyLastSeenLocation);
	SHR_NPCInfo->enemyLastSeenTime = level.time;

	// face him and close in: no strafing, no jumping, no block stance
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
#ifdef SP_GAME
	ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
	SHR_ucmd.rightmove = 0;
	SHR_ucmd.upmove = 0;
	ucmd.forwardmove = edge_dist > 16.0f ? 127 : 0;
#else
	NPCS.ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK);
	SHR_ucmd.rightmove = 0;
	SHR_ucmd.upmove = 0;
	NPCS.ucmd.forwardmove = 127; // the stab needs a forward attack (bg_saber.c PM_SaberAttackForMovement)
#endif
	if (edge_dist > 96.0f)
	{
		SHR_ucmd.buttons &= ~BUTTON_WALKING;
	}
	else
	{
		SHR_ucmd.buttons |= BUTTON_WALKING;
	}

#ifdef SP_GAME
	vec3_t fwd = { 0 };
	const vec3_t yaw_angles = { 0, ps->viewangles[YAW], 0 };
#else
	VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
#endif
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (edge_dist <= 64.0f
		&& DotProduct(fwd, to_enemy) > 0.8f
		&& ps->weaponTime <= 0
		&& !PM_SaberInAttack(ps->saberMove)
		&& !PM_SaberInStart(ps->saberMove))
	{//in reach and facing him: stab down
		SHR_ucmd.buttons |= BUTTON_ATTACK;
#ifdef SP_GAME
		TIMER_Set(NPC, "stabDownCooldown", Q_irand(1500, 2500));

		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
			gi.Printf(S_COLOR_GREEN"%s: enemy is down, stab down (%.0f away)\n", NPC->NPC_type, edge_dist);
		}
	}
	return qtrue;
}

// qtrue while this NPC commits to a DFA: bg_pmove.cpp PM_NPCSmartDFAMove then gives him the DFA for his style, and
// the old random NPC DFA paths stay shut while g_saberAIDFA is on
static qboolean Jedi_SmartDFAOn()
{
	if (!g_saberAIDFA || !g_saberAIDFA->integer)
	{
		return qfalse;
	}
	if (g_SerenityJediEngineMode->integer != 2)
	{//MD 9: Serenity mode 2 only, like the other saber AI additions
		return qfalse;
	}
	return qtrue;
}

qboolean Jedi_DFAWanted(gentity_t * self)
{
	if (!Jedi_SmartDFAOn() || !self || !self->NPC || !self->client)
	{
#else
		TIMER_Set(npc, "stabDownCooldown", Q_irand(1500, 2500));

		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
			Com_Printf(S_COLOR_GREEN"%s: enemy is down, stab down (%.0f away)\n", npc->NPC_type, edge_dist);
		}
	}
	return qtrue;
}

qboolean Jedi_SmartDFAOn(void)
{
	return g_saberAIDFA.integer ? qtrue : qfalse;
}

// qtrue while this NPC / bot commits to a DFA
qboolean Jedi_DFAWanted(gentity_t * self)
{
	if (!g_saberAIDFA.integer || !self || !self->client)
	{
		return qfalse;
	}
	if (self->r.svFlags & SVF_BOT)
	{
		return Bot_DFAWanted(self->s.number);
	}
	if (!self->NPC)
	{
#endif
		return qfalse;
	}
	return TIMER_Done(self, "dfaGo") ? qfalse : qtrue;
}

#ifdef SP_GAME
// how good a DFA chance the enemy gives right now: 0 none, 1 slight, 2 good, 3 wide open
static int Jedi_DFAEnemyOpening(gentity_t * enemy, const char** why)
{
	playerState_t* eps = &enemy->client->ps;

	if (enemy->s.weapon != WP_SABER || !eps->SaberActive() || eps->saberInFlight)
	{//can't parry a saber coming down on him
#else
// does this saber user's style have an overhead DFA (single saber, strong / desann / blaster / medium / fast / tavion)
qboolean Jedi_DFAStyle(const gentity_t * self)
{
	int style = 0;

	if (!self || !self->client || self->client->saber[1].model[0])
	{
		return qfalse;
	}
	style = self->client->ps.fd.saberAnimLevel;
	return style == SS_STRONG || style == SS_DESANN || style == SS_BLASTER
		|| style == SS_MEDIUM || style == SS_FAST || style == SS_TAVION ? qtrue : qfalse;
}

// how good a DFA chance the enemy gives "self" right now: 0 none, 1 slight, 2 good, 3 wide open (NPCs and bots)
int Jedi_DFAEnemyOpening(gentity_t * self, gentity_t * enemy, const char** why)
{
	playerState_t* eps = &enemy->client->ps;
	vec3_t enemy_angles = { 0 };

	if (eps->weapon != WP_SABER || eps->saberHolstered == 2 || eps->saberInFlight)
	{//can't parry a saber coming down on him
#endif
		* why = "no saber up";
		return 1;
	}
	if (PM_SaberInBrokenParry(eps->saberMove))
	{
		*why = "guard broken";
		return 3;
	}
	if (PM_StaggerAnim(eps->torsoAnim) || PM_StaggerAnim(eps->legsAnim))
	{
		*why = "staggered";
		return 3;
	}
	if (PM_SaberInStart(eps->saberMove) || PM_SaberInAttack(eps->saberMove)
		|| PM_SaberInSpecialAttack(eps->torsoAnim))
	{//never leap into his swing
		return 0;
	}
	if (PM_SaberInBounce(eps->saberMove))
	{
		*why = "his swing bounced";
		return 3;
	}
	if (eps->SHR_blockPoints < BLOCKPOINTS_THIRTY)
	{
		*why = "low block points";
		return 2;
	}
	if (eps->saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
	{//a swing spammer: make him pay
		*why = "worn out";
		return 2;
	}
	if (WP_SaberAIEnemyTurtling(enemy))
	{//a fresh blocker holding his guard: a DFA would just be blocked
		return 0;
	}
#ifdef SP_GAME
	vec3_t enemy_angles = { 0 };
#endif
	VectorSet(enemy_angles, 0, eps->viewangles[YAW], 0);
#ifdef SP_GAME
	if (!InFront(NPC->currentOrigin, enemy->currentOrigin, enemy_angles, -0.2f))
	{
#else
	if (!InFront(self->r.currentOrigin, enemy->r.currentOrigin, enemy_angles, -0.2f))
	{
#endif
		* why = "back turned";
		return 2;
	}
	if (PM_SaberInReturn(eps->saberMove))
	{
		*why = "recovering from his swing";
		return 1;
	}
	return 0;
	}

#ifdef SP_GAME
static qboolean Jedi_TryDFA(void)
{
	if (!Jedi_SmartDFAOn() || !NPC || !NPC->client || !NPCInfo)
	{
		return qfalse;
	}
	gentity_t* enemy = NPC->enemy;
	playerState_t* ps = &NPC->client->ps;

	// my style has an overhead DFA: strong / desann / blaster leap slash, medium flip slash, fast / tavion flip stab
	const qboolean dfa_style = !ps->dualSabers
		&& (ps->saberAnimLevel == SS_STRONG || ps->saberAnimLevel == SS_DESANN || ps->saberAnimLevel == SS_BLASTER
			|| ps->saberAnimLevel == SS_MEDIUM || ps->saberAnimLevel == SS_FAST || ps->saberAnimLevel == SS_TAVION)
		? qtrue : qfalse;

	if (!dfa_style
		|| !enemy || !enemy->client || enemy->health <= 0
		|| enemy->client->ps.groundEntityNum == ENTITYNUM_NONE //he's in the air
		|| PM_InKnockDown(&enemy->client->ps) || PM_InRoll(&enemy->client->ps) //the ground stab (item 367) is for that
		|| enemy->maxs[2] <= 12 //too low to leap at
		|| ps->weapon != WP_SABER || !ps->SaberActive() || ps->saberInFlight
		|| ps->saber[0].jumpAtkFwdMove == LS_NONE //this saber cancels the jump attack
		|| ps->forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_1 //can't force jump
		|| ps->forceRageRecoveryTime > level.time
		|| (NPC->flags & FL_LOCK_PLAYER_WEAPONS)
		|| NPCInfo->rank == RANK_CIVILIAN || NPCInfo->rank == RANK_ENSIGN //never did specials
		|| in_camera
		|| (NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| PM_StaggerAnim(ps->torsoAnim) || PM_SaberInBrokenParry(ps->saberMove)
		|| ps->saberLockTime > level.time
		|| Jedi_WaitForBlockCycle())
	{
		TIMER_Set(NPC, "dfaGo", -level.time);
		return qfalse;
	}

	if (!TIMER_Done(NPC, "dfaGo"))
	{//committed last frame: the jump is on its way
		return qfalse;
	}

	// distance edge to edge, same level
	const float z_diff = enemy->currentOrigin[2] - NPC->currentOrigin[2];
	vec3_t to_enemy = { 0 };
	VectorSubtract(enemy->currentOrigin, NPC->currentOrigin, to_enemy);
	to_enemy[2] = 0;
	const float edge_dist = VectorNormalize(to_enemy) - (NPC->maxs[0] + enemy->maxs[0]);

	const char* why = "";
	const int opening = edge_dist >= 16.0f && edge_dist <= 112.0f && z_diff <= 32.0f && z_diff >= -24.0f
		? Jedi_DFAEnemyOpening(enemy, &why) : 0;

	if (!opening)
	{
		return qfalse;
	}

	// a new opening: react after a moment (dfaSeen runs out 0.3 s after it was last seen)
	const int skill = G_DynSkill(g_spskill->integer < 0 ? 0 : g_spskill->integer > 3 ? 3 : g_spskill->integer);
	if (TIMER_Done(NPC, "dfaSeen"))
	{
		static constexpr int react_time[4] = { 700, 500, 350, 250 };
		TIMER_Set(NPC, "dfaReact", react_time[skill] + Q_irand(0, 150));
		TIMER_Set(NPC, "dfaArmed", -level.time);
	}
	TIMER_Set(NPC, "dfaSeen", 300);

	if (!TIMER_Done(NPC, "dfaReact") || !TIMER_Done(NPC, "dfaCooldown"))
	{
		return qfalse;
	}

	// one roll per opening: quality x rank x skill
	int rank_pct = 0;
#else
// a clear path for the leap: nothing between us at jump height, room above me
qboolean Jedi_DFAPathClear(gentity_t * self, const gentity_t * enemy)
{
	trace_t trace = { 0 };
	vec3_t start = { 0 }, end = { 0 };

	VectorCopy(self->r.currentOrigin, start);
	start[2] += 24.0f;
	VectorCopy(enemy->r.currentOrigin, end);
	end[2] += 24.0f;
	trap->Trace(&trace, start, self->r.mins, self->r.maxs, end, self->s.number, self->clipmask, qfalse, 0, 0);
	if (trace.allsolid || trace.startsolid || (trace.fraction < 1.0f && trace.entityNum != enemy->s.number))
	{
		return qfalse;
	}
	VectorCopy(self->r.currentOrigin, end);
	end[2] += 64.0f;
	trap->Trace(&trace, self->r.currentOrigin, self->r.mins, self->r.maxs, end, self->s.number, self->clipmask, qfalse, 0, 0);
	return trace.fraction < 1.0f ? qfalse : qtrue;
}

static qboolean Jedi_TryDFA(void)
{
	gentity_t* npc = NPCS.NPC;
	gentity_t* enemy = NULL;
	playerState_t* ps = NULL;
	vec3_t to_enemy = { 0 }, fwd = { 0 }, yaw_angles = { 0 };
	float z_diff = 0, edge_dist = 0;
	const char* why = "";
	int opening = 0, skill = 0, rank_pct = 0, chance = 0;
	static const int react_time[4] = { 700, 500, 350, 250 };
	static const int skill_pct[4] = { 50, 75, 100, 115 };
	static const int opening_pct[4] = { 0, 30, 60, 90 };
	static const int cooldown_min[4] = { 9000, 7000, 5000, 4000 };

	if (!g_saberAIDFA.integer || !npc || !npc->client || !NPCS.NPCInfo)
	{
		return qfalse;
	}

	enemy = npc->enemy;
	ps = &npc->client->ps;

	if (!Jedi_DFAStyle(npc)
		|| !enemy || !enemy->client || enemy->health <= 0
		|| enemy->client->ps.groundEntityNum == ENTITYNUM_NONE //he's in the air
		|| PM_InKnockDown(&enemy->client->ps) || PM_InRoll(&enemy->client->ps) //the ground stab (item 367) is for that
		|| enemy->r.maxs[2] <= 12 //too low to leap at
		|| ps->weapon != WP_SABER || ps->saberHolstered == 2 || ps->saberInFlight
		|| npc->client->saber[0].jumpAtkFwdMove == LS_NONE //this saber cancels the jump attack
		|| ps->fd.forcePowerLevel[FP_LEVITATION] <= FORCE_LEVEL_1 //can't force jump
		|| ps->fd.forceRageRecoveryTime > level.time
		|| NPCS.NPCInfo->rank == RANK_CIVILIAN || NPCS.NPCInfo->rank == RANK_ENSIGN //never did specials
		|| in_camera
		|| (NPCS.NPCInfo->scriptFlags & SCF_DONT_FIRE)
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| PM_InKnockDown(ps) || PM_InGetUp(ps) || PM_InRoll(ps)
		|| PM_StaggerAnim(ps->torsoAnim) || PM_SaberInBrokenParry(ps->saberMove)
		|| ps->saberLockTime > level.time
		|| jedi_cultist_destroyer(npc)
		|| Jedi_WaitForBlockCycle())
	{
		TIMER_Set(npc, "dfaGo", -level.time);
		return qfalse;
	}

	if (!TIMER_Done(npc, "dfaGo"))
	{//committed last frame: the jump is on its way
		return qfalse;
	}

	// distance edge to edge, same level
	z_diff = enemy->r.currentOrigin[2] - npc->r.currentOrigin[2];
	VectorSubtract(enemy->r.currentOrigin, npc->r.currentOrigin, to_enemy);
	to_enemy[2] = 0;
	edge_dist = VectorNormalize(to_enemy) - (npc->r.maxs[0] + enemy->r.maxs[0]);

	opening = edge_dist >= 16.0f && edge_dist <= 112.0f && z_diff <= 32.0f && z_diff >= -24.0f
		? Jedi_DFAEnemyOpening(npc, enemy, &why) : 0;

	if (!opening)
	{
		return qfalse;
	}

	// a new opening: react after a moment (dfaSeen runs out 0.3 s after it was last seen)
	skill = G_DynSkill(g_npcspskill.integer < 0 ? 0 : g_npcspskill.integer > 3 ? 3 : g_npcspskill.integer);
	if (TIMER_Done(npc, "dfaSeen"))
	{
		TIMER_Set(npc, "dfaReact", react_time[skill] + Q_irand(0, 150));
		TIMER_Set(npc, "dfaArmed", -level.time);
	}
	TIMER_Set(npc, "dfaSeen", 300);

	if (!TIMER_Done(npc, "dfaReact") || !TIMER_Done(npc, "dfaCooldown"))
	{
		return qfalse;
	}
#endif

	// one roll per opening: quality x rank x skill
	switch (SHR_NPCInfo->rank)
	{
	case RANK_CREWMAN: rank_pct = 80; break; //acrobats
	case RANK_LT_JG: rank_pct = 35; break;
	case RANK_LT: rank_pct = 50; break;
	case RANK_LT_COMM: rank_pct = 65; break;
	case RANK_COMMANDER: rank_pct = 80; break;
	case RANK_CAPTAIN: rank_pct = 100; break;
	default: rank_pct = 0; break;
	}
#ifdef SP_GAME
	static constexpr int skill_pct[4] = { 50, 75, 100, 115 };
	static constexpr int opening_pct[4] = { 0, 30, 60, 90 };
	const int chance = opening_pct[opening] * rank_pct / 100 * skill_pct[skill] / 100;

	if (TIMER_Done(NPC, "dfaArmed"))
	{//not decided yet
		if (!TIMER_Done(NPC, "dfaRolled"))
		{
			return qfalse;
		}
		if (Q_irand(1, 100) > chance)
		{
			TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
			return qfalse;
		}
		TIMER_Set(NPC, "dfaArmed", 800); //decided: leap as soon as I'm ready, while the opening lasts
	}

	// a clear path for the leap: nothing between us at jump height, room above me
	trace_t trace = { qfalse };
	vec3_t start = { 0 }, end = { 0 };
	VectorCopy(NPC->currentOrigin, start);
	start[2] += 24.0f;
	VectorCopy(enemy->currentOrigin, end);
	end[2] += 24.0f;
	gi.trace(&trace, start, NPC->mins, NPC->maxs, end, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0), 0);
	if (trace.allsolid || trace.startsolid || (trace.fraction < 1.0f && trace.entityNum != enemy->s.number))
	{
		TIMER_Set(NPC, "dfaArmed", -level.time);
		TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}
	VectorCopy(NPC->currentOrigin, end);
	end[2] += 64.0f;
	gi.trace(&trace, NPC->currentOrigin, NPC->mins, NPC->maxs, end, NPC->s.number, NPC->clipmask, static_cast<EG2_Collision>(0), 0);
	if (trace.fraction < 1.0f)
	{
		TIMER_Set(NPC, "dfaArmed", -level.time);
		TIMER_Set(NPC, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}

	// must face him for the leap: turn now, leap on a later frame
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);

	vec3_t fwd = { 0 };
	const vec3_t yaw_angles = { 0, ps->viewangles[YAW], 0 };
#else
	chance = opening_pct[opening] * rank_pct / 100 * skill_pct[skill] / 100;

	if (TIMER_Done(npc, "dfaArmed"))
	{//not decided yet
		if (!TIMER_Done(npc, "dfaRolled"))
		{
			return qfalse;
		}
		if (Q_irand(1, 100) > chance)
		{
			TIMER_Set(npc, "dfaRolled", Q_irand(1500, 2500));
			return qfalse;
		}
		TIMER_Set(npc, "dfaArmed", 800); //decided: leap as soon as I'm ready, while the opening lasts
	}

	if (!Jedi_DFAPathClear(npc, enemy))
	{
		TIMER_Set(npc, "dfaArmed", -level.time);
		TIMER_Set(npc, "dfaRolled", Q_irand(1500, 2500));
		return qfalse;
	}

	// must face him for the leap: turn now, leap on a later frame
	Jedi_FaceEnemy(qtrue);
	NPC_UpdateAngles(qtrue, qtrue);

	VectorSet(yaw_angles, 0, ps->viewangles[YAW], 0);
#endif
	AngleVectors(yaw_angles, fwd, NULL, NULL);

	if (DotProduct(fwd, to_enemy) < 0.85f
		|| ps->weaponTime > 0
		|| PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove)
		|| PM_SaberInTransitionAny(ps->saberMove) || PM_SaberInSpecialAttack(ps->torsoAnim)
		|| PM_InSpecialJump(ps->legsAnim))
	{//not ready yet: the decision stands while the opening lasts (dfaArmed)
		return qfalse;
	}

#ifdef SP_GAME
	// leap: attack with forward and nothing else (PM_Can_Do_Kill_Move), the pmove does the jump
	static constexpr int cooldown_min[4] = { 9000, 7000, 5000, 4000 };
	TIMER_Set(NPC, "dfaGo", 300);
	TIMER_Set(NPC, "dfaArmed", -level.time);
	TIMER_Set(NPC, "dfaCooldown", Q_irand(cooldown_min[skill], cooldown_min[skill] + 3000));
#else
	// leap: attack with forward and nothing else, bg_saber.c PM_NPCSmartDFAMove does the jump
	TIMER_Set(npc, "dfaGo", 300);
	TIMER_Set(npc, "dfaArmed", -level.time);
	TIMER_Set(npc, "dfaCooldown", Q_irand(cooldown_min[skill], cooldown_min[skill] + 3000));
#endif

	VectorCopy(enemy->SHR_currentOrigin, SHR_NPCInfo->enemyLastSeenLocation);
	SHR_NPCInfo->enemyLastSeenTime = level.time;
	VectorClear(ps->moveDir);
	ps->ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);
#ifdef SP_GAME
	ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS | BUTTON_WALKING);
#else
	NPCS.ucmd.buttons &= ~(BUTTON_BLOCK | BUTTON_ALT_ATTACK | BUTTON_WALKING);
#endif
	SHR_ucmd.buttons |= BUTTON_ATTACK;
	SHR_ucmd.forwardmove = 127;
	SHR_ucmd.rightmove = 0;
	SHR_ucmd.upmove = 0;

	if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
	{
#ifdef SP_GAME
		gi.Printf(S_COLOR_GREEN"%s: DFA, enemy %s (%.0f away, %d%%)\n", NPC->NPC_type, why, edge_dist, chance);
	}
	return qtrue;
}
#else
		Com_Printf(S_COLOR_GREEN"%s: DFA, enemy %s (%.0f away, %d%%)\n", npc->NPC_type, why, edge_dist, chance);
}
	return qtrue;
}
#endif

static void jedi_combat(void)
{
	vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
	float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

	// See where enemy will be 300 ms from now
	jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);
	Jedi_NoteSeenSpot(); // (2026-12-21) where the enemy is really seen, for Jedi_Track

	if (Jedi_TryStabDownEnemy())
	{//enemy is down: going in for the ground stab (item 367)
		return;
	}

	if (Jedi_TryDFA())
	{//the enemy is open and in leaping range: death from above (item 369)
		return;
	}

	// ----------------------------------------------------------------------
	// GLOBAL BLOCK STANCE OVERRIDE
	// If this NPC should be blocking, hold position and face the enemy.
	// This MUST run before any movement / spacing logic.
	// ----------------------------------------------------------------------
	const qboolean in_block_stance = NPC_Should_Block(SHR_NPC);

	if (in_block_stance == qtrue)
	{
		// Mark stance flag
		if ((SHR_NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) == 0)
		{
			SHR_NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKSTANCE);
		}

		// Face the enemy while blocking
		if (SHR_NPC->enemy != NULL)
		{
			Jedi_FaceEnemy(qtrue);
			NPC_UpdateAngles(qtrue, qtrue);
		}

		// Hold position: the movement/spacing logic below is skipped, but the NPC still faces,
		// parries, evades and decides to attack. (This used to return here, so an NPC in block
		// stance never reached Jedi_AttackDecide and stopped attacking at close range.)
	}
	else
	{
		// Not blocking this frame ? ensure stance flag is clear
		SHR_NPC->client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKSTANCE);

		if (enemy_dist < 150.0f && (SHR_NPC->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) == 0)
		{
			SHR_NPC->client->ps.ManualBlockingFlags |= (1 << MBF_NPCBLOCKING);
		}
	}

	if (NPC_Jumping())
	{
		// I'm in the middle of a jump, so just see if I should attack
		Jedi_AttackDecide(enemy_dist);
		return;
	}

	// Block stance holds position only once the enemy is in striking range: holding at the stance
	// distance (128) left the NPC just out of reach, so it never attacked and never closed in.
	if (!(in_block_stance == qtrue && enemy_in_striking_range == qtrue) && TIMER_Done(SHR_NPC, "allyJediDelay"))
	{
		if ((!(SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_GRIP) ||
			SHR_NPC->client->ps.SHR_forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_GRASP) ||
				SHR_NPC->client->ps.SHR_forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{
			// not gripping
			// If we can't get straight at him
			if (jedi_clear_path_to_spot(enemy_dest, SHR_NPC->enemy->s.number) == qfalse)
			{
				// hunt him down
				if ((SHR_ClearLOSEnt(SHR_NPC->enemy) == qtrue ||
					SHR_NPCInfo->enemyLastSeenTime > level.time - 500) &&
					NPC_FaceEnemy(qtrue))
				{
					if (SHR_NPC->client != NULL &&
						(SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
							SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
							SHR_NPC->client->NPC_class == CLASS_JANGO ||
							SHR_NPC->client->NPC_class == CLASS_JANGODUAL))
					{
						Boba_FireDecide();
					}
				}

				// Check for evasion
				if (TIMER_Done(SHR_NPC, "parryTime"))
				{
					// finished parrying
					if (SHR_NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
						SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
					{
						// wasn't blocked myself
						SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
					}
				}

				if (jedi_hunt() == qtrue && (SHR_NPCInfo->aiFlags & NPCAI_BLOCKED) == 0)
				{
					// can macro-navigate to him
					if (enemy_dist < 384.0f &&
						Q_irand(0, 10) == 0 &&
#ifdef SP_GAME
						NPCInfo->blockedSpeechDebounceTime < level.time &&
						jediSpeechDebounceTime[NPC->client->playerTeam] < level.time &&
						NPC_ClearLOS(NPC->enemy) == qfalse)
					{
						G_AddVoiceEvent(SHR_NPC, Q_irand(EV_JLOST1, EV_JLOST3), 3000);
						jediSpeechDebounceTime[NPC->client->playerTeam] =
							NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
#else
						NPCS.NPCInfo->blockedSpeechDebounceTime < level.time&&
						jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] < level.time&&
						NPC_ClearLOS4(NPCS.NPC->enemy) == qfalse)
					{
						G_AddVoiceEvent(SHR_NPC, Q_irand(EV_JLOST1, EV_JLOST3), 3000);
						jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] =
							NPCS.NPCInfo->blockedSpeechDebounceTime = level.time + 3000;
#endif
					}

					if (SHR_NPC->client != NULL &&
						(SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
							SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
							SHR_NPC->client->NPC_class == CLASS_JANGO ||
							SHR_NPC->client->NPC_class == CLASS_JANGODUAL))
					{
						Boba_FireDecide();
					}

					return;
					}
				else if (Jedi_Track())
				{
					return;
				}
#ifdef SP_GAME
				if (NPC->s.weapon == WP_SABER && (g_SerenityJediEngineMode->integer > 1) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0))
				{
#else
				if (NPCS.NPC->s.weapon == WP_SABER && (jedi_engine_mode > 1) && (g_npc_is_smart.integer != 0))
				{
#endif
					if (SHR_NPCInfo->aiFlags & NPCAI_BLOCKED)
					{//been blocked for a little while, try something else
						gentity_t* temp_goal = G_Spawn();
#ifdef SP_GAME
						G_SetOrigin(temp_goal, NPCInfo->blockedTargetPosition);
#else
						G_SetOrigin(temp_goal, NPCS.NPCInfo->blockedDest);
#endif
						SHR_LinkEntity(temp_goal);
						if (Jedi_TryJump(temp_goal))
						{
							//going to jump to the dest
							G_FreeEntity(temp_goal);
							return;
						}
						G_FreeEntity(temp_goal);
#ifdef SP_GAME
					}
					else if (STEER::HasBeenBlockedFor(NPC, 2000))
					{//try to jump to the blockedDest
						if (NPCInfo->blockedTargetEntity)
						{
							NPC_TryJump(NPCInfo->blockedTargetEntity);
						}
						else
						{
							NPC_TryJump(NPCInfo->blockedTargetPosition);
						}
#endif
					}
				}
				}
				}
		// else, we can see him or we can't track him at all

		// every few seconds, decide if we should advance or retreat
		jedi_combat_timers_update((int)enemy_dist);

		// maintain a distance from enemy appropriate for our aggression level
		Jedi_CombatDistance((int)enemy_dist);
			}

	if (SHR_NPC->client->NPC_class != CLASS_BOBAFETT &&
		SHR_NPC->client->NPC_class != CLASS_MANDALORIAN &&
		SHR_NPC->client->NPC_class != CLASS_JANGO &&
		SHR_NPC->client->NPC_class != CLASS_JANGODUAL)
	{
		// Update our seen enemy position
		if ((SHR_NPC->enemy->client == NULL ||
			SHR_NPC->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE) &&
			SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorCopy(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPCInfo->enemyLastSeenLocation);
		}
		SHR_NPCInfo->enemyLastSeenTime = level.time;
	}

	// Turn to face the enemy
	if (TIMER_Done(SHR_NPC, "noturn") && NPC_Jumping() == qfalse)
	{
		Jedi_FaceEnemy(qtrue);
	}
	NPC_UpdateAngles(qtrue, qtrue);

	// Check for evasion
	if (TIMER_Done(SHR_NPC, "parryTime"))
	{
		// finished parrying
		if (SHR_NPC->client->ps.saberBlocked != BLOCKED_ATK_BOUNCE &&
			SHR_NPC->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN)
		{
			// wasn't blocked myself
			SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
		}
	}

	if (SHR_NPC->enemy->s.weapon == WP_SABER)
	{
		Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
	}
	else if (!in_camera)
	{
		NPC_CheckEvasion();
	}

	Jedi_TimersApply();

	if (TIMER_Done(SHR_NPC, "allyJediDelay"))
	{
#ifdef SP_GAME
		if ((!NPC->client->ps.saberInFlight ||
			NPC->client->ps.saberAnimLevel == SS_DUAL && NPC->client->ps.saber[1].Active())
			&& (!(NPC->client->ps.forcePowersActive & 1 << FP_GRIP) || NPC->client->ps.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPC->client->ps.forcePowersActive & 1 << FP_GRASP) || NPC->client->ps.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{//not throwing saber or using force grip
			//see if we can attack
			if ((g_SerenityJediEngineMode->integer > 1) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0))
			{// we have advanced combat enabled, so try to do something smart
#else
		if ((!NPCS.NPC->client->ps.saberInFlight ||
			NPCS.NPC->client->ps.fd.saberAnimLevel == SS_DUAL && (NPCS.NPC->client->ps.saberHolstered == 0))
			&& (!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRIP) || NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2)
			&& (!(NPCS.NPC->client->ps.fd.forcePowersActive & 1 << FP_GRASP) || NPCS.NPC->client->ps.fd.forcePowerLevel[FP_GRASP] < FORCE_LEVEL_2))
		{//not throwing saber or using force grip
			//see if we can attack
			if ((jedi_engine_mode > 1) && (g_npc_is_smart.integer != 0))
			{// we have advanced combat enabled, so try to do something smart
#endif
				if (Jedi_AttackDecide(enemy_dist) == qfalse)
				{// not attacking, decide what else to do
					qboolean attacked = qfalse;

					if (SHR_NPC->enemy
						&& SHR_NPC->client->ps.weaponTime <= 0
						&& NPC_IsAlive(SHR_NPC, SHR_NPC->enemy)
						&& Distance(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) <= 64
						&& (SHR_NPC->client->ps.weapon == WP_SABER)
						&& SHR_NPC->next_kick_time <= level.time
						&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE
						&& !PM_InKnockDown(&SHR_NPC->client->ps) //lying on the ground or getting up: finish that first
						&& !PM_InGetUp(&SHR_NPC->client->ps)
						&& !PM_InRoll(&SHR_NPC->client->ps)
						&& fabs(SHR_NPC->enemy->SHR_currentOrigin[2] - SHR_NPC->SHR_currentOrigin[2]) < 32.0f
						&& InFront(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.viewangles, 0.3f)
						&& Jedi_MeleeGoodMoment(SHR_NPC->enemy)
						&& irand(0, 100) > 75)
					{// Close range - switch to melee... KICK! (2026-11-09: only facing him, same height; SHR_CVAR_SET(g_saberAITactics):
						// only when he turtles or is worn down)
						if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
						{
#ifdef SP_GAME
							Com_Printf(S_COLOR_RED"Debug: NPC kicking...\n");
#else
							Com_Printf(S_COLOR_RED"Debug: NPCS.NPC kicking...\n");
#endif
						}
						SHR_NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
						int desiredAnim = 0;

						switch (irand(0, 4))
						{
						case 1: desiredAnim = BOTH_A7_KICK_F; break;
						case 2: desiredAnim = BOTH_A7_SLAP_L; break;
						case 3: desiredAnim = BOTH_A7_SLAP_R; break;
						case 4: desiredAnim = BOTH_A7_HILT; break;
						default: desiredAnim = BOTH_A7_KICK_F; break;
						}
						desiredAnim = Jedi_GalenAnim(SHR_NPC, desiredAnim);

						NPC_SetAnim(SHR_NPC, SETANIM_BOTH, desiredAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						if (!npc_is_dark_jedi(SHR_NPC))
						{
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 2000);
						}
						else
						{
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
						}

						SHR_NPC->next_kick_time = level.time + 15000;

						// 2026-11-09 (bug): removed the instant "25% knock them over" here. It threw him and ran
						// WP_AbsorbKick the moment the anim started, before the foot or hand got there, and the kick trace
						// in g_active hits again with the same anim when it really lands (its pain sound path was also
						// never formatted: "sound/chars/%s/misc/pain0%d")

						attacked = qtrue;
					}
					else
					{//decide whether to advance or retreat
						if (SHR_NPC->enemy
							&& SHR_NPC->client->ps.weaponTime <= 0
							&& NPC_IsAlive(SHR_NPC, SHR_NPC->enemy)
							&& (SHR_NPC->s.weapon == WP_SABER))
						{
#ifdef SP_GAME
							if (TIMER_Done(NPC, "DashInTime") &&
								Jedi_DashInAllowed(NPC) &&
								Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) > 128 &&
								Distance(NPC->enemy->currentOrigin, NPC->currentOrigin) < 256 &&
								NPC->client->ps.groundEntityNum != ENTITYNUM_NONE &&
								PM_InKnockDown(&NPC->client->ps) == qfalse)
							{//try to dash to TargetPosition
#else
							if (TIMER_Done(NPCS.NPC, "DashInTime") &&
								Jedi_DashInAllowed(NPCS.NPC) &&
								Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) > 128 &&
								Distance(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin) < 256 &&
								NPCS.NPC->client->ps.groundEntityNum != ENTITYNUM_NONE &&
								!NPCS.NPC->client->ps.fd.forceGripCripple && // (2026-12-23) not with the grip still at his throat: SP's does not think then
								PM_InKnockDown(&NPCS.NPC->client->ps) == qfalse)
							{//try to dash to TargetPosition
#endif
								JediDirectionalDashAttack(SHR_NPC, SHR_NPC->enemy);
								Jedi_DashInUsed(SHR_NPC);
								TIMER_Set(SHR_NPC, "DashInTime", Q_irand(20000, 30000));
								if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(g_DebugSaberCombat).integer)
								{
#ifdef SP_GAME
									Com_Printf(S_COLOR_RED"Debug: NPC dashing to player...\n");
#else
									Com_Printf(S_COLOR_RED"Debug: NPCS.NPC dashing to player...\n");
#endif
								}
							}
							}
						Jedi_CombatIdle(enemy_dist);

						if (!npc_is_dark_jedi(SHR_NPC))
						{
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_OUTFLANK1, EV_OUTFLANK2), 2000);
						}
						else
						{
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 10000);
						}
						}

					if (!attacked)
					{//if we didn't do a special melee attack, see if we want to do a regular attack
						attacked = Jedi_AttackDecide(enemy_dist);
					}
					}
				else
				{
					//stop taunting
					TIMER_Set(SHR_NPC, "taunting", -level.time);
				}
				}
			else
			{
				if (!Jedi_AttackDecide(enemy_dist))
				{//not attacking, so maybe strafe or something
					Jedi_CombatIdle(enemy_dist);
				}
				else
				{//we are attacking, maybe taunt
					TIMER_Set(SHR_NPC, "taunting", -level.time);
				}
			}
			}
		else
		{
			//we're gripping or throwing our saber, so don't do anything but maybe taunt
		}

		if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
			SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
			SHR_NPC->client->NPC_class == CLASS_JANGO ||
			SHR_NPC->client->NPC_class == CLASS_JANGODUAL)
		{
			Boba_FireDecide();
		}
		else if (SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			RT_FireDecide();
		}
		}

	// Check for certain enemy special moves
	jedi_check_enemy_movement(enemy_dist);
	// Make sure that we don't jump off ledges over long drops
	jedi_check_jumps();

	// Just make sure we don't strafe into walls or off cliffs
	if (VectorCompare(SHR_NPC->client->ps.moveDir, vec3_origin) &&
		NPC_MoveDirClear(SHR_ucmd.forwardmove, SHR_ucmd.rightmove, qtrue) == qfalse)
	{
		// uh-oh, we are going to fall or hit something
		navInfo_t info SHR_NAVINFO_INIT;
#ifdef SP_GAME
		NAV_GetLastMove(info);

		if ((info.flags & NIF_MACRO_NAV) == 0)
		{
			// micro-navigation told us to step off a ledge, try using macronav for now
			NPC_MoveToGoal(qfalse);
#else
		NAV_GetLastMove(&info);

		if ((info.flags & NIF_MACRO_NAV) == 0)
		{
			// micro-navigation told us to step off a ledge, try using macronav for now
			// (2026-12-22: when the net knows no way, straight on, as SP's steering does)
			if (NPC_MoveToGoal(qfalse) == qfalse)
			{
				NPC_MoveToGoal(qtrue);

				// nobody looks at this step again: none at all when it ends at a wall or over an edge (not the reset of
				// NPC_MoveDirClear: over an edge that turns the step round, back to where it was refused before)
				if (NPC_MoveDirClear(NPCS.ucmd.forwardmove, NPCS.ucmd.rightmove, qfalse) == qfalse)
				{
					NPCS.ucmd.forwardmove = 0;
					NPCS.ucmd.rightmove = 0;
					VectorClear(NPCS.NPC->client->ps.moveDir);
				}
			}
#endif
		}

		// reset the timers
		TIMER_Set(SHR_NPC, "strafeLeft", 0);
		TIMER_Set(SHR_NPC, "strafeRight", 0);
#ifndef SP_GAME
		}
	else if (!VectorCompare(NPCS.NPC->client->ps.moveDir, vec3_origin))
	{
		// (2026-12-22) and not straight at him over an edge, as SP's steering: "the straight way is clear" means no wall
		// (nav_check_ahead), so one whose enemy stood beyond a chasm ran into it. A way over the net may go down
		navInfo_t info SHR_NAVINFO_INIT;
		NAV_GetLastMove(&info);

		if ((info.flags & NIF_MACRO_NAV) == 0 && Jedi_StepsOverEdge())
		{
			NPCS.ucmd.forwardmove = 0;
			NPCS.ucmd.rightmove = 0;
			VectorClear(NPCS.NPC->client->ps.moveDir);
		}
#endif
	}
	}

/*
==========================================================================================
EXTERNALLY CALLED BEHAVIOR STATES
==========================================================================================
*/

/*
-------------------------
NPC_Jedi_Pain
-------------------------
*/
#ifdef SP_GAME
void NPC_Jedi_Pain(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, const vec3_t point, const int damage,
	const int mod, int hit_loc)
{
#else
void NPC_Jedi_Pain(gentity_t * self, gentity_t * attacker, const int damage)
{
	// MP pain callbacks only get attacker and damage; the rest comes from G_Damage's globals
	const int mod = gPainMOD;
	vec3_t point = { 0 };
	VectorCopy(gPainPoint, point);
#endif
	animFlags_t flags = Jedi_Animationstyletable(self);

	if (attacker->s.weapon == WP_SABER)
	{
		//back off
		TIMER_Set(self, "parryTime", -1);
		if (self->client->NPC_class == CLASS_DESANN ||
			self->client->NPC_class == CLASS_VADER ||
			!Q_stricmp("Yoda", self->NPC_type) ||
			!Q_stricmp("md_Yoda", self->NPC_type))
		{
			//less for Desann
#ifdef SP_GAME
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
#else
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
#endif
		}
		else if (self->client->NPC_class == CLASS_SITHLORD)
		{
			//less for Desann
#ifdef SP_GAME
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
#else
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
#endif
		}
		else if (self->client->NPC_class == CLASS_VADER)
		{
			//less for Desann
#ifdef SP_GAME
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 50;
#else
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 50;
#endif
		}
		else if (self->NPC->rank >= RANK_LT_JG)
		{
#ifdef SP_GAME
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 100; //300
		}
		else
		{
			self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_spskill->integer) * 200; //500
#else
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 100; //300
		}
		else
		{
			self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE] = level.time + (3 - g_npcspskill.integer) * 200; //500
#endif
		}

		if (!Q_irand(0, 3))
		{
			//ouch... maybe switch up which saber power level we're using
			if ((self->client->ps.SHR_saberAnimLevel == SS_STRONG
				|| self->client->ps.SHR_saberAnimLevel == SS_MEDIUM
				|| (self->client->ps.SHR_saberAnimLevel == SS_DESANN || self->client->ps.SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
				|| self->client->ps.SHR_saberAnimLevel == SS_FAST
				|| self->client->ps.SHR_saberAnimLevel == SS_TAVION)
				&& !npc_is_staff_style(self)
				&& !npc_is_dual_style(self))
			{
				//my saber is not in a parrying position
				Jedi_AdjustSaberAnimLevel(self, Q_irand(SS_FAST, SS_STRONG));
			}
		}

		if (!Q_irand(0, 1))
		{
			jedi_aggression(self, -1);
		}
		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
#ifdef SP_GAME
			gi.Printf("(%d) PAIN: aggression %d, no parry until %d\n", level.time, self->NPC->stats.aggression,
				self->client->ps.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
#else
			Com_Printf("(%d) PAIN: aggression %d, no parry until %d\n", level.time, self->NPC->stats.aggression,
				self->client->ps.fd.forcePowerDebounce[FP_SABER_DEFENSE]); // the real re-parry time (2026-11-09)
#endif
		}
		//for testing only
		// Figure out what quadrant the hit was in.
		if (SHR_CVAR(d_JediAI).integer || SHR_CVAR(d_combatinfo).integer || SHR_CVAR(g_DebugSaberCombat).integer)
		{
			vec3_t diff = { 0 }, fwdangles = { 0 }, right = { 0 };

			VectorSubtract(point, self->client->renderInfo.eyePoint, diff);
			diff[2] = 0;
			fwdangles[1] = self->client->ps.viewangles[1];
			AngleVectors(fwdangles, NULL, right, NULL);
			const float rightdot = DotProduct(right, diff);
			const float zdiff = point[2] - self->client->renderInfo.eyePoint[2];

#ifdef SP_GAME
			gi.Printf("(%d) saber hit at height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
				point[2] - self->absmin[2], zdiff, rightdot);
#else
			Com_Printf("(%d) saber hit at height %4.2f, zdiff: %4.2f, rightdot: %4.2f\n", level.time,
				point[2] - self->r.absmin[2], zdiff, rightdot);
#endif
		}
	}
	else
	{
		//attack
		jedi_aggression(self, 2);
	}

	self->NPC->enemyCheckDebounceTime = 0;

	WP_ForcePowerStop(self, FP_GRIP);
	WP_ForcePowerStop(self, FP_GRASP);

#ifdef SP_GAME
	NPC_Pain(self, inflictor, attacker, point, damage, mod);
#else
	NPC_Pain(self, attacker, damage);
#endif

	if (!damage && self->health > 0)
	{
		G_AddVoiceEvent(self, Q_irand(EV_PUSHED1, EV_PUSHED3), 4000);
	}

	//drop me from the ceiling if I'm on it
	if (jedi_waiting_ambush(self))
	{
#ifdef SP_GAME
		self->client->noclip = false;
#else
		self->client->noclip = qfalse;
#endif
	}
	if (self->client->ps.legsAnim == BOTH_CEILING_CLING)
	{
#ifdef SP_GAME
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
#else
		if (BG_MasterAnimStyleActive())
		{
#endif
			if (flags.isVader == qtrue)
			{
				NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (flags.isPalpatine == qtrue)
			{
				NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
		else
		{
			NPC_SetAnim(self, SETANIM_LEGS, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		}
	if (self->client->ps.torsoAnim == BOTH_CEILING_CLING)
	{
#ifdef SP_GAME
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
#else
		if (BG_MasterAnimStyleActive())
		{
#endif
			if (flags.isVader == qtrue)
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (flags.isPalpatine == qtrue)
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
		else
		{
			NPC_SetAnim(self, SETANIM_TORSO, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		}

	//check special defenses
	if (attacker
		&& attacker->client
		&& !OnSameTeam(self, attacker))
	{
		//hit by a client
		//FIXME: delay this until *after* the pain anim?
#ifdef SP_GAME
		if (mod == MOD_FORCE_GRIP
			|| mod == MOD_FORCE_LIGHTNING
			|| mod == MOD_LIGHTNING_STRIKE
			|| mod == MOD_FORCE_DRAIN)
		{
#else
		if (mod == MOD_FORCE_DARK
			|| mod == MOD_FORCE_LIGHTNING)
		{
#endif
			//see if we should turn on absorb
			if ((self->client->ps.SHR_forcePowersKnown & 1 << FP_ABSORB) != 0
				&& (self->client->ps.SHR_forcePowersActive & 1 << FP_ABSORB) == 0)
			{
				//know absorb and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPC
#ifdef SP_GAME
					|| Q_irand(0, g_spskill->integer + 1)) //enemy is player
				{
#else
					|| Q_irand(0, g_npcspskill.integer + 1)) //enemy is player
				{
#endif
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 5))
						{
							ForceAbsorb(self);
						}
					}
				}
				}
			}
		else if (damage > Q_irand(5, 20))
		{
			//respectable amount of normal damage
			if ((self->client->ps.SHR_forcePowersKnown & 1 << FP_PROTECT) != 0
				&& (self->client->ps.SHR_forcePowersActive & 1 << FP_PROTECT) == 0)
			{
				//know protect and not already using it
				if (attacker->s.number >= MAX_CLIENTS //enemy is an NPC
#ifdef SP_GAME
					|| Q_irand(0, g_spskill->integer + 1)) //enemy is player
				{
#else
					|| Q_irand(0, g_npcspskill.integer + 1)) //enemy is player
				{
#endif
					if (Q_irand(0, self->NPC->rank) > RANK_ENSIGN)
					{
						if (!Q_irand(0, 1))
						{
							if (attacker->s.number < MAX_CLIENTS
#ifdef SP_GAME
								&& (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(self)
									|| self->client->NPC_class == CLASS_SHADOWTROOPER
									|| self->client->NPC_class == CLASS_JEDIMASTER)
								&& Q_irand(0, 6 - g_spskill->integer))
							{
#else
								&& (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER
									|| self->client->NPC_class == CLASS_SHADOWTROOPER
									|| self->client->NPC_class == CLASS_JEDIMASTER)
								&& Q_irand(0, 6 - g_npcspskill.integer))
							{
#endif
							}
							else
							{
								ForceProtect(self);
							}
							}
						}
					}
				}
				}
			}
		}

static qboolean jedi_check_danger(void)
{
#ifdef SP_GAME
	const int alert_event = NPC_CheckAlertEvents(qtrue, qtrue);
#else
	const int alert_event = NPC_CheckAlertEvents(qtrue, qtrue, -1, qfalse, AEL_MINOR);
#endif
	if (level.alertEvents[alert_event].level >= AEL_DANGER)
	{
		//run away!
		if (!level.alertEvents[alert_event].owner
			|| !level.alertEvents[alert_event].owner->client
			|| level.alertEvents[alert_event].owner != SHR_NPC && level.alertEvents[alert_event].owner->client->playerTeam
			!=
			SHR_NPC->client->playerTeam)
		{
			//no owner
			return qfalse;
		}
		G_SetEnemy(SHR_NPC, level.alertEvents[alert_event].owner);
		SHR_NPCInfo->enemyLastSeenTime = level.time;
		TIMER_Set(SHR_NPC, "attackDelay", Q_irand(500, 2500));
		return qtrue;
	}
	return qfalse;
}

static qboolean jedi_check_ambush_player(void)
{
#ifdef SP_GAME
	if (player == NULL || player->client == NULL)
	{
		return qfalse;
	}

	if (NPC_ValidEnemy(player) == qfalse)
	{
		return qfalse;
	}

	// If NPC is cloaked OR player is not aiming at them
	if (NPC->client->ps.powerups[PW_CLOAKED] != 0 || g_crosshairEntNum != NPC->s.number)
	{
#else
	float target_dist = 0.0f;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* player = &g_entities[i];

		if (player == NULL || player->client == NULL)
		{
			continue;
		}

		if (NPC_ValidEnemy(player) == qfalse)
		{
			continue;
		}

		if (NPCS.NPC->client->ps.powerups[PW_CLOAKED] || !NPC_SomeoneLookingAtMe(NPCS.NPC))
			//rwwFIXMEFIXME: Need to pay attention to who is under crosshair for each player or something.
		{
#endif
			//
			// *** PVS CHECK WITH OPTIONAL INVESTIGATION FALLBACK ***
			//
			// must be in the same room (2026-12-21: as the original; the smart AI made a suspicious sight event here,
			// owned by the unseen player, each frame)
			if (SHR_InPVS(player->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) == qfalse)
			{
#ifdef SP_GAME
				return qfalse;
#else
				//must be in same room (2026-12-21: as the original; the smart AI made a suspicious sight event here,
				// owned by the unseen player, each frame)
				continue;
#endif
			}

			// If NPC is not cloaked, clear look target
			if (SHR_NPC->client->ps.powerups[PW_CLOAKED] == 0)
			{
				NPC_SetLookTarget(SHR_NPC, 0, 0);
			}

			// Height difference check
			const float z_diff = SHR_NPC->SHR_currentOrigin[2] - player->SHR_currentOrigin[2];
			if (z_diff <= 0.0f || z_diff > 512.0f)
			{
#ifdef SP_GAME
				return qfalse;
			}

			// Horizontal distance
			const float target_dist = DistanceHorizontalSquared(player->currentOrigin, NPC->currentOrigin);
#else
				//never ambush if they're above me or way way below me
				continue;
		}

			//If the target is this close, then wake up regardless
			if ((target_dist = DistanceHorizontalSquared(player->r.currentOrigin, NPCS.NPC->r.currentOrigin)) > 4096)
			{
#endif

				// If too far, no ambush
				if (target_dist > 147456.0f) // >384^2
				{
#ifdef SP_GAME
					return qfalse;
				}

				// If moderately far, check FOV
				if (target_dist > 4096.0f) // >64^2
				{
#else
					//> 384, not close enough to ambush
					continue;
				}
#endif
				//Check FOV first
				if (SHR_NPC->client->ps.powerups[PW_CLOAKED] != 0)
				{
					if (InFOV(player, SHR_NPC, 30, 90) == qfalse)
					{
#ifdef SP_GAME
						return qfalse;
#else
						continue;
#endif
					}
				}
				else
				{
					if (InFOV(player, SHR_NPC, 45, 90) == qfalse)
					{
#ifdef SP_GAME
						return qfalse;
#else
						continue;
#endif
					}
				}
			}

			// Must have LOS
			if (SHR_ClearLOSEnt(player) == qfalse)
			{
#ifdef SP_GAME
				return qfalse;
#else
				continue;
#endif
			}
	}

		// Commit ambush
		G_SetEnemy(SHR_NPC, player);
		SHR_NPCInfo->enemyLastSeenTime = level.time;
		TIMER_Set(SHR_NPC, "attackDelay", Q_irand(500, 2500));

		return qtrue;
#ifndef SP_GAME
	}

	//Didn't get anyone.
	return qfalse;
#endif
}

void jedi_ambush(gentity_t * self)
{
	animFlags_t flags = Jedi_Animationstyletable(self);

#ifdef SP_GAME
	self->client->noclip = false;
#else
	self->client->noclip = qfalse;
#endif
	self->client->ps.pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
#ifdef SP_GAME
	if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
	{
#else
	if (BG_MasterAnimStyleActive())
	{
#endif
		if (flags.isVader == qtrue)
		{
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (flags.isPalpatine == qtrue)
		{
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else
	{
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_CEILING_DROP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	self->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
	if (self->client->NPC_class != CLASS_BOBAFETT && self->client->NPC_class != CLASS_MANDALORIAN && self->client->
		NPC_class != CLASS_JANGO && self->client->NPC_class != CLASS_JANGODUAL
		&& self->client->NPC_class != CLASS_ROCKETTROOPER)
	{
		SHR_ActivateSaber(self);
	}
	jedi_decloak(self);
	G_AddVoiceEvent(self, Q_irand(EV_ANGER1, EV_ANGER3), 10000);
	}

qboolean jedi_waiting_ambush(const gentity_t * self)
{
	if (self->spawnflags & JSF_AMBUSH && self->client->noclip)
	{
		return qtrue;
	}
	return qfalse;
}

/*
-------------------------
jedi_patrol
-------------------------
*/
static void jedi_patrol(void)
{
	SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;

	// AMBUSH WAITING STATE
	if (jedi_waiting_ambush(SHR_NPC) == qtrue)
	{
		NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_CEILING_CLING,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		if ((SHR_NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
		{
			if (jedi_check_ambush_player() == qtrue ||
				jedi_check_danger() == qtrue)
			{
				jedi_ambush(SHR_NPC);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}
		}
	}
	else if ((SHR_NPCInfo->scriptFlags & SCF_LOOK_FOR_ENEMIES) != 0)
	{
		// NORMAL PATROL ENEMY SCAN
		gentity_t* best_enemy = NULL;
		gentity_t* sensed_enemy = NULL; // (2026-12-21) the nearest enemy out of sight within the smart range
		float sensed_dist = Q3_INFINITE;
		float best_enemy_dist = Q3_INFINITE;

		for (int i = 0; i < ENTITYNUM_WORLD; i++)
		{
			gentity_t* enemy = &g_entities[i];

			if (enemy == NULL || enemy->client == NULL)
			{
				continue;
			}
			if (NPC_ValidEnemy(enemy) == qfalse)
			{
				continue;
			}

			//
			// PVS CHECK WITH OPTIONAL INVESTIGATION FALLBACK
			//
			// out of the PVS = out of sight: not an enemy (as the original). The smart AI (2026-12-21) only
			// looks into the nearest one within g_npc_is_smart_range: the head turns that way, no enemy, no chase and no
			// sight event (it made one each frame, owned by the unseen enemy, and allies took him as their enemy;
			// three sightings of the player earlier made him the enemy through walls)
			if (SHR_InPVS(SHR_NPC->SHR_currentOrigin, enemy->SHR_currentOrigin) == qfalse)
			{
#ifdef SP_GAME
				if (g_SerenityJediEngineMode->integer > 1 && g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0)
				{
					const float range = g_npc_is_smart_range != nullptr ? static_cast<float>(g_npc_is_smart_range->integer) : 3500.0f;
#else
				if (jedi_engine_mode > 1 && g_npc_is_smart.integer != 0)
				{
					const float range = (float)g_npc_is_smart_range.integer;
#endif
					const float dist_sq = DistanceSquared(SHR_NPC->SHR_currentOrigin, enemy->SHR_currentOrigin);
					if (dist_sq <= range * range && dist_sq < sensed_dist)
					{
						sensed_dist = dist_sq;
						sensed_enemy = enemy;
					}
				}
				continue;
				}

			// Enemy is potentially visible
			const float enemy_dist = DistanceSquared(SHR_NPC->SHR_currentOrigin, enemy->SHR_currentOrigin);

			if (SHR_IsPlayer(enemy) || enemy_dist < best_enemy_dist)
			{
				// Close enough or sufficiently investigated
				if (enemy_dist < (220.0f * 220.0f) ||
#ifdef SP_GAME
				(NPCInfo->investigateCount >= 3 &&
					NPC->client->ps.SaberActive() == qtrue))
				{
#else
					(NPCS.NPCInfo->investigateCount >= 3 &&
						(SHR_SaberActive(&NPCS.NPC->client->ps)) == qtrue))
				{
#endif
					G_SetEnemy(SHR_NPC, enemy);
					SHR_NPCInfo->stats.aggression = 3;
					break;
				}

				// Saber throw threat detection
				if (enemy->client->ps.saberInFlight == qtrue &&
#ifdef SP_GAME
					enemy->client->ps.SaberActive() == qtrue)
				{
#else
					(SHR_SaberActive(&enemy->client->ps)) == qtrue)
				{
#endif
					vec3_t saber_dir2_me = { 0 };
					vec3_t saber_move_dir = { 0 };

					const gentity_t* saber = &g_entities[SHR_SaberNum(enemy->client)];

					VectorSubtract(SHR_NPC->SHR_currentOrigin, saber->SHR_currentOrigin, saber_dir2_me);
					const float saber_dist = VectorNormalize(saber_dir2_me);

					VectorCopy(saber->s.pos.trDelta, saber_move_dir);
					VectorNormalize(saber_move_dir);

					if (DotProduct(saber_move_dir, saber_dir2_me) > 0.5f &&
						saber_dist < 200.0f)
					{
						G_SetEnemy(SHR_NPC, enemy);
						SHR_NPCInfo->stats.aggression = 3;
						break;
					}
				}

				best_enemy_dist = enemy_dist;
				best_enemy = enemy;
				}
				}

		// If no enemy set yet
		if (SHR_NPC->enemy == NULL)
		{
			if (best_enemy == NULL)
			{
				jedi_aggression_erosion(-1);
				if (sensed_enemy != NULL)
				{
					// looked into only: the head turns to him for a second, he does not become the enemy
					NPC_SetLookTarget(SHR_NPC, sensed_enemy->s.number, level.time + 1000);
				}
			}
			else
			{
				if (SHR_ClearLOSEnt(best_enemy) == qtrue)
				{
					if ((SHR_NPCInfo->aiFlags & NPCAI_NO_JEDI_DELAY) != 0)
					{
						if (DistanceHorizontalSquared(SHR_NPC->SHR_currentOrigin, best_enemy->SHR_currentOrigin) <
							(1024.0f * 1024.0f))
						{
							G_SetEnemy(SHR_NPC, best_enemy);
							SHR_NPCInfo->stats.aggression = 20;
						}
					}
#ifdef SP_GAME
					else if (best_enemy->s.number != 0)
					{
#else
					else if (best_enemy->s.number >= MAX_CLIENTS)
					{
#endif
						G_SetEnemy(SHR_NPC, best_enemy);
						SHR_NPCInfo->stats.aggression = 3;
					}
					else if (SHR_NPC->client->NPC_class != CLASS_BOBAFETT &&
						SHR_NPC->client->NPC_class != CLASS_MANDALORIAN &&
						SHR_NPC->client->NPC_class != CLASS_JANGO &&
						SHR_NPC->client->NPC_class != CLASS_JANGODUAL)
					{
						// Player detection stages
						if (TIMER_Done(SHR_NPC, "watchTime") == qtrue)
						{
							if (TIMER_Get(SHR_NPC, "watchTime") == -1)
							{
								TIMER_Set(SHR_NPC, "watchTime", Q_irand(3000, 5000));
								goto finish;
							}

							if (SHR_NPCInfo->investigateCount == 0)
							{
								G_AddVoiceEvent(SHR_NPC, Q_irand(EV_JDETECTED1, EV_JDETECTED3), 3000);
							}

							SHR_NPCInfo->investigateCount++;
							TIMER_Set(SHR_NPC, "watchTime", Q_irand(4000, 10000));
						}

						if (best_enemy_dist < (440.0f * 440.0f) ||
							SHR_NPCInfo->investigateCount >= 2)
						{
							NPC_FaceEntity(best_enemy, qtrue);

							if (best_enemy_dist < (330.0f * 330.0f))
							{
								if (SHR_NPC->client->ps.saberInFlight == qfalse)
								{
									SHR_ActivateSaber(SHR_NPC);
								}
							}
						}
						else if (best_enemy_dist < (550.0f * 550.0f) ||
							SHR_NPCInfo->investigateCount == 1)
						{
							if (TIMER_Done(SHR_NPC, "watchTime") == qtrue)
							{
								NPC_FaceEntity(best_enemy, qtrue);
							}
						}
						else
						{
							NPC_SetLookTarget(SHR_NPC, best_enemy->s.number, 0);
						}
					}
					}
				else if (TIMER_Done(SHR_NPC, "watchTime") == qtrue)
				{
					NPC_ClearLookTarget(SHR_NPC);
				}
				}
			}
		}

finish:

	// Move toward patrol goal
	if (UpdateGoal())
	{
		SHR_ucmd.buttons |= BUTTON_WALKING;
		NPC_MoveToGoal(qtrue);
	}

	NPC_UpdateAngles(qtrue, qtrue);

	if (SHR_NPC->enemy != NULL)
	{
		SHR_NPCInfo->enemyCheckDebounceTime =
			level.time + Q_irand(3000, 10000);
	}
			}

static qboolean Jedi_CanPullBackSaber(const gentity_t * self)
{
	if (self->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && !TIMER_Done(self, "parryTime"))
	{
		return qfalse;
	}

#ifdef SP_GAME
	if (self->NPC && (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER || NPC_IsSJEBoss(self)))
	{
#else
	if (self->NPC && (self->NPC->aiFlags & NPCAI_BOSS_CHARACTER))
	{
#endif
		return qtrue;
	}

	if (self->painDebounceTime > level.time)
	{
		return qfalse;
	}

	return qtrue;
	}

#ifndef SP_GAME
// He goes for the saber he lost, as in SP: to where he would stand over it (his box doesn't get down to the floor itself)
static void Jedi_GoalOverSaber(void)
{
	vec3_t spot = { 0 };

	VectorCopy(g_entities[NPCS.NPC->client->saberStoredIndex].r.currentOrigin, spot);
	spot[2] -= NPCS.NPC->r.mins[2];
	NPC_SetMoveGoal(NPCS.NPC, spot, 16, qtrue, -1, NULL);
}
#endif

/*
-------------------------
npc_bs_jedi_follow_leader
-------------------------
*/
/*
-------------------------
npc_bs_jedi_follow_leader
-------------------------
*/
void npc_bs_jedi_follow_leader(void)
{
	SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;

	if (!SHR_NPC->enemy)
	{
#ifdef SP_GAME
		TIMER_Set(NPC, "DeactivateTime", Q_irand(10000, 15000));
#endif
		jedi_aggression_erosion(-1);
	}

	//did we drop our saber?  If so, go after it!
	if (SHR_NPC->client->ps.saberInFlight)
	{
		//saber is not in hand
		if (SHR_SaberNum(SHR_NPC->client) < ENTITYNUM_NONE && SHR_SaberNum(SHR_NPC->client) > 0) //player is 0
		{
			//
			if (SHR_SaberLies(SHR_NPC->client))
			{
				//fell to the ground, try to pick it up...
				if (Jedi_CanPullBackSaber(SHR_NPC))
				{
					//FIXME: if it's on the ground and we just pulled it back to us, should we
					//		stand still for a bit to make sure it gets to us...?
					//		otherwise we could end up running away from it while it's on its
					//		way back to us and we could lose it again.
					SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
#ifdef SP_GAME
					NPCInfo->goalEntity = &g_entities[NPC->client->ps.saberEntityNum];
#else
					Jedi_GoalOverSaber();
					NPCS.ucmd.buttons &= ~BUTTON_ALT_ATTACK;
#endif
					SHR_ucmd.buttons |= BUTTON_ATTACK;
					if (SHR_NPC->enemy && SHR_NPC->enemy->health > 0)
					{
						//get our saber back NOW!
						if (!NPC_MoveToGoal(qtrue)) //Jedi_Move( NPCInfo->goalEntity, qfalse );
						{
							//can't nav to it, try jumping to it
							NPC_FaceEntity(SHR_NPCInfo->goalEntity, qtrue);
#ifdef SP_GAME
							NPC_TryJump(NPCInfo->goalEntity);
#else
							if (!Jedi_TryJump(NPCS.NPCInfo->goalEntity))
							{
								Jedi_Move(NPCS.NPCInfo->goalEntity, qfalse);
							}
#endif
						}
						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}
				}
			}
		}
	}

#ifdef SP_GAME
	if ((g_SerenityJediEngineMode->integer > 1 && NPC->s.weapon == WP_SABER /*&& g_spskill->integer > 1*/) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0) && NPCInfo->goalEntity)
	{// If we're trying to get to a goal, but have been blocked for a bit, try jumping to it
#else
	// (2026-12-26) missions, as SP: who only follows has no goal there and runs to his leader; here he flew to him with a flip
	if (NPCS.NPCInfo->goalEntity
		&& (level.gametype != GT_SINGLE_PLAYER || NPCS.NPCInfo->goalEntity != NPCS.NPC->client->leader))
	{
#endif
		trace_t trace = { qfalse };

		if (Jedi_Jumping(SHR_NPCInfo->goalEntity))
		{
			//in mid-jump
			return;
		}

#ifdef SP_GAME
		if (!nav_check_ahead(NPC, NPCInfo->goalEntity->currentOrigin, trace,
			NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
		{
#else
		if (!nav_check_ahead(NPCS.NPC, NPCS.NPCInfo->goalEntity->r.currentOrigin, &trace,
			NPCS.NPC->clipmask & ~CONTENTS_BODY | CONTENTS_BOTCLIP))
		{
#endif
			//can't get straight to him
			if (SHR_ClearLOSEnt(SHR_NPCInfo->goalEntity) && NPC_FaceEntity(SHR_NPCInfo->goalEntity, qtrue))
			{
				//no line of sight
				if (Jedi_TryJump(SHR_NPCInfo->goalEntity))
				{
					//started a jump
					return;
				}
#ifndef SP_GAME
				Jedi_Move(NPCS.NPCInfo->goalEntity, qfalse);
				return;
#endif
			}
		}
		if (SHR_NPCInfo->aiFlags & NPCAI_BLOCKED)
		{//we are blocked, see if we can jump over the obstacle
#ifdef SP_GAME
			//try to jump to the blockedTargetPosition
			gentity_t* temp_goal = G_Spawn();
			G_SetOrigin(temp_goal, NPCInfo->blockedTargetPosition);
			SHR_LinkEntity(temp_goal);
#else
			//try to jump to the blockedDest
			if (fabs(NPCS.NPCInfo->blockedDest[2] - NPCS.NPC->r.currentOrigin[2]) > 64)
			{
				gentity_t* temp_goal = G_Spawn(); //ugh, this is NOT good...?
				G_SetOrigin(temp_goal, NPCS.NPCInfo->blockedDest);
				SHR_LinkEntity(temp_goal);
				TIMER_Set(NPCS.NPC, "jumpChaseDebounce", -1);
#endif
				if (Jedi_TryJump(temp_goal))
				{
					//going to jump to the dest
					G_FreeEntity(temp_goal);
					return;
				}
				G_FreeEntity(temp_goal);
			}
#ifdef SP_GAME
			else if (STEER::HasBeenBlockedFor(NPC, 2000))
			{
				//try to jump to the blockedDest
				if (NPCInfo->blockedTargetEntity)
				{
					NPC_TryJump(NPCInfo->blockedTargetEntity); // commented Out
				}
				else
				{
					NPC_TryJump(NPCInfo->blockedTargetPosition); // commented Out
				}
			}
		}

		//try normal movement
		NPC_BSFollowLeader();

		// ----------------------------------------------------------------------
		// Friendly saber followers walk when close AND the leader is walking
		// ----------------------------------------------------------------------
		if ((g_SerenityJediEngineMode->integer > 1 && NPC->s.weapon == WP_SABER /*&& g_spskill->integer > 1*/) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0) && NPCInfo->goalEntity)
		{
			if (NPC->client != nullptr &&
				NPC->client->leader != nullptr &&
				NPC->client->leader == &g_entities[0] &&                     // following player
				NPC->client->ps.weapon == WP_SABER &&
				NPC->client->ps.stats[STAT_HEALTH] > 0 &&
				NPC->enemy == nullptr &&                                     // no active enemy
				NPC->client->enemyTeam == TEAM_FREE &&                       // not in combat
				NPC->client->NPC_class != CLASS_VEHICLE &&
				NPC->client->NPC_class != CLASS_BOBAFETT &&
				NPC->client->NPC_class != CLASS_ROCKETTROOPER)
			{
#else
			}
		}
	//try normal movement
	NPC_BSFollowLeader();

	// SP (DH 2026-11-03, NPC parity batch E): a friendly saber follower walks when close to a player leader who walks
	if (jedi_engine_mode > 1 && NPCS.NPC->s.weapon == WP_SABER && g_npc_is_smart.integer != 0 && NPCS.NPCInfo->goalEntity
		&& NPCS.NPC->client->leader
		&& NPCS.NPC->client->leader->s.number < MAX_CLIENTS
		&& NPCS.NPC->client->leader->client
		&& NPCS.NPC->health > 0
		&& !NPCS.NPC->enemy
		&& NPCS.NPC->client->enemyTeam == NPCTEAM_FREE
		&& NPCS.NPC->client->NPC_class != CLASS_VEHICLE
		&& NPCS.NPC->client->NPC_class != CLASS_BOBAFETT
		&& NPCS.NPC->client->NPC_class != CLASS_ROCKETTROOPER)
	{
#endif
		gentity_t* leader = SHR_NPC->client->leader;

#ifdef SP_GAME
		if (leader->client != nullptr)
		{
			const float followDist = Distance(NPC->currentOrigin, leader->currentOrigin);

			// Detect player holding WALK
			const qboolean leaderWalking =
				((leader->client->usercmd.buttons & BUTTON_WALKING) ? qtrue : qfalse);

			if (followDist < 350.0f && leaderWalking == qtrue)
			{
#else
		if (Distance(NPCS.NPC->r.currentOrigin, leader->r.currentOrigin) < 350.0f
			&& leader->client->pers.cmd.buttons & BUTTON_WALKING)
		{
#endif
			SHR_NPC->client->ps.speed = SHR_NPCInfo->stats.walkSpeed;
			SHR_ucmd.buttons |= BUTTON_WALKING;
#ifdef SP_GAME
		}
			}
#endif
		}
	}

	if (!SHR_NPC->enemy &&
		SHR_NPC->health < SHR_MAXHEALTH(SHR_NPC) &&
		(SHR_NPC->client->ps.SHR_forcePowersKnown & 1 << FP_HEAL) != 0 &&
		(SHR_NPC->client->ps.SHR_forcePowersActive & 1 << FP_HEAL) == 0 &&
		TIMER_Done(SHR_NPC, "FollowHealDebouncer"))
	{
		if (Q_irand(0, 3) == 0)
		{
			TIMER_Set(SHR_NPC, "FollowHealDebouncer", Q_irand(12000, 18000));
			ForceHeal(SHR_NPC);

#ifdef SP_GAME
			G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), Q_irand(6000, 12000));
#else
			if (npc_is_jedi(NPCS.NPC))
			{
				// Do deflect taunt...
				G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
			}
#endif
		}
		else
		{
			TIMER_Set(SHR_NPC, "FollowHealDebouncer", Q_irand(1000, 2000));
		}
	}
		}

		// return qtrue if NPC is allowed to perform a kata now
		static qboolean NPC_CanDoKata(gentity_t * self)
		{
			if (!self || !self->client || !self->NPC)
			{
				return qfalse;
			}

			// only high rank NPCs allowed
			if (self->NPC->rank < RANK_LT_COMM)
			{
				return qfalse;
			}

			// Cooldown
			if (!TIMER_Done(SHR_NPC, "noKata"))
			{
				return qfalse;
			}

			// require a valid enemy with client state
			gentity_t* enemy = self->enemy;
			if (!enemy || !enemy->client)
			{
				return qfalse;
			}

			return qtrue;
		}

		static qboolean Jedi_CheckKataAttack(void)
		{
			if (NPC_CanDoKata(SHR_NPC))
			{
				//only top-level guys and bosses do this
				if (SHR_ucmd.buttons & BUTTON_ATTACK)
				{
					//attacking
#ifdef SP_GAME
					if (g_saberNewControlScheme->integer
						&& !(ucmd.buttons & BUTTON_FORCE_FOCUS)
						|| !g_saberNewControlScheme->integer
						&& !(ucmd.buttons & BUTTON_ALT_ATTACK))
					{
#else
					if (g_saberNewControlScheme.integer
						&& !(NPCS.ucmd.buttons & BUTTON_FORCEPOWER)
						|| !g_saberNewControlScheme.integer
						&& !(NPCS.ucmd.buttons & BUTTON_ALT_ATTACK))
					{
#endif
						//not already going to do a kata move somehow
						if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
						{
							//on the ground
							if (SHR_ucmd.upmove <= 0 && SHR_NPC->client->ps.SHR_forceJumpCharge <= 0)
							{
								//not going to try to jump

								// Special attack frequency modifier
								float freqMod = Com_Clamp(0.0f, 1.0f, SHR_CVAR(g_npcSpecialAttackFreq).value);
								SHR_bool doSpecial = qfalse;

								// 50% chance on easy, 66% on medium, 75% on hard - 10% chance overall
								if (Q_irand(0, SHR_SPSKILL + 1) && !Q_irand(0, 9)) {
									// A lower freqMod value means a lower chance of a special attack.
#ifdef SP_GAME
									if (freqMod >= Q_flrand(0.0f, 1.0f)) {
										doSpecial = true;
#else
									if (freqMod >= flrand(0.0f, 1.0f)) {
										doSpecial = qtrue;
#endif
									}
									}

								if (doSpecial) {
									SHR_ucmd.upmove = 0;
									VectorClear(SHR_NPC->client->ps.moveDir);
									if (SHR_CVAR(g_saberNewControlScheme).integer)
									{
#ifdef SP_GAME
										ucmd.buttons |= BUTTON_FORCE_FOCUS;
#else
										NPCS.ucmd.buttons |= BUTTON_FORCEPOWER;
#endif
									}
									else
									{
										SHR_ucmd.buttons |= BUTTON_ALT_ATTACK;
									}
									TIMER_Set(SHR_NPC, "noKata", Q_irand(6000, 12000));
									return qtrue;
								}
								}
							}
						}
					}
					}
			return qfalse;
				}

		// Helper: return qtrue if the NPC class is one of the excluded large/animal/boss types
		static qboolean NPC_IsExcludedForGestures(gentity_t * NPC)
		{
			if (!NPC || !NPC->client)
			{
				return qfalse;
			}

			switch (NPC->client->NPC_class)
			{
			case CLASS_RANCOR:
			case CLASS_WAMPA:
			case CLASS_SAND_CREATURE:
			case CLASS_DESANN:
				return qtrue;
			default:
				return qfalse;
			}
		}

		// Helper: return qtrue if both NPC and enemy are on the ground and NPC is in a neutral state
		static qboolean NPC_CanReactToEnemy(gentity_t * NPC, gentity_t * enemy)
		{
			if (!NPC || !NPC->client || !enemy || !enemy->client)
			{
				return qfalse;
			}

			// must both be on ground
			if (NPC->client->ps.groundEntityNum == ENTITYNUM_NONE ||
				enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				return qfalse;
			}

			// NPC must not be attacking or in special saber animations
			if (PM_SaberInAttack(NPC->client->ps.saberMove) ||
				PM_SaberInStart(NPC->client->ps.saberMove) ||
				PM_SpinningSaberAnim(NPC->client->ps.torsoAnim) ||
				PM_SaberInSpecialAttack(NPC->client->ps.torsoAnim))
			{
				return qfalse;
			}

			// enemy must be in front of NPC
			if (!InFront(enemy->SHR_currentOrigin, NPC->SHR_currentOrigin, NPC->client->ps.viewangles, 0.7f))
			{
				return qfalse;
			}

			return qtrue;
		}

		// Helper: play gloat voice and optionally deactivate saber
		static void NPC_PlayGloatAndMaybeSheathe(gentity_t * NPC)
		{
			if (!NPC || !NPC->client)
			{
				return;
			}

			if (NPC->s.weapon == WP_SABER)
			{
				WP_DeactivateSaber(NPC);
			}

			G_AddVoiceEvent(NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), Q_irand(12000, 15000));
		}

		static void NPC_HandleSpeechDebounceAndIncrement(gentity_t * NPC)
		{
			if (!NPC || !NPC->client)
			{
				return;
			}

			if (!TIMER_Done(NPC, "talkDebounce") || Q_irand(0, 10))
			{
				return;
			}

			if (SHR_NPCInfo->enemyCheckDebounceTime >= 8)
			{
				return;
			}

			int speech = -1;
			switch (SHR_NPCInfo->enemyCheckDebounceTime)
			{
			case 0:
			case 1:
			case 2:
				speech = EV_TAUNT1 + SHR_NPCInfo->enemyCheckDebounceTime;
				break;
			case 3:
			case 4:
			case 5:
				speech = EV_GLOAT1 + (SHR_NPCInfo->enemyCheckDebounceTime - 3);
				break;
			case 6:
			case 7:
				speech = EV_COMBAT1 + (SHR_NPCInfo->enemyCheckDebounceTime - 6);
				break;
			default:
				break;
			}

			SHR_NPCInfo->enemyCheckDebounceTime++;

			if (speech != -1)
			{
				G_AddVoiceEvent(NPC, speech, Q_irand(3000, 5000));
				TIMER_Set(NPC, "talkDebounce", Q_irand(5000, 7000));
			}
		}

		/*
		-------------------------
		Jedi_Attack
		-------------------------
		*/

		// =====================================================
		// Jedi_Attack Cinematic Hybrid System
		// =====================================================

		// Assumes these globals/types exist in your codebase:
		// - gentity_t, playerState_t, npcInfo_t *NPCInfo, gentity_t *NPC
		// - usercmd_t ucmd;
		// - qboolean in_camera;
		// - TIMER_Set, TIMER_Done, Jedi_Move, Jedi_FaceEnemy, NPC_UpdateAngles
		// - ForceThrow, PM_SaberInBrokenParry, PM_SaberInSpecialAttack,
		//   PM_SpinningSaberAnim, PM_SaberInTransition, InFront, etc.

		// =====================
		// Input Helpers
		// =====================

		static inline void JediPressAttack(void)
		{
			SHR_ucmd.buttons |= BUTTON_ATTACK;
		}

#ifdef SP_GAME
		// =====================
		// Combo Container
		// =====================

		typedef struct saberCombo_s
		{
			qboolean          valid;
			saberMoveName_t  moves[4];
			int               length;
			qboolean          useForcePushFinisher;
		} saberCombo_t;

		// =====================
		// Cinematic Signature Combos
		// =====================

		// Fast style (agile, mostly directional, occasional acrobatics)
		static const saberMoveName_t s_fastSignatureCombos[][4] =
		{
			// Pure directional, quick exchanges
			{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },
			{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },

			// Directional into light acrobatic finisher
			{ LS_A_L2R,   LS_A_R2L,   LS_A_LUNGE,        LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_A_FLIP_SLASH,   LS_NONE },

			// Slightly more cinematic: special in the middle, directional close
			{ LS_A_FLIP_STAB, LS_A_R2L, LS_A_T2B,        LS_NONE }
		};

		// Medium style (balanced, classic Jedi duelist)
		static const saberMoveName_t s_mediumSignatureCombos[][4] =
		{
			// Core directional chains
			{ LS_A_TL2BR, LS_A_L2R,   LS_A_TR2BL,        LS_NONE },
			{ LS_A_BL2TR, LS_A_BR2TL, LS_A_T2B,          LS_NONE },
			{ LS_A_L2R,   LS_A_T2B,   LS_A_R2L,          LS_NONE },

			// Directional into a controlled special finisher
			{ LS_A_TL2BR, LS_A_TR2BL, LS_SPINATTACK,     LS_NONE },
			{ LS_A_L2R,   LS_A_R2L,   LS_A_BACKFLIP_ATK, LS_NONE },

			// Slightly more cinematic: special in the middle
			{ LS_A_LUNGE, LS_A_R2L,   LS_A_T2B,          LS_NONE }
		};

		// Strong style (heavy, aggressive, Sith-like)
		static const saberMoveName_t s_strongSignatureCombos[][4] =
		{
			// Heavy directional pressure
			{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,          LS_NONE },
			{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,          LS_NONE },
			{ LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B,          LS_NONE },

			// Directional into brutal special finisher
			{ LS_A_T2B,   LS_A_BR2TL, LS_SPINATTACK,     LS_NONE },
			{ LS_A_R2L,   LS_A_T2B,   LS_A_LUNGE,        LS_NONE },

			// Cinematic: special in the middle, heavy close
			{ LS_A_FLIP_SLASH, LS_A_R2L, LS_A_T2B,       LS_NONE }
		};

		// Dual style (flashy, flowing, more specials but still grounded)
		static const saberMoveName_t s_dualSignatureCombos[][4] =
		{
			// Directional dual chains
			{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,              LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,              LS_NONE },

			// Dual spin as finisher
			{ LS_A_L2R,   LS_A_R2L,   LS_DUAL_SPIN_PROTECT,  LS_NONE },
			{ LS_A_BL2TR, LS_A_BR2TL, LS_SPINATTACK_DUAL,    LS_NONE },

			// Cinematic: special in the middle
			{ LS_SPINATTACK_ALORA, LS_A_R2L, LS_A_T2B,       LS_NONE }
		};

		// Staff style (wide arcs, Maul-like, a bit more special-heavy)
		static const saberMoveName_t s_staffSignatureCombos[][4] =
		{
			// Wide directional arcs
			{ LS_A_L2R,   LS_A_R2L,   LS_A_T2B,          LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,          LS_NONE },

			// Staff special as finisher
			{ LS_A_L2R,   LS_A_R2L,   LS_STAFF_SOULCAL,  LS_NONE },
			{ LS_A_T2B,   LS_A_BR2TL, LS_STAFF_SOULCAL,  LS_NONE },

			// Cinematic: special in the middle
			{ LS_STAFF_SOULCAL, LS_A_R2L, LS_A_T2B,      LS_NONE }
		};

		// Light cinematic pool (shorter, safer)
		static const saberMoveName_t s_lightComboPool[][3] =
		{
			{ LS_A_L2R,   LS_A_R2L,   LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_NONE },
			{ LS_A_BL2TR, LS_A_BR2TL, LS_NONE },
			{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
			{ LS_A_L2R,   LS_A_T2B,   LS_NONE }
		};

		// Heavy/aggressive pool (longer, riskier)
		static const saberMoveName_t s_heavyComboPool[][4] =
		{
			{ LS_A_T2B,   LS_A_BR2TL, LS_A_T2B,        LS_NONE },
			{ LS_A_R2L,   LS_A_L2R,   LS_A_T2B,        LS_NONE },
			{ LS_A_TL2BR, LS_A_TR2BL, LS_A_T2B,        LS_NONE },

			// Occasional cinematic finisher
			{ LS_A_L2R,   LS_A_R2L,   LS_SPINATTACK,   LS_NONE },
			{ LS_A_T2B,   LS_A_BR2TL, LS_A_LUNGE,      LS_NONE }
		};

		static const saberMoveName_t s_duelistCounterPool[][3] =
		{
			{ LS_A_R2L,   LS_A_T2B,   LS_NONE },
			{ LS_A_L2R,   LS_A_T2B,   LS_NONE },
			{ LS_A_TR2BL, LS_A_TL2BR, LS_NONE },

			// Occasional stylish punish
			{ LS_A_LUNGE, LS_A_T2B,   LS_NONE }
		};
#endif

		// =====================
		// Distance Helpers
		// =====================

		static float JediDistanceToEnemy(gentity_t * self)
		{
			if (!self || !self->enemy)
			{
				return 99999.0f;
			}

			vec3_t diff = { 0 };
			VectorSubtract(self->enemy->SHR_currentOrigin, self->SHR_currentOrigin, diff);
			return VectorLength(diff);
		}

		static qboolean JediInAttackRange(gentity_t * self, float minDist, float maxDist)
		{
			const float dist = JediDistanceToEnemy(self);
			return (dist >= minDist && dist <= maxDist) ? qtrue : qfalse;
		}

		static qboolean JediHasLineOfSight(gentity_t * self)
		{
			if (!self || !self->enemy)
			{
				return qfalse;
			}

			vec3_t enemyOrg = { 0 };
			vec3_t selfOrg = { 0 };
			vec3_t viewAngles = { 0 };

			VectorCopy(self->enemy->SHR_currentOrigin, enemyOrg);
			VectorCopy(self->SHR_currentOrigin, selfOrg);
			VectorCopy(self->client->ps.viewangles, viewAngles);

			return InFront(enemyOrg, selfOrg, viewAngles, 0.5f);
		}

		// =====================
		// Cooldown Helpers
		// =====================

		static qboolean JediAttackCooldownReady(gentity_t * self)
		{
			return TIMER_Done(self, "cinematicAttackCooldown") ? qtrue : qfalse;
		}

		static void JediSetAttackCooldown(gentity_t * self, int ms)
		{
			TIMER_Set(self, "cinematicAttackCooldown", ms);
		}

		// =====================
		// Kata Helpers
		// =====================

		static qboolean Jedi_CanUseKata(gentity_t * self)
		{
			const playerState_t* ps = &self->client->ps;

			if (in_camera)
			{
				return qfalse; // don't do this in camera mode
			}

			// Must not be defending
			if (ps->saberBlocked != BLOCKED_NONE)
			{
				return qfalse;
			}

			// Must not already be in a committed saber move
			if (ps->saberMove != LS_NONE && !PM_SaberInTransition(ps->saberMove))
			{
				return qfalse;
			}

			// Must have some Force
			if (ps->SHR_forcePower < 20)
			{
				return qfalse;
			}

			// Must be aggressive enough
			if (SHR_NPCInfo->stats.aggression < 5)
			{
				return qfalse;
			}

			// Must have some distance (no point-blank katas)
			if (JediDistanceToEnemy(self) < 200.0f)
			{
				return qfalse;
			}

			// Cooldown
			if (!TIMER_Done(SHR_NPC, "noKata"))
			{
				return qfalse;
			}

			return qtrue;
		}

		// =====================
		// Spacing Handler
		// =====================

		static void JediHandleSpacing(gentity_t * self)
		{
			if (!self || !self->enemy)
			{
				return;
			}

			const float dist = JediDistanceToEnemy(self);
			const qboolean airborne = (qboolean)(self->client->ps.groundEntityNum == ENTITYNUM_NONE);

			// =====================================================
			// 1. Long-range: Jump-in attacks (350+ units)
			// =====================================================
			if (dist > 350.0f)
			{
				// Do NOT allow jump-ins during cinematic camera
				if (!in_camera)
				{
					// Only attempt a jump-in every 2–4 seconds
					if (level.time >= self->NPC->jumpTime)
					{
						// 1 in 20 chance per attempt
						if (!Q_irand(0, 19))
						{
							Jedi_FaceEnemy(qtrue);
							NPC_UpdateAngles(qtrue, qtrue);

							// Jump forward
							SHR_ucmd.upmove = 127;
							SHR_ucmd.forwardmove = 127;

							// Only trigger saber special once airborne
							if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
							{
								// Only allow these if kata conditions are met
								if (Jedi_CanUseKata(self))
								{
									switch (Q_irand(0, 2))
									{
									case 0:
										self->client->ps.saberMove = Jedi_SmartDFAOn() ? LS_A_LUNGE : LS_A_JUMP_T__B_; // DFA (item 369: with g_saberAIDFA the AI picks its DFAs in Jedi_TryDFA; this one had no jump and came from 350+ units)
										break;
									case 1:
										self->client->ps.saberMove = LS_A_LUNGE;      // Lunge
										break;
									case 2:
										self->client->ps.saberMove = LS_SPINATTACK;   // Spin
										break;
									}
									TIMER_Set(SHR_NPC, "noKata", jedi_get_kata_cooldown_duration());
								}
							}

							// Set next allowed jump-in time (2–4 seconds)
							self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

							return;
						}
					}
				}

				// Normal chase (also used during _camera)
				SHR_NPCInfo->goalEntity = self->enemy;
				Jedi_Move(self->enemy, qfalse);
				SHR_ucmd.forwardmove = 127;
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}

			// =====================================================
			// 2. Mid-range: Dash-in lunges (200–350 units)
			// =====================================================
			if (dist > 200.0f)
			{
				if (level.time >= self->NPC->jumpTime)
				{
					// 1 in 10 chance per attempt
					if (!Q_irand(0, 9))
					{
						Jedi_FaceEnemy(qtrue);
						NPC_UpdateAngles(qtrue, qtrue);

						// Burst forward
						SHR_ucmd.forwardmove = 127;

						if (airborne && !in_camera)
						{
							// Only allow this special if kata is allowed
							if (Jedi_CanUseKata(self))
							{
								self->client->ps.saberMove = LS_A_LUNGE; // was BOTH_LUNGE2_B__T_ (an anim number, out of range as a saber move)
								self->client->ps.weaponTime = 400; // weaponTime counts down, it is not a time stamp
								TIMER_Set(SHR_NPC, "noKata", jedi_get_kata_cooldown_duration());
							}
						}

						// Set next allowed jump-in time (2–4 seconds)
						self->NPC->jumpTime = level.time + Q_irand(2000, 4000);

						return;
					}
				}

				// Normal chase
				SHR_NPCInfo->goalEntity = self->enemy;
				Jedi_Move(self->enemy, qfalse);
				SHR_ucmd.forwardmove = 127;
				Jedi_FaceEnemy(qtrue);
				NPC_UpdateAngles(qtrue, qtrue);
				return;
			}

			// =====================================================
			// 3. Close-range: Circle-strafe approach (80–200 units)
			// =====================================================
			vec3_t pvel = { 0 };
			if (self->enemy->client)
			{
				VectorCopy(self->enemy->client->ps.velocity, pvel);
			}
			else
			{
				VectorClear(pvel); // or copy from self->enemy->s.pos.trDelta if appropriate
			}

			float pSpeed = VectorLength(pvel);

			// bug fix 2026-11-10: the checks below read pvel[0] / pvel[1], the WORLD x / y velocity, as if they were the
			// enemy's motion toward / across the NPC, so "backing up" (forwardmove 127) fired whenever he walked toward world
			// -x, even straight into the NPC. Now measured along the NPC -> enemy line and across it.
			vec3_t to_enemy_dir = { 0 }, side_dir = { 0 };
			VectorSubtract(self->enemy->SHR_currentOrigin, self->SHR_currentOrigin, to_enemy_dir);
			to_enemy_dir[2] = 0;
			VectorNormalize(to_enemy_dir);
			VectorSet(side_dir, to_enemy_dir[1], -to_enemy_dir[0], 0); // the NPC's right when it faces him
			const float p_away = DotProduct(pvel, to_enemy_dir); // > 0: he moves away from the NPC
			const float p_side = DotProduct(pvel, side_dir); // > 0: he moves to the NPC's right (his left)

			if (pSpeed > 50.0f)
			{
				// Player strafing right
				if (p_side < -80)
				{
					SHR_ucmd.rightmove = -64;
					SHR_ucmd.forwardmove = 48;
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);
					return;
				}

				// Player strafing left
				if (p_side > 80)
				{
					SHR_ucmd.rightmove = 64;
					SHR_ucmd.forwardmove = 48;
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);
					return;
				}

				// Player backing up
				if (p_away > 80)
				{
					SHR_ucmd.forwardmove = 127;
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);
					return;
				}

				// Player rushing forward
				if (p_away < -80)
				{
					SHR_ucmd.rightmove = (Q_irand(0, 1) ? 64 : -64);
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);
					return;
				}
			}

			// =====================================================
			// 4. Too close: back off slightly
			// =====================================================
			if (dist < 48.0f)
			{
				SHR_ucmd.forwardmove = -32;
				return;
			}

			// =====================================================
			// 5. Ideal range — do nothing
			// =====================================================
			// Let attack logic take over
		}

#ifdef SP_GAME
		// =====================
		// Counterattack Handler
		// =====================
		constexpr auto AIFLAG_COUNTERATTACK = (1 << 20);
		constexpr auto AIFLAG_HEAVYCOUNTER = (1 << 21);
		constexpr auto AIFLAG_RIPOSTE = (1 << 22);
		constexpr auto AIFLAG_FORCECOUNTER = (1 << 23);
		constexpr auto AIFLAG_SPINCOUNTER = (1 << 24);
#endif

		static void JediHandleCounterattacks(gentity_t * self)
		{
			if (!self || !self->enemy || !self->client)
				return;

			saberBlockedType_t blockType = (saberBlockedType_t)self->client->ps.saberBlocked;

			// Use existing saberBlockingTime as the cooldown
			if (self->client->ps.saberBlockingTime > level.time)
				return;

			switch (blockType)
			{
			case BLOCKED_BOUNCE_MOVE:
			case BLOCKED_ATK_BOUNCE:
				self->NPC->SHR_counterFlags |= AIFLAG_COUNTERATTACK;
				break;

			case BLOCKED_PARRY_BROKEN:
				self->NPC->SHR_counterFlags |= AIFLAG_HEAVYCOUNTER;
				self->NPC->SHR_counterFlags |= AIFLAG_RIPOSTE;
				break;

			case BLOCKED_UPPER_RIGHT:
			case BLOCKED_UPPER_LEFT:
			case BLOCKED_LOWER_RIGHT:
			case BLOCKED_LOWER_LEFT:
			case BLOCKED_TOP:
				self->NPC->SHR_counterFlags |= AIFLAG_COUNTERATTACK;
				break;

			case BLOCKED_UPPER_RIGHT_PROJ:
			case BLOCKED_UPPER_LEFT_PROJ:
			case BLOCKED_LOWER_RIGHT_PROJ:
			case BLOCKED_LOWER_LEFT_PROJ:
			case BLOCKED_TOP_PROJ:
				self->NPC->SHR_counterFlags |= AIFLAG_FORCECOUNTER;
				break;

			case BLOCKED_BACK:
				self->NPC->SHR_counterFlags |= AIFLAG_SPINCOUNTER;
				break;

			default:
				return;
			}

			// Reuse saberBlockingTime as the counter cooldown
			self->client->ps.saberBlockingTime = level.time + 500;
		}

		static saberCombo_t JediBuildCombo(const saberMoveName_t * moves, int maxLen)
		{
			saberCombo_t combo = SHR_ZERO;
			combo.valid = qtrue;
			combo.useForcePushFinisher = qfalse;

			for (int i = 0; i < maxLen; i++)
			{
				combo.moves[i] = moves[i];
				if (moves[i] == LS_NONE)
				{
					combo.length = i;
					return combo;
				}
			}

			combo.length = maxLen;
			return combo;
		}

		// =====================
		// Combo Selection Logic
		// =====================

		static saberCombo_t JediChooseCombo(gentity_t * self)
		{
			saberCombo_t combo = SHR_ZERO;
			combo.valid = qfalse;
			combo.length = 0;
			combo.useForcePushFinisher = qfalse;

			if (in_camera)
			{
				return combo; // don't do this in camera mode
			}

			if (!self || !self->enemy)
			{
				return combo;
			}

			// =====================
			// Counterattack Override
			// =====================
			if (self->NPC->SHR_counterFlags & AIFLAG_HEAVYCOUNTER)
			{
				const saberMoveName_t* chosen =
					s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];

#ifdef SP_GAME
				self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#else
				self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#endif

				return JediBuildCombo(chosen, 4);
			}

			if (self->NPC->SHR_counterFlags & AIFLAG_RIPOSTE)
			{
				const saberMoveName_t* chosen =
					s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];

#ifdef SP_GAME
				self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#else
				self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#endif

				return JediBuildCombo(chosen, 3);
			}

			if (self->NPC->SHR_counterFlags & AIFLAG_COUNTERATTACK)
			{
				const saberMoveName_t* chosen =
					s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];

#ifdef SP_GAME
				self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#else
				self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#endif

				return JediBuildCombo(chosen, 3);
			}

			if (self->NPC->SHR_counterFlags & AIFLAG_FORCECOUNTER)
			{
#ifdef SP_GAME
				self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#else
				self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#endif

				combo.valid = qtrue;
				combo.length = 1;
				combo.moves[0] = LS_NONE;
				combo.useForcePushFinisher = qtrue;
				return combo;
			}

			if (self->NPC->SHR_counterFlags & AIFLAG_SPINCOUNTER)
			{
#ifdef SP_GAME
				self->NPC->aiFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#else
				self->NPC->counterFlags &= ~(AIFLAG_HEAVYCOUNTER | AIFLAG_RIPOSTE |
					AIFLAG_COUNTERATTACK | AIFLAG_FORCECOUNTER |
					AIFLAG_SPINCOUNTER);
#endif

				combo.valid = qtrue;
				combo.length = 1;
				combo.moves[0] = LS_SPINATTACK;
				return combo;
			}

			// =====================
			// Normal Combo Logic
			// =====================

			const int style = self->client->ps.SHR_saberAnimLevel;

			// 70% chance signature combo, 30% chance pool combo
			const qboolean useSignature = (Q_irand(0, 9) < 7) ? qtrue : qfalse;

			const saberMoveName_t* chosen = NULL;
			int maxLen = 0;

			// -------------------------
			// Signature combos
			// -------------------------
			if (useSignature)
			{
				switch (style)
				{
				case SS_FAST:
				case SS_TAVION:
					chosen = s_fastSignatureCombos[Q_irand(0, ARRAY_LEN(s_fastSignatureCombos) - 1)];
					maxLen = 4;
					break;

				case SS_MEDIUM:
					chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
					maxLen = 4;
					break;

				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER
					chosen = s_strongSignatureCombos[Q_irand(0, ARRAY_LEN(s_strongSignatureCombos) - 1)];
					maxLen = 4;
					break;

				case SS_DUAL:
					chosen = s_dualSignatureCombos[Q_irand(0, ARRAY_LEN(s_dualSignatureCombos) - 1)];
					maxLen = 4;
					break;

				case SS_STAFF:
					chosen = s_staffSignatureCombos[Q_irand(0, ARRAY_LEN(s_staffSignatureCombos) - 1)];
					maxLen = 4;
					break;

				default:
					chosen = s_mediumSignatureCombos[Q_irand(0, ARRAY_LEN(s_mediumSignatureCombos) - 1)];
					maxLen = 4;
					break;
				}
			}
			else
			{
				// -------------------------
				// Pool combos
				// -------------------------

				// 20% chance heavy pool, 20% chance duelist counter pool, 60% light pool
				const int roll = Q_irand(0, 9);

				if (roll < 2)
				{
					chosen = s_heavyComboPool[Q_irand(0, ARRAY_LEN(s_heavyComboPool) - 1)];
					maxLen = 4;
				}
				else if (roll < 4)
				{
					chosen = s_duelistCounterPool[Q_irand(0, ARRAY_LEN(s_duelistCounterPool) - 1)];
					maxLen = 3;
				}
				else
				{
					chosen = s_lightComboPool[Q_irand(0, ARRAY_LEN(s_lightComboPool) - 1)];
					maxLen = 3;
				}
			}

			if (!chosen)
			{
				return combo;
			}

			// -------------------------
			// Copy moves into combo struct
			// -------------------------
			for (int i = 0; i < maxLen; i++)
			{
				combo.moves[i] = chosen[i];

				if (chosen[i] == LS_NONE)
				{
					maxLen = i;
					break;
				}
			}

			combo.length = maxLen;
			combo.valid = (maxLen > 0) ? qtrue : qfalse;

			if (!combo.valid)
			{
				return combo;
			}

			// -------------------------
			// Optional Force Push finisher
			// -------------------------
			if (combo.length >= 2 &&
				self->client->ps.SHR_forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1 &&
				self->client->ps.SHR_forcePower >= 10 &&
				!Q_irand(0, 5)) // ~1 in 6 combos get a Force Push finisher
			{
				combo.useForcePushFinisher = qtrue;
			}

			return combo;
		}

		// =====================
		// Combo Execution Logic
		// =====================
#ifdef SP_GAME
		static void JediExecuteCombo(gentity_t * self, const saberCombo_t & combo)
		{
			if (!self || !combo.valid || combo.length <= 0)
			{
#else
		static void JediExecuteCombo(gentity_t * self, const saberCombo_t * combo)
		{
			if (!self || !combo->valid || combo->length <= 0)
			{
#endif
				return;
			}

			// Execute each move in the combo (g_saberAIRhythm: only start a string of swings, Jedi_RhythmHold)
			if (Jedi_RhythmOn())
			{
				JediPressAttack();
			}
#ifdef SP_GAME
			else
				for (int i = 0; i < combo.length; i++)
				{
					saberMoveName_t move = combo.moves[i];
#else
			else
				for (int i = 0; i < combo->length; i++)
				{
					saberMoveName_t move = combo->moves[i];
#endif
					if (move == LS_NONE)
					{
						break;
					}

					if (Jedi_SmartDFAOn() && (move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH || move == LS_A_JUMP_T__B_))
					{//item 369: no DFA out of a canned combo (no jump, no opening check), Jedi_TryDFA picks them
						move = LS_A_T2B;
					}
					self->client->ps.saberMove = move;
					JediPressAttack();
				}

			// Optional Force Push finisher
#ifdef SP_GAME
			if (combo.useForcePushFinisher)
			{
#else
			if (combo->useForcePushFinisher)
			{
#endif
				if (self->client->ps.SHR_forcePower >= 10 &&
					self->client->ps.SHR_forcePowerLevel[FP_PUSH] >= FORCE_LEVEL_1)
				{
#ifdef SP_GAME
					// Use your existing ForceThrow logic
					if (g_SerenityJediEngineMode->integer)
					{
						ForceThrow_MD(self, qfalse);
					}
					else
					{
						ForceThrow_JKA(self, qfalse);
					}
				}
			}

			// Apply cooldown so we don't spam combos
			JediSetAttackCooldown(self, Q_irand(40000, 90000));
#else
					// Use your existing ForceThrow logic
					// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
					ForceThrow(self, qfalse);
			}
				}

			// Apply cooldown so we don't spam combos
			JediSetAttackCooldown(self, Q_irand(40, 90) * 1000); // 2026-11-14: was Q_irand(40000, 90000), over the irand range limit (QRAND_MAX)
#endif
		}

		// =====================
		// Should the Jedi attempt a cinematic combo?
		// =====================

		static qboolean JediShouldAttack(gentity_t * self)
		{
			if (!self || !self->enemy)
			{
				return qfalse;
			}

			// If too far away, move toward the enemy even in cinematic mode
			if (SHR_NPC->enemy)
			{
				float dist = JediDistanceToEnemy(SHR_NPC);

				if (dist > 192.0f)
				{
					// Move forward to close the gap
					SHR_ucmd.forwardmove = 64;

					// Face the enemy
					Jedi_FaceEnemy(qtrue);
					NPC_UpdateAngles(qtrue, qtrue);
				}
			}

			// Do not override special saber states
			if (PM_SaberInBrokenParry(self->client->ps.saberMove) ||
				PM_SaberInSpecialAttack(self->client->ps.torsoAnim) ||
				PM_SpinningSaberAnim(self->client->ps.torsoAnim))
			{
				return qfalse;
			}

			// Must be on the ground
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				return qfalse;
			}

			// Enemy must also be on the ground (prevents weird mid-air combos)
			if (self->enemy->client &&
				self->enemy->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				return qfalse;
			}

			// Must have line of sight and be facing the enemy
			if (!JediHasLineOfSight(self))
			{
				return qfalse;
			}

			// Preferred cinematic combo range
			// (tight enough to hit, far enough to not clip)
			if (!JediInAttackRange(self, 64.0f, 192.0f))
			{
				return qfalse;
			}

			// Cooldown prevents spam
			if (!JediAttackCooldownReady(self))
			{
				return qfalse;
			}

			// Optional: avoid combos if stunned, pushed, or recovering
			if (self->client->ps.weaponTime > 0)
			{
				return qfalse;
			}

			return qtrue;
		}

		static void Jedi_Attack(void)
		{
			const int curmove = SHR_NPC->client->ps.saberMove;

			// If in pain animation, do not attack
			if (SHR_NPC->painDebounceTime > level.time)
			{
				if (Q_irand(0, 1))
				{
					Jedi_FaceEnemy(qtrue);
				}

				NPC_UpdateAngles(qtrue, qtrue);

				// Handle Kyle grab sequence
				if (SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_GRAB)
				{
					if (SHR_NPC->client->ps.SHR_torsoAnimTimer <= 200)
					{
						if (kyle_can_do_grab() &&
							NPC_EnemyRangeFromBolt(SHR_NPC->SHR_handRBolt) < 88.0f)
						{
							// Perform grab
#ifdef SP_GAME
							if (g_SerenityJediEngineMode->integer == 2)
							{
#else
							if (jedi_engine_mode == 2)
							{
#endif
								npc_grab_player();
							}
							else
							{
								kyle_grab_enemy();
							}
							return;
							}

						// Missed grab
						NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_KYLE_MISS,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						SHR_NPC->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
						return;
						}
					}
				return;
				}

			// Handle saber lock behavior
			if (SHR_NPC->client->ps.saberLockTime > level.time)
			{
				// Rare chance to Force Push out of a losing lock
				if (SHR_NPC->client->ps.SHR_forcePowerLevel[FP_PUSH] > FORCE_LEVEL_2 &&
					SHR_NPC->client->ps.saberLockTime < level.time + 5000 &&
					!Q_irand(0, 10))
				{
					if (SHR_CVAR(g_saberLockCinematicCamera).integer < 1)
					{
#ifdef SP_GAME
						if (g_SerenityJediEngineMode->integer)
						{
							ForceThrow_MD(NPC, qfalse);
						}
						else
						{
							ForceThrow_JKA(NPC, qfalse);
						}
#else
						// 2026-11-10 (audit): "if (jedi_engine_mode)" had the same code in both branches; kept one
						ForceThrow(NPCS.NPC, qfalse);
#endif
					}
				}
				else
				{
					float chance = 0.0f;

					// Strong pushers
					if (SHR_NPC->client->NPC_class == CLASS_DESANN ||
						SHR_NPC->client->NPC_class == CLASS_GROGU ||
						SHR_NPC->client->NPC_class == CLASS_SITHLORD ||
						SHR_NPC->client->NPC_class == CLASS_VADER ||
						SHR_NPC->client->NPC_class == CLASS_YODA ||
						!Q_stricmp("MD_Yoda", SHR_NPC->NPC_type) ||
						!Q_stricmp("md_yoda_ep2", SHR_NPC->NPC_type) ||
						!Q_stricmp("md_yod_mof", SHR_NPC->NPC_type) ||
						!Q_stricmp("md_yoda_gd", SHR_NPC->NPC_type) ||
						!Q_stricmp("Yoda", SHR_NPC->NPC_type) ||
						!Q_stricmp("md_grogu", SHR_NPC->NPC_type))
					{
						chance = (SHR_SPSKILL ? 4.0f : 3.0f);
					}
					// Mid-tier pushers
					else if (SHR_NPC->client->NPC_class == CLASS_TAVION ||
						SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
						SHR_NPC->client->NPC_class == CLASS_ALORA ||
						(SHR_NPC->client->NPC_class == CLASS_KYLE && (SHR_NPC->spawnflags & 1)))
					{
#ifdef SP_GAME
						chance = 2.0f + g_spskill->value;
					}
					// Rank-based pushers
					else
					{
						constexpr float max_chance = (float)RANK_LT / 2.0f + 3.0f;

						if (!g_spskill->value)
						{
#else
						chance = 2.0f + g_npcspskill.value;
						}
					// Rank-based pushers
					else
					{
						const float max_chance = (float)RANK_LT / 2.0f + 3.0f;

						if (!g_npcspskill.value)
						{
#endif
							chance = (float)SHR_NPCInfo->rank / 2.0f;
						}
						else
						{
							chance = (float)SHR_NPCInfo->rank / 2.0f + 1.0f;
						}

						if (chance > max_chance)
						{
							chance = max_chance;
						}
					}

					// Boss modifiers
					if (SHR_NPCInfo->aiFlags & NPCAI_BOSS_CHARACTER)
					{
						chance += Q_irand(0, 2);
					}
					else if (SHR_NPCInfo->aiFlags & NPCAI_SUBBOSS_CHARACTER)
					{
						chance += Q_irand(-1, 1);
					}

					// Attempt to push back in saber lock
#ifdef SP_GAME
					if (Q_flrand(-4.0f, chance) >= 0.0f &&
						!(NPC->client->ps.pm_flags & PMF_ATTACK_HELD))
					{
#else
					if (flrand(-4.0f, chance) >= 0.0f &&
						!(NPCS.NPC->client->ps.pm_flags & PMF_ATTACK_HELD))
					{
#endif
						SHR_ucmd.buttons |= BUTTON_ATTACK;
					}
					}

				NPC_UpdateAngles(qtrue, qtrue);
				return;
					}

			// If we dropped our saber, go after it
			if (SHR_NPC->client->ps.saberInFlight)
			{
				// Saber is not in hand
				if (SHR_SaberNum(SHR_NPC->client) > 0 &&
					SHR_SaberNum(SHR_NPC->client) < ENTITYNUM_NONE) // player is 0
				{
					if (SHR_SaberLies(SHR_NPC->client))
					{
						// Saber fell to the ground, try to pull it back
						if (Jedi_CanPullBackSaber(SHR_NPC))
						{
							SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
#ifdef SP_GAME
							NPCInfo->goalEntity = &g_entities[NPC->client->ps.saberEntityNum];
#else
							Jedi_GoalOverSaber();
#endif
							SHR_ucmd.buttons |= BUTTON_ATTACK;

							if (SHR_NPC->enemy && SHR_NPC->enemy->health > 0)
							{
								// Get our saber back now
								Jedi_Move(SHR_NPCInfo->goalEntity, qfalse);
								NPC_UpdateAngles(qtrue, qtrue);

								if (SHR_NPC->enemy->s.weapon == WP_SABER)
								{
									// Continue evasion while retrieving saber
									vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
									float enemy_dist = 0.0f, enemy_movespeed = 0.0f;

									jedi_set_enemy_info(
										enemy_dest,
										enemy_dir,
										&enemy_dist,
										enemy_movedir,
										&enemy_movespeed,
										300);

									Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
								}
								return;
							}
						}
					}
				}
			}

			if (SHR_NPC->enemy)
			{
#ifdef SP_GAME
				// Enemy is dead, and we killed them
				if (NPC->enemy->health <= 0 &&
					NPC->enemy->enemy == NPC &&
					(NPC->client->playerTeam != TEAM_PLAYER ||
						(NPC->client->NPC_class == CLASS_KYLE && (NPC->spawnflags & 1) && NPC->enemy == player)))
				{
#else
				// Enemy is dead, and we killed them
				// (2026-12-20) not a Force Projection copy (w_force.c): it lives 5 to 10 seconds and spent them standing over its
				// first kill with the saber off. SP's copy is on the player's team and never comes here.
				if (NPCS.NPC->enemy->health <= 0 &&
					NPCS.NPC->enemy->enemy == NPCS.NPC &&
					!G_IsForceProjection(NPCS.NPC) &&
					(NPCS.NPC->client->playerTeam != NPCTEAM_PLAYER ||
						(NPCS.NPC->client->NPC_class == CLASS_KYLE && (NPCS.NPC->spawnflags & 1) && (NPCS.NPC->enemy && NPCS.NPC->enemy->s.number < MAX_CLIENTS))))
				{
#endif
					// Keep looking for other enemies
					SHR_NPCInfo->enemyCheckDebounceTime = 0;

					// Non-saber users that may gloat
					if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT ||
						SHR_NPC->client->NPC_class == CLASS_MANDALORIAN ||
						SHR_NPC->client->NPC_class == CLASS_JANGO ||
						SHR_NPC->client->NPC_class == CLASS_JANGODUAL ||
						SHR_NPC->client->NPC_class == CLASS_CALONORD ||
						(SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPC->s.weapon != WP_SABER) ||
						(SHR_NPC->client->NPC_class == CLASS_CALONORD && SHR_NPC->s.weapon != WP_SABER) ||
						(SHR_NPC->client->NPC_class == CLASS_GROGU && SHR_NPC->s.weapon != WP_SABER) ||
						SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
					{
						if (SHR_NPCInfo->walkDebounceTime < level.time && SHR_NPCInfo->walkDebounceTime >= 0)
						{
							TIMER_Set(SHR_NPC, "gloatTime", 10000);
							SHR_NPCInfo->walkDebounceTime = -1;
						}

						if (!TIMER_Done(SHR_NPC, "gloatTime"))
						{
							// Walk toward the fallen enemy if allowed to chase
							if (DistanceHorizontalSquared(SHR_NPC->client->renderInfo.eyePoint,
								SHR_NPC->enemy->SHR_currentOrigin) > 4096 &&
								(SHR_NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
							{
								SHR_NPCInfo->goalEntity = SHR_NPC->enemy;
								Jedi_Move(SHR_NPC->enemy, qfalse);
								SHR_ucmd.buttons |= BUTTON_WALKING;
							}
							else
							{
								TIMER_Set(SHR_NPC, "gloatTime", 0);
							}
						}
						else if (SHR_NPCInfo->walkDebounceTime == -1)
						{
							SHR_NPCInfo->walkDebounceTime = -2;
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 3000);
#ifdef SP_GAME
							jediSpeechDebounceTime[NPC->client->playerTeam] = level.time + 3000;
#else
							jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = level.time + 3000;
#endif
							SHR_NPCInfo->desiredPitch = 0;
							SHR_NPCInfo->goalEntity = NULL;
						}

						Jedi_FaceEnemy(qtrue);
						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}

					// Clear parry timer and saber block state
					if (!TIMER_Done(SHR_NPC, "parryTime"))
					{
						TIMER_Set(SHR_NPC, "parryTime", -1);
						SHR_NPC->client->ps.SHR_forcePowerDebounce[FP_SABER_DEFENSE] = level.time + 500;
					}

					SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;

#ifdef SP_GAME
					if (NPC->client->ps.SaberActive() || NPC->client->ps.saberInFlight)
					{
						// Saber is still on (or in flight), erode aggression and keep facing enemy
						jedi_aggression_erosion(-2);

						if (!NPC->client->ps.SaberActive() && !NPC->client->ps.saberInFlight)
						{
#else
					if (SHR_SaberActive(&NPCS.NPC->client->ps) || NPCS.NPC->client->ps.saberInFlight)
					{
						// Saber is still on (or in flight), erode aggression and keep facing enemy
						jedi_aggression_erosion(-2);

						if (!SHR_SaberActive(&NPCS.NPC->client->ps) && !NPCS.NPC->client->ps.saberInFlight)
						{
#endif
							// Saber turned off in hand, gloat
							G_AddVoiceEvent(SHR_NPC, Q_irand(EV_VICTORY1, EV_VICTORY3), 6000);
#ifdef SP_GAME
							jediSpeechDebounceTime[NPC->client->playerTeam] = level.time + 6000;
#else
							jediSpeechDebounceTime[JEDI_SPEECH_TEAM(NPCS.NPC->client->playerTeam)] = level.time + 6000;
#endif
							SHR_NPCInfo->desiredPitch = 0;
							SHR_NPCInfo->goalEntity = NULL;
						}

						TIMER_Set(SHR_NPC, "gloatTime", 10000);
					}

#ifdef SP_GAME
					if (NPC->client->ps.SaberActive() ||
						NPC->client->ps.saberInFlight ||
						!TIMER_Done(NPC, "gloatTime"))
					{
#else
					if (SHR_SaberActive(&NPCS.NPC->client->ps) ||
						NPCS.NPC->client->ps.saberInFlight ||
						!TIMER_Done(NPCS.NPC, "gloatTime"))
					{
#endif
						// Keep walking toward the fallen enemy if allowed to chase
						if (DistanceHorizontalSquared(SHR_NPC->client->renderInfo.eyePoint,
							SHR_NPC->enemy->SHR_currentOrigin) > 4096 &&
							(SHR_NPCInfo->scriptFlags & SCF_CHASE_ENEMIES)) // 64 squared
						{
							SHR_NPCInfo->goalEntity = SHR_NPC->enemy;
							Jedi_Move(SHR_NPC->enemy, qfalse);
							SHR_ucmd.buttons |= BUTTON_WALKING;
						}
						else
						{
							// Reached the body; optionally heal or recharge
							if (SHR_NPC->health < SHR_MAXHEALTH(SHR_NPC))
							{
#ifdef SP_GAME
								if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD &&
									NPC->weaponModel[0] != -1)
								{
#else
								if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD &&
									NPCS.NPC->client->weaponGhoul2[0] != NULL)
								{
#endif
									tavion_sith_sword_recharge();
								}
								else if ((SHR_NPC->client->ps.SHR_forcePowersKnown & (1 << FP_HEAL)) &&
									!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_HEAL)))
								{
									ForceHeal(SHR_NPC);
								}
								}
							}

						Jedi_FaceEnemy(qtrue);
						NPC_UpdateAngles(qtrue, qtrue);
						return;
						}
					}
					}

			// If we do not have a valid enemy, handle special cases and idle
			if (SHR_NPC->enemy &&
				SHR_NPC->enemy->s.weapon == WP_TURRET &&
				!Q_stricmp("PAS", SHR_NPC->enemy->classname))
			{
				if (SHR_NPC->enemy->count <= 0)
				{
					// Turret is out of ammo
					if (SHR_NPC->enemy->activator && NPC_ValidEnemy(SHR_NPC->enemy->activator))
					{
						gentity_t* turretOwner = SHR_NPC->enemy->activator;
						G_ClearEnemy(SHR_NPC);
						G_SetEnemy(SHR_NPC, turretOwner);
					}
					else
					{
						G_ClearEnemy(SHR_NPC);
					}
				}
			}
			else if (SHR_NPC->enemy &&
				SHR_NPC->enemy->NPC &&
				SHR_NPC->enemy->NPC->charmedTime > level.time)
			{
				// Enemy was charmed
				if (OnSameTeam(SHR_NPC, SHR_NPC->enemy))
				{
					// Now on our team
					G_ClearEnemy(SHR_NPC);
				}
			}

#ifdef SP_GAME
			if (NPC->client->playerTeam == TEAM_ENEMY &&
				NPC->client->enemyTeam == TEAM_PLAYER &&
				NPC->enemy &&
				NPC->enemy->client &&
				NPC->enemy->client->playerTeam != NPC->client->enemyTeam &&
				OnSameTeam(NPC, NPC->enemy) &&
				!(NPC->svFlags & SVF_LOCKEDENEMY))
			{
#else
			if (NPCS.NPC->client->playerTeam == NPCTEAM_ENEMY &&
				NPCS.NPC->client->enemyTeam == NPCTEAM_PLAYER &&
				NPCS.NPC->enemy &&
				NPCS.NPC->enemy->client &&
				NPCS.NPC->enemy->client->playerTeam != NPCS.NPC->client->enemyTeam &&
				OnSameTeam(NPCS.NPC, NPCS.NPC->enemy) &&
				!(NPCS.NPC->r.svFlags & SVF_LOCKEDENEMY))
			{
#endif
				// An evil Jedi somehow got another evil NPC as an enemy; likely charm expired
				if (!NPC_ValidEnemy(SHR_NPC->enemy))
				{
					G_ClearEnemy(SHR_NPC);
				}
			}

#ifdef SP_GAME
			NPC_CheckEnemy(qtrue, qtrue);
#else
			NPC_CheckEnemy(qtrue, qtrue, qtrue);
#endif

			if (!SHR_NPC->enemy)
			{
				SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;

				if (SHR_NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
				{
					// Lost the target, revert to default behavior
					SHR_NPCInfo->tempBehavior = BS_DEFAULT;
					NPC_UpdateAngles(qtrue, qtrue);
					return;
				}

				jedi_patrol(); // Previously called Idle
				return;
			}

			// Always face enemy if we have one
			SHR_NPCInfo->combatMove = qtrue;

			// Track the enemy and attempt to kill them
			jedi_combat();

			if (!(SHR_NPCInfo->scriptFlags & SCF_CHASE_ENEMIES) ||
				((SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_HEAL)) &&
					SHR_NPC->client->ps.SHR_forcePowerLevel[FP_HEAL] < FORCE_LEVEL_2))
			{
				// Do not move while healing or when not allowed to chase
				SHR_ucmd.forwardmove = 0;
				SHR_ucmd.rightmove = 0;

				if (SHR_ucmd.upmove > 0)
				{
					SHR_ucmd.upmove = 0;
				}

				SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
				VectorClear(SHR_NPC->client->ps.moveDir);
			}

			// While in the air, clear movement to avoid jump issues
			if (SHR_NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				SHR_ucmd.forwardmove = 0;
				SHR_ucmd.rightmove = 0;
				VectorClear(SHR_NPC->client->ps.moveDir);
			}

			if (!TIMER_Done(SHR_NPC, "duck"))
			{
				SHR_ucmd.upmove = -127;
			}

			if (SHR_NPC->client->NPC_class != CLASS_BOBAFETT &&
				SHR_NPC->client->NPC_class != CLASS_MANDALORIAN &&
				SHR_NPC->client->NPC_class != CLASS_JANGO &&
				SHR_NPC->client->NPC_class != CLASS_JANGODUAL &&
				(SHR_NPC->client->NPC_class != CLASS_REBORN || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_CALONORD || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_GROGU || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_GUARD || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_SITHLORD || SHR_NPC->s.weapon == WP_SABER) &&
				SHR_NPC->client->NPC_class != CLASS_ROCKETTROOPER)
			{
				if (PM_SaberInBrokenParry(SHR_NPC->client->ps.saberMove) ||
					SHR_NPC->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN)
				{
					// Do not pull saber while being blocked
					SHR_ucmd.buttons &= ~BUTTON_ATTACK;
				}
			}

			if ((SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE) || // Not allowed to attack
				(((SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_HEAL)) &&
					SHR_NPC->client->ps.SHR_forcePowerLevel[FP_HEAL] < FORCE_LEVEL_3)) ||
				((SHR_NPC->client->ps.saberEventFlags & SEF_INWATER) &&
					!SHR_NPC->client->ps.saberInFlight)) // Saber in water
			{
#ifdef SP_GAME
				ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS);
#else
				NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER);
#endif
			}

			if (SHR_NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
			{
				SHR_ucmd.upmove = 0;
				SHR_NPC->client->ps.SHR_forceJumpCharge = 0;
			}

			if (SHR_NPC->client->NPC_class != CLASS_BOBAFETT &&
				SHR_NPC->client->NPC_class != CLASS_MANDALORIAN &&
				SHR_NPC->client->NPC_class != CLASS_JANGO &&
				SHR_NPC->client->NPC_class != CLASS_JANGODUAL &&
				(SHR_NPC->client->NPC_class != CLASS_REBORN || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_CALONORD || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_GROGU || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_GUARD || SHR_NPC->s.weapon == WP_SABER) &&
				(SHR_NPC->client->NPC_class != CLASS_SITHLORD || SHR_NPC->s.weapon == WP_SABER) &&
				SHR_NPC->client->NPC_class != CLASS_ROCKETTROOPER)
			{
				jedi_check_decrease_saberAnimLevel();
			}    // Enemy attack vocalization (anger noises)
			if ((SHR_ucmd.buttons & BUTTON_ATTACK) && SHR_NPC->client->playerTeam == SHR_TEAM_ENEMY)
			{
				if (Q_irand(0, SHR_NPC->client->ps.SHR_saberAnimLevel) > 0 &&
					Q_irand(0, SHR_MAXHEALTH(SHR_NPC) + 10) > SHR_NPC->health &&
					!Q_irand(0, 3))
				{
					// More hurt + stronger attack = more likely to play anger sound
					G_AddVoiceEvent(SHR_NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 10000);
				}
			}

			// Kata attacks override everything else
			if (Jedi_CheckKataAttack())
			{
				// Doing a kata attack
			}
			else
			{
				// Special combat behavior for saber-using NPCs
				if (SHR_NPC->client->NPC_class != CLASS_BOBAFETT &&
					SHR_NPC->client->NPC_class != CLASS_MANDALORIAN &&
					SHR_NPC->client->NPC_class != CLASS_JANGO &&
					SHR_NPC->client->NPC_class != CLASS_JANGODUAL &&
					(SHR_NPC->client->NPC_class != CLASS_REBORN || SHR_NPC->s.weapon == WP_SABER) &&
					(SHR_NPC->client->NPC_class != CLASS_CALONORD || SHR_NPC->s.weapon == WP_SABER) &&
					(SHR_NPC->client->NPC_class != CLASS_GROGU || SHR_NPC->s.weapon == WP_SABER) &&
					(SHR_NPC->client->NPC_class != CLASS_SITHLORD || SHR_NPC->s.weapon == WP_SABER) &&
					SHR_NPC->client->NPC_class != CLASS_ROCKETTROOPER)
				{
					// High-tier NPCs may activate Force Speed if the player does
					if (SHR_NPC->client->NPC_class == CLASS_TAVION ||
						SHR_NPC->client->NPC_class == CLASS_YODA ||
						SHR_NPC->client->NPC_class == CLASS_SHADOWTROOPER ||
						SHR_NPC->client->NPC_class == CLASS_ALORA ||
						(SHR_SPSKILL &&
							(SHR_NPC->client->NPC_class == CLASS_DESANN ||
								SHR_NPC->client->NPC_class == CLASS_GROGU ||
								SHR_NPC->client->NPC_class == CLASS_SITHLORD ||
								SHR_NPC->client->NPC_class == CLASS_VADER ||
								SHR_NPCInfo->rank >= Q_irand(RANK_CREWMAN, RANK_CAPTAIN))))
					{
						if (SHR_NPC->enemy &&
							SHR_IsPlayer(SHR_NPC->enemy) &&
							SHR_NPC->enemy->client &&
							(SHR_NPC->enemy->client->ps.SHR_forcePowersActive & (1 << FP_SPEED)) &&
							!(SHR_NPC->client->ps.SHR_forcePowersActive & (1 << FP_SPEED)))
						{
							int chance = 0;
							switch (SHR_SPSKILL)
							{
							case 0: chance = 9; break;
							case 1: chance = 3; break;
							case 2: chance = 1; break;
							default: break;
							}

							if (!Q_irand(0, chance))
							{
								ForceSpeed(SHR_NPC, 0);
							}
						}
					}
				}

				// Alora special movement and attacks
				if (SHR_NPC->client->NPC_class == CLASS_ALORA && !npc_is_sith_lord(SHR_NPC))
				{
					// Special dual saber throw
					if (SHR_ucmd.buttons & BUTTON_ALT_ATTACK)
					{
						if (SHR_NPC->client->ps.SHR_saberAnimLevel == SS_DUAL &&
							!SHR_NPC->client->ps.saberInFlight)
						{
							if (Distance(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) >= 120)
							{
#ifdef SP_GAME
								NPC_SetAnim(NPC, SETANIM_BOTH, BOTH_ALORA_SPIN_THROW,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#else
								NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, BOTH_ALORA_SPIN_THROW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
								SHR_NPC->client->ps.weaponTime = SHR_NPC->client->ps.SHR_torsoAnimTimer;
							}
						}
					}
					// Alora flip-toward-player behavior
					else if (SHR_NPC->enemy &&
						SHR_ucmd.forwardmove > 0 &&
						fabs((float)SHR_ucmd.rightmove) < 32 &&
						!(SHR_ucmd.buttons & BUTTON_WALKING) &&
						!(SHR_ucmd.buttons & BUTTON_ATTACK) &&
						SHR_NPC->client->ps.saberMove == LS_READY &&
						SHR_NPC->client->ps.legsAnim == BOTH_RUN_DUAL)
					{
						if (Distance(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) > 80)
						{
							if (SHR_NPC->client->ps.legsAnim == BOTH_FLIP_F ||
								SHR_NPC->client->ps.legsAnim == BOTH_FLIP_F_ANI ||
								SHR_NPC->client->ps.legsAnim == BOTH_FLIP_F_GALEN ||
								SHR_NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_1 ||
								SHR_NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_2 ||
								SHR_NPC->client->ps.legsAnim == BOTH_ALORA_FLIP_3)
							{
								if (SHR_NPC->client->ps.SHR_legsAnimTimer <= 200 && Q_irand(0, 2))
								{
#ifdef SP_GAME
									NPC_SetAnim(NPC, SETANIM_BOTH,
										Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3),
										SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
								}
							}
							else if (!Q_irand(0, 6))
							{
								NPC_SetAnim(NPC, SETANIM_BOTH,
									Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3),
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#else
									NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
							else if (!Q_irand(0, 6))
							{
								NPC_SetAnim(NPCS.NPC, SETANIM_BOTH, Q_irand(BOTH_ALORA_FLIP_1, BOTH_ALORA_FLIP_3), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#endif
							}
					}
				}
			}
			}

			/* -------------------------------------------------------------------------
			   Main cleaned interaction logic
			   - Call this where your original block ran.
			   - Preserves original animations, voice events and timing.
			   ------------------------------------------------------------------------- */
			if (SHR_NPC && SHR_NPC->enemy && SHR_NPC->enemy->s.number < MAX_CLIENTS)
			{
				gentity_t* enemy = SHR_NPC->enemy;

				// quick exclusion by class
				if (NPC_IsExcludedForGestures(SHR_NPC))
				{
					// excluded classes do nothing here
				}
				else if (NPC_CanReactToEnemy(SHR_NPC, enemy) && IsSurrendering(enemy))
				{
					// Enemy is surrendering: gloat and sheathe saber if needed
					NPC_PlayGloatAndMaybeSheathe(SHR_NPC);
					return;
				}
				else if (NPC_CanReactToEnemy(SHR_NPC, enemy) && IsCowering(enemy))
				{
					// Enemy is cowering: gloat and sheathe saber if needed
					NPC_PlayGloatAndMaybeSheathe(SHR_NPC);
					return;
				}
				else if (NPC_CanReactToEnemy(SHR_NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_RESPECTING)))
				{
					// Enemy is showing respect: NPC bows or handsignal and may speak
					if (SHR_NPC->s.weapon == WP_SABER)
					{
						WP_DeactivateSaber(SHR_NPC);
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						NPC_HandleSpeechDebounceAndIncrement(SHR_NPC);
					}
					else
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

						NPC_HandleSpeechDebounceAndIncrement(SHR_NPC);
					}
				}
				else if (NPC_CanReactToEnemy(SHR_NPC, enemy) && (enemy->client->ps.communicatingflags & (1 << CF_GESTURING)))
				{
					// Enemy gestured: return gesture or taunt depending on saber and saber level
					if (SHR_NPC->s.weapon == WP_SABER)
					{
#ifdef SP_GAME
						if (NPC->client->friendlyfaction == FACTION_NEUTRAL)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
#else
						if ((NPCS.NPC->client->playerTeam == NPCTEAM_NEUTRAL))
						{
							if (BG_MasterAnimStyleActive())
							{
#endif
								if (Jedi_Animationstyletable(SHR_NPC).isCountDooku == qtrue)
								{
									NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							switch (SHR_NPC->client->ps.SHR_saberAnimLevel)
							{
							case SS_FAST:
							case SS_TAVION:
							case SS_MEDIUM:
							case SS_STRONG:
							case SS_DESANN:
							case SS_BLASTER: // SS_BLASTER
#ifdef SP_GAME
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
#else
								if (BG_MasterAnimStyleActive())
								{
#endif
									if (Jedi_Animationstyletable(SHR_NPC).isCountDooku == qtrue)
									{
										NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									}
									else
									{
										NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									}
								}
								else
								{
									NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								break;
							case SS_DUAL:
								SHR_ActivateSaber(SHR_NPC);
								NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							case SS_STAFF:
								SHR_ActivateSaber(SHR_NPC);
								NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								break;
							default:
								break;
								}
							}

						NPC_HandleSpeechDebounceAndIncrement(SHR_NPC);
						}
					else
					{
						NPC_SetAnim(SHR_NPC, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						NPC_HandleSpeechDebounceAndIncrement(SHR_NPC);
					}
							}
						}

			// =====================
			// Dynamic Cinematic/Raven Switching
			// =====================
			if (!SHR_NPC || !SHR_NPC->client)
			{
				return;
			}

			// Conditions that *allow* cinematic mode
			qboolean cinematicAllowed = qfalse;

#ifdef SP_GAME
			if (g_SerenityJediEngineMode->integer == 2)
			{
#else
			if (jedi_engine_mode == 2)
			{
#endif
				// 1. Low health increases chance of cinematic mode
				if (SHR_NPC->health < (SHR_MAXHEALTH(SHR_NPC) * 0.35f))
				{
					if (!Q_irand(0, 2)) // ~33% chance
					{
						cinematicAllowed = qtrue;
					}
				}

				// 2. Low blockpoints increases chance of cinematic mode
				if (SHR_NPC->client->ps.SHR_blockPoints < 30)
				{
					if (!Q_irand(0, 1)) // ~50% chance
					{
						cinematicAllowed = qtrue;
					}
				}

				// =====================
				// Cinematic Mode
				// =====================
				if (cinematicAllowed && JediShouldAttack(SHR_NPC) && TIMER_Done(SHR_NPC, "stabDownGo")) // not while going for a ground stab
				{
					JediHandleSpacing(SHR_NPC);
					JediHandleCounterattacks(SHR_NPC);

					saberCombo_t combo = JediChooseCombo(SHR_NPC);

					if (combo.valid)
					{
#ifdef SP_GAME
						JediExecuteCombo(NPC, combo);
#else
						JediExecuteCombo(NPCS.NPC, &combo);
#endif

						// IMPORTANT:
					// Do NOT return here.
					// We want Raven movement/pathing to continue.
					}
				}
			}

			// =====================
			// Otherwise: Raven fallback logic continues below
			// =====================

			// 2026-11-10 (DH): the cinematic spacing above runs after Jedi_TimersApply, so hold at saber reach again here
			Jedi_HoldAtSaberReach();

			// If NAV is not moving us but ucmds are, set movement speed manually
			if (VectorCompare(SHR_NPC->client->ps.moveDir, vec3_origin) &&
				(SHR_ucmd.forwardmove || SHR_ucmd.rightmove))
			{
				if (SHR_ucmd.buttons & BUTTON_WALKING)
				{
					SHR_NPC->client->ps.speed = SHR_NPCInfo->stats.walkSpeed;
				}
				else
				{
					SHR_NPC->client->ps.speed = SHR_NPCInfo->stats.runSpeed;
				}
			}

			if (PM_SaberInStart(curmove) || PM_SaberInTransition(curmove))
			{
				SHR_ucmd.buttons |= BUTTON_ATTACK;
			}
			}

		//added all SP code used for the Rosh boss fight
		qboolean Rosh_BeingHealed(const gentity_t * self)
		{
			if (self
				&& self->NPC
				&& self->client
				&& self->NPC->aiFlags & NPCAI_ROSH
				&& self->flags & FL_UNDYING
				&& (self->health == 1 //need healing
					|| self->client->ps.powerups[PW_INVINCIBLE] > level.time)) //being healed
			{
				return qtrue;
			}
			return qfalse;
		}

		qboolean rosh_twin_present(void)
		{
			const gentity_t* foundTwin = G_Find(NULL, FOFS(NPC_type), "DKothos");
			if (!foundTwin
				|| foundTwin->health < 0)
			{
				foundTwin = G_Find(NULL, FOFS(NPC_type), "VKothos");
			}
			if (!foundTwin
				|| foundTwin->health < 0)
			{
				//oh well, both twins are dead...
				return qfalse;
			}
			return qtrue;
		}

		qboolean rosh_twin_near_by(const gentity_t * self)
		{
			const gentity_t* foundTwin = G_Find(NULL, FOFS(NPC_type), "DKothos");
			if (!foundTwin
				|| foundTwin->health < 0)
			{
				foundTwin = G_Find(NULL, FOFS(NPC_type), "VKothos");
			}
			if (!foundTwin
				|| foundTwin->health < 0)
			{
				//oh well, both twins are dead...
				return qfalse;
			}
			if (self->client
				&& foundTwin->client)
			{
				if (Distance(self->SHR_currentOrigin, foundTwin->SHR_currentOrigin) <= 512.0f
					&& G_ClearLineOfSight(self->client->renderInfo.eyePoint, foundTwin->client->renderInfo.eyePoint,
						foundTwin->s.number, MASK_OPAQUE))
				{
					//make them look charge me for a bit while I do this
					TIMER_Set(self, "chargeMeUp", Q_irand(2000, 4000));
					return qtrue;
				}
			}
			return qfalse;
		}

#ifndef SP_GAME
		// SP plays force/kothos_recharge.efx on the model (DH 2026-11-03, NPC parity batch E)
		static void Kothos_RechargeEffect(gentity_t * ent)
		{
			vec3_t up = { 0, 0, 1 };
			G_PlayEffectID(G_EffectIndex("force/kothos_recharge.efx"), ent->r.currentOrigin, up);
		}
#endif

		static qboolean kothos_heal_rosh(void)
		{
			//this NPC attempts to heal the heal target (the rosh boss normally).
			if (SHR_NPC->client
				&& SHR_NPC->client->leader
				&& SHR_NPC->client->leader->client)
			{
				if (DistanceSquared(SHR_NPC->client->leader->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) <= 256 * 256
					&& G_ClearLineOfSight(SHR_NPC->client->leader->client->renderInfo.eyePoint, SHR_NPC->client->renderInfo.eyePoint,
						SHR_NPC->s.number, MASK_OPAQUE))
				{
#ifdef SP_GAME
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (Jedi_Animationstyletable(NPC).isGalenMarek == qtrue)
						{
							NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (Jedi_Animationstyletable(NPC).isPalpatine == qtrue)
						{
							NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
#endif
							NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
						}
					}
					else
					{
						NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_FORCE_2HANDEDLIGHTNING_HOLD,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
#endif
					SHR_NPC->client->ps.SHR_torsoAnimTimer = 1000;

#ifdef SP_GAME
					//FIXME: unique effect and sound
					//NPC->client->ps.eFlags |= EF_POWERING_ROSH;
					if (NPC->ghoul2.size())
					{
						mdxaBone_t boltMatrix = { 0 };
						vec3_t fx_org = { 0 }, fx_dir = { 0 };
						const vec3_t angles = { 0, NPC->currentAngles[YAW], 0 };

						gi.G2API_GetBoltMatrix(NPC->ghoul2, NPC->playerModel,
							Q_irand(0, 1) ? NPC->handLBolt : NPC->handRBolt,
							&boltMatrix, angles, NPC->currentOrigin, cg.time ? cg.time : level.time,
							nullptr, NPC->s.modelScale);
#else
					if (NPCS.NPC->ghoul2)
					{
						mdxaBone_t boltMatrix = { 0 };
						vec3_t fx_org = { 0 }, fx_dir = { 0 }, angles = { 0 };

						VectorSet(angles, 0, NPCS.NPC->r.currentAngles[YAW], 0);

						trap->G2API_GetBoltMatrix(NPCS.NPC->ghoul2, 0,
							Q_irand(0, 1) ? NPCS.NPC->client->renderInfo.handLBolt : NPCS.NPC->client->renderInfo.handRBolt, // (SP)
							&boltMatrix, angles, NPCS.NPC->r.currentOrigin, level.time,
							NULL, NPCS.NPC->modelScale);
#endif
						SHR_GiveMeVector(boltMatrix, ORIGIN, fx_org);
						VectorSubtract(SHR_NPC->client->leader->SHR_currentOrigin, fx_org, fx_dir);
						VectorNormalize(fx_dir);
						G_PlayEffect(G_EffectIndex("force/kothos_beam.efx"), fx_org, fx_dir);
					}
#ifdef SP_GAME
					//BEG HACK LINE
					gentity_t* tent = G_TempEntity(NPC->currentOrigin, EV_KOTHOS_BEAM);
					tent->svFlags |= SVF_BROADCAST;
					tent->s.otherEntityNum = NPC->s.number;
					tent->s.otherentityNum2 = NPC->client->leader->s.number;
#endif
					//END HACK LINE

					SHR_NPC->client->leader->health += Q_irand(1 + SHR_SPSKILL * 2, 4 + SHR_SPSKILL * 3);
					//from 1-5 to 4-10
					if (SHR_NPC->client->leader->client)
					{
						if (SHR_NPC->client->leader->client->ps.legsAnim == BOTH_FORCEHEAL_START
							&& SHR_NPC->client->leader->health >= SHR_MAXHEALTH(SHR_NPC->client->leader))
						{
							//let him get up now
							NPC_SetAnim(SHR_NPC->client->leader, SETANIM_BOTH, BOTH_FORCEHEAL_STOP,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
							//FIXME: temp effect
							G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->client->leader->playerModel, 0,
								NPC->client->leader->s.number, NPC->client->leader->currentOrigin,
								NPC->client->leader->client->ps.torsoAnimTimer, qfalse);
#else
							NPCS.NPC->client->leader->flags &= ~FL_GODMODE;
							Kothos_RechargeEffect(NPCS.NPC->client->leader); // (SP: FIXME: temp effect)
#endif
							//make him invincible while we recharge him
							SHR_NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + SHR_NPC->client->leader->client->
								ps.SHR_torsoAnimTimer;
							SHR_NPC->client->leader->NPC->ignorePain = qfalse;
							SHR_NPC->client->leader->health = SHR_MAXHEALTH(SHR_NPC->client->leader);
						}
						else
						{
#ifdef SP_GAME
							G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->client->leader->playerModel, 0,
								NPC->client->leader->s.number, NPC->client->leader->currentOrigin, 500, qfalse);
#else
							Kothos_RechargeEffect(NPCS.NPC->client->leader); // (SP)
#endif
							SHR_NPC->client->leader->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
						}
					}
					//decrement
					SHR_NPC->count--;
					if (!SHR_NPC->count)
					{
						TIMER_Set(SHR_NPC, "healRoshDebounce", Q_irand(5000, 10000));
						SHR_NPC->count = 100;
					}
					//now protect me, too
					if (SHR_SPSKILL)
					{
						//not on easy
#ifdef SP_GAME
						G_PlayEffect(G_EffectIndex("force/kothos_recharge.efx"), NPC->playerModel, 0, NPC->s.number,
							NPC->currentOrigin, 500, qfalse);
#else
						Kothos_RechargeEffect(NPCS.NPC); // (SP; MP gave Rosh god mode here and never took it away)
#endif
						SHR_NPC->client->ps.powerups[PW_INVINCIBLE] = level.time + 500;
					}
					return qtrue;
					}
				}
			return qfalse;
			}

		static qboolean kothos_retreat(void)
		{
#ifdef SP_GAME
			STEER::Activate(NPC);
			STEER::Evade(NPC, NPC->enemy);
			STEER::AvoidCollisions(NPC, NPC->client->leader);
			STEER::DeActivate(NPC, &ucmd);
#else
			// SP: back away from the enemy (steering, NPC_steer.c)
			STEER_Activate(NPCS.NPC);
			STEER_Evade(NPCS.NPC, NPCS.NPC->enemy);
			STEER_AvoidCollisions(NPCS.NPC, NPCS.NPC->client->leader);
			STEER_DeActivate(NPCS.NPC, &NPCS.ucmd);
#endif
			if (SHR_NPCInfo->aiFlags & NPCAI_BLOCKED)
			{
				if (level.time - SHR_NPCInfo->blockedDebounceTime > 1000)
				{
					return qfalse;
				}
			}
			return qtrue;
		}

#ifdef SP_GAME
		constexpr auto TWINS_DANGER_DIST_EASY = 128.0f * 128.0f;
		constexpr auto TWINS_DANGER_DIST_MEDIUM = 192.0f * 192.0f;
		constexpr auto TWINS_DANGER_DIST_HARD = 256.0f * 256.0f;
#endif

		static float twins_danger_dist(void)
		{
			switch (SHR_SPSKILL)
			{
			case 0:
				return TWINS_DANGER_DIST_EASY;
			case 1:
				return TWINS_DANGER_DIST_MEDIUM;
			case 2:
			default:
				return TWINS_DANGER_DIST_HARD;
			}
		}

#ifdef SP_GAME
		static qboolean jedi_in_special_move()
		{
#else
		qboolean jedi_in_special_move(void)
		{
#endif
			if (SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_PA_1
				|| SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_PA_2
				|| SHR_NPC->client->ps.torsoAnim == BOTH_KYLE_PA_3
				|| SHR_NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_1
				|| SHR_NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_2
				|| SHR_NPC->client->ps.torsoAnim == BOTH_PLAYER_PA_3
				|| SHR_NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_END
				|| SHR_NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRABBED)
			{
				NPC_UpdateAngles(qtrue, qtrue);
				return qtrue;
			}

			if (jedi_in_no_ai_anim(SHR_NPC))
			{
				//in special anims, don't do force powers or attacks, just face the enemy
				if (SHR_NPC->enemy)
				{
					NPC_FaceEnemy(qtrue);
				}
				else
				{
					NPC_UpdateAngles(qtrue, qtrue);
				}
				return qtrue;
			}

			if (SHR_NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_START
				|| SHR_NPC->client->ps.torsoAnim == BOTH_FORCE_DRAIN_GRAB_HOLD)
			{
				if (!TIMER_Done(SHR_NPC, "draining"))
				{
					//FIXME: what do we do if we ran out of power?  NPC's can't?
					//FIXME: don't keep turning to face enemy or we'll end up spinning around
					SHR_ucmd.buttons |= BUTTON_FORCE_DRAIN;
				}
				NPC_UpdateAngles(qtrue, qtrue);
				return qtrue;
			}

			if ((SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_START || SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_HOLD
				|| SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_STOP || SHR_NPC->client->ps.torsoAnim == BOTH_TAVION_SCEPTERGROUND)
				&& SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
			{
				// (2026-12-15) she stands still in a scepter attack. PMF_TIME_KNOCKBACK, which holds her, also takes away her
				// ground friction: on uneven ground she slid around like on ice (MP: up to 170 a second, off ledges)
				SHR_NPC->client->ps.velocity[0] = SHR_NPC->client->ps.velocity[1] = 0.0f;
			}

			if (SHR_NPC->client->ps.torsoAnim == BOTH_TAVION_SWORDPOWER)
			{
				SHR_NPC->health += Q_irand(1, 2);
#ifdef SP_GAME
				if (NPC->health > NPC->max_health)
				{
					NPC->health = NPC->max_health;
#else
				if (NPCS.NPC->health > NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH])
				{
					NPCS.NPC->health = NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH];
#endif
				}
				NPC_UpdateAngles(qtrue, qtrue);
				return qtrue;
				}

			if (SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_START)
			{
				//going into the scepter laser attack
				if (SHR_NPC->client->ps.SHR_torsoAnimTimer <= 100)
				{
					//go into the hold
#ifdef SP_GAME
					G_PlayEffect(G_EffectIndex("scepter/beam.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number, NPC->currentOrigin, 10000, qtrue);
#else
					NPCS.NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/loop.wav");
#endif

					SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
					NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_SCEPTER_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					SHR_NPC->client->ps.SHR_torsoAnimTimer += 200;
					SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
					SHR_NPC->client->ps.pm_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
					SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					VectorClear(SHR_NPC->client->ps.velocity);
					VectorClear(SHR_NPC->client->ps.moveDir);
				}
				if (SHR_NPC->enemy)
				{
					NPC_FaceEnemy(qtrue);
				}
				else
				{
					NPC_UpdateAngles(qtrue, qtrue);
				}
				return qtrue;
			}

			if (SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_HOLD)
			{
				//in the scepter laser attack
				if (SHR_NPC->client->ps.SHR_torsoAnimTimer <= 100)
				{
					SHR_NPC->s.loopSound = 0;
#ifdef SP_GAME
					G_StopEffect(G_EffectIndex("scepter/beam.efx"), NPC->weaponModel[1], NPC->genericBolt1, NPC->s.number);
#endif
					SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
					NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_SCEPTER_STOP, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					SHR_NPC->painDebounceTime = level.time + SHR_NPC->client->ps.SHR_torsoAnimTimer;
					SHR_NPC->client->ps.pm_time = SHR_NPC->client->ps.SHR_torsoAnimTimer;
					SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					VectorClear(SHR_NPC->client->ps.velocity);
					VectorClear(SHR_NPC->client->ps.moveDir);
				}
				else
				{
#ifdef SP_GAME
					NPC->s.loopSound = G_SoundIndex("sound/weapons/scepter/loop.wav");
#endif
					tavion_scepter_damage();
				}
				if (SHR_NPC->enemy)
				{
					NPC_FaceEnemy(qtrue);
				}
				else
				{
					NPC_UpdateAngles(qtrue, qtrue);
				}
				return qtrue;
			}

			if (SHR_NPC->client->ps.torsoAnim == BOTH_SCEPTER_STOP)
			{
				//coming out of the scepter laser attack
				if (SHR_NPC->enemy)
				{
					NPC_FaceEnemy(qtrue);
				}
				else
				{
					NPC_UpdateAngles(qtrue, qtrue);
				}
				return qtrue;
			}
			if (SHR_NPC->client->ps.torsoAnim == BOTH_TAVION_SCEPTERGROUND)
			{
				//specter slamming
				if (SHR_NPC->client->ps.SHR_torsoAnimTimer <= 1200
					&& !SHR_NPC->count)
				{
					Tavion_ScepterSlam();
					SHR_NPC->count = 1;
				}
				NPC_UpdateAngles(qtrue, qtrue);
				return qtrue;
			}

			if (jedi_cultist_destroyer(SHR_NPC))
			{
				if (!SHR_NPC->takedamage)
				{
					//ready to explode
					if (SHR_NPC->useDebounceTime <= level.time)
					{
						//this should damage everyone - FIXME: except other destroyers?
						SHR_NPC->client->playerTeam = SHR_TEAM_FREE; //FIXME: will this destroy wampas, tusken & rancors?
#ifndef SP_GAME
						NPCS.NPC->splashDamage = 200; // rough match to SP
						NPCS.NPC->splashRadius = 512; // see above
#endif
						WP_Explode(SHR_NPC);
						return qtrue;
					}
					if (SHR_NPC->enemy)
					{
						NPC_FaceEnemy(qfalse);
					}
					return qtrue;
				}
			}

#ifdef SP_GAME
			if (NPC->client->NPC_class == CLASS_REBORN
				|| NPC->client->NPC_class == CLASS_BOC
				|| NPC->client->NPC_class == CLASS_GALEN)
			{
#else
			if (NPCS.NPC->client->NPC_class == CLASS_REBORN)
			{
#endif
				//reborn!
				if (SHR_NPCInfo->aiFlags & NPCAI_HEAL_ROSH)
				{
					//NPC heals Rosh
					if (!SHR_NPC->client->leader)
					{
						//find Rosh
						SHR_NPC->client->leader = G_Find(NULL, FOFS(NPC_type), "rosh_dark");
					}
					if (SHR_NPC->client->leader)
					{
#ifdef SP_GAME
						gentity_t* rosh = NPC->client->leader;

						if (!rosh->client)
						{
							// Rosh exists but has no client – nothing to do here
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
#endif
						//have our heal target
						qboolean helping_rosh = qfalse;

						SHR_NPC->flags |= FL_LOCK_PLAYER_WEAPONS;
#ifdef SP_GAME
						rosh->flags |= FL_UNDYING;
						rosh->client->ps.forcePowersKnown |= FORCE_POWERS_ROSH_FROM_TWINS;

						if (rosh->client->ps.legsAnim == BOTH_FORCEHEAL_START)
						{
							if (TIMER_Done(NPC, "healRoshDebounce"))
							{
#else
						NPCS.NPC->client->leader->flags |= FL_UNDYING;

						if (NPCS.NPC->client->leader->client)
						{
							NPCS.NPC->client->leader->client->ps.fd.forcePowersKnown |= FORCE_POWERS_ROSH_FROM_TWINS;
						}
						if (NPCS.NPC->client->leader->client
							&& NPCS.NPC->client->leader->client->ps.legsAnim == BOTH_FORCEHEAL_START
							&& TIMER_Done(NPCS.NPC, "healRoshDebounce"))
						{
#endif
							//our heal target is needing a heal
							if (kothos_heal_rosh())
							{
								helping_rosh = qtrue;
							}
							else
							{
								// can't get to him!
								npc_bs_jedi_follow_leader();
								NPC_UpdateAngles(qtrue, qtrue);
								return qtrue;
							}
						}

#ifdef SP_GAME
							}

					if (helping_rosh)
					{
						WP_ForcePowerStop(NPC, FP_LIGHTNING_STRIKE);
#else
						if (helping_rosh)
						{
#endif
							//if we're healing Rosh, quit using force powers and face him.
							WP_ForcePowerStop(SHR_NPC, FP_LIGHTNING);
							WP_ForcePowerStop(SHR_NPC, FP_DRAIN);
							WP_ForcePowerStop(SHR_NPC, FP_GRIP);
#ifdef SP_GAME
							WP_ForcePowerStop(NPC, FP_GRASP);
#endif
							NPC_FaceEntity(SHR_NPC->client->leader, qtrue);
							return qtrue;
						}
						if (SHR_NPC->enemy && DistanceSquared(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) < twins_danger_dist())
						{
							//enemies to attack and close enough to our heal target.
							if (SHR_NPC->enemy && kothos_retreat())
							{
								//not blocked in movement
								NPC_FaceEnemy(qtrue);
								if (TIMER_Done(SHR_NPC, "attackDelay"))
								{
									//attack!
									if (SHR_NPC->painDebounceTime > level.time
										|| SHR_NPC->health < 100 && Q_irand(-20, (SHR_SPSKILL + 1) * 10) > 0
										|| !Q_irand(0, 80 - SHR_SPSKILL * 20))
									{
#ifdef SP_GAME
										NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
#endif
										switch (Q_irand(0, 7 + SHR_SPSKILL)) //on easy: no lightning
										{
										case 0:
										case 1:
										case 2:
										case 3:
#ifdef SP_GAME
											if (g_SerenityJediEngineMode->integer)
											{
												if (NPC->client->NPC_class == CLASS_GALEN
													&& (NPC->s.weapon == WP_MELEE || NPC->s.weapon == WP_NONE || NPC->s.weapon == WP_SABER && !NPC->client->ps.SaberActive())
													&& NPC->client->ps.groundEntityNum == ENTITYNUM_NONE)
												{
													ForceRepulse(NPC, qfalse, qfalse);
												}
												else
												{
													ForceThrow_MD(NPC, qfalse, qfalse);
												}
											}
											else
											{
												ForceThrow_JKA(NPC, qfalse, qfalse);
											}
#else
											//Push the bastard.
											ForceThrow(NPCS.NPC, qfalse);
#endif
											SHR_NPC->client->ps.weaponTime = Q_irand(1000, 3000) + (2 - SHR_SPSKILL) * 1000;
											if (SHR_NPC->painDebounceTime <= level.time
												&& SHR_NPC->health >= 100)
											{
												//have an attack delay if this attack isn't the result
												//of injury
												TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
											}
											break;
										case 4:
										case 5:
#ifdef SP_GAME
											ForceDrain2(NPC);
#endif
											SHR_NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - SHR_SPSKILL) * 2000;
											TIMER_Set(SHR_NPC, "draining", SHR_NPC->client->ps.weaponTime);
											if (SHR_NPC->painDebounceTime <= level.time && SHR_NPC->health >= 100)
											{
												//have an attack delay if this attack isn't the result
												//of injury
												TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
											}
											break;
										case 6:
										case 7:
											//try to grip them
											if (SHR_NPC->enemy && SHR_InFOVSpot(SHR_NPC->enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin, SHR_NPC->client->ps.viewangles, 20, 30))
											{
												SHR_NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - SHR_SPSKILL) *
													2000;
												TIMER_Set(SHR_NPC, "gripping", 3000);
												if (SHR_NPC->painDebounceTime <= level.time && SHR_NPC->health >= 100)
												{
													//have an attack delay if this attack isn't the result
													//of injury
													TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
												}
											}
											break;
										case 8:
										case 9:
										default:
											//fly their ass.
											ForceLightning(SHR_NPC);
											if (SHR_NPC->client->ps.SHR_forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
											{
												SHR_NPC->client->ps.weaponTime = Q_irand(3000, 6000) + (2 - SHR_SPSKILL) *
													2000;
												TIMER_Set(SHR_NPC, "holdLightning", SHR_NPC->client->ps.weaponTime);
											}
											if (SHR_NPC->painDebounceTime <= level.time
												&& SHR_NPC->health >= 100)
											{
												TIMER_Set(SHR_NPC, "attackDelay", SHR_NPC->client->ps.weaponTime);
											}
											break;
										}
									}
								}
								else
								{
									SHR_NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
								}
								Jedi_TimersApply();
								return qtrue;
							}
							SHR_NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
						}
						else if (!SHR_GClearLOSEnt(SHR_NPC, SHR_NPC->client->leader)
							|| DistanceSquared(SHR_NPC->SHR_currentOrigin, SHR_NPC->client->leader->SHR_currentOrigin) > 512 * 512)
						{
							//can't see Rosh or too far away, catch up with him
							if (!TIMER_Done(SHR_NPC, "attackDelay"))
							{
								SHR_NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
							}
							npc_bs_jedi_follow_leader();
							NPC_UpdateAngles(qtrue, qtrue);
							return qtrue;
						}
						else
						{
							//no enemies and close to our heal target
							if (!TIMER_Done(SHR_NPC, "attackDelay"))
							{
								SHR_NPC->flags &= ~FL_LOCK_PLAYER_WEAPONS;
							}
#ifdef SP_GAME
							STEER::Activate(NPC);
							STEER::Stop(NPC);
							STEER::DeActivate(NPC, &ucmd);
#endif
							NPC_FaceEnemy(qtrue);
							return qtrue;
						}
					}
					NPC_UpdateAngles(qtrue, qtrue);
						}
				else if (SHR_NPCInfo->aiFlags & NPCAI_ROSH)
				{
					//I'm rosh!
					if (SHR_NPC->flags & FL_UNDYING)
					{
						//Vil and/or Dasariah still around to heal me
#ifdef SP_GAME
						if (NPC->health == 1 //need healing
							|| NPC->client->ps.powerups[PW_INVINCIBLE] > level.time) //being healed
						{
#else
						if (NPCS.NPC->health == 1 //need healing
							|| NPCS.NPC->flags & FL_GODMODE
							|| NPCS.NPC->client->ps.powerups[PW_INVINCIBLE] > level.time) //being healed
						{
#endif
							//FIXME: custom anims
							if (rosh_twin_present())
							{
								//twins are still alive
								if (!SHR_NPC->client->ps.weaponTime)
								{
									//not attacking
									if (SHR_NPC->client->ps.legsAnim != BOTH_FORCEHEAL_START
										&& SHR_NPC->client->ps.legsAnim != BOTH_FORCEHEAL_STOP)
									{
										//get down and wait for Vil or Dasariah to help us
										//FIXME: sound?
										SHR_NPC->client->ps.SHR_legsAnimTimer = SHR_NPC->client->ps.SHR_torsoAnimTimer = 0;
										NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_FORCEHEAL_START,
											SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										SHR_NPC->client->ps.SHR_torsoAnimTimer = SHR_NPC->client->ps.SHR_legsAnimTimer = -1;
										//hold the animation
										SHR_SabersOff(&SHR_NPC->client->ps); //turn saber off.
										SHR_NPCInfo->ignorePain = qtrue;
									}
								}
								SHR_NPC->client->ps.saberBlocked = BLOCKED_NONE;
								SHR_NPC->client->ps.saberMove = SHR_NPC->client->SHR_saberMoveNext = LS_NONE;
								SHR_NPC->painDebounceTime = level.time + 500;
								SHR_NPC->client->ps.pm_time = 500;
								SHR_NPC->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
								VectorClear(SHR_NPC->client->ps.velocity);
								VectorClear(SHR_NPC->client->ps.moveDir);
								return qtrue;
							}
						}
						}
					}
				}

			if (PM_SuperBreakWinAnim(SHR_NPC->client->ps.torsoAnim))
			{
				//striking down our saberlock victim.
				NPC_FaceEnemy(qtrue);
				if (SHR_NPC->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//on the ground, don't move
					VectorClear(SHR_NPC->client->ps.velocity);
				}
				VectorClear(SHR_NPC->client->ps.moveDir);
				SHR_ucmd.rightmove = SHR_ucmd.forwardmove = SHR_ucmd.upmove = 0;
				return qtrue;
			}

			return qfalse;
					}

#ifdef SP_GAME
		// g_npcEvasionFix (2026-11-22, AI audit item 3): the non-saber branch of NPC_CheckEvasion below made gunners flee
		// (NPC_StartFlee: up to 4 combat point searches, a "take cover" shout and a new 0.5-2.5 s attackDelay) on EVERY frame the
		// enemy looked their way, fired roughly their way, or any missile was within 256 units (their own bolts too). So a
		// trooper you aimed at hardly ever fired back, and the searches cost CPU. With the fix: being looked at is no reason to
		// run; a shot aimed at them (30 degrees, 1 in 4) or an incoming missile (not their own or a teammate's, flying towards
		// them) gives a short dodge to cover, at most once every 2-4 s; checks run 4 times a second. 0 = the old behaviour.
		static qboolean NPC_EvasionFixOn(void)
		{
			static cvar_t* g_npcEvasionFix = nullptr;

			if (!g_npcEvasionFix)
			{
				g_npcEvasionFix = gi.cvar("g_npcEvasionFix", "1", CVAR_ARCHIVE);
			}
			return g_npcEvasionFix && g_npcEvasionFix->integer ? qtrue : qfalse;
		}
#endif

		// ============================================================================
		// NPC_CheckEvasion
		//
		// Evaluates whether the NPC should evade based on enemy weapon, direction,
		// missile threats, and animation state. Modernized to eliminate large stack
		// allocations (fixing MSVC C6262), add safety checks, explicit qboolean usage,
		// and debug prints instead of asserts.
		// ============================================================================
		// g_npcEvasionFix (2026-11-22, AI audit item 3): the non-saber branch of NPC_CheckEvasion below made gunners flee
		// (NPC_StartFlee: up to 4 combat point searches, a "take cover" shout and a new 0.5-2.5 s attackDelay) on EVERY frame the
		// enemy looked their way, fired roughly their way, or any missile was within 256 units (their own bolts too). So a
		// trooper you aimed at hardly ever fired back, and the searches cost CPU. With the fix: being looked at is no reason to
		// run; a shot aimed at them (30 degrees, 1 in 4) or an incoming missile (not their own or a teammate's, flying towards
		// them) gives a short dodge to cover, at most once every 2-4 s; checks run 4 times a second. 0 = the old behaviour.
		static void NPC_GunnerEvasion(void)
		{
			qboolean threat = qfalse;
			vec3_t shot_dir = { 0 }, ang = { 0 };

			if (!TIMER_Done(SHR_NPC, "evadeCheck") || !TIMER_Done(SHR_NPC, "flee"))
			{
				return;
			}
			TIMER_Set(SHR_NPC, "evadeCheck", 250);

			VectorSubtract(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, shot_dir);
			vectoangles(shot_dir, ang);

			if (SHR_NPC->enemy->client->ps.weaponstate == WEAPON_FIRING
				&& In_field_of_vision(SHR_NPC->enemy->client->ps.viewangles, 30, ang) == qtrue
				&& !Q_irand(0, 3))
			{
				threat = qtrue;
			}

			if (!threat)
			{
#ifdef SP_GAME
				static gentity_t* entity_list[MAX_GENTITIES];
#else
				static int entity_list[MAX_GENTITIES];
#endif
				vec3_t mins = { 0 }, maxs = { 0 };

				for (int e = 0; e < 3; e++)
				{
					mins[e] = SHR_NPC->SHR_currentOrigin[e] - 256.0f;
					maxs[e] = SHR_NPC->SHR_currentOrigin[e] + 256.0f;
				}
#ifdef SP_GAME
				const int num_ents = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#else
				const int num_ents = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#endif

				for (int i = 0; i < num_ents && !threat; i++)
				{
#ifdef SP_GAME
					const gentity_t* missile = entity_list[i];
					vec3_t to_me = { 0 };

					if (!missile || !missile->inuse || missile->s.eType != ET_MISSILE || missile->s.pos.trType == TR_STATIONARY)
					{
						continue;
					}
					if (missile->owner == NPC
						|| missile->owner && missile->owner->client && missile->owner->client->playerTeam == NPC->client->playerTeam)
					{
#else
					const gentity_t* missile = &g_entities[entity_list[i]];
					const gentity_t* owner = NULL;
					vec3_t to_me = { 0 };

					if (!missile->inuse || missile->s.eType != ET_MISSILE || missile->s.pos.trType == TR_STATIONARY)
					{
						continue;
					}
					owner = missile->r.ownerNum >= 0 && missile->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[missile->r.ownerNum] : NULL;
					if (owner == NPCS.NPC
						|| owner && owner->client && owner->client->playerTeam == NPCS.NPC->client->playerTeam)
					{
#endif
						continue; // our own or a teammate's shot
					}
					VectorSubtract(SHR_NPC->SHR_currentOrigin, missile->SHR_currentOrigin, to_me);
					if (DotProduct(missile->s.pos.trDelta, to_me) <= 0.0f)
					{
						continue; // flying away from us
					}
					threat = qtrue;
					}
				}

			if (threat)
			{
				NPC_StartFlee(SHR_NPC->enemy, SHR_NPC->enemy->SHR_currentOrigin, AEL_DANGER, 500, 1000);
				TIMER_Set(SHR_NPC, "evadeCheck", Q_irand(2000, 4000));
			}
			}

		void NPC_CheckEvasion(void)
		{
			vec3_t enemy_dir = { 0 }, enemy_movedir = { 0 }, enemy_dest = { 0 };
			float enemy_dist = 0.0f;
			float enemy_movespeed = 0.0f;

			// Camera mode disables AI evasion
			if (in_camera == qtrue)
			{
				return;
			}

			// Validate enemy pointer
			if (SHR_NPC->enemy == NULL ||
				SHR_NPC->enemy->inuse == qfalse ||
				(SHR_NPC->enemy->NPC != NULL && SHR_NPC->enemy->health <= 0))
			{
				return;
			}

			// Only certain classes are allowed to evade
			switch (SHR_NPC->client->NPC_class)
			{
			case CLASS_BARTENDER:
			case CLASS_BESPIN_COP:
			case CLASS_CLAW:
			case CLASS_COMMANDO:
			case CLASS_GALAK:
			case CLASS_GRAN:
			case CLASS_IMPERIAL:
			case CLASS_IMPWORKER:
			case CLASS_JAN:
			case CLASS_LANDO:
			case CLASS_MONMOTHA:
			case CLASS_PRISONER:
			case CLASS_PROTOCOL:
			case CLASS_REBEL:
			case CLASS_REELO:
			case CLASS_RODIAN:
			case CLASS_TRANDOSHAN:
			case CLASS_WEEQUAY:
			case CLASS_BOBAFETT:
			case CLASS_MANDALORIAN:
			case CLASS_SABOTEUR:
			case CLASS_STORMTROOPER:
			case CLASS_CLONETROOPER:
			case CLASS_STORMCOMMANDO:
			case CLASS_SWAMPTROOPER:
			case CLASS_NOGHRI:
			case CLASS_UGNAUGHT:
			case CLASS_WOOKIE:
				break;

			default:
				return;
			}

			// Predict enemy position 300ms ahead
			jedi_set_enemy_info(enemy_dest, enemy_dir, &enemy_dist, enemy_movedir, &enemy_movespeed, 300);

			// Saber enemy ? use saber evasion
			if (SHR_NPC->enemy->s.weapon == WP_SABER)
			{
				Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
				return;
			}

			// Non-saber enemy
#ifdef SP_GAME
			if (NPC->enemy->client != NULL && NPC_EvasionFixOn())
			{
#else
			if (NPCS.NPC->enemy->client != NULL && g_npcEvasionFix.integer)
			{
#endif
				NPC_GunnerEvasion();
				return;
			}
			if (SHR_NPC->enemy->client != NULL)
			{
				vec3_t shot_dir = { 0 };
				vec3_t ang = { 0 };

				VectorSubtract(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin, shot_dir);
				vectoangles(shot_dir, ang);

				// Enemy firing directly at us
				if (SHR_NPC->enemy->client->ps.weaponstate == WEAPON_FIRING &&
					In_field_of_vision(SHR_NPC->enemy->client->ps.viewangles, 90, ang) == qtrue)
				{
					if (SHR_NPC->enemy->s.weapon == WP_SABER)
					{
						Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
					}
					else
					{
						NPC_StartFlee(SHR_NPC->enemy, SHR_NPC->enemy->SHR_currentOrigin, AEL_DANGER, 1000, 3000);
					}
					return;
				}

				// Enemy looking toward us
				if (In_field_of_vision(SHR_NPC->enemy->client->ps.viewangles, 60, ang) == qtrue)
				{
					if (SHR_NPC->enemy->s.weapon == WP_SABER)
					{
						Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
					}
					else
					{
						NPC_StartFlee(SHR_NPC->enemy, SHR_NPC->enemy->SHR_currentOrigin, AEL_DANGER, 1000, 3000);
					}
					return;
				}

				// --- Missile scan ---
#ifdef SP_GAME
				static gentity_t* entity_list[MAX_GENTITIES];
				vec3_t mins{};
				vec3_t maxs{};
#else
				static int entity_list[MAX_GENTITIES];
				vec3_t mins = { 0 };
				vec3_t maxs = { 0 };
#endif

				for (int e = 0; e < 3; e++)
				{
					mins[e] = SHR_NPC->SHR_currentOrigin[e] - 256.0f;
					maxs[e] = SHR_NPC->SHR_currentOrigin[e] + 256.0f;
				}

#ifdef SP_GAME
				const int num_ents = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

				for (int i = 0; i < num_ents; i++)
				{
					const gentity_t* missile = entity_list[i];
#else
				const int num_ents = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

				for (int i = 0; i < num_ents; i++)
				{
					const gentity_t* missile = &g_entities[entity_list[i]];
#endif

					if (missile == NULL)
					{
						continue;
					}
					if (missile->inuse == qfalse)
					{
						continue;
					}

					if (missile->s.eType == ET_MISSILE)
					{
						// Missile incoming ? evade
						if (SHR_NPC->enemy->s.weapon == WP_SABER)
						{
							Jedi_EvasionSaber(enemy_movedir, enemy_dist, enemy_dir);
						}
						else
						{
							NPC_StartFlee(SHR_NPC->enemy, SHR_NPC->enemy->SHR_currentOrigin, AEL_DANGER, 1000, 3000);
						}
						return;
					}
				}
				}
			}

		// Warzone port (2026-11-02), Jedi fall save (UQ1's idea, own code): a Jedi NPC that walks or leaps off
		// a ledge with no floor below uses the force to leap back to the last ground it stood on, or onto its
		// enemy. Only NPCs whose NPC file gives them force jump; jetpack classes keep their own method.
		// g_jediFallSave: 0 = off, 1 = not while pushed / thrown / knocked down (pit kills stay), 2 = always.
		// One save per Jedi every 10 s.
		static vec3_t s_jediLastGround[MAX_GENTITIES];
		static int s_jediLastGroundTime[MAX_GENTITIES];

		static int Jedi_FallSaveMode(void)
		{
#ifdef SP_GAME
			static cvar_t* g_jediFallSave = nullptr;
			if (!g_jediFallSave)
			{
#else
			static vmCvar_t g_jediFallSave;
			static qboolean registered = qfalse;
			if (!registered)
			{
#endif
				SHR_CVAR_REGISTER(g_jediFallSave, "g_jediFallSave", "1", CVAR_ARCHIVE);
#ifdef SP_GAME
			}
			return g_jediFallSave ? g_jediFallSave->integer : 0;
#else
				registered = qtrue;
			}
			else
			{
				trap->Cvar_Update(&g_jediFallSave);
			}
			return g_jediFallSave.integer;
#endif
		}

		static void Jedi_FallSaveTrackGround(void)
		{
			const int n = SHR_NPC->s.number;
			const int groundNum = SHR_NPC->client->ps.groundEntityNum;
			if (groundNum == ENTITYNUM_NONE || SHR_NPC->waterlevel >= 2 || (SHR_NPC->client->ps.pm_flags & PMF_TIME_KNOCKBACK))
			{
				return;
			}
			const gentity_t* ground = &g_entities[groundNum];
			if (groundNum != ENTITYNUM_WORLD && (ground->client || ground->s.eType == ET_MOVER))
			{
				//not on another character or a lift: that ground moves away
				return;
			}
			VectorCopy(SHR_NPC->SHR_currentOrigin, s_jediLastGround[n]);
			s_jediLastGroundTime[n] = level.time;
		}

		static qboolean Jedi_FallSaveDeadlyFall(void)
		{
			//no floor within 512 below, or the floor is lava / slime / sky / a trigger_hurt
			trace_t trace = { qfalse };
			vec3_t down = { 0 };
			VectorCopy(SHR_NPC->SHR_currentOrigin, down);
			down[2] -= 512.0f;
			SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, down, SHR_NPC->s.number,
				SHR_NPC->clipmask | CONTENTS_LAVA | CONTENTS_SLIME);
			if (trace.startsolid || trace.allsolid)
			{
				return qfalse;
			}
			if (trace.fraction >= 1.0f || (trace.contents & (CONTENTS_LAVA | CONTENTS_SLIME)) || (trace.surfaceFlags & SURF_SKY))
			{
				return qtrue;
			}
			vec3_t floor = { 0 };
			VectorCopy(trace.endpos, floor);
			SHR_Trace(&trace, SHR_NPC->SHR_currentOrigin, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, floor, SHR_NPC->s.number, CONTENTS_TRIGGER);
			if (trace.fraction < 1.0f && trace.entityNum >= 0 && trace.entityNum < ENTITYNUM_WORLD
				&& g_entities[trace.entityNum].classname && !Q_stricmp(g_entities[trace.entityNum].classname, "trigger_hurt"))
			{
				return qtrue;
			}
			return qfalse;
		}

		static qboolean Jedi_CheckFallSave(void)
		{
			gclient_t* client = SHR_NPC->client;
			Jedi_FallSaveTrackGround();

			if (client->ps.groundEntityNum != ENTITYNUM_NONE || client->ps.velocity[2] > -200.0f || SHR_NPC->health <= 0)
			{
				//only while really falling
				return qfalse;
			}
			const int mode = Jedi_FallSaveMode();
#ifdef SP_GAME
			if (mode <= 0
				|| !(client->ps.forcePowersKnown & (1 << FP_LEVITATION))
				|| client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1
				|| client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_ROCKETTROOPER
				|| in_camera || NPCInfo->behaviorState == BS_CINEMATIC || (NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
				|| NPC->waterlevel >= 2 || (client->ps.eFlags & EF_FORCE_GRIPPED)
				|| !TIMER_Done(NPC, "jediFallSave") || !TIMER_Done(NPC, "forceJumpChasing"))
			{
#else
			if (mode <= 0
				|| !(client->ps.fd.forcePowersKnown & (1 << FP_LEVITATION))
				|| client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_1
				|| client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_MANDALORIAN || client->NPC_class == CLASS_ROCKETTROOPER
				|| in_camera || NPCS.NPCInfo->behaviorState == BS_CINEMATIC || (NPCS.NPCInfo->scriptFlags & SCF_NO_ACROBATICS)
				|| NPCS.NPC->waterlevel >= 2 || client->ps.fd.forceGripBeingGripped > level.time
				|| !TIMER_Done(NPCS.NPC, "jediFallSave") || !TIMER_Done(NPCS.NPC, "forceJumpChasing"))
			{
#endif
				return qfalse;
			}
			if (mode == 1 && (PM_InKnockDown(&client->ps) || (client->ps.pm_flags & PMF_TIME_KNOCKBACK)))
			{
				//pushed or thrown off: no save, pit kills stay
				return qfalse;
			}
			if (!Jedi_FallSaveDeadlyFall())
			{
				return qfalse;
			}

			vec3_t dest = { 0 };
			int goal = ENTITYNUM_NONE;
			const int n = SHR_NPC->s.number;
			const gentity_t* enemy = SHR_NPC->enemy;
			if (enemy && enemy->client && enemy->health > 0 && enemy->client->ps.groundEntityNum != ENTITYNUM_NONE
				&& enemy->SHR_currentOrigin[2] > SHR_NPC->SHR_currentOrigin[2] - 64.0f
				&& DistanceSquared(enemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin) < 1024.0f * 1024.0f)
			{
				//leap at the enemy
				VectorCopy(enemy->SHR_currentOrigin, dest);
				goal = enemy->s.number;
			}
			else if (s_jediLastGroundTime[n] > 0 && s_jediLastGroundTime[n] <= level.time && level.time - s_jediLastGroundTime[n] < 5000
				&& DistanceSquared(s_jediLastGround[n], SHR_NPC->SHR_currentOrigin) < 1024.0f * 1024.0f)
			{
				//back to where we stood, a little away from the edge if there is floor there
				VectorCopy(s_jediLastGround[n], dest);
				vec3_t back = { 0 };
				VectorSet(back, -client->ps.velocity[0], -client->ps.velocity[1], 0.0f);
				if (VectorNormalize(back) > 0.0f)
				{
					vec3_t inside = { 0 }, below = { 0 };
					trace_t trace = { qfalse };
					VectorMA(dest, 48.0f, back, inside);
					VectorCopy(inside, below);
					below[2] -= 64.0f;
					SHR_Trace(&trace, inside, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, below, SHR_NPC->s.number, SHR_NPC->clipmask);
					if (!trace.startsolid && !trace.allsolid && trace.fraction < 1.0f && trace.plane.normal[2] > 0.7f)
					{
						VectorCopy(inside, dest);
					}
				}
			}
			else
			{
				return qfalse;
			}

			Jedi_Jump(dest, goal);
			if (client->ps.pm_flags & PMF_TIME_KNOCKBACK)
			{
				client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
				client->ps.pm_time = 0;
			}
			NPC_SetAnim(SHR_NPC, SETANIM_BOTH, BOTH_FORCEJUMP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			client->ps.SHR_forceJumpZStart = SHR_NPC->SHR_currentOrigin[2];
			client->ps.pm_flags |= PMF_JUMPING;
			client->ps.SHR_forcePowersActive |= 1 << FP_LEVITATION;
			G_SoundOnEnt(SHR_NPC, CHAN_BODY, "sound/weapons/force/jump.mp3");
			TIMER_Set(SHR_NPC, "jediFallSave", 10000);
			TIMER_Set(SHR_NPC, "jumpChaseDebounce", Q_irand(2000, 3000));

			vec3_t dir = { 0 };
			VectorSubtract(dest, SHR_NPC->SHR_currentOrigin, dir);
			SHR_NPCInfo->desiredYaw = vectoyaw(dir);
			SHR_ucmd.forwardmove = 0;
			SHR_ucmd.rightmove = 0;
			SHR_ucmd.upmove = 0;
			VectorClear(client->ps.moveDir);
			NPC_UpdateAngles(qtrue, qtrue);
			return qtrue;
			}

		void NPC_BSJedi_Default(void)
		{
			if (Jedi_CheckFallSave())
			{
				//falling to our death: force leap to safety (Warzone port)
				return;
			}

			if (jedi_in_special_move())
			{
				return;
			}

			jedi_check_cloak();

#ifdef SP_GAME
			if (g_SerenityJediEngineMode->integer)
			{
#endif

				// SP (SJE modes): saber NPCs always have at least level 3 saber defense
				if (SHR_NPC->s.weapon == WP_SABER && SHR_NPC->client->ps.SHR_forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_3)
				{
					//ramp up his blocking
					SHR_NPC->client->ps.SHR_forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_3;
				}

#ifdef SP_GAME
			}

#endif
			if (!SHR_NPC->enemy)
			{
				//don't have an enemy, look for one
				if (SHR_NPC->client->NPC_class == CLASS_BOBAFETT || SHR_NPC->client->NPC_class == CLASS_MANDALORIAN
					|| SHR_NPC->client->NPC_class == CLASS_JANGO || SHR_NPC->client->NPC_class == CLASS_JANGODUAL
					|| SHR_NPC->client->NPC_class == CLASS_REBORN && SHR_NPC->s.weapon != WP_SABER
					|| SHR_NPC->client->NPC_class == CLASS_CALONORD && SHR_NPC->s.weapon != WP_SABER
					|| SHR_NPC->client->NPC_class == CLASS_ROCKETTROOPER)
				{
					NPC_BSST_Patrol();
				}
				else
				{
					jedi_patrol();
				}
			}
			else //if ( NPC->enemy )
			{
				//have an enemy
				if (SHR_NPCInfo->tempBehavior == BS_HUNT_AND_KILL)
				{
					// a saber ally that follows the player (NPC_senses.c, 2026-12-21)
					if (NPC_FollowerGivesUp())
					{
						G_ClearEnemy(SHR_NPC);
					}
					if (!SHR_NPC->enemy || NPC_FollowerHoldsBack())
					{
						SHR_NPCInfo->tempBehavior = BS_DEFAULT; // back to NPC_BSFollowLeader
						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}
				}

				if (jedi_waiting_ambush(SHR_NPC))
				{
					//we were still waiting to drop down - must have had enemy set on me outside my AI
					jedi_ambush(SHR_NPC);
				}

				if (jedi_cultist_destroyer(SHR_NPC)
					&& !SHR_NPCInfo->charmedTime)
				{
					//destroyer
					//permanent effect
					SHR_NPCInfo->charmedTime = Q3_INFINITE;
					SHR_NPC->client->ps.SHR_forcePowersActive |= 1 << FP_RAGE;
					SHR_NPC->client->ps.SHR_forcePowerDuration[FP_RAGE] = Q3_INFINITE;
					SHR_NPC->s.loopSound = G_SoundIndex("sound/movers/objects/green_beam_lp2.wav");
#ifndef SP_GAME
				}

				if (NPCS.NPC->client->NPC_class == CLASS_BOBAFETT && !NPC_UseSPParms()) // (2026-12-25: SP has no such sniper)
				{
					if (NPCS.NPC->enemy->enemy != NPCS.NPC && NPCS.NPC->health == NPCS.NPC->client->pers.maxHealth &&
						DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) > 800 * 800)
					{
						NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
						Boba_ChangeWeapon(WP_DISRUPTOR);
						NPC_BSSniper_Default();
						return;
					}
#endif
				}

				if (SHR_NPC->enemy->s.weapon != WP_SABER)
				{//force users
#ifndef SP_GAME
			// Normal non-jedi enemy
					if (TIMER_Done(NPCS.NPC, "heal")
						&& !jedi_saber_busy(NPCS.NPC)
						&& NPCS.NPC->client->ps.fd.forcePowerLevel[FP_HEAL] > 0
						&& NPCS.NPC->health > 0
						&& NPCS.NPC->client->ps.weaponTime <= 0
						&& NPCS.NPC->client->ps.fd.forcePower >= 25
						&& NPCS.NPC->client->ps.fd.forcePowerDebounce[FP_HEAL] <= level.time
						&& WP_ForcePowerUsable(NPCS.NPC, FP_HEAL)
						&& NPCS.NPC->health <= NPCS.NPC->client->ps.stats[STAT_MAX_HEALTH] / 3
						&& Q_irand(0, 2) == 2)
					{
						// Try to heal...
						ForceHeal(NPCS.NPC);
						TIMER_Set(NPCS.NPC, "heal", Q_irand(5000, 10000));

						if (npc_is_jedi(NPCS.NPC))
						{
							// Do deflect taunt...
							G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_GLOAT1, EV_GLOAT3), 5000 + Q_irand(0, 15000));
						}
					}
					else
					{
#endif
						// Normal non-saber enemy
						if (!in_camera)
						{
							NPC_CheckEvasion();
						}

#ifdef SP_GAME
						Jedi_Attack();
					}
				else
				{
#else
						if (npc_is_jedi(NPCS.NPC))
						{
							// Do deflect taunt...
							G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 5000 + Q_irand(0, 15000));
						}
				}

					Jedi_Attack();
				}
				else
				{
					// Jedi/Sith.
					if (TIMER_Done(NPCS.NPC, "TalkTime"))
					{
						if (npc_is_dark_jedi(NPCS.NPC))
						{
							// Do taunt/anger...
							const int call_out = Q_irand(0, 3);

							switch (call_out)
							{
							case 3:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
								break;
							case 2:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
								break;
							case 1:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_ANGER1, EV_ANGER1), 5000 + Q_irand(0, 15000));
								break;
							default:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
								break;
							}
						}
						else if (npc_is_light_jedi(NPCS.NPC))
						{
							// Do taunt...
							const int call_out = Q_irand(0, 2);

							switch (call_out)
							{
							case 2:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
								break;
							case 1:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
								break;
							default:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
							}
						}
						else
						{
							// Do taunt/anger...
							const int call_out = Q_irand(0, 3);

							switch (call_out)
							{
							case 3:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_JCHASE1, EV_JCHASE3), 5000 + Q_irand(0, 15000));
								break;
							case 2:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_COMBAT1, EV_COMBAT3), 5000 + Q_irand(0, 15000));
								break;
							case 1:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_ANGER1, EV_ANGER1), 5000 + Q_irand(0, 15000));
								break;
							default:
								G_AddVoiceEvent(NPCS.NPC, Q_irand(EV_TAUNT1, EV_TAUNT3), 5000 + Q_irand(0, 15000));
								break;
							}
						}
						TIMER_Set(NPCS.NPC, "TalkTime", 5000);
					}
#endif
					Jedi_Attack();
				}

				Jedi_HoldSwingForBlockCycle(); // 2026-11-10: blocked, no swing before his block has finished

				npc_check_speak(SHR_NPC); // (SP)

				//if we have multiple-jedi combat, probably need to keep checking (at certain debounce intervals) for a better (closer, more active) enemy and switch if needbe...
				if ((!SHR_ucmd.buttons && !SHR_NPC->client->ps.SHR_forcePowersActive || SHR_NPC->enemy && SHR_NPC->enemy->health <= 0) && SHR_NPCInfo->
					enemyCheckDebounceTime < level.time)
				{
					//not doing anything (or walking toward a vanquished enemy - fixme: always taunt the player?), not using force powers and it's time to look again
					//FIXME: build a list of all local enemies (since we have to find best anyway) for other AI factors- like when to use group attacks, determine when to change tactics, when surrounded, when blocked by another in the enemy group, etc.  Should we build this group list or let the enemies maintain their own list and we just access it?
					gentity_t* sav_enemy = SHR_NPC->enemy; //FIXME: what about SHR_NPC->lastEnemy?
					SHR_NPC->enemy = NULL;
					gentity_t* new_enemy = NPC_CheckEnemy((qboolean)(SHR_NPCInfo->confusionTime < level.time), qfalse,
						qfalse);
					SHR_NPC->enemy = sav_enemy;
					if (new_enemy && new_enemy != sav_enemy)
					{
						//picked up a new enemy!
						SHR_NPC->lastEnemy = SHR_NPC->enemy;
						G_SetEnemy(SHR_NPC, new_enemy);
					}
					SHR_NPCInfo->enemyCheckDebounceTime = level.time + Q_irand(1000, 3000);
				}
			}
#ifdef SP_GAME
			if (NPC->client->ps.saber[0].type == SABER_SITH_SWORD
				&& NPC->weaponModel[0] != -1)
			{
#else
			if (NPCS.NPC->client->saber[0].type == SABER_SITH_SWORD
				&& NPCS.NPC->client->weaponGhoul2[0])
			{
#endif
				//have sith sword, think about healing.
				if (SHR_NPC->health < 100
					&& !Q_irand(0, 20))
				{
					tavion_sith_sword_recharge();
				}
			}
			}

#ifndef SP_GAME
		void Boba_FlyStart(gentity_t * self)
		{
			//switch to seeker AI for a while
			if (TIMER_Done(self, "jetRecharge")
				&& (!self->NPC || !Boba_Flying(self))) // (2026-12-25, as SP: one take-off per flight)
			{
				self->client->ps.gravity = 0;
				if (self->NPC)
				{
					self->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
				}
				self->client->ps.eFlags2 |= EF2_FLYING; //moveType = MT_FLYSWIM;
				self->client->jetPackTime = level.time + Q_irand(3000, 10000);
				//take-off sound
				G_SoundOnEnt(self, CHAN_ITEM, "sound/chars/boba/bf_blast-off.mp3");
				//jet loop sound
				self->s.loopSound = G_SoundIndex("sound/chars/boba/jethover.wav");
				if (self->NPC)
				{
					self->count = Q3_INFINITE; // SEEKER shot ammo count
					if (NPC_UseSPParms())
					{
						self->NPC->jetJump = qtrue; // he flies until he is near the ground again (NPC_JetJumpThink)
					}
				}
			}
		}

		void Boba_ForceFlyStart(gentity_t * self, const int jetTime)
		{
			//switch to seeker AI for a while
			self->client->ps.gravity = 0;
			if (self->NPC)
			{
				self->NPC->aiFlags |= NPCAI_CUSTOM_GRAVITY;
				self->NPC->scriptFlags &= ~SCF_CROUCHED;
				self->NPC->scriptFlags &= ~SCF_RUNNING;
				self->NPC->scriptFlags &= ~SCF_WALKING;
				self->NPC->scriptFlags &= ~SCF_FORCED_MARCH;
			}
			self->client->ps.eFlags2 |= EF2_FLYING;
			self->client->jetPackTime = level.time + jetTime;
			//take-off sound
			G_Sound(self, CHAN_ITEM, G_SoundIndex("sound/chars/boba/bf_blast-off.mp3"));
			if (self->NPC)
			{
				self->count = Q3_INFINITE; // SEEKER shot ammo count
				if (NPC_UseSPParms())
				{
					self->NPC->jetJump = qtrue;
				}
			}
		}

		void Boba_FlyThink(gentity_t * self)
		{
			if (self->NPC && self->NPC->jetJump)
			{
				return; // (2026-12-25) as SP: not out of the sky when the time is up, NPC_JetJumpThink ends it near the ground
			}
			if (Boba_Flying(self))
				if (self->client->jetPackTime < level.time)
				{
					Boba_FlyStop(self);
				}
		}

		void Boba_SetBolts(const gentity_t * self)
		{
			if (self && self->client)
			{
				self->client->renderInfo.handLBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*l_hand");
				self->client->renderInfo.handRBolt = trap->G2API_AddBolt(self->ghoul2, 0, "*r_hand");
			}
		}

		void Boba_JetpackDecideCombat(void)
		{
			const float gDist = G_GroundDistance(NPCS.NPC);

			if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
				&& NPCS.NPC->client->ps.fd.forceJumpZStart
				&& !PM_FlippingAnim(NPCS.NPC->client->ps.legsAnim)
				&& !Boba_Flying(NPCS.NPC))
			{
				//take off
				Boba_FlyStart(NPCS.NPC);
			}
			else if (gDist > 512 && !Boba_Flying(NPCS.NPC))
			{
				Boba_ForceFlyStart(NPCS.NPC, Q_irand(2000, 10000) * NPCS.NPCInfo->stats.move);
			}

			Boba_FlyThink(NPCS.NPC);
		}

		/*
		An NPC's flame thrower, as SP's (2026-12-25): 2 seconds of flame, then he picks a new tactic at once, and no second flame for a
		while. It costs no jetpack fuel: an NPC has none, and without any he stood there with empty hands, for 8 to 15 seconds each time
		somebody came near him.
		*/
#define BOBA_NPC_FLAMETIME 2000
#define BOBA_NPC_FLAMEPAUSE 10000

		static void Boba_StartFlameThrower(gentity_t * self)
		{
			const int flameTime = self->NPC ? BOBA_NPC_FLAMETIME : 4000; //Q_irand( 1000, 3000 );
			mdxaBone_t boltMatrix = { 0 };
			vec3_t org = { 0 }, dir = { 0 };

			self->client->ps.torsoTimer = self->NPC ? flameTime + 500 : flameTime; //+1000;
			if (self->NPC)
			{
				TIMER_Set(self, "nextAttackDelay", flameTime);
				TIMER_Set(self, "walking", 0);
				self->NPC->aiFlags |= NPCAI_FLAMETHROW;
				TIMER_Set(self, "nextFlameDelay", BOBA_NPC_FLAMEPAUSE);
				TIMER_Set(self, "Boba_TacticsSelect", flameTime);
			}
			TIMER_Set(self, "flameTime", flameTime);
			G_SoundOnEnt(self, CHAN_WEAPON, "sound/effects/combustfire.mp3");

			trap->G2API_GetBoltMatrix(NPCS.NPC->ghoul2, 0, NPCS.NPC->client->renderInfo.handLBolt, &boltMatrix,
				NPCS.NPC->r.currentAngles,
				NPCS.NPC->r.currentOrigin, level.time, NULL, NPCS.NPC->modelScale);

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);
			BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, dir);

			G_PlayEffectID(G_EffectIndex("flamethrower/flamethrower_mp"), org, dir);
		}

		// (Boba_Update: when the time is up)
		void Boba_StopFlameThrower(const gentity_t * self)
		{
			if (!self->NPC || !(self->NPC->aiFlags & NPCAI_FLAMETHROW))
			{
				return;
			}
			self->NPC->aiFlags &= ~NPCAI_FLAMETHROW;
			self->client->ps.torsoTimer = 0;
			TIMER_Set(self, "flameTime", 0);
			TIMER_Set(self, "nextAttackDelay", 0);
			TIMER_Set(self, "Boba_TacticsSelect", 0);
		}

		void Boba_DoFlameThrower(gentity_t * self)
		{
			if (self->NPC)
			{
				if (self->health < 5)
				{
					Boba_StopFlameThrower(self);
					return;
				}
				if (!(self->NPC->aiFlags & NPCAI_FLAMETHROW) && TIMER_Done(self, "nextAttackDelay"))
				{
					Boba_StartFlameThrower(self);
				}
				if (self->NPC->aiFlags & NPCAI_FLAMETHROW)
				{
					NPC_SetAnim(self, SETANIM_TORSO, BG_BobaFlameAnim(&self->s, self->localAnimIndex), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					Boba_FireFlameThrower(self);
				}
				return;
			}
			if (self->client->ps.jetpackFuel < 10)
			{
				return;
			}
			NPC_SetAnim(self, SETANIM_TORSO, BG_BobaFlameAnim(&self->s, self->localAnimIndex), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			if (TIMER_Done(self, "nextAttackDelay") && TIMER_Done(self, "flameTime"))
			{
				Boba_StartFlameThrower(self);
			}
			Boba_FireFlameThrower(self);
		}

		// (2026-12-22) SP's mandalorians with a gun of their own (its AI_Character.cpp): they keep to it, whatever the tactic.
		// WP_NONE: not one of them
		static int Boba_OwnGun(const gentity_t * self)
		{
			if (self->NPC->aiFlags2 & NPCAI2_DUAL_PISTOLS)
			{
				return self->client->NPC_class == CLASS_MANDALORIAN ? WP_CLONEPISTOL : WP_JANGO; // (2026-12-23: Jango's Westars, as SP)
			}
			if (self->client->NPC_class == CLASS_MANDALORIAN && self->NPC_type)
			{
				if (!Q_stricmp("pazvizsla", self->NPC_type) || !Q_stricmp("pazvizsla_nohelm", self->NPC_type))
				{
					return WP_REPEATER;
				}
				if (!Q_stricmp("armorer_jet", self->NPC_type))
				{
					return WP_CLONEPISTOL;
				}
				if (!Q_stricmpn("boba_fett_", self->NPC_type, 10))
				{
					return WP_BOBA;
				}
			}
			return WP_NONE;
		}

		// (2026-12-22) the gun for a tactic. In a mission SP's: here everybody took the E-11, and the rocket launcher against
		// whoever had a saber
		static int Boba_TacticGun(const gentity_t * self, const int tactic)
		{
			const qboolean sp = NPC_UseSPParms();
			const int own = sp ? Boba_OwnGun(self) : WP_NONE;

			switch (tactic)
			{
			case BTS_RIFLE:
				if (!sp)
				{
					return WP_BLASTER;
				}
				if (own != WP_NONE)
				{
					return own;
				}
				return self->client->NPC_class == CLASS_BOBAFETT ? WP_BOBA
					: self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL ? WP_JANGO : WP_BRYAR_PISTOL;
			case BTS_MISSILE:
				return own != WP_NONE ? own : WP_ROCKET_LAUNCHER;
			case BTS_SNIPER:
				return own != WP_NONE ? own
					: sp && self->client->NPC_class == CLASS_JANGODUAL ? WP_JANGO : WP_DISRUPTOR;
			default: // flame thrower, ambush
				return own != WP_NONE ? WP_MELEE : WP_NONE;
			}
		}

		// (2026-12-22) as SP (Boba_Fire): after a shot, how long until the next one and which fire he uses for the next seconds
		static void Boba_AfterShot(void)
		{
			const int gun = NPCS.NPC->s.weapon;

			if (Boba_OwnGun(NPCS.NPC) != WP_NONE)
			{
				return;
			}
			if (gun == WP_DISRUPTOR)
			{
				TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(1000, 4000));
				return;
			}
			if (gun != WP_BOBA && gun != WP_JANGO && gun != WP_BRYAR_PISTOL
				|| gun == WP_BOBA && DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin) <= 400 * 400)
			{
				return;
			}
			if (TIMER_Done(NPCS.NPC, "nextBlasterAltFireDecide"))
			{
				const int alt = Q_irand(0, NPCS.NPC->count * 2 + 3) > 2 ? SCF_ALT_FIRE : 0;

				if (gun == WP_BOBA)
				{
					TIMER_Set(NPCS.NPC, "nextBlasterAltFireDecide", alt ? Q_irand(6000, 8000) : Q_irand(2000, 3000));
				}
				else
				{
					TIMER_Set(NPCS.NPC, "nextBlasterAltFireDecide", alt ? Q_irand(3000, 8000) : Q_irand(2000, 5000));
				}
				if ((NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE) != alt)
				{
					NPCS.NPCInfo->scriptFlags ^= SCF_ALT_FIRE;
					NPC_ChangeWeapon(gun); // (the other fire's pauses)
				}
			}
			if (gun != WP_JANGO && NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE && !Q_irand(0, 3))
			{
				// now and then he lets a moment pass
				NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
				TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(1000, 3000));
			}
		}

		void Boba_TacticsSelect(void)
		{
			// Don't Change Tactics For A Little While
			//------------------------------------------
			TIMER_Set(NPCS.NPC, "Boba_TacticsSelect", Q_irand(8000, 15000));
			int nextState = NPCS.NPCInfo->localState;

			// Get Some Data That Will Help With The Selection Of The Next Tactic
			//--------------------------------------------------------------------
			const float enemyDistance = Distance(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);

			// Enemy Is Really Close
			//-----------------------
			if (NPCS.NPC->enemy->health <= 0) // (2026-12-25: was "!health > 0", SP: !enemy_alive)
			{
				nextState = BTS_RIFLE;
			}
			else if (enemyDistance < BOBA_FLAMETHROWRANGE)
			{
				// If It's Been Long Enough Since Our Last Flame Blast, Try To Torch The Enemy
				//-----------------------------------------------------------------------------
				if (TIMER_Done(NPCS.NPC, "nextFlameDelay"))
				{
					nextState = BTS_FLAMETHROW;
				}

				// Otherwise, He's Probably Too Close, So Try To Get Clear Of Him
				//----------------------------------------------------------------
				else
				{
					nextState = BTS_RIFLE;
				}
			}

			// Recently Saw The Enemy, Time For Some Good Ole Fighten!
			//---------------------------------------------------------
			else if (level.time - NPCS.NPCInfo->enemyLastSeenTime < (NPC_UseSPParms() ? 1000 : 10000)) // (SP: Boba_CanSeeEnemy)
			{
				// At First, Boba will prefer to use his blaster against the player, but
				//  the more times he is driven away (NPC->count), he will be less likely to
				//  choose the blaster, and more likely to go for the missile launcher
				nextState = !(enemyDistance > BOBA_ROCKETRANGEMIN && enemyDistance < BOBA_ROCKETRANGEMAX) ||
					Q_irand(0, NPCS.NPC->count) < 1
					? BTS_RIFLE
					: BTS_MISSILE;
			}

			// Hmmm...  Havn't Seen The Player In A While, We Might Want To Try Something Sneaky
			//-----------------------------------------------------------------------------------
			else
			{
				int SnipePointsNear = qfalse; // TODO

				if (Q_irand(0, NPCS.NPC->count) > 0)
				{
					const int SniperPoint = NPC_FindCombatPoint(NPCS.NPC->r.currentOrigin, 0, NPCS.NPC->r.currentOrigin,
						CP_SNIPE | CP_CLEAR | CP_HAS_ROUTE | CP_TRYFAR |
						CP_HORZ_DIST_COLL, 0, -1);
					if (SniperPoint != -1)
					{
						NPC_SetCombatPoint(SniperPoint);
						NPC_SetMoveGoal(NPCS.NPC, level.combatPoints[SniperPoint].origin, 8, qtrue, SniperPoint, NULL);
						TIMER_Set(NPCS.NPC, "PickNewSniperPoint", Q_irand(15000, 25000));
						SnipePointsNear = qtrue;
					}
				}

				if (SnipePointsNear && TIMER_Done(NPCS.NPC, "Boba_NoSniperTime"))
				{
					TIMER_Set(NPCS.NPC, "Boba_NoSniperTime", 120000); // Don't snipe again for a while
					TIMER_Set(NPCS.NPC, "Boba_TacticsSelect", Q_irand(35000, 45000)); // More patience here
					nextState = BTS_SNIPER;
				}
				else
				{
					nextState = !(enemyDistance > BOBA_ROCKETRANGEMIN && enemyDistance < BOBA_ROCKETRANGEMAX) ||
						Q_irand(0, NPCS.NPC->count) < 1
						? BTS_RIFLE
						: BTS_MISSILE;
				}
			}

			// The Next State Has Been Selected, Now Change Weapon If Necessary
			//------------------------------------------------------------------
			if (nextState != NPCS.NPCInfo->localState)
			{
				NPCS.NPCInfo->localState = nextState;
				Boba_ChangeWeapon(Boba_TacticGun(NPCS.NPC, nextState));
				if (nextState == BTS_FLAMETHROW)
				{
					Boba_DoFlameThrower(NPCS.NPC);
				}
			}
		}

		/*
		A mission: when he shoots, as SP's Boba_FireDecide (2026-12-25): whenever he saw his enemy within the last second. MP's own rules
		below also want a clear line and a clear hit at that moment, and light the flame thrower instead of shooting at everybody near him
		(in SP that is a tactic, Boba_TacticsSelect).
		*/
		static void Boba_FireDecideSP(void)
		{
			if (G_GroundDistance(NPCS.NPC) > 512 && !Boba_Flying(NPCS.NPC))
			{
				// SP: the jets save him from a deep fall (PM_RocketeersAvoidDangerousFalls)
				Boba_ForceFlyStart(NPCS.NPC, Q_irand(2000, 10000));
			}
			Boba_FlyThink(NPCS.NPC);

			if (NPCS.NPC->s.weapon == WP_NONE
				|| !TIMER_Done(NPCS.NPC, "nextAttackDelay")
				|| level.time - NPCS.NPCInfo->enemyLastSeenTime >= 1000)
			{
				return;
			}
			const float enemy_dist = Distance(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);

			if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER && enemy_dist <= 400.0f)
			{
				return;
			}
			if (!(NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
			{
				WeaponThink();
			}
			if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (NPCS.ucmd.buttons & BUTTON_ATTACK)
				{
					TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(1000, 2000));
					if (!Q_irand(0, 3))
					{
						//every now and then, shoot a homing rocket
						NPCS.ucmd.buttons &= ~BUTTON_ATTACK;
						NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
						NPCS.NPC->client->fireDelay = Q_irand(1000, 3000);
					}
				}
			}
			else if (NPCS.ucmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
			{
				Boba_AfterShot();
			}
		}

		void Boba_FireDecide(void)
		{
			if (NPC_UseSPParms())
			{
				if (NPCS.NPC->enemy)
				{
					Boba_FireDecideSP();
				}
				return;
			}
			qboolean enemyLOS = qfalse, enemyCS = qfalse, enemyInFOV = qfalse;
			qboolean shoot = qfalse, hitAlly = qfalse;
			vec3_t impactPos = { 0 }, enemyDir = { 0 }, shootDir = { 0 };

			if (NPCS.NPC->client->ps.groundEntityNum == ENTITYNUM_NONE
				&& NPCS.NPC->client->ps.fd.forceJumpZStart
				&& !PM_FlippingAnim(NPCS.NPC->client->ps.legsAnim)
				&& !Q_irand(0, 10))
			{
				//take off
				Boba_FlyStart(NPCS.NPC);
			}

			if (!NPCS.NPC->enemy)
			{
				return;
			}

			Boba_JetpackDecideCombat();

			if (NPCS.NPC->enemy->s.weapon == WP_SABER)
			{
				NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
				Boba_ChangeWeapon(WP_ROCKET_LAUNCHER);
			}
			else
			{
				if (NPCS.NPC->health < NPCS.NPC->client->pers.maxHealth * 0.5f)
				{
					NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
					Boba_ChangeWeapon(WP_BLASTER);
					NPCS.NPCInfo->burstMin = 3;
					NPCS.NPCInfo->burstMean = 12;
					NPCS.NPCInfo->burstMax = 20;
					NPCS.NPCInfo->burstSpacing = Q_irand(300, 750); //attack debounce
				}
				else
				{
					NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
					Boba_ChangeWeapon(WP_BLASTER);
				}
			}

			VectorClear(impactPos);
			const float enemyDist = DistanceSquared(NPCS.NPC->r.currentOrigin, NPCS.NPC->enemy->r.currentOrigin);

			VectorSubtract(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin, enemyDir);
			VectorNormalize(enemyDir);
			AngleVectors(NPCS.NPC->client->ps.viewangles, shootDir, NULL, NULL);
			const float dot = DotProduct(enemyDir, shootDir);
			if (dot > 0.5f || enemyDist * (1.0f - dot) < 10000)
			{
				//enemy is in front of me or they're very close and not behind me
				enemyInFOV = qtrue;
			}

			if (enemyDist < 128 * 128 && enemyInFOV && TIMER_Done(NPCS.NPC, "nextFlameDelay") || !TIMER_Done(NPCS.NPC, "flameTime"))
			{
				//flamethrower
				Boba_DoFlameThrower(NPCS.NPC);
				enemyCS = qfalse;
				shoot = qfalse;
				NPCS.NPCInfo->enemyLastSeenTime = level.time;
				NPCS.ucmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
			}
			else if (enemyDist < MIN_ROCKET_DIST_SQUARED) //128
			{
				//enemy within 128
				if ((NPCS.NPC->client->ps.weapon == WP_FLECHETTE || NPCS.NPC->client->ps.weapon == WP_REPEATER) &&
					NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
				{
					//shooting an explosive, but enemy too close, switch to primary fire
					NPCS.NPCInfo->scriptFlags &= ~SCF_ALT_FIRE;
					//FIXME: we can never go back to alt-fire this way since, after this, we don't know if we were initially supposed to use alt-fire or not...
				}
			}
			else if (enemyDist > 65536) //256 squared
			{
				if (NPCS.NPC->client->ps.weapon == WP_DISRUPTOR)
				{
					//sniping... should be assumed
					if (!(NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE))
					{
						//use primary fire
						NPCS.NPCInfo->scriptFlags |= SCF_ALT_FIRE;
						//reset fire-timing variables
						NPC_ChangeWeapon(WP_DISRUPTOR);
						NPC_UpdateAngles(qtrue, qtrue);
						return;
					}
				}
			}

			//can we see our target?
			if (TIMER_Done(NPCS.NPC, "nextAttackDelay") && TIMER_Done(NPCS.NPC, "flameTime"))
			{
				if (NPC_ClearLOS4(NPCS.NPC->enemy))
				{
					NPCS.NPCInfo->enemyLastSeenTime = level.time;
					enemyLOS = qtrue;

					if (NPCS.NPC->client->ps.weapon == WP_NONE)
					{
						enemyCS = qfalse; //not true, but should stop us from firing
					}
					else
					{
						//can we shoot our target?
						if ((NPCS.NPC->client->ps.weapon == WP_ROCKET_LAUNCHER || NPCS.NPC->client->ps.weapon == WP_FLECHETTE
							&& NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE) && enemyDist < MIN_ROCKET_DIST_SQUARED) //128*128
						{
							enemyCS = qfalse; //not true, but should stop us from firing
							hitAlly = qtrue; //us!
							//FIXME: if too close, run away!
						}
						else if (enemyInFOV)
						{
							//if enemy is FOV, go ahead and check for shooting
							const int hit = NPC_ShotEntity(NPCS.NPC->enemy, impactPos);
							const gentity_t* hit_ent = &g_entities[hit];

							if (hit == NPCS.NPC->enemy->s.number
								|| hit_ent && hit_ent->client && hit_ent->client->playerTeam == NPCS.NPC->client->enemyTeam
								|| hit_ent && hit_ent->takedamage && (hit_ent->r.svFlags & SVF_GLASS_BRUSH || hit_ent->health <
									40 || NPCS.NPC->s.weapon == WP_EMPLACED_GUN))
							{
								//can hit enemy or enemy ally or will hit glass or other minor breakable (or in emplaced gun), so shoot anyway
								enemyCS = qtrue;
								//NPC_AimAdjust( 2 );//adjust aim better longer we have clear shot at enemy
								VectorCopy(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPCInfo->enemyLastSeenLocation);
							}
							else
							{
								//Hmm, have to get around this bastard
								//NPC_AimAdjust( 1 );//adjust aim better longer we can see enemy
								if (hit_ent && hit_ent->client && hit_ent->client->playerTeam == NPCS.NPC->client->playerTeam)
								{
									//would hit an ally, don't fire!!!
									hitAlly = qtrue;
								}
								else
								{
									//Check and see where our shot *would* hit... if it's not close to the enemy (within 256?), then don't fire
								}
							}
						}
						else
						{
							enemyCS = qfalse; //not true, but should stop us from firing
						}
					}
				}
				else if (trap->InPVS(NPCS.NPC->enemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
				{
					NPCS.NPCInfo->enemyLastSeenTime = level.time;
				}

				if (NPCS.NPC->client->ps.weapon == WP_NONE)
				{
					shoot = qfalse;
				}
				else
				{
					if (enemyCS)
					{
						shoot = qtrue;
					}
				}

				if (!enemyCS)
				{
					//if have a clear shot, always try
					//See if we should continue to fire on their last position
					if (!hitAlly //we're not going to hit an ally
						&& enemyInFOV //enemy is in our FOV //FIXME: or we don't have a clear LOS?
						&& NPCS.NPCInfo->enemyLastSeenTime > 0) //we've seen the enemy
					{
						if (level.time - NPCS.NPCInfo->enemyLastSeenTime < 10000)
							//we have seem the enemy in the last 10 seconds
						{
							if (!Q_irand(0, 10))
							{
								//Fire on the last known position
								vec3_t muzzle = { 0 };
								qboolean tooClose = qfalse;
								qboolean tooFar = qfalse;

								CalcEntitySpot(NPCS.NPC, SPOT_HEAD, muzzle);
								if (VectorCompare(impactPos, vec3_origin))
								{
									//never checked ShotEntity this frame, so must do a trace...
									trace_t tr = { 0 };
									vec3_t forward = { 0 }, end = { 0 };
									AngleVectors(NPCS.NPC->client->ps.viewangles, forward, NULL, NULL);
									VectorMA(muzzle, 8192, forward, end);
									trap->Trace(&tr, muzzle, vec3_origin, vec3_origin, end, NPCS.NPC->s.number, MASK_SHOT,
										qfalse, 0, 0);
									VectorCopy(tr.endpos, impactPos);
								}

								//see if impact would be too close to me
								float distThreshold = 16384/*128*128*/; //default
								switch (NPCS.NPC->s.weapon)
								{
								case WP_ROCKET_LAUNCHER:
								case WP_FLECHETTE:
								case WP_THERMAL:
								case WP_TRIP_MINE:
								case WP_DET_PACK:
									distThreshold = 65536/*256*256*/;
									break;
								case WP_REPEATER:
									if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
									{
										distThreshold = 65536/*256*256*/;
									}
									break;
								default:
									break;
								}

								float dist = DistanceSquared(impactPos, muzzle);

								if (dist < distThreshold)
								{
									//impact would be too close to me
									tooClose = qtrue;
								}
								else if (level.time - NPCS.NPCInfo->enemyLastSeenTime > 5000 ||
									NPCS.NPCInfo->group && level.time - NPCS.NPCInfo->group->lastSeenEnemyTime > 5000)
								{
									//we've haven't seen them in the last 5 seconds
									//see if it's too far from where he is
									distThreshold = 65536/*256*256*/; //default
									switch (NPCS.NPC->s.weapon)
									{
									case WP_ROCKET_LAUNCHER:
									case WP_FLECHETTE:
									case WP_THERMAL:
									case WP_TRIP_MINE:
									case WP_DET_PACK:
										distThreshold = 262144/*512*512*/;
										break;
									case WP_REPEATER:
										if (NPCS.NPCInfo->scriptFlags & SCF_ALT_FIRE)
										{
											distThreshold = 262144/*512*512*/;
										}
										break;
									default:
										break;
									}
									dist = DistanceSquared(impactPos, NPCS.NPCInfo->enemyLastSeenLocation);
									if (dist > distThreshold)
									{
										//impact would be too far from enemy
										tooFar = qtrue;
									}
								}

								if (!tooClose && !tooFar)
								{
									vec3_t angles = { 0 };
									vec3_t dir = { 0 };
									//okay too shoot at last pos
									VectorSubtract(NPCS.NPCInfo->enemyLastSeenLocation, muzzle, dir);
									VectorNormalize(dir);
									vectoangles(dir, angles);

									NPCS.NPCInfo->desiredYaw = angles[YAW];
									NPCS.NPCInfo->desiredPitch = angles[PITCH];

									shoot = qtrue;
								}
							}
						}
					}
				}

				//FIXME: don't shoot right away!
				if (NPCS.NPC->client->fireDelay) // (2026-12-22) as SP; ps.weaponTime also runs after every normal rocket
				{
					if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER)
					{
						if (!enemyLOS || !enemyCS)
						{
							//cancel it
							NPCS.NPC->client->fireDelay = 0;
						}
						else
						{
							//delay our next attempt
							TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(1000, 2000));
						}
					}
				}
				else if (shoot)
				{
					//try to shoot if it's time
					if (TIMER_Done(NPCS.NPC, "nextAttackDelay"))
					{
						if (!(NPCS.NPCInfo->scriptFlags & SCF_FIRE_WEAPON)) // we've already fired, no need to do it again here
						{
							WeaponThink();
						}
						//NASTY
						if (NPCS.NPC->s.weapon == WP_ROCKET_LAUNCHER
							&& NPCS.ucmd.buttons & BUTTON_ATTACK)
						{
							TIMER_Set(NPCS.NPC, "nextAttackDelay", Q_irand(1000, 2000)); // (as SP, Boba_Fire)
							if (!Q_irand(0, 3))
							{
								//every now and then, shoot a homing rocket
								NPCS.ucmd.buttons &= ~BUTTON_ATTACK;
								NPCS.ucmd.buttons |= BUTTON_ALT_ATTACK;
								NPCS.NPC->client->fireDelay = Q_irand(1000, 3000);
							}
						}
					}
				}
			}
		}

		void Sphereshield_On(gentity_t * self)
		{//cloak this entity
			if (!self || !self->client)
				return;

			// cooldown check
			if (!TIMER_Done(self, "sphereshield_cd"))
			{
				// still cooling down, ignore request
				return;
			}

			if (!self->client->ps.powerups[PW_SPHERESHIELDED])
			{//cloak
				self->client->ps.powerups[PW_SPHERESHIELDED] = Q3_INFINITE;
				G_SoundOnEnt(self, CHAN_ITEM, "sound/barrier/barrier_on.mp3");
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_PROTECT_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}

		void Sphereshield_Off(gentity_t * self)
		{//decloak this entity
			if (!self || !self->client)
				return;

			if (self->client->ps.powerups[PW_SPHERESHIELDED])
			{//Uncloak
				self->client->ps.powerups[PW_SPHERESHIELDED] = 0;
				G_SoundOnEnt(self, CHAN_ITEM, "sound/barrier/barrier_off.mp3");
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				// start cooldown so it can't be immediately re-enabled
				TIMER_Set(self, "sphereshield_cd", Q_irand(10000, 15000));
			}
		}

		// The per-level tables (forceJumpHeight[], mindTrickTime[], forceGripDamage[], ...) only have entries for
		// FORCE_LEVEL_0..FORCE_LEVEL_3, but levels 4 and 5 exist (NPCS.NPC files allow up to 5, setForceMindTrick and
		// setforceall give level 4). Indexing a table with those read past its end into the next table (a level-4
		// mind trick got stasisTime[0]). Clamp the index; levels above 3 use the level-3 value, as the
		// switch statements elsewhere already do.
		static int FP_TableLevel(const int level)
		{
			return level < FORCE_LEVEL_0 ? FORCE_LEVEL_0 : level > FORCE_LEVEL_3 ? FORCE_LEVEL_3 : level;
		}

		static qboolean char_is_force_user_attacker(const gentity_t * self)
		{
			// SP NPC files' "forceUser" key (client->charForceUser) isn't read by MP yet
			(void)self;
			return qfalse;
		}
#endif