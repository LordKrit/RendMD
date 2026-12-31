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

// NPC_combat for both games. SP's version is built on C++ classes that the MP game rewrote in C, so this file
// still holds both complete versions; was code/game/NPC_combat.cpp and codemp/game/NPC_combat.c.

#include "game/g_npcshared.h"

//NPC_combat.cpp

#include "game/b_local.h"
#include "game/g_nav.h"
#ifdef SP_GAME
#include "game/g_navigator.h"
#include "game/wp_saber.h"
#include "game/g_functions.h"
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <map>
#include "game/ai.h"
#include "game/anims.h"
#include "game/bg_public.h"
#include "game/bstate.h"
#include "game/b_public.h"
#include "game/ghoul2_shared.h"
#include "game/g_local.h"
#include "game/g_public.h"
#include "game/g_shared.h"
#include "game/teams.h"
#include "game/weapons.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_color.h>
#include <qcommon/q_math.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>
#else
#include "game/NPC_steer.h"
#include "game/bg_public.h"
#include "game/g_public.h"
#endif
extern void NPC_Jedi_RateNewEnemy(const gentity_t* self, const gentity_t* enemy);
#ifndef SP_GAME
extern int NAV_FindClosestWaypointForPoint2(vec3_t point);
#endif

void G_ClearEnemy(gentity_t* self)
{
#ifdef SP_GAME
	if (!self)
	{
		return;
	}
#endif

	// Update/look target logic first
	NPC_CheckLookTarget(self);

	if (self->enemy)
	{
#ifdef SP_GAME
		// If the enemy is still valid AND this NPC is locked onto them, do not clear
		if (G_ValidEnemy(self, self->enemy) &&
			(self->svFlags & SVF_LOCKEDENEMY))
		{
#else
		//don't lose locked enemies
		// (self may be a player or a ship, no NPC: a player shot by an AI ship of the space maps, ai_fighter.c)
		if (self->NPC && G_ValidEnemy(self, self->enemy) && self->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
		{
#endif
			return;
		}

		// Clear lookTarget if it was pointing at the enemy
		if (self->client &&
			self->client->renderInfo.lookTarget == self->enemy->s.number)
		{
			NPC_ClearLookTarget(self);
		}

		// If the enemy was also the goalEntity, clear that too
		if (self->NPC && self->enemy == self->NPC->goalEntity)
		{
			self->NPC->goalEntity = NULL;
		}

		// (FIXME in original: could store lastEnemy here)
		}

	// Finally clear the enemy pointer
	self->enemy = NULL;
	}

#ifdef SP_GAME
constexpr auto ANGER_ALERT_RADIUS = 512;
constexpr auto ANGER_ALERT_SOUND_RADIUS = 256;
#else
/*
-------------------------
NPC_AngerAlert
-------------------------
*/

#define	ANGER_ALERT_RADIUS			512
#define	ANGER_ALERT_SOUND_RADIUS	256
#endif

// Alert nearby allies when this NPC becomes angry.
// Behaviour preserved; only safety and structure improved.
void G_AngerAlert(const gentity_t * self)
{
	// SAFETY FIX: self may be NULL in edge cases (bad spawns, scripts)
	if (!self)
	{
		return;
	}

	// NPCs flagged as NO_GROUPS never alert others
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_GROUPS))
	{
		// I'm not a team playa...
		return;
	}

	// Interrogating NPCs do not alert others yet
	if (!TIMER_Done(self, "interrogating"))
	{
		// I'm interrogating, don't wake everyone else up yet...
		return;
	}

#ifdef SP_GAME
	// Only alert if we actually have an enemy
	if (!self->enemy)
	{
		// I'm interrogating, don't wake everyone else up yet...
		return;
	}
#endif

	// Broadcast alert to nearby allies
	G_AlertTeam(self, self->enemy, ANGER_ALERT_RADIUS, ANGER_ALERT_SOUND_RADIUS);
}

/*
-------------------------
G_TeamEnemy
-------------------------
*/

qboolean G_TeamEnemy(const gentity_t * self)
{
#ifdef SP_GAME
	if (!self || !self->client)
	{
		return qfalse;
	}

	// TEAM_FREE never has teammates
	if (self->client->playerTeam == TEAM_FREE)
	{
#else
	// SAFETY FIX: self may be NULL in edge cases (bad spawns, scripts)
	if (self == NULL)
	{
		return qfalse;
	}

	// Must have a client and must not be NPCTEAM_FREE
	if (self->client == NULL || self->client->playerTeam == NPCTEAM_FREE)
	{
#endif
		return qfalse;
	}

	// NPCs flagged as NO_GROUPS never consider teammates
	if (self->NPC && (self->NPC->scriptFlags & SCF_NO_GROUPS))
	{
		// I'm not a team playa...
		return qfalse;
	}

#ifdef SP_GAME
	// Scan all entities for teammates who already have an enemy
	for (int i = 1; i < MAX_GENTITIES; i++)
	{
#else
	// Iterate through all entities
	for (int i = 1; i < level.num_entities; i++)
	{
#endif
		const gentity_t* ent = &g_entities[i];

#ifdef SP_GAME
		if (!ent || ent == self)
		{
			continue;
		}

		if (!ent->inuse || ent->health <= 0)
		{
#else
		if (ent == self)
		{
			continue;
		}

		if (ent->health <= 0)
		{
#endif
			continue;
		}

		if (!ent->client)
		{
			continue;
		}

		// Must be on the same team
		if (ent->client->playerTeam != self->client->playerTeam)
		{
			continue;
		}

		// Teammate has an enemy?
		if (ent->enemy)
		{
#ifdef SP_GAME
			const gentity_t* eEnemy = ent->enemy;

			// If the enemy is not on our team, then our team has an enemy
			if (!eEnemy->client ||
				eEnemy->client->playerTeam != self->client->playerTeam)
			{
#else
			// Enemy must have a client and must NOT be on our team
			if (ent->enemy->client == NULL ||
				ent->enemy->client->playerTeam != self->client->playerTeam)
			{
#endif
				// Teammate is fighting someone not on our team
				return qtrue;
			}
			}
		}

	return qfalse;
		}

static qboolean G_CheckSaberAllyAttackDelay(const gentity_t * self, const gentity_t * enemy)
{
	//sets a delay for attacking non-saber attackers when we're a saber user
	//assisting our human ally.
	if (!self || !self->enemy)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (self->NPC
		&& self->client->leader == player
		&& self->enemy
		&& self->enemy->s.weapon != WP_SABER
		&& self->s.weapon == WP_SABER)
	{
#else
	if (self->NPC
		&& self->client->leader
		&& self->client->leader->client
		&& self->client->leader->client->ps.clientNum < MAX_CLIENTS
		&& self->enemy
		&& self->enemy->s.weapon != WP_SABER
		&& self->s.weapon == WP_SABER)
	{
#endif
		//assisting the player and I'm using a saber and my enemy is not
		TIMER_Set(self, "allyJediDelay", -level.time);
#ifndef SP_GAME
		if (G_IsForceProjection(self))
		{
			return qtrue; // a Force Projection copy (w_force.c): it lives a few seconds and is there to fight at once
		}
#endif
		//use the distance to the enemy to determine how long to delay
		const float distance = Distance(enemy->SHR_currentOrigin, self->SHR_currentOrigin);
		if (distance < 256)
		{
			return qtrue;
		}
		int delay = 0;
		if (distance > 2048)
		{
			//the farther they are, the shorter the delay
			delay = 5000 - floor(distance); //(6-g_spskill->integer));
			if (delay < 500)
			{
				delay = 500;
			}
		}
		else
		{
			//the close they are, the shorter the delay
			delay = floor(distance * 4); //(6-g_spskill->integer));
			if (delay > 5000)
			{
				delay = 5000;
			}
		}
		TIMER_Set(self, "allyJediDelay", delay);

		return qtrue;
	}
	return qfalse;
	}

static void G_AttackDelay(const gentity_t * self, const gentity_t * enemy)
{
	if (enemy && self->client && self->NPC)
	{
		//delay their attack based on how far away they're facing from enemy
		vec3_t fwd = { 0 }, dir = { 0 };

		VectorSubtract(self->client->renderInfo.eyePoint, enemy->SHR_currentOrigin, dir); //purposely backwards
		VectorNormalize(dir);
		AngleVectors(self->client->renderInfo.eyeAngles, fwd, NULL, NULL);

#ifdef SP_GAME
		int att_delay = (4 - G_DynSkill(g_spskill->integer)) * 500; //initial: from 1000ms delay on hard to 2000ms delay on easy
#else
		int att_delay = (4 - g_npcspskill.integer) * 500; //initial: from 1000ms delay on hard to 2000ms delay on easy
#endif
		if (self->client->playerTeam == SHR_TEAM_PLAYER)
		{
			//invert
			att_delay = 2000 - att_delay;
		}
		att_delay += floor((DotProduct(fwd, dir) + 1.0f) * 2000.0f); //add up to 4000ms delay if they're facing away

		//FIXME: should distance matter, too?

		//Now modify the delay based on NPC_class, weapon, and team
		//NOTE: attDelay should be somewhere between 1000 to 6000 milliseconds
		switch (self->client->NPC_class)
		{
		case CLASS_IMPERIAL: //they give orders and hang back
			att_delay += Q_irand(500, 1500);
			break;
#ifdef SP_GAME
		case CLASS_CLONETROOPER:
		case CLASS_SBD:
		case CLASS_BATTLEDROID:
#endif
		case CLASS_STORMTROOPER: //stormtroopers shoot sooner
#ifndef SP_GAME
		case CLASS_STORMCOMMANDO: //stormtroopers shoot sooner
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(0, 1000);
			}
			break;
		case CLASS_CLONETROOPER: //stormtroopers shoot sooner
#endif
			if (self->NPC->rank >= RANK_LT)
			{
				//officers shoot even sooner
				att_delay -= Q_irand(500, 1500);
			}
			else
			{
				//normal stormtroopers don't have as fast reflexes as officers
				att_delay -= Q_irand(0, 1000);
			}
			break;
		case CLASS_SWAMPTROOPER: //shoot very quickly?  What about guys in water?
			att_delay -= Q_irand(1000, 2000);
			break;
		case CLASS_IMPWORKER: //they panic, don't fire right away
			att_delay += Q_irand(1000, 2500);
			break;
		case CLASS_TRANDOSHAN:
			att_delay -= Q_irand(500, 1500);
			break;
		case CLASS_JAN:
#ifndef SP_GAME
		case CLASS_SBD:
		case CLASS_DROIDEKA:
#endif
		case CLASS_LANDO:
		case CLASS_PRISONER:
		case CLASS_REBEL:
#ifndef SP_GAME
		case CLASS_WOOKIE:
#endif
			att_delay -= Q_irand(500, 1500);
			break;
		case CLASS_GALAKMECH:
		case CLASS_ATST:
			att_delay -= Q_irand(1000, 2000);
			break;
		case CLASS_REELO:
		case CLASS_UGNAUGHT:
		case CLASS_JAWA:
			return;
		case CLASS_MINEMONSTER:
		case CLASS_MURJJ:
			return;
		case CLASS_INTERROGATOR:
		case CLASS_PROBE:
		case CLASS_MARK1:
		case CLASS_MARK2:
		case CLASS_SENTRY:
			return;
		case CLASS_REMOTE:
		case CLASS_SEEKER:
			return;
		default:
			break;
		}

		switch (self->s.weapon)
		{
		case WP_NONE:
		case WP_SABER:
			return;
		case WP_BRYAR_PISTOL:
#ifdef SP_GAME
		case WP_SBD_BLASTER:
		case WP_JAWA:
#else
			break;
		case WP_DROIDEKA: // as SP (NPC_combat.cpp)
			att_delay += self->NPC->scriptFlags & SCF_ALT_FIRE ? Q_irand(250, 500) : -Q_irand(250, 500);
#endif
			break;
		case WP_BLASTER:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_BOWCASTER:
			att_delay += Q_irand(0, 500);
			break;
		case WP_REPEATER:
			if (!(self->NPC->scriptFlags & SCF_ALT_FIRE))
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			break;
		case WP_FLECHETTE:
			att_delay += Q_irand(500, 1500);
			break;
		case WP_ROCKET_LAUNCHER:
			att_delay += Q_irand(500, 1500);
			break;
		case WP_CONCUSSION:
#ifdef SP_GAME
			att_delay += Q_irand(500, 1500);
			break;
		case WP_BLASTER_PISTOL: // apparently some enemy only version of the blaster
#endif
			att_delay += Q_irand(500, 1500);
			break;
			//		case WP_BLASTER_PISTOL:	// apparently some enemy only version of the blaster
			//			attDelay -= Q_irand( 500, 1500 );
			//			break;
			//rwwFIXMEFIXME: Have this weapon for NPCs?
		case WP_DISRUPTOR: //sniper's don't delay?
			return;
		case WP_THERMAL: //grenade-throwing has a built-in delay
			return;
		case WP_MELEE: // Any ol' melee attack
			return;
		case WP_EMPLACED_GUN:
#ifdef SP_GAME
			return;
		case WP_TURRET: // turret guns
			return;
		case WP_BOT_LASER: // Probe droid	- Laser blast
#endif
			return;
			// (DH 2026-11-03: SP NPC_combat.cpp G_AttackDelay for the weapons MP had no case for)
		case WP_NOGHRI_STICK:
			att_delay += Q_irand(0, 500);
			break;
#ifdef SP_GAME
		case WP_BATTLEDROID:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_THEFIRSTORDER:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_CLONECARBINE:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_REBELBLASTER:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_CLONERIFLE:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_CLONECOMMANDO:
		case WP_WRIST_BLASTER:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;

		case WP_Z6_ROTARY_CANNON:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;

		case WP_REBELRIFLE:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;

		case WP_BOBA:
#else
		case WP_Z6_ROTARY_CANNON:
		case WP_BATTLEDROID:
		case WP_THEFIRSTORDER:
		case WP_CLONECARBINE:
		case WP_REBELBLASTER:
		case WP_CLONERIFLE:
		case WP_CLONECOMMANDO:
		case WP_REBELRIFLE:
		case WP_BOBA:
		case WP_JANGO:
#endif
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_CLONEPISTOL:
#ifdef SP_GAME
		case WP_DUAL_CLONEPISTOL:
		case WP_DUAL_PISTOL:
			att_delay -= Q_irand(500, 1500);
			break;
#endif

		case WP_REY:
			att_delay -= Q_irand(500, 1500);
			break;

#ifdef SP_GAME
		case WP_JANGO:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(0, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(0, 500);
			}
			break;
		case WP_DROIDEKA:
			if (self->NPC->scriptFlags & SCF_ALT_FIRE)
			{
				//rapid-fire blasters
				att_delay += Q_irand(250, 500);
			}
			else
			{
				//regular blaster
				att_delay -= Q_irand(250, 500);
			}
			break;
#else
		case WP_TURRET: // turret guns
			return;
#endif
		default:;
		}

		if (self->client->playerTeam == SHR_TEAM_PLAYER)
		{
			//clamp it
			if (att_delay > 2000)
			{
				att_delay = 2000;
			}
		}

		//don't shoot right away
#ifdef SP_GAME
		if (att_delay > 4000 + (2 - G_DynSkill(g_spskill->integer)) * 3000)
		{
			att_delay = 4000 + (2 - G_DynSkill(g_spskill->integer)) * 3000;
#else
		if (att_delay > 4000 + (2 - g_npcspskill.integer) * 3000)
		{
			att_delay = 4000 + (2 - g_npcspskill.integer) * 3000;
#endif
		}
		TIMER_Set(self, "attackDelay", att_delay); //Q_irand( 1500, 4500 ) );
		//don't move right away either
		if (att_delay > 4000)
		{
			att_delay = 4000 - Q_irand(500, 1500);
		}
		else
		{
			att_delay -= Q_irand(500, 1500);
		}

		TIMER_Set(self, "roamTime", att_delay); //was Q_irand( 1000, 3500 );
		}
	}

#ifndef SP_GAME
static void G_ForceSaberOn(gentity_t * ent)
{
	if (ent->client->ps.saberInFlight)
	{
		//alright, can't turn it on now in any case, so forget it.
		return;
	}

	if (!ent->client->ps.saberHolstered)
	{
		//it's already on!
		return;
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		//This probably should never happen. But if it does we'll just return without complaining.
		return;
	}

	//Well then, turn it on.
	ent->client->ps.saberHolstered = 0;

	if (ent->client->saber[0].soundOn)
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
	}
	if (ent->client->saber[1].soundOn)
	{
		G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
	}
}
#endif

/*
-------------------------
G_SetEnemy
-------------------------
*/
void G_AimSet(const gentity_t * self, int aim);

#ifndef SP_GAME
/*
-------------------------
G_SetEnemy
-------------------------
*/
extern void G_SoundOnEnt(gentity_t * ent, soundChannel_t channel, const char* sound_path);
#endif

qboolean g_scriptSetsEnemy = qfalse; // a mission's script gives him this enemy (Q3_SetEnemy)

void G_SetEnemy(gentity_t * self, gentity_t * enemy)
{
	int event = 0;

#ifdef SP_GAME
	if (!self || !enemy)
	{
#else
	// Must be valid self
	if (self == NULL)
	{
		return;
	}

	// Must be valid enemy
	if (enemy == NULL)
	{
#endif
		return;
	}

	// Must be in use
	if (!enemy->inuse)
	{
		return;
	}

	enemy = G_CheckControlledTurretEnemy(self, enemy, qtrue);
	if (!enemy)
	{
		return;
	}

	// Don't take the enemy if in notarget
	if (enemy->flags & FL_NOTARGET)
	{
		return;
	}

	// Non‑NPCs just store enemy and bail
	if (!self->NPC)
	{
#ifdef SP_GAME
		self->enemy = enemy;
		return;
	}

	// NPC with no client: just store enemy and bail (prevents NULL deref)
	if (!self->client)
	{
#endif
		self->enemy = enemy;
		return;
	}

	// Can't pick up enemies if confused
	if (self->NPC->confusionTime > level.time)
	{
		// can't pick up enemies if confused
		return;
	}

#ifdef SP_GAME
#ifdef _DEBUG
	if (self->s.number && enemy == self)
	{
		gi.Printf("G_SetEnemy: entity %d tried to set itself as enemy\n", self->s.number);
		return;
	}
#endif

	// Prevent friendly targeting unless charmed or special cases
	if (enemy->client &&
		enemy->client->playerTeam == self->client->playerTeam)
	{
#else
	if (self->client && enemy->client)
	{
		if (enemy->client->playerTeam == self->client->playerTeam)
		{
#endif
			// Probably a script; ignore if charmed
			if (self->NPC->charmedTime > level.time)
			{
				return;
			}

			// Fix TEAM_ENEMY NPCs trying to target the player who is on their team
			// (not when a script lets two NPCs of one side practise with each other: yavin_temple's training room)
			if (self->client->playerTeam != SHR_TEAM_FREE &&
				self->client->playerTeam != SHR_TEAM_SOLO && !(g_scriptSetsEnemy && enemy->NPC))
			{
				return;
			}
		}

#ifdef SP_GAME
		// FFA mode hook (left as-is, behaviour unchanged)
		if (g_ffamode->integer)
		{
			// Intentionally left as a hook for script/cvar logic
		}

		// Jedi aggression setup when getting a new enemy
		if (self->client->ps.weapon == WP_SABER)
		{
#else
		}

	if (self->client && self->client->ps.weapon == WP_SABER)
	{
#endif
		// when get new enemy, set a base aggression based on what that enemy is using, how far they are, etc.
		NPC_Jedi_RateNewEnemy(self, enemy);
	}

	// First time acquiring an enemy
	if (!self->enemy)
	{
		// TEMP HACK: turn on our saber
		if (self->health > 0)
		{
#ifdef SP_GAME
			self->client->ps.SaberActivate();
#else
			G_ForceSaberOn(self);
#endif
		}

		// Prevent alert cascading
		G_ClearEnemy(self);
		self->enemy = enemy;

#ifdef SP_GAME
		// Saboteur: cloak and delay decloak
		if (self->client->NPC_class == CLASS_SABOTEUR)
		{
			Saboteur_Cloak(self);
#else
		if (self->client && self->client->NPC_class == CLASS_SABOTEUR)
		{
			// saboteurs cloak before initially attacking.
			Saboteur_Cloak(self); // Cloak
#endif
			TIMER_Set(self, "decloakwait", 3000); // Wait 3 sec before decloak and attack
		}

#ifdef SP_GAME
		// Special case – player hunted by own people (JKA version)
		if (self->client->playerTeam == TEAM_PLAYER &&
			enemy->s.number == 0 &&
			enemy->client &&
			enemy->client->ps.weapon != WP_TURRET &&
			enemy->client->playerTeam == TEAM_PLAYER)
		{
			// Make the player "evil" so that everyone goes after him
			enemy->client->enemyTeam = TEAM_FREE;
			enemy->client->playerTeam = TEAM_FREE;
		}

		// Anger script or voice events
		if (!G_ActivateBehavior(self, BSET_ANGER))
		{
			if (self->client->NPC_class == CLASS_KYLE &&
				self->client->leader == player &&
				!TIMER_Done(self, "kyleAngerSoundDebounce"))
			{
				// Don't yell more than once every few seconds
			}
			else if (enemy->client &&
				self->client->playerTeam != enemy->client->playerTeam)
			{
				if (self->forcePushTime < level.time) // not currently being pushed
				{
					if (!G_TeamEnemy(self) &&
						self->client->NPC_class != CLASS_BOBAFETT &&
						self->client->NPC_class != CLASS_MANDALORIAN &&
						self->client->NPC_class != CLASS_JANGO &&
						self->client->NPC_class != CLASS_JANGODUAL)
					{
						// Team did not have an enemy previously
						if (self->NPC &&
							self->client->playerTeam == TEAM_PLAYER &&
							enemy->s.number < MAX_CLIENTS &&
							self->client->clientInfo.customBasicSoundDir &&
							self->client->clientInfo.customBasicSoundDir[0] &&
							Q_stricmp("jedi2", self->client->clientInfo.customBasicSoundDir) == 0)
						{
#else
		// Special case- if player is being hunted by his own people, set their enemy team correctly
		if (self->client &&
			self->client->playerTeam == NPCTEAM_PLAYER &&
			enemy->s.number < MAX_CLIENTS &&
			enemy->client &&
			enemy->client->playerTeam == NPCTEAM_PLAYER)
		{
			// make the player "evil" so that everyone goes after him
			enemy->client->enemyTeam = (npcteam_t)(team_t)TEAM_FREE;
			enemy->client->playerTeam = (npcteam_t)(team_t)TEAM_FREE;
		}

		// If have an anger script, run that instead of yelling
		if (G_ActivateBehavior(self, BSET_ANGER))
		{
		}
		else if (self->client
			&& self->client->NPC_class == CLASS_KYLE
			&& self->client->leader
			&& self->client->leader->client->ps.clientNum < MAX_CLIENTS
			&& !TIMER_Done(self, "kyleAngerSoundDebounce"))
		{
			// Kyle ally NPC doesn't yell if you have an enemy more than once every five seconds
		}
		else if (self->client && enemy->client && self->client->playerTeam != enemy->client->playerTeam)
		{
			// Basically, you're first one to notice enemies
			if (self->client->pushEffectTime < level.time) // not currently being pushed
			{
				// say something if we're not getting pushed.
				if (!G_TeamEnemy(self) && self->client->NPC_class != CLASS_BOBAFETT)
				{
					// team did not have an enemy previously and we're not Boba Fett
					if (self->NPC
						&& self->client->playerTeam == NPCTEAM_PLAYER
						&& enemy->s.number < MAX_CLIENTS
						&& Q_stricmp("Jedi2", self->NPC_type) == 0)
					{
#endif
						// jedi2 use different sounds
						switch (Q_irand(0, 2))
						{
						case 0:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2008.wav");
							break;
						case 1:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2009.wav");
							break;
						case 2:
							G_SoundOnEnt(self, CHAN_VOICE, "sound/chars/jedi2/28je2012.wav");
							break;
#ifdef SP_GAME
						default:
							break;
#else
						default:;
#endif
						}
						self->NPC->blockedSpeechDebounceTime = level.time + 2000;
					}
					else
					{
						if (Q_irand(0, 1))
						{
							// hell, we're loading them, might as well use them!
							event = Q_irand(EV_CHASE1, EV_CHASE3);
						}
						else
						{
							event = Q_irand(EV_ANGER1, EV_ANGER3);
						}
					}
				}
			}

			if (event)
			{
#ifdef SP_GAME
				if (self->client->NPC_class == CLASS_KYLE &&
					self->client->leader == player)
				{
#else
				// yell
				if (self->client
					&& self->client->NPC_class == CLASS_KYLE
					&& self->client->leader
					&& self->client->leader->client->ps.clientNum < MAX_CLIENTS)
				{
#endif
					// don't yell that you have an enemy more than once every 4-8 seconds
					TIMER_Set(self, "kyleAngerSoundDebounce", Q_irand(4000, 8000));
				}
#ifdef SP_GAME
				G_AddVoiceEvent(self, event, Q_irand(10000, 13000));
				}
			}
		}

	// Initial aim error when first getting mad with ranged weapons
	if (self->s.weapon == WP_BLASTER ||
		self->s.weapon == WP_REPEATER ||
		self->s.weapon == WP_THERMAL ||
		self->s.weapon == WP_BLASTER_PISTOL ||
		self->s.weapon == WP_DUAL_PISTOL ||
		self->s.weapon == WP_DUAL_CLONEPISTOL ||
		self->s.weapon == WP_DROIDEKA ||
		self->s.weapon == WP_BOWCASTER ||
		self->s.weapon == WP_BATTLEDROID ||
		self->s.weapon == WP_CLONECARBINE ||
		self->s.weapon == WP_REBELBLASTER ||
		self->s.weapon == WP_CLONERIFLE ||
		self->s.weapon == WP_CLONECOMMANDO ||
		self->s.weapon == WP_Z6_ROTARY_CANNON ||
		self->s.weapon == WP_REBELRIFLE ||
		self->s.weapon == WP_BOBA)
	{
#else
				G_AddVoiceEvent(self, event, 2000);
	}
						}

		// (2026-12-22: the guns, classes and numbers of SP - MP's were JKA's old ones, up to twice as much, for four guns)
		if (self->s.weapon == WP_BLASTER ||
			self->s.weapon == WP_REPEATER ||
			self->s.weapon == WP_THERMAL ||
			self->s.weapon == WP_BRYAR_PISTOL ||
			self->s.weapon == WP_CLONEPISTOL && self->client && self->client->ps.eFlags & EF3_DUAL_WEAPONS ||
			self->s.weapon == WP_DROIDEKA ||
			self->s.weapon == WP_BOWCASTER ||
			self->s.weapon == WP_BATTLEDROID ||
			self->s.weapon == WP_CLONECARBINE ||
			self->s.weapon == WP_REBELBLASTER ||
			self->s.weapon == WP_CLONERIFLE ||
			self->s.weapon == WP_CLONECOMMANDO ||
			self->s.weapon == WP_Z6_ROTARY_CANNON ||
			self->s.weapon == WP_REBELRIFLE ||
			self->s.weapon == WP_BOBA)
		{
			// When first get mad, aim is bad
			if (self->client && self->NPC)
			{
#endif
				if (self->client->playerTeam == SHR_TEAM_PLAYER)
				{
					G_AimSet(self,
						Q_irand(self->NPC->stats.aim - 5 * G_DynSkill(SHR_SPSKILL),
							self->NPC->stats.aim - G_DynSkill(SHR_SPSKILL)));
				}
				else
				{
					int min_err = 2;
					int max_err = 6;

					if (self->client->NPC_class == CLASS_IMPWORKER)
					{
						min_err = 5;
						max_err = 10;
					}
					else if (self->client->NPC_class == CLASS_STORMTROOPER &&
						self->NPC->rank <= RANK_CREWMAN)
					{
						min_err = 3;
						max_err = 9;
					}

					G_AimSet(self,
						Q_irand(self->NPC->stats.aim - max_err * (3 - G_DynSkill(SHR_SPSKILL)),
							self->NPC->stats.aim - min_err * (3 - G_DynSkill(SHR_SPSKILL))));
				}
			}

#ifdef SP_GAME
			// Alert anyone else in the area (except special holodeck enemies)
			if (Q_stricmp("STCommander", self->NPC_type) != 0 &&
				Q_stricmp("ImpCommander", self->NPC_type) != 0)
			{
				if (self->client &&
					!(self->client->ps.eFlags & EF_FORCE_GRIPPED) &&
					!(self->client->ps.eFlags & EF_FORCE_GRASPED))
				{
#else
				}

		// Alert anyone else in the area
		if (self->NPC &&
			Q_stricmp("STCommander", self->NPC_type) != 0 &&
			Q_stricmp("ImpCommander", self->NPC_type) != 0)
		{
			// special enemies exception
			if (self->client &&
				self->client->ps.fd.forceGripBeingGripped < level.time)
			{
#endif
				// gripped people can't call for help
				G_AngerAlert(self);
			}
		}

		// Saber allies may hold back; others get an attack delay
		if (!G_CheckSaberAllyAttackDelay(self, enemy))
		{
			// not a saber ally holding back
			// Stormtroopers don't fire right away!
			G_AttackDelay(self, enemy);
		}

#ifdef SP_GAME
		// Imperial holster hack: auto‑draw a blaster‑type weapon
		if (self->client->ps.weapon == WP_NONE &&
			!Q_stricmpn(self->NPC_type, "imp", 3) &&
			!(self->NPC->scriptFlags & SCF_FORCED_MARCH))
		{
			const int weapList[] = {
				WP_BLASTER,
				WP_BLASTER_PISTOL,
				WP_DUAL_PISTOL,
				WP_DUAL_CLONEPISTOL,
				WP_DROIDEKA
			};

			for (int i = 0; i < static_cast<int>(ARRAY_LEN(weapList)); ++i)
			{
				const int w = weapList[i];
				if (!self->client->ps.weapons[w])
				{
					continue;
				}

				ChangeWeapon(self, w);
				self->client->ps.weapon = w;
#else
		// FIXME: this is a disgusting hack that is supposed to make the Imperials start with their weapon holstered- need a better way
		if (self->client &&
			self->client->ps.weapon == WP_NONE &&
			!Q_strncmp(self->NPC_type, "imp", 3) &&
			!(self->NPC->scriptFlags & SCF_FORCED_MARCH))
		{
			if (BG_HasWeapon(self->client->ps.stats, WP_BLASTER))
			{
				ChangeWeapon(self, WP_BLASTER);
				self->client->ps.weapon = WP_BLASTER;
#endif
				self->client->ps.weaponstate = WEAPON_READY;

#ifdef SP_GAME
				const weaponData_t& wd = weaponData[w];
				const char* model = nullptr;

				if (com_kotor->integer == 1 || self->client->charKOTORWeapons == 1)
				{
					model = wd.altweaponMdl;
				}
				else
				{
					model = wd.weaponMdl;
				}

				G_CreateG2AttachedWeaponModel(self, model, self->handRBolt, 0);
				break;
#else
			}
			else if (BG_HasWeapon(self->client->ps.stats, WP_BRYAR_PISTOL))
			{
				ChangeWeapon(self, WP_BRYAR_PISTOL);
				self->client->ps.weapon = WP_BRYAR_PISTOL;
				self->client->ps.weaponstate = WEAPON_READY;
#endif
			}
		}

		return;
			}

	// Already had an enemy; just switching
	if (event)
	{
		G_AddVoiceEvent(self, event, 2000);
	}

	// Take the enemy
	G_ClearEnemy(self);
	self->enemy = enemy;
		}

#ifndef SP_GAME
extern qboolean NPC_IsPistolCommando(const gentity_t * ent); // codemp/game/NPC_spawn.c
#endif

// (2026-12-22) the pauses between an NPC's shots are SP's (ChangeWeapon in the SP half): they were the base game's, up to
// three times shorter
void ChangeWeapon(const gentity_t * ent, int new_weapon)
{
	if (!ent || !ent->client || !ent->NPC)
	{
		return;
	}

#ifdef SP_GAME
	if (PM_ReloadAnim(ent->client->ps.torsoAnim) ||
		PM_WeponRestAnim(ent->client->ps.torsoAnim))
	{
		return;
#else
	if (PM_ReloadAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (new_weapon < 0)
	{
		new_weapon = WP_NONE;
#endif
	}

	ent->client->ps.weapon = new_weapon;
#ifndef SP_GAME
	ent->client->pers.cmd.weapon = new_weapon;
#endif
	ent->NPC->shotTime = 0;
	ent->NPC->burstCount = 0;
	ent->NPC->attackHold = 0;
	ent->NPC->currentAmmo = ent->client->ps.ammo[weaponData[new_weapon].ammoIndex];

	switch (new_weapon)
	{
	case WP_BRYAR_PISTOL: //prifle
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
#ifdef SP_GAME
		ent->NPC->burstSpacing = 1000;
		break;

	case WP_BLASTER_PISTOL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;

		if (ent->weaponModel[1] > 0)
		{
			//commando
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 4;
			ent->NPC->burstMean = 6;
			ent->NPC->burstMax = 8;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 700; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 550; //attack debounce
			else
				ent->NPC->burstSpacing = 400; //attack debounce
#else
		if (ent->client->NPC_class == CLASS_JAWA || ent->client->NPC_class == CLASS_KYLE)
		{
			ent->NPC->burstSpacing = 1000; // (SP: WP_JAWA, WP_BRYAR_PISTOL)
		}
		else if (NPC_IsPistolCommando(ent))
		{
			//commando
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 4;
			if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 700 / 2; //attack debounce
			else if (g_npcspskill.integer == 1)
				ent->NPC->burstSpacing = 550 / 2; //attack debounce
			else
				ent->NPC->burstSpacing = 400 / 2; //attack debounce
#endif
		}
		else if (ent->client->NPC_class == CLASS_SABOTEUR)
		{
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 900; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 700; //attack debounce
			else
				ent->NPC->burstSpacing = 500; //attack debounce
		}
		else
		{
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 800; //attack debounce
			else
				ent->NPC->burstSpacing = 600; //attack debounce
		}
		break;

#ifdef SP_GAME
	case WP_BOT_LASER: //probe attack
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 600; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 400; //attack debounce
		else
			ent->NPC->burstSpacing = 200; //attack debounce
		break;

#else
	case WP_BRYAR_OLD: // SP's WP_SBD_BLASTER
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 1200; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else
			ent->NPC->burstSpacing = 800; //attack debounce
		break;

#endif

	case WP_SABER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 0; //attackdebounce
		break;

	case WP_DISRUPTOR:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (SHR_SPSKILL)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			default: // 2 and 3
				ent->NPC->burstSpacing = 1750; //attackdebounce
				break;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 1000; //attackdebounce
#ifdef SP_GAME
		}
		break;

	case WP_TUSKEN_RIFLE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_spskill->integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			default: // 2 and 3
				ent->NPC->burstSpacing = 1750; //attackdebounce
				break;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
#endif
		}
		break;

	case WP_BOWCASTER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 1500; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 1250; //attack debounce
		else
			ent->NPC->burstSpacing = 1000; //attack debounce
		break;

	case WP_REPEATER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 6;
			ent->NPC->burstMax = 10;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		break;

	case WP_DEMP2:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 2500; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 2000; //attack debounce
		else
			ent->NPC->burstSpacing = 1750; //attack debounce
		break;

	case WP_FLECHETTE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		else
		{
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		break;

	case WP_ROCKET_LAUNCHER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 6000; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 5000; //attack debounce
		else
			ent->NPC->burstSpacing = 4000; //attack debounce
		break;

	case WP_CONCUSSION:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			//beam
			ent->NPC->burstSpacing = 2500; //attackdebounce
		}
		else
		{
			//rocket
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 3000; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 2500; //attack debounce
			else
				ent->NPC->burstSpacing = 2000; //attack debounce
		}
		break;

	case WP_THERMAL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 6000; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 5000; //attack debounce
		else
			ent->NPC->burstSpacing = 4000; //attack debounce
#ifndef SP_GAME
		break;

		/*
		case WP_SABER:
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 5;//0.5 sec
			ent->NPC->burstMean = 10;//1 second
			ent->NPC->burstMax = 20;//3 seconds
			ent->NPC->burstSpacing = 2000;//2 seconds
			ent->NPC->attackHold = 1000;//Hold attack button for a 1-second burst
			break;
		*/

	case WP_DROIDEKA: // as SP (NPC_combat.cpp): bursts of two from the arm blasters (two guns: the "commando" values)
		ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
		ent->NPC->burstMin = 2;
		ent->NPC->burstMean = 2;
		ent->NPC->burstMax = 2;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 1500; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 1250; //attack debounce
		else
			ent->NPC->burstSpacing = 1000; //attack debounce
#endif
		break;

	case WP_BLASTER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_MELEE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000; //attackdebounce
#ifdef SP_GAME
		break;

	case WP_TUSKEN_STAFF:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 2500; //attackdebounce
#endif
		break;

	case WP_ATST_MAIN: // (MP has them since 2026-12-12)
	case WP_ATST_SIDE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 750; //attack debounce
		else
			ent->NPC->burstSpacing = 600; //attack debounce
		break;

	case WP_EMPLACED_GUN:
		//FIXME: give some designer-control over this?
		if (ent->client && ent->client->NPC_class == CLASS_REELO)
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2; // 3 shots, really
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;

#ifdef SP_GAME
			if (ent->owner)
				// if we have an owner, it should be the chair at this point...so query the chair for its shot debounce times, etc.
			{
				if (SHR_SPSKILL == 0)
				{
					ent->NPC->burstSpacing = ent->owner->wait + 400; //attack debounce
#else
			if (ent->parent)
				// if we have an owner, it should be the chair at this point...so query the chair for its shot debounce times, etc.
			{
				if (SHR_SPSKILL == 0)
				{
					ent->NPC->burstSpacing = ent->parent->wait + 400; //attack debounce
#endif
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (SHR_SPSKILL == 1)
				{
#ifdef SP_GAME
					ent->NPC->burstSpacing = ent->owner->wait + 200; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = ent->owner->wait; //attack debounce
#else
					ent->NPC->burstSpacing = ent->parent->wait + 200; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = ent->parent->wait; //attack debounce
#endif
				}
			}
			else
			{
				if (SHR_SPSKILL == 0)
				{
					ent->NPC->burstSpacing = 1200; //attack debounce
					ent->NPC->burstMin = ent->NPC->burstMax = 1; // two shots
				}
				else if (SHR_SPSKILL == 1)
				{
					ent->NPC->burstSpacing = 1000; //attack debounce
				}
				else
				{
					ent->NPC->burstSpacing = 800; //attack debounce
				}
			}
				}
#ifndef SP_GAME
		break;

		// (DH 2026-11-03: SP NPC_combat.cpp ChangeWeapon for the weapons MP had no case for: their fire rate / bursts)
	case WP_TUSKEN_RIFLE:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			switch (g_npcspskill.integer)
			{
			case 0:
				ent->NPC->burstSpacing = 2500; //attackdebounce
				break;
			case 1:
				ent->NPC->burstSpacing = 2000; //attackdebounce
				break;
			default:
				ent->NPC->burstSpacing = 1750; //attackdebounce
				break;
			}
		}
		else
		{
			ent->NPC->burstSpacing = 2000; //attackdebounce
		}
		break;

	case WP_TUSKEN_STAFF:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 2500; //attackdebounce
#endif
		break;

	case WP_NOGHRI_STICK:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 2250; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 1500; //attack debounce
		else
			ent->NPC->burstSpacing = 1000; //attack debounce
#ifndef SP_GAME
		break;

	case WP_Z6_ROTARY_CANNON:
		ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
		ent->NPC->burstMin = 6;
		ent->NPC->burstMean = 12;
		ent->NPC->burstMax = 18;
		if (g_npcspskill.integer == 0)
			ent->NPC->burstSpacing = 3000; //attack debounce
		else if (g_npcspskill.integer == 1)
			ent->NPC->burstSpacing = 2750; //attack debounce
		else
			ent->NPC->burstSpacing = 2500; //attack debounce
#endif
		break;

	case WP_BATTLEDROID:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		break;

	case WP_THEFIRSTORDER:
#ifdef SP_GAME
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_CLONECARBINE:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_REBELBLASTER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_CLONERIFLE:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_CLONECOMMANDO:
	case WP_WRIST_BLASTER:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_Z6_ROTARY_CANNON:
		ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
		ent->NPC->burstMin = 6;
		ent->NPC->burstMean = 12;
		ent->NPC->burstMax = 18;
		ent->NPC->rotaryCannonShotsFired = 0;
		ent->NPC->rotaryCannonCooldownTime = 0;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 3000; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 2750; //attack debounce
		else
			ent->NPC->burstSpacing = 2500; //attack debounce
		break;

	case WP_REBELRIFLE:
#else
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:

	case WP_CLONECOMMANDO:
	case WP_WRIST_BLASTER:
	case WP_REBELRIFLE:
	case WP_BOBA:
#endif
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;

	case WP_REY:
#ifdef SP_GAME
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;

		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 800; //attack debounce
		else
			ent->NPC->burstSpacing = 600; //attack debounce
		break;
#endif

	case WP_CLONEPISTOL:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;

		if (SHR_SPSKILL == 0)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else if (SHR_SPSKILL == 1)
			ent->NPC->burstSpacing = 800; //attack debounce
		else
			ent->NPC->burstSpacing = 600; //attack debounce
#ifdef SP_GAME
		break;

	case WP_DUAL_CLONEPISTOL:
	case WP_DUAL_PISTOL:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2;
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1900; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else
				ent->NPC->burstSpacing = 900; //attack debounce
		}
		else
		{
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 800; //attack debounce
			else
				ent->NPC->burstSpacing = 600; //attack debounce
		}
#endif
		break;

	case WP_JANGO:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2;
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;
			if (SHR_SPSKILL == 0)
				ent->NPC->burstSpacing = 1900; //attack debounce
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else
				ent->NPC->burstSpacing = 900; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
#ifdef SP_GAME
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
#else
			if (ent->client->NPC_class == CLASS_JANGODUAL)
				ent->NPC->burstSpacing = g_npcspskill.integer == 0 ? 1000 : g_npcspskill.integer == 1 ? 800 : 600; // (SP: WP_DUAL_PISTOL)
			else if (g_npcspskill.integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
#endif
			else if (SHR_SPSKILL == 1)
				ent->NPC->burstSpacing = 1150; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
#ifdef SP_GAME
		break;

	case WP_DROIDEKA:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 2;
			ent->NPC->burstMean = 2;
			ent->NPC->burstMax = 2;

			ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;

			if (ent->weaponModel[1] > 0)
			{
				//commando
				ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
				ent->NPC->burstMin = 2;
				ent->NPC->burstMean = 2;
				ent->NPC->burstMax = 2;
				if (g_spskill->integer == 0)
					ent->NPC->burstSpacing = 1500; //attack debounce
				else if (g_spskill->integer == 1)
					ent->NPC->burstSpacing = 1250; //attack debounce
				else
					ent->NPC->burstSpacing = 1000; //attack debounce
			}
			else
			{
				if (g_spskill->integer == 0)
					ent->NPC->burstSpacing = 1500; //attack debounce
				else if (g_spskill->integer == 1)
					ent->NPC->burstSpacing = 1250; //attack debounce
				else
					ent->NPC->burstSpacing = 1000; //attack debounce
			}
		}
		break;

	case WP_BOBA:
		if (ent->NPC->scriptFlags & SCF_ALT_FIRE)
		{
			ent->NPC->aiFlags |= NPCAI_BURST_WEAPON;
			ent->NPC->burstMin = 3;
			ent->NPC->burstMean = 3;
			ent->NPC->burstMax = 3;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1500; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1250; //attack debounce
			else
				ent->NPC->burstSpacing = 1000; //attack debounce
		}
		else
		{
			ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
			if (g_spskill->integer == 0)
				ent->NPC->burstSpacing = 1200; //attack debounce
			else if (g_spskill->integer == 1)
				ent->NPC->burstSpacing = 1000; //attack debounce
			else
				ent->NPC->burstSpacing = 800; //attack debounce
		}
		break;
	case WP_SBD_BLASTER:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		if (g_spskill->integer == 0)
			ent->NPC->burstSpacing = 1200; //attack debounce
		else if (g_spskill->integer == 1)
			ent->NPC->burstSpacing = 1000; //attack debounce
		else
			ent->NPC->burstSpacing = 800; //attack debounce
		break;
	case WP_JAWA: //prifle
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		ent->NPC->burstSpacing = 1000;
#endif
		break;

	default:
		ent->NPC->aiFlags &= ~NPCAI_BURST_WEAPON;
		break;
			}
		}

void NPC_ChangeWeapon(const int new_weapon)
{
#ifdef SP_GAME
	qboolean changing = qfalse;
#endif

	if (new_weapon != SHR_NPC->client->ps.weapon)
	{
#ifdef SP_GAME
		changing = qtrue;
	}
	if (changing)
	{
		G_RemoveWeaponModels(NPC);
#else
		G_AddEvent(NPCS.NPC, EV_GENERAL_SOUND, G_SoundIndex("sound/weapons/change.wav"));
#endif
	}
	ChangeWeapon(SHR_NPC, new_weapon);

#ifdef SP_GAME
	if (changing && NPC->client->ps.weapon != WP_NONE)
	{
		if (NPC->client->ps.weapon == WP_SABER)
		{
			WP_SaberAddG2SaberModels(NPC);
			G_RemoveHolsterModels(NPC);
		}
		else if (NPC->client->ps.weapon == WP_DUAL_PISTOL)
		{
			if (com_kotor->integer == 1) //playing kotor
			{
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
			}
			else
			{
				if (NPC->client->charKOTORWeapons == 1)
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
				}
				else
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handLBolt, 1);
				}
			}
		}
		else if (NPC->client->ps.weapon == WP_DUAL_CLONEPISTOL)
		{
			if (com_kotor->integer == 1) //playing kotor
			{
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
			}
			else
			{
				if (NPC->client->charKOTORWeapons == 1)
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
				}
				else
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handLBolt, 1);
				}
			}
		}
		else if (NPC->client->ps.weapon == WP_DROIDEKA)
		{
			if (com_kotor->integer == 1) //playing kotor
			{
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
			}
			else
			{
				if (NPC->client->charKOTORWeapons == 1)
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handLBolt, 1);
				}
				else
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handLBolt, 1);
				}
			}
		}
		else
		{
			if (com_kotor->integer == 1) //playing kotor
			{
				G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
			}
			else
			{
				if (NPC->client->charKOTORWeapons == 1)
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].altweaponMdl, NPC->handRBolt, 0);
				}
				else
				{
					G_CreateG2AttachedWeaponModel(NPC, weaponData[NPC->client->ps.weapon].weaponMdl, NPC->handRBolt, 0);
				}
			}
			WP_SaberAddHolsteredG2SaberModels(NPC);
		}
	}
#endif
}

/*
void NPC_ApplyWeaponFireDelay(void)
How long, if at all, in msec the actual fire should delay from the time the attack was started
*/
void NPC_ApplyWeaponFireDelay(void)
{
	if (SHR_NPC->attackDebounceTime > level.time)
	{
		//Just fired, if attacking again, must be a burst fire, so don't add delay
		//NOTE: Borg AI uses attackDebounceTime "incorrectly", so this will always return for them!
		return;
	}

	switch (SHR_client->ps.weapon)
	{
#ifdef SP_GAME
	case WP_BOT_LASER:
		NPCInfo->burstCount = 0;
		client->fireDelay = 500;
		break;
#endif // (MP's droids carry the pistol)

	case WP_THERMAL:
		if (SHR_client->ps.clientNum)
		{
			//NPCs delay...
			//FIXME: player should, too, but would feel weird in 1st person, even though it
			//			would look right in 3rd person.  Really should have a wind-up anim
			//			for player as he holds down the fire button to throw, then play
			//			the actual throw when he lets go...
			SHR_client->fireDelay = 700;
		}
		break;

	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		if (!PM_DroidMelee(SHR_client->NPC_class))
		{
			//FIXME: should be unique per melee anim
			SHR_client->fireDelay = 300;
		}
		break;

	case WP_TUSKEN_RIFLE:
		if (!(SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE))
		{
			//FIXME: should be unique per melee anim
			SHR_client->fireDelay = 300;
		}
		break;

	case WP_DROIDEKA:
		if (SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			SHR_client->fireDelay = Q_irand(500, 1000);
		}
		break;

	default:
		SHR_client->fireDelay = 0;
		break;
	}
#ifndef SP_GAME

	// what is left of the pause after his last shot ends now: SP keeps none in weaponTime. A flinch, a push or a swing of
	// the saber still holds his weapon, as in SP
	if (SHR_client->ps.weapon != WP_SABER && SHR_client->ps.weaponTime < FRAMETIME)
	{
		SHR_client->ps.weaponTime = 0;
	}
#endif
}

/*
-------------------------
ShootThink
-------------------------
*/
#ifdef SP_GAME
static void ShootThink()
{
#else
void ShootThink(void)
{
#endif
	int delay = 0;

	SHR_ucmd.buttons |= BUTTON_ATTACK;

	SHR_NPCInfo->currentAmmo = SHR_client->ps.ammo[weaponData[SHR_client->ps.weapon].ammoIndex]; // checkme
	// checkme

	NPC_ApplyWeaponFireDelay();

	if (SHR_NPCInfo->aiFlags & NPCAI_BURST_WEAPON)
	{
		if (!SHR_NPCInfo->burstCount)
		{
			SHR_NPCInfo->burstCount = Q_irand(SHR_NPCInfo->burstMin, SHR_NPCInfo->burstMax);
			delay = 0;
		}
		else
		{
			SHR_NPCInfo->burstCount--;
			if (SHR_NPCInfo->burstCount == 0)
			{
				delay = SHR_NPCInfo->burstSpacing + Q_irand(-150, 150);
			}
			else
			{
				delay = 0;
			}
		}

		if (!delay)
		{
			// HACK: dirty little emplaced bits, but is done because it would otherwise require some sort of new variable...
			if (SHR_client->ps.weapon == WP_EMPLACED_GUN)
			{
#ifdef SP_GAME
				if (NPC->owner) // try and get the debounce values from the chair if we can
				{
					if (SHR_SPSKILL == 0)
					{
						delay = NPC->owner->random + 150;
					}
					else if (SHR_SPSKILL == 1)
					{
						delay = NPC->owner->random + 100;
					}
					else
					{
						delay = NPC->owner->random;
#else
				if (NPCS.NPC->parent) // try and get the debounce values from the chair if we can
				{
					if (SHR_SPSKILL == 0)
					{
						delay = NPCS.NPC->parent->random + 150;
					}
					else if (SHR_SPSKILL == 1)
					{
						delay = NPCS.NPC->parent->random + 100;
					}
					else
					{
						delay = NPCS.NPC->parent->random;
#endif
					}
				}
				else
				{
					if (SHR_SPSKILL == 0)
					{
						delay = 350;
					}
					else if (SHR_SPSKILL == 1)
					{
						delay = 300;
					}
					else
					{
						delay = 200;
					}
				}
					}
				}
#ifdef SP_GAME
			}
	// Custom rotary cannon handling
	else if (client->ps.weapon == WP_Z6_ROTARY_CANNON) {
		// If cooling down, do not fire
		if (level.time < NPCInfo->rotaryCannonCooldownTime)
		{
			ucmd.buttons &= ~BUTTON_ATTACK;
			return;
		}

		// Fire a shot
		//ucmd.buttons |= BUTTON_ATTACK;
		NPCInfo->rotaryCannonShotsFired++;

		// If reached max shots, start cooldown
		if (NPCInfo->rotaryCannonShotsFired >= 35)
		{
			NPCInfo->rotaryCannonCooldownTime = level.time + 2500; // 2.5 seconds cooldown
			NPCInfo->rotaryCannonShotsFired = 0;
		}

		delay = NPCInfo->burstSpacing + Q_irand(-50, 50);
#endif
	}
	else
	{
		delay = SHR_NPCInfo->burstSpacing + Q_irand(-150, 150);
	}

	SHR_NPCInfo->shotTime = level.time + delay;
	SHR_NPC->attackDebounceTime = level.time + NPC_AttackDebounceForWeapon();
		}

#ifdef SP_GAME
extern void WP_DeactivateSaber(const gentity_t * self, qboolean clear_length = qfalse);

extern void BubbleShield_TurnOn();
#endif

void WeaponThink(void)
{
	if (!SHR_NPC || !SHR_NPC->client || !SHR_NPCInfo)
	{
		return;
	}

	playerState_t* ps = &SHR_NPC->client->ps;
	// ------------------------------------------------------------
	// FIX: Only clear BUTTON_ATTACK for non-saber weapons.
	// Saber NPCs rely on BUTTON_ATTACK being preserved.
	// ------------------------------------------------------------
	if (SHR_client->ps.weapon != WP_SABER)
	{
		SHR_ucmd.buttons &= ~BUTTON_ATTACK;
	}

	// Weapon state checks
	if (ps->weaponstate == WEAPON_RAISING ||
		ps->weaponstate == WEAPON_DROPPING ||
		ps->weaponstate == WEAPON_RELOADING)
	{
		SHR_ucmd.weapon = ps->weapon;
		return;
	}

	// Assassin droid shield prevents firing
	if ((SHR_NPC->flags & FL_SHIELDED) &&
		SHR_NPC->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	// Cloak / stun / shock prevents firing
	if (ps->powerups[PW_CLOAKED] ||
		SHR_Uncloaking(SHR_NPC) ||
		SHR_Stunned(SHR_NPC) ||
		SHR_Shocked(SHR_NPC))
	{
		return;
	}

	// No weapon equipped
	if (ps->weapon == WP_NONE)
	{
		return;
	}

	// Only fire when ready
	if (ps->weaponstate != WEAPON_READY &&
		ps->weaponstate != WEAPON_FIRING &&
		ps->weaponstate != WEAPON_IDLE)
	{
		return;
	}

	// Fire rate limiter
	if (level.time < SHR_NPCInfo->shotTime)
	{
		return;
	}

	// DROIDEKA SHIELD HANDLING
	if (SHR_IsDroideka(SHR_NPC))
	{
		// Turn shield on if needed
		if (in_camera ||
			!(SHR_NPC->flags & FL_SHIELDED) ||
			!ps->powerups[PW_GALAK_SHIELD])
		{
			SHR_DroidekaShieldOn();
		}

		if (SHR_NPC->client->ps.powerups[PW_GALAK_SHIELD] == 0)
		{
			SHR_DroidekaShieldOn();
		}

		if (SHR_Stunned(SHR_NPC))
		{
			return;
		}
	}

	// Ammo checks
	const int ammoIndex = weaponData[ps->weapon].ammoIndex;
	const int primaryCost = weaponData[ps->weapon].energyPerShot;
	const int altCost = weaponData[ps->weapon].altEnergyPerShot;

	const int mostPerShot = altCost > primaryCost ? altCost : primaryCost;

	if (SHR_CVAR(g_aiReload).integer && mostPerShot > 0 && ps->ammo[ammoIndex] < mostPerShot * 2)
	{
		// AI clips and reloads (2026-11-02, from SJE): the clip decides when to reload (G_AIClipShot); the reserve is
		// topped up quietly
		Add_Ammo(SHR_NPC, ps->weapon, mostPerShot * 20);
	}
	else if (ps->ammo[ammoIndex] < primaryCost)
	{
		Add_Ammo(SHR_NPC, ps->weapon, primaryCost * 10);
		NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_RELOAD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		ps->weaponstate = WEAPON_RELOADING;
		return;
	}
	else if (ps->ammo[ammoIndex] < altCost)
	{
		Add_Ammo(SHR_NPC, ps->weapon, altCost * 5);
		NPC_SetAnim(SHR_NPC, SETANIM_TORSO, BOTH_RELOAD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		ps->weaponstate = WEAPON_RELOADING;
		return;
	}

	// Ready to fire
	SHR_ucmd.weapon = ps->weapon;
	ShootThink();
}

qboolean EntIsGlass(const gentity_t * check)
{
#ifdef SP_GAME
	if (check->classname &&
		!Q_stricmp("func_breakable", check->classname) &&
		check->count == 1 && check->health <= 100)
	{
#else
	if (check->classname
		&& (!Q_stricmp("func_breakable", check->classname) || !
			Q_stricmp("func_glass", check->classname))
		&& check->count == 1 && check->health <= 100)
	{
#endif
		return qtrue;
	}

	return qfalse;
	}

qboolean ShotThroughGlass(trace_t * tr, const gentity_t * target, vec3_t spot, const int mask)
{
	const gentity_t* hit = &g_entities[tr->entityNum];
	if (hit != target && EntIsGlass(hit))
	{
		//ok to shoot through breakable glass
		const int skip = hit->s.number;
		vec3_t muzzle = { 0 };

		VectorCopy(tr->endpos, muzzle);
		SHR_Trace(tr, muzzle, NULL, NULL, spot, skip, mask);
		return qtrue;
	}

	return qfalse;
}

/*
CanShoot
determine if NPC can directly target enemy

this function does not check teams, invulnerability, notarget, etc....

Added: If can't shoot center, try head, if not, see if it's close enough to try anyway.
*/
#ifdef SP_GAME
extern qboolean NPC_EntityIsBreakable(const gentity_t * ent);

qboolean CanShoot(const gentity_t * ent, const gentity_t * shooter)
{
	trace_t tr = { qfalse };
	vec3_t muzzle = { 0 };
	vec3_t spot = { 0 }, diff = { 0 };
	const qboolean is_breakable = NPC_EntityIsBreakable(ent);
#else
qboolean CanShoot(const gentity_t * ent, const gentity_t * shooter)
{
	trace_t tr = { qfalse };
	vec3_t muzzle = { 0 };
	vec3_t spot = { 0 }, diff = { 0 };
#endif

	CalcEntitySpot(shooter, SPOT_WEAPON, muzzle);
	CalcEntitySpot(ent, SPOT_ORIGIN, spot); //FIXME preferred target locations for some weapons (feet for R/L)
	//FIXME preferred target locations for some weapons (feet for R/L)

	SHR_Trace(&tr, muzzle, NULL, NULL, spot, shooter->s.number, MASK_SHOT);
	const gentity_t* traceEnt = &g_entities[tr.entityNum];

	// point blank, baby!
#ifdef SP_GAME
	if (!is_breakable && tr.startsolid && shooter->NPC && shooter->NPC->touchedByPlayer)
	{
		traceEnt = shooter->NPC->touchedByPlayer;
	}

	if (!is_breakable && ShotThroughGlass(&tr, ent, spot, MASK_SHOT))
	{
		traceEnt = &g_entities[tr.entityNum];
	}

	if (is_breakable && tr.fraction > 0.8)
	{
		// Close enough...
		return qtrue;
#else
	if (tr.startsolid && shooter->NPC && shooter->NPC->touchedByPlayer)
	{
		traceEnt = shooter->NPC->touchedByPlayer;
	}

	if (ShotThroughGlass(&tr, ent, spot, MASK_SHOT))
	{
		traceEnt = &g_entities[tr.entityNum];
#endif
	}

	// shot is dead on
	if (traceEnt == ent)
	{
		return qtrue;
	}
	//MCG - Begin
	//ok, can't hit them in center, try their head
	CalcEntitySpot(ent, SPOT_HEAD, spot);
	SHR_Trace(&tr, muzzle, NULL, NULL, spot, shooter->s.number, MASK_SHOT);
	traceEnt = &g_entities[tr.entityNum];
	if (traceEnt == ent)
	{
		return qtrue;
	}

	//Actually, we should just check to fire in dir we're facing and if it's close enough,
	//and we didn't hit someone on our own team, shoot
	VectorSubtract(spot, tr.endpos, diff);
	if (VectorLength(diff) < Q_flrand(0.0f, 1.0f) * 32)
	{
		return qtrue;
	}
	//MCG - End
	// shot would hit a non-client
	if (!traceEnt->client)
	{
		return qfalse;
	}

	// shot is blocked by another player

	// he's already dead, so go ahead
	if (traceEnt->health <= 0)
	{
		return qtrue;
	}

	// don't deliberately shoot a teammate
	if (traceEnt->client && traceEnt->client->playerTeam == shooter->client->playerTeam)
	{
		return qfalse;
	}

	// he's just in the wrong place, go ahead
	return qtrue;
	}

//==========================================
//MCG Added functions:
//==========================================
int NPC_AttackDebounceForWeapon(void)
{
	switch (SHR_NPC->client->ps.weapon)
	{
	case WP_SABER:
	{
#ifdef SP_GAME
		if (NPC->client->NPC_class == CLASS_KYLE
			&& NPC->spawnflags & 1)
		{
			return Q_irand(1500, 5000);
		}
		return 0;
	}

	case WP_BOT_LASER:

		if (g_spskill->integer == 0)
			return 2000;

		if (g_spskill->integer == 1)
			return 1500;

		return 1000;
#else
		if ((NPCS.NPC->client->NPC_class == CLASS_KYLE || NPCS.NPC->client->NPC_class == CLASS_YODA)
			&& NPCS.NPC->spawnflags & 1)
		{
			return Q_irand(1500, 5000);
		}
		return 0;
	}
#endif

	default:
		// as SP (2026-12-22): how long he holds the gun up after a shot, and the pause of the shots a script orders
		// (SET_FIRE_WEAPON_NO_ANIM)
		return SHR_NPCInfo->burstSpacing + Q_irand(800, 1500); //was 100 by default
}
}

//FIXME: need a mindist for explosive weapons
float NPC_MaxDistSquaredForWeapon(void)
{
	if (SHR_NPCInfo->stats.shootDistance > 0)
	{
		//overrides default weapon dist
		return SHR_NPCInfo->stats.shootDistance * SHR_NPCInfo->stats.shootDistance;
	}

	switch (SHR_NPC->s.weapon)
	{
	case WP_BLASTER: //scav rifle
#ifndef SP_GAME
	case WP_DROIDEKA:
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
#endif
		return 1024 * 1024; //should be shorter?

	case WP_BRYAR_PISTOL: //prifle
#ifdef SP_GAME
	case WP_SBD_BLASTER:
	case WP_JAWA:
		return 1024 * 1024;

	case WP_REY:
		return 1024 * 1024;

	case WP_JANGO:
		return 1024 * 1024;

	case WP_CLONEPISTOL:
	case WP_DUAL_CLONEPISTOL:
		return 1024 * 1024;

	case WP_BLASTER_PISTOL: //prifle
	case WP_DUAL_PISTOL:
	case WP_DROIDEKA:
#endif
		return 1024 * 1024;

	case WP_DISRUPTOR: //disruptor
#ifdef SP_GAME
	case WP_TUSKEN_RIFLE:
#endif
	{
		if (SHR_NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			return 4096 * 4096;
		}
		return 1024 * 1024;
	}
	case WP_SABER:
	{
#ifdef SP_GAME
		if (NPC->client && NPC->client->ps.SaberLength())
		{
			//FIXME: account for whether enemy and I are heading towards each other!
			return (NPC->client->ps.SaberLength() + NPC->maxs[0] * 1.5) * (NPC->client->ps.SaberLength() + NPC->maxs
				[0] * 1.5);
		}
		return 48 * 48;
	}
#else
		if (NPCS.NPC->client && NPCS.NPC->client->saber[0].blade[0].lengthMax)
		{
			//FIXME: account for whether enemy and I are heading towards each other!
			return (NPCS.NPC->client->saber[0].blade[0].lengthMax + NPCS.NPC->r.maxs[0] * 1.5) * (NPCS.NPC->
				client->
				saber[0].blade[0].lengthMax + NPCS.NPC->r.maxs[0] * 1.5);
		}
		return 48 * 48;
	}

	case WP_TUSKEN_STAFF:
		return 80 * 80; // a swing reaches 78
#endif

	default:
		return 1024 * 1024; //was 0
}
}

#ifndef SP_GAME
qboolean ValidEnemy(const gentity_t * ent)
{
	return G_ValidEnemy(NPCS.NPC, ent);
}
#endif

qboolean NPC_EnemyTooFar(const gentity_t * enemy, float dist, const qboolean to_shoot)
{
	if (!to_shoot)
	{
		//Not trying to actually press fire button with this check
		if (SHR_NPC->client->ps.weapon == WP_SABER)
		{
			//Just have to get to him
			return qfalse;
		}
	}

	if (!dist)
	{
		vec3_t vec = { 0 };
		VectorSubtract(SHR_NPC->SHR_currentOrigin, enemy->SHR_currentOrigin, vec);
		dist = VectorLengthSquared(vec);
	}

	if (dist > NPC_MaxDistSquaredForWeapon())
		return qtrue;

	return qfalse;
}

/*
NPC_PickEnemy

Randomly picks a living enemy from the specified team and returns it

FIXME: For now, you MUST specify an enemy team

If you specify choose closest, it will find only the closest enemy

If you specify checkVis, it will return and enemy that is visible

If you specify findPlayersFirst, it will try to find players first

You can mix and match any of those options (example: find closest visible players first)

FIXME: this should go through the snapshot and find the closest enemy
*/
gentity_t* NPC_PickEnemy(const gentity_t * closest_to,
	const int enemy_team,
	const qboolean check_vis_in,
	const qboolean find_players_first,
	const qboolean find_closest)
{
	// only Force Sight 3 NPCs may pick an enemy they can't see (DH 2026-10-24)
	const qboolean check_vis = (check_vis_in || !NPC_SeesThroughWalls(SHR_NPC)) ? qtrue : qfalse;

#ifdef SP_GAME
	if (!NPC || !NPCInfo || !closest_to)
	{
		return nullptr;
	}

	if (enemy_team == TEAM_NEUTRAL)
	{
		return nullptr;
	}
#endif

	int         num_choices = 0;
	int         choice[128] = { 0 }; // NOTE: hard cap on random choices
	gentity_t* newenemy = NULL;
	gentity_t* closest_enemy = NULL;
	vec3_t      diff = { 0 };
	float       rel_dist = 0.0f;
	float best_dist = Q3_INFINITE; // a squared distance, as in SP (2026-12-22: 2048 was 45 units, nobody was found farther off)
	qboolean    failed = qfalse;
	int         vis_checks = CHECK_360 | CHECK_FOV | CHECK_VISRANGE;
	int         min_vis = VIS_FOV;

#ifndef SP_GAME
	if (enemy_team == NPCTEAM_NEUTRAL)
	{
		return NULL;
	}
#endif

	// Active battle states ignore FOV
	if (SHR_NPCInfo->behaviorState == BS_STAND_AND_SHOOT ||
		SHR_NPCInfo->behaviorState == BS_HUNT_AND_KILL)
	{
		//Formations guys don't require inFov to pick up a target
		//These other behavior states are active battle states and should not
		//use FOV.  FOV checks are for enemies who are patrolling, guarding, etc.
		vis_checks &= ~CHECK_FOV;
		min_vis = VIS_360;
	}

	// Optional: try to find the player first (entity 0)
	if (find_players_first)
	{
#ifdef SP_GAME
		newenemy = &g_entities[0];

		if (newenemy &&
			newenemy->inuse &&
			newenemy->client &&
			!(newenemy->flags & FL_NOTARGET) &&
			!(newenemy->s.eFlags & EF_NODRAW) &&
			newenemy->health > 0 &&
			NPC_ValidEnemy(newenemy))
		{
			if (newenemy != NPC->lastEnemy &&
				gi.inPVS(newenemy->currentOrigin, NPC->currentOrigin))
			{
#else
		//try to find a player first
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			newenemy = &g_entities[i];
			if (newenemy->client && !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags &
				EF_NODRAW))
			{
				//racc - this dude is valid and is targetable.
				if (newenemy->health > 0)
				{
					//enemy is alive.
					if (NPC_ValidEnemy(newenemy))
					{
						//FIXME:  check for range and FOV or vis?
						if (newenemy != NPCS.NPC->lastEnemy)
						{
							//Make sure we're not just going back and forth here
							if (trap->InPVS(newenemy->r.currentOrigin, NPCS.NPC->r.currentOrigin))
							{
#endif
								//racc - can possibly see this enemy.
								if (SHR_NPCInfo->behaviorState == BS_INVESTIGATE ||
									SHR_NPCInfo->behaviorState == BS_PATROL)
								{
									//racc - specifically looking for enemies.
									if (!SHR_NPC->enemy)
									{
										//racc - don't currently have an enemy.
										//racc - visibility checks.
										if (!InVisrange(newenemy))
										{
											failed = qtrue;
										}
										else if (NPC_CheckVisibility(newenemy,
											CHECK_360 | CHECK_FOV | CHECK_VISRANGE) != VIS_FOV)
										{
											failed = qtrue;
										}
									}
								}

								if (!failed)
								{
									//racc - still good.
									VectorSubtract(closest_to->SHR_currentOrigin, newenemy->SHR_currentOrigin, diff);
									rel_dist = VectorLengthSquared(diff);

									// Hidden logic
									if (newenemy->client->hiddenDist > 0.0f)
									{
#ifdef SP_GAME
										const float hiddenDistSq = newenemy->client->hiddenDist * newenemy->client->hiddenDist;

										if (rel_dist > hiddenDistSq)
										{
#else
										//racc - enemy has a set distance at which they can be detected.
										if (rel_dist > newenemy->client->hiddenDist * newenemy->client->
											hiddenDist)
										{
#endif
											//racc - outside detection range.
											//out of hidden range
											if (VectorLengthSquared(newenemy->client->hiddenDir))
											{
												//They're only hidden from a certain direction, check
												VectorNormalize(diff);
												const float dot = DotProduct(newenemy->client->hiddenDir, diff);

												if (dot > 0.5f)
												{
													//I'm not looking in the right dir toward them to see them
													failed = qtrue;
												}
												else
												{
#ifdef SP_GAME
													Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
														"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
														NPC->targetname, newenemy->targetname,
														vtos(newenemy->client->hiddenDir), vtos(diff), dot);
												}
											}
											else
											{
												failed = qtrue;
											}
										}
										else
										{
											Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
												"%s saw %s trying to hide - hiddenDist %f\n",
												NPC->targetname, newenemy->targetname,
												newenemy->client->hiddenDist);
#else
													Debug_Printf(
														&d_npcai, DEBUG_LEVEL_INFO,
														"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
														NPCS.NPC->targetname, newenemy->targetname,
														vtos(newenemy->client->hiddenDir), vtos(diff),
														dot);
										}
										}
											else
											{
												failed = qtrue;
											}
									}
										else
										{
											Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
												"%s saw %s trying to hide - hiddenDist %f\n",
												NPCS.NPC->targetname, newenemy->targetname,
												newenemy->client->hiddenDist);
#endif
										}
								}

									if (!failed)
									{
										if (find_closest)
										{
#ifdef SP_GAME
											if (rel_dist < best_dist &&
												!NPC_EnemyTooFar(newenemy, rel_dist, qfalse))
											{
#else
											//racc - if we're suppose to find the closest enemy.
											if (rel_dist < best_dist)
											{
												if (!NPC_EnemyTooFar(newenemy, rel_dist, qfalse))
												{
#endif
													if (check_vis)
													{
														if (NPC_CheckVisibility(newenemy, vis_checks) == min_vis)
														{
#ifdef SP_GAME
															closest_enemy = newenemy;
															best_dist = rel_dist;
														}
													}
													else
													{
														closest_enemy = newenemy;
														best_dist = rel_dist;
#else
															best_dist = rel_dist;
															closest_enemy = newenemy;
													}
												}
													else
													{
														best_dist = rel_dist;
														closest_enemy = newenemy;
													}
#endif
											}
											}
										}
										else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
										{
											if (check_vis)
											{
												if (NPC_CheckVisibility(newenemy,
													CHECK_360 | CHECK_FOV | CHECK_VISRANGE) == VIS_FOV)
												{
#ifdef SP_GAME
													if (num_choices < static_cast<int>(ARRAY_LEN(choice)))
													{
#endif
														choice[num_choices++] = newenemy->s.number;
													}
												}
#ifdef SP_GAME
											}
											else
											{
												if (num_choices < static_cast<int>(ARRAY_LEN(choice)))
												{
#else
												else
												{
#endif
													choice[num_choices++] = newenemy->s.number;
#ifndef SP_GAME
												}
												}
											}
#endif
										}
									}
							}
						}
					}
				}
			}
		}

		if (find_closest && closest_enemy)
		{
			return closest_enemy;
		}

#ifdef SP_GAME
		if (num_choices > 0)
		{
			const int idx = choice[rand() % num_choices];
			return &g_entities[idx];
#else
		if (num_choices)
		{
			return &g_entities[choice[rand() % num_choices]];
#endif
		}

		// Reset for general search
		num_choices = 0;
		best_dist = Q3_INFINITE;
		closest_enemy = NULL;

		for (int entNum = 0; entNum < SHR_num_entities; entNum++)
		{
			newenemy = &g_entities[entNum];

#ifdef SP_GAME
			if (!newenemy || !newenemy->inuse || newenemy == NPC)
			{
				continue;
			}

			if (!(newenemy->client || (newenemy->svFlags & SVF_NONNPC_ENEMY)))
			{
				continue;
			}

			if ((newenemy->flags & FL_NOTARGET) ||
				(newenemy->s.eFlags & EF_NODRAW) ||
				newenemy->health <= 0)
			{
				continue;
			}

			// Team / enemy validation
			if (newenemy->client)
			{
				if (!NPC_ValidEnemy(newenemy))
				{
					continue;
				}
			}
			else
			{
				if (newenemy->noDamageTeam != enemy_team)
				{
					continue;
				}
			}

			// Player allies turning on themselves?
			if (NPC->client->playerTeam == TEAM_PLAYER && enemy_team == TEAM_PLAYER)
			{
				if (newenemy->s.number != 0)
				{
					continue;
				}
			}

			if (newenemy == NPC->lastEnemy)
			{
				continue;
			}
#else
			if (newenemy->client && !(newenemy->flags & FL_NOTARGET) && !(newenemy->s.eFlags & EF_NODRAW))
			{
				if (newenemy->health > 0)
				{
					if (newenemy->client && NPC_ValidEnemy(newenemy)
						|| !newenemy->client && newenemy->alliedTeam == enemy_team)
					{
						//FIXME:  check for range and FOV or vis?
						if (NPCS.NPC->client->playerTeam == NPCTEAM_PLAYER && enemy_team == NPCTEAM_PLAYER)
						{
							//player allies turning on ourselves?  How?
							if (newenemy->s.number >= MAX_CLIENTS)
							{
								//only turn on the player, not other player allies
								continue;
							}
						}

						if (newenemy != NPCS.NPC->lastEnemy)
						{
#endif
							//Make sure we're not just going back and forth here
							if (!SHR_InPVS(newenemy->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin))
							{
								continue;
							}

							if (!NPC_FollowerMayFight(newenemy))
							{
								continue; // he follows the player: too far off or not to be got at (2026-12-21)
							}

							if (SHR_NPCInfo->behaviorState == BS_INVESTIGATE ||
								SHR_NPCInfo->behaviorState == BS_PATROL)
							{
								if (!SHR_NPC->enemy)
								{
									if (!InVisrange(newenemy))
									{
										continue;
									}
									if (NPC_CheckVisibility(newenemy,
										CHECK_360 | CHECK_FOV | CHECK_VISRANGE) != VIS_FOV)
									{
										continue;
									}
								}
							}

							VectorSubtract(closest_to->SHR_currentOrigin, newenemy->SHR_currentOrigin, diff);
							rel_dist = VectorLengthSquared(diff);

							// Hidden logic
							if (newenemy->client && newenemy->client->hiddenDist > 0.0f)
							{
#ifdef SP_GAME
								const float hiddenDistSq = newenemy->client->hiddenDist * newenemy->client->hiddenDist;

								if (rel_dist > hiddenDistSq)
								{
#else
								if (rel_dist > newenemy->client->hiddenDist * newenemy->client->hiddenDist)
								{
#endif
									//out of hidden range
									if (VectorLengthSquared(newenemy->client->hiddenDir))
									{
										//They're only hidden from a certain direction, check

										VectorNormalize(diff);
										const float dot = DotProduct(newenemy->client->hiddenDir, diff);

										if (dot > 0.5f)
										{
											//I'm not looking in the right dir toward them to see them
											continue;
										}

#ifdef SP_GAME
										Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
											"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
											NPC->targetname, newenemy->targetname,
											vtos(newenemy->client->hiddenDir), vtos(diff), dot);
									}
									else
									{
										continue;
									}
								}
								else
								{
									Debug_Printf(debugNPCAI, DEBUG_LEVEL_INFO,
										"%s saw %s trying to hide - hiddenDist %f\n",
										NPC->targetname, newenemy->targetname,
										newenemy->client->hiddenDist);
								}
								}

							if (find_closest)
							{
								if (rel_dist < best_dist &&
									!NPC_EnemyTooFar(newenemy, rel_dist, qfalse))
								{
#else
										Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
											"%s saw %s trying to hide - hiddenDir %s targetDir %s dot %f\n",
											NPCS.NPC->targetname, newenemy->targetname,
											vtos(newenemy->client->hiddenDir), vtos(diff), dot);
								}
									else
									{
										continue;
									}
							}
								else
								{
									Debug_Printf(&d_npcai, DEBUG_LEVEL_INFO,
										"%s saw %s trying to hide - hiddenDist %f\n",
										NPCS.NPC->targetname,
										newenemy->targetname, newenemy->client->hiddenDist);
								}
							}

							if (find_closest)
							{
								if (rel_dist < best_dist
									&& (newenemy->client || rel_dist < 2048.0f)) // (who is no figure: only right next to him, as before)
								{
									if (!NPC_EnemyTooFar(newenemy, rel_dist, qfalse))
									{
#endif
										if (check_vis)
										{
											if (NPC_CheckVisibility(newenemy, vis_checks) == min_vis)
											{
												best_dist = rel_dist;
												closest_enemy = newenemy;
											}
										}
										else
										{
											best_dist = rel_dist;
											closest_enemy = newenemy;
#ifndef SP_GAME
										}
#endif
									}
								}
							}
							else if (!NPC_EnemyTooFar(newenemy, 0, qfalse))
							{
								if (check_vis)
								{
									if (NPC_CheckVisibility(newenemy, CHECK_360 | CHECK_VISRANGE) >= VIS_360)
									{
#ifdef SP_GAME
										if (num_choices < static_cast<int>(ARRAY_LEN(choice)))
										{
#endif
											choice[num_choices++] = newenemy->s.number;
										}
									}
#ifdef SP_GAME
								}
								else
								{
									if (num_choices < static_cast<int>(ARRAY_LEN(choice)))
									{
#else
									else
									{
#endif
										choice[num_choices++] = newenemy->s.number;
									}
									}
								}
							}

#ifdef SP_GAME
						if (find_closest)
						{
#else
						}
						}
					}

			if (find_closest)
			{
				//FIXME: you can pick up an enemy around a corner this way.
				NPCS.NPC->NPC->enemyLastSeenTime = level.time;
#endif
				// NOTE: can pick an enemy around a corner this way (original behaviour)
				return closest_enemy;
			}

			if (!num_choices)
			{
				return NULL;
			}

#ifdef SP_GAME
			const int idx = choice[rand() % num_choices];
			return &g_entities[idx];
#else
			return &g_entities[choice[rand() % num_choices]];
#endif
				}

		gentity_t* NPC_CheckEnemy(const qboolean find_new, const qboolean too_far_ok, const qboolean set_enemy)
		{
			qboolean forcefind_new = qfalse;
			gentity_t* new_enemy = NULL;

			if (SHR_NPC->enemy)
			{
				if (!SHR_NPC->enemy->inuse) //|| SHR_NPC->enemy == SHR_NPC )//wtf?  NPCs should never get mad at themselves!
				{
					if (set_enemy)
					{
						G_ClearEnemy(SHR_NPC);
					}
				}
			}

#ifdef SP_GAME
			if (NPC->svFlags & SVF_IGNORE_ENEMIES)
			{
#else
			if (NPCS.NPC->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
			{
#endif
				//We're ignoring all enemies for now
				if (set_enemy)
				{
					G_ClearEnemy(SHR_NPC);
				}
				return NULL;
			}

			// Kyle does not get new enemies if not close to his leader
#ifdef SP_GAME
			if ((NPC->client->NPC_class == CLASS_KYLE || NPC->client->NPC_class == CLASS_GROGU) &&
				NPC->client->leader &&
				Distance(NPC->client->leader->currentOrigin, NPC->currentOrigin) > 3000)
			{
#else
			if (NPCS.NPC->client->NPC_class == CLASS_KYLE &&
				NPCS.NPC->client->leader &&
				Distance(NPCS.NPC->client->leader->r.currentOrigin, NPCS.NPC->r.currentOrigin) > 3000)
			{
#endif
				if (SHR_NPC->enemy)
				{
					G_ClearEnemy(SHR_NPC);
				}
				return NULL;
			}

			if (SHR_IsLockedEnemy(SHR_NPC))
			{
				//keep this enemy until dead
				if (SHR_NPC->enemy)
				{
#ifdef SP_GAME
					if (!NPC->NPC && !(NPC->svFlags & SVF_NONNPC_ENEMY) || NPC->enemy->health > 0)
					{
#else
					if (!NPCS.NPC->NPC
						&& NPCS.NPC->enemy->s.eType == ET_NPC
						|| NPCS.NPC->enemy->health > 0)
					{
#endif
						//Enemy never had health (a train or info_not_null, etc) or did and is now dead (NPCs, turrets, etc)
						return NULL;
					}
					}
				SHR_ClearLockedEnemy(SHR_NPC);
#ifndef SP_GAME
				NPCS.NPC->r.svFlags &= ~SVF_LOCKEDENEMY;
#endif
				}

			if (SHR_NPC->enemy)
			{
				if (NPC_EnemyTooFar(SHR_NPC->enemy, 0, qfalse))
				{
					if (find_new)
					{
						//See if there is a close one and take it if so, else keep this one
						forcefind_new = qtrue;
					}
					else if (!too_far_ok) //FIXME: don't need this extra bool any more
					{
						if (set_enemy)
						{
							G_ClearEnemy(SHR_NPC);
						}
					}
				}
				else if (!SHR_InPVS(SHR_NPC->SHR_currentOrigin, SHR_NPC->enemy->SHR_currentOrigin))
				{
					//FIXME: should this be a line-of site check?
					//FIXME: a lot of things check PVS AGAIN when deciding whether
					//or not to shoot, redundant!
					//Should we lose the enemy?
					//FIXME: if lose enemy, run lostenemyscript
					if (SHR_NPC->enemy->client && SHR_NPC->enemy->client->hiddenDist)
					{
						//He ducked into shadow while we weren't looking
						//Drop enemy and see if we should search for him
						NPC_LostEnemyDecideChase();
					}
					else
					{
						//If we're not chasing him, we need to lose him
						//NOTE: since we no longer have bStates, really, this logic doesn't work, so never give him up

						/*
						switch( NPCInfo->behaviorState )
						{
						case BS_HUNT_AND_KILL:
							//Okay to lose PVS, we're chasing them
							break;
						case BS_RUN_AND_SHOOT:
						//FIXME: only do this if !(NPCInfo->scriptFlags&SCF_CHASE_ENEMY)
							//If he's not our goalEntity, we're running somewhere else, so lose him
							if ( NPC->enemy != NPCInfo->goalEntity )
							{
								G_ClearEnemy( NPC );
							}
							break;
						default:
							//We're not chasing him, so lose him as an enemy
							G_ClearEnemy( NPC );
							break;
						}
						*/
					}
				}
			}

			if (SHR_NPC->enemy)
			{
				if (SHR_NPC->enemy->health <= 0 || SHR_NPC->enemy->flags & FL_NOTARGET)
				{
					if (set_enemy)
					{
						G_ClearEnemy(SHR_NPC);
					}
				}
			}

			const gentity_t* closest_to = SHR_NPC;
			//FIXME: check your defendEnt, if you have one, see if their enemy is different
			//than yours, or, if they don't have one, pick the closest enemy to THEM?
			if (SHR_NPCInfo->defendEnt)
			{
				//Trying to protect someone
				if (SHR_NPCInfo->defendEnt->health > 0)
				{
					//Still alive, We presume we're close to them, navigation should handle this?
					if (SHR_NPCInfo->defendEnt->enemy)
					{
						//They were shot or acquired an enemy
						if (SHR_NPC->enemy != SHR_NPCInfo->defendEnt->enemy)
						{
							//They have a different enemy, take it!
							new_enemy = SHR_NPCInfo->defendEnt->enemy;
							if (set_enemy)
							{
								G_SetEnemy(SHR_NPC, SHR_NPCInfo->defendEnt->enemy);
							}
						}
					}
					else if (SHR_NPC->enemy == NULL)
					{
						//We don't have an enemy, so find closest to defendEnt
						closest_to = SHR_NPCInfo->defendEnt;
					}
				}
			}

			if (!SHR_NPC->enemy || SHR_NPC->enemy && SHR_NPC->enemy->health <= 0 || forcefind_new)
			{
				//FIXME: NPCs that are moving after an enemy should ignore the can't hit enemy counter- that should only be for NPCs that are standing still
				//NOTE: cantHitEnemyCounter >= 100 means we couldn't hit enemy for a full
				//	10 seconds, so give up.  This means even if we're chasing him, we would
				//	try to find another enemy after 10 seconds (assuming the cantHitEnemyCounter
				//	is allowed to increment in a chasing b_state)
				qboolean foundenemy = qfalse;

				if (!find_new)
				{
					if (set_enemy)
					{
						SHR_NPC->lastEnemy = SHR_NPC->enemy;
						G_ClearEnemy(SHR_NPC);
					}
					return NULL;
				}

				//If enemy dead or unshootable, look for others on out enemy's team
				if (SHR_NPC->client->enemyTeam != SHR_TEAM_NEUTRAL)
				{
					//NOTE:  this only checks vis if can't hit enemy for 10 tries, which I suppose
					//			means they need to find one that in more than just PVS
					//newenemy = NPC_PickEnemy( closestTo, NPC->client->enemyTeam, (NPC->cantHitEnemyCounter > 10), qfalse, qtrue );//3rd parm was (NPC->enemyTeam == TEAM_STARFLEET)
					//For now, made it so you ALWAYS have to check VIS
					new_enemy = NPC_PickEnemy(closest_to, SHR_NPC->client->enemyTeam, qtrue, qfalse, qtrue);
					//3rd parm was (NPC->enemyTeam == TEAM_STARFLEET)
					if (new_enemy)
					{
						foundenemy = qtrue;
						if (set_enemy)
						{
							G_SetEnemy(SHR_NPC, new_enemy);
						}
					}
				}

				{
					if (!foundenemy)
					{
						if (set_enemy)
						{
							SHR_NPC->lastEnemy = SHR_NPC->enemy;
							G_ClearEnemy(SHR_NPC);
						}
					}

					SHR_NPC->cantHitEnemyCounter = 0;
				}
				//FIXME: if we can't find any at all, go into INdependant NPC AI, pursue and kill
			}

			if (SHR_NPC->enemy && SHR_NPC->enemy->client)
			{
#ifdef SP_GAME
				if (NPC->enemy->client->playerTeam
					&& NPC->enemy->client->playerTeam != TEAM_FREE)
				{
					if (NPC->client->playerTeam != NPC->enemy->client->playerTeam
						&& NPC->client->enemyTeam != TEAM_FREE
						&& NPC->client->enemyTeam != NPC->enemy->client->playerTeam)
					{
#else
				if (NPCS.NPC->enemy->client->playerTeam)
				{
					//racc - NPCTEAM_FREE players don't do this.
					if (NPCS.NPC->client->playerTeam != NPCS.NPC->enemy->client->playerTeam
						&& NPCS.NPC->client->enemyTeam != (npcteam_t)TEAM_FREE
						&& NPCS.NPC->client->enemyTeam != NPCS.NPC->enemy->client->playerTeam)
					{
#endif
						//racc - We're not attacking an ally, this isn't a NPCTEAM_FREE enemy,
						//and our enemy is on a team other than our normal enemyTeam.
						//As such, switch our enemyTeam.
						SHR_NPC->client->enemyTeam = SHR_NPC->enemy->client->playerTeam;
					}
				}
					}

			npc_check_speak(SHR_NPC); // (SP)

			return new_enemy;
				}

		/*
		-------------------------
		NPC_ShotEntity
		-------------------------
		*/

		int NPC_ShotEntity(const gentity_t * ent, vec3_t impact_pos)
		{
#ifdef SP_GAME
			if (!NPC || !NPC->client || !ent)
			{
				return ENTITYNUM_NONE;
			}
#endif

			vec3_t muzzle = { 0 };
			vec3_t targ = { 0 };
			trace_t tr = { qfalse };

#ifndef SP_GAME
			if (!NPCS.NPC || !ent)
				return qfalse;
#endif

			// Determine muzzle origin
			if (SHR_NPC->s.weapon == WP_THERMAL)
			{
				// Thermal detonators aim from slightly above the head
				vec3_t angles = { 0 }, forward = { 0 }, end = { 0 };

				CalcEntitySpot(SHR_NPC, SPOT_HEAD, muzzle);

#ifdef SP_GAME
				VectorSet(angles, 0.0f, NPC->client->ps.viewangles[YAW], 0.0f);
#else
				VectorSet(angles, 0, NPCS.NPC->client->ps.viewangles[1], 0);
#endif
				AngleVectors(angles, forward, NULL, NULL);

				VectorMA(muzzle, 8.0f, forward, end);
				end[2] += 24.0f;

				SHR_Trace(&tr, muzzle, vec3_origin, vec3_origin, end,
					SHR_NPC->s.number, MASK_SHOT);

				VectorCopy(tr.endpos, muzzle);
			}
			else
			{
				CalcEntitySpot(SHR_NPC, SPOT_WEAPON, muzzle);
			}

			// Target point
			CalcEntitySpot(ent, SPOT_CHEST, targ);

#ifdef SP_GAME
			// Trace bounding box for blaster-type weapons
			int useSmallBox =
				(NPC->s.weapon == WP_BLASTER ||
					NPC->s.weapon == WP_BLASTER_PISTOL ||
					NPC->s.weapon == WP_DUAL_PISTOL ||
					NPC->s.weapon == WP_DUAL_CLONEPISTOL ||
					NPC->s.weapon == WP_DROIDEKA);

			if (useSmallBox)
			{
				static const vec3_t mins = { -2, -2, -2 };
				static const vec3_t maxs = { 2,  2,  2 };
#else
			// add aim error
			// use weapon instead of specific npc types, although you could add certain npc classes if you wanted
			// (the same guns as in SP, the two pistols too)
			if (NPCS.NPC->s.weapon == WP_BLASTER || NPCS.NPC->s.weapon == WP_BRYAR_PISTOL || NPCS.NPC->s.weapon == WP_DROIDEKA
				|| (NPCS.NPC->s.weapon == WP_JANGO || NPCS.NPC->s.weapon == WP_CLONEPISTOL)
				&& NPCS.NPC->client->ps.eFlags & EF3_DUAL_WEAPONS)
			{
				const vec3_t mins = { -2, -2, -2 };
				const vec3_t maxs = { 2, 2, 2 };
#endif

				SHR_Trace(&tr, muzzle, mins, maxs, targ,
					SHR_NPC->s.number, MASK_SHOT);
			}
			else
			{
				SHR_Trace(&tr, muzzle, NULL, NULL, targ,
					SHR_NPC->s.number, MASK_SHOT);
			}

			// Return impact position if requested
			if (impact_pos)
			{
				//they want to know *where* the hit would be, too
				VectorCopy(tr.endpos, impact_pos);
#ifdef SP_GAME
			}

			// Validate hit index
			if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD)
			{
				return ENTITYNUM_NONE;
#endif
			}
			/* // NPCs should be able to shoot even if the muzzle would be inside their target
				if ( tr.startsolid || tr.allsolid )
				{
					return ENTITYNUM_NONE;
				}
			*/
			return tr.entityNum;
			}

		/*
		NPC_CheckAttack

		Simply checks aggression and returns true or false
		*/

		qboolean NPC_CheckAttack(float scale)
		{
			if (!scale)
				scale = 1.0;

#ifdef SP_GAME
			if (static_cast<float>(NPCInfo->stats.aggression) * scale < Q_flrand(0, 4))
			{
#else
			if ((float)NPCS.NPCInfo->stats.aggression * scale < flrand(0, 4))
			{
#endif
				return qfalse;
			}

			if (SHR_NPCInfo->shotTime > level.time)
				return qfalse;

			return qtrue;
			}

		/*
		NPC_CheckDefend

		Simply checks evasion and returns true or false
		*/

		qboolean NPC_CheckDefend(float scale)
		{
			if (!scale)
				scale = 1.0;

			if ((float)(SHR_NPCInfo->stats.evasion) > Q_flrand(0.0f, 1.0f) * 4 * scale)
				return qtrue;

			return qfalse;
		}

		//NOTE: BE SURE TO CHECK PVS BEFORE THIS!
		qboolean NPC_CheckCanAttack(float attack_scale)
		{
			if (!SHR_NPC || !SHR_NPC->enemy || !SHR_NPC->enemy->inuse)
				return qfalse;

			if (SHR_NPC->enemy->flags & FL_NOTARGET)
				return qfalse;

			if (SHR_NPCInfo->scriptFlags & SCF_DONT_FIRE)
				return qfalse;

			if (attack_scale <= 0.0f)
				attack_scale = 1.0f;

			vec3_t muzzle = { 0 }, enemy_org = { 0 }, delta = { 0 }, angle_to_enemy = { 0 };
			trace_t tr = { qfalse };

			// Get target position (head for accuracy)
			CalcEntitySpot(SHR_NPC->enemy, SPOT_HEAD, enemy_org);
			NPC_AimWiggle(enemy_org);

			// Get muzzle position
			CalcEntitySpot(SHR_NPC, SPOT_WEAPON, muzzle);

			// Direction and distance
			VectorSubtract(enemy_org, muzzle, delta);
			vectoangles(delta, angle_to_enemy);
			float distance = VectorNormalize(delta);

			// Update desired yaw/pitch
			SHR_NPC->NPC->desiredYaw = angle_to_enemy[YAW];
			NPC_UpdateFiringAngles(qfalse, qtrue);

			// Too far?
			if (NPC_EnemyTooFar(SHR_NPC->enemy, distance * distance, qtrue))
				return qfalse;

			// Fire delay?
			if (SHR_client->fireDelay > 0)
			{
				//already waiting for a shot to fire
				SHR_NPC->NPC->desiredPitch = angle_to_enemy[PITCH];
				NPC_UpdateFiringAngles(qtrue, qfalse);
				return qfalse;
			}

			// Visibility check
			SHR_enemyVisibility = NPC_CheckVisibility(SHR_NPC->enemy, CHECK_360 | CHECK_FOV);
			SHR_NPCInfo->enemyLastVisibility = SHR_enemyVisibility;

			if (SHR_enemyVisibility < VIS_FOV)
			{
				// Update pitch even if we can't shoot
				SHR_NPC->NPC->desiredPitch = angle_to_enemy[PITCH];
				NPC_UpdateFiringAngles(qtrue, qfalse);
				return qfalse;
			}

			// In FOV: now check if shot is clean
			vec3_t forward = { 0 }, hitspot = { 0 };
			//are we gonna hit him
			//NEW: use actual forward facing
			AngleVectors(SHR_client->ps.viewangles, forward, NULL, NULL);
			VectorMA(muzzle, distance, forward, hitspot);

			SHR_Trace(&tr, muzzle, NULL, NULL, hitspot,
				SHR_NPC->s.number, MASK_SHOT);

			ShotThroughGlass(&tr, SHR_NPC->enemy, hitspot, MASK_SHOT);

			gentity_t* hitEnt = &g_entities[tr.entityNum];
			int dead_on = (hitEnt == SHR_NPC->enemy);

			// Friendly fire check
			if (!dead_on && hitEnt->client &&
				SHR_NPC->client->playerTeam &&
				hitEnt->client->playerTeam == SHR_NPC->client->playerTeam)
			{
				return qfalse;
			}

			// Explosive safety
			if (!dead_on && hitEnt->health <= 30 && SHR_DIE_IS(hitEnt, ExplodeDeath_Wait))
			{
				vec3_t diff = { 0 };
				VectorSubtract(SHR_NPC->SHR_currentOrigin, hitEnt->SHR_currentOrigin, diff);
				if (VectorLengthSquared(diff) < hitEnt->splashRadius * hitEnt->splashRadius)
					return qfalse;

				attack_scale *= 2.0f;
			}

			// Aim error modelling
			float max_aim_off = 128.0f - 16.0f * (float)SHR_NPCInfo->stats.aim;
			vec3_t diff = { 0 };
			VectorSubtract(hitspot, enemy_org, diff);
			float aim_off = VectorLength(diff);

			if (!dead_on)
			{
				if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off)
				{
					attack_scale *= 0.75f;
					if (aim_off > Q_flrand(0.0f, 1.0f) * max_aim_off)
						return qfalse;
				}
				attack_scale *= (max_aim_off - aim_off + 1.0f) / max_aim_off;
			}

			// Update pitch for final shot
			VectorSubtract(hitspot, muzzle, delta);
			vectoangles(delta, angle_to_enemy);
			SHR_NPC->NPC->desiredPitch = angle_to_enemy[PITCH];
			NPC_UpdateFiringAngles(qtrue, qfalse);

			// Final aggression check: decides if we should shoot
			if (!NPC_CheckAttack(attack_scale))
				return qfalse;

			SHR_enemyVisibility = VIS_SHOOT;
			WeaponThink();
			return qtrue;
		}

		//========================================================================================
		//OLD id-style hunt and kill
		//========================================================================================
		/*
		IdealDistance

		determines what the NPC's ideal distance from it's enemy should
		be in the current situation
		*/
		float IdealDistance(void)
		{
			float ideal = 225 - 20 * SHR_NPCInfo->stats.aggression;
			switch (SHR_NPC->s.weapon)
			{
			case WP_ROCKET_LAUNCHER:
				ideal += 200;
				break;

			case WP_CONCUSSION:
				ideal += 200;
				break;

			case WP_THERMAL:
				ideal += 50;
				break;

			case WP_SABER:
			case WP_BRYAR_PISTOL:
#ifdef SP_GAME
			case WP_SBD_BLASTER:
			case WP_BLASTER_PISTOL:
			case WP_BLASTER:
			case WP_REY:
			case WP_JANGO:
			case WP_DUAL_PISTOL:
			case WP_DUAL_CLONEPISTOL:
			case WP_DROIDEKA:
			case WP_JAWA:
#else
			case WP_BLASTER:
#endif
			default:
				break;
			}

			return ideal;
		}

		/*QUAKED point_combat (0.7 0 0.7) (-20 -20 -24) (20 20 45) DUCK FLEE INVESTIGATE SQUAD LEAN SNIPE
		NPCs in b_state BS_COMBAT_POINT will find their closest empty combat_point

		DUCK - NPC will duck and fire from this point, NOT IMPLEMENTED?
		FLEE - Will choose this point when running
		INVESTIGATE - Will look here if a sound is heard near it
		SQUAD - NOT IMPLEMENTED
		LEAN - Lean-type cover, NOT IMPLEMENTED
		SNIPE - Snipers look for these first, NOT IMPLEMENTED
		*/

		void SP_point_combat(gentity_t * self)
		{
			if (level.numCombatPoints >= MAX_COMBAT_POINTS)
			{
#ifndef FINAL_BUILD
				SHR_Printf(S_COLOR_RED"ERROR:  Too many combat points, limit is %d\n", MAX_COMBAT_POINTS);
#endif
				G_FreeEntity(self);
				return;
			}

			self->s.origin[2] += 0.125;
			G_SetOrigin(self, self->s.origin);
			SHR_LinkEntity(self);

			if (G_CheckInSolid(self, qtrue))
			{
#ifndef FINAL_BUILD
				SHR_Printf(S_COLOR_RED"ERROR: combat point at %s in solid!\n", vtos(self->SHR_currentOrigin));
#endif
			}

			VectorCopy(self->SHR_currentOrigin, level.combatPoints[level.numCombatPoints].origin);

			level.combatPoints[level.numCombatPoints].flags = self->spawnflags;
			level.combatPoints[level.numCombatPoints].occupied = qfalse;

			level.numCombatPoints++;

#ifdef SP_GAME
			SpawnedPoint(self, NAV::PT_COMBATNODE);

			G_FreeEntity(self);
		};
#else
			NAV_NetSpawnedPoint(self, NET_COMBAT_POINT);
			G_FreeEntity(self);
		}
#endif

		void CP_FindCombatPointWaypoints(void)
		{
			for (int i = 0; i < level.numCombatPoints; i++)
			{
#ifdef SP_GAME
				level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin);
				if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
				{
					// JK2 maps: their combat points can sit above or below the nearest node, so allow a node at another height
					level.combatPoints[i].waypoint = NAV::GetNearestNode(level.combatPoints[i].origin, 0, 0, ENTITYNUM_NONE, true);
				}
#else
				level.combatPoints[i].waypoint = NAV_FindClosestWaypointForPoint2(level.combatPoints[i].origin);
#endif
#ifndef FINAL_BUILD
				if (level.combatPoints[i].waypoint == WAYPOINT_NONE)
				{
#ifdef SP_GAME
					// as JK2: a warning, not an assert / shutdown (a combat point without a waypoint is only used by the
					// clear-path checks)
					gi.Printf(S_COLOR_YELLOW"WARNING: Combat Point at %s has no waypoint\n", vtos(level.combatPoints[i].origin));
#else
					Com_Printf(S_COLOR_RED"ERROR: Combat Point at %s has no waypoint!\n", vtos(level.combatPoints[i].origin));
#endif
				}
#endif
			}
		}

		/*
		-------------------------
		NPC_CollectCombatPoints
		-------------------------
		*/
#ifdef SP_GAME
		using combatPoint_m = std::map<float, int>;

		static int NPC_CollectCombatPoints(const vec3_t origin, const float radius, combatPoint_m & points, const int flags)
		{
			const float radius_sqr = radius * radius;
			float distance = 0.0f;
#else
		typedef struct combatPt_s
		{
			float dist;
			int index;
		} combatPt_t;

		// (2026-12-22) as in SP: only the points that are what is asked for (a duck / flee point was left out when it was wanted, a
		// sniper spot not asked for at all), the nearest one first
		static int NPC_CollectCombatPoints(const vec3_t origin, const float radius, combatPt_t * points,
			const int flags)
		{
			const float radius_sqr = radius * radius;
			int numPoints = 0;
#endif

			//Collect all nearest
			for (int i = 0; i < level.numCombatPoints; i++)
			{
#ifdef SP_GAME
				//Must be vacant
				if (level.combatPoints[i].occupied == static_cast<int>(qtrue))
					continue;
#else
				float distance = 0.0f;
				int slot = 0;

				//Must be vacant
				if (level.combatPoints[i].occupied == qtrue)
					continue;
#endif

				//If we want a duck space, make sure this is one
				if (flags & CP_DUCK && !(level.combatPoints[i].flags & CPF_DUCK))
					continue;

				//If we want a flee point, make sure this is one
				if (flags & CP_FLEE && !(level.combatPoints[i].flags & CPF_FLEE))
					continue;

				//If we want a snipe point, make sure this is one
				if (flags & CP_SNIPE && !(level.combatPoints[i].flags & CPF_SNIPE))
					continue;

				///Make sure this is an investigate combat point
				if (flags & CP_INVESTIGATE && level.combatPoints[i].flags & CPF_INVESTIGATE)
					continue;

				//Squad points are only valid if we're looking for them
				if (level.combatPoints[i].flags & CPF_SQUAD && (flags & CP_SQUAD) == qfalse)
					continue;

#ifdef SP_GAME
				if (flags & CP_NO_PVS)
				{
					//must not be within PVS of mu current origin
					if (gi.inPVS(origin, level.combatPoints[i].origin))
					{
						continue;
					}
				}
#endif

				if (flags & CP_HORZ_DIST_COLL)
				{
					distance = DistanceHorizontalSquared(origin, level.combatPoints[i].origin);
				}
				else
				{
					distance = DistanceSquared(origin, level.combatPoints[i].origin);
				}

#ifdef SP_GAME
				if (distance < radius_sqr)
				{
					//Using a map will sort nearest automatically
					points[distance] = i;
				}
			}

			return points.size();
#else
				if (distance >= radius_sqr)
				{
					continue;
				}

				if (flags & CP_NO_PVS)
				{
					//must not be within PVS of mu current origin
					if (trap->InPVS(origin, level.combatPoints[i].origin))
					{
						continue;
					}
				}

				//sort it in, nearest first
				for (slot = numPoints; slot > 0 && points[slot - 1].dist > distance; slot--)
				{
					points[slot] = points[slot - 1];
				}
				points[slot].dist = distance;
				points[slot].index = i;
				numPoints++;
		}

			return numPoints;
#endif
		}

#ifdef SP_GAME
		/*
		-------------------------
		NPC_FindCombatPoint
		-------------------------
		*/

		constexpr auto MIN_AVOID_DISTANCE = 128;
#else
		/*
		-------------------------
		NPC_FindCombatPoint

		(2026-12-22) As in SP: dest_position is the place the points are looked for around (nearest first), and what "cover",
		"approach", "retreat", "flank" and "avoid the enemy" mean is measured against the enemy. It used to take dest_position for the
		enemy's place, but all callers pass what SP passes, mostly the NPC's own place: cover was a point out of sight of where he
		stood himself, "approach" found nothing at all, and the points came in the order of the map.
		-------------------------
		*/

#define MIN_AVOID_DISTANCE			128
#endif
#define MIN_AVOID_DISTANCE_SQUARED	( MIN_AVOID_DISTANCE * MIN_AVOID_DISTANCE )
#ifdef SP_GAME
		constexpr auto CP_COLLECT_RADIUS = 512.0f;

		int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoid_position, vec3_t dest_position, const int flags,
			float avoid_dist, const int ignore_point)
		{
			combatPoint_m points;

			constexpr int best = -1; //, cost, bestCost = Q3_INFINITE, waypoint = WAYPOINT_NONE, destWaypoint = WAYPOINT_NONE;
			trace_t tr = { qfalse };
			float coll_rad = CP_COLLECT_RADIUS;
			vec3_t enemyPosition = { 0 };
#else
#define	CP_COLLECT_RADIUS			512.0f

		int NPC_FindCombatPoint(const vec3_t position, const vec3_t avoid_position, vec3_t dest_position,
			const int flags, const float avoidDist, const int ignore_point)
		{
			static combatPt_t points[MAX_COMBAT_POINTS]; // (the game runs on one thread)
			gentity_t* best = NPCS.NPC->enemy;
#endif
			const float vis_range_sq = SHR_NPCInfo->stats.visrange * SHR_NPCInfo->stats.visrange;
			const SHR_bool use_horiz_dist = SHR_NPC->s.weapon == WP_THERMAL || flags & CP_HORZ_DIST_COLL;

#ifdef SP_GAME
			if (NPC->enemy)
			{
				VectorCopy(NPC->enemy->currentOrigin, enemyPosition);
#else
			const float avoid_dist = avoidDist <= 0 ? MIN_AVOID_DISTANCE_SQUARED : avoidDist * avoidDist;
			float coll_rad = CP_COLLECT_RADIUS;
			float dist_sq_npc_to_enemy = 0.0f, dist_sq_npc_to_enemy_check = 0.0f;
			int waypoint = WAYPOINT_NONE;
			vec3_t enemyPosition = { 0 };
			trace_t tr = { 0 };

			if (best)
			{
				VectorCopy(best->r.currentOrigin, enemyPosition);
#endif
			}
			else if (avoid_position)
			{
				VectorCopy(avoid_position, enemyPosition);
			}
#ifdef SP_GAME
			else if (dest_position)
			{
#else
			else
			{
#endif
				VectorCopy(dest_position, enemyPosition);
			}
#ifdef SP_GAME
		else
		{
			VectorCopy(NPC->currentOrigin, enemyPosition);
		}

		if (avoid_dist <= 0)
		{
			avoid_dist = MIN_AVOID_DISTANCE_SQUARED;
		}
		else
		{
			avoid_dist *= avoid_dist;
#else
			dist_sq_npc_to_enemy = DistanceSquared(NPCS.NPC->r.currentOrigin, enemyPosition);
			dist_sq_npc_to_enemy_check = use_horiz_dist ? DistanceHorizontalSquared(NPCS.NPC->r.currentOrigin, enemyPosition) : dist_sq_npc_to_enemy;

			if (flags & CP_HAS_ROUTE)
			{
				//going to be doing macro nav tests
				if (NPCS.NPC->waypoint == WAYPOINT_NONE)
				{
					waypoint = NAV_GetNearestNode(NPCS.NPC, NPCS.NPC->lastWaypoint);
				}
				else
				{
					waypoint = NPCS.NPC->waypoint;
				}
#endif
			}

			//Collect our nearest points
			if (flags & CP_NO_PVS || flags & CP_TRYFAR)
			{
				//much larger radius since most will be dropped?
				coll_rad = CP_COLLECT_RADIUS * 4;
			}
#ifdef SP_GAME
			NPC_CollectCombatPoints(dest_position, coll_rad, points, flags); //position

			for (const auto& point : points)
			{
				const int i = point.second;

				//Must not be one we want to ignore
				if (i == ignore_point)
				{
					continue;
				}
#else
			const int numPoints = NPC_CollectCombatPoints(dest_position, coll_rad, points, flags);

			for (int j = 0; j < numPoints; j++)
			{
				const int i = points[j].index;
#endif

				//Get some distances for reasoning
				//distSqPointToNPC		= (*cpi).first;

				float dist_sq_point_to_enemy = DistanceSquared(level.combatPoints[i].origin, enemyPosition);
#ifdef SP_GAME
				float dist_sq_point_to_enemy_horiz = DistanceHorizontalSquared(level.combatPoints[i].origin, enemyPosition);
				const float dist_sq_point_to_enemy_check = use_horiz_dist
					? dist_sq_point_to_enemy_horiz
					: dist_sq_point_to_enemy;

				float dist_sq_npc_to_enemy = DistanceSquared(NPC->currentOrigin, enemyPosition);
				float dist_sq_npc_to_enemy_horiz = DistanceHorizontalSquared(NPC->currentOrigin, enemyPosition);
				const float dist_sq_npc_to_enemy_check = use_horiz_dist ? dist_sq_npc_to_enemy_horiz : dist_sq_npc_to_enemy;

				//Ignore points that are farther than currently located
				if (flags & CP_APPROACH_ENEMY && dist_sq_point_to_enemy_check > dist_sq_npc_to_enemy_check)
				{
					continue;
				}

				//Ignore points that are closer than currently located
				if (flags & CP_RETREAT && dist_sq_point_to_enemy_check < dist_sq_npc_to_enemy_check)
				{
					continue;
				}

				//Ignore points that are out of vis range
				if (flags & CP_CLEAR && dist_sq_point_to_enemy_check > vis_range_sq)
				{
					continue;
				}

				//Avoid this position?
				if (avoid_position && !(flags & CP_AVOID_ENEMY) && flags & CP_AVOID && DistanceSquared(
					level.combatPoints[i].origin, avoid_position) < avoid_dist)
				{
					continue;
				}

				//We want a point on other side of the enemy from current pos
				if (flags & CP_FLANK)
				{
					vec3_t e_dir2_cp = { 0 };
					vec3_t e_dir2_me = { 0 };
#else
				const float dist_sq_point_to_enemy_check = use_horiz_dist ? DistanceHorizontalSquared(level.combatPoints[i].origin, enemyPosition) : dist_sq_point_to_enemy;

				//Must not be one we want to ignore
				if (i == ignore_point)
					continue;

				//Ignore points that are farther from the enemy than where we are
				if (flags & CP_APPROACH_ENEMY && dist_sq_point_to_enemy_check > dist_sq_npc_to_enemy_check)
					continue;

				//Ignore points that are closer to the enemy than where we are
				if (flags & CP_RETREAT && dist_sq_point_to_enemy_check < dist_sq_npc_to_enemy_check)
					continue;

				//Ignore points we could not shoot him from
				if (flags & CP_CLEAR && dist_sq_point_to_enemy_check > vis_range_sq)
					continue;

				//Avoid this position?
				if (avoid_position && !(flags & CP_AVOID_ENEMY) && flags & CP_AVOID
					&& DistanceSquared(level.combatPoints[i].origin, avoid_position) < avoid_dist)
					continue;

				//We want a point on other side of the enemy from current pos
				if (flags & CP_FLANK)
				{
					vec3_t e_dir2_me = { 0 }, e_dir2_cp = { 0 };
#endif
					VectorSubtract(position, enemyPosition, e_dir2_me);
					VectorNormalize(e_dir2_me);

					VectorSubtract(level.combatPoints[i].origin, enemyPosition, e_dir2_cp);
					VectorNormalize(e_dir2_cp);

#ifdef SP_GAME
					const float dot_to_cp = DotProduct(e_dir2_me, e_dir2_cp);

					//Not far enough behind enemy from current pos
					if (dot_to_cp >= 0.4)
					{
						continue;
					}
				}

				//we must have a route to the combat point
				if (flags & CP_HAS_ROUTE && !NAV::InSameRegion(NPC, level.combatPoints[i].origin))
				{
					continue;
				}

				//See if we're trying to avoid our enemy
				if (flags & CP_AVOID_ENEMY)
				{
					//Can't be too close to the enemy
					if (dist_sq_point_to_enemy < avoid_dist)
					{
						continue;
					}

					// otherwise, if currently safe and the path is not safe, ignore this point
					if (dist_sq_npc_to_enemy > avoid_dist &&
						!NAV::SafePathExists(position, level.combatPoints[i].origin, enemyPosition, avoid_dist))
					{
						continue;
					}
#else
					//Not far enough behind enemy from current pos
					if (DotProduct(e_dir2_me, e_dir2_cp) >= 0.4f)
						continue;
				}

				//See if we're trying to avoid our enemy
				if (flags & CP_AVOID_ENEMY)
				{
					//Can't be too close to the enemy
					if (dist_sq_point_to_enemy < avoid_dist)
						continue;

					// otherwise, if currently safe and the path is not safe, ignore this point
					if (dist_sq_npc_to_enemy > avoid_dist
						&& !NAV_SafePathExists(position, level.combatPoints[i].origin, enemyPosition, sqrtf(avoid_dist)))
						continue;
#endif
				}

				//Okay, now make sure it's not blocked
				SHR_Trace(&tr, level.combatPoints[i].origin, SHR_NPC->SHR_mins, SHR_NPC->SHR_maxs, level.combatPoints[i].origin, SHR_NPC->s.number,
					SHR_NPC->clipmask);
				if (tr.allsolid || tr.startsolid)
				{
					continue;
				}

#ifdef SP_GAME
				if (NPC->enemy)
				{
#else
				if (best)
				{
#endif
					// Ignore Points That Do Not Have A Clear LOS To The Player
					if (flags & CP_CLEAR)
					{
						vec3_t weapon_offset = { 0 };
						CalcEntitySpot(SHR_NPC, SPOT_WEAPON, weapon_offset);
						VectorSubtract(weapon_offset, SHR_NPC->SHR_currentOrigin, weapon_offset);
						VectorAdd(weapon_offset, level.combatPoints[i].origin, weapon_offset);

#ifdef SP_GAME
						if (NPC_ClearLOS(weapon_offset, NPC->enemy) == qfalse)
						{
							continue;
						}
					}

					// Ignore points that are not behind cover
					if (flags & CP_COVER && NPC_ClearLOS(level.combatPoints[i].origin, NPC->enemy) == qtrue)
					{
						continue;
					}
				}

				//they are sorted by this distance, so the first one to get this far is the closest
				return i;
				}

			return best;
#else
						if (NPC_ClearLOS3(weapon_offset, best) == qfalse)
						{
							continue;
						}
				}

					//Need cover from him there
					if (flags & CP_COVER && NPC_ClearLOS3(level.combatPoints[i].origin, best) == qtrue)
					{
						continue;
					}
			}

				//we must have a route to the combat point
				if (flags & CP_HAS_ROUTE)
				{
					if (waypoint == WAYPOINT_NONE || level.combatPoints[i].waypoint == WAYPOINT_NONE || trap->
						Nav_GetBestNodeAltRoute2(waypoint, level.combatPoints[i].waypoint, NODE_NONE) ==
						WAYPOINT_NONE)
					{
						//can't possibly have a route to any OR can't possibly have a route to this one OR don't have a route to this one
						if (!NAV_ClearPathToPoint(NPCS.NPC, NPCS.NPC->r.mins, NPCS.NPC->r.maxs,
							level.combatPoints[i].origin, NPCS.NPC->clipmask,
							ENTITYNUM_NONE))
						{
							//don't even have a clear straight path to this one
							continue;
						}
					}
				}

				//they are sorted by the distance, so the first one to get this far is the closest
				return i;
			}

			return -1;
#endif
		}

		int NPC_FindCombatPointRetry(const vec3_t position,
			const vec3_t avoid_position,
			vec3_t dest_position,
			int* cp_flags,
			const float avoid_dist,
			const int ignore_point)
		{
			//racc - keeps reattempting to find a combat point by removing point flag requirement
			int cp = NPC_FindCombatPoint(position,
				avoid_position,
				dest_position,
				*cp_flags,
				avoid_dist,
				ignore_point);
			while (cp == -1 && (*cp_flags & ~CP_HAS_ROUTE) != CP_ANY)
			{
				//start "OR"ing out certain flags to see if we can find *any* point
				if (*cp_flags & CP_INVESTIGATE)
				{
					//don't need to investigate
					*cp_flags &= ~CP_INVESTIGATE;
				}
				else if (*cp_flags & CP_SQUAD)
				{
					//don't need to stick to squads
					*cp_flags &= ~CP_SQUAD;
				}
				else if (*cp_flags & CP_DUCK)
				{
					//don't need to duck
					*cp_flags &= ~CP_DUCK;
				}
				else if (*cp_flags & CP_NEAREST)
				{
					//don't need closest one to me
					*cp_flags &= ~CP_NEAREST;
				}
				else if (*cp_flags & CP_FLANK)
				{
					//don't need to flank enemy
					*cp_flags &= ~CP_FLANK;
				}
				else if (*cp_flags & CP_SAFE)
				{
					//don't need one that hasn't been shot at recently
					*cp_flags &= ~CP_SAFE;
				}
				else if (*cp_flags & CP_CLOSEST)
				{
					//don't need to get closest to enemy
					*cp_flags &= ~CP_CLOSEST;
					//but let's try to approach at least
					*cp_flags |= CP_APPROACH_ENEMY;
				}
				else if (*cp_flags & CP_APPROACH_ENEMY)
				{
					//don't need to approach enemy
					*cp_flags &= ~CP_APPROACH_ENEMY;
				}
				else if (*cp_flags & CP_COVER)
				{
					//don't need cover
					*cp_flags &= ~CP_COVER;
					//but let's pick one that makes us duck
					//*cpFlags |= CP_DUCK;
				}
				//	else if ( *cpFlags & CP_CLEAR )
				//	{//don't need a clear shot to enemy
				//		*cpFlags &= ~CP_CLEAR;
				//	}
				//	Never Give Up On Avoiding The Enemy
				//	else if ( *cpFlags & CP_AVOID_ENEMY )
				//	{//don't need to avoid enemy
				//		*cpFlags &= ~CP_AVOID_ENEMY;
				//	}
				else if (*cp_flags & CP_RETREAT)
				{
					//don't need to retreat
					*cp_flags &= ~CP_RETREAT;
				}
				else if (*cp_flags & CP_FLEE)
				{
					//don't need to flee
					*cp_flags &= ~CP_FLEE;
					//but at least avoid enemy and pick one that gives cover
					*cp_flags |= CP_COVER | CP_AVOID_ENEMY;
				}
				else if (*cp_flags & CP_AVOID)
				{
					//okay, even pick one right by me
					*cp_flags &= ~CP_AVOID;
				}
				else if (*cp_flags & CP_SHORTEST_PATH)
				{
					//okay, don't need the one with the shortest path
					*cp_flags &= ~CP_SHORTEST_PATH;
				}
				else
				{
					//screw it, we give up!
					return -1;
					/*
					if ( *cpFlags & CP_HAS_ROUTE )
					{//NOTE: this is really an absolute worst case scenario - will go to the first cp on the map!
						*cpFlags &= ~CP_HAS_ROUTE;
					}
					else
					{//NOTE: this is really an absolute worst case scenario - will go to the first cp on the map!
						*cpFlags = CP_ANY;
					}
					*/
				}
				//now try again
				cp = NPC_FindCombatPoint(position,
					avoid_position,
					dest_position,
					*cp_flags,
					avoid_dist,
					ignore_point);
			}
			return cp;
		}

		/*
		-------------------------
		NPC_ReserveCombatPoint
		-------------------------
		*/

		qboolean NPC_ReserveCombatPoint(const int combat_point_id)
		{
			// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
			if (combat_point_id < 0 || combat_point_id >= level.numCombatPoints)
				return qfalse;

			//Make sure it's not already occupied
			if (level.combatPoints[combat_point_id].occupied)
				return qfalse;

			//Reserve it
			level.combatPoints[combat_point_id].occupied = qtrue;

			return qtrue;
		}

		/*
		-------------------------
		NPC_FreeCombatPoint
		-------------------------
		*/

		qboolean NPC_FreeCombatPoint(const int combat_point_id, const qboolean failed)
		{
			if (failed)
			{
				//remember that this one failed for us
				SHR_NPCInfo->lastFailedCombatPoint = combat_point_id;
			}
			// -1 means "no combat point" and is passed in by many callers; valid IDs are 0..numCombatPoints-1
			if (combat_point_id < 0 || combat_point_id >= level.numCombatPoints)
				return qfalse;

			//Make sure it's currently occupied
			if (level.combatPoints[combat_point_id].occupied == qfalse)
				return qfalse;

			//Free it
			level.combatPoints[combat_point_id].occupied = qfalse;

			return qtrue;
		}

		/*
		-------------------------
		NPC_SetCombatPoint
		-------------------------
		*/

		qboolean NPC_SetCombatPoint(const int combat_point_id)
		{
			//Don't set if we're already set to this combatpoint.
			if (combat_point_id == SHR_NPCInfo->combatPoint)
			{
				return qtrue;
			}

			//Free a combat point if we already have one
			if (SHR_NPCInfo->combatPoint != -1)
			{
				NPC_FreeCombatPoint(SHR_NPCInfo->combatPoint, qfalse);
			}

			if (NPC_ReserveCombatPoint(combat_point_id) == qfalse)
				return qfalse;

			SHR_NPCInfo->combatPoint = combat_point_id;

			return qtrue;
		}

		extern qboolean CheckItemCanBePickedUpByNPC(const gentity_t * item, const gentity_t * pickerupper);

		gentity_t* NPC_SearchForWeapons(void)
		{
			gentity_t* best_found = NULL;
			float best_dist = Q3_INFINITE;

			for (int i = 0; i < SHR_num_entities; i++)
			{
#ifdef SP_GAME
				if (!PInUse(i))
					continue;
#else
				if (!g_entities[i].inuse)
					continue;
#endif

				gentity_t* found = &g_entities[i];

				//FIXME: Also look for ammo_racks that have weapons on them?
				if (found->s.eType != ET_ITEM)
				{
					continue;
				}
				if (found->item->giType != IT_WEAPON)
				{
					continue;
				}
				if (found->s.eFlags & EF_NODRAW)
				{
					continue;
				}
				if (CheckItemCanBePickedUpByNPC(found, SHR_NPC))
				{
					if (SHR_InPVS(found->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin))
					{
						const float dist = DistanceSquared(found->SHR_currentOrigin, SHR_NPC->SHR_currentOrigin);
						if (dist < best_dist)
						{
#ifdef SP_GAME
							if (NAV::InSameRegion(NPC, found))
							{
#else
							if (!trap->Nav_GetBestPathBetweenEnts(
								(sharedEntity_t*)NPCS.NPC, (sharedEntity_t*)found,
								NF_CLEAR_PATH)
								|| trap->Nav_GetBestNodeAltRoute2(
									NPCS.NPC->waypoint, found->waypoint, NODE_NONE) ==
								WAYPOINT_NONE)
							{
								//can't possibly have a route to any OR can't possibly have a route to this one OR don't have a route to this one
								if (NAV_ClearPathToPoint(NPCS.NPC, NPCS.NPC->r.mins, NPCS.NPC->r.maxs,
									found->r.currentOrigin, NPCS.NPC->clipmask,
									ENTITYNUM_NONE))
								{
									//have a clear straight path to this one
									best_dist = dist;
									best_found = found;
								}
							}
							else
							{
#endif
								//can nav to it
								best_dist = dist;
								best_found = found;
							}
							}
						}
					}
				}

			return best_found;
			}

		static void NPC_SetPickUpGoal(gentity_t * found_weap)
		{
			vec3_t org = { 0 };

			VectorCopy(found_weap->SHR_currentOrigin, org);
			org[2] += 24 - found_weap->SHR_mins[2] * -1; //adjust the origin so that I am on the ground
			NPC_SetMoveGoal(SHR_NPC, org, found_weap->SHR_maxs[0] * 0.75, qfalse, -1, found_weap);
			SHR_NPCInfo->tempGoal->waypoint = found_weap->waypoint;
			SHR_NPCInfo->tempBehavior = BS_DEFAULT;
			SHR_NPCInfo->squadState = SQUAD_TRANSITION;
		}

		void NPC_CheckGetNewWeapon(void)
		{
#ifdef SP_GAME
			if (NPC->client
				&& !G_CanPickUpWeapons(NPC))
			{
				//this NPC can't pick up weapons...
				return;
			}
#endif
			if (SHR_NPC->s.weapon == WP_NONE && SHR_NPC->enemy)
			{
				//if running away because dropped weapon...
				if (SHR_NPCInfo->goalEntity
					&& SHR_NPCInfo->goalEntity == SHR_NPCInfo->tempGoal
					&& SHR_NPCInfo->goalEntity->enemy
					&& !SHR_NPCInfo->goalEntity->enemy->inuse)
				{
					//maybe was running at a weapon that was picked up
					NPC_ClearGoal();
					SHR_TaskIDComplete(SHR_NPC, TID_MOVE_NAV);
				}
				if (TIMER_Done(SHR_NPC, "panic") && SHR_NPCInfo->goalEntity == NULL)
				{
#ifdef SP_GAME
					//need a weapon, any lying around?
					gentity_t* found_weap = NPC_SearchForWeapons();
					if (found_weap)
					{
						NPC_SetPickUpGoal(found_weap);
					}
#endif
					//need a weapon, any lying around?
					//gentity_t* foundWeap = NPC_SearchForWeapons();
					//if (foundWeap)
					//{//try to nav to it
					//	NPC_SetPickUpGoal(foundWeap);
					//}
				}
			}
		}

		void NPC_AimAdjust(const int change)
		{
			if (!TIMER_Exists(SHR_NPC, "aimDebounce"))
			{
				const int debounce = 500 + (3 - SHR_SPSKILL) * 100;
				TIMER_Set(SHR_NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
				return;
			}
			if (TIMER_Done(SHR_NPC, "aimDebounce"))
			{
				SHR_NPCInfo->currentAim += change;
				if (SHR_NPCInfo->currentAim > SHR_NPCInfo->stats.aim)
				{
					//can never be better than max aim
					SHR_NPCInfo->currentAim = SHR_NPCInfo->stats.aim;
				}
				else if (SHR_NPCInfo->currentAim < -30)
				{
					//can never be worse than this
					SHR_NPCInfo->currentAim = -30;
				}

				const int debounce = 500 + (3 - SHR_SPSKILL) * 100;
				TIMER_Set(SHR_NPC, "aimDebounce", Q_irand(debounce, debounce + 1000));
			}
		}

		void G_AimSet(const gentity_t * self, const int aim)
		{
			if (self->NPC)
			{
				self->NPC->currentAim = aim;

				const int debounce = 500 + (3 - SHR_SPSKILL) * 100;
				TIMER_Set(self, "aimDebounce", Q_irand(debounce, debounce + 1000));
			}
		}