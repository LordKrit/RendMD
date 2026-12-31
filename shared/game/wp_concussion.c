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
#include "game/g_things.h"
#ifdef SP_GAME
#include "game/b_local.h"
#include "game/g_functions.h"
#include "game/wp_saber.h"
#include "game/w_local.h"
#include "cgame/cg_local.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_platform.h>

static void WP_FireConcussionAlt(gentity_t* ent)
{
	//a rail-gun-like beam
	int damage = weaponData[WP_CONCUSSION].altDamage;
	constexpr int traces = DISRUPTOR_ALT_TRACES;
	qboolean render_impact = qtrue;
	vec3_t start = {};
	vec3_t muzzle2 = {}, spot = {}, dir = {};
	trace_t tr;
	gentity_t* tent = nullptr;
	qboolean hit_dodged = qfalse;

	if (ent->s.number >= MAX_CLIENTS)
	{
		vec3_t angles = {};
		vectoangles(forward_vec, angles);
		angles[PITCH] += Q_flrand(-1.0f, 1.0f) * (CONC_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f); //was 0.5f
		angles[YAW] += Q_flrand(-1.0f, 1.0f) * (CONC_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f); //was 0.5f
		AngleVectors(angles, forward_vec, vright_vec, up);
	}

	//Shove us backwards for half a second
	VectorMA(ent->client->ps.velocity, -200, forward_vec, ent->client->ps.velocity);
	ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FIFTEEN)
	{
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	else
	{
		NPC_SetAnim(ent, SETANIM_LEGS, BOTH_H1_S1_T_, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
#include "ghoul2/G2.h" // BONE_ANGLES_POSTMULT (the emplaced gun chair's swivel, 2026-11-18)
#include "game/b_local.h" // AI clips and reloads (2026-11-02): combat points, NPC globals
#include "botlib/be_aas.h"
#include "qcommon/q_shared.h"
#include "game/bg_weapons.h"
#include "game/bg_public.h"
#include "game/surfaceflags.h"
#include <assert.h>
#include "game/weapons.h"
extern void WP_ConcussionNPCAim(const gentity_t * ent);
extern vec3_t forward, vright, up;

void WP_FireConcussionAlt(gentity_t * ent)
{
	//a rail-gun-like beam
	const int traces = DISRUPTOR_ALT_TRACES;
	qboolean render_impact = qtrue;
	vec3_t start = { 0 };
	vec3_t dir = { 0 };
	trace_t tr;
	qboolean hit_dodged = qfalse;
	vec3_t shot_mins = { 0 }, shot_maxs = { 0 };

	WP_ConcussionNPCAim(ent);

	//Shove us backwards for half a second
	VectorMA(ent->client->ps.velocity, -200, forward, ent->client->ps.velocity);
	ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

	if (ent->client->ps.BlasterAttackChainCount > WP_SPW(ent, BLASTERMISHAPLEVEL_HALF, BLASTERMISHAPLEVEL_FULL))
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	else
	{
		G_SetAnim(ent, NULL, SETANIM_LEGS, WP_SPA(ent, BOTH_H1_S1_TR, BOTH_H1_S1_T_), SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
	}

	if (ent->client->ps.pm_flags & PMF_DUCKED)
	{
		//hunkered down
		ent->client->ps.pm_time = 100;
	}
	else
	{
		ent->client->ps.pm_time = 250;
	}

#ifdef SP_GAME
	ent->client->ps.pm_flags |= PMF_TIME_KNOCKBACK | PMF_TIME_NOFRICTION;
	//FIXME: only if on ground?  So no "rocket jump"?  Or: (see next FIXME)
	//FIXME: instead, set a forced ucmd backmove instead of this sliding

	VectorCopy(muzzle, muzzle2); // making a backup copy

	// The trace start will originate at the eye so we can ensure that it hits the crosshair.
	if (ent->NPC)
	{
		switch (g_spskill->integer)
		{
		case 0:
			damage = CONC_ALT_NPC_DAMAGE_EASY;
			break;
		case 1:
			damage = CONC_ALT_NPC_DAMAGE_MEDIUM;
			break;
		case 2:
		default:
			damage = CONC_ALT_NPC_DAMAGE_HARD;
			break;
		}
	}
	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	int skip = ent->s.number;

	//Make it a little easier to hit guys at long range
	vec3_t shot_mins = {}, shot_maxs = {};
#else
	if (WP_SPA(ent, qfalse, qtrue))
	{
		ent->client->ps.pm_flags |= PMF_TIME_KNOCKBACK | PMF_TIME_NOFRICTION; // (as SP: the shove carries him that long)
	}

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	int skip = ent->s.number;
#endif

	//Make it a little easier to hit guys at long range
	VectorSet(shot_mins, -1, -1, -1);
	VectorSet(shot_maxs, 1, 1, 1);

	for (int i = 0; i < traces; i++)
	{
		const float shot_range = 8192;
		vec3_t end = { 0 };
#ifdef SP_GAME
		VectorMA(start, shot_range, forward_vec, end);

		//NOTE: if you want to be able to hit guys in emplaced guns, use "G2_COLLIDE, 10" instead of "G2_RETURNONHIT, 0"
		//alternately, if you end up hitting an emplaced_gun that has a sitter, just redo this one trace with the "G2_COLLIDE, 10" to see if we it the sitter
		//gi.trace( &tr, start, NULL, NULL, end, skip, MASK_SHOT, G2_COLLIDE, 10 );//G2_RETURNONHIT, 0 );
		gi.trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, G2_COLLIDE, 10); //G2_RETURNONHIT, 0 );
#else
		VectorMA(start, shot_range, forward, end);

		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_HITCORPSES, g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse, 0, 0);
		}

		gentity_t* traceEnt = &g_entities[tr.entityNum];

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			//g2 collision checks -rww
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				//since we used G2TRFLAG_GETSURFINDEX, tr.surfaceFlags will actually contain the index of the surface on the ghoul2 model we collided with.
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
			}

			if (traceEnt->ghoul2)
			{
				tr.surfaceFlags = 0; //clear the surface flags after, since we actually care about them in here.
			}
		}
#endif

		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			render_impact = qfalse;
		}

		if (tr.entityNum == ent->s.number)
		{
#ifdef SP_GAME
			// should never happen, but basically we don't want to consider a hit to ourselves?
			// Get ready for an attempt to trace through another person
			VectorCopy(tr.endpos, muzzle2);
#endif
			VectorCopy(tr.endpos, start);
			skip = tr.entityNum;
#ifdef _DEBUG
			SHR_Printf("BAD! Concussion gun shot somehow traced back and hit the owner!\n");
#endif
			continue;
		}

		if (tr.fraction >= 1.0f)
		{
			// draw the beam but don't do anything else
			break;
		}

#ifdef SP_GAME
		gentity_t* traceEnt = &g_entities[tr.entityNum];

		if (traceEnt)
		{
			if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) && !
				WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
#else
		if (traceEnt)
		{
			// the concussion beam can be blocked with the saber, as SP (wp_concussion.cpp: SP's beam rule and pose; MP could
			// only dodge it - 2026-12-14). Blocked, it doesn't hurt him and goes on
			if (traceEnt->client && WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1)
				&& !WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
#endif
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
#ifdef SP_GAME
				WP_ForcePowerDrain(traceEnt, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
#else
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, WP_SaberBlockCost(traceEnt, ent, tr.endpos));
#endif
				//force player into a projective block move.
				hit_dodged = WP_SaberBlockBolt_MD(traceEnt, tr.endpos, qtrue);
			}
#ifdef SP_GAME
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
#else
			else if (traceEnt->client && wp_player_must_dodge(traceEnt, ent) && !
				WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				//players can block or dodge disruptor shots.
				if (traceEnt->r.svFlags & SVF_BOT)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
				}
				else
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
				}
				if (d_combatinfo.integer || g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_ORANGE"should be dodging now\n");
				}

				//force player into a projective block move.
				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				skip = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
#endif
				//acts like we didn't even hit him
			}
			}
		if (!hit_dodged)
		{
			if (render_impact)
			{
#ifdef SP_GAME
				G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward_vec, static_cast<float>(damage)); // (a thing of the physics world is knocked)
#endif
				if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage
					|| !Q_stricmp(traceEnt->classname, "misc_model_breakable")
					|| traceEnt->s.eType == ET_MOVER)
				{
#ifdef SP_GAME
					// Create a simple impact type mark that doesn't last long in the world
					G_PlayEffect(G_EffectIndex("concussion/alt_hit"), tr.endpos, tr.plane.normal);
#else
					const int damage = WP_MissionNPCShot(ent) && ent->NPC // (Missions: SP's NPC damage, wp_concussion.cpp: any NPC)
						? WP_SPSkillDamage(CONC_ALT_NPC_DAMAGE_EASY, CONC_ALT_NPC_DAMAGE_MEDIUM, CONC_ALT_NPC_DAMAGE_HARD)
						: CONC_ALT_DAMAGE;
#endif

					if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
					{
						//NOTE: hitting multiple ents can still get you over 100% accuracy
#ifdef SP_GAME
						ent->client->ps.persistant[PERS_ACCURACY_HITS]++;
					}

					const int hit_loc = G_GetHitLocFromTrace(&tr, MOD_CONC_ALT);
					const auto no_knock_back = static_cast<qboolean>((traceEnt->flags & FL_NO_KNOCKBACK) != 0);
#else
						ent->client->accuracy_hits++;
				}

					const qboolean no_knock_back = traceEnt->flags & FL_NO_KNOCKBACK;
#endif
					//will be set if they die, I want to know if it was on *before* they died
					if (traceEnt && traceEnt->client && traceEnt->client->NPC_class == CLASS_GALAKMECH)
					{
						//hehe
#ifdef SP_GAME
						G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, 10,
							DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
							MOD_CONC_ALT, hit_loc);
						break;
					}
					G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, damage,
						DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
						MOD_CONC_ALT, hit_loc);
#else
						G_Damage(traceEnt, ent, ent, forward, tr.endpos, 10, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
							MOD_CONC_ALT);
						break;
			}
					G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
						MOD_CONC_ALT);
#endif

					//do knockback and knockdown manually
					if (traceEnt->client)
					{
						//only if we hit a client
						vec3_t push_dir = { 0 };
#ifdef SP_GAME
						VectorCopy(forward_vec, push_dir);
#else
						VectorCopy(forward, push_dir);
#endif
						if (push_dir[2] < 0.2f)
						{
							push_dir[2] = 0.2f;
						} //hmm, re-normalize?  nah...
#ifdef SP_GAME
						{
#endif

							// The same as SP (wp_concussion.cpp): throw, then the SP knockdown and getup.
							if (!no_knock_back)
							{
								//knock-backable
								G_Throw(traceEnt, push_dir, 200);
								if (traceEnt->client->NPC_class == CLASS_ROCKETTROOPER)
								{
									traceEnt->client->ps.pm_time = Q_irand(1500, 3000);
								}
							}
							if (traceEnt->health > 0)
							{
								//alive
#ifdef SP_GAME
								if (G_HasKnockdownAnims(traceEnt))
								{
#else
							// (2026-12-26: not only the Master set, General Grievous' own one has the knockdowns too)
								if (BG_AnimSetIsHumanoidLike(traceEnt->localAnimIndex) && BG_KnockDownable(&traceEnt->client->ps))
								{
									//knock-downable (humanoids)
									traceEnt->client->ps.otherKiller = ent->s.number;
									traceEnt->client->ps.otherKillerTime = level.time + 5000;
									traceEnt->client->ps.otherKillerDebounceTime = level.time + 100;
									traceEnt->client->otherKillerMOD = MOD_UNKNOWN;
									traceEnt->client->otherKillerVehWeapon = 0;
									traceEnt->client->otherKillerWeaponType = WP_NONE;
#endif
									//knock-downable
									G_Knockdown(traceEnt, ent, push_dir, 400, qtrue);
#ifdef SP_GAME
								}
#endif
								}
							}
						}

					if (traceEnt->s.eType == ET_MOVER)
					{
						//stop the traces on any mover
						break;
					}
					}
				else
				{
#ifdef SP_GAME
					// we only make this mark on things that can't break or move
					tent = G_TempEntity(tr.endpos, EV_CONC_ALT_MISS);
					tent->svFlags |= SVF_BROADCAST;
					VectorCopy(tr.plane.normal, tent->pos1);
#endif
					break;
					// hit solid, but doesn't take damage, so stop the shot...we _could_ allow it to shoot through walls, might be cool?
				}
		}
			else // not rendering impact, must be a skybox or other similar thing?
			{
				break; // don't try anymore traces
			}
		}
#ifdef SP_GAME
		// Get ready for an attempt to trace through another person
		VectorCopy(tr.endpos, muzzle2);
#endif
		// Get ready for an attempt to trace through another person
		//VectorCopy( tr.endpos, muzzle2 );
		VectorCopy(tr.endpos, start);
		skip = tr.entityNum;
		hit_dodged = qfalse;
			}
#ifdef SP_GAME
	//just draw one beam all the way to the end
	tent = G_TempEntity(tr.endpos, EV_CONC_ALT_SHOT);
	tent->svFlags |= SVF_BROADCAST;
	VectorCopy(muzzle, tent->s.origin2);
#endif

	// now go along the trail and make sight events
	VectorSubtract(tr.endpos, muzzle, dir);

#ifdef SP_GAME
	const float shot_dist = VectorNormalize(dir);

	//FIXME: if shoot *really* close to someone, the alert could be way out of their FOV
	for (float dist = 0; dist < shot_dist; dist += 64)
	{
		//FIXME: on a really long shot, this could make a LOT of alerts in one frame...
		VectorMA(muzzle, dist, dir, spot);
		AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
		//FIXME: creates *way* too many effects, make it one effect somehow?
		G_PlayEffect(G_EffectIndex("concussion/alt_ring"), spot, forward_vec);
	}
	//FIXME: spawn a temp ent that continuously spawns sight alerts here?  And 1 sound alert to draw their attention?
	VectorMA(start, shot_dist - 4, forward_vec, spot);
	AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);

	G_PlayEffect(G_EffectIndex("concussion/altmuzzle_flash"), muzzle, forward_vec);
#else
	AddBeamSightEvents(ent, muzzle, tr.endpos); // (as SP, 2026-12-24)

	//let's pack all this junk into a single tempent, and send it off.
	if (render_impact && tr.fraction < 1.0f && tr.entityNum >= MAX_CLIENTS)
	{// where the beam ends: a thing of the physics world is knocked
		G_ThingShot(&g_entities[tr.entityNum], tr.endpos, tr.plane.normal, forward, (float)CONC_ALT_DAMAGE);
	}
	gentity_t* tent = G_TempEntity(tr.endpos, EV_CONC_ALT_IMPACT);
	tent->s.eventParm = DirToByte(tr.plane.normal);
	tent->s.owner = ent->s.number;
	VectorCopy(dir, tent->s.angles);
	VectorCopy(muzzle, tent->s.origin2);
	VectorCopy(forward, tent->s.angles2);
#endif
		}

#ifdef SP_GAME
static void WP_FireConcussion(gentity_t * ent)
{
	//a fast rocket-like projectile
	vec3_t start = {};
	int damage = weaponData[WP_CONCUSSION].damage;
	constexpr float vel = CONC_VELOCITY;

	if (ent->s.number >= MAX_CLIENTS)
	{
		vec3_t angles = {};
		vectoangles(forward_vec, angles);
		angles[PITCH] += Q_flrand(-1.0f, 1.0f) * (CONC_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f); //was 0.5f
		angles[YAW] += Q_flrand(-1.0f, 1.0f) * (CONC_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f); //was 0.5f
		AngleVectors(angles, forward_vec, vright_vec, up);
	}

	//hold us still for a bit
	ent->client->ps.pm_time = 300;
	ent->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	//add viewkick
	if (ent->s.number < MAX_CLIENTS //player only
		&& !cg.renderingThirdPerson) //gives an advantage to being in 3rd person, but would look silly otherwise
	{
		//kick the view back
		cg.kick_angles[PITCH] = Q_flrand(-10, -15);
		cg.kick_time = level.time;
	}

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);
	//make sure our start point isn't on the other side of a wall

	gentity_t* missile = CreateMissile(start, forward_vec, vel, 10000, ent, qfalse);

	missile->classname = "conc_proj";
	missile->s.weapon = WP_CONCUSSION;
	missile->mass = 10;

	// Do the damages
	if (ent->s.number != 0)
	{
		if (g_spskill->integer == 0)
		{
			damage = CONC_NPC_DAMAGE_EASY;
		}
		else if (g_spskill->integer == 1)
		{
			damage = CONC_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = CONC_NPC_DAMAGE_HARD;
		}
	}

	// Make it easier to hit things
	VectorSet(missile->maxs, ROCKET_SIZE, ROCKET_SIZE, ROCKET_SIZE);
	VectorScale(missile->maxs, -1, missile->mins);

	missile->damage = damage;
	missile->dflags = DAMAGE_EXTRA_KNOCKBACK;

	missile->methodOfDeath = MOD_CONC;
	missile->splashMethodOfDeath = MOD_CONC;

	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->splashDamage = weaponData[WP_CONCUSSION].splashDamage;
	missile->splashRadius = weaponData[WP_CONCUSSION].splashRadius;

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

void WP_Concussion(gentity_t * ent, const qboolean alt_fire)
{
	if (alt_fire)
	{
		WP_FireConcussionAlt(ent);
	}
	else
	{
		WP_FireConcussion(ent);
	}
}
#endif