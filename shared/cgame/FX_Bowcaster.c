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

// Bowcaster Weapon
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

// Bowcaster Weapon

#include "cgame/cg_local.h"
#endif

/*
---------------------------
FX_BowcasterProjectileThink
---------------------------
*/
void FX_BowcasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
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
#else
		FX_ShotTailScale(cent, forward);
#endif

		SHR_FX_Play(cgs.effects.bowcasterShotEffect, cent->lerpOrigin, forward);
}

	/*
	---------------------------
	FX_BowcasterHitWall
	---------------------------
	*/

	void FX_BowcasterHitWall(vec3_t origin, vec3_t normal)
	{
		SHR_FX_Play(cgs.effects.bowcasterImpactEffect, origin, normal);
	}

	/*
	---------------------------
	FX_BowcasterHitPlayer
	---------------------------
	*/
	void FX_BowcasterHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
	{
#ifdef SP_GAME
		theFxScheduler.PlayEffect(cgs.effects.bowcasterImpactEffect, origin, normal);
	}
#else
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.blasterFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
}

	/*
	------------------------------
	FX_BowcasterAltProjectileThink
	------------------------------
	*/

	void FX_BowcasterAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
	{
		vec3_t forward = { 0 };

		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		FX_ShotTailScale(cent, forward);

		trap->FX_PlayEffectID(cgs.effects.bowcasterShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
	}
#endif