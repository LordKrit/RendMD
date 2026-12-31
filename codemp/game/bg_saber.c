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

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "bg_local.h"
#include "w_saber.h"

#ifndef _CGAME
#include "g_local.h"
#endif

#include "anims.h"
#include "bg_vehicles.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_math.h>
#ifndef _CGAME
extern void PM_NPCFatigue(playerState_t* ps, const int new_move);
#endif
extern int PM_SaberAttackChainAngle(const int move1, const int move2);
extern void PM_SaberFatigue(playerState_t* ps, const int new_move);
extern int PM_SaberLockLoseAnim(playerState_t* genemy, const saberLockResult_t result, const qboolean super_break);
extern int PM_SaberLockResultAnim(playerState_t* duelist, const qboolean super_break, const qboolean won);
extern int PM_SaberLockWinAnim(const saberLockResult_t result, const qboolean super_break);
saberInfo_t* BG_MySaber(int clientNum, int saberNum);

// The pmove code's random number (SP uses Q_irand, SP has no prediction): the client's prediction and the server draw
// the same numbers for the same command. Seed = the command's time, the client and how many numbers this pmove drew
// already (PmoveSingle resets pm_irandCount). It used to be Q_random(&pm->cmd.serverTime), which moved the command's
// time on every call, and never returned val2 (PM_irand_timesync(0, 1) was always 0).
int pm_irandCount;

void WP_ForcePowerDrain(playerState_t* ps, const forcePowers_t force_power, const int override_amt)
{
	//take away the power
	int drain = override_amt;

	if (!drain)
	{
		drain = forcePowerNeeded[ps->fd.forcePowerLevel[force_power]][force_power];
	}

	if (!drain)
	{
		return;
	}

	ps->fd.forcePower -= drain;

	if (ps->fd.forcePower < 0)
	{
		ps->fd.forcePower = 0;
	}

	if (ps->fd.forcePower <= ps->fd.forcePowerMax * FATIGUEDTHRESHHOLD)
	{
		//Pop the Fatigued flag
		ps->userInt3 |= 1 << FLAG_FATIGUED;
	}
}

void BG_ForcePowerKill(playerState_t* ps)
{
	if (ps->fd.forcePower < 5)
	{
		ps->fd.forcePower = 5;
	}
	if (ps->fd.forcePower <= ps->fd.forcePowerMax * FATIGUEDTHRESHHOLD)
	{
		ps->userInt3 |= 1 << FLAG_FATIGUED;
	}
	if (pm->ps->fd.forcePowersActive & 1 << FP_SPEED)
	{
		pm->ps->fd.forcePowersActive &= ~(1 << FP_SPEED);
	}
}

qboolean BG_EnoughForcePowerForMove(const int cost, const qboolean play_sound)
{
	if (pm->ps->fd.forcePower < cost)
	{
		if (play_sound)
		{
			PM_AddEvent(EV_NOAMMO);
		}
		return qfalse;
	}

	return qtrue;
}

// Silly, but I'm replacing these macros so they are shorter!
#define AFLAG_IDLE	(SETANIM_FLAG_NORMAL)
#define AFLAG_ACTIVE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)
#define AFLAG_FINISH (SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)

//FIXME: add the alternate anims for each style?
saberMoveData_t saberMoveData[LS_MOVE_MAX] = {
	//							NB:randomized
	// name			anim(do all styles?)startQ	endQ	setanimflag		blend,	blocking	chain_idle		chain_attack	trailLen
	{ "None", BOTH_STAND1, Q_R, Q_R, AFLAG_IDLE, 350, BLK_NO, LS_NONE, LS_NONE, 0 }, // LS_NONE		= 0,

	// General movements with saber
	{ "Ready", BOTH_STAND2, Q_R, Q_R, AFLAG_IDLE, 350, BLK_WIDE, LS_READY, LS_S_R2L, 0 }, // LS_READY,
	{ "Draw", BOTH_STAND1TO2, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW,
	{ "Draw2", BOTH_SABER_IGNITION, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW2,
	{ "Draw3", BOTH_GRIEVOUS_SABERON, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW3,
	{ "Putaway", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY,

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
	{ "Back Stab_b", BOTH_A2_STABBACK1B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACKSTAB_B
	{ "Back Att", BOTH_ATTACK_BACK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACK
	{ "CR Back Att", BOTH_CROUCHATTACKBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACK_CR
	{ "RollStab", BOTH_ROLL_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_ROLL_STAB
	{ "Lunge Att", BOTH_LUNGE2_B__T_, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_LUNGE
	{ "Jump Att", BOTH_FORCELEAP2_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_T__B_
	{ "Palp Att", BOTH_FORCELEAP_PALP, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_PALP_
	{ "Flip Stab", BOTH_JUMPFLIPSTABDOWN, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_FLIP_STAB
	{ "Flip Slash", BOTH_JUMPFLIPSLASHDOWN1, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R_T_, 200 },
	// LS_A_FLIP_SLASH
	{ "DualJump Atk", BOTH_JUMPATTACK6, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_JUMPATTACK_DUAL
	{ "DualJump Atkgrie", BOTH_GRIEVOUS_LUNGE, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_GRIEVOUS_LUNGE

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
	{ "DualSpinAtkgrie", BOTH_SPINATTACKGRIEVOUS, Q_R, Q_R,AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_GRIEV
	{ "StfSpinAtk", BOTH_SPINATTACK7, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SPINATTACK
	{ "LngLeapAtk", BOTH_FORCELONGLEAP_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },	// LS_LEAP_ATTACK
	{ "LngLeapAtk2", BOTH_FORCELONGLEAP_ATTACK2, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },	// LS_LEAP_ATTACK2
	{ "SwoopAtkR", BOTH_VS_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },	// LS_SWOOP_ATTACK_RIGHT
	{ "SwoopAtkL", BOTH_VS_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SWOOP_ATTACK_LEFT
	{ "TauntaunAtkR", BOTH_VT_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_RIGHT
	{ "TauntaunAtkL", BOTH_VT_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_LEFT
	{ "StfKickFwd", BOTH_A7_KICK_F, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F
	{ "StfKickFwd2", BOTH_KICK_F_MD, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F_MD
	{ "StfKickBack", BOTH_A7_KICK_B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B
	{ "StfKickRight", BOTH_A7_KICK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_R
	{ "StfslapRight", BOTH_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_R
	{ "StfKickLeft", BOTH_A7_KICK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_L
	{ "StfslapLeft", BOTH_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_L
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
	{ "StfKickLeftAir", BOTH_A7_KICK_L_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_KICK_L_AIR

	{ "StabDown", BOTH_STABDOWN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_STABDOWN
	{ "StabDownStf", BOTH_STABDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_STAFF
	{ "StabDownDual", BOTH_STABDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },		// LS_STABDOWN_DUAL
	{ "StabDownbhd", BOTH_STABDOWN_BACKHAND, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_BACKHAND

	{ "SmashDown", BOTH_SMASHDOWN_SINGLE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_SMASHDOWN_SINGLE
	{ "smashDownStf", BOTH_SMASHDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },	// LS_SMASHDOWN_STAFF
	{ "SmashDownDual", BOTH_SMASHDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },		// LS_SMASHDOWN_DUAL

	{ "dualspinprot", BOTH_A6_SABERPROTECT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_DUAL_SPIN_PROTECT

	{ "dualspinprotgrie", BOTH_GRIEVOUS_PROTECT, Q_R, Q_R,AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_DUAL_SPIN_PROTECT_GRIE
	{ "StfSoulCal", BOTH_A7_SOULCAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_STAFF_SOULCAL
	{ "specialyoda", BOTH_YODA_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },
	// LS_YODA_SPECIAL
	{ "specialfast", BOTH_A1_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A1_SPECIAL
	{ "specialmed", BOTH_A2_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A2_SPECIAL
	{ "specialstr", BOTH_A3_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A3_SPECIAL
	{ "specialtav", BOTH_A4_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A4_SPECIAL
	{ "specialdes", BOTH_A5_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A5_SPECIAL
	{ "specialgri", BOTH_GRIEVOUS_SPIN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },
	// LS_GRIEVOUS_SPECIAL
	{ "upsidedwnatk", BOTH_FLIP_ATTACK7, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_UPSIDE_DOWN_ATTACK
	{ "pullatkstab", BOTH_PULL_IMPALE_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_PULL_ATTACK_STAB
	{ "pullatkswing", BOTH_PULL_IMPALE_SWING, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_PULL_ATTACK_SWING
	{ "AloraSpinAtk", BOTH_ALORA_SPIN_SLASH, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_ALORA
	{ "Dual FB Atk", BOTH_A6_FB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_FB
	{ "Dual LR Atk", BOTH_A6_LR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_LR
	{ "StfHiltBash", BOTH_A7_HILT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_HILT_BASH
	{ "StfsmackRight", BOTH_A7_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_R
	{ "StfsmackLeft", BOTH_A7_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_L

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
	{ "BParry Bot", BOTH_H1_S1_B_, Q_B, Q_T, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LR
	{ "BParry LL", BOTH_H1_S1_BL, Q_BR, Q_TL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL

	// Knockaways
	{ "Knock Top", BOTH_K1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_T__BR, 150 }, // LS_PARRY_UP,
	{ "Knock UR", BOTH_K1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 }, // LS_PARRY_UR,
	{ "Knock UL", BOTH_K1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 }, // LS_PARRY_UL,
	{ "Knock LR", BOTH_K1_S1_BR, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_T1_BL_TL, 150 }, // LS_PARRY_LR,
	{ "Knock LL", BOTH_K1_S1_BL, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_T1_BR_TR, 150 }, // LS_PARRY_LL

	// Parry
	{ "Parry Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
	{ "Parry Front", BOTH_P1_S1_T1_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_FRONT,
	{ "Parry Walk", BOTH_PARRY_WALK, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_WALK,
	{ "Parry Walk_dual", BOTH_PARRY_WALK, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 },
	// LS_PARRY_WALK_DUAL,
	{ "Parry Walk_staff", BOTH_PARRY_WALK, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 },
	// LS_PARRY_WALK_STAFF,
	{ "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
	{ "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
	{ "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
	{ "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL

	// Reflecting a missile
	{ "Reflect Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 300 }, // LS_REFLECT_UP,
	{ "Reflect Front", BOTH_P1_S1_T1_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 300 },
	// LS_REFLECT_FRONT,
	{ "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
	{ "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
	{ "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
	{ "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL

	{ "Reflect Attack_L", BOTH_BLOCKATTACK_LEFT, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 },
	// LS_REFLECT_ATTACK_LEFT
	{ "Reflect Attack_R", BOTH_BLOCKATTACK_RIGHT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_REFLECT_ATTACK_RIGHT,
	{ "Reflect Attack_F", BOTH_P7_S7_T_, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_REFLECT_ATTACK_FRONT,

	{ "Block Full_R", BOTH_K1_S1_TR_ALT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_BLOCK_FULL_RIGHT,
	{ "Block Full_L", BOTH_K1_S1_TL_ALT, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_BLOCK_FULL_LEFT,

	{ "Block Perfect_R", BOTH_K1_S1_TR_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_PERFECTBLOCK_RIGHT,
	{ "Block Perfect_L", BOTH_K1_S1_TL_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_PERFECTBLOCK_LEFT,

	{ "Knock Full_R", BOTH_K1_S1_TR_OLD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_KNOCK_RIGHT,
	{ "Knock Full_L", BOTH_K1_S1_TL_OLD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 },
	// LS_KNOCK_LEFT,

	{ "StabDownWindu", BOTH_STABDOWN_WINDU, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_STABDOWN_WINDU (MD SP)

	{ "JumpDashAtk", BOTH_FORCEJUMPDASH_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_JUMPDASH_ATTACK (the force jump dash's attack, as LS_LEAP_ATTACK)

	{ "Sweepkick", BOTH_SWEEP_KICK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_SWEEP (2026-12-14, SP's sweep kick: Vader's multi kick)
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

int saber_moveTransitionAngle[Q_NUM_QUADS][Q_NUM_QUADS] =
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

qboolean PM_SaberKataDone(const int curmove, const int newmove)
{
	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);

	if (!saber1)
	{
		return qfalse;
	}

	if (pm->ps->m_iVehicleNum)
	{
		//never continue kata on vehicle
		if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			return qtrue;
		}
	}

	if (pm->ps->fd.forceRageRecoveryTime > pm->cmd.serverTime)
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
	else if (pm->ps->fd.forcePowersActive & 1 << FP_RAGE)
	{
		//infinite chaining when raged
		return qfalse;
	}
	else if (saber1[0].maxChain == -1)
	{
		return qfalse;
	}
	else if (saber1[0].maxChain != 0)
	{
		if (pm->ps->saberAttackChainCount >= saber1[0].maxChain)
		{
			return qtrue;
		}
		else
		{
			return qfalse;
		}
	}

	if ((pm->ps->fd.saberAnimLevel == SS_DESANN || pm->ps->fd.saberAnimLevel == SS_BLASTER) || pm->ps->fd.saberAnimLevel == SS_TAVION) // SS_BLASTER
	{
		//desann and tavion can link up as many attacks as they want
		return qfalse;
	}
	if (pm->ps->fd.saberAnimLevel == SS_STAFF)
	{
		return qfalse;
	}
	else if (pm->ps->fd.saberAnimLevel == SS_DUAL)
	{
		return qfalse;
	}
	else if (pm->ps->fd.saberAnimLevel == FORCE_LEVEL_3)
	{
		if (curmove == LS_NONE || newmove == LS_NONE)
		{
			if (pm->ps->fd.saberAnimLevel >= FORCE_LEVEL_3 && pm->ps->saberAttackChainCount > PM_irand_timesync(MISHAPLEVEL_NONE, MISHAPLEVEL_MIN))
			{
				return qtrue;
			}
		}
		else if (pm->ps->saberAttackChainCount > PM_irand_timesync(MISHAPLEVEL_TWO, MISHAPLEVEL_THREE))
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
			else if (chain_angle == 180)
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

			if (pm->ps->fd.saberAnimLevel == FORCE_LEVEL_1)
			{
				chainTolerance = 5;
			}
			else
			{
				chainTolerance = 3;
			}

			if (pm->ps->saberAttackChainCount >= chainTolerance && PM_irand_timesync(MISHAPLEVEL_MIN, pm->ps->saberAttackChainCount) > chainTolerance)
			{
				return qtrue;
			}
		}
		if ((pm->ps->fd.saberAnimLevel == FORCE_LEVEL_2 || pm->ps->fd.saberAnimLevel == SS_DUAL)
			&& pm->ps->saberAttackChainCount > PM_irand_timesync(MISHAPLEVEL_TWO, MISHAPLEVEL_LIGHT))
		{
			return qtrue;
		}
	}
	return qfalse;
}

#define SABERLOCK_SKILL	(bg_spSaber ? 3 : 2)	// SP adds Q_irand(0, g_spskill) to every push; the default, no client knows g_npcspskill

// SP G_SaberLockStrength (AMD mode), the part every push adds to: the saber's lockBonus, +1 for a two-handed saber,
// +1 and its lockBonus for a lit second saber, the rage level, or -1 while recovering from rage
static int PM_SaberLockBaseStrength(const playerState_t* ps)
{
	const saberInfo_t* saber1 = BG_MySaber(ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(ps->clientNum, 1);
	int strength = saber1 ? saber1->lockBonus : 0;

	if (saber1 && saber1->saberFlags & SFL_TWO_HANDED)
	{
		strength += 1;
	}
	if (saber2 && saber2->model[0] && ps->saberHolstered == 0)
	{
		strength += 1 + saber2->lockBonus;
	}
	if (ps->fd.forcePowersActive & 1 << FP_RAGE)
	{
		strength += ps->fd.forcePowerLevel[FP_RAGE];
	}
	else if (ps->fd.forceRageRecoveryTime > pm->cmd.serverTime)
	{
		strength--;
	}
	return strength;
}

// SP G_SaberLockStrength for one push: the base, the saber offense level and Q_irand(0, g_spskill)
int PM_SaberLockPushStrength(const playerState_t* ps)
{
	return PM_SaberLockBaseStrength(ps) + ps->fd.forcePowerLevel[FP_SABER_OFFENSE] + PM_irand_timesync(0, SABERLOCK_SKILL);
}

#ifdef _CGAME
#include "cgame/cg_local.h"
#else
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern void WP_SaberAIAdaptRecord(const int clientNum, const int move); // w_saberblocking.c (g_saberAIAdapt, 2026-11-09)
#endif
#include "surfaceflags.h"
#include "teams.h"
#include "bg_weapons.h"
#include "g_public.h"
#include <math.h>

#ifndef _CGAME
extern qboolean G_SaberLockBossResistsSuperBreak(int loser_num); // g_combat.c (2026-12-14)
extern qboolean G_SaberLockHandChop(int winner_num, int loser_num, int victory_strength, qboolean single_vs_single);
#endif

void PM_SaberLockBreak(playerState_t* genemy, const saberLockResult_t result, const int frame_strength)
{
	// (2026-12-14) SP passes the winner's G_SaberLockStrength as the victory strength (bg_pmove.cpp PM_SaberLocked). MP
	// passed its frame step (1 up to the saber offense level, bots 1), so "strength > 3" never came true: no super break,
	// no hand chop. A win by pushing now takes SP's strength (PM_SaberLockPushStrength, the same on server and client); a
	// win without a push (the blaster lock shot passes 0) keeps 0.
	const int strength = result == LOCK_VICTORY && frame_strength > 0 ? PM_SaberLockPushStrength(pm->ps) : frame_strength;
	// SP PM_SaberLockBreak (g_allowSuperSaberLockBreaks 1): a win with strength above 3 may be a super break. Was
	// "strength + pm->cmd.buttons & BUTTON_ATTACK", which is (strength + buttons) & BUTTON_ATTACK
	qboolean super_break = g_allowSuperSaberLockBreaks.integer && result == LOCK_VICTORY && strength > 3
		&& PM_irand_timesync(0, 10) < strength ? qtrue : qfalse;
#ifndef _CGAME
	if (super_break && G_SaberLockBossResistsSuperBreak(genemy->clientNum))
	{	// (2026-12-14) SP: against a boss, sub-boss, shadowtrooper or jedi master NPC 4 super breaks in 5 are normal
		// breaks (server only - a client does not know NPC flags; its predicted win anim is corrected by the server)
		super_break = qfalse;
	}
#endif

	pm->ps->userInt3 &= ~(1 << FLAG_SABERLOCK_ATTACKER);
	genemy->userInt3 &= ~(1 << FLAG_SABERLOCK_ATTACKER);

	int win_anim = PM_SaberLockWinAnim(result, super_break);
#ifndef _CGAME
	const qboolean single_vs_single = win_anim != -1 ? qtrue : qfalse; // (2026-12-14) SP: the hand chop is single vs. single only
#endif
	int loseAnim = PM_SaberLockLoseAnim(genemy, result, super_break);

	if (win_anim != -1)
	{//a single vs. single break
		loseAnim = PM_SaberLockLoseAnim(genemy, result, super_break);
	}
	else
	{//must be a saberlock that's not between single and single..
		win_anim = PM_SaberLockResultAnim(pm->ps, super_break, qtrue);
		pm->ps->weaponstate = WEAPON_FIRING;

		loseAnim = PM_SaberLockResultAnim(genemy, super_break, qfalse);
		genemy->weaponstate = WEAPON_READY;
	}

	if (result == LOCK_VICTORY)
	{//someone lost the lock, so punish them by knocking them down
		if (!super_break)
		{//if we're not in a superbreak, force the loser to mishap.
#ifdef _CGAME
			{
#else
			// (2026-12-14) SP PM_SaberLockBreak: a strong normal win may cut off the loser's sword hand instead of
			// disarming him (G_SaberLockHandChop); the winner then swings through with SP's chop anim
			if (G_SaberLockHandChop(pm->ps->clientNum, genemy->clientNum, strength, single_vs_single))
			{
				int chop_anim = win_anim;
				int chop_move = pm->ps->saberMove;

				if (win_anim == BOTH_A3_T__B_)
				{
					chop_anim = BOTH_D1_TL___;
					chop_move = LS_D1_TL;
				}
				else if (win_anim == BOTH_CCWCIRCLEBREAK)
				{
					chop_anim = BOTH_A1_BR_TL;
					chop_move = LS_A_BR2TL;
				}
				PM_SetAnim(SETANIM_BOTH, chop_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				pm->ps->weaponTime = pm->ps->torsoTimer + 500;
				pm->ps->saberMove = chop_move;
				pm->ps->saberBlocked = BLOCKED_NONE;
				pm->ps->weaponstate = WEAPON_FIRING;
			}
			else
			{
#endif
				pm->checkDuelLoss = genemy->clientNum + 1;
			}
			}
		}
	else
	{//If no one lost, then shove each player away from the other
		vec3_t opp_dir = { 0 };

		const int newstrength = 10;

		VectorSubtract(genemy->origin, pm->ps->origin, opp_dir);
		VectorNormalize(opp_dir);
		genemy->velocity[0] = opp_dir[0] * (newstrength * 40);
		genemy->velocity[1] = opp_dir[1] * (newstrength * 40);
		genemy->velocity[2] = 0;

		VectorSubtract(pm->ps->origin, genemy->origin, opp_dir);
		VectorNormalize(opp_dir);
		pm->ps->velocity[0] = opp_dir[0] * (newstrength * 40);
		pm->ps->velocity[1] = opp_dir[1] * (newstrength * 40);
		pm->ps->velocity[2] = 0;
	}

	pm->ps->saberLockTime = genemy->saberLockTime = 0;
	pm->ps->saberLockFrame = genemy->saberLockFrame = 0;
	pm->ps->saberLockEnemy = genemy->saberLockEnemy = 0;

	if (result == LOCK_STALEMATE)
	{
		//no-one won
		BG_AddPredictableEventToPlayerstate(EV_JUMP, 0, genemy);
	}
	else
	{
		if (PM_irand_timesync(0, 1))
		{
			BG_AddPredictableEventToPlayerstate(EV_JUMP, PM_irand_timesync(0, 75), genemy);
		}
	}
	}

qboolean BG_CheckIncrementLockAnim(const int anim, const int win_or_lose)
{
	qboolean increment = qfalse;

	switch (anim)
	{
		//increment to win:
	case BOTH_LK_DL_DL_S_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_DL_S_L_2: //lock if I'm using dual vs. dual and other initiated
	case BOTH_LK_DL_DL_T_L_1: //lock if I'm using dual vs. dual and I initiated
	case BOTH_LK_DL_DL_T_L_2: //lock if I'm using dual vs. dual and other initiated
	case BOTH_LK_DL_S_S_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_DL_S_T_L_1: //lock if I'm using dual vs. a single
	case BOTH_LK_DL_ST_S_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_DL_ST_T_L_1: //lock if I'm using dual vs. a staff
	case BOTH_LK_S_S_S_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_S_S_T_L_2: //lock if I'm using single vs. a single and other initiated
	case BOTH_LK_ST_S_S_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_ST_S_T_L_1: //lock if I'm using staff vs. a single
	case BOTH_LK_ST_ST_T_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_ST_T_L_2: //lock if I'm using staff vs. a staff and other initiated
		if (win_or_lose == SABER_LOCK_WIN)
		{
			increment = qtrue;
		}
		else
		{
			increment = qfalse;
		}
		break;

		//decrement to win:
	case BOTH_LK_S_DL_S_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_DL_T_L_1: //lock if I'm using single vs. a dual
	case BOTH_LK_S_S_S_L_2: //lock if I'm using single vs. a single and other initiated
	case BOTH_LK_S_S_T_L_1: //lock if I'm using single vs. a single and I initiated
	case BOTH_LK_S_ST_S_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_S_ST_T_L_1: //lock if I'm using single vs. a staff
	case BOTH_LK_ST_DL_S_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_DL_T_L_1: //lock if I'm using staff vs. dual
	case BOTH_LK_ST_ST_S_L_1: //lock if I'm using staff vs. a staff and I initiated
	case BOTH_LK_ST_ST_S_L_2: //lock if I'm using staff vs. a staff and other initiated
		if (win_or_lose == SABER_LOCK_WIN)
		{
			increment = qfalse;
		}
		else
		{
			increment = qtrue;
		}
		break;
	default:
		break;
	}
	return increment;
}

// ---- SP's choice of a saber attack (bg_panimate.c, bg_pmove.c) runs in MP too: here is what its text asks (bg_local.h,
// SHR_PM_...). On the server for players, bots and NPCs, on a client for the player he predicts ----

// The number of his enemy, ENTITYNUM_NONE without one. An NPC's and a bot's is whom the AI fights. A player's figure looks
// at his enemy, the server finds him as SP does (WP_PlayerLookTarget in w_saber.c) and his client knows him by that.
static int PM_EnemyNum(void)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];

	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		return self->enemy ? self->enemy->s.number : ENTITYNUM_NONE;
	}
	if (self->r.svFlags & SVF_BOT)
	{
		const int enemy_num = Bot_CurrentEnemy(pm->ps->clientNum);

		return enemy_num >= 0 ? enemy_num : ENTITYNUM_NONE;
	}
#endif
	if (pm->ps->hasLookTarget && pm->ps->lookTarget >= MAX_CLIENTS && pm->ps->lookTarget < ENTITYNUM_WORLD)
	{
		const bgEntity_t* look = PM_BGEntForNum(pm->ps->lookTarget);

		if (look->s.eType == ET_NPC && look->s.teamowner != NPCTEAM_PLAYER)
		{
			return pm->ps->lookTarget;
		}
	}
	return ENTITYNUM_NONE;
}

#ifndef _CGAME
extern void G_PosedEyePoint(const gentity_t * ent, vec3_t point); // g_ICARUScb.c
#endif
// SP's pm->gent->enemy. A living being is seen on the server as the clients see him, so both choose the same attack.
static const pmEnemy_t* PM_FillEnemy(pmEnemy_t * enemy, const int num)
{
	if (num < 0 || num >= ENTITYNUM_WORLD || num == pm->ps->clientNum)
	{
		return NULL;
	}
	const bgEntity_t* foe = PM_BGEntForNum(num);

	memset(enemy, 0, sizeof(pmEnemy_t));
	enemy->s.number = num;
	enemy->s.weapon = foe->s.weapon;
#ifndef _CGAME
	const gentity_t* ent = &g_entities[num];

	if (!ent->inuse)
	{
		return NULL;
	}
	enemy->inuse = qtrue;
	enemy->health = ent->health;
	enemy->bmodel = ent->r.bmodel;
	VectorCopy(ent->r.mins, enemy->mins);
	VectorCopy(ent->r.maxs, enemy->maxs);
	if (!ent->client)
	{
		VectorCopy(ent->r.currentOrigin, enemy->currentOrigin);
		VectorCopy(ent->r.absmin, enemy->absmin);
		VectorCopy(ent->r.absmax, enemy->absmax);
		return enemy;
	}
	enemy->being.lies = PM_InKnockDownOnGround(&ent->client->ps);
	enemy->being.getsUp = PM_InGetUpNoRoll(&ent->client->ps);
#else
	if (foe->s.eType != ET_NPC && foe->s.eType != ET_PLAYER)
	{
		return NULL;
	}
	enemy->inuse = qtrue;
	enemy->health = foe->s.eFlags & EF_DEAD ? 0 : 1;
	if (foe->s.solid && foe->s.solid != SOLID_BMODEL)
	{	// (how the server packs a box: SV_LinkEntity)
		enemy->maxs[0] = enemy->maxs[1] = (float)(foe->s.solid & 255);
		enemy->maxs[2] = (float)((foe->s.solid >> 16 & 255) - 32);
		enemy->mins[2] = (float)-(foe->s.solid >> 8 & 255);
	}
	else
	{
		enemy->maxs[0] = enemy->maxs[1] = 15;
		enemy->maxs[2] = enemy->health > 0 ? DEFAULT_MAXS_2 : -8;
		enemy->mins[2] = DEFAULT_MINS_2;
	}
	enemy->mins[0] = enemy->mins[1] = -enemy->maxs[0];
	enemy->being.lies = BG_KnockDownAnim(foe->s.legsAnim); // (when he gets up only the server knows)
#endif
	VectorCopy(foe->s.pos.trBase, enemy->currentOrigin);
	VectorAdd(enemy->currentOrigin, enemy->mins, enemy->absmin);
	VectorAdd(enemy->currentOrigin, enemy->maxs, enemy->absmax);
	enemy->being.ps.legsAnim = foe->s.legsAnim;
	enemy->being.ps.groundEntityNum = foe->s.groundEntityNum;
	enemy->being.NPC_class = foe->s.NPC_class;
	VectorCopy(enemy->currentOrigin, enemy->being.renderInfo.eyePoint);
	enemy->being.renderInfo.eyePoint[2] += enemy->maxs[2] - 4;
#ifndef _CGAME
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		G_PosedEyePoint(ent, enemy->being.renderInfo.eyePoint); // (as SP. A player's own client doesn't know them)
	}
#endif
	enemy->client = &enemy->being;
	return enemy;
}

const pmEnemy_t* PM_Enemy(void)
{
	static pmEnemy_t enemy;

	return PM_FillEnemy(&enemy, PM_EnemyNum());
}

// is he on the other side?
static qboolean PM_IsFoe(const int num)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];
	const gentity_t* other = &g_entities[num];

	if (!self->client || !other->client)
	{
		return qfalse;
	}
	if (num < MAX_CLIENTS && pm->ps->clientNum < MAX_CLIENTS)
	{
		return OnSameTeam(self, other) ? qfalse : qtrue;
	}
	return other->client->playerTeam == self->client->enemyTeam ? qtrue : qfalse;
#else
	if (num >= MAX_CLIENTS)
	{
		return PM_BGEntForNum(num)->s.teamowner == NPCTEAM_ENEMY ? qtrue : qfalse;
	}
	if (pm->ps->clientNum >= MAX_CLIENTS)
	{
		return qfalse;
	}
	if (cgs.gametype == GT_POWERDUEL)
	{
		return cgs.clientinfo[num].duelTeam != cgs.clientinfo[pm->ps->clientNum].duelTeam ? qtrue : qfalse;
	}
	return cgs.gametype < GT_SINGLE_PLAYER || cgs.clientinfo[num].team != cgs.clientinfo[pm->ps->clientNum].team
		? qtrue : qfalse;
#endif
}

// Whom he may stab as he lies: his enemy as in SP. In a game of players against players SP has no answer: there it is the
// player who lies before him.
const pmEnemy_t* PM_EnemyToStab(void)
{
	static pmEnemy_t enemy;
	const pmEnemy_t* found = PM_FillEnemy(&enemy, PM_EnemyNum());

	if (pm->ps->clientNum < MAX_CLIENTS && pm->gametype != GT_SINGLE_PLAYER
		&& !(found && found->client && found->client->lies))
	{
		const vec3_t trmins = { -15, -15, -15 };
		const vec3_t trmaxs = { 15, 15, 15 };
		vec3_t angles = { 0 }, forward, end;
		trace_t tr;

		angles[YAW] = pm->ps->viewangles[YAW];
		AngleVectors(angles, forward, NULL, NULL);
		VectorMA(pm->ps->origin, 164.0f, forward, end);
		pm->trace(&tr, pm->ps->origin, trmins, trmaxs, end, pm->ps->clientNum, MASK_PLAYERSOLID);
		if (tr.entityNum < MAX_CLIENTS && PM_IsFoe(tr.entityNum))
		{
			found = PM_FillEnemy(&enemy, tr.entityNum);
			return found && found->client && found->client->lies ? found : NULL;
		}
		found = PM_FillEnemy(&enemy, PM_EnemyNum());
	}
	return found;
}

// Somebody of the other side, alive and on his feet, behind him (PM_CheckEnemyInBack)? For a player he becomes his enemy.
qboolean PM_FoeBehind(const int num)
{
	const bgEntity_t* foe = PM_BGEntForNum(num);

	if (foe->s.eType != ET_NPC && foe->s.eType != ET_PLAYER || foe->s.eFlags & EF_DEAD
		|| foe->s.groundEntityNum == ENTITYNUM_NONE || !PM_IsFoe(num))
	{
		return qfalse;
	}
	if (!PM_IsAI())
	{
		pm->ps->hasLookTarget = qtrue;
		pm->ps->lookTarget = num;
#ifndef _CGAME
		if (num >= MAX_CLIENTS)
		{
			g_entities[pm->ps->clientNum].enemy = &g_entities[num];
		}
#endif
	}
	return qtrue;
}

// whom he stabs as he lies doesn't get up for 3 seconds. A player only where SP's moves count
void PM_KeepEnemyDown(const int num)
{
#ifndef _CGAME
	if (num >= MAX_CLIENTS || bg_spMoves)
	{
		TIMER_Set(&g_entities[num], "noGetUpStraight", 3000);
	}
#endif
}

// an NPC's rank, -1: no NPC, or a client asks
int PM_NPCRank(void)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];

	if (self->NPC)
	{
		return self->NPC->rank;
	}
#endif
	return -1;
}

// moved by the AI: an NPC (no player steers him) or a bot
qboolean PM_IsAI(void)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];

	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		return self->r.svFlags & SVF_BOT ? qtrue : qfalse;
	}
	return G_ControlledByPlayer(self) ? qfalse : qtrue;
#else
	return pm->ps->clientNum >= MAX_CLIENTS ? qtrue : qfalse;
#endif
}

qboolean PM_ControlledByPlayer(void)
{
#ifndef _CGAME
	return G_ControlledByPlayer(&g_entities[pm->ps->clientNum]);
#else
	return qfalse;
#endif
}

qboolean PM_WeaponsLocked(void)
{
#ifndef _CGAME
	return g_entities[pm->ps->clientNum].flags & FL_LOCK_PLAYER_WEAPONS ? qtrue : qfalse;
#else
	return qfalse;
#endif
}

qboolean PM_StabDownWanted(void)
{
#ifndef _CGAME
	return Jedi_StabDownWanted(&g_entities[pm->ps->clientNum]);
#else
	return qfalse;
#endif
}

qboolean PM_DFAWanted(void)
{
#ifndef _CGAME
	return Jedi_DFAWanted(&g_entities[pm->ps->clientNum]);
#else
	return qfalse;
#endif
}

// SP's g_spskill, 0 to 3
int PM_SPSkill(void)
{
#ifndef _CGAME
	return Com_Clampi(0, 3, g_npcspskill.integer);
#else
	return 0;
#endif
}

// his first (0) or second (1) saber. Without one: a saber whose file replaces no move
const saberInfo_t* PM_SaberOf(const int num)
{
	static saberInfo_t none;
	const saberInfo_t* saber = BG_MySaber(pm->ps->clientNum, num);

	if (saber)
	{
		return saber;
	}
	none.kataMove = none.lungeAtkMove = none.jumpAtkUpMove = none.jumpAtkFwdMove = none.jumpAtkBackMove
		= none.jumpAtkRightMove = none.jumpAtkLeftMove = LS_INVALID;
	none.readyAnim = none.drawAnim = none.putawayAnim = -1;
	return &none;
}

qboolean PM_DualSabers(void)
{
	return BG_MySaber(pm->ps->clientNum, 1) ? qtrue : qfalse;
}

// Is it lit? (saberHolstered 1 = only one is: the one in his hand, when the other was knocked out of it)
qboolean PM_SecondSaberLit(void)
{
	return !pm->ps->saberHolstered || pm->ps->saberHolstered == 1 && pm->ps->saberInFlight && !pm->ps->saberEntityNum ? qtrue : qfalse;
}

// how long ago he left the ground, in milliseconds
int PM_SinceGround(void)
{
	const int since = pm->cmd.serverTime - pm->ps->lastOnGround;

	return since < 0 ? 1000 : since;
}

// ... and as SP counts it for the jumps and jump attacks, by level.time, which goes in steps of 50: its "within 50 ms" of a
// jump is 50 to 100 ms. By the clock of his own moves the attack key had to come sooner here
int PM_SinceGroundSP(void)
{
	const int since = pm->cmd.serverTime / 50 * 50 - pm->ps->lastOnGround / 50 * 50;

	return since < 0 ? 1000 : since;
}

// has this NPC stood still within the last msec?
qboolean PM_StoodLately(const int msec)
{
#ifndef _CGAME
	const gclient_t* client = g_entities[pm->ps->clientNum].client;

	return client && level.time - client->lastStationary <= msec ? qtrue : qfalse;
#else
	return qfalse;
#endif
}

// SP's InFront, which only the server has
qboolean PM_InFront(const vec3_t spot, const vec3_t from, const vec3_t angles, const float threshold)
{
	vec3_t dir, forward, yaw = { 0 };

	VectorSubtract(spot, from, dir);
	dir[2] = 0;
	VectorNormalize(dir);
	yaw[YAW] = angles[YAW];
	AngleVectors(yaw, forward, NULL, NULL);
	return DotProduct(dir, forward) > threshold ? qtrue : qfalse;
}

// The keys of SP's special attacks (wp_saber.c, G_Trying...)
qboolean PM_TryingKata(void)
{
	return pm->cmd.buttons & BUTTON_ATTACK && pm->cmd.buttons & BUTTON_ALT_ATTACK ? qtrue : qfalse;
}

// jump and attack together: still on the ground, or he left it by a jump within this many milliseconds
static qboolean PM_JumpedWithin(const int msec)
{
	if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
	{
		return pm->cmd.upmove > 0 ? qtrue : qfalse;
	}
	return pm->ps->pm_flags & PMF_JUMPING && PM_SinceGroundSP() <= msec ? qtrue : qfalse;
}

qboolean PM_TryingJumpForward(void)
{
	if (!(pm->cmd.buttons & BUTTON_ATTACK) || pm->cmd.forwardmove <= 0)
	{
		return qfalse;
	}
	if (PM_IsAI() && pm->ps->fd.saberAnimLevel != SS_DUAL && pm->ps->fd.saberAnimLevel != SS_STAFF
		&& !PM_NPCRandomDFAAllowed())
	{
		return qfalse; // (a bot: only when his AI chose it, item 369)
	}
	return PM_JumpedWithin(50);
}

qboolean PM_TryingCartwheel(void)
{
	return pm->cmd.buttons & BUTTON_ATTACK && pm->cmd.rightmove && PM_JumpedWithin(50) ? qtrue : qfalse;
}

qboolean PM_TryingLunge(void)
{
	return !in_camera && pm->cmd.buttons & BUTTON_ATTACK && (pm->cmd.upmove < 0 || pm->ps->pm_flags & PMF_DUCKED)
		? qtrue : qfalse;
}

// Do SP's rules for the Force count for him? Always for an NPC, for a player in SP's missions (bg_spForce)
qboolean PM_SPForce(void)
{
	return bg_spForce || pm->ps->clientNum >= MAX_CLIENTS ? qtrue : qfalse;
}

// the same for SP's rules for moves (bg_spMoves)
qboolean PM_SPMoves(void)
{
	return bg_spMoves || pm->ps->clientNum >= MAX_CLIENTS ? qtrue : qfalse;
}

// half a player's width: SP's are 32 units wide, MP's 16. A slim one lets an NPC that attacks slip past him
float BG_PlayerHalfWidth(void)
{
	return bg_spMoves || bg_spSaber ? 16.0f : 8.0f;
}

// what a flip leaves behind: in SP he falls with half the gravity until he lands
int PM_LeapFlags(void)
{
	return PM_SPMoves() ? PMF_JUMPING | PMF_SLOW_MO_FALL : PMF_JUMPING;
}

// Does none of his sabers forbid it? (SFL_NO_FLIPS, SFL_NO_WALL_RUNS ...)
qboolean PM_SabersAllow(const int flag)
{
	return !(PM_SaberOf(0)->saberFlags & flag) && (!PM_DualSabers() || !(PM_SaberOf(1)->saberFlags & flag))
		? qtrue : qfalse;
}

// SP takes no Force points for these attacks. Where SP's rules for the Force don't count MP's players pay MP's price.

qboolean PM_EnoughForSpecial(const int cost, const qboolean playSound)
{
	return PM_SPForce() || BG_EnoughForcePowerForMove(cost, playSound) ? qtrue : qfalse;
}

void PM_DrainSpecial(const forcePowers_t power, const int cost)
{
	if (!PM_SPForce())
	{
		WP_ForcePowerDrain(pm->ps, power, cost);
	}
}

// the points of the smashdown a player pays under any rules, an NPC never
void PM_DrainKata(const forcePowers_t power, const int cost)
{
	if (pm->ps->clientNum < MAX_CLIENTS)
	{
		WP_ForcePowerDrain(pm->ps, power, cost);
	}
}

// Whoever has struck too often in a row starts no kata (MP's players and bots: where SP's saber fight counts)
qboolean PM_NotTired(const int chain)
{
	return pm->ps->saberFatigueChainCount < chain || !bg_spSaber && pm->ps->clientNum < MAX_CLIENTS ? qtrue : qfalse;
}

qboolean PM_PayOwnCost(const forcePowers_t power, const int cost)
{
	if (!PM_EnoughForSpecial(cost, qtrue))
	{
		return qfalse;
	}
	PM_DrainSpecial(power, cost);
	return qtrue;
}

// the leap forward costs the points of a kill move, outside of SP's rules not with two sabers or a staff
qboolean PM_CanLeapAttack(void)
{
	if (!PM_SPForce() && (pm->ps->fd.saberAnimLevel == SS_DUAL || pm->ps->fd.saberAnimLevel == SS_STAFF))
	{
		return qtrue;
	}
	return PM_Can_Do_Kill_Move();
}

// MP's own leaps go faster and higher than SP's: only for players, and only where SP's moves don't count
void PM_OwnLeap(const float speed, const float up)
{
	if (PM_SPMoves())
	{
		return;
	}
	if (speed != 0)
	{
		vec3_t angles = { 0 }, forward;

		angles[YAW] = pm->ps->viewangles[YAW];
		AngleVectors(angles, forward, NULL, NULL);
		VectorScale(forward, speed, pm->ps->velocity);
	}
	pm->ps->velocity[2] = up;
	pm->ps->pm_flags &= ~PMF_SLOW_MO_FALL;
}

// SP's Q_irand, drawn alike on the server and the client. (SP gives low when high is lower: Q_irand(0, -1) is 0)
int PM_Qirand(const int low, const int high)
{
	return high < low ? low : PM_irand_timesync(low, high);
}

float PM_WalkableGroundDistance(void)
{
	trace_t tr = { 0 };
	vec3_t down = { 0 };

	VectorCopy(pm->ps->origin, down);

	down[2] -= 4096;

	pm->trace(&tr, pm->ps->origin, pm->mins, pm->maxs, down, pm->ps->clientNum, MASK_SOLID);

	if (tr.plane.normal[2] < MIN_WALK_NORMAL)
	{
		//can't stand on this plane
		return 4096;
	}

	VectorSubtract(pm->ps->origin, tr.endpos, down);

	return VectorLength(down);
}

// Is the spot at most so far away and in this direction (SP's G_CheckEnemyPresence)?
static qboolean BG_SpotThere(const vec3_t from, const vec3_t angles, const vec3_t spot, const int dir, const float radius, const float tolerance)
{
	vec3_t fwd, right, to;

	AngleVectors(angles, fwd, right, NULL);
	VectorSubtract(spot, from, to);
	if (VectorNormalize(to) > radius)
	{
		return qfalse;
	}
	const float dot = DotProduct(to, dir == DIR_RIGHT || dir == DIR_LEFT ? right : fwd);

	return (dir == DIR_LEFT || dir == DIR_BACK ? -dot : dot) >= tolerance ? qtrue : qfalse;
}

#ifndef _CGAME
qboolean G_CheckEnemyPresence(const gentity_t * ent, const int dir, const float radius, const float tolerance)
{
	static gentity_t* near_ents[MAX_GENTITIES];
	vec3_t mins, maxs;

	for (int i = 0; i < 3; i++)
	{
		mins[i] = ent->r.currentOrigin[i] - radius;
		maxs[i] = ent->r.currentOrigin[i] + radius;
	}
	const int count = G_EntitiesInBox(mins, maxs, near_ents, MAX_GENTITIES);

	for (int i = 0; i < count; i++)
	{
		const gentity_t* foe = near_ents[i];

		if (foe != ent && foe->inuse && foe->client && foe->health > 0
			&& (foe->s.number < MAX_CLIENTS && ent->s.number < MAX_CLIENTS ? G_KickFoe(ent, foe) : G_ValidEnemy(ent, foe))
			&& BG_SpotThere(ent->r.currentOrigin, ent->client->ps.viewangles, foe->r.currentOrigin, dir, radius, tolerance))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// SP's pm->gent->enemy for the kicks: the server only
gentity_t* PM_ServerFoe(void)
{
	const int num = PM_EnemyNum();

	return num >= 0 && num < ENTITYNUM_WORLD && g_entities[num].inuse ? &g_entities[num] : NULL;
}
#endif

// The same for him who moves. The client looks at the figures it sees
qboolean PM_EnemyPresence(const int dir, const float radius, const float tolerance)
{
#ifndef _CGAME
	return G_CheckEnemyPresence(&g_entities[pm->ps->clientNum], dir, radius, tolerance);
#else
	for (int i = 0; cg.snap && i < cg.snap->numEntities; i++)
	{
		const entityState_t* foe = &cg.snap->entities[i];

		if ((foe->eType == ET_PLAYER || foe->eType == ET_NPC) && !(foe->eFlags & EF_DEAD) && foe->number != pm->ps->clientNum
			&& PM_IsFoe(foe->number)
			&& BG_SpotThere(pm->ps->origin, pm->ps->viewangles, foe->pos.trBase, dir, radius, tolerance))
		{
			return qtrue;
		}
	}
	return qfalse;
#endif
}

int parryDebounce[NUM_FORCE_POWER_LEVELS] =
{
	500, //if don't even have defense, can't use defense!
	300,
	150,
	50
};

// ======================================================================
// SP animation styles (g_ActivateAnimationStyle 1) in the saber moves: the character's own katas, draws / putaways and
// attacks, as SP's PM_KataAnimationStyle / PM_SetSaberMove / PM_ApplySaberAnimOverride pick them. The server sets
// ANIMSTYLE_DEFAULT for everybody when g_ActivateAnimationStyle is 0.
// ======================================================================
qboolean PM_SaberStyleActive(void)
{
	return (pm->ps->animStyle > ANIMSTYLE_DEFAULT && pm->ps->animStyle < ANIMSTYLE_COUNT) ? qtrue : qfalse;
}

animFlags_t PM_SaberStyleFlags(void)
{
	return BG_AnimStyleFlags(pm->ps->animStyle);
}

// SP PM_HasAnimation: the character's model has this anim
qboolean PM_SaberStyleHasAnim(const int anim)
{
	return (pm->animations && anim >= 0 && anim < MAX_ANIMATIONS && pm->animations[anim].numFrames > 0) ? qtrue : qfalse;
}

#include "game/md_fourarmspin.h"
extern qboolean PM_FourArmSpinReady(void); // bg_pmove.c

// SP PM_ApplySaberAnimOverride: the character's own version of a saber move's anim (attacks, transitions, returns,
// parries, kicks...), plus SP's character katas (SP plays them as their own saber moves - LS_A1_SPECIAL_YODA,
// LS_A2_SPECIAL_ANAKIN, LS_DUAL_SPIN_PROTECT_GRIEVOUS - with the same move data as the moves they replace, so here
// they are those moves with the character's anim). PM_StyleSaberAnimToBase maps them all back for the saber move
// checks. Mace Windu's stab down is its own saber move here too, LS_STABDOWN_WINDU.
int PM_ApplySaberAnimOverride(const int anim, const saberMoveName_t new_move, const animFlags_t flags)
{
	if (!PM_SaberStyleActive())
	{
		return anim;
	}

	int styled = -1;

	// character katas (SP PM_KataAnimationStyle)
	if (new_move == LS_A1_SPECIAL && flags.isYoda)
	{
		styled = BOTH_A1_SPECIAL_YODA;
	}
	else if (new_move == LS_A2_SPECIAL && flags.isAnakin)
	{
		styled = BOTH_A2_SPECIAL_ANI;
	}
	else if (new_move == LS_A3_SPECIAL && flags.isAnakin && pm->ps->fd.saberAnimLevel == SS_DESANN)
	{
		styled = BOTH_A4_SPECIAL_ANI; // (2026-12-15) his old yellow kata is his Desann-style special
	}
	else if (new_move == LS_A3_SPECIAL && flags.isVader && pm->ps->fd.saberAnimLevel == SS_DESANN)
	{
		// (2026-12-20) Darth Vader's fourth kata is his Desann-style special: his styles are fast, medium, strong
		// and Desann, and his fast / medium / strong katas are his style's own BOTH_A1 / A2 / A3_SPECIAL already
		styled = BOTH_A4_SPECIAL_VADER;
	}
	else if (new_move == LS_A1_SPECIAL && flags.isObiWanEP3 && pm->ps->fd.saberAnimLevel == SS_TAVION)
	{
		styled = BOTH_A4_SPECIAL_OBI3; // (2026-12-15) his Tavion-style special is RotS' "Slashing Spin Kick"
	}
	else if (new_move == LS_DUAL_SPIN_PROTECT && flags.isGrievous)
	{
		styled = PM_FourArmSpinReady() ? BOTH_GRIEV4_SPIN_START : BOTH_A6_SABERPROTECT_GRIEV;
	}
	else if (flags.isPalpatine)
	{
		// his jump attack (a saber move, "Jump Att")
		if (anim == BOTH_FORCELEAP2_T__B_)
		{
			styled = BOTH_FORCELEAP2_T__B__PAL;
		}
	}
	else if (flags.isYoda)
	{
		switch (anim)
		{
		case BOTH_A5__L__R: styled = BOTH_A5__L__R_YODA; break;
		case BOTH_A5__R__L: styled = BOTH_A5__R__L_YODA; break;
		case BOTH_A5_BL_TR: styled = BOTH_A5_BL_TR_YODA; break;
		case BOTH_A5_BR_TL: styled = BOTH_A5_BR_TL_YODA; break;
		case BOTH_A5_T__B_: styled = BOTH_A5_T__B__YODA; break;
		case BOTH_A5_TL_BR: styled = BOTH_A5_TL_BR_YODA; break;
		case BOTH_A5_TR_BL: styled = BOTH_A5_TR_BL_YODA; break;
		case BOTH_T5__L__R: styled = BOTH_T5__L__R_YODA; break;
		case BOTH_T5__R__L: styled = BOTH_T5__R__L_YODA; break;
		case BOTH_T5_BL__R: styled = BOTH_T5_BL__R_YODA; break;
		case BOTH_T5_BL_TR: styled = BOTH_T5_BL_TR_YODA; break;
		case BOTH_T5_BR_TL: styled = BOTH_T5_BR_TL_YODA; break;
		case BOTH_T5_TL_BR: styled = BOTH_T5_TL_BR_YODA; break;
		default: break;
		}
	}
	else if (flags.isGalenMarek)
	{
		// staff attacks / starts / returns, parries, knockaways, kicks, grapple
		switch (anim)
		{
		case BOTH_A7_BL_TR: styled = BOTH_A7_BL_TR_GALEN; break;
		case BOTH_A7_BR_TL: styled = BOTH_A7_BR_TL_GALEN; break;
		case BOTH_A7_SLAP_L: styled = BOTH_A7_SLAP_L_GALEN; break;
		case BOTH_A7_SLAP_R: styled = BOTH_A7_SLAP_R_GALEN; break;
		case BOTH_A7_TL_BR: styled = BOTH_A7_TL_BR_GALEN; break;
		case BOTH_A7_TR_BL: styled = BOTH_A7_TR_BL_GALEN; break;
		case BOTH_A7_T__B_: styled = BOTH_A7_T__B__GALEN; break;
		case BOTH_A7__L__R: styled = BOTH_A7__L__R_GALEN; break;
		case BOTH_A7__R__L: styled = BOTH_A7__R__L_GALEN; break;
		case BOTH_S7_S7_BL: styled = BOTH_S7_S7_BL_GALEN; break;
		case BOTH_S7_S7_BR: styled = BOTH_S7_S7_BR_GALEN; break;
		case BOTH_S7_S7_TL: styled = BOTH_S7_S7_TL_GALEN; break;
		case BOTH_S7_S7_TR: styled = BOTH_S7_S7_TR_GALEN; break;
		case BOTH_S7_S7_T_: styled = BOTH_S7_S7_T__GALEN; break;
		case BOTH_S7_S7__L: styled = BOTH_S7_S7__L_GALEN; break;
		case BOTH_S7_S7__R: styled = BOTH_S7_S7__R_GALEN; break;
		case BOTH_R7_BL_S7: styled = BOTH_R7_BL_S7_GALEN; break;
		case BOTH_R7_BR_S7: styled = BOTH_R7_BR_S7_GALEN; break;
		case BOTH_R7_B__S7: styled = BOTH_R7_B__S7_GALEN; break;
		case BOTH_R7_TL_S7: styled = BOTH_R7_TL_S7_GALEN; break;
		case BOTH_R7_TR_S7: styled = BOTH_R7_TR_S7_GALEN; break;
		case BOTH_R7__L_S7: styled = BOTH_R7__L_S7_GALEN; break;
		case BOTH_R7__R_S7: styled = BOTH_R7__R_S7_GALEN; break;
		case BOTH_P1_S1_B_: styled = BOTH_P1_S1_B__GALEN; break;
		case BOTH_P6_S1_B_: styled = BOTH_P6_S1_B__GALEN; break;
		case BOTH_P7_S1_B_: styled = BOTH_P7_S1_B__GALEN; break;
		case BOTH_P7_S7_BL_MD: styled = BOTH_P7_S7_BL_MD_GALEN; break;
		case BOTH_P7_S7_BR_MD: styled = BOTH_P7_S7_BR_MD_GALEN; break;
		case BOTH_P7_S7_TL_MD: styled = BOTH_P7_S7_TL_MD_GALEN; break;
		case BOTH_P7_S7_TR_MD: styled = BOTH_P7_S7_TR_MD_GALEN; break;
		case BOTH_P7_S7_T__MD: styled = BOTH_P7_S7_T__MD_GALEN; break;
		case BOTH_K1_S1_TL_MD: styled = BOTH_K1_S1_TL_MD_GALEN; break;
		case BOTH_K1_S1_TR_MD: styled = BOTH_K1_S1_TR_MD_GALEN; break;
		case BOTH_KICK_F_MD: styled = BOTH_KICK_F_MD_GALEN; break;
		case BOTH_SWEEP_KICK: styled = BOTH_SWEEP_KICK_GALEN; break;
		case BOTH_FLYING_KICK: styled = BOTH_FLYING_KICK_GALEN; break;
		case BOTH_GRAPPLE_FIRE: styled = BOTH_GRAPPLE_FIRE_GALEN; break;
		default: break;
		}
	}
	else if (flags.isGrievous)
	{
		// his dual jump attack and dual spin attack ("DualJump Atk" / "DualSpinAtk")
		if (anim == BOTH_JUMPATTACK6)
		{
			styled = BOTH_JUMPATTACK6_GRIEV;
		}
		else if (anim == BOTH_SPINATTACK6)
		{
			styled = BOTH_SPINATTACK6_GRIEV;
		}
	}
	// (Count Dooku: no whole-clip override any more - his whole attack clips are split into his style's own start /
	// attack / return, which the style system plays; as the attack the whole clip played wind-up and return twice)

	if (styled >= 0 && PM_SaberStyleHasAnim(styled))
	{
		return styled;
	}
	return anim;
}

// Does his saber move, out of his hand? In flight it does. Knocked down or let go (saberEntityNum 0) it falls until it lies still or
// sticks: only the server knows when that is, the client goes on with the pose that the server shows
static qboolean PM_ThrownSaberMoves(void)
{
	if (!pm->ps->saberInFlight || pm->ps->saberEntityNum)
	{
		return pm->ps->saberInFlight;
	}
#ifdef _CGAME
	return BG_UnstyleAnim(pm->ps->torsoAnim) == BOTH_SABERPULL ? qtrue : qfalse;
#else
	const gentity_t* saber = &g_entities[g_entities[pm->ps->clientNum].client->saberStoredIndex];

	return saber->inuse && !saber->aimDebounceTime ? qtrue : qfalse;
#endif
}

// His saber is thrown and still flies or falls
static qboolean PM_ThrownSaberFlies(void)
{
	return pm->ps->weapon == WP_SABER && PM_ThrownSaberMoves()
		&& !PM_SaberInBrokenParry(pm->ps->saberMove) && pm->ps->saberBlocked != BLOCKED_PARRY_BROKEN
		&& !PM_DodgeAnim(pm->ps->torsoAnim) ? qtrue : qfalse;
}

// ... and no second one is lit in his other hand. Then he holds the pull pose as in SP for as long as it flies: his arms whatever else
// he does (PM_ThrownSaberPose), his legs while he stands still (PM_Footsteps)
qboolean PM_ThrownSaberInAir(void)
{
	return PM_ThrownSaberFlies() && (!SHR_PM_DUALSABERS || !SHR_PM_SABER2ON) ? qtrue : qfalse;
}

// Something else holds his arms, so SP's PM_TorsoAnimation doesn't come to the saber. powers = the Force powers whose pose does it
static qboolean PM_ArmsHeld(const int powers)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];

	if (self->NPC && self->NPC->scriptFlags & SCF_FORCED_MARCH)
	{
		return qtrue;
	}
#endif
	return pm->ps->pm_type >= PM_DEAD || PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps)
		|| PM_InLedgeMove(pm->ps->legsAnim) && PM_InLedgeMove(pm->ps->torsoAnim)
		|| pm->ps->eFlags2 & EF2_HELD_BY_MONSTER
		|| pm->ps->torsoAnim == BOTH_WIND || BG_FullBodyEmoteAnim(pm->ps->torsoAnim)
		|| pm->ps->fd.forcePowersActive & powers ? qtrue : qfalse;
}

// With the second saber lit he fights on, and only arms that don't strike take the pull pose (SP's list)
static qboolean PM_SecondSaberRests(const int torso)
{
	switch (torso)
	{
	case BOTH_SABERDUAL_STANCE:
	case BOTH_SABERDUAL_STANCE_JKA:
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERPULL:
	case BOTH_SABERPULL_YODA:
	case BOTH_SABERPULL_VADER:
	case BOTH_SABERPULL_GALEN:
	case BOTH_SABERPULL_MAUL:
	case BOTH_STAND1:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STANDYODA_STICK:
		return qtrue;
	default:
		return PM_RunningAnim(torso) || PM_WalkingAnim(torso) || PM_JumpingAnim(torso) || PM_SwimmingAnim(torso) ? qtrue : qfalse;
	}
}

// He takes the saber into his hand on the run (LS_DRAW sets no clip then). SP's run with the saber moves the whole body, so
// the run with the gun doesn't stay on his arms
void PM_ArmsRunWithSaber(void)
{
	if (pm->ps->weapon == WP_SABER && pm->ps->saberMove == LS_DRAW && pm->ps->torsoTimer <= 0
		&& pm->ps->torsoAnim != pm->ps->legsAnim && PM_RunningAnim(pm->ps->torsoAnim) && PM_RunningAnim(pm->ps->legsAnim))
	{
		PM_SetAnim(SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
	}
}

// SP (PM_TorsoAnimation, after the legs): the arms' pull pose while his saber flies or falls, walking, jumping or in a kick too. A Force
// gesture goes on until 300 ms before its end, and the pose of a power that he holds stays. Once it lies still they go with his legs
void PM_ThrownSaberPose(void)
{
	const int hand = pm->ps->forceHandExtend;
	const int torso = pm->ps->torsoAnim;

	if (pm->ps->weapon != WP_SABER || !pm->ps->saberInFlight
		|| hand != HANDEXTEND_NONE && hand != HANDEXTEND_WEAPONREADY && hand != HANDEXTEND_SABERPULL
		&& hand != HANDEXTEND_FORCEPUSH && hand != HANDEXTEND_FORCEPULL
		|| PM_ArmsHeld(1 << FP_DRAIN | 1 << FP_GRIP | 1 << FP_LIGHTNING)
		|| pm->ps->fd.forcePowersActive & 1 << FP_GRASP && pm->ps->torsoTimer > 0 && PM_ForceAnim(torso)) // (soon over at level 1)
	{
		return;
	}
	if (PM_ThrownSaberFlies())
	{
		if ((PM_ThrownSaberInAir() || PM_SecondSaberRests(torso))
			&& (!PM_ForceAnim(torso) || pm->ps->torsoTimer < 300)
			&& (torso != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(torso) || !pm->ps->torsoTimer))
		{
			PM_SetAnim(SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (!pm->ps->saberEntityNum)
	{
		PM_SetAnim(SETANIM_TORSO, !PM_InSlopeAnim(pm->ps->legsAnim) ? pm->ps->legsAnim
			: pm->ps->saberHolstered == 2 ? BOTH_STAND1 : BOTH_STAND2, SETANIM_FLAG_NORMAL);
	}
}

// ---- what the shared PM_SetSaberMove (bg_pmove.c) asks of MP ----

// What every saber move counts before its clip is picked: swings in a row, the riposte, how tired he is, his block points
void PM_SaberMoveCounts(const saberMoveName_t new_move)
{
	if (new_move == LS_READY || new_move == LS_A_FLIP_STAB || new_move == LS_A_FLIP_SLASH)
	{
		//finished with a kata (or in a special move) reset attack counter
		pm->ps->saberAttackChainCount = MISHAPLEVEL_NONE;
	}
	else if (PM_SaberInAttack(new_move))
	{
		//continuing with a kata, increment attack counter
		pm->ps->saberAttackChainCount++;
		// 2026-11-10 (as SP): every swing adds fatigue (was every 2nd swing for players)
		if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
		{
			pm->ps->saberFatigueChainCount++;
		}
	}

	// Riposte (g_saberPerfectParry, 2026-11-09). FLAG_RIPOSTEREADY in userInt3: the 500 ms window after a perfect parry
	// is open (WP_SaberPerfectParryBonus, w_saberblocking.c). The first attack started in it is the riposte:
	// FLAG_RIPOSTE is set, the swing plays 15% faster (PM_SaberStartTransAnim, bg_panimate.c) and can't be
	// perfect-parried (sab_beh_attack_vs_block). The next move that is not that attack ends it. The timers live on
	// the server (G_SaberRiposteUpdate, w_saberblocking.c); userInt3 is networked, so every client sees the speed.
	// This replaces a riposte that cut torsoTimer to 87%, which only chopped the end off the swing.
	if (pm->ps->userInt3 & 1 << FLAG_RIPOSTEREADY)
	{
		if (PM_SaberInAttack(new_move))
		{
			pm->ps->userInt3 &= ~(1 << FLAG_RIPOSTEREADY);
			pm->ps->userInt3 |= 1 << FLAG_RIPOSTE;
		}
	}
	else if (pm->ps->userInt3 & 1 << FLAG_RIPOSTE)
	{
		if (!PM_SaberInAttack(new_move)
			|| (new_move != pm->ps->saberMove && PM_SaberInAttack(pm->ps->saberMove)))
		{
			pm->ps->userInt3 &= ~(1 << FLAG_RIPOSTE);
		}
	}

#ifndef _CGAME
	// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): saber NPCs and bots remember the human player's swing directions
	if (PM_SaberInAttack(new_move) && new_move != pm->ps->saberMove && pm->ps->clientNum < MAX_CLIENTS)
	{
		WP_SaberAIAdaptRecord(pm->ps->clientNum, new_move);
	}
#endif

	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_OVERLOAD)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->saberFatigueChainCount = MISHAPLEVEL_MAX;
	}

	// (his swings play 15 % slower with it: SP's from 13 of 15 points on, MP's own from 6 on)
	if (pm->ps->saberFatigueChainCount > (bg_spSaber ? MISHAPLEVEL_HUDFLASH : MISHAPLEVEL_LIGHT))
	{
		pm->ps->userInt3 |= 1 << FLAG_ATTACKFATIGUE;
	}
	else
	{
		pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
	}

	if (pm->ps->fd.blockPoints > BLOCK_POINTS_MAX)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->fd.blockPoints = BLOCK_POINTS_MAX;
	}

	if (pm->ps->fd.blockPoints < BLOCK_POINTS_MIN)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->fd.blockPoints = BLOCK_POINTS_MIN;
	}

	const int drained = bg_spSaber ? BLOCKPOINTS_TEN : BLOCKPOINTS_HALF;
	if (pm->ps->fd.blockPoints < drained)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->fd.blockPoints > drained)
	{
		//CANCEL THE BLOCK DRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}

	if (bg_spSaber)
	{
		// (SP: the block points decide alone)
	}
	else if (pm->ps->fd.forcePower < BLOCKPOINTS_HALF)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->fd.forcePower > BLOCKPOINTS_HALF)
	{
		//CANCEL THE BLOCK DRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}
}

// (bg_spSaber: an NPC pays for its blocks and not for its swings, as in SP; it paid as a player does)
void PM_SaberMoveCosts(const saberMoveName_t new_move)
{
#ifndef _CGAME
	const gentity_t* self = &g_entities[pm->ps->clientNum];

	if (self->r.svFlags & SVF_BOT || bg_spSaber && WP_SaberNPCOnly(self))
	{
		PM_NPCFatigue(pm->ps, new_move); //drainblockpoints low cost
		return;
	}
#endif
	PM_SaberFatigue(pm->ps, new_move); //drain blockpoints low cost
}

static int PM_SaberStylePose(const qboolean blocking)
{
	if (!blocking)
	{
		return PM_IdlePoseForsaber_anim_level();
	}
	switch (pm->ps->fd.saberAnimLevel)
	{
	case SS_DUAL:
		return PM_BlockingPoseForsaber_anim_levelDual();
	case SS_STAFF:
		return PM_BlockingPoseForsaber_anim_levelStaff();
	default:
		return PM_BlockingPoseForsaber_anim_levelSingle();
	}
}

// What the upper body shows while he only holds the saber ready, as SP's PM_SetSaberMove and PM_TorsoAnimLightsaber
// together: the legs' anim while they walk (not while holding block), run / sprint, jump, land, cartwheel, flip, or crouch
// with the saber; otherwise the ready pose (ducked: the ready crouch), or the blocking pose while holding block (batch 3,
// 2026-11-02). Only a pose keeps the move's time to blend in, the legs' anim takes the legs' own
int PM_SaberStandPose(int* blendTime)
{
	const int legs_anim = pm->ps->legsAnim;
	const int legs_base = BG_UnstyleAnim(legs_anim);
	const qboolean is_holding_block_button = pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK ? qtrue : qfalse;

	if (pm->ps->saberInFlight)
	{// his first saber is away, the second one lit: SP has no ready pose then (PM_ThrownSaberPose)
		*blendTime = 100;
		return PM_ThrownSaberFlies() && PM_SecondSaberRests(pm->ps->torsoAnim) ? BOTH_SABERPULL : legs_anim;
	}
	if (legs_base == BOTH_SABERSINGLECROUCH || legs_base == BOTH_SABERDUALCROUCH || legs_base == BOTH_SABERSTAFFCROUCH)
	{
		return legs_anim;
	}
	if (!PM_InSlopeAnim(legs_anim)
		&& (PM_WalkingAnim(legs_anim) && !is_holding_block_button
			|| PM_RunningAnim(legs_anim)
			|| PM_JumpingAnim(legs_anim)
			|| PM_LandingAnim(legs_anim)
			|| PM_InCartwheel(legs_anim)
			|| PM_FlippingAnim(legs_anim)))
	{
		*blendTime = 100;
		return legs_anim;
	}
	if (is_holding_block_button && (pm->cmd.buttons & BUTTON_WALKING || !PM_RunningAnim(legs_anim)))
	{
		return PM_SaberStylePose(qtrue);
	}
	return pm->ps->pm_flags & PMF_DUCKED ? PM_ReadyPoseForSaberAnimLevelDucked() : PM_SaberStylePose(qfalse);
}

// SP's SaberStaffWeapon: a staff as the first saber, but not Galen's
qboolean PM_StaffWeapon(void)
{
	const int type = PM_SaberOf(0)->type;

	return !PM_SaberStyleFlags().isGalenMarek && (type == SABER_STAFF || type == SABER_STAFF_SFX
		|| type == SABER_STAFF_UNSTABLE || type == SABER_STAFF_THIN) ? qtrue : qfalse;
}

// SP's SaberActivate: a move that needs the blade switches it on. firstOnly: only the first saber, or a staff's first blade
void PM_LightSaber(const qboolean firstOnly)
{
	const int holstered = firstOnly ? 1 : 0; // (2: all off, 1: the second saber or the second blade off)

	if (pm->ps->saberHolstered > holstered && (bg_spMoves || pm->watertype != CONTENTS_WATER))
	{
		pm->ps->saberHolstered = holstered;
		PM_AddEvent(EV_SABER_UNHOLSTER);
	}
}

// ---- drawing the saber and putting it away (SP: PM_TorsoAnimLightsaber) ----

// neither on a mount nor with his hands up
qboolean PM_HandsFree(void)
{
	return !pm->ps->m_iVehicleNum && !(pm->ps->communicatingflags & 1 << CF_SURRENDERING) ? qtrue : qfalse;
}

// Who draws and puts away with clips of his own, wherever his saber hangs, but not while he runs (SP's moves
// LS_DRAW_YODA ... LS_PUTAWAY_MAUL; MP puts the own clip in by itself, BG_SetAnim)
qboolean PM_HasOwnDraw(void)
{
	const animFlags_t flags = PM_SaberStyleFlags();

	return PM_SaberStyleActive() && (flags.isYoda || flags.isVader || flags.isGalenMarek || flags.isKyloRen || flags.isCalKestis
		|| flags.isGrievous || flags.isPalpatine || flags.isCountDooku || flags.isMaul) ? qtrue : qfalse;
}

// His blade has lit up: he draws the saber with a twirl. A player who wants no twirl (g_noIgniteTwirl) or holds the block
// button takes his ready pose, or goes on walking
void PM_SaberLightsUp(void)
{
	const qboolean npc = pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() ? qtrue : qfalse;
	const int blocking = pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK);

	if (pm->ps->m_iVehicleNum || !npc && !PM_HandsFree())
	{
		return;
	}
	if (!npc && (g_noIgniteTwirl.integer || blocking || pm->cmd.buttons & BUTTON_BLOCK))
	{
		PM_SetSaberMove(LS_READY);
	}
	else if (!PM_HasOwnDraw() || !PM_RunningAnim(pm->ps->legsAnim))
	{
		PM_SetSaberMove(LS_DRAW);
	}
}

#ifndef _CGAME
// SP's blade takes a second to go in (cg_players.c)
static qboolean PM_SaberWentOut(void)
{
	const int time = g_entities[pm->ps->clientNum].client->saberOutTime;

	return time && pm->cmd.serverTime - time < 1000 ? qtrue : qfalse;
}

static qboolean PM_SaberTwirls(void)
{
	return !pm->ps->m_iVehicleNum && (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
		|| !g_noIgniteTwirl.integer && PM_HandsFree()) ? qtrue : qfalse;
}
#endif

// He has put the blade out, and as long as SP's goes in only PM_PutSaberAway moves his arms. (The client knows it by the move:
// LS_NONE for who runs with a clip of his own, SP leaves his move alone)
qboolean PM_SaberGoesIn(void)
{
	if (pm->ps->weapon != WP_SABER || !BG_SabersOff(pm->ps))
	{
		return qfalse;
	}
#ifdef _CGAME
	return pm->ps->saberMove == LS_PUTAWAY || pm->ps->saberMove == LS_NONE ? qtrue : qfalse;
#else
	return (g_entities[pm->ps->clientNum].client->saberLit || PM_SaberWentOut())
		&& pm->ps->weaponstate != WEAPON_DROPPING && PM_SaberTwirls() ? qtrue : qfalse;
#endif
}

#ifndef _CGAME
// SP's PM_TorsoAnimLightsaber does this in every move of that second: who stops or stands up meanwhile puts the saber away from
// there on with his whole body (SP's PM_Footsteps gives his legs the saber stance as long as some blade is left), and who runs
// keeps his arms as they are
static void PM_PutSaberAway(void)
{
	const int legs = pm->ps->legsAnim;
	const qboolean stands = BG_UnstyleAnim(legs) == BOTH_STAND1 && pm->ps->legsTimer == 0
		&& !(pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK)) ? qtrue : qfalse;

	if (PM_HasOwnDraw() && !PM_SaberStyleFlags().isGrievous && PM_RunningAnim(legs)) // (Grievous has a draw of his own, no put away)
	{
		if (pm->ps->saberMove != LS_PUTAWAY)
		{
			pm->ps->saberMove = LS_NONE;
		}
		return;
	}
	if (PM_StandsWithMovingArms())
	{
		PM_SetAnim(SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
	}
	if (stands)
	{
		pm->ps->legsAnim = PM_SaberStyleStance();
	}
	PM_SetSaberMove(LS_PUTAWAY);
	if (stands && pm->ps->legsTimer == 0)
	{
		pm->ps->legsAnim = legs; // (this clip is for his arms alone)
	}
	if (pm->ps->torsoTimer == 0 && pm->ps->legsTimer > 0 && pm->ps->torsoAnim == pm->ps->legsAnim)
	{
		// a short clip is over and his legs have started it again: his arms go in step with them (SP's g_synchSplitAnims)
		PM_SetAnim(SETANIM_TORSO, saberMoveData[LS_PUTAWAY].animToUse, saberMoveData[LS_PUTAWAY].animSetFlags | SETANIM_FLAG_RESTART);
	}
}

// Only the server knows how his blade was after his last move, so it sees every way it lights up or goes out: his keys, a
// script, an NPC's mind. (SP looks at the growing blade for that, and its cg_players.c lets him raise the saber for 250 ms.)
void PM_SaberInHand(void)
{
	gclient_t* client = g_entities[pm->ps->clientNum].client;
	const qboolean lit = pm->ps->weapon == WP_SABER && pm->ps->saberHolstered < 2 ? qtrue : qfalse;
	const qboolean npc = pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() ? qtrue : qfalse;
	const qboolean changed = client->saberLit != lit ? qtrue : qfalse;

	client->saberLit = lit;
	if (changed && !lit)
	{
		client->saberOutTime = pm->cmd.serverTime;
	}
	else if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		client->saberOutTime = 0; // (he takes another weapon: the blade is gone at once)
	}
	if (!lit && (pm->ps->saberMove == LS_PUTAWAY || pm->ps->saberMove == LS_NONE) && !PM_SaberGoesIn())
	{
		pm->ps->saberMove = LS_READY;
	}
	if (lit ? !changed : !PM_SaberGoesIn())
	{
		return;
	}

	if (lit && pm->ps->weaponstate != WEAPON_RAISING)
	{
		if (PM_SaberWentOut() || pm->ps->weaponTime > 0 || pm->cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
		{
			return; // as SP: some blade was left, it only grows again. Or he strikes at once
		}
		if (npc || bg_spMoves)
		{
			pm->ps->weaponstate = WEAPON_RAISING;
			pm->ps->weaponTime = 250;
		}
	}

	// (at level 1 grip, grasp and lightning leave his arms free)
	const int* level = pm->ps->fd.forcePowerLevel;
	const int powers = 1 << FP_DRAIN | (level[FP_GRIP] > FORCE_LEVEL_1 ? 1 << FP_GRIP : 0)
		| (level[FP_GRASP] > FORCE_LEVEL_1 ? 1 << FP_GRASP : 0) | (level[FP_LIGHTNING] > FORCE_LEVEL_1 ? 1 << FP_LIGHTNING : 0);

	// (a push or pull is over with its clip, MP keeps his hand busy a little longer)
	const qboolean pushed = !lit && pm->ps->torsoTimer <= 0
		&& (pm->ps->forceHandExtend == HANDEXTEND_FORCEPUSH || pm->ps->forceHandExtend == HANDEXTEND_FORCEPULL) ? qtrue : qfalse;

	if (pm->ps->weapon != WP_SABER || pm->ps->saberInFlight || PM_ArmsHeld(powers)
		|| pm->ps->forceHandExtend != HANDEXTEND_NONE && pm->ps->forceHandExtend != HANDEXTEND_WEAPONREADY && !pushed)
	{
		return;
	}
	if (lit)
	{
		PM_SaberLightsUp();
	}
	else if (!(pm->ps->torsoTimer > 0 && BG_FullBodyTauntAnim(pm->ps->torsoAnim)))
	{
		PM_PutSaberAway();
	}
}
#endif

// (MP only) a new attack with a broken arm hurts now and then, one with the right arm more often
void PM_BrokenArmHurts(void)
{
	const int chance = pm->ps->brokenLimbs & 1 << BROKENLIMB_RARM ? 5 : pm->ps->brokenLimbs & 1 << BROKENLIMB_LARM ? 10 : 0;

	if (chance && !PM_irand_timesync(0, chance))
	{
		BG_AddPredictableEventToPlayerstate(EV_PAIN, PM_irand_timesync(1, 100), pm->ps);
	}
}

#ifdef _CGAME
saberInfo_t* BG_MySaber(int clientNum, int saberNum)
{
	//returns a pointer to the requested saberNum
	clientInfo_t* ci = NULL;
	if (clientNum < MAX_CLIENTS)
	{
		ci = &cgs.clientinfo[clientNum];
	}
	else
	{
		const centity_t* cent = &cg_entities[clientNum];
		if (cent->npcClient)
		{
			ci = cent->npcClient;
		}
	}
	if (ci
		&& ci->infoValid)
	{
		if (!ci->saber[saberNum].model[0])
		{
			//don't have sabers anymore!
			return NULL;
		}
		return &ci->saber[saberNum];
	}

	return NULL;
}
#else
saberInfo_t* BG_MySaber(int clientNum, int saberNum)
{
	//returns a pointer to the requested saberNum
	const gentity_t* cent = &g_entities[clientNum];
	if (cent->inuse && cent->client)
	{
		if (!cent->client->saber[saberNum].model[0])
		{
			//don't have saber anymore!
			return NULL;
		}
		return &cent->client->saber[saberNum];
	}

	return NULL;
}
#endif

// what is sent of a figure, in the server and in every client
const entityState_t* BG_StateOf(const int clientNum)
{
#ifdef _GAME
	return &g_entities[clientNum].s;
#else
	return &cg_entities[clientNum].currentState;
#endif
}

// the speed a script gave his upper body's clips (SET_ANIM_SPEED_UPPER_FORCED, SP ps.forceUpperAnimSpeed), 0: none
float BG_ScriptTorsoSpeed(const int clientNum)
{
#ifdef _GAME
	return g_entities[clientNum].client ? g_entities[clientNum].client->ps.userFloat2 : 0.0f;
#else
	return cg_entities[clientNum].currentState.userFloat2;
#endif
}

qboolean BG_SaberInPartialDamageMove(const playerState_t * ps, const int animSetIndex)
{
	if (ps == NULL)
	{
		return qfalse;
	}

	if (PM_SaberInnonblockableAttack(ps->torsoAnim) == qfalse)
	{
		return qfalse;
	}

	// Validate animSetIndex
	const int bgAnimsCount = (int)(sizeof(bgAllAnims) / sizeof(bgAllAnims[0]));

	if (animSetIndex < 0 || animSetIndex >= bgAnimsCount)
	{
		return qfalse;
	}

	if (MD_FourArmSpinAnim(ps->torsoAnim))
	{
		return ps->torsoAnim == BOTH_GRIEV4_SPIN ? qfalse : qtrue; // (2026-12-26) the loop hits all the time
	}

	if (bgAllAnims[animSetIndex].anims == NULL)
	{
		return qfalse;
	}

	const animation_t* anim = &bgAllAnims[animSetIndex].anims[ps->torsoAnim];

	if (anim->numFrames <= 0)
	{
		return qfalse;
	}

	// Compute animation length
	float anim_speed_factor = 1.0f;
	float attack_anim_length = 0.0f;

	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->torsoAnim, &anim_speed_factor, ps->userInt3, ps->PlayerEffectFlags);
	anim_speed_factor *= BG_ForceAnimMod(ps->fd.forcePowersActive, ps->torsoAnim);

	if (anim_speed_factor > 0.0f)
	{
		if (anim->numFrames < 2)
		{
			attack_anim_length = fabs(anim->frameLerp) * (1.0f / anim_speed_factor);
		}
		else
		{
			attack_anim_length = ((double)anim->numFrames - 1) * fabs(anim->frameLerp) * (1.0f / anim_speed_factor);
		}

		if (attack_anim_length > 1.0f)
		{
			attack_anim_length -= 1.0f;
		}
	}

	if (attack_anim_length <= 0.0f)
	{
		return qfalse;
	}

	const float time_remaining = (float)ps->torsoTimer;
	const float time_elapsed = attack_anim_length - time_remaining;
	float torso_anim_point = time_elapsed / attack_anim_length;

	// Clamp
	if (torso_anim_point < 0.0f)
	{
		torso_anim_point = 0.0f;
	}
	else if (torso_anim_point > 1.0f)
	{
		torso_anim_point = 1.0f;
	}

	// Partial damage windows
	switch (PM_StyleSaberAnimToBase(ps->torsoAnim, ps->fd.saberAnimLevel)) // a character's own saber anims count as the base anim
	{
	case BOTH_ATTACK_BACK:          return ((torso_anim_point < 0.30f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_A2_STABBACK1:         return ((torso_anim_point < 0.40f) || (torso_anim_point > 0.65f)) ? qtrue : qfalse;
	case BOTH_CROUCHATTACKBACK1:    return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.75f)) ? qtrue : qfalse;
	case BOTH_BUTTERFLY_LEFT:       return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_BUTTERFLY_RIGHT:      return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_BUTTERFLY_FL1:        return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_BUTTERFLY_FR1:        return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_FJSS_TR_BL:           return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_FJSS_TL_BR:           return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_FORCELEAP2_T__B_:
		if (MD_FourArmStyle(ps)) // (2026-12-26) General Grievous' own
		{
			return ((torso_anim_point < MD_LEAP_HIT_FROM) || (torso_anim_point > MD_LEAP_HIT_TO)) ? qtrue : qfalse;
		}
		return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.75f)) ? qtrue : qfalse;
	case BOTH_JUMPFLIPSTABDOWN:     return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_JUMPFLIPSLASHDOWN1:   return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_ROLL_STAB:            return ((torso_anim_point < 0.30f) || (torso_anim_point > 0.75f)) ? qtrue : qfalse;
	case BOTH_JUMPATTACK6:          return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_JUMPATTACK7:          return ((torso_anim_point < 0.35f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_SPINATTACK6:          return ((torso_anim_point < 0.35f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_SPINATTACK7:          return ((torso_anim_point < 0.45f) || (torso_anim_point > 0.85f)) ? qtrue : qfalse;
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK: return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_STABDOWN:             return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_STABDOWN_STAFF:       return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_STABDOWN_DUAL:        return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_STABDOWN_BACKHAND:    return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_SMASHDOWN_SINGLE:     return ((torso_anim_point < 0.10f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_SMASHDOWN_DUAL:       return ((torso_anim_point < 0.45f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_SMASHDOWN_STAFF:      return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_A6_SABERPROTECT:      return ((torso_anim_point < 0.30f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_A7_SOULCAL:           return ((torso_anim_point < 0.25f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_A1_SPECIAL:           return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_A2_SPECIAL:           return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_A3_SPECIAL:           return ((torso_anim_point < 0.20f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_FLIP_ATTACK7:         return ((torso_anim_point < 0.40f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_PULL_IMPALE_STAB:     return ((torso_anim_point < 0.40f) || (torso_anim_point > 0.70f)) ? qtrue : qfalse;
	case BOTH_PULL_IMPALE_SWING:    return ((torso_anim_point < 0.40f) || (torso_anim_point > 0.70f)) ? qtrue : qfalse;
	case BOTH_ALORA_SPIN_SLASH:     return ((torso_anim_point < 0.22f) || (torso_anim_point > 0.90f)) ? qtrue : qfalse;
	case BOTH_A6_FB:                return ((torso_anim_point < 0.45f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;
	case BOTH_A6_LR:                return ((torso_anim_point < 0.45f) || (torso_anim_point > 0.80f)) ? qtrue : qfalse;

	default:
		break;
	}

	return qfalse;
}