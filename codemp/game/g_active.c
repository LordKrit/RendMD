/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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
///								    https://www.moddb.com/mods/movie-duels											            ///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "g_local.h"
#include "g_things.h"
extern float BG_WaterDeathFrame(const playerState_t* ps, const animation_t* anims);	// bg_panimate.c
#include "bg_saga.h"
#include "g_pazaak.h"
#include <qcommon/q_shared.h>
#include "bg_public.h"
#include <assert.h>
#include "b_public.h"
#include <math.h>
#include "bg_vehicles.h"
#include <string.h>
#include "bg_weapons.h"
#include "g_public.h"
#include "anims.h"
#include "surfaceflags.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_math.h>
#include "teams.h"
#include <stdlib.h>

extern void player_Cloak(gentity_t* self);
extern void G_SaberRiposteUpdate(gentity_t* ent); // w_saberblocking.c: riposte window / swing timers (g_saberPerfectParry, 2026-11-09)
extern qboolean WP_SaberPerfectBlockPress(const gentity_t* ent, int window); // w_saberblocking.c: perfect block mash lockout (2026-11-10)
extern void Jedi_Cloak(gentity_t* self);
extern void Jedi_Decloak(gentity_t* self);
extern int IsPressingKickButton(const gentity_t* self);
extern qboolean PM_SaberInTransition(int move);
qboolean PM_SaberInStart(int move);
qboolean PM_SaberInReturn(int move);
extern qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);
extern qboolean BG_SprintAnim(int anim);
extern void Weapon_GrapplingHook_Fire(gentity_t* ent);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern qboolean BG_InSlowBounce(const playerState_t* ps);
extern qboolean PM_SaberInBrokenParry(int move);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern void Player_CheckBurn(const gentity_t* self);
extern void Player_CheckFreeze(const gentity_t* self);
extern void bg_reduce_blaster_mishap_level_advanced(playerState_t* ps);
extern qboolean manual_saberblocking(const gentity_t* defender);
extern float manual_running_and_saberblocking(const gentity_t* defender);
extern qboolean manual_meleeblocking(const gentity_t* defender);
extern qboolean manual_melee_dodging(const gentity_t* defender);
extern qboolean PM_SaberInAttackPure(int move);
extern int IsPressingDashButton(const gentity_t* self);
extern void ForceSpeedDash(gentity_t* self);
extern void ForceSpeedHop(gentity_t* self);
static qboolean s_dashHeld[MAX_CLIENTS]; // the dash button is still held since the last dash (one dash per press)
extern qboolean PM_StandingAnim(int anim);
extern qboolean PM_InKnockDownOnly(int anim);
extern qboolean PM_SaberInTransitionAny(int move);
extern qboolean PM_SaberInMassiveBounce(const int anim);
extern qboolean PM_Saberinstab(int move);
extern float manual_npc_saberblocking(const gentity_t* defender);
extern qboolean WP_NPCCinematicNoBlock(const gentity_t* ent);
extern float Manual_NPCKickAbsorbing(const gentity_t* defender);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
qboolean WP_SaberStyleValidForSaber(const saberInfo_t* saber1, const saberInfo_t* saber2, const int saberHolstered, const int saberAnimLevel);
extern qboolean PM_SaberInBashedAnim(int anim);
extern qboolean WP_SaberDisarmed(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
extern qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
extern qboolean BG_SaberSprintAnim(int anim);
extern qboolean BG_WeaponSprintAnim(int anim);
extern void Sphereshield_On(gentity_t* self);
extern void Sphereshield_Off(gentity_t* self);
extern qboolean IsSurrendering(const gentity_t* self);
extern qboolean in_camera;
extern qboolean player_locked;
extern char cinematicSkipScript[1024];
extern qboolean skippingCutscene;
extern int g_cameraStartTime;
extern void G_CameraSkip(gentity_t* ent);
extern void G_CameraSkipThink(void);
extern qboolean G_CameraSkipped(void);
extern qboolean inGameCinematic;
extern qboolean G_MissionSkipsCutscenes(void);
extern qboolean G_MissionAutoSkip(void);
extern qboolean G_MissionFastSkip(void);
extern void G_MissionCutsceneSkip(void);
extern qboolean G_IsMission(void);
extern qboolean G_MissionInCutscene(void);
extern void G_MissionGatherThink(void);

static void P_SetTwitchInfo(gclient_t* client)
{
	client->ps.painTime = level.time;
	client->ps.painDirection ^= 1;
}

/*
-------------------------
Looking through another entity and steering it (the script command SET_VIEWENTITY, SP's G_SetViewEntity)

kejim_base: the console that lets the player drive the mouse droid through the vent to open a door; doom_comm: the R5
droids. ps.viewEntity is that entity. The client draws the view from it (cg_view.c), the server also sends what can be
seen from there (sv_snapshot.cpp), and an NPC moves by this player's keys and mouse (ClientThink_real) while he himself
stands still. As SP: jump or block ends it for a droid (one that cannot jump and does not fly), block for the others.

The mouse: the NPC's view angles are the player's command angles plus the NPC's delta_angles, as for any client. The
player's own delta_angles are kept the same as the NPC's, so his client can turn the view with the mouse at once, and
his body keeps looking where it looked (viewEntityAngles) by command angles made for that.
-------------------------
*/
gentity_t* G_ViewEntityController(const gentity_t* self)
{
	// the player who looks through this entity (SP: the one player), NULL = nobody
	if (!self || self->s.number < MAX_CLIENTS)
	{
		return NULL;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];

		if (player->inuse && player->client && player->client->pers.connected == CON_CONNECTED
			&& player->client->ps.viewEntity == self->s.number)
		{
			return player;
		}
	}
	return NULL;
}

void G_ViewEntityGhostEnd(gentity_t* self);

qboolean G_ClearViewEntity(gentity_t* ent)
{
	if (!ent || !ent->client || !ent->client->ps.viewEntity)
	{
		return qfalse;
	}

	if (ent->client->ps.viewEntity > 0 && ent->client->ps.viewEntity < ENTITYNUM_WORLD)
	{
		gentity_t* viewEntity = &g_entities[ent->client->ps.viewEntity];

		if (viewEntity->inuse && viewEntity->client && viewEntity->NPC)
		{
			// it goes on by itself from how it stands now (level again)
			vec3_t angles = { 0 };

			angles[YAW] = viewEntity->client->ps.viewangles[YAW];
			viewEntity->NPC->controlledTime = 0;
			SetClientViewAngle(viewEntity, angles);
			G_SetAngles(viewEntity, angles);
			VectorCopy(angles, viewEntity->NPC->lastPathAngles);
			viewEntity->NPC->desiredYaw = angles[YAW];
			viewEntity->NPC->desiredPitch = 0;
		}
		// he looks where he looked before (the delta was the entity's; viewEntityCmd is his last own command)
		for (int i = 0; i < 3; i++)
		{
			ent->client->ps.delta_angles[i] = ANGLE2SHORT(ent->client->viewEntityAngles[i])
				- ent->client->viewEntityCmd.angles[i];
		}
		VectorCopy(ent->client->viewEntityAngles, ent->s.angles);
		VectorCopy(ent->client->viewEntityAngles, ent->client->ps.viewangles);
	}
	ent->client->ps.viewEntity = 0;
	G_ViewEntityGhostEnd(ent); // (2026-12-17: solid again when nobody stands in him)
	return qtrue;
}

/*
-------------------------
The body of a player who steers an NPC (Jace 2026-12-17, doom_comm: the one who pressed the droid button stood frozen in
front of it, the others could not reach the button). While he steers it his body stands a step back from where he
stood (if the floor behind him is free), other players and NPCs walk through it and the use key reaches past it
(CONTENTS_CORPSE: shots still hit it, g_utils.c TryUse), and it is cloaked so they see it is not there for them. When
he leaves the NPC it is solid again as soon as nobody stands in it; the cloak goes if it was ours.
-------------------------
*/
extern void Jedi_Decloak(gentity_t* self);

static void G_ViewEntityGhostKeep(gentity_t* self)
{
	gclient_t* cl = self->client;

	if (!cl->viewEntityGhost || self->health <= 0)
	{
		return;
	}
	self->r.contents = CONTENTS_CORPSE;
	if (cl->viewEntityGhostCloak)
	{
		cl->ps.powerups[PW_CLOAKED] = level.time + 1000; // (kept up every frame)
	}
}

static void G_ViewEntityGhostStart(gentity_t* self)
{
	gclient_t* cl = self->client;
	vec3_t yaw = { 0 }, fwd = { 0 }, dest = { 0 };
	trace_t tr;

	if (self->health <= 0)
	{
		return;
	}
	// a step back from where he stood (the button, the console)
	yaw[YAW] = cl->ps.viewangles[YAW];
	AngleVectors(yaw, fwd, NULL, NULL);
	VectorMA(cl->ps.origin, -48.0f, fwd, dest);
	trap->Trace(&tr, cl->ps.origin, self->r.mins, self->r.maxs, dest, self->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid && tr.fraction > 0.25f)
	{
		VectorCopy(tr.endpos, cl->ps.origin);
		G_SetOrigin(self, tr.endpos);
		trap->LinkEntity((sharedEntity_t*)self);
	}
	if (!cl->viewEntityGhost)
	{
		cl->viewEntityGhostCloak = cl->ps.powerups[PW_CLOAKED] ? qfalse : qtrue;
	}
	cl->viewEntityGhost = qtrue;
	G_ViewEntityGhostKeep(self);
}

// he has left the NPC: solid again once nobody stands in him (every frame until then, ClientThink_real)
void G_ViewEntityGhostEnd(gentity_t* self)
{
	gclient_t* cl = self->client;

	if (!cl || !cl->viewEntityGhost || cl->ps.viewEntity)
	{
		return;
	}
	if (cl->viewEntityGhostCloak)
	{
		cl->viewEntityGhostCloak = qfalse;
		cl->ps.powerups[PW_CLOAKED] = 0;
		Jedi_Decloak(self);
	}
	if (self->health <= 0)
	{
		cl->viewEntityGhost = qfalse;
		return;
	}
	{
		static int touch[MAX_GENTITIES]; // static: 16 KB off the stack (game code runs on one thread)
		const int num = trap->EntitiesInBox(self->r.absmin, self->r.absmax, touch, MAX_GENTITIES);

		for (int i = 0; i < num; i++)
		{
			const gentity_t* other = &g_entities[touch[i]];

			if (other != self && other->inuse && other->client && other->health > 0 && other->r.contents & CONTENTS_BODY)
			{
				return; // somebody stands in him: not yet
			}
		}
	}
	cl->viewEntityGhost = qfalse;
	if (!cl->solidHack)
	{
		self->r.contents = CONTENTS_BODY;
	}
}

void G_SetViewEntity(gentity_t* self, gentity_t* viewEntity)
{
	if (!self || !self->client || self->s.number >= MAX_CLIENTS || !viewEntity || !viewEntity->inuse
		|| viewEntity->s.number < MAX_CLIENTS || viewEntity->s.number >= ENTITYNUM_WORLD)
	{
		return;
	}
	if (viewEntity->s.number == self->client->ps.viewEntity)
	{
		return;
	}
	if (viewEntity->client && G_ViewEntityController(viewEntity))
	{
		// another player steers it already
		return;
	}
	//clear old one first
	G_ClearViewEntity(self);

	// (SP ends the zoom here)
	self->client->ps.zoomMode = 0;
	self->client->ps.zoomLocked = qfalse;
	self->client->ps.zoomTime = 0;

	//set new one
	self->client->ps.viewEntity = viewEntity->s.number;
	self->client->viewEntityCmd = self->client->pers.cmd;
	//remember current angles
	VectorCopy(self->client->ps.viewangles, self->client->viewEntityAngles);

	if (viewEntity->client)
	{
		// his mouse turns it on from how it looks now
		for (int i = 0; i < 3; i++)
		{
			viewEntity->client->ps.delta_angles[i] = ANGLE2SHORT(viewEntity->client->ps.viewangles[i])
				- self->client->pers.cmd.angles[i];
			self->client->ps.delta_angles[i] = viewEntity->client->ps.delta_angles[i];
		}
	}
	if (viewEntity->client)
	{
		G_ViewEntityGhostStart(self); // (2026-12-17: his body a step back, walk-through and cloaked)
	}
	trap->SendServerCommand(self - g_entities, "cps \"@SP_INGAME_EXIT_VIEW\""); // (SP's hint: Press 'JUMP' to exit.)
}

// SP bg_pmove PM_GentCantJump: these leave the view by the jump key, too
static qboolean G_ViewEntityCantJump(const gentity_t* viewEntity)
{
	switch (viewEntity->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
		return qtrue;
	default:
		return qfalse;
	}
}

// a player's command while he looks through another entity (ClientThink_real, as SP's ClientThink)
static void G_ViewEntityThink(gentity_t* ent, usercmd_t* ucmd)
{
	gclient_t* client = ent->client;
	gentity_t* controlled = client->ps.viewEntity > 0 && client->ps.viewEntity < ENTITYNUM_WORLD
		? &g_entities[client->ps.viewEntity] : NULL;
	qboolean leave = qfalse;

	client->viewEntityCmd = *ucmd;
	G_ViewEntityGhostKeep(ent);

	if (!controlled || !controlled->inuse || ent->health <= 0 || client->ps.pm_type == PM_SPECTATOR
		|| client->sess.sessionTeam == TEAM_SPECTATOR || controlled->client && controlled->health <= 0)
	{
		// it is gone or dead, or he is
		leave = qtrue;
	}
	else if (!controlled->client && !Q_stricmp(controlled->classname, "misc_camera"))
	{
		// a security camera: a move key or block gives him his own view back, the use key goes on to the next camera
		G_MiscCameraPlayerCmd(controlled, ent, ucmd);
		if (!client->ps.viewEntity)
		{
			// he is out of it. Jump, block and use do nothing until he lets go of them; a move key moves him on.
			client->viewEntityKeysHeld = (ucmd->upmove > 0 ? 1 : 0) | (ucmd->buttons & BUTTON_BLOCK ? 2 : 0)
				| (ucmd->buttons & BUTTON_USE ? 4 : 0);
			if (ucmd->upmove > 0)
			{
				ucmd->upmove = 0;
			}
			ucmd->buttons = 0;
			return;
		}
	}
	else if (!controlled->client && !Q_stricmp(controlled->classname, "misc_panel_turret"))
	{
		// a panel's gun (2026-12-12): his mouse aims it, attack fires it, a move key, block or use gives him his own
		// view back
		G_PanelTurretPlayerCmd(controlled, ent, ucmd);
		if (!client->ps.viewEntity)
		{
			// he is out of it. Jump, block and use do nothing until he lets go of them (SP: nothing for half a second
			// after a jump)
			client->viewEntityKeysHeld = (ucmd->upmove > 0 ? 1 : 0) | (ucmd->buttons & BUTTON_BLOCK ? 2 : 0)
				| (ucmd->buttons & BUTTON_USE ? 4 : 0);
			if (ucmd->upmove > 0)
			{
				ucmd->upmove = 0;
			}
			ucmd->buttons = 0;
			return;
		}
	}
	else if (controlled->client && G_ViewEntityCantJump(controlled) && !(controlled->client->ps.eFlags2 & EF2_FLYING))
	{
		//jumping gets you out of it
		leave = ucmd->upmove > 0 || ucmd->buttons & BUTTON_BLOCK ? qtrue : qfalse;
	}
	else
	{
		leave = ucmd->buttons & BUTTON_BLOCK ? qtrue : qfalse;
	}

	if (leave)
	{
		// (SP: nothing for half a second. Here: not the jump or the block of the key he left it with)
		client->viewEntityKeysHeld = (ucmd->upmove > 0 ? 1 : 0) | (ucmd->buttons & BUTTON_BLOCK ? 2 : 0);
		G_ClearViewEntity(ent);
		ucmd->upmove = 0;
		ucmd->buttons = 0;
		return;
	}

	// he himself stands still and keeps looking where he looked
	if (controlled->client)
	{
		// (the NPC's move limits the pitch by changing its delta)
		for (int i = 0; i < 3; i++)
		{
			client->ps.delta_angles[i] = controlled->client->ps.delta_angles[i];
		}
	}
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
	ucmd->buttons = 0;
	ucmd->generic_cmd = 0;
	ucmd->weapon = (byte)client->ps.weapon;
	ucmd->angles[PITCH] = ANGLE2SHORT(client->viewEntityAngles[PITCH]) - client->ps.delta_angles[PITCH];
	ucmd->angles[YAW] = ANGLE2SHORT(client->viewEntityAngles[YAW]) - client->ps.delta_angles[YAW];
	ucmd->angles[ROLL] = 0;
}

qboolean G_ControlledByPlayer(const gentity_t* self)
{
	if (self && self->NPC && self->NPC->controlledTime > level.time)
	{
		//being controlled
		if (G_ViewEntityController(self))
		{
			//we're a player's viewEntity
			return qtrue;
		}
	}
	return qfalse;
}

/*
===============
G_DamageFeedback

Called just before a snapshot is sent to the given player.
Totals up all damage and generates both the playerState_t
damage values to that client for pain blends and kicks, and
global pain sound events for all clients.
===============
*/
static void P_DamageFeedback(gentity_t* player)
{
	gclient_t* client = player->client;
	if (client->ps.pm_type == PM_DEAD || client->tempSpectate >= level.time)
	{
		return;
	}

	// total points of damage shot at the player this frame
	float count = client->damage_blood + client->damage_armor;
	if (count == 0)
	{
		return; // didn't take any damage
	}

	if (count > 255)
	{
		count = 255;
	}

	// send the information to the client

	// world damage (falling, slime, etc) uses a special code
	// to make the blend blob centered instead of positional
	if (client->damage_fromWorld)
	{
		client->ps.damagePitch = 255;
		client->ps.damageYaw = 255;

		client->damage_fromWorld = qfalse;
	}
	else
	{
		vec3_t angles = { 0 };
		vectoangles(client->damage_from, angles);
		client->ps.damagePitch = angles[PITCH] / 360.0 * 256;
		client->ps.damageYaw = angles[YAW] / 360.0 * 256;

		//cap them since we can't send negative values in here across the net
		if (client->ps.damagePitch < 0)
		{
			client->ps.damagePitch = 0;
		}
		if (client->ps.damageYaw < 0)
		{
			client->ps.damageYaw = 0;
		}
	}

	// play an appropriate pain sound
	if (level.time > player->pain_debounce_time && !(player->flags & FL_GODMODE) && !(player->s.eFlags & EF_DEAD) &&
		player->client->tempSpectate < level.time)
	{
		// don't do more than two pain sounds a second
		// nmckenzie: also don't make him loud and whiny if he's only getting nicked.
		if (level.time - client->ps.painTime < 1500 || count < 10)
		{
			return;
		}
		P_SetTwitchInfo(client);
		player->pain_debounce_time = level.time + 700;

		G_AddEvent(player, EV_PAIN, player->health);
		client->ps.damageEvent++;

		if (client->damage_armor && !client->damage_blood)
		{
			client->ps.damageType = 1; //pure shields
		}
		else if (client->damage_armor)
		{
			client->ps.damageType = 2; //shields and health
		}
		else
		{
			client->ps.damageType = 0; //pure health
		}
	}

	client->ps.damageCount = count;

	//
	// clear totals
	//
	client->damage_blood = 0;
	client->damage_armor = 0;
	client->damage_knockback = 0;
}

/*
=============
P_WorldEffects

Check for lava / slime contents and drowning
=============
*/
extern qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern void WP_ForcePowerStart(const gentity_t* self, forcePowers_t forcePower, int overrideAmt);

extern void G_SetOnFire(gentity_t* self, gentity_t* attacker); // burning (w_saber.c)

static void P_WorldEffects(gentity_t* ent)
{
	if (ent->client->noclip)
	{
		ent->client->airOutTime = level.time + 12000; // don't need air
		return;
	}

	const int waterlevel = ent->waterlevel;

	// (not in a mission: there the suit is only the mark of a shield pickup, and SP has none - g_combat.c G_Damage)
	const qboolean envirosuit = ent->client->ps.powerups[PW_BATTLESUIT] > level.time && level.gametype != GT_SINGLE_PLAYER;

	//
	// check for drowning
	//
	if (waterlevel == 3)
	{
		// envirosuit give air
		if (envirosuit)
		{
			ent->client->airOutTime = level.time + 10000;
		}

		// if out of air, start drowning
		if (ent->client->NPC_class == CLASS_SWAMPTROOPER)
		{
			//they have air tanks
			ent->client->airOutTime = level.time + 12000; // don't need air
			ent->damage = 2;
		}
		else if (ent->client->airOutTime < level.time)
		{
			// drown!
			ent->client->airOutTime += 1000;
			if (ent->health > 0 && ent->client->tempSpectate < level.time)
			{
				// take more damage the longer underwater
				ent->damage += 2;
				if (ent->damage > 15)
					ent->damage = 15;

				// play a gurp sound instead of a normal pain sound
				if (ent->health <= ent->damage)
				{
					G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/player/gurp1.wav"));
				}
				else if (rand() & 1)
				{
					G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/player/gurp1.wav"));
				}
				else
				{
					G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/player/gurp2.wav"));
				}

				// don't play a normal pain sound
				ent->pain_debounce_time = level.time + 200;

				G_Damage(ent, NULL, NULL, NULL, NULL, ent->damage, DAMAGE_NO_ARMOR, MOD_WATER);
				if (ent->health > 0)
				{	// the last 4 hits before drowning: BOTH_PAIN16, 17, 18, then BOTH_CHOKE3 (then BOTH_DEATH19) (DH 2026-10-25)
					static const int drownPain[4] = { BOTH_PAIN16, BOTH_PAIN17, BOTH_PAIN18, BOTH_CHOKE3 };
					int hitsLeft = 0, dmg = ent->damage, total = 0;

					while (total < ent->health && hitsLeft < 5)
					{	// each hit does 2 more, at most 15
						dmg = dmg + 2 < 15 ? dmg + 2 : 15;
						total += dmg;
						hitsLeft++;
					}
					if (hitsLeft >= 1 && hitsLeft <= 4)
					{
						G_SetAnim(ent, NULL, SETANIM_TORSO, drownPain[4 - hitsLeft], SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
					}
				}
			}
		}
	}
	else
	{
		ent->client->airOutTime = level.time + 12000;
		ent->damage = 2;
	}

	//
	// check for sizzle damage (move to pmove?)
	//
	if (waterlevel && ent->watertype & (CONTENTS_LAVA | CONTENTS_SLIME))
	{
		if (ent->health > 0 && ent->client->tempSpectate < level.time && ent->pain_debounce_time <= level.time)
		{
			if (envirosuit)
			{
				G_AddEvent(ent, EV_POWERUP_BATTLESUIT, 0);
			}
			else
			{
				if (ent->watertype & CONTENTS_LAVA)
				{
					G_Damage(ent, NULL, NULL, NULL, NULL, 30 * waterlevel, 0, MOD_LAVA);
					G_SetOnFire(ent, NULL); // burning: lava sets them alight
				}

				if (ent->watertype & CONTENTS_SLIME)
				{
					G_Damage(ent, NULL, NULL, NULL, NULL, 10 * waterlevel, 0, MOD_SLIME);
				}
			}
			if (ent->s.eType == ET_NPC)
			{	// (2026-12-14) a player's pain sets this (P_DamageFeedback), an NPC's never did: a hit every frame
				ent->pain_debounce_time = level.time + 700;
			}
		}
	}

	//
	// acid rain while standing outside (g_weather.c; as SP's WE_IsOutsideCausingPain check)
	// (2026-12-14) an NPC's is done in G_RunFrame. The rest - poison, stun, the amputation bleed, space - counts for
	// NPCs too, as in SP (G_NPCWorldEffects)
	//
	if (ent->s.eType != ET_NPC)
	{
		G_WeatherDamageCheck(ent);
	}

	// Poisoned?
	if (ent->client->poisonDamage && ent->client->tempSpectate < level.time && ent->client->poisonTime < level.time)
	{
		// in missions as SP: 2 a second, so all of the dose hurts (an interrogator's 18 did 10; the team, 2026-12-14)
		ent->client->poisonDamage -= level.gametype == GT_SINGLE_PLAYER ? 2 : 4;
		ent->client->poisonTime = level.time + 1000;
		G_Damage(ent, NULL, NULL, 0, 0, 2, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN); //FIXME: MOD_POISON?

		if (ent->client->poisonDamage < 0)
		{
			ent->client->poisonDamage = 0;
		}
	}

	// stunned?
	if (ent->client->stunDamage && ent->client->tempSpectate < level.time && ent->client->stunTime < level.time)
	{
		ent->client->stunDamage -= 2;
		ent->client->stunTime = level.time + 1000;
		G_Damage(ent, NULL, NULL, 0, 0, 2, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);

		if (ent->client->stunDamage < 0)
		{
			ent->client->stunDamage = 0;
		}
	}

	if (ent->client->AmputateDamage && ent->client->tempSpectate < level.time && ent->client->AmputateTime < level.time)
	{
		ent->client->AmputateDamage -= 2;
		ent->client->AmputateTime = level.time + 1000;

		if (ent->s.number && ent->health > 100)
		{
			G_Damage(ent, NULL, NULL, 0, 0, 200, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);
		}
		else
		{
			G_Damage(ent, NULL, NULL, 0, 0, 25, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, MOD_UNKNOWN);
		}

		if (ent->client->AmputateDamage < 0)
		{
			ent->client->AmputateDamage = 0;
		}
	}

	//in space?
	if (ent->client->inSpaceIndex && ent->client->inSpaceIndex != ENTITYNUM_NONE)
	{
		//we're in space, check for suffocating and for exiting
		gentity_t* spacetrigger = &g_entities[ent->client->inSpaceIndex];

		if (!spacetrigger->inuse ||
			!G_PointInBounds(ent->client->ps.origin, spacetrigger->r.absmin, spacetrigger->r.absmax))
		{
			//no longer in space then I suppose
			ent->client->inSpaceIndex = 0;
		}
		else
		{
			//check for suffocation
			if (ent->client->inSpaceSuffocation < level.time)
			{
				//suffocate!
				if (ent->health > 0)
				{
					//if they're still alive..
					G_Damage(ent, spacetrigger, spacetrigger, NULL, ent->client->ps.origin, Q_irand(20, 40),
						DAMAGE_NO_ARMOR, MOD_SUICIDE);

					if (ent->health > 0)
					{
						//did that last one kill them?
						//play the choking sound
						G_SoundOnEnt(ent, CHAN_VOICE, va("*choke%d.wav", Q_irand(1, 3)));

						if (ent->health > 70)
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (ent->health > 50)
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							if (ent->client->NPC_class == CLASS_OBJECT)
							{
								//
							}
							else
							{
								G_SoundOnEnt(ent, CHAN_BODY, "sound/weapons/force/grip.mp3");
							}
						}
						else
						{
							//make them grasp their throat
							NPC_SetAnim(ent, SETANIM_BOTH, BOTH_CHOKE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}

				ent->client->inSpaceSuffocation = level.time + Q_irand(1000, 2000);
			}
		}
	}
}

// (2026-12-14) NPCs never come to ClientEndFrame, so in MP an NPC never ran out of air: one pushed into deep water
// stayed alive down there (DH). As SP (its ClientThink runs P_WorldEffects for every NPC), once a frame from
// G_RunFrame: drowning, and lava / slime they are in; poison, stun and space as well (DH). Not vehicles (no breath,
// their own damage rules).
void G_NPCWorldEffects(gentity_t* ent)
{
	if (ent->client && ent->client->NPC_class != CLASS_VEHICLE)
	{
		P_WorldEffects(ent);
	}
}

//==============================================================
extern void G_ApplyKnockback(gentity_t* targ, vec3_t new_dir, float knockback);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);

static void G_GetMassAndVelocityForEnt(const gentity_t* ent, float* mass, vec3_t velocity)
{
	if (ent->client)
	{
		VectorCopy(ent->client->ps.velocity, velocity);
		if (!ent->mass)
		{
			*mass = 10;
		}
		else
		{
			*mass = ent->mass;
		}
	}
	else
	{
		VectorCopy(ent->s.pos.trDelta, velocity);
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			velocity[2] -= 0.25f * g_gravity.value;
		}
		if (!ent->mass)
		{
			*mass = 1;
		}
		else if (ent->mass <= 10)
		{
			*mass = 10;
		}
		else
		{
			*mass = ent->mass; ///10;
		}
	}
}

void DoImpact(gentity_t* self, gentity_t* other, const qboolean damageSelf)
{
	float my_mass = 0.0f;
	vec3_t velocity = { 0 };

	G_GetMassAndVelocityForEnt(self, &my_mass, velocity);

	float magnitude = VectorLength(velocity) * my_mass / 50;

	if (!self->client || self->client->ps.lastOnGround + 300 < level.time || self->client->ps.lastOnGround + 100 < level
		.time)
	{
		float force = 0;
		vec3_t defaultDir = { 0 };

		if (other->material == MAT_GLASS
			|| other->material == MAT_GLASS_METAL
			|| other->material == MAT_GRATE1
			|| other->flags & FL_BBRUSH && other->spawnflags & 8
			|| other->r.svFlags & SVF_GLASS_BRUSH)
		{
			//glass and thin breakable brushes (axially aligned only, unfortunately) take more impact damage
			magnitude *= 2;
		}

		VectorSet(defaultDir, 0, 0, 1);

		if (self->client && PM_InKnockDown(&self->client->ps) && magnitude >= 120)
		{
			//FORCE-SMACKED into something
			if (TIMER_Done(self, "impactEffect"))
			{
				vec3_t right = { 0 };
				vec3_t effectPos = { 0 };
				AngleVectors(self->r.currentAngles, NULL, right, NULL);
				VectorMA(self->r.currentOrigin, 10, right, effectPos);
				effectPos[2] -= 15;
				G_PlayEffectID(G_EffectIndex("env/impact_dustonly"), effectPos, defaultDir);
				G_Sound(self, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
				TIMER_Set(self, "impactEffect", 1000);
			}
		}

		//damage them
		if (magnitude >= 100 && other->s.number < ENTITYNUM_WORLD)
		{
			vec3_t dir2 = { 0 };
			vec3_t dir1 = { 0 };
			VectorCopy(velocity, dir1);
			VectorNormalize(dir1);
			if (VectorCompare(other->r.currentOrigin, vec3_origin))
			{
				//a brush with no origin
				VectorCopy(dir1, dir2);
			}
			else
			{
				VectorSubtract(other->r.currentOrigin, self->r.currentOrigin, dir2);
				VectorNormalize(dir2);
			}

			const float dot = DotProduct(dir1, dir2);

			if (dot >= 0.2)
			{
				force = dot;
			}
			else
			{
				force = 0;
			}

			force *= magnitude / 50;

			const int cont = trap->PointContents(other->r.absmax, other->s.number);

			if (cont & CONTENTS_WATER)
			{
				force *= 0.33333f;
			}

			if (self->NPC && other->s.number == ENTITYNUM_WORLD)
			{
				//NPCs take less damage
				force *= 0.5f;
			}

			if (self->s.number >= MAX_CLIENTS && self->client && PM_InKnockDown(&self->client->ps))
			{
				force *= 10;
			}

			if (force >= 1 && other->s.number >= MAX_CLIENTS || force >= 10)
			{
				if (other->r.svFlags & SVF_GLASS_BRUSH)
				{
					other->splashRadius = (self->maxs[0] - self->mins[0]) / 4.0f;
				}

				if (self->forcePushTime > level.time - 1000 //was force pushed/pulled in the last 1600 milliseconds
					&& self->forcePuller == other->s.number) //hit the person who pushed/pulled me
				{
					//ignore the impact
				}
				else if (other->takedamage)
				{
					if (!self->client || other->s.number < MAX_CLIENTS || !other->client)
					{
						//aw, fuck it, clients no longer take impact damage from other clients, unless you're the player
						if (other->client //he's a client
							&& self->client //I'm a client
							&& other->client->ps.fd.forceGripentity_num == self->s.number) //he's force-gripping me
						{
							//don't damage the other guy if he's gripping me
						}
						else
						{
							G_Damage(other, self, self, velocity, self->r.currentOrigin, force, DAMAGE_NO_ARMOR,
								MOD_CRUSH);
						}
					}
					else
					{
						//Hmm, maybe knockdown?
						G_Throw(other, dir2, force);
					}
					if (other->health > 0)
					{
						//still alive?
						if (other->client)
						{
							if (self->client)
							{
								if (PM_InKnockDown(&self->client->ps))
								{
									G_Knockdown(other, self, dir2, Q_irand(200, 400), qtrue);
								}
							}
							else if (self->forcePuller != ENTITYNUM_NONE
								&& g_entities[self->forcePuller].client
								&& self->mass > Q_irand(50, 100))
							{
								G_Knockdown(other, &g_entities[self->forcePuller], dir2, Q_irand(200, 400), qtrue);
							}
						}
					}
				}
				else
				{
					//Hmm, maybe knockdown?
					G_ApplyKnockback(other, dir2, force);
				}
			}
		}

		if (damageSelf && self->takedamage && !(self->flags & FL_NO_IMPACT_DMG))
		{
			if (self->client && self->client->ps.fd.forceJumpZStart)
			{
				//we were force-jumping
				if (self->r.currentOrigin[2] >= self->client->ps.fd.forceJumpZStart)
				{
					//we landed at same height or higher than we landed
					magnitude = 0;
				}
				else
				{
					magnitude = (self->client->ps.fd.forceJumpZStart - self->r.currentOrigin[2]) / 3;
				}
			}

			if ((magnitude >= 100 + self->health
				&& self->s.number >= MAX_CLIENTS
				&& self->s.weapon != WP_SABER)
				|| (magnitude >= 700))
			{//health here is used to simulate structural integrity
				if ((self->s.weapon == WP_SABER)
					&& self->client
					&& self->client->ps.groundEntityNum < ENTITYNUM_NONE
					&& magnitude < 1000)
				{//players and jedi take less impact damage
					//allow for some lenience on high falls
					magnitude /= 2;
				}
				//drop it some (magic number... sigh)
				magnitude /= 40;
				//If damage other, subtract half of that damage off of own injury
				if (other->material != MAT_GLASS)
				{
					//take off only a little because we broke architecture (not including glass), that should hurt
					magnitude = magnitude - force / 8;
				}
				else
				{
					//take off half damage we did to it
					magnitude = magnitude - force / 2;
				}
				if (magnitude >= 1)
				{
					G_Damage(self, NULL, NULL, NULL, self->r.currentOrigin, magnitude / 2, DAMAGE_NO_ARMOR, MOD_FALLING);
				}
			}
		}
	}
}

static void DoImpactPlayer(gentity_t* self, gentity_t* other, const qboolean damageSelf) //mp
{
	float my_mass = 0.0f;
	vec3_t velocity = { 0 };
	qboolean easyBreakBrush = qtrue;

	if (self->client)
	{
		VectorCopy(self->client->ps.velocity, velocity);
		if (!self->mass)
		{
			my_mass = 10;
		}
		else
		{
			my_mass = self->mass;
		}
	}
	else
	{
		VectorCopy(self->s.pos.trDelta, velocity);
		if (self->s.pos.trType == TR_GRAVITY)
		{
			velocity[2] -= 0.25f * g_gravity.value;
		}
		if (!self->mass)
		{
			my_mass = 1;
		}
		else if (self->mass <= 10)
		{
			my_mass = 10;
		}
		else
		{
			my_mass = self->mass; ///10;
		}
	}

	float magnitude = VectorLength(velocity) * my_mass / 10;

	if (other->material == MAT_GLASS
		|| other->material == MAT_GLASS_METAL
		|| other->material == MAT_GRATE1
		|| other->flags & FL_BBRUSH && other->spawnflags & 8 /*THIN*/
		|| other->r.svFlags & SVF_GLASS_BRUSH)
	{
		easyBreakBrush = qtrue;
	}

	if (!self->client || self->client->ps.lastOnGround + 300 < level.time || self->client->ps.lastOnGround + 100 < level
		.time && easyBreakBrush)
	{
		float force = 0;

		if (easyBreakBrush)
			magnitude *= 2;

		//damage them
		if (magnitude >= 100 && other->s.number < ENTITYNUM_WORLD)
		{
			vec3_t dir2 = { 0 };
			vec3_t dir1 = { 0 };
			VectorCopy(velocity, dir1);
			VectorNormalize(dir1);
			if (VectorCompare(other->r.currentOrigin, vec3_origin))
			{
				//a brush with no origin
				VectorCopy(dir1, dir2);
			}
			else
			{
				VectorSubtract(other->r.currentOrigin, self->r.currentOrigin, dir2);
				VectorNormalize(dir2);
			}

			const float dot = DotProduct(dir1, dir2);

			if (dot >= 0.2)
			{
				force = dot;
			}
			else
			{
				force = 0;
			}

			force *= magnitude / 50;

			const int cont = trap->PointContents(other->r.absmax, other->s.number);
			if (cont & CONTENTS_WATER)
			{
				force /= 3; //water absorbs 2/3 velocity
			}

			if (force >= 1 && other->s.number >= MAX_CLIENTS || force >= 10)
			{
				if (other->r.svFlags & SVF_GLASS_BRUSH)
				{
					other->splashRadius = (self->r.maxs[0] - self->r.mins[0]) / 4.0f;
				}
				if (other->takedamage)
				{
					G_Damage(other, self, self, velocity, self->r.currentOrigin, force, DAMAGE_NO_ARMOR, MOD_CRUSH);
				}
				else
				{
					G_ApplyKnockback(other, dir2, force);
				}
			}
		}

		if (damageSelf && self->takedamage)
		{
			//FIXME: more lenient falling damage, especially for when driving a vehicle
			if (self->client && self->client->ps.fd.forceJumpZStart)
			{
				//we were force-jumping
				if (self->r.currentOrigin[2] >= self->client->ps.fd.forceJumpZStart)
				{
					//we landed at same height or higher than we landed
					magnitude = 0;
				}
				else
				{
					//FIXME: take off some of it, at least?
					magnitude = (self->client->ps.fd.forceJumpZStart - self->r.currentOrigin[2]) / 3;
				}
			}
			if (magnitude >= 100 + self->health && self->s.number >= MAX_CLIENTS && self->s.weapon != WP_SABER ||
				magnitude >= 700)
			{
				if (self->s.weapon == WP_SABER && self->client && self->client->ps.groundEntityNum < ENTITYNUM_NONE &&
					magnitude < 1000)
				{
					//players and jedi take less impact damage
					//allow for some lenience on high falls
					magnitude /= 2;
				}
				magnitude /= 40;
				magnitude = magnitude - force / 2; //If damage other, subtract half of that damage off of own injury
				if (magnitude >= 1)
				{
					G_Damage(self, NULL, NULL, NULL, self->r.currentOrigin, magnitude / 2, DAMAGE_NO_ARMOR,
						MOD_FALLING);
				}
			}
		}
	}
}

void Client_CheckImpactBBrush(gentity_t* self, gentity_t* other)
{
	if (!other || !other->inuse)
	{
		return;
	}
	if (!self || !self->inuse || !self->client ||
		self->client->tempSpectate >= level.time ||
		self->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//hmm.. let's not let spectators ram into breakables.
		return;
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions, as SP (g_active.cpp DoImpact, the one the NPCs use here): a player breaks something by landing
		// on it or flying into it only with a hard impact - speed / 5 has to reach 100, twice as easy against glass,
		// grates and thin brushes - and the damage is small (speed 500: 2). MP's rule below takes every breakable
		// brush of 10 health or less for fragile and breaks it at a touch after 100 ms in the air: a crate blew up
		// when jumped on (DH 2026-12-13). No harm to himself from it, MP's own falling damage does that.
		DoImpact(self, other, qfalse);
		return;
	}

	if (other->material == MAT_GLASS
		|| other->material == MAT_GLASS_METAL
		|| other->material == MAT_GRATE1
		|| other->flags & FL_BBRUSH && other->spawnflags & 8 /*THIN*/
		|| other->flags & FL_BBRUSH && other->health <= 10
		|| other->r.svFlags & SVF_GLASS_BRUSH)
	{
		//clients only do impact damage against easy-break breakables
		DoImpactPlayer(self, other, qfalse);
	}
}

/*
===============
G_SetClientSound
===============
*/
static void G_SetClientSound(gentity_t* ent)
{
	if (ent->client && ent->client->isHacking)
	{
		//loop hacking sound
		ent->client->ps.loopSound = level.snd_hack;
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->isMedHealed > level.time)
	{
		//loop healing sound
		ent->client->ps.loopSound = level.snd_medHealed;
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->isMedSupplied > level.time)
	{
		//loop supplying sound
		ent->client->ps.loopSound = level.snd_medSupplied;
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->waterlevel && ent->watertype & (CONTENTS_LAVA | CONTENTS_SLIME))
	{
		ent->client->ps.loopSound = level.snd_fry;
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->repulseChargeStart)
	{
		// Force Repulse charging (w_force.c; a client's loop sound is its ps.loopSound, s.loopSound is overwritten)
		ent->client->ps.loopSound = G_SoundIndex("sound/weapons/force/repulseloop.wav");
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->ps.fd.forcePowersActive & 1 << FP_DEADLYSIGHT)
	{
		ent->client->ps.loopSound = G_SoundIndex("sound/weapons/force/protectloop.mp3");
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->ps.eFlags2 & EF2_SCEPTER && ent->client->ps.torsoAnim == BOTH_SCEPTER_HOLD)
	{
		// Ragnos' scepter beam (the Possessed Tavion bot, ai_main.c): SP's loop while it fires
		ent->client->ps.loopSound = G_SoundIndex("sound/weapons/scepter/loop.wav");
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client && ent->client->ps.fd.forcePowersActive & 1 << FP_LIGHTNING
		&& ent->client->ps.fd.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
	{
		// held force lightning loops its sound until released (DH 2026-11-03), as in SP
		ent->client->ps.loopSound = G_SoundIndex("sound/weapons/force/lightningloop.wav");
		ent->s.loopIsSoundset = qfalse;
	}
	else if (ent->client)
	{
		ent->client->ps.loopSound = ent->client->scriptLoopSound; // (0, or what a script gave the player: SET_LOOPSOUND)
		ent->s.loopIsSoundset = qfalse;
	}
	else
	{
		ent->s.loopSound = 0;
		ent->s.loopIsSoundset = qfalse;
	}
}

/*
===============
G_NPCLoopSound

An NPC's loop sound is his s.loopSound, as in SP: his AI, his movement and the scripts (SET_LOOPSOUND) set it there. The
entity state is made anew from the player state every frame, though, and ps.loopSound, always 0, was put over it: the
hum of the droids, the cockpit and hologram loops of the cutscenes and others were never heard. Called just before
that copy. Not for vehicles, which set both, nor for those whose jets the client gives their sound (CG_Player).
(2026-12-22)
===============
*/
void G_NPCLoopSound(const gentity_t* ent)
{
	if (!ent->client || !ent->NPC)
	{
		return;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE:
	case CLASS_BOBAFETT:
	case CLASS_ROCKETTROOPER:
	case CLASS_MANDO:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
		return;
	default:
		break;
	}
	ent->client->ps.loopSound = ent->s.loopSound;
}

//==============================================================

/*
==============
ClientImpacts
==============
*/
/*
============
G_NPCPmoveImpacts

SP's impacts for NPCs (bg_pmove.cpp PM_ClientImpact -> DoImpact, 2026-11-19): an NPC flying into something at speed
(a force push or pull, a throw), after 100 ms off the ground, smacks into it: the dust and thump when knocked down,
glass and thin breakables broken, someone it flies into hurt or knocked down, a very hard hit hurts it. MP had DoImpact
but never called it. The wall, floor or brush in its way this frame, and anyone it touched. Players and bots keep MP's
rules.
============
*/
static void G_NPCPmoveImpacts(gentity_t* ent, const vec3_t pre_org, const vec3_t pre_vel, const int pre_last_on_ground,
	const int msec, const pmove_t* pm)
{
	const float mass = ent->mass ? (float)ent->mass : 10.0f;
	const float speed = VectorLength(pre_vel);
	int hit[MAXTOUCH + 1] = { 0 };
	int num_hit = 0;
	vec3_t cur_vel = { 0 }, dir = { 0 }, end = { 0 };
	trace_t tr = { 0 };

	if (speed * (mass / 10.0f) < 100.0f || pre_last_on_ground + 100 >= level.time || msec <= 0)
	{
		return;
	}

	VectorCopy(ent->client->ps.velocity, cur_vel);
	VectorCopy(pre_vel, ent->client->ps.velocity); // DoImpact goes by the speed it hit with

	// what was in its way this frame
	VectorScale(pre_vel, 1.0f / speed, dir);
	VectorMA(pre_org, speed * msec / 1000.0f + 4.0f, dir, end);
	trap->Trace(&tr, pre_org, ent->r.mins, ent->r.maxs, end, ent->s.number, ent->clipmask, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_NONE
		&& DotProduct(tr.plane.normal, dir) < -0.2f)
	{
		// (landing on the floor: no harm to itself, MP's falling damage does that)
		DoImpact(ent, &g_entities[tr.entityNum], tr.plane.normal[2] > 0.7f ? qfalse : qtrue);
		hit[num_hit++] = tr.entityNum;
	}

	// anyone (or anything) it ran into
	for (int i = 0; i < pm->numtouch && ent->inuse && ent->client; i++)
	{
		const int n = pm->touchents[i];
		int k = 0;

		if (n == ent->s.number || n < 0 || n >= ENTITYNUM_NONE)
		{
			continue;
		}
		for (k = 0; k < num_hit; k++)
		{
			if (hit[k] == n)
			{
				break;
			}
		}
		if (k < num_hit || num_hit >= MAXTOUCH)
		{
			continue;
		}
		hit[num_hit++] = n;
		if (g_entities[n].inuse)
		{
			DoImpact(ent, &g_entities[n], qtrue);
		}
	}

	if (ent->inuse && ent->client)
	{
		VectorCopy(cur_vel, ent->client->ps.velocity);
	}
}

static void ClientImpacts(gentity_t* ent, const pmove_t* pmove)
{
	int j = 0;
	trace_t trace = { 0 };

	for (int i = 0; i < pmove->numtouch; i++)
	{
		for (j = 0; j < i; j++)
		{
			if (pmove->touchents[j] == pmove->touchents[i])
			{
				break;
			}
		}
		if (j != i)
		{
			continue; // duplicated
		}
		gentity_t* other = &g_entities[pmove->touchents[i]];

		if ((ent->r.svFlags & SVF_BOT || (ent->NPC && level.gametype == GT_SINGLE_PLAYER)) && ent->touch)
		{
			// Missions, as SP (g_active.cpp ClientImpacts): an NPC's own touch function hears of what he walks into.
			// The rancor takes the breakable in his way from it (NPC_Touch: blockedEntity) and smashes it - without it
			// he walked against t3_stamp's crates and walls for good (DH 2026-12-13).
			ent->touch(ent, other, &trace);
		}

		if (!other->touch)
		{
			continue;
		}

		other->touch(other, ent, &trace);
	}
}

/*
============
G_TouchTriggers

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.
============
*/static void G_TouchTriggers(gentity_t* ent)
{
	// Large buffers moved to static storage to avoid stack overflow
	static int   s_touchList[MAX_GENTITIES];
	static trace_t s_trace;

	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	static vec3_t range = { 40.0f, 40.0f, 52.0f };

	qboolean hasClient = qfalse;

	if (ent == NULL)
	{
		Com_Printf("G_TouchTriggers: ent is NULL\n");
		return;
	}

	hasClient = (ent->client != NULL ? qtrue : qfalse);
	if (hasClient == qfalse)
	{
		return;
	}

	// dead clients don't activate triggers
	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// Build initial query box
	VectorSubtract(ent->client->ps.origin, range, mins);
	VectorAdd(ent->client->ps.origin, range, maxs);

	const int num = trap->EntitiesInBox(mins, maxs, s_touchList, MAX_GENTITIES);

	// Use precise bounding box for contact tests
	VectorAdd(ent->client->ps.origin, ent->r.mins, mins);
	VectorAdd(ent->client->ps.origin, ent->r.maxs, maxs);

	for (int i = 0; i < num; i++)
	{
		int entNum = s_touchList[i];

		if (entNum < 0 || entNum >= level.num_entities)
		{
			continue;
		}

		gentity_t* hit = &g_entities[entNum];

		if (hit->touch == NULL && ent->touch == NULL)
		{
			continue;
		}
		if ((hit->r.contents & CONTENTS_TRIGGER) == 0)
		{
			continue;
		}

		// Spectator restrictions
		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			if (hit->s.eType != ET_TELEPORT_TRIGGER &&
				hit->touch != Touch_DoorTrigger)
			{
				continue;
			}
		}

		// Item pickup uses special logic
		if (hit->s.eType == ET_ITEM)
		{
			qboolean touchesItem = (BG_PlayerTouchesItem(&ent->client->ps, &hit->s, level.time) ? qtrue : qfalse);
			if (touchesItem == qfalse)
			{
				continue;
			}
		}
		else
		{
			qboolean contact = (trap->EntityContact(mins, maxs, (sharedEntity_t*)hit, qfalse) ? qtrue : qfalse);
			if (contact == qfalse)
			{
				continue;
			}
		}

		memset(&s_trace, 0, sizeof(s_trace));

		if (hit->touch != NULL)
		{
			hit->touch(hit, ent, &s_trace);
		}

		if ((ent->r.svFlags & SVF_BOT) && ent->touch != NULL)
		{
			ent->touch(ent, hit, &s_trace);
		}
	}

	// If we didn't touch a jump pad this pmove frame
	if (ent->client->ps.jumppad_frame != ent->client->ps.pmove_framecount)
	{
		ent->client->ps.jumppad_frame = 0;
		ent->client->ps.jumppad_ent = 0;
	}
}

/*
============
G_MoverTouchTriggers

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.
============
*///-----------------------------------------------------------------------------
// g_mover_touch_push_triggers
//
// Sweeps a moving mover along its path and fires any ET_PUSH_TRIGGER
// it intersects with.
// - Uses stepwise sampling along the movement vector.
// - Uses a box query around each sample point.
// - Large locals moved to static storage to avoid excessive stack usage.
//-----------------------------------------------------------------------------
void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org)
{
	static int     s_touchList[MAX_GENTITIES];
	static trace_t s_trace;

	vec3_t dir = { 0 };
	vec3_t size = { 0 };
	const vec3_t range = { 40.0f, 40.0f, 52.0f };

	qboolean isMoving = qfalse;

	if (ent == NULL)
	{
		Com_Printf("g_mover_touch_push_triggers: ent is NULL\n");
		return;
	}

	// non-moving movers don't hit triggers
	isMoving = (VectorLengthSquared(ent->s.pos.trDelta) != 0.0f ? qtrue : qfalse);
	if (isMoving == qfalse)
	{
		return;
	}

	// step size based on mover bounds
	VectorSubtract(ent->r.mins, ent->r.maxs, size);
	float stepSize = VectorLength(size);
	if (stepSize < 1.0f)
	{
		stepSize = 1.0f;
	}

	// movement direction and distance
	VectorSubtract(ent->r.currentOrigin, old_org, dir);
	const float dist = VectorNormalize(dir);

	for (float step = 0.0f; step <= dist; step += stepSize)
	{
		vec3_t checkSpot = { 0 };
		vec3_t maxs = { 0 };
		vec3_t mins = { 0 };

		VectorMA(ent->r.currentOrigin, step, dir, checkSpot);
		VectorSubtract(checkSpot, range, mins);
		VectorAdd(checkSpot, range, maxs);

		const int num = trap->EntitiesInBox(mins, maxs, s_touchList, MAX_GENTITIES);

		// can't use ent->r.absmin, because that has a one unit pad
		VectorAdd(checkSpot, ent->r.mins, mins);
		VectorAdd(checkSpot, ent->r.maxs, maxs);

		for (int i = 0; i < num; i++)
		{
			int entNum = s_touchList[i];

			if (entNum < 0 || entNum >= level.num_entities)
			{
				continue;
			}

			gentity_t* hit = &g_entities[entNum];

			if (hit->s.eType != ET_PUSH_TRIGGER)
			{
				continue;
			}

			if (hit->touch == NULL)
			{
				continue;
			}

			if ((hit->r.contents & CONTENTS_TRIGGER) == 0)
			{
				continue;
			}

			qboolean contact = (trap->EntityContact(mins, maxs, (sharedEntity_t*)hit, qfalse) ? qtrue : qfalse);
			if (contact == qfalse)
			{
				continue;
			}

			memset(&s_trace, 0, sizeof(s_trace));

			hit->touch(hit, ent, &s_trace);
		}
	}
}

static void SV_PMTrace(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int pass_entity_num, const int content_mask)
{
	trap->Trace(results, start, mins, maxs, end, pass_entity_num, content_mask, qfalse, 0, 10);
}

/*
=================
SpectatorThink
=================
*/
static void SpectatorThink(gentity_t* ent, const usercmd_t* ucmd)
{
	pmove_t pmove = { 0 };

	gclient_t* client = ent->client;

	if (client->sess.spectatorState != SPECTATOR_FOLLOW)
	{
		client->ps.pm_type = PM_SPECTATOR;
		client->ps.speed = 400; // faster than normal
		client->ps.basespeed = 400;

		//hmm, shouldn't have an anim if you're a spectator, make sure
		//it gets cleared.
		client->ps.legsAnim = 0;
		client->ps.legsTimer = 0;
		client->ps.torsoAnim = 0;
		client->ps.torsoTimer = 0;

		// set up for pmove
		memset(&pmove, 0, sizeof pmove);
		pmove.ps = &client->ps;
		pmove.cmd = *ucmd;
		pmove.tracemask = MASK_PLAYERSOLID & ~CONTENTS_BODY; // spectators can fly through bodies
		pmove.trace = SV_PMTrace;
		pmove.pointcontents = trap->PointContents;

		pmove.noSpecMove = g_noSpecMove.integer;

		pmove.animations = NULL;
		pmove.nonHumanoid = qfalse;

		//Set up bg entity data
		pmove.baseEnt = (bgEntity_t*)g_entities;
		pmove.entSize = sizeof(gentity_t);

		// perform a pmove
		Pmove(&pmove);
		// save results of pmove
		VectorCopy(client->ps.origin, ent->s.origin);

		if (ent->client->tempSpectate < level.time)
		{
			G_TouchTriggers(ent);
		}
		trap->UnlinkEntity((sharedEntity_t*)ent);
	}

	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;

	if (client->tempSpectate < level.time)
	{
		// attack button cycles through spectators
		if (client->buttons & BUTTON_ATTACK && !(client->oldbuttons & BUTTON_ATTACK))
			Cmd_FollowCycle_f(ent, 1);

		else if (client->sess.spectatorState == SPECTATOR_FOLLOW && client->buttons & BUTTON_ALT_ATTACK && !(client->
			oldbuttons & BUTTON_ALT_ATTACK))
			Cmd_FollowCycle_f(ent, -1);

		if (client->sess.spectatorState == SPECTATOR_FOLLOW && ucmd->upmove > 0)
		{
			//jump now removes you from follow mode
			StopFollowing(ent);
		}
	}
}

/*
=================
ClientInactivityTimer

Returns qfalse if the client is dropped
=================
*/
static qboolean ClientInactivityTimer(gclient_t* client)
{
	if (!g_inactivity.integer)
	{
		// give everyone some time, so if the operator sets g_inactivity during
		// gameplay, everyone isn't kicked
		client->inactivityTime = level.time + 60 * 1000;
		client->inactivityWarning = qfalse;
	}
	else if (client->pers.cmd.forwardmove ||
		client->pers.cmd.rightmove ||
		client->pers.cmd.upmove ||
		client->pers.cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK))
	{
		client->inactivityTime = level.time + g_inactivity.integer * 1000;
		client->inactivityWarning = qfalse;
	}
	else if (!client->pers.localClient)
	{
		if (level.time > client->inactivityTime)
		{
			trap->DropClient(client - level.clients, "Dropped due to inactivity");
			return qfalse;
		}
		if (level.time > client->inactivityTime - 10000 && !client->inactivityWarning)
		{
			client->inactivityWarning = qtrue;
			trap->SendServerCommand(client - level.clients, "cp \"Ten seconds until inactivity drop!\n\"");
		}
	}
	return qtrue;
}

/*
==================
ClientTimerActions

Actions that happen once a second
==================
*/
extern void G_Rename_Player(gentity_t* player, const char* newname);
extern char* PickName(void);

static void ClientTimerActions(gentity_t* ent, const int msec)
{
	gclient_t* client = ent->client;
	playerState_t* ps = &client->ps;
	client->timeResidual += msec;

	const int clientNum = ent - g_entities;
	const qboolean isBot = (ent->r.svFlags & SVF_BOT);
	const qboolean isPlayer = (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent));

	while (client->timeResidual >= 1000)
	{
		client->timeResidual -= 1000;

		// -----------------------------------------------------
		// WEAPON REMOVAL WHEN OUT OF AMMO
		// -----------------------------------------------------
		if (ps->ammo[AMMO_THERMAL] == 0)
			BG_TakeWeapon(ps->stats, WP_THERMAL);

		if (ps->ammo[AMMO_TRIPMINE] == 0)
			BG_TakeWeapon(ps->stats, WP_TRIP_MINE);

		// -----------------------------------------------------
		// PASSIVE HEALING + ARMOR REGEN (PLAYERS ONLY)
		// -----------------------------------------------------
		if (!isBot &&
			ent->health > 0 && !(ps->eFlags & EF_DEAD) && ps->pm_type != PM_DEAD && // (2026-12-16) not a dead body
			!PM_SaberInAttack(ps->saberMove) &&
			!((ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) &&
			!client->poisonTime &&
			!client->stunTime &&
			!client->AmputateTime &&
			client->NPC_class != CLASS_GALAKMECH &&
			ps->fd.forceRageRecoveryTime < level.time &&
			!(ps->fd.forcePowersActive & (1 << FP_RAGE)))
		{
			if (g_autoHealthRegen.integer && // SP's Auto Health Regen setting (DH 2026-11-11)
				ps->fd.forcePowerLevel[FP_HEAL] > FORCE_LEVEL_2 &&
				ent->health < ps->stats[STAT_MAX_HEALTH])
			{
				ent->health++;
			}

			if (ps->fd.forcePowerLevel[FP_PROTECT] > FORCE_LEVEL_2 &&
				ps->stats[STAT_ARMOR] < ps->stats[STAT_MAX_HEALTH])
			{
				ps->stats[STAT_ARMOR]++;
			}
		}

		// -----------------------------------------------------
		// ARMOR / HEALTH ABOVE MAX → DECAY
		// -----------------------------------------------------
		if (ps->stats[STAT_ARMOR] > ps->stats[STAT_MAX_HEALTH])
			ps->stats[STAT_ARMOR]--;

		if (ent->health > ps->stats[STAT_MAX_HEALTH])
			ent->health--;

		// -----------------------------------------------------
		// BLASTER FATIGUE REGEN
		// -----------------------------------------------------
		if (!(client->buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)) &&
			ps->BlasterAttackChainCount > BLASTERMISHAPLEVEL_MIN &&
			ps->weaponTime < 1)
		{
			if (ps->BlasterAttackChainCount > BLASTERMISHAPLEVEL_ELEVEN)
				WP_BlasterFatigueRegenerate(&client->ps, 4);
			else
				WP_BlasterFatigueRegenerate(&client->ps, 1);
		}

		// -----------------------------------------------------
		// FORCE SEE → REDUCE BLASTER MISHAP
		// -----------------------------------------------------
		if (ps->fd.forcePowersActive & (1 << FP_SEE))
			bg_reduce_blaster_mishap_level_advanced(ps);

		// -----------------------------------------------------
		// SABER FATIGUE REGEN
		// -----------------------------------------------------
		if (ps->saberFatigueChainCount > MISHAPLEVEL_NONE &&
			!BG_InSlowBounce(ps) &&
			!PM_SaberInBrokenParry(ps->saberMove) &&
			!PM_SaberInAttackPure(ps->saberMove) &&
			!PM_SaberInAttack(ps->saberMove) &&
			!PM_SaberInTransitionAny(ps->saberMove) &&
			!PM_InKnockDown(ps) &&
			ps->saberLockTime < level.time &&
			ps->saberBlockingTime < level.time &&
			ps->groundEntityNum != ENTITYNUM_NONE)
		{
			if (isPlayer)
			{
				if (!((ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
					if (ps->saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
						WP_SaberFatigueRegenerate(&client->ps, 2);
					else
						WP_SaberFatigueRegenerate(&client->ps, 1);
			}
			else if (isBot || ent->NPC) // (2026-12-23) NPCs too, as SP: they never recovered and staggered at every parry
			{
				// half speed: this runs once a second (ClientTimerActions), so regenerate every 2nd second.
				// 2026-11-10 (audit): was (level.time & 1), but level.time moves in whole frames, so it was always
				// even (full speed) or, on a server with odd frame times, never regenerated at all.
				if (((level.time / 1000) & 1) == 0)
				{
					WP_SaberFatigueRegenerate(&client->ps, 1);
				}
			}
		}

		// -----------------------------------------------------
		// BOT BLOCK POINT REGEN
		// -----------------------------------------------------
		if (isBot && ps->fd.blockPoints < BLOCK_POINTS_MAX)
			ps->fd.blockPoints++;

		// -----------------------------------------------------
		// STATUS EFFECTS
		// -----------------------------------------------------
		Player_CheckBurn(ent);
		Player_CheckFreeze(ent);

		// -----------------------------------------------------
		// PADAWAN NAME ENFORCEMENT
		// -----------------------------------------------------
		if (client->pers.isapadawan == 1 && g_noPadawanNames.integer != 0)
		{
			if (client->pers.padawantimer >= 3)
			{
				trap->SendServerCommand(clientNum,
					va("cp \"The Name ^1padawan ^7is not allowed here!\n"
						"Please change it in ^3%d seconds,\n"
						"or your name will be changed.\n\"",
						client->pers.padawantimer));

				client->pers.padawantimer--;
			}
			else if (client->pers.padawantimer == 2 || client->pers.padawantimer == 1)
			{
				client->pers.isapadawan = 0;
				G_Rename_Player(&g_entities[clientNum], PickName());

				trap->SendServerCommand(clientNum,
					"cp \"^1Padawan names are not allowed, you have been ^1forcefully renamed.\n\"");
			}
		}
	}
}

/*
====================
ClientIntermissionThink
====================
*/
static void ClientIntermissionThink(gclient_t* client)
{
	client->ps.eFlags &= ~EF_TALK;
	client->ps.eFlags &= ~EF_FIRING;

	// the level will exit when everyone wants to or after timeouts

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = client->pers.cmd.buttons;
	if (client->buttons & (BUTTON_ATTACK | BUTTON_USE_HOLDABLE) & (client->oldbuttons ^ client->buttons))
	{
		// this used to be an ^1 but once a player says ready, it should stick
		client->readyToExit = qtrue;
	}
}

static void G_VehicleAttachDroidUnit(gentity_t* vehEnt)
{
	if (vehEnt && vehEnt->m_pVehicle && vehEnt->m_pVehicle->m_pDroidUnit != NULL)
	{
		gentity_t* droidEnt = (gentity_t*)vehEnt->m_pVehicle->m_pDroidUnit;
		mdxaBone_t boltMatrix = { 0 };
		vec3_t fwd = { 0 };

		trap->G2API_GetBoltMatrix(vehEnt->ghoul2, 0, vehEnt->m_pVehicle->m_iDroidUnitTag, &boltMatrix,
			vehEnt->r.currentAngles, vehEnt->r.currentOrigin, level.time,
			NULL, vehEnt->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, droidEnt->r.currentOrigin);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, fwd);
		vectoangles(fwd, droidEnt->r.currentAngles);

		if (droidEnt->client)
		{
			VectorCopy(droidEnt->r.currentAngles, droidEnt->client->ps.viewangles);
			VectorCopy(droidEnt->r.currentOrigin, droidEnt->client->ps.origin);
		}

		G_SetOrigin(droidEnt, droidEnt->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)droidEnt);

		if (droidEnt->NPC)
		{
			NPC_SetAnim(droidEnt, SETANIM_BOTH, BOTH_STAND2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
}

//called gameside only from pmove code (convenience)
extern qboolean BG_SabersOff(const playerState_t* ps);
extern qboolean PM_ReloadAnim(int anim);
extern qboolean PM_PainAnim(int anim);

void G_CheapWeaponFire(const int entNum, const int ev)
{
	gentity_t* ent = &g_entities[entNum];

	if (!ent->inuse || !ent->client)
	{
		return;
	}

	switch (ev)
	{
	case EV_FIRE_WEAPON:
	{
		gentity_t* shooter = ent; // ent is the shooter in MP ClientEvents

		// Shooter cannot fire while in reload anim
		if (PM_ReloadAnim(shooter->client->ps.torsoAnim))
		{
			return;
		}

		// Shooter cannot fire while in pain anim
		if (PM_PainAnim(shooter->client->ps.torsoAnim))
		{
			return;
		}

		// Frozen shooter cannot fire
		if (shooter->client->frozenTime > level.time)
		{
			return;
		}

		// Speeder rider safety logic
		if (shooter->m_pVehicle &&
			shooter->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER &&
			shooter->client &&
			shooter->client->ps.m_iVehicleNum)
		{
			const gentity_t* rider = &g_entities[shooter->client->ps.m_iVehicleNum - 1];
			if (rider->inuse && rider->client)
			{
				if (rider->client->ps.weapon != WP_MELEE &&
					(rider->client->ps.weapon != WP_SABER || !BG_SabersOff(&rider->client->ps)))
				{
					break;
				}
			}
		}

		FireWeapon(shooter, qfalse);

		shooter->client->dangerTime = level.time;
		shooter->client->ps.eFlags &= ~EF_INVULNERABLE;
		shooter->client->invulnerableTimer = 0;
	}
	break;

	case EV_ALTFIRE:
	{
		gentity_t* shooter = ent; // ent is the shooter in MP ClientEvents

		// Shooter cannot fire while in reload anim
		if (PM_ReloadAnim(shooter->client->ps.torsoAnim))
		{
			return;
		}

		// Shooter cannot fire while in pain anim
		if (PM_PainAnim(shooter->client->ps.torsoAnim))
		{
			return;
		}

		// Shooter frozen (mind trick / freeze logic)
		if (shooter->client->frozenTime > level.time)
		{
			return;
		}

		// Fire alt‑mode
		FireWeapon(shooter, qtrue);

		// Standard post‑fire bookkeeping
		shooter->client->dangerTime = level.time;
		shooter->client->ps.eFlags &= ~EF_INVULNERABLE;
		shooter->client->invulnerableTimer = 0;
	}
	break;

	default:;
	}
}

/*
================
G_SPFallRule

g_missionSPFall (DH 2026-12-09): in this game a player's fall hurts as in SP (bg_pmove.c PM_SPFallDamage) - a mission
is played on SP's maps, and they are built for SP's rule
================
*/
qboolean G_SPFallRule(void)
{
	return g_missionSPFall.integer > 0 && (g_missionSPFall.integer >= 2 || level.gametype == GT_SINGLE_PLAYER);
}

// g_missionSPFall: deals what this landing costs by SP's rule (worked out as he landed). qfalse: MP's own rule counts.
static qboolean G_SPFallHurt(gentity_t* ent)
{
	int damage = 0;

	if (!G_SPFallRule())
	{
		return qfalse;
	}

	damage = ent->client->spFallDamage;
	ent->client->spFallDamage = 0;
	if (damage > 0)
	{
		ent->pain_debounce_time = level.time + 200;
		G_Damage(ent, NULL, NULL, NULL, NULL, damage, DAMAGE_NO_ARMOR, MOD_FALLING);

		if (ent->health < 1)
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/fallsplat.wav"));
		}
	}
	return qtrue;
}

/*
================
ClientEvents

Events will be passed on to the clients for presentation,
but any server game effects are handled here
================
*/

extern void G_LimbFeet(const gentity_t* ent); // g_combat.c

static void ClientEvents(gentity_t* ent, int old_event_sequence)
{
	if (ent == NULL || ent->client == NULL)
	{
		return; // analyzer-safe guard
	}

	gclient_t* Client = ent->client; // now guaranteed non-null
	{
		// DH 2026-12-03 (as single player): someone who runs kicks the cut-off body parts at his feet along (g_limbPhysics)
		G_LimbFeet(ent);
	}
	int damage = 0;

	// Clamp old_event_sequence
	if (old_event_sequence < Client->ps.eventSequence - MAX_PS_EVENTS)
	{
		old_event_sequence = Client->ps.eventSequence - MAX_PS_EVENTS;
	}

	for (int i = old_event_sequence; i < Client->ps.eventSequence; i++)
	{
		vec3_t dir = { 0, 0, 0 }; // initialized to silence warnings
		const int index = (i & (MAX_PS_EVENTS - 1));
		const int event = Client->ps.events[index];

		switch (event)
		{
		case EV_FALL:
		{
			const int delta = Client->ps.eventParms[index];

			if (Client->ps.fallingToDeath)
			{
				break;
			}

			if (ent->s.eType != ET_PLAYER)
			{
				break;
			}

			if (dmflags.integer & DF_NO_FALLING)
			{
				break;
			}

			if (G_SPFallHurt(ent))
			{
				break; // g_missionSPFall: as SP
			}

			if (PM_InKnockDownOnly(Client->ps.legsAnim))
			{
				if (delta <= 14)
				{
					break;
				}
			}
			else
			{
				if (delta <= 44)
				{
					break;
				}
			}

			// 2026-11-10 (audit): full fall damage in every case: the old "knocked down" / "Siege and delta > 60" branches all
			// did delta * 1, so they were merged and the unused knockDownage flag removed.
			damage = delta * 1;

			VectorSet(dir, 0, 0, 1);

			ent->pain_debounce_time = level.time + 200;
			G_Damage(ent, NULL, NULL, NULL, NULL, damage, DAMAGE_NO_ARMOR, MOD_FALLING);

			if (ent->health < 1)
			{
				G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/fallsplat.wav"));
			}
		}
		break;

		case EV_ROLL:
		{
			const int delta = Client->ps.eventParms[index];
			qboolean knock_downage = qfalse;

			if (Client->ps.fallingToDeath)
			{
				break;
			}

			if (ent->s.eType != ET_PLAYER)
			{
				break;
			}

			if (dmflags.integer & DF_NO_FALLING)
			{
				break;
			}

			if (G_SPFallHurt(ent))
			{
				break; // g_missionSPFall: as SP
			}

			if (PM_InKnockDownOnly(Client->ps.legsAnim))
			{
				if (delta <= 14)
				{
					break;
				}
				knock_downage = qtrue;
			}
			else
			{
				if (delta <= 44)
				{
					break;
				}
			}

			if (knock_downage)
			{
				damage = delta * 1;
			}
			else
			{
				if (level.gametype == GT_SIEGE && delta > 60)
				{
					damage = delta * 1;
				}
				else
				{
					damage = delta * 0.16f;
				}
			}

			VectorSet(dir, 0, 0, 1);

			ent->pain_debounce_time = level.time + 200;
			G_Damage(ent, NULL, NULL, NULL, NULL, damage, DAMAGE_NO_ARMOR, MOD_FALLING);

			if (ent->health < 1)
			{
				G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/fallsplat.wav"));
			}
		}
		break;

		case EV_FIRE_WEAPON:
		{
			gentity_t* shooter = ent; // ent is the shooter in MP ClientEvents

			// Shooter cannot fire while in reload anim
			if (PM_ReloadAnim(shooter->client->ps.torsoAnim))
			{
				return;
			}

			// Shooter cannot fire while in pain anim
			if (PM_PainAnim(shooter->client->ps.torsoAnim))
			{
				return;
			}

			// Shooter frozen (mind trick / freeze logic)
			if (shooter->client->frozenTime > level.time)
			{
				return;
			}

			// Fire primary
			FireWeapon(shooter, qfalse);

			// Standard post‑fire bookkeeping
			shooter->client->dangerTime = level.time;
			shooter->client->ps.eFlags &= ~EF_INVULNERABLE;
			shooter->client->invulnerableTimer = 0;
		}
		break;

		case EV_ALTFIRE:
		{
			gentity_t* shooter = ent; // ent is the shooter in MP ClientEvents

			// Shooter cannot fire while in reload anim
			if (PM_ReloadAnim(shooter->client->ps.torsoAnim))
			{
				return;
			}

			// Shooter cannot fire while in pain anim
			if (PM_PainAnim(shooter->client->ps.torsoAnim))
			{
				return;
			}

			// Shooter frozen (mind trick / freeze logic)
			if (shooter->client->frozenTime > level.time)
			{
				return;
			}

			// Fire alt‑mode
			FireWeapon(shooter, qtrue);

			// Standard post‑fire bookkeeping
			shooter->client->dangerTime = level.time;
			shooter->client->ps.eFlags &= ~EF_INVULNERABLE;
			shooter->client->invulnerableTimer = 0;
		}
		break;

		case EV_SABER_ATTACK:
			ent->client->dangerTime = level.time;
			ent->client->ps.eFlags &= ~EF_INVULNERABLE;
			ent->client->invulnerableTimer = 0;
			break;

		case EV_SABERBLASTER: // SS_BLASTER: the left hand pistol shot (anim / clip predicted in bg)
			if (Client->ps.eventParms[index] == SBE_FIRE)
			{
				G_SaberBlasterFire(ent, 0, NULL);
			}
			else if (Client->ps.eventParms[index] >= SBE_CHARGED1 && Client->ps.eventParms[index] <= SBE_CHARGED3)
			{
				// the charged shot (2026-10-31): walk + dash held, then let go
				G_SaberBlasterFire(ent, Client->ps.eventParms[index] - SBE_CHARGED1 + 1, NULL);
			}
			else if (Client->ps.eventParms[index] == SBE_LOCKSHOT)
			{
				const int lock_enemy = Client->saberBlasterLockEnemy;
				G_SaberBlasterFire(ent, SABERBLASTER_CHARGE_LEVELS, lock_enemy >= 0 && lock_enemy < ENTITYNUM_WORLD ? &g_entities[lock_enemy] : NULL);
			}
			break;

			// Items 1–16 unchanged
		case EV_USE_ITEM1: ItemUse_Seeker(ent); break;
		case EV_USE_ITEM2: ItemUse_Shield(ent); break;
		case EV_USE_ITEM3: ItemUse_MedPack(ent); break;
		case EV_USE_ITEM4: ItemUse_MedPack_Big(ent); break;
		case EV_USE_ITEM5: ItemUse_Binoculars(ent); break;
		case EV_USE_ITEM6: ItemUse_Sentry(ent); break;
		case EV_USE_ITEM7: ItemUse_Jetpack(ent); break;
		case EV_USE_ITEM8: ItemUse_UseDisp(ent, HI_HEALTHDISP); break;
		case EV_USE_ITEM9: ItemUse_UseDisp(ent, HI_AMMODISP); break;
		case EV_USE_ITEM10: ItemUse_UseEWeb(ent); break;
		case EV_USE_ITEM11: ItemUse_UseCloak(ent); break;
		case EV_USE_ITEM12: ItemUse_FlameThrower(ent); break;
		case EV_USE_ITEM13: ItemUse_Swoop(ent); break;
		case EV_USE_ITEM14: ItemUse_Decca(ent); break;
		case EV_USE_ITEM15: ItemUse_UseSphereshield(ent); break;
		case EV_USE_ITEM16: break;

		default:
			break;
		}
	}
}

void G_ThrownDeathAnimForDeathAnim(gentity_t* hit_ent, vec3_t impactPoint)
{
	//racc - sets an alternate "being thrown" death animation based on current death animation.
	int anim = -1;
	if (!hit_ent || !hit_ent->client)
	{
		return;
	}
	switch (hit_ent->client->ps.legsAnim)
	{
	case BOTH_DEATH9: //fall to knees, fall over
	case BOTH_DEATH10: //fall to knees, fall over
	case BOTH_DEATH11: //fall to knees, fall over
	case BOTH_DEATH13: //stumble back, fall over
	case BOTH_DEATH17: //jerky fall to knees, fall over
	case BOTH_DEATH18: //grab gut, fall to knees, fall over
	case BOTH_DEATH19: //grab gut, fall to knees, fall over
	case BOTH_DEATH20: //grab shoulder, fall forward
	case BOTH_DEATH21: //grab shoulder, fall forward
	case BOTH_DEATH3: //knee collapse, twist & fall forward
	case BOTH_DEATH7: //knee collapse, twist & fall forward
	{
		vec3_t dir2Impact = { 0 }, fwdAngles = { 0 }, facing = { 0 };
		VectorSubtract(impactPoint, hit_ent->r.currentOrigin, dir2Impact);
		dir2Impact[2] = 0;
		VectorNormalize(dir2Impact);
		VectorSet(fwdAngles, 0, hit_ent->client->ps.viewangles[YAW], 0);
		AngleVectors(fwdAngles, facing, NULL, NULL);
		const float dot = DotProduct(facing, dir2Impact); //-1 = hit in front, 0 = hit on side, 1 = hit in back

		if (dot > 0.5f)
		{
			//kicked in chest, fly backward
			switch (Q_irand(0, 4))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH1; //thrown backwards
				break;
			case 1:
				anim = BOTH_DEATH2; //fall backwards
				break;
			case 2:
				anim = BOTH_DEATH15; //roll over backwards
				break;
			case 3:
				anim = BOTH_DEATH22; //fast fall back
				break;
			case 4:
				anim = BOTH_DEATH23; //fast fall back
				break;
			default:;
			}
		}
		else if (dot < -0.5f)
		{
			//kicked in back, fly forward
			switch (Q_irand(0, 5))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH14;
				break;
			case 1:
				anim = BOTH_DEATH24;
				break;
			case 2:
				anim = BOTH_DEATH25;
				break;
			case 3:
				anim = BOTH_DEATH4; //thrown forwards
				break;
			case 4:
				anim = BOTH_DEATH5; //thrown forwards
				break;
			case 5:
				anim = BOTH_DEATH16; //thrown forwards
				break;
			default:;
			}
		}
		else
		{
			//hit on side, spin
			switch (Q_irand(0, 2))
			{
				//FIXME: don't start at beginning of anim?
			case 0:
				anim = BOTH_DEATH12;
				break;
			case 1:
				anim = BOTH_DEATH14;
				break;
			case 2:
				anim = BOTH_DEATH15;
				break;
			case 3:
				anim = BOTH_DEATH6;
				break;
			case 4:
				anim = BOTH_DEATH8;
				break;
			default:;
			}
		}
	}
	break;
	default:;
	}
	if (anim != -1)
	{
		NPC_SetAnim(hit_ent, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

/*
==============
SendPendingPredictableEvents
==============
*/
static void SendPendingPredictableEvents(playerState_t* ps)
{
	// if there are still events pending
	if (ps->entityEventSequence < ps->eventSequence)
	{
		// create a temporary entity for this event which is sent to everyone
		// except the client who generated the event
		const int seq = ps->entityEventSequence & MAX_PS_EVENTS - 1;
		const int event = ps->events[seq] | (ps->entityEventSequence & 3) << 8;
		// set external event to zero before calling BG_PlayerStateToEntityState
		const int extEvent = ps->externalEvent;
		ps->externalEvent = 0;
		// create temporary entity for event
		gentity_t* t = G_TempEntity(ps->origin, event);
		const int number = t->s.number;
		BG_PlayerStateToEntityState(ps, &t->s, qtrue);
		t->s.number = number;
		t->s.eType = ET_EVENTS + event;
		t->s.eFlags |= EF_PLAYER_EVENT;
		t->s.otherEntityNum = ps->clientNum;
		// send to everyone except the client who generated the event
		t->r.svFlags |= SVF_NOTSINGLECLIENT;
		t->r.singleClient = ps->clientNum;
		// set back external event
		ps->externalEvent = extEvent;
	}
}

static const float maxJediMasterDistance = 2500.0f * 2500.0f; // x^2, optimisation
static const float maxJediMasterFOV = 100.0f;
static const float maxForceSightDistance = Square(1500.0f) * 1500.0f; // x^2, optimisation
static const float maxForceSightFOV = 100.0f;

static void G_UpdateClientBroadcasts(gentity_t* self)
{
	int i = 0;
	gentity_t* other = NULL;

	// we are always sent to ourselves
	// we are always sent to other clients if we are in their PVS
	// if we are not in their PVS, we must set the broadcastClients bit field
	// if we do not wish to be sent to any particular entity, we must set the broadcastClients bit field and the
	//	SVF_BROADCASTCLIENTS bit flag
	self->r.broadcastClients[0] = 0u;
	self->r.broadcastClients[1] = 0u;

	for (i = 0, other = g_entities; i < MAX_CLIENTS; i++, other++)
	{
		qboolean send = qfalse;
		vec3_t angles = { 0 };

		if (!other->inuse || other->client->pers.connected != CON_CONNECTED)
		{
			// no need to compute visibility for non-connected clients
			continue;
		}

		if (other == self)
		{
			// we are always sent to ourselves anyway, this is purely an optimisation
			continue;
		}

		VectorSubtract(self->client->ps.origin, other->client->ps.origin, angles);
		const float dist = VectorLengthSquared(angles);
		vectoangles(angles, angles);

		// broadcast jedi master to everyone if we are in distance/field of view
		if (level.gametype == GT_JEDIMASTER && self->client->ps.isJediMaster)
		{
			if (dist < maxJediMasterDistance
				&& in_field_of_vision(other->client->ps.viewangles, maxJediMasterFOV, angles))
			{
				send = qtrue;
			}
		}

		// broadcast this client to everyone using force sight if we are in distance/field of view
		if (other->client->ps.fd.forcePowersActive & 1 << FP_SEE)
		{
			if (dist < maxForceSightDistance
				&& in_field_of_vision(other->client->ps.viewangles, maxForceSightFOV, angles))
			{
				send = qtrue;
			}
		}

		if (send)
		{
			Q_AddToBitflags(self->r.broadcastClients, i, 32);
		}
	}

	trap->LinkEntity((sharedEntity_t*)self);
}

static void G_AddPushVecToUcmd(const gentity_t* self, usercmd_t* ucmd)
{
	vec3_t forward = { 0 }, right = { 0 }, moveDir = { 0 };

	if (!self->client)
	{
		return;
	}
	const float pushSpeed = VectorLengthSquared(self->client->pushVec);
	if (!pushSpeed)
	{
		//not being pushed
		return;
	}

	AngleVectors(self->client->ps.viewangles, forward, right, NULL);
	VectorScale(forward, ucmd->forwardmove / 127.0f * self->client->ps.speed, moveDir);
	VectorMA(moveDir, ucmd->rightmove / 127.0f * self->client->ps.speed, right, moveDir);
	//moveDir is now our intended move velocity

	VectorAdd(moveDir, self->client->pushVec, moveDir);
	self->client->ps.speed = VectorNormalize(moveDir);
	//moveDir is now our intended move velocity plus our push Vector

	const float fMove = 127.0 * DotProduct(forward, moveDir);
	const float rMove = 127.0 * DotProduct(right, moveDir);
	ucmd->forwardmove = floor(fMove); //If in the same dir , will be positive
	ucmd->rightmove = floor(rMove); //If in the same dir , will be positive

	if (self->client->pushVecTime < level.time)
	{
		VectorClear(self->client->pushVec);
	}
}

static qboolean G_ActionButtonPressed(const int buttons)
{
	if (buttons & BUTTON_ATTACK)
	{
		return qtrue;
	}
	if (buttons & BUTTON_USE_HOLDABLE)
	{
		return qtrue;
	}
	if (buttons & BUTTON_GESTURE)
	{
		return qtrue;
	}
	if (buttons & BUTTON_GLOAT)
	{
		return qtrue;
	}
	if (buttons & BUTTON_RESPECT)
	{
		return qtrue;
	}
	if (buttons & BUTTON_FLOURISH)
	{
		return qtrue;
	}
	if (buttons & BUTTON_USE)
	{
		return qtrue;
	}
	if (buttons & BUTTON_FORCEGRIP)
	{
		return qtrue;
	}
	if (buttons & BUTTON_ALT_ATTACK)
	{
		return qtrue;
	}
	if (buttons & BUTTON_FORCEPOWER)
	{
		return qtrue;
	}
	if (buttons & BUTTON_FORCE_LIGHTNING)
	{
		return qtrue;
	}
	if (buttons & BUTTON_FORCE_DRAIN)
	{
		return qtrue;
	}
	if (buttons & BUTTON_KICK)
	{
		return qtrue;
	}
	if (buttons & BUTTON_BLOCK)
	{
		return qtrue;
	}
	if (buttons & BUTTON_BOTUSE)
	{
		return qtrue;
	}
	if (buttons & BUTTON_DASH)
	{
		return qtrue;
	}

	return qfalse;
}

static void G_CheckClientIdleSabers(gentity_t* ent, usercmd_t* ucmd)
{
	vec3_t viewChange = { 0 };

	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (ent && ent->client->ps.torsoAnim == BOTH_WIND)
	{
		return;
	}

	int buttons = ucmd->buttons;

	if (ent->r.svFlags & SVF_BOT)
	{
		//they press use all the time..
		buttons &= ~BUTTON_BOTUSE;
	}
	const qboolean action_pressed = G_ActionButtonPressed(buttons);

	VectorSubtract(ent->client->ps.viewangles, ent->client->idleViewAngles, viewChange);

	if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
		|| action_pressed || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
		|| !PM_StandingAnim(ent->client->ps.legsAnim)
		|| ent->health + ent->client->ps.stats[STAT_ARMOR] != ent->client->idleHealth
		|| VectorLength(viewChange) > 10
		|| ent->client->ps.legsTimer != 0 // (2026-12-17) as SP: -1 too - no idle anim over a script's held anim
		|| ent->client->ps.torsoTimer != 0
		|| ent->client->ps.weaponTime > 0
		|| ent->client->ps.weaponstate == WEAPON_CHARGING
		|| ent->client->ps.weaponstate == WEAPON_CHARGING_ALT
		|| ent->client->ps.zoomMode
		|| ent->client->ps.weaponstate != WEAPON_READY && ent->client->ps.weapon != WP_SABER
		|| ent->client->ps.forceHandExtend != HANDEXTEND_NONE
		|| ent->client->ps.saberBlocked != BLOCKED_NONE
		|| ent->client->ps.saberBlocking >= level.time
		|| ent->client->ps.weapon == WP_MELEE
		|| ent->client->ps.weapon != ent->client->pers.cmd.weapon && ent->s.eType != ET_NPC)
	{
		//FIXME: also check for turning?

		if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
			|| action_pressed || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
			|| ent->health + ent->client->ps.stats[STAT_ARMOR] != ent->client->idleHealth
			|| ent->client->ps.zoomMode
			|| ent->client->ps.weaponstate != WEAPON_READY && ent->client->ps.weapon != WP_SABER
			|| ent->client->ps.weaponTime > 0 && ent->client->ps.weapon == WP_SABER
			|| ent->client->ps.weaponstate == WEAPON_CHARGING
			|| ent->client->ps.weaponstate == WEAPON_CHARGING_ALT
			|| ent->client->ps.forceHandExtend != HANDEXTEND_NONE
			|| ent->client->ps.saberBlocked != BLOCKED_NONE
			|| ent->client->ps.saberBlocking >= level.time
			//|| ent->client->ps.weapon == WP_MELEE
			|| ent->client->ps.weapon != ent->client->pers.cmd.weapon && ent->s.eType != ET_NPC)
		{
			qboolean broke_out = qfalse;
			//if in an idle, break out
			switch (BG_UnstyleAnim(ent->client->ps.legsAnim))
			{
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_MENUIDLE1:
			case BOTH_STAND9IDLE1: // SP's saber idles (parity batch 9)
			case BOTH_STAND_SABER_ON_IDLE:
			case BOTH_STAND_SABER_ON_IDLE_DUELS:
			case BOTH_STAND_SABER_ON_IDLE_STAFF:
				ent->client->ps.legsTimer = 0;
				broke_out = qtrue;
				break;
			default:;
			}
			switch (BG_UnstyleAnim(ent->client->ps.torsoAnim))
			{
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_MENUIDLE1:
			case BOTH_STAND9IDLE1:
			case BOTH_STAND_SABER_ON_IDLE:
			case BOTH_STAND_SABER_ON_IDLE_DUELS:
			case BOTH_STAND_SABER_ON_IDLE_STAFF:
				ent->client->ps.torsoTimer = 0;
				break;
			default:;
			}
		}
		//
		ent->client->idleHealth = ent->health + ent->client->ps.stats[STAT_ARMOR];
		VectorCopy(ent->client->ps.viewangles, ent->client->idleViewAngles);
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
	}
	else if (level.time - ent->client->idleTime > 2000)
	{
		//been idle for 5 seconds
		int idleAnim = -1;

		switch (BG_UnstyleAnim(ent->client->ps.legsAnim))
		{
		case BOTH_STAND1:
		case BOTH_STAND6:
			idleAnim = BOTH_STAND1IDLE1;
			break;
		case BOTH_STAND2: //single-saber, medium style
		case BOTH_STAND2_JKA:
			idleAnim = BOTH_STAND2IDLE2;
			break;
		case BOTH_STAND9: // SP G_CheckClientIdleSabers (AMD mode) from here to the staff stances (parity batch 9)
			idleAnim = BOTH_STAND9IDLE1;
			break;
		case BOTH_SABERFAST_STANCE: //single-saber, fast style
		case BOTH_SABERFAST_STANCE_JKA:
		case BOTH_SABERSLOW_STANCE: //single-saber, strong style
		case BOTH_SABERSLOW_STANCE_JKA:
		case BOTH_SABERTAVION_STANCE: //tavion saberstyle
		case BOTH_SABERTAVION_STANCE_JKA:
		case BOTH_SABERDESANN_STANCE: //desann saber style
		case BOTH_SABERDESANN_STANCE_JKA:
		case BOTH_SABERSINGLECROUCH:
		case BOTH_STAND_SABER_ON:
			idleAnim = BOTH_STAND_SABER_ON_IDLE; // the style table gives Grievous / MovieDuels their own
			break;
		case BOTH_SABERDUAL_STANCE: //dual saber style
		case BOTH_SABERDUAL_STANCE_JKA:
		case BOTH_SABERDUALCROUCH:
		case BOTH_STAND_SABER_ON_DUELS:
			idleAnim = BOTH_STAND_SABER_ON_IDLE_DUELS;
			break;
		case BOTH_SABERSTAFF_STANCE: //saber staff style
		case BOTH_SABERSTAFF_STANCE_JKA:
		case BOTH_SABERSTAFF_STANCE_BEN:
		case BOTH_SABERSTAFFCROUCH:
		case BOTH_STAND_SABER_ON_STAFF:
			idleAnim = BOTH_STAND_SABER_ON_IDLE_STAFF;
			break;
		case BOTH_SABERDUAL_STANCE_GRIEVOUS: //dual saber style (MP's own stances from here: MP's idles)
		case BOTH_SABERSTANCE_STANCE: //similar to stand2
		case BOTH_SABERYODA_STANCE: //YODA saber style
		case BOTH_SABERBACKHAND_STANCE: //BACKHAND saber style
		case BOTH_SABEROBI_STANCE: //obiwan
		case BOTH_SABEREADY_STANCE: //ready
		case BOTH_SABER_REY_STANCE: //rey
			idleAnim = Q_irand(BOTH_STAND2IDLE1, BOTH_STAND2IDLE2);
			break;
		case BOTH_STAND3:
			idleAnim = BOTH_STAND3IDLE1;
			break;
		case BOTH_STAND5:
		case BOTH_SABERSTANCE_STANCE_ALT: //alt idle
		case BOTH_SABERSTAFF_STANCE_IDLE: //saber staff style
		case BOTH_SABERSTAFF_STANCE_ALT: //alt staff
		case BOTH_SABERDUAL_STANCE_IDLE: //dual saber style
		case BOTH_SABERDUAL_STANCE_ALT: //alt dual
			idleAnim = BOTH_STAND5IDLE1;
			break;
		case BOTH_STANDYODA_STICK: // Yoda with fists (SP)
			idleAnim = BOTH_STANDYODAIDLE_STICK;
			break;
		case BOTH_MENUIDLE1:
			idleAnim = BOTH_MENUIDLE1;
			break;
		case TORSO_WEAPONREADY1:
			idleAnim = TORSO_WEAPONIDLE1;
			break;
		case TORSO_WEAPONREADY2:
			idleAnim = TORSO_WEAPONIDLE2;
			break;
		case TORSO_WEAPONREADY3:
			idleAnim = TORSO_WEAPONIDLE3;
			break;
		case TORSO_WEAPONREADY4:
			idleAnim = TORSO_WEAPONIDLE4;
			break;
		case TORSO_WEAPONREADY10:
			idleAnim = TORSO_WEAPONIDLE10;
			break;
		default:;
		}
		if (idleAnim != -1 && idleAnim > 0 && idleAnim < MAX_ANIMATIONS
			&& BG_HasAnimation(ent->localAnimIndex, idleAnim))
		{
			G_SetAnim(ent, ucmd, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			// SP: don't idle again after this anim for a while
			ent->client->idleTime = level.time + BG_AnimLength(ent->localAnimIndex, (animNumber_t)idleAnim) + Q_irand(0, 4000);
		}
	}
}

static qboolean GunisMelee(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_MELEE:
	case WP_STUN_BATON:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisShort(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
	case WP_REY:
	case WP_JANGO:
	case WP_CLONEPISTOL:
	case WP_REBELBLASTER:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisLong(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_BLASTER: // SP's weapon groups (parity batch 9); Noghri / Tusken weapons: G_CheckClientIdleGuns
	case WP_BOWCASTER:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_CONCUSSION:
	case WP_CLONECOMMANDO:
	case WP_REBELRIFLE:
	case WP_BOBA:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisMassive(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_DISRUPTOR:
	case WP_CLONERIFLE:
	case WP_Z6_ROTARY_CANNON:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_REPEATER:
	case WP_DEMP2:
		return qtrue;
	default:;
	}
	return qfalse;
}

static qboolean GunisBomb(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void G_CheckClientIdleGuns(gentity_t* ent, usercmd_t* ucmd)
{
	vec3_t viewChange = { 0 };

	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (ent && ent->client->ps.torsoAnim == BOTH_WIND)
	{
		return;
	}
	if (BG_GunStanceStanding(&ent->client->ps, (bgEntity_t*)ent, ucmd, G_EntAnims(ent), NULL))
	{
		return; // a gun stance has its own idle clip (PM_GunStance) - Raven's rest poses are for the split
	}

	int buttons = ucmd->buttons;

	if (ent->r.svFlags & SVF_BOT)
	{
		//they press use all the time..
		buttons &= ~BUTTON_BOTUSE;
	}
	const qboolean actionPressed = G_ActionButtonPressed(buttons);

	VectorSubtract(ent->client->ps.viewangles, ent->client->idleViewAngles, viewChange);

	if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
		|| actionPressed || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
		|| !PM_StandingAnim(ent->client->ps.legsAnim)
		|| ent->health + ent->client->ps.stats[STAT_ARMOR] != ent->client->idleHealth
		|| VectorLength(viewChange) > 10
		|| ent->client->ps.legsTimer != 0 // (2026-12-17) as SP: -1 too - no idle anim over a script's held anim
		|| ent->client->ps.torsoTimer != 0
		|| ent->client->ps.weaponTime > 0
		|| ent->client->ps.weaponstate == WEAPON_CHARGING
		|| ent->client->ps.weaponstate == WEAPON_CHARGING_ALT
		|| ent->client->ps.zoomMode
		|| ent->client->ps.weaponstate != WEAPON_READY && ent->client->ps.weapon != WP_SABER
		|| ent->client->ps.forceHandExtend != HANDEXTEND_NONE
		|| ent->client->ps.saberBlocked != BLOCKED_NONE
		|| ent->client->ps.saberBlocking >= level.time
		|| ent->client->ps.weapon == WP_MELEE
		|| ent->client->ps.weapon != ent->client->pers.cmd.weapon && ent->s.eType != ET_NPC)
	{
		//FIXME: also check for turning?

		if (!VectorCompare(vec3_origin, ent->client->ps.velocity)
			|| actionPressed || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
			|| ent->health + ent->client->ps.stats[STAT_ARMOR] != ent->client->idleHealth
			|| ent->client->ps.zoomMode
			|| ent->client->ps.weaponstate != WEAPON_READY && ent->client->ps.weapon != WP_SABER
			|| ent->client->ps.weaponTime > 0 && ent->client->ps.weapon == WP_SABER
			|| ent->client->ps.weaponstate == WEAPON_CHARGING
			|| ent->client->ps.weaponstate == WEAPON_CHARGING_ALT
			|| ent->client->ps.forceHandExtend != HANDEXTEND_NONE
			|| ent->client->ps.saberBlocked != BLOCKED_NONE
			|| ent->client->ps.saberBlocking >= level.time
			|| ent->client->ps.weapon != ent->client->pers.cmd.weapon && ent->s.eType != ET_NPC)
		{
			qboolean broke_out = qfalse;
			//if in an idle, break out
			switch (BG_UnstyleAnim(ent->client->ps.legsAnim))
			{
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_STAND9IDLE1:
			case BOTH_MENUIDLE1:
			case TORSO_WEAPONIDLE2:
			case TORSO_WEAPONIDLE3:
			case TORSO_WEAPONIDLE4:
			case TORSO_WEAPONREST2: // SP's gun idles (parity batch 9)
			case TORSO_WEAPONREST3:
			case TORSO_WEAPONREST4:
			case BOTH_WEAPONREST2P:
				ent->client->ps.legsTimer = 0;
				broke_out = qtrue;
				break;
			default:;
			}
			switch (BG_UnstyleAnim(ent->client->ps.torsoAnim))
			{
			case BOTH_STAND1IDLE1:
			case BOTH_STAND2IDLE1:
			case BOTH_STAND2IDLE2:
			case BOTH_STAND3IDLE1:
			case BOTH_STAND5IDLE1:
			case BOTH_STAND9IDLE1:
			case BOTH_MENUIDLE1:
			case TORSO_WEAPONIDLE2:
			case TORSO_WEAPONIDLE3:
			case TORSO_WEAPONIDLE4:
			case TORSO_WEAPONREST2:
			case TORSO_WEAPONREST3:
			case TORSO_WEAPONREST4:
			case BOTH_WEAPONREST2P:
				ent->client->ps.torsoTimer = 0;
				//brokeOut = qtrue;
				break;
			default:;
			}
		}
		//
		ent->client->idleHealth = ent->health + ent->client->ps.stats[STAT_ARMOR];
		VectorCopy(ent->client->ps.viewangles, ent->client->idleViewAngles);
		if (ent->client->idleTime < level.time)
		{
			ent->client->idleTime = level.time;
		}
	}
	else if (GunisMelee(ent) && level.time - ent->client->idleTime > 5000)
	{
		//been idle for 2 seconds

		const int idleAnim = BOTH_STAND1IDLE1;

		if (idleAnim < MAX_ANIMATIONS)
		{
			G_SetAnim(ent, ucmd, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}
	// SP G_CheckClientIdleGuns from here to the grenades: pistols rest after 3 s (two pistols: BOTH_WEAPONREST2P),
	// rifles and heavy weapons after 5 s, on the torso; grenades after 5 s on the torso (parity batch 9)
	else if (GunisShort(ent) && level.time - ent->client->idleTime > 3000)
	{
		const int idleAnim = ent->client->ps.eFlags & EF3_DUAL_WEAPONS ? BOTH_WEAPONREST2P : TORSO_WEAPONREST2;
		if (BG_HasAnimation(ent->localAnimIndex, idleAnim))
		{
			G_SetAnim(ent, ucmd, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}
	else if (GunisLong(ent) && level.time - ent->client->idleTime > 5000)
	{
		const int idleAnim = TORSO_WEAPONREST3;
		if (BG_HasAnimation(ent->localAnimIndex, idleAnim))
		{
			G_SetAnim(ent, ucmd, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}
	else if (GunisMassive(ent) && level.time - ent->client->idleTime > 5000)
	{
		const int idleAnim = TORSO_WEAPONREST4;
		if (BG_HasAnimation(ent->localAnimIndex, idleAnim))
		{
			G_SetAnim(ent, ucmd, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}
	else if (GunisBomb(ent) && level.time - ent->client->idleTime > 5000)
	{
		const int idleAnim = BOTH_STAND9IDLE1;
		if (BG_HasAnimation(ent->localAnimIndex, idleAnim))
		{
			G_SetAnim(ent, ucmd, SETANIM_TORSO, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}
	else if ((ent->s.weapon == WP_NOGHRI_STICK || ent->s.weapon == WP_TUSKEN_RIFLE)
		&& level.time - ent->client->idleTime > 5000)
	{// MP's own (MP uses these as melee weapons)
		G_SetAnim(ent, ucmd, SETANIM_TORSO, BOTH_STAND3IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	else
	{
		if (level.time - ent->client->idleTime > 5000)
		{
			//been idle for 2 seconds

			const int idleAnim = BOTH_STAND1IDLE1;

			if (idleAnim < MAX_ANIMATIONS)
			{
				G_SetAnim(ent, ucmd, SETANIM_BOTH, idleAnim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
		}
	}
}

static void NPC_Accelerate(const gentity_t* ent, const qboolean fullWalkAcc, const qboolean fullRunAcc)
{
	if (!ent->client || !ent->NPC)
	{
		return;
	}

	if (!ent->NPC->stats.acceleration)
	{
		//No acceleration means just start and stop
		ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
	}
	else if (ent->NPC->desiredSpeed <= ent->NPC->stats.walkSpeed)
	{
		//Only accelerate if at walkSpeeds
		if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed + ent->NPC->stats.acceleration)
		{
			ent->NPC->currentSpeed += ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed)
		{
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
		else if (fullWalkAcc && ent->NPC->desiredSpeed < ent->NPC->currentSpeed - ent->NPC->stats.acceleration)
		{
			//decelerate even when walking
			ent->NPC->currentSpeed -= ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
		{
			//stop on a dime
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
	}
	else
	{
		//Only decelerate if at runSpeeds
		if (fullRunAcc && ent->NPC->desiredSpeed > ent->NPC->currentSpeed + ent->NPC->stats.acceleration)
		{
			//Accelerate to runspeed
			ent->NPC->currentSpeed += ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed > ent->NPC->currentSpeed)
		{
			//accelerate instantly
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
		else if (fullRunAcc && ent->NPC->desiredSpeed < ent->NPC->currentSpeed - ent->NPC->stats.acceleration)
		{
			ent->NPC->currentSpeed -= ent->NPC->stats.acceleration;
		}
		else if (ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
		{
			ent->NPC->currentSpeed = ent->NPC->desiredSpeed;
		}
	}
}

/*
-------------------------
NPC_GetWalkSpeed
-------------------------
*/

static int NPC_GetWalkSpeed(const gentity_t* ent)
{
	int walk_speed = 0;

	if (ent->client == NULL || ent->NPC == NULL)
		return 0;

	switch (ent->client->playerTeam)
	{
	case NPCTEAM_PLAYER: //To shutup compiler, will add entries later (this is stub code)
	default:
		walk_speed = ent->NPC->stats.walkSpeed;
		break;
	}

	return walk_speed;
}

/*
-------------------------
NPC_GetRunSpeed
-------------------------
*/
static int NPC_GetRunSpeed(const gentity_t* ent)
{
	int run_speed = 0;

	if (ent->client == NULL || ent->NPC == NULL)
		return 0;

	// team no longer indicates species/race.  Use NPC_class to adjust speed for specific npc types
	switch (ent->client->NPC_class)
	{
	case CLASS_PROBE: // droid cases here to shut-up compiler
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_PROTOCOL:
	case CLASS_ATST: // hmm, not really your average droid
	case CLASS_MOUSE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SAND_CREATURE: // its file's speed as in SP: 300 against the player's 250 - he just gets away by running
		run_speed = ent->NPC->stats.runSpeed;
		break;

	default:
		if (ent->NPC->behaviorState == BS_CINEMATIC)
		{
			// (2026-12-22) as SP: the actors of a scene run at the speed the script gives them (SET_RUNSPEED), their ways are
			// timed for it. In md_twj_jedi's second scene Barriss ran 208 instead of 160
			run_speed = ent->NPC->stats.runSpeed;
			break;
		}
		run_speed = ent->NPC->stats.runSpeed * 1.3f; //rww - seems to slow in MP for some reason.
		break;
	}

	return run_speed;
}

//Seems like a slightly less than ideal method for this, could it be done on the client?
extern qboolean FlyingCreature(const gentity_t* ent);

static void G_CheckMovingLoopingSounds(gentity_t* ent, const usercmd_t* ucmd)
{
	if (ent->client)
	{
		if (ent->NPC && !VectorCompare(vec3_origin, ent->client->ps.moveDir) //moving using moveDir
			|| ucmd->forwardmove || ucmd->rightmove //moving using ucmds
			|| ucmd->upmove && FlyingCreature(ent) //flier using ucmds to move
			|| FlyingCreature(ent) && !VectorCompare(vec3_origin, ent->client->ps.velocity) && ent->health > 0)
			//flier using velocity to move
		{
			switch (ent->client->NPC_class)
			{
			case CLASS_R2D2:
				ent->s.loopSound = G_SoundIndex("sound/chars/r2d2/misc/r2_move_lp.wav");
				break;
			case CLASS_R5D2:
				ent->s.loopSound = G_SoundIndex("sound/chars/r2d2/misc/r2_move_lp2.wav");
				break;
			case CLASS_MARK2:
				ent->s.loopSound = G_SoundIndex("sound/chars/mark2/misc/mark2_move_lp");
				break;
			case CLASS_MOUSE:
				ent->s.loopSound = G_SoundIndex("sound/chars/mouse/misc/mouse_lp");
				break;
			case CLASS_PROBE:
				ent->s.loopSound = G_SoundIndex("sound/chars/probe/misc/probedroidloop");
			default:
				break;
			}
		}
		else
		{
			//not moving under your own control, stop loopSound
			if (ent->client->NPC_class == CLASS_R2D2 || ent->client->NPC_class == CLASS_R5D2
				|| ent->client->NPC_class == CLASS_MARK2 || ent->client->NPC_class == CLASS_MOUSE
				|| ent->client->NPC_class == CLASS_PROBE)
			{
				ent->s.loopSound = 0;
			}
		}
	}
}

static void G_HeldByMonster(gentity_t* ent, usercmd_t* ucmd)
{
	if (ent
		&& ent->client
		&& ent->client->ps.hasLookTarget)
		//NOTE: lookTarget is an entity number, so this presumes that client 0 is NOT a Rancor...
	{
		gentity_t* monster = &g_entities[ent->client->ps.lookTarget];
		if (G_HeldByMonsterPlayer(ent, monster, ucmd))
		{
			// held by a wampa / rancor player or bot (NPC_AI_Wampa.c), or just let go by it
			if (ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
			{
				VectorClear(ent->client->ps.velocity);
				G_SetOrigin(ent, ent->client->ps.origin);
				SetClientViewAngle(ent, ent->client->ps.viewangles);
				G_SetAngles(ent, ent->client->ps.viewangles);
				trap->LinkEntity((sharedEntity_t*)ent);
				ucmd->forwardmove = 0;
				ucmd->rightmove = 0;
				ucmd->upmove = 0;
			}
			return;
		}
		if (monster && monster->client)
		{
			//take the monster's waypoint as your own
			ent->waypoint = monster->waypoint;
			if (monster->s.NPC_class == CLASS_RANCOR)
			{
				//only possibility right now, may add Wampa and Sand Creature later
				BG_AttachToRancor(monster->ghoul2, //ghoul2 info
					monster->r.currentAngles[YAW],
					monster->r.currentOrigin,
					level.time,
					NULL,
					monster->modelScale,
					monster->client->ps.eFlags2 & EF2_GENERIC_NPC_FLAG,
					ent->client->ps.origin,
					ent->client->ps.viewangles,
					NULL);
			}
			else if (monster->s.NPC_class == CLASS_SAND_CREATURE)
			{
				BG_AttachToSandCreature(monster->ghoul2, //ghoul2 info
					monster->r.currentAngles[YAW],
					monster->r.currentOrigin,
					level.time,
					NULL,
					monster->modelScale,
					ent->client->ps.origin,
					ent->client->ps.viewangles,
					NULL);
			}
			VectorClear(ent->client->ps.velocity);
			G_SetOrigin(ent, ent->client->ps.origin);
			SetClientViewAngle(ent, ent->client->ps.viewangles);
			G_SetAngles(ent, ent->client->ps.viewangles);
			trap->LinkEntity((sharedEntity_t*)ent); //redundant?
		}
	}
	// don't allow movement, weapon switching, and most kinds of button presses
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
}

typedef enum tauntTypes_e
{
	TAUNT_TAUNT = 0,
	TAUNT_BOW,
	TAUNT_MEDITATE,
	TAUNT_FLOURISH,
	TAUNT_GLOAT,
	TAUNT_SURRENDER,
	TAUNT_RELOAD,
	TAUNT_STANCE // SP "combatstance"
} tauntTypes_t;

qboolean IsHoldingReloadableGun(const gentity_t* ent);
extern saberInfo_t* BG_MySaber(int clientNum, int saberNum);
extern qboolean PM_CrouchAnim(const int anim);
extern qboolean PM_LungeAnim(int anim);
extern qboolean PM_RollingAnim(int anim);
extern qboolean Block_Button_Held(const gentity_t* defender);
void WP_ReloadGun(gentity_t* ent);
void CancelReload(gentity_t* ent);
extern qboolean PM_RestAnim(int anim);
extern void bot_check_speak(gentity_t* self, const qboolean moving);
static void BotDelayedTauntReply(gentity_t* bot)
{
	bot_check_speak(bot, qfalse);

	// Clear think function so it doesn't repeat
	bot->think = NULL;
	bot->nextthink = 0;
}

// ======================================================================
// SP g_cmds.cpp G_SetTauntAnim, ported (taunt / bow / meditate / flourish / gloat / surrender / reload / combatstance).
// MP mapping: saber on/off = ps.saberHolstered (with the saber's on/off sounds), taunt voice = EV_TAUNT (the cgame
// picks the sound as SP's G_TauntSound does), NPC_class Vader/Desann/Tusken/Mando = the bot class, SP's
// friendlyfaction FACTION_NEUTRAL (the player has it from his character's NPC file) = G_TauntIsNeutral, SP's holster
// models are drawn by the MP cgame from saberHolstered.
// ======================================================================
static qboolean G_TauntIsVaderOrDesann(const gentity_t* ent)
{
	return ent->client->pers.botclass == BCLASS_VADER || ent->client->pers.botclass == BCLASS_DESANN ? qtrue : qfalse;
}

static qboolean G_TauntIsTusken(const gentity_t* ent)
{
	return ent->client->pers.botclass == BCLASS_TUSKEN_RAIDER || ent->client->pers.botclass == BCLASS_TUSKEN_SNIPER
		? qtrue : qfalse;
}

// SP NPC_IsMando: may taunt in the air
static qboolean G_TauntIsMando(const gentity_t* ent)
{
	switch (ent->client->pers.botclass)
	{
	case BCLASS_ROCKETTROOPER:
	case BCLASS_BOBAFETT:
	case BCLASS_MANDOLORIAN:
	case BCLASS_MANDOLORIAN1:
	case BCLASS_MANDOLORIAN2:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean G_TauntDualSabers(const gentity_t* ent)
{
	return ent->client->saber[1].model[0] ? qtrue : qfalse;
}

#include "g_neutralmodels.h"

// SP: the character's NPC file says "friendlyfaction FACTION_NEUTRAL" - a fighter without force powers (Grievous, the
// Praetorian Guards, the Purge Troopers ...), who taunts, flourishes and gloats the basic way whatever his saber style.
// The SP player gets the faction with the character (playermodel); here the model stands for the character: the exact
// model string, else its folder.
static qboolean G_TauntIsNeutral(const gentity_t* ent)
{
	char userinfo[MAX_INFO_STRING] = { 0 }, model[MAX_QPATH] = { 0 }, folder[MAX_QPATH] = { 0 };
	int n = 0;

	if (ent->s.number < 0 || ent->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);
	for (const char* s = G_PlayerModelString(ent->s.number, userinfo); s && *s && n < (int)sizeof model - 1; s++)
	{
		if (Q_IsColorString(s))
		{
			s++;
			continue;
		}
		model[n++] = *s;
	}
	model[n] = 0;
	Q_strncpyz(folder, model, sizeof folder);
	{
		char* slash = strchr(folder, '/');
		if (slash)
		{
			*slash = 0;
		}
	}
	for (int pass = 0; pass < 2; pass++)
	{
		const char* wanted = pass == 0 ? model : folder;

		for (int i = 0; i < (int)ARRAY_LEN(neutralModels); i++)
		{
			if (!Q_stricmp(neutralModels[i].model, wanted))
			{
				return neutralModels[i].neutral;
			}
		}
	}
	return qfalse;
}

// SP ps.SaberDeactivate() with the off sound of the saber that was on (second saber first)
static void G_TauntSaberOff(gentity_t* ent)
{
	if (ent->client->ps.saberHolstered >= 2)
	{
		return;
	}
	if (ent->client->ps.weapon == WP_SABER)
	{
		if (G_TauntDualSabers(ent) && ent->client->ps.saberHolstered == 0)
		{
			G_Sound(ent, CHAN_WEAPON, ent->client->saber[1].soundOff);
		}
		else
		{
			G_Sound(ent, CHAN_WEAPON, ent->client->saber[0].soundOff);
		}
	}
	ent->client->ps.saberHolstered = 2;
}

// SP ps.SaberActivate(): all blades on
static void G_TauntSaberOn(gentity_t* ent)
{
	if (ent->client->ps.saberHolstered == 0)
	{
		return;
	}
	if (ent->client->ps.weapon == WP_SABER)
	{
		if (ent->client->ps.saberHolstered == 1 && G_TauntDualSabers(ent))
		{
			G_Sound(ent, CHAN_WEAPON, ent->client->saber[1].soundOn);
		}
		else
		{
			G_Sound(ent, CHAN_WEAPON, ent->client->saber[0].soundOn);
		}
	}
	ent->client->ps.saberHolstered = 0;
}

static void G_TauntEvent(gentity_t* ent, int taunt, qboolean any_line);

// SP G_TauntSound
static void G_TauntSound(gentity_t* ent, const int taunt)
{
	if (BG_IsAlreadyinTauntAnim(ent->client->ps.legsAnim))
	{
		return;
	}
	G_TauntEvent(ent, taunt, qfalse);
}

// SP NPC_SetAnim(ent, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD): SP's anim as it is (no style remap)
static void G_TauntAnim(gentity_t* ent, const int parts, const int anim)
{
	BG_KeepStyleAnim(anim);
	NPC_SetAnim(ent, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

static int G_TauntEngageAnim(const animFlags_t* flags)
{
	return flags->isCountDooku ? BOTH_ENGAGETAUNT_DOOKU : BOTH_ENGAGETAUNT;
}

/*
The reload key in a vehicle (the team, 2026-12-14: "When in ATST the reload function should cool down / reload ATST
ammo not start the saber"). A vehicle's guns have their own ammo (ext_data/vehicles: the AT-ST's lasers 50 shots with
one back every 500 ms, its rockets 20 and none back), so after a while in the AT-STs nobody could fire any more. The
pilot's reload key fills every gun of his vehicle that is not full; none of them fires for VEH_RELOAD_TIME.
*/
#define VEH_RELOAD_TIME	2500

static void G_VehicleReload(const gentity_t* rider)
{
	const int vehNum = rider->client->ps.m_iVehicleNum;
	gentity_t* veh = vehNum > 0 && vehNum < MAX_GENTITIES ? &g_entities[vehNum] : NULL;
	qboolean filled = qfalse;

	if (!veh || !veh->inuse || !veh->client || veh->health <= 0 || !veh->m_pVehicle || !veh->m_pVehicle->m_pVehicleInfo
		|| veh->m_pVehicle->m_pPilot != (bgEntity_t*)rider)
	{
		return; // (its pilot only)
	}
	Vehicle_t* p_veh = veh->m_pVehicle;

	for (int i = 0; i < MAX_VEHICLE_WEAPONS; i++)
	{
		if (p_veh->m_pVehicleInfo->weapon[i].ID > VEH_WEAPON_BASE
			&& p_veh->weaponStatus[i].ammo < p_veh->m_pVehicleInfo->weapon[i].ammoMax)
		{
			p_veh->weaponStatus[i].ammo = p_veh->m_pVehicleInfo->weapon[i].ammoMax;
			veh->client->ps.ammo[i] = p_veh->weaponStatus[i].ammo; // (how the clients learn it, g_vehicles.c)
			filled = qtrue;
		}
	}
	if (!filled)
	{
		return; // (all full: nothing to reload, no pause)
	}
	for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
	{
		if (p_veh->m_iMuzzleWait[i] < level.time + VEH_RELOAD_TIME)
		{
			p_veh->m_iMuzzleWait[i] = level.time + VEH_RELOAD_TIME;
		}
	}
	G_SoundOnEnt(veh, CHAN_WEAPON, "sound/weapons/reload.mp3");
}

void G_SetTauntAnim(gentity_t* ent, int taunt)
{
	if (!ent || !ent->client)
	{
		return;
	}

	if (ent->client->ps.m_iVehicleNum)
	{
		// in a vehicle: the reload key is its guns' (G_VehicleReload). And no gesture of a rider nobody sees (an AT-ST
		// hides him): with a staff or two sabers the reload gesture and the flourish light the blades (G_TauntSaberOn)
		if (taunt == TAUNT_RELOAD)
		{
			G_VehicleReload(ent);
			return;
		}
		if (ent->client->ps.eFlags & EF_NODRAW)
		{
			return;
		}
	}

	const qboolean is_holding_block_button = ((ent->client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;//Normal Blocking
	const animFlags_t flags = BG_AnimStyleFlags(ent->client->ps.animStyle);

	if (ent->painDebounceTime > level.time)
	{
		return;
	}

	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (ent->client->ps.emplacedIndex)
	{// MP: on an emplaced gun
		return;
	}

	if (BG_IsAlreadyinTauntAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (taunt != TAUNT_RELOAD)
	{
		if (PM_CrouchAnim(ent->client->ps.legsAnim) ||
			PM_CrouchAnim(ent->client->ps.torsoAnim) ||
			PM_RestAnim(ent->client->ps.legsAnim) ||
			PM_RestAnim(ent->client->ps.torsoAnim))
		{// no taunts in a crouch or rest anim
			return;
		}
	}

	if (is_holding_block_button || Block_Button_Held(ent))
	{
		return;
	}

	if (manual_saberblocking(ent))
	{
		return;
	}

	if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING)
	{
		return;
	}

	if (ent->client->ps.m_iVehicleNum)
	{// SP G_IsRidingVehicle
		return;
	}

	// MP fix: rocket lock bug
	BG_ClearRocketLock(&ent->client->ps);

	if (!ent->client->ps.torsoTimer
		&& !ent->client->ps.legsTimer && ent->client->ps.weaponTime <= 0 && ent->client->ps.saberLockTime < level.time)
	{
		const qboolean moving = PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim) ? qtrue : qfalse;
		int anim = -1;

		switch (taunt)
		{
		case TAUNT_TAUNT:
			G_TauntSound(ent, TAUNT_TAUNT);

			if (ent->client->ps.weapon != WP_SABER)
			{
				if (G_TauntIsVaderOrDesann(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
				}
				else if (ent->client->ps.weapon == WP_DISRUPTOR)
				{
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
				}
				else
				{
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4);
				}
			}
			else if (G_TauntIsNeutral(ent))
			{// SP: no force powers, the basic taunt
				G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
			}
			else if (ent->client->saber[0].tauntAnim != -1)
			{
				anim = ent->client->saber[0].tauntAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].tauntAnim != -1)
			{
				anim = ent->client->saber[1].tauntAnim;
			}
			else
			{
				switch (ent->client->ps.fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					if (flags.isCountDooku)
					{
						// (2026-12-21) Count Dooku taunts in the fast and the Tavion style as in the strong one (as SP)
						G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
						break;
					}
					G_TauntSaberOff(ent);
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_GESTURE1);
					break;
				case SS_MEDIUM:
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER
					G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
					break;
				case SS_DUAL:
					G_TauntSaberOn(ent);
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT);
					break;
				case SS_STAFF:
					G_TauntSaberOn(ent);
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT);
					break;
				default:;
				}
			}
			break;
		case TAUNT_BOW:
			if (ent->client->ps.weapon != WP_SABER)
			{
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_BOW);
			}
			else if (ent->client->saber[0].bowAnim != -1)
			{
				anim = ent->client->saber[0].bowAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].bowAnim != -1)
			{
				anim = ent->client->saber[1].bowAnim;
			}
			else
			{
				G_TauntSaberOff(ent);
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_BOW);
			}
			break;
		case TAUNT_MEDITATE:
			if (ent->client->ps.weapon != WP_SABER)
			{// Gunner meditating
				if (moving)
				{//TORSO ONLY
					if (G_TauntIsVaderOrDesann(ent))
					{
						G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
					}
					else if (ent->client->ps.weapon == WP_DISRUPTOR || G_TauntIsTusken(ent))
					{
						G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
					}
					else
					{
						G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL1);
					}
				}
				else if (G_TauntIsVaderOrDesann(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_MEDITATE_SABER);
				}
				else
				{
					anim = BOTH_MEDITATE;
				}
			}
			else if (ent->client->saber[0].meditateAnim != -1)
			{// Unless the .sab file states a different anim.
				anim = ent->client->saber[0].meditateAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].meditateAnim != -1)
			{// Unless the .sab file states a different anim.
				anim = ent->client->saber[1].meditateAnim;
			}
			else if (moving)
			{//TORSO ONLY
				if (G_TauntIsTusken(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
				}
				else
				{
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL1);
				}
			}
			else
			{
				G_TauntSaberOff(ent);
				anim = BOTH_MEDITATE_SABER; // SP with g_SerenityJediEngineMode on (MD MP always is)
			}
			break;
		case TAUNT_FLOURISH:
			G_TauntSound(ent, TAUNT_FLOURISH);

			if (ent->client->ps.weapon != WP_SABER)
			{
				if (G_TauntIsVaderOrDesann(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
				}
				else if (ent->client->ps.weapon == WP_DISRUPTOR)
				{
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
				}
				else
				{
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL2);
				}
			}
			else if (G_TauntIsNeutral(ent))
			{// SP: no force powers, the fast style's flourish on the upper body (the saber stays as it is)
				G_TauntAnim(ent, SETANIM_TORSO, flags.isBenKenobi ? BOTH_SHOWOFF_FAST_BEN
					: flags.isObiWanEP3 ? BOTH_SHOWOFF_FAST_OBI3
					: flags.isKyloRen ? BOTH_SHOWOFF_FAST_REN : BOTH_SHOWOFF_FAST);
			}
			else if (ent->client->saber[0].flourishAnim != -1)
			{
				anim = ent->client->saber[0].flourishAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].flourishAnim != -1)
			{
				anim = ent->client->saber[1].flourishAnim;
			}
			else if ((ent->client->ps.fd.saberAnimLevel == SS_FAST || ent->client->ps.fd.saberAnimLevel == SS_TAVION)
				&& G_TauntDualSabers(ent))
			{
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_DUAL);
			}
			else
			{
				const int parts = moving ? SETANIM_TORSO : SETANIM_BOTH; // walking / running: torso only

				switch (ent->client->ps.fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					if (flags.isBenKenobi)
					{
						G_TauntAnim(ent, parts, BOTH_SHOWOFF_FAST_BEN);
					}
					else if (flags.isObiWanEP3)
					{
						G_TauntAnim(ent, parts, BOTH_SHOWOFF_FAST_OBI3);
					}
					else if (flags.isKyloRen)
					{
						G_TauntAnim(ent, parts, BOTH_SHOWOFF_FAST_REN);
					}
					else
					{
						G_TauntAnim(ent, parts, BOTH_SHOWOFF_FAST);
					}
					break;
				case SS_MEDIUM:
					G_TauntAnim(ent, parts, BOTH_SHOWOFF_MEDIUM);
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER
					G_TauntAnim(ent, parts, BOTH_SHOWOFF_STRONG);
					break;
				case SS_DUAL:
					G_TauntAnim(ent, parts, BOTH_SHOWOFF_DUAL);
					break;
				case SS_STAFF:
					G_TauntAnim(ent, parts, BOTH_SHOWOFF_STAFF);
					break;
				default:;
				}
				G_TauntSaberOn(ent);
			}
			break;
		case TAUNT_GLOAT:
			G_TauntSound(ent, TAUNT_GLOAT);

			if (ent->client->ps.weapon != WP_SABER)
			{
				if (G_TauntIsVaderOrDesann(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
				}
				else if (ent->client->ps.weapon == WP_DISRUPTOR)
				{
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
				}
				else
				{
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL3);
				}
			}
			else if (G_TauntIsNeutral(ent))
			{// SP: no force powers, the basic gloat
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_VICTORY_FAST);
			}
			else if (ent->client->saber[0].gloatAnim != -1)
			{
				anim = ent->client->saber[0].gloatAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].gloatAnim != -1)
			{
				anim = ent->client->saber[1].gloatAnim;
			}
			else
			{// the saber goes on (SP: walking / running or standing, the same torso anims)
				G_TauntSaberOn(ent);

				switch (ent->client->ps.fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_VICTORY_FAST);
					break;
				case SS_MEDIUM:
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_VICTORY_MEDIUM);
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_VICTORY_STRONG);
					break;
				case SS_DUAL:
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_VICTORY_DUAL);
					break;
				case SS_STAFF:
					G_TauntAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STAFF);
					break;
				default:;
				}
			}
			break;
		case TAUNT_SURRENDER:
			G_TauntSound(ent, TAUNT_SURRENDER);

			if (ent->client->ps.weapon != WP_SABER)
			{
				if (G_TauntIsVaderOrDesann(ent))
				{
					G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
				}
				else if (moving)
				{//TORSO ONLY
					if (ent->client->ps.weapon == WP_DISRUPTOR)
					{
						G_TauntAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1);
					}
					else
					{
						G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4);
					}
				}
				else if (ent->client->ps.torsoAnim != BOTH_COWER1 && ent->client->ps.torsoAnim != BOTH_COWER1_START)
				{
					anim = BOTH_COWER1_START;
				}
				else if (ent->client->ps.torsoAnim == BOTH_COWER1_START)
				{
					anim = BOTH_COWER1;
				}
			}
			else if (ent->client->saber[0].surrenderAnim != -1)
			{
				anim = ent->client->saber[0].surrenderAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].surrenderAnim != -1)
			{
				anim = ent->client->saber[1].surrenderAnim;
			}
			else if (G_TauntIsVaderOrDesann(ent))
			{
				G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
			}
			else if (moving)
			{//TORSO ONLY
				G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4);
			}
			else
			{
				G_TauntSaberOff(ent);
				anim = PLAYER_SURRENDER_START;
			}
			break;
		case TAUNT_RELOAD:
			if (IsHoldingReloadableGun(ent) && g_AllowReload.integer == 1) // (2026-12-15) SP's switch
			{
				if (ent->reloadTime > 0)
				{
					CancelReload(ent);
				}
				else
				{
					WP_ReloadGun(ent);
				}
				break;
			}
			switch (ent->client->ps.fd.saberAnimLevel)
			{
			case SS_FAST:
			case SS_TAVION:
				G_TauntSaberOff(ent);
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_GESTURE1);
				break;
			case SS_MEDIUM:
			case SS_STRONG:
			case SS_DESANN:
			case SS_BLASTER: // SS_BLASTER
				G_TauntAnim(ent, SETANIM_TORSO, G_TauntEngageAnim(&flags));
				break;
			case SS_DUAL:
				G_TauntSaberOn(ent);
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT);
				break;
			case SS_STAFF:
				G_TauntSaberOn(ent);
				G_TauntAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT);
				break;
			default:;
			}
			break;
		case TAUNT_STANCE:
			G_TauntSound(ent, TAUNT_STANCE);

			if (ent->client->ps.weapon != WP_SABER)
			{
				G_TauntAnim(ent, SETANIM_TORSO, flags.isGalenMarek ? BOTH_ATTACK_COMMAND_GALEN : BOTH_ATTACK_COMMAND);
			}
			else if (ent->client->saber[0].combatstanceAnim != -1)
			{
				anim = ent->client->saber[0].combatstanceAnim;
			}
			else if (G_TauntDualSabers(ent) && ent->client->saber[1].combatstanceAnim != -1)
			{
				anim = ent->client->saber[1].combatstanceAnim;
			}
			else
			{
				switch (ent->client->ps.fd.saberAnimLevel)
				{
				case SS_FAST:
				case SS_DUAL:
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL1);
					break;
				case SS_TAVION:
				case SS_STAFF:
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL2);
					break;
				case SS_MEDIUM:
					G_TauntAnim(ent, SETANIM_TORSO, flags.isGalenMarek ? BOTH_ORDER_RECIVED_GALEN : BOTH_ORDER_RECIVED);
					break;
				case SS_STRONG:
					G_TauntAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4);
					break;
				case SS_DESANN:
					G_TauntAnim(ent, SETANIM_TORSO, flags.isGalenMarek ? BOTH_ATTACK_COMMAND_GALEN : BOTH_ATTACK_COMMAND);
					break;
				default:;
				}
			}
			break;
		default:;
		}

		if (anim != -1)
		{
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE || G_TauntIsMando(ent))
			{
				int parts = SETANIM_TORSO;

				if (anim != BOTH_ENGAGETAUNT && anim != BOTH_ENGAGETAUNT_DOOKU)
				{
					parts = SETANIM_BOTH;
					VectorClear(ent->client->ps.velocity);
				}
				G_TauntAnim(ent, parts, anim);
			}
		}
	}
}

void G_SetsaberdownorAnim(gentity_t* ent)
{
	if (ent->client->ps.saberLockTime >= level.time)
	{
		return;
	}

	if (PM_InKataAnim(ent->client->ps.legsAnim) ||
		PM_InKataAnim(ent->client->ps.torsoAnim) ||
		PM_InLedgeMove(ent->client->ps.legsAnim) ||
		PM_InLedgeMove(ent->client->ps.torsoAnim) ||
		IsSurrendering(ent))
	{
		return;
	}
	if (ent->client->ps.weapon == WP_SABER)
	{
		if (ent->client->ps.saberHolstered == 2)
		{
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
		else
		{
			ent->client->ps.saberHolstered = 2;
			if (ent->client->saber[0].soundOff)
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOff);
			}
			if (ent->client->saber[1].soundOff &&
				ent->client->saber[1].model[0])
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOff);
			}
			//prevent anything from being done for 400ms after holster
			ent->client->ps.weaponTime = 400;
		}
	}
	else
	{
		if (IsHoldingReloadableGun(ent) && g_AllowReload.integer == 1) //mp (2026-12-15: SP's switch)
		{
			if (ent->reloadTime > 0)
			{
				CancelReload(ent);
			}
			else
			{
				WP_ReloadGun(ent);
			}
		}
		else
		{
			G_SetTauntAnim(ent, TAUNT_TAUNT);
		}
	}
}

// ============================================================================
// G_RemoveGunnerAimFlagEnt
//
// Server-side version of gunner aim flag removal.
// Called from g_active.c when reloading or other actions should stop aiming.
// ============================================================================
static void G_RemoveGunnerAimFlagEnt(gentity_t* ent, qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate ent and ent->client
	// ----------------------------------------------------------------------
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlagENT ERROR: ent or ent->client is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove aiming flag when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if aiming flag is active
		if ((ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			ent->client->ps.communicatingflags &= ~(1u << CF_AIMINGGUN);

			// Mirror server-side aiming state
			ent->client->IsAiming = qfalse;
		}
	}
}

//// reload ////

static int ReloadTime(const gentity_t* ent)
{
	if (ent->client->ps.weapon == WP_FLECHETTE)
	{
		return 1000;
	}
	if (ent->client->ps.weapon == WP_ROCKET_LAUNCHER)
	{
		return 3000;
	}
	return 300;
}

static int PainTime(const gentity_t* ent)
{
	if (ent->client->ps.weapon == WP_FLECHETTE)
	{
		return 250;
	}
	if (ent->client->ps.weapon == WP_ROCKET_LAUNCHER)
	{
		return 500;
	}
	return 150;
}

int fire_deley_time()
{
	return 500;
}

qboolean IsHoldingReloadableGun(const gentity_t* ent)
{
	switch (ent->s.weapon)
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
	case WP_BRYAR_PISTOL:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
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

static int ClipSize(const int ammo, gentity_t* ent)
{
	switch (ammo)
	{
	case AMMO_BLASTER:
		return 20;
	case AMMO_POWERCELL:
		return 30;
	case AMMO_METAL_BOLTS:
		return 50;
	case AMMO_ROCKETS:
		return 2;
	default:;
	}
	return -1;
}

static int MagazineSize(const int ammo, gentity_t* ent)
{
	switch (ammo)
	{
	case AMMO_BLASTER:
		return 75;
	case AMMO_POWERCELL:
		return 75;
	case AMMO_METAL_BOLTS:
		return 100;
	case AMMO_ROCKETS:
		return 3;
	default:;
	}
	return -1;
}

// SP WP_ReloadGun's anim choice (g_active.cpp): the reload / recharge / overheat fail anim by weapon kind - one or two
// pistols, rocket launcher, the rest rifle-held - and animation style (Jango's pistols, Ben's pistol recharge, battle
// droid's rifle). MP had one generic anim for each. Falls back to that if the model's anims lack the chosen one.
typedef enum
{
	G_GUNANIM_RELOAD,
	G_GUNANIM_CHARGE,
	G_GUNANIM_FAIL
} gunAnimKind_t;

extern void G_GunStancePlay(gentity_t* ent, int clip); // bg_pmove.c: 4 reload, 5 failed reload, 6 recharge (GUNCLIP_*)
static int G_GunAnim(const gentity_t* ent, const gunAnimKind_t kind)
{
	static const int generic[3] = { BOTH_RELOAD, BOTH_RECHARGE, BOTH_RELOADFAIL };
	const animFlags_t flags = BG_AnimStyleFlags(ent->client->ps.animStyle);
	const int weapon = ent->s.weapon;
	int anim = 0;

	if (weapon == WP_BRYAR_PISTOL || weapon == WP_BRYAR_OLD || weapon == WP_REY || weapon == WP_JANGO
		|| weapon == WP_REBELBLASTER || weapon == WP_CLONEPISTOL)
	{
		const qboolean dual = (ent->client->ps.eFlags & EF3_DUAL_WEAPONS) ? qtrue : qfalse; // as PM_MoveDualPistols
		if (dual)
		{
			static const int dualAnims[3] = { BOTH_2PISTOLRELOAD, BOTH_2PISTOLCHARGE, BOTH_2PISTOLFAIL };
			static const int dualJango[3] = { BOTH_2PISTOLRELOAD_JANGO, BOTH_2PISTOLCHARGE_JANGO, BOTH_2PISTOLFAIL_JANGO };
			anim = flags.isJango ? dualJango[kind] : dualAnims[kind];
		}
		else
		{
			static const int pistol[3] = { BOTH_PISTOLRELOAD, BOTH_PISTOLCHARGE, BOTH_PISTOLFAIL };
			static const int pistolJango[3] = { BOTH_PISTOLRELOAD_JANGO, BOTH_PISTOLCHARGE_JANGO, BOTH_PISTOLFAIL_JANGO };
			anim = flags.isJango ? pistolJango[kind] : pistol[kind];
			if (kind == G_GUNANIM_CHARGE && flags.isBenKenobi)
			{
				anim = BOTH_PISTOLCHARGE_BEN;
			}
		}
	}
	else if (weapon == WP_ROCKET_LAUNCHER)
	{
		static const int rocket[3] = { BOTH_ROCKETRELOAD, BOTH_ROCKETCHARGE, BOTH_ROCKETFAIL };
		anim = rocket[kind];
	}
	else
	{
		static const int rifle[3] = { BOTH_RIFLERELOAD, BOTH_RIFLERECHARGE, BOTH_RIFLEFAIL };
		static const int rifleDroid[3] = { BOTH_RIFLERELOAD_BDROID, BOTH_RIFLERECHARGE_BDROID, BOTH_RIFLEFAIL_BDROID };
		anim = flags.isBattleDroid ? rifleDroid[kind] : rifle[kind];
	}

	if (ent->localAnimIndex < 0 || G_EntAnims(ent)[anim].numFrames <= 0)
	{
		return generic[kind];
	}
	return anim;
}

void WP_ReloadGun(gentity_t* ent)
{
	if (ent->reloadCooldown > level.time)
	{
		return;
	}

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}

	if (IsHoldingReloadableGun(ent))
	{
		if (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
		{
			if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_FAIL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_GunStancePlay(ent, 5); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
			}
			G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
			G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
			G_Damage(ent, NULL, NULL, NULL, ent->r.currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
			ent->reloadTime = level.time + PainTime(ent);
		}
		else
		{
			if (ent->s.weapon == WP_BRYAR_OLD ||
				ent->s.weapon == WP_BLASTER ||
				ent->s.weapon == WP_BRYAR_PISTOL ||
				ent->s.weapon == WP_BATTLEDROID ||
				ent->s.weapon == WP_THEFIRSTORDER ||
				ent->s.weapon == WP_REBELBLASTER ||
				ent->s.weapon == WP_REY ||
				ent->s.weapon == WP_JANGO)
			{
				if (ent->client->ps.ammo[AMMO_BLASTER] < ClipSize(AMMO_BLASTER, ent))
				{
					ent->client->ps.ammo[AMMO_BLASTER] += MagazineSize(AMMO_BLASTER, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_RELOAD), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 4); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_CHARGE), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 6); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else if (ent->s.weapon == WP_DISRUPTOR ||
				ent->s.weapon == WP_BOWCASTER ||
				ent->s.weapon == WP_DEMP2 ||
				ent->s.weapon == WP_REBELRIFLE ||
				ent->s.weapon == WP_BOBA)
			{
				if (ent->client->ps.ammo[AMMO_POWERCELL] < ClipSize(AMMO_POWERCELL, ent))
				{
					ent->client->ps.ammo[AMMO_POWERCELL] += MagazineSize(AMMO_POWERCELL, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_RELOAD), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 4); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_CHARGE), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 6); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_REPEATER ||
				ent->s.weapon == WP_FLECHETTE ||
				ent->s.weapon == WP_CONCUSSION ||
				ent->s.weapon == WP_CLONECARBINE ||
				ent->s.weapon == WP_CLONERIFLE ||
				ent->s.weapon == WP_CLONECOMMANDO ||
				ent->s.weapon == WP_Z6_ROTARY_CANNON ||
				ent->s.weapon == WP_CLONEPISTOL)
			{
				if (ent->client->ps.ammo[AMMO_METAL_BOLTS] < ClipSize(AMMO_METAL_BOLTS, ent))
				{
					ent->client->ps.ammo[AMMO_METAL_BOLTS] += MagazineSize(AMMO_METAL_BOLTS, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_RELOAD), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 4); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_CHARGE), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 6); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else if (ent->s.weapon == WP_ROCKET_LAUNCHER)
			{
				if (ent->client->ps.ammo[AMMO_ROCKETS] < ClipSize(AMMO_ROCKETS, ent))
				{
					ent->client->ps.ammo[AMMO_ROCKETS] += MagazineSize(AMMO_ROCKETS, ent);
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_RELOAD), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 4); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");
					ent->reloadTime = level.time + ReloadTime(ent);
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_CHARGE), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_GunStancePlay(ent, 6); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
					G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/recharge.mp3");
				}
			}
			else
			{
				ent->reloadTime = 0;
			}
			ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
			bg_reduce_blaster_mishap_level_advanced(&ent->client->ps);
		}
	}
}

// An AI gunner (bot or NPC) fires an overheated gun on like a player who isn't watching his gun's heat: it misfires
// and hurts him (FireOverheatFail). After one or two of those he notices: he lets go of the trigger, the gun cools as
// a player's does, and once it is cool enough to reload (below 12, as for a player) he reloads it (WP_ReloadGun).
static int g_aiOverheatMisfires[MAX_GENTITIES];
static int g_aiOverheatNotice[MAX_GENTITIES];	// misfires before he notices (1 or 2)
static int g_aiOverheatLast[MAX_GENTITIES];
static qboolean g_aiOverheatHold[MAX_GENTITIES];

static void G_AIOverheatMisfired(const gentity_t* ent)
{
	const int n = ent->s.number;

	if (n < 0 || n >= MAX_GENTITIES
		|| (n < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC))
	{
		return; // a human player decides for himself
	}
	if (!g_aiOverheatMisfires[n] || level.time - g_aiOverheatLast[n] > 5000)
	{
		g_aiOverheatMisfires[n] = 0;
		g_aiOverheatNotice[n] = Q_irand(1, 2);
	}
	g_aiOverheatMisfires[n]++;
	g_aiOverheatLast[n] = level.time;
	if (g_aiOverheatMisfires[n] >= g_aiOverheatNotice[n])
	{
		g_aiOverheatHold[n] = qtrue;
	}
}

// ClientThink_real, before the command is used: an AI gunner who noticed his gun is overheated
static void G_AIOverheatThink(gentity_t* ent, usercmd_t* ucmd)
{
	const int n = ent->s.number;

	if (n < 0 || n >= MAX_GENTITIES || !g_aiOverheatHold[n])
	{
		return;
	}
	if (!ent->client || ent->health <= 0 || !IsHoldingReloadableGun(ent))
	{
		g_aiOverheatHold[n] = qfalse;
		g_aiOverheatMisfires[n] = 0;
		return;
	}
	ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK); // hands off the trigger: the gun cools
	if (ent->client->ps.BlasterAttackChainCount < BLASTERMISHAPLEVEL_TWELVE && ent->reloadTime < level.time
		&& ent->client->ps.weaponTime <= 0 && ent->client->ps.weaponstate != WEAPON_CHARGING
		&& ent->client->ps.weaponstate != WEAPON_CHARGING_ALT)
	{
		ent->reloadTime = 0;
		WP_ReloadGun(ent); // the player's reload: anim, sound, clip, and the gun's heat back to none
		g_aiOverheatHold[n] = qfalse;
		g_aiOverheatMisfires[n] = 0;
	}
}

void FireOverheatFail(gentity_t* ent)
{
	if (IsHoldingReloadableGun(ent))
	{
		if (ent->s.weapon == WP_DROIDEKA)
		{
			NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else
		{
			NPC_SetAnim(ent, SETANIM_TORSO, G_GunAnim(ent, G_GUNANIM_FAIL), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			G_GunStancePlay(ent, 5); // standing in a gun stance: the set's whole-body clip instead (bg_gunStance)
		}
		G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(ent, NULL, NULL, NULL, ent->r.currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		ent->reloadTime = level.time + PainTime(ent);

		if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
		{
			G_RemoveGunnerAimFlagEnt(ent, qtrue);
		}
		G_AIOverheatMisfired(ent); // bots / NPCs: after one or two of these they reload (G_AIOverheatThink)
	}
}

void CancelReload(gentity_t* ent)
{
	ent->reloadTime = 0;
	ent->reloadCooldown = level.time + 500;

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}
}

void cancel_firing(gentity_t* ent)
{
	ent->reloadTime = 0;
	ent->weaponfiredelaytime = level.time + 500;

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		G_RemoveGunnerAimFlagEnt(ent, qtrue);
	}
}
////////////////////// reload

static qboolean IsGunner(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_NOGHRI_STICK:
	case WP_TUSKEN_RIFLE:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_BRYAR_OLD:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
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

qboolean Bot_Is_Saber_ClassNum(const int botclass);

qboolean Bot_Is_Saber_Class(gentity_t* ent)
{
	// Evasion/Weapon Switching/etc...
	return Bot_Is_Saber_ClassNum(ent->client->pers.botclass);
}

// Is this class (bclass_t) a saber user (Jedi / Sith)? Also used for a class the player will respawn as.
qboolean Bot_Is_Saber_ClassNum(const int botclass)
{
	switch (botclass)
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
		break;
	default:
		return qfalse;
	}
	return qtrue;
}

qboolean Bot_Is_Allowed_to_use_force(gentity_t* ent)
{
	switch (ent->client->pers.botclass)
	{
	case BCLASS_ALORA:
	case BCLASS_DESANN:
	case BCLASS_CULTIST:
	case BCLASS_JEDI:
	case BCLASS_KYLE:
	case BCLASS_RAY:
	case BCLASS_JEDIMASTER:
	case BCLASS_JEDITRAINER:
	case BCLASS_DUELS:
	case BCLASS_LUKE:
	case BCLASS_MORGANKATARN:
	case BCLASS_REBORN_TWIN:
	case BCLASS_REBORN_MASTER:
	case BCLASS_REBORN:
	case BCLASS_ROSH_PENIN:
	case BCLASS_SABER_DROID:
	case BCLASS_TAVION:
	case BCLASS_SHADOWTROOPER:
	case BCLASS_SERENITY:
	case BCLASS_CADENCE:
	case BCLASS_YODA:
	case BCLASS_PADAWAN:
	case BCLASS_GRIEVOUS:
	case BCLASS_SITHLORD:
	case BCLASS_DOOKU:
	case BCLASS_VADER:
	case BCLASS_SITH:
	case BCLASS_APPRENTICE:
	case BCLASS_JEDIKNIGHT1:
	case BCLASS_JEDIKNIGHT2:
	case BCLASS_JEDIKNIGHT3:
	case BCLASS_SMUGGLER3:
	case BCLASS_SABERNOFP:
	case BCLASS_MANDO_SABER_NO_FP_ARMOUR:
	case BCLASS_PAZVIZSLA:
	case BCLASS_SITHWORRIOR1:
	case BCLASS_SITHWORRIOR2:
	case BCLASS_SITHWORRIOR3:
	case BCLASS_SITHINQUISITOR1:
	case BCLASS_SITHINQUISITOR2:
	case BCLASS_SITHINQUISITOR3:
	case BCLASS_STAFFDARK:
	case BCLASS_STAFF:
	case BCLASS_UNSTABLESABER:
	case BCLASS_OBIWAN:
	case BCLASS_CHEWIE:
	case BCLASS_ROCKETTROOPER:
	case BCLASS_MANDOLORIAN:
	case BCLASS_MANDOLORIAN1:
	case BCLASS_MANDOLORIAN2:
	case BCLASS_TROOPER3:
	case BCLASS_BOUNTYHUNTER1:
	case BCLASS_BOBAFETT:
	case BCLASS_TUSKEN_RAIDER:
	case BCLASS_WOOKIE:
	case BCLASS_WOOKIEMELEE:
	case BCLASS_FORCE_DARK_NO_SABER:
	case BCLASS_FORCE_LIGHT_NO_SABER:
		break;
	default:
		return qfalse;
	}
	return qtrue;
}

// (the team, 2026-12-13: as Yoda, a dash right after landing from a jump broke jumping until he changed his character)
// ClientThink_real's button chain ends in an "else" that takes back the flags of what a button started - the dash,
// the kick, the saber smash, the stun - once none of them is held. The size classes - the undersized Jedi (Yoda) and
// the over- and undersized gunners - have their own branch before it and never got there: a dash its own branch did
// not end itself (it is skipped as soon as the legs play no running clip or the button is let go) left CF_DASHING
// set for good, and pm_check_jump (bg_pmove.c) allows no jump while it is set. The same for the other three.
static void G_ClearButtonActionFlags(gclient_t* client)
{
	client->ps.communicatingflags &= ~(1 << CF_DASHING | 1 << CF_KICKING | 1 << CF_SABERSMASHING);
	if (client->ps.weapon != WP_STUN_BATON)
	{
		client->ps.communicatingflags &= ~(1 << CF_STUNNING);
	}
}

static qboolean Is_Oversized_Gunner(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if ((client->pers.botmodelscale == BOTZIZE_TALLISH ||
		client->pers.botmodelscale == BOTZIZE_TALL ||
		client->pers.botmodelscale == BOTZIZE_LARGE ||
		client->pers.botmodelscale == BOTZIZE_LARGER ||
		client->pers.botmodelscale == BOTZIZE_MASSIVE) && !Bot_Is_Saber_Class(ent))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Is_Undersized_Gunner(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if ((client->pers.botmodelscale == BOTZIZE_TINY ||
		client->pers.botmodelscale == BOTZIZE_SMALLEST ||
		client->pers.botmodelscale == BOTZIZE_SMALLER ||
		client->pers.botmodelscale == BOTZIZE_SMALL) && !Bot_Is_Saber_Class(ent))
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean Is_Undersized_Jedi(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if ((client->pers.botmodelscale == BOTZIZE_TINY ||
		client->pers.botmodelscale == BOTZIZE_SMALLEST ||
		client->pers.botmodelscale == BOTZIZE_SMALLER ||
		client->pers.botmodelscale == BOTZIZE_SMALL) && Bot_Is_Saber_Class(ent))
	{
		return qtrue;
	}
	return qfalse;
}

// (2026-12-20) a client who only watches does not breathe: a spectator (free or following someone) or a duel / siege
// player waiting his turn. His class stays Vader's after he left the game, and the breath went on at his place for ever.
static qboolean G_VaderBreathWatching(const gentity_t* ent)
{
	const gclient_t* client = ent->client;

	return ent->s.number < MAX_CLIENTS && (client->sess.sessionTeam == TEAM_SPECTATOR
		|| client->sess.spectatorState != SPECTATOR_NOT || client->tempSpectate >= level.time
		|| client->ps.pm_type == PM_SPECTATOR) ? qtrue : qfalse;
}

extern const char* G_PlayerModelString(int clientNum, const char* userinfo);

/*
===========================
Starkiller's breath behind a closed helmet or mask (2026-12-23)

The Sith Stalker armor, Lord Starkiller, Lord Starkiller on Tatooine and Deak Starkiller breathe as Vader does (the
same setting, the same rules when not), each with the breath of his mask: slow and deep at rest, quicker on the run,
heavy in a fight or a sprint, hurt when a third of his health or less is left. Not the outfits with only a hood, nor
the skins without the mask. The breath has its own channel: it cuts off no word of his, and no word cuts it off.
===========================
*/
static qboolean G_MaskedStarkiller(const gentity_t* ent)
{
	static const char* masked[] = { "sithstalker", "lord_stk", "lord_stk_tat", "starkiller_mcquarrie" };
	char model[MAX_QPATH] = { 0 }; // "folder/skin" (a player), "models/players/folder/model.glm*skin" (an NPC)
	char* folder = model;
	char* rest = NULL;

	if (ent->s.number < MAX_CLIENTS)
	{
		char userinfo[MAX_INFO_STRING] = { 0 };

		trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);
		Q_strncpyz(model, G_PlayerModelString(ent->s.number, userinfo), sizeof model);
	}
	else
	{
		trap->GetConfigstring(CS_MODELS + ent->s.modelIndex, model, sizeof model);
		if (Q_stricmpn(model, "models/players/", 15))
		{
			return qfalse;
		}
		folder = model + 15;
	}
	rest = strchr(folder, '/');
	if (rest)
	{
		*rest++ = 0;
	}
	{
		const int len = (int)strlen(folder);

		if (len > 3 && !Q_stricmp(folder + len - 3, "_mp"))
		{// (an MP copy of the model)
			folder[len - 3] = 0;
		}
	}
	for (size_t i = 0; i < ARRAY_LEN(masked); i++)
	{
		if (!Q_stricmp(folder, masked[i]))
		{
			return rest && strstr(rest, "nomask") ? qfalse : qtrue;
		}
	}
	return qfalse;
}

static void G_StarkillerBreath(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if (ent->health <= client->ps.stats[STAT_MAX_HEALTH] / 3)
	{
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/starkiller/breath/hurt1.wav"));
		client->VaderBreathTime = level.time + 2300;
	}
	else if (PM_SaberInAttack(client->ps.saberMove)
		|| client->ps.PlayerEffectFlags & (1 << PEF_SPRINTING | 1 << PEF_WEAPONSPRINTING))
	{
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/starkiller/breath/heavy%d.wav", Q_irand(1, 2))));
		client->VaderBreathTime = level.time + 2700;
	}
	else if (PM_RunningAnim(client->ps.legsAnim))
	{
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/starkiller/breath/run%d.wav", Q_irand(1, 4))));
		client->VaderBreathTime = level.time + 2700;
	}
	else
	{
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/starkiller/breath/slow%d.wav", Q_irand(1, 4))));
		client->VaderBreathTime = level.time + 4300;
	}
}

static void CG_BreathPuffsVader(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if (ent->health < 1 || client->VaderBreathTime > level.time || G_VaderBreathWatching(ent))
	{
		return;
	}

	if (ent->s.eFlags & EF_NODRAW)
	{
		return;
	}

	if (in_camera)
	{
		return;
	}

	if (level.scriptVaderBreath || level.scriptVaderBreathDamaged)
	{// SP: while a script has set its breath, the breath of normal play is off
		return;
	}

	if (PM_CrouchAnim(client->ps.legsAnim) ||
		PM_CrouchAnim(client->ps.torsoAnim) ||
		PM_LungeAnim(client->ps.torsoAnim) ||
		PM_RollingAnim(client->ps.legsAnim))
	{
		return;
	}

	if (G_MaskedStarkiller(ent))
	{
		G_StarkillerBreath(ent);
		return;
	}

	if (client->pers.botclass == BCLASS_VADER || client->NPC_class == CLASS_VADER)
	{
		if (ent->health < 50)
		{
			if (ent->health < 20)
			{
				G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/chars/darthvader/breath3.mp3"));
			}
			else
			{
				G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/chars/darthvader/breath4.mp3"));
			}
		}
		else
		{
			if (client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING ||
				client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING)
			{
				G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/chars/darthvader/vader_fast_breath.mp3"));
			}
			else
			{
				// 2026-11-10 (audit): "if (!Q_irand(0, 4))" had the same code in both branches; kept one
				G_Sound(ent, CHAN_VOICE, G_SoundIndex("sound/chars/darthvader/breath2.mp3"));
			}
		}
	}

	if (PM_SaberInAttack(client->ps.saberMove))
	{
		client->VaderBreathTime = level.time + 4000; // every 4 seconds.
	}
	else
	{
		if (PM_RunningAnim(ent->client->ps.legsAnim))
		{
			client->VaderBreathTime = level.time + 3000; // every 2 seconds.
		}
		else
		{
			client->VaderBreathTime = level.time + 6000; // every 6 seconds.
		}
	}
}

// Missions: a script's SET_VADERBREATH / SET_VADERDAMAGEDBREATH (SP CG_SetVaderBreath / CG_SetVaderBreathDamaged). While
// a cutscene is shown, a Vader breathes every 4 seconds with the breath of his suit. SP knows its Vaders by their NPC
// type; a player is one by his class.
static void G_ScriptVaderBreath(gentity_t* ent, const qboolean damaged)
{
	gclient_t* client = ent->client;
	const char* type = ent->NPC_type ? ent->NPC_type : "";
	const qboolean sprinting = client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING
		|| client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING ? qtrue : qfalse;
	const qboolean isSuit = (ent->s.number < MAX_CLIENTS && client->pers.botclass == BCLASS_VADER)
		|| !Q_stricmp(type, "md_vader") || !Q_stricmp(type, "md_vader_ep3") || !Q_stricmp(type, "md_vader_tv")
		|| !Q_stricmp(type, "md_vader_anh") || !Q_stricmp(type, "md_vader_ds") || !Q_stricmp(type, "md_vad_vr") ? qtrue : qfalse;
	const qboolean isTfu = !Q_stricmp(type, "md_vad_tfu") ? qtrue : qfalse;
	const qboolean isBattleWorn = !Q_stricmp(type, "md_vader_bw") || !Q_stricmp(type, "md_vad2_tfu") ? qtrue : qfalse;
	const char* sound = NULL;

	if (ent->health < 1 || client->VaderBreathTime > level.time || ent->s.eFlags & EF_NODRAW || !in_camera
		|| G_VaderBreathWatching(ent))
	{
		return;
	}

	if (PM_CrouchAnim(client->ps.legsAnim) ||
		PM_CrouchAnim(client->ps.torsoAnim) ||
		PM_LungeAnim(client->ps.torsoAnim) ||
		PM_RollingAnim(client->ps.legsAnim))
	{
		return;
	}

	if (damaged)
	{
		if (isSuit || isTfu)
		{
			sound = sprinting ? "sound/chars/darthvader/vader_fast_breath.mp3" : "sound/chars/darthvader/breath3.mp3";
		}
		else if (isBattleWorn)
		{
			sound = sprinting ? "sound/chars/darthvader/vader_fast_breath.mp3" : "sound/chars/darthvader/breath4.mp3";
		}
	}
	else if (isSuit)
	{
		if (ent->health <= client->ps.stats[STAT_MAX_HEALTH] / 3)
		{
			sound = "sound/chars/darthvader/breath3.mp3";
		}
		else
		{
			sound = sprinting ? "sound/chars/darthvader/vader_fast_breath.mp3" : "sound/chars/darthvader/breath1.mp3";
		}
	}
	else if (isTfu)
	{
		sound = sprinting ? "sound/chars/darthvader/vader_fast_breath.mp3" : "sound/chars/darthvader/breath2.mp3";
	}
	else if (isBattleWorn)
	{
		sound = sprinting ? "sound/chars/darthvader/vader_fast_breath.mp3" : "sound/chars/darthvader/breath3.mp3";
	}

	if (sound)
	{
		G_Sound(ent, CHAN_VOICE, G_SoundIndex(sound));
	}
	client->VaderBreathTime = level.time + 4000; // (in a cutscene: every 4 seconds)
}

/*
==============
ClientThink

This will be called once for each client frame, which will
usually be a couple times for each server frame on fast clients.

If "g_synchronousClients 1" is set, this will be called exactly
once for each server frame, which makes for smooth demo recording.
==============
*/
extern qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);
extern qboolean player_locked;
extern qboolean g_standard_humanoid(gentity_t* self);
extern void Weapon_AltStun_Fire(gentity_t* ent);

extern void WP_SaberWearThink(gentity_t* ent, int msec);

#define NOJUMP_TAUNT_COOLDOWN 3000

// The taunt sound of a taunt (G_TauntSound / G_SetTauntAnim) and of G_NoJumpTaunt: the droids have no taunt sounds, so
// they play their own chatter: the protocol droid one of its JK2 "use" conversation lines (sound/chars/protocol/misc/
// 30proNNN, base assets), a different set for taunt / flourish / gloat (any_line: any of them, for the jump / crouch
// taunt); R2, R5, gonk and mouse their beeps. Everyone else the model's taunt sound (EV_TAUNT).
static void G_TauntEvent(gentity_t* ent, const int taunt, const qboolean any_line)
{
	static const int taunt_lines[] = { 3, 5, 6, 7, 8 };
	static const int flourish_lines[] = { 9, 10, 11, 12 };
	static const int gloat_lines[] = { 13, 15, 16 };
	static const int any_lines[] = { 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16 };
	const char* sound = NULL;

	switch (ent->client->ps.botclass)
	{
	case BCLASS_PROTOCOL:
		if (!any_line && taunt == TAUNT_TAUNT)
		{
			sound = va("sound/chars/protocol/misc/30pro%03d.mp3", taunt_lines[Q_irand(0, (int)ARRAY_LEN(taunt_lines) - 1)]);
		}
		else if (!any_line && taunt == TAUNT_FLOURISH)
		{
			sound = va("sound/chars/protocol/misc/30pro%03d.mp3", flourish_lines[Q_irand(0, (int)ARRAY_LEN(flourish_lines) - 1)]);
		}
		else if (!any_line && taunt == TAUNT_GLOAT)
		{
			sound = va("sound/chars/protocol/misc/30pro%03d.mp3", gloat_lines[Q_irand(0, (int)ARRAY_LEN(gloat_lines) - 1)]);
		}
		else
		{
			sound = va("sound/chars/protocol/misc/30pro%03d.mp3", any_lines[Q_irand(0, (int)ARRAY_LEN(any_lines) - 1)]);
		}
		break;
	case BCLASS_R2D2:
		sound = va("sound/chars/r2d2/misc/r2d2talk0%d.wav", Q_irand(1, 3));
		break;
	case BCLASS_R5D2:
		sound = va("sound/chars/r5d2/misc/r5talk%d.wav", Q_irand(1, 4));
		break;
	case BCLASS_GONK:
		sound = va("sound/chars/gonk/misc/gonktalk%d.wav", Q_irand(1, 2));
		break;
	case BCLASS_MOUSE:
		sound = va("sound/chars/mouse/misc/mousego%d.wav", Q_irand(1, 3));
		break;
	default:
		break;
	}
	if (sound)
	{
		G_Sound(ent, CHAN_VOICE, G_SoundIndex(sound));
	}
	else
	{
		G_AddEvent(ent, EV_TAUNT, taunt);
	}
}

// The jump key of a model that can't jump (no jump anim on its skeleton, or a droid class SP never lets jump) plays a
// taunt instead: the model's own taunt-like anim when its skeleton has one, and its taunt sound (EV_TAUNT falls back
// through *taunt / *anger / *victory...). Human players only (bots press jump all the time), at most every
// NOJUMP_TAUNT_COOLDOWN ms. The crouch key of a model with no crouch anim (BG_AnimSetCantCrouch: protocol droid, R2/R5,
// gonk...; pmove keeps it standing) plays the same taunt, with the same cooldown.
static void G_NoJumpTaunt(gentity_t* ent, const usercmd_t* ucmd)
{
	// BOTH_TALK1: the protocol droid's gesturing (its only taunt-like anim; long, so on the torso only)
	static const int taunt_anims[] = { BOTH_ENGAGETAUNT, BOTH_GESTURE1, TORSO_HANDSIGNAL4, BOTH_ALERT1, BOTH_STAND1TO2, BOTH_TALK1 };
	gclient_t* client = ent->client;
	const qboolean jump_pressed = ucmd->upmove > 0 ? qtrue : qfalse;
	const qboolean crouch_pressed = ucmd->upmove < 0 ? qtrue : qfalse;
	const qboolean jump_new = jump_pressed && !client->noJumpTauntHeld ? qtrue : qfalse;
	const qboolean crouch_new = crouch_pressed && !client->noCrouchTauntHeld ? qtrue : qfalse;

	client->noJumpTauntHeld = jump_pressed;
	client->noCrouchTauntHeld = crouch_pressed;

	if ((!jump_new && !crouch_new) || ent->r.svFlags & SVF_BOT || ent->s.eType == ET_NPC)
	{
		return;
	}
	if (jump_new
		&& !BG_AnimSetCantJump(ent->localAnimIndex)
		&& !(level.gametype != GT_SIEGE && BG_ClassCantJump(client->ps.botclass)))
	{
		return;
	}
	if (crouch_new && (ent->waterlevel >= 2 || !BG_AnimSetCantCrouch(ent->localAnimIndex)))
	{
		return;
	}
	if (client->noJumpTauntTime > level.time
		|| client->ps.stats[STAT_HEALTH] <= 0
		|| client->ps.pm_type != PM_NORMAL
		|| client->ps.m_iVehicleNum
		|| client->ps.groundEntityNum == ENTITYNUM_NONE
		|| client->ps.weaponTime > 0)
	{
		return;
	}

	for (int i = 0; i < (int)ARRAY_LEN(taunt_anims); i++)
	{
		if (BG_HasAnimation(ent->localAnimIndex, taunt_anims[i]))
		{
			const qboolean standing = client->ps.velocity[0] * client->ps.velocity[0]
				+ client->ps.velocity[1] * client->ps.velocity[1] < 100.0f ? qtrue : qfalse;
			NPC_SetAnim(ent, standing && taunt_anims[i] != BOTH_TALK1 ? SETANIM_BOTH : SETANIM_TORSO, taunt_anims[i],
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			break;
		}
	}
	G_TauntEvent(ent, TAUNT_TAUNT, qtrue);
	client->noJumpTauntTime = level.time + NOJUMP_TAUNT_COOLDOWN;
}

extern void ForceDarkStasis(gentity_t* self); // w_force.c
extern void ForceProjection(gentity_t* self); // w_force.c

// SP G_SaberLockStrength (AMD mode), the part every push adds to: the saber's lockBonus, +1 for a two-handed saber, +1
// and its lockBonus for a lit second saber, the rage level, or -1 while recovering from rage (2026-11-03, batch 4;
// MP's lock pushes had only the saber offense / skill / button part)
static int G_SaberLockBaseStrength(const gentity_t* ent)
{
	const gclient_t* cl = ent->client;
	int strength = cl->saber[0].lockBonus;

	if (cl->saber[0].saberFlags & SFL_TWO_HANDED)
	{
		strength += 1;
	}
	if (cl->saber[1].model[0] && cl->ps.saberHolstered == 0)
	{
		strength += 1 + cl->saber[1].lockBonus;
	}
	if (cl->ps.fd.forcePowersActive & 1 << FP_RAGE)
	{
		strength += cl->ps.fd.forcePowerLevel[FP_RAGE];
	}
	else if (cl->ps.fd.forceRageRecoveryTime > level.time)
	{
		strength--;
	}
	return strength;
}

// (2026-12-14) SP's character checks (client->NPC_class) for MP: an NPC has its NPC_class, a player his class from
// his model (pers.botclass, g_classmodels.h) - SP's player is checked by NPC_class too, MP's player has none
static qboolean G_SprintCharacter(const gentity_t* ent, const int npcClass, const int botClass)
{
	if (ent->s.eType == ET_NPC || ent->NPC)
	{
		return ent->client->NPC_class == npcClass ? qtrue : qfalse;
	}
	return botClass != BCLASS_NONE && ent->client->pers.botclass == botClass ? qtrue : qfalse;
}

// (2026-12-15) SP CommandNPCtoAttack (g_active.cpp): the use button orders an ally NPC to attack the enemy under the
// crosshair (server cvar g_allowattackorder, default 1 as SP). The caller plays BOTH_ATTACK_COMMAND (Galen Marek's style:
// _GALEN) and calls out - *chase when the enemy is 512 or more away from the ally, else *anger when it is in front of
// the ally, *look when it is behind - the ally answers with BOTH_ORDER_RECIVED and takes the enemy, the enemy is marked
// for 5 s (the caller's cgame draws it with g_allowattackordermarker 1, cg_players.c) and the next order can follow
// after 5 s. SP takes the ally of the player's team within 1024 that thought last in the frame (nearAllies); MP takes
// the nearest one within 1024 (no vehicle), for every human player - bots give no orders.
#define ALLY_CALLOUT_RANGE	1024.0f
#define ALLY_CALLOUT_TIME	5000
static int allyCalloutTime[MAX_CLIENTS];

static gentity_t* G_AllyCalloutFriend(const gentity_t* caller)
{
	gentity_t* nearest = NULL;
	float nearestDist = ALLY_CALLOUT_RANGE * ALLY_CALLOUT_RANGE;

	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ally = &g_entities[i];

		if (!ally->inuse || !ally->NPC || !ally->client || ally->health <= 0 || ally->client->NPC_class == CLASS_VEHICLE
			|| ally->client->playerTeam != caller->client->playerTeam)
		{
			continue;
		}
		const float dist = DistanceSquared(ally->r.currentOrigin, caller->r.currentOrigin);

		if (dist <= nearestDist)
		{
			nearest = ally;
			nearestDist = dist;
		}
	}
	return nearest;
}

extern void NPC_FollowerOrdered(const gentity_t* ally, const gentity_t* enemy); // NPC_senses.c

static void G_AllyCallout(gentity_t* caller)
{
	trace_t tr;
	vec3_t eyes, forward, end;
	const int callerNum = caller->s.number;

	if (!g_allowattackorder.integer
		|| allyCalloutTime[callerNum] > level.time && allyCalloutTime[callerNum] - level.time <= ALLY_CALLOUT_TIME)
	{
		// (the second test survives a level.time reset on a new map)
		return;
	}
	gentity_t* ourFriend = G_AllyCalloutFriend(caller);

	if (!ourFriend)
	{
		return;
	}
	VectorCopy(caller->r.currentOrigin, eyes);
	eyes[2] += 20.0f;
	AngleVectors(caller->client->ps.viewangles, forward, NULL, NULL);
	VectorMA(eyes, 16384, forward, end);
	trap->Trace(&tr, eyes, vec3_origin, vec3_origin, end, callerNum, MASK_SHOT, qfalse, 0, 0);

	if (tr.fraction >= 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
	{
		// nothing or the world: no order
		return;
	}
	gentity_t* tracedEnemy = &g_entities[tr.entityNum];

	if (!tracedEnemy->client || tracedEnemy->s.eType != ET_PLAYER && tracedEnemy->s.eType != ET_NPC
		|| tracedEnemy->health <= 0 || tracedEnemy->client->playerTeam == ourFriend->client->playerTeam)
	{
		return;
	}
	NPC_FollowerOrdered(ourFriend, tracedEnemy);
	G_SetEnemy(ourFriend, tracedEnemy);
	G_SetAnim(caller, NULL, SETANIM_TORSO, BG_AnimStyleFlags(caller->client->ps.animStyle).isGalenMarek
		? BOTH_ATTACK_COMMAND_GALEN : BOTH_ATTACK_COMMAND, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	int callout;

	if (Distance(ourFriend->r.currentOrigin, tracedEnemy->r.currentOrigin) >= 512)
	{
		callout = Q_irand(EV_CHASE1, EV_CHASE3);
	}
	else
	{
		// ally -> enemy against the ally's facing (1 = straight ahead, -1 = behind)
		vec3_t dir, friendFwd;
		const vec3_t friendYaw = { 0.0f, ourFriend->client->ps.viewangles[YAW], 0.0f };

		VectorSubtract(tracedEnemy->r.currentOrigin, ourFriend->r.currentOrigin, dir);
		dir[2] = 0.0f;
		VectorNormalize(dir);
		AngleVectors(friendYaw, friendFwd, NULL, NULL);
		callout = DotProduct(friendFwd, dir) >= 0.2f ? Q_irand(EV_ANGER1, EV_ANGER3) : Q_irand(EV_LOOK1, EV_LOOK2);
	}
	G_AddEvent(caller, callout, 0);
	G_SetAnim(ourFriend, NULL, SETANIM_TORSO, BG_AnimStyleFlags(ourFriend->client->ps.animStyle).isGalenMarek
		? BOTH_ORDER_RECIVED_GALEN : BOTH_ORDER_RECIVED, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	trap->SendServerCommand(callerNum, va("allymark %d %d", tracedEnemy->s.number, ALLY_CALLOUT_TIME));
	allyCalloutTime[callerNum] = level.time + ALLY_CALLOUT_TIME;
}

extern qboolean G_MissionStoryGear(void);
extern int WP_ThermalCookTime(const gentity_t* ent); // g_weapon.c (g_thermalCook)
extern void WP_ThermalCookWarn(gentity_t* ent);
extern void G_AdjustAnglesForBFKick(gentity_t* self);
extern void G_UseHint(gentity_t* ent);

static void ClientThink_real(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}

	gclient_t* client = NULL;
	pmove_t pmove = { 0 };
	int old_event_sequence = 0;
	int msec = 0;
	usercmd_t* ucmd = NULL;
	qboolean isNPC = qfalse;
	qboolean controlledByPlayer = qfalse;
	qboolean killJetFlags = qtrue;
	qboolean isFollowing = qfalse;
	playerState_t* ps = &ent->client->ps;

	client = ent->client;

	qboolean HoldingStun = ent->client->ps.communicatingflags & 1 << CF_STUNNING ? qtrue : qfalse;

	// mark the time, so the connection sprite can be removed
	ucmd = &ent->client->pers.cmd;

	if (inGameCinematic)
	{
		//don't update the game world if an ROQ files is running.
		return;
	}

	G_AIOverheatThink(ent, ucmd); // an AI gunner who noticed his gun overheating: off the trigger, then reload

	if (ent->s.eType == ET_NPC)
	{
		isNPC = qtrue;
	}

	// don't think if the client is not yet connected (and thus not yet spawned in)
	if (client->pers.connected != CON_CONNECTED && !isNPC)
	{
		return;
	}

	if (!isNPC && ent->flags & FL_LOCK_PLAYER_WEAPONS && ent->s.number < MAX_CLIENTS)
	{
		// Missions, g_missionStoryGear 1: a script locked his weapons (SET_LOCK_PLAYER_WEAPONS, g_ICARUScb.c) - as SP's
		// cgame (CG_NextWeapon_f ...), no weapon change: he keeps the one in hand
		if (G_MissionStoryGear())
		{
			ucmd->weapon = client->ps.weapon;
		}
	}

	if (!isNPC && ent->s.number < MAX_CLIENTS)
	{
		// a script switched his weapon (g_ICARUScb.c G_ScriptWeaponSwitch): until his moves carry it, as if they did
		if (client->scriptWeaponTime)
		{
			if (ucmd->weapon == client->scriptWeapon || level.time > client->scriptWeaponTime)
			{
				client->scriptWeaponTime = 0;
			}
			else
			{
				ucmd->weapon = client->scriptWeapon;
			}
		}
		// Missions, the story's gear: empty hands (a script's SET_WEAPON WP_NONE) don't strike, as SP's - until he takes
		// up a weapon (not while a script locks them)
		if (client->missionHandsEmpty)
		{
			// (not WP_NONE: Pmove puts a dead player's weapon there - he died with them empty and comes back so)
			if (client->ps.weapon > WP_NONE && client->ps.weapon != WP_MELEE)
			{
				client->missionHandsEmpty = qfalse;
			}
			else if (client->ps.stats[STAT_HEALTH] > 0) // (dead, his attack key respawns him)
			{
				ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_KICK | BUTTON_THERMALTHROW);
			}
		}
	}

	if (isNPC)
	{
		const gentity_t* controller = G_ViewEntityController(ent);

		if (controller)
		{
			// a player looks through this NPC and steers it (G_SetViewEntity): his keys and mouse move it, as SP
			const int serverTime = ucmd->serverTime;
			const byte weapon = ucmd->weapon;

			*ucmd = controller->client->viewEntityCmd;
			ucmd->serverTime = serverTime;
			ucmd->weapon = weapon;
			ucmd->generic_cmd = 0;
			controlledByPlayer = qtrue;
		}
	}
	else if (client->ps.viewEntity)
	{
		G_ViewEntityThink(ent, ucmd);
	}
	if (!isNPC && client->viewEntityGhost && !client->ps.viewEntity)
	{
		G_ViewEntityGhostEnd(ent); // (left the NPC: solid again once nobody stands in him)
	}
	else if (client->viewEntityKeysHeld)
	{
		if (client->viewEntityKeysHeld & 1 && ucmd->upmove > 0)
		{
			ucmd->upmove = 0;
		}
		else
		{
			client->viewEntityKeysHeld &= ~1;
		}
		if (client->viewEntityKeysHeld & 2 && ucmd->buttons & BUTTON_BLOCK)
		{
			ucmd->buttons &= ~BUTTON_BLOCK;
		}
		else
		{
			client->viewEntityKeysHeld &= ~2;
		}
		if (client->viewEntityKeysHeld & 4 && ucmd->buttons & BUTTON_USE)
		{
			// (the use key he left a security camera with: it would put him back in at once)
			ucmd->buttons &= ~BUTTON_USE;
		}
		else
		{
			client->viewEntityKeysHeld &= ~4;
		}
	}

	if (!isNPC && (G_Pazaak_IsPlaying(ent->s.number) || G_Shop_BotTalkingTo(ent->s.number) >= 0))
	{
		// he sits at a Pazaak board (g_pazaak.c), or a bot talks to a player (talk question / shop): no moving, fighting
		// or using anything until the match / talk is over; the talk balloon shows (BUTTON_TALK, 2026-11-02)
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		ucmd->buttons = BUTTON_TALK;
		ucmd->generic_cmd = 0;
	}

	if (ent->client->ps.ManualMBlockingTime <= level.time && ent->client->ps.ManualMBlockingTime > 0)
	{
		ent->client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
		ent->client->ps.ManualMBlockingTime = 0;
	}
	if (ent->client->isHacking == -100 && ent->client->ps.hackingTime <= level.time)
	{
		ItemUse_Sentry2(ent);
		ent->client->isHacking = qfalse;
	}
	if (ent->sentryDeadThink <= level.time && ent->sentryDeadThink > 0)
	{
		ent->client->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << HI_SENTRY_GUN;
		ent->sentryDeadThink = 0;
	}
	if (ent->forceFieldThink <= level.time && ent->forceFieldThink > 0)
	{
		ent->client->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << HI_SHIELD;
		ent->forceFieldThink = 0;
	}

	// The bot pending flags live in client->botPendingFlags, not ps.stats[STAT_VIEWLOCK] (whose bits are the
	// LOCK_* movement/view locks: any bit there froze the bot).
	if (ent->client->ps.weapon != WP_SABER)
	{
		// Pending saber actions are meaningless without a saber; don't let them linger.
		client->botPendingFlags = 0;
	}

	// Delayed BOTH_STAND1TO2 animation
	if (client->botPendingFlags & BOT_PENDING_STAND_ANIM)
	{
		if (level.time >= ps->botPendingStandTime)
		{
			G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_STAND1TO2,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

			client->botPendingFlags &= ~BOT_PENDING_STAND_ANIM;
		}
	}

	// Delayed saber-style switch
	if (client->botPendingFlags & BOT_SABER_PENDING_MASK)
	{
		if (level.time >= ps->botPendingStyleTime)
		{
			Cmd_SaberAttackCycle_f(ent);
			client->botPendingFlags &= ~BOT_SABER_PENDING_MASK;
		}
	}

	// This code was moved here from clientThink to fix a problem with g_synchronousClients
	// being set to 1 when in vehicles.
	// (an AI pilot drives his the same way, as in SP: the space maps' ships, ai_fighter.c, and the swoop riders, AI_Vehicle.c)
	if ((ent->s.number < MAX_CLIENTS || ent->NPC && ent->client->NPC_class != CLASS_VEHICLE)
		&& ent->client->ps.m_iVehicleNum)
	{
		//driving a vehicle
		if (g_entities[ent->client->ps.m_iVehicleNum].client)
		{
			gentity_t* veh = &g_entities[ent->client->ps.m_iVehicleNum];

			if (veh->m_pVehicle &&
				veh->m_pVehicle->m_pPilot == (bgEntity_t*)ent)
			{
				//only take input from the pilot...
				veh->client->ps.commandTime = ent->client->ps.commandTime;
				memcpy(&veh->m_pVehicle->m_ucmd, &ent->client->pers.cmd, sizeof(usercmd_t));
				if (veh->m_pVehicle->m_ucmd.buttons & BUTTON_TALK)
				{
					//forced input if "chat bubble" is up
					veh->m_pVehicle->m_ucmd.buttons = BUTTON_TALK;
					veh->m_pVehicle->m_ucmd.forwardmove = 0;
					veh->m_pVehicle->m_ucmd.rightmove = 0;
					veh->m_pVehicle->m_ucmd.upmove = 0;
				}
			}
		}
	}

	isFollowing = client->ps.pm_flags & PMF_FOLLOW ? qtrue : qfalse;

	if (!isFollowing)
	{
		if (level.gametype == GT_SIEGE &&
			client->siegeClass != -1 &&
			bgSiegeClasses[client->siegeClass].saberStance)
		{ //the class says we have to use this stance set.
			if (!(bgSiegeClasses[client->siegeClass].saberStance & (1 << client->ps.fd.saberAnimLevel)))
			{ //the current stance is not in the bitmask, so find the first one that is.
				int i = SS_FAST;

				while (i < SS_NUM_SABER_STYLES)
				{
					if (bgSiegeClasses[client->siegeClass].saberStance & (1 << i))
					{
						if (i == SS_DUAL
							&& client->ps.saberHolstered == 1)
						{//one saber should be off, adjust saberAnimLevel accordinly
							client->ps.fd.saber_anim_levelBase = i;
							client->ps.fd.saberAnimLevel = SS_FAST;
							client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
						}
						else if (i == SS_STAFF
							&& client->ps.saberHolstered == 1
							&& client->saber[0].singleBladeStyle != SS_NONE)
						{//one saber or blade should be off, adjust saberAnimLevel accordinly
							client->ps.fd.saber_anim_levelBase = i;
							client->ps.fd.saberAnimLevel = client->saber[0].singleBladeStyle;
							client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
						}
						else
						{
							client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = i;
							client->ps.fd.saberDrawAnimLevel = i;
						}
						break;
					}

					i++;
				}
			}
		}
		else if (client->saber[0].model[0] && client->saber[1].model[0])
		{ //with two sabs always use akimbo style
			if (client->ps.saberHolstered == 1)
			{//one saber should be off, adjust saberAnimLevel accordinly
				client->ps.fd.saber_anim_levelBase = SS_DUAL;
				client->ps.fd.saberAnimLevel = SS_FAST;
				client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
			}
			else
			{
				if (!WP_SaberStyleValidForSaber(&client->saber[0], &client->saber[1], client->ps.saberHolstered, client->ps.fd.saberAnimLevel))
				{//only use dual style if the style we're trying to use isn't valid
					client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = SS_DUAL;
				}
				client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
			}
		}
		else
		{
			if (client->saber[0].stylesLearned == (1 << SS_STAFF))
			{ //then *always* use the staff style
				client->ps.fd.saber_anim_levelBase = SS_STAFF;
			}
			if (client->ps.fd.saber_anim_levelBase == SS_STAFF)
			{//using staff style
				if (client->ps.saberHolstered == 1
					&& client->saber[0].singleBladeStyle != SS_NONE)
				{//one blade should be off, adjust saberAnimLevel accordinly
					client->ps.fd.saberAnimLevel = client->saber[0].singleBladeStyle;
					client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
				}
				else
				{
					client->ps.fd.saberAnimLevel = SS_STAFF;
					client->ps.fd.saberDrawAnimLevel = client->ps.fd.saberAnimLevel;
				}
			}
		}
	}

	if (client && client->ps.eFlags2 & EF2_SCEPTER
		&& client->saber[0].model[0] && !client->saber[1].model[0]
		&& !(client->saber[0].saberFlags & SFL_TWO_HANDED))
	{
		// Ragnos' scepter is in her left hand (the Possessed Tavion bot, ai_main.c): she only fights in SS_DUAL, saber in
		// the right hand, scepter in the left (DH 2026-10-24). Set every frame, so no style change (bots switch styles at
		// random, g_client.c) sticks
		client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = SS_DUAL;
		client->ps.fd.saberDrawAnimLevel = SS_DUAL;
	}

	if (client && ent->s.eType == ET_NPC && client->ps.eFlags2 & EF2_SCEPTER
		&& ent->s.loopSound && client->ps.torsoAnim != BOTH_TAVION_SWORDPOWER
		&& ent->s.loopSound == G_SoundIndex("sound/weapons/scepter/recharge.wav"))
	{
		// (her AI starts and stops the loop of the scepter's beam, AI_Jedi.c, but only starts the one of the recharging)
		ent->s.loopSound = 0;
	}

	// SS_BLASTER is Kyle Katarn's style only: anyone else is moved off it every frame, however he got it
	// (bot style pick, NPC file, give all, setforceall); G_ValidSaberStyle refuses it too
	if (client && (client->ps.fd.saberAnimLevel == SS_BLASTER || client->ps.fd.saber_anim_levelBase == SS_BLASTER)
		&& !G_SaberBlasterKyleModel(ent))
	{
		client->ps.fd.saber_anim_levelBase = client->ps.fd.saberAnimLevel = SS_MEDIUM;
		client->ps.fd.saberDrawAnimLevel = SS_MEDIUM;
		client->saberCycleQueue = SS_MEDIUM;
		client->saberStylesKnown &= ~(1 << SS_BLASTER);
	}

	// Kyle bots / NPCs keep SS_BLASTER: the pistol out of saber reach, the saber close up (g_saberAIBlaster, 2026-11-15,
	// item 371). Bots pick pistol / saber in ai_main.c bot_saber_blaster, NPCs here (their ucmd, before Pmove)
	if (client && !isFollowing)
	{
		G_SaberBlasterAIStyle(ent);
		if (isNPC)
		{
			G_SaberBlasterAI(ent, ent->enemy, g_npcspskill.integer, ucmd);
		}
	}

	if (client && !isFollowing && client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		G_HeldByMonster(ent, ucmd);
	}

	// DH 2026-10-26: a wampa / rancor player or bot grabs, holds and eats like the SP AI (g_monsterGrab)
	if (client && !isFollowing)
	{
		G_MonsterPlayerThink(ent, ucmd);
	}

	if (client && client->ps.clientNum < MAX_CLIENTS)
	{
		//player stuff
		if (G_IsMission())
		{
			G_MissionGatherThink(); // the players come along with the lead after a cutscene / a script's move
		}
		if (G_MissionInCutscene())
		{
			// a mission's cutscene plays out unseen while the players go on (g_ICARUScb.c G_MissionCutsceneSkip)
			G_MissionCutsceneSkip();
		}
		// a cutscene is skipped by any newly pressed key (BUTTON_ANY: every key, also the weapon / force keys and
		// the mouse buttons), not only use; not in its first half second (2026-11-16, DH)
		qboolean cine_pressed = qfalse;
		{
			static int cine_prev_buttons[MAX_CLIENTS];
			const int now = ucmd->buttons & ~BUTTON_TALK;
			cine_pressed = now & ~cine_prev_buttons[client->ps.clientNum] && level.time - g_cameraStartTime >= 500
				? qtrue : qfalse;
			cine_prev_buttons[client->ps.clientNum] = now;
		}
		if (in_camera)
		{
			// any player's key press skips the cutscene for everyone (g_ICARUScb.c G_CameraSkip; 2026-11-16, DH). The
			// old automatic skip (g_skipcutscenes 1, the default, and 2) is gone: its skip script never ran, so it only
			// kept the key from working, and g_missionCutscenes 1 asks for the cutscenes to be watched
			// (2026-12-21: switched off in a solo game, it is skipped without a key - once its script has had the time
			// to name its skip script)
			if (!skippingCutscene && (cine_pressed || G_MissionAutoSkip() && level.time - g_cameraStartTime >= 100))
			{
				G_CameraSkip(ent);
				// (2026-12-12: not if its skip script turned the camera off at once - ICam_Disable has cleared it; set
				// again here it stayed on, and the next cutscene's key did nothing: t2_dpred's intro_skip, then the
				// docking bay's 22 s could not be skipped)
				skippingCutscene = in_camera;
				return;
			}
			G_CameraSkipThink();
		}

		if (in_camera || G_MissionFastSkip()) // (or a cutscene runs on fast in co-op, the screen black)
		{
			// nothing but the skip works while the camera runs (2026-11-16, DH): no fire, force, use, item, style
			// change, moves or weapon change
			client->ps.eFlags &= ~EF_FIRING;
			ucmd->buttons = 0;
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->upmove = 0;
			ucmd->generic_cmd = 0;
			ucmd->weapon = (byte)client->ps.weapon;
		}

		G_MissionDownThink(ent, ucmd); // (Missions: a downed player lies there; a player next to one revives him, g_target.c)

		if (player_locked && !G_MissionInCutscene() && !G_CameraSkipped()) // (nor while a skipped one goes on) // (not kept while a mission's cutscene plays out unseen)
		{
			//players' controls are locked, a scripting thingy
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->buttons = 0;
			ucmd->upmove = 0;
		}
	}

	if (g_VaderBreath.integer == 1)
	{
		CG_BreathPuffsVader(ent);
	}
	if (level.scriptVaderBreath)
	{
		G_ScriptVaderBreath(ent, qfalse);
	}
	if (level.scriptVaderBreathDamaged)
	{
		G_ScriptVaderBreath(ent, qtrue);
	}

	// (2026-12-23) an NPC that is frozen or dead thinks with an empty command. Its time, 0, was always behind his own
	// clock, so he was given 100 ms for every 50 that passed. His clock then stayed ahead of every later command too: once
	// a script had frozen him he walked, struck and fell twice as fast from then on. Now an empty command gets the time
	// the others have (NPC_Think), and a clock that is ahead is set back, as in SP. Vehicles go by their rider's clock.
	const qboolean npc_own_clock = isNPC && client->NPC_class != CLASS_VEHICLE ? qtrue : qfalse;
	if (npc_own_clock && !ucmd->serverTime)
	{
		ucmd->serverTime = level.time - 50;
	}

	// sanity check the command time to prevent speedup cheating
	if (ucmd->serverTime > level.time + 200)
	{
		ucmd->serverTime = level.time + 200;
	}
	if (ucmd->serverTime < level.time - 1000)
	{
		ucmd->serverTime = level.time - 1000;
	}

	if (isNPC && ucmd->serverTime - client->ps.commandTime < 1)
	{
		if (npc_own_clock)
		{
			client->ps.commandTime = ucmd->serverTime - 1;
		}
		else
		{
			ucmd->serverTime = client->ps.commandTime + 100;
		}
	}

	msec = ucmd->serverTime - client->ps.commandTime;
	// following others may result in bad times, but we still want
	// to check for follow toggles
	if (msec < 1 && client->sess.spectatorState != SPECTATOR_FOLLOW)
	{
		return;
	}

	if (msec > 200)
	{
		msec = 200;
	}

	if (pmove_msec.integer < 8)
	{
		trap->Cvar_Set("pmove_msec", "8");
	}
	else if (pmove_msec.integer > 33)
	{
		trap->Cvar_Set("pmove_msec", "33");
	}

	if (pmove_fixed.integer || client->pers.pmoveFixed)
	{
		ucmd->serverTime = (ucmd->serverTime + pmove_msec.integer - 1) / pmove_msec.integer * pmove_msec.integer;
	}

	//
	// check for exiting intermission
	//
	if (level.intermissiontime)
	{
		if (ent->s.number < MAX_CLIENTS
			|| client->NPC_class == CLASS_VEHICLE)
		{
			//players and vehicles do nothing in intermissions
			ClientIntermissionThink(client);
			return;
		}
	}

	// spectators don't do much
	if (client->ps.clientNum < MAX_CLIENTS && (client->sess.sessionTeam == TEAM_SPECTATOR || client->tempSpectate >
		level.time))
	{
		if (client->sess.spectatorState == SPECTATOR_SCOREBOARD)
		{
			return;
		}
		SpectatorThink(ent, ucmd);
		return;
	}

	if (ent && ent->client && ent->client->ps.eFlags & EF_INVULNERABLE)
	{
		if (ent->client->invulnerableTimer <= level.time)
		{
			ent->client->ps.eFlags &= ~EF_INVULNERABLE;
			if (ent->flags & FL_GODMODE && client->ruleGodMode)
			{
				ent->flags &= ~FL_GODMODE;
				client->ruleGodMode = qfalse;
			}
		}
	}

	// Chat protection: a player who is typing cannot be hurt. The rule takes away only what a rule has given
	// (ruleGodMode: typing, or the spawn protection's flag, which goes at the next think as it always did). It used to
	// clear FL_GODMODE of everyone not typing, every frame - players and NPCs - so the god cheat, a script's
	// SET_INVINCIBLE (the missions protect players and NPCs with it) and the pazaak table never held.
	if (client->ps.eFlags & EF_TALK)
	{
		if (!(ent->flags & FL_GODMODE))
		{
			ent->flags |= FL_GODMODE;
			client->ruleGodMode = qtrue;
		}
	}
	else if (client->ruleGodMode)
	{
		ent->flags &= ~FL_GODMODE;
		client->ruleGodMode = qfalse;
	}

	if (ent && ent->s.eType != ET_NPC)
	{
		// check for inactivity timer, but never drop the local client of a non-dedicated server
		if (!ClientInactivityTimer(client))
		{
			return;
		}
	}

	//Check if we should have a fullbody push effect around the player
	if (client->pushEffectTime > level.time)
	{
		if (com_outcast.integer == 0) //JKA
		{
			client->ps.eFlags |= EF_BODYPUSH;
		}
		else if (com_outcast.integer == 1) //JKO
		{
			client->ps.eFlags |= EF_BODYPUSH;
		}
		else if (com_outcast.integer == 2) // NO EFFECT
		{
			//no effect
		}
		else // BACKUP
		{
			client->ps.eFlags |= EF_BODYPUSH;
		}
	}
	else if (client->pushEffectTime)
	{
		client->pushEffectTime = 0;
		client->ps.eFlags &= ~EF_BODYPUSH;
	}

	// Dark Stasis' red look (FLAG_DARKSTASIS) goes with the freeze, whatever lifted it
	if (!(client->ps.userInt3 & 1 << FLAG_FROZEN))
	{
		client->ps.userInt3 &= ~(1 << FLAG_DARKSTASIS);
	}

	// Unfreeze after stasis timer expires
	if ((client->ps.userInt3 & (1 << FLAG_FROZEN)) &&
		client->frozenTime < level.time)
	{
		// Remove frozen flag
		client->ps.userInt3 &= ~(1 << FLAG_FROZEN | 1 << FLAG_DARKSTASIS);

		// Unlock weapon logic
		client->ps.weaponTime = 0;

		// Restore movement locks
		client->ps.stats[STAT_VIEWLOCK] &= ~LOCK_UP;
		client->ps.stats[STAT_VIEWLOCK] &= ~LOCK_DOWN;
		client->ps.stats[STAT_VIEWLOCK] &= ~LOCK_LEFT;
		client->ps.stats[STAT_VIEWLOCK] &= ~LOCK_RIGHT;

		// Clear view lock
		client->viewLockTime = 0;

		// Reset animations
		client->ps.legsTimer = 0;
		client->ps.torsoTimer = 0;
	}

	if (client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK)
	{
		client->ps.eFlags |= EF_JETPACK;
	}
	else
	{
		client->ps.eFlags &= ~EF_JETPACK;
	}

	if (client->noclip)
	{
		client->ps.pm_type = PM_NOCLIP;
	}
	else if (client->ps.eFlags & EF_DISINTEGRATION)
	{
		client->ps.pm_type = PM_NOCLIP;
	}
	else if (client->ps.stats[STAT_HEALTH] <= 0)
	{
		client->ps.pm_type = PM_DEAD;
	}
	else
	{
		if (client->ps.forceGripChangeMovetype)
		{
			client->ps.pm_type = client->ps.forceGripChangeMovetype;
		}
		else
		{
			if (client->jetPackOn)
			{
				client->ps.pm_type = PM_JETPACK;
				client->ps.eFlags |= EF_JETPACK_ACTIVE;
				killJetFlags = qfalse;
			}
			else
			{
				client->ps.pm_type = PM_NORMAL;
			}

			if (g_forcekickflip.integer >= 1)
			{
				if (client->ps.userInt2 != 1)
					client->ps.userInt2 = 1;
			}
		}
	}

	if (killJetFlags)
	{
		client->ps.eFlags &= ~EF_JETPACK_ACTIVE;
		client->ps.eFlags &= ~EF_JETPACK_FLAMING;
	}

#define	SLOWDOWN_DIST	128.0f
#define	MIN_NPC_SPEED	16.0f

	if (client->bodyGrabIndex != ENTITYNUM_NONE)
	{
		gentity_t* grabbed = &g_entities[client->bodyGrabIndex];

		if (!grabbed->inuse || grabbed->s.eType != ET_BODY ||
			grabbed->s.eFlags & EF_DISINTEGRATION ||
			grabbed->s.eFlags & EF_NODRAW)
		{
			if (grabbed->inuse && grabbed->s.eType == ET_BODY)
			{
				grabbed->s.ragAttach = 0;
			}
			client->bodyGrabIndex = ENTITYNUM_NONE;
		}
		else
		{
			mdxaBone_t rhMat = { 0 };
			vec3_t rhOrg = { 0 }, tAng = { 0 };
			vec3_t bodyDir = { 0 };
			float bodyDist = 0.0f;

			ent->client->ps.forceHandExtend = HANDEXTEND_DRAGGING;

			if (ent->client->ps.forceHandExtendTime < level.time + 500)
			{
				ent->client->ps.forceHandExtendTime = level.time + 1000;
			}

			VectorSet(tAng, 0, ent->client->ps.viewangles[YAW], 0);
			trap->G2API_GetBoltMatrix(ent->ghoul2, 0, 0, &rhMat, tAng, ent->client->ps.origin, level.time,
				NULL, ent->modelScale); //0 is always going to be right hand bolt
			BG_GiveMeVectorFromMatrix(&rhMat, ORIGIN, rhOrg);

			VectorSubtract(rhOrg, grabbed->r.currentOrigin, bodyDir);
			bodyDist = VectorLength(bodyDir);

			if (bodyDist > 40.0f)
			{
				//can no longer reach
				grabbed->s.ragAttach = 0;
				client->bodyGrabIndex = ENTITYNUM_NONE;
			}
			else if (bodyDist > 24.0f)
			{
				bodyDir[2] = 0; //don't want it floating
				//VectorScale(bodyDir, 0.1f, bodyDir);
				VectorAdd(grabbed->epVelocity, bodyDir, grabbed->epVelocity);
				G_Sound(grabbed, CHAN_AUTO, G_SoundIndex("sound/player/roll1.wav"));
			}
		}
	}
	else if (client->ps.forceHandExtend == HANDEXTEND_DRAGGING)
	{
		ent->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
	}

	if (ent->NPC && ent->s.NPC_class != CLASS_VEHICLE) //vehicles manage their own speed
	{
		//FIXME: swoop should keep turning (and moving forward?) for a little bit?
		if (controlledByPlayer)
		{
			// a player steers it (G_SetViewEntity). As SP, whose player think gives it its walk or run speed: it moves as
			// his keys say, with none of an NPC's slowing down before a goal or in a turn (its own goal and wish to turn
			// are from before he took it)
			ent->NPC->desiredSpeed = ucmd->buttons & BUTTON_WALKING ? NPC_GetWalkSpeed(ent) : NPC_GetRunSpeed(ent);
			ent->NPC->currentSpeed = ucmd->forwardmove || ucmd->rightmove ? ent->NPC->desiredSpeed : 0;
			client->ps.speed = ent->NPC->desiredSpeed;
		}
		else if (ent->NPC->combatMove == qfalse)
		{
			if (!(ucmd->buttons & BUTTON_USE))
			{
				//Not leaning
				qboolean Flying = ucmd->upmove && ent->client->ps.eFlags2 & EF2_FLYING;
				qboolean Climbing = ucmd->upmove && ent->watertype & CONTENTS_LADDER;

				//client->ps.friction = 6;

				if (ucmd->forwardmove || ucmd->rightmove || Flying)
				{
					//if ( ent->NPC->behaviorState != BS_FORMATION )
					{
						//In - Formation NPCs set thier desiredSpeed themselves
						if (ucmd->buttons & BUTTON_WALKING)
						{
							ent->NPC->desiredSpeed = NPC_GetWalkSpeed(ent);
						}
						else //running
						{
							ent->NPC->desiredSpeed = NPC_GetRunSpeed(ent);
						}

						if (ent->NPC->currentSpeed >= 80 && !controlledByPlayer)
						{
							//At higher speeds, need to slow down close to stuff
							//Slow down as you approach your goal
							// (2026-12-22: not an actor on his way to his mark in a mission's cutscene. NPC_SceneSlowDown,
							// NPC_behavior.c, does that as SP's steering does; with this one on top of it he crept and came late)
							if (ent->NPC->distToGoal < SLOWDOWN_DIST && !(ent->NPC->aiFlags & NPCAI_NO_SLOWDOWN)
								&& !(level.gametype == GT_SINGLE_PLAYER && ent->NPC->behaviorState == BS_CINEMATIC)) //128
							{
								if (ent->NPC->desiredSpeed > MIN_NPC_SPEED)
								{
									float slowdownSpeed = (float)ent->NPC->desiredSpeed * ent->NPC->distToGoal /
										SLOWDOWN_DIST;

									ent->NPC->desiredSpeed = ceil(slowdownSpeed);
									if (ent->NPC->desiredSpeed < MIN_NPC_SPEED)
									{
										//don't slow down too much
										ent->NPC->desiredSpeed = MIN_NPC_SPEED;
									}
								}
							}
						}
					}
				}
				else if (Climbing)
				{
					ent->NPC->desiredSpeed = ent->NPC->stats.walkSpeed;
				}
				else
				{
					//We want to stop
					ent->NPC->desiredSpeed = 0;
				}

				NPC_Accelerate(ent, qfalse, qfalse);

				if (ent->NPC->currentSpeed <= 24 && ent->NPC->desiredSpeed < ent->NPC->currentSpeed)
				{
					//No-one walks this slow
					client->ps.speed = ent->NPC->currentSpeed = 0; //Full stop
					ucmd->forwardmove = 0;
					ucmd->rightmove = 0;
				}
				else
				{
					if (ent->NPC->currentSpeed <= ent->NPC->stats.walkSpeed)
					{
						//Play the walkanim
						ucmd->buttons |= BUTTON_WALKING;
					}
					else
					{
						ucmd->buttons &= ~BUTTON_WALKING;
					}

					if (ent->NPC->currentSpeed > 0)
					{
						//We should be moving
						if (Climbing || Flying)
						{
							if (!ucmd->upmove)
							{
								//We need to force them to take a couple more steps until stopped
								ucmd->upmove = ent->NPC->last_ucmd.upmove; //was last_upmove;
							}
						}
						else if (!ucmd->forwardmove && !ucmd->rightmove)
						{
							//We need to force them to take a couple more steps until stopped
							ucmd->forwardmove = ent->NPC->last_ucmd.forwardmove; //was last_forwardmove;
							ucmd->rightmove = ent->NPC->last_ucmd.rightmove; //was last_rightmove;
						}
					}

					client->ps.speed = ent->NPC->currentSpeed;

					// (2026-12-23) not a cutscene's actor who goes straight to his mark (NPC_SceneStraightWay): SP has this rule
					// only for an NPC in a vehicle. He stood till he had turned to within 45 degrees, and walked slower after
					if (!(level.gametype == GT_SINGLE_PLAYER && ent->NPC->behaviorState == BS_CINEMATIC
						&& !VectorCompare(client->ps.moveDir, vec3_origin)))
					{
						//Slow down on turns - don't orbit!!!
						float turndelta = 0;
						{
							turndelta = (180 - fabs(AngleDelta(ent->r.currentAngles[YAW], ent->NPC->desiredYaw))) / 180;
						}

						if (turndelta < 0.75f)
						{
							client->ps.speed = 0;
						}
						else if (ent->NPC->distToGoal < 100 && turndelta < 1.0)
						{
							//Turn is greater than 45 degrees or closer than 100 to goal
							client->ps.speed = floor(client->ps.speed * turndelta);
						}
					}
				}
			}
		}
		else
		{
			ent->NPC->desiredSpeed = ucmd->buttons & BUTTON_WALKING ? NPC_GetWalkSpeed(ent) : NPC_GetRunSpeed(ent);

			client->ps.speed = ent->NPC->desiredSpeed;
		}

		if (ucmd->buttons & BUTTON_WALKING && ent->s.eType != ET_NPC)
		{
			if (ucmd->forwardmove > 64)
			{
				ucmd->forwardmove = 64;
			}
			else if (ucmd->forwardmove < -64)
			{
				ucmd->forwardmove = -64;
			}

			if (ucmd->rightmove > 64)
			{
				ucmd->rightmove = 64;
			}
			else if (ucmd->rightmove < -64)
			{
				ucmd->rightmove = -64;
			}

			//ent->client->ps.speed = ent->client->ps.basespeed = NPC_GetRunSpeed( ent );
		}
		// as SP (g_active.cpp "ATST / Droideka start/stop ramp-up hack"): the droideka does not move while it folds
		// into the ball (BOTH_RUN1START) or unfolds (BOTH_RUN1STOP)
		if (client->NPC_class == CLASS_DROIDEKA &&
			(client->ps.legsAnim == BOTH_RUN1START || client->ps.legsAnim == BOTH_RUN1STOP) &&
			client->ps.legsTimer > 100)
		{
			client->ps.speed = 0;
		}
		client->ps.basespeed = client->ps.speed;
	}
	else if (!client->ps.m_iVehicleNum &&
		(!ent->NPC || ent->s.NPC_class != CLASS_VEHICLE)) //if riding a vehicle it will manage our speed and such
	{
		// set speed
		client->ps.speed = g_speed.value;

		float sprintMul = 1.0f;

		// ----------------------------------------------------------------------
		// Safety: ensure ent->client is valid before accessing playerState
		// ----------------------------------------------------------------------
		if (ent == NULL || ent->client == NULL)
		{
			// Non-player entity → skip movement speed logic
			return;
		}

		//Check for a siege class speed multiplier
		if (level.gametype == GT_SIEGE &&
			client->siegeClass != -1)
		{
			client->ps.speed *= bgSiegeClasses[client->siegeClass].speed;
		}

		// ----------------------------------------------------------------------
		// Low-health movement penalties
		// ----------------------------------------------------------------------
		if ((client->ps.stats[STAT_HEALTH] <= 25 && client->ps.stats[STAT_MAX_HEALTH] >= 100) ||
			(client->ps.stats[STAT_HEALTH] <= (client->ps.stats[STAT_MAX_HEALTH] / 3) &&
				client->ps.stats[STAT_MAX_HEALTH] < 100))
		{
			client->ps.speed *= 0.85f;
		}
		else if ((client->ps.stats[STAT_HEALTH] <= 40 && client->ps.stats[STAT_MAX_HEALTH] >= 100) ||
			(client->ps.stats[STAT_HEALTH] <= (client->ps.stats[STAT_MAX_HEALTH] / 2) &&
				client->ps.stats[STAT_MAX_HEALTH] < 100))
		{
			client->ps.speed *= 0.90f;
		}

		// ----------------------------------------------------------------------
		// Sprint animation speed boosts
		// ----------------------------------------------------------------------
		else if (!(ent->client->ps.communicatingflags & (1 << CF_DASHING)) &&
			(BG_SaberSprintAnim(ent->client->ps.legsAnim) == qtrue ||
				BG_SprintAnim(ent->client->ps.legsAnim) == qtrue ||
				BG_WeaponSprintAnim(ent->client->ps.legsAnim) == qtrue))
		{
			// (2026-12-14) per character as SP (ClientAlterSpeed) - for players too: their character is their class
			// (G_SprintCharacter); with the animation styles on (SP g_ActivateAnimationStyle 1) Yoda's and Vader's
			// styles count as well
			const qboolean sprintVader = G_SprintCharacter(ent, CLASS_VADER, BCLASS_VADER);
			const qboolean sprintYoda = G_SprintCharacter(ent, CLASS_YODA, BCLASS_YODA);
			const qboolean sprintDroid = G_SprintCharacter(ent, CLASS_PROTOCOL, BCLASS_PROTOCOL)
				|| G_SprintCharacter(ent, CLASS_GONK, BCLASS_GONK);

			// Saber sprint
			if ((ent->client->ps.PlayerEffectFlags & (1 << PEF_SPRINTING)) != 0)
			{
				if (!(ent->r.svFlags & SVF_BOT))
				{
					if (client->ps.animStyle > ANIMSTYLE_DEFAULT && client->ps.animStyle < ANIMSTYLE_COUNT)
					{
						const animFlags_t style = BG_AnimStyleFlags(client->ps.animStyle);

						if (style.isYoda || sprintYoda) sprintMul *= sprintYoda ? 1.50f : 1.20f;
						else if (style.isVader || sprintVader) sprintMul *= 1.15f;
						else if (sprintDroid) sprintMul *= 1.10f;
						else sprintMul *= 1.60f;
					}
					else if (sprintVader) sprintMul *= 1.15f;
					else if (sprintDroid) sprintMul *= 1.10f;
					else if (sprintYoda) sprintMul *= 1.65f;
					else sprintMul *= 1.60f;
				}
			}

			// Weapon sprint
			if ((ent->client->ps.PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) != 0)
			{
				if (!(ent->r.svFlags & SVF_BOT))
				{
					if (sprintVader) sprintMul *= 1.10f;
					else if (sprintDroid) sprintMul *= 1.10f;
					else if (sprintYoda) sprintMul *= 1.60f;
					else sprintMul *= 1.50f;
				}
			}

			client->ps.speed *= sprintMul;
		}

		// ----------------------------------------------------------------------
		// Slow-move weapons when NOT sprinting
		// ----------------------------------------------------------------------
		else if ((client->ps.weapon == WP_BRYAR_PISTOL ||
			client->ps.weapon == WP_THERMAL ||
			client->ps.weapon == WP_DET_PACK ||
			client->ps.weapon == WP_TRIP_MINE) &&
			((ent->client->ps.PlayerEffectFlags & (1 << PEF_SPRINTING)) == 0) &&
			((ent->client->ps.PlayerEffectFlags & (1 << PEF_WEAPONSPRINTING)) == 0))
		{
			client->ps.speed *= 0.85f;
		}

		// ----------------------------------------------------------------------
		// Saber backwards attack speed reduction
		// ----------------------------------------------------------------------
		else if (PM_SaberInAttack(client->ps.saberMove) == qtrue && ucmd->forwardmove < 0)
		{
			switch (client->ps.saberAnimLevel)
			{
			case SS_TAVION:
			case SS_FAST:
			case SS_BLASTER: // SS_BLASTER
				client->ps.speed *= 0.85f;
				break;
			case SS_MEDIUM:
			case SS_DUAL:
			case SS_STAFF:
				client->ps.speed *= 0.70f;
				break;
			case SS_DESANN:
			case SS_STRONG:
				client->ps.speed *= 0.55f;
				break;
			default:;
			}
		}
		// ----------------------------------------------------------------------
		// Spinning saber anim
		// ----------------------------------------------------------------------
		else if (PM_SpinningSaberAnim(client->ps.legsAnim) == qtrue)
		{
			client->ps.speed *= 0.5f;
		}

		// ----------------------------------------------------------------------
		// Saber attack while running
		// ----------------------------------------------------------------------
		else if (client->ps.weapon == WP_SABER && (ucmd->buttons & BUTTON_ATTACK))
		{
			switch (client->ps.saberAnimLevel)
			{
			case SS_TAVION:
			case SS_FAST:
				client->ps.speed *= 0.80f;
				break;
			case SS_MEDIUM:
			case SS_DUAL:
			case SS_STAFF:
			case SS_BLASTER: // SS_BLASTER
				client->ps.speed *= 0.85f;
				break;
			case SS_DESANN:
			case SS_STRONG:
				client->ps.speed *= 0.70f;
				break;
			default:;
			}
		}
		else if (client->ps.weapon == WP_SABER &&
			client->ps.saberAnimLevel == FORCE_LEVEL_3 &&
			PM_SaberInTransition(client->ps.saberMove) == qtrue)
		{
			if (ucmd->forwardmove < 0)
			{
				client->ps.speed *= 0.4f;
			}
			else
			{
				client->ps.speed *= 0.6f;
			}
		}

		client->ps.basespeed = client->ps.speed;
	}

	if (!ent->NPC || !(ent->NPC->aiFlags & NPCAI_CUSTOM_GRAVITY))
	{
		//use global gravity
		if (ent->NPC && ent->s.NPC_class == CLASS_VEHICLE &&
			ent->m_pVehicle && ent->m_pVehicle->m_pVehicleInfo->gravity)
		{
			//use custom veh gravity
			client->ps.gravity = ent->m_pVehicle->m_pVehicleInfo->gravity;
		}
		else
		{
			if (client->inSpaceIndex && client->inSpaceIndex != ENTITYNUM_NONE)
			{
				//in space, so no gravity...
				client->ps.gravity = 1.0f;
				if (ent->s.number < MAX_CLIENTS)
				{
					VectorScale(client->ps.velocity, 0.8f, client->ps.velocity);
				}
			}
			else
			{
				if (client->ps.eFlags2 & EF2_SHIP_DEATH)
				{
					//float there
					VectorClear(client->ps.velocity);
					client->ps.gravity = 1.0f;
				}
				else
				{
					client->ps.gravity = level.missionGravitySet ? level.missionGravity : g_gravity.value; // (Missions: target_gravity_change)
				}
			}
		}
	}

	if (client->ps.duelInProgress)
	{
		gentity_t* duelAgainst = &g_entities[ent->client->ps.duelIndex];

		//Keep the time updated, so once this duel ends this player can't engage in a duel for another
		//10 seconds. This will give other people a chance to engage in duels in case this player wants
		//to engage again right after he's done fighting and someone else is waiting.
		ent->client->ps.fd.privateDuelTime = level.time + 10000;

		if (ent->client->ps.duelTime < level.time)
		{
			//Bring out the sabers
			if (ent->client->ps.weapon == WP_SABER
				&& ent->client->ps.saberHolstered
				&& ent->client->ps.duelTime)
			{
				ent->client->ps.saberHolstered = 0;

				if (ent->client->saber[0].soundOn)
				{
					G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
				}
				if (ent->client->saber[1].soundOn)
				{
					G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
				}

				G_AddEvent(ent, EV_PRIVATE_DUEL, 2);

				ent->client->ps.duelTime = 0;
			}

			if (duelAgainst
				&& duelAgainst->client
				&& duelAgainst->inuse
				&& duelAgainst->client->ps.weapon == WP_SABER
				&& duelAgainst->client->ps.saberHolstered
				&& duelAgainst->client->ps.duelTime)
			{
				duelAgainst->client->ps.saberHolstered = 0;

				if (duelAgainst->client->saber[0].soundOn)
				{
					G_Sound(duelAgainst, CHAN_AUTO, duelAgainst->client->saber[0].soundOn);
				}
				if (duelAgainst->client->saber[1].soundOn)
				{
					G_Sound(duelAgainst, CHAN_AUTO, duelAgainst->client->saber[1].soundOn);
				}

				G_AddEvent(duelAgainst, EV_PRIVATE_DUEL, 2);

				duelAgainst->client->ps.duelTime = 0;
			}
		}
		else
		{
			client->ps.speed = 0;
			client->ps.basespeed = 0;
			ucmd->forwardmove = 0;
			ucmd->rightmove = 0;
			ucmd->upmove = 0;
		}

		if (!duelAgainst || !duelAgainst->client || !duelAgainst->inuse ||
			duelAgainst->client->ps.duelIndex != ent->s.number)
		{
			ent->client->ps.duelInProgress = 0;
			G_AddEvent(ent, EV_PRIVATE_DUEL, 0);
		}
		else if (duelAgainst->health < 1 || duelAgainst->client->ps.stats[STAT_HEALTH] < 1)
		{
			ent->client->ps.duelInProgress = 0;
			duelAgainst->client->ps.duelInProgress = 0;

			G_AddEvent(ent, EV_PRIVATE_DUEL, 0);
			G_AddEvent(duelAgainst, EV_PRIVATE_DUEL, 0);

			//Private duel announcements are now made globally because we only want one duel at a time.
			if (ent->health > 0 && ent->client->ps.stats[STAT_HEALTH] > 0)
			{
				trap->SendServerCommand(-1, va("cp \"%s %s %s!\n\"", ent->client->pers.netname,
					G_GetStringEdString("MD_MP_SVGAME", "PLDUELWINNER"),
					duelAgainst->client->pers.netname));
				trap->SendServerCommand(-1, va("print \"%s ^7survived with ^5%d ^7health and ^5%d ^7shield\n\"",
					ent->client->pers.netname, ent->client->ps.stats[STAT_HEALTH],
					ent->client->ps.stats[STAT_ARMOR]));

				// "you are a worthy adversary" for the duel winner only, challenger or challenged (DH 2026-10-25)
				if (g_duelWinSound.integer && !(ent->r.svFlags & SVF_BOT))
				{
					gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_GLOBAL_SOUND);
					te->s.eventParm = G_SoundIndex("sound/player/Quin.mp3");
					te->r.svFlags |= SVF_SINGLECLIENT | SVF_BROADCAST;
					te->r.singleClient = ent->s.number;
				}
			}
			else
			{
				//it was a draw, because we both managed to die in the same frame
				trap->SendServerCommand(-1, va("cp \"%s\n\"", G_GetStringEdString("MD_MP_SVGAME", "PLDUELTIE")));
			}

			//Winner gets full health.. providing he's still alive
			if (ent->health > 0 && ent->client->ps.stats[STAT_HEALTH] > 0)
			{
				if (ent->health < ent->client->ps.stats[STAT_MAX_HEALTH])
				{
					ent->client->ps.stats[STAT_HEALTH] = ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
				}

				if (ent->client->ps.stats[STAT_ARMOR] < ent->client->ps.stats[STAT_MAX_HEALTH])
				{
					ent->client->ps.stats[STAT_ARMOR] = ent->client->ps.stats[STAT_MAX_HEALTH];
				}

				if (g_spawnInvulnerability.integer)
				{
					if (!(ent->r.svFlags & SVF_BOT))
					{
						client->ps.powerups[PW_INVINCIBLE] = level.time + g_spawnInvulnerability.integer;
						if (!(ent->flags & FL_GODMODE))
						{
							ent->flags |= FL_GODMODE;
							ent->client->ruleGodMode = qtrue; // (the rule in ClientThink_real takes it back)
						}
					}

					client->ps.eFlags |= EF_INVULNERABLE;
					client->invulnerableTimer = level.time + g_spawnInvulnerability.integer;
				}
			}
		}
		else
		{
			vec3_t vSub = { 0 };
			float subLen = 0;

			VectorSubtract(ent->client->ps.origin, duelAgainst->client->ps.origin, vSub);
			subLen = VectorLength(vSub);

			if (g_remove_duel_radius.integer == 1)
			{
				if (subLen >= 1024)
				{
					ent->client->ps.duelInProgress = 0;
					duelAgainst->client->ps.duelInProgress = 0;

					G_AddEvent(ent, EV_PRIVATE_DUEL, 0);
					G_AddEvent(duelAgainst, EV_PRIVATE_DUEL, 0);

					trap->SendServerCommand(-1, va("print \"%s\n\"", G_GetStringEdString("MD_MP_SVGAME", "PLDUELSTOP")));
					trap->SendServerCommand(duelAgainst - g_entities,
						va("print \"%s\n\"", G_GetStringEdString("MD_MP_SVGAME", "PLDUELSTOP")));
				}
			}
		}
	}

	// Activate the Blocking flags

	if (!(ent->r.svFlags & SVF_BOT) &&
		(ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) &&
		client->ps.weapon == WP_SABER &&
		!PM_SaberInMassiveBounce(client->ps.torsoAnim) &&
		!PM_SaberInBashedAnim(client->ps.torsoAnim) &&
		!PM_Saberinstab(client->ps.saberMove))
	{
		if (manual_running_and_saberblocking(ent))
		{
			// not holding attack here (2026-11-26): the block + attack stance ends
			client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
			if (!((client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCK;
				client->ps.userInt3 |= 1 << FLAG_BLOCKING;
				client->ps.ManualBlockingTime = level.time; //Blocking time 1 on
			}
		}
		else if (manual_saberblocking(ent))
		{
			if (!((client->ps.ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCK;
				client->ps.userInt3 |= 1 << FLAG_BLOCKING;
				client->ps.ManualBlockingTime = level.time; //Blocking time 1 on

				if (client->ps.weapon == WP_SABER && client->ps.saberHolstered && client->NPC_class != CLASS_YODA && !manual_running_and_saberblocking(ent)) // not yoda he can block lightning with a saber off in his hand
				{
					switch (client->ps.fd.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
					case SS_MEDIUM:
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER
						if (client->ps.saberHolstered == 1 && client->saber[1].model[0])
						{
						}
						else if (client->saber[0].type == SABER_STAFF
							|| client->saber[0].type == SABER_SINGLE_BACKHAND
							|| client->saber[0].type == SABER_STAFF_UNSTABLE
							|| client->saber[0].type == SABER_STAFF_THIN
							|| client->saber[0].type == SABER_SINGLE_ASBACKHAND
							|| client->saber[0].type == SABER_STAFF_MAUL
							|| client->saber[0].type == SABER_STAFF_ELECTROSTAFF)
						{
							if (client->ps.saberHolstered == 2)
							{
								//turn on all blades
								G_Sound(ent, CHAN_WEAPON, client->saber[0].soundOn);
								client->ps.saberHolstered = 0;
							}
						}
						else if (client->ps.saberHolstered > 0)
						{
							//turn on all blades
							G_Sound(ent, CHAN_WEAPON, client->saber[0].soundOn);
							client->ps.saberHolstered = 0;
						}
						break;
					case SS_DUAL:
						if (client->ps.saberHolstered == 1 && client->saber[1].model[0])
						{
							//turn on second saber
							G_Sound(ent, CHAN_WEAPON, client->saber[1].soundOn);
							client->ps.saberHolstered = 0;
						}
						// 2026-11-10 (audit): a staff-type "else if" here did the same as this one; merged
						else if (client->ps.saberHolstered == 2)
						{
							//turn on first (all blades of a staff)
							G_Sound(ent, CHAN_WEAPON, client->saber[0].soundOn);
							client->ps.saberHolstered = 0;
						}
						break;
					case SS_STAFF:
						if (client->ps.saberHolstered == 1 && client->saber[1].model[0]) // right saber staff blade
						{
						}
						else if (client->ps.saberHolstered == 2 && client->saber[0].model[0])
						{
							//turn on first
							G_Sound(ent, CHAN_WEAPON, client->saber[0].soundOn);
							client->ps.saberHolstered = 0;
						}
						break;
					default:;
					}
				}
			}

			if (ucmd->buttons & BUTTON_ATTACK)
			{
				if (!(client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK))
				{
					client->ps.ManualBlockingFlags |= 1 << MBF_HOLDINGBLOCKANDATTACK;
					client->ps.ManualMBlockingTime = level.time;
				}
				ucmd->buttons &= ~BUTTON_ATTACK;

				// 2026-11-10: one window table (g_SaberPerfectBlockingTimerEasy / Normal / Hard, 500 / 200 / 80, the
				// same in SJE + MD 9, SP + MP), and a press too soon after one that parried nothing opens no window
				// (mash lockout, WP_SaberPerfectBlockPress in w_saberblocking.c).
				{
					const int pb_window = g_npcspskill.integer <= 0 ? g_SaberPerfectBlockingTimerEasy.integer
						: g_npcspskill.integer == 1 ? g_SaberPerfectBlockingTimerNormal.integer
						: g_SaberPerfectBlockingTimerHard.integer;

					if (client->ps.ManualblockStartTime <= 0) //fresh start
					{
						// They just pressed block. Mark the time...
						client->ps.ManualblockStartTime = level.time;

						if (WP_SaberPerfectBlockPress(ent, pb_window))
						{
							client->ps.ManualBlockingFlags |= 1 << MBF_PERFECTBLOCKING; // activate the function
						}
						else
						{
							client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
						}
					}
					else if (client->ps.ManualBlockingFlags & 1 << MBF_PERFECTBLOCKING
						&& level.time - client->ps.ManualblockStartTime >= pb_window)
					{
						// Been holding block for too long....Turn off
						client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
					}
				}

				if (client->ps.pm_flags & PMF_ACCURATE_MISSILE_BLOCK_HELD)
				{
					// started function
					if (client->ps.BoltblockStartTime <= 0) //fresh start
					{
						// They just pressed block. Mark the time...
						client->ps.BoltblockStartTime = level.time; //start the timer

						if (!(client->ps.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING))
						{
							client->ps.ManualBlockingFlags |= 1 << MBF_ACCURATEMISSILEBLOCKING; // activate the function
						}
					}
					else if (client->ps.ManualBlockingFlags & 1 << MBF_ACCURATEMISSILEBLOCKING &&
						level.time - client->ps.BoltblockStartTime >= 3000)
					{
						// Been holding block for too long....let go.
						client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
					}
				}
				else
				{
					// not doing it so reset
					client->ps.BoltblockStartTime = 0;
					client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
				}
			}
			else
			{
				// No longer pressed, but we still need to make sure they are not spamming.
				client->ps.ManualblockStartTime = 0;
				client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
				client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
				client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_PERFECTBLOCKING);
			client->ps.ManualBlockingFlags &= ~(1 << MBF_ACCURATEMISSILEBLOCKING);
			client->ps.userInt3 &= ~(1 << FLAG_BLOCKING);
			client->ps.ManualBlockingTime = 0; //Blocking time 1 on
			client->ps.ManualMBlockingTime = 0;
		}
	}

	if (manual_meleeblocking(ent))
	{
		if (client->ps.MeleeblockStartTime <= 0 && level.time - client->ps.MeleeblockLastStartTime >= 1000)
		{
			// They just pressed block. Mark the time... 3000 wait between allowed presses.
			client->ps.MeleeblockStartTime = level.time; //Blocking 2
			client->ps.MeleeblockLastStartTime = level.time; //Blocking 3

			if (!(client->ps.ManualBlockingFlags & 1 << MBF_MELEEBLOCK))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_MELEEBLOCK;
			}
		}
		else
		{
			if (level.time - client->ps.MeleeblockStartTime >= 800) //Blocking 3 // as SP: the stance lasts 800 ms
			{
				// When block was pressed, wait 200 before letting go of block.
				client->ps.MeleeblockStartTime = 0; //Blocking 2
				client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEBLOCK);
			}
		}
	}
	else
	{
		client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEBLOCK);
	}

	if (manual_melee_dodging(ent))
	{
		if (client->ps.DodgeStartTime <= 0 && level.time - client->ps.DodgeLastStartTime >= 1000)
		{
			// They just pressed block. Mark the time... 3000 wait between allowed presses.
			client->ps.DodgeStartTime = level.time; //Blocking 2
			client->ps.DodgeLastStartTime = level.time; //Blocking 3

			if (!(client->ps.ManualBlockingFlags & 1 << MBF_MELEEDODGE))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_MELEEDODGE;
			}
		}
		else
		{
			if (level.time - client->ps.DodgeStartTime >= 800) //Blocking 3
			{
				// When block was pressed, wait 200 before letting go of block.
				client->ps.DodgeStartTime = 0; //Blocking 2
				client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEDODGE);
			}
		}
	}
	else
	{
		client->ps.ManualBlockingFlags &= ~(1 << MBF_MELEEDODGE);
	}

	// an NPC (not a bot, not one a player steers): MBF_NPCBLOCKING every frame, off in a cutscene, as SP (g_active.cpp,
	// Manual_NPCSaberblocking). Only the Jedi AI set it here (an enemy within 150, never cleared) - 2026-12-14
	if (ent->s.eType == ET_NPC && ent->NPC && !(ent->r.svFlags & SVF_BOT) && !G_ControlledByPlayer(ent))
	{
		if (!WP_NPCCinematicNoBlock(ent) && manual_npc_saberblocking(ent))
		{
			client->ps.ManualBlockingFlags |= 1 << MBF_NPCBLOCKING;
			client->ps.userInt3 |= 1 << FLAG_NPCBLOCKING;
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
			client->ps.userInt3 &= ~(1 << FLAG_NPCBLOCKING);
		}
	}
	// 5 second minimum active time
	const int kickBlockMinTime = 5000;

	if (ent->r.svFlags & SVF_BOT &&
		client->ps.weapon == WP_SABER &&
		!BG_SabersOff(&client->ps) &&
		!PM_SaberInMassiveBounce(client->ps.torsoAnim) &&
		!PM_SaberInBashedAnim(client->ps.torsoAnim) &&
		!PM_Saberinstab(client->ps.saberMove))
	{
		if (manual_npc_saberblocking(ent))
		{
			if (!(client->ps.ManualBlockingFlags & 1 << MBF_NPCBLOCKING))
			{
				client->ps.ManualBlockingFlags |= 1 << MBF_NPCBLOCKING;
			}
		}
		else
		{
			client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCBLOCKING);
		}

		if (Manual_NPCKickAbsorbing(ent) == qtrue)
		{
			// Activate kick block if not already active
			if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCKICKBLOCK)) == 0)
			{
				client->ps.ManualBlockingFlags |= (1 << MBF_NPCKICKBLOCK);
				client->ps.npcKickBlockStartTime = level.time;
			}
		}
		else
		{
			// Only allow deactivation if 5 seconds have passed
			if ((client->ps.ManualBlockingFlags & (1 << MBF_NPCKICKBLOCK)) != 0)
			{
				if (level.time - client->ps.npcKickBlockStartTime >= kickBlockMinTime)
				{
					client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCKICKBLOCK);
				}
			}
		}
	}
	else if (ent->r.svFlags & SVF_BOT)
	{
		// saber off, thrown or bashed: no kick absorb. The flag used to stay set (for up to 5 s) from the last frame the
		// saber was on, so a bot could keep absorbing kicks with its saber off (2026-11-09)
		client->ps.ManualBlockingFlags &= ~(1 << MBF_NPCKICKBLOCK);
	}

	if (ent->r.svFlags & SVF_BOT)
	{
		if (client && client->cloak_is_charging)
		{
			if (client->ps.cloakCharcgestartTime <= 0 && level.time - client->ps.cloakchargelaststartTime >= 5000)
			{
				// They just started charging cloak lets restrict a restart until its full
				// to stop the bots spamming it
				client->ps.cloakCharcgestartTime = level.time;
				client->ps.cloakchargelaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_CLOAK_CHARGE_RESTRICTION))
				{
					client->ps.communicatingflags |= 1 << CF_CLOAK_CHARGE_RESTRICTION;
				}
			}
			else
			{
				if (level.time - client->ps.cloakCharcgestartTime >= 6000)
				{
					// When kick was pressed, wait 3000 before letting go.
					client->ps.cloakCharcgestartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_CLOAK_CHARGE_RESTRICTION);
				}
			}
		}
		else
		{
			client->ps.communicatingflags &= ~(1 << CF_CLOAK_CHARGE_RESTRICTION);
		}
	}

	// Activate the surrenderingTime flags
	if (!(ent->r.svFlags & SVF_BOT))
	{
		if ((client->ps.dashstartTime > level.time) ||
			(client->ps.dashlaststartTime > level.time))
		{
			client->ps.dashstartTime = 0;
			client->ps.dashlaststartTime = 0;
			client->ps.Dash_Count = 0;
			client->ps.communicatingflags &= ~(1 << CF_DASHING);
		}
		if ((client->ps.SaberSmashStartTime > level.time) ||
			(client->ps.SaberSmashLastStartTime > level.time))
		{
			client->ps.SaberSmashStartTime = 0;
			client->ps.SaberSmashLastStartTime = 0;
			client->ps.Smash_Count = 0;
			client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
		}
		// one dash per press: holding the dash button doesn't dash again until it is released and pressed again
		if (!(client->buttons & BUTTON_DASH))
		{
			s_dashHeld[ent->s.number] = qfalse;
			// MP thinks once per server frame (SP every frame), so a quick tap is often one think only: clear the start
			// time on release, else the next press spent its only think clearing it and no dash started
			client->ps.dashstartTime = 0;
			if (client->ps.Dash_Count >= 2 && level.time - client->ps.dashlaststartTime >= 2500)
			{// cooldown over
				client->ps.Dash_Count = 0;
			}
		}
		if (IsPressingDashButton(ent) == qtrue)
		{
			if (client->ps.Dash_Count < 2)
			{
				if ((client->ps.dashstartTime <= 0) &&
					((level.time - client->ps.dashlaststartTime) >= 100) &&
					!s_dashHeld[ent->s.number])
				{
					s_dashHeld[ent->s.number] = qtrue;
					client->ps.dashstartTime = level.time;
					client->ps.dashlaststartTime = level.time;
					client->ps.Dash_Count++;

					// fire event when Dash_Count becomes 2
					if (client->ps.Dash_Count == 2)
					{
						gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_DASHTIMER);
						te->s.time = level.time;
						te->s.time2 = 2500;

						// server-side owner pointer
						te->owner = ent;

						// networked index for cgame
						te->s.otherEntityNum = ent->s.number;

						// ensure the updated entityState is linked so clients get the time/time2 and otherEntityNum
						trap->LinkEntity((sharedEntity_t*)te);
					}

					if ((client->ps.communicatingflags & (1 << CF_DASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_DASHING);
					}
					if (ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_0)
					{
						ForceSpeedDash(ent);
					}
					else
					{
						ForceSpeedHop(ent);
					} // boost now, as SP: a tap is often released before the next force update
				}
				else if ((level.time - client->ps.dashlaststartTime) >= 10)
				{
					client->ps.dashstartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_DASHING);
				}
			}
			else
			{
				if ((client->ps.dashstartTime <= 0) &&
					((level.time - client->ps.dashlaststartTime) >= 2500) &&
					!s_dashHeld[ent->s.number])
				{
					s_dashHeld[ent->s.number] = qtrue;
					client->ps.dashstartTime = level.time;
					client->ps.dashlaststartTime = level.time;

					if ((client->ps.communicatingflags & (1 << CF_DASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_DASHING);
					}
					if (ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] > FORCE_LEVEL_0)
					{
						ForceSpeedDash(ent);
					}
					else
					{
						ForceSpeedHop(ent);
					} // boost now, as SP: a tap is often released before the next force update
				}
				else if ((level.time - client->ps.dashlaststartTime) >= 2500)
				{
					client->ps.dashstartTime = 0;
					client->ps.Dash_Count = 0;
					client->ps.communicatingflags &= ~(1 << CF_DASHING);
				}
			}
		}
		else if (client->ps.saberSmashTriggered == qtrue)
		{
			if (client->ps.Smash_Count < 1)
			{
				if ((client->ps.SaberSmashStartTime <= 0) &&
					((level.time - client->ps.SaberSmashLastStartTime) >= 100))
				{
					client->ps.SaberSmashStartTime = level.time;
					client->ps.SaberSmashLastStartTime = level.time;
					client->ps.Smash_Count++;

					// fire event when Smash_Count becomes 1
					if (client->ps.Smash_Count == 1)
					{
						gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_SLAMTIMER);
						te->s.time = level.time;
						te->s.time2 = SABER_SMASH_COOLDOWN_MS;

						// server-side owner pointer
						te->owner = ent;

						// networked index for cgame
						te->s.otherEntityNum = ent->s.number;

						// ensure the updated entityState is linked so clients get the time/time2 and otherEntityNum
						trap->LinkEntity((sharedEntity_t*)te);
					}

					if ((client->ps.communicatingflags & (1 << CF_SABERSMASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_SABERSMASHING);
					}
				}
				else if ((level.time - client->ps.SaberSmashLastStartTime) >= 10)
				{
					client->ps.SaberSmashStartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
				}
			}
			else
			{
				if ((client->ps.SaberSmashStartTime <= 0) &&
					((level.time - client->ps.SaberSmashLastStartTime) >= SABER_SMASH_COOLDOWN_MS))
				{
					client->ps.SaberSmashStartTime = level.time;
					client->ps.SaberSmashLastStartTime = level.time;

					if ((client->ps.communicatingflags & (1 << CF_SABERSMASHING)) == 0)
					{
						client->ps.communicatingflags |= (1 << CF_SABERSMASHING);
					}
				}
				else if ((level.time - client->ps.SaberSmashLastStartTime) >= SABER_SMASH_COOLDOWN_MS)
				{
					// cooldown fully finished: reset everything, including trigger
					client->ps.SaberSmashStartTime = 0;
					client->ps.Smash_Count = 0;
					client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
					ent->client->ps.saberSmashTriggered = qfalse;
				}
			}
		}
		else if (IsPressingKickButton(ent))
		{
			// A kick press opens a 0.5 s window for the kick / slap to start. The 1.5 s spacing between kicks starts
			// only when one really starts, so a press made while no kick can happen (mid swing, blocking, rolling,
			// knocked down...) is not used up and the next press works (DH 2026-11-23: kicks took up to 3 tries).
			if (client->ps.kickstartTime > 0
				&& (PM_KickMove(client->ps.saberMove) || PM_KickingAnim(client->ps.legsAnim) || PM_KickingAnim(client->ps.torsoAnim)))
			{
				client->ps.kicklaststartTime = level.time;
				client->ps.kickstartTime = 0;
				client->ps.communicatingflags &= ~(1 << CF_KICKING);
			}
			else if (client->ps.kickstartTime <= 0 && level.time - client->ps.kicklaststartTime >= 1500)
			{
				client->ps.kickstartTime = level.time;
				client->ps.communicatingflags |= 1 << CF_KICKING;
			}
			else if (client->ps.kickstartTime > 0 && level.time - client->ps.kickstartTime >= 500)
			{
				client->ps.kickstartTime = 0;
				client->ps.communicatingflags &= ~(1 << CF_KICKING);
			}
		}
		else if (client->ps.weapon == WP_STUN_BATON && ucmd->buttons & BUTTON_ALT_ATTACK)
		{
			client->ps.grappletimeplayer = level.time;

			if (client->ps.grapplestartTime <= 0 && level.time - client->ps.grapplelaststartTime >= 3000)
			{
				// They just pressed grapple. Mark the time... 3000 wait between allowed grapple.
				client->ps.grapplestartTime = level.time;
				client->ps.grapplelaststartTime = level.time;

				if (!(client->ps.communicatingflags & 1 << CF_STUNNING))
				{
					client->ps.communicatingflags |= 1 << CF_STUNNING;
				}
			}
			else
			{
				if (level.time - client->ps.grapplestartTime >= 1500)
				{
					// When grapple was pressed, wait 1500 before letting go of grapple.
					client->ps.grapplestartTime = 0;
					client->ps.communicatingflags &= ~(1 << CF_STUNNING);
				}
			}
		}
		else if (Is_Oversized_Gunner(ent))
		{
			G_ClearButtonActionFlags(client);
			if (!(client->ps.communicatingflags & 1 << CF_OVERSIZEDGUNNER))
			{
				client->ps.communicatingflags |= 1 << CF_OVERSIZEDGUNNER;
			}

			if ((client->ps.saberLockTime > level.time) && (ucmd->rightmove > 0 || ucmd->forwardmove > 0))
			{//just in case i missed a saber user
				if (!(client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE))
				{
					client->ps.communicatingflags |= 1 << CF_SABERLOCK_ADVANCE;
				}
			}
			else
			{
				client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			}
		}
		else if (Is_Undersized_Jedi(ent))
		{
			G_ClearButtonActionFlags(client);
			if (!(client->ps.communicatingflags & 1 << CF_UNDERSIZEDJEDI))
			{
				client->ps.communicatingflags |= 1 << CF_UNDERSIZEDJEDI;
			}

			if ((client->ps.saberLockTime > level.time) && (ucmd->rightmove > 0 || ucmd->forwardmove > 0))
			{ //just in case i missed a saber user
				if (!(client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE))
				{
					client->ps.communicatingflags |= 1 << CF_SABERLOCK_ADVANCE;
				}
			}
			else
			{
				client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			}
		}
		else if (Is_Undersized_Gunner(ent))
		{
			G_ClearButtonActionFlags(client);
			if (!(client->ps.communicatingflags & 1 << CF_UNDERSIZEDGUNNER))
			{
				client->ps.communicatingflags |= 1 << CF_UNDERSIZEDGUNNER;
			}

			if ((client->ps.saberLockTime > level.time) && (ucmd->rightmove > 0 || ucmd->forwardmove > 0))
			{ //just in case i missed a saber user
				if (!(client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE))
				{
					client->ps.communicatingflags |= 1 << CF_SABERLOCK_ADVANCE;
				}
			}
			else
			{
				client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			}
		}
		else if (client->ps.saberLockTime > level.time && !Is_Undersized_Gunner(ent) && !Is_Oversized_Gunner(ent))
		{
			if (!(client->ps.communicatingflags & 1 << CF_SABERLOCKING))
			{
				client->ps.communicatingflags |= 1 << CF_SABERLOCKING;
			}

			if (ucmd->rightmove > 0 || ucmd->forwardmove > 0)
			{
				if (!(client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE))
				{
					client->ps.communicatingflags |= 1 << CF_SABERLOCK_ADVANCE;
				}
			}
			else
			{
				client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			}
		}
		else
		{
			client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
			client->ps.communicatingflags &= ~(1 << CF_SABERLOCKING);
			client->ps.communicatingflags &= ~(1 << CF_SURRENDERING);
			client->ps.communicatingflags &= ~(1 << CF_RESPECTING);
			client->ps.communicatingflags &= ~(1 << CF_GESTURING);
			client->ps.communicatingflags &= ~(1 << CF_DASHING);
			client->ps.communicatingflags &= ~(1 << CF_KICKING);
			client->ps.communicatingflags &= ~(1 << CF_UNDERSIZEDJEDI);
			client->ps.communicatingflags &= ~(1 << CF_OVERSIZEDGUNNER);
			client->ps.communicatingflags &= ~(1 << CF_UNDERSIZEDGUNNER);
			client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
			if (client->ps.weapon != WP_STUN_BATON ||
				(client->ps.communicatingflags |= client->ps.grapplestartTime >= 3000))
			{
				client->ps.communicatingflags &= ~(1 << CF_STUNNING);
			}
		}
	}

	if (client->doingThrow > level.time)
	{
		gentity_t* throwee = &g_entities[ent->client->throwingIndex];

		if (!throwee->inuse || !throwee->client || throwee->health < 1 ||
			throwee->client->sess.sessionTeam == TEAM_SPECTATOR ||
			throwee->client->ps.pm_flags & PMF_FOLLOW ||
			throwee->client->throwingIndex != ent->s.number)
		{
			client->doingThrow = 0;
			client->ps.forceHandExtend = HANDEXTEND_NONE;

			if (throwee->inuse && throwee->client)
			{
				throwee->client->ps.heldByClient = 0;
				throwee->client->beingThrown = 0;

				if (throwee->client->ps.forceHandExtend != HANDEXTEND_POSTTHROWN)
				{
					throwee->client->ps.forceHandExtend = HANDEXTEND_NONE;
				}
			}
		}
	}

	if (ucmd->buttons & BUTTON_BLOCK)
	{
		//blocking with saber
		client->ps.saberManualBlockingTime = level.time + FRAMETIME;
	}

	if (client->beingThrown > level.time)
	{
		// Validate throwingIndex before using it to index g_entities
		const int throwerIndex = client->throwingIndex;

		if (throwerIndex < 0 || throwerIndex >= level.maxclients)
		{
			// Invalid index: clear throw state and bail
			client->ps.heldByClient = 0;
			client->beingThrown = 0;
			return;
		}

		gentity_t* thrower = &g_entities[throwerIndex];

		// First branch: thrower is invalid or no longer actually throwing us
		qboolean throwerInvalid =
			(thrower->inuse == qfalse ||
				thrower->client == NULL ||
				thrower->health < 1 ||
				thrower->client->sess.sessionTeam == TEAM_SPECTATOR ||
				(thrower->client->ps.pm_flags & PMF_FOLLOW) ||
				thrower->client->throwingIndex != ent->s.number) ? qtrue : qfalse;

		if (throwerInvalid == qtrue)
		{
			client->ps.heldByClient = 0;
			client->beingThrown = 0;

			if (client->ps.forceHandExtend != HANDEXTEND_POSTTHROWN)
			{
				client->ps.forceHandExtend = HANDEXTEND_NONE;
			}

			if (thrower->inuse != qfalse && thrower->client != NULL)
			{
				thrower->client->doingThrow = 0;
				thrower->client->ps.forceHandExtend = HANDEXTEND_NONE;
			}
		}
		else if (thrower->inuse != qfalse &&
			thrower->client != NULL &&
			thrower->ghoul2 != NULL &&
			trap->G2API_HaveWeGhoul2Models(thrower->ghoul2) != qfalse)
		{
#if 0
			int lHandBolt = trap->G2API_AddBolt(thrower->ghoul2, 0, "*l_hand");
			int pelBolt = trap->G2API_AddBolt(thrower->ghoul2, 0, "pelvis");

			if (lHandBolt != -1 && pelBolt != -1)
#endif
			{
				float pDif = 40.0f;
				vec3_t bolt_org = { 0 }, pBoltOrg = { 0 };
				vec3_t tAngles = { 0 };
				vec3_t vDif = { 0 };
				vec3_t entDir = { 0 }, otherAngles = { 0 };
				vec3_t fwd = { 0 }, right = { 0 };

				// Always look at the thrower.
				VectorSubtract(thrower->client->ps.origin, client->ps.origin, entDir);
				VectorCopy(client->ps.viewangles, otherAngles);
				otherAngles[YAW] = vectoyaw(entDir);
				SetClientViewAngle(ent, otherAngles);

				VectorCopy(thrower->client->ps.viewangles, tAngles);
				tAngles[PITCH] = 0.0f;
				tAngles[ROLL] = 0.0f;

#if 0
				mdxaBone_t boltMatrix, pBoltMatrix;

				trap->G2API_GetBoltMatrix(thrower->ghoul2, 0, lHandBolt, &boltMatrix, tAngles,
					thrower->client->ps.origin, level.time, 0, thrower->modelScale);
				bolt_org[0] = boltMatrix.matrix[0][3];
				bolt_org[1] = boltMatrix.matrix[1][3];
				bolt_org[2] = boltMatrix.matrix[2][3];

				trap->G2API_GetBoltMatrix(thrower->ghoul2, 0, pelBolt, &pBoltMatrix, tAngles,
					thrower->client->ps.origin, level.time, 0, thrower->modelScale);
				pBoltOrg[0] = pBoltMatrix.matrix[0][3];
				pBoltOrg[1] = pBoltMatrix.matrix[1][3];
				pBoltOrg[2] = pBoltMatrix.matrix[2][3];
#else
				// Fallback: approximate hand position from origin + view dir
				VectorCopy(thrower->client->ps.origin, pBoltOrg);
				AngleVectors(tAngles, fwd, right, NULL);
				bolt_org[0] = pBoltOrg[0] + fwd[0] * 8.0f + right[0] * pDif;
				bolt_org[1] = pBoltOrg[1] + fwd[1] * 8.0f + right[1] * pDif;
				bolt_org[2] = pBoltOrg[2];
#endif

				VectorSubtract(client->ps.origin, bolt_org, vDif);
				if (VectorLength(vDif) > 32.0f &&
					(thrower->client->doingThrow - level.time) < 4500)
				{
					// Hand is too far away; break the throw and let the victim escape.
					client->ps.heldByClient = 0;
					client->beingThrown = 0;
					thrower->client->doingThrow = 0;

					thrower->client->ps.forceHandExtend = HANDEXTEND_NONE;
					G_EntitySound(thrower, CHAN_VOICE, G_SoundIndex("*pain25.wav"));

					client->ps.forceDodgeAnim = 2;
					client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
					client->ps.forceHandExtendTime = level.time + 500;
					client->ps.velocity[2] = 400;

					if (client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
					{
						G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
					}
					else
					{
						G_PreDefSound(client->ps.origin, PDSOUND_FORCEJUMP);
					}
				}
				else if ((client->beingThrown - level.time) < 4000)
				{
					// Step into the next part of the throw and launch the victim.
					float vScale = 400.0f;

					client->ps.forceHandExtend = HANDEXTEND_POSTTHROWN;
					client->ps.forceHandExtendTime = level.time + 1200;
					client->ps.forceDodgeAnim = 0;

					thrower->client->ps.forceHandExtend = HANDEXTEND_POSTTHROW;
					thrower->client->ps.forceHandExtendTime = level.time + 200;

					client->ps.heldByClient = 0;
					client->beingThrown = 0;
					thrower->client->doingThrow = 0;

					AngleVectors(thrower->client->ps.viewangles, vDif, NULL, NULL);
					client->ps.velocity[0] = vDif[0] * vScale;
					client->ps.velocity[1] = vDif[1] * vScale;
					client->ps.velocity[2] = 400;

					G_EntitySound(ent, CHAN_VOICE, G_SoundIndex("*pain100.wav"));
					G_EntitySound(thrower, CHAN_VOICE, G_SoundIndex("*jump1.wav"));

					// Credit the thrower if the victim dies from fall/impact.
					client->ps.otherKiller = thrower->s.number;
					client->ps.otherKillerTime = level.time + 8000;
					client->ps.otherKillerDebounceTime = level.time + 100;
					client->otherKillerMOD = MOD_FALLING;
					client->otherKillerVehWeapon = 0;
					client->otherKillerWeaponType = WP_NONE;
				}
				else
				{
					// Try to move the victim next to the thrower's hand; if blocked, break the throw.
					vec3_t intendedOrigin = { 0 };
					trace_t tr = { 0 };
					trace_t tr2 = { 0 };

					VectorSubtract(bolt_org, pBoltOrg, vDif);
					VectorNormalize(vDif);

					VectorClear(client->ps.velocity);
					intendedOrigin[0] = pBoltOrg[0] + vDif[0] * pDif;
					intendedOrigin[1] = pBoltOrg[1] + vDif[1] * pDif;
					intendedOrigin[2] = thrower->client->ps.origin[2];

					trap->Trace(&tr, intendedOrigin, ent->r.mins, ent->r.maxs,
						intendedOrigin, ent->s.number, ent->clipmask, qfalse, 0, 0);
					trap->Trace(&tr2, client->ps.origin, ent->r.mins, ent->r.maxs,
						intendedOrigin, ent->s.number, CONTENTS_SOLID, qfalse, 0, 0);

					if (tr.fraction == 1.0f && tr.startsolid == qfalse &&
						tr2.fraction == 1.0f && tr2.startsolid == qfalse)
					{
						VectorCopy(intendedOrigin, client->ps.origin);

						if ((client->beingThrown - level.time) < 4800)
						{
							client->ps.heldByClient = thrower->s.number + 1;
						}
					}
					else
					{
						// Can't place the victim here; break the throw.
						client->ps.heldByClient = 0;
						client->beingThrown = 0;
						thrower->client->doingThrow = 0;

						thrower->client->ps.forceHandExtend = HANDEXTEND_NONE;
						G_EntitySound(thrower, CHAN_VOICE, G_SoundIndex("*pain25.wav"));

						client->ps.forceDodgeAnim = 2;
						client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
						client->ps.forceHandExtendTime = level.time + 500;
						client->ps.velocity[2] = 400;

						if (client->ps.fd.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
						{
							G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/weapons/force/jumpsmall.mp3"));
						}
						else
						{
							G_PreDefSound(client->ps.origin, PDSOUND_FORCEJUMP);
						}
					}
				}
			}
		}
	}
	else if (client != NULL && client->ps.heldByClient)
	{
		// If no longer being thrown but still flagged as held, clear it.
		client->ps.heldByClient = 0;
	}

	// SP's: an NPC being knocked back or force pushed can't do anything (g_active.cpp ClientThink_real); and what
	// it flies into (G_NPCPmoveImpacts, 2026-11-19). Players and bots keep MP's rules.
	const qboolean npc_impacts = ent->s.number >= MAX_CLIENTS && ent->NPC && ent->client->NPC_class != CLASS_VEHICLE
		? qtrue : qfalse;
	vec3_t npc_pre_org = { 0 }, npc_pre_vel = { 0 };
	const int npc_pre_last_on_ground = ent->client->ps.lastOnGround;
	const int npc_pre_ground = ent->client->ps.groundEntityNum;
	VectorCopy(ent->client->ps.origin, npc_pre_org);
	VectorCopy(ent->client->ps.velocity, npc_pre_vel);
	if (npc_impacts
		&& (ent->client->ps.pm_time && ent->client->ps.pm_flags & PMF_TIME_KNOCKBACK || ent->forcePushTime > level.time))
	{
		//being knocked back, can't do anything!
		ucmd->buttons = 0;
		ucmd->forwardmove = 0;
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
	}

	// set up for pmove
	old_event_sequence = client->ps.eventSequence;

	memset(&pmove, 0, sizeof pmove);

	if (ent->flags & FL_FORCE_GESTURE)
	{
		ent->flags &= ~FL_FORCE_GESTURE;
		ent->client->pers.cmd.buttons |= BUTTON_GESTURE;
	}

	if (ent->client && ent->client->ps.fallingToDeath &&
		level.time - FALL_FADE_TIME > ent->client->ps.fallingToDeath)
	{
		//die!
		if (ent->health > 0)
		{
			gentity_t* otherKiller = ent;
			if (ent->client->ps.otherKillerTime > level.time &&
				ent->client->ps.otherKiller != ENTITYNUM_NONE)
			{
				otherKiller = &g_entities[ent->client->ps.otherKiller];

				if (!otherKiller->inuse)
				{
					otherKiller = ent;
				}
			}
			G_Damage(ent, otherKiller, otherKiller, NULL, ent->client->ps.origin, 9999, DAMAGE_NO_PROTECTION,
				MOD_FALLING);

			G_MuteSound(ent->s.number, CHAN_VOICE); //stop screaming, because you are dead!
		}
	}

	if (ent->client->ps.otherKillerTime > level.time &&
		ent->client->ps.groundEntityNum != ENTITYNUM_NONE &&
		ent->client->ps.otherKillerDebounceTime < level.time)
	{
		ent->client->ps.otherKillerTime = 0;
		ent->client->ps.otherKiller = ENTITYNUM_NONE;
	}
	else if (ent->client->ps.otherKillerTime > level.time &&
		ent->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		if (ent->client->ps.otherKillerDebounceTime < level.time + 100)
		{
			ent->client->ps.otherKillerDebounceTime = level.time + 100;
		}
	}

	//NOTE: can't put USE here *before* PMove!!
	if (ent->client->ps.useDelay > level.time
		&& ent->client->ps.m_iVehicleNum)
	{
		//when in a vehicle, debounce the use...
		ucmd->buttons &= ~BUTTON_USE;
		ucmd->buttons &= ~BUTTON_BOTUSE;
	}

	//FIXME: need to do this before check to avoid walls and cliffs (or just cliffs?)
	G_AddPushVecToUcmd(ent, ucmd);

	//play/stop any looping sounds tied to controlled movement
	G_CheckMovingLoopingSounds(ent, ucmd);

	// a model that can't jump: the jump key plays a taunt
	G_NoJumpTaunt(ent, ucmd);

	{
		pmove.thermalCookTime = WP_ThermalCookTime(ent);
		WP_ThermalCookWarn(ent);
	}
	pmove.ps = &client->ps;
	pmove.cmd = *ucmd;
	if (pmove.ps->pm_type == PM_DEAD)
	{
		pmove.tracemask = MASK_PLAYERSOLID & ~CONTENTS_BODY;
	}
	else if (ent->r.svFlags & SVF_BOT)
	{
		pmove.tracemask = MASK_PLAYERSOLID | CONTENTS_MONSTERCLIP;
	}
	else if (ent->s.eType == ET_NPC && client->NPC_class == CLASS_SAND_CREATURE)
	{
		// As SP, where every figure moves with its own clip mask: under the sand the creature goes through everyone
		// (NPC_spawn.c, AI_SandCreature.c) - it has to get right under its victim to swallow him. With the players' mask
		// it stopped at his body, a body's width away, and never attacked (the team, 2026-12-08).
		pmove.tracemask = ent->clipmask;
	}
	else if (ent->s.eType == ET_NPC && level.gametype == GT_SINGLE_PLAYER)
	{
		// In missions every NPC moves with its own clip mask, as in SP (g_active.cpp). With the players' mask a
		// player clip stopped it: doom_comm's R5, steered through the console, stuck at the blue shields of the
		// droid bays (world brushes with PLAYERCLIP, made to let droids through; the team, 2026-12-14).
		pmove.tracemask = ent->clipmask;
	}
	else
	{
		pmove.tracemask = MASK_PLAYERSOLID;
	}
	pmove.trace = SV_PMTrace;
	pmove.pointcontents = trap->PointContents;
	pmove.debugLevel = g_debugMove.integer;
	pmove.noFootsteps = (dmflags.integer & DF_NO_FOOTSTEPS) > 0;

	pmove.pmove_fixed = pmove_fixed.integer | client->pers.pmoveFixed;
	pmove.pmove_msec = pmove_msec.integer;
	pmove.pmove_float = pmove_float.integer;

	pmove.animations = G_EntAnims(ent); //NULL;

	//rww - bgghoul2
	pmove.ghoul2 = NULL;

#ifdef _DEBUG
	if (g_disableServerG2.integer)
	{
	}
	else
#endif
		if (ent->ghoul2)
		{
			if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
			{
				//if it isn't humanoid then we will be having none of this.
				pmove.ghoul2 = NULL;
			}
			else
			{
				pmove.ghoul2 = ent->ghoul2;
				pmove.g2Bolts_LFoot = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_leg_foot");
				pmove.g2Bolts_RFoot = trap->G2API_AddBolt(ent->ghoul2, 0, "*r_leg_foot");
			}
		}

	//point the saber data to the right place
#if 0
	k = 0;
	while (k < MAX_SABERS)
	{
		if (ent->client->saber[k].model[0])
		{
			pm.saber[k] = &ent->client->saber[k];
		}
		else
		{
			pm.saber[k] = NULL;
		}
		k++;
	}
#endif

	//I'll just do this every frame in case the scale changes in realtime (don't need to update the g2 inst for that)
	VectorCopy(ent->modelScale, pmove.modelScale);
	//rww end bgghoul2

	pmove.gametype = level.gametype;
	pmove.stepSlideFix = g_stepSlideFix.integer;

	pmove.noSpecMove = g_noSpecMove.integer;

	pmove.nonHumanoid = !BG_AnimSetIsHumanoid(ent->localAnimIndex);

	VectorCopy(client->ps.origin, client->oldOrigin);

	//Set up bg entity data
	pmove.baseEnt = (bgEntity_t*)g_entities;
	pmove.entSize = sizeof(gentity_t);

	// (2026-12-14) SP G_CheckClampUcmd: in the back-and-front kick (the multi kick) he turns at his enemies (w_saber.c)
	{
		G_AdjustAnglesForBFKick(ent);
	}

	if (ent->client->ps.saberLockTime > level.time)
	{
		gentity_t* blockOpp = &g_entities[ent->client->ps.saberLockEnemy];

		if (blockOpp && blockOpp->inuse && blockOpp->client)
		{
			vec3_t lockDir = { 0 }, lockAng = { 0 };

			VectorSubtract(blockOpp->r.currentOrigin, ent->r.currentOrigin, lockDir);
			vectoangles(lockDir, lockAng);
			SetClientViewAngle(ent, lockAng);
		}

		if (ent->client->pers.cmd.buttons & BUTTON_BLOCK && ent->client->pers.cmd.buttons & BUTTON_ALT_ATTACK && ent->client->pers.cmd.forwardmove < 0)
		{//breaking out of the saberlock!
			ent->client->ps.saberLockFrame = 0;
		}
		else if (ent->client->ps.saberLockHitCheckTime < level.time)
		{//have moved to next frame since last lock push
			int strength = 0;

			if (ent->r.svFlags & SVF_BOT)
			{
				ent->client->ps.saberLockHitCheckTime = level.time + 25; //check for AI pushes much slower.

				if (ent->client->ps.saberLockHitIncrementTime < level.time)
				{//have moved to next frame since last saberlock attack button press
					ent->client->ps.saberLockHitIncrementTime = level.time + 150;//so we don't register an attack key press more than once per server frame

					if (blockOpp && blockOpp->r.svFlags & SVF_BOT)
					{
						switch (ent->client->ps.fd.saberAnimLevel)
						{
						case SS_FAST:
							strength = Q_irand(1, 2);
							break;
						case SS_MEDIUM:
						case SS_TAVION:
						case SS_DUAL:
						case SS_STAFF:
							strength = Q_irand(2, 3);
							break;
						case SS_STRONG:
						case SS_DESANN:
						case SS_BLASTER: // SS_BLASTER
							strength = Q_irand(3, 4);
							break;
						}
					}
					else
					{
						if (ent->client->pers.botclass == BCLASS_DESANN || ent->client->pers.botclass == BCLASS_VADER
							|| ent->client->pers.botclass == BCLASS_LUKE) // (2026-12-14) Vader as in SP's list
						{
							strength = Q_irand(2, 3);
						}
						else
						{
							strength = Q_irand(1, 2);
						}
					}

					ent->client->ps.saberLockHits += strength > 0 ? strength + G_SaberLockBaseStrength(ent) : strength; // + SP's base (batch 4)
				}

				if (ent->client->ps.saberLockHits > 0)
				{
					if (!ent->client->ps.saberLockAdvance)
					{
						ent->client->ps.saberLockHits--;
					}
					ent->client->ps.saberLockAdvance = qtrue;
				}
			}
			else
			{
				ent->client->ps.saberLockHitCheckTime = level.time + 25;//so we don't push more than once per server frame

				if (ent->client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE)
				{
					if (ent->client->ps.saberLockHitIncrementTime < level.time)
					{//have moved to next frame since last saberlock attack button press
						ent->client->ps.saberLockHitIncrementTime = level.time + 50;//so we don't register an attack key press more than once per server frame

						strength += ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] + Q_irand(1, g_attackskill.integer) + Q_irand(0, ent->client->buttons & BUTTON_ATTACK);

						if (ent->NPC && (ent->client->NPC_class == CLASS_DESANN || ent->client->NPC_class == CLASS_VADER
							|| ent->client->NPC_class == CLASS_LUKE))
						{	// (2026-12-14) SP PM_SaberLocked (an AI push): Desann, Vader and Luke push one stronger
							strength += 1;
						}

						ent->client->ps.saberLockHits += strength > 0 ? strength + G_SaberLockBaseStrength(ent) : strength; // + SP's base (batch 4)
					}
				}
				else
				{
					if (ent->client->ps.saberLockHitIncrementTime < level.time)
					{//have moved to next frame since last saberlock attack button press
						ent->client->ps.saberLockHitIncrementTime = level.time + 50;//so we don't register an attack key press more than once per server frame

						strength = Q_irand(0, ent->client->buttons & BUTTON_ATTACK);

						ent->client->ps.saberLockHits += strength > 0 ? strength + G_SaberLockBaseStrength(ent) : strength; // + SP's base (batch 4)
					}
				}

				if (ent->client->ps.saberLockHits > 0 && ent->client->ps.communicatingflags & 1 << CF_SABERLOCK_ADVANCE)
				{
					if (!ent->client->ps.saberLockAdvance)
					{
						ent->client->ps.saberLockHits--;
					}
					ent->client->ps.saberLockAdvance = qtrue;
				}
			}
		}
	}
	else
	{
		ent->client->ps.saberLockFrame = 0;
		//check for taunt
		if (pmove.cmd.generic_cmd == GENCMD_ENGAGE_DUEL && (level.gametype == GT_DUEL || level.gametype ==
			GT_POWERDUEL))
		{
			//already in a duel, make it a taunt command
			pmove.cmd.buttons |= BUTTON_GESTURE;
		}

		if (pmove.cmd.generic_cmd == GENCMD_TAUNT)
		{
			//already in a duel, make it a taunt command
			pmove.cmd.buttons |= BUTTON_GESTURE;
		}

		if (pmove.cmd.generic_cmd == GENCMD_GLOAT)
		{
			//already in a duel, make it a taunt command
			pmove.cmd.buttons |= BUTTON_GLOAT;
		}

		if (pmove.cmd.generic_cmd == GENCMD_BOW)
		{
			//already in a duel, make it a taunt command
			pmove.cmd.buttons |= BUTTON_RESPECT;
		}

		if (pmove.cmd.generic_cmd == GENCMD_FLOURISH)
		{
			//already in a duel, make it a taunt command
			pmove.cmd.buttons |= BUTTON_FLOURISH;
		}
	}

	qboolean jolt_lead = qfalse;
	if (ent->s.number >= MAX_CLIENTS)
	{
		VectorCopy(ent->r.mins, pmove.mins);
		VectorCopy(ent->r.maxs, pmove.maxs);
		// a ragdoll of the physics held up by a grip: pmove moves it with a small box, its own (its limbs) is put back
		// after (G_JoltRagLeadBox, g_ragphys.c: a body that had lain a while stuck in the floor and could not be lifted)
		jolt_lead = G_JoltRagLeadBox(ent, pmove.mins, pmove.maxs);
#if 1
		if (ent->s.NPC_class == CLASS_VEHICLE &&
			ent->m_pVehicle)
		{
			if (ent->m_pVehicle->m_pPilot)
			{
				//vehicles want to use their last pilot ucmd I guess
				if (level.time - ent->m_pVehicle->m_ucmd.serverTime > 2000)
				{
					//Previous owner disconnected, maybe
					ent->m_pVehicle->m_ucmd.serverTime = level.time;
					ent->client->ps.commandTime = level.time - 100;
					msec = 100;
				}

				memcpy(&pmove.cmd, &ent->m_pVehicle->m_ucmd, sizeof(usercmd_t));

				//no veh can strafe
				pmove.cmd.rightmove = 0;
				//no crouching or jumping!
				pmove.cmd.upmove = 0;

				//NOTE: button presses were getting lost!
				assert(g_entities[ent->m_pVehicle->m_pPilot->s.number].client);
				pmove.cmd.buttons = g_entities[ent->m_pVehicle->m_pPilot->s.number].client->pers.cmd.buttons & (
					BUTTON_ATTACK | BUTTON_ALT_ATTACK);
			}
			if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			{
				if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//ATST crushes anything underneath it
					gentity_t* under = &g_entities[ent->client->ps.groundEntityNum];
					if (under && under->health && under->takedamage)
					{
						vec3_t down = { 0, 0, -1 };
						//FIXME: we'll be doing traces down from each foot, so we'll have a real impact origin
						G_Damage(under, ent, ent, down, under->r.currentOrigin, 100, 0, MOD_CRUSH);
					}
				}
			}
		}
#endif
	}

	// SS_BLASTER: remember the saberlock enemy, a lock shot breaks the lock inside Pmove
	ent->client->saberBlasterLockEnemy = ent->client->ps.saberLockTime >= level.time ? ent->client->ps.saberLockEnemy : ENTITYNUM_NONE;

	vec3_t jolt_rag_origin = { 0 }, jolt_rag_vel = { 0 };
	VectorCopy(ent->client->ps.origin, jolt_rag_origin);
	VectorCopy(ent->client->ps.velocity, jolt_rag_vel);
	Pmove(&pmove);
	if (G_JoltRagged(ent) && !G_JoltRagLed(ent))
	{
		// a body the physics moves (a ragdoll of the physics, g_ragphys.c; DH 2026-12-12, as single player) stays where its
		// hips lie: pmove does not let it fall or slide on as a box, nor brakes its speed (what a blow, a push adds to it
		// goes to its limbs). One held up by a grip is moved by pmove, as before.
		VectorCopy(jolt_rag_origin, ent->client->ps.origin);
		VectorCopy(jolt_rag_vel, ent->client->ps.velocity);
	}

	if (npc_impacts && ent->inuse && ent->client)
	{
		G_NPCPmoveImpacts(ent, npc_pre_org, npc_pre_vel, npc_pre_last_on_ground, msec, &pmove);
		if (ent->inuse && ent->client && npc_pre_ground == ENTITYNUM_NONE
			&& ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//stop the force push effect when he lands (SP)
			ent->forcePushTime = 0;
		}
	}

	G_SaberRiposteUpdate(ent); // riposte window 500 ms, riposte swing 1.5 s at most (g_saberPerfectParry, 2026-11-09)
	G_AimCamBlendUpdate(ent); // his aiming camera blends in and out as his cgame's (g_aimConverge, 2026-12-21)

	if (ent->client->solidHack)
	{
		if (ent->client->solidHack > level.time)
		{
			//whee!
			ent->r.contents = 0;
		}
		else
		{
			ent->r.contents = CONTENTS_BODY;
			ent->client->solidHack = 0;
		}
	}

	if (ent->NPC)
	{
		VectorCopy(ent->client->ps.viewangles, ent->r.currentAngles);
	}

	if (pmove.checkDuelLoss)
	{
		if (pmove.checkDuelLoss > 0 && (pmove.checkDuelLoss <= MAX_CLIENTS || (pmove.checkDuelLoss < (MAX_GENTITIES - 1) && g_entities[pmove.checkDuelLoss - 1].s.eType == ET_NPC)))
		{
			gentity_t* clientLost = &g_entities[pmove.checkDuelLoss - 1];

			if (clientLost && clientLost->inuse && clientLost->client)
			{
				if (Q_irand(0, 3))
				{// 75% chance
					WP_saberKnockOutOfHand(&g_entities[clientLost->client->ps.saberEntityNum], clientLost, vec3_origin);
				}
				else
				{
					WP_SaberDisarmed(&g_entities[clientLost->client->ps.saberEntityNum], clientLost, vec3_origin);
				}
			}
		}

		pmove.checkDuelLoss = 0;
	}

	// (2026-12-15) SP ClientThink_real: whoever stands on a living Rancor (not charging a force jump) is bucked off - the
	// Rancor plays BOTH_BUCK_RIDER (not while it attacks or already bucks) and throws him back over its tail, a little to
	// the side and up, and knocks him down if his set has the knockdown anims. MP had no such rule.
	if (ent->client->ps.groundEntityNum < ENTITYNUM_WORLD && !ent->client->ps.fd.forceJumpCharge
		&& ent->s.NPC_class != CLASS_RANCOR)
	{
		gentity_t* rancorBelow = &g_entities[ent->client->ps.groundEntityNum];

		if (rancorBelow->inuse && rancorBelow->client && rancorBelow->s.eType == ET_NPC
			&& rancorBelow->s.NPC_class == CLASS_RANCOR && rancorBelow->health > 0
			&& rancorBelow->client->ps.legsAnim != BOTH_ATTACK3
			&& rancorBelow->client->ps.legsAnim != BOTH_ATTACK4
			&& rancorBelow->client->ps.legsAnim != BOTH_BUCK_RIDER)
		{
			vec3_t throwDir, throwRight;

			AngleVectors(rancorBelow->r.currentAngles, throwDir, throwRight, NULL);
			VectorScale(throwDir, -1, throwDir);
			VectorMA(throwDir, Q_flrand(-0.5f, 0.5f), throwRight, throwDir);
			throwDir[2] = 0.2f;
			VectorNormalize(throwDir);
			if (!(ent->flags & FL_NO_KNOCKBACK))
			{
				G_Throw(ent, throwDir, Q_flrand(50, 200));
			}
			// SP G_HasKnockdownAnims
			if (BG_HasAnimation(ent->localAnimIndex, BOTH_KNOCKDOWN1) && BG_HasAnimation(ent->localAnimIndex, BOTH_KNOCKDOWN2)
				&& BG_HasAnimation(ent->localAnimIndex, BOTH_KNOCKDOWN3) && BG_HasAnimation(ent->localAnimIndex, BOTH_KNOCKDOWN4)
				&& BG_HasAnimation(ent->localAnimIndex, BOTH_KNOCKDOWN5) && BG_HasAnimation(ent->localAnimIndex, BOTH_SLAPDOWNRIGHT)
				&& BG_HasAnimation(ent->localAnimIndex, BOTH_SLAPDOWNLEFT))
			{
				G_Knockdown(ent, rancorBelow, vec3_origin, 300, qtrue);
			}
			NPC_SetAnim(rancorBelow, SETANIM_BOTH, BOTH_BUCK_RIDER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}

	if (ent->client->ps.groundEntityNum < ENTITYNUM_WORLD)
	{
		//standing on an ent
		gentity_t* groundEnt = &g_entities[ent->client->ps.groundEntityNum];
		if (groundEnt
			&& groundEnt->s.eType == ET_NPC
			&& groundEnt->s.NPC_class == CLASS_VEHICLE
			&& groundEnt->inuse
			&& groundEnt->health > 0
			&& groundEnt->m_pVehicle)
		{
			//standing on a valid, living vehicle
			if (!groundEnt->client->ps.speed
				&& groundEnt->m_pVehicle->m_ucmd.upmove > 0)
			{
				//a vehicle that's trying to take off!
				//just kill me
				vec3_t up = { 0, 0, 1 };
				G_Damage(ent, NULL, NULL, up, ent->r.currentOrigin, 9999999, DAMAGE_NO_PROTECTION, MOD_CRUSH);
				return;
			}
		}
	}

	if (pmove.cmd.generic_cmd &&
		(pmove.cmd.generic_cmd != ent->client->lastGenCmd || ent->client->lastGenCmdTime < level.time))
	{
		ent->client->lastGenCmd = pmove.cmd.generic_cmd;

		if (pmove.cmd.generic_cmd == GENCMD_SABERATTACKCYCLE)
		{
			//saber style toggling debounces debounces faster than normal debouncable commands.
			ent->client->lastGenCmdTime = level.time + 100;
		}
		else if (pmove.cmd.generic_cmd != GENCMD_FORCE_THROW &&
			pmove.cmd.generic_cmd != GENCMD_FORCE_PULL &&
			pmove.cmd.generic_cmd != GENCMD_FORCE_SPEED)
		{
			//these are the only two where you wouldn't care about a delay between
			ent->client->lastGenCmdTime = level.time + 300; //default 100ms debounce between issuing the same command.
		}

		switch (pmove.cmd.generic_cmd)
		{
		case 0:
			break;
		case GENCMD_SABERSWITCH:
			Cmd_ToggleSaber_f(ent);
			break;
		case GENCMD_ENGAGE_DUEL:
			if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
			{
				G_SetTauntAnim(ent, TAUNT_TAUNT);
			}
			else
			{
				Cmd_EngageDuel_f(ent);
			}
			break;
		case GENCMD_FORCE_HEAL:
			ForceHeal(ent);
			break;
		case GENCMD_FORCE_SPEED:
			ForceSpeed(ent, 0);
			break;
		case GENCMD_FORCE_THROW:
			ForceThrow(ent, qfalse);
			break;
		case GENCMD_FORCE_PULL:
			ForceThrow(ent, qtrue);
			break;
		case GENCMD_FORCE_DISTRACT:
			ForceTelepathy(ent);
			break;
		case GENCMD_FORCE_RAGE:
			ForceRage(ent);
			break;
		case GENCMD_FORCE_PROTECT:
			ForceProtect(ent);
			break;
		case GENCMD_FORCE_ABSORB:
			ForceAbsorb(ent);
			break;
		case GENCMD_FORCE_HEALOTHER:
			ForceTeamHeal(ent);
			break;
		case GENCMD_FORCE_FORCEPOWEROTHER:
			ForceTeamForceReplenish(ent);
			break;
		case GENCMD_FORCE_SEEING:
			ForceSeeing(ent);
			break;

			/////////////////////////////////////////////////////////////////////////////////////////
		case GENCMD_USE_SEEKER: //HI_SEEKER
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SEEKER &&
				G_ItemUsable(&ent->client->ps, HI_SEEKER))
			{
				ItemUse_Seeker(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_SEEKER, 0);
				ent->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_SEEKER); // TAKE AWAY AFTER USE ?
			}
			break;
		case GENCMD_USE_SHIELD: //HI_SHIELD
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SHIELD &&
				G_ItemUsable(&ent->client->ps, HI_SHIELD))
			{
				ItemUse_Shield(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_SHIELD, 0);
			}
			break;
		case GENCMD_USE_MEDPAC: //HI_MEDPAC
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC &&
				G_ItemUsable(&ent->client->ps, HI_MEDPAC))
			{
				ItemUse_MedPack(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_MEDPAC, 0);
				ent->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_MEDPAC); // TAKE AWAY AFTER USE ?
			}
			break;
		case GENCMD_USE_MEDPAC_BIG:  //HI_MEDPAC_BIG
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC_BIG &&
				G_ItemUsable(&ent->client->ps, HI_MEDPAC_BIG))
			{
				ItemUse_MedPack_Big(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_MEDPAC_BIG, 0);
				ent->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_MEDPAC_BIG); // TAKE AWAY AFTER USE ?
			}
			break;
		case GENCMD_USE_ELECTROBINOCULARS: //HI_BINOCULARS
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_BINOCULARS &&
				G_ItemUsable(&ent->client->ps, HI_BINOCULARS))
			{
				ItemUse_Binoculars(ent);
				if (ent->client->ps.zoomMode == 0)
				{
					G_AddEvent(ent, EV_USE_ITEM0 + HI_BINOCULARS, 1);
				}
				else
				{
					G_AddEvent(ent, EV_USE_ITEM0 + HI_BINOCULARS, 2);
				}
			}
			break;
		case GENCMD_USE_SENTRY: //HI_SENTRY_GUN
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SENTRY_GUN &&
				G_ItemUsable(&ent->client->ps, HI_SENTRY_GUN))
			{
				ItemUse_Sentry(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_SENTRY_GUN, 0);
				ent->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_SENTRY_GUN); // TAKE AWAY AFTER USE ?
			}
			break;
		case GENCMD_USE_JETPACK: //HI_JETPACK
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_JETPACK &&
				G_ItemUsable(&ent->client->ps, HI_JETPACK))
			{
				ItemUse_Jetpack(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_JETPACK, 0);
			}
			break;

		case GENCMD_USE_HEALTHDISP: // HI_HEALTHDISP
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_HEALTHDISP &&
				G_ItemUsable(&ent->client->ps, HI_HEALTHDISP))
			{
				ItemUse_UseDisp(ent, HI_HEALTHDISP);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_HEALTHDISP, 0);
			}
			break;
		case GENCMD_USE_AMMODISP: //HI_AMMODISP
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_AMMODISP &&
				G_ItemUsable(&ent->client->ps, HI_AMMODISP))
			{
				ItemUse_UseDisp(ent, HI_AMMODISP);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_AMMODISP, 0);
			}
			break;
		case GENCMD_USE_EWEB: //HI_EWEB
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_EWEB &&
				G_ItemUsable(&ent->client->ps, HI_EWEB))
			{
				ItemUse_UseEWeb(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_EWEB, 0);
			}
			break;
		case GENCMD_USE_CLOAK: //HI_CLOAK
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_CLOAK &&
				G_ItemUsable(&ent->client->ps, HI_CLOAK))
			{
				if (ent->client->ps.powerups[PW_CLOAKED])
				{
					//decloak
					Jedi_Decloak(ent);
				}
				else
				{
					//cloak
					if (ent->r.svFlags & SVF_BOT)
					{
						if (ent->health > 0
							&& ent->painDebounceTime < level.time
							&& !ent->client->ps.saberInFlight
							&& !PM_SaberInAttack(ent->client->ps.saberMove)
							&& ent->client->ps.fd.forceGripBeingGripped <= level.time
							&& !(ent->client->ps.communicatingflags & 1 << CF_CLOAK_CHARGE_RESTRICTION))
						{
							Jedi_Cloak(ent);
						}
					}
					else
					{
						player_Cloak(ent);
					}
				}
			}
			break;
		case GENCMD_FLAMETHROWER://HI_FLAMETHROWER
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_FLAMETHROWER &&
				G_ItemUsable(&ent->client->ps, HI_FLAMETHROWER))
			{
				ItemUse_FlameThrower(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_FLAMETHROWER, 0);
			}
			break;

		case GENCMD_USE_SWOOP: //HI_SWOOP
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_SWOOP &&
				G_ItemUsable(&ent->client->ps, HI_SWOOP))
			{
				ItemUse_Swoop(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_SWOOP, 0);
			}
			break;
		case GENCMD_USE_DECCA: //HI_DROIDEKA
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_DROIDEKA &&
				G_ItemUsable(&ent->client->ps, HI_DROIDEKA))
			{
				ItemUse_Decca(ent);
				G_AddEvent(ent, EV_USE_ITEM0 + HI_DROIDEKA, 0);
			}
			break;

		case GENCMD_USE_SPHERESHIELD: //HI_SPHERESHIELD
			if ((ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & (1 << HI_SPHERESHIELD)) &&
				G_ItemUsable(&ent->client->ps, HI_SPHERESHIELD))
			{
				if (ent->client->ps.powerups[PW_SPHERESHIELDED])
				{//decloak
					Sphereshield_Off(ent);
				}
				else
				{//cloak
					Sphereshield_On(ent);
				}
			}
			break;

		case GENCMD_USE_GRAPPLE: //HI_GRAPPLE
			if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_GRAPPLE &&
				G_ItemUsable(&ent->client->ps, HI_GRAPPLE))
			{
				//
				G_AddEvent(ent, EV_USE_ITEM0 + HI_GRAPPLE, 0);
			}
			break;
			//////////////////////////////////////////////////////////////////////////////////////////////////

		case GENCMD_SABERATTACKCYCLE:
			Cmd_SaberAttackCycle_f(ent);
			break;
		case GENCMD_TAUNT:
			G_SetTauntAnim(ent, TAUNT_TAUNT);
			break;
		case GENCMD_BOW:
			G_SetTauntAnim(ent, TAUNT_BOW);
			break;
		case GENCMD_MEDITATE:
			G_SetTauntAnim(ent, TAUNT_MEDITATE);
			break;
		case GENCMD_FLOURISH:
			G_SetTauntAnim(ent, TAUNT_FLOURISH);
			break;
		case GENCMD_GLOAT:
			G_SetTauntAnim(ent, TAUNT_GLOAT);
			break;
		case GENCMD_SURRENDER:
			G_SetTauntAnim(ent, TAUNT_SURRENDER);
			break;
		case GENCMD_FORCE_DARK_STASIS:
			ForceDarkStasis(ent);
			break;
		case GENCMD_FORCE_PROJECTION:
			ForceProjection(ent);
			break;
		default:
			break;
		}
	}

	// sitting in an SP emplaced gun chair: the chair turns with him, he stays in its seat (g_weapon.c, 2026-11-18)
	G_EmplacedChairThink(ent);

	// save results of pmove
	if (ent->client->ps.eventSequence != old_event_sequence)
	{
		ent->eventTime = level.time;
	}
	G_NPCLoopSound(ent);
	if (g_smoothClients.integer)
	{
		BG_PlayerStateToEntityStateExtraPolate(&ent->client->ps, &ent->s, ent->client->ps.commandTime, qfalse);
		//rww - 12-03-02 - Don't snap the origin of players! It screws prediction all up.
	}
	else
	{
		BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qfalse);
	}

	if (isNPC)
	{
		ent->s.eType = ET_NPC;
	}

	SendPendingPredictableEvents(&ent->client->ps);

	if (ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_GRAPPLE &&
		ent->client->ps.weapon == WP_MELEE &&
		ent->client->skillLevel[SK_GRAPPLE] >= FORCE_LEVEL_1)
	{
		if (ucmd->buttons & BUTTON_GRAPPLE && !(ucmd->buttons & BUTTON_WALKING) && !
			PM_RunningAnim(ent->client->ps.legsAnim) && !PM_WalkingAnim(ent->client->ps.legsAnim)
			&& ent->client->ps.pm_type != PM_DEAD
			&& !ent->client->hookhasbeenfired)
		{
			if (ent->client && ent->client->hookDebounceTime > level.time)
			{
				if (ent->client->hook)
				{
					Weapon_HookFree(ent->client->hook);
				}
			}
			else
			{
				if (ent->client->ps.eFlags2 & EF2_FLYING || ent->s.groundEntityNum == ENTITYNUM_NONE || PM_CrouchAnim(
					ent->client->ps.legsAnim))
				{
					Boba_FireWristMissile(ent, BOBA_MISSILE_VIBROBLADE); // (SP: the wrist vibroblade stab; DH 2026-11-03)
				}
				else
				{
					Weapon_GrapplingHook_Fire(ent);
					ent->client->hookhasbeenfired = qtrue;
					NPC_SetAnim(ent, SETANIM_BOTH, BOTH_PULL_IMPALE_STAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_ITEM, "sound/weapons/grapple/hookfire.wav");
					ent->client->hookDebounceTime = level.time + 0;
				}
			}
		}
		else if (client->hook && (client->fireHeld == qfalse ||
			!(ucmd->buttons & BUTTON_GRAPPLE) ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			PM_RunningAnim(ent->client->ps.legsAnim) ||
			PM_WalkingAnim(ent->client->ps.legsAnim) ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_HookFree(client->hook);
		}
	}
	else if (level.gametype == GT_SINGLE_PLAYER && ent->client->ps.weapon == WP_MELEE)
	{
		if (ucmd->buttons & BUTTON_GRAPPLE && !(ucmd->buttons & BUTTON_WALKING) && !
			PM_RunningAnim(ent->client->ps.legsAnim) && !PM_WalkingAnim(ent->client->ps.legsAnim)
			&& ent->client->ps.pm_type != PM_DEAD
			&& !ent->client->hookhasbeenfired)
		{
			if (ent->client && ent->client->hookDebounceTime > level.time)
			{
				if (ent->client->hook)
				{
					Weapon_HookFree(ent->client->hook);
				}
			}
			else
			{
				if (ent->client->ps.eFlags2 & EF2_FLYING || ent->s.groundEntityNum == ENTITYNUM_NONE || PM_CrouchAnim(
					ent->client->ps.legsAnim))
				{
					Boba_FireWristMissile(ent, BOBA_MISSILE_VIBROBLADE); // (SP: the wrist vibroblade stab; DH 2026-11-03)
				}
				else
				{
					Weapon_GrapplingHook_Fire(ent);
					ent->client->hookhasbeenfired = qtrue;
					NPC_SetAnim(ent, SETANIM_BOTH, BOTH_PULL_IMPALE_STAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					G_SoundOnEnt(ent, CHAN_ITEM, "sound/weapons/grapple/hookfire.wav");
					ent->client->hookDebounceTime = level.time + 0;
				}
			}
		}
		else if (client->hook && (client->fireHeld == qfalse ||
			!(ucmd->buttons & BUTTON_GRAPPLE) ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			PM_RunningAnim(ent->client->ps.legsAnim) ||
			PM_WalkingAnim(ent->client->ps.legsAnim) ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_HookFree(client->hook);
		}
	}
	else if (ent->client->ps.weapon == WP_STUN_BATON && HoldingStun)
	{
		if (ent->client->ps.pm_type != PM_DEAD && !ent->client->stunhasbeenfired)
		{
			if (ent->client && ent->client->stunDebounceTime > level.time)
			{
				if (client->stun)
				{
					Weapon_StunFree(client->stun);
				}
			}
			else
			{
				Weapon_AltStun_Fire(ent);
				ent->client->stunhasbeenfired = qtrue;
				G_SoundOnEnt(ent, CHAN_ITEM, "sound/weapons/noghri/fire.mp3");
				ent->client->stunDebounceTime = level.time + 0;
			}
		}
		else if (client->stun && (client->stunHeld == qfalse ||
			!HoldingStun ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_StunFree(client->stun);
		}
	}
	else
	{
		if (client->hook && (client->fireHeld == qfalse ||
			!(ucmd->buttons & BUTTON_GRAPPLE) ||
			ucmd->buttons & BUTTON_USE ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_HookFree(client->hook);
		}

		if (client->stun && (client->stunHeld == qfalse ||
			!HoldingStun ||
			ucmd->buttons & BUTTON_USE ||
			ucmd->buttons & BUTTON_BLOCK ||
			ent->client->ps.pm_type == PM_DEAD))
		{
			Weapon_StunFree(client->stun);
		}

		if (!(ent->client->ps.eFlags & EF_FIRING))
		{
			client->fireHeld = qfalse;
			client->stunHeld = qfalse;
		}
	}

	// use the snapped origin for linking so it matches client predicted versions
	VectorCopy(ent->s.pos.trBase, ent->r.currentOrigin);
	G_JoltRagLedPlace(ent, ent->r.currentOrigin); // (a body that hangs in a grip: where it hangs, not where it is led)

	if (jolt_lead)
	{
		// (its own box stays: G_JoltRagBox takes it on from there)
	}
	else if (ent->s.eType != ET_NPC ||
		ent->s.NPC_class != CLASS_VEHICLE ||
		!ent->m_pVehicle ||
		!ent->m_pVehicle->m_iRemovedSurfaces)
	{
		//let vehicles that are getting broken apart do their own crazy sizing stuff
		VectorCopy(pmove.mins, ent->r.mins);
		VectorCopy(pmove.maxs, ent->r.maxs);
	}
	G_JoltRagBox(ent, qtrue); // (a ragdoll of the physics: its box takes in its parts - g_ragphys.c)

	ent->waterlevel = pmove.waterlevel;
	ent->watertype = pmove.watertype;

	// execute client events
	ClientEvents(ent, old_event_sequence);

	if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
	{
		// back on the ground: the throw of a push trigger is over (SP clears PMF_TRIGGER_PUSHED at the end of the move) -
		// before this move's triggers are touched, which may throw him again
		ent->client->triggerPushed = qfalse;
	}

	if (pmove.useEvent)
	{
		//TODO: Use
		//		TryUse( ent );
	}
	if (ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) && ent->client->pers.cmd.buttons & BUTTON_USE
		&& !in_camera && ent->health > 0 && ent->client->sess.sessionTeam != TEAM_SPECTATOR
		&& !PM_SaberInTransitionAny(ent->client->ps.saberMove) && !PM_SaberInAttack(ent->client->ps.saberMove)
		&& ent->client->ps.weaponTime <= 0 && ent->client->ps.saberLockTime < level.time)
	{
		// (2026-12-15) SP: the use button also orders an ally to attack the enemy under the crosshair (G_AllyCallout)
		G_AllyCallout(ent);
	}
	if (ent->client->pers.cmd.buttons & BUTTON_USE && ent->client->ps.useDelay < level.time)
	{
		TryUse(ent);
		ent->client->ps.useDelay = level.time + 100;
	}
	if (ent->client->pers.cmd.buttons & BUTTON_BOTUSE && ent->client->ps.useDelay < level.time)
	{
		TryUse(ent);
		ent->client->ps.useDelay = level.time + 100;
	}

	// link entity now, after any personal teleporters have been used
	trap->LinkEntity((sharedEntity_t*)ent);
	if (!ent->client->noclip)
	{
		G_TouchTriggers(ent);
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		G_UseHint(ent); // the use icon, as SP (g_utils.c)
	}

	// NOTE: now copy the exact origin over otherwise clients can be snapped into solid
	VectorCopy(ent->client->ps.origin, ent->r.currentOrigin);
	G_JoltRagLedPlace(ent, ent->r.currentOrigin);

	// touch other objects
	ClientImpacts(ent, &pmove);

	// save results of triggers and client events
	if (ent->client->ps.eventSequence != old_event_sequence)
	{
		ent->eventTime = level.time;
	}

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;
	client->latched_buttons |= client->buttons & ~client->oldbuttons;

	// burning (w_saber.c): the damage ticks, put out by rolling / water / death
	Player_CheckBurn(ent);

	// Did we kick someone in our pmove sequence?
	if (client->ps.forceKickFlip && !(client->buttons & BUTTON_GRAPPLE))
	{
		gentity_t* face_kicked = &g_entities[client->ps.forceKickFlip - 1];

		if (face_kicked && face_kicked->client && (!OnSameTeam(ent, face_kicked) || g_friendlyFire.integer) &&
			(!face_kicked->client->ps.duelInProgress || face_kicked->client->ps.duelIndex == ent->s.number) &&
			(!ent->client->ps.duelInProgress || ent->client->ps.duelIndex == face_kicked->s.number))
		{
			if (face_kicked && face_kicked->client && face_kicked->health && face_kicked->takedamage)
			{
				//push them away and do pain
				vec3_t oppDir = { 0 };
				int strength = (int)VectorNormalize2(client->ps.velocity, oppDir);

				strength *= 0.05;

				VectorScale(oppDir, -1, oppDir);

				if (ent->client->ps.fd.forceGripCripple)
				{
					G_Damage(face_kicked, ent, ent, oppDir, client->ps.origin, 5, DAMAGE_NO_ARMOR, MOD_MELEE);
				}
				else
				{
					G_Damage(face_kicked, ent, ent, oppDir, client->ps.origin, strength, DAMAGE_NO_ARMOR, MOD_MELEE);
				}

				//WE NEED TO RELEASE THE WALL!!!!
				if (face_kicked->client->ps.pm_flags & PMF_STUCK_TO_WALL)
				{
					face_kicked->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
				}

				if (face_kicked->client->ps.weapon != WP_SABER ||
					face_kicked->client->ps.fd.saberAnimLevel != FORCE_LEVEL_3 ||
					!PM_SaberInAttack(face_kicked->client->ps.saberMove) && !
					PM_SaberInStart(face_kicked->client->ps.saberMove) && !
					PM_SaberInReturn(face_kicked->client->ps.saberMove) && !PM_SaberInTransition(
						face_kicked->client->ps.saberMove))
				{
					if (face_kicked->health > 0 &&
						face_kicked->client->ps.stats[STAT_HEALTH] > 0 &&
						!PM_InKnockDown(&face_kicked->client->ps))
					{
						if (BG_KnockDownable(&face_kicked->client->ps) && Q_irand(1, 10) <= 3)
						{
							//only actually knock over sometimes, but always do velocity hit
							//SP knockdown and getup, with the strength of the SP kicks
							G_Knockdown(face_kicked, ent, oppDir, 80, qtrue);
						}

						face_kicked->client->ps.otherKiller = ent->s.number;
						face_kicked->client->ps.otherKillerTime = level.time + 5000;
						face_kicked->client->ps.otherKillerDebounceTime = level.time + 100;
						face_kicked->client->otherKillerMOD = MOD_MELEE;
						face_kicked->client->otherKillerVehWeapon = 0;
						face_kicked->client->otherKillerWeaponType = WP_NONE;

						face_kicked->client->ps.velocity[0] = oppDir[0] * (strength * 40);
						face_kicked->client->ps.velocity[1] = oppDir[1] * (strength * 40);
						face_kicked->client->ps.velocity[2] = 200;
					}
				}

				G_Sound(face_kicked, CHAN_AUTO, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
			}
		}

		client->ps.forceKickFlip = 0;
	}

	// check for respawning
	if (client->ps.stats[STAT_HEALTH] <= 0
		&& !(client->ps.eFlags2 & EF2_HELD_BY_MONSTER) //can't respawn while being eaten
		&& ent->s.eType != ET_NPC)
	{
		G_DroidVanishThink(ent); // a dead small droid is gone behind its explosion (g_droidBodyVanish)

		// wait for the attack button to be pressed
		if (level.time > client->respawnTime && !gDoSlowMoDuel)
		{
			// forcerespawn is to prevent users from waiting out powerups
			int forceRes = g_forceRespawn.integer;

			if (level.gametype == GT_POWERDUEL)
			{
				forceRes = 1;
			}
			else if (level.gametype == GT_SIEGE && g_siegeRespawn.integer)
			{
				//wave respawning on
				forceRes = 1;
			}
			else if ((level.gametype == GT_FFA ||
				level.gametype == GT_TEAM ||
				level.gametype == GT_CTF) &&
				g_ffaRespawnTimer.integer)
			{
				//wave respawning on
				forceRes = 1;
			}

			if (forceRes > 0 &&
				level.time - client->respawnTime > forceRes * 1000)
			{
				ClientRespawn(ent);
				return;
			}

			// pressing attack or use is the normal respawn method
			if (ucmd->buttons & (BUTTON_ATTACK | BUTTON_USE_HOLDABLE))
			{
				ClientRespawn(ent);
			}
		}
		else if (gDoSlowMoDuel)
		{
			client->respawnTime = level.time + 1000;
		}
		return;
	}

	// breakable saber staffs: wear recovery, the cracked sparks, the break
	WP_SaberWearThink(ent, msec);

	// perform once-a-second actions
	ClientTimerActions(ent, msec);

	G_UpdateClientBroadcasts(ent);

	//try some idle anims on ent if getting no input and not moving for some time
	if (ent->client->ps.weapon == WP_SABER)
	{
		G_CheckClientIdleSabers(ent, ucmd);
	}
	else
	{
		G_CheckClientIdleGuns(ent, ucmd);
	}

	// This code was moved here from clientThink to fix a problem with g_synchronousClients
	// being set to 1 when in vehicles.
	if (ent->s.number < MAX_CLIENTS && ent->client->ps.m_iVehicleNum)
	{
		//driving a vehicle
		//run it
		if (g_entities[ent->client->ps.m_iVehicleNum].inuse && g_entities[ent->client->ps.m_iVehicleNum].client)
		{
			ClientThink(ent->client->ps.m_iVehicleNum, &g_entities[ent->client->ps.m_iVehicleNum].m_pVehicle->m_ucmd);
		}
		else
		{
			//vehicle no longer valid?
			ent->client->ps.m_iVehicleNum = 0;
		}
	}
}

/*
==================
G_CheckClientTimeouts

Checks whether a client has exceded any timeouts and act accordingly
==================
*/
void G_CheckClientTimeouts(gentity_t* ent)
{
	// Only timeout supported right now is the timeout to spectator mode
	if (!g_timeouttospec.integer)
	{
		return;
	}

	// Already a spectator, no need to boot them to spectator
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}

	// See how long its been since a command was received by the client and if its
	// longer than the timeout to spectator then force this client into spectator mode
	if (level.time - ent->client->pers.cmd.serverTime > g_timeouttospec.integer * 1000)
	{
		SetTeam(ent, "spectator");
	}
}

/*
==================
G_MDWheel_Move

The MD weapon / force wheel's state in his move (cgame cg_weapons.c): taken out of it, with attack / alt attack while
they are the wheel's (bg_misc.c BG_MDWheel_UserCmd). When the wheel closes his view's pitch goes back to where it was
when it opened, as MD SP (the client gives the yaw back itself; it has no way to set the pitch)
==================
*/
static void G_MDWheel_Move(gclient_t* client)
{
	const qboolean open = BG_MDWheel_UserCmd(&client->pers.cmd) & MDWHEEL_CMD_OPEN ? qtrue : qfalse;

	if (open && !client->mdWheelOpen)
	{
		// the view's pitch of his last move (bg_pmove.c PM_UpdateViewAngles: his move plus delta_angles; its clamp at
		// straight up / down moves delta_angles, so the view is kept, not his move's angle)
		client->mdWheelPitch = (client->mdWheelLastPitch + client->ps.delta_angles[PITCH]) & 0xffff;
	}
	else if (!open && client->mdWheelOpen && client->ps.stats[STAT_HEALTH] > 0 && client->ps.pm_type != PM_SPECTATOR
		&& client->ps.pm_type != PM_INTERMISSION)
	{
		// this move turns on from there
		client->ps.delta_angles[PITCH] = (client->mdWheelPitch - client->mdWheelLastPitch) & 0xffff;
	}
	client->mdWheelOpen = open;
	client->mdWheelLastPitch = client->pers.cmd.angles[PITCH];
}

/*
==================
G_MDWheel_SendForceLevels

The levels of his force powers for his wheel's "Level: N" (cgame cg_weapons.c CG_MDWheel_ForceLevels_f, the server
command "mdfplv <one digit per power>"): the snapshots carry only levitation's, sight's and speed's (msg.cpp). Sent when
they change, and again when his cgame asks ("mdfplv", g_cmds.c: a vid_restart)
==================
*/
static void G_MDWheel_SendForceLevels(gentity_t* ent)
{
	gclient_t* client = ent->client;
	char levels[NUM_FORCE_POWERS + 1];

	if (client->pers.connected != CON_CONNECTED)
	{
		return;
	}
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		const int level = client->ps.fd.forcePowerLevel[i];
		levels[i] = (char)('0' + (level < 0 ? 0 : level > 9 ? 9 : level));
	}
	levels[NUM_FORCE_POWERS] = 0;
	if (strcmp(levels, client->mdForceLevelsSent))
	{
		Q_strncpyz(client->mdForceLevelsSent, levels, sizeof client->mdForceLevelsSent);
		trap->SendServerCommand(ent - g_entities, va("mdfplv %s", levels));
	}
}

/*
==================
ClientThink

A new command has arrived from the client
==================
*/
void ClientThink(const int clientNum, const usercmd_t* ucmd)
{
	gentity_t* ent = g_entities + clientNum;
	if (clientNum < MAX_CLIENTS)
	{
		trap->GetUsercmd(clientNum, &ent->client->pers.cmd);
	}

	// mark the time we got info, so we can display the
	// phone jack if they don't get any for a while
	ent->client->lastCmdTime = level.time;

	if (ucmd)
	{
		ent->client->pers.cmd = *ucmd;
	}
	if (clientNum < MAX_CLIENTS)
	{
		G_MDWheel_Move(ent->client);
	}

	if (ent->s.eType == ET_PLAYER)
	{
		if (ent->client->ps.pm_flags & PMF_DUCKED)
		{
			ent->r.maxs[2] = ent->client->ps.crouchheight;
			ent->r.maxs[1] = 8;
			ent->r.maxs[0] = 8;
			ent->r.mins[1] = -8;
			ent->r.mins[0] = -8;
		}
		else if (!(ent->client->ps.pm_flags & PMF_DUCKED))
		{
			ent->r.maxs[2] = ent->client->ps.standheight - 8;
			ent->r.maxs[1] = 8;
			ent->r.maxs[0] = 8;
			ent->r.mins[1] = -8;
			ent->r.mins[0] = -8;
		}
	}

	if (!(ent->r.svFlags & SVF_BOT) && !g_synchronousClients.integer)
	{
		ClientThink_real(ent);
	}
	else if (clientNum >= MAX_CLIENTS)
	{
		ClientThink_real(ent);
	}
}

void G_RunClient(gentity_t* ent)
{
	// force client updates if they're not sending packets at roughly 4hz
	if (!(ent->r.svFlags & SVF_BOT) && g_forceClientUpdateRate.integer && ent->client->lastCmdTime < level.time -
		g_forceClientUpdateRate.integer)
	{
		trap->GetUsercmd(ent - g_entities, &ent->client->pers.cmd);
		BG_MDWheel_UserCmd(&ent->client->pers.cmd); // (the wheel's bits; G_MDWheel_Move had that move already)

		ent->client->lastCmdTime = level.time;

		// fill with seemingly valid data
		ent->client->pers.cmd.serverTime = level.time;
		ent->client->pers.cmd.buttons = 0;
		ent->client->pers.cmd.forwardmove = ent->client->pers.cmd.rightmove = ent->client->pers.cmd.upmove = 0;

		ClientThink_real(ent);
		return;
	}

	if (!(ent->r.svFlags & SVF_BOT) && !g_synchronousClients.integer)
	{
		return;
	}
	ent->client->pers.cmd.serverTime = level.time;
	ClientThink_real(ent);
}

/*
==================
SpectatorClientEndFrame

==================
*/
static void SpectatorClientEndFrame(const gentity_t* ent)
{
	if (ent->s.eType == ET_NPC)
	{
		assert(0);
		return;
	}

	// if we are doing a chase cam or a remote view, grab the latest info
	if (ent->client->sess.spectatorState == SPECTATOR_FOLLOW)
	{
		int clientNum = ent->client->sess.spectatorClient;

		// team follow1 and team follow2 go to whatever clients are playing
		if (clientNum == -1)
		{
			clientNum = level.follow1;
		}
		else if (clientNum == -2)
		{
			clientNum = level.follow2;
		}
		if (clientNum >= 0)
		{
			const gclient_t* cl = &level.clients[clientNum];
			if (cl->pers.connected == CON_CONNECTED && cl->sess.sessionTeam != TEAM_SPECTATOR)
			{
				ent->client->ps.eFlags = cl->ps.eFlags;
				ent->client->ps = cl->ps;
				ent->client->ps.pm_flags |= PMF_FOLLOW;
				return;
			}
			// drop them to free spectators unless they are dedicated camera followers
			if (ent->client->sess.spectatorClient >= 0)
			{
				ent->client->sess.spectatorState = SPECTATOR_FREE;
				ClientBegin(ent->client - level.clients, qtrue);
			}
		}
	}

	if (ent->client->sess.spectatorState == SPECTATOR_SCOREBOARD)
	{
		ent->client->ps.pm_flags |= PMF_SCOREBOARD;
	}
	else
	{
		ent->client->ps.pm_flags &= ~PMF_SCOREBOARD;
	}
}

/*
==============
ClientEndFrame

Called at the end of each server frame for each connected client
A fast client will have multiple ClientThink for each ClientEdFrame,
while a slow client may have multiple ClientEndFrame between ClientThink.
==============
*/
extern void G_Shop_PlayerThink(gentity_t* ent);

void ClientEndFrame(gentity_t* ent)
{
	qboolean isNPC = qfalse;

	if (ent->s.eType == ET_NPC)
	{
		isNPC = qtrue;
	}

	if (!isNPC && !(ent->r.svFlags & SVF_BOT) && ent->s.number < MAX_CLIENTS)
	{
		G_Shop_PlayerThink(ent); // the shop (2026-11-01, g_pazaak.c): the starting credits, the open menu
		G_MDWheel_SendForceLevels(ent);
	}

	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		SpectatorClientEndFrame(ent);
		return;
	}

	// a script's light on the players (SET_MORELIGHT_PLAYER): every player, who comes in later or back after his death too, and
	// also after a scene, whose end clears his eFlags (g_camera.c; the place is usually still as dark: md_egg_jedi) (2026-12-22)
	if (level.scriptPlayerLight && !isNPC)
	{
		ent->client->ps.eFlags |= EF_MORELIGHT;
	}
	else if (!isNPC)
	{
		ent->client->ps.eFlags &= ~EF_MORELIGHT;
	}

	// turn off any expired powerups
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (ent->client->ps.powerups[i] < level.time)
		{
			ent->client->ps.powerups[i] = 0;
		}
	}

	// save network bandwidth
#if 0
	if (!g_synchronousClients->integer && (ent->client->ps.pm_type == PM_NORMAL || ent->client->ps.pm_type == PM_JETPACK || ent->client->ps.pm_type == PM_FLOAT)) {
		// FIXME: this must change eventually for non-sync demo recording
		VectorClear(ent->client->ps.viewangles);
	}
#endif

	//
	// If the end of unit layout is displayed, don't give
	// the player any normal movement attributes
	//
	if (level.intermissiontime)
	{
		if (ent->s.number < MAX_CLIENTS || ent->client->NPC_class == CLASS_VEHICLE)
		{
			//players and vehicles do nothing in intermissions
			return;
		}
	}

	// burn from lava, etc
	P_WorldEffects(ent);
	{	// breath bar (cg_drawAirBar): air left while it is being used up under water
		const int airLeft = ent->client->airOutTime - level.time;
		ent->client->ps.stats[STAT_AIR] = airLeft < 11900 ? 1 + (airLeft > 0 ? (airLeft < 12000 ? airLeft : 12000) : 0) / 100 : 0;
	}
	if (ent->client->ps.pm_type == PM_DEAD && ent->waterlevel >= 2
		&& (ent->client->ps.legsAnim == BOTH_DEATH19
			? BG_WaterDeathFrame(&ent->client->ps, G_EntAnims(ent)) >= 45.0f	// BOTH_DEATH19: from its frame 45
			: ent->client->ps.legsTimer <= 0))	// after the death anim
	{	// dead in water: ragdoll (the body floats, bg_pmove PM_WaterMove) (DH 2026-10-25)
		ent->client->ps.eFlags |= EF_RAG;
	}

	// apply all the damage taken this frame
	P_DamageFeedback(ent);

	// add the EF_CONNECTION flag if we haven't gotten commands recently
	if (level.time - ent->client->lastCmdTime > 1000)
		ent->client->ps.eFlags |= EF_CONNECTION;
	else
		ent->client->ps.eFlags &= ~EF_CONNECTION;

	ent->client->ps.stats[STAT_HEALTH] = ent->health; // FIXME: get rid of ent->health...

	G_SetClientSound(ent);

	// set the latest infor
	if (g_smoothClients.integer)
	{
		BG_PlayerStateToEntityStateExtraPolate(&ent->client->ps, &ent->s, ent->client->ps.commandTime, qfalse);
		//rww - 12-03-02 - Don't snap the origin of players! It screws prediction all up.
	}
	else
	{
		BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qfalse);
	}

	if (isNPC)
	{
		ent->s.eType = ET_NPC;
	}

	SendPendingPredictableEvents(&ent->client->ps);
}

/*
====================
ClientIntermissionThink
====================
*/

qboolean NPC_IsNotHavingEnoughForceSight(const gentity_t* self)
{
	if (self->client && (!(self->client->ps.fd.forcePowersActive & 1 << FP_SEE))) //sight is not on OR
	{//force sight 2+ gives perfect aim
		return qtrue;
	}
	if (self->client && (self->client->ps.fd.forcePowersActive & 1 << FP_SEE && self->client->ps.fd.forcePowerLevel[FP_SEE] < FORCE_LEVEL_2)) //sight is on but lower than 3
	{//force sight 2+ gives perfect aim
		return qtrue;
	}

	return qfalse;
}