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

// bg_weapons.c -- part of bg_pmove functionality

#include <qcommon/q_math.h>
#include "bg_weapons.h"

// Muzzle point table...
vec3_t WP_muzzlePoint[WP_NUM_WEAPONS] =
{
	//	Fwd,	right,	up.
	{ 0,     0,       0 }, // WP_NONE,
	{ 0,     8,       0 }, // WP_STUN_BATON,
	{ 0,     8,       0 }, // WP_MELEE,
	{ 8,     16,      0 }, // WP_SABER,
	{ 12,    6,      -6 }, // WP_BRYAR_PISTOL,
	{ 12,    6,      -6 }, // WP_BLASTER,
	{ 12,    6,      -6 }, // WP_DISRUPTOR,
	{ 12,    2,      -6 }, // WP_BOWCASTER,
	{ 12,    4.5,    -6 }, // WP_REPEATER,
	{ 12,    6,      -6 }, // WP_DEMP2,
	{ 12,    6,      -6 }, // WP_FLECHETTE,
	{ 12,    8,      -4 }, // WP_ROCKET_LAUNCHER,
	{ 12,    0,      -4 }, // WP_THERMAL,
	{ 12,    0,      -10 }, // WP_TRIP_MINE,
	{ 12,    0,      -4 }, // WP_DET_PACK,
	{ 12,    6,      -6 }, // WP_CONCUSSION

	{ 12,	6,		-6 },	// WP_BATTLEDROID,
	{ 12,	6,		-6 },	// WP_THEFIRSTORDER,
	{ 12,	6,		-6 },	// WP_CLONECARBINE,
	{ 12,	6,		-6 },	// WP_REBELBLASTER,
	{ 12,	6,		-6 },	// WP_CLONERIFLE,
	{ 12,	6,		-6 },	// WP_CLONECOMMANDO,
	{ 12,	6,		-6 },	// WP_Z6_ROTARY_CANNON,
	{ 12,	6,		-6 },	// WP_REBELRIFLE,
	{ 12,	6,		-6 },	// WP_REY,
	{ 12,	6,		-6 },	// WP_JANGO,
	{ 12,	6,		-6 },	// WP_BOBA,
	{ 12,	6,		-6 },	// WP_CLONEPISTOL,
	{ 12,	8,		-6 },	// WP_DROIDEKA, (right arm)
	{ 12,	6,		-6 },	// WP_NOGHRI_STICK,
	{ 12,	6,		-6 },	// WP_TUSKEN_RIFLE,
	{ 12,	6,		-6 },	// WP_TUSKEN_STAFF,
	{ 12,	6,		-6 },	// WP_WRIST_BLASTER,

	{ 12,    6,      -6 }, // WP_BRYAR_OLD,
};

vec3_t WP_muzzlePoint2[WP_NUM_WEAPONS] =
{
	//	Fwd,	right,	up.
	{ 0,      0,      0 }, // WP_NONE,
	{ 0,      8,      0 }, // WP_STUN_BATON,
	{ 0,      8,      0 }, // WP_MELEE,
	{ 8,      16,     0 }, // WP_SABER,
	{ 12,    -6,     -6 }, // WP_BRYAR_PISTOL,
	{ 12,    -6,     -6 }, // WP_BLASTER,
	{ 12,    -6,     -6 }, // WP_DISRUPTOR,
	{ 12,    -8,     -6 }, // WP_BOWCASTER,
	{ 12,    -6.5,   -6 }, // WP_REPEATER,
	{ 12,    -7,     -6 }, // WP_DEMP2,
	{ 12,    -8,     -6 }, // WP_FLECHETTE,
	{ 12,    -8,     -4 }, // WP_ROCKET_LAUNCHER,
	{ 12,    -5.5,   -4 }, // WP_THERMAL,
	{ 12,     0,     -10 }, // WP_TRIP_MINE,
	{ 12,     0,     -4 }, // WP_DET_PACK,
	{ 12,    -6,     -6 }, // WP_CONCUSSION

	{ 12,	-6,		-6 },	// WP_BATTLEDROID,
	{ 12,	-6,		-6 },	// WP_THEFIRSTORDER,
	{ 12,	-6,		-6 },	// WP_CLONECARBINE,
	{ 12,	-6,		-6 },	// WP_REBELBLASTER,
	{ 12,	-6,		-6 },	// WP_CLONERIFLE,
	{ 12,	-6,		-6 },	// WP_CLONECOMMANDO,
	{ 12,	-6,		-6 },	// WP_Z6_ROTARY_CANNON,
	{ 12,	-6,		-6 },	// WP_REBELRIFLE,
	{ 12,	-6,		-6 },	// WP_REY,
	{ 12,	-6,		-6 },	// WP_JANGO,
	{ 12,	-6,		-6 },	// WP_BOBA,
	{ 12,	-6,		-6 },	// WP_CLONEPISTOL,
	{ 12,	-8,		-6 },	// WP_DROIDEKA, (left arm)
	{ 12,	-6,		-6 },	// WP_NOGHRI_STICK,
	{ 12,	-6,		-6 },	// WP_TUSKEN_RIFLE,
	{ 12,	-6,		-6 },	// WP_TUSKEN_STAFF,
	{ 12,	-6,		-6 },	// WP_WRIST_BLASTER,

	{ 12,    -6,     -6 }, // WP_BRYAR_OLD,
};

weaponData_t weaponData[WP_NUM_WEAPONS] =
{
	{
		// WP_NONE
		//		"No Weapon",			//	char	classname[32];		// Spawning name
		AMMO_NONE, //	int		ammoIndex;			// Index to proper ammo slot
		0, //	int		ammoLow;			// Count when ammo is low
		0, //	int		energyPerShot;		// Amount of energy used per shot
		0, //	int		fireTime;			// Amount of time between firings
		0, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		0, //	int		altFireTime;		// Amount of time between alt-firings
		0, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_STUN_BATON
		//		"Stun Baton",			//	char	classname[32];		// Spawning name
		AMMO_NONE, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		0, //	int		energyPerShot;		// Amount of energy used per shot
		400, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		3000, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_MELEE
		//		"Melee",			//	char	classname[32];		// Spawning name
		AMMO_NONE, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		0, //	int		energyPerShot;		// Amount of energy used per shot
		400, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		400, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_SABER,
		//		"Lightsaber",			//	char	classname[32];		// Spawning name
		AMMO_NONE, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		0, //	int		energyPerShot;		// Amount of energy used per shot
		100, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		100, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_BRYAR_PISTOL,
		//		"Bryar Pistol",			//	char	classname[32];		// Spawning name
		AMMO_BLASTER, //	int		ammoIndex;			// Index to proper ammo slot
		0, //15,						//	int		ammoLow;			// Count when ammo is low
		0, //2,						//	int		energyPerShot;		// Amount of energy used per shot
		800, //400,					//	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //2,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		800, //400,					//	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //200,					//	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //1,						//int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0, //1500					//	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_BLASTER
		//		"E11 Blaster Rifle",	//	char	classname[32];		// Spawning name
		AMMO_BLASTER, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		2, //	int		energyPerShot;		// Amount of energy used per shot
		350, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		3, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		150, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_DISRUPTOR
		//		"Tenloss Disruptor Rifle",//	char	classname[32];		// Spawning name
		AMMO_POWERCELL, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		5, //	int		energyPerShot;		// Amount of energy used per shot
		600, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		6, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		1300, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		200, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		3, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		1700 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_BOWCASTER
		//		"Wookiee Bowcaster",		//	char	classname[32];		// Spawning name
		AMMO_POWERCELL, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		5, //	int		energyPerShot;		// Amount of energy used per shot
		1000, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		5, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		750, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		400, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		5, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		1700, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_REPEATER
		//		"Imperial Heavy Repeater",//	char	classname[32];		// Spawning name
		AMMO_METAL_BOLTS, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		100, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		15, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		800, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_DEMP2
		//		"DEMP2",				//	char	classname[32];		// Spawning name
		AMMO_POWERCELL, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		8, //	int		energyPerShot;		// Amount of energy used per shot
		500, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		6, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		900, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		250, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		3, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		2100 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_FLECHETTE
		//		"Golan Arms Flechette",	//	char	classname[32];		// Spawning name
		AMMO_METAL_BOLTS, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		10, //	int		energyPerShot;		// Amount of energy used per shot
		700, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		15, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		800, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_ROCKET_LAUNCHER
		//		"Merr-Sonn Missile System",	//	char	classname[32];		// Spawning name
		AMMO_ROCKETS, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		900, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		2, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		1200, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_THERMAL
		//		"Thermal Detonator",	//	char	classname[32];		// Spawning name
		AMMO_THERMAL, //	int		ammoIndex;			// Index to proper ammo slot
		0, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		800, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		1, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		400, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_TRIP_MINE
		//		"Trip Mine",			//	char	classname[32];		// Spawning name
		AMMO_TRIPMINE, //	int		ammoIndex;			// Index to proper ammo slot
		0, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		800, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		1, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		400, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_DET_PACK
		//		"Det Pack",				//	char	classname[32];		// Spawning name
		AMMO_DETPACK, //	int		ammoIndex;			// Index to proper ammo slot
		0, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		800, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		400, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_CONCUSSION
		//		"Concussion Rifle",		//	char	classname[32];		// Spawning name
		AMMO_METAL_BOLTS, //	int		ammoIndex;			// Index to proper ammo slot
		40, //	int		ammoLow;			// Count when ammo is low
		40, //	int		energyPerShot;		// Amount of energy used per shot
		800, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		50, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		1200, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{	// WP_BATTLEDROID,
//		"E-5 Carbine",			//	char	classname[32];		// Spawning name
		AMMO_BLASTER,			//	int		ammoIndex;			// Index to proper ammo slot
		5,						//	int		ammoLow;			// Count when ammo is low
		2,						//	int		energyPerShot;		// Amount of energy used per shot
		350,					//	int		fireTime;			// Amount of time between firings
		8192,					//	int		range;				// Range of weapon
		3,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		150,					//	int		altFireTime;		// Amount of time between alt-firings
		8192,					//	int		altRange;			// Range of alt-fire
		0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0,						//	int		altChargeSubTime;	// above for secondary
		0,						//	int		chargeSub;			// amount to subtract during charge on each interval
		0,						//int		altChargeSub;		// above for secondary
		0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
		0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_THEFIRSTORDER,
//		"F-11D",			//	char	classname[32];		// Spawning name
	  AMMO_BLASTER,			//	int		ammoIndex;			// Index to proper ammo slot
	  5,						//	int		ammoLow;			// Count when ammo is low
	  2,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  3,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  150,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_CLONECARBINE,
	//		"DC-15 Carbine",			//	char	classname[32];		// Spawning name
	  AMMO_METAL_BOLTS,			//	int		ammoIndex;			// Index to proper ammo slot
	  5,						//	int		ammoLow;			// Count when ammo is low
	  2,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  3,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  150,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_REBELBLASTER,
	//		"DH-17",			//	char	classname[32];		// Spawning name
	  AMMO_BLASTER,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  10,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  10,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  200,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_CLONERIFLE,
	//		"DC-15 Rifle",			//	char	classname[32];		// Spawning name
	  AMMO_METAL_BOLTS,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  1,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  2,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  150,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_CLONECOMMANDO,
	//		"DC-17M",			//	char	classname[32];		// Spawning name
	  AMMO_METAL_BOLTS,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  5,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  5,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  150,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_Z6_ROTARY_CANNON
		//		"Imperial Heavy Repeater",//	char	classname[32];		// Spawning name
	  AMMO_METAL_BOLTS,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  5,						//	int		energyPerShot;		// Amount of energy used per shot
	  300,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  5,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  150,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_REBELRIFLE,
	//		"A280",			//	char	classname[32];		// Spawning name
	  AMMO_POWERCELL,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  10,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  10,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  200,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_REY,
	//		"LPA NN-14",			//	char	classname[32];		// Spawning name
		AMMO_BLASTER,			//	int		ammoIndex;			// Index to proper ammo slot
		15,						//	int		ammoLow;			// Count when ammo is low
		1,						//	int		energyPerShot;		// Amount of energy used per shot
		800,					//	int		fireTime;			// Amount of time between firings
		8192,					//	int		range;				// Range of weapon
		2,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		800,					//	int		altFireTime;		// Amount of time between alt-firings
		8192,					//	int		altRange;			// Range of alt-fire
		0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0,//200,					//	int		altChargeSubTime;	// above for secondary
		0,						//	int		chargeSub;			// amount to subtract during charge on each interval
		0,//1,						//int		altChargeSub;		// above for secondary
		0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
		0,//1500					//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_JANGO,
	//		"Westar 34",			//	char	classname[32];		// Spawning name
	  AMMO_BLASTER,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  5,						//	int		energyPerShot;		// Amount of energy used per shot
	  300,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  5,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  500,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,//200,					//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,//1,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0,//1500					//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_BOBA,
	//		"EE-3",			//	char	classname[32];		// Spawning name
	  AMMO_POWERCELL,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  3,						//	int		energyPerShot;		// Amount of energy used per shot
	  350,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  25,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  850,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_CLONEPISTOL,
	//		"DC-17 Hand Pistol",			//	char	classname[32];		// Spawning name
	  AMMO_METAL_BOLTS,			//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  1,						//	int		energyPerShot;		// Amount of energy used per shot
	  800,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  2,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  800,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,//200,					//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,//1,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0,//1500					//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_DROIDEKA, (from MovieDuels SP's weapons.dat)
	//		"Droideka",			//	char	classname[32];		// Spawning name
	  AMMO_BLASTER,				//	int		ammoIndex;			// Index to proper ammo slot
	  15,						//	int		ammoLow;			// Count when ammo is low
	  0,						//	int		energyPerShot;		// Amount of energy used per shot
	  325,					//	int		fireTime;			// Amount of time between firings
	  8192,					//	int		range;				// Range of weapon
	  0,						//	int		altEnergyPerShot;	// Amount of energy used for alt-fire
	  250,					//	int		altFireTime;		// Amount of time between alt-firings
	  8192,					//	int		altRange;			// Range of alt-fire
	  0,						//	int		chargeSubTime;		// ms interval for subtracting ammo during charge
	  0,						//	int		altChargeSubTime;	// above for secondary
	  0,						//	int		chargeSub;			// amount to subtract during charge on each interval
	  0,						//int		altChargeSub;		// above for secondary
	  0,						//	int		maxCharge;			// stop subtracting once charged for this many ms
	  0,						//	int		altMaxCharge;		// above for secondary
	},
	{	// WP_NOGHRI_STICK (from SJE SP's weapons.dat; the alt fire is the stick swing)
		AMMO_POWERCELL, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		600, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		1000, //	int		altFireTime;		// Amount of time between alt-firings
		64, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_TUSKEN_RIFLE (from SJE SP's weapons.dat; the primary fire shoots, the alt fire is the butt bash and costs no ammo)
		//		"Tusken Rifle",	//	char	classname[32];		// Spawning name
		AMMO_POWERCELL, //	int		ammoIndex;			// Index to proper ammo slot
		15, //	int		ammoLow;			// Count when ammo is low
		3, //	int		energyPerShot;		// Amount of energy used per shot
		1000, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		600, //	int		altFireTime;		// Amount of time between alt-firings
		64, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_TUSKEN_STAFF (from SJE SP's weapons.dat: no ammo)
		//		"Tusken Staff",	//	char	classname[32];		// Spawning name
		AMMO_NONE, //	int		ammoIndex;			// Index to proper ammo slot
		5, //	int		ammoLow;			// Count when ammo is low
		0, //	int		energyPerShot;		// Amount of energy used per shot
		1000, //	int		fireTime;			// Amount of time between firings
		78, //	int		range;				// Range of weapon
		0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		1000, //	int		altFireTime;		// Amount of time between alt-firings
		96, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_WRIST_BLASTER (SP's weapons.dat, 2026-12-15)
		//		"Wrist Blaster",	//	char	classname[32];		// Spawning name
		AMMO_METAL_BOLTS, //	int		ammoIndex;			// Index to proper ammo slot
		15, //	int		ammoLow;			// Count when ammo is low
		1, //	int		energyPerShot;		// Amount of energy used per shot
		125, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		6, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		350, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //	int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_BRYAR_OLD,
		//		"Bryar Pistol",			//	char	classname[32];		// Spawning name
		AMMO_BLASTER, //	int		ammoIndex;			// Index to proper ammo slot
		15, //	int		ammoLow;			// Count when ammo is low
		2, //	int		energyPerShot;		// Amount of energy used per shot
		200, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		2, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		200, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		200, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		1, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		1500 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_EMPLCACED_GUN
		//		"Emplaced Gun",			//	char	classname[32];		// Spawning name
		/*AMMO_BLASTER*/0, //	int		ammoIndex;			// Index to proper ammo slot
		/*5*/0, //	int		ammoLow;			// Count when ammo is low
		/*2*/0, //	int		energyPerShot;		// Amount of energy used per shot
		100, //	int		fireTime;			// Amount of time between firings
		8192, //	int		range;				// Range of weapon
		/*3*/0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		100, //	int		altFireTime;		// Amount of time between alt-firings
		8192, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_TURRET - NOTE NOT ACTUALLY USEABLE BY PLAYER!
		//		"Emplaced Gun",			//	char	classname[32];		// Spawning name
		/*AMMO_BLASTER*/0, //	int		ammoIndex;			// Index to proper ammo slot
		/*5*/0, //	int		ammoLow;			// Count when ammo is low
		/*2*/0, //	int		energyPerShot;		// Amount of energy used per shot
		0, //	int		fireTime;			// Amount of time between firings
		0, //	int		range;				// Range of weapon
		/*3*/0, //	int		altEnergyPerShot;	// Amount of energy used for alt-fire
		0, //	int		altFireTime;		// Amount of time between alt-firings
		0, //	int		altRange;			// Range of alt-fire
		0, //	int		chargeSubTime;		// ms interval for subtracting ammo during charge
		0, //	int		altChargeSubTime;	// above for secondary
		0, //	int		chargeSub;			// amount to subtract during charge on each interval
		0, //int		altChargeSub;		// above for secondary
		0, //	int		maxCharge;			// stop subtracting once charged for this many ms
		0 //	int		altMaxCharge;		// above for secondary
	},
	{
		// WP_ATST_MAIN - SP's AT-ST main cannons (ext_data/weapons.dat): NPC only, no ammo
		0, 0, 0, //	ammoIndex, ammoLow, energyPerShot
		200, //	fireTime
		8192, //	range
		0, //	altEnergyPerShot
		150, //	altFireTime
		8192, //	altRange
		0, 0, 0, 0, 0, 0 //	charge fields
	},
	{
		// WP_ATST_SIDE - SP's AT-ST side guns: the blaster cannon, alt fire the concussion rocket; NPC only, no ammo
		0, 0, 0, //	ammoIndex, ammoLow, energyPerShot
		400, //	fireTime
		8192, //	range
		0, //	altEnergyPerShot
		1000, //	altFireTime
		8192, //	altRange
		0, 0, 0, 0, 0, 0 //	charge fields
	}
};

/*
Missions (DH 2026-12-13: "jede Waffe in MP wie in SP"): the weapons fire at SP's pace and at SP's cost - the shot
delays (ms) and the ammo a shot takes (main and alt fire) of SP's weapon data, MD's ext_data/weapons.dat
(MD_Assets.pk3). MP's own numbers, in the table above, belong to MP's damage numbers (g_weapon.c: a player's shot
deals SP's damage in a mission): the rocket launcher fires every 0.9 s there and every 2 s in SP, the pistols every
0.8 s and every 0.4 s; a rebel blaster shot takes 10 there and 1 in SP, the Bryar pistol's none there and 1 in SP.
Delay and cost are part of the predicted move (bg_pmove.c PM_Weapon), so the game (g_main.c G_CacheGametype) and
every player's game (cg_servercmds.c CG_ParseServerinfo) call this with the same answer (bg_pmove.c BG_SPNumbers): a
mission with g_missionSPWeapons 1, or any game with 2. NPCs fire by the same table, as SP's do. A charged shot is paid when it
is fired, a shot's price for every step, as in SP (bg_pmove.c PM_DoChargingAmmoUsage), and not while it charges. The ammo limits
and the pickups stay MP's (a reload refills SP's clip: g_active.c magazine_size).
A weapon that is not listed keeps its numbers (it has no SP twin: the fists, the saber).
*/
static int bg_missionWeaponsSP = 0;

int BG_MissionWeaponsSP(void)
{
	return bg_missionWeaponsSP;
}

int BG_ThermalCookTime(const int cook)
{
	if (!cook)
	{
		return 0;
	}
	return (bg_missionWeaponsSP ? THERMAL_FUSE_SP : THERMAL_FUSE_MP) + THERMAL_FUSE_WARN;
}

void BG_MissionWeaponData(const int sp)
{
	static const struct
	{
		int weapon, fireTime, altFireTime, energyPerShot, altEnergyPerShot;
	} spData[] =
	{	// (MP: delays main / alt, cost main / alt)
		{ WP_BRYAR_PISTOL, 400, 400, 1, 1 }, // SP's WP_BLASTER_PISTOL (MP 800 / 800, 0 / 0)
		{ WP_BRYAR_OLD, 400, 400, 1, 1 }, // SP's WP_BRYAR_PISTOL (MP 200 / 200, 2 / 2)
		{ WP_BLASTER, 350, 150, 1, 2 }, // (MP 350 / 150, 2 / 3)
		{ WP_DISRUPTOR, 600, 1300, 3, 3 }, // (MP 600 / 1300, 5 / 6)
		{ WP_BOWCASTER, 1000, 800, 5, 5 }, // (MP 1000 / 750, 5 / 5)
		{ WP_REPEATER, 50, 1500, 1, 8 }, // (MP 100 / 800, 1 / 15)
		{ WP_DEMP2, 1000, 1500, 8, 10 }, // (MP 500 / 900, 8 / 6)
		{ WP_FLECHETTE, 1000, 1200, 8, 8 }, // (MP 700 / 800, 10 / 15)
		{ WP_ROCKET_LAUNCHER, 2000, 2500, 1, 1 }, // (MP 900 / 1200, 1 / 2)
		{ WP_THERMAL, 1500, 1500, 1, 1 }, // (MP 800 / 400, 1 / 1)
		{ WP_CONCUSSION, 1500, 2000, 40, 50 }, // (MP 800 / 1200, 40 / 50)
		{ WP_BATTLEDROID, 350, 150, 1, 2 }, // (MP 350 / 150, 2 / 3)
		{ WP_THEFIRSTORDER, 350, 250, 1, 2 }, // (MP 350 / 150, 2 / 3)
		{ WP_CLONECARBINE, 350, 150, 1, 2 }, // (MP 350 / 150, 2 / 3)
		{ WP_REBELBLASTER, 350, 270, 1, 3 }, // (MP 350 / 200, 10 / 10)
		{ WP_CLONERIFLE, 300, 150, 1, 2 }, // (MP 350 / 150, 1 / 2)
		{ WP_CLONECOMMANDO, 350, 125, 6, 1 }, // (MP 350 / 150, 5 / 5)
		{ WP_Z6_ROTARY_CANNON, 150, 150, 1, 1 }, // (MP 300 / 150, 5 / 5)
		{ WP_REBELRIFLE, 350, 200, 2, 4 }, // (MP 350 / 200, 10 / 10)
		{ WP_REY, 400, 400, 1, 1 }, // (MP 800 / 800, 1 / 2)
		{ WP_JANGO, 350, 250, 1, 1 }, // (MP 300 / 500, 5 / 5)
		{ WP_BOBA, 300, 800, 2, 15 }, // (MP 350 / 850, 3 / 25)
		{ WP_CLONEPISTOL, 400, 400, 1, 1 }, // (MP 800 / 800, 1 / 2)
		{ WP_EMPLACED_GUN, 150, 150, 0, 0 }, // (MP 100 / 100; a map's gun has 999 shots in SP, that is no end there either)
	};
	static int mpData[WP_NUM_WEAPONS][6];
	static int saved = 0;

	if (!saved)
	{
		for (int w = 0; w < WP_NUM_WEAPONS; w++)
		{
			mpData[w][0] = weaponData[w].fireTime;
			mpData[w][1] = weaponData[w].altFireTime;
			mpData[w][2] = weaponData[w].energyPerShot;
			mpData[w][3] = weaponData[w].altEnergyPerShot;
			mpData[w][4] = weaponData[w].chargeSub;
			mpData[w][5] = weaponData[w].altChargeSub;
		}
		saved = 1;
	}
	for (int w = 0; w < WP_NUM_WEAPONS; w++)
	{
		weaponData[w].fireTime = mpData[w][0];
		weaponData[w].altFireTime = mpData[w][1];
		weaponData[w].energyPerShot = mpData[w][2];
		weaponData[w].altEnergyPerShot = mpData[w][3];
		weaponData[w].chargeSub = sp ? 0 : mpData[w][4];
		weaponData[w].altChargeSub = sp ? 0 : mpData[w][5];
	}
	bg_missionWeaponsSP = sp;
	if (!sp)
	{
		return;
	}
	for (int i = 0; i < (int)(sizeof spData / sizeof spData[0]); i++)
	{
		weaponData[spData[i].weapon].fireTime = spData[i].fireTime;
		weaponData[spData[i].weapon].altFireTime = spData[i].altFireTime;
		weaponData[spData[i].weapon].energyPerShot = spData[i].energyPerShot;
		weaponData[spData[i].weapon].altEnergyPerShot = spData[i].altEnergyPerShot;
	}
}

ammoData_t ammoData[AMMO_MAX] =
{
	{
		// AMMO_NONE
		//		"",				//	char	icon[32];	// Name of ammo icon file
		0 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_FORCE
		//		"",				//	char	icon[32];	// Name of ammo icon file
		100 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_BLASTER
		//		"",				//	char	icon[32];	// Name of ammo icon file
		300 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_POWERCELL
		//		"",				//	char	icon[32];	// Name of ammo icon file
		300 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_METAL_BOLTS
		//		"",				//	char	icon[32];	// Name of ammo icon file
		400 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_ROCKETS
		//		"",				//	char	icon[32];	// Name of ammo icon file
		5 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_EMPLACED
		//		"",				//	char	icon[32];	// Name of ammo icon file
		800 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_THERMAL
		//		"",				//	char	icon[32];	// Name of ammo icon file
		5 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_TRIPMINE
		//		"",				//	char	icon[32];	// Name of ammo icon file
		10 //	int		max;		// Max amount player can hold of ammo
	},
	{
		// AMMO_DETPACK
		//		"",				//	char	icon[32];	// Name of ammo icon file
		10 //	int		max;		// Max amount player can hold of ammo
	}
};