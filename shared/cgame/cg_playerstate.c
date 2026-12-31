#include "cgame/cgi_names.h"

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

// cg_playerstate.c -- this file acts on changes in a new playerState_t
// With normal play, this will be done after local prediction, but when
// following another player or playing back a demo, it will be checked
// when the snapshot transitions like all the other entities

// this line must stay at top so the whole PCH thing works...

#include "cgame/cg_media.h"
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

// cg_playerstate.c -- this file acts on changes in a new playerState_t
// With normal play, this will be done after local prediction, but when
// following another player or playing back a demo, it will be checked
// when the snapshot transitions like all the other entities

#include "cgame/cg_local.h"
#endif

/*
==============
CG_CheckAmmo

If the ammo has gone low enough to generate the warning, play a sound
==============
*/
void CG_CheckAmmo(void)
{
	// Don't bother drawing the ammo warning when have no weapon selected
	if (cg.weaponSelect == WP_NONE)
	{
		return;
	}
#ifndef SP_GAME
	// nor for a weapon that needs no ammo, nor for one who only watches
	if (weaponData[cg.weaponSelect].ammoIndex == AMMO_NONE || cg.snap->ps.pm_flags & PMF_FOLLOW ||
		cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		cg.lowAmmoWarning = 0;
		return;
	}
#endif

	const int total = cg.snap->ps.ammo[weaponData[cg.weaponSelect].ammoIndex];

	if (total > weaponData[cg.weaponSelect].ammoLow) // Low on ammo?
	{
		cg.lowAmmoWarning = 0;
		return;
	}

	const int previous = cg.lowAmmoWarning;

	if (!total) // We're completely freak'in out!
	{
		cg.lowAmmoWarning = 2;
	}
	else // Got a little left
	{
		cg.lowAmmoWarning = 1;
	}

	// play a sound on transitions
	if (cg.lowAmmoWarning != previous)
	{
		cgi_S_StartLocalSound(cgs.media.noAmmoSound, CHAN_LOCAL_SOUND); //"sound/weapons/noammo.wav"
	}
}

/*
==============
CG_DamageFeedback
==============
*/
void CG_DamageFeedback(const int yaw_byte, const int pitch_byte, const int damage)
{
	float scale = 0.0f;

#ifndef SP_GAME
	// show the attacking player's head and name in corner
	cg.attackerTime = cg.time;
#endif

	//FIXME: Based on MOD, do different kinds of damage effects,
	//		for example, Borg damage could progressively tint screen green and raise FOV?

	// the lower on health you are, the greater the view kick will be
	const int health = cg.snap->ps.stats[STAT_HEALTH];
	if (health < 40)
	{
		scale = 1;
	}
	else
	{
		scale = 40.0 / health;
	}
	float kick = damage * scale;

	if (kick < 5)
		kick = 5;
	if (kick > 10)
		kick = 10;

	// if yaw and pitch are both 255, make the damage always centered (falling, etc)
	if (yaw_byte == 255 && pitch_byte == 255)
	{
		cg.damageX = 0;
		cg.damageY = 0;
		cg.v_dmg_roll = 0;
		cg.v_dmg_pitch = -kick;
	}
	else
	{
#ifdef SP_GAME
		vec3_t angles{};
#else
		vec3_t angles = { 0 };
#endif
		vec3_t dir = { 0 };
		// positional
		const float pitch = pitch_byte / 255.0 * 360;
		const float yaw = yaw_byte / 255.0 * 360;

		angles[PITCH] = pitch;
		angles[YAW] = yaw;
		angles[ROLL] = 0;

		AngleVectors(angles, dir, NULL, NULL);
		VectorSubtract(vec3_origin, dir, dir);

		float front = DotProduct(dir, cg.refdef.viewaxis[0]);
		const float left = DotProduct(dir, cg.refdef.viewaxis[1]);
		const float up = DotProduct(dir, cg.refdef.viewaxis[2]);

		dir[0] = front;
		dir[1] = left;
		dir[2] = 0;
		float dist = VectorLength(dir);
		if (dist < 0.1)
		{
			dist = 0.1f;
		}

		cg.v_dmg_roll = kick * left;

		cg.v_dmg_pitch = -kick * front;

		if (front <= 0.1)
		{
			front = 0.1f;
		}
		cg.damageX = -left / front;
		cg.damageY = up / dist;
	}

	// clamp the position
	if (cg.damageX > 1.0)
	{
		cg.damageX = 1.0;
	}
	if (cg.damageX < -1.0)
	{
		cg.damageX = -1.0;
	}

	if (cg.damageY > 1.0)
	{
		cg.damageY = 1.0;
	}
	if (cg.damageY < -1.0)
	{
		cg.damageY = -1.0;
	}

	// don't let the screen flashes vary as much
	if (kick > 10)
	{
		kick = 10;
	}
	cg.damageValue = kick;
	cg.v_dmg_time = cg.time + DAMAGE_TIME;
	cg.damageTime = cg.snap->serverTime;
}

/*
================
CG_Respawn

A respawn happened this snapshot
================
*/
void CG_Respawn(void)
{
	// no error decay on player movement
	cg.thisFrameTeleport = qtrue;

	// display weapons available
#ifdef SP_GAME
	SetWeaponSelectTime();

	// select the weapon the server says we are using
	if (cg.snap->ps.weapon)
		cg.weaponSelect = cg.snap->ps.weapon;
#else
	cg.weaponSelectTime = cg.time;

	// select the weapon the server says we are using
	cg.weaponSelect = cg.snap->ps.weapon;
#endif
}

/*
==============
CG_CheckPlayerstateEvents

==============
*/
#ifdef SP_GAME
void CG_CheckPlayerstateEvents(playerState_t* ps, playerState_t* ops)
{
	int event = 0;
	centity_t* cent = nullptr;
#else
static void CG_CheckPlayerstateEvents(const playerState_t * ps, const playerState_t * ops)
{
	centity_t* cent = NULL;

	if (ps->externalEvent && ps->externalEvent != ops->externalEvent)
	{
		cent = &cg_entities[ps->clientNum];
		cent->currentState.event = ps->externalEvent;
		cent->currentState.eventParm = CG_EventParmFromNet(ps->externalEvent, ps->externalEventParm);
		CG_EntityEvent(cent, cent->lerpOrigin);
	}

	cent = &cg_entities[ps->clientNum];
#endif
	// go through the predictable events buffer
	for (int i = ps->eventSequence - MAX_PS_EVENTS; i < ps->eventSequence; i++)
	{
#ifdef SP_GAME
		if (ps->events[i & MAX_PS_EVENTS - 1] != ops->events[i & MAX_PS_EVENTS - 1]
			|| i >= ops->eventSequence)
		{
#else
		// if we have a new predictable event
		if (i >= ops->eventSequence
			// or the server told us to play another event instead of a predicted event we already issued
			// or something the server told us changed our prediction causing a different event
			|| i > ops->eventSequence - MAX_PS_EVENTS && ps->events[i & MAX_PS_EVENTS - 1] != ops->events[i &
			MAX_PS_EVENTS - 1])
		{
#endif
			const int event = ps->events[i & MAX_PS_EVENTS - 1];

#ifdef SP_GAME
			cent = &cg_entities[ps->clientNum];
#endif
			cent->currentState.event = event;
			cent->currentState.eventParm = ps->eventParms[i & MAX_PS_EVENTS - 1];
			CG_EntityEvent(cent, cent->lerpOrigin);

#ifndef SP_GAME
			cg.predictableEvents[i & MAX_PREDICTED_EVENTS - 1] = event;

			cg.eventSequence++;
#endif
		}
		}
	}

#ifdef SP_GAME
/*
==================
CG_CheckLocalSounds
==================
*/
void CG_PainEvent(centity_t * cent, int health);
#else
int cgAnnouncerTime = 0; //to prevent announce sounds from playing on top of each other
#endif

/*
==================
CG_CheckLocalSounds
==================
*/
static void CG_CheckLocalSounds(const playerState_t * ps, const playerState_t * ops)
{
#ifndef SP_GAME
	// don't play the sounds if the player just changed teams
	if (ps->persistant[PERS_TEAM] != ops->persistant[PERS_TEAM])
	{
		return;
	}
#endif
	// hit changes
	if (ps->persistant[PERS_HITS] > ops->persistant[PERS_HITS])
	{
	}
	else if (ps->persistant[PERS_HITS] < ops->persistant[PERS_HITS])
	{
	}

	// health changes of more than -3 should make pain sounds
	if (ps->stats[STAT_HEALTH] < ops->stats[STAT_HEALTH] - 3)
	{
		if (ps->stats[STAT_HEALTH] > 0)
		{
#ifdef SP_GAME
			CG_PainEvent(&cg_entities[ps->clientNum], ps->stats[STAT_HEALTH]);
		}
	}

	if (cg_awardsounds.integer)
	{
#else
			CG_PainEvent(&cg_entities[cg.predictedPlayerState.clientNum], ps->stats[STAT_HEALTH]);
	}
}

	// if we are going into the intermission, don't start any voices
	if (cg.intermissionStarted || cg.snap && cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		return;
	}

	// award sounds only for this player's own awards: not while following (spectating) someone else (Jace 2026-11-05)
	if (cg_awardsounds.integer && ps->clientNum == cg.clientNum && !(ps->pm_flags & PMF_FOLLOW))
	{
#endif
		if (ps->persistant[PERS_EXCELLENT_COUNT] != ops->persistant[PERS_EXCELLENT_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.excellentSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.excellentSound);
#endif
		}
		if (ps->persistant[PERS_GAUNTLET_FRAG_COUNT] != ops->persistant[PERS_GAUNTLET_FRAG_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.humiliationSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.humiliationSound);
#endif
		}
		if (ps->persistant[PERS_IMPRESSIVE_COUNT] != ops->persistant[PERS_IMPRESSIVE_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.impressiveSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.impressiveSound);
#endif
		}
		if (ps->persistant[PERS_PLAYEREVENTS] != ops->persistant[PERS_PLAYEREVENTS])
		{
			if ((ps->persistant[PERS_PLAYEREVENTS] & PLAYEREVENT_DENIEDREWARD) != (ops->persistant[PERS_PLAYEREVENTS] &
				PLAYEREVENT_DENIEDREWARD))
			{
				cgi_S_StartLocalSound(cgs.media.deniedSound, CHAN_ANNOUNCER);
			}
			else if ((ps->persistant[PERS_PLAYEREVENTS] & PLAYEREVENT_GAUNTLETREWARD) != (ops->persistant[
				PERS_PLAYEREVENTS] & PLAYEREVENT_GAUNTLETREWARD))
			{
				cgi_S_StartLocalSound(cgs.media.humiliationSound, CHAN_ANNOUNCER);
			}
#ifndef SP_GAME
		}
	}

	// timelimit warnings
	if (cgs.timelimit > 0 && cgs.gametype != GT_SINGLE_PLAYER && cgAnnouncerTime < cg.time) // no time limit in the missions
	{
		const int msec = cg.time - cgs.levelStartTime;
		if (!(cg.timelimitWarnings & 4) && msec > (cgs.timelimit * 60 + 2) * 1000)
		{
			cg.timelimitWarnings |= 1 | 2 | 4;
		}
		else if (!(cg.timelimitWarnings & 2) && msec > (cgs.timelimit - 1) * 60 * 1000)
		{
			cg.timelimitWarnings |= 1 | 2;
			trap->S_StartLocalSound(cgs.media.oneMinuteSound, CHAN_ANNOUNCER);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.timelimit > 5 && !(cg.timelimitWarnings & 1) && msec > (cgs.timelimit - 5) * 60 * 1000)
		{
			cg.timelimitWarnings |= 1;
			trap->S_StartLocalSound(cgs.media.fiveMinuteSound, CHAN_ANNOUNCER);
			cgAnnouncerTime = cg.time + 3000;
		}
	}

	// fraglimit warnings
	if (cgs.fraglimit > 0 && cgs.gametype < GT_CTF
		&& cgs.gametype != GT_DUEL
		&& cgs.gametype != GT_POWERDUEL
		&& cgs.gametype != GT_SIEGE
		&& cgs.gametype != GT_SINGLE_PLAYER
		&& cgAnnouncerTime < cg.time)
	{
		int highScore = cgs.scores1;
		if (cgs.gametype == GT_TEAM && cgs.scores2 > highScore)
			highScore = cgs.scores2;

		if (!(cg.fraglimitWarnings & 4) && highScore == cgs.fraglimit - 1)
		{
			cg.fraglimitWarnings |= 1 | 2 | 4;
			CG_AddBufferedSound(cgs.media.oneFragSound);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.fraglimit > 2 && !(cg.fraglimitWarnings & 2) && highScore == cgs.fraglimit - 2)
		{
			cg.fraglimitWarnings |= 1 | 2;
			CG_AddBufferedSound(cgs.media.twoFragSound);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.fraglimit > 3 && !(cg.fraglimitWarnings & 1) && highScore == cgs.fraglimit - 3)
		{
			cg.fraglimitWarnings |= 1;
			CG_AddBufferedSound(cgs.media.threeFragSound);
			cgAnnouncerTime = cg.time + 3000;
#endif
		}
	}
}

/*
===============
CG_TransitionPlayerState

===============
*/
#ifdef SP_GAME
void CG_TransitionPlayerState(playerState_t * ps, playerState_t * ops)
{
	// teleporting
	if ((ps->eFlags ^ ops->eFlags) & EF_TELEPORT_BIT)
	{
		cg.thisFrameTeleport = qtrue;
	}
	else
	{
		cg.thisFrameTeleport = qfalse;
	}
#else
void CG_TransitionPlayerState(const playerState_t * ps, playerState_t * ops)
{
#endif

	// check for changing follow mode
	if (ps->clientNum != ops->clientNum)
	{
		cg.thisFrameTeleport = qtrue;
		// make sure we don't get any unwanted transition effects
		*ops = *ps;
	}

	// damage events (player is getting wounded)
	if (ps->damageEvent != ops->damageEvent && ps->damageCount)
	{
		CG_DamageFeedback(ps->damageYaw, ps->damagePitch, ps->damageCount);
	}

	// respawning
	if (ps->persistant[PERS_SPAWN_COUNT] != ops->persistant[PERS_SPAWN_COUNT])
	{
		CG_Respawn();
#ifndef SP_GAME
	}

	if (cg.mapRestart)
	{
		CG_Respawn();
		cg.mapRestart = qfalse;
	}

	if (cg.snap->ps.pm_type != PM_INTERMISSION
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR)
	{
		CG_CheckLocalSounds(ps, ops);
	}

	// SP cg_gunAutoFirst (bg_pmove.cpp PM_SetWeaponModel): switching to a gun goes to first person, to the saber back to
	// third person. Only for my own player, not on a vehicle (DH 2026-11-11)
	if (cg_gunAutoFirst.integer && ps->weapon != ops->weapon && ps->clientNum == cg.clientNum &&
		!ps->m_iVehicleNum && ps->persistant[PERS_TEAM] != TEAM_SPECTATOR && ps->pm_type != PM_INTERMISSION)
	{
		if (ps->weapon == WP_SABER)
		{
			trap->Cvar_Set("cg_thirdPerson", "1");
		}
		else if (ps->weapon != WP_NONE)
		{
			trap->Cvar_Set("cg_thirdPerson", "0");
		}
#endif
	}

	// check for going low on ammo
	CG_CheckAmmo();

	// run events
	CG_CheckPlayerstateEvents(ps, ops);

	// smooth the ducking viewheight change
	if (ps->viewheight != ops->viewheight)
	{
#ifdef SP_GAME
		if (!cg.nextFrameTeleport)
		{
#endif
			//when we crouch/uncrouch in mid-air, our viewhieght doesn't actually change in
			//absolute world coordinates, just locally.
			cg.duckChange = ps->viewheight - ops->viewheight;
			cg.duckTime = cg.time;
#ifdef SP_GAME
		}
#endif
	}
}