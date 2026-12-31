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

// Blaster Weapon

#include "cgame/cg_headers.h"

#include "cgame/cg_local.h"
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

// Blaster Weapon

#include "cgame/cg_local.h"

/*
-------------------------
FX_ShotTailScale

As SP (FX_BlasterProjectileThink): for a shot's first 75 msec (just fired, or bounced) the direction given to its
effect is scaled down, which shortens the effect's tail, so it doesn't reach back through the shooter from the
muzzle (Jace 2026-10-29)
-------------------------
*/
void FX_ShotTailScale(const centity_t* cent, vec3_t forward)
{
	int dif = cg.time - cent->currentState.pos.trTime;

	if (dif < 75)
	{
		if (dif < 0)
		{
			dif = 0;
		}
		VectorScale(forward, (float)dif / 75.0f * 0.95f + 0.05f, forward);
	}
}
#endif

/*
-------------------------
FX_BlasterProjectileThink
-------------------------
*/
void FX_BlasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

#ifdef SP_GAME
	if (cent->currentState.eFlags & EF_USE_ANGLEDELTA)
	{
		AngleVectors(cent->currentState.angles, forward, nullptr, nullptr);
	}
	else
	{
		if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
		{
#endif
			if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
			{
				forward[2] = 1.0f;
			}
#ifdef SP_GAME
		}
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
		theFxScheduler.PlayEffect("blaster/NPCshot", cent->lerpOrigin, forward);
	}
	else
	{
#else
			FX_ShotTailScale(cent, forward);
#endif
			SHR_FX_Play(cgs.effects.blasterShotEffect, cent->lerpOrigin, forward);
#ifdef SP_GAME
	}
#endif
}

	/*
	-------------------------
	FX_BlasterAltFireThink
	-------------------------
	*/
	void FX_BlasterAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon)
	{
#ifdef SP_GAME
		FX_BlasterProjectileThink(cent, weapon);
#else
		vec3_t forward = { 0 };

		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		FX_ShotTailScale(cent, forward);

		trap->FX_PlayEffectID(cgs.effects.blasterShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
	}

#ifndef SP_GAME
	/*
	-------------------------
	FX_DroidekaProjectileThink

	the droideka's bolts (WP_DROIDEKA, from MovieDuels SP)
	-------------------------
	*/
	void FX_DroidekaProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
	{
		vec3_t forward = { 0 };

		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		FX_ShotTailScale(cent, forward);

		trap->FX_PlayEffectID(cgs.effects.droidekaShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
	}
#endif

	/*
	-------------------------
	FX_BlasterWeaponHitWall
	-------------------------
	*/
	void FX_BlasterWeaponHitWall(vec3_t origin, vec3_t normal)
	{
		SHR_FX_Play(cgs.effects.blasterWallImpactEffect, origin, normal);
	}

	/*
	-------------------------
	FX_BlasterWeaponHitPlayer
	-------------------------
	*/
#ifdef SP_GAME
	void FX_BlasterWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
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

		theFxScheduler.PlayEffect(cgs.effects.blasterFleshImpactEffect, origin, normal);
	}

	//////////////// Droideka ////////////////

	void FX_DroidekaProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
	{
		vec3_t forward = {};

		if (cent->currentState.eFlags & EF_USE_ANGLEDELTA)
		{
			AngleVectors(cent->currentState.angles, forward, nullptr, nullptr);
		}
		else
		{
			if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
			{
				if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
				{
					forward[2] = 1.0f;
				}
			}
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
			theFxScheduler.PlayEffect("droideka/shotnpc", cent->lerpOrigin, forward);
		}
		else
		{
			theFxScheduler.PlayEffect(cgs.effects.DroidekaShotEffect, cent->lerpOrigin, forward);
		}
	}
#else
	void FX_BlasterWeaponHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
	{
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.blasterFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
	}

	/////////////// eweb

	/*
	-------------------------
	FX_ewebProjectileThink
	-------------------------
	*/

	void FX_EwebProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
	{
		vec3_t forward = { 0 };
		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
		FX_ShotTailScale(cent, forward);

		trap->FX_PlayEffectID(cgs.effects.ewebShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
	}

	/*
	-------------------------
	FX_ewebWeaponHitWall
	-------------------------
	*/
	void FX_EwebWeaponHitWall(vec3_t origin, vec3_t normal)
	{
		trap->FX_PlayEffectID(cgs.effects.ewebWallImpactEffect, origin, normal, -1, -1, qfalse);
	}

	/*
	-------------------------
	FX_ewebWeaponHitPlayer
	-------------------------
	*/
	void FX_EwebWeaponHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
	{
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.ewebFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.ewebDroidImpactEffect, origin, normal, -1, -1, qfalse);
		}
	}

	void FX_NoghriShotWeaponHitPlayer(vec3_t origin, vec3_t normal)
	{
		trap->FX_PlayEffectID(cgs.effects.noghriImpactEffect, origin, normal, -1, -1, qfalse);
	}

	void FX_TuskenShotWeaponHitPlayer(vec3_t origin, vec3_t normal)
	{
		trap->FX_PlayEffectID(cgs.effects.tuskenHitEffect, origin, normal, -1, -1, qfalse);
	}

	void FX_CloneWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
	{
		if (humanoid)
		{
			trap->FX_PlayEffectID(cgs.effects.cloneFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
		else
		{
			trap->FX_PlayEffectID(cgs.effects.cloneFleshImpactEffect, origin, normal, -1, -1, qfalse);
		}
	}
#endif