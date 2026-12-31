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

// Bryar Pistol Weapon Effects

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

// Bryar Pistol Weapon Effects

#include "cgame/cg_local.h"
#include "cgame/fx_local.h"
#endif

/*
-------------------------

	MAIN FIRE

-------------------------
FX_BryarProjectileThink
-------------------------
*/
void FX_BryarProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

#ifdef SP_GAME
	if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
	{
#endif
		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
#ifdef SP_GAME
	}

	// hack the scale of the forward vector if we were just fired or bounced...this will shorten up the tail for a split second so tails don't clip so harshly
	int dif = cg.time - cent->gent->s.pos.trTime;

	if (dif < 75)
	{
		if (dif < 0)
		{
			dif = 0;
		}

		const float scale = dif / 75.0f * 0.95f + 0.05f;

		VectorScale(forward, scale, forward);
	}

	if (cent->gent && cent->gent->owner && cent->gent->owner->s.number > 0)
	{
		theFxScheduler.PlayEffect("bryar/NPCshot", cent->lerpOrigin, forward);
	}
	else
	{
#else
		FX_ShotTailScale(cent, forward);
#endif
		SHR_FX_Play(cgs.effects.bryarShotEffect, cent->lerpOrigin, forward);
#ifdef SP_GAME
	}
#endif
}

#ifndef SP_GAME
void FX_SbdProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
	FX_ShotTailScale(cent, forward);

	trap->FX_PlayEffectID(cgs.effects.sbdShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
}
#endif

/*
-------------------------
FX_BryarHitWall
-------------------------
*/
void FX_BryarHitWall(vec3_t origin, vec3_t normal)
{
	SHR_FX_Play(cgs.effects.bryarWallImpactEffect, origin, normal);
}

#ifndef SP_GAME
void FX_BryarsbdHitWall(vec3_t origin, vec3_t normal)
{
	trap->FX_PlayEffectID(cgs.effects.sbdWallImpactEffect, origin, normal, -1, -1, qfalse);
}
#endif

/*
-------------------------
FX_BryarHitPlayer
-------------------------
*/
void FX_BryarHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
{
#ifndef SP_GAME
	if (humanoid)
	{
#endif
		SHR_FX_Play(cgs.effects.bryarFleshImpactEffect, origin, normal);
#ifndef SP_GAME
	}
	else
	{
		trap->FX_PlayEffectID(cgs.effects.bryarDroidImpactEffect, origin, normal, -1, -1, qfalse);
	}
#endif
}

/*
-------------------------

	ALT FIRE

-------------------------
FX_BryarAltProjectileThink
-------------------------
*/
void FX_BryarAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

#ifdef SP_GAME
	if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
	{
#endif
		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
#ifdef SP_GAME
	}

	// hack the scale of the forward vector if we were just fired or bounced...this will shorten up the tail for a split second so tails don't clip so harshly
	int dif = cg.time - cent->gent->s.pos.trTime;

	if (dif < 75)
	{
		if (dif < 0)
		{
			dif = 0;
		}

		const float scale = dif / 75.0f * 0.95f + 0.05f;

		VectorScale(forward, scale, forward);
	}

	// see if we have some sort of extra charge going on
	for (int t = 1; t < cent->gent->count; t++)
	{
#else
		FX_ShotTailScale(cent, forward);

		// see if we have some sort of extra charge going on
		for (int t = 1; t < cent->currentState.generic1; t++)
		{
#endif
			// just add ourselves over, and over, and over when we are charged
			SHR_FX_Play(cgs.effects.bryarPowerupShotEffect, cent->lerpOrigin, forward);
		}

		//	for ( int t = 1; t < cent->gent->count; t++ )	// The single player stores the charge in count, which isn't accessible on the client

		SHR_FX_Play(cgs.effects.bryarShotEffect, cent->lerpOrigin, forward);
	}

	/*
	-------------------------
	FX_BryarAltHitWall
	-------------------------
	*/
	void FX_BryarAltHitWall(vec3_t origin, vec3_t normal, const int power)
	{
		switch (power)
		{
		case 4:
		case 5:
			SHR_FX_Play(cgs.effects.bryarWallImpactEffect3, origin, normal);
			break;

		case 2:
		case 3:
			SHR_FX_Play(cgs.effects.bryarWallImpactEffect2, origin, normal);
			break;

		default:
			SHR_FX_Play(cgs.effects.bryarWallImpactEffect, origin, normal);
			break;
		}
	}

#ifndef SP_GAME
	void FX_BryarsbdAltHitWall(vec3_t origin, vec3_t normal, const int power)
	{
		switch (power)
		{
		case 4:
		case 5:
			trap->FX_PlayEffectID(cgs.effects.sbdWallImpactEffect3, origin, normal, -1, -1, qfalse);
			break;

		case 2:
		case 3:
			trap->FX_PlayEffectID(cgs.effects.sbdWallImpactEffect2, origin, normal, -1, -1, qfalse);
			break;

		default:
			trap->FX_PlayEffectID(cgs.effects.sbdWallImpactEffect, origin, normal, -1, -1, qfalse);
			break;
		}
	}
#endif

	/*
	-------------------------
	FX_BryarAltHitPlayer
	-------------------------
	*/
	void FX_BryarAltHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
	{
#ifndef SP_GAME
		if (humanoid)
		{
#endif
			SHR_FX_Play(cgs.effects.bryarFleshImpactEffect, origin, normal);
#ifndef SP_GAME
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.bryarDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
#endif
	}

#ifndef SP_GAME
	/*
	-------------------------
	FX_TurretHitWall
	-------------------------
	*/
	void FX_TurretHitWall(vec3_t origin, vec3_t normal)
	{
		trap->FX_PlayEffectID(cgs.effects.bryarWallImpactEffect, origin, normal, -1, -1, qfalse);
	}

	/*
	-------------------------
	FX_TurretHitPlayer
	-------------------------
	*/
	void FX_TurretHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
	{
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.bryarFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.bryarDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
	}

	//CONCUSSION (yeah, should probably make a new file for this.. or maybe just move all these stupid semi-redundant fx_ functions into one file)
	/*
	-------------------------
	FX_ConcussionHitWall
	-------------------------
	*/
	void FX_ConcussionHitWall(vec3_t origin, vec3_t normal)
	{
		trap->FX_PlayEffectID(cgs.effects.concussionImpactEffect, origin, normal, -1, -1, qfalse);
	}

	/*
	-------------------------
	FX_ConcussionHitPlayer
	-------------------------
	*/
	void FX_ConcussionHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
	{
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.concussionImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
	}

	/*
	-------------------------
	FX_ConcussionProjectileThink
	-------------------------
	*/
	void FX_ConcussionProjectileThink(centity_t * cent, const struct weaponInfo_s* weapon)
	{
		vec3_t forward = { 0 };

		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		FX_ShotTailScale(cent, forward);

		trap->FX_PlayEffectID(cgs.effects.concussionShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
	}

	/*
	---------------------------
	FX_ConcAltShot
	---------------------------
	*/
	vec3_t BRIGHT = { 0.75f, 0.5f, 1.0f };
#endif