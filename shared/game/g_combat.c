#include "game/shr_names.h"

#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

// g_combat.c

#include "game/g_local.h"
#include "game/b_local.h"
#include "game/g_functions.h"
#include "game/anims.h"
#include "game/objectives.h"
#include "cgame/cg_local.h"
#include "game/g_grievous.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "game/Q3_Interface.h"
#include "game/g_navigator.h"
#include <string.h>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cgame/cg_camera.h>
#include "game/bg_public.h"
#include "game/b_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_items.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/hitlocs.h"
#include "game/statindex.h"
#include "game/surfaceflags.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <qcommon/q_shared.h>
#include <rd-common/mdx_format.h>
#include <qcommon/q_color.h>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>

constexpr auto TURN_OFF = 0x00000100;

extern qboolean rosh_twin_present();
extern qboolean Wampa_CheckDropVictim(gentity_t* self, qboolean exclude_me);
#else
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

// g_combat.c

#include "game/b_local.h"
#include "game/bg_saga.h"
#include "game/g_dynmusic.h"
#include "game/bg_public.h"
#include "rd-common/tr_types.h" // saber slice helpers (SaberSlice_*)
#include "game/bg_sliceowned.h" // a saber cut's owners (BG_SliceOwnersDecide)
#include "game/g_public.h"
#include "game/g_things.h"
#include "game/g_grievous.h"
#include "qcommon/md_animstyle_sets.h" // MD_RearLimb
#include "ghoul2/G2.h" // BONE_ANIM_OVERRIDE_FREEZE (a jolt rag's getup pose)
#include "game/bg_weapons.h"
#include "game/teams.h"
#include <stdlib.h>

extern void G_RagFallGetUp(gentity_t* ent);
extern void G_RagFallKnocked(gentity_t* ent, const int anim_was);
#endif
extern int G_ShipSurfaceForSurfName(const char* surfaceName);
extern qboolean G_FlyVehicleDestroySurface(gentity_t* veh, int surface);
extern void G_VehicleSetDamageLocFlags(gentity_t* veh, int impactDir, int deathPoint);
#ifdef SP_GAME
extern void WP_DeactivateSaber(const gentity_t* self, qboolean clear_length = qfalse);

extern cvar_t* g_debugDamage;
extern cvar_t* g_awardStreaks;
extern cvar_t* g_gundismemberment;
extern cvar_t* g_dismemberProbabilities;
extern cvar_t* g_broadsword;
gentity_t* g_lastClientDamaged;
extern void G_StartRoll(gentity_t* ent, int anim);
qboolean NPC_IsNotDismemberable(const gentity_t* self);
extern void G_ATSTCheckPain(gentity_t* self, gentity_t* other, const vec3_t point, int damage, int mod, int hit_loc);
extern int PM_AnimLength(const int index, const animNumber_t anim);
void AddFatigueKillBonus(const gentity_t* attacker, const gentity_t* victim, const int mod);
#else
void bot_damage_notification(const gclient_t* bot, gentity_t* attacker);
#endif
void AddFatigueHurtBonus(const gentity_t* attacker, const gentity_t* victim, const int mod);
void AddFatigueHurtBonusMax(const gentity_t* attacker, const gentity_t* victim, const int mod);

#ifdef SP_GAME
static int G_CheckForLedge(const gentity_t* self, vec3_t fall_check_dir, float check_dist);
static void G_TrackWeaponUsage(const gentity_t* self, const gentity_t* inflictor, int add, int mod);
static qboolean G_Dismemberable(const gentity_t* self, int hit_loc);
#else
extern void G_ATSTCheckPain(gentity_t* self, gentity_t* other, int damage);
void ThrowSaberToAttacker(gentity_t* self, const gentity_t* attacker);
extern void ScalePlayer(gentity_t* self, int scale);

// A key carrier's key as a thing to pick up, lying where he was (Missions). SP drops it when he is killed with the
// sniper shot (player_die): his body may be gone then, and the key would go with it. Here it is also what is left
// when a dead carrier's body goes any other way before a player has taken the key from it (G_FreeEntity). (This
// stood here unused, and made the dead man himself into the key instead of the new entity.)
void G_DropKey(gentity_t* self)
{
	trace_t tr;
	vec3_t org, down;

	if (!self->message || !self->message[0])
	{
		return;
	}

	VectorCopy(self->client ? self->client->ps.origin : self->r.currentOrigin, org);
	VectorCopy(org, down);
	down[2] -= 4096.0f;
	trap->Trace(&tr, org, NULL, NULL, down, self->s.number, MASK_SOLID, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, org);
		org[2] += 16.0f;
	}

	//drop whatever security key I was holding ("goodie" = a supply key, key_touch)
	gentity_t* dropped = G_Spawn();

	dropped->classname = "item_security_key";
	dropped->message = self->message;
	self->message = NULL;
	VectorCopy(org, dropped->s.origin);

	//set up the ent
	SP_item_security_key(dropped);
	G_SetOrigin(dropped, org);
	trap->LinkEntity((sharedEntity_t*)dropped);
}

qboolean G_HeavyMelee(const gentity_t* attacker)
{
	if (level.gametype == GT_SIEGE
		&& attacker
		&& attacker->client
		&& attacker->client->siegeClass != -1
		&& bgSiegeClasses[attacker->client->siegeClass].classflags & 1 << CFL_HEAVYMELEE)
	{
		return qtrue;
	}
	return qfalse;
}

/*
============
AddScore

Adds score to both the client and his team.
Prevents score from dropping below 0.
============
*/
extern qboolean g_dontPenalizeTeam; // g_cmds.c

extern qboolean G_IsAmbientNPC(const gentity_t* ent); // NPC_spawn.c
#endif
/*
============
AddScore

Adds score to both the client and his team
============
*/
void AddScore(const gentity_t* ent, const int score)
{
#ifdef SP_GAME
	if (!ent->client)
	{
		return;
	}
	// no scoring during pre-match warmup
	ent->client->ps.persistant[PERS_SCORE] += score;
#else
	// ----------------------------------------------------------------------
	// Safety: validate entity and client
	// ----------------------------------------------------------------------
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf("AddScore ERROR: ent or ent->client is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// No scoring during warmup
	// ----------------------------------------------------------------------
	if (level.warmupTime)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Apply score change, but clamp to minimum 0
	// ----------------------------------------------------------------------
	const int newScore = ent->client->ps.persistant[PERS_SCORE] + score;

	if (newScore < 0)
	{
		// Prevent negative score
		ent->client->ps.persistant[PERS_SCORE] = 0;
	}
	else
	{
		ent->client->ps.persistant[PERS_SCORE] = newScore;
	}

	// ----------------------------------------------------------------------
	// Team score update (only in team games)
	// ----------------------------------------------------------------------
	if (level.gametype == GT_TEAM && g_dontPenalizeTeam == qfalse)
	{
		const int team = ent->client->ps.persistant[PERS_TEAM];
		level.teamScores[team] += score;

		// Optional: clamp team score too (if desired)
		if (level.teamScores[team] < 0)
		{
			level.teamScores[team] = 0;
		}
	}

	// ----------------------------------------------------------------------
	// Recalculate ranks
	// ----------------------------------------------------------------------
	CalculateRanks();
#endif
}

#ifdef SP_GAME
/*
=================
TossClientItems

Toss the weapon and powerups for the killed player
=================
*/
extern cvar_t* g_WeaponRemovalTime;
#else
/*
=================
TossClientItems

rww - Toss the weapon away from the player in the specified direction
=================
*/
void TossClientWeapon(gentity_t* self, vec3_t direction, const float speed)
{
	vec3_t vel = { 0 };
	const int weapon = self->s.weapon;

	if (level.gametype == GT_SIEGE)
	{
		//no dropping weaps
		return;
	}

	if (weapon <= WP_BRYAR_PISTOL)
	{
		//can't have this
		return;
	}

	if (weapon == WP_EMPLACED_GUN ||
		weapon == WP_TURRET)
	{
		return;
	}

	// find the item type for this weapon
	gitem_t* item = BG_FindItemForWeapon(weapon);

	const int ammo_sub = self->client->ps.ammo[weaponData[weapon].ammoIndex] - bg_itemlist[
		BG_GetItemIndexByTag(weapon, IT_WEAPON)].quantity;

	if (ammo_sub < 0)
	{
		int ammo_quan = item->quantity;
		ammo_quan -= -ammo_sub;

		if (ammo_quan <= 0)
		{
			//no ammo
			return;
		}
	}

	vel[0] = direction[0] * speed;
	vel[1] = direction[1] * speed;
	vel[2] = direction[2] * speed;

	gentity_t* launched = LaunchItem(item, self->client->ps.origin, vel);

	launched->s.generic1 = self->s.number;
	launched->s.powerups = level.time + 1500;

	launched->count = bg_itemlist[BG_GetItemIndexByTag(weapon, IT_WEAPON)].quantity;

	self->client->ps.ammo[weaponData[weapon].ammoIndex] -= bg_itemlist[BG_GetItemIndexByTag(weapon, IT_WEAPON)].
		quantity;

	if (self->client->ps.ammo[weaponData[weapon].ammoIndex] < 0)
	{
		launched->count -= -self->client->ps.ammo[weaponData[weapon].ammoIndex];
		self->client->ps.ammo[weaponData[weapon].ammoIndex] = 0;
	}

	if (self->client->ps.ammo[weaponData[weapon].ammoIndex] < 1 && weapon != WP_DET_PACK ||
		weapon != WP_THERMAL && weapon != WP_DET_PACK && weapon != WP_TRIP_MINE)
	{
		int i = 0;
		int weap = -1;

		BG_TakeWeapon(self->client->ps.stats, weapon);

		while (i < WP_NUM_OWNABLE_WEAPONS)
		{
			if (BG_HasWeapon(self->client->ps.stats, i) && i != WP_NONE)
			{
				//this one's good
				weap = i;
				break;
			}
			i++;
		}

		if (weap != -1)
		{
			self->s.weapon = weap;
			self->client->ps.weapon = weap;
		}
		else
		{
			self->s.weapon = 0;
			self->client->ps.weapon = 0;
		}

		G_AddEvent(self, EV_NOAMMO, weapon);
	}
}
#endif

/*
=================
TossClientItems

Toss the weapon and powerups for the killed player
=================
*/

static int WeaponRemovalTime(void)
{
	int time = 0;

	if (SHR_CVAR(g_WeaponRemovalTime).integer <= 0)
	{
		time = Q3_INFINITE;
	}
	else
	{
		time = SHR_CVAR(g_WeaponRemovalTime).integer * 1000;
	}

	return time;
}

#ifdef SP_GAME
extern cvar_t* g_AllowWeaponDropping;
#endif
extern gentity_t* WP_DropThermal(gentity_t* ent);

#ifdef SP_GAME
gentity_t* TossClientItems(gentity_t* self)
{
	gentity_t* dropped = nullptr;
	gitem_t* item = nullptr;
	gclient_t* client = self->client;
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	if (!SHR_CVAR(g_AllowWeaponDropping).integer)
	{
		return nullptr; // reduce memory use to increase fps
	}

	if (com_kotor->integer == 1)//playing kotor
	{
		return nullptr; // reduce memory use to increase fps
	}

	if (strcmp(s, "md_ga_jedi") == 0
		|| strcmp(s, "md_ga_sith") == 0
		|| strcmp(s, "md_gb_sith") == 0
		|| strcmp(s, "md_gb_jedi") == 0
		|| strcmp(s, "md_arena1") == 0
		|| strcmp(s, "md_arena2") == 0
		|| strcmp(s, "md_arena3") == 0)
	{
		return nullptr; // reduce memory use to increase fps
	}

	if (self->client->charKOTORWeapons == 1)//playing kotor
	{
		return nullptr; // reduce memory use to increase fps
	}

	if (client &&
		(client->NPC_class == CLASS_SEEKER
			|| client->NPC_class == CLASS_REMOTE
			|| client->NPC_class == CLASS_SABER_DROID
			|| client->NPC_class == CLASS_VEHICLE
			|| client->NPC_class == CLASS_SBD
			|| client->NPC_class == CLASS_DROIDEKA
			|| client->NPC_class == CLASS_OBJECT
			|| client->NPC_class == CLASS_ATST))
	{
		// these things are so small that they shouldn't bother throwing anything
		return nullptr;
	}

	// drop the weapon if not a saber or enemy-only weapon
	int weapon = self->s.weapon;

	if (weapon == WP_SABER)
	{
		if (self->weaponModel[0] < 0)
		{
			//don't have one in right hand
			self->s.weapon = WP_NONE;
		}
		else if (g_saberPickuppableDroppedSabers->integer || (client && !(client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE)))
		{
			//okay to drop it
			if (WP_SaberLose(self, nullptr))
			{
				self->s.weapon = WP_NONE;
			}
		}
		if (g_saberPickuppableDroppedSabers->integer)
		{
			//drop your left one, too
			if (self->weaponModel[1] >= 0)
			{
				//have one in left
				if (client && (!(client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE) || g_saberPickuppableDroppedSabers->integer))
				{
					//okay to drop it
					//just drop an item
					if (client->ps.saber[1].name
						&& client->ps.saber[1].name[0])
					{
						//have a valid string to use for saberType
						//turn it into a pick-uppable item!
						if (G_DropSaberItem(client->ps.saber[1].name, client->ps.saber[1].blade[0].color,
							client->renderInfo.handLPoint, client->ps.velocity,
							self->currentAngles) != nullptr)
						{
							//dropped it
							WP_RemoveSaber(self, 1);
						}
					}
				}
			}
		}
	}
	else if (weapon == WP_BLASTER_PISTOL)
	{
		//FIXME: either drop the pistol and make the pickup only give ammo or drop ammo
	}
	else if (weapon == WP_STUN_BATON || weapon == WP_MELEE || weapon == WP_DUAL_PISTOL || weapon == WP_DUAL_CLONEPISTOL || weapon == WP_DROIDEKA)
	{
		//never drop these
	}
	else if (weapon > WP_SABER && weapon < WP_NUM_WEAPONS && playerUsableWeapons[weapon])
	{
		self->s.weapon = WP_NONE;

		if (weapon == WP_THERMAL && client && client->ps.torsoAnim == BOTH_ATTACK10)
		{
#else
// (2026-12-22, as SP player_die) a shadowtrooper - an NPC, or a bot of that class - drops a force crystal: the one who
// touches it has his Force full again (g_items.c Pickup_Ammo)
static void G_DropForceCrystal(gentity_t * self)
{
	qboolean shadow = qfalse;
	if (self->s.eType == ET_NPC)
	{
		shadow = self->client->NPC_class == CLASS_SHADOWTROOPER && self->NPC_type
			&& !Q_stricmpn("shadowtrooper", self->NPC_type, 13) ? qtrue : qfalse;
	}
	else if (self->r.svFlags & SVF_BOT)
	{
		shadow = self->client->pers.botclass == BCLASS_SHADOWTROOPER ? qtrue : qfalse;
	}
	gitem_t* item = shadow ? BG_FindItemForAmmo(AMMO_FORCE) : NULL;
	if (!item)
	{
		return;
	}
	gentity_t* crystal = Drop_Item(self, item, 0);
	if (crystal)
	{
		crystal->s.angles[PITCH] = crystal->s.angles[ROLL] = 0.0f; // (it stands: LaunchItem lays a gun on its side)
	}
}

void TossClientItems(gentity_t * self)
{
	gitem_t* item = NULL;
	gentity_t* dropped = NULL;
	gclient_t* client = self->client;

	if (level.gametype == GT_SIEGE)
	{
		//just don't drop anything then
		return;
	}

	if (!SHR_CVAR(g_AllowWeaponDropping).integer)
	{
		// (2026-12-15) SP's switch: nothing is dropped
		return;
	}

	if (client->NPC_class == CLASS_SEEKER
		|| client->NPC_class == CLASS_REMOTE
		|| client->NPC_class == CLASS_SABER_DROID
		|| client->NPC_class == CLASS_VEHICLE
		|| client->NPC_class == CLASS_ATST
		|| client->NPC_class == CLASS_SBD)
	{
		// these things are so small that they shouldn't bother throwing anything
		return;
	}
	G_DropForceCrystal(self);

	// drop the weapon if not a saber or enemy-only weapon
	int weapon = self->s.weapon;

	// make a special check to see if they are changing to a new
	// weapon that isn't the mg or gauntlet.  Without this, a client
	// can pick up a weapon, be killed, and not drop the weapon because
	// their weapon change hasn't completed yet and they are still holding the MG.
	if (weapon == WP_BRYAR_PISTOL)
	{
		if (client->ps.weaponstate == WEAPON_DROPPING)
		{
			weapon = client->pers.cmd.weapon;
		}
		if (!(BG_HasWeapon(client->ps.stats, weapon)))
		{
			weapon = WP_NONE;
		}
	}

	// For the body a respawning player leaves behind (CopyToBodyQue). Not on an NPC: his bolt2 is the model a script put in his
	// hand (Q3_SetHandModel), and until he counts as dead the clients took his weapon's number for a model's and hung whatever
	// model had that number in his hand. (2026-12-23)
	if (self->s.eType != ET_NPC)
	{
		self->s.bolt2 = weapon;
	}

	if (weapon == WP_SABER || weapon == WP_STUN_BATON || weapon == WP_MELEE || weapon == WP_BRYAR_PISTOL)
	{
		//never drop these
	}
	else if (weapon > WP_SABER && weapon <= LAST_SELECTABLE_WEAPON)
	{
		self->s.weapon = WP_NONE;

		if (weapon == WP_THERMAL && client->ps.torsoAnim == BOTH_ATTACK10)
		{
#endif
			//we were getting ready to throw the thermal, drop it!
			client->ps.weaponChargeTime = level.time - FRAMETIME; //so it just kind of drops it
			dropped = WP_DropThermal(self);
#ifdef SP_GAME
		}
		else
		{
			// find the item type for this weapon
			item = FindItemForWeapon(static_cast<weapon_t>(weapon));
		}

		if (item && !dropped)
		{
			dropped = Drop_Item(self, item, 0, qtrue);
			// spawn the item
			dropped->e_ThinkFunc = thinkF_NULL;
			dropped->nextthink = -1;

			if (!self->s.number)
			{
				//player's dropped items never go away
				dropped->count = 0; //no ammo
			}
			else
			{
				//FIXME: base this on the NPC's actual amount of ammo he's used up...
				switch (weapon)
				{
				case WP_BRYAR_PISTOL:
				case WP_BLASTER_PISTOL:
				case WP_SBD_BLASTER:
				case WP_JAWA:
					dropped->count = 20;
					break;
				case WP_BLASTER:
					dropped->count = 15;
					break;
				case WP_DISRUPTOR:
					dropped->count = 20;
					break;
				case WP_BOWCASTER:
					dropped->count = 5;
					break;
				case WP_REPEATER:
					dropped->count = 20;
					break;
				case WP_DEMP2:
					dropped->count = 10;
					break;
				case WP_FLECHETTE:
					dropped->count = 30;
					break;
				case WP_ROCKET_LAUNCHER:
					dropped->count = 3;
					break;
				case WP_CONCUSSION:
					dropped->count = 200;
					break;
				case WP_THERMAL:
					dropped->count = 4;
					break;
				case WP_TRIP_MINE:
					dropped->count = 3;
					break;
				case WP_DET_PACK:
					dropped->count = 1;
					break;
				case WP_STUN_BATON:
					dropped->count = 20;
					break;
				case WP_TUSKEN_RIFLE:
					dropped->count = 20;
					break;
				case WP_NOGHRI_STICK:
					dropped->count = 15;
					break;
				case WP_BATTLEDROID:
					dropped->count = 15;
					break;
				case WP_THEFIRSTORDER:
					dropped->count = 15;
					break;
				case WP_CLONECARBINE:
					dropped->count = 15;
					break;
				case WP_REBELBLASTER:
					dropped->count = 15;
					break;
				case WP_CLONERIFLE:
					dropped->count = 15;
					break;
				case WP_CLONECOMMANDO:
				case WP_WRIST_BLASTER:
					dropped->count = 15;
					break;
				case WP_Z6_ROTARY_CANNON:
					dropped->count = 100;
					break;
				case WP_REBELRIFLE:
					dropped->count = 15;
					break;
				case WP_REY:
					dropped->count = 15;
					break;
				case WP_JANGO:
					dropped->count = 15;
					break;
				case WP_BOBA:
					dropped->count = 15;
					break;
				case WP_CLONEPISTOL:
					dropped->count = 15;
					break;
				default:
					dropped->count = 0;
					break;
				}
			}
			// well, dropped weapons are G2 models, so they have to be initialised if they want to draw..give us a radius so we don't get prematurely culled
			if (weapon != WP_THERMAL
				&& weapon != WP_TRIP_MINE
				&& weapon != WP_DET_PACK)
			{
				gi.G2API_InitGhoul2Model(dropped->ghoul2, item->world_model, G_ModelIndex(item->world_model),
					NULL_HANDLE, NULL_HANDLE, 0, 0);
				dropped->s.radius = 10;
			}
		}
	}
	else if (client && client->NPC_class == CLASS_MARK1)
	{
#else
			item = NULL;
	}
		else
		{
			// find the item type for this weapon
			item = BG_FindItemForWeapon(weapon);
		}
		if (item && !dropped)
		{
			//we have a weapon and we haven't already dropped it.
			//gentity_t* te; //temp entity used to tell the clients to remove the body's
			// spawn the item
			dropped = Drop_Item(self, item, 0);
			//TEST: dropped items never go away
			dropped->think = NULL;
			dropped->nextthink = -1;
			//give it ammo based on how much ammo the entity had
			dropped->count = client->ps.ammo[weaponData[item->giTag].ammoIndex];
			dropped->TimeOfWeaponDrop = level.time + WeaponRemovalTime();

			client->ps.ammo[weaponData[item->giTag].ammoIndex] = 0;
			// tell all clients to remove the weapon model on this guy until he respawns
		}
}
	else if (client->NPC_class == CLASS_MARK1)
	{
#endif
		if (Q_irand(1, 2) > 1)
		{
			item = SHR_FindItemForAmmo(AMMO_METAL_BOLTS);
		}
		else
		{
			item = SHR_FindItemForAmmo(AMMO_BLASTER);
		}
#ifdef SP_GAME
		Drop_Item(self, item, 0, qtrue);
	}
	else if (client && client->NPC_class == CLASS_MARK2)
	{
#else
		Drop_Item(self, item, 0);
	}
	else if (client->NPC_class == CLASS_MARK2)
	{
#endif
		if (Q_irand(1, 2) > 1)
		{
			item = SHR_FindItemForAmmo(AMMO_METAL_BOLTS);
		}
		else
		{
			item = SHR_FindItemForAmmo(AMMO_POWERCELL);
		}
#ifdef SP_GAME
		Drop_Item(self, item, 0, qtrue);
	}

	return dropped; //NOTE: presumes only drop one thing
		}

static void G_DropKey(gentity_t * self)
{
	//drop whatever security key I was holding
	gitem_t* item = nullptr;
	if (!Q_stricmp("goodie", self->message))
	{
		item = FindItemForInventory(INV_GOODIE_KEY);
	}
	else
	{
		item = FindItemForInventory(INV_SECURITY_KEY);
	}
	gentity_t* dropped = Drop_Item(self, item, 0, qtrue);
	//Don't throw the key
	VectorClear(dropped->s.pos.trDelta);
	dropped->message = self->message;
	self->message = nullptr;
}

void ObjectDie(gentity_t * self, gentity_t * attacker)
{
	if (self->target)
		G_UseTargets(self, attacker);
#else
		Drop_Item(self, item, 0);
}

	// drop all the powerups if not in teamplay
	if (level.gametype != GT_TEAM && level.gametype != GT_SIEGE)
	{
		float angle = 45;
		for (int i = 1; i < PW_NUM_POWERUPS; i++)
		{
			if (client->ps.powerups[i] > level.time)
			{
				item = BG_FindItemForPowerup(i);
				if (!item)
				{
					continue;
				}
				gentity_t* drop = Drop_Item(self, item, angle);
				// decide how many seconds it has left
				drop->count = (client->ps.powerups[i] - level.time) / 1000;
				if (drop->count < 1)
				{
					drop->count = 1;
				}
				angle += 45;
			}
		}
	}
	}

void ObjectDie(gentity_t * self, gentity_t * attacker)
{
	if (self->target)
	{
		G_UseTargets(self, attacker);
	}
#endif

	//remove my script_targetname
	G_FreeEntity(self);
}

/*
==================
ExplodeDeath
==================
*/

//FIXME: all hacked up...

void ExplodeDeath(gentity_t * self)
{
	vec3_t forward = { 0 };

	self->takedamage = qfalse; //stop chain reaction runaway loops

	self->s.loopSound = 0;
#ifndef SP_GAME
	self->s.loopIsSoundset = qfalse;
#endif

	VectorCopy(self->SHR_currentOrigin, self->s.pos.trBase);

	AngleVectors(self->s.angles, forward, NULL, NULL); // FIXME: letting effect always shoot up?  Might be ok.

#ifdef SP_GAME
	if (self->fxID > 0)
	{
		G_PlayEffect(self->fxID, self->currentOrigin, forward);
	}
#endif

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		gentity_t* attacker = self;
#ifdef SP_GAME
		if (self->owner)
		{
			attacker = self->owner;
		}
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius,
			attacker, MOD_UNKNOWN);
#else
		if (self->parent)
		{
			attacker = self->parent;
		}
		G_RadiusDamage(self->r.currentOrigin, attacker, self->splashDamage, self->splashRadius, attacker, NULL,
			MOD_UNKNOWN);
#endif
	}

	ObjectDie(self, self);
}

void ExplodeDeath_Wait(SHR_DIE_PARAMS)
{
	SHR_SET_DIE(self, NULL);
#ifndef SP_GAME
	self->takedamage = qfalse;
#endif
	self->nextthink = level.time + Q_irand(100, 500);
	SHR_SET_THINK(self, ExplodeDeath);
}

#ifdef SP_GAME
void ExplodeDeath(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, int damage, int meansOfDeath, int dflags,
	int hit_loc)
{
	self->currentOrigin[2] += 16;
	// me bad for hacking this.  should either do it in the effect file or make a custom explode death??
	ExplodeDeath(self);
}
#endif

void GoExplodeDeath(gentity_t * self, gentity_t * other, gentity_t * activator)
{
	G_ActivateBehavior(self, BSET_USE);

	self->targetname = NULL; //Make sure this entity cannot be told to explode again (recursive death fix)

	ExplodeDeath(self);
}

static void G_CheckVictoryScript(gentity_t * self)
{
#ifndef SP_GAME
	if (self == NULL)
	{
		return;
	}

	// Analyzer-safe pointer
	gNPC_t* npc = self->NPC;
#endif
	if (!G_ActivateBehavior(self, BSET_VICTORY))
	{
#ifdef SP_GAME
		if (self->NPC && self->s.weapon == WP_SABER)
		{
			// Jedi taunt from within their AI
			self->NPC->blockedSpeechDebounceTime = 0;
#else
		// Jedi taunt
		if (npc != NULL && self->s.weapon == WP_SABER)
		{
			npc->blockedSpeechDebounceTime = 0;
#endif
			return;
		}

		// Galak Mech special case
		if (self->client && self->client->NPC_class == CLASS_GALAKMECH)
		{
			self->wait = 1;
			TIMER_Set(self, "gloatTime", Q_irand(5000, 8000));

#ifdef SP_GAME
			// FIX: ensure NPC exists before dereferencing
			if (self->NPC)
			{
				self->NPC->blockedSpeechDebounceTime = 0;
			}

			return;
		}

		// Commander taunts
		if (self->NPC &&
			self->NPC->group &&
			self->NPC->group->commander &&
			self->NPC->group->commander->NPC &&
			self->NPC->group->commander->NPC->rank > self->NPC->rank &&
			!Q_irand(0, 2))
		{
			self->NPC->group->commander->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
		}
		else if (self->NPC)
		{
			self->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
#else
			if (npc != NULL)
			{
				npc->blockedSpeechDebounceTime = 0;
			}
			return;
		}

		// Group commander taunt
		if (npc != NULL &&
			npc->group != NULL &&
			npc->group->commander != NULL &&
			npc->group->commander->NPC != NULL &&
			npc->group->commander->NPC->rank > npc->rank &&
			!Q_irand(0, 2))
		{
			npc->group->commander->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);

			G_AddVoiceEvent(
				npc->group->commander,
				Q_irand(EV_VICTORY1, EV_VICTORY3),
				2000
			);
		}
		else if (npc != NULL)
		{
			npc->greetingDebounceTime = level.time + Q_irand(2000, 5000);
			G_AddVoiceEvent(self, Q_irand(EV_VICTORY1, EV_VICTORY3), 2000);
#endif
		}
		}
	}

#ifdef SP_GAME
static void G_CheckAlmostVictoryScript(gentity_t * self)
{
	if (!G_ActivateBehavior(self, UNDYINGPLAYERVICTORY))
	{
		if (self->NPC && self->s.weapon == WP_SABER)
		{
			// Jedi taunt from within their AI
			self->NPC->blockedSpeechDebounceTime = 0;
			return;
		}

		if (self->client && self->client->NPC_class == CLASS_GALAKMECH)
		{
			self->wait = 1;
			TIMER_Set(self, "gloatTime", Q_irand(5000, 8000));

			// FIX: ensure NPC exists before dereferencing
			if (self->NPC)
			{
				self->NPC->blockedSpeechDebounceTime = 0;
			}

			return;
		}

		// Commander taunts
		if (self->NPC &&
			self->NPC->group &&
			self->NPC->group->commander &&
			self->NPC->group->commander->NPC &&
			self->NPC->group->commander->NPC->rank > self->NPC->rank &&
			!Q_irand(0, 2))
		{
			self->NPC->group->commander->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
		}
		else if (self->NPC)
		{
			self->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
		}
	}
}

//ME             //ENEMY
qboolean OnSameTeam(const gentity_t * ent1, const gentity_t * ent2)
{
	if (ent1->s.number < MAX_CLIENTS
		&& ent1->client
		&& ent1->client->playerTeam == TEAM_FREE)
	{
		//evil player *has* no allies
		return qfalse;
	}
	if (ent2->s.number < MAX_CLIENTS
		&& ent2->client
		&& ent2->client->playerTeam == TEAM_FREE)
	{
		//evil player *has* no allies
		return qfalse;
	}

	if (!ent1->client || !ent2->client)
	{
		if (ent1->noDamageTeam)
		{
			if (ent2->client && ent2->client->playerTeam == ent1->noDamageTeam)
			{
				return qtrue;
			}
			if (ent2->noDamageTeam == ent1->noDamageTeam)
			{
				if (ent1->splashDamage && ent2->splashDamage && Q_stricmp("ambient_etherian_fliers", ent1->classname) !=
					0)
				{
					//Barrels, exploding breakables and mines will blow each other up
					return qfalse;
				}
				return qtrue;
			}
		}
		return qfalse;
	}

	return static_cast<qboolean>(ent1->client->playerTeam == ent2->client->playerTeam);
}
#else
// A gun head or body shot, set by G_Damage for player_die. The MOD stays the real weapon.
enum
{
	GUN_SHOT_NONE,
	GUN_SHOT_BODY,
	GUN_SHOT_HEAD,
	GUN_SHOT_ARMS // a pistol: an arm or a hand at the most, no head or body gibs (DH 2026-10-31)
};
static int s_die_gun_shot = GUN_SHOT_NONE;
static qboolean s_gun_dismember = qfalse; // G_CheckForDismemberment is cutting for a gun
static qboolean s_gun_arms_only = qfalse; // ... for a pistol: an arm or a hand, nothing else (DH 2026-10-31)

static void BodyRid(gentity_t * ent)
{
	trap->UnlinkEntity((sharedEntity_t*)ent);
	ent->physicsObject = qfalse;
}

/*
==================
body_die
==================
*/
void body_die(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, int damage, const int means_of_death)
{
	// NOTENOTE No gibbing right now, this is star wars.
	qboolean do_disint = qfalse;
	if (self->s.eType == ET_NPC)
	{
		//well, just rem it then, so long as it's done with its death anim and it's not a standard weapon.
		if (self->client && self->client->ps.torsoTimer <= 0 &&
			(means_of_death == MOD_UNKNOWN ||
				means_of_death == MOD_WATER ||
				means_of_death == MOD_SLIME ||
				means_of_death == MOD_LAVA ||
				means_of_death == MOD_BURNING ||
				means_of_death == MOD_GAS ||
				means_of_death == MOD_CRUSH ||
				means_of_death == MOD_TELEFRAG ||
				means_of_death == MOD_FALLING ||
				means_of_death == MOD_SUICIDE ||
				means_of_death == MOD_TARGET_LASER ||
				means_of_death == MOD_TRIGGER_HURT))
		{
			self->think = G_FreeEntity;
			self->nextthink = level.time;
		}
		return;
	}

	if (self->health < GIB_HEALTH + 1)
	{
		self->health = GIB_HEALTH + 1;

		if (self->client && level.time - self->client->respawnTime < 2000)
		{
			do_disint = qfalse;
		}
		else
		{
			do_disint = qtrue;
		}
	}

	if (self->client && self->client->ps.eFlags & EF_DISINTEGRATION)
	{
		return;
	}
	if (self->s.eFlags & EF_DISINTEGRATION)
	{
		return;
	}

	if (do_disint)
	{
		if (self->client)
		{
			self->client->ps.eFlags |= EF_DISINTEGRATION;
			VectorCopy(self->client->ps.origin, self->client->ps.lastHitLoc);
		}
		else
		{
			self->s.eFlags |= EF_DISINTEGRATION;
			VectorCopy(self->r.currentOrigin, self->s.origin2);

			//since it's the corpse entity, tell it to "remove" itself
			self->think = BodyRid;
			self->nextthink = level.time + 1000;
		}
	}
}

// these are just for logging, the client prints its own messages
char* modNames[MOD_MAX] = {
	"MOD_UNKNOWN",
	"MOD_STUN_BATON",
	"MOD_MELEE",
	"MOD_SABER",
	"MOD_BRYAR_PISTOL",
	"MOD_BRYAR_PISTOL_ALT",
	"MOD_BLASTER",
	"MOD_TURBLAST",
	"MOD_DISRUPTOR",
	"MOD_DISRUPTOR_SPLASH",
	"MOD_DISRUPTOR_SNIPER",
	"MOD_BOWCASTER",
	"MOD_REPEATER",
	"MOD_REPEATER_ALT",
	"MOD_REPEATER_ALT_SPLASH",
	"MOD_DEMP2",
	"MOD_DEMP2_ALT",
	"MOD_FLECHETTE",
	"MOD_FLECHETTE_ALT_SPLASH",
	"MOD_ROCKET",
	"MOD_ROCKET_SPLASH",
	"MOD_ROCKET_HOMING",
	"MOD_ROCKET_HOMING_SPLASH",
	"MOD_THERMAL",
	"MOD_THERMAL_SPLASH",
	"MOD_TRIP_MINE_SPLASH",
	"MOD_TIMED_MINE_SPLASH",
	"MOD_DET_PACK_SPLASH",

	"MOD_BATTLEDROID",
	"MOD_THEFIRSTORDER",
	"MOD_CLONECARBINE",
	"MOD_REBELBLASTER",
	"MOD_CLONERIFLE",
	"MOD_CLONECOMMANDO",
	"MOD_Z6_ROTARY_CANNON",
	"MOD_REBELRIFLE",
	"MOD_REY",
	"MOD_REY_ALT",
	"MOD_JANGO",
	"MOD_BOBA",
	"MOD_CLONEPISTOL",
	"MOD_CLONEPISTOL_ALT",

	"MOD_VEHICLE",
	"MOD_CONC",
	"MOD_CONC_ALT",
	"MOD_FORCE_DARK",
	"MOD_SENTRY",
	"MOD_WATER",
	"MOD_SLIME",
	"MOD_LAVA",
	"MOD_CRUSH",
	"MOD_TELEFRAG",
	"MOD_FALLING",
	"MOD_SUICIDE",
	"MOD_TARGET_LASER",
	"MOD_TRIGGER_HURT",
	"MOD_TEAM_CHANGE",
	"MOD_COLLISION",
	"MOD_VEH_EXPLOSION",
	"MOD_SEEKER",
	"MOD_ELECTROCUTE",
	"MOD_SPECTATE",
	"MOD_HEADSHOT",
	"MOD_BODYSHOT",
	"MOD_FORCE_LIGHTNING",
	"MOD_BURNING",
	"MOD_GAS"
};

/*
==================
CheckAlmostCapture
==================
*/
static void CheckAlmostCapture(void)
{}

static qboolean G_InKnockDown(const playerState_t * ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
		return qtrue;
	default:;
	}
	return qfalse;
}

static int G_CheckForLedge(const gentity_t * self, vec3_t fall_check_dir, float check_dist);

static gentity_t* G_GetJediMaster(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->inuse && ent->client && ent->client->ps.isJediMaster)
		{
			return ent;
		}

		i++;
	}

	return NULL;
}
#endif

/*
-------------------------
G_AlertTeam
-------------------------
*/
void G_AlertTeam(const gentity_t * victim, gentity_t * attacker, const float radius, const float sound_dist)
{
#ifdef SP_GAME
	gentity_t* radius_ents[128] = {};
#else
	int radius_ents[128] = { 0 };
#endif
	vec3_t mins = { 0 }, maxs = { 0 };
	int i = 0;
	const float snd_dist_sq = sound_dist * sound_dist;

	if (attacker == NULL || attacker->client == NULL)
		return;

	//Setup the bbox to search in
	for (i = 0; i < 3; i++)
	{
		mins[i] = victim->SHR_currentOrigin[i] - radius;
		maxs[i] = victim->SHR_currentOrigin[i] + radius;
	}

	//Get the number of entities in a given space
#ifdef SP_GAME
	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);

	//Cull this list
	for (i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		//Validate clients
		if (radius_ents[i]->client == nullptr)
			continue;

		//only want NPCs
		if (radius_ents[i]->NPC == nullptr)
			continue;

		//Don't bother if they're ignoring enemies
		if (radius_ents[i]->svFlags & SVF_IGNORE_ENEMIES)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (radius_ents[i]->NPC->scriptFlags & SCF_IGNORE_ALERTS)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (!(radius_ents[i]->NPC->scriptFlags & SCF_LOOK_FOR_ENEMIES))
			continue;

		//this ent does not participate in group AI
		if (radius_ents[i]->NPC->scriptFlags & SCF_NO_GROUPS)
			continue;

		//Skip the requested avoid radius_ents[i] if present
		if (radius_ents[i] == victim)
			continue;

		//Skip the attacker
		if (radius_ents[i] == attacker)
			continue;

		//Must be on the same team
		if (radius_ents[i]->client->playerTeam != victim->client->playerTeam)
			continue;

		//Must be alive
		if (radius_ents[i]->health <= 0)
			continue;

		if (radius_ents[i]->enemy == nullptr)
		{
			//only do this if they're not already mad at someone
			const float dist_sq = DistanceSquared(radius_ents[i]->currentOrigin, victim->currentOrigin);
			if (dist_sq > 16384 /*128 squared*/ && !gi.inPVS(victim->currentOrigin, radius_ents[i]->currentOrigin))
			{
				//not even potentially visible/hearable
				continue;
			}
			//NOTE: this allows sound alerts to still go through doors/PVS if the teammate is within 128 of the victim...
			if (sound_dist <= 0 || dist_sq > snd_dist_sq)
			{
				//out of sound range
				if (!InFOV(victim, radius_ents[i], radius_ents[i]->NPC->stats.hfov, radius_ents[i]->NPC->stats.vfov)
					|| !NPC_ClearLOS(radius_ents[i], victim->currentOrigin))
				{
					//out of FOV or no LOS
					continue;
				}
			}

			//FIXME: This can have a nasty cascading effect if setup wrong...
			G_SetEnemy(radius_ents[i], attacker);
		}
	}
}
#else
	const int num_ents = trap->EntitiesInBox(mins, maxs, radius_ents, 128);

	//Cull this list
	for (i = 0; i < num_ents; i++)
	{
		gentity_t* check = &g_entities[radius_ents[i]];

		//Validate clients
		if (check->client == NULL)
			continue;

		//only want NPCs
		if (check->NPC == NULL)
			continue;

		if (check->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (check->NPC->scriptFlags & SCF_IGNORE_ALERTS)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (!(check->NPC->scriptFlags & SCF_LOOK_FOR_ENEMIES))
			continue;

		//this ent does not participate in group AI
		if (check->NPC->scriptFlags & SCF_NO_GROUPS)
			continue;

		//Skip the requested avoid check if present
		if (check == victim)
			continue;

		//Skip the attacker
		if (check == attacker)
			continue;

		//Must be on the same team
		if (check->client->playerTeam != victim->client->playerTeam)
			continue;

		//Must be alive
		if (check->health <= 0)
			continue;

		if (check->enemy == NULL)
		{
			//only do this if they're not already mad at someone
			const float dist_sq = DistanceSquared(check->r.currentOrigin, victim->r.currentOrigin);
			if (dist_sq > 16384 /*128 squared*/ && !trap->InPVS(victim->r.currentOrigin, check->r.currentOrigin))
			{
				//not even potentially visible/hearable
				continue;
			}
			//NOTE: this allows sound alerts to still go through doors/PVS if the teammate is within 128 of the victim...
			if (sound_dist <= 0 || dist_sq > snd_dist_sq)
			{
				//out of sound range
				if (!InFOV(victim, check, check->NPC->stats.hfov, check->NPC->stats.vfov)
					|| !NPC_ClearLOS2(check, victim->r.currentOrigin))
				{
					//out of FOV or no LOS
					continue;
				}
			}

			//FIXME: This can have a nasty cascading effect if setup wrong...
			G_SetEnemy(check, attacker);
		}
	}
}
#endif

/*
-------------------------
G_DeathAlert
-------------------------
*/
#ifdef SP_GAME
constexpr auto DEATH_ALERT_RADIUS = 512;
constexpr auto DEATH_ALERT_SOUND_RADIUS = 512;
#else
#define	DEATH_ALERT_RADIUS			512
#define	DEATH_ALERT_SOUND_RADIUS	512
#endif

static void G_DeathAlert(const gentity_t * victim, gentity_t * attacker)
{
	//FIXME: with all the other alert stuff, do we really need this?
	G_AlertTeam(victim, attacker, DEATH_ALERT_RADIUS, DEATH_ALERT_SOUND_RADIUS);
}

#ifndef SP_GAME
int G_GetHitLocation(const gentity_t * target, vec3_t ppoint);

/*
-------------------------
G_NPCDeathCry

How an NPC dies, as in SP's player_die (2026-12-24: every one of them cried out and was heard 512 units away). A shot or a
cut in the head, a hold to the end and the disruptor's second fire kill without a cry, gas and a drain with a quiet one:
only friends who are very near or who see it notice.
-------------------------
*/
static void G_NPCDeathCry(gentity_t * self, gentity_t * attacker, const int means_of_death, const qboolean held, const int parm)
{
	const qboolean drained = means_of_death == MOD_FORCE_DARK && attacker && attacker->client
		&& attacker->client->ps.fd.forcePowersActive & 1 << FP_DRAIN ? qtrue : qfalse; // (SP: MOD_FORCE_DRAIN)
	int cry = Q_irand(EV_DEATH1, EV_DEATH3);
	float heard = DEATH_ALERT_SOUND_RADIUS;

	switch (drained ? MOD_GAS : means_of_death)
	{
	case MOD_GAS:
		cry = EV_WATER_DROWN;
		heard = 32;
		break;
	case MOD_DISRUPTOR_SNIPER:
		cry = EV_NONE;
		heard = 88;
		break;
		// a blast hits all of him
	case MOD_REPEATER_ALT:
	case MOD_REPEATER_ALT_SPLASH:
	case MOD_DEMP2_ALT:
	case MOD_FLECHETTE_ALT_SPLASH:
	case MOD_ROCKET:
	case MOD_ROCKET_SPLASH:
	case MOD_ROCKET_HOMING:
	case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL:
	case MOD_THERMAL_SPLASH:
	case MOD_TRIP_MINE_SPLASH:
	case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH:
	case MOD_DISRUPTOR_SPLASH:
	case MOD_CONC:
	case MOD_VEH_EXPLOSION:
	case MOD_SUICIDE:
		break;
	default:
		if (G_GetHitLocation(self, self->pos1) == HL_HEAD)
		{
			cry = EV_NONE;
			heard = 0;
			break;
		}
		if (held)
		{
			cry = EV_NONE;
			heard = 32;
			break;
		}
		if (means_of_death == MOD_MELEE)
		{
			cry = EV_JUMP; // a grunt
		}
		break;
	}
	if (cry != EV_NONE)
	{
		G_AddEvent(self, cry, cry == EV_WATER_DROWN || cry == EV_JUMP ? 0 : parm);
	}
	else
	{
		G_MuteSound(self->s.number, CHAN_VOICE); // the dead man doesn't finish his sentence
	}
	if (self != attacker)
	{
		//don't make NPCs want to murder you on respawn for killing yourself!
		G_AlertTeam(self, attacker, DEATH_ALERT_RADIUS, heard);
	}
}
#endif

#ifdef SP_GAME
/*
----------------------------------------
DeathFX

Applies appropriate special effects that occur while the entity is dying
Not to be confused with NPC_RemoveBodyEffects (NPC.cpp), which only applies effect when removing the body
----------------------------------------
*/
// Probe wreck (SJE port, DH 2026-11-16): a destroyed probe droid leaves its burnt wreck on the floor below it, not
// solid, removed after g_corpseRemovalTime seconds like a body (0 = it stays). Nothing when there is no floor below
// (a pit, the sky). The model is SJE's (= JKG's) imp_mine/probedestroyed.md3, put in the Claude_Edits pk3 under its
// own name so the Outcast addon's imp_mine/probedestroyed.md3 map object stays as it is.
constexpr auto PROBE_WRECK_MODEL = "models/players/probe/probe_wreck.md3";
#else
/*
----------------------------------------
DeathFX

Applies appropriate special effects that occur while the entity is dying
Not to be confused with NPC_RemoveBodyEffects (NPC.cpp), which only applies effect when removing the body
----------------------------------------
*/
// MovieDuels (port of SJE MP): the class whose death effects an entity gets: NPCs their NPC class; players and bots of a
// droid / creature botclass the matching SP NPC class (R2-D2, R5, the gonk and the protocol droid explode as in SP), everyone
// else as before
static int G_DeathFXClass(const gentity_t * ent)
{
	if (ent->s.number < MAX_CLIENTS && level.gametype != GT_SIEGE)
	{
		const int npcClass = BG_ClassCreatureNPCClass(ent->client->pers.botclass);
		if (npcClass != CLASS_NONE)
		{
			return npcClass;
		}
		switch (ent->client->pers.botclass)
		{	// the small droids explode as their SP NPC class too (DH 2026-10-26)
		case BCLASS_MOUSE:
			return CLASS_MOUSE;
		case BCLASS_PROBE:
			return CLASS_PROBE;
		case BCLASS_SEEKER:
			return CLASS_SEEKER;
		case BCLASS_SENTRY:
			return CLASS_SENTRY;
		case BCLASS_INTERROGATOR:
			return CLASS_INTERROGATOR;
		case BCLASS_MARK1:
			return CLASS_MARK1;
		case BCLASS_MARK2:
			return CLASS_MARK2;
		default:
			break;
		}
	}
	return ent->client->NPC_class;
}

// droid bodies (DH 2026-10-26, g_droidBodyVanish 1; 0 = old): as SP's DeadThink, a player or bot of a small droid
// class (R2-D2, R5, gonk, mouse, probe, seeker, remote, sentry, interrogator, Mark I/II) explodes and its body is gone
// a moment later, behind the explosion, and leaves no corpse on respawn. Bigger droids keep their body, as in SP.
#define DROID_VANISH_DELAY	300

static qboolean G_DroidBodyVanishes(const gentity_t * ent)
{
	if (!g_droidBodyVanish.integer || !ent->client || ent->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	switch (G_DeathFXClass(ent))
	{
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_GONK:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
		return qtrue;
	default:
		return qfalse;
	}
}

// called every frame for a dead client (g_active.c): hides the droid once its time has come
void G_DroidVanishThink(gentity_t * ent)
{
	gclient_t* client = ent->client;

	if (!client || !client->droidVanishTime || level.time < client->droidVanishTime)
	{
		return;
	}
	client->droidVanishTime = 0;
	client->ps.eFlags |= EF_NODRAW;
	ent->s.eFlags |= EF_NODRAW;
	ent->r.contents = 0;
	ent->takedamage = qfalse;
	client->noCorpse = qtrue;
	trap->LinkEntity((sharedEntity_t*)ent);

	// saber cut pieces of this droid go with it (DH 2026-10-31)
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* piece = &g_entities[i];
		if (piece->inuse && piece->s.eType == ET_GENERAL && piece->s.weapon == G2_MODEL_PART
			&& piece->s.modelGhoul2 == G2_MODELPART_SLICE && piece->s.modelIndex == ent->s.number)
		{
			G_FreeEntity(piece);
		}
	}
}

// Probe wreck (SJE port, DH 2026-11-16): a destroyed probe droid leaves its burnt wreck on the floor below it, not
// solid, removed after g_corpseRemovalTime seconds like a body (0 = it stays). Nothing when there is no floor below
// (a pit, the sky). The model is SJE's (= JKG's) imp_mine/probedestroyed.md3, in the Claude_Edits pk3 under its own
// name so the Outcast addon's imp_mine/probedestroyed.md3 map object stays as it is. Same as SP g_combat.cpp.
#define PROBE_WRECK_MODEL "models/players/probe/probe_wreck.md3"
#endif

static void G_SpawnProbeWreck(const gentity_t * ent)
{
	trace_t tr;
#ifdef SP_GAME
	vec3_t start = {}, end = {};
#else
	vec3_t start = { 0 }, end = { 0 }, angles = { 0 };
	gentity_t* wreck = NULL;
#endif

	VectorCopy(ent->SHR_currentOrigin, start);
	start[2] += 16;
	VectorCopy(start, end);
	end[2] -= 1024;
	SHR_Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SOLID);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
	{
		return;
	}

#ifdef SP_GAME
	gentity_t* wreck = G_Spawn();
#else
	wreck = G_Spawn();
#endif
	if (!wreck)
	{
		return;
	}
	wreck->classname = "probe_wreck";
	wreck->s.eType = ET_GENERAL;
#ifdef SP_GAME
	wreck->s.modelindex = G_ModelIndex(PROBE_WRECK_MODEL);
#else
	wreck->s.modelIndex = G_ModelIndex(PROBE_WRECK_MODEL);
#endif
	VectorSet(wreck->SHR_mins, -24, -24, 0);
	VectorSet(wreck->SHR_maxs, 24, 24, 32);
	wreck->SHR_contents = 0;
	wreck->clipmask = 0;
	G_SetOrigin(wreck, tr.endpos);
#ifdef SP_GAME
	const vec3_t angles = { 0, ent->currentAngles[YAW], 0 };
#else
	VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
#endif
	G_SetAngles(wreck, angles);
	if (SHR_CVAR(g_corpseRemovalTime).integer > 0)
	{
#ifdef SP_GAME
		wreck->e_ThinkFunc = thinkF_G_FreeEntity;
#else
		wreck->think = G_FreeEntity;
#endif
		wreck->nextthink = level.time + SHR_CVAR(g_corpseRemovalTime).integer * 1000;
	}
	SHR_LinkEntity(wreck);
}

#ifdef SP_GAME
void DeathFX(const gentity_t * ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
#else
void DeathFX(gentity_t * ent)
{
#endif

	vec3_t effect_pos = { 0 }, right = { 0 };

#ifdef SP_GAME
	if (ent->m_pVehicle && ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
		ent->client && ent->client->ps.m_iVehicleNum)
	{
		//go into "die in ship" mode with flag
	}
#else
	vec3_t default_dir = { 0 };

	if (!ent || !ent->client)
		return;

	VectorSet(default_dir, 0, 0, 1);
#endif

	if (jedi_cultist_destroyer(SHR_NPC))
	{
		//destroyer
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/cultist1/misc/anger1");
	}

	if (ent && !Q_stricmp("cultist_destroyer", ent->NPC_type))
	{
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/cultist1/misc/anger1");
	}

	switch (ent->client->NPC_class)
	{
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/cultist1/misc/anger1"));
	}

	// team no longer indicates species/race.  NPC_class should be used to identify certain npc types
	switch (G_DeathFXClass(ent))
	{
#endif
	case CLASS_MOUSE:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 20;
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mouse/misc/death1");
#else
		G_PlayEffectID(G_EffectIndex("env/small_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mouse/misc/death1"));
#endif
		break;

	case CLASS_PROBE:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] += 50;
#ifdef SP_GAME
		G_PlayEffect("explosions/probeexplosion1", effect_pos);
		// JKG port: broken probe parts (damaged legs, plates, smoking head) stay on the ground for a while
		G_PlayEffect("explosions/probe_wreck", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/probeexplosion1"), effect_pos, default_dir);
		// JKG port: broken probe parts (damaged legs, plates, smoking head) stay on the ground for a while
		G_PlayEffectID(G_EffectIndex("explosions/probe_wreck"), effect_pos, default_dir);
#endif
		G_SpawnProbeWreck(ent); // SJE port: the burnt wreck model on the floor
		break;

	case CLASS_ATST:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 20, right, effect_pos);
		effect_pos[2] += 180;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -40, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
		G_PlayEffect("env/small_explode", ent->currentOrigin);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -40, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
		G_PlayEffectID(G_EffectIndex("env/small_explode"), ent->r.currentOrigin, default_dir);
#endif
		break;

	case CLASS_GONK:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 5;
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3)));
		G_PlayEffect("env/med_explode", effect_pos);
#else
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3))));
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
#endif
		break;

		// should list all remaining droids here, hope I didn't miss any
	case CLASS_R2D2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 10;
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_PROTOCOL: //??
	case CLASS_R5D2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 10;
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_MARK2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_INTERROGATOR:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/interrogator/misc/int_droid_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/interrogator/misc/int_droid_explo"));
#endif
		break;

	case CLASS_MARK1:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SENTRY:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/sentry/misc/sentry_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SENTRY:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/sentry/misc/sentry_explo"));
#endif
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
		break;

	case CLASS_BOBAFETT:
	case CLASS_MANDALORIAN:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		break;
#endif
	case CLASS_ROCKETTROOPER:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SBD:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/SBD/misc/death2");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_BOBAFETT:
	case CLASS_MANDALORIAN:
#endif
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		break;
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SBD:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/SBD/misc/death2"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_DROIDEKA:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death3"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_BATTLEDROID:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death2"));
		break;

	case CLASS_GALAKMECH:
#endif

	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/battledroid/misc/death3");
#endif
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		break;

	case CLASS_BATTLEDROID:
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
#endif
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/battledroid/misc/death2");
		break;

	case CLASS_DROIDEKA:
#else
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case CLASS_TAVION:
#endif
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/droideka/foldin");
		break;

	default:
#else
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case CLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case CLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	default:
		if (!(ent->r.svFlags & SVF_BOT))
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/death.mp3"));
		}
#endif
		break;
	}
}

#ifdef SP_GAME
void G_MakeTeamVulnerable()
{
	const gentity_t* self = &g_entities[0];
	if (!self->client)
	{
		return;
	}
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;
		gentity_t* ent = &g_entities[i];
		if (!ent->client)
		{
			continue;
		}
		if (ent->client->playerTeam != TEAM_PLAYER)
		{
			continue;
		}
		if (!(ent->flags & FL_UNDYING))
		{
			continue;
		}
		ent->flags &= ~FL_UNDYING;
		const int newhealth = Q_irand(5, 40);
		if (ent->health > newhealth)
		{
			ent->health = newhealth;
		}
	}
}
#else
static void death_fxextra(gentity_t * ent)
{
	vec3_t effect_pos = { 0 }, right = { 0 };
	vec3_t default_dir = { 0 };

	VectorSet(default_dir, 0, 0, 1);

	if (jedi_cultist_destroyer(NPCS.NPC))
	{
		//destroyer
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/cultist1/misc/anger1"));
	}

	switch (G_DeathFXClass(ent))
	{
	case CLASS_BOBAFETT:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_MOUSE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 20;
		G_PlayEffectID(G_EffectIndex("env/small_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mouse/misc/death1"));
		break;

	case CLASS_PROBE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] += 50;
		G_PlayEffectID(G_EffectIndex("explosions/probeexplosion1"), effect_pos, default_dir);
		// JKG port: broken probe parts (damaged legs, plates, smoking head) stay on the ground for a while
		G_PlayEffectID(G_EffectIndex("explosions/probe_wreck"), effect_pos, default_dir);
		G_SpawnProbeWreck(ent); // SJE port: the burnt wreck model on the floor
		break;

	case CLASS_ATST:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 20, right, effect_pos);
		effect_pos[2] += 180;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -40, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
		G_PlayEffectID(G_EffectIndex("env/small_explode"), ent->r.currentOrigin, default_dir);
		break;

	case CLASS_GONK:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 5;
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3))));
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		break;

	case CLASS_R2D2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_PROTOCOL:
	case CLASS_R5D2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_MARK2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_INTERROGATOR:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/interrogator/misc/int_droid_explo"));
		break;

	case CLASS_MARK1:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SENTRY:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/sentry/misc/sentry_explo"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		break;

	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case CLASS_TAVION:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case CLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case CLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	default:
		break;
	}
	switch (ent->client->pers.botclass)
	{
	case BCLASS_BOBAFETT:
	case BCLASS_MANDOLORIAN:
	case BCLASS_MANDOLORIAN1:
	case BCLASS_MANDOLORIAN2:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case BCLASS_BATTLEDROID:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death2"));
		break;

	case BCLASS_GALAKMECH:
	case BCLASS_SBD:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/SBD/misc/death2"));
		break;

	case BCLASS_DROIDEKA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death3"));
		break;

	case BCLASS_DESANN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case BCLASS_TAVION:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case BCLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case BCLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case BCLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case BCLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	case BCLASS_UNSTABLESABER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	default:
		if (!(ent->r.svFlags & SVF_BOT))
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/death.mp3"));
		}
		break;
	}
}

// the death effect player_die starts (DeathFX, or death_fxextra with g_deathfx in multiplayer games)
static void G_DeathFXForGametype(gentity_t * ent)
{
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Start any necessary death fx for this entity
		DeathFX(ent);
	}
	else
	{
		// Start any necessary death fx for this entity
		if (g_deathfx.integer) //As requested by players and mattfiler
		{
			// Start any necessary death fx for this entity
			death_fxextra(ent);
		}
		else
		{
			DeathFX(ent);
		}
	}
}

// DH 2026-12-02 (his word for SP: "wenn man Droiden auseinander schneidet, dann verpuffen sie sofort", and for MP:
// "mach das alles"): a protocol droid, an astromech, a gonk or a mouse droid that a saber has cut apart STAYS - no
// death effect on top of the cut, its body is not gone. (Before: "cut, then explode", below.) g_droidCutStays 0 =
// as before.
static qboolean G_DroidCutStays(const gentity_t * ent)
{
	if (G_ForceCrushed(ent))
	{
		return qtrue; // (crushed by the Force: a wreck, 2026-12-23)
	}
	if (!g_droidCutStays.integer || !ent->client || ent->saberSliceCount <= 0)
	{
		return qfalse;
	}
	if (ent->s.number < MAX_CLIENTS && ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		return qfalse; // (the cuts of an earlier life)
	}
	switch (G_DeathFXClass(ent))
	{
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_GONK:
	case CLASS_MOUSE:
		return qtrue;
	default:
		return qfalse;
	}
}

// a small droid cut by a saber (DH 2026-10-31: "cut, then explode"): the explosion follows the cut a moment later,
// then the droid and its pieces go (G_DroidVanishThink)
#define SABERSLICE_DROID_EXPLODE_DELAY	500

static void G_SaberSliceDroidExplodeThink(gentity_t * self)
{
	gentity_t* droid = &g_entities[self->s.otherEntityNum];
	if (droid->inuse && droid->client && droid->health <= 0
		&& droid->client->ps.persistant[PERS_SPAWN_COUNT] == self->genericValue1)
	{
		G_DeathFXForGametype(droid);
		droid->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
	}
	G_FreeEntity(self);
}

static void G_SaberSliceDroidExplodeLater(gentity_t * droid)
{
	gentity_t* timer = G_Spawn();
	if (!timer)
	{
		G_DeathFXForGametype(droid);
		droid->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
		return;
	}
	timer->classname = "saberslice_droid_explode";
	timer->r.svFlags |= SVF_NOCLIENT;
	timer->s.otherEntityNum = droid->s.number;
	timer->genericValue1 = droid->client->ps.persistant[PERS_SPAWN_COUNT];
	timer->think = G_SaberSliceDroidExplodeThink;
	timer->nextthink = level.time + SABERSLICE_DROID_EXPLODE_DELAY;
}

static void G_AddPowerDuelScore(const int team, const int score)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* check = &g_entities[i];
		if (check->inuse && check->client &&
			check->client->pers.connected == CON_CONNECTED && !check->client->iAmALoser &&
			check->client->ps.stats[STAT_HEALTH] > 0 &&
			check->client->sess.sessionTeam != TEAM_SPECTATOR &&
			check->client->sess.duelTeam == team)
		{
			//found a living client on the specified team
			check->client->sess.wins += score;
			client_userinfo_changed(check->s.number);
		}
		i++;
	}
}

static void G_AddPowerDuelLoserScore(const int team, const int score)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* check = &g_entities[i];
		if (check->inuse && check->client &&
			check->client->pers.connected == CON_CONNECTED &&
			(check->client->iAmALoser || check->client->ps.stats[STAT_HEALTH] <= 0 && check->client->sess.sessionTeam !=
				TEAM_SPECTATOR) &&
			check->client->sess.duelTeam == team)
		{
			//found a living client on the specified team
			check->client->sess.losses += score;
			client_userinfo_changed(check->s.number);
		}
		i++;
	}
}

extern qboolean g_noPDuelCheck;

/*
==================
player_die
==================
*/

extern void AI_DeleteSelfFromGroup(const gentity_t * self);
extern void AI_GroupMemberKilled(const gentity_t * self);
extern void Rancor_DropVictim(gentity_t * self);
extern qboolean G_WampaHeldDeath(gentity_t * self, const gentity_t * attacker, int mod, qboolean dying);

extern qboolean g_dontFrickinCheck;
extern qboolean g_endPDuel;
extern qboolean g_noPDuelCheck;
void AddFatigueKillBonus(const gentity_t * attacker, const gentity_t * victim, const int mod);
extern void BubbleShield_TurnOff(gentity_t * self);
void G_CheckForblowingup(gentity_t * ent, const gentity_t * enemy, int damage);

#define CORPSE_PUSH_TIME 5000 // ragdoll: set at the death; marks a body as pushable (no time limit since Jace 2026-11-04)

// a body that can be pushed, gripped and walked into: a dead client (player, bot, NPC) or the body que copy of a
// respawned player - for as long as it is there (Jace 2026-11-04: no more 5 s window, as SP)
qboolean G_CorpsePushable(const gentity_t * ent)
{
	if (!ent || !ent->inuse || !ent->corpsePushUntil)
	{
		return qfalse;
	}
	if (ent->client)
	{
		return ent->health <= 0 ? qtrue : qfalse;
	}
	return ent->s.eType == ET_BODY ? qtrue : qfalse;
}

// adds push to the body's velocity (the client ragdoll follows the body and takes its speed in the air)
void G_PushCorpse(gentity_t * ent, const vec3_t push)
{
	if (!G_CorpsePushable(ent))
	{
		return;
	}
	if (ent->client)
	{
		VectorAdd(ent->client->ps.velocity, push, ent->client->ps.velocity);
		if (push[2] > 0.0f)
		{
			ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
		ent->client->ps.eFlags |= EF_RAG;
		return;
	}
	if (G_JoltRagged(ent))
	{
		return; // (2026-12-27) a ragdoll of the physics: the living push its limbs there (g_ragphys.c JoltRag_Steps). It is no
		// physics object then: nothing stopped the arc, and its origin fell through the map on every client
	}
	// the body que copy is a physics object (G_RunItem): start a new arc from where it is
	{
		vec3_t vel = { 0 };
		if (ent->s.pos.trType == TR_STATIONARY)
		{
			VectorClear(vel);
		}
		else
		{
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, vel);
		}
		VectorAdd(vel, push, ent->s.pos.trDelta);
		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_GRAVITY;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
	}
}
#define RAGFALL_MOST_MS 4500 // ... and at most so long without a word from a client
#define RAGFALL_SHOVE_MS 1500 // ms: he shoves what lies where he will stand at most so long, then gets up anyway
#define RAGFALL_HOLD 1500 // ms: his knockdown is held at least so long while he is a ragdoll (pmove gets one up when less
// is left than its least get-up time - up to 1000)
// (DH 2026-12-12) one whose ragdoll is the server's (g_ragphys.c, g_joltRag) is seen lying still by the server itself, as
// single player: its pelvis this long no faster than this - no client is asked
#define RAGFALL_STILL_MS 600
#define RAGFALL_STILL_SPEED 30.0f

ragFall_t s_ragFall[MAX_GENTITIES];
int s_ragFallAnimWas[MAX_GENTITIES]; // the legs' animation as the last frame began (G_RagFallKnocked)

// a client's word how his ragdoll lies, now it is at rest ("ragrest <entity> <face up> <yaw>"; the first word counts)
static void G_RagFallRest(const int n, const qboolean face_up, const float yaw)
{
	ragFall_t* f = NULL;
	if (n < MAX_CLIENTS || n >= ENTITYNUM_WORLD || !G_RagFalling(&g_entities[n]))
	{
		return;
	}
	f = &s_ragFall[n];
	if (f->restTime)
	{
		return;
	}
	f->restTime = level.time;
	f->restFaceUp = face_up;
	f->restYaw = AngleNormalize360(yaw);
}

void Cmd_RagRest_f(gentity_t * ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };
	int n = 0, face_up = 0;
	float yaw = 0.0f;
	if (!ent || !ent->client || trap->Argc() < 4)
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	n = atoi(arg);
	trap->Argv(2, arg, sizeof arg);
	face_up = atoi(arg);
	trap->Argv(3, arg, sizeof arg);
	yaw = (float)atof(arg);
	G_RagFallRest(n, face_up ? qtrue : qfalse, yaw);
}

// every frame, before he thinks: hold him down while he is a ragdoll, and get him up when it has come to rest
void G_RagFallFrame(gentity_t * ent)
{
	ragFall_t* f = NULL;
	int down = 0, ready = 0;
	vec3_t stand_maxs = { 0 };
	if (!ent || !ent->client || ent->s.number >= MAX_GENTITIES)
	{
		return;
	}
	f = &s_ragFall[ent->s.number];
	{
		const int anim_was = s_ragFallAnimWas[ent->s.number];
		s_ragFallAnimWas[ent->s.number] = ent->client->ps.legsAnim;
		if (!f->start)
		{
			G_RagFallKnocked(ent, anim_was);
			return;
		}
	}
	if (!G_RagFalling(ent))
	{
		memset(f, 0, sizeof * f); // (of an earlier life of the number, or the last map)
		return;
	}
	if (ent->health <= 0)
	{
		memset(f, 0, sizeof * f); // dead: a body as any other (EF_DEAD keeps the ragdoll)
		return;
	}
	if (!(ent->client->ps.eFlags & EF_RAG) || !PM_InKnockDown(&ent->client->ps))
	{
		ent->client->ps.eFlags &= ~EF_RAG; // something else got him up (a script, a force power)
		G_JoltRagRise(ent, f->from); // (his ragdoll of the physics ends, he stands over its hips)
		memset(f, 0, sizeof * f);
		return;
	}
	if (ent->client->ps.legsTimer < RAGFALL_HOLD)
	{
		ent->client->ps.legsTimer = RAGFALL_HOLD;
	}
	if (ent->client->ps.torsoTimer < RAGFALL_HOLD)
	{
		ent->client->ps.torsoTimer = RAGFALL_HOLD;
	}
	VectorSet(stand_maxs, ent->r.maxs[0], ent->r.maxs[1],
		ent->client->ps.standheight > 0 ? (float)ent->client->ps.standheight : (float)DEFAULT_MAXS_2);
	// a heavy thing where he lies (the crate that knocked him down, come down on him): he stays down till it is gone -
	// however long (DH 2026-12-12) -, and then lies on as one who has just fallen. (His ragdoll the server's: a thing on its
	// trunk or legs - G_ThingsPinning.)
	if (G_ThingsPinning(ent, ent->r.mins, stand_maxs))
	{
		f->pinned = level.time;
	}
	down = level.time - (f->pinned > f->start ? f->pinned : f->start);
	if (G_JoltRagged(ent))
	{
		// his ragdoll is the server's (g_ragphys.c): it lies still when its hips have gone no faster than RAGFALL_STILL_SPEED
		// for RAGFALL_STILL_MS (as single player). He gets up over its hips - a thing there he shoves off first.
		vec3_t pelvis = { 0 }, chest = { 0 }, front = { 0 }, at = { 0 }, lo = { 0 }, hi = { 0 };
		G_JoltRagLies(ent, pelvis, chest, front);
		if (f->seen && level.time > f->seen)
		{
			const float most = RAGFALL_STILL_SPEED * (float)(level.time - f->seen) * 0.001f;
			if (Distance(pelvis, f->seenPelvis) >= most)
			{
				f->still = 0;
			}
			else if (!f->still)
			{
				f->still = level.time;
			}
		}
		if (level.time > f->seen)
		{
			f->seen = level.time;
			VectorCopy(pelvis, f->seenPelvis);
		}
		if (down < RAGFALL_MOST_MS && (down < f->least || !f->still || level.time - f->still < RAGFALL_STILL_MS))
		{
			return;
		}
		if (!G_JoltRagStandAt(ent, f->from, at, lo, hi))
		{
			VectorCopy(ent->r.currentOrigin, at);
			VectorCopy(ent->r.mins, lo);
			VectorCopy(ent->r.maxs, hi);
		}
		hi[2] = stand_maxs[2];
		if (!G_ThingsShoveFrom(ent, at, lo, hi) && down < RAGFALL_MOST_MS + RAGFALL_SHOVE_MS)
		{
			return;
		}
		G_RagFallGetUp(ent);
		return;
	}
	if (down < f->least || !f->restTime && down < RAGFALL_MOST_MS)
	{
		return;
	}
	// a thing where he will stand (the crate that knocked him down, fallen by him): he shoves it off and rises when it is
	// gone - or would lie under it for good (pmove does not get one up into something solid)
	ready = !f->restTime ? RAGFALL_MOST_MS : f->restTime - f->start > f->least ? f->restTime - f->start : f->least;
	if (!G_ThingsShoveFrom(ent, ent->r.currentOrigin, ent->r.mins, stand_maxs) && down < ready + RAGFALL_SHOVE_MS)
	{
		return;
	}
	G_RagFallGetUp(ent);
}

// force push / pull on the bodies in their ragdoll window: in the push arc (narrow for the aimed level 1 push), in
// reach and in sight - stronger with the force level, weaker with the distance
void G_ForceThrowCorpses(gentity_t * self, const qboolean pull, const int radius, const float arc)
{
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int list[MAX_GENTITIES];
	vec3_t eye = { 0 }, mins = { 0 }, maxs = { 0 };
	int i = 0, num = 0;
	const int level_ = self->client->ps.fd.forcePowerLevel[pull ? FP_PULL : FP_PUSH];
	const float strength = 250.0f + 150.0f * level_;

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	for (i = 0; i < 3; i++)
	{
		mins[i] = eye[i] - radius;
		maxs[i] = eye[i] + radius;
	}
	num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < num; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		vec3_t dir = { 0 }, ang = { 0 }, push = { 0 };
		trace_t tr = { 0 };
		float dist = 0.0f, s = 0.0f;

		if (ent == self || !G_CorpsePushable(ent))
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, eye, dir);
		dist = VectorNormalize(dir);
		if (dist > radius)
		{
			continue;
		}
		vectoangles(dir, ang);
		if (!In_field_of_vision(self->client->ps.viewangles, arc > 0.0f ? arc : 30.0f, ang))
		{
			continue;
		}
		trap->Trace(&tr, eye, NULL, NULL, ent->r.currentOrigin, self->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
		{
			continue;
		}
		s = strength * (1.0f - 0.5f * dist / radius);
		VectorScale(dir, pull ? -s : s, push);
		push[2] = pull ? 100.0f : 150.0f;
		G_PushCorpse(ent, push);
	}
}

// award streaks (DH 2026-10-25, g_awardStreaks 1; 0 = the old awards): every 4th kill in a row without dying plays
// "excellent", every 4th kill of a saber user with saber offense 3 or more (without dying) "impressive", and every 4th
// death in a row without a kill "humiliation". The cgame plays them when the counters change (cg_awardsounds 1).
#define AWARD_STREAK		4
#define AWARD_STREAKS_ON	(g_awardStreaks.integer != 0)
static int s_awardKills[MAX_CLIENTS];
static int s_awardSaberKills[MAX_CLIENTS];
static int s_awardDeaths[MAX_CLIENTS];

extern void G_Shop_Died(gentity_t * victim, gentity_t * attacker);

void G_JoltRagDied(gentity_t * ent); // g_ragphys.c
extern void G_DynDiffDeath(const gentity_t * self, const gentity_t * attacker); // w_saberblocking.c

typedef struct
{
	qboolean active;
	int kind; // MATRIX_KIND_*
	int focus; // whose effect it is (the ground stop, the enemy to look at)
	int start;
	int length;
	int flags; // MEF_*
	float scale; // a fixed timescale, 0: the ramp
	float effectTime; // one ramp (and one spin) in game ms
	float setScale; // the timescale last set
	int setReal; // when (real ms)
} gMatrixEffect_t;

static gMatrixEffect_t g_matrixEffect;

// the one human player (SP's "s.number == 0 || G_ControlledByPlayer")
qboolean G_SlowMoPlayer(const gentity_t * ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT)
		? qtrue : qfalse;
}

extern qboolean G_MissionSolo(void); // g_ICARUScb.c
extern void G_MissionSlowMotionThink(void);

static qboolean G_MatrixEffectAllowed(void)
{
	char buf[32];

	trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);
	if (g_matrixEffect.active || atof(buf) != 1.0f || in_camera || G_MissionFastSkip() || gDoSlowMoDuel
		|| level.intermissiontime)
	{
		return qfalse; // already in some slow motion (as SP), or a camera runs
	}
	return G_MissionSolo(); // (2026-12-24, dennis) slow motion only in a SOLO mission, in no other game
}

// SP sets timescale = elapsed / effect time (at least 0.01) every client frame. The server sets it once a frame: the rate
// that lets this frame (frame ms of game time from total) take as long in real time as SP's ramp takes over it.
static float G_MatrixRampScale(const int total, const int frame, const float effect_time, const qboolean multi_spin)
{
	const float step = frame / 8.0f;
	float real = 0.0f;

	for (int i = 0; i < 8; i++)
	{
		const float t = total + (i + 0.5f) * step;
		const float e = multi_spin ? fmodf(t, effect_time) : t; // (as SP: only a multi spin starts over)
		float s = e / effect_time;
		if (s < 0.01f)
		{
			s = 0.01f;
		}
		real += step / s;
	}
	const float scale = real > 0.0f ? frame / real : 1.0f;
	return scale < 0.01f ? 0.01f : scale > 1.0f ? 1.0f : scale;
}

static float g_forceScale; // the timescale Force speed or rage has set (0: they don't run)

// the server shuts down or changes map: never leave it in slow motion
void G_ResetMatrixEffect(void)
{
	if (g_matrixEffect.active || g_forceScale)
	{
		trap->Cvar_Set("timescale", "1");
	}
	g_forceScale = 0.0f;
	bg_worldScale = 1.0f;
	memset(&g_matrixEffect, 0, sizeof g_matrixEffect);
}

// once a server frame (after G_RunMatrixEffect) and when one of the two powers starts or ends. As in SP the power has the
// say over the timescale while it runs, also over a script's or a kill's slow motion. Only in a SOLO mission
void G_RunForceWorldScale(void)
{
	const gentity_t* user = NULL;
	char buf[32];

	if (!bg_spForce)
	{
		return;
	}
	for (int i = 0; i < level.maxclients && !user && !in_camera && !G_MissionFastSkip() && !level.intermissiontime; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent->inuse && ent->client && ent->health > 0 && G_SlowMoPlayer(ent)
			&& ent->client->ps.fd.forcePowersActive & (1 << FP_SPEED | 1 << FP_RAGE) && G_MissionSolo())
		{
			user = ent;
		}
	}
	trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);
	const float now = (float)atof(buf);
	float scale = now;

	if (user)
	{
		// speed decides, unless he uses rage and that is more than a level higher (as SP)
		const int active = user->client->ps.fd.forcePowersActive;
		const int* levels = user->client->ps.fd.forcePowerLevel;

		scale = g_forceScale = WP_ForceWorldScale(user, active & 1 << FP_SPEED
			&& (!(active & 1 << FP_RAGE) || levels[FP_RAGE] <= levels[FP_SPEED] + 1) ? FP_SPEED : FP_RAGE);
	}
	else if (g_forceScale)
	{
		if (fabsf(now - g_forceScale) < 0.005f) // (else a script has set its own since: SP's camera stops the power first)
		{
			scale = 1.0f;
		}
		g_forceScale = 0.0f;
		g_matrixEffect.setScale = 0.0f; // (a kill's slow motion goes on)
	}
	if (fabsf(now - scale) >= 0.005f)
	{
		trap->Cvar_Set("timescale", va("%4.2f", scale));
	}
	// who uses the powers is not slowed down, whatever slows the world, but for a kill's slow motion (SP; cg_view.c does the same)
	bg_worldScale = scale > 0.0f && scale < 1.0f && !g_matrixEffect.active ? scale : 1.0f;
}

void G_StopMatrixEffect(void)
{
	if (!g_matrixEffect.active)
	{
		return;
	}
	g_matrixEffect.active = qfalse;
	trap->Cvar_Set("timescale", "1");
	gentity_t* te = G_TempEntity(vec3_origin, EV_MATRIX_EFFECT); // length 0: the cgame's camera stops too
	te->r.svFlags |= SVF_BROADCAST;
	te->s.otherEntityNum = ENTITYNUM_NONE;
	te->s.time2 = 0;
}

// once a server frame (g_main.c G_RunFrame)
void G_RunMatrixEffect(void)
{
	G_MissionSlowMotionThink(); // (a script's slow motion)
	if (!g_matrixEffect.active)
	{
		return;
	}
	const gentity_t* focus = &g_entities[g_matrixEffect.focus];
	const int total = level.time - g_matrixEffect.start;
	qboolean stop = total > g_matrixEffect.length || in_camera || !G_MissionSolo() || G_MissionFastSkip() || level.intermissiontime || !focus->inuse ? qtrue : qfalse;

	if (!stop && g_matrixEffect.flags & MEF_HIT_GROUND_STOP && focus->client)
	{
		if (focus->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			stop = qtrue;
		}
		else if (focus->client->NPC_class == CLASS_VEHICLE && focus->m_pVehicle
			&& !(focus->m_pVehicle->m_ulFlags & VEH_FLYING))
		{
			stop = qtrue;
		}
	}
	if (!stop && g_matrixEffect.flags & MEF_LOOK_AT_ENEMY && (!focus->lastEnemy || !focus->lastEnemy->inuse))
	{
		stop = qtrue;
	}
	if (stop)
	{
		G_StopMatrixEffect();
		return;
	}

	float scale;
	if (g_matrixEffect.scale)
	{
		scale = g_matrixEffect.scale;
	}
	else if (!(g_matrixEffect.flags & MEF_NO_TIMESCALE))
	{
		// timescale is a system info cvar in MP: each change sends every client the whole system info string. A few
		// steps, at most one every 150 ms - SP's ramp changed it every frame, which here overflows a client's messages
		// as soon as his game stalls for a moment (a screenshot)
		static const float steps[] = { 0.01f, 0.02f, 0.03f, 0.05f, 0.07f, 0.1f, 0.15f, 0.2f, 0.25f, 0.3f, 0.4f, 0.5f,
			0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
		int frame = level.time - level.previousTime;
		if (frame <= 0)
		{
			frame = 50;
		}
		const float ramp = G_MatrixRampScale(total, frame, g_matrixEffect.effectTime,
			g_matrixEffect.flags & MEF_MULTI_SPIN ? qtrue : qfalse);
		scale = steps[0];
		for (int i = 1; i < (int)ARRAY_LEN(steps); i++)
		{
			if (fabsf(logf(steps[i] / ramp)) < fabsf(logf(scale / ramp)))
			{
				scale = steps[i];
			}
		}
	}
	else
	{
		return;
	}
	const int now = trap->Milliseconds();
	if (scale != g_matrixEffect.setScale && (!g_matrixEffect.setReal || now - g_matrixEffect.setReal >= 150))
	{
		g_matrixEffect.setScale = scale;
		g_matrixEffect.setReal = now;
		trap->Cvar_Set("timescale", va("%4.2f", scale));
	}
}

static void G_StartSlowMotion(const gentity_t * ent, const int kind, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	if (!ent || !ent->inuse || !G_MatrixEffectAllowed())
	{
		return;
	}
	// SP: one spin a second (a stasis effect: 25 or 100 ms), or a multi spin's own time, else the whole length
	float effect_time = kind == MATRIX_KIND_MATRIX ? 1000.0f : kind == MATRIX_KIND_STASIS ? 25.0f : 100.0f;
	if (me_flags & MEF_MULTI_SPIN)
	{
		if (spin_time > 0)
		{
			effect_time = spin_time;
		}
	}
	else if (length && length != effect_time)
	{
		effect_time = length;
	}

	g_matrixEffect.active = qtrue;
	g_matrixEffect.kind = kind;
	g_matrixEffect.focus = ent->s.number;
	g_matrixEffect.start = level.time;
	g_matrixEffect.length = length;
	g_matrixEffect.flags = me_flags;
	g_matrixEffect.scale = time_scale;
	g_matrixEffect.effectTime = effect_time;
	g_matrixEffect.setScale = 1.0f; // (G_MatrixEffectAllowed: it is 1 now)
	g_matrixEffect.setReal = 0;

	gentity_t* te = G_TempEntity(ent->r.currentOrigin, EV_MATRIX_EFFECT);
	te->r.svFlags |= SVF_BROADCAST;
	te->s.otherEntityNum = ent->s.number;
	te->s.otherentityNum2 = ent->lastEnemy && ent->lastEnemy->inuse ? ent->lastEnemy->s.number : ENTITYNUM_NONE;
	te->s.time = level.time;
	te->s.time2 = length;
	te->s.generic1 = kind;
	te->s.angles2[0] = time_scale;
	te->s.angles2[1] = effect_time;
	te->s.angles2[2] = (float)me_flags;

	G_RunMatrixEffect(); // the timescale at once
}
#endif

#ifdef SP_GAME
void G_StartMatrixEffect(const gentity_t * ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f, const int spin_time = 0)
{
	//FIXME: allow them to specify a different focal entity or point?
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* matrix = G_Spawn();
	if (matrix)
	{
		G_SetOrigin(matrix, ent->currentOrigin);
		gi.linkentity(matrix);
		matrix->s.otherEntityNum = ent->s.number;
		matrix->e_clThinkFunc = clThinkF_CG_MatrixEffect;
		matrix->s.eType = ET_THINKER;
		matrix->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		matrix->s.time = level.time;
		matrix->s.eventParm = length;
		matrix->s.boltInfo = me_flags;
		matrix->s.time2 = spin_time;
		matrix->s.angles2[0] = time_scale;
	}
}

void G_StartStasisEffect_FORCE_LEVEL_1(const gentity_t * ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f,
	const int spin_time = 0)
{
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* stasis = G_Spawn();
	if (stasis)
	{
		G_SetOrigin(stasis, ent->currentOrigin);
		gi.linkentity(stasis);
		stasis->s.otherEntityNum = ent->s.number;
		stasis->e_clThinkFunc = clThinkF_CG_StasisEffect;
		stasis->s.eType = ET_THINKER;
		stasis->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		stasis->s.time = level.time;
		stasis->s.eventParm = length;
		stasis->s.boltInfo = me_flags;
		stasis->s.time2 = spin_time;
		stasis->s.angles2[0] = time_scale;
	}
}

void G_StartStasisEffect_FORCE_LEVEL_2(const gentity_t * ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f,
	const int spin_time = 0)
{
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* stasis = G_Spawn();
	if (stasis)
	{
		G_SetOrigin(stasis, ent->currentOrigin);
		gi.linkentity(stasis);
		stasis->s.otherEntityNum = ent->s.number;
		stasis->e_clThinkFunc = clThinkF_CG_StasisEffectLong;
		stasis->s.eType = ET_THINKER;
		stasis->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		stasis->s.time = level.time;
		stasis->s.eventParm = length;
		stasis->s.boltInfo = me_flags;
		stasis->s.time2 = spin_time;
		stasis->s.angles2[0] = time_scale;
	}
}

static qhandle_t ItemActivateSound = 0;

void G_StartNextItemEffect(gentity_t * ent, const int me_flags, const int length, const float time_scale, const int spin_time)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
		ItemActivateSound = G_SoundIndex("sound/effects/Iconbackground.mp3");
		registered = qtrue;
	}
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	if (!g_IconBackgroundSlow->integer)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* stasis = G_Spawn();
	if (stasis)
	{
		G_SetOrigin(stasis, ent->currentOrigin);
		gi.linkentity(stasis);
		stasis->s.otherEntityNum = ent->s.number;
		stasis->e_clThinkFunc = clThinkF_CG_StasisEffect;
		stasis->s.eType = ET_THINKER;
		stasis->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		stasis->s.time = level.time;
		stasis->s.eventParm = length;
		stasis->s.boltInfo = me_flags;
		stasis->s.time2 = spin_time;
		stasis->s.angles2[0] = time_scale;
		G_AddEvent(ent, EV_GENERAL_SOUND, ItemActivateSound);
	}
}

static qboolean G_JediInRoom(vec3_t from)
{
	for (int i = 1; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;

		const gentity_t* ent = &g_entities[i];

		if (!ent->NPC)
		{
			continue;
		}
		if (ent->health <= 0)
		{
			continue;
		}
		if (ent->s.eFlags & EF_NODRAW)
		{
			continue;
		}
		if (ent->s.weapon != WP_SABER)
		{
#else
// SP's defaults: me_flags 0, length 1000, time_scale 0, spin_time 0
void G_StartMatrixEffect(const gentity_t * ent, const int me_flags, const int length, const float time_scale,
	const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_MATRIX, me_flags, length, time_scale, spin_time);
}

void G_StartStasisEffect_FORCE_LEVEL_1(const gentity_t * ent, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_STASIS, me_flags, length, time_scale, spin_time);
}

void G_StartStasisEffect_FORCE_LEVEL_2(const gentity_t * ent, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_STASIS_LONG, me_flags, length, time_scale, spin_time);
}

// SP g_combat.cpp G_JediInRoom: a living saber holding NPC the spot can see
static qboolean G_JediInRoom(vec3_t from)
{
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !ent->NPC || !ent->client || ent->health <= 0 || ent->s.eFlags & EF_NODRAW
			|| ent->s.weapon != WP_SABER)
		{
#endif
			continue;
		}
		if (!SHR_InPVS(ent->SHR_currentOrigin, from))
		{
			continue;
		}
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
extern qboolean WP_SaberWearHiltHit(gentity_t * ent, const char* surfName, saberType_t saberType);

qboolean G_GetHitLocFromSurfName(gentity_t * ent, const char* surf_name, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, const int mod, const saberType_t saber_type)
{
	qboolean dismember = qfalse;
#else
void UpdateClientRenderBolts(gentity_t * self, vec3_t render_origin, vec3_t render_angles);
static void G_BodyModelPlace(const gentity_t * ent, vec3_t place);

qboolean G_GetHitLocFromSurfName(gentity_t * ent, const char* surf_name, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, const int mod)
{
	qboolean dismember = qfalse;
	int knee_l_bolt = -1;
	int knee_r_bolt = -1;
	int hand_r_bolt = -1;
	int hand_l_bolt = -1;
	int foot_r_bolt = -1;
	int foot_l_bolt = -1;
#endif

	* hit_loc = HL_NONE;

	if (!surf_name || !surf_name[0])
	{
		return qfalse;
	}

	if (!ent->client)
	{
		return qfalse;
	}

	// (2026-12-26) General Grievous' shoulders are surfaces of their own, "l_shoulder" / "r_shoulder": the arm. No zone had
	// that name, a hit there was one on no part of the body
	if (G_FourArmsModel(ent) && !Q_stricmpn(surf_name + 1, "_shoulder", 9))
	{
		surf_name = surf_name[0] == 'r' || surf_name[0] == 'R' ? "r_arm" : "l_arm";
	}

#ifdef SP_GAME
	if (ent->client
		&& (ent->client->NPC_class == CLASS_R2D2
			|| ent->client->NPC_class == CLASS_R5D2
			|| ent->client->NPC_class == CLASS_GONK
			|| ent->client->NPC_class == CLASS_MOUSE
			|| ent->client->NPC_class == CLASS_SEEKER
			|| ent->client->NPC_class == CLASS_INTERROGATOR
			|| ent->client->NPC_class == CLASS_SENTRY
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_SBD
			|| ent->client->NPC_class == CLASS_DROIDEKA
			|| ent->client->NPC_class == CLASS_PROJECTION))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
	}

	// (2026-12-26: General Grievous' model on its own skeleton has a person's surfaces, he is hit and cut as one)
	if (!G_FourArmsModel(ent) && (!Q_stricmp("md_grie_egg", ent->NPC_type)
		|| !Q_stricmp("md_grie2_egg", ent->NPC_type)
		|| !Q_stricmp("md_grie3_egg", ent->NPC_type)
		|| !Q_stricmp("md_grie4_egg", ent->NPC_type)
		|| !Q_stricmp("md_grievous", ent->NPC_type)
		|| !Q_stricmp("md_grievous4", ent->NPC_type)
		|| !Q_stricmp("md_grievous_robed", ent->NPC_type)
		|| !Q_stricmp("md_dro_am", ent->NPC_type)))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
#else
	if (!point)
	{
		return qfalse;
	}

	if (ent->client
		&& (ent->client->NPC_class == CLASS_R2D2
			|| ent->client->NPC_class == CLASS_R5D2
			|| ent->client->NPC_class == CLASS_GONK
			|| ent->client->NPC_class == CLASS_MOUSE
			|| ent->client->NPC_class == CLASS_SEEKER
			|| ent->client->NPC_class == CLASS_INTERROGATOR
			|| ent->client->NPC_class == CLASS_SENTRY
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_SBD
			|| ent->client->NPC_class == CLASS_DROIDEKA))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
	}

	if (BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		//humanoid
		hand_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_hand");
		hand_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*r_hand");
		knee_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*hips_l_knee");
		knee_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*hips_r_knee");
		foot_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_leg_foot");
		foot_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*r_leg_foot");
#endif
	}

	if (ent->client && ent->client->NPC_class == CLASS_ATST)
	{
		//FIXME: almost impossible to hit these... perhaps we should
		//		check for splashDamage and do radius damage to these parts?
		//		Or, if we ever get bbox G2 traces, that may fix it, too
		if (!Q_stricmp("head_light_blaster_cann", surf_name))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("head_concussion_charger", surf_name))
		{
			*hit_loc = HL_ARM_RT;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK1)
	{
		if (!Q_stricmp("l_arm", surf_name))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("r_arm", surf_name))
		{
			*hit_loc = HL_ARM_RT;
		}
		else if (!Q_stricmp("torso_front", surf_name))
		{
			*hit_loc = HL_CHEST;
		}
		else if (!Q_stricmp("torso_tube1", surf_name))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_tube2", surf_name))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_tube3", surf_name))
		{
			*hit_loc = HL_GENERIC3;
		}
		else if (!Q_stricmp("torso_tube4", surf_name))
		{
			*hit_loc = HL_GENERIC4;
		}
		else if (!Q_stricmp("torso_tube5", surf_name))
		{
			*hit_loc = HL_GENERIC5;
		}
		else if (!Q_stricmp("torso_tube6", surf_name))
		{
			*hit_loc = HL_GENERIC6;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK2)
	{
		if (!Q_stricmp("torso_canister1", surf_name))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_canister2", surf_name))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_canister3", surf_name))
		{
			*hit_loc = HL_GENERIC3;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_GALAKMECH)
	{
		if (!Q_stricmp("torso_antenna", surf_name) || !Q_stricmp("torso_antenna_base", surf_name))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_shield", surf_name))
		{
			*hit_loc = HL_GENERIC2;
		}
		else
		{
			*hit_loc = HL_CHEST;
		}
		return qfalse;
	}

	//FIXME: check the hit_loc and hitDir against the cap tag for the place
	//where the split will be- if the hit dir is roughly perpendicular to
	//the direction of the cap, then the split is allowed, otherwise we
	//hit it at the wrong angle and should not dismember...
#ifdef SP_GAME
	const int actual_time = cg.time ? cg.time : level.time;
	if (!Q_stricmpn("hips", surf_name, 4))
	{
		//FIXME: test properly for legs
		*hit_loc = HL_WAIST;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t tag_org = {}, angles = {};
#else
	const int actual_time = level.time;
	if (!Q_strncmp("hips", surf_name, 4))
	{
		//FIXME: test properly for legs
		*hit_loc = HL_WAIST;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t tagOrg = { 0 }, angles = { 0 };
#endif

			VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
			if (ent->kneeLBolt >= 0)
			{
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->kneeLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
#else
			if (knee_l_bolt >= 0)
			{
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, knee_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tagOrg);
				if (DistanceSquared(point, tagOrg) < 100)
				{
#endif
					//actually hit the knee
					* hit_loc = HL_LEG_LT;
				}
			}
			if (*hit_loc == HL_WAIST)
			{
#ifdef SP_GAME
				if (ent->kneeRBolt >= 0)
				{
					gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->kneeRBolt,
						&boltMatrix, angles, ent->currentOrigin,
						actual_time, nullptr, ent->s.modelScale);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
					if (DistanceSquared(point, tag_org) < 100)
					{
						//actually hit the knee
						*hit_loc = HL_LEG_RT;
					}
				}
			}
				}
			}
	else if (!Q_stricmpn("torso", surf_name, 5))
	{
#else
				if (knee_r_bolt >= 0)
				{
					trap->G2API_GetBoltMatrix(ent->ghoul2, 0, knee_r_bolt,
						&boltMatrix, angles, ent->r.currentOrigin,
						actual_time, NULL, ent->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tagOrg);
					if (DistanceSquared(point, tagOrg) < 100)
					{
						//actually hit the knee
						*hit_loc = HL_LEG_RT;
					}
				}
	}
		}
	}
	else if (!Q_strncmp("torso", surf_name, 5))
	{
#endif
		if (!ent->client)
		{
			*hit_loc = HL_CHEST;
		}
		else
		{
			vec3_t t_fwd = { 0 }, t_rt = { 0 }, t_up = { 0 }, dir_to_impact = { 0 };
			AngleVectors(ent->client->renderInfo.torsoAngles, t_fwd, t_rt, t_up);

#ifndef SP_GAME
			if (ent->client->renderInfo.boltValidityTime != level.time)
			{
				vec3_t renderAng = { 0 }, place;

				renderAng[0] = 0;
				renderAng[1] = ent->client->ps.viewangles[YAW];
				renderAng[2] = 0;

				G_BodyModelPlace(ent, place);
				UpdateClientRenderBolts(ent, place, renderAng);
			}
#endif

			VectorSubtract(point, ent->client->renderInfo.torsoPoint, dir_to_impact);
			const float front_side = DotProduct(t_fwd, dir_to_impact);
			const float right_side = DotProduct(t_rt, dir_to_impact);
			const float up_side = DotProduct(t_up, dir_to_impact);
			if (up_side < -10)
			{
				//hit at waist
				*hit_loc = HL_WAIST;
			}
			else
			{
				//hit on upper torso
				if (right_side > 4)
				{
					*hit_loc = HL_ARM_RT;
				}
				else if (right_side < -4)
				{
					*hit_loc = HL_ARM_LT;
				}
				else if (right_side > 2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_RT;
					}
					else
					{
						*hit_loc = HL_BACK_RT;
					}
				}
				else if (right_side < -2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_LT;
					}
					else
					{
						*hit_loc = HL_BACK_LT;
					}
				}
				else if (up_side > -3 && mod == MOD_SABER)
				{
					*hit_loc = HL_HEAD;
				}
				else if (front_side > 0)
				{
					*hit_loc = HL_CHEST;
				}
				else
				{
					*hit_loc = HL_BACK;
				}
			}
		}
	}
#ifdef SP_GAME
	else if (!Q_stricmpn("head", surf_name, 4))
	{
		*hit_loc = HL_HEAD;
	}
	else if (!Q_stricmpn("r_arm", surf_name, 5))
	{
		*hit_loc = HL_ARM_RT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
#else
	else if (!Q_strncmp("head", surf_name, 4))
	{
		*hit_loc = HL_HEAD;
	}
	else if (!Q_strncmp("r_arm", surf_name, 5))
	{
		*hit_loc = HL_ARM_RT;
		if (ent->client != NULL && ent->ghoul2)
		{
#endif
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
			if (ent->handRBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->handRBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
#else
			if (hand_r_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, hand_r_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
#endif
				SHR_GiveMeVector(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_RT;
				}
			}
			}
		}
#ifdef SP_GAME
	else if (!Q_stricmpn("l_arm", surf_name, 5))
	{
		*hit_loc = HL_ARM_LT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
#else
	else if (!Q_strncmp("l_arm", surf_name, 5))
	{
		*hit_loc = HL_ARM_LT;
		if (ent->client != NULL && ent->ghoul2)
		{
#endif
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
			if (ent->handLBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->handLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
#else
			if (hand_l_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, hand_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
#endif
				SHR_GiveMeVector(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_LT;
				}
			}
			}
		}
#ifdef SP_GAME
	else if (!Q_stricmpn("r_leg", surf_name, 5))
	{
		*hit_loc = HL_LEG_RT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
#else
	else if (!Q_strncmp("r_leg", surf_name, 5))
	{
		*hit_loc = HL_LEG_RT;
		if (ent->client != NULL && ent->ghoul2)
		{
#endif
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
			if (ent->footRBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->footRBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
#else
			if (foot_r_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, foot_r_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
#endif
				SHR_GiveMeVector(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_RT;
				}
			}
			}
		}
#ifdef SP_GAME
	else if (!Q_stricmpn("l_leg", surf_name, 5))
	{
		*hit_loc = HL_LEG_LT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
#else
	else if (!Q_strncmp("l_leg", surf_name, 5))
	{
		*hit_loc = HL_LEG_LT;
		if (ent->client != NULL && ent->ghoul2)
		{
#endif
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
			if (ent->footLBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->footLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
#else
			if (foot_l_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, foot_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
#endif
				SHR_GiveMeVector(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_LT;
				}
			}
			}
		}
#ifdef SP_GAME
	else if (mod == MOD_SABER && WP_SaberWearHiltHit(ent, surf_name, saber_type))
	{
		//saber hit on a breakable staff's hilt: it wears down (wp_saberblocking.cpp)
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_stricmpn("r_hand", surf_name, 6) || !Q_stricmpn("w_", surf_name, 2))
	{
		//right hand or weapon
		//FIXME: if hit weapon, chance of breaking saber (if sabers.cfg entry shows it as breakable)
		//			if breaks, remove saber and replace with the 2 replacement sabers (preserve color, length, etc.)
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_stricmpn("l_hand", surf_name, 6))
	{
		*hit_loc = HL_HAND_LT;
	}
	else if (ent->client && ent->client->ps.powerups[PW_GALAK_SHIELD] && !Q_stricmp("force_shield", surf_name))
	{
		*hit_loc = HL_GENERIC2;
	}
#ifdef _DEBUG
	else
	{
	}
#endif //_DEBUG

	if (g_saberRealisticCombat->integer > 1
		|| debug_subdivision->integer)
	{
		dismember = qtrue;
	}
	else if (ent->client &&
		(ent->client->NPC_class == CLASS_PROTOCOL ||
			ent->client->NPC_class == CLASS_ASSASSIN_DROID ||
			ent->client->NPC_class == CLASS_DROIDEKA ||
			ent->client->NPC_class == CLASS_SABER_DROID))
	{
		dismember = qtrue;
	}
	else if (debug_subdivision->integer || ent->client && !ent->client->dismembered) // SJE: client can be NULL here
	{
		if (dir && (dir[0] || dir[1] || dir[2]) &&
			blade_dir && (blade_dir[0] || blade_dir[1] || blade_dir[2]))
		{
			//we care about direction (presumably for dismemberment)
			if (g_dismemberProbabilities->value <= 0.0f || G_Dismemberable(ent, *hit_loc))
			{
#else
	else if (!Q_strncmp("r_hand", surf_name, 6) || !Q_strncmp("w_", surf_name, 2))
	{
		//right hand or weapon
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_strncmp("l_hand", surf_name, 6))
	{
		*hit_loc = HL_HAND_LT;
	}
	//added force_shield as a hit area
	else if (ent->flags & FL_SHIELDED && !Q_stricmp("force_shield", surf_name))
	{
		*hit_loc = HL_GENERIC2;
	}

	if (g_dismember.integer == 100)
	{
		//full probability...
		if (ent->client && ent->client->NPC_class == CLASS_PROTOCOL)
		{
			dismember = qtrue;
		}
		else if (ent->client && ent->client->NPC_class == CLASS_ASSASSIN_DROID)
		{
			dismember = qtrue;
		}
		else if (ent->client && ent->client->NPC_class == CLASS_SABER_DROID)
		{
			dismember = qtrue;
		}
		else if (dir && (dir[0] || dir[1] || dir[2]) &&
			blade_dir && (blade_dir[0] || blade_dir[1] || blade_dir[2]))
		{
			//we care about direction (presumably for dismemberment)
			if (1) //Fix me?
			{
#endif
				//the probability let us continue
				const char* tag_name = NULL;
				float aoa = 0.5f;
				//dir must be roughly perpendicular to the hit_loc's cap bolt
				switch (*hit_loc)
				{
				case HL_LEG_RT:
					tag_name = "*hips_cap_r_leg";
					break;
				case HL_LEG_LT:
					tag_name = "*hips_cap_l_leg";
					break;
				case HL_WAIST:
					tag_name = "*hips_cap_torso";
					aoa = 0.25f;
					break;
				case HL_CHEST_RT:
				case HL_ARM_RT:
				case HL_BACK_LT:
					tag_name = "*torso_cap_r_arm";
					break;
				case HL_CHEST_LT:
				case HL_ARM_LT:
				case HL_BACK_RT:
					tag_name = "*torso_cap_l_arm";
					break;
				case HL_HAND_RT:
					tag_name = "*r_arm_cap_r_hand";
					break;
				case HL_HAND_LT:
					tag_name = "*l_arm_cap_l_hand";
					break;
				case HL_HEAD:
					tag_name = "*torso_cap_head";
					aoa = 0.25f;
					break;
				case HL_CHEST:
				case HL_BACK:
				case HL_FOOT_RT:
				case HL_FOOT_LT:
				default:
					//no dismemberment possible with these, so no checks needed
					break;
				}
				if (tag_name)
				{
					const int tag_bolt = SHR_AddBolt(ent, tag_name);
					if (tag_bolt != -1)
					{
						mdxaBone_t boltMatrix = { 0 };
						vec3_t tag_org = { 0 }, tag_dir = { 0 }, angles = { 0 };
						VectorSet(angles, 0, ent->SHR_currentAngles[YAW], 0);
#ifdef SP_GAME
						gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, tag_bolt,
							&boltMatrix, angles, ent->currentOrigin,
							actual_time, nullptr, ent->s.modelScale);
#else
						trap->G2API_GetBoltMatrix(ent->ghoul2, 0, tag_bolt,
							&boltMatrix, angles, ent->r.currentOrigin,
							actual_time, NULL, ent->modelScale);
#endif
						SHR_GiveMeVector(boltMatrix, ORIGIN, tag_org);
						SHR_GiveMeVector(boltMatrix, NEGATIVE_Y, tag_dir);
						if (DistanceSquared(point, tag_org) < 256)
						{
							//hit close
							float dot = DotProduct(dir, tag_dir);
							if (dot < aoa && dot > -aoa)
							{
								//hit roughly perpendicular
								dot = DotProduct(blade_dir, tag_dir);
								if (dot < aoa && dot > -aoa)
								{
									//blade was roughly perpendicular
									dismember = qtrue;
								}
							}
						}
					}
				}
			}
#ifdef SP_GAME
		}
	}
	return dismember;
			}

static int G_GetHitLocation(const gentity_t * target, const vec3_t ppoint)
{
#else
}
		else
		{
			//hmm, no direction supplied.
			dismember = qtrue;
		}
		}
	return dismember;
	}

int G_GetHitLocation(const gentity_t * target, vec3_t ppoint)
{
#endif
	vec3_t point = { 0 }, point_dir = { 0 };
	vec3_t forward = { 0 }, right = { 0 }, up = { 0 };
	vec3_t tangles = { 0 }, tcenter = { 0 };
#ifdef SP_GAME
	int vertical = 0;
	int Forward = 0;
	int lateral = 0;
#else
	int vertical = 0, Forward = 0, lateral = 0;
#endif

	//get target forward, right and up
	if (target->client)
	{
		//ignore player's pitch and roll
		VectorSet(tangles, 0, target->SHR_currentAngles[YAW], 0);
	}

	AngleVectors(tangles, forward, right, up);

	//get center of target
	VectorAdd(target->SHR_absmin, target->SHR_absmax, tcenter);
	VectorScale(tcenter, 0.5, tcenter);

	//get impact point
	if (ppoint && !VectorCompare(ppoint, vec3_origin))
	{
		VectorCopy(ppoint, point);
	}
	else
	{
		return HL_NONE;
	}

	/*
	//get impact dir
		if(pdir && !VectorCompare(pdir, vec3_origin))
		{
			VectorCopy(pdir, dir);
		}
		else
		{
			return;
		}

	//put point at controlled distance from center
		VectorSubtract(point, tcenter, tempvec);
		tempvec[2] = 0;
		hdist = VectorLength(tempvec);

		VectorMA(point, hdist - tradius, dir, point);
		//now a point on the surface of a cylinder with a radius of tradius
	*/
	VectorSubtract(point, tcenter, point_dir);
	VectorNormalize(point_dir);

	//Get bottom to top (Vertical) position index
	const float udot = DotProduct(up, point_dir);
#ifdef SP_GAME
	if (udot > .800)
		vertical = 4;
	else if (udot > .400)
		vertical = 3;
	else if (udot > -.333)
		vertical = 2;
	else if (udot > -.666)
		vertical = 1;
	else
		vertical = 0;
#else
	if (udot > .800)
	{
		vertical = 4;
	}
	else if (udot > .400)
	{
		vertical = 3;
	}
	else if (udot > -.333)
	{
		vertical = 2;
	}
	else if (udot > -.666)
	{
		vertical = 1;
	}
	else
	{
		vertical = 0;
	}
#endif

	//Get back to front (Forward) position index
	const float fdot = DotProduct(forward, point_dir);
#ifdef SP_GAME
	if (fdot > .666)
		Forward = 4;
	else if (fdot > .333)
		Forward = 3;
	else if (fdot > -.333)
		Forward = 2;
	else if (fdot > -.666)
		Forward = 1;
	else
		Forward = 0;
#else
	if (fdot > .666)
	{
		Forward = 4;
	}
	else if (fdot > .333)
	{
		Forward = 3;
	}
	else if (fdot > -.333)
	{
		Forward = 2;
	}
	else if (fdot > -.666)
	{
		Forward = 1;
	}
	else
	{
		Forward = 0;
	}
#endif

	//Get left to right (Lateral) position index
	const float rdot = DotProduct(right, point_dir);
#ifdef SP_GAME
	if (rdot > .666)
		lateral = 4;
	else if (rdot > .333)
		lateral = 3;
	else if (rdot > -.333)
		lateral = 2;
	else if (rdot > -.666)
		lateral = 1;
	else
		lateral = 0;
#else
	if (rdot > .666)
	{
		lateral = 4;
	}
	else if (rdot > .333)
	{
		lateral = 3;
	}
	else if (rdot > -.333)
	{
		lateral = 2;
	}
	else if (rdot > -.666)
	{
		lateral = 1;
	}
	else
	{
		lateral = 0;
	}
#endif

	const int hit_loc = vertical * 25 + Forward * 5 + lateral;

	if (hit_loc <= 10)
	{
		//feet
		if (rdot > 0)
		{
			return HL_FOOT_RT;
		}
		return HL_FOOT_LT;
	}
	if (hit_loc <= 50)
	{
		//legs
		if (rdot > 0)
		{
			return HL_LEG_RT;
		}
		return HL_LEG_LT;
	}
	if (hit_loc == 56 || hit_loc == 60 || hit_loc == 61 || hit_loc == 65 || hit_loc == 66 || hit_loc == 70)
	{
		//hands
		if (rdot > 0)
		{
			return HL_HAND_RT;
		}
		return HL_HAND_LT;
	}
	if (hit_loc == 83 || hit_loc == 87 || hit_loc == 88 || hit_loc == 92 || hit_loc == 93 || hit_loc == 97)
	{
		//arms
		if (rdot > 0)
		{
			return HL_ARM_RT;
		}
		return HL_ARM_LT;
	}
	if (hit_loc >= 107 && hit_loc <= 109 ||
		hit_loc >= 112 && hit_loc <= 114 ||
		hit_loc >= 117 && hit_loc <= 119)
	{
		//head
		return HL_HEAD;
	}
	if (udot < 0.3)
	{
		return HL_WAIST;
	}
	if (fdot < 0)
	{
		if (rdot > 0.4)
		{
			return HL_BACK_RT;
		}
		if (rdot < -0.4)
		{
			return HL_BACK_LT;
		}
#ifdef SP_GAME
		return HL_BACK;
	}
	if (rdot > 0.3)
	{
		return HL_CHEST_RT;
	}
	if (rdot < -0.3)
	{
		return HL_CHEST_LT;
	}
	return HL_CHEST;
}

int G_PickPainAnim(const gentity_t * self, const vec3_t point, int hit_loc = HL_NONE)
{
#else
		if (fdot < 0)
		{
			return HL_BACK;
		}
}
	else
	{
		if (rdot > 0.3)
		{
			return HL_CHEST_RT;
		}
		if (rdot < -0.3)
		{
			return HL_CHEST_LT;
		}
		if (fdot < 0)
		{
			return HL_CHEST;
		}
	}
	return HL_NONE;
	}

int G_PickPainAnim(const gentity_t * self, vec3_t point, int hit_loc)
{
#endif
	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point);
	}
	switch (hit_loc)
	{
	case HL_FOOT_RT:
		return BOTH_PAIN12;
	case HL_FOOT_LT:
		return -1;
	case HL_LEG_RT:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN11;
		}
		return BOTH_PAIN13;
	}
	case HL_LEG_LT:
		return BOTH_PAIN14;
	case HL_BACK_RT:
		return BOTH_PAIN7;
	case HL_BACK_LT:
		return Q_irand(BOTH_PAIN15, BOTH_PAIN16);
	case HL_BACK:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN1;
		}
		return BOTH_PAIN5;
	}
	case HL_CHEST_RT:
		return BOTH_PAIN3;
	case HL_CHEST_LT:
		return BOTH_PAIN2;
	case HL_WAIST:
	case HL_CHEST:
#ifndef SP_GAME
	{
#endif
		if (!Q_irand(0, 3))
		{
			return BOTH_PAIN6;
		}
#ifdef SP_GAME
		else if (!Q_irand(0, 2))
		{
			return BOTH_PAIN8;
		}
		else if (!Q_irand(0, 1))
		{
			return BOTH_PAIN17;
		}
		else
		{
			return BOTH_PAIN19;
		}
		break;
#else
		if (!Q_irand(0, 2))
		{
			return BOTH_PAIN8;
		}
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN17;
		}
		return BOTH_PAIN19;
	}
#endif
	case HL_ARM_RT:
	case HL_HAND_RT:
		return BOTH_PAIN9;
	case HL_ARM_LT:
	case HL_HAND_LT:
		return BOTH_PAIN10;
	case HL_HEAD:
		return BOTH_PAIN4;
	default:
		return -1;
	}
}

#ifdef SP_GAME
extern qboolean G_CorpseSeenByPlayer(const gentity_t * ent);

// (the parts as bodies: g_limbbody.h, included further down)
static qboolean LimbBody_Think(gentity_t * ent);
static int LimbBody_LookMs(const gentity_t * ent);
static qboolean LimbBody_Kick(gentity_t * ent, const vec3_t add);
static qboolean LimbBody_Has(const gentity_t * ent);

// DH 2026-11-30: cut-off body parts move like things, not like shrapnel (g_limbPhysics 1; 0 = as before). With the
// shrapnel bounce (G_BounceMissile) a part pushed away at 400 units/s lost three quarters of its speed at the first
// touch of the floor and stopped dead there, every part made the same flat hop, and in the air it only spun about the
// upright axis like a top. Now: a push throws it up and away, its own impact (a small bounce off the surface, friction
// along it), a slide on the floor that friction brakes, and a tumble about all three axes that goes with its speed and
// ends flat on the floor.
const float LIMB_RESTITUTION = 0.3f;        // part of the speed into a surface that comes back off it
const float LIMB_FRICTION = 0.55f;          // friction on a surface (x gravity = what brakes a slide)
const float LIMB_SLIDE_BOUNCE = 60.0f;      // on the floor with less bounce than this left: it slides
const float LIMB_SLIDE_START = 40.0f;       // ... if it is this fast along the floor; else it stops
const float LIMB_SLIDE_STOP = 25.0f;        // units/s under which a slide ends
const float LIMB_SPIN_MAX = 720.0f;         // degrees/s
const float LIMB_FLOP_RATE = 7.0f;          // 1/s: on the floor its pitch and roll go to flat at this rate
const float LIMB_WATER_DRAG = 3.0f;         // 1/s: what water takes of its speed
const float LIMB_WATER_LIFT = 0.8f;         // part of gravity the water carries (it sinks slowly)
// (whether a part slides is kept in its bounceCount: unused for a "limb" entity, and saved with it)

static cvar_t* G_LimbPhysicsCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbPhysics", "1", CVAR_ARCHIVE);
	}
	return cv;
}
#else
// SP's player_die (d_slowmodeath): the player's death, or his saber kill of a saber holder (or a wampa)
static void G_DeathSlowMotion(const gentity_t * self, gentity_t * attacker, const int means_of_death,
	const qboolean holding_saber)
{
	if (!d_slowmodeath.integer || !self->client)
	{
		return;
	}
	if (G_SlowMoPlayer(self))
	{
		if (means_of_death == MOD_FALLING && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			G_StartMatrixEffect(self, MEF_NO_VERTBOB | MEF_HIT_GROUND_STOP | MEF_MULTI_SPIN, 10000, 0.25f, 0);
		}
		else if (means_of_death != MOD_CRUSH)
		{
			G_StartMatrixEffect(self, 0, 1000, 0.0f, 0);
		}
		return;
	}
	if (!G_SlowMoPlayer(attacker) || means_of_death != MOD_SABER || attacker->client->ps.weapon != WP_SABER
		|| attacker->client->ps.saberInFlight)
	{
		return;
	}
	const qboolean last_in_group = !G_JediInRoom(attacker->r.currentOrigin);
	qboolean start;

	if (d_slowmodeath.integer < 4)
	{
		start = (holding_saber || self->client->NPC_class == CLASS_WAMPA)
			&& (d_slowmodeath.integer > 2 || last_in_group) ? qtrue : qfalse;
	}
	else
	{
		start = d_slowmodeath.integer > 4 || last_in_group || holding_saber || self->client->NPC_class == CLASS_WAMPA
			? qtrue : qfalse;
	}
	if (start)
	{
		if (BG_UnstyleAnim(attacker->client->ps.torsoAnim) == BOTH_A6_SABERPROTECT
			|| attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV)
		{
			G_StartMatrixEffect(self, MEF_NO_RANGEVAR | MEF_NO_VERTBOB, 1000, 0.0f, 0);
		}
		else
		{
			G_StartMatrixEffect(self, 0, 1000, 0.0f, 0);
		}
	}
}

extern void G_SpeechEvent(const gentity_t * self, int event);

// g_missionSPShield (DH 2026-12-10): in this game shields stop damage as in SP - at half shield or less 40 % of a hit
// (SP's ARMOR_PROTECTION, code/game/bg_public.h) in place of MP's half. A mission (GT_SINGLE_PLAYER) with 1, any game
// with 2, never with 0. For every character, as SP's CheckArmor.
#define SP_ARMOR_PROTECTION 0.40

static qboolean G_SPShieldRule(void)
{
	return g_missionSPShield.integer > 0 && (g_missionSPShield.integer >= 2 || level.gametype == GT_SINGLE_PLAYER);
}

/*
===================================
rww - beginning of the majority of the dismemberment and location based damage code.
===================================
*/
char* hitLocName[HL_MAX] =
{
	"none", //HL_NONE = 0,
	"right foot", //HL_FOOT_RT,
	"left foot", //HL_FOOT_LT,
	"right leg", //HL_LEG_RT,
	"left leg", //HL_LEG_LT,
	"waist", //HL_WAIST,
	"back right shoulder", //HL_BACK_RT,
	"back left shoulder", //HL_BACK_LT,
	"back", //HL_BACK,
	"front right shouler", //HL_CHEST_RT,
	"front left shoulder", //HL_CHEST_LT,
	"chest", //HL_CHEST,
	"right arm", //HL_ARM_RT,
	"left arm", //HL_ARM_LT,
	"right hand", //HL_HAND_RT,
	"left hand", //HL_HAND_LT,
	"head", //HL_HEAD
	"generic1", //HL_GENERIC1,
	"generic2", //HL_GENERIC2,
	"generic3", //HL_GENERIC3,
	"generic4", //HL_GENERIC4,
	"generic5", //HL_GENERIC5,
	"generic6" //HL_GENERIC6
};

static void G_GetDismemberLoc(const gentity_t * self, vec3_t bolt_point, const int limb_type)
{
	//Just get the general area without using server-side ghoul2
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 };

	AngleVectors(self->r.currentAngles, fwd, right, up);

	VectorCopy(self->r.currentOrigin, bolt_point);

	switch (limb_type)
	{
	case G2_MODELPART_HEAD:
		bolt_point[0] += up[0] * 24;
		bolt_point[1] += up[1] * 24;
		bolt_point[2] += up[2] * 24;
		break;
	case G2_MODELPART_WAIST:
		bolt_point[0] += up[0] * 4;
		bolt_point[1] += up[1] * 4;
		bolt_point[2] += up[2] * 4;
		break;
	case G2_MODELPART_LARM:
		bolt_point[0] += up[0] * 18;
		bolt_point[1] += up[1] * 18;
		bolt_point[2] += up[2] * 18;

		bolt_point[0] -= right[0] * 10;
		bolt_point[1] -= right[1] * 10;
		bolt_point[2] -= right[2] * 10;
		break;
	case G2_MODELPART_RARM:
		bolt_point[0] += up[0] * 18;
		bolt_point[1] += up[1] * 18;
		bolt_point[2] += up[2] * 18;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	case G2_MODELPART_RHAND:
		bolt_point[0] += up[0] * 8;
		bolt_point[1] += up[1] * 8;
		bolt_point[2] += up[2] * 8;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	case G2_MODELPART_LLEG:
		bolt_point[0] -= up[0] * 4;
		bolt_point[1] -= up[1] * 4;
		bolt_point[2] -= up[2] * 4;

		bolt_point[0] -= right[0] * 10;
		bolt_point[1] -= right[1] * 10;
		bolt_point[2] -= right[2] * 10;
		break;
	case G2_MODELPART_RLEG:
		bolt_point[0] -= up[0] * 4;
		bolt_point[1] -= up[1] * 4;
		bolt_point[2] -= up[2] * 4;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	default:
		break;
	}
}

// where the server's traces have the body (one that hangs in a grip: not at ps.origin, g_ragphys.c)
static void G_BodyModelPlace(const gentity_t * ent, vec3_t place)
{
	if (!G_JoltRagLedPlace(ent, place))
	{
		VectorCopy(ent->client->ps.origin, place);
	}
}

void G_GetDismemberBolt(gentity_t * self, vec3_t bolt_point, const int limbType) // (also g_ICARUScb.c)
{
	vec3_t properOrigin = { 0 }, properAngles = { 0 }, add_vel = { 0 };
	mdxaBone_t boltMatrix = { 0 };
	float f_v_speed = 0;
	const char* rotate_bone = NULL;

	switch (limbType)
	{
	case G2_MODELPART_HEAD:
		rotate_bone = "cranium";
		break;
	case G2_MODELPART_WAIST:
		if (BG_AnimSetIsHumanoidLike(self->localAnimIndex))
		{
			//humanoid
			rotate_bone = "thoracic";
		}
		else
		{
			rotate_bone = "pelvis";
		}
		break;
	case G2_MODELPART_LARM:
		rotate_bone = "lradius";
		break;
	case G2_MODELPART_RARM:
		rotate_bone = "rradius";
		break;
	case G2_MODELPART_RHAND:
		rotate_bone = "rhand";
		break;
	case G2_MODELPART_LHAND:
		rotate_bone = "lhand";
		break;
	case G2_MODELPART_LLEG:
		rotate_bone = "ltibia";
		break;
	case G2_MODELPART_RLEG:
		rotate_bone = "rtibia";
		break;
	default:
		rotate_bone = "rtibia";
		break;
	}

	const int use_bolt = trap->G2API_AddBolt(self->ghoul2, 0, rotate_bone);

	G_BodyModelPlace(self, properOrigin);
	VectorCopy(self->client->ps.viewangles, properAngles);

	//try to predict the origin based on velocity so it's more like what the client is seeing
	VectorCopy(self->client->ps.velocity, add_vel);
	VectorNormalize(add_vel);

	if (self->client->ps.velocity[0] < 0)
	{
		f_v_speed += -self->client->ps.velocity[0];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[0];
	}
	if (self->client->ps.velocity[1] < 0)
	{
		f_v_speed += -self->client->ps.velocity[1];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[1];
	}
	if (self->client->ps.velocity[2] < 0)
	{
		f_v_speed += -self->client->ps.velocity[2];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[2];
	}

	f_v_speed *= G_JoltRagLed(self) ? 0.0f : 0.08f; // (a body that hangs in a grip is where it is)

	properOrigin[0] += add_vel[0] * f_v_speed;
	properOrigin[1] += add_vel[1] * f_v_speed;
	properOrigin[2] += add_vel[2] * f_v_speed;

	properAngles[0] = 0;
	properAngles[1] = self->client->ps.viewangles[YAW];
	properAngles[2] = 0;

	trap->G2API_GetBoltMatrix(self->ghoul2, 0, use_bolt, &boltMatrix, properAngles, properOrigin, level.time, NULL,
		self->modelScale);

	bolt_point[0] = boltMatrix.matrix[0][3];
	bolt_point[1] = boltMatrix.matrix[1][3];
	bolt_point[2] = boltMatrix.matrix[2][3];

	trap->G2API_GetBoltMatrix(self->ghoul2, 1, 0, &boltMatrix, properAngles, properOrigin, level.time, NULL,
		self->modelScale);

	if (self->client && limbType == G2_MODELPART_RHAND)
	{
		//Make some saber hit sparks over the severed wrist area
		vec3_t boltAngles = { 0 };

		boltAngles[0] = -boltMatrix.matrix[0][1];
		boltAngles[1] = -boltMatrix.matrix[1][1];
		boltAngles[2] = -boltMatrix.matrix[2][1];

		gentity_t* te = G_TempEntity(bolt_point, EV_SABER_BODY_HIT);
		te->s.otherEntityNum = self->s.number;
		te->s.otherentityNum2 = ENTITYNUM_NONE;
		te->s.weapon = 0; //saberNum
		te->s.legsAnim = 0; //bladeNum

		VectorCopy(bolt_point, te->s.origin);
		VectorCopy(boltAngles, te->s.angles);

		if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
		{
			//don't let it play with no direction
			te->s.angles[1] = 1;
		}

		te->s.eventParm = 16; //lots of sparks
	}
}

static void LimbTouch(gentity_t * self, gentity_t * other, trace_t * trace)
{}

// DH 2026-11-30 (g_limbPhysics, as in single player): a cut-off part lands, slides and comes to lie like a thing.
// ExPhys made it fall as through oil (its speed went down by a tenth every step, in the air too) and come back off
// the floor with MORE than it came in with (bounce 1.2 .. 1.4). Here epVelocity is the part's speed in units/s
// (genericValue6: taken over from ExPhys' units - per tenth of a second, at 20 steps a second), the map's gravity pulls
// it, off a surface it comes back with a third, friction takes as much of its speed along the surface as it hits it
// hard, on the floor it slides (genericValue8) and is braked, slow it lies (genericValue7 = when its ground is looked
// at next).
#define LIMB_MP_RESTITUTION 0.3f
#define LIMB_MP_FRICTION 0.55f
#define LIMB_MP_STEP 0.05f
// DH 2026-12-03 (as single player g_combat.cpp LimbSpin / LimbFlop / LimbWater / LimbStuck / LimbGround): a part tumbles
// about all three axes as it flies, flops flat as it slides, turns flat where it comes to lie, is slowed and carried by
// water, rides lifts, does not hop for ever between two steep faces and goes when it falls out of the world.
// (genericValue9 = when it is looked at for "gets nowhere" next, pos3 = where it was then; genericValue10 = when it last
// touched something or was set going; waterlevel = in water; attackDebounceTime = its next sight event)
#define LIMB_MP_SPIN_MAX 720.0f
#define LIMB_MP_FLOP_RATE 7.0f
#define LIMB_MP_WATER_DRAG 3.0f
#define LIMB_MP_WATER_LIFT 0.8f

// a trunk piece is heavy: a classic waist cut or a saber slice piece of the trunk (its box is 6)
static qboolean G_LimbHeavyMP(const gentity_t * ent)
{
	return ent->s.modelGhoul2 == G2_MODELPART_WAIST || (ent->s.modelGhoul2 == G2_MODELPART_SLICE && ent->r.maxs[0] >= 6.0f)
		? qtrue : qfalse;
}
#endif

// the spin from here on: 'keep' of what it has, and a new part that goes with 'speed' (pitch most: end over end)
static void LimbSpin(gentity_t * ent, const float keep, const float speed)
{
#ifndef SP_GAME
	static const float part[3] = { 0.9f, 0.35f, 0.6f };
	int i;
#endif
	EvaluateTrajectory(&ent->s.apos, level.time, ent->SHR_currentAngles);
#ifdef SP_GAME
	const float part[3] = { 0.9f, 0.35f, 0.6f };
#endif
	for (int i = 0; i < 3; i++)
	{
		float rate = (ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[i] * keep : 0.0f) + Q_flrand(-1.0f, 1.0f) * speed * part[i];
#ifdef SP_GAME
		if (rate > LIMB_SPIN_MAX)
		{
			rate = LIMB_SPIN_MAX;
		}
		else if (rate < -LIMB_SPIN_MAX)
		{
			rate = -LIMB_SPIN_MAX;
#else
		if (rate > LIMB_MP_SPIN_MAX)
		{
			rate = LIMB_MP_SPIN_MAX;
		}
		else if (rate < -LIMB_MP_SPIN_MAX)
		{
			rate = -LIMB_MP_SPIN_MAX;
#endif
		}
		ent->s.apos.trDelta[i] = rate;
		}
	VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
	}

#ifdef SP_GAME
// A saber slice piece (count -1) is the body's own model with the other side cut away: pitch 0 and roll 0 is UPRIGHT,
// as he stood - with the rule for limbs (roll to 0 or 180, any pitch) a cut-off upper body stood on the floor like a
// bust, and slid on upright when it was pushed. It LIES when its pitch or its roll is 90 degrees either way: the
// one of the two that is nearer goes there, the other stays as it is.
static void LimbLieAngles(const vec3_t ang, vec3_t lie)
{
#else
// the pose a part comes to lie in. A saber slice piece is the body's own model, pitch 0 and roll 0 is UPRIGHT: it lies
// when its pitch or its roll is 90 either way (the nearer of the two goes there). A head lies at any pitch and roll
// (single player: limb_pitch_base / limb_roll_base -1); any other limb flat: pitch and roll 0 or 180.
static void LimbLieAngles(const gentity_t * ent, const vec3_t ang, vec3_t lie)
{
	VectorCopy(ang, lie);
	if (ent->s.modelGhoul2 == G2_MODELPART_SLICE)
	{
#endif
		const float pitch = AngleNormalize180(ang[0]), roll = AngleNormalize180(ang[2]);
#ifdef SP_GAME
		VectorCopy(ang, lie);
#endif
		if (fabsf(90.0f - fabsf(pitch)) <= fabsf(90.0f - fabsf(roll)))
		{
			lie[0] = pitch < 0.0f ? -90.0f : 90.0f;
		}
		else
		{
			lie[2] = roll < 0.0f ? -90.0f : 90.0f;
		}
#ifndef SP_GAME
		return;
	}
	if (ent->s.modelGhoul2 == G2_MODELPART_HEAD)
	{
		return;
	}
	lie[0] = ang[0] > 90.0f || ang[0] < -90.0f ? 180.0f : 0.0f;
	lie[2] = ang[2] > 90.0f || ang[2] < -90.0f ? 180.0f : 0.0f;
#endif
}

#ifdef SP_GAME
// on the floor it flops: its pitch and roll go to the pose it will lie in (quickly at first, then slower) - a slice
// piece to lying, a limb to the flat pose LimbThink turns a stopped limb to; 'yaw_keep' of its turn about the upright
// axis stays
static void LimbFlop(gentity_t * ent, const float yaw_keep)
{
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
#else
// on the floor it flops: pitch and roll go to the pose it will lie in; 'yaw_keep' of its turn about the upright axis stays
static void G_LimbFlopMP(gentity_t * ent, const float yaw_keep)
{
#endif
	const float yaw_rate = ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[1] * yaw_keep : 0.0f;
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	vec3_t flat = { 0 };
	int i;
	EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
	for (i = 0; i < 3; i++)
	{
#endif
		ent->SHR_currentAngles[i] = AngleNormalize180(ent->SHR_currentAngles[i]);
	}
#ifdef SP_GAME
	VectorClear(ent->s.apos.trDelta);
#else
	LimbLieAngles(ent, ent->r.currentAngles, flat);
	ent->s.apos.trDelta[0] = AngleNormalize180(flat[0] - ent->r.currentAngles[0]) * LIMB_MP_FLOP_RATE;
#endif
	ent->s.apos.trDelta[1] = yaw_rate;
#ifdef SP_GAME
	if (ent->count == -1)
	{
		vec3_t lie = {};
		LimbLieAngles(ent->currentAngles, lie);
		ent->s.apos.trDelta[0] = AngleNormalize180(lie[0] - ent->currentAngles[0]) * LIMB_FLOP_RATE;
		ent->s.apos.trDelta[2] = AngleNormalize180(lie[2] - ent->currentAngles[2]) * LIMB_FLOP_RATE;
#else
	ent->s.apos.trDelta[2] = AngleNormalize180(flat[2] - ent->r.currentAngles[2]) * LIMB_MP_FLOP_RATE;
#endif
	VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
#ifdef SP_GAME
	return;
	}
if (ent->s.angles2[0] != -1
	&& !(ent->owner && ent->owner->client && ent->owner->client->NPC_class == CLASS_PROTOCOL && ent->count == BOTH_DISMEMBER_TORSO1))
{
	const float flat = ent->currentAngles[0] > 90.0f || ent->currentAngles[0] < -90.0f ? 180.0f : 0.0f;
	ent->s.apos.trDelta[0] = AngleNormalize180(flat - ent->currentAngles[0]) * LIMB_FLOP_RATE;
}
if (ent->s.angles2[2] != -1)
{
	const float flat = ent->currentAngles[2] > 90.0f || ent->currentAngles[2] < -90.0f ? 180.0f : 0.0f;
	ent->s.apos.trDelta[2] = AngleNormalize180(flat - ent->currentAngles[2]) * LIMB_FLOP_RATE;
}
VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
ent->s.apos.trTime = level.time;
ent->s.apos.trType = TR_LINEAR;
	}

	// a part is about to be given a new spin: it starts from the pose it has NOW. (A push sets the start time and the rate
	// of its turn but not the base: a part that had turned flat where it lay jumped back to the pose it had landed in.)
	void G_LimbAngles(gentity_t * limb)
	{
		if (!limb || !limb->classname || Q_stricmp("limb", limb->classname) != 0 || !G_LimbPhysicsCvar()->integer)
		{
			return;
		}
		EvaluateTrajectory(&limb->s.apos, level.time, limb->currentAngles);
		VectorCopy(limb->currentAngles, limb->s.apos.trBase);
	}

	// a part has just been given its speed: its tumble, and for a Force push or pull (by 'by') its weight and its arc
	void G_LimbTumble(gentity_t * limb, const gentity_t * by)
	{
		if (!limb || !G_LimbPhysicsCvar()->integer)
		{
			return;
		}
		float* v = limb->s.pos.trDelta;
		if (by)
		{
			// a trunk piece is heavy; no two parts fly alike
			const qboolean heavy = limb->maxs[0] >= 6.0f ? qtrue : qfalse;
			VectorScale(v, (heavy ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f), v);
			// thrown up and away (it only skimmed the floor: 100 units/s up at 400 along)
			const float lift = heavy ? Q_flrand(0.2f, 0.35f) : Q_flrand(0.3f, 0.55f);
			float along = sqrtf(v[0] * v[0] + v[1] * v[1]);
			const float gravity = g_gravity->value;
			if (gravity > 0 && along > 1.0f)
			{
				const float to[2] = { by->currentOrigin[0] - limb->currentOrigin[0], by->currentOrigin[1] - limb->currentOrigin[1] };
				const float dist = sqrtf(to[0] * to[0] + to[1] * to[1]);
				if (dist > 1.0f && v[0] * to[0] + v[1] * to[1] > 0.7f * along * dist)
				{
					// a PULL: it comes down at his feet. (A pull is twice as fast as a push - 800 units/s: the part flew
					// past him, as far again and more.) How far it goes at this lift, for 1 unit/s along under 1 unit/s^2
					// of gravity: its arc, the hop of its bounce and its slide (LimbImpact, LimbSlideStep).
					const float hit = LIMB_FRICTION * (1.0f + LIMB_RESTITUTION) * lift;
					const float left1 = 1.0f - hit > 0.0f ? 1.0f - hit : 0.0f;
					const float left2 = left1 - hit * LIMB_RESTITUTION > 0.0f ? left1 - hit * LIMB_RESTITUTION : 0.0f;
					const float reach = 2.0f * lift + left1 * 2.0f * LIMB_RESTITUTION * lift + left2 * left2 / (2.0f * LIMB_FRICTION);
					const float most = sqrtf((dist > 70.0f ? dist - 40.0f : 30.0f) * gravity / reach);
					if (along > most)
					{
						v[0] *= most / along;
						v[1] *= most / along;
						along = most;
					}
					v[2] = along * lift;
				}
				else if (v[2] < along * lift)
				{
					v[2] = along * lift;
				}
			}
		}
		limb->bounceCount = 0;
		limb->pushDebounceTime = 0; // (LimbStuck starts over)
		if (LimbBody_Has(limb))
		{
			return; // a body makes its own tumble as it is set going (g_limbbody.h)
		}
		const float speed = VectorLength(v);
		LimbSpin(limb, 0.0f, speed > 120.0f ? speed : 120.0f);
		if (by && limb->count == -1)
		{
			// a slice piece goes over the way it is thrown, its top first (a piece that stands: pitch is its turn about
			// its own left, roll about its own front) - on top of the chance spin
			const float along = sqrtf(v[0] * v[0] + v[1] * v[1]);
			if (along > 1.0f)
			{
				const float turn = DEG2RAD(vectoyaw(v) - limb->currentAngles[1]);
				const float over = along * 0.6f;
				limb->s.apos.trDelta[0] += over * cosf(turn);
				limb->s.apos.trDelta[2] -= over * sinf(turn);
				for (int i = 0; i < 3; i += 2)
				{
					if (limb->s.apos.trDelta[i] > LIMB_SPIN_MAX)
					{
						limb->s.apos.trDelta[i] = LIMB_SPIN_MAX;
					}
					else if (limb->s.apos.trDelta[i] < -LIMB_SPIN_MAX)
					{
						limb->s.apos.trDelta[i] = -LIMB_SPIN_MAX;
					}
				}
			}
		}
	}

	// --- DH 2026-11-30, stage A: what an impact sounds and looks like (g_limbEffects 1; 0 = silent, no marks) ---
	static cvar_t* G_LimbEffectsCvar()
	{
		static cvar_t* cv = nullptr;
		if (!cv)
		{
			cv = gi.cvar("g_limbEffects", "1", CVAR_ARCHIVE);
		}
		return cv;
	}
#else
}

// it has come to lie: it turns flat, as fast as far it has to turn (90 degrees in half a second, a second at most)
static void G_LimbLayFlatMP(gentity_t * ent)
{
	vec3_t flat = { 0 };
	float most = 0.0f;
	int i, flat_ms = 0;
	EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
	for (i = 0; i < 3; i++)
	{
		ent->r.currentAngles[i] = AngleNormalize180(ent->r.currentAngles[i]);
	}
	LimbLieAngles(ent, ent->r.currentAngles, flat);
	VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	for (i = 0; i < 3; i++)
	{
		ent->s.apos.trDelta[i] = AngleNormalize180(flat[i] - ent->r.currentAngles[i]);
	}
	ent->s.apos.trDelta[1] = 0.0f;
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = 1000;
	ent->s.apos.trType = TR_LINEAR_STOP;
	most = fabsf(ent->s.apos.trDelta[0]) > fabsf(ent->s.apos.trDelta[2]) ? fabsf(ent->s.apos.trDelta[0]) : fabsf(ent->s.apos.trDelta[2]);
	flat_ms = 120 + (int)(most * 4.0f);
	if (flat_ms < 1000)
	{
		VectorScale(ent->s.apos.trDelta, 1000.0f / flat_ms, ent->s.apos.trDelta);
		ent->s.apos.trDuration = flat_ms;
	}
}

static void G_LimbRestMP(gentity_t * ent, const int ground)
{
	VectorClear(ent->epVelocity);
	ent->epGravFactor = 0;
	ent->genericValue8 = 0;
	ent->genericValue7 = level.time + 100;
	ent->genericValue9 = 0;
	ent->s.groundEntityNum = ground;
	G_LimbLayFlatMP(ent);
}

// g_limbbody.c (g_limbBody): a part that moves as a body with its real shape
extern void G_LimbBodyStart(gentity_t * part, gentity_t * body, const char* anchor_bone, int slot, const float* bone_plane);
extern qboolean G_LimbBodyThink(gentity_t * ent, float* hardest_out, vec3_t hit_at, vec3_t hit_normal);
extern qboolean G_LimbBodyGoing(gentity_t * ent);
extern qboolean G_LimbBodyHas(const gentity_t * ent);

// a part has been set going (pushed, pulled, kicked, let go): its tumble starts over, "gets nowhere" is looked at anew
static void G_LimbSetGoingMP(gentity_t * ent)
{
	const float speed = VectorLength(ent->epVelocity);
	ent->genericValue6 = 1; // its speed is in units/s
	ent->genericValue7 = 0;
	ent->genericValue8 = 0;
	ent->genericValue9 = 0;
	ent->genericValue10 = level.time;
	ent->s.groundEntityNum = ENTITYNUM_NONE;
	if (G_LimbBodyGoing(ent))
	{
		return;
	}
	LimbSpin(ent, 0.0f, speed > 120.0f ? speed : 120.0f);
}

// water (lava, slime): a splash where a fast part goes in; 'was' = where it was a step ago
static void G_LimbWaterMP(gentity_t * ent, const vec3_t was)
{
	const qboolean in_water = SHR_PointContents(ent->SHR_currentOrigin, ent->s.number) & MASK_WATER ? qtrue : qfalse;
	if (in_water && !ent->waterlevel && VectorLength(ent->epVelocity) > 100.0f)
	{
		trace_t surface = { 0 };
		trap->Trace(&surface, was, NULL, NULL, ent->r.currentOrigin, ent->s.number, MASK_WATER, qfalse, 0, 0);
		if (surface.fraction < 1.0f && !surface.startsolid)
		{
			vec3_t up = { -90.0f, 0.0f, 0.0f };
			G_PlayEffectID(G_EffectIndex(surface.contents & CONTENTS_LAVA ? "env/lava_splash"
				: surface.contents & CONTENTS_SLIME ? "env/acid_splash" : "env/water_impact"), surface.endpos, up);
		}
	}
	ent->waterlevel = in_water ? 1 : 0;
}

// --- DH 2026-12-03, as single player stage A (g_combat.cpp LimbThud, G_LimbKick, G_LimbBlast, G_LimbSaberSweep,
// G_LimbFeet): what an impact sounds and looks like (g_limbEffects), and what else moves the parts (g_limbPhysics) ---
static void LimbThink(gentity_t * ent);
#endif

// only the living bleed (the classes CG_Limb gives blood to)
static qboolean LimbBleeds(const gentity_t * limb)
{
#ifdef SP_GAME
	if (!limb->owner || !limb->owner->inuse || !limb->owner->client)
	{
		return qfalse;
	}
	switch (limb->owner->client->NPC_class)
	{
#else
	const int num = limb->s.modelIndex >= 0 ? limb->s.modelIndex : limb->s.otherentityNum2;
	const gentity_t* owner = num >= 0 && num < ENTITYNUM_WORLD ? &g_entities[num] : NULL;
	if (!owner || !owner->inuse || !owner->client)
	{
		return qfalse;
	}
	switch (owner->client->NPC_class)
	{
#endif
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qfalse;
	default:
		return qtrue;
	}
	}

// a part comes down hard ('into' = its speed into the surface): a thud, and a blood mark where it hit.
// (useDebounceTime = when this part may thud again: unused for a "limb" entity)
static void LimbThud(gentity_t * ent, const trace_t * trace, const float into)
{
#ifdef SP_GAME
	if (into < 150.0f || level.time < ent->useDebounceTime || !G_LimbEffectsCvar()->integer)
	{
		return;
	}
	ent->useDebounceTime = level.time + 400;
#endif
	static int s_thudTime = 0, s_thudCount = 0; // three at most in 100 ms: a heap of parts is one noise
#ifndef SP_GAME
	const qboolean big = G_LimbHeavyMP(ent);
	if (into < 150.0f || level.time < ent->useDebounceTime || !g_limbEffects.integer)
	{
		return; // a body in motion takes it by itself (g_limbBody)
	}
	ent->useDebounceTime = level.time + 400;
#endif
	if (level.time - s_thudTime > 100 || level.time < s_thudTime)
	{
		s_thudTime = level.time;
		s_thudCount = 0;
	}
	if (s_thudCount++ < 3)
	{
#ifdef SP_GAME
		// (a small part: the light thud sound/effects/body_slam, the team's choice. It was
		// sound/weapons/impacts/flesh_impact - the sound of a shot hitting a body: "why is the cut off bodypart giving off
		// a blaster impact sound when dropped", 2026-12-02)
		G_SoundOnEnt(ent, CHAN_BODY, ent->maxs[0] >= 6.0f
			? va("sound/player/bodyfall_human%d.wav", Q_irand(1, 3))
			: va("sound/effects/body_slam%d.wav", Q_irand(1, 2)));
#else
		G_Sound(ent, CHAN_BODY, G_SoundIndex(big ? va("sound/player/bodyfall_human%d.wav", Q_irand(1, 3))
			: va("sound/effects/body_slam%d.wav", Q_irand(1, 2))));
#endif
	}
	if (trace->plane.normal[2] > -0.5f && LimbBleeds(ent))
	{
#ifdef SP_GAME
		// (the game's own mark shader gfx/effects/bloodsplat; the effects blood/splat_* name images the game does not have)
		CG_ImpactMark(cgi_R_RegisterShader("gfx/effects/bloodsplat"), trace->endpos, trace->plane.normal, Q_flrand(0.0f, 360.0f),
			1.0f, 1.0f, 1.0f, 1.0f, qfalse, ent->maxs[0] >= 6.0f || into > 300.0f ? 9.0f : 5.0f, qfalse);
#else
		vec3_t mark_pos;
		VectorCopy(trace->endpos, mark_pos); // G_TempEntity takes a non-const vec3_t (C4090)
		gentity_t* te = G_TempEntity(mark_pos, EV_LIMB_MARK);
		VectorCopy(trace->plane.normal, te->s.origin2);
		te->s.eventParm = big || into > 300.0f ? 9 : 5;
#endif
	}
}

#ifdef SP_GAME
static void LimbImpact(gentity_t * ent, const trace_t * trace)
{
	if (trace->startsolid || trace->allsolid || DotProduct(trace->plane.normal, trace->plane.normal) < 0.5f)
	{
		// stuck in the world: it stays where it is (the caller turns it flat)
		ent->bounceCount = 0;
		G_SetOrigin(ent, ent->currentOrigin);
		gi.linkentity(ent);
		return;
	}
	vec3_t v = {}, vt = {};
	EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
	const float vn = DotProduct(v, trace->plane.normal);
	VectorMA(v, -vn, trace->plane.normal, vt);
	const float into = vn < 0.0f ? -vn : 0.0f;
	const float bounce = into * LIMB_RESTITUTION;
	LimbThud(ent, trace, into);
	// friction of the impact: it takes as much of the speed along the surface as the part hits it hard
	float along = VectorLength(vt);
	if (along > 0.0f)
	{
		const float left = along - LIMB_FRICTION * (1.0f + LIMB_RESTITUTION) * into;
		VectorScale(vt, left > 0.0f ? left / along : 0.0f, vt);
		along = left > 0.0f ? left : 0.0f;
	}
	VectorAdd(trace->endpos, trace->plane.normal, ent->currentOrigin); // a unit off the surface
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;
	VectorCopy(trace->plane.normal, ent->pos1);
	if (trace->plane.normal[2] > 0.7f && bounce < LIMB_SLIDE_BOUNCE)
	{
		if (along > LIMB_SLIDE_START)
		{
			// it slides on, and flops flat as it goes
			const qboolean bump = ent->bounceCount && into < 40.0f ? qtrue : qfalse;
			VectorCopy(vt, ent->s.pos.trDelta);
			ent->s.pos.trType = TR_LINEAR;
			ent->bounceCount = 1;
			if (!bump)
			{
				// (a slide that only meets the next face of an uneven floor keeps its turn: a new chance spin at every
				// seam made it twitch)
				LimbSpin(ent, 0.5f, along);
			}
			LimbFlop(ent, 1.0f);
		}
		else
		{
			ent->bounceCount = 0;
			G_SetOrigin(ent, ent->currentOrigin); // it lies (the caller turns it flat)
		}
		gi.linkentity(ent);
		return;
	}
	VectorMA(vt, bounce, trace->plane.normal, ent->s.pos.trDelta);
	ent->s.pos.trType = TR_GRAVITY;
	ent->bounceCount = 0;
	LimbSpin(ent, 0.5f, VectorLength(ent->s.pos.trDelta) * 0.6f);
	gi.linkentity(ent);
}

// one think of a part that slides on the floor: friction; qtrue when the slide has just ended (it lies now)
static qboolean LimbSlideStep(gentity_t * ent)
{
	if (!ent->bounceCount)
	{
		return qfalse;
	}
	if (ent->s.pos.trType != TR_LINEAR || !G_LimbPhysicsCvar()->integer)
	{
		ent->bounceCount = 0; // pushed, gripped or thrown meanwhile
		return qfalse;
	}
	trace_t down;
	vec3_t below = {};
	VectorCopy(ent->currentOrigin, below);
	below[2] -= 6.0f;
	gi.trace(&down, ent->currentOrigin, ent->mins, ent->maxs, below, ent->owner ? ent->owner->s.number : ENTITYNUM_NONE,
		ent->clipmask, static_cast<EG2_Collision>(0), 0);
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	const float dt = (level.time - ent->s.pos.trTime) * 0.001f;
	ent->s.pos.trTime = level.time;
	if (down.fraction == 1.0f && !down.startsolid)
	{
		// the floor has ended under it: it falls on with the speed it has
		ent->bounceCount = 0;
		ent->s.pos.trType = TR_GRAVITY;
		return qfalse;
	}
	const float speed = VectorLength(ent->s.pos.trDelta);
	const float step = dt > 0.0f ? dt : 0.05f;
	float slower = speed - LIMB_FRICTION * (g_gravity->value > 100.0f ? g_gravity->value : 100.0f) * step;
	if (ent->waterlevel)
	{
		slower -= LIMB_WATER_DRAG * speed * step; // under water
	}
	if (slower < LIMB_SLIDE_STOP || speed < 1.0f)
	{
		ent->bounceCount = 0;
		G_SetOrigin(ent, ent->currentOrigin);
		gi.linkentity(ent);
		return qtrue;
	}
	VectorScale(ent->s.pos.trDelta, slower / speed, ent->s.pos.trDelta);
	if (!down.startsolid && down.plane.normal[2] > 0.7f)
	{
		// along the floor it lies on (a slope)
		VectorMA(ent->s.pos.trDelta, -DotProduct(ent->s.pos.trDelta, down.plane.normal), down.plane.normal, ent->s.pos.trDelta);
	}
	// it flops flat as it goes, its turn about the upright axis dies down with its speed
	LimbFlop(ent, slower / speed);
	return qfalse;
}

// water (lava, slime): it takes the part's speed and carries most of its weight - it sinks slowly; a splash where a
// fast part goes in. 'was' = where the part was a think ago.
static void LimbWater(gentity_t * ent, const vec3_t was)
{
	const qboolean in_water = SHR_PointContents(ent->SHR_currentOrigin, ent->s.number) & MASK_WATER ? qtrue : qfalse;
	if (in_water && !ent->waterlevel)
	{
		vec3_t v = {};
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
		if (VectorLength(v) > 100.0f)
		{
			trace_t surface;
			gi.trace(&surface, was, vec3_origin, vec3_origin, ent->currentOrigin, ent->s.number, MASK_WATER,
				static_cast<EG2_Collision>(0), 0);
			if (surface.fraction < 1.0f && !surface.startsolid)
			{
				vec3_t axis[3] = { { 0.0f, 0.0f, 1.0f },{ 0.0f, 1.0f, 0.0f },{ 1.0f, 0.0f, 0.0f } };
				G_PlayEffect(surface.contents & CONTENTS_LAVA ? "env/lava_splash" : surface.contents & CONTENTS_SLIME ? "env/acid_splash" : "env/water_impact",
					surface.endpos, axis);
			}
		}
	}
	ent->waterlevel = in_water ? 1 : 0;
	if (!in_water || ent->s.pos.trType != TR_GRAVITY)
	{
		return; // (a slide under water is braked in LimbSlideStep)
	}
	// the fall starts over from here with what the water has done to its speed since the last think
	vec3_t v = {};
	EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
	float dt = (level.time - ent->s.pos.trTime) * 0.001f;
	if (dt > 0.1f || dt <= 0.0f)
	{
		dt = 0.05f;
	}
	VectorScale(v, 1.0f - LIMB_WATER_DRAG * dt, v);
	v[2] += LIMB_WATER_LIFT * g_gravity->value * dt;
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	VectorCopy(v, ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
}

// a moving part that gets nowhere: qtrue when it has just been stopped where it is - it has not come 4 units in half a
// second (wedged between two steep faces, hopping on the spot: it would never lie). And a part that has fallen for
// ten seconds without touching anything is out of the world: it goes.
// (pushDebounceTime = when it is looked at next, pos3 = where it was then: unused for a "limb" entity, saved with it)
static qboolean LimbStuck(gentity_t * ent)
{
	if (ent->s.pos.trType == TR_GRAVITY && !ent->waterlevel && level.time - ent->s.pos.trTime > 10000)
	{
		ent->e_ThinkFunc = thinkF_G_FreeEntity;
		return qfalse;
	}
	if (level.time < ent->pushDebounceTime)
	{
		return qfalse;
	}
	const qboolean stuck = ent->pushDebounceTime && DistanceSquared(ent->currentOrigin, ent->pos3) < 16.0f ? qtrue : qfalse;
	VectorCopy(ent->currentOrigin, ent->pos3);
	ent->pushDebounceTime = level.time + 500;
	if (!stuck)
	{
		return qfalse;
	}
	ent->bounceCount = 0;
	G_SetOrigin(ent, ent->currentOrigin);
	gi.linkentity(ent);
	return qtrue;
}
#endif

// a part that lies: is what it lies on still there? A lift that went down left it hanging in the air, one that came up
// swallowed it, a floor that broke away likewise. qtrue when it has just begun to fall or rides something that moves -
// this think is done then.
static qboolean LimbGround(gentity_t * ent)
{
#ifdef SP_GAME
	if (!G_LimbPhysicsCvar()->integer)
	{
		return qfalse;
	}
	const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
#endif
	trace_t down;
	vec3_t below = { 0 };
	VectorCopy(ent->SHR_currentOrigin, below);
	below[2] -= 4.0f;
#ifdef SP_GAME
	gi.trace(&down, ent->currentOrigin, ent->mins, ent->maxs, below, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&down, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, below, ent->s.number, ent->clipmask, qfalse, 0, 0);
#endif
	if (down.startsolid || down.allsolid)
	{
		// something has moved into it: onto its top, if that is within 48 units (else it is in the world for good)
		trace_t top;
		vec3_t above = { 0 };
		VectorCopy(ent->SHR_currentOrigin, above);
		above[2] += 48.0f;
#ifdef SP_GAME
		gi.trace(&top, above, ent->mins, ent->maxs, ent->currentOrigin, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
		if (top.startsolid || top.allsolid || top.fraction == 1.0f)
		{
			return qfalse;
		}
#else
		trap->Trace(&top, above, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (!top.startsolid && !top.allsolid && top.fraction < 1.0f)
		{
#endif
			top.endpos[2] += 1.0f;
			G_SetOrigin(ent, top.endpos);
			SHR_LinkEntity(ent);
#ifdef SP_GAME
			ent->nextthink = level.time + 50;
#else
		}
#endif
		return qtrue;
	}
	if (down.fraction == 1.0f)
	{
		// nothing under it any more: it falls
#ifdef SP_GAME
		VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_GRAVITY;
		ent->bounceCount = 0;
		ent->pushDebounceTime = 0;
		ent->nextthink = level.time + 50;
		return qtrue;
#else
		VectorClear(ent->epVelocity);
		ent->genericValue6 = 1;
		ent->genericValue7 = 0;
		ent->genericValue9 = 0;
		ent->genericValue10 = level.time;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
		return qfalse;
#endif
	}
	if (down.entityNum < ENTITYNUM_WORLD && g_entities[down.entityNum].inuse && g_entities[down.entityNum].s.pos.trType != TR_STATIONARY)
	{
		// on something that moves (a lift going down): it stays on it
		down.endpos[2] += 1.0f;
		G_SetOrigin(ent, down.endpos);
		SHR_LinkEntity(ent);
#ifdef SP_GAME
		ent->nextthink = level.time + 50;
		return qtrue;
	}
	return qfalse;
#else
}
	ent->s.groundEntityNum = down.entityNum;
	return qtrue;
#endif
}

#ifdef SP_GAME
// (for the cgame: is the parts' own physics on?)
qboolean G_LimbPhysicsOn()
{
	return G_LimbPhysicsCvar()->integer ? qtrue : qfalse;
}

// --- DH 2026-11-30, stage A: what else moves the parts (g_limbPhysics) ---
// a part gets a speed from outside (a blast, a blade, a foot): 'add' goes on top of the speed it has, it wakes if it
// lay. From where it is at this moment - its last think is up to 50 ms old - but not past what is in its way.
void G_LimbKick(gentity_t * limb, const vec3_t add)
{
	if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	if (limb->s.pos.trType == TR_LINEAR && !limb->bounceCount)
	{
		return; // held in the grip
	}
	if (LimbBody_Kick(limb, add))
	{
#else
// a part gets a speed from outside (a blast, a blade, a foot): 'add' goes on top of the speed it has, it wakes if it lay
void G_LimbKickMP(gentity_t * limb, const vec3_t add)
{
	if (!limb || !limb->inuse || limb->client || limb->think != LimbThink || !g_limbPhysics.integer)
	{
#endif
		return; // a body in motion takes it by itself (g_limbBody)
	}
#ifdef SP_GAME
	vec3_t v = {}, now = {};
	VectorCopy(limb->currentOrigin, now);
	if (limb->s.pos.trType != TR_STATIONARY)
	{
		trace_t tr;
		EvaluateTrajectoryDelta(&limb->s.pos, level.time, v);
		EvaluateTrajectory(&limb->s.pos, level.time, now);
		gi.trace(&tr, limb->currentOrigin, limb->mins, limb->maxs, now, limb->owner ? limb->owner->s.number : ENTITYNUM_NONE,
			limb->clipmask, static_cast<EG2_Collision>(0), 0);
		VectorCopy(tr.endpos, now);
	}
	VectorAdd(v, add, v);
	VectorCopy(now, limb->currentOrigin);
	VectorCopy(now, limb->s.pos.trBase);
	VectorCopy(v, limb->s.pos.trDelta);
	limb->s.pos.trTime = level.time;
	limb->s.pos.trType = TR_GRAVITY;
	limb->nextthink = level.time + 50;
	gi.linkentity(limb);
	G_LimbTumble(limb, nullptr);
#else
	if (limb->genericValue2 > level.time)
	{
		return; // held in the grip
	}
	if (!limb->genericValue6)
	{
		VectorScale(limb->epVelocity, 2.0f, limb->epVelocity); // (still in ExPhys' units)
	}
	VectorAdd(limb->epVelocity, add, limb->epVelocity);
	G_LimbSetGoingMP(limb);
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in flight
	}
#endif
}

// an explosion - or a shot that lands next to them - throws the parts within 'radius': away from it and up, less the
// further they are, not through a wall. 'strength' = units/s right at its centre.
void G_LimbBlast(const vec3_t origin, const float radius, const float strength)
{
#ifdef SP_GAME
	if (radius < 8.0f || strength < 40.0f || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	static gentity_t* blast_list[MAX_GENTITIES]; // (static: too big for the stack; nothing in here comes back in)
	vec3_t mins = {}, maxs = {};
#else
	static int blast_list[MAX_GENTITIES]; // (static: too big for the stack; nothing in here comes back in)
	vec3_t mins = { 0 }, maxs = { 0 };
	int i, count;
	if (radius < 8.0f || strength < 40.0f || !g_limbPhysics.integer)
	{
		return;
	}
#endif
	for (int i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}
#ifdef SP_GAME
	const int count = gi.EntitiesInBox(mins, maxs, blast_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = blast_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink)
		{
			continue;
		}
		vec3_t dir = {};
#else
	count = trap->EntitiesInBox(mins, maxs, blast_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[blast_list[i]];
		trace_t tr = { 0 };
		vec3_t dir = { 0 }, add = { 0 };
		float dist = 0.0f, push = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink)
		{
			continue;
		}
#endif
		VectorSubtract(limb->SHR_currentOrigin, origin, dir);
#ifdef SP_GAME
		const float dist = VectorNormalize(dir);
		if (dist >= radius)
		{
			continue;
		}
		trace_t tr;
		gi.trace(&tr, origin, vec3_origin, vec3_origin, limb->currentOrigin, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
#else
		dist = VectorNormalize(dir);
		if (dist >= radius)
		{
			continue;
		}
		trap->Trace(&tr, origin, NULL, NULL, limb->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);
#endif
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			continue; // a wall between
		}
#ifdef SP_GAME
		const float push = strength * (1.0f - dist / radius) * (limb->maxs[0] >= 6.0f ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f);
#else
		push = strength * (1.0f - dist / radius) * (G_LimbHeavyMP(limb) ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f);
#endif
		if (push < 40.0f)
		{
			continue;
		}
		if (dist < 1.0f)
		{
			VectorSet(dir, 0.0f, 0.0f, 1.0f);
		}
		dir[2] += 0.5f; // up and away
		VectorNormalize(dir);
#ifdef SP_GAME
		vec3_t add = {};
		VectorScale(dir, push, add);
		G_LimbKick(limb, add);
#else
		VectorScale(dir, push, add);
		G_LimbKickMP(limb, add);
#endif
	}
	}

#ifdef SP_GAME
// a SWUNG blade throws the parts that lie or slide where it goes through, the way its tip moves. 'tip_old' = where the
// tip was 50 ms ago. Not a piece in flight: the one just cut off has its own way.
// (fly_sound_debounce_time = when a blade or a foot may move this part again: unused for a "limb" entity)
void G_LimbSaberSweep(const gentity_t * owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old)
{
	if (!G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	vec3_t move = {};
#else
// a SWUNG blade throws the parts that lie or slide where it goes through, the way its tip moves ('tip_old' = where the
// tip was 'dt' seconds ago). Not a part in flight: the one just cut off has its own way.
// (fly_sound_debounce_time = when a blade or a foot may move this part again)
void G_LimbSaberSweep(const gentity_t * owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old, const float dt)
{
	static int sweep_list[MAX_GENTITIES];
	vec3_t move = { 0 }, mins = { 0 }, maxs = { 0 }, blade = { 0 };
	float way = 0.0f, blade_sq = 0.0f;
	int i, count;
	if (!g_limbPhysics.integer || dt <= 0.0f)
	{
		return;
	}
#endif
	VectorSubtract(tip, tip_old, move);
	if (owner && owner->client)
	{
#ifdef SP_GAME
		VectorMA(move, -0.05f, owner->client->ps.velocity, move); // against its owner: carried along is not swung
	}
	const float way = VectorLength(move);
	if (way < 12.0f || way > 400.0f)
	{
#else
		VectorMA(move, -dt, owner->client->ps.velocity, move); // against its owner: carried along is not swung
	}
	way = VectorLength(move);
	if (way < 240.0f * dt || way > 8000.0f * dt)
	{
#endif
		return; // slower than 240 units/s; or no old place yet
	}
#ifdef SP_GAME
	static gentity_t* sweep_list[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {}, blade = {};
#endif
	for (int i = 0; i < 3; i++)
	{
		mins[i] = (base[i] < tip[i] ? base[i] : tip[i]) - 12.0f;
		maxs[i] = (base[i] > tip[i] ? base[i] : tip[i]) + 12.0f;
	}
	VectorSubtract(tip, base, blade);
#ifdef SP_GAME
	const float blade_sq = DotProduct(blade, blade);
	const int count = gi.EntitiesInBox(mins, maxs, sweep_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = sweep_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink
			|| limb->s.pos.trType == TR_GRAVITY || limb->s.pos.trType == TR_LINEAR_STOP || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		// how near the blade it is
		vec3_t to = {}, near_pt = {};
#else
	blade_sq = DotProduct(blade, blade);
	count = trap->EntitiesInBox(mins, maxs, sweep_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[sweep_list[i]];
		vec3_t to = { 0 }, near_pt = { 0 }, add = { 0 };
		float t = 0.0f, speed = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink || (!limb->genericValue7 && !limb->genericValue8)
			|| level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
#endif
		// how near the blade it is
		VectorSubtract(limb->SHR_currentOrigin, base, to);
#ifdef SP_GAME
		float t = blade_sq > 0.0f ? DotProduct(to, blade) / blade_sq : 0.0f;
#else
		t = blade_sq > 0.0f ? DotProduct(to, blade) / blade_sq : 0.0f;
#endif
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		VectorMA(base, t, blade, near_pt);
		if (Distance(near_pt, limb->SHR_currentOrigin) > 8.0f + limb->SHR_maxs[0])
		{
			continue;
		}
#ifdef SP_GAME
		vec3_t add = {};
		float speed = way * 20.0f * 0.35f; // a third of the blade's speed there
#else
		speed = way / dt * 0.35f; // a third of the blade's speed there
#endif
		if (speed > 380.0f)
		{
			speed = 380.0f;
		}
		VectorScale(move, speed / way, add);
		add[2] += 80.0f;
		limb->fly_sound_debounce_time = level.time + 300;
#ifdef SP_GAME
		G_LimbKick(limb, add);
#else
		G_LimbKickMP(limb, add);
#endif
	}
	}

// someone who runs kicks the parts that lie at his feet along a little (a trunk piece is only nudged)
void G_LimbFeet(const gentity_t * ent)
{
#ifdef SP_GAME
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.groundEntityNum == ENTITYNUM_NONE || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	const float* v = ent->client->ps.velocity;
#else
	static int s_feetTime[MAX_GENTITIES];
	static int feet_list[MAX_GENTITIES];
	const float* v = NULL;
	vec3_t mins = { 0 }, maxs = { 0 };
	int i, count, n;
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.groundEntityNum == ENTITYNUM_NONE || !g_limbPhysics.integer)
	{
		return;
	}
	v = ent->client->ps.velocity;
#endif
	if (v[0] * v[0] + v[1] * v[1] < 150.0f * 150.0f)
	{
		return;
	}
#ifdef SP_GAME
	static int s_feetTime[MAX_GENTITIES];
	const int n = ent->s.number;
#else
	n = ent->s.number;
#endif
	if (level.time >= s_feetTime[n] && level.time - s_feetTime[n] < 100)
	{
		return;
	}
	s_feetTime[n] = level.time;
#ifdef SP_GAME
	static gentity_t* feet_list[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {};
#endif
	VectorSet(mins, ent->SHR_currentOrigin[0] - 18.0f, ent->SHR_currentOrigin[1] - 18.0f, ent->SHR_currentOrigin[2] + ent->SHR_mins[2] - 2.0f);
	VectorSet(maxs, ent->SHR_currentOrigin[0] + 18.0f, ent->SHR_currentOrigin[1] + 18.0f, ent->SHR_currentOrigin[2] + ent->SHR_mins[2] + 14.0f);
#ifdef SP_GAME
	const int count = gi.EntitiesInBox(mins, maxs, feet_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = feet_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink
			|| limb->s.pos.trType != TR_STATIONARY || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		const float part = (limb->maxs[0] >= 6.0f ? 0.3f : 0.65f) * Q_flrand(0.8f, 1.2f);
		vec3_t add = {};
#else
	count = trap->EntitiesInBox(mins, maxs, feet_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[feet_list[i]];
		vec3_t add = { 0 };
		float part = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink || !limb->genericValue7 || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		part = (G_LimbHeavyMP(limb) ? 0.3f : 0.65f) * Q_flrand(0.8f, 1.2f);
#endif
		VectorSet(add, v[0] * part + Q_flrand(-40.0f, 40.0f), v[1] * part + Q_flrand(-40.0f, 40.0f), Q_flrand(40.0f, 90.0f));
		limb->fly_sound_debounce_time = level.time + 500;
#ifdef SP_GAME
		G_LimbKick(limb, add);
#else
		G_LimbKickMP(limb, add);
#endif
	}
	}

#ifdef SP_GAME
void LimbThink(gentity_t * ent)
{
	//FIXME: just use object thinking?
	vec3_t origin = {};
	trace_t tr;

	// (a moving part thinks every 50 ms with g_limbPhysics: its slide is braked step by step)
	ent->nextthink = level.time + (G_LimbPhysicsCvar()->integer && ent->s.pos.trType != TR_STATIONARY ? 50 : FRAMETIME);
	if (ent->owner
		&& ent->owner->client
		&& ent->owner->client->ps.eFlags & EF_HELD_BY_RANCOR)
	{
		SHR_SET_THINK(ent, G_FreeEntity);
		return;
	}

	if (ent->enemy && level.time >= ent->attackDebounceTime)
	{
		//alert people that I am a piece of one of their friends
		// (once per 100 ms: a moving part thinks every 50 ms with g_limbPhysics; attackDebounceTime is unused for a limb)
		AddSightEvent(ent->enemy, ent->SHR_currentOrigin, 384, AEL_DISCOVERED, 0.0f);
		ent->attackDebounceTime = level.time + FRAMETIME;
	}

	if (LimbBody_Think(ent))
	{
		return; // it is a body in motion (g_limbBody)
	}
	if (ent->s.pos.trType == TR_STATIONARY)
	{
		//stopped
		if (!LimbBody_Has(ent) && !ent->splashDamage && LimbGround(ent))
		{
			return; // what it lay on has gone or moves (g_limbPhysics)
		}
		if (ent->count == -1 && level.time > ent->s.apos.trTime + ent->s.apos.trDuration)
		{
			// saber slice piece: stays as long as its body does and goes with it (corpse removal)
			if (ent->owner && ent->owner->inuse && ent->owner->client && ent->owner->health <= 0)
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent);
				return;
			}
			if (G_CorpseSeenByPlayer(ent))
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent); // only removed out of the player's view
				return;
			}
			ent->e_ThinkFunc = thinkF_G_FreeEntity;
			ent->nextthink = level.time + FRAMETIME;
			return;
		}
		if (level.time > ent->s.apos.trTime + ent->s.apos.trDuration)
		{
			// old limbs: wait 5-15 s (10-15 s for vehicle pilots), then go once the player can't see them
			if (!ent->painDebounceTime)
			{
				ent->painDebounceTime = level.time + (ent->owner && ent->owner->m_pVehicle ? Q_irand(10000, 15000) : Q_irand(5000, 15000));
			}
			if (level.time < ent->painDebounceTime || G_CorpseSeenByPlayer(ent))
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent);
				return;
			}
			ent->nextthink = level.time + FRAMETIME;
			ent->e_ThinkFunc = thinkF_G_FreeEntity;
			//FIXME: these keep drawing for a frame or so after being freed?!  See them lerp to origin of world...
		}
		else
		{
			EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
		}
		return;
	}

	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	// get current angles
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);

	// trace a line from the previous position to the current position,
	// ignoring interactions with the missile owner
	gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin,
		ent->owner ? ent->owner->s.number : ENTITYNUM_NONE, ent->clipmask, static_cast<EG2_Collision>(0), 0);

	vec3_t limb_was = {};
	VectorCopy(ent->currentOrigin, limb_was);
	VectorCopy(tr.endpos, ent->currentOrigin);
	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	gi.linkentity(ent);

	qboolean limb_stuck = qfalse;
	if (G_LimbPhysicsCvar()->integer)
	{
		LimbWater(ent, limb_was);
		limb_stuck = LimbStuck(ent);
	}

	if (limb_stuck || tr.fraction != 1 || LimbSlideStep(ent))
	{
		if (!limb_stuck && tr.fraction != 1)
		{
			if (G_LimbPhysicsCvar()->integer)
			{
				LimbImpact(ent, &tr); // DH 2026-11-30: like a thing, not like shrapnel
			}
			else
			{
				G_BounceMissile(ent, &tr);
			}
		}
		if (ent->s.pos.trType == TR_STATIONARY)
		{
			//stopped, stop spinning
			//lay flat
			if (G_LimbPhysicsCvar()->integer)
			{
				// (after a tumble the angles are whole turns on: the flat pose below is chosen from the angle itself)
				for (float& a : ent->currentAngles)
				{
					a = AngleNormalize180(a);
				}
			}
			//pitch
			VectorCopy(ent->currentAngles, ent->s.apos.trBase);
			vec3_t flat_angles{};
			if (ent->s.angles2[0] == -1)
			{
				//any pitch is okay
				flat_angles[0] = ent->currentAngles[0];
			}
			else
			{
				//lay flat
				if (ent->owner
					&& ent->owner->client
					&& ent->owner->client->NPC_class == CLASS_PROTOCOL
					&& ent->count == BOTH_DISMEMBER_TORSO1)
				{
					if (ent->currentAngles[0] > 0 || ent->currentAngles[0] < -180)
					{
						flat_angles[0] = -90;
					}
					else
					{
						flat_angles[0] = 90;
					}
				}
				else
				{
					if (ent->currentAngles[0] > 90 || ent->currentAngles[0] < -90)
					{
						flat_angles[0] = 180;
					}
					else
					{
						flat_angles[0] = 0;
					}
				}
			}
			//yaw
			flat_angles[1] = ent->currentAngles[1];
			//roll
			if (ent->s.angles2[2] == -1)
			{
				//any roll is okay
				flat_angles[2] = ent->currentAngles[2];
			}
			else
			{
				if (ent->currentAngles[2] > 90 || ent->currentAngles[2] < -90)
				{
					flat_angles[2] = 180;
				}
				else
				{
					flat_angles[2] = 0;
				}
			}
			if (G_LimbPhysicsCvar()->integer && ent->count == -1)
			{
				// a saber slice piece comes to LIE (flat as above is upright for it: the body's own model)
				LimbLieAngles(ent->currentAngles, flat_angles);
			}
			VectorSubtract(flat_angles, ent->s.apos.trBase, ent->s.apos.trDelta);
			for (float& i : ent->s.apos.trDelta)
			{
				i = AngleNormalize180(i);
			}
			ent->s.apos.trTime = level.time;
			ent->s.apos.trDuration = 1000;
			ent->s.apos.trType = TR_LINEAR_STOP;
			if (G_LimbPhysicsCvar()->integer)
			{
				// it falls flat as fast as far it has to turn (a second for any angle before): 90 degrees in half a second
				const float most = fabsf(ent->s.apos.trDelta[0]) > fabsf(ent->s.apos.trDelta[2]) ? fabsf(ent->s.apos.trDelta[0]) : fabsf(ent->s.apos.trDelta[2]);
				const int flat_ms = 120 + static_cast<int>(most * 4.0f);
				if (flat_ms < 1000)
				{
					VectorScale(ent->s.apos.trDelta, 1000.0f / flat_ms, ent->s.apos.trDelta);
					ent->s.apos.trDuration = flat_ms;
				}
			}
		}
	}
}

float hitLocHealthPercentage[HL_MAX] =
{
	0.0f, //HL_NONE = 0,
	0.05f, //HL_FOOT_RT,
	0.05f, //HL_FOOT_LT,
	0.20f, //HL_LEG_RT,
	0.20f, //HL_LEG_LT,
	0.30f, //HL_WAIST,
	0.15f, //HL_BACK_RT,
	0.15f, //HL_BACK_LT,
	0.30f, //HL_BACK,
	0.15f, //HL_CHEST_RT,
	0.15f, //HL_CHEST_LT,
	0.30f, //HL_CHEST,
	0.05f, //HL_ARM_RT,
	0.05f, //HL_ARM_LT,
	0.01f, //HL_HAND_RT,
	0.01f, //HL_HAND_LT,
	0.45f, //HL_HEAD
	0.0f, //HL_GENERIC1,
	0.0f, //HL_GENERIC2,
	0.0f, //HL_GENERIC3,
	0.0f, //HL_GENERIC4,
	0.0f, //HL_GENERIC5,
	0.0f //HL_GENERIC6
};

const char* hitLocName[HL_MAX] =
{
	"none", //HL_NONE = 0,
	"right foot", //HL_FOOT_RT,
	"left foot", //HL_FOOT_LT,
	"right leg", //HL_LEG_RT,
	"left leg", //HL_LEG_LT,
	"waist", //HL_WAIST,
	"back right shoulder", //HL_BACK_RT,
	"back left shoulder", //HL_BACK_LT,
	"back", //HL_BACK,
	"front right shouler", //HL_CHEST_RT,
	"front left shoulder", //HL_CHEST_LT,
	"chest", //HL_CHEST,
	"right arm", //HL_ARM_RT,
	"left arm", //HL_ARM_LT,
	"right hand", //HL_HAND_RT,
	"left hand", //HL_HAND_LT,
	"head", //HL_HEAD
	"generic1", //HL_GENERIC1,
	"generic2", //HL_GENERIC2,
	"generic3", //HL_GENERIC3,
	"generic4", //HL_GENERIC4,
	"generic5", //HL_GENERIC5,
	"generic6" //HL_GENERIC6
};

static qboolean G_LimbLost(const gentity_t * ent, const int hit_loc)
{
	switch (hit_loc)
	{
	case HL_FOOT_RT:
		if (ent->locationDamage[HL_FOOT_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_LEG_RT:
		//NOTE: feet fall through
		if (ent->locationDamage[HL_LEG_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_FOOT_LT:
		if (ent->locationDamage[HL_FOOT_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_LEG_LT:
		//NOTE: feet fall through
		if (ent->locationDamage[HL_LEG_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HAND_LT:
		if (ent->locationDamage[HL_HAND_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_ARM_LT:
	case HL_CHEST_LT:
	case HL_BACK_RT:
		//NOTE: hand falls through
		if (ent->locationDamage[HL_ARM_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_CHEST_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_BACK_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HAND_RT:
		if (ent->locationDamage[HL_HAND_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_ARM_RT:
	case HL_CHEST_RT:
	case HL_BACK_LT:
		//NOTE: hand falls through
		if (ent->locationDamage[HL_ARM_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_CHEST_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_BACK_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HEAD:
		if (ent->locationDamage[HL_HEAD] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_WAIST:
		//NOTE: head falls through
		if (ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;
	default:
		return static_cast<qboolean>(ent->locationDamage[hit_loc] >= Q3_INFINITE);
	}
}

static void G_RemoveWeaponsWithLimbs(gentity_t * ent, gentity_t * limb, const int limb_anim)
{
	int check_anim = 0;

	for (int weapon_model_num = 0; weapon_model_num < MAX_INHAND_WEAPONS; weapon_model_num++)
	{
		if (ent->weaponModel[weapon_model_num] >= 0)
		{
			char handName[MAX_QPATH] = {};
			//have a weapon in this hand
			if (weapon_model_num == 0 && ent->client->ps.saberInFlight)
			{
				//this is the right-hand weapon and it's a saber in-flight (i.e.: not in-hand, so no need to worry about it)
				continue;
			}
			//otherwise, the corpse hasn't dropped their weapon
			switch (weapon_model_num)
			{
			case 0: //right hand
				check_anim = BOTH_DISMEMBER_RARM;
				G_GetRootSurfNameWithVariant(ent, "r_hand", handName, sizeof handName);
				break;
			case 1: //left hand
				check_anim = BOTH_DISMEMBER_LARM;
				G_GetRootSurfNameWithVariant(ent, "l_hand", handName, sizeof handName);
				break;
			default: //not handled/valid
				continue;
			}

			if (limb_anim == check_anim || limb_anim == BOTH_DISMEMBER_TORSO1) //either/both hands
			{
				//FIXME: is this first check needed with this lower one?
				if (!gi.G2API_GetSurfaceRenderStatus(&limb->ghoul2[0], handName))
				{
					//only copy the weapon over if the hand is actually on this limb...
					//copy it to limb
					if (ent->s.weapon != WP_NONE)
					{
						//only if they actually still have a weapon
						limb->s.weapon = ent->s.weapon;
						limb->weaponModel[weapon_model_num] = ent->weaponModel[weapon_model_num];
					} //else - weaponModel is not -1 but don't have a weapon?  Oops, somehow G2 model wasn't removed?
					//remove it on owner
					if (ent->weaponModel[weapon_model_num] > 0)
					{
						gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[weapon_model_num]);
						ent->weaponModel[weapon_model_num] = -1;
					}
					if (!ent->client->ps.saberInFlight)
					{
						//saberent isn't flying through the air, it's in-hand and attached to player
						if (ent->client->ps.saberEntityNum != ENTITYNUM_NONE && ent->client->ps.saberEntityNum > 0)
						{
							//remove the owner ent's saber model and entity
							if (g_entities[ent->client->ps.saberEntityNum].inuse)
							{
								G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
							}
							ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
						}
					}
				}
				else
				{
					//the hand had already been removed
					if (ent->weaponModel[weapon_model_num] > 0)
					{
						//still a weapon associated with it, remove it from the limb
						gi.G2API_RemoveGhoul2Model(limb->ghoul2, ent->weaponModel[weapon_model_num]);
						limb->weaponModel[weapon_model_num] = -1;
					}
				}
			}
			else
			{
				//this weapon isn't affected by this dismemberment
				if (ent->weaponModel[weapon_model_num] > 0)
				{
					//but a weapon was copied over to the limb, so remove it
					gi.G2API_RemoveGhoul2Model(limb->ghoul2, ent->weaponModel[weapon_model_num]);
					limb->weaponModel[weapon_model_num] = -1;
				}
			}
		}
	}
}

// DH 2026-12-02: a held body that swings is drawn where its ragdoll was put, not where its entity is (g_main.cpp,
// G_RagGripSwing) - in a swing up to a trunk's length or two from it -, and the game hits and cuts it where the entity
// is. What is cut off it begins as far from there as the body is drawn from its entity (it was drawn beside the body
// it came from).
static void G_HeldBodyToDrawn(const gentity_t * ent, vec3_t point)
{
	vec3_t place = {};
	VectorCopy(ent->currentOrigin, place);
	if (ent->client && G_RagGripSwingPlace(ent, place))
	{
		for (int k = 0; k < 3; k++)
		{
			point[k] += place[k] - ent->currentOrigin[k];
		}
	}
}

// DH 2026-12-02 (his word, to "at a cut through the trunk the legs stay in the grip - should the upper half stay
// instead?": "oben im Griff und unten fallen"): a held body that is cut through the trunk - the one who holds it (Force
// Grip, Force Grasp) holds the cut-off upper half from then on, and the body - pelvis and legs - is let go and falls.
// (The pelvis side of a cut is the body's entity and the grip holds the entity: it stayed with the legs.) The part is
// held as any part in the grip is: at the point of its trunk nearest to his aim, the rest hangs on it and swings
// (wp_saber.cpp WP_GripHoldLimb). g_gripKeepsTop 1 (0 = the legs stay).
static void G_HeldBodyGripToPiece(gentity_t * ent, gentity_t * piece)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_gripKeepsTop", "1", CVAR_ARCHIVE);
	}
	if (!cv->integer || !ent || !ent->client || !piece)
	{
		return;
	}
	qboolean handed = qfalse;
	for (int i = 0; i < globals.num_entities; i++)
	{
		gentity_t* holder = &g_entities[i];
		if (!holder->inuse || !holder->client || holder == ent || holder->client->ps.forceGripEntityNum != ent->s.number
			|| !(holder->client->ps.forcePowersActive & (1 << FP_GRIP | 1 << FP_GRASP)))
		{
			continue;
		}
		holder->client->ps.forceGripEntityNum = piece->s.number; // (held from his next frame on, as a part he took up)
		handed = qtrue;
	}
	if (!handed)
	{
		return;
	}
	// the body is let go, as the grip lets a body go (WP_ForcePowerStop)
	ent->client->ps.eFlags &= ~(EF_FORCE_GRIPPED | EF_FORCE_GRASPED);
	ent->s.eFlags &= ~(EF_FORCE_GRIPPED | EF_FORCE_GRASPED);
	ent->s.loopSound = 0;
	float vel = VectorNormalize(ent->client->ps.velocity);
	if (vel > 500.0f)
	{
		vel = 500.0f;
	}
	VectorScale(ent->client->ps.velocity, vel, ent->client->ps.velocity);
	// ... and falls limp. One who was alive in the grip until this cut has no ragdoll yet, and one begins only for a body
	// that is held, thrown or fast (g_main.cpp G_RagDoll): let go like this, the legs fell in the pose of the grip, came
	// down standing and played the death animation.
	{
		extern int g_deathImpulseRagTime[MAX_GENTITIES]; // g_main.cpp
		g_deathImpulseRagTime[ent->s.number] = level.time + 500;
	}
}

static qboolean G_Dismember(gentity_t * ent, vec3_t point,
	const char* limb_bone, const char* rotate_bone, const char* limb_name,
	const char* limb_cap_name, const char* stub_cap_name, const char* limb_tag_name,
	const char* stub_tag_name,
	const int limb_anim, const float limb_roll_base, const float limb_pitch_base,
	const int hit_loc)
{
	vec3_t dir = {}, new_point = {};
	const vec3_t limb_angles = { 0, ent->client->ps.legsYaw, 0 };
	trace_t trace;

	//make sure this limb hasn't been lopped off already!
	if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], limb_name) == 0x00000100
		/*G2SURFACEFLAG_NODESCENDANTS*/)
	{
		//already lost this limb
		return qfalse;
	}

	//NOTE: only reason I have this next part is because G2API_GetSurfaceRenderStatus is *not* working
	if (G_LimbLost(ent, hit_loc))
	{
		//already lost this limb
		return qfalse;
	}

	//FIXME: when timescale is high, can sometimes cut off a surf that includes a surf that was already cut off
	//0) create a limb ent
	VectorCopy(point, new_point);
	new_point[2] += 6;
	G_HeldBodyToDrawn(ent, new_point);
	gentity_t* limb = G_Spawn();
	G_SetOrigin(limb, new_point);
	VectorCopy(new_point, limb->s.pos.trBase);
	gi.G2API_CopyGhoul2Instance(ent->ghoul2, limb->ghoul2, 0);
	limb->playerModel = 0; //assumption!
	limb->craniumBone = ent->craniumBone;
	limb->cervicalBone = ent->cervicalBone;
	limb->thoracicBone = ent->thoracicBone;
	limb->upperLumbarBone = ent->upperLumbarBone;
	limb->lowerLumbarBone = ent->lowerLumbarBone;
	limb->hipsBone = ent->hipsBone;
	limb->rootBone = ent->rootBone;

	if (limb_tag_name && g_Bloodmist->integer == 1)
	{
		//add smoke to cap tag
		const class_t npc_class = ent->client->NPC_class;

		if (npc_class != CLASS_ATST && npc_class != CLASS_GONK &&
			npc_class != CLASS_INTERROGATOR && npc_class != CLASS_MARK1 &&
			npc_class != CLASS_MARK2 && npc_class != CLASS_MOUSE &&
			npc_class != CLASS_PROBE && npc_class != CLASS_PROTOCOL &&
			npc_class != CLASS_R2D2 && npc_class != CLASS_R5D2 &&
			npc_class != CLASS_SEEKER && npc_class != CLASS_SENTRY &&
			npc_class != CLASS_SBD && npc_class != CLASS_BATTLEDROID &&
			npc_class != CLASS_DROIDEKA && npc_class != CLASS_OBJECT &&
			npc_class != CLASS_ASSASSIN_DROID && npc_class != CLASS_SABER_DROID)
		{
			//Only the humanoids bleed
			const int new_bolt = gi.G2API_AddBolt(&limb->ghoul2[limb->playerModel], limb_tag_name);
			if (new_bolt != -1)
			{
				G_PlayEffect(G_EffectIndex("saber/limb_bolton"), limb->playerModel, new_bolt, limb->s.number, new_point);
			}
		}
		else
		{//Only the humanoids bleed
			const int new_bolt = gi.G2API_AddBolt(&limb->ghoul2[limb->playerModel], limb_tag_name);

			if (new_bolt != -1)
			{
				G_PlayEffect(G_EffectIndex("env/small_fire"), limb->playerModel, new_bolt, limb->s.number, new_point);
			}
		}
	}

	gi.G2API_StopBoneAnimIndex(&limb->ghoul2[limb->playerModel], limb->hipsBone);

	gi.G2API_SetRootSurface(limb->ghoul2, limb->playerModel, limb_name);

	if (limb_bone && hit_loc == HL_WAIST && ent->client->NPC_class == CLASS_PROTOCOL)
	{
		//play the dismember anim on the limb?
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "model_root");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "motion");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "pelvis");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "upper_lumbar");
		//FIXME: screws up origin
		const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
		//play the proper dismember anim on the limb
		gi.G2API_SetBoneAnim(&limb->ghoul2[limb->playerModel], nullptr, animations[limb_anim].firstFrame,
			animations[limb_anim].numFrames + animations[limb_anim].firstFrame,
			BONE_ANIM_OVERRIDE_FREEZE, 1, cg.time, -1, -1);
	}
	if (rotate_bone)
	{
		// a model without that bone (saber droid, other droids) gave bolt -1: SetNewOrigin then threw "Bad bolt index
		// (-1) trying to SetNewOrigin" and the game stopped (DH 2026-11-12, item 354)
		const int limb_bolt = gi.G2API_AddBolt(&limb->ghoul2[0], rotate_bone);
		if (limb_bolt >= 0)
		{
			gi.G2API_SetNewOrigin(&limb->ghoul2[0], limb_bolt);
		}

		//now let's try to position the limb at the *exact* right spot
		const int new_bolt = gi.G2API_AddBolt(&ent->ghoul2[0], rotate_bone);
		if (new_bolt != -1)
		{
			const int actual_time = cg.time ? cg.time : level.time;
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, new_bolt,
				&boltMatrix, angles, ent->currentOrigin,
				actual_time, nullptr, ent->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, limb->s.origin);
			G_SetOrigin(limb, limb->s.origin);
			VectorCopy(limb->s.origin, limb->s.pos.trBase);
		}
	}
	if (limb_cap_name)
	{
		//turn on caps
		gi.G2API_SetSurfaceOnOff(&limb->ghoul2[limb->playerModel], limb_cap_name, 0);
	}

	if (stub_tag_name)
	{
		//add smoke to cap surf, spawn effect
		//do it later
		limb->target = G_NewString(stub_tag_name);
	}
	if (limb_name)
	{
		limb->target2 = G_NewString(limb_name);
	}
	if (stub_cap_name)
	{
		//turn on caps
		limb->target3 = G_NewString(stub_cap_name);
	}
	limb->count = limb_anim;
	if (limb_anim == BOTH_DISMEMBER_TORSO1)
	{
		G_HeldBodyGripToPiece(ent, limb); // (DH 2026-12-02: the upper half stays in the grip)
	}
	//
	limb->s.radius = 60;
	//4) toss the limb away
	limb->classname = "limb";
	limb->owner = ent;
	limb->enemy = ent->enemy;

	//remove weapons/move them to limb (if applicable in this dismemberment)
	G_RemoveWeaponsWithLimbs(ent, limb, limb_anim);

	limb->e_clThinkFunc = clThinkF_CG_Limb;
	limb->e_ThinkFunc = thinkF_LimbThink;
	limb->nextthink = level.time + FRAMETIME;
	gi.linkentity(limb);
	//need size, contents, clipmask
	limb->svFlags = SVF_USE_CURRENT_ORIGIN;
	limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	limb->contents = CONTENTS_CORPSE;
	VectorSet(limb->mins, -3.0f, -3.0f, -6.0f);
	VectorSet(limb->maxs, 3.0f, 3.0f, 6.0f);

	//make sure it doesn't start in solid
	gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number, limb->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.startsolid)
	{
		limb->s.pos.trBase[2] -= limb->mins[2];
		gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number, limb->clipmask,
			static_cast<EG2_Collision>(0), 0);
		if (trace.startsolid)
		{
			limb->s.pos.trBase[2] += limb->mins[2];
			gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
				limb->clipmask, static_cast<EG2_Collision>(0), 0);
			if (trace.startsolid)
			{
				//stuck?  don't remove
				G_FreeEntity(limb);
				return qfalse;
			}
		}
	}

	//move it
	VectorCopy(limb->s.pos.trBase, limb->currentOrigin);
	gi.linkentity(limb);

	limb->s.eType = ET_THINKER; //ET_GENERAL;
	limb->physicsBounce = 0.2f;
	limb->s.pos.trType = TR_GRAVITY;
	limb->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorSubtract(point, ent->currentOrigin, dir);
	VectorNormalize(dir);
	VectorSet(limb->s.angles2, limb_pitch_base, 0, limb_roll_base);
	VectorCopy(limb_angles, limb->s.apos.trBase);
	limb->s.apos.trTime = level.time;
	limb->s.apos.trType = TR_LINEAR;
	VectorClear(limb->s.apos.trDelta);

	if (hit_loc == HL_HAND_RT || hit_loc == HL_HAND_LT)
	{
		//hands fly farther
		VectorMA(ent->client->ps.velocity, 200, dir, limb->s.pos.trDelta);
		//make it bounce some
		limb->s.eFlags |= EF_BOUNCE_HALF;
		limb->s.apos.trDelta[0] = Q_irand(-300, 300);
		limb->s.apos.trDelta[1] = Q_irand(-800, 800);
	}
	else if (limb_anim == BOTH_DISMEMBER_HEAD1
		|| limb_anim == BOTH_DISMEMBER_LARM
		|| limb_anim == BOTH_DISMEMBER_RARM)
	{
		//head and arms don't fly as far
		limb->s.eFlags |= EF_BOUNCE_SHRAPNEL;
		VectorMA(ent->client->ps.velocity, 150, dir, limb->s.pos.trDelta);
		limb->s.apos.trDelta[0] = Q_irand(-200, 200);
		limb->s.apos.trDelta[1] = Q_irand(-400, 400);
	}
	else
	{
		//everything else just kinda falls off
		limb->s.eFlags |= EF_BOUNCE_SHRAPNEL;
		VectorMA(ent->client->ps.velocity, 100, dir, limb->s.pos.trDelta);
		limb->s.apos.trDelta[0] = Q_irand(-100, 100);
		limb->s.apos.trDelta[1] = Q_irand(-200, 200);
	}
	//roll? No, doesn't work...
	//limb->s.apos.trDelta[2] = Q_irand( -300, 300 );//FIXME: this scales it down @ 80% and does weird stuff in timescale != 1.0
	//limb->s.apos.trDelta[2] = limbRoll;

	//preserve scale so giants don't have tiny limbs
	VectorCopy(ent->s.modelScale, limb->s.modelScale);

	//mark ent as dismembered
	ent->locationDamage[hit_loc] = Q3_INFINITE; //mark this limb as gone
	ent->client->dismembered = true;

	//copy the custom RGB to the limb (for skin coloring)
	limb->startRGBA[0] = ent->client->renderInfo.customRGBA[0];
	limb->startRGBA[1] = ent->client->renderInfo.customRGBA[1];
	limb->startRGBA[2] = ent->client->renderInfo.customRGBA[2];

	return qtrue;
}

/*
==============================================================================
Saber slice (Jedi Survivor style cuts at the saber contact point)

A killing saber hit cuts the body along the plane the blade swept through,
exactly where it touched. The cut is tied to the nearest bone (anchor) so it
follows the body (animation, ragdoll). The body hides everything on the far
side of the plane; a copy of the body (the "piece") shows only that side and
is thrown off like a limb. The renderers do the cutting (RF_SABERSLICE, see
rd-common/tr_types.h and tr_saberslice.h); the cgame draws the glowing caps.

g_saberSlice 0 brings back the old limb dismemberment. Guns never use this.
==============================================================================
*/
static struct
{
	int victim = ENTITYNUM_NONE;
	int time = 0;
	vec3_t point = { 0, 0, 0 };
	vec3_t swing = { 0, 0, 0 };
	vec3_t blade = { 0, 0, 0 };
} s_saberSliceHit;

// wp_saber.cpp: remember the blade of a saber hit, just before G_Damage
void G_SaberSliceSetHit(const gentity_t * victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir)
{
#else
// --- DH 2026-12-03, as single player (wp_saber.cpp WP_GripHoldLimb / WP_GripDropLimb): a part held by Force Grip or
// Force Grasp (w_force.c DoGripLimbMP). It is moved HERE, every frame it is held, with its own trace, while its own
// physics rests (genericValue2 = until when it counts as held, genericValue3 = the last frame it was moved). ---
qboolean G_LimbIsPartMP(const gentity_t * ent)
{
	return ent && ent->inuse && !ent->client && ent->think == LimbThink && ent->classname && !Q_stricmp(ent->classname, "playerlimb")
		? qtrue : qfalse;
}

// it comes to 'to' quickly (8 / s, at most 500 u/s); against a wall or the floor it is held there, not thrown on
void G_LimbHoldMP(gentity_t * limb, const vec3_t to)
{
	trace_t tr = { 0 };
	vec3_t vel = { 0 }, next = { 0 };
	float speed = 0.0f;
	int ms = level.time - limb->genericValue3, lift = 0;
	if (!G_LimbIsPartMP(limb) || ms == 0)
	{
		return;
	}
	if (ms < 0 || ms > 100)
	{
		ms = 50; // the first frame of this hold
	}
	limb->genericValue3 = level.time;
	VectorSubtract(to, limb->r.currentOrigin, vel);
	VectorScale(vel, 8.0f, vel);
	speed = VectorLength(vel);
	if (speed > 500.0f)
	{
		VectorScale(vel, 500.0f / speed, vel);
	}
	VectorMA(limb->r.currentOrigin, ms * 0.001f, vel, next);
	trap->Trace(&tr, limb->r.currentOrigin, limb->r.mins, limb->r.maxs, next, limb->s.number, limb->clipmask, qfalse, 0, 0);
	for (lift = 4; lift <= 16 && (tr.startsolid || tr.allsolid); lift += 4)
	{
		// (its box can sit in the floor where it lay: from where it is free)
		vec3_t from = { 0 };
		VectorCopy(limb->r.currentOrigin, from);
		from[2] += (float)lift;
		trap->Trace(&tr, from, limb->r.mins, limb->r.maxs, next, limb->s.number, limb->clipmask, qfalse, 0, 0);
	}
	if (!tr.startsolid && !tr.allsolid)
	{
		G_SetOrigin(limb, tr.endpos);
		trap->LinkEntity((sharedEntity_t*)limb);
	}
	if (tr.fraction < 1.0f)
	{
		VectorClear(vel);
	}
	VectorCopy(vel, limb->epVelocity); // what it flies on with when it is let go
	limb->genericValue2 = level.time + 200;
	limb->genericValue6 = 1;
	limb->genericValue7 = 0;
	limb->genericValue8 = 0;
	limb->genericValue9 = 0;
	limb->genericValue10 = level.time;
	limb->s.groundEntityNum = ENTITYNUM_NONE;
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in the grip
	}
}

// let go by either power: its own physics again, thrown where it was going, tumbling
void G_LimbDropMP(gentity_t * limb)
{
	if (!G_LimbIsPartMP(limb) || limb->genericValue2 <= 0)
	{
		return;
	}
	limb->genericValue2 = 0;
	limb->s.heldByClient = 0;
	G_LimbSetGoingMP(limb);
}

static void G_LimbPhysMP(gentity_t * ent)
{
	const float gravity = g_gravity.value > 0.0f ? g_gravity.value : 800.0f;
	trace_t tr = { 0 };
	vec3_t to = { 0 }, below = { 0 }, was = { 0 };

	if (!ent->genericValue6)
	{
		VectorScale(ent->epVelocity, 2.0f, ent->epVelocity);
		G_LimbSetGoingMP(ent); // (the cut's own speed, taken over from ExPhys' units: its first tumble)
	}
	if (ent->genericValue7)
	{
		// it lies: is what it lies on still there?
		if (level.time < ent->genericValue7)
		{
			return;
		}
		ent->genericValue7 = level.time + 100;
		if (LimbGround(ent))
		{
			return;
		}
	}
	if (ent->s.groundEntityNum == ENTITYNUM_NONE && !ent->waterlevel && ent->genericValue10 && level.time - ent->genericValue10 > 10000)
	{
		// it has fallen for ten seconds without touching anything: out of the world
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}
	if (level.time >= ent->genericValue9)
	{
		// it gets nowhere (wedged between two steep faces, hopping on the spot): it stops where it is
		const qboolean stuck = ent->genericValue9 && DistanceSquared(ent->r.currentOrigin, ent->pos3) < 16.0f ? qtrue : qfalse;
		VectorCopy(ent->r.currentOrigin, ent->pos3);
		ent->genericValue9 = level.time + 500;
		if (stuck)
		{
			G_LimbRestMP(ent, ENTITYNUM_WORLD);
			return;
		}
	}
	VectorCopy(ent->r.currentOrigin, below);
	below[2] -= 2.0f;
	if (ent->genericValue8)
	{
		// it slides on the floor
		trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, below, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (tr.fraction == 1.0f && !tr.startsolid)
		{
			ent->genericValue8 = 0; // the floor has ended under it
			ent->genericValue10 = level.time;
			ent->s.groundEntityNum = ENTITYNUM_NONE;
		}
		else
		{
			float speed = 0.0f, slower = 0.0f;
			ent->epVelocity[2] = 0.0f;
			speed = VectorLength(ent->epVelocity);
			slower = speed - LIMB_MP_FRICTION * gravity * LIMB_MP_STEP;
			if (ent->waterlevel)
			{
				slower -= LIMB_MP_WATER_DRAG * speed * LIMB_MP_STEP; // under water
			}
			if (slower < 25.0f || speed < 1.0f)
			{
				G_LimbRestMP(ent, tr.entityNum);
				return;
			}
			VectorScale(ent->epVelocity, slower / speed, ent->epVelocity);
			if (!tr.startsolid && tr.plane.normal[2] > 0.7f)
			{
				// along the floor it lies on (a slope)
				VectorMA(ent->epVelocity, -DotProduct(ent->epVelocity, tr.plane.normal), tr.plane.normal, ent->epVelocity);
			}
			// it flops flat as it goes, its turn about the upright axis dies down with its speed
			G_LimbFlopMP(ent, slower / speed);
			ent->genericValue10 = level.time;
		}
	}
	if (!ent->genericValue8)
	{
		ent->epVelocity[2] -= gravity * LIMB_MP_STEP;
		if (ent->waterlevel)
		{
			// water takes its speed and carries most of its weight: it sinks slowly
			VectorScale(ent->epVelocity, 1.0f - LIMB_MP_WATER_DRAG * LIMB_MP_STEP, ent->epVelocity);
			ent->epVelocity[2] += LIMB_MP_WATER_LIFT * gravity * LIMB_MP_STEP;
		}
	}
	VectorCopy(ent->r.currentOrigin, was);
	VectorMA(ent->r.currentOrigin, LIMB_MP_STEP, ent->epVelocity, to);
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, to, ent->s.number, ent->clipmask, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid)
	{
		// it sits in the world: 4 units up if that frees it, else it lies where it is
		vec3_t up = { 0 };
		trace_t tr2 = { 0 };
		VectorCopy(ent->r.currentOrigin, up);
		up[2] += 4.0f;
		trap->Trace(&tr2, up, ent->r.mins, ent->r.maxs, up, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (!tr2.startsolid && !tr2.allsolid)
		{
			G_SetOrigin(ent, up);
			trap->LinkEntity((sharedEntity_t*)ent);
			return;
		}
		G_LimbRestMP(ent, ENTITYNUM_WORLD);
		return;
	}
	G_SetOrigin(ent, tr.endpos);
	trap->LinkEntity((sharedEntity_t*)ent);
	G_LimbWaterMP(ent, was);
	if (tr.fraction < 1.0f)
	{
		vec3_t along = { 0 };
		float into = -DotProduct(ent->epVelocity, tr.plane.normal);
		float along_len = 0.0f, left = 0.0f, bounce = 0.0f;
		VectorMA(ent->epVelocity, into, tr.plane.normal, along);
		if (into < 0.0f)
		{
			into = 0.0f;
		}
		along_len = VectorLength(along);
		left = along_len - LIMB_MP_FRICTION * (1.0f + LIMB_MP_RESTITUTION) * into;
		if (along_len > 0.0f)
		{
			VectorScale(along, left > 0.0f ? left / along_len : 0.0f, along);
		}
		bounce = into * LIMB_MP_RESTITUTION;
		ent->genericValue10 = level.time;
		LimbThud(ent, &tr, into);
		if (ent->touch && tr.entityNum != ENTITYNUM_NONE)
		{
			ent->touch(ent, &g_entities[tr.entityNum], &tr);
		}
		if (tr.plane.normal[2] > 0.7f && bounce < 60.0f)
		{
			if (left > 40.0f)
			{
				// it slides on, and flops flat as it goes (a slide that only meets the next face of an uneven floor
				// keeps its turn: a new chance spin at every seam made it twitch)
				const qboolean bump = ent->genericValue8 && into < 40.0f ? qtrue : qfalse;
				VectorCopy(along, ent->epVelocity);
				ent->genericValue8 = 1;
				if (!bump)
				{
					LimbSpin(ent, 0.5f, left);
				}
				G_LimbFlopMP(ent, 1.0f);
			}
			else
			{
				G_LimbRestMP(ent, tr.entityNum);
			}
		}
		else
		{
			VectorMA(along, bounce, tr.plane.normal, ent->epVelocity);
			ent->genericValue8 = 0;
			LimbSpin(ent, 0.5f, VectorLength(ent->epVelocity) * 0.6f);
		}
	}
}

// Force push / pull on a cut-off part (w_force.c ForceThrow): thrown up and away, each part its own speed and arc; a
// pull so that its arc and its slide end 40 units before the puller. A trunk piece is heavy (single player G_LimbTumble:
// 0.65 of the speed, thrown flatter); a slice piece goes over the way it is thrown, its top first.
void G_LimbForceMP(const gentity_t * self, gentity_t * limb, const qboolean pull)
{
	const float gravity = g_gravity.value > 0.0f ? g_gravity.value : 800.0f;
	const qboolean heavy = G_LimbHeavyMP(limb);
	const float lift = heavy ? Q_flrand(0.2f, 0.35f) : Q_flrand(0.3f, 0.55f);
	vec3_t dir = { 0 };
	float dist = 0.0f, speed = Q_flrand(380.0f, 520.0f) * (heavy ? 0.65f : 1.0f);

	if (!self || !self->client || !limb || !g_limbPhysics.integer)
	{
		return;
	}
	VectorSubtract(limb->r.currentOrigin, self->client->ps.origin, dir);
	dir[2] = 0.0f;
	dist = VectorNormalize(dir);
	if (dist < 1.0f)
	{
		AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
		dir[2] = 0.0f;
		VectorNormalize(dir);
	}
	if (pull)
	{
		// how far it goes for 1 unit/s along under 1 unit/s^2: its arc, its bounce's hop, its slide (G_LimbPhysMP)
		const float hit = LIMB_MP_FRICTION * (1.0f + LIMB_MP_RESTITUTION) * lift;
		const float left1 = 1.0f - hit > 0.0f ? 1.0f - hit : 0.0f;
		const float left2 = left1 - hit * LIMB_MP_RESTITUTION > 0.0f ? left1 - hit * LIMB_MP_RESTITUTION : 0.0f;
		const float reach = 2.0f * lift + left1 * 2.0f * LIMB_MP_RESTITUTION * lift + left2 * left2 / (2.0f * LIMB_MP_FRICTION);
		const float most = sqrtf((dist > 70.0f ? dist - 40.0f : 30.0f) * gravity / reach);
		if (speed > most)
		{
			speed = most;
		}
		VectorScale(dir, -1.0f, dir);
	}
	VectorScale(dir, speed, limb->epVelocity);
	limb->epVelocity[2] = speed * lift;
	limb->epGravFactor = 0;
	G_LimbSetGoingMP(limb);
	if (limb->s.modelGhoul2 == G2_MODELPART_SLICE && !G_LimbBodyHas(limb)) // (a body goes over by its own launch: g_limbbody.c)
	{
		// over the way it is thrown (a piece that stands: pitch is its turn about its own left, roll about its front)
		const float turn = DEG2RAD(vectoyaw(dir) - limb->r.currentAngles[1]);
		const float over = speed * 0.6f;
		int i;
		limb->s.apos.trDelta[0] += over * cosf(turn);
		limb->s.apos.trDelta[2] -= over * sinf(turn);
		for (i = 0; i < 3; i += 2)
		{
			if (limb->s.apos.trDelta[i] > LIMB_MP_SPIN_MAX)
			{
				limb->s.apos.trDelta[i] = LIMB_MP_SPIN_MAX;
			}
			else if (limb->s.apos.trDelta[i] < -LIMB_MP_SPIN_MAX)
			{
				limb->s.apos.trDelta[i] = -LIMB_MP_SPIN_MAX;
			}
		}
	}
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in flight
	}
}

// a saber slice piece stays as long as its body lies there (single player: "goes with it", corpse removal) - the body
// it was cut from (modelIndex), dead, with the cuts of that life (genericValue1 = its saberSliceSpawn at the cut)
static qboolean G_LimbBodyStaysMP(const gentity_t * ent)
{
	const gentity_t* body = NULL;
	if (ent->s.modelGhoul2 != G2_MODELPART_SLICE || !g_limbPhysics.integer || ent->s.modelIndex < 0 || ent->s.modelIndex >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	body = &g_entities[ent->s.modelIndex];
	return body->inuse && body->client && body->health <= 0 && body->saberSliceCount > 0 && body->saberSliceSpawn == ent->genericValue1
		? qtrue : qfalse;
}

static void LimbThink(gentity_t * ent)
{
	float origin = 0.09f;
	float bounce = 1.3f;

	switch (ent->s.modelGhoul2)
	{
	case G2_MODELPART_HEAD:
		origin = 0.08f;
		bounce = 1.4f;
		break;
	case G2_MODELPART_WAIST:
		origin = 0.1f;
		bounce = 1.2f;
		break;
	case G2_MODELPART_LARM:
	case G2_MODELPART_RARM:
	case G2_MODELPART_RHAND:
	case G2_MODELPART_LLEG:
	case G2_MODELPART_RLEG:
	default:
		break;
	}

	if (ent->speed < level.time)
	{
		if (G_LimbBodyStaysMP(ent))
		{
			ent->speed = level.time + 500;
		}
		else
		{
			SHR_SET_THINK(ent, G_FreeEntity);
			ent->nextthink = level.time;
			return;
		}
	}

	if (g_limbPhysics.integer && ent->enemy && ent->enemy->inuse && level.time >= ent->attackDebounceTime)
	{
		// alert people that I am a piece of one of their friends (as single player: once per 100 ms)
		AddSightEvent(ent->enemy, ent->SHR_currentOrigin, 384, AEL_DISCOVERED, 0.0f);
		ent->attackDebounceTime = level.time + 100;
	}

	if (ent->s.heldByClient && ent->genericValue2 <= level.time)
	{
		ent->s.heldByClient = 0; // the grip has ended (its holder let go or died): the clients see it free again
	}
	if (ent->genericValue5 <= level.time && ent->genericValue2 <= level.time) // (not while it is held in a grip: G_LimbHoldMP)
	{
		const float gravity = 3.0f;
		float hardest = 0.0f;
		vec3_t limb_was = { 0 }, hit_at = { 0 }, hit_normal = { 0 };
		VectorCopy(ent->r.currentOrigin, limb_was);
		//this will be every frame by standard, but we want to compensate in case sv_fps is not 20.
		if (G_LimbBodyThink(ent, &hardest, hit_at, hit_normal))
		{
			// DH 2026-12-04: a body with its real shape (g_limbbody.c, g_limbBody)
			if (ent->think != LimbThink)
			{
				return; // (it fell out of the world)
			}
			G_LimbWaterMP(ent, limb_was);
			if (hardest >= 150.0f)
			{
				trace_t thud;
				memset(&thud, 0, sizeof thud);
				VectorCopy(hit_at, thud.endpos);
				VectorCopy(hit_normal, thud.plane.normal);
				thud.entityNum = ENTITYNUM_WORLD;
				LimbThud(ent, &thud, hardest);
			}
		}
		else if (g_limbPhysics.integer)
		{
			G_LimbPhysMP(ent); // DH 2026-11-30: like a thing, not a hop
		}
		else
		{
			G_RunExPhys(ent, gravity, origin, bounce, qtrue, NULL, 0);
		}
		ent->genericValue5 = level.time + 50;
	}

	ent->nextthink = level.time;
}

/*
==========================
G_Dismember

Spawns a flying limb entity and hides the corresponding
surfaces on the source ghoul2 model.

- Assumes ent has a valid ghoul2 when dismembering
- Handles team color on the spawned limb
- Uses enemy saber motion to bias limb velocity when available
==========================
*/
// (2026-12-23) a cut has taken this limb, or the one it hangs on (SP G_Dismember: the surface's NODESCENDANTS flag, G_LimbLost).
// Not asked for by "is the surface off": a skin has the surface itself off when the arm it shows is one of the parts under it
// (anakin/ep2: r_arm off, r_arm_ep2 drawn), and such an arm could not be cut off at all
static qboolean G_LimbGone(const gentity_t * ent, const int limb_type)
{
	static const char* const chain[][3] =
	{
		{ "head", "torso", NULL },{ "torso", NULL, NULL },{ "l_arm", "torso", NULL },{ "r_arm", "torso", NULL },
		{ "r_hand", "r_arm", "torso" },{ "l_leg", NULL, NULL },{ "r_leg", NULL, NULL },{ "l_hand", "l_arm", "torso" },
	};
	const int limb = limb_type - G2_MODELPART_HEAD;

	if (limb < 0 || limb >= (int)ARRAY_LEN(chain))
	{
		return qfalse;
	}
	for (int i = 0; i < 3 && chain[limb][i]; i++)
	{
		for (int variant = -1; variant < 8; variant++) // (as BG_GetRootSurfNameWithVariant: the name, then with a to h)
		{
			const int off = trap->G2API_GetSurfaceRenderStatus(ent->ghoul2, 0,
				variant < 0 ? chain[limb][i] : va("%s%c", chain[limb][i], 'a' + variant));

			if (off != -1 && off & 0x00000100) // G2SURFACEFLAG_NODESCENDANTS
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// DH 2026-12-03 (as single player 9782711): a held body that is cut through the trunk - whoever holds it (Force Grip,
// Force Grasp) holds the cut-off upper half from then on, as a part in the grip (w_force.c DoGripLimbMP), and the body
// - pelvis and legs - is let go and falls limp. (The pelvis side of a cut is the body's entity and the grip holds the
// entity: it stayed in the air with the legs and the upper half fell.) g_gripKeepsTop 0 = the legs stay, as before.
static void G_HeldBodyGripToPieceMP(const gentity_t * ent, const gentity_t * piece)
{
	qboolean handed = qfalse;
	float speed = 0.0f;
	int i;

	if (!g_gripKeepsTop.integer || !ent || !ent->client || !piece)
	{
		return;
	}
	for (i = 0; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		gentity_t* holder = &g_entities[i];
		if (!holder->inuse || !holder->client || holder == ent
			|| holder->s.number >= MAX_CLIENTS || holder->r.svFlags & SVF_BOT)
		{
			continue; // (DH 2026-12-04: players only, as 8e07421 takes parts and bodies: an NPC or bot that holds him keeps
			// the body - dead now, its grip ends -; s.heldByClient has room for client numbers only)
		}
		if (holder->client->ps.fd.forcePowersActive & 1 << FP_GRIP && holder->client->ps.fd.forceGripentity_num == ent->s.number)
		{
			holder->client->ps.fd.forceGripentity_num = piece->s.number; // (held from his next frame on, as a part he took up)
			handed = qtrue;
		}
		if (holder->client->ps.fd.forcePowersActive & 1 << FP_GRASP && holder->client->graspEntityNum == ent->s.number + 1)
		{
			holder->client->graspEntityNum = piece->s.number + 1;
			handed = qtrue;
		}
	}
	if (!handed)
	{
		return;
	}
	// the body is let go, as the grip lets a body go (WP_ForcePowerStop: its own move again), and falls limp - one who was
	// alive in the grip until this cut has no ragdoll yet: it fell in the pose of the grip and came down standing
	ent->client->ps.forceGripChangeMovetype = PM_NORMAL;
	ent->client->ps.userInt3 &= ~(1 << FLAG_RAGHELD);
	ent->client->ps.eFlags |= EF_RAG;
	speed = VectorLength(ent->client->ps.velocity);
	if (speed > 500.0f)
	{
		VectorScale(ent->client->ps.velocity, 500.0f / speed, ent->client->ps.velocity);
	}
}

void G_Dismember(const gentity_t * ent, const gentity_t * limb_bone, vec3_t point, const int hit_loc)
{
	vec3_t new_point = { 0 }, dir = { 0 }, vel = { 0 };
	char limb_name[MAX_QPATH] = { 0 };
	char new_bolt[MAX_QPATH] = { 0 };
	char stub_cap_name[MAX_QPATH] = { 0 };

	int old_team = TEAM_FREE;

	// ------------------------------------------------------------
	// Safety: ent and ent->ghoul2 must exist
	// ------------------------------------------------------------
	if (ent == NULL)
	{
		Com_Printf("G_Dismember: ent is NULL\n");
		return;
	}

	if (ent->ghoul2 == NULL)
	{
		Com_Printf("G_Dismember: ent->ghoul2 is NULL for ent %d\n", ent->s.number);
		return;
	}

	// (2026-12-22) as SP (G_DoDismemberment) and as a saber hit here (G_CheckForDismemberment): only a humanoid loses a limb, and the
	// wampa his arm. A wampa or rancor that killed a howler or a tauntaun tore a limb off it as well: such a skeleton has not the
	// bone the limb turns around, and every client dropped to the menu ("Bad boltindex (-1) trying to SetNewOrigin")
	if (ent->client != NULL && !BG_AnimSetIsHumanoidLike(ent->localAnimIndex)
		&& ent->client->NPC_class != CLASS_PROTOCOL && ent->client->NPC_class != CLASS_WAMPA)
	{
		return;
	}

	if (ent->client != NULL)
	{
		old_team = ent->client->sess.sessionTeam;
	}

	// ------------------------------------------------------------
	// Resolve limb and stub surface names based on limb_type
	// ------------------------------------------------------------
	if (hit_loc == G2_MODELPART_HEAD)
	{
		Q_strncpyz(limb_name, "head", sizeof(limb_name));
		Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof(stub_cap_name));
	}
	else if (hit_loc == G2_MODELPART_WAIST)
	{
		Q_strncpyz(limb_name, "torso", sizeof(limb_name));
		Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof(stub_cap_name));
	}
	else if (hit_loc == G2_MODELPART_LARM)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_arm", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "torso", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_arm", new_bolt);
	}
	else if (hit_loc == G2_MODELPART_RARM)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_arm", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "torso", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_arm", new_bolt);
	}
	else if (hit_loc == G2_MODELPART_RHAND)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_hand", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_arm", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_hand", new_bolt);
	}
	else if (hit_loc == G2_MODELPART_LHAND)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_hand", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_arm", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_hand", new_bolt);
	}
	else if (hit_loc == G2_MODELPART_LLEG)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_leg", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "hips", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_leg", new_bolt);
	}
	else // 2026-11-10 (audit): the "else if (limb_type == G2_MODELPART_RLEG)" branch here was the same code; merged
	{
		// Default to right leg (matches client behaviour)
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_leg", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "hips", new_bolt, sizeof(new_bolt));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_leg", new_bolt);
	}

	// If the limb is already gone, don't spawn another
	if (G_LimbGone(ent, hit_loc) || trap->G2API_GetSurfaceRenderStatus(ent->ghoul2, 0, limb_name) == -1)
	{
		return;
	}

	// ------------------------------------------------------------
	// Spawn the limb entity
	// ------------------------------------------------------------
	VectorCopy(point, new_point);

	gentity_t* limb = G_Spawn();
	if (limb == NULL)
	{
		Com_Printf("G_Dismember: G_Spawn failed\n");
		return;
	}

	limb->classname = "playerlimb";

	G_SetOrigin(limb, new_point);
	VectorCopy(new_point, limb->s.pos.trBase);

	limb->think = LimbThink;
	limb->touch = LimbTouch;
	limb->speed = level.time + Q_irand(8000, 16000);
	limb->nextthink = level.time + FRAMETIME;

	limb->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	limb->r.contents = CONTENTS_TRIGGER;
	limb->physicsObject = qtrue;

	VectorSet(limb->r.mins, -6.0f, -6.0f, -3.0f);
	VectorSet(limb->r.maxs, 6.0f, 6.0f, 6.0f);

	limb->s.g2radius = 200;
	limb->s.eType = ET_GENERAL;
	limb->s.weapon = G2_MODEL_PART;
	limb->s.modelGhoul2 = hit_loc;
	limb->s.modelIndex = ent->s.number;
	limb->s.iModelScale = ent->s.iModelScale; // (2026-12-22, as SP: a youngling's arm grew to a grown-up's the moment it was cut off)
	limb->enemy = ent->enemy; // its sight event (LimbThink): whoever killed one of theirs

	if (ent->client == NULL)
	{
		limb->s.modelIndex = -1;
		limb->s.otherentityNum2 = ent->s.number;
	}

	VectorClear(limb->s.apos.trDelta);

	if (ent->client != NULL)
	{
		VectorCopy(ent->client->ps.viewangles, limb->r.currentAngles);
		VectorCopy(ent->client->ps.viewangles, limb->s.apos.trBase);
	}
	else
	{
		VectorCopy(ent->r.currentAngles, limb->r.currentAngles);
		VectorCopy(ent->r.currentAngles, limb->s.apos.trBase);
	}

	// ------------------------------------------------------------
	// ExPhys setup and initial velocity
	// ------------------------------------------------------------
	limb->epGravFactor = 0;
	VectorClear(limb->epVelocity);

	VectorSubtract(point, ent->r.currentOrigin, dir);
	VectorNormalize(dir);

	if (ent->client != NULL)
	{
		VectorCopy(ent->client->ps.velocity, vel);
	}
	else
	{
		VectorCopy(ent->s.pos.trDelta, vel);
	}

	// (2026-12-23) one a cutscene's script cut off flies as far as in single player (G_Dismember: 200 units/s a hand, 150 an arm
	// or the head, 100 the rest; twice this): the camera looks where it comes to lie there
	const qboolean by_script = ent->client != NULL && ent->s.eType == ET_NPC
		&& ent->s.userInt1 & 1 << (hit_loc - G2_MODELPART_HEAD + NPC_LIMBS_CUT_SHIFT) ? qtrue : qfalse;
	const float fly = !by_script ? 80.0f : hit_loc == G2_MODELPART_RHAND || hit_loc == G2_MODELPART_LHAND ? 100.0f
		: hit_loc == G2_MODELPART_HEAD || hit_loc == G2_MODELPART_LARM || hit_loc == G2_MODELPART_RARM ? 75.0f : 50.0f;

	VectorMA(vel, fly, dir, limb->epVelocity);

	// (2026-12-20, Jace: "FP_BLAST at an NPC") the part of a body that is under way - knocked back or thrown by the blow
	// that killed him (G_DeathImpulse), falling - moves from its first frame on, as single player's part does (TR_GRAVITY
	// from the cut). With its first think FRAMETIME away it stood in the air for 100 ms where it was cut, and the rest
	// of the body flew on without it. The part of a body that stands keeps the old start.
	if (VectorLengthSquared(vel) > 150.0f * 150.0f)
	{
		limb->nextthink = level.time;
	}

	// Add some vertical velocity for head/waist
	if (!by_script && (hit_loc == G2_MODELPART_HEAD ||
		hit_loc == G2_MODELPART_WAIST))
	{
		limb->epVelocity[2] += 10.0f;
	}

	// ------------------------------------------------------------
	// Bias velocity using enemy saber motion if available
	// ------------------------------------------------------------
	if (limb_bone != NULL &&
		limb_bone->client != NULL &&
		ent != limb_bone &&
		ent->s.number != limb_bone->s.number &&
		limb_bone->client->ps.weapon == WP_SABER &&
		limb_bone->client->olderIsValid &&
		(level.time - limb_bone->client->lastSaberStorageTime) < 200)
	{
		vec3_t dif = { 0 };
		float  total_distance = 0.0f;
		const float dist_scale = 1.2f;

		// Scale down initial velocity (ExPhys vs Q3 units)
		VectorScale(limb->epVelocity, 0.4f, limb->epVelocity);

		VectorSubtract(limb_bone->client->lastSaberBase_Always,
			limb_bone->client->olderSaberBase, dif);
		total_distance = VectorNormalize(dif);

		VectorScale(dif, total_distance * dist_scale, dif);
		VectorAdd(limb->epVelocity, dif, limb->epVelocity);

		if (ent->client != NULL &&
			(ent->client->ps.torsoTimer > 0 ||
				!BG_InDeathAnim(ent->client->ps.torsoAnim)))
		{
			vec3_t pre_vel = { 0 };

			VectorCopy(limb->epVelocity, pre_vel);
			pre_vel[2] = 0.0f;
			total_distance = VectorNormalize(pre_vel);

			if (total_distance < 40.0f)
			{
				const float m_amt = 40.0f;

				limb->epVelocity[0] = pre_vel[0] * m_amt;
				limb->epVelocity[1] = pre_vel[1] * m_amt;
			}
		}
		else if (ent->client != NULL)
		{
			VectorScale(limb->epVelocity, 0.3f, limb->epVelocity);
		}
	}

	// ------------------------------------------------------------
	// Hide limb surfaces on NPCs server-side
	// ------------------------------------------------------------
	if (ent->client != NULL &&
		ent->s.eType == ET_NPC &&
		limb_name[0] &&
		stub_cap_name[0])
	{
		trap->G2API_SetSurfaceOnOff(ent->ghoul2, limb_name, 0x00000100);
		trap->G2API_SetSurfaceOnOff(ent->ghoul2, stub_cap_name, 0);
		if (G_FourArmsModel(ent) && !G_FourArmsOut(ent) && MD_RearLimb(limb_name))
		{
			trap->G2API_SetSurfaceOnOff(ent->ghoul2, MD_RearLimb(limb_name), 0x00000100);
		}
	}

	// ------------------------------------------------------------
	// Team / FFA color on the limb
	// ------------------------------------------------------------
	if (level.gametype >= GT_TEAM && ent->s.eType != ET_NPC)
	{
		switch (old_team)
		{
		case TEAM_BLUE:
			limb->s.customRGBA[0] = 0;
			limb->s.customRGBA[1] = 0;
			limb->s.customRGBA[2] = 255;
			break;

		case TEAM_RED:
			limb->s.customRGBA[0] = 255;
			limb->s.customRGBA[1] = 0;
			limb->s.customRGBA[2] = 0;
			break;

		default:
			limb->s.customRGBA[0] = ent->s.customRGBA[0];
			limb->s.customRGBA[1] = ent->s.customRGBA[1];
			limb->s.customRGBA[2] = ent->s.customRGBA[2];
			limb->s.customRGBA[3] = ent->s.customRGBA[3];
			break;
		}
	}
	else
	{
		limb->s.customRGBA[0] = ent->s.customRGBA[0];
		limb->s.customRGBA[1] = ent->s.customRGBA[1];
		limb->s.customRGBA[2] = ent->s.customRGBA[2];
		limb->s.customRGBA[3] = ent->s.customRGBA[3];
	}

	G_LimbBodyStart(limb, (gentity_t*)ent, NULL, -1, NULL); // (DH 2026-12-04: its points, from the body's skeleton as it is now)
	trap->LinkEntity((sharedEntity_t*)limb);
	G_JoltRagLimbCut(ent, hit_loc); // (its ragdoll's part is gone: g_ragphys.c)
	if (hit_loc == G2_MODELPART_WAIST)
	{
		G_HeldBodyGripToPieceMP(ent, limb); // (DH 2026-12-03: the upper half stays in the grip)
	}
}

static int G_GetHitQuad(const gentity_t * self, vec3_t hitloc)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	int hit_loc = 0;

	if (self->client)
	{
		G_BodyModelPlace(self, cl_eye);
		cl_eye[2] += self->client->ps.viewheight;
	}
	else
	{
		VectorCopy(self->s.pos.trBase, cl_eye);
		cl_eye[2] += 16;
	}

	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);

	if (self->client)
	{
		fwdangles[1] = self->client->ps.viewangles[1];
	}
	else
	{
		fwdangles[1] = self->s.apos.trBase[1];
	}
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (zdiff > 0)
	{
		if (rightdot > 0.3)
		{
			hit_loc = G2_MODELPART_RARM;
		}
		else if (rightdot < -0.3)
		{
			hit_loc = G2_MODELPART_LARM;
		}
		else
		{
			hit_loc = G2_MODELPART_HEAD;
		}
	}
	else if (zdiff > -20)
	{
		if (rightdot > 0.1)
		{
			hit_loc = G2_MODELPART_RARM;
		}
		else if (rightdot < -0.1)
		{
			hit_loc = G2_MODELPART_LARM;
		}
		else
		{
			hit_loc = G2_MODELPART_HEAD;
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			hit_loc = G2_MODELPART_RLEG;
		}
		else
		{
			hit_loc = G2_MODELPART_LLEG;
		}
	}

	return hit_loc;
}

int gGAvoidDismember = 0;

void UpdateClientRenderBolts(gentity_t * self, vec3_t render_origin, vec3_t render_angles);

/*
==============================================================================
Saber slice (Jedi Survivor style cuts at the saber contact point)

A killing saber hit cuts the body along the plane the blade swept through,
exactly where it touched. The cut is tied to the nearest bone (anchor) and
sent to the clients on the flying piece: an ET_GENERAL G2_MODEL_PART entity
with modelGhoul2 G2_MODELPART_SLICE, modelIndex = the body, generic1 = the
anchor bone, origin2 + angles2[0] = the plane in that bone's space,
angles2[1] + [2] = who goes with the cut-away side (G_SaberSliceOwners) and
frame = which of the body's cuts it is (+1). The cgame copies the body for
the piece and cuts both (cg_ents.c, cg_players.c).

g_saberSlice 0 brings back the old limb dismemberment. Guns never use this.
==============================================================================
*/
static struct
{
	int victim;
	int time;
	vec3_t point;
	vec3_t swing;
	vec3_t blade;
	float reach; // the point is on the blade, and the blade as wide as this for a hit
} s_saberSliceHit = { ENTITYNUM_NONE, 0,{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 }, 0 };

// w_saber.c: remember the blade of a saber hit, just before G_Damage
void G_SaberSliceSetHit(const gentity_t * victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir, const float reach)
{
#endif
	if (!victim)
	{
		return;
	}
	s_saberSliceHit.victim = victim->s.number;
	s_saberSliceHit.time = level.time;
	VectorCopy(point, s_saberSliceHit.point);
	VectorCopy(swing_dir, s_saberSliceHit.swing);
	VectorCopy(blade_dir, s_saberSliceHit.blade);
#ifdef SP_GAME
}

static cvar_t* G_SaberSliceCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_saberSlice", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// DH 2026-12-03: g_saberSliceGone 1 - a part of the body an earlier cut took away is not cut again (0 = as before)
static cvar_t* G_SaberSliceGoneCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_saberSliceGone", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// bone position and matrix the way the game sees the body
static qboolean G_SaberSliceBoltMatrix(gentity_t * ent, const int bolt, mdxaBone_t * matrix)
{
	if (bolt < 0)
	{
		return qfalse;
	}
	// the yaw the cgame draws the body with (it writes ps.legsYaw every frame)
	const vec3_t angles = { 0, ent->client ? ent->client->ps.legsYaw : ent->currentAngles[YAW], 0 };
	vec3_t origin = {};
	VectorCopy(ent->currentOrigin, origin);
	if (ent->client && ent->s.modelScale[2] && ent->s.modelScale[2] != 1.0f)
	{
		origin[2] += 24 * (ent->s.modelScale[2] - 1); // the cgame draws scaled characters this much higher
	}
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, matrix, angles, origin,
		level.time, nullptr, ent->s.modelScale);
	return qtrue;
}

static qboolean G_SaberSliceBonePos(gentity_t * ent, const char* bone_name, vec3_t out)
{
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], bone_name);
	mdxaBone_t matrix = {};
	if (!G_SaberSliceBoltMatrix(ent, bolt, &matrix))
	{
		return qfalse;
	}
	vec3_t pos = {};
	gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, pos);
	VectorCopy(pos, out);
	return qtrue;
}

static float G_SaberSliceSegmentDist(const vec3_t p, const vec3_t a, const vec3_t b, float* t_out)
{
#else
	s_saberSliceHit.reach = reach;
}

// player_die: this victim was just hit by a saber that will cut it (G_SaberSlice), so its skeleton is not moved into
// the death animation before the cut is taken
qboolean G_SaberSliceHitPending(const gentity_t * victim)
{
	return g_saberSlice.integer && victim && s_saberSliceHit.victim == victim->s.number
		&& level.time - s_saberSliceHit.time <= 150 ? qtrue : qfalse;
}

// bone matrix the way the server traces the body (G_GetDismemberBolt, saber collision)
static qboolean G_SaberSliceBoltMatrix(const gentity_t * ent, const int bolt, mdxaBone_t * matrix)
{
	vec3_t angles = { 0 }, origin = { 0 };
	if (bolt < 0 || !ent->client)
	{
		return qfalse;
	}
	VectorSet(angles, 0, ent->client->ps.viewangles[YAW], 0);
	G_BodyModelPlace(ent, origin);
	trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, matrix, angles, origin, level.time, NULL, (float*)ent->modelScale);
	return qtrue;
}

static qboolean G_SaberSliceBonePos(const gentity_t * ent, const char* bone_name, vec3_t out)
{
	mdxaBone_t matrix = { 0 };
	const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, bone_name);
	if (!G_SaberSliceBoltMatrix(ent, bolt, &matrix))
	{
		return qfalse;
	}
	out[0] = matrix.matrix[0][3];
	out[1] = matrix.matrix[1][3];
	out[2] = matrix.matrix[2][3];
	return qtrue;
}

static float G_SaberSliceSegmentDist(const vec3_t p, const vec3_t a, const vec3_t b)
{
#endif
	vec3_t ab = { 0 }, ap = { 0 }, closest = { 0 };
	VectorSubtract(b, a, ab);
	VectorSubtract(p, a, ap);
	const float len_sq = DotProduct(ab, ab);
	float t = len_sq > 0.001f ? DotProduct(ap, ab) / len_sq : 0.0f;
#ifdef SP_GAME
	t = Com_Clamp(0.0f, 1.0f, t);
	VectorMA(a, t, ab, closest);
	if (t_out)
	{
		*t_out = t;
	}
	return Distance(p, closest);
}

// every skeleton is cut where the cut table (tr_types.h SaberSlice_Seg) knows its bones; not vehicles,
// the AT-ST or objects (DH 2026-10-31: saber cuts for every model)
// the wampa or rancor that died while holding a victim (player_die drops the victim before the death cut, so its count is
// already 0 there): no saber slice for it either
static const gentity_t* s_noSliceDying = nullptr;
struct NoSliceDyingGuard // restores s_noSliceDying when the function that set it returns
{
	const gentity_t* saved;
	explicit NoSliceDyingGuard(const gentity_t* ent) : saved(s_noSliceDying) { s_noSliceDying = ent; }
	~NoSliceDyingGuard() { s_noSliceDying = saved; }
	NoSliceDyingGuard(const NoSliceDyingGuard&) = delete;
	NoSliceDyingGuard& operator=(const NoSliceDyingGuard&) = delete;
};
#else
	if (t < 0.0f)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	VectorMA(a, t, ab, closest);
	return Distance(p, closest);
}
#endif

#include "game/md_forcecrush.h"

// every skeleton is cut where the cut table (tr_types.h SaberSlice_Seg) knows its bones; not vehicles,
// the AT-ST or objects (DH 2026-10-31: saber cuts for every model)
static qboolean G_SaberSliceExcluded(const gentity_t * ent)
{
#ifdef SP_GAME
	if (ent == s_noSliceDying)
	{
#else
	if (ent->s.eType == ET_NPC && ent->s.NPC_class == CLASS_VEHICLE)
	{
#endif
		return qtrue;
	}
	// a droid without limbs that the Force crushed is drawn dented, on its side: a cut would not be where the blade was
	if (G_ForceCrushed(ent) && ForceCrush_BoxSide(ent->client->NPC_class))
	{
		return qtrue;
	}
#ifdef SP_GAME
	// no saber slice while a wampa or rancor holds someone: not the creature that holds a victim, not the one it holds;
	// they get the classic limb cuts (DH 2026-11-11)
	if (((ent->client->NPC_class == CLASS_WAMPA || ent->client->NPC_class == CLASS_RANCOR) && ent->count && ent->activator)
		|| ent->client->ps.eFlags & (EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR))
	{
#else
	// as SP (DH 2026-11-11): no saber slice while a wampa or rancor holds someone - not on the one holding, not on the
	// one held; they get the classic limb cuts (2026-12-16)
	if (ent->client->monsterHold || ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER
		|| ((ent->client->NPC_class == CLASS_RANCOR || ent->client->NPC_class == CLASS_WAMPA) && ent->count && ent->activator))
	{
#endif
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_OBJECT:
		return qtrue;
	default:
#ifdef SP_GAME
		return qfalse;
#else
		return ent->client->pers.botclass == BCLASS_OBJECT ? qtrue : qfalse;
#endif
	}
	}

// a droid is cut metal: hot metal cut face, sparks (DH 2026-10-31)
static qboolean G_SaberSliceIsMetal(const gentity_t * ent)
{
	if (G_FourArmsModel(ent))
	{
		return qtrue; // (General Grievous)
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1:
	case CLASS_MARK2: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_REMOTE: case CLASS_SENTRY: case CLASS_DROIDEKA: case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID: case CLASS_GALAKMECH:
		return qtrue;
	default:
#ifndef SP_GAME
		break;
	}
	// droid bots too (their NPC class isn't set)
	switch (ent->client->pers.botclass)
	{
	case BCLASS_SBD: case BCLASS_BATTLEDROID: case BCLASS_GONK: case BCLASS_INTERROGATOR: case BCLASS_MARK1:
	case BCLASS_MARK2: case BCLASS_MOUSE: case BCLASS_PROBE: case BCLASS_PROTOCOL: case BCLASS_R2D2: case BCLASS_R5D2:
	case BCLASS_SEEKER: case BCLASS_SENTRY: case BCLASS_DROIDEKA: case BCLASS_ASSASSIN_DROID: case BCLASS_SABER_DROID:
	case BCLASS_GALAKMECH:
		return qtrue;
	default:
#endif
		return qfalse;
	}
}

// the cut table asks whether the body's skeleton has a bone
static int G_SaberSliceHasBone(void* ghl, const char* name)
{
#ifdef SP_GAME
	return gi.G2API_AddBolt(static_cast<CGhoul2Info*>(ghl), name) >= 0;
#else
	return trap->G2API_AddBolt(((gentity_t*)ghl)->ghoul2, 0, name) >= 0;
#endif
}

#ifdef SP_GAME
#include "game/g_limbbody.h" // the cut-off parts as bodies (g_limbBody)

/*
==============================================================================
Force Crush (2026-12-23, shared/game/md_forcecrush.h): the force grip crushes a droid instead of choking it
==============================================================================
*/

struct forceCrush_t
{
#else
/*
==============================================================================
Force Crush (2026-12-23, shared/game/md_forcecrush.h): the force grip crushes a droid instead of choking it, as SP
(g_combat.cpp). The clients bend its joints (cg_players.c CG_ForceCrushPose), the server's own model here as well.
==============================================================================
*/

typedef struct
{
#endif
	qboolean held; // in the grip of one who crushes it, or it died of that
	int snaps; // so many of its limbs gave way
#ifdef SP_GAME
	int from; // and before the last one did (let go: 'held' is over, but not its snaps)
	int last; // when the last one did
#endif
	int next; // when the next one does
	int health; // what it had when it was taken
	qboolean gun; // no droid, a turret or a portable sentry (G_ForceCrushGun)
#ifdef SP_GAME
};
#else
} forceCrush_t;
#endif
static forceCrush_t s_forceCrush[MAX_GENTITIES];

void G_ForceCrushForget(const int num)
{
	if (num >= 0 && num < MAX_GENTITIES)
	{
#ifdef SP_GAME
		s_forceCrush[num] = {};
#else
		memset(&s_forceCrush[num], 0, sizeof s_forceCrush[num]);
#endif
	}
}

qboolean G_ForceCrushing(const gentity_t * droid)
{
#ifdef SP_GAME
	return droid && droid->client && s_forceCrush[droid->s.number].held ? qtrue : qfalse;
#else
	return droid && droid->client && s_forceCrush[droid->s.number].held;
#endif
}

// died of it: it stays lying as the wreck it is, no explosion on top
qboolean G_ForceCrushed(const gentity_t * droid)
{
	return G_ForceCrushing(droid) && droid->health <= 0 ? qtrue : qfalse;
}

#ifdef SP_GAME
// for the cgame: does its back give way with its limbs (md_forcecrush.h)?
qboolean G_ForceCrushBack(const gentity_t * droid, vec3_t back, vec3_t head)
{
	const forceCrush_t* c = &s_forceCrush[droid->s.number];
	if (!c->held || !c->snaps || !c->last)
	{
		return qfalse;
	}
	ForceCrush_Back(c->snaps, level.time - c->last, back, head);
	return qtrue;
}

// for the cgame: how a droid without limbs is drawn, dented or as the wreck on its side (md_forcecrush.h)
qboolean G_ForceCrushBox(const gentity_t * droid, vec3_t angles, vec3_t scale, float* up)
{
	const forceCrush_t* c = &s_forceCrush[droid->s.number];
	if (!c->last || !droid->client || !ForceCrush_BoxSide(droid->client->NPC_class)
		|| !c->held && level.time - c->last > FORCECRUSH_BLEND)
	{
		return qfalse;
	}
	*up = ForceCrush_Box(droid->client->NPC_class, c->from, c->snaps, level.time - c->last,
		droid->health > 0 ? -1 : level.time - droid->s.time, angles, scale);
	return qtrue;
}
#endif

// may self hold this one with Force Grasp? The droids the grip took before are held by everyone, the others (it could not take
// them at all) by the player. Not behind an energy shield, and not the seeker that flies with him. The flag of a closed sentry
// or a Mark II that lies down only means that shots bounce off its armour: the grasp takes it as it is (2026-12-25), the grip
// has to wait until it opens (G_ForceCrushable). A droid of his own side: by the grip's own rule, as people (ForceGrip: not
// while he has an enemy).
qboolean G_ForceGraspable(const gentity_t * self, const gentity_t * droid)
{
#ifdef SP_GAME
	if (!droid->client || !droid->NPC || !droid->s.number || droid->health <= 0 || G_ControlledByPlayer(droid)
		|| droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1
		&& droid->client->NPC_class != CLASS_MARK2 && droid->client->NPC_class != CLASS_SENTRY
		|| droid->client->ps.powerups[PW_GALAK_SHIELD]
		|| droid->client->NPC_class == CLASS_PROBE && g_standard_humanoid(const_cast<gentity_t*>(droid))) // (VjunGuard: a man)
	{
		return qfalse;
	}
	if (droid->client->playerTeam == self->client->playerTeam
		&& (droid->client->NPC_class == CLASS_SEEKER || droid->client->NPC_class == CLASS_REMOTE))
	{
#else
	if (!droid->client || !droid->NPC || droid->s.number < MAX_CLIENTS || droid->health <= 0
		|| droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1
		&& droid->client->NPC_class != CLASS_MARK2 && droid->client->NPC_class != CLASS_SENTRY
		|| droid->client->ps.powerups[PW_GALAK_SHIELD]
		|| droid->client->NPC_class == CLASS_PROBE && g_standard_humanoid((gentity_t*)droid)) // (VjunGuard: a man)
	{
		return qfalse;
	}
	if (droid->client->playerTeam == self->client->playerTeam && droid->client->playerTeam != NPCTEAM_FREE
		&& (droid->client->NPC_class == CLASS_SEEKER || droid->client->NPC_class == CLASS_REMOTE))
	{
#endif
		return qfalse;
	}
	switch (droid->client->NPC_class)
	{
	case CLASS_BATTLEDROID:
	case CLASS_SBD:
	case CLASS_ROCKETTROOPER: // (2026-12-30: a man in armour, but the armour gives way as a droid's does)
		return qtrue;
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROTOCOL:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
#ifdef SP_GAME
		return !self->s.number || G_ControlledByPlayer(self) ? qtrue : qfalse;
	default:
		if (droid->playerModel < 0 || droid->playerModel >= droid->ghoul2.size()
			|| !ForceCrush_DroidModel(droid->ghoul2[droid->playerModel].mFileName))
		{
			return qfalse;
		}
		// (a saber user's class pushes a level 1 grip away, ForceGrip)
		return self->client->ps.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2
			&& (droid->client->NPC_class == CLASS_REBORN || droid->client->NPC_class == CLASS_SHADOWTROOPER) ? qfalse : qtrue;
	}
	}
#else
		return self->s.number < MAX_CLIENTS ? qtrue : qfalse;
	default:
		return ForceCrush_DroidModel(droid->client->modelname);
}
	}
#endif

// may self crush this one? What the grasp may hold, but not while its armour is closed (the Mark I's flag only means that
// blaster shots bounce off).
qboolean G_ForceCrushable(const gentity_t * self, const gentity_t * droid)
{
	return droid->client && droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1 ? qfalse
		: G_ForceGraspable(self, droid);
}

#ifndef SP_GAME
// tells the clients how many of its limbs gave way: the angles of the bone that no skeleton has
static void G_ForceCrushSend(gentity_t * droid, const int snaps)
{
	int* const bones[4] = { &droid->s.boneIndex1, &droid->s.boneIndex2, &droid->s.boneIndex3, &droid->s.boneIndex4 };
	vec3_t* const angles[4] = { &droid->s.boneAngles1, &droid->s.boneAngles2, &droid->s.boneAngles3, &droid->s.boneAngles4 };
	const int index = G_BoneIndex(FORCECRUSH_BONE);
	int use = -1;

	for (int i = 0; i < 4; i++)
	{
		if (*bones[i] == index)
		{
			use = i;
			break;
		}
		if (!*bones[i] && use < 0)
		{
			use = i;
		}
	}
	if (use < 0)
	{
		use = 3; // (all four taken: an arm of it stops moving)
	}
	*bones[use] = index;
	VectorSet(*angles[use], (float)snaps, 0.0f, 0.0f);
	if (!droid->s.boneOrient)
	{
		droid->s.boneOrient = NEGATIVE_Z | NEGATIVE_Y << 3 | POSITIVE_X << 6;
	}
}
#endif

// bends the joints that give way with number 'snap' (all: every joint back to how it was)
static void G_ForceCrushPose(gentity_t * droid, const int snap, const qboolean back)
{
#ifdef SP_GAME
	if (droid->playerModel < 0 || droid->playerModel >= droid->ghoul2.size())
	{
		return;
	}
	CGhoul2Info* ghl = &droid->ghoul2[droid->playerModel];
	const qboolean limbs = SaberSlice_FindSeg(SABERSLICE_BONE_RTIBIA, G_SaberSliceHasBone, ghl)
		|| SaberSlice_FindSeg(SABERSLICE_BONE_EXTRA1, G_SaberSliceHasBone, ghl) ? qtrue : qfalse;
#else
	G_ForceCrushSend(droid, back ? 0 : snap);
	if (!droid->ghoul2)
	{
		return;
	}
	const qboolean limbs = SaberSlice_FindSeg(SABERSLICE_BONE_RTIBIA, G_SaberSliceHasBone, droid)
		|| SaberSlice_FindSeg(SABERSLICE_BONE_EXTRA1, G_SaberSliceHasBone, droid) ? qtrue : qfalse;
#endif
	const qboolean box = ForceCrush_BoxSide(droid->client->NPC_class) ? qtrue : qfalse;
	for (int i = 0; i < FORCECRUSH_JOINTS; i++)
	{
#ifdef SP_GAME
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, ghl);
#else
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, droid);
#endif
		vec3_t bend = { 0 };
		if (!seg || (forceCrushJoints[i].when ? box : limbs) || !ForceCrush_Bend(i, snap, bend)
			|| !back && forceCrushJoints[i].when && forceCrushJoints[i].when != snap)
		{
			continue;
		}
		if (back)
		{
			VectorClear(bend);
		}
#ifdef SP_GAME
		gi.G2API_SetBoneAngles(ghl, seg->bone, bend, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr,
			FORCECRUSH_BLEND, level.time);
#else
		trap->G2API_SetBoneAngles(droid->ghoul2, 0, seg->bone, bend, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, FORCECRUSH_BLEND, level.time);
#endif
	}
}

void G_ForceCrushStart(gentity_t * droid)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];
	c->held = qtrue;
#ifdef SP_GAME
	c->snaps = c->from = 0;
	c->last = 0;
#else
	c->snaps = 0;
#endif
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = droid->health;
	if (droid->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		extern void jet_fly_stop(gentity_t* self); // NPC_utils.c
		jet_fly_stop(droid); // (the grip holds him up now)
	}
#ifdef SP_GAME
	G_SoundOnEnt(droid, CHAN_BODY, "sound/weapons/force/force_crush_start.mp3");
#else
	G_EntitySound(droid, CHAN_BODY, G_SoundIndex("sound/weapons/force/force_crush_start.mp3")); // (stays with it, as SP)
#endif
}

// let go: one that still lives gets its limbs straight again
void G_ForceCrushEnd(gentity_t * droid)
{
	if (G_ForceCrushing(droid) && droid->health > 0)
	{
#ifdef SP_GAME
		forceCrush_t* c = &s_forceCrush[droid->s.number];
#endif
		G_ForceCrushPose(droid, FORCECRUSH_LIMBS, qtrue);
#ifdef SP_GAME
		c->held = qfalse;
		c->from = c->snaps;
		c->snaps = 0;
		c->last = c->last ? level.time : 0;
#else
		G_ForceCrushForget(droid->s.number);
#endif
	}
}

// every frame it is held. qfalse: it is a wreck now
qboolean G_ForceCrushThink(gentity_t * self, gentity_t * droid, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];
#ifndef SP_GAME
	vec3_t spot = { 0 }, out = { 0 };
	const saberSliceSeg_t* seg = NULL;
#endif

	if (droid->health <= 0)
	{
		return qfalse;
	}
#ifdef SP_GAME
	droid->painDebounceTime = level.time + 2000;
#else
	droid->pain_debounce_time = level.time + 2000;
#endif
	if ((g_standard_humanoid(droid) || droid->client->NPC_class == CLASS_ROCKETTROOPER) && grip_level > FORCE_LEVEL_1)
	{
#ifdef SP_GAME
		NPC_SetAnim(droid, SETANIM_BOTH, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); // limp
#else
		G_SetAnim(droid, NULL, SETANIM_BOTH, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0); // limp
#endif
	}
	if (level.time < c->next)
	{
		return qtrue;
	}
#ifdef SP_GAME
	c->last = level.time;
#endif
	c->next = level.time + ForceCrush_Time(grip_level);
#ifdef SP_GAME
	c->from = c->snaps++;

	// where: at the joint that gives way, on a droid without limbs anywhere on its body
	vec3_t spot = {}, out = { 0, 0, 1 };
	const saberSliceSeg_t* seg = nullptr;
	for (int i = 0; i < FORCECRUSH_JOINTS && !seg; i++)
	{
#else
	c->snaps++;

	// where: at the joint that gives way, on a droid without limbs anywhere on its body
	for (int i = 0; i < FORCECRUSH_JOINTS && !seg && droid->ghoul2; i++)
	{
#endif
		if (forceCrushJoints[i].when == (c->snaps - 1) % FORCECRUSH_LIMBS + 1)
		{
#ifdef SP_GAME
			seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, &droid->ghoul2[droid->playerModel]);
#else
			seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, droid);
#endif
		}
	}
	if (!seg || !G_SaberSliceBonePos(droid, seg->bone, spot))
	{
		VectorCopy(droid->SHR_currentOrigin, spot);
		spot[0] += Q_flrand(-0.6f, 0.6f) * droid->SHR_maxs[0];
		spot[1] += Q_flrand(-0.6f, 0.6f) * droid->SHR_maxs[1];
		spot[2] += Q_flrand(-0.3f, 0.6f) * droid->SHR_maxs[2];
	}
	VectorSubtract(spot, droid->SHR_currentOrigin, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
#ifdef SP_GAME
		G_PlayEffect(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushPose(droid, c->snaps, qfalse);
	}
	else
	{
		c->last = 0; // (a weak grip bends nothing)
	}
	G_PlayEffect(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	// (2026-12-25) dennis's metal stress sounds: the next of the five each time, not every droid begins with the same one.
	// CHAN_AUTO: they last longer than the time between two of them, none may cut off the one before or the start sound
	G_SoundOnEnt(droid, CHAN_AUTO,
		va("sound/weapons/force/force_crush_metal_stress_%d.mp3", (droid->s.number + c->snaps) % 5 + 1));
#else
		G_PlayEffectID(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushPose(droid, c->snaps, qfalse);
	}
	G_PlayEffectID(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	// (2026-12-25) dennis's metal stress sounds: the next of the five each time, not every droid begins with the same one.
	// CHAN_AUTO: they last longer than the time between two of them, none may cut off the one before or the start sound
	G_EntitySound(droid, CHAN_AUTO,
		G_SoundIndex(va("sound/weapons/force/force_crush_metal_stress_%d.mp3", (droid->s.number + c->snaps) % 5 + 1)));
#endif

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG
		&& !(droid->flags & (FL_GODMODE | FL_UNDYING)))
	{
		// the last one: a wreck, whatever the difficulty and the place it hits take off the damage
		droid->health = 1;
		damage = 20;
	}
#ifdef SP_GAME
	G_Damage(droid, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#else
	G_Damage(droid, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
#endif
	return droid->inuse && droid->health > 0 ? qtrue : qfalse;
}

#ifdef SP_GAME
// --- The guns (g_turret.cpp G_ForceCrushGun): the grip wrenches one around where it hangs until it blows up. ---
extern qboolean G_ForceCrushGun(const gentity_t * self, const gentity_t * gun);
extern void G_ForceCrushGunPose(gentity_t * gun, int snaps);
#else
// --- The guns (as SP): the grip wrenches a turret or a portable sentry around where it is until it blows up. ---
extern qboolean G_ForceCrushTurret(const gentity_t * self, const gentity_t * gun); // g_turret_G2.c
extern void G_ForceCrushTurretPose(gentity_t * gun, int snaps);
extern qboolean G_ForceCrushSentry(const gentity_t * self, const gentity_t * gun); // g_items.c

// players only
static qboolean G_ForceCrushGun(const gentity_t * self, const gentity_t * gun)
{
	return gun->inuse && !gun->client && gun->die && gun->health > 0 && gun->takedamage && self->s.number < MAX_CLIENTS
		&& (G_ForceCrushTurret(self, gun) || G_ForceCrushSentry(self, gun)) ? qtrue : qfalse;
}
#endif

static void ForceCrush_GunMiddle(const gentity_t * gun, vec3_t middle)
{
	for (int i = 0; i < 3; i++)
	{
		middle[i] = gun->SHR_currentOrigin[i] + (gun->SHR_mins[i] + gun->SHR_maxs[i]) * 0.5f;
	}
}

#ifndef SP_GAME
static void ForceCrush_Eye(const gentity_t * self, vec3_t eye)
{
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
}
#endif

// is it in his reach, with nothing in between?
qboolean G_ForceCrushGunSeen(const gentity_t * self, const gentity_t * gun)
{
#ifdef SP_GAME
	vec3_t middle = {};
	trace_t tr;
#else
	vec3_t eye = { 0 }, middle = { 0 };
	trace_t tr = { 0 };
	ForceCrush_Eye(self, eye);
#endif
	ForceCrush_GunMiddle(gun, middle);
#ifdef SP_GAME
	if (Distance(self->client->renderInfo.eyePoint, middle) > FORCECRUSH_GUN_DIST)
	{
		return qfalse;
	}
	gi.trace(&tr, self->client->renderInfo.eyePoint, vec3_origin, vec3_origin, middle, self->s.number, MASK_SHOT,
		static_cast<EG2_Collision>(0), 0);
#else
	if (Distance(eye, middle) > FORCECRUSH_GUN_DIST)
	{
		return qfalse;
	}
	trap->Trace(&tr, eye, NULL, NULL, middle, self->s.number, MASK_SHOT, qfalse, 0, 0);
#endif
	return tr.fraction == 1.0f || tr.entityNum == gun->s.number ? qtrue : qfalse;
}

// the gun he looks at, or the one nearest to his aim as long as there is nobody straight ahead and no enemy nearer to it
gentity_t* G_ForceCrushGunAim(const gentity_t * self)
{
#ifdef SP_GAME
	const float* eye = self->client->renderInfo.eyePoint;
	vec3_t forward = {}, end = {}, dir = {};
	trace_t tr;
#else
	vec3_t eye = { 0 }, forward = { 0 }, end = { 0 }, dir = { 0 };
	trace_t tr = { 0 };
#endif
	gentity_t* best = NULL;
	float best_dot = FORCECRUSH_GUN_AIM;

#ifndef SP_GAME
	if (self->s.number >= MAX_CLIENTS)
	{
		return NULL;
	}
	ForceCrush_Eye(self, eye);
#endif

	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorMA(eye, FORCECRUSH_GUN_DIST, forward, end);
#ifdef SP_GAME
	gi.trace(&tr, eye, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
#endif
	if (tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD)
	{
		if (g_entities[tr.entityNum].client)
		{
			return NULL;
		}
		if (G_ForceCrushGun(self, &g_entities[tr.entityNum]))
		{
			return &g_entities[tr.entityNum];
		}
	}
#ifdef SP_GAME
	if (self->enemy && self->enemy->client && self->enemy->health > 0)
	{
		VectorSubtract(self->enemy->client->renderInfo.torsoPoint, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) > best_dot)
		{
			best_dot = DotProduct(dir, forward);
		}
	}
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!PInUse(i) || ent->client || !G_ForceCrushGun(self, ent))
		{
#else
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!G_ForceCrushGun(self, ent))
		{
#endif
			continue;
		}
		ForceCrush_GunMiddle(ent, dir);
		VectorSubtract(dir, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) > best_dot && G_ForceCrushGunSeen(self, ent))
		{
			best_dot = DotProduct(dir, forward);
			best = ent;
		}
	}
	return best;
		}

#ifndef SP_GAME
static void G_ForceCrushGunPose(gentity_t * gun, const int snaps)
{
	if (gun->s.bolt1)
	{
		G_ForceCrushSend(gun, snaps); // a sentry: the clients aim it, they wrench it too (cg_turret.c)
	}
	else
	{
		G_ForceCrushTurretPose(gun, snaps);
	}
}
#endif

void G_ForceCrushGunStart(gentity_t * gun)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
#ifdef SP_GAME
	* c = {};
#else
	memset(c, 0, sizeof * c);
#endif
	c->gun = qtrue;
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = gun->health;
#ifndef SP_GAME
	if (!gun->s.bolt1)
	{
#endif
		// it stops turning
		EvaluateTrajectory(&gun->s.apos, level.time, gun->SHR_currentAngles);
		G_SetAngles(gun, gun->SHR_currentAngles);
#ifdef SP_GAME
		gun->s.loopSound = 0;
		G_Sound(gun, G_SoundIndex("sound/movers/objects/walkway_creak.mp3"));
#else
	}
	gun->s.loopSound = 0;
	G_Sound(gun, CHAN_BODY, G_SoundIndex("sound/movers/objects/walkway_creak.mp3"));
#endif
}

qboolean G_ForceCrushingGun(const gentity_t * gun)
{
	return s_forceCrush[gun->s.number].gun;
}

#ifdef SP_GAME
// let go: qfalse, it was no gun. One that is still whole aims again.
qboolean G_ForceCrushGunEnd(gentity_t * gun)
{
	if (!G_ForceCrushingGun(gun) && (gun->client || gun->s.weapon != WP_TURRET || !gun->ghoul2.size())) // (or: from a savegame)
	{
		return qfalse;
	}
#else
// let go: one that is still whole aims again
void G_ForceCrushGunEnd(gentity_t * gun)
{
	if (G_ForceCrushingGun(gun))
	{
#endif
		G_ForceCrushForget(gun->s.number);
		if (gun->inuse && gun->health > 0)
		{
			G_ForceCrushGunPose(gun, 0);
		}
#ifdef SP_GAME
		return qtrue;
#else
	}
#endif
}

// every frame it is held. qfalse: it is gone
qboolean G_ForceCrushGunThink(gentity_t * self, gentity_t * gun, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
	vec3_t spot = { 0 }, out = { 0 };

	if (!gun->inuse || gun->health <= 0)
	{
		return qfalse;
	}
	if (gun->nextthink > 0 && gun->nextthink < level.time + 200)
	{
		gun->nextthink = level.time + 200; // it does not aim and shoot meanwhile
	}
#ifndef SP_GAME
	if (gun->s.bolt1)
	{
		gun->s.fireflag = 0;
	}
#endif
	if (level.time < c->next)
	{
		return qtrue;
	}
	c->next = level.time + ForceCrush_Time(grip_level);
	c->snaps++;

	ForceCrush_GunMiddle(gun, spot);
	for (int i = 0; i < 3; i++)
	{
		spot[i] += Q_flrand(-0.4f, 0.4f) * (gun->SHR_maxs[i] - gun->SHR_mins[i]);
	}
#ifdef SP_GAME
	VectorSubtract(self->client->renderInfo.eyePoint, spot, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffect(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushGunPose(gun, c->snaps);
	}
	G_Sound(gun, G_SoundIndex(c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3" : "sound/movers/objects/beamcreak.mp3"));
#else
	ForceCrush_Eye(self, out);
	VectorSubtract(out, spot, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffectID(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushGunPose(gun, c->snaps);
	}
	G_PlayEffectID(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	G_Sound(gun, CHAN_BODY, G_SoundIndex(c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3"
		: "sound/movers/objects/beamcreak.mp3"));
#endif

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG)
	{
		gun->health = 1; // the last one, as for the droids
		damage = 20;
	}
#ifdef SP_GAME
	G_Damage(gun, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
	return gun->inuse && gun->health > 0 ? qtrue : qfalse;
}

// g_main.cpp (the body's ragdoll): what cut 'cut' of 'ent' did to each of 'bones', by the cut's owners (g_limbbody.h "a
// cut's owners"): 0 it stays whole, 1 the plane itself cuts it, 2 it went with the piece, -1 the skeleton has no such
// bone. qfalse: that cut has no owners.
qboolean G_SaberSliceBoneModes(gentity_t * ent, const int cut, const char* const* bones, const int count, signed char* modes)
{
	unsigned long long bits = 0;
	if (!ent || cut < 0 || cut >= ent->saberSliceCount || cut >= MAX_SABER_SLICES || !ent->ghoul2.size() || ent->playerModel < 0
		|| !SaberSlice_OwnedFromFloats(&ent->saberSliceLocal[cut * 6 + 4], &bits))
	{
		return qfalse;
	}
	const mdxaHeader_t* gla = LimbBody_Gla(ent);
	static unsigned char mode[SLICE_MAX_BONES];
	if (!gla || !R_SliceModesOwned(gla, ent->saberSliceBone[cut], bits, SABERSLICE_OWNED_BITS, mode))
	{
		return qfalse;
	}
	// (the numbers of the bones asked for, kept per skeleton and list of names - this is asked every game frame for every
	// cut body in ragdoll. LimbBody_Gla's skeletons stay where they are for good.)
	constexpr int MOST_NAMES = 24;
	static struct
	{
		const mdxaHeader_t* gla;
		const char* const* bones;
		int count;
		short index[MOST_NAMES];
	} s_sliceBoneIndex[4];
	static int s_sliceBoneIndexNext = 0;
	const short* index = nullptr;
	for (const auto& known : s_sliceBoneIndex)
	{
		if (known.gla == gla && known.bones == bones && known.count == count)
		{
			index = known.index;
		}
	}
	if (!index)
	{
		if (count > MOST_NAMES)
		{
			return qfalse;
		}
		auto& fresh = s_sliceBoneIndex[s_sliceBoneIndexNext];
		s_sliceBoneIndexNext = (s_sliceBoneIndexNext + 1) % 4;
		fresh.gla = gla;
		fresh.bones = bones;
		fresh.count = count;
		for (int k = 0; k < count; k++)
		{
			fresh.index[k] = static_cast<short>(R_SliceFindBone(gla, bones[k]));
		}
		index = fresh.index;
	}
	for (int k = 0; k < count; k++)
	{
		modes[k] = index[k] >= 0 ? static_cast<signed char>(mode[index[k]]) : static_cast<signed char>(-1);
	}
	return qtrue;
}

// ---------------------------------------------------------------- what a cut body or piece still has
// DH 2026-12-03 (his report: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl
// da nichts mehr ist", and the thin dark strokes round the body he held up): a body and each of its pieces are the
// WHOLE model, and the renderer leaves out what the cuts took (tr_saberslice.h). What it leaves out is still there,
// unseen, where the skeleton holds it: the saber's trace hit it (the cut effect in the air, damage to the body), and a
// cut's glowing face was drawn on every entity that has the cut in its list - also on the body whose stump a later cut
// gave to a piece, and on a piece for its body's earlier cuts: a dark disc at an unseen bone, beside the body. Here:
// what an entity really has, by its cuts' owners (what it is drawn with, g_limbbody.h "a cut's owners"). Cuts without
// owners (an older save, g_saberSliceOwned 0) are not judged: all as before. g_saberSliceGone 0: all as before.

qboolean G_SaberSliceGoneOn()
{
	return G_SaberSliceGoneCvar()->integer ? qtrue : qfalse;
}

// is the flesh of skeleton bone 'bone' at 'p' (the part's own space) the part's - by every cut but 'skip_cut'?
static qboolean G_SaberSliceHasAt(const limbOwned_t * o, const int bone, const vec3_t p, const int skip_cut, const float tolerance)
{
	for (int k = 0; k < o->count; k++)
	{
		if (k == skip_cut)
		{
			continue;
		}
		const int mode = R_SliceFlag(o->mode[k], bone);
		if (mode == SLICE_PLANE)
		{
			// the plane itself cuts this bone's flesh: by the side the point is on
			if ((DotProduct(o->plane[k], p) - o->plane[k][3]) * o->sign[k] < -tolerance)
			{
				return qfalse;
			}
		}
		else if ((mode == SLICE_GONE) != (o->sign[k] > 0.0f))
		{
			return qfalse; // the cut-away side has it and the part is the other side - or the other way round
		}
	}
	return qtrue;
}

// an entity's cuts and the segments of its skeleton as they stand this game frame (the saber traces several times a frame)
struct sliceHas_t
{
	int ent;
	int time;
	int count;
	int newest; // the time of its newest cut (a new piece in the same entity slot is another entity)
	qboolean known;
	limbOwned_t owned;
	int segs;
	int bone[SABERSLICE_SLOT_COUNT]; // the segment's anchor bone in the skeleton
#else
	G_Damage(gun, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
	return gun->inuse && gun->health > 0 ? qtrue : qfalse;
}

/*
==============================================================================
What a cut body still has (DH 2026-12-03, as SP g_combat.cpp G_SaberSliceFleshAt)

His report: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl da nichts mehr
ist". The body is its WHOLE model and the clients leave out what its cuts took; what they leave out was still there for
the saber's trace (w_saber.c G_G2TraceCollide): the cut effect in the air, damage to the body. A body whose cuts have
their owners (G_SaberSliceOwners, kept in saberSliceGoneOwned) is judged by them, as single player does: what each cut
does to a segment's bone is what the clients draw (BG_SliceOwnedModes). Without owners (g_saberSliceOwned 0) each cut's
slot and plane decide (saberSliceGoneSlot / saberSliceGonePlane, as for the next cut in G_SaberSlice), close to the way
the renderers cut (tr_saberslice.h): the cut's own segment by the side of its plane, a limb's (or the neck's) later
segments went with its piece, and after a trunk cut the spine goes by the plane and every limb with the side its first
joint is on. The cgame judges a cut's face the same way (cg_players.c CG_SaberSliceFaces). g_saberSliceGone 0: as
before.
==============================================================================
*/
#define SLICEHAS_KEEP	0	// the cut leaves the segment to the body
#define SLICEHAS_PLANE	1	// the cut's plane decides, point by point
#define SLICEHAS_GONE	2	// the segment went with the cut's piece

// is 'later' on the same limb as 'slot', further out (a forearm after its upper arm)? By this skeleton's segments: one's
// child bone is the next one's anchor bone.
static qboolean G_SaberSliceLater(const saberSliceSeg_t* const* seg, const int slot, const int later)
{
	const saberSliceSeg_t* at = slot >= 0 && slot < SABERSLICE_SLOT_COUNT ? seg[slot] : NULL;
	for (int guard = 0; at && guard < 4; guard++)
	{
		const saberSliceSeg_t* next = NULL;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && !next; b++)
		{
			if (seg[b] && seg[b] != at && !SaberSlice_IsTorso(b) && !Q_stricmp(seg[b]->bone, at->child))
			{
				if (b == later)
				{
					return qtrue;
				}
				next = seg[b];
			}
		}
		at = next;
	}
	return qfalse;
}

// the first segment of the limb 'slot' is on (the upper arm for a forearm)
static int G_SaberSliceFirst(const saberSliceSeg_t* const* seg, int slot)
{
	for (int guard = 0; guard < 4; guard++)
	{
		int before = -1;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && before < 0; b++)
		{
			if (seg[b] && b != slot && !SaberSlice_IsTorso(b) && !SaberSlice_IsNeck(b) && !Q_stricmp(seg[b]->child, seg[slot]->bone))
			{
				before = b;
			}
		}
		if (before < 0)
		{
			break;
		}
		slot = before;
	}
	return slot;
}

// what the cut at 'cut_slot' (its plane in world space) leaves of the segment 'slot' (SLICEHAS_*)
static int G_SaberSliceRel(const gentity_t * ent, const saberSliceSeg_t* const* seg, const int cut_slot, const int slot, const float* plane)
{
	if (slot == cut_slot)
	{
		return SLICEHAS_PLANE;
	}
	if (SaberSlice_IsTorso(cut_slot))
	{
		vec3_t at = { 0 };
		if (SaberSlice_IsTorso(slot) || SaberSlice_IsNeck(slot))
		{
			return SLICEHAS_PLANE; // the whole spine is cut by the plane
		}
		// a limb goes with the side its first joint is on
		return G_SaberSliceBonePos(ent, seg[G_SaberSliceFirst(seg, slot)]->bone, at) && DotProduct(plane, at) - plane[3] > 0.0f
			? SLICEHAS_GONE : SLICEHAS_KEEP;
	}
	return G_SaberSliceLater(seg, cut_slot, slot) ? SLICEHAS_GONE : SLICEHAS_KEEP;
}

static qboolean G_SaberSliceOwnedModes(const gentity_t * ent, const char* const* bones, int count, signed char* modes);

// the body's cuts and segments as they stand this server frame (the saber traces several times a frame)
typedef struct
{
	int ent;
	int time;
	int count;
	int spawn;
	int segs;
	int cuts; // 0: the cuts cannot be judged (as before)
#endif
	vec3_t joint[SABERSLICE_SLOT_COUNT]; // (the part's own space)
	vec3_t child[SABERSLICE_SLOT_COUNT];
	float radius[SABERSLICE_SLOT_COUNT];
#ifdef SP_GAME
};
#else
	unsigned char rel[SABERSLICE_SLOT_COUNT][4]; // SLICEHAS_* of each cut for the segment
	float plane[4][4]; // each cut's plane (world)
} sliceHas_t;
#endif

static const sliceHas_t* G_SaberSliceHas(gentity_t * ent)
{
	static sliceHas_t s_has[4];
	static int s_hasNext = 0;
#ifdef SP_GAME
	const int count = ent->saberSliceCount < MAX_SABER_SLICES ? ent->saberSliceCount : MAX_SABER_SLICES;
	const int newest = ent->saberSliceTime[count - 1];
	for (const auto& known : s_has)
	{
		if (known.ent == ent->s.number && known.time == level.time && known.count == ent->saberSliceCount && known.newest == newest)
		{
			return &known;
		}
	}
	sliceHas_t& h = s_has[s_hasNext];
	s_hasNext = (s_hasNext + 1) % 4;
	h.ent = ent->s.number;
	h.time = level.time;
	h.count = ent->saberSliceCount;
	h.newest = newest;
	h.segs = 0;
	h.known = LimbBody_Owned(ent, &h.owned);
	if (!h.known)
	{
		return &h;
	}
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		const int bone = seg ? R_SliceFindBone(h.owned.gla, seg->bone) : -1;
		if (bone < 0 || !LimbBody_BonePos(ent, seg->bone, h.joint[h.segs]) || !LimbBody_BonePos(ent, seg->child, h.child[h.segs]))
		{
			continue;
		}
		h.bone[h.segs] = bone;
		h.radius[h.segs] = seg->radius * scale;
		h.segs++;
	}
	return &h;
}
#else
	const saberSliceSeg_t* seg[SABERSLICE_SLOT_COUNT] = { NULL };
	const char* seg_bone[SABERSLICE_SLOT_COUNT] = { NULL };
	signed char owned[4][SABERSLICE_SLOT_COUNT] = { { 0 } };
	qboolean by_owners = qfalse;
	int cut_slot[4] = { 0 };
	sliceHas_t* h = NULL;
	const float scale = ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f;

	for (int newest = 0; newest < 4; newest++)
	{
		if (s_has[newest].ent == ent->s.number && s_has[newest].time == level.time && s_has[newest].count == ent->saberSliceCount
			&& s_has[newest].spawn == ent->saberSliceSpawn)
		{
			return &s_has[newest];
		}
	}
	h = &s_has[s_hasNext];
	s_hasNext = (s_hasNext + 1) % 4;
	h->ent = ent->s.number;
	h->time = level.time;
	h->count = ent->saberSliceCount;
	h->spawn = ent->saberSliceSpawn;
	h->segs = 0;
	h->cuts = 0;
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		seg[b] = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
		seg_bone[b] = seg[b] ? seg[b]->bone : NULL;
	}
	// what each cut does to each segment's bone, by the cuts' owners (as single player LimbBody_Owned: all or none)
	by_owners = G_SaberSliceOwnedModes(ent, seg_bone, SABERSLICE_SLOT_COUNT, owned[0]);
	// each cut's plane; one that cannot be placed leaves the body unjudged
	for (int k = 0; k < ent->saberSliceCount && k < 4; k++)
	{
		const int slot = ent->saberSliceGoneSlot[k];
		mdxaBone_t m = { 0 };
		if (slot < 0 || slot >= SABERSLICE_SLOT_COUNT || !seg[slot]
			|| !G_SaberSliceBoltMatrix(ent, trap->G2API_AddBolt(ent->ghoul2, 0, seg[slot]->bone), &m)
			|| !SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, ent->saberSliceGonePlane[k], h->plane[k]))
		{
			h->cuts = 0;
			return h;
		}
		cut_slot[k] = slot;
		h->cuts = k + 1;
	}
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		const int newest = h->segs;
		if (!seg[b] || !G_SaberSliceBonePos(ent, seg[b]->bone, h->joint[newest]) || !G_SaberSliceBonePos(ent, seg[b]->child, h->child[newest]))
		{
			continue;
		}
		h->radius[newest] = seg[b]->radius * scale;
		for (int k = 0; k < h->cuts; k++)
		{
			if (by_owners)
			{
				h->rel[newest][k] = owned[k][b] == BG_SLICEOWNED_GONE ? SLICEHAS_GONE : owned[k][b] == BG_SLICEOWNED_PLANE ? SLICEHAS_PLANE : SLICEHAS_KEEP;
				continue;
			}
			h->rel[newest][k] = (unsigned char)G_SaberSliceRel(ent, seg, cut_slot[k], b, h->plane[k]);
		}
		h->segs++;
	}
	return h;
	}
#endif

// wp_saber.cpp: is there flesh of 'ent' where the saber's trace hit its model 'model_index' (a world point)? The bone a
// point's flesh follows is taken to be the cut table's segment nearest to it (its flesh radius off); the point is refused
// only when it lies clearly nearer a segment the body (or piece) no longer has than any it has - a hit on drawn flesh is
// not lost where the two are hard to tell apart.
qboolean G_SaberSliceFleshAt(gentity_t * ent, const int model_index, const vec3_t point)
{
#ifdef SP_GAME
	if (!ent || ent->saberSliceCount <= 0 || !G_SaberSliceGoneCvar()->integer || ent->playerModel < 0
		|| ent->playerModel >= ent->ghoul2.size() || model_index != ent->playerModel)
	{
		return qtrue;
	}
	const sliceHas_t* h = G_SaberSliceHas(ent);
	if (!h->known || h->segs <= 0)
	{
		return qtrue;
	}
	// into the part's own space, the model placed as the trace placed it (sv_world.cpp: a client by its legs' yaw at its
	// origin, anything else by its angles at its origin)
	vec3_t angles = {}, axis[3] = {}, d = {}, p = {};
	if (ent->client)
	{
		angles[YAW] = ent->client->ps.legsYaw;
		VectorSubtract(point, ent->svFlags & SVF_USE_CURRENT_ORIGIN ? ent->currentOrigin : ent->client->ps.origin, d);
	}
	else
	{
		VectorCopy(ent->currentAngles, angles);
		VectorSubtract(point, ent->currentOrigin, d);
	}
	AnglesToAxis(angles, axis);
	for (int k = 0; k < 3; k++)
	{
		p[k] = DotProduct(d, axis[k]);
	}
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	float best_has = 99999.0f, best_gone = 99999.0f;
	for (int i = 0; i < h->segs; i++)
	{
		const float score = G_SaberSliceSegmentDist(p, h->joint[i], h->child[i], nullptr) - h->radius[i];
		float& best = G_SaberSliceHasAt(&h->owned, h->bone[i], p, -1, 1.5f * scale) ? best_has : best_gone;
		best = score < best ? score : best;
	}
	// refused: clearly nearer flesh it no longer has - or near no flesh of it at all (the radius trace's far points: on the
	// line through a triangle's plane, tens of units beside the body - the effect of such a hit hung in the air)
	return best_gone + 2.0f * scale < best_has || best_has > 12.0f * scale ? qfalse : qtrue;
}
#else
	const sliceHas_t* h = NULL;
	float best_has = 99999.0f, best_gone = 99999.0f, scale = 1.0f;
	if (!g_saberSliceGone.integer || !ent || !ent->client || !ent->ghoul2 || ent->saberSliceCount <= 0 || model_index != 0
		|| ent->health > 0 || ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		return qtrue;
	}
	h = G_SaberSliceHas(ent);
	if (h->cuts <= 0 || h->segs <= 0)
	{
		return qtrue;
	}
	scale = ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f;
	for (int i = 0; i < h->segs; i++)
	{
		const float score = G_SaberSliceSegmentDist(point, h->joint[i], h->child[i]) - h->radius[i];
		qboolean has = qtrue;
		for (int k = 0; k < h->cuts && has; k++)
		{
			// (the body keeps the negative side of each of its cuts)
			if (h->rel[i][k] == SLICEHAS_GONE
				|| (h->rel[i][k] == SLICEHAS_PLANE && DotProduct(h->plane[k], point) - h->plane[k][3] > 1.5f * scale))
			{
				has = qfalse;
			}
		}
		if (has)
		{
			best_has = score < best_has ? score : best_has;
		}
		else
		{
			best_gone = score < best_gone ? score : best_gone;
		}
	}
	// refused: clearly nearer flesh it no longer has - or near no flesh of it at all (the radius trace's far points: on the
	// line through a triangle's plane, tens of units beside the body - the effect of such a hit hung in the air)
	return best_gone + 2.0f * scale < best_has || best_has > 12.0f * scale ? qfalse : qtrue;
}
#endif

#ifdef SP_GAME
// cg_players.cpp: which of the entity's cuts have their face on it (bit s: cut s), asked where the bone line crosses
// the cut - the middle of the face, where CG_SaberSliceDrawCap lays it. All bits when its cuts cannot be judged.
int G_SaberSliceFaces(gentity_t * ent)
{
	const int count = ent && ent->saberSliceCount > 0 ? (ent->saberSliceCount < MAX_SABER_SLICES ? ent->saberSliceCount : MAX_SABER_SLICES) : 0;
	const int all = (1 << count) - 1;
	if (count <= 0 || !G_SaberSliceGoneCvar()->integer || ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size())
	{
		return all;
	}
	// asked every frame the entity is drawn: kept a while (a face comes or goes with a new cut, hardly with the pose)
	static struct
	{
		int count;
		int newest;
		int time;
		int faces;
	} s_faces[MAX_GENTITIES];
	auto& known = s_faces[ent->s.number];
	const int newest = ent->saberSliceTime[count - 1];
	if (known.count == ent->saberSliceCount && known.newest == newest && level.time >= known.time && level.time < known.time + 500)
	{
		return known.faces;
	}
	known.count = ent->saberSliceCount;
	known.newest = newest;
	known.time = level.time;
	known.faces = all;
	static limbOwned_t s_owned;
	if (!LimbBody_Owned(ent, &s_owned) || s_owned.count != count)
	{
		return all;
	}
	int faces = 0;
	for (int s = 0; s < count; s++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(ent->saberSliceBone[s], G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		const int bone = seg ? R_SliceFindBone(s_owned.gla, seg->bone) : -1;
		vec3_t joint = {}, child = {}, u = {}, center = {};
		if (bone < 0 || !LimbBody_BonePos(ent, seg->bone, joint) || !LimbBody_BonePos(ent, seg->child, child))
		{
			faces |= 1 << s;
			continue;
		}
		VectorSubtract(child, joint, u);
		const float len = VectorNormalize(u);
		const float* n = s_owned.plane[s];
		float nu = DotProduct(n, u);
		if (fabsf(nu) < 0.3f)
		{
			nu = nu < 0.0f ? -0.3f : 0.3f;
		}
		VectorMA(joint, Com_Clamp(-len, len * 2.0f, (n[3] - DotProduct(n, joint)) / nu), u, center);
		if (G_SaberSliceHasAt(&s_owned, bone, center, s, 1.0f))
		{
			faces |= 1 << s;
		}
	}
	known.faces = faces;
	return faces;
}

// a weapon in a hand that goes with the piece is taken off the body
static void G_SaberSliceDropHandWeapons(gentity_t * ent, const int bone, const vec3_t normal, const float dist)
{
	for (int hand = 0; hand < 2; hand++)
	{
		if (ent->weaponModel[hand] < 0)
		{
			continue;
		}
		if (hand == 0 && ent->client->ps.saberInFlight)
		{
			continue;
		}
		qboolean gone = qfalse;
		if (SaberSlice_IsTorso(bone))
		{
			// the arm goes with the side its shoulder is on
			vec3_t shoulder = {};
			gone = static_cast<qboolean>(G_SaberSliceBonePos(ent, hand == 0 ? "rclavical" : "lclavical", shoulder)
				&& DotProduct(normal, shoulder) - dist > 0.0f);
		}
		else if (hand == 0)
		{
			gone = static_cast<qboolean>(bone == SABERSLICE_BONE_RHUMERUS || bone == SABERSLICE_BONE_RRADIUS);
		}
		else
		{
			gone = static_cast<qboolean>(bone == SABERSLICE_BONE_LHUMERUS || bone == SABERSLICE_BONE_LRADIUS);
		}
		if (!gone)
		{
			continue;
		}
		if (ent->weaponModel[hand] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[hand]);
		}
		ent->weaponModel[hand] = -1;
		if (hand == 0 && ent->client->ps.saberEntityNum != ENTITYNUM_NONE && ent->client->ps.saberEntityNum > 0)
		{
			if (g_entities[ent->client->ps.saberEntityNum].inuse)
			{
				G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
			}
			ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
		}
	}
}

// models whose saber hits never get humanoid hit surfaces (G_GetHitLocFromSurfName skips them), so no hit location
// and no DAMAGE_DISMEMBER: the SBD and droideka use humanoid-named GLAs (g_standard_humanoid says yes) but must still
// go to the saber cut on their own (DH 2026-10-31)
static qboolean G_SaberSliceNoHitSurfaces(const gentity_t * ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_SBD: case CLASS_DROIDEKA: case CLASS_R2D2: case CLASS_R5D2: case CLASS_GONK: case CLASS_MOUSE:
	case CLASS_SEEKER: case CLASS_INTERROGATOR: case CLASS_SENTRY: case CLASS_PROBE:
		return qtrue;
	default:
		return qfalse;
	}
}

// DH 2026-12-02: when the newest piece of a saber cut was made (cg_ents.cpp draws a new piece by the game's state of it
// until a snapshot has it: CG_AddNewSlicePieces)
int g_saberSliceNewTime = 0;
#else
/*
A cut's owners (as single player 689b78e, g_limbbody.h LimbBody_CutOwners; rd-common/tr_types.h "A cut's OWNERS"): who
goes with the cut-away side of a cut is decided here, once, as it cuts, from the pose the server traces the body in -
with the renderers' own rules (bg_sliceowned.cpp). The two floats go to the clients on the cut's piece (angles2[1] and
[2]); the body and every piece draw by them, whatever pose they are in when a client first draws the cut.
g_saberSliceOwned 0: 0 0 (not decided) - each client's renderer decides as before.
*/
static int G_SaberSliceReadFile(const char* path, void* buffer, const int max_len)
{
	fileHandle_t file = 0;
	int len = trap->FS_Open(path, &file, FS_READ);
	if (!file)
	{
		return -1;
	}
	len = len > max_len ? max_len : len;
	if (len > 0)
	{
		trap->FS_Read(buffer, len, file);
	}
	trap->FS_Close(file);
	return len;
}

static qboolean G_SaberSliceJointPos(void* ctx, const char* bone, vec3_t out)
{
	return G_SaberSliceBonePos((const gentity_t*)ctx, bone, out);
}

static void G_SaberSliceOwners(const gentity_t * ent, const int slot, const float* world_plane, float* two)
{
	char gla[MAX_QPATH] = { 0 };
	vec3_t place;
	two[0] = two[1] = 0.0f;
	if (!g_saberSliceOwned.integer)
	{
		return;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	G_BodyModelPlace(ent, place);
	BG_SliceOwnersDecide(gla, G_SaberSliceReadFile, slot, world_plane, place,
		ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f, G_SaberSliceJointPos, (void*)ent, two);
}

// by the body's cuts' owners (as single player LimbBody_Owned + G_SaberSliceBoneModes): what each of its cuts does to
// each of 'bones' (modes[cut * count + i], BG_SLICEOWNED_*, -1 no such bone). qfalse: a cut without owners (g_saberSliceOwned
// 0 when it was made) - the body is judged by the cuts' slots, as before
static qboolean G_SaberSliceOwnedModes(const gentity_t * ent, const char* const* bones, const int count, signed char* modes)
{
	char gla[MAX_QPATH] = { 0 };
	const int cuts = ent->saberSliceCount < 4 ? ent->saberSliceCount : 4;
	if (cuts <= 0 || !ent->ghoul2)
	{
		return qfalse;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	for (int k = 0; k < cuts; k++)
	{
		if (!BG_SliceOwnedModes(gla, G_SaberSliceReadFile, ent->saberSliceGoneSlot[k], ent->saberSliceGoneOwned[k], bones, count, modes + k * count))
		{
			return qfalse;
		}
	}
	return qtrue;
}

// the jolt ragdoll (g_ragphys.c JoltRag_CutMarks): what the body's cut 'cut' does to each of 'bones' by its owners
// (BG_SLICEOWNED_*, -1 no such bone), as the clients judge it (cgame CG_SaberSliceOwnedModes). qfalse: the cut has none
qboolean G_SaberSliceCutModes(const gentity_t * ent, const int cut, const char* const* bones, const int count, signed char* modes)
{
	char gla[MAX_QPATH] = { 0 };
	if (!ent || !ent->ghoul2 || cut < 0 || cut >= ent->saberSliceCount || cut >= 4 || ent->saberSliceGoneOwned[cut][0] == 0.0f)
	{
		return qfalse;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	return BG_SliceOwnedModes(gla, G_SaberSliceReadFile, ent->saberSliceGoneSlot[cut], ent->saberSliceGoneOwned[cut], bones, count, modes);
}
#endif

// General Grievous with two arms (2026-12-26): the second pair lies on the first, a blade goes through both. Only this
// slot is cut now, -1: any
static int s_saberSliceOnly = -1;

static int G_SaberSliceTwin(const int slot)
{
	switch (slot)
	{
	case SABERSLICE_BONE_RHUMERUS: return SABERSLICE_BONE_EXTRA1;
	case SABERSLICE_BONE_RRADIUS: return SABERSLICE_BONE_EXTRA2;
	case SABERSLICE_BONE_LHUMERUS: return SABERSLICE_BONE_EXTRA3;
	case SABERSLICE_BONE_LRADIUS: return SABERSLICE_BONE_EXTRA4;
	case SABERSLICE_BONE_EXTRA1: return SABERSLICE_BONE_RHUMERUS;
	case SABERSLICE_BONE_EXTRA2: return SABERSLICE_BONE_RRADIUS;
	case SABERSLICE_BONE_EXTRA3: return SABERSLICE_BONE_LHUMERUS;
	case SABERSLICE_BONE_EXTRA4: return SABERSLICE_BONE_LRADIUS;
	default: return -1;
	}
}

/*
G_SaberSlice: cut ent at the last saber hit on it. Returns qfalse when it can't
(then the caller may use the old limb dismemberment).
*/
#ifdef SP_GAME
static qboolean G_SaberSlice(gentity_t * ent, const int hit_loc)
{
	if (!G_SaberSliceCvar()->integer || !ent || !ent->client || ent->playerModel < 0 || !ent->ghoul2.size())
	{
#else
static qboolean G_SaberSlice(gentity_t * ent, const gentity_t * enemy)
{
	if (!g_saberSlice.integer || !ent || !ent->client || !ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{
#endif
		return qfalse;
	}
	if (s_saberSliceHit.victim != ent->s.number || level.time - s_saberSliceHit.time > 150)
	{
		// no saber blade to take the plane from. 2026-11-10: no lasthurt_mod test any more (G_Damage only sets it for
		// standard humanoids, so droids and creatures were never cut in MP); G_Damage drops the saber hit instead when
		// something else hurts the body before it dies
		return qfalse; // no saber hit to take the blade from (e.g. a scripted dismemberment)
	}
#ifdef SP_GAME
	if (ent->saberSliceCount >= MAX_SABER_SLICES || ent->saberSliceInvert || G_SaberSliceExcluded(ent))
	{
		return qfalse;
	}

	// DH 2026-12-03 (his video 23:16: "ein Bein aufgehoben und ein Stueck vom Koerper ist mit aufgehoben worden"): a
	// segment an earlier cut took away is not cut again. The saber's trace hits the body's whole model, the cut-away side
	// too: a thrown saber that went on through where the leg or the upper body had been cut the stump a second time, and
	// the new piece was the thin slab between the two cuts - a loose dark shard beside the body that the grip could take.
	// Who has what is the cuts' own decision (their owners - what the body is drawn with).
	static limbOwned_t s_bodyHas;
	const qboolean body_has_known = ent->saberSliceCount > 0 && G_SaberSliceGoneCvar()->integer && LimbBody_Owned(ent, &s_bodyHas)
		? qtrue : qfalse;
#else
	if (G_SaberSliceExcluded(ent))
	{
		return qfalse;
	}
	if (ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		ent->saberSliceSpawn = ent->client->ps.persistant[PERS_SPAWN_COUNT];
		ent->saberSliceCount = 0;
		ent->saberSliceBones = 0;
	}
	if (ent->saberSliceCount >= MAX_SABER_SLICES - 1)
	{
		return qfalse; // the piece gets the body's cuts plus its own
	}

	// DH 2026-12-03 (as SP): a segment an earlier cut took away is not cut again - the saber's trace hits the body's whole
	// model, the cut-away side too, and a second cut through a stump made a piece of the thin slab between the two cuts.
	// Without owners an earlier cut's plane decides for its own limb's next segment, and for everything after a trunk or
	// neck cut; with them (all of its cuts: as single player) the cuts' owners decide - what the clients draw the body with.
	float gone_plane[4][4] = { { 0 } };
	const saberSliceSeg_t* gone_seg[4] = { NULL };
	int gone_slot[4] = { 0 };
	int gone_count = 0;
	const char* gone_bone[SABERSLICE_SLOT_COUNT] = { NULL };
	signed char gone_owned[4][SABERSLICE_SLOT_COUNT] = { { 0 } };
	qboolean body_has_known = qfalse;
	if (g_saberSliceGone.integer)
	{
		for (int i = 0; i < ent->saberSliceCount && i < 4; i++)
		{
			const saberSliceSeg_t* seg_k = SaberSlice_FindSeg(ent->saberSliceGoneSlot[i], G_SaberSliceHasBone, ent);
			mdxaBone_t m_k = { 0 };
			if (seg_k && G_SaberSliceBoltMatrix(ent, trap->G2API_AddBolt(ent->ghoul2, 0, seg_k->bone), &m_k)
				&& SaberSlice_PlaneFromBone((const float(*)[4])m_k.matrix, ent->saberSliceGonePlane[i], gone_plane[gone_count]))
			{
				gone_seg[gone_count] = seg_k;
				gone_slot[gone_count] = ent->saberSliceGoneSlot[i];
				gone_count++;
			}
		}
		if (gone_count > 0 && gone_count == (ent->saberSliceCount < 4 ? ent->saberSliceCount : 4))
		{
			for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
			{
				const saberSliceSeg_t* seg_b = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
				gone_bone[b] = seg_b ? seg_b->bone : NULL;
			}
			body_has_known = G_SaberSliceOwnedModes(ent, gone_bone, SABERSLICE_SLOT_COUNT, gone_owned[0]);
		}
	}
#endif

	// pick the bone segment nearest the contact point (this skeleton's segments from the cut table)
	const float scale = ent->SHR_modelScale[2] > 0.0f ? ent->SHR_modelScale[2] : 1.0f;
	int best_bone = -1;
	const saberSliceSeg_t* best_seg = NULL;
	float best_score = 9999.0f;
	vec3_t best_joint = { 0 }, best_child = { 0 };
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		vec3_t joint = { 0 }, child = { 0 };
		if (s_saberSliceOnly >= 0 && b != s_saberSliceOnly)
		{
			continue;
		}
#ifdef SP_GAME
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
#else
		if (ent->saberSliceBones & 1 << b)
		{
			continue;
		}
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
#endif
		if (!seg || !G_SaberSliceBonePos(ent, seg->bone, joint) || !G_SaberSliceBonePos(ent, seg->child, child))
		{
			continue;
		}
		qboolean already = qfalse;
#ifdef SP_GAME
		for (int i = 0; i < ent->saberSliceCount; i++)
		{
			if (ent->saberSliceBone[i] == b)
			{
				already = qtrue;
			}
		}
		if (already)
		{
			continue;
		}
		if (body_has_known && !LimbBody_OwnedJoint(ent, &s_bodyHas, seg->bone))
		{
			continue; // (it went with an earlier cut's piece)
		}
		const float score = G_SaberSliceSegmentDist(s_saberSliceHit.point, joint, child, nullptr) - seg->radius * scale;
#else
		for (int i = 0; i < gone_count && !already; i++)
		{
			if (body_has_known)
			{
				// (as single player LimbBody_OwnedJoint: the body is the negative side of each of its cuts)
				already = gone_owned[i][b] == BG_SLICEOWNED_GONE
					|| (gone_owned[i][b] == BG_SLICEOWNED_PLANE && DotProduct(gone_plane[i], joint) - gone_plane[i][3] > 1.0f) ? qtrue : qfalse;
				continue;
			}
			if ((SaberSlice_IsTorso(gone_slot[i]) || SaberSlice_IsNeck(gone_slot[i]) || !Q_stricmp(seg->bone, gone_seg[i]->child))
				&& DotProduct(gone_plane[i], joint) - gone_plane[i][3] > 1.0f)
			{
				already = qtrue; // (it went with that cut's piece)
			}
		}
		if (already)
		{
			continue;
		}
		const float score = G_SaberSliceSegmentDist(s_saberSliceHit.point, joint, child) - seg->radius * scale;
#endif
		if (score < best_score)
		{
			best_score = score;
			best_bone = b;
			best_seg = seg;
			VectorCopy(joint, best_joint);
			VectorCopy(child, best_child);
		}
	}
#ifdef SP_GAME
	if (best_bone < 0 || !best_seg || best_score > 8.0f * scale)
	{
#else
	// (the blade's hits are found nearly 10 units round it, and the point is on the blade: a fifth of the hits that kill
	// was "too far" from every bone and cut nothing. 2026-12-22)
	if (best_bone < 0 || !best_seg || best_score > 8.0f * scale + s_saberSliceHit.reach)
	{
		if (g_DebugSaberCombat.integer)
		{
			Com_Printf("Debug: saber slice on entity %d found no bone near the hit (slot %d, %.1f units off): old dismemberment\n",
				ent->s.number, best_bone, best_score);
		}
#endif
		return qfalse;
	}

	// the plane the blade swept through, turned towards the bone so a limb is never cut lengthwise
	vec3_t axis = { 0 }, normal = { 0 };
	VectorSubtract(best_child, best_joint, axis);
	const float seg_len = VectorNormalize(axis);
	if (seg_len < 1.0f)
	{
		return qfalse;
	}
	CrossProduct(s_saberSliceHit.blade, s_saberSliceHit.swing, normal);
	if (VectorNormalize(normal) < 0.001f)
	{
		VectorCopy(axis, normal);
	}
	if (DotProduct(normal, axis) < 0.0f)
	{
		VectorScale(normal, -1.0f, normal); // the cut away side is towards the child bone
	}
#ifndef SP_GAME
	{
#endif
		const float min_cos = SaberSlice_IsTorso(best_bone) ? 0.5f : SaberSlice_IsNeck(best_bone) ? 0.6f : 0.7f;
		const float cos_a = DotProduct(normal, axis);
		if (cos_a < min_cos)
		{
			vec3_t perp = { 0 };
			VectorMA(normal, -cos_a, axis, perp);
			if (VectorNormalize(perp) < 0.001f)
			{
				PerpendicularVector(perp, axis);
			}
#ifdef SP_GAME
			const float sin_max = sqrtf(1.0f - min_cos * min_cos);
			VectorScale(axis, min_cos, normal);
			VectorMA(normal, sin_max, perp, normal);
			VectorNormalize(normal);
		}

		// DH 2026-12-02: a droid on legs or wheels keeps the side it STANDS on. The child bone of an astromech's body is its
		// leg: the legs were cut away and its dome stood in the air where it had been (it has no death animation that
		// lays it down - nobody saw that while a dead droid exploded and was gone). The upper side is the piece now.
		if (normal[2] < -0.3f
			&& (ent->client->NPC_class == CLASS_R2D2 || ent->client->NPC_class == CLASS_R5D2 || ent->client->NPC_class == CLASS_GONK
				|| ent->client->NPC_class == CLASS_MOUSE))
		{
			VectorScale(normal, -1.0f, normal);
		}

		// through the contact point, but crossing the bone inside its segment
		float dist = DotProduct(normal, s_saberSliceHit.point);
#else
			VectorScale(axis, min_cos, normal);
			VectorMA(normal, sqrtf(1.0f - min_cos * min_cos), perp, normal);
			VectorNormalize(normal);
	}
	}

	// DH 2026-12-02, as SP: a droid on legs or wheels keeps the side it STANDS on. The child bone of an astromech's body
	// is its leg: the legs were cut away and its dome stood in the air (it has no death animation that lays it down).
	// The upper side is the piece now.
	if (normal[2] < -0.3f && ent->client)
	{
		switch (G_DeathFXClass(ent))
		{
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_GONK:
		case CLASS_MOUSE:
			VectorScale(normal, -1.0f, normal);
			break;
		default:
			break;
		}
	}

	// through the contact point, but crossing the bone inside its segment
	float dist = DotProduct(normal, s_saberSliceHit.point);
	vec3_t cut_center = { 0 };
#endif
	{
		const float n_joint = DotProduct(normal, best_joint);
		const float n_len = DotProduct(normal, axis) * seg_len;
		float t = n_len > 0.001f ? (dist - n_joint) / n_len : 0.5f;
#ifdef SP_GAME
		t = Com_Clamp(0.15f, 0.85f, t);
		dist = n_joint + t * n_len;
	}

	// store the cut in the anchor bone's space
	const int bolt = SHR_AddBolt(ent, best_seg->bone);
	gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], best_seg->child); // for the cgame's caps, before the copy
#else
		if (t < 0.15f)
		{
			t = 0.15f;
		}
		else if (t > 0.85f)
		{
			t = 0.85f;
		}
		dist = n_joint + t * n_len;
		VectorMA(best_joint, t * seg_len, axis, cut_center);
}

	// store the cut in the anchor bone's space
	const int bolt = SHR_AddBolt(ent, best_seg->bone);
#endif
	mdxaBone_t bone_matrix = { 0 };
	if (!G_SaberSliceBoltMatrix(ent, bolt, &bone_matrix))
	{
		return qfalse;
	}
	const float world_plane[4] = { normal[0], normal[1], normal[2], dist };
	float bone_plane[4] = { 0 };
#ifdef SP_GAME
	SaberSlice_PlaneToBone(bone_matrix.matrix, world_plane, bone_plane);
	// DH 2026-12-02: who goes with the cut-away side is decided now, once, and kept with the cut (g_limbbody.h "a cut's
	// owners"): the body, this piece and every later piece of this body are drawn by it, and the pieces' bodies built
	float cut_owners[2] = {};
	LimbBody_CutOwners(ent, best_bone, world_plane, cut_owners);

	// the piece: a copy of the body that shows only the cut away side
	gentity_t* piece = G_Spawn();
	if (!piece)
	{
		return qfalse;
	}
	vec3_t cut_center = {};
	{
		const float n_joint = DotProduct(normal, best_joint);
		const float n_len = DotProduct(normal, axis) * seg_len;
		const float t = n_len > 0.001f ? (dist - n_joint) / n_len : 0.5f;
		VectorMA(best_joint, t * seg_len, axis, cut_center);
	}
	G_SetOrigin(piece, ent->currentOrigin);
	gi.G2API_CopyGhoul2Instance(ent->ghoul2, piece->ghoul2, 0);
	piece->playerModel = 0;
	piece->craniumBone = ent->craniumBone;
	piece->cervicalBone = ent->cervicalBone;
	piece->thoracicBone = ent->thoracicBone;
	piece->upperLumbarBone = ent->upperLumbarBone;
	piece->lowerLumbarBone = ent->lowerLumbarBone;
	piece->hipsBone = ent->hipsBone;
	piece->rootBone = ent->rootBone;

	// freeze the copy in the pose it had when it was cut, and turn it around the cut
	piece->motionBone = ent->motionBone;
	const int frozen_bones[] = { piece->rootBone, piece->motionBone, piece->lowerLumbarBone };
	for (const int frozen_bone : frozen_bones)
	{
		if (frozen_bone >= 0) // droids and creatures may not have them
		{
			gi.G2API_PauseBoneAnimIndex(&piece->ghoul2[piece->playerModel], frozen_bone, cg.time);
		}
	}
	if (bolt >= 0) // item 354: never a bad bolt index into SetNewOrigin
	{
		gi.G2API_SetNewOrigin(&piece->ghoul2[0], bolt);
	}
	{
		mdxaBone_t m = {};
		vec3_t pivot = {};
		G_SaberSliceBoltMatrix(ent, bolt, &m);
		gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, pivot);
		G_HeldBodyToDrawn(ent, pivot);
		G_SetOrigin(piece, pivot);
	}

	// copy the body's earlier cuts (same pose, same bone space), then add this one the other way round
	piece->saberSliceCount = 0;
	for (int i = 0; i < ent->saberSliceCount && piece->saberSliceCount < MAX_SABER_SLICES - 1; i++)
	{
		const int n = piece->saberSliceCount++;
		piece->saberSliceBone[n] = ent->saberSliceBone[i];
		piece->saberSliceBolt[n] = ent->saberSliceBolt[i];
		memcpy(&piece->saberSliceLocal[n * 6], &ent->saberSliceLocal[i * 6], sizeof(float) * 6);
		piece->saberSliceTime[n] = ent->saberSliceTime[i];
	}
	{
		const int n = piece->saberSliceCount++;
		piece->saberSliceBone[n] = best_bone;
		piece->saberSliceBolt[n] = bolt;
		memcpy(&piece->saberSliceLocal[n * 6], bone_plane, sizeof(float) * 4);
		memcpy(&piece->saberSliceLocal[n * 6 + 4], cut_owners, sizeof(cut_owners));
		piece->saberSliceTime[n] = level.time;
		piece->saberSliceInvert = 1 << n;
	}

	piece->classname = "limb";
	piece->owner = ent;
	piece->enemy = ent->enemy;
	piece->count = -1; // not a limb anim: CG_Limb must not strip the owner's weapons (G_SaberSliceDropHandWeapons does it)
	piece->s.radius = 60;
	piece->e_clThinkFunc = clThinkF_CG_Limb;
	SHR_SET_THINK(piece, LimbThink);
#else
	SaberSlice_PlaneToBone((const float(*)[4])bone_matrix.matrix, world_plane, bone_plane);
	// who goes with the cut-away side: decided now, once, and sent with the cut (G_SaberSliceOwners)
	float cut_owners[2] = { 0 };
	G_SaberSliceOwners(ent, best_bone, world_plane, cut_owners);

	// the piece: the clients copy the body and cut both
	gentity_t* piece = G_Spawn();
	if (!piece)
	{
		return qfalse;
	}
	piece->classname = "playerlimb";
	G_SetOrigin(piece, best_joint); // the cgame turns the copy around the anchor bone (G2API_SetNewOrigin)
	SHR_SET_THINK(piece, LimbThink);
	piece->touch = LimbTouch;
	piece->speed = level.time + Q_irand(8000, 16000);
#endif
	piece->nextthink = level.time + FRAMETIME;
	piece->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
	piece->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
#ifdef SP_GAME
	piece->contents = CONTENTS_CORPSE;
#else
	piece->r.contents = CONTENTS_TRIGGER;
	piece->physicsObject = qtrue;
	{
#endif
		const float box = SaberSlice_IsTorso(best_bone) ? 6.0f : 3.0f;
		VectorSet(piece->SHR_mins, -box, -box, -box);
		VectorSet(piece->SHR_maxs, box, box, box);
#ifdef SP_GAME
		VectorCopy(ent->s.modelScale, piece->s.modelScale);
		piece->startRGBA[0] = ent->client->renderInfo.customRGBA[0];
		piece->startRGBA[1] = ent->client->renderInfo.customRGBA[1];
		piece->startRGBA[2] = ent->client->renderInfo.customRGBA[2];

		trace_t trace;
		gi.trace(&trace, piece->s.pos.trBase, piece->mins, piece->maxs, piece->s.pos.trBase, piece->s.number, piece->clipmask,
			static_cast<EG2_Collision>(0), 0);
		if (trace.startsolid)
		{
			// wedged in a wall: a small box always fits
			VectorSet(piece->SHR_mins, -2, -2, -2);
			VectorSet(piece->SHR_maxs, 2, 2, 2);
		}
		if (G_LimbPhysicsCvar()->integer)
		{
			// DH 2026-11-30: a piece starts on the body's side of a wall. The cut bone of someone who stands at a wall can
			// lie in it or behind it: the piece hung in the wall or fell down behind it.
			trace_t from_body;
			gi.trace(&from_body, ent->currentOrigin, piece->mins, piece->maxs, piece->s.pos.trBase, ent->s.number, piece->clipmask,
				static_cast<EG2_Collision>(0), 0);
			if ((from_body.startsolid || from_body.allsolid) && ent->enemy && ent->enemy->inuse)
			{
				// the body itself stands in it (hidden run tp_w6: a rebel with his origin on the face of the arena's gate):
				// from the one who cut him then
				gi.trace(&from_body, ent->enemy->currentOrigin, piece->mins, piece->maxs, piece->s.pos.trBase, ent->enemy->s.number,
					piece->clipmask, static_cast<EG2_Collision>(0), 0);
			}
			if (!from_body.startsolid && !from_body.allsolid && from_body.fraction < 1.0f)
			{
				VectorCopy(from_body.endpos, piece->s.pos.trBase);
			}
		}
		VectorCopy(piece->s.pos.trBase, piece->currentOrigin);

		piece->s.eType = ET_THINKER;
		piece->physicsBounce = 0.2f;
		piece->s.eFlags |= EF_BOUNCE_SHRAPNEL;
		piece->s.pos.trType = TR_GRAVITY;
		piece->s.pos.trTime = level.time;
		VectorSet(piece->s.angles2, -1, 0, 0); // any pitch is fine when it comes to rest
		const vec3_t piece_angles = { 0, ent->client->ps.legsYaw, 0 };
		VectorCopy(piece_angles, piece->s.apos.trBase);
		VectorCopy(piece_angles, piece->currentAngles);
		piece->s.apos.trTime = level.time;
		piece->s.apos.trType = TR_LINEAR;
#else
	}
	piece->s.g2radius = 200;
	piece->s.eType = ET_GENERAL;
	piece->s.weapon = G2_MODEL_PART;
	piece->s.modelGhoul2 = G2_MODELPART_SLICE;
	piece->s.modelIndex = ent->s.number;
	piece->enemy = ent->enemy; // its sight event (LimbThink)
	piece->genericValue1 = ent->saberSliceSpawn; // the life of the body it was cut from (G_LimbBodyStaysMP)
	piece->s.generic1 = best_bone;
	piece->s.frame = ent->saberSliceCount + 1; // which of the body's cuts this is (+1; a client that sees the pieces only later takes them in this order)
	piece->startFrame = piece->endFrame = piece->s.frame; // (so G_Animate keeps it)
	piece->s.time = level.time; // when it was cut, 2026-12-22: a client that sees it only later does not see it glow and smoke afresh
	VectorCopy(bone_plane, piece->s.origin2);
	piece->s.angles2[0] = bone_plane[3];
	piece->s.angles2[1] = cut_owners[0];
	piece->s.angles2[2] = cut_owners[1];
	piece->s.iModelScale = ent->s.iModelScale;
	piece->s.customRGBA[0] = ent->s.customRGBA[0];
	piece->s.customRGBA[1] = ent->s.customRGBA[1];
	piece->s.customRGBA[2] = ent->s.customRGBA[2];
	piece->s.customRGBA[3] = ent->s.customRGBA[3];
	VectorSet(piece->r.currentAngles, 0, ent->client->ps.viewangles[YAW], 0);
	VectorCopy(piece->r.currentAngles, piece->s.apos.trBase);
	VectorClear(piece->s.apos.trDelta);

	// thrown along the swing (ExPhys units, like the old limbs), a little up
	{
#endif

		// thrown along the swing, a little up; the head and small limbs fly further
		vec3_t swing = { 0 };
		VectorCopy(s_saberSliceHit.swing, swing);
		VectorNormalize(swing);
#ifdef SP_GAME
		const float push = SaberSlice_IsTorso(best_bone) ? 70.0f : 140.0f;
		VectorMA(ent->client->ps.velocity, push, swing, piece->s.pos.trDelta);
		VectorMA(piece->s.pos.trDelta, push * 0.35f, normal, piece->s.pos.trDelta);
		piece->s.pos.trDelta[2] += SaberSlice_IsTorso(best_bone) ? 30.0f : 60.0f;
		VectorClear(piece->s.apos.trDelta);
		const float spin = SaberSlice_IsTorso(best_bone) ? 60.0f : 300.0f;
		piece->s.apos.trDelta[0] = Q_flrand(-spin, spin);
		piece->s.apos.trDelta[1] = Q_flrand(-spin, spin);
		piece->s.apos.trDelta[2] = Q_flrand(-spin, spin) * 0.5f;
		gi.linkentity(piece);
		g_saberSliceNewTime = level.time;
		if (SaberSlice_IsTorso(best_bone))
		{
			G_HeldBodyGripToPiece(ent, piece); // (DH 2026-12-02: the upper half stays in the grip)
		}

		// the body: hide the cut away side
		{
			const int n = ent->saberSliceCount++;
			ent->saberSliceBone[n] = best_bone;
			ent->saberSliceBolt[n] = bolt;
			memcpy(&ent->saberSliceLocal[n * 6], bone_plane, sizeof(float) * 4);
			memcpy(&ent->saberSliceLocal[n * 6 + 4], cut_owners, sizeof(cut_owners));
			ent->saberSliceTime[n] = level.time;
		}
		G_SaberSliceDropHandWeapons(ent, best_bone, normal, dist);
		if (hit_loc >= 0 && hit_loc < HL_MAX)
		{
			ent->locationDamage[hit_loc] = Q3_INFINITE;
		}
		ent->client->dismembered = true;

		// sparks at the contact point, smoke from both cut faces
		G_PlayEffect(G_EffectIndex("saber/saber_cut"), cut_center, normal);
		G_PlayEffect(G_EffectIndex("sparks/spark_nosnd"), s_saberSliceHit.point, swing);
		{
			// a droid's cut faces spark (hot metal), everyone else's smoke
			const bool metal = G_SaberSliceIsMetal(ent) != qfalse;
			const int cut_fx = G_EffectIndex(metal ? "sparks/spark_nosnd" : "saber/limb_bolton");
			if (G_SaberSliceGoneCvar()->integer)
			{
				// from the faces themselves (DH 2026-12-03): the bolt is the anchor joint, and on the piece that joint is in
				// its unseen rest - the smoke hung beside the flying piece. Each face looks out of its own side.
				vec3_t piece_face = {};
				VectorScale(normal, -1.0f, piece_face);
				G_PlayEffect(cut_fx, cut_center, normal);
				G_PlayEffect(cut_fx, cut_center, piece_face);
			}
			else
			{
				G_PlayEffect(cut_fx, ent->playerModel, bolt, ent->s.number, cut_center);
				G_PlayEffect(cut_fx, piece->playerModel, bolt, piece->s.number, cut_center);
			}
		}

		// only one cut per hit - but for the second arm that lies on this one
		if (s_saberSliceOnly < 0 && G_FourArmsModel(ent) && !G_FourArmsOut(ent) && G_SaberSliceTwin(best_bone) >= 0)
		{
			s_saberSliceOnly = G_SaberSliceTwin(best_bone);
			G_SaberSlice(ent, hit_loc);
			s_saberSliceOnly = -1;
		}
		s_saberSliceHit.victim = ENTITYNUM_NONE;
		return qtrue;
	}

	// the old limb cut, or the saber slice when it's on
	// set while a wampa that held its attacker loses its arm (G_Damage, player_die): that is always the classic arm cut,
	// never a saber slice at the last hit point (the slice cut the chest instead and the arm stayed on)
	static qboolean s_wampaArmCut = qfalse;

	static qboolean G_SaberSliceOrDismember(gentity_t * ent, vec3_t point,
		const char* limb_bone, const char* rotate_bone, const char* limb_name,
		const char* limb_cap_name, const char* stub_cap_name, const char* limb_tag_name,
		const char* stub_tag_name,
		const int limb_anim, const float limb_roll_base, const float limb_pitch_base,
		const int hit_loc)
	{
		if (!s_wampaArmCut && G_SaberSliceCvar()->integer && ent->client && !G_SaberSliceExcluded(ent))
		{
			if (G_SaberSlice(ent, hit_loc))
			{
				return qtrue;
			}
			if (ent->saberSliceCount > 0)
			{
				return qfalse; // already sliced: never mix in the old limb cuts
			}
		}
		return G_Dismember(ent, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
			limb_tag_name, stub_tag_name, limb_anim, limb_roll_base, limb_pitch_base, hit_loc);
	}

	static qboolean G_Dismemberable(const gentity_t * self, const int hit_loc)
	{
		if (self->client->dismembered)
		{
			//cannot dismember me right now
			return qfalse;
		}
		if (!debug_subdivision->integer && g_saberRealisticCombat->integer < 2)
		{
			if (g_dismemberProbabilities->value > 0.0f)
			{
				//use the ent-specific dismemberProbabilities
				float dismember_prob = 0.0f;
				// check which part of the body it is. Then check the npc's probability
				// of that body part coming off, if it doesn't pass, return out.
				switch (hit_loc)
				{
				case HL_LEG_RT:
				case HL_LEG_LT:
					dismember_prob = self->client->dismemberProbLegs;
					break;
				case HL_WAIST:
					dismember_prob = self->client->dismemberProbWaist;
					break;
				case HL_BACK_RT:
				case HL_BACK_LT:
				case HL_CHEST_RT:
				case HL_CHEST_LT:
				case HL_ARM_RT:
				case HL_ARM_LT:
					dismember_prob = self->client->dismemberProbArms;
					break;
				case HL_HAND_RT:
				case HL_HAND_LT:
					dismember_prob = self->client->dismemberProbHands;
					break;
				case HL_HEAD:
					dismember_prob = self->client->dismemberProbHead;
					break;
				default:
					return qfalse;
				}

				//check probability of this happening on this npc
				if (floor(Q_flrand(1, 100) * g_dismemberProbabilities->value) > dismember_prob * 2.0f)
					//probabilities seemed really really low, had to crank them up
				{
					return qfalse;
				}
			}
		}
		return qtrue;
	}

	static qboolean G_Dismemberable2(const gentity_t * self, const int hit_loc)
	{
		if (self->client->dismembered)
		{
			//cannot dismember me right now
			return qfalse;
		}
		if (!debug_subdivision->integer && g_saberRealisticCombat->integer < 2)
		{
			if (g_dismemberProbabilities->value <= 0.0f)
			{
				//add the passed-in damage to the locationDamage array, check to see if it's taken enough damage to actually dismember
				if (self->locationDamage[hit_loc] < self->client->ps.stats[STAT_MAX_HEALTH] * hitLocHealthPercentage[
					hit_loc])
				{
					//this location has not taken enough damage to dismember
					return qfalse;
				}
			}
		}
		return qtrue;
	}

	constexpr auto MAX_VARIANTS = 8;

	qboolean G_GetRootSurfNameWithVariant(gentity_t * ent, const char* root_surf_name, char* return_surf_name,
		const int return_size)
	{
		if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], root_surf_name))
		{
			//see if the basic name without variants is on
			Q_strncpyz(return_surf_name, root_surf_name, return_size);
			return qtrue;
		}
		//check variants
		for (int i = 0; i < MAX_VARIANTS; i++)
		{
			Com_sprintf(return_surf_name, return_size, "%s%c", root_surf_name, 'a' + i);
			if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], return_surf_name))
			{
				return qtrue;
			}
		}
		Q_strncpyz(return_surf_name, root_surf_name, return_size);
		return qfalse;
	}

	/// leaving this here for now just incase we want to use it later.JaseSolaris

	qboolean G_DoDismemberment(gentity_t * self, vec3_t point, const int mod, const int hit_loc,
		const qboolean force = qfalse)
	{
		if (mod == MOD_SABER && WP_SaberBodyNoCut(self))
		{// a thrown saber sticks (or is stuck) in this body: a normal death, no saber cut or dismemberment (DH 2026-11-01)
			return qfalse;
		}
		if ((g_dismemberment->integer || g_saberRealisticCombat->integer > 1) && mod == MOD_SABER) //only lightsaber
		{
			if (!g_standard_humanoid(self) || G_SaberSliceNoHitSurfaces(self))
			{
				// own skeleton (droids, creatures): the saber cuts it where the cut table knows its bones (DH 2026-10-31).
				// qfalse: no "lost the right hand" anim for these
				if (G_SaberSliceCvar()->integer && self->client)
				{
					G_SaberSlice(self, hit_loc);
				}
				return qfalse;
			}
			// (MD team, 23.11.) Saber Slice: the slice does not wait for a hit location. With saber damage Low / Medium the saber
			// code only passes one on when the classic test lets the blow through (the NPC's dismember chances, the blade square
			// to the limb's cap) - mostly it does not, the blow arrived here with HL_NONE and neither a slice nor a limb cut was
			// made (ten stormtroopers at Medium: 7 saber deaths, 0 cuts; at Very High 10 and 9). The slice cuts where the blade
			// touched (G_SaberSliceSetHit, set just before the damage), so such a blow goes straight to it.
			if (hit_loc == HL_NONE && g_dismemberment->integer > 0 && G_SaberSliceCvar()->integer && self->client
				&& !s_wampaArmCut && !G_SaberSliceExcluded(self))
			{
				return G_SaberSlice(self, hit_loc);
			}
			if (g_standard_humanoid(self)
				&& (force || g_dismemberProbabilities->value > 0.0f || G_Dismemberable2(self, hit_loc)))
			{
				const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
				int anim = -1;
				float limb_roll_base = 0, limb_pitch_base = 0;
				qboolean do_dismemberment = qfalse;
				char limb_name[MAX_QPATH] = {};
				char stub_name[MAX_QPATH] = {};
				char limb_cap_name[MAX_QPATH] = {};
				char stub_cap_name[MAX_QPATH] = {};

				// Saber Slice (2026-11-17): the cut goes where the blade hit, so with Saber Slice every Model Dismemberment
				// level above Off cuts the same body parts as High (Low / Medium only limit the Classic limb cuts)
				int dismember_level = g_dismemberment->integer;
				if (dismember_level > 0 && dismember_level < 3 && G_SaberSliceCvar()->integer && self->client
					&& !G_SaberSliceExcluded(self))
				{
					dismember_level = 3;
				}

				switch (hit_loc)
				{
				case HL_LEG_RT:
					if (dismember_level > 1)
					{
						do_dismemberment = qtrue;
						limb_bone = "rtibia";
						rotate_bone = "rtalus";
						G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
						limb_tag_name = "*r_leg_cap_hips";
						stub_tag_name = "*hips_cap_r_leg";
						anim = BOTH_DISMEMBER_RLEG;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_LEG_LT:
					if (dismember_level > 1)
					{
						do_dismemberment = qtrue;
						limb_bone = "ltibia";
						rotate_bone = "ltalus";
						G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
						limb_tag_name = "*l_leg_cap_hips";
						stub_tag_name = "*hips_cap_l_leg";
						anim = BOTH_DISMEMBER_LLEG;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_WAIST:
					if (dismember_level > 2 &&
						(!self->s.number || !self->message))
					{
						do_dismemberment = qtrue;
						limb_bone = "pelvis";
						rotate_bone = "thoracic";
						Q_strncpyz(limb_name, "torso", sizeof limb_name);
						Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
						Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
						limb_tag_name = "*torso_cap_hips";
						stub_tag_name = "*hips_cap_torso";
						anim = BOTH_DISMEMBER_TORSO1;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_CHEST_RT:
				case HL_ARM_RT:
				case HL_BACK_RT:
					if (dismember_level)
					{
						do_dismemberment = qtrue;
						limb_bone = "rhumerus";
						rotate_bone = "rradius";
						G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
						limb_tag_name = "*r_arm_cap_torso";
						stub_tag_name = "*torso_cap_r_arm";
						anim = BOTH_DISMEMBER_RARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_CHEST_LT:
				case HL_ARM_LT:
				case HL_BACK_LT:
					if (dismember_level &&
						(!self->s.number || !self->message))
					{
						//either the player or not carrying a key on my arm
						do_dismemberment = qtrue;
						limb_bone = "lhumerus";
						rotate_bone = "lradius";
						G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
						limb_tag_name = "*l_arm_cap_torso";
						stub_tag_name = "*torso_cap_l_arm";
						anim = BOTH_DISMEMBER_LARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_HAND_RT:
					if (dismember_level)
					{
						do_dismemberment = qtrue;
						limb_bone = "rradiusX";
						rotate_bone = "rhand";
						G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
						limb_tag_name = "*r_hand_cap_r_arm";
						stub_tag_name = "*r_arm_cap_r_hand";
						anim = BOTH_DISMEMBER_RARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_HAND_LT:
					if (dismember_level)
					{
						do_dismemberment = qtrue;
						limb_bone = "lradiusX";
						rotate_bone = "lhand";
						G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
						limb_tag_name = "*l_hand_cap_l_arm";
						stub_tag_name = "*l_arm_cap_l_hand";
						anim = BOTH_DISMEMBER_LARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
					}
					break;
				case HL_HEAD:
					if (dismember_level > 1)
					{
						do_dismemberment = qtrue;
						limb_bone = "cervical";
						rotate_bone = "cranium";
						Q_strncpyz(limb_name, "head", sizeof limb_name);
						Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
						Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
						limb_tag_name = "*head_cap_torso";
						stub_tag_name = "*torso_cap_head";
						anim = BOTH_DISMEMBER_HEAD1;
						limb_roll_base = -1;
						limb_pitch_base = -1;
					}
					break;
				case HL_FOOT_RT:
				case HL_FOOT_LT:
				case HL_CHEST:
				case HL_BACK:
				default:
					break;
				}
				if (do_dismemberment)
				{
					return G_SaberSliceOrDismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
						limb_tag_name,
						stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
				}
			}
		}
		return qfalse;
	}

	qboolean G_DoDismembermentcin(gentity_t * self, vec3_t point, const int mod, const int hit_loc,
		const qboolean force = qfalse)
	{
		if (mod == MOD_SABER) //only lightsaber
		{
			if (g_standard_humanoid(self)
				&& force)
			{
				const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
				int anim = -1;
				float limb_roll_base = 0, limbPitchBase = 0;
				qboolean do_dismemberment = qfalse;
				char limb_name[MAX_QPATH] = {};
				char stub_name[MAX_QPATH] = {};
				char limb_cap_name[MAX_QPATH] = {};
				char stub_cap_name[MAX_QPATH] = {};

				switch (hit_loc)
				{
				case HL_LEG_RT:
					do_dismemberment = qtrue;
					limb_bone = "rtibia";
					rotate_bone = "rtalus";
					G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
					limb_tag_name = "*r_leg_cap_hips";
					stub_tag_name = "*hips_cap_r_leg";
					anim = BOTH_DISMEMBER_RLEG;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_LEG_LT:
					do_dismemberment = qtrue;
					limb_bone = "ltibia";
					rotate_bone = "ltalus";
					G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
					limb_tag_name = "*l_leg_cap_hips";
					stub_tag_name = "*hips_cap_l_leg";
					anim = BOTH_DISMEMBER_LLEG;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_WAIST:
					do_dismemberment = qtrue;
					limb_bone = "pelvis";
					rotate_bone = "thoracic";
					Q_strncpyz(limb_name, "torso", sizeof limb_name);
					Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
					Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
					limb_tag_name = "*torso_cap_hips";
					stub_tag_name = "*hips_cap_torso";
					anim = BOTH_DISMEMBER_TORSO1;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_CHEST_RT:
				case HL_ARM_RT:
				case HL_BACK_RT:
					do_dismemberment = qtrue;
					limb_bone = "rhumerus";
					rotate_bone = "rradius";
					G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
					limb_tag_name = "*r_arm_cap_torso";
					stub_tag_name = "*torso_cap_r_arm";
					anim = BOTH_DISMEMBER_RARM;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_CHEST_LT:
				case HL_ARM_LT:
				case HL_BACK_LT:
					do_dismemberment = qtrue;
					limb_bone = "lhumerus";
					rotate_bone = "lradius";
					G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
					limb_tag_name = "*l_arm_cap_torso";
					stub_tag_name = "*torso_cap_l_arm";
					anim = BOTH_DISMEMBER_LARM;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_HAND_RT:
					do_dismemberment = qtrue;
					limb_bone = "rradiusX";
					rotate_bone = "rhand";
					G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
					limb_tag_name = "*r_hand_cap_r_arm";
					stub_tag_name = "*r_arm_cap_r_hand";
					anim = BOTH_DISMEMBER_RARM;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_HAND_LT:
					do_dismemberment = qtrue;
					limb_bone = "lradiusX";
					rotate_bone = "lhand";
					G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
					limb_tag_name = "*l_hand_cap_l_arm";
					stub_tag_name = "*l_arm_cap_l_hand";
					anim = BOTH_DISMEMBER_LARM;
					limb_roll_base = 0;
					limbPitchBase = 0;
					break;
				case HL_HEAD:
					do_dismemberment = qtrue;
					limb_bone = "cervical";
					rotate_bone = "cranium";
					Q_strncpyz(limb_name, "head", sizeof limb_name);
					Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
					Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
					limb_tag_name = "*head_cap_torso";
					stub_tag_name = "*torso_cap_head";
					anim = BOTH_DISMEMBER_HEAD1;
					limb_roll_base = -1;
					limbPitchBase = -1;
					break;
				case HL_FOOT_RT:
				case HL_FOOT_LT:
				case HL_CHEST:
				case HL_BACK:
				default:
					break;
				}
				if (do_dismemberment)
				{
					return G_SaberSliceOrDismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
						limb_tag_name,
						stub_tag_name, anim, limb_roll_base, limbPitchBase, hit_loc);
				}
			}
		}
		return qfalse;
	}

	// a pistol hit (G_IsPistolWeapon): G_DoGunDismemberment takes an arm or a hand, nothing else (DH 2026-10-31)
	static qboolean s_gun_arms_only = qfalse;

	// The gun MODs that also cut a body that is already dead (player_die). The clone rifle, repeater alt, disruptor (not
	// the charged sniper shot, that one disintegrates) and concussion were missing (2026-11-09).
	static qboolean G_IsCorpseGunMOD(const int mod)
	{
		switch (mod)
		{
		case MOD_BLASTER:
		case MOD_BLASTER_ALT:
		case MOD_REBELBLASTER:
		case MOD_REBELBLASTER_ALT:
		case MOD_CLONERIFLE:
		case MOD_CLONERIFLE_ALT:
		case MOD_CLONECOMMANDO:
		case MOD_CLONECOMMANDO_ALT:
		case MOD_REBELRIFLE:
		case MOD_REBELRIFLE_ALT:
		case MOD_BOBA:
		case MOD_BOBA_ALT:
		case MOD_BOWCASTER:
		case MOD_BOWCASTER_ALT:
		case MOD_REPEATER:
		case MOD_REPEATER_ALT:
		case MOD_DISRUPTOR:
		case MOD_CONC:
		case MOD_CONC_ALT:
		case MOD_FLECHETTE:
		case MOD_EMPLACED:
			return qtrue;
		default:
			return qfalse;
		}
	}

	static qboolean G_DoGunDismemberment(gentity_t * self, vec3_t point, const int mod, const int hit_loc, const qboolean gun_shot)
	{
		if (gun_shot || G_IsCorpseGunMOD(mod))
		{
			if (g_gundismemberment->integer > 0)
			{
				if (g_standard_humanoid(self) && !NPC_IsNotDismemberable(self)
					&& g_dismemberProbabilities->value > 0.0f)
				{
					const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name =
						nullptr;
					int anim = -1;
					float limb_roll_base = 0, limb_pitch_base = 0;
					qboolean do_dismemberment = qfalse;
					char limb_name[MAX_QPATH] = {};
					char stub_name[MAX_QPATH] = {};
					char limb_cap_name[MAX_QPATH] = {};
					char stub_cap_name[MAX_QPATH] = {};

					switch (hit_loc)
					{
					case HL_LEG_RT:
						do_dismemberment = qtrue;
						limb_bone = "rtibia";
						rotate_bone = "rtalus";
						G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
						limb_tag_name = "*r_leg_cap_hips";
						stub_tag_name = "*hips_cap_r_leg";
						anim = BOTH_DISMEMBER_RLEG;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_LEG_LT:
						do_dismemberment = qtrue;
						limb_bone = "ltibia";
						rotate_bone = "ltalus";
						G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
						limb_tag_name = "*l_leg_cap_hips";
						stub_tag_name = "*hips_cap_l_leg";
						anim = BOTH_DISMEMBER_LLEG;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_WAIST:
						do_dismemberment = qtrue;
						limb_bone = "pelvis";
						rotate_bone = "thoracic";
						Q_strncpyz(limb_name, "torso", sizeof limb_name);
						Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
						Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
						limb_tag_name = "*torso_cap_hips";
						stub_tag_name = "*hips_cap_torso";
						anim = BOTH_DISMEMBER_TORSO1;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
						// a gun hit on the chest or back takes nothing, only arm and hand hits take arms
					case HL_ARM_RT:
						do_dismemberment = qtrue;
						limb_bone = "rhumerus";
						rotate_bone = "rradius";
						G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
						limb_tag_name = "*r_arm_cap_torso";
						stub_tag_name = "*torso_cap_r_arm";
						anim = BOTH_DISMEMBER_RARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_ARM_LT:
						do_dismemberment = qtrue;
						limb_bone = "lhumerus";
						rotate_bone = "lradius";
						G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
						limb_tag_name = "*l_arm_cap_torso";
						stub_tag_name = "*torso_cap_l_arm";
						anim = BOTH_DISMEMBER_LARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_HAND_RT:
						do_dismemberment = qtrue;
						limb_bone = "rradiusX";
						rotate_bone = "rhand";
						G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
						limb_tag_name = "*r_hand_cap_r_arm";
						stub_tag_name = "*r_arm_cap_r_hand";
						anim = BOTH_DISMEMBER_RARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_HAND_LT:
						do_dismemberment = qtrue;
						limb_bone = "lradiusX";
						rotate_bone = "lhand";
						G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
						G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
						Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
						Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
						limb_tag_name = "*l_hand_cap_l_arm";
						stub_tag_name = "*l_arm_cap_l_hand";
						anim = BOTH_DISMEMBER_LARM;
						limb_roll_base = 0;
						limb_pitch_base = 0;
						break;
					case HL_HEAD:
						do_dismemberment = qtrue;
						limb_bone = "cervical";
						rotate_bone = "cranium";
						Q_strncpyz(limb_name, "head", sizeof limb_name);
						Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
						Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
						limb_tag_name = "*head_cap_torso";
						stub_tag_name = "*torso_cap_head";
						anim = BOTH_DISMEMBER_HEAD1;
						limb_roll_base = -1;
						limb_pitch_base = -1;
						break;
					case HL_FOOT_RT:
					case HL_FOOT_LT:
					case HL_CHEST:
					case HL_BACK:
					default:
						break;
					}
					if (s_gun_arms_only && hit_loc != HL_ARM_RT && hit_loc != HL_ARM_LT && hit_loc != HL_HAND_RT
						&& hit_loc != HL_HAND_LT)
					{
						do_dismemberment = qfalse; // a pistol takes an arm or a hand at the most
					}
					if (do_dismemberment)
					{
						return G_Dismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
							limb_tag_name, stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
					}
				}
			}
		}
		return qfalse;
	}
#else
		piece->epGravFactor = 0;
		VectorScale(ent->client->ps.velocity, 0.4f, piece->epVelocity);
		VectorMA(piece->epVelocity, SaberSlice_IsTorso(best_bone) ? 25.0f : 50.0f, swing, piece->epVelocity);
		VectorMA(piece->epVelocity, 12.0f, normal, piece->epVelocity);
		piece->epVelocity[2] += SaberSlice_IsTorso(best_bone) ? 8.0f : 18.0f;
	}
	{
		trace_t tr = { 0 };
		trap->Trace(&tr, piece->r.currentOrigin, piece->r.mins, piece->r.maxs, piece->r.currentOrigin, piece->s.number,
			piece->clipmask, qfalse, 0, 0);
		if (tr.startsolid)
		{
			VectorSet(piece->SHR_mins, -2, -2, -2);
			VectorSet(piece->SHR_maxs, 2, 2, 2);
		}
	}
	G_LimbBodyStart(piece, ent, best_seg->bone, best_bone, bone_plane); // (DH 2026-12-04: its points, before this cut counts as the body's)
	trap->LinkEntity((sharedEntity_t*)piece);
	if (SaberSlice_IsTorso(best_bone))
	{
		G_HeldBodyGripToPieceMP(ent, piece); // (DH 2026-12-03: the upper half stays in the grip)
	}

	if (ent->saberSliceCount >= 0 && ent->saberSliceCount < 4)
	{
		ent->saberSliceGoneSlot[ent->saberSliceCount] = best_bone;
		memcpy(ent->saberSliceGonePlane[ent->saberSliceCount], bone_plane, sizeof(bone_plane));
		ent->saberSliceGoneOwned[ent->saberSliceCount][0] = cut_owners[0];
		ent->saberSliceGoneOwned[ent->saberSliceCount][1] = cut_owners[1];
	}
	ent->saberSliceCount++;
	ent->saberSliceBones |= 1 << best_bone;

	// sparks where the blade went through
	{
		gentity_t* te = G_TempEntity(cut_center, EV_SABER_BODY_HIT);
		te->s.otherEntityNum = ent->s.number;
		te->s.otherentityNum2 = enemy ? enemy->s.number : ENTITYNUM_NONE;
		te->s.weapon = 0; //saberNum
		te->s.legsAnim = 0; //bladeNum
		VectorCopy(cut_center, te->s.origin);
		VectorCopy(normal, te->s.angles);
		te->s.eventParm = 16; //lots of sparks
	}

	// only one cut per hit - but for the second arm that lies on this one
	if (s_saberSliceOnly < 0 && G_FourArmsModel(ent) && !G_FourArmsOut(ent) && G_SaberSliceTwin(best_bone) >= 0)
	{
		s_saberSliceOnly = G_SaberSliceTwin(best_bone);
		G_SaberSlice(ent, enemy);
		s_saberSliceOnly = -1;
	}
	s_saberSliceHit.victim = ENTITYNUM_NONE;
	return qtrue;
}
#endif

static int G_CheckSpecialDeathAnim(gentity_t * self)
{
	int death_anim = -1;

#ifdef SP_GAME
	if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_L
		|| self->client->ps.legsAnim == BOTH_GETUP_BROLL_R)
	{
		//rolling away to the side on our back
		death_anim = BOTH_DEATH_LYING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_FROLL_L
		|| self->client->ps.legsAnim == BOTH_GETUP_FROLL_R)
	{
		//rolling away to the side on our front
		death_anim = BOTH_DEATH_LYING_DN;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_F
		&& self->client->ps.legsAnimTimer > 350)
	{
		//kicking up
		death_anim = BOTH_DEATH_FALLING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_B
		&& self->client->ps.legsAnimTimer > 950)
	{
		//on back, rolling back to get up
		death_anim = BOTH_DEATH_LYING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_B
		&& self->client->ps.legsAnimTimer <= 950
		&& self->client->ps.legsAnimTimer > 250)
	{
		//flipping over backwards
		death_anim = BOTH_FALLDEATH1LAND;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_FROLL_B
		&& self->client->ps.legsAnimTimer <= 1100
		&& self->client->ps.legsAnimTimer > 250)
	{
		//flipping over backwards
		death_anim = BOTH_FALLDEATH1LAND;
	}
	else if (PM_InRoll(&self->client->ps))
	{
#else
	if (BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
#endif
		death_anim = BOTH_DEATH_ROLL; //# Death anim from a roll
	}
	else if (PM_FlippingAnim(self->client->ps.legsAnim))
	{
		death_anim = BOTH_DEATH_FLIP; //# Death anim from a flip
	}
#ifdef SP_GAME
	else if (PM_SpinningAnim(self->client->ps.legsAnim))
	{
		float yaw_diff = AngleNormalize180(
			AngleNormalize180(self->client->renderInfo.torsoAngles[YAW]) - AngleNormalize180(
				self->client->ps.viewangles[YAW]));
		if (yaw_diff > 135 || yaw_diff < -135)
		{
			death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
		}
		else if (yaw_diff < -60)
		{
			death_anim = BOTH_DEATH_SPIN_90_R; //# Death anim when facing 90 degrees right
		}
		else if (yaw_diff > 60)
		{
			death_anim = BOTH_DEATH_SPIN_90_L; //# Death anim when facing 90 degrees left
		}
	}
	else if (PM_InKnockDown(&self->client->ps))
	{
		//since these happen a lot, let's handle them case by case
		int anim_length = PM_AnimLength(self->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(self->client->ps.legsAnim));
		if (self->s.number < MAX_CLIENTS)
		{
			switch (self->client->ps.legsAnim)
			{
			case BOTH_KNOCKDOWN1:
			case BOTH_KNOCKDOWN2:
			case BOTH_KNOCKDOWN3:
			case BOTH_KNOCKDOWN4:
			case BOTH_KNOCKDOWN5:
			case BOTH_SLAPDOWNRIGHT:
			case BOTH_SLAPDOWNLEFT:
				anim_length += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
				break;
			default:;
			}
		}
#else
	else if (G_InKnockDown(&self->client->ps))
	{
		//since these happen a lot, let's handle them case by case
		int anim_length = G_EntAnims(self)[self->client->ps.legsAnim].numFrames * fabs(
			G_EntAnims(self)[self->client->ps.legsAnim].frameLerp);
#endif
		switch (self->client->ps.legsAnim)
		{
		case BOTH_KNOCKDOWN1:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 600)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
#ifdef SP_GAME
		case BOTH_PLAYER_PA_3_FLY:
#endif
		case BOTH_KNOCKDOWN2:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 700)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 600)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_KNOCKDOWN3:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 1300)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_KNOCKDOWN4:
#ifdef SP_GAME
		case BOTH_RELEASED:
#endif
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 300)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 350)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			else
			{
				//crouch death
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			break;
		case BOTH_KNOCKDOWN5:
		case BOTH_SLAPDOWNRIGHT:
		case BOTH_SLAPDOWNLEFT:
#ifdef SP_GAME
		case BOTH_LK_DL_ST_T_SB_1_L:
#endif
			if (self->client->ps.SHR_legsAnimTimer < 750)
			{
				//flat
				death_anim = BOTH_DEATH_LYING_DN;
			}
			break;
		case BOTH_GETUP1:
			if (self->client->ps.SHR_legsAnimTimer < 350)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 450)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP2:
			if (self->client->ps.SHR_legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 850)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 500)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP3:
			if (self->client->ps.SHR_legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;
				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_GETUP4:
			if (self->client->ps.SHR_legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 850)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP5:
			if (self->client->ps.SHR_legsAnimTimer > 850)
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 1500)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_GETUP_CROUCH_B1:
			if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 400)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP_CROUCH_F1:
			if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B1:
			if (self->client->ps.SHR_legsAnimTimer < 325)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 725)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.SHR_legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 50)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B2:
			if (self->client->ps.SHR_legsAnimTimer < 575)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 875)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.SHR_legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				//partially up
				death_anim = BOTH_DEATH_FALLING_UP;
			}
			break;
		case BOTH_FORCE_GETUP_B3:
			if (self->client->ps.SHR_legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 775)
			{
				//flipping
				death_anim = BOTH_DEATHBACKWARD2; //backflip
			}
			else
			{
				//lying down
				//partially up
				death_anim = BOTH_DEATH_FALLING_UP;
			}
			break;
		case BOTH_FORCE_GETUP_B4:
			if (self->client->ps.SHR_legsAnimTimer < 325)
			{
				//standing up
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B5:
			if (self->client->ps.SHR_legsAnimTimer < 550)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 1025)
			{
				//kicking up
				death_anim = BOTH_DEATHBACKWARD2; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 50)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B6:
			if (self->client->ps.SHR_legsAnimTimer < 225)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 425)
			{
				//crouching up
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else if (self->client->ps.SHR_legsAnimTimer < 825)
			{
				//flipping up
				death_anim = BOTH_DEATHFORWARD3; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 225)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_F1:
			if (self->client->ps.SHR_legsAnimTimer < 275)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 750)
			{
				//flipping
				death_anim = BOTH_DEATH14;
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_FORCE_GETUP_F2:
			if (self->client->ps.SHR_legsAnimTimer < 1200)
			{
				//standing
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 225)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		default:;
#ifdef SP_GAME
		}
	}
	else if (PM_InOnGroundAnim(&self->client->ps))
	{
		if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
		{
			death_anim = BOTH_DEATH_LYING_UP; //# Death anim when lying on back
		}
		else
		{
			death_anim = BOTH_DEATH_LYING_DN; //# Death anim when lying on front
		}
	}
	else if (PM_CrouchAnim(self->client->ps.legsAnim))
	{
		vec3_t fwd = {};
		AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
		float thrown = DotProduct(fwd, self->client->ps.velocity);
		if (thrown < -200)
		{
			death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
			if (self->client->ps.velocity[2] > 0 && self->client->ps.velocity[2] < 100)
			{
				self->client->ps.velocity[2] = 100;
			}
		}
		else
		{
			death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
#endif
		}
	}

	return death_anim;
	}

#ifdef SP_GAME
extern qboolean PM_FinishedCurrentLegsAnim(gentity_t * self);
#endif

static int G_PickDeathAnim(gentity_t * self, vec3_t point, const int damage, int hit_loc)
{
#ifdef SP_GAME
	int death_anim = -1;
#else
	if (self == NULL)
	{
		return BOTH_DEATH1; // fallback, should never happen
	}

	// Analyzer-safe guard
	gclient_t* cl = self->client;

	int death_anim = -1;
	int max_health = 60; // default for non-clients
	vec3_t obj_velocity = { 0, 0, 0 };

	if (cl != NULL)
	{
		max_health = cl->ps.stats[STAT_MAX_HEALTH];

		if (cl->inSpaceIndex && cl->inSpaceIndex != ENTITYNUM_NONE)
		{
			if (cl->ps.stats[STAT_HEALTH] > 50)
			{
				return BOTH_CHOKE4;
			}
			if (cl->ps.stats[STAT_HEALTH] > 30)
			{
				return BOTH_CHOKE3;
			}
			return BOTH_CHOKE1;
		}

		VectorCopy(cl->ps.velocity, obj_velocity);
	}
	else
	{
		VectorCopy(self->s.pos.trDelta, obj_velocity);
	}
#endif

	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point); //self->hit_loc
	}

#ifdef SP_GAME
	//dead flops...if you are already playing a death animation, I guess it can just return directly
	switch (self->client->ps.legsAnim)
	{
#else
	// If already in a death animation, return -2
	if (cl != NULL)
	{
		switch (cl->ps.legsAnim)
		{
#endif
		case BOTH_DEATH1: //# First Death anim
		case BOTH_DEAD1:
		case BOTH_DEATH2: //# Second Death anim
		case BOTH_DEAD2:
		case BOTH_DEATH8: //#
		case BOTH_DEAD8:
		case BOTH_DEATH13: //#
		case BOTH_DEAD13:
		case BOTH_DEATH14: //#
		case BOTH_DEAD14:
		case BOTH_DEATH16: //#
		case BOTH_DEAD16:
		case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
		case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
#ifdef SP_GAME
			if (PM_FinishedCurrentLegsAnim(self))
			{
				//done with the anim
				death_anim = BOTH_DEADFLOP2;
			}
			else
			{
				death_anim = -2;
			}
			return death_anim;
#else
			death_anim = -2;
			break;
#endif
		case BOTH_DEADFLOP2:
			return BOTH_DEADFLOP2;
		case BOTH_DEATH10: //#
		case BOTH_DEAD10:
		case BOTH_DEATH15: //#
		case BOTH_DEAD15:
		case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
		case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
#ifdef SP_GAME
			if (PM_FinishedCurrentLegsAnim(self))
			{
				//done with the anim
				death_anim = BOTH_DEADFLOP1;
			}
			else
			{
				death_anim = -2;
			}
			return death_anim;
#else
			death_anim = -2;
			break;
#endif
		case BOTH_DEADFLOP1:
			return BOTH_DEADFLOP1;
		case BOTH_DEAD3: //# Third Death finished pose
		case BOTH_DEAD4: //# Fourth Death finished pose
		case BOTH_DEAD5: //# Fifth Death finished pose
		case BOTH_DEAD6: //# Sixth Death finished pose
		case BOTH_DEAD7: //# Seventh Death finished pose
		case BOTH_DEAD9: //#
		case BOTH_DEAD11: //#
		case BOTH_DEAD12: //#
		case BOTH_DEAD17: //#
		case BOTH_DEAD18: //#
		case BOTH_DEAD19: //#
		case BOTH_DEAD20: //#
		case BOTH_DEAD21: //#
		case BOTH_DEAD22: //#
		case BOTH_DEAD23: //#
		case BOTH_DEAD24: //#
		case BOTH_DEAD25: //#
		case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
		case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
		case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		case BOTH_DEATH3: //# Third Death anim
		case BOTH_DEATH4: //# Fourth Death anim
		case BOTH_DEATH5: //# Fifth Death anim
		case BOTH_DEATH6: //# Sixth Death anim
		case BOTH_DEATH7: //# Seventh Death anim
		case BOTH_DEATH9: //#
		case BOTH_DEATH11: //#
		case BOTH_DEATH12: //#
		case BOTH_DEATH17: //#
		case BOTH_DEATH18: //#
		case BOTH_DEATH19: //#
		case BOTH_DEATH20: //#
		case BOTH_DEATH21: //#
		case BOTH_DEATH22: //#
		case BOTH_DEATH23: //#
		case BOTH_DEATH24: //#
		case BOTH_DEATH25: //#
		case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
		case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
		case BOTH_DEATHFORWARD3: //# Second Death in which they get thrown forward
		case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
		case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward
		case BOTH_DEATH1IDLE: //# Idle while close to death
		case BOTH_LYINGDEATH1: //# Death to play when killed lying down
		case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
		case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
		case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
		case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
#ifdef SP_GAME
			return -2;
#else
			death_anim = -2;
			break;
#endif
		case BOTH_DEATH_ROLL: //# Death anim from a roll
		case BOTH_DEATH_FLIP: //# Death anim from a flip
		case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
		case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
		case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
		case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
		case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
		case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
		case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
		case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		case BOTH_RIGHTHANDCHOPPEDOFF:
#ifdef SP_GAME
			return -2;
		default:;
#else
			death_anim = -2;
			break;

		default:
			break;
		}
		if (death_anim == -1 && cl->NPC_class == CLASS_MARK1)
		{
			// (2026-12-23) as SP (Mark1_die): one of the two in which it goes down at once. It has others, there it staggers
			// about for up to six seconds
			return Q_irand(1, 10) > 5 ? BOTH_DEATH2 : BOTH_DEATH1;
		}
		if (death_anim == -1 && cl->NPC_class == CLASS_DROIDEKA)
		{
			return BOTH_DEATH1; // (2026-12-23) as SP
		}
#endif
	}
	// Not currently playing a death animation, so try and get an appropriate one now.
	if (death_anim == -1)
	{
		death_anim = G_CheckSpecialDeathAnim(self);

		if (death_anim == -1)
		{
			//base on hit_loc
			vec3_t fwd = { 0 };

#ifndef SP_GAME
			// Analyzer-safe pointer
			gclient_t* cl = self->client;

			// Guard: if somehow no client, bail out safely
			if (cl == NULL)
			{
				return BOTH_DEATH1; // fallback, should never happen
			}
#endif

			AngleVectors(self->SHR_currentAngles, fwd, NULL, NULL);

#ifdef SP_GAME
			const float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
			const float thrown = DotProduct(fwd, cl->ps.velocity);
#endif
			//death anims
			switch (hit_loc)
			{
			case HL_FOOT_RT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH24; //right foot trips up, spin
				}
				else if (!Q_irand(0, 1))
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				else
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				break;
			case HL_FOOT_LT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH25; //left foot trips up, spin
				}
				else if (!Q_irand(0, 1))
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				else
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				break;
			case HL_LEG_RT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH3; //right leg collapse
				}
				else if (!Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				else
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				break;
			case HL_LEG_LT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH7; //left leg collapse
				}
				else if (!Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				else
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				break;
			case HL_BACK:
				if (fabs(thrown) < 50 || fabs(thrown) < 200 && !Q_irand(0, 3))
				{
#ifdef SP_GAME
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH17; //head/back: croak
					}
					else
					{
						death_anim = BOTH_DEATH10; //back: bend back, fall forward
					}
#else
					death_anim = (Q_irand(0, 1)) ? BOTH_DEATH17 : BOTH_DEATH10;
#endif
				}
				else
				{
					if (!Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH5; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
				}
				break;

#ifdef SP_GAME
			case HL_HAND_RT:
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_LT:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 2) || !
					Q_irand(0, 10))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH9; //chest right: snap, fall forward
					}
					else
					{
						death_anim = BOTH_DEATH20; //chest right: snap, fall forward
					}
				}
				else if (damage <= self->max_health * 0.5 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH3; //chest right: back
				}
				else if (damage <= self->max_health * 0.75 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH6; //chest right: spin
				}
				else
				{
					//TEMP HACK: play spinny deaths less often
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH8; //chest right: spin high
					}
					else
					{
						switch (Q_irand(0, 3))
						{
						default:
						case 0:
							death_anim = BOTH_DEATH9; //chest right: snap, fall forward
							break;
						case 1:
							death_anim = BOTH_DEATH3; //chest right: back
							break;
						case 2:
							death_anim = BOTH_DEATH6; //chest right: spin
							break;
						case 3:
							death_anim = BOTH_DEATH20; //chest right: spin
							break;
						}
					}
				}
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_HAND_LT:
			case HL_BACK_RT:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 2) || !
					Q_irand(0, 10))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH11; //chest left: snap, fall forward
					}
					else
					{
						death_anim = BOTH_DEATH21; //chest left: snap, fall forward
					}
				}
				else if (damage <= self->max_health * 0.5 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH7; //chest left: back
				}
				else if (damage <= self->max_health * 0.75 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH12; //chest left: spin
				}
				else
				{
					//TEMP HACK: play spinny deaths less often
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH14; //chest left: spin high
					}
					else
					{
						switch (Q_irand(0, 3))
						{
						default:
						case 0:
							death_anim = BOTH_DEATH11; //chest left: snap, fall forward
							break;
						case 1:
							death_anim = BOTH_DEATH7; //chest left: back
							break;
						case 2:
							death_anim = BOTH_DEATH12; //chest left: spin
							break;
						case 3:
							death_anim = BOTH_DEATH21; //chest left: spin
							break;
						}
					}
				}
				break;
			case HL_CHEST:
			case HL_WAIST:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || thrown > -50)
				{
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH18; //gut: fall right
					}
					else
					{
						death_anim = BOTH_DEATH19; //gut: fall left
					}
				}
				else if (damage <= self->max_health * 0.5 && !Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 3))
				{
					if (Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH2; //chest: backward short
					}
					else if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH22; //chest: backward short
					}
					else
					{
						death_anim = BOTH_DEATH23; //chest: backward short
					}
				}
				else if (thrown < -300 && Q_irand(0, 1))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATHBACKWARD1; //chest: fly back
					}
					else
					{
						death_anim = BOTH_DEATHBACKWARD2; //chest: flip back
					}
				}
				else if (thrown < -200 && Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH15; //chest: roll backward
				}
				else
				{
					death_anim = BOTH_DEATH1; //chest: backward med
				}
				break;
			case HL_HEAD:
				if (damage <= self->max_health * 0.5 && Q_irand(0, 2))
				{
					death_anim = BOTH_DEATH17; //head/back: croak
				}
				else
				{
					if (Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH13; //head: stumble, fall back
					}
					else
					{
						death_anim = BOTH_DEATH10; //head: stumble, fall back
					}
				}
				break;
			default:
				break;
			}
		}
#else
				// … the rest of your cases remain unchanged …
	}
	}
}

	if (death_anim == -2)
	{
		// (2026-12-15) already in a death anim (or SP's BOTH_RIGHTHANDCHOPPEDOFF): keep it - SP returns -2 there. The
		// validate step below took -2 for an anim the set lacks and picked a random death anim instead
		return death_anim;
#endif
	}

	// Validate.....
	if (death_anim == -1 || !SHR_HasAnimation(self, death_anim))
	{
		if (death_anim == BOTH_DEADFLOP1
			|| death_anim == BOTH_DEADFLOP2)
		{
			//if don't have deadflop, don't do anything
			death_anim = -1;
		}
		else
		{
			// I guess we'll take what we can get.....
#ifdef SP_GAME
			death_anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
#else
			death_anim = PM_PickAnim(self->localAnimIndex, BOTH_DEATH1, BOTH_DEATH25);
#endif
		}
	}

	return death_anim;
	}

#ifdef SP_GAME
int G_CheckLedgeDive(gentity_t * self, const float check_dist, const vec3_t check_vel, const qboolean try_opposite,
	const qboolean try_perp)
{
	//		Intelligent Ledge-Diving Deaths:
	//		If I'm an NPC, check for nearby ledges and fall off it if possible
	//		How should/would/could this interact with knockback if we already have some?
	//		Ideally - apply knockback if there are no ledges or a ledge in that dir
	//		But if there is a ledge and it's not in the dir of my knockback, fall off the ledge instead
	if (!self || !self->client)
	{
		return 0;
	}
#else
int G_CheckLedgeDive(gentity_t * self, const float check_dist, const vec3_t check_vel, const qboolean try_opposite,
	const qboolean try_perp)
{
#endif
	//		Intelligent Ledge-Diving Deaths:
	//		If I'm an NPC, check for nearby ledges and fall off it if possible
	//		How should/would/could this interact with knockback if we already have some?
	//		Ideally - apply knockback if there are no ledges or a ledge in that dir
	//		But if there is a ledge and it's not in the dir of my knockback, fall off the ledge instead
	vec3_t fall_forward_dir = { 0 }, fall_right_dir = { 0 };
	vec3_t angles = { 0 };
	int cliff_fall = 0;

#ifndef SP_GAME
	VectorCopy(vec3_origin, angles);

	if (!self || !self->client)
	{
		return 0;
	}
#endif

	if (check_vel && !VectorCompare(check_vel, vec3_origin))
	{
		//already moving in a dir
		angles[1] = vectoyaw(self->client->ps.velocity);
		AngleVectors(angles, fall_forward_dir, fall_right_dir, NULL);
	}
	else
	{
		//try forward first
		angles[1] = self->client->ps.viewangles[1];
		AngleVectors(angles, fall_forward_dir, fall_right_dir, NULL);
	}
	VectorNormalize(fall_forward_dir);
	float fall_dist = G_CheckForLedge(self, fall_forward_dir, check_dist);
	if (fall_dist >= 128)
	{
		VectorClear(self->client->ps.velocity);
		G_Throw(self, fall_forward_dir, 85);
		self->client->ps.velocity[2] = 100;
		self->client->ps.groundEntityNum = ENTITYNUM_NONE;
	}
	else if (try_opposite)
	{
		VectorScale(fall_forward_dir, -1, fall_forward_dir);
		fall_dist = G_CheckForLedge(self, fall_forward_dir, check_dist);
		if (fall_dist >= 128)
		{
			VectorClear(self->client->ps.velocity);
			G_Throw(self, fall_forward_dir, 85);
			self->client->ps.velocity[2] = 100;
			self->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
	}
	if (!cliff_fall && try_perp)
	{
		//try sides
		VectorNormalize(fall_right_dir);
		fall_dist = G_CheckForLedge(self, fall_right_dir, check_dist);
		if (fall_dist >= 128)
		{
			VectorClear(self->client->ps.velocity);
			G_Throw(self, fall_right_dir, 85);
			self->client->ps.velocity[2] = 100;
		}
		else
		{
			VectorScale(fall_right_dir, -1, fall_right_dir);
			fall_dist = G_CheckForLedge(self, fall_right_dir, check_dist);
			if (fall_dist >= 128)
			{
				VectorClear(self->client->ps.velocity);
				G_Throw(self, fall_right_dir, 85);
				self->client->ps.velocity[2] = 100;
			}
		}
	}
	if (fall_dist >= 256)
	{
		cliff_fall = 2;
	}
	else if (fall_dist >= 128)
	{
		cliff_fall = 1;
	}
	return cliff_fall;
}

/*
==================
GibEntity
==================
*/
static void GibEntity(gentity_t * self)
{
	G_AddEvent(self, EV_GIB_PLAYER, 0);
}

#ifdef SP_GAME
// A gun head or body shot, set by G_Damage for player_die. The MOD stays the real weapon.
enum
{
	GUN_SHOT_NONE,
	GUN_SHOT_BODY,
	GUN_SHOT_HEAD,
	GUN_SHOT_ARMS // a pistol: an arm or a hand at the most, no head or body gibs (DH 2026-10-31)
};
static int s_die_gun_shot = GUN_SHOT_NONE;
#endif

// The MODs the head/body shot weapons fire. Force powers and other non-gun damage can have the attacker as the
// inflictor, so the weapon they hold doesn't make it a gun hit.
static qboolean G_IsGunMOD(const int mod)
{
	switch (mod)
	{
#ifdef SP_GAME
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_REBELBLASTER:
	case MOD_REBELBLASTER_ALT:
	case MOD_CLONERIFLE:
	case MOD_CLONERIFLE_ALT:
	case MOD_CLONECOMMANDO:
	case MOD_CLONECOMMANDO_ALT:
#else
	case MOD_BRYAR_PISTOL:
	case MOD_BRYAR_PISTOL_ALT:
	case MOD_CLONEPISTOL:
	case MOD_CLONEPISTOL_ALT:
	case MOD_BLASTER:
	case MOD_BATTLEDROID:
	case MOD_THEFIRSTORDER:
	case MOD_CLONECARBINE:
	case MOD_REBELBLASTER:
	case MOD_CLONERIFLE:
	case MOD_CLONECOMMANDO:
#endif
	case MOD_Z6_ROTARY_CANNON:
	case MOD_REBELRIFLE:
#ifdef SP_GAME
	case MOD_REBELRIFLE_ALT:
#endif
	case MOD_REY:
	case MOD_REY_ALT:
	case MOD_JANGO:
#ifdef SP_GAME
	case MOD_JANGO_ALT:
	case MOD_BOBA:
	case MOD_BOBA_ALT:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
#else
	case MOD_BOBA:
	case MOD_BOWCASTER:
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT_SPLASH:
#endif
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_DISRUPTOR:
	case MOD_CONC:
	case MOD_CONC_ALT:
#ifdef SP_GAME
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT:
	case MOD_EMPLACED:
	case MOD_ENERGY:
	case MOD_BRYAR:
	case MOD_BRYAR_ALT:
	case MOD_CLONEPISTOL:
	case MOD_CLONEPISTOL_ALT:
#else
	case MOD_TURBLAST:
	case MOD_TARGET_LASER:
	case MOD_VEHICLE:
	case MOD_SENTRY:
#endif
		return qtrue;
	default:
		return qfalse;
	}
}

// The weapons (the inflictor's s.weapon) whose killing shot takes a head or a limb. The repeater was missing (its MOD
// was listed, the weapon not), and the disruptor and concussion are added as in SJE (2026-11-09).
static qboolean G_IsGunShotWeapon(const int weapon)
{
	switch (weapon)
	{
	case WP_BLASTER:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DISRUPTOR:
	case WP_CONCUSSION:
	case WP_FLECHETTE:
	case WP_TUSKEN_RIFLE:
	case WP_TURRET:
	case WP_EMPLACED_GUN:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_REBELBLASTER:
	case WP_CLONECARBINE:
	case WP_CLONECOMMANDO:
	case WP_CLONERIFLE:
	case WP_REBELRIFLE:
	case WP_BOBA:
#ifdef SP_GAME
	case WP_WRIST_BLASTER:
	case WP_DROIDEKA:
	case WP_JAWA:
	case WP_Z6_ROTARY_CANNON:
#else
	case WP_DROIDEKA:
	case WP_Z6_ROTARY_CANNON:
	case WP_WRIST_BLASTER: // (SP's list, 2026-12-15)
#endif
		return qtrue;
	default:
		return qfalse;
	}
}

// Pistols take an arm or a hand at the most, never a head, leg or the body, and no gibs (DH 2026-10-31).
// Same rule in SJE and MD 9, SP and MP. JKG pistol variants share their base pistol's weapon number.
static qboolean G_IsPistolWeapon(const int weapon)
{
	switch (weapon)
	{
#ifdef SP_GAME
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_SBD_BLASTER:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
#else
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
#endif
	case WP_REY:
	case WP_JANGO:
	case WP_CLONEPISTOL:
		return qtrue;
	default:
		return qfalse;
	}
}

static void GibEntity_Headshot(gentity_t * self)
{
	G_AddEvent(self, EV_GIB_PLAYER_HEADSHOT, 0);
	self->client->noHead = qtrue;
}

#ifdef SP_GAME
qboolean G_RagDollDisallowedClass(const class_t npc_class)
{
	switch (npc_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qtrue;

	default:
		return qfalse;
	}
}
/*
==================
player_die
==================
*/
void NPC_SetAnim(gentity_t * ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend);
extern void AI_DeleteSelfFromGroup(const gentity_t * self);
extern void AI_GroupMemberKilled(const gentity_t * self);
extern void G_DrivableATSTDie(gentity_t * self);
extern void Rancor_DropVictim(gentity_t * self);
extern void Wampa_DropVictim(gentity_t * self);
extern void WP_StopForceHealEffects(const gentity_t * self);
extern void Boba_NoDeadFlameThrower(const gentity_t * self);

// award streaks (DH 2026-10-25, g_awardStreaks 1; 0 = the old awards): every 4th kill in a row without dying plays
// "excellent", every 4th kill of a saber user with saber offense 3 or more (without dying) "impressive", and every 4th
// death in a row without a kill "humiliation". The cgame plays them when the counters change (cg_awardsounds 1).
#define AWARD_STREAK		4
#define AWARD_STREAKS_ON	(g_awardStreaks && g_awardStreaks->integer)
static int s_awardKills[MAX_CLIENTS];
static int s_awardSaberKills[MAX_CLIENTS];
static int s_awardDeaths[MAX_CLIENTS];
#endif

// award sounds are only for the player who earned them: NPCs never get one (Jace 2026-11-05)
static qboolean G_AwardHuman(const gentity_t * ent)
{
#ifdef SP_GAME
	return ent && ent->client && ent->s.number == 0 ? qtrue : qfalse;
#else
	return ent && ent->client && ent->s.number < MAX_CLIENTS && ent->s.eType != ET_NPC && !(ent->r.svFlags & SVF_BOT)
		? qtrue : qfalse;
#endif
}

static void G_AwardStreaks(gentity_t * self, gentity_t * attacker)
{
	if (!AWARD_STREAKS_ON || !self->client)
	{
		return;
	}
	if (self->s.number < MAX_CLIENTS)
	{
		s_awardKills[self->s.number] = 0;
		s_awardSaberKills[self->s.number] = 0;
		if (++s_awardDeaths[self->s.number] % AWARD_STREAK == 0 && G_AwardHuman(self))
		{
			self->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
		}
	}
	if (!attacker || attacker == self || !attacker->client || attacker->s.number >= MAX_CLIENTS || OnSameTeam(self, attacker))
	{
		return;
	}
	const int a = attacker->s.number;

	s_awardDeaths[a] = 0;
	if (++s_awardKills[a] % AWARD_STREAK == 0 && G_AwardHuman(attacker))
	{
		attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	}
	if (self->client->ps.weapon == WP_SABER && self->client->ps.SHR_forcePowerLevel[FP_SABER_OFFENSE] >= FORCE_LEVEL_3
		&& ++s_awardSaberKills[a] % AWARD_STREAK == 0 && G_AwardHuman(attacker))
	{
		attacker->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	}
}

#ifdef SP_GAME
extern void G_Shop_Died(gentity_t * victim, gentity_t * attacker);

extern void G_DynDiffDeath(const gentity_t * self, const gentity_t * attacker); // wp_saberblocking.cpp
void player_die(gentity_t * self, gentity_t * inflictor, gentity_t * attacker,
	const int damage, const int means_of_death, const int dflags, const int hit_loc)
{
	G_DynDiffDeath(self, attacker); // g_dynamicDifficulty (2026-11-22)
	// a wampa or rancor dying with a victim in its hand: no saber slice on it in this death (s_noSliceDying, DH 2026-11-11)
	const NoSliceDyingGuard no_slice_dying(self->client && (self->client->NPC_class == CLASS_WAMPA || self->client->NPC_class == CLASS_RANCOR)
		&& self->count && self->activator ? self : s_noSliceDying);
	const int gun_shot = s_die_gun_shot;
	s_die_gun_shot = GUN_SHOT_NONE;
	int      anim = 0;
	int      contents = 0;
	qboolean death_script = qfalse;
	qboolean last_in_group = qfalse;
	qboolean special_anim = qfalse;
	qboolean holding_saber = qfalse;
	int      cliff_fall = 0;
#else
void player_die(gentity_t * self, const gentity_t * inflictor, gentity_t * attacker, const int damage, const int means_of_death)
{
	G_DynDiffDeath(self, attacker); // g_dynamicDifficulty (2026-11-22)
	const int gun_shot = s_die_gun_shot;
	s_die_gun_shot = GUN_SHOT_NONE;
	int killer = 0;
	int i = 0;
	char* killer_name = NULL, * obit = NULL;
	qboolean special_anim = qfalse;
	char buf[512] = { 0 };
#endif

	if (!self->client)
	{
		return; // only clients die here: self->client is used unchecked all through
	}

	// -----------------------------------------------------------------
	// 0. Cleanup hooks / stuns
	// -----------------------------------------------------------------
	if (self->client->hook)
	{
		// free it!
		Weapon_HookFree(self->client->hook);
	}

	if (self->client->stun)
	{
		// free it!
		Weapon_StunFree(self->client->stun);
	}

#ifdef SP_GAME
	if (self->client->ps.pm_type != PM_DEAD)
	{
		G_Shop_Died(self, attacker); // the shop (2026-11-01, g_pazaak.cpp): credits for the player's kills, the loss when he dies
	}

	// -----------------------------------------------------------------
	// 1. Already dead: handle dismemberment / twitching / MARK1 cleanup
	// -----------------------------------------------------------------
	if (self->client->ps.pm_type == PM_DEAD &&
		((means_of_death != MOD_SNIPER && means_of_death != MOD_PROJECTION_END) ||
			(self->flags & FL_DISINTEGRATED)))
	{
		if (self->client->NPC_class == CLASS_MARK1)
		{
			DeathFX(self);
			self->takedamage = qfalse;
			self->client->ps.eFlags |= EF_NODRAW;
			self->contents = 0;
			self->e_ThinkFunc = thinkF_G_FreeEntity;
			self->nextthink = level.time + FRAMETIME;
		}
		else
		{
			anim = G_PickDeathAnim(self, self->pos1, damage, hit_loc);

			if ((dflags & DAMAGE_DISMEMBER) || means_of_death == MOD_SABER)
			{
				G_DoDismemberment(self, self->pos1, means_of_death, hit_loc);
			}
			else if (g_gundismemberment->integer > 0
				&& G_IsCorpseGunMOD(means_of_death)
				&& (!inflictor || !G_IsPistolWeapon(inflictor->s.weapon)) // pistols never cut a body that is already dead
				&& !NPC_IsNotDismemberable(self))
			{
				GibEntity(self);
				G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qfalse);
			}

			if (anim >= 0)
			{
				NPC_SetAnim(self, SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}
		}
		return;
	}

	// -----------------------------------------------------------------
	// 2. Vehicle handling (eject, send vehicle to death, throw pilot)
	// -----------------------------------------------------------------
	if (self->client && self->client->NPC_class != CLASS_VEHICLE && self->s.m_iVehicleNum != 0)
	{
		Vehicle_t* p_veh = g_entities[self->s.m_iVehicleNum].m_pVehicle;

		if (p_veh)
		{
			if (p_veh->m_pOldPilot != self && p_veh->m_pPilot != self)
			{
#ifdef _DEBUG
				Com_Printf("How did we get to this point?");
#endif
			}
			else
			{
				p_veh->m_pVehicleInfo->Eject(p_veh, self, qtrue);

				if (p_veh->m_pVehicleInfo->type == VH_SPEEDER &&
					p_veh->m_pParentEntity &&
					p_veh->m_pParentEntity->client)
				{
					gentity_t* parent = p_veh->m_pParentEntity;
					float      cur_speed = VectorLength(parent->client->ps.velocity);

					if (cur_speed > p_veh->m_pVehicleInfo->speedMax * 0.5f)
					{
						p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 10000);
						p_veh->m_ulFlags |= VEH_OUTOFCONTROL;

						VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);

						if (cur_speed < p_veh->m_pVehicleInfo->speedMax * 0.9f)
						{
							VectorNormalize(parent->pos3);
							if (fabsf(parent->pos3[2]) < 0.3f)
							{
								VectorScale(parent->pos3,
									p_veh->m_pVehicleInfo->speedMax * 1.25f,
									parent->pos3);
							}
							else
							{
								VectorClear(parent->pos3);
							}
						}

						if (parent->pos3[0] || parent->pos3[1])
						{
							vec3_t throw_dir = {};

							VectorCopy(parent->client->ps.velocity, throw_dir);
							VectorNormalize(throw_dir);
							throw_dir[2] += 0.3f;

							self->client->noRagTime = -1;
							cur_speed /= 10.0f;
							if (cur_speed < 50.0f)
							{
								cur_speed = 50.0f;
							}
							if (throw_dir[2] < 0.0f)
							{
								throw_dir[2] = fabsf(throw_dir[2]);
							}
							if (fabsf(throw_dir[0]) < 0.2f)
							{
								throw_dir[0] = Q_flrand(-0.5f, 0.5f);
							}
							if (fabsf(throw_dir[1]) < 0.2f)
							{
								throw_dir[1] = Q_flrand(-0.5f, 0.5f);
							}
							G_Throw(self, throw_dir, cur_speed);
						}
					}
				}
			}
		}
		else
		{
#ifdef _DEBUG
			Com_Printf("Debug: player_die - vehicle index %d has no Vehicle_t\n", self->s.m_iVehicleNum);
#endif
		}
	}

#ifndef FINAL_BUILD
	if (d_saberCombat->integer && attacker && attacker->client)
	{
		gi.Printf(S_COLOR_YELLOW "combatant %s died, killer anim = %s\n",
			self->targetname,
			animTable[attacker->client->ps.torsoAnim].name);
	}
#endif

	// -----------------------------------------------------------------
	// 3. Shields, special classes, NPC cleanup, groups, temp goals
	// -----------------------------------------------------------------

	// Remove bubble shield
	if (self->client &&
		((self->flags & FL_SHIELDED) || self->client->ps.powerups[PW_GALAK_SHIELD]))
	{
		TurnBarrierOff(self);
	}

	if (self->client &&
		(self->client->NPC_class == CLASS_BOBAFETT
			|| self->client->NPC_class == CLASS_MANDALORIAN
			|| self->client->NPC_class == CLASS_JANGO
			|| self->client->NPC_class == CLASS_JANGODUAL
			|| self->client->NPC_class == CLASS_ROCKETTROOPER
			|| rocket_trooper_player(self)))
	{
		Boba_NoDeadFlameThrower(self);
	}

	if (self->NPC)
	{
		if (NAV::HasPath(self))
		{
			NAV::ClearPath(self);
		}

		if (self->NPC->troop)
		{
			NPC_LeaveTroop(self);
		}

		G_CheckCharmed(self);
		G_CheckFeared(self);

		// Assassin droid / droideka shields
		if (self->client &&
			self->client->NPC_class == CLASS_ASSASSIN_DROID &&
			(self->flags & FL_SHIELDED))
		{
			self->flags &= ~FL_SHIELDED;
			self->client->ps.stats[STAT_ARMOR] = 0;
			self->client->ps.powerups[PW_GALAK_SHIELD] = 0;
			gi.G2API_SetSurfaceOnOff(&self->ghoul2[self->playerModel], "force_shield", TURN_OFF);
		}
		if (self->client &&
			self->client->NPC_class == CLASS_DROIDEKA &&
			(self->flags & FL_SHIELDED))
		{
			self->flags &= ~FL_SHIELDED;
			self->client->ps.stats[STAT_ARMOR] = 0;
			self->client->ps.powerups[PW_GALAK_SHIELD] = 0;
			gi.G2API_SetSurfaceOnOff(&self->ghoul2[self->playerModel], "force_shield", TURN_OFF);
		}

		if (self->client && self->client->NPC_class == CLASS_HOWLER)
		{
			G_StopEffect(G_EffectIndex("howler/sonic"),
				self->playerModel, self->genericBolt1, self->s.number);
		}

		if (self->client && jedi_waiting_ambush(self))
		{
			self->client->noclip = qfalse;
		}

		NPC_FreeCombatPoint(self->NPC->combatPoint);

		if (self->NPC->group)
		{
			if (self->NPC->group->numGroup < 2)
			{
				last_in_group = qtrue;
			}
			else
			{
				last_in_group = qfalse;
			}
#else
	if (attacker->NPC && attacker->client->NPC_class == CLASS_SEEKER && means_of_death == MOD_SEEKER)
	{
		//attacker was a player's seeker item
		if (attacker->client->leader //has leader
			&& attacker->client->leader->client //leader is a client
			&& attacker->client->leader->client->remote == attacker) //has us as their remote.
		{
			//item has valid parent, make them the true attacker
			attacker = attacker->client->leader;
		}
	}

	if (self->client->ps.pm_type == PM_DEAD)
	{
		return;
	}

	if (level.intermissiontime)
	{
		return;
	}

	if (!attacker)
		return;

	G_Shop_Died(self, attacker); // the shop (2026-11-01, g_pazaak.c): credits for a player's kills, the loss when a player dies

	//check player stuff
	g_dontFrickinCheck = qfalse;

	if (level.gametype == GT_SINGLE_PLAYER && g_lms.integer == 1)
	{
		gentity_t* throw_dir = &g_entities[self->client->ps.otherKiller];
		throw_dir->liveExp++;
		if (throw_dir->liveExp >= g_liveExp.integer)
		{
			throw_dir->lives++;
			throw_dir->liveExp = 0;
#ifdef _DEBUG
			trap->Print("You now have %i lives.", throw_dir->lives);
#endif
		}
	}

	if (level.gametype == GT_POWERDUEL)
	{
		//don't want to wait til later in the frame if this is the case
		CheckExitRules();

		if (level.intermissiontime)
		{
			return;
		}
	}

	if (self->s.eType == ET_NPC &&
		self->s.NPC_class == CLASS_VEHICLE &&
		self->m_pVehicle &&
		!self->m_pVehicle->m_pVehicleInfo->explosionDelay &&
		(self->m_pVehicle->m_pPilot || self->m_pVehicle->m_iNumPassengers > 0 || self->m_pVehicle->m_pDroidUnit))
	{
		//kill everyone on board in the name of the attacker... if the vehicle has no death delay
		gentity_t* throw_dir = NULL;
		gentity_t* kill_ent = NULL;

		if (self->client->ps.otherKillerTime >= level.time)
		{
			//use the last attacker
			throw_dir = &g_entities[self->client->ps.otherKiller];
			if (!throw_dir->inuse || !throw_dir->client)
			{
				throw_dir = NULL;
			}
			else
			{
				if (throw_dir->s.number >= MAX_CLIENTS &&
					throw_dir->s.eType == ET_NPC &&
					throw_dir->s.NPC_class == CLASS_VEHICLE &&
					throw_dir->m_pVehicle &&
					throw_dir->m_pVehicle->m_pPilot)
				{
					gentity_t* p_veh = &g_entities[throw_dir->m_pVehicle->m_pPilot->s.number];
					if (p_veh->inuse && p_veh->client)
					{
						//give the pilot of the offending vehicle credit for the kill
						throw_dir = p_veh;
					}
				}
			}
		}
		else if (attacker && attacker->inuse && attacker->client)
		{
			if (attacker->s.number >= MAX_CLIENTS &&
				attacker->s.eType == ET_NPC &&
				attacker->s.NPC_class == CLASS_VEHICLE &&
				attacker->m_pVehicle &&
				attacker->m_pVehicle->m_pPilot)
			{
				//set vehicles pilot's killer as murderer
				throw_dir = &g_entities[attacker->m_pVehicle->m_pPilot->s.number];
				if (throw_dir->inuse && throw_dir->client && throw_dir->client->ps.otherKillerTime >= level.time)
				{
					throw_dir = &g_entities[throw_dir->client->ps.otherKiller];
					if (!throw_dir->inuse || !throw_dir->client)
					{
						throw_dir = NULL;
					}
				}
				else
				{
					throw_dir = NULL;
				}
			}
			else
			{
				throw_dir = &g_entities[attacker->s.number];
			}
		}
		else if (self->m_pVehicle->m_pPilot)
		{
			throw_dir = (gentity_t*)self->m_pVehicle->m_pPilot;
			if (!throw_dir->inuse || !throw_dir->client)
			{
				throw_dir = NULL;
			}
		}

		//no valid murderer.. just use self I guess
		if (!throw_dir)
		{
			throw_dir = self;
		}

		if (self->m_pVehicle->m_pVehicleInfo->hideRider)
		{
			//pilot is *inside* me, so kill him, too
			kill_ent = (gentity_t*)self->m_pVehicle->m_pPilot;
			if (kill_ent && kill_ent->inuse && kill_ent->client)
			{
				G_Damage(kill_ent, throw_dir, throw_dir, NULL, kill_ent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
					MOD_BLASTER);
			}
			if (self->m_pVehicle->m_pVehicleInfo)
			{
				//FIXME: this wile got stuck in an endless loop, that's BAD!!  This method SUCKS (not initting "i", not incrementing it or using it directly, all sorts of badness), so I'm rewriting it
				//while (i < self->m_pVehicle->m_iNumPassengers)
				const int num_pass = self->m_pVehicle->m_iNumPassengers;
				for (i = 0; i < num_pass && self->m_pVehicle->m_iNumPassengers; i++)
				{
					//go through and eject the last passenger
					kill_ent = (gentity_t*)self->m_pVehicle->m_ppPassengers[self->m_pVehicle->m_iNumPassengers - 1];
					if (kill_ent)
					{
						self->m_pVehicle->m_pVehicleInfo->Eject(self->m_pVehicle, (bgEntity_t*)kill_ent, qtrue);
						if (kill_ent->inuse && kill_ent->client)
						{
							G_Damage(kill_ent, throw_dir, throw_dir, NULL, kill_ent->client->ps.origin, 99999,
								DAMAGE_NO_PROTECTION, MOD_BLASTER);
						}
					}
				}
			}
		}
		kill_ent = (gentity_t*)self->m_pVehicle->m_pDroidUnit;
		if (kill_ent && kill_ent->inuse && kill_ent->client)
		{
			kill_ent->flags &= ~FL_UNDYING;
			G_Damage(kill_ent, throw_dir, throw_dir, NULL, kill_ent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
				MOD_BLASTER);
		}
	}

	self->client->ps.emplacedIndex = 0;

	G_BreakArm(self, 0); //unbreak anything we have broken
	self->client->ps.saberEntityNum = self->client->saberStoredIndex;
	//in case we died while our saber was knocked away.

	if (self->client->ps.weapon == WP_SABER && self->client->saberKnockedTime)
	{
		gentity_t* saberEnt = &g_entities[self->client->ps.saberEntityNum];
		self->client->saberKnockedTime = 0;
		WP_saberReactivate(saberEnt, self);
		saberEnt->r.contents = CONTENTS_LIGHTSABER;
		saberEnt->think = WP_saberBackToOwner;
		saberEnt->nextthink = level.time;
		G_RunObject(saberEnt);
	}

	self->client->bodyGrabIndex = ENTITYNUM_NONE;
	self->client->bodyGrabTime = 0;

	if (self->client->holdingObjectiveItem > 0)
	{
		//carrying a siege objective item - make sure it updates and removes itself from us now in case this is an instant death-respawn situation
		gentity_t* objective_item = &g_entities[self->client->holdingObjectiveItem];

		if (objective_item->inuse && objective_item->think)
		{
			objective_item->think(objective_item);
		}
	}

	if (self->client->inSpaceIndex && self->client->inSpaceIndex != ENTITYNUM_NONE ||
		self->client->ps.eFlags2 & EF2_SHIP_DEATH)
	{
		self->client->noCorpse = qtrue;
	}

	if (self->client->NPC_class != CLASS_VEHICLE
		&& self->client->ps.m_iVehicleNum)
	{
		//I'm riding a vehicle
		//tell it I'm getting off
		const gentity_t* veh = &g_entities[self->client->ps.m_iVehicleNum];

		if (veh->inuse && veh->client && veh->m_pVehicle)
		{
			veh->m_pVehicle->m_pVehicleInfo->Eject(veh->m_pVehicle, (bgEntity_t*)self, qtrue);

			if (veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//go into "die in ship" mode with flag
				self->client->ps.eFlags2 |= EF2_SHIP_DEATH;

				//put me over where my vehicle exploded
				G_SetOrigin(self, veh->client->ps.origin);
				VectorCopy(veh->client->ps.origin, self->client->ps.origin);
			}
		}
		//droids throw heads if they haven't yet
		switch (self->client->NPC_class)
		{
		case CLASS_R2D2:
			if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "head"))
			{
				vec3_t up = { 0 };
				AngleVectors(self->r.currentAngles, NULL, NULL, up);
				G_PlayEffectID(G_EffectIndex("chunks/r2d2head_veh"), self->r.currentOrigin, up);
			}
			break;

		case CLASS_R5D2:
			if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "head"))
			{
				vec3_t up = { 0 };
				AngleVectors(self->r.currentAngles, NULL, NULL, up);
				G_PlayEffectID(G_EffectIndex("chunks/r5d2head_veh"), self->r.currentOrigin, up);
			}
			break;
		default:
			break;
		}
	}

	if (self->NPC)
	{
		//turn off shielding for the assassin droids
		if (self->client && self->client->NPC_class == CLASS_ASSASSIN_DROID)
		{
			BubbleShield_TurnOff(self);
		}
		if (self->client && self->client->NPC_class == CLASS_DROIDEKA)
		{
			// as SP (player_die): the droideka's shield goes when it dies
			Droideka_ShieldOff(self);
			self->client->ps.stats[STAT_ARMOR] = 0;
		}
		if (self->client && jedi_waiting_ambush(self))
		{
			//ambushing trooper
			self->client->noclip = qfalse;
		}
		NPC_FreeCombatPoint(self->NPC->combatPoint, qfalse);
		if (self->NPC->group)
		{
#endif

			AI_GroupMemberKilled(self);
			AI_DeleteSelfFromGroup(self);
		}

		if (self->NPC->tempGoal)
		{
			G_FreeEntity(self->NPC->tempGoal);
			self->NPC->tempGoal = NULL;
		}

#ifdef SP_GAME
		if (self->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			extern void RunEmplacedWeapon(gentity_t * ent, usercmd_t * *ucmd);

			usercmd_t cmd = {};
			usercmd_t* ad_cmd = nullptr;

			memset(&cmd, 0, sizeof(cmd));

			if (self->owner)
			{
				self->owner->s.frame = 0;
				self->owner->startFrame = 0;
				self->owner->endFrame = 0;
				self->owner->svFlags &= ~SVF_ANIMATING;
			}

			cmd.buttons |= BUTTON_USE;
			ad_cmd = &cmd;
			RunEmplacedWeapon(self, &ad_cmd);
		}

		if (self->client &&
			(self->client->NPC_class == CLASS_BOBAFETT
				|| self->client->NPC_class == CLASS_MANDALORIAN
				|| self->client->NPC_class == CLASS_JANGO
				|| self->client->NPC_class == CLASS_JANGODUAL
				|| self->client->NPC_class == CLASS_ROCKETTROOPER
				|| rocket_trooper_player(self)))
		{
			if (self->client->moveType == MT_FLYSWIM ||
				self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				jet_fly_stop(self);
#else
		//if this is a player's seeker droid, remove the item from their inv
		if (self->client && self->client->NPC_class == CLASS_SEEKER)
		{
			//this could be a player's seeker item
			if (self->client->leader //has leader
				&& self->client->leader->client //leader is a client
				&& self->client->leader->client->remote == self) //has us as their remote.
			{
				//yep, this is a player's seeker, switch the attacker entity pointer
				self->client->leader->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_SEEKER);
			}
		}
		if (Boba_Class(self) && self->client->ps.eFlags2 & EF2_FLYING)
		{
			Boba_FlyStop(self);
		}
		else if (self->client->NPC_class == CLASS_ROCKETTROOPER && self->client->ps.eFlags2 & EF2_FLYING)
		{
			RT_FlyStop(self); // as SP (jet_fly_stop): shot down, he falls instead of hanging in the air
		}

		// as SP player_die: a wampa still holding someone when it dies, killed by his saber, loses its right arm and
		// lets him go (AI_Wampa.c G_WampaHeldDeath; G_Damage lets go first in almost every case)
		G_WampaHeldDeath(self, attacker, means_of_death, qtrue);
		if (self->s.NPC_class == CLASS_RANCOR ||
			self->s.NPC_class == CLASS_WAMPA ||
			self->s.NPC_class == CLASS_SAND_CREATURE)
		{
			Rancor_DropVictim(self);
		}
			}

	if (self->r.svFlags & SVF_BOT)
	{
		if (self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_ROCKETTROOPER
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			if (self->client->ps.eFlags2 & EF2_FLYING || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				Boba_FlyStop(self);
#endif
			}
			if (self->client->jetPackOn)
			{
				//disable jetpack temporarily
				Jetpack_Off(self);
				self->client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
			}
#ifdef SP_GAME
		}

		if (self->client && self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.eFlags &= ~EF_SPOTLIGHT;
		}

		if (self->client && self->client->NPC_class == CLASS_SAND_CREATURE)
		{
			self->client->ps.eFlags &= ~EF_NODRAW;
			self->s.eFlags &= ~EF_NODRAW;
		}

		if (self->client && self->client->NPC_class == CLASS_RANCOR)
		{
			if (self->count)
			{
				Rancor_DropVictim(self);
			}
		}

		if (self->client && self->client->NPC_class == CLASS_WAMPA)
		{
			if (self->count)
			{
				if (self->activator &&
					attacker == self->activator &&
					means_of_death == MOD_SABER)
				{
					self->client->dismembered = qfalse;
					s_wampaArmCut = qtrue;
					G_DoDismemberment(self, self->currentOrigin, MOD_SABER, HL_ARM_RT, qtrue);
					s_wampaArmCut = qfalse;
				}
				Wampa_DropVictim(self);
			}
		}

		if (self->NPC->aiFlags & NPCAI_HEAL_ROSH)
		{
			if (self->client->leader)
			{
				self->client->leader->flags &= ~FL_UNDYING;
				if (self->client->leader->client)
				{
					self->client->leader->client->ps.forcePowersKnown &=
						~FORCE_POWERS_ROSH_FROM_TWINS;
				}
			}
		}

		if (self->client->ps.weapons[WP_SCEPTER])
		{
			G_StopEffect(G_EffectIndex("scepter/beam_warmup.efx"),
				self->weaponModel[1], self->genericBolt1, self->s.number);
			G_StopEffect(G_EffectIndex("scepter/beam.efx"),
				self->weaponModel[1], self->genericBolt1, self->s.number);
			G_StopEffect(G_EffectIndex("scepter/slam_warmup.efx"),
				self->weaponModel[1], self->genericBolt1, self->s.number);
			self->s.loopSound = 0;
#endif
		}
	}

	if (attacker && attacker->NPC && attacker->NPC->group &&
		attacker->NPC->group->enemy == self)
	{
		attacker->NPC->group->enemy = NULL;
	}

#ifdef SP_GAME
	// -----------------------------------------------------------------
	// 4. Saber handling, shadowtrooper crystal, use targets
	// -----------------------------------------------------------------
	if (self->s.weapon == WP_SABER)
	{
		holding_saber = qtrue;
	}

	if (self->client &&
		self->client->ps.saberEntityNum != ENTITYNUM_NONE &&
		self->client->ps.saberEntityNum > 0)
	{
		if (self->client->ps.saberInFlight)
		{
			self->client->ps.saber[0].Deactivate();
		}
		else
		{
			if (g_saberPickuppableDroppedSabers->integer)
			{
				TossClientItems(self);
				self->client->ps.weapon = self->s.weapon = WP_NONE;
			}
			else if (((hit_loc != HL_HAND_RT &&
				hit_loc != HL_CHEST_RT &&
				hit_loc != HL_ARM_RT &&
				hit_loc != HL_BACK_LT)
				|| self->client->dismembered
				|| means_of_death != MOD_SABER)
				&& holding_saber == qtrue
				&& (Q_irand(0, 1)
					|| means_of_death == MOD_EXPLOSIVE
					|| means_of_death == MOD_REPEATER_ALT
					|| means_of_death == MOD_FLECHETTE_ALT
					|| means_of_death == MOD_ROCKET
					|| means_of_death == MOD_ROCKET_ALT
					|| means_of_death == MOD_CONC
					|| means_of_death == MOD_CONC_ALT
					|| means_of_death == MOD_THERMAL
					|| means_of_death == MOD_THERMAL_ALT
					|| means_of_death == MOD_DETPACK
					|| means_of_death == MOD_LASERTRIP
					|| means_of_death == MOD_LASERTRIP_ALT
					|| means_of_death == MOD_MELEE
					|| means_of_death == MOD_FORCE_GRIP
					|| means_of_death == MOD_KNOCKOUT
					|| means_of_death == MOD_CRUSH
					|| means_of_death == MOD_IMPACT
					|| means_of_death == MOD_FALLING
					|| means_of_death == MOD_EXPLOSIVE_SPLASH
					|| means_of_death == MOD_DESTRUCTION))
			{
				TossClientItems(self);
				self->client->ps.weapon = self->s.weapon = WP_NONE;
			}
			else
			{
				if (g_entities[self->client->ps.saberEntityNum].inuse)
				{
					G_FreeEntity(&g_entities[self->client->ps.saberEntityNum]);
				}
				self->client->ps.saberEntityNum = ENTITYNUM_NONE;
			}
		}
	}

	if (self->client && self->client->NPC_class == CLASS_SHADOWTROOPER)
	{
		if (Q_stricmpn("shadowtrooper", self->NPC_type, 13) == 0)
		{
			gitem_t* item = FindItemForAmmo(AMMO_FORCE);
			Drop_Item(self, item, 0, qtrue);
		}
	}

	if (means_of_death != MOD_KNOCKOUT)
	{
		G_UseTargets(self, self);
	}

	// -----------------------------------------------------------------
	// 5. Kill tracking, slow-mo death, matrix effects, scoring, drops
	// -----------------------------------------------------------------
	if (attacker)
	{
		if (g_ffamode->integer)
		{
			if (self->client->ps.stats[STAT_HEALTH] <= 3)
			{
				if (attacker->client && !attacker->s.number)
				{
					if (self->client)
					{
						if (self->client->playerTeam == TEAM_ENEMY
							|| self->client->playerTeam == TEAM_FREE
							|| (self->NPC && self->NPC->charmedTime > level.time)
							|| (self->client->playerTeam == TEAM_PLAYER &&
								attacker->client->playerTeam == TEAM_ENEMY))
						{
							attacker->client->sess.missionStats.enemiesKilled++;
						}
					}
					if (attacker != self)
					{
						G_TrackWeaponUsage(attacker, inflictor, 30, means_of_death);
					}
				}
				G_CheckAlmostVictoryScript(attacker);
			}
		}
		else
		{
			if (attacker->client && !attacker->s.number)
			{
				if (self->client)
				{
					if (self->client->playerTeam == TEAM_ENEMY
						|| self->client->playerTeam == TEAM_FREE
						|| (self->NPC && self->NPC->charmedTime > level.time)
						|| (self->client->playerTeam == TEAM_PLAYER &&
							attacker->client->playerTeam == TEAM_ENEMY))
					{
						attacker->client->sess.missionStats.enemiesKilled++;
					}
				}
				if (attacker != self)
				{
					G_TrackWeaponUsage(attacker, inflictor, 30, means_of_death);
				}
			}
			G_CheckVictoryScript(attacker);
		}

		if (d_slowmodeath->integer)
		{
			if (!self->s.number)
			{
				if (means_of_death == MOD_FALLING &&
					self->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					G_StartMatrixEffect(self,
						MEF_NO_VERTBOB | MEF_HIT_GROUND_STOP | MEF_MULTI_SPIN,
						10000, 0.25f);
				}
				else if (means_of_death != MOD_CRUSH)
				{
					G_StartMatrixEffect(self);
				}
			}
			else if (d_slowmodeath->integer < 4)
			{
				if (d_slowmodeath->integer < 3)
				{
					if (!G_JediInRoom(attacker->currentOrigin))
					{
						last_in_group = qtrue;
					}
					else
					{
						last_in_group = qfalse;
					}
				}

				if (!attacker->s.number
					&& (holding_saber == qtrue || self->client->NPC_class == CLASS_WAMPA)
					&& means_of_death == MOD_SABER
					&& attacker->client
					&& attacker->client->ps.weapon == WP_SABER
					&& !attacker->client->ps.saberInFlight
					&& (d_slowmodeath->integer > 2 || last_in_group == qtrue))
				{
					if (attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT || attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV)
					{
						G_StartMatrixEffect(self, MEF_NO_RANGEVAR | MEF_NO_VERTBOB);
					}
					else
					{
						G_StartMatrixEffect(self);
					}
				}
			}
			else
			{
				if (!attacker->s.number
					&& means_of_death == MOD_SABER
					&& attacker->client
					&& attacker->client->ps.weapon == WP_SABER
					&& !attacker->client->ps.saberInFlight
					&& (d_slowmodeath->integer > 4
						|| last_in_group == qtrue
						|| holding_saber == qtrue
						|| self->client->NPC_class == CLASS_WAMPA))
				{
					if (attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT || attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV)
					{
						G_StartMatrixEffect(self, MEF_NO_RANGEVAR | MEF_NO_VERTBOB);
					}
					else
					{
						G_StartMatrixEffect(self);
					}
				}
			}
		}
	}

	self->enemy = attacker;
	self->client->renderInfo.lookTarget = ENTITYNUM_NONE;

	self->client->ps.persistant[PERS_KILLED]++;

	if (self->client->playerTeam == TEAM_PLAYER)
	{
		if ((g_entities[0].inuse && g_entities[0].client) &&
			(self->s.number != 0))
		{
			g_entities[0].client->ps.persistant[PERS_TEAMMATES_KILLED]++;
		}
		else
		{
			cg.missionStatusDeadTime = level.time + 1000;
			cg.zoomMode = 0;
		}
	}

	if (self->s.number == 0 && attacker)
	{
		G_MakeTeamVulnerable();
	}

	G_AwardStreaks(self, attacker);

	if (attacker && attacker->client)
	{
		if (attacker == self || OnSameTeam(self, attacker))
		{
			AddScore(attacker, -1);
#else
	//Cheap method until/if I decide to put fancier stuff in (e.g. sabers falling out of hand and slowly
	//holstering on death like sp)
	if (self->client->ps.weapon == WP_SABER &&
		SHR_SaberActive(&self->client->ps) &&
		self->client->ps.saberEntityNum)
	{
		if (!self->client->ps.saberInFlight &&
			self->client->saber[0].soundOff)
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[0].soundOff);
		}
		if (self->client->saber[1].soundOff &&
			self->client->saber[1].model[0])
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[1].soundOff);
		}
	}

	//Use any target we had
	G_UseTargets(self, self);

	G_DeathSlowMotion(self, attacker, means_of_death, self->s.weapon == WP_SABER || self->client->ps.weapon == WP_SABER);

	// (2026-12-24, dennis) slow motion only in a SOLO mission: so none at the end of a duel any more
	if (g_slowmoDuelEnd.integer && G_MissionSolo() && (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL) && attacker && attacker
		->inuse && attacker->client)
	{
		if (!gDoSlowMoDuel)
		{
			gDoSlowMoDuel = qtrue;
			gSlowMoDuelTime = level.time;
		}
	}

	//Make sure the jetpack is turned off.
	Jetpack_Off(self);

	self->client->ps.heldByClient = 0;
	self->client->beingThrown = 0;
	self->client->doingThrow = 0;
	BG_ClearRocketLock(&self->client->ps);
	self->client->isHacking = 0;
	self->client->ps.hackingTime = 0;

	if (inflictor && inflictor->activator && !inflictor->client && !attacker->client &&
		inflictor->activator->client && inflictor->activator->inuse &&
		inflictor->s.weapon == WP_TURRET)
	{
		attacker = inflictor->activator;
	}

	if (self->client && self->client->ps.isJediMaster)
	{
		special_anim = qtrue;
	}

	//turn off flamethrower
	self->client->flameTime = 0;
	self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
	self->client->ps.userInt3 &= ~(1 << FLAG_WRISTBLASTER);

	//this is set earlier since some of the previous function calls depend on this being
	//set for the g_spawn emergency entity override stuff.
	if (self->NPC)
	{
		self->NPC->timeOfDeath = level.time; //this will change - used for debouncing post-death events

		// dead flying droids (probe, remote, seeker, sentry, interrogator) drop to the floor instead of hanging in
		// the air (DH 2026-11-16)
		switch (self->client->NPC_class)
		{
		case CLASS_PROBE:
		case CLASS_REMOTE:
		case CLASS_SEEKER:
		case CLASS_SENTRY:
		case CLASS_INTERROGATOR:
			self->client->moveType = MT_RUNJUMP;
			self->client->ps.eFlags2 &= ~EF2_FLYING;
			self->client->ps.gravity = g_gravity.value;
			break;
		default:
			break;
		}
	}
	//if he was charging or anything else, kill the sound
	G_MuteSound(self->s.number, CHAN_WEAPON);

	//FIXME: this may not be enough
	if (level.gametype == GT_SIEGE && means_of_death == MOD_TEAM_CHANGE)
		RemoveDetpacks(self);
	else
		BlowDetpacks(self); //blow detpacks if they're planted

	self->client->ps.fd.forceDeactivateAll = 1;

	if ((self == attacker || attacker && !attacker->client) &&
		(means_of_death == MOD_CRUSH || means_of_death == MOD_FALLING || means_of_death == MOD_TRIGGER_HURT ||
			means_of_death ==
			MOD_UNKNOWN) &&
		self->client->ps.otherKillerTime > level.time)
	{
		attacker = &g_entities[self->client->ps.otherKiller];
	}

	// check for an almost capture
	CheckAlmostCapture();

	self->client->ps.pm_type = PM_DEAD;
	self->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	// (2026-12-17) as SP's player_die: the health the pmove goes by follows. An NPC's is synced nowhere else (ClientEndFrame
	// runs for the players only), so an actor a script killed (kill, Q3_Kill: health 0 only) kept his old value and went
	// on as alive in the next pmove (pm_type back to PM_NORMAL): in the intro scenes a corpse stood up again (artus_mine)
	// or took the weapon pose on the torso (kejim_base).
	self->client->ps.stats[STAT_HEALTH] = self->health;

	if (attacker)
	{
		killer = attacker->s.number;
		if (attacker->client)
		{
			killer_name = attacker->client->pers.netname;
		}
		else
		{
			killer_name = "<non-client>";
		}
	}
	else
	{
		killer = ENTITYNUM_WORLD;
		killer_name = "<world>";
	}

	if (killer < 0 || killer >= MAX_CLIENTS)
	{
		killer = ENTITYNUM_WORLD;
		killer_name = "<world>";
	}

	if (means_of_death < 0 || means_of_death >= sizeof modNames / sizeof modNames[0])
	{
		obit = "<bad obituary>";
	}
	else
	{
		obit = modNames[means_of_death];
	}

	// log the victim and attacker's names with the method of death
	Com_sprintf(buf, sizeof buf, "Kill: %i %i %i: %s killed ", killer, self->s.number, means_of_death, killer_name);
	if (self->s.eType == ET_NPC)
	{
		// check for named NPCs
		if (self->targetname)
			Q_strcat(buf, sizeof buf, va("%s (%s) by %s\n", self->NPC_type, self->targetname, obit));
		else
			Q_strcat(buf, sizeof buf, va("%s by %s\n", self->NPC_type, obit));
	}
	else
		Q_strcat(buf, sizeof buf, va("%s by %s\n", self->client->pers.netname, obit));
	G_LogPrintf("%s", buf);

	if (g_austrian.integer
		&& level.gametype == GT_DUEL
		&& level.numPlayingClients >= 2)
	{
		const int spawn_time = level.clients[level.sortedClients[0]].respawnTime > level.clients[level.sortedClients[1]]
			.
			respawnTime
			? level.clients[level.sortedClients[0]].respawnTime
			: level.clients[level.sortedClients[1]].respawnTime;
		G_LogPrintf("Duel Kill Details:\n");
		G_LogPrintf("Kill Time: %d\n", level.time - spawn_time);
		G_LogPrintf("victim: %s, hits on enemy %d\n", self->client->pers.netname,
			self->client->ps.persistant[PERS_HITS]);
		if (attacker && attacker->client)
		{
			G_LogPrintf("killer: %s, hits on enemy %d, health: %d\n", attacker->client->pers.netname,
				attacker->client->ps.persistant[PERS_HITS], attacker->health);
			//also - if MOD_SABER, list the animation and saber style
			if (means_of_death == MOD_SABER)
			{
				G_LogPrintf("killer saber style: %d, killer saber anim %s\n", attacker->client->ps.fd.saberAnimLevel,
					animTable[attacker->client->ps.torsoAnim].name);
			}
		}
	}

	G_LogWeaponKill(killer, means_of_death);
	G_LogWeaponDeath(self->s.number, self->s.weapon);
	if (attacker && attacker->client && attacker->inuse)
	{
		G_LogWeaponFrag(killer, self->s.number);
	}

	// broadcast the death event to everyone
	// (only for a player: an NPC a script has removed is ET_INVISIBLE, not ET_NPC, until it is freed -
	// its obituary made every client leave with "CG_Obituary: target out of range")
	if (self->s.number < MAX_CLIENTS && self->s.eType != ET_NPC && !g_noPDuelCheck)
	{
		gentity_t* ent = G_TempEntity(self->r.currentOrigin, EV_OBITUARY);
		ent->s.eventParm = means_of_death;
		ent->s.otherEntityNum = self->s.number;
		ent->s.otherentityNum2 = killer;
		ent->r.svFlags = SVF_BROADCAST; // send to everyone
		ent->s.isJediMaster = special_anim;
	}

	self->enemy = attacker;

	self->client->ps.persistant[PERS_KILLED]++;

	if (self == attacker)
	{
		self->client->ps.fd.suicides++;
	}

	G_AwardStreaks(self, attacker);

	if (attacker && attacker->client)
	{
		if (self->s.number < MAX_CLIENTS)
		{
			//only remember real clients
			attacker->client->lastkilled_client = self->s.number;
		}

		G_CheckVictoryScript(attacker);

		if (self->s.number >= MAX_CLIENTS //not a player client
			&& self->client //an NPC client
			&& self->client->NPC_class != CLASS_VEHICLE //not a vehicle
			&& self->s.m_iVehicleNum) //a droid in a vehicle
		{
			//no credit for droid, you do get credit for the vehicle kill and the pilot (2 points)
		}
		else if (means_of_death == MOD_COLLISION || means_of_death == MOD_VEH_EXPLOSION)
		{
			//no credit for veh-veh collisions?
		}
		else if (G_IsAmbientNPC(self))
		{
			// map life (2026-11-26, NPC_spawn.c: animals, droids, civilians from sje_ambient.dat): no score, so it does
			// not count towards the frag limit and nobody farms the mice
		}
		else if (attacker == self || OnSameTeam(self, attacker))
		{
			if (level.gametype == GT_DUEL)
			{
				//in duel, if you kill yourself, the person you are dueling against gets a kill for it
				int last_in_group = -1;
				if (level.sortedClients[0] == self->s.number)
				{
					last_in_group = level.sortedClients[1];
				}
				else if (level.sortedClients[1] == self->s.number)
				{
					last_in_group = level.sortedClients[0];
				}

				if (last_in_group >= 0 && last_in_group < MAX_CLIENTS &&
					g_entities[last_in_group].inuse && g_entities[last_in_group].client &&
					last_in_group != attacker->s.number)
				{
					AddScore(&g_entities[last_in_group], 1);
				}
				else
				{
					AddScore(attacker, -1);
				}
			}
			else
			{
				AddScore(attacker, -1);
			}
			if (level.gametype == GT_JEDIMASTER)
			{
				if (self->client && self->client->ps.isJediMaster)
				{
					//killed ourself so return the saber to the original position
					//(to avoid people jumping off ledges and making the saber
					//unreachable for 60 seconds)
					ThrowSaberToAttacker(self, NULL);
					self->client->ps.isJediMaster = qfalse;
				}
			}
		}
		else
		{
			if (level.gametype == GT_JEDIMASTER)
			{
				if (attacker->client && attacker->client->ps.isJediMaster ||
					self->client && self->client->ps.isJediMaster)
				{
					AddScore(attacker, 1);
					AddFatigueKillBonus(attacker, self, means_of_death);

					if (self->client && self->client->ps.isJediMaster)
					{
						ThrowSaberToAttacker(self, attacker);
						self->client->ps.isJediMaster = qfalse;
					}
				}
				else
				{
					const gentity_t* jm_ent = G_GetJediMaster();

					if (jm_ent && jm_ent->client)
					{
						AddScore(jm_ent, 1);
						AddFatigueKillBonus(attacker, self, means_of_death);
					}
				}
#endif
			}
			else
			{
				AddScore(attacker, 1);
				AddFatigueKillBonus(attacker, self, means_of_death);
			}

#ifdef SP_GAME
			if (!AWARD_STREAKS_ON && means_of_death == MOD_FORCE_LIGHTNING && (self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self)))
			{
#else
			if (!AWARD_STREAKS_ON && means_of_death == MOD_FORCE_LIGHTNING && !(self->r.svFlags & SVF_BOT || self->s.eType == ET_NPC))
			{
#endif
				// play humiliation on player (only a human player: bots and NPCs never get award sounds)
				if (G_AwardHuman(attacker))
				{
					attacker->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
					attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
				}
				// also play humiliation on target
				if (G_AwardHuman(self))
				{
					self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_GAUNTLETREWARD;
				}
			}

			// check for two kills in a short amount of time
			// if this is close enough to the last kill, give a reward sound
			if (!AWARD_STREAKS_ON && level.time - attacker->client->lastKillTime < CARNAGE_REWARD_TIME && G_AwardHuman(attacker))
			{
				// play excellent on player
				attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;

				// add the sprite over the player's head
				attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			attacker->client->lastKillTime = level.time;
			}
#ifdef SP_GAME
		else
		{
			AddScore(self, -1);
		}

		contents = gi.pointcontents(self->currentOrigin, -1);

		if (holding_saber == qfalse
			&& !(contents & CONTENTS_NODROP)
			&& means_of_death != MOD_SNIPER
			&& (!self->client || self->client->NPC_class != CLASS_GALAKMECH))
		{
			TossClientItems(self);
		}

		if (means_of_death == MOD_SNIPER)
		{
			if (self->message)
			{
#else
			}
	else
	{
		if (self->client && self->client->ps.isJediMaster)
		{
			//killed ourself so return the saber to the original position
			//(to avoid people jumping off ledges and making the saber
			//unreachable for 60 seconds)
			ThrowSaberToAttacker(self, NULL);
			self->client->ps.isJediMaster = qfalse;
		}

		if (level.gametype == GT_DUEL)
		{
			//in duel, if you kill yourself, the person you are dueling against gets a kill for it
			int last_in_group = -1;
			if (level.sortedClients[0] == self->s.number)
			{
				last_in_group = level.sortedClients[1];
			}
			else if (level.sortedClients[1] == self->s.number)
			{
				last_in_group = level.sortedClients[0];
			}

			if (last_in_group >= 0 && last_in_group < MAX_CLIENTS &&
				g_entities[last_in_group].inuse && g_entities[last_in_group].client &&
				last_in_group != self->s.number)
			{
				AddScore(&g_entities[last_in_group], 1);
			}
			else
			{
				AddScore(self, -1);
			}
		}
		else
		{
			AddScore(self, -1);
		}
	}

	// Add team bonuses
	Team_FragBonuses(self, attacker);

	self->s.powerups &= ~PW_REMOVE_AT_DEATH; //removes everything but electricity and force push

	// if I committed suicide, the flag does not fall, it returns.
	if (means_of_death == MOD_SUICIDE)
	{
		if (self->client->ps.powerups[PW_NEUTRALFLAG])
		{
			// only happens in One Flag CTF
			Team_ReturnFlag(TEAM_FREE);
			self->client->ps.powerups[PW_NEUTRALFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_REDFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_RED);
			self->client->ps.powerups[PW_REDFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_BLUEFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_BLUE);
			self->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
	}

	const int contents = trap->PointContents(self->r.currentOrigin, -1);
	if (!(contents & CONTENTS_NODROP) && !self->client->ps.fallingToDeath && self->client->NPC_class != CLASS_GALAKMECH)
	{
		TossClientItems(self);
	}

	if (means_of_death == MOD_DISRUPTOR_SNIPER && self->s.eType == ET_NPC && self->message
		&& level.gametype == GT_SINGLE_PLAYER)
	{
#endif
		G_DropKey(self);
#ifdef SP_GAME
	}
		}

if (holding_saber == qtrue)
{
	if (self->client->ps.SaberActive())
	{
		self->client->ps.SaberDeactivate();
		G_SoundIndexOnEnt(self, CHAN_AUTO, self->client->ps.saber[0].soundOff);
	}
}
else if (self->s.weapon != WP_BRYAR_PISTOL
	&& self->s.weapon != WP_SBD_BLASTER
	&& self->s.weapon != WP_JAWA
	&& self->s.weapon != WP_DUAL_PISTOL
	&& self->s.weapon != WP_DUAL_CLONEPISTOL
	&& self->s.weapon != WP_WRIST_BLASTER
	&& self->s.weapon != WP_DROIDEKA)
{
	self->s.weapon = WP_NONE;
	G_RemoveWeaponModels(self);
}

self->s.powerups &= ~PW_REMOVE_AT_DEATH;

if (!self->s.number)
{
	self->contents = CONTENTS_CORPSE;
	self->maxs[2] = -8;
}

self->clipmask &= ~(CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP);

// -----------------------------------------------------------------
// 6. Facing, viewentity, force effects, jetpack, hacking
// -----------------------------------------------------------------
if (attacker && self->s.number == 0)
{
	self->client->ps.stats[STAT_DEAD_YAW] =
		AngleNormalize180(self->client->ps.viewangles[YAW]);
}

self->currentAngles[PITCH] = 0;
self->currentAngles[ROLL] = 0;

if (self->NPC)
{
	self->NPC->desiredYaw = 0;
	self->NPC->desiredPitch = 0;
	self->NPC->confusionTime = 0;
	self->NPC->charmedTime = 0;

	if (self->ghoul2.size())
	{
		if (self->chestBolt != -1)
		{
			G_StopEffect("force/rage2", self->playerModel, self->chestBolt, self->s.number);
		}
		if (self->headBolt != -1)
		{
			G_StopEffect("force/confusion", self->playerModel, self->headBolt, self->s.number);
		}
		WP_StopForceHealEffects(self);
	}
}

self->client->ps.stasisTime = 0;
self->client->ps.stasisJediTime = 0;
self->client->ps.darkStasisTime = 0;

VectorCopy(self->currentAngles, self->client->ps.viewangles);

Jetpack_Off(self);

self->client->isHacking = 0;
self->client->ps.hackingTime = 0;

if (player && player->client &&
	player->client->ps.viewEntity == self->s.number)
{
	G_ClearViewEntity(player);
}
else if (!self->s.number &&
	self->client->ps.viewEntity > 0 &&
	self->client->ps.viewEntity < ENTITYNUM_NONE)
{
	G_ClearViewEntity(self);
}

self->s.loopSound = 0;

memset(self->client->ps.powerups, 0, sizeof(self->client->ps.powerups));

// -----------------------------------------------------------------
// 7. Class-specific death handling, anim selection, sounds, alerts
// -----------------------------------------------------------------
if (self->client->ps.eFlags & EF_HELD_BY_RANCOR
	|| self->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
	|| self->client->ps.eFlags & EF_HELD_BY_WAMPA)
{
	// no special handling here
}
else if (self->client->NPC_class == CLASS_MARK1)
{
	Mark1_die(self, inflictor, attacker, damage, means_of_death, dflags, hit_loc);
}
else if (self->client->NPC_class == CLASS_INTERROGATOR)
{
	Interrogator_die(self, inflictor, attacker, damage, means_of_death, dflags, hit_loc);
}
else if (self->client->NPC_class == CLASS_GALAKMECH)
{
	NPC_SetAnim(self, SETANIM_BOTH, BOTH_DEATH1,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
}
else if (self->client->NPC_class == CLASS_ATST)
{
	if (!self->s.number)
	{
		G_DrivableATSTDie(self);
	}
	anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
	if (anim != -1)
	{
		NPC_SetAnim(self, SETANIM_BOTH, anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}
else if (self->client->NPC_class == CLASS_DROIDEKA)
{
	anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH1);
	if (anim != -1)
	{
		NPC_SetAnim(self, SETANIM_BOTH, anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}
else if (self->s.number && self->message &&
	means_of_death != MOD_SNIPER &&
	means_of_death != MOD_PROJECTION_END)
{
	switch (Q_irand(0, 3))
	{
	case 0:
		anim = BOTH_DEATH4;
		break;
	case 1:
		anim = BOTH_DEATH21;
		break;
	case 2:
		anim = BOTH_DEATH17;
		break;
	case 3:
	default:
		anim = BOTH_DEATH18;
		break;
	}

	NPC_SetAnim(self, SETANIM_BOTH, anim,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	if (means_of_death == MOD_KNOCKOUT || means_of_death == MOD_MELEE)
	{
		G_AddEvent(self, EV_JUMP, 0);
	}
	else if (means_of_death == MOD_FORCE_DRAIN || means_of_death == MOD_GAS)
	{
		G_AddEvent(self, EV_WATER_DROWN, 0);
	}
	else
	{
		G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
	}
}
else if (means_of_death == MOD_FALLING
	|| (self->client->ps.legsAnim == BOTH_FALLDEATH1INAIR &&
		self->client->ps.torsoAnim == BOTH_FALLDEATH1INAIR)
	|| (self->client->ps.legsAnim == BOTH_FALLDEATH1 &&
		self->client->ps.torsoAnim == BOTH_FALLDEATH1))
{
	if (self->client->ps.groundEntityNum == ENTITYNUM_NONE &&
		self->client->ps.velocity[2] < 0 &&
		self->client->ps.legsAnim != BOTH_FALLDEATH1INAIR &&
		self->client->ps.torsoAnim != BOTH_FALLDEATH1INAIR)
	{
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_FALLDEATH1INAIR,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		if (!self->NPC)
		{
			G_SoundOnEnt(self, CHAN_VOICE_PRIORITY, "*falling1.wav");
		}
		else if (!(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
		{
			G_SoundOnEnt(self, CHAN_VOICE_PRIORITY, "*falling1.wav");
			self->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
			self->client->ps.friction = 1;
		}
	}
	else
	{
		int death_anim = BOTH_FALLDEATH1LAND;

		if (PM_InOnGroundAnim(&self->client->ps))
		{
			if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
			{
				death_anim = BOTH_DEATH_LYING_UP;
			}
			else
			{
				death_anim = BOTH_DEATH_LYING_DN;
			}
		}
		else if (PM_InKnockDown(&self->client->ps))
		{
			if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
			{
				death_anim = BOTH_DEATH_FALLING_UP;
			}
			else
			{
				death_anim = BOTH_DEATH_FALLING_DN;
			}
		}

		NPC_SetAnim(self, SETANIM_BOTH, death_anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		G_SoundOnEnt(self, CHAN_BODY, "sound/player/fallsplat.wav");

		if (gi.VoiceVolume[self->s.number] &&
			self->NPC &&
			(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
		{
			G_SoundOnEnt(self, CHAN_VOICE_ATTEN_PRIORITY, "*pain100.wav");
		}
	}
}
else
{
	anim = G_CheckSpecialDeathAnim(self);

	if (anim == -1)
	{
		if (PM_InOnGroundAnim(&self->client->ps) &&
			PM_HasAnimation(self, BOTH_LYINGDEATH1))
		{
			anim = BOTH_LYINGDEATH1;
		}
		else if (self->client->AmputateTime > 0)
		{
			// no special override here
		}
		else if (means_of_death == MOD_TRIGGER_HURT &&
			(self->s.powerups & (1 << PW_SHOCKED)))
		{
			anim = BOTH_DEATH17;
		}
		else if (means_of_death == MOD_WATER ||
			means_of_death == MOD_GAS ||
			means_of_death == MOD_FORCE_DRAIN)
		{
			anim = BOTH_DEATH17;
		}
		else if (means_of_death != MOD_SNIPER &&
			means_of_death != MOD_PROJECTION_END &&
			means_of_death != MOD_CONC_ALT)
		{
			cliff_fall = G_CheckLedgeDive(self, 128,
				self->client->ps.velocity, qtrue, qfalse);

			if (cliff_fall == 2)
			{
				if (!FlyingCreature(self) && g_gravity->value > 0)
				{
					if (!self->NPC)
					{
						G_SoundOnEnt(self, CHAN_VOICE_PRIORITY, "*falling1.wav");
					}
					else if (!(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
					{
						G_SoundOnEnt(self, CHAN_VOICE_PRIORITY, "*falling1.wav");
						self->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
						self->client->ps.friction = 0;
					}
				}
			}

			if (self->client->ps.pm_time > 0 &&
				(self->client->ps.pm_flags & PMF_TIME_KNOCKBACK) &&
				self->client->ps.velocity[2] > 0)
			{
				vec3_t throwdir = {};
				vec3_t forward = {};

				AngleVectors(self->currentAngles, forward, nullptr, nullptr);

				const float thrown = VectorNormalize2(self->client->ps.velocity, throwdir);
				const float dot = DotProduct(forward, throwdir);

				if (thrown > 100.0f)
				{
					if (dot > 0.3f)
					{
						if (cliff_fall == 2 && PM_HasAnimation(self, BOTH_FALLDEATH1))
						{
							anim = BOTH_FALLDEATH1;
						}
						else
						{
							switch (Q_irand(0, 7))
							{
							case 0:
							case 1:
								anim = BOTH_DEATH4;
								break;
							case 2:
								anim = BOTH_DEATH16;
								break;
							case 3:
							case 4:
							case 5:
								anim = BOTH_DEATH5;
								break;
							case 6:
								anim = BOTH_DEATH8;
								break;
							case 7:
								anim = BOTH_DEATH14;
								break;
							default:
								break;
							}

							if (PM_HasAnimation(self, anim))
							{
								self->client->ps.gravity *= 0.8f;
								self->client->ps.friction = 0;
								if (self->client->ps.velocity[2] > 0 &&
									self->client->ps.velocity[2] < 100.0f)
								{
									self->client->ps.velocity[2] = 100.0f;
								}
							}
							else
							{
								anim = -1;
							}
						}
					}
					else if (dot < -0.3f)
					{
						if (thrown >= 250.0f && !Q_irand(0, 3))
						{
							if (Q_irand(0, 1))
							{
								anim = BOTH_DEATHBACKWARD1;
							}
							else
							{
								anim = BOTH_DEATHBACKWARD2;
							}
						}
						else
						{
							switch (Q_irand(0, 7))
							{
							case 0:
							case 1:
								anim = BOTH_DEATH1;
								break;
							case 2:
							case 3:
								anim = BOTH_DEATH2;
								break;
							case 4:
							case 5:
								anim = BOTH_DEATH22;
								break;
							case 6:
							case 7:
								anim = BOTH_DEATH23;
								break;
							default:
								break;
							}
						}

						if (PM_HasAnimation(self, anim))
						{
							self->client->ps.gravity *= 0.8f;
							self->client->ps.friction = 0;
							if (self->client->ps.velocity[2] > 0 &&
								self->client->ps.velocity[2] < 100.0f)
							{
								self->client->ps.velocity[2] = 100.0f;
							}
						}
						else
						{
							anim = -1;
						}
					}
					else
					{
						if (cliff_fall == 2 && PM_HasAnimation(self, BOTH_FALLDEATH1))
						{
							anim = BOTH_FALLDEATH1;
							if (self->client->ps.velocity[2] > 0 &&
								self->client->ps.velocity[2] < 100.0f)
							{
								self->client->ps.velocity[2] = 100.0f;
							}
						}
					}
				}
			}
		}
	}
	else
	{
		special_anim = qtrue;
	}

	if (anim == -1)
	{
		if (means_of_death == MOD_ELECTROCUTE
			|| (means_of_death == MOD_FORCE_DRAIN &&
				(self->s.eFlags & EF_FORCE_DRAINED)))
		{
			anim = BOTH_DEATH17;
		}
		else if (means_of_death == MOD_CRUSH &&
			(self->s.eFlags & EF_FORCE_GRIPPED))
		{
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				anim = BOTH_DEATH10;
			}
			else
			{
				anim = BOTH_DEATH17;
			}
		}
		else if (means_of_death == MOD_CRUSH &&
			(self->s.eFlags & EF_FORCE_GRASPED))
		{
			if (self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				anim = BOTH_DEATH10;
			}
			else
			{
				anim = BOTH_DEATH17;
			}
		}
	}

	if (anim == -1)
	{
		anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
		if ((anim == BOTH_DEATH8 || anim == BOTH_DEATH14) && Q_irand(0, 1))
		{
			anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
		}
	}
	else if (!PM_HasAnimation(self, anim))
	{
		anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
	}

	if (means_of_death == MOD_KNOCKOUT)
	{
		G_AddEvent(self, EV_JUMP, 0);
		G_UseTargets2(self, self, self->target2);
		G_AlertTeam(self, attacker, 512, 32);
		if (self->NPC)
		{
			self->NPC->timeOfDeath = level.time + 10000;
		}
	}
	else if (means_of_death == MOD_GAS || means_of_death == MOD_FORCE_DRAIN)
	{
		G_AddEvent(self, EV_WATER_DROWN, 0);
		G_AlertTeam(self, attacker, 512, 32);
		if (self->NPC)
		{
			self->NPC->timeOfDeath = level.time + 10000;
		}
	}
	else if (means_of_death == MOD_SNIPER || means_of_death == MOD_PROJECTION_END)
	{
		vec3_t spot = {};
		VectorCopy(self->currentOrigin, spot);

		self->flags |= FL_DISINTEGRATED;
		self->svFlags |= SVF_BROADCAST;

		gentity_t* tent = G_TempEntity(spot, EV_DISINTEGRATION);
		tent->s.eventParm = PW_DISRUPTION;
		tent->svFlags |= SVF_BROADCAST;
		tent->owner = self;

		G_AlertTeam(self, attacker, 512, 88);

		if (self->playerModel >= 0)
		{
			gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel],
				self->rootBone, cg.time);
			gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel],
				self->motionBone, cg.time);
			gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel],
				self->lowerLumbarBone, cg.time);
			anim = -1;
		}

		self->contents = 0;
		self->maxs[2] = -8;

		if (self->NPC)
		{
			self->NPC->timeOfDeath = level.time + 2000;
		}
	}
	else
	{
		if (hit_loc == HL_HEAD
			&& !(dflags & DAMAGE_RADIUS)
			&& means_of_death != MOD_REPEATER_ALT
			&& means_of_death != MOD_FLECHETTE_ALT
			&& means_of_death != MOD_ROCKET
			&& means_of_death != MOD_ROCKET_ALT
			&& means_of_death != MOD_CONC
			&& means_of_death != MOD_THERMAL
			&& means_of_death != MOD_THERMAL_ALT
			&& means_of_death != MOD_DETPACK
			&& means_of_death != MOD_LASERTRIP
			&& means_of_death != MOD_LASERTRIP_ALT
			&& means_of_death != MOD_EXPLOSIVE
			&& means_of_death != MOD_EXPLOSIVE_SPLASH
			&& means_of_death != MOD_DESTRUCTION)
		{
			G_AlertTeam(self, attacker, 512, 0);
			if (gi.VoiceVolume[self->s.number])
			{
				if (!G_IsRidingVehicle(self))
				{
					G_SoundOnEnt(self, CHAN_VOICE_PRIORITY, "*jump1.wav");
				}
			}
		}
		else
		{
			if (self->client->ps.eFlags & EF_FORCE_GRIPPED
				|| self->client->ps.eFlags & EF_FORCE_DRAINED
				|| self->client->ps.eFlags & EF_FORCE_GRASPED)
			{
				G_AlertTeam(self, attacker, 512, 32);
			}
			else if (cliff_fall != 2)
			{
				if (means_of_death == MOD_KNOCKOUT || means_of_death == MOD_MELEE)
				{
					G_AddEvent(self, EV_JUMP, 0);
				}
				else if (means_of_death == MOD_GAS || means_of_death == MOD_FORCE_DRAIN)
				{
					G_AddEvent(self, EV_WATER_DROWN, 0);
				}
				else
				{
					G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
				}
				G_DeathAlert(self, attacker);
			}
			else
			{
				G_AlertTeam(self, attacker, 512, 1024);
			}
		}
	}

	if (attacker && attacker->s.number == 0)
	{
		AddSightEvent(attacker, self->currentOrigin, 384, AEL_DISCOVERED, 10);
	}

	if (anim >= 0 && self->waterlevel >= 2)
	{	// dying in water: BOTH_DEATH19, then float and ragdoll (PM_WaterDeathFrame) (DH 2026-10-25)
		anim = BOTH_DEATH19;
	}
	if (anim >= 0)
	{
		NPC_SetAnim(self, SETANIM_BOTH, anim,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

// -----------------------------------------------------------------
// 8. Dismemberment / gibs after anim selection
// -----------------------------------------------------------------
// an own skeleton (SBD, droids, creatures) never gets DAMAGE_DISMEMBER from the saber code (no humanoid hit
// surfaces), so a killing saber blow on one always goes to the saber cut (DH 2026-10-31)
// not a wampa / rancor that died holding a victim: it only loses the arm (G_Damage), not also the upper body here
// (MD team, 23.11.) ... and with Saber Slice on every killing saber blow does: at saber damage Low the blow carries
// DAMAGE_DISMEMBER only when the classic limb test passed (see G_DoDismemberment)
if (self != s_noSliceDying
	&& ((dflags & DAMAGE_DISMEMBER) || (means_of_death == MOD_SABER && (!g_standard_humanoid(self) || G_SaberSliceNoHitSurfaces(self)
		|| (g_dismemberment->integer > 0 && G_SaberSliceCvar()->integer))))
	&& G_DoDismemberment(self, self->pos1, means_of_death, hit_loc)
	&& special_anim == qfalse)
{
	if (hit_loc == HL_HAND_RT &&
		self->locationDamage[hit_loc] >= Q3_INFINITE &&
		cliff_fall != 2 &&
		self->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

if (gun_shot == GUN_SHOT_BODY && !NPC_IsNotDismemberable(self))
{
	GibEntity(self);
	G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
}
else if (gun_shot == GUN_SHOT_HEAD && !NPC_IsNotDismemberable(self))
{
	GibEntity_Headshot(self);
	G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
}
else if (gun_shot == GUN_SHOT_ARMS && !NPC_IsNotDismemberable(self))
{
	// a pistol: an arm or a hand at the most, no gibs
	s_gun_arms_only = qtrue;
	G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
	s_gun_arms_only = qfalse;
	self->client->noHead = qfalse;
}
else
{
	self->client->noHead = qfalse;
}

// -----------------------------------------------------------------
// 9. Ragdoll, pm_type, scripts, timers, objectives, link, FX
// -----------------------------------------------------------------
self->client->respawnTime = level.time + 2000;

// rww - RAGDOLL_BEGIN
if (g_broadsword->integer && !G_RagDollDisallowedClass(self->client->NPC_class))
{
	// Clear anim timers so ragdoll can take over
	if (self->client != NULL &&
		(self->NPC == NULL || !g_standard_humanoid(self)))
	{
		PM_SetLegsAnimTimer(self, &self->client->ps.legsAnimTimer, -1);
		PM_SetTorsoAnimTimer(self, &self->client->ps.torsoAnimTimer, -1);
	}

	// ------------------------------------------------------------
	// NEW: Attempt to start ragdoll (server‑side authoritative)
	// ------------------------------------------------------------
	{
		vec3_t forcedAngles = {};
		VectorCopy(self->client->ps.viewangles, forcedAngles);

		if (G_RagDoll(self, forcedAngles) == qtrue)
		{
		}
	}
}
else
{
	// Not allowed to ragdoll: still clear timers so death anim plays correctly
	if (self->client != NULL)
	{
		PM_SetLegsAnimTimer(self, &self->client->ps.legsAnimTimer, -1);
		PM_SetTorsoAnimTimer(self, &self->client->ps.torsoAnimTimer, -1);
	}
}
// rww - RAGDOLL_END

self->svFlags &= ~SVF_CUSTOM_GRAVITY;

self->client->ps.pm_type = PM_DEAD;
self->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
self->client->ps.stats[STAT_HEALTH] = self->health;
#else
		}
	else
	{
		if (self->client->ps.powerups[PW_NEUTRALFLAG])
		{
			// only happens in One Flag CTF
			Team_ReturnFlag(TEAM_FREE);
			self->client->ps.powerups[PW_NEUTRALFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_REDFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_RED);
			self->client->ps.powerups[PW_REDFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_BLUEFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_BLUE);
			self->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
	}

	if (MOD_TEAM_CHANGE == means_of_death)
	{
		// Give them back a point since they didn't really die.
		AddScore(self, 1);
	}
	else
	{
		Cmd_Score_f(self); // show scores
	}

	// ------------------------------------------------------------
	// Clear temporary holocron powers immediately on death
	// ------------------------------------------------------------
	if (level.gametype != GT_HOLOCRON)
	{
		int fp = 0;

		for (fp = 0; fp < NUM_FORCE_POWERS; fp++)
		{
			if (self->client->ps.holocronBits & (1 << fp))
			{
				// Stop active use
				if (self->client->ps.fd.forcePowersActive & (1 << fp))
				{
					WP_ForcePowerStop(self, fp);
				}

				// Remove holocron-granted knowledge and level
				self->client->ps.fd.forcePowerLevel[fp] = FORCE_LEVEL_0;
				self->client->ps.fd.forcePowersKnown &= ~(1 << fp);

				// Clear carried state
				self->client->ps.holocronsCarried[fp] = 0;
			}
		}

		// Clear all holocron state
		self->client->ps.holocronBits = 0;
		self->client->ps.holocronExpireTime = 0;

		// Apply a short cooldown after death
		self->client->ps.holocronGlobalCooldown = level.time + 2000;
	}

	if (MOD_SPECTATE == means_of_death)
	{
		if (g_spectate_keep_score.integer >= 1
			&& level.gametype != GT_DUEL
			&& level.gametype != GT_POWERDUEL
			&& level.gametype != GT_SIEGE)
		{
			AddScore(self, 1);
			self->client->sess.losses -= 1;
		}
	}

	// send updated scores to any clients that are following this one,
	// or they would get stale scoreboards
	for (i = 0; i < level.maxclients; i++)
	{
		const gclient_t* cl = &level.clients[i];
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (cl->sess.sessionTeam != TEAM_SPECTATOR)
		{
			continue;
		}
		if (cl->sess.spectatorClient == self->s.number)
		{
			Cmd_Score_f(g_entities + i);
		}
	}

	self->takedamage = qtrue; // can still be gibbed

	self->s.weapon = WP_NONE;
	self->s.powerups = 0;
	if (self->s.eType != ET_NPC)
	{
		//handled differently for NPCs
		self->r.contents = CONTENTS_CORPSE;
	}
	self->client->ps.zoomMode = 0; // Turn off zooming when we die

	self->s.loopSound = 0;
	if (self->client->ps.eFlags2 & EF2_SCEPTER)
	{
		// her scepter beam's loop (2026-12-15; a client's s.loopSound is its ps.loopSound; SP's player_die stopped it)
		self->client->ps.loopSound = 0;
	}
	self->s.loopIsSoundset = qfalse;

	if (self->s.eType != ET_NPC)
	{
		//handled differently for NPCs
		self->r.maxs[2] = -8;
		//since a player died we need to play the death music if DMS is on
		SetDMSState(DM_DEATH);
	}

	// don't allow respawn until the death anim is done
	// g_forcerespawn may force spawning at some later time
	self->client->respawnTime = level.time + 1700;

	// ragdoll (as SJE SP): the body can be pushed for a while (G_PushCorpse sets EF_RAG when it is pushed).
	// EF_RAG is not set here: a ragdoll started from the standing pose sinks into the floor, so the death anim
	// plays first and the normal ragdoll check (CG_RagDoll) takes over once the body has dropped (as SJE MP)
	self->corpsePushUntil = level.time + CORPSE_PUSH_TIME;
	if (self->s.eType != ET_NPC)
	{
		// (a player's or bot's own scale, as ClientSpawn sets it. An NPC keeps its npc file "scale": this set it to
		// 100 % when it died - the wampa's corpse shrank, Yoda's grew; 2026-12-12, DH)
		ScalePlayer(self, self->client->pers.botmodelscale);
	}

	// dies in a grip or grasp (SP: EF_FORCE_GRIPPED, EF_FORCE_GRASPED)
	const qboolean held = self->client->ps.fd.forceGripBeingGripped > level.time
		|| self->client->ps.powerups[PW_GRASPED] > level.time ? qtrue : qfalse;

	// remove powerups
	memset(self->client->ps.powerups, 0, sizeof self->client->ps.powerups);

	self->client->ps.stats[STAT_HOLDABLE_ITEMS] = 0;
	self->client->ps.stats[STAT_HOLDABLE_ITEM] = 0;

	{
		// normal death

		int anim = G_PickDeathAnim(self, self->pos1, damage, HL_NONE);

		if (anim >= 1 && self->client->NPC_class == CLASS_MARK1)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex(va("sound/chars/mark1/misc/death%d.wav", Q_irand(1, 2)))); // (as SP)
		}

		if (anim >= 1 && self->waterlevel >= 2 && BG_HasAnimation(self->localAnimIndex, BOTH_DEATH19))
		{	// dying in water: BOTH_DEATH19, then float and ragdoll (PM_WaterDeathFrame) (DH 2026-10-25)
			anim = BOTH_DEATH19;
		}

		if (anim >= 1)
		{
			//Some droids don't have death anims
			// for the no-blood option, we need to prevent the health
			// from going to gib level
			if (self->health <= GIB_HEALTH)
			{
				self->health = GIB_HEALTH + 1;
			}

			self->client->respawnTime = level.time + 1000;

			const int s_pm_type = self->client->ps.pm_type;
			self->client->ps.pm_type = PM_NORMAL; //don't want pm type interfering with our setanim calls.

			if (self->inuse)
			{
				//not disconnecting
				G_SetAnim(self, NULL, SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART, 0);
				if (self->waterlevel >= 2)
				{	// dying in water: the death anim plays 25% slower (cg_players.c), then the body ragdolls and floats (DH 2026-10-25)
					self->client->ps.legsTimer = self->client->ps.legsTimer * 4 / 3;
					self->client->ps.torsoTimer = self->client->ps.torsoTimer * 4 / 3;
				}
			}

			self->client->ps.pm_type = s_pm_type;

			//if ((dflags&DAMAGE_DISMEMBER)
			//	&& G_DoDismemberment(self, self->pos1, meansOfDeath, damage, hit_loc))
			//{//we did dismemberment and our death anim is okay to override
			//	if (hit_loc == HL_HAND_RT && self->locationDamage[hit_loc] >= Q3_INFINITE && self->client->ps.groundEntityNum != ENTITYNUM_NONE)
			//	{//just lost our right hand and we're on the ground, use the special anim
			//		NPC_SetAnim(self, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//	}
			//}

			if (gun_shot != GUN_SHOT_NONE
				|| ((means_of_death == MOD_TURBLAST
					|| means_of_death == MOD_FLECHETTE_ALT_SPLASH
					|| means_of_death == MOD_CONC_ALT)
					&& g_gundismemberment.integer > 0))
			{
				//a gun; a direct flechette hit only cuts as a head or body shot, like every other gun
				if (gun_shot == GUN_SHOT_BODY)
				{
					GibEntity(self);
				}
				else if (gun_shot == GUN_SHOT_HEAD)
				{
					GibEntity_Headshot(self);
				}
				G_UpdateClientAnims(self, level.time);
				s_gun_dismember = qtrue;
				s_gun_arms_only = gun_shot == GUN_SHOT_ARMS ? qtrue : qfalse; // a pistol: no gibs, an arm or a hand at the most
				G_CheckForDismemberment(self, attacker, self->pos1, damage);
				s_gun_dismember = qfalse;
				s_gun_arms_only = qfalse;
			}
			else if (means_of_death == MOD_SABER
				|| means_of_death == MOD_THERMAL_SPLASH
				|| means_of_death == MOD_TRIP_MINE_SPLASH
				|| means_of_death == MOD_TIMED_MINE_SPLASH
				|| means_of_death == MOD_TELEFRAG
				|| means_of_death == MOD_CRUSH
				|| means_of_death == MOD_MELEE && G_HeavyMelee(attacker)) //saber or heavy melee (claws)
			{
				//update the anim on the actual skeleton (so bolt point will reflect the correct position) and then check for dismem
				// - but not for a saber cut (g_saberSlice): it is kept in its bone's frame, so it is taken in the pose the
				// players still see (the cgame starts the death animation later, with its own blend), as SP takes it
				if (!G_SaberSliceHitPending(self))
				{
					G_UpdateClientAnims(self, level.time);
				}
				G_CheckForDismemberment(self, attacker, self->pos1, damage);
			}
			else if (means_of_death == MOD_ROCKET
				|| means_of_death == MOD_ROCKET_SPLASH
				|| means_of_death == MOD_ROCKET_HOMING
				|| means_of_death == MOD_ROCKET_HOMING_SPLASH
				|| means_of_death == MOD_THERMAL
				|| means_of_death == MOD_DET_PACK_SPLASH)
			{
				G_UpdateClientAnims(self, level.time);
				G_CheckForblowingup(self, attacker, damage);
			}
			else
			{
				self->client->noHead = qfalse;
			}
		}

		// one of the three death cries, as in SP (2026-12-22: a counter of 0 - 2 was added on top. One death in three was
		// then no cry but the next event: the obituary, which told everyone that the first player had killed himself)
		if (self->s.eType == ET_NPC)
		{
			G_NPCDeathCry(self, attacker, means_of_death, held, special_anim ? 1 : 0);
		}
		else if (special_anim)
		{
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), 1);
		}
		else
		{
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), 0);
		}

		if (self != attacker && self->s.eType != ET_NPC)
		{
			//don't make NPCs want to murder you on respawn for killing yourself!
			G_DeathAlert(self, attacker);
		}
		if (attacker && attacker->client && attacker->s.number < MAX_CLIENTS && attacker != self)
		{
			AddSightEvent(attacker, self->r.currentOrigin, 384, AEL_DISCOVERED, 10); // a player's kill is seen (as SP)
		}

		// the body can still be gibbed
		if (!self->NPC)
		{
			//don't remove NPCs like this!
			self->die = body_die;
		}

		//It won't gib, it will disintegrate (because this is Star Wars).
		self->takedamage = qtrue;

		G_JoltRagDied(self); // (2026-12-22: his clients make no ragdoll of their own for him - g_ragphys.c)
	}
#endif

	if (self->NPC)
	{
		//If an NPC, make sure we start running our scripts again- this gets set to infinite while we fall to our deaths
		self->NPC->nextBStateThink = level.time;
	}

	if (G_ActivateBehavior(self, BSET_DEATH))
	{
#ifdef SP_GAME
		death_script = qtrue;
#endif
	}

	if (self->NPC && (self->NPC->scriptFlags & SCF_FFDEATH))
	{
		if (G_ActivateBehavior(self, BSET_FFDEATH))
		{
#ifdef SP_GAME
			death_script = qtrue;
		}
		G_UseTargets2(self, self, self->target4);
	}

	if (death_script == qfalse && !(self->svFlags & SVF_KILLED_SELF))
	{
		Quake3Game()->FreeEntity(self);
	}

	TIMER_Clear(self->s.number);

	OBJ_SetPendingObjectives(self);

	gi.linkentity(self);

	self->bounceCount = -1;

	if (self->NPC)
	{
		self->NPC->timeOfDeath = level.time;
		self->s.time = level.time;
	}

	// dead flying droids (probe, remote, seeker, sentry, interrogator) drop to the floor instead of hanging in the air
	// (DH 2026-11-16)
	switch (self->client->NPC_class)
	{
	case CLASS_PROBE:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		self->client->moveType = MT_RUNJUMP;
		self->svFlags &= ~SVF_CUSTOM_GRAVITY;
		self->client->ps.gravity = g_gravity->value;
		break;
	default:
		break;
	}

	// DH 2026-12-02 ("wenn man Droiden auseinander schneidet, dann verpuffen sie sofort"): a protocol droid, an
	// astromech, a gonk or a mouse droid that dies by a saber CUT does not explode on top of it - the explosion went
	// off right on the droid and hid the cut, and the two halves lie there (the slice has its own sparks and hot cut
	// faces). NPC.c leaves the cut body lying, too. g_droidCutStays 0 = as before.
	{
		static cvar_t* droid_cut_stays = nullptr;
		if (!droid_cut_stays)
		{
			droid_cut_stays = gi.cvar("g_droidCutStays", "1", CVAR_ARCHIVE);
		}
		const class_t droid_class = self->client->NPC_class;
		if (!G_ForceCrushed(self) // (a crushed droid is a wreck, 2026-12-23)
			&& !(droid_cut_stays->integer && self->saberSliceCount > 0
				&& (droid_class == CLASS_PROTOCOL || droid_class == CLASS_R2D2 || droid_class == CLASS_R5D2 || droid_class == CLASS_GONK
					|| droid_class == CLASS_MOUSE)))
		{
			DeathFX(self);
		}
	}

	// probe wreck (SJE port, DH 2026-11-16): the probe's own body goes behind its explosion, its burnt wreck model
	// (G_SpawnProbeWreck in DeathFX) lies on the floor. Hidden and not solid now; DeadThink frees a hidden body once
	// no death script runs. A probe that holds a key keeps its body.
	if (self->client->NPC_class == CLASS_PROBE && !self->message && !G_ForceCrushed(self))
	{
#else
			//FIXME: should running this preclude running the normal deathscript?
			//deathScript = qtrue;
	}
		G_UseTargets2(self, self, self->target4);
	}

	// Free up any timers we may have on us.
	TIMER_Clear2(self);

	trap->LinkEntity((sharedEntity_t*)self);

	if (G_DroidCutStays(self))
	{	// cut apart by a saber: it stays as it lies - no death effect, the body is not gone (DH 2026-12-02)
	}
	else if (G_DroidBodyVanishes(self) && self->saberSliceCount > 0
		&& self->saberSliceSpawn == self->client->ps.persistant[PERS_SPAWN_COUNT])
	{	// a small droid a saber cut: the cut shows first, then it explodes and goes, pieces too (DH 2026-10-31)
		G_SaberSliceDroidExplodeLater(self);
	}
	else
	{
		G_DeathFXForGametype(self);

		if (G_DroidBodyVanishes(self))
		{	// droid bodies: gone behind the explosion (G_DroidVanishThink)
			self->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
		}
	}

	if (self->s.eType == ET_NPC && self->client->NPC_class == CLASS_PROBE && !self->message && !G_ForceCrushed(self))
	{	// probe wreck (SJE port, DH 2026-11-16): a probe NPC's own body goes behind its explosion, its burnt wreck
#endif
		// model (G_SpawnProbeWreck) lies on the floor; DeadThink frees the hidden body. A probe holding a key stays.
		self->takedamage = qfalse;
		self->client->ps.eFlags |= EF_NODRAW;
		self->s.eFlags |= EF_NODRAW;
		self->SHR_contents = 0;
		SHR_LinkEntity(self);
#ifdef SP_GAME
	}
		}
#else
	}

	if (level.gametype == GT_POWERDUEL && !g_noPDuelCheck)
	{
		//powerduel checks
		if (self->client->sess.duelTeam == DUELTEAM_LONE)
		{
			//automatically means a win as there is only one
			G_AddPowerDuelScore(DUELTEAM_DOUBLE, 1);
			G_AddPowerDuelLoserScore(DUELTEAM_LONE, 1);
			g_endPDuel = qtrue;
		}
		else if (self->client->sess.duelTeam == DUELTEAM_DOUBLE)
		{
			qboolean he_lives = qfalse;

			for (i = 0; i < MAX_CLIENTS; i++)
			{
				const gentity_t* check = &g_entities[i];
				if (check->inuse && check->client && check->s.number != self->s.number &&
					check->client->pers.connected == CON_CONNECTED && !check->client->iAmALoser &&
					check->client->ps.stats[STAT_HEALTH] > 0 &&
					check->client->sess.sessionTeam != TEAM_SPECTATOR &&
					check->client->sess.duelTeam == DUELTEAM_DOUBLE)
				{
					//still an active living paired duelist so it's not over yet.
					he_lives = qtrue;
					break;
				}
			}

			if (!he_lives)
			{
				//they're all dead, give the lone duelist the win.
				G_AddPowerDuelScore(DUELTEAM_LONE, 1);
				G_AddPowerDuelLoserScore(DUELTEAM_DOUBLE, 1);
				g_endPDuel = qtrue;
			}
		}
	}
		}
#endif

qboolean G_CheckForStrongAttackMomentum(const gentity_t * self)
{
	//see if our saber attack has too much momentum to be interrupted
	if (PM_PowerLevelForSaberAnim(&self->client->ps) > FORCE_LEVEL_2)
	{
		//strong attacks can't be interrupted
		if (PM_InAnimForSaberMove(self->client->ps.torsoAnim, self->client->ps.saberMove))
		{
			//our saberMove was not already interupted by some other anim (like pain)
			if (PM_SaberInStart(self->client->ps.saberMove))
			{
#ifdef SP_GAME
				const float animLength = PM_AnimLength(self->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(self->client->ps.torsoAnim));
#else
				// the length out of the anim table this entity plays - not PM_AnimLength: that reads pm, and here (pain from
				// a hit, outside Pmove) pm still points at the stack copy of the last Pmove, long overwritten: the dedicated
				// server crashed on it (vjun1 12.12.2026, access violation reading pm->animations = 5)
				const animation_t* anims = G_EntAnims(self);
				const int torso_anim = self->client->ps.torsoAnim;
				const float animLength = anims && torso_anim >= 0 && torso_anim < MAX_ANIMATIONS
					? (int)(anims[torso_anim].numFrames * fabs((float)anims[torso_anim].frameLerp)) : 0;
#endif
				if (animLength - self->client->ps.SHR_torsoAnimTimer > 750)
				{
					//start anim is already 3/4 of a second into it, can't interrupt it now
					return qtrue;
				}
			}
			else if (PM_SaberInReturn(self->client->ps.saberMove))
			{
				if (self->client->ps.SHR_torsoAnimTimer > 750)
				{
					//still have a good amount of time left in the return anim, can't interrupt it
					return qtrue;
				}
			}
			else
			{
				//cannot interrupt actual transitions and attacks
				return qtrue;
			}
		}
	}
	return qfalse;
}

#ifdef SP_GAME
void PlayerPain(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, const vec3_t point, const int damage,
	const int mod, const int hit_loc)
{
#else
// what a hit does to a player where SP's moves go (missions; g_missionSPMoves): the sound, the flinch, the event for his
// screen. G_Damage calls it
static void PlayerPain(gentity_t * self, gentity_t * attacker, const int damage, const int mod)
{
	// (lava, falls and P_DamageFeedback keep an MP player's pain time in a field of its own)
	if (self->painDebounceTime < self->pain_debounce_time)
	{
		self->painDebounceTime = self->pain_debounce_time;
	}
#endif
	if (self->client->NPC_class == CLASS_ATST)
	{
		//different kind of pain checking altogether
#ifdef SP_GAME
		G_ATSTCheckPain(self, attacker, point, damage, mod, hit_loc);
		const int blaster_test = gi.G2API_GetSurfaceRenderStatus(&self->ghoul2[self->playerModel],
			"head_light_blaster_cann");
		const int chargerTest = gi.G2API_GetSurfaceRenderStatus(&self->ghoul2[self->playerModel],
			"head_concussion_charger");
		if (blaster_test && chargerTest)
		{
			//lost both side guns
			//take away that weapon
			self->client->ps.weapons[WP_ATST_SIDE] = 0;
			//switch to primary guns
			if (self->client->ps.weapon == WP_ATST_SIDE)
			{
				CG_ChangeWeapon(WP_ATST_MAIN);
			}
		}
#else
		G_ATSTCheckPain(self, attacker, damage);
#endif
	}
	else
	{
		// play an apropriate pain sound
		if (level.time > self->painDebounceTime && !(self->flags & FL_GODMODE))
		{
			//first time hit this frame and not in godmode
			self->client->ps.damageEvent++;
#ifdef SP_GAME
			if (!Q3_TaskIDPending(self, TID_CHAN_VOICE))
#else
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_CHAN_VOICE))
#endif
			{
				if (self->client->damage_blood)
				{
					//took damage myself, not just armor
					if (mod == MOD_GAS)
					{
						//SIGH... because our choke sounds are inappropriately long, I have to debounce them in code!
						if (TIMER_Done(self, "gasChokeSound"))
						{
							TIMER_Set(self, "gasChokeSound", Q_irand(1000, 2000));
							G_SpeechEvent(self, Q_irand(EV_CHOKE1, EV_CHOKE3));
						}
						if (self->painDebounceTime <= level.time)
						{
							self->painDebounceTime = level.time + 50;
						}
					}
					else
					{
						G_AddEvent(self, EV_PAIN, self->health);
					}
				}
			}
		}
		if (damage != -1 && (mod == MOD_MELEE || damage == 0 || Q_irand(0, 10) <= damage && self->client
			->damage_blood))
		{
			//-1 == don't play pain anim
			if (((mod == MOD_SABER || mod == MOD_MELEE) && self->client->damage_blood || mod == MOD_CRUSH)
#ifdef SP_GAME
				&& (self->s.weapon == WP_SABER || self->s.weapon == WP_MELEE || cg.renderingThirdPerson))
#else // (the server doesn't know his view)
				&& (self->s.weapon == WP_SABER || self->s.weapon == WP_MELEE))
#endif
				//FIXME: not only if using saber, but if in third person at all?  But then 1st/third person functionality is different...
			{
				//FIXME: only strong-level saber attacks should make me play pain anim?
				if (!G_CheckForStrongAttackMomentum(self) && !PM_SpinningSaberAnim(self->client->ps.legsAnim)
					&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
					&& !PM_InKnockDown(&self->client->ps))
				{
					//strong attacks and spins cannot be interrupted by pain, no pain when in knockdown
					int parts = 0;
					if (self->client->ps.groundEntityNum != ENTITYNUM_NONE &&
						!PM_SpinningSaberAnim(self->client->ps.legsAnim) &&
						!PM_FlippingAnim(self->client->ps.legsAnim) &&
						!PM_InSpecialJump(self->client->ps.legsAnim) &&
						!PM_RollingAnim(self->client->ps.legsAnim) &&
						!PM_CrouchAnim(self->client->ps.legsAnim) &&
						!PM_RunningAnim(self->client->ps.legsAnim))
					{
						//if on a surface and not in a spin or flip, play full body pain
						parts = SETANIM_BOTH;
					}
					else
					{
						//play pain just in torso
						parts = SETANIM_TORSO;
					}
					if (self->painDebounceTime < level.time)
					{
						//temp HACK: these are the only 2 pain anims that look good when holding a saber
#ifdef SP_GAME
						NPC_SetAnim(self, parts, PM_PickAnim(self, BOTH_PAIN2, BOTH_PAIN3),
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
						const int pain_anim = PM_PickAnim(self->localAnimIndex, BOTH_PAIN2, BOTH_PAIN3);
						if (pain_anim >= 0) // (-1: his model has none)
						{
							NPC_SetAnim(self, parts, pain_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
#endif
						self->client->ps.saberMove = LS_READY; //don't finish whatever saber move you may have been in
#ifdef SP_GAME
						//WTF - insn't working
						if (self->health < 10 && d_slowmodeath->integer > 5)
						{
							G_StartMatrixEffect(self);
						}
#else
						if (self->health < 10 && d_slowmodeath.integer > 5 && G_SlowMoPlayer(self))
						{
							G_StartMatrixEffect(self, 0, 1000, 0.0f, 0); // (in a solo mission only)
						}
#endif
					}
					if (parts == SETANIM_BOTH && damage > 30 || self->painDebounceTime > level.time && damage > 10)
					{
						//took a lot of damage in 1 hit //or took 2 hits in quick succession
						self->aimDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
						self->client->ps.pm_time = self->client->ps.SHR_torsoAnimTimer;
						self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
					self->client->ps.weaponTime = self->client->ps.SHR_torsoAnimTimer;
					self->attackDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
				}
				self->painDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
			}
		}
	}
	if (mod != MOD_GAS && self->painDebounceTime <= level.time)
	{
		self->painDebounceTime = level.time + 700;
	}
#ifndef SP_GAME
	self->pain_debounce_time = self->painDebounceTime;
#endif
}

/*
================
CheckArmor
================
*/
static int CheckArmor(const gentity_t * ent, const int damage, const int dflags, const int mod)
{
	int save = 0;

	if (!damage)
		return 0;

	gclient_t* client = ent->client;

	if (!client)
		return 0;

	if (dflags & DAMAGE_NO_ARMOR)
	{
		// If this isn't a vehicle, leave.
		if (client->NPC_class != CLASS_VEHICLE)
		{
			return 0;
		}
	}

#ifdef SP_GAME
	if (client->NPC_class == CLASS_ASSASSIN_DROID || client->NPC_class == CLASS_DROIDEKA)
	{
		// The Assassin Always Completely Ignores These Damage Types
		//-----------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_IMPACT || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER ||
			mod == MOD_FORCE_GRIP || mod == MOD_FORCE_DRAIN || mod == MOD_SEEKER || mod == MOD_MELEE ||
			mod == MOD_BOWCASTER || mod == MOD_BRYAR || mod == MOD_BRYAR_ALT || mod == MOD_BLASTER || mod ==
			MOD_BLASTER_ALT ||
			mod == MOD_SNIPER || mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT || mod == MOD_REPEATER || mod ==
			MOD_REPEATER_ALT)
		{
			return damage;
		}

		// The Assassin Always Takes Half Of These Damage Types
		//------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_IMPACT || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER)
		{
#else
	if (client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		// The Assassin Always Completely Ignores These Damage Types
		//-----------------------------------------------------------
		// (2026-12-23) as MD9's SP: fire hurts him; the battle droid's, First Order and clone carbine guns are its MOD_BLASTER,
		// FORCE_DARK its grip and drain
		if (mod == MOD_GAS || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER ||
			mod == MOD_SEEKER || mod == MOD_MELEE || mod == MOD_BOWCASTER || mod == MOD_BRYAR_PISTOL ||
			mod == MOD_BRYAR_PISTOL_ALT || mod == MOD_BLASTER || mod == MOD_DISRUPTOR_SNIPER ||
			mod == MOD_REPEATER || mod == MOD_REPEATER_ALT || mod == MOD_BATTLEDROID ||
			mod == MOD_THEFIRSTORDER || mod == MOD_CLONECARBINE || mod == MOD_FORCE_DARK)
		{
			return damage;
		}

		// The Assassin Always Takes Half Of These Damage Types
		//------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER)
		{
#endif
			return damage / 2;
		}

		// If The Shield Is Not On, No Additional Protection
		//---------------------------------------------------
		if (!(ent->flags & FL_SHIELDED))
		{
			// He Does Ignore Half Saber Damage, Even Shield Down
			//----------------------------------------------------
			if (mod == MOD_SABER)
			{
				return (int)((float)(damage) * 0.75f);
			}
			return 0;
		}

		// If The Shield Is Up, He Ignores These Damage Types
		//----------------------------------------------------
#ifdef SP_GAME
		if (mod == MOD_SABER || mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT || mod == MOD_DISRUPTOR)
		{
			return damage;
		}

		// The Demp Completely Destroys The Shield
		//-----------------------------------------
		if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT || mod == MOD_LIGHTNING_STRIKE)
		{
#else
		if (mod == MOD_SABER || mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT_SPLASH || mod == MOD_DISRUPTOR)
		{
			return damage;
		}

		// The Demp Completely Destroys The Shield
		//-----------------------------------------
		if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT || mod == MOD_FORCE_LIGHTNING) // (2026-12-23: Lightning Strike too, as SP; plain lightning stops at the shield, w_force.c)
		{
#endif
			client->ps.stats[STAT_ARMOR] = 0;
			return 0;
		}

		// Otherwise, The Shield Absorbs As Much Damage As Possible
		//----------------------------------------------------------
		const int previous_armor = client->ps.stats[STAT_ARMOR];
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] < 0)
		{
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return previous_armor - client->ps.stats[STAT_ARMOR];
		}

	if (client->NPC_class == CLASS_GALAKMECH)
	{
		//special case
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			//no shields
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			return 0;
		}
		//shields take all the damage
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return damage;
	}

#ifdef SP_GAME
	//if (client->NPC_class == CLASS_VADER) // Vader takes half fire damage
	//{
	//	if (mod == MOD_LAVA)
	//	{
	//		return damage / 2;
	//	}
	//}

	if (G_ControlledByPlayer(ent) && ent->client->ps.powerups[PW_GALAK_SHIELD])
	{
		//special case
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			//no shields
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			return 0;
		}
		//shields take all the damage
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return damage;
#else
	if (client->pers.botclass == BCLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_BURNING || mod == MOD_LAVA)
		{
			return damage / 2;
		}
	}

	if (client->NPC_class == CLASS_VEHICLE
		&& ent->m_pVehicle
		&& ent->client->ps.electrifyTime > level.time)
	{
		//ion-cannon has disabled this ship's shields, take damage on hull!
		return 0;
#endif
	}
	// armor
	const int count = client->ps.stats[STAT_ARMOR];

	// No damage to entity until armor is at less than 50% strength
	if (count > client->ps.stats[STAT_MAX_HEALTH] / 2) // MAX_HEALTH is considered max armor. Or so I'm told.
	{
		save = damage;
	}
	else
	{
		if (!ent->s.number && client->NPC_class == CLASS_ATST)
		{
			//player in ATST... armor takes *all* the damage
			save = damage;
		}
		else
		{
#ifdef SP_GAME
			save = ceil(static_cast<float>(damage) * ARMOR_PROTECTION);
#else
			save = ceil((float)damage * (G_SPShieldRule() ? SP_ARMOR_PROTECTION : ARMOR_PROTECTION));
#endif
		}
	}

	//Always round up
	if (damage == 1)
	{
		if (client->ps.stats[STAT_ARMOR] > 0)
			client->ps.stats[STAT_ARMOR] -= save;
		//WTF? returns false 0 if armor absorbs only 1 point of damage
		return 0;
	}

	if (save >= count)
		save = count;

	if (!save)
		return 0;

#ifndef SP_GAME
	if (dflags & DAMAGE_HALF_ARMOR_REDUCTION) // Armor isn't whittled so easily by sniper shots.
	{
		client->ps.stats[STAT_ARMOR] -= (int)(save * ARMOR_REDUCTION_FACTOR);
	}
	else
	{
#endif

		client->ps.stats[STAT_ARMOR] -= save;
#ifndef SP_GAME
	}
#endif

	return save;
	}

extern qboolean G_BlastShielding(const gentity_t * ent);

#ifdef SP_GAME
// the player is only knocked down if he is pushed *hard*
#define FALLS_ONLY_HARD(ent) (!(ent)->s.number)
#else
// a player only where SP's moves are played
#define FALLS_ONLY_HARD(ent) (bg_spMoves && (ent)->s.number < MAX_CLIENTS)
#endif

void G_Slapdown(gentity_t * self, gentity_t * attacker, const vec3_t push_dir, float strength,
	const qboolean breakSaberLock)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

	if (SHR_Flies(self))
	{
		//can't knock me down when I'm flying
		return;
	}

	//already on the ground: too late to dodge it, or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && jedi_stop_knockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		return;
	}
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim) && !G_BlastShielding(self)) // (a blast shield stops no knockdown)
	{
		//Protect face against lightning and fire
		return;
	}

	if (jedi_is_kick_resistant(self))
	{
		if (strength > 10)
		{
			strength = 10;
		}
	}

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		if (breakSaberLock)
		{
			self->client->ps.saberLockTime = 0;
			self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
		}
		else
		{
			return;
		}
	}

	if (self->health > 0)
	{
		if (SHR_IsPlayer(self))
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			SHR_KnockedPain(self, attacker);
		}

		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

#ifdef SP_GAME
		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
		}
#else
		G_SabersOffInFall(self);
#endif

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = BOTH_KNOCKDOWN1;
			if (FALLS_ONLY_HARD(self) && strength < 300)
			{
				//player only knocked down if pushed *hard*
				return;
			}
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				if (jedi_is_kick_resistant(self))
				{
					G_MawStagger(self);
					SHR_PutOutSaber(self);
					if (jedi_is_kick_resistant(self))
					{
						jedi_play_blocked_push_sound(self);
					}
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = SHR_ZERO;
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN3;
					}
				}
				else
				{
					//pushing him from front
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN1;
					}
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				int add_time = 0;
				if (jedi_is_kick_resistant(self))
				{
					add_time = 0;
				}
				else if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN ||
					self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL)
				{
					add_time = Q_irand(-500, 0);
				}
				else
				{
					add_time = Q_irand(-200, 200);
				}
				self->client->ps.SHR_legsAnimTimer += add_time;
				self->client->ps.SHR_torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
#ifdef SP_GAME
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
				}
#else
				if (BG_KnockDownAnim(self->client->ps.legsAnim))
				{
					const int add_time = self->r.svFlags & SVF_BOT ? BOT_KNOCKDOWN_HOLD_EXTRA_TIME : PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					self->client->ps.legsTimer += add_time;
					self->client->ps.torsoTimer += add_time;
				}
#endif
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 10000;
			}
		}
	}
}

#ifndef SP_GAME
void G_CheckForDismemberment(gentity_t * ent, const gentity_t * enemy, vec3_t point, const int damage)
{
	int hit_loc = -1;
	int hit_loc_use = 0;
	vec3_t bolt_point = { 0 };
	const int dismember = g_dismember.integer;

	if (WP_SaberBodyNoCut(ent))
	{// a thrown saber sticks (or is stuck) in this body: a normal death, no saber cut or dismemberment (DH 2026-11-01)
		return;
	}

	if (!ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{// no skeleton to take bolts from (an entity killed without a ghoul2 instance)
		return;
	}

	if (!dismember)
	{
		return;
	}

	if (gGAvoidDismember == 1)
	{
		return;
	}

	// Saber Slice (2026-11-17): a killing saber blow always cuts where the blade hit, whatever the Model Dismemberment
	// level (Low / Medium only make the Classic limb cuts rarer); Off still turns it off
	const qboolean saber_slice_hit = g_saberSlice.integer && !s_gun_dismember
		&& s_saberSliceHit.victim == ent->s.number && level.time - s_saberSliceHit.time <= 150 ? qtrue : qfalse;

	if (gGAvoidDismember != 2 && !s_gun_dismember && !saber_slice_hit) // a gun kill always cuts, as in SP; g_dismember 0 still turns it off (2026-11-09)
	{
		//this means do the dismemberment regardless of randomness and damage
		if (Q_irand(0, 100) > dismember)
		{
			return;
		}

		if (damage < 5)
		{
			return;
		}
	}

	if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		// own skeleton (droids, creatures): a saber cuts it where the cut table knows its bones (DH 2026-10-31)
		if (!s_gun_dismember)
		{
			G_SaberSlice(ent, enemy);
		}

		if (!ent->NPC)
		{
			return;
		}

		if (ent->client->NPC_class != CLASS_PROTOCOL)
		{
			//this is the only non-humanoid allowed to do dismemberment.
			return;
		}
	}

	if (gGAvoidDismember == 2)
	{
		hit_loc = HL_HAND_RT;
	}
	else
	{
		if (d_saberGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(ent->ghoul2, ent->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(ent, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
			}
		}

		if (hit_loc == -1)
		{
			hit_loc = G_GetHitLocation(ent, point);
		}
	}

	switch (hit_loc)
	{
	case HL_FOOT_RT:
	case HL_LEG_RT:
		hit_loc_use = G2_MODELPART_RLEG;
		break;
	case HL_FOOT_LT:
	case HL_LEG_LT:
		hit_loc_use = G2_MODELPART_LLEG;
		break;
	case HL_WAIST:
		hit_loc_use = G2_MODELPART_WAIST;
		break;
	case HL_ARM_RT:
		hit_loc_use = G2_MODELPART_RARM;
		break;
	case HL_HAND_RT:
		hit_loc_use = G2_MODELPART_RHAND;
		break;
	case HL_ARM_LT:
	case HL_HAND_LT:
		hit_loc_use = G2_MODELPART_LARM;
		break;
	case HL_HEAD:
		hit_loc_use = G2_MODELPART_HEAD;
		break;
	default:
		if (s_gun_dismember)
		{
			return; // a gun hit on the chest or back takes nothing, only arm and hand hits take arms
		}
		hit_loc_use = G_GetHitQuad(ent, point);
		break;
	}

	if (hit_loc_use == -1)
	{
		return;
	}

	if (s_gun_arms_only && hit_loc_use != G2_MODELPART_RARM && hit_loc_use != G2_MODELPART_RHAND
		&& hit_loc_use != G2_MODELPART_LARM)
	{
		return; // a pistol takes an arm or a hand at the most
	}

	// a saber hit cuts at the blade's contact point (guns and claws keep the old limbs)
	if (G_SaberSlice(ent, enemy))
	{
		return;
	}
	if (g_saberSlice.integer && ent->saberSliceCount > 0 && ent->client
		&& ent->saberSliceSpawn == ent->client->ps.persistant[PERS_SPAWN_COUNT]
		&& s_saberSliceHit.victim == ent->s.number && level.time - s_saberSliceHit.time <= 150)
	{
		return; // already sliced by a saber: never mix in the old limb cuts
	}

	if (ent->client)
	{
		G_GetDismemberBolt(ent, bolt_point, hit_loc_use);
		if (g_austrian.integer
			&& (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL))
		{
			G_LogPrintf("Duel Dismemberment: %s dismembered at %s\n", ent->client->pers.netname, hitLocName[hit_loc]);
		}
	}
	else
	{
		G_GetDismemberLoc(ent, bolt_point, hit_loc_use);
	}
	G_Dismember(ent, enemy, bolt_point, hit_loc_use);
}

// (2026-12-14) SP PM_SaberLockBreak: against a boss, sub-boss, shadowtrooper or jedi master NPC 4 super breaks in 5 are
// normal breaks (bg_saber.c PM_SaberLockBreak, server only)
qboolean G_SaberLockBossResistsSuperBreak(const int loser_num)
{
	if (loser_num < 0 || loser_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	const gentity_t* loser = &g_entities[loser_num];

	if (!loser->inuse || !loser->client || !loser->NPC)
	{
		return qfalse;
	}
	if (loser->NPC->aiFlags & NPCAI_BOSS_CHARACTER || loser->NPC->aiFlags & NPCAI_SUBBOSS_CHARACTER
		|| loser->client->NPC_class == CLASS_SHADOWTROOPER || loser->client->NPC_class == CLASS_JEDIMASTER)
	{
		return Q_irand(0, 4) ? qtrue : qfalse;
	}
	return qfalse;
}

// (2026-12-14) SP PM_SaberLockBreak (bg_pmove.cpp): a normal win of a single vs. single saber lock may cut off the
// loser's sword hand - he plays BOTH_RIGHTHANDCHOPPEDOFF and dies (no disarm then). Only with g_allowSuperSaberLockBreaks
// on, when the winner's saber offense beats Q_irand(1, 2), the loser is an NPC (Kyle, Luke, Yoda, Tavion, Alora, Vader
// and Desann only at 50 health or less) or a player at 10 health or less, and Q_irand(0, 25) is below the victory
// strength (above 3). Called by the server's pmove (bg_saber.c PM_SaberLockBreak). SP's slow motion for the player is
// left out (MP has no time of its own per player); the camera shake is kept.
qboolean G_SaberLockHandChop(const int winner_num, const int loser_num, const int victory_strength,
	const qboolean single_vs_single)
{
	vec3_t hand_point = { 0 };
	vec3_t throw_dir = { 0, 0, 350 };

	if (!single_vs_single || g_allowSuperSaberLockBreaks.integer <= 0 || victory_strength <= 3
		|| winner_num < 0 || winner_num >= ENTITYNUM_WORLD || loser_num < 0 || loser_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	gentity_t* winner = &g_entities[winner_num];
	gentity_t* loser = &g_entities[loser_num];

	if (!winner->inuse || !winner->client || !loser->inuse || !loser->client || !loser->ghoul2 || loser->health <= 0)
	{
		return qfalse;
	}
	if (Q_irand(FORCE_LEVEL_1, FORCE_LEVEL_2) >= winner->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		return qfalse;
	}
	if (loser->NPC)
	{
		const int npc_class = loser->client->NPC_class;

		if ((npc_class == CLASS_KYLE || npc_class == CLASS_LUKE || npc_class == CLASS_YODA || npc_class == CLASS_TAVION
			|| npc_class == CLASS_ALORA || npc_class == CLASS_VADER || npc_class == CLASS_DESANN) && loser->health > 50)
		{
			return qfalse;
		}
	}
	else if (loser->health > 10)
	{
		return qfalse;
	}
	if (Q_irand(0, 25) >= victory_strength)
	{
		return qfalse;
	}

	NPC_SetAnim(loser, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	loser->client->dismembered = qfalse;
	G_GetDismemberBolt(loser, hand_point, G2_MODELPART_RHAND);
	G_Dismember(loser, winner, hand_point, G2_MODELPART_RHAND);
	G_Damage(loser, winner, winner, throw_dir, hand_point, loser->health >= 1000 ? loser->health + 1000 : loser->health + 10,
		DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC, MOD_SABER);

	if (!winner->NPC && !(winner->r.svFlags & SVF_BOT))
	{
		if (d_slowmoaction.integer)
		{
			G_StartStasisEffect_FORCE_LEVEL_1(winner, MEF_NO_SPIN, 200, 0.3f, 0); // (2026-12-16) as SP
		}
		CGCam_BlockShakeMP(winner->r.currentOrigin, winner, 0.45f, 100);
	}
	if (loser->NPC && loser->health > 1)
	{
		loser->client->AmputateDamage = loser->health > 100 ? 200 : 20;
		loser->client->AmputateTime = level.time + 1000;
	}
	return qtrue;
}

void G_CheckForblowingup(gentity_t * ent, const gentity_t * enemy, const int damage)
{
	vec3_t bolt_point = { 0 };
	const int dismember = g_dismember.integer;

	if (!ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{// no skeleton to take bolts from (an entity killed without a ghoul2 instance)
		return;
	}

	if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		if (!ent->NPC)
		{
			return;
		}

		if (ent->client->NPC_class != CLASS_PROTOCOL)
		{
			//this is the only non-humanoid allowed to do dismemberment.
			return;
		}
	}

	if (!dismember)
	{
		return;
	}

	if (gGAvoidDismember == 1)
	{
		return;
	}

	if (gGAvoidDismember != 2)
	{
		//this means do the dismemberment regardless of randomness and damage
		if (Q_irand(0, 100) > dismember)
		{
			return;
		}

		if (damage < 5)
		{
			return;
		}
	}
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_HEAD);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_HEAD);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_LARM);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_LARM);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_RARM);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_RARM);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_LLEG);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_LLEG);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_RLEG);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_RLEG);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_WAIST);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_WAIST);
}

static void G_LocationBasedDamageModifier(gentity_t * ent, vec3_t point, const int mod, const int dflags, int* damage)
{
	int hit_loc = -1;

	if (!g_locationBasedDamage.integer)
	{
		//then leave it alone
		return;
	}

	if (dflags & DAMAGE_NO_HIT_LOC)
	{
		//then leave it alone
		return;
	}

	if (mod == MOD_SABER && *damage <= 1)
	{
		//don't bother for idle damage
		return;
	}

	if (!point)
	{
		return;
	}

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		//no location-based damage on vehicles
		return;
	}

	if (d_saberGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time && mod ==
		MOD_SABER ||
		//using ghoul2 collision? Then if the mod is a saber we should have surface data from the last hit (unless thrown).
		d_projectileGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time)
		//It's safe to assume we died from the projectile that just set our surface index. So, go ahead and use that as the surf I guess.
	{
		char hit_surface[MAX_QPATH] = { 0 };

		trap->G2API_GetSurfaceName(ent->ghoul2, ent->client->g2LastSurfaceHit, 0, hit_surface);

		if (hit_surface[0])
		{
			G_GetHitLocFromSurfName(ent, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
		}
	}

	if (hit_loc == -1)
	{
		hit_loc = G_GetHitLocation(ent, point);
	}

	switch (hit_loc)
	{
	case HL_FOOT_RT:
	case HL_FOOT_LT:
		*damage *= 0.5;
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		*damage *= 0.7;
		break;
	case HL_WAIST:
	case HL_BACK_RT:
	case HL_BACK_LT:
	case HL_BACK:
	case HL_CHEST_RT:
	case HL_CHEST_LT:
	case HL_CHEST:
		break; //normal damage
	case HL_ARM_RT:
	case HL_ARM_LT:
		*damage *= 0.85;
		break;
	case HL_HAND_RT:
	case HL_HAND_LT:
		*damage *= 0.6;
		break;
	case HL_HEAD:
		*damage *= 1.3;
		break;
	default:
		break; //do nothing then
	}
}

/*
Missions: a hit does what SP's does to that part of the body (2026-12-23). SP has two rules, both after the armor and for
everybody who is hit, by a blade too: the part of the model that was hit (damageModifier: G_MissionBodyPartDamage) and, for
humanoids, how high the hit is (G_LocationDamage). MP's own rule (G_LocationBasedDamageModifier: other factors, before the
armor, explosives too) stays for the other game types.
*/

// SP G_NonLocationSpecificDamage: what does not care where it hits
static qboolean G_MissionNoHitPlace(const gentity_t * inflictor, const int mod)
{
	switch (mod)
	{
	case MOD_MELEE:
	case MOD_REPEATER_ALT:
	case MOD_REPEATER_ALT_SPLASH:
	case MOD_FLECHETTE_ALT_SPLASH:
	case MOD_ROCKET:
	case MOD_ROCKET_SPLASH:
	case MOD_ROCKET_HOMING:
	case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL:
	case MOD_THERMAL_SPLASH:
	case MOD_TRIP_MINE_SPLASH:
	case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH:
	case MOD_CONC:
	case MOD_CRUSH:
	case MOD_VEH_EXPLOSION:
		return qtrue;
	case MOD_VEHICLE:
		// (a ship's rockets: MOD_ROCKET in SP, its guns count as emplaced ones)
		return inflictor && inflictor->s.weapon == WP_ROCKET_LAUNCHER ? qtrue : qfalse;
	default:
		return qfalse;
	}
}

// the place on the model this hit's trace found, HL_NONE for all damage SP gives no place: splash, fire, falls, ...
static int G_MissionHitPlace(gentity_t * targ, const gentity_t * inflictor, vec3_t point, const int dflags, const int mod)
{
	int hit_loc = HL_NONE;
	char hit_surface[MAX_QPATH] = { 0 };

	if (!targ->client || !point || dflags & DAMAGE_RADIUS)
	{
		return HL_NONE;
	}
	if (mod != MOD_SABER && mod != MOD_DISRUPTOR && mod != MOD_DISRUPTOR_SNIPER && mod != MOD_CONC_ALT
		&& (!inflictor || inflictor->s.eType != ET_MISSILE))
	{
		return HL_NONE;
	}
	// SP G_GetHitLocFromSurfName knows no places on these
	if (targ->client->NPC_class == CLASS_PROJECTION
		|| targ->NPC_type && !G_FourArmsModel(targ) && (!Q_stricmp("md_grie_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie2_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie3_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie4_egg", targ->NPC_type)
			|| !Q_stricmp("md_grievous", targ->NPC_type)
			|| !Q_stricmp("md_grievous4", targ->NPC_type)
			|| !Q_stricmp("md_grievous_robed", targ->NPC_type)
			|| !Q_stricmp("md_dro_am", targ->NPC_type)))
	{
		return HL_NONE;
	}
	if (targ->client->g2LastSurfaceTime != level.time)
	{
		// (a thrown saber that found the box, not the model: no place and all of its damage, as in SP. By the height of
		// the point a wampa was hit in the foot, a quarter)
		return HL_NONE;
	}
	trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, targ->client->g2LastSurfaceModel, hit_surface);
	if (hit_surface[0])
	{
		G_GetHitLocFromSurfName(targ, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
	}
	return hit_loc;
}

// SP's damageModifier
static int G_MissionBodyPartDamage(gentity_t * targ, const gentity_t * inflictor, vec3_t point, const int dflags, const int mod,
	const int take)
{
	float part = 1.0f;

	if (take <= 0 || G_MissionNoHitPlace(inflictor, mod))
	{
		return take;
	}
	switch (G_MissionHitPlace(targ, inflictor, point, dflags, mod))
	{
	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_HAND_RT:
	case HL_HAND_LT:
		part = 0.25f;
		break;
	case HL_ARM_RT:
	case HL_ARM_LT:
		part = 0.5f;
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		part = 0.75f;
		break;
	default:
		break;
	}
	return (int)ceilf((float)take * part);
}

// SP NPC_IsNotDismemberable: for these the height of the hit counts nothing
static qboolean G_MissionNoHeightDamage(const gentity_t * targ)
{
	switch (targ->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_HOWLER:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_WAMPA:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MINEMONSTER:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_ROCKETTROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
	case CLASS_PROJECTION:
		return qtrue;
	default:
		return qfalse;
	}
}

// SP G_LocationDamage's factors, with lasthurt_location set (by G_LocationDamage below); like there the menu's "weapon
// dismemberment" turns them off
static int G_MissionHeightDamage(const gentity_t * targ, int take)
{
	const int location = targ->client->lasthurt_location;

	if (g_gundismemberment.integer <= 0)
	{
		return take;
	}
	switch (location & ~(LOCATION_BACK | LOCATION_LEFT | LOCATION_RIGHT | LOCATION_FRONT))
	{
	case LOCATION_HEAD:
		take *= 1.8f;
		break;
	case LOCATION_FACE:
		take *= location & LOCATION_FRONT ? 2.0f : 1.6f;
		break;
	case LOCATION_SHOULDER:
		take *= location & (LOCATION_FRONT | LOCATION_BACK) ? 1.1f : 1.0f;
		break;
	case LOCATION_CHEST:
		take *= location & (LOCATION_FRONT | LOCATION_BACK) ? 1.2f : 1.1f;
		break;
	case LOCATION_STOMACH:
		take *= 1.1f;
		break;
	case LOCATION_GROIN:
		take *= location & LOCATION_FRONT ? 1.1f : 1.0f;
		break;
	case LOCATION_LEG:
		take *= 0.8f;
		break;
	case LOCATION_FOOT:
		take *= 0.7f;
		break;
	default:
		break;
	}
	return take;
}

/*
===================================
rww - end dismemberment/lbd
===================================
*/

qboolean G_ThereIsAMaster(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->client->ps.isJediMaster)
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}
#endif

#ifdef _GAME
// the blade goes out when somebody falls (SP: SaberActive, the saber in his hand and lit)
void G_SabersOffInFall(gentity_t * self)
{
	if (self->client->ps.weapon != WP_SABER || BG_SabersOff(&self->client->ps))
	{
		return;
	}
	for (int i = 0; i < MAX_SABERS; i++)
	{
		if (self->client->saber[i].soundOff)
		{
			G_Sound(self, CHAN_WEAPON, self->client->saber[i].soundOff);
		}
	}
	self->client->ps.saberHolstered = 2;
}

#endif
void G_Knockdown(gentity_t * self, gentity_t * attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock)
{
#ifdef SP_GAME
	if (!self || !self->client || !attacker || !attacker->client)
	{
		return;
	}

	if (self->client->ps.repulseChargeStart || self->client->ps.forcePowersActive & 1 << FP_DARK_STASIS)
	{
#else
	if (!self || !self->client || (self->NPC || bg_spMoves) && (!attacker || !attacker->client))
	{
		return; // (as SP: only somebody throws him down, no bolt and no barrel)
	}

	if (self->client->repulseChargeStart || self->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION))
	{
#endif
		return; // charging Force Repulse or Dark Stasis active: can't be knocked down
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

	if (SHR_Flies(self))
	{
		//can't knock me down when I'm flying
		return;
	}

	//already on the ground: too late to dodge it, or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && jedi_stop_knockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		//stuck doing something else
		return;
	}
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim) && !G_BlastShielding(self)) // (a blast shield stops no knockdown)
	{
		//Protect face against lightning and fire
		return;
	}

	if (jedi_is_kick_resistant(self))
	{
		if (strength > 10)
		{
			strength = 10;
		}
	}

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		if (breakSaberLock)
		{
			self->client->ps.saberLockTime = 0;
			self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
		}
		else
		{
			return;
		}
	}

	if (self->health > 0)
	{
		//racc - make a pain noise whenever you're knocked down.
		if (SHR_IsPlayer(self))
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			SHR_KnockedPain(self, attacker);
		}

		//racc - check to see if an NPC should get conventently kicked off a nearby cliff.
		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

#ifdef SP_GAME
		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
		}
#else
		G_SabersOffInFall(self);
#endif

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = BOTH_KNOCKDOWN1; //default knockdown
			if (FALLS_ONLY_HARD(self) && strength < 300)
			{
				//player only knocked down if pushed *hard*
				return;
			}
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				if (jedi_is_kick_resistant(self))
				{
					G_MawStagger(self);
					SHR_PutOutSaber(self);
					if (jedi_is_kick_resistant(self))
					{
						jedi_play_blocked_push_sound(self);
					}
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = SHR_ZERO;
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN3;
					}
				}
				else
				{
					//pushing him from front
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN1;
					}
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				int add_time = 0;
				if (jedi_is_kick_resistant(self))
				{
					add_time = 0;
				}
				else if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN ||
					self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL)
				{
					add_time = Q_irand(-500, 0);
				}
				else
				{
					//stay down for a while first: the knockdown anim alone is over almost as soon as they hit the floor
					add_time = NPC_KNOCKDOWN_HOLD_EXTRA_TIME + Q_irand(-200, 200);
				}
				self->client->ps.SHR_legsAnimTimer += add_time;
				self->client->ps.SHR_torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
#ifdef SP_GAME
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
				}
#else
				if (BG_KnockDownAnim(self->client->ps.legsAnim))
				{
					const int add_time = self->r.svFlags & SVF_BOT ? BOT_KNOCKDOWN_HOLD_EXTRA_TIME : PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					self->client->ps.legsTimer += add_time;
					self->client->ps.torsoTimer += add_time;
				}
#endif
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 10000;
			}
		}
	}
	}

void G_KnockOver(gentity_t * self, gentity_t * attacker, const vec3_t push_dir, const float strength,
	const qboolean breakSaberLock)
{
#ifdef SP_GAME
	if (!self || !self->client || !attacker || !attacker->client)
	{
		return;
	}

	if (!self->s.number && strength < 300)
	{
#else
	if (!self || !self->client || bg_spMoves && self->s.number < MAX_CLIENTS && strength < 300)
	{
#endif
		//player only knocked down if pushed *hard*
		//(checked first: further down it came after the saber was switched off and the pain event,
		// so a weak knockover turned the player's saber off without knocking him down)
		return;
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

	if (SHR_Flies(self))
	{
		//can't knock me down when I'm flying
		return;
	}

	//already on the ground: too late to dodge it, or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && jedi_stop_knockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		//stuck doing something else
		return;
	}
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim) && !G_BlastShielding(self)) // (a blast shield stops no knockdown)
	{
		//Protect face against lightning and fire
		return;
	}

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		if (breakSaberLock)
		{
			self->client->ps.saberLockTime = 0;
			self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
		}
		else
		{
			return;
		}
	}

	if (self->health > 0)
	{
		if (SHR_IsPlayer(self))
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			SHR_KnockedPain(self, attacker);
		}

		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

#ifdef SP_GAME
		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
		}
#else
		G_SabersOffInFall(self);
#endif

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = BOTH_KNOCKDOWN1; //default knockdown
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				if (jedi_is_kick_resistant(self))
				{
					G_MawStagger(self);
					SHR_PutOutSaber(self);
					if (jedi_is_kick_resistant(self))
					{
						jedi_play_blocked_push_sound(self);
					}
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = SHR_ZERO;
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, NULL, NULL);
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN3;
					}
				}
				else
				{
					//pushing him from front
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						SHR_PutOutSaber(self);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN1;
					}
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				int add_time = 0;
				if (jedi_is_kick_resistant(self))
				{
					add_time = 0;
				}
				else if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN ||
					self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL)
				{
					add_time = Q_irand(-500, 0);
				}
				else
				{
					add_time = Q_irand(-200, 200);
				}
				self->client->ps.SHR_legsAnimTimer += add_time;
				self->client->ps.SHR_torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
#ifdef SP_GAME
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
					}
				}
#else
				if (BG_KnockDownAnim(self->client->ps.legsAnim))
				{
					const int add_time = self->r.svFlags & SVF_BOT ? BOT_KNOCKOVER_HOLD_EXTRA_TIME : PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
					self->client->ps.legsTimer += add_time;
					self->client->ps.torsoTimer += add_time;
				}
#endif
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 10000;
			}
		}
	}
	}

#ifdef SP_GAME
void G_BlastDown(gentity_t * self, gentity_t * attacker, const vec3_t push_dir, float strength)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

	if (self->client->moveType == MT_FLYSWIM)
	{
		//can't knock me down when I'm flying
		return;
	}

	//already on the ground: too late to dodge it, or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && jedi_stop_knockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		return;
	}
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim) && !G_BlastShielding(self)) // (a blast shield stops no knockdown)
	{
		//Protect face against lightning and fire
		return;
	}

	strength *= 3;

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		self->client->ps.saberLockTime = 0;
		self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
	}

	if (self->health > 0)
	{
		if (!self->s.number)
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			GEntity_PainFunc(self, attacker, attacker, self->currentOrigin, 0, MOD_MELEE);
		}

		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
		}

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = BOTH_KNOCKDOWN1;
			if (!self->s.number && strength < 300)
			{
				//player only knocked down if pushed *hard*
				return;
			}
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				if (jedi_is_kick_resistant(self))
				{
					G_MawStagger(self);
					WP_DeactivateSaber(self, qtrue);
					if (jedi_is_kick_resistant(self))
					{
						jedi_play_blocked_push_sound(self);
					}
				}
				else
				{
					knock_anim = BOTH_KNOCKDOWN4;
				}
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = {};
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, nullptr, nullptr);
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						WP_DeactivateSaber(self, qtrue);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN3;
					}
				}
				else
				{
					//pushing him from front
					if (jedi_is_kick_resistant(self))
					{
						G_MawStagger(self);
						WP_DeactivateSaber(self, qtrue);
						if (jedi_is_kick_resistant(self))
						{
							jedi_play_blocked_push_sound(self);
						}
					}
					else
					{
						knock_anim = BOTH_KNOCKDOWN1;
					}
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				int add_time = 0;
				if (jedi_is_kick_resistant(self))
				{
					add_time = 0;
				}
				else if (self->client->NPC_class == CLASS_BOBAFETT || self->client->NPC_class == CLASS_MANDALORIAN ||
					self->client->NPC_class == CLASS_JANGO || self->client->NPC_class == CLASS_JANGODUAL)
				{
					add_time = Q_irand(-500, 0);
				}
				else
				{
					add_time = Q_irand(-200, 200);
				}
				self->client->ps.legsAnimTimer += add_time;
				self->client->ps.torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
					}
				}
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 10000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 10000;
			}
		}
	}
}
#endif

/*
============
G_LocationDamage
============
*/
static int G_LocationDamage(const vec3_t point, const gentity_t * targ, int take)
{
	vec3_t bullet_path = { 0 };
	vec3_t bullet_angle = { 0 };

	// First things first.  If we're not damaging them, why are we here?
	if (!take)
	{
		return 0;
	}

	// Point[2] is the REAL world Z. We want Z relative to the clients feet

	// Where the feet are at [real Z]
	const int client_feet_z = targ->SHR_currentOrigin[2] + targ->SHR_mins[2];
	// How tall the client is [Relative Z]
	const int client_height = targ->SHR_maxs[2] - targ->SHR_mins[2];
	// Where the bullet struck [Relative Z]
	const int bullet_height = point[2] - client_feet_z;
	// Get a vector aiming from the client to the bullet hit
	VectorSubtract(targ->SHR_currentOrigin, point, bullet_path);
	// Convert it into PITCH, ROLL, YAW
	vectoangles(bullet_path, bullet_angle);
	const int client_rotation = targ->client->ps.viewangles[YAW];
	const int bullet_rotation = bullet_angle[YAW];
	int impact_rotation = abs(client_rotation - bullet_rotation);
	impact_rotation += 45; // just to make it easier to work with
	impact_rotation = impact_rotation % 360; // Keep it in the 0-359 range

	if (impact_rotation < 90)
	{
		targ->client->lasthurt_location = LOCATION_BACK;
	}
	else if (impact_rotation < 180)
	{
		targ->client->lasthurt_location = LOCATION_RIGHT;
	}
	else if (impact_rotation < 270)
	{
		targ->client->lasthurt_location = LOCATION_FRONT;
	}
	else if (impact_rotation < 360)
	{
		targ->client->lasthurt_location = LOCATION_LEFT;
	}
	else
	{
		targ->client->lasthurt_location = LOCATION_NONE;
	}
	// The upper body never changes height, just distance from the feet
	if (bullet_height > client_height - 2)
	{
		targ->client->lasthurt_location |= LOCATION_HEAD;
	}
	else if (bullet_height > client_height - 8)
	{
		targ->client->lasthurt_location |= LOCATION_FACE;
	}
	else if (bullet_height > client_height - 10)
	{
		targ->client->lasthurt_location |= LOCATION_SHOULDER;
	}
	else if (bullet_height > client_height - 16)
	{
		targ->client->lasthurt_location |= LOCATION_CHEST;
	}
	else if (bullet_height > client_height - 26)
	{
		targ->client->lasthurt_location |= LOCATION_STOMACH;
	}
	else if (bullet_height > client_height - 29)
	{
		targ->client->lasthurt_location |= LOCATION_GROIN;
	}
	else if (bullet_height < 4)
	{
		targ->client->lasthurt_location |= LOCATION_FOOT;
	}
	else
	{
		// The leg is the only thing that changes size when you duck,
		// so we check for every other parts RELATIVE location, and
		// whats left over must be the leg.
		targ->client->lasthurt_location |= LOCATION_LEG;
	}

#ifdef SP_GAME
	// Apply location-based damage ONLY if gun dismemberment is enabled
	if (g_gundismemberment->integer > 0)
	{
#else
	if (G_IsMission())
	{
		return G_MissionHeightDamage(targ, take);
	}
#endif

	// Check the location ignoring the rotation info
	switch (targ->client->lasthurt_location & ~(LOCATION_BACK | LOCATION_LEFT | LOCATION_RIGHT | LOCATION_FRONT))
	{
	case LOCATION_HEAD:
#ifdef SP_GAME
		take *= 1.8f;
		break;

	case LOCATION_FACE:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
		{
			take *= 2.0f; // front face shot
		}
		else
		{
			take *= 1.6f; // side/back face shot
		}
		break;

	case LOCATION_SHOULDER:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
		{
			take *= 1.1f; // throat or nape
		}
		else
		{
			take *= 1.0f; // shoulder
		}
		break;

	case LOCATION_CHEST:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
		{
			take *= 1.2f; // chest/back
		}
		else
		{
			take *= 1.1f; // arms
		}
		break;

	case LOCATION_STOMACH:
		take *= 1.1f;
		break;

	case LOCATION_GROIN:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
		{
			take *= 1.1f;
		}
		break;

	case LOCATION_LEG:
		take *= 0.8f;
		break;

	case LOCATION_FOOT:
		take *= 0.7f;
		break;

	default:
		break;
	}
#else
		take *= 2.8;
		break;
	case LOCATION_FACE:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
			take *= 5.0; // Faceshots REALLY suck
		else
			take *= 2.8;
		break;
	case LOCATION_SHOULDER:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
			take *= 2.4; // Throat or nape of neck
		else
			take *= 2.1; // Shoulders
		break;
	case LOCATION_CHEST:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
			take *= 3.3; // Belly or back
		else
			take *= 2.8; // Arms
		break;
	case LOCATION_STOMACH:
		take *= 3;
		break;
	case LOCATION_GROIN:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
			take *= 3; // Groin shot
		break;
	case LOCATION_LEG:
		take *= 2;
		break;
	case LOCATION_FOOT:
		take *= 1.5;
		break;
	default:;
#endif
	}
	return take;
}

#ifndef SP_GAME
// a blast knocks a player down less often, by SP's rule: never while he looks through a scope, and by the difficulty: never, one
// time in three, one in two. Where SP's moves are off it is one time in two
static qboolean G_PlayerStandsBlast(const gentity_t * targ)
{
	if (targ->client->ps.zoomMode)
	{
		return qtrue;
	}
	if (bg_spMoves)
	{
		if (!g_npcspskill.integer)
		{
			//never in easy
			return qtrue;
		}
		if (g_npcspskill.integer == 1)
		{
			//33% chance on medium
			return Q_irand(0, 2) ? qtrue : qfalse;
		}
	}
	return Q_irand(0, 1) ? qtrue : qfalse;
}
#endif

static void G_CheckKnockdown(gentity_t * targ, gentity_t * attacker, vec3_t new_dir, const int dflags, const int mod)
{
	if (!targ || !attacker)
	{
		return;
	}
	if (!(dflags & DAMAGE_RADIUS))
	{
		//not inherently explosive damage, check mod
#ifdef SP_GAME
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_ALT
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_THERMAL_ALT
			&& mod != MOD_DETPACK
			&& mod != MOD_LASERTRIP
			&& mod != MOD_LASERTRIP_ALT
			&& mod != MOD_EXPLOSIVE
			&& mod != MOD_EXPLOSIVE_SPLASH
			&& mod != MOD_DESTRUCTION)
		{
#else
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT_SPLASH
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_HOMING
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_DET_PACK_SPLASH
			&& mod != MOD_TRIP_MINE_SPLASH
			&& mod != MOD_VEH_EXPLOSION)
		{
#endif
			return;
		}
		}

	if (!targ->client || targ->client->NPC_class == CLASS_PROTOCOL || !g_standard_humanoid(targ))
	{
		return;
	}

	if (targ->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//already in air
		return;
	}

#ifdef SP_GAME
	if (!targ->s.number)
	{
		//player less likely to be knocked down
		if (!g_spskill->integer)
		{
			//never in easy
			return;
		}
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
			//never if not in chase camera view (so more likely with saber out)
			return;
		}
		if (g_spskill->integer == 1)
		{
			//33% chance on medium
			if (Q_irand(0, 2))
			{
				return;
			}
		}
		else
		{
			//50% chance on hard
			if (Q_irand(0, 1))
			{
				return;
			}
		}
	}
#else
	if (targ->s.number < MAX_CLIENTS && G_PlayerStandsBlast(targ))
	{
		return;
	}
#endif

	const float strength = VectorLength(targ->client->ps.velocity);
	if (targ->client->ps.velocity[2] > 100 && strength > Q_irand(150, 350)) //600 ) )
	{
		//explosive concussion possibly do a knockdown?
		G_Knockdown(targ, attacker, new_dir, strength, qtrue);
	}
	}

static void G_CheckLightningKnockdown(gentity_t * targ, gentity_t * attacker, vec3_t new_dir, const int dflags, const int mod)
{
	if (!targ || !attacker)
	{
		return;
	}
	if (!(dflags & DAMAGE_RADIUS))
	{
		//not inherently explosive damage, check mod
#ifdef SP_GAME
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_ALT
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_THERMAL_ALT
			&& mod != MOD_DETPACK
			&& mod != MOD_LASERTRIP
			&& mod != MOD_LASERTRIP_ALT
			&& mod != MOD_EXPLOSIVE
			&& mod != MOD_EXPLOSIVE_SPLASH
			&& mod != MOD_DESTRUCTION)
		{
#else
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT_SPLASH
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_HOMING
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_DET_PACK_SPLASH
			&& mod != MOD_TRIP_MINE_SPLASH
			&& mod != MOD_VEH_EXPLOSION)
		{
#endif
			return;
		}
		}

	if (!targ->client || targ->client->NPC_class == CLASS_PROTOCOL || !g_standard_humanoid(targ))
	{
		return;
	}

	if (targ->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//already in air
		return;
	}

#ifdef SP_GAME
	if (!targ->s.number)
	{
		//player less likely to be knocked down
		if (!g_spskill->integer)
		{
			//never in easy
			return;
		}
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
			//never if not in chase camera view (so more likely with saber out)
			return;
		}
		if (g_spskill->integer == 1)
		{
			//33% chance on medium
			if (Q_irand(0, 2))
			{
				return;
			}
		}
		else
		{
			//50% chance on hard
			if (Q_irand(0, 1))
			{
				return;
			}
		}
	}
#else
	if (targ->s.number < MAX_CLIENTS && G_PlayerStandsBlast(targ))
	{
		return;
	}
#endif

	const float strength = VectorLength(targ->client->ps.velocity);

	if (targ->client->ps.velocity[2] > 50 && strength > Q_irand(10, 50))
	{
		//explosive concussion possibly do a knockdown?
		G_Knockdown(targ, attacker, new_dir, strength, qtrue);
	}
	}/*
	==========================
	G_ApplyKnockback

	Applies knockback to an entity. NPCs that are too large
	(ATST, Rancor, Sand Creature, Wampa) are immune.

	- Adds NULL safety for targ
	- Adds explicit qboolean logic
	- Removes C6011 warning
	- Behaviour unchanged
	==========================
	*/

void G_ApplyKnockback(gentity_t * targ, vec3_t new_dir, float knockback)
{
#ifdef SP_GAME
	// FIX: explicit null guard to satisfy analyzer
	if (!targ)
	{
		return;
	}

	vec3_t kvel = {};
	float mass = 0.0f;
#else
	vec3_t kvel = { 0 };
	float mass = 200.0f; // default mass

	// ------------------------------------------------------------
	// Safety: targ must exist
	// ------------------------------------------------------------
	if (!targ)
	{
		Com_Printf("G_ApplyKnockback: targ is NULL\n");
		return;
	}
#endif

	// ------------------------------------------------------------
	// Large NPCs cannot be knocked back
	// ------------------------------------------------------------
	if (targ->client &&
		(targ->client->NPC_class == CLASS_ATST ||
			targ->client->NPC_class == CLASS_RANCOR ||
			targ->client->NPC_class == CLASS_SAND_CREATURE ||
			targ->client->NPC_class == CLASS_WAMPA))
	{
		// much too large to *ever* throw
		return;
	}

	// --- TEMP TEST
	if (new_dir[2] <= 0.0f)
	{
		new_dir[2] += (0.0f - new_dir[2]) * 1.2f;
	}

	// ------------------------------------------------------------
	// Scale knockback
	// ------------------------------------------------------------
	knockback *= 2.0f;

	if (knockback > 120)
	{
		knockback = 120;
	}
	// --- TEMP TEST

	if (targ->physicsBounce > 0)
	{
		mass = targ->physicsBounce;
#ifdef SP_GAME
	}
	else
	{
		mass = 200;
#endif
	}

	// ------------------------------------------------------------
	// Compute knockback velocity
	// ------------------------------------------------------------
	if (SHR_CVAR(g_gravity).value > 0)
	{
		VectorScale(new_dir, SHR_CVAR(g_knockback).value * knockback / mass * 0.8f, kvel);
		// as SP (2026-12-21), it was mass * 1.5 the other way round and without the little hop
		kvel[2] = new_dir[2] * (SHR_CVAR(g_knockback).value * knockback) / (mass * 1.5f) + 20.0f;
	}
	else
	{
		VectorScale(new_dir, SHR_CVAR(g_knockback).value * knockback / mass, kvel);
	}

	// ------------------------------------------------------------
	// Apply to player or to non-player physics
	// ------------------------------------------------------------
	if (targ->client)
	{
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);
	}
	else if (targ->s.pos.trType != TR_STATIONARY &&
		targ->s.pos.trType != TR_LINEAR_STOP &&
		targ->s.pos.trType != TR_NONLINEAR_STOP)
	{
		VectorAdd(targ->s.pos.trDelta, kvel, targ->s.pos.trDelta);
		VectorCopy(targ->SHR_currentOrigin, targ->s.pos.trBase);
		targ->s.pos.trTime = level.time;
	}

	// set the timer so that the other client can't cancel out the movement immediately
	if (targ->client && !targ->client->ps.pm_time)
	{
		int t = knockback * 2;

		if (t < 50)
		{
			t = 50;
		}
#ifdef SP_GAME
		if (t > 200)
		{
#else
		else if (t > 200)
		{
#endif
			t = 200;
		}

		targ->client->ps.pm_time = t;
		targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		}
	}

/*
Blast shield (dennis, 2026-12-26): an explosion near a player, bot or NPC that is not strong enough to knock him down or back
makes him hold his arms before his face (BOTH_WIND, upper body only) for as long as the explosion lasts. The same in SP and MP.
- G_BlastShieldBegin, before the blast does its damage: who near it has his arms free, and how fast he moves.
- G_BlastShieldEnd, after it: who was not knocked down or thrown raises his arms.
- G_BlastShieldThink, before each move: a new press of a player's attack or block, or another weapon, ends it at once. What he
  held down when it exploded (he shot the mine himself, he aims) does not: his gun waits until his arms are down again
  (weaponTime, so his client predicts no shot). The AI presses attack all the time in a fight, so NPCs and bots hold their fire.
*/
#define BLAST_SHIELD_MIN_DAMAGE		10.0f	// weaker "explosions" are sparks and the like
#define BLAST_SHIELD_MIN_RADIUS		64.0f
#define BLAST_SHIELD_REACH			2.0f	// seen from this many times the radius of the blast ...
#define BLAST_SHIELD_REACH_MAX		200.0f	// ... but not from further than this outside of it
#define BLAST_SHIELD_THROWN			320.0f	// a blast that changes his speed by more than this knocked him back
#define BLAST_SHIELD_TIME_MIN		700
#define BLAST_SHIELD_TIME_MAX		1500

#define BLAST_SHIELD_MAX_PEOPLE		64		// more than these near one blast: the rest stand as they are

typedef struct blastShield_s
{
	int count;
	int number[BLAST_SHIELD_MAX_PEOPLE];
	vec3_t velocity[BLAST_SHIELD_MAX_PEOPLE];
} blastShield_t;

static int blast_shield_until[MAX_GENTITIES];
static int blast_shield_held[MAX_GENTITIES];	// the buttons a player with a gun has held down since the blast
static int blast_shield_torso[MAX_GENTITIES];	// what his upper body played before the blast
static int blast_shield_gun[MAX_GENTITIES];	// when his gun would have been ready again, 0: nobody touched its weaponTime

extern qboolean PM_InRoll(const playerState_t * ps);
extern qboolean G_ControlledByPlayer(const gentity_t * self);
extern qboolean g_standard_humanoid(gentity_t * self);
extern qboolean PM_GunStanceTimedAnim(int anim);

qboolean G_BlastShielding(const gentity_t * ent)
{
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const int left = blast_shield_until[ent->s.number] - level.time;

	// (more than the longest time left: from an earlier map, level.time started again)
	return left > 0 && left <= BLAST_SHIELD_TIME_MAX && ent->client->ps.torsoAnim == BOTH_WIND
		&& ent->client->ps.SHR_torsoAnimTimer > 0 ? qtrue : qfalse;
}

// moved by the AI: an NPC no player steers, or a bot
static qboolean G_BlastShieldIsAI(const gentity_t * ent)
{
#ifndef SP_GAME
	if (ent->r.svFlags & SVF_BOT)
	{
		return qtrue;
	}
#endif
	return ent->NPC && !G_ControlledByPlayer(ent) ? qtrue : qfalse;
}

// an NPC with arms and a face, and none whose arms a script or his surrender holds up
static qboolean G_BlastShieldFitsNPC(gentity_t * ent)
{
	return ent->client->NPC_class != CLASS_VEHICLE
		&& ent->client->NPC_class != CLASS_DROIDEKA
		&& ent->NPC->surrenderTime <= level.time
		&& !(ent->NPC->scriptFlags & SCF_FORCED_MARCH)
		&& ent->client->fireDelay <= 0 // (a rocket is about to leave his launcher)
		&& g_standard_humanoid(ent) ? qtrue : qfalse;
}

static qboolean G_BlastShieldGun(const int weapon)
{
	return weapon != WP_NONE && weapon != WP_SABER && weapon != WP_MELEE ? qtrue : qfalse;
}

// a shot or a held aim on the upper body (not a reload)
static qboolean G_BlastShieldGunAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_ATTACK1:
	case BOTH_ATTACK2:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK4:
	case BOTH_ATTACK4_LAUNCHERS:
	case BOTH_ATTACK5:
	case BOTH_ATTACK10:
	case BOTH_ATTACK11:
	case BOTH_ATTACKJANGO:
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_FP_JANGO:
	case BOTH_ATTACK_BAZOOKA:
	case BOTH_ATTACK_BLASTER:
	case BOTH_ATTACK_DOUBLE_PISTOL_LEFT:
	case BOTH_ATTACK_DOUBLE_PISTOL_RIGHT:
	case BOTH_ATTACK_HEAVY:
	case BOTH_ATTACK_MINIGUN:
	case BOTH_ATTACK_PISTOL:
	case TORSO_WEAPONREADY1:
	case TORSO_WEAPONREADY2:
	case TORSO_WEAPONREADY2_CLO:
	case TORSO_WEAPONREADY2_JANGO:
	case TORSO_WEAPONREADY3:
	case TORSO_WEAPONREADY3_BDROID:
	case TORSO_WEAPONREADY4:
	case TORSO_WEAPONREADY10:
	case TORSO_WEAPONIDLE2:
	case TORSO_WEAPONIDLE2P:
	case TORSO_WEAPONIDLE2_CLO:
	case TORSO_WEAPONIDLE2_JANGO:
	case TORSO_WEAPONIDLE2_REB:
	case TORSO_WEAPONIDLE3:
	case TORSO_WEAPONIDLE3_BDROID:
	case TORSO_WEAPONIDLE4:
	case TORSO_WEAPONIDLE4_BDROID:
	case TORSO_WEAPONIDLE10:
	case BOTH_ATTACK2_REB:
	case BOTH_ATTACK4_BDROID:
	case TORSO_WEAPONREADY2_REB:
	case TORSO_WEAPONREADY4_BDROID:
	case TORSO_WEAPONIDLE2P_JANGO:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean G_BlastShieldArmsFree(gentity_t * ent)
{
	if (!ent->inuse || !ent->client || ent->health <= 0 || in_camera)
	{
		return qfalse;
	}
	const playerState_t* ps = &ent->client->ps;
	const qboolean shielding = G_BlastShielding(ent);
	const qboolean ai = G_BlastShieldIsAI(ent);
	const qboolean charging = ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT ? qtrue : qfalse;
	// who shoots or aims a gun has a hold on his upper body and a pause after each shot: that is no reason to keep his arms
	// down (dennis, 2026-12-27: he shot the mine himself), his next shot waits. But not while he changes or charges the gun,
	// swings a grenade (AI: it leaves his hand later), or began a revive or a climb right after a shot (his legs)
	const qboolean on_gun = G_BlastShieldGun(ps->weapon) && !(ai && ps->weapon == WP_THERMAL)
		&& ps->weaponstate != WEAPON_RAISING && ps->weaponstate != WEAPON_DROPPING && !charging
		&& (ps->SHR_legsAnimTimer <= 0 || PM_GunStanceTimedAnim(ps->legsAnim))
		&& (ps->SHR_torsoAnimTimer == 0
			|| ps->SHR_torsoAnimTimer > 0 && (G_BlastShieldGunAnim(ps->torsoAnim) || ai && ps->weaponstate == WEAPON_FIRING))
		? qtrue : qfalse;

	if (ps->pm_type != PM_NORMAL
		|| ps->groundEntityNum == ENTITYNUM_NONE
		|| ps->weaponTime > 0 && !on_gun && !shielding
		|| charging && !ai
		|| ps->saberInFlight
		|| ps->saberLockTime > level.time
		|| ps->SHR_torsoAnimTimer != 0 && !on_gun && !shielding
		|| ps->weapon == WP_SABER && ps->saberMove != LS_READY && ps->saberMove != LS_NONE
		|| ps->SHR_forcePowersActive & (1 << FP_GRIP | 1 << FP_LIGHTNING | 1 << FP_DRAIN)
		|| ps->userInt3 & 1 << FLAG_FROZEN
		|| ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK
		|| ps->PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING)
		|| PM_InKnockDown(ps)
		|| PM_InRoll(ps))
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (ps->eFlags & (EF_FORCE_GRIPPED | EF_FORCE_DRAINED | EF_LOCKED_TO_WEAPON | EF_HELD_BY_RANCOR | EF_HELD_BY_WAMPA | EF_HELD_BY_SAND_CREATURE)
		|| ps->stasisTime > level.time || ent->s.number == 0 && cg.zoomMode || G_IsRidingVehicle(ent))
#else
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR || ps->pm_flags & PMF_FOLLOW || ps->m_iVehicleNum
		|| ps->emplacedIndex || ps->zoomMode && !ent->NPC || ps->forceHandExtend != HANDEXTEND_NONE
		|| ps->fd.forceGripBeingGripped > level.time)
#endif
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (!PM_HasAnimation(ent, BOTH_WIND))
#else
	if (!BG_HasAnimation(ent->localAnimIndex, BOTH_WIND))
#endif
	{
		return qfalse;
	}
	return !ent->NPC || G_BlastShieldFitsNPC(ent) ? qtrue : qfalse;
}

// how far from the blast people raise their arms, 0: this is no explosion
static float G_BlastShieldReach(const float damage, const float radius, const int mod)
{
	if (damage < BLAST_SHIELD_MIN_DAMAGE || radius < BLAST_SHIELD_MIN_RADIUS
		|| mod == MOD_GAS || mod == MOD_BURNING || mod == MOD_LAVA)
	{
		return 0.0f;
	}
	return radius * BLAST_SHIELD_REACH < radius + BLAST_SHIELD_REACH_MAX
		? radius * BLAST_SHIELD_REACH : radius + BLAST_SHIELD_REACH_MAX;
}

// the distance to his bounding box, as G_RadiusDamage measures it
static qboolean G_BlastShieldNear(const gentity_t * ent, const vec3_t origin, const float reach)
{
	vec3_t from;

	for (int i = 0; i < 3; i++)
	{
		from[i] = origin[i] < ent->SHR_absmin[i] ? ent->SHR_absmin[i] - origin[i]
			: origin[i] > ent->SHR_absmax[i] ? origin[i] - ent->SHR_absmax[i] : 0.0f;
	}
	return VectorLength(from) < reach ? qtrue : qfalse;
}

static void G_BlastShieldBegin(blastShield_t * shield, const vec3_t origin, const float damage, const float radius,
	const gentity_t * ignore, const int mod)
{
	const float reach = G_BlastShieldReach(damage, radius, mod);

	shield->count = 0;
	if (reach <= 0.0f)
	{
		return;
	}
#ifdef SP_GAME
	const int num_entities = globals.num_entities;
#else
	const int num_entities = level.num_entities;
#endif
	for (int i = 0; i < num_entities && shield->count < BLAST_SHIELD_MAX_PEOPLE; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !ent->client || ent == ignore || !G_BlastShieldNear(ent, origin, reach)
			|| !G_BlastShieldArmsFree(ent))
		{
			continue;
		}
		shield->number[shield->count] = i;
		VectorCopy(ent->client->ps.velocity, shield->velocity[shield->count]);
		shield->count++;
	}
}

static void G_BlastShieldEnd(const blastShield_t * shield, const vec3_t origin, const float radius)
{
	int time = 500 + (int)(radius * 2.0f); // a bigger explosion burns longer

	if (time < BLAST_SHIELD_TIME_MIN)
	{
		time = BLAST_SHIELD_TIME_MIN;
	}
	else if (time > BLAST_SHIELD_TIME_MAX)
	{
		time = BLAST_SHIELD_TIME_MAX;
	}

	for (int i = 0; i < shield->count; i++)
	{
		const int number = shield->number[i];
		gentity_t* ent = &g_entities[number];
		vec3_t thrown, center;

		if (!ent->inuse || !ent->client || ent->health <= 0
			|| PM_InKnockDown(&ent->client->ps))
		{
			continue;
		}
#ifndef SP_GAME
		if (ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
		{
			continue; // knocked down, or he dodged it
		}
#endif
		VectorSubtract(ent->client->ps.velocity, shield->velocity[i], thrown);
		if (VectorLength(thrown) > BLAST_SHIELD_THROWN)
		{
			continue;
		}
		VectorCopy(origin, center);
		if (!CanDamage(ent, center))
		{
			continue;
		}

		const qboolean shielding = G_BlastShielding(ent);
		const int torso = ent->client->ps.torsoAnim;
		int until = level.time + time;
		if (shielding && blast_shield_until[number] > until)
		{
			until = blast_shield_until[number]; // a bigger one before it still burns
		}
#ifdef SP_GAME
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
		G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_WIND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
		if (ent->client->ps.torsoAnim == BOTH_WIND) // (a model without it goes on as it was)
		{
			if (!shielding)
			{
#ifdef SP_GAME
				const int buttons = ent->client->usercmd.buttons;
#else
				const int buttons = ent->client->pers.cmd.buttons;
#endif
				blast_shield_torso[number] = torso;
				blast_shield_held[number] = !G_BlastShieldIsAI(ent) && G_BlastShieldGun(ent->client->ps.weapon)
					? buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_BLOCK) : 0;
				blast_shield_gun[number] = blast_shield_held[number] ? level.time + ent->client->ps.weaponTime : 0;
			}
			if (blast_shield_held[number] && ent->client->ps.weaponTime < until - level.time)
			{
				ent->client->ps.weaponTime = until - level.time;
			}
			blast_shield_until[number] = until;
			ent->client->ps.SHR_torsoAnimTimer = until - level.time;
		}
	}
}

// his gun waits no longer than it would have without the blast
static void G_BlastShieldFreeGun(gentity_t * ent)
{
	int* ready = &blast_shield_gun[ent->s.number];

	if (*ready)
	{
		const int left = *ready > level.time ? *ready - level.time : 0;

		if (ent->client->ps.weaponTime > left)
		{
			ent->client->ps.weaponTime = left;
		}
		*ready = 0;
	}
}

// a new press put his arms down: back into the pose of his gun, or with the legs if he didn't hold one (always with
// the legs before: a rocket launcher's arms hung down for a moment before the gun came up)
static int G_BlastShieldPoseAfter(const gentity_t * ent)
{
	const int before = blast_shield_torso[ent->s.number];

	if (!G_BlastShieldGun(ent->client->ps.weapon) || !G_BlastShieldGunAnim(before))
	{
		return ent->client->ps.legsAnim;
	}
	switch (before)
	{
	case BOTH_ATTACK10: // (a grenade is thrown)
	case BOTH_ATTACK11:
		return ent->client->ps.legsAnim;
	case BOTH_ATTACK2:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACKJANGO:
	case BOTH_ATTACK_DUAL:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_PISTOL:
	case BOTH_ATTACK_DOUBLE_PISTOL_LEFT:
	case BOTH_ATTACK_DOUBLE_PISTOL_RIGHT:
		return TORSO_WEAPONREADY2;
	case BOTH_ATTACK4:
	case BOTH_ATTACK4_LAUNCHERS:
		return TORSO_WEAPONREADY4;
	case BOTH_ATTACK1:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK5:
	case BOTH_ATTACK_BAZOOKA:
	case BOTH_ATTACK_BLASTER:
	case BOTH_ATTACK_HEAVY:
	case BOTH_ATTACK_MINIGUN:
		return TORSO_WEAPONREADY3;
	default:
		return before; // a ready or idle pose, or the first person's
	}
}

void G_BlastShieldThink(gentity_t * ent, usercmd_t * ucmd)
{
	if (!G_BlastShielding(ent))
	{
		G_BlastShieldFreeGun(ent); // (over, or a knockdown or the like took his arms)
		return;
	}
	if (G_BlastShieldIsAI(ent))
	{
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_BLOCK);
		return;
	}
	const int number = ent->s.number;

	blast_shield_held[number] &= ucmd->buttons;
	if (!(ucmd->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_BLOCK) & ~blast_shield_held[number])
		&& ucmd->weapon == ent->client->ps.weapon)
	{
		return;
	}
	G_BlastShieldFreeGun(ent);
	blast_shield_until[number] = 0;
	ent->client->ps.SHR_torsoAnimTimer = 0;
#ifdef SP_GAME
	NPC_SetAnim(ent, SETANIM_TORSO, G_BlastShieldPoseAfter(ent), SETANIM_FLAG_OVERRIDE);
#else
	G_SetAnim(ent, ucmd, SETANIM_TORSO, G_BlastShieldPoseAfter(ent), SETANIM_FLAG_OVERRIDE, 0);
#endif
}

#ifdef SP_GAME
static void G_ApplyLightningKnockback(gentity_t * targ, vec3_t new_dir, float knockback)
{
	if (g_lightningdamage->integer)
	{
		Com_Printf(S_COLOR_CYAN"WINDU LIGHTNING KNOCKBACK CORRECT\n");
	}
	vec3_t kvel = {};
	float mass = 0.0f;

	if (targ
		&& targ->client
		&& (targ->client->NPC_class == CLASS_ATST
			|| targ->client->NPC_class == CLASS_RANCOR
			|| targ->client->NPC_class == CLASS_SAND_CREATURE
			|| targ->client->NPC_class == CLASS_WAMPA))
	{
		//much to large to *ever* throw
		return;
	}

	//--- TEMP TEST
	if (new_dir[2] <= 0.0f)
	{
		new_dir[2] += 0.0f - new_dir[2];
	}

	knockback = 0.2f;

	if (knockback > 0.3)
	{
		knockback = 0.3f;
	}
	//--- TEMP TEST

	if (targ && targ->physicsBounce > 0) //override the mass
		mass = targ->physicsBounce;
	else
		mass = 250;

	if (g_gravity->value > 0)
	{
		VectorScale(new_dir, g_knockback->value * knockback / mass * 10.9, kvel);
		kvel[2] = new_dir[2] * (g_knockback->value * knockback) / mass;
	}
	else
	{
		VectorScale(new_dir, g_knockback->value * knockback / mass, kvel);
	}

	if (targ && targ->client)
	{
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);
	}
	else if (targ && targ->s.pos.trType != TR_STATIONARY && targ->s.pos.trType != TR_LINEAR_STOP && targ->s.pos.trType
		!= TR_NONLINEAR_STOP)
	{
		VectorAdd(targ->s.pos.trDelta, kvel, targ->s.pos.trDelta);
		VectorCopy(targ->currentOrigin, targ->s.pos.trBase);
		targ->s.pos.trTime = level.time;
	}

	// set the timer so that the other client can't cancel
	// out the movement immediately
	if (targ && targ->client && !targ->client->ps.pm_time)
	{
		int t = knockback;
		if (t > 0.3)
		{
			t = 0.3f;
		}
		targ->client->ps.pm_time = t;
		targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
}
#endif

static int G_CheckForLedge(const gentity_t * self, vec3_t fall_check_dir, const float check_dist)
{
	//racc - this function checks to see if there is a ledge/cliff/empty in fallCheckDir @ checkDist away from the player.
	//This also checks to see if there's a clear path between the player and the point from which the fall check is made.
	//Returns the length of the drop.
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr;

	VectorMA(self->SHR_currentOrigin, check_dist, fall_check_dir, end);
	//Should have clip brushes masked out by now and have bbox resized to death size
	SHR_Trace(&tr, self->SHR_currentOrigin, self->SHR_mins, self->SHR_maxs, end, self->s.number, self->clipmask);
	if (tr.allsolid || tr.startsolid)
	{
		return 0;
	}
	VectorCopy(tr.endpos, start);
	VectorCopy(start, end);
	end[2] -= 256;

	SHR_Trace(&tr, start, self->SHR_mins, self->SHR_maxs, end, self->s.number, self->clipmask);
	if (tr.allsolid || tr.startsolid)
	{
		return 0;
	}
	if (tr.fraction >= 1.0)
	{
		return start[2] - tr.endpos[2];
	}
	return 0;
}

#ifdef SP_GAME
static void G_FriendlyFireReaction(const gentity_t * self, const gentity_t * other, const int dflags)
{
	if (!player->client->ps.viewEntity || other->s.number != player->client->ps.viewEntity)
	{
		//hit by a teammate
		if (other != self->enemy && self != other->enemy)
		{
			//we weren't already enemies
			if (self->enemy || other->enemy || other->s.number && other->s.number != player->client->ps.viewEntity)
			{
				//if one of us actually has an enemy already, it's okay, just an accident OR wasn't hit by player or someone controlled by player OR player hit ally and didn't get 25% chance of getting mad (FIXME:accumulate anger+base on diff?)
				return;
			}
			if (self->NPC && !other->s.number) //should be assumed, but...
			{
				//dammit, stop that!
				if (!(dflags & DAMAGE_RADIUS))
				{
					//if it's radius damage, ignore it
					if (self->NPC->ffireDebounce < level.time)
					{
						//FIXME: way something?  NEED DIALOGUE
						self->NPC->ffireCount++;
						self->NPC->ffireDebounce = level.time + 500;
					}
				}
			}
		}
	}
}

float damageModifier[HL_MAX] =
{
	1.0f, //HL_NONE,
	0.25f, //HL_FOOT_RT,
	0.25f, //HL_FOOT_LT,
	0.75f, //HL_LEG_RT,
	0.75f, //HL_LEG_LT,
	1.0f, //HL_WAIST,
	1.0f, //HL_BACK_RT,
	1.0f, //HL_BACK_LT,
	1.0f, //HL_BACK,
	1.0f, //HL_CHEST_RT,
	1.0f, //HL_CHEST_LT,
	1.0f, //HL_CHEST,
	0.5f, //HL_ARM_RT,
	0.5f, //HL_ARM_LT,
	0.25f, //HL_HAND_RT,
	0.25f, //HL_HAND_LT,
	1.0f, //HL_HEAD,
	1.0f, //HL_GENERIC1,
	1.0f, //HL_GENERIC2,
	1.0f, //HL_GENERIC3,
	1.0f, //HL_GENERIC4,
	1.0f, //HL_GENERIC5,
	1.0f, //HL_GENERIC6,
};

void G_TrackWeaponUsage(const gentity_t * self, const gentity_t * inflictor, const int add, const int mod)
{
	if (!self || !self->client || self->s.number)
	{
		//player only
		return;
	}
	int weapon = WP_NONE;
	//FIXME: need to check the MOD to find out what weapon (if *any*) actually did the killing
	if (inflictor && !inflictor->client && mod != MOD_SABER && inflictor->lastEnemy && inflictor->lastEnemy != self)
	{
		//a missile that was reflected, ie: not owned by me originally
		if (inflictor->owner == self && self->s.weapon == WP_SABER)
		{
			//we reflected it
			weapon = WP_SABER;
		}
	}
	if (weapon == WP_NONE)
	{
		switch (mod)
		{
		case MOD_SABER:
			weapon = WP_SABER;
			break;
		case MOD_BRYAR:
		case MOD_BRYAR_ALT:
			weapon = WP_JAWA;
			weapon = WP_SBD_BLASTER;
			weapon = WP_BRYAR_PISTOL;
			break;
		case MOD_BLASTER:
		case MOD_BLASTER_ALT:
			weapon = WP_BLASTER;
			weapon = WP_THEFIRSTORDER;
			weapon = WP_CLONECARBINE;
			break;
		case MOD_CLONERIFLE:
		case MOD_CLONERIFLE_ALT:
			weapon = WP_CLONERIFLE;
			break;
		case MOD_REBELBLASTER:
		case MOD_REBELBLASTER_ALT:
			weapon = WP_REBELBLASTER;
			break;
		case MOD_CLONECOMMANDO:
		case MOD_CLONECOMMANDO_ALT:
			weapon = WP_CLONECOMMANDO;
			break;
		case MOD_Z6_ROTARY_CANNON:
			weapon = WP_Z6_ROTARY_CANNON;
			break;
		case MOD_REBELRIFLE:
		case MOD_REBELRIFLE_ALT:
			weapon = WP_REBELRIFLE;
			break;
		case MOD_REY:
		case MOD_REY_ALT:
			weapon = WP_REY;
			break;
		case MOD_CLONEPISTOL:
		case MOD_CLONEPISTOL_ALT:
			weapon = WP_CLONEPISTOL;
			break;
		case MOD_JANGO:
		case MOD_JANGO_ALT:
			weapon = WP_JANGO;
			break;
		case MOD_BOBA:
		case MOD_BOBA_ALT:
			weapon = WP_BOBA;
			break;
		case MOD_DISRUPTOR:
		case MOD_SNIPER:
			weapon = WP_DISRUPTOR;
			break;
		case MOD_BOWCASTER:
		case MOD_BOWCASTER_ALT:
			weapon = WP_BOWCASTER;
			break;
		case MOD_REPEATER:
		case MOD_REPEATER_ALT:
			weapon = WP_REPEATER;
			break;
		case MOD_DEMP2:
		case MOD_DEMP2_ALT:
			weapon = WP_DEMP2;
			break;
		case MOD_FLECHETTE:
		case MOD_FLECHETTE_ALT:
			weapon = WP_FLECHETTE;
			break;
		case MOD_ROCKET:
		case MOD_ROCKET_ALT:
			weapon = WP_ROCKET_LAUNCHER;
			break;
		case MOD_CONC:
		case MOD_CONC_ALT:
			weapon = WP_CONCUSSION;
			break;
		case MOD_THERMAL:
		case MOD_THERMAL_ALT:
			weapon = WP_THERMAL;
			break;
		case MOD_DETPACK:
			weapon = WP_DET_PACK;
			break;
		case MOD_LASERTRIP:
		case MOD_LASERTRIP_ALT:
			weapon = WP_TRIP_MINE;
			break;
		case MOD_MELEE:
			if (self->s.weapon == WP_STUN_BATON)
			{
				weapon = WP_STUN_BATON;
			}
			else if (self->s.weapon == WP_MELEE)
			{
				weapon = WP_MELEE;
			}
			break;
		default:;
		}
	}
	if (weapon != WP_NONE)
	{
		self->client->sess.missionStats.weaponUsed[weapon] += add;
	}
}

static qboolean G_NonLocationSpecificDamage(const int means_of_death)
{
	if (means_of_death == MOD_EXPLOSIVE
		|| means_of_death == MOD_REPEATER_ALT
		|| means_of_death == MOD_FLECHETTE_ALT
		|| means_of_death == MOD_ROCKET
		|| means_of_death == MOD_ROCKET_ALT
		|| means_of_death == MOD_CONC
		|| means_of_death == MOD_THERMAL
		|| means_of_death == MOD_THERMAL_ALT
		|| means_of_death == MOD_DETPACK
		|| means_of_death == MOD_LASERTRIP
		|| means_of_death == MOD_LASERTRIP_ALT
		|| means_of_death == MOD_MELEE
		|| means_of_death == MOD_FORCE_GRIP
		|| means_of_death == MOD_KNOCKOUT
		|| means_of_death == MOD_CRUSH
		|| means_of_death == MOD_EXPLOSIVE_SPLASH
		|| means_of_death == MOD_DESTRUCTION)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean G_ImmuneToGas(const gentity_t * ent)
{
	if (!ent || !ent->client)
	{
		//only effects living clients
		return qtrue;
	}
	if (ent->s.weapon == WP_NOGHRI_STICK //assumes user is immune
		|| ent->client->NPC_class == CLASS_HAZARD_TROOPER
		|| ent->client->NPC_class == CLASS_ATST
		|| ent->client->NPC_class == CLASS_GONK
		|| ent->client->NPC_class == CLASS_SAND_CREATURE
		|| ent->client->NPC_class == CLASS_INTERROGATOR
		|| ent->client->NPC_class == CLASS_MARK1
		|| ent->client->NPC_class == CLASS_MARK2
		|| ent->client->NPC_class == CLASS_GALAKMECH
		|| ent->client->NPC_class == CLASS_MOUSE
		|| ent->client->NPC_class == CLASS_PROBE // droid
		|| ent->client->NPC_class == CLASS_PROTOCOL // droid
		|| ent->client->NPC_class == CLASS_R2D2 // droid
		|| ent->client->NPC_class == CLASS_R5D2 // droid
		|| ent->client->NPC_class == CLASS_REMOTE
		|| ent->client->NPC_class == CLASS_SEEKER // droid
		|| ent->client->NPC_class == CLASS_SENTRY
		|| ent->client->NPC_class == CLASS_SWAMPTROOPER
		|| ent->client->NPC_class == CLASS_TUSKEN
		|| ent->client->NPC_class == CLASS_BOBAFETT
		|| ent->client->NPC_class == CLASS_MANDALORIAN
		|| ent->client->NPC_class == CLASS_JANGO
		|| ent->client->NPC_class == CLASS_JANGODUAL
		|| ent->client->NPC_class == CLASS_ROCKETTROOPER
		|| ent->client->NPC_class == CLASS_SABER_DROID
		|| ent->client->NPC_class == CLASS_ASSASSIN_DROID
		|| ent->client->NPC_class == CLASS_DROIDEKA
		|| ent->client->NPC_class == CLASS_HAZARD_TROOPER
		|| ent->client->NPC_class == CLASS_VEHICLE)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean G_IsJediClass(const gclient_t * client)
{
	if (!client)
	{
		return qfalse;
	}
	switch (client->NPC_class)
	{
	case CLASS_ALORA:
	case CLASS_DESANN:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_REBORN:
	case CLASS_BOC:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_VADER:
	case CLASS_SITHLORD:
	case CLASS_GALEN:
	case CLASS_YODA:
	case CLASS_AHSOKA:
	case CLASS_PROJECTION:
	case CLASS_JEDIMASTER:
	case CLASS_GROGU:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean NPC_IsNotDismemberable(const gentity_t * self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_HOWLER:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_WAMPA:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MINEMONSTER:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_ROCKETTROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
	case CLASS_PROJECTION:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

/*
============
T_Damage

targ		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: targ=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted
knockback	force to be applied against targ as a result of the damage

inflictor, attacker, dir, and point can be NULL for environmental effects

dflags		these flags are used to control how T_Damage works
	DAMAGE_RADIUS			damage was indirect (from a nearby explosion)
	DAMAGE_NO_ARMOR			armor does not protect from this damage
	DAMAGE_NO_KNOCKBACK		do not affect velocity, just view angles
	DAMAGE_NO_PROTECTION	kills godmode, armor, everything
	DAMAGE_NO_HIT_LOC		Damage not based on hit location
============
*/

// Impact-driven deaths (Jace 2026-11-04): the killing blow throws the body along the hit, as hard as the weapon hits.
// Explosions throw it high and far, heavy shots and kicks knock it back; plain blaster bolts and the saber don't
// (their death anims play: saber kills never throw, Jace). Strong enough to start the ragdoll in the air. g_deathImpulse scales it
// (1 = default, 0 = off). Big creatures, vehicles and droids keep their death anims.
extern int g_deathImpulseRagTime[MAX_GENTITIES]; // g_main.cpp (Jace 2026-11-04)
#else
static void G_ApplyVehicleOtherKiller(const gentity_t * targ, const gentity_t * inflictor, const gentity_t * attacker,
	const int mod,
	const qboolean vehicle_dying)
{
	if (targ && targ->client && attacker)
	{
		if (targ->client->ps.otherKillerDebounceTime > level.time)
		{
			//wait a minute, I already have a last damager
			if (targ->health < 0
				|| targ->m_pVehicle && targ->m_pVehicle->m_iRemovedSurfaces)
			{
				//already dying?  don't let credit transfer to anyone else
				return;
			}
			//otherwise, still alive, so, fine, use this damager...
		}

		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 25000;
		targ->client->ps.otherKillerDebounceTime = level.time + 25000;
		targ->client->otherKillerMOD = mod;
		if (inflictor && !Q_stricmp("vehicle_proj", inflictor->classname))
		{
			targ->client->otherKillerVehWeapon = inflictor->s.otherentityNum2 + 1;
			targ->client->otherKillerWeaponType = inflictor->s.weapon;
		}
		else
		{
			targ->client->otherKillerVehWeapon = 0;
			targ->client->otherKillerWeaponType = WP_NONE;
		}
		if (vehicle_dying)
		{
			//propogate otherkiller down to pilot and passengers so that proper credit is given if they suicide or eject...
			if (targ->m_pVehicle)
			{
				if (targ->m_pVehicle->m_pPilot)
				{
					const gentity_t* pilot = &g_entities[targ->m_pVehicle->m_pPilot->s.number];
					if (pilot->client)
					{
						pilot->client->ps.otherKiller = targ->client->ps.otherKiller;
						pilot->client->ps.otherKillerTime = targ->client->ps.otherKillerTime;
						pilot->client->ps.otherKillerDebounceTime = targ->client->ps.otherKillerDebounceTime;
						pilot->client->otherKillerMOD = targ->client->otherKillerMOD;
						pilot->client->otherKillerVehWeapon = targ->client->otherKillerVehWeapon;
						pilot->client->otherKillerWeaponType = targ->client->otherKillerWeaponType;
					}
				}
				for (int passNum = 0; passNum < targ->m_pVehicle->m_iNumPassengers; passNum++)
				{
					const gentity_t* pass = &g_entities[targ->m_pVehicle->m_ppPassengers[passNum]->s.number];
					if (pass->client)
					{
						pass->client->ps.otherKiller = targ->client->ps.otherKiller;
						pass->client->ps.otherKillerTime = targ->client->ps.otherKillerTime;
						pass->client->ps.otherKillerDebounceTime = targ->client->ps.otherKillerDebounceTime;
						pass->client->otherKillerMOD = targ->client->otherKillerMOD;
						pass->client->otherKillerVehWeapon = targ->client->otherKillerVehWeapon;
						pass->client->otherKillerWeaponType = targ->client->otherKillerWeaponType;
					}
				}
			}
		}
	}
}

/*
============
G_Damage

targ		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: targ=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted
knockback	force to be applied against targ as a result of the damage

inflictor, attacker, dir, and point can be NULL for environmental effects

dflags		these flags are used to control how G_Damage works
	DAMAGE_RADIUS			damage was indirect (from a nearby explosion)
	DAMAGE_NO_ARMOR			armor does not protect from this damage
	DAMAGE_NO_KNOCKBACK		do not affect velocity, just view angles
	DAMAGE_NO_PROTECTION	kills godmode, armor, everything
	DAMAGE_HALF_ABSORB		half shields, half health
	DAMAGE_HALF_ARMOR_REDUCTION		Any damage that shields incur is halved
============
*/

int gPainMOD = 0;
int gPainHitLoc = -1;
vec3_t gPainPoint;

// as SP's G_ImmuneToGas: whoever holds the noghri stick (its own gas), droids, machines and the armoured or masked
static qboolean G_ImmuneToGas(const gentity_t * ent)
{
	if (!ent->client)
	{
		return qtrue; // only affects living clients
	}
	if (ent->client->ps.weapon == WP_NOGHRI_STICK)
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_SAND_CREATURE:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SWAMPTROOPER:
	case CLASS_TUSKEN:
	case CLASS_CLONETROOPER:
	case CLASS_BOBAFETT:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_HAZARD_TROOPER:
	case CLASS_SBD:
	case CLASS_VEHICLE:
	case CLASS_MANDALORIAN:
		return qtrue;
	default:
		break;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		// players and bots: the same, by their class
		switch (ent->client->pers.botclass)
		{
		case BCLASS_GONK:
		case BCLASS_MOUSE:
		case BCLASS_PROTOCOL:
		case BCLASS_R2D2:
		case BCLASS_R5D2:
		case BCLASS_GALAKMECH:
		case BCLASS_SWAMPTROOPER:
		case BCLASS_TUSKEN_RAIDER:
		case BCLASS_TUSKEN_SNIPER:
		case BCLASS_CLONETROOPER:
		case BCLASS_BOBAFETT:
		case BCLASS_MANDOLORIAN:
		case BCLASS_MANDOLORIAN1:
		case BCLASS_MANDOLORIAN2:
		case BCLASS_ROCKETTROOPER:
		case BCLASS_SABER_DROID:
		case BCLASS_ASSASSIN_DROID:
		case BCLASS_DROIDEKA:
		case BCLASS_HAZARDTROOPER:
		case BCLASS_SBD:
			return qtrue;
		default:
			break;
		}
	}
	return qfalse;
}
#endif

// Impact-driven deaths (Jace 2026-11-04): the killing blow throws the body along the hit, as hard as the weapon hits.
// Explosions throw it high and far, heavy shots and kicks knock it back; plain blaster bolts and the saber don't
// (their death anims play: saber kills never throw, Jace). Strong enough to start the ragdoll in the air. g_deathImpulse scales it
// (1 = default, 0 = off). Big creatures, vehicles and droids keep their death anims.
static void G_DeathImpulse(gentity_t * targ, const gentity_t * inflictor, const vec3_t dir, const int damage,
	const int dflags, const int mod)
{
#ifdef SP_GAME
	static cvar_t* g_deathImpulse = nullptr;
	float speed = 0.0f, lift = 0.0f;
	vec3_t d = { 0 }, push = { 0 };

	if (!g_deathImpulse)
	{
		g_deathImpulse = gi.cvar("g_deathImpulse", "1", CVAR_ARCHIVE);
	}
	if (!targ || !targ->client || g_deathImpulse->value <= 0.0f || G_IsRidingVehicle(targ)
		|| G_RagDollDisallowedClass(targ->client->NPC_class))
	{
		return;
	}
	switch (targ->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE: case CLASS_REMOTE:
	case CLASS_GALAKMECH:
		return;
	default:
		break;
	}
	switch (mod)
	{
	case MOD_ROCKET: case MOD_ROCKET_ALT: case MOD_THERMAL: case MOD_THERMAL_ALT: case MOD_DETPACK:
	case MOD_LASERTRIP: case MOD_LASERTRIP_ALT: case MOD_CONC: case MOD_REPEATER_ALT: case MOD_FLECHETTE_ALT:
	case MOD_EXPLOSIVE: case MOD_EXPLOSIVE_SPLASH: case MOD_ENERGY_SPLASH:
#else
	float speed = 0.0f, lift = 0.0f;
	vec3_t d = { 0 }, push = { 0 };

	if (!targ || !targ->client || g_deathImpulse.value <= 0.0f || targ->client->ps.m_iVehicleNum)
	{
		return;
	}
	switch (targ->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE:
	case CLASS_GONK: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_SENTRY: case CLASS_INTERROGATOR: case CLASS_MARK1: case CLASS_MARK2:
	case CLASS_REMOTE: case CLASS_GALAKMECH:
		return;
	default:
		break;
	}
	switch (mod)
	{
	case MOD_ROCKET: case MOD_ROCKET_SPLASH: case MOD_ROCKET_HOMING: case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL: case MOD_THERMAL_SPLASH: case MOD_TRIP_MINE_SPLASH: case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH: case MOD_CONC: case MOD_REPEATER_ALT: case MOD_REPEATER_ALT_SPLASH:
	case MOD_FLECHETTE_ALT_SPLASH: case MOD_VEH_EXPLOSION:
#endif
		speed = 240.0f + 1.5f * damage; // explosions (softer, Jace 2026-11-04)
		if (speed > 380.0f) speed = 380.0f;
		lift = 170.0f;
		break;
#ifdef SP_GAME
	case MOD_SNIPER: case MOD_CONC_ALT: case MOD_BOWCASTER: case MOD_BOWCASTER_ALT: case MOD_FLECHETTE:
#else
	case MOD_DISRUPTOR_SNIPER: case MOD_CONC_ALT: case MOD_BOWCASTER: case MOD_FLECHETTE:
#endif
		speed = 260.0f; // heavy shots
		lift = 100.0f;
		break;
	case MOD_MELEE:
		if (damage >= 15) { speed = 240.0f; lift = 90.0f; } // kicks, not punches
		break;
	default:
		break;
	}
	if (dflags & DAMAGE_EXTRA_KNOCKBACK && speed < 280.0f)
	{
		speed = 280.0f;
		lift = lift < 110.0f ? 110.0f : lift;
	}
	if (speed <= 0.0f)
	{
		return;
	}
	if (dir && VectorLengthSquared(dir) > 0.0f)
	{
		VectorCopy(dir, d);
	}
	else if (inflictor && inflictor != targ)
	{
		VectorSubtract(targ->SHR_currentOrigin, inflictor->SHR_currentOrigin, d);
	}
	else
	{
		return;
	}
	d[2] = 0.0f;
	if (VectorNormalize(d) <= 0.0f)
	{
		VectorClear(d); // straight below / above: lift only
	}
#ifdef SP_GAME
	VectorScale(d, speed * g_deathImpulse->value, push);
	push[2] = lift * g_deathImpulse->value;
#else
	VectorScale(d, speed * g_deathImpulse.value, push);
	push[2] = lift * g_deathImpulse.value;
	if (targ->corpsePushUntil <= level.time)
	{
		targ->corpsePushUntil = level.time + CORPSE_PUSH_TIME;
	}
	if (!G_CorpsePushable(targ))
	{
		return;
	}
#endif
	// Jace 2026-11-04: the throw replaces the knockback G_Damage already gave the body (it was added on top of it)
	targ->client->ps.velocity[0] = push[0];
	targ->client->ps.velocity[1] = push[1];
	if (targ->client->ps.velocity[2] < push[2])
	{
		targ->client->ps.velocity[2] = push[2];
	}
	targ->client->ps.groundEntityNum = ENTITYNUM_NONE;
#ifdef SP_GAME
	g_deathImpulseRagTime[targ->s.number] = level.time + 500; // G_RagDoll starts the ragdoll (it is slower than 400 now)
	}

qboolean G_NPCDownInstead(gentity_t * targ, int mod); // (below, 2026-12-17)
void G_Damage(gentity_t * targ, gentity_t * inflictor, gentity_t * attacker, const vec3_t dir, const vec3_t point, int damage, int dflags, int mod, int hit_loc)
{
	gclient_t* client = nullptr;
	int take = 0;
	int asave = 0;
	int knockback = 0;
	vec3_t new_dir = {};
	qboolean already_dead = qfalse;
	float shield_absorbed = 0;

	if (!targ)
	{
		return; // targ is used unchecked below (targ->takedamage)
	}

	if (targ->client && (targ->client->ps.repulseChargeStart || targ->client->ps.forcePowersActive & 1 << FP_DARK_STASIS) && mod != MOD_TRIGGER_HURT && mod != MOD_SUICIDE
		&& mod != MOD_CRUSH)
	{
		return; // charging Force Repulse (2026-10-12) or Dark Stasis active (2026-10-27): invincible, no knockback, DH
	}

	if (G_FourArmSpinBlocksSaber(targ, attacker, point, mod))
	{
		return; // (2026-12-26) General Grievous' held spin with four sabers: no blade gets through from the front
	}

	if (mod == MOD_SABER && targ && targ->client && targ->client->ps.stats[STAT_SABER_BREAK_SAFE] > level.time)
	{
		// just had the saber staff break (stagger / knockdown): half saber damage
		damage = (damage + 1) / 2;
	}

	if (!targ->takedamage)
	{
		if (targ->client //client
			&& targ->client->NPC_class == CLASS_SAND_CREATURE //sand creature
			&& targ->activator //something in our mouth
			&& targ->activator == inflictor) //inflictor of damage is the thing in our mouth
		{
			//being damaged by the thing in our mouth, allow the damage
		}
		else
		{
			return;
		}
	}

	if (g_SerenityJediEngineMode->integer == 2)
	{
		//Advanced MD Mode
		if ((mod == MOD_BRYAR_ALT || mod == MOD_SEEKER || mod == MOD_DEMP2) && targ && targ->inuse && targ->client)
		{
			//it acts like a stun hit
			int stun_damage = (float)(inflictor->s.generic1) / BRYAR_MAX_CHARGE * 7;

			WP_ForcePowerDrain(targ, FP_ABSORB, 20);

			targ->client->ps.saberFatigueChainCount += stun_damage;

			// I guess always do 10 points of damage...feel free to tweak as needed
			if (damage < 10)
			{
				//ignore piddly little damage
				damage = 0;
			}
			else if (damage >= 10)
			{
				damage = 10;
#else
	targ->client->ps.eFlags |= EF_RAG; // the client ragdoll starts
			}

/*
SP's rage, protect and absorb (its half of G_Damage, where they cost nothing by being hit): rage takes away a half, three
quarters or five sixths, protect a quarter, a half or three quarters of all but the Force, absorb the same of a destruction.
*/
static int G_ForceProtectedSP(const gentity_t * targ, const gentity_t * inflictor, const gentity_t * attacker, int damage, const int mod)
{
	playerState_t* ps = &targ->client->ps;
	const qboolean destruction = inflictor && inflictor->s.powerups & 1 << PW_FORCE_PROJECTILE ? qtrue : qfalse;

	if (destruction && targ->s.number >= MAX_CLIENTS && targ->s.weapon == WP_SABER)
	{
		damage = (int)(damage * (1.0f - 0.2f * Com_Clampi(0, 3, ps->fd.forcePowerLevel[FP_SABER_DEFENSE])));
	}
	if (ps->fd.forcePowersActive & 1 << FP_RAGE)
	{
		damage /= 2 * Q_max(ps->fd.forcePowerLevel[FP_RAGE], 1);
	}
	if (ps->fd.forcePowersActive & 1 << FP_PROTECT && !destruction)
	{
		qboolean helps = qtrue;

		switch (mod)
		{
		case MOD_CRUSH: // (an AT-ST crushes him all the same)
			helps = attacker && attacker->client ? qfalse : qtrue;
			break;
		case MOD_FALLING: // (nor does it help somebody who falls to his death)
			helps = targ->NPC && targ->NPC->aiFlags & NPCAI_DIE_ON_IMPACT ? qfalse : qtrue;
			break;
		case MOD_UNKNOWN:
		case MOD_FORCE_DARK:
		case MOD_FORCE_LIGHTNING:
		case MOD_BURNING:
		case MOD_GAS:
		case MOD_TELEFRAG:
		case MOD_SUICIDE:
		case MOD_TARGET_LASER:
		case MOD_TRIGGER_HURT:
		case MOD_TEAM_CHANGE:
			helps = qfalse;
			break;
		default:
			break;
		}
		if (helps)
		{
			const int lvl = Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, ps->fd.forcePowerLevel[FP_PROTECT]);

			damage = damage <= 1 ? 0 : (int)ceil(damage * (1.0f - 0.25f * lvl));
			if (targ->client->forcePowerSoundDebounce < level.time)
			{
				G_PreDefSound(targ->client->ps.origin, PDSOUND_PROTECTHIT);
				targ->client->forcePowerSoundDebounce = level.time + 400;
			}
		}
	}
	if (ps->fd.forcePowersActive & 1 << FP_ABSORB && destruction)
	{
		const int lvl = Com_Clampi(FORCE_LEVEL_1, FORCE_LEVEL_3, ps->fd.forcePowerLevel[FP_ABSORB]);

		damage = (int)(damage * (lvl > FORCE_LEVEL_2 ? 0.1f : lvl > FORCE_LEVEL_1 ? 0.25f : 0.5f));
	}
	return damage;
}

// (2026-12-27) SP's factors of the ion gun for droids. There they count before the armour takes its part, in MP they came
// after it, so a droid's shield swallowed much more of a shot
static int G_IonDamageSP(const gclient_t * client, const int damage)
{
	switch (client->NPC_class)
	{
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
		return damage * 7;
	case CLASS_GONK:
	case CLASS_MOUSE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
		return damage * 14;
	case CLASS_PROBE:
	case CLASS_INTERROGATOR:
		return damage * 35;
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_SENTRY:
	case CLASS_ATST:
		return damage * 5;
	default:
		return damage;
	}
}

// whose side he is on; somebody a player steers is on the player's
static npcteam_t G_DamageSide(const gentity_t * ent)
{
	const gentity_t* user = G_ViewEntityController(ent);

	return user ? user->client->playerTeam : ent->client->playerTeam;
}

/*
(2026-12-27) Missions, as SP (its half of G_Damage, "two clients"): he is on the attacker's side and loses no health. NPCs of
one side never hurt each other, an ally hurts a player only when he means him, a player's blast hurts no ally (a direct hit
does). The shield loses its part all the same and he feels the hit, as there. Players among themselves, vehicles and what an
NPC does to himself on purpose (AI_Seeker.c, the scripts): as before.
*/
static qboolean G_MissionFriendSpared(const gentity_t * targ, const gentity_t * attacker, const int dflags)
{
	const qboolean blast = dflags & DAMAGE_RADIUS && !(dflags & DAMAGE_IGNORE_TEAM) ? qtrue : qfalse;
	const qboolean targ_plays = targ->s.number < MAX_CLIENTS ? qtrue : qfalse;
	const qboolean attacker_plays = attacker && attacker->s.number < MAX_CLIENTS ? qtrue : qfalse;
	npcteam_t side = NPCTEAM_FREE;

	if (level.gametype != GT_SINGLE_PLAYER || !attacker || !targ->client || !attacker->client || (targ_plays && attacker_plays)
		|| (targ == attacker && !blast)
		|| targ->client->NPC_class == CLASS_VEHICLE || attacker->client->NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	side = G_DamageSide(targ);
	if (side != G_DamageSide(attacker) || side == NPCTEAM_SOLO
		|| (side == NPCTEAM_FREE && (targ_plays || attacker_plays))) // (an evil player has no allies)
	{
		return qfalse;
	}
	if (side == NPCTEAM_PLAYER && targ_plays)
	{
		return attacker->enemy != targ ? qtrue : qfalse; // by accident
	}
	if (side == NPCTEAM_PLAYER && attacker_plays)
	{
		return blast;
	}
	return qtrue;
}

/*
(2026-12-27) Missions, as SP: PW_INVINCIBLE alone keeps all harm from him that heeds protection - Tavion while the sword of Marka
Ragnos fills her up and ten seconds more, Rosh and the twins while they heal him, a player while the Force slows his fall. MP drew
the glow around them and hurt them all the same (only god mode helped).
*/
static qboolean G_UntouchableSP(const gentity_t * targ)
{
	const gclient_t* client = targ->client;

	if (!client || client->ps.powerups[PW_INVINCIBLE] <= level.time)
	{
		return qfalse;
	}
	if (targ->s.eType == ET_NPC)
	{
		return NPC_UseSPParms();
	}
	// (the protection after a respawn glows as well, but has its own rule, EF_INVULNERABLE: it ends with his first shot)
	return bg_spForce && level.time - client->respawnTime >= g_spawnInvulnerability.integer ? qtrue : qfalse;
}

/*
(2026-12-27) SP's PM_InOnGroundAnim: he lies flat. MP's own counts all of the fall and all of the way up, and who is still falling
over or half up again is pushed on in SP.
*/
static qboolean G_LiesFlatSP(const gentity_t * targ)
{
	const playerState_t* ps = &targ->client->ps;

	switch (ps->legsAnim)
	{
	case BOTH_DEAD1:
	case BOTH_DEAD2:
	case BOTH_DEAD3:
	case BOTH_DEAD4:
	case BOTH_DEAD5:
	case BOTH_DEADFORWARD1:
	case BOTH_DEADBACKWARD1:
	case BOTH_DEADFORWARD2:
	case BOTH_DEADBACKWARD2:
	case BOTH_LYINGDEATH1:
	case BOTH_LYINGDEAD1:
	case BOTH_SLEEP1:
		return qtrue;
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_LK_DL_ST_T_SB_1_L:
	case BOTH_RELEASED:
		return ps->legsTimer < 500 ? qtrue : qfalse;
	case BOTH_PLAYER_PA_3_FLY:
		return ps->legsTimer < 300 ? qtrue : qfalse;
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		return ps->legsTimer > BG_AnimLength(targ->localAnimIndex, (animNumber_t)ps->legsAnim) - 400 ? qtrue : qfalse;
	default:
		return qfalse;
	}
}

void G_Damage(gentity_t * targ, gentity_t * inflictor, gentity_t * attacker, vec3_t dir, vec3_t point, int damage,
	int dflags, int mod)
{
	gclient_t* client = NULL;
	int take = 0;
	int asave = 0;
	int knockback = 0;
	float shield_absorbed = 0;
	vec3_t new_dir = { 0 };

	if (!targ)
		return;

	if (mod != MOD_SABER && s_saberSliceHit.victim == targ->s.number)
	{
		// 2026-11-10: something other than a saber hurts the body just after a saber hit: a kill now is not a saber
		// kill, so no saber slice (replaces the lasthurt_mod test in G_SaberSlice)
		s_saberSliceHit.victim = ENTITYNUM_NONE;
	}

	if (targ->client && (targ->client->repulseChargeStart || targ->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION)) && mod != MOD_TRIGGER_HURT && mod != MOD_SUICIDE
		&& mod != MOD_CRUSH && mod != MOD_TELEFRAG)
	{
		return; // charging Force Repulse (2026-10-12) or Dark Stasis active (2026-10-27): invincible, no knockback, DH
	}

	if (G_FourArmSpinBlocksSaber(targ, attacker, point, mod))
	{
		return; // (2026-12-26) General Grievous' held spin with four sabers: no blade gets through from the front
	}

	if (mod == MOD_GAS)
	{
		if (G_ImmuneToGas(targ))
		{
			return;
		}
		if (BG_MissionWeaponsSP())
		{
			dflags |= DAMAGE_NO_ARMOR; // (2026-12-26) as SP: a shield doesn't help against gas. A Noghri's cloud only took from it
		}
	}

	if (mod == MOD_SABER && targ->client && targ->client->saberBreakSafeTime > level.time)
	{
		// breakable saber staffs: saber damage is halved for a moment after the staff breaks
		damage = (damage + 1) / 2;
	}

	// Jace 2026-12-01: the saber does not push bodies (as SP, where saber damage is always DAMAGE_NO_KNOCKBACK):
	// every frame of a swing through a corpse added at least 150 and threw it across the room
	if (dir && damage > 0 && mod != MOD_SABER && !(dflags & DAMAGE_NO_KNOCKBACK) && G_CorpsePushable(targ))
	{// ragdoll: hits push the body (shots, explosions, kicks)
		vec3_t push = { 0 };
		const float strength = damage * 6.0f < 150.0f ? 150.0f : damage * 6.0f > 450.0f ? 450.0f : damage * 6.0f;
		VectorNormalize2(dir, push);
		VectorScale(push, strength, push);
		push[2] += strength * 0.3f;
		G_PushCorpse(targ, push);
	}

	if (targ && targ->damageRedirect)
	{
		G_Damage(&g_entities[targ->damageRedirectTo], inflictor, attacker, dir, point, damage, dflags, mod);
		return;
	}

	if (mod == MOD_DEMP2 && targ && targ->inuse && targ->client)
	{
		if (targ->client->ps.electrifyTime < level.time)
		{
			//electrocution effect
			if (targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE &&
				targ->m_pVehicle && (targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER || targ->m_pVehicle->
					m_pVehicleInfo->type == VH_WALKER))
			{
				//do some extra stuff to speeders/walkers
				targ->client->ps.electrifyTime = level.time + Q_irand(3000, 4000);
			}
			else if (targ->s.NPC_class != CLASS_VEHICLE && !BG_MissionWeaponsSP() //(SP: three seconds, below)
				|| targ->m_pVehicle && targ->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER)
			{
				//don't do this to fighters
				targ->client->ps.electrifyTime = level.time + Q_irand(300, 800);
			}
		}
	}

	if (G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!gSiegeRoundBegun)
	{
		//nothing can be damaged til the round starts.
		return;
	}

	if (!targ->takedamage)
	{
		return;
	}

	if (G_MissionFastSkip() && !(dflags & DAMAGE_NO_PROTECTION) && mod != MOD_FALLING
		&& (targ->s.number < MAX_CLIENTS && targ->client
			|| targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE && targ->m_pVehicle && targ->m_pVehicle->m_pPilot))
	{
		return; // (Missions: a cutscene runs on fast in co-op, the players are held behind a black screen, g_ICARUScb.c)
	}

	if (G_MissionSceneActorSafe(targ, attacker))
	{
		return; // (Missions: an actor of a cutscene that goes on without its camera, g_ICARUScb.c)
	}

	if (targ->flags & FL_SHIELDED && mod != MOD_SABER && !targ->client)
	{
		//magnetically protected, this thing can only be damaged by lightsabers
		return;
	}

	if ((mod == MOD_BRYAR_PISTOL_ALT || mod == MOD_SEEKER || mod == MOD_DEMP2) && targ && targ->inuse && targ->client)
	{
		//it acts like a stun hit
		int stun_damage = (float)(inflictor->s.generic1) / BRYAR_MAX_CHARGE * 7;

		WP_ForcePowerDrain(&targ->client->ps, FP_ABSORB, 20);

		targ->client->ps.saberFatigueChainCount += stun_damage;

		// I guess always do 10 points of damage...feel free to tweak as needed
		if (damage < (BG_MissionWeaponsSP() ? 10 : 5))
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (BG_MissionWeaponsSP())
		{
			damage = 10; // (2026-12-25) missions: SP's, above
		}
		else if (damage >= 25)
		{
			damage = 25;
#endif
		}

		if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY || targ->client->ps.SHR_forcePower < 50)
		{
			//knockdown
			G_Knockdown(targ, attacker, dir, 50, qtrue);
		}
		else if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT && !PM_InKnockDown(&targ->client->ps))
		{
			//stumble
#ifdef SP_GAME
			AnimateStun(targ, attacker);
		}
		else
		{
			if (!PM_InKnockDown(&targ->client->ps))
			{
				NPC_SetAnim(targ, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
			AnimateStun(targ, attacker, point);
			}
		else
		{
			if (!PM_InKnockDown(&targ->client->ps))
			{
				G_SetAnim(targ, NULL, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD,
					100);
#endif
				targ->client->ps.SHR_torsoAnimTimer += 100;
				targ->client->ps.weaponTime = targ->client->ps.SHR_torsoAnimTimer;
			}
		}

#ifdef SP_GAME
		if (targ->client->ps.powerups[PW_SHOCKED] < level.time + 100)
		{
			// ... do the effect for a split second for some more feedback
			targ->s.powerups |= 1 << PW_SHOCKED;
			targ->client->ps.powerups[PW_SHOCKED] = level.time + 3000;
		}

		if (targ->client->ps.powerups[PW_SHOCKED] > level.time + 100)
		{
#else
		if (targ->client->ps.electrifyTime < level.time + 100)
		{
			// ... do the effect for a split second for some more feedback
			targ->client->ps.electrifyTime = level.time + 3000;
		}

		if (targ->client->ps.electrifyTime > level.time + 100 && BG_MissionWeaponsSP()
			&& (targ->s.eType == ET_NPC || targ->r.svFlags & SVF_BOT))
		{
			// in missions as SP: it goes on hurting for three seconds, and not only a player
			targ->client->stunDamage = 9;
			targ->client->stunTime = level.time + 1000;
		}
		else if (targ->client->ps.electrifyTime > level.time + 100 && !(targ->s.eType == ET_NPC || targ->r.svFlags &
			SVF_BOT))
		{
			gentity_t* tent = NULL;
#endif
			targ->client->stunDamage = 9;
			targ->client->stunTime = level.time + 1000;
#ifdef SP_GAME
			gentity_t* tent = G_TempEntity(targ->currentOrigin, EV_STUNNED);
			tent->owner = targ;
		}
		// (Jace 2026-11-04) the stun hit still does its damage (the 10 above): it returned here, so the DEMP2,
		// the charged pistol and the seeker did no damage at all to a character
		if (damage <= 0)
		{
			return;
		}
		}
		}

if (targ->health <= 0 && !targ->client)
{
	// allow corpses to be disintegrated
	if (mod != MOD_SNIPER && mod != MOD_PROJECTION_END || targ->flags & FL_DISINTEGRATED)
		return;
}

// if we are the player and we are locked to an emplaced gun, we have to reroute damage to the gun....sigh.
if (targ->s.eFlags & EF_LOCKED_TO_WEAPON
	&& targ->s.number == 0
	&& targ->owner
	&& !targ->owner->bounceCount //not an EWeb
	&& !(targ->owner->flags & FL_GODMODE))
{
	// swapping the gun into our place to absorb our damage
	targ = targ->owner;
}

if (targ->flags & FL_DINDJARIN
	&& mod != MOD_SABER
	&& mod != MOD_REPEATER_ALT
	&& mod != MOD_FLECHETTE_ALT
	&& mod != MOD_ROCKET
	&& mod != MOD_ROCKET_ALT
	&& mod != WP_NOGHRI_STICK
	&& mod != MOD_CONC_ALT
	&& mod != MOD_THERMAL
	&& mod != MOD_THERMAL_ALT
	&& mod != MOD_DEMP2
	&& mod != MOD_DEMP2_ALT
	&& mod != MOD_EXPLOSIVE
	&& mod != MOD_DETPACK
	&& mod != MOD_LASERTRIP
	&& mod != MOD_LASERTRIP_ALT
	&& mod != MOD_FORCE_GRIP
	&& mod != MOD_FORCE_LIGHTNING
	&& mod != MOD_FORCE_DRAIN
	&& mod != MOD_SEEKER
	&& mod != MOD_CONC)
{
#else
			tent = G_TempEntity(targ->r.currentOrigin, EV_STUNNED);
			tent->owner = targ;
			tent->s.owner = targ->s.number; // the cgame starts the stunned view for this client only (it reads s.owner)
}
		// (Jace 2026-11-04) the stun hit still does its damage (the 5 - 25 above): it returned here, so the DEMP2,
		// the charged pistol and the seeker did no damage at all to a character
		if (damage <= 0)
		{
			return;
		}
	}

	if (targ->client && targ->s.number < MAX_CLIENTS && targ->client->ps.emplacedIndex && level.gametype == GT_SINGLE_PLAYER)
	{
		gentity_t* gun = &g_entities[targ->client->ps.emplacedIndex];

		// (2026-12-27) missions, as SP: who sits in a gun's chair that can be shot to pieces takes no harm until it is, the chair
		// takes it for him (SP_emplaced_gun_chair: origin2[1] = a chair, genericValue14 = SP's VULNERABLE), and goes on doing so
		// as a wreck: it blows up three seconds after the last hit (emplaced_gun_die)
		if (gun->inuse && gun->s.origin2[1] > 0.5f && gun->genericValue14)
		{
			if (gun->health <= 0)
			{
				if (damage > 0 && gun->die)
				{
					gun->die(gun, inflictor, attacker, damage, mod);
				}
				return;
			}
			targ = gun;
		}
	}

	if (targ->flags & FL_DMG_BY_SABER_ONLY && mod != MOD_SABER)
	{
		//saber-only damage
		return;
	}

	if (targ->flags & FL_DINDJARIN
		&& mod != MOD_SABER
		&& mod != MOD_REPEATER_ALT
		&& mod != MOD_FLECHETTE_ALT_SPLASH
		&& mod != MOD_ROCKET
		&& mod != MOD_ROCKET_SPLASH
		&& mod != MOD_CONC_ALT
		&& mod != MOD_THERMAL
		&& mod != MOD_THERMAL_SPLASH
		&& mod != MOD_DEMP2
		&& mod != MOD_DEMP2_ALT
		&& mod != MOD_DET_PACK_SPLASH
		&& mod != MOD_TRIP_MINE_SPLASH
		&& mod != MOD_FORCE_LIGHTNING
		&& mod != MOD_FORCE_DARK
		&& mod != MOD_SEEKER
		&& mod != MOD_CONC)
	{
#endif
		if (damage < 10)
		{//ignore piddly little damage
			damage = 5;
		}
		else if (damage >= 10)
		{
			const int choice = Q_irand(0, 3);

			switch (choice)
			{
			case 0:
#ifdef SP_GAME
				damage = ceil(static_cast<float>(damage) * 0.60f);
				break;
			case 1:
				damage = ceil(static_cast<float>(damage) * 0.70f);
				break;
			case 2:
				damage = ceil(static_cast<float>(damage) * 0.80f);
				break;
			case 3:
				damage = ceil(static_cast<float>(damage));
				break;
			default:
				damage = ceil(static_cast<float>(damage));
				break;
			}
		}
	}

	if (targ->flags & FL_SHIELDED && mod != MOD_SABER && !targ->client)
	{
		//magnetically protected, this thing can only be damaged by lightsabers
		return;
	}

	if (targ->flags & FL_DMG_BY_SABER_ONLY && mod != MOD_SABER)
	{
		//can only be damaged by lightsabers (but no shield... yeah, it's redundant, but whattayagonnado?)
		return;
	}

	if (targ->flags & FL_DMG_BY_HEAVY_WEAP_ONLY && !(dflags & DAMAGE_HEAVY_WEAP_CLASS))
	{
		// can only be damaged by an heavy type weapon...but impacting missile was in the heavy weap class...so we just aren't taking damage from this missile
		return;
	}

	if (targ->svFlags & SVF_BBRUSH
		|| !targ->client && Q_stricmp("misc_model_breakable", targ->classname) == 0)
		//FIXME: flag misc_model_breakables?
	{
		//breakable brush or misc_model_breakable
		if (targ->NPC_targetname)
		{
#else
				damage = ceil(damage * (BG_MissionWeaponsSP() ? 0.60f : 0.25f)); // (2026-12-25) missions: SP's, above
				break;
			case 1:
			default:
				damage = ceil(damage * (BG_MissionWeaponsSP() ? 0.70f : 0.50f));
				break;
			case 2:
				damage = ceil(damage * (BG_MissionWeaponsSP() ? 0.80f : 0.75f));
				break;
			case 3:
				damage = ceil(damage * (BG_MissionWeaponsSP() ? 1.0f : 0.95f));
				break;
		}
	}
}

	if (targ->client)
	{
		//don't take damage when in a walker, or fighter
		//unless the walker/fighter is dead!!! -rww
		if (targ->client->ps.clientNum < MAX_CLIENTS && targ->client->ps.m_iVehicleNum)
		{
			gentity_t* veh = &g_entities[targ->client->ps.m_iVehicleNum];
			if (veh->m_pVehicle && veh->health > 0)
			{
				if (veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER ||
					veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
				{
					if (!(dflags & DAMAGE_NO_PROTECTION))
					{
						return;
					}
				}
			}
		}
	}

	if (level.gametype == GT_SINGLE_PLAYER && !targ->client && targ->NPC_targetname && targ->NPC_targetname[0]
		&& (targ->flags & FL_BBRUSH || (targ->classname && !Q_stricmp("misc_model_breakable", targ->classname))))
	{
#endif
		//only a certain attacker can destroy this
	// Missions, as SP (g_combat.cpp G_Damage): a breakable brush or model with an "NPC_targetname" can only be
	// destroyed by the one of that name. t3_stamp's crates and walls (135, most with 1 health) are the rancor's
	// ("beast") to smash - here a player broke them with anything, even by landing on one (DH 2026-12-13).
		if (!attacker
			|| !attacker->targetname
			|| Q_stricmp(targ->NPC_targetname, attacker->targetname) != 0)
		{
			//and it's not this one, do nothing
			return;
		}
	}

#ifdef SP_GAME
		}

if (targ->client && targ->client->NPC_class == CLASS_ATST)
{
	// extra checks can be done here
	if (mod == MOD_SNIPER
		|| mod == MOD_DISRUPTOR
		|| mod == MOD_CONC_ALT)
	{
		// disruptor does not hurt an atst
		return;
	}
#else
	if (targ->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
	{
		//only take damage from explosives and such
		if (mod != MOD_REPEATER_ALT &&
			mod != MOD_ROCKET &&
			mod != MOD_FLECHETTE_ALT_SPLASH &&
			mod != MOD_ROCKET_HOMING &&
			mod != MOD_THERMAL &&
			mod != MOD_THERMAL_SPLASH &&
			mod != MOD_TRIP_MINE_SPLASH &&
			mod != MOD_TIMED_MINE_SPLASH &&
			mod != MOD_DET_PACK_SPLASH &&
			mod != MOD_VEHICLE &&
			mod != MOD_CONC &&
			mod != MOD_CONC_ALT &&
			mod != MOD_SABER &&
			mod != MOD_TURBLAST &&
			mod != MOD_TARGET_LASER &&
			mod != MOD_SUICIDE &&
			mod != MOD_FALLING &&
			mod != MOD_CRUSH &&
			mod != MOD_TELEFRAG &&
			mod != MOD_COLLISION &&
			mod != MOD_VEH_EXPLOSION &&
			mod != MOD_TRIGGER_HURT)
		{
			if (mod != MOD_MELEE || !G_HeavyMelee(attacker))
			{
				//let classes with heavy melee ability damage heavy wpn dmg doors with fists
				return;
			}
		}
	}

	// (Missions, 2026-12-10: not there - SP has no such rule. kejim_post's computer columns are breakables whose
	//  "paintarget" switches their shield on when they are hit; with the pistol of the mission's start nothing happened.)
	if (targ->flags & FL_BBRUSH && level.gametype != GT_SINGLE_PLAYER)
	{
		if (mod == MOD_DEMP2 ||
			mod == MOD_DEMP2_ALT ||
			mod == MOD_BRYAR_PISTOL ||
			mod == MOD_BRYAR_PISTOL_ALT ||
			mod == MOD_MELEE)
		{
			//these don't damage bbrushes.. ever
			if (mod != MOD_MELEE || !G_HeavyMelee(attacker))
			{
				//let classes with heavy melee ability damage breakable brushes with fists
				return;
			}
		}
	}

	if (targ && targ->client && targ->client->pers.botclass == BCLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_BURNING || mod == MOD_LAVA)
		{
			damage = ceil(damage * 0.50f);
		}
	}

	// (2026-12-16) as SP: a saber does a tenth of its damage to a hazard trooper's armour
	if (targ && targ->client && targ->client->NPC_class == CLASS_HAZARD_TROOPER && mod == MOD_SABER && damage > 0
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		damage /= 10;
	}

	// (2026-12-16) Galak's mech, as SP
	if (targ && targ->client && targ->client->NPC_class == CLASS_GALAKMECH && !(dflags & DAMAGE_NO_PROTECTION))
	{
		if (targ->client->ps.stats[STAT_ARMOR] > 0)
		{
			//shields are up
			dflags &= ~DAMAGE_NO_ARMOR; //always affect armor
			if (mod == MOD_ELECTROCUTE || mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
			{
				//shield protects us from this
				damage = 0;
			}
		}
		else
		{
			//shields down
			if (mod == MOD_MELEE || mod == MOD_CRUSH && attacker && attacker->client)
			{
				//Galak takes no impact damage
				return;
			}
			if (dflags & DAMAGE_RADIUS
				|| mod == MOD_REPEATER_ALT || mod == MOD_REPEATER_ALT_SPLASH
				|| mod == MOD_FLECHETTE_ALT_SPLASH
				|| mod == MOD_ROCKET || mod == MOD_ROCKET_SPLASH || mod == MOD_ROCKET_HOMING || mod == MOD_ROCKET_HOMING_SPLASH
				|| mod == MOD_CONC
				|| mod == MOD_THERMAL || mod == MOD_THERMAL_SPLASH
				|| mod == MOD_DET_PACK_SPLASH || mod == MOD_TRIP_MINE_SPLASH || mod == MOD_TIMED_MINE_SPLASH
				|| mod == MOD_SABER)
			{
				//galak without shields takes quarter damage from explosives and lightsaber
				damage = (int)ceil((float)damage / 4.0f);
			}
		}
	}

	if (targ && targ->client && targ->client->ps.duelInProgress)
	{
		if (attacker && attacker->client && attacker->s.number != targ->client->ps.duelIndex)
		{
			return;
		}
		if (attacker && attacker->client && mod != MOD_SABER)
		{
			return;
		}
	}
	if (attacker && attacker->client && attacker->client->ps.duelInProgress)
	{
		if (targ && targ->client && targ->s.number != attacker->client->ps.duelIndex)
		{
			return;
		}
		if (targ && targ->client && mod != MOD_SABER)
		{
			return;
		}
	}

	if (!(dflags & DAMAGE_NO_PROTECTION))
	{
		//rage overridden by no_protection
		if (bg_spForce)
		{
			if (targ && targ->client)
			{
				damage = G_ForceProtectedSP(targ, inflictor, attacker, damage, mod);
			}
		}
		else if (targ && targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
		{
			damage *= 0.5;
		}
	}

	if (targ && targ->client && targ->client->ps.powerups[PW_SPHERESHIELDED])
	{
		return;
	}

	if (dflags & DAMAGE_NO_DAMAGE)
	{
		damage = 0;
	}

	// the intermission has already been qualified for, so don't
	// allow any extra scoring
	if (level.intermissionQueued)
	{
		return;
	}
	if (!inflictor)
	{
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if (!attacker)
	{
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	// shootable doors / buttons don't actually have any health

	//if genericValue4 == 1 then it's glass or a breakable and those do have health
	if (targ->s.eType == ET_MOVER && targ->genericValue4 != 1)
	{
		if (targ->use && targ->moverState == MOVER_POS1)
		{
			GlobalUse(targ, inflictor, attacker);
		}
		return;
	}
	// reduce damage by the attacker's handicap value
	// unless they are rocket jumping
	if (attacker->client
		&& attacker != targ
		&& attacker->s.eType == ET_PLAYER
		&& level.gametype != GT_SIEGE
		&& !BG_MissionWeaponsSP()) // (SP has no handicap)
	{
		int max = 0;
		max = attacker->client->ps.stats[STAT_MAX_HEALTH];
		damage = damage * max / 100;
	}

	if (!(dflags & DAMAGE_NO_HIT_LOC) && !G_IsMission()) // (missions: SP's rules, below the armor)
	{
		//see if we should modify it by damage location
		if (targ->inuse && (targ->client || targ->s.eType == ET_NPC) &&
			attacker->inuse && (attacker->client || attacker->s.eType == ET_NPC))
		{
			//check for location based damage stuff.
			G_LocationBasedDamageModifier(targ, point, mod, dflags, &damage);
		}
	}

	// SP's AT-ST (an NPC of SP's class CLASS_ATST, e.g. "atst"; MP's own walkers are vehicles): the disruptor, also its
	// sniper shot, and the concussion rifle's alt fire do not hurt it (SP g_combat.cpp G_Damage)
	if (targ->client && targ->client->NPC_class == CLASS_ATST
		&& (mod == MOD_DISRUPTOR || mod == MOD_DISRUPTOR_SNIPER || mod == MOD_CONC_ALT))
	{
		return;
#endif
	}
	if (mod == MOD_FORCE_LIGHTNING && damage > 0 && targ->client)
	{
		G_BeastShocked(targ, attacker); // (2026-12-30: a rancor, a wampa, an AT-ST staggers now and then, g_forcebeast.c)
	}
	if (targ->client
		&& targ->client->NPC_class == CLASS_RANCOR
		&& (!attacker || !attacker->client || attacker->client->NPC_class != CLASS_RANCOR))
	{
		// I guess always do 10 points of damage...feel free to tweak as needed
		if (mod == MOD_FORCE_LIGHTNING)
		{
			damage = damage > 3 ? 3 : damage; // (many small ones: lightning hurts him too)
		}
		else if (damage < 10)
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (damage >= 10)
		{
			damage = 10;
		}
	}
#ifdef SP_GAME
	else if (mod == MOD_SABER)
	{
		//sabers do less damage to mark1's and atst's, and to hazard troopers and assassin droids
		if (targ->client)
		{
			if (targ->client->NPC_class == CLASS_ATST || targ->client->NPC_class == CLASS_MARK1)
			{
				// I guess always do 5 points of damage...feel free to tweak as needed
				if (damage > 5)
				{
					damage = 5;
				}
			}
		}
	}

	//if (targ && targ->client && targ->client->NPC_class == CLASS_VADER) // Vader takes half fire damage
	//{
	//	if (mod == MOD_LAVA)
	//	{
	//		damage = ceil(damage * 0.50f);
	//	}
	//}

	if (!inflictor)
	{
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if (!attacker)
	{
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	client = targ->client;

	if (client)
	{
		if (client->noclip && !targ->s.number)
		{
			return;
		}
	}

	if (mod == MOD_GAS)
	{
		//certain NPCs are immune
		if (G_ImmuneToGas(targ))
		{
			//immune
			return;
		}
		dflags |= DAMAGE_NO_ARMOR;
	}
	if (dflags & DAMAGE_NO_DAMAGE)
	{
		damage = 0;
	}

	if (dir == NULL)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	else
	{
		VectorNormalize2(dir, new_dir);
	}

	if (targ->s.number != 0)
	{
		//not the player
		if (targ->flags & FL_GODMODE || targ->flags & FL_UNDYING)
		{
			//have god or undying on, so ignore no protection flag
			dflags &= ~DAMAGE_NO_PROTECTION;
		}
	}

	if (client && PM_InOnGroundAnim(&client->ps))
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	if (!attacker->s.number && targ->client && attacker->client && targ->client->playerTeam == attacker->client->
		playerTeam)
	{
		//player doesn't do knockback against allies unless he kills them
		dflags |= DAMAGE_DEATH_KNOCKBACK;
	}

	if (targ->client && (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT))
	{
		TIMER_Set(targ, "DEMP2_StunTime", Q_irand(1000, 2000));
	}

	if (client &&
		(mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT) &&
		(
			client->NPC_class == CLASS_SABER_DROID ||
			client->NPC_class == CLASS_ASSASSIN_DROID ||
			client->NPC_class == CLASS_DROIDEKA ||
			client->NPC_class == CLASS_GONK ||
			client->NPC_class == CLASS_MOUSE ||
			client->NPC_class == CLASS_PROBE ||
			client->NPC_class == CLASS_PROTOCOL ||
			client->NPC_class == CLASS_R2D2 ||
			client->NPC_class == CLASS_R5D2 ||
			client->NPC_class == CLASS_SEEKER ||
			client->NPC_class == CLASS_INTERROGATOR))
	{
		damage *= 7;
	}

	if (client && client->NPC_class == CLASS_HAZARD_TROOPER)
	{
		if (mod == MOD_SABER
			&& damage > 0
			&& !(dflags & DAMAGE_NO_PROTECTION))
		{
			damage /= 10;
		}
	}

	if (client
		&& client->NPC_class == CLASS_GALAKMECH
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		//hit Galak
		if (client->ps.stats[STAT_ARMOR] > 0)
		{
			//shields are up
			dflags &= ~DAMAGE_NO_ARMOR; //always affect armor
			if (mod == MOD_ELECTROCUTE
				|| mod == MOD_DEMP2
				|| mod == MOD_DEMP2_ALT)
			{
				//shield protects us from this
				damage = 0;
			}
		}
		else
		{
			//shields down
			if (mod == MOD_MELEE
				|| mod == MOD_CRUSH && attacker && attacker->client)
			{
				//Galak takes no impact damage
				return;
			}
			if (dflags & DAMAGE_RADIUS
				|| mod == MOD_REPEATER_ALT
				|| mod == MOD_FLECHETTE_ALT
				|| mod == MOD_ROCKET
				|| mod == MOD_ROCKET_ALT
				|| mod == MOD_CONC
				|| mod == MOD_THERMAL
				|| mod == MOD_THERMAL_ALT
				|| mod == MOD_DETPACK
				|| mod == MOD_LASERTRIP
				|| mod == MOD_LASERTRIP_ALT
				|| mod == MOD_EXPLOSIVE_SPLASH
				|| mod == MOD_ENERGY_SPLASH
				|| mod == MOD_SABER
				|| mod == MOD_DESTRUCTION)
			{
				//galak without shields takes quarter damage from explosives and lightsaber
				damage = ceil(static_cast<float>(damage) / 4.0f);
			}
		}
	}

	if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
	{
		if (client)
		{
			if (client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_MANDALORIAN || client->NPC_class ==
				CLASS_JANGO || client->NPC_class == CLASS_JANGODUAL || rocket_trooper_player(targ))
			{
				// DEMP2 also disables npc jetpack
				Boba_FlyStop(targ);
				if (client->jetPackOn)
				{
					//disable jetpack temporarily
					Jetpack_Off(targ);
					client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
				}
			}
			if (client->NPC_class == CLASS_PROTOCOL || client->NPC_class == CLASS_SEEKER ||
				client->NPC_class == CLASS_R2D2 || client->NPC_class == CLASS_R5D2 ||
				client->NPC_class == CLASS_MOUSE || client->NPC_class == CLASS_GONK)
			{
				// DEMP2 does more damage to these guys.
				damage *= 2;
			}
			else if (client->NPC_class == CLASS_PROBE || client->NPC_class == CLASS_INTERROGATOR ||
				client->NPC_class == CLASS_MARK1 || client->NPC_class == CLASS_MARK2 || client->NPC_class ==
				CLASS_SENTRY ||
				client->NPC_class == CLASS_ATST)
			{
				// DEMP2 does way more damage to these guys.
				damage *= 5;
			}
		}
		else if (targ->s.weapon == WP_TURRET)
		{
			damage *= 6; // more damage to turret things
		}
	}

	if (targ->s.number >= MAX_CLIENTS && mod == MOD_DESTRUCTION) //Destruction should do less damage to enemies
	{
		if (targ->s.weapon == WP_SABER || G_IsJediClass(client))
		{
			if (client)
			{
				switch (client->ps.forcePowerLevel[FP_SABER_DEFENSE])
				{
				case FORCE_LEVEL_3:
					damage *= 0.4;
					break;
				case FORCE_LEVEL_2:
					damage *= 0.6;
					break;
				case FORCE_LEVEL_1:
					damage *= 0.8;
					break;
				default:
					break;
				}
			}
		}
	}

	if (targ
		&& targ->client
		&& !(dflags & DAMAGE_NO_PROTECTION)
		&& !(dflags & DAMAGE_DIE_ON_IMPACT))
		//falling to you death ignores force protect and force rage (but obeys godmode and undying flags)
	{
		//force protections
		//rage
		if (targ->client->ps.forcePowersActive & 1 << FP_RAGE)
		{
			damage = floor(
				static_cast<float>(damage) / static_cast<float>(targ->client->ps.forcePowerLevel[FP_RAGE] * 2));
		}
		//protect
		if (targ->client->ps.forcePowersActive & 1 << FP_PROTECT)
		{
			//New way: just cut all physical damage by force level
			if (mod == MOD_FALLING
				&& targ->NPC
				&& targ->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
			{
				//if falling to your death, protect can't save you
			}
			else
			{
				qboolean doSound = qfalse;
				switch (mod)
				{
				case MOD_CRUSH:
					if (attacker && attacker->client)
					{
						//need to still be crushed by AT-ST
						break;
					}
					[[fallthrough]];
				case MOD_REPEATER_ALT:
				case MOD_FLECHETTE_ALT:
				case MOD_ROCKET:
				case MOD_ROCKET_ALT:
				case MOD_CONC:
				case MOD_THERMAL:
				case MOD_THERMAL_ALT:
				case MOD_DETPACK:
				case MOD_LASERTRIP:
				case MOD_LASERTRIP_ALT:
				case MOD_EMPLACED:
				case MOD_EXPLOSIVE:
				case MOD_EXPLOSIVE_SPLASH:
				case MOD_SABER:
				case MOD_DISRUPTOR:
				case MOD_SNIPER:
				case MOD_CONC_ALT:
				case MOD_BOWCASTER:
				case MOD_BOWCASTER_ALT:
				case MOD_DEMP2:
				case MOD_DEMP2_ALT:
				case MOD_ENERGY:
				case MOD_ENERGY_SPLASH:
				case MOD_ELECTROCUTE:
				case MOD_BRYAR:
				case MOD_BRYAR_ALT:
				case MOD_BLASTER:
				case MOD_BLASTER_ALT:
				case MOD_REBELBLASTER:
				case MOD_REBELBLASTER_ALT:
				case MOD_CLONERIFLE:
				case MOD_CLONERIFLE_ALT:
				case MOD_CLONECOMMANDO:
				case MOD_CLONECOMMANDO_ALT:
				case MOD_Z6_ROTARY_CANNON:
				case MOD_REBELRIFLE:
				case MOD_REBELRIFLE_ALT:
				case MOD_REY:
				case MOD_REY_ALT:
				case MOD_CLONEPISTOL:
				case MOD_CLONEPISTOL_ALT:
				case MOD_JANGO:
				case MOD_JANGO_ALT:
				case MOD_BOBA:
				case MOD_BOBA_ALT:
				case MOD_REPEATER:
				case MOD_FLECHETTE:
				case MOD_WATER:
				case MOD_SLIME:
				case MOD_LAVA:
				case MOD_FALLING:
				case MOD_MELEE:
				case MOD_PROJECTION_END:
					doSound = static_cast<qboolean>(Q_irand(0, 4) == 0);
					switch (targ->client->ps.forcePowerLevel[FP_PROTECT])
					{
					case FORCE_LEVEL_4:
						//je suis invincible!!!
						if (targ->client
							&& attacker->client
							&& targ->client->playerTeam == attacker->client->playerTeam
							&& (!targ->NPC || !targ->NPC->charmedTime))
						{
							//complain, but don't turn on them
							G_FriendlyFireReaction(targ, attacker, dflags);
						}
						return;
					case FORCE_LEVEL_3:
						//one-tenth damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.25f); //was 0.1f);
						}
						break;
					case FORCE_LEVEL_2:
						//half damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.5f);
						}
						break;
					case FORCE_LEVEL_1:
						//three-quarters damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.75f);
						}
						break;
					default:;
					}
					break;
				default:;
				}
				if (doSound)
				{
					//make protect sound
					G_SoundOnEnt(targ, CHAN_ITEM, "sound/weapons/force/protecthit.wav");
				}
			}
		}
		//absorb

		if (targ->client->ps.forcePowersActive & 1 << FP_ABSORB)
		{
			if (mod == MOD_DESTRUCTION)
			{
				switch (targ->client->ps.forcePowerLevel[FP_ABSORB])
				{
				case FORCE_LEVEL_1:
					damage *= 0.5f;
					break;
				case FORCE_LEVEL_2:
					damage *= 0.25f;
					break;
				case FORCE_LEVEL_3:
					damage *= 0.1f;
					break;
				default:
					damage = 0;
					break;
				}
			}
		}
	}

	knockback = damage;

	//Attempt to apply extra knockback
	if (dflags & DAMAGE_EXTRA_KNOCKBACK)
	{
		knockback *= 2;
#else
	else if (mod == MOD_SABER && targ->client
		&& (targ->client->NPC_class == CLASS_ATST || targ->client->NPC_class == CLASS_MARK1))
	{
		// as SP: a saber does at most 5 points of damage to an AT-ST or a Mark I droid. (Jace 2026-12-17) the Mark I up
		// to 25: at 5 a hit, with MP's one saber hit per victim every few frames, it was near unkillable with sabers
		const int saber_cap = targ->client->NPC_class == CLASS_MARK1 ? 25 : 5;
		if (damage > saber_cap)
		{
			damage = saber_cap;
		}
	}

	client = targ->client;

	if (client)
	{
		if (client->noclip)
		{
			return;
		}
	}

	if (client && BG_MissionWeaponsSP() && G_LiesFlatSP(targ))
	{
		dflags |= DAMAGE_NO_KNOCKBACK; // (2026-12-27) as SP: nobody who lies flat on the ground is pushed about
	}

	if (dir == NULL)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	else
	{
		VectorNormalize(dir);
		VectorCopy(dir, new_dir); // (2026-12-26, as SP: it stayed empty, so a push that killed only lifted the body a little)
	}

	if (client && (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT) && BG_MissionWeaponsSP())
	{
		damage = G_IonDamageSP(client, damage); // (as SP before the push and the armour)
	}

	knockback = damage;

	//Attempt to apply extra knockback
	if (dflags & DAMAGE_EXTRA_KNOCKBACK)
	{
		knockback *= 8;
#endif
	}

	if (knockback > 200)
	{
		knockback = 200;
	}

	if (targ->client &&
		(targ->client->ps.SHR_forcePowersActive & (1 << FP_PROTECT)) &&
		targ->client->ps.SHR_forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_3)
	{
		//pretend there was no damage?
		knockback = 0;
	}
	else if (mod == MOD_CRUSH)
	{
		knockback = 0;
	}
	else if (targ->flags & FL_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (targ->NPC
		&& targ->NPC->jumpState == JS_JUMPING)
	{
		knockback = 0;
	}
#ifdef SP_GAME
	else if (attacker->s.number >= MAX_CLIENTS //an NPC fired
		&& attacker->client
		&& targ->client //hit a client
		&& targ->client->playerTeam == attacker->client->playerTeam) //on same team
	{
#else
	else if (attacker->s.number >= MAX_CLIENTS //an NPC fired
		&& targ->client //hit a client
		&& attacker->client //attacker is a client
		&& targ->client->playerTeam == attacker->client->playerTeam) //on same team
	{
#endif
		//crap, ignore knockback
		knockback = 0;
	}
	else if (dflags & DAMAGE_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (dflags & DAMAGE_LIGHNING_KNOCKBACK)
	{
#ifdef SP_GAME
		G_ApplyLightningKnockback(targ, new_dir, knockback);
	}
	else if (mod == MOD_ROCKET || mod == MOD_ROCKET_ALT)
	{
		knockback *= 3.5;
	}

	if (dflags & DAMAGE_SABER_KNOCKBACK1)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[0].knockbackScale;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK1_B2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[0].knockbackScale2;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[1].knockbackScale;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK2_B2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[1].knockbackScale2;
		}
	}
	// figure momentum add, even if the damage won't be taken
	if (knockback && !(dflags & DAMAGE_DEATH_KNOCKBACK)) //&& targ->client
	{
		if (jedi_win_po(targ))
		{
			G_ApplyLightningKnockback(targ, new_dir, knockback);
			G_CheckLightningKnockdown(targ, attacker, new_dir, dflags, mod);
		}
		else
		{
			G_ApplyKnockback(targ, new_dir, knockback);
			G_CheckKnockdown(targ, attacker, new_dir, dflags, mod);
		}
#else
		knockback *= 0.2;
		G_CheckLightningKnockdown(targ, attacker, new_dir, dflags, mod);
	}
	else if (mod == MOD_ROCKET || mod == MOD_ROCKET_SPLASH)
	{
		knockback *= 3.5;
	}

	// (2026-12-21) a shot marked DAMAGE_DEATH_KNOCKBACK does not push the living, as in SP: it pushes whoever it kills, below.
	// Every bolt shoved its target about and lifted it off the ground; in a kata the legs went into the jump and then stood
	// still while the arms went on with it, and he could not move until it was over. G_Missile_Impact does not hand the flags
	// of the missile on, so ask the missile too. Its blast (DAMAGE_RADIUS) still pushes, as in SP, and so does the hit of a
	// missile that explodes (rocket, concussion), but not out of a kata.
	qboolean no_push = qfalse;
	const qboolean sp_push = mod != MOD_SABER && BG_MissionWeaponsSP();

	if (targ->client && targ->health > 0)
	{
		const qboolean missile = !(dflags & DAMAGE_RADIUS) && inflictor && !inflictor->client ? qtrue : qfalse;

		if (dflags & DAMAGE_DEATH_KNOCKBACK || missile && inflictor->dflags & DAMAGE_DEATH_KNOCKBACK)
		{
			no_push = !(missile && inflictor->splashDamage > 0)
				|| PM_SaberInKata(targ->client->ps.saberMove)
				|| PM_InKataAnim(targ->client->ps.torsoAnim)
				|| PM_InKataAnim(targ->client->ps.legsAnim) ? qtrue : qfalse;
		}

		// (2026-12-26) as SP: what a player does to himself or to his own side pushes nobody who lives on. His own rocket
		// at his feet threw him high into the air in a mission
		if (sp_push && attacker && attacker->client && attacker->s.number < MAX_CLIENTS && (targ == attacker
			|| level.gametype == GT_SINGLE_PLAYER && targ->client->playerTeam == attacker->client->playerTeam))
		{
			no_push = qtrue;
		}
	}

	if (knockback && targ->client && !no_push)
	{
		vec3_t kvel = { 0 };
		float mass = 0.0f;

		mass = 200;

		if (mod == MOD_SABER)
		{
			// a blade pushes only if its file says so (knockbackScale). SP: a Sith sword does too, and every push has its limit
			const saberInfo_t* saber = attacker && attacker->client ? attacker->client->saber : NULL;
			const qboolean sp = saber && bg_spSaber && !(attacker->r.svFlags & SVF_BOT) ? qtrue : qfalse;
			const float push = !saber ? 0.0f
				: dflags & DAMAGE_SABER_KNOCKBACK1 ? saber[0].knockbackScale
				: dflags & DAMAGE_SABER_KNOCKBACK1_B2 ? saber[0].knockbackScale2
				: dflags & DAMAGE_SABER_KNOCKBACK2 ? saber[1].knockbackScale
				: dflags & DAMAGE_SABER_KNOCKBACK2_B2 ? saber[1].knockbackScale2
				: sp && saber[0].type == SABER_SITH_SWORD ? 1.0f : 0.0f;

			if (sp && push > 0.0f)
			{
				G_ApplyKnockback(targ, new_dir, (float)knockback * push);
			}
			else
			{
				const float scale = g_saberDmgVelocityScale.value;

				VectorScale(dir, g_knockback.value * (float)knockback / mass
					* (push > 0.0f ? scale != 0.0f ? scale * push : push : scale), kvel);
			}
		}
		else if (sp_push)
		{
			// (2026-12-26) as SP: a push has a limit there. A rocket gave nearly four times as much
			G_ApplyKnockback(targ, new_dir, knockback);
			G_CheckKnockdown(targ, attacker, new_dir, dflags, mod);
		}
		else
		{
			VectorScale(dir, g_knockback.value * (float)knockback / mass, kvel);
			G_CheckKnockdown(targ, attacker, new_dir, dflags, mod);
		}
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);

		if (attacker && attacker->client && attacker != targ)
		{
			float dur = 5000;
			float dur2 = 100;
			if (targ->client && targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE)
			{
				dur = 25000;
				dur2 = 25000;
			}
			targ->client->ps.otherKiller = attacker->s.number;
			targ->client->ps.otherKillerTime = level.time + dur;
			targ->client->ps.otherKillerDebounceTime = level.time + dur2;
		}
		// set the timer so that the other client can't cancel
		// out the movement immediately
		if (!targ->client->ps.pm_time && (g_saberDmgVelocityScale.integer || mod != MOD_SABER || dflags &
			DAMAGE_SABER_KNOCKBACK1 || dflags & DAMAGE_SABER_KNOCKBACK2 || dflags & DAMAGE_SABER_KNOCKBACK1_B2 || dflags
			& DAMAGE_SABER_KNOCKBACK2_B2))
		{
			int t = 0;

			t = knockback = 0;
			if (t < 50)
			{
				t = 50;
			}
			if (t > 200)
			{
				t = 50;
			}
			targ->client->ps.pm_time = t;
			targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		}
	}
	else if (targ->client && targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE && attacker != targ)
	{
		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 25000;
		targ->client->ps.otherKillerDebounceTime = level.time + 25000;
	}
	else if (knockback && targ->client && attacker && attacker->client && attacker != targ)
	{
		// not pushed, but shot: a fall in the next seconds is still his
		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 5000;
		targ->client->ps.otherKillerDebounceTime = level.time + 100;
	}

	if ((g_jediVmerc.integer || level.gametype == GT_SIEGE)
		&& client)
	{
		//less explosive damage for jedi, more saber damage for non-jedi
		if (client->ps.trueJedi
			|| level.gametype == GT_SIEGE && client->ps.weapon == WP_SABER)
		{
			//if the target is a trueJedi, reduce splash and explosive damage to 1/2
			switch (mod)
			{
			case MOD_REPEATER_ALT:
			case MOD_REPEATER_ALT_SPLASH:
			case MOD_DEMP2_ALT:
			case MOD_FLECHETTE_ALT_SPLASH:
			case MOD_ROCKET:
			case MOD_ROCKET_SPLASH:
			case MOD_ROCKET_HOMING:
			case MOD_ROCKET_HOMING_SPLASH:
			case MOD_THERMAL:
			case MOD_THERMAL_SPLASH:
			case MOD_TRIP_MINE_SPLASH:
			case MOD_TIMED_MINE_SPLASH:
			case MOD_DET_PACK_SPLASH:
				damage *= 0.75;
				break;
			default:;
			}
		}
		else if ((client->ps.trueNonJedi || level.gametype == GT_SIEGE && client->ps.weapon != WP_SABER)
			&& mod == MOD_SABER)
		{
			//if the target is a trueNonJedi, take more saber damage... combined with the 1.5 in the w_saber stuff, this is 6 times damage!
			if (damage < 100)
			{
				damage *= 4;
				if (damage > 100)
				{
					damage = 100;
				}
			}
		}
	}

	if (attacker->client && targ->client && level.gametype == GT_SIEGE &&
		targ->client->siegeClass != -1 && bgSiegeClasses[targ->client->siegeClass].classflags & 1 <<
		CFL_STRONGAGAINSTPHYSICAL)
	{
		//this class is flagged to take less damage from physical attacks.
		//For now I'm just decreasing against any client-based attack, this can be changed later I guess.
		damage *= 0.5;
	}

	if (targ->s.eType == ET_NPC && targ->flags & FL_GODMODE)
	{
		// an NPC a script has made invincible (SET_INVINCIBLE): as in SP nothing gets through, not even damage that
		// asks for no protection (SP: "have god or undying on, so ignore no protection flag")
		dflags &= ~DAMAGE_NO_PROTECTION;
#endif
	}

	// check for godmode, completely getting out of the damage
#ifdef SP_GAME
	if ((targ->flags & FL_GODMODE || targ->client && targ->client->ps.powerups[PW_INVINCIBLE] > level.time)
		&& !(dflags & DAMAGE_NO_PROTECTION))
#else
	// (2026-12-27) the team's rules stood inside the test for god mode below, so g_friendlyFire 0 did nothing
	if (!(dflags & DAMAGE_NO_PROTECTION))
#endif
	{
#ifdef SP_GAME
		if (targ->client
			&& attacker->client
			&& targ->client->playerTeam == attacker->client->playerTeam
			&& (!targ->NPC || !targ->NPC->charmedTime))
		{
			//complain, but don't turn on them
			G_FriendlyFireReaction(targ, attacker, dflags);
		}
		return;
	}

	// Check for team damage
	/*
	if ( targ != attacker && !(dflags&DAMAGE_IGNORE_TEAM) && OnSameTeam (targ, attacker)  )
	{//on same team
		if ( !targ->client )
		{//a non-player object should never take damage from an ent on the same team
			return;
		}

		if ( attacker->client && attacker->client->playerTeam == targ->noDamageTeam )
		{//NPC or player shot an object on his own team
			return;
		}

		if ( attacker->s.number != 0 && targ->s.number != 0 &&//player not involved in any way in this exchange
			attacker->client && targ->client &&//two NPCs
			attacker->client->playerTeam == targ->client->playerTeam ) //on the same team
		{//NPCs on same team don't hurt each other
			return;
		}

		if ( targ->s.number == 0 &&//player was hit
			attacker->client && targ->client &&//by an NPC
			attacker->client->playerTeam == TEAM_PLAYER ) //on the same team
		{
			if ( attacker->enemy != targ )//by accident
			{//do no damage, no armor loss, no reaction, run no scripts
				return;
			}
		}
	}
	*/

	// add to the attacker's hit counter
	if (attacker->client && targ != attacker && targ->health > 0)
	{
		if (OnSameTeam(targ, attacker))
		{
		}
		else
		{
		}
	}

	take = damage;

	//FIXME: Do not use this method of difficulty changing
	// Scale the amount of damage given to the player based on the skill setting
	if (client)
	{
		//don't lose armor if on same team
		// save some from armor
#else
		// if TF_NO_FRIENDLY_FIRE is set, don't do damage to the target
		// if the attacker was on the same team
		if (targ != attacker)
		{
			if (OnSameTeam(targ, attacker))
			{
				if (!g_friendlyFire.integer)
				{
					return;
				}
			}
			else if (attacker && attacker->inuse &&
				!attacker->client && attacker->activator &&
				targ != attacker->activator &&
				attacker->activator->inuse && attacker->activator->client)
			{
				//emplaced guns don't hurt teammates of user
				if (OnSameTeam(targ, attacker->activator))
				{
					if (!g_friendlyFire.integer)
					{
						return;
					}
				}
			}
			else if (targ->inuse && targ->client &&
				level.gametype >= GT_TEAM &&
				attacker->s.number >= MAX_CLIENTS &&
				attacker->alliedTeam &&
				targ->client->sess.sessionTeam == attacker->alliedTeam &&
				!g_friendlyFire.integer)
			{
				//things allied with my team shouldn't hurt me.. I guess
				return;
			}
		}

		if (level.gametype == GT_JEDIMASTER && !g_friendlyFire.integer &&
			targ && targ->client && attacker && attacker->client &&
			targ != attacker && !targ->client->ps.isJediMaster && !attacker->client->ps.isJediMaster &&
			G_ThereIsAMaster())
		{
			return;
		}

		if (targ->s.number >= MAX_CLIENTS && targ->client
			&& targ->s.shouldtarget && targ->s.teamowner &&
			attacker && attacker->inuse && attacker->client && targ->s.owner >= 0 && targ->s.owner < MAX_CLIENTS)
		{
			gentity_t* veh_fwd = &g_entities[targ->s.owner];

			if (veh_fwd && veh_fwd->inuse && veh_fwd->client && OnSameTeam(veh_fwd, attacker))
			{
				if (!g_friendlyFire.integer)
				{
					return;
				}
			}
		}
	}

	if ((targ->flags & FL_GODMODE || targ->client && targ->client->ps.powerups[PW_INVINCIBLE] > level.time)
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		// check for godmode (NPCs too, as in SP: only scripts and the AI give it to them. It used to leave NPCs out, so
		// a script's SET_INVINCIBLE never protected one)
		if (targ->flags & FL_GODMODE || G_UntouchableSP(targ))
		{
			return;
		}

		if (targ && targ->client && targ->client->ps.eFlags & EF_INVULNERABLE &&
			attacker && attacker->client && targ != attacker)
		{
			if (targ->client->invulnerableTimer <= level.time)
			{
				targ->client->ps.eFlags &= ~EF_INVULNERABLE;
			}
			else
			{
				return;
			}
		}
	}

	//NOTE: non-client objects hitting clients (and clients hitting clients) purposely doesn't obey this team no dmg (for emplaced guns)
	if (attacker && !targ->client)
	{
		//attacker hit a non-client
		if (G_SiegeMissionRules() && // SJE (2026-10-16): objectives a team can't damage, also in Team FFA missions
			!g_ff_objectives.integer)
		{
			//in siege mode (and...?)
			if (targ->teamnodmg)
			{
				//targ shouldn't take damage from a certain team
				if (attacker->client)
				{
					//a client hit a non-client object
					if (targ->teamnodmg == attacker->client->sess.sessionTeam)
					{
						return;
					}
				}
				else if (attacker->teamnodmg)
				{
					//a non-client hit a non-client object
					//FIXME: maybe check alliedTeam instead?
					if (targ->teamnodmg == attacker->teamnodmg)
					{
						if (attacker->activator &&
							attacker->activator->inuse &&
							attacker->activator->s.number < MAX_CLIENTS &&
							attacker->activator->client &&
							attacker->activator->client->sess.sessionTeam != targ->teamnodmg)
						{
							//uh, let them damage it I guess.
						}
						else
						{
							return;
						}
					}
				}
			}
		}
	}
	// battle suit protects from all radius damage (but takes knockback)
	// and protects 50% against all damage
	// Not in a mission (the team, 2026-12-13): every shield pickup turns the suit on for good (g_items.c Pickup_Armor,
	// "make sure that the shield effect is on"), so a player who ever took a shield got no damage from any explosion,
	// grenade, rocket or fire trap and half of everything else. SP has no suit; the other game types keep the rule.
	if (client && client->ps.powerups[PW_BATTLESUIT] && level.gametype != GT_SINGLE_PLAYER
		&& targ != g_radiusNoDodge) // (nor against the detonator that went off in his own hand: g_thermalCook)
	{
		G_AddEvent(targ, EV_POWERUP_BATTLESUIT, 0);
		// A map's falling death is no fall onto the ground: a trigger_hurt that kills as MOD_FALLING (an SP map's pit in a
		// mission, g_trigger.c hurt_touch_sp) kills with the suit on too. Every shield pickup turns the suit on for good
		// (g_items.c Pickup_Armor), so a player with any shield left fell into bespin_undercity's and t2_dpred's pits and
		// stood at the bottom, alive and stuck (the team, 2026-12-13).
		const qboolean deathPit = mod == MOD_FALLING && attacker && !attacker->client && attacker->classname
			&& (!Q_stricmp(attacker->classname, "trigger_hurt")
				|| !Q_stricmp(attacker->classname, "target_kill")) ? qtrue : qfalse; // (ns_hideout's pit)
		if (!deathPit && (dflags & DAMAGE_RADIUS || mod == MOD_FALLING))
		{
			return;
		}
		damage *= 0.5;
	}

	// add to the attacker's hit counter (if the target isn't a general entity like a proxy mine)
	if (attacker->client && targ != attacker && targ->health > 0
		&& targ->s.eType != ET_MISSILE
		&& targ->s.eType != ET_GENERAL
		&& client)
	{
		if (OnSameTeam(targ, attacker))
		{
			attacker->client->ps.persistant[PERS_HITS]--;
		}
		else
		{
			attacker->client->ps.persistant[PERS_HITS]++;
		}
		attacker->client->ps.persistant[PERS_ATTACKEE_ARMOR] = targ->health << 8 | client->ps.stats[STAT_ARMOR];
	}

	// always give half damage if hurting self... but not in siege.  Heavy weapons need a counter.
	// calculated after knockback, so rocket jumping works
	if (targ == attacker && !(dflags & DAMAGE_NO_SELF_PROTECTION))
	{
		if (level.gametype == GT_SIEGE)
		{
			damage *= 1.5;
		}
		else if (!BG_MissionWeaponsSP()) // (SP takes nothing off, 2026-12-24)
		{
			damage *= 0.5;
		}
	}

	if (damage < 1)
	{
		damage = BG_MissionWeaponsSP() ? 0 : 1; // (SP: nothing is nothing)
	}
	//store the attacker as the potential killer in case we die by other means
	if (targ->client && attacker && attacker != targ)
	{
		if (targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE)
		{
			//vehicle
			G_ApplyVehicleOtherKiller(targ, inflictor, attacker, mod, qfalse);
		}
		else
		{
			//other client
			targ->client->ps.otherKiller = attacker->s.number;
			targ->client->ps.otherKillerTime = level.time + 5000;
			targ->client->ps.otherKillerDebounceTime = level.time + 100;
			targ->client->otherKillerMOD = mod;
			targ->client->otherKillerVehWeapon = 0;
			targ->client->otherKillerWeaponType = WP_NONE;
		}
	}
	take = damage;

	// save some from armor
#endif
	asave = CheckArmor(targ, take, dflags, mod);

	if (asave)
	{
		shield_absorbed = asave;
	}
#ifdef SP_GAME
	if (targ->client->NPC_class != CLASS_VEHICLE)
	{
		//vehicles don't have personal shields
		if (mod == MOD_DEMP2
			|| mod == MOD_DEMP2_ALT
			|| mod == MOD_CONC
			|| mod == MOD_CONC_ALT
			|| mod == MOD_ENERGY
			|| mod == MOD_ENERGY_SPLASH)
		{
			targ->client->ps.powerups[PW_BATTLESUIT] = level.time + ARMOR_EFFECT_TIME;
		}
		if (targ->client->ps.stats[STAT_ARMOR] <= 0)
		{
			//all out of armor
			//remove Galak's shield
			targ->client->ps.powerups[PW_BATTLESUIT] = 0;
		}
	}

	if (mod == MOD_SLIME || mod == MOD_LAVA)
	{
		// Hazard Troopers Don't Mind Acid Rain
		if (targ->client->NPC_class == CLASS_HAZARD_TROOPER
			&& !(dflags & DAMAGE_NO_PROTECTION))
		{
			take = 0;
		}

		if (mod == MOD_SLIME)
		{
			trace_t test_trace;

			{
				vec3_t test_end_pos = {};
				vec3_t test_start_pos = {};
				vec3_t test_direction{};
				test_direction[0] = Q_flrand(0.0f, 1.0f) * 0.5f - 0.25f;
				test_direction[1] = Q_flrand(0.0f, 1.0f) * 0.5f - 0.25f;
				test_direction[2] = 1.0f;
				VectorMA(targ->currentOrigin, 60.0f, test_direction, test_start_pos);
				VectorCopy(targ->currentOrigin, test_end_pos);
				test_end_pos[0] += Q_flrand(0.0f, 1.0f) * 8.0f - 4.0f;
				test_end_pos[1] += Q_flrand(0.0f, 1.0f) * 8.0f - 4.0f;
				test_end_pos[2] += Q_flrand(0.0f, 1.0f) * 8.0f;

				gi.trace(&test_trace, test_start_pos, nullptr, nullptr, test_end_pos, ENTITYNUM_NONE, MASK_SHOT,
					G2_COLLIDE, 0);

				if (!test_trace.startsolid &&
					!test_trace.allsolid &&
					test_trace.entityNum == targ->s.number &&
					test_trace.G2CollisionMap[0].mEntityNum != -1)
				{
					G_PlayEffect("world/acid_fizz", test_trace.G2CollisionMap[0].mCollisionPosition);
				}
				float chance_of_fizz = gi.WE_GetChanceOfSaberFizz();
				TIMER_Set(targ, "AcidPainDebounce", 200 + 10000.0f * Q_flrand(0.0f, 1.0f) * chance_of_fizz);
				hit_loc = HL_CHEST;
			}
		}
	}

	take -= asave;

	if (targ->client->NPC_class == CLASS_VEHICLE)
	{
		if (targ->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
		{
		}

		if (damage > 0 && // Actually took some damage
			mod != MOD_SABER && // and damage didn't come from a saber
			(targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER || targ->m_pVehicle->m_pVehicleInfo->type ==
				VH_FIGHTER) && // and is a speeder
			attacker && // and there is an attacker
			attacker->client && // who is a client
			attacker->s.number < MAX_CLIENTS && // who is the player
			G_IsRidingVehicle(attacker)) // who is riding a bike
		{
			vec3_t veh_fwd = {};
			vec3_t actor_fwd = {};
			AngleVectors(targ->currentAngles, actor_fwd, nullptr, nullptr);

			Vehicle_t* p_veh = G_IsRidingVehicle(attacker);
			VectorCopy(p_veh->m_pParentEntity->client->ps.velocity, veh_fwd);
			VectorNormalize(veh_fwd);

			if (DotProduct(veh_fwd, actor_fwd) > 0.5)
			{
				damage *= 10.0f;
			}
		}

		if (damage > 0 && // Actually took some damage
			mod == MOD_SABER && // If Attacked By A Saber
			(targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER || targ->m_pVehicle->m_pVehicleInfo->type ==
				VH_FIGHTER) && // and is a speeder
			!(targ->m_pVehicle->m_ulFlags & VEH_OUTOFCONTROL) && // and is not already spinning
			targ->client->ps.speed > 30.0f && // and is moving
			(attacker == inflictor || Q_irand(0, 30) == 0)
			// and EITHER saber is held, or 1 in 30 chance of hitting when thrown
			)
		{
			Vehicle_t* p_veh = targ->m_pVehicle;
			gentity_t* parent = p_veh->m_pParentEntity;
			float cur_speed = VectorLength(parent->client->ps.velocity);
			p_veh->m_iArmor = 0; // Remove all remaining Armor
			p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 10000);
			p_veh->m_ulFlags |= VEH_OUTOFCONTROL | VEH_SPINNING;
			VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);
			if (cur_speed < p_veh->m_pVehicleInfo->speedMax)
			{
				VectorNormalize(parent->pos3);
				if (cur_speed < p_veh->m_pVehicleInfo->speedMax)
				{
					VectorNormalize(parent->pos3);
					if (fabsf(parent->pos3[2]) < 0.25f)
					{
						VectorScale(parent->pos3, p_veh->m_pVehicleInfo->speedMax * 1.25f, parent->pos3);
					}
					else
					{
						VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);
					}
				}
			}
			if (attacker == inflictor && (!G_IsRidingVehicle(attacker) || Q_irand(0, 3) == 0))
			{
				attacker->lastEnemy = targ;
				G_StartMatrixEffect(attacker, MEF_LOOK_AT_ENEMY | MEF_NO_RANGEVAR | MEF_NO_VERTBOB | MEF_NO_SPIN,
					1000);
				if (!G_IsRidingVehicle(attacker))
				{
					G_StartRoll(attacker, Q_irand(0, 1) == 0 ? BOTH_ROLL_L : BOTH_ROLL_R);
				}
			}

			if (targ->m_pVehicle->m_pPilot && targ->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS)
			{
				G_SoundOnEnt(targ->m_pVehicle->m_pPilot, CHAN_VOICE, "*falling1.wav");
			}

			// DISMEMBER THE FRONT PART OF THE MODEL
			{
				trace_t trace;

				gentity_t* limb = G_Spawn();

				// Setup Basic Limb Entity Properties
				//------------------------------------
				limb->s.radius = 60;
				limb->s.eType = ET_THINKER;
				limb->s.eFlags |= EF_BOUNCE_HALF;
				limb->classname = "limb";
				limb->owner = targ;
				limb->enemy = targ->enemy;
				limb->svFlags = SVF_USE_CURRENT_ORIGIN;
				limb->playerModel = 0;
				limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX;
				limb->contents = CONTENTS_CORPSE;
				limb->e_clThinkFunc = clThinkF_CG_Limb;
				limb->e_ThinkFunc = thinkF_LimbThink;
				limb->nextthink = level.time + FRAMETIME;
				limb->physicsBounce = 0.2f;
				limb->craniumBone = targ->craniumBone;
				limb->cervicalBone = targ->cervicalBone;
				limb->thoracicBone = targ->thoracicBone;
				limb->upperLumbarBone = targ->upperLumbarBone;
				limb->lowerLumbarBone = targ->lowerLumbarBone;
				limb->hipsBone = targ->hipsBone;
				limb->rootBone = targ->rootBone;

				// Calculate The Location Of The New Limb
				//----------------------------------------
				G_SetOrigin(limb, targ->currentOrigin);

				VectorCopy(targ->currentOrigin, limb->s.pos.trBase);
				VectorSet(limb->mins, -3.0f, -3.0f, -6.0f);
				VectorSet(limb->maxs, 3.0f, 3.0f, 6.0f);
				VectorCopy(targ->s.modelScale, limb->s.modelScale);

				//copy the g2 instance of the victim into the limb
				//-------------------------------------------------
				gi.G2API_CopyGhoul2Instance(targ->ghoul2, limb->ghoul2, -1);
				gi.G2API_SetRootSurface(limb->ghoul2, limb->playerModel, "lfront");
				gi.G2API_SetSurfaceOnOff(&targ->ghoul2[targ->playerModel], "lfront", TURN_OFF);
				animation_t* animations = level.knownAnimFileSets[targ->client->clientInfo.animFileIndex].
					animations;

				//play the proper dismember anim on the limb
				gi.G2API_SetBoneAnim(&limb->ghoul2[limb->playerModel], nullptr,
					animations[BOTH_A1_BL_TR].firstFrame,
					animations[BOTH_A1_BL_TR].numFrames + animations[BOTH_A1_BL_TR].firstFrame,
					BONE_ANIM_OVERRIDE_FREEZE, 1, level.time, -1, -1);

				// Check For Start In Solid
				//--------------------------
				gi.linkentity(limb);
				gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
					limb->clipmask, static_cast<EG2_Collision>(0), 0);
				if (trace.startsolid)
				{
					limb->s.pos.trBase[2] -= limb->mins[2];
					gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
						limb->clipmask, static_cast<EG2_Collision>(0), 0);
					if (trace.startsolid)
					{
						limb->s.pos.trBase[2] += limb->mins[2];
						gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase,
							limb->s.number, limb->clipmask, static_cast<EG2_Collision>(0), 0);
					}
				}

				// If Started In Solid, Remove
				//-----------------------------
				if (trace.startsolid)
				{
					G_FreeEntity(limb);
				}

				// Otherwise, Send It Flying
				//---------------------------
				else
				{
					VectorCopy(limb->s.pos.trBase, limb->currentOrigin);
					VectorScale(targ->client->ps.velocity, 1.0f, limb->s.pos.trDelta);
					limb->s.pos.trType = TR_GRAVITY;
					limb->s.pos.trTime = level.time;

					VectorCopy(targ->currentAngles, limb->s.apos.trBase);
					VectorClear(limb->s.apos.trDelta);
					limb->s.apos.trTime = level.time;
					limb->s.apos.trType = TR_LINEAR;
					limb->s.apos.trDelta[0] = Q_irand(-300, 300);
					limb->s.apos.trDelta[1] = Q_irand(-800, 800);

					gi.linkentity(limb);
				}
			}
		}

		targ->m_pVehicle->m_iShields = targ->client->ps.stats[STAT_ARMOR];
		targ->m_pVehicle->m_iArmor -= take;
		if (targ->m_pVehicle->m_iArmor < 0)
		{
			targ->m_pVehicle->m_iArmor = 0;
		}

		//if (targ->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		//{//get the last surf that was hit
		//	//if (targ->client && targ->client->g2LastSurfaceTime == level.time)
		//	if (targ->client && targ->painDebounceTime == level.time)
		//	{
		//		char hitSurface[MAX_QPATH];
		//		int surface = -1;

		//			if (take && surface > 0)
		//			{//hit a certain part of the ship
		//				int deathPoint = 0;

		//				//presume 0 means it wasn't set and so it should never die.
		//				if (deathPoint)
		//				{
		//					if (targ->locationDamage[surface] >= deathPoint)
		//					{ //this area of the ship is now dead
		//						if (G_FlyVehicleDestroySurface(targ, surface))
		//						{//actually took off a surface
		//							G_VehicleSetDamageLocFlags(targ, surface, deathPoint);
		//						}
		//					}
		//					else
		//					{
		//						G_VehicleSetDamageLocFlags(targ, surface, deathPoint);
		//					}
		//				}
		//			}
		//		}
		//	}
		//}
		if (targ->m_pVehicle->m_iArmor <= 0
			&& targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
		{
			//vehicle all out of armor
			Vehicle_t* p_veh = targ->m_pVehicle;
			if (dflags & DAMAGE_IMPACT_DIE)
			{
				// kill it now
				p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, -1/* -1 causes instant death */);
			}
			else
			{
				if (p_veh->m_iDieTime == 0)
				{
					//just start the flaming effect and explosion delay, if it's not going already...
					p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, Q_irand(4000, 5500));
				}
			}
		}
		else if (targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
		{
			take = 0;
		}
	}
	}
if (!(dflags & DAMAGE_NO_HIT_LOC) || !(dflags & DAMAGE_RADIUS))
{
	if (!G_NonLocationSpecificDamage(mod))
	{
		//certain kinds of damage don't care about hit location
		take = ceil(static_cast<float>(take) * damageModifier[hit_loc]);
	}
}

if (SHR_CVAR(g_debugDamage).integer)
{
	gi.Printf("[%d]client:%i health:%i damage:%i armor:%i hitloc:%s\n", level.time, targ->s.number, targ->health,
		take, asave, hitLocName[hit_loc]);
}

// add to the damage inflicted on a player this frame
// the total will be turned into screen blends and view angle kicks
// at the end of the frame
if (client)
{
	client->ps.persistant[PERS_ATTACKER] = attacker->s.number; //attack can be the world ent
	client->damage_armor += asave;
	client->damage_blood += take;
	if (dir)
	{
		//can't check newdir since it's local, newdir is dir normalized
		VectorCopy(new_dir, client->damage_from);
		client->damage_fromWorld = false;
	}
	else
	{
		VectorCopy(targ->SHR_currentOrigin, client->damage_from);
		client->damage_fromWorld = true;
	}
}

if (targ->client && g_standard_humanoid(targ) && !NPC_IsNotDismemberable(targ))
{
#else
	take -= asave;
	if (targ->client)
	{
		//update vehicle shields and armor, check for explode
		if (targ->client->NPC_class == CLASS_VEHICLE &&
			targ->m_pVehicle)
		{
			//FIXME: should be in its own function in g_vehicles.c now, too big to be here
			int surface = -1;
			if (attacker)
			{
				//so we know the last guy who shot at us
				targ->enemy = attacker;
			}

			if (targ->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
			{
			}

			targ->m_pVehicle->m_iShields = targ->client->ps.stats[STAT_ARMOR];
			G_VehUpdateShields(targ);
			targ->m_pVehicle->m_iArmor -= take;
			if (targ->m_pVehicle->m_iArmor <= 0)
			{
				targ->s.eFlags |= EF_DEAD;
				targ->client->ps.eFlags |= EF_DEAD;
				targ->m_pVehicle->m_iArmor = 0;
			}
			if (targ->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//get the last surf that was hit
				if (targ->client && targ->client->g2LastSurfaceTime == level.time)
				{
					char hit_surface[MAX_QPATH] = { 0 };

					trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, 0, hit_surface);

					if (hit_surface[0])
					{
						surface = G_ShipSurfaceForSurfName(&hit_surface[0]);

						if (take && surface > 0)
						{
							//hit a certain part of the ship
							int death_point = 0;

							targ->locationDamage[surface] += take;

							switch (surface)
							{
							case SHIPSURF_FRONT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_front;
								break;
							case SHIPSURF_BACK:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_back;
								break;
							case SHIPSURF_RIGHT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_right;
								break;
							case SHIPSURF_LEFT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_left;
								break;
							default:
								break;
							}

							//presume 0 means it wasn't set and so it should never die.
							if (death_point)
							{
								if (targ->locationDamage[surface] >= death_point)
								{
									//this area of the ship is now dead
									qboolean wasDying = targ->m_pVehicle->m_iRemovedSurfaces != 0;
									if (G_FlyVehicleDestroySurface(targ, surface))
									{
										//actually took off a surface
										G_VehicleSetDamageLocFlags(targ, surface, death_point);
										if (!wasDying)
										{
											//always take credit for kill if they were healthy before
											targ->client->ps.otherKillerDebounceTime = 0;
										}
										G_ApplyVehicleOtherKiller(targ, inflictor, attacker, mod, qtrue);
									}
								}
								else
								{
									G_VehicleSetDamageLocFlags(targ, surface, death_point);
								}
							}
						}
					}
				}
			}
			if (targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
			{
				if (attacker
					&& targ != attacker
					&& point
					&& !VectorCompare(targ->client->ps.origin, point)
					&& targ->m_pVehicle->m_LandTrace.fraction >= 1.0f)
				{
					//just took a hit, knock us around
					vec3_t v_up = { 0 }, impact_dir = { 0 };
					float trace = damage / 200.0f * 10.0f;
					float dot = 0.0f;
					if (trace > 10.0f)
					{
						trace = 10.0f;
					}
					//pitch or roll us based on where we were hit
					AngleVectors(targ->m_pVehicle->m_vOrientation, NULL, NULL, v_up);
					VectorSubtract(point, targ->r.currentOrigin, impact_dir);
					VectorNormalize(impact_dir);
					if (surface <= 0)
					{
						//no surf guess where we were hit, then
						vec3_t v_fwd = { 0 }, v_right = { 0 };
						AngleVectors(targ->m_pVehicle->m_vOrientation, v_fwd, v_right, v_up);
						dot = DotProduct(v_right, impact_dir);
						if (dot > 0.4f)
						{
							surface = SHIPSURF_RIGHT;
						}
						else if (dot < -0.4f)
						{
							surface = SHIPSURF_LEFT;
						}
						else
						{
							dot = DotProduct(v_fwd, impact_dir);
							if (dot > 0.0f)
							{
								surface = SHIPSURF_FRONT;
							}
							else
							{
								surface = SHIPSURF_BACK;
							}
						}
					}
					switch (surface)
					{
					case SHIPSURF_FRONT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[PITCH] += trace;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[PITCH] -= trace;
						}
						break;
					case SHIPSURF_BACK:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[PITCH] -= trace;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[PITCH] += trace;
						}
						break;
					case SHIPSURF_RIGHT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[ROLL] -= trace;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[ROLL] += trace;
						}
						break;
					case SHIPSURF_LEFT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[ROLL] += trace;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[ROLL] -= trace;
						}
						break;
					default:;
					}
				}
			}
		}
	}

	if (targ->NPC && client && (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT))
	{
		//NPCs get stunned by demps
		if (!BG_MissionWeaponsSP() && // (SP's factors: above, before the armour)
			(client->NPC_class == CLASS_SABER_DROID ||
				client->NPC_class == CLASS_ASSASSIN_DROID ||
				client->NPC_class == CLASS_GONK ||
				client->NPC_class == CLASS_MOUSE ||
				client->NPC_class == CLASS_PROBE ||
				client->NPC_class == CLASS_PROTOCOL ||
				client->NPC_class == CLASS_R2D2 ||
				client->NPC_class == CLASS_R5D2 ||
				client->NPC_class == CLASS_SEEKER ||
				client->NPC_class == CLASS_INTERROGATOR))
		{
			//these NPC_types take way more damage from demps
			take *= 7;
		}
		TIMER_Set(targ, "DEMP2_StunTime", Q_irand(1000, 2000));
	}
	if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
	{
		if (client)
		{
			if (client->NPC_class == CLASS_VEHICLE
				&& targ->m_pVehicle
				&& targ->m_pVehicle->m_pVehicleInfo
				&& targ->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//all damage goes into the disruption of shields and systems
				take = 0;
			}
			else
			{
				if (client->jetPackOn)
				{
					//disable jetpack temporarily
					Jetpack_Off(targ);
					client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
				}

				if (Boba_Class(targ))
				{
					// DEMP2 also disables npc jetpack
					Boba_FlyStop(targ);
				}

				if (client->pers.botclass == BCLASS_BOBAFETT
					|| client->pers.botclass == BCLASS_ROCKETTROOPER
					|| client->pers.botclass == BCLASS_MANDOLORIAN
					|| client->pers.botclass == BCLASS_MANDOLORIAN1
					|| client->pers.botclass == BCLASS_MANDOLORIAN2)
				{
					// DEMP2 also disables npc jetpack
					Boba_FlyStop(targ);
				}

				if (client->pers.botclass == BCLASS_PROTOCOL || client->pers.botclass == BCLASS_SEEKER ||
					client->pers.botclass == BCLASS_R2D2 || client->pers.botclass == BCLASS_R5D2 ||
					client->pers.botclass == BCLASS_MOUSE || client->pers.botclass == BCLASS_GONK)
				{
					// DEMP2 does more damage to these guys.
					take *= 2;
				}
				else if (client->pers.botclass == BCLASS_PROBE || client->pers.botclass == BCLASS_INTERROGATOR ||
					client->pers.botclass == BCLASS_MARK1 || client->pers.botclass == BCLASS_MARK2 ||
					client->pers.botclass == BCLASS_SENTRY || client->pers.botclass == BCLASS_SBD ||
					client->pers.botclass == BCLASS_BATTLEDROID || client->pers.botclass == BCLASS_DROIDEKA)
				{
					// DEMP2 does way more damage to these guys.
					take *= 5;
				}
				else if (BG_MissionWeaponsSP())
				{
					// (SP's factors: above, before the armour, and all of its damage to everybody else)
				}
				else if (client->NPC_class == CLASS_PROTOCOL || client->NPC_class == CLASS_SEEKER ||
					client->NPC_class == CLASS_R2D2 || client->NPC_class == CLASS_R5D2 ||
					client->NPC_class == CLASS_MOUSE || client->NPC_class == CLASS_GONK)
				{
					// DEMP2 does more damage to these guys.
					take *= 2;
				}
				else if (client->NPC_class == CLASS_PROBE || client->NPC_class == CLASS_INTERROGATOR ||
					client->NPC_class == CLASS_MARK1 || client->NPC_class == CLASS_MARK2 ||
					client->NPC_class == CLASS_SENTRY || client->NPC_class == CLASS_ATST)
				{
					// DEMP2 does way more damage to these guys.
					take *= 5;
				}
				else
				{
					if (take > 0)
					{
						take /= 3;
						if (take < 1)
						{
							take = 1;
						}
					}
				}
			}
		}
		else if (BG_MissionWeaponsSP() && targ->s.weapon == WP_TURRET)
		{
			take *= 6; // more damage to turret things, as SP
		}
	}

	if (mod == MOD_SLIME || mod == MOD_LAVA)
	{
		// Hazard Troopers Don't Mind Acid Rain
		if (targ->client && targ->client->NPC_class == CLASS_HAZARD_TROOPER && !(dflags & DAMAGE_NO_PROTECTION)) // SJE: slime/lava can hit non-clients
		{
			take = 0;
		}

		// acid rain (MOD_SLIME while standing outside): the SP fizz effect and the "AcidPainDebounce" timer that
		// used to be here (commented out) are done by G_WeatherDamageCheck in g_weather.c, which deals the damage.
		// Doing them here would also fizz liquid slime damage, and the old port set a big poison on every hit.
	}

	if (G_IsMission())
	{
		take = G_MissionBodyPartDamage(targ, inflictor, point, dflags, mod, take);
	}

	if (SHR_CVAR(g_debugDamage).integer)
	{
		trap->Print("%i: client:%i health:%i damage:%i armor:%i\n", level.time, targ->s.number, targ->health, take,
			asave);
	}

	// add to the damage inflicted on a player this frame
	// the total will be turned into screen blends and view angle kicks
	// at the end of the frame
	if (client)
	{
		if (attacker)
		{
			client->ps.persistant[PERS_ATTACKER] = attacker->s.number;
		}
		else
		{
			client->ps.persistant[PERS_ATTACKER] = ENTITYNUM_WORLD;
		}
		client->damage_armor += asave;
		client->damage_blood += take;
		client->damage_knockback += knockback;
		if (dir)
		{
			VectorCopy(dir, client->damage_from);
			client->damage_fromWorld = qfalse;
		}
		else
		{
			VectorCopy(targ->SHR_currentOrigin, client->damage_from);
			client->damage_fromWorld = qtrue;
		}

		if (attacker && attacker->client)
		{
			bot_damage_notification(client, attacker);
		}
		else if (inflictor && inflictor->client)
		{
			bot_damage_notification(client, inflictor);
		}
	}

	// See if it's the player hurting the enemy flag carrier
	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		Team_CheckHurtCarrier(targ, attacker);
	}

	if (targ->client && g_standard_humanoid(targ))
	{
#endif
		// set the last client who damaged the target
		targ->client->lasthurt_client = attacker->s.number;
		targ->client->lasthurt_mod = mod;
#ifdef SP_GAME
		// Modify the damage for location damage
		if (point && targ && targ->health > 0 && attacker && take)
		{
			take = G_LocationDamage(point, targ, take);
#else
		// Modify the damage for location damage. 2026-11-10: this block never ran in MP (g_standard_humanoid was always
		// false, g_client.c), so MP damage was tuned without it: g_spLocationDamage 1 turns on the SP multipliers (on top of g_locationBasedDamage)
		// (2026-12-23) missions: always, with SP's present factors and exceptions (G_MissionHeightDamage)
		if ((G_IsMission() ? !G_MissionNoHeightDamage(targ) : g_spLocationDamage.integer)
			&& point && targ && targ->health > 0 && attacker && take)
		{
			take = G_LocationDamage(point, targ, take);
		}
		else if (!g_spLocationDamage.integer)
		{
			targ->client->lasthurt_location = LOCATION_NONE;
#endif
		}
		else
		{
			targ->client->lasthurt_location = LOCATION_NONE;
		}
		}

	int gun_shot = GUN_SHOT_NONE;

#ifdef SP_GAME
	// point can be NULL (e.g. G_KillBox telefrag damage) - the head shot code below reads point[2]
	if (g_gundismemberment->integer > 0 && G_IsGunMOD(mod) && point && targ->client && attacker->client && targ->health > 0 &&
		g_standard_humanoid(targ) && !NPC_IsNotDismemberable(targ))
	{
#else
	// point is NULL for telefrags (G_KillBox) - the head shot code below reads point[2]
	if (g_gundismemberment.integer > 0 && G_IsGunMOD(mod) && point && targ->client && attacker->client && targ->health > 0 && g_standard_humanoid(targ))
	{
#endif
		// do head shots; a pistol takes an arm or a hand at the most
		const qboolean pistol_shot = G_IsPistolWeapon(inflictor->s.weapon);
		if (pistol_shot || G_IsGunShotWeapon(inflictor->s.weapon))
		{
#ifdef SP_GAME
			float targ_maxs2 = 0.0f;
			int height = 0;
			float z_rel = 0.0f;
			float z_ratio = 0.0f;

			targ_maxs2 = targ->SHR_maxs[2];

			// handling crouching
			if (targ->client->ps.pm_flags & PMF_DUCKED)
			{
				height = (fabs(targ->mins[2]) + targ_maxs2) * 0.75f;
			}
			else
			{
				height = fabs(targ->mins[2]) + targ_maxs2;
			}

			z_rel = point[2] - targ->currentOrigin[2] + fabs(targ->mins[2]);
#else
			float z_rel = 0.0f;
			int height = 0;
			float z_ratio = 0.0f;
			float targ_maxs2 = 0.0f;
			targ_maxs2 = targ->SHR_maxs[2];
			// handling crouching
			if (targ->client->ps.pm_flags & PMF_DUCKED)
			{
				height = (abs(targ->r.mins[2]) + targ_maxs2) * 0.75;
			}
			else
			{
				height = abs(targ->r.mins[2]) + targ_maxs2;
			}
			// project the z component of point
			// onto the z component of the model's origin
			// this results in the z component from the origin at 0
			z_rel = point[2] - targ->r.currentOrigin[2] + abs(targ->r.mins[2]);
#endif
			z_ratio = z_rel / height;

			// gun_shot is only used by player_die, so it only cuts when this shot kills. The old "only below 25% health
			// before the shot" rule stopped every one-shot kill from cutting (2026-11-09).
			if (pistol_shot)
			{
				gun_shot = GUN_SHOT_ARMS;
			}
			else if (z_ratio > 0.90f)
			{
				gun_shot = GUN_SHOT_HEAD;
			}
			else
			{
				gun_shot = GUN_SHOT_BODY;
			}
		}
	}

#ifdef SP_GAME
	if ((mod == MOD_DEMP2
		|| mod == MOD_DEMP2_ALT
		|| mod == MOD_CONC
		|| mod == MOD_CONC_ALT
		|| mod == MOD_ENERGY
		|| mod == MOD_ENERGY_SPLASH) && shield_absorbed)
	{
		gentity_t* ev_ent = nullptr;
		vec3_t vec3 = {};
#else
	if (!(dflags & DAMAGE_NO_PROTECTION))
	{
		//protect overridden by no_protection
		if (take && !bg_spForce && targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_PROTECT)
		{
			if (targ->client->ps.fd.forcePower)
			{
				float hamt = 0;
				float remove_arm = 0;
				int subamt = 0;
				int maxtake = take;

				if (targ->client->forcePowerSoundDebounce < level.time)
				{
					G_PreDefSound(targ->client->ps.origin, PDSOUND_PROTECTHIT);
					targ->client->forcePowerSoundDebounce = level.time + 400;
				}

				if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_1)
				{
					remove_arm = qtrue;
					hamt = 0.40f;

					if (maxtake > 100)
					{
						maxtake = 100;
					}
				}
				else if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_2)
				{
					remove_arm = 0.5f;
					hamt = 0.60f;

					if (maxtake > 200)
					{
						maxtake = 200;
					}
				}
				else if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_3)
				{
					remove_arm = 0.25f;
					hamt = 0.80f;

					if (maxtake > 400)
					{
						maxtake = 400;
					}
				}

				if (!targ->client->ps.powerups[PW_FORCE_BOON])
				{
					targ->client->ps.fd.forcePower -= maxtake * remove_arm;
				}
				else
				{
					targ->client->ps.fd.forcePower -= maxtake * remove_arm / 2;
				}
				subamt = maxtake * hamt + (take - maxtake);
				if (targ->client->ps.fd.forcePower < 0)
				{
					subamt += targ->client->ps.fd.forcePower;
					targ->client->ps.fd.forcePower = 0;
				}
				if (subamt)
				{
					take -= subamt;

					if (take < 0)
					{
						take = 0;
					}
				}
			}
		}
	}

	if (shield_absorbed && inflictor->s.weapon == WP_DISRUPTOR)
	{
		if (targ->client && targ->s.weapon != WP_SABER)
		{
			gentity_t* ev_ent = NULL;
#endif
			// Send off an event to show a shield shell on the player, pointing in the right direction.
			ev_ent = G_TempEntity(targ->SHR_currentOrigin, EV_SHIELD_HIT);
			ev_ent->s.otherEntityNum = targ->s.number;
#ifdef SP_GAME
			ev_ent->s.eventParm = DirToByte(vec3);
			ev_ent->s.time2 = shield_absorbed;
		}

		// do the damage
		if (targ->health <= 0)
		{
			already_dead = qtrue;
		}

		// Undying If:
		//--------------------------------------------------------------------------
		auto targ_undying = static_cast<qboolean>(!already_dead &&
			!(dflags & DAMAGE_NO_PROTECTION) &&
			(targ->flags & FL_UNDYING ||
				dflags & DAMAGE_NO_KILL ||
				targ->client &&
				targ->client->ps.forcePowersActive & 1 << FP_RAGE &&
				!(dflags & DAMAGE_NO_PROTECTION) &&
				!(dflags & DAMAGE_DIE_ON_IMPACT)));

		// a wampa killed while it holds a victim drops him here, before it dies: no saber slice on it until this damage is done
		const NoSliceDyingGuard no_slice_wampa(targ->client && targ->client->NPC_class == CLASS_WAMPA && targ->count && targ->activator
			&& take >= targ->health ? targ : s_noSliceDying);
		if (targ->client
			&& targ->client->NPC_class == CLASS_WAMPA
			&& targ->count
			&& take >= targ->health)
		{
			//wampa holding someone, don't die unless you can release them!
			qboolean remove_arm = qfalse;
			if (targ->activator
				&& attacker == targ->activator
				&& mod == MOD_SABER)
			{
				remove_arm = qtrue;
			}
			if (Wampa_CheckDropVictim(targ, qtrue))
			{
				//released our victim
				if (remove_arm)
				{
					targ->client->dismembered = false;
					s_wampaArmCut = qtrue;
					G_DoDismemberment(targ, targ->currentOrigin, MOD_SABER, HL_ARM_RT, qtrue);
					s_wampaArmCut = qfalse;
				}
			}
			else
			{
				//couldn't release him
				targ_undying = qtrue;
			}
		}

		if (attacker && attacker->client && !attacker->s.number)
		{
			if (!already_dead)
			{
				int add = 0;
				if (take > targ->health)
				{
					add = targ->health;
				}
				else
				{
					add = take;
				}
				add += asave;
				add = ceil(add / 10.0f);
				if (attacker != targ)
				{
					G_TrackWeaponUsage(attacker, inflictor, add, mod);
				}
			}
		}

		// burning (wp_saber.cpp): flame damage sets a character on fire - any MOD_BURNING except the fire's own ticks,
		// which come from the burning character itself (inflictor == targ)
		if (take > 0 && mod == MOD_BURNING && inflictor != targ && targ->client && targ->health > 0)
		{
			G_SetOnFire(targ, attacker);
		}

		if (take || dflags & DAMAGE_NO_DAMAGE)
		{
			if (!targ->client || !attacker->client)
			{
				targ->health = targ->health - take;
				if (targ->health < 0)
				{
					targ->health = 0;
				}
				if (targ_undying)
				{
					if (targ->health < 1)
					{
						G_ActivateBehavior(targ, BSET_DEATH);
						targ->health = 1;
					}
				}
			}
			else
			{
				//two clients
				team_t targ_team = TEAM_FREE;
				team_t attacker_team = TEAM_FREE;

				if (player->client->ps.viewEntity && targ->s.number == player->client->ps.viewEntity)
				{
					targ_team = player->client->playerTeam;
				}
				else if (targ->client)
				{
					targ_team = targ->client->playerTeam;
				}
				else
				{
					targ_team = targ->noDamageTeam;
				}
				if (player->client->ps.viewEntity && attacker->s.number == player->client->ps.viewEntity)
				{
					attacker_team = player->client->playerTeam;
				}
				else if (attacker->client)
				{
					attacker_team = attacker->client->playerTeam;
				}
				else
				{
					attacker_team = attacker->noDamageTeam;
				}

				if (targ_team != attacker_team || targ_team == TEAM_SOLO
					|| targ->s.number < MAX_CLIENTS && targ_team == TEAM_FREE //evil player hit
					|| attacker && attacker->s.number < MAX_CLIENTS && attacker_team == TEAM_FREE) //evil player attacked
				{
					//on opposite team
					if (targ->client &&
						targ->health > 0 &&
						attacker &&
						attacker->client &&
						mod != MOD_FORCE_LIGHTNING &&
						g_spskill->integer <= 1 &&
						(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)) &&
						mod != MOD_MELEE)
					{
#else
			ev_ent->s.eventParm = DirToByte(dir);
			ev_ent->s.time2 = shield_absorbed;
					}
				}

	// do the damage
	if (take)
	{
		if (targ->client && targ->s.number < MAX_CLIENTS &&
			(mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
			&& !BG_MissionWeaponsSP()) // (SP takes nobody's gun away for two seconds)
		{
			//uh.. shock them or something. what the hell, I don't know.
			if (targ->client->ps.weaponTime <= 0)
			{
				//yeah, we were supposed to be beta a week ago, I don't feel like
				//breaking the game so I'm gonna be safe and only do this only
				//if your weapon is not busy
				targ->client->ps.weaponTime = 2000;
				targ->client->ps.electrifyTime = level.time + 2000;
				if (targ->client->ps.weaponstate == WEAPON_CHARGING ||
					targ->client->ps.weaponstate == WEAPON_CHARGING_ALT)
				{
					targ->client->ps.weaponstate = WEAPON_READY;
				}
			}
		}

		if (!(dflags & DAMAGE_NO_PROTECTION))
		{
			//rage overridden by no_protection
			if (!bg_spForce && targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE
				&& (inflictor->client || attacker->client))
			{
				take /= targ->client->ps.fd.forcePowerLevel[FP_RAGE] + 1;
			}
		}

		const qboolean spared = G_MissionFriendSpared(targ, attacker, dflags); // (missions: he is on the attacker's side)

		if (targ->client && targ->health > 0 && attacker && attacker->client && mod != MOD_FORCE_LIGHTNING &&
			g_npcspskill.integer <= 1 && !spared)
		{
#endif
			//targ is creature and attacker is creature
			if (take > targ->health)
			{//damage is greated than target's health, so he gonna die ...Probably.
				AddFatigueHurtBonusMax(attacker, targ, mod);
			}
			else
			{
				AddFatigueHurtBonus(attacker, targ, mod);
			}
		}

#ifdef SP_GAME
		targ->health = targ->health - take;

		//MCG - Falling should never kill player- only if a trigger_hurt does so.
		if (mod == MOD_FALLING && targ->s.number == 0 && targ->health < 1)
		{
			targ->health = 1;
		}
		else if (targ->health < 0)
		{
			targ->health = 0;
		}

		if (targ_undying)
		{
			if (targ->health < 1)
			{
				if (targ->NPC == nullptr || !(targ->NPC->aiFlags & NPCAI_ROSH) || !rosh_twin_present())
				{
					//NOTE: Rosh won't run his death script until he doesn't have the twins to heal him
					targ->client->dismembered = qtrue;
					G_ActivateBehavior(targ, BSET_DEATH);
				}
				targ->health = 1;
			}
		}
		else if (targ->health < 1 && attacker->client)
		{
			// The player or NPC just killed an enemy so increment the kills counter
			attacker->client->ps.persistant[PERS_ENEMIES_KILLED]++;
		}
	}
	else if (targ_team == TEAM_PLAYER && targ->s.number == 0 || targ_team == TEAM_PLAYER && attacker ==
		player || targ_team == TEAM_SOLO)
	{
		//on the same team, and target is an ally
		qboolean take_damage = qtrue;
		qboolean yell_at_attacker = qtrue;

		//1) player doesn't take damage from teammates unless they're angry at him
		if (targ->s.number == 0)
		{
			//the player
			if (attacker->enemy != targ && attacker != targ)
			{
				//an NPC shot the player by accident
				take_damage = qfalse;
			}
		}
		//2) NPCs don't take any damage from player during combat
		else
		{
			//an NPC
			if (dflags & DAMAGE_RADIUS && !(dflags & DAMAGE_IGNORE_TEAM))
			{
				//An NPC got hit by player and this is during combat or it was slash damage
				//NOTE: though it's not realistic to have teammates not take splash damage,
				//		even when not in combat, it feels really bad to have them able to
				//		actually be killed by the player's splash damage
				take_damage = qfalse;
			}

			if (dflags & DAMAGE_RADIUS)
			{
				//you're fighting and it's just radius damage, so don't even mention it
				yell_at_attacker = qfalse;
			}
		}

		if (take_damage)
		{
			if (targ->client &&
				targ->health > 0 &&
				attacker &&
				attacker->client &&
				mod != MOD_FORCE_LIGHTNING &&
				g_spskill->integer <= 1 &&
				(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)) &&
				mod != MOD_MELEE)
			{
				if (take > targ->health)
				{//damage is greated than target's health, so he gonna die ...Probably.
					AddFatigueHurtBonusMax(attacker, targ, mod);
				}
				else
				{
					AddFatigueHurtBonus(attacker, targ, mod);
				}
			}

			targ->health = targ->health - take;

			if (!already_dead && ((targ->flags & FL_UNDYING || targ->client->ps.forcePowersActive & 1 <<
				FP_RAGE) && !(dflags & DAMAGE_NO_PROTECTION) && attacker->s.number != 0 || dflags &
				DAMAGE_NO_KILL))
			{
				//guy is marked undying and we're not the player or we're in combat
				if (targ->health < 1)
				{
					G_ActivateBehavior(targ, BSET_DEATH);

					targ->health = 1;
				}
			}
			else if (!already_dead && ((targ->flags & FL_UNDYING || targ->client->ps.forcePowersActive & 1 <<
				FP_RAGE) && !(dflags & DAMAGE_NO_PROTECTION) && !attacker->s.number && !targ->s.number ||
				dflags
				& DAMAGE_NO_KILL))
			{
				// player is undying and he's attacking himself, don't let him die
				if (targ->health < 1)
				{
					G_ActivateBehavior(targ, BSET_DEATH);

					targ->health = 1;
				}
			}
			else if (targ->health < 0)
			{
				targ->health = 0;
				if (attacker->s.number == 0 && targ->NPC)
				{
					targ->NPC->scriptFlags |= SCF_FFDEATH;
				}
			}
		}

		if (yell_at_attacker)
		{
			if (!targ->NPC || !targ->NPC->charmedTime)
			{
				G_FriendlyFireReaction(targ, attacker, dflags);
			}
		}
	}
	else
	{
	}
			}

// (2026-12-17) a mission NPC is knocked down instead of killed, and can be revived (G_NPCDownInstead)
if (!already_dead && targ->health <= 0 && targ->NPC && G_NPCDownInstead(targ, mod))
{
	targ->health = 1;
}

if (targ->client)
{
	targ->client->ps.stats[STAT_HEALTH] = targ->health;
	g_lastClientDamaged = targ;
}

//TEMP HACK FOR PLAYER LOOK AT ENEMY CODE
//FIXME: move this to a player pain func?
if (targ->s.number == 0)
{
#else
		// burning (w_saber.c): flame damage sets a character on fire - any MOD_BURNING except the fire's own ticks,
		// which come from the burning character itself (inflictor == targ)
		if (take > 0 && mod == MOD_BURNING && inflictor != targ && targ->client && targ->health > 0)
		{
			G_SetOnFire(targ, attacker);
		}

		// as SP G_Damage: a wampa that holds someone dies only once it has let him go, and the one it holds, killing it
		// with his saber, takes its right arm off (AI_Wampa.c G_WampaHeldDeath). MP had neither (2026-12-16)
		if (take > 0 && targ->health > 0 && take >= targ->health && targ->client && targ->client->monsterHold && !spared)
		{
			if (!G_WampaHeldDeath(targ, attacker, mod, qfalse))
			{
				take = targ->health - 1; // SP targ_undying: it can't let go of him here (he'd be in a wall)
			}
			else if (s_saberSliceHit.victim == targ->s.number)
			{
				s_saberSliceHit.victim = ENTITYNUM_NONE; // SP NoSliceDyingGuard: no saber slice on it in this death
			}
		}

		const qboolean alive_before = targ->health > 0 ? qtrue : qfalse;	// (the death script below)
		if (!spared)
		{
			targ->health = targ->health - take;
		}

		if (targ->flags & FL_UNDYING || dflags & DAMAGE_NO_KILL && alive_before)
		{
			//take damage down to 1, but never die
			if (targ->health < 1)
			{
				//trigger death script (this flag is normally used for NPC bosses who you want to lose, but not die onscreen before the script is run.
				G_ActivateBehavior(targ, BSET_DEATH);
				targ->health = 1;
			}
		}

		if (targ->client)
		{
			targ->client->ps.stats[STAT_HEALTH] = targ->health;
		}

		if (!(dflags & DAMAGE_NO_PROTECTION))
		{
			//rage overridden by no_protection
			// (2026-12-27: missions, as SP: whatever hurts him, a fire or a fall too, but not one to his death)
			if (targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE && (inflictor->client || attacker->client
				|| (bg_spForce && !(mod == MOD_FALLING && targ->NPC && targ->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))))
			{
				if (targ->health <= 0)
				{
					targ->health = 1;
				}
				if (targ->client->ps.stats[STAT_HEALTH] <= 0)
				{
					targ->client->ps.stats[STAT_HEALTH] = 1;
				}
			}
		}

		// Missions: a lethal hit puts a player down instead while a teammate is up (g_target.c G_MissionDownPlayer)
		if (targ->health <= 0 && targ->client && G_MissionDownPlayer(targ, mod))
		{
			targ->health = 1;
			targ->client->ps.stats[STAT_HEALTH] = 1;
		}

		// as SP (G_Damage "player look at enemy"): a player hit by an NPC, or hitting one, has it as his enemy - keeping a
		// saber user over a shooter, never one of his own team. NPCs read it: a civilian or a beaten trooper surrenders
		// when the one he fears is after HIM (NPC_CheckSurrender: enemy->enemy == NPC). MP set it only when a player's
		// saber deflected a shot. He looks at it for a second. Players among themselves only look
		if (targ->client && attacker && attacker->client && targ != attacker)
		{
			if (targ->s.number < MAX_CLIENTS && attacker->NPC)
			{
#endif
				if (!targ->enemy //player does not have an enemy yet
					|| targ->enemy->s.weapon != WP_SABER //or player's enemy is not a jedi
					|| attacker->s.weapon == WP_SABER) //and attacker is a jedi
					//keep enemy jedi over shooters
				{
#ifdef SP_GAME
					if (attacker->enemy == targ || !OnSameTeam(targ, attacker))
					{
						//don't set player's enemy to teammates that hit him by accident
						targ->enemy = attacker;
					}
					NPC_SetLookTarget(targ, attacker->s.number, level.time + 1000);
				}
			}
			else if (attacker->s.number == 0 && (!targ->NPC || !targ->NPC->timeOfDeath) && (mod == MOD_SABER || attacker->s.
				weapon != WP_SABER || !attacker->enemy || attacker->enemy->s.weapon != WP_SABER))
				//keep enemy jedi over shooters
			{
				//this looks dumb when they're on the ground and you keep hitting them, so only do this when first kill them
				if (!OnSameTeam(targ, attacker))
				{
					//don't set player's enemy to teammates that he hits by accident
					attacker->enemy = targ;
				}
				NPC_SetLookTarget(attacker, targ->s.number, level.time + 1000);
			}
			//TEMP HACK FOR PLAYER LOOK AT ENEMY CODE

			//add up the damage to the location
			if (targ->client)
			{
				if (targ->locationDamage[hit_loc] < Q3_INFINITE)
				{
					targ->locationDamage[hit_loc] += take;
				}
			}

			if (targ->health > 0 && targ->NPC && targ->NPC->surrenderTime > level.time)
			{
				//he was surrendering, goes down with one hit
				if (!targ->client || targ->client->NPC_class != CLASS_BOBAFETT && targ->client->NPC_class !=
					CLASS_MANDALORIAN && targ->client->NPC_class != CLASS_JANGO && targ->client->NPC_class !=
					CLASS_JANGODUAL)
				{
					targ->health = 0;
				}
			}

			if (targ->health <= 0)
			{
				if (knockback && dflags & DAMAGE_DEATH_KNOCKBACK)
				{
					if (mod == MOD_FLECHETTE || mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT
						|| mod == MOD_CONC || mod == MOD_CONC_ALT)
					{
						//special case because this is shotgun-ish damage, we need to multiply the knockback
						knockback *= 4;
					}
					else if (mod == MOD_FORCE_LIGHTNING)
					{
						//special case because this is shotgun-ish damage, we need to multiply the knockback
						knockback *= 1.5;
					}
					G_ApplyKnockback(targ, new_dir, knockback);
#else
					if (attacker->enemy == targ || attacker->client->playerTeam != targ->client->playerTeam)
					{
						targ->enemy = attacker;
					}
					WP_LookAtFoe(targ, attacker);
				}
			}
			else if (attacker->s.number < MAX_CLIENTS && targ->NPC && !targ->NPC->timeOfDeath
				&& (mod == MOD_SABER || attacker->s.weapon != WP_SABER || !attacker->enemy || attacker->enemy->s.weapon != WP_SABER))
			{
				if (targ->client->playerTeam != attacker->client->playerTeam)
				{
					attacker->enemy = targ;
				}
				WP_LookAtFoe(attacker, targ);
			}
			else if (targ->s.number < MAX_CLIENTS && attacker->s.number < MAX_CLIENTS)
			{
				WP_LookAtFoe(targ, attacker);
				WP_LookAtFoe(attacker, targ);
			}
		}

		// as SP: an NPC who is surrendering (NPC_Surrender) goes down with one hit - not Boba Fett or Jango (SP also
		// leaves out its Mandalorian class, which MP does not have)
		if (targ->health > 0 && targ->NPC && targ->NPC->surrenderTime > level.time && targ->client
			&& targ->client->NPC_class != CLASS_BOBAFETT && targ->client->NPC_class != CLASS_JANGO
			&& targ->client->NPC_class != CLASS_JANGODUAL)
		{
			targ->health = 0;
			targ->client->ps.stats[STAT_HEALTH] = 0;
		}

		//We want to go ahead and set gPainHitLoc regardless of if we have a pain func,
		//so we can adjust the location damage too.
		if (targ->client && targ->ghoul2 && targ->client->g2LastSurfaceTime == level.time)
		{
			//We updated the hit surface this frame, so it's valid.
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(targ, hit_surface, &gPainHitLoc, point, dir, vec3_origin, mod);
			}
			else
			{
				gPainHitLoc = -1;
			}

			if (gPainHitLoc < HL_MAX && gPainHitLoc >= 0 && targ->locationDamage[gPainHitLoc] < Q3_INFINITE &&
				(targ->s.eType == ET_PLAYER || targ->s.NPC_class != CLASS_VEHICLE))
			{
				targ->locationDamage[gPainHitLoc] += take;

				if (g_armBreakage.integer && !targ->client->ps.brokenLimbs &&
					targ->client->ps.stats[STAT_HEALTH] > 0 && targ->health > 0 &&
					!(targ->s.eFlags & EF_DEAD))
				{
					//check for breakage
					if (targ->locationDamage[HL_ARM_RT] + targ->locationDamage[HL_HAND_RT] >= 80)
					{
						G_BreakArm(targ, BROKENLIMB_RARM);
					}
					else if (targ->locationDamage[HL_ARM_LT] + targ->locationDamage[HL_HAND_LT] >= 80)
					{
						G_BreakArm(targ, BROKENLIMB_LARM);
					}
				}
			}
		}
		else
		{
			gPainHitLoc = -1;
		}

		if (targ->maxHealth)
		{
			//if this is non-zero this guy should be updated his s.health to send to the client
			G_ScaleNetHealth(targ);
		}

		if (targ->health <= 0)
		{
			if (knockback && (no_push || !targ->client && dflags & DAMAGE_DEATH_KNOCKBACK))
			{
				//only do knockback on death (the factor as SP, 2026-12-21)
				if (mod == MOD_FLECHETTE || mod == MOD_BOWCASTER || mod == MOD_CONC || mod == MOD_CONC_ALT)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 4;
				}
				G_ApplyKnockback(targ, new_dir, knockback);
			}
			if (client)
			{
				targ->flags |= FL_NO_KNOCKBACK;

				if (point)
				{
					VectorCopy(point, targ->pos1);
				}
				else
				{
					VectorCopy(targ->client->ps.origin, targ->pos1);
				}
			}
			else if (targ->s.eType == ET_NPC)
			{
				//g2animent
				VectorCopy(point, targ->pos1);
#endif
			}

			if (targ->health < -999)
				targ->health = -999;

			// If we are a breaking glass brush, store the damage point so we can do cool things with it.
			if (targ->SHR_svFlags & SVF_GLASS_BRUSH)
			{
				VectorCopy(point, targ->pos1);
#ifdef SP_GAME
				VectorCopy(dir, targ->pos2);
			}
			if (targ->client)
			{
				//HACK
				if (point)
				{
					VectorCopy(point, targ->pos1);
				}
				else
				{
					VectorCopy(targ->currentOrigin, targ->pos1);
				}
			}
			if (!already_dead && !targ->enemy)
			{
				//just killed and didn't have an enemy before
				targ->enemy = attacker;
			}

			if (!already_dead && g_developer && g_developer->integer && targ->client
				&& targ->client->NPC_class == CLASS_VEHICLE && targ->m_pVehicle && targ->m_pVehicle->m_pPilot
				&& targ->m_pVehicle->m_pPilot->classname
				&& !Q_stricmp(targ->m_pVehicle->m_pPilot->classname, "fighter_pilot"))
			{
				// an AI fighter (AI_Fighter.cpp) is lost: what got it
				const gentity_t* pilot = targ->m_pVehicle->m_pPilot;
				gi.Printf("fighter AI: %s %d destroyed by %s %d (%s) mod %d at %s, %.0f from home, %.1f s after boarding, speed %.0f\n",
					targ->NPC_type, targ->s.number,
					attacker && attacker->classname ? attacker->classname : "?", attacker ? attacker->s.number : -1,
					attacker && attacker->NPC_type ? attacker->NPC_type : "", mod, vtos(targ->currentOrigin),
					Distance(targ->currentOrigin, pilot->pos4), (level.time - pilot->painDebounceTime) / 1000.0f,
					VectorLength(targ->client->ps.velocity));
			}

			s_die_gun_shot = gun_shot;
			GEntity_DieFunc(targ, inflictor, attacker, take, mod, dflags, hit_loc);
			s_die_gun_shot = GUN_SHOT_NONE;
			if (!already_dead)
			{
				G_DeathImpulse(targ, inflictor, dir, take, dflags, mod); // impact-driven death (2026-11-04)
			}
		}
		else
		{
			GEntity_PainFunc(targ, inflictor, attacker, point, take, mod, hit_loc);
			if (targ->s.number == 0)
			{
				//player run pain script
				G_ActivateBehavior(targ, BSET_PAIN);
				if (targ->health <= 25)
				{
					G_ActivateBehavior(targ, BSET_FLEE);
				}
			}
		}
}
		}
#else
				if (dir)
				{
					VectorCopy(dir, targ->pos2);
				}
				else
				{
					VectorClear(targ->pos2);
				}
	}

			if (targ->s.eType == ET_NPC &&
				targ->client &&
				targ->s.eFlags & EF_DEAD)
			{
				//an NPC that's already dead. Maybe we can cut some more limbs off!
				if ((mod == MOD_SABER || mod == MOD_MELEE && G_HeavyMelee(attacker)) //saber or heavy melee (claws)
					&& take > 2
					&& !(dflags & DAMAGE_NO_DISMEMBER))
				{
					G_CheckForDismemberment(targ, attacker, targ->pos1, take);
				}
			}

			targ->enemy = attacker;
			if (targ->classname && !Q_stricmp(targ->classname, "fighter_pilot")
				&& trap->Cvar_VariableIntegerValue("developer"))
			{
				// an AI pilot (ai_fighter.c) killed himself: what got him
				Com_Printf("fighter AI: pilot %s %d killed by %s %d mod %d at %s (in vehicle %d)\n", targ->NPC_type,
					targ->s.number, attacker && attacker->classname ? attacker->classname : "?",
					attacker ? attacker->s.number : -1, mod, vtos(targ->r.currentOrigin),
					targ->client ? targ->client->ps.m_iVehicleNum : -1);
			}
			if (targ->client && targ->client->NPC_class == CLASS_VEHICLE && targ->m_pVehicle
				&& targ->m_pVehicle->m_pPilot && trap->Cvar_VariableIntegerValue("developer"))
			{
				// an AI pilot's ship (ai_fighter.c) is lost: what got it
				const gentity_t* pilot = (const gentity_t*)targ->m_pVehicle->m_pPilot;
				if (pilot->classname && !Q_stricmp(pilot->classname, "fighter_pilot"))
				{
					Com_Printf("fighter AI: %s %d destroyed by %s %d (%s) mod %d at %s, %.1f s after boarding, speed %.0f\n",
						targ->NPC_type, targ->s.number, attacker && attacker->classname ? attacker->classname : "?",
						attacker ? attacker->s.number : -1, attacker && attacker->NPC_type ? attacker->NPC_type : "", mod,
						vtos(targ->r.currentOrigin), (level.time - pilot->painDebounceTime) / 1000.0f,
						VectorLength(targ->client->ps.velocity));
				}
			}
			s_die_gun_shot = gun_shot;
			{
				extern int g_deathScriptEnt;	// (shared/game/NPC_utils.c G_ActivateBehavior)
				const qboolean killed_now = targ->client && targ->client->ps.pm_type != PM_DEAD ? qtrue : qfalse;
				g_deathScriptEnt = -1;
				targ->die(targ, inflictor, attacker, take, mod);
				if (killed_now)
				{
					G_DeathImpulse(targ, inflictor, dir, take, dflags, mod); // impact-driven death (2026-11-04)
				}
				s_die_gun_shot = GUN_SHOT_NONE;
				// the death script once, as SP (which runs it only from the die functions): not again when the die
				// function ran it already (player_die - an NPC's death script ran twice: lando_death said "mission
				// failed" twice), and not for a hit on a corpse or wreck (every shot at dead Lando ran it once more; a
				// death script that counts counted on). 2026-12-10
				if (alive_before && targ->inuse && g_deathScriptEnt != targ->s.number)
				{
					G_ActivateBehavior(targ, BSET_DEATH);
				}
			}
			return;
	}
		if (targ->pain)
		{
			if (targ->s.eType != ET_NPC || mod != MOD_SABER || take > 1)
			{
				//don't even notify NPCs of pain if it's just idle saber damage
				gPainMOD = mod;
				if (point)
				{
					VectorCopy(point, gPainPoint);
				}
				else
				{
					VectorCopy(targ->r.currentOrigin, gPainPoint);
				}
				targ->pain(targ, attacker, take);
			}
		}
		else if (bg_spMoves && client && targ->s.number < MAX_CLIENTS)
		{
			// as SP: he flinches, and his pain and flee scripts run
			if (mod != MOD_SABER || take > 1)
			{
				PlayerPain(targ, attacker, take, mod);
			}
			G_ActivateBehavior(targ, BSET_PAIN);
			if (targ->health <= 25)
			{
				G_ActivateBehavior(targ, BSET_FLEE);
			}
		}

		G_LogWeaponDamage(attacker->s.number, mod, take);
	}
	}

void G_DamageFromKiller(gentity_t * pEnt, const gentity_t * p_veh_ent, gentity_t * attacker, vec3_t org, const int damage,
	const int dflags,
	int mod)
{
	gentity_t* killer = attacker, * inflictor = attacker;
	qboolean temp_inflictor = qfalse;
	if (!pEnt || !p_veh_ent || !p_veh_ent->client)
	{
		return;
	}
	if (p_veh_ent->client->ps.otherKiller < ENTITYNUM_WORLD &&
		p_veh_ent->client->ps.otherKillerTime > level.time)
	{
		gentity_t* potentialKiller = &g_entities[p_veh_ent->client->ps.otherKiller];

		if (potentialKiller->inuse)
		{
			//he's valid I guess
			killer = potentialKiller;
			mod = p_veh_ent->client->otherKillerMOD;
			inflictor = killer;
			if (p_veh_ent->client->otherKillerVehWeapon > 0)
			{
				inflictor = G_Spawn();
				if (inflictor)
				{
					//fake up the inflictor
					temp_inflictor = qtrue;
					inflictor->classname = "vehicle_proj";
					inflictor->s.otherentityNum2 = p_veh_ent->client->otherKillerVehWeapon - 1;
					inflictor->s.weapon = p_veh_ent->client->otherKillerWeaponType;
				}
			}
		}
	}
	if (killer && killer->s.eType == ET_NPC && killer->s.NPC_class == CLASS_VEHICLE && killer->m_pVehicle && killer->
		m_pVehicle->m_pPilot)
	{
		killer = (gentity_t*)killer->m_pVehicle->m_pPilot;
	}
	G_Damage(pEnt, inflictor, killer, NULL, org, damage, dflags, mod);
	if (temp_inflictor)
	{
		G_FreeEntity(inflictor);
	}
}
#endif

/*
============
CanDamage

Returns qtrue if the inflictor can directly damage the target.  Used for
explosions and melee attacks.
============
*/
#ifdef SP_GAME
qboolean CanDamage(const gentity_t * targ, const vec3_t origin)
{
#else
qboolean CanDamage(const gentity_t * targ, vec3_t origin)
{
#endif
	vec3_t dest = { 0 };
	trace_t tr;
	vec3_t midpoint = { 0 };
#ifdef SP_GAME
	qboolean cant_hit_ent = qtrue;

	if (targ->contents & MASK_SOLID)
	{
		//can hit it
		if (targ->s.solid == SOLID_BMODEL)
		{
			//but only if it's a brush model
			cant_hit_ent = qfalse;
		}
	}
#endif

	// use the midpoint of the bounds instead of the origin, because
	// bmodels may have their origin at 0,0,0
	VectorAdd(targ->SHR_absmin, targ->SHR_absmax, midpoint);
	VectorScale(midpoint, 0.5, midpoint);

	VectorCopy(midpoint, dest);
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		// if we also test the entitynum's we can bust up bbrushes better!
		return qtrue;
#else
	if (tr.fraction == 1.0 || tr.entityNum == targ->s.number)
		return qtrue;
#endif

	// this should probably check in the plane of projection,
	// rather than in world coordinate, and also include Z
	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] += 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] -= 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] += 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] -= 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	return qfalse;
}

#ifdef SP_GAME
extern void Boba_DustFallNear(const vec3_t origin, int dustcount);
extern void G_GetMassAndVelocityForEnt(const gentity_t * ent, float* mass, vec3_t velocity);
// SJE cg_clothMapExplosion: set by G_MissileImpacted for a missile whose own blast the cgame sends from its impact event
// (CG_ClothBlast); the next G_RadiusDamage takes it back and leaves the cloth to the cgame (not blown twice)
qboolean g_clothBlastByCgame = qfalse;
#else
/*
============
G_RadiusDamage
============
*/

static void Do_DustFallNear(const vec3_t origin, const int dustcount)
{
	trace_t test_trace = { 0 };
	vec3_t test_direction = { 0 };
	vec3_t test_start_pos = { 0 };

	VectorCopy(origin, test_start_pos);
	for (int i = 0; i < dustcount; i++)
	{
		vec3_t test_end_pos = { 0 };
		test_direction[0] = Q_flrand(0.0f, 1.0f) * 2.0f - 1.0f;
		test_direction[1] = Q_flrand(0.0f, 1.0f) * 2.0f - 1.0f;
		test_direction[2] = 1.0f;

		VectorMA(origin, 1000.0f, test_direction, test_end_pos);

		trap->Trace(&test_trace, origin, NULL, NULL, test_end_pos, ENTITYNUM_NONE, MASK_SHOT, qfalse, 0, 0);

		if (!test_trace.startsolid &&
			!test_trace.allsolid &&
			test_trace.fraction > 0.1f &&
			test_trace.fraction < 0.9f)
		{
			G_PlayEffectID(G_EffectIndex("chunks/dustFall"), test_trace.endpos, test_trace.plane.normal);
		}
	}
}

// who cannot dodge the next radius damage: a thermal detonator went off in his own hand (g_thermalCook,
// g_weapon.c thermalDetonatorExplode)
gentity_t* g_radiusNoDodge = NULL;
#endif

extern void G_ThingBlast(gentity_t * ent, const vec3_t origin, float points);
extern void G_ThingStaticsBlast(const vec3_t origin, float radius);
extern qboolean G_ThingBlastable(const gentity_t * ent);

#ifdef SP_GAME
/*
============
G_RadiusDamage
============
*/
void G_RadiusDamage(const vec3_t origin, gentity_t * attacker, const float damage, float radius, const gentity_t * ignore, const int mod)
{
#else
qboolean G_RadiusDamage(vec3_t origin, gentity_t * attacker, const float damage, float radius, const gentity_t * ignore,
	gentity_t * missile, const int mod)
{
#endif
	// SJE cg_clothMapExplosion: an explosion of the map's (a crate, a barrel, a breakable, an effect that does damage)
	// blows the capes and robes near it (cg_event.cpp CG_ClothMapBlast). Taken back at once: an explosion this one sets
	// off (a chain of crates) is the map's again.
	if (g_clothBlastByCgame)
	{
		g_clothBlastByCgame = qfalse;
	}
	else
	{
#ifdef SP_GAME
		CG_ClothMapBlast(origin, damage, radius, mod);
#else
		G_ClothMapBlast(origin, damage, radius, mod);
	}
	static int entity_list[MAX_GENTITIES];
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	vec3_t v = { 0 };
	vec3_t dir = { 0 };
	int i = 0;
	qboolean hit_client = qfalse;
	int dflags = 0;

	//oh well.. maybe sometime? I am trying to cut down on tempent use.

	if (radius < 1)
	{
		radius = 1;
	}

	for (i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	if (mod == MOD_ROCKET)
	{
		Do_DustFallNear(origin, 10);
#endif
	}
	// DH 2026-11-30: an explosion throws the cut-off body parts near it (g_limbPhysics)
	// DH 2026-12-03 (as single player): an explosion throws the cut-off body parts near it (g_limbPhysics)
	if (mod != MOD_GAS && mod != MOD_BURNING && mod != MOD_LAVA && mod != MOD_DEMP2 && mod != MOD_DEMP2_ALT && damage >= 5.0f && radius >= 24.0f)
	{
		G_LimbBlast(origin, radius, damage * 6.0f > 900.0f ? 900.0f : damage * 6.0f);
	}
#ifdef SP_GAME
	// Filled into a static buffer (MAX_GENTITIES pointers are too big for the stack) and then
	// copied: G_Damage below can kill an explosive object whose die function calls G_RadiusDamage
	// again (chain explosion), which refills the static buffer while this loop still walks it.
	static gentity_t* entity_scratch[MAX_GENTITIES];
	vec3_t mins{}, maxs{};
	vec3_t v{};
	vec3_t dir = {};
	int i = 0;
	int dflags = DAMAGE_RADIUS;

	if (radius < 1)
	{
		radius = 1;
	}

	for (i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	if (mod == MOD_ROCKET)
	{
		Boba_DustFallNear(origin, 10);
	}

	if (mod == MOD_GAS)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}

	// The team 2026-12-13, "explosive knockback" for the crates: an explosion throws what the thing physics can move
	// (g_thingPhysics 2), whether it takes damage or not - and the map's own crates it reaches become things first.
	// (g_things.cpp. Not what has no knockback: gas.)
	const qboolean blast_things = dflags & DAMAGE_NO_KNOCKBACK ? qfalse : qtrue;
#else
	// The team 2026-12-13, "explosive knockback" for the crates (as single player): an explosion throws what the thing
	// physics can move (g_thingPhysics 2), whether it takes damage or not - and the map's own crates it reaches become
	// things first. (g_things.c. Not what has no knockback: gas.)
	const qboolean blast_things = mod != MOD_GAS ? qtrue : qfalse;
#endif
	if (blast_things)
	{
		G_ThingStaticsBlast(origin, radius);
	}

	blastShield_t shield;
	G_BlastShieldBegin(&shield, origin, damage, radius, ignore, mod);

#ifdef SP_GAME
	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_scratch, MAX_GENTITIES);
	const std::vector<gentity_t*> entity_list(entity_scratch, entity_scratch + num_listed_entities);
#else
	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
#endif

	for (int e = 0; e < num_listed_entities; e++)
	{
#ifdef SP_GAME
		gentity_t* ent = entity_list[e];
#else
		gentity_t* ent = &g_entities[entity_list[e]];
#endif

		if (ent == ignore)
			continue;
		const qboolean thing_only = !ent->takedamage && blast_things && G_ThingBlastable(ent) ? qtrue : qfalse;
		if (!ent->takedamage && !thing_only)
			continue;
#ifdef SP_GAME
		if (!ent->contents)
			continue;
#endif

		// find the distance from the edge of the bounding box
		for (i = 0; i < 3; i++)
		{
			if (origin[i] < ent->SHR_absmin[i])
			{
				v[i] = ent->SHR_absmin[i] - origin[i];
			}
			else if (origin[i] > ent->SHR_absmax[i])
			{
				v[i] = origin[i] - ent->SHR_absmax[i];
			}
			else
			{
				v[i] = 0;
			}
		}

		const float dist = VectorLength(v);
		if (dist >= radius)
		{
			continue;
		}

		float points = damage * (1.0 - dist / radius);
#ifndef SP_GAME
		dflags = (int)points;
#endif

		if (thing_only)
		{
			// a thing that takes no damage: thrown as one that does
			if (CanDamage(ent, origin))
			{
				G_ThingBlast(ent, origin, points);
			}
			continue;
		}

#ifdef SP_GAME
		// Lessen damage to vehicles that are moving away from the explosion
		if (ent->client && (ent->client->NPC_class == CLASS_VEHICLE || G_IsRidingVehicle(ent)))
		{
			const gentity_t* bike = ent;

			if (G_IsRidingVehicle(ent) && ent->owner)
			{
				bike = ent->owner;
			}

			vec3_t veh_move_direction = {};

			float mass = 0.0f;
			G_GetMassAndVelocityForEnt(bike, &mass, veh_move_direction);
			const float veh_move_speed = VectorNormalize(veh_move_direction);
			if (veh_move_speed > 300.0f)
			{
				vec3_t explosion_direction = {};
				VectorSubtract(bike->currentOrigin, origin, explosion_direction);
				VectorNormalize(explosion_direction);

				const float explosionDirectionSimilarity = DotProduct(veh_move_direction, explosion_direction);
				if (explosionDirectionSimilarity > 0.0f)
				{
					points *= 1.0f - explosionDirectionSimilarity;
				}
			}
		}

		if (CanDamage(ent, origin))
		{
			//FIXME: still do a little damage in in PVS and close?
			if (ent->svFlags & (SVF_GLASS_BRUSH | SVF_BBRUSH))
			{
				VectorAdd(ent->absmin, ent->absmax, v);
				VectorScale(v, 0.5f, v);
			}
			else
			{
				VectorCopy(ent->currentOrigin, v);
			}

			VectorSubtract(v, origin, dir);
			// push the center of mass higher than the origin so players
			// get knocked into the air more
			dir[2] += 24;

			if (ent->svFlags & SVF_GLASS_BRUSH)
			{
				if (points > 1.0f)
				{
					// we want to cap this at some point, otherwise it just gets crazy
					if (points > 6.0f)
					{
						VectorScale(dir, 6.0f, dir);
					}
					else
					{
						VectorScale(dir, points, dir);
					}
				}

				ent->splashRadius = radius; // * ( 1.0 - dist / radius );
			}

			G_Damage(ent, nullptr, attacker, dir, origin, static_cast<int>(points), dflags, mod);
#else
		if (CanDamage(ent, origin)
			&& (ent == g_radiusNoDodge || !G_DoDodge(ent, attacker, origin, -1, &dflags, mod)))
		{
			points = (float)dflags;

			if (LogAccuracyHit(ent, attacker))
			{
				hit_client = qtrue;
			}
			VectorSubtract(ent->r.currentOrigin, origin, dir);
			// push the center of mass higher than the origin so players
			// get knocked into the air more
			dir[2] += 24;
			if (attacker && attacker->inuse && attacker->client &&
				attacker->s.eType == ET_NPC && attacker->s.NPC_class == CLASS_VEHICLE &&
				attacker->m_pVehicle && attacker->m_pVehicle->m_pPilot)
			{
				//say my pilot did it.
				G_Damage(ent, missile, (gentity_t*)attacker->m_pVehicle->m_pPilot, dir, origin, (int)points,
					DAMAGE_RADIUS, mod);
			}
			else
			{
				if (mod == MOD_GAS)
				{
					G_Damage(ent, missile, attacker, dir, origin, (int)points, DAMAGE_RADIUS | DAMAGE_NO_KNOCKBACK,
						mod);
				}
				else
				{
					G_Damage(ent, missile, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod);
				}
			}
#endif
			if (blast_things)
			{
				G_ThingBlast(ent, origin, points); // (a crate is thrown and turned - g_thingPhysics 2)
			}
		}
		}

	G_BlastShieldEnd(&shield, origin, radius);

#ifndef SP_GAME
	return hit_client;
#endif
	}

//Combat Reward Code
#ifdef SP_GAME
constexpr auto FATIGUE_DAMAGEBONUS = 25; //the bonus npc,s get for meditating;
constexpr auto FATIGUE_KILLBONUS = 10; //the bonus you get for killing another player;
constexpr auto FATIGUE_HURTBONUSMAX = 5; //the bonus you get for hurting another player alot;
constexpr auto FATIGUE_HURTBONUS = 3; //the bonus you get for hurting another player;
constexpr auto FATIGUE_SMALLBONUS = 2; //the bonus you get for hurting another player a small amount;
#else
#define FATIGUE_DAMAGEBONUS 25 //the bonus npc,s get for meditating;
#define FATIGUE_KILLBONUS 10 //the bonus you get for killing another player;
#define FATIGUE_HURTBONUSMAX 5 //the bonus you get for hurting another player alot;
#define FATIGUE_HURTBONUS 3 //the bonus you get for hurting another player;
#define FATIGUE_SMALLBONUS 2 //the bonus you get for hurting another player a small amount;
#endif

void AddFatigueKillBonus(const gentity_t * attacker, const gentity_t * victim, const int mod)
{
	// Validate attacker and victim first
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Compute block‑button state safely
	const qboolean is_holding_block_button =
		((attacker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
		? qtrue
		: qfalse;

	// Ignore turret/vehicle weapons
#ifdef SP_GAME
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_GRIP ||
		mod == MOD_LIGHTNING_STRIKE ||
		mod == MOD_FORCE_LIGHTNING ||
		mod == MOD_FORCE_DRAIN)
	{
		return;
	}

	// SJE disabled
	if (g_SerenityJediEngineMode->integer == 0)
	{
#else
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_LIGHTNING ||
		bg_spSaber && mod == MOD_FORCE_DARK) // (as SP: grip, drain)
	{
#endif
		return;
	}

	// BLOCK‑SPAMMER CHECK
	if (is_holding_block_button == qtrue &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{
#ifdef SP_GAME
		// Reduced bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#endif
			// Reduced bonus
			WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUSMAX);
#ifdef SP_GAME
		}
		else
		{
#endif
#ifndef SP_GAME
			if (!bg_spSaber) // (SP gives block points only)
#endif
				WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUSMAX);
		}
#ifdef SP_GAME
	}
	else
	{
		// Full kill bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#else
	else
	{
#endif
		// Full kill bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_KILLBONUS);
#ifdef SP_GAME
	}
	else
	{
#endif
#ifndef SP_GAME
		if (!bg_spSaber) // (SP gives block points only)
#endif
			WP_ForcePowerRegenerate(attacker, FATIGUE_KILLBONUS);
#ifdef SP_GAME
	}
#endif

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
	}
		}
	}

void AddFatigueHurtBonus(const gentity_t * attacker, const gentity_t * victim, const int mod)
{// Normaly gives this bonus for block bolt kills. But also gives it for regular saber kills, to reward aggressive play and not just turtling.
 // Validate attacker and victim first
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Compute block‑button state safely
	const qboolean is_holding_block_button =
		((attacker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
		? qtrue
		: qfalse;

	// Ignore turret/vehicle weapons
#ifdef SP_GAME
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_GRIP ||
		mod == MOD_LIGHTNING_STRIKE ||
		mod == MOD_FORCE_LIGHTNING ||
		mod == MOD_FORCE_DRAIN)
	{
		return;
	}

	// SJE disabled
	if (g_SerenityJediEngineMode->integer == 0)
	{
#else
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_LIGHTNING ||
		bg_spSaber && mod == MOD_FORCE_DARK) // (as SP: grip, drain)
	{
#endif
		return;
	}

	// BLOCK‑SPAMMER CHECK
	if (is_holding_block_button == qtrue &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{//probably blocking bolt back, so give a smaller bonus to prevent block‑spamming
#ifdef SP_GAME
		// Reduced bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#endif
			// Reduced bonus
			WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
		}
		else
		{
#endif
#ifndef SP_GAME
			if (!bg_spSaber) // (SP gives block points only)
#endif
				WP_ForcePowerRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
		}
#endif
	}
	else
	{// Not blocking, so give full hurt bonus for saber hit
#ifdef SP_GAME
		// Full hurt bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#endif
			// Full hurt bonus
			WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUS);
#ifdef SP_GAME
		}
		else
		{
#endif
#ifndef SP_GAME
			if (!bg_spSaber) // (SP gives block points only)
#endif
				WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUS);
#ifdef SP_GAME
		}
#endif

		// Reset fatigue chain if too high
		if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
		{
			attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
		}
	}
	}

void AddFatigueHurtBonusMax(const gentity_t * attacker, const gentity_t * victim, const int mod)
{
	// Validate attacker and victim first
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Compute block‑button state safely
	const qboolean is_holding_block_button =
		((attacker->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0)
		? qtrue
		: qfalse;

	// Ignore turret/vehicle weapons
#ifdef SP_GAME
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_GRIP ||
		mod == MOD_LIGHTNING_STRIKE ||
		mod == MOD_FORCE_LIGHTNING ||
		mod == MOD_FORCE_DRAIN)
	{
		return;
	}

	// SJE disabled
	if (g_SerenityJediEngineMode->integer == 0)
	{
#else
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_LIGHTNING ||
		bg_spSaber && mod == MOD_FORCE_DARK) // (as SP: grip, drain)
	{
#endif
		return;
	}

	// BLOCK‑SPAMMER CHECK
	if (is_holding_block_button == qtrue &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{//probably blocking bolt back, so give a smaller bonus to prevent block‑spamming
#ifdef SP_GAME
		// Reduced bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#endif
			// Reduced bonus
			WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
		}
		else
		{
#endif
#ifndef SP_GAME
			if (!bg_spSaber) // (SP gives block points only)
#endif
				WP_ForcePowerRegenerate(attacker, FATIGUE_SMALLBONUS);
		}
#ifdef SP_GAME
	}
	else
	{
		// Full max hurt bonus
		if (g_SerenityJediEngineMode->integer == 2)
		{
#else
	else
	{
#endif
		// Full max hurt bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUSMAX);
#ifdef SP_GAME
	}
	else
	{
#endif
#ifndef SP_GAME
		if (!bg_spSaber) // (SP gives block points only)
#endif
			WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUSMAX);
#ifdef SP_GAME
	}
#endif

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
	}
		}
	}

void AddFatigueMeleeBonus(const gentity_t * attacker, const gentity_t * victim)
{
	// Validate attacker and victim
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

#ifdef SP_GAME
	// Apply melee bonus
	if (g_SerenityJediEngineMode->integer == 2)
	{
#else
	// Ignore turret/vehicle weapons
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}
#endif

	// Apply melee bonus
	WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
	}
	else
	{
#endif
#ifndef SP_GAME
		if (!bg_spSaber) // (SP gives block points only)
#endif
			WP_ForcePowerRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
			}
#endif
}

void AddNPCBlockPointBonus(const gentity_t * self)
{
	// Add block‑point bonus
	WP_BlockPointsRegenerate(self, FATIGUE_DAMAGEBONUS);

	// Reset fatigue chain if too high
	if (self->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
	{
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
	}
}

#ifdef SP_GAME
/*
============================================================================
Mission NPCs knocked down instead of killed (2026-12-17, Jace; MP's downed / revive for players, g_target.c)

The NPCs a mission fails without (escorts, those you defend - the list below, SJE's FL_GODMODE list in NPC_stats.cpp)
are put down by a lethal hit instead of dying: they lie there at 1 health, enemies leave them, and the player who holds
USE next to one for 3 s revives it with 40 % of its health. Unhelped for 60 s it dies; revived g_missionReviveMax (3)
times in its life, the next lethal hit kills it - and the mission fails as before. Drowning, lava, crushers and falls
still kill. A pulsing symbol is over each one that is down (cg_draw.cpp CG_DrawDownedNPCs).
g_missionNPCRevive 0: as before.
============================================================================
*/
#define NPC_DOWN_BLEED		60000	// ms down before it dies
#define NPC_DOWN_REVIVE		3000	// ms of USE held next to it
#define NPC_DOWN_RANGE		96.0f	// how close the player must be

typedef struct
{
	const void* npc;	// the NPC this is for (its NPC_t): the slot's next NPC is not down
	int downTime;		// level.time it went down, 0 = up
	int revives;		// times revived in this life
	int reviveWork;		// ms of USE the player has held next to it
	int lastWork;		// level.time he last worked on it
	int nextNote;
} npcDown_t;

static npcDown_t s_npcDown[MAX_GENTITIES];

static qboolean G_NPCReviveOn()
{
	static cvar_t* revive = nullptr;
	if (!revive)
	{
		revive = gi.cvar("g_missionNPCRevive", "1", CVAR_ARCHIVE);
	}
	return revive && revive->integer ? qtrue : qfalse;
}

static int G_NPCReviveMax()
{
	static cvar_t* max = nullptr;
	if (!max)
	{
		max = gi.cvar("g_missionReviveMax", "3", CVAR_ARCHIVE);
	}
	return max ? max->integer : 3;
}

// the NPCs a mission fails without (as SJE's FL_GODMODE list in NPC_stats.cpp)
static qboolean G_NPCIsMissionCritical(const gentity_t * ent)
{
	if (!ent || !ent->NPC || !ent->client || !ent->NPC_type || ent->client->playerTeam != TEAM_PLAYER)
	{
		return qfalse;
	}
	if (!Q_stricmp("rosh_penin_noforce", ent->NPC_type) || !Q_stricmp("chewie", ent->NPC_type)
		|| !Q_stricmp("chewie2", ent->NPC_type))
	{
		return qtrue;
	}
	if (com_outcast && com_outcast->integer == 1)
	{
		static const char* const outcast[] = {
			"jan", "jan2", "JanJK2", "lando",
			"prisoner", "prisoner2", "prisoner3", "prisoner4", "prisoner5", "prisoner6", "prisoner7", "prisoner8",
			"elder", "elder2", "elder3", "elder4", "elder5", "elder6", "elder7", "elder8", "LukeJK2"
		};
		for (const char* name : outcast)
		{
			if (!Q_stricmp(name, ent->NPC_type))
			{
				return qtrue;
			}
		}
		switch (ent->client->NPC_class)
		{
		case CLASS_LANDO:
		case CLASS_JAN:
		case CLASS_PRISONER:
			return qtrue;
		default:
			break;
		}
	}
	return qfalse;
}

static npcDown_t* G_NPCDownSlot(const gentity_t * ent)
{
	if (!ent || ent->s.number <= 0 || ent->s.number >= MAX_GENTITIES || !ent->NPC)
	{
		return nullptr;
	}
	npcDown_t* d = &s_npcDown[ent->s.number];
	if (d->npc != ent->NPC)
	{
		memset(d, 0, sizeof * d);
		d->npc = ent->NPC;
	}
	return d;
}

static const char* G_NPCDownName(const gentity_t * ent)
{
	return ent->fullName && ent->fullName[0] ? ent->fullName : ent->NPC_type ? ent->NPC_type : "";
}

static const char* G_NPCDownHim(const gentity_t * ent)
{
	return ent->client->NPC_class == CLASS_JAN || ent->NPC_type && !Q_stricmpn(ent->NPC_type, "jan", 3) ? "her" : "him";
}

// cgame: the level.time this entity went down, 0 = not down
int G_NPCDownedTime(const int entNum)
{
	if (entNum <= 0 || entNum >= MAX_GENTITIES || !s_npcDown[entNum].downTime)
	{
		return 0;	// (the small list first: every drawn frame asks for all 1024 entities)
	}
	const gentity_t* ent = &g_entities[entNum];
	if (!ent->inuse || !ent->NPC || !ent->client || ent->health <= 0 || s_npcDown[entNum].npc != ent->NPC)
	{
		return 0;
	}
	return s_npcDown[entNum].downTime;
}

// G_FreeEntity: the slot's next one is not down
void G_NPCForgetDown(const int entNum)
{
	if (entNum > 0 && entNum < MAX_GENTITIES)
	{
		memset(&s_npcDown[entNum], 0, sizeof s_npcDown[entNum]);
	}
}

/*
(2026-12-23) The saved game: who is down was only in s_npcDown, which is not saved. Saved while he lay there, he came
back on his feet with his 1 health and FL_NOTARGET, for good. WriteLevel puts it into two free bytes of his client,
ReadLevel takes it from there: he lies there again, with the seconds he had left.
*/
void G_NPCDownSave()
{
	for (int i = 1; i < globals.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->NPC || !ent->client)
		{
			continue;
		}
		const npcDown_t* d = &s_npcDown[i];
		const qboolean his = d->npc == ent->NPC ? qtrue : qfalse;
		int seconds = 0;
		if (G_NPCDownedTime(i))
		{
			seconds = (NPC_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000;
			seconds = seconds < 1 ? 1 : seconds;
		}
		ent->client->downSeconds = seconds;
		ent->client->downRevives = !his ? 0 : d->revives > 100 ? 100 : d->revives;
	}
}

void G_NPCDownLoad()
{
	memset(s_npcDown, 0, sizeof s_npcDown);
	for (int i = 1; i < globals.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->NPC || !ent->client || ent->client->downSeconds <= 0 && ent->client->downRevives <= 0)
		{
			continue;
		}
		npcDown_t* d = G_NPCDownSlot(ent);
		if (!d)
		{
			continue;
		}
		d->revives = ent->client->downRevives > 0 ? ent->client->downRevives : 0;
		if (ent->client->downSeconds > 0 && ent->health > 0)
		{
			d->downTime = level.time - (NPC_DOWN_BLEED - ent->client->downSeconds * 1000);
			d->downTime = d->downTime ? d->downTime : 1;
		}
	}
}

// G_Damage, when a hit would kill targ: qtrue = it is down at 1 health instead
qboolean G_NPCDownInstead(gentity_t * targ, const int mod)
{
	if (!G_NPCReviveOn() || !G_NPCIsMissionCritical(targ))
	{
		return qfalse;
	}
	npcDown_t* d = G_NPCDownSlot(targ);
	if (!d)
	{
		return qfalse;
	}
	if (d->downTime)
	{
		return qtrue; // already down: damage doesn't finish it
	}
	if (G_NPCReviveMax() > 0 && d->revives >= G_NPCReviveMax())
	{
		return qfalse; // revived as often as one life allows
	}
	switch (mod)
	{
	case MOD_WATER:
	case MOD_SLIME:
	case MOD_LAVA:
	case MOD_CRUSH:
	case MOD_FALLING:
	case MOD_TRIGGER_HURT:
		return qfalse;
	default:
		break;
	}
	d->downTime = level.time;
	d->reviveWork = 0;
	d->lastWork = 0;
	d->nextNote = level.time + 10000;
	targ->flags |= FL_NOTARGET;
	targ->enemy = nullptr;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		if (other->inuse && other->NPC && other->enemy == targ)
		{
			other->enemy = nullptr; // its attackers leave it
		}
	}
	NPC_SetAnim(targ, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " is down!\n" S_COLOR_WHITE "Stand next to %s and hold USE to revive.\n\"",
		G_NPCDownName(targ), G_NPCDownHim(targ));
	return qtrue;
}

// NPC_Think: qtrue = it is down and lies there (its AI and scripts rest) until revived or bled out
qboolean G_NPCDownThink(gentity_t * npc)
{
	if (!npc || npc->s.number <= 0 || npc->s.number >= MAX_GENTITIES || !npc->NPC || !npc->client
		|| s_npcDown[npc->s.number].npc != npc->NPC || !s_npcDown[npc->s.number].downTime)
	{
		return qfalse;
	}
	npcDown_t* d = &s_npcDown[npc->s.number];
	if (npc->health <= 0)
	{
		d->downTime = 0;
		npc->flags &= ~FL_NOTARGET;
		return qfalse;
	}
	if (level.time - d->downTime > NPC_DOWN_BLEED)
	{
		gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " was not revived in time.\n\"", G_NPCDownName(npc));
		d->downTime = 0;
		d->revives = G_NPCReviveMax() > 0 ? G_NPCReviveMax() : 1000; // (no going down again)
		npc->flags &= ~(FL_NOTARGET | FL_GODMODE | FL_UNDYING);
		G_Damage(npc, nullptr, nullptr, nullptr, nullptr, npc->health + 1000, DAMAGE_NO_PROTECTION, MOD_UNKNOWN);
		return qtrue;
	}
	npc->health = 1;
	npc->client->ps.stats[STAT_HEALTH] = 1;
	npc->client->ps.velocity[0] = npc->client->ps.velocity[1] = 0;
	npc->enemy = nullptr;
	if (npc->client->ps.legsAnim != BOTH_KNOCKDOWN1)
	{
		NPC_SetAnim(npc, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	// held on its last frame (lying) while it is down
	if (npc->client->ps.legsAnimTimer < 500)
	{
		npc->client->ps.legsAnimTimer = 500;
	}
	if (npc->client->ps.torsoAnimTimer < 500)
	{
		npc->client->ps.torsoAnimTimer = 500;
	}
	if (level.time >= d->nextNote && (!d->lastWork || level.time - d->lastWork > 250))
	{
		d->nextNote = level.time + 10000;
		gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " is down (%i s).\n" S_COLOR_WHITE "Hold USE next to %s to revive.\n\"",
			G_NPCDownName(npc), (NPC_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000, G_NPCDownHim(npc));
	}
	return qtrue;
}

static qboolean s_playerReviving = qfalse; // the player is in the revive anim
extern void G_Pazaak_Revived(const gentity_t* reviver, const gentity_t* revived); // g_pazaak.c

// (2026-12-25, dennis) he stopped reviving, or the NPC is up: the anim lets go of him at once, as MP
// (g_target.c G_MissionReviveAnimEnd)
static void G_NPCReviveEnd(gentity_t * player)
{
	if (!s_playerReviving)
	{
		return;
	}
	s_playerReviving = qfalse;
	if (!player || !player->client || player->health <= 0)
	{
		return;
	}
	// (2026-12-26) USE was held for the revive, not for a dodge: with a direction pressed as he let go he went into
	// BOTH_DODGE_* for a second instead of walking (PM_UpdateViewAngles, MBF_MELEEDODGE)
	player->client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEDODGE);
	player->client->ps.DodgeStartTime = 0;
	player->client->ps.DodgeLastStartTime = level.time;
	if (player->client->ps.legsAnim == BOTH_CROUCH1IDLE)
	{
		player->client->ps.legsAnimTimer = 0;
		// ... and stands: with the timer alone at 0 a player who stood still stayed in the kneel until he walked (seen in
		// SP, 2026-12-25). Only the legs, no hold: the pmove puts its own stand (gun, saber, fists) over it at once
		if (!(player->client->ps.pm_flags & PMF_DUCKED))
		{
			NPC_SetAnim(player, SETANIM_LEGS, BOTH_STAND1, SETANIM_FLAG_OVERRIDE);
		}
	}
	if (player->client->ps.torsoAnim == BOTH_CONSOLE1)
	{
		player->client->ps.torsoAnimTimer = 0;
	}
}

// cgame: he revives someone, so his view is held but the camera may turn (cg_view.c CG_DownedLook)
qboolean G_PlayerReviving()
{
	const gentity_t* player = &g_entities[0];
	return s_playerReviving && player->inuse && player->client && player->health > 0
		&& player->client->ps.torsoAnim == BOTH_CONSOLE1 ? qtrue : qfalse;
}

// ClientThink, the player: holding USE next to a downed mission NPC revives it
void G_NPCReviveThink(gentity_t * player, usercmd_t * ucmd)
{
	if (!player || !player->client || player->health <= 0 || !(ucmd->buttons & BUTTON_USE))
	{
		G_NPCReviveEnd(player);
		return;
	}
	gentity_t* target = nullptr;
	float best = NPC_DOWN_RANGE;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		if (!G_NPCDownedTime(i))
		{
			continue;
		}
		const float dist = Distance(player->currentOrigin, other->currentOrigin);
		if (dist < best)
		{
			best = dist;
			target = other;
		}
	}
	if (!target)
	{
		G_NPCReviveEnd(player);
		return;
	}
	npcDown_t* d = &s_npcDown[target->s.number];
	const int frame = level.time - d->lastWork;
	if (!d->lastWork || frame > 250)
	{
		d->reviveWork = 0; // (let go: from the start)
	}
	else if (frame > 0)
	{
		d->reviveWork += frame;
	}
	d->lastWork = level.time;

	if (d->reviveWork >= NPC_DOWN_REVIVE)
	{
		int health = target->client->ps.stats[STAT_MAX_HEALTH] * 40 / 100 > 0 ? target->client->ps.stats[STAT_MAX_HEALTH] * 40 / 100 : 1;
		d->downTime = 0;
		d->reviveWork = 0;
		d->lastWork = 0;
		d->revives++;
		G_Pazaak_Revived(player, target); // no shop or pazaak menu for either for 10 s
		target->flags &= ~FL_NOTARGET;
		target->health = health;
		target->client->ps.stats[STAT_HEALTH] = health;
		NPC_SetAnim(target, SETANIM_BOTH, BOTH_GETUP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (G_NPCReviveMax() > 0)
		{
			gi.SendServerCommand(0, d->revives >= G_NPCReviveMax()
				? "cp \"%s" S_COLOR_GREEN " revived.\n" S_COLOR_WHITE "Revive %i of %i: the last one.\n\""
				: "cp \"%s" S_COLOR_GREEN " revived.\n" S_COLOR_WHITE "Revive %i of %i.\n\"",
				G_NPCDownName(target), d->revives, G_NPCReviveMax());
		}
		else
		{
			gi.SendServerCommand(0, "cp \"%s" S_COLOR_GREEN " revived.\n\"", G_NPCDownName(target));
		}
		G_NPCReviveEnd(player);
		return;
	}
	// kneeling at it and working on it, as MP's revive: no moving while he does
	s_playerReviving = qtrue;
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
	if (player->client->ps.legsAnim != BOTH_CROUCH1IDLE || player->client->ps.legsAnimTimer < 200)
	{
		NPC_SetAnim(player, SETANIM_LEGS, BOTH_CROUCH1IDLE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		player->client->ps.legsAnimTimer = 300;
	}
	if (player->client->ps.torsoAnim != BOTH_CONSOLE1 || player->client->ps.torsoAnimTimer < 200)
	{
		NPC_SetAnim(player, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		player->client->ps.torsoAnimTimer = 300;
	}
	{
		static int nextBar;
		if (level.time >= nextBar || d->reviveWork < 60)
		{
			char bar[32] = { 0 };
			const int filled = d->reviveWork * 20 / NPC_DOWN_REVIVE;
			for (int i = 0; i < 20; i++)
			{
				bar[i] = i < filled ? '|' : '.';
			}
			nextBar = level.time + 150;
			gi.SendServerCommand(0, "cp \"Reviving %s" S_COLOR_WHITE "\n" S_COLOR_GREEN "%s\n\"", G_NPCDownName(target), bar);
		}
	}
}
#else
void G_DodgeDrain(const gentity_t * victim, const gentity_t * attacker, int amount)
{
	if (victim == NULL)
	{
		return;
	}

	// Analyzer-safe pointer
	gclient_t* client = victim->client;

	// If somehow no client, bail safely
	if (client == NULL)
	{
		return;
	}

	// Friendly fire disabled
	if (!g_friendlyFire.integer && OnSameTeam(victim, attacker))
	{
		return;
	}

	// Godmode
	if (victim->flags & FL_GODMODE)
	{
		return;
	}

	// Protect halves DP drain
	if (client->ps.fd.forcePowersActive & (1 << FP_PROTECT))
	{
		amount /= 2;
		if (amount < 1)
		{
			amount = 1;
		}
	}

	// Apply DP drain
	client->ps.stats[STAT_DODGE] -= amount;

	// DFA bonus mishap
	if (attacker != NULL &&
		attacker->client != NULL &&
		attacker->client->ps.torsoAnim == saberMoveData[16].animToUse)
	{
		client->ps.saberFatigueChainCount += MISHAPLEVEL_OVERLOAD;
	}

	// Clamp
	if (client->ps.stats[STAT_DODGE] < 0)
	{
		client->ps.stats[STAT_DODGE] = 0;
	}
}
#endif