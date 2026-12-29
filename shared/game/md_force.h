/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// md_force.h -- a figure's own Force clips for each of its saber stances (2026-12-27)
#pragma once

// The figures with stances of their own use the Force out of each of them: a clip begins and ends on the stance it is for
// (md_force_clips.h). The code asks for the power's clip as before (BOTH_FORCEPUSH, or a figure's BOTH_FORCEPUSH_VADER) and takes
// what BG_ForceClip makes of it. Who has no clip of his own for the stance he is in gets what he asked for.
// Whoever wants to know which power's pose an anim is compares MD_ForceBaseAnim with the standard clip.
static inline qboolean MD_ForceClipAnim(const int anim)
{
	return anim >= BOTH_FORCEGRASP_HOLD_0_CAL && anim <= BOTH_MINDTRICK_7_YODA ? qtrue : qfalse;
}

// Force Grasp: the arm comes up (START), holds (HOLD, as long as he does) and comes back (RELEASE). It has no standard clips: who has
// none of his own for it holds his grip's, and these are what md_force_clips.h finds his own by. For everybody who asks for the pose
// of a power (MD_ForceBaseAnim) START and HOLD are a BOTH_FORCEGRIP_HOLD, RELEASE is a BOTH_FORCEGRIP_RELEASE.
#define MD_GRASP_START (MAX_ANIMATIONS + 1)
#define MD_GRASP_HOLD (MAX_ANIMATIONS + 2)
#define MD_GRASP_RELEASE (MAX_ANIMATIONS + 3)

// bg_panimate.c. Which of the three this clip is, 0: none of them
int MD_GraspAnim(int anim);

// bg_panimate.c. The standard clip of the Force power this one is a figure's version of (BOTH_FORCEPUSH_3_ANI,
// BOTH_FORCEPUSH_VADER -> BOTH_FORCEPUSH), any other anim itself
int MD_ForceBaseAnim(int anim);

// He holds somebody or something in a grip (BOTH_FORCEGRIP_OLD: MP's pose for it with a lit saber)
static inline qboolean MD_GripAnim(const int anim)
{
	const int base = MD_ForceBaseAnim(anim);
	return base == BOTH_FORCEGRIP_HOLD || base == BOTH_FORCEGRIP_OLD ? qtrue : qfalse;
}

// Lightning out of both hands: it costs more and hurts more, and it comes out of both hands
static inline qboolean MD_TwoHandedLightningAnim(const int anim)
{
	switch (MD_ForceBaseAnim(anim))
	{
	case BOTH_FORCE_2HANDEDLIGHTNING:
	case BOTH_FORCE_2HANDEDLIGHTNING_OLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_NEW:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE:
		return qtrue;
	default:
		return qfalse;
	}
}

// bg_pmove.c. BG_HasForceClip: the figure has a clip of its own for this power, for the stance it is in (or for the pose it holds)
// BG_GraspPose: the pose of Force Grasp now; the arm is up when no more than "left" ms of START are left. BG_GripRelease: how the arm
// comes back from the grip or the grasp. Both for BG_ForceClip.
#ifdef SP_GAME
qboolean BG_HasForceClip(const gentity_t* ent, int anim);
int BG_ForceClip(const gentity_t* ent, int anim);
int BG_GraspPose(const gentity_t* ent, int left);
int BG_GripRelease(const gentity_t* ent);
#else
qboolean BG_HasForceClip(const playerState_t* ps, const animation_t* animations, int anim);
int BG_ForceClip(const playerState_t* ps, const animation_t* animations, int anim);
int BG_GraspPose(const playerState_t* ps, const animation_t* animations, int left);
int BG_GripRelease(const playerState_t* ps, const animation_t* animations);
// how much of him takes the pose or the gesture (SP: WP_ForcePoseAnim)
int BG_ForcePoseParts(const playerState_t* ps, const animation_t* animations, int anim, qboolean restart);
#endif
