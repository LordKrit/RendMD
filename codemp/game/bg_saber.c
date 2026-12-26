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
extern qboolean PM_CanDoDualDoubleAttacks(void);
#ifndef _CGAME
extern void PM_NPCFatigue(playerState_t* ps, const int new_move);
#endif
extern int PM_SaberAttackChainAngle(const int move1, const int move2);
extern void PM_SaberFatigue(playerState_t* ps, const int new_move);
extern int PM_SaberLockLoseAnim(playerState_t* genemy, const saberLockResult_t result, const qboolean super_break);
extern int PM_SaberLockResultAnim(playerState_t* duelist, const qboolean super_break, const qboolean won);
extern int PM_SaberLockWinAnim(const saberLockResult_t result, const qboolean super_break);
extern void PM_SetJumped(const float height, const qboolean force);
saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean PM_Can_Do_Kill_Move(void);
int Next_Kill_Attack_Move_Check[MAX_GENTITIES]; // Next special move check. Indexed by entity number (NPCs too), so [MAX_CLIENTS] overflowed.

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
	{ "StfKickFwd2", BOTH_A7_KICK_F2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F2
	{ "StfKickBack", BOTH_A7_KICK_B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B
	{ "StfKickBack2", BOTH_A7_KICK_B2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B2
	{ "StfKickBack3", BOTH_A7_KICK_B3, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B3
	{ "StfKickRight", BOTH_A7_KICK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_R
	{ "StfslapRight", BOTH_A7_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_R
	{ "StfKickLeft", BOTH_A7_KICK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_L
	{ "StfslapLeft", BOTH_A7_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_L
	{ "StfKickSpin", BOTH_A7_KICK_S, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_S
	{ "StfKickBkFwd", BOTH_A7_KICK_BF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_BF
	{ "StfKickSplit", BOTH_A7_KICK_RL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_RL
	{ "StfKickFwdAir", BOTH_A7_KICK_F_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR
	{ "StfKickFwdAir2", BOTH_A7_KICK_F_AIR2, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR2
	{ "StfKickBackAir", BOTH_A7_KICK_B_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_B_AIR
	{ "StfKickRightAir", BOTH_A7_KICK_R_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_R_AIR
	{ "StfKickLeftAir", BOTH_A7_KICK_L_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_KICK_L_AIR

	{ "StabDown", BOTH_STABDOWN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_STABDOWN
	{ "StabDownStf", BOTH_STABDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_STAFF
	{ "StabDownDual", BOTH_STABDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },		// LS_STABDOWN_DUAL
	{ "StabDownbhd", BOTH_STABDOWN_BACKHAND, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_STABDOWN_BACKHAND

	{ "SmashDown", BOTH_SMASHDOWN_SINGLE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMASHDOWN_SINGLE
	{ "smashDownStf", BOTH_SMASHDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },	// LS_SMASHDOWN_STAFF
	{ "SmashDownDual", BOTH_SMASHDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },		// LS_SMASHDOWN_DUAL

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
	{ "StfsmackRight", BOTH_SMACK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SMACK_R
	{ "StfsmackLeft", BOTH_SMACK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SMACK_L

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

#define SABERLOCK_SKILL	2	// SP adds Q_irand(0, g_spskill) to every push; g_spskill defaults to 2 and MP has no skill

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

saberMoveName_t PM_SaberFlipOverAttackMove(void)
{
	vec3_t fwdAngles = { 0 }, jumpFwd = { 0 };

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	//see if we have an overridden (or cancelled) lunge move
	if (saber1
		&& saber1->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber1->jumpAtkFwdMove != LS_NONE)
		{
			return saber1->jumpAtkFwdMove;
		}
	}
	if (saber2
		&& saber2->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber2->jumpAtkFwdMove != LS_NONE)
		{
			return saber2->jumpAtkFwdMove;
		}
	}
	//no overrides, cancelled?
	if (saber1
		&& saber1->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	if (saber2
		&& saber2->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}

	if (!PM_Can_Do_Kill_Move())
	{
		return LS_NONE;
	}
	//just do it
	VectorCopy(pm->ps->viewangles, fwdAngles);
	fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
	AngleVectors(fwdAngles, jumpFwd, NULL, NULL);

	if (pm->ps->fd.saberAnimLevel == SS_FAST || pm->ps->fd.saberAnimLevel == SS_TAVION)
	{
		VectorScale(jumpFwd, 200, pm->ps->velocity); //was 50
	}
	else
	{
		VectorScale(jumpFwd, 150, pm->ps->velocity); //was 50
	}

	pm->ps->velocity[2] = 400;

	PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height

	PM_AddEvent(EV_JUMP);
	pm->ps->fd.forceJumpSound = 1;
	pm->cmd.upmove = 0;
	WP_ForcePowerDrain(pm->ps, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	if (pm->ps->fd.saberAnimLevel == SS_FAST || pm->ps->fd.saberAnimLevel == SS_TAVION)
	{
		return LS_A_FLIP_STAB;
	}
	return LS_A_FLIP_SLASH;
}

int PM_SaberBackflipAttackMove(void)
{
	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	//see if we have an overridden (or cancelled) lunge move
	if (saber1
		&& saber1->jumpAtkBackMove != LS_INVALID)
	{
		if (saber1->jumpAtkBackMove != LS_NONE)
		{
			return (saberMoveName_t)saber1->jumpAtkBackMove;
		}
	}
	if (saber2
		&& saber2->jumpAtkBackMove != LS_INVALID)
	{
		if (saber2->jumpAtkBackMove != LS_NONE)
		{
			return (saberMoveName_t)saber2->jumpAtkBackMove;
		}
	}
	//no overrides, cancelled?
	if (saber1
		&& saber1->jumpAtkBackMove == LS_NONE)
	{
		return LS_A_T2B;
	}
	if (saber2
		&& saber2->jumpAtkBackMove == LS_NONE)
	{
		return LS_A_T2B;
	}
	//just do it
	pm->cmd.upmove = 127;
	pm->ps->velocity[2] = 500;
	return LS_A_BACKFLIP_ATK;
}

saberMoveName_t PM_SaberLungeAttackMove(const qboolean noSpecials)
{
	vec3_t fwdAngles = { 0 }, jumpFwd = { 0 };

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	if (in_camera)
	{
		return LS_NONE; // don't do this in camera mode (as SP)
	}

	WP_ForcePowerDrain(pm->ps, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	//see if we have an overridden (or cancelled) lunge move
	if (saber1
		&& saber1->lungeAtkMove != LS_INVALID)
	{
		if (saber1->lungeAtkMove != LS_NONE)
		{
			return saber1->lungeAtkMove;
		}
	}
	if (saber2
		&& saber2->lungeAtkMove != LS_INVALID)
	{
		if (saber2->lungeAtkMove != LS_NONE)
		{
			return saber2->lungeAtkMove;
		}
	}
	//no overrides, cancelled?
	if (saber1
		&& saber1->lungeAtkMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	if (saber2
		&& saber2->lungeAtkMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	//just do it
	saber1 = BG_MySaber(pm->ps->clientNum, 0);

	if (pm->ps->fd.saberAnimLevel == SS_FAST)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
	}
	if (pm->ps->fd.saberAnimLevel == SS_MEDIUM)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
	}
	if (pm->ps->fd.saberAnimLevel == SS_STRONG)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		if (saber1 && saber1->type == SABER_SINGLE_YODA || saber1 && saber1->type == SABER_SINGLE_PALP)
		{
			return LS_A_JUMP_PALP_;
		}
		return LS_A_JUMP_T__B_;
	}
	if (pm->ps->fd.saberAnimLevel == SS_DESANN)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		if (saber1 && saber1->type == SABER_SINGLE_YODA || saber1 && saber1->type == SABER_SINGLE_PALP)
		{
			return LS_A_JUMP_PALP_;
		}
		return LS_A_JUMP_T__B_;
	}
	if ((pm->ps->fd.saberAnimLevel == SS_BLASTER)) // SS_BLASTER
	{
		return LS_SPINATTACK;
	}
	if (pm->ps->fd.saberAnimLevel == SS_TAVION)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);

		if (pm->ps->fd.forcePower < BLOCKPOINTS_KNOCKAWAY)
		{
			return LS_A_LUNGE;
		}
		else
		{
			return LS_PULL_ATTACK_STAB;
		}
	}
	if (pm->ps->fd.saberAnimLevel == SS_DUAL)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		if (saber1 && saber1->type == SABER_DUAL_GRIE)
		{
			return LS_GRIEVOUS_SPECIAL;
		}
		if (saber1 && saber1->type == SABER_DUAL_GRIE4)
		{
			return LS_SPINATTACK_GRIEV;
		}
		return LS_SPINATTACK_DUAL;
	}
	if (!noSpecials && pm->ps->fd.saberAnimLevel == SS_STAFF)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		return LS_SPINATTACK;
	}
	if (!noSpecials && pm->ps->fd.saberAnimLevel == SS_STAFF && saber1->numBlades < 2)
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
	}
	if (!noSpecials && (!saber2 || saber2->numBlades == 0))
	{
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
	}
	if (!noSpecials)
	{
		if (saber1 && saber1->type == SABER_DUAL_GRIE)
		{
			return LS_GRIEVOUS_SPECIAL;
		}
		if (saber1 && saber1->type == SABER_DUAL_GRIE4)
		{
			return LS_SPINATTACK_GRIEV;
		}
		return LS_SPINATTACK_DUAL;
	}
	return LS_A_T2B;
}

saberMoveName_t PM_SaberJumpForwardAttackMove(void)
{
	vec3_t fwdAngles = { 0 }, jumpFwd = { 0 };

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	//see if we have an overridden (or cancelled) lunge move
	if (saber1
		&& saber1->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber1->jumpAtkFwdMove != LS_NONE)
		{
			return saber1->jumpAtkFwdMove;
		}
	}
	if (saber2
		&& saber2->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber2->jumpAtkFwdMove != LS_NONE)
		{
			return saber2->jumpAtkFwdMove;
		}
	}
	//no overrides, cancelled?
	if (saber1
		&& saber1->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	if (saber2
		&& saber2->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	//just do it
	VectorCopy(pm->ps->viewangles, fwdAngles);
	fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
	AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
	VectorScale(jumpFwd, 300, pm->ps->velocity);
	pm->ps->velocity[2] = 280;
	PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height

	PM_AddEvent(EV_JUMP);
	pm->ps->fd.forceJumpSound = 1;
	pm->cmd.upmove = 0;
	saber1 = BG_MySaber(pm->ps->clientNum, 0);

	if (saber1 && saber1->type == SABER_SINGLE_YODA || saber1 && saber1->type == SABER_SINGLE_PALP)
	{
		return LS_A_JUMP_PALP_;
	}
	return LS_A_JUMP_T__B_;
}

saberMoveName_t PM_NPC_Force_Leap_Attack(void)
{
	vec3_t fwdAngles = { 0 }, jumpFwd = { 0 };

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	//see if we have an overridden (or cancelled) lunge move
	if (saber1
		&& saber1->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber1->jumpAtkFwdMove != LS_NONE)
		{
			return saber1->jumpAtkFwdMove;
		}
	}
	if (saber2
		&& saber2->jumpAtkFwdMove != LS_INVALID)
	{
		if (saber2->jumpAtkFwdMove != LS_NONE)
		{
			return saber2->jumpAtkFwdMove;
		}
	}
	//no overrides, cancelled?
	if (saber1
		&& saber1->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}
	if (saber2
		&& saber2->jumpAtkFwdMove == LS_NONE)
	{
		return LS_A_T2B; //LS_NONE;
	}

	if (pm->ps->fd.saberAnimLevel == SS_DUAL || pm->ps->fd.saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; //no jump just yet

		if (pm->ps->fd.saberAnimLevel == SS_STAFF)
		{
			if (PM_irand_timesync(0, 1))
			{
				return LS_JUMPATTACK_STAFF_LEFT;
			}
			return LS_JUMPATTACK_STAFF_RIGHT;
		}
		return LS_JUMPATTACK_DUAL;
	}
	else if (pm->ps->fd.saberAnimLevel == SS_FAST || pm->ps->fd.saberAnimLevel == SS_TAVION || pm->ps->fd.saberAnimLevel == SS_MEDIUM)
	{
		//just do it
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity); //was 50
		pm->ps->velocity[2] = 200;

		PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height

		PM_AddEvent(EV_JUMP);
		pm->ps->fd.forceJumpSound = 1;
		pm->cmd.upmove = 0;
		if (pm->ps->fd.saberAnimLevel == SS_MEDIUM)
		{
			return LS_A_FLIP_SLASH;
		}
		else
		{
			return LS_A_FLIP_STAB;
		}
	}
	else
	{
		//just do it
		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 180;
		PM_SetForceJumpZStart(pm->ps->origin[2]);//so we don't take damage if we land at same height

		PM_AddEvent(EV_JUMP);
		pm->ps->fd.forceJumpSound = 1;
		pm->cmd.upmove = 0;

		return LS_A_JUMP_T__B_;
	}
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

qboolean G_CheckEnemyPresence(const int dir, const float radius)
{
	//anyone in this dir?
	vec3_t angles = { 0 };
	vec3_t checkDir = { 0.0f };
	vec3_t interDir = { 0 };
	vec3_t tTo = { 0 };
	vec3_t tMins = { 0 }, tMaxs = { 0 };
	trace_t tr = { 0 };
	const float tSize = 12.0f;
	//sp uses a bbox ent list check, but.. that's not so easy/fast to
	//do in predicted code. So I'll just do a single box trace in the proper direction,
	//and take whatever is first hit.

	VectorSet(tMins, -tSize, -tSize, -tSize);
	VectorSet(tMaxs, tSize, tSize, tSize);

	VectorCopy(pm->ps->viewangles, angles);
	angles[PITCH] = 0.0f;

	switch (dir)
	{
	case DIR_RIGHT:
		AngleVectors(angles, NULL, checkDir, NULL);
		break;
	case DIR_LEFT:
		AngleVectors(angles, NULL, checkDir, NULL);
		VectorScale(checkDir, -1, checkDir);
		break;
	case DIR_FRONT:
		AngleVectors(angles, checkDir, NULL, NULL);
		break;
	case DIR_BACK:
		AngleVectors(angles, checkDir, NULL, NULL);
		VectorScale(checkDir, -1, checkDir);
		break;
	case DIR_LF:
		AngleVectors(angles, checkDir, interDir, NULL);
		VectorScale(interDir, -1, interDir);
		VectorAdd(checkDir, interDir, checkDir);
		VectorNormalize(checkDir);
		break;
	case DIR_LB:
		AngleVectors(angles, checkDir, interDir, NULL);
		VectorAdd(checkDir, interDir, checkDir);
		VectorNormalize(checkDir);
		VectorScale(checkDir, -1, checkDir);
		break;
	case DIR_RF:
		AngleVectors(angles, checkDir, interDir, NULL);
		VectorAdd(checkDir, interDir, checkDir);
		VectorNormalize(checkDir);
		break;
	case DIR_RB:
		AngleVectors(angles, checkDir, interDir, NULL);
		VectorScale(checkDir, -1, checkDir);
		VectorAdd(checkDir, interDir, checkDir);
		VectorNormalize(checkDir);
		break;
	default:;
	}

	VectorMA(pm->ps->origin, radius, checkDir, tTo);
	pm->trace(&tr, pm->ps->origin, tMins, tMaxs, tTo, pm->ps->clientNum, MASK_PLAYERSOLID);

	if (tr.fraction != 1.0f && tr.entityNum < ENTITYNUM_WORLD)
	{
		//let's see who we hit
		const bgEntity_t* bgEnt = PM_BGEntForNum(tr.entityNum);

		if (bgEnt &&
			(bgEnt->s.eType == ET_PLAYER || bgEnt->s.eType == ET_NPC))
		{
			//this guy can be considered an "enemy"... if he is on the same team, oh well. can't bg-check that (without a whole lot of hassle).
			return qtrue;
		}
	}

	//no one in the trace
	return qfalse;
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

// SP PM_SetSaberMove: drawing / putting away two sabers (BOTH_S1_S6 / BOTH_S6_S1)
static int PM_StyleDualDrawAnim(void)
{
	if (PM_SaberStyleActive())
	{
		const animFlags_t flags = PM_SaberStyleFlags();

		if (flags.isGalenMarek && PM_SaberStyleHasAnim(BOTH_S1_S6_GALEN))
		{
			return BOTH_S1_S6_GALEN;
		}
		if (flags.isGrievous && PM_SaberStyleHasAnim(BOTH_S1_S6_GRIEV))
		{
			return BOTH_S1_S6_GRIEV;
		}
		if (flags.isPalpatine && PM_SaberStyleHasAnim(BOTH_S1_S6_PAL))
		{
			return BOTH_S1_S6_PAL;
		}
		if (flags.isMaul && PM_SaberStyleHasAnim(BOTH_S1_S6_MAUL))
		{
			return BOTH_S1_S6_MAUL;
		}
	}
	return BOTH_S1_S6;
}

static int PM_StyleDualPutawayAnim(void)
{
	if (PM_SaberStyleActive())
	{
		const animFlags_t flags = PM_SaberStyleFlags();

		if (flags.isGalenMarek && PM_SaberStyleHasAnim(BOTH_S6_S1_GALEN))
		{
			return BOTH_S6_S1_GALEN;
		}
		if (flags.isPalpatine && PM_SaberStyleHasAnim(BOTH_S6_S1_PAL))
		{
			return BOTH_S6_S1_PAL;
		}
		if (flags.isMaul && PM_SaberStyleHasAnim(BOTH_S6_S1_MAUL))
		{
			return BOTH_S6_S1_MAUL;
		}
	}
	return BOTH_S6_S1;
}

static int PM_StyleStaffPutawayAnim(void)
{
	if (PM_SaberStyleActive())
	{
		const animFlags_t flags = PM_SaberStyleFlags();

		if (flags.isGalenMarek && PM_SaberStyleHasAnim(BOTH_S7_S1_GALEN))
		{
			return BOTH_S7_S1_GALEN;
		}
		if (flags.isMaul && PM_SaberStyleHasAnim(BOTH_S7_S1_MAUL))
		{
			return BOTH_S7_S1_MAUL;
		}
	}
	return BOTH_S7_S1;
}

// SP PM_SetSaberMove (g_SerenityJediEngineMode 0, its default): a saber holstered on the back is drawn over the
// shoulder, BOTH_S1_S7 or the character's own (DH 2026-12-15)
static int PM_StyleBackDrawAnim(void)
{
	if (PM_SaberStyleActive())
	{
		const animFlags_t flags = PM_SaberStyleFlags();

		if (flags.isGalenMarek && PM_SaberStyleHasAnim(BOTH_S1_S7_GALEN))
		{
			return BOTH_S1_S7_GALEN;
		}
		if (flags.isCalKestis && PM_SaberStyleHasAnim(BOTH_S1_S7_CAL))
		{
			return BOTH_S1_S7_CAL;
		}
		if (flags.isGrievous && PM_SaberStyleHasAnim(BOTH_S1_S7_GRIEV))
		{
			return BOTH_S1_S7_GRIEV;
		}
		if (flags.isMaul && PM_SaberStyleHasAnim(BOTH_S1_S7_MAUL))
		{
			return BOTH_S1_S7_MAUL;
		}
	}
	return BOTH_S1_S7;
}

// SP PM_ApplySaberAnimOverride: the character's own version of a saber move's anim (attacks, transitions, returns,
// parries, kicks...), plus SP's character katas (SP plays them as their own saber moves - LS_A1_SPECIAL_YODA,
// LS_A2_SPECIAL_ANAKIN, LS_DUAL_SPIN_PROTECT_GRIEVOUS - with the same move data as the moves they replace, so here
// they are those moves with the character's anim). PM_StyleSaberAnimToBase maps them all back for the saber move
// checks. Mace Windu's stab down is its own saber move here too, LS_STABDOWN_WINDU (PM_SingleSmashdownMove).
static int PM_ApplySaberAnimOverride(const int anim, const saberMoveName_t new_move)
{
	if (!PM_SaberStyleActive())
	{
		return anim;
	}

	const animFlags_t flags = PM_SaberStyleFlags();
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
	else if (new_move == LS_A5_SPECIAL && flags.isAnakin && PM_SaberStyleHasAnim(BOTH_A4_SPECIAL_ANI))
	{
		styled = BOTH_A4_SPECIAL_ANI; // (2026-12-15) his old yellow kata is his Desann-style special, as SP
	}
	else if (new_move == LS_A5_SPECIAL && flags.isVader && PM_SaberStyleHasAnim(BOTH_A4_SPECIAL_VADER))
	{
		// (2026-12-20) Darth Vader's fourth kata is his Desann-style special, as SP: his styles are fast, medium, strong
		// and Desann, and his fast / medium / strong katas are his style's own BOTH_A1 / A2 / A3_SPECIAL already
		styled = BOTH_A4_SPECIAL_VADER;
	}
	else if (new_move == LS_A5_SPECIAL && BG_StyledAnimIsOwn(pm->animations, BOTH_A3_SPECIAL))
	{
		// (2026-12-20: Dooku's new katas played in SP but not in MP) SP plays the Desann-style kata as
		// LS_A3_SPECIAL (SP PM_KataAnimationStyle), so a style with its own strong kata plays that one there (Count
		// Dooku's BOTH_A3_SPECIAL_DOOKU...); MP's own Desann special (BOTH_A5_SPECIAL) stays for the others
		styled = BOTH_A3_SPECIAL;
	}
	else if (new_move == LS_A4_SPECIAL && !flags.isObiWanEP3 && BG_StyledAnimIsOwn(pm->animations, BOTH_A1_SPECIAL))
	{
		// (2026-12-20) the same for the Tavion-style kata: SP's LS_A1_SPECIAL, a style's own fast kata (Dooku's
		// BOTH_A1_SPECIAL_DOOKU...). Obi-Wan EP3 keeps his own Tavion special (his style's BOTH_A4_SPECIAL, as SP)
		styled = BOTH_A1_SPECIAL;
	}
	else if (new_move == LS_DUAL_SPIN_PROTECT && flags.isGrievous)
	{
		styled = BOTH_A6_SABERPROTECT_GRIEV;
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

// SP holds the saber-pull pose for as long as the thrown saber is in the air: the upper body always (PM_WeaponLightsaber,
// PM_TorsoAnimLightsaber), the legs of a figure that stands still too (PM_Footsteps) - unless a second saber is still in
// its hand. MP held it only on the upper body and only while the throw button was down: once the button was let go the
// figure stood in its plain stance for the rest of the flight.
qboolean PM_ThrownSaberInAir(void)
{
	return pm->ps->weapon == WP_SABER && pm->ps->saberInFlight && pm->ps->saberEntityNum
		&& (pm->ps->fd.saberAnimLevel != SS_DUAL || pm->ps->saberHolstered) ? qtrue : qfalse;
}

// The pull pose: a figure's own (Maul, Galen, Vader, Yoda - the style swap of BOTH_SABERPULL) comes first, as in SP;
// MP's pose for a staff only where the figure has none of its own (it hid Maul's and Galen's, both staff figures)
int PM_ThrownSaberAnim(void)
{
	if ((pm->ps->fd.saberAnimLevel == SS_STAFF || (pm->ps->fd.saberAnimLevel == SS_BLASTER && pm->ps->forceHandExtend == HANDEXTEND_SABERPULL))
		&& BG_StyleAnim(pm->ps->animStyle, pm->animations, BOTH_SABERPULL) == BOTH_SABERPULL)
	{
		return BOTH_SABERPULL_ALT;
	}
	return BOTH_SABERPULL;
}

void PM_SaberFakeFlagUpdate(int new_move);
void PM_SaberPerfectBlockUpdate(int new_move);

void PM_SetSaberMove(saberMoveName_t new_move)
{
	unsigned int setflags = saberMoveData[new_move].animSetFlags;
	int anim = saberMoveData[new_move].animToUse;
	int parts = SETANIM_TORSO;

	const saberInfo_t* saber1 = BG_MySaber(pm->ps->clientNum, 0);
	const saberInfo_t* saber2 = BG_MySaber(pm->ps->clientNum, 1);

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	// SP: holding block shows the blocking poses (walking or standing); while the legs run / sprint the torso
	// follows the legs instead (SP PM_TorsoAnimLightsaber), so not then
	const qboolean is_walking_and_blocking = (is_holding_block_button && (pm->cmd.buttons & BUTTON_WALKING || !PM_RunningAnim(pm->ps->legsAnim))) ? qtrue : qfalse;

	if (new_move == LS_READY || new_move == LS_A_FLIP_STAB || new_move == LS_A_FLIP_SLASH)
	{
		//finished with a kata (or in a special move) reset attack counter
		pm->ps->saberAttackChainCount = MISHAPLEVEL_NONE;
	}
	else if (PM_SaberInAttack(new_move))
	{
		//continuing with a kata, increment attack counter
		pm->ps->saberAttackChainCount++;

#ifdef _CGAME
		{
#else
		if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT) //npc
		{
			if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
			{
				pm->ps->saberFatigueChainCount++;
			}
		}
		else
		{
#endif
			// 2026-11-10 (as SP): every swing adds fatigue (was every 2nd swing for players)
			if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
			{
				pm->ps->saberFatigueChainCount++;
			}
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
#ifndef _CGAME
	}

	// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): saber NPCs and bots remember the human player's swing directions
	if (PM_SaberInAttack(new_move) && new_move != pm->ps->saberMove && pm->ps->clientNum < MAX_CLIENTS)
	{
		WP_SaberAIAdaptRecord(pm->ps->clientNum, new_move);
#endif
	}

	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_OVERLOAD)
	{
		//for the sake of being able to send the value over the net within a reasonable bit count
		pm->ps->saberFatigueChainCount = MISHAPLEVEL_MAX;
	}

	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
	{
		pm->ps->userInt3 |= 1 << FLAG_ATTACKFATIGUE;
	}
	else
	{
		pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
	}

	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_LIGHT)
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

	if (pm->ps->fd.blockPoints < BLOCKPOINTS_HALF)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->fd.blockPoints > BLOCKPOINTS_HALF)
	{
		//CANCEL THE BLOCK DRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}

	if (pm->ps->fd.forcePower < BLOCKPOINTS_HALF)
	{
		pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
	}
	else if (pm->ps->fd.forcePower > BLOCKPOINTS_HALF)
	{
		//CANCEL THE BLOCK DRAINED FLAG
		pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
	}

	if (new_move == LS_DRAW || new_move == LS_DRAW2 || new_move == LS_DRAW3)
	{
		if (pm->ps->fd.saberAnimLevel == SS_BLASTER)
		{
			anim = BOTH_STAND1TO2; // SS_BLASTER: draw anim placeholder
		}
		else if (saber1 && !saber2 && BG_SaberHolsterOnLeftHip(saber1) && saber1->drawAnim == -1)
		{
			// SP: one saber on the left hip keeps the plain draw (the character's own). 2026-12-16
		}
		else if (saber1 && saber2 && BG_SaberHolsterOnLeftHip(saber1) && BG_SaberHolsterOnHip(saber2)
			&& !(saber1->stylesForbidden & 1 << SS_DUAL) && !(saber2->stylesForbidden & 1 << SS_DUAL))
		{
			anim = PM_StyleDualDrawAnim(); // SP: two sabers on the hips are drawn together (BOTH_S1_S6), 2026-12-15
		}
		else if (saber1
			&& saber1->drawAnim != -1)
		{
			anim = saber1->drawAnim;
		}
		else if (saber2
			&& saber2->drawAnim != -1)
		{
			anim = saber2->drawAnim;
		}
		else if (saber1 && BG_SaberHolsterOnBack(saber1))
		{
			anim = PM_StyleBackDrawAnim(); // SP: holstered on the back, drawn over the shoulder (2026-12-15)
		}
		else if (PM_SaberStyleActive() && PM_SaberStyleFlags().isMaul)
		{
			anim = PM_StyleBackDrawAnim(); // SP DarthMaulHolster: Maul draws over the shoulder whatever he carries, 2026-12-16
		}
		else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
		{
			if (saber1 && (saber1->type == SABER_SINGLE_BACKHAND
				|| saber1->type == SABER_SINGLE_ASBACKHAND))
			{
				anim = BOTH_SABER_BACKHAND_IGNITION;
			}
			else // 2026-11-10 (audit): the "else if (saber1 && saber1->type == SABER_STAFF_MAUL)" branch here was the same code; merged
			{
				// SP (g_SerenityJediEngineMode 0, its default): over the shoulder, BOTH_S1_S7 or the character's own
				// (was mode 2's BOTH_S1_S7_AMD). 2026-12-16
				anim = PM_StyleBackDrawAnim();
			}
		}
		else if (pm->ps->fd.saberAnimLevel == SS_DUAL)
		{
			if (PM_SaberStyleActive() && PM_SaberStyleFlags().isGrievous)
			{
				anim = PM_StyleDualDrawAnim(); // SP: the character's own draw
			}
			else if (saber1 && saber1->type == SABER_DUAL_GRIE || saber1 && saber1->type == SABER_DUAL_GRIE4)
			{
				anim = BOTH_GRIEVOUS_SABERON;
			}
			else
			{
				anim = PM_StyleDualDrawAnim();
			}
		}
	}
	else if (new_move == LS_PUTAWAY)
	{
		if (pm->ps->fd.saberAnimLevel == SS_BLASTER)
		{
			anim = BOTH_STAND2TO1; // SS_BLASTER: put-away anim placeholder
		}
		else if (saber1 && !saber2 && BG_SaberHolsterOnLeftHip(saber1) && saber1->putawayAnim == -1)
		{
			// SP: one saber on the left hip keeps the plain put-away (the character's own). 2026-12-16
		}
		else if (saber1 && saber2 && BG_SaberHolsterOnLeftHip(saber1) && BG_SaberHolsterOnHip(saber2)
			&& !(saber1->stylesForbidden & 1 << SS_DUAL) && !(saber2->stylesForbidden & 1 << SS_DUAL)
			&& pm->ps->saberHolstered == 0)
		{
			anim = PM_StyleDualPutawayAnim(); // SP: two lit sabers go back to the hips together (BOTH_S6_S1), 2026-12-16
		}
		else if (saber1
			&& saber1->putawayAnim != -1)
		{
			anim = saber1->putawayAnim;
		}
		else if (saber2
			&& saber2->putawayAnim != -1)
		{
			anim = saber2->putawayAnim;
		}
		else if (saber1 && BG_SaberHolsterOnBack(saber1)
			|| PM_SaberStyleActive() && PM_SaberStyleFlags().isMaul)
		{
			// SP: back over the shoulder to the back, and Maul's (DarthMaulHolster) whatever he carries. 2026-12-16
			anim = PM_StyleStaffPutawayAnim();
		}
		else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
		{
			anim = PM_StyleStaffPutawayAnim();
		}
		else if (pm->ps->fd.saberAnimLevel == SS_DUAL)
		{
			if (saber1 && saber1->type == SABER_DUAL_GRIE || saber1 && saber1->type == SABER_DUAL_GRIE4)
			{
				anim = BOTH_GRIEVOUS_SABERON;
			}
			else
			{
				anim = PM_StyleDualPutawayAnim();
			}
		}
		// SP: with the legs in a saber stance the put-away plays on the whole body (the legs step too); with the torso
		// in a run only the move is set, the run stays on it. 2026-12-16
		if (PM_SaberStanceAnim(pm->ps->legsAnim) && BG_UnstyleAnim(pm->ps->legsAnim) != BOTH_STAND1)
		{
			parts = SETANIM_BOTH;
		}
		else if (PM_RunningAnim(pm->ps->torsoAnim))
		{
			pm->ps->saberMove = new_move;
			return;
		}
	}
	//different styles use different animations for the DFA move.
	else if (new_move == LS_A_JUMP_T__B_ && pm->ps->fd.saberAnimLevel == SS_DESANN)
	{
		anim = PM_irand_timesync(BOTH_FJSS_TR_BL, BOTH_FJSS_TL_BR);
	}
	else if (new_move == LS_A_JUMP_T__B_ && pm->ps->fd.saberAnimLevel == SS_BLASTER) // SS_BLASTER
	{
		// SS_BLASTER (Jace 2026-10-31): the flip-over stab (BOTH_JUMPFLIPSTABDOWN) as its jump attack, launched as
		// PM_SaberFlipOverAttackMove launches LS_A_FLIP_STAB: up as well as forward. Setting only the forward velocity
		// wiped the jump attack's upward one, so he dropped straight back down and stabbed the floor
		vec3_t fwdAngles = { 0 }, jumpFwd = { 0 };

		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, NULL, NULL);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 400;
		PM_SetForceJumpZStart(pm->ps->origin[2]); //so we don't take damage if we land at same height
		pm->cmd.upmove = 0;
		PM_AddEvent(EV_JUMP);
		anim = BOTH_JUMPFLIPSTABDOWN;
	}
	else if (pm->ps->fd.saberAnimLevel == SS_BLASTER && new_move >= LS_V1_BR && new_move < LS_REFLECT_LL)
	{
		// SS_BLASTER: knockaways, parries, broken parries and reflects use the SS_DUAL set
		anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_);
	}
	else if (pm->ps->fd.saberAnimLevel == SS_BLASTER
		&& !PM_SaberInIdle(new_move) && !PM_SaberInParry(new_move) && !PM_SaberInKnockaway(new_move)
		&& !PM_SaberInBrokenParry(new_move) && !PM_SaberInReflect(new_move) && !PM_SaberInSpecial(new_move))
	{
		// SS_BLASTER: the SS_DESANN anims, except the top-to-bottom attack, which uses the staff one
		anim += (SS_DESANN - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		if (anim == BOTH_A4_T__B_)
		{
			anim = BOTH_PULL_IMPALE_STAB;
		}
	}
	else if (pm->ps->fd.saberAnimLevel == SS_STAFF && new_move >= LS_S_TL2BR && new_move < LS_REFLECT_LL)
	{
		//staff has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P7_S7_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->fd.saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (pm->ps->fd.saberAnimLevel == SS_DUAL && new_move >= LS_S_TL2BR && new_move < LS_REFLECT_LL)
	{
		//akimbo has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else if ((new_move == LS_A_R2L || new_move == LS_S_R2L
			|| new_move == LS_A_L2R || new_move == LS_S_L2R)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(DIR_RIGHT, 150.0f)
			&& G_CheckEnemyPresence(DIR_LEFT, 150.0f))
		{
			//enemy both on left and right
			new_move = LS_DUAL_LR;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.rightmove = 0;
		}
		else if ((new_move == LS_A_T2B || new_move == LS_S_T2B
			|| new_move == LS_A_BACK || new_move == LS_A_BACK_CR)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(DIR_FRONT, 150.0f)
			&& G_CheckEnemyPresence(DIR_BACK, 150.0f))
		{
			//enemy both in front and back
			new_move = LS_DUAL_FB;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.forwardmove = 0;
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->fd.saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (pm->ps->fd.saberAnimLevel > FORCE_LEVEL_1 &&
		!PM_SaberInIdle(new_move) && !PM_SaberInParry(new_move) && !PM_SaberInKnockaway(new_move) && !
		PM_SaberInBrokenParry(new_move) && !PM_SaberInReflect(new_move) && !PM_SaberInSpecial(new_move))
	{
		//readies, parries and reflections have only 1 level
		anim += (pm->ps->fd.saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
	}
	else if (new_move == LS_KICK_F_AIR
		|| new_move == LS_KICK_F_AIR2
		|| new_move == LS_KICK_B_AIR
		|| new_move == LS_KICK_R_AIR
		|| new_move == LS_KICK_L_AIR)
	{
		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			PM_SetJumped(200, qtrue);
		}
	}

	/*==========================================================
		ANIM RESTART LOGIC
	==========================================================*/

	if ((pm->ps->torsoAnim == anim || pm->ps->legsAnim == anim) &&
		new_move > LS_PUTAWAY)
	{
		setflags |= SETANIM_FLAG_RESTART;
	}

	if (!pm->ps->m_iVehicleNum && PM_SaberInSpecial(new_move))
	{
		setflags |= SETANIM_FLAG_OVERRIDE;
	}

	/*==========================================================
		SABER STAND / IDLE / SLOPE HANDLING
	==========================================================*/

	if (PM_InSaberStandAnim(anim) || BG_UnstyleAnim(anim) == BOTH_STAND1)
	{
		// SP (AMD mode) LS_READY torso (batch 3, 2026-11-02): SP PM_SetSaberMove's ready switch + PM_TorsoAnimLightsaber.
		// The torso plays the legs' anim while they walk (not while holding block), run / sprint, jump, land, cartwheel,
		// flip, or crouch with the saber; otherwise the ready pose (ducked: the ready crouch), or the blocking pose while
		// holding block. MP showed the ready pose while walking (WALK1 / WALKBACK1 / WALKBACK2) and the legs' anim on
		// every other legs anim (turns, pains...).
		const int legs_anim = pm->ps->legsAnim;
		const int legs_base = BG_UnstyleAnim(legs_anim);

		if (!PM_InSlopeAnim(legs_anim)
			&& (PM_WalkingAnim(legs_anim) && !is_holding_block_button
				|| PM_RunningAnim(legs_anim)
				|| PM_JumpingAnim(legs_anim)
				|| PM_LandingAnim(legs_anim)
				|| PM_InCartwheel(legs_anim)
				|| PM_FlippingAnim(legs_anim)
				|| legs_base == BOTH_SABERSINGLECROUCH
				|| legs_base == BOTH_SABERDUALCROUCH
				|| legs_base == BOTH_SABERSTAFFCROUCH))
		{
			anim = legs_anim;
		}
		else if (is_walking_and_blocking == qtrue)
		{
			if (pm->ps->fd.saberAnimLevel == SS_DUAL)
			{
				anim = PM_BlockingPoseForsaber_anim_levelDual();
			}
			else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
			{
				anim = PM_BlockingPoseForsaber_anim_levelStaff();
			}
			else
			{
				anim = PM_BlockingPoseForsaber_anim_levelSingle();
			}
		}
		else if (pm->ps->pm_flags & PMF_DUCKED)
		{
			anim = PM_ReadyPoseForSaberAnimLevelDucked();
		}
		else
		{
			anim = PM_IdlePoseForsaber_anim_level();
		}

		parts = SETANIM_TORSO;
	}

	if (!pm->ps->m_iVehicleNum)
	{
		//if not riding a vehicle
		if (new_move == LS_JUMPATTACK_ARIAL_RIGHT ||
			new_move == LS_JUMPATTACK_ARIAL_LEFT)
		{
			//force only on legs
			parts = SETANIM_LEGS;
		}
		else if (new_move == LS_A_LUNGE
			|| new_move == LS_A_JUMP_T__B_
			|| new_move == LS_A_JUMP_PALP_
			|| new_move == LS_A_BACKSTAB
			|| new_move == LS_A_BACKSTAB_B
			|| new_move == LS_A_BACK
			|| new_move == LS_A_BACK_CR
			|| new_move == LS_ROLL_STAB
			|| new_move == LS_A_FLIP_STAB
			|| new_move == LS_A_FLIP_SLASH
			|| new_move == LS_JUMPATTACK_DUAL
			|| new_move == LS_GRIEVOUS_LUNGE
			|| new_move == LS_JUMPATTACK_CART_LEFT
			|| new_move == LS_JUMPATTACK_CART_RIGHT
			|| new_move == LS_JUMPATTACK_STAFF_LEFT
			|| new_move == LS_JUMPATTACK_STAFF_RIGHT
			|| new_move == LS_BUTTERFLY_LEFT
			|| new_move == LS_BUTTERFLY_RIGHT
			|| new_move == LS_A_BACKFLIP_ATK
			|| new_move == LS_STABDOWN
			|| new_move == LS_STABDOWN_BACKHAND
			|| new_move == LS_STABDOWN_STAFF
			|| new_move == LS_STABDOWN_DUAL
			|| new_move == LS_SMASHDOWN_SINGLE
			|| new_move == LS_STABDOWN_WINDU
			|| new_move == LS_SMASHDOWN_STAFF
			|| new_move == LS_SMASHDOWN_DUAL
			|| new_move == LS_DUAL_SPIN_PROTECT
			|| new_move == LS_DUAL_SPIN_PROTECT_GRIE
			|| new_move == LS_STAFF_SOULCAL
			|| new_move == LS_YODA_SPECIAL
			|| new_move == LS_A1_SPECIAL
			|| new_move == LS_A2_SPECIAL
			|| new_move == LS_A3_SPECIAL
			|| new_move == LS_A4_SPECIAL
			|| new_move == LS_A5_SPECIAL
			|| new_move == LS_GRIEVOUS_SPECIAL
			|| new_move == LS_UPSIDE_DOWN_ATTACK
			|| new_move == LS_PULL_ATTACK_STAB
			|| new_move == LS_PULL_ATTACK_SWING
			|| PM_SaberInBrokenParry(new_move)
			|| PM_KickMove(new_move))
		{
			parts = SETANIM_BOTH;
		}
		else if (PM_SpinningSaberAnim(anim))
		{
			//spins must be played on entire body
			parts = SETANIM_BOTH;
		}
		//coming out of a spin, force full body setting
		else if (PM_SpinningSaberAnim(pm->ps->legsAnim))
		{
			//spins must be played on entire body
			parts = SETANIM_BOTH;
			pm->ps->legsTimer = pm->ps->torsoTimer = 0;
		}
		else if (!pm->cmd.forwardmove && !pm->cmd.rightmove && !pm->cmd.upmove && !(pm->ps->pm_flags & PMF_DUCKED) ||
			is_walking_and_blocking)
		{
			//not trying to run, duck or jump
			if (is_walking_and_blocking
				&& !PM_SaberInParry(new_move)
				&& !PM_SaberInKnockaway(new_move)
				&& !PM_SaberInBrokenParry(new_move)
				&& !PM_SaberInReflect(new_move)
				&& !PM_SaberInSpecial(new_move))
			{
				parts = SETANIM_TORSO;
				if (pm->ps->fd.saberAnimLevel == SS_DUAL)
				{
					anim = PM_BlockingPoseForsaber_anim_levelDual();
				}
				else if (pm->ps->fd.saberAnimLevel == SS_STAFF)
				{
					anim = PM_BlockingPoseForsaber_anim_levelStaff();
				}
				else
				{
					anim = PM_BlockingPoseForsaber_anim_levelSingle();
				}
			}
			else if (!PM_FlippingAnim(pm->ps->legsAnim)
				&& !BG_InRoll(pm->ps, pm->ps->legsAnim)
				&& !PM_InKnockDown(pm->ps)
				&& !PM_JumpingAnim(pm->ps->legsAnim)
				&& !PM_PainAnim(pm->ps->legsAnim)
				&& !PM_InSpecialJump(pm->ps->legsAnim)
				&& !PM_InSlopeAnim(pm->ps->legsAnim)
				&& pm->ps->groundEntityNum != ENTITYNUM_NONE
				&& !(pm->ps->pm_flags & PMF_DUCKED)
				&& new_move != LS_PUTAWAY)
			{
				parts = SETANIM_BOTH;
			}
			else if ((new_move == LS_SPINATTACK_DUAL || new_move == LS_SPINATTACK || new_move == LS_SPINATTACK_GRIEV || new_move == LS_GRIEVOUS_SPECIAL))
			{
				if (pm->ps->pm_flags & PMF_DUCKED)
				{
					parts = SETANIM_BOTH;
				}
				else
				{
					parts = SETANIM_TORSO;
				}
			}
		}

		// SP: the character's own version of the move's anim, set before the anim is played
		anim = PM_ApplySaberAnimOverride(anim, new_move);

		PM_SetAnim(parts, anim, setflags);

		if (parts != SETANIM_LEGS &&
			(pm->ps->legsAnim == BOTH_ARIAL_LEFT ||
				pm->ps->legsAnim == BOTH_ARIAL_RIGHT))
		{
			if (pm->ps->legsTimer > pm->ps->torsoTimer)
			{
				pm->ps->legsTimer = pm->ps->torsoTimer;
			}
		}
	}

	if (pm->ps->torsoAnim == anim)
	{
		//successfully changed anims
		if (pm->ps->weapon == WP_SABER && !BG_SabersOff(pm->ps))
		{
#ifdef _CGAME
			{
#else
			if (g_entities[pm->ps->clientNum].r.svFlags & SVF_BOT)
			{
				PM_NPCFatigue(pm->ps, new_move); //drainblockpoints low cost
			}
			else
			{
#endif
				PM_SaberFatigue(pm->ps, new_move); //drain blockpoints low cost
			}

			//update the flag
			PM_SaberFakeFlagUpdate(new_move);

			PM_SaberPerfectBlockUpdate(new_move);

			if (!PM_SaberInBounce(new_move) && !PM_SaberInReturn(new_move))
			{
				//switched away from a slow bounce move, remove the flags.
				pm->ps->userInt3 &= ~(1 << FLAG_SLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_OLDSLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_PARRIED);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKING);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKED);
				//cancel out Mblock flag
				pm->ps->userInt3 &= ~(1 << FLAG_MBLOCKBOUNCE);
			}

			if (PM_SaberInAttack(new_move) && pm->ps->saberFatigueChainCount < MISHAPLEVEL_THIRTEEN)
			{
				pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
			}

			if (!PM_SaberInParry(new_move))
			{//cancel out pre-block flag
				pm->ps->userInt3 &= ~(1 << FLAG_PREBLOCK);
			}

			if (PM_SaberInAttack(new_move) || PM_SaberInSpecialAttack(anim))
			{
				if (pm->ps->saberMove != new_move)
				{
					//wasn't playing that attack before
					if (new_move != LS_KICK_F
						&& new_move != LS_KICK_F2
						&& new_move != LS_KICK_B
						&& new_move != LS_KICK_B2
						&& new_move != LS_KICK_B3
						&& new_move != LS_KICK_R
						&& new_move != LS_SLAP_R
						&& new_move != LS_KICK_L
						&& new_move != LS_SLAP_L
						&& new_move != LS_KICK_F_AIR
						&& new_move != LS_KICK_F_AIR2
						&& new_move != LS_KICK_B_AIR
						&& new_move != LS_KICK_R_AIR
						&& new_move != LS_KICK_L_AIR)
					{
						PM_AddEvent(EV_SABER_ATTACK);
					}

					if (pm->ps->brokenLimbs)
					{
						//randomly make pain sounds with a broken arm because we are suffering.
						int i_factor = -1;

						if (pm->ps->brokenLimbs & 1 << BROKENLIMB_RARM)
						{
							//You're using it more. So it hurts more.
							i_factor = 5;
						}
						else if (pm->ps->brokenLimbs & 1 << BROKENLIMB_LARM)
						{
							i_factor = 10;
						}

						if (i_factor != -1)
						{
							if (!PM_irand_timesync(0, i_factor))
							{
								BG_AddPredictableEventToPlayerstate(EV_PAIN, PM_irand_timesync(1, 100), pm->ps);
							}
						}
					}
				}
				else if (setflags & SETANIM_FLAG_RESTART && PM_SaberInSpecialAttack(anim))
				{
					//sigh, if restarted a special, then set the weaponTime *again*
					if (!PM_InCartwheel(pm->ps->torsoAnim))
					{
						//can still attack during a cartwheel/arial
						pm->ps->weaponTime = pm->ps->torsoTimer; //so we know our weapon is busy
					}
				}
			}
			else if (PM_SaberInStart(new_move))
			{//don't damage on the first few frames of a start anim because it may pop from one position to some drastically different one, killing the enemy without hitting them.
				int damageDelay = 150;
				if (pm->ps->torsoTimer < damageDelay)
				{
					damageDelay = pm->ps->torsoTimer;
				}
			}
		}

		if (PM_SaberInSpecial(new_move) &&
			pm->ps->weaponTime < pm->ps->torsoTimer)
		{ //rww 01-02-03 - I think this will solve the issue of special attacks being interruptable, hopefully without side effects
			pm->ps->weaponTime = pm->ps->torsoTimer;
		}

		pm->ps->saberMove = new_move;
		pm->ps->saberBlocking = saberMoveData[new_move].blocking;

		if (pm->ps->clientNum == 0)
		{
			if (pm->ps->saberBlocked >= BLOCKED_UPPER_RIGHT_PROJ && pm->ps->saberBlocked <= BLOCKED_TOP_PROJ
				&& new_move >= LS_REFLECT_UP && new_move <= LS_REFLECT_LL)
			{
				//don't clear it when blocking projectiles
			}
			else
			{
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
		}
		else if (pm->ps->saberBlocked <= BLOCKED_ATK_BOUNCE ||
			!BG_SabersOff(pm->ps) ||
			(new_move < LS_PARRY_UR || new_move > LS_REFLECT_LL))
		{
			//NPCs only clear blocked if not blocking?
			pm->ps->saberBlocked = BLOCKED_NONE;
		}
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

qboolean PM_DoKick(void)
{
	//perform a kick.
	int kick_move = -1;

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS) ? qtrue : qfalse;

	if (!PM_KickingAnim(pm->ps->torsoAnim) &&
		!PM_KickingAnim(pm->ps->legsAnim) &&
		!BG_InRoll(pm->ps, pm->ps->legsAnim) &&
		pm->ps->weaponTime <= 0 &&
		pm->ps->communicatingflags & 1 << CF_KICKING)
	{
		//player kicks
		kick_move = PM_CheckKick();
	}

	if (kick_move != -1)
	{
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			//if in air, convert kick to an in-air kick
			const float g_dist = PM_GroundDistance();
			//also looks wrong to transition from a non-complete flip anim...
			if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsTimer <= 0) &&
				g_dist > 64.0f && //strict minimum
				g_dist > -pm->ps->velocity[2] - 64.0f)
				//make sure we are high to ground relative to downward velocity as well
			{
				switch (kick_move)
				{
				case LS_KICK_F:
					kick_move = LS_KICK_F_AIR;
					break;
				case LS_KICK_F2:
					kick_move = LS_KICK_F_AIR2;
					break;
				case LS_KICK_B:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B2:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B3:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_SLAP_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SMACK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_KICK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SLAP_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_SMACK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_KICK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				default: //oh well, can't do any other kick move while in-air
					kick_move = -1;
					break;
				}
			}
			else
			{
				//leave it as a normal kick unless we're too high up
				if (g_dist > 128.0f || pm->ps->velocity[2] >= 0)
				{
					//off ground, but too close to ground
					kick_move = -1;
				}
			}
		}

		if (kick_move != -1 && BG_EnoughForcePowerForMove(FATIGUE_SABERATTACK, isPlayer))
		{
			PM_SetSaberMove(kick_move);
			return qtrue;
		}
	}

	return qfalse;
}

qboolean PM_DoSlap(void)
{
	//perform a kick.
	int kick_move = -1;

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS) ? qtrue : qfalse;

	if (!PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInKnockaway(pm->ps->saberMove)
		&& !PM_SaberInBrokenParry(pm->ps->saberMove)
		&& !PM_KickMove(pm->ps->saberMove)
		&& !PM_KickingAnim(pm->ps->torsoAnim)
		&& !PM_KickingAnim(pm->ps->legsAnim)
		&& !BG_InRoll(pm->ps, pm->ps->legsAnim)
		&& !PM_InKnockDown(pm->ps)
		&& pm->ps->communicatingflags & 1 << CF_KICKING) //not already in a kick
	{
		//player kicks
		kick_move = PM_MeleeMoveForConditions();
	}

	if (kick_move != -1)
	{
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
		{
			//if in air, convert kick to an in-air kick
			const float g_dist = PM_GroundDistance();
			//also looks wrong to transition from a non-complete flip anim...
			if ((!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsTimer <= 0) &&
				g_dist > 64.0f && //strict minimum
				g_dist > -pm->ps->velocity[2] - 64.0f)
				//make sure we are high to ground relative to downward velocity as well
			{
				switch (kick_move)
				{
				case LS_KICK_F:
					kick_move = LS_KICK_F_AIR;
					break;
				case LS_KICK_F2:
					kick_move = LS_KICK_F_AIR2;
					break;
				case LS_KICK_B:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B2:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_KICK_B3:
					kick_move = LS_KICK_B_AIR;
					break;
				case LS_SLAP_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SMACK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_KICK_R:
					kick_move = LS_KICK_R_AIR;
					break;
				case LS_SLAP_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_SMACK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				case LS_KICK_L:
					kick_move = LS_KICK_L_AIR;
					break;
				default: //oh well, can't do any other kick move while in-air
					kick_move = -1;
					break;
				}
			}
			else
			{
				//leave it as a normal kick unless we're too high up
				if (g_dist > 128.0f || pm->ps->velocity[2] >= 0)
				{
					//off ground, but too close to ground
					kick_move = -1;
				}
			}
		}

		if (kick_move != -1 && BG_EnoughForcePowerForMove(FATIGUE_SABERATTACK, isPlayer))
		{
			PM_SetSaberMove(kick_move);
			return qtrue;
		}
	}

	return qfalse;
}

qboolean BG_SaberInPartialDamageMove(const playerState_t* ps, const int animSetIndex)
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

	PM_SaberStartTransAnim(ps->clientNum, ps->fd.saberAnimLevel, ps->weapon, ps->torsoAnim, &anim_speed_factor, ps->userInt3);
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
	case BOTH_FORCELEAP2_T__B_:     return ((torso_anim_point < 0.50f) || (torso_anim_point > 0.75f)) ? qtrue : qfalse;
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
