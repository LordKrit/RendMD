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

#include "game/common_headers.h"

// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file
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

#include "qcommon/q_shared.h"
#include "game/g_shared.h"
#include "game/bg_local.h"
#include "cgame/cg_local.h"
#include "game/anims.h"
#include "game/Q3_Interface.h"
#include "game/g_local.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "game/ghoul2_shared.h"
#include "game/surfaceflags.h"
#include "game/ai.h"
#include "game/teams.h"
#include "game/b_local.h"
#include "game/weapons.h"
#include <cstdlib>
#include <cmath>
#include <qcommon/q_string.h>
#include "game/g_functions.h"
#include "game/b_public.h"
#include "game/md_force.h"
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

// BG_PAnimate.c
// game and cgame, NOT ui

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											            ///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"
#include "game/anims.h"
#include "cgame/animtable.h"
#include "qcommon/md_animstyle_sets.h" // MD_IsFourArmSet
#include "game/md_fourarms.h"
#include "game/md_force.h"

#ifdef _CGAME
#include "cgame/cg_local.h"
#else
#include "game/g_local.h"
#endif
#include "game/bg_weapons.h"
#include <math.h>
#include <string.h>
#include <assert.h>
#include <qcommon/q_string.h>
#include <stdlib.h>
#include "game/g_public.h"
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_color.h>
#define SPECIAL_ATTACK_DISTANCE 128
#define	KILL_LUNGE_COOLDOWN_MS	60000// 1 minute
static int killLungeCooldownTime[MAX_CLIENTS] = { 0 };
static int killLungeBackCooldown[MAX_CLIENTS] = { 0 };
extern int PM_ReturnforQuad(const int quad);
extern int saber_moveTransitionAngle[Q_NUM_QUADS][Q_NUM_QUADS];
#endif
#include "game/md_fourarmspin.h"

// SS_BLASTER saber attack / transition anim speed (SS_FAST is 1.1): Jace 2026-10-30
#define SABERBLASTER_SABER_ANIM_SPEED	1.3f
// SS_BLASTER top-to-bottom attack: BOTH_PULL_IMPALE_STAB (PM_SetSaberMove) holds its stab pose a long time, so it plays
// faster for SS_BLASTER only (item 318, DH 2026-11-10). Raise to shorten it more, 1.0f = as before.
#define SABERBLASTER_IMPALE_STAB_SPEED	1.75f

#ifdef SP_GAME
extern cvar_t* g_synchSplitAnims;
extern cvar_t* g_noFootSlide;
extern cvar_t* g_gaitFootMatch;
extern cvar_t* g_gaitBlend;
extern cvar_t* g_gaitBlendRunning;

// (MD team) the blend between two walk / run cycles keeps the old cycle running (Ghoul2 held it on one frame: the legs
// mixed a frozen pose into the moving one) - BONE_ANIM_BLEND_RUNNING with the blend, g_gaitBlendRunning
static int PM_BlendRunningFlags(const int flags, const bool running)
{
	return running && flags & BONE_ANIM_BLEND ? flags | BONE_ANIM_BLEND_RUNNING : flags;
}
extern cvar_t* g_gaitBlendSide;
extern cvar_t* g_jetpackBlend;
extern cvar_t* g_jetpackBlendTurn;

// A side step into the side step to the other side (D <-> A): the hips turn round from one side to the other
static qboolean PM_SideStepReversal(const int old_anim, const int new_anim)
{
	return old_anim >= 0 && old_anim < MAX_ANIMATIONS && PM_StrafeAnim(old_anim) && PM_StrafeAnim(new_anim)
		&& !PM_StrafeLeftAnim(old_anim) != !PM_StrafeLeftAnim(new_anim) ? qtrue : qfalse;
}
extern cvar_t* g_saberAnimSpeed;
extern cvar_t* g_saberAutoAim;
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);
extern qboolean PM_JumpingAnim(int anim);
extern qboolean PM_AimedWeaponGaitAnim(int anim);
extern void PM_SetJumped(float height, qboolean force);
extern qboolean G_TryingJumpForwardAttack(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingLungeAttack(const gentity_t* self, const usercmd_t* cmd);
extern qboolean G_TryingPullAttack(const gentity_t* self, const usercmd_t* cmd, qboolean am_pulling);
extern qboolean PM_Can_Do_Kill_Move();
extern qboolean G_TryingSpecial(const usercmd_t* cmd);
int PM_AnimLength(const int index, const animNumber_t anim);
qboolean PM_CheckFlipOverAttackMove(qboolean check_enemy);
saberMoveName_t PM_SaberLungeAttackMove(qboolean fallback_to_normal_lunge);
qboolean PM_CheckLungeAttackMove();
// -----------------------------------------------------------------------------
// PA_Animationstyletable
// Player movement animation style resolver.
// Cleaned to match final animFlags_t and Animationstyles_t enum.
// -----------------------------------------------------------------------------
static animFlags_t PA_Animationstyletable(const pmove_t* pm)
{
	animFlags_t flags{};
	if (!pm || !pm->gent || !pm->gent->client)
	{
		Com_Printf("PA_Animationstyletable: pm or pm->gent->client is null\n");
		return flags;
	}

	const int style = pm->gent->client->animationstyle;

	// Helper macro: match either client style or cvar override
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

// Okay, here lies the much-dreaded Pat-created FSM movement chart...  Heretic II strikes again!
// Why am I inflicting this on you?  Well, it's better than hardcoded states.
// Ideally this will be replaced with an external file or more sophisticated move-picker
// once the game gets out of prototype stage.

// Silly, but I'm replacing these macros so they are shorter!
#define AFLAG_IDLE	(SETANIM_FLAG_NORMAL)
#define AFLAG_ACTIVE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)
#define AFLAG_FINISH (SETANIM_FLAG_HOLD)

//FIXME: add the alternate anims for each style?
saber_moveData_t saberMoveData[LS_MOVE_MAX] = {
	//							NB:randomized
	// name			anim(do all styles?)startQ	endQ	setanimflag		blend,	blocking	chain_idle		chain_attack	trailLen
	{ "None", BOTH_STAND1, Q_R, Q_R, AFLAG_IDLE, 350, BLK_NO, LS_NONE, LS_NONE, 0 }, // LS_NONE		= 0,

	// General movements with saber
	{ "Ready", BOTH_STAND2, Q_R, Q_R, AFLAG_IDLE, 350, BLK_WIDE, LS_READY, LS_S_R2L, 0 }, // LS_READY,
	{ "Draw", BOTH_STAND1TO2, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW,
	{ "Draw_YODA", BOTH_STAND1TO2_YODA, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_YODA,
	{ "Draw_VADER", BOTH_STAND1TO2_VADER, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_VADER,
	{ "Draw_GALEN", BOTH_STAND1TO2_GALEN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_GALEN,
	{ "Draw_MAUL", BOTH_STAND1TO2_MAUL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_MAUL,
	{ "Draw_DOOKU", BOTH_STAND1TO2_DOOKU, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_DOOKU,
	{ "Draw_PAL", BOTH_STAND1TO2_PAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_PAL,
	{ "Draw_GRIEV", BOTH_STAND1TO2_GRIEV, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_GRIEV,
	{ "Draw_CAL", BOTH_STAND1TO2_CAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_CAL,
	{ "Draw_REN", BOTH_STAND1TO2_REN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_REN,
	{ "Putaway", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY,
	{ "Putaway_VADER", BOTH_STAND2TO1_VADER, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_VADER,
	{ "Putaway_GALEN", BOTH_STAND2TO1_GALEN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_GALEN,
	{ "Putaway_MAUL", BOTH_STAND2TO1_MAUL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_MAUL,
	{ "Putaway_DOOKU", BOTH_STAND2TO1_DOOKU, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_DOOKU,
	{ "Putaway_PAL", BOTH_STAND2TO1_PAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_PAL,
	{ "Putaway_GRIEV", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_GRIEV,
	{ "Putaway_CAL", BOTH_STAND2TO1_CAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_CAL,
	{ "Putaway_REN", BOTH_STAND2TO1_REN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 },  // LS_PUTAWAY_REN,
	{ "Putaway_YODA", BOTH_STAND2TO1_YODA, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_YODA,

	// Attacks
	//UL2LR
	{ "TL2BR Att", BOTH_A1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TL2BR, LS_R_TL2BR, 200 }, // LS_A_TL2BR
	//SLASH LEFT
	{ "L2R Att", BOTH_A1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_L2R, LS_R_L2R, 200 }, // LS_A_L2R
	//LL2UR
	{ "BL2TR Att", BOTH_A1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_TIGHT, LS_R_BL2TR, LS_R_BL2TR, 200 }, // LS_A_BL2TR
	//LR2UL
	{ "BR2TL Att", BOTH_A1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_BR2TL, LS_R_BR2TL, 200 }, // LS_A_BR2TL
	//SLASH RIGHT
	{ "R2L Att", BOTH_A1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_R2L, LS_R_R2L, 200 }, // LS_A_R2L
	//UR2LL
	{ "TR2BL Att", BOTH_A1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TR2BL, LS_R_TR2BL, 200 }, // LS_A_TR2BL
	//SLASH DOWN
	{ "T2B Att", BOTH_A1_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_T2B, LS_R_T2B, 200 }, // LS_A_T2B
	//special attacks
	{ "Back Stab", BOTH_A2_STABBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACKSTAB
	{ "Back Att", BOTH_ATTACK_BACK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACK
	{ "CR Back Att", BOTH_CROUCHATTACKBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACK_CR
	{ "RollStab", BOTH_ROLL_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_ROLL_STAB
	{ "Lunge Att", BOTH_LUNGE2_B__T_, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_LUNGE
	{ "Jump Att", BOTH_FORCELEAP2_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_T__B_
	{ "Flip Stab", BOTH_JUMPFLIPSTABDOWN, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_FLIP_STAB
	{ "Flip Slash", BOTH_JUMPFLIPSLASHDOWN1, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R_T_, 200 },
	// LS_A_FLIP_SLASH
	{ "DualJump Atk", BOTH_JUMPATTACK6, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_JUMPATTACK_DUAL

	{ "DualJumpAtkL_A", BOTH_ARIAL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TL2BR, 200 },
	// LS_JUMPATTACK_ARIAL_LEFT
	{ "DualJumpAtkR_A", BOTH_ARIAL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TR2BL, 200 },
	// LS_JUMPATTACK_ARIAL_RIGHT

	{ "DualJumpAtkL_A", BOTH_CARTWHEEL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TL_BR, 200 },
	// LS_JUMPATTACK_CART_LEFT
	{ "DualJumpAtkR_A", BOTH_CARTWHEEL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TR_BL, 200 },
	// LS_JUMPATTACK_CART_RIGHT

	{ "DualJumpAtkLStaff", BOTH_BUTTERFLY_FL1, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_JUMPATTACK_STAFF_LEFT
	{ "DualJumpAtkRStaff", BOTH_BUTTERFLY_FR1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_JUMPATTACK_STAFF_RIGHT

	{ "ButterflyLeft", BOTH_BUTTERFLY_LEFT, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_BUTTERFLY_LEFT
	{ "ButterflyRight", BOTH_BUTTERFLY_RIGHT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_BUTTERFLY_RIGHT

	{ "BkFlip Atk", BOTH_JUMPATTACK7, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_BACKFLIP_ATK
	{ "DualSpinAtk", BOTH_SPINATTACK6, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_DUAL
	{ "StfSpinAtk", BOTH_SPINATTACK7, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SPINATTACK
	{ "LngLeapAtk", BOTH_FORCELONGLEAP_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_LEAP_ATTACK
	{ "SwoopAtkR", BOTH_VS_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_RIGHT
	{ "SwoopAtkL", BOTH_VS_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_LEFT
	{ "TauntaunAtkR", BOTH_VT_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_RIGHT
	{ "TauntaunAtkL", BOTH_VT_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_LEFT
	{ "StfKickFwd", BOTH_A7_KICK_F, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F
	{ "StfKickFwd2", BOTH_KICK_F_MD, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F_MD
	{ "StfKickBack", BOTH_A7_KICK_B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B
	{ "Sweepkick", BOTH_SWEEP_KICK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_SWEEP
	{ "StfKickRight", BOTH_A7_KICK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_R
	{ "StfsmackRight", BOTH_A7_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_R
	{ "StfKickLeft", BOTH_A7_KICK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_L
	{ "StfsmackLeft", BOTH_A7_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_L
	{ "StfKickSpin", BOTH_A7_KICK_S, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_S
	{ "StfKickBkFwd", BOTH_A7_KICK_BF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_BF
	{ "StfKickSplit", BOTH_A7_KICK_RL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_RL
	{ "StfKickFwdAir", BOTH_A7_KICK_F_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR
	{ "StfKickFwdAir2", BOTH_FLYING_KICK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_FLYING_KICK
	{ "StfKickBackAir", BOTH_A7_KICK_B_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_B_AIR
	{ "StfKickRightAir", BOTH_A7_KICK_R_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_R_AIR
	{ "StfKickLeftAir", BOTH_A7_KICK_L_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_L_AIR
	{ "StabDown", BOTH_STABDOWN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_STABDOWN
	{ "StabDownStf", BOTH_STABDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_STABDOWN_STAFF
	{ "StabDownDual", BOTH_STABDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_STABDOWN_DUAL

	{ "dualspinprot", BOTH_A6_SABERPROTECT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },// LS_DUAL_SPIN_PROTECT

	{ "StfSoulCal", BOTH_A7_SOULCAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_STAFF_SOULCAL

	{ "specialfast", BOTH_A1_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A1_SPECIAL
	{ "specialmed", BOTH_A2_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A2_SPECIAL
	{ "specialstr", BOTH_A3_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A3_SPECIAL

	//  NEW KATA ANIMS FOR ANIMATION SYSTEM
	///////////////////////////////////////
	{ "specialyoda", BOTH_A1_SPECIAL_YODA, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },          // LS_A1_SPECIAL_YODA
	{ "specialanakin", BOTH_A2_SPECIAL_ANI, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },      // LS_A2_SPECIAL_ANAKIN
	{ "dualspinprot", BOTH_A6_SABERPROTECT_GRIEV, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 }, // LS_DUAL_SPIN_PROTECT_GRIEVOUS
	{ "StabDownWindu", BOTH_STABDOWN_WINDU, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },          // LS_STABDOWN_WINDU
	///////////////////////////////////////////
   { "specialkotor", BOTH_SMASHDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },          // LS_SMASHDOWN_DUAL
   { "specialkotor", BOTH_SMASHDOWN_SINGLE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },        // LS_SMASHDOWN_SINGLE
   { "specialkotor", BOTH_SMASHDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },         // LS_SMASHDOWN_STAFF
   //////////////////////////////////////////

   { "upsidedwnatk", BOTH_FLIP_ATTACK7, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },// LS_UPSIDE_DOWN_ATTACK
   { "pullatkstab", BOTH_PULL_IMPALE_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_PULL_ATTACK_STAB
   { "grapplefire", BOTH_GRAPPLE_FIRE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_GRAPPLE_FIRE
   { "pullatkswing", BOTH_PULL_IMPALE_SWING, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_PULL_ATTACK_SWING
   { "AloraSpinAtk", BOTH_ALORA_SPIN_SLASH, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_SPINATTACK_ALORA
   { "Dual FB Atk", BOTH_A6_FB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_FB
   { "Dual LR Atk", BOTH_A6_LR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_LR
   { "StfHiltBash", BOTH_A7_HILT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_HILT_BASH
   { "StfslapRight", BOTH_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_R
   { "StfslapLeft", BOTH_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_L

   //starts
   { "TL2BR St", BOTH_S1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TL2BR, LS_A_TL2BR, 200 }, // LS_S_TL2BR
   { "L2R St", BOTH_S1_S1__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_L2R, LS_A_L2R, 200 }, // LS_S_L2R
   { "BL2TR St", BOTH_S1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BL2TR, LS_A_BL2TR, 200 }, // LS_S_BL2TR
   { "BR2TL St", BOTH_S1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BR2TL, LS_A_BR2TL, 200 }, // LS_S_BR2TL
   { "R2L St", BOTH_S1_S1__R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_R2L, LS_A_R2L, 200 }, // LS_S_R2L
   { "TR2BL St", BOTH_S1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TR2BL, LS_A_TR2BL, 200 }, // LS_S_TR2BL
   { "T2B St", BOTH_S1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_T2B, LS_A_T2B, 200 }, // LS_S_T2B

   //returns
   { "TL2BR Ret", BOTH_R1_BR_S1, Q_BR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TL2BR
   { "L2R Ret", BOTH_R1__R_S1, Q_R, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_L2R
   { "BL2TR Ret", BOTH_R1_TR_S1, Q_TR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BL2TR
   { "BR2TL Ret", BOTH_R1_TL_S1, Q_TL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BR2TL
   { "R2L Ret", BOTH_R1__L_S1, Q_L, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_R2L
   { "TR2BL Ret", BOTH_R1_BL_S1, Q_BL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TR2BL
   { "T2B Ret", BOTH_R1_B__S1, Q_B, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_T2B

   //Transitions
   { "BR2R Trans", BOTH_T1_BR__R, Q_BR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc bottom right to right
   { "BR2TR Trans", BOTH_T1_BR_TR, Q_BR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc bottom right to top right		(use: BOTH_T1_TR_BR)
   { "BR2T Trans", BOTH_T1_BR_T_, Q_BR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc bottom right to top			(use: BOTH_T1_T__BR)
   { "BR2TL Trans", BOTH_T1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast weak spin bottom right to top left
   { "BR2L Trans", BOTH_T1_BR__L, Q_BR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast weak spin bottom right to left
   { "BR2BL Trans", BOTH_T1_BR_BL, Q_BR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin bottom right to bottom left
   { "R2BR Trans", BOTH_T1__R_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc right to bottom right			(use: BOTH_T1_BR__R)
   { "R2TR Trans", BOTH_T1__R_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc right to top right
   { "R2T Trans", BOTH_T1__R_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast ar right to top				(use: BOTH_T1_T___R)
   { "R2TL Trans", BOTH_T1__R_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc right to top left
   { "R2L Trans", BOTH_T1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast weak spin right to left
   { "R2BL Trans", BOTH_T1__R_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin right to bottom left
   { "TR2BR Trans", BOTH_T1_TR_BR, Q_TR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc top right to bottom right
   { "TR2R Trans", BOTH_T1_TR__R, Q_TR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top right to right			(use: BOTH_T1__R_TR)
   { "TR2T Trans", BOTH_T1_TR_T_, Q_TR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc top right to top				(use: BOTH_T1_T__TR)
   { "TR2TL Trans", BOTH_T1_TR_TL, Q_TR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc top right to top left
   { "TR2L Trans", BOTH_T1_TR__L, Q_TR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc top right to left
   { "TR2BL Trans", BOTH_T1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin top right to bottom left
   { "T2BR Trans", BOTH_T1_T__BR, Q_T, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc top to bottom right
   { "T2R Trans", BOTH_T1_T___R, Q_T, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top to right
   { "T2TR Trans", BOTH_T1_T__TR, Q_T, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc top to top right
   { "T2TL Trans", BOTH_T1_T__TL, Q_T, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc top to top left
   { "T2L Trans", BOTH_T1_T___L, Q_T, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 }, //# Fast arc top to left
   { "T2BL Trans", BOTH_T1_T__BL, Q_T, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc top to bottom left
   { "TL2BR Trans", BOTH_T1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin top left to bottom right
   { "TL2R Trans", BOTH_T1_TL__R, Q_TL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top left to right			(use: BOTH_T1__R_TL)
   { "TL2TR Trans", BOTH_T1_TL_TR, Q_TL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc top left to top right			(use: BOTH_T1_TR_TL)
   { "TL2T Trans", BOTH_T1_TL_T_, Q_TL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc top left to top				(use: BOTH_T1_T__TL)
   { "TL2L Trans", BOTH_T1_TL__L, Q_TL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc top left to left				(use: BOTH_T1__L_TL)
   { "TL2BL Trans", BOTH_T1_TL_BL, Q_TL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc top left to bottom left
   { "L2BR Trans", BOTH_T1__L_BR, Q_L, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin left to bottom right
   { "L2R Trans", BOTH_T1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast weak spin left to right
   { "L2TR Trans", BOTH_T1__L_TR, Q_L, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc left to top right			(use: BOTH_T1_TR__L)
   { "L2T Trans", BOTH_T1__L_T_, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc left to top				(use: BOTH_T1_T___L)
   { "L2TL Trans", BOTH_T1__L_TL, Q_L, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc left to top left
   { "L2BL Trans", BOTH_T1__L_BL, Q_L, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc left to bottom left			(use: BOTH_T1_BL__L)
   { "BL2BR Trans", BOTH_T1_BL_BR, Q_BL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin bottom left to bottom right
   { "BL2R Trans", BOTH_T1_BL__R, Q_BL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast weak spin bottom left to right
   { "BL2TR Trans", BOTH_T1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast weak spin bottom left to top right
   { "BL2T Trans", BOTH_T1_BL_T_, Q_BL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc bottom left to top			(use: BOTH_T1_T__BL)
   { "BL2TL Trans", BOTH_T1_BL_TL, Q_BL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc bottom left to top left		(use: BOTH_T1_TL_BL)
   { "BL2L Trans", BOTH_T1_BL__L, Q_BL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc bottom left to left

   //Bounces
   { "Bounce BR", BOTH_B1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
   { "Bounce R", BOTH_B1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
   { "Bounce TR", BOTH_B1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
   { "Bounce T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
   { "Bounce TL", BOTH_B1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
   { "Bounce L", BOTH_B1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
   { "Bounce BL", BOTH_B1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },

   //Deflected attacks (like bounces, but slide off enemy saber, not straight back)
   { "Deflect BR", BOTH_D1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
   { "Deflect R", BOTH_D1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
   { "Deflect TR", BOTH_D1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
   { "Deflect T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
   { "Deflect TL", BOTH_D1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
   { "Deflect L", BOTH_D1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
   { "Deflect BL", BOTH_D1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },
   { "Deflect B", BOTH_D1_B____, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },

   //Reflected attacks
   { "Reflected BR", BOTH_V1_BR_S1, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BR
   { "Reflected R", BOTH_V1__R_S1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__R
   { "Reflected TR", BOTH_V1_TR_S1, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TR
   { "Reflected T", BOTH_V1_T__S1, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_T_
   { "Reflected TL", BOTH_V1_TL_S1, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TL
   { "Reflected L", BOTH_V1__L_S1, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__L
   { "Reflected BL", BOTH_V1_BL_S1, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BL
   { "Reflected B", BOTH_V1_B__S1, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_B_

   // Broken parries
   { "BParry Top", BOTH_H1_S1_T_, Q_T, Q_B, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UP,
   { "BParry UR", BOTH_H1_S1_TR, Q_TR, Q_BL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UR,
   { "BParry UL", BOTH_H1_S1_TL, Q_TL, Q_BR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UL,
   { "BParry LR", BOTH_H1_S1_BR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LR,
   { "BParry Bot", BOTH_H1_S1_B_, Q_B, Q_T, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL
   { "BParry LL", BOTH_H1_S1_BL, Q_BR, Q_TL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL

   // Knockaways
   { "Knock Top", BOTH_K1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_T__BR, 150 }, // LS_K1_T_,
   { "Knock UR", BOTH_K1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 }, // LS_K1_TR,
   { "Knock UR_MD", BOTH_K1_S1_TR_MD, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 },
   // LS_K1_TR_MD,
   { "Knock UR_PB", BOTH_K1_S1_TR_PB, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 },
   // LS_K1_TR_PB,
   { "Knock UL", BOTH_K1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 }, // LS_K1_TL,
   { "Knock UL_MD", BOTH_K1_S1_TL_MD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 },
   // LS_K1_TL_MD,
   { "Knock UL_PB", BOTH_K1_S1_TL_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 },
   // LS_K1_TL_PB,
   { "Knock LR", BOTH_K1_S1_BR, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_T1_BL_TL, 150 }, // LS_K1_BR,
   { "Knock LL", BOTH_K1_S1_BL, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_T1_BR_TR, 150 }, // LS_K1_BL

   // Parry
   { "Parry Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
   { "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
   { "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
   { "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
   { "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL
   { "parry B", BOTH_P1_S1_B_, Q_R, Q_B, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_R_T2B, 150 }, // LS_PARRY_B

   // Reflecting a missile
   { "Reflect Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
   { "Reflect UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
   { "Reflect UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
   { "Reflect LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
   { "Reflect LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL
   { "Reflect B", BOTH_P1_S1_B_, Q_R, Q_B, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_R_T2B, 150 }, // LS_PARRY_B

   { "JumpDashAtk", BOTH_FORCEJUMPDASH_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_JUMPDASH_ATTACK (the force jump dash's attack, as LS_LEAP_ATTACK)
};

saberMoveName_t transitionMove[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		LS_NONE, //Can't transition to same pos!
		LS_T1_BR__R, //40
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__R_BR, //46
		LS_NONE, //Can't transition to same pos!
		LS_T1__R_TR,
		LS_T1__R_T_,
		LS_T1__R_TL,
		LS_T1__R__L,
		LS_T1__R_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TR_BR, //52
		LS_T1_TR__R,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TR_T_,
		LS_T1_TR_TL,
		LS_T1_TR__L,
		LS_T1_TR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_T__BR, //58
		LS_T1_T___R,
		LS_T1_T__TR,
		LS_NONE, //Can't transition to same pos!
		LS_T1_T__TL,
		LS_T1_T___L,
		LS_T1_T__BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TL_BR, //64
		LS_T1_TL__R,
		LS_T1_TL_TR,
		LS_T1_TL_T_,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TL__L,
		LS_T1_TL_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__L_BR, //70
		LS_T1__L__R,
		LS_T1__L_TR,
		LS_T1__L_T_,
		LS_T1__L_TL,
		LS_NONE, //Can't transition to same pos!
		LS_T1__L_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //76
		LS_T1_BL__R,
		LS_T1_BL_TR,
		LS_T1_BL_T_,
		LS_T1_BL_TL,
		LS_T1_BL__L,
		LS_NONE, //Can't transition to same pos!
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //NOTE: there are no transitions from bottom, so re-use the bottom right transitions
		LS_T1_BR__R,
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	}
};

void PM_VelocityForSaberMove(const playerState_t* ps, vec3_t throw_dir)
{
	vec3_t v_forward = { 0.0f }, v_right = { 0.0f }, v_up = { 0.0f }, start_q = { 0.0f }, end_q = { 0.0f };

	AngleVectors(ps->viewangles, v_forward, v_right, v_up);

	switch (saberMoveData[ps->saberMove].startQuad)
	{
	case Q_BR:
		VectorScale(v_right, 1, start_q);
		VectorMA(start_q, -1, v_up, start_q);
		break;
	case Q_R:
		VectorScale(v_right, 2, start_q);
		break;
	case Q_TR:
		VectorScale(v_right, 1, start_q);
		VectorMA(start_q, 1, v_up, start_q);
		break;
	case Q_T:
		VectorScale(v_up, 2, start_q);
		break;
	case Q_TL:
		VectorScale(v_right, -1, start_q);
		VectorMA(start_q, 1, v_up, start_q);
		break;
	case Q_L:
		VectorScale(v_right, -2, start_q);
		break;
	case Q_BL:
		VectorScale(v_right, -1, start_q);
		VectorMA(start_q, -1, v_up, start_q);
		break;
	case Q_B:
		VectorScale(v_up, -2, start_q);
		break;
	default:;
	}
	switch (saberMoveData[ps->saberMove].endQuad)
	{
	case Q_BR:
		VectorScale(v_right, 1, end_q);
		VectorMA(end_q, -1, v_up, end_q);
		break;
	case Q_R:
		VectorScale(v_right, 2, end_q);
		break;
	case Q_TR:
		VectorScale(v_right, 1, end_q);
		VectorMA(end_q, 1, v_up, end_q);
		break;
	case Q_T:
		VectorScale(v_up, 2, end_q);
		break;
	case Q_TL:
		VectorScale(v_right, -1, end_q);
		VectorMA(end_q, 1, v_up, end_q);
		break;
	case Q_L:
		VectorScale(v_right, -2, end_q);
		break;
	case Q_BL:
		VectorScale(v_right, -1, end_q);
		VectorMA(end_q, -1, v_up, end_q);
		break;
	case Q_B:
		VectorScale(v_up, -2, end_q);
		break;
	default:;
	}
	VectorMA(end_q, 2, v_forward, end_q);
	VectorScale(throw_dir, 125, throw_dir); //FIXME: pass in the throw strength?
	VectorSubtract(end_q, start_q, throw_dir);
}

qboolean PM_VelocityForBlockedMove(const playerState_t* ps, vec3_t throw_dir)
{
	vec3_t v_forward = {}, v_right = {}, v_up = {};
	AngleVectors(ps->viewangles, v_forward, v_right, v_up);
	switch (ps->saberBlocked)
	{
	case BLOCKED_UPPER_RIGHT:
		VectorScale(v_right, 1, throw_dir);
		VectorMA(throw_dir, 1, v_up, throw_dir);
		break;
	case BLOCKED_UPPER_LEFT:
		VectorScale(v_right, -1, throw_dir);
		VectorMA(throw_dir, 1, v_up, throw_dir);
		break;
	case BLOCKED_LOWER_RIGHT:
		VectorScale(v_right, 1, throw_dir);
		VectorMA(throw_dir, -1, v_up, throw_dir);
		break;
	case BLOCKED_LOWER_LEFT:
		VectorScale(v_right, -1, throw_dir);
		VectorMA(throw_dir, -1, v_up, throw_dir);
		break;
	case BLOCKED_TOP:
		VectorScale(v_up, 2, throw_dir);
		break;
	case BLOCKED_BACK:
		VectorScale(v_up, 2, throw_dir);
		break;
	default:
		return qfalse;
	}
	VectorMA(throw_dir, 2, v_forward, throw_dir);
	VectorScale(throw_dir, 250, throw_dir);
	return qtrue;
}

// Character saber-move anims -> the base anim they replace (defined above PM_InAnimForSaberMove)
int PM_StyleSaberAnimToBase(int anim);
int PM_StyleSaberAnimToBase(int anim, int saberAnimLevel);

static int PM_AnimLevelForSaberAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in); // character overridden anims count as the base anim
#else
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
/*
==============================================================================
BEGIN: Animation utility functions (sequence checking)
==============================================================================
*/
//Called regardless of pm validity:

// FIXME - Most of these functions are totally stateless and stupid. Don't
// need multiple copies of this, but it's much easier (and less likely to
// break in the future) if I keep separate namespace versions now.

qboolean PM_SaberStanceAnim(const int anim)
{
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_STAND1: //not really a saberstance anim, actually... "saber off" stance
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERFAST_STANCE_JKA: // SP's JKA-table stances (SP lists them next to the plain ones; their style
	case BOTH_SABERSLOW_STANCE_JKA: // versions count as these through BG_UnstyleAnim)
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERTAVION_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_WeponRestAnim(const int anim)
{
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_STAND1IDLE1:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND3IDLE1:
	case BOTH_DUELPISTOL_STAND:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef _CGAME
// ---------------------------------------------------------------------------------------------------------------------
// Character saber-move anims (SP PM_StyleSaberAnimToBase): the anims PM_SetSaberMove swaps in for a character (see
// PM_ApplySaberAnimOverride in bg_saber.c) -> the base anim they replace, so the saber move checks, which work on the
// base anims, still recognise them. saberAnimLevel picks Dooku's base (his two attacks stand in for the desann or
// tavion swing, whichever style he is in).
// ---------------------------------------------------------------------------------------------------------------------
static int BG_StyleFamilyBase(int anim);
#endif

static int PM_AnimLevelForSaberAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	if (anim >= BOTH_A1_T__B_ && anim <= BOTH_D1_B____)
	{
		return FORCE_LEVEL_1;
	}
	if (anim >= BOTH_A2_T__B_ && anim <= BOTH_D2_B____)
	{
		return FORCE_LEVEL_2;
	}
	if (anim >= BOTH_A3_T__B_ && anim <= BOTH_D3_B____)
	{
		return FORCE_LEVEL_3;
	}
	if (anim >= BOTH_A4_T__B_ && anim <= BOTH_D4_B____)
	{
		//desann
		return FORCE_LEVEL_4;
	}
	if (anim >= BOTH_A5_T__B_ && anim <= BOTH_D5_B____)
	{
		//tavion (and Yoda's A5 anims, mapped to these above)
		return FORCE_LEVEL_5;
	}
	if (anim >= BOTH_A6_T__B_ && anim <= BOTH_D6_B____)
	{
		//dual
		return SS_DUAL;
	}
	if (anim >= BOTH_A7_T__B_ && anim <= BOTH_D7_B____)
	{
		//staff
		return SS_STAFF;
	}
	return FORCE_LEVEL_0;
}

#ifdef SP_GAME
int PM_PowerLevelForSaberAnim(const playerState_t * ps, const int saberNum)
{
	if (!ps)
	{
		return FORCE_LEVEL_0;
	}
#else
int PM_PowerLevelForSaberAnim(const playerState_t * ps)
{
#endif

	if (ps->torsoAnim == BOTH_A5_T__B__YODA)
	{
		//YODA: his top-down swing hits harder than Tavion's (checked before the anim is mapped to BOTH_A5_T__B_)
		return FORCE_LEVEL_5;
	}

	if (MD_FourArmSpinAnim(ps->torsoAnim))
	{
		// (2026-12-26) the loop has no end the timer could tell; drawing the arms back and down does no damage
		return ps->torsoAnim == BOTH_GRIEV4_SPIN ? FORCE_LEVEL_3 : FORCE_LEVEL_0;
	}

	int anim = PM_StyleSaberAnimToBase(ps->torsoAnim, ps->SHR_saberAnimLevel); // character overridden anims count as the base anim (style from ps: called outside Pmove too)
#ifdef SP_GAME
	// Avoid entity-table animation dereferences here: this function is hit during
	// transitional states where client animation data may be stale.
	int anim_time_elapsed = 0;
	if (anim >= 0 && anim < MAX_ANIMATIONS)
	{
		anim_time_elapsed = 9999 - ps->torsoAnimTimer;
	}
#else
	const int anim_timer = ps->torsoAnim;
	const int anim_time_elapsed = BG_AnimLength(0, ps->torsoAnim) - anim_timer;
#endif
	if (anim >= BOTH_A1_T__B_ && anim <= BOTH_D1_B____)
	{
#ifdef SP_GAME
		//FIXME: these two need their own style
		if (ps->saber[0].type == SABER_LANCE)
		{
			return FORCE_LEVEL_4;
		}
		if (ps->saber[0].type == SABER_TRIDENT)
		{
			return FORCE_LEVEL_3;
		}
#endif
		return FORCE_LEVEL_1;
	}
	if (anim >= BOTH_A2_T__B_ && anim <= BOTH_D2_B____)
	{
		return FORCE_LEVEL_2;
	}
	if (anim >= BOTH_A3_T__B_ && anim <= BOTH_D3_B____)
	{
		return FORCE_LEVEL_3;
	}
	if (anim >= BOTH_A4_T__B_ && anim <= BOTH_D4_B____)
	{
		//desann
		return FORCE_LEVEL_4;
	}
	if (anim >= BOTH_A5_T__B_ && anim <= BOTH_D5_B____)
	{
		//tavion
		return FORCE_LEVEL_2;
	}
	if (anim >= BOTH_A6_T__B_ && anim <= BOTH_D6_B____)
	{
		//dual
		return FORCE_LEVEL_2;
	}
	if (anim >= BOTH_A7_T__B_ && anim <= BOTH_D7_B____)
	{
		//staff
		return FORCE_LEVEL_2;
	}
	if (anim >= BOTH_P1_S1_T_ && anim <= BOTH_P1_S1_BR
		|| anim >= BOTH_P6_S6_T_ && anim <= BOTH_P6_S6_BR
		|| anim >= BOTH_P7_S7_T_ && anim <= BOTH_P7_S7_BR)
	{
		//parries
		switch (ps->SHR_saberAnimLevel)
		{
		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER
			return FORCE_LEVEL_3;
		case SS_TAVION:
		case SS_STAFF:
		case SS_DUAL:
		case SS_MEDIUM:
			return FORCE_LEVEL_2;
		case SS_FAST:
			return FORCE_LEVEL_1;
		default:
			return FORCE_LEVEL_0;
		}
	}
	if (anim >= BOTH_K1_S1_T_ && anim <= BOTH_K1_S1_BR
		|| anim >= BOTH_K6_S6_T_ && anim <= BOTH_K6_S6_BR
		|| anim >= BOTH_K7_S7_T_ && anim <= BOTH_K7_S7_BR)
	{
		//knockaways
		return FORCE_LEVEL_3;
	}
	if (anim >= BOTH_V1_BR_S1 && anim <= BOTH_V1_B__S1
		|| anim >= BOTH_V6_BR_S6 && anim <= BOTH_V6_B__S6
		|| anim >= BOTH_V7_BR_S7 && anim <= BOTH_V7_B__S7)
	{
		//knocked-away attacks
		return FORCE_LEVEL_1;
	}
	if (anim >= BOTH_H1_S1_T_ && anim <= BOTH_H1_S1_BR
		|| anim >= BOTH_H6_S6_T_ && anim <= BOTH_H6_S6_BR
		|| anim >= BOTH_H7_S7_T_ && anim <= BOTH_H7_S7_BR)
	{
		//broken parries
		return FORCE_LEVEL_0;
	}
	switch (anim)
	{
#ifndef SP_GAME
	case BOTH_A2_STABBACK1B:
#endif
	case BOTH_A2_STABBACK1:
	{
		if (ps->SHR_torsoAnimTimer < 450)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ATTACK_BACK:
		if (ps->SHR_torsoAnimTimer < 500)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_CROUCHATTACKBACK1:
		if (ps->SHR_torsoAnimTimer < 800)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
		//FIXME: break up?
		return FORCE_LEVEL_3;
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
		//FIXME: break up?
		return FORCE_LEVEL_3;
	case BOTH_K1_S1_T_: //# knockaway saber top
	case BOTH_K1_S1_TR: //# knockaway saber top right
#ifdef SP_GAME
	case BOTH_K1_S1_TR_MD: //# knockaway saber top right
	case BOTH_K1_S1_TR_MD_GALEN:
	case BOTH_K1_S1_TR_PB: //# knockaway saber top right
#endif
	case BOTH_K1_S1_TL: //# knockaway saber top left
#ifdef SP_GAME
	case BOTH_K1_S1_TL_MD: //# knockaway saber top left
	case BOTH_K1_S1_TL_MD_GALEN:
	case BOTH_K1_S1_TL_PB: //# knockaway saber top left
#endif
	case BOTH_K1_S1_BL: //# knockaway saber bottom left
	case BOTH_K1_S1_B_: //# knockaway saber bottom
	case BOTH_K1_S1_BR: //# knockaway saber bottom right
#ifndef SP_GAME
		//
	case BOTH_BLOCKATTACK_LEFT:
	case BOTH_BLOCKATTACK_RIGHT:
	case BOTH_K1_S1_TR_ALT:
	case BOTH_K1_S1_TL_ALT:
	case BOTH_K1_S1_TR_OLD:
	case BOTH_K1_S1_TL_OLD:
	case BOTH_K1_S1_TR_PB:
	case BOTH_K1_S1_TL_PB:
#endif
		return FORCE_LEVEL_3;
	case BOTH_LUNGE2_B__T_:
	{
		if (ps->SHR_torsoAnimTimer < 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 150)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
	case BOTH_FORCELEAP2_T__B_:
#endif
	{
		if (ps->SHR_torsoAnimTimer < 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < (MD_FourArmStyle(ps) ? MD_LEAP_HIT_START : 550)) // (2026-12-26: General Grievous' own)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
		return FORCE_LEVEL_3; //???
	case BOTH_JUMPFLIPSLASHDOWN1:
	{
		if (ps->SHR_torsoAnimTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 550)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_JUMPFLIPSTABDOWN:
	{
		if (ps->SHR_torsoAnimTimer <= 1200)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed <= 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
		if (ps->SHR_torsoAnimTimer >= 1450
			&& anim_time_elapsed >= 400
			|| ps->SHR_torsoAnimTimer >= 400
			&& anim_time_elapsed >= 1100)
		{
			//pretty much sideways
			return FORCE_LEVEL_3;
		}
		return FORCE_LEVEL_0;
	case BOTH_JUMPATTACK7:
	{
		if (ps->SHR_torsoAnimTimer <= 1200)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
#else
	case BOTH_SPINATTACKGRIEVOUS:
#endif
		if (anim_time_elapsed <= 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_SPINATTACK7:
	{
		if (ps->SHR_torsoAnimTimer <= 500)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 500)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_FORCELONGLEAP_ATTACK:
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
		if (anim_time_elapsed <= 200)
		{
			//1st four frames of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_STABDOWN:
#ifdef SP_GAME
	case BOTH_STABDOWN_WINDU:
#endif
	case BOTH_SMASHDOWN_SINGLE:
		if (ps->SHR_torsoAnimTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
#ifdef SP_GAME
	case BOTH_STABDOWN_STAFF:
#else
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_SMASHDOWN_STAFF:
#endif
		if (ps->SHR_torsoAnimTimer <= 850)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_DUAL:
#endif
		if (ps->SHR_torsoAnimTimer <= 900)
		{
			//end of anim
			return FORCE_LEVEL_3;
		}
		break;
	case BOTH_A6_SABERPROTECT:
#ifdef SP_GAME
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
#else
	case BOTH_GRIEVOUS_PROTECT:
	{
#endif
		if (ps->SHR_torsoAnimTimer < 650)
		{
			//end of anim
			return FORCE_LEVEL_0;
#ifndef SP_GAME
		}
		if (anim_time_elapsed < 250)
		{
			//start of anim
			return FORCE_LEVEL_0;
		}
#endif
	}
	return FORCE_LEVEL_3;
	case BOTH_A7_SOULCAL:
	{
		if (ps->SHR_torsoAnimTimer < 650)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 600)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
#ifdef SP_GAME
	case BOTH_A1_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A1_SPECIAL_YODA:
#else
	case BOTH_YODA_SPECIAL:
	case BOTH_A1_SPECIAL:
#endif
	{
		if (ps->SHR_torsoAnimTimer < 600)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A2_SPECIAL:
#ifdef SP_GAME
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_SMASHDOWN_DUAL:
#else
	case BOTH_GRIEVOUS_SPIN:
#endif
	{
		if (ps->SHR_torsoAnimTimer < 300)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A3_SPECIAL:
	case BOTH_A3_SPECIAL_JKA:
#ifndef SP_GAME
	{
		if (ps->SHR_torsoAnimTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A4_SPECIAL:
	{
		if (ps->torsoTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A5_SPECIAL:
#endif
	{
		if (ps->SHR_torsoAnimTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 200)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_FLIP_ATTACK7:
		return FORCE_LEVEL_3;
	case BOTH_PULL_IMPALE_STAB:
#ifdef SP_GAME
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		if (ps->SHR_torsoAnimTimer < 1000)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	case BOTH_PULL_IMPALE_SWING:
	{
		if (ps->SHR_torsoAnimTimer < 500) //750 )
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 650) //600 )
		{
#ifndef SP_GAME
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ALORA_SPIN_SLASH_MD2:
	{
		if (ps->torsoTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
#endif
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_ALORA_SPIN_SLASH:
	{
		if (ps->SHR_torsoAnimTimer < 900)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A6_FB:
	{
		if (ps->SHR_torsoAnimTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A6_LR:
	{
		if (ps->SHR_torsoAnimTimer < 250)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_3;
	case BOTH_A7_HILT:
	case BOTH_SLAP_R:
	case BOTH_SLAP_L:
		return FORCE_LEVEL_0;
		//===SABERLOCK SUPERBREAKS START===========================================================================
	case BOTH_LK_S_DL_T_SB_1_W:
		if (ps->SHR_torsoAnimTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_ST_S_SB_1_W:
		if (ps->SHR_torsoAnimTimer < 300)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	{
		if (ps->SHR_torsoAnimTimer < 700)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	{
		if (ps->SHR_torsoAnimTimer < 150)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 400)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_DL_DL_T_SB_1_W:
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
		if (anim_time_elapsed < 1000)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_ST_T_SB_1_W:
	{
		if (ps->SHR_torsoAnimTimer < 950)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 650)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_DL_S_S_SB_1_W:
#ifdef SP_GAME
		if (saberNum != 0)
		{
			//only right hand saber does damage in this suberbreak
			return FORCE_LEVEL_0;
		}
#else
		{
#endif
			if (ps->SHR_torsoAnimTimer < 900)
			{
				//end of anim
				return FORCE_LEVEL_0;
			}
			if (anim_time_elapsed < 450)
			{
				//beginning of anim
				return FORCE_LEVEL_0;
#ifndef SP_GAME
			}
#endif
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_DL_S_T_SB_1_W:
#ifdef SP_GAME
		if (saberNum != 0)
		{
			//only right hand saber does damage in this suberbreak
			return FORCE_LEVEL_0;
		}
#else
		{
#endif
			if (ps->SHR_torsoAnimTimer < 250)
			{
				//end of anim
				return FORCE_LEVEL_0;
			}
			if (anim_time_elapsed < 150)
			{
				//beginning of anim
				return FORCE_LEVEL_0;
#ifndef SP_GAME
			}
#endif
		}
		return FORCE_LEVEL_5;
	case BOTH_LK_ST_DL_S_SB_1_W:
		return FORCE_LEVEL_5;
	case BOTH_LK_ST_DL_T_SB_1_W:
		//special suberbreak - doesn't kill, just kicks them backwards
		return FORCE_LEVEL_0;
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	{
		if (ps->SHR_torsoAnimTimer < 800)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 350)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
	}
	return FORCE_LEVEL_5;
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
		return FORCE_LEVEL_5;
		//===SABERLOCK SUPERBREAKS START===========================================================================
	case BOTH_HANG_ATTACK:
		//FIME: break up
	{
		//FIME: break up
		if (ps->SHR_torsoAnimTimer < 1000)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		if (anim_time_elapsed < 250)
		{
			//beginning of anim
			return FORCE_LEVEL_0;
		}
		//sweet spot
		return FORCE_LEVEL_5;
	}
	case BOTH_ROLL_STAB:
	{
		if (anim_time_elapsed > 400)
		{
			//end of anim
			return FORCE_LEVEL_0;
		}
		return FORCE_LEVEL_3;
	}
	default:;
	}
	return FORCE_LEVEL_0;
}

// (2026-12-27, md_force.h) which part of Force Grasp this clip is
int MD_GraspAnim(const int anim)
{
	return anim < BOTH_FORCEGRASP_HOLD_0_CAL || anim >= BOTH_FORCEGRIP_HOLD_0_ANI ? 0
		: anim < BOTH_FORCEGRASP_RELEASE_0_CAL ? MD_GRASP_HOLD
		: anim < BOTH_FORCEGRASP_START_0_CAL ? MD_GRASP_RELEASE
		: MD_GRASP_START;
}

// (2026-12-27, md_force.h) the standard clip of the Force power this one is a figure's version of
int MD_ForceBaseAnim(const int anim)
{
	const int grasp = MD_GraspAnim(anim);

	if (grasp)
	{
		return grasp == MD_GRASP_RELEASE ? BOTH_FORCEGRIP_RELEASE : BOTH_FORCEGRIP_HOLD;
	}
	if (MD_ForceClipAnim(anim))
	{// (sorted by name in anims_variants.h: the powers one after the other)
		return anim < BOTH_FORCEGRIP_OLD_ANI ? BOTH_FORCEGRIP_HOLD
			: anim < BOTH_FORCEGRIP_RELEASE_0_ANI ? BOTH_FORCEGRIP_OLD
			: anim < BOTH_FORCELIGHTNING_0_CAL ? BOTH_FORCEGRIP_RELEASE
			: anim < BOTH_FORCELIGHTNING_HOLD_0_CAL ? BOTH_FORCELIGHTNING
			: anim < BOTH_FORCELIGHTNING_RELEASE_0_CAL ? BOTH_FORCELIGHTNING_HOLD
			: anim < BOTH_FORCELIGHTNING_START_0_CAL ? BOTH_FORCELIGHTNING_RELEASE
			: anim < BOTH_FORCEPULL_0_ANI ? BOTH_FORCELIGHTNING_START
			: anim < BOTH_FORCEPUSH_0_ANI ? BOTH_FORCEPULL
			: anim < BOTH_MINDTRICK_0_CAL ? BOTH_FORCEPUSH
			: BOTH_MINDTRICK1;
	}
	switch (anim)
	{
	case BOTH_FORCEPUSH_AHSOKA:
	case BOTH_FORCEPUSH_CAL:
	case BOTH_FORCEPUSH_DF2:
	case BOTH_FORCEPUSH_DOOKU:
	case BOTH_FORCEPUSH_GALEN:
	case BOTH_FORCEPUSH_GRIEV4:
	case BOTH_FORCEPUSH_MAUL:
	case BOTH_FORCEPUSH_OBI3:
	case BOTH_FORCEPUSH_PAL:
	case BOTH_FORCEPUSH_REN:
	case BOTH_FORCEPUSH_VADER:
	case BOTH_FORCEPUSH_YODA:
	case BOTH_FORCEPUSH_SCENE_OBI3:
		return BOTH_FORCEPUSH;
	case BOTH_FORCEPULL_AHSOKA:
	case BOTH_FORCEPULL_ANI:
	case BOTH_FORCEPULL_CAL:
	case BOTH_FORCEPULL_DF2:
	case BOTH_FORCEPULL_DOOKU:
	case BOTH_FORCEPULL_GALEN:
	case BOTH_FORCEPULL_GRIEV4:
	case BOTH_FORCEPULL_MAUL:
	case BOTH_FORCEPULL_OBI3:
	case BOTH_FORCEPULL_PAL:
	case BOTH_FORCEPULL_REN:
	case BOTH_FORCEPULL_VADER:
	case BOTH_FORCEPULL_YODA:
		return BOTH_FORCEPULL;
	case BOTH_FORCEGRIP_HOLD_AHSOKA:
	case BOTH_FORCEGRIP_HOLD_ANI:
	case BOTH_FORCEGRIP_HOLD_DOOKU:
	case BOTH_FORCEGRIP_HOLD_GALEN:
	case BOTH_FORCEGRIP_HOLD_GRIEV4:
	case BOTH_FORCEGRIP_HOLD_MAUL:
	case BOTH_FORCEGRIP_HOLD_PAL:
	case BOTH_FORCEGRIP_HOLD_REN:
	case BOTH_FORCEGRIP_HOLD_VADER:
	case BOTH_FORCEGRIP_HOLD_SCENE_ANI:
		return BOTH_FORCEGRIP_HOLD;
	case BOTH_FORCEGRIP_RELEASE_AHSOKA:
	case BOTH_FORCEGRIP_RELEASE_ANI:
	case BOTH_FORCEGRIP_RELEASE_DOOKU:
	case BOTH_FORCEGRIP_RELEASE_GALEN:
	case BOTH_FORCEGRIP_RELEASE_GRIEV4:
	case BOTH_FORCEGRIP_RELEASE_MAUL:
	case BOTH_FORCEGRIP_RELEASE_PAL:
	case BOTH_FORCEGRIP_RELEASE_REN:
	case BOTH_FORCEGRIP_RELEASE_VADER:
		return BOTH_FORCEGRIP_RELEASE;
	case BOTH_FORCELIGHTNING_AHSOKA:
	case BOTH_FORCELIGHTNING_DOOKU:
	case BOTH_FORCELIGHTNING_GALEN:
	case BOTH_FORCELIGHTNING_GRIEV4:
	case BOTH_FORCELIGHTNING_PAL:
		return BOTH_FORCELIGHTNING;
	case BOTH_MINDTRICK1_CAL:
	case BOTH_MINDTRICK1_GRIEV4:
	case BOTH_MINDTRICK1_OBI:
	case BOTH_MINDTRICK1_OBI3:
	case BOTH_MINDTRICK1_YODA:
		return BOTH_MINDTRICK1;
	case BOTH_MINDTRICK2_CAL:
	case BOTH_MINDTRICK2_DOOKU:
	case BOTH_MINDTRICK2_GRIEV4:
	case BOTH_MINDTRICK2_OBI:
	case BOTH_MINDTRICK2_OBI3:
	case BOTH_MINDTRICK2_PAL:
	case BOTH_MINDTRICK2_YODA:
		return BOTH_MINDTRICK2;
	case BOTH_FORCELIGHTNING_START_DOOKU:
	case BOTH_FORCELIGHTNING_START_GRIEV4:
	case BOTH_FORCELIGHTNING_START_PAL:
	case BOTH_FORCELIGHTNING_START_SCENE_DOOKU:
		return BOTH_FORCELIGHTNING_START;
	case BOTH_FORCELIGHTNING_HOLD_AHSOKA:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_GRIEV4:
	case BOTH_FORCELIGHTNING_HOLD_PAL:
		return BOTH_FORCELIGHTNING_HOLD;
	case BOTH_FORCELIGHTNING_RELEASE_AHSOKA:
	case BOTH_FORCELIGHTNING_RELEASE_DOOKU:
	case BOTH_FORCELIGHTNING_RELEASE_GALEN:
	case BOTH_FORCELIGHTNING_RELEASE_GRIEV4:
	case BOTH_FORCELIGHTNING_RELEASE_PAL:
		return BOTH_FORCELIGHTNING_RELEASE;
	case BOTH_FORCE_2HANDEDLIGHTNING_AHSOKA:
	case BOTH_FORCE_2HANDEDLIGHTNING_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_GRIEV4:
	case BOTH_FORCE_2HANDEDLIGHTNING_PAL:
		return BOTH_FORCE_2HANDEDLIGHTNING;
	case BOTH_FORCE_2HANDEDLIGHTNING_START_AHSOKA:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_GRIEV4:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_SCENE_PAL:
		return BOTH_FORCE_2HANDEDLIGHTNING_START;
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_AHSOKA:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GRIEV4:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_JKA:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_JKA_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_SCENE_PAL:
		return BOTH_FORCE_2HANDEDLIGHTNING_HOLD;
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_AHSOKA:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GRIEV4:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_SCENE_PAL:
		return BOTH_FORCE_2HANDEDLIGHTNING_RELEASE;
	default:
		return anim;
	}
}

#ifdef SP_GAME
// Character saber-move anims (swapped in by PM_ApplySaberAnimOverride) -> the base anim they replace,
// so the saber move checks, which work on the base anims, still recognise them.
// Pmove depth (bg_pmove.cpp): pm is only valid while Pmove is running. Outside it (NPC pain, ICARUS, game code)
// pm still points at the last pmove_t, which was a stack local and is now garbage, so it must not be read.
extern int pm_pmoveDepth;

int PM_StyleSaberAnimToBase(int anim, int saberAnimLevel);

int PM_StyleSaberAnimToBase(const int anim)
{
	// The saber style only matters for Dooku's anims (A4 or A5). Read it from pm only inside Pmove; otherwise
	// use desann (A4), as MP does. Callers that have the playerState pass its saberAnimLevel instead.
	const int saberAnimLevel = pm_pmoveDepth > 0 && pm && pm->ps ? pm->ps->saberAnimLevel : SS_DESANN;
	return PM_StyleSaberAnimToBase(anim, saberAnimLevel);
}
#else
#ifndef _CGAME
static int BG_StyleFamilyBase(int anim);
#endif
#endif

// (saberAnimLevel picks Dooku's base: his two attacks stand in for the desann or tavion swing, whichever style he is in)
int PM_StyleSaberAnimToBase(const int anim, const int saberAnimLevel)
{
	switch (anim)
	{
#ifndef SP_GAME
		// drawing and putting away two sabers or a staff (SP names a figure's own ones next to the standard ones)
	case BOTH_S1_S6_GALEN:
	case BOTH_S1_S6_GRIEV:
	case BOTH_S1_S6_MAUL:
	case BOTH_S1_S6_PAL: return BOTH_S1_S6;
	case BOTH_S6_S1_GALEN:
	case BOTH_S6_S1_MAUL:
	case BOTH_S6_S1_PAL: return BOTH_S6_S1;
	case BOTH_S7_S1_GALEN:
	case BOTH_S7_S1_MAUL: return BOTH_S7_S1;
#endif
		// (2026-12-27) the base clips under a name of their own, for the mission scripts
	case BOTH_A1_SPECIAL_JKA: return BOTH_A1_SPECIAL;
	case BOTH_A1_TL_BR_JKA: return BOTH_A1_TL_BR;
	case BOTH_A1_TR_BL_JKA: return BOTH_A1_TR_BL;
	case BOTH_A1_T__B__JKA: return BOTH_A1_T__B_;
	case BOTH_A1__R__L_JKA: return BOTH_A1__R__L;
	case BOTH_A2_BR_TL_JKA: return BOTH_A2_BR_TL;
	case BOTH_A2_TL_BR_JKA: return BOTH_A2_TL_BR;
	case BOTH_A2__L__R_JKA: return BOTH_A2__L__R;
	case BOTH_A2__R__L_JKA: return BOTH_A2__R__L;
	case BOTH_A3_SPECIAL_JKA: return BOTH_A3_SPECIAL;
	case BOTH_A3_T__B__JKA: return BOTH_A3_T__B_;
	case BOTH_A4_T__B__JKA: return BOTH_A4_T__B_;
	case BOTH_B1_TL____JKA: return BOTH_B1_TL___;
	case BOTH_B3_T_____JKA: return BOTH_B3_T____;
	case BOTH_FORCEJUMP1_JKA: return BOTH_FORCEJUMP1;
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_JKA: return BOTH_FORCE_2HANDEDLIGHTNING_HOLD;
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_JKA_GALEN: return BOTH_FORCE_2HANDEDLIGHTNING_HOLD;
	case BOTH_LEDGE_HOLD_JKA: return BOTH_LEDGE_HOLD;
	case BOTH_R1_B__S1_JKA: return BOTH_R1_B__S1;
	case BOTH_R1__L_S1_JKA: return BOTH_R1__L_S1;
	case BOTH_R2__L_S1_JKA: return BOTH_R2__L_S1;
	case BOTH_R3_BL_S1_JKA: return BOTH_R3_BL_S1;
	case BOTH_R7__L_S7_JKA: return BOTH_R7__L_S7;
	case BOTH_S1_S1_T__JKA: return BOTH_S1_S1_T_;
	case BOTH_S1_S1__R_JKA: return BOTH_S1_S1__R;
	case BOTH_S2_S1_BL_JKA: return BOTH_S2_S1_BL;
	case BOTH_S2_S1_BR_JKA: return BOTH_S2_S1_BR;
	case BOTH_S2_S1_T__JKA: return BOTH_S2_S1_T_;
	case BOTH_SABERTHROW1START_JKA: return BOTH_SABERTHROW1START;
	case BOTH_T2_TL__R_JKA: return BOTH_T2_TL__R;
	case BOTH_T3__R_BL_JKA: return BOTH_T3__R_BL;
	case BOTH_T7_TL__R_JKA: return BOTH_T7_TL__R;
	case BOTH_T7_TR_T__JKA: return BOTH_T7_TR_T_;
		// Anakin's Desann-style special (2026-12-15, PM_ApplySaberAnimOverride): SP's Desann special
	case BOTH_A4_SPECIAL_ANI: return BOTH_A3_SPECIAL;
		// Obi-Wan EP3's Tavion-style special (2026-12-15, PM_ApplySaberAnimOverride): SP's Tavion special
	case BOTH_A4_SPECIAL_OBI3: return BOTH_A1_SPECIAL;
		// Darth Vader's Desann-style special (2026-12-20, PM_ApplySaberAnimOverride): SP's Desann special
	case BOTH_A4_SPECIAL_VADER: return BOTH_A3_SPECIAL;
		// Yoda
	case BOTH_A5__L__R_YODA: return BOTH_A5__L__R;
	case BOTH_A5__R__L_YODA: return BOTH_A5__R__L;
	case BOTH_A5_BL_TR_YODA: return BOTH_A5_BL_TR;
	case BOTH_A5_BR_TL_YODA: return BOTH_A5_BR_TL;
	case BOTH_A5_T__B__YODA: return BOTH_A5_T__B_;
	case BOTH_A5_TL_BR_YODA: return BOTH_A5_TL_BR;
	case BOTH_A5_TR_BL_YODA: return BOTH_A5_TR_BL;
	case BOTH_T5__L__R_YODA: return BOTH_T5__L__R;
	case BOTH_T5__R__L_YODA: return BOTH_T5__R__L;
	case BOTH_T5_BL__R_YODA: return BOTH_T5_BL__R;
	case BOTH_T5_BL_TR_YODA: return BOTH_T5_BL_TR;
	case BOTH_T5_BR_TL_YODA: return BOTH_T5_BR_TL;
	case BOTH_T5_TL_BR_YODA: return BOTH_T5_TL_BR;
		// Galen
	case BOTH_A7_BL_TR_GALEN: return BOTH_A7_BL_TR;
	case BOTH_A7_BR_TL_GALEN: return BOTH_A7_BR_TL;
	case BOTH_A7_SLAP_L_GALEN: return BOTH_A7_SLAP_L;
	case BOTH_A7_SLAP_R_GALEN: return BOTH_A7_SLAP_R;
	case BOTH_A7_TL_BR_GALEN: return BOTH_A7_TL_BR;
	case BOTH_A7_TR_BL_GALEN: return BOTH_A7_TR_BL;
	case BOTH_A7_T__B__GALEN: return BOTH_A7_T__B_;
	case BOTH_A7__L__R_GALEN: return BOTH_A7__L__R;
	case BOTH_A7__R__L_GALEN: return BOTH_A7__R__L;
	case BOTH_S7_S7_BL_GALEN: return BOTH_S7_S7_BL;
	case BOTH_S7_S7_BR_GALEN: return BOTH_S7_S7_BR;
	case BOTH_S7_S7_TL_GALEN: return BOTH_S7_S7_TL;
	case BOTH_S7_S7_TR_GALEN: return BOTH_S7_S7_TR;
	case BOTH_S7_S7_T__GALEN: return BOTH_S7_S7_T_;
	case BOTH_S7_S7__L_GALEN: return BOTH_S7_S7__L;
	case BOTH_S7_S7__R_GALEN: return BOTH_S7_S7__R;
	case BOTH_R7_BL_S7_GALEN: return BOTH_R7_BL_S7;
	case BOTH_R7_BR_S7_GALEN: return BOTH_R7_BR_S7;
	case BOTH_R7_B__S7_GALEN: return BOTH_R7_B__S7;
	case BOTH_R7_TL_S7_GALEN: return BOTH_R7_TL_S7;
	case BOTH_R7_TR_S7_GALEN: return BOTH_R7_TR_S7;
	case BOTH_R7__L_S7_GALEN: return BOTH_R7__L_S7;
	case BOTH_R7__R_S7_GALEN: return BOTH_R7__R_S7;
	case BOTH_P1_S1_B__GALEN: return BOTH_P1_S1_B_;
	case BOTH_P6_S1_B__GALEN: return BOTH_P6_S1_B_;
	case BOTH_P7_S1_B__GALEN: return BOTH_P7_S1_B_;
	case BOTH_P7_S7_BL_MD_GALEN: return BOTH_P7_S7_BL_MD;
	case BOTH_P7_S7_BR_MD_GALEN: return BOTH_P7_S7_BR_MD;
	case BOTH_P7_S7_TL_MD_GALEN: return BOTH_P7_S7_TL_MD;
	case BOTH_P7_S7_TR_MD_GALEN: return BOTH_P7_S7_TR_MD;
	case BOTH_P7_S7_T__MD_GALEN: return BOTH_P7_S7_T__MD;
	case BOTH_K1_S1_TL_MD_GALEN: return BOTH_K1_S1_TL_MD;
	case BOTH_K1_S1_TR_MD_GALEN: return BOTH_K1_S1_TR_MD;
	case BOTH_KICK_F_MD_GALEN: return BOTH_KICK_F_MD;
	case BOTH_SWEEP_KICK_GALEN: return BOTH_SWEEP_KICK;
	case BOTH_FLYING_KICK_GALEN: return BOTH_FLYING_KICK;
	case BOTH_GRAPPLE_FIRE_GALEN: return BOTH_GRAPPLE_FIRE;
		// Palpatine
	case BOTH_FORCELEAP2_T__B__PAL: return BOTH_FORCELEAP2_T__B_;
		// Grievous
	case BOTH_JUMPATTACK6_GRIEV: return BOTH_JUMPATTACK6;
	case BOTH_SPINATTACK6_GRIEV: return BOTH_SPINATTACK6;
	case BOTH_GRIEV4_SPIN_START: // his held spin with four sabers (md_fourarmspin.h)
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END: return BOTH_A6_SABERPROTECT;
		// Dooku: his attacks stand in for the desann (A4) or tavion (A5) swing, whichever style he is in
	case BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU:
		return saberAnimLevel == SS_TAVION ? BOTH_A5__R__L : BOTH_A4__R__L;
	case BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU:
		return saberAnimLevel == SS_TAVION ? BOTH_A5_TL_BR : BOTH_A4_TL_BR;
#ifdef SP_GAME
	default: return anim;
#else
		// the characters' own katas (moves of their own in SP)
	case BOTH_A1_SPECIAL_YODA: return BOTH_A1_SPECIAL;
	case BOTH_A2_SPECIAL_ANI: return BOTH_A2_SPECIAL;
	case BOTH_A6_SABERPROTECT_GRIEV: return BOTH_A6_SABERPROTECT;
	case BOTH_STABDOWN_WINDU: return BOTH_SMASHDOWN_SINGLE;
	default: return BG_StyleFamilyBase(anim); // the style versions of the remapped anims (BG_StyleAnim)
#endif
	}
}

#ifdef SP_GAME
qboolean PM_InAnimForSaberMove(int anim, const int saberMove)
{
	anim = PM_StyleSaberAnimToBase(anim);
#else
qboolean PM_InSaberStandAnim(const int anim)
{
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_STAND1: //not really a saber stance anim, actually... "saber off" stance
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERFAST_STANCE_JKA: // SP's JKA-table stances (SP lists them next to the plain ones; their style
	case BOTH_SABERSLOW_STANCE_JKA: // versions count as these through BG_UnstyleAnim)
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERTAVION_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
		return qtrue;
	default:
		return qfalse;
#ifdef _CGAME
	}
}
#else
}
}
#endif

qboolean PM_InAnimForSaberMove(int anim, const int saberMove)
{
	anim = PM_StyleSaberAnimToBase(anim, SS_DESANN); // character saber anims count as the base anim
#endif
	switch (anim)
	{
		//special case anims
	case BOTH_A2_STABBACK1:
#ifndef SP_GAME
	case BOTH_A2_STABBACK1B:
#endif
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
#endif
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
#else
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
#endif
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_FORCELONGLEAP_ATTACK:
#ifndef SP_GAME
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_A7_KICK_F:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_A7_KICK_B:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
#ifndef SP_GAME
	case BOTH_STABDOWN_BACKHAND:
#endif
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
#endif
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
#ifndef SP_GAME
	case BOTH_ALORA_SPIN_SLASH_MD2:
#endif
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
#ifdef SP_GAME
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	if (PM_SaberDrawPutawayAnim(anim))
	{
#ifdef SP_GAME
		if (saberMove == LS_DRAW || saberMove == LS_PUTAWAY || saberMove == LS_PUTAWAY_YODA || saberMove == LS_PUTAWAY_VADER || saberMove == LS_PUTAWAY_GALEN || saberMove == LS_PUTAWAY_MAUL || saberMove == LS_PUTAWAY_DOOKU || saberMove == LS_PUTAWAY_PAL || saberMove == LS_PUTAWAY_GRIEV || saberMove == LS_PUTAWAY_CAL || saberMove == LS_PUTAWAY_REN || saberMove == LS_DRAW_YODA || saberMove == LS_DRAW_VADER || saberMove == LS_DRAW_GALEN || saberMove == LS_DRAW_MAUL || saberMove == LS_DRAW_DOOKU || saberMove == LS_DRAW_PAL || saberMove == LS_DRAW_GRIEV || saberMove == LS_DRAW_CAL || saberMove == LS_DRAW_REN)
		{
#else
		if (saberMove == LS_DRAW || saberMove == LS_DRAW2 || saberMove == LS_DRAW3 || saberMove == LS_PUTAWAY)
		{
#endif
			return qtrue;
		}
		return qfalse;
		}
	if (PM_SaberStanceAnim(anim))
	{
		if (saberMove == LS_READY)
		{
			return qtrue;
		}
		return qfalse;
	}
	const int anim_level = PM_AnimLevelForSaberAnim(anim);
	if (anim_level <= 0)
	{
		//NOTE: this will always return false for the ready poses and putaway/draw...
		return qfalse;
	}
	//drop the anim to the first level and start the checks there
	anim -= (anim_level - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
	//check level 1
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 2
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 3
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 4
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	//check level 5
	anim += SABER_ANIM_GROUP_SIZE;
	if (anim == saberMoveData[saberMove].animToUse)
	{
		return qtrue;
	}
	if (anim >= BOTH_P1_S1_T_ && anim <= BOTH_H1_S1_BR)
	{
		//parries, knockaways and broken parries
		return (qboolean)(anim == saberMoveData[saberMove].animToUse);
	}
	return qfalse;
	}

qboolean PM_SaberInDamageMove(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
#ifndef SP_GAME
	case LS_A_BACKSTAB_B:
#endif
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
#ifndef SP_GAME
	case LS_A_JUMP_PALP_:
#endif
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
#ifndef SP_GAME
	case LS_GRIEVOUS_LUNGE:
#endif
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
#ifndef SP_GAME
	case LS_SPINATTACK_GRIEV:
#endif
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_STABDOWN:
#ifndef SP_GAME
	case LS_STABDOWN_BACKHAND:
#endif
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
#ifdef SP_GAME
	case LS_DUAL_SPIN_PROTECT:
	case LS_STAFF_SOULCAL:
#else
	case LS_SMASHDOWN_SINGLE:
	case LS_STABDOWN_WINDU:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
#endif

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
#else
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
#endif
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
#ifdef SP_GAME
	case LS_GRAPPLE_FIRE:
#endif
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_SaberDoDamageAnim(const int anim)
{
#else
qboolean PM_SaberDoDamageAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	switch (anim)
	{
	case BOTH_A2_STABBACK1:
#ifndef SP_GAME
	case BOTH_A2_STABBACK1B:
#endif
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
#endif
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
#else
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_STABDOWN:
#ifndef SP_GAME
	case BOTH_STABDOWN_BACKHAND:
#endif
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
#endif
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
#ifndef SP_GAME
	case BOTH_ALORA_SPIN_SLASH_MD2:
#endif
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
#ifdef SP_GAME
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifndef SP_GAME
qboolean G_DrawSaberTrailForAnimation(const int anim)
{
	// These animations will do saber trail (for JKA, CW and Maul cg_sfxsabers)
	if (PM_SaberInMassiveBounce(anim) ||
		PM_SaberInBashedAnim(anim) ||
		PM_BoltBlockingAnim(anim) ||
		PM_SaberDrawPutawayAnim(anim))
	{
		return qtrue;
	}

	// Taunts
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_ENGAGETAUNT:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_ALORA_TAUNT:
	case BOTH_ALORA_TAUNT_MD2:
	case BOTH_VADERTAUNT:
	case BOTH_GESTURE1:
	case BOTH_GESTURE2:
	case BOTH_GESTURE3:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
		// the spin in a leap (SP: PM_CheckJump, SaberActivateTrail)
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InKataBotDashDodgeAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
	switch (anim)
	{
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:
	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK7:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

qboolean PM_SaberInIdle(const int move)
{
	switch (move)
	{
	case LS_NONE:
	case LS_READY:
	case LS_DRAW:
#ifdef SP_GAME
	case LS_DRAW_YODA:
	case LS_DRAW_VADER:
	case LS_DRAW_GALEN:
	case LS_DRAW_MAUL:
	case LS_DRAW_DOOKU:
	case LS_DRAW_PAL:
	case LS_DRAW_GRIEV:
	case LS_DRAW_CAL:
	case LS_DRAW_REN:
	case LS_PUTAWAY:
	case LS_PUTAWAY_YODA:
	case LS_PUTAWAY_VADER:
	case LS_PUTAWAY_GALEN:
	case LS_PUTAWAY_MAUL:
	case LS_PUTAWAY_DOOKU:
	case LS_PUTAWAY_PAL:
	case LS_PUTAWAY_GRIEV:
	case LS_PUTAWAY_CAL:
	case LS_PUTAWAY_REN:
#else
	case LS_DRAW2:
	case LS_DRAW3:
	case LS_PUTAWAY:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

// (2026-12-28) The Motion bone tells the spine which way the whole body is turned by a clip (CG_G2ClientSpineAngles,
// BG_G2ClientSpineAngles). In these clips it stands turned by 180 degrees on a body that faces the front. While the legs
// play the same clip nobody reads it, but on the way out of one it turned back over the whole blend, and the upper body
// was turned against it: after a gunner's left dash he looked behind him for a moment. at_end: at the clip's end, else at its start
static qboolean PM_MotionBoneTurned(const int anim, const qboolean at_end)
{
	switch (anim)
	{
	case BOTH_HOP_L: // the frames of BOTH_FORCELANDLEFT1
	case BOTH_FORCEGRIP3THROW:
	case BOTH_FORCEINAIRLEFT1:
	case BOTH_FORCEJUMPLEFT1:
	case BOTH_FORCELANDLEFT1:
	case BOTH_FORCEWALLREBOUND_RIGHT:
	case BOTH_FORCEWALLHOLD_RIGHT:
	case BOTH_FORCEWALLRELEASE_RIGHT:
	case BOTH_GETUP3:
	case BOTH_GETUP5:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_FROLL_L:
	case BOTH_LK_ST_ST_S_SB_1_L:
	case BOTH_LK_ST_ST_T_SB_1_L:
	case BOTH_LK_S_ST_S_B_1_L:
	case BOTH_LK_S_ST_S_B_1_W:
	case BOTH_LK_S_ST_S_L_1:
	case BOTH_LK_S_ST_S_SB_1_L:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_B_1_L:
	case BOTH_LK_S_ST_T_B_1_W:
	case BOTH_LK_S_ST_T_L_1:
	case BOTH_LK_S_ST_T_SB_1_L:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_L:
	case BOTH_LK_S_S_T_SB_1_L:
	case BOTH_TOSS2:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_FORCEGRIP3THROW_VADER:
		return qtrue;
	case BOTH_JUMPFLIPSLASHDOWN1: // (these two turn round in the leap)
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_JUMPFLIPSTABDOWN_AHSOKA:
	case BOTH_JUMPFLIPSTABDOWN_ANI:
	case BOTH_JUMPFLIPSTABDOWN_BDROID:
	case BOTH_JUMPFLIPSTABDOWN_CAL:
	case BOTH_JUMPFLIPSTABDOWN_CLO:
	case BOTH_JUMPFLIPSTABDOWN_DF2:
	case BOTH_JUMPFLIPSTABDOWN_DOOKU:
	case BOTH_JUMPFLIPSTABDOWN_GALEN:
	case BOTH_JUMPFLIPSTABDOWN_GON:
	case BOTH_JUMPFLIPSTABDOWN_GRIEV:
	case BOTH_JUMPFLIPSTABDOWN_JANGO:
	case BOTH_JUMPFLIPSTABDOWN_KOTOR:
	case BOTH_JUMPFLIPSTABDOWN_MACE:
	case BOTH_JUMPFLIPSTABDOWN_MAUL:
	case BOTH_JUMPFLIPSTABDOWN_MD:
	case BOTH_JUMPFLIPSTABDOWN_OBI:
	case BOTH_JUMPFLIPSTABDOWN_OBI3:
	case BOTH_JUMPFLIPSTABDOWN_PAL:
	case BOTH_JUMPFLIPSTABDOWN_REB:
	case BOTH_JUMPFLIPSTABDOWN_REN:
	case BOTH_JUMPFLIPSTABDOWN_REY:
	case BOTH_JUMPFLIPSTABDOWN_VADER:
	case BOTH_JUMPFLIPSTABDOWN_YODA:
		return at_end;
	default:;
	}
	return qfalse;
}

// the Motion bone goes over to the new clip at once when it stands turned round in one of the two; every other bone blends
qboolean PM_MotionBoneSnaps(const int old_anim, const int new_anim)
{
	return PM_MotionBoneTurned(old_anim, qtrue) != PM_MotionBoneTurned(new_anim, qfalse) ? qtrue : qfalse;
}

#define SWING_VSPLAYER_SPEED	0.95f	// an NPC's or bot's saber swings against a player: 5% slower (2026-12-29, Jace; PM_SaberStartTransAnim)

qboolean PM_BounceAnim(const int anim)
{
	//check for saber bounce animation
	if (anim >= BOTH_B1_BR___ && anim <= BOTH_B1_BL___
		|| anim >= BOTH_B2_BR___ && anim <= BOTH_B2_BL___
		|| anim >= BOTH_B3_BR___ && anim <= BOTH_B3_BL___
		|| anim >= BOTH_B4_BR___ && anim <= BOTH_B4_BL___
		|| anim >= BOTH_B5_BR___ && anim <= BOTH_B5_BL___
		|| anim >= BOTH_B6_BR___ && anim <= BOTH_B6_BL___
		|| anim >= BOTH_B7_BR___ && anim <= BOTH_B7_BL___)
	{
		return qtrue;
	}

	return qfalse;
}

qboolean PM_SaberReturnAnim(const int anim_in)
{
#ifdef SP_GAME
	const int anim = PM_StyleSaberAnimToBase(anim_in); // character overridden anims count as the base anim
#else
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	if (anim >= BOTH_R1_B__S1 && anim <= BOTH_R1_TR_S1
		|| anim >= BOTH_R2_B__S1 && anim <= BOTH_R2_TR_S1
		|| anim >= BOTH_R3_B__S1 && anim <= BOTH_R3_TR_S1
		|| anim >= BOTH_R4_B__S1 && anim <= BOTH_R4_TR_S1
		|| anim >= BOTH_R5_B__S1 && anim <= BOTH_R5_TR_S1
		|| anim >= BOTH_R6_B__S6 && anim <= BOTH_R6_TR_S6
		|| anim >= BOTH_R7_B__S7 && anim <= BOTH_R7_TR_S7)
	{
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_SaberInSpecialAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_A2_STABBACK1:
#else
qboolean BG_InExtraDefenseSaberMove(const int move)
{
	switch (move)
	{
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK_GRIEV:
	case LS_SPINATTACK:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_JUMPATTACK_DUAL:
	case LS_GRIEVOUS_LUNGE:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInSpecialAttack(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
	switch (anim)
	{
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
#endif
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
#endif
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
#else
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A7_KICK_F:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_A7_KICK_B:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
#ifndef SP_GAME
	case BOTH_STABDOWN_BACKHAND:
#endif
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
#endif
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
#ifndef SP_GAME
	case BOTH_ALORA_SPIN_SLASH_MD2:
#endif
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_SLAP_L_GALEN:
#ifdef SP_GAME
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_SaberInInstankillKillAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInKillAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_HANG_ATTACK:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInLockWin(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInnonblockableAttack(const int anim)
{
#else
qboolean PM_SaberInnonblockableAttack(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	switch (anim)
	{
	case BOTH_ATTACK_BACK:
	case BOTH_A2_STABBACK1:
	case BOTH_CROUCHATTACKBACK1:
#ifndef SP_GAME
	case BOTH_ROLL_STAB:
#endif
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
#endif
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
#else
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_STABDOWN:
#ifndef SP_GAME
	case BOTH_STABDOWN_BACKHAND:
#endif
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
#endif
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
#ifndef SP_GAME
	case BOTH_ALORA_SPIN_SLASH_MD2:
#endif
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
#ifdef SP_GAME
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

int BG_InGrappleMove(const int anim)
{
	switch (anim)
	{
	case BOTH_KYLE_GRAB:
	case BOTH_KYLE_MISS:
		return 1; //grabbing at someone
	case BOTH_KYLE_PA_1:
	case BOTH_KYLE_PA_2:
	case BOTH_KYLE_PA_3:
		return 2; //beating the shit out of someone
	case BOTH_PLAYER_PA_1:
	case BOTH_PLAYER_PA_2:
	case BOTH_PLAYER_PA_3:
	case BOTH_PLAYER_PA_FLY:
		return 3; //getting the shit beaten out of you
	default:;
	}

	return 0;
}

qboolean PM_SaberInAttack(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
#ifndef SP_GAME
	case LS_A_BACKSTAB_B:
#endif
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
#ifndef SP_GAME
	case LS_A_JUMP_PALP_:
#endif
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
#ifndef SP_GAME
	case LS_GRIEVOUS_LUNGE:
#endif
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
#ifndef SP_GAME
	case LS_SPINATTACK_GRIEV:
#endif
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_STABDOWN:
#ifndef SP_GAME
	case LS_STABDOWN_BACKHAND:
#endif
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
#ifdef SP_GAME
	case LS_DUAL_SPIN_PROTECT:
	case LS_STAFF_SOULCAL:
#else
	case LS_SMASHDOWN_SINGLE:
	case LS_STABDOWN_WINDU:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
#endif

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
#else
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
#endif
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
#ifdef SP_GAME
	case LS_GRAPPLE_FIRE:
#endif
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInAttackPure(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInTransition(const int move)
{
	if (move >= LS_T1_BR__R && move <= LS_T1_BL__L)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInStart(const int move)
{
	if (move >= LS_S_TL2BR && move <= LS_S_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInReturn(const int move)
{
	if (move >= LS_R_TL2BR && move <= LS_R_T2B)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInbackblock(const int move)
{
	switch (move)
	{
	case BOTH_P7_S1_B1_:
	case BOTH_P6_S1_B1_:
	case BOTH_P1_S1_B1_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_IsInBlockingAnim(const int move)
{
	switch (move)
	{
	case BOTH_P1_S1_T_:
	case BOTH_P1_S1_T1_:
	case BOTH_P1_S1_BL:
	case BOTH_P1_S1_BR:
	case BOTH_P1_S1_TL:
	case BOTH_P1_S1_TR:
	case BOTH_P1_S1_B_:
#ifdef SP_GAME
	case BOTH_P1_S1_B__GALEN:
#endif
	case BOTH_P1_S1_B1_:

	case BOTH_P6_S6_T_:
	case BOTH_P6_S6_BL:
	case BOTH_P6_S6_BR:
	case BOTH_P6_S6_TL:
	case BOTH_P6_S6_TR:
	case BOTH_P6_S1_B_:
#ifdef SP_GAME
	case BOTH_P6_S1_B__GALEN:
#endif
	case BOTH_P6_S1_B1_:

	case BOTH_P7_S7_T_:
	case BOTH_P7_S7_BL:
	case BOTH_P7_S7_BR:
	case BOTH_P7_S7_TL:
	case BOTH_P7_S7_TR:
	case BOTH_P7_S1_B_:
#ifdef SP_GAME
	case BOTH_P7_S1_B__GALEN:
#endif
	case BOTH_P7_S1_B1_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInTransitionAny(const int move)
{
	if (PM_SaberInStart(move))
	{
		return qtrue;
	}
	if (PM_SaberInTransition(move))
	{
		return qtrue;
	}
	if (PM_SaberInReturn(move))
	{
		return qtrue;
	}
	return qfalse;
}

//===================================================================
qboolean PM_SaberInBounce(const int move)
{
	if (move >= LS_B1_BR && move <= LS_B1_BL)
	{
		return qtrue;
	}
	if (move >= LS_D1_BR && move <= LS_D1_BL)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInBrokenParry(const int move)
{
#ifndef SP_GAME
	if (move == 139 || move == 133)
	{
		return qfalse;
	}
#endif
	if (move >= LS_V1_BR && move <= LS_V1_B_)
	{
		return qtrue;
	}
	if (move >= LS_H1_T_ && move <= LS_H1_BL)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInDeflect(const int move)
{
	if (move >= LS_D1_BR && move <= LS_D1_B_)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInParry(const int move)
{
#ifdef SP_GAME
	switch (move)
	{
	case LS_PARRY_UP:
	case LS_PARRY_UR:
	case LS_PARRY_UL:
	case LS_PARRY_LR:
	case LS_PARRY_LL:
	case LS_PARRY_B:
		return qtrue;
	default:;
#else
	if (move >= LS_PARRY_UP && move <= LS_REFLECT_ATTACK_FRONT)
	{
		return qtrue;
#endif
	}
	return qfalse;
	}

qboolean PM_SaberInKnockaway(const int move)
{
	switch (move)
	{
	case LS_K1_T_:
	case LS_K1_TR:
#ifdef SP_GAME
	case LS_K1_TR_MD:
	case LS_K1_TR_PB:
	case LS_K1_TL:
	case LS_K1_TL_MD:
	case LS_K1_TL_PB:
	case LS_K1_BR:
	case LS_K1_BL:
#else
	case LS_K1_TL:
	case LS_K1_BR:
	case LS_K1_BL:
		//
	case LS_BLOCK_FULL_RIGHT:
	case LS_BLOCK_FULL_LEFT:
	case LS_REFLECT_ATTACK_RIGHT:
	case LS_REFLECT_ATTACK_LEFT:
	case LS_PERFECTBLOCK_RIGHT:
	case LS_PERFECTBLOCK_LEFT:
	case LS_KNOCK_RIGHT:
	case LS_KNOCK_LEFT:
#endif
		//
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInReflect(const int move)
{
	if (move >= LS_REFLECT_UP && move <= LS_REFLECT_LL)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_SaberInSpecial(const int move)
{
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
#ifndef SP_GAME
	case LS_A_BACKSTAB_B:
#endif
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
#ifndef SP_GAME
	case LS_A_JUMP_PALP_:
#endif
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
#ifndef SP_GAME
	case LS_GRIEVOUS_LUNGE:
#endif
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
#ifndef SP_GAME
	case LS_SPINATTACK_GRIEV:
#endif
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
#ifdef SP_GAME
	case LS_STABDOWN:
#else
	case LS_SMASHDOWN_SINGLE:
	case LS_STABDOWN_WINDU:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
	case LS_STABDOWN:
	case LS_STABDOWN_BACKHAND:
#endif
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
#ifdef SP_GAME
	case LS_STAFF_SOULCAL:
#else
	case LS_DUAL_SPIN_PROTECT_GRIE:
	case LS_STAFF_SOULCAL:
	case LS_YODA_SPECIAL:
#endif

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
#else
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
#endif
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
#ifdef SP_GAME
	case LS_GRAPPLE_FIRE:
#endif
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KickMove(const int move)
{
	switch (move)
	{
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifndef SP_GAME
qboolean PM_PunchAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_MELEE1:
	case BOTH_MELEE2:
	case BOTH_MELEE3:
	case BOTH_MELEE4:
	case BOTH_MELEE5:
	case BOTH_MELEE6:
	case BOTH_MELEE_L:
	case BOTH_MELEE_R:
	case BOTH_MELEEUP:
	case BOTH_WOOKIE_SLAP:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

qboolean PM_SaberCanInterruptMove(const int move, const int anim)
{
	if (PM_InAnimForSaberMove(anim, move))
	{
		switch (move)
		{
		case LS_A_BACK:
		case LS_A_BACK_CR:
		case LS_A_BACKSTAB:
#ifndef SP_GAME
		case LS_A_BACKSTAB_B:
#endif
		case LS_ROLL_STAB:
		case LS_A_LUNGE:
		case LS_A_JUMP_T__B_:
#ifndef SP_GAME
		case LS_A_JUMP_PALP_:
#endif
		case LS_A_FLIP_STAB:
		case LS_A_FLIP_SLASH:
		case LS_JUMPATTACK_DUAL:
#ifndef SP_GAME
		case LS_GRIEVOUS_LUNGE:
#endif
		case LS_JUMPATTACK_CART_LEFT:
		case LS_JUMPATTACK_CART_RIGHT:
		case LS_JUMPATTACK_STAFF_LEFT:
		case LS_JUMPATTACK_STAFF_RIGHT:
		case LS_BUTTERFLY_LEFT:
		case LS_BUTTERFLY_RIGHT:
		case LS_A_BACKFLIP_ATK:
		case LS_SPINATTACK_DUAL:
#ifndef SP_GAME
		case LS_SPINATTACK_GRIEV:
#endif
		case LS_SPINATTACK:
		case LS_LEAP_ATTACK:
#ifndef SP_GAME
		case LS_LEAP_ATTACK2:
#endif
		case LS_JUMPDASH_ATTACK:
		case LS_SWOOP_ATTACK_RIGHT:
		case LS_SWOOP_ATTACK_LEFT:
		case LS_TAUNTAUN_ATTACK_RIGHT:
		case LS_TAUNTAUN_ATTACK_LEFT:
		case LS_KICK_S:
		case LS_KICK_BF:
		case LS_KICK_RL:
		case LS_STABDOWN:
#ifndef SP_GAME
		case LS_STABDOWN_BACKHAND:
#endif
		case LS_STABDOWN_STAFF:
		case LS_STABDOWN_DUAL:
#ifdef SP_GAME
		case LS_DUAL_SPIN_PROTECT:
		case LS_STAFF_SOULCAL:
#else
		case LS_SMASHDOWN_SINGLE:
		case LS_STABDOWN_WINDU:
		case LS_SMASHDOWN_STAFF:
		case LS_SMASHDOWN_DUAL:
		case LS_DUAL_SPIN_PROTECT:
		case LS_DUAL_SPIN_PROTECT_GRIE:
		case LS_STAFF_SOULCAL:
		case LS_YODA_SPECIAL:
#endif

		case LS_A1_SPECIAL:
		case LS_A2_SPECIAL:
		case LS_A3_SPECIAL:

#ifdef SP_GAME
			//  NEW KATA ANIMS FOR ANIMATION SYSTEM
			///////////////////////////////////////
		case LS_A1_SPECIAL_YODA:
		case LS_A2_SPECIAL_ANAKIN:
		case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
		case LS_STABDOWN_WINDU:
			///////////////////////////////////////////
		case LS_SMASHDOWN_DUAL:
		case LS_SMASHDOWN_SINGLE:
		case LS_SMASHDOWN_STAFF:
#else
		case LS_A4_SPECIAL:
		case LS_A5_SPECIAL:
		case LS_GRIEVOUS_SPECIAL:
#endif
			//////////////////////////////////////////

		case LS_UPSIDE_DOWN_ATTACK:
		case LS_PULL_ATTACK_STAB:
#ifdef SP_GAME
		case LS_GRAPPLE_FIRE:
#endif
		case LS_PULL_ATTACK_SWING:
		case LS_SPINATTACK_ALORA:
		case LS_DUAL_FB:
		case LS_DUAL_LR:
		case LS_HILT_BASH:
		case LS_SLAP_R:
		case LS_SLAP_L:
			return qfalse;
		default:;
		}

		if (PM_SaberInAttackPure(move))
		{
			return qfalse;
		}
		if (PM_SaberInStart(move))
		{
			return qfalse;
		}
		if (PM_SaberInTransition(move))
		{
			return qfalse;
		}
		if (PM_SaberInBounce(move))
		{
			return qfalse;
		}
		if (PM_SaberInBrokenParry(move))
		{
			return qfalse;
		}
		if (PM_SaberInDeflect(move))
		{
			return qfalse;
		}
		if (PM_SaberInParry(move))
		{
			return qfalse;
		}
		if (PM_SaberInKnockaway(move))
		{
			return qfalse;
		}
		if (PM_SaberInReflect(move))
		{
			return qfalse;
		}
	}
#ifdef SP_GAME
	switch (anim)
	{
	case BOTH_A2_STABBACK1:
#else
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_A2_STABBACK1:
	case BOTH_A2_STABBACK1B:
#endif
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
#else
	case BOTH_FORCELEAP_PALP:
#endif
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
#ifdef SP_GAME
	case BOTH_JUMPATTACK6_GRIEV:
#else
	case BOTH_GRIEVOUS_LUNGE:
#endif
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
#ifdef SP_GAME
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
#else
	case BOTH_SPINATTACK7:
	case BOTH_SPINATTACKGRIEVOUS:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_STABDOWN:
#ifndef SP_GAME
	case BOTH_STABDOWN_BACKHAND:
#endif
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
	case BOTH_YODA_SPECIAL:
#endif
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
#ifndef SP_GAME
	case BOTH_ALORA_SPIN_SLASH_MD2:
#endif
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
#ifdef SP_GAME
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qfalse;
	default:;
	}
	return qtrue;
	}

saberMoveName_t PM_BrokenParryForAttack(const int move)
{
	switch (saberMoveData[move].startQuad)
	{
	case Q_B:
		return LS_V1_B_;
	case Q_BR:
		return LS_V1_BR;
	case Q_R:
		return LS_V1__R;
	case Q_TR:
		return LS_V1_TR;
	case Q_T:
		return LS_V1_T_;
	case Q_TL:
		return LS_V1_TL;
	case Q_L:
		return LS_V1__L;
	case Q_BL:
		return LS_V1_BL;
	default:;
	}
	return LS_NONE;
}

qboolean PM_KnockAwayStaffAndDuels(const int move)
{
	switch (move)
	{
	case BOTH_K6_S6_BL:
	case BOTH_K6_S6_BR:
	case BOTH_K6_S6_B_:
	case BOTH_K6_S6_TL:
	case BOTH_K6_S6_TR:
	case BOTH_K6_S6_T_:
	case BOTH_K7_S7_BL:
	case BOTH_K7_S7_BR:
	case BOTH_K7_S7_B_:
	case BOTH_K7_S7_TL:
	case BOTH_K7_S7_TR:
	case BOTH_K7_S7_T_:
		return qtrue;
	default:;
	}
	return qfalse;
}

saberMoveName_t PM_BrokenParryForParry(const int move)
{
	switch (move)
	{
	case LS_PARRY_UP:
#ifdef SP_GAME
		return LS_H1_T_;
#else
	case LS_PARRY_FRONT:
	case LS_PARRY_WALK:
	case LS_PARRY_WALK_DUAL:
	case LS_PARRY_WALK_STAFF:
	{
		if (Q_irand(0, 1))
		{
			return LS_H1_B_;
		}
		return LS_H1_T_;
	}
#endif
	case LS_PARRY_UR:
		return LS_H1_TR;
	case LS_PARRY_UL:
		return LS_H1_TL;
	case LS_PARRY_LR:
		return LS_H1_BR;
	case LS_PARRY_LL:
		return LS_H1_BL;
#ifdef SP_GAME
	case LS_PARRY_B:
		return LS_H1_T_;
#endif
	case LS_READY:
		return LS_H1_B_;
	default:;
	}
	return LS_NONE;
}

#ifndef SP_GAME
saberMoveName_t pm_block_the_attack(const int move)
{
	switch (move)
	{
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
	case BLOCKED_BLOCKATTACK_RIGHT:
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default:
		return LS_BLOCK_FULL_RIGHT; //push up, slightly to right
	case BLOCKED_BLOCKATTACK_LEFT:
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_BLOCK_FULL_LEFT; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
	}
}
#endif

//OLD KNOCKAWAY//
saberMoveName_t PM_KnockawayForParry(const int move)
{
	switch (move)
	{
#ifndef SP_GAME
	case BLOCKED_FRONT:
	case BLOCKED_BLOCKATTACK_FRONT:
#endif
	case BLOCKED_TOP: //LS_PARRY_UP:
		return LS_K1_T_; //push up
#ifndef SP_GAME
	case BLOCKED_BLOCKATTACK_RIGHT:
#endif
	case BLOCKED_UPPER_RIGHT: //LS_PARRY_UR:
	default: //case LS_READY:
		return LS_K1_TR; //push up, slightly to right
#ifndef SP_GAME
	case BLOCKED_BLOCKATTACK_LEFT:
#endif
	case BLOCKED_UPPER_LEFT: //LS_PARRY_UL:
		return LS_K1_TL; //push up and to left
	case BLOCKED_LOWER_RIGHT: //LS_PARRY_LR:
		return LS_K1_BR; //push down and to left
	case BLOCKED_LOWER_LEFT: //LS_PARRY_LL:
		return LS_K1_BL; //push down and to right
#ifdef SP_GAME
	case BLOCKED_BACK:
		return LS_K1_T_; //push down and to right
#endif
	}
}

saberMoveName_t PM_SaberBounceForAttack(const int move)
{
	switch (saberMoveData[move].startQuad)
	{
	case Q_B:
	case Q_BR:
		return LS_B1_BR;
	case Q_R:
		return LS_B1__R;
	case Q_TR:
		return LS_B1_TR;
	case Q_T:
		return LS_B1_T_;
	case Q_TL:
		return LS_B1_TL;
	case Q_L:
		return LS_B1__L;
	case Q_BL:
		return LS_B1_BL;
	default:;
	}
	return LS_NONE;
}

saberMoveName_t PM_AttackMoveForQuad(const int quad)
{
	switch (quad)
	{
	case Q_B:
	case Q_BR:
		return LS_A_BR2TL;
	case Q_R:
		return LS_A_R2L;
	case Q_TR:
		return LS_A_TR2BL;
	case Q_T:
		return LS_A_T2B;
	case Q_TL:
		return LS_A_TL2BR;
	case Q_L:
		return LS_A_L2R;
	case Q_BL:
		return LS_A_BL2TR;
	default:;
	}
	return LS_NONE;
}

#ifdef SP_GAME
int saberMoveTransitionAngle[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		0, //Q_BR,Q_BR,
		45, //Q_BR,Q_R,
		90, //Q_BR,Q_TR,
		135, //Q_BR,Q_T,
		180, //Q_BR,Q_TL,
		215, //Q_BR,Q_L,
		270, //Q_BR,Q_BL,
		45, //Q_BR,Q_B,
	},
	{
		45, //Q_R,Q_BR,
		0, //Q_R,Q_R,
		45, //Q_R,Q_TR,
		90, //Q_R,Q_T,
		135, //Q_R,Q_TL,
		180, //Q_R,Q_L,
		215, //Q_R,Q_BL,
		90, //Q_R,Q_B,
	},
	{
		90, //Q_TR,Q_BR,
		45, //Q_TR,Q_R,
		0, //Q_TR,Q_TR,
		45, //Q_TR,Q_T,
		90, //Q_TR,Q_TL,
		135, //Q_TR,Q_L,
		180, //Q_TR,Q_BL,
		135, //Q_TR,Q_B,
	},
	{
		135, //Q_T,Q_BR,
		90, //Q_T,Q_R,
		45, //Q_T,Q_TR,
		0, //Q_T,Q_T,
		45, //Q_T,Q_TL,
		90, //Q_T,Q_L,
		135, //Q_T,Q_BL,
		180, //Q_T,Q_B,
	},
	{
		180, //Q_TL,Q_BR,
		135, //Q_TL,Q_R,
		90, //Q_TL,Q_TR,
		45, //Q_TL,Q_T,
		0, //Q_TL,Q_TL,
		45, //Q_TL,Q_L,
		90, //Q_TL,Q_BL,
		135, //Q_TL,Q_B,
	},
	{
		215, //Q_L,Q_BR,
		180, //Q_L,Q_R,
		135, //Q_L,Q_TR,
		90, //Q_L,Q_T,
		45, //Q_L,Q_TL,
		0, //Q_L,Q_L,
		45, //Q_L,Q_BL,
		90, //Q_L,Q_B,
	},
	{
		270, //Q_BL,Q_BR,
		215, //Q_BL,Q_R,
		180, //Q_BL,Q_TR,
		135, //Q_BL,Q_T,
		90, //Q_BL,Q_TL,
		45, //Q_BL,Q_L,
		0, //Q_BL,Q_BL,
		45, //Q_BL,Q_B,
	},
	{
		45, //Q_B,Q_BR,
		90, //Q_B,Q_R,
		135, //Q_B,Q_TR,
		180, //Q_B,Q_T,
		135, //Q_B,Q_TL,
		90, //Q_B,Q_L,
		45, //Q_B,Q_BL,
		0 //Q_B,Q_B,
	}
};

static int PM_SaberAttackChainAngle(const int move1, const int move2)
{
	if (move1 == -1 || move2 == -1)
	{
		return -1;
	}
	return saberMoveTransitionAngle[saberMoveData[move1].endQuad][saberMoveData[move2].startQuad];
}

qboolean PM_SaberKataDone(const int curmove = LS_NONE, const int newmove = LS_NONE)
{
	if (pm->ps->forceRageRecoveryTime > level.time)
	{
		//rage recovery, only 1 swing at a time (tired)
		if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			//swung once
			return qtrue;
		}
		//allow one attack
		return qfalse;
	}
	else if (pm->ps->forcePowersActive & 1 << FP_RAGE)
	{
		//infinite chaining when raged
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain == -1)
	{
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain != 0)
	{
		if (pm->ps->saberAttackChainCount >= pm->ps->saber[0].maxChain)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER || pm->ps->saberAnimLevel == SS_TAVION)
	{
		//desann and tavion can link up as many attacks as they want
		return qfalse;
	}
	if (pm->ps->saberAnimLevel == SS_STAFF)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == SS_DUAL)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == FORCE_LEVEL_3)
	{
		if (curmove == LS_NONE || newmove == LS_NONE)
		{
			if (pm->ps->saberAnimLevel >= FORCE_LEVEL_3 && pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_NONE, MISHAPLEVEL_MIN))
			{
				return qtrue;
			}
		}
		else if (pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_THREE))
		{
			return qtrue;
		}
		else if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			const int chain_angle = PM_SaberAttackChainAngle(curmove, newmove);
			if (chain_angle < 135 || chain_angle > 215)
			{
				//if trying to chain to a move that doesn't continue the momentum
				return qtrue;
			}
			if (chain_angle == 180)
			{
				//continues the momentum perfectly, allow it to chain 66% of the time
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_MIN)
				{
					return qtrue;
				}
			}
			else
			{
				//would continue the movement somewhat, 50% chance of continuing
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_TWO)
				{
					return qtrue;
				}
			}
		}
	}
	else
	{
		if (newmove == LS_A_TL2BR ||
			newmove == LS_A_L2R ||
			newmove == LS_A_BL2TR ||
			newmove == LS_A_BR2TL ||
			newmove == LS_A_R2L ||
			newmove == LS_A_TR2BL)
		{ //lower chaining tolerance for spinning saber anims
			int chainTolerance = 0;

			if (pm->ps->saberAnimLevel == FORCE_LEVEL_1)
			{
				chainTolerance = 5;
			}
			else
			{
				chainTolerance = 3;
			}

			if (pm->ps->saberAttackChainCount >= chainTolerance && Q_irand(MISHAPLEVEL_MIN, pm->ps->saberAttackChainCount) > chainTolerance)
			{
				return qtrue;
			}
		}
		if ((pm->ps->saberAnimLevel == FORCE_LEVEL_2 || pm->ps->saberAnimLevel == SS_DUAL)
			&& pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_LIGHT))
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif

static qboolean PM_CheckEnemyInBack(const float back_check_dist)
{
	if (!SHR_PM_GENT || !SHR_PM_CLIENT)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& !g_saberAutoAim->integer && pm->cmd.forwardmove >= 0)
	{
		//don't auto-backstab
		return qfalse;
	}
#endif
	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		//only when on ground
		return qfalse;
	}
	trace_t trace;
	vec3_t end = SHR_ZERO, fwd = SHR_ZERO;
	const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };

	AngleVectors(fwd_angles, fwd, NULL, NULL);
	VectorMA(pm->ps->origin, -back_check_dist, fwd, end);

	SHR_PM_Trace(&trace, pm->ps->origin, vec3_origin, vec3_origin, end, pm->ps->clientNum, CONTENTS_SOLID | CONTENTS_BODY);
	if (trace.fraction < 1.0f && trace.entityNum < ENTITYNUM_WORLD)
	{
#ifdef SP_GAME
		gentity_t* traceEnt = &g_entities[trace.entityNum];
		if (traceEnt
			&& traceEnt->health > 0
			&& traceEnt->client
			&& traceEnt->client->playerTeam == pm->gent->client->enemyTeam
			&& traceEnt->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			{
				//player
				if (pm->gent)
				{
					//set player enemy to traceEnt so he auto-aims at him
					pm->gent->enemy = traceEnt;
				}
			}
			return qtrue;
		}
#else
		return PM_FoeBehind(trace.entityNum); // (becomes his enemy, as in SP)
#endif
	}
	return qfalse;
}

static saberMoveName_t PM_PickBackStab(void)
{
	if (!SHR_PM_GENT || !SHR_PM_CLIENT)
	{
		return LS_READY;
	}
	if (SHR_PM_DUALSABERS && SHR_PM_SABER2ON)
	{
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (SHR_PM_OWNPS.SHR_saberAnimLevel == SS_TAVION)
	{
		return LS_A_BACKSTAB;
	}
	if (SHR_PM_OWNPS.SHR_saberAnimLevel == SS_DESANN || SHR_PM_OWNPS.SHR_saberAnimLevel == SS_BLASTER || SHR_PM_OWNPS.SHR_saberAnimLevel == SS_STRONG)
	{
		if (pm->ps->saberMove == LS_READY || !SHR_PM_irand(0, 3))
		{
			return LS_A_BACKSTAB;
		}
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->SHR_saberAnimLevel == FORCE_LEVEL_2 || pm->ps->SHR_saberAnimLevel == SS_DUAL)
	{
		//using medium attacks or dual sabers
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->pm_flags & PMF_DUCKED)
	{
		return LS_A_BACK_CR;
	}
	return LS_A_BACKSTAB;
}

static saberMoveName_t PM_CheckStabDown(void)
{
	SHR_PM_GetEnemyToStab();
	if (!SHR_PM_GENT || !SHR_PM_ENEMY || !SHR_PM_ENEMY->client)
	{
		return LS_NONE;
	}
	if (SHR_PM_SABER(0).saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}
	if (SHR_PM_DUALSABERS
		&& SHR_PM_SABER(1).saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}

	if (pm->ps->SHR_forcePowersActive & 1 << FP_LIGHTNING)
	{
		return LS_NONE;
	}

	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		if (SHR_PM_TryingKata()) //Holding focus
		{
			//want to try a special
			return LS_NONE;
		}
		//player
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (SHR_PM_SINCEGROUND <= 50 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		pm->ps->velocity[2] = 0;
		pm->cmd.upmove = 0;
	}
	else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		//NPC
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (SHR_PM_SINCEGROUND <= 250 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		if (!SHR_PM_NPC)
		{
			//wtf???
			return LS_NONE;
		}
		if (!SHR_PM_StabDownWanted() // the AI went in for the stab on purpose (g_saberAIStabDown, item 367)
			&& SHR_PM_irand(0, RANK_CAPTAIN) > SHR_PM_RANK)
		{
			//lower ranks do this less often
			return LS_NONE;
		}
	}
	vec3_t enemy_dir = SHR_ZERO, face_fwd = SHR_ZERO;
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, NULL, NULL);
	VectorSubtract(SHR_PM_ENEMY->currentOrigin, pm->ps->origin, enemy_dir);
	const float enemy_z_diff = enemy_dir[2];
	enemy_dir[2] = 0;
	const float enemy_h_dist = VectorNormalize(enemy_dir) - (SHR_PM_MAXS[0] + SHR_PM_ENEMY->maxs[0]);
	const float dot = DotProduct(enemy_dir, face_fwd);

	if ( //(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		dot > 0.65f
		//&& enemyHDist >= 32 //was 48
		&& enemy_h_dist <= 164 //was 112
		&& SHR_PM_LIES(SHR_PM_ENEMY) //still on ground
		&& !SHR_PM_GETSUP(SHR_PM_ENEMY) //not getting up yet
		&& enemy_z_diff <= 20)
	{
		//guy is on the ground below me, do a top-down attack
#ifdef SP_GAME
		if (pm->gent->enemy->s.number >= MAX_CLIENTS
			|| !G_ControlledByPlayer(pm->gent->enemy))
		{
			//don't get up while I'm doing this
			//stop them from trying to get up for at least another 3 seconds
			TIMER_Set(pm->gent->enemy, "noGetUpStraight", 3000);
		}
#else
		PM_KeepEnemyDown(SHR_PM_ENEMY->s.number); // (as above)
#endif
		//pick the right anim
		if (pm->ps->SHR_saberAnimLevel == SS_DUAL
			|| SHR_PM_DUALSABERS && SHR_PM_SABER2ON)
		{
			return LS_STABDOWN_DUAL;
		}
		if (pm->ps->SHR_saberAnimLevel == SS_STAFF)
		{
			return LS_STABDOWN_STAFF;
		}
		return LS_STABDOWN;
	}
	return LS_NONE;
}

extern saberMoveName_t PM_NPCSaberAttackFromQuad(int quad);

saberMoveName_t PM_AttackForEnemyPos(const qboolean allow_fb, const qboolean allow_stab_down)
{
	SHR_PM_GetEnemy();
	saberMoveName_t auto_move = LS_INVALID;

	if (!SHR_PM_ENEMY)
	{
		return LS_NONE;
	}

	vec3_t enemy_org = SHR_ZERO, enemy_dir = SHR_ZERO, face_fwd = SHR_ZERO, face_right = SHR_ZERO, face_up = SHR_ZERO;
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, face_right, face_up);
	//FIXME: predict enemy position?
	if (SHR_PM_ENEMY->client)
	{
		//VectorCopy( SHR_PM_ENEMY->currentOrigin, enemy_org );
		//HMM... using this will adjust for bbox size, so let's do that...
		vec3_t size = SHR_ZERO;
		VectorSubtract(SHR_PM_ENEMY->absmax, SHR_PM_ENEMY->absmin, size);
		VectorMA(SHR_PM_ENEMY->absmin, 0.5, size, enemy_org);

		VectorSubtract(SHR_PM_ENEMY->client->renderInfo.eyePoint, pm->ps->origin, enemy_dir);
	}
	else
	{
		if (SHR_PM_ENEMY->bmodel && VectorCompare(vec3_origin, SHR_PM_ENEMY->currentOrigin))
		{
			//a brush model without an origin brush
			vec3_t size = SHR_ZERO;
			VectorSubtract(SHR_PM_ENEMY->absmax, SHR_PM_ENEMY->absmin, size);
			VectorMA(SHR_PM_ENEMY->absmin, 0.5, size, enemy_org);
		}
		else
		{
			VectorCopy(SHR_PM_ENEMY->currentOrigin, enemy_org);
		}
		VectorSubtract(enemy_org, pm->ps->origin, enemy_dir);
	}
	const float enemy_z_diff = enemy_dir[2];
	const float enemy_dist = VectorNormalize(enemy_dir);
	const float dot = DotProduct(enemy_dir, face_fwd);
	if (dot > 0)
	{
		//enemy is in front
		if (allow_stab_down)
		{
			//okay to try this
			const saberMoveName_t stabDownMove = PM_CheckStabDown();
			if (stabDownMove != LS_NONE)
			{
				return stabDownMove;
			}
		}
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			&& dot > 0.65f
			&& enemy_dist <= 64 && SHR_PM_ENEMY->client
			&& (enemy_z_diff <= 20 || SHR_PM_LIES(SHR_PM_ENEMY) || PM_CrouchAnim(
				SHR_PM_ENEMY->client->ps.legsAnim)))
		{
			//swing down at them
			return LS_A_T2B;
		}
		if (allow_fb)
		{
			//directly in front anim allowed
			if (!(SHR_PM_SABER(0).saberFlags & SFL_NO_BACK_ATTACK)
				&& (!SHR_PM_DUALSABERS || !(SHR_PM_SABER(1).saberFlags & SFL_NO_BACK_ATTACK)))
			{
				//okay to do backstabs with this saber
				if (enemy_dist > 200 || SHR_PM_ENEMY->health <= 0)
				{
					//hmm, look in back for an enemy
					if (SHR_PM_IS_AI)
					{
						//player should never do this automatically
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//only when on ground
							if (SHR_PM_GENT && SHR_PM_CLIENT && SHR_PM_NPC && SHR_PM_RANK >= RANK_LT_JG &&
								SHR_PM_irand(0, SHR_PM_RANK) > RANK_ENSIGN)
							{
								//only fencers and higher can do this, higher rank does it more
								if (PM_CheckEnemyInBack(100))
								{
									return PM_PickBackStab();
								}
							}
						}
					}
				}
			}
			//this is the default only if they're *right* in front...
			if (SHR_PM_IS_AI
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				SHR_PM_SPECIALVIEW)
			{
				//NPC or player not in 1st person
				if (PM_CheckFlipOverAttackMove(qtrue))
				{
					//enemy must be close and in front
					return PM_SaberFlipOverAttackMove();
				}
			}
			if (PM_CheckLungeAttackMove())
			{
				//NPC
				auto_move = PM_SaberLungeAttackMove(qtrue);
			}
			else
			{
				auto_move = LS_A_T2B;
			}
		}
		else
		{
			//pick a random one
			if (SHR_PM_irand(0, 1))
			{
				auto_move = LS_A_TR2BL;
			}
			else
			{
				auto_move = LS_A_TL2BR;
			}
		}
		const float dot_r = DotProduct(enemy_dir, face_right);
		if (dot_r > 0.35)
		{
			//enemy is to far right
			auto_move = LS_A_L2R;
		}
		else if (dot_r < -0.35)
		{
			//far left
			auto_move = LS_A_R2L;
		}
		else if (dot_r > 0.15)
		{
			//enemy is to near right
			auto_move = LS_A_TR2BL;
		}
		else if (dot_r < -0.15)
		{
			//near left
			auto_move = LS_A_TL2BR;
		}
		if (DotProduct(enemy_dir, face_up) > 0.5)
		{
			//enemy is above me
			if (auto_move == LS_A_TR2BL)
			{
				auto_move = LS_A_BL2TR;
			}
			else if (auto_move == LS_A_TL2BR)
			{
				auto_move = LS_A_BR2TL;
			}
		}
	}
	else if (allow_fb)
	{
		//back attack allowed
		if (!(SHR_PM_SABER(0).saberFlags & SFL_NO_BACK_ATTACK)
			&& (!SHR_PM_DUALSABERS || !(SHR_PM_SABER(1).saberFlags & SFL_NO_BACK_ATTACK)))
		{
			//okay to do backstabs with this saber
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
			{
				//only when on ground
				if (!SHR_PM_ENEMY->client || SHR_PM_ENEMY->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//enemy not a client or is a client and on ground
					if (dot < -0.75f
						&& enemy_dist < 128
						&& (pm->ps->SHR_saberAnimLevel == SS_FAST || pm->ps->SHR_saberAnimLevel == SS_STAFF || SHR_PM_CLIENT
							&& (SHR_PM_IsClass(CLASS_TAVION) || SHR_PM_IsClass(CLASS_YODA)
								|| SHR_PM_IsClass(CLASS_GALEN) || SHR_PM_IsClass(CLASS_ALORA)) && SHR_PM_irand(0, 2)))
					{
						//fast back-stab
						if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
						{
							//can't do it while ducked?
							if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || SHR_PM_NPC && SHR_PM_RANK >= RANK_LT_JG)
							{
								//only fencers and above can do this
								auto_move = LS_A_BACKSTAB;
							}
						}
					}
					else if (pm->ps->SHR_saberAnimLevel != SS_FAST && pm->ps->SHR_saberAnimLevel != SS_STAFF)
					{
						//higher level back spin-attacks
						if (SHR_PM_IS_AI || (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()) && SHR_PM_SPECIALVIEW)
						{
							if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
							{
								auto_move = LS_A_BACK_CR;
							}
							else
							{
								auto_move = LS_A_BACK;
							}
						}
					}
				}
			}
		}
	}
	return auto_move;
}

qboolean PM_InSecondaryStyle(void)
{
	if (SHR_PM_SABER(0).numBlades > 1
		&& SHR_PM_SABER(0).singleBladeStyle
		&& SHR_PM_SABER(0).stylesForbidden & 1 << SHR_PM_SABER(0).singleBladeStyle
		&& pm->ps->SHR_saberAnimLevel == SHR_PM_SABER(0).singleBladeStyle)
	{
		return qtrue;
	}

	if (SHR_PM_DUALSABERS && !SHR_PM_SABER2ON)
	{
		return qtrue;
	}
	return qfalse;
}

saberMoveName_t PM_SaberLungeAttackMove(const qboolean fallback_to_normal_lunge)
{
	vec3_t fwd_angles = SHR_ZERO, jumpFwd = SHR_ZERO;

	if (in_camera)
	{
		return LS_NONE; // don't do this in camera mode
	}

	SHR_PM_Drain(FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
	//see if we have an overridden (or cancelled) lunge move
	if (SHR_PM_SABER(0).lungeAtkMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).lungeAtkMove != LS_NONE)
		{
			return (saberMoveName_t)SHR_PM_SABER(0).lungeAtkMove;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).lungeAtkMove != LS_INVALID)
		{
			if (SHR_PM_SABER(1).lungeAtkMove != LS_NONE)
			{
				return (saberMoveName_t)SHR_PM_SABER(1).lungeAtkMove;
			}
		}
	}
	//no overrides, cancelled?
	if (SHR_PM_SABER(0).lungeAtkMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).lungeAtkMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	//do normal checks
	if (!SHR_PM_DUALSABERS && SHR_PM_IsClass(CLASS_ALORA) && !SHR_PM_irand(0, 3))
	{
		//alora NPC
		return LS_SPINATTACK_ALORA;
	}

	switch (pm->ps->SHR_saberAnimLevel)
	{
	case SS_DUAL:
		SHR_PM_OwnLeap(150, 0);
		return LS_SPINATTACK_DUAL;
		break;
	case SS_STAFF:
		SHR_PM_OwnLeap(150, 0);
		return LS_SPINATTACK;
		break;
	case SS_TAVION:
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwd_angles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		SHR_PM_OwnLeap(150, 0);
		PM_AddEvent(EV_JUMP);

		if (pm->ps->SHR_forcePower < BLOCKPOINTS_KNOCKAWAY)
		{
			return LS_A_LUNGE;
		}
		else
		{
			return LS_PULL_ATTACK_STAB;
		}
		break;
	case SS_FAST:
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwd_angles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		SHR_PM_OwnLeap(150, 0);
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
		break;
	case SS_STRONG:
	case SS_DESANN:
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwd_angles);
			fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwd_angles, jumpFwd, NULL, NULL);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			SHR_PM_OwnLeap(150, 0);
			PM_AddEvent(EV_JUMP);
			return LS_A_JUMP_T__B_;
		}
		break;
	case SS_BLASTER: // SS_BLASTER
		return LS_SPINATTACK;
	default: //normal lunge
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwd_angles);
			fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwd_angles, jumpFwd, NULL, NULL);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			SHR_PM_OwnLeap(150, 0);
			PM_AddEvent(EV_JUMP);
			return LS_A_LUNGE;
		}
		break;
	}
	return LS_NONE;
}

qboolean PM_CheckLungeAttackMove(void)
{
	if (in_camera)
	{
		return qfalse; // don't do this in camera mode
	}
	//check to see if it's cancelled?
	if (SHR_PM_SABER(0).lungeAtkMove == LS_NONE)
	{
		if (SHR_PM_DUALSABERS)
		{
			if (SHR_PM_SABER(1).lungeAtkMove == LS_NONE
				|| SHR_PM_SABER(1).lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).lungeAtkMove == LS_NONE)
		{
			if (SHR_PM_SABER(0).lungeAtkMove == LS_NONE
				|| SHR_PM_SABER(0).lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks
	if (pm->ps->SHR_saberAnimLevel == SS_FAST //fast
		|| pm->ps->SHR_saberAnimLevel == SS_MEDIUM
		|| pm->ps->SHR_saberAnimLevel == SS_STRONG
		|| pm->ps->SHR_saberAnimLevel == SS_DUAL //dual
		|| pm->ps->SHR_saberAnimLevel == SS_STAFF //staff
		|| pm->ps->SHR_saberAnimLevel == SS_DESANN
		|| pm->ps->SHR_saberAnimLevel == SS_BLASTER // SS_BLASTER
		|| pm->ps->SHR_saberAnimLevel == SS_TAVION
		|| SHR_PM_DUALSABERS)
	{
		//alt+back+attack using fast, dual or staff attacks
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove < 0 || pm->ps->pm_flags & PMF_DUCKED)
			{
				//ducking
				if (pm->ps->legsAnim == BOTH_STAND2
					|| pm->ps->legsAnim == BOTH_STAND2_JKA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_PAL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DOOKU
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REY
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_GRIEV
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GALEN
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GON
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REY
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_PAL
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE
					|| (pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_GALEN || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MD)
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_BEN
					|| (pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_GALEN || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_MAUL || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_GRIEV || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_BDROID)
					|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE
					|| (pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GALEN || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_PAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MD)
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DOOKU
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL
					|| SHR_PM_STOODLATELY(500))
				{
					//standing or just stopped standing
					if (SHR_PM_GENT
						&& SHR_PM_NPC //NPC
						&& SHR_PM_RANK >= RANK_LT_JG //high rank
						&& (SHR_PM_RANK == RANK_LT_JG || SHR_PM_irand(-3, SHR_PM_RANK) >= RANK_LT_JG)
						//SHR_PM_irand( 0, SHR_PM_RANK ) >= RANK_LT_JG )
						&& !SHR_PM_irand(0, 3 - SHR_PM_SKILL))
					{
						//only fencer and higher can do this
						if (pm->ps->SHR_saberAnimLevel == SS_DESANN || pm->ps->SHR_saberAnimLevel == SS_BLASTER) // SS_BLASTER
						{
							if (!SHR_PM_irand(0, 4))
							{
								return qtrue;
							}
						}
						else
						{
							return qtrue;
						}
					}
				}
			}
		}
		else
		{
			//player
			if (SHR_PM_TryingLunge()
				&& PM_Can_Do_Kill_Move())
				//have enough force power to pull it off
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

saberMoveName_t PM_SaberJumpForwardAttackMove(void)
{
	//see if we have an overridden (or cancelled) kata move
	if (SHR_PM_SABER(0).jumpAtkFwdMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).jumpAtkFwdMove != LS_NONE)
		{
			return (saberMoveName_t)SHR_PM_SABER(0).jumpAtkFwdMove;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkFwdMove != LS_INVALID)
		{
			if (SHR_PM_SABER(1).jumpAtkFwdMove != LS_NONE)
			{
				return (saberMoveName_t)SHR_PM_SABER(1).jumpAtkFwdMove;
			}
		}
	}
	//no overrides, cancelled?
	if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	if (!SHR_PM_CanLeap())
	{
		return LS_NONE;
	}
	if (pm->ps->SHR_saberAnimLevel == SS_DUAL
		|| pm->ps->SHR_saberAnimLevel == SS_STAFF)
	{
		SHR_PM_OwnCost(FP_GRIP, FATIGUE_JUMPATTACK, LS_NONE);
		pm->cmd.upmove = 0; //no jump just yet

		if (pm->ps->SHR_saberAnimLevel == SS_STAFF)
		{
			if (SHR_PM_irand(0, 1))
			{
				return LS_JUMPATTACK_STAFF_LEFT;
			}
			return LS_JUMPATTACK_STAFF_RIGHT;
		}

		return LS_JUMPATTACK_DUAL;
	}
	vec3_t fwd_angles = SHR_ZERO, jump_fwd = SHR_ZERO;

	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
	AngleVectors(fwd_angles, jump_fwd, NULL, NULL);
	VectorScale(jump_fwd, 200, pm->ps->velocity);
	pm->ps->velocity[2] = 180;
	SHR_PM_OwnLeap(300, 280);
	SHR_PM_SetJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	//FIXME: NPCs yell?
	PM_AddEvent(EV_JUMP);

#ifdef SP_GAME
	if (g_SerenityJediEngineMode->integer == 2 && SHR_PM_OWNPS.SHR_forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
	{
		//short burst
		G_SoundOnEnt(SHR_PM_GENT, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
	}
	else
	{
		//holding it
		G_SoundOnEnt(SHR_PM_GENT, CHAN_BODY, "sound/weapons/force/jump.mp3");
	}
#else
	pm->ps->fd.forceJumpSound = 1;
#endif
	pm->cmd.upmove = 0;
	SHR_PM_Drain(FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	return LS_A_JUMP_T__B_;
}

saberMoveName_t PM_NPC_Force_Leap_Attack(void)
{
	SHR_PM_GetEnemy();
	vec3_t fwd_angles = SHR_ZERO, jump_fwd = SHR_ZERO;

	// ------------------------------------------------------------
	// 1) Check for explicit overrides on the saber(s)
	// ------------------------------------------------------------
	if (SHR_PM_SABER(0).jumpAtkFwdMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).jumpAtkFwdMove != LS_NONE)
		{
			return (saberMoveName_t)SHR_PM_SABER(0).jumpAtkFwdMove;
		}
	}

	if (SHR_PM_DUALSABERS &&
		SHR_PM_SABER(1).jumpAtkFwdMove != LS_INVALID &&
		SHR_PM_SABER(1).jumpAtkFwdMove != LS_NONE)
	{
		return (saberMoveName_t)SHR_PM_SABER(1).jumpAtkFwdMove;
	}

	// No overrides, cancelled?
	if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (SHR_PM_DUALSABERS && SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}

	// Convenience pointer
	SHR_PM_gentity_t* gent = SHR_PM_GENT;
#ifdef SP_GAME
	const qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;
#endif

	// ------------------------------------------------------------
	// 2) Staff / dual styles: special jump attacks without actual jump impulse yet
	// ------------------------------------------------------------
	if (pm->ps->SHR_saberAnimLevel == SS_DUAL || pm->ps->SHR_saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; // no jump impulse yet

		if (pm->ps->SHR_saberAnimLevel == SS_STAFF)
		{
			return SHR_PM_irand(0, 1) ? LS_JUMPATTACK_STAFF_LEFT : LS_JUMPATTACK_STAFF_RIGHT;
		}

		return LS_JUMPATTACK_DUAL;
	}

	// ------------------------------------------------------------
	// 3) Fast / Tavion / Medium styles: full force leap with target-aware Z
	// ------------------------------------------------------------
	if (pm->ps->SHR_saberAnimLevel == SS_FAST ||
		pm->ps->SHR_saberAnimLevel == SS_TAVION ||
		pm->ps->SHR_saberAnimLevel == SS_MEDIUM)
	{
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		AngleVectors(fwd_angles, jump_fwd, NULL, NULL);

		VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
		pm->ps->velocity[2] = 250.0f;

		if (gent && SHR_PM_ENEMY_OF(gent) && SHR_PM_ENEMY_OF(gent)->inuse)
		{
			const float enemyHeight = SHR_PM_ENEMY_OF(gent)->maxs[2] - SHR_PM_ENEMY_OF(gent)->mins[2];
			pm->ps->velocity[2] *= enemyHeight / 64.0f;

			const float z_diff = SHR_PM_ENEMY_OF(gent)->currentOrigin[2] - pm->ps->origin[2];
			pm->ps->velocity[2] += z_diff * 1.5f;

			if (z_diff <= 0.0f && pm->ps->velocity[2] < 200.0f)
				pm->ps->velocity[2] = 200.0f;
			else if (pm->ps->velocity[2] < 50.0f)
				pm->ps->velocity[2] = 50.0f;
			else if (pm->ps->velocity[2] > 400.0f)
				pm->ps->velocity[2] = 400.0f;
		}

		SHR_PM_SetJumpZStart(pm->ps->origin[2]); // no fall damage if landing at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

		PM_AddEvent(EV_JUMP);

#ifdef SP_GAME
		// Play jump sound safely
		if (hasClient)
		{
			if (gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
			{
				G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
			}
			else
			{
				G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
			}
		}
#else
		pm->ps->fd.forceJumpSound = 1;
#endif

		pm->cmd.upmove = 0;

#ifdef SP_GAME
		if (gent)
		{
			gent->angle = pm->ps->viewangles[YAW]; // yaw at jump start
		}
#endif

		if (pm->ps->SHR_saberAnimLevel == SS_MEDIUM)
		{
			return LS_A_FLIP_SLASH;
		}
		else
		{
			return LS_A_FLIP_STAB;
		}
	}

	// ------------------------------------------------------------
	// 4) Other styles: simpler jump attack
	// ------------------------------------------------------------
	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
	AngleVectors(fwd_angles, jump_fwd, NULL, NULL);

	VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
	pm->ps->velocity[2] = 180.0f;

	SHR_PM_SetJumpZStart(pm->ps->origin[2]);
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	PM_AddEvent(EV_JUMP);

#ifdef SP_GAME
	if (hasClient)
	{
		if (gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}
	}
#else
	pm->ps->fd.forceJumpSound = 1;
#endif

	pm->cmd.upmove = 0;
	return LS_A_JUMP_T__B_;
}

#ifdef SP_GAME
constexpr auto SPECIAL_ATTACK_DISTANCE = 128;
#else
int PM_SaberAttackChainAngle(const int move1, const int move2)
{
	if (move1 == -1 || move2 == -1)
	{
		return -1;
	}
	return saber_moveTransitionAngle[saberMoveData[move1].endQuad][saberMoveData[move2].startQuad];
}
#endif

qboolean PM_Can_Do_Kill_Lunge(void)
{
	trace_t tr;
	vec3_t flatAng = { 0 };
	vec3_t fwd = { 0 }, back = { 0 };
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

#ifdef SP_GAME
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	const int clientNum = pm->ps->clientNum;

	// If this is an NPC (entity numbers >= MAX_CLIENTS), check NPC cooldown field.
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];

		if (!ent || !ent->NPC)
		{
			return qfalse;
		}

		// Cooldown
		if (!TIMER_Done(NPC, "noKata"))
		{
			return qfalse;
		}
#else
	if (!pm || !pm->ps)
		return qfalse;

	const int clientNum = pm->ps->clientNum;

	// ---------------------------------------------------------
	// Optional: Player cooldown (MP‑safe)
	// ---------------------------------------------------------
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		if (pm->cmd.serverTime < killLungeCooldownTime[clientNum])
			return qfalse;
#endif
	}

	// ---------------------------------------------------------
	// Build forward vector (flat)
	// ---------------------------------------------------------
	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] + fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] + fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] + fwd[2] * SPECIAL_ATTACK_DISTANCE;

	// ---------------------------------------------------------
	// MP trace signature (no EG2 collision)
	// ---------------------------------------------------------
	SHR_PM_Trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum, MASK_PLAYERSOLID);

	// ---------------------------------------------------------
	// Did we hit a valid player?
	// ---------------------------------------------------------
	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
#ifdef SP_GAME
		// Hit a client — start cooldown for NPCs
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				TIMER_Set(NPC, "noKata", Q_irand(6000, 12000));
			}
#else
		// Start cooldown
		if (clientNum >= 0 && clientNum < MAX_CLIENTS)
		{
			killLungeCooldownTime[clientNum] =
				pm->cmd.serverTime + KILL_LUNGE_COOLDOWN_MS;
#endif
		}

		return qtrue;
		}

	return qfalse;
	}

qboolean PM_Can_Do_Kill_Lunge_back(void)
{
	trace_t tr;
	vec3_t flatAng = { 0 };
#ifdef SP_GAME
	vec3_t fwd = {}, back{};
#else
	vec3_t fwd = { 0 }, back = { 0 };
#endif
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

#ifdef SP_GAME
	if (!pm || !pm->ps)
	{
		return qfalse;
	}
#else
	if (!pm || !pm->ps)
		return qfalse;
#endif

	const int clientNum = pm->ps->clientNum;

#ifdef SP_GAME
	// NPC cooldown check
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];
		if (!ent || !ent->NPC)
		{
			return qfalse;
		}

		// Cooldown
		if (!TIMER_Done(NPC, "noKata"))
		{
			return qfalse;
		}
#else
	// ---------------------------------------------------------
	// Optional: MP cooldown
	// ---------------------------------------------------------
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		if (pm->cmd.serverTime < killLungeBackCooldown[clientNum])
			return qfalse;
#endif
	}

	// ---------------------------------------------------------
	// Build backward direction
	// ---------------------------------------------------------
	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] - fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] - fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] - fwd[2] * SPECIAL_ATTACK_DISTANCE;

	// ---------------------------------------------------------
	// MP trace signature (no EG2 collision)
	// ---------------------------------------------------------
	SHR_PM_Trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum, MASK_PLAYERSOLID);

	// ---------------------------------------------------------
	// Did we hit a valid player behind us?
	// ---------------------------------------------------------
	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
#ifdef SP_GAME
		// Hit a client behind us — start cooldown for NPCs
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				TIMER_Set(NPC, "noKata", Q_irand(6000, 12000));
			}
		}
#else
		// Start cooldown
		if (clientNum >= 0 && clientNum < MAX_CLIENTS)
		{
			killLungeBackCooldown[clientNum] =
				pm->cmd.serverTime + KILL_LUNGE_COOLDOWN_MS;
		}
#endif

		return qtrue;
	}

	return qfalse;
	}

static qboolean PM_CheckJumpForwardAttackMove(void)
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE)
	{
		if (SHR_PM_DUALSABERS)
		{
			if (SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE
				|| SHR_PM_SABER(1).jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE)
		{
			if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE
				|| SHR_PM_SABER(0).jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->cmd.forwardmove > 0 //going forward
		&& pm->ps->SHR_forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->ps->SHR_forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& SHR_PM_GENT && !SHR_PM_WEAPONSLOCKED
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || SHR_PM_SINCEGROUND <= 250)
		//on ground or just jumped (if not player)
		)
	{
		if (pm->ps->SHR_saberAnimLevel == SS_DUAL
			|| pm->ps->SHR_saberAnimLevel == SS_STAFF)
		{
			//dual and staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //jumping NPC
					{
						if (SHR_PM_GENT
							&& SHR_PM_NPC
							&& (SHR_PM_RANK == RANK_CREWMAN || SHR_PM_RANK >= RANK_LT))
						{
							return qtrue;
						}
					}
				}
				else
				{
					//PLAYER
					if (SHR_PM_TryingJumpForward()
						&& SHR_PM_EnoughPower(SABER_ALT_ATTACK_POWER_FB, FATIGUE_JUMPATTACK))
						//have enough power to attack
					{
						return qtrue;
					}
				}
			}
		}
		//check strong
		else if (pm->ps->SHR_saberAnimLevel == SS_STRONG //strong style
			|| pm->ps->SHR_saberAnimLevel == SS_DESANN || pm->ps->SHR_saberAnimLevel == SS_BLASTER) //desann
		{
			if (!SHR_PM_DUALSABERS)
			{
				//strong attack: jump-hack
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //NPC jumping
					{
						if (SHR_PM_GENT
							&& SHR_PM_NPC
							&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
							&& (SHR_PM_RANK == RANK_CREWMAN || SHR_PM_RANK >= RANK_LT))
						{
							//only acrobat or boss and higher can do this
							if (pm->ps->legsAnim == BOTH_STAND2
								|| pm->ps->legsAnim == BOTH_STAND2_JKA
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_PAL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DOOKU
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REY
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_GRIEV
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GALEN
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GON
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REY
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_PAL
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DOOKU
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL
								|| SHR_PM_STOODLATELY(250))
							{
								//standing or just started moving
								if (SHR_PM_CLIENT
									&& (SHR_PM_IsClass(CLASS_DESANN) || SHR_PM_IsClass(CLASS_VADER)))
								{
									if (!SHR_PM_irand(0, 1))
									{
										return qtrue;
									}
								}
								else
								{
									return qtrue;
								}
							}
						}
					}
				}
				else
				{
					//player
					if (SHR_PM_TryingJumpForward()
						&& SHR_PM_EnoughPower(SABER_ALT_ATTACK_POWER_FB, FATIGUE_JUMPATTACK))
					{
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

saberMoveName_t PM_SaberFlipOverAttackMove(void)
{
	SHR_PM_GetEnemy();
	// ------------------------------------------------------------
	// 1) Check for explicit overrides on the saber(s)
	// ------------------------------------------------------------
	if (SHR_PM_SABER(0).jumpAtkFwdMove != LS_INVALID &&
		SHR_PM_SABER(0).jumpAtkFwdMove != LS_NONE)
	{
		return (saberMoveName_t)SHR_PM_SABER(0).jumpAtkFwdMove;
	}

	if (SHR_PM_DUALSABERS &&
		SHR_PM_SABER(1).jumpAtkFwdMove != LS_INVALID &&
		SHR_PM_SABER(1).jumpAtkFwdMove != LS_NONE)
	{
		return (saberMoveName_t)SHR_PM_SABER(1).jumpAtkFwdMove;
	}

	// Cancelled?
	if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE)
		return LS_NONE;

	if (SHR_PM_DUALSABERS && SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE)
		return LS_NONE;

	// ------------------------------------------------------------
	// 2) Kill-move eligibility
	// ------------------------------------------------------------
	if (!PM_Can_Do_Kill_Move())
		return LS_NONE;

	// Convenience pointer
#ifdef SP_GAME
	gentity_t* gent = pm->gent;
	qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;
#endif

	// ------------------------------------------------------------
	// 3) Build jump direction
	// ------------------------------------------------------------
	vec3_t fwd_angles = SHR_ZERO, jump_fwd = SHR_ZERO;

	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;

	AngleVectors(fwd_angles, jump_fwd, NULL, NULL);

	VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
	pm->ps->velocity[2] = 250.0f;

	// ------------------------------------------------------------
	// 4) Adjust jump height based on enemy height and Z difference
	// ------------------------------------------------------------
	if (SHR_PM_GENT && SHR_PM_ENEMY && SHR_PM_ENEMY->inuse)
	{
		const float enemyHeight = SHR_PM_ENEMY->maxs[2] - SHR_PM_ENEMY->mins[2];
		pm->ps->velocity[2] *= enemyHeight / 64.0f;

		const float z_diff = SHR_PM_ENEMY->currentOrigin[2] - pm->ps->origin[2];
		pm->ps->velocity[2] += z_diff * 1.5f;

		// Clamp
		if (z_diff <= 0.0f && pm->ps->velocity[2] < 200.0f)
			pm->ps->velocity[2] = 200.0f;
		else if (pm->ps->velocity[2] < 50.0f)
			pm->ps->velocity[2] = 50.0f;
		else if (pm->ps->velocity[2] > 400.0f)
			pm->ps->velocity[2] = 400.0f;
	}

	// ------------------------------------------------------------
	// 5) Apply jump flags and event
	// ------------------------------------------------------------
	SHR_PM_SetJumpZStart(pm->ps->origin[2]);
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
	SHR_PM_OwnLeap(pm->ps->SHR_saberAnimLevel == SS_MEDIUM ? 150 : 200, 400);

	PM_AddEvent(EV_JUMP);

	// ------------------------------------------------------------
	// 6) Play jump sound safely
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (hasClient)
	{
		if (g_SerenityJediEngineMode->integer == 2 &&
			gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}
	}
#else
	pm->ps->fd.forceJumpSound = 1;
#endif

	pm->cmd.upmove = 0;

	// ------------------------------------------------------------
	// 7) Store starting yaw safely
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (gent)
	{
		gent->angle = pm->ps->viewangles[YAW];
	}
#endif

	// ------------------------------------------------------------
	// 8) Drain force power safely
	// ------------------------------------------------------------
#ifdef SP_GAME
	if (gent)
	{
		WP_ForcePowerDrain(gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
	}
#else
	SHR_PM_Drain(FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
#endif

	// ------------------------------------------------------------
	// 9) Choose attack animation
	// ------------------------------------------------------------
	if (pm->ps->SHR_saberAnimLevel == SS_FAST || pm->ps->SHR_saberAnimLevel == SS_TAVION)
	{
		return LS_A_FLIP_STAB;
	}

	return LS_A_FLIP_SLASH;
}

qboolean PM_CheckFlipOverAttackMove(const qboolean check_enemy)
{
	SHR_PM_GetEnemy();
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}
	//check to see if it's cancelled?
	if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE)
	{
		if (SHR_PM_DUALSABERS)
		{
			if (SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE
				|| SHR_PM_SABER(1).jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkFwdMove == LS_NONE)
		{
			if (SHR_PM_SABER(0).jumpAtkFwdMove == LS_NONE
				|| SHR_PM_SABER(0).jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if ((pm->ps->SHR_saberAnimLevel == SS_MEDIUM //medium
		|| pm->ps->SHR_saberAnimLevel == SS_FAST
		|| pm->ps->SHR_saberAnimLevel == SS_TAVION) //tavion
		&& pm->ps->SHR_forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& !SHR_PM_WEAPONSLOCKED
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || SHR_PM_SINCEGROUND <= 250))	//on ground or just jumped
	{
		qboolean try_move = qfalse;
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove > 0 //want to jump
				|| pm->ps->pm_flags & PMF_JUMPING) //jumping
			{
				//flip over-forward down-attack
				if (SHR_PM_NPC
					&& (SHR_PM_RANK == RANK_CREWMAN || SHR_PM_RANK >= RANK_LT)
					&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
					&& !SHR_PM_irand(0, 2)) //NPC who can do this, 33% chance
				{
					//only player or acrobat or boss and higher can do this
					try_move = qtrue;
				}
			}
		}
		else
		{
			//player
			if (SHR_PM_TryingJumpForward()
				&& SHR_PM_EnoughPower(SABER_ALT_ATTACK_POWER_FB, FATIGUE_JUMPATTACK)) //have enough power
			{
				if (!pm->cmd.rightmove)
				{
					if (pm->ps->legsAnim == BOTH_JUMP1
						|| pm->ps->legsAnim == BOTH_JUMP1_ANI
						|| pm->ps->legsAnim == BOTH_JUMP1_YODA
						|| pm->ps->legsAnim == BOTH_JUMP1_VADER
						|| pm->ps->legsAnim == BOTH_JUMP1_GALEN
						|| pm->ps->legsAnim == BOTH_JUMP1_MAUL
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1_JKA
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1_PAL
						|| pm->ps->legsAnim == BOTH_INAIR1
						|| pm->ps->legsAnim == BOTH_INAIR1_ANI
						|| pm->ps->legsAnim == BOTH_INAIR1_YODA
						|| pm->ps->legsAnim == BOTH_INAIR1_VADER
						|| pm->ps->legsAnim == BOTH_INAIR1_GALEN
						|| pm->ps->legsAnim == BOTH_INAIR1_MAUL
						|| pm->ps->legsAnim == BOTH_FORCEINAIR1
						|| (pm->ps->legsAnim == BOTH_GRAPPLE_PULL || pm->ps->legsAnim == BOTH_GRAPPLE_PULL_GALEN))
					{
						//in a non-flip forward jump
						try_move = qtrue;
					}
				}
			}
		}

		if (try_move)
		{
			if (!check_enemy)
			{
				//based just on command input
				return qtrue;
			}
			//based on presence of enemy
			if (SHR_PM_ENEMY) //have an enemy
			{
				vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
				if (SHR_PM_ENEMY->health > 0
					&& pm->ps->SHR_forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
					&& SHR_PM_ENEMY->maxs[2] > 12
					&& (!SHR_PM_ENEMY->client || !SHR_PM_LIES(SHR_PM_ENEMY))
					&& DistanceSquared(SHR_PM_ORIGIN, SHR_PM_ENEMY->currentOrigin) < 10000
					&& SHR_PM_InFront(SHR_PM_ENEMY->currentOrigin, SHR_PM_ORIGIN, fwd_angles, 0.3f))
				{
					//enemy must be alive, not low to ground, close and in front
					return qtrue;
				}
			}
			return qfalse;
		}
	}
	return qfalse;
}

static qboolean PM_SmartDFAOn(void)
{
#ifdef SP_GAME
	if (!g_saberAIDFA || !g_saberAIDFA->integer)
	{
		return qfalse;
	}
	if (g_SerenityJediEngineMode->integer != 2)
	{//MD 9: Serenity mode 2 only
		return qfalse;
	}
	return qtrue;
#elif defined(_CGAME)
	return qfalse; // (bots and NPCs are moved by the server)
#else
	return Jedi_SmartDFAOn();
#endif
}

// may this NPC take a DFA from the old random paths? With g_saberAIDFA on, only while the AI wants one.
qboolean PM_NPCRandomDFAAllowed(void)
{
	if (!PM_SmartDFAOn() || !SHR_PM_GENT)
	{
		return qtrue;
	}
	return SHR_PM_DFAWanted();
}

// the DFA for the NPC's style when the AI committed to one, else LS_NONE: strong / desann / blaster leap into the
// overhead slash (LS_A_JUMP_T__B_, LS_A_JUMP_PALP_ for yoda / palpatine sabers), medium flip slash, fast / tavion
// flip stab (PM_SaberFlipOverAttackMove). Both set their own jump.
saberMoveName_t PM_NPCSmartDFAMove(void)
{
	if (!PM_SmartDFAOn()
		|| SHR_PM_IS_HUMAN
		|| !SHR_PM_GENT || !SHR_PM_CLIENT || !SHR_PM_DFAWanted()
		|| SHR_PM_DUALSABERS
		|| pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		return LS_NONE;
	}

	saberMoveName_t move = LS_NONE;

	switch (pm->ps->SHR_saberAnimLevel)
	{
	case SS_STRONG:
	case SS_DESANN:
	case SS_BLASTER:
		move = PM_SaberJumpForwardAttackMove();
		break;
	case SS_MEDIUM:
	case SS_FAST:
	case SS_TAVION:
		move = PM_SaberFlipOverAttackMove();
		break;
	default:
		break;
	}

	return move;
}

saberMoveName_t PM_SaberBackflipAttackMove(void)
{
	//see if we have an overridden (or cancelled) kata move
	if (SHR_PM_SABER(0).jumpAtkBackMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).jumpAtkBackMove != LS_NONE)
		{
			return (saberMoveName_t)SHR_PM_SABER(0).jumpAtkBackMove;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkBackMove != LS_INVALID)
		{
			if (SHR_PM_SABER(1).jumpAtkBackMove != LS_NONE)
			{
				return (saberMoveName_t)SHR_PM_SABER(1).jumpAtkBackMove;
			}
		}
	}
	//no overrides, cancelled?
	if (SHR_PM_SABER(0).jumpAtkBackMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkBackMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	pm->cmd.upmove = 0; //no jump just yet
#ifndef SP_GAME
	if (!bg_spMoves && pm->ps->clientNum < MAX_CLIENTS)
	{
		pm->cmd.upmove = 127;
		pm->ps->velocity[2] = 500; // MP's own, higher than SP's
	}
#endif
	return LS_A_BACKFLIP_ATK;
}

qboolean PM_CheckBackflipAttackMove(void)
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (SHR_PM_SABER(0).jumpAtkBackMove == LS_NONE)
	{
		if (SHR_PM_DUALSABERS)
		{
			if (SHR_PM_SABER(1).jumpAtkBackMove == LS_NONE
				|| SHR_PM_SABER(1).jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (SHR_PM_DUALSABERS)
	{
		if (SHR_PM_SABER(1).jumpAtkBackMove == LS_NONE)
		{
			if (SHR_PM_SABER(0).jumpAtkBackMove == LS_NONE
				|| SHR_PM_SABER(0).jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->ps->SHR_forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& pm->ps->SHR_forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& SHR_PM_GENT && !SHR_PM_WEAPONSLOCKED
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || SHR_PM_SINCEGROUND <= 250))
		//on ground or just jumped (if not player)
	{
		if (pm->cmd.forwardmove < 0 //moving backwards
			&& pm->ps->SHR_saberAnimLevel == SS_STAFF //using staff
			&& (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING)) //jumping
		{
			//jumping backwards and using staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				//not already attacking
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (SHR_PM_GENT
						&& SHR_PM_NPC
						&& (SHR_PM_RANK == RANK_CREWMAN || SHR_PM_RANK >= RANK_LT))
					{
						//acrobat or boss and higher can do this
						return qtrue;
					}
				}
				else
				{
					//player
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}

#ifdef SP_GAME
extern qboolean WP_ForceThrowable(gentity_t * ent, const gentity_t * forward_ent, const gentity_t * self, qboolean pull,
	float cone,
	float radius, vec3_t forward);

saberMoveName_t PM_CheckPullAttack()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return LS_NONE;
	}

	if (pm->ps->saber[0].saberFlags & SFL_NO_PULL_ATTACK)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_PULL_ATTACK)
	{
		return LS_NONE;
	}

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;
	if ((pm->ps->saberMove == LS_READY || PM_SaberInReturn(pm->ps->saberMove) || PM_SaberInReflect(pm->ps->saberMove))
		//ready
		&& pm->ps->saberAnimLevel >= SS_FAST //single saber styles - FIXME: Tavion?
		&& pm->ps->saberAnimLevel <= SS_STRONG //single saber styles - FIXME: Tavion?
		&& G_TryingPullAttack(pm->gent, &pm->cmd, qfalse)
		&& pm->cmd.buttons & BUTTON_ATTACK //attacking
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER, qfalse, isPlayer))
	{
		//FIXME: some NPC logic to do this?
		qboolean doMove = g_saberNewControlScheme->integer ? qtrue : qfalse;
		//in new control scheme, can always do this, even if there's no-one to do it to
		if (g_saberNewControlScheme->integer
			|| g_crosshairEntNum < ENTITYNUM_WORLD) //in old control scheme, there has to be someone there
		{
			saberMoveName_t pullAttackMove = LS_NONE;
			if (pm->ps->saberAnimLevel == SS_FAST)
			{
				pullAttackMove = LS_PULL_ATTACK_STAB;
			}
			else
			{
				pullAttackMove = LS_PULL_ATTACK_SWING;
			}

			if (g_crosshairEntNum < ENTITYNUM_WORLD && pm->gent && pm->gent->client)
			{
				gentity_t* targ_ent = &g_entities[g_crosshairEntNum];
				if (targ_ent->client
					&& targ_ent->health > 0
					//FIXME: check other things like in knockdown, saberlock, uninterpretable anims, etc.
					&& !PM_InOnGroundAnim(&targ_ent->client->ps)
					&& !PM_LockedAnim(targ_ent->client->ps.legsAnim)
					&& !PM_SuperBreakLoseAnim(targ_ent->client->ps.legsAnim)
					&& !PM_SuperBreakWinAnim(targ_ent->client->ps.legsAnim)
					&& targ_ent->client->ps.saberLockTime <= 0
					&& WP_ForceThrowable(targ_ent, targ_ent, pm->gent, qtrue, 1.0f, 0.0f, nullptr))
				{
					if (!g_saberNewControlScheme->integer)
					{
						//in old control scheme, make sure they're close or far enough away for the move we'll be doing
						const float targ_dist = Distance(targ_ent->currentOrigin, pm->ps->origin);
						if (pullAttackMove == LS_PULL_ATTACK_STAB)
						{
							//must be closer than 512
							if (targ_dist > 384.0f)
							{
								return LS_NONE;
							}
						}
						else //if ( pullAttackMove == LS_PULL_ATTACK_SWING )
						{
							//must be farther than 256
							if (targ_dist > 512.0f)
							{
								return LS_NONE;
							}
							if (targ_dist < 192.0f)
							{
								return LS_NONE;
							}
						}
					}

					vec3_t targ_angles = { 0, targ_ent->client->ps.viewangles[YAW], 0 };
					if (InFront(pm->ps->origin, targ_ent->currentOrigin, targ_angles))
					{
						NPC_SetAnim(targ_ent, SETANIM_BOTH, BOTH_PULLED_INAIR_F, SETANIM_FLAG_OVERRIDE,
							SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(targ_ent, SETANIM_BOTH, BOTH_PULLED_INAIR_B, SETANIM_FLAG_OVERRIDE,
							SETANIM_FLAG_HOLD);
					}
					//hold the anim until I'm with done pull anim
					targ_ent->client->ps.legsAnimTimer = targ_ent->client->ps.torsoAnimTimer = PM_AnimLength(
						pm->gent->client->clientInfo.animFileIndex,
						static_cast<animNumber_t>(saberMoveData[pullAttackMove].animToUse));
					//set pullAttackTime
					pm->gent->client->ps.pullAttackTime = targ_ent->client->ps.pullAttackTime = level.time + targ_ent->
						client->ps.legsAnimTimer;
					//make us know about each other
					pm->gent->client->ps.pullAttackEntNum = g_crosshairEntNum;
					targ_ent->client->ps.pullAttackEntNum = pm->ps->clientNum;
					//do effect and sound on me
					pm->ps->powerups[PW_FORCE_PUSH] = level.time + 1000;
					if (pm->gent)
					{
						G_Sound(pm->gent, G_SoundIndex("sound/weapons/force/pull.wav"));
					}
					doMove = qtrue;
				}
			}
			if (doMove)
			{
				if (pm->gent)
				{
					G_DrainPowerForSpecialMove(pm->gent, FP_PULL, SABER_ALT_ATTACK_POWER);
				}
				return pullAttackMove;
			}
		}
	}
	return LS_NONE;
}
#endif

static saberMoveName_t PM_CheckPlayerAttackFromParry(const int curmove)
{
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		if (curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
		{
			//in a parry
			switch (saberMoveData[curmove].endQuad)
			{
			case Q_T:
				return LS_A_T2B;
			case Q_TR:
				return LS_A_TR2BL;
			case Q_TL:
				return LS_A_TL2BR;
			case Q_BR:
				return LS_A_BR2TL;
			case Q_BL:
				return LS_A_BL2TR;
			default:;
				//shouldn't be a parry that ends at L, R or B
			}
		}
	}
	return LS_NONE;
}

saberMoveName_t PM_SaberAttackForMovement(const int forwardmove, const int rightmove, const int curmove)
{
	SHR_PM_GetEnemy();
	qboolean no_specials = qfalse;
	saberMoveName_t newmove = LS_NONE;

	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		no_specials = qtrue;
	}

	saberMoveName_t overrideJumpRightAttackMove = LS_INVALID;
	if (SHR_PM_SABER(0).jumpAtkRightMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).jumpAtkRightMove != LS_NONE)
		{
			//actually overriding
			overrideJumpRightAttackMove = (saberMoveName_t)SHR_PM_SABER(0).jumpAtkRightMove;
		}
		else if (SHR_PM_DUALSABERS
			&& SHR_PM_SABER(1).jumpAtkRightMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			overrideJumpRightAttackMove = (saberMoveName_t)SHR_PM_SABER(1).jumpAtkRightMove;
		}
		else
		{
			//nope, just cancel it
			overrideJumpRightAttackMove = LS_NONE;
		}
	}
	else if (SHR_PM_DUALSABERS
		&& SHR_PM_SABER(1).jumpAtkRightMove != LS_INVALID)
	{
		//first saber not overridden, check second
		overrideJumpRightAttackMove = (saberMoveName_t)SHR_PM_SABER(1).jumpAtkRightMove;
	}

	saberMoveName_t overrideJumpLeftAttackMove = LS_INVALID;
	if (SHR_PM_SABER(0).jumpAtkLeftMove != LS_INVALID)
	{
		if (SHR_PM_SABER(0).jumpAtkLeftMove != LS_NONE)
		{
			//actually overriding
			overrideJumpLeftAttackMove = (saberMoveName_t)SHR_PM_SABER(0).jumpAtkLeftMove;
		}
		else if (SHR_PM_DUALSABERS
			&& SHR_PM_SABER(1).jumpAtkLeftMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			overrideJumpLeftAttackMove = (saberMoveName_t)SHR_PM_SABER(1).jumpAtkLeftMove;
		}
		else
		{
			//nope, just cancel it
			overrideJumpLeftAttackMove = LS_NONE;
		}
	}
	else if (SHR_PM_DUALSABERS
		&& SHR_PM_SABER(1).jumpAtkLeftMove != LS_INVALID)
	{
		//first saber not overridden, check second
		overrideJumpLeftAttackMove = (saberMoveName_t)SHR_PM_SABER(1).jumpAtkLeftMove;
	}

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;
	if (rightmove > 0)
	{
		//moving right
		if (!no_specials
			&& overrideJumpRightAttackMove != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || SHR_PM_SINCEGROUND <= 250)
			//on ground or just jumped
			&& pm->cmd.buttons & BUTTON_ATTACK //hitting attack
			&& pm->ps->SHR_forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& SHR_PM_EnoughPowerLR(isPlayer) //have enough power
			&& ((!isPlayer && pm->cmd.upmove > 0) //jumping NPC
				|| (isPlayer && SHR_PM_TryingCartwheel()))) //focus-holding player
		{
			//cartwheel right
			vec3_t right = SHR_ZERO;
			const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
			if (SHR_PM_GENT)
			{
				SHR_PM_DrainSpecial(FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;
			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->SHR_saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwd_angles, NULL, right, NULL);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
				SHR_PM_OwnLeap(0, 350);
				return LS_BUTTERFLY_RIGHT;
			}
			if (!(SHR_PM_SABER(0).saberFlags & SFL_NO_CARTWHEELS)
				&& (!SHR_PM_DUALSABERS || !(SHR_PM_SABER(1).saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				{
					//in air
					AngleVectors(fwd_angles, NULL, right, NULL);
					pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
					VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
					PM_SetJumped(JUMP_VELOCITY, qtrue);
					SHR_PM_OwnLeap(0, 300);
					return LS_JUMPATTACK_ARIAL_RIGHT;
				}
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_RIGHT
			&& pm->ps->legsAnim != BOTH_ARIAL_RIGHT)
		{
			//not in a cartwheel/arial
#ifdef SP_GAME
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
#endif
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward right = TL2BR slash
				return LS_A_TL2BR;
			}
			if (forwardmove < 0)
			{
				//backward right = BL2TR uppercut
				return LS_A_BL2TR;
			}
			//just right is a left slice
			return LS_A_L2R;
		}
	}
	else if (rightmove < 0)
	{
		//moving left
		if (!no_specials
			&& overrideJumpLeftAttackMove != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || SHR_PM_SINCEGROUND <= 250)
			//on ground or just jumped
			&& pm->cmd.buttons & BUTTON_ATTACK //hitting attack
			&& pm->ps->SHR_forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& SHR_PM_EnoughPowerLR(isPlayer) //have enough power
			&& ((!isPlayer && pm->cmd.upmove > 0) //jumping NPC
				|| (isPlayer && SHR_PM_TryingCartwheel()))) //focus-holding player
		{
			//cartwheel left
			vec3_t right = SHR_ZERO;
			const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
			if (SHR_PM_GENT)
			{
				SHR_PM_DrainSpecial(FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;
			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->SHR_saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwd_angles, NULL, right, NULL);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
				SHR_PM_OwnLeap(0, 250);
				return LS_BUTTERFLY_LEFT;
			}
			if (!(SHR_PM_SABER(0).saberFlags & SFL_NO_CARTWHEELS)
				&& (!SHR_PM_DUALSABERS || !(SHR_PM_SABER(1).saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				{
					AngleVectors(fwd_angles, NULL, right, NULL);
					pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
					VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
					PM_SetJumped(JUMP_VELOCITY, qtrue);
					SHR_PM_OwnLeap(0, 350);
					return LS_JUMPATTACK_CART_LEFT;
				}
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_LEFT
			&& pm->ps->legsAnim != BOTH_ARIAL_LEFT)
		{
			//not in a left cartwheel/arial
#ifdef SP_GAME
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
#endif
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward left = TR2BL slash
				return LS_A_TR2BL;
			}
			if (forwardmove < 0)
			{
				//backward left = BR2TL uppercut
				return LS_A_BR2TL;
			}
			//just left is a right slice
			return LS_A_R2L;
		}
	}
	else
	{
		//not moving left or right
		if (forwardmove > 0)
		{
			//forward= T2B slash
			const saberMoveName_t stab_down_move = no_specials ? LS_NONE : PM_CheckStabDown();
			if (stab_down_move != LS_NONE)
			{
				SHR_PM_OwnCost(FP_GRIP, FATIGUE_GROUNDATTACK, LS_A_T2B);
				return stab_down_move;
			}
			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && SHR_PM_THIRDPERSON) //player in third person, not zoomed in
			{
				//player in thirdperson, not zoomed in
				//flip-over attack logic
				if (!no_specials && PM_CheckFlipOverAttackMove(qfalse))
				{
					//flip over-forward down-attack
					return PM_SaberFlipOverAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
				//jump forward attack logic
				if (!no_specials && PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
			}

			//player NPC with enemy: autoMove logic
			if (SHR_PM_GENT
				&& SHR_PM_ENEMY
				&& SHR_PM_ENEMY->client)
			{
				//I have an active enemy
				if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
				{
					//a player who is running at an enemy
					//if the enemy is not a jedi, don't use top-down, pick a diagonal or side attack
					if (SHR_PM_ENEMY->s.weapon != WP_SABER
						&& SHR_PM_ENEMY->client->NPC_class != CLASS_REMOTE //too small to do auto-aiming accurately
						&& SHR_PM_ENEMY->client->NPC_class != CLASS_SEEKER //too small to do auto-aiming accurately
						&& SHR_PM_ENEMY->client->NPC_class != CLASS_GONK //too short to do auto-aiming accurately
						&& SHR_PM_ENEMY->client->NPC_class != CLASS_HOWLER //too short to do auto-aiming accurately
#ifdef SP_GAME
						&& g_saberAutoAim->integer
#endif
						)
					{
						const saberMoveName_t auto_move = PM_AttackForEnemyPos(
							qfalse,
							(qboolean)(pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()));
						if (auto_move != LS_INVALID)
						{
							return auto_move;
						}
					}
				}

				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
				{
					//NPC
					if (PM_CheckFlipOverAttackMove(qtrue))
					{
						return PM_SaberFlipOverAttackMove();
					}
				}
			}

			//Regular NPCs
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
			{
				//NPC or player in third person, not zoomed in
				//fwd jump attack logic
				if (PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
			}

#ifdef SP_GAME
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
#endif

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			return LS_A_T2B;
		}
		if (forwardmove < 0)
		{
			//backward= T2B slash//B2T uppercut?
#ifdef SP_GAME
			if (g_saberNewControlScheme->integer)
			{
				const saberMoveName_t pull_atk = PM_CheckPullAttack();
				if (pull_atk != LS_NONE)
				{
					return pull_atk;
				}
			}
#endif

#ifdef SP_GAME
			if (g_saberNewControlScheme->integer
				&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
				&& pm->cmd.buttons & BUTTON_FORCE_FOCUS) //Holding focus, trying special backwards attacks
			{
				//player lunge attack logic
				if ((SHR_PM_DUALSABERS //or dual
					|| pm->ps->SHR_saberAnimLevel == SS_STAFF) //or staff
					&& SHR_PM_EnoughPower(SABER_ALT_ATTACK_POWER_FB, FATIGUE_JUMPATTACK))
					//have enough force power to pull it off
				{
					//alt+back+attack using fast, dual or staff attacks
					PM_SaberLungeAttackMove(qfalse);
				}
			}
			else
#endif
				if (SHR_PM_IS_AI //NPC
					|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && SHR_PM_THIRDPERSON) //player in third person, not zooomed
				{
					//NPC or player in third person, not zoomed
					if (PM_CheckBackflipAttackMove())
					{
						return PM_SaberBackflipAttackMove(); //backflip attack
					}
#ifdef SP_GAME
					if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
					{
						//player
						if (G_TryingSpecial(&pm->cmd)) //Holding focus
						{
							//if no special worked, do nothing
							return LS_NONE;
						}
					}
#endif
					//check backstabs
					if (!(SHR_PM_SABER(0).saberFlags & SFL_NO_BACK_ATTACK)
						&& (!SHR_PM_DUALSABERS || !(SHR_PM_SABER(1).saberFlags & SFL_NO_BACK_ATTACK)))
					{
						//okay to do backstabs with this saber
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//only when on ground
							if (SHR_PM_GENT && SHR_PM_ENEMY)
							{
								//FIXME: or just trace for a valid enemy standing behind me?  And no enemy in front?
								vec3_t enemy_dir = SHR_ZERO, face_fwd = SHR_ZERO;
								const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
								AngleVectors(facing_angles, face_fwd, NULL, NULL);
								VectorSubtract(SHR_PM_ENEMY->currentOrigin, pm->ps->origin, enemy_dir);
								const float dot = DotProduct(enemy_dir, face_fwd);
								if (dot < 0)
								{
									//enemy is behind me
									if (dot < -0.75f
										&& DistanceSquared(SHR_PM_ORIGIN, SHR_PM_ENEMY->currentOrigin) < 16384
										//128 squared
										&& (pm->ps->SHR_saberAnimLevel == SS_FAST || pm->ps->SHR_saberAnimLevel == SS_STAFF || SHR_PM_CLIENT && (SHR_PM_IsClass(CLASS_TAVION) || SHR_PM_IsClass(CLASS_ALORA)) && SHR_PM_irand(0, 1)))
									{
										//fast attacks and Tavion
										if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
										{
											//can't do it while ducked?
											if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || SHR_PM_NPC
												&& SHR_PM_RANK >= RANK_LT_JG)
											{
												//only fencers and above can do this
												return LS_A_BACKSTAB;
											}
										}
									}
									else if (pm->ps->SHR_saberAnimLevel != SS_FAST && pm->ps->SHR_saberAnimLevel != SS_STAFF)
									{
										//medium and higher attacks
										if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
										{
											return LS_A_BACK_CR;
										}
										return LS_A_BACK;
									}
								}
								else
								{
									//enemy in front
									const float enemy_dist_sq = DistanceSquared(
										SHR_PM_ORIGIN, SHR_PM_ENEMY->currentOrigin);
									if ((pm->ps->SHR_saberAnimLevel == FORCE_LEVEL_1 ||
										pm->ps->SHR_saberAnimLevel == SS_STAFF ||
										SHR_PM_IsClass(CLASS_TAVION) ||
										SHR_PM_IsClass(CLASS_ALORA) ||
										SHR_PM_IsClass(CLASS_VADER) ||
										SHR_PM_IsClass(CLASS_DESANN) && !SHR_PM_irand(0, 3)) &&
										enemy_dist_sq > 16384 ||
										SHR_PM_ENEMY->health <= 0) //128 squared
									{
										//my enemy is pretty far in front of me and I'm using fast attacks
										if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
											SHR_PM_GENT && SHR_PM_CLIENT && SHR_PM_NPC && SHR_PM_RANK >=
											RANK_LT_JG && SHR_PM_irand(0, SHR_PM_RANK) > RANK_ENSIGN)
										{
											//only fencers and higher can do this, higher rank does it more
											if (PM_CheckEnemyInBack(128))
											{
												return PM_PickBackStab();
											}
										}
									}
									else if ((pm->ps->SHR_saberAnimLevel >= FORCE_LEVEL_2
										|| SHR_PM_IsClass(CLASS_DESANN)
										|| SHR_PM_IsClass(CLASS_VADER))
										&& enemy_dist_sq > 40000 || SHR_PM_ENEMY->health <= 0) //200 squared
									{
										//enemy is very faw away and I'm using medium/strong attacks
										if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
											SHR_PM_GENT && SHR_PM_CLIENT && SHR_PM_NPC && SHR_PM_RANK >=
											RANK_LT_JG && SHR_PM_irand(0, SHR_PM_RANK) > RANK_ENSIGN)
										{
											//only fencers and higher can do this, higher rank does it more
											if (PM_CheckEnemyInBack(164))
											{
												return PM_PickBackStab();
											}
										}
									}
								}
							}
							else
							{
								//no current enemy
								if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && SHR_PM_GENT && SHR_PM_CLIENT)
								{
									//only player
									if (PM_CheckEnemyInBack(128))
									{
										return PM_PickBackStab();
									}
								}
							}
						}
					}
				}

#ifdef SP_GAME
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
#endif

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks else just swing down
			return LS_A_T2B;
		}
		//not moving in any direction
		if (PM_SaberInParry(curmove) || PM_SaberInBrokenParry(curmove))
		{
			//parries, return to the start position if a direction isn't given.
			newmove = LS_READY;
		}
		else if (PM_SaberInBounce(curmove) || PM_SaberInMassiveBounce(pm->ps->torsoAnim))
		{
			//bounces, parries, etc return to the start position if a direction isn't given.
			if (SHR_PM_IS_AI)
			{
				//use NPC random
				newmove = LS_READY;
			}
			else
			{
				//player uses chain-attack
				newmove = saberMoveData[curmove].chain_attack;
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (PM_SaberInKnockaway(curmove))
		{
			//bounces should go to their default attack if you don't specify a direction but are attacking
			if (SHR_PM_IS_AI && SHR_PM_irand(0, 3))
			{
				//use NPC random
				newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
			}
			else
			{
				if (pm->ps->SHR_saberAnimLevel == SS_FAST || pm->ps->SHR_saberAnimLevel == SS_TAVION)
				{
					//player is in fast attacks, so come right back down from the same spot
					newmove = PM_AttackMoveForQuad(saberMoveData[curmove].endQuad);
				}
				else
				{
					//use a transition to wrap to another attack from a different dir
					newmove = saberMoveData[curmove].chain_attack;
				}
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (curmove == LS_A_FLIP_STAB
			|| curmove == LS_A_FLIP_SLASH
			|| curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
		{
			//Not moving at all, not too busy to attack
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);

			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
#ifdef SP_GAME
			if (pm->ps->clientNum || g_saberAutoAim->integer)
#endif
			{
				//auto-aim
				if (SHR_PM_GENT && SHR_PM_ENEMY)
				{
					//based on enemy position, pick a proper attack
					const saberMoveName_t auto_move = PM_AttackForEnemyPos(
						qtrue, (qboolean)(pm->ps->clientNum >= MAX_CLIENTS));
					if (auto_move != LS_INVALID)
					{
						return auto_move;
					}
				}
				else if (fabs(pm->ps->viewangles[0]) > 30)
				{
					//looking far up or far down uses the top to bottom attack, presuming you want a vertical attack
					return LS_A_T2B;
				}
			}
#ifdef SP_GAME
			else
			{
				//for now, just pick a random attack
				return (saberMoveName_t)SHR_PM_irand(LS_A_TL2BR, LS_A_T2B);
			}
#endif
		}
		else if (curmove == LS_READY)
		{
			return (saberMoveName_t)SHR_PM_irand(LS_A_TL2BR, LS_A_T2B);
		}
	}

	return newmove;
}

#ifdef SP_GAME
extern int PM_ReturnforQuad(int quad);
#endif

saberMoveName_t PM_SaberAnimTransitionMove(const saberMoveName_t curmove, const saberMoveName_t newmove)
{
	int retmove = newmove;

	if (curmove == LS_READY)
	{
		//just standing there
		switch (newmove)
		{
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			//transition is the start
			retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
			break;
		default:
			break;
		}
	}
	else
	{
		switch (newmove)
		{
			//transitioning to ready pose
		case LS_READY:
			switch (curmove)
			{
				//transitioning from an attack
			case LS_A_TL2BR:
			case LS_A_L2R:
			case LS_A_BL2TR:
			case LS_A_BR2TL:
			case LS_A_R2L:
			case LS_A_TR2BL:
			case LS_A_T2B:
				//transition is the return
				retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				break;
			case LS_B1_BR:
			case LS_B1__R:
			case LS_B1_TR:
			case LS_B1_T_:
			case LS_B1_TL:
			case LS_B1__L:
			case LS_B1_BL:
				//transitioning from a parry/reflection/knockaway/broken parry
			case LS_PARRY_UP:
#ifndef SP_GAME
			case LS_PARRY_FRONT:
			case LS_PARRY_WALK:
			case LS_PARRY_WALK_DUAL:
			case LS_PARRY_WALK_STAFF:
#endif
			case LS_PARRY_UR:
			case LS_PARRY_UL:
			case LS_PARRY_LR:
			case LS_PARRY_LL:
#ifdef SP_GAME
			case LS_PARRY_B:
			case LS_REFLECT_UP:
#else
			case LS_REFLECT_UP:
			case LS_REFLECT_FRONT:
#endif
			case LS_REFLECT_UR:
			case LS_REFLECT_UL:
			case LS_REFLECT_LR:
			case LS_REFLECT_LL:
#ifdef SP_GAME
			case LS_REFLECT_B:
			case LS_K1_T_:
			case LS_K1_TR:
			case LS_K1_TR_MD:
			case LS_K1_TR_PB:
			case LS_K1_TL:
			case LS_K1_TL_MD:
			case LS_K1_TL_PB:
#else
			case LS_REFLECT_ATTACK_LEFT:
			case LS_REFLECT_ATTACK_RIGHT:
			case LS_REFLECT_ATTACK_FRONT:
			case LS_BLOCK_FULL_RIGHT:
			case LS_BLOCK_FULL_LEFT:
			case LS_PERFECTBLOCK_RIGHT:
			case LS_PERFECTBLOCK_LEFT:
			case LS_KNOCK_RIGHT:
			case LS_KNOCK_LEFT:
			case LS_K1_T_:
			case LS_K1_TR:
			case LS_K1_TL:
#endif
			case LS_K1_BR:
			case LS_K1_BL:
			case LS_V1_BR:
			case LS_V1__R:
			case LS_V1_TR:
			case LS_V1_T_:
			case LS_V1_TL:
			case LS_V1__L:
			case LS_V1_BL:
			case LS_V1_B_:
			case LS_H1_T_:
			case LS_H1_TR:
			case LS_H1_TL:
			case LS_H1_BR:
			case LS_H1_BL:
				retmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);
				break;
			default:;
			}
			break;
			//transitioning to an attack
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			if (newmove == curmove)
			{
				if (PM_SaberKataDone(curmove, newmove))
				{
					//done with this kata, must return to ready before attack again
					retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				}
				else
				{
					//okay to chain to another attack
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
				}
			}
			else if (saberMoveData[curmove].endQuad == saberMoveData[newmove].startQuad)
			{
				//new move starts from same quadrant
				retmove = newmove;
			}
			else
			{
				switch (curmove)
				{
					//transitioning from an attack
				case LS_A_TL2BR:
				case LS_A_L2R:
				case LS_A_BL2TR:
				case LS_A_BR2TL:
				case LS_A_R2L:
				case LS_A_TR2BL:
				case LS_A_T2B:
				case LS_D1_BR:
				case LS_D1__R:
				case LS_D1_TR:
				case LS_D1_T_:
				case LS_D1_TL:
				case LS_D1__L:
				case LS_D1_BL:
				case LS_D1_B_:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//transitioning from a return
				case LS_R_TL2BR:
				case LS_R_L2R:
				case LS_R_BL2TR:
				case LS_R_BR2TL:
				case LS_R_R2L:
				case LS_R_TR2BL:
				case LS_R_T2B:
					//transition is the start
					retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
					break;
					//transitioning from a bounce
					//bounces should transition to transitions before attacks.
				case LS_B1_BR:
				case LS_B1__R:
				case LS_B1_TR:
				case LS_B1_T_:
				case LS_B1_TL:
				case LS_B1__L:
				case LS_B1_BL:
					//transitioning from a parry/reflection/knockaway/broken parry
				case LS_PARRY_UP:
#ifndef SP_GAME
				case LS_PARRY_FRONT:
				case LS_PARRY_WALK:
				case LS_PARRY_WALK_DUAL:
				case LS_PARRY_WALK_STAFF:
#endif
				case LS_PARRY_UR:
				case LS_PARRY_UL:
				case LS_PARRY_LR:
				case LS_PARRY_LL:
#ifdef SP_GAME
				case LS_PARRY_B:
				case LS_REFLECT_UP:
#else
				case LS_REFLECT_UP:
				case LS_REFLECT_FRONT:
#endif
				case LS_REFLECT_UR:
				case LS_REFLECT_UL:
				case LS_REFLECT_LR:
				case LS_REFLECT_LL:
#ifdef SP_GAME
				case LS_REFLECT_B:
				case LS_K1_T_:
				case LS_K1_TR:
				case LS_K1_TR_MD:
				case LS_K1_TR_PB:
				case LS_K1_TL:
				case LS_K1_TL_MD:
				case LS_K1_TL_PB:
#else
				case LS_REFLECT_ATTACK_LEFT:
				case LS_REFLECT_ATTACK_RIGHT:
				case LS_REFLECT_ATTACK_FRONT:
				case LS_BLOCK_FULL_RIGHT:
				case LS_BLOCK_FULL_LEFT:
				case LS_PERFECTBLOCK_RIGHT:
				case LS_PERFECTBLOCK_LEFT:
				case LS_KNOCK_RIGHT:
				case LS_KNOCK_LEFT:
				case LS_K1_T_:
				case LS_K1_TR:
				case LS_K1_TL:
#endif
				case LS_K1_BR:
				case LS_K1_BL:
				case LS_V1_BR:
				case LS_V1__R:
				case LS_V1_TR:
				case LS_V1_T_:
				case LS_V1_TL:
				case LS_V1__L:
				case LS_V1_BL:
				case LS_V1_B_:
				case LS_H1_T_:
				case LS_H1_TR:
				case LS_H1_TL:
				case LS_H1_BR:
				case LS_H1_BL:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//NB: transitioning from transitions is fine
				default:
					break;
				}
			}
			break;
			//transitioning to any other anim is not supported
		default:
			break;
		}
	}

	if (retmove == LS_NONE)
	{
		return newmove;
	}

#ifdef SP_GAME
	return static_cast<saberMoveName_t>(retmove);
}

/*
-------------------------
PM_LegsAnimForFrame
Returns animNumber for current frame
-------------------------
*/
int PM_LegsAnimForFrame(gentity_t * ent, const int legs_frame)
{
	//Must be a valid client
	if (ent->client == nullptr)
		return -1;

	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return -1;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
	const int gla_index = gi.G2API_GetAnimIndex(&ent->ghoul2[0]) ? 1 : 0; // offset -> GLA slot (item 355)

	for (int animation = 0; animation < BOTH_CIN_1; animation++) //first anim after last legs
	{
		if (animation >= TORSO_DROPWEAP1 && animation < LEGS_TURN1) //first legs only anim
		{
			//not a possible legs anim
			continue;
		}

		if (animations[animation].glaIndex != gla_index)
		{
			continue;
		}

		if (animations[animation].firstFrame > legs_frame)
		{
			//This anim starts after this frame
			continue;
		}

		if (animations[animation].firstFrame + animations[animation].numFrames < legs_frame)
		{
			//This anim ends before this frame
			continue;
		}
		//else, must be in this anim!
		return animation;
	}
	return -1;
}

/*
-------------------------
PM_TorsoAnimForFrame
Returns animNumber for current frame
-------------------------
*/
int PM_TorsoAnimForFrame(gentity_t * ent, const int torso_frame)
{
	//Must be a valid client
	if (ent->client == nullptr)
		return -1;

	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return -1;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
	const int gla_index = gi.G2API_GetAnimIndex(&ent->ghoul2[0]) ? 1 : 0; // offset -> GLA slot (item 355)

	for (int animation = 0; animation < LEGS_TURN1; animation++) //first legs only anim
	{
		if (animations[animation].glaIndex != gla_index)
		{
			continue;
		}

		if (animations[animation].firstFrame > torso_frame)
		{
			//This anim starts after this frame
			continue;
		}

		if (animations[animation].firstFrame + animations[animation].numFrames < torso_frame)
		{
			//This anim ends before this frame
			continue;
		}
		//else, must be in this anim!
		return animation;
	}
	return -1;
}

qboolean PM_FinishedCurrentLegsAnim(gentity_t * self)
{
	int junk = 0;
	float currentFrame = 0.0f, animSpeed = 0.0f;

	if (!self->client)
	{
		return qtrue;
	}

	gi.G2API_GetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone, cg.time ? cg.time : level.time,
		&currentFrame, &junk, &junk, &junk, &animSpeed, nullptr);
	const int cur_frame = floor(currentFrame);

	const int legs_anim = self->client->ps.legsAnim;
	const animation_t* animations = level.knownAnimFileSets[self->client->clientInfo.animFileIndex].animations;

	if (cur_frame >= animations[legs_anim].firstFrame + (animations[legs_anim].numFrames - 2))
	{
		return qtrue;
	}

	return qfalse;
}

/*
-------------------------
PM_HasAnimation
-------------------------
*/

qboolean PM_HasAnimation(const gentity_t * ent, const int animation)
{
	//Must be a valid client
	if (!ent || ent->client == nullptr)
		return qfalse;

	//must be a valid anim number
	if (animation < 0 || animation >= MAX_ANIMATIONS)
	{
		return qfalse;
	}
	//Must have a file index entry
	if (ValidAnimFileIndex(ent->client->clientInfo.animFileIndex) == qfalse)
		return qfalse;

	const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;

	//No frames, no anim
	if (animations[animation].numFrames == 0)
		return qfalse;

	//Has the sequence
	return qtrue;
}

// (DH 2026-12-06) Boba's own flamethrower from Battlefront 2 (ClipTransfer chat), the stretched arm: his class and the
// Mandalorian class (most Boba NPCs, boba_fett_rotj / _esb ...) play it where they played BOTH_FLAMETHROWER; a model
// without the clip keeps BOTH_FLAMETHROWER
int PM_BobaFlameAnim(const gentity_t * ent)
{
	if (ent && ent->client
		&& (ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_MANDALORIAN)
		&& PM_HasAnimation(ent, BOTH_FLAMETHROWER_BOBA))
	{
		return BOTH_FLAMETHROWER_BOBA;
	}
	return BOTH_FLAMETHROWER;
}

int PM_PickAnim(const gentity_t * self, const int min_anim, const int max_anim)
{
	int anim = 0;
	int count = 0;

	if (!self)
	{
		return Q_irand(min_anim, max_anim);
	}

	do
	{
		anim = Q_irand(min_anim, max_anim);
		count++;
	} while (!PM_HasAnimation(self, anim) && count < 1000);

	return anim;
}

/*
-------------------------
PM_AnimLength
-------------------------
*/

int PM_AnimLength(const int index, const animNumber_t anim)
{
	if (!ValidAnimFileIndex(index) || static_cast<int>(anim) < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}

	return level.knownAnimFileSets[index].animations[anim].numFrames * abs(
		level.knownAnimFileSets[index].animations[anim].frameLerp);
}

/*
-------------------------
PM_SetLegsAnimTimer
-------------------------
*/

void PM_SetLegsAnimTimer(gentity_t * ent, int* legs_anim_timer, const int time)
{
	*legs_anim_timer = time;

	if (*legs_anim_timer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*legs_anim_timer = 0;
	}

	if (!*legs_anim_timer && ent && Q3_TaskIDPending(ent, TID_ANIM_LOWER))
	{
		//Waiting for legsAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for top
			Q3_TaskIDComplete(ent, TID_ANIM_LOWER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_LOWER]); //Bottom is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_UPPER))
			{
				//top is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}

/*
-------------------------
PM_SetTorsoAnimTimer
-------------------------
*/

void PM_SetTorsoAnimTimer(gentity_t * ent, int* torso_anim_timer, const int time)
{
	*torso_anim_timer = time;

	if (*torso_anim_timer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*torso_anim_timer = 0;
	}

	if (!*torso_anim_timer && ent && Q3_TaskIDPending(ent, TID_ANIM_UPPER))
	{
		//Waiting for torsoAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for bottom
			Q3_TaskIDComplete(ent, TID_ANIM_UPPER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_UPPER]); //Top is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_LOWER))
			{
				//lower is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}

// What the speed of a swing depends on (PM_SaberStartTransAnim)
#define SWING_CVAR			g_saberAnimSpeed->value
#define SWING_SCALE(num)	gent->client->ps.saber[num].animSpeedScale
#define SWING_TWOSABERS		gent->client->ps.dualSabers
#define SWING_SCEPTER		(gent->client->ps.weapons[WP_SCEPTER] && SWING_TWOSABERS && saberAnimLevel == SS_DUAL && gent->weaponModel[1])
#define SWING_AFTERRAGE		(gent->client->ps.forceRageRecoveryTime > level.time)
#define SWING_NORANK		(gent->NPC && gent->NPC->rank == RANK_CIVILIAN)
// (2026-12-29, Jace) an NPC whose enemy is the player: his swings are 5% slower, against another NPC they are not
#define SWING_VSPLAYER		(gent->NPC && gent->s.number >= MAX_CLIENTS && gent->enemy && !G_ControlledByPlayer(gent) \
	&& (gent->enemy->s.number < MAX_CLIENTS || G_ControlledByPlayer(gent->enemy)))
#define SWING_LONGBLADE		(gent->client && (gent->client->ps.saber[0].type == SABER_LANCE || gent->client->ps.saber[0].type == SABER_TRIDENT))
#define SWING_FLAG(flag)	(g_SerenityJediEngineMode->integer && (fatigued & 1 << (flag)) != 0)
#define SWING_SCRIPTED		(gent->client && gent->client->ps.forceUpperAnimSpeed)
#define SWING_SCRIPTSPEED	gent->client->ps.forceUpperAnimSpeed
#define SWING_YODA			(gent->client && gent->client->NPC_class == CLASS_YODA)

//======================================================================
// PM_SaberStartTransAnim
//
// Applies saber animation speed scaling based on:
// - Saber type (dual, staff, etc.)
// - Fatigue flags
// - Bounce/return/parry states
// - Saber-specific animSpeedScale
// - SJE mode / MD mode / Rage recovery / NPC class
//
// Behaviour preserved exactly except for fixing:
// 1) The invalid bitwise-OR anim exclusion check
// 2) Parentheses around fatigue flag tests
//======================================================================
void PM_SaberStartTransAnim(const int saberAnimLevel,
	const int anim_in,
	float* animSpeed,
	const gentity_t * gent,
	const int fatigued)
{
	// Wall-run (Fallen Order style): the run lasts as long as its animation, so it plays slower and longer (in MP the
	// server timers and every client's playback both come through here, so they stay the same)
	if (anim_in == BOTH_WALL_RUN_LEFT || anim_in == BOTH_WALL_RUN_RIGHT)
	{
		*animSpeed *= WALL_RUN_ANIM_SCALE;
		return;
	}
#else
	return retmove;
}

// Boba's own flamethrower (the stretched arm) for Boba and the Mandalorians; a model without the clip keeps BOTH_FLAMETHROWER
int BG_BobaFlameAnim(const entityState_t * s, const int animIndex)
{
	if ((s->botclass == BCLASS_BOBAFETT || s->botclass == BCLASS_MANDOLORIAN
		|| s->botclass == BCLASS_MANDOLORIAN1 || s->botclass == BCLASS_MANDOLORIAN2
		|| s->NPC_class == CLASS_BOBAFETT || s->NPC_class == CLASS_MANDALORIAN)
		&& BG_HasAnimation(animIndex, BOTH_FLAMETHROWER_BOBA))
	{
		return BOTH_FLAMETHROWER_BOBA;
	}
	return BOTH_FLAMETHROWER;
}

int PM_BobaFlameAnim(void)
{
	return pm_entSelf ? BG_BobaFlameAnim(&pm_entSelf->s, pm_entSelf->localAnimIndex) : BOTH_FLAMETHROWER;
}

int PM_PickAnim(const int self, const int min_anim, const int max_anim)
{
	int anim = 0;
	int count = 0;

	do
	{
		anim = Q_irand(min_anim, max_anim);
		count++;
	} while (!BG_HasAnimation(self, anim) && count < 1000);

	if (count == 1000)
	{
		//guess we just don't have a death anim then.
		return -1;
	}

	return anim;
}

//just use whatever pm->animations is
int PM_AnimLength(const animNumber_t anim)
{
	if (!pm->animations || (int)anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}
	return pm->animations[anim].numFrames * fabs(pm->animations[anim].frameLerp);
}

// What the speed of a swing depends on (PM_SaberStartTransAnim). The server times the swings, every client plays them:
// all of it is in the figure's flags, in his sabers' files or in what is sent of him
#define SWING_CVAR			saberanimscale
#define SWING_SCALE(num)	(saber[num] ? saber[num]->animSpeedScale : 1.0f)
#define SWING_TWOSABERS		saber[1]
#define SWING_SCEPTER		(self->eFlags2 & EF2_SCEPTER && SWING_TWOSABERS && saberAnimLevel == SS_DUAL)
#define SWING_AFTERRAGE		(effectFlags & 1 << PEF_RAGETIRED)
#define SWING_NORANK		(effectFlags & 1 << PEF_NORANK)
#define SWING_VSPLAYER		(effectFlags & 1 << PEF_VSPLAYER)
#define SWING_LONGBLADE		(saber[0] && (saber[0]->type == SABER_LANCE || saber[0]->type == SABER_TRIDENT))
#define SWING_FLAG(flag)	((fatigued & 1 << (flag)) != 0)
#define SWING_SCRIPTED		(scriptSpeed > 0.0f)
#define SWING_SCRIPTSPEED	scriptSpeed
#define SWING_YODA			(self->NPC_class == CLASS_YODA || self->botclass == BCLASS_YODA)

void PM_SaberStartTransAnim(const int clientNum, const int saberAnimLevel, const int weapon, const int anim_in, float* animSpeed, int fatigued, const int effectFlags)
{
#endif
	const int anim = PM_StyleSaberAnimToBase(anim_in, saberAnimLevel); // character overridden anims get the base anim's speed
#ifdef SP_GAME
	// SS_BLASTER (Kyle): its top-to-bottom attack is BOTH_PULL_IMPALE_STAB, which holds the stab pose a long time; it
	// plays faster (item 318). No return: the saber speeds below still apply.
	if (anim == BOTH_PULL_IMPALE_STAB && saberAnimLevel == SS_BLASTER)
	{
#else
	// Wall-run (Fallen Order style): the run lasts as long as its animation, so it plays slower and longer (in MP the
	// server timers and every client's playback both come through here, so they stay the same)
	if (anim == BOTH_WALL_RUN_LEFT || anim == BOTH_WALL_RUN_RIGHT)
	{
		*animSpeed *= WALL_RUN_ANIM_SCALE;
		return;
	}
	// Force long leap: SP starts it under force speed 3 (timescale 0.25) and its PM_SetAnimFinal times the start anim
	// with that speed-up (1 / 0.25), so the leap (held while this anim runs) lasts 2.65 s / 4. In MP always.
	if (anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCEJUMPDASH_START) // the jump dash pose plays as the leap's
	{
		*animSpeed *= LONG_LEAP_START_ANIM_SCALE;
		return;
	}
	// SS_BLASTER (Kyle): its top-to-bottom attack is BOTH_PULL_IMPALE_STAB, which holds the stab pose a long time; it
	// plays faster (item 318). No return: the saber speeds below still apply.
	if (anim == BOTH_PULL_IMPALE_STAB && saberAnimLevel == SS_BLASTER && weapon == WP_SABER)
	{
#endif
		* animSpeed *= SABERBLASTER_IMPALE_STAB_SPEED;
	}
	char buf[128] = { 0 };

	// Read global saber animation speed multiplier
	SHR_Cvar_VariableStringBuffer("g_saberAnimSpeed", buf, sizeof buf);
#ifdef SP_GAME
	const float saberanimscale = atof(buf);

	// Only sabers use this system
	if (!gent || !gent->client || gent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	// Riposte (mode 2, g_saberPerfectParry, 2026-11-09, as SJE): the riposte swing after a perfect parry plays 15%
	// faster (saberRiposteTime < 0 while it runs, set in PM_SetSaberMove). Here, before the cases below that return.
	if (g_SerenityJediEngineMode->integer == 2 && gent->client->ps.saberRiposteTime < 0
		&& -gent->client->ps.saberRiposteTime > level.time && g_saberPerfectParry && g_saberPerfectParry->integer)
	{
#else
	const float saberanimscale = buf[0] && atof(buf) > 0.0f ? atof(buf) : 1.0f;

	// Only sabers use this system
	if (weapon != WP_SABER)
	{
		return;
	}

	// Riposte (g_saberPerfectParry, 2026-11-09): the riposte swing after a perfect parry plays 15% faster
	// (FLAG_RIPOSTE in userInt3 while it runs, set in PM_SetSaberMove; networked, so every client plays it the same)
	if (fatigued & 1 << FLAG_RIPOSTE)
	{
#endif
		* animSpeed *= 1.15f;
	}

#ifndef SP_GAME
	const saberInfo_t* saber[2] = { BG_MySaber(clientNum, 0), BG_MySaber(clientNum, 1) };
	const entityState_t* self = BG_StateOf(clientNum);

	if (bg_spSaber || self->eType == ET_NPC)
	{
		// SP looks for the marks of a tired or blocked fighter in the wrong place (gent->userInt3, they are in ps.userInt3):
		// its swings, bounces and returns never play slower for them (a riposte is faster in SP too)
		fatigued &= 1 << FLAG_RIPOSTE;
	}
	const float scriptSpeed = BG_ScriptTorsoSpeed(clientNum);
#endif

	//======================================================================
	// 1. Base JKA speeds for all modes
	//======================================================================
	if (anim >= BOTH_A1_T__B_ && anim <= BOTH_ROLL_STAB)
	{
		if (SWING_CVAR != 1.0f)
		{
			*animSpeed *= SWING_CVAR;
		}
		else
		{
			// Saber 0
			if (SWING_SCALE(0) != 1.0f)
			{
				*animSpeed *= SWING_SCALE(0);
			}

			// Saber 1 (dual)
			if (SWING_TWOSABERS && SWING_SCALE(1) != 1.0f)
			{
				*animSpeed *= SWING_SCALE(1);
			}
		}
	}

	//======================================================================
	// 1b. An NPC or bot who fights a player: 5% slower swings (not his parries, bounces and kicks)
	//======================================================================
	if (SWING_VSPLAYER && (anim >= BOTH_A1_T__B_ && anim <= BOTH_ROLL_STAB || anim >= BOTH_A7__L__R_GALEN && anim <= BOTH_A7_TR_BL_GALEN
		|| anim >= BOTH_R7__L_S7_GALEN && anim <= BOTH_R7_TR_S7_GALEN || anim >= BOTH_A5__L__R_YODA && anim <= BOTH_T5_TL_BR_YODA)
		&& !(anim >= BOTH_P1_S1_T_ && anim <= BOTH_H7_S7_BR) && !PM_BounceAnim(anim) && !PM_KickingAnim(anim))
	{
		*animSpeed *= SWING_VSPLAYER_SPEED;
	}

	//======================================================================
	// 2. Scepter dual-saber special case
	//======================================================================
	if (SWING_SCEPTER)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR)
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 3. Rage recovery slows animations
	//======================================================================
	if (SWING_AFTERRAGE)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H1_S1_BR)
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 4. Civilian NPCs have slower fast attacks
	//======================================================================
	else if (SWING_NORANK)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_R1_TR_S1)
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
		}
	}

	//======================================================================
	// 5. Lance / Trident saber types slow fast attacks
	//======================================================================
	else if (SWING_LONGBLADE)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_R1_TR_S1)
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
		}
	}

	//======================================================================
	// 6. AMD / MD Mode Saber Speeds
	//======================================================================
	if (SHR_CVAR(g_SaberAttackSpeedMD).integer)
	{
		// Main animation-range block
		if ((anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR) ||
			(anim >= BOTH_T1_BR__R && anim <= BOTH_T1_BL_TL) ||
			(anim >= BOTH_T2_BR__R && anim <= BOTH_T2_BL_TL) ||
			(anim >= BOTH_T3_BR__R && anim <= BOTH_T3_BL_TL) ||
			(anim >= BOTH_T4_BR__R && anim <= BOTH_T4_BL_TL) ||
			(anim >= BOTH_T5_BR__R && anim <= BOTH_T5_BL_TL) ||
			(anim >= BOTH_T6_BR__R && anim <= BOTH_T6_BL_TL) ||
			(anim >= BOTH_T7_BR__R && anim <= BOTH_T7_BL_TL) ||
			(anim >= BOTH_S1_S1_T_ && anim <= BOTH_S1_S1_TR) ||
			(anim >= BOTH_S2_S1_T_ && anim <= BOTH_S2_S1_TR) ||
			(anim >= BOTH_S3_S1_T_ && anim <= BOTH_S3_S1_TR) ||
			(anim >= BOTH_S4_S1_T_ && anim <= BOTH_S4_S1_TR) ||
			(anim >= BOTH_S5_S1_T_ && anim <= BOTH_S5_S1_TR))
		{
			//==============================================================
			// 6A. SJE fatigue chain slowdown
			//==============================================================
			if (SWING_FLAG(FLAG_ATTACKFATIGUE))
			{
				// excludes each anim individually.
				if (anim != BOTH_FORCEWALLRELEASE_FORWARD &&
					anim != BOTH_FORCEWALLRUNFLIP_START &&
					anim != BOTH_FORCEWALLRUNFLIP_END &&
					anim != BOTH_JUMPFLIPSTABDOWN &&
					anim != BOTH_JUMPFLIPSLASHDOWN1 &&
					anim != BOTH_LUNGE2_B__T_)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6B. Fatigue: Slow Bounce
			//==============================================================
			else if (SWING_FLAG(FLAG_SLOWBOUNCE))
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce)
				{
					*animSpeed *= 0.65f;
				}
				else if (isReturn)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6C. Fatigue: Old Slow Bounce
			//==============================================================
			else if (SWING_FLAG(FLAG_OLDSLOWBOUNCE))
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.65f;
				}
			}

			//==============================================================
			// 6D. Fatigue: Parried
			//==============================================================
			else if (SWING_FLAG(FLAG_PARRIED))
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.90f;
				}
			}

			//==============================================================
			// 6E. Fatigue: Blocked
			//==============================================================
			else if (SWING_FLAG(FLAG_BLOCKED))
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6F. Fatigue: Massive Bounce
			//==============================================================
			else if (SWING_FLAG(FLAG_MBLOCKBOUNCE))
			{
				const qboolean isMassive = PM_SaberInMassiveBounce(anim) ? qtrue : qfalse;

				if (isMassive)
				{
					*animSpeed *= 0.55f;
				}
			}

			//==============================================================
			// 6G. Force Upper Anim Speed
			//==============================================================
			else if (SWING_SCRIPTED)
			{
				*animSpeed *= SWING_SCRIPTSPEED;
			}

			//==============================================================
			// 6H. Yoda special case
			//==============================================================
			else if (SWING_YODA)
			{
				*animSpeed *= 1.25f;
			}

			//==============================================================
			// 6I. Saber style scaling
			//==============================================================
			else
			{
				switch (saberAnimLevel)
				{
				case SS_DUAL:
					if (anim >= BOTH_H6_S6_T_ && anim <= BOTH_H6_S6_BR)
					{
						*animSpeed *= 0.6f;
					}
					else
					{
						*animSpeed *= 0.90f;
					}
					break;

				case SS_STAFF:
					if (anim >= BOTH_H7_S7_T_ && anim <= BOTH_H7_S7_BR)
					{
						*animSpeed *= 0.8f;
					}
					else
					{
						*animSpeed *= 0.90f;
					}
					break;

				case SS_FAST:
					*animSpeed *= 1.1f;
					break;
				case SS_BLASTER: // SS_BLASTER: faster saber attacks than SS_FAST (Jace 2026-10-30)
					*animSpeed *= SABERBLASTER_SABER_ANIM_SPEED;
					break;
				case SS_MEDIUM:
					*animSpeed *= saberanimscale;
					break;
				case SS_STRONG:
				case SS_DESANN:
					*animSpeed *= 0.95f;
					break;

				case SS_TAVION:
					*animSpeed *= 0.9f;
					break;

				default:
					*animSpeed *= saberanimscale;
					break;
				}
			}
		}
	}

	//======================================================================
	// 7. Non-MD mode fallback scaling
	//======================================================================
	else
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR)
		{
			if (SWING_SCRIPTED)
			{
				*animSpeed *= SWING_SCRIPTSPEED;
			}
			else
			{
				*animSpeed *= saberanimscale;
			}
		}

		if ((anim >= BOTH_T1_BR__R && anim <= BOTH_T1_BL_TL) ||
			(anim >= BOTH_T3_BR__R && anim <= BOTH_T3_BL_TL) ||
			(anim >= BOTH_T5_BR__R && anim <= BOTH_T5_BL_TL))
		{
			if (saberAnimLevel == FORCE_LEVEL_1 || saberAnimLevel == FORCE_LEVEL_5)
			{
				*animSpeed *= 1.5f;
			}
			else if (saberAnimLevel == FORCE_LEVEL_3)
			{
				*animSpeed *= 0.75f;
			}
		}
	}
	}

#ifdef SP_GAME
float pm_get_time_scale_mod(const gentity_t * gent)
{
	if (g_timescale->value)
	{
		if (!MatrixMode
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_START
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_LAND
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_START
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_LAND)
		{
			if (gent && gent->s.clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && gent->client->ps.
				forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
			if (gent && gent->client && gent->client->ps.forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
		}
	}
	return 1.0f;
}

/*
-------------------------
PM_SetAnimFinal
-------------------------
*/
// The walk/run playback speed follows the measured move speed (g_noFootSlide), which changes a little
// on every pmove. Re-setting the anim for every tiny change restarted it from its current frame with the
// start time rounded to whole milliseconds: at high frame rates (300+ fps, one player pmove every 2-3 ms)
// the player's walk/run anims crawled, jittered or stuck. Only a change of more than 5% re-sets it now.
static bool PM_AnimSpeedUnchanged(const float playing, const float wanted)
{
	if (playing == wanted)
	{
		return true;
	}
	return fabsf(playing - wanted) <= 0.05f * fabsf(wanted);
}

// Dying in water (DH 2026-10-25): BOTH_DEATH19, played 25% slower (PM_SetAnimFinal); the body floats from its frame
// 20 (bg_pmove PM_WaterMove) and ragdolls from its frame 45 (G_RagDoll). Returns how many of its frames have played,
// or -1 when the legs are not in it.
float PM_WaterDeathFrame(const gentity_t * gent)
{
	if (!gent || !gent->client || gent->client->ps.legsAnim != BOTH_DEATH19 || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
		return -1.0f;
	}
	const animation_t& a = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations[BOTH_DEATH19];
	const float msPerFrame = fabsf(a.frameLerp) / 0.75f;
	if (msPerFrame <= 0.0f)
	{
		return -1.0f;
	}
	return (a.numFrames - 1) - gent->client->ps.legsAnimTimer / msPerFrame;
}
// The frame of the first right-foot step event (AEV_FOOTSTEP, right foot) of the legs events of a character's
// animation set within the frames first .. end - 1 of one GLA, or -1
static int PM_RightFootStepFrame(const gentity_t * gent, const int first, const int end, const int gla_index)
{
	const int file_index = gent->client->clientInfo.animFileIndex;
	if (file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return -1;
	}
	const animFileSet_t& set = level.knownAnimFileSets[file_index];
	int best = -1;
	for (int i = 0; i < set.legsAnimEventCount && i < MAX_ANIM_EVENTS; i++)
	{
		const animevent_t& e = set.legsAnimEvents[i];
		if (e.eventType == AEV_FOOTSTEP && e.glaIndex == gla_index && e.keyFrame >= first && e.keyFrame < end
			&& (e.eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_R || e.eventData[AED_FOOTSTEP_TYPE] == FOOTSTEP_HEAVY_R)
			&& (best < 0 || e.keyFrame < best))
		{
			best = e.keyFrame;
		}
	}
	return best;
}

// (MD team) Until when a bone's blend into a new anim runs, per entity (legs = the root bone, torso = lower_lumbar).
// Ghoul2 drops a running blend whenever the anim is set again without BONE_ANIM_BLEND; PM_SetAnimFinal does not set
// the same anim again (a speed change, a frame sync) before this time.
static int pm_legsBlendEnd[MAX_GENTITIES];
static int pm_torsoBlendEnd[MAX_GENTITIES];

// (DH 2026-12-06) whether the blend into the legs' anim still runs: PM_JetPackAnim waits for it before the next
// direction (a new blend dropped the running one - the body jumped back to the full old pose and blended again). A time
// from an earlier level (the array outlives it) is ignored: no blend is longer than 2 s.
qboolean PM_LegsBlendRunning(const gentity_t * ent)
{
	if (!ent || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const int actual_time = cg.time ? cg.time : level.time;
	const int left = pm_legsBlendEnd[ent->s.number] - actual_time;
	return left > 0 && left <= 2000 ? qtrue : qfalse;
}
#else
// Dying in water (DH 2026-10-25): BOTH_DEATH19, played 25% slower (cg_players.c, g_combat.c); the body floats from
// its frame 20 (bg_pmove PM_WaterMove) and ragdolls from its frame 45 (g_active.c, g_client.c BodyFloat). Returns how
// many of its frames have played, or -1 when the legs are not in it.
float PM_WaterDeathFrame(const playerState_t * gent, const animation_t * anims)
{
	if (!gent || !anims || gent->legsAnim != BOTH_DEATH19)
	{
		return -1.0f;
	}
	const float msPerFrame = fabs(anims[BOTH_DEATH19].frameLerp) / 0.75f;
	if (msPerFrame <= 0.0f)
	{
		return -1.0f;
	}
	return (anims[BOTH_DEATH19].numFrames - 1) - gent->legsTimer / msPerFrame;
}
#endif

// (DH 2026-12-06) The Battlefront 2 jetpack flight loops (ClipTransfer chat), per set IDLE FWD BACK LEFT RIGHT. They
// are 80 frames = two leg beats of 40 that start together at frame 0; only the rifle BACK is 46 frames = one beat,
// its frame 43 in step with their frame 0 / 40 (measured beat against beat in the ClipTransfer chat).
qboolean PM_JetpackLoopAnim(const int anim)
{
	return anim >= BOTH_JETPACK_IDLE && anim <= BOTH_JETPACK_PISTOL_RIGHT ? qtrue : qfalse;
}

static float PM_JetpackBeat(const int frames)
{
	return frames >= 60 ? (float)(frames) * 0.5f : (float)(frames);
}

static float PM_JetpackBeatOffset(const int anim, const int frames)
{
	return anim == BOTH_JETPACK_BACK && frames < 60 ? -3.0f : 0.0f;
}

// the frame of the new loop at the same point of the leg beat as the old loop's frame
#ifdef SP_GAME
static float PM_JetpackLoopFrame(const int old_anim, const float old_current, const int old_start, const int old_end,
	const int new_anim, const int new_start, const int new_end)
{
#else
float PM_JetpackLoopFrame(const int old_anim, const float old_current, const int old_start, const int old_end,
	const int new_anim, const int new_start, const int new_end)
{
#endif
	const int old_frames = old_end - old_start;
	const int new_frames = new_end - new_start;
#ifndef SP_GAME
	if (old_frames < 1 || new_frames < 1)
	{
		return (float)new_start;
	}
#endif
	float pos = old_current - (float)(old_start);
	pos -= floorf(pos / (float)(old_frames)) * (float)(old_frames);
	if (old_frames == new_frames)
	{
		return (float)(new_start)+pos; // same length: the same frame
	}
	float beat = (pos - PM_JetpackBeatOffset(old_anim, old_frames)) / PM_JetpackBeat(old_frames);
	beat -= floorf(beat);
	float frame = PM_JetpackBeatOffset(new_anim, new_frames) + beat * PM_JetpackBeat(new_frames);
	frame -= floorf(frame / (float)(new_frames)) * (float)(new_frames);
	return (float)(new_start)+frame;
}

// forward <-> back or left <-> right: the body leans over to the other side
#ifdef SP_GAME
static qboolean PM_JetpackTurnAround(const int old_anim, const int new_anim)
{
#else
qboolean PM_JetpackTurnAround(const int old_anim, const int new_anim)
{
#endif
	const int a = (old_anim - BOTH_JETPACK_IDLE) % 5;
	const int b = (new_anim - BOTH_JETPACK_IDLE) % 5;
	return (a == 1 && b == 2) || (a == 2 && b == 1) || (a == 3 && b == 4) || (a == 4 && b == 3) ? qtrue : qfalse;
}

#ifdef SP_GAME
// Modern ledge grab, the mantle (bg_pmove.cpp PM_CheckMantle): the pull up is entered part way through its clip. Set
// to 0..1 around the PM_SetAnim call, the anim starts that far through; -1 (always, but for that call): from its start.
float pm_setAnimStartQ = -1.0f;
extern qboolean BG_LedgeSetClimbAnim(int anim);
extern int BG_LedgeSetBlend(int old_anim, int new_anim);
extern float BG_LedgeAnimSpeed(const gentity_t * gent, int anim);

void PM_SetAnimFinal(int* torso_anim, int* legs_anim,
	const int set_anim_parts, int anim, const int set_anim_flags,
	int* torso_anim_timer, int* legs_anim_timer,
	gentity_t * gent, int blend_time) // default blend_time=350
{
	// BASIC SETUP AND SAFETY CHECKING
	//=================================

	// If It Is A Busted Entity, Don't Do Anything Here.
	//---------------------------------------------------
	if (!gent || !gent->client)
	{
		return;
	}

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (anim < 0 || anim >= MAX_ANIMATIONS || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
#ifndef FINAL_BUILD
		if (g_AnimWarning->integer)
		{
			if (anim < 0 || anim >= MAX_ANIMATIONS)
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim Index (%d)!\n", anim);
			}
			else
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim File Index (%d)!\n", gent->client->clientInfo.animFileIndex);
			}
		}
#endif
		return;
	}

	// Get Global Time Properties
	//----------------------------
	float time_scale_mod = pm_get_time_scale_mod(gent);
	const int actual_time = cg.time ? cg.time : level.time;
	const animation_t* animations = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations;
	const animation_t& cur_anim = animations[anim];

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (animations[anim].numFrames == 0)
	{
#ifndef FINAL_BUILD
		static int	LastAnimWarningNum = 0;
		if (LastAnimWarningNum != anim)
		{
			if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
				(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
				(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
				(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer))	// 4 = specific entnum
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Anim %s does not exist in this model (%s)!\n", animTable[anim].name, gent->NPC_type);
			}
		}
		LastAnimWarningNum = anim;
#endif
		return;
	}

	// If It's Not A Ghoul 2 Model, Just Remember The Anims And Stop, Because Everything Beyond This Is Ghoul2
	//---------------------------------------------------------------------------------------------------------
	if (!gi.G2API_HaveWeGhoul2Models(gent->ghoul2))
	{
		if (set_anim_parts & SETANIM_TORSO)
		{
			*torso_anim = anim;
		}
		if (set_anim_parts & SETANIM_LEGS)
		{
			*legs_anim = anim;
		}
		return;
	}

	// Lower Offensive Skill Slows Down The Saber Start Attack Animations
	//--------------------------------------------------------------------

	PM_SaberStartTransAnim(gent->client->ps.saberAnimLevel, anim, &time_scale_mod, gent, gent->userInt3);

	time_scale_mod *= BG_LedgeAnimSpeed(gent, anim); // quicker on a ledge with Force Jump 2 or more

	// dying in water: the death anim plays 25% slower, then the body ragdolls and floats (DH 2026-10-25)
	if (gent->health <= 0 && gent->waterlevel >= 2 && BG_InDeathAnim(anim))
	{
		time_scale_mod *= 0.75f;
	}

	// SETUP VALUES FOR INCOMMING ANIMATION
	//======================================
	const bool anim_foot_move = PM_WalkingAnim(anim) || PM_RunningAnim(anim) || anim == BOTH_CROUCH1WALK || anim ==
		BOTH_CROUCH1WALKBACK;
	const bool anim_holdless = (set_anim_flags & SETANIM_FLAG_HOLDLESS) != 0;
	const bool anim_hold = (set_anim_flags & SETANIM_FLAG_HOLD) != 0;
	const bool anim_restart = (set_anim_flags & SETANIM_FLAG_RESTART) != 0;
	const bool anim_override = (set_anim_flags & SETANIM_FLAG_OVERRIDE) != 0;
	const bool anim_sync = g_synchSplitAnims->integer != 0 && !anim_restart;
	float anim_current = -1.0f;
	float animSpeed = 50.0f / cur_anim.frameLerp * time_scale_mod;
	// animSpeed is 1.0 if the frameLerp (ms/frame) is 50 (20 fps).
	const float anim_fps = fabsf(cur_anim.frameLerp);
	const auto anim_dur_m_sec = static_cast<int>((cur_anim.numFrames - 1) * anim_fps / time_scale_mod);
	const int anim_hold_m_sec = anim_holdless && time_scale_mod == 1.0f
		? (anim_dur_m_sec > 1 ? anim_dur_m_sec - 1 : anim_fps)
		: anim_dur_m_sec;
	int anim_flags = cur_anim.loopFrames != -1 ? BONE_ANIM_OVERRIDE_LOOP : BONE_ANIM_OVERRIDE_FREEZE;
	int anim_start = cur_anim.firstFrame;
	int anim_end = cur_anim.firstFrame + animations[anim].numFrames;

	// modern ledge grab: the pull up's last frame is drawn where the next stand pose is (cg_players.cpp
	// CG_LedgeClimbOffset), a blend from it would slide the body back over the ledge
	extern cvar_t* g_ledgeGrabModern;
	// (a climb of the two ledge sets ends on its origin, crouched or standing: that one blends)
	if (g_ledgeGrabModern && g_ledgeGrabModern->integer && set_anim_parts & SETANIM_LEGS && BG_LedgePullAnim(*legs_anim)
		&& !BG_LedgeSetClimbAnim(*legs_anim) && !BG_LedgePullAnim(anim))
	{
		blend_time = 0;
	}
	// the two ledge sets: longer blends where 100 msec show a jump (the old grab's end to the WALL hang pose, the FREE
	// set's clips, out of a climb)
	if (set_anim_parts & SETANIM_LEGS && blend_time > 0 && BG_LedgeSetBlend(*legs_anim, anim) > blend_time)
	{
		blend_time = BG_LedgeSetBlend(*legs_anim, anim);
	}

	// If We Have A Blend Timer, Add The Blend Flag
	//----------------------------------------------
	if (blend_time > 0)
	{
		anim_flags |= BONE_ANIM_BLEND;
	}

	// If Animation Is Going Backwards, Swap Last And First Frames
	//-------------------------------------------------------------
	if (animSpeed < 0.0f)
	{
#ifndef FINAL_BUILD
		if (g_AnimWarning->integer == 1)
		{
			if (anim_flags & BONE_ANIM_OVERRIDE_LOOP)
			{
				gi.Printf(S_COLOR_YELLOW"PM_SetAnimFinal: WARNING: Anim (%s) looping backwards!\n", animTable[anim].name);
			}
		}
#endif

		const int temp = anim_end;
		anim_end = anim_start;
		anim_start = temp;
		blend_time = 0;
	}

	// If The Animation Is Walking Or Running, Attempt To Scale The Playback Speed To Match
	//--------------------------------------------------------------------------------------
	// Not for a stationary entity in a cutscene: there a walk/run anim is a scripted pose (e.g. JKO
	// cinematic27 sets BOTH_WALK1TALKCOMM1 with an infinite hold before Kyle starts walking), and scaling
	// by a resultspeed of 0 froze it at 1% speed for the whole hold, so he slid along in one frame.
	// In gameplay keep scaling at low speed: without it, an NPC whose speed flickers around 0 (a
	// stormtrooper about to attack) switched between full-speed and 1% playback every frame and stuttered.
	if (g_noFootSlide->integer
		&& anim_foot_move
		&& (gent->resultspeed >= 1.0f || !in_camera)
		&& animSpeed >= 0.0f
		&& gent->client->NPC_class != CLASS_HOWLER
		&& gent->client->NPC_class != CLASS_WAMPA
		&& gent->client->NPC_class != CLASS_GONK
		&& gent->client->NPC_class != CLASS_HOWLER
		&& gent->client->NPC_class != CLASS_MOUSE
		&& gent->client->NPC_class != CLASS_PROBE
		&& gent->client->NPC_class != CLASS_PROTOCOL
		&& gent->client->NPC_class != CLASS_R2D2
		&& gent->client->NPC_class != CLASS_R5D2
		&& gent->client->NPC_class != CLASS_SEEKER
		// the mark2 droid's kneeling down and getting up use the run start / stop slots: no run, it stands while they
		// play, so they played at 1% speed (a kneel of 115 seconds)
		&& !(gent->client->NPC_class == CLASS_MARK2 && (anim == BOTH_RUN1START || anim == BOTH_RUN1STOP)))
	{
		const bool walking = !!PM_WalkingAnim(anim);
		const bool has_dual = gent->client->ps.saberAnimLevel == SS_DUAL;
		const bool has_staff = gent->client->ps.saberAnimLevel == SS_STAFF;
		float move_speed_of_anim = 0.0f; //g_noFootSlideRunScale->value;

		if (anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1WALKBACK)
		{
			move_speed_of_anim = 75.0f;
		}
		else
		{
			if (gent->client->NPC_class == CLASS_HAZARD_TROOPER)
			{
				move_speed_of_anim = 50.0f;
			}
			else if (gent->client->NPC_class == CLASS_RANCOR)
			{
				move_speed_of_anim = 173.0f;
			}
			else
			{
				if (walking)
				{
					if (has_dual || has_staff)
					{
						move_speed_of_anim = 100.0f;
					}
					else
					{
						move_speed_of_anim = 50.0f; // g_noFootSlideWalkScale->value;
					}
				}
				else
				{
					if (has_staff)
					{
						move_speed_of_anim = 250.0f;
					}
					else
					{
						move_speed_of_anim = 150.0f;
					}
				}
			}
		}

		animSpeed *= gent->resultspeed / move_speed_of_anim;
		if (animSpeed < 0.01f)
		{
			animSpeed = 0.01f;
		}

		// Make Sure Not To Play Too Fast An Anim
		//----------------------------------------
		const float max_playback_speed = 1.5f * time_scale_mod;
		if (animSpeed > max_playback_speed)
		{
			animSpeed = max_playback_speed;
		}
	}

	// GET VALUES FOR EXISTING BODY ANIMATION
	//==========================================
	float body_speed = 0.0f;
	float body_current = 0.0f;
	int body_start = 0;
	int body_end = 0;
	int body_flags = 0;
	const int body_anim = *legs_anim;
	const int body_bone = gent->rootBone;
	const bool body_timer_on = *legs_anim_timer > 0 || *legs_anim_timer == -1;
	bool body_play = set_anim_parts & SETANIM_LEGS && body_bone != -1 && (anim_override || !body_timer_on);
	const bool body_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone, actual_time,
		&body_current, &body_start, &body_end, &body_flags,
		&body_speed,
		nullptr);
	const bool body_on_anim_now = body_animating && body_anim == anim && body_start == anim_start && body_end ==
		anim_end;
	bool body_match_tors_frame = false;

	// GET VALUES FOR EXISTING TORSO ANIMATION
	//===========================================
	float tors_speed = 0.0f;
	float tors_current = 0.0f;
	int tors_start = 0;
	int tors_end = 0;
	int tors_flags = 0;
	const int tors_anim = *torso_anim;
	const int tors_bone = gent->lowerLumbarBone;
	const bool tors_timer_on = *torso_anim_timer > 0 || *torso_anim_timer == -1;
	bool tors_play = gent->client->NPC_class != CLASS_RANCOR && set_anim_parts & SETANIM_TORSO && tors_bone != -1 && (
		anim_override || !tors_timer_on);
	// Dark Stasis: the cast throw owns the torso until it is over, nothing cuts it short (2026-10-27, DH)
	if (tors_play && tors_anim == BOTH_FORCE_REPULSE && anim != BOTH_FORCE_REPULSE && *torso_anim_timer > 0
		&& gent->client->ps.forcePowersActive & 1 << FP_DARK_STASIS && gent->health > 0)
	{
		tors_play = false;
	}
	const bool tors_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone, actual_time,
		&tors_current, &tors_start, &tors_end, &tors_flags,
		&tors_speed,
		nullptr);
	const bool tors_on_anim_now = tors_animating && tors_anim == anim && tors_start == anim_start && tors_end ==
		anim_end;
	bool tors_match_body_frame = false;

	// APPLY SYNC TO TORSO
	//=====================
	if (anim_sync && tors_play && !body_play && body_on_anim_now && (!tors_on_anim_now || tors_current != body_current))
	{
		tors_match_body_frame = true;
		anim_current = body_current;
	}
	if (anim_sync && body_play && !tors_play && tors_on_anim_now && (!body_on_anim_now || body_current != tors_current))
	{
		body_match_tors_frame = true;
		anim_current = tors_current;
	}

	// If Already Doing These Exact Parameters, Then Don't Play
	//----------------------------------------------------------
	// (MD team) ... nor while the blend into it still runs (see PM_BlendRunning)
	const int blend_ent = gent->s.number;
	if (!anim_restart && !in_camera && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
	{
		if (tors_play && tors_on_anim_now && actual_time < pm_torsoBlendEnd[blend_ent])
		{
			tors_play = false;
		}
		if (body_play && body_on_anim_now && actual_time < pm_legsBlendEnd[blend_ent])
		{
			body_play = false;
		}
	}
	if (!anim_restart)
	{
		tors_play &= !(tors_on_anim_now && PM_AnimSpeedUnchanged(tors_speed, animSpeed) && !tors_match_body_frame);
		body_play &= !(body_on_anim_now && PM_AnimSpeedUnchanged(body_speed, animSpeed) && !body_match_tors_frame);
	}

#ifndef FINAL_BUILD
	if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
		(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
		(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
		(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer) 	// 4 = specific entnum
		)
	{
		if (body_play || tors_play)
		{
			char* entName = gent->targetname;
			char* location;

			// Select Entity Name
			//--------------------
			if (!entName || !entName[0])
			{
				entName = gent->NPC_targetname;
			}
			if (!entName || !entName[0])
			{
				entName = gent->NPC_type;
			}
			if (!entName || !entName[0])
			{
				entName = gent->classname;
			}
			if (!entName || !entName[0])
			{
				entName = "UNKNOWN";
			}

			// Select Play Location
			//----------------------
			if (body_play && tors_play)
			{
				location = "BOTH ";
			}
			else if (body_play)
			{
				location = "LEGS ";
			}
			else
			{
				location = "TORSO";
			}

			// Print It!
			//-----------
			Com_Printf("[%10d] ent[%3d-%18s] %s anim[%3d] - %s\n",
				actual_time,
				gent->s.number,
				entName,
				location,
				anim,
				animTable[anim].name);
		}
	}
#endif

#ifdef _DEBUG
	// d_animLog 1 (Debug builds only, 2026-11-03): the anims the player (and entity d_animLogEnt) start on the legs /
	// torso, in the same lines as MP's d_animLog (bg_panimate.c BG_AnimLog), to compare SP and MP. No gameplay change.
	if (d_animLog && d_animLog->integer && (body_play || tors_play)
		&& (gent->s.number == 0 || gent->s.number == d_animLogEnt->integer) && anim >= 0 && anim < MAX_ANIMATIONS)
	{
		Com_Printf("ANIMLOG %8d ent %3d %-5s %4d %s\n", actual_time, gent->s.number,
			body_play && tors_play ? "BOTH" : body_play ? "LEGS" : "TORSO", anim, animTable[anim].name);
	}
#endif

	bool tors_blend_running = false, legs_blend_running = false;

	// (DH 2026-12-06) from one jetpack flight loop into another (a new direction, the other weapon set): at the same point
	// of the leg beat, over g_jetpackBlend ms (g_jetpackBlendTurn into the opposite direction) with the loop it comes from
	// running on, on the legs and the torso alike (the whole body stays on one frame). It went in 100 ms from the new
	// loop's first frame: the legs jumped and the body snapped into the other lean.
	bool jet_blend_running = false;
	if (!anim_restart && !in_camera && !tors_match_body_frame && !body_match_tors_frame && PM_JetpackLoopAnim(anim)
		&& cur_anim.loopFrames != -1 && anim_end - anim_start > 1 && animSpeed > 0.0f)
	{
		int from_anim = -1;
		float from_current = 0.0f;
		int from_start = 0;
		int from_end = 0;
		if (body_play && body_animating && body_anim != anim && PM_JetpackLoopAnim(body_anim) && body_end - body_start > 1)
		{
			from_anim = body_anim;
			from_current = body_current;
			from_start = body_start;
			from_end = body_end;
		}
		else if (tors_play && tors_animating && tors_anim != anim && PM_JetpackLoopAnim(tors_anim) && tors_end - tors_start > 1)
		{
			from_anim = tors_anim;
			from_current = tors_current;
			from_start = tors_start;
			from_end = tors_end;
		}
		if (from_anim != -1)
		{
			anim_current = PM_JetpackLoopFrame(from_anim, from_current, from_start, from_end, anim, anim_start, anim_end);
			const cvar_t* blend_cvar = PM_JetpackTurnAround(from_anim, anim) ? g_jetpackBlendTurn : g_jetpackBlend;
			if (blend_cvar && blend_cvar->integer > blend_time)
			{
				blend_time = blend_cvar->integer;
			}
			if (blend_time > 0)
			{
				anim_flags |= BONE_ANIM_BLEND;
				jet_blend_running = true;
			}
		}
	}

	// the mantle: this anim starts part way through its clip (pm_setAnimStartQ)
	if (pm_setAnimStartQ >= 0.0f)
	{
		if (animSpeed > 0.0f && anim_end - anim_start > 1)
		{
			anim_current = static_cast<float>(anim_start) + pm_setAnimStartQ * static_cast<float>(anim_end - anim_start - 1);
		}
		pm_setAnimStartQ = -1.0f;
	}

	// PLAY ON THE TORSO
	//========================
	if (tors_play)
	{
		// from one walk / run cycle into another: as slowly as the legs (g_gaitBlend)
		if (g_gaitBlend && g_gaitBlend->integer > blend_time && !in_camera && tors_animating && tors_anim != anim && !anim_restart
			&& tors_anim >= 0 && tors_anim < MAX_ANIMATIONS && anim_foot_move && (PM_WalkingAnim(tors_anim) || PM_RunningAnim(tors_anim)))
		{
			blend_time = g_gaitBlend->integer;
		}
		if (g_gaitBlendSide && g_gaitBlendSide->integer > blend_time && !in_camera && tors_animating && !anim_restart
			&& PM_SideStepReversal(tors_anim, anim))
		{
			blend_time = g_gaitBlendSide->integer;
		}
		// ... and the cycle it comes from runs on during the blend (g_gaitBlendRunning)
		tors_blend_running = jet_blend_running || (g_gaitBlendRunning && g_gaitBlendRunning->integer && !in_camera && tors_animating
			&& tors_anim != anim && !anim_restart && tors_anim >= 0 && tors_anim < MAX_ANIMATIONS && anim_foot_move
			&& (PM_WalkingAnim(tors_anim) || PM_RunningAnim(tors_anim)));
		*torso_anim = anim;
		const float old_anim_current = anim_current;
		if (anim_current != body_current && tors_on_anim_now && !anim_restart && !tors_match_body_frame)
		{
			anim_current = tors_current;
		}

		if (gent->client->ps.forceUpperAnimSpeed)
		{
			animSpeed *= gent->client->ps.forceUpperAnimSpeed;
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		if (!(tors_on_anim_now && !anim_restart) && anim_flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
		{
			pm_torsoBlendEnd[blend_ent] = actual_time + blend_time;
		}
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone,
			anim_start,
			anim_end,
			PM_BlendRunningFlags(tors_on_anim_now && !anim_restart ? anim_flags & ~BONE_ANIM_BLEND : anim_flags, tors_blend_running),
			animSpeed,
			actual_time,
			anim_current,
			blend_time);

		if (gent->motionBone != -1)
		{
			gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->motionBone,
				anim_start,
				anim_end,
				PM_BlendRunningFlags(tors_on_anim_now && !anim_restart || PM_MotionBoneSnaps(tors_anim, anim)
					? anim_flags & ~BONE_ANIM_BLEND : anim_flags, tors_blend_running),
				animSpeed,
				actual_time,
				anim_current,
				blend_time);
		}

		anim_current = old_anim_current;

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetTorsoAnimTimer(gent, torso_anim_timer, anim_hold_m_sec);
		}
	}

	// PLAY ON THE WHOLE BODY
	//========================
	if (body_play)
	{
		*legs_anim = anim;

		if (body_on_anim_now && !anim_restart && !body_match_tors_frame)
		{
			anim_current = body_current;
		}
		else if (jet_blend_running)
		{
			legs_blend_running = true; // the jetpack loop change above set the frame and the blend time
		}
		// 2026-11-15 (DH): going from one walk / run cycle to another keeps the step it was at. A new cycle always
		// started on its first frame, so when walk and run swapped every few frames (holding walk on a controller)
		// the legs restarted over and over and stood frozen while the character moved: C-3PO from the character menu.
		else if (!anim_restart && !body_match_tors_frame && body_animating && anim_foot_move && cur_anim.loopFrames != -1
			&& body_anim != anim && (PM_WalkingAnim(body_anim) || PM_RunningAnim(body_anim))
			&& body_end - body_start > 1 && anim_end - anim_start > 1)
		{
			float cycle = (body_current - static_cast<float>(body_start)) / static_cast<float>(body_end - body_start);
			if (cycle < 0.0f || cycle >= 1.0f)
			{
				cycle = 0.0f;
			}
			// ... at the same point of the step: as far after the new cycle's right-foot step as the old one was after its
			// own (g_gaitFootMatch; the cycles put their steps at different places - by share the feet jumped to another
			// step at every change between forward, backward and sideways)
			if (g_gaitFootMatch && g_gaitFootMatch->integer && !in_camera && animations[body_anim].glaIndex == cur_anim.glaIndex)
			{
				const int old_step = PM_RightFootStepFrame(gent, body_start, body_end, cur_anim.glaIndex);
				const int new_step = PM_RightFootStepFrame(gent, anim_start, anim_end, cur_anim.glaIndex);
				if (old_step >= 0 && new_step >= 0)
				{
					cycle = (body_current - static_cast<float>(old_step)) / static_cast<float>(body_end - body_start)
						+ static_cast<float>(new_step - anim_start) / static_cast<float>(anim_end - anim_start);
					cycle -= floorf(cycle);
				}
			}
			// ... and the legs blend into it over g_gaitBlend ms (a leg animation blends in 100 ms: between two cycles that
			// read as a cut - the legs jumped from forward to sideways while the upper body turned smoothly)
			if (g_gaitBlend && g_gaitBlend->integer > blend_time && !in_camera)
			{
				blend_time = g_gaitBlend->integer;
			}
			// ... and from a side step into the one to the other side more slowly: the hips turn round (g_gaitBlendSide)
			if (g_gaitBlendSide && g_gaitBlendSide->integer > blend_time && !in_camera && PM_SideStepReversal(body_anim, anim))
			{
				blend_time = g_gaitBlendSide->integer;
			}
			// ... and the cycle it comes from runs on during the blend (g_gaitBlendRunning)
			legs_blend_running = g_gaitBlendRunning && g_gaitBlendRunning->integer && !in_camera;
			anim_current = static_cast<float>(anim_start) + cycle * static_cast<float>(anim_end - anim_start);
		}

		if (gent->client->ps.forceLowerAnimSpeed)
		{
			animSpeed *= gent->client->ps.forceLowerAnimSpeed;
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		if (!(body_on_anim_now && !anim_restart) && anim_flags & BONE_ANIM_BLEND && blend_ent >= 0 && blend_ent < MAX_GENTITIES)
		{
			pm_legsBlendEnd[blend_ent] = actual_time + blend_time;
		}
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone,
			anim_start,
			anim_end,
			PM_BlendRunningFlags(body_on_anim_now && !anim_restart ? anim_flags & ~BONE_ANIM_BLEND : anim_flags, legs_blend_running),
			animSpeed,
			actual_time,
			anim_current,
			blend_time);

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetLegsAnimTimer(gent, legs_anim_timer, anim_hold_m_sec);
		}
	}

	// PRINT SOME DEBUG TEXT OF EXISTING VALUES
	//==========================================
}

// 2026-11-15 (DH): a walk / run cycle this model doesn't have becomes its plain one. Models with a skeleton of their
// own (the protocol droid: WALK1 / RUN1 and few others) were given saber, staff, dual, pistol... walk and run anims
// they lack; PM_SetAnimFinal skips those, so the old anim stayed: C-3PO from the character menu (saber out) slid
// along in the stand pose with his arms still up from the run. Only walk / run anims change, and only when missing.
static int PM_MoveAnimFallback(const gentity_t * ent, const int anim)
{
	if (!ent || !ent->client || anim < 0 || anim >= MAX_ANIMATIONS
		|| !(PM_WalkingAnim(anim) || PM_RunningAnim(anim)) || PM_HasAnimation(ent, anim))
	{
		return anim;
	}
	const bool back = strstr(animTable[anim].name, "BACK") != nullptr;
	const int walk[] = { back ? BOTH_WALKBACK1 : BOTH_WALK1, BOTH_WALK1 };
	const int run[] = { back ? BOTH_RUNBACK1 : BOTH_RUN1, BOTH_RUN1, BOTH_WALK1 };
	const int* list = PM_RunningAnim(anim) ? run : walk;
	const int count = PM_RunningAnim(anim) ? 3 : 2;
	for (int i = 0; i < count; i++)
	{
		if (PM_HasAnimation(ent, list[i]))
		{
			return list[i];
		}
	}
	return anim;
}

extern qboolean pm_gunStanceTorsoLock; // bg_pmove.cpp: PM_TorsoAnimation runs for its flags only (g_gunStance)
void PM_SetAnim(const pmove_t * pm, int set_anim_parts, int anim, const int set_anim_flags, const int blend_time)
{
	if (pm_gunStanceTorsoLock)
	{
		return; // the gun stance holds both halves (PM_GunStance)
	}
	// FIXME : once torsoAnim and legsAnim are in the same structure for NPC and Players
	// rename PM_SetAnimFinal to PM_SetAnim and have both NPC and Players call PM_SetAnim

	anim = PM_MoveAnimFallback(pm->gent, anim);

	if (pm->ps->pm_type >= PM_DEAD)
	{
		//FIXME: sometimes we'll want to set anims when your dead... twitches, impacts, etc.
		return;
	}

	if (pm->gent == nullptr)
	{
		return;
	}

	if (pm->ps->stasisTime > level.time)
	{
		return;
	}

	if (pm->ps->stasisJediTime > level.time)
	{
		return;
	}

	if (!pm->gent || pm->gent->health > 0)
	{
		//don't lock anims if the guy is dead
		if (pm->ps->torsoAnimTimer
			&& PM_LockedAnim(pm->ps->torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_TORSO;
		}

		if (pm->ps->legsAnimTimer
			&& PM_LockedAnim(pm->ps->legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_LEGS;
		}
	}

	if (!set_anim_parts)
	{
		return;
	}

	if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
	{
		if (set_anim_parts & SETANIM_TORSO)
		{
			if (set_anim_flags & SETANIM_FLAG_RESTART || pm->ps->torsoAnim != anim)
			{
				PM_SetTorsoAnimTimer(pm->gent, &pm->ps->torsoAnimTimer, 0);
			}
		}
		if (set_anim_parts & SETANIM_LEGS)
		{
			if (set_anim_flags & SETANIM_FLAG_RESTART || pm->ps->legsAnim != anim)
			{
				PM_SetLegsAnimTimer(pm->gent, &pm->ps->legsAnimTimer, 0);
			}
		}
	}

	PM_SetAnimFinal(&pm->ps->torsoAnim, &pm->ps->legsAnim, set_anim_parts, anim, set_anim_flags,
		&pm->ps->torsoAnimTimer,
		&pm->ps->legsAnimTimer, &g_entities[pm->ps->clientNum], blend_time); //was pm->gent
}

static bool TorsoAgainstWindTest(gentity_t * ent)
{
	if (ent && //valid ent
		ent->client && //a client
		!in_camera && //not in a cutscene: the script's anim (sitting, talking) stays
		ent->client->ps.groundEntityNum != ENTITYNUM_NONE &&
		(ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) &&
		gi.WE_GetWindGusting(ent->currentOrigin) &&
		gi.WE_IsOutside(ent->currentOrigin))
	{
		if (Q_stricmp(level.mapname, "t2_wedge") != 0)
		{
			vec3_t wind_dir = {};
			if (gi.WE_GetWindVector(wind_dir, ent->currentOrigin))
			{
				vec3_t fwd = {};
				VectorScale(wind_dir, -1.0f, wind_dir);
				AngleVectors(pm->gent->currentAngles, fwd, nullptr, nullptr);
				if (DotProduct(fwd, wind_dir) > 0.65f)
				{
					if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING ||
						ent->client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING ||
						ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
					{
						// Dont do this if sprinting it looks shit
						// SJE: and not 'wind anim active' either: returned true here without the anim, the callers left the
						// torso as it was - sprinting or holding a block into a strong wind the upper body froze in its last pose
						return false;
					}
					else
					{
						if (ent->client->ps.weapon != WP_SABER)
						{
							// any other weapon but saber
							if (ent->client && ent->client->ps.torsoAnim != BOTH_WIND)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_NORMAL, 400);
							}
						}
						else
						{
							// ok i have a saber
							if (g_SerenityJediEngineMode->integer)
							{
								// SJE: MD / MDA mode, not with the blade lit: the brace pose took the place of the saber stance for
								// as long as the player faced the wind - the upper body stood still with the saber held up in one
								// hand. Saber off or other weapons: as before; JKA mode as before.
								if (ent->client->ps.SaberActive())
								{
									return false;
								}
								if (!(ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) &&
									!(ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING) &&
									!(ent->client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING))
								{
									if (ent->client && ent->client->ps.torsoAnim != BOTH_WIND)
									{
										NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_NORMAL, 400);
									}
								}
							}
							else
							{
								if (!(ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING) &&
									!(ent->client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING))
								{
									if (ent->client && ent->client->ps.torsoAnim != BOTH_WIND)
									{
										NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_NORMAL, 400);
									}
								}
							}
						}
					}

					// SJE: active only while the anim really plays (a model without it, or an anim that could not be set,
					// leaves the torso to the normal logic instead of freezing it)
					return ent->client->ps.torsoAnim == BOTH_WIND;
				}
			}
		}
	}
	return false;
}
#endif

// The same lists as SP (code/game/bg_panimate.cpp)
qboolean BG_SprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT:
	case BOTH_SPRINT_BEN:
	case BOTH_SPRINT_YODA:
	case BOTH_SPRINT_VADER:
	case BOTH_SPRINT_GALEN:
	case BOTH_SPRINT_BDROID:
	case BOTH_SPRINT_GRIEV:
	case BOTH_SPRINT_PAL:
	case BOTH_SPRINT_MAUL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_SaberSprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT_SINGLE_LIGHTSABER:
	case BOTH_SPRINT_STAFF_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER_BEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_BDROID:
	case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
	case BOTH_SPRINT_DUAL_LIGHTSABER_MAUL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
	case BOTH_SPRINT_STAFF_LIGHTSABER_BDROID:
	case BOTH_SPRINT_STAFF_LIGHTSABER_CAL:
	case BOTH_SPRINT_STAFF_LIGHTSABER_PAL:
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_BEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_PAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_WeaponSprintAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_BAZOOKA_BDROID:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_BLASTER_BDROID:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL_BDROID:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_GRENADE_BDROID:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_HEAVY_BDROID:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_MINIGUN_BDROID:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_PISTOL_BDROID:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
// Exhaustive table-driven mapping for torso animations based on legsAnim.

struct TorsoMapEntry {
	int legsAnim;
	int torsoAnim;                    // -1 => don't set torso (saberMove-only)
	qboolean setSaberReady;           // set pm->ps->saberMove = LS_READY when matched
	qboolean saberReadyClientNonZero; // only set saberMove when clientNum != 0
	qboolean requireNoWeaponBusy;     // only apply when weaponBusy == qfalse
	qboolean onlyForLightsaber;       // true => apply only when called from lightsaber path
	int blendMs;                      // 0 = default; >0 passed as extra PM_SetAnim blend/time param
};

// Note: Entries duplicated when semantics differ between lightsaber-path and weaponBusy-path.
// Use qtrue/qfalse to match project qboolean usage.
static const TorsoMapEntry g_torsoMap[] = {
	// -----------------------
	// Lightsaber-only entries (original PM_TorsoAnimLightsaberFromLegs)
	// setSaberReady = qtrue, onlyForLightsaber = qtrue
	// -----------------------
	{ BOTH_RUN1,                           BOTH_RUN1,                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT1,                BOTH_RUNSTRAFE_LEFT1,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1,               BOTH_RUNSTRAFE_RIGHT1,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT1_STAFF,          BOTH_RUNSTRAFE_LEFT1_STAFF,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1_STAFF,         BOTH_RUNSTRAFE_RIGHT1_STAFF,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT1_DUAL,           BOTH_RUNSTRAFE_LEFT1_DUAL,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1_DUAL,          BOTH_RUNSTRAFE_RIGHT1_DUAL,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_ANI,                       BOTH_RUN1_ANI,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_BEN,                       BOTH_RUN1_BEN,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_YODA,                      BOTH_RUN1_YODA,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_VADER,                     BOTH_RUN1_VADER,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_PAL,                       BOTH_RUN1_PAL,                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_MAUL,                      BOTH_RUN1_MAUL,                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_OBI3,                      BOTH_RUN1_OBI3,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_REY,                       BOTH_RUN1_REY,                                                             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_BDROID,                    BOTH_RUN1_BDROID,                                                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_GRIEV,                     BOTH_RUN1_GRIEV,                                                           qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SPRINT_SINGLE_LIGHTSABER,       BOTH_SPRINT_SINGLE_LIGHTSABER,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,   BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,   BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_YODA,  BOTH_SPRINT_SINGLE_LIGHTSABER_YODA, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_VADER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN, BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,  BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REN,   BOTH_SPRINT_SINGLE_LIGHTSABER_REN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REY,   BOTH_SPRINT_SINGLE_LIGHTSABER_REY, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID, BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_CAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_PAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_PAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU, BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,  BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_ANI,    BOTH_SPRINT_STAFF_LIGHTSABER_ANI,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,  BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_BDROID, BOTH_SPRINT_STAFF_LIGHTSABER_BDROID,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_CAL,    BOTH_SPRINT_STAFF_LIGHTSABER_CAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_PAL,    BOTH_SPRINT_STAFF_LIGHTSABER_PAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,   BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER,        BOTH_SPRINT_STAFF_LIGHTSABER,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER,         BOTH_SPRINT_DUAL_LIGHTSABER,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BEN,     BOTH_SPRINT_DUAL_LIGHTSABER_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,   BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,  BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_PAL,     BOTH_SPRINT_DUAL_LIGHTSABER_PAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,    BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,       qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SPRINT,                         BOTH_SPRINT,                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BEN,                     BOTH_SPRINT_BEN,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_YODA,                    BOTH_SPRINT_YODA,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_VADER,                   BOTH_SPRINT_VADER,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GALEN,                   BOTH_SPRINT_GALEN,                                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BDROID,                  BOTH_SPRINT_BDROID,                                                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRIEV,                   BOTH_SPRINT_GRIEV,                                                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_PAL,                     BOTH_SPRINT_PAL,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_MAUL,                    BOTH_SPRINT_MAUL,                                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BAZOOKA,                 BOTH_SPRINT_BAZOOKA,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BAZOOKA_BDROID,                 BOTH_SPRINT_BAZOOKA_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BLASTER,                 BOTH_SPRINT_BLASTER,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BLASTER_BDROID,                 BOTH_SPRINT_BLASTER_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL,           BOTH_SPRINT_DOUBLE_PISTOL,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL_BDROID,           BOTH_SPRINT_DOUBLE_PISTOL_BDROID,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRENADE,                 BOTH_SPRINT_GRENADE,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRENADE_BDROID,                 BOTH_SPRINT_GRENADE_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_HEAVY,                   BOTH_SPRINT_HEAVY,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_HEAVY_BDROID,                   BOTH_SPRINT_HEAVY_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_MINIGUN,                 BOTH_SPRINT_HEAVY,                  qtrue, qfalse, qfalse, qtrue, 0 }, // fallback preserved
	{ BOTH_SPRINT_MINIGUN_BDROID,                 BOTH_SPRINT_HEAVY_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 }, // fallback preserved
	{ BOTH_SPRINT_PISTOL,                  BOTH_SPRINT_PISTOL,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_PISTOL_BDROID,                  BOTH_SPRINT_PISTOL_BDROID,                 qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN2,                           BOTH_RUN2,                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT2,                BOTH_RUNSTRAFE_LEFT2,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT2,               BOTH_RUNSTRAFE_RIGHT2,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_ANI,                       BOTH_RUN2_ANI,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_GALEN,                     BOTH_RUN2_GALEN,                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_OBI3,                      BOTH_RUN2_OBI3,                                                             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_REN,                       BOTH_RUN2_REN,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_REY,                       BOTH_RUN2_REY,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_BDROID,                    BOTH_RUN2_BDROID,                                                           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_CAL,                       BOTH_RUN2_CAL,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_GRIEV,                     BOTH_RUN2_GRIEV,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_DOOKU,                     BOTH_RUN2_DOOKU,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_BEN,                       BOTH_RUN2_BEN,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_YODA,                      BOTH_RUN2_YODA,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN4,                           BOTH_RUN4,                          qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN_STAFF,                      BOTH_RUN_STAFF,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_ANI,                  BOTH_RUN_STAFF_ANI,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_BEN,                  BOTH_RUN_STAFF_BEN,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_MAUL,                 BOTH_RUN_STAFF_MAUL,                                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_REY,                  BOTH_RUN_STAFF_REY,                                                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_BDROID,               BOTH_RUN_STAFF_BDROID,                                             qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN_DUAL,                       BOTH_RUN_DUAL,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_ANI,                   BOTH_RUN_DUAL_ANI,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_GALEN,                 BOTH_RUN_DUAL_GALEN,                                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_REY,                   BOTH_RUN_DUAL_REY,                                                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_BDROID,                BOTH_RUN_DUAL_BDROID,                                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_BEN,                   BOTH_RUN_DUAL_BEN,                  qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_JOG_BAZOOKA,                    BOTH_JOG_BAZOOKA,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BAZOOKA_GALEN,                    BOTH_JOG_BAZOOKA_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BLASTER,                    BOTH_JOG_BLASTER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BLASTER_GALEN,                    BOTH_JOG_BLASTER_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL,              BOTH_JOG_DOUBLE_PISTOL,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL_GALEN,              BOTH_JOG_DOUBLE_PISTOL_GALEN,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_GRENADE,                    BOTH_JOG_GRENADE,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_GRENADE_GALEN,                    BOTH_JOG_GRENADE_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_HEAVY,                      BOTH_JOG_HEAVY,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_HEAVY_GALEN,                      BOTH_JOG_HEAVY_GALEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_MINIGUN,                    BOTH_JOG_HEAVY,                     qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_JOG_MINIGUN_GALEN,                    BOTH_JOG_HEAVY_GALEN,                     qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_JOG_PISTOL,                     BOTH_JOG_PISTOL,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_PISTOL_GALEN,                     BOTH_JOG_PISTOL_GALEN,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_BLASTER,                    BOTH_RUN_BLASTER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DOUBLE_PISTOL,              BOTH_RUN_DOUBLE_PISTOL,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_HEAVY,                      BOTH_RUN_HEAVY,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_MINIGUN,                    BOTH_RUN_MINIGUN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_PISTOL,                     BOTH_RUN_PISTOL,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT_BLASTER,            BOTH_STRAFE_LEFT_BLASTER,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT_BLASTER,           BOTH_STRAFE_RIGHT_BLASTER,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT_DOUBLE_PISTOL,      BOTH_STRAFE_LEFT_DOUBLE_PISTOL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT_DOUBLE_PISTOL,     BOTH_STRAFE_RIGHT_DOUBLE_PISTOL,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT_HEAVY,              BOTH_STRAFE_LEFT_HEAVY,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT_HEAVY,             BOTH_STRAFE_RIGHT_HEAVY,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT_PISTOL,             BOTH_STRAFE_LEFT_PISTOL,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT_PISTOL,            BOTH_STRAFE_RIGHT_PISTOL,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT_BLASTER,         BOTH_RUNSTRAFE_LEFT_BLASTER,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_BLASTER,        BOTH_RUNSTRAFE_RIGHT_BLASTER,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL,   BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL,  BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT_HEAVY,           BOTH_RUNSTRAFE_LEFT_HEAVY,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_HEAVY,          BOTH_RUNSTRAFE_RIGHT_HEAVY,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_LEFT_PISTOL,          BOTH_RUNSTRAFE_LEFT_PISTOL,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_PISTOL,         BOTH_RUNSTRAFE_RIGHT_PISTOL,        qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK1,                          BOTH_WALK1,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT1,                   BOTH_STRAFE_LEFT1,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT1,                  BOTH_STRAFE_RIGHT1,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT1_STAFF,             BOTH_STRAFE_LEFT1_STAFF,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT1_STAFF,            BOTH_STRAFE_RIGHT1_STAFF,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT1_DUAL,              BOTH_STRAFE_LEFT1_DUAL,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT1_DUAL,             BOTH_STRAFE_RIGHT1_DUAL,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_ANI,                      BOTH_WALK1_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_BEN,                      BOTH_WALK1_BEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_YODA,                     BOTH_WALK1_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_VADER,                    BOTH_WALK1_VADER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_GALEN,                    BOTH_WALK1_GALEN,                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_OBI3,                     BOTH_WALK1_OBI3,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_REN,                      BOTH_WALK1_REN,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_REY,                      BOTH_WALK1_REY,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_JANGO,                    BOTH_WALK1_JANGO,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_BDROID,                   BOTH_WALK1_BDROID,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_CAL,                      BOTH_WALK1_CAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_GRIEV,                    BOTH_WALK1_GRIEV,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_PAL,                      BOTH_WALK1_PAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_DOOKU,                    BOTH_WALK1_DOOKU,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_MAUL,                     BOTH_WALK1_MAUL,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BAZOOKA,                   BOTH_WALK_BAZOOKA,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BAZOOKA_BDROID,                   BOTH_WALK_BAZOOKA_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BLASTER,                   BOTH_WALK_BLASTER,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BLASTER_BDROID,                   BOTH_WALK_BLASTER_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL,             BOTH_WALK_DOUBLE_PISTOL,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL_BDROID,             BOTH_WALK_DOUBLE_PISTOL_BDROID,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_GRENADE,                   BOTH_WALK_GRENADE,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_GRENADE_BDROID,                   BOTH_WALK_GRENADE_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_HEAVY,                     BOTH_WALK_HEAVY,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_HEAVY_BDROID,                     BOTH_WALK_HEAVY_BDROID,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_MINIGUN,                   BOTH_WALK_HEAVY,                    qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_WALK_MINIGUN_BDROID,                   BOTH_WALK_HEAVY_BDROID,                    qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_WALK_PISTOL,                    BOTH_WALK_PISTOL,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_PISTOL_BDROID,                    BOTH_WALK_PISTOL_BDROID,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_STICK,                    BOTH_WALK1_STICK,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_STICK_YODA,               BOTH_WALK1_STICK_YODA,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_MENUIDLE1,                      BOTH_MENUIDLE1,                     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_SABER_ON,                 BOTH_STAND_SABER_ON,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_DUELS,          BOTH_STAND_SABER_ON_DUELS,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_STAFF,          BOTH_STAND_SABER_ON_STAFF,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE,           BOTH_STAND_SABER_ON_IDLE,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_GRIEV,           BOTH_STAND_SABER_ON_IDLE_GRIEV,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_MD,         BOTH_STAND_SABER_ON_IDLE_MD,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_DUELS,     BOTH_STAND_SABER_ON_IDLE_DUELS,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_STAFF,     BOTH_STAND_SABER_ON_IDLE_STAFF,     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SABERSINGLECROUCH,              BOTH_SABERSINGLECROUCH,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_ANI,          BOTH_SABERSINGLECROUCH_ANI,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_VADER,        BOTH_SABERSINGLECROUCH_VADER,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_OBI,          BOTH_SABERSINGLECROUCH_OBI,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_DF2,          BOTH_SABERSINGLECROUCH_DF2,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_OBI3,         BOTH_SABERSINGLECROUCH_OBI3,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_REN,          BOTH_SABERSINGLECROUCH_REN,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_REY,          BOTH_SABERSINGLECROUCH_REY,                       qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON,              BOTH_STAND_BLOCKING_ON,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_ANI,          BOTH_STAND_BLOCKING_ON_ANI,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BEN,          BOTH_STAND_BLOCKING_ON_BEN,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_YODA,         BOTH_STAND_BLOCKING_ON_YODA,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_VADER,        BOTH_STAND_BLOCKING_ON_VADER,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_GALEN,        BOTH_STAND_BLOCKING_ON_GALEN,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_REY,          BOTH_STAND_BLOCKING_ON_REY,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_JANGO,        BOTH_STAND_BLOCKING_ON_JANGO,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_CAL,          BOTH_STAND_BLOCKING_ON_CAL,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_GRIEV,        BOTH_STAND_BLOCKING_ON_GRIEV,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DOOKU,        BOTH_STAND_BLOCKING_ON_DOOKU,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL,         BOTH_STAND_BLOCKING_ON_DUAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BEN,     BOTH_STAND_BLOCKING_ON_DUAL_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_ANI,     BOTH_STAND_BLOCKING_ON_DUAL_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GALEN,   BOTH_STAND_BLOCKING_ON_DUAL_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_JANGO,   BOTH_STAND_BLOCKING_ON_DUAL_JANGO,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_CAL,     BOTH_STAND_BLOCKING_ON_DUAL_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,   BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_STAFF,        BOTH_STAND_BLOCKING_ON_STAFF,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_BEN,    BOTH_STAND_BLOCKING_ON_STAFF_BEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_MAUL,   BOTH_STAND_BLOCKING_ON_STAFF_MAUL,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_CAL,    BOTH_STAND_BLOCKING_ON_STAFF_CAL,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,  BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,    qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_FORWARD,      BOTH_STAND_BLOCKING_ON_FORWARD,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_BEN,  BOTH_STAND_BLOCKING_ON_FORWARD_BEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_ANI,  BOTH_STAND_BLOCKING_ON_FORWARD_ANI, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_YODA, BOTH_STAND_BLOCKING_ON_FORWARD_YODA, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_VADER, BOTH_STAND_BLOCKING_ON_FORWARD_VADER, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_REY,  BOTH_STAND_BLOCKING_ON_FORWARD_REY, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_CAL,  BOTH_STAND_BLOCKING_ON_FORWARD_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_BACK,         BOTH_STAND_BLOCKING_ON_BACK,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_BEN,     BOTH_STAND_BLOCKING_ON_BACK_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_ANI,     BOTH_STAND_BLOCKING_ON_BACK_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_YODA,    BOTH_STAND_BLOCKING_ON_BACK_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_VADER,   BOTH_STAND_BLOCKING_ON_BACK_VADER,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GALEN,   BOTH_STAND_BLOCKING_ON_BACK_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_REY,     BOTH_STAND_BLOCKING_ON_BACK_REY,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_JANGO,   BOTH_STAND_BLOCKING_ON_BACK_JANGO,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_CAL,     BOTH_STAND_BLOCKING_ON_BACK_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GRIEV,   BOTH_STAND_BLOCKING_ON_BACK_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_DOOKU,   BOTH_STAND_BLOCKING_ON_BACK_DOOKU,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_RIGHT,        BOTH_STAND_BLOCKING_ON_RIGHT,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_BEN,    BOTH_STAND_BLOCKING_ON_RIGHT_BEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_YODA,    BOTH_STAND_BLOCKING_ON_RIGHT_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  BOTH_STAND_BLOCKING_ON_RIGHT_VADER,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_REY,    BOTH_STAND_BLOCKING_ON_RIGHT_REY,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    BOTH_STAND_BLOCKING_ON_RIGHT_CAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT,         BOTH_STAND_BLOCKING_ON_LEFT,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_BEN,     BOTH_STAND_BLOCKING_ON_LEFT_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_YODA,    BOTH_STAND_BLOCKING_ON_LEFT_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_VADER,   BOTH_STAND_BLOCKING_ON_LEFT_VADER,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GALEN,   BOTH_STAND_BLOCKING_ON_LEFT_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_REY,     BOTH_STAND_BLOCKING_ON_LEFT_REY,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_CAL,     BOTH_STAND_BLOCKING_ON_LEFT_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,   BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,   BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_LEFT_ANI,     BOTH_STAND_BLOCKING_ON_LEFT_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_ANI,    BOTH_STAND_BLOCKING_ON_RIGHT_ANI,   qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK,    BOTH_STAND_BLOCKING_ON_DUAL_BACK,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL, BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,   BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT,    BOTH_STAND_BLOCKING_ON_DUAL_LEFT,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },

	{ BOTH_SABERDUALCROUCH,                BOTH_SABERDUALCROUCH,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_GALEN,                BOTH_SABERDUALCROUCH_GALEN,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_KOTOR,          BOTH_SABERDUALCROUCH_KOTOR,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_DF2,            BOTH_SABERDUALCROUCH_DF2,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH,               BOTH_SABERSTAFFCROUCH,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH_BDROID,               BOTH_SABERSTAFFCROUCH_BDROID,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH_KOTOR,         BOTH_SABERSTAFFCROUCH_KOTOR,                     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK2,                          BOTH_WALK2,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_LEFT2,                   BOTH_STRAFE_LEFT2,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STRAFE_RIGHT2,                  BOTH_STRAFE_RIGHT2,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_ANI,                      BOTH_WALK2_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_BEN,                      BOTH_WALK2_BEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_YODA,                     BOTH_WALK2_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_VADER,                    BOTH_WALK2_VADER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_GALEN,                    BOTH_WALK2_GALEN,                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_OBI3,                     BOTH_WALK2_OBI3,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_REN,                      BOTH_WALK2_REN,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_REY,                      BOTH_WALK2_REY,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_JANGO,                    BOTH_WALK2_JANGO,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_BDROID,                   BOTH_WALK2_BDROID,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_CAL,                      BOTH_WALK2_CAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_GRIEV,                    BOTH_WALK2_GRIEV,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_PAL,                      BOTH_WALK2_PAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_DOOKU,                    BOTH_WALK2_DOOKU,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_MAUL,                     BOTH_WALK2_MAUL,                                                        qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK_STAFF,                     BOTH_WALK_STAFF,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_AMD,                 BOTH_WALK_STAFF_AMD,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_BEN,                 BOTH_WALK_STAFF_BEN,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_PAL,                 BOTH_WALK_STAFF_PAL,                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_MAUL,                BOTH_WALK_STAFF_MAUL,                              qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK_DUAL,                      BOTH_WALK_DUAL,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_ANI,                  BOTH_WALK_DUAL_ANI,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_GALEN,                BOTH_WALK_DUAL_GALEN,                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_BDROID,               BOTH_WALK_DUAL_BDROID,                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_MAUL,                 BOTH_WALK_DUAL_MAUL,                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_AMD,                  BOTH_WALK_DUAL_AMD,                 qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_CROUCH1IDLE,                    -1,                                 qtrue, qtrue,  qfalse, qtrue, 0 }, // lightsaber path: only set saberMove if clientNum != 0

	{ BOTH_JUMP1,                          BOTH_JUMP1,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_ANI,                      BOTH_JUMP1_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_YODA,                     BOTH_JUMP1_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_VADER,                    BOTH_JUMP1_VADER,                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_GALEN,                    BOTH_JUMP1_GALEN,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_MAUL,                     BOTH_JUMP1_MAUL,                                                                           qtrue, qfalse, qfalse, qtrue, 0 },

	// -----------------------
	// Weapon-aware-only entries (original PM_TorsoAnimFromLegs when !weaponBusy)
	// requireNoWeaponBusy = qtrue, onlyForLightsaber = qfalse
	// -----------------------
	{ BOTH_RUN1,                           BOTH_RUN1,                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT1,                BOTH_RUNSTRAFE_LEFT1,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1,               BOTH_RUNSTRAFE_RIGHT1,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT1_STAFF,          BOTH_RUNSTRAFE_LEFT1_STAFF,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1_STAFF,         BOTH_RUNSTRAFE_RIGHT1_STAFF,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT1_DUAL,           BOTH_RUNSTRAFE_LEFT1_DUAL,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1_DUAL,          BOTH_RUNSTRAFE_RIGHT1_DUAL,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_ANI,                       BOTH_RUN1_ANI,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_BEN,                       BOTH_RUN1_BEN,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_YODA,                      BOTH_RUN1_YODA,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_VADER,                     BOTH_RUN1_VADER,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_PAL,                       BOTH_RUN1_PAL,                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_MAUL,                      BOTH_RUN1_MAUL,                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_OBI3,                      BOTH_RUN1_OBI3,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_REY,                       BOTH_RUN1_REY,                                                             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_BDROID,                    BOTH_RUN1_BDROID,                                                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_GRIEV,                     BOTH_RUN1_GRIEV,                                                           qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_SPRINT_SINGLE_LIGHTSABER,       BOTH_SPRINT_SINGLE_LIGHTSABER,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,   BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_ANI,    BOTH_SPRINT_STAFF_LIGHTSABER_ANI,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,  BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_BDROID, BOTH_SPRINT_STAFF_LIGHTSABER_BDROID,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_CAL,    BOTH_SPRINT_STAFF_LIGHTSABER_CAL,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_PAL,    BOTH_SPRINT_STAFF_LIGHTSABER_PAL,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,   BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,   BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_YODA,  BOTH_SPRINT_SINGLE_LIGHTSABER_YODA, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_VADER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN, BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,  BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REN,   BOTH_SPRINT_SINGLE_LIGHTSABER_REN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REY,   BOTH_SPRINT_SINGLE_LIGHTSABER_REY, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID, BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_CAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_CAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_PAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_PAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU, BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,  BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER,        BOTH_SPRINT_STAFF_LIGHTSABER,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER,         BOTH_SPRINT_DUAL_LIGHTSABER,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BEN,     BOTH_SPRINT_DUAL_LIGHTSABER_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,   BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,  BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_PAL,     BOTH_SPRINT_DUAL_LIGHTSABER_PAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,    BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,       qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_SPRINT,                         BOTH_SPRINT,                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BEN,                     BOTH_SPRINT_BEN,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_YODA,                    BOTH_SPRINT_YODA,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_VADER,                   BOTH_SPRINT_VADER,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GALEN,                   BOTH_SPRINT_GALEN,                                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BDROID,                  BOTH_SPRINT_BDROID,                                                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRIEV,                   BOTH_SPRINT_GRIEV,                                                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PAL,                     BOTH_SPRINT_PAL,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MAUL,                    BOTH_SPRINT_MAUL,                                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BAZOOKA,                 BOTH_SPRINT_BAZOOKA,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BAZOOKA_BDROID,                 BOTH_SPRINT_BAZOOKA_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BLASTER,                 BOTH_SPRINT_BLASTER,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BLASTER_BDROID,                 BOTH_SPRINT_BLASTER_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL,           BOTH_SPRINT_DOUBLE_PISTOL,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL_BDROID,           BOTH_SPRINT_DOUBLE_PISTOL_BDROID,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRENADE,                 BOTH_SPRINT_GRENADE,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRENADE_BDROID,                 BOTH_SPRINT_GRENADE_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_HEAVY,                   BOTH_SPRINT_HEAVY,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_HEAVY_BDROID,                   BOTH_SPRINT_HEAVY_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MINIGUN,                 BOTH_SPRINT_HEAVY,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MINIGUN_BDROID,                 BOTH_SPRINT_HEAVY_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PISTOL,                  BOTH_SPRINT_PISTOL,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PISTOL_BDROID,                  BOTH_SPRINT_PISTOL_BDROID,                 qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN2,                           BOTH_RUN2,                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT2,                BOTH_RUNSTRAFE_LEFT2,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT2,               BOTH_RUNSTRAFE_RIGHT2,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_ANI,                       BOTH_RUN2_ANI,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_GALEN,                     BOTH_RUN2_GALEN,                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_OBI3,                      BOTH_RUN2_OBI3,                                                             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_REN,                       BOTH_RUN2_REN,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_REY,                       BOTH_RUN2_REY,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_BDROID,                    BOTH_RUN2_BDROID,                                                           qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_CAL,                       BOTH_RUN2_CAL,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_GRIEV,                     BOTH_RUN2_GRIEV,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_DOOKU,                     BOTH_RUN2_DOOKU,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_BEN,                       BOTH_RUN2_BEN,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_YODA,                      BOTH_RUN2_YODA,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN4,                           BOTH_RUN4,                          qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN_STAFF,                      BOTH_RUN_STAFF,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_ANI,                  BOTH_RUN_STAFF_ANI,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_BEN,                  BOTH_RUN_STAFF_BEN,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_MAUL,                 BOTH_RUN_STAFF_MAUL,                                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_REY,                  BOTH_RUN_STAFF_REY,                                                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_BDROID,               BOTH_RUN_STAFF_BDROID,                                             qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN_DUAL,                       BOTH_RUN_DUAL,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_ANI,                   BOTH_RUN_DUAL_ANI,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_GALEN,                 BOTH_RUN_DUAL_GALEN,                                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_REY,                   BOTH_RUN_DUAL_REY,                                                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_BDROID,                BOTH_RUN_DUAL_BDROID,                                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_BEN,                   BOTH_RUN_DUAL_BEN,                  qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_JOG_BAZOOKA,                    BOTH_JOG_BAZOOKA,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BAZOOKA_GALEN,                    BOTH_JOG_BAZOOKA_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BLASTER,                    BOTH_JOG_BLASTER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BLASTER_GALEN,                    BOTH_JOG_BLASTER_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL,              BOTH_JOG_DOUBLE_PISTOL,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL_GALEN,              BOTH_JOG_DOUBLE_PISTOL_GALEN,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_GRENADE,                    BOTH_JOG_GRENADE,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_GRENADE_GALEN,                    BOTH_JOG_GRENADE_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_HEAVY,                      BOTH_JOG_HEAVY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_HEAVY_GALEN,                      BOTH_JOG_HEAVY_GALEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_MINIGUN,                    BOTH_JOG_HEAVY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_MINIGUN_GALEN,                    BOTH_JOG_HEAVY_GALEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_PISTOL,                     BOTH_JOG_PISTOL,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_PISTOL_GALEN,                     BOTH_JOG_PISTOL_GALEN,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_BLASTER,                    BOTH_RUN_BLASTER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DOUBLE_PISTOL,              BOTH_RUN_DOUBLE_PISTOL,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_HEAVY,                      BOTH_RUN_HEAVY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_MINIGUN,                    BOTH_RUN_MINIGUN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_PISTOL,                     BOTH_RUN_PISTOL,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT_BLASTER,            BOTH_STRAFE_LEFT_BLASTER,           qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT_BLASTER,           BOTH_STRAFE_RIGHT_BLASTER,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT_DOUBLE_PISTOL,      BOTH_STRAFE_LEFT_DOUBLE_PISTOL,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT_DOUBLE_PISTOL,     BOTH_STRAFE_RIGHT_DOUBLE_PISTOL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT_HEAVY,              BOTH_STRAFE_LEFT_HEAVY,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT_HEAVY,             BOTH_STRAFE_RIGHT_HEAVY,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT_PISTOL,             BOTH_STRAFE_LEFT_PISTOL,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT_PISTOL,            BOTH_STRAFE_RIGHT_PISTOL,           qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT_BLASTER,         BOTH_RUNSTRAFE_LEFT_BLASTER,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_BLASTER,        BOTH_RUNSTRAFE_RIGHT_BLASTER,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL,   BOTH_RUNSTRAFE_LEFT_DOUBLE_PISTOL,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL,  BOTH_RUNSTRAFE_RIGHT_DOUBLE_PISTOL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT_HEAVY,           BOTH_RUNSTRAFE_LEFT_HEAVY,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_HEAVY,          BOTH_RUNSTRAFE_RIGHT_HEAVY,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_LEFT_PISTOL,          BOTH_RUNSTRAFE_LEFT_PISTOL,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUNSTRAFE_RIGHT_PISTOL,         BOTH_RUNSTRAFE_RIGHT_PISTOL,        qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK1,                          BOTH_WALK1,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT1,                   BOTH_STRAFE_LEFT1,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT1,                  BOTH_STRAFE_RIGHT1,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT1_STAFF,             BOTH_STRAFE_LEFT1_STAFF,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT1_STAFF,            BOTH_STRAFE_RIGHT1_STAFF,           qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT1_DUAL,              BOTH_STRAFE_LEFT1_DUAL,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT1_DUAL,             BOTH_STRAFE_RIGHT1_DUAL,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_ANI,                      BOTH_WALK1_ANI,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_BEN,                      BOTH_WALK1_BEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_YODA,                     BOTH_WALK1_YODA,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_VADER,                    BOTH_WALK1_VADER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_GALEN,                    BOTH_WALK1_GALEN,                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_OBI3,                     BOTH_WALK1_OBI3,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_REN,                      BOTH_WALK1_REN,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_REY,                      BOTH_WALK1_REY,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_JANGO,                    BOTH_WALK1_JANGO,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_BDROID,                   BOTH_WALK1_BDROID,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_CAL,                      BOTH_WALK1_CAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_GRIEV,                    BOTH_WALK1_GRIEV,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_PAL,                      BOTH_WALK1_PAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_DOOKU,                    BOTH_WALK1_DOOKU,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_MAUL,                     BOTH_WALK1_MAUL,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BAZOOKA,                   BOTH_WALK_BAZOOKA,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BAZOOKA_BDROID,                   BOTH_WALK_BAZOOKA_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BLASTER,                   BOTH_WALK_BLASTER,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BLASTER_BDROID,                   BOTH_WALK_BLASTER_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL,             BOTH_WALK_DOUBLE_PISTOL,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL_BDROID,             BOTH_WALK_DOUBLE_PISTOL_BDROID,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_GRENADE,                   BOTH_WALK_GRENADE,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_GRENADE_BDROID,                   BOTH_WALK_GRENADE_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_HEAVY,                     BOTH_WALK_HEAVY,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_HEAVY_BDROID,                     BOTH_WALK_HEAVY_BDROID,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_MINIGUN,                   BOTH_WALK_HEAVY,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_MINIGUN_BDROID,                   BOTH_WALK_HEAVY_BDROID,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_PISTOL,                    BOTH_WALK_PISTOL,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_PISTOL_BDROID,                    BOTH_WALK_PISTOL_BDROID,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_STICK,                    BOTH_WALK1_STICK,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_STICK_YODA,               BOTH_WALK1_STICK_YODA,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_MENUIDLE1,                      BOTH_MENUIDLE1,                     qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON,              BOTH_STAND_BLOCKING_ON,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_ANI,          BOTH_STAND_BLOCKING_ON_ANI,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BEN,          BOTH_STAND_BLOCKING_ON_BEN,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_YODA,         BOTH_STAND_BLOCKING_ON_YODA,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_VADER,        BOTH_STAND_BLOCKING_ON_VADER,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_GALEN,        BOTH_STAND_BLOCKING_ON_GALEN,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_REY,          BOTH_STAND_BLOCKING_ON_REY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_JANGO,        BOTH_STAND_BLOCKING_ON_JANGO,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_CAL,          BOTH_STAND_BLOCKING_ON_CAL,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_GRIEV,        BOTH_STAND_BLOCKING_ON_GRIEV,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DOOKU,        BOTH_STAND_BLOCKING_ON_DOOKU,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL,         BOTH_STAND_BLOCKING_ON_DUAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BEN,     BOTH_STAND_BLOCKING_ON_DUAL_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_ANI,     BOTH_STAND_BLOCKING_ON_DUAL_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GALEN,   BOTH_STAND_BLOCKING_ON_DUAL_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_JANGO,   BOTH_STAND_BLOCKING_ON_DUAL_JANGO,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_CAL,     BOTH_STAND_BLOCKING_ON_DUAL_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,   BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_STAFF,        BOTH_STAND_BLOCKING_ON_STAFF,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_BEN,    BOTH_STAND_BLOCKING_ON_STAFF_BEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_MAUL,   BOTH_STAND_BLOCKING_ON_STAFF_MAUL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_CAL,    BOTH_STAND_BLOCKING_ON_STAFF_CAL,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,  BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,    qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_FORWARD,      BOTH_STAND_BLOCKING_ON_FORWARD,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_BEN,  BOTH_STAND_BLOCKING_ON_FORWARD_BEN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_ANI,  BOTH_STAND_BLOCKING_ON_FORWARD_ANI, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_YODA, BOTH_STAND_BLOCKING_ON_FORWARD_YODA, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_VADER, BOTH_STAND_BLOCKING_ON_FORWARD_VADER, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_REY,  BOTH_STAND_BLOCKING_ON_FORWARD_REY, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_CAL,  BOTH_STAND_BLOCKING_ON_FORWARD_CAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_BACK,         BOTH_STAND_BLOCKING_ON_BACK,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_BEN,     BOTH_STAND_BLOCKING_ON_BACK_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_ANI,     BOTH_STAND_BLOCKING_ON_BACK_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_YODA,    BOTH_STAND_BLOCKING_ON_BACK_YODA,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_VADER,   BOTH_STAND_BLOCKING_ON_BACK_VADER,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GALEN,   BOTH_STAND_BLOCKING_ON_BACK_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_REY,     BOTH_STAND_BLOCKING_ON_BACK_REY,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_JANGO,   BOTH_STAND_BLOCKING_ON_BACK_JANGO,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_CAL,     BOTH_STAND_BLOCKING_ON_BACK_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GRIEV,   BOTH_STAND_BLOCKING_ON_BACK_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_DOOKU,   BOTH_STAND_BLOCKING_ON_BACK_DOOKU,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_RIGHT,        BOTH_STAND_BLOCKING_ON_RIGHT,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_BEN,    BOTH_STAND_BLOCKING_ON_RIGHT_BEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_YODA,   BOTH_STAND_BLOCKING_ON_RIGHT_YODA,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_REY,    BOTH_STAND_BLOCKING_ON_RIGHT_REY,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT,         BOTH_STAND_BLOCKING_ON_LEFT,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_BEN,     BOTH_STAND_BLOCKING_ON_LEFT_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_YODA,    BOTH_STAND_BLOCKING_ON_LEFT_YODA,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_VADER,   BOTH_STAND_BLOCKING_ON_LEFT_VADER,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GALEN,   BOTH_STAND_BLOCKING_ON_LEFT_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_REY,     BOTH_STAND_BLOCKING_ON_LEFT_REY,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_CAL,     BOTH_STAND_BLOCKING_ON_LEFT_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,   BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,   BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_LEFT_ANI,     BOTH_STAND_BLOCKING_ON_LEFT_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_ANI,    BOTH_STAND_BLOCKING_ON_RIGHT_ANI,   qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK,    BOTH_STAND_BLOCKING_ON_DUAL_BACK,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL, BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,   BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT,    BOTH_STAND_BLOCKING_ON_DUAL_LEFT,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },

	{ BOTH_SABERDUALCROUCH,                BOTH_SABERDUALCROUCH,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_GALEN,                BOTH_SABERDUALCROUCH_GALEN,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_KOTOR,          BOTH_SABERDUALCROUCH_KOTOR,                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_DF2,            BOTH_SABERDUALCROUCH_DF2,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH,               BOTH_SABERSTAFFCROUCH,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH_BDROID,               BOTH_SABERSTAFFCROUCH_BDROID,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH_KOTOR,         BOTH_SABERSTAFFCROUCH_KOTOR,                     qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK2,                          BOTH_WALK2,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_LEFT2,                   BOTH_STRAFE_LEFT2,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STRAFE_RIGHT2,                  BOTH_STRAFE_RIGHT2,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_ANI,                      BOTH_WALK2_ANI,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_BEN,                      BOTH_WALK2_BEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_YODA,                     BOTH_WALK2_YODA,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_VADER,                    BOTH_WALK2_VADER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_GALEN,                    BOTH_WALK2_GALEN,                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_OBI3,                     BOTH_WALK2_OBI3,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_REN,                      BOTH_WALK2_REN,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_REY,                      BOTH_WALK2_REY,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_JANGO,                    BOTH_WALK2_JANGO,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_BDROID,                   BOTH_WALK2_BDROID,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_CAL,                      BOTH_WALK2_CAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_GRIEV,                    BOTH_WALK2_GRIEV,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_PAL,                      BOTH_WALK2_PAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_DOOKU,                    BOTH_WALK2_DOOKU,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_MAUL,                     BOTH_WALK2_MAUL,                                                        qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK_STAFF,                     BOTH_WALK_STAFF,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_AMD,                 BOTH_WALK_STAFF_AMD,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_BEN,                 BOTH_WALK_STAFF_BEN,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_PAL,                 BOTH_WALK_STAFF_PAL,                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_MAUL,                BOTH_WALK_STAFF_MAUL,                              qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK_DUAL,                      BOTH_WALK_DUAL,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_ANI,                  BOTH_WALK_DUAL_ANI,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_GALEN,                BOTH_WALK_DUAL_GALEN,                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_BDROID,               BOTH_WALK_DUAL_BDROID,                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_MAUL,                 BOTH_WALK_DUAL_MAUL,                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_AMD,                  BOTH_WALK_DUAL_AMD,                 qfalse, qfalse, qtrue, qfalse, 0 },

	// Jumps/swim for weaponBusy path
	{ BOTH_JUMP1,                          BOTH_JUMP1,                         qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_ANI,                      BOTH_JUMP1_ANI,                     qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_YODA,                     BOTH_JUMP1_YODA,                    qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_VADER,                    BOTH_JUMP1_VADER,                                      qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_GALEN,                    BOTH_JUMP1_GALEN,                                                        qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_MAUL,                     BOTH_JUMP1_MAUL,                                                                           qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_SWIM_IDLE1,                     BOTH_SWIM_IDLE1,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SWIMFORWARD,                    BOTH_SWIMFORWARD,                   qfalse, qfalse, qtrue, qfalse, 0 },
};

// Hold an NPC's gun aim pose while its weapon is busy (e.g. crouched and aiming) without starting
// it again: PM_TorsoAnimFromLegs runs first every frame and puts the legs anim on the torso as soon
// as the hold timer runs out, so setting the fire anim again replayed it every ~250 ms and the NPC
// looked like it was trying to shoot. The finished anim freezes on its last frame (the aim pose);
// real shots still restart it in PM_Weapon.
static void PM_HoldTorsoAimPose(pmove_t * pm, const int anim)
{
	if (pm_gunStanceTorsoLock)
	{
		return; // (it would keep the torso timer up)
	}
	if (pm->ps->torsoAnimTimer == -1)
	{
		return; // (2026-12-23) a script holds this pose until it says otherwise (SET_ANIM_HOLDTIME -1)
	}
	if (pm->ps->torsoAnim != anim)
	{
		PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	if (pm->ps->torsoAnimTimer < 100)
	{
		pm->ps->torsoAnimTimer = 100; // keep PM_TorsoAnimFromLegs (SETANIM_FLAG_NORMAL) from replacing it
	}
}

static void PM_ApplyTorsoMap(pmove_t * pm, qboolean weaponBusy, qboolean setSaberReadyOverride)
{
	const int legs = pm->ps->legsAnim;
	const size_t count = sizeof(g_torsoMap) / sizeof(g_torsoMap[0]);

	for (size_t i = 0; i < count; ++i) {
		const TorsoMapEntry& e = g_torsoMap[i];
		if (e.legsAnim != legs) {
			continue;
		}
		// Skip lightsaber-only rows when caller is NOT the lightsaber path
		if (e.onlyForLightsaber && !setSaberReadyOverride)
		{
			continue;
		}
		// honor requireNoWeaponBusy
		if (e.requireNoWeaponBusy && weaponBusy)
		{
			continue;
		}
		// apply torsoAnim if provided
		if (e.torsoAnim >= 0)
		{
			if (e.blendMs > 0)
			{
				PM_SetAnim(pm, SETANIM_TORSO, e.torsoAnim, SETANIM_FLAG_NORMAL, e.blendMs);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, e.torsoAnim, SETANIM_FLAG_NORMAL);
			}
		}
		// apply saber ready flag if requested
		if (setSaberReadyOverride || e.setSaberReady)
		{
			if (e.saberReadyClientNonZero)
			{
				if (pm->ps->clientNum != 0)
				{
					pm->ps->saberMove = LS_READY;
				}
			}
			else
			{
				pm->ps->saberMove = LS_READY;
			}
		}
		return;
	}

	// Fallback behavior: if no mapping matched, set torso = legsAnim like original code in many cases
	PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
}

// PM_TorsoAnimLightsaberFromLegs will be the only system used when all new anims are added and the new system is finished.
static void PM_TorsoAnimLightsaberFromLegs(pmove_t * pm)
{
	PM_ApplyTorsoMap(pm, qfalse, qtrue);
}

// PM_TorsoAnimFromLegs will be the only system used when all new anims are added and the new system is finished.
static void PM_TorsoAnimFromLegs(pmove_t * pm, qboolean weaponBusy)
{
	PM_ApplyTorsoMap(pm, weaponBusy, qfalse);
}

/*
-------------------------
PM_TorsoAnimLightsaber
-------------------------
*/

static void PM_TorsoAnimLightsaber()
{
	animFlags_t flags = PA_Animationstyletable(pm);
	// *********************************************************
	// WEAPON_READY
	// *********************************************************

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grip
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
	{
		//lightning
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grasp
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
	{
		//drain
		return;
	}

	if (pm->ps->saber[0].blade[0].active
		&& pm->ps->saber[0].blade[0].length < 3
		&& !(pm->ps->saberEventFlags & SEF_HITWALL)
		&& pm->ps->weaponstate == WEAPON_RAISING)
	{
		if (!G_IsRidingVehicle(pm->gent))
		{
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isYoda == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_YODA);
						}
					}
					else if (flags.isVader == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_VADER);
						}
					}
					else if (flags.isGalenMarek == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_GALEN);
						}
					}
					else if (flags.isKyloRen == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_REN);
						}
					}
					else if (flags.isCalKestis == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_CAL);
						}
					}
					else if (flags.isGrievous == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_GRIEV);
						}
					}
					else if (flags.isPalpatine == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_PAL);
						}
					}
					else if (flags.isCountDooku == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_DOOKU);
						}
					}
					else if (flags.isMaul == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_MAUL);
						}
					}
					else
					{
						PM_SetSaberMove(LS_DRAW);
					}
				}
				else
				{
					PM_SetSaberMove(LS_DRAW);
				}
			}
			else
			{
				if (g_SerenityJediEngineMode->integer)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						//AMD Mode
						if (!g_noIgniteTwirl->integer &&
							!is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !IsSurrendering(pm->gent)) //twirl on
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_YODA);
									}
								}
								else if (flags.isVader == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_VADER);
									}
								}
								else if (flags.isGalenMarek == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GALEN);
									}
								}
								else if (flags.isKyloRen == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_REN);
									}
								}
								else if (flags.isCalKestis == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_CAL);
									}
								}
								else if (flags.isGrievous == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GRIEV);
									}
								}
								else if (flags.isPalpatine == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_PAL);
									}
								}
								else if (flags.isCountDooku == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_DOOKU);
									}
								}
								else if (flags.isMaul == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_MAUL);
									}
								}
								else
								{
									PM_SetSaberMove(LS_DRAW);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV
								|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !IsSurrendering(pm->gent))
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
							{
								if (flags.isYoda == qtrue)
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
								}
								else
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
								}
							}
							else
							{
								if (!IsSurrendering(pm->gent))
								{
									PM_SetSaberMove(LS_READY);
								}
							}
						}
					}
					else
					{
						//MD Mode
						if (!g_noIgniteTwirl->integer &&
							!is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !IsSurrendering(pm->gent)) //twirl on
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_YODA);
									}
								}
								else if (flags.isVader == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_VADER);
									}
								}
								else if (flags.isGalenMarek == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GALEN);
									}
								}
								else if (flags.isKyloRen == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_REN);
									}
								}
								else if (flags.isCalKestis == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_CAL);
									}
								}
								else if (flags.isGrievous == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GRIEV);
									}
								}
								else if (flags.isPalpatine == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_PAL);
									}
								}
								else if (flags.isCountDooku == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_DOOKU);
									}
								}
								else if (flags.isMaul == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_MAUL);
									}
								}
								else
								{
									PM_SetSaberMove(LS_DRAW);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV
								|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !IsSurrendering(pm->gent))
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
							{
								if (flags.isYoda == qtrue)
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
								}
								else
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
								}
							}
							else
							{
								if (!IsSurrendering(pm->gent))
								{
									PM_SetSaberMove(LS_READY);
								}
							}
						}
					}
				}
				else
				{
					//JKA Mode
					if (!g_noIgniteTwirl->integer &&
						!is_holding_block_button_and_attack
						&& !is_holding_block_button
						&& !IsSurrendering(pm->gent)) //twirl on
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isYoda == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_YODA);
								}
							}
							else if (flags.isVader == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_VADER);
								}
							}
							else if (flags.isGalenMarek == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_GALEN);
								}
							}
							else if (flags.isKyloRen == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_REN);
								}
							}
							else if (flags.isCalKestis == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_CAL);
								}
							}
							else if (flags.isGrievous == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_GRIEV);
								}
							}
							else if (flags.isPalpatine == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_PAL);
								}
							}
							else if (flags.isCountDooku == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_DOOKU);
								}
							}
							else if (flags.isMaul == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_MAUL);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							PM_SetSaberMove(LS_DRAW);
						}
					}
					else
					{
						if ((pm->ps->legsAnim == BOTH_WALK_STAFF
							|| pm->ps->legsAnim == BOTH_WALK_DUAL
							|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
							|| pm->ps->legsAnim == BOTH_WALK1
							|| pm->ps->legsAnim == BOTH_WALK1_VADER
							|| pm->ps->legsAnim == BOTH_WALK1_GALEN
							|| pm->ps->legsAnim == BOTH_WALK1_OBI3
							|| pm->ps->legsAnim == BOTH_WALK1_REN
							|| pm->ps->legsAnim == BOTH_WALK1_REY
							|| pm->ps->legsAnim == BOTH_WALK1_JANGO
							|| pm->ps->legsAnim == BOTH_WALK1_BDROID
							|| pm->ps->legsAnim == BOTH_WALK1_CAL
							|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK1_PAL
							|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK1_MAUL
							|| pm->ps->legsAnim == BOTH_WALK1_YODA
							|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
							|| pm->ps->legsAnim == BOTH_WALKBACK1
							|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
							|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2
							|| pm->ps->legsAnim == BOTH_WALK2_VADER
							|| pm->ps->legsAnim == BOTH_WALK2_GALEN
							|| pm->ps->legsAnim == BOTH_WALK2_OBI3
							|| pm->ps->legsAnim == BOTH_WALK2_REN
							|| pm->ps->legsAnim == BOTH_WALK2_REY
							|| pm->ps->legsAnim == BOTH_WALK2_JANGO
							|| pm->ps->legsAnim == BOTH_WALK2_BDROID
							|| pm->ps->legsAnim == BOTH_WALK2_CAL
							|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2_PAL
							|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK2_MAUL
							|| pm->ps->legsAnim == BOTH_WALK2_YODA
							//////////////////////////////////////////
								// ANAKIN
							|| pm->ps->legsAnim == BOTH_WALK1_ANI
							|| pm->ps->legsAnim == BOTH_WALK2_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
							//////////////////////////////////////////
								// BENKENOBI
							|| pm->ps->legsAnim == BOTH_WALK1_BEN
							|| pm->ps->legsAnim == BOTH_WALK2_BEN
							|| pm->ps->legsAnim == BOTH_WALKBACK2
							|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
							|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV
							|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim)
							&& pm->ps->saberBlockingTime < cg.time
							&& !is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !is_walking_and_blocking
							&& !IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							int set_flags = SETANIM_FLAG_NORMAL;
							if (PM_LandingAnim(pm->ps->torsoAnim))
							{
								set_flags = SETANIM_FLAG_OVERRIDE;
							}
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
						{
							if (flags.isYoda == qtrue)
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
							}
							else
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
						}
						else
						{
							if (!IsSurrendering(pm->gent))
							{
								PM_SetSaberMove(LS_READY);
							}
						}
					}
				}
			}
		}
		return;
	}
	if (!pm->ps->SaberActive() && pm->ps->SaberLength())
	{
		if (!G_IsRidingVehicle(pm->gent))
		{
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isYoda == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_YODA);
						}
					}
					else if (flags.isVader == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_VADER);
						}
					}
					else if (flags.isGalenMarek == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_GALEN);
						}
					}
					else if (flags.isKyloRen == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_REN);
						}
					}
					else if (flags.isCalKestis == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_CAL);
						}
					}
					else if (flags.isPalpatine == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_PAL);
						}
					}
					else if (flags.isCountDooku == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_DOOKU);
						}
					}
					else if (flags.isMaul == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_MAUL);
						}
					}
					else
					{
						PM_SetSaberMove(LS_PUTAWAY);
					}
				}
				else
				{
					PM_SetSaberMove(LS_PUTAWAY);
				}
			}
			else
			{
				if (!g_noIgniteTwirl->integer && !IsSurrendering(pm->gent)) //twirl on
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isYoda == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_YODA);
							}
						}
						else if (flags.isVader == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_VADER);
							}
						}
						else if (flags.isGalenMarek == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_GALEN);
							}
						}
						else if (flags.isKyloRen == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_REN);
							}
						}
						else if (flags.isCalKestis == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_CAL);
							}
						}
						else if (flags.isPalpatine == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_PAL);
							}
						}
						else if (flags.isCountDooku == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_DOOKU);
							}
						}
						else if (flags.isMaul == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_MAUL);
							}
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY);
						}
					}
					else
					{
						PM_SetSaberMove(LS_PUTAWAY);
					}
				}
				else
				{
					if (!IsSurrendering(pm->gent))
					{
						if (g_SerenityJediEngineMode->integer)
						{
							if (g_SerenityJediEngineMode->integer == 2)
							{
								//AMD Mode
								if (!IsSurrendering(pm->gent))
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isYoda == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isVader == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isGalenMarek == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_JANGO, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_BDROID, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isCalKestis == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_CAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isGrievous == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_GRIEV, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isPalpatine == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isMaul == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									}
								}
							}
							else
							{
								//MD Mode
								//
							}
						}
						else
						{
							//JKA Mode
							//
						}
					}
				}
			}
		}
		return;
	}

	if (pm->ps->weaponTime > 0)
	{
		// weapon is already busy.
		if (pm->ps->torsoAnim == BOTH_TOSS1
			|| pm->ps->torsoAnim == BOTH_TOSS2)
		{
			//in toss
			if (!pm->ps->torsoAnimTimer)
			{
				//weird, get out of it, I guess
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
		}
		return;
	}

	if (pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		//ready
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer
			&& !is_holding_block_button))
		{
			//saber is on
			// Select the proper idle Lightsaber attack move from the chart.
			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						//This controls saber movement anims //JaceSolaris
						if ((pm->ps->legsAnim == BOTH_WALK_STAFF
							|| pm->ps->legsAnim == BOTH_WALK_DUAL
							|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
							|| pm->ps->legsAnim == BOTH_WALK1
							|| pm->ps->legsAnim == BOTH_WALK1_VADER
							|| pm->ps->legsAnim == BOTH_WALK1_GALEN
							|| pm->ps->legsAnim == BOTH_WALK1_OBI3
							|| pm->ps->legsAnim == BOTH_WALK1_REN
							|| pm->ps->legsAnim == BOTH_WALK1_REY
							|| pm->ps->legsAnim == BOTH_WALK1_JANGO
							|| pm->ps->legsAnim == BOTH_WALK1_BDROID
							|| pm->ps->legsAnim == BOTH_WALK1_CAL
							|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK1_PAL
							|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK1_MAUL
							|| pm->ps->legsAnim == BOTH_WALK1_YODA
							|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
							|| pm->ps->legsAnim == BOTH_WALKBACK1
							|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
							|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2
							|| pm->ps->legsAnim == BOTH_WALK2_VADER
							|| pm->ps->legsAnim == BOTH_WALK2_GALEN
							|| pm->ps->legsAnim == BOTH_WALK2_OBI3
							|| pm->ps->legsAnim == BOTH_WALK2_REN
							|| pm->ps->legsAnim == BOTH_WALK2_REY
							|| pm->ps->legsAnim == BOTH_WALK2_JANGO
							|| pm->ps->legsAnim == BOTH_WALK2_BDROID
							|| pm->ps->legsAnim == BOTH_WALK2_CAL
							|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2_PAL
							|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK2_MAUL
							|| pm->ps->legsAnim == BOTH_WALK2_YODA
							//////////////////////////////////////////
								// ANAKIN
							|| pm->ps->legsAnim == BOTH_WALK1_ANI
							|| pm->ps->legsAnim == BOTH_WALK2_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
							//////////////////////////////////////////
								// BENKENOBI
							|| pm->ps->legsAnim == BOTH_WALK1_BEN
							|| pm->ps->legsAnim == BOTH_WALK2_BEN
							|| pm->ps->legsAnim == BOTH_WALKBACK2
							|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
							|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV
							|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim)
							&& pm->ps->saberBlockingTime < cg.time
							&& !is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !is_walking_and_blocking
							&& !IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !
							IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetSaberMove(LS_READY);
						}
					}
				}
			}
		}
		else if (TorsoAgainstWindTest(pm->gent))
		{
		}
		else
		{
			// new method of handling torso anims based on legs anims, to allow for more fluid transitions between torso and legs anims
			PM_TorsoAnimLightsaberFromLegs(pm);// compiler limit hit moving to a helper function

			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						PM_SetSaberMove(LS_READY);
					}
				}
			}
		}
	}

	// *********************************************************
	// WEAPON_IDLE
	// *********************************************************

	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		gentity_t* gent = pm->gent;

		if (gent && TorsoAgainstWindTest(gent))
		{
			// wind anim active, do nothing else
		}
		else if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID || pm->ps->legsAnim == BOTH_GUARD_IDLE1_JANGO))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBattleDroid == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_BDROID, SETANIM_FLAG_NORMAL);
				}
				else if (flags.isJango == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_JANGO, SETANIM_FLAG_NORMAL);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND1IDLE1
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_MD
			|| (pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_GRIEV || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_MD)
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_DUELS
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_STAFF
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MD
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GON
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI3
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REY
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_BEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK_YODA
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_REB || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2P || pm->ps->legsAnim == TORSO_WEAPONIDLE2P_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID)
			|| pm->ps->legsAnim == BOTH_STANCE_MINIGUN
			|| pm->ps->legsAnim == BOTH_STANCE_READY_MINIGUN_IDLE
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_ANI
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_VADER
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_OBI
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_DF2
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_OBI3
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_REN
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_REY
			|| (pm->ps->legsAnim == BOTH_SABERDUALCROUCH || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_GALEN || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_DF2 || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_KOTOR)
			|| (pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH || pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH_KOTOR)
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL)
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else
		{
			qboolean saber_in_air = qtrue;

			if (pm->ps->saberInFlight)
			{
				if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
					pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
					PM_DodgeAnim(pm->ps->torsoAnim))
				{
					saber_in_air = qfalse;
				}

				if (pm->ps->saberEntityNum > 0 && pm->ps->saberEntityNum < ENTITYNUM_NONE)
				{
					gentity_t* saberEnt = &g_entities[pm->ps->saberEntityNum];

					if (saberEnt->inuse && saberEnt->s.pos.trType == TR_STATIONARY)
					{
						saber_in_air = qfalse;
					}
				}
			}

			if (pm->ps->saberInFlight &&
				saber_in_air &&
				(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
				{
					if (pm->ps->torsoAnim != BOTH_LOSE_SABER || !pm->ps->torsoAnimTimer)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isYoda == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isVader == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isGalenMarek == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isMaul == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else
			{
				// saber is on, idle logic
				if (gent && gent->client)
				{
					if (!G_InCinematicSaberAnim(gent))
					{
						gent->client->ps.SaberDeactivateTrail(0);
					}
				}

				if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
				{
					PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
				}
				else
				{
					if (PM_JumpingAnim(pm->ps->legsAnim) ||
						PM_LandingAnim(pm->ps->legsAnim) ||
						PM_InCartwheel(pm->ps->legsAnim) ||
						PM_FlippingAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
							pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
						{
							if (!pm->ps->useTime)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV
								|| PM_StrafeAnim(pm->ps->legsAnim)) // a walked side step keeps its own upper body (the run ones are PM_RunningAnim)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !(gent && IsSurrendering(gent)))
							{
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) &&
								pm->ps->saberBlockingTime < cg.time &&
								!(gent && IsSurrendering(gent)))
							{
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else
							{
								PM_SetSaberMove(LS_READY);
							}
						}
					}
				}
			}
		}
	}
}

static qboolean PM_IsPistoleer()
{
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_SBD_BLASTER:
	case WP_JAWA:
	case WP_REY:
	case WP_JANGO:
	case WP_CLONEPISTOL:
	case WP_REBELBLASTER:
	case WP_BLASTER_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_AllowedDualPistol()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
	case WP_REY:
	case WP_JANGO:
	case WP_CLONEPISTOL:
	case WP_REBELBLASTER:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean PM_CanAimGun()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
#else
qboolean PM_CanAimGun(void)
{
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
#endif
	case WP_BLASTER:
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
	case WP_REBELRIFLE:
	case WP_REY:
	case WP_JANGO:
	case WP_BOBA:
	case WP_CLONEPISTOL:
#ifdef SP_GAME
	case WP_BRYAR_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_BLASTER:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void PM_HandleGunnerAim(qboolean is_walking_and_blocking)
{
#else
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
	case WP_BRYAR_OLD:
		return qtrue;
	default:;
}
	return qfalse;
	}

void PM_HandleGunnerAim(qboolean is_walking_and_blocking)
{
#endif
	// Only apply to gunner-type weapons
	if (PM_CanAimGun() == qfalse)
	{
		return;
	}

	if (is_walking_and_blocking)
	{// If the player is walking and blocking, we want to apply any aim adjustments
		if (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
		{
			pm->ps->communicatingflags |= (1u << CF_AIMINGGUN);

#ifndef _CGAME
			if (pm->ps->clientNum >= 0 && pm->ps->clientNum < MAX_CLIENTS)
			{
				g_entities[pm->ps->clientNum].client->IsAiming = qtrue;
			}
#endif
		}
	}
}

// ============================================================================
// PM_RemoveGunnerAimFlag
//
// Clears all gunner aim-related flags (CF_AIMINGGUN).
// This helper is called whenever gunner aiming should stop.
// ============================================================================
void PM_RemoveGunnerAimFlag(qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm->ps
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlag ERROR: pm or pm->ps is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove sprint flags when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if any gunner aim flag is active
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			pm->ps->communicatingflags &= ~(1 << CF_AIMINGGUN);
#ifndef _CGAME
			g_entities[pm->ps->clientNum].client->IsAiming = qfalse;
#endif
		}
	}
}

#ifdef SP_GAME
/*
-------------------------
PM_TorsoAnimation
-------------------------
*/
extern qboolean G_BlastShielding(const gentity_t * ent); // g_combat.c

void PM_TorsoAnimation()
{
	animFlags_t flags = PA_Animationstyletable(pm);

	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;

	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		return;
	}

	if (pm->ps->pm_flags & PMF_STUCK_TO_WALL && PM_InLedgeMove(pm->ps->legsAnim) && PM_InLedgeMove(pm->ps->torsoAnim))
	{
		// on a ledge with a gun in his hand (the mantle keeps it): its ready and aim poses stay off the ledge clip
		return;
	}

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		return;
	}

	if (pm->ps->eFlags & EF_FORCE_DRAINED)
	{
		//being drained
		return;
	}
	if (pm->ps->forcePowersActive & 1 << FP_DRAIN
		&& pm->ps->forceDrainEntityNum < ENTITYNUM_WORLD)
	{
		//draining
		return;
	}

	if (pm->gent && pm->gent->NPC && pm->gent->NPC->scriptFlags & SCF_FORCED_MARCH)
	{
		return;
	}

	if (pm->gent != nullptr && pm->gent->client)
	{
		pm->gent->client->renderInfo.torsoFpsMod = 1.0f;
	}

	if (pm->gent && pm->ps && pm->ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		if (pm->gent->owner && pm->gent->owner->e_UseFunc == useF_emplaced_gun_use) //ugly way to tell, but...
		{
			//full body
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //SETANIM_FLAG_NORMAL
		}
		else
		{
			//torso
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//SETANIM_FLAG_NORMAL
		}
		return;
	}

	if (pm->ps->taunting > level.time)
	{
		gentity_t* gent = pm->gent;
		qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;

		if (hasClient && gent->client->NPC_class == CLASS_ALORA)
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_ALORA_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			gent->client->friendlyfaction == FACTION_NEUTRAL &&
			PM_HasAnimation(gent, BOTH_ENGAGETAUNT))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isCountDooku == qtrue)
				{
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			pm->ps->saberAnimLevel == SS_DUAL &&
			PM_HasAnimation(gent, BOTH_DUAL_TAUNT))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			pm->ps->saberAnimLevel == SS_STAFF &&
			PM_HasAnimation(gent, BOTH_STAFF_TAUNT))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient && PM_HasAnimation(gent, BOTH_GESTURE1))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			gent->client->ps.SaberActivateTrail(100);
		}

		return;
	}

	if (G_BlastShielding(pm->gent))
	{
		// arms before his face, an explosion near him: no idle or weapon pose over it
		return;
	}

	if (pm->ps->weapon == WP_SABER) // WP_LIGHTSABER
	{
		qboolean saber_in_air = qfalse;

		if (pm->ps->SaberLength() && !pm->ps->saberInFlight && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_TorsoAnimLightsaber();
		}
		else
		{
			if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grip
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grasp
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] >
				FORCE_LEVEL_1)
			{
				//lightning
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
			{
				//drain
				return;
			}

			saber_in_air = qtrue;

			if (PM_SaberInBrokenParry(pm->ps->saberMove) || pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
				PM_DodgeAnim(pm->ps->torsoAnim))
			{
				//we're stuck in a broken parry
				PM_TorsoAnimLightsaber();
			}
			else
			{
				if (pm->ps->saberEntityNum > 0 && pm->ps->saberEntityNum < ENTITYNUM_NONE)
				{
					gentity_t* saberEnt = &g_entities[pm->ps->saberEntityNum];

					if (saberEnt->inuse && saberEnt->s.pos.trType == TR_STATIONARY)
					{
						// The saber has landed and is not being pulled
						saber_in_air = qfalse;
					}
				}

				if (pm->ps->saberInFlight
					&& saber_in_air
					&& (!pm->ps->dualSabers //not using 2 sabers
						|| !pm->ps->saber[1].Active() //left one off
						|| pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE //not attacking
						|| (pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_GALEN || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_PAL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_MD) //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_YODA //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_VADER //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_GALEN //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_MAUL //not attacking
						|| (pm->ps->torsoAnim == BOTH_STAND1 || pm->ps->torsoAnim == BOTH_STAND1_BDROID) //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_DUELS //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_STAFF //not attacking
						|| pm->ps->torsoAnim == BOTH_STANDYODA_STICK //not attacking
						|| PM_RunningAnim(pm->ps->torsoAnim) //not attacking
						|| PM_WalkingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_JumpingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_SwimmingAnim(pm->ps->torsoAnim)))
				{
					if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
					{
						//don't interrupt a force power anim
						if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim) || !pm->ps->torsoAnimTimer)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isVader == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isGalenMarek == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isMaul == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
					}
				}
				else
				{
					if (PM_InSlopeAnim(pm->ps->legsAnim))
					{
						//HMM... this probably breaks the saber putaway and select anims
						if (pm->ps->SaberLength() > 0 && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
							BOTH_BUTTON_HOLD)
						{
							//using something
							if (!pm->ps->useTime)
							{
								//stopped holding it, release
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							} //else still holding, leave it as it is
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
					}
				}
			}
		}

		if (pm->ps->weaponTime <= 0 && (pm->ps->saberMove == LS_READY || pm->ps->SaberLength() == 0) && !saber_in_air)
		{
			TorsoAgainstWindTest(pm->gent);
		}
		return;
	}

	if (PM_ForceAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		//in a force anim, don't do a stand anim
		return;
	}

	// a kick (e.g. the crouched back kick) is a whole-body anim: while it plays, the gun torso code below must not
	// put the arms back in a weapon pose (crouched counts as "weapon busy" and forces TORSO_WEAPONREADY with override)
	if (PM_KickingAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		return;
	}

	qboolean weaponBusy = qfalse;
	// this is the ammount of time the gun is considered busy and stays in position after the last shot was fired

	if (pm->ps->weapon == WP_NONE)
	{
		weaponBusy = qfalse;
	}
	else if (pm->ps->weaponstate == WEAPON_FIRING || pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 2000 && cg.renderingThirdPerson && PM_IsPistoleer() && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && PM_IsPistoleer() && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 2000 && cg.renderingThirdPerson && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 4000 && !cg.renderingThirdPerson)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->weaponTime > 0)
	{
		weaponBusy = qtrue;
	}
	else if (pm->gent && pm->gent->client->fireDelay > 0)
	{
		weaponBusy = qtrue;
	}
	else if (TorsoAgainstWindTest(pm->gent))
	{
		return;
	}
	else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && cg.zoomTime > cg.time - 5000)
	{
		//if we used binoculars recently, aim weapon
		weaponBusy = qtrue;
		pm->ps->weaponstate = WEAPON_IDLE;
	}
	else if (pm->ps->pm_flags & PMF_DUCKED)
	{
		//ducking is considered on alert... plus looks stupid to have arms hanging down when crouched
		weaponBusy = qtrue;
	}

	// the player in one of his aimed weapon gaits (the gun held on target): the upper body plays the whole clip in every
	// weapon state, also while and after shooting - no aim pose, no fixed walking pose over it (DH 2026-11-29). A held
	// anim (reload, weapon change, pain) still runs out first (SETANIM_FLAG_NORMAL); aim mode and force powers as before
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& pm->ps->weapon != WP_NONE && pm->ps->weapon != WP_SABER && pm->ps->weapon != WP_MELEE
		&& PM_AimedWeaponGaitAnim(pm->ps->legsAnim)
		&& !is_walking_and_blocking
		&& !(pm->ps->forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_GRASP)))
	{
		PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
		if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
		{
			PM_RemoveGunnerAimFlag(qtrue);
		}
		return;
	}

	if (pm->ps->weapon == WP_NONE ||
		pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT
		&& !PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInReturn(pm->ps->saberMove)
		&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
	{
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1, SETANIM_FLAG_NORMAL);
		}
		else
		{//Used to default to both_stand1 which is an arms-down anim
			// new method of handling torso anims based on legs anims, to allow for more fluid transitions between torso and legs anims
			PM_TorsoAnimFromLegs(pm, weaponBusy);// compiler limit hit moving to a helper function

			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
			{
				//using something
				if (!pm->ps->useTime)
				{
					//stopped holding it, release
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				} //else still holding, leave it as it is
			}
			else if (pm->gent != nullptr
				&& (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
				&& pm->ps->weaponstate != WEAPON_CHARGING
				&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
				&& !PM_SaberInBounce(pm->ps->saberMove)
				&& !PM_SaberInReturn(pm->ps->saberMove)
				&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
			{
				//PLayer- temp hack for weapon frame
				if (PM_WalkingAnim(pm->ps->legsAnim) || PM_RunningAnim(pm->ps->legsAnim)
					|| PM_JumpingAnim(pm->ps->legsAnim) || PM_SwimmingAnim(pm->ps->legsAnim))
				{
					// moving: keep the torso PM_TorsoAnimFromLegs gave (the stand pose below locked the arms down at
					// his sides while walking with no weapon, melee or a gun in WEAPON_READY, e.g. after SET_WEAPON)
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
				{
					//ignore
				}
				else if (pm->ps->weapon == WP_MELEE)
				{
					//hehe
					if (pm->gent->client->NPC_class == CLASS_YODA)
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
					}
					else if (PM_CrouchAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
					}
				}
				else
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isBattleDroid == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
					}
				}
			}
			else if (PM_InSpecialJump(pm->ps->legsAnim))
			{
				//use legs anim
			}
			else
			{
				// NPC ready poses. This runs every frame while the weapon is ready, so never use
				// SETANIM_FLAG_RESTART here: it restarted the aim anim each frame and the upper body
				// stuttered until the NPC's first shot. The real shots restart it in PM_Weapon.
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER:
					if (pm->ps->saberMove > LS_NONE && pm->ps->saberMove < LS_MOVE_MAX)
					{
						PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
					}
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_SBD_BLASTER:
				case WP_JAWA:
				case WP_BLASTER_PISTOL:
				case WP_REBELBLASTER:
				case WP_REY:
				case WP_JANGO:
				case WP_CLONEPISTOL:
				case WP_DUAL_PISTOL:
				case WP_DUAL_CLONEPISTOL:
					if (!weaponBusy)
					{ // not shooting: hold the pistol ready pose, the anims below are fire anims
						if (pm->gent && pm->gent->weaponModel[1] > 0)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (pm->gent && pm->gent->weaponModel[1] > 0)
					{ //has a secondary weapon, so use the dual anims
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isJango == qtrue)
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL_JANGO);
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
						}
					}
					else
					{//single pistols
						PM_HoldTorsoAimPose(pm, BOTH_ATTACKJANGO);
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;
				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else if (PM_CrouchAnim(pm->ps->legsAnim))
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
							}
						}
						else
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;
				case WP_TUSKEN_STAFF:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_NOGHRI_STICK:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isBattleDroid == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
					}
					break;

				case WP_STUN_BATON:
				case WP_BOWCASTER:
					if (pm->gent->alt_fire)
					{ //alt fire
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
						}
					}
					else
					{ //normal fire
						if (cg.renderingThirdPerson)
						{ //third person
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
							}
						}
						else
						{ // first person
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);  // from center of body
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);  // from center of body
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);  // from center of body
							}
						}
					}
					break;

				case WP_CLONERIFLE:
				case WP_ROCKET_LAUNCHER:
				case WP_CONCUSSION:
				case WP_DEMP2:
				case WP_Z6_ROTARY_CANNON:
				case WP_FLECHETTE:
					if (weaponBusy)
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (PM_WalkingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
					{
						//
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BLASTER:
				case WP_THEFIRSTORDER:
				case WP_BOBA:
				case WP_REBELRIFLE:
				case WP_CLONECARBINE:
				case WP_BATTLEDROID:
				case WP_CLONECOMMANDO:

					if (!weaponBusy)
					{ // not shooting: hold the rifle ready pose, the anims below are fire anims (as in SJE)
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3_BDROID);
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4_BDROID);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK4);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
							}
						}
					}
					break;

				case WP_REPEATER:
					if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
					{
						if (pm->gent->alt_fire)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_DISRUPTOR:
				case WP_TUSKEN_RIFLE:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						|| PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running sniper weapon uses normal ready
						// 2026-11-10 (audit): "if (pm->ps->clientNum)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (pm->ps->clientNum)
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BOT_LASER:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isJango == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isCloneTrooper == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isRebels == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case WP_THERMAL:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						&& (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim)))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && (pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT))
						{//player pulling back to throw
							if (PM_StandingAnim(pm->ps->legsAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_THERMAL_READY, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->legsAnim == BOTH_THERMAL_READY)
							{//sigh... hold it so pm_footsteps doesn't override
								if (pm->ps->legsAnimTimer < 100)
								{
									pm->ps->legsAnimTimer = 100;
								}
							}
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_THERMAL_READY, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							if (weaponBusy)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY10, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				default:
					if (pm->gent->alt_fire)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				}
			}
		}
	}
	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID || pm->ps->legsAnim == BOTH_GUARD_IDLE1_JANGO))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBattleDroid == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_BDROID, SETANIM_FLAG_NORMAL);
				}
				else if (flags.isJango == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_JANGO, SETANIM_FLAG_NORMAL);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
		}
		else if (pm->ps->legsAnim == BOTH_STAND1IDLE1
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_MD
			|| (pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_GRIEV || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_MD)
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_DUELS
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_STAFF
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MD
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GON
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI3
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REY
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_BEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK_YODA
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_REB || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2P || pm->ps->legsAnim == TORSO_WEAPONIDLE2P_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID)
			|| pm->ps->legsAnim == BOTH_STANCE_MINIGUN
			|| pm->ps->legsAnim == BOTH_STANCE_READY_MINIGUN_IDLE)
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIM_IDLE1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIMFORWARD)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else if (PM_InSpecialJump(pm->ps->legsAnim))
		{
			//use legs anim
		}
		else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
		{
			//using something
			if (!pm->ps->useTime)
			{
				//stopped holding it, release
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			} //else still holding, leave it as it is
		}
		else
		{
			if (!weaponBusy
				&& (PM_RunningAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
				|| PM_JumpingAnim(pm->ps->legsAnim)
				|| PM_SwimmingAnim(pm->ps->legsAnim))
			{
				//running w/1-handed or light 2-handed weapon uses full-body anim if you're not using the weapon right now
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
			else
			{
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER: // WP_LIGHTSABER
					// Shouldn't get here, should go to TorsoAnimLightsaber
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_SBD_BLASTER:
				case WP_JAWA:
				case WP_BLASTER_PISTOL:
				case WP_REY:
				case WP_JANGO:
				case WP_CLONEPISTOL:
				case WP_DUAL_PISTOL:
				case WP_DUAL_CLONEPISTOL:
				case WP_REBELBLASTER:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{//dual pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL_JANGO);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //not busy, so just hold the idle anim
							if (cg.renderingThirdPerson)
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (is_walking_and_blocking == qtrue)
									{
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
											if (flags.isJango == qtrue)
											{
												PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
											}
											else
											{
												PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
											}
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
										}

										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
											if (flags.isJango == qtrue)
											{
												PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P_JANGO, SETANIM_FLAG_NORMAL);
											}
											else
											{
												PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
											}
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
										}

										if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{// First peraon duel pistols, so just hold the idle anim
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isCloneTrooper == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isRebels == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					else
					{//single pistols
						if (weaponBusy)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACKJANGO);

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //not busy, so just hold the idle anim
							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
									}

									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isCloneTrooper == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isRebels == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						//dual pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						//single pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;

				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							if (!PM_JumpingAnim(pm->ps->legsAnim)
								&& !PM_LandingAnim(pm->ps->legsAnim)
								&& !PM_InCartwheel(pm->ps->legsAnim)
								&& !PM_FlippingAnim(pm->ps->legsAnim))
							{
								if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
								}
								else if (PM_CrouchAnim(pm->ps->legsAnim))
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
								}
							}
						}
						else
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_TUSKEN_STAFF:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_NOGHRI_STICK:
					if (weaponBusy)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_STUN_BATON:
				case WP_BOWCASTER:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{ // weapon is busy, so don't change the anim
						if (pm->gent->alt_fire)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
						}
					}
					else
					{ // weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_CLONERIFLE:
				case WP_ROCKET_LAUNCHER:
				case WP_CONCUSSION:
				case WP_DEMP2:
				case WP_Z6_ROTARY_CANNON:
				case WP_FLECHETTE:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}

							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BLASTER:
				case WP_THEFIRSTORDER:
				case WP_BOBA:
				case WP_REBELRIFLE:
				case WP_CLONECARBINE:
				case WP_BATTLEDROID:
				case WP_CLONECOMMANDO:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
						}
					}
					else
					{// weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (pm->gent->client->NPC_class == CLASS_BATTLEDROID)
								{// battle droids aim from the hip, as they fire (BOTH_ATTACK3 above), not from the shoulder (DH 2026-11-08)
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1 && flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3_JANGO, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3, SETANIM_FLAG_NORMAL);
									}
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_REPEATER:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
					{
						if (pm->gent->alt_fire)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (weaponBusy)
						{
							if (cg.renderingThirdPerson)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}

									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_DISRUPTOR:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{ // weapon is busy, so don't change the anim
						if (pm->gent->alt_fire)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO); // from center of body
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP); // from center of body
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP); // from center of body
								}
							}
						}
					}
					else
					{ // weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_TUSKEN_RIFLE:
					// 2026-11-10 (audit): "if ((pm->ps->weaponstate != WEAPON_FIRING && pm->ps->weaponstate != WEAPON_CHARGING && pm->...)" had the same code in both branches; kept one
					if (pm->ps->clientNum)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}

						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_BOT_LASER:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isJango == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_JANGO);
						}
						else if (flags.isCloneTrooper == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_CLO);
						}
						else if (flags.isRebels == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_REB);
						}
						else
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
						}
					}
					else
					{
						PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
					}
					break;

				case WP_THERMAL:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE10, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				default:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						// 2026-11-10 (audit): "if (pm->gent->alt_fire)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						// 2026-11-10 (audit): "if (pm->gent->alt_fire)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				}
			}
		}
	}
}

//=========================================================================
// Anim checking utils
//=========================================================================

int PM_GetTurnAnim(const gentity_t * gent, const int anim)
{
	if (!gent)
	{
		return -1;
	}

	switch (anim)
	{
	case BOTH_STAND1: //# Standing idle: no weapon: hands down
	case BOTH_STAND1_BDROID:
	case BOTH_STAND9:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND1IDLE1: //# Random standing idle
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND2: //# Standing idle with a weapon
	case BOTH_STAND2_JKA: //# Standing idle with a weapon
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
		//
	case BOTH_STAND_BLOCKING_ON_FORWARD:
	case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
	case BOTH_STAND_BLOCKING_ON_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_YODA:
	case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
	case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
	case BOTH_STAND_BLOCKING_ON_BACK:
	case BOTH_STAND_BLOCKING_ON_BACK_ANI:
	case BOTH_STAND_BLOCKING_ON_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_BACK_YODA:
	case BOTH_STAND_BLOCKING_ON_BACK_VADER:
	case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_BACK_REY:
	case BOTH_STAND_BLOCKING_ON_BACK_JANGO:
	case BOTH_STAND_BLOCKING_ON_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT:
	case BOTH_STAND_BLOCKING_ON_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_YODA:
	case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
	case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_LEFT:
	case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
	case BOTH_STAND_BLOCKING_ON_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_YODA:
	case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
	case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_REY:
	case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
		//
	case BOTH_SABERFAST_STANCE:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERFAST_STANCE_JKA_GRIEV:
	case BOTH_SABERSLOW_STANCE:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_BEN: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_YODA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_VADER: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_ANI: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND2IDLE1: //# Random standing idle
	case BOTH_STAND2IDLE1_ANI: //# Random standing idle
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_MD:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_CAL:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND2IDLE1_BEN: //# Random standing idle
	case BOTH_STAND2IDLE2: //# Random standing idle
	case BOTH_STAND3: //# Standing hands behind back: at ease: etc.
	case BOTH_STAND3_BDROID:
	case BOTH_STAND3IDLE1: //# Random standing idle
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	case BOTH_STAND4: //# two handed: gun down: relaxed stand
	case BOTH_STAND5: //# standing idle, no weapon, hand down, back straight
	case BOTH_STAND5IDLE1:
	case BOTH_MENUIDLE1: //# Random standing idle
	case BOTH_MD_CIN_1:
	case BOTH_STAND6: //# one handed: gun at side: relaxed stand
	case BOTH_STAND2TO4: //# Transition from stand2 to stand4
	case BOTH_STAND4TO2: //# Transition from stand4 to stand2
	case BOTH_GESTURE1: //# Generic gesture: non-specific
	case BOTH_GESTURE2: //# Generic gesture: non-specific
	case BOTH_TALK1: //# Generic talk anim
	case BOTH_TALK2: //# Generic talk anim
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE2P_JANGO:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STANCE_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STAND_SABER_ON_IDLE:
	case BOTH_STAND_SABER_ON_IDLE_GRIEV:
	case BOTH_STAND_SABER_ON_IDLE_MD:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_SABERSINGLECROUCH:
	case BOTH_SABERSINGLECROUCH_ANI:
	case BOTH_SABERSINGLECROUCH_VADER:
	case BOTH_SABERSINGLECROUCH_OBI:
	case BOTH_SABERSINGLECROUCH_DF2:
	case BOTH_SABERSINGLECROUCH_OBI3:
	case BOTH_SABERSINGLECROUCH_REN:
	case BOTH_SABERSINGLECROUCH_REY:
	case BOTH_SABERDUALCROUCH:
	case BOTH_SABERDUALCROUCH_GALEN:
	case BOTH_SABERDUALCROUCH_KOTOR:
	case BOTH_SABERDUALCROUCH_DF2:
	case BOTH_SABERSTAFFCROUCH:
	case BOTH_SABERSTAFFCROUCH_BDROID:
	case BOTH_SABERSTAFFCROUCH_KOTOR:
	{
		if (PM_HasAnimation(gent, LEGS_TURN1))
		{
			return LEGS_TURN1;
		}
		return -1;
	}
	case BOTH_ATTACK1: //# Attack with generic 1-handed weapon
	case BOTH_ATTACK2: //# Attack with generic 2-handed weapon
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK2_REB:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID: //# Attack with heavy 2-handed weapon
	case BOTH_ATTACK4: //# Attack with ???`
	case BOTH_ATTACK4_BDROID:
	case BOTH_MELEE1: //# First melee attack
	case BOTH_MELEE2: //# Second melee attack
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_GUARD_LOOKAROUND1: //# Cradling weapon and looking around
	case BOTH_GUARD_IDLE1: //# Cradling weapon and standing
	case BOTH_GUARD_IDLE1_BDROID:
	case BOTH_GUARD_IDLE1_JANGO:
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_FP_JANGO:
	{
		if (PM_HasAnimation(gent, LEGS_TURN2))
		{
			return LEGS_TURN2;
		}
		return -1;
	}
	default:
		return -1;
	}
}

int PM_TurnAnimForLegsAnim(const gentity_t * gent, const int anim)
{
	if (!gent)
	{
		return -1;
	}

	switch (anim)
	{
	case BOTH_STAND1: //# Standing idle: no weapon: hands down
	case BOTH_STAND1_BDROID:
	case BOTH_STAND9:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND1IDLE1: //# Random standing idle
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND_SABER_ON_IDLE:
	case BOTH_STAND_SABER_ON_IDLE_GRIEV:
	case BOTH_STAND_SABER_ON_IDLE_MD:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE2P_JANGO:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STANCE_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND1))
		{
			return BOTH_TURNSTAND1;
		}
		return -1;
	}
	case BOTH_STAND2: //# Standing idle with a weapon
	case BOTH_STAND2_JKA:
	case BOTH_SABERFAST_STANCE:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
		//
	case BOTH_STAND_BLOCKING_ON_FORWARD:
	case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
	case BOTH_STAND_BLOCKING_ON_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_YODA:
	case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
	case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
	case BOTH_STAND_BLOCKING_ON_BACK:
	case BOTH_STAND_BLOCKING_ON_BACK_ANI:
	case BOTH_STAND_BLOCKING_ON_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_BACK_YODA:
	case BOTH_STAND_BLOCKING_ON_BACK_VADER:
	case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_BACK_REY:
	case BOTH_STAND_BLOCKING_ON_BACK_JANGO:
	case BOTH_STAND_BLOCKING_ON_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT:
	case BOTH_STAND_BLOCKING_ON_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_YODA:
	case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
	case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_LEFT:
	case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
	case BOTH_STAND_BLOCKING_ON_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_YODA:
	case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
	case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_REY:
	case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
		//
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERFAST_STANCE_JKA_GRIEV:
	case BOTH_SABERSLOW_STANCE:
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_BEN: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_YODA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_ANI: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND2IDLE1: //# Random standing idle
	case BOTH_STAND2IDLE1_ANI: //# Random standing idle
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_MD:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_CAL:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND2IDLE1_BEN: //# Random standing idle
	case BOTH_STAND2IDLE2: //# Random standing idle
	case BOTH_SABERSINGLECROUCH:
	case BOTH_SABERSINGLECROUCH_ANI:
	case BOTH_SABERSINGLECROUCH_VADER:
	case BOTH_SABERSINGLECROUCH_OBI:
	case BOTH_SABERSINGLECROUCH_DF2:
	case BOTH_SABERSINGLECROUCH_OBI3:
	case BOTH_SABERSINGLECROUCH_REN:
	case BOTH_SABERSINGLECROUCH_REY:
	case BOTH_SABERDUALCROUCH:
	case BOTH_SABERDUALCROUCH_GALEN:
	case BOTH_SABERDUALCROUCH_KOTOR:
	case BOTH_SABERDUALCROUCH_DF2:
	case BOTH_SABERSTAFFCROUCH:
	case BOTH_SABERSTAFFCROUCH_BDROID:
	case BOTH_SABERSTAFFCROUCH_KOTOR:
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND2))
		{
			return BOTH_TURNSTAND2;
		}
		return -1;
	}
	case BOTH_STAND3: //# Standing hands behind back: at ease: etc.
	case BOTH_STAND3_BDROID:
	case BOTH_STAND3IDLE1: //# Random standing idle
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND3))
		{
			return BOTH_TURNSTAND3;
		}
		return -1;
	}
	case BOTH_STAND4: //# two handed: gun down: relaxed stand
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND4))
		{
			return BOTH_TURNSTAND4;
		}
		return -1;
	}
	case BOTH_STAND5: //# standing idle, no weapon, hand down, back straight
	case BOTH_STAND5IDLE1:
	case BOTH_MENUIDLE1: //# Random standing idle
	{
		if (PM_HasAnimation(gent, BOTH_TURNSTAND5))
		{
			return BOTH_TURNSTAND5;
		}
		return -1;
	}
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	{
		if (PM_HasAnimation(gent, BOTH_TURNCROUCH1))
		{
			return BOTH_TURNCROUCH1;
		}
		return -1;
	}
	default:
		return -1;
	}
}

qboolean PM_InOnGroundAnim(playerState_t * ps)
{
	switch (ps->legsAnim)
	{
#else
qboolean PM_InOnGroundAnim(const int ps)
{
	switch (ps)
	{
#endif
	case BOTH_DEAD1:
	case BOTH_DEAD2:
	case BOTH_DEAD3:
	case BOTH_DEAD4:
	case BOTH_DEAD5:
	case BOTH_DEADFORWARD1:
	case BOTH_DEADBACKWARD1:
	case BOTH_DEADFORWARD2:
	case BOTH_DEADBACKWARD2:
	case BOTH_LYINGDEATH1:
	case BOTH_LYINGDEAD1:
	case BOTH_SLEEP1: //# laying on back-rknee up-rhand on torso
#ifdef SP_GAME
		return qtrue;
#endif
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
#ifdef SP_GAME
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_RELEASED:
		if (ps->legsAnimTimer < 500)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
#endif
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
#ifdef SP_GAME
		if (ps->legsAnimTimer > PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - 400)
		{
			//still pretty much horizontal at this point
			return qtrue;
		}
		break;
	default:;
	}

	return qfalse;
}

qboolean PM_InOnGroundAnims(const int anim)
{
	switch (anim)
	{
#else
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

// anims: the anim table the entity plays (G_EntAnims in the game). Not pm->animations: the only caller is NPC AI
// (SHR_InOnGroundAnims), which runs outside Pmove, where pm still points at the last Pmove's long-gone stack copy.
qboolean PM_InOnGroundAnims(const playerState_t * ps, const animation_t * anims)
{
	switch (ps->legsAnim)
	{
#endif
	case BOTH_DEAD1:
	case BOTH_DEAD2:
	case BOTH_DEAD3:
	case BOTH_DEAD4:
	case BOTH_DEAD5:
	case BOTH_DEADFORWARD1:
	case BOTH_DEADBACKWARD1:
	case BOTH_DEADFORWARD2:
	case BOTH_DEADBACKWARD2:
	case BOTH_LYINGDEATH1:
	case BOTH_LYINGDEAD1:
#ifndef SP_GAME
	case BOTH_PAIN2WRITHE1: //# Transition from upright position to writhing on ground anim
	case BOTH_WRITHING1: //# Lying on ground writhing in pain
	case BOTH_WRITHING1RLEG: //# Lying on ground writhing in pain: holding right leg
	case BOTH_WRITHING1LLEG: //# Lying on ground writhing in pain: holding left leg
	case BOTH_WRITHING2: //# Lying on stomach writhing in pain
	case BOTH_INJURED1: //# Lying down: against wall - can also be sleeping
	case BOTH_CRAWLBACK1: //# Lying on back: crawling backwards with elbows
	case BOTH_INJURED2: //# Injured pose 2
	case BOTH_INJURED3: //# Injured pose 3
	case BOTH_INJURED6: //# Injured pose 6
	case BOTH_INJURED6ATTACKSTART: //# Start attack while in injured 6 pose
	case BOTH_INJURED6ATTACKSTOP: //# End attack while in injured 6 pose
	case BOTH_INJURED6COMBADGE: //# Hit com badge while in injured 6 pose
	case BOTH_INJURED6POINT: //# Chang points to door while in injured state
#endif
	case BOTH_SLEEP1: //# laying on back-rknee up-rhand on torso
#ifndef SP_GAME
	case BOTH_SLEEP2: //# on floor-back against wall-arms crossed
	case BOTH_SLEEP5: //# Laying on side sleeping on flat surface
	case BOTH_SLEEP_IDLE1: //# rub face and nose while asleep from sleep pose 1
	case BOTH_SLEEP_IDLE2: //# shift position while asleep - stays in sleep2
	case BOTH_SLEEP1_NOSE: //# Scratch nose from SLEEP1 pose
	case BOTH_SLEEP2_SHIFT: //# Shift in sleep from SLEEP2 pose
	case BOTH_DOWNTOPRONE: //#
	case BOTH_PRONEIDLE: //#
	case BOTH_FIREPRONE: //#
		return qtrue;
#endif
	case BOTH_KNOCKDOWN1: //#
	case BOTH_KNOCKDOWN2: //#
	case BOTH_KNOCKDOWN3: //#
	case BOTH_KNOCKDOWN4: //#
	case BOTH_KNOCKDOWN5: //#
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
#ifndef SP_GAME
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_RELEASED:
		if (ps->legsTimer < 500)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsTimer < 300)
		{
			//pretty much horizontal by this point
			return qtrue;
		}
		break;
#endif
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
#ifdef SP_GAME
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

static qboolean PM_InSpecialDeathAnim()
{
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	switch (pm->ps->legsAnim)
	{
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean PM_InDeathAnim()
{
	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	//Purposely does not cover stumble death and fall death...
	switch (pm->ps->legsAnim)
	{
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:
		return PM_InSpecialDeathAnim();
	}
}
#else
	case BOTH_STANDFROMPRONE:
		if (anims && ps->legsTimer > (int)(anims[ps->legsAnim].numFrames * fabs((float)anims[ps->legsAnim].frameLerp)) - 400)
		{
			//still pretty much horizontal at this point
			return qtrue;
		}
		break;
	default:;
	}

	return qfalse;
}

qboolean BG_InRoll(const playerState_t * ps, const int anim)
{
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		if (ps->legsTimer > 0)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
#ifdef _CGAME
}
#else
}
#endif
#endif

static qboolean BG_InSpecialDeathAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean BG_InDeathAnim(const int anim)
{
	//Purposely does not cover stumble death and fall death...
	switch (anim)
	{
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:
		return BG_InSpecialDeathAnim(anim);
	}
}

#ifndef SP_GAME
qboolean PM_InKnockDownOnly(const int anim)
{
	switch (anim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_InSaberLockOld(const int anim)
{
	switch (anim)
	{
	case BOTH_BF2LOCK:
	case BOTH_BF1LOCK:
	case BOTH_CWCIRCLELOCK:
	case BOTH_CCWCIRCLELOCK:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

//Called only where pm is valid (not all require pm, but some do):
qboolean PM_InCartwheel(const int anim)
{
	switch (anim)
	{
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InButterfly(const int anim)
{
	switch (anim)
	{
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StandingAnim(const int anim)
{
	switch (anim)
	{
		// the gun stances of the weapon set (g_gunStance)
	case BOTH_STANCE_READY_BLASTER:
	case BOTH_STANCE_READY_BLASTER_IDLE:
	case BOTH_STANCE_READY_PISTOL:
	case BOTH_STANCE_READY_PISTOL_IDLE:
	case BOTH_STANCE_READY_DOUBLE_PISTOL:
	case BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE:
	case BOTH_STANCE_READY_HEAVY:
	case BOTH_STANCE_READY_HEAVY_IDLE:
	case BOTH_STANCE_READY_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STANCE_READY_BAZOOKA:
	case BOTH_STANCE_READY_BAZOOKA_IDLE:
	case BOTH_STANCE_READY_GRENADE:
	case BOTH_STANCE_READY_GRENADE_IDLE:
	case BOTH_STAND1:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND2:
	case BOTH_STAND3:
	case BOTH_STAND3_BDROID:
	case BOTH_STAND4:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND9:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_StandingidleAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERFAST_STANCE_JKA_GRIEV:
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_BEN:
	case BOTH_SABERSTAFF_STANCE_JKA: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_GALEN:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE: //saber staff style
	case BOTH_SABERSTAFF_WALK_STANCE_GALEN:
	case BOTH_SABERSTAFF_WALK_STANCE_BDROID:
	case BOTH_SABERSTAFF_WALK_STANCE_CAL:
	case BOTH_SABERSTAFF_WALK_STANCE_GRIEV:
	case BOTH_SABERSTAFF_WALK_STANCE_MAUL:
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_BEN: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_YODA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_ANI: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND1:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND9IDLE1_ANI: //# Random standing idle
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND2:
	case BOTH_STAND2_JKA:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2IDLE1_BEN:
	case BOTH_STAND2IDLE1_ANI: //# Random standing idle
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_MD:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_CAL:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND2IDLE2:
	case BOTH_STAND3:
	case BOTH_STAND3_BDROID:
	case BOTH_STAND3IDLE1:
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
	case BOTH_STAND4:
	case BOTH_STAND5:
	case BOTH_STAND5IDLE1:
	case BOTH_MENUIDLE1:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK5:
	case BOTH_ATTACK6:
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE2P_JANGO:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STANCE_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STAND_SABER_ON_IDLE:
	case BOTH_STAND_SABER_ON_IDLE_GRIEV:
	case BOTH_STAND_SABER_ON_IDLE_MD:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND9:
	case BOTH_SABERSINGLECROUCH:
	case BOTH_SABERSINGLECROUCH_ANI:
	case BOTH_SABERSINGLECROUCH_VADER:
	case BOTH_SABERSINGLECROUCH_OBI:
	case BOTH_SABERSINGLECROUCH_DF2:
	case BOTH_SABERSINGLECROUCH_OBI3:
	case BOTH_SABERSINGLECROUCH_REN:
	case BOTH_SABERSINGLECROUCH_REY:
	case BOTH_SABERDUALCROUCH:
	case BOTH_SABERDUALCROUCH_GALEN:
	case BOTH_SABERDUALCROUCH_KOTOR:
	case BOTH_SABERDUALCROUCH_DF2:
	case BOTH_SABERSTAFFCROUCH:
	case BOTH_SABERSTAFFCROUCH_BDROID:
	case BOTH_SABERSTAFFCROUCH_KOTOR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StandingAtReadyAnim(const int anim)
{
	switch (anim)
	{
#else
qboolean PM_StandingAtReadyAnim(const int anim)
{
	switch (BG_UnstyleAnim(anim))
	{
	case BOTH_STANDMELEE:
#endif
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
#ifdef SP_GAME
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
#else
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style
	case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERDESANN_STANCE: //desann saber style
#endif
	case BOTH_SABERFAST_STANCE_JKA:
#ifdef SP_GAME
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERFAST_STANCE_JKA_GRIEV:
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
#endif
	case BOTH_SABERSLOW_STANCE_JKA:
#ifdef SP_GAME
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_BEN:
	case BOTH_SABERSTAFF_STANCE_JKA: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_GALEN:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE: //saber staff style
	case BOTH_SABERSTAFF_WALK_STANCE_GALEN:
	case BOTH_SABERSTAFF_WALK_STANCE_BDROID:
	case BOTH_SABERSTAFF_WALK_STANCE_CAL:
	case BOTH_SABERSTAFF_WALK_STANCE_GRIEV:
	case BOTH_SABERSTAFF_WALK_STANCE_MAUL:
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_BEN: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_YODA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_VADER:
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_ANI: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STAND1:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND1IDLE1_YODA:
	case BOTH_STAND1IDLE1_VADER:
	case BOTH_STAND1IDLE1_GALEN:
	case BOTH_STAND1IDLE1_JANGO:
	case BOTH_STAND1IDLE1_BDROID:
	case BOTH_STAND1IDLE1_CAL:
	case BOTH_STAND1IDLE1_GRIEV:
	case BOTH_STAND1IDLE1_PAL:
	case BOTH_STAND1IDLE1_MAUL:
	case BOTH_STAND9IDLE1:
	case BOTH_STAND9IDLE1_ANI:
	case BOTH_STAND9IDLE1_MD:
	case BOTH_STAND2:
	case BOTH_STAND2_JKA:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2IDLE1_BEN:
	case BOTH_STAND2IDLE1_ANI:
	case BOTH_STAND2IDLE1_VADER:
	case BOTH_STAND2IDLE1_GALEN:
	case BOTH_STAND2IDLE1_MD:
	case BOTH_STAND2IDLE1_LUKE:
	case BOTH_STAND2IDLE1_GON:
	case BOTH_STAND2IDLE1_MACE:
	case BOTH_STAND2IDLE1_OBI:
	case BOTH_STAND2IDLE1_KOTOR:
	case BOTH_STAND2IDLE1_DF2:
	case BOTH_STAND2IDLE1_OBI3:
	case BOTH_STAND2IDLE1_REN:
	case BOTH_STAND2IDLE1_REY:
	case BOTH_STAND2IDLE1_CAL:
	case BOTH_STAND2IDLE1_PAL:
	case BOTH_STAND2IDLE2:
	case BOTH_STAND3:
	case BOTH_STAND3_BDROID:
	case BOTH_STAND3IDLE1:
	case BOTH_STAND3IDLE1_BDROID:
	case BOTH_STAND3IDLE1_JANGO:
#else
	case BOTH_SABERSTAFF_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERTAVION_STANCE_JKA:
	case BOTH_SABERDESANN_STANCE_JKA:
	case BOTH_SABERSTANCE_STANCE: //similar to stand2
	case BOTH_SABERYODA_STANCE: //YODA saber style
	case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
	case BOTH_SABERDUAL_STANCE_ALT: //alt dual
	case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
	case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
	case BOTH_SABEROBI_STANCE: //obiwan
	case BOTH_SABEREADY_STANCE: //ready
	case BOTH_SABER_REY_STANCE: //rey
	case BOTH_STAND1:
	case BOTH_STAND1IDLE1:
	case BOTH_STAND2:
	case BOTH_STAND2IDLE1:
	case BOTH_STAND2IDLE2:
	case BOTH_STAND3:
	case BOTH_STAND3IDLE1:
#endif
	case BOTH_STAND4:
	case BOTH_STAND5:
	case BOTH_STAND5IDLE1:
	case BOTH_MENUIDLE1:
#ifdef SP_GAME
	case BOTH_STANDYODA_STICK:
	case BOTH_STANDYODAIDLE_STICK:
	case BOTH_STANDYODAIDLE_STICK_YODA:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE2P_JANGO:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONIDLE4_BDROID:
	case BOTH_STANCE_MINIGUN:
	case BOTH_STANCE_READY_MINIGUN_IDLE:
	case BOTH_STAND9:
	case BOTH_STAND_SABER_ON_IDLE:
	case BOTH_STAND_SABER_ON_IDLE_GRIEV:
	case BOTH_STAND_SABER_ON_IDLE_MD:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_SABERSINGLECROUCH:
	case BOTH_SABERSINGLECROUCH_ANI:
	case BOTH_SABERSINGLECROUCH_VADER:
	case BOTH_SABERSINGLECROUCH_OBI:
	case BOTH_SABERSINGLECROUCH_DF2:
	case BOTH_SABERSINGLECROUCH_OBI3:
	case BOTH_SABERSINGLECROUCH_REN:
	case BOTH_SABERSINGLECROUCH_REY:
	case BOTH_SABERDUALCROUCH:
	case BOTH_SABERDUALCROUCH_GALEN:
	case BOTH_SABERDUALCROUCH_KOTOR:
	case BOTH_SABERDUALCROUCH_DF2:
	case BOTH_SABERSTAFFCROUCH:
	case BOTH_SABERSTAFFCROUCH_BDROID:
	case BOTH_SABERSTAFFCROUCH_KOTOR:
#else
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE4:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_InAirKickingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_A7_KICK_F_AIR:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean PM_KickingAnim(const int anim)
{
#else
qboolean PM_KickingAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	switch (anim)
	{
	case BOTH_A7_KICK_F:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_A7_KICK_B:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
		//NOT a kick, but acts like one:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_SLAP_L_GALEN:
		//NOT kicks, but do kick traces anyway
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case MELEE_STANCE_HOLD_LT:
	case MELEE_STANCE_HOLD_RT:
	case MELEE_STANCE_HOLD_BL:
	case MELEE_STANCE_HOLD_BR:
	case MELEE_STANCE_HOLD_B:
	case MELEE_STANCE_HOLD_T:
	case BOTH_TUSKENLUNGE1:
	case BOTH_TUSKENATTACK1:
	case BOTH_TUSKENATTACK2:
	case BOTH_TUSKENATTACK3:
		return qtrue;
	default:
		return PM_InAirKickingAnim(anim);
	}
}

#ifdef SP_GAME
qboolean PM_StabDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_LungRollAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_STAB:
	case BOTH_LUNGE2_B__T_:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_GoingToAttackDown(const playerState_t * ps)
{
	if (PM_StabDownAnim(ps->torsoAnim) //stabbing downward
		|| ps->saberMove == LS_A_LUNGE //lunge
		|| ps->saberMove == LS_A_JUMP_T__B_ //death from above
		|| ps->saberMove == LS_A_T2B //attacking top to bottom
		|| ps->saberMove == LS_S_T2B //starting at attack downward
		|| PM_SaberInTransition(ps->saberMove) && saberMoveData[ps->saberMove].endQuad == Q_T)
		//transitioning to a top to bottom attack
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_ForceUsingSaberAnim(const int anim)
{
#else
qboolean PM_StabDownAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
	switch (anim)
	{
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_BACKHAND:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
	case BOTH_SMASHDOWN_DUAL:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef _CGAME
static qboolean PM_GoingToAttackDown(const playerState_t * ps)
{
#else
qboolean PM_GoingToAttackDown(const playerState_t * ps)
{
#endif
	//racc - is the given ps in an animation that is about to attack the ground?
	if (PM_StabDownAnim(ps->torsoAnim) //stabbing downward
		|| ps->saberMove == LS_A_LUNGE //lunge
		|| ps->saberMove == LS_A_JUMP_T__B_ //death from above
		|| ps->saberMove == LS_A_JUMP_PALP_ //death from above
		|| ps->saberMove == LS_A_T2B //attacking top to bottom
		|| ps->saberMove == LS_S_T2B //starting at attack downward
		|| PM_SaberInTransition(ps->saberMove) && saberMoveData[ps->saberMove].endQuad == Q_T)
		//transitioning to a top to bottom attack
	{
		return qtrue;
	}
	return qfalse;
}

qboolean PM_ForceUsingSaberAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // a character's own saber anims count as the base anim
#endif
	//saber/acrobatic anims that should prevent you from recharging force power while you're in them...
	switch (anim)
	{
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_FORCELEAP2_T__B_:
#ifdef SP_GAME
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCELONGLEAP_ATTACK:
#else
	case BOTH_FORCELEAP_PALP:
	case BOTH_JUMPATTACK6:
	case BOTH_GRIEVOUS_LUNGE:
	case BOTH_JUMPATTACK7:
	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCELONGLEAP_ATTACK2:
	case BOTH_FORCEJUMPDASH_START:
#endif
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FORCEWALLREBOUND_FORWARD:
	case BOTH_FORCEWALLREBOUND_LEFT:
	case BOTH_FORCEWALLREBOUND_BACK:
	case BOTH_FORCEWALLREBOUND_RIGHT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
#endif
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_YODA_SPECIAL:
#endif
		//////////////////////////////////////////

	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
#ifndef SP_GAME
	case BOTH_ALORA_FLIP_B_MD2:
#endif
	case BOTH_ALORA_FLIP_B:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FORCEJUMP1:
	case BOTH_FORCEJUMP1_JKA:
#ifdef SP_GAME
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
#else
	case BOTH_FORCEJUMP2:
#endif
	case BOTH_FORCEINAIR1:
	case BOTH_FORCELAND1:
#ifdef SP_GAME
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
#endif
	case BOTH_FORCEJUMPBACK1:
	case BOTH_FORCEINAIRBACK1:
	case BOTH_FORCELANDBACK1:
	case BOTH_FORCEJUMPLEFT1:
	case BOTH_FORCEINAIRLEFT1:
	case BOTH_FORCELANDLEFT1:
	case BOTH_FORCEJUMPRIGHT1:
	case BOTH_FORCEINAIRRIGHT1:
	case BOTH_FORCELANDRIGHT1:
	case BOTH_FLIP_F:
#ifdef SP_GAME
	case BOTH_FLIP_F_ANI:
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_L_ANI:
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R:
	case BOTH_FLIP_R_ANI:
	case BOTH_FLIP_R_GALEN:
#else
	case BOTH_FLIP_B:
	case BOTH_FLIP_L:
	case BOTH_FLIP_R:
	case BOTH_ALORA_FLIP_1_MD2:
	case BOTH_ALORA_FLIP_2_MD2:
	case BOTH_ALORA_FLIP_3_MD2:
#endif
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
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
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_WALL_FLIP_BACK2:
	case BOTH_SPIN1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_DEFLECTSLASH__R__L_FIN:
	case BOTH_ARIAL_F1:
#ifdef SP_GAME
	case BOTH_DASH_L:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R:
	case BOTH_DASH_R_GALEN:
	case BOTH_GRAPPLE_PULL:
	case BOTH_GRAPPLE_PULL_GALEN:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean G_HasKnockdownAnims(const gentity_t * ent)
{
	if (PM_HasAnimation(ent, BOTH_KNOCKDOWN1)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN2)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN3)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN4)
		&& PM_HasAnimation(ent, BOTH_KNOCKDOWN5)
		&& PM_HasAnimation(ent, BOTH_SLAPDOWNRIGHT)
		&& PM_HasAnimation(ent, BOTH_SLAPDOWNLEFT))
	{
		return qtrue;
	}
	return qfalse;
}
#endif

qboolean PM_InAttackRoll(const int anim)
{
	//racc - anim in a melee attack roll.
	switch (anim)
	{
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_LockedAnim(const int anim)
{
	//anims that can *NEVER* be overridden, regardless
	switch (anim)
	{
	case BOTH_KYLE_PA_1:
	case BOTH_KYLE_PA_2:
	case BOTH_KYLE_PA_3:
	case BOTH_PLAYER_PA_1:
	case BOTH_PLAYER_PA_2:
	case BOTH_PLAYER_PA_3:
	case BOTH_PLAYER_PA_3_FLY:
	case BOTH_TAVION_SCEPTERGROUND:
#ifdef SP_GAME
	case BOTH_SMASHDOWN_DUAL:
#endif
	case BOTH_TAVION_SWORDPOWER:
	case BOTH_SCEPTER_START:
	case BOTH_SCEPTER_HOLD:
	case BOTH_SCEPTER_STOP:
		//grabbed by wampa
	case BOTH_GRABBED: //#
	case BOTH_RELEASED: //#	when Wampa drops player, transitions into fall on back
	case BOTH_HANG_IDLE: //#
	case BOTH_HANG_ATTACK: //#
	case BOTH_HANG_PAIN: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_FaceProtectAnim(const int anim)
{
	//Protect face against lightning and fire
	switch (anim)
	{
#ifdef SP_GAME
	case BOTH_WIND:
		return qtrue;
	default:;
	}
	return qfalse;
}
#else
	case BOTH_FACEPROTECT:
		return qtrue;
	default:;
}
	return qfalse;
}

int SabBeh_AnimateMassiveDualSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H6_S6_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H6_S6_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H6_S6_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H6_S6_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H6_S6_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H6_S6_B_;
	default:;
	}
	return anim;
}

int SabBeh_AnimateMassiveStaffSlowBounce(const int anim)
{
	switch (anim)
	{
	case BOTH_H1_S1_T_:
		return BOTH_H7_S7_T_;
	case BOTH_H1_S1_TR:
		return BOTH_H7_S7_TR;
	case BOTH_H1_S1_TL:
		return BOTH_H7_S7_TL;
	case BOTH_H1_S1_BR:
		return BOTH_H7_S7_BR;
	case BOTH_H1_S1_BL:
		return BOTH_H7_S7_BL;
	case BOTH_H1_S1_B_:
		return BOTH_H7_S7_B_;
	default:;
	}
	return anim;
}

qboolean PM_InRollComplete(const playerState_t * ps, const int anim)
{
	switch (anim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
		if (ps->legsTimer < 1)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}

// A style's own staff kata that stands in place (Starkiller's BOTH_A7_SOULCAL_GALEN, a Force Unleashed combo,
// 09.12.2026; SP G_StaffKataInPlace): JKA's push forward, its jump, its kick and its roll out are timed for Raven's clip
// and have nothing to go with in this one. (A style's copy of the Master set plays NAME_<SET>'s frames for NAME, so the
// legs hold the base name.)
qboolean BG_StaffKataInPlace(const animation_t * animations, const int legsAnim)
{
	if (!animations || (legsAnim != BOTH_A7_SOULCAL && legsAnim != BOTH_A7_SOULCAL_GALEN))
	{
		return qfalse;
	}
	return animations[BOTH_A7_SOULCAL_GALEN].numFrames > 0
		&& animations[legsAnim].numFrames == animations[BOTH_A7_SOULCAL_GALEN].numFrames
		&& animations[legsAnim].firstFrame == animations[BOTH_A7_SOULCAL_GALEN].firstFrame
		? qtrue
		: qfalse;
}
#endif

qboolean PM_SuperBreakLoseAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_S_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_S_S_S_SB_1_L: //super break I lost
	case BOTH_LK_S_S_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_T_SB_1_L: //super break I lost
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SuperBreakWinAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_W: //super break I won
	case BOTH_LK_S_DL_T_SB_1_W: //super break I won
	case BOTH_LK_S_ST_S_SB_1_W: //super break I won
	case BOTH_LK_S_ST_T_SB_1_W: //super break I won
	case BOTH_LK_S_S_S_SB_1_W: //super break I won
	case BOTH_LK_S_S_T_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_S_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_T_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_S_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_T_SB_1_W: //super break I won
	case BOTH_LK_DL_S_S_SB_1_W: //super break I won
	case BOTH_LK_DL_S_T_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_S_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_T_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_S_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_T_SB_1_W: //super break I won
	case BOTH_LK_ST_S_S_SB_1_W: //super break I won
	case BOTH_LK_ST_S_T_SB_1_W: //super break I won
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberLockBreakAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BF1BREAK:
	case BOTH_BF2BREAK:
	case BOTH_CWCIRCLEBREAK:
	case BOTH_CCWCIRCLEBREAK:
	case BOTH_LK_S_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_S_DL_S_B_1_W: //normal break I won
	case BOTH_LK_S_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_S_DL_T_B_1_W: //normal break I won
	case BOTH_LK_S_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_S_ST_S_B_1_W: //normal break I won
	case BOTH_LK_S_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_S_ST_T_B_1_W: //normal break I won
	case BOTH_LK_S_S_S_B_1_L: //normal break I lost
	case BOTH_LK_S_S_S_B_1_W: //normal break I won
	case BOTH_LK_S_S_T_B_1_L: //normal break I lost
	case BOTH_LK_S_S_T_B_1_W: //normal break I won
	case BOTH_LK_DL_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_DL_S_B_1_W: //normal break I won
	case BOTH_LK_DL_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_DL_T_B_1_W: //normal break I won
	case BOTH_LK_DL_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_ST_S_B_1_W: //normal break I won
	case BOTH_LK_DL_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_ST_T_B_1_W: //normal break I won
	case BOTH_LK_DL_S_S_B_1_L: //normal break I lost
	case BOTH_LK_DL_S_S_B_1_W: //normal break I won
	case BOTH_LK_DL_S_T_B_1_L: //normal break I lost
	case BOTH_LK_DL_S_T_B_1_W: //normal break I won
	case BOTH_LK_ST_DL_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_DL_S_B_1_W: //normal break I won
	case BOTH_LK_ST_DL_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_DL_T_B_1_W: //normal break I won
	case BOTH_LK_ST_ST_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_ST_S_B_1_W: //normal break I won
	case BOTH_LK_ST_ST_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_ST_T_B_1_W: //normal break I won
	case BOTH_LK_ST_S_S_B_1_L: //normal break I lost
	case BOTH_LK_ST_S_S_B_1_W: //normal break I won
	case BOTH_LK_ST_S_T_B_1_L: //normal break I lost
	case BOTH_LK_ST_S_T_B_1_W: //normal break I won
#ifdef SP_GAME
		return static_cast<qboolean>(PM_SuperBreakLoseAnim(anim) || PM_SuperBreakWinAnim(anim));
	default:;
	}
	return qfalse;
}
#else
		return qtrue;
	default:;
}
	return PM_SuperBreakLoseAnim(anim) || PM_SuperBreakWinAnim(anim);
	}
#endif

qboolean PM_GetupAnimNoMove(const int legs_anim)
{
	switch (legs_anim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KnockDownAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifndef SP_GAME
qboolean BG_KnockDownAnim(const int anim)
{
	//racc - is this a "normal" knockdown animation?
	switch (anim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		return qtrue;
	default:;
	}
	return qfalse;
}
#endif

qboolean PM_DeathCinAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_StaggerAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BASHED1:
	case BOTH_H1_S1_T_:
	case BOTH_H1_S1_TR:
	case BOTH_H1_S1_TL:
	case BOTH_H1_S1_BL:
	case BOTH_H1_S1_B_:
	case BOTH_H1_S1_BR:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_KnockDownAnimExtended(const int anim)
{
	//racc - check anim to see if it's one of the getting-knock downed/have-been-knockdown ones.
	//This doesn't include any of the knockdown getup animations
	switch (anim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		//special anims:
	case BOTH_RELEASED:
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_PLAYER_PA_3_FLY:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInKata(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
#ifndef SP_GAME
	case LS_YODA_SPECIAL:
#endif
	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
		//////////////////////////////////////////

	case LS_DUAL_SPIN_PROTECT:
#else
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_DUAL_SPIN_PROTECT_GRIE:
#endif
	case LS_STAFF_SOULCAL:
		return qtrue;
	default:
		break;
	}
	return qfalse;
}

qboolean PM_SaberInSmashdown(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
		//////////////////////////////////////////
		return qtrue;
	default:
		break;
	}
	return qfalse;
}

qboolean PM_SaberInKillMove(const int move)
{
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
#ifndef SP_GAME
	case LS_A_BACKSTAB_B:
#endif
	case LS_ROLL_STAB:
	case LS_A_JUMP_T__B_:
#ifndef SP_GAME
	case LS_A_JUMP_PALP_:
#endif
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_LEAP_ATTACK:
#ifndef SP_GAME
	case LS_LEAP_ATTACK2:
#endif
	case LS_JUMPDASH_ATTACK:
	case LS_STABDOWN:
#ifndef SP_GAME
	case LS_STABDOWN_BACKHAND:
#endif
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
#ifndef SP_GAME
	case LS_SMASHDOWN_SINGLE:
	case LS_STABDOWN_WINDU:
	case LS_SMASHDOWN_STAFF:
	case LS_SMASHDOWN_DUAL:
#endif

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
#else
	case LS_A4_SPECIAL:
	case LS_A5_SPECIAL:
	case LS_GRIEVOUS_SPECIAL:
#endif
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_SaberInBackAttack(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_SaberInOverHeadSlash(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
		return qtrue;
	default:;
	}

	return qfalse;
}

#ifdef SP_GAME
qboolean PM_SaberInRollStab(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_ROLL_STAB:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_SaberInLungeStab(const saberMoveName_t saberMove)
{
	switch (saberMove)
	{
	case LS_A_LUNGE:
		return qtrue;
	default:;
	}

	return qfalse;
}

qboolean PM_InKataAnim(const int anim)
{
#else
qboolean PM_InKataAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in, SS_DESANN); // character saber anims count as the base anim
#endif
	switch (anim)
	{
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:
	case BOTH_A1_SPECIAL_JKA:
	case BOTH_A3_SPECIAL_JKA:

#ifdef SP_GAME
		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_ANI:
	case BOTH_A4_SPECIAL_OBI3:
	case BOTH_A4_SPECIAL_VADER:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_GRIEV4_SPIN_START:
	case BOTH_GRIEV4_SPIN:
	case BOTH_GRIEV4_SPIN_END:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
#else
	case BOTH_A4_SPECIAL:
	case BOTH_A5_SPECIAL:
	case BOTH_YODA_SPECIAL:
	case BOTH_GRIEVOUS_SPIN:
	case BOTH_GRIEVOUS_PROTECT:
#endif
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
#ifndef SP_GAME
	case BOTH_SMASHDOWN_DUAL:
#endif
		//////////////////////////////////////////
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean PM_CanRollFromSoulCal(const playerState_t * ps)
{
	if (ps->legsAnim == BOTH_A7_SOULCAL
		&& ps->SHR_legsAnimTimer < 700
		&& ps->SHR_legsAnimTimer > 250)
	{
		return qtrue;
	}
	return qfalse;
}

qboolean BG_FullBodyTauntAnim(const int anim)
{
#ifdef SP_GAME
	switch (anim)
	{
#else
	switch (BG_UnstyleAnim(anim))
	{
#endif
	case BOTH_GESTURE1:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_BOW:
	case BOTH_MEDITATE:
#ifndef SP_GAME
	case BOTH_MEDITATE1:
#endif
	case BOTH_MEDITATE_SABER:
	case BOTH_SHOWOFF_FAST:
#ifdef SP_GAME
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
#endif
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
#ifndef SP_GAME
	case BOTH_SHOWOFF_OBI:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
	}

qboolean BG_FullBodyEmoteAnim(const int anim)
{
	switch (anim)
	{
	case PLAYER_SURRENDER_START:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyRespectAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_BOW:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyCowerstartAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_COWER1:
	case BOTH_COWER1_START:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_FullBodyCowerAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_COWER1:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean BG_IsAlreadyinTauntAnim(const int anim)
{
#ifdef SP_GAME
	switch (anim)
	{
#else
	switch (BG_UnstyleAnim(anim))
	{
#endif
	case BOTH_GRIEV4_INTRO: // Grievous' entrance and his taunts with four arms (2026-12-26)
#ifdef SP_GAME
	case BOTH_DUAL_TAUNT_GRIEV4:
	case BOTH_SHOWOFF_DUAL_GRIEV4:
#endif
	case BOTH_GESTURE1:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_BOW:
#ifdef SP_GAME
	case BOTH_MEDITATE:
	case BOTH_MEDITATE_SABER:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
#else
	case BOTH_SHOWOFF_FAST:
#endif
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
	case PLAYER_SURRENDER_START:
	case BOTH_TUSKENTAUNT1:
#ifndef SP_GAME
	case BOTH_SHOWOFF_OBI:
#endif
	case TORSO_HANDSIGNAL4:
	case TORSO_HANDSIGNAL3:
	case TORSO_HANDSIGNAL2:
	case TORSO_HANDSIGNAL1:
#ifdef SP_GAME
	case BOTH_COWER1:
		//
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
		//
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
		//
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLCHARGE_JANGO:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
		//
	case BOTH_RELOAD_MINIGUN:
	case BOTH_RECHARGE_MINIGUN:
	case BOTH_RELOAD_FAIL_MINIGUN:
#else
	case BOTH_VADERTAUNT:
	case BOTH_COWER1:
		//
	case BOTH_RELOADFAIL:
	case BOTH_RELOAD:
	case BOTH_RECHARGE:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
	}

qboolean PM_Bobaspecialanim(const int anim)
{
#ifdef SP_GAME
	switch (MD_ForceBaseAnim(anim))
	{
#else
	switch (BG_UnstyleAnim(anim))
	{
#endif
	case BOTH_GESTURE1:
	case BOTH_TUSKENTAUNT1:
	case TORSO_HANDSIGNAL4:
	case TORSO_HANDSIGNAL3:
	case TORSO_HANDSIGNAL2:
	case TORSO_HANDSIGNAL1:
		//
#ifdef SP_GAME
	case BOTH_RIFLERELOAD:
	case BOTH_RIFLERELOAD_BDROID:
	case BOTH_RIFLERECHARGE:
	case BOTH_RIFLERECHARGE_BDROID:
	case BOTH_RIFLEFAIL:
	case BOTH_RIFLEFAIL_BDROID:
		//
	case BOTH_ROCKETRELOAD:
	case BOTH_ROCKETCHARGE:
	case BOTH_ROCKETFAIL:
		//
	case BOTH_PISTOLRELOAD:
	case BOTH_PISTOLRELOAD_JANGO:
	case BOTH_PISTOLCHARGE:
	case BOTH_PISTOLCHARGE_BEN:
	case BOTH_PISTOLCHARGE_JANGO:
	case BOTH_PISTOLFAIL:
	case BOTH_PISTOLFAIL_JANGO:
		//
	case BOTH_RELOAD_MINIGUN:
	case BOTH_RECHARGE_MINIGUN:
	case BOTH_RELOAD_FAIL_MINIGUN:
		//
	case BOTH_GUNSIT1:
	case BOTH_ATTACK2:
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK2_REB:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK4:
	case BOTH_ATTACK4_BDROID:
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_FP_JANGO:
	case BOTH_READY_DUAL:
	case BOTH_READY_DUAL_JANGO:
		//
	case BOTH_FLAMETHROWER:
	case BOTH_FLAMETHROWER_GALEN:
	case BOTH_FLAMETHROWER_JANGO:
#else
	case BOTH_RELOADFAIL:
	case BOTH_RELOAD:
	case BOTH_RECHARGE:
		//
	case BOTH_FLAMETHROWER:
#endif
	case BOTH_FLAMETHROWER_BOBA:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_FORCELIGHTNING_HOLD:
#ifdef SP_GAME
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
	}

qboolean BG_AnimRequiresResponce(const int anim)
{
	switch (anim)
	{
	case BOTH_GESTURE1:
	case BOTH_ENGAGETAUNT:
#ifdef SP_GAME
	case BOTH_ENGAGETAUNT_DOOKU:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean BG_AnimIsSurrenderingandRequiresResponce(const int anim)
{
	switch (anim)
	{
	case PLAYER_SURRENDER_START:
	case BOTH_COWER1_START:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean WP_SaberAttacking(const gentity_t * self)
{
	if (!self || !self->client)
	{
		return qfalse;
	}

	if (PM_SaberInParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInDeflect(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBounce(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInKnockaway(self->client->ps.saberMove))
	{
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove))
	{
		if (self->client->ps.weaponstate == WEAPON_FIRING && self->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE)
		{
			//if we're firing and not blocking, then we're attacking.
			return qtrue;
		}
	}

	if (PM_SaberInSpecial(self->client->ps.saberMove))
	{
		return qtrue;
	}

	return qfalse;
}
#else
/*
=============
BG_AnimLength

Get the "length" of an anim given the local anim index (which skeleton)
and anim number. Obviously does not take things like the length of the
anim while force speeding (as an example) and whatnot into account.
=============
*/
int BG_AnimLength(const int index, const animNumber_t anim)
{
	if ((int)anim < 0 || anim >= MAX_ANIMATIONS || index < 0 || index >= MAX_ANIM_FILES || !bgAllAnims[index].anims) // MovieDuels: bad set index guard
	{
		return 0;
	}
	return bgAllAnims[index].anims[anim].numFrames * fabs(bgAllAnims[index].anims[anim].frameLerp);
}

/*
==============================================================================
END: Animation utility functions (sequence checking)
==============================================================================
*/

static void BG_FlipPart(playerState_t * ps, const int part)
{
	if (part == SETANIM_TORSO)
	{
		if (ps->torsoFlip)
		{
			ps->torsoFlip = qfalse;
		}
		else
		{
			ps->torsoFlip = qtrue;
		}
	}
	else if (part == SETANIM_LEGS)
	{
		if (ps->legsFlip)
		{
			ps->legsFlip = qfalse;
		}
		else
		{
			ps->legsFlip = qtrue;
		}
	}
}

qboolean bgpa_ftext_loaded = qfalse;
animation_t bgHumanoidAnimations[MAX_TOTALANIMATIONS];
//humanoid animations are the only ones that are statically allocated.

bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];
int bgNumAllAnims = 2;
//start off at 2, because 0 will always be assigned to humanoid, and 1 will always be rocket trooper

//ALWAYS call on game/cgame init
void BG_InitAnimsets(void)
{
	memset(&bgAllAnims, 0, sizeof bgAllAnims);
	bgpa_ftext_loaded = qfalse; // FIXME - The PC doesn't seem to need this, but why?
	BG_ResetStyledAnims(); // the styles' copies of the Master set were in the BG pool
}

//ALWAYS call on game/cgame shutdown
void BG_ClearAnimsets(void)
{}

static animation_t* BG_AnimsetAlloc(void)
{
	if (bgNumAllAnims >= MAX_ANIM_FILES)
	{
		// release-build guard (was only an assert): bg_parse_animation_file falls back to the master set (slot 0)
		return NULL;
	}
	bgAllAnims[bgNumAllAnims].anims = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);

	return bgAllAnims[bgNumAllAnims].anims;
}

static void BG_AnimsetFree(void)
{}

// All MAX_ANIM_FILES slots are taken: warn and use the master humanoid set (slot 0) instead of overflowing.
static int BG_AnimsetFullFallback(const char* filename)
{
	Com_Printf(S_COLOR_YELLOW "WARNING: bg_parse_animation_file: no free animation slot (MAX_ANIM_FILES %d) for %s, using the humanoid set\n",
		MAX_ANIM_FILES, filename);
	if (!bgAllAnims[0].anims)
	{
		bgAllAnims[0].anims = bgHumanoidAnimations; // never hand out a null table
	}
	return 0;
}

// The master _humanoid files SP and MP share are big (animation.cfg ~426 KB since the 2026-11-22 set variants,
// animevents.cfg ~96 KB); SP reads them into growing buffers, MP uses fixed ones (bgAnimEvtTextBuffer, bgpa_ftext,
// ui_main.c UIPAFtext): keep them well above the file sizes.
#define BG_ANIM_TEXT_BUFFER_SIZE 1048576

/*
======================
A Jedi Academy map's own cutscene anims in MP (2026-12-28, as SP)

Each JKA map has its own cutscene clips: models/players/_humanoid_<map>/ (.gla, animation.cfg, animevents.cfg). Its
scripts call them by the plain names BOTH_CIN_N, which mean something else in every map. SP plays them out of the map's
own GLA (NPC_stats.c G_CinematicGLAHandles). An MP model has one GLA only, so the Master has to hold the maps' frames:
- MovieDuels' Master has them, with names of their own (BOTH_CIN_N_<MAP>, anims_variants.h)
- SJE's Master has them behind its own frames. models/players/_humanoid/cutscenes.cfg says where each map's begin, and
  the clips are read from the map's own animation.cfg, as SP does. Without them SJE's actors never moved: they stood in
  their idle pose where they were spawned (yavin1's intro, and nearly every other mission's)
The events of the clips (steps, cloth, the scepter's beam) come from the map's own animevents.cfg in both.
======================
*/

// the map being played, without folder and ending
static void BG_CutsceneMapName(char* map, const int size)
{
	char info[MAX_QPATH] = { 0 };
	const char* slash;

#ifdef _CGAME
	Q_strncpyz(info, cgs.mapname, sizeof info);
#else
	trap->Cvar_VariableStringBuffer("mapname", info, sizeof info);
#endif
	slash = strrchr(info, '/');
	COM_StripExtension(slash ? slash + 1 : info, map, size);
}

// the anim a JKA map's script means by a plain BOTH_CIN_N on the Master: the map's own one if the Master has it by name
// (BOTH_CIN_N_<MAP>), else anim_num as it is
int BG_MapCinematicAnim(const char* map, const int anim_num, const char* anim_name)
{
	char suffix[MAX_QPATH];
	const char* p;
	int map_anim;

	if (anim_num < 0 || !map || !map[0] || !anim_name || Q_stricmpn(anim_name, "BOTH_CIN_", 9) || !anim_name[9])
	{
		return anim_num;
	}
	for (p = anim_name + 9; *p; p++)
	{
		if (*p < '0' || *p > '9')
		{
			return anim_num; // only the plain BOTH_CIN_N
		}
	}
	if (!Q_stricmp(map, "t1_surprise"))
	{
		Q_strncpyz(suffix, "T1_SURPISE", sizeof suffix); // the master's spelling
	}
	else if (!Q_stricmp(map, "academy4"))
	{
		Q_strncpyz(suffix, "ACADEMY6", sizeof suffix); // _humanoid_academy4.gla is academy6's (all but its name)
	}
	else
	{
		Q_strncpyz(suffix, map, sizeof suffix);
		Q_strupr(suffix);
	}
	map_anim = GetIDForString(animTable, va("%s_%s", anim_name, suffix));
	return map_anim >= 0 && bgHumanoidAnimations[map_anim].numFrames > 0 ? map_anim : anim_num;
}

// a small text file into buf; qfalse: it is not there or too long
static qboolean BG_ReadCutsceneFile(const char* path, char* buf, const int size)
{
	fileHandle_t f = 0;
	const int len = trap->FS_Open(path, &f, FS_READ);
	const qboolean fits = f && len > 0 && len < size ? qtrue : qfalse;

	buf[0] = '\0';
	if (fits)
	{
		trap->FS_Read(buf, len, f);
		buf[len] = '\0';
	}
	if (f)
	{
		trap->FS_Close(f);
	}
	return fits;
}

// where the map's frames begin in the Master's GLA, and how many there are; qfalse: it has none for this map
static qboolean BG_MapCutsceneFrames(const char* map, int* first_frame, int* num_frames)
{
	static char text[8192];
	const char* text_p = text;
	int total = 0;
	int gla_frames = 0;
	byte header[80] = { 0 }; // mdxaHeader_t: ident, version, name[64], scale, numFrames
	fileHandle_t f = 0;
	qboolean found = qfalse;

	if (!BG_ReadCutsceneFile("models/players/_humanoid/cutscenes.cfg", text, sizeof text))
	{
		return qfalse;
	}

	COM_BeginParseSession("BG_MapCutsceneFrames");
	while (1)
	{
		char name[MAX_QPATH];
		int first, count;
		const char* token = COM_ParseExt(&text_p, qtrue);
		if (!token[0])
		{
			break;
		}
		Q_strncpyz(name, token, sizeof name);
		first = atoi(COM_ParseExt(&text_p, qfalse));
		if (!Q_stricmp(name, "frames"))
		{
			total = first;
			continue;
		}
		count = atoi(COM_ParseExt(&text_p, qfalse));
		if (!Q_stricmp(name, map))
		{
			*first_frame = first;
			*num_frames = count;
			found = qtrue;
		}
	}
	if (!found || *first_frame <= 0 || *num_frames <= 0)
	{
		return qfalse;
	}

	// the list and the GLA belong together: with another GLA the clips would be somebody else's frames
	if (trap->FS_Open("models/players/_humanoid/_humanoid.gla", &f, FS_READ) > (int)sizeof header)
	{
		trap->FS_Read(header, sizeof header, f);
		memcpy(&gla_frames, header + 76, sizeof gla_frames);
	}
	if (f)
	{
		trap->FS_Close(f);
	}
	if (gla_frames != total)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: models/players/_humanoid/cutscenes.cfg is for a _humanoid.gla with %d frames, this one has %d: no cutscene anims for %s\n",
			total, gla_frames, map);
		return qfalse;
	}
	return qtrue;
}

// the map's own clips into the Master's anim set (game and cgame alike, right after the Master's animation.cfg)
static void BG_AddMapCutsceneAnims(animation_t * anim_set)
{
	static char text[16384];
	const char* text_p = text;
	char map[MAX_QPATH];
	char path[MAX_QPATH * 2];
	int first_frame = 0, num_frames = 0;

	BG_CutsceneMapName(map, sizeof map);
	if (!map[0] || !BG_MapCutsceneFrames(map, &first_frame, &num_frames))
	{
		return;
	}
	Com_sprintf(path, sizeof path, "models/players/_humanoid_%s/animation.cfg", map);
	if (strlen(path) >= MAX_QPATH || !BG_ReadCutsceneFile(path, text, sizeof text))
	{
		return;
	}

	COM_BeginParseSession("BG_AddMapCutsceneAnims");
	while (1)
	{
		const char* token = COM_ParseExt(&text_p, qtrue);
		if (!token[0])
		{
			break;
		}
		const int anim_num = Q_stricmpn(token, "BOTH_", 5) ? -1 : GetIDForString(animTable, token);
		const int first = atoi(COM_ParseExt(&text_p, qfalse));
		const int count = atoi(COM_ParseExt(&text_p, qfalse));
		const int loop = atoi(COM_ParseExt(&text_p, qfalse));
		const float fps = atof(COM_ParseExt(&text_p, qfalse));

		if (anim_num < 0 || anim_num >= MAX_ANIMATIONS || first < 0 || count <= 0 || first + count > num_frames)
		{
			continue; // (the faces and ROOT are the Master's)
		}
		anim_set[anim_num].firstFrame = first_frame + first;
		anim_set[anim_num].numFrames = count;
		anim_set[anim_num].loopFrames = loop;
		anim_set[anim_num].frameLerp = fps < 0 ? floor(1000.0f / fps) : ceil(1000.0f / (fps > 0 ? fps : 1));
	}
}

#ifdef _CGAME
stringID_table_t animEventTypeTable[MAX_ANIM_EVENTS + 1] =
{
	ENUM2STRING(AEV_SOUND), //# animID AEV_SOUND framenum sound_path randomlow randomhi chance to play
	ENUM2STRING(AEV_FOOTSTEP), //# animID AEV_FOOTSTEP framenum footstepType
	ENUM2STRING(AEV_EFFECT), //# animID AEV_EFFECT framenum effect path boltName
	ENUM2STRING(AEV_FIRE), //# animID AEV_FIRE framenum alt fire chance to fire
	ENUM2STRING(AEV_MOVE), //# animID AEV_MOVE framenum forward push right push up push
	ENUM2STRING(AEV_SOUNDCHAN), //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chance to play
	ENUM2STRING(AEV_SABER_SWING), //# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chance to play
	ENUM2STRING(AEV_SABER_SPIN), //# animID AEV_SABER_SPIN framenum CHANNEL chance to play
	ENUM2STRING(AEV_AMBIENT),
	//must be terminated
	{ NULL, -1 }
};

stringID_table_t footstepTypeTable[NUM_FOOTSTEP_TYPES + 1] =
{
	ENUM2STRING(FOOTSTEP_R),
	ENUM2STRING(FOOTSTEP_L),
	ENUM2STRING(FOOTSTEP_HEAVY_R),
	ENUM2STRING(FOOTSTEP_HEAVY_L),
	ENUM2STRING(FOOTSTEP_SBD_R),
	ENUM2STRING(FOOTSTEP_SBD_L),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_R),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_L),
	//must be terminated
	{ NULL, -1 }
};

int CheckAnimFrameForEventType(const animevent_t * anim_events, const int key_frame, const animEventType_t event_type)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		if (event_type == AEV_AMBIENT)
		{
			//find the ambient animevent
			if (anim_events[i].eventType == AEV_AMBIENT)
				return i;
		}
		else if (anim_events[i].keyFrame == key_frame)
		{
			//there is an animevent on this frame already
			if (anim_events[i].eventType == event_type)
			{
				//and it is of the same type
				return i;
			}
		}
	}
	//nope
	return -1;
}

static qboolean bg_animEvtStyles = qfalse; // reading models/players/_humanoid/styles/
static qboolean BG_StyleOnBaseFrames(const animation_t * animations, int anim);

static char bgCutsceneEventMap[MAX_QPATH]; // set while a map's own cutscene events are read (BG_ParseAnimationEvtFile)

static void ParseAnimationEvtBlock(const char* aeb_filename, animevent_t * anim_events, const animation_t * animations,
	const char** text_p)
{
	const char* token;
	int num, n, lowest_val, highest_val, cur_anim_event, last_anim_event = 0;

	// (2026-12-26) go on behind the events that are there already: the styles' file (and a model's own file on top of the
	// Master's events) is read into the same list. From 0 on, its new events overwrote the first ones of the Master's file:
	// swings and katas without their sound, BOTH_RUN2 and the runs with two sabers without a step
	while (last_anim_event < MAX_ANIM_EVENTS && anim_events[last_anim_event].eventType != AEV_NONE)
	{
		last_anim_event++;
	}

	// get past starting bracket
	while (1)
	{
		token = COM_Parse(text_p);
		if (!Q_stricmp(token, "{"))
		{
			break;
		}
	}

	//NOTE: instead of a blind increment, increase the index
	//			this way if we have an event on an anim that already
	//			has an event of that type, it stomps it

	// read information for each frame
	while (1)
	{
		char string_data[MAX_QPATH];
		if (last_anim_event >= MAX_ANIM_EVENTS)
		{
			if (bgCutsceneEventMap[0])
			{
				// a map's own cutscene events don't stop the game, the clips play without the rest of them
				Com_Printf(S_COLOR_YELLOW"%s: no room for all cutscene events\n", aeb_filename);
				return;
			}
			Com_Error(ERR_DROP, "ParseAnimationEvtBlock: number events in animEvent file %s > MAX_ANIM_EVENTS(%i)",
				aeb_filename, MAX_ANIM_EVENTS);
			return;
		}
		// Get base frame of sequence
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			break;
		}

		if (!Q_stricmp(token, "}")) // At end of block
		{
			break;
		}

		//Parse ambient sound
		if (!Q_stricmp(token, "AEV_AMBIENT"))
		{
			//It's an ambient sound, do your thing.
			//AEV_AMBIENT intervals random factor sound_path randomlow randomhi chance to play
			//see if this frame already has an event of this type on it, if so, overwrite it
			cur_anim_event = CheckAnimFrameForEventType(anim_events, 0, AEV_AMBIENT);
			if (cur_anim_event == -1)
			{
				//this anim frame doesn't already have an event of this type on it
				cur_anim_event = last_anim_event;
			}
			anim_events[cur_anim_event].eventType = AEV_AMBIENT;

			//Lets grab the time intervals
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].ambtime = atoi(token);

			//Lets grab the random factor
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].ambrandom = atoi(token);

			//set sound channel
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (stricmp(token, "CHAN_VOICE_ATTEN") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			}
			else if (stricmp(token, "CHAN_VOICE_GLOBAL") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			}
			else if (stricmp(token, "CHAN_ANNOUNCER") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			}
			else if (stricmp(token, "CHAN_BODY") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			}
			else if (stricmp(token, "CHAN_WEAPON") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			}
			else if (stricmp(token, "CHAN_VOICE") == 0)
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			}
			else
			{
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;
			}

			//get sound string
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			strcpy(string_data, token);
			//get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			lowest_val = atoi(token);
			//get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			highest_val = atoi(token);
			//Now precache all the sounds
			if (lowest_val && highest_val)
			{
				if (highest_val - lowest_val >= MAX_RANDOM_ANIM_SOUNDS)
				{
					highest_val = lowest_val + (MAX_RANDOM_ANIM_SOUNDS - 1);
				}
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num
					++)
				{
					if (string_data[0] == '*' && n == lowest_val)
					{
						//You only need to do this once
						anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
						anim_events[cur_anim_event].eventData[AED_CSOUND_RANDSTART] = lowest_val;
						if (!anim_events[cur_anim_event].stringData)
						{
							anim_events[cur_anim_event].stringData = (char*)BG_Alloc(MAX_QPATH);
						}
						strcpy(anim_events[cur_anim_event].stringData, string_data);
					}
					else if (string_data[0] != '*')
					{
						anim_events[cur_anim_event].eventData[num] = trap->S_RegisterSound(va(string_data, n));
					}
				}
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				if (string_data[0] == '*')
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
					anim_events[cur_anim_event].eventData[AED_CSOUND_RANDSTART] = 0;
					if (!anim_events[cur_anim_event].stringData)
					{
						anim_events[cur_anim_event].stringData = (char*)BG_Alloc(MAX_QPATH);
					}
					strcpy(anim_events[cur_anim_event].stringData, string_data);
				}
				else
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = trap->S_RegisterSound(string_data);
				}
			}

			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			//bump the AnimEvent counter if this took the last number.
			if (cur_anim_event == last_anim_event)
			{
				last_anim_event++;
			}
			continue;
		}

		//Compare to same table as animations used
		//	so we don't have to use actual numbers for animation first frames,
		//	just need offsets.
		//This way when animation numbers change, this table won't have to be updated,
		//	at least not much.
		int anim_num = AnimTable_GetID(token);
		if (bgCutsceneEventMap[0])
		{
			anim_num = BG_MapCinematicAnim(bgCutsceneEventMap, anim_num, token); // (the map's own file: its own clips)
		}
		if (anim_num == -1)
		{
			//Unrecognized ANIM ENUM name, or we're skipping this line, keep going till you get a good one
			//Com_Printf(S_COLOR_YELLOW"WARNING: Unknown token %s in animEvent file %s\n", token, aeb_filename );
			while (token[0])
			{
				token = COM_ParseExt(text_p, qfalse); //returns empty string when next token is EOL
			}
			continue;
		}

		if (animations[anim_num].numFrames == 0)
		{
#ifndef FINAL_BUILD
			// SJE (2026-10-16): no warning - a model's animation.cfg leaving out anims an animevents file lists (staff /
			// dual walks and runs on the JK2 skeleton) is normal, the entry is just skipped
			//Com_Printf(S_COLOR_YELLOW"WARNING: %s mpanimevents.cfg: anim %s not used by this model\n", 				aeb_filename, token);
#endif
			SkipRestOfLine(text_p);
			continue;
		}

		// A style's anim on the base anim's own frames: those have the Master's events. All styles share one list here (SP:
		// one per style) - the clones' walk has its right step one frame off, and everybody's right foot stepped twice
		// (2026-12-21)
		if (bg_animEvtStyles && BG_StyleOnBaseFrames(animations, anim_num))
		{
			SkipRestOfLine(text_p);
			continue;
		}

		token = COM_Parse(text_p);
		const animEventType_t event_type = GetIDForString(animEventTypeTable, token);
		if (event_type == AEV_NONE || event_type == (animEventType_t)-1)
		{
			//Unrecognized ANIM EVENT TYPE, or we're skipping this line, keep going till you get a good one
			//Com_Printf(S_COLOR_YELLOW"WARNING: Unknown token %s in animEvent file %s\n", token, aeb_filename );
			continue;
		}

		//set our start frame
		int key_frame = animations[anim_num].firstFrame;
		// Get offset to frame within sequence
		token = COM_Parse(text_p);
		if (!token)
		{
			break;
		}
		key_frame += atoi(token);

		//see if this frame already has an event of this type on it, if so, overwrite it
		cur_anim_event = CheckAnimFrameForEventType(anim_events, key_frame, event_type);
		if (cur_anim_event == -1)
		{
			//this anim frame doesn't already have an event of this type on it
			cur_anim_event = last_anim_event;
		}

		//now that we know which event index we're going to plug the data into, start doing it
		anim_events[cur_anim_event].eventType = event_type;
		anim_events[cur_anim_event].keyFrame = key_frame;

		//now read out the proper data based on the type
		switch (anim_events[cur_anim_event].eventType)
		{
		case AEV_SOUNDCHAN: //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chance to play
			token = COM_Parse(text_p);
			if (!token)
				break;

			if (!Q_stricmp(token, "CHAN_VOICE_ATTEN"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			else if (!Q_stricmp(token, "CHAN_VOICE_GLOBAL"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			else if (!Q_stricmp(token, "CHAN_ANNOUNCER"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			else if (!Q_stricmp(token, "CHAN_BODY"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			else if (!Q_stricmp(token, "CHAN_WEAPON"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			else if (!Q_stricmp(token, "CHAN_VOICE"))
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			else
				anim_events[cur_anim_event].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;

			//fall through to normal sound
		case AEV_SOUND: //# animID AEV_SOUND framenum sound_path randomlow randomhi chance to play
			//get sound string
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			strcpy(string_data, token);
			//get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			lowest_val = atoi(token);
			//get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			highest_val = atoi(token);
			//Now precache all the sounds
			//NOTE: If we can be assured sequential handles, we can store sound indices
			//		instead of strings, unfortunately, if these sounds were previously
			//		registered, we cannot be guaranteed sequential indices.  Thus an array
			if (lowest_val && highest_val)
			{
				if (highest_val - lowest_val >= MAX_RANDOM_ANIM_SOUNDS)
				{
					highest_val = lowest_val + (MAX_RANDOM_ANIM_SOUNDS - 1);
				}
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num
					++)
				{
					if (string_data[0] == '*')
					{
						anim_events[cur_anim_event].eventData[num] = 0;
					}
					else
					{
						anim_events[cur_anim_event].eventData[num] = trap->S_RegisterSound(va(string_data, n));
					}
				}
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				if (string_data[0] == '*')
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = 0;
				}
				else
				{
					anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] = trap->S_RegisterSound(string_data);
				}
#ifndef FINAL_BUILD
				if (!anim_events[cur_anim_event].eventData[AED_SOUNDINDEX_START] && string_data[0] != '*')
				{//couldn't register it - file not found
					Com_Printf(S_COLOR_RED "ParseAnimationSndBlock: sound %s does not exist (mpanimevents.cfg %s)!\n", string_data, aeb_filename);
				}
#endif
				anim_events[cur_anim_event].eventData[AED_SOUND_NUMRANDOMSNDS] = 0;
			}
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			//last part - cheat and check and see if it's a special overridable saber sound we know of...
			if (!Q_stricmpn("sound/weapons/saber/saberhup", string_data, 28))
			{
				//a saber swing
				anim_events[cur_anim_event].eventType = AEV_SABER_SWING;
				anim_events[cur_anim_event].eventData[AED_SABER_SWING_saber_num] = 0;
				//since we don't know which one they meant if we're hacking this, always use first saber
				anim_events[cur_anim_event].eventData[AED_SABER_SWING_PROBABILITY] = anim_events[cur_anim_event].
					eventData[
						AED_SOUND_PROBABILITY];
				if (lowest_val < 4)
				{
					//fast swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 0; //SWING_FAST;
				}
				else if (lowest_val < 7)
				{
					//medium swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 1; //SWING_MEDIUM;
				}
				else
				{
					//strong swing
					anim_events[cur_anim_event].eventData[AED_SABER_SWING_TYPE] = 2; //SWING_STRONG;
				}
			}
			else if (!Q_stricmpn("sound/weapons/saber/saberspin", string_data, 29))
			{
				//a saber spin
				anim_events[cur_anim_event].eventType = AEV_SABER_SPIN;
				anim_events[cur_anim_event].eventData[AED_SABER_SPIN_saber_num] = 0;
				//since we don't know which one they meant if we're hacking this, always use first saber
				anim_events[cur_anim_event].eventData[AED_SABER_SPIN_PROBABILITY] = anim_events[cur_anim_event].
					eventData[
						AED_SOUND_PROBABILITY];
				if (string_data[29] == 'o')
				{
					//saberspinoff
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 0;
				}
				else if (string_data[29] == '1')
				{
					//saberspin1
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 2;
				}
				else if (string_data[29] == '2')
				{
					//saberspin2
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 3;
				}
				else if (string_data[29] == '3')
				{
					//saberspin3
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 4;
				}
				else if (string_data[29] == '%')
				{
					//saberspin%d
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 5;
				}
				else
				{
					//just plain saberspin
					anim_events[cur_anim_event].eventData[AED_SABER_SPIN_TYPE] = 1;
				}
			}
			break;
		case AEV_FOOTSTEP: //# animID AEV_FOOTSTEP framenum footstepType
			//get footstep type
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FOOTSTEP_TYPE] = GetIDForString(footstepTypeTable, token);
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FOOTSTEP_PROBABILITY] = atoi(token);
			break;
		case AEV_EFFECT: //# animID AEV_EFFECT framenum effectpath boltName
			//get effect index
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			// (as SP) "special": one of the hard-coded effects, named where the bolt is, lasting the probability's number of ms
			anim_events[cur_anim_event].eventData[AED_EFFECTINDEX] = Q_stricmp("special", token)
				? trap->FX_RegisterEffect(token)
				: -1;
			//get bolt index
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (Q_stricmp("none", token) != 0 && Q_stricmp("NULL", token) != 0)
			{
				//actually are specifying a bolt to use
				if (!anim_events[cur_anim_event].stringData)
				{
					//eh, whatever. no dynamic stuff, so this will do.
					anim_events[cur_anim_event].stringData = (char*)BG_Alloc(2048);
				}
				strcpy(anim_events[cur_anim_event].stringData, token);
			}
			//NOTE: this string will later be used to add a bolt and store the index, as below:
			//animEvent->eventData[AED_BOLTINDEX] = trap->G2API_AddBolt( &cent->gent->ghoul2[cent->gent->playerModel], animEvent->stringData );
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_EFFECT_PROBABILITY] = atoi(token);
			break;
		case AEV_FIRE: //# animID AEV_FIRE framenum altfire chance to fire
			//get altfire
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FIRE_ALT] = atoi(token);
			//get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_FIRE_PROBABILITY] = atoi(token);
			break;
		case AEV_MOVE: //# animID AEV_MOVE framenum forwardpush rightpush uppush
			//get forward push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_FWD] = atoi(token);
			//get right push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_RT] = atoi(token);
			//get upwards push
			token = COM_Parse(text_p);
			if (!token)
			{
				//WARNING!  BAD TABLE!
				break;
			}
			anim_events[cur_anim_event].eventData[AED_MOVE_UP] = atoi(token);
			break;
		default: //unknown?
			SkipRestOfLine(text_p);
			continue;
		}

		if (cur_anim_event == last_anim_event)
		{
			last_anim_event++;
		}
	}
}

/*
======================
BG_ParseAnimationEvtFile

Loads and parses an animation-event configuration file:
	models/players/<model>/mpanimevents.cfg

Supports:
- optional "include" directives
- upper/lower event blocks
- caching to avoid re-parsing
- recursive include protection
======================
*/
bgLoadedEvents_t bgAllEvents[MAX_ANIM_FILES];
int bgNumAnimEvents = 1;
static int bg_animParseIncluding = 0;

// Single shared text buffer for animation event parsing.
// Replaces the old 80 KB stack allocation.
static char bgAnimEvtTextBuffer[BG_ANIM_TEXT_BUFFER_SIZE];
// how much of it the files being read take: an included file is read behind the text of the file that includes it - it
// used to overwrite it, and the lines after the include (the battle droid's own sounds) were lost (2026-12-21)
static int bgAnimEvtTextUsed = 0;

// The Master set's events (slot 0) as the start of another slot's; the strings are copied, a later line may rewrite them
static void BG_CopyAnimEvents(animevent_t * to, const animevent_t * from)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		to[i] = from[i];
		if (from[i].stringData)
		{
			to[i].stringData = (char*)BG_Alloc(MAX_QPATH);
			Q_strncpyz(to[i].stringData, from[i].stringData, MAX_QPATH);
		}
	}
}

int BG_ParseAnimationEvtFile(const char* as_filename, const int animFileIndex, const int eventFileIndex)
{
	const char* text_p = NULL;
	const int text_start = bg_animParseIncluding > 0 ? bgAnimEvtTextUsed : 0;
	char* text = bgAnimEvtTextBuffer + text_start;      // static global buffer
	char sfilename[MAX_QPATH];
	fileHandle_t f = 0;
	int i;
	int used_index = -1;

	// Determine which event index to use
	const int forced_index = (eventFileIndex == -1) ? 0 : eventFileIndex;

	// MovieDuels: an events file loaded before keeps its slot even when every slot is taken now (the bounds check below
	// used to come first, so with all MAX_ANIM_FILES event slots used every later NPC got the humanoid events; the Debug
	// asserts here fired with many NPC types)
	if (bg_animParseIncluding <= 0 && forced_index != 0 && as_filename)
	{
		for (i = 0; i < bgNumAnimEvents && i < MAX_ANIM_FILES; i++)
		{
			if (!Q_stricmp(as_filename, bgAllEvents[i].filename))
				return i;
		}
	}

	if (forced_index < 0 || forced_index >= MAX_ANIM_FILES || animFileIndex < 0 || animFileIndex >= MAX_ANIM_FILES ||
		!bgAllAnims[animFileIndex].anims)
	{
		// release-build guard, as SJE (no free event slot, or a bad / empty anim set)
		Com_Printf(S_COLOR_YELLOW "WARNING: no free animation event slot for %s\n", as_filename);
		return 0;
	}

	// Skip if already parsed (unless inside an include)
	if (bg_animParseIncluding <= 0)
	{
		if (bgAllEvents[forced_index].eventsParsed)
			return forced_index;
	}

	animevent_t* legs_anim_events = bgAllEvents[forced_index].legsAnimEvents;
	animevent_t* torso_anim_events = bgAllEvents[forced_index].torsoAnimEvents;
	const animation_t* animations = bgAllAnims[animFileIndex].anims;

	// Check if this file was already loaded (avoid duplicates)
	if (bg_animParseIncluding <= 0)
	{
		for (i = 0; i < bgNumAnimEvents && forced_index != 0; i++)
		{
			if (!Q_stricmp(as_filename, bgAllEvents[i].filename))
				return i;
		}
	}

	// Build full path to mpanimevents.cfg (the animevents.cfg fallback below covers the droideka and the SBD, whose
	// events are in their skeleton folders: models/players/_humanoid_deka/, _humanoid_sbd/)
	Com_sprintf(sfilename, sizeof(sfilename), "%smpanimevents.cfg", as_filename);

	// Initialize event arrays (only when not inside an include)
	if (bg_animParseIncluding <= 0)
	{
		for (i = 0; i < MAX_ANIM_EVENTS; i++)
		{
			torso_anim_events[i].eventType = AEV_NONE;
			legs_anim_events[i].eventType = AEV_NONE;

			torso_anim_events[i].keyFrame = -1;
			legs_anim_events[i].keyFrame = -1;

			torso_anim_events[i].stringData = NULL;
			legs_anim_events[i].stringData = NULL;

			for (int j = 0; j < AED_ARRAY_SIZE; j++)
			{
				torso_anim_events[i].eventData[j] = -1;
				legs_anim_events[i].eventData[j] = -1;
			}

			torso_anim_events[i].ambtime = 0;
			legs_anim_events[i].ambtime = 0;
			torso_anim_events[i].ambrandom = 0;
			legs_anim_events[i].ambrandom = 0;
		}
	}

	// Load file
	int len = trap->FS_Open(sfilename, &f, FS_READ);
	if (len <= 0 && as_filename && strstr(sfilename, "mpanimevents.cfg"))
	{
		// no MP events file here: use the animevents.cfg SP and MP share (the MovieDuels master _humanoid)
		if (f)
		{
			trap->FS_Close(f);
		}
		Com_sprintf(sfilename, sizeof(sfilename), "%sanimevents.cfg", as_filename);
		len = trap->FS_Open(sfilename, &f, FS_READ);
	}
	if (len <= 0 && bg_animParseIncluding <= 0 && animFileIndex > 0 && bgAllAnims[animFileIndex].filename[0])
	{
		// a model on its own skeleton (NPC "SBD" -> models/players/SBD/) keeps its events next to its skeleton's
		// animation.cfg (models/players/_humanoid_sbd/animevents.cfg): try (mp)animevents.cfg in the anim set's folder
		char setDir[MAX_QPATH];
		Q_strncpyz(setDir, bgAllAnims[animFileIndex].filename, sizeof setDir);
		char* setSlash = Q_strrchr(setDir, '/');
		if (setSlash && Q_stricmpn(setDir, as_filename, (int)(setSlash - setDir) + 1))
		{
			setSlash[1] = 0;
			for (i = 0; i < 2 && len <= 0; i++)
			{
				if (f)
				{
					trap->FS_Close(f);
					f = 0;
				}
				Com_sprintf(sfilename, sizeof(sfilename), "%s%sanimevents.cfg", setDir, i == 0 ? "mp" : "");
				len = trap->FS_Open(sfilename, &f, FS_READ);
			}
		}
	}

	// As SP (NPC_stats.cpp): a model on the Master set has the Master's events and its own file's on top. Here only the
	// files with an "include _humanoid" had them: every other NPC (Obi-Wan, Qui-Gon, the clones...) walked without a
	// footstep. No file of its own: the Master's slot itself (2026-12-21)
	const qboolean on_master = bg_animParseIncluding <= 0 && forced_index != 0 && animFileIndex == 0 ? qtrue : qfalse;
	if (on_master)
	{
		if (!bgAllEvents[0].eventsParsed)
		{
			BG_ParseAnimationEvtFile("models/players/_humanoid/", 0, -1);
		}
		if (len <= 0)
		{
			if (f)
			{
				trap->FS_Close(f);
			}
			return 0;
		}
		BG_CopyAnimEvents(torso_anim_events, bgAllEvents[0].torsoAnimEvents);
		BG_CopyAnimEvents(legs_anim_events, bgAllEvents[0].legsAnimEvents);
	}

	if (len <= 0)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		goto finish;
	}

	if (len >= (int)sizeof(bgAnimEvtTextBuffer) - text_start - 1)
	{
		trap->FS_Close(f);
#ifndef FINAL_BUILD
		Com_Error(ERR_DROP, "File %s too long\n", sfilename);
#else
		Com_Printf("File %s too long\n", sfilename);
#endif
		goto finish;
	}

	trap->FS_Read(text, len, f);
	text[len] = '\0';
	trap->FS_Close(f);
	bgAnimEvtTextUsed = text_start + len + 1;

	text_p = text;

	COM_BeginParseSession("BG_ParseAnimationEvtFile");

	// Parse tokens
	while (1)
	{
		const char* token = COM_Parse(&text_p);
		if (!token || !token[0])
			break;

		// include <otherfile>
		if (!Q_stricmp(token, "include"))
		{
			const char* include_filename = COM_Parse(&text_p);
			if (include_filename && !(on_master && !Q_stricmp(include_filename, "_humanoid"))) // (it has those already)
			{
				char full_i_path[MAX_QPATH];
				Com_sprintf(full_i_path, sizeof(full_i_path),
					"models/players/%s/", include_filename);

				bg_animParseIncluding++;
				BG_ParseAnimationEvtFile(full_i_path, animFileIndex, forced_index);
				bg_animParseIncluding--;
				bgAnimEvtTextUsed = text_start + len + 1;
			}
			continue;
		}

		// UPPER or LOWER event blocks
		if (!Q_stricmp(token, "UPPEREVENTS"))
		{
			ParseAnimationEvtBlock(as_filename, torso_anim_events, animations, &text_p);
		}
		else if (!Q_stricmp(token, "LOWEREVENTS"))
		{
			ParseAnimationEvtBlock(as_filename, legs_anim_events, animations, &text_p);
		}
	}

	// The Master set's NAME_SET anims (each humanoid set's own versions, 2026-11-22) have their sets' events in
	// models/players/_humanoid/styles/animevents.cfg (SP reads it into each style's copy of the Master set); MP's
	// animation styles play those anims by their own ids (BG_StyleAnim), so they all go into the Master set's events
	if (bg_animParseIncluding <= 0 && !Q_stricmp(as_filename, "models/players/_humanoid/"))
	{
		bg_animParseIncluding++;
		bg_animEvtStyles = qtrue;
		BG_ParseAnimationEvtFile("models/players/_humanoid/styles/", animFileIndex, forced_index);
		bg_animEvtStyles = qfalse;
		bg_animParseIncluding--;
	}
	// Grievous' own set (2026-12-26): his NAME_GRIEV / NAME_GRIEV4 anims' events, in the same way
	else if (bg_animParseIncluding <= 0 && BG_AnimSetFourArms(animFileIndex))
	{
		bg_animParseIncluding++;
		bg_animEvtStyles = qtrue;
		BG_ParseAnimationEvtFile("models/players/" MD_FOUR_ARM_SET "/styles/", animFileIndex, forced_index);
		bg_animEvtStyles = qfalse;
		bg_animParseIncluding--;
	}

	used_index = forced_index;

finish:

	// the Master's: the events of the map's own cutscene clips on top (as SP's slot 1)
	if (bg_animParseIncluding <= 0 && forced_index == 0 && animFileIndex == 0)
	{
		char map_path[MAX_QPATH * 2];

		BG_CutsceneMapName(bgCutsceneEventMap, sizeof bgCutsceneEventMap);
		Com_sprintf(map_path, sizeof map_path, "models/players/_humanoid_%s/", bgCutsceneEventMap);
		if (bgCutsceneEventMap[0] && strlen(map_path) + strlen("mpanimevents.cfg") < MAX_QPATH)
		{
			bgAnimEvtTextUsed = 0; // (the Master's text has been read)
			bg_animParseIncluding++;
			BG_ParseAnimationEvtFile(map_path, animFileIndex, forced_index);
			bg_animParseIncluding--;
		}
		bgCutsceneEventMap[0] = '\0';
	}

	// Mark as parsed (only when not inside include)
	if (bg_animParseIncluding <= 0)
	{
		bgAllEvents[forced_index].eventsParsed = qtrue;
		Q_strncpyz(bgAllEvents[forced_index].filename, as_filename,
			sizeof(bgAllEvents[forced_index].filename));

		if (forced_index != 0)
			bgNumAnimEvents++;

		// SJE crash fix: a model without an (mp)animevents.cfg (rockettrooper, hazardtrooper, many creatures) still gets
		// this (empty, initialised) event slot. It used to get -1, which callers store in eventAnimIndex and later
		// index bgAllEvents[-1] with (crash in CG_PlayerAnimEventDo). Later calls for the same file returned this slot.
		used_index = forced_index;
	}

	return used_index;
}
#endif

/*
======================
BG_ParseAnimationFile

Read a configuration file containing animation counts and rates
models/players/visor/animation.cfg, etc

======================
*/
static qboolean R_IsHumanoidPath(const char* animName)
{
	if (!animName || !animName[0])
		return qfalse;

	// super battle droid / droideka: their own skeleton and animation.cfg (the "_humanoid" prefix would match them)
	if (BG_IsOwnSkeletonPath(animName))
		return qfalse;

	// SJE->MD parity (2026-10-13): the humanoid_prefixes list is bg_skeleton.c's now (shared with the ui)
	return BG_IsHumanoidFamilyPath(animName);
}

static void BG_SetAnimSetSkeletonInfo(int index, const char* filename);

// (as SP) How much slower a clip plays than animation.cfg says. SP slows the Tavion, dual and staff swings down and finds them by
// their distance from the clips of its move table (4, 5 and 6 styles further on). So it slows whatever else lies there as well,
// and MP's table names other clips in some rows: here it is SP's rows that count
static float BG_SaberAnimSlowdown(const int anim)
{
	static const int spRows[] =
	{
		BOTH_P1_S1_B_, BOTH_K1_S1_TL_MD, BOTH_K1_S1_TR_MD, BOTH_GRAPPLE_FIRE, BOTH_A6_SABERPROTECT_GRIEV, BOTH_A2_SPECIAL_ANI,
		BOTH_STAND1TO2_CAL, BOTH_STAND2TO1_CAL, BOTH_STAND1TO2_DOOKU, BOTH_STAND2TO1_DOOKU, BOTH_STAND1TO2_GALEN,
		BOTH_STAND2TO1_GALEN, BOTH_STAND1TO2_GRIEV, BOTH_STAND1TO2_MAUL, BOTH_STAND2TO1_MAUL, BOTH_STAND1TO2_PAL,
		BOTH_STAND2TO1_PAL, BOTH_STAND1TO2_REN, BOTH_STAND2TO1_REN, BOTH_STAND1TO2_VADER, BOTH_STAND2TO1_VADER,
		BOTH_A1_SPECIAL_YODA, BOTH_STAND2TO1_YODA
	};
	for (int x = LS_READY + 3; x < LS_MOVE_MAX; x++)
	{
		const int clip = saberMoveData[x].animToUse;
		switch (clip)
		{
		case BOTH_P7_S7_T_:
		case BOTH_A2_STABBACK1B:
		case BOTH_FORCELEAP_PALP:
		case BOTH_STABDOWN_BACKHAND:
		case BOTH_YODA_SPECIAL:
		case BOTH_BLOCKATTACK_LEFT:
		case BOTH_BLOCKATTACK_RIGHT:
		case BOTH_P1_S1_T1_:
		case BOTH_GRIEVOUS_SPIN:
		case BOTH_FORCELONGLEAP_ATTACK2:
		case BOTH_A4_SPECIAL:
		case BOTH_A5_SPECIAL:
		case BOTH_GRIEVOUS_PROTECT:
		case BOTH_SPINATTACKGRIEVOUS:
		case BOTH_GRIEVOUS_SABERON:
		case BOTH_GRIEVOUS_LUNGE:
		case BOTH_K1_S1_TL_ALT:
		case BOTH_K1_S1_TR_ALT:
		case BOTH_K1_S1_TL_OLD:
		case BOTH_K1_S1_TR_OLD:
		case BOTH_PARRY_WALK:
			continue; // MP's rows only
		default:
			break;
		}
		if (clip + SABER_ANIM_GROUP_SIZE * 4 == anim)
		{
			return 1.2f;
		}
		if (clip + SABER_ANIM_GROUP_SIZE * 5 == anim || clip + SABER_ANIM_GROUP_SIZE * 6 == anim)
		{
			return 1.1f;
		}
	}
	for (size_t i = 0; i < ARRAY_LEN(spRows); i++)
	{
		if (spRows[i] + SABER_ANIM_GROUP_SIZE * 4 == anim)
		{
			return 1.2f;
		}
		if (spRows[i] + SABER_ANIM_GROUP_SIZE * 5 == anim || spRows[i] + SABER_ANIM_GROUP_SIZE * 6 == anim)
		{
			return 1.1f;
		}
	}
	return 1.0f;
}

int bg_parse_animation_file(const char* filename, animation_t * anim_set, const qboolean is_humanoid)
{
	char* text_p = NULL;
	int i = 0;
	int used_index = 0;
	int next_index = bgNumAllAnims;
	qboolean dyn_alloc = qfalse;
	static char bgpa_ftext[BG_ANIM_TEXT_BUFFER_SIZE];
	fileHandle_t f = 0;

	bgpa_ftext[0] = '\0';

	// ------------------------------------------------------------
	// HUMANOID NORMALIZATION USING PREFIX LIST
	// Master animation style: every humanoid-family set is the master _humanoid one. Classic (default, server games):
	// a model's dedicated set (_humanoid_yoda...) keeps its own animation.cfg, as the renderer keeps its own GLA
	// (BG_HumanoidPathUsesMaster / R_MD_ChooseAnimGLA).
	// ------------------------------------------------------------
	if (R_IsHumanoidPath(filename) && BG_HumanoidPathUsesMaster(filename))
	{
		filename = "models/players/_humanoid/animation.cfg";
	}

	// ------------------------------------------------------------
	// NON-HUMANOID: check if already loaded
	// ------------------------------------------------------------
	if (!is_humanoid)
	{
		for (i = 0; i < bgNumAllAnims; i++)
		{
			if (!Q_stricmp(bgAllAnims[i].filename, filename))
			{
				return i; // already loaded
			}
		}

		// Allocate anim set if needed
		if (!anim_set)
		{
			if (!Q_stricmp(filename, "models/players/_humanoid/animation.cfg")) // (after the normalization above)
			{
				anim_set = bgHumanoidAnimations;
				next_index = 0;
			}
			else if (strstr(filename, "players/rockettrooper/"))
			{
				next_index = 1;
				anim_set = BG_AnimsetAlloc();
				dyn_alloc = qtrue;
				if (!anim_set)
				{
					return BG_AnimsetFullFallback(filename);
				}
			}
			else
			{
				anim_set = BG_AnimsetAlloc();
				dyn_alloc = qtrue;
				if (!anim_set)
				{
					return BG_AnimsetFullFallback(filename);
				}
			}
		}
	}
#ifdef _DEBUG
	else
	{
		assert(anim_set);
	}
#endif

	// ------------------------------------------------------------
	// LOAD FILE (only once for humanoid)
	// ------------------------------------------------------------
	if (!bgpa_ftext_loaded || !is_humanoid)
	{
		const int len = trap->FS_Open(filename, &f, FS_READ);
		if (len <= 0 || len >= (int)sizeof(bgpa_ftext) - 1)
		{
			if (len > 0)
			{
				trap->FS_Close(f);
				if (dyn_alloc)
				{
					BG_AnimsetFree();
				}
				Com_Error(ERR_DROP, "%s exceeds the allowed game-side animation buffer!", filename);
			}
			else
			{
				if (dyn_alloc)
				{
					BG_AnimsetFree();
				}
			}
			return -1;
		}

		trap->FS_Read(bgpa_ftext, len, f);
		bgpa_ftext[len] = 0;
		trap->FS_Close(f);
	}
	else
	{
		if (dyn_alloc)
		{
			assert(!"Should not have allocated dynamically for humanoid");
			BG_AnimsetFree();
		}
		return 0; // humanoid index
	}

	// ------------------------------------------------------------
	// PARSE ANIMATION.CFG
	// ------------------------------------------------------------
	text_p = bgpa_ftext;

	for (i = 0; i < MAX_ANIMATIONS; i++)
	{
		anim_set[i].firstFrame = 0;
		anim_set[i].numFrames = 0;
		anim_set[i].loopFrames = -1;
		anim_set[i].frameLerp = 100;
	}

	char realisticBlockingBuf[16] = { 0 };
	trap->Cvar_VariableStringBuffer("bg_realisticBlocking", realisticBlockingBuf, sizeof realisticBlockingBuf); // set by the server (g_main.c)
	const qboolean realisticBlocking = atoi(realisticBlockingBuf) ? qtrue : qfalse;

	while (1)
	{
		char* token = COM_Parse(&text_p);
		if (!token || !token[0])
		{
			break;
		}

		const int anim_num = AnimTable_GetID(token);
		if (anim_num == -1)
		{
#ifdef _DEBUG
			while (token[0])
			{
				token = COM_ParseExt(&text_p, qfalse);
			}
#endif
			continue;
		}

		token = COM_Parse(&text_p);
		if (!token) break;
		anim_set[anim_num].firstFrame = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		anim_set[anim_num].numFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		anim_set[anim_num].loopFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		float fps = (float)atof(token);
		if (fps == 0.0f) fps = 1.0f;

		if (fps < 0.0f)
		{
			anim_set[anim_num].frameLerp = (int)floor(1000.0f / fps);
		}
		else
		{
			anim_set[anim_num].frameLerp = (int)ceil(1000.0f / fps);
		}

		// as SP (NPC_stats.cpp G_ParseAnimationFile, AMD mode + MD attack speed, which MD MP always is): realistic
		// blocking slows the Tavion, dual and staff saber attacks down. The server's bg_realisticBlocking
		// (systeminfo) reaches the clients, so the server and the clients' prediction load the same speeds.
		if (g_SaberAttackSpeedMD.integer &&
			realisticBlocking)
		{
			anim_set[anim_num].frameLerp = (short)(anim_set[anim_num].frameLerp * BG_SaberAnimSlowdown(anim_num));
		}
	}

	// ------------------------------------------------------------
	// STORE RESULT
	// ------------------------------------------------------------
	if (anim_set == bgHumanoidAnimations)
	{
		BG_AddMapCutsceneAnims(anim_set); // the map's own cutscene clips, as SP
	}

	if (is_humanoid)
	{
		bgAllAnims[0].anims = anim_set;
		Q_strncpyz(bgAllAnims[0].filename, filename, sizeof(bgAllAnims[0].filename));
		bgpa_ftext_loaded = qtrue;
		used_index = 0;
	}
	else
	{
		bgAllAnims[next_index].anims = anim_set;
		Q_strncpyz(bgAllAnims[next_index].filename, filename, sizeof(bgAllAnims[next_index].filename));

		used_index = bgNumAllAnims;

		if (next_index > 1)
		{
			bgNumAllAnims++;
		}
		else
		{
			// only the slot 0 (_humanoid) load means "humanoid text loaded" (SJE fix): the rockettrooper slot 1 set it
			// too, so with a rockettrooper loaded first the master set was never loaded (NULL slot 0)
			if (next_index == 0)
			{
				bgpa_ftext_loaded = qtrue;
			}
			used_index = next_index;
		}

		if (next_index > 0)
		{
			BG_SetAnimSetSkeletonInfo(next_index, filename);
		}
	}

	return used_index;
}

/*
======================
MovieDuels: per anim set skeleton info and the own-skeleton anim resolver

A humanoid-family model kept on its own skeleton (BG_IsOwnSkeletonPath: super battle droid, droideka, rockettrooper,
protocol droid, wampa, jabba...) plays from its own animation.cfg, which has only a part of the anims MP's class code
asks for (the SBD_* anims were made for an old _humanoid-rigged model, the weapon tables ask for TORSO_WEAPONREADY3/4,
G_PickDeathAnim for BOTH_DEATH1..25...). A missing anim used to freeze the legs or torso in their last pose. For these
sets every anim the set lacks is resolved, once at load, to what SP plays for it or what the set has (SBD_* -> the JKA
anims MD SP uses, other weapon poses -> TORSO_WEAPONREADY2, death/knockdown/getup/jump/crouch/pain families -> the
set's own). The server timers, prediction and networked anim numbers all carry the resolved anim.
======================
*/
#define BG_GLA_SKEL_READ_SIZE	65536	// enough for the gla header and skeleton (bone names)
#define BG_GLA_HEADER_SIZE		100
#define BG_GLA_MAX_BONES		1024

static byte bgGLASkelBuf[BG_GLA_SKEL_READ_SIZE];

static int BG_ReadFileStart(const char* path, byte * buf, const int bufSize)
{
	fileHandle_t f = 0;
	const int len = trap->FS_Open(path, &f, FS_READ);

	if (!f)
	{
		return 0;
	}
	if (len <= 0)
	{
		trap->FS_Close(f);
		return 0;
	}

	const int n = len < bufSize ? len : bufSize;
	trap->FS_Read(buf, n, f);
	trap->FS_Close(f);
	return n;
}

static int BG_ReadFileInt(const byte * buf, const int len, const int ofs)
{
	int v = 0;

	if (ofs < 0 || ofs + (int)sizeof v > len)
	{
		return -1;
	}
	memcpy(&v, buf + ofs, sizeof v);
	return LittleLong(v);
}

// gla (mdxaHeader_t): numBones at 84; the bone offset table follows the 100 byte header, each bone starts with its name
static qboolean BG_GLAHasBone(const byte * buf, const int len, const char* boneName)
{
	if (len < BG_GLA_HEADER_SIZE || memcmp(buf, "2LGA", 4) != 0)
	{
		return qfalse;
	}

	const int numBones = BG_ReadFileInt(buf, len, 84);
	if (numBones <= 0 || numBones > BG_GLA_MAX_BONES)
	{
		return qfalse;
	}

	for (int i = 0; i < numBones; i++)
	{
		const int boneOfs = BG_ReadFileInt(buf, len, BG_GLA_HEADER_SIZE + i * 4);
		const int nameOfs = BG_GLA_HEADER_SIZE + boneOfs;
		if (boneOfs < 0 || nameOfs + MAX_QPATH > len)
		{
			return qfalse;
		}
		if (memchr(buf + nameOfs, 0, MAX_QPATH) && !Q_stricmp((const char*)(buf + nameOfs), boneName))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the bones the humanoid-only code uses (bolts, look angles, Motion, ragdoll, IK, dismemberment) - SJE's key-bone test
static const char* const bgHumanoidKeyBones[] = {
	"model_root", "pelvis", "Motion", "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium",
	"rhumerus", "lhumerus", "rradius", "lradius", "rhand", "lhand",
	"rfemurYZ", "lfemurYZ", "rtibia", "ltibia", "rtalus", "ltalus"
};

static qboolean BG_GLAIsHumanoid(const char* glaName)
{
	char path[MAX_QPATH] = { 0 };

	Com_sprintf(path, sizeof path, "%s.gla", glaName);
	const int glaLen = BG_ReadFileStart(path, bgGLASkelBuf, BG_GLA_SKEL_READ_SIZE);
	if (glaLen <= 0)
	{
		return qfalse;
	}

	for (int i = 0; i < (int)ARRAY_LEN(bgHumanoidKeyBones); i++)
	{
		if (!BG_GLAHasBone(bgGLASkelBuf, glaLen, bgHumanoidKeyBones[i]))
		{
			return qfalse;
		}
	}
	return qtrue;
}

// the NPC class whose bone layout a models/players folder's skeleton has (for the class-keyed bone code)
static int BG_SkelClassForFolder(const char* path)
{
	static const struct
	{
		const char* folder;
		int			skelClass;
	} folders[] = {
		{ "models/players/_humanoid_deka/", CLASS_DROIDEKA },
		{ "models/players/droideka/", CLASS_DROIDEKA },
		{ "models/players/_humanoid_sbd/", CLASS_SBD },
		{ "models/players/rockettrooper/", CLASS_ROCKETTROOPER },
		{ "models/players/wampa/", CLASS_WAMPA },
		{ "models/players/assassin_droid/", CLASS_ASSASSIN_DROID },
		{ "models/players/saber_droid/", CLASS_SABER_DROID },
		{ "models/players/hazardtrooper/", CLASS_HAZARD_TROOPER },
		{ "models/players/protocol/", CLASS_PROTOCOL },
		{ "models/players/rancor/", CLASS_RANCOR },
		{ "models/players/howler/", CLASS_HOWLER },
		{ "models/players/mark1/", CLASS_MARK1 },
		{ "models/players/mark2/", CLASS_MARK2 },
		{ "models/players/minemonster/", CLASS_MINEMONSTER },
		{ "models/players/sand_creature/", CLASS_SAND_CREATURE },
		{ "models/players/gonk/", CLASS_GONK },
		{ "models/players/r2d2/", CLASS_R2D2 },
		{ "models/players/r5d2/", CLASS_R5D2 },
		{ "models/players/probe/", CLASS_PROBE },
		{ "models/players/sentry/", CLASS_SENTRY },
		{ "models/players/interrogator/", CLASS_INTERROGATOR },
		{ "models/players/atst/", CLASS_ATST },
		{ "models/players/seeker/", CLASS_SEEKER },
		{ "models/players/remote/", CLASS_REMOTE },
	};

	for (int i = 0; i < (int)ARRAY_LEN(folders); i++)
	{
		if (!Q_stricmpn(path, folders[i].folder, (int)strlen(folders[i].folder)))
		{
			return folders[i].skelClass;
		}
	}
	return CLASS_NONE;
}

// the creature / droid folders that are playable as creature classes (BG_ClassIsCreature): their own sets also resolve
// the MP class anims they lack (jumps, crouches, deaths...), as the humanoid-family own skeletons do
static qboolean BG_IsCreaturePlayerPath(const char* path)
{
	static const char* const folders[] = {
		"models/players/r2d2/", "models/players/r5d2/", "models/players/gonk/", "models/players/protocol/",
		"models/players/wampa/", "models/players/rancor/", "models/players/howler/", "models/players/minemonster/"
	};

	for (int i = 0; i < (int)ARRAY_LEN(folders); i++)
	{
		if (!Q_stricmpn(path, folders[i], (int)strlen(folders[i])))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean BG_AnimHasFrames(const animation_t * animations, const int anim)
{
	return anim >= 0 && anim < MAX_ANIMATIONS && animations[anim].numFrames > 0 ? qtrue : qfalse;
}

// first anim of the list (ending with -1) the set has, -1 if none
static int BG_FirstAnimPresent(const animation_t * animations, const int* list)
{
	for (; *list >= 0; list++)
	{
		if (BG_AnimHasFrames(animations, *list))
		{
			return *list;
		}
	}
	return -1;
}

static qboolean BG_NameStarts(const char* name, const char* prefix)
{
	return !Q_stricmpn(name, prefix, (int)strlen(prefix)) ? qtrue : qfalse;
}

// odd trailing number (or none) -> 1, even -> 2: keeps death/dead variants apart
static qboolean BG_NameNumberIsEven(const char* name)
{
	const size_t len = strlen(name);
	size_t i = len;
	while (i > 0 && name[i - 1] >= '0' && name[i - 1] <= '9')
	{
		i--;
	}
	if (i == len)
	{
		return qfalse;
	}
	return atoi(name + i) % 2 == 0 ? qtrue : qfalse;
}

// MovieDuels Classic animation style: a model's dedicated humanoid set (_humanoid_yoda, _humanoid_galen...: the master's
// skeleton, its own animation.cfg) has the character's anims but not the MP-only ones the master set adds (BOTH_RUN3_MP,
// BOTH_SPRINT_MP, MELEE_STANCE_*, BOTH_PARRY_WALK*, other characters' stances...). What it plays for one it lacks:
// the same anim without the MP / variant suffix, a saber stance for a stance, a walk for a walking guard. -1: none.
static int BG_HumanoidSetCandidate(const animation_t * animations, const char* name)
{
	static const char* const suffixes[] = { "_MP", "_ALT", "_OLD", "_NEW", "_MD2", "_SABER" };
	static const int walk[] = { BOTH_WALK1, -1 };
	static const int saberStance[] = { BOTH_STAND2, BOTH_STAND1, -1 };
	static const int ignite[] = { BOTH_STAND1TO2, BOTH_STAND2, BOTH_STAND1, -1 };
	static const int stand[] = { BOTH_STAND1, -1 };
	const size_t nameLen = strlen(name);

	for (int i = 0; i < (int)ARRAY_LEN(suffixes); i++)
	{
		const size_t sufLen = strlen(suffixes[i]);
		char base[MAX_QPATH] = { 0 };

		if (nameLen <= sufLen || nameLen >= sizeof base || Q_stricmp(name + nameLen - sufLen, suffixes[i]))
		{
			continue;
		}
		memcpy(base, name, nameLen - sufLen);
		base[nameLen - sufLen] = 0;
		const int baseAnim = GetIDForString(animTable, base);
		if (BG_AnimHasFrames(animations, baseAnim))
		{
			return baseAnim;
		}
	}

	if (strstr(name, "IGNITION"))
	{
		return BG_FirstAnimPresent(animations, ignite);
	}
	if (BG_NameStarts(name, "MELEE_STANCE"))
	{
		return BG_FirstAnimPresent(animations, stand);
	}
	if (strstr(name, "STANCE"))
	{
		return BG_FirstAnimPresent(animations, saberStance);
	}
	if (strstr(name, "WALK") && !strstr(name, "WALKBACK"))
	{
		return BG_FirstAnimPresent(animations, walk);
	}
	return -1;
}

// The anim an own-skeleton set (or, humanoidSet, a dedicated humanoid set) plays for an anim it lacks (name, its MP
// anim name). -1: none of the candidates exists.
static int BG_OwnSkelReplacement(const animation_t * animations, const char* name, const qboolean legs, const qboolean humanoidSet)
{
	static const int sbdStandLegs[] = { BOTH_STAND1, -1 };
	static const int sbdStandTorso[] = { TORSO_WEAPONREADY2, TORSO_WEAPONIDLE2, BOTH_STAND1, -1 };
	static const int attack[] = { BOTH_ATTACK2, BOTH_ATTACK1, BOTH_ATTACK3, -1 };
	static const int melee[] = { BOTH_MELEE1, BOTH_ATTACK1, BOTH_ATTACK2, -1 };
	static const int run[] = { BOTH_RUN1, BOTH_WALK1, -1 };
	static const int runBack[] = { BOTH_RUNBACK1, BOTH_WALKBACK1, -1 };
	static const int walk[] = { BOTH_WALK1, -1 };
	static const int walkBack[] = { BOTH_WALKBACK1, BOTH_RUNBACK1, BOTH_WALK1, -1 };
	static const int strafeLeft[] = { BOTH_STRAFE_LEFT1, BOTH_WALK1, -1 };
	static const int strafeRight[] = { BOTH_STRAFE_RIGHT1, BOTH_WALK1, -1 };
	static const int ready[] = { TORSO_WEAPONREADY2, TORSO_WEAPONREADY3, TORSO_WEAPONIDLE2, TORSO_WEAPONIDLE3, -1 };
	static const int idle[] = { TORSO_WEAPONIDLE2, TORSO_WEAPONIDLE3, TORSO_WEAPONREADY2, TORSO_WEAPONREADY3, -1 };
	static const int raise[] = { TORSO_RAISEWEAP1, -1 };
	static const int drop[] = { TORSO_DROPWEAP1, -1 };
	static const int stand[] = { BOTH_STAND1, -1 };
	static const int death1[] = { BOTH_DEATH1, BOTH_DEATH2, -1 };
	static const int death2[] = { BOTH_DEATH2, BOTH_DEATH1, -1 };
	static const int fallDeath[] = { BOTH_FALLDEATH1, BOTH_DEATH1, BOTH_DEATH2, -1 };
	static const int dead1[] = { BOTH_DEAD1, BOTH_DEAD2, -1 };
	static const int dead2[] = { BOTH_DEAD2, BOTH_DEAD1, -1 };
	static const int fallDead[] = { BOTH_FALLDEAD1LAND, BOTH_DEAD1, BOTH_DEAD2, -1 };
	static const int pain[] = { BOTH_PAIN1, BOTH_PAIN2, -1 };
	static const int knockdown[] = { BOTH_KNOCKDOWN1, BOTH_PAIN1, -1 };
	static const int getup[] = { BOTH_GETUP1, BOTH_FORCE_GETUP_B3, -1 };
	static const int crouch[] = { BOTH_CROUCH1IDLE, BOTH_CROUCH1, BOTH_STAND1, -1 };
	static const int inAir[] = { BOTH_INAIR1, BOTH_JUMP1, BOTH_STAND1, -1 };
	static const int land[] = { BOTH_LAND1, BOTH_STAND1, -1 };
	const int* list = NULL;

	if (humanoidSet)
	{
		const int candidate = BG_HumanoidSetCandidate(animations, name);
		if (candidate >= 0)
		{
			return candidate;
		}
	}

	// the SBD class anims (MP asks for them for the SBD; only an old _humanoid-rigged model had them): what SP plays
	if (!Q_stricmp(name, "SBD_WEAPON_STANDING"))
	{
		list = legs ? sbdStandLegs : sbdStandTorso;
	}
	else if (!Q_stricmp(name, "SBD_WEAPON_OUT_STANDING"))
	{
		list = attack;
	}
	else if (!Q_stricmp(name, "SBD_RUNING_WEAPON"))
	{
		list = run;
	}
	else if (BG_NameStarts(name, "SBD_RUNBACK"))
	{
		list = runBack;
	}
	else if (BG_NameStarts(name, "SBD_WALKBACK"))
	{
		list = walkBack;
	}
	else if (BG_NameStarts(name, "SBD_WALK"))
	{
		list = walk;
	}
	else if (!Q_stricmp(name, "SBD_DEATH"))
	{
		list = death1;
	}
	else if (!Q_stricmp(name, "SBD_DEAD"))
	{
		list = dead1;
	}
	else if (!Q_stricmp(name, "SBD_PAIN"))
	{
		list = pain;
	}
	// weapon poses
	else if (BG_NameStarts(name, "TORSO_WEAPONREADY"))
	{
		list = legs ? stand : ready;
	}
	else if (BG_NameStarts(name, "TORSO_WEAPONIDLE"))
	{
		list = legs ? stand : idle;
	}
	else if (BG_NameStarts(name, "TORSO_RAISEWEAP"))
	{
		list = raise;
	}
	else if (BG_NameStarts(name, "TORSO_DROPWEAP"))
	{
		list = drop;
	}
	else if (BG_NameStarts(name, "BOTH_ATTACK"))
	{
		list = attack;
	}
	else if (BG_NameStarts(name, "BOTH_MELEE"))
	{
		list = melee;
	}
	// death, dead poses, pain, knockdown, getup
	else if (BG_NameStarts(name, "BOTH_FALLDEATH"))
	{
		list = fallDeath;
	}
	else if (BG_NameStarts(name, "BOTH_FALLDEAD"))
	{
		list = fallDead;
	}
	else if (BG_NameStarts(name, "BOTH_DEATH") || BG_NameStarts(name, "BOTH_DISMEMBER"))
	{
		list = BG_NameNumberIsEven(name) ? death2 : death1;
	}
	else if (BG_NameStarts(name, "BOTH_DEAD"))
	{
		list = BG_NameNumberIsEven(name) ? dead2 : dead1;
	}
	else if (BG_NameStarts(name, "BOTH_PAIN") || BG_NameStarts(name, "BOTH_CHOKE"))
	{
		list = pain;
	}
	else if (strstr(name, "KNOCKDOWN"))
	{
		list = knockdown;
	}
	else if (strstr(name, "GETUP"))
	{
		list = getup;
	}
	// movement
	else if (strstr(name, "RUNBACK"))
	{
		list = runBack;
	}
	else if (strstr(name, "WALKBACK"))
	{
		list = walkBack;
	}
	else if (strstr(name, "STRAFE_LEFT"))
	{
		list = strafeLeft;
	}
	else if (strstr(name, "STRAFE_RIGHT"))
	{
		list = strafeRight;
	}
	else if (BG_NameStarts(name, "BOTH_RUN") || BG_NameStarts(name, "BOTH_SPRINT") || BG_NameStarts(name, "BOTH_JOG"))
	{
		list = run;
	}
	else if (BG_NameStarts(name, "BOTH_WALK") || strstr(name, "CROUCH1WALK"))
	{
		list = walk;
	}
	else if (BG_NameStarts(name, "BOTH_CROUCH") || BG_NameStarts(name, "BOTH_UNCROUCH"))
	{
		list = crouch;
	}
	else if (strstr(name, "JUMP") || strstr(name, "INAIR") || strstr(name, "FLIP"))
	{
		list = inAir;
	}
	else if (BG_NameStarts(name, "BOTH_LAND") || BG_NameStarts(name, "BOTH_FORCELAND"))
	{
		list = land;
	}
	else if (BG_NameStarts(name, "BOTH_STAND"))
	{
		list = stand;
	}
	else
	{
		list = NULL;
	}

	if (list)
	{
		const int found = BG_FirstAnimPresent(animations, list);
		if (found >= 0)
		{
			return found;
		}
	}

	// last resort: the stand pose on the legs, the weapon-ready pose on the torso (a humanoid set: the stand pose)
	return BG_FirstAnimPresent(animations, legs || humanoidSet ? stand : sbdStandTorso);
}

// General Grievous' own set (see BG_FourArmAnims)
static animation_t* BG_FourArmSet(void);
static void BG_SetFourArmSet(animation_t * anims);

// MovieDuels: work out the skeleton flags of a newly loaded (non-master) anim set and, for an own-skeleton set, build
// its anim resolution tables.
static void BG_SetAnimSetSkeletonInfo(const int index, const char* filename)
{
	bgLoadedAnim_t* set = NULL;
	char gla[MAX_QPATH] = { 0 };

	if (index <= 0 || index >= MAX_ANIM_FILES)
	{
		return;
	}
	set = &bgAllAnims[index];
	if (set->skelChecked || !set->anims)
	{
		return;
	}
	set->skelChecked = qtrue;
	set->skelClass = BG_SkelClassForFolder(filename);
	if (MD_IsFourArmSet(filename))
	{
		BG_SetFourArmSet(set->anims);
	}
	const qboolean haveGLA = BG_SkeletonGLAForPath(filename, gla, sizeof gla);
	set->humanoidSkel = haveGLA && BG_GLAIsHumanoid(gla) ? qtrue : qfalse;
	// humanoid family: the cfg's folder ("models/players/_humanoid_sbd/...") or its GLA
	// ("models/players/hazardtrooper/hazardtrooper") is in the humanoid prefix list
	set->ownSkel = BG_IsOwnSkeletonPath(filename) &&
		(BG_IsHumanoidFamilyPath(filename) || (haveGLA && BG_IsHumanoidFamilyPath(gla)) ||
			set->skelClass == CLASS_DROIDEKA || BG_IsCreaturePlayerPath(filename)) ? qtrue : qfalse;
	set->resolveLegs = NULL;
	set->resolveTorso = NULL;

	// Classic animation style: a model's dedicated humanoid set (master skeleton, its own animation.cfg) also resolves
	// the MP-only anims it lacks (BG_HumanoidSetCandidate)
	const qboolean dedicatedHumanoid = !set->ownSkel && set->humanoidSkel && BG_IsHumanoidFamilyPath(filename) ? qtrue : qfalse;

	if (set->ownSkel || dedicatedHumanoid)
	{
		set->resolveLegs = (short*)BG_Alloc(sizeof(short) * MAX_ANIMATIONS);
		set->resolveTorso = (short*)BG_Alloc(sizeof(short) * MAX_ANIMATIONS);
		if (set->resolveLegs && set->resolveTorso)
		{
			for (int i = 0; i < MAX_ANIMATIONS; i++)
			{
				set->resolveLegs[i] = set->resolveTorso[i] = (short)i;
			}
			for (int i = 0; i < MAX_ANIMATIONS && animTable[i].name; i++)
			{
				const int anim = animTable[i].id;
				if (anim < 0 || anim >= MAX_ANIMATIONS || BG_AnimHasFrames(set->anims, anim))
				{
					continue;
				}
				const int legsAnim = BG_OwnSkelReplacement(set->anims, animTable[i].name, qtrue, dedicatedHumanoid);
				const int torsoAnim = BG_OwnSkelReplacement(set->anims, animTable[i].name, qfalse, dedicatedHumanoid);
				if (legsAnim >= 0)
				{
					set->resolveLegs[anim] = (short)legsAnim;
				}
				if (torsoAnim >= 0)
				{
					set->resolveTorso[anim] = (short)torsoAnim;
				}
			}
		}
		else
		{
			set->resolveLegs = set->resolveTorso = NULL;
		}
	}

#ifdef _DEBUG // the skeleton each animation set uses: Debug builds only (it printed on every join)
#ifdef _CGAME
	Com_Printf("Animation set %d (cgame): %s, %s%s skeleton\n", index, filename,
		set->ownSkel ? "own " : dedicatedHumanoid ? "dedicated " : "", set->humanoidSkel ? "humanoid" : "non-humanoid");
#else
	Com_Printf("Animation set %d (game): %s, %s%s skeleton\n", index, filename,
		set->ownSkel ? "own " : dedicatedHumanoid ? "dedicated " : "", set->humanoidSkel ? "humanoid" : "non-humanoid");
#endif
#endif
}

// the anim set slot these anims belong to (-1 if unknown)
static int BG_AnimSetIndexFor(const animation_t * animations)
{
	if (!animations)
	{
		return -1;
	}
	if (BG_IsHumanoidAnims(animations))
	{
		return 0;
	}
	if (BG_AnimsFourArms(animations))
	{
		animations = BG_FourArmSet(); // (one of its copies: the set they were made from)
	}
	for (int i = 0; i < MAX_ANIM_FILES; i++)
	{
		if (bgAllAnims[i].anims == animations)
		{
			return i;
		}
	}
	return -1;
}

int BG_ResolveOwnSkelAnim(const animation_t * animations, const int anim, const qboolean legs)
{
	if (!animations || anim < 0 || anim >= MAX_ANIMATIONS || BG_IsHumanoidAnims(animations) ||
		animations[anim].numFrames > 0)
	{
		return anim;
	}

	const int index = BG_AnimSetIndexFor(animations);
	if (index <= 0) // the tables exist for own-skeleton and dedicated humanoid sets only
	{
		return anim;
	}

	const short* table = legs ? bgAllAnims[index].resolveLegs : bgAllAnims[index].resolveTorso;
	return table ? table[anim] : anim;
}

int BG_AnimSetSkelClass(const animation_t * animations)
{
	const int index = BG_AnimSetIndexFor(animations);
	return index > 0 ? bgAllAnims[index].skelClass : CLASS_NONE;
}

qboolean BG_AnimSetIsHumanoid(const int animIndex)
{
	if (animIndex == 0)
	{
		return qtrue;
	}
	if (animIndex < 0 || animIndex >= MAX_ANIM_FILES)
	{
		return qfalse;
	}
	return bgAllAnims[animIndex].humanoidSkel ? qtrue : qfalse;
}

qboolean BG_AnimSetIsHumanoidLike(const int animIndex)
{
	return animIndex <= 1 || BG_AnimSetIsHumanoid(animIndex) ? qtrue : qfalse; // as the old "<= 1" checks
}

// The gonk's own set (models/players/gonk/animation.cfg). In SP every gonk has CLASS_GONK, also the player (the gonk's NPC
// file); in MP a player or bot drawn as the gonk has no NPC class and the class of the class menu, so its set tells it
qboolean BG_AnimSetIsGonk(const int animIndex)
{
	static const char gonkSet[] = "models/players/gonk/";
	return animIndex > 0 && animIndex < MAX_ANIM_FILES && !Q_stricmpn(bgAllAnims[animIndex].filename, gonkSet,
		(int)strlen(gonkSet)) ? qtrue : qfalse;
}

// The NPC class whose (odd) bone layout this skeleton has, for the class-keyed bone code (BG_ClassHasBadBones and
// BG_BoneOrientationsForClass). NPCs: their class, as before. Players and bots have no NPC class: the skeleton they
// were given decides (rockettrooper, droideka...).
int BG_SkeletonClass(const int NPC_class, const int animIndex)
{
	if (NPC_class != CLASS_NONE)
	{
		return NPC_class;
	}
	if (animIndex > 0 && animIndex < MAX_ANIM_FILES)
	{
		return bgAllAnims[animIndex].skelClass;
	}
	return CLASS_NONE;
}

// SP (CG_G2PlayerAngles, cg_players.cpp): whose legs turn the way he goes and whose back, neck and head turn to where he
// looks (BG_G2PlayerAngles), whatever skeleton he has. All but these: they turn as a whole, some with a head of its own
// (the game's bone angles, G_G2NPCAngles)
qboolean BG_BendsToView(const entityState_t * es, const int animIndex)
{
	if (BG_AnimSetIsHumanoidLike(animIndex))
	{
		return qtrue;
	}
	if (es->m_iVehicleNum)
	{
		return qfalse;
	}
	switch (BG_SkeletonClass(es->NPC_class, animIndex))
	{
	case CLASS_VEHICLE:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_SENTRY:
	case CLASS_PROBE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_ATST:
		return qfalse;
	default:
		return qtrue;
	}
}

// SJE->MD parity (2026-10-13): BG_ModelSkeletonFlags, BG_ClassIsCreature and BG_ClassSkeletonOk moved to bg_skeleton.c
// (shared with the ui's character menu, as in SJE MP)

// SP: r2d2/r5d2.npc WP_STUN_BATON, gonk.npc and protocol.npc WP_NONE: no melee for any of them (owner decision
// 2026-10-11: only R2-D2 keeps the stun; R5, gonk, protocol and the sith droid get nothing at all)
qboolean BG_ClassHasNoFists(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// SP bg_pmove PM_GentCantJump
qboolean BG_ClassCantJump(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
		return qtrue;
	default:
		return qfalse;
	}
}

// a model on its own (not humanoid) skeleton with no real jump anim: no BOTH_JUMP1, or one that only repeats the stand
// pose (galak_mech). It can't jump (as SP, whose NPCs of these never jump); the jump key plays a taunt (G_NoJumpTaunt)
qboolean BG_AnimSetCantJump(const int animIndex)
{
	if (animIndex <= 0 || animIndex >= MAX_ANIM_FILES || animIndex >= bgNumAllAnims || BG_AnimSetIsHumanoidLike(animIndex))
	{
		return qfalse;
	}
	const animation_t* anims = bgAllAnims[animIndex].anims;
	if (!anims)
	{
		return qfalse;
	}
	if (anims[BOTH_JUMP1].numFrames <= 0)
	{
		return qtrue;
	}
	return anims[BOTH_JUMP1].firstFrame == anims[BOTH_STAND1].firstFrame
		&& anims[BOTH_JUMP1].numFrames == anims[BOTH_STAND1].numFrames ? qtrue : qfalse;
}

// a model on its own (not humanoid) skeleton with no real crouch anim: no BOTH_CROUCH1IDLE, or one that only repeats the
// stand pose (protocol droid, R2/R5, gonk, saber droid, the creatures: Update9.pk3 maps their crouch to the stand
// frames). Players and bots on it don't crouch (full height, PmoveSingle); the crouch key plays a taunt (G_NoJumpTaunt)
qboolean BG_AnimSetCantCrouch(const int animIndex)
{
	if (animIndex <= 0 || animIndex >= MAX_ANIM_FILES || animIndex >= bgNumAllAnims || BG_AnimSetIsHumanoidLike(animIndex))
	{
		return qfalse;
	}
	const animation_t* anims = bgAllAnims[animIndex].anims;
	if (!anims)
	{
		return qfalse;
	}
	if (anims[BOTH_CROUCH1IDLE].numFrames <= 0)
	{
		return qtrue;
	}
	return anims[BOTH_CROUCH1IDLE].firstFrame == anims[BOTH_STAND1].firstFrame
		&& anims[BOTH_CROUCH1IDLE].numFrames == anims[BOTH_STAND1].numFrames ? qtrue : qfalse;
}

// classes whose anims always move the whole body (beasts and the weaponless / handless droids): the cgame drives
// lower_lumbar with the legs anim, and their attacks are whole-body anims
qboolean BG_ClassIsWholeBody(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
	case BCLASS_R5D2:
	case BCLASS_GONK:
	case BCLASS_PROTOCOL:
	case BCLASS_WAMPA:
	case BCLASS_RANCOR:
	case BCLASS_HOWLER:
	case BCLASS_MINEMONSTER:
		return qtrue;
	default:
		return qfalse;
	}
}

// The smallest creatures (gonk, howler, mine monster) are 30-32 units tall in SP, which put their first-person eye 2-4
// units above the origin (inside the model). They get this minimum height instead (SJE owner decision 2026-10-11): stand
// maxs 20, view height 16 (eye 40 above the floor, 4 below the top of the bbox).
#define CREATURE_MIN_HEIGHT	44

// bbox from the SP .npc "width" (mins/maxs x and y) and "height"/"crouchheight" (maxs z = value + DEFAULT_MINS_2).
// Only classes whose size differs from a human; the humanoid-shaped droids keep the normal player box.
qboolean BG_ClassCreatureSize(const int botclass, float* halfWidth, int* standheight, int* crouchheight)
{
	float w = 0.0f;
	int h = 0, c = 0;

	switch (botclass)
	{
	case BCLASS_R2D2:	// r2d2.npc / r5d2.npc: width 12, height 40
	case BCLASS_R5D2:
		w = 12;
		h = 40;
		c = 40;
		break;
	case BCLASS_GONK:	// gonk.npc: width 12, height 32
		w = 12;
		h = CREATURE_MIN_HEIGHT;	// SP 32
		c = CREATURE_MIN_HEIGHT;
		break;
	case BCLASS_WAMPA:	// wampa.npc: width 30, height 128, crouchheight 80 (scale 150)
		w = 30;
		h = 128;
		c = 80;
		break;
	case BCLASS_RANCOR:	// rancor.npc: width 60, height 160, crouchheight 128 - at 70% (the SP rancor does not fit MP maps;
		// its model scale is 70 too, g_classmodels.h / BG_ClassCreatureScale)
		w = 42;
		h = 112;
		c = 90;
		break;
	case BCLASS_HOWLER:	// howler.npc: height 32, crouchheight 32, no width (SP default 15)
		w = 15;
		h = CREATURE_MIN_HEIGHT;	// SP 32
		c = CREATURE_MIN_HEIGHT;
		break;
	case BCLASS_MINEMONSTER:	// minemonster.npc: width 9, height 30
		w = 9;
		h = CREATURE_MIN_HEIGHT;	// SP 30
		c = CREATURE_MIN_HEIGHT;
		break;
	default:
		return qfalse;
	}
	if (halfWidth)
	{
		*halfWidth = w;
	}
	if (standheight)
	{
		*standheight = h + DEFAULT_MINS_2;
	}
	if (crouchheight)
	{
		*crouchheight = c + DEFAULT_MINS_2;
	}
	return qtrue;
}

// The attack anims the SP AI of these classes plays (AI_Wampa, AI_Rancor, AI_Howler, AI_MineMonster), primary / alt fire.
// R2-D2: the stun zap (BOTH_ATTACK3, as WeaponAttackAnim; the r2d2 cfg aliases it to a jolt).
int BG_ClassCreatureAttackAnim(const int botclass, const int weapon, const qboolean alt)
{
	switch (botclass)
	{
	case BCLASS_WAMPA:	// slash / backhand
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK3 : BOTH_ATTACK1 : -1;
	case BCLASS_RANCOR:	// smash / bite
		return weapon == WP_MELEE ? alt ? BOTH_MELEE2 : BOTH_MELEE1 : -1;
	case BCLASS_HOWLER:	// lunge / tongue
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK2 : BOTH_ATTACK1 : -1;
	case BCLASS_MINEMONSTER:	// bite / big bite
		return weapon == WP_MELEE ? alt ? BOTH_ATTACK2 : BOTH_ATTACK1 : -1;
	case BCLASS_R2D2:
	case BCLASS_R5D2:
		return weapon == WP_STUN_BATON ? BOTH_ATTACK3 : -1;
	default:
		return -1;
	}
}

// the SP NPC class of a creature class (death effects), CLASS_NONE otherwise
int BG_ClassCreatureNPCClass(const int botclass)
{
	switch (botclass)
	{
	case BCLASS_R2D2:
		return CLASS_R2D2;
	case BCLASS_R5D2:
		return CLASS_R5D2;
	case BCLASS_GONK:
		return CLASS_GONK;
	case BCLASS_PROTOCOL:
		return CLASS_PROTOCOL;
	case BCLASS_WAMPA:
		return CLASS_WAMPA;
	case BCLASS_RANCOR:
		return CLASS_RANCOR;
	case BCLASS_HOWLER:
		return CLASS_HOWLER;
	case BCLASS_MINEMONSTER:
		return CLASS_MINEMONSTER;
	case BCLASS_ASSASSIN_DROID:
		return CLASS_ASSASSIN_DROID;
	case BCLASS_HAZARDTROOPER:
		return CLASS_HAZARD_TROOPER;
	case BCLASS_SABER_DROID:
		return CLASS_SABER_DROID;
	default:
		return CLASS_NONE;
	}
}

#ifndef _CGAME
/*
===================
LEGS Animations
Base animation for overall body
===================
*/
#ifdef _DEBUG
// d_animLog 1 (Debug builds only, 2026-11-03): the anims the player (client 0) and entity d_animLogEnt start on the
// legs / torso, server side, in the same lines as SP's d_animLog (bg_panimate.cpp PM_SetAnimFinal), to compare them
static void BG_AnimLog(const playerState_t * ps, const char* part, const int anim, const qboolean restart)
{
	if (d_animLog.integer && (ps->clientNum == 0 || ps->clientNum == d_animLogEnt.integer) && anim >= 0
		&& anim < MAX_ANIMATIONS)
	{
		Com_Printf("ANIMLOG %8d ent %3d %-5s %4d %s%s\n", level.time, ps->clientNum, part, anim, animTable[anim].name,
			restart ? " (restart)" : "");
	}
}
#endif
#endif

/*
===================
LEGS Animations
Base animation for overall body
===================
*/
// (2026-12-22) an anim number that is none (-1, an anim nobody picked): the snapshot sends it as 65535, and every client dropped
// out with "Bad animation number: 65535". The one he plays goes on; the server's console says who it was, once a second
static qboolean BG_BadAnim(const playerState_t * ps, const char* part, const int anim)
{
	if (anim >= 0 && anim < MAX_TOTALANIMATIONS)
	{
		return qfalse;
	}
#ifndef _CGAME
	{
		static int told;

		if (level.time > told + 1000 || level.time < told)
		{
			const gentity_t* ent = ps->clientNum >= 0 && ps->clientNum < ENTITYNUM_WORLD ? &g_entities[ps->clientNum] : NULL;
			const int legs = ps->legsAnim, torso = ps->torsoAnim;

			told = level.time;
			Com_Printf("^3BG_SetAnim: bad anim %d (%s) for %s %d: legs %s, torso %s, weapon %d, health %d\n", anim, part,
				ent && ent->NPC_type ? ent->NPC_type : "client", ps->clientNum,
				legs >= 0 && legs < MAX_ANIMATIONS ? animTable[legs].name : "?",
				torso >= 0 && torso < MAX_ANIMATIONS ? animTable[torso].name : "?", ps->weapon, ps->stats[STAT_HEALTH]);
		}
	}
#endif
	return qtrue;
}

// How long a clip blends in. SP gives Ghoul2 the time together with the clip (PM_SetAnim's blendTime). Here every client plays the
// clips by itself, so six bits of PlayerEffectFlags tell it: three for the torso's clip, three for the legs'
static const int bg_clipBlend[8] = { 100, 0, 50, 150, 200, 250, 350, 400 }; // msec (the first: a call that names no time)
static int bg_nextBlend = 0; // for the clips PM_SetAnimBlend is setting

int BG_ClipBlend(const int effectFlags, const qboolean torso)
{
	return bg_clipBlend[effectFlags >> (torso ? PEF_BLENDTORSO : PEF_BLENDLEGS) & 7];
}

static void BG_NoteClipBlend(playerState_t * ps, const int bits)
{
	ps->PlayerEffectFlags = ps->PlayerEffectFlags & ~(7 << bits) | bg_nextBlend << bits;
}

static void BG_StartLegsAnim(playerState_t * ps, const int anim)
{
	if (BG_BadAnim(ps, "legs", anim))
	{
		return;
	}
	if (ps->pm_type >= PM_DEAD)
	{
		//vehicles are allowed to do this.. IF it's a vehicle death anim
		if (ps->clientNum < MAX_CLIENTS || anim != BOTH_VT_DEATH1)
		{
			return;
		}
	}
	if (ps->legsTimer > 0)
	{
		return; // a high priority animation is running
	}

#ifdef _CGAME
	if (ps->legsAnim == anim)
	{
#else
#ifdef _DEBUG
	BG_AnimLog(ps, "LEGS", anim, ps->legsAnim == anim ? qtrue : qfalse);
#endif

	if (ps->legsAnim == anim)
	{
		BG_FlipPart(ps, SETANIM_LEGS);
	}
	else if (g_entities[ps->clientNum].s.legsAnim == anim)
	{
#endif
		//toggled anim to one anim then back to the one we were at previously in
		//one frame, indicating that anim should be restarted.
		BG_FlipPart(ps, SETANIM_LEGS);
	}
	ps->legsAnim = anim;
	BG_NoteClipBlend(ps, PEF_BLENDLEGS);
	}

static void BG_StartTorsoAnim(playerState_t * ps, int anim);

// MovieDuels: the droideka's rolled-up / folding legs anims (SP): its torso plays the same anim (the ball has no
// separate torso pose), so walker-pose torso bones never mix with ball-pose legs
static qboolean BG_DekaRollAnim(const int anim)
{
	return anim == BOTH_RUN1 || anim == BOTH_RUNBACK1 || anim == BOTH_RUN1START || anim == BOTH_RUN1STOP ? qtrue : qfalse;
}

static qboolean PM_DekaRolling(void)
{
	return pm && pm->ps && pm->ps->stats[STAT_HEALTH] > 0 && pm->ps->pm_type < PM_DEAD &&
		BG_DekaRollAnim(pm->ps->legsAnim) && BG_AnimSetSkelClass(pm->animations) == CLASS_DROIDEKA ? qtrue : qfalse;
}

// keep the droideka's torso on its legs anim while it rolls (called after every legs change and once per pmove)
void PM_DekaSyncTorso(void)
{
	if (!PM_DekaRolling() || pm->ps->torsoAnim == pm->ps->legsAnim)
	{
		return;
	}
	BG_StartTorsoAnim(pm->ps, pm->ps->legsAnim);
	pm->ps->torsoTimer = pm->ps->legsTimer;
}

// SP (PM_SetAnimFinal, "Make Sure This Character Has Such An Anim"): an anim the model's set has no frames for is not
// set, the model keeps what it plays. BG_SetAnim does that here as well; the setters below did not. For the sets of
// other skeletons (droids, creatures): the mark2 droid has no stand, so its kneel stays when its hold time is over -
// the stand it does not have used to replace it, and its AI started the kneel again every second, for ever.
static qboolean PM_OtherSkelLacksAnim(const int anim)
{
	if (!pm->animations || anim < 0 || anim >= MAX_ANIMATIONS || BG_AnimHasFrames(pm->animations, anim))
	{
		return qfalse;
	}
	const int index = BG_AnimSetIndexFor(pm->animations);
	return index > 0 && bgAllAnims[index].skelChecked && !bgAllAnims[index].humanoidSkel ? qtrue : qfalse;
}

extern qboolean pm_gunStanceTorsoLock;
void PM_ContinueLegsAnim(int anim)
{
	if (pm_gunStanceTorsoLock)
	{
		return;
	}
	// own skeleton: the anim it plays for this one, resolved before the early-out (else the BG_FlipPart in
	// BG_StartLegsAnim would restart a looping anim every frame)
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qtrue);
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}

	if (pm->ps->legsAnim == anim)
	{
		return;
	}
	if (pm->ps->legsTimer > 0 || pm->ps->legsTimer == -1)
	{
		return; // a high priority animation is running
	}

	BG_StartLegsAnim(pm->ps, anim);
	PM_DekaSyncTorso();
}

void PM_ForceLegsAnim(int anim)
{
	const int requested = anim;
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qtrue);

	if (anim != requested && pm->ps->legsAnim == anim)
	{
		return; // a substituted anim that is already playing: don't restart it every frame (see PM_StartTorsoAnim)
	}
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}

	if (PM_InSpecialJump(pm->ps->legsAnim) &&
		pm->ps->legsTimer > 0 &&
		!PM_InSpecialJump(anim))
	{
		return;
	}

	if (BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		pm->ps->legsTimer > 0 &&
		!BG_InRoll(pm->ps, anim))
	{
		return;
	}

	pm->ps->legsTimer = 0;
	BG_StartLegsAnim(pm->ps, anim);
	PM_DekaSyncTorso();
}

/*
===================
TORSO Animations
Override animations for upper body
===================
*/
static void BG_StartTorsoAnim(playerState_t * ps, int anim)
{
	if (BG_BadAnim(ps, "torso", anim))
	{
		return;
	}
	if (ps->pm_type >= PM_DEAD)
	{
		return;
	}

#ifdef _CGAME
	if (ps->torsoAnim == anim)
	{
#else
#ifdef _DEBUG
	BG_AnimLog(ps, "TORSO", anim, ps->torsoAnim == anim ? qtrue : qfalse);
#endif

	if (ps->torsoAnim == anim)
	{
		BG_FlipPart(ps, SETANIM_TORSO);
	}
	else if (g_entities[ps->clientNum].s.torsoAnim == anim)
	{
#endif
		//toggled anim to one anim then back to the one we were at previously in
		//one frame, indicating that anim should be restarted.
		BG_FlipPart(ps, SETANIM_TORSO);
	}
	ps->torsoAnim = anim;
	BG_NoteClipBlend(ps, PEF_BLENDTORSO);
	}

// SP's PM_TorsoAnimation does nothing for an NPC a script makes march with his hands up (SET_FORCED_MARCH, the warden
// on artus_detention): his torso keeps TORSO_SURRENDER_START, which his AI sets (AI_Default.c NPC_BSDefault). MP has no
// PM_TorsoAnimation - pmove's torso anims come through PM_StartTorsoAnim / PM_SetAnim - so these leave his torso alone;
// the game's NPC_SetAnim (BG_SetAnim) still plays a script's anims on it, as in SP.
static qboolean PM_ForcedMarchTorso(void)
{
#ifdef _CGAME
	return qfalse;
#else
	const gentity_t* self = pm->ps->clientNum >= MAX_CLIENTS && pm->ps->clientNum < ENTITYNUM_WORLD
		? &g_entities[pm->ps->clientNum] : NULL;
	return self && self->NPC && (self->NPC->scriptFlags & SCF_FORCED_MARCH) ? qtrue : qfalse;
#endif
}

extern qboolean pm_gunStanceTorsoLock;

void PM_StartTorsoAnim(int anim)
{
	if (pm_gunStanceTorsoLock || PM_ForcedMarchTorso())
	{
		return;
	}
	const int requested = anim;
	anim = BG_ResolveOwnSkelAnim(pm->animations, anim, qfalse); // own skeleton: the anim it plays for this one

	if (anim != requested && pm->ps->torsoAnim == anim)
	{
		// a substituted anim that is already playing: code that compares torsoAnim with the anim it asks for
		// (e.g. "torsoAnim != PM_GetWeaponReadyAnim()") would otherwise restart it (BG_FlipPart) every frame
		return;
	}

	if (PM_DekaRolling() && anim != pm->ps->legsAnim)
	{// rolling droideka: the torso stays on the legs anim
		PM_DekaSyncTorso();
		return;
	}
	if (PM_OtherSkelLacksAnim(anim))
	{
		return;
	}
	if (pm->ps->torsoTimer == -1 && anim != pm->ps->torsoAnim)
	{// (2026-12-17) an action's anim (a shot...) ends a script's torso hold (timer -1), as in SP, where these anims are
		// set with SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD and get a timer of their own. Left at -1, the weapon poses
		// after it would wait for ever (PM_StartGunTorsoPose leaves a held torso alone).
		BG_SetTorsoAnimTimer(pm->ps, 0);
	}
	BG_StartTorsoAnim(pm->ps, anim);
}

#ifndef _CGAME
/*
-------------------------
PM_SetLegsAnimTimer
-------------------------
*/
extern void Q3_TaskIDClear(int* taskID);
#endif

void BG_SetLegsAnimTimer(playerState_t * ps, const int time)
{
	ps->legsTimer = time;

	if (ps->legsTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional.  NOTENOTE Yeah this seems dumb, but it mirrors SP.
		ps->legsTimer = 0;
	}
#ifndef _CGAME
	if (!ps->legsTimer && trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER))
	{
		//Waiting for legsAnimTimer to complete, and it just got set to zero
		if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH))
		{
			//Not waiting for top
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&g_entities[ps->clientNum].taskID[TID_ANIM_LOWER]); //Bottom is done, regardless
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER))
			{
				//top is done and we're done
				trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH);
			}
		}
	}
#endif
}

/*
-------------------------
PM_SetTorsoAnimTimer
-------------------------
*/
void BG_SetTorsoAnimTimer(playerState_t * ps, const int time)
{
	ps->torsoTimer = time;

	if (ps->torsoTimer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional.  NOTENOTE Yeah this seems dumb, but it mirrors SP.
		ps->torsoTimer = 0;
	}
#ifndef _CGAME
	if (!ps->torsoTimer && trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER))
	{
		//Waiting for torsoAnimTimer to complete, and it just got set to zero
		if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH))
		{
			//Not waiting for bottom
			trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_UPPER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&g_entities[ps->clientNum].taskID[TID_ANIM_UPPER]); //Top is done, regardless
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_LOWER))
			{
				//lower is done and we're done
				trap->ICARUS_TaskIDComplete((sharedEntity_t*)&g_entities[ps->clientNum], TID_ANIM_BOTH);
			}
		}
	}
#endif
}

/*
-------------------------
PM_SetAnimFinal
-------------------------
*/

// SP's PM_SetAnimFinal: how long a clip is held - its pictures less one, at the speed it plays
static int BG_HoldTime(const animation_t * clip, const float speed, const int setAnimFlags)
{
	const float picture = fabsf((float)clip->frameLerp);
	const int msec = (int)((float)(clip->numFrames - 1) * picture / (speed > 0.0f ? speed : 1.0f));

	if (setAnimFlags & SETANIM_FLAG_HOLDLESS && speed == 1.0f)
	{// one less, the timer runs out in the frame in which the clip ends
		return msec > 1 ? msec - 1 : (int)picture;
	}
	return msec;
}

static void BG_SetAnimFinal(playerState_t * ps, const animation_t * animations, const int setAnimParts, const int anim, const int setAnimFlags)
{
	float editAnimSpeed = 1.0f;

	if (animations == NULL)
	{
		Com_Printf("BG_SetAnimFinal: animations is NULL\n");
		return;
	}

	if (anim < 0)
	{
		Com_Printf("BG_SetAnimFinal: invalid anim index %d\n", anim);
		return;
	}

	if (animations[anim].firstFrame <= 0 && animations[anim].numFrames <= 0)
	{
		Com_Printf("BG_SetAnimFinal: animation %d has no frames (firstFrame=%d, numFrames=%d)\n",
			anim, animations[anim].firstFrame, animations[anim].numFrames);
		return;
	}

	// Allow saber system to adjust animation speed
	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, anim, &editAnimSpeed, ps->userInt3, ps->PlayerEffectFlags);
	// quicker on a ledge with Force Jump 2 or more, and with Force speed where it slows the world down
	editAnimSpeed *= BG_LedgeAnimSpeed(ps->PlayerEffectFlags, anim) * BG_ForceAnimMod(ps->fd.forcePowersActive, anim);

	// (a rider's seat on an animal keeps no time of its own: PM_VehicleWeaponAnimate starts his swings when none runs)
	const int held = setAnimFlags & SETANIM_FLAG_HOLD || setAnimFlags & SETANIM_FLAG_HOLDLESS && !ps->m_iVehicleNum;

	// Set torso anim
	if ((setAnimParts & SETANIM_TORSO) != 0)
	{
		// Don't restart if already playing and no restart/pace flags
		if ((ps->torsoAnim == anim) &&
			((setAnimFlags & SETANIM_FLAG_RESTART) == 0) &&
			((setAnimFlags & SETANIM_FLAG_PACE) == 0))
		{
			goto setAnimLegs;
		}

		// Or if a more important anim is running
		if (((ps->torsoTimer > 0) || (ps->torsoTimer == -1)) &&
			(((setAnimFlags & SETANIM_FLAG_PACE) != 0 && ps->torsoAnim == anim) ||
				((setAnimFlags & SETANIM_FLAG_OVERRIDE) == 0)))
		{
			goto setAnimLegs;
		}

		// or while the Dark Stasis cast throw plays: it owns the torso until it is over (2026-10-27, DH)
		if (ps->torsoAnim == BOTH_FORCE_REPULSE && anim != BOTH_FORCE_REPULSE && ps->torsoTimer > 0
			&& ps->fd.forcePowersActive & 1 << FP_DARK_STASIS && ps->stats[STAT_HEALTH] > 0)
		{
			goto setAnimLegs;
		}

		BG_StartTorsoAnim(ps, anim);

		if (held)
		{
			ps->torsoTimer = BG_HoldTime(&animations[anim], editAnimSpeed, setAnimFlags);
		}
	}

setAnimLegs:
	// Set legs anim
	if ((setAnimParts & SETANIM_LEGS) != 0)
	{
		// Don't reset if it's already running the anim
		if ((ps->legsAnim == anim) &&
			((setAnimFlags & SETANIM_FLAG_RESTART) == 0) &&
			((setAnimFlags & SETANIM_FLAG_PACE) == 0))
		{
			goto setAnimDone;
		}

		if (((ps->legsTimer > 0) || (ps->legsTimer == -1)) &&
			(((setAnimFlags & SETANIM_FLAG_PACE) != 0 && ps->legsAnim == anim) ||
				((setAnimFlags & SETANIM_FLAG_OVERRIDE) == 0)))
		{
			goto setAnimDone;
		}

		BG_StartLegsAnim(ps, anim);

		if (held)
		{
			ps->legsTimer = BG_HoldTime(&animations[anim], editAnimSpeed, setAnimFlags);

			// Running/walking anims get shortened under Force Speed
			if ((PM_RunningAnim(anim) == qtrue) ||
				(PM_WalkingAnim(anim) == qtrue)) // these guys are ok, they don't actually reference pm
			{
				if ((ps->fd.forcePowersActive & (1 << FP_SPEED)) != 0 && bg_worldScale >= 1.0f)
				{
					ps->legsTimer = (int)((float)ps->legsTimer / 1.7f);
				}
			}
		}
	}

setAnimDone:
	return;
}

qboolean BG_HasAnimation(const int anim_index, const int animation)
{
	//must be a valid anim number
	if (animation < 0 || animation >= MAX_ANIMATIONS)
	{
		return qfalse;
	}

	//Must have a file index entry
	if (anim_index < 0 || anim_index > bgNumAllAnims || anim_index >= MAX_ANIM_FILES) // MovieDuels: also the array bound (and a null set below)
		return qfalse;

	const animation_t* animations = bgAllAnims[anim_index].anims;
	if (!animations)
	{
		return qfalse;
	}

	//No frames, no anim
	if (animations[animation].numFrames == 0)
		return qfalse;

	//Has the sequence
	return qtrue;
}

qboolean BG_JetpackFlightAnim(const int anim)
{
	return anim >= BOTH_JETPACK_IDLE && anim <= BOTH_JETPACK_PISTOL_START_RIGHT ? qtrue : qfalse;
}

//I want to be able to use this on a playerstate even when we are not the focus
//of a pmove too so I have ported it to true BGishness.
//Please do not reference pm in this function or any functions that it calls,
//or I will cry. -rww
// ---------------------------------------------------------------------------------------------------------------------
// Animation styles (SP's per-character animations): a style has its own version of many anims, named with its suffix
// (BOTH_JUMP1 -> BOTH_JUMP1_GALEN, BOTH_RUN1 -> BOTH_RUN1_VADER...); SP's style code picks them in place of the base
// anim. Here the same happens for every anim set through BG_SetAnim, for the kinds of anims SP's style code covers:
// stands / idles, walking, running, sprinting, jumping, landing, flips, dashes, ledge moves, saber stances, weapon poses
// and force gestures (plus the single anims in bgAnimStyleExact). Saber attacks, parries and kicks are swapped in
// PM_SetSaberMove instead (PM_ApplySaberAnimOverride in bg_saber.c), as SP does.
// ---------------------------------------------------------------------------------------------------------------------
static const char* const bgAnimStyleSuffix[ANIMSTYLE_COUNT] =
{
	NULL,		// DEFAULT
	"ANI",		// ANAKIN
	"BDROID",	// BATTLEDROID
	"BEN",		// BENKENOBI
	"CAL",		// CAL_KESTIS
	"CLO",		// CLONETROOPER (SP: TORSO_WEAPONIDLE2_CLO, BOTH_ATTACK2_CLO...)
	"DF2",		// DARKFORCES2
	"DOOKU",	// COUNT_DOOKU
	"GALEN",	// GALEN_MAREK
	"GON",		// QUI_GON_JINN (SP: BOTH_STAND2IDLE1_GON, BOTH_SABERSLOW_STANCE_JKA_GON)
	"GRIEV",	// GRIEVOUS
	"JANGO",	// JANGO
	"KOTOR",	// KOTOR
	"LUKE",		// LUKE_SKYWALKER
	"MACE",		// MACE_WINDU
	"MAUL",		// MAUL
	"MD",		// MOVIEDUELS
	"OBI",		// OBIWAN
	"OBI3",		// OBIWAN_EP3
	"PAL",		// PALPATINE
	"REB",		// REBELS
	"REN",		// KYLO_REN
	"REY",		// REY
	"VADER",	// VADER
	"YODA",		// YODA
	"AHSOKA",	// AHSOKA
	"GRIEV4"	// GRIEVOUS4
};

// A style that moves as another one does, with clips of its own over that one's (Ahsoka: Starkiller; Grievous with four
// arms: Grievous): the code plays the other style's NAME_<SET> anims for it, in its copy they have its frames
static int BG_StyleMovesAs(const int style)
{
	return style == ANIMSTYLE_AHSOKA ? ANIMSTYLE_GALEN_MAREK : style == ANIMSTYLE_GRIEVOUS4 ? ANIMSTYLE_GRIEVOUS : style;
}

static const char* const bgAnimStyleFamilies[] =
{
	"BOTH_STAND", "BOTH_WALK", "BOTH_RUN", "BOTH_JOG", "BOTH_SPRINT", "BOTH_JUMP", "BOTH_INAIR", "BOTH_LAND",
	"BOTH_FLIP", "BOTH_DASH", "BOTH_LEDGE", "BOTH_CROUCH", "BOTH_TURN", "BOTH_MEDITATE", "BOTH_SHOWOFF", "BOTH_MENUIDLE",
	"BOTH_SABERFAST_STANCE", "BOTH_SABERSLOW_STANCE", "BOTH_SABERDESANN_STANCE", "BOTH_SABERTAVION_STANCE",
	"BOTH_SABERDUAL_STANCE", "BOTH_SABERSTAFF_STANCE", "BOTH_SABERSINGLECROUCH", "BOTH_STANCE",
	"TORSO_WEAPON", "BOTH_WEAPON", "BOTH_FORCE", "BOTH_MINDTRICK", "BOTH_GRAPPLE"
};

// Single anims (exact names) SP's style code also swaps for the character's own version: gun shots (SP PM_Weapon),
// the saber pull (catching a thrown saber), the jetpack flamethrower, the ceiling drop (NPC ambush) and the staff
// blocks (SP PM_UpdateViewAngles). Also the staff draw (SP PM_SetSaberMove: BOTH_S1_S7_GALEN / _CAL / _GRIEV /
// _MAUL; MP's AMD draws play BOTH_S1_S7_AMD, so this covers where MP plays the plain BOTH_S1_S7), the two-handed push
// (SP ForceThrow: BOTH_DUAL_PUSH_GALEN; see PM_TwoHandedPushAnim) and the dual
// pistol ready pose (SP PM_TorsoAnimation: BOTH_READY_DUAL_JANGO).
static const char* const bgAnimStyleExact[] =
{
	"BOTH_ATTACK2", "BOTH_ATTACK3", "BOTH_ATTACK4", "BOTH_ATTACK_DUAL", "BOTH_ATTACK_FP",
	"BOTH_SABERPULL", "BOTH_FLAMETHROWER", "BOTH_CEILING_DROP", "BOTH_BLOCK_L_STAFF", "BOTH_BLOCK_R_STAFF",
	"BOTH_S1_S7", "BOTH_DUAL_PUSH", "BOTH_READY_DUAL"
};

// Style anims SP's code never plays (2026-11-02, checked against every anim name in SP's game + cgame code): the base
// anim stays for these
static const char* const bgAnimStyleNever[] =
{
	"BOTH_FORCEGRIP3THROW_VADER", "BOTH_STAND1_TALK3_GRIEV", "BOTH_LEDGE_BIG_GRAB_GALEN"
};

static short bgStyleAnim[ANIMSTYLE_COUNT][MAX_ANIMATIONS];
static short bgStyleBase[MAX_ANIMATIONS]; // a style's own anim -> the base anim it stands for (-1: not a style anim)
static qboolean bgStyleAnimsBuilt = qfalse;

static int BG_AnimNameCompare(const void* a, const void* b)
{
	return Q_stricmp((*(const stringID_table_t* const*)a)->name, (*(const stringID_table_t* const*)b)->name);
}

static void BG_BuildStyleAnims(void)
{
	static const stringID_table_t* sorted[MAX_ANIMATIONS];
	int numAnims = 0;

	for (int s = 0; s < ANIMSTYLE_COUNT; s++)
	{
		for (int a = 0; a < MAX_ANIMATIONS; a++)
		{
			bgStyleAnim[s][a] = -1;
		}
	}
	for (int a = 0; a < MAX_ANIMATIONS; a++)
	{
		bgStyleBase[a] = -1;
	}

	// The humanoid sets' own versions merged into the Master _humanoid on 2026-11-22 (game/anims_variants.h, enum
	// entries after BOTH_FORCEJUMPDASH_LAND, e.g. BOTH_RUN2_ANI) are not swapped in by id here: each style plays them
	// through its own copy of the Master set's table (BG_StyledAnims below, as SP's G_StyledAnimFileIndex).
	for (int t = 0; numAnims < MAX_ANIMATIONS && animTable[t].name; t++)
	{
		if (animTable[t].id > BOTH_FORCEJUMPDASH_LAND)
		{
			continue;
		}
		sorted[numAnims] = &animTable[t];
		numAnims++;
	}
	qsort((void*)sorted, numAnims, sizeof sorted[0], BG_AnimNameCompare); // (void*): the array holds pointers to const entries

	for (int i = 0; animTable[i].name; i++)
	{
		const char* base = animTable[i].name;
		const int baseId = animTable[i].id;
		qboolean family = qfalse;

		if (baseId < 0 || baseId >= MAX_ANIMATIONS || baseId > BOTH_FORCEJUMPDASH_LAND) // last: a merged set version (see above)
		{
			continue;
		}
		for (int f = 0; f < (int)ARRAY_LEN(bgAnimStyleFamilies); f++)
		{
			if (!Q_stricmpn(base, bgAnimStyleFamilies[f], (int)strlen(bgAnimStyleFamilies[f])))
			{
				family = qtrue;
				break;
			}
		}
		for (int f = 0; !family && f < (int)ARRAY_LEN(bgAnimStyleExact); f++)
		{
			if (!Q_stricmp(base, bgAnimStyleExact[f]))
			{
				family = qtrue;
			}
		}
		if (!family)
		{
			continue;
		}

		for (int s = 0; s < ANIMSTYLE_COUNT; s++)
		{
			char name[128] = { 0 };
			stringID_table_t key = { 0 };
			const stringID_table_t* keyPtr = &key;

			if (!bgAnimStyleSuffix[s])
			{
				continue;
			}
			// (Ahsoka: Starkiller's, her copy of the set has her frames under them; four arms: Grievous')
			Com_sprintf(name, sizeof name, "%s_%s", base, bgAnimStyleSuffix[BG_StyleMovesAs(s)]);
			key.name = name;
			key.id = -1;
			const stringID_table_t* const* found = bsearch(&keyPtr, sorted, numAnims, sizeof sorted[0], BG_AnimNameCompare);
			for (int n = 0; found && n < (int)ARRAY_LEN(bgAnimStyleNever); n++)
			{
				if (!Q_stricmp(name, bgAnimStyleNever[n]))
				{
					found = NULL;
				}
			}
			if (found)
			{
				bgStyleAnim[s][baseId] = (short)(*found)->id;
				if ((*found)->id >= 0 && (*found)->id < MAX_ANIMATIONS)
				{
					bgStyleBase[(*found)->id] = (short)baseId;
				}
			}
		}
	}
	bgStyleAnimsBuilt = qtrue;
}

// The base anim a style's own anim stands for (BOTH_RUN1_VADER -> BOTH_RUN1, BOTH_A5_T__B__YODA -> BOTH_A5_T__B_...),
// the anim itself otherwise. MP's anim checks (PM_JumpingAnim, the ledge moves, idle / lightning / weapon checks...)
// know the base anims; SP lists the style versions next to them, here they go through this.
int BG_UnstyleAnim(const int anim)
{
	const int force = MD_ForceBaseAnim(anim); // (2026-12-27) a figure's own Force clip
	return force != anim ? force : PM_StyleSaberAnimToBase(anim, SS_DESANN);
}

static int BG_StyleFamilyBase(const int anim)
{
	if (anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return anim;
	}
	if (!bgStyleAnimsBuilt)
	{
		BG_BuildStyleAnims();
	}
	return bgStyleBase[anim] >= 0 ? bgStyleBase[anim] : anim;
}

// Anims picked by ported SP style code during this pmove (see PM_KeepStyleAnim): played as they are.
// A few slots, as the legs and the torso can both get a pick before they are set. -1 clears them.
#define BG_KEEP_STYLE_ANIMS 4
static int bgKeepStyleAnims[BG_KEEP_STYLE_ANIMS] = { -1, -1, -1, -1 };
static int bgKeepStyleAnimNext = 0;

void BG_KeepStyleAnim(const int anim)
{
	if (anim < 0)
	{
		for (int i = 0; i < BG_KEEP_STYLE_ANIMS; i++)
		{
			bgKeepStyleAnims[i] = -1;
		}
		bgKeepStyleAnimNext = 0;
		return;
	}
	for (int i = 0; i < BG_KEEP_STYLE_ANIMS; i++)
	{
		if (bgKeepStyleAnims[i] == anim)
		{
			return;
		}
	}
	bgKeepStyleAnims[bgKeepStyleAnimNext] = anim;
	bgKeepStyleAnimNext = (bgKeepStyleAnimNext + 1) % BG_KEEP_STYLE_ANIMS;
}

static qboolean BG_StyleAnimKept(const int anim)
{
	for (int i = 0; i < BG_KEEP_STYLE_ANIMS; i++)
	{
		if (bgKeepStyleAnims[i] == anim)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// ---------------------------------------------------------------------------------------------------------------------
// Each style's copy of the Master animation set (2026-11-22, as SP's NPC_stats.cpp G_StyledAnimFileIndex): the Master
// _humanoid holds every humanoid set's own version of an anim as NAME_SET (BOTH_RUN2_ANI...). In a style's copy, every
// base anim its set has a version of takes that version's frames and timing, so every model plays what its own set
// gave it, with the base anim ids (every check, timer and event works as before). Who plays which copy: pmove and the
// server code through G_EntAnims (ps.animStyle), cgame through CG_EntAnims (entityState.animStyle).
// ---------------------------------------------------------------------------------------------------------------------
static animation_t* bgStyledAnims[ANIMSTYLE_COUNT];
static short bgStyleVariantBase[MAX_ANIMATIONS];        // NAME_SET id -> NAME id (-1: none)
static signed char bgStyleVariantStyle[MAX_ANIMATIONS]; // NAME_SET id -> its style
static short bgStyleVariantParent[MAX_ANIMATIONS];      // NAME_AHSOKA id -> NAME_GALEN id (-1: none), see BG_StyledAnims
static qboolean bgStyleVariantsBuilt = qfalse;
// General Grievous' own set (2026-12-26, MD_IsFourArmSet), its table as it was read and its copies: two arms, four arms
static animation_t* bgFourArmSet = NULL;
static animation_t* bgFourArmAnims[2];

// the copies live in the BG pool, which every game / cgame init empties (BG_InitAnimsets)
void BG_ResetStyledAnims(void)
{
	memset(bgStyledAnims, 0, sizeof bgStyledAnims);
	bgFourArmSet = NULL;
	memset(bgFourArmAnims, 0, sizeof bgFourArmAnims);
}

static void BG_BuildStyleVariants(void)
{
	if (bgStyleVariantsBuilt)
	{
		return;
	}
	for (int a = 0; a < MAX_ANIMATIONS; a++)
	{
		bgStyleVariantBase[a] = -1;
		bgStyleVariantStyle[a] = ANIMSTYLE_DEFAULT;
		bgStyleVariantParent[a] = -1;
	}
	for (int i = 0; animTable[i].name; i++)
	{
		const int id = animTable[i].id;
		const char* name = animTable[i].name;
		const int len = (int)strlen(name);

		if (id <= BOTH_FORCEJUMPDASH_LAND || id >= MAX_ANIMATIONS || MD_ForceClipAnim(id))
		{// (a figure's clips for its stances are picked by BG_ForceClip: BOTH_FORCEPUSH in a script stays the standard one)
			continue;
		}
		for (int s = ANIMSTYLE_DEFAULT + 1; s < ANIMSTYLE_COUNT; s++)
		{
			const int sufLen = (int)strlen(bgAnimStyleSuffix[s]);
			char baseName[MAX_QPATH] = { 0 };

			if (len <= sufLen + 1 || name[len - sufLen - 1] != '_' || Q_stricmp(name + len - sufLen, bgAnimStyleSuffix[s]))
			{
				continue;
			}
			Q_strncpyz(baseName, name, len - sufLen < MAX_QPATH ? len - sufLen : MAX_QPATH);
			{
				const int base = AnimTable_GetID(baseName);
				if (base >= 0 && base < MAX_ANIMATIONS)
				{
					bgStyleVariantBase[id] = (short)base;
					bgStyleVariantStyle[id] = (signed char)s;
					if (BG_StyleMovesAs(s) != s)
					{
						bgStyleVariantParent[id] = (short)AnimTable_GetID(va("%s_%s", baseName, bgAnimStyleSuffix[BG_StyleMovesAs(s)]));
					}
					break;
				}
			}
		}
	}
	bgStyleVariantsBuilt = qtrue;
}

#ifdef _CGAME
// qtrue when this NAME_SET anim plays the frames of its base anim
static qboolean BG_StyleOnBaseFrames(const animation_t * animations, const int anim)
{
	BG_BuildStyleVariants();
	const int base = anim >= 0 && anim < MAX_ANIMATIONS ? bgStyleVariantBase[anim] : -1;
	return base >= 0 && animations[base].numFrames > 0 && animations[base].firstFrame == animations[anim].firstFrame
		? qtrue : qfalse;
}
#endif

qboolean BG_IsHumanoidAnims(const animation_t * animations)
{
	if (!animations)
	{
		return qfalse;
	}
	if (animations == bgHumanoidAnimations)
	{
		return qtrue;
	}
	for (int s = 0; s < ANIMSTYLE_COUNT; s++)
	{
		if (bgStyledAnims[s] && animations == bgStyledAnims[s])
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the realistic blocking saber slowdown a base anim got when it was read (bg_parse_animation_file), for one that takes a
// style's frames
static qboolean BG_StyleSlowsSaber(void)
{
	char realisticBlockingBuf[16] = { 0 };
	trap->Cvar_VariableStringBuffer("bg_realisticBlocking", realisticBlockingBuf, sizeof realisticBlockingBuf);
	return g_SaberAttackSpeedMD.integer && atoi(realisticBlockingBuf) ? qtrue : qfalse;
}

static void BG_StyleSlowSaberAnim(animation_t * animations, const int base)
{
	animations[base].frameLerp = (short)(animations[base].frameLerp * BG_SaberAnimSlowdown(base));
}

static animation_t* BG_FourArmSet(void)
{
	return bgFourArmSet;
}

static void BG_SetFourArmSet(animation_t * anims)
{
	bgFourArmSet = anims;
	memset(bgFourArmAnims, 0, sizeof bgFourArmAnims);
}

static animation_t* BG_FourArmAnims(int animStyle);

// General Grievous' own set (2026-12-26)? Its table or one of its two copies
qboolean BG_AnimsFourArms(const animation_t * animations)
{
	return animations && bgFourArmSet
		&& (animations == bgFourArmSet || animations == bgFourArmAnims[0] || animations == bgFourArmAnims[1]) ? qtrue : qfalse;
}

// the sets whose skeleton has the humanoid legs the foot IK moves (hip, knee, ankle and the foot tags): the Master set
// with its copies, and his (2026-12-26: his feet did not follow stairs and slopes in MP, in SP they did)
qboolean BG_HasHumanoidLegs(const animation_t * animations)
{
	return BG_IsHumanoidAnims(animations) || BG_AnimsFourArms(animations) ? qtrue : qfalse;
}

// his table for four arms has other frames for this anim than the one for two
qboolean BG_FourArmAnimDiffers(const int anim)
{
	if (!bgFourArmSet || anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return qfalse;
	}
	const animation_t* two = &BG_FourArmAnims(ANIMSTYLE_GRIEVOUS)[anim];
	const animation_t* four = &BG_FourArmAnims(ANIMSTYLE_GRIEVOUS4)[anim];
	return two->firstFrame != four->firstFrame || two->numFrames != four->numFrames ? qtrue : qfalse;
}

qboolean BG_AnimSetFourArms(const int animIndex)
{
	return animIndex > 0 && animIndex < MAX_ANIM_FILES && BG_AnimsFourArms(bgAllAnims[animIndex].anims);
}

// His two copies of it, as the styles' copies of the Master set: with two arms the base anims take his NAME_GRIEV
// frames, with four his NAME_GRIEV4 ones over them. So a name without a four-armed version plays the two-armed one, and
// one without either the base one. The NAME_GRIEV ids the code plays for him have the four-armed frames there too.
static animation_t* BG_FourArmAnims(const int animStyle)
{
	const int four = animStyle == ANIMSTYLE_GRIEVOUS4 ? 1 : 0;

	if (!bgFourArmAnims[four])
	{
		animation_t* copy = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);
		if (!copy)
		{
			return bgFourArmSet;
		}
		const qboolean slowSaber = BG_StyleSlowsSaber();

		BG_BuildStyleVariants();
		memcpy(copy, bgFourArmSet, sizeof(animation_t) * MAX_TOTALANIMATIONS);
		for (int pass = 0; pass <= four; pass++)
		{
			for (int v = BOTH_FORCEJUMPDASH_LAND + 1; v < MAX_ANIMATIONS; v++)
			{
				const int base = bgStyleVariantBase[v];
				if (bgStyleVariantStyle[v] != (pass ? ANIMSTYLE_GRIEVOUS4 : ANIMSTYLE_GRIEVOUS) || base < 0 || bgFourArmSet[v].numFrames <= 0)
				{
					continue;
				}
				if (bgStyleVariantParent[v] >= 0)
				{
					copy[bgStyleVariantParent[v]] = bgFourArmSet[v];
				}
				copy[base] = bgFourArmSet[v];
				if (slowSaber)
				{
					BG_StyleSlowSaberAnim(copy, base);
				}
			}
		}
		for (int i = 0; i < MD_FOUR_ARM_MOVES; i++)
		{// (his sabers off: he stands, walks and runs with four arms all the same)
			const int to = mdFourArmMoves[i][0];
			qboolean own = four || mdFourArmMoves[i][2] == 1 ? qfalse : qtrue;

			for (int v = BOTH_FORCEJUMPDASH_LAND + 1; v < MAX_ANIMATIONS && !own; v++)
			{
				own = bgStyleVariantStyle[v] == (four ? ANIMSTYLE_GRIEVOUS4 : ANIMSTYLE_GRIEVOUS) && bgStyleVariantBase[v] == to && bgFourArmSet[v].numFrames > 0 ? qtrue : qfalse;
			}
			for (int v = 0; v < MAX_ANIMATIONS && !own; v++)
			{
				if (MD_FourArmMoveIs(v, i))
				{
					MD_FourArmMove(copy, v, i);
				}
			}
		}
		bgFourArmAnims[four] = copy;
	}
	return bgFourArmAnims[four];
}

// The table a character with this style plays: its style's copy of the Master set when it is on the Master set (or on
// another style's copy of it), Grievous' copies of his own set, else the table it has
animation_t* BG_StyledAnims(animation_t * animations, int animStyle)
{
	if (BG_AnimsFourArms(animations))
	{
		return BG_FourArmAnims(animStyle);
	}
	if (animStyle == ANIMSTYLE_GRIEVOUS4)
	{
		animStyle = ANIMSTYLE_GRIEVOUS; // four arms: on his own skeleton only
	}
	if (!animations || !BG_IsHumanoidAnims(animations))
	{
		return animations;
	}
	if (animStyle <= ANIMSTYLE_DEFAULT || animStyle >= ANIMSTYLE_COUNT || !BG_MasterAnimStyleActive())
	{
		return bgHumanoidAnimations;
	}
	if (!bgStyledAnims[animStyle])
	{
		animation_t* copy = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);
		if (!copy)
		{
			return bgHumanoidAnimations;
		}
		const qboolean slowSaber = BG_StyleSlowsSaber();

		BG_BuildStyleVariants();
		memcpy(copy, bgHumanoidAnimations, sizeof(animation_t) * MAX_TOTALANIMATIONS);
		for (int v = BOTH_FORCEJUMPDASH_LAND + 1; v < MAX_ANIMATIONS; v++)
		{
			const int base = bgStyleVariantBase[v];
			if (bgStyleVariantStyle[v] != animStyle || base < 0 || copy[v].numFrames <= 0)
			{
				continue;
			}
			// (2026-12-26, as SP G_StyledAnimFileIndex) Ahsoka moves as Starkiller does (isGalenMarek): the code plays his
			// NAME_GALEN anims for her, in her copy they have her frames. The ones made by hand (before
			// BOTH_FORCEJUMPDASH_LAND) are played by their own id only, the base anim keeps Master's frames for her as it
			// does for him - unless her clip is another one than his.
			const int parent = bgStyleVariantParent[v];
			if (parent >= 0)
			{
				copy[parent] = copy[v];
				if (parent <= BOTH_FORCEJUMPDASH_LAND && bgHumanoidAnimations[parent].firstFrame == copy[v].firstFrame
					&& bgHumanoidAnimations[parent].numFrames == copy[v].numFrames)
				{
					continue;
				}
			}
			copy[base] = copy[v];
			if (slowSaber)
			{
				BG_StyleSlowSaberAnim(copy, base);
			}
		}
		bgStyledAnims[animStyle] = copy;
		char devBuf[8] = { 0 };
		trap->Cvar_VariableStringBuffer("developer", devBuf, sizeof devBuf);
		if (atoi(devBuf))
		{
			int swapped = 0;
			for (int v = BOTH_FORCEJUMPDASH_LAND + 1; v < MAX_ANIMATIONS; v++)
			{
				swapped += bgStyleVariantStyle[v] == animStyle && bgStyleVariantBase[v] >= 0 && copy[v].numFrames > 0;
			}
			Com_Printf("Animation style table %s: %d anims take the style's version\n", bgAnimStyleSuffix[animStyle], swapped);
		}
	}
	return bgStyledAnims[animStyle];
}

// SP G_AnimSetHasOwnVersion: does this table play its own version of anim - a style's copy of the Master set
// (BG_StyledAnims) whose set's NAME_SET took the base anim's place, so other frames than the Master set's? The Master
// set itself, another skeleton's table and a set without the anim: no.
// Grievous' copies of his own set: other frames than his set's base anim has.
qboolean BG_StyledAnimIsOwn(const animation_t * animations, const int anim)
{
	if (anim >= 0 && anim < MAX_ANIMATIONS && BG_AnimsFourArms(animations))
	{
		return animations[anim].numFrames > 0 && animations[anim].firstFrame != bgFourArmSet[anim].firstFrame ? qtrue : qfalse;
	}
	if (!animations || anim < 0 || anim >= MAX_ANIMATIONS || animations == bgHumanoidAnimations || !BG_IsHumanoidAnims(animations))
	{
		return qfalse;
	}
	return animations[anim].numFrames > 0 && animations[anim].firstFrame != bgHumanoidAnimations[anim].firstFrame ? qtrue : qfalse;
}

// The anim this style plays for anim (anim itself when the style has no version of it, or the set lacks the frames)
int BG_StyleAnim(const int animStyle, const animation_t * animations, const int anim)
{
	if (animStyle <= ANIMSTYLE_DEFAULT || animStyle >= ANIMSTYLE_COUNT || anim < 0 || anim >= MAX_ANIMATIONS || BG_StyleAnimKept(anim))
	{
		return anim;
	}
	if (!bgStyleAnimsBuilt)
	{
		BG_BuildStyleAnims();
	}

	const int styled = bgStyleAnim[animStyle][anim];
	if (styled < 0 || !animations || animations[styled].numFrames <= 0)
	{
		return anim;
	}
	return styled;
}

// SP PM_Animationstyletable / CMD_Animationstyletable: the style flags of an ANIMSTYLE_* value (the server sets
// ANIMSTYLE_DEFAULT for everybody when g_ActivateAnimationStyle is 0, so SP's "g_ActivateAnimationStyle == 1" checks
// are covered by these flags)
animFlags_t BG_AnimStyleFlags(const int animStyle)
{
	animFlags_t flags = { 0 };

	memset(&flags, 0, sizeof flags);

	switch (animStyle)
	{
	case ANIMSTYLE_ANAKIN: flags.isAnakin = qtrue; break;
	case ANIMSTYLE_BATTLEDROID: flags.isBattleDroid = qtrue; break;
	case ANIMSTYLE_BENKENOBI: flags.isBenKenobi = qtrue; break;
	case ANIMSTYLE_CAL_KESTIS: flags.isCalKestis = qtrue; break;
	case ANIMSTYLE_CLONETROOPER: flags.isCloneTrooper = qtrue; break;
	case ANIMSTYLE_DARKFORCES2: flags.isDarkForces2 = qtrue; break;
	case ANIMSTYLE_COUNT_DOOKU: flags.isCountDooku = qtrue; break;
	case ANIMSTYLE_AHSOKA: // she moves as he does, with her own clips (BG_StyledAnims)
	case ANIMSTYLE_GALEN_MAREK: flags.isGalenMarek = qtrue; break;
	case ANIMSTYLE_QUI_GON_JINN: flags.isQuiGonJinn = qtrue; break;
	case ANIMSTYLE_GRIEVOUS4: // as with two arms, with his four-armed clips (BG_FourArmAnims)
	case ANIMSTYLE_GRIEVOUS: flags.isGrievous = qtrue; break;
	case ANIMSTYLE_JANGO: flags.isJango = qtrue; break;
	case ANIMSTYLE_KOTOR: flags.isKotor = qtrue; break;
	case ANIMSTYLE_LUKE_SKYWALKER: flags.isLukeSkywalker = qtrue; break;
	case ANIMSTYLE_MACE_WINDU: flags.isMaceWindu = qtrue; break;
	case ANIMSTYLE_MAUL: flags.isMaul = qtrue; break;
	case ANIMSTYLE_MOVIEDUELS: flags.isMovieDuels = qtrue; break;
	case ANIMSTYLE_OBIWAN: flags.isObiWan = qtrue; break;
	case ANIMSTYLE_OBIWAN_EP3: flags.isObiWanEP3 = qtrue; break;
	case ANIMSTYLE_PALPATINE: flags.isPalpatine = qtrue; break;
	case ANIMSTYLE_REBELS: flags.isRebels = qtrue; break;
	case ANIMSTYLE_KYLO_REN: flags.isKyloRen = qtrue; break;
	case ANIMSTYLE_REY: flags.isRey = qtrue; break;
	case ANIMSTYLE_VADER: flags.isVader = qtrue; break;
	case ANIMSTYLE_YODA: flags.isYoda = qtrue; break;
	default: flags.isDefault = qtrue; break;
	}
	return flags;
}

void BG_SetAnim(playerState_t * ps, const animation_t * animations, int setAnimParts, int anim, const int setAnimFlags)
{
	if (BG_BadAnim(ps, "set", anim))
	{
		return;
	}
	if (!animations)
	{
		animations = bgAllAnims[0].anims;
	}

	// the Master set's saber-out leaps (BOTH_JUMP2 / BOTH_FORCEJUMP2, arms spread) are the Master's own: none of the
	// dedicated humanoid sets had them, so a character of such a set found no frames here and kept its own jump. On the
	// Master set the frames are there for everybody - a character with a set's style plays that style's jump instead.
	// (2026-12-16) Every character, as SP: SP never plays the arms-out leap, its jumps are BOTH_JUMP1 / BOTH_FORCEJUMP1
	if (anim == BOTH_JUMP2)
	{
		anim = BOTH_JUMP1;
	}
	else if (anim == BOTH_FORCEJUMP2)
	{
		anim = BOTH_FORCEJUMP1;
	}

	// the character's animation style (SP): its own version of this anim, if it has one. Not for a torso that takes the
	// anim the legs play: the legs' anim has had its style choice, and the code that picked it may have kept the base
	// anim (PM_KeepStyleAnim). The saber code's torso-follows-legs (PM_SetSaberMove LS_READY) gave a walking bot's torso
	// the style's version (BOTH_WALK1 -> BOTH_WALK1_YODA), PM_Footsteps the kept BOTH_WALK1 again in the same move: every
	// move switched the torso away and back, which restarts it - the upper body stood frozen in the walk's first frame
	// while the legs walked (DH 2026-12-07, Yoda bot)
	if (!((setAnimParts & SETANIM_TORSO) && !(setAnimParts & SETANIM_LEGS) && anim == ps->legsAnim))
	{
		anim = BG_StyleAnim(ps->animStyle, animations, anim);
	}

	// MovieDuels: a model on its own skeleton plays what its set has for an anim it lacks (SP's choice for MP's class
	// anims, the set's own death/knockdown/jump... variants) instead of freezing in its last pose
	if (!BG_IsHumanoidAnims(animations) && anim >= 0 && anim < MAX_ANIMATIONS && animations[anim].numFrames <= 0)
	{
		const int legsAnim = BG_ResolveOwnSkelAnim(animations, anim, qtrue);
		const int torsoAnim = BG_ResolveOwnSkelAnim(animations, anim, qfalse);

		if ((setAnimParts & SETANIM_BOTH) == SETANIM_BOTH && legsAnim != torsoAnim)
		{// different anims on the torso and the legs (e.g. SBD_WEAPON_STANDING: weapon ready / stand)
			BG_SetAnim(ps, animations, SETANIM_TORSO, torsoAnim, setAnimFlags);
			BG_SetAnim(ps, animations, SETANIM_LEGS, legsAnim, setAnimFlags);
			return;
		}
		anim = setAnimParts & SETANIM_TORSO ? torsoAnim : legsAnim;
	}

	if (animations[anim].firstFrame == 0 && animations[anim].numFrames == 0)
	{
		if (anim == BOTH_RUNBACK1 ||
			anim == BOTH_WALKBACK1 ||
			anim == BOTH_RUN1)
		{
			//hack for droids
			anim = BOTH_WALK2;
		}

		if (animations[anim].firstFrame == 0 && animations[anim].numFrames == 0)
		{
			//still? Just return then I guess.
			return;
		}
	}

	if (ps->stats[STAT_HEALTH] > 0)
	{
		//don't lock anims if the guy is dead
		if (ps->torsoTimer
			&& PM_LockedAnim(ps->torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_TORSO;
		}

		if (ps->legsTimer
			&& PM_LockedAnim(ps->legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			setAnimParts &= ~SETANIM_LEGS;
		}
	}

	if (setAnimFlags & SETANIM_FLAG_OVERRIDE)
	{
		if (setAnimParts & SETANIM_TORSO)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || ps->torsoAnim != anim)
			{
				BG_SetTorsoAnimTimer(ps, 0);
			}
		}
		if (setAnimParts & SETANIM_LEGS)
		{
			if (setAnimFlags & SETANIM_FLAG_RESTART || ps->legsAnim != anim)
			{
				BG_SetLegsAnimTimer(ps, 0);
			}
		}
	}

	BG_SetAnimFinal(ps, animations, setAnimParts, anim, setAnimFlags);
}

extern qboolean pm_gunStanceTorsoLock; // bg_pmove.c: the gun stance holds both halves (bg_gunStance)
void PM_SetAnim(const int set_anim_parts, const int anim, const int setAnimFlags)
{
	if (pm_gunStanceTorsoLock)
	{
		return;
	}
	if ((set_anim_parts & SETANIM_TORSO) && !(set_anim_parts & SETANIM_LEGS) && PM_ForcedMarchTorso())
	{// forced to march: his torso keeps its surrender pose (above)
		return;
	}
	if ((set_anim_parts & SETANIM_TORSO) && !(set_anim_parts & SETANIM_LEGS) && PM_DekaRolling())
	{// rolling droideka: the torso stays on the legs anim
		PM_DekaSyncTorso();
		return;
	}

	BG_SetAnim(pm->ps, pm->animations, set_anim_parts, anim, setAnimFlags);

	if (set_anim_parts & SETANIM_LEGS)
	{
		PM_DekaSyncTorso();
	}
}

// PM_SetAnim with SP's time to blend in (msec, one of bg_clipBlend)
void PM_SetAnimBlend(const int setAnimParts, const int anim, const int setAnimFlags, const int blendTime)
{
	bg_nextBlend = 7;
	while (bg_nextBlend > 0 && bg_clipBlend[bg_nextBlend] != blendTime)
	{
		bg_nextBlend--;
	}
	PM_SetAnim(setAnimParts, anim, setAnimFlags);
	bg_nextBlend = 0;
}

float BG_GetSelfTorsoAnimPoint(const playerState_t * ps, const int animSetIndex)
{
	if (ps == NULL)
	{
		return 0.0f;
	}

	// Validate animSetIndex
	const int bgAnimsCount = (int)(sizeof(bgAllAnims) / sizeof(bgAllAnims[0]));
	if (animSetIndex < 0 || animSetIndex >= bgAnimsCount)
	{
		return 0.0f;
	}

	if (bgAllAnims[animSetIndex].anims == NULL)
	{
		return 0.0f;
	}

	// Validate torsoAnim
	const int torsoAnim = ps->torsoAnim;
	if (torsoAnim < 0)
	{
		return 0.0f;
	}

	const animation_t* anim = &bgAllAnims[animSetIndex].anims[torsoAnim];

	if (anim->numFrames <= 0)
	{
		return 0.0f;
	}

	// Compute animation length
	float animSpeedFactor = 1.0f;
	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->torsoAnim, &animSpeedFactor, ps->userInt3, ps->PlayerEffectFlags);
	animSpeedFactor *= BG_ForceAnimMod(ps->fd.forcePowersActive, ps->torsoAnim);

	float attackAnimLength = 0.0f;

	if (animSpeedFactor > 0.0f)
	{
		if (anim->numFrames < 2)
		{
			attackAnimLength = fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}
		else
		{
			attackAnimLength = ((double)anim->numFrames - 1) * fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}

		if (attackAnimLength > 1.0f)
		{
			attackAnimLength -= 1.0f;
		}
	}

	if (attackAnimLength <= 0.0f)
	{
		return 0.0f;
	}

	const float timeRemaining = (float)ps->torsoTimer;
	const float timeElapsed = attackAnimLength - timeRemaining;

	float percent = timeElapsed / attackAnimLength;

	// Clamp
	if (percent < 0.0f)
	{
		percent = 0.0f;
	}
	else if (percent > 1.0f)
	{
		percent = 1.0f;
	}

	return percent;
}

float BG_GetLegsAnimPoint(const playerState_t * ps, const int animSetIndex)
{
	// Safety: validate playerState
	if (ps == NULL)
	{
		return 0.0f;
	}

	// Validate animSetIndex
	const int bgAnimsCount = (int)(sizeof(bgAllAnims) / sizeof(bgAllAnims[0]));
	if (animSetIndex < 0 || animSetIndex >= bgAnimsCount)
	{
		return 0.0f;
	}

	// Validate anim table pointer
	if (bgAllAnims[animSetIndex].anims == NULL)
	{
		return 0.0f;
	}

	// Validate legsAnim
	const int legsAnim = ps->legsAnim;
	if (legsAnim < 0)
	{
		return 0.0f;
	}

	const animation_t* anim = &bgAllAnims[animSetIndex].anims[legsAnim];

	// Validate animation frame count
	if (anim->numFrames <= 0)
	{
		return 0.0f;
	}

	// Compute animation speed factor
	float animSpeedFactor = 1.0f;
	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->legsAnim, &animSpeedFactor, ps->userInt3, ps->PlayerEffectFlags);
	animSpeedFactor *= BG_ForceAnimMod(ps->fd.forcePowersActive, ps->legsAnim);

	float attackAnimLength = 0.0f;

	if (animSpeedFactor > 0.0f)
	{
		if (anim->numFrames < 2)
		{
			attackAnimLength = fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}
		else
		{
			attackAnimLength = ((double)anim->numFrames - 1) * fabs(anim->frameLerp) * (1.0f / animSpeedFactor);
		}

		if (attackAnimLength > 1.0f)
		{
			attackAnimLength -= 1.0f;
		}
	}

	if (attackAnimLength <= 0.0f)
	{
		return 0.0f;
	}

	const float timeRemaining = (float)ps->legsTimer;
	const float timeElapsed = attackAnimLength - timeRemaining;

	float percent = timeElapsed / attackAnimLength;

	// Clamp
	if (percent < 0.0f)
	{
		percent = 0.0f;
	}
	else if (percent > 1.0f)
	{
		percent = 1.0f;
	}

	return percent;
}

qboolean BG_HopAnim(const int anim)
{
	//check to see if anim is a hop animation.
	switch (anim)
	{
	case BOTH_HOP_R:
	case BOTH_HOP_L:
	case BOTH_HOP_F:
	case BOTH_HOP_B:
#ifdef _CGAME
		return qtrue;
	default:;
	}
	return qfalse;
}
#else
		return qtrue;
	default:;
}
	return qfalse;
}
#endif

#ifndef _CGAME
qboolean WP_SaberAttacking(const gentity_t * self)
{
	if (PM_SaberInParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBrokenParry(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInDeflect(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInBounce(self->client->ps.saberMove))
	{
		return qfalse;
	}
	if (PM_SaberInKnockaway(self->client->ps.saberMove))
	{
		return qfalse;
	}

	if (PM_SaberInAttack(self->client->ps.saberMove))
	{
		if (self->client->ps.weaponstate == WEAPON_FIRING && self->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE)
			// edit was BLOCKED_NONE
		{
			//if we're firing and not blocking, then we're attacking.
			return qtrue;
		}
	}

	if (PM_SaberInSpecial(self->client->ps.saberMove))
	{
		return qtrue;
	}

	return qfalse;
}
#endif
#endif