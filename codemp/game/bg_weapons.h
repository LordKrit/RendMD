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

#pragma once

// Filename:-	bg_weapons.h
//
// This crosses both client and server.  It could all be crammed into bg_public, but isolation of this type of data is best.

typedef enum
{
	WP_NONE,            // selectable never in the game, not even with give all

	WP_STUN_BATON,       // selectable only for BCLASS_JAWA unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_MELEE,            // selectable for all classes.
	WP_SABER,            // selectable only if Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_BRYAR_PISTOL,     // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_BLASTER,          // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_DISRUPTOR,        // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_BOWCASTER,        // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_REPEATER,         // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_DEMP2,            // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_FLECHETTE,        // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_ROCKET_LAUNCHER,  // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_THERMAL,          // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_TRIP_MINE,        // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_DET_PACK,         // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_CONCUSSION,       // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD

	// new guns
	WP_BATTLEDROID,      // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_THEFIRSTORDER,    // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_CLONECARBINE,     // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_REBELBLASTER,     // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_CLONERIFLE,       // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_CLONECOMMANDO,    // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_Z6_ROTARY_CANNON, // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_REBELRIFLE,       // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_REY,              // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_JANGO,            // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_BOBA,             // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_CLONEPISTOL,      // selectable for all classes except BCLASS_SBD AND Bot_Is_Saber_Class(ent) unless cheats are on, then it is selectable for all classes except BCLASS_SBD
	WP_DROIDEKA,         // the droideka's twin arm blasters (from MovieDuels SP), for droideka NPCs
	WP_NOGHRI_STICK,     // the noghri stick (from SJE): poison dart + gas cloud, alt fire swings the stick
	WP_TUSKEN_RIFLE,     // the tusken rifle (from SJE SP): the primary fire swings the butt, the alt fire shoots
	WP_TUSKEN_STAFF,     // the tusken staff (gaffi stick, from SJE SP): swings only, the alt fire is the lunge
	WP_WRIST_BLASTER,    // SP's wrist blaster (2026-12-15): Boba, Jango, the mandalorians; the clone commando's bolt
	//end of new guns

	WP_BRYAR_OLD,        // Only BCLASS_SBD can select this from WP_MELEE and back to WP_MELEE if cycling weapons
	WP_EMPLACED_GUN,     // Not selectable in any cases even with cheats on
	WP_TURRET,           // Not selectable in any cases even with cheats on. Slot 32 since the noghri stick: never owned,
	// so never in STAT_WEAPONS (32 bits, sent in MAX_WEAPONS bits) or a weapon disable mask
	WP_ATST_MAIN,        // SP's AT-ST main cannons (2026-12-12): the AT-ST NPC's weapons, after the turret so nothing
	// selectable moves. Owned in STAT_WEAPONS2 (BG_GiveWeapon); not selectable, never in a weapon disable mask
	WP_ATST_SIDE,        // SP's AT-ST side guns: the blaster cannon, alt fire the concussion rocket

	WP_NUM_WEAPONS
} weapon_t;

// weapons below this fit the 32 bit STAT_WEAPONS / g_weaponDisable masks: loops over weapon bits stop here (1 << 32 is undefined)
#define WP_NUM_OWNABLE_WEAPONS	WP_TURRET

// owned weapons (2026-10-25, widened past 32 weapons): STAT_WEAPONS holds weapons 0-31, STAT_WEAPONS2 weapons 32-63
// (the engine sends both in 32 bits, msg.cpp). Every owned-weapon bit goes through these: never 1 << weapon on
// STAT_WEAPONS, that is undefined from weapon 32 on.
#define WP_STAT_INDEX(w)			((w) < 32 ? STAT_WEAPONS : STAT_WEAPONS2)
#define WP_STAT_BIT(w)				(1u << ((unsigned)(w) & 31u))
#define BG_HasWeapon(stats, w)		(((unsigned)(stats)[WP_STAT_INDEX(w)] & WP_STAT_BIT(w)) != 0)
#define BG_GiveWeapon(stats, w)		((stats)[WP_STAT_INDEX(w)] |= (int)WP_STAT_BIT(w))
#define BG_TakeWeapon(stats, w)		((stats)[WP_STAT_INDEX(w)] &= ~(int)WP_STAT_BIT(w))
#define BG_ClearWeapons(stats)		((stats)[STAT_WEAPONS] = 0, (stats)[STAT_WEAPONS2] = 0)
#define BG_SetOnlyWeapon(stats, w)	(BG_ClearWeapons(stats), BG_GiveWeapon(stats, w))
#define BG_HasAnyWeapon(stats)		((stats)[STAT_WEAPONS] != 0 || (stats)[STAT_WEAPONS2] != 0)
#define WP_MASK_HAS(mask, w)		((w) < 32 && ((unsigned)(mask) & (1u << ((unsigned)(w) & 31u))) != 0) // a 32 bit weapon mask
#define WP_MASK_ADD(mask, w)		((w) < 32 ? ((mask) |= (int)(1u << ((unsigned)(w) & 31u))) : (mask)) // (g_weaponDisable, siege class, NPC): weapons 32+ never in one

#define FIRST_SELECTABLE_WEAPON		WP_STUN_BATON  // this is the first weapon for next and prev weapon switching
#define LAST_SELECTABLE_WEAPON	    WP_BRYAR_OLD   //anything > this will be considered not player useable

#define WP_MELEEONLY		524283
#define WP_SABERSONLY		524279
#define WP_MELEESABERS		524275
#define WP_NOEXPLOS			28672

#define WP_ALLDISABLED		524287
#define FP_ALLDISABLED		262143

typedef enum //# ammo_e
{
	AMMO_NONE,
	AMMO_FORCE,
	// AMMO_PHASER
	AMMO_BLASTER,
	// AMMO_STARFLEET,
	AMMO_POWERCELL,
	// AMMO_ALIEN,
	AMMO_METAL_BOLTS,
	AMMO_ROCKETS,
	AMMO_EMPLACED,
	AMMO_THERMAL,
	AMMO_TRIPMINE,
	AMMO_DETPACK,
	AMMO_MAX
} ammo_t;

typedef struct weaponData_s
{

	int ammoIndex; // Index to proper ammo slot
	int ammoLow; // Count when ammo is low

	int energyPerShot; // Amount of energy used per shot
	int fireTime; // Amount of time between firings
	int range; // Range of weapon

	int altEnergyPerShot; // Amount of energy used for alt-fire
	int altFireTime; // Amount of time between alt-firings
	int altRange; // Range of alt-fire

	int chargeSubTime; // ms interval for subtracting ammo during charge
	int altChargeSubTime; // above for secondary

	int chargeSub; // amount to subtract during charge on each interval
	int altChargeSub; // above for secondary

	int maxCharge; // stop subtracting once charged for this many ms
	int altMaxCharge; // above for secondary
} weaponData_t;

typedef struct ammoData_s
{
	//	char	icon[32];	// Name of ammo icon file
	int max; // Max amount player can hold of ammo
} ammoData_t;

extern weaponData_t weaponData[WP_NUM_WEAPONS];
extern ammoData_t ammoData[AMMO_MAX];

// Missions: SP's shot delays and shot costs in weaponData (bg_weapons.c); the game and every player's game with the
// same answer
// (int, not qboolean: this header is read before q_shared.h in places)
// Cooking a thermal detonator (g_thermalCook; g_weapon.c WP_ThermalCookTime): a player's fuse as g_weapon.c has it
// (TD_TIME, in a mission with SP's weapons SPW_TD_TIME) and the warning beep before it goes off
// (thermalDetonatorExplode). BG_ThermalCookTime: ms a player can hold one ready before it goes off, 0 = no cooking.
#define THERMAL_FUSE_MP		2000
#define THERMAL_FUSE_SP		4000
#define THERMAL_FUSE_WARN	500
int BG_ThermalCookTime(int cook);
void BG_MissionWeaponData(int sp);
int BG_MissionWeaponsSP(void);
// SP's numbers for the weapons, the Force and the moves, by the game type and the three settings (bg_pmove.c)
extern int bg_spForce, bg_spMoves, bg_spSaber;
float BG_PlayerHalfWidth(void);
void BG_SPNumbers(int gametype, int weapons, int force, int moves, int saber);
// Force speed and rage slow the world down in the player's own game (bg_pmove.c)
extern float bg_worldScale;
float BG_ForceMoveMod(int powers);
float BG_ForceAnimMod(int powers, int anim);

// Specific weapon information

#define DEFAULT_SHOTGUN_SPREAD	700
#define DEFAULT_SHOTGUN_COUNT	11

#define	LIGHTNING_RANGE		768
