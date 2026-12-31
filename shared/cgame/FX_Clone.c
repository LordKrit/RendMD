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

// Clone Weapon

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

#include "cgame/cg_local.h"
#endif

/*
-------------------------
FX_CloneProjectileThink
-------------------------
*/

void FX_CloneProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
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
#else
			FX_ShotTailScale(cent, forward);
#endif

			SHR_FX_Play(cgs.effects.cloneShotEffect, cent->lerpOrigin, forward);
}

#ifdef SP_GAME
		void FX_stunProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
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

			theFxScheduler.PlayEffect(cgs.effects.cloneShotEffect, cent->lerpOrigin, forward);
		}
#endif

		/*
		-------------------------
		FX_CloneAltFireThink
		-------------------------
		*/
		void FX_CloneAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon)
		{
#ifdef SP_GAME
			FX_CloneProjectileThink(cent, weapon);
#else
			vec3_t forward = { 0 };

			if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
			{
				forward[2] = 1.0f;
			}
			FX_ShotTailScale(cent, forward);

			trap->FX_PlayEffectID(cgs.effects.cloneShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
		}

#ifdef SP_GAME
		void FX_stunAltFireThink(centity_t* cent, const weaponInfo_s* weapon)
		{
			FX_stunProjectileThink(cent, weapon);
		}
#endif

		/*
		-------------------------
		FX_CloneWeaponHitWall
		-------------------------
		*/
		void FX_CloneWeaponHitWall(vec3_t origin, vec3_t normal)
		{
			SHR_FX_Play(cgs.effects.cloneWallImpactEffect, origin, normal);
		}

#ifdef SP_GAME
		/*
		-------------------------
		FX_CloneWeaponHitPlayer
		-------------------------
		*/
		void FX_CloneWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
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

			theFxScheduler.PlayEffect(cgs.effects.cloneFleshImpactEffect, origin, normal);
		}
#endif

		/*
		-------------------------
		FX_CloneAltProjectileThink
		-------------------------
		*/

		void FX_CloneAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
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
					SHR_FX_Play(cgs.effects.clonePowerupShotEffect, cent->lerpOrigin, forward);
				}

				//	for ( int t = 1; t < cent->gent->count; t++ )	// The single player stores the charge in count, which isn't accessible on the client

				SHR_FX_Play(cgs.effects.cloneShotEffect, cent->lerpOrigin, forward);
			}

			/*
			-------------------------
			FX_CloneAltHitWall
			-------------------------
			*/
			void FX_CloneAltHitWall(vec3_t origin, vec3_t normal, const int power)
			{
				switch (power)
				{
				case 4:
				case 5:
					SHR_FX_Play(cgs.effects.cloneWallImpactEffect3, origin, normal);
					break;

				case 2:
				case 3:
					SHR_FX_Play(cgs.effects.cloneWallImpactEffect2, origin, normal);
					break;

				default:
					SHR_FX_Play(cgs.effects.cloneWallImpactEffect, origin, normal);
					break;
				}
			}

			/*
			-------------------------
			FX_CloneAltHitPlayer
			-------------------------
			*/
			void FX_CloneAltHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
			{
#ifndef SP_GAME
				if (humanoid)
				{
#endif
					SHR_FX_Play(cgs.effects.cloneFleshImpactEffect, origin, normal);
#ifndef SP_GAME
				}
#endif
			}

			/*
			-------------------------
			FX_WristProjectileThink: SP's wrist blaster bolt (SP FX_Clone.cpp, 2026-12-15)
			-------------------------
			*/
			void FX_WristProjectileThink(centity_t * cent, const struct weaponInfo_s* weapon)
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
#else
						FX_ShotTailScale(cent, forward);
#endif

						SHR_FX_Play(cgs.effects.wristShotEffect, cent->lerpOrigin, forward);
			}