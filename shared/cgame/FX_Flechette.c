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

// Golan Arms Flechette Weapon

#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"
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

// Golan Arms Flechette Weapon

#include "cgame/cg_local.h"
#endif

/*
-------------------------
FX_FlechetteProjectileThink
-------------------------
*/
void FX_FlechetteProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

#ifdef SP_GAME
	EvaluateTrajectoryDelta(&cent->gent->s.pos, cg.time, forward);

	if (VectorNormalize(forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
#else
	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
	FX_ShotTailScale(cent, forward);
#endif

	SHR_FX_Play(cgs.effects.flechetteShotEffect, cent->lerpOrigin, forward);
}

/*
-------------------------
FX_FlechetteWeaponHitWall
-------------------------
*/
void FX_FlechetteWeaponHitWall(vec3_t origin, vec3_t normal)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.flechetteShotDeathEffect, origin, normal);
#else
	trap->FX_PlayEffectID(cgs.effects.flechetteWallImpactEffect, origin, normal, -1, -1, qfalse);
#endif
}

#ifndef SP_GAME
void FX_FlechetteWeaponalt_blow(vec3_t origin, vec3_t normal)
{
	trap->FX_PlayEffectID(cgs.effects.flechetteAltBlowEffect, origin, normal, -1, -1, qfalse);
}
#endif

/*
-------------------------
FX_BlasterWeaponHitPlayer
-------------------------
*/
void FX_FlechetteWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
{
#ifndef SP_GAME
	if (humanoid)
	{
#endif
	SHR_FX_Play(cgs.effects.flechetteFleshImpactEffect, origin, normal);
#ifndef SP_GAME
	}
	else
	{
		trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
	}
#endif
}

/*
-------------------------
FX_FlechetteProjectileThink
-------------------------
*/
void FX_FlechetteAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}

	SHR_FX_Play(cgs.effects.flechetteAltShotEffect, cent->lerpOrigin, forward);
}
