/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// md_taunt.h -- the legs in a taunt (2026-12-27)
#pragma once

// A taunt of a player or a bot (and of General Grievous as an NPC): as long as he stands, the whole body plays the clip. When he
// moves, jumps or crouches only the torso does and the legs walk and run with him; they join the clip again, at its frame,
// when he stands still (bg_pmove.c PM_TauntLegs). What he does next - an attack, a block, a kick, a jump, a Force power - ends it.
// Before, most taunts were a clip of the torso on the legs of the stance, and the others ended with the first step.
// Not here: the hand signals (clips of the torso only), the meditation (he sits down and gets up again) and the surrender.
static inline qboolean MD_BodyTauntAnim(const int anim)
{
#ifdef SP_GAME
	switch (anim)
#else
	switch (BG_UnstyleAnim(anim))
#endif
	{
	case BOTH_GRIEV4_INTRO:
	case BOTH_DUAL_TAUNT_GRIEV4:
	case BOTH_SHOWOFF_DUAL_GRIEV4:
	case BOTH_ENGAGETAUNT:
	case BOTH_ENGAGETAUNT_DOOKU:
	case BOTH_GESTURE1:
	case BOTH_TUSKENTAUNT1:
	case BOTH_BOW:
	case BOTH_DUAL_TAUNT:
	case BOTH_STAFF_TAUNT:
	case BOTH_SHOWOFF_FAST:
	case BOTH_SHOWOFF_FAST_BEN:
	case BOTH_SHOWOFF_FAST_OBI3:
	case BOTH_SHOWOFF_FAST_REN:
	case BOTH_SHOWOFF_MEDIUM:
	case BOTH_SHOWOFF_STRONG:
	case BOTH_SHOWOFF_DUAL:
	case BOTH_SHOWOFF_STAFF:
	case BOTH_VICTORY_FAST:
	case BOTH_VICTORY_MEDIUM:
	case BOTH_VICTORY_STRONG:
	case BOTH_VICTORY_DUAL:
	case BOTH_VICTORY_STAFF:
		return qtrue;
	default:
		return qfalse;
	}
}
