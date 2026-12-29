/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// md_stance.h -- a figure's own way into its saber stances (2026-12-27)
#pragma once

// Most figures stand in every saber style in a stance of their own. Lighting the saber ended in the standard stance and a new
// style only blended from one stance to the other. These clips begin and end exactly on the figure's stances
// (md_stance_clips.h). They are clips of the whole body and only for somebody who stands and does nothing else: who walks,
// jumps, crouches, attacks, blocks or uses the Force gets what he got before, and doing any of it ends a clip that plays.
static inline qboolean MD_StanceClipAnim(const int anim)
{
	return anim >= BOTH_DRAW_1_ANI && anim <= BOTH_SWITCH_5_4_DOOKU ? qtrue : qfalse;
}

// What ends a clip, besides moving
#ifdef SP_GAME
#define MD_STANCE_CLIP_ENDS (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_USE_FORCE | BUTTON_FORCEGRIP | BUTTON_FORCE_LIGHTNING \
	| BUTTON_LIGHTNING_STRIKE | BUTTON_PROJECTION | BUTTON_FORCE_DRAIN | BUTTON_BLOCK | BUTTON_KICK | BUTTON_USE | BUTTON_DASH \
	| BUTTON_FORCEGRASP | BUTTON_REPULSE)
#else
#define MD_STANCE_CLIP_ENDS (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_FORCEGRIP | BUTTON_FORCE_LIGHTNING \
	| BUTTON_FORCE_DRAIN | BUTTON_BLOCK | BUTTON_KICK | BUTTON_USE | BUTTON_DASH)
#endif

// bg_pmove.c. The clip from one saber style to another, or from the unlit saber in his hand (from = SS_NONE); -1: he has none
#ifdef SP_GAME
int BG_StanceClip(const gentity_t* ent, int from, int to);
#else
int BG_StanceClip(const playerState_t* ps, const animation_t* animations, int from, int to);
#endif
qboolean BG_StanceClipStands(const playerState_t* ps, const usercmd_t* cmd);
int PM_StanceDrawClip(void);
void PM_PlayStanceClip(int clip);
#if !defined(SP_GAME) && !defined(_CGAME)
qboolean G_StanceSwitchClip(gentity_t* ent, int from, int to); // g_cmds.c: qtrue, it plays
#endif
