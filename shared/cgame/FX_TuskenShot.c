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

// Tusken Rifle

#include "cgame/cg_headers.h"

#include "cgame/cg_local.h"
#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"
#else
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

#include "game/shr_names.h"
#include "cgame/cg_local.h"
#endif

/*
-------------------------
FX_TuskenShotProjectileThink
-------------------------
*/

void FX_TuskenShotProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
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

	theFxScheduler.PlayEffect("tusken/shot", cent->lerpOrigin, forward);
#else
		FX_ShotTailScale(cent, forward);

		// as SP: shorten the tail for a moment after it was fired so it does not clip so harshly
		int dif = cg.time - cent->currentState.pos.trTime;

		if (dif < 75)
		{
			if (dif < 0)
			{
				dif = 0;
			}

			VectorScale(forward, dif / 75.0f * 0.95f + 0.05f, forward);
		}

		trap->FX_PlayEffectID(cgs.effects.tuskenShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
}

	/*
	-------------------------
	FX_TuskenShotWeaponHitWall
	-------------------------
	*/
	void FX_TuskenShotWeaponHitWall(vec3_t origin, vec3_t normal)
	{
#ifdef SP_GAME
		theFxScheduler.PlayEffect("tusken/hitwall", origin, normal);
#else
		trap->FX_PlayEffectID(cgs.effects.tuskenHitWallEffect, origin, normal, -1, -1, qfalse);
#endif
	}

#ifdef SP_GAME
	/*
	-------------------------
	FX_TuskenShotWeaponHitPlayer
	-------------------------
	*/
	void FX_TuskenShotWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
	{
		if (humanoid)
		{
			if (hit && hit->client && hit->ghoul2.size())
			{
				CG_AddGhoul2Mark(cgs.media.bdecal_bodyburn1, flrand(3.5, 4.0), origin, normal, hit->s.number,
					hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale,
					Q_irand(10000, 13000));
			}
		}
		else
		{
			if (hit && hit->client && hit->ghoul2.size())
			{
				CG_AddGhoul2Mark(cgs.media.bdecal_burnmark1, flrand(3.5, 4.0), origin, normal, hit->s.number,
					hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale,
					Q_irand(10000, 13000));
			}
		}

		theFxScheduler.PlayEffect("tusken/hit", origin, normal);
	}
#endif