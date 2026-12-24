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

#include "game/g_npcshared.h"

#ifndef SP_GAME // file-level declarations of the MP versions below
#define TURN_ON					0x00000000
void Droideka_ShieldOn(gentity_t* self);
void Droideka_ShieldOff(gentity_t* self);
#define TURN_OFF				0x00000100
#endif

#ifndef SP_GAME // MP-only helpers used by the MP versions below
qboolean Droideka_IsNPC(const gentity_t* ent)
{
	if (!ent || !ent->client || !ent->NPC)
	{
		return qfalse;
	}
	return ent->client->NPC_class == CLASS_DROIDEKA && ent->s.weapon == WP_DROIDEKA && ent->s.number >= MAX_CLIENTS
		? qtrue
		: qfalse;
}

void Droideka_ShieldUpdate(void)
{
	gentity_t* self = NPCS.NPC;

	if (!self || !self->client || !NPCS.NPCInfo)
	{
		return;
	}

	// Turn shield off if NPC is dead
	if (self->health <= 0)
	{
		Droideka_ShieldOff(self);
		return;
	}

	// Turn shield off if ShieldsUp timer is done
	if (self->flags & FL_SHIELDED && TIMER_Done(self, "ShieldsUp"))
	{
		Droideka_ShieldOff(self);
		TIMER_Set(self, "ShieldsDown", 2500); // 2.5 second cooldown
		return;
	}

	// Turn shield OFF if shield health is 0
	if (self->flags & FL_SHIELDED && self->client->ps.stats[STAT_ARMOR] <= 0)
	{
		Droideka_ShieldOff(self);
		TIMER_Set(self, "ShieldsDown", 2500); // 2.5 second cooldown
		return;
	}

	// Turn shield on at full health once ShieldsDown timer is done
	if (!(self->flags & FL_SHIELDED) && TIMER_Done(self, "ShieldsDown")
		&& level.time - NPCS.NPCInfo->enemyLastSeenTime < 1000)
	{
		self->client->ps.stats[STAT_ARMOR] = 100;
		Droideka_ShieldOn(self);
		TIMER_Set(self, "ShieldsUp", Q_irand(6000, 8000)); // Shield stays up for 6-8 seconds

		// Update shader value
		self->s.customRGBA[0] =
			self->s.customRGBA[1] =
			self->s.customRGBA[2] =
			self->s.customRGBA[3] = self->client->ps.stats[STAT_ARMOR];
	}
}

void Droideka_ShieldOn(gentity_t* self)
{
	if (!self || !self->client)
	{
		return;
	}
	if (!(self->flags & FL_SHIELDED) && TIMER_Done(self, "ShieldsDown"))
	{
		self->flags |= FL_SHIELDED;
		self->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE;
		NPC_SetSurfaceOnOff(self, "force_shield", TURN_ON);
	}
}

void Droideka_ShieldOff(gentity_t* self)
{
	if (!self || !self->client)
	{
		return;
	}
	if (self->flags & FL_SHIELDED)
	{
		self->flags &= ~FL_SHIELDED;
		self->client->ps.powerups[PW_GALAK_SHIELD] = 0;
		NPC_SetSurfaceOnOff(self, "force_shield", TURN_OFF);
	}
}
#endif

#ifndef SP_GAME // file-level declarations of the MP versions below

#endif

#define ASSASSIN_SHIELD_SIZE 75
#define TURN_ON 0x00000000
#define TURN_OFF 0x00000100

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
static bool BubbleShield_IsOn(void)
{
	return NPCS.NPC->flags & FL_SHIELDED;
}
#else // MP keeps its own version of this function
static qboolean BubbleShield_IsOn(const gentity_t* self)
{
	return self->flags & FL_SHIELDED;
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
void BubbleShield_TurnOn(void)
{
	if (!BubbleShield_IsOn() && !NPCS.NPC->client->ps.powerups[PW_STUNNED] && TIMER_Done(NPCS.NPC, "ShieldsDown"))
	{
		NPCS.NPC->flags |= FL_SHIELDED;
		NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE;
		SHR_SetSurfaceOnOff(NPCS.NPC, "force_shield", TURN_ON);
	}
}
#else // MP keeps its own version of this function
static void BubbleShield_TurnOn(gentity_t* self)
{
	if (!BubbleShield_IsOn(self))
	{
		self->flags |= FL_SHIELDED;
		self->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE; // (2026-12-23) his own: this was the NPC thinking at the time
		NPC_SetSurfaceOnOff(self, "force_shield", TURN_ON);
	}
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
static void BubbleShield_TurnOff(void)
{
	if (BubbleShield_IsOn())
	{
		NPCS.NPC->flags &= ~FL_SHIELDED;
		NPCS.NPC->client->ps.powerups[PW_GALAK_SHIELD] = 0;
		SHR_SetSurfaceOnOff(NPCS.NPC, "force_shield", TURN_OFF);
	}
}
#else // MP keeps its own version of this function
void BubbleShield_TurnOff(gentity_t* self)
{
	if (BubbleShield_IsOn(self))
	{
		self->flags &= ~FL_SHIELDED;
		self->client->ps.powerups[PW_GALAK_SHIELD] = 0; // (2026-12-23) his own: this was the NPC thinking at the time
		NPC_SetSurfaceOnOff(self, "force_shield", TURN_OFF);
	}
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Push A Particular Ent
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
static void BubbleShield_PushEnt(gentity_t* pushed, vec3_t smack_dir)
{
	G_Damage(pushed, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->SHR_currentOrigin, (SHR_SPSKILL + 1) * Q_irand(5, 10), DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);
	G_Throw(pushed, smack_dir, 10);

	// Make Em Electric
	//------------------
	pushed->s.powerups |= 1 << PW_SHOCKED;
	if (pushed->client)
	{
		pushed->client->ps.powerups[PW_SHOCKED] = level.time + 1000;
	}
}
#else // MP keeps its own version of this function
static void BubbleShield_PushEnt(gentity_t* pushed, vec3_t smack_dir)
{
	G_Damage(pushed, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->r.currentOrigin,
		(g_npcspskill.integer + 1) * Q_irand(5, 10), DAMAGE_NO_KNOCKBACK, MOD_ELECTROCUTE);
	G_Throw(pushed, smack_dir, 10);

	// Make Em Electric
	//------------------
	if (pushed->client)
	{
		pushed->client->ps.electrifyTime = level.time + 1000;
	}
}
#endif

extern void G_BlastDown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength);
#ifdef SP_GAME // SP only: the MP game has no version of this
static void deka_bubble_shield_push_ent(gentity_t* pushed, vec3_t smack_dir)
{
	G_Damage(pushed, NPCS.NPC, NPCS.NPC, smack_dir, NPCS.NPC->SHR_currentOrigin, Q_irand(10, 20), DAMAGE_EXTRA_KNOCKBACK, MOD_ELECTROCUTE);
	G_BlastDown(pushed, NPCS.NPC, smack_dir, 50);

	// Make Em Electric
	//------------------
	pushed->s.powerups |= 1 << PW_SHOCKED;
	if (pushed->client)
	{
		pushed->client->ps.powerups[PW_SHOCKED] = level.time + 3000;
	}
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Go Through All The Ents Within The Radius Of The Shield And Push Them
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
static void BubbleShield_PushRadiusEnts(void)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = ASSASSIN_SHIELD_SIZE;
	vec3_t mins{}, maxs{};

	for (int i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->SHR_currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->SHR_currentOrigin[i] + radius;
	}

	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);
	for (int ent_index = 0; ent_index < num_ents; ent_index++)
	{
		vec3_t smack_dir = { 0 };
		// Only Clients
		//--------------
		if (!radius_ents[ent_index] || !radius_ents[ent_index]->client)
		{
			continue;
		}

		// Don't Push Away Other Assassin Droids
		//---------------------------------------
		if (radius_ents[ent_index]->client->NPC_class == NPCS.NPC->client->NPC_class)
		{
			continue;
		}

		// Should Have Already Pushed The Enemy If He Touched Us
		//-------------------------------------------------------
		if (NPCS.NPC->enemy && NPCS.NPCInfo->touchedByPlayer == NPCS.NPC->enemy && radius_ents[ent_index] == NPCS.NPC->enemy)
		{
			continue;
		}

		// Do The Vector Distance Test
		//-----------------------------
		VectorSubtract(radius_ents[ent_index]->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, smack_dir);
		const float smack_dist = VectorNormalize(smack_dir);
		if (smack_dist < radius)
		{
			BubbleShield_PushEnt(radius_ents[ent_index], smack_dir);
		}
	}
}
#else // MP keeps its own version of this function
static void BubbleShield_PushRadiusEnts(void)
{
	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int entity_list[MAX_GENTITIES];

	const float radius = ASSASSIN_SHIELD_SIZE;
	vec3_t mins = { 0, 0, 0 }, maxs = { 0, 0, 0 };

	// Compute bounding box around NPC
	for (int i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->r.currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->r.currentOrigin[i] + radius;
	}

	// Query entities inside bounding box
	const int num_ents = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

	for (int i = 0; i < num_ents; i++)
	{
		const int entNum = entity_list[i];

		// Validate index
		if (entNum < 0 || entNum >= MAX_GENTITIES)
		{
			continue;
		}

		gentity_t* radius_ent = &g_entities[entNum];

		// Only clients
		if (!radius_ent || !radius_ent->client)
		{
			continue;
		}

		// Do not push other Assassin Droids
		if (radius_ent->client->NPC_class == NPCS.NPC->client->NPC_class)
		{
			continue;
		}

		// Enemy already pushed by touch logic
		if (NPCS.NPC->enemy &&
			NPCS.NPCInfo->touchedByPlayer == NPCS.NPC->enemy &&
			radius_ent == NPCS.NPC->enemy)
		{
			continue;
		}

		// Compute direction from NPC to entity
		vec3_t smack_dir = { 0 };
		VectorSubtract(radius_ent->r.currentOrigin, NPCS.NPC->r.currentOrigin, smack_dir);

		const float smackDist = VectorNormalize(smack_dir);

		// Inside radius → push entity
		if (smackDist < radius)
		{
			BubbleShield_PushEnt(radius_ent, smack_dir);
		}
	}
}
#endif

#ifdef SP_GAME // SP only: the MP game has no version of this
static void deka_bubble_shield_push_radius_ents(void)
{
	gentity_t* radius_ents[128] = { NULL };
	const float radius = ASSASSIN_SHIELD_SIZE;
	vec3_t mins{}, maxs{};

	for (int i = 0; i < 3; i++)
	{
		mins[i] = NPCS.NPC->SHR_currentOrigin[i] - radius;
		maxs[i] = NPCS.NPC->SHR_currentOrigin[i] + radius;
	}

	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);
	for (int ent_index = 0; ent_index < num_ents; ent_index++)
	{
		vec3_t smack_dir = { 0 };
		// Only Clients
		//--------------
		if (!radius_ents[ent_index] || !radius_ents[ent_index]->client)
		{
			continue;
		}

		// Don't Push Away Other Assassin Droids
		//---------------------------------------
		if (radius_ents[ent_index]->client->NPC_class == NPCS.NPC->client->NPC_class)
		{
			continue;
		}

		// Should Have Already Pushed The Enemy If He Touched Us
		//-------------------------------------------------------
		if (NPCS.NPC->enemy && NPCS.NPCInfo->touchedByPlayer == NPCS.NPC->enemy && radius_ents[ent_index] == NPCS.NPC->enemy)
		{
			continue;
		}

		// Do The Vector Distance Test
		//-----------------------------
		VectorSubtract(radius_ents[ent_index]->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, smack_dir);
		const float smack_dist = VectorNormalize(smack_dir);
		if (smack_dist < radius)
		{
			deka_bubble_shield_push_ent(radius_ents[ent_index], smack_dir);
		}
	}
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
void bubble_shield_update(void)
{
	// Turn shield off if NPC is dead
	if (NPCS.NPC->health <= 0)
	{
		BubbleShield_TurnOff();
		return;
	}

	// Turn shield off if NPC is stunned
	if (NPCS.NPC->client->ps.powerups[PW_STUNNED])
	{
		BubbleShield_TurnOff();
		return;
	}

	// Turn shield off if ShieldsUp timer is done
	if (BubbleShield_IsOn() && TIMER_Done(NPCS.NPC, "ShieldsUp"))
	{
		BubbleShield_TurnOff();
		TIMER_Set(NPCS.NPC, "ShieldsDown", 2000); // 2 second cooldown
		return;
	}

	// Turn shield OFF if shield health is 0
	if (BubbleShield_IsOn() && NPCS.NPC->client->ps.stats[STAT_ARMOR] <= 0)
	{
		BubbleShield_TurnOff();
		TIMER_Set(NPCS.NPC, "ShieldsDown", 2000); // 2 second cooldown
		return;
	}

	// Turn shield on at full health once ShieldsDown timer is done
	if (!BubbleShield_IsOn() && TIMER_Done(NPCS.NPC, "ShieldsDown") && (level.time - NPCS.NPCInfo->enemyLastSeenTime < 1000))
	{
		NPCS.NPC->client->ps.stats[STAT_ARMOR] = 100;
		BubbleShield_TurnOn();
		TIMER_Set(NPCS.NPC, "ShieldsUp", Q_irand(3000, 5000)); // Shield stays up for 3-5 seconds

		// Update shader value
		NPCS.NPC->client->renderInfo.customRGBA[0] =
			NPCS.NPC->client->renderInfo.customRGBA[1] =
			NPCS.NPC->client->renderInfo.customRGBA[2] =
			NPCS.NPC->client->renderInfo.customRGBA[3] = NPCS.NPC->client->ps.stats[STAT_ARMOR];

		// If Touched By An Enemy, ALWAYS Shove Them
			//-------------------------------------------
		if (NPCS.NPC->enemy && NPCS.NPCInfo->touchedByPlayer == NPCS.NPC->enemy)
		{
			vec3_t dir = { 0 };
			VectorSubtract(NPCS.NPC->enemy->SHR_currentOrigin, NPCS.NPC->SHR_currentOrigin, dir);
			VectorNormalize(dir);
			BubbleShield_PushEnt(NPCS.NPC->enemy, dir);
		}

		// Push Anybody Else Near
		//------------------------
		BubbleShield_PushRadiusEnts();
	}
}
#else // MP keeps its own version of this function
void bubble_shield_update(void)
{
	// (2026-12-23) the cycle of MD9's SP (above): up 3-5 seconds with 100 armor when he sees his enemy, then 2 seconds down
	gentity_t* self = NPCS.NPC;

	// Turn shield off if NPC is dead
	if (self->health <= 0)
	{
		BubbleShield_TurnOff(self);
		return;
	}

	// Turn shield off if NPC is stunned (SP's PW_STUNNED: here the DEMP2's stun)
	if (!TIMER_Done(self, "DEMP2_StunTime"))
	{
		BubbleShield_TurnOff(self);
		return;
	}

	// Turn shield off if ShieldsUp timer is done, or if shield health is 0
	if (BubbleShield_IsOn(self) && (TIMER_Done(self, "ShieldsUp") || self->client->ps.stats[STAT_ARMOR] <= 0))
	{
		BubbleShield_TurnOff(self);
		TIMER_Set(self, "ShieldsDown", 2000); // 2 second cooldown
		return;
	}

	// Turn shield on at full health once ShieldsDown timer is done
	if (!BubbleShield_IsOn(self) && TIMER_Done(self, "ShieldsDown") && level.time - NPCS.NPCInfo->enemyLastSeenTime < 1000)
	{
		self->client->ps.stats[STAT_ARMOR] = 100;
		BubbleShield_TurnOn(self);
		TIMER_Set(self, "ShieldsUp", Q_irand(3000, 5000)); // Shield stays up for 3-5 seconds

		// Update shader value
		self->s.customRGBA[0] =
			self->s.customRGBA[1] =
			self->s.customRGBA[2] =
			self->s.customRGBA[3] = self->client->ps.stats[STAT_ARMOR];

		// If Touched By An Enemy, ALWAYS Shove Them
		if (self->enemy && NPCS.NPCInfo->touchedByPlayer == self->enemy)
		{
			vec3_t dir = { 0 };
			VectorSubtract(self->enemy->r.currentOrigin, self->r.currentOrigin, dir);
			VectorNormalize(dir);
			BubbleShield_PushEnt(self->enemy, dir);
		}

		// Push Anybody Else Near
		BubbleShield_PushRadiusEnts();
	}
}
#endif

//extern cvar_t* g_allowgunnerbash;
//extern cvar_t* g_SerenityJediEngineMode;
#ifdef SP_GAME // SP only: the MP game has no version of this
void deka_bubble_shield_update(void)
{
	// Turn shield off if NPC is dead
	if (NPCS.NPC->health <= 0)
	{
		BubbleShield_TurnOff();
		return;
	}

	// Turn shield off if NPC is stunned
	if (NPCS.NPC->client->ps.powerups[PW_STUNNED])
	{
		BubbleShield_TurnOff();
		return;
	}

	// Turn shield off if ShieldsUp timer is done
	if (BubbleShield_IsOn() && TIMER_Done(NPCS.NPC, "ShieldsUp"))
	{
		BubbleShield_TurnOff();
		TIMER_Set(NPCS.NPC, "ShieldsDown", 2500); // 2.5 second cooldown
		return;
	}

	// Turn shield OFF if shield health is 0
	if (BubbleShield_IsOn() && NPCS.NPC->client->ps.stats[STAT_ARMOR] <= 0)
	{
		BubbleShield_TurnOff();
		TIMER_Set(NPCS.NPC, "ShieldsDown", 2500); // 2.5 second cooldown
		return;
	}

	// Turn shield on at full health once ShieldsDown timer is done
	if (!BubbleShield_IsOn() && TIMER_Done(NPCS.NPC, "ShieldsDown") && (level.time - NPCS.NPCInfo->enemyLastSeenTime < 1000))
	{
		NPCS.NPC->client->ps.stats[STAT_ARMOR] = 100;
		BubbleShield_TurnOn();
		TIMER_Set(NPCS.NPC, "ShieldsUp", Q_irand(6000, 8000)); // Shield stays up for 6-8 seconds

		// Update shader value
		NPCS.NPC->client->renderInfo.customRGBA[0] =
			NPCS.NPC->client->renderInfo.customRGBA[1] =
			NPCS.NPC->client->renderInfo.customRGBA[2] =
			NPCS.NPC->client->renderInfo.customRGBA[3] = NPCS.NPC->client->ps.stats[STAT_ARMOR];
	}
}
#endif