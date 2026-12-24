/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/movie-duels											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

// cg_weapons.c -- events and effects dealing with weapons
#include "cg_local.h"
#include "ui/ui_shared.h"	// key numbers, text styles (the weapon wheel)
#include "fx_local.h"
#include "ghoul2/G2.h"
#include <assert.h>
#include <game/bg_vehicles.h>
#include <qcommon/q_color.h>
#include <stdlib.h>
#include <math.h>
#include <game/anims.h>
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include <rd-common/tr_types.h>
#include <qcommon/q_platform.h>
#include <game/bg_public.h>
#include <game/bg_weapons.h>
#include <qcommon/q_string.h>
#include <string.h>

extern qboolean PM_ReloadAnim(int anim);

/*
Ghoul2 Insert Start
*/
// set up the appropriate ghoul2 info to a refent
static void CG_SetGhoul2InfoRef(refEntity_t* ent, const refEntity_t* s1)
{
	ent->ghoul2 = s1->ghoul2;
	VectorCopy(s1->modelScale, ent->modelScale);
	ent->radius = s1->radius;
	VectorCopy(s1->angles, ent->angles);
}

/*
Ghoul2 Insert End
*/

/*
=================
CG_RegisterItemVisuals

The server says this item is used on this level
=================
*/
void CG_RegisterItemVisuals(const int itemNum)
{
	if (itemNum < 0 || itemNum >= bg_numItems)
	{
		trap->Error(ERR_DROP, "CG_RegisterItemVisuals: itemNum %d out of range [0-%d]", itemNum, bg_numItems - 1);
	}

	itemInfo_t* itemInfo = &cg_items[itemNum];
	if (itemInfo->registered)
	{
		return;
	}

	const gitem_t* item = &bg_itemlist[itemNum];

	memset(itemInfo, 0, sizeof * itemInfo);
	itemInfo->registered = qtrue;

	if (item->giType == IT_TEAM &&
		(item->giTag == PW_REDFLAG || item->giTag == PW_BLUEFLAG) &&
		cgs.gametype == GT_CTY)
	{
		//in CTY the flag model is different
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[1]);
	}
	else if (item->giType == IT_WEAPON &&
		(item->giTag == WP_THERMAL || item->giTag == WP_TRIP_MINE || item->giTag == WP_DET_PACK))
	{
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[1]);
	}
	else
	{
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[0]);
	}
	/*
	Ghoul2 Insert Start
	*/
	if (!Q_stricmp(&item->world_model[0][strlen(item->world_model[0]) - 4], ".glm"))
	{
		const int handle = trap->G2API_InitGhoul2Model(&itemInfo->g2Models[0], item->world_model[0], 0, 0, 0, 0, 0);
		if (handle < 0)
		{
			itemInfo->g2Models[0] = NULL;
		}
		else
		{
			itemInfo->radius[0] = 60;
		}
	}
	/*
	Ghoul2 Insert End
	*/
	if (item->icon)
	{
		if (item->giType == IT_HEALTH)
		{
			//medpack gets nomip'd by the ui or something I guess.
			itemInfo->icon = trap->R_RegisterShaderNoMip(item->icon);
		}
		else
		{
			itemInfo->icon = trap->R_RegisterShader(item->icon);
		}
	}
	else
	{
		itemInfo->icon = 0;
	}

	if (item->giType == IT_WEAPON)
	{
		CG_RegisterWeapon(item->giTag);
	}

	//
	// powerups have an accompanying ring or sphere
	//
	if (item->giType == IT_POWERUP || item->giType == IT_HEALTH ||
		item->giType == IT_ARMOR || item->giType == IT_HOLDABLE)
	{
		if (item->world_model[1])
		{
			itemInfo->models[1] = trap->R_RegisterModel(item->world_model[1]);
		}
	}
}

/*
========================================================================================

VIEW WEAPON

========================================================================================
*/

#define WEAPON_FORCE_BUSY_HOLSTER

#ifdef WEAPON_FORCE_BUSY_HOLSTER
//rww - this was done as a last resort. Forgive me.
static int cgWeapFrame = 0;
static int cgWeapFrameTime = 0;
#endif

/*
=================
CG_MapTorsoToWeaponFrame

=================
*/
static int CG_MapTorsoToWeaponFrame(const int frame, const int anim_num)
{
	const animation_t* animations = BG_StyledAnims(bgHumanoidAnimations, cg.predictedPlayerState.animStyle); // his style's copy (2026-11-22)
#ifdef WEAPON_FORCE_BUSY_HOLSTER
	if (cg.snap->ps.forceHandExtend != HANDEXTEND_NONE || cgWeapFrameTime > cg.time)
	{
		// the reason for the after delay is so that it doesn't snap the weapon frame to the "idle" (0) frame for a very quick moment
		if (cgWeapFrame < 6)
		{
			cgWeapFrame = 6;
			cgWeapFrameTime = cg.time + 10;
		}

		else if (cgWeapFrameTime < cg.time && cgWeapFrame < 10)
		{
			cgWeapFrame++;
			cgWeapFrameTime = cg.time + 10;
		}

		else if (cg.snap->ps.forceHandExtend != HANDEXTEND_NONE && cgWeapFrame == 10)
			cgWeapFrameTime = cg.time + 100;

		return cgWeapFrame;
	}
	cgWeapFrame = 0;
	cgWeapFrameTime = 0;
#endif

	switch (BG_UnstyleAnim(anim_num))
	{
	case TORSO_DROPWEAP1:
		if (frame >= animations[anim_num].firstFrame && frame < animations[anim_num].firstFrame + 5)
		{
			return frame - animations[anim_num].firstFrame + 6;
		}
		break;

	case TORSO_RAISEWEAP1:
		if (frame >= animations[anim_num].firstFrame && frame < animations[anim_num].firstFrame + 4)
		{
			return frame - animations[anim_num].firstFrame + 6 + 4;
		}
		break;
	case BOTH_ATTACK1:
	case BOTH_ATTACK2:
	case BOTH_ATTACK3:
	case BOTH_ATTACK4:
	case BOTH_ATTACK10:
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_DUAL:
	case BOTH_THERMAL_THROW:
		if (frame >= animations[anim_num].firstFrame && frame < animations[anim_num].firstFrame + 6)
		{
			return 1 + (frame - animations[anim_num].firstFrame);
		}

		break;
	default:;
	}
	return -1;
}

/*
======================
CG_MachinegunSpinAngle
======================
*/

#define SPIN_SPEED  0.9f
#define COAST_TIME  1000

static float CG_MachinegunSpinAngle(centity_t* cent)
{
	float angle = 0.0f;
	int   delta = 0;

	// -----------------------------------------------------------------
	// Safety: never dereference cent if it's NULL
	// -----------------------------------------------------------------
	if (cent == NULL)
	{
		return 0.0f;
	}

	delta = cg.time - cent->pe.barrelTime;

	// -----------------------------------------------------------------
	// Spinning / coasting logic
	// -----------------------------------------------------------------

	if (cent->pe.barrelSpinning == qtrue)
	{
		// Constant spin speed
		angle = cent->pe.barrelAngle + ((float)delta * SPIN_SPEED);
	}
	else
	{
		// Coasting down
		if (delta > COAST_TIME)
		{
			delta = COAST_TIME;
		}

		const float t = (float)(COAST_TIME - delta) / (float)COAST_TIME;
		const float speed = 0.5f * (SPIN_SPEED + (t * SPIN_SPEED));

		angle = cent->pe.barrelAngle + ((float)delta * speed);
	}

	// -----------------------------------------------------------------
	// State change detection: EF_FIRING drives barrelSpinning
	// Use predicted player state for the local client so the viewmodel
	// barrel responds immediately to player input.
	// -----------------------------------------------------------------
	{
		qboolean firingNow = qfalse;

		if (cg.snap != NULL &&
			cent->currentState.number == cg.predictedPlayerState.clientNum)
		{
			// Local player: use predicted state
			firingNow =
				(((cg.predictedPlayerState.eFlags & EF_FIRING) != 0 ||
					(cg.predictedPlayerState.eFlags & EF_ALT_FIRING) != 0)
					? qtrue : qfalse);
		}
		else
		{
			// Remote players: use server state
			firingNow =
				(((cent->currentState.eFlags & EF_FIRING) != 0 ||
					(cent->currentState.eFlags & EF_ALT_FIRING) != 0)
					? qtrue : qfalse);
		}

		// Transition: start or stop spinning
		if (cent->pe.barrelSpinning != (firingNow != 0))
		{
			cent->pe.barrelTime = cg.time;
			cent->pe.barrelAngle = AngleNormalize360(angle);
			cent->pe.barrelSpinning = (firingNow != 0);

			// Play spin-up sound for Z6
			if (firingNow == qtrue &&
				(cent->currentState.weapon == WP_Z6_ROTARY_CANNON ||
					(cg.snap != NULL && cg.snap->ps.weapon == WP_Z6_ROTARY_CANNON)))
			{
				trap->S_StartSound(
					NULL,
					cent->currentState.number,
					CHAN_WEAPON,
					trap->S_RegisterSound("sound/weapons/z6/spinny.wav"));
			}
		}
	}

	return angle;
}

/*
==============
CG_CalculateWeaponPosition
==============
*/
static void CG_CalculateWeaponPosition(vec3_t origin, vec3_t angles)
{
	float scale = 0.0f;

	VectorCopy(cg.refdef.vieworg, origin);
	VectorCopy(cg.refdef.viewangles, angles);

	// on odd legs, invert some angles
	if (cg.bobcycle & 1)
	{
		scale = -cg.xyspeed;
	}
	else
	{
		scale = cg.xyspeed;
	}

	if (cg_weaponBob.value)
	{
		// gun angles from bobbing
		angles[ROLL] += scale * cg.bobfracsin * 0.0075;
		angles[YAW] += scale * cg.bobfracsin * 0.01;
		angles[PITCH] += cg.xyspeed * cg.bobfracsin * 0.0075;
	}

	if (cg_fallingBob.value)
	{
		// drop the weapon when landing
		int delta = cg.time - cg.landTime;

		if (delta < LAND_DEFLECT_TIME)
		{
			origin[2] += cg.landChange * 0.25 * delta / LAND_DEFLECT_TIME;
		}
		else if (delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME)
		{
			origin[2] += cg.landChange * 0.25 *
				(LAND_DEFLECT_TIME + LAND_RETURN_TIME - delta) / LAND_RETURN_TIME;
		}
	}

#if 0
	// drop the weapon when stair climbing
	delta = cg.time - cg.stepTime;
	if (delta < STEP_TIME / 2) {
		origin[2] -= cg.stepChange * 0.25 * delta / (STEP_TIME / 2);
	}
	else if (delta < STEP_TIME) {
		origin[2] -= cg.stepChange * 0.25 * (STEP_TIME - delta) / (STEP_TIME / 2);
	}
#endif

	if (cg_weaponBob.value)
	{
		// idle drift
		scale = cg.xyspeed + 40;
		const float fracsin = sin(cg.time * 0.001);
		angles[ROLL] += scale * fracsin * 0.01;
		angles[YAW] += scale * fracsin * 0.01;
		angles[PITCH] += scale * fracsin * 0.01;
	}

	if (cg_gunMomentumEnable.integer)
	{
		// sway viewmodel when changing viewangles
		static vec3_t previous_angles = { 0, 0, 0 };
		static int previous_time = 0;

		vec3_t delta_angles = { 0 };
		AnglesSubtract(angles, previous_angles, delta_angles);
		VectorScale(delta_angles, 1.0f, delta_angles);

		const double damp_time = (double)((double)cg.time - previous_time) * (1.0 / (double)cg_gunMomentumInterval.integer);
		const double damp_ratio = ((double)cg_gunMomentumDamp.value, damp_time);
		VectorMA(previous_angles, damp_ratio, delta_angles, angles);
		VectorCopy(angles, previous_angles);
		previous_time = cg.time;

		// move viewmodel downwards when jumping etc
		static float previous_origin_z = 0.0f;
		const float delta_z = origin[2] - previous_origin_z;
		if (delta_z > 0.0f)
		{
			origin[2] = origin[2] - delta_z * cg_gunMomentumFall.value;
		}
		previous_origin_z = origin[2];
	}
}

/*
===============
CG_LightningBolt

Origin will be the exact tag point, which is slightly
different than the muzzle point used for determining hits.
The cent should be the non-predicted cent if it is from the player,
so the endpoint will reflect the simulated strike (lagging the predicted
angle)
===============
*/
static void CG_LightningBolt(const centity_t* cent)
{
	refEntity_t beam = { 0 };

	//Must be a duration weapon that continuously generates an effect.
	if (cent->currentState.weapon == WP_DEMP2 && cent->currentState.eFlags & EF_ALT_FIRING)
	{
		/*nothing*/
	}
	else
	{
		return;
	}

	memset(&beam, 0, sizeof beam);
}

/*
========================
CG_AddWeaponWithPowerups
========================
*/
static void CG_AddWeaponWithPowerups(refEntity_t* gun)
{
	// add powerup effects
	trap->R_AddRefEntityToScene(gun);

	if (cg.predictedPlayerState.electrifyTime > cg.time)
	{
		//add electrocution shell
		const int pre_shader = gun->customShader;
		if (rand() & 1)
		{
			gun->customShader = cgs.media.electricBodyShader;
		}
		else
		{
			gun->customShader = cgs.media.electricBody2Shader;
		}
		trap->R_AddRefEntityToScene(gun);
		gun->customShader = pre_shader; //set back just to be safe
	}
}

//for g2 surface routines
#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100
/*
=============
CG_AddPlayerWeapon

Used for both the view weapon (ps is valid) and the world model other character models (ps is NULL)
The main player will have this called for BOTH cases, so effects like light and
sound should only be done on the world model case.
=============
*/
// Draws a player's weapon (dual-capable version).
// - Handles first-person and third-person
// - Handles muzzle flashes, charge glows, and overload FX
// - Uses leftweap to select the correct Ghoul2 weapon model (1 = right, 2 = left)

void CG_AddViewWeaponDuals(refEntity_t* parent, playerState_t* ps, centity_t* cent, vec3_t new_angles, qboolean third_person, qboolean leftweap)
{
	refEntity_t   gun = { 0 };
	refEntity_t   barrel = { 0 };
	refEntity_t   flash = { 0 };
	weapon_t      weapon_num = WP_NONE;
	weaponInfo_t* weapon = NULL;
	centity_t* non_predicted_cent = NULL;
	mdxaBone_t boltMatrix = { 0 };

	weapon_num = cent->currentState.weapon;

	// Emplaced gun handled elsewhere
	if (weapon_num == WP_EMPLACED_GUN)
	{
		return;
	}

	// Don't draw weapon for local spectator
	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR &&
		cent->currentState.number == cg.predictedPlayerState.clientNum)
	{
		return;
	}

	CG_RegisterWeapon(weapon_num);
	weapon = &cg_weapons[weapon_num];

	memset(&gun, 0, sizeof(gun));

	//
	// FIRST-PERSON PATH (viewmodel)
	//
	// World weapons are handled by Ghoul2 on the server; this block is only for
	// first-person rendering of the local player's weapon.
	//
	if (!third_person)
	{
		vec3_t angles = { 0.0f, 0.0f, 0.0f };

		// Basic render setup
		VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
		gun.shadowPlane = parent->shadowPlane;
		gun.renderfx = parent->renderfx;

		// Choose view model vs world model depending on whether this is the local player
		if (ps)
		{
			// Local player in first person
			gun.hModel = weapon->viewModel;
		}
		else
		{
			// Non-local entity in first person (rare)
			gun.hModel = weapon->weaponModel;
		}

		if (!gun.hModel)
		{
			return;
		}

		// Non-local players: handle looping weapon sounds
		if (!ps)
		{
			cent->pe.lightningFiring = qfalse;

			if ((cent->currentState.eFlags & EF_FIRING) && weapon->firingSound)
			{
				trap->S_AddLoopingSound(cent->currentState.number,
					cent->lerpOrigin,
					vec3_origin,
					weapon->firingSound);
				cent->pe.lightningFiring = qtrue;
			}
			else if (weapon->readySound)
			{
				trap->S_AddLoopingSound(cent->currentState.number,
					cent->lerpOrigin,
					vec3_origin,
					weapon->readySound);
			}
		}

		// Position the gun on the player's hand tag
		CG_PositionEntityOnTag(&gun, parent, parent->hModel, "tag_weapon");

		// Don't draw if mind-tricked from this client's POV
		if (!CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
		{
			CG_AddWeaponWithPowerups(&gun);
		}

		//
		// First-person barrels (stun baton special case, otherwise generic barrel)
		//
		if (weapon_num == WP_STUN_BATON)
		{
			// Stun baton has three barrel pieces
			for (int i = 0; i < 3; i++)
			{
				memset(&barrel, 0, sizeof(barrel));
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;

				if (i == 0)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel.md3");
				}
				else if (i == 1)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel2.md3");
				}
				else
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel3.md3");
				}

				vec3_t angles = { 0 };
				angles[YAW] = 0.0f;
				angles[PITCH] = 0.0f;
				angles[ROLL] = 0.0f;

				AnglesToAxis(angles, barrel.axis);

				if (i == 0)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				}
				else if (i == 1)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel2");
				}
				else
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel3");
				}

				CG_AddWeaponWithPowerups(&barrel);
			}
		}
		else
		{
			// add the spinning barrel[s]
			if (weapon->barrelModel)
			{
				vec3_t angles = { 0 };

				memset(&barrel, 0, sizeof(barrel));
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;
				barrel.hModel = weapon->barrelModel;

				angles[YAW] = 0.0f;
				angles[PITCH] = 0.0f;

				if (cg_SpinningBarrels.integer &&
					weapon_num == WP_Z6_ROTARY_CANNON)
				{
					angles[ROLL] = CG_MachinegunSpinAngle(cent);
				}
				else
				{
					angles[ROLL] = 0.0f;
				}

				AnglesToAxis(angles, barrel.axis);

				CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				CG_AddWeaponWithPowerups(&barrel);
			}
		}
	}

	//
	// Common flash entity (used for first-person charge FX origin)
	//
	memset(&flash, 0, sizeof(flash));
	// Seems like we should always do this in case we have an animating muzzle flash....that way we can always store the correct muzzle dir, etc.
	CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");
	VectorCopy(flash.origin, cg.lastFPFlashPoint);

	//
	// SPECIAL CHARGE GLOW (bryar, bowcaster, DEMP2)
	//
	if ((ps ||
		cg.renderingThirdPerson ||
		cg.predictedPlayerState.clientNum != cent->currentState.number ||
		cg_trueguns.integer) &&
		((cent->currentState.model_index2 == WEAPON_CHARGING_ALT &&
			(cent->currentState.weapon == WP_BRYAR_PISTOL ||
				cent->currentState.weapon == WP_BRYAR_OLD ||
				cent->currentState.weapon == WP_REY ||
				cent->currentState.weapon == WP_CLONEPISTOL)) ||
			(cent->currentState.weapon == WP_BOWCASTER &&
				cent->currentState.model_index2 == WEAPON_CHARGING) ||
			(cent->currentState.weapon == WP_DEMP2 &&
				cent->currentState.model_index2 == WEAPON_CHARGING_ALT)))
	{
		int   shader = 0;
		float val = 0.0f;
		float scale = 1.0f;

		addspriteArgStruct_t fxSArgs = { 0 };
		memset(&fxSArgs, 0, sizeof(fxSArgs));

		vec3_t flashorigin = { 0 };
		vec3_t flashdir = { 0 };

		if (!third_person)
		{
			// First-person: use the viewmodel flash tag
			VectorCopy(flash.origin, flashorigin);
			VectorCopy(flash.axis[0], flashdir);
		}
		else
		{
			// Third-person: use the correct Ghoul2 weapon model (1 = right, 2 = left)
			int wpmdlidx = leftweap ? 2 : 1;

			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, wpmdlidx))
			{
				// No weapon model on this index; nothing to do
				return;
			}

			if (!trap->G2API_GetBoltMatrix(cent->ghoul2,
				wpmdlidx,
				0,
				&boltMatrix,
				new_angles,
				cent->lerpOrigin,
				cg.time,
				cgs.game_models,
				cent->modelScale))
			{
				// Couldn't find bolt point
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
		}

		// Charge timing based on constantLight (server sets this when charge starts)
		if (cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.weapon == WP_BRYAR_OLD ||
			cent->currentState.weapon == WP_REY ||
			cent->currentState.weapon == WP_CLONEPISTOL)
		{
			if (cent->currentState.generic1 <= 0)
			{
				return; // no charge, no glow
			}

			float charge = cent->currentState.generic1 / (float)5;

			if (charge < 0.0f) charge = 0.0f;
			if (charge > 1.0f) charge = 1.0f;

			val = charge;
			shader = cgs.media.bryarFrontFlash;
		}
		else if (cent->currentState.weapon == WP_BOWCASTER)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.greenFrontFlash;
		}
		else if (cent->currentState.weapon == WP_DEMP2)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.lightningFlash;
			scale = 1.75f;
		}

		// Clamp and apply camera shake for local player
		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;

			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(0.2f, 100);
			}
		}
		else
		{
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(val * val * 0.6f, 100);
			}
		}

		// Add a bit of randomization
		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		// Build sprite FX args
		VectorCopy(flashorigin, fxSArgs.origin);
		VectorClear(fxSArgs.vel);
		VectorClear(fxSArgs.accel);
		fxSArgs.scale = 3.0f * val * scale;
		fxSArgs.dscale = 0.0f;
		fxSArgs.sAlpha = 0.7f;
		fxSArgs.eAlpha = 0.7f;
		fxSArgs.rotation = Q_flrand(0.0f, 1.0f) * 360.0f;
		fxSArgs.bounce = 0.0f;
		fxSArgs.life = 1.0f;
		fxSArgs.shader = shader;
		fxSArgs.flags = 0x08000000; // FX_USE_ALPHA | FX_DEPTH_HACK equivalent in this context

		trap->FX_AddSprite(&fxSArgs);
	}

	//
	// Choose the non-predicted cent for lightning bolt, etc.
	//
	non_predicted_cent = &cg_entities[cent->currentState.clientNum];

	// If this isn't the real client index (e.g. fake podium player), fall back to cent
	if (non_predicted_cent - cg_entities != cent->currentState.clientNum)
	{
		non_predicted_cent = cent;
	}

	//
	// MUZZLE FLASH TIMING
	//
	if (weapon_num == WP_DEMP2 &&
		(non_predicted_cent->currentState.eFlags & EF_FIRING))
	{
		// Continuous flash for DEMP2 handled elsewhere
	}
	else
	{
		// Impulse flash: bail if outside muzzle flash window
		if (cg.time - cent->muzzleFlashTime > MUZZLE_FLASH_TIME)
		{
			return;
		}
	}

	//
	// WORLD / THIRD-PERSON MUZZLE FLASH & OVERHEAT FX
	//
	if (ps ||
		cg.renderingThirdPerson ||
		cg_trueguns.integer ||
		cent->currentState.number != cg.predictedPlayerState.clientNum)
	{
		vec3_t     flashorigin = { 0 };
		vec3_t     flashdir = { 0 };
		refEntity_t ref_entity_s = { 0 };
		int        wpmdlidx = leftweap ? 2 : 1;

		memset(&ref_entity_s, 0, sizeof(ref_entity_s));

		if (!third_person)
		{
			// First-person: use the viewmodel flash tag
			CG_PositionEntityOnTag(&ref_entity_s, &gun, gun.hModel, "tag_flash");
			VectorCopy(ref_entity_s.origin, flashorigin);
			VectorCopy(ref_entity_s.axis[0], flashdir);
		}
		else
		{
			// Third-person: use the correct Ghoul2 weapon model (1 = right, 2 = left)
			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, wpmdlidx))
			{
				// No weapon model on this index; nothing to do
				return;
			}

			if (!trap->G2API_GetBoltMatrix(cent->ghoul2,
				wpmdlidx,
				0,
				&boltMatrix,
				new_angles,
				cent->lerpOrigin,
				cg.time,
				cgs.game_models,
				cent->modelScale))
			{
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
		}
		//
		// Muzzle flash FX (normal or alt)
		//
		if (cg.time - cent->muzzleFlashTime <= MUZZLE_FLASH_TIME + 10 &&
			cent->currentState.weapon != WP_DISRUPTOR)
		{
			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				// Alt fire muzzle effect
				if (weapon->altMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->altMuzzleEffect,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->altMuzzleEffect,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else
			{
				// Regular fire muzzle effect
				if (weapon->muzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->muzzleEffect,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->muzzleEffect,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
		}

		//
		// Overheat muzzle FX (different variants per weapon)
		//
		if (cg.time - cent->muzzleOverheatTime <= MUZZLE_FLASH_TIME + 10)
		{
			if (weapon_num == WP_REPEATER ||
				weapon_num == WP_Z6_ROTARY_CANNON ||
				weapon_num == WP_FLECHETTE ||
				weapon_num == WP_DISRUPTOR ||
				weapon_num == WP_CONCUSSION)
			{
				if (weapon->mOverloadMuzzleEffect3)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect3,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect3,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else if (weapon_num == WP_BOWCASTER ||
				weapon_num == WP_BRYAR_PISTOL ||
				weapon_num == WP_BRYAR_OLD ||
				weapon_num == WP_REY ||
				weapon_num == WP_JANGO ||
				weapon_num == WP_CLONEPISTOL ||
				weapon_num == WP_ROCKET_LAUNCHER)
			{
				if (weapon->mOverloadMuzzleEffect2)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect2,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect2,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else
			{
				if (weapon->mOverloadMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
		}

		//
		// Lightning bolt and dynamic light
		//
		CG_LightningBolt(non_predicted_cent);

		if (weapon->flashDlightColor[0] ||
			weapon->flashDlightColor[1] ||
			weapon->flashDlightColor[2])
		{
			trap->R_AddLightToScene(flashorigin,
				300.0f + (rand() & 31),
				weapon->flashDlightColor[0],
				weapon->flashDlightColor[1],
				weapon->flashDlightColor[2]);
		}
	}
}

// The Z6 rotary cannon in the hand of a player (models/weapons2/z6_rotary/model.glm, CG_InitG2Weapons): its barrel bone
// spins while he fires and coasts down after. With these orientations YAW turns it around the length of the barrels.
static void CG_Z6SpinBarrel(centity_t* cent)
{
	vec3_t angles = { 0.0f, 0.0f, 0.0f };

	if (cent->currentState.weapon != WP_Z6_ROTARY_CANNON || !cent->ghoul2
		|| !trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		return;
	}
	angles[YAW] = cg_SpinningBarrels.integer ? CG_MachinegunSpinAngle(cent) : 0.0f;
	trap->G2API_SetBoneAngles(cent->ghoul2, 1, "bone_barrel", angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
}

void CG_AddPlayerWeapon(refEntity_t* parent, playerState_t* ps, centity_t* cent, vec3_t new_angles, qboolean third_person)
{
	if (third_person)
	{
		CG_Z6SpinBarrel(cent);
	}
	refEntity_t gun = { 0 };
	refEntity_t barrel = { 0 };
	weapon_t weapon_num = WP_NONE;
	weaponInfo_t* weapon = NULL;
	centity_t* non_predicted_cent = NULL;
	refEntity_t flash = { 0 };
	mdxaBone_t boltMatrix = { 0 };

	weapon_num = cent->currentState.weapon;

	if (cent->currentState.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR &&
		cent->currentState.number == cg.predictedPlayerState.clientNum)
	{
		//spectator mode, don't draw it...
		return;
	}

	CG_RegisterWeapon(weapon_num);
	weapon = &cg_weapons[weapon_num];
	memset(&gun, 0, sizeof gun);

	// only do this if we are in first person, since world weapons are now handled on the server by Ghoul2
	if (!third_person)
	{
		vec3_t angles = { 0, 0, 0 };
		// add the weapon
		VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
		gun.shadowPlane = parent->shadowPlane;
		gun.renderfx = parent->renderfx;

		if (ps)
		{
			// this player, in first person view
			gun.hModel = weapon->viewModel;
		}
		else
		{
			gun.hModel = weapon->weaponModel;
		}
		if (!gun.hModel)
		{
			return;
		}

		if (!ps)
		{
			// add weapon ready sound
			cent->pe.lightningFiring = qfalse;
			if (cent->currentState.eFlags & EF_FIRING && weapon->firingSound)
			{
				// lightning gun and gauntlet make a different sound when fire is held down
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound);
				cent->pe.lightningFiring = qtrue;
			}
			else if (weapon->readySound)
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->readySound);
			}
		}

		CG_PositionEntityOnTag(&gun, parent, parent->hModel, "tag_weapon");

		if (!CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
		{
			CG_AddWeaponWithPowerups(&gun);
			//don't draw the weapon if the player is invisible
		}

		if (weapon_num == WP_STUN_BATON)
		{
			int i = 0;

			while (i < 3)
			{
				memset(&barrel, 0, sizeof barrel);
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;

				if (i == 0)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel.md3");
				}
				else if (i == 1)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel2.md3");
				}
				else
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel3.md3");
				}
				angles[YAW] = 0;
				angles[PITCH] = 0;
				angles[ROLL] = 0;

				AnglesToAxis(angles, barrel.axis);

				if (i == 0)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				}
				else if (i == 1)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel2");
				}
				else
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel3");
				}
				CG_AddWeaponWithPowerups(&barrel);

				i++;
			}
		}
		else
		{
			// add the spinning barrel[s]
			if (weapon->barrelModel)
			{
				memset(&barrel, 0, sizeof barrel);
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;
				barrel.hModel = weapon->barrelModel;

				angles[YAW] = 0;
				angles[PITCH] = 0;

				if (cg_SpinningBarrels.integer && cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
				{
					angles[ROLL] = CG_MachinegunSpinAngle(cent);
				}
				else
				{
					angles[ROLL] = 0;
				}
				AnglesToAxis(angles, barrel.axis);

				CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				CG_AddWeaponWithPowerups(&barrel);
			}
		}
	}

	memset(&flash, 0, sizeof flash);
	CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");

	VectorCopy(flash.origin, cg.lastFPFlashPoint);

	// Do special charge bits
	//-----------------------
	if ((ps || cg.renderingThirdPerson || cg.predictedPlayerState.clientNum != cent->currentState.number || cg_trueguns.integer) &&
		(cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_BRYAR_OLD ||
			cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_REY ||
			cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_CLONEPISTOL ||
			cent->currentState.weapon == WP_BOWCASTER && cent->currentState.model_index2 == WEAPON_CHARGING ||
			cent->currentState.weapon == WP_DEMP2 && cent->currentState.model_index2 == WEAPON_CHARGING_ALT))
	{
		int shader = 0;
		float val = 0.0f;
		float scale = 1.0f;
		addspriteArgStruct_t fxSArgs = { 0 };
		memset(&fxSArgs, 0, sizeof(fxSArgs));
		vec3_t flashorigin = { 0 }, flashdir = { 0 };

		if (!third_person)
		{
			VectorCopy(flash.origin, flashorigin);
			VectorCopy(flash.axis[0], flashdir);
		}
		else
		{
			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
			{
				//it's quite possible that we may have have no weapon model and be in a valid state, so return here if this is the case
				return;
			}

			// go away and get me the bolt position for this frame please
			if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, new_angles, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale))
			{
				// Couldn't find bolt point.
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
		}

		if (cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.weapon == WP_BRYAR_OLD ||
			cent->currentState.weapon == WP_REY)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.bryarFrontFlash;
		}
		else if (cent->currentState.weapon == WP_BOWCASTER)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.greenFrontFlash;
		}
		else if (cent->currentState.weapon == WP_DEMP2)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.lightningFlash;
			scale = 1.75f;
		}
		else if (cent->currentState.weapon == WP_CLONEPISTOL)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.cloneFrontFlash;
		}

		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(/*0.1f*/0.2f, 100);
			}
		}
		else
		{
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(val * val * /*0.3f*/0.6f, 100);
			}
		}

		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		VectorCopy(flashorigin, fxSArgs.origin);
		VectorClear(fxSArgs.vel);
		VectorClear(fxSArgs.accel);
		fxSArgs.scale = 3.0f * val * scale;
		fxSArgs.dscale = 0.0f;
		fxSArgs.sAlpha = 0.7f;
		fxSArgs.eAlpha = 0.7f;
		fxSArgs.rotation = Q_flrand(0.0f, 1.0f) * 360;
		fxSArgs.bounce = 0.0f;
		fxSArgs.life = 1.0f;
		fxSArgs.shader = shader;
		fxSArgs.flags = 0x08000000;

		//FX_AddSprite( flash.origin, NULL, NULL, 3.0f * val, 0.0f, 0.7f, 0.7f, WHITE, WHITE, Q_flrand(0.0f, 1.0f) * 360, 0.0f, 1.0f, shader, FX_USE_ALPHA );
		trap->FX_AddSprite(&fxSArgs);
	}

	// make sure we aren't looking at cg.predictedPlayerEntity for LG
	non_predicted_cent = &cg_entities[cent->currentState.clientNum];

	// if the index of the nonPredictedCent is not the same as the clientNum
	// then this is a fake player (like on teh single player podiums), so
	// go ahead and use the cent
	if (non_predicted_cent - cg_entities != cent->currentState.clientNum)
	{
		non_predicted_cent = cent;
	}

	// add the flash
	if (weapon_num == WP_DEMP2
		&& non_predicted_cent->currentState.eFlags & EF_FIRING)
	{
		// continuous flash
	}
	else
	{
		// impulse flash
		if (cg.time - cent->muzzleFlashTime > MUZZLE_FLASH_TIME)
		{
			return;
		}
		/*if (cg.time - cent->muzzleOverheatTime > MUZZLE_FLASH_TIME)
		{
			return;
		}*/
	}

	if (ps || cg.renderingThirdPerson || cg_trueguns.integer
		|| cent->currentState.number != cg.predictedPlayerState.clientNum)
	{
		// Make sure we don't do the thirdperson model effects for the local player if we're in first person
		vec3_t flashorigin = { 0 }, flashdir = { 0 };
		refEntity_t ref_entity_s = { 0 };

		if (!third_person)
		{
			CG_PositionEntityOnTag(&ref_entity_s, &gun, gun.hModel, "tag_flash");
			VectorCopy(ref_entity_s.origin, flashorigin);
			VectorCopy(ref_entity_s.axis[0], flashdir);
		}
		else
		{
			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
			{
				//it's quite possible that we may have have no weapon model and be in a valid state, so return here if this is the case
				return;
			}

			// go away and get me the bolt position for this frame please
			if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, new_angles, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale))
			{
				// Couldn't find bolt point.
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
		}
		if (cg.time - cent->muzzleFlashTime <= MUZZLE_FLASH_TIME + 10 && cent->currentState.weapon != WP_DISRUPTOR)
		{
			// Handle muzzle flashes
			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				// Check the alt firing first.
				if (weapon->altMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->altMuzzleEffect, flashorigin, ref_entity_s.axis, -1, -1, -1,
							-1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->altMuzzleEffect, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else
			{
				// Regular firing
				if (weapon->muzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->muzzleEffect, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->muzzleEffect, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
		}

		if (cg.time - cent->muzzleOverheatTime <= MUZZLE_FLASH_TIME + 10)
		{
			if (cent->currentState.weapon == WP_REPEATER ||
				cent->currentState.weapon == WP_FLECHETTE ||
				cent->currentState.weapon == WP_DISRUPTOR ||
				cent->currentState.weapon == WP_CONCUSSION ||
				cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
			{
				if (weapon->mOverloadMuzzleEffect3)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect3, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect3, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else if (cent->currentState.weapon == WP_BOWCASTER ||
				cent->currentState.weapon == WP_BRYAR_PISTOL ||
				cent->currentState.weapon == WP_BRYAR_OLD ||
				cent->currentState.weapon == WP_ROCKET_LAUNCHER ||
				cent->currentState.weapon == WP_REY ||
				cent->currentState.weapon == WP_JANGO ||
				cent->currentState.weapon == WP_CLONEPISTOL)
			{
				if (weapon->mOverloadMuzzleEffect2)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect2, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect2, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else
			{
				if (weapon->mOverloadMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
		}

		// add lightning bolt
		CG_LightningBolt(non_predicted_cent);

		if (weapon->flashDlightColor[0] || weapon->flashDlightColor[1] || weapon->flashDlightColor[2])
		{
			trap->R_AddLightToScene(flashorigin, 300 + (rand() & 31), weapon->flashDlightColor[0],
				weapon->flashDlightColor[1], weapon->flashDlightColor[2]);
		}
	}
}

/*
==============
CG_AddViewWeapon

Add the weapon, and flash for the player's view
==============
*/
void CG_AddViewWeapon(playerState_t* ps)
{
	refEntity_t hand = { 0 };
	centity_t* cent = NULL;
	clientInfo_t* ci = NULL;
	float fov_offset = 0.0f;
	vec3_t angles = { 0 };
	weaponInfo_t* weapon = NULL;
	float cgFov = 0.0f;

	// Determine FOV for viewmodel
	if (!cg.renderingThirdPerson &&
		(cg_trueguns.integer || ps->weapon == WP_SABER || ps->weapon == WP_MELEE) &&
		cg_truefov.value &&
		ps->pm_type != PM_SPECTATOR &&
		ps->pm_type != PM_INTERMISSION)
	{
		cgFov = cg_truefov.value;
	}
	else
	{
		cgFov = cg_fov.value;
	}

	if (cgFov < 1) cgFov = 1;
	if (cgFov > 180) cgFov = 180;

	// No gun in spectator or intermission
	if (ps->persistant[PERS_TEAM] == TEAM_SPECTATOR ||
		ps->pm_type == PM_INTERMISSION)
	{
		return;
	}

	// No gun in third person
	if (cg.renderingThirdPerson)
	{
		return;
	}

	// MovieDuels (port of SJE MP): no view weapon for a model without hands (creature / droid models: R2-D2, gonk...)
	if (ps->clientNum >= 0 && ps->clientNum < MAX_CLIENTS && cgs.clientinfo[ps->clientNum].noHandBolt)
	{
		return;
	}

	// Hide gun if disabled or using trueguns (the Z6's spinning barrel is drawn with the gun)
	if (!cg_drawGun.integer ||
		ps->zoomMode ||
		cg_trueguns.integer ||
		ps->weapon == WP_SABER ||
		ps->weapon == WP_MELEE)
	{
		if (ps->eFlags & EF_FIRING)
		{
			vec3_t origin = { 0 };
			VectorCopy(cg.refdef.vieworg, origin);
			VectorMA(origin, -8, cg.refdef.viewaxis[2], origin);
			CG_LightningBolt(&cg_entities[ps->clientNum]);
		}
		return;
	}

	if (cg.testGun)
	{
		return;
	}

	// FOV offset for viewmodel
	if (cg_fovViewmodelAdjust.integer && cgFov > 90)
	{
		fov_offset = -0.2f * (cgFov - 90);
	}
	else
	{
		fov_offset = 0;
	}

	cent = &cg_entities[cg.predictedPlayerState.clientNum];
	CG_RegisterWeapon(ps->weapon);
	weapon = &cg_weapons[ps->weapon];

	//
	// Build base "hand" entity (right-hand weapon)
	//
	memset(&hand, 0, sizeof(hand));

	CG_CalculateWeaponPosition(hand.origin, angles);

	VectorMA(hand.origin, cg_gunX.value, cg.refdef.viewaxis[0], hand.origin);
	VectorMA(hand.origin, cg_gunY.value, cg.refdef.viewaxis[1], hand.origin);
	VectorMA(hand.origin, cg_gunZ.value + fov_offset, cg.refdef.viewaxis[2], hand.origin);

	AnglesToAxis(angles, hand.axis);

	if (cg_fovViewmodel.integer)
	{
		float frac_dist_fov = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
		float frac_weap_fov = 1.0f / frac_dist_fov * tanf(cg_fovViewmodel.value * (M_PI / 180) * 0.5f);
		VectorScale(hand.axis[0], frac_weap_fov, hand.axis[0]);
	}

	// Animation mapping
	{
		float currentFrame = 0.0f;

		if (cent->currentState.eType == ET_NPC)
		{
			if (!cent->npcClient)
			{
				return;
			}
			ci = cent->npcClient;
		}
		else
		{
			ci = &cgs.clientinfo[cent->currentState.clientNum];
		}

		trap->G2API_GetBoneFrame(cent->ghoul2, "lower_lumbar", cg.time, &currentFrame, cgs.game_models, 0);

		hand.frame = CG_MapTorsoToWeaponFrame(ceil(currentFrame), ps->torsoAnim);
		hand.oldframe = CG_MapTorsoToWeaponFrame(floor(currentFrame), ps->torsoAnim);
		hand.backlerp = 1.0f - (currentFrame - floor(currentFrame));

		if (hand.frame == -1)
		{
			hand.frame = hand.oldframe = 0;
			hand.backlerp = 0;
		}
		else if (hand.oldframe == -1)
		{
			hand.oldframe = hand.frame;
			hand.backlerp = 0;
		}
	}

	hand.hModel = weapon->handsModel;
	hand.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;

	//
	// SINGLE WEAPON PATH
	//
	if (!(ps->eFlags & EF3_DUAL_WEAPONS) ||
		(ps->weapon != WP_BRYAR_PISTOL &&
			ps->weapon != WP_REY &&
			ps->weapon != WP_JANGO &&
			ps->weapon != WP_CLONEPISTOL))
	{
		CG_AddPlayerWeapon(&hand, ps, cent, angles, qfalse);
		return;
	}

	//
	// DUAL WEAPON PATH
	//

	//
	// RIGHT-HAND WEAPON (Ghoul2 index 1)
	//
	CG_AddViewWeaponDuals(
		&hand,
		ps,
		cent,
		angles,
		qfalse,     // first-person
		qfalse      // right-hand
	);

	//
	// LEFT-HAND WEAPON (Ghoul2 index 2)
	//
	{
		refEntity_t leftHand = hand;
		vec3_t leftAngles = { 0 };

		// Offset the left-hand weapon slightly
		leftHand.origin[1] -= 2.0f;
		leftHand.origin[2] -= 0.5f;

		VectorCopy(angles, leftAngles);
		leftAngles[YAW] += 20.0f;
		leftAngles[ROLL] += 20.0f;

		AnglesToAxis(leftAngles, leftHand.axis);

		if (cg_fovViewmodel.integer)
		{
			float frac_dist_fov = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
			float frac_weap_fov = 1.0f / frac_dist_fov * tanf(cg_fovViewmodel.value * (M_PI / 180) * 0.5f);
			VectorScale(leftHand.axis[0], frac_weap_fov, leftHand.axis[0]);
		}

		CG_AddViewWeaponDuals(
			&leftHand,
			ps,
			cent,
			leftAngles,
			qfalse,    // first-person
			qtrue      // left-hand
		);
	}
}

/*
==============================================================================

WEAPON SELECTION

==============================================================================
*/
#define ICON_WEAPONS	0
#define ICON_FORCE		1
#define ICON_INVENTORY	2

void CG_DrawIconBackground(void)
{
	int height = 0, x_add = 0, t = 0;
	const float in_time = cg.invenSelectTime + WEAPON_SELECT_TIME;
	const float wp_time = cg.weaponSelectTime + WEAPON_SELECT_TIME;
	const float fp_time = cg.forceSelectTime + WEAPON_SELECT_TIME;
	int draw_type = 0;
	int prongs_on = 0;

	// don't display if dead
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		//simple hud
		return;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] ==
		TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		return;
	}

	if ((g_SerenityJediEngineHudMode.integer == 2 || g_SerenityJediEngineHudMode.integer == 3)/* && !cg_drawSelectionScrollBar.integer*/)
	{
		return;
	}

	const int x2 = 30;
	const int y2 = SCREEN_HEIGHT - 70;

	int prong_left_x = x2 + 37;
	int prong_right_x = x2 + 544;

	if (in_time > wp_time)
	{
		draw_type = cgs.media.inventoryIconBackground;
		prongs_on = cgs.media.inventoryProngsOn;
		cg.iconSelectTime = cg.invenSelectTime;
	}
	else
	{
		draw_type = cgs.media.weaponIconBackground;
		prongs_on = cgs.media.weaponProngsOn;
		cg.iconSelectTime = cg.weaponSelectTime;
	}

	if (fp_time > in_time && fp_time > wp_time)
	{
		draw_type = cgs.media.forceIconBackground;
		prongs_on = cgs.media.forceProngsOn;
		cg.iconSelectTime = cg.forceSelectTime;
	}

	if (cg.iconSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		if (cg.iconHUDActive) // The time is up, but we still need to move the prongs back to their original position
		{
			t = cg.time - (cg.iconSelectTime + WEAPON_SELECT_TIME);
			cg.iconHUDPercent = t / 130.0f;
			cg.iconHUDPercent = 1 - cg.iconHUDPercent;

			if (cg.iconHUDPercent < 0)
			{
				cg.iconHUDActive = qfalse;
				cg.iconHUDPercent = 0;
			}

			x_add = 8 * cg.iconHUDPercent;

			height = (int)(60.0f * cg.iconHUDPercent);
			CG_DrawPic(x2 + 60, y2 + 30, 460, -height, draw_type); // Top half
			CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, draw_type); // Bottom half
		}
		else
		{
			x_add = 0;
		}

		// don't display if dead
		if (cg.snap->ps.stats[STAT_HEALTH] >= 0)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(prong_left_x + x_add, y2 - 10, 40, 80, cgs.media.weaponProngsOff);
			CG_DrawPic(prong_right_x - x_add, y2 - 10, -40, 80, cgs.media.weaponProngsOff);
		}

		return;
	}
	prong_left_x = x2 + 37;
	prong_right_x = x2 + 544;

	if (!cg.iconHUDActive)
	{
		t = cg.time - cg.iconSelectTime;
		cg.iconHUDPercent = t / 130.0f;

		// Calc how far into opening sequence we are
		if (cg.iconHUDPercent > 1)
		{
			cg.iconHUDActive = qtrue;
			cg.iconHUDPercent = 1;
		}
		else if (cg.iconHUDPercent < 0)
		{
			cg.iconHUDPercent = 0;
		}
	}
	else
	{
		cg.iconHUDPercent = 1;
	}

	trap->R_SetColor(colorTable[CT_WHITE]);
	height = (int)(60.0f * cg.iconHUDPercent);
	CG_DrawPic(x2 + 60, y2 + 30, 460, -height, draw_type); // Top half
	CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, draw_type); // Bottom half

	// And now for the prongs
	cgs.media.currentBackground = ICON_WEAPONS;
	const qhandle_t background = prongs_on;

	// Side Prongs
	trap->R_SetColor(colorTable[CT_WHITE]);
	x_add = 8 * cg.iconHUDPercent;
	CG_DrawPic(prong_left_x + x_add, y2 - 10, 40, 80, background);
	CG_DrawPic(prong_right_x - x_add, y2 - 10, -40, 80, background);
}

/*
===========================
cg_Bot_Is_Saber_Class
Client-side version of Bot_Is_Saber_Class
Uses botclass from entityState_t
===========================
*/
static qboolean cg_Bot_Is_Saber_Class(const int botClass)
{
	// Fallback: if botClass is 0 or invalid, assume saber class
	// This ensures WP_SABER and WP_MELEE remain selectable for players
	if (botClass <= 0)
	{
		return qtrue;
	}
	switch (botClass)
	{
	case BCLASS_ALORA:
	case BCLASS_CULTIST:
	case BCLASS_DESANN:
	case BCLASS_JEDI:
	case BCLASS_JEDIMASTER:
	case BCLASS_JEDITRAINER:
	case BCLASS_KYLE:
	case BCLASS_RAY:
	case BCLASS_LUKE:
	case BCLASS_MORGANKATARN:
	case BCLASS_REBORN:
	case BCLASS_REBORN_TWIN:
	case BCLASS_REBORN_MASTER:
	case BCLASS_SABER_DROID:
	case BCLASS_SHADOWTROOPER:
	case BCLASS_SERENITY:
	case BCLASS_CADENCE:
	case BCLASS_YODA:
	case BCLASS_PADAWAN:
	case BCLASS_SITHLORD:
	case BCLASS_DOOKU:
	case BCLASS_VADER:
	case BCLASS_SITH:
	case BCLASS_APPRENTICE:
	case BCLASS_JEDIKNIGHT1:
	case BCLASS_JEDIKNIGHT2:
	case BCLASS_JEDIKNIGHT3:
	case BCLASS_SABERNOFP:
	case BCLASS_MANDO_SABER_NO_FP_ARMOUR:
	case BCLASS_SITHWORRIOR1:
	case BCLASS_SITHWORRIOR2:
	case BCLASS_SITHWORRIOR3:
	case BCLASS_SITHINQUISITOR1:
	case BCLASS_SITHINQUISITOR2:
	case BCLASS_SITHINQUISITOR3:
	case BCLASS_DUELS:
	case BCLASS_GRIEVOUS:
	case BCLASS_STAFF:
	case BCLASS_STAFFDARK:
	case BCLASS_UNSTABLESABER:
	case BCLASS_OBIWAN:
		return qtrue;

	default:
		return qfalse;
	}
}

static qboolean CG_WeaponCheck(const int weap)
{
	if (cg.snap->ps.ammo[weaponData[weap].ammoIndex] < weaponData[weap].energyPerShot &&
		cg.snap->ps.ammo[weaponData[weap].ammoIndex] < weaponData[weap].altEnergyPerShot)
	{
		return qfalse;
	}

	return qtrue;
}/*
===============
CG_WeaponSelectable
Modernized for:
- FIRST_WEAPON → LAST_USEABLE_WEAPON
- Class-based restrictions (botclass)
- sv_cheats override (except where explicitly disallowed)
- Ammo and detpack rules
===============
*/
static qboolean CG_WeaponSelectable(const int i)
{
	// Invalid or non-selectable weapon index
	if (i < FIRST_SELECTABLE_WEAPON || i > LAST_SELECTABLE_WEAPON)
	{
		return qfalse;
	}

	if (cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < weaponData[i].energyPerShot &&
		cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < weaponData[i].altEnergyPerShot)
	{
		return qfalse;
	}

	if (i == WP_DET_PACK && cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < 1 &&
		!cg.predictedPlayerState.hasDetPackPlanted)
	{
		return qfalse;
	}

	if (!(BG_HasWeapon(cg.predictedPlayerState.stats, i)))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===================
CG_DrawWeaponSelect
Modernized for:
- FIRST_SELECTABLE_WEAPON → LAST_SELECTABLE_WEAPON
- Numeric order only
- Thermal/Tripmine/Detpack cycling preserved
- Class-based restrictions via CG_WeaponSelectable
===================
*/
void CG_DrawWeaponSelect(void)
{
	int i = 0;
	int count = 0;
	int side_left_icon_cnt = 0, side_right_icon_cnt = 0;
	const int y_offset = 0;

	// Cannot cycle while on emplaced gun
	if (cg.predictedPlayerState.emplacedIndex)
	{
		cg.weaponSelectTime = 0;
	}

	// HUD timeout
	if (cg.weaponSelectTime + WEAPON_SELECT_TIME < cg.time)
	{
		return;
	}

	// Dead players do not show weapon select
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// Saber lock cinematic hides HUD
	if ((cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING)) &&
		g_saberLockCinematicCamera.integer)
	{
		return;
	}

	// HUD mode restrictions
	if ((g_SerenityJediEngineHudMode.integer == 2 ||
		g_SerenityJediEngineHudMode.integer == 3) &&
		!cg_drawSelectionScrollBar.integer)
	{
		return;
	}

	// Clear pickup display
	cg.itemPickupTime = 0;

	// Count selectable weapons
	for (i = FIRST_SELECTABLE_WEAPON; i <= LAST_SELECTABLE_WEAPON; i++)
	{
		if (BG_HasWeapon(cg.predictedPlayerState.stats, i) && CG_WeaponSelectable(i))
		{
			count++;
		}
	}

	if (count == 0)
	{
		return;
	}

	// Determine how many icons to show on each side
	const int side_max = 3;
	const int hold_count = count - 1;

	if (hold_count <= 0)
	{
		side_left_icon_cnt = 0;
		side_right_icon_cnt = 0;
	}
	else if (count > 2 * side_max)
	{
		side_left_icon_cnt = side_max;
		side_right_icon_cnt = side_max;
	}
	else
	{
		side_left_icon_cnt = hold_count / 2;
		side_right_icon_cnt = hold_count - side_left_icon_cnt;
	}

	// Icon sizes
	const int small_icon_size = 22;
	const int big_icon_size = 45;
	const int pad = 12;

	const int x = 320;
	const int y = 410;

	trap->R_SetColor(colorTable[CT_WHITE]);

	//
	// LEFT SIDE ICONS
	//
	int hold_x = x - (big_icon_size / 2 + pad + small_icon_size);
	int icon_cnt = 0;

	i = cg.weaponSelect - 1;
	if (i < FIRST_SELECTABLE_WEAPON)
	{
		i = LAST_SELECTABLE_WEAPON;
	}

	while (icon_cnt < side_left_icon_cnt)
	{
		if (i < FIRST_SELECTABLE_WEAPON)
		{
			i = LAST_SELECTABLE_WEAPON;
		}

		if (BG_HasWeapon(cg.predictedPlayerState.stats, i) && CG_WeaponSelectable(i))
		{
			CG_RegisterWeapon(i);

			if (CG_WeaponCheck(i) == qfalse)
			{
				CG_DrawPic(hold_x, y + 10 + y_offset,
					small_icon_size, small_icon_size,
					cgs.media.weaponIcons_NA[i]);
			}
			else
			{
				CG_DrawPic(hold_x, y + 10 + y_offset,
					small_icon_size, small_icon_size,
					cgs.media.weaponIcons[i]);
			}

			hold_x -= small_icon_size + pad;
			icon_cnt++;
		}

		i--;
		if (i < FIRST_SELECTABLE_WEAPON)
		{
			i = LAST_SELECTABLE_WEAPON;
		}
	}

	//
	// CENTER ICON (FIXED: must be selectable)
	//
	if (CG_WeaponSelectable(cg.weaponSelect) == qtrue &&
		cgs.media.weaponIcons[cg.weaponSelect])
	{
		CG_RegisterWeapon(cg.weaponSelect);

		if (CG_WeaponCheck(cg.weaponSelect) == qfalse)
		{
			CG_DrawPic(x - big_icon_size / 2.0f,
				y - (big_icon_size - small_icon_size) / 2.0f + 10 + y_offset,
				big_icon_size, big_icon_size,
				cgs.media.weaponIcons_NA[cg.weaponSelect]);
		}
		else
		{
			CG_DrawPic(x - big_icon_size / 2.0f,
				y - (big_icon_size - small_icon_size) / 2.0f + 10 + y_offset,
				big_icon_size, big_icon_size,
				cgs.media.weaponIcons[cg.weaponSelect]);
		}
	}

	//
	// RIGHT SIDE ICONS
	//
	hold_x = x + big_icon_size / 2 + pad;
	icon_cnt = 0;

	i = cg.weaponSelect + 1;
	if (i > LAST_SELECTABLE_WEAPON)
	{
		i = FIRST_SELECTABLE_WEAPON;
	}

	while (icon_cnt < side_right_icon_cnt)
	{
		if (i > LAST_SELECTABLE_WEAPON)
		{
			i = FIRST_SELECTABLE_WEAPON;
		}

		if (BG_HasWeapon(cg.predictedPlayerState.stats, i) && CG_WeaponSelectable(i))
		{
			CG_RegisterWeapon(i);

			if (CG_WeaponCheck(i) == qfalse)
			{
				CG_DrawPic(hold_x, y + 10 + y_offset,
					small_icon_size, small_icon_size,
					cgs.media.weaponIcons_NA[i]);
			}
			else
			{
				CG_DrawPic(hold_x, y + 10 + y_offset,
					small_icon_size, small_icon_size,
					cgs.media.weaponIcons[i]);
			}

			hold_x += small_icon_size + pad;
			icon_cnt++;
		}

		i++;
		if (i > LAST_SELECTABLE_WEAPON)
		{
			i = FIRST_SELECTABLE_WEAPON;
		}
	}

	//
	// DRAW WEAPON NAME (FIXED: must be selectable)
	//
	if (CG_WeaponSelectable(cg.weaponSelect) == qtrue &&
		cg_weapons[cg.weaponSelect].item)
	{
		vec4_t text_color = { .875f, .718f, .121f, 1.0f };
		char text[1024] = { 0 };
		char upper_key[1024] = { 0 };

		strcpy(upper_key, cg_weapons[cg.weaponSelect].item->classname);

		if (trap->SE_GetStringTextString(
			va("MD_MP_GAME_%s", Q_strupr(upper_key)),
			text, sizeof(text)))
		{
			CG_DrawProportionalString(320, y + 45 + y_offset,
				text, UI_CENTER | UI_SMALLFONT,
				text_color);
		}
		else
		{
			CG_DrawProportionalString(320, y + 45 + y_offset,
				cg_weapons[cg.weaponSelect].item->classname,
				UI_CENTER | UI_SMALLFONT,
				text_color);
		}
	}

	trap->R_SetColor(NULL);
}

static qboolean IsCyclingReloadableGun(const int weap)
{
	switch (weap)
	{
	case WP_BRYAR_OLD:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_Z6_ROTARY_CANNON:
	case WP_BRYAR_PISTOL:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_REBELRIFLE:
	case WP_REY:
	case WP_JANGO:
	case WP_BOBA:
	case WP_CLONEPISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void CG_CycleWeaponFail(void)
{
	// Only run for reloadable guns
	if (!IsCyclingReloadableGun(cg.snap->ps.weapon))
		return;

	// Play a local fail sound
	trap->S_StartLocalSound(
		trap->S_RegisterSound("sound/weapons/reloadfail.mp3"),
		CHAN_LOCAL
	);
}

/*
===============
CG_NextWeapon_f
===============
*/
void CG_NextWeapon_f(void)
{
	int i = 0;
	const int original = cg.weaponSelect;

	if (CG_MDWheel_SwitchRing())
	{
		return;
	}
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];

		if (ci->botSkill == -1)   // real human player
		{
			CG_CycleWeaponFail();
		}
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	/*
	==========================
	Cycle forward through weapons
	==========================
	*/
	for (i = 0; i <= (LAST_SELECTABLE_WEAPON - FIRST_SELECTABLE_WEAPON); i++)
	{
		// Move forward
		cg.weaponSelect++;

		// Wrap around
		if (cg.weaponSelect > LAST_SELECTABLE_WEAPON)
		{
			cg.weaponSelect = FIRST_SELECTABLE_WEAPON;
		}

		// Skip weapons the player does not own
		if ((BG_HasWeapon(cg.snap->ps.stats, cg.weaponSelect)) == 0)
		{
			continue;
		}

		// Skip weapons the player cannot use (class, ammo, detpack rules)
		if (CG_WeaponSelectable(cg.weaponSelect) == qfalse)
		{
			continue;
		}

		// Found a valid weapon
		break;
	}
	if (i > (LAST_SELECTABLE_WEAPON - FIRST_SELECTABLE_WEAPON))
	{
		cg.weaponSelect = original;
		return;
	}
	else
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
}

/*
===============
CG_PrevWeapon_f
===============
*/
void CG_PrevWeapon_f(void)
{
	int i = 0;
	const int original = cg.weaponSelect;

	if (CG_MDWheel_SwitchRing())
	{
		return;
	}
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];

		if (ci->botSkill == -1)   // real human player
		{
			CG_CycleWeaponFail();
		}
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	/*
	==========================
	Cycle backward through weapons
	==========================
	*/
	for (i = 0; i <= (LAST_SELECTABLE_WEAPON - FIRST_SELECTABLE_WEAPON); i++)
	{
		// Move backward
		cg.weaponSelect--;

		// Wrap around
		if (cg.weaponSelect < FIRST_SELECTABLE_WEAPON)
		{
			cg.weaponSelect = LAST_SELECTABLE_WEAPON;
		}

		// Skip weapons the player does not own
		if ((BG_HasWeapon(cg.snap->ps.stats, cg.weaponSelect)) == 0)
		{
			continue;
		}

		// Skip weapons the player cannot use (class, ammo, detpack rules)
		if (CG_WeaponSelectable(cg.weaponSelect) == qfalse)
		{
			continue;
		}

		// Found a valid weapon
		break;
	}
	if (i > (LAST_SELECTABLE_WEAPON - FIRST_SELECTABLE_WEAPON))
	{
		cg.weaponSelect = original;
	}
	else
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
}

/*
===============
CG_Weapon_f
===============
*/
void CG_Weapon_f(void)
{
	if (!cg.snap)
	{
		return;
	}
	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.weapon == WP_BRYAR_OLD)
	{
		return;
	}

	if ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	int num = atoi(CG_Argv(1));

	if (num < FIRST_SELECTABLE_WEAPON || num > LAST_SELECTABLE_WEAPON)
	{
		return;
	}

	if (num == 1 && cg.snap->ps.weapon == WP_SABER
		&& !((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
	{
		if (cg.snap->ps.weaponTime < 1)
		{
			// SP: while any blade is on, the saber key takes the fists - also with only one of two sabers lit, or one of
			// a staff's blades (saberHolstered 1; here that turned the other blade off as well). All off: both on.
			if (cg.snap->ps.saberHolstered != 2 && CG_WeaponSelectable(WP_MELEE))
			{
				num = WP_MELEE;

				cg.weaponSelectTime = cg.time;

				if (cg.weaponSelect != num)
				{
					trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
				}

				cg.weaponSelect = num;
			}
			else
			{
				trap->SendConsoleCommand("sv_saberswitch\n");
			}
		}
		return;
	}

	//rww - hack to make weapon numbers same as single player
	if (num > WP_STUN_BATON)
	{
		//num++;
		num += 2; //I suppose this is getting kind of crazy, what with the wp_melee in there too now.
	}
	else
	{
		if (BG_HasWeapon(cg.snap->ps.stats, WP_SABER))
		{
			num = WP_SABER;
		}
		else
		{
			num = WP_MELEE;
		}
	}

	if (num < FIRST_SELECTABLE_WEAPON || num > LAST_SELECTABLE_WEAPON)
	{
		//other weapons are off limits due to not actually being weapon weapons
		return;
	}

	if (num >= WP_THERMAL && num <= WP_DET_PACK)
	{
		int weap = 0, i = 0;

		if (cg.snap->ps.weapon >= WP_THERMAL &&
			cg.snap->ps.weapon <= WP_DET_PACK)
		{
			// already in cycle range so start with next cycle item
			weap = cg.snap->ps.weapon + 1;
		}
		else
		{
			// not in cycle range, so start with thermal detonator
			weap = WP_THERMAL;
		}

		// prevent an endless loop
		while (i <= 4)
		{
			if (weap > WP_DET_PACK)
			{
				weap = WP_THERMAL;
			}

			if (CG_WeaponSelectable(weap))
			{
				num = weap;
				break;
			}

			weap++;
			i++;
		}
	}

	if (!CG_WeaponSelectable(num))
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
	{
		if (num == WP_SABER)
		{
			//don't have saber, try melee on the same slot
			num = WP_MELEE;

			if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
			{
				return;
			}
		}
		else
		{
			return; // don't have the weapon
		}
	}

	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}

	cg.weaponSelect = num;
}

//Version of the above which doesn't add +2 to a weapon.  The above can't
//triger WP_MELEE or WP_STUN_BATON.  Derogatory comments go here.
void CG_WeaponClean_f(void)
{
	int i = 0;

	if (!cg.snap)
	{
		return;
	}

	const int clientNum = cg.snap->ps.clientNum;

	if (clientNum < 0 || clientNum >= MAX_CLIENTS) // use the actual array size
	{
		return;
	}

	const int botClass = cg_entities[clientNum].currentState.botclass;

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if ((cg.predictedPlayerState.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	if (cg.snap->ps.weapon == WP_BRYAR_OLD && botClass != BCLASS_SBD)
	{
		return;
	}

	int num = atoi(CG_Argv(1));

	if (num < 1 || num > LAST_SELECTABLE_WEAPON)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	if (num == 1 && cg.snap->ps.weapon == WP_SABER)
	{
		if (cg.snap->ps.weaponTime < 1)
		{
			trap->SendConsoleCommand("sv_saberswitch\n");
		}
		return;
	}

	if (num == WP_STUN_BATON)
	{
		if (BG_HasWeapon(cg.snap->ps.stats, WP_SABER))
		{
			num = WP_SABER;
		}
		else
		{
			num = WP_MELEE;
		}
	}

	if (num > LAST_SELECTABLE_WEAPON + 1)
	{
		//other weapons are off limits due to not actually being weapon weapons
		return;
	}

	if (!CG_WeaponSelectable(num))
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
	{
		if (num == WP_SABER)
		{
			//don't have saber, try melee on the same slot
			num = WP_MELEE;

			if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
			{
				return;
			}
		}
		else
		{
			return; // don't have the weapon
		}
	}

	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}

	cg.weaponSelect = num;
}

/*
===================
CG_OutOfAmmoChange

The current weapon has just run out of ammo
===================
*/
void CG_OutOfAmmoChange(const int old_weapon)
{
	cg.weaponSelectTime = cg.time;

	for (int i = LAST_SELECTABLE_WEAPON; i > 0; i--) //We don't want the emplaced or turret
	{
		if (CG_WeaponSelectable(i))
		{
			if (cg_autoSwitch.integer != 1 || i != WP_TRIP_MINE && i != WP_DET_PACK && i != WP_THERMAL && i !=
				WP_ROCKET_LAUNCHER)
			{
				if (i != old_weapon)
				{
					//don't even do anything if we're just selecting the weapon we already have/had
					cg.weaponSelect = i;
					break;
				}
			}
		}
	}

	trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
}

/*
===================================================================================================

WEAPON EVENTS

===================================================================================================
*/

void CG_GetClientWeaponMuzzleBoltPoint(const int cl_index, vec3_t to)
{
	mdxaBone_t boltMatrix = { 0 };

	if (cl_index < 0 || cl_index >= MAX_CLIENTS)
	{
		return;
	}

	centity_t* cent = &cg_entities[cl_index];

	if (!cent || !cent->ghoul2 || !trap->G2_HaveWeGhoul2Models(cent->ghoul2) ||
		!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		return;
	}

	trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, cent->turAngles, cent->lerpOrigin, cg.time,
		cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, to);
}

void CG_GetClientWeaponMuzzleBoltPointduals(const int cl_index, vec3_t to, const qboolean leftweap)
{
	mdxaBone_t boltMatrix = { 0 };

	// ---------------------------------------------------------
	// Select the correct ghoul2 model index:
	//   midx 1 = right pistol
	//   midx 2 = left pistol
	// ---------------------------------------------------------
	const int midx = (leftweap == qtrue) ? 2 : 1;

	// ---------------------------------------------------------
	// Validate client index
	// ---------------------------------------------------------
	if (cl_index < 0 || cl_index >= MAX_CLIENTS)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: invalid client index %d\n", cl_index);
		return;
	}

	centity_t* cent = &cg_entities[cl_index];

	// ---------------------------------------------------------
	// Validate centity and ghoul2
	// ---------------------------------------------------------
	if (!cent)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: cent NULL for client %d\n", cl_index);
		return;
	}

	if (!cent->ghoul2)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: ghoul2 NULL for client %d\n", cl_index);
		return;
	}

	if (!trap->G2_HaveWeGhoul2Models(cent->ghoul2))
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: no ghoul2 models for client %d\n", cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Ensure the correct pistol model is attached
	// (model index 1 = right pistol, 2 = left pistol)
	// ---------------------------------------------------------
	if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, midx))
	{
		Com_Printf(
			"CG_GetClientWeaponMuzzleBoltPointduals WARNING: model index %d missing for client %d (dual pistol)\n",
			midx, cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Retrieve bolt matrix
	// NOTE:
	//   Both pistols use bolt 0 ("*flash") inside their weapon model.
	//   The SetBoltInfo() call during initialization ensures correct mapping.
	// ---------------------------------------------------------
	qboolean gotMatrix = trap->G2API_GetBoltMatrix(
		cent->ghoul2,
		midx,
		0,                  // bolt index (always 0 for bryar pistols)
		&boltMatrix,
		cent->turAngles,
		cent->lerpOrigin,
		cg.time,
		cgs.game_models,
		cent->modelScale
	) ? qtrue : qfalse;

	if (gotMatrix == qfalse)
	{
		Com_Printf(
			"CG_GetClientWeaponMuzzleBoltPointduals WARNING: failed to get bolt matrix (model %d, client %d)\n",
			midx, cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Extract muzzle position from bolt matrix
	// ---------------------------------------------------------
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, to);
}

/*
================
CG_FireWeapon

Caused by an EV_FIRE_WEAPON event
================
*/
extern qboolean PM_WeponRestAnim(int anim);
extern qboolean PM_PainAnim(int anim);

void CG_FireWeapon(centity_t* cent, const qboolean alt_fire)
{
	int c = 0;

	const entityState_t* ent = &cent->currentState;

	if (ent->weapon == WP_NONE)
	{
		return;
	}
	if (ent->weapon >= WP_NUM_WEAPONS)
	{
		trap->Error(ERR_DROP, "CG_FireWeapon: ent->weapon >= WP_NUM_WEAPONS");
		return;
	}

	if (ent->weaponfiredelaytime > cg.time)
	{
		return;
	}

	if (PM_ReloadAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (PM_WeponRestAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (PM_PainAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (cg.predictedPlayerState.frozenTime > cg.time)
	{
		return; //this entity is mind-tricking the current client, so don't render it
	}

	if (ent->userInt3 & (1 << FLAG_FROZEN))
	{
		return;
	}

	const weaponInfo_t* weap = &cg_weapons[ent->weapon];

	// mark the entity as muzzle flashing, so when it is added it will
	// append the flash to the weapon model
	cent->muzzleFlashTime = cg.time;

	if (cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HEAVY)
	{
		cent->muzzleOverheatTime = cg.time;
	}

	if (cg.predictedPlayerState.clientNum == cent->currentState.number)
	{
		if (ent->weapon == WP_BRYAR_PISTOL && alt_fire ||
			ent->weapon == WP_BRYAR_OLD && alt_fire ||
			ent->weapon == WP_BOWCASTER && !alt_fire ||
			ent->weapon == WP_DEMP2 && alt_fire ||
			ent->weapon == WP_REY && alt_fire ||
			ent->weapon == WP_CLONEPISTOL && alt_fire)
		{
			float val = (cg.time - cent->currentState.constantLight) * 0.001f;

			if (val > 3.0f)
			{
				val = 3.0f;
			}
			if (val < 0.2f)
			{
				val = 0.2f;
			}

			val *= 2;

			CGCam_Shake(val, 250);
		}
		else if (ent->weapon == WP_ROCKET_LAUNCHER ||
			ent->weapon == WP_REPEATER && alt_fire ||
			ent->weapon == WP_FLECHETTE ||
			ent->weapon == WP_Z6_ROTARY_CANNON ||
			ent->weapon == WP_CONCUSSION && !alt_fire)
		{
			if (ent->weapon == WP_CONCUSSION)
			{
				if (!cg.renderingThirdPerson)
					//gives an advantage to being in 3rd person, but would look silly otherwise
				{
					//kick the view back
					cg.kick_angles[PITCH] = flrand(-10, -15);
					cg.kick_time = cg.time;
				}
			}
			else if (ent->weapon == WP_ROCKET_LAUNCHER ||
				ent->weapon == WP_REPEATER)
			{
				CGCam_Shake(flrand(2, 3), 350);
			}
			else if (ent->weapon == WP_Z6_ROTARY_CANNON)
			{
				CGCam_Shake(flrand(0.2, 0.5), 150);
			}
			else if (ent->weapon == WP_FLECHETTE)
			{
				if (alt_fire)
				{
					CGCam_Shake(flrand(2, 3), 350);
				}
				else
				{
					CGCam_Shake(1.5, 250);
				}
			}
		}
	}
	// lightning gun only does this this on initial press
	if (ent->weapon == WP_DEMP2)
	{
		if (cent->pe.lightningFiring)
		{
			return;
		}
	}
	// play a sound
	if (alt_fire)
	{
		// play a sound
		for (c = 0; c < 4; c++)
		{
			if (!weap->altFlashSound[c])
			{
				break;
			}
		}
		if (c > 0)
		{
			c = rand() % c;
			if (weap->altFlashSound[c])
			{
				trap->S_StartSound(NULL, ent->number, CHAN_WEAPON, weap->altFlashSound[c]);
			}
		}
	}
	else
	{
		// play a sound
		for (c = 0; c < 4; c++)
		{
			if (!weap->flashSound[c])
			{
				break;
			}
		}
		if (c > 0)
		{
			c = rand() % c;
			if (weap->flashSound[c])
			{
				trap->S_StartSound(NULL, ent->number, CHAN_WEAPON, weap->flashSound[c]);
			}
		}
	}
}

/*
=================
CG_BounceEffect

Caused by an EV_BOUNCE | EV_BOUNCE_HALF event
=================
*/
void CG_BounceEffect(const int weapon, vec3_t origin, vec3_t normal)
{
	switch (weapon)
	{
	case WP_THERMAL:
		if (rand() & 1)
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce1);
		}
		else
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce2);
		}
		break;

	case WP_SABER:
		if (rand() & 1)
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.saberBounce1);
		}
		else
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.saberBounce2);
		}
		break;

	case WP_BOWCASTER:
		trap->FX_PlayEffectID(cgs.effects.bowcasterBounceEffect, origin, normal, -1, -1, qfalse);
		break;

	case WP_FLECHETTE:
		trap->FX_PlayEffectID(cgs.effects.flechetteRicochetEffect, origin, normal, -1, -1, qfalse);
		break;

	default:
		if (rand() & 1)
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce1);
		}
		else
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce2);
		}
		break;
	}
}

qboolean CG_VehicleWeaponImpact(centity_t* cent)
{
	//see if this is a missile entity that's owned by a vehicle and should do a special, overridden impact effect
	if (cent->currentState.eFlags & EF_JETPACK_ACTIVE //hack so we know we're a vehicle Weapon shot
		&& cent->currentState.otherentityNum2
		&& g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX)
	{
		//missile is from a special vehWeapon
		vec3_t normal = { 0 };
		ByteToDir(cent->currentState.eventParm, normal);

		trap->FX_PlayEffectID(g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX, cent->lerpOrigin, normal,
			-1, -1, qfalse);
		return qtrue;
	}
	return qfalse;
}

/*
=================
CG_MissileHitWall

Caused by an EV_MISSILE_MISS event, or directly by local bullet tracing
=================
*/
void cg_missile_hit_wall(const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire, const int charge,
	const int powerups)
{
	int parm = 0;
	vec3_t up = { 0, 0, 1 };

	switch (weapon)
	{
	case WP_BRYAR_PISTOL:
		if (alt_fire)
		{
			parm = charge;
			FX_BryarAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarHitWall(origin, dir);
		}
		break;

	case WP_CONCUSSION:
		// the missile's flag, as SP (cg_weapons.cpp); this was the viewer's own Drain power (2026-12-14)
		if (powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitWall(origin, dir);
		}
		else
		{
			FX_ConcussionHitWall(origin, dir);
		}
		break;

	case WP_BRYAR_OLD:
		if (alt_fire)
		{
			parm = charge;
			FX_BryarsbdAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarsbdHitWall(origin, dir);
		}
		break;

	case WP_TURRET:
		FX_TurretHitWall(origin, dir);
		break;

	case WP_BLASTER:
	case WP_BATTLEDROID:
	case WP_REBELRIFLE:
	case WP_BOBA:
	case WP_JANGO:
	case WP_THEFIRSTORDER:
	case WP_REBELBLASTER:
	case WP_DROIDEKA:
		FX_BlasterWeaponHitWall(origin, dir);
		break;

	case WP_DISRUPTOR:
		FX_DisruptorAltMiss(origin, dir);
		break;

	case WP_BOWCASTER:
		FX_BowcasterHitWall(origin, dir);
		break;

	case WP_REPEATER:
		if (alt_fire)
		{
			FX_RepeaterAltHitWall(origin, dir);
		}
		else
		{
			FX_RepeaterHitWall(origin, dir);
		}
		break;

	case WP_DEMP2:
		if (alt_fire)
		{
			trap->FX_PlayEffectID(cgs.effects.mAltDetonate, origin, dir, -1, -1, qfalse);
		}
		else
		{
			FX_DEMP2_HitWall(origin, dir);
		}
		break;

	case WP_FLECHETTE:
		if (alt_fire)
		{
			FX_FlechetteWeaponalt_blow(origin, dir);
		}
		else
		{
			FX_FlechetteWeaponHitWall(origin, dir);
		}
		break;

	case WP_ROCKET_LAUNCHER:
		FX_RocketHitWall(origin, dir);
		break;

	case WP_THERMAL:
		trap->FX_PlayEffectID(cgs.effects.thermalExplosionEffect, origin, dir, -1, -1, qfalse);
		trap->FX_PlayEffectID(cgs.effects.thermalShockwaveEffect, origin, up, -1, -1, qfalse);
		break;

	case WP_CLONECARBINE:
		FX_CloneWeaponHitWall(origin, dir);
		break;

	case WP_CLONERIFLE:
		FX_CloneWeaponHitWall(origin, dir);
		break;

	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
	case WP_WRIST_BLASTER: // (SP, 2026-12-15)
		FX_CloneWeaponHitWall(origin, dir);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitWall(origin, dir);
		break;

	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitWall(origin, dir);
		break;

	case WP_REY:
		if (alt_fire)
		{
			parm = charge;
			FX_BryarAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarHitWall(origin, dir);
		}
		break;

	case WP_CLONEPISTOL:
		if (alt_fire)
		{
			parm = charge;
			FX_CloneAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_CloneWeaponHitWall(origin, dir);
		}
		break;

	case WP_EMPLACED_GUN:
		FX_EwebWeaponHitWall(origin, dir);
		break;

	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		FX_ATSTHitWall(weapon, origin, dir, alt_fire); // SP's AT-ST weapons (fx_atst.c, 2026-12-11)
		break;
	default:;
	}
}

/*
=================
cg_missile_hit_player
=================
*/
void cg_missile_hit_player(const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire, const int powerups)
{
	const qboolean humanoid = qtrue;
	vec3_t up = { 0, 0, 1 };

	// some weapons will make an explosion with the blood, while
	// others will just make the blood
	switch (weapon)
	{
	case WP_BRYAR_PISTOL:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_CONCUSSION:
		// the missile's flag, as SP (cg_weapons.cpp); this was the viewer's own Drain power (2026-12-14)
		if (powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_ConcussionHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_BRYAR_OLD:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_TURRET:
		FX_TurretHitPlayer(origin, dir, humanoid);
		break;

	case WP_BLASTER:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_REBELBLASTER:
	case WP_REBELRIFLE:
	case WP_JANGO:
	case WP_BOBA:
	case WP_DROIDEKA:
		FX_BlasterWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_DISRUPTOR:
		FX_DisruptorAltHit(origin, dir);
		break;

	case WP_BOWCASTER:
		FX_BowcasterHitPlayer(origin, dir, humanoid);
		break;

	case WP_REPEATER:
		if (alt_fire)
		{
			FX_RepeaterAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_RepeaterHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_DEMP2:
		if (alt_fire)
		{
			trap->FX_PlayEffectID(cgs.effects.mAltDetonate, origin, dir, -1, -1, qfalse);
		}
		else
		{
			FX_DEMP2_HitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_FLECHETTE:
		FX_FlechetteWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_ROCKET_LAUNCHER:
		FX_RocketHitPlayer(origin, dir, humanoid);
		break;

	case WP_THERMAL:
		trap->FX_PlayEffectID(cgs.effects.thermalExplosionEffect, origin, dir, -1, -1, qfalse);
		trap->FX_PlayEffectID(cgs.effects.thermalShockwaveEffect, origin, up, -1, -1, qfalse);
		break;
	case WP_EMPLACED_GUN:
		FX_EwebWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_CLONECARBINE:
		FX_CloneWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_CLONERIFLE:
		FX_CloneWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
	case WP_WRIST_BLASTER: // (SP, 2026-12-15)
		FX_CloneWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitPlayer(origin, dir);
		break;

	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitPlayer(origin, dir);
		break;

	case WP_REY:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_CLONEPISTOL:
		if (alt_fire)
		{
			FX_CloneAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_CloneWeaponHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		FX_ATSTHitPlayer(weapon, origin, dir, humanoid, alt_fire);
		break;

	default:
		break;
	}
}

/*
============================================================================

BULLETS

============================================================================
*/

/*
======================
CG_CalcmuzzlePoint
======================
*/
qboolean CG_CalcmuzzlePoint(const int entityNum, vec3_t muzzle)
{
	vec3_t forward = { 0 };

	if (entityNum == cg.snap->ps.clientNum)
	{
		vec3_t gunpoint = { 0 };
		vec3_t right = { 0 };
		//I'm not exactly sure why we'd be rendering someone else's crosshair, but hey.
		const int weapontype = cg.snap->ps.weapon;
		vec3_t weapon_muzzle = { 0 };
		const centity_t* pEnt = &cg_entities[cg.predictedPlayerState.clientNum];

		VectorCopy(WP_muzzlePoint[weapontype], weapon_muzzle);

		if (weapontype == WP_DISRUPTOR ||
			weapontype == WP_STUN_BATON ||
			weapontype == WP_MELEE ||
			weapontype == WP_SABER)
		{
			VectorClear(weapon_muzzle);
		}

		if (cg.renderingThirdPerson)
		{
			VectorCopy(pEnt->lerpOrigin, gunpoint);
			AngleVectors(pEnt->lerpAngles, forward, right, NULL);
		}
		else
		{
			VectorCopy(cg.refdef.vieworg, gunpoint);
			AngleVectors(cg.refdef.viewangles, forward, right, NULL);
		}

		if (weapontype == WP_EMPLACED_GUN && cg.snap->ps.emplacedIndex)
		{
			const centity_t* gun_ent = &cg_entities[cg.snap->ps.emplacedIndex];

			if (gun_ent)
			{
				vec3_t pitch_constraint = { 0 };

				VectorCopy(gun_ent->lerpOrigin, gunpoint);
				gunpoint[2] += 46;

				if (cg.renderingThirdPerson)
				{
					VectorCopy(pEnt->lerpAngles, pitch_constraint);
				}
				else
				{
					VectorCopy(cg.refdef.viewangles, pitch_constraint);
				}

				if (pitch_constraint[PITCH] > 40)
				{
					pitch_constraint[PITCH] = 40;
				}
				AngleVectors(pitch_constraint, forward, right, NULL);
			}
		}

		VectorCopy(gunpoint, muzzle);

		VectorMA(muzzle, weapon_muzzle[0], forward, muzzle);
		VectorMA(muzzle, weapon_muzzle[1], right, muzzle);

		if (weapontype == WP_EMPLACED_GUN && cg.snap->ps.emplacedIndex)
		{
			//Do nothing
		}
		else if (cg.renderingThirdPerson)
		{
			muzzle[2] += cg.snap->ps.viewheight + weapon_muzzle[2];
		}
		else
		{
			muzzle[2] += weapon_muzzle[2];
		}

		return qtrue;
	}

	const centity_t* cent = &cg_entities[entityNum];
	if (!cent->currentValid)
	{
		return qfalse;
	}

	VectorCopy(cent->currentState.pos.trBase, muzzle);

	AngleVectors(cent->currentState.apos.trBase, forward, NULL, NULL);
	const int anim = cent->currentState.legsAnim;
	if (anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1IDLE || anim == BOTH_CROUCH1) // BOTH_CROUCH1: MP's crouch as SP's (parity batch 9)
	{
		muzzle[2] += CROUCH_VIEWHEIGHT;
	}
	else
	{
		muzzle[2] += DEFAULT_VIEWHEIGHT;
	}

	VectorMA(muzzle, 14, forward, muzzle);

	return qtrue;
}

// create one instance of all the weapons we are going to use so we can just copy this info into each clients gun ghoul2 object in fast way
static void* g2WeaponInstances[WP_NUM_WEAPONS]; // indexed by weapon number: WP_TURRET is 32
static void* g2WeaponInstances2[WP_NUM_WEAPONS];
void* g2HolsterWeaponInstances[WP_NUM_WEAPONS];

void CG_InitG2Weapons(void)
{
	int i = 0;
	memset(g2WeaponInstances, 0, sizeof g2WeaponInstances);
	memset(g2WeaponInstances2, 0, sizeof g2WeaponInstances2);

	for (gitem_t* item = bg_itemlist + 1; item->classname; item++)
	{
		if (item->giType == IT_WEAPON)
		{
			assert(item->giTag < WP_NUM_WEAPONS);

			// initialise model (the Z6 rotary cannon in the hand: its model with a barrel bone, which
			// CG_Z6SpinBarrel spins, instead of rotary_cannon_w.glm, whose barrels are fixed to the gun)
			const char* hand_model = item->giTag == WP_Z6_ROTARY_CANNON
				? "models/weapons2/z6_rotary/model.glm" : item->world_model[0];
			trap->G2API_InitGhoul2Model(&g2WeaponInstances[item->giTag], hand_model, 0, 0, 0, 0, 0);
			trap->G2API_InitGhoul2Model(&g2WeaponInstances2[item->giTag], hand_model, 0, 0, 0, 0, 0);
			trap->G2API_InitGhoul2Model(&g2HolsterWeaponInstances[item->giTag], item->world_model[0], 0, 0, 0, 0, 0);

			if (g2WeaponInstances[item->giTag])
			{
				trap->G2API_SetBoltInfo(g2WeaponInstances[item->giTag], 0, 0);
				// now set up the gun bolt on it
				if (item->giTag == WP_SABER)
				{
					trap->G2API_AddBolt(g2WeaponInstances[item->giTag], 0, "*blade1");
				}
				else
				{
					trap->G2API_AddBolt(g2WeaponInstances[item->giTag], 0, "*flash");
				}
				i++;
			}

			if (g2WeaponInstances2[item->giTag])
			{
				trap->G2API_SetBoltInfo(g2WeaponInstances2[item->giTag], 0, 1);
				// now set up the gun bolt on it
				if (item->giTag == WP_SABER)
				{
					trap->G2API_AddBolt(g2WeaponInstances2[item->giTag], 0, "*blade1");
				}
				else
				{
					trap->G2API_AddBolt(g2WeaponInstances2[item->giTag], 0, "*flash");
				}
				i++;
			}

			i++; // (no stop at MAX_WEAPONS: this counts instances, not weapons, and there are more than 32 weapons)
		}
	}
}

void CG_ShutDownG2Weapons(void)
{
	for (int i = 0; i < WP_NUM_WEAPONS; i++)
	{
		trap->G2API_CleanGhoul2Models(&g2WeaponInstances[i]);
		trap->G2API_CleanGhoul2Models(&g2WeaponInstances2[i]);
		trap->G2API_CleanGhoul2Models(&g2HolsterWeaponInstances[i]);
	}
	CG_ScepterShutdown();
}

void* CG_G2WeaponInstance(const centity_t* cent, const int weapon)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		return g2WeaponInstances[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2WeaponInstances[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2WeaponInstances[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (ci->saber[0].model[0] &&
		ci->ghoul2Weapons[0])
	{
		return ci->ghoul2Weapons[0];
	}

	//If no custom then just use the default.
	return g2WeaponInstances[weapon];
}

void* CG_G2WeaponInstance2(const centity_t* cent, const int weapon)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		return g2WeaponInstances2[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2WeaponInstances2[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2WeaponInstances2[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (ci->saber[0].model[0] &&
		ci->ghoul2Weapons[0])
	{
		return ci->ghoul2Weapons[0];
	}

	//If no custom then just use the default.
	return g2WeaponInstances2[weapon];
}

void* CG_G2HolsterWeaponInstance(const centity_t* cent, const int weapon, const qboolean second_saber)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		return g2HolsterWeaponInstances[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2HolsterWeaponInstances[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2HolsterWeaponInstances[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (second_saber)
	{
		//return second_saber instance
		if (ci->saber[1].model[0] &&
			ci->ghoul2HolsterWeapons[1])
		{
			return ci->ghoul2HolsterWeapons[1];
		}
	}
	else
	{
		//return first saber instance
		if (ci->saber[0].model[0] &&
			ci->ghoul2HolsterWeapons[0])
		{
			return ci->ghoul2HolsterWeapons[0];
		}
	}

	//If no custom then just use the default.
	return g2HolsterWeaponInstances[weapon];
}

// what ghoul2 model do we want to copy ?
// what ghoul2 model do we want to copy ?
void CG_CopyG2WeaponInstance(const centity_t* cent, const int weapon_num, void* to_ghoul2)
{
	void* weapG2 = NULL;
	qboolean hasWeaponInstance = qfalse;

	if (cent == NULL)
	{
		trap->Print("CG_CopyG2WeaponInstance: cent is NULL\n");
		return;
	}

	if (weapon_num < 0 || weapon_num >= WP_NUM_WEAPONS)
	{
		trap->Print("CG_CopyG2WeaponInstance: invalid weapon_num %d\n", weapon_num);
		return;
	}

	weapG2 = CG_G2WeaponInstance(cent, weapon_num);
	if (weapG2 != NULL)
	{
		hasWeaponInstance = qtrue;
	}

	if (cent->currentState.eType != ET_NPC && cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS &&
		cgs.clientinfo[cent->currentState.number].noHandBolt)
	{
		// MovieDuels (port of SJE MP): a creature / droid model without a right hand (R2-D2's stun arm is inside the body,
		// the wampa and rancor fight with claws): no weapon model; bolt 0 would be some other tag on these skeletons
		hasWeaponInstance = qfalse;
		if (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
		}
	}

	if (hasWeaponInstance == qtrue)
	{
		if (weapon_num == WP_SABER)
		{
			clientInfo_t* ci = NULL;

			if (cent->currentState.eType == ET_NPC)
			{
				ci = cent->npcClient;
			}
			else if (cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS)
			{
				ci = &cgs.clientinfo[cent->currentState.number];
			}

			if (ci == NULL)
			{
				trap->G2API_CopySpecificGhoul2Model(weapG2, 0, to_ghoul2, 1);
			}
			else
			{
				int i = 0;

				// Try both the left hand saber and the right hand saber
				while (i < MAX_SABERS)
				{
					if (ci->saber[i].model[0] != '\0' &&
						ci->ghoul2Weapons[i] != NULL)
					{
						trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[i], 0, to_ghoul2, i + 1);
					}
					else if (ci->ghoul2Weapons[i] != NULL)
					{
						qboolean g2HasSecondSaber = qfalse;

						g2HasSecondSaber = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2) != 0 ? qtrue : qfalse);
						if (g2HasSecondSaber == qtrue)
						{
							// remove it now since we're switching away from sabers
							trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
						}

						trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[i]);
					}

					i++;
				}
			}
		}
		else
		{
			qboolean g2_has_second_saber = qfalse;

			g2_has_second_saber = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2) != 0 ? qtrue : qfalse);
			if (g2_has_second_saber == qtrue)
			{
				// remove it now since we're switching away from sabers
				trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
			}

			if (weapon_num == WP_EMPLACED_GUN)
			{
				// a bit of a hack to remove gun model when using an emplaced weap
				qboolean hasIndex1 = qfalse;

				hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
				if (hasIndex1 == qtrue)
				{
					trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
				}
			}
			else if (weapon_num == WP_MELEE)
			{
				// don't want a weapon on the model for this one
				qboolean hasIndex1 = qfalse;

				hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
				if (hasIndex1 == qtrue)
				{
					trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
				}
			}
			else
			{
				trap->G2API_CopySpecificGhoul2Model(weapG2, 0, to_ghoul2, 1);

				if ((cent->currentState.eFlags & EF3_DUAL_WEAPONS) &&
					(weapon_num == WP_BRYAR_PISTOL || // the weapon being copied: the snapshot can still say pistol after a switch
						weapon_num == WP_REY ||
						weapon_num == WP_JANGO ||
						weapon_num == WP_CLONEPISTOL))
				{
					void* weapG2_2 = CG_G2WeaponInstance2(cent, weapon_num);
					if (weapG2_2 != NULL)
					{
						trap->G2API_CopySpecificGhoul2Model(weapG2_2, 0, to_ghoul2, 2);
					}
				}
			}
		}
	}
	else
	{
		qboolean hasIndex1 = qfalse;

		hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
		if (hasIndex1 == qtrue)
		{
			trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
		}
	}
}

void CG_CheckPlayerG2Weapons(const playerState_t* ps, centity_t* cent)
{
	qboolean isFollow = qfalse;
	qboolean isNPC = qfalse;
	qboolean isDead = qfalse;
	qboolean hasTorsoBolt = qfalse;
	qboolean isSpectator = qfalse;
	qboolean needsUpdate = qfalse;

	if (ps == NULL)
	{
		trap->Print("CG_CheckPlayerG2Weapons: ps is NULL\n");
		return;
	}

	if (cent == NULL)
	{
		trap->Print("CG_CheckPlayerG2Weapons: cent is NULL\n");
		return;
	}

	isFollow = ((ps->pm_flags & PMF_FOLLOW) != 0 ? qtrue : qfalse);
	if (isFollow == qtrue)
	{
		return;
	}

	isNPC = (cent->currentState.eType == ET_NPC ? qtrue : qfalse);
	if (isNPC == qtrue)
	{
		trap->Print("CG_CheckPlayerG2Weapons: cent is NPC, skipping\n");
		return;
	}

	isDead = ((cent->currentState.eFlags & EF_DEAD) != 0 ? qtrue : qfalse);
	if (isDead == qtrue)
	{
		// no updating weapons when dead
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		return;
	}

	hasTorsoBolt = (cent->torsoBolt != 0 ? qtrue : qfalse);
	if (hasTorsoBolt == qtrue)
	{
		// got our limb cut off, no updating weapons until it's restored
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		return;
	}

	if (ps->clientNum < 0 || ps->clientNum >= MAX_CLIENTS)
	{
		trap->Print("CG_CheckPlayerG2Weapons: invalid ps->clientNum %d\n", ps->clientNum);
		return;
	}

	isSpectator = ((cgs.clientinfo[ps->clientNum].team == TEAM_SPECTATOR) ||
		(ps->persistant[PERS_TEAM] == TEAM_SPECTATOR) ? qtrue : qfalse);
	if (isSpectator == qtrue)
	{
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		cg_entities[ps->clientNum].ghoul2weapon = NULL;
		cg_entities[ps->clientNum].ghoul2weapon2 = NULL;

		cent->weapon = 0;
		cg_entities[ps->clientNum].weapon = 0;
		return;
	}

	// Determine if we need to update the weapon models
	if (cent->ghoul2 != NULL &&
		ps->clientNum == cent->currentState.number)
	{
		void* curWeapG2 = CG_G2WeaponInstance(cent, ps->weapon);
		void* curWeapG2_2 = CG_G2WeaponInstance2(cent, ps->weapon); // the predicted weapon, as the update below uses

		qboolean dualFlagSet = (((cent->currentState.eFlags & EF3_DUAL_WEAPONS) != 0) ? qtrue : qfalse);
		qboolean isSaberWeapon = (cent->currentState.weapon == WP_SABER ? qtrue : qfalse);
		qboolean hasSecondWeap = (cent->ghoul2weapon2 != NULL ? qtrue : qfalse);

		qboolean weaponChanged = (cent->ghoul2weapon != curWeapG2 ? qtrue : qfalse);
		qboolean dualWeapNeeded = (dualFlagSet == qtrue && isSaberWeapon == qfalse && (ps->weapon == WP_BRYAR_PISTOL || ps->weapon == WP_REY || ps->weapon == WP_JANGO || ps->weapon == WP_CLONEPISTOL) ? qtrue : qfalse);
		qboolean dualWeapActive = (curWeapG2_2 != NULL ? qtrue : qfalse);
		qboolean dualMismatch = qfalse;
		qboolean extraDualActive = qfalse;

		// dualMismatch: we need a second weapon but current instance doesn't match
		if (dualWeapNeeded == qtrue && dualWeapActive == qtrue && cent->ghoul2weapon2 != curWeapG2_2)
		{
			dualMismatch = qtrue;
		}

		// extraDualActive: we have a second weapon but shouldn't (no dual flag or saber)
		if (hasSecondWeap == qtrue &&
			(dualFlagSet == qfalse || isSaberWeapon == qtrue))
		{
			extraDualActive = qtrue;
		}

		// a second gun left on the model: switching away from the dual pistols while the snapshot still had the dual flag
		// copied the new weapon's second instance too (dual blasters), and nothing removed it afterwards
		if (ps->weapon != WP_SABER && dualWeapNeeded == qfalse &&
			trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			extraDualActive = qtrue;
		}

		if (weaponChanged == qtrue || dualMismatch == qtrue || extraDualActive == qtrue)
		{
			needsUpdate = qtrue;
		}
	}

	if (needsUpdate == qtrue)
	{
		// Copy weapon models into the player ghoul2
		CG_CopyG2WeaponInstance(cent, ps->weapon, cent->ghoul2);
		cent->ghoul2weapon = CG_G2WeaponInstance(cent, ps->weapon);

		if (((cent->currentState.eFlags & EF3_DUAL_WEAPONS) != 0) &&
			(ps->weapon == WP_BRYAR_PISTOL ||
				ps->weapon == WP_REY ||
				ps->weapon == WP_JANGO ||
				ps->weapon == WP_CLONEPISTOL))
		{
			cent->ghoul2weapon2 = CG_G2WeaponInstance2(cent, ps->weapon);
		}
		else
		{
			cent->ghoul2weapon2 = NULL;
		}

		// Saber sound transitions
		if (cent->weapon == WP_SABER &&
			cent->weapon != ps->weapon &&
			ps->saberHolstered == qfalse)
		{
			// switching away from the saber
			if (cgs.clientinfo[ps->clientNum].saber[0].soundOff &&
				ps->saberHolstered == qfalse)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[0].soundOff);
			}

			if (cgs.clientinfo[ps->clientNum].saber[1].soundOff &&
				cgs.clientinfo[ps->clientNum].saber[1].model[0] &&
				ps->saberHolstered == qfalse)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[1].soundOff);
			}
		}
		else if (ps->weapon == WP_SABER &&
			cent->weapon != ps->weapon &&
			cent->saberWasInFlight == qfalse)
		{
			// switching to the saber
			if (cgs.clientinfo[ps->clientNum].saber[0].soundOn)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[0].soundOn);
			}

			if (cgs.clientinfo[ps->clientNum].saber[1].soundOn)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[1].soundOn);
			}

			BG_SI_SetDesiredLength(&cgs.clientinfo[ps->clientNum].saber[0], 0, -1);
			BG_SI_SetDesiredLength(&cgs.clientinfo[ps->clientNum].saber[1], 0, -1);
		}

		cent->weapon = ps->weapon;
	}
}

/*
===============================================================================
MovieDuels weapon / force wheel (MD team request)

Press the "Weapon Wheel" key (or "Force Wheel"): a radial overlay of the weapons the player carries, or (weapnext /
weapprev, the mouse wheel) the force powers he knows. As MD SP (cg_main.cpp) it does not take the keys: he keeps
moving, jumping, using the force. The mouse turn moves its pointer (the view turns only a little and is given back on
close); the key again or attack takes the pointed one, alt attack toggles a gun's "On Person" (cg_holsterHide). His
attack / alt attack are the wheel's while it is open and until let go after it closed. The server learns that from
his moves themselves (the top bits of the usercmd's weapon byte, CG_MDWheel_CmdFlags; bg_misc.c BG_MDWheel_UserCmd
takes them out of the move there and in the prediction), not from a client command: a dedicated server ignores a
client's second command within a second (sv_floodProtect). No slowdown in MP (the server's time is everyone's). The
key's old bind ("ui_openmenu ingameWeaponWheelMenu") opens this wheel too (CG_IncomingConsoleCommand).
===============================================================================
*/
#define MDW_MAX_ITEMS	40
#define MDW_PANEL		240.0f	// half size of the slice scene (virtual 480-high units, kept round on wide screens)
// the panel: a round, square crop of the MD team's art (WeaponWheelPanel.tga, 2048x1024, made for a stretched 16:9
// screen), glow and all: gfx/menus/weaponwheel/WeaponWheelPanelRound.tga (1024x1024, Claude_Edits pk3). Its gold rim's
// inner edge is 0.789 of its half size (284 / 360); that edge goes at MDW_ART_RIM, as the old art's rim
#define MDW_ART_RIM		181.0f
#define MDW_ART_HALF	(MDW_ART_RIM * 360.0f / 284.0f)
#define MDW_RIM			180.0f	// the slices reach the gold rim
#define MDW_INNER		106.0f	// the slices start here (inside it: the names)
#define MDW_RADIUS		146.0f	// the icon ring
#define MDW_ICON		28.0f
#define MDW_ICON_HOVER	38.0f
#define MDW_DEADZONE	30.0f	// pointer this close to the centre = nothing picked
#define MDW_POINTER_MAX	175.0f
#define MDW_SCENE_DIST	100.0f	// the slice polygons: a small 3D scene in front of a 90 degree camera
#define MDW_SENSITIVITY		0.15f	// the mouse sensitivity while the wheel is open (as SP)
#define MDW_POINTER_SCALE	20.0f	// pointer units per degree of that (reduced) turn (as SP)

// the wheel's bits sit above every weapon number in the usercmd's weapon byte
typedef char mdWheelWeaponsFit[WP_NUM_WEAPONS <= MDWHEEL_CMD_OPEN ? 1 : -1];

extern char* showPowersName[];

static struct
{
	qboolean open;
	int ring;		// 0 weapons, 1 force powers
	int holdKey;	// the key that opened the wheel (-1 none): the wheel stays open only while it is held down
	float px, py;	// the pointer, relative to the centre
	int hover;		// index in items[], -1 none
	int items[MDW_MAX_ITEMS];
	qboolean avail[MDW_MAX_ITEMS];	// carried / known (the others are shown faded and can't be picked)
	int numItems;
	qboolean fresh;		// opened since the last frame: the angles below not read yet
	int openAngles[3];	// the usercmd angles of the last move before it opened: the view is given back on close
	int lastAngles[3];
	int lastButtons;
	qboolean blockButtons;	// attack / alt attack belong to the wheel (also the press that closed it, until let go)
	qhandle_t panelShader, sliceShader;
	sfxHandle_t clickSound;
	qboolean forceLevelsKnown;	// the server told his force levels (CG_MDWheel_ForceLevels_f)
	int forceLevels[NUM_FORCE_POWERS];
	int forceLevelsAsked;		// cg.time when they may be asked for again (CG_MDWheel_Open)
} mdWheel;

// the server command "mdfplv <one digit per force power>" (g_active.c G_MDWheel_SendForceLevels): his force levels, for
// "Level: N" - the snapshots carry only levitation's, sight's and speed's
void CG_MDWheel_ForceLevels_f(void)
{
	const char* levels = CG_Argv(1);

	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		mdWheel.forceLevels[i] = levels[0] >= '0' && levels[0] <= '9' ? levels[0] - '0' : 0;
		if (levels[0])
		{
			levels++;
		}
	}
	mdWheel.forceLevelsKnown = qtrue;
}

// a force power's level: the server's (above), else the snapshot's
static int CG_MDWheel_ForceLevel(const int fp)
{
	if (fp < 0 || fp >= NUM_FORCE_POWERS)
	{
		return 0;
	}
	return mdWheel.forceLevelsKnown ? mdWheel.forceLevels[fp] : cg.predictedPlayerState.fd.forcePowerLevel[fp];
}

// the same for the datapad (cg_newDraw.c): the level of one of the powers of the player he sees. known: qfalse when only the
// snapshot's three are there yet - the server is asked then
int CG_ForcePowerLevel(const int fp, qboolean* known)
{
	const qboolean own = cg.snap && cg.snap->ps.clientNum == cg.clientNum ? qtrue : qfalse;

	if (own && !mdWheel.forceLevelsKnown && cg.time >= mdWheel.forceLevelsAsked)
	{
		trap->SendClientCommand("mdfplv");
		mdWheel.forceLevelsAsked = cg.time + 3000;
	}
	if (known)
	{
		*known = own && mdWheel.forceLevelsKnown ? qtrue : qfalse;
	}
	if (own || !cg.snap || fp < 0 || fp >= NUM_FORCE_POWERS)
	{
		return CG_MDWheel_ForceLevel(fp);
	}
	return cg.snap->ps.fd.forcePowerLevel[fp];
}

// a force power with a slot on the wheel: the passive ones are never selected (as ForcePower_Valid, cg_draw.c)
static qboolean CG_MDWheel_ForceSlot(const int fp)
{
	return fp >= 0 && fp < NUM_FORCE_POWERS && fp != FP_LEVITATION && fp != FP_SABER_OFFENSE && fp != FP_SABER_DEFENSE
		&& fp != FP_SABERTHROW ? qtrue : qfalse;
}

// the guns any player can carry: always on the wheel, faded when he doesn't carry them. The droideka's and the SBD's
// (class weapons) are there only while he has them; the emplaced gun / turret never (above LAST_SELECTABLE_WEAPON).
static qboolean CG_MDWheel_PlayerWeapon(const int weapon)
{
	return weapon >= FIRST_SELECTABLE_WEAPON && weapon <= LAST_SELECTABLE_WEAPON && weapon != WP_DROIDEKA
		&& weapon != WP_BRYAR_OLD ? qtrue : qfalse;
}

// the weapon ring by type (MD team 2026-10-29), clockwise from the top: 0 saber and melee, 1 pistols, 2 rifles,
// 3 heavy weapons, 4 explosives
static int CG_MDWheel_WeaponGroup(const int weapon)
{
	switch (weapon)
	{
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_TUSKEN_STAFF:
	case WP_NOGHRI_STICK:
		return 0;
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
	case WP_CLONEPISTOL:
	case WP_REBELBLASTER:
	case WP_REY:
	case WP_JANGO:
	case WP_WRIST_BLASTER: // (SP's wheel, 2026-12-15)
		return 1;
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_TUSKEN_RIFLE:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_REBELRIFLE:
	case WP_BOBA:
		return 2;
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return 4;
	default:
		return 3; // repeater, DEMP2, flechette, rocket launcher, concussion, Z-6, droideka
	}
}

// in a type the weapons follow MD SP's weapon numbers (code/game/weapons.h: the saber, the classic guns, melee before
// the stun baton, the tusken rifle after the bowcaster, then the new guns), not MP's - the same order as SP's wheel.
// MP's bryar pistol is SP's blaster pistol, its old bryar SP's bryar pistol
static const int mdWheelWeaponOrder[] =
{
	WP_SABER, WP_BRYAR_PISTOL, WP_BLASTER, WP_DISRUPTOR, WP_BOWCASTER, WP_REPEATER, WP_DEMP2, WP_FLECHETTE,
	WP_ROCKET_LAUNCHER, WP_THERMAL, WP_TRIP_MINE, WP_DET_PACK, WP_CONCUSSION, WP_MELEE, WP_STUN_BATON, WP_BRYAR_OLD,
	WP_DROIDEKA, WP_WRIST_BLASTER, WP_TUSKEN_RIFLE, WP_TUSKEN_STAFF, WP_NOGHRI_STICK, WP_BATTLEDROID, WP_THEFIRSTORDER, WP_CLONECARBINE,
	WP_REBELBLASTER, WP_CLONERIFLE, WP_CLONECOMMANDO, WP_Z6_ROTARY_CANNON, WP_REBELRIFLE, WP_REY, WP_JANGO, WP_BOBA,
	WP_CLONEPISTOL
};
// every selectable weapon once (a new one must go in there too)
typedef char mdWheelWeaponOrderComplete[ARRAY_LEN(mdWheelWeaponOrder) == LAST_SELECTABLE_WEAPON - FIRST_SELECTABLE_WEAPON + 1
? 1 : -1];

// the force ring (MD team 2026-10-29): neutral powers across the top, light side down the right, dark side down the
// left, each side in the MD SP order (showPowers); the MP-only powers next to their kind
static const int mdWheelForceOrder[] =
{
	FP_ABSORB, FP_HEAL, FP_TEAM_HEAL, FP_PROTECT, FP_TELEPATHY, FP_LIGHTNING_STRIKE, FP_BLAST, FP_BLINDING, FP_PROJECTION,
	FP_REPULSE,
	FP_SPEED, FP_PUSH, FP_PULL, FP_SEE, FP_GRASP,
	FP_DRAIN, FP_LIGHTNING, FP_RAGE, FP_TEAM_FORCE, FP_GRIP, FP_DESTRUCTION, FP_STASIS, FP_FEAR, FP_DEADLYSIGHT, FP_INSANITY,
	FP_DARK_STASIS
};

// 0 neutral, 1 light, 2 dark (as the icon colours)
static int CG_MDWheel_ForceSide(const int fp)
{
	switch (fp)
	{
	case FP_ABSORB:
	case FP_HEAL:
	case FP_TEAM_HEAL:
	case FP_PROTECT:
	case FP_TELEPATHY:
	case FP_LIGHTNING_STRIKE:
	case FP_BLAST:
	case FP_BLINDING:
	case FP_REPULSE:
	case FP_PROJECTION:
		return 1;
	case FP_DRAIN:
	case FP_LIGHTNING:
	case FP_RAGE:
	case FP_TEAM_FORCE:
	case FP_GRIP:
	case FP_DESTRUCTION:
	case FP_STASIS:
	case FP_FEAR:
	case FP_DEADLYSIGHT:
	case FP_INSANITY:
	case FP_DARK_STASIS:
		return 2;
	default:
		return 0;
	}
}

static void CG_MDWheel_AddItem(const int item, const qboolean avail)
{
	if (mdWheel.numItems < MDW_MAX_ITEMS)
	{
		mdWheel.avail[mdWheel.numItems] = avail;
		mdWheel.items[mdWheel.numItems++] = item;
	}
}

static void CG_MDWheel_AddWeapon(const int weapon)
{
	const qboolean owned = BG_HasWeapon(cg.predictedPlayerState.stats, weapon) ? qtrue : qfalse;
	if (owned || CG_MDWheel_PlayerWeapon(weapon))
	{
		CG_MDWheel_AddItem(weapon, owned);
	}
}

static void CG_MDWheel_AddForce(const int fp)
{
	CG_MDWheel_AddItem(fp, cg.snap->ps.fd.forcePowersKnown & 1 << fp ? qtrue : qfalse);
}

// every slot in a fixed place: all player weapons / all selectable force powers, carried / known or not.
// Slot 0 is straight up, the others follow clockwise
static void CG_MDWheel_BuildItems(void)
{
	mdWheel.numItems = 0;
	if (mdWheel.ring == 0)
	{
		// by type; in a type in SP's weapon order (the saber first: straight up)
		for (int group = 0; group <= 4; group++)
		{
			for (int i = 0; i < (int)ARRAY_LEN(mdWheelWeaponOrder); i++)
			{
				if (CG_MDWheel_WeaponGroup(mdWheelWeaponOrder[i]) == group)
				{
					CG_MDWheel_AddWeapon(mdWheelWeaponOrder[i]);
				}
			}
		}
	}
	else
	{
		int side[3][NUM_FORCE_POWERS] = { 0 };
		int count[3] = { 0, 0, 0 };
		for (int i = 0; i < (int)ARRAY_LEN(mdWheelForceOrder); i++)
		{
			const int fp = mdWheelForceOrder[i];
			if (CG_MDWheel_ForceSlot(fp))
			{
				const int s = CG_MDWheel_ForceSide(fp);
				side[s][count[s]++] = fp;
			}
		}
		// the middle neutral power straight up, the rest of them on to the right; the light side down the right; the
		// dark side up the left (its first power at the top); the first neutral powers back to the top
		const int mid = count[0] / 2;
		for (int k = mid; k < count[0]; k++)
		{
			CG_MDWheel_AddForce(side[0][k]);
		}
		for (int k = 0; k < count[1]; k++)
		{
			CG_MDWheel_AddForce(side[1][k]);
		}
		for (int k = count[2] - 1; k >= 0; k--)
		{
			CG_MDWheel_AddForce(side[2][k]);
		}
		for (int k = 0; k < mid; k++)
		{
			CG_MDWheel_AddForce(side[0][k]);
		}
	}
}

static void CG_MDWheel_UpdateHover(void)
{
	mdWheel.hover = -1;
	if (mdWheel.numItems <= 0 || mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py < MDW_DEADZONE * MDW_DEADZONE)
	{
		return;
	}
	// clockwise from straight up, item 0 at the top
	float a = atan2f(mdWheel.px, -mdWheel.py);
	if (a < 0.0f)
	{
		a += 2.0f * (float)M_PI;
	}
	const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
	mdWheel.hover = (int)((a + step * 0.5f) / step) % mdWheel.numItems;
}

// (a menu or the console over it doesn't close it, as SP: it is there again when they go)
// Not in a cutscene or through another entity's eyes (a droid he steers, a security camera), as SP (in_camera,
// ps.viewEntity): CG_Draw2D draws neither the HUD nor the wheel then, so it was open unseen and took the attack presses.
// The move types as SP's "pm_type != PM_NORMAL": MP's jetpack (PM_JETPACK) and a gripped player (PM_FLOAT) are
// PM_NORMAL in SP, so only noclip, freeze, spectator and the intermissions keep it shut
// ... and not as SP's for an AT-ST, a super battle droid or a droideka (cg_main.cpp, NPC_class; DH 2026-12-12: "Rad bei SBD,
// Droideka und AT-ST sperren wie in SP? singleplayer"): MP's AT-ST is a walker one rides (CG_InATST), its droids the
// player's class (botclass)
extern qboolean CG_InServerCamera(void);
extern qboolean CG_InATST(void);
static qboolean CG_MDWheel_CanOpen(void)
{
	const int pmType = cg.predictedPlayerState.pm_type;
	int botClass;

	if (!cg.snap || cg.demoPlayback || cg.snap->ps.pm_flags & PMF_FOLLOW || cg.snap->ps.emplacedIndex
		|| (pmType != PM_NORMAL && pmType != PM_JETPACK && pmType != PM_FLOAT)
		|| cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || CG_InServerCamera() || CG_ViewEntityNum())
	{
		return qfalse;
	}
	botClass = cg_entities[cg.snap->ps.clientNum].currentState.botclass;
	if (botClass == BCLASS_SBD || botClass == BCLASS_DROIDEKA || CG_InATST()
		|| cg_entities[cg.snap->ps.clientNum].currentState.NPC_class == CLASS_ATST)
	{
		return qfalse;
	}
	return qtrue;
}

static void CG_MDWheel_GetCmd(usercmd_t* cmd)
{
	memset(cmd, 0, sizeof * cmd);
	trap->GetUserCmd(trap->GetCurrentCmdNumber(), cmd);
}

// the wheel's state for the server, in every move from the next one on (cg_view.c, the weapon of SetUserCmdValue):
// open, and whether attack / alt attack are the wheel's. The server and the prediction take it out of the move again
// (bg_misc.c BG_MDWheel_UserCmd), so both drop the same presses; the server gives the view's pitch back when it closes
int CG_MDWheel_CmdFlags(void)
{
	return (mdWheel.open ? MDWHEEL_CMD_OPEN : 0) | (mdWheel.blockButtons ? MDWHEEL_CMD_BUTTONS : 0);
}

static void CG_MDWheel_PickWeapon(const int num)
{
	// the checks of the weapon commands (CG_WeaponClean_f)
	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL || cg.snap->ps.emplacedIndex
		|| (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0
		|| cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		return;
	}
	if (cg.snap->ps.weapon == WP_BRYAR_OLD && cg_entities[cg.snap->ps.clientNum].currentState.botclass != BCLASS_SBD)
	{
		return;
	}
	if (!CG_WeaponSelectable(num))
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
	cg.weaponSelect = num;
}

static void CG_MDWheel_Close(const qboolean pick)
{
	if (!mdWheel.open)
	{
		return;
	}
	mdWheel.open = qfalse;
	if (pick && cg.snap && mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems && mdWheel.avail[mdWheel.hover])
	{
		const int item = mdWheel.items[mdWheel.hover];
		if (mdWheel.ring == 0)
		{
			CG_MDWheel_PickWeapon(item);
		}
		else if (cg.snap->ps.fd.forcePowersKnown & 1 << item)
		{
			cg.forceSelect = item;
			cg.forceSelectTime = cg.time;
		}
	}

	// the view where it was when the wheel opened (as SP): the yaw here (the engine's forced view angle; it takes the
	// world yaw), the pitch by the server (the client has no way to set it; g_active.c G_MDWheel_Move). Not when he
	// died or became a spectator: the spawn / the camera sets his view
	if (!mdWheel.fresh && cg.snap && cg.predictedPlayerState.stats[STAT_HEALTH] > 0
		&& cg.predictedPlayerState.pm_type != PM_SPECTATOR && cg.predictedPlayerState.pm_type != PM_INTERMISSION)
	{
		vec3_t angles;

		VectorCopy(cg.predictedPlayerState.viewangles, angles);
		angles[YAW] = AngleNormalize360(SHORT2ANGLE(mdWheel.openAngles[YAW]) + SHORT2ANGLE(cg.snap->ps.delta_angles[YAW]));
		trap->SetClientForceAngle(cg.time + 1000, angles);
	}
}

static void CG_MDWheel_Open(const int holdKey, const int ring)
{
	if (mdWheel.open || !CG_MDWheel_CanOpen())
	{
		return;
	}
	if (!mdWheel.panelShader)
	{
		// the MD team's panel art and the slice shader (shaders/md_weaponwheel.shader, MD Claude pk3)
		mdWheel.panelShader = trap->R_RegisterShaderNoMip("gfx/menus/weaponwheel/WeaponWheelPanelRound");
		mdWheel.sliceShader = trap->R_RegisterShaderNoMip("gfx/menus/weaponwheel/slice");
		mdWheel.clickSound = trap->S_RegisterSound("sound/interface/button1.wav");
	}
	// his force levels: the server sends them when they change; a cgame started again (vid_restart) has missed them, so it
	// asks (not more often: a dedicated server ignores a second client command within a second, sv_floodProtect)
	if (!mdWheel.forceLevelsKnown && cg.time >= mdWheel.forceLevelsAsked)
	{
		trap->SendClientCommand("mdfplv");
		mdWheel.forceLevelsAsked = cg.time + 3000;
	}
	// its angles / buttons from the move made this frame (CG_MDWheel_Frame): the last one without the wheel's bits, the
	// server takes the pitch from the same move
	mdWheel.fresh = qtrue;
	mdWheel.open = qtrue;
	mdWheel.ring = ring;
	mdWheel.holdKey = holdKey;
	mdWheel.px = mdWheel.py = 0.0f;
	mdWheel.hover = -1;
	mdWheel.blockButtons = qtrue;
}

// every wheel key holds the wheel open: it stays open only while the key is down, letting go takes the pick (DH
// 2026-12-11: "nur offen bleiben wenn man die buttons presst"; before, the force wheel and the old wheel bind were
// toggles). A wheel key pressed while the wheel is open already (another key opened it) does nothing; letting go of the
// key that opened it takes the pick (CG_MDWheel_Frame watches it too: the "-" command doesn't come when a menu took the
// key, and the old bind has no "-" command at all)

// "+md_wheel" / "-md_wheel" (the Controls row "Weapon Wheel"; a key's +command passes its key number)
void CG_MDWheel_Down_f(void)
{
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(trap->Cmd_Argc() > 1 ? atoi(CG_Argv(1)) : -1, 0);
	}
}

void CG_MDWheel_Up_f(void)
{
	CG_MDWheel_Close(qtrue);
}

// "+md_forcewheel" / "-md_forcewheel" (the Controls row "Force Wheel", MP's own): the same on the force ring
void CG_MDWheel_ForceDown_f(void)
{
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(trap->Cmd_Argc() > 1 ? atoi(CG_Argv(1)) : -1, 1);
	}
}

void CG_MDWheel_ForceUp_f(void)
{
	CG_MDWheel_Close(qtrue);
}

// "md_wheel_open": what an old "ui_openmenu ingameWeaponWheelMenu" bind is turned into (CG_IncomingConsoleCommand). Held
// down, the key's auto-repeat runs it again: that does nothing. Only without a key to hold (typed in the console) a
// second one takes the pick
void CG_MDWheel_Open_f(void)
{
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(trap->Key_GetKey("ui_openmenu ingameWeaponWheelMenu"), 0);
	}
	else if (mdWheel.holdKey <= 0)
	{
		CG_MDWheel_Close(qtrue);
	}
}

// weapnext / weapprev (the mouse wheel) switch the rings while the wheel is open (as SP)
qboolean CG_MDWheel_SwitchRing(void)
{
	if (!mdWheel.open)
	{
		return qfalse;
	}
	mdWheel.ring ^= 1;
	mdWheel.hover = -1;
	trap->S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
	return qtrue;
}

// the mouse sensitivity scale while the wheel is open (cg_view.c, SetUserCmdValue)
float CG_MDWheel_SensitivityScale(void)
{
	return mdWheel.open ? MDW_SENSITIVITY : 1.0f;
}

// a new map / the cgame closing (vid_restart too): the wheel is gone
void CG_MDWheel_Reset(void)
{
	mdWheel.open = qfalse;
	mdWheel.fresh = qfalse;
	mdWheel.blockButtons = qfalse;
	mdWheel.forceLevelsKnown = qfalse;
	mdWheel.forceLevelsAsked = 0;
	mdWheel.panelShader = 0; // registered again (a vid_restart can change the renderer's handles)
}

static void CG_MDWheel_ToggleOnPerson(const int weapon)
{
	// grenades / mines / det packs are never drawn on the body (as the old wheel)
	if (weapon <= WP_NONE || weapon == WP_MELEE || weapon == WP_SABER || weapon >= 32 ||
		weapon == WP_THERMAL || weapon == WP_TRIP_MINE || weapon == WP_DET_PACK)
	{
		return;
	}
	const unsigned int mask = (unsigned int)strtoul(cg_holsterHide.string, NULL, 16) ^ 1u << weapon;
	trap->Cvar_Set("cg_holsterHide", mask ? va("%x", mask) : "");
	trap->Cvar_Update(&cg_holsterHide);
	trap->S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
}

// every frame, before the usercmd values are sent (cg_view.c): the turn moves the pointer, the attack buttons pick /
// toggle On Person (as SP's CG_MDWheel_Frame)
void CG_MDWheel_Frame(void)
{
	usercmd_t cmd;

	if (!mdWheel.open)
	{
		if (mdWheel.blockButtons)
		{
			// the attack press that closed the wheel doesn't fire: the buttons stay the wheel's until let go
			CG_MDWheel_GetCmd(&cmd);
			if (!(cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				mdWheel.blockButtons = qfalse;
			}
		}
		return;
	}
	if (!CG_MDWheel_CanOpen())
	{
		CG_MDWheel_Close(qfalse);
		return;
	}

	CG_MDWheel_GetCmd(&cmd);
	if (mdWheel.fresh)
	{
		mdWheel.fresh = qfalse;
		for (int i = 0; i < 3; i++)
		{
			mdWheel.openAngles[i] = mdWheel.lastAngles[i] = cmd.angles[i];
		}
		mdWheel.lastButtons = cmd.buttons;
	}

	mdWheel.px -= AngleSubtract(SHORT2ANGLE(cmd.angles[YAW]), SHORT2ANGLE(mdWheel.lastAngles[YAW])) * MDW_POINTER_SCALE;
	mdWheel.py += AngleSubtract(SHORT2ANGLE(cmd.angles[PITCH]), SHORT2ANGLE(mdWheel.lastAngles[PITCH])) * MDW_POINTER_SCALE;
	for (int i = 0; i < 3; i++)
	{
		mdWheel.lastAngles[i] = cmd.angles[i];
	}
	const float d = sqrtf(mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py);
	if (d > MDW_POINTER_MAX)
	{
		mdWheel.px *= MDW_POINTER_MAX / d;
		mdWheel.py *= MDW_POINTER_MAX / d;
	}

	CG_MDWheel_BuildItems();
	CG_MDWheel_UpdateHover();

	// the wheel key let go: the pick (the "-" command doesn't come when a menu took the key, the old bind has none)
	if (mdWheel.holdKey > 0 && !trap->Key_IsDown(mdWheel.holdKey))
	{
		CG_MDWheel_Close(qtrue);
		return;
	}

	const int pressed = cmd.buttons & ~mdWheel.lastButtons;
	mdWheel.lastButtons = cmd.buttons;
	if (pressed & BUTTON_ATTACK)
	{
		CG_MDWheel_Close(qtrue);
	}
	else if (pressed & BUTTON_ALT_ATTACK && mdWheel.ring == 0 && mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems
		&& mdWheel.avail[mdWheel.hover])
	{
		CG_MDWheel_ToggleOnPerson(mdWheel.items[mdWheel.hover]);
	}
}

// the weapon's name as SP's wheel shows it: SP's string (sp_ingame.str, loaded in MP too) of SP's item for that weapon.
// MP's own names (MD_MP_GAME) only where SP has none; the new guns' MP item names ("battledroid", "Westar_if") have no
// string at all
static const char* CG_MDWheel_WeaponName(const int weapon)
{
	static const char* spName[WP_NUM_WEAPONS] =
	{
		NULL, "WEAPON_STUN_BATON", "WEAPON_MELEE", "WEAPON_SABER", "WEAPON_BLASTER_PISTOL", "WEAPON_BLASTER",
		"WEAPON_DISRUPTOR", "WEAPON_BOWCASTER", "WEAPON_REPEATER", "WEAPON_DEMP2", "WEAPON_FLECHETTE",
		"WEAPON_ROCKET_LAUNCHER", "WEAPON_THERMAL", "WEAPON_TRIP_MINE", "WEAPON_DET_PACK", "WEAPON_CONCUSSION_RIFLE",
		"WEAPON_BATTLEDROID", "WEAPON_THEFIRSTORDER", "WEAPON_CLONECARBINE", "WEAPON_REBELBLASTER", "WEAPON_CLONERIFLE",
		"WEAPON_CLONECOMMANDO", "WEAPON_Z6ROTARYCANNON", "WEAPON_REBELRIFLE", "WEAPON_REY", "WEAPON_JANGO", "WEAPON_BOBA",
		"WEAPON_CLONEPISTOL", NULL /* droideka */, "WEAPON_NOGHRI_STICK", "WEAPON_TUSKEN_RIFLE", "WEAPON_TUSKEN_STAFF",
		"WEAPON_WRIST",
		NULL /* the SBD's arm */, NULL, NULL, NULL /* AT-ST main */, NULL /* AT-ST side */
	};
	static char text[256];
	char key[256] = { 0 };

	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS || !cg_weapons[weapon].item)
	{
		return "";
	}
	if (spName[weapon] && (trap->SE_GetStringTextString(va("SP_INGAME_%s", spName[weapon]), text, sizeof text)
		|| trap->SE_GetStringTextString(va("MD_MP_GAME_%s", spName[weapon]), text, sizeof text)))
	{
		return text;
	}
	Q_strncpyz(key, cg_weapons[weapon].item->classname, sizeof key);
	if (trap->SE_GetStringTextString(va("MD_MP_GAME_%s", Q_strupr(key)), text, sizeof text))
	{
		return text;
	}
	return cg_weapons[weapon].item->classname;
}
// one name (or none) for every weapon
typedef char mdWheelWeaponNamesComplete[WP_NUM_WEAPONS == 38 ? 1 : -1]; // 38 with SP's AT-ST weapons (2026-12-12) + wrist blaster

static const char* CG_MDWheel_ForceName(const int fp)
{
	static char text[256];

	if (!showPowersName[fp])
	{
		return "";
	}
	if (trap->SE_GetStringTextString(va("MD_MP_GAME_%s", showPowersName[fp]), text, sizeof text)
		|| trap->SE_GetStringTextString(va("SP_INGAME_%s", showPowersName[fp]), text, sizeof text)
		|| trap->SE_GetStringTextString(showPowersName[fp], text, sizeof text)) // DARKSTASIS_NAME
	{
		return text;
	}
	return showPowersName[fp];
}

int MenuFontToHandle(int i_menu_font); // cg_draw.c

static void CG_MDWheel_CenterText(const float y, float scale, vec4_t color, const char* text, const float ax)
{
	if (text && text[0])
	{
		// long names are scaled down to stay inside the inner ring (menu font, as MD8 / SP, 2026-11-05)
		const qhandle_t font = cgs.media.qhFontMenu ? cgs.media.qhFontMenu : MenuFontToHandle(FONT_SMALL);
		const float maxWidth = 190.0f * ax;
		const float originalScale = scale;
		float width = 0;

		if (!cgs.media.qhFontMenu)
		{// no albertus_bold: the small font at about the old size
			scale *= 4.0f;
		}
		width = (float)trap->R_Font_StrLenPixels(text, font, scale);
		if (width > maxWidth)
		{
			scale *= maxWidth / width;
			width = (float)trap->R_Font_StrLenPixels(text, font, scale);
		}
		{
			// Move scaled-down text slightly lower to maintain visual centring.
			const float scaleDifference = cgs.media.qhFontMenu ? originalScale - scale : 0.0f;
			const float adjustedY = y + scaleDifference * 70.0f;

			trap->R_Font_DrawString((int)(320.0f - width * 0.5f), (int)adjustedY, text, color, font, -1,
				scale);
		}
	}
}

// a point of the wheel (x right, y up, virtual 480-high units from the centre) in the slice scene
static void CG_MDWheel_VertXY(polyVert_t* v, const float x, const float y, const vec4_t c)
{
	const float k = MDW_SCENE_DIST / MDW_PANEL;
	v->xyz[0] = MDW_SCENE_DIST;
	v->xyz[1] = -x * k;
	v->xyz[2] = y * k;
	v->st[0] = v->st[1] = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		v->modulate[i] = (byte)(Com_Clamp(0.0f, 1.0f, c[i]) * 255.0f);
	}
}

// radius r at angle a (radians, clockwise from straight up)
static void CG_MDWheel_Vert(polyVert_t* v, const float r, const float a, const vec4_t c)
{
	CG_MDWheel_VertXY(v, sinf(a) * r, cosf(a) * r, c);
}

// a ring sector from angle a0 to a1, radius r0 (colour c0) to r1 (c1): the colours blend across it
static void CG_MDWheel_Sector(const float r0, const float r1, const float a0, const float a1, const vec4_t c0,
	const vec4_t c1)
{
	const float maxStep = 1.0f * (float)M_PI / 180.0f; // 1 degree: smooth arcs
	int steps = (int)ceilf(fabsf(a1 - a0) / maxStep);
	if (steps < 1)
	{
		steps = 1;
	}
	for (int s = 0; s < steps; s++)
	{
		polyVert_t v[4] = { 0 };
		const float s0 = a0 + (a1 - a0) * (float)s / (float)steps;
		const float s1 = a0 + (a1 - a0) * (float)(s + 1) / (float)steps;
		CG_MDWheel_Vert(&v[0], r0, s0, c0);
		CG_MDWheel_Vert(&v[1], r1, s0, c1);
		CG_MDWheel_Vert(&v[2], r1, s1, c1);
		CG_MDWheel_Vert(&v[3], r0, s1, c0);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
	}
}

// a straight line out from the centre at angle a, from r0 to r1, w wide
static void CG_MDWheel_Spoke(const float a, const float r0, const float r1, const float w, const vec4_t c)
{
	polyVert_t v[4] = { 0 };
	const float sx = sinf(a), sy = cosf(a);
	const float tx = sy * w * 0.5f, ty = -sx * w * 0.5f; // across the line
	CG_MDWheel_VertXY(&v[0], sx * r0 - tx, sy * r0 - ty, c);
	CG_MDWheel_VertXY(&v[1], sx * r1 - tx, sy * r1 - ty, c);
	CG_MDWheel_VertXY(&v[2], sx * r1 + tx, sy * r1 + ty, c);
	CG_MDWheel_VertXY(&v[3], sx * r0 + tx, sy * r0 + ty, c);
	trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
}

// the colour c with no alpha
static void CG_MDWheel_Clear(vec4_t out, const vec4_t c)
{
	out[0] = c[0];
	out[1] = c[1];
	out[2] = c[2];
	out[3] = 0.0f;
}

// a line out from the centre with soft sides: a solid core w wide and f either side fading to nothing (no jagged edges)
static void CG_MDWheel_SoftSpoke(const float a, const float r0, const float r1, const float w, const float f,
	const vec4_t c)
{
	const float sx = sinf(a), sy = cosf(a);
	const float nx = sy, ny = -sx; // across the line
	vec4_t clear = { 0 };
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Spoke(a, r0, r1, w, c);
	for (int side = -1; side <= 1; side += 2)
	{
		polyVert_t v[4] = { 0 };
		const float o0 = (float)side * w * 0.5f, o1 = (float)side * (w * 0.5f + f);
		CG_MDWheel_VertXY(&v[0], sx * r0 + nx * o0, sy * r0 + ny * o0, c);
		CG_MDWheel_VertXY(&v[1], sx * r1 + nx * o0, sy * r1 + ny * o0, c);
		CG_MDWheel_VertXY(&v[2], sx * r1 + nx * o1, sy * r1 + ny * o1, clear);
		CG_MDWheel_VertXY(&v[3], sx * r0 + nx * o1, sy * r0 + ny * o1, clear);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
	}
}

// a ring band from r0 to r1 with soft edges: f inside and outside fading to nothing
static void CG_MDWheel_SoftArc(const float r0, const float r1, const float f, const float a0, const float a1,
	const vec4_t c)
{
	vec4_t clear = { 0 };
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Sector(r0, r1, a0, a1, c, c);
	CG_MDWheel_Sector(r0 - f, r0, a0, a1, clear, c);
	CG_MDWheel_Sector(r1, r1 + f, a0, a1, c, clear);
}

// slot n's slice (Outer Worlds style): a soft gradient getting stronger towards the rim, a brighter band along the rim,
// and soft edges
static void CG_MDWheel_Slice(const int n, const vec3_t rgb, const float alphaIn, const float alphaOut,
	const float edgeAlpha)
{
	const float band = 14.0f; // the brighter band inside the rim
	const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
	const float a0 = ((float)n - 0.5f) * step, a1 = ((float)n + 0.5f) * step;
	vec4_t cIn = { 0 }, cOut = { 0 }, cBand = { 0 }, cEdge = { 0 };

	VectorCopy(rgb, cIn);
	VectorCopy(rgb, cOut);
	VectorCopy(rgb, cBand);
	VectorCopy(rgb, cEdge);
	cIn[3] = alphaIn;
	cOut[3] = alphaOut;
	cBand[3] = alphaOut + (edgeAlpha - alphaOut) * 0.4f;
	cEdge[3] = edgeAlpha;
	CG_MDWheel_Sector(MDW_INNER, MDW_RIM - band, a0, a1, cIn, cOut);
	CG_MDWheel_Sector(MDW_RIM - band, MDW_RIM, a0, a1, cOut, cBand);
	if (edgeAlpha > 0.0f)
	{
		CG_MDWheel_SoftArc(MDW_RIM - 2.4f, MDW_RIM, 0.9f, a0, a1, cEdge); // along the rim
		CG_MDWheel_SoftArc(MDW_INNER, MDW_INNER + 1.2f, 0.9f, a0, a1, cEdge); // the inner end
		if (mdWheel.numItems > 1)
		{
			CG_MDWheel_SoftSpoke(a0, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
			CG_MDWheel_SoftSpoke(a1, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
		}
	}
}

// the dividers and the slices, drawn as polygons in a small scene over the panel (square in pixels: round anywhere)
static void CG_MDWheel_DrawSlices(const int current)
{
	// the panel's gold rim, #ab7e2e (MD team 2026-10-29)
	static const vec3_t rim = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f };
	static const vec3_t greyRgb = { 0.62f, 0.62f, 0.62f };
	static const vec4_t divider = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f, 0.5f };
	refdef_t rd = { 0 };

	if (!mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	trap->R_ClearScene();
	if (mdWheel.numItems > 1)
	{
		const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
		for (int n = 0; n < mdWheel.numItems; n++)
		{
			CG_MDWheel_SoftSpoke(((float)n + 0.5f) * step, MDW_INNER, MDW_RIM, 0.7f, 0.8f, divider);
		}
	}
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.items[n] == current && mdWheel.avail[n] && n != mdWheel.hover)
		{
			CG_MDWheel_Slice(n, rim, 0.03f, 0.2f, 0.55f); // the one in hand: a fainter slice
		}
	}
	if (mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems)
	{
		if (mdWheel.avail[mdWheel.hover])
		{
			CG_MDWheel_Slice(mdWheel.hover, rim, 0.08f, 0.55f, 1.0f);
		}
		else
		{
			CG_MDWheel_Slice(mdWheel.hover, greyRgb, 0.03f, 0.2f, 0.45f); // can't be picked
		}
	}

	memset(&rd, 0, sizeof rd);
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = (int)(2.0f * MDW_PANEL * (float)cgs.glconfig.vidHeight / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	trap->R_RenderScene(&rd);
}

// a soft dark disc (radius r, centre x, y in wheel units, y up) over an icon
static void CG_MDWheel_DarkDisc(const float x, const float y, const float r, const float alpha)
{
	const int steps = 32;
	vec4_t dark = { 0.0f, 0.0f, 0.0f, 0.0f };
	vec4_t clear = { 0.0f, 0.0f, 0.0f, 0.0f };
	dark[3] = alpha;
	for (int i = 0; i < steps; i++)
	{
		const float a0 = 2.0f * (float)M_PI * (float)(i) / (float)(steps), a1 = 2.0f * (float)M_PI * (float)(i + 1) / (float)(steps);
		polyVert_t v[4] = { 0 };
		// the solid middle
		CG_MDWheel_VertXY(&v[0], x, y, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
		// the soft edge
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 1.05f, y + cosf(a0) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
	}
}

extern qhandle_t cg_forceIconsOff[NUM_FORCE_POWERS]; // cg_main.c

// a force power not known is drawn with its dimmed copy (gfx/menus/weaponwheel/off/<icon>, shaders/md_wheelicons.shader:
// the same picture, but it takes the draw colour), as SP's wheel. Only when that shader is missing does the dark disc
// below go over it: the disc is round and the icons' corners stuck out of it (white dots, Jace 2026-11-05)
static qboolean CG_MDWheel_OffIcon(const int n)
{
	const int power = mdWheel.ring == 1 && n >= 0 && n < mdWheel.numItems ? mdWheel.items[n] : -1;
	return power >= 0 && power < NUM_FORCE_POWERS && cg_forceIconsOff[power] ? qtrue : qfalse;
}

// the force powers not known, greyed out as the weapons not carried: their icons' shaders ignore the draw colour (they
// stayed bright), so a dark disc goes over each, drawn after the icons (Jace 2026-10-29)
static void CG_MDWheel_GreyUnknownForce(const float iconSize)
{
	int dark = 0;
	if (mdWheel.ring != 1 || !mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	trap->R_ClearScene();
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.avail[n] || CG_MDWheel_OffIcon(n))
		{
			continue;
		}
		const float a = 2.0f * (float)M_PI * (float)(n) / (float)(mdWheel.numItems);
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		CG_MDWheel_DarkDisc(sinf(a) * MDW_RADIUS, cosf(a) * MDW_RADIUS, size * 0.5f, 0.68f);
		dark++;
	}
	if (!dark)
	{
		return;
	}
	refdef_t rd = { 0 };
	memset(&rd, 0, sizeof rd);
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = (int)(2.0f * MDW_PANEL * (float)(cgs.glconfig.vidHeight) / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	trap->R_RenderScene(&rd);
}

void CG_DrawMDWheel(void)
{
	static vec4_t dim = { 0.0f, 0.0f, 0.0f, 0.35f };
	static vec4_t gold = { 0.875f, 0.718f, 0.121f, 1.0f };
	static vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
	static vec4_t grey = { 0.7f, 0.7f, 0.7f, 0.9f };
	static vec4_t greyed = { 0.5f, 0.5f, 0.5f, 0.85f };

	// (CG_MDWheel_Frame closes it when he dies; a menu or the console over it doesn't, as SP)
	if (!mdWheel.open || mdWheel.fresh)
	{
		return;
	}

	CG_MDWheel_BuildItems();
	CG_MDWheel_UpdateHover();

	// the 640x480 screen is stretched to the window: squeeze x to keep the wheel round
	const float ax = cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0
		? (float)cgs.glconfig.vidHeight * 640.0f / ((float)cgs.glconfig.vidWidth * 480.0f) : 1.0f;
	const float mx = 320.0f, my = 240.0f;
	const unsigned int hidden = (unsigned int)strtoul(cg_holsterHide.string, NULL, 16);
	const int current = mdWheel.ring == 0 ? cg.weaponSelect : cg.forceSelect;
	// the icons get smaller when many share the ring
	const float slotArc = mdWheel.numItems > 0 ? 2.0f * (float)M_PI * MDW_RADIUS / (float)mdWheel.numItems : MDW_ICON;
	const float iconSize = slotArc * 0.82f < MDW_ICON ? slotArc * 0.82f : MDW_ICON;

	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dim);
	trap->R_SetColor(NULL);
	CG_DrawPic(mx - MDW_ART_HALF * ax, my - MDW_ART_HALF, 2.0f * MDW_ART_HALF * ax, 2.0f * MDW_ART_HALF, mdWheel.panelShader);
	CG_MDWheel_DrawSlices(current);

	for (int n = 0; n < mdWheel.numItems; n++)
	{
		const int item = mdWheel.items[n];
		const float a = 2.0f * (float)M_PI * (float)n / (float)mdWheel.numItems;
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		const float x = mx + sinf(a) * MDW_RADIUS * ax, y = my - cosf(a) * MDW_RADIUS;
		qhandle_t icon = 0;
		vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

		if (mdWheel.ring == 0)
		{
			CG_RegisterWeapon(item);
			const qboolean usable = mdWheel.avail[n] && CG_WeaponSelectable(item) && CG_WeaponCheck(item);
			icon = usable || !mdWheel.avail[n] ? cgs.media.weaponIcons[item] : cgs.media.weaponIcons_NA[item];
			if (!mdWheel.avail[n])
			{
				color[3] = 0.25f; // not carried
			}
			else if (!usable)
			{
				color[3] = 0.5f;
			}
			// MD 2026-11-06: no red tint on a weapon whose holster is off (the Holster text says it)
		}
		else
		{
			icon = cgs.media.forcePowerIcons[item];
			if (!mdWheel.avail[n])
			{
				// not known: faded as a weapon not carried, with the icon's dimmed copy (it takes the colour; the
				// normal icon's shader ignores it), as SP
				if (CG_MDWheel_OffIcon(n))
				{
					icon = cg_forceIconsOff[item];
					color[0] = color[1] = color[2] = 0.6f;
					color[3] = 0.45f;
				}
				else
				{
					color[0] = color[1] = color[2] = 0.45f;
					color[3] = 0.4f;
				}
			}
		}

		if (icon)
		{
			trap->R_SetColor(color);
			CG_DrawPic(x - size * 0.5f * ax, y - size * 0.5f, size * ax, size, icon);
		}
	}
	trap->R_SetColor(NULL);
	CG_MDWheel_GreyUnknownForce(iconSize);

	// the centre: ring name, the pointed item, its ammo / On Person (or why it can't be picked), the controls
	CG_MDWheel_CenterText(my - 86.0f, 0.15f, gold, mdWheel.ring == 0 ? "WEAPONS" : "FORCE POWERS", ax);
	if (mdWheel.numItems == 0)
	{
		CG_MDWheel_CenterText(my - 26.0f, 0.15f, grey, mdWheel.ring == 0 ? "No Weapons" : "No Force Powers", ax);
	}
	else if (mdWheel.hover >= 0)
	{
		const int item = mdWheel.items[mdWheel.hover];
		const qboolean avail = mdWheel.avail[mdWheel.hover];
		if (mdWheel.ring == 0)
		{
			CG_MDWheel_CenterText(my - 26.0f, 0.15f, avail ? white : greyed, CG_MDWheel_WeaponName(item), ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, greyed, "Not Carried", ax);
			}
			else
			{
				if (weaponData[item].ammoIndex != AMMO_NONE)
				{
					CG_MDWheel_CenterText(my - 2.0f, 0.13f, grey,
						va("Ammo: %d", cg.predictedPlayerState.ammo[weaponData[item].ammoIndex]), ax);
				}
				// (the holster mask has 32 bits: the SBD's arm, weapon 32, has no On Person - CG_MDWheel_ToggleOnPerson)
				if (item != WP_MELEE && item != WP_SABER && item != WP_THERMAL && item != WP_TRIP_MINE && item != WP_DET_PACK
					&& item < 32)
				{
					CG_MDWheel_CenterText(my + 20.0f, 0.13f, grey,
						hidden & 1u << item ? "Holster: Disabled" : "Holster: Enabled", ax);
				}
			}
		}
		else
		{
			CG_MDWheel_CenterText(my - 26.0f, 0.15f, avail ? white : greyed, CG_MDWheel_ForceName(item), ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, greyed, "Not Known", ax);
			}
			else
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, grey, va("Level: %d", CG_MDWheel_ForceLevel(item)), ax);
			}
		}
	}
	CG_MDWheel_CenterText(my + 56.0f, 0.11f, grey, mdWheel.ring == 0 ? "Mouse Wheel: Force Powers" : "Mouse Wheel: Weapons", ax);
	if (mdWheel.ring == 0)
	{
		CG_MDWheel_CenterText(my + 70.0f, 0.11f, grey, "Alt Attack: Holster", ax);
	}

	// the pointer
	CG_FillRect(mx + mdWheel.px * ax - 2.0f * ax, my + mdWheel.py - 2.0f, 4.0f * ax, 4.0f, white);
}