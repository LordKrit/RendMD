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
#include "cgame/cg_media.h"
#include "game/g_navigator.h"

//client side shortcut hacks from cg_local.h
extern void CG_MiscModelExplosion(vec3_t mins, vec3_t maxs, int size, material_t chunk_type);
extern void CG_Chunks(int owner, vec3_t origin, const vec3_t mins, const vec3_t maxs, float speed, int num_chunks, material_t chunk_type, int custom_chunk, float base_scale, int custom_sound = 0);
extern gentity_t* G_CreateObject(gentity_t* owner, vec3_t origin, vec3_t angles, int modelIndex, int frame, trType_t tr_type, int effect_id);
extern void G_SpawnModel2Scale(gentity_t* ent);
#else
#define MDL_OTHER			0
#define MDL_ARMOR_HEALTH	1
#define MDL_AMMO			2

extern void G_MiscModelExplosion(vec3_t mins, vec3_t maxs, int size, material_t chunkType);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void G_Chunks(int owner, vec3_t origin, const vec3_t normal, const vec3_t mins, const vec3_t maxs,
	float speed, int numChunks, material_t chunkType, int customChunk, float baseScale);
#endif

//---------------------------------------------------
static void CacheChunkEffects(const material_t material)
{
	switch (material)
	{
	case MAT_GLASS:
		G_EffectIndex("chunks/glassbreak");
		break;
	case MAT_GLASS_METAL:
		G_EffectIndex("chunks/glassbreak");
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_ELECTRICAL:
	case MAT_ELEC_METAL:
		G_EffectIndex("chunks/sparkexplode");
		break;
	case MAT_METAL:
	case MAT_METAL2:
	case MAT_METAL3:
	case MAT_CRATE1:
	case MAT_CRATE2:
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_GRATE1:
		G_EffectIndex("chunks/grateexplode");
		break;
	case MAT_DRK_STONE:
	case MAT_LT_STONE:
	case MAT_GREY_STONE:
	case MAT_WHITE_METAL: // what is this crap really supposed to be??
#ifndef SP_GAME
	case MAT_SNOWY_ROCK:
#endif
		G_EffectIndex("chunks/rockbreaklg");
		G_EffectIndex("chunks/rockbreakmed");
		break;
	case MAT_ROPE:
		G_EffectIndex("chunks/ropebreak");
		//		G_SoundIndex(); // FIXME: give it a sound
		break;
	default:
		break;
	}
}

//--------------------------------------
void funcBBrushDieGo(gentity_t* self)
{
	vec3_t org = { 0 }, dir = { 0 }, up = { 0 };
	gentity_t* attacker = self->enemy;
	int size = 0;
	const material_t chunk_type = self->material;

#ifdef SP_GAME
	// if a missile is stuck to us, blow it up so we don't look dumb
	// FIXME: flag me so I should know to do this check!
	for (auto& g_entitie : g_entities)
	{
		if (g_entitie.s.groundEntityNum == self->s.number && g_entitie.s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entitie, self, self, nullptr, nullptr, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}

	//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
	gi.AdjustAreaPortalState(self, qtrue);
#else
	// if a missile is stuck to us, blow it up so we don't look dumb
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		if (g_entities[i].s.groundEntityNum == self->s.number && g_entities[i].s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entities[i], self, self, NULL, NULL, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}
#endif

	//So chunks don't get stuck inside me
	self->s.solid = 0;
	self->SHR_contents = 0;
	self->clipmask = 0;
	SHR_LinkEntity(self);

	VectorSet(up, 0, 0, 1);

	if (self->target && attacker != NULL)
	{
		G_UseTargets(self, attacker);
	}

	VectorSubtract(self->SHR_absmax, self->SHR_absmin, org); // size

	int num_chunks = Q_flrand(0.0f, 1.0f) * 6 + 18;

	// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
	// Volume is length * width * height...then break that volume down based on how many chunks we have
	float scale = sqrt(sqrt(org[0] * org[1] * org[2])) * 1.75f;

	if (scale > 48)
	{
		size = 2;
	}
	else if (scale > 24)
	{
		size = 1;
	}

	scale = scale / num_chunks;

	if (self->radius > 0.0f)
	{
		// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
		//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
		num_chunks *= self->radius;
	}

	VectorMA(self->SHR_absmin, 0.5, org, org);
	VectorAdd(self->SHR_absmin, self->SHR_absmax, org);
	VectorScale(org, 0.5f, org);

	if (attacker != NULL && attacker->client)
	{
		VectorSubtract(org, attacker->SHR_currentOrigin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(up, dir);
	}

	if (!(self->spawnflags & 2048)) // NO_EXPLOSION
	{
		// we are allowed to explode
#ifdef SP_GAME
		CG_MiscModelExplosion(self->absmin, self->absmax, size, chunk_type);
	}
	if (self->fxID)
	{
		// the map's own effect for it breaking ("playfx", MP maps)
		G_PlayEffect(self->fxID, org, up);
	}
	if (self->classname && !Q_stricmp(self->classname, "func_rotating") && player && player->client)
	{
		// a breakable turning in space (the asteroids of mp/siege_destroyer2) goes with a big bang, heard far off: its
		// effect's own sound carries no farther than any other, and they are thousands of units away. It is played on
		// the way to it, nearer the player the farther it is (fainter, but from where it is), out to about 25000.
		vec3_t to_it = {}, spot = {};
		VectorSubtract(org, player->currentOrigin, to_it);
#else
		G_MiscModelExplosion(self->r.absmin, self->r.absmax, size, chunk_type);
	}

	if (self->genericValue15)
	{
		//a custom effect to play
		vec3_t ang = { 0 };
		VectorSet(ang, 0.0f, 1.0f, 0.0f);
		G_PlayEffectID(self->genericValue15, org, ang);
	}

	if (self->classname && !Q_stricmp(self->classname, "func_rotating"))
	{
		// a breakable turning in space (the asteroids of mp/siege_destroyer2) goes with a big bang, heard far off: its
		// effect's own sound carries no farther than any other, and they are thousands of units away. Each player
		// hears it on the way to it, nearer him the farther it is (fainter, but from where it is), out to about 25000.
		const int sound = G_SoundIndex(va("sound/weapons/explosions/explosion_huge%d.mp3", Q_irand(1, 4)));
		for (int i = 0; i < level.maxclients; i++)
		{
			const gentity_t* pl = &g_entities[i];
			if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->r.svFlags & SVF_BOT)
			{
				continue;
			}
			vec3_t to_it = { 0 }, spot = { 0 };
			VectorSubtract(org, pl->client->ps.origin, to_it);
#endif
			const float dist = VectorNormalize(to_it);
			if (dist < 25000.0f)
			{
#ifdef SP_GAME
				VectorMA(player->currentOrigin, Q_min(dist, 200.0f + dist * 0.04f), to_it, spot);
				G_SoundAtSpot(spot, G_SoundIndex(va("sound/weapons/explosions/explosion_huge%d.mp3", Q_irand(1, 4))),
					qfalse);
#else
				VectorMA(pl->client->ps.origin, Q_min(dist, 200.0f + dist * 0.04f), to_it, spot);
				gentity_t* te = G_TempEntity(spot, EV_GENERAL_SOUND);
				te->s.eventParm = sound;
				te->r.svFlags |= SVF_SINGLECLIENT;
				te->r.singleClient = i;
			}
#endif
		}
	}

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		//explode
		AddSightEvent(attacker, org, 256, AEL_DISCOVERED, 100);
		AddSoundEvent(attacker, org, 128, AEL_DISCOVERED, qfalse, qtrue); //FIXME: am I on ground or not?
#ifdef SP_GAME
		G_RadiusDamage(org, self, self->splashDamage, self->splashRadius, self, MOD_UNKNOWN);
#else
		G_RadiusDamage(org, self, self->splashDamage, self->splashRadius, self, NULL, MOD_UNKNOWN);
#endif

		gentity_t* te = G_TempEntity(org, EV_GENERAL_SOUND);
		te->s.eventParm = G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	}
	else
	{
		//just break
#ifdef SP_GAME
		AddSightEvent(attacker, org, 128, AEL_DISCOVERED);
#else
		AddSightEvent(attacker, org, 128, AEL_DISCOVERED, 100);
#endif
		AddSoundEvent(attacker, org, 64, AEL_SUSPICIOUS, qfalse, qtrue); //FIXME: am I on ground or not?
	}

	//FIXME: base numChunks off size?
#ifdef SP_GAME
	CG_Chunks(self->s.number, org, self->absmin, self->absmax, 300, num_chunks, chunk_type, 0, scale,
		self->noise_index);
#else
	G_Chunks(self->s.number, org, dir, self->r.absmin, self->r.absmax, 300, num_chunks, chunk_type, 0,
		scale * self->mass);

	trap->AdjustAreaPortalState((sharedEntity_t*)self, qtrue);
#endif

	SHR_SET_THINK(self, G_FreeEntity);
	self->nextthink = level.time + 50;
}

void funcBBrushDie(SHR_DIE_PARAMS)
{
	self->takedamage = qfalse; //stop chain reaction runaway loops

#ifdef SP_GAME
	G_SetEnemy(self, attacker);
#else
	self->enemy = attacker;
#endif

	if (self->delay)
	{
		SHR_SET_THINK(self, funcBBrushDieGo);
		self->nextthink = level.time + floor(self->delay * 1000.0f);
		return;
	}

	funcBBrushDieGo(self);
}

void funcBBrushUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);
	if (self->spawnflags & 64)
	{
		//Using it doesn't break it, makes it use it's targets
		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
	}
	else
	{
		funcBBrushDie(self, other, activator, self->health, MOD_UNKNOWN);
	}
}

#ifdef SP_GAME
void funcBBrushPain(gentity_t* self, gentity_t* inflictor, const gentity_t* attacker, const vec3_t point, int damage,
	int mod,
	int hit_loc)
{
	if (self->painDebounceTime > level.time)
	{
		return;
	}

	if (self->paintarget)
	{
		G_UseTargets2(self, self->activator, self->paintarget);
	}

	G_ActivateBehavior(self, BSET_PAIN);

	if (self->material == MAT_DRK_STONE
		|| self->material == MAT_LT_STONE
		|| self->material == MAT_GREY_STONE)
	{
#else
void funcBBrushPain(gentity_t * self, gentity_t * attacker, int damage)
{
	if (self->painDebounceTime > level.time)
	{
		return;
	}

	if (self->paintarget && self->paintarget[0])
	{
		if (!self->activator)
		{
			if (attacker && attacker->inuse && attacker->client)
			{
				G_UseTargets2(self, attacker, self->paintarget);
			}
		}
		else
		{
			G_UseTargets2(self, self->activator, self->paintarget);
		}
	}

	G_ActivateBehavior(self, BSET_PAIN);

	if (self->material == MAT_DRK_STONE
		|| self->material == MAT_LT_STONE
		|| self->material == MAT_GREY_STONE
		|| self->material == MAT_SNOWY_ROCK)
	{
#endif
		vec3_t org = { 0 }, dir = { 0 };
		VectorSubtract(self->SHR_absmax, self->SHR_absmin, org); // size
		// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
		// Volume is length * width * height...then break that volume down based on how many chunks we have
		const float scale = VectorLength(org) / 100.0f;
		VectorMA(self->SHR_absmin, 0.5, org, org);
		VectorAdd(self->SHR_absmin, self->SHR_absmax, org);
		VectorScale(org, 0.5f, org);
		if (attacker != NULL && attacker->client)
		{
			VectorSubtract(attacker->SHR_currentOrigin, org, dir);
			VectorNormalize(dir);
		}
		else
		{
			VectorSet(dir, 0, 0, 1);
		}
#ifdef SP_GAME
		CG_Chunks(self->s.number, org, self->absmin, self->absmax, 300, Q_irand(1, 3), self->material, 0, scale);
	}

	if (self->wait == -1)
	{
		self->e_PainFunc = painF_NULL;
#else
		int numChunks = Q_irand(1, 3);
		if (self->radius > 0.0f)
		{
			// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
			//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
			numChunks = ceil(numChunks * self->radius);
		}
		G_Chunks(self->s.number, org, dir, self->r.absmin, self->r.absmax, 300, numChunks, self->material, 0,
			scale * self->mass);
	}

	if (self->wait == -1)
	{
		self->pain = 0;
#endif
		return;
	}

	self->painDebounceTime = level.time + self->wait;
}

static void InitBBrush(gentity_t * ent)
{
	float light = 0.0f;
	vec3_t color = { 0 };

	VectorCopy(ent->s.origin, ent->pos1);

	SHR_SetBrushModel(ent, ent->model);

	SHR_SET_DIE(ent, funcBBrushDie);

#ifdef SP_GAME
	ent->svFlags |= SVF_BBRUSH;

	// if the "model2" key is set, use a seperate model
	// for drawing, but clip against the brushes
	if (ent->model2)
	{
#else
	ent->flags |= FL_BBRUSH;

	//This doesn't have to be an svFlag, can just be a flag.
	//And it might not be needed anyway.
	//ent->r.svFlags |= SVF_BBRUSH;

	// if the "model2" key is set, use a seperate model
	// for drawing, but clip against the brushes
	if (ent->model2 && ent->model2[0])
	{
#endif
		ent->s.modelindex2 = G_ModelIndex(ent->model2);
#ifdef SP_GAME
		G_SpawnModel2Scale(ent);
#endif
	}

	// if the "color" or "light" keys are set, setup constantLight
	const qboolean light_set = G_SpawnFloat("light", "100", &light);
	const qboolean color_set = G_SpawnVector("color", "1 1 1", color);
	if (light_set || color_set)
	{
		int r = color[0] * 255;
		if (r > 255)
		{
			r = 255;
		}
		int g = color[1] * 255;
		if (g > 255)
		{
			g = 255;
		}
		int b = color[2] * 255;
		if (b > 255)
		{
			b = 255;
		}
		int i = light / 4;
		if (i > 255)
		{
			i = 255;
		}
		ent->s.constantLight = r | g << 8 | b << 16 | i << 24;
	}

	if (ent->spawnflags & 128)
	{
		//Can be used by the player's BUTTON_USE
		ent->SHR_svFlags |= SVF_PLAYER_USABLE;
	}

	ent->s.eType = ET_MOVER;
	SHR_LinkEntity(ent);

	ent->s.pos.trType = TR_STATIONARY;
	VectorCopy(ent->pos1, ent->s.pos.trBase);
	}

void funcBBrushTouch(gentity_t * ent, gentity_t * other, trace_t * trace)
{}

/*QUAKED func_breakable (0 .8 .5) ? INVINCIBLE IMPACT CRUSHER THIN SABERONLY HEAVY_WEAP USE_NOT_BREAK PLAYER_USE NO_EXPLOSION
INVINCIBLE - can only be broken by being used
IMPACT - does damage on impact
CRUSHER - won't reverse movement when hit an obstacle
THIN - can be broken by impact damage, like glass
SABERONLY - only takes damage from sabers
HEAVY_WEAP - only takes damage by a heavy weapon, like an emplaced gun or AT-ST gun.
USE_NOT_BREAK - Using it doesn't make it break, still can be destroyed by damage
PLAYER_USE - Player can use it with the use button
NO_EXPLOSION - Does not play an explosion effect, though will still create chunks if specified

When destroyed, fires it's trigger and chunks and plays sound "noise" or sound for type if no noise specified

"targetname" entities with matching target will fire it
"paintarget" target to fire when hit (but not destroyed)
"wait"		how long minimum to wait between firing paintarget each time hit
"delay"		When killed or used, how long (in seconds) to wait before blowing up (none by default)
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"target"	all entities with a matching targetname will be used when this is destoryed
"health"	default is 10
"radius"  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"NPC_targetname" - Only the NPC with this name can damage this
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
"redCrosshair" - crosshair turns red when you look at this

Damage: default is none
"splashDamage" - damage to do
"splashRadius" - radius for above damage

"team" - This cannot take damage from members of this team:
	"player"
	"neutral"
	"enemy"

Don't know if these work:
"color"		constantLight color
"light"		constantLight radius

"material" - default is "0 - MAT_METAL" - choose from this list:
0 = MAT_METAL		(basic blue-grey scorched-DEFAULT)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL2 chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL2 chunks)
7 = MAT_METAL2		(electronic type of metal)
8 = MAT_NONE		(no chunks)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )

*/
void SP_func_breakable(gentity_t * self)
{
#ifndef SP_GAME
	int t = 0;
	int force_visible = 0;
	char* s = NULL;

	G_SpawnString("playfx", "", &s);

	if (s && s[0])
	{
		//should we play a special death effect?
		self->genericValue15 = G_EffectIndex(s);
	}
	else
	{
		self->genericValue15 = 0;
	}
#endif
	if (!(self->spawnflags & 1))
	{
		if (!self->health)
		{
			self->health = 10;
		}
#ifndef SP_GAME
	}

	// Missions (2026-12-30): a wall only one NPC can break (t3_stamp's rancor: 1100 to 1400 health) goes down in a few blows
	if (level.gametype == GT_SINGLE_PLAYER && self->NPC_targetname && self->NPC_targetname[0] && self->health > 400)
	{
		self->health = 400;
	}

	G_SpawnInt("showhealth", "0", &t);

	if (t)
	{
		//a non-0 maxhealth value will mean we want to show the health on the hud
		self->maxHealth = self->health;
		G_ScaleNetHealth(self);
#endif
	}

	if (self->spawnflags & 16) // saber only
	{
		self->flags |= FL_DMG_BY_SABER_ONLY;
	}
	else if (self->spawnflags & 32) // heavy weap
	{
		self->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
	}

	if (self->health)
	{
		self->takedamage = qtrue;
	}

	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"); //precaching
	G_SpawnFloat("radius", "1", &self->radius); // used to scale chunk code if desired by a designer

#ifdef SP_GAME
	// MP maps: "numchunks" scales the number of chunks as "radius" does, "playfx" is an effect played when it breaks
	float num_chunks = 1.0f;
	if (G_SpawnFloat("numchunks", "1", &num_chunks) && num_chunks > 0.0f)
	{
		self->radius *= num_chunks;
	}
	char* death_fx = nullptr;
	G_SpawnString("playfx", "", &death_fx);
	self->fxID = death_fx && death_fx[0] ? G_EffectIndex(death_fx) : 0;
	G_SpawnInt("material", "0", reinterpret_cast<int*>(&self->material));
#else
	G_SpawnInt("material", "0", (int*)&self->material);

	G_SpawnInt("splashDamage", "0", &self->splashDamage);
	G_SpawnInt("splashRadius", "0", &self->splashRadius);
#endif
	CacheChunkEffects(self->material);

	SHR_SET_USE(self, funcBBrushUse);

	{
		SHR_SET_PAIN(self, funcBBrushPain);
	}

	SHR_SET_TOUCH(self, funcBBrushTouch);

#ifdef SP_GAME
	if (self->team && self->team[0])
	{
		self->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, self->team));
		if (self->noDamageTeam == TEAM_FREE)
		{
			G_Error("team name %s not recognized\n", self->team);
		}
#else
	if (self->team && self->team[0] && G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!self->teamnodmg)
	{
		self->teamnodmg = atoi(self->team);
#endif
	}
	self->team = NULL;
	if (!self->model)
	{
		SHR_Error("func_breakable with NULL model\n");
	}
	InitBBrush(self);

#ifdef SP_GAME
	char* s = nullptr;
#endif
	if (G_SpawnString("noise", "*NOSOUND*", &s))
	{
		char buffer[MAX_QPATH] = { 0 };
		Q_strncpyz(buffer, s, sizeof buffer);
		COM_DefaultExtension(buffer, sizeof buffer, ".wav");
		self->noise_index = G_SoundIndex(buffer);
	}

#ifdef SP_GAME
	int force_visible = 0;
#endif
	G_SpawnInt("forcevisible", "0", &force_visible);
	if (force_visible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(self->s.origin, vec3_origin))
		{
			//no origin brush
			self->SHR_svFlags |= SVF_BROADCAST;
		}
		self->s.eFlags |= EF_FORCE_VISIBLE;
	}

	int red_crosshair = 0;
	G_SpawnInt("redCrosshair", "0", &red_crosshair);
	if (red_crosshair)
	{
		//can see these through walls with force sight, so must be broadcast
		self->flags |= FL_RED_CROSSHAIR;
	}

#ifndef SP_GAME
	if (!self->radius)
	{
		//numchunks multiplier
		self->radius = 1.0f;
	}
	if (!self->mass)
	{
		//chunksize multiplier
		self->mass = 1.0f;
	}
	self->genericValue4 = 1; //so damage sys knows it's a bbrush
#endif
	}

//pain function for model_breakables
void misc_model_breakable_pain(SHR_PAIN_PARAMS)
{
	if (self->health > 0)
	{
		// still alive, react to the pain
		if (self->paintarget)
		{
			G_UseTargets2(self, self->activator, self->paintarget);
		}

		// Don't do script if dead
		G_ActivateBehavior(self, BSET_PAIN);
	}
}

#ifdef SP_GAME
void misc_model_breakable_die(gentity_t * self, const gentity_t * inflictor, gentity_t * attacker, int damage,
	int means_of_death,
	int dflags, int hit_loc)
{
	float size = 0.0f;
	vec3_t dir = {}, up = {}, dis = {};

	// FIX: defensive guard – make the contract explicit for the analyzer
	if (!self)
	{
		return;
	}

	if (self->e_DieFunc == dieF_NULL) // i was probably already killed since my die func was removed
	{
#else
void misc_model_breakable_die(gentity_t * self, const gentity_t * inflictor, gentity_t * attacker, int damage,
	int mod)
{
	float size = 0;
	vec3_t dir = { 0 }, up = { 0 }, dis = { 0 };

	if (self->die == NULL) //i was probably already killed since my die func was removed
	{
#endif
#ifndef FINAL_BUILD
#ifdef SP_GAME
		gi.Printf(S_COLOR_YELLOW "Recursive misc_model_breakable_die.  Use targets probably pointing back at self.\n");
#else
		G_Printf(S_COLOR_YELLOW"Recursive misc_model_breakable_die.  Use targets probably pointing back at self.\n");
#endif
#endif
		return; // this happens when you have a cyclic target chain!
	}

	// NOTE: Stop any scripts that are currently running (FLUSH)... ?
	// Turn off animation
	self->s.frame = self->startFrame = self->endFrame = 0;
	self->SHR_svFlags &= ~SVF_ANIMATING;

	self->health = 0;

	// Throw some chunks
	AngleVectors(self->s.apos.trBase, dir, NULL, NULL);
	VectorNormalize(dir);

	int num_chunks = Q_flrand(0.0f, 1.0f) * 6 + 20;

	VectorSubtract(self->SHR_absmax, self->SHR_absmin, dis);

	// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
	// Volume is length * width * height...then break that volume down based on how many chunks we have
#ifdef SP_GAME
	float scale = sqrtf(sqrtf(dis[0] * dis[1] * dis[2])) * 1.75f;

	if (scale > 48.0f)
	{
		size = 2.0f;
#else
	float scale = sqrt(sqrt(dis[0] * dis[1] * dis[2])) * 1.75f;

	if (scale > 48)
	{
		size = 2;
#endif
	}
	else if (scale > 24)
	{
		size = 1;
	}

	scale = scale / num_chunks;

	if (self->radius > 0.0f)
	{
		// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
		// I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
#ifdef SP_GAME
		num_chunks = static_cast<int>(num_chunks * self->radius);
#else
		num_chunks *= self->radius;
#endif
	}

	VectorAdd(self->SHR_absmax, self->SHR_absmin, dis);
	VectorScale(dis, 0.5f, dis);

#ifdef SP_GAME
	CG_Chunks(self->s.number, dis, self->absmin, self->absmax, 300, num_chunks, self->material, self->s.modelindex3,
		scale);

	self->e_PainFunc = painF_NULL;
	self->e_DieFunc = dieF_NULL;
#else
	G_Chunks(self->s.number, dis, dir, self->r.absmin, self->r.absmax, 300, num_chunks, self->material, 0, scale);

	self->pain = NULL;
	self->die = NULL;
#endif

	self->takedamage = qfalse;

	if (!(self->spawnflags & 4))
	{
		// We don't want to stay solid
		self->s.solid = 0;
		self->SHR_contents = 0;
		self->clipmask = 0;

#ifdef SP_GAME
		NAV::WayEdgesNowClear(self);
#endif

		SHR_LinkEntity(self);
	}

	VectorSet(up, 0, 0, 1);

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

#ifdef SP_GAME
	if (inflictor && inflictor->client)
	{
#else
	if (inflictor->client)
	{
#endif
		VectorSubtract(self->SHR_currentOrigin, inflictor->SHR_currentOrigin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(up, dir);
	}

	if (!(self->spawnflags & 2048)) // NO_EXPLOSION
	{
		// Ok, we are allowed to explode, so do it now!
		if (self->splashDamage > 0 && self->splashRadius > 0)
		{
			// explode
			vec3_t org = { 0 };
			AddSightEvent(attacker, self->SHR_currentOrigin, 256, AEL_DISCOVERED, 100);
			AddSoundEvent(attacker, self->SHR_currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
			//FIXME: am I on ground or not?
			// up the origin a little for the damage check, because several models have their origin on the ground, so they don't alwasy do damage, not the optimal solution...
			VectorCopy(self->SHR_currentOrigin, org);
			if (self->SHR_mins[2] > -4)
			{
				// origin is going to be below it or very very low in the model
				// center the origin
				org[2] = self->SHR_currentOrigin[2] + self->SHR_mins[2] + (self->SHR_maxs[2] - self->SHR_mins[2]) / 2.0f;
			}

#ifdef SP_GAME
			G_RadiusDamage(org, self, self->splashDamage, self->splashRadius, self, MOD_UNKNOWN);
#else
			G_RadiusDamage(org, self, self->splashDamage, self->splashRadius, self, self, MOD_UNKNOWN);
#endif

			if (self->model &&
				(Q_stricmp("models/map_objects/ships/tie_fighter.md3", self->model) == 0 ||
					Q_stricmp("models/map_objects/ships/tie_bomber.md3", self->model) == 0))
			{
#ifdef SP_GAME
				// TEMP HACK for Tie Fighters- they're HUGE
				G_PlayEffect("explosions/fighter_explosion2", self->currentOrigin);
				G_Sound(self, G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav"));
				self->s.loopSound = 0;
			}
			else
			{
				CG_MiscModelExplosion(self->absmin, self->absmax, size, self->material);
				G_Sound(self, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
#else
				//TEMP HACK for Tie Fighters- they're HUGE
				G_PlayEffect(G_EffectIndex("explosions/fighter_explosion2"), self->r.currentOrigin,
					self->r.currentAngles);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav"));
				self->s.loopSound = 0;
			}
			else
			{
				G_MiscModelExplosion(self->r.absmin, self->r.absmax, size, self->material);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
#endif
				self->s.loopSound = 0;
			}
		}
		else
		{
			// just break
			AddSightEvent(attacker, self->SHR_currentOrigin, 128, AEL_DISCOVERED, 0);
			AddSoundEvent(attacker, self->SHR_currentOrigin, 64, AEL_SUSPICIOUS, qfalse, qtrue);

#ifdef SP_GAME
			CG_MiscModelExplosion(self->absmin, self->absmax, size, self->material);
			G_Sound(self, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
		}
	}

	self->e_ThinkFunc = thinkF_NULL;
#else
			//FIXME: am I on ground or not?
			// This is the default explosion
			G_MiscModelExplosion(self->r.absmin, self->r.absmax, size, self->material);
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
	}
	}

	self->think = NULL;
#endif
	self->nextthink = -1;

	if (self->s.modelindex2 != -1 && !(self->spawnflags & 8))
	{
		// FIXME: modelindex doesn't get set to -1 if the damage model doesn't exist
		self->SHR_svFlags |= SVF_BROKEN;
#ifdef SP_GAME
		self->s.modelindex = self->s.modelindex2;
#else
		self->s.modelIndex = self->s.modelindex2;
#endif
		G_ActivateBehavior(self, BSET_DEATH);
	}
	else
	{
		G_FreeEntity(self);
	}
}

#ifndef SP_GAME
static void misc_model_breakable_touch(gentity_t * self, gentity_t * other, trace_t * trace)
{
	//touch function for model breakable.  doesn't actually do anything, but we need one to prevent crashs like the one on taspir2
}
#endif

static void misc_model_throw_at_target4(gentity_t * self, const gentity_t * activator)
{
	vec3_t push_dir = { 0 }, kvel = { 0 };
	float knockback = 200;
	float mass = self->mass;
	const gentity_t* target = G_Find(NULL, FOFS(targetname), self->target4);
	if (!target)
	{
		//nothing to throw ourselves at...
		return;
	}
	VectorSubtract(target->SHR_currentOrigin, self->SHR_currentOrigin, push_dir);
	knockback -= VectorNormalize(push_dir);
	if (knockback < 100)
	{
		knockback = 100;
	}
	VectorCopy(self->SHR_currentOrigin, self->s.pos.trBase);
	self->s.pos.trTime = level.time; // move a bit on the very first frame
	if (self->s.pos.trType != TR_INTERPOLATE)
	{
		//don't do this to rolling missiles
		self->s.pos.trType = TR_GRAVITY;
	}

	if (mass < 50)
	{
		//???
		mass = 50;
	}

	if (SHR_CVAR(g_gravity).value > 0)
	{
		VectorScale(push_dir, SHR_CVAR(g_knockback).value * knockback / mass * 0.8, kvel);
		kvel[2] = push_dir[2] * SHR_CVAR(g_knockback).value * knockback / mass * 1.5;
	}
	else
	{
		VectorScale(push_dir, SHR_CVAR(g_knockback).value * knockback / mass, kvel);
	}

	VectorAdd(self->s.pos.trDelta, kvel, self->s.pos.trDelta);
	if (SHR_CVAR(g_gravity).value > 0)
	{
		if (self->s.pos.trDelta[2] < knockback)
		{
			self->s.pos.trDelta[2] = knockback;
		}
	}
	//no trDuration?
#ifdef SP_GAME
	if (self->e_ThinkFunc != thinkF_G_RunObject)
	{
#else
	if (self->think != G_RunObject)
	{
#endif
		//objects spin themselves?
		//spin it
		//FIXME: messing with roll ruins the rotational center???
		self->s.apos.trTime = level.time;
		self->s.apos.trType = TR_LINEAR;
		VectorClear(self->s.apos.trDelta);
		self->s.apos.trDelta[1] = Q_irand(-800, 800);
#ifdef SP_GAME
	}

	self->forcePushTime = level.time + 600; // let the push effect last for 600 ms
	if (activator)
	{
		self->forcePuller = activator->s.number; //remember this regardless
	}
	else
	{
		self->forcePuller = 0;
#endif
	}
	}

void misc_model_use(gentity_t * self, const gentity_t * other, gentity_t * activator)
{
	if (self->target4)
	{
		//throw me at my target!
		misc_model_throw_at_target4(self, activator);
		return;
	}

#ifdef SP_GAME
	if (self->health <= 0 && self->max_health > 0)
	{
#else
	if (self->health <= 0 && self->maxHealth > 0)
	{
#endif
		//used while broken fired target3
		G_UseTargets2(self, activator, self->target3);
		return;
	}

	// Become solid again.
	if (!self->count)
	{
		self->count = 1;
		self->activator = activator;
		self->SHR_svFlags &= ~SVF_NOCLIENT;
		self->s.eFlags &= ~EF_NODRAW;
	}

	G_ActivateBehavior(self, BSET_USE);
	//Don't explode if they've requested it to not
	if (self->spawnflags & 64)
	{
		//Usemodels toggling
		if (self->spawnflags & 32)
		{
#ifdef SP_GAME
			if (self->s.modelindex == self->sound1to2)
			{
				self->s.modelindex = self->sound2to1;
			}
			else
			{
				self->s.modelindex = self->sound1to2;
			}
		}

		return;
	}

	self->e_DieFunc = dieF_misc_model_breakable_die;
#else
			if (self->s.modelIndex == self->sound1to2)
			{
				self->s.modelIndex = self->sound2to1;
			}
			else
			{
				self->s.modelIndex = self->sound1to2;
			}
	}

		return;
}

	self->die = misc_model_breakable_die;
#endif
	misc_model_breakable_die(self, other, activator, self->health, MOD_UNKNOWN);
}

#ifdef SP_GAME
constexpr auto MDL_OTHER = 0;
constexpr auto MDL_ARMOR_HEALTH = 1;
constexpr auto MDL_AMMO = 2;
#else
qboolean Add_Ammo2(const gentity_t * ent, const int ammotype, const int amount)
{
	if (ent->client->ps.ammo[ammotype] == ammoData[ammotype].max)
	{
		//ammo maxed
		return qfalse;
	}

	ent->client->ps.ammo[ammotype] += amount;

	if (ent->client->ps.ammo[ammotype] > ammoData[ammotype].max)
		ent->client->ps.ammo[ammotype] = ammoData[ammotype].max;

	return qtrue;
}
#endif

//initization for misc_model_breakable
static void misc_model_breakable_init(gentity_t * ent)
{
#ifdef SP_GAME
	constexpr int type = MDL_OTHER;
#else
	const int type = MDL_OTHER;
#endif

	if (!ent->model)
	{
		SHR_Error("no model set on %s at (%.1f %.1f %.1f)\n", ent->classname, ent->s.origin[0], ent->s.origin[1],
			ent->s.origin[2]);
	}
	//Main model
#ifdef SP_GAME
	ent->s.modelindex = ent->sound2to1 = G_ModelIndex(ent->model);
#else
	ent->s.modelIndex = ent->sound2to1 = G_ModelIndex(ent->model);
#endif

	if (ent->spawnflags & 1)
	{
		//Blocks movement
		ent->SHR_contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
#ifndef SP_GAME
		//Was CONTENTS_SOLID, but only architecture should be this
		ent->s.solid = 2; //SOLID_BBOX
		ent->clipmask = MASK_PLAYERSOLID;
#endif
		//Was CONTENTS_SOLID, but only architecture should be this
	}
	else if (ent->health)
	{
		//Can only be shot
		ent->SHR_contents = CONTENTS_SHOTCLIP;
	}

	if (type == MDL_OTHER)
	{
#ifdef SP_GAME
		ent->e_UseFunc = useF_misc_model_use;
#else
		ent->use = misc_model_use;
#endif
	}

	if (ent->health)
	{
		G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
#ifdef SP_GAME
		ent->max_health = ent->health;
		ent->takedamage = qtrue;
		ent->e_PainFunc = painF_misc_model_breakable_pain;
		ent->e_DieFunc = dieF_misc_model_breakable_die;
	}
#else
		ent->maxHealth = ent->health;
		G_ScaleNetHealth(ent);
		ent->takedamage = qtrue;
		ent->pain = misc_model_breakable_pain;
		ent->die = misc_model_breakable_die;
}

	ent->touch = misc_model_breakable_touch;
#endif
	}

#ifndef SP_GAME
static gentity_t* TieBomber_NearestPlayer(const gentity_t * self, float* dist);
#endif

void TieFighterThink(gentity_t * self)
{
#ifdef SP_GAME
	const gentity_t* player = &g_entities[0];
#else
	// (SP: the player. Here the nearest living player, as for the TIE bomber below)
	float nearestDist = 0;
	const gentity_t* player = TieBomber_NearestPlayer(self, &nearestDist);
#endif

	if (self->health <= 0)
	{
		return;
	}

	self->nextthink = level.time + FRAMETIME;
	if (player)
	{
		vec3_t player_dir = { 0 }, fighter_dir = { 0 }, fwd = { 0 }, rt = { 0 };

		//use player eyepoint
		VectorSubtract(player->SHR_currentOrigin, self->SHR_currentOrigin, player_dir);
		const float player_dist = VectorNormalize(player_dir);
		VectorSubtract(self->SHR_currentOrigin, self->SHR_lastOrigin, fighter_dir);
		VectorCopy(self->SHR_currentOrigin, self->SHR_lastOrigin);
		float fighter_speed = VectorNormalize(fighter_dir) * 1000;
		AngleVectors(self->SHR_currentAngles, fwd, rt, NULL);

		if (fighter_speed)
		{
			// Magic number fun!  Speed is used for banking, so modulate the speed by a sine wave
			fighter_speed *= sin(100 * 0.003);

			// Clamp to prevent harsh rolling
			if (fighter_speed > 10)
				fighter_speed = 10;

			const float side = fighter_speed * DotProduct(fighter_dir, rt);
			self->s.apos.trBase[2] -= side;
		}

		//FIXME: bob up/down, strafe left/right some
		const float dot = DotProduct(player_dir, fighter_dir);
		if (dot > 0)
		{
			//heading toward the player
			if (player_dist < 1024)
			{
				if (DotProduct(player_dir, fwd) > 0.7)
				{
					//facing the player
					if (self->attackDebounceTime < level.time)
					{
						gentity_t* bolt = G_Spawn();

						bolt->classname = "tie_proj";
						bolt->nextthink = level.time + 10000;
						SHR_SET_THINK(bolt, G_FreeEntity);
						bolt->s.eType = ET_MISSILE;
						bolt->s.weapon = WP_BLASTER;
						bolt->owner = self;
						bolt->damage = 30;
						bolt->dflags = DAMAGE_NO_KNOCKBACK;
						// Don't push them around, or else we are constantly re-aiming
						bolt->splashDamage = 0;
						bolt->splashRadius = 0;
#ifdef SP_GAME
						bolt->methodOfDeath = MOD_ENERGY; // ?
#else
						bolt->methodOfDeath = MOD_ELECTROCUTE; // ?
#endif
						bolt->clipmask = MASK_SHOT;

						bolt->s.pos.trType = TR_LINEAR;
						bolt->s.pos.trTime = level.time; // move a bit on the very first frame
						VectorCopy(self->SHR_currentOrigin, bolt->s.pos.trBase);
						VectorScale(fwd, 8000, bolt->s.pos.trDelta);
						SnapVector(bolt->s.pos.trDelta); // save net bandwidth
						VectorCopy(self->SHR_currentOrigin, bolt->SHR_currentOrigin);

						if (!Q_irand(0, 2))
						{
							G_SoundOnEnt(bolt, CHAN_VOICE, "sound/weapons/tie_fighter/tie_fire.wav");
						}
						else
						{
							G_SoundOnEnt(bolt, CHAN_VOICE,
								va("sound/weapons/tie_fighter/tie_fire%d.wav", Q_irand(2, 3)));
						}
						self->attackDebounceTime = level.time + Q_irand(300, 2000);
					}
				}
			}
		}

		if (player_dist < 1024) //512 )
		{
			//within range to start our sound
			if (dot > 0)
			{
				if (!self->fly_sound_debounce_time)
				{
					//start sound
					G_SoundOnEnt(self, CHAN_VOICE, va("sound/weapons/tie_fighter/tiepass%d.wav", Q_irand(1, 5)));
					self->fly_sound_debounce_time = 2000;
				}
				else
				{
					//sound already started
					self->fly_sound_debounce_time = -1;
				}
			}
		}
		else if (self->fly_sound_debounce_time < level.time)
		{
			self->fly_sound_debounce_time = 0;
		}
	}
}

#ifdef SP_GAME
void TieFighterUse(gentity_t * self, const gentity_t * other, const gentity_t * activator)
{
	if (!self || !other || !activator)
		return;

	vec3_t fwd = {}, rt = {};
	AngleVectors(self->currentAngles, fwd, rt, nullptr);

	gentity_t* bolt = G_Spawn();

	bolt->classname = "tie_proj";
	bolt->nextthink = level.time + 10000;
	bolt->e_ThinkFunc = thinkF_G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_TIE_FIGHTER;
	bolt->owner = self;
	bolt->damage = 30;
	bolt->dflags = DAMAGE_NO_KNOCKBACK; // Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_ENERGY; // ?
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(self->currentOrigin, bolt->s.pos.trBase);
	rt[2] += 2.0f;
	VectorMA(bolt->s.pos.trBase, -15.0, rt, bolt->s.pos.trBase);
	VectorScale(fwd, 3000, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(self->currentOrigin, bolt->currentOrigin);

	bolt = G_Spawn();

	bolt->classname = "tie_proj";
	bolt->nextthink = level.time + 10000;
	bolt->e_ThinkFunc = thinkF_G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_TIE_FIGHTER;
	bolt->owner = self;
	bolt->damage = 30;
	bolt->dflags = DAMAGE_NO_KNOCKBACK; // Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_ENERGY; // ?
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(self->currentOrigin, bolt->s.pos.trBase);
	rt[2] -= 4.0f;
	VectorMA(bolt->s.pos.trBase, 15.0, rt, bolt->s.pos.trBase);
	VectorScale(fwd, 3000, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(self->currentOrigin, bolt->currentOrigin);
}

void TouchTieBomb(gentity_t * self, gentity_t * other, trace_t * trace)
{
	// Stop the effect.
	G_StopEffect(G_EffectIndex("ships/tiebomber_bomb_falling"), self->playerModel,
		gi.G2API_AddBolt(&self->ghoul2[0], "model_root"), self->s.number);

	SHR_SET_THINK(self, G_FreeEntity);
	self->nextthink = level.time + FRAMETIME;
	G_PlayEffect(G_EffectIndex("ships/tiebomber_explosion2"), self->currentOrigin, self->currentAngles);
	G_RadiusDamage(self->currentOrigin, self, 900, 500, self, MOD_EXPLOSIVE_SPLASH);
}

constexpr auto MIN_PLAYER_DIST = 1600;

void TieBomberThink(gentity_t * self)
{
#else
// TIE bomber bombs, as SP's TieBomberThink / TouchTieBomb (vjun1). SP drops them on the one player; here on the
// nearest living player. SP bolts the looping falling effect to an invisible ghoul2 bomb; MP plays it at the bomb
// every frame instead (no model on the bomb).
#define TIE_BOMB_PLAYER_DIST	1600
#define TIE_BOMB_LIFE			10000

void TouchTieBomb(gentity_t * self, gentity_t * other, trace_t * trace)
{
	vec3_t up = { 0, 0, 1 };

	(void)other;
	(void)trace;
	SHR_SET_THINK(self, G_FreeEntity);
	self->nextthink = level.time + FRAMETIME;
	self->touch = NULL;
	G_PlayEffectID(G_EffectIndex("ships/tiebomber_explosion2"), self->r.currentOrigin, up);
	G_RadiusDamage(self->r.currentOrigin, self, 900, 500, self, NULL, MOD_UNKNOWN);
}

static void TieBomb_Think(gentity_t * self)
{
	vec3_t up = { 0, 0, 1 };

	if (self->genericValue5 < level.time)
	{
		//fell out of the world
		G_FreeEntity(self);
		return;
	}
	G_PlayEffectID(G_EffectIndex("ships/tiebomber_bomb_falling"), self->r.currentOrigin, up);
	G_RunObject(self); //sets nextthink; TouchTieBomb on impact
}

static gentity_t* TieBomber_NearestPlayer(const gentity_t * self, float* dist)
{
	gentity_t* best = NULL;
	float bestDist = 0;

	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* pl = &g_entities[i];
		vec3_t dir;

		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED
			|| pl->client->sess.sessionTeam == TEAM_SPECTATOR || pl->health <= 0)
		{
			continue;
		}
		VectorSubtract(pl->r.currentOrigin, self->r.currentOrigin, dir);
		const float d = VectorLength(dir);
		if (!best || d < bestDist)
		{
			best = pl;
			bestDist = d;
		}
	}
	*dist = bestDist;
	return best;
}

void TieBomberThink(gentity_t * self)
{
	float player_dist = 0;
#endif
	// NOTE: Lerp2Angles will think this thinkfunc if the model is a misc_model_breakable. Watchout
	// for that in a script (try to just use ROFF's?).

	// Stop thinking, you're dead.
	if (self->health <= 0)
	{
		return;
	}

	// Needed every think...
	self->nextthink = level.time + FRAMETIME;

#ifdef SP_GAME
	const gentity_t* player = &g_entities[0];
	vec3_t player_dir = {};

	//use player eyepoint
	VectorSubtract(player->currentOrigin, self->currentOrigin, player_dir);
	const float player_dist = VectorNormalize(player_dir);

	// Time to attack?
	if (player->health > 0 && player_dist < MIN_PLAYER_DIST && self->attackDebounceTime < level.time)
	{
		// Doesn't matter what model gets loaded here, as long as it exists.
		// It's only used as a point on to which the falling effect for the bomb
		// can be attached to (kinda inefficient, I know).
		constexpr char name1[200] = "models/players/gonk/model.glm";
		gentity_t* bomb = G_CreateObject(self, self->s.pos.trBase, self->s.apos.trBase, 0, 0, TR_GRAVITY, 0);
		bomb->s.modelindex = G_ModelIndex(name1);
		gi.G2API_InitGhoul2Model(bomb->ghoul2, name1, bomb->s.modelindex, NULL_HANDLE, NULL_HANDLE, 0, 0);
		bomb->s.radius = 50;
		bomb->s.eFlags |= EF_NODRAW;

		// Make the bombs go forward in the bombers direction a little.
		vec3_t fwd = { 0 }, rt = { 0 };
#else
	// Time to attack?
	if (TieBomber_NearestPlayer(self, &player_dist) && player_dist < TIE_BOMB_PLAYER_DIST
		&& self->attackDebounceTime < level.time)
	{
		vec3_t fwd = { 0 }, rt = { 0 };
		gentity_t* bomb = G_Spawn();

		bomb->classname = "tie_bomb";
		bomb->s.eType = ET_GENERAL;
		bomb->r.svFlags |= SVF_NOCLIENT; //nothing to draw, the effect is the bomb
		bomb->parent = self; //the fall does not hit the bomber
		bomb->clipmask = MASK_SOLID;
		VectorSet(bomb->r.mins, -4, -4, -4);
		VectorSet(bomb->r.maxs, 4, 4, 4);
		G_SetOrigin(bomb, self->s.pos.trBase);
		G_SetAngles(bomb, self->s.apos.trBase);
#endif

		// Make the bombs go forward in the bombers direction a little.
		AngleVectors(self->SHR_currentAngles, fwd, rt, NULL);
		rt[2] -= 0.5f;
		VectorMA(bomb->s.pos.trBase, -30.0, rt, bomb->s.pos.trBase);
#ifndef SP_GAME
		VectorCopy(bomb->s.pos.trBase, bomb->r.currentOrigin);
		bomb->s.pos.trType = TR_GRAVITY;
		bomb->s.pos.trTime = level.time;
#endif
		VectorScale(fwd, 300, bomb->s.pos.trDelta);
		SnapVector(bomb->s.pos.trDelta); // save net bandwidth

#ifdef SP_GAME
		// Start the effect.
		G_PlayEffect(G_EffectIndex("ships/tiebomber_bomb_falling"), bomb->playerModel,
			gi.G2API_AddBolt(&bomb->ghoul2[0], "model_root"), bomb->s.number, bomb->currentOrigin, 1000,
			qtrue);
#else
		bomb->think = TieBomb_Think;
		bomb->nextthink = level.time + FRAMETIME;
		bomb->genericValue5 = level.time + TIE_BOMB_LIFE;
#endif

		// Set the tie bomb to have a touch function, so when it hits the ground (or whatever), there's a nice 'boom'.
		SHR_SET_TOUCH(bomb, TouchTieBomb);
#ifndef SP_GAME
		trap->LinkEntity((sharedEntity_t*)bomb);
#endif

		self->attackDebounceTime = level.time + 1000;
	}
	}

void misc_model_breakable_gravity_init(gentity_t * ent, const qboolean drop_to_floor)
{
#ifndef SP_GAME
	trace_t tr = { 0 };
#endif
	G_EffectIndex("melee/kick_impact");
	G_EffectIndex("melee/kick_impact_silent");
	G_SoundIndex("sound/movers/objects/objectHit.wav");
	G_SoundIndex("sound/movers/objects/objectHitHeavy.wav");
	G_SoundIndex("sound/movers/objects/objectBreak.wav");
	//FIXME: dust impact effect when hits ground?
	ent->s.eType = ET_GENERAL;
#ifdef SP_GAME
	ent->s.eFlags |= EF_BOUNCE_HALF;
#else
	ent->flags |= FL_BOUNCE_HALF;
#endif
	ent->clipmask = MASK_SOLID | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP; //?
	if (!ent->mass)
	{
		//not overridden by designer
		ent->mass = VectorLength(ent->SHR_maxs) + VectorLength(ent->SHR_mins);
	}
	ent->physicsBounce = ent->mass;
#ifdef SP_GAME
	//drop to floor
	trace_t tr;
#endif
	//drop to floor
	if (drop_to_floor)
	{
		vec3_t bottom = { 0 };
		vec3_t top = { 0 };
		VectorCopy(ent->SHR_currentOrigin, top);
		top[2] += 1;
		VectorCopy(ent->SHR_currentOrigin, bottom);
		bottom[2] = MIN_WORLD_COORD;
		SHR_Trace(&tr, top, ent->SHR_mins, ent->SHR_maxs, bottom, ent->s.number, MASK_NPCSOLID);
		if (!tr.allsolid && !tr.startsolid && tr.fraction < 1.0)
		{
			G_SetOrigin(ent, tr.endpos);
			SHR_LinkEntity(ent);
		}
	}
	else
	{
		G_SetOrigin(ent, ent->SHR_currentOrigin);
		SHR_LinkEntity(ent);
	}
	//set up for object thinking
	if (VectorCompare(ent->s.pos.trDelta, vec3_origin))
	{
		//not moving
		ent->s.pos.trType = TR_STATIONARY;
	}
	else
	{
		ent->s.pos.trType = TR_GRAVITY;
	}
	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
	VectorClear(ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
	if (VectorCompare(ent->s.apos.trDelta, vec3_origin))
	{
		//not moving
		ent->s.apos.trType = TR_STATIONARY;
	}
	else
	{
		ent->s.apos.trType = TR_LINEAR;
	}
	VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trTime = level.time;
	ent->nextthink = level.time + FRAMETIME;
	SHR_SET_THINK(ent, G_RunObject);
}

/*QUAKED misc_model_breakable (1 0 0) (-16 -16 -16) (16 16 16) SOLID AUTOANIMATE DEADSOLID NO_DMODEL NO_SMOKE USE_MODEL USE_NOT_BREAK PLAYER_USE NO_EXPLOSION START_OFF
SOLID - Movement is blocked by it, if not set, can still be broken by explosions and shots if it has health
AUTOANIMATE - Will cycle it's anim
DEADSOLID - Stay solid even when destroyed (in case damage model is rather large).
NO_DMODEL - Makes it NOT display a damage model when destroyed, even if one exists
USE_MODEL - When used, will toggle to it's usemodel (model + "_u1.md3")... this obviously does nothing if USE_NOT_BREAK is not checked
USE_NOT_BREAK - Using it, doesn't make it break, still can be destroyed by damage
PLAYER_USE - Player can use it with the use button
NO_EXPLOSION - By default, will explode when it dies...this is your override.
START_OFF - Will start off and will not appear until used.

"model"		arbitrary .md3 file to display
"modelscale"	"x" uniform scale
"modelscale_vec" "x y z" scale model in each axis - height, width and length - bbox will scale with it
"health"	how much health to have - default is zero (not breakable)  If you don't set the SOLID flag, but give it health, it can be shot but will not block NPCs or players from moving
"targetname" when used, dies and displays damagemodel (model + "_d1.md3"), if any (if not, removes itself)
"target" What to use when it dies
"target2" What to use when it's repaired
"target3" What to use when it's used while it's broken
"paintarget" target to fire when hit (but not destroyed)
"count"  the amount of armor/health/ammo given (default 50)
"radius"  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"NPC_targetname" - Only the NPC with this name can damage this
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
"redCrosshair" - crosshair turns red when you look at this

"gravity"	if set to 1, this will be affected by gravity
"throwtarget" if set (along with gravity), this thing, when used, will throw itself at the entity whose targetname matches this string
"mass"		if gravity is on, this determines how much damage this thing does when it hits someone.  Default is the size of the object from one corner to the other, that works very well.  Only override if this is an object whose mass should be very high or low for it's size (density)

Damage: default is none
"splashDamage" - damage to do (will make it explode on death)
"splashRadius" - radius for above damage

"team" - This cannot take damage from members of this team:
	"player"
	"neutral"
	"enemy"

"material" - default is "8 - MAT_NONE" - choose from this list:
0 = MAT_METAL		(grey metal)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL chunks)
7 = MAT_METAL2		(blue/grey metal)
8 = MAT_NONE		(no chunks-DEFAULT)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )
*/
void SP_misc_model_breakable(gentity_t * ent)
{
	char damage_model[MAX_QPATH] = { 0 };
	char chunk_model[MAX_QPATH] = { 0 };
	char use_model[MAX_QPATH] = { 0 };

#ifdef SP_GAME
	// Chris F. requested default for misc_model_breakable to be NONE...so don't arbitrarily change this.
#else
	float grav = 0;
	int forceVisible = 0;
	int redCrosshair = 0;
#endif
	G_SpawnInt("material", "8", (int*)&ent->material);
	G_SpawnFloat("radius", "1", &ent->radius); // used to scale chunk code if desired by a designer
	qboolean b_has_scale = G_SpawnVector("modelscale_vec", "0 0 0", ent->SHR_modelScale);
	if (!b_has_scale)
	{
		float temp = 0.0f;
		G_SpawnFloat("modelscale", "0", &temp);
		if (temp != 0.0f)
		{
			ent->SHR_modelScale[0] = ent->SHR_modelScale[1] = ent->SHR_modelScale[2] = temp;
			b_has_scale = qtrue;
		}
#ifndef SP_GAME
	}

	if (!ent->model)
	{
		// must have a model
		Com_Printf(S_COLOR_RED"ERROR: misc_model_breakable at %s has no md3 model specified\n", vtos(ent->s.origin));

		ent->think = G_FreeEntity;
		ent->nextthink = level.time + FRAMETIME;

		return;
	}

	const int len = strlen(ent->model) - 4;

	if (ent->model[len] != '.') //we're expecting ".md3"
	{
		// if model is not md3, do not spawn the entity
		Com_Printf(S_COLOR_RED"ERROR: misc_model_breakable at %s has no md3 path specified\n", vtos(ent->s.origin));

		ent->think = G_FreeEntity;
		ent->nextthink = level.time + FRAMETIME;

		return;
#endif
	}

	CacheChunkEffects(ent->material);
	misc_model_breakable_init(ent);

#ifdef SP_GAME
	const int len = strlen(ent->model) - 4;
	assert(ent->model[len] == '.'); //we're expecting ".md3"
#endif
	strncpy(damage_model, ent->model, sizeof damage_model);
	damage_model[len] = 0; //chop extension
	strncpy(chunk_model, damage_model, sizeof chunk_model);
	strncpy(use_model, damage_model, sizeof use_model);

	if (ent->takedamage)
	{
		//Dead/damaged model
		if (!(ent->spawnflags & 8))
		{
			//no dmodel
			strcat(damage_model, "_d1.md3");
			ent->s.modelindex2 = G_ModelIndex(damage_model);
		}

#ifdef SP_GAME
		//Chunk model
		strcat(chunk_model, "_c1.md3");
		ent->s.modelindex3 = G_ModelIndex(chunk_model);
#endif
	}

	//Use model
	if (ent->spawnflags & 32)
	{
		//has umodel
		strcat(use_model, "_u1.md3");
		ent->sound1to2 = G_ModelIndex(use_model);
	}

#ifdef SP_GAME
	if (!ent->mins[0] && !ent->mins[1] && !ent->mins[2])
	{
		VectorSet(ent->mins, -16, -16, -16);
	}
	if (!ent->maxs[0] && !ent->maxs[1] && !ent->maxs[2])
	{
		VectorSet(ent->maxs, 16, 16, 16);
	}
#else
	G_SpawnVector("mins", "-16 -16 -16", ent->r.mins);
	G_SpawnVector("maxs", "16 16 16", ent->r.maxs);
#endif

	// Scale up the tie-bomber bbox a little.
	if (ent->model && Q_stricmp("models/map_objects/ships/tie_bomber.md3", ent->model) == 0)
	{
		VectorSet(ent->SHR_mins, -80, -80, -80);
		VectorSet(ent->SHR_maxs, 80, 80, 80);
	}

	if (b_has_scale)
	{
		//scale the x axis of the bbox up.
		ent->SHR_maxs[0] *= ent->SHR_modelScale[0]; //*scaleFactor;
		ent->SHR_mins[0] *= ent->SHR_modelScale[0]; //*scaleFactor;

		//scale the y axis of the bbox up.
		ent->SHR_maxs[1] *= ent->SHR_modelScale[1]; //*scaleFactor;
		ent->SHR_mins[1] *= ent->SHR_modelScale[1]; //*scaleFactor;

		//scale the z axis of the bbox up and adjust origin accordingly
		ent->SHR_maxs[2] *= ent->SHR_modelScale[2];
		const float old_mins2 = ent->SHR_mins[2];
		ent->SHR_mins[2] *= ent->SHR_modelScale[2];
		ent->s.origin[2] += old_mins2 - ent->SHR_mins[2];
	}

	if (ent->spawnflags & 2)
	{
		ent->s.eFlags |= EF_ANIM_ALLFAST;
	}

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);
	SHR_LinkEntity(ent);

	if (ent->spawnflags & 128)
	{
		//Can be used by the player's BUTTON_USE
		ent->SHR_svFlags |= SVF_PLAYER_USABLE;
	}

	if (ent->team && ent->team[0])
	{
#ifdef SP_GAME
		ent->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, ent->team));
		if (ent->noDamageTeam == TEAM_FREE)
		{
#else
		ent->teamnodmg = (team_t)GetIDForString(TeamTable, ent->team);
		if (ent->teamnodmg == TEAM_FREE)
		{
#endif
			SHR_Error("team name %s not recognized\n", ent->team);
		}
		}

	ent->team = NULL;

	//HACK
	if (ent->model && Q_stricmp("models/map_objects/ships/x_wing_nogear.md3", ent->model) == 0)
	{
		if (ent->splashDamage > 0 && ent->splashRadius > 0)
		{
			ent->s.loopSound = G_SoundIndex("sound/vehicles/x-wing/loop.wav");
#ifdef SP_GAME
			ent->s.eFlags |= EF_LESS_ATTEN;
#endif
		}
	}
	else if (ent->model && Q_stricmp("models/map_objects/ships/tie_fighter.md3", ent->model) == 0)
	{
		//run a think
		G_EffectIndex("explosions/fighter_explosion2");
		G_SoundIndex("sound/weapons/tie_fighter/tiepass1.wav");
		G_SoundIndex("sound/weapons/tie_fighter/tie_fire.wav");
		G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav");
#ifdef SP_GAME
		RegisterItem(FindItemForWeapon(WP_TIE_FIGHTER));

		ent->s.eFlags |= EF_LESS_ATTEN;
#endif

		if (ent->splashDamage > 0 && ent->splashRadius > 0)
		{
#ifndef SP_GAME
			vec3_t color = { 0 };
#endif
			ent->s.loopSound = G_SoundIndex("sound/vehicles/tie-bomber/loop.wav");
#ifdef SP_GAME
			ent->e_UseFunc = useF_TieFighterUse;

			vec3_t color{};

			// if the "color" or "light" keys are set, setup constantLight
			constexpr qboolean light_set = qtrue; //G_SpawnFloat( "light", "100", &light );
#else
			const qboolean light_set = qtrue;
#endif

			color[0] = 1;
			color[1] = 1;
			color[2] = 1;
			if (light_set)
			{
#ifdef SP_GAME
				constexpr float light = 255;
#else
				const float light = 255;
#endif
				int r = color[0] * 255;
				if (r > 255)
				{
					r = 255;
				}
				int g = color[1] * 255;
				if (g > 255)
				{
					g = 255;
				}
				int b = color[2] * 255;
				if (b > 255)
				{
					b = 255;
				}
				int i = light / 4;
				if (i > 255)
				{
					i = 255;
				}
				ent->s.constantLight = r | g << 8 | b << 16 | i << 24;
			}
		}
	}
	else if (ent->model && Q_stricmp("models/map_objects/ships/tie_bomber.md3", ent->model) == 0)
	{
		G_EffectIndex("ships/tiebomber_bomb_falling");
		G_EffectIndex("ships/tiebomber_explosion2");
		G_EffectIndex("explosions/fighter_explosion2");
		G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav");
		SHR_SET_THINK(ent, TieBomberThink);
		ent->nextthink = level.time + FRAMETIME;
		ent->attackDebounceTime = level.time + 1000;
		// We only take damage from a heavy weapon class missiles.
		ent->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
		ent->s.loopSound = G_SoundIndex("sound/vehicles/tie-bomber/loop.wav");
#ifdef SP_GAME
		ent->s.eFlags |= EF_LESS_ATTEN;
	}

	float grav = 0;
#else
	}
#endif
	G_SpawnFloat("gravity", "0", &grav);
	if (grav)
	{
		//affected by gravity
		G_SetAngles(ent, ent->s.angles);
		G_SetOrigin(ent, ent->SHR_currentOrigin);
		G_SpawnString("throwtarget", NULL, &ent->target4); // used to throw itself at something
		misc_model_breakable_gravity_init(ent, qtrue);
	}

	// Start off.
	if (ent->spawnflags & 4096)
	{
#ifdef SP_GAME
		ent->spawnContents = ent->contents; // It Navs can temporarly turn it "on"
#endif
		ent->s.solid = 0;
		ent->SHR_contents = 0;
		ent->clipmask = 0;
		ent->SHR_svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->count = 0;
	}

#ifdef SP_GAME
	int forceVisible = 0;
#endif
	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
#ifndef SP_GAME
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(ent->s.origin, vec3_origin))
		{
			//no origin brush
			ent->r.svFlags |= SVF_BROADCAST;
		}
#endif
		//can see these through walls with force sight, so must be broadcast
		//ent->svFlags |= SVF_BROADCAST;
		ent->s.eFlags |= EF_FORCE_VISIBLE;
	}

#ifdef SP_GAME
	int redCrosshair = 0;
#endif
	G_SpawnInt("redCrosshair", "0", &redCrosshair);
	if (redCrosshair)
	{
		//can see these through walls with force sight, so must be broadcast
		ent->flags |= FL_RED_CROSSHAIR;
	}
}

#ifdef SP_GAME
//----------------------------------
//
// Breaking Glass Technology
//
//----------------------------------

// Really naughty cheating.  Put in an EVENT at some point...
extern void cgi_R_GetBModelVerts(int bmodelIndex, vec3_t * verts, vec3_t normal);
extern void CG_DoGlass(vec3_t verts[], vec3_t dmg_pt, vec3_t dmg_dir, float dmg_radius);

//-----------------------------------------------------
void funcGlassDie(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	vec3_t verts[4] = {}, normal = {};

	// if a missile is stuck to us, blow it up so we don't look dumb....we could, alternately, just let the missile drop off??
	for (auto& g_entitie : g_entities)
	{
		if (g_entitie.s.groundEntityNum == self->s.number && g_entitie.s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entitie, self, self, nullptr, nullptr, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}

	// Really naughty cheating.  Put in an EVENT at some point...
	cgi_R_GetBModelVerts(cgs.inlineDrawModel[self->s.modelindex], verts, normal);
	CG_DoGlass(verts, self->pos1, self->pos2, self->splashRadius);

	self->takedamage = qfalse; //stop chain reaction runaway loops

	G_SetEnemy(self, self->enemy);

	//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
	gi.AdjustAreaPortalState(self, qtrue);

	//So chunks don't get stuck inside me
	self->s.solid = 0;
	self->contents = 0;
	self->clipmask = 0;
	gi.linkentity(self);

	if (self->target && attacker != nullptr)
	{
		G_UseTargets(self, attacker);
	}

	G_FreeEntity(self);
}

//-----------------------------------------------------
void funcGlassUse(gentity_t * self, gentity_t * other, gentity_t * activator)
{
	vec3_t temp1 = {}, temp2 = {};

	// For now, we just break on use
	G_ActivateBehavior(self, BSET_USE);

	VectorAdd(self->mins, self->maxs, temp1);
	VectorScale(temp1, 0.5f, temp1);

	VectorAdd(other->mins, other->maxs, temp2);
	VectorScale(temp2, 0.5f, temp2);

	VectorSubtract(temp1, temp2, self->pos2);
	VectorCopy(temp1, self->pos1);

	VectorNormalize(self->pos2);
	VectorScale(self->pos2, 390, self->pos2);

	self->splashRadius = 40; // ?? some random number, maybe it's ok?

	funcGlassDie(self, other, activator, self->health, MOD_UNKNOWN);
}

//-----------------------------------------------------
/*QUAKED func_glass (0 .8 .5) ? INVINCIBLE
When destroyed, fires it's target, breaks into glass chunks and plays glass noise
For now, instantly breaks on impact

INVINCIBLE - can only be broken by being used

"targetname" entities with matching target will fire it
"target"	all entities with a matching targetname will be used when this is destroyed
"health"	default is 1
*/
//-----------------------------------------------------
void SP_func_glass(gentity_t * self)
{
	if (!(self->spawnflags & 1))
	{
		if (!self->health)
		{
			self->health = 1;
		}
	}

	if (self->health)
	{
		self->takedamage = qtrue;
	}

	self->e_UseFunc = useF_funcGlassUse;
	self->e_DieFunc = dieF_funcGlassDie;

	VectorCopy(self->s.origin, self->pos1);

	gi.SetBrushModel(self, self->model);
	self->svFlags |= SVF_GLASS_BRUSH | SVF_BBRUSH;
	self->material = MAT_GLASS;

	self->s.eType = ET_MOVER;

	self->s.pos.trType = TR_STATIONARY;
	VectorCopy(self->pos1, self->s.pos.trBase);

	G_SoundIndex("sound/effects/glassbreak1.wav");
	G_EffectIndex("misc/glass_impact");

	gi.linkentity(self);
}

qboolean G_EntIsBreakable(const int entityNum, const gentity_t * breaker)
{
#else
qboolean G_EntIsBreakable(const int entityNum)
{
#endif
	//breakable brush/model that can actually be broken
	if (entityNum < 0 || entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	const gentity_t* ent = &g_entities[entityNum];
	if (!ent->takedamage)
	{
		return qfalse;
#ifdef SP_GAME
	}

	if (ent->NPC_targetname)
	{
		//only a specific entity can break this!
		if (!breaker
			|| !breaker->targetname
			|| Q_stricmp(ent->NPC_targetname, breaker->targetname) != 0)
		{
			//I'm not the one who can break it
			return qfalse;
		}
#endif
	}

	if (ent->SHR_svFlags & SVF_GLASS_BRUSH)
	{
		return qtrue;
	}
	if (ent->SHR_svFlags & SVF_BBRUSH)
	{
#ifndef SP_GAME
		return qtrue;
	}
	if (!Q_stricmp("func_breakable", ent->classname))
	{
#endif
		return qtrue;
	}
	if (!Q_stricmp("misc_model_breakable", ent->classname))
	{
		return qtrue;
	}
	if (!Q_stricmp("misc_maglock", ent->classname))
	{
		return qtrue;
	}

	return qfalse;
}