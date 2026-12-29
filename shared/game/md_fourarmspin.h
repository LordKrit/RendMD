/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// md_fourarmspin.h -- General Grievous' held spin attack with four sabers (2026-12-26)
#pragma once

#include "game/md_taunt.h"
#include "game/md_stance.h"

// With his four sabers lit both attack buttons are not the dual kata but a spin he holds: his two upper sabers whirl in front
// of him (BOTH_GRIEV4_SPIN_START once, BOTH_GRIEV4_SPIN as long as both buttons are down and he has Force,
// BOTH_GRIEV4_SPIN_END once), and he can turn and run in every direction with it: the torso plays the spin through, only the
// legs change (bg_pmove.c PM_FourArmSpin). It is the dual kata's saber move, LS_DUAL_SPIN_PROTECT(_GRIEVOUS), for everything
// that asks what he is doing. What comes from in front of him, blades and bolts, does not get through; his back is open.
#define MD_SPIN_FORCE_START	25		// the Force points he needs to begin
#define MD_SPIN_FORCE_RATE	50		// ... and the ms one of them lasts: 5 s with 100 (g_grievous.c G_FourArmSpinForce)
#define MD_SPIN_NPC_TIME	2500	// an NPC or a bot does not pay: he spins for so long (ms)
#define MD_SPIN_GUARD_DOT	0.7071f	// in front: 45 degrees to each side

static inline qboolean MD_FourArmSpinAnim(const int anim)
{
	return anim == BOTH_GRIEV4_SPIN_START || anim == BOTH_GRIEV4_SPIN || anim == BOTH_GRIEV4_SPIN_END ? qtrue : qfalse;
}

// His jump attack with four sabers (2026-12-26): the leap with the overhead slash, BOTH_FORCELEAP2_T__B_ as his own clip
// (_GRIEV4), in the dual jump attack's place (bg_pmove.c PM_FourArmJumpAttack). The sabers come down as he lands, with frame
// 23 of 51 (everybody else's: 28 of 45), so it does its damage earlier in the clip.
#define MD_LEAP_LAND_TIME	0.67f	// s from the start of the clip to that frame: he is in the air for so long
#define MD_LEAP_FORWARD		250.0f
#define MD_LEAP_HIT_FROM	0.30f	// the damage part of the clip
#define MD_LEAP_HIT_TO		0.60f
#define MD_LEAP_HIT_START	300		// ... and its first ms

// How much of the motion bone correction his spine gets (SP CG_G2ClientSpineAngles, MP BG_G2ClientSpineAngles), 0 to 1.
// The correction is for a torso anim on the legs of another one: it takes the turn of the body out of the spine. It went on
// and off from one frame to the next. His arms' opening and closing are made on the legs of his stance and need none of it:
// the upper body jumped about 17 degrees after the start and at the end of both. With these clips, the taunts of all
// players (md_taunt.h) and the clips into and between the stances (md_stance.h) it is for the walk and the run only, and it
// comes and goes with the blend. The held spin has legs
// of its own for every direction, made for its torso: none (SP jumped at every change between them, MP never had it there).
#define MD_MOTION_BLEND	150	// ms
static inline float MD_MotionShare(const int num, const int torso, const qboolean moves, const qboolean wanted, const int time)
{
	static float share[MAX_GENTITIES];
	static int last[MAX_GENTITIES], until[MAX_GENTITIES];
	const qboolean spins = MD_FourArmSpinAnim(torso);
	const qboolean clip = spins || torso == BOTH_GRIEV4_OPEN || torso == BOTH_GRIEV4_CLOSE || MD_BodyTauntAnim(torso)
		|| MD_StanceClipAnim(torso) ? qtrue : qfalse;
	const float to = wanted && !spins && (!clip || moves) ? 1.0f : 0.0f;

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return to;
	}
	const int passed = time - last[num];
	last[num] = time;
	if (clip)
	{
		until[num] = time + 2 * MD_MOTION_BLEND;
	}
	if (passed < 0 || passed > 500 || time > until[num] || until[num] > time + 2 * MD_MOTION_BLEND)
	{
		share[num] = to; // (every other anim: as it was)
	}
	else if (share[num] < to)
	{
		share[num] += (float)passed / MD_MOTION_BLEND;
		share[num] = share[num] > to ? to : share[num];
	}
	else if (share[num] > to)
	{
		share[num] -= (float)passed / MD_MOTION_BLEND;
		share[num] = share[num] < to ? to : share[num];
	}
	return share[num];
}

static inline qboolean MD_GrievousStyle(const playerState_t* ps)
{
#ifdef SP_GAME
	return ps->clientNum >= 0 && ps->clientNum < MAX_GENTITIES && g_entities[ps->clientNum].client
		&& (g_entities[ps->clientNum].client->animationstyle == CS_GRIEVOUS4
			|| g_entities[ps->clientNum].client->animationstyle == CS_GRIEVOUS) ? qtrue : qfalse;
#else
	return ps->animStyle == ANIMSTYLE_GRIEVOUS4 || ps->animStyle == ANIMSTYLE_GRIEVOUS ? qtrue : qfalse;
#endif
}

static inline qboolean MD_FourArmStyle(const playerState_t* ps)
{
#ifdef SP_GAME
	return ps->clientNum >= 0 && ps->clientNum < MAX_GENTITIES && g_entities[ps->clientNum].client
		&& g_entities[ps->clientNum].client->animationstyle == CS_GRIEVOUS4 ? qtrue : qfalse;
#else
	return ps->animStyle == ANIMSTYLE_GRIEVOUS4 ? qtrue : qfalse;
#endif
}
