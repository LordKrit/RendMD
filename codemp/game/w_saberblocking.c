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

#include "g_local.h"
#include "bg_local.h"
#include "w_saber.h"
#include "ai_main.h"
#include <qcommon/q_shared.h>
#include "bg_public.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_math.h>
#include "g_public.h"
#include <string.h>

//////////Defines////////////////
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int anim_index);
extern qboolean PM_SaberInBounce(int move);
extern qboolean BG_InSlowBounce(const playerState_t* ps);
extern bot_state_t* botstates[MAX_CLIENTS];
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SuperBreakWinAnim(int anim);
extern qboolean WalkCheck(const gentity_t* self);
extern qboolean WP_SabersCheckLock(gentity_t* ent1, gentity_t* ent2);
extern void PM_AddFatigue(playerState_t* ps, int fatigue);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern qboolean npc_is_dark_jedi(const gentity_t* self);
extern saberMoveName_t PM_BrokenParryForParry(int move);
extern saberMoveName_t pm_broken_parry_for_attack(int move);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InForceGetUp(const playerState_t* ps);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void WP_BlockPointsRegenerate(const gentity_t* self, int override_amt);
extern void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
extern int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
extern saberMoveName_t pm_block_the_attack(int move);
extern int g_block_the_attack(int move);
extern saberMoveName_t PM_SaberBounceForAttack(int move);
extern void G_Stagger(gentity_t* hit_ent);
extern void g_fatigue_bp_knockaway(gentity_t* blocker);
extern qboolean PM_SuperBreakLoseAnim(int anim);
extern qboolean WP_ButterFingers(gentity_t* saberent, gentity_t* saber_owner, const gentity_t* other, const trace_t* tr);
extern qboolean PM_SaberInnonblockableAttack(int anim);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern int G_GetParryForBlock(int block);
extern qboolean WP_SaberMBlockDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberMBlockDirectionNPC(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberFatigueDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBlockNonRandom_MD(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBlockBolt_MD(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberBouncedSaberDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern qboolean WP_SaberFatiguedParryDirection(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern void WP_BlockPointsRegenerate_over_ride(const gentity_t* self, int override_amt);
void sab_beh_animate_heavy_slow_bounce_attacker(gentity_t* attacker);
extern void G_StaggerAttacker(gentity_t* atk);
extern void G_BounceAttacker(gentity_t* atk);
extern void WP_SaberClearDamageForEntNum(gentity_t* attacker, int entityNum, int saberNum, int bladeNum);
extern void g_do_m_block_response(const gentity_t* speaker_npc_self);
extern qboolean Rosh_BeingHealed(const gentity_t* self);
//////////Defines////////////////

extern qboolean G_IsMission(void); // g_ICARUScb.c
extern qboolean WP_SaberDisarmProtected(gentity_t* self); // w_saber.c

// (2026-12-23) Missions, as SP (g_spskill): on the easier skills whoever is worn out, player or NPC, keeps his saber the
// first time. From g_npcspskill 2 on, and outside Missions on every skill, it flies at once.
static qboolean sab_beh_disarm_protected(gentity_t* ent)
{
	return G_IsMission() && g_npcspskill.integer < 2 && WP_SaberDisarmProtected(ent) ? qtrue : qfalse;
}

// qfalse: he keeps it for now (sab_beh_disarm_protected)
static qboolean sab_beh_saber_should_be_disarmed_attacker(gentity_t* attacker, const gentity_t* blocker)
{
	static trace_t tr;
	memset(&tr, 0, sizeof(tr));

	// Validate saber entity
	int saberEntNum = attacker->client->ps.saberEntityNum;
	if (saberEntNum < 0 || saberEntNum >= ENTITYNUM_WORLD)
		return qtrue;

	// Only disarm if the saber is allowed to be disarmed
	if (!(attacker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE))
	{
		if (sab_beh_disarm_protected(attacker))
		{
			return qfalse;
		}
		G_Stagger(attacker);

		WP_ButterFingers(
			&g_entities[saberEntNum],
			attacker,
			blocker,
			&tr
		);
	}
	return qtrue;
}

static void SabBeh_SaberShouldBeDisarmedBlocker(gentity_t* blocker, const gentity_t* attacker)
{
	if (!blocker || !blocker->client)
		return;

	static trace_t tr;
	memset(&tr, 0, sizeof(tr));

	int saberEntNum = blocker->client->ps.saberEntityNum;
	if (saberEntNum < 0 || saberEntNum >= ENTITYNUM_WORLD)
		return;

	gentity_t* saberEnt = &g_entities[saberEntNum];
	if (!saberEnt->inuse)
		return;

	if (!(blocker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE))
	{
		if (sab_beh_disarm_protected(blocker))
		{
			return;
		}
		G_Stagger(blocker);

		WP_ButterFingers(
			saberEnt,
			blocker,
			attacker,
			&tr
		);
	}
}

qboolean g_accurate_blocking(const gentity_t* blocker, const gentity_t* attacker, vec3_t hit_loc)
{
	vec3_t p_angles = { 0 };
	vec3_t p_right = { 0 };
	vec3_t parrier_move = { 0 };
	vec3_t hit_pos = { 0 };
	vec3_t hit_flat = { 0 };

	// Slight tolerance so attacks slightly off-center can still be blocked
	const qboolean in_front_of_me =
		InFront(attacker->client->ps.origin,
			blocker->client->ps.origin,
			blocker->client->ps.viewangles,
			0.3f);

	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;	//Normal Blocking
	const qboolean active_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;	//Active Blocking

	// Player must be holding block (NPCs exempt)
	if (!(blocker->r.svFlags & SVF_BOT))
	{
		if (!(blocking || active_blocking))
			return qfalse;
	}

	// Cannot block from behind
	if (!in_front_of_me)
		return qfalse;

	// Already in knockaway → allow continued parry
	if (PM_SaberInKnockaway(blocker->client->ps.saberMove))
		return qtrue;

	// Cannot parry while kicking
	if (PM_KickingAnim(blocker->client->ps.legsAnim))
		return qfalse;

	// Cannot parry while transitioning or bouncing
	if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex) ||
		PM_SaberInBounce(blocker->client->ps.saberMove) ||
		BG_InSlowBounce(&blocker->client->ps))
		return qfalse;

	// Cannot parry while ducked
	if (blocker->client->ps.pm_flags & PMF_DUCKED)
		return qfalse;

	// Cannot parry while knocked down
	if (PM_InKnockDown(&blocker->client->ps))
		return qfalse;

	// Held block too long → too slow to parry
	if (level.time - blocker->client->ps.ManualblockStartTime >= 3000)
		return qfalse;

	// ------------------------------------------------------------
	// Directional parry correctness
	// ------------------------------------------------------------

	// Vector from blocker to hit location
	VectorSubtract(hit_loc, blocker->client->ps.origin, hit_pos);

	// Blocker's right vector (yaw only)
	VectorSet(p_angles, 0, blocker->client->ps.viewangles[YAW], 0);
	AngleVectors(p_angles, NULL, p_right, NULL);

	// Flatten hit into blocker's local plane
	hit_flat[0] = 0;
	hit_flat[1] = DotProduct(p_right, hit_pos);
	hit_flat[2] = hit_pos[2] - (attacker->client->ps.viewheight * 0.25f);
	VectorNormalize(hit_flat);

	// Player's intended parry direction
	parrier_move[0] = 0;
	parrier_move[1] = blocker->client->pers.cmd.rightmove;
	parrier_move[2] = -blocker->client->pers.cmd.forwardmove;

	if (VectorLength(parrier_move) < 0.1f)
		return qfalse; // no directional input → no parry

	VectorNormalize(parrier_move);

	// ------------------------------------------------------------
	// Style-based threshold
	// ------------------------------------------------------------
	float threshold = 0.40f; // default

	switch (blocker->client->ps.fd.saberAnimLevel)
	{
	case SS_FAST:
		threshold = 0.55f;
		break;

	case SS_STRONG:
		threshold = 0.35f;
		break;

	default:
		threshold = 0.40f;
		break;
	}

	const float block_dot = DotProduct(hit_flat, parrier_move);

	if (block_dot >= threshold)
		return qtrue;

	// ------------------------------------------------------------
	// NPC fallback
	// ------------------------------------------------------------
	if (blocker->r.svFlags & SVF_BOT)
	{
		if (BOT_PARRYRATE * botstates[blocker->s.number]->settings.skill > Q_irand(0, 999))
			return qtrue;
	}

	return qfalse;
}

// SP sab_beh_clamp_mishap: the mishap values never go below MISHAPLEVEL_NONE (2026-11-03, parity batch 5)
static void sab_beh_clamp_mishap(const gentity_t* ent)
{
	if (ent->client->ps.fd.blockPoints < MISHAPLEVEL_NONE)
	{
		ent->client->ps.fd.blockPoints = MISHAPLEVEL_NONE;
	}
	if (ent->client->ps.fd.forcePower < MISHAPLEVEL_NONE)
	{
		ent->client->ps.fd.forcePower = MISHAPLEVEL_NONE;
	}
	if (ent->client->ps.saberFatigueChainCount < MISHAPLEVEL_NONE)
	{
		ent->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
}

// SP sab_beh_roll_mishap: the higher the fatigue (mishap level), the likelier a mishap - a roll of MISHAPLEVEL_MIN ..
// MISHAPLEVEL_MAX at or below it (0 = never, 8 = 8 in 15, 15 = always). MP had no roll: any fatigue above 0 always
// gave the mishap branches (a third of them nothing), and none at all at 0.
static qboolean sab_beh_roll_mishap(const gentity_t* ent)
{
	return Q_irand(MISHAPLEVEL_MIN, MISHAPLEVEL_MAX) <= ent->client->ps.saberFatigueChainCount ? qtrue : qfalse;
}

// SP's "NPC && !G_ControlledByPlayer": AI controlled (a bot or an NPC)
static qboolean sab_beh_ai_controlled(const gentity_t* ent)
{
	return ent->r.svFlags & SVF_BOT || ent->s.eType == ET_NPC ? qtrue : qfalse;
}

// (2026-12-23) Only an NPC his own AI moves: bots keep MP's reactions, NPCs get SP's
static qboolean sab_beh_npc_only(const gentity_t* ent)
{
	return ent->NPC && !G_ControlledByPlayer(ent) ? qtrue : qfalse;
}

// SP sab_beh_add_mishap_attacker: on a mishap roll, a stagger or a disarm (an AI attacker: 20% stagger, 80% disarm)
static void sab_beh_add_mishap_attacker(gentity_t* attacker, const gentity_t* blocker)
{
	const int saberEntNum = attacker->client->ps.saberEntityNum;

	sab_beh_clamp_mishap(attacker);

	if (saberEntNum < 0 || saberEntNum >= ENTITYNUM_WORLD || !sab_beh_roll_mishap(attacker))
	{
		return;
	}

	if (!Q_irand(0, 1) || sab_beh_ai_controlled(attacker) && !Q_irand(0, 4))
	{
		sab_beh_animate_heavy_slow_bounce_attacker(attacker);
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_YELLOW "Attacker staggering\n");
		}
	}
	else
	{
		sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_RED "Attacker lost his saber\n");
		}
	}
}

// SP sab_beh_add_mishap_Fake_attacker: as above, the 20 / 80 split when the blocker is AI controlled (as SP)
static void sab_beh_add_mishap_Fake_attacker(gentity_t* attacker, const gentity_t* blocker)
{
	const int saberEntNum = attacker->client->ps.saberEntityNum;

	sab_beh_clamp_mishap(attacker);

	if (saberEntNum < 0 || saberEntNum >= ENTITYNUM_WORLD || !sab_beh_roll_mishap(attacker))
	{
		return;
	}

	if (!Q_irand(0, 1) || sab_beh_ai_controlled(blocker) && !Q_irand(0, 4))
	{
		sab_beh_animate_heavy_slow_bounce_attacker(attacker);
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_YELLOW "Attacker staggering\n");
		}
	}
	else
	{
		sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_RED "Attacker lost his saber\n");
		}
	}
}

// SP sab_beh_add_mishap_blocker: on a mishap roll, a stagger or a disarm (an AI blocker: 25% stagger, 75% disarm and
// its block points set to the fatigue level)
static void sab_beh_add_mishap_blocker(gentity_t* blocker, const gentity_t* attacker)
{
	sab_beh_clamp_mishap(blocker);

	if (!sab_beh_roll_mishap(blocker))
	{
		return;
	}

	if (!Q_irand(0, 1) || sab_beh_ai_controlled(blocker) && !Q_irand(0, 3))
	{
		G_Stagger(blocker);
		if (d_blockinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_YELLOW "blocker staggering\n");
		}
	}
	else
	{
		SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
		if (sab_beh_ai_controlled(blocker))
		{
			WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);
		}
		if (d_blockinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_RED "blocker lost his saber\n");
		}
	}
}

//
// Heavy slow bounce for attacker
//
void sab_beh_animate_heavy_slow_bounce_attacker(gentity_t* attacker)
{
	if (!attacker || !attacker->client)
		return;

	// Do not bounce if knocked down or dead
	if (PM_InKnockDown(&attacker->client->ps) ||
		attacker->health <= 0)
		return;

	G_StaggerAttacker(attacker);

	attacker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);
	attacker->client->ps.userInt3 |= (1 << FLAG_OLDSLOWBOUNCE);
}

//
// Small bounce for attacker
//
static void sab_beh_animate_small_bounce(gentity_t* attacker)
{
	if (!attacker || !attacker->client)
		return;

	if (PM_InKnockDown(&attacker->client->ps) ||
		attacker->health <= 0)
		return;

	if (sab_beh_npc_only(attacker))
	{
		// (2026-12-23) SP SabBeh_AnimateSmallBounce: he bounces off out of his own swing
		attacker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);
		attacker->client->ps.saberBounceMove = PM_SaberBounceForAttack(attacker->client->ps.saberMove);
		attacker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
		return;
	}

	// bot version
	if (attacker->r.svFlags & SVF_BOT)
	{
		attacker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);
		attacker->client->ps.userInt3 |= (1 << FLAG_OLDSLOWBOUNCE);

		G_BounceAttacker(attacker);
		return;
	}

	// Player version
	attacker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);

	int sm = attacker->client->ps.saberMove;
	if (sm < 0 || sm >= LS_MOVE_MAX)
		return;

	int quad = saberMoveData[sm].startQuad;
	if (quad < Q_TL || quad > Q_BR)
		quad = Q_BR;

	attacker->client->ps.saberBounceMove =
		LS_D1_BR + (quad - Q_BR);

	attacker->client->ps.saberBlocked = BLOCKED_ATK_BOUNCE;
}

// (2026-12-23) Two swings that meet: an NPC plays a bounce clip and stands ready again, as SP (sab_beh_animate_attack_bounce)
static void sab_beh_animate_clash_bounce(gentity_t* ent)
{
	if (!sab_beh_npc_only(ent))
	{
		sab_beh_animate_small_bounce(ent);
	}
	else if (!ent->client->ps.saberInFlight && ent->health > 0)
	{
		G_BounceAttacker(ent);
	}
}

//
// Heavy slow bounce for blocker (broken parry)
//
static void sab_beh_animate_heavy_slow_bounce_blocker(gentity_t* blocker, gentity_t* attacker)
{
	if (!blocker || !blocker->client)
		return;

	if (PM_InKnockDown(&blocker->client->ps) ||
		blocker->health <= 0)
		return;

	blocker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);
	blocker->client->ps.userInt3 |= (1 << FLAG_OLDSLOWBOUNCE);

	G_AddEvent(blocker, Q_irand(EV_PUSHED1, EV_PUSHED3), 0);

	if (attacker)
		G_AddEvent(attacker, Q_irand(EV_DEFLECT1, EV_DEFLECT3), 0);

	int sm = blocker->client->ps.saberMove;
	if (sm < 0 || sm >= LS_MOVE_MAX)
		return;

	int broken = pm_broken_parry_for_attack(sm);
	if (broken < 0 || broken >= LS_MOVE_MAX)
		return;

	blocker->client->ps.saberBounceMove = broken;
	blocker->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
}

//
// Slow bounce for blocker (weaker broken parry)
//
void sab_beh_animate_slow_bounce_blocker(gentity_t* blocker)
{
	if (!blocker || !blocker->client)
		return;

	if (PM_InKnockDown(&blocker->client->ps) ||
		blocker->health <= 0)
		return;

	blocker->client->ps.userInt3 |= (1 << FLAG_SLOWBOUNCE);
	blocker->client->ps.userInt3 |= (1 << FLAG_OLDSLOWBOUNCE);

	G_AddEvent(blocker, Q_irand(EV_PUSHED1, EV_PUSHED3), 0);

	int parry = G_GetParryForBlock(blocker->client->ps.saberBlocked);
	if (parry < 0)
		return;

	int broken = PM_BrokenParryForParry(parry);
	if (broken < 0 || broken >= LS_MOVE_MAX)
		return;

	blocker->client->ps.saberBounceMove = broken;
	blocker->client->ps.saberBlocked = BLOCKED_PARRY_BROKEN;
}

static qboolean sab_beh_attack_blocked(gentity_t* attacker, gentity_t* blocker, const qboolean force_mishap)
{
	if (!attacker || !attacker->client || !blocker || !blocker->client)
		return qfalse;

	// Perfect blocking (timed block)
	const qboolean m_blocking =
		(blocker->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) ? qtrue : qfalse;

	//
	// HARD MISHAP — attacker fully fatigued
	//
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_MAX)
	{
		if (sab_beh_ai_controlled(attacker)) // NPC / bot, as SP (an NPC took the player's branch: 2026-12-23)
		{
			// 20% chance to mishap, 80% heavy bounce
			if (!Q_irand(0, 4))
			{
				sab_beh_add_mishap_attacker(attacker, blocker);
			}
			else
			{
				sab_beh_animate_heavy_slow_bounce_attacker(attacker);
			}

			if (d_attackinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_GREEN "Attacker npc is fatigued\n");
			}

			// NPCs recover faster after full mishap
			attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
		}
		else
		{
			if (d_attackinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_GREEN "Attacker player is fatigued\n");
			}

			sab_beh_add_mishap_attacker(attacker, blocker);
		}

		return qtrue;
	}

	//
	// MEDIUM MISHAP — HUD flash level
	//
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH)
	{
		if (!sab_beh_ai_controlled(attacker)) // NPC / bot, as SP (an NPC staggered every time: 2026-12-23)
		{
			sab_beh_animate_heavy_slow_bounce_attacker(attacker);
		}
		else
		{
			sab_beh_animate_small_bounce(attacker);
			// NPCs step down to LIGHT after medium mishap
			attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
		}

		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN "%s attack stagger\n",
				(attacker->r.svFlags & SVF_BOT) ? "npc" : "player");
		}

		return qtrue;
	}

	//
	// LIGHT MISHAP — light fatigue bounce
	//
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT)
	{
		sab_beh_animate_small_bounce(attacker);

		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN "%s light blocked bounce\n",
				(attacker->r.svFlags & SVF_BOT) ? "npc" : "player");
		}

		return qtrue;
	}

	//
	// FORCED MISHAP — two attacking sabers collide
	//
	if (force_mishap)
	{
		sab_beh_animate_clash_bounce(attacker);
		sab_beh_animate_clash_bounce(blocker);

		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN "%s two attacking sabers bouncing off each other\n",
				(attacker->r.svFlags & SVF_BOT) ? "npc" : "player");
		}

		return qtrue;
	}

	//
	// NORMAL BLOCK BOUNCE — unless perfect block
	//
	if (!m_blocking)
	{
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_GREEN "%s blocked bounce\n",
				(attacker->r.svFlags & SVF_BOT) ? "npc" : "player");
		}

		sab_beh_animate_small_bounce(attacker);
	}

	return qtrue;
}

static void sab_beh_add_balance(const gentity_t* self, int amount)
{
	// Running or moving fast reduces balance control
	if (!WalkCheck(self))
	{
		if (amount > 0)
		{
			amount *= 2;       // Positive balance gain is doubled
		}
		else
		{
			amount = amount * 0.5f; // Negative balance loss is halved
		}
	}

	self->client->ps.saberFatigueChainCount += amount;

	// Clamp to valid fatigue range
	if (self->client->ps.saberFatigueChainCount < MISHAPLEVEL_NONE)
	{
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_NONE;
	}
	else if (self->client->ps.saberFatigueChainCount > MISHAPLEVEL_OVERLOAD)
	{
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_MAX;
	}
}

//////////Actions////////////////

// 2026-11-10 (DH: MP had saber locks a little too often): g_saberLockRandomNess as in MD 9 SP, a chance in 5 for every
// saber lock (0 = never, 5 = always, default 1). A plain clash also needs the old g_saberLockFactor roll (in 20).
qboolean WP_SaberLockChance(const qboolean fake_lock)
{
	if (g_debugSaberLocks.integer)
	{
		return qtrue;
	}
	if (Q_irand(1, 5) > g_saberLockRandomNess.integer)
	{
		return qfalse;
	}
	if (fake_lock)
	{
		return qtrue;
	}
	return Q_irand(1, 20) < g_saberLockFactor.integer ? qtrue : qfalse;
}

/////////Functions//////////////
// 2026-11-11 (DH): players pay less block points for blocking saber attacks (NPCs and bots pay the full cost). Used for
// every block point cost of the blocker in sab_beh_attack_vs_attack and sab_beh_block_vs_attack. 1.0f = as before.
#define SABER_PLAYER_BLOCK_COST_SCALE	0.5f

static void WP_SaberBlockerBlockPoints(gentity_t* blocker, const int cost)
{
	int final_cost = cost;

	if (blocker->s.number >= 0 && blocker->s.number < MAX_CLIENTS && !(blocker->r.svFlags & SVF_BOT))
	{
		final_cost = (int)(cost * SABER_PLAYER_BLOCK_COST_SCALE + 0.5f);
		if (cost > 0 && final_cost < 1)
		{
			final_cost = 1;
		}
	}
	PM_AddBlockFatigue(&blocker->client->ps, final_cost);
}

// ---------------------------------------------------------------------------------------------------------------
// g_saberClashParry (2026-12-12, after the KotOR:CE clash-run parry ramp): every saber clash (both blades attacking,
// sab_beh_attack_vs_attack) adds to an unbroken clash run between the same two fighters. On its next swing decision
// an AI fighter (saber NPC, MP bot) rolls once per clash to hold the swing and guard instead, so the enemy's next swing
// meets a parry (and the riposte it opens): chance = clashes x g_saberClashParryStep (5), scaled by skill
// (x0.5 / 0.75 / 1 / 1.25) and capped at g_saberClashParryMax (75). The run ends on a block or parry (not a clash),
// another opponent, 2 s without a clash, damage, a Force power, a kick, a knockdown, a saber lock or death.
// Player controls, block points and fatigue are not changed. g_DebugSaberCombat prints each roll.
// ---------------------------------------------------------------------------------------------------------------
extern qboolean PM_KickingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
static int WP_SaberAISkill(const gentity_t* ent);
#define CLASHRUN_GAP	2000	// ms without a clash ends the run
#define CLASHRUN_SAME	200		// ms: the blades still touching from the same clash
#define CLASHRUN_AFTER	350		// ms: block contacts this soon after a clash are its own bounce, not a parry
static int clashrun_opp[MAX_GENTITIES];		// opponent's entity number + 1 (0 = no run)
static int clashrun_count[MAX_GENTITIES];
static int clashrun_time[MAX_GENTITIES];
static int clashrun_health[MAX_GENTITIES];
static int clashrun_force[MAX_GENTITIES];
static int clashrun_rolled[MAX_GENTITIES];
static int clashrun_hold[MAX_GENTITIES];
static int clashrun_serial;

static qboolean WP_SaberClashRunEnt(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_GENTITIES ? qtrue : qfalse;
}

static void WP_SaberClashRunClear(const int n)
{
	clashrun_opp[n] = clashrun_count[n] = clashrun_rolled[n] = clashrun_hold[n] = 0;
}

static void WP_SaberClashRunNoteOne(const gentity_t* self, const gentity_t* other)
{
	const int n = self->s.number;

	if (clashrun_opp[n] != other->s.number + 1 || clashrun_time[n] > level.time
		|| level.time - clashrun_time[n] > CLASHRUN_GAP)
	{//a new run
		WP_SaberClashRunClear(n);
		clashrun_opp[n] = other->s.number + 1;
	}
	else if (level.time - clashrun_time[n] < CLASHRUN_SAME)
	{//still the same clash
		return;
	}
	clashrun_count[n]++;
	clashrun_time[n] = level.time;
	clashrun_health[n] = self->health;
	clashrun_force[n] = self->client->ps.fd.forcePowersActive;
}

static void WP_SaberClashRunNote(const gentity_t* a, const gentity_t* b)
{
	if (!WP_SaberClashRunEnt(a) || !WP_SaberClashRunEnt(b) || a == b)
	{
		return;
	}
	clashrun_serial++;
	WP_SaberClashRunNoteOne(a, b);
	WP_SaberClashRunNoteOne(b, a);
}

static void WP_SaberClashRunBreak(const gentity_t* ent)
{
	if (WP_SaberClashRunEnt(ent) && clashrun_count[ent->s.number]
		&& level.time - clashrun_time[ent->s.number] >= CLASHRUN_AFTER)
	{
		WP_SaberClashRunClear(ent->s.number);
	}
}

// the clashes in self's unbroken run against enemy (0 = none, or it just broke)
static int WP_SaberClashRunCount(const gentity_t* self, const gentity_t* enemy)
{
	const int keep_force = ~(1 << FP_LEVITATION); //a Force jump doesn't break it
	int n, e;
	qboolean broken;

	if (!WP_SaberClashRunEnt(self) || !WP_SaberClashRunEnt(enemy))
	{
		return 0;
	}
	n = self->s.number;
	e = enemy->s.number;
	if (!clashrun_count[n])
	{
		return 0;
	}
	broken = clashrun_opp[n] != e + 1 || clashrun_time[n] > level.time || level.time - clashrun_time[n] > CLASHRUN_GAP
		|| self->health <= 0 || enemy->health <= 0 || self->health < clashrun_health[n]
		|| self->client->ps.fd.forcePowersActive & ~clashrun_force[n] & keep_force
		|| self->client->ps.saberLockTime > level.time || enemy->client->ps.saberLockTime > level.time
		|| PM_InKnockDown(&self->client->ps) || PM_InKnockDown(&enemy->client->ps)
		|| PM_KickingAnim(self->client->ps.legsAnim) || PM_KickingAnim(enemy->client->ps.legsAnim) ? qtrue : qfalse;
	if (!broken && clashrun_opp[e] == n + 1)
	{//his side of the same run: his damage or Force power breaks it too
		broken = enemy->health < clashrun_health[e] || enemy->client->ps.fd.forcePowersActive & ~clashrun_force[e] & keep_force
			? qtrue : qfalse;
	}
	if (broken)
	{
		if (clashrun_opp[e] == n + 1)
		{
			WP_SaberClashRunClear(e);
		}
		WP_SaberClashRunClear(n);
		return 0;
	}
	return clashrun_count[n];
}

// AI swing decision (AI_Jedi.c Jedi_AttackDecide, ai_main.c bot saber combat): qtrue = hold the swing and guard for the enemy's next one
qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy)
{
	static const float skill_scale[4] = { 0.5f, 0.75f, 1.0f, 1.25f };
	int n, count, chance, cap;
	qboolean hold;

	if (!g_saberClashParry.integer || !WP_SaberClashRunEnt(self) || !WP_SaberClashRunEnt(enemy))
	{
		return qfalse;
	}
	n = self->s.number;
	count = WP_SaberClashRunCount(self, enemy);
	if (count <= 0 || self->client->ps.userInt3 & 1 << FLAG_RIPOSTEREADY)
	{//no run, or a riposte window is open: take it
		clashrun_hold[n] = 0;
		return qfalse;
	}
	if (clashrun_hold[n] > level.time)
	{
		return qtrue;
	}
	if (clashrun_rolled[n] >= count)
	{//one roll per clash
		return qfalse;
	}
	clashrun_rolled[n] = count;
	cap = g_saberClashParryMax.integer;
	cap = cap < 0 ? 0 : cap > 100 ? 100 : cap;
	chance = (int)(count * g_saberClashParryStep.integer * skill_scale[WP_SaberAISkill(self) & 3] + 0.5f);
	chance = chance < 0 ? 0 : chance > cap ? cap : chance;
	hold = Q_irand(1, 100) <= chance ? qtrue : qfalse;
	if (hold)
	{
		clashrun_hold[n] = level.time + Q_irand(600, 900);
	}
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf("(%d) CLASH x%d: %s parry %d%% -> %s\n", level.time, count, (self->r.svFlags & SVF_BOT) ? self->client->pers.netname : self->NPC_type ? self->NPC_type : "npc", chance, hold ? "PARRY" : "swing");
	}
	return hold;
}

static qboolean sab_beh_attack_vs_block_body(gentity_t* attacker, gentity_t* blocker, const int saberNum, const int bladeNum, vec3_t hit_loc);

qboolean sab_beh_attack_vs_block(gentity_t* attacker, gentity_t* blocker, const int saberNum, const int bladeNum, vec3_t hit_loc)
{
	const int serial = clashrun_serial;
	const qboolean result = sab_beh_attack_vs_block_body(attacker, blocker, saberNum, bladeNum, hit_loc);

	if (serial == clashrun_serial)
	{//g_saberClashParry: a block or parry, not a clash: both fighters' clash runs end
		WP_SaberClashRunBreak(attacker);
		WP_SaberClashRunBreak(blocker);
	}
	return result;
}

static qboolean sab_beh_attack_vs_attack(gentity_t* attacker, gentity_t* blocker)
{
	WP_SaberClashRunNote(attacker, blocker); // g_saberClashParry: one more clash in their run

	// Safety guards
	if (!attacker || !attacker->client || !blocker || !blocker->client)
		return qfalse;

	// Detect fake attacks
	const qboolean atkfake = (attacker->client->ps.userInt3 & (1 << FLAG_ATTACKFAKE)) ? qtrue : qfalse;
	const qboolean otherfake = (blocker->client->ps.userInt3 & (1 << FLAG_ATTACKFAKE)) ? qtrue : qfalse;

	//
	// CASE 1: Attacker faking, blocker not faking
	//
	if (atkfake && !otherfake)
	{
		sab_beh_add_balance(attacker, MPCOST_PARRIED);

		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
		{
			attacker->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
			attacker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}

		sab_beh_add_balance(blocker, -MPCOST_PARRIED);
		return qtrue;
	}

	//
	// CASE 2: Blocker faking, attacker not faking
	//
	if (!atkfake && otherfake)
	{
		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(blocker, attacker))
		{
			attacker->client->ps.saberBlocked = BLOCKED_NONE;
			blocker->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}

		sab_beh_add_balance(attacker, -MPCOST_PARRIED);
		sab_beh_add_balance(blocker, MPCOST_PARRIED);
		return qtrue;
	}

	//
	// CASE 3: Both faking
	//
	if (atkfake && otherfake)
	{
		if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
		{
			attacker->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
			attacker->client->ps.saberBlocked = BLOCKED_NONE;

			blocker->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
			blocker->client->ps.saberBlocked = BLOCKED_NONE;
		}

		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		sab_beh_add_balance(blocker, MPCOST_PARRIED);
		return qtrue;
	}

	//
	// CASE 4: Attacker in kata
	//
	if (PM_SaberInKata(attacker->client->ps.saberMove))
	{
		sab_beh_add_balance(attacker, MPCOST_PARRIED);
		sab_beh_add_balance(blocker, -MPCOST_PARRIED);

		if (blocker->client->ps.fd.blockPoints < BLOCKPOINTS_TEN)
		{
			SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
			WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);
		}
		else
		{
			G_Stagger(blocker);
			WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_TEN, qfalse));
		}

		return qtrue;
	}

	//
	// CASE 5: Blocker in kata
	//
	if (PM_SaberInKata(blocker->client->ps.saberMove))
	{
		sab_beh_add_balance(attacker, -MPCOST_PARRIED);
		sab_beh_add_balance(blocker, MPCOST_PARRIED);

		if (attacker->client->ps.fd.blockPoints < BLOCKPOINTS_TEN)
		{
			sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
			WP_BlockPointsRegenerate_over_ride(attacker, BLOCKPOINTS_FATIGUE);
		}
		else
		{
			G_Stagger(attacker);
			PM_AddBlockFatigue(&attacker->client->ps, WP_ClassBlockPointCost(attacker, BLOCKPOINTS_TEN, qfalse)); // 2026-11-10 (audit fix): class cost, as the other kata branch (was a flat 10)
		}

		return qtrue;
	}

	//
	// CASE 6: Neither faking OR both faking (cancelled out)
	// → fallback to mutual bounce mishap
	//
	sab_beh_add_balance(attacker, MPCOST_PARRIED);
	sab_beh_add_balance(blocker, MPCOST_PARRIED);

	sab_beh_attack_blocked(attacker, blocker, qtrue);
	sab_beh_attack_blocked(blocker, attacker, qtrue);

	return qtrue;
}

// Saber combat refinement (SJE SP item 287, 2026-11-09), MP port: the same perfect parry / riposte / adaptive AI /
// feints / taunts as SJE SP. MP "AI" is a saber NPC or a bot, a "player" is a human client.
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInAttack(int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_InKnockDown(const playerState_t* ps);
static int saber_feint_next[MAX_GENTITIES];
static int saber_taunt_want[MAX_GENTITIES];

static qboolean WP_SaberAIIsHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT)
		&& !ent->NPC ? qtrue : qfalse;
}

static qboolean WP_SaberAIIsAI(const gentity_t* ent)
{
	return ent && ent->client && ((ent->NPC && !G_ControlledByPlayer(ent)) || (ent->r.svFlags & SVF_BOT)) ? qtrue : qfalse;
}

// 0 (easy) .. 3 (hardest): NPCs g_npcspskill, bots their skill (1-5)
static int WP_SaberAISkill(const gentity_t* ent)
{
	int skill = G_DynSkill(g_npcspskill.integer); // g_dynamicDifficulty (bots below use their own skill)
	if (ent && (ent->r.svFlags & SVF_BOT) && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && botstates[ent->s.number])
	{
		skill = (int)botstates[ent->s.number]->settings.skill - 2;
	}
	return skill < 0 ? 0 : skill > 3 ? 3 : skill;
}

// Is he turtling: guard up (holding block, or in a parry) and not swinging?
qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy)
{
	const playerState_t* ps = NULL;
	if (!enemy || !enemy->client || enemy->health <= 0)
	{
		return qfalse;
	}
	ps = &enemy->client->ps;
	if (PM_SaberInAttack(ps->saberMove) || PM_SaberInStart(ps->saberMove))
	{
		return qfalse;
	}
	return (ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK | 1 << MBF_HOLDINGBLOCKANDATTACK | 1 << MBF_NPCBLOCKING))
		|| PM_SaberInParry(ps->saberMove) ? qtrue : qfalse;
}

// Feint (g_saberAITactics): a saber NPC or bot whose swing wind-up (LS_S_*) is ending, against a player who turtles
// within 128 units, sometimes cuts the swing and comes in from another side (PM_DoFake, as the player's attack + use fake;
// it costs the NPC one mishap level like any fake). Chance 25% (easy) .. 55% (hardest); a feint can only follow 15 s ..
// 9 s after the last one, and a failed roll waits 1.5 s before it is rolled again. Bots too since 2026-11-09 (their
// enemy is the bot AI's current enemy).
// Saber read pack (2026-11-22, AI audit items 5-7; g_saberAITurtleBreak, g_saberAISpamPunish, g_saberAIFinisher, each
// archived, 1 = on, 0 = off). Saber NPCs (and MP bots) read the player over time, not only the current frame:
// - Turtle break: the longer the player holds block (ps.ManualBlockingTime), the harder they work to open him up:
//   from 1.5 s feints come more often (+20%, half the cooldown), from 3 s kicks / front slaps skip the rank and
//   aggression rolls, from 4.5 s a force push (8-12 s apart; AI_Jedi Jedi_AttackDecide).
// - Spam punish: a player who started 4 or more swings in the last 3 s is treated as a tired swing spammer: the NPC
//   keeps its guard against him (Jedi_DefendFirst / Bot_SaberDefendFirst) and lets his fatigue and bounces break him.
// - Finisher: an NPC parrying an enemy who is worn down (30 or fewer block points, or fatigue at the HUD flash level)
//   attacks straight out of the parry / knockaway: break the guard first, then go for the kill.
static int saber_swing_times[MAX_CLIENTS][4];

// PM_SetSaberMove (through WP_SaberAIAdaptRecord): a human player started an attack
static void WP_SaberAISwingNote(const int client)
{
	int i = 0;
	if (client < 0 || client >= MAX_CLIENTS)
	{
		return;
	}
	for (i = 3; i > 0; i--)
	{
		saber_swing_times[client][i] = saber_swing_times[client][i - 1];
	}
	saber_swing_times[client][0] = level.time;
}

// ms the enemy has been holding block (turtling), 0 = not turtling or turtle break off
int WP_SaberAITurtleTime(const gentity_t* enemy)
{
	int start = 0;
	if (!g_saberAITurtleBreak.integer || !WP_SaberAIEnemyTurtling(enemy))
	{
		return 0;
	}
	start = enemy->client->ps.ManualBlockingTime;
	return start > 0 && start <= level.time ? level.time - start : 0;
}

// 4 or more swings started in the last 3 s (human players)
qboolean WP_SaberAISpamming(const gentity_t* enemy)
{
	int oldest = 0;
	if (!g_saberAISpamPunish.integer || !enemy || enemy->s.number < 0 || enemy->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	oldest = saber_swing_times[enemy->s.number][3];
	return oldest > 0 && oldest <= level.time && level.time - oldest <= 3000 ? qtrue : qfalse;
}

qboolean WP_SaberAIFinisherOn(void)
{
	return g_saberAIFinisher.integer ? qtrue : qfalse;
}

// ---------------------------------------------------------------------------------------------------------------
// g_dynamicDifficulty (2026-11-22, AI audit item 22; archived, default 0 = off; DH: adaptive difficulty without
// obvious cheating). Reads how the player is doing on this map and moves the NPCs' EFFECTIVE skill at most one step
// either way around the chosen difficulty (SP g_spskill; MP g_npcspskill, Missions only, human players, bots
// excluded). Only things a player can't easily spot use it: NPC reaction delay and aim error (NPC_combat.c) and the
// saber AI's skill reads (defend-first hold chance, stab-down / DFA reaction, feint chance, ...). Never NPC health or
// damage. It moves only after a player death (about one step easier per three deaths) or at the end of each 60 s of
// play (a little harder after 2+ kills with 75%+ health left, a little easier below 25% health with no kill), and it
// resets on a new map. Not in the save game: a reload keeps it (the game DLL stays loaded), a new map or quitting resets
// it. g_dynamicDifficultyDebug 1 prints every change.
static float dd_level; // -1 .. +1; the skill step is -1 / 0 / +1 at -0.5 / +0.5
static char dd_map[MAX_QPATH];
static int dd_windowStart;
static int dd_windowKills;
static int dd_lastDeath[MAX_GENTITIES];

static qboolean G_DynHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT)
		&& ent->client->pers.connected == CON_CONNECTED && ent->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
}

static qboolean G_DynOn(void)
{
	return g_dynamicDifficulty.integer && level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;
}

static void G_DynDiffMapCheck(void)
{
	if (Q_stricmp(dd_map, level.mapname))
	{
		Q_strncpyz(dd_map, level.mapname, sizeof dd_map);
		dd_level = 0.0f;
		dd_windowStart = level.time;
		dd_windowKills = 0;
		memset(dd_lastDeath, 0, sizeof dd_lastDeath);
	}
	if (dd_windowStart > level.time)
	{
		dd_windowStart = level.time;
	}
}

static int G_DynStep(void)
{
	return dd_level >= 0.5f ? 1 : dd_level <= -0.5f ? -1 : 0;
}

static void G_DynDiffNudge(const float amount, const char* why)
{
	dd_level += amount;
	if (dd_level > 1.0f)
	{
		dd_level = 1.0f;
	}
	if (dd_level < -1.0f)
	{
		dd_level = -1.0f;
	}
	if (g_dynamicDifficultyDebug.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Dynamic difficulty: %s -> level %.2f, skill step %+d\n", why, dd_level, G_DynStep());
	}
}

// every 60 s: the human players' average (health left, kills)
static void G_DynDiffWindow(void)
{
	int i = 0, humans = 0, hp_pct = 0;
	if (level.time - dd_windowStart < 60000)
	{
		return;
	}
	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t* ent = &g_entities[i];
		int max = 0;
		if (!G_DynHuman(ent) || ent->health <= 0)
		{
			continue;
		}
		max = ent->client->ps.stats[STAT_MAX_HEALTH] > 0 ? ent->client->ps.stats[STAT_MAX_HEALTH] : 100;
		hp_pct += ent->health * 100 / max;
		humans++;
	}
	if (humans)
	{
		hp_pct /= humans;
		if (dd_windowKills >= 2 * humans && hp_pct >= 75)
		{
			G_DynDiffNudge(0.17f, "strong minute");
		}
		else if (dd_windowKills == 0 && hp_pct < 25)
		{
			G_DynDiffNudge(-0.17f, "hard minute");
		}
	}
	dd_windowStart = level.time;
	dd_windowKills = 0;
}

// the effective skill (0-3) for an NPC skill read: base, +-1 with g_dynamicDifficulty (Missions only)
int G_DynSkill(const int base)
{
	int skill = base < 0 ? 0 : base > 3 ? 3 : base;
	if (!G_DynOn())
	{
		return skill;
	}
	G_DynDiffMapCheck();
	G_DynDiffWindow();
	skill += G_DynStep();
	return skill < 0 ? 0 : skill > 3 ? 3 : skill;
}

// player_die: a human player died (scaled by how many humans play), or a human killed an NPC
void G_DynDiffDeath(const gentity_t* self, const gentity_t* attacker)
{
	int i = 0, humans = 0;
	if (!self || !G_DynOn() || self->s.number < 0 || self->s.number >= MAX_GENTITIES)
	{
		return;
	}
	G_DynDiffMapCheck();
	if (dd_lastDeath[self->s.number] && dd_lastDeath[self->s.number] <= level.time
		&& level.time - dd_lastDeath[self->s.number] < 2000)
	{
		return; // the same death again
	}
	dd_lastDeath[self->s.number] = level.time;
	if (G_DynHuman(self))
	{
		for (i = 0; i < level.maxclients; i++)
		{
			if (G_DynHuman(&g_entities[i]))
			{
				humans++;
			}
		}
		G_DynDiffNudge(-0.34f / (humans > 0 ? humans : 1), "player died");
	}
	else if (self->NPC && G_DynHuman(attacker))
	{
		dd_windowKills++;
	}
}
qboolean WP_SaberAIFeintWanted(gentity_t* npc)
{
	const gentity_t* enemy = NULL;
	int skill = 0;
	if (!g_saberAITactics.integer || !npc || !npc->client || npc->s.number < 0 || npc->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (npc->r.svFlags & SVF_BOT)
	{
		enemy = npc->s.number < MAX_CLIENTS && botstates[npc->s.number] ? botstates[npc->s.number]->currentEnemy : NULL;
	}
	else if (npc->NPC && !G_ControlledByPlayer(npc))
	{
		enemy = npc->enemy;
	}
	else
	{
		return qfalse;
	}
	if (!enemy || !WP_SaberAIIsHuman(enemy) || !WP_SaberAIEnemyTurtling(enemy)
		|| DistanceSquared(npc->r.currentOrigin, enemy->r.currentOrigin) > 128.0f * 128.0f)
	{
		return qfalse;
	}
	if (saber_feint_next[npc->s.number] > level.time + 15000)
	{
		saber_feint_next[npc->s.number] = 0; // stale (map restart)
	}
	if (saber_feint_next[npc->s.number] > level.time)
	{
		return qfalse;
	}
	skill = WP_SaberAISkill(npc);
	if (Q_irand(0, 99) >= 25 + 10 * skill + (WP_SaberAITurtleTime(enemy) >= 1500 ? 20 : 0)) // turtle break: more feints
	{
		saber_feint_next[npc->s.number] = level.time + 1500;
		return qfalse;
	}
	saber_feint_next[npc->s.number] = level.time + (15000 - 2000 * skill) / (WP_SaberAITurtleTime(enemy) >= 1500 ? 2 : 1);
	if (d_blockinfo.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Saber AI: %s feints\n", npc->NPC ? npc->NPC_type : npc->client->pers.netname);
	}
	return qtrue;
}

// Taunt wish: set when an NPC perfect-parries a player or breaks his guard; NPC_AI_Jedi (Jedi_TacticalTaunt) taunts
// within 3 s if it has room for it.
qboolean WP_SaberAITauntWanted(const gentity_t* npc)
{
	int t = 0;
	if (!npc || npc->s.number < 0 || npc->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	t = saber_taunt_want[npc->s.number];
	return t > level.time && t <= level.time + 3000 ? qtrue : qfalse;
}

void WP_SaberAITauntClear(const gentity_t* npc)
{
	if (npc && npc->s.number >= 0 && npc->s.number < MAX_GENTITIES)
	{
		saber_taunt_want[npc->s.number] = 0;
	}
}

static void WP_SaberAITauntSet(const gentity_t* npc, const gentity_t* victim)
{
	if (g_saberAITactics.integer && npc && npc->NPC && !G_ControlledByPlayer(npc) && WP_SaberAIIsHuman(victim)
		&& npc->s.number >= 0 && npc->s.number < MAX_GENTITIES)
	{
		saber_taunt_want[npc->s.number] = level.time + 3000;
	}
}

// Is ent's riposte swing running (FLAG_RIPOSTE, set in PM_SetSaberMove)? A riposte can't be perfect-parried.
static qboolean WP_SaberRiposteSwingActive(const gentity_t* ent)
{
	return g_saberPerfectParry.integer && ent && ent->client && (ent->client->ps.userInt3 & 1 << FLAG_RIPOSTE) ? qtrue : qfalse;
}

// Heavy swings (Strong, Desann, staff, two-handed sabers) cost the attacker more when perfect-parried.
static qboolean WP_SaberHeavySwing(const gentity_t* ent)
{
	switch (ent->client->ps.fd.saberAnimLevel)
	{
	case SS_STRONG:
	case SS_DESANN:
	case SS_STAFF:
		return qtrue;
	default:
		return ent->client->saber[0].saberFlags & SFL_TWO_HANDED ? qtrue : qfalse;
	}
}

// Called after a perfect block has taken its block points from the attacker (every perfect block branch here):
// a heavy swing costs 5 BP more, an attacker left with 0 BP has his guard broken (stagger; with 0 BP his next blocks
// fail), and the blocker gets a 500 ms riposte window (FLAG_RIPOSTEREADY: PM_SetSaberMove turns the next attack into
// the riposte; G_SaberRiposteUpdate ends the window / swing on time).
// ---------------------------------------------------------------------------------------------------------------
// Saber combat aim round 1 (2026-11-10, as SP; DH: cinematic duels that need timing; no swing spam, no block
// turtling; NPCs / bots must not swing spam, a perfect-blocked NPC / bot is staggered and loses more block points).
// ---------------------------------------------------------------------------------------------------------------
#define SABER_AI_PERFECTBLOCKED_BP	30	// block points a perfect-blocked NPC / bot loses (was 20, players lose 10)
#define SABER_UNBLOCKABLE_BLOCK_BP	25	// block points a fighter loses blocking an unblockable attack (kata) without a perfect block
#define SABER_UNBLOCKABLE_PB_FATIGUE	8	// fatigue an attacker gets when his unblockable attack (kata) is perfect blocked (item 318: was 5)
#define SABER_UNBLOCKABLE_PB_FP		25	// stamina (force power) an attacker loses when his kata is perfect blocked (item 318)
#define SABER_RIPOSTE_BLOCK_BP		5	// extra block points a blocked riposte costs the blocker

static int saber_stagger_frame[MAX_GENTITIES];

static qboolean WP_SaberIsPlayer(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

// The massive stagger (G_Stagger), at most once a frame: block_vs_attack and attack_vs_block both run for one clash.
static qboolean WP_SaberStaggerOnce(gentity_t* ent)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.saberInFlight || PM_InKnockDown(&ent->client->ps))
	{
		return qfalse;
	}
	if (saber_stagger_frame[ent->s.number] == level.time)
	{
		return qtrue;
	}
	saber_stagger_frame[ent->s.number] = level.time;
	G_Stagger(ent);
	return qtrue;
}

// Guard break moment: a camera shake for the player who broke a guard (0 BP stagger or disarm) or whose guard was
// broken. (SP also slows time for 200 ms; MP can't slow one client's time.)
static void WP_SaberGuardBreakMoment(gentity_t* breaker, gentity_t* victim)
{
	if (WP_SaberIsPlayer(breaker))
	{
		G_StartStasisEffect_FORCE_LEVEL_1(breaker, MEF_NO_SPIN, 200, 0.3f, 0); // the climax of the duel, as SP (2026-12-16)
		CGCam_BlockShakeMP(breaker->s.origin, breaker, 0.6f, 250);
	}
	else if (WP_SaberIsPlayer(victim))
	{
		CGCam_BlockShakeMP(victim->s.origin, victim, 0.6f, 250);
	}
}

// Perfect block mash lockout (2026-11-10): a timed press (block held + attack pressed) opens the perfect block window
// (g_active.c). A press that parried nothing locks the window out for 500 ms after its window ended; a press in that
// time restarts the lockout. So mashing never gets a window, one well timed press does.
#define SABER_PERFECTBLOCK_LOCKOUT	500
static int saber_pb_press_time[MAX_GENTITIES];
static int saber_pb_window[MAX_GENTITIES];
static qboolean saber_pb_landed[MAX_GENTITIES];

// g_active.c: a new timed press. qtrue: open the perfect block window (window ms).
qboolean WP_SaberPerfectBlockPress(const gentity_t* ent, const int window)
{
	int n = 0;
	qboolean locked = qfalse;
	if (!ent)
	{
		return qfalse;
	}
	n = ent->s.number;
	locked = !saber_pb_landed[n] && saber_pb_press_time[n] > 0
		&& level.time < saber_pb_press_time[n] + saber_pb_window[n] + SABER_PERFECTBLOCK_LOCKOUT
		&& saber_pb_press_time[n] <= level.time ? qtrue : qfalse;

	saber_pb_press_time[n] = level.time;
	saber_pb_window[n] = window;
	saber_pb_landed[n] = qfalse;

	if (locked && (d_blockinfo.integer || g_DebugSaberCombat.integer))
	{
		Com_Printf(S_COLOR_ORANGE"Perfect block press too soon after a missed one: no window\n");
	}
	return locked ? qfalse : qtrue;
}

static void WP_SaberPerfectBlockLanded(const gentity_t* blocker)
{
	if (blocker)
	{
		saber_pb_landed[blocker->s.number] = qtrue;
	}
}

// Bots (2026-11-10, as the saber NPCs; DH: a blocked bot may not swing again before the player has finished his block
// animation cycle): sab_beh_attack_vs_block notes when a swing was blocked; for 1.5 s after that, while the blocker is
// still in his parry, knockaway, reflect or block bounce (or a block is about to start), bot_update_input (ai_main.c)
// takes the bot's attack away.
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInReflect(int move);
static int saber_blocked_time[MAX_GENTITIES];
static int saber_blocked_by[MAX_GENTITIES];

static void WP_SaberAIBlockedNote(const gentity_t* attacker, const gentity_t* blocker)
{
	if (attacker && blocker)
	{
		saber_blocked_time[attacker->s.number] = level.time;
		saber_blocked_by[attacker->s.number] = blocker->s.number;
	}
}

qboolean WP_SaberBotBlockedWait(const gentity_t* bot)
{
	const gentity_t* blocker = NULL;
	const playerState_t* eps = NULL;
	int n = 0;
	if (!bot || !bot->client)
	{
		return qfalse;
	}
	n = bot->s.number;
	if (saber_blocked_time[n] <= 0 || saber_blocked_time[n] > level.time || level.time - saber_blocked_time[n] > 1500)
	{
		return qfalse;
	}
	blocker = &g_entities[saber_blocked_by[n]];
	if (!blocker->inuse || !blocker->client || blocker->health <= 0)
	{
		return qfalse;
	}
	eps = &blocker->client->ps;
	if (eps->saberBlocked != BLOCKED_NONE && eps->saberBlocked != BLOCKED_PARRY_BROKEN)
	{//his block is about to start
		return qtrue;
	}
	return PM_SaberInParry(eps->saberMove) || PM_SaberInKnockaway(eps->saberMove)
		|| PM_SaberInReflect(eps->saberMove) || PM_SaberInBounce(eps->saberMove) ? qtrue : qfalse;
}

// A perfect-blocked NPC / bot (DH): always the massive stagger; worn out (fatigue 13+) a 1 in 3 chance to lose the
// saber instead. Players keep the heavy slow bounce (fatigue 13+: a mishap).
static void WP_SaberAIPerfectBlocked(gentity_t* attacker, gentity_t* blocker)
{
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_THIRTEEN && !Q_irand(0, 2))
	{
		sab_beh_saber_should_be_disarmed_attacker(attacker, blocker);
		WP_SaberGuardBreakMoment(blocker, attacker);
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_RED"Perfect blocked worn out NPC / bot lost his saber\n");
		}
	}
	else
	{
		WP_SaberStaggerOnce(attacker);
		attacker->client->ps.userInt3 |= 1 << FLAG_MBLOCKBOUNCE;
		if (d_attackinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_YELLOW"Perfect blocked NPC / bot staggered\n");
		}
	}
}

static void WP_SaberPerfectParryBonus(gentity_t* blocker, gentity_t* attacker)
{
	WP_SaberPerfectBlockLanded(blocker); // the press parried something: no mash lockout
	if (!g_saberPerfectParry.integer || !blocker->client || !attacker->client)
	{
		return;
	}
	if (WP_SaberHeavySwing(attacker))
	{
		PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_FIVE);
	}
	if (attacker->client->ps.fd.blockPoints <= 0 && WP_SaberStaggerOnce(attacker))
	{
		WP_SaberGuardBreakMoment(blocker, attacker);
		if (d_blockinfo.integer || g_DebugSaberCombat.integer)
		{
			Com_Printf(S_COLOR_CYAN"Perfect parry: guard break, attacker out of block points\n");
		}
	}
	blocker->client->ps.saberRiposteTime = level.time + 500;
	blocker->client->ps.userInt3 |= 1 << FLAG_RIPOSTEREADY;
	blocker->client->ps.userInt3 &= ~(1 << FLAG_RIPOSTE);
	WP_SaberAITauntSet(blocker, attacker); // an NPC that perfect-parried a player may taunt him (g_saberAITactics)
}

// Every frame after Pmove (g_active.c ClientThink_real): the riposte window lasts 500 ms, the riposte swing 1.5 s at most.
void G_SaberRiposteUpdate(gentity_t* ent)
{
	playerState_t* ps = NULL;
	if (!ent || !ent->client)
	{
		return;
	}
	ps = &ent->client->ps;
	if (!g_saberPerfectParry.integer)
	{
		ps->userInt3 &= ~(1 << FLAG_RIPOSTEREADY | 1 << FLAG_RIPOSTE);
		ps->saberRiposteTime = 0;
		return;
	}
	if (ps->userInt3 & 1 << FLAG_RIPOSTEREADY)
	{
		if (ps->saberRiposteTime <= level.time)
		{
			ps->userInt3 &= ~(1 << FLAG_RIPOSTEREADY);
			ps->saberRiposteTime = 0;
		}
	}
	else if (ps->userInt3 & 1 << FLAG_RIPOSTE)
	{
		if (ps->saberRiposteTime >= 0)
		{
			ps->saberRiposteTime = -(level.time + 1500); // the riposte swing started this frame
		}
		else if (-ps->saberRiposteTime <= level.time)
		{
			ps->userInt3 &= ~(1 << FLAG_RIPOSTE);
			ps->saberRiposteTime = 0;
		}
	}
	else
	{
		ps->saberRiposteTime = 0;
	}
}

static qboolean sab_beh_attack_vs_block_body(
	gentity_t* attacker,
	gentity_t* blocker,
	const int saberNum,
	const int bladeNum,
	vec3_t hit_loc
)
{
	// If the attack is blocked – (I'm the attacker)
	const qboolean accurate_parry =
		g_accurate_blocking(blocker, attacker, hit_loc); // Perfect normal blocking

	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse; // Normal blocking

	// a riposte swing can't be perfect-parried (g_saberPerfectParry, 2026-11-09)
	const qboolean m_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) && !WP_SaberRiposteSwingActive(attacker) ? qtrue : qfalse; // Perfect blocking

	const qboolean is_holding_block_button_and_attack = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse; // Active blocking

	const qboolean npc_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse; // NPC blocking

	const qboolean atkfake = ((attacker->client->ps.userInt3 & (1 << FLAG_ATTACKFAKE)) != 0) ? qtrue : qfalse;

	// ------------------------------------------------------------
	// UNBLOCKABLE ATTACKS
	// ------------------------------------------------------------
	if (PM_SaberInnonblockableAttack(attacker->client->ps.torsoAnim))
	{
		// Perfect blocking vs unblockable
		if (m_blocking)
		{
			// 2026-11-10 (DH, as SJE): a perfect-blocked unblockable attack (kata) gives the attacker the massive
			// stagger and a big stamina (fatigue) loss; item 318: he is disarmed too. sab_beh_block_vs_attack ran the perfect
			// parry bonus.
			// item 318 (DH): the attacker is disarmed (a saber that can't be disarmed: the stagger only)
			if ((attacker->client->saber[0].saberFlags & SFL_NOT_DISARMABLE) || attacker->client->ps.saberInFlight
				|| !sab_beh_saber_should_be_disarmed_attacker(attacker, blocker)) // stagger + saber knocked out of his hand
			{
				WP_SaberStaggerOnce(attacker);
			}
			PM_AddFatigue(&attacker->client->ps, SABER_UNBLOCKABLE_PB_FP); // high stamina loss
			attacker->client->ps.saberFatigueChainCount += SABER_UNBLOCKABLE_PB_FATIGUE;
			if (attacker->client->ps.saberFatigueChainCount > MISHAPLEVEL_MAX)
			{
				attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MAX;
			}

			// Attacker knows he was blocked
			attacker->client->ps.saberEventFlags |= SEF_BLOCKED;

			// Remove damage
			WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			// as SJE: a perfect parry of an unblockable swing punishes the attacker's block points (g_saberPerfectParry)
			if (g_saberPerfectParry.integer)
			{
				PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_TEN); //BP Punish Attacker
			}
			WP_SaberAIBlockedNote(attacker, blocker);
			if (d_attackinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_CYAN"Unblockable attack perfect blocked: attacker disarmed + staggered, +8 fatigue, -25 stamina\n");
			}
		}
		else
		{
			// Truly unblockable
			if (d_attackinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_MAGENTA "Attacker must be Unblockable\n");
			}

			attacker->client->ps.saberEventFlags &= ~SEF_BLOCKED;
		}
	}

	// ------------------------------------------------------------
	// BLOCKER IS ALSO ATTACKING
	// ------------------------------------------------------------
	else if (PM_SaberInNonIdleDamageMove(&blocker->client->ps, blocker->localAnimIndex))
	{
		if ((d_attackinfo.integer || g_DebugSaberCombat.integer) &&
			!(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "Both Attacker and Blocker are now attacking\n");
		}

		sab_beh_attack_vs_attack(attacker, blocker);
	}

	// ------------------------------------------------------------
	// ATTACKER IN SUPER BREAK WIN ANIM
	// ------------------------------------------------------------
	else if (PM_SuperBreakWinAnim(attacker->client->ps.torsoAnim))
	{
		// Attacker attempted a superbreak and hit someone who could block it
		sab_beh_add_balance(attacker, MPCOST_PARRIED);

		sab_beh_animate_heavy_slow_bounce_attacker(attacker);

		sab_beh_add_balance(blocker, -MPCOST_PARRIED);

		if ((d_attackinfo.integer || g_DebugSaberCombat.integer) &&
			!(blocker->r.svFlags & SVF_BOT))
		{
			Com_Printf(S_COLOR_YELLOW "Attacker Super break win / fail\n");
		}
	}

	// ------------------------------------------------------------
	// ATTACK FAKE
	// ------------------------------------------------------------
	else if (atkfake)
	{
		// Attacker faked but it was blocked here
		if (m_blocking || npc_blocking)
		{
			// Defender parried the attack fake
			WP_SaberPerfectBlockLanded(blocker); // no mash lockout (2026-11-10)
			WP_SaberAIBlockedNote(attacker, blocker);
			sab_beh_add_balance(attacker, MPCOST_PARRIED_ATTACKFAKE);

			if (npc_blocking)
			{
				attacker->client->ps.userInt3 |= (1 << FLAG_BLOCKED);
			}
			else
			{
				attacker->client->ps.userInt3 |= (1 << FLAG_PARRIED);
			}

			sab_beh_add_balance(blocker, MPCOST_PARRYING_ATTACKFAKE);
			sab_beh_add_mishap_Fake_attacker(attacker, blocker);
			PM_AddFatigue(&blocker->client->ps, FPCOST_PARRYING_PURE); //parrying fatigue in force for parrying an attack fake

			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "Attackers Attack Fake was P-Blocked\n");
			}
		}
		else
		{
			// Defender stands a good chance of having their defense broken
			sab_beh_add_balance(attacker, -MPCOST_PARRIED);

			if (WP_SaberLockChance(qtrue) && WP_SabersCheckLock(attacker, blocker))
			{
				attacker->client->ps.userInt3 |= (1 << FLAG_SABERLOCK_ATTACKER);
				attacker->client->ps.saberBlocked = BLOCKED_NONE;
				blocker->client->ps.saberBlocked = BLOCKED_NONE;
			}

			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "Attacker forced a saberlock\n");
			}
		}
	}

	// ------------------------------------------------------------
	// STANDARD ATTACK
	// ------------------------------------------------------------
	else
	{
		// Any active blocking type
		if (accurate_parry || blocking || m_blocking ||
			is_holding_block_button_and_attack || npc_blocking)
		{
			if (m_blocking || is_holding_block_button_and_attack || npc_blocking)
			{
				if (npc_blocking &&
					blocker->client->ps.fd.blockPoints >= BLOCKPOINTS_MISSILE &&
					attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HUDFLASH &&
					saber_stagger_frame[attacker->s.number] != level.time && // already staggered by this clash (2026-11-10)
					!Q_irand(0, 4))
				{
					// 20% chance
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);
					attacker->client->ps.userInt3 |= (1 << FLAG_MBLOCKBOUNCE);
				}
				else
				{
					attacker->client->ps.userInt3 |= (1 << FLAG_BLOCKED);
				}

				if (!(attacker->r.svFlags & SVF_BOT))
				{
					CGCam_BlockShakeMP(attacker->s.origin, attacker, 0.45f, 100);
				}
			}
			else
			{
				attacker->client->ps.userInt3 |= (1 << FLAG_PARRIED);
			}

			if (!m_blocking && saber_stagger_frame[attacker->s.number] != level.time) // not when this clash staggered him (2026-11-10)
			{
				sab_beh_attack_blocked(attacker, blocker, qfalse);
			}

			sab_beh_add_balance(blocker, -MPCOST_PARRIED);
			WP_SaberAIBlockedNote(attacker, blocker); // 2026-11-10: bots wait for his block to finish

			if ((d_attackinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(S_COLOR_YELLOW "Attackers Attack was Blocked\n");
			}
		}
		else
		{
			// Backup in case something was missed
			if (!m_blocking)
			{
				if (PM_SaberInnonblockableAttack(blocker->client->ps.torsoAnim))
				{
					sab_beh_animate_heavy_slow_bounce_attacker(attacker);
					sab_beh_add_balance(blocker, -MPCOST_PARRIED);

					if (d_attackinfo.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf(S_COLOR_ORANGE "Attack an Unblockable attack\n");
					}
				}
				else
				{
					sab_beh_attack_blocked(attacker, blocker, qtrue);

					G_Stagger(blocker);

					if (d_attackinfo.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf(
							S_COLOR_ORANGE
							"Attacker All the rest of the types of contact\n"
						);
					}
				}
			}
		}
	}

	return qtrue;
}

void WP_SaberWearOnBlock(gentity_t* blocker, const gentity_t* attacker);

// Adaptive duel AI (g_saberAIAdapt 1, 2026-11-09, as SJE SP): saber NPCs and bots remember each player's last 6 basic
// swing directions. When a player starts a swing he has already used at least twice in those 6, a blocking NPC / bot
// may read it and perfect-block it (the same perfect block as a player's, with the bounce and the block point cost).
// The chance grows with every repeat and with the difficulty, up to 60%; mixing up the swings avoids it. Each NPC / bot
// can do this once every 6 s (easy) to 3 s (hardest), so it is never spammed. Riposte swings are never read.
#define SABER_ADAPT_HISTORY 6
static int saber_adapt_hist[MAX_CLIENTS][SABER_ADAPT_HISTORY];
static int saber_adapt_read_time[MAX_CLIENTS];
static int saber_adapt_npc_next[MAX_GENTITIES];

// PM_SetSaberMove (bg_saber.c, game side): a player starts a new attack
// g_saberAIAdaptTypes (2026-11-22, AI audit item 21; archived, 1 = on): the adaptive read (g_saberAIAdapt) also counts
// the player's lunge, jump / flip attacks (DFAs) and back attacks, not only the 7 basic swing directions, so a player
// who keeps opening with the same lunge or DFA gets read and perfect-blocked now and then. Katas stay unreadable.
static qboolean WP_SaberAIAdaptSpecial(const int move)
{
	if (!g_saberAIAdaptTypes.integer)
	{
		return qfalse;
	}
	switch (move)
	{
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_A_BACKSTAB:
	case LS_A_BACK:
	case LS_A_BACK_CR:
		return qtrue;
	default:
		return qfalse;
	}
}

void WP_SaberAIAdaptRecord(const int clientNum, const int move)
{
	int repeats = 0, chance = 0, i = 0;
	if (clientNum >= 0 && clientNum < MAX_CLIENTS && WP_SaberAIIsHuman(&g_entities[clientNum]))
	{
		WP_SaberAISwingNote(clientNum); // spam punish (2026-11-22)
	}
	if (!g_saberAIAdapt.integer || clientNum < 0 || clientNum >= MAX_CLIENTS || !WP_SaberAIIsHuman(&g_entities[clientNum]))
	{
		return;
	}
	saber_adapt_read_time[clientNum] = 0;
	if ((move < LS_A_TL2BR || move > LS_A_T2B) && !WP_SaberAIAdaptSpecial(move))
	{
		return; // the 7 basic swing directions, and (g_saberAIAdaptTypes) lunges, DFAs and back attacks
	}
	for (i = 0; i < SABER_ADAPT_HISTORY; i++)
	{
		if (saber_adapt_hist[clientNum][i] == move)
		{
			repeats++;
		}
	}
	for (i = SABER_ADAPT_HISTORY - 1; i > 0; i--)
	{
		saber_adapt_hist[clientNum][i] = saber_adapt_hist[clientNum][i - 1];
	}
	saber_adapt_hist[clientNum][0] = move;
	if (repeats < 2)
	{
		return;
	}
	chance = (repeats - 1) * (10 + 5 * 2); // the reader's own skill is applied in WP_SaberAIAdaptRead
	if (chance > 60)
	{
		chance = 60;
	}
	if (Q_irand(0, 99) < chance)
	{
		saber_adapt_read_time[clientNum] = level.time + 1500;
	}
	if (g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_YELLOW"Adaptive AI: swing %d used %d times in the last %d, %d%% read chance -> %s\n", move, repeats,
			SABER_ADAPT_HISTORY, chance, saber_adapt_read_time[clientNum] ? "READ" : "not read");
	}
}

// Has a blocking saber NPC / bot read this swing of attacker? Used once: the read is spent by the perfect block.
static qboolean WP_SaberAIAdaptRead(const gentity_t* blocker, const gentity_t* attacker)
{
	int b = 0, skill = 0;
	if (!g_saberAIAdapt.integer || !WP_SaberAIIsAI(blocker) || !WP_SaberAIIsHuman(attacker)
		|| WP_SaberRiposteSwingActive(attacker))
	{
		return qfalse;
	}
	if (saber_adapt_read_time[attacker->s.number] <= level.time)
	{
		return qfalse;
	}
	b = blocker->s.number;
	if (b < 0 || b >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (saber_adapt_npc_next[b] > level.time && saber_adapt_npc_next[b] - level.time <= 6000)
	{
		return qfalse; // this NPC / bot read a swing a moment ago (the 6000 check drops stale times after a map restart)
	}
	skill = WP_SaberAISkill(blocker);
	if (skill < 2 && Q_irand(0, 3) >= 2 + skill)
	{
		return qfalse; // easier readers miss some reads (SP scales the read chance by skill: 10 + 5 x skill per repeat)
	}
	saber_adapt_read_time[attacker->s.number] = 0;
	saber_adapt_npc_next[b] = level.time + 6000 - 1000 * skill;
	return qtrue;
}

qboolean sab_beh_block_vs_attack(
	gentity_t* blocker,
	gentity_t* attacker,
	const int saberNum,
	const int bladeNum,
	vec3_t hit_loc
)
{
	// Early exits
	if (!blocker || !blocker->client || !attacker) {
		return qfalse;
	}

	if (Rosh_BeingHealed(blocker)) {
		return qfalse;
	}

	if (PM_SuperBreakLoseAnim(blocker->client->ps.torsoAnim) ||
		PM_SuperBreakWinAnim(blocker->client->ps.torsoAnim)) {
		return qfalse;
	}

	WP_SaberWearOnBlock(blocker, attacker); // breakable saber staffs

	//-(Im the blocker)
	const qboolean accurate_parry =
		g_accurate_blocking(blocker, attacker, hit_loc);

	const qboolean blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	// a riposte swing can't be perfect-parried (g_saberPerfectParry, 2026-11-09)
	const qboolean m_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_PERFECTBLOCKING)) != 0) && !WP_SaberRiposteSwingActive(attacker) ? qtrue : qfalse;

	const qboolean is_holding_block_button_and_attack = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;

	const qboolean npc_blocking = ((blocker->client->ps.ManualBlockingFlags & (1 << MBF_NPCBLOCKING)) != 0) ? qtrue : qfalse;

	// ------------------------------------------------------------
	// NON‑UNBLOCKABLE ATTACKS
	// ------------------------------------------------------------
	if (!PM_SaberInnonblockableAttack(attacker->client->ps.torsoAnim))
	{
		// --------------------------------------------------------
		// LOW BP (<= 20)
		// --------------------------------------------------------
		if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FATIGUE)
		{
			// Very low BP (<= 10)
			if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_TEN)
			{
				if (sab_beh_ai_controlled(blocker)) // NPC / bot, as SP (an NPC lost his saber every time: 2026-12-23)
				{
					sab_beh_add_mishap_blocker(blocker, attacker);
				}
				else
				{
					SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
				}
				WP_SaberGuardBreakMoment(attacker, blocker); // 2026-11-10

				// The blocker recovers a little if he still holds his saber (a disarm already gives the disarmed
				// fighter these points). 2026-11-10 bug fix (as SP): this gave them to the attacker whenever he was a bot.
				if (!blocker->client->ps.saberInFlight)
				{
					WP_BlockPointsRegenerate(blocker, BLOCKPOINTS_FATIGUE);
				}

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(
						S_COLOR_CYAN
						"Blocker was disarmed with very low bp, recharge bp 20bp\n"
					);
				}

				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}
			else
			{
				g_fatigue_bp_knockaway(blocker);
				WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_DANGER, qfalse));

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker stagger drain 4 bp\n");
				}

				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}
		}

		// --------------------------------------------------------
		// NORMAL BP (> 20)
		// --------------------------------------------------------
		else
		{
			// ----------------------------------------------------
			// ACTIVE BLOCK (block + attack)
			// ----------------------------------------------------
			// Adaptive duel AI (g_saberAIAdapt, 2026-11-09): a blocking saber NPC / bot that read this swing perfect-blocks it
			const qboolean npc_read = WP_SaberAIAdaptRead(blocker, attacker);

			if (is_holding_block_button_and_attack || npc_read)
			{
				// PERFECT BLOCK
				if (m_blocking || npc_read)
				{
					WP_SaberMBlockDirection(blocker, hit_loc, qfalse);

					if (WP_SaberAIIsAI(attacker))
					{// 2026-11-10 (DH): a perfect-blocked NPC / bot is staggered
						WP_SaberAIPerfectBlocked(attacker, blocker);
					}
					else if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_THIRTEEN)
					{
						sab_beh_add_mishap_attacker(attacker, blocker);
					}
					else
					{
						sab_beh_animate_heavy_slow_bounce_attacker(attacker);
						attacker->client->ps.userInt3 |= (1 << FLAG_MBLOCKBOUNCE);
					}

					blocker->client->ps.userInt3 |= (1 << FLAG_PERFECTBLOCK);

					if (sab_beh_ai_controlled(blocker))
					{
						g_do_m_block_response(blocker);
					}

					if (!(blocker->r.svFlags & SVF_BOT))
					{
						if (d_slowmoaction.integer && WP_SaberIsPlayer(blocker))
						{
							G_StartStasisEffect_FORCE_LEVEL_1(blocker, MEF_NO_SPIN, 200, 0.3f, 0); // the perfect block, as SP (2026-12-16)
						}
						CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
					}

					G_Sound(
						blocker,
						CHAN_AUTO,
						G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3",
							Q_irand(1, 3)))
					);

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "Blocker Perfect blocked reward 15\n");
					}

					blocker->client->ps.saberEventFlags |= SEF_PARRIED;
					attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
					WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);

					WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FIFTEEN);//SAC Reward blocker
					sab_beh_add_balance(blocker, -MPCOST_MBLOCKED); //SAC Reward blocker

					if (WP_SaberAIIsAI(attacker))
					{
						PM_AddBlockFatigue(&attacker->client->ps, SABER_AI_PERFECTBLOCKED_BP); //BP Punish Attacker (2026-11-10, DH: 30, was 20; NPCs too)
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker (bug fix 2026-11-10: was BLOCKPOINTS_TEN, a block point value: +10 of the 15 fatigue levels)
					}
					else
					{
						PM_AddBlockFatigue(&attacker->client->ps, BLOCKPOINTS_TEN); //BP Punish Attacker
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
					}
					WP_SaberPerfectParryBonus(blocker, attacker); // g_saberPerfectParry (2026-11-09)
				}

				// ------------------------------------------------
				// SPAM BLOCK + ATTACK
				// ------------------------------------------------
				else
				{
					if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF)
					{
						WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
					}
					else if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) || // SS_BLASTER
						attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
					{
						WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
					}
					else
					{
						WP_SaberBlockNonRandom_MD(blocker, hit_loc, qfalse); // SP WP_SaberParry (MD modes)
					}

					if (sab_beh_ai_controlled(attacker))
					{
						sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
					}

					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_FIVE, qfalse));

					if (!(blocker->r.svFlags & SVF_BOT))
					{
						CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
					}

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "Blocker Spamming block + attack cost 5\n");
					}

					blocker->client->ps.saberEventFlags |= SEF_PARRIED;
					attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
					WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
				}
			}

			// ----------------------------------------------------
			// HOLDING BLOCK ONLY (spamming block)
			// ----------------------------------------------------
			else if (blocking && !is_holding_block_button_and_attack)
			{
				if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_HALF)
				{
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
				}
				else if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) || // SS_BLASTER
					attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
				{
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);
				}
				else
				{
					WP_SaberBlockBolt_MD(blocker, hit_loc, qfalse); // SP WP_SaberBlockedBounceBlock
				}

				if (!(blocker->r.svFlags & SVF_BOT))
				{
					CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
				}

				if (!sab_beh_ai_controlled(blocker))
				{
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_FIVE, qfalse));
				}

				if (attacker->NPC && !G_ControlledByPlayer(attacker)) //NPC only
				{
					if (attacker->client->ps.fd.blockPoints <= BLOCKPOINTS_FATIGUE)
					{
						WP_BlockPointsRegenerate(attacker, BLOCKPOINTS_FATIGUE);
					}
					else
					{
						WP_BlockPointsRegenerate(attacker, BLOCKPOINTS_TEN);
					}
				}

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(
						S_COLOR_CYAN
						"Blocker Holding block button only (spamming block) cost 5\n"
					);
				}

				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}

			// ----------------------------------------------------
			// ACCURATE PARRY / NPC PARRY
			// ----------------------------------------------------
			else if (accurate_parry || npc_blocking)
			{
				if ((attacker->client->ps.fd.saberAnimLevel == SS_DESANN || attacker->client->ps.fd.saberAnimLevel == SS_BLASTER) || // SS_BLASTER
					attacker->client->ps.fd.saberAnimLevel == SS_STRONG)
				{
					int heavy_cost = 0;
					WP_SaberFatiguedParryDirection(blocker, hit_loc, qfalse);

					// 2026-11-10 bug fix: blocking a heavy style cost nothing here. Now it costs the normal block
					// cost for the blocker's block points plus 2.
					if (WP_SaberAIIsAI(blocker))
					{
						heavy_cost = blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FOURTY ? BLOCKPOINTS_FIVE
							: blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_MISSILE ? BLOCKPOINTS_DANGER : BLOCKPOINTS_THREE;
					}
					else
					{
						heavy_cost = blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FOURTY ? BLOCKPOINTS_FAIL : BLOCKPOINTS_THREE;
					}
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, heavy_cost + 2, qfalse));

					if (d_blockinfo.integer || g_DebugSaberCombat.integer)
					{
						Com_Printf(S_COLOR_CYAN"Blocked a heavy style, cost %d\n", heavy_cost + 2);
					}
				}
				else if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_MISSILE)
				{
					if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FOURTY)
					{
						WP_SaberFatigueDirection(blocker, hit_loc, qfalse); // SP WP_SaberNPCFatiguedParry

						if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
							!(blocker->r.svFlags & SVF_BOT))
						{
							Com_Printf(S_COLOR_CYAN "NPC Fatigued Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberAIIsAI(blocker) ? BLOCKPOINTS_FIVE : BLOCKPOINTS_FAIL, qfalse)); // 2026-11-10: NPC / bot 5
					}
					else
					{
						WP_SaberBlockNonRandom_MD(blocker, hit_loc, qfalse); // SP WP_SaberNPCParry

						if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
							!(blocker->r.svFlags & SVF_BOT))
						{
							Com_Printf(S_COLOR_CYAN "NPC normal Parry\n");
						}

						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, WP_SaberAIIsAI(blocker) ? BLOCKPOINTS_DANGER : BLOCKPOINTS_THREE, qfalse)); // 2026-11-10: NPC / bot 4
					}
				}
				else
				{
					WP_SaberMBlockDirectionNPC(blocker, hit_loc, qfalse); // SP WP_SaberNPCMBlock

					if (sab_beh_ai_controlled(blocker))
					{
						g_do_m_block_response(blocker);
					}

					if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
						!(blocker->r.svFlags & SVF_BOT))
					{
						Com_Printf(S_COLOR_CYAN "NPC good Parry\n");
					}

					if (blocker->r.svFlags & SVF_BOT)
					{
						if (blocker->client->ps.fd.blockPoints <= BLOCKPOINTS_FULL)
						{
							WP_BlockPointsRegenerate(blocker, BLOCKPOINTS_TEN);
						}
					}
					else
					{
						WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_THREE, qfalse));
					}
				}

				G_Sound(
					blocker,
					CHAN_AUTO,
					G_SoundIndex(va("sound/weapons/saber/saber_goodparry%d.mp3",
						Q_irand(1, 3))));

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker Other types of block and npc,s\n");
				}

				blocker->client->ps.saberEventFlags |= SEF_PARRIED;
				attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
				WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);
			}

			// ----------------------------------------------------
			// FAILED BLOCK (not holding block)
			// ----------------------------------------------------
			else
			{
				sab_beh_add_mishap_blocker(blocker, attacker);

				if (!sab_beh_ai_controlled(blocker))
				{
					WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, BLOCKPOINTS_TEN, qfalse));
				}

				if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
					!(blocker->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_CYAN "Blocker Not holding block drain 10\n");
				}
			}
		}

		// 2026-11-10: a blocked riposte (the counter after a perfect parry) costs the blocker 5 block points more
		if (WP_SaberRiposteSwingActive(attacker) && (blocker->client->ps.saberEventFlags & SEF_PARRIED))
		{
			WP_SaberBlockerBlockPoints(blocker, SABER_RIPOSTE_BLOCK_BP);
			if (d_blockinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_CYAN"Blocked a riposte, extra cost 5\n");
			}
		}
	}

	// ------------------------------------------------------------
	// UNBLOCKABLE ATTACKS
	// ------------------------------------------------------------
	else
	{
		if (m_blocking) // Perfect block vs unblockable
		{
			if (!(blocker->r.svFlags & SVF_BOT))
			{
				if (d_slowmoaction.integer && WP_SaberIsPlayer(blocker))
				{
					G_StartStasisEffect_FORCE_LEVEL_1(blocker, MEF_NO_SPIN, 200, 0.3f, 0); // the perfect block, as SP (2026-12-16)
				}
				CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.45f, 100);
			}

			blocker->client->ps.userInt3 |= (1 << FLAG_PERFECTBLOCK);

			G_Sound(
				blocker,
				CHAN_AUTO,
				G_SoundIndex(va("sound/weapons/saber/saber_perfectblock%d.mp3",
					Q_irand(1, 3)))
			);

			if ((d_blockinfo.integer || g_DebugSaberCombat.integer) &&
				!(blocker->r.svFlags & SVF_BOT))
			{
				Com_Printf(
					S_COLOR_MAGENTA
					"Blocker Perfect blocked an Unblockable attack reward 15\n"
				);
			}

			blocker->client->ps.saberEventFlags |= SEF_PARRIED;
			attacker->client->ps.saberEventFlags |= SEF_BLOCKED;
			WP_SaberClearDamageForEntNum(attacker, blocker->s.number, saberNum, bladeNum);

			WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FIFTEEN);
			PM_AddBlockFatigue(&attacker->client->ps, WP_SaberAIIsAI(attacker) ? SABER_AI_PERFECTBLOCKED_BP : BLOCKPOINTS_TEN); //BP Punish Attacker (NPC / bot 30, 2026-11-10)
			sab_beh_add_balance(blocker, -MPCOST_MBLOCKED); //SAC Reward blocker
			sab_beh_add_balance(attacker, MPCOST_MBLOCKED); //SAC Punish attacker
			WP_SaberPerfectParryBonus(blocker, attacker); // g_saberPerfectParry (2026-11-09)
			// the attacker's massive stagger and stamina loss: sab_beh_attack_vs_block
		}
		else
		{
			if (blocker->client->ps.fd.blockPoints < BLOCKPOINTS_TEN)
			{
				SabBeh_SaberShouldBeDisarmedBlocker(blocker, attacker);
				WP_BlockPointsRegenerate_over_ride(blocker, BLOCKPOINTS_FATIGUE);
				WP_SaberGuardBreakMoment(attacker, blocker);
			}
			else
			{
				// 2026-11-10 (DH): blocking an unblockable attack (kata) without a perfect block gives the blocker
				// the massive stagger and a big block point loss (was a knockaway and 10)
				if (!WP_SaberStaggerOnce(blocker))
				{
					g_fatigue_bp_knockaway(blocker);
				}
				WP_SaberBlockerBlockPoints(blocker, WP_ClassBlockPointCost(blocker, SABER_UNBLOCKABLE_BLOCK_BP, qfalse));
				if (WP_SaberIsPlayer(blocker))
				{
					CGCam_BlockShakeMP(blocker->s.origin, blocker, 0.6f, 250);
				}
			}

			if (d_blockinfo.integer || g_DebugSaberCombat.integer)
			{
				Com_Printf(S_COLOR_MAGENTA "Blocker can not block Unblockable\n");
			}

			blocker->client->ps.saberEventFlags &= ~SEF_PARRIED;
		}
	}

	return qtrue;
}

/////////Functions//////////////
//
/////////////////////// 2026 new build ////////////////////////////////

/*
-------------------------
Breakable saber staffs (saber wear) - the same rules as SP

A saber with brokenSaber1 in its .sab (Academy_staff_1, dual_1) wears down in a fight and breaks into its
brokenSaber1 (right hand) / brokenSaber2 (left hand; "none": one half). Wear 0-100 in ps.stats[STAT_SABER_WEAR]
(the HUD tints the saber style icon by it). g_saberBreaking: 0 off, 1 NPCs only, 2 everyone. Boss NPCs never break.
Wear: a hit on the hilt 20; blocking a heavy attack (strong / desann / tavion style, a special, unblockable) 4, medium
2, fast 1; a perfect block 0. x2 with no block points, x2 the attacker's Sith sword, x1.5 the attacker's saber
damageScale > 1, x1.5 the attacker's Force Rage. Recovers 1 a second after 8 s without wear, but once under 25 left
(cracked, wear > 75) never back above 25. At 100 it breaks at the end of the swing: sparks, the pieces, a stagger -
or from a heavy hit a knockdown and the right-hand half knocked away (Force pull / pick it up for dual again). Saber
damage is halved for 1.5 s after a break. A player gets the staff back when they respawn (userinfo is not changed).
-------------------------
*/
#define SABERWEAR_BREAK			100
#define SABERWEAR_BREAK_HEAVY	101
#define SABERWEAR_CRACKED		75
#define SABERWEAR_RECOVER_DELAY	8000

extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInAttack(int move);
extern qboolean BG_SabersOff(const playerState_t* ps);
extern qboolean G_SetSaber(const gentity_t* ent, int saberNum, const char* saber_name, qboolean siege_override);
extern void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);
extern void G_SaberModelSetupAll(const gentity_t* ent);

static qboolean WP_SaberWearBoss(const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_DESANN:
	case CLASS_TAVION:
	case CLASS_LUKE:
	case CLASS_KYLE:
	case CLASS_ALORA:
	case CLASS_VADER:
	case CLASS_YODA:
		return qtrue;
	default:
		return qfalse;
	}
}

// this one's saber can wear down and break
qboolean WP_SaberBreakable(const gentity_t* ent)
{
	if (!ent || !ent->client || ent->health <= 0 || g_saberBreaking.integer <= 0)
	{
		return qfalse;
	}
	if (g_saberBreaking.integer == 1 && ent->s.number < MAX_CLIENTS)
	{
		return qfalse;
	}
	if (ent->client->ps.weapon != WP_SABER || ent->client->saber[1].model[0])
	{
		return qfalse;
	}
	if (!ent->client->saber[0].brokenSaber1[0])
	{
		return qfalse;
	}
	return WP_SaberWearBoss(ent) ? qfalse : qtrue;
}

static void WP_SaberWearAdd(gentity_t* victim, const gentity_t* attacker, float amount, const qboolean heavy)
{
	if (!WP_SaberBreakable(victim))
	{
		return;
	}
	playerState_t* ps = &victim->client->ps;
	if (ps->saberInFlight || ps->saberLockTime > level.time)
	{
		return;
	}
	if (attacker && attacker->client)
	{
		if (attacker->client->saber[0].type == SABER_SITH_SWORD)
		{
			amount *= 2.0f;
		}
		if (attacker->client->saber[0].damageScale > 1.0f)
		{
			amount *= 1.5f;
		}
		if (attacker->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
		{
			amount *= 1.5f;
		}
	}
	if (ps->fd.blockPoints <= BLOCKPOINTS_FATIGUE)
	{
		amount *= 2.0f;
	}
	int wear = ps->stats[STAT_SABER_WEAR];
	if (wear < SABERWEAR_BREAK)
	{
		wear += (int)(amount + 0.999f);
	}
	if (wear >= SABERWEAR_BREAK)
	{
		wear = heavy || wear == SABERWEAR_BREAK_HEAVY ? SABERWEAR_BREAK_HEAVY : SABERWEAR_BREAK;
	}
	ps->stats[STAT_SABER_WEAR] = wear;
	victim->client->saberWearTimer = SABERWEAR_RECOVER_DELAY;
}

// the blocker's saber takes the attack (sab_beh_block_vs_attack)
void WP_SaberWearOnBlock(gentity_t* blocker, const gentity_t* attacker)
{
	if (!attacker || !attacker->client || !WP_SaberBreakable(blocker))
	{
		return;
	}
	const playerState_t* bps = &blocker->client->ps;
	const playerState_t* aps = &attacker->client->ps;
	const qboolean unblockable = PM_SaberInnonblockableAttack(aps->torsoAnim);

	if (!unblockable
		&& bps->ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING
		&& bps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK
		&& bps->fd.blockPoints > BLOCKPOINTS_FATIGUE)
	{
		return; // a perfect block: no wear
	}
	float amount = 0.0f;
	qboolean heavy = qfalse;
	if (unblockable || PM_SaberInSpecialAttack(aps->torsoAnim))
	{
		amount = 4.0f;
		heavy = qtrue;
	}
	else
	{
		switch (aps->fd.saberAnimLevel)
		{
		case SS_STRONG:
		case SS_DESANN:
		case SS_BLASTER: // SS_BLASTER
		case SS_TAVION:
			amount = 4.0f;
			heavy = qtrue;
			break;
		case SS_MEDIUM:
			amount = 2.0f;
			break;
		default:
			amount = 1.0f;
			break;
		}
	}
	WP_SaberWearAdd(blocker, attacker, amount, heavy);
}

// a saber trace just hit victim's ghoul2 (G_G2TraceCollide): wear if it hit the hilt of a breakable saber
void WP_SaberWearHiltTrace(gentity_t* victim, const gentity_t* attacker)
{
	char surf_name[MAX_QPATH] = { 0 };

	if (!victim || !victim->client || !victim->ghoul2 || !attacker || !attacker->client || attacker == victim)
	{
		return;
	}
	gclient_t* client = victim->client;
	if (client->g2LastSurfaceTime != level.time || client->g2LastSurfaceModel <= G2MODEL_PLAYER
		|| client->saberWearHiltDebounce > level.time || !WP_SaberBreakable(victim))
	{
		return;
	}
	surf_name[0] = 0;
	trap->G2API_GetSurfaceName(victim->ghoul2, client->g2LastSurfaceHit, client->g2LastSurfaceModel, surf_name);
	if (!surf_name[0] || (Q_stricmpn("w_", surf_name, 2) && Q_stricmpn("saber", surf_name, 5) && Q_stricmp("cylinder01", surf_name)))
	{
		return;
	}
	client->saberWearHiltDebounce = level.time + 500;
	WP_SaberWearAdd(victim, attacker, attacker->client->saber[0].type == SABER_SITH_SWORD ? 40.0f : 20.0f, qtrue);
}

extern int NPC_SaberConfigIndex(const gentity_t* npc, int saberNum); // (2026-12-16) NPC_stats.c: name + colours

// swap the staff for its broken pieces: brokenSaber1 in the right hand, brokenSaber2 in the left, dual style
static qboolean WP_SaberWearSwap(gentity_t* ent)
{
	gclient_t* client = ent->client;
	char piece1[SABER_NAME_LENGTH] = { 0 };
	char piece2[SABER_NAME_LENGTH] = { 0 };
	const saber_colors_t color1 = client->saber[0].blade[0].color;
	const saber_colors_t color2 = client->saber[0].numBlades > 1 ? client->saber[0].blade[1].color : color1;

	Q_strncpyz(piece1, client->saber[0].brokenSaber1, sizeof piece1);
	Q_strncpyz(piece2, client->saber[0].brokenSaber2[0] ? client->saber[0].brokenSaber2 : "none", sizeof piece2);
	if (!piece1[0])
	{
		return qfalse;
	}

	if (ent->s.number < MAX_CLIENTS)
	{
		// pers.saber1/2 + the configstring: every client sees the pieces (the colours are the player's color1/color2)
		G_SetSaber(ent, 0, piece1, qtrue);
		G_SetSaber(ent, 1, piece2, qtrue);
		client_userinfo_changed(ent->s.number);
	}
	else
	{
		WP_SetSaber(ent->s.number, client->saber, 0, piece1);
		WP_SetSaber(ent->s.number, client->saber, 1, piece2);
	}
	for (int i = 0; i < MAX_BLADES; i++)
	{
		client->saber[0].blade[i].color = color1;
		client->saber[1].blade[i].color = color2;
	}
	if (ent->s.number >= MAX_CLIENTS)
	{
		// (2026-12-16) the pieces with the staff's colours for the cgame (NPC_stats.c NPC_SaberConfigIndex)
		ent->s.npcSaber1 = NPC_SaberConfigIndex(ent, 0);
		ent->s.npcSaber2 = client->saber[1].model[0] ? NPC_SaberConfigIndex(ent, 1) : 0;
	}
	G_SaberModelSetupAll(ent);

	if (client->saber[1].model[0])
	{
		client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = client->ps.fd.saberDrawAnimLevel = SS_DUAL;
		client->saberCycleQueue = SS_DUAL;
	}
	return qtrue;
}

static void WP_SaberWearBreak(gentity_t* ent, const qboolean heavy)
{
	gclient_t* client = ent->client;
	vec3_t fwd = { 0 }, push = { 0 }, org = { 0 }, up = { 0, 0, 1 };

	client->ps.stats[STAT_SABER_WEAR] = 0;
	client->saberWearTimer = 0;

	VectorCopy(client->lastSaberBase_Always, org);
	G_PlayEffectID(G_EffectIndex("sparks/spark_explosion"), org, up);
	G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saberoffquick.mp3"));

	if (!WP_SaberWearSwap(ent))
	{
		return;
	}
	client->saberBreakSafeTime = level.time + 1500;

	AngleVectors(client->ps.viewangles, fwd, NULL, NULL);
	fwd[2] = 0;
	VectorNormalize(fwd);
	VectorScale(fwd, -1.0f, push);
	if (client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		if (heavy)
		{
			// knocked down, the right-hand half knocked away
			G_Knockdown(ent, ent, push, 300, qtrue);
			if (client->saber[1].model[0] && client->ps.saberEntityNum)
			{
				vec3_t throw_vel = { 0 };
				VectorScale(push, 150.0f, throw_vel);
				throw_vel[2] = 350.0f;
				WP_saberKnockOutOfHand(&g_entities[client->ps.saberEntityNum], ent, throw_vel);
			}
		}
		else
		{
			VectorMA(client->ps.velocity, 150.0f, push, client->ps.velocity);
			G_Stagger(ent);
		}
	}
	else
	{
		VectorMA(client->ps.velocity, heavy ? 300.0f : 150.0f, push, client->ps.velocity);
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		trap->SendServerCommand(ent->s.number, "cp \"Your saber staff broke!\"");
	}
}

// every client think: recovery, the cracked sparks, the break when it is due
void WP_SaberWearThink(gentity_t* ent, const int msec)
{
	if (!ent || !ent->client)
	{
		return;
	}
	gclient_t* client = ent->client;
	playerState_t* ps = &client->ps;
	if (!WP_SaberBreakable(ent))
	{
		ps->stats[STAT_SABER_WEAR] = 0;
		client->saberWearTimer = 0;
		return;
	}
	const int wear = ps->stats[STAT_SABER_WEAR];
	if (wear >= SABERWEAR_BREAK)
	{
		// at the end of the swing (not while it is thrown, holstered or locked)
		if (ps->saberInFlight || BG_SabersOff(ps) || ps->saberLockTime > level.time
			|| PM_SaberInStart(ps->saberMove) || PM_SaberInTransition(ps->saberMove) || PM_SaberInAttack(ps->saberMove))
		{
			return;
		}
		WP_SaberWearBreak(ent, wear == SABERWEAR_BREAK_HEAVY ? qtrue : qfalse);
		return;
	}
	if (wear > SABERWEAR_CRACKED && !BG_SabersOff(ps) && Q_irand(0, 1500) < msec)
	{
		vec3_t org = { 0 }, up = { 0, 0, 1 };
		VectorCopy(client->lastSaberBase_Always, org);
		G_PlayEffectID(G_EffectIndex("sparks/spark_nosnd"), org, up);
	}
	if (wear > 0)
	{
		client->saberWearTimer -= msec;
		if (client->saberWearTimer <= 0)
		{
			const int wear_floor = wear > SABERWEAR_CRACKED ? SABERWEAR_CRACKED + 1 : 0;
			if (wear > wear_floor)
			{
				ps->stats[STAT_SABER_WEAR] = wear - 1;
			}
			client->saberWearTimer = 1000;
		}
	}
}