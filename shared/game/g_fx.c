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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/b_local.h"

constexpr auto FX_ENT_RADIUS = 32;

extern int BMS_START;
extern int BMS_MID;
extern int BMS_END;

//----------------------------------------------------------

/*QUAKED fx_runner (0 0 1) (-8 -8 -8) (8 8 8) STARTOFF ONESHOT DAMAGE
Runs the specified effect, can also be targeted at an info_notnull to orient the effect

	STARTOFF - effect starts off, toggles on/off when used
	ONESHOT - effect fires only when used
	DAMAGE - does radius damage around effect every "delay" milliseconds

	"fxFile" - name of the effect file to play
	"target" - direction to aim the effect in, otherwise defaults to up
	"target2" - uses its target2 when the fx gets triggered
	"delay"  - how often to call the effect, don't over-do this ( default 200 )
	"random" - random amount of time to add to delay, ( default 0, 200 = 0ms to 200ms )
	"splashRadius" - only works when damage is checked ( default 16 )
	"splashDamage" - only works when damage is checked ( default 5 )
	"soundset"	- bmodel set to use, plays start sound when toggled on, loop sound while on ( doesn't play on a oneshot), and a stop sound when turned off
*/
#else
#include "game/g_things.h"
#include "ghoul2/G2.h"
#include "game/ai_main.h" //for the g2animents
#define FX_ENT_RADIUS 32
#endif

//----------------------------------------------------------
extern qboolean G_FxRunnerIsFire(const gentity_t* ent); // burning (wp_saber.cpp)

void fx_runner_think(gentity_t* self)
{
#ifdef SP_GAME
	vec3_t temp = {};
#endif

	EvaluateTrajectory(&self->s.pos, level.time, self->SHR_currentOrigin);
	EvaluateTrajectory(&self->s.apos, level.time, self->SHR_currentAngles);

	// call the effect with the desired position and orientation
#ifdef SP_GAME
	G_AddEvent(self, EV_PLAY_EFFECT, self->fxID);

	// Assume angles, we'll do a cross product on the other end to finish up
	AngleVectors(self->currentAngles, self->pos3, nullptr, nullptr);
	MakeNormalVectors(self->pos3, self->pos4, temp);
#else
	if (self->s.isPortalEnt)
	{
	}
	else
	{
	}

	// start the fx on the client (continuous)
	self->s.modelindex2 = FX_STATE_CONTINUOUS;

	VectorCopy(self->r.currentAngles, self->s.angles);
	VectorCopy(self->r.currentOrigin, self->s.origin);
#endif
	// there IS a reason this is done...it's so that it doesn't break every effect in the game...

	self->nextthink = level.time + self->delay + Q_flrand(0.0f, 1.0f) * self->random;

	if (self->spawnflags & 4) // damage
	{
		// a fire effect burns (MOD_BURNING sets them alight - G_Damage)
#ifdef SP_GAME
		G_RadiusDamage(self->currentOrigin, self, self->splashDamage, self->splashRadius, self,
			G_FxRunnerIsFire(self) ? MOD_BURNING : MOD_UNKNOWN);
	}

	if (self->target2)
	{
#else
		G_RadiusDamage(self->r.currentOrigin, self, self->splashDamage, self->splashRadius, self, self,
			G_FxRunnerIsFire(self) ? MOD_BURNING : MOD_UNKNOWN);
	}

	if (self->target2 && self->target2[0])
	{
#endif
		// let our target know that we have spawned an effect
		G_UseTargets2(self, self, self->target2);
	}

	if (!(self->spawnflags & 2) && !self->s.loopSound) // NOT ONESHOT...this is an easy thing to do
	{
#ifdef SP_GAME
		if (VALIDSTRING(self->soundSet) == true)
		{
			self->s.loopSound = CAS_GetBModelSound(self->soundSet, BMS_MID);

			if (self->s.loopSound < 0)
			{
				self->s.loopSound = 0;
			}
#else
		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			self->s.loopIsSoundset = qtrue;
			self->s.loopSound = BMS_MID;
#endif
		}
		}
	}

//----------------------------------------------------------
void fx_runner_use(gentity_t * self, gentity_t * other, gentity_t * activator)
{
	if (self->s.isPortalEnt)
	{
		//rww - mark it as broadcast upon first use if it's within the area of a skyportal
		self->SHR_svFlags |= SVF_BROADCAST;
	}

	if (self->spawnflags & 2) // ONESHOT
	{
#ifndef SP_GAME
		// call the effect with the desired position and orientation, as a safety thing,
		//	make sure we aren't thinking at all.
		const int saveState = self->s.modelindex2 + 1;
#endif
		// call the effect with the desired position and orientation, as a safety thing,
		//	make sure we aren't thinking at all.
		fx_runner_think(self);
		self->nextthink = -1;
#ifndef SP_GAME
		// one shot indicator
		self->s.modelindex2 = saveState;
		if (self->s.modelindex2 > FX_STATE_ONE_SHOT_LIMIT)
		{
			self->s.modelindex2 = FX_STATE_ONE_SHOT;
		}
#endif

		if (self->target2)
		{
			// let our target know that we have spawned an effect
			G_UseTargets2(self, self, self->target2);
		}

#ifdef SP_GAME
		if (VALIDSTRING(self->soundSet) == true)
		{
			G_AddEvent(self, EV_BMODEL_SOUND, CAS_GetBModelSound(self->soundSet, BMS_START));
#else
		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
#endif
		}
		}
	else
	{
		// ensure we are working with the right think function
		SHR_SET_THINK(self, fx_runner_think);

		// toggle our state
		if (self->nextthink == -1)
		{
			// NOTE: we fire the effect immediately on use, the fx_runner_think func will set
			//	up the next think time.
			fx_runner_think(self);

#ifdef SP_GAME
			if (VALIDSTRING(self->soundSet) == true)
			{
				G_AddEvent(self, EV_BMODEL_SOUND, CAS_GetBModelSound(self->soundSet, BMS_START));
				self->s.loopSound = CAS_GetBModelSound(self->soundSet, BMS_MID);

				if (self->s.loopSound < 0)
				{
					self->s.loopSound = 0;
				}
			}
		}
		else
		{
			// turn off for now
			self->nextthink = -1;

			if (VALIDSTRING(self->soundSet) == true)
			{
				G_AddEvent(self, EV_BMODEL_SOUND, CAS_GetBModelSound(self->soundSet, BMS_END));
				self->s.loopSound = 0;
#else
			if (self->soundSet && self->soundSet[0])
			{
				self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
				G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
				self->s.loopSound = BMS_MID;
				self->s.loopIsSoundset = qtrue;
			}
			}
		else
		{
			// turn off for now
			self->nextthink = -1;

			// turn off fx on client
			self->s.modelindex2 = FX_STATE_OFF;

			if (self->soundSet && self->soundSet[0])
			{
				self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
				G_AddEvent(self, EV_BMODEL_SOUND, BMS_END);
				self->s.loopSound = 0;
				self->s.loopIsSoundset = qfalse;
#endif
			}
		}
		}
	}

//----------------------------------------------------------
void fx_runner_link(gentity_t * self)
{
#ifdef SP_GAME
	if (self->target)
	{
#else
	if (self->target && self->target[0])
	{
#endif
		// try to use the target to override the orientation
		gentity_t* target = NULL;

		target = G_Find(target, FOFS(targetname), self->target);

		if (!target)
		{
			// Bah, no good, dump a warning, but continue on and use the UP vector
			//Com_Printf("fx_runner_link: target specified but not found: %s\n", self->target);
			//Com_Printf("  -assuming UP orientation.\n");
		}
		else
		{
			vec3_t dir = { 0 };
			// Our target is valid so let's override the default UP vector
			VectorSubtract(target->s.origin, self->s.origin, dir);
			VectorNormalize(dir);
			vectoangles(dir, self->s.angles);
		}
	}

	// don't really do anything with this right now other than do a check to warn the designers if the target2 is bogus
#ifdef SP_GAME
	if (self->target2)
	{
#else
	if (self->target2 && self->target2[0])
	{
#endif
		gentity_t* target = NULL;

		target = G_Find(target, FOFS(targetname), self->target2);

		if (!target)
		{
			// Target2 is bogus, but we can still continue
			Com_Printf("fx_runner_link: target2 was specified but is not valid: %s\n", self->target2);
		}
	}

	G_SetAngles(self, self->s.angles);

	if (self->spawnflags & 1 || self->spawnflags & 2) // STARTOFF || ONESHOT
	{
		// We won't even consider thinking until we are used
		self->nextthink = -1;
	}
	else
	{
#ifdef SP_GAME
		if (VALIDSTRING(self->soundSet) == true)
		{
			self->s.loopSound = CAS_GetBModelSound(self->soundSet, BMS_MID);

			if (self->s.loopSound < 0)
			{
				self->s.loopSound = 0;
			}
#else
		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			self->s.loopSound = BMS_MID;
			self->s.loopIsSoundset = qtrue;
#endif
		}

		// Let's get to work right now!
		SHR_SET_THINK(self, fx_runner_think);
		self->nextthink = level.time + 200; // wait a small bit, then start working
		}

	// make us useable if we can be targeted
#ifdef SP_GAME
	if (self->targetname)
	{
#else
	if (self->targetname && self->targetname[0])
	{
#endif
		SHR_SET_USE(self, fx_runner_use);
	}
	}

//----------------------------------------------------------
void SP_fx_runner(gentity_t * ent)
{
#ifndef SP_GAME
	char* fxFile = NULL;

	G_SpawnString("fxFile", "", &fxFile);
#endif
	// Get our defaults
	G_SpawnInt("delay", "200", &ent->delay);
	G_SpawnFloat("random", "0", &ent->random);
	G_SpawnInt("splashRadius", "16", &ent->splashRadius);
	G_SpawnInt("splashDamage", "5", &ent->splashDamage);

#ifdef SP_GAME
	if (!G_SpawnAngleHack("angle", "0", ent->s.angles))
	{
#else
	if (!ent->s.angles[0] && !ent->s.angles[1] && !ent->s.angles[2])
	{
#endif
		// didn't have angles, so give us the default of up
		VectorSet(ent->s.angles, -90, 0, 0);
	}

#ifdef SP_GAME
	if (!ent->fxFile)
	{
#else
	if (!fxFile || !fxFile[0])
	{
#endif
		SHR_Printf(S_COLOR_RED"ERROR: fx_runner %s at %s has no fxFile specified\n", ent->targetname,
			vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

#ifdef SP_GAME
	// Try and associate an effect file, unfortunately we won't know if this worked or not
	//	until the CGAME trys to register it...
	ent->fxID = G_EffectIndex(ent->fxFile);

	ent->s.eType = ET_MOVER;
#else
	// Try and associate an effect file, unfortunately we won't know if this worked or not
	//	until the cgame trys to register it...
	ent->s.modelIndex = G_EffectIndex(fxFile);

	// important info transmitted
	ent->s.eType = ET_FX;
	ent->s.speed = ent->delay;
	ent->s.time = ent->random;
	ent->s.modelindex2 = FX_STATE_OFF;
#endif

	// Give us a bit of time to spawn in the other entities, since we may have to target one of 'em
	SHR_SET_THINK(ent, fx_runner_link);
	ent->nextthink = level.time + 400;

	// Save our position and link us up!
	G_SetOrigin(ent, ent->s.origin);

	VectorSet(ent->SHR_maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(ent->SHR_maxs, -1, ent->SHR_mins);

	SHR_LinkEntity(ent);
	}

#ifdef SP_GAME
/*QUAKED fx_snow (1 0 0) (-16 -16 -16) (16 16 16) LIGHT MEDIUM HEAVY MISTY_FOG
This world effect will spawn snow globally into the level.
*/
void SP_CreateSnow(gentity_t * ent)
{
	const cvar_t* r_weather_scale = gi.cvar("r_weatherScale", "1", CVAR_ARCHIVE);
	if (r_weather_scale->value == 0.0f)
	{
		return;
	}

	// Different Types Of Rain
	//-------------------------
	if (ent->spawnflags & 1)
	{
		G_FindConfigstringIndex("lightsnow", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 2)
	{
		G_FindConfigstringIndex("snow", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 4)
	{
		G_FindConfigstringIndex("heavysnow", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else
	{
		G_FindConfigstringIndex("snow", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 8)
	{
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
}

void SP_CreateLava(gentity_t * ent)
{
	const cvar_t* r_weather_scale = gi.cvar("r_weatherScale", "1", CVAR_ARCHIVE);
	if (r_weather_scale->value == 0.0f)
	{
		return;
	}

	// Different Types Of Rain
	//-------------------------
	if (ent->spawnflags & 1)
	{
		G_FindConfigstringIndex("lightlava", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 2)
	{
		G_FindConfigstringIndex("lava", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 4)
	{
		G_FindConfigstringIndex("heavylava", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else
	{
		G_FindConfigstringIndex("lava", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 8)
	{
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
}
#endif

/*QUAKED fx_wind (0 .5 .8) (-16 -16 -16) (16 16 16) NORMAL CONSTANT GUSTING SWIRLING x  FOG LIGHT_FOG
Generates global wind forces

NORMAL    creates a random light global wind
CONSTANT  forces all wind to go in a specified direction
GUSTING   causes random gusts of wind
SWIRLING  causes random swirls of wind

"angles" the direction for constant wind
"speed"  the speed for constant wind
*/
void SP_CreateWind(gentity_t * ent)
{
#ifdef SP_GAME
	const cvar_t* r_weather_scale = gi.cvar("r_weatherScale", "1", CVAR_ARCHIVE);
	if (r_weather_scale->value <= 0.0f)
	{
		return;
	}

	// Normal Wind
	//-------------
	if (ent->spawnflags & 1)
	{
		G_FindConfigstringIndex("wind", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
#else
	// Normal Wind
	//-------------
	if (ent->spawnflags & 1)
	{
		G_EffectIndex("*wind");
#endif
	}

	// Constant Wind
	//---------------
	if (ent->spawnflags & 2)
	{
		char temp[256] = { 0 };
		vec3_t wind_dir = { 0 };
#ifdef SP_GAME
		AngleVectors(ent->s.angles, wind_dir, nullptr, nullptr);
#else
		AngleVectors(ent->s.angles, wind_dir, 0, 0);
#endif
		G_SpawnFloat("speed", "500", &ent->speed);
		VectorScale(wind_dir, ent->speed, wind_dir);

#ifdef SP_GAME
		sprintf(temp, "constantwind ( %f %f %f )", wind_dir[0], wind_dir[1], wind_dir[2]);
		G_FindConfigstringIndex(temp, CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// Gusting Wind
	//--------------
	if (ent->spawnflags & 4)
	{
		G_FindConfigstringIndex("gustingwind", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// Swirling Wind
	//---------------
	if (ent->spawnflags & 8)
	{
		G_FindConfigstringIndex("swirlingwind", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 64)
	{
		G_FindConfigstringIndex("light_fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
#else
		Com_sprintf(temp, sizeof temp, "*constantwind ( %f %f %f )", wind_dir[0], wind_dir[1], wind_dir[2]);
		G_EffectIndex(temp);
	}

	// Gusting Wind
	//--------------
	if (ent->spawnflags & 4)
	{
		G_EffectIndex("*gustingwind");
	}

	// Swirling Wind
	//---------------

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_EffectIndex("*fog");
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 64)
	{
		G_EffectIndex("*light_fog");
#endif
	}
	}

#ifdef SP_GAME
/*QUAKED fx_wind_zone (0 .5 .8) ?  Creates a constant wind in a local area
Generates local wind forces

"angles" the direction for constant wind
"speed"  the speed for constant wind
*/
void SP_CreateWindZone(gentity_t * ent)
{
	const cvar_t* r_weather_scale = gi.cvar("r_weatherScale", "1", CVAR_ARCHIVE);
	if (r_weather_scale->value <= 0.0f)
	{
		return;
	}

	gi.SetBrushModel(ent, ent->model);

	vec3_t wind_dir = {};
	AngleVectors(ent->s.angles, wind_dir, nullptr, nullptr);
	G_SpawnFloat("speed", "500", &ent->speed);
	VectorScale(wind_dir, ent->speed, wind_dir);

	char temp[256] = {};
	sprintf(temp, "windzone ( %f %f %f ) ( %f %f %f ) ( %f %f %f )",
		ent->mins[0], ent->mins[1], ent->mins[2],
		ent->maxs[0], ent->maxs[1], ent->maxs[2],
		wind_dir[0], wind_dir[1], wind_dir[2]
	);
	G_FindConfigstringIndex(temp, CS_WORLD_FX, MAX_WORLD_FX, qtrue);
}

/*QUAKED fx_rain (1 0 0) (-16 -16 -16) (16 16 16) LIGHT MEDIUM HEAVY ACID OUTSIDE_SHAKE MISTY_FOG
This world effect will spawn rain globally into the level.

LIGHT   create light drizzle
MEDIUM  create average medium rain
HEAVY   create heavy downpour (with fog and lightning automatically)
ACID    create acid rain

OUTSIDE_SHAKE  will cause the camera to shake slightly whenever outside
MISTY_FOG      causes clouds of misty fog to float through the level
LIGHTNING      causes random bursts of lightning and thunder in the level

The following fields are for lightning:
"flashcolor"    "200 200 200" (r g b) (values 0.0-255.0)
"flashdelay"    "12000" maximum time delay between lightning strikes
"chanceflicker" "2"  1 in 2 chance of flickering fog
"chancesound"   "3"  1 in 3 chance of playing a sound
"chanceeffect"  "4"  1 in 4 chance of playing the effect
*/
//----------------------------------------------------------

void fx_rain_think(gentity_t * ent)
{
	if (player)
	{
		if (ent->count != 0)
		{
			ent->count--;
			if (ent->count == 0 || ent->count % 2 == 0)
			{
				gi.WE_SetTempGlobalFogColor(ent->pos2); // Turn Off
				if (ent->count == 0)
				{
					ent->nextthink = level.time + Q_irand(1000, 12000);
				}
				else if (ent->count == 2)
				{
					ent->nextthink = level.time + Q_irand(150, 450);
				}
				else
				{
					ent->nextthink = level.time + Q_irand(50, 150);
				}
			}
			else
			{
				gi.WE_SetTempGlobalFogColor(ent->pos3); // Turn On
				ent->nextthink = level.time + 50;
			}
		}
		else if (gi.WE_IsOutside(player->currentOrigin))
		{
			vec3_t effect_pos = {};
			vec3_t effect_dir = {};
			VectorClear(effect_dir);
			effect_dir[0] += Q_flrand(-1.0f, 1.0f);
			effect_dir[1] += Q_flrand(-1.0f, 1.0f);

			const bool play_effect = Q_irand(1, ent->aimDebounceTime) == 1;
			const bool play_flicker = Q_irand(1, ent->attackDebounceTime) == 1;
			const bool play_sound = play_effect || play_flicker || Q_irand(1, ent->pushDebounceTime) == 1;

			// Play The Sound
			//----------------
			if (play_sound && !play_effect)
			{
				VectorMA(player->currentOrigin, 250.0f, effect_dir, effect_pos);
				G_SoundAtSpot(effect_pos, G_SoundIndex(va("sound/ambience/thunder%d", Q_irand(1, 4))), qtrue);
			}

			// Play The Effect
			//-----------------
			if (play_effect)
			{
				VectorMA(player->currentOrigin, 400.0f, effect_dir, effect_pos);
				if (play_sound)
				{
					G_Sound(player, G_SoundIndex(va("sound/ambience/thunder_close%d", Q_irand(1, 2))));
				}

				// Raise It Up Into The Sky
				//--------------------------
				effect_pos[2] += Q_flrand(600.0f, 1000.0f);

				VectorClear(effect_dir);
				effect_dir[2] = -1.0f;

				G_PlayEffect("env/huge_lightning", effect_pos, effect_dir);
				ent->nextthink = level.time + Q_irand(100, 200);
			}

			// Change The Fog Color
			//----------------------
			if (play_flicker)
			{
				ent->count = Q_irand(1, 4) * 2;
				ent->nextthink = level.time + 50;
				gi.WE_SetTempGlobalFogColor(ent->pos3);
			}
			else
			{
				ent->nextthink = level.time + Q_irand(1000, ent->delay);
			}
		}
		else
		{
			ent->nextthink = level.time + Q_irand(1000, ent->delay);
		}
	}
	else
	{
		ent->nextthink = level.time + Q_irand(1000, ent->delay);
	}
}
#else
/*QUAKED fx_rain (1 0 0) (-16 -16 -16) (16 16 16) LIGHT MEDIUM HEAVY ACID x MISTY_FOG
This world effect will spawn rain globally into the level.

LIGHT   create light drizzle
MEDIUM  create average medium rain
HEAVY   create heavy downpour (with fog)
ACID    create acid rain

MISTY_FOG      causes clouds of misty fog to float through the level
*/
/*
Missions: the lightning and thunder of an SP map's storm (fx_rain LIGHTNING 64, which HEAVY sets), as SP's
fx_rain_think: every 1 s - "flashdelay" near a player who is outside, maybe distant thunder, maybe a bolt of lightning
in the sky with close thunder ("chanceeffect", "chancesound", "chanceflicker": one in so many). SP also flashes the
sky's fog with "flashcolor" - MP's renderers cannot do that; a flicker still brings its thunder.
*/
void fx_rain_think(gentity_t * ent)
{
	gentity_t* outside[MAX_CLIENTS] = { 0 };
	vec3_t effect_dir = { 0 }, pos = { 0 };
	int n = 0;

	ent->nextthink = level.time + Q_irand(1000, ent->delay > 1000 ? ent->delay : 1000);
	for (int i = 0; i < level.maxclients && n < MAX_CLIENTS; i++)
	{
		gentity_t* pl = &g_entities[i];
		if (pl->inuse && pl->client && pl->client->pers.connected == CON_CONNECTED
			&& pl->client->sess.sessionTeam != TEAM_SPECTATOR && pl->health > 0
			&& BG_WeatherPointOutside(pl->r.currentOrigin, i))
		{
			outside[n++] = pl;
		}
	}
	if (!n)
	{
		return;
	}
	gentity_t* pl = outside[Q_irand(0, n - 1)];

	effect_dir[0] = Q_flrand(-1.0f, 1.0f);
	effect_dir[1] = Q_flrand(-1.0f, 1.0f);
	const qboolean play_effect = Q_irand(1, ent->aimDebounceTime) == 1 ? qtrue : qfalse;
	const qboolean play_flicker = Q_irand(1, ent->attackDebounceTime) == 1 ? qtrue : qfalse;
	const qboolean play_sound = play_effect || play_flicker || Q_irand(1, ent->genericValue5) == 1 ? qtrue : qfalse;

	if (play_sound && !play_effect)
	{
		VectorMA(pl->r.currentOrigin, 250.0f, effect_dir, pos);
		G_SoundAtLoc(pos, CHAN_AUTO, G_SoundIndex(va("sound/ambience/thunder%d", Q_irand(1, 4))));
	}
	if (play_effect)
	{
		VectorMA(pl->r.currentOrigin, 400.0f, effect_dir, pos);
		if (play_sound)
		{
			G_Sound(pl, CHAN_AUTO, G_SoundIndex(va("sound/ambience/thunder_close%d", Q_irand(1, 2))));
		}
		pos[2] += Q_flrand(600.0f, 1000.0f); // up into the sky
		VectorSet(effect_dir, 0.0f, 0.0f, -1.0f);
		gentity_t* te = G_PlayEffectID(G_EffectIndex("env/huge_lightning"), pos, effect_dir);
		if (te)
		{
			te->r.svFlags |= SVF_BROADCAST; // (up in the sky it may be outside every player's view)
		}
		ent->nextthink = level.time + Q_irand(100, 200);
	}
}
#endif

//----------------------------------------------------------
void SP_CreateRain(gentity_t * ent)
{
#ifdef SP_GAME
	// Different Types Of Rain
	//-------------------------
	if (ent->spawnflags & 1)
	{
		G_FindConfigstringIndex("lightrain", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 2)
	{
		G_FindConfigstringIndex("rain", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else if (ent->spawnflags & 4)
	{
		G_FindConfigstringIndex("heavyrain", CS_WORLD_FX, MAX_WORLD_FX, qtrue);

		// Automatically Get Heavy Fog
		//-----------------------------
		G_FindConfigstringIndex("heavyrainfog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);

		// Automatically Get Lightning & Thunder
		//---------------------------------------
		ent->spawnflags |= 64;
#else
	// Missions (2026-12-10): an SP map's rain as SP has it (SP g_fx.cpp SP_CreateRain). MP had no outside shake
	// (t1_rail's storm on the train), no lightning (HEAVY brings it) and made a plain fx_rain medium rain, where SP
	// has light rain with wind (yavin_swamp). Other game types keep MP's own rain.
	const qboolean asSP = level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;

	if (ent->spawnflags == 0)
	{
		if (asSP)
		{
			G_EffectIndex("*lightrain");
			G_EffectIndex("*wind");
		}
		else
		{
			G_EffectIndex("*rain");
		}
		return;
	}

	// Different Types Of Rain
	//-------------------------
	if (ent->spawnflags & 1)
	{
		G_EffectIndex("*lightrain");
	}
	else if (ent->spawnflags & 2)
	{
		G_EffectIndex("*rain");
	}
	else if (ent->spawnflags & 4)
	{
		G_EffectIndex("*heavyrain");

		// Automatically Get Heavy Fog
		//-----------------------------
		G_EffectIndex("*heavyrainfog");

		if (asSP)
		{
			ent->spawnflags |= 64; // and lightning, as SP
		}
#endif
	}
	else if (ent->spawnflags & 8)
	{
		G_EffectIndex("world/acid_fizz");
#ifdef SP_GAME
		G_FindConfigstringIndex("acidrain", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
	else
	{
		G_FindConfigstringIndex("lightrain", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
		G_FindConfigstringIndex("wind", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// OUTSIDE SHAKE
	//===============
	if (ent->spawnflags & 16)
	{
		G_FindConfigstringIndex("outsideShake", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_FindConfigstringIndex("fog", CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}

	// LIGHTNING
	//===========
	if (ent->spawnflags & 64)
	{
		G_SoundIndex("sound/ambience/thunder1");
		G_SoundIndex("sound/ambience/thunder2");
		G_SoundIndex("sound/ambience/thunder3");
		G_SoundIndex("sound/ambience/thunder4");
#else
		G_EffectIndex("*acidrain");
	}

	// OUTSIDE SHAKE: the view shakes while the player is outside (cg_view.c, bg_weather.c outsideShake)
	//===============
	if (asSP && ent->spawnflags & 16)
	{
		G_EffectIndex("*outsideShake");
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_EffectIndex("*fog");
	}

	// LIGHTNING
	//===========
	if (asSP && ent->spawnflags & 64)
	{
		for (int i = 1; i <= 4; i++)
		{
			G_SoundIndex(va("sound/ambience/thunder%d", i));
		}
#endif
		G_SoundIndex("sound/ambience/thunder_close1");
		G_SoundIndex("sound/ambience/thunder_close2");
		G_EffectIndex("env/huge_lightning");
#ifdef SP_GAME
		SHR_SET_THINK(ent, fx_rain_think);
		ent->nextthink = level.time + Q_irand(4000, 8000);

		if (!G_SpawnVector("flashcolor", "200 200 200", ent->pos3))
		{
			VectorSet(ent->pos3, 200, 200, 200);
		}
		VectorClear(ent->pos2); // the "off" color
#endif

		G_SpawnInt("flashdelay", "12000", &ent->delay);
		G_SpawnInt("chanceflicker", "2", &ent->attackDebounceTime);
#ifdef SP_GAME
		G_SpawnInt("chancesound", "3", &ent->pushDebounceTime);
#else
		G_SpawnInt("chancesound", "3", &ent->genericValue5); // (SP: pushDebounceTime)
#endif
		G_SpawnInt("chanceeffect", "4", &ent->aimDebounceTime);
#ifndef SP_GAME
		SHR_SET_THINK(ent, fx_rain_think);
		ent->nextthink = level.time + Q_irand(4000, 8000);
#endif
	}
	}

#ifdef SP_GAME
// Added by Aurelio Reis on 10/20/02.
/*QUAKED fx_puff (1 0 0) (-16 -16 -16) (16 16 16)
This world effect will spawn a puff system globally into the level.
Enter any valid puff command as a key and value to setup the puff
system properties.

"count"			The number of puffs/particles (default of 1000).

"whichsystem"	Which puff system to use (currently 0 and 1. Default 0).

// Apply a default puff system.
default  <value>
Current defaults are "snowstorm", "sandstorm", "foggy", and "smokey"

// Set the color of the particles (0-1.0).
color  ( <red>, <green>, <blue> )
default ( 0.5, 0.5, 0.5 )

// Set the alpha (transparency) value for the particles (0-1.0).
alpha  <value>
default 0.5

// Set which texture to use for the particles (make sure to include full path).
texture  <textures/texture.tga>
default gfx/effects/alpha_smoke2b.tga

// Set the size of particles (from center, like a radius) (MIN 4, MAX 2048).
size  <value>
default 100

// Whether the saber should flicker and spark or not (0 false, 1 true).
sabersparks   <value>
default 0

// Set texture filtering mode (0 = Bilinear(default), 1 = Nearest(less quality).
filtermode  <value>
default 0

// Set the alpha blending mode (0 = src, src-1, 1 = one, one (additive)).
blendmode  <value>
default 0

// How much to rotate particles per second (in degree's).
rotate ( <min>, <max> )
default ( 0, 0 )

// Set the area around the player the puffs cover:
spread ( minX minY minZ ) ( maxX maxY maxZ )
default: ( -600 -600 -500 ) ( 600 600 550 )

// Set the random range that sets the speed the puffs fall:
velocity ( minX minY minZ ) ( maxX maxY maxZ )
default: ( -15 -15 -20 ) ( 15 15 -70 )

// Set an area of puff blowing:
wind ( windOriginX windOriginY windOriginZ ) ( windVelocityX windVelocityY windVelocityZ ) ( sizeX sizeY sizeZ  )

// Set puff blowing data:
blowing duration <int>
blowing low <int>
		default: 3
blowing velocity ( min max )
		default: ( 30 70 )
blowing size ( minX minY minZ )
		default: ( 1000 300 300 )
*/
//----------------------------------------------------------
void SP_CreatePuffSystem(gentity_t * ent)
{
	char temp[128] = {};

	// Initialize the puff system to either 1000 particles or whatever they choose.
	G_SpawnInt("count", "1000", &ent->count);
	const cvar_t* r_weather_scale = gi.cvar("r_weatherScale", "1", CVAR_ARCHIVE);

	// See which puff system to use.
	int i_puff_system = 0;
	int i_val = 0;
	if (G_SpawnInt("whichsystem", "0", &i_val))
	{
		i_puff_system = i_val;
		if (i_puff_system < 0 || i_puff_system > 1)
		{
			i_puff_system = 0;
			Com_Printf("Weather Effect: Invalid value for whichsystem key\n");
		}
	}

	if (r_weather_scale->value > 0.0f)
	{
		sprintf(temp, "puff%i init %i", i_puff_system, static_cast<int>(ent->count * r_weather_scale->value));

		G_FindConfigstringIndex(temp, CS_WORLD_FX, MAX_WORLD_FX, qtrue);

		// Should return here??? It didn't originally...
	}

	// See whether we should have the saber spark from the puff system.
	i_val = 0;
	G_SpawnInt("sabersparks", "0", &i_val);
	if (i_val == 1)
		level.worldFlags |= WF_PUFFING;
	else
		level.worldFlags &= ~WF_PUFFING;

	// Go through all the fields and assign the values to the created puff system now.
	for (int i = 0; i < 20; i++)
	{
		char* key = nullptr;
		char* value = nullptr;
		// Fetch a field.
		if (!G_SpawnField(i, &key, &value))
			continue;

		// Make sure we don't get key's that are worthless.
		if (Q_stricmp(key, "origin") == 0 || Q_stricmp(key, "classname") == 0 ||
			Q_stricmp(key, "count") == 0 || Q_stricmp(key, "targetname") == 0 ||
			Q_stricmp(key, "sabersparks") == 0 || Q_stricmp(key, "whichsystem") == 0)
			continue;

		// Send the command.
		Com_sprintf(temp, 128, "puff%i %s %s", i_puff_system, key, value);
		G_FindConfigstringIndex(temp, CS_WORLD_FX, MAX_WORLD_FX, qtrue);
	}
}
#endif

//-----------------
// Explosion Trail
//-----------------

//----------------------------------------------------------
/*QUAKED fx_explosion_trail (0 0 1) (-8 -8 -8) (8 8 8) GRAVITY
Ported from SP's g_fx.cpp (2026-11-18: kejim_post's "fireball" and "hall_trail" had no spawn function in MP).
When used, an explosion trail goes out from here at its target (or along its angles), playing its effect as it goes
and hurting what it passes, until it hits something.

  GRAVITY - the trail falls instead of going straight

  "fxFile" - the trail's effect ( default "env/exp_trail_comp" )
  "fxFile2" - an effect where it hits
  "model" - a model that goes with it
  "target" - the way it goes, required unless it has angles
  "targetname" - (required) it goes when used
  "speed" - its speed ( default 350 )
  "radius" - the damage radius around it as it goes ( default 128 )
  "damage" - the damage around it as it goes ( default 128 )
  "splashDamage" - the damage where it hits ( default 0 )
  "splashRadius" - that damage's radius ( default 0 )
*/
void fx_explosion_trail_think(gentity_t * ent)
{
	vec3_t origin = { 0 };
	trace_t tr;

#ifdef SP_GAME
	if (ent->spawnflags & 1) // gravity
	{
		ent->s.pos.trType = TR_GRAVITY;
	}
	else
	{
		ent->s.pos.trType = TR_LINEAR;
	}
#endif

	EvaluateTrajectory(&ent->s.pos, level.time, origin);

#ifdef SP_GAME
	gi.trace(&tr, ent->currentOrigin, vec3_origin, vec3_origin, origin,
		ent->owner ? ent->owner->s.number : ENTITYNUM_NONE, ent->clipmask, G2_RETURNONHIT, 10);
#else
	trap->Trace(&tr, ent->r.currentOrigin, vec3_origin, vec3_origin, origin,
		ent->parent ? ent->parent->s.number : ENTITYNUM_NONE, ent->clipmask, qfalse, 0, 0);
#endif

	if (tr.fraction < 1.0f)
	{
		// never explode or bounce on sky
		// it hit something (never explodes on the sky). As SP, a trail that starts inside something and gets out of
		// it goes on: yavin_final's fire traps start in the middle of their brazier, they never showed and never
		// hurt (DH 2026-12-13).
		if (!(tr.surfaceFlags & SURF_NOIMPACT))
		{
			if (ent->splashDamage && ent->splashRadius)
			{
#ifdef SP_GAME
				G_RadiusDamage(tr.endpos, ent, ent->splashDamage, ent->splashRadius, ent, MOD_EXPLOSIVE_SPLASH);
			}
		}

		if (ent->cameraGroup)
		{
			// fxFile2....in other words, impact fx
			G_PlayEffect(ent->cameraGroup, tr.endpos, tr.plane.normal);
		}

		if (VALIDSTRING(ent->soundSet) == true)
		{
			G_AddEvent(ent, EV_BMODEL_SOUND, CAS_GetBModelSound(ent->soundSet, BMS_END));
		}

		G_FreeEntity(ent);
		return;
	}

	G_RadiusDamage(origin, ent, ent->damage, ent->radius, ent, MOD_EXPLOSIVE_SPLASH);

	// call the effect with the desired position and orientation
	G_PlayEffect(ent->fxID, origin, ent->currentAngles);
#else
				G_RadiusDamage(tr.endpos, ent, ent->splashDamage, ent->splashRadius, ent, ent, MOD_UNKNOWN);
}
			if (ent->genericValue6)
			{
				vec3_t ang = { 0 };

				vectoangles(tr.plane.normal, ang);
				G_PlayEffectID(ent->genericValue6, tr.endpos, ang);
			}
}
		G_FreeEntity(ent);
		return;
}

	if (ent->damage && ent->radius > 0)
	{
		G_RadiusDamage(origin, ent, ent->damage, ent->radius, ent, ent, MOD_UNKNOWN);
	}
	G_PlayEffectID(ent->genericValue5, origin, ent->r.currentAngles);

	VectorCopy(origin, ent->r.currentOrigin);
#endif

	ent->nextthink = level.time + 50;
	SHR_LinkEntity(ent);
	}

//----------------------------------------------------------
void fx_explosion_trail_use(gentity_t * ent, gentity_t * other, gentity_t * activator)
{
	gentity_t* missile = G_Spawn();

#ifdef SP_GAME
	// We aren't a missile in the truest sense, rather we just move through the world and spawn effects
	if (missile)
	{
		missile->classname = "fx_exp_trail";

		missile->nextthink = level.time + 50;
		missile->e_ThinkFunc = thinkF_fx_explosion_trail_think;

		missile->s.eType = ET_MOVER;

		missile->owner = ent;

		missile->s.modelindex = ent->s.modelindex2;

		missile->s.pos.trTime = level.time;
		G_SetOrigin(missile, ent->currentOrigin);
		if (ent->spawnflags & 1) // gravity
		{
			missile->s.pos.trType = TR_GRAVITY;
		}
		else
		{
			missile->s.pos.trType = TR_LINEAR;
		}

		missile->spawnflags = ent->spawnflags;

		G_SetAngles(missile, ent->currentAngles);
		VectorScale(ent->currentAngles, ent->speed, missile->s.pos.trDelta);
		missile->s.pos.trTime = level.time;
#else
	missile->classname = "fx_exp_trail";
	missile->parent = ent;
	missile->s.eType = ET_GENERAL;
	missile->s.modelIndex = ent->genericValue7;
	missile->spawnflags = ent->spawnflags;

	G_SetOrigin(missile, ent->r.currentOrigin);
	missile->s.pos.trType = ent->spawnflags & 1 ? TR_GRAVITY : TR_LINEAR;
	missile->s.pos.trTime = level.time;
	VectorScale(ent->movedir, ent->speed, missile->s.pos.trDelta);

	vectoangles(ent->movedir, missile->r.currentAngles);
	VectorCopy(missile->r.currentAngles, missile->s.angles);
	VectorCopy(missile->r.currentAngles, missile->s.apos.trBase);
#endif
	missile->radius = ent->radius;
	missile->damage = ent->damage;
	missile->splashDamage = ent->splashDamage;
	missile->splashRadius = ent->splashRadius;
#ifdef SP_GAME
	missile->fxID = ent->fxID;
	missile->cameraGroup = ent->cameraGroup; //fxfile2

	missile->clipmask = MASK_SHOT;

	SHR_LinkEntity(missile);

	if (VALIDSTRING(ent->soundSet) == true)
	{
		G_AddEvent(ent, EV_BMODEL_SOUND, CAS_GetBModelSound(ent->soundSet, BMS_START));
		missile->s.loopSound = CAS_GetBModelSound(ent->soundSet, BMS_MID);
		missile->soundSet = G_NewString(ent->soundSet); //get my own copy so i can free it when i die

		if (missile->s.loopSound < 0)
		{
			missile->s.loopSound = 0;
		}
	}
	}
}
#else
	missile->genericValue5 = ent->genericValue5;
	missile->genericValue6 = ent->genericValue6;
	missile->clipmask = MASK_SHOT;

	missile->think = fx_explosion_trail_think;
	missile->nextthink = level.time + 50;
	SHR_LinkEntity(missile);

	if (ent->soundSet && ent->soundSet[0])
	{
		// as SP (g_fx.cpp): the sound set's start sound from where the trail starts, its middle sound along with it
		// (yavin_final's "fireburst" - the traps were silent)
		ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
		G_AddEvent(ent, EV_BMODEL_SOUND, BMS_START);
		missile->s.soundSetIndex = ent->s.soundSetIndex;
		missile->s.loopSound = BMS_MID;
		missile->s.loopIsSoundset = qtrue;
	}
}
#endif

//----------------------------------------------------------
void fx_explosion_trail_link(gentity_t * ent)
{
#ifdef SP_GAME
	vec3_t dir = {};
#endif

	// we ony activate when used
	SHR_SET_USE(ent, fx_explosion_trail_use);

	if (ent->target)
	{
#ifdef SP_GAME
		gentity_t* target = nullptr;
		// try to use the target to override the orientation
		target = G_Find(target, FOFS(targetname), ent->target);
#else
		// its target gives the way it goes
		const gentity_t* target = G_Find(NULL, FOFS(targetname), ent->target);
#endif

		if (!target)
		{
			SHR_Printf(S_COLOR_RED"ERROR: fx_explosion_trail %s could not find target %s\n", ent->targetname,
				ent->target);
			G_FreeEntity(ent);
			return;
		}

#ifdef SP_GAME
		// Our target is valid so lets use that
		VectorSubtract(target->s.origin, ent->s.origin, dir);
		VectorNormalize(dir);
	}
	else
	{
		// we are assuming that we have angles, but there are no checks to verify this
		AngleVectors(ent->s.angles, dir, nullptr, nullptr);
	}

	// NOTE: this really isn't an angle, but rather an orientation vector
	G_SetAngles(ent, dir);
#else
		VectorSubtract(target->s.origin, ent->s.origin, ent->movedir);
		VectorNormalize(ent->movedir);
}
	else
	{
		AngleVectors(ent->s.angles, ent->movedir, NULL, NULL);
	}
#endif
	}

/*QUAKED fx_explosion_trail (0 0 1) (-8 -8 -8) (8 8 8) GRAVITY
Creates an explosion type trail using the specified effect file, damaging things as it moves through the environment
Can also be used for something like a meteor, just add an impact effect ( fxFile2 ) and a splashDamage and splashRadius

  GRAVITY - object uses gravity instead of linear motion

  "fxFile" - name of the effect to play for the trail ( default "env/exp_trail_comp" )
  "fxFile2" - effect file to play on impact

  "model" - model to attach to the trail

  "target" - direction to aim the trail in, required unless you specify angles
  "targetname" - (required) trail effect spawns only when used.
  "speed" - velocity through the world, ( default 350 )

  "radius" - damage radius around trail as it travels through the world ( default 128 )
  "damage" - radius damage ( default 128 )
  "splashDamage" - damage when thing impacts ( default 0 )
  "splashRadius" - damage radius on impact ( default 0 )
  "soundset" - soundset to use, start sound plays when explosion trail starts, loop sound plays on explosion trail, end sound plays when it impacts

*/
//----------------------------------------------------------
void SP_fx_explosion_trail(gentity_t * ent)
{
#ifndef SP_GAME
	char* fx_file = NULL;
	char* fx_file2 = NULL;
#endif
	// We have to be useable, otherwise we won't spawn in
	if (!ent->targetname)
	{
		SHR_Printf(S_COLOR_RED"ERROR: fx_explosion_trail at %s has no targetname specified\n", vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

#ifdef SP_GAME
	// Get our defaults
	G_SpawnString("fxFile", "env/exp_trail_comp", &ent->fxFile);
#else
	G_SpawnString("fxFile", "env/exp_trail_comp", &fx_file);
	G_SpawnString("fxFile2", "", &fx_file2);
#endif
	G_SpawnInt("damage", "128", &ent->damage);
	G_SpawnFloat("radius", "128", &ent->radius);
	G_SpawnFloat("speed", "350", &ent->speed);

#ifdef SP_GAME
	// Try to associate an effect file, unfortunately we won't know if this worked or not until the CGAME trys to register it...
	ent->fxID = G_EffectIndex(ent->fxFile);

	if (ent->cameraGroup)
	{
		G_EffectIndex(ent->cameraGroup);
	}

	if (ent->model)
	{
		ent->s.modelindex2 = G_ModelIndex(ent->model);
	}
#else
	G_SpawnInt("splashDamage", "0", &ent->splashDamage);
	G_SpawnInt("splashRadius", "0", &ent->splashRadius);

	ent->genericValue5 = G_EffectIndex(fx_file);
	ent->genericValue6 = fx_file2 && fx_file2[0] ? G_EffectIndex(fx_file2) : 0;
	ent->genericValue7 = ent->model && ent->model[0] ? G_ModelIndex(ent->model) : 0;
#endif

	// Give us a bit of time to spawn in the other entities, since we may have to target one of 'em
	SHR_SET_THINK(ent, fx_explosion_trail_link);
	ent->nextthink = level.time + 500;

	// Save our position and link us up!
	G_SetOrigin(ent, ent->s.origin);

	VectorSet(ent->SHR_maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(ent->SHR_maxs, -1, ent->SHR_mins);

	SHR_LinkEntity(ent);
}

//
//

//------------------------------------------
static void fx_target_beam_set_debounce(gentity_t * self)
{
#ifdef SP_GAME
	if (self->wait >= FRAMETIME)
	{
		self->attackDebounceTime = level.time + self->wait + Q_irand(-self->random, self->random);
#else
	const int rnd = (int)self->random;

	if (self->wait >= FRAMETIME)
	{
		self->attackDebounceTime = level.time + (int)self->wait + Q_irand(-rnd, rnd);
#endif
	}
	else if (self->wait < 0)
	{
		SHR_SET_USE(self, NULL);
	}
	else
	{
#ifdef SP_GAME
		self->attackDebounceTime = level.time + FRAMETIME + Q_irand(-self->random, self->random);
#else
		self->attackDebounceTime = level.time + FRAMETIME + Q_irand(-rnd, rnd);
#endif
	}
	}

//------------------------------------------
static void fx_target_beam_fire(gentity_t * ent)
{
	trace_t trace;
	vec3_t dir = { 0 }, org = { 0 }, end = { 0 };

#ifdef SP_GAME
	qboolean open = qfalse;

	if (!ent->enemy || !ent->enemy->inuse)
	{
		//info_null most likely
		//ignore = ent->s.number;
		ent->enemy = nullptr;
		VectorCopy(ent->s.origin2, org);
	}
	else
	{
		VectorCopy(ent->enemy->currentOrigin, org);
	}

	VectorCopy(org, ent->s.origin2);
	VectorSubtract(org, ent->s.origin, dir);
	VectorNormalize(dir);

	gi.trace(&trace, ent->s.origin, nullptr, nullptr, org, ENTITYNUM_NONE, MASK_SHOT, static_cast<EG2_Collision>(0),
		0); //ignore
	if (ent->spawnflags & 2)
	{
		open = qtrue;
		VectorCopy(org, end);
	}
	else
	{
		open = qfalse;
		VectorCopy(trace.endpos, end);
	}

	if (trace.fraction < 1.0)
	{
		if (trace.entityNum < ENTITYNUM_WORLD)
		{
			gentity_t* victim = &g_entities[trace.entityNum];
			if (victim && victim->takedamage)
			{
				if (ent->spawnflags & 4) // NO_KNOCKBACK
				{
					G_Damage(victim, ent, ent->activator, dir, trace.endpos, ent->damage, DAMAGE_NO_KNOCKBACK,
						MOD_UNKNOWN);
				}
				else
				{
					G_Damage(victim, ent, ent->activator, dir, trace.endpos, ent->damage, 0, MOD_UNKNOWN);
				}
			}
		}
	}

	G_AddEvent(ent, EV_TARGET_BEAM_DRAW, ent->fxID);
	VectorCopy(end, ent->s.origin2);

	if (open)
	{
		VectorScale(dir, -1, ent->pos1);
	}
	else
	{
		VectorCopy(trace.plane.normal, ent->pos1);
	}
#else
	if (ent->enemy && ent->enemy->inuse)
	{
		VectorCopy(ent->enemy->r.currentOrigin, org);
	}
	else
	{
		// an info_null (gone after the first second): the point it was at
		ent->enemy = NULL;
		VectorCopy(ent->pos2, org);
	}

	VectorSubtract(org, ent->r.currentOrigin, dir);
	VectorNormalize(dir);

	trap->Trace(&trace, ent->r.currentOrigin, NULL, NULL, org, ent->s.number, MASK_SHOT, qfalse, 0, 0);

	if (ent->spawnflags & 2)
	{
		VectorCopy(org, end); // OPEN
	}
	else
	{
		VectorCopy(trace.endpos, end);
	}

	if (trace.fraction < 1.0f && trace.entityNum < ENTITYNUM_WORLD && ent->damage)
	{
		gentity_t* victim = &g_entities[trace.entityNum];

		if (victim->inuse && victim->takedamage)
		{
			G_Damage(victim, ent, ent, dir, trace.endpos, ent->damage, ent->spawnflags & 4 ? DAMAGE_NO_KNOCKBACK : 0,
				MOD_UNKNOWN);
		}
	}

	VectorCopy(end, ent->s.origin2);
	if (ent->spawnflags & 2)
	{
		VectorScale(dir, -1, ent->s.angles2);
	}
	else
	{
		VectorCopy(trace.plane.normal, ent->s.angles2);
	}
	ent->s.time = level.time;
#endif

	SHR_SET_THINK(ent, fx_target_beam_think);
	ent->nextthink = level.time + FRAMETIME;
}

#ifdef SP_GAME
//------------------------------------------
static void fx_target_beam_fire_start(gentity_t * self)
{
	fx_target_beam_set_debounce(self);
	self->e_ThinkFunc = thinkF_fx_target_beam_think;
	self->nextthink = level.time + FRAMETIME;
	self->painDebounceTime = level.time + self->speed + Q_irand(-500, 500);
	fx_target_beam_fire(self);
}
#endif

//------------------------------------------
void fx_target_beam_use(gentity_t * self, gentity_t * other, gentity_t * activator)
{
	if (self->spawnflags & 8) // one shot
	{
		// ONE_SHOT
		fx_target_beam_fire(self);
		SHR_SET_THINK(self, NULL);
#ifdef SP_GAME
	}
	else if (self->e_ThinkFunc == thinkF_NULL)
	{
#else
		self->nextthink = 0;
	}
	else if (!self->think)
	{
#endif
		SHR_SET_THINK(self, fx_target_beam_think);
		self->nextthink = level.time + 50;
	}
	else
	{
		SHR_SET_THINK(self, NULL);
#ifndef SP_GAME
		self->nextthink = 0;
#endif
	}

	self->activator = activator;
}

//------------------------------------------
void fx_target_beam_think(gentity_t * ent)
{
	if (ent->attackDebounceTime > level.time)
	{
		ent->nextthink = level.time + FRAMETIME;
		return;
	}

#ifdef SP_GAME
	fx_target_beam_fire_start(ent);
#else
	fx_target_beam_set_debounce(ent);
	fx_target_beam_fire(ent);
#endif
}

#ifdef SP_GAME
//------------------------------------------
void fx_target_beam_link(gentity_t * ent)
{
	gentity_t* target = nullptr;
	vec3_t dir = {};

	target = G_Find(target, FOFS(targetname), ent->target);

	if (!target)
	{
		Com_Printf("bolt_link: unable to find target %s\n", ent->target);
		G_FreeEntity(ent);
		return;
	}

	ent->attackDebounceTime = level.time;

	if (!target->classname || Q_stricmp("info_null", target->classname))
	{
		//don't want to set enemy to something that's going to free itself... actually, this could be bad in other ways, too... ent pointer could be freed up and re-used by the time we check it next
		G_SetEnemy(ent, target);
	}
	VectorSubtract(target->s.origin, ent->s.origin, dir); //er, does it ever use dir?
	/*len = */
	VectorNormalize(dir); //er, does it use len or dir?
	vectoangles(dir, ent->s.angles); //er, does it use s.angles?

	VectorCopy(target->s.origin, ent->s.origin2);

	if (ent->spawnflags & 1)
	{
		// Do nothing
		ent->e_ThinkFunc = thinkF_NULL;
	}
	else
	{
		if (!(ent->spawnflags & 8)) // one_shot, only calls when used
		{
			// switch think functions to avoid doing the bolt_link every time
			ent->e_ThinkFunc = thinkF_fx_target_beam_think;
			ent->nextthink = level.time + FRAMETIME;
		}
	}

	ent->e_UseFunc = useF_fx_target_beam_use;
	gi.linkentity(ent);
}

/*QUAKED fx_target_beam (1 0.5 0.5) (-8 -8 -8) (8 8 8) STARTOFF OPEN NO_KNOCKBACK ONE_SHOT NO_IMPACT
 Emits specified effect file, doing damage if required

STARTOFF - must be used before it's on
OPEN - will draw all the way to the target, regardless of where the trace hits
NO_KNOCKBACK - beam damage does no knockback

 "fxFile" - Effect used to draw the beam, ( default "env/targ_beam" )
 "fxFile2" - Effect used for the beam impact effect, ( default "env/targ_beam_impact" )
 "targetname" - Fires only when used
 "duration" - How many seconds each burst lasts, -1 will make it stay on forever
 "wait" - If always on, how long to wait between blasts, in MILLISECONDS - default/min is 100 (1 frame at 10 fps), -1 means it will never fire again
 "random" - random amount of seconds added to/subtracted from "wait" each firing
 "damage" - How much damage to inflict PER FRAME (so probably want it kind of low), default is none
 "target" - ent to point at- you MUST have this.  This can be anything you want, including a moving ent - for static beams, just use info_null
*/
//------------------------------------------
void SP_fx_target_beam(gentity_t * ent)
{
	G_SetOrigin(ent, ent->s.origin);

	ent->speed *= 1000;
	ent->wait *= 1000;
	ent->random *= 1000;

	if (ent->speed < FRAMETIME)
	{
		ent->speed = FRAMETIME;
	}

	G_SpawnInt("damage", "0", &ent->damage);
	G_SpawnString("fxFile", "env/targ_beam", &ent->fxFile);

	if (ent->spawnflags & 16) // NO_IMPACT FX
	{
		ent->delay = 0;
	}
	else
	{
		G_SpawnString("fxFile2", "env/targ_beam_impact", &ent->cameraGroup);
		ent->delay = G_EffectIndex(ent->cameraGroup);
	}

	ent->fxID = G_EffectIndex(ent->fxFile);

	ent->activator = ent;
	ent->owner = nullptr;

	ent->e_ThinkFunc = thinkF_fx_target_beam_link;
	ent->nextthink = level.time + START_TIME_LINK_ENTS;

	VectorSet(ent->maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(ent->maxs, -1, ent->mins);

	gi.linkentity(ent);
}
#endif

/*QUAKED fx_cloudlayer (1 0.3 0.5) (-8 -8 -8) (8 8 8) TUBE ALT

  Creates a scalable scrolling cloud layer, mostly for bespin undercity but could be used other places

  TUBE - creates cloud layer with tube opening in the middle, must an INNER radius also
  ALT - uses slightly different shader, good if using two layers sort of close together

"radius" - outer radius of cloud layer, (default 2048)
"random" - inner radius of cloud layer, (default 128) only works for TUBE type
"wait" - adds curvature as it moves out to the edge of the layer.  ( default 0 ), 1 = small up, 3 = up more, -1 = small down, -3 = down more, etc.

*/
/*QUAKED fx_cloudlayer (1 0.3 0.5) (-8 -8 -8) (8 8 8) TUBE ALT
SP's (g_fx.cpp, 2026-11-19: bespin_undercity's clouds below had no spawn function in MP): a scalable scrolling cloud
layer.
TUBE - with a tube opening in the middle, must have an INNER radius also
ALT - a slightly different shader, good for two layers sort of close together
"radius" - outer radius (default 2048)
"random" - inner radius (default 128), only for TUBE
"wait" - curvature out to the edge (default 0): 1 = small up, 3 = up more, -1 = small down, -3 = down more
An ET_BEAM entity with s.generic1 2 the client draws (cg_ents.c CG_Clouds, the renderer's RT_CLOUDS): s.angles2 holds
radius, inner radius and curvature, s.time2 the TUBE / ALT flags. Sent to everyone (it is huge and well below them).
*/
void SP_fx_cloudlayer(gentity_t * ent)
{
	// HACK: this effect is never played, rather it just caches the shader I need cgame side
	G_EffectIndex("world/haze_cache");

	G_SpawnFloat("radius", "2048", &ent->radius);
	G_SpawnFloat("random", "128", &ent->random);
	G_SpawnFloat("wait", "0", &ent->wait);

#ifdef SP_GAME
	ent->s.eType = ET_CLOUD; // dumb
#endif

	G_SetOrigin(ent, ent->s.origin);

#ifdef SP_GAME
	ent->SHR_contents = 0;
#else
	ent->s.eType = ET_BEAM;
	ent->s.generic1 = 2; // a cloud layer
	ent->s.angles2[0] = ent->radius;
	ent->s.angles2[1] = ent->random;
	ent->s.angles2[2] = ent->wait;
	ent->s.time2 = ent->spawnflags & 3;

	ent->SHR_contents = 0;
	ent->r.svFlags |= SVF_BROADCAST;
#endif
	VectorSet(ent->SHR_maxs, 200, 200, 200);
	VectorScale(ent->SHR_maxs, -1, ent->SHR_mins);

	SHR_LinkEntity(ent);
}