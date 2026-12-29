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
#ifdef SP_GAME
#include "game/g_local.h"
#include "game/g_things.h"
#include "game/b_local.h"
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/w_local.h"

//---------------------------------------------------------
static void WP_DisruptorMainFire(gentity_t* ent)
//---------------------------------------------------------
{
	int damage = weaponData[WP_DISRUPTOR].damage;
	qboolean render_impact = qtrue;
	vec3_t start = {}, end = {}, spot = {};
	trace_t tr;
	gentity_t* traceEnt = nullptr;
	const float shot_range = 8192;

	if (ent->NPC)
	{
		switch (g_spskill->integer)
		{
		case 0:
			damage = DISRUPTOR_NPC_MAIN_DAMAGE_EASY;
			break;
		case 1:
			damage = DISRUPTOR_NPC_MAIN_DAMAGE_MEDIUM;
			break;
		case 2:
		default:
			damage = DISRUPTOR_NPC_MAIN_DAMAGE_HARD;
			break;
		}
	}

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	WP_MissileTargetHint(ent, start, forward_vec);
	VectorMA(start, shot_range, forward_vec, end);

	int ignore = ent->s.number;
	int traces = 0;
	while (traces < 10)
	{
		//need to loop this in case we hit a Jedi who dodges the shot
		gi.trace(&tr, start, nullptr, nullptr, end, ignore, MASK_SHOT, G2_RETURNONHIT, 0);

		traceEnt = &g_entities[tr.entityNum];

		if (traceEnt)
		{
			if (traceEnt->s.number < MAX_CLIENTS || G_ControlledByPlayer(traceEnt))
			{
#else
#include "game/shr_names.h"
#include "game/g_local.h"
#include "game/g_things.h"
#include "ghoul2/G2.h" // BONE_ANGLES_POSTMULT (the emplaced gun chair's swivel, 2026-11-18)
#include "game/b_local.h" // AI clips and reloads (2026-11-02): combat points, NPC globals
#include "botlib/be_aas.h"
#include "qcommon/q_shared.h"
#include "game/bg_weapons.h"
#include "game/bg_public.h"
#include "game/surfaceflags.h"
#include <assert.h>
#include "game/weapons.h"
#define SPW_DISRUPTOR_ALT_DAMAGE	12		// per charge step (1..10, one every 150 ms), plus half of the main damage
#define DISRUPTOR_MAIN_DAMAGE_SIEGE		50
extern vec3_t forward, vright, up;
static int DetermineDisruptorCharge(const gentity_t* ent);
static qboolean G_CanDisruptify(const gentity_t* ent);

//---------------------------------------------------------
static void WP_DisruptorMainFire(gentity_t* ent)
//---------------------------------------------------------
{
	int damage = DISRUPTOR_MAIN_DAMAGE;
	qboolean render_impact = qtrue;
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr;
	gentity_t* traceEnt = NULL;
	const float shot_range = 8192;

	const vec3_t shot_maxs = { DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE };
	const vec3_t shot_mins = { -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE };

	// SAFETY: prevent NULL client dereference
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_DisruptorMainFire: ent or ent->client is NULL\n");
		return;
	}

	if (level.gametype == GT_SIEGE)
	{
		damage = DISRUPTOR_MAIN_DAMAGE_SIEGE;
	}
	else if (WP_MissionNPCShot(ent) && ent->NPC)
	{// Missions: SP's NPC damage (wp_disruptor.cpp: any NPC)
		damage = WP_SPSkillDamage(DISRUPTOR_NPC_MAIN_DAMAGE_EASY, DISRUPTOR_NPC_MAIN_DAMAGE_MEDIUM,
			DISRUPTOR_NPC_MAIN_DAMAGE_HARD);
	}
	else if (WP_MissionPlayerShot(ent))
	{
		damage = SPW_DISRUPTOR_DAMAGE;
	}

	memset(&tr, 0, sizeof(tr));

	VectorCopy(ent->client->ps.origin, start);
	start[2] += ent->client->ps.viewheight; // by eyes

	// and along the eyes' aim, at what the crosshair is on (the cgame's disruptor crosshair is from the eyes too):
	// forward may be turned from the gun to that point (G_AimFromMuzzle), and from the eyes it passed above it
	// (DH 2026-12-12)
	vec3_t dir = { 0 };
	AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
	// a player's (2026-12-21, g_aimConverge): along the ray through the middle of his screen, from his camera, as SP
	G_PlayerAimRay(ent, start, dir);
	VectorMA(start, shot_range, dir, end);

	int ignore = ent->s.number;
	int traces = 0;

	while (traces < 10)
	{
		// need to loop this in case we hit a Jedi who dodges the shot
		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
				g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse, 0, 0);
		}

		traceEnt = &g_entities[tr.entityNum];

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			// g2 collision checks
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				// tr.surfaceFlags contains the surface index on the ghoul2 model
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
				traceEnt->client->g2LastSurfaceModel = G2MODEL_PLAYER;
			}

			if (traceEnt->ghoul2)
			{
				// clear surface flags after using them
				tr.surfaceFlags = 0;
			}
		}

		if (traceEnt && traceEnt->client &&
			traceEnt->client->ps.duelInProgress &&
			traceEnt->client->ps.duelIndex != ent->s.number)
		{
			ignore = tr.entityNum;
			VectorCopy(tr.endpos, start);
			traces++;
			continue;
		}

		// BLOCK / DODGE logic only valid for client entities
		if (traceEnt && traceEnt->client)
		{
#endif
			// SP's beam rule (WP_SaberMustDisruptorBlock) and pose (_MD), wp_disruptor.cpp - 2026-12-14
				if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) && !
					WP_DoingForcedAnimationForForcePowers(traceEnt))
				{
				// players can block or dodge disruptor shots
					G_MissileReflectEffect(traceEnt, tr.plane.normal);
#ifdef SP_GAME
					WP_ForcePowerDrain(traceEnt, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
					//force player into a projective block move.
					WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);

					VectorCopy(tr.endpos, start);
					ignore = tr.entityNum;
					traces++;
					continue;
				}
				if (jedi_disruptor_dodge_evasion(traceEnt, ent, &tr, HL_NONE))
				{
					//act like we didn't even hit him
					VectorCopy(tr.endpos, start);
					ignore = tr.entityNum;
					traces++;
					continue;
				}
			}
			else
			{
				if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) && !
					WP_DoingForcedAnimationForForcePowers(traceEnt))
				{
					G_MissileReflectEffect(traceEnt, tr.plane.normal);
					WP_ForcePowerDrain(traceEnt, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
					//force player into a projective block move.
					WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);

					VectorCopy(tr.endpos, start);
					ignore = tr.entityNum;
					traces++;
					continue;
				}
				if (jedi_npc_disruptor_dodge_evasion(traceEnt, ent, &tr, HL_NONE))
				{
					//act like we didn't even hit him
					VectorCopy(tr.endpos, start);
					ignore = tr.entityNum;
					traces++;
					continue;
				}
			}
#else
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					WP_SaberBlockCost(traceEnt, ent, tr.endpos));

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be blocking now\n");
				}

				WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				traces++;
				continue;
			}

			if (wp_player_must_dodge(traceEnt, ent) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can dodge disruptor shots
				if (traceEnt->r.svFlags & SVF_BOT)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
				}
				else
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be dodging now\n");
				}

				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				traces++;
				continue;
			}
		}

		if (traceEnt->flags & FL_SHIELDED)
		{
			// stopped cold
			return;
#endif
		}
		//a Jedi is not dodging this shot
		break;
	}

	if (tr.surfaceFlags & SURF_NOIMPACT)
	{
		render_impact = qfalse;
	}
#ifndef SP_GAME
	AddBeamSightEvents(ent, muzzle, tr.endpos); // (as SP, below)
#endif

	// always render a shot beam, doing this the old way because I don't much feel like overriding the effect.
	gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_MAIN_SHOT);
#ifdef SP_GAME
	tent->svFlags |= SVF_BROADCAST;
	VectorCopy(muzzle, tent->s.origin2);

	if (render_impact)
	{
		G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward_vec, static_cast<float>(damage)); // (a thing of the physics world is knocked)
		if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			// Create a simple impact type mark that doesn't last long in the world
			G_PlayEffect(G_EffectIndex("disruptor/flesh_impact"), tr.endpos, tr.plane.normal);

			if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
			{
				ent->client->ps.persistant[PERS_ACCURACY_HITS]++;
			}

			const int hit_loc = G_GetHitLocFromTrace(&tr, MOD_DISRUPTOR);
#else
	VectorCopy(muzzle, tent->s.origin2);
	tent->s.eventParm = ent->s.number;

	traceEnt = &g_entities[tr.entityNum];

	if (render_impact)
	{
		G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward, (float)damage); // (a thing of the physics world is knocked)
		if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
			{
				ent->client->accuracy_hits++;
			}
#endif
			if (traceEnt && traceEnt->client && traceEnt->client->NPC_class == CLASS_GALAKMECH)
			{
#ifdef SP_GAME
				//hehe
				G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, 3, DAMAGE_DEATH_KNOCKBACK, MOD_DISRUPTOR, hit_loc);
			}
			else
			{
				G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, damage, DAMAGE_DEATH_KNOCKBACK, MOD_DISRUPTOR,
					hit_loc);
			}
		}
		else
		{
			G_PlayEffect(G_EffectIndex("disruptor/wall_impact"), tr.endpos, tr.plane.normal);
		}
	}

	const float shotDist = shot_range * tr.fraction;

	for (float dist = 0; dist < shotDist; dist += 64)
	{
		//FIXME: on a really long shot, this could make a LOT of alerts in one frame...
		VectorMA(start, dist, forward_vec, spot);
		AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
	}
	VectorMA(start, shotDist - 4, forward_vec, spot);
	AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
}
//---------------------------------------------------------
static void WP_DisruptorAltFire(gentity_t* ent)
//---------------------------------------------------------
{
	int damage = weaponData[WP_DISRUPTOR].altDamage, traces = DISRUPTOR_ALT_TRACES;
	qboolean render_impact = qtrue;
	vec3_t start = {};
	vec3_t muzzle2 = {}, spot = {}, dir = {};
	trace_t tr;
	gentity_t* tent = nullptr;
	qboolean hit_dodged = qfalse, full_charge = qfalse;

	VectorCopy(muzzle, muzzle2); // making a backup copy

	// The trace start will originate at the eye so we can ensure that it hits the crosshair.
	if (ent->NPC)
	{
		switch (g_spskill->integer)
		{
		case 0:
			damage = DISRUPTOR_NPC_ALT_DAMAGE_EASY;
			break;
		case 1:
			damage = DISRUPTOR_NPC_ALT_DAMAGE_MEDIUM;
			break;
		case 2:
		default:
			damage = DISRUPTOR_NPC_ALT_DAMAGE_HARD;
			break;
		}
		VectorCopy(muzzle, start);

		full_charge = qtrue;
	}
	else
	{
		// g_aimConverge: the sniper shot follows the middle of the screen like every other gun. (eyeAngles is the head
		// bolt's facing in third person / with true guns - a head turned in a clip sent the shot elsewhere; DH 2026-12-01)
		if (!WP_PlayerAimRay(ent, start, forward_vec))
		{
			VectorCopy(ent->client->renderInfo.eyePoint, start);
			AngleVectors(ent->client->renderInfo.eyeAngles, forward_vec, nullptr, nullptr);
		}

		// don't let NPC's do charging
		int count = (level.time - ent->client->ps.weaponChargeTime - 50) / DISRUPTOR_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count >= 10)
		{
			count = 10;
			full_charge = qtrue;
		}

		// more powerful charges go through more things
		if (count < 3)
		{
			traces = 1;
		}
		else if (count < 6)
		{
			traces = 2;
		}
		//else do full traces

		damage = damage * count + weaponData[WP_DISRUPTOR].damage * 0.5f; // give a boost to low charge shots
#else
				// special case
				G_Damage(traceEnt, ent, ent, forward, tr.endpos, 3,
					DAMAGE_DEATH_KNOCKBACK, MOD_DISRUPTOR);
			}
			else
			{
				G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
					DAMAGE_NORMAL, MOD_DISRUPTOR);
			}

			tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
			tent->s.eventParm = DirToByte(tr.plane.normal);
			if (traceEnt->client)
			{
				tent->s.weapon = 1;
			}
		}
		else
		{
			// miss impact
			tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_MISS);
			tent->s.eventParm = DirToByte(tr.plane.normal);
			tent->s.weapon = 1;
		}
	}
}

//---------------------------------------------------------
static void WP_DisruptorAltFire(gentity_t* ent)
//---------------------------------------------------------
{
	qboolean render_impact = qtrue;
	vec3_t start = { 0 };
	vec3_t dir = { 0 };
	vec3_t muzzle2 = { 0 };
	trace_t tr;
	int traces = DISRUPTOR_ALT_TRACES;
	qboolean full_charge = qfalse;

	const vec3_t shot_maxs = { DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE };
	const vec3_t shot_mins = { -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE };

	int damage = DISRUPTOR_ALT_DAMAGE - 30;

	// backup muzzle for beam rendering
	VectorCopy(muzzle, muzzle2);

	// choose start from client eyes or entity origin
	if (ent->client)
	{
		VectorCopy(ent->client->ps.origin, start);
		start[2] += ent->client->ps.viewheight; // by eyes
		// and along the eyes' aim, as SP's alt shot (it starts at the eyes so it hits the crosshair): forward may be
		// turned from the gun (G_AimFromMuzzle), and from the eyes it passed above the crosshair (DH 2026-12-12)
		AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
		// a player's (2026-12-21, g_aimConverge): along the ray through the middle of his screen, as SP
		G_PlayerAimRay(ent, start, dir);
	}
	else
	{
		VectorCopy(ent->r.currentOrigin, start);
		start[2] += 24.0f;
		VectorCopy(forward, dir);
	}

	// moved into DetermineDisruptorCharge so we can use it for dodge cost calcs
	const int count = DetermineDisruptorCharge(ent);

	if (count >= DISRUPTOR_MAX_CHARGE)
	{
		full_charge = qtrue;
	}

	// more powerful charges go through more things
	if (count < 10)
	{
		traces = 1;
	}
	else if (count < 20)
	{
		traces = 2;
	}

	ent->genericValue6 = count;

	damage += count;

	if (WP_MissionPlayerShot(ent))
	{
		// SP (wp_disruptor.cpp): a charge step every 150 ms after the first 50, 1 to 10 of them; the step damage each
		// plus half of the main shot's - 19 uncharged, 127 at the full charge after 1.5 s (MP: 870 and up). Through one
		// target below 3 steps, two below 6, else three
		int steps = (level.time - ent->client->ps.weaponChargeTime - 50) / 150;
		if (steps < 1)
		{
			steps = 1;
		}
		else if (steps > 10)
		{
			steps = 10;
		}
		damage = SPW_DISRUPTOR_ALT_DAMAGE * steps + SPW_DISRUPTOR_DAMAGE / 2;
		traces = steps < 3 ? 1 : steps < 6 ? 2 : DISRUPTOR_ALT_TRACES;
	}

	if (WP_MissionNPCShot(ent) && ent->NPC)
	{// Missions: SP doesn't let NPCs charge (wp_disruptor.cpp) - the NPC damage of the difficulty, through as much as
		// a full charge goes, a full charge (was this weapon's player shot, 870 and up)
		damage = WP_SPSkillDamage(DISRUPTOR_NPC_ALT_DAMAGE_EASY, DISRUPTOR_NPC_ALT_DAMAGE_MEDIUM,
			DISRUPTOR_NPC_ALT_DAMAGE_HARD);
		traces = DISRUPTOR_ALT_TRACES;
		full_charge = qtrue;
#endif
	}

	int skip = ent->s.number;

	for (int i = 0; i < traces; i++)
	{
		const float shot_range = 8192;
		vec3_t end = { 0 };
#ifdef SP_GAME
		VectorMA(start, shot_range, forward_vec, end);

		//NOTE: if you want to be able to hit guys in emplaced guns, use "G2_COLLIDE, 10" instead of "G2_RETURNONHIT, 0"
		//alternately, if you end up hitting an emplaced_gun that has a sitter, just redo this one trace with the "G2_COLLIDE, 10" to see if we it the sitter
		gi.trace(&tr, start, nullptr, nullptr, end, skip, MASK_SHOT, G2_COLLIDE, 10); //G2_RETURNONHIT, 0 );

		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			render_impact = qfalse;
		}

		if (tr.entityNum == ent->s.number)
		{
			// should never happen, but basically we don't want to consider a hit to ourselves?
			// Get ready for an attempt to trace through another person
			VectorCopy(tr.endpos, muzzle2);
			VectorCopy(tr.endpos, start);
			skip = tr.entityNum;
#ifdef _DEBUG
			gi.Printf("BAD! Disruptor gun shot somehow traced back and hit the owner!\n");
#endif
			continue;
		}

		if (tr.fraction >= 1.0f)
		{
			// draw the beam but don't do anything else
			break;
		}

		gentity_t* traceEnt = &g_entities[tr.entityNum];
#else
		VectorMA(start, shot_range, dir, end);

		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
				g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse, 0, 0);
		}

		gentity_t* traceEnt = &g_entities[tr.entityNum];

		// safety: traceEnt is always a valid array element, but keep defensive
		if (traceEnt == NULL)
		{
			Com_Printf(S_COLOR_YELLOW "WP_DisruptorAltFire: traceEnt is NULL\n");
			break;
		}

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			// g2 collision checks
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				// tr.surfaceFlags contains the surface index on the ghoul2 model we collided with
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
				traceEnt->client->g2LastSurfaceModel = G2MODEL_PLAYER;
			}

			if (traceEnt->ghoul2)
			{
				// clear surface flags after using them
				tr.surfaceFlags = 0;
			}
		}

		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			render_impact = qfalse;
		}

		if (traceEnt && traceEnt->client &&
			traceEnt->client->ps.duelInProgress &&
			traceEnt->client->ps.duelIndex != ent->s.number)
		{
			skip = tr.entityNum;
			VectorCopy(tr.endpos, start);
			continue;
		}
#endif

		if (traceEnt)
		{
			// SP's beam rule (WP_SaberMustDisruptorBlock) and pose (_MD), wp_disruptor.cpp - 2026-12-14
			if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) && !
				WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can block disruptor shots
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
#ifdef SP_GAME
				WP_ForcePowerDrain(traceEnt, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
				//force player into a projective block move.
				hit_dodged = WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);
			}
			else
			{
				if (traceEnt->s.number < MAX_CLIENTS || G_ControlledByPlayer(traceEnt))
				{
					hit_dodged = jedi_disruptor_dodge_evasion(traceEnt, ent, &tr, HL_NONE);
				}
				else
				{
					hit_dodged = jedi_npc_disruptor_dodge_evasion(traceEnt, ent, &tr, HL_NONE);
				}
				//acts like we didn't even hit him
			}
		}
		if (!hit_dodged)
		{
			if (render_impact)
			{
				G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward_vec, static_cast<float>(damage)); // (a thing of the physics world is knocked)
				if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage
					|| !Q_stricmp(traceEnt->classname, "misc_model_breakable")
					|| traceEnt->s.eType == ET_MOVER)
				{
					// Create a simple impact type mark that doesn't last long in the world
					G_PlayEffect(G_EffectIndex("disruptor/alt_hit"), tr.endpos, tr.plane.normal);

					if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
					{
						//NOTE: hitting multiple ents can still get you over 100% accuracy
						ent->client->ps.persistant[PERS_ACCURACY_HITS]++;
					}

					const int hit_loc = G_GetHitLocFromTrace(&tr, MOD_DISRUPTOR);
					if (traceEnt && traceEnt->client && traceEnt->client->NPC_class == CLASS_GALAKMECH)
					{
						//hehe
						G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, 10,
							DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
							full_charge ? MOD_SNIPER : MOD_DISRUPTOR, hit_loc);
						break;
					}
					G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, damage,
						DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
						full_charge ? MOD_SNIPER : MOD_DISRUPTOR, hit_loc);
					if (traceEnt->s.eType == ET_MOVER)
					{
						//stop the traces on any mover
						break;
					}
				}
				else
				{
					// we only make this mark on things that can't break or move
					tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_MISS);
					tent->svFlags |= SVF_BROADCAST;
					VectorCopy(tr.plane.normal, tent->pos1);
					break;
					// hit solid, but doesn't take damage, so stop the shot...we _could_ allow it to shoot through walls, might be cool?
				}
			}
			else // not rendering impact, must be a skybox or other similar thing?
			{
				break; // don't try anymore traces
			}
		}
		// Get ready for an attempt to trace through another person
		VectorCopy(tr.endpos, muzzle2);
		VectorCopy(tr.endpos, start);
		skip = tr.entityNum;
		hit_dodged = qfalse;
	}
	//just draw one solid beam all the way to the end...
	tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_MAIN_SHOT);
	tent->svFlags |= SVF_BROADCAST;
	tent->alt_fire = full_charge; // mark us so we can alter the effect
	VectorCopy(muzzle, tent->s.origin2);

	// now go along the trail and make sight events
	VectorSubtract(tr.endpos, muzzle, dir);

	const float shot_dist = VectorNormalize(dir);

	//FIXME: if shoot *really* close to someone, the alert could be way out of their FOV
	for (float dist = 0; dist < shot_dist; dist += 64)
	{
		//FIXME: on a really long shot, this could make a LOT of alerts in one frame...
		VectorMA(muzzle, dist, dir, spot);
		AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
	}
	//FIXME: spawn a temp ent that continuously spawns sight alerts here?  And 1 sound alert to draw their attention?
	VectorMA(start, shot_dist - 4, forward_vec, spot);
	AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
}
#else
				if (traceEnt->client)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
						WP_SaberBlockCost(traceEnt, ent, tr.endpos));
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be blocking now\n");
				}

				WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);

				skip = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
			}

			if (wp_player_must_dodge(traceEnt, ent) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can dodge disruptor shots
				if (traceEnt->client)
				{
					if (traceEnt->r.svFlags & SVF_BOT)
					{
						WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
					}
					else
					{
						WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
					}
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be dodging now\n");
				}

				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				skip = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
			}
		}

		// always render a shot beam
		gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_SHOT);
		VectorCopy(muzzle, tent->s.origin2);
		tent->s.shouldtarget = full_charge;
		tent->s.eventParm = ent->s.number;

		// If the beam hits a skybox, etc. it would look foolish to add impact effects
		if (render_impact)
		{
			if (traceEnt->takedamage && traceEnt->client)
			{
				tent->s.otherEntityNum = traceEnt->s.number;

				// simple impact mark
				tent = G_TempEntity(tr.endpos, EV_MISSILE_MISS);
				tent->s.eventParm = DirToByte(tr.plane.normal);
				tent->s.eFlags |= EF_ALT_FIRING;

				// SAFETY: ensure client before LogAccuracyHit (fixes C6011)
				if (traceEnt->client != NULL && LogAccuracyHit(traceEnt, ent))
				{
					if (ent->client)
					{
						ent->client->accuracy_hits++;
					}
				}
			}
			else
			{
				G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward, (float)damage); // (a thing of the physics world is knocked)
				if (traceEnt->r.svFlags & SVF_GLASS_BRUSH ||
					traceEnt->takedamage ||
					traceEnt->s.eType == ET_MOVER)
				{
					if (traceEnt->takedamage)
					{
						G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
							DAMAGE_NO_KNOCKBACK, MOD_DISRUPTOR_SNIPER);

						tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
						tent->s.eventParm = DirToByte(tr.plane.normal);
					}
				}
				else
				{
					// no marks on things that could break
					tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_MISS);
					tent->s.eventParm = DirToByte(tr.plane.normal);
				}
				break; // and don't try any more traces
			}

			if (traceEnt->flags & FL_SHIELDED)
			{
				// stops us cold
				break;
			}

			if (traceEnt->takedamage)
			{
				vec3_t pre_ang = { 0 };
				const int pre_health = traceEnt->health;
				int pre_legs = 0;
				int pre_torso = 0;

				if (traceEnt->client)
				{
					pre_legs = traceEnt->client->ps.legsAnim;
					pre_torso = traceEnt->client->ps.torsoAnim;
					VectorCopy(traceEnt->client->ps.viewangles, pre_ang);
				}

				if (full_charge && G_CanDisruptify(traceEnt))
				{
					g_disintegratingHit = traceEnt->s.number; // (a mission doesn't put him down: below he is gone)
				}
				G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
					DAMAGE_NO_KNOCKBACK, MOD_DISRUPTOR_SNIPER);
				g_disintegratingHit = ENTITYNUM_NONE;

				// SAFETY: ensure client before disintegration logic (fixes C6011)
				if (traceEnt->client != NULL &&
					pre_health > 0 &&
					traceEnt->health <= 0 &&
					full_charge &&
					G_CanDisruptify(traceEnt))
				{
					// killed by fully charged sniper shot: disintegrate
					VectorCopy(pre_ang, traceEnt->client->ps.viewangles);

					traceEnt->client->ps.eFlags |= EF_DISINTEGRATION;
					VectorCopy(tr.endpos, traceEnt->client->ps.lastHitLoc);

					traceEnt->client->ps.legsAnim = pre_legs;
					traceEnt->client->ps.torsoAnim = pre_torso;

					traceEnt->r.contents = 0;

					VectorClear(traceEnt->client->ps.velocity);
				}

				tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
				tent->s.eventParm = DirToByte(tr.plane.normal);
				if (traceEnt->client)
				{
					tent->s.weapon = 1;
				}
			}
		}
		else
		{
			// not rendering impact, must be skybox or similar
			break; // don't try anymore traces
		}

		// Get ready for an attempt to trace through another person
		VectorCopy(tr.endpos, muzzle);
		VectorCopy(tr.endpos, start);
		skip = tr.entityNum;
	}

	// now go along the trail and make sight events (as SP, 2026-12-24)
	AddBeamSightEvents(ent, muzzle2, tr.endpos);
}
#endif

//---------------------------------------------------------
void WP_FireDisruptor(gentity_t* ent, qboolean alt_fire)
//---------------------------------------------------------
{
#ifndef SP_GAME
	if (!ent || !ent->client || ent->client->ps.zoomMode != 1
		&& (!WP_MissionPlayerShot(ent) || ent->r.svFlags & SVF_BOT)) // (as SP: he put the scope down, the charged shot goes off)
	{
		//do not ever let it do the alt fire when not zoomed
		alt_fire = qfalse;
	}

	if (ent && ent->s.eType == ET_NPC && !ent->client)
	{
		//special case for animents
		WP_DisruptorAltFire(ent);
		return;
	}
#endif
	if (alt_fire)
	{
		WP_DisruptorAltFire(ent);
	}
	else
	{
		WP_DisruptorMainFire(ent);
	}

#ifdef SP_GAME
	G_PlayEffect(G_EffectIndex("disruptor/line_cap"), muzzle, forward_vec);
#endif
}

#ifndef SP_GAME
static int DetermineDisruptorCharge(const gentity_t* ent)
{
	//returns the current charge level of the disruptor.
	//WARNING: This function doesn't check ent to see if it is using a disruptor or if it is in alt-fire mode.
	int count = 0;
	const int max_count = DISRUPTOR_MAX_CHARGE;
	if (ent->client)
	{
		count = (level.time - ent->client->ps.weaponChargeTime) / DISRUPTOR_CHARGE_UNIT;
	}
	else
	{
		count = 100 / DISRUPTOR_CHARGE_UNIT;
	}

	count *= 2;

	if (count < 1)
	{
		count = 1;
	}
	else if (count >= max_count)
	{
		count = max_count;
	}

	return count;
}

static qboolean G_CanDisruptify(const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || ent->s.eType != ET_NPC ||
		ent->s.NPC_class != CLASS_VEHICLE || !ent->m_pVehicle)
	{
		//not vehicle
		return qtrue;
	}

	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
	{
		//animal is only type that can be disintegrated
		return qtrue;
	}

	//don't do it to any other veh
	return qfalse;
}
#endif
