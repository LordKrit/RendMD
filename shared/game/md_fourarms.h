/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// md_fourarms.h -- General Grievous walks with four arms and his sabers off (2026-12-26)
#pragma once

// { an anim he stands or moves with when no blade is lit, the one whose frames it takes, 1: with two arms too }: in his
// four-armed table (bg_panimate.c BG_FourArmAnims, NPC_stats.c G_FourArmAnimFileIndex), else his arms would fold with the
// first step. With fists (the sabers on his belt) he stands as with the sabers off in his hands, not in the boxer's stance
// everybody else has. One with a version of its own (_GRIEV4; with two arms _GRIEV) plays that. The one after
// them is the stance the missions' scenes hold him in. The last ones (2) are the steps from one stance to another (lighting
// the sabers, turning them off): he stands in the new one at once, for as long as the step takes.
static const short mdFourArmMoves[][3] =
{
	{ BOTH_MD_CIN_1, BOTH_STAND1, 1 },
	{ BOTH_STAND6, BOTH_STAND1, 0 },
	{ BOTH_WALK1, BOTH_WALK_DUAL, 0 },
	{ BOTH_WALK1_MDA, BOTH_WALK_DUAL, 0 },
	{ BOTH_WALK2, BOTH_WALK_DUAL, 0 },
	{ BOTH_WALKBACK1, BOTH_WALKBACK_DUAL, 0 },
	{ BOTH_WALKBACK2, BOTH_WALKBACK_DUAL, 0 },
	{ BOTH_RUN1, BOTH_RUN_DUAL, 0 },
	{ BOTH_RUN2, BOTH_RUN_DUAL, 0 },
	{ BOTH_RUNBACK1, BOTH_RUNBACK_DUAL, 0 },
	{ BOTH_RUNBACK2, BOTH_RUNBACK_DUAL, 0 },
	{ BOTH_STRAFE_LEFT1, BOTH_STRAFE_LEFT1_DUAL, 0 },
	{ BOTH_STRAFE_RIGHT1, BOTH_STRAFE_RIGHT1_DUAL, 0 },
	{ BOTH_RUNSTRAFE_LEFT1, BOTH_RUNSTRAFE_LEFT1_DUAL, 0 },
	{ BOTH_RUNSTRAFE_RIGHT1, BOTH_RUNSTRAFE_RIGHT1_DUAL, 0 },
	{ BOTH_SPRINT, BOTH_SPRINT_DUAL_LIGHTSABER, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER, BOTH_SPRINT_DUAL_LIGHTSABER, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_DUELS, BOTH_SABERDUAL_STANCE, 0 },
	{ BOTH_STAND2, BOTH_STAND1, 0 },
	{ BOTH_S1_S6, BOTH_SABERDUAL_STANCE_JKA, 2 },
	{ BOTH_S6_S1, BOTH_STAND1IDLE1, 2 },
	{ BOTH_STAND2TO1, BOTH_STAND1IDLE1, 2 },
	{ BOTH_STAND1TO2, BOTH_STAND1IDLE1, 2 },
	{ TORSO_DROPWEAP1, BOTH_STAND1IDLE1, 2 },
	{ TORSO_RAISEWEAP1, BOTH_STAND1IDLE1, 2 },
};
#define MD_FOUR_ARM_MOVES ((int)(sizeof mdFourArmMoves / sizeof mdFourArmMoves[0]))

// is this anim the one of that move, or his two-armed version of it (NAME_GRIEV; some of these ids are older than the list
// of the styles' versions, so by the name)?
static qboolean MD_FourArmMoveIs(const int anim, const int move)
{
	const char* name = animTable[anim].name;
	const char* base = animTable[mdFourArmMoves[move][0]].name;
	const size_t len = base ? strlen(base) : 0;

	return anim == mdFourArmMoves[move][0] || name && len && !Q_stricmpn(name, base, (int)len) && !Q_stricmp(name + len, "_GRIEV")
		? qtrue : qfalse;
}

// anims: the table that is made, to: one of its anims that shows this move
static void MD_FourArmMove(animation_t* anims, const int to, const int move)
{
	const animation_t from = anims[mdFourArmMoves[move][1]];
	const animation_t step = anims[to];

	anims[to] = from;
	if (mdFourArmMoves[move][2] == 2 && step.numFrames > 0)
	{
		anims[to].numFrames = step.numFrames < from.numFrames ? step.numFrames : from.numFrames;
		anims[to].loopFrames = -1;
		anims[to].frameLerp = abs(step.frameLerp) * step.numFrames / anims[to].numFrames;
	}
}
