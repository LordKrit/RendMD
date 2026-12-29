/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, MovieDuels contributors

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

// shr_names.h -- the names that differ between the SP game and the MP game, for the files in shared/ that both build.
//
// ent->SHR_currentOrigin is ent->currentOrigin in SP and ent->r.currentOrigin in MP, ps->SHR_forcePower is ps->forcePower
// and ps->fd.forcePower, SHR_CVAR(g_x).integer is g_x->integer and g_x.integer. Only spelling: nothing here does anything.
// The NPC code has more of these in g_npcshared.h.
#pragma once

#ifdef SP_GAME
// entity, player state
#define SHR_absmax absmax
#define SHR_absmin absmin
#define SHR_bmodel bmodel
#define SHR_contents contents
#define SHR_currentAngles currentAngles
#define SHR_currentOrigin currentOrigin
#define SHR_lastAngles lastAngles
#define SHR_lastOrigin lastOrigin
#define SHR_linked linked
#define SHR_maxs maxs
#define SHR_mins mins
#define SHR_svFlags svFlags
#define SHR_BlockPointRegenAmount BlockPointRegenAmount
#define SHR_BlockPointRegenRate BlockPointRegenRate
#define SHR_BlockPointsRegenDebounceTime BlockPointsRegenDebounceTime
#define SHR_blockPoints blockPoints
#define SHR_blockPointsMax blockPointsMax
#define SHR_forceJumpCharge forceJumpCharge
#define SHR_forceJumpZStart forceJumpZStart
#define SHR_forcePower forcePower
#define SHR_forcePowerDebounce forcePowerDebounce
#define SHR_forcePowerDuration forcePowerDuration
#define SHR_forcePowerLevel forcePowerLevel
#define SHR_forcePowerMax forcePowerMax
#define SHR_forcePowerRegenDebounceTime forcePowerRegenDebounceTime
#define SHR_forcePowersActive forcePowersActive
#define SHR_forcePowersKnown forcePowersKnown
#define SHR_forceRageRecoveryTime forceRageRecoveryTime
#define SHR_forceSpeedRecoveryTime forceSpeedRecoveryTime
#define SHR_saberAnimLevel saberAnimLevel
#define SHR_legsAnimTimer legsAnimTimer
#define SHR_torsoAnimTimer torsoAnimTimer
#define SHR_pullAttackEntNum ps.pullAttackEntNum
#define SHR_lastKickedEntNum ps.lastKickedEntNum
#define SHR_saberMoveNext ps.saberMoveNext

// cvars, and a struct set to nothing at its declaration
#define SHR_CVAR(cv) (*(cv))
#define SHR_ZERO {}

// engine calls
#define SHR_Trace(tr, start, mins, maxs, end, pass, mask) \
	gi.trace((tr), (start), (mins), (maxs), (end), (pass), (mask), (EG2_Collision)0, 0)
#define SHR_TraceG2(tr, start, mins, maxs, end, pass, mask) \
	gi.trace((tr), (start), (mins), (maxs), (end), (pass), (mask), G2_RETURNONHIT, 10)
#define SHR_AdjustAreaPortalState gi.AdjustAreaPortalState
#define SHR_Argc gi.argc
#define SHR_Cvar_Set gi.cvar_set
#define SHR_Cvar_VariableStringBuffer gi.Cvar_VariableStringBuffer
#define SHR_FS_Close gi.FS_FCloseFile
#define SHR_FS_Open gi.FS_FOpenFile
#define SHR_FS_Read gi.FS_Read
#define SHR_FS_Write gi.FS_Write
#define SHR_GetConfigstring gi.GetConfigstring
#define SHR_GetUserinfo gi.GetUserinfo
#define SHR_InPVS gi.inPVS
#define SHR_LinkEntity gi.linkentity
#define SHR_PointContents gi.pointcontents
#define SHR_Print gi.Printf
#define SHR_SetBrushModel gi.SetBrushModel
#define SHR_SetConfigstring gi.SetConfigstring
#define SHR_UnlinkEntity gi.unlinkentity

// the NPC that is thinking
#define SHR_NPC NPC
#define SHR_NPCInfo NPCInfo
#define SHR_ucmd ucmd
#define SHR_client client
#define SHR_enemyVisibility enemyVisibility
#define SHR_modelScale s.modelScale
#define SHR_usercmd usercmd
#define SHR_CVAR_SET(cv) ((cv) != NULL)
#define SHR_bool bool
#define SHR_counterFlags aiFlags
#define SHR_num_entities globals.num_entities
#define SHR_CVAR_REGISTER(cv, name, def, flags) (cv) = gi.cvar((name), (def), (flags))
#define SHR_customRGBA(ri, npc) ((ri)->customRGBA)
#define SHR_IsInactive(ent) ((ent)->svFlags & SVF_INACTIVE)
#define SHR_SetInactive(ent) ((ent)->svFlags |= SVF_INACTIVE)
#define SHR_ClearInactive(ent) ((ent)->svFlags &= ~SVF_INACTIVE)
#define SHR_IsLockedEnemy(ent) ((ent)->svFlags & SVF_LOCKEDENEMY)
#define SHR_ClearLockedEnemy(ent) ((ent)->svFlags &= ~SVF_LOCKEDENEMY)

// bolts on the model: SP keeps them in the entity, MP in the client's render info
#define SHR_handRBolt handRBolt
#define SHR_handLBolt handLBolt
#define SHR_headBolt headBolt
#define SHR_footRBolt footRBolt
#define SHR_footLBolt footLBolt
#define SHR_elbowRBolt elbowRBolt
#define SHR_elbowLBolt elbowLBolt
#define SHR_kneeRBolt kneeRBolt

// player movement
#define SHR_PM_SetAnim(parts, anim, flags) PM_SetAnim(pm, (parts), (anim), (flags))
#define SHR_PM_SetAnimBlend(parts, anim, flags, blend) PM_SetAnim(pm, (parts), (anim), (flags), (blend))
#define SHR_PM_Trace(tr, start, mins, maxs, end, pass, mask) pm->trace((tr), (start), (mins), (maxs), (end), (pass), (mask), (EG2_Collision)0, 0)

// messages
#define SHR_Printf gi.Printf
#define SHR_Error(...) G_Error(__VA_ARGS__)

// client game
#define SHR_refdefViewAngles refdefViewAngles
#define SHR_qhFontSmall cgs.media.qhFontSmall
#define SHR_CG_Printf(...) CG_Printf(__VA_ARGS__)
#define SHR_CG_Error(...) CG_Error(__VA_ARGS__)
#define SHR_FX_Play(id, org, dir) theFxScheduler.PlayEffect((id), (org), (dir))
#define SHR_ActivateSaber(ent) (ent)->client->ps.SaberActivate()
#define SHR_DIE_PARAMS gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dFlags, int hitLoc
#define SHR_TEAM_PLAYER TEAM_PLAYER
#define SHR_TEAM_ENEMY TEAM_ENEMY
#define SHR_TEAM_NEUTRAL TEAM_NEUTRAL
#define SHR_TEAM_FREE TEAM_FREE
#define SHR_TEAM_SOLO TEAM_SOLO
#define SHR_team_t team_t
#define SHR_SPSKILL (g_spskill->integer)
#define SHR_SJE_MODE (g_SerenityJediEngineMode->integer) // MP always plays mode 2
#define SHR_SJE_MODE2 (g_SerenityJediEngineMode->integer == 2)

// the player: number 0 in SP, one of the clients in MP
#define SHR_IsPlayer(ent) (!(ent)->s.number)

// sabers: SP keeps them in the player state
#define SHR_saber ps.saber
#define SHR_SaberActive(ps) ((ps)->SaberActive())
#define SHR_SaberNum(cl) ((cl)->ps.saberEntityNum)
#define SHR_SaberLies(cl) (g_entities[(cl)->ps.saberEntityNum].s.pos.trType == TR_STATIONARY)
#define SHR_SabersOff(ps) ((ps)->SaberDeactivate())
#define SHR_HasWeapon(ps, w) ((ps).weapons[(w)])
#define SHR_MAXHEALTH(ent) ((ent)->max_health)

// what an entity does when ... : SP has numbers for these functions, MP pointers
#define SHR_SET_THINK(ent, func) ((ent)->e_ThinkFunc = thinkF_##func)
#define SHR_SET_USE(ent, func) ((ent)->e_UseFunc = useF_##func)
#define SHR_SET_TOUCH(ent, func) ((ent)->e_TouchFunc = touchF_##func)
#define SHR_SET_PAIN(ent, func) ((ent)->e_PainFunc = painF_##func)
#define SHR_SET_DIE(ent, func) ((ent)->e_DieFunc = dieF_##func)
#define SHR_DIE_IS(ent, func) ((ent)->e_DieFunc == dieF_##func)
#define SHR_SET_BLOCKED(ent, func) ((ent)->e_BlockedFunc = blockedF_##func)
#define SHR_SET_REACHED(ent, func) ((ent)->e_ReachedFunc = reachedF_##func)
#define SHR_IS_THINK(ent, func) ((ent)->e_ThinkFunc == thinkF_##func)
#define SHR_IS_TOUCH(ent, func) ((ent)->e_TouchFunc == touchF_##func)
#define SHR_KnockedPain(ent, attacker) GEntity_PainFunc((ent), (attacker), (attacker), (ent)->currentOrigin, 0, MOD_MELEE)
#define SHR_PutOutSaber(ent) WP_DeactivateSaber((ent), qtrue)
#define SHR_Flies(ent) ((ent)->client->moveType == MT_FLYSWIM)

// sounds, effects, sight
#define SHR_Sound(ent, index) G_Sound((ent), (index))
#define SHR_EntitiesInBox(mins, maxs, list, max) gi.EntitiesInBox((mins), (maxs), (list), (max))
#define SHR_STAFFKATA_IN_PLACE(ent) G_StaffKataInPlace(ent)
#define SHR_AnimateStun(self, inflictor, impact) AnimateStun((self), (inflictor))
#define SHR_SlowBounce(self) SabBeh_AnimateSlowBounce(self)
#define SHR_AnimLength(ent, anim) PM_AnimLength((ent)->client->clientInfo.animFileIndex, (animNumber_t)(anim))
#define SHR_IsOwner(ent, who) ((ent)->owner == (who))
#define SHR_KICK_RANGE(ent) STAFF_KICK_RANGE
#define SHR_PlayEffect(name, org, dir) G_PlayEffect((name), (org), (dir))
#define SHR_PlayEffectUp(name, org) G_PlayEffect((name), (org))
#define SHR_PlayEffectOnEnt(name, entnum) G_PlayEffect((name), (entnum))
#define SHR_PlayEffectID(id, org, dir) G_PlayEffect((id), (org), (dir))
#define SHR_GClearLOSEnt(ent, other) G_ClearLOS((ent), (other))

// more of the NPC code's names that other files use too
#define SHR_AddBolt(ent, name)					gi.G2API_AddBolt(&(ent)->ghoul2[(ent)->playerModel], (name))
#define SHR_ClearLOSEnt(ent)			NPC_ClearLOS(ent)
#define SHR_EntIsBreakable(num, breaker)	G_EntIsBreakable((num), (breaker))
#define SHR_FindItemForAmmo		FindItemForAmmo
#define SHR_FindItemForWeapon	FindItemForWeapon
#define SHR_GiveMeVector(matrix, flags, out)	gi.G2API_GiveMeVectorFromMatrix((matrix), (flags), (out))
#define SHR_HasAnimation(ent, anim)	PM_HasAnimation((ent), (anim))
#define SHR_PickAnim(ent, first, last)	PM_PickAnim((ent), (first), (last))
#define SHR_PAIN_PARAMS gentity_t* self, gentity_t* inflictor, gentity_t* other, const vec3_t point, \
	const int damage, int mod, int hit_loc
#define SHR_TaskIDComplete(ent, tid)					Q3_TaskIDComplete((ent), (tid))
#define SHR_TaskIDPending(ent, tid)						Q3_TaskIDPending((ent), (tid))
#else // MP
#define SHR_absmax r.absmax
#define SHR_absmin r.absmin
#define SHR_bmodel r.bmodel
#define SHR_contents r.contents
#define SHR_currentAngles r.currentAngles
#define SHR_currentOrigin r.currentOrigin
#define SHR_lastAngles r.lastAngles
#define SHR_lastOrigin r.lastOrigin
#define SHR_linked r.linked
#define SHR_maxs r.maxs
#define SHR_mins r.mins
#define SHR_svFlags r.svFlags
#define SHR_BlockPointRegenAmount fd.BlockPointRegenAmount
#define SHR_BlockPointRegenRate fd.BlockPointRegenRate
#define SHR_BlockPointsRegenDebounceTime fd.BlockPointsRegenDebounceTime
#define SHR_blockPoints fd.blockPoints
#define SHR_blockPointsMax fd.blockPointsMax
#define SHR_forceJumpCharge fd.forceJumpCharge
#define SHR_forceJumpZStart fd.forceJumpZStart
#define SHR_forcePower fd.forcePower
#define SHR_forcePowerDebounce fd.forcePowerDebounce
#define SHR_forcePowerDuration fd.forcePowerDuration
#define SHR_forcePowerLevel fd.forcePowerLevel
#define SHR_forcePowerMax fd.forcePowerMax
#define SHR_forcePowerRegenDebounceTime fd.forcePowerRegenDebounceTime
#define SHR_forcePowersActive fd.forcePowersActive
#define SHR_forcePowersKnown fd.forcePowersKnown
#define SHR_forceRageRecoveryTime fd.forceRageRecoveryTime
#define SHR_forceSpeedRecoveryTime fd.forceSpeedRecoveryTime
#define SHR_saberAnimLevel fd.saberAnimLevel
#define SHR_legsAnimTimer legsTimer
#define SHR_torsoAnimTimer torsoTimer
#define SHR_pullAttackEntNum pullAttackEntNum
#define SHR_lastKickedEntNum jediKickIndex
#define SHR_saberMoveNext saberMoveNext

#define SHR_CVAR(cv) (cv)
#define SHR_ZERO { 0 }

#define SHR_Trace(tr, start, mins, maxs, end, pass, mask) \
	trap->Trace((tr), (start), (mins), (maxs), (end), (pass), (mask), qfalse, 0, 0)
#define SHR_TraceG2(tr, start, mins, maxs, end, pass, mask) \
	trap->Trace((tr), (start), (mins), (maxs), (end), (pass), (mask), qfalse, G2TRFLAG_DOGHOULTRACE | G2TRFLAG_HITCORPSES, \
		g_g2TraceLod.integer)
#define SHR_AdjustAreaPortalState(e, open) trap->AdjustAreaPortalState((sharedEntity_t*)(e), (open))
#define SHR_Argc trap->Argc
#define SHR_Cvar_Set trap->Cvar_Set
#define SHR_Cvar_VariableStringBuffer trap->Cvar_VariableStringBuffer
#define SHR_FS_Close trap->FS_Close
#define SHR_FS_Open trap->FS_Open
#define SHR_FS_Read trap->FS_Read
#define SHR_FS_Write trap->FS_Write
#define SHR_GetConfigstring trap->GetConfigstring
#define SHR_GetUserinfo trap->GetUserinfo
#define SHR_InPVS trap->InPVS
#define SHR_LinkEntity(e) trap->LinkEntity((sharedEntity_t*)(e))
#define SHR_PointContents trap->PointContents
#define SHR_Print trap->Print
#define SHR_SetBrushModel(e, name) trap->SetBrushModel((sharedEntity_t*)(e), (name))
#define SHR_SetConfigstring trap->SetConfigstring
#define SHR_UnlinkEntity(e) trap->UnlinkEntity((sharedEntity_t*)(e))
#define SHR_NPC NPCS.NPC
#define SHR_NPCInfo NPCS.NPCInfo
#define SHR_ucmd NPCS.ucmd
#define SHR_client NPCS.client
#define SHR_enemyVisibility NPCS.enemyVisibility
#define SHR_modelScale modelScale
#define SHR_usercmd pers.cmd
#define SHR_CVAR_SET(cv) 1
#define SHR_bool qboolean
#define SHR_counterFlags counterFlags
#define SHR_num_entities level.num_entities
#define SHR_CVAR_REGISTER(cv, name, def, flags) trap->Cvar_Register(&(cv), (name), (def), (flags))
#define SHR_customRGBA(ri, npc) ((npc)->client->ps.customRGBA)
#define SHR_IsInactive(ent) ((ent)->flags & FL_INACTIVE)
#define SHR_SetInactive(ent) ((ent)->flags |= FL_INACTIVE)
#define SHR_ClearInactive(ent) ((ent)->flags &= ~FL_INACTIVE)
#define SHR_IsLockedEnemy(ent) ((ent)->NPC->aiFlags2 & NPCAI2_LOCKEDENEMY)
#define SHR_ClearLockedEnemy(ent) ((ent)->NPC->aiFlags2 &= ~NPCAI2_LOCKEDENEMY)
#define SHR_handRBolt client->renderInfo.handRBolt
#define SHR_handLBolt client->renderInfo.handLBolt
#define SHR_headBolt client->renderInfo.headBolt
#define SHR_footRBolt client->renderInfo.footRBolt
#define SHR_footLBolt client->renderInfo.footLBolt
#define SHR_elbowRBolt client->renderInfo.elbowRBolt
#define SHR_elbowLBolt client->renderInfo.elbowLBolt
#define SHR_kneeRBolt client->renderInfo.kneeRBolt
#define SHR_PM_SetAnim(parts, anim, flags) PM_SetAnim((parts), (anim), (flags))
#define SHR_PM_SetAnimBlend(parts, anim, flags, blend) PM_SetAnimBlend((parts), (anim), (flags), (blend))
#define SHR_PM_Trace(tr, start, mins, maxs, end, pass, mask) pm->trace((tr), (start), (mins), (maxs), (end), (pass), (mask))
#define SHR_Printf Com_Printf
#define SHR_Error(...) trap->Error(ERR_DROP, __VA_ARGS__)
#define SHR_refdefViewAngles refdef.viewangles
#define SHR_qhFontSmall cgDC.Assets.qhSmallFont
#define SHR_CG_Printf(...) trap->Print(__VA_ARGS__)
#define SHR_CG_Error(...) trap->Error(ERR_DROP, __VA_ARGS__)
#define SHR_FX_Play(id, org, dir) trap->FX_PlayEffectID((id), (org), (dir), -1, -1, qfalse)
#define SHR_ActivateSaber(ent) WP_ActivateSaber(ent)
#define SHR_DIE_PARAMS gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod
#define SHR_TEAM_PLAYER NPCTEAM_PLAYER
#define SHR_TEAM_ENEMY NPCTEAM_ENEMY
#define SHR_TEAM_NEUTRAL NPCTEAM_NEUTRAL
#define SHR_TEAM_FREE NPCTEAM_FREE
#define SHR_TEAM_SOLO NPCTEAM_SOLO
#define SHR_team_t npcteam_t
#define SHR_SPSKILL (g_npcspskill.integer)
#define SHR_SJE_MODE 2
#define SHR_SJE_MODE2 1
#define SHR_IsPlayer(ent) ((ent)->s.number < MAX_CLIENTS)
#define SHR_saber saber
#define SHR_SaberActive(ps) (!BG_SabersOff(ps))
#define SHR_SaberNum(cl) ((cl)->saberStoredIndex) // (ps.saberEntityNum is 0 while his saber lies on the ground)
#define SHR_SaberLies(cl) (!(cl)->ps.saberEntityNum && g_entities[(cl)->saberStoredIndex].aimDebounceTime) // (DownedSaberThink)
#define SHR_SabersOff(ps) ((ps)->saberHolstered = 2)
#define SHR_HasWeapon(ps, w) ((ps).stats[STAT_WEAPONS] & (1 << (w)))
#define SHR_MAXHEALTH(ent) ((ent)->client->pers.maxHealth)
#define SHR_SET_THINK(ent, func) ((ent)->think = (func))
#define SHR_SET_USE(ent, func) ((ent)->use = (func))
#define SHR_SET_TOUCH(ent, func) ((ent)->touch = (func))
#define SHR_SET_PAIN(ent, func) ((ent)->pain = (func))
#define SHR_SET_DIE(ent, func) ((ent)->die = (func))
#define SHR_DIE_IS(ent, func) ((ent)->die == (func))
#define SHR_SET_BLOCKED(ent, func) ((ent)->blocked = (func))
#define SHR_SET_REACHED(ent, func) ((ent)->reached = (func))
#define SHR_IS_THINK(ent, func) ((ent)->think == (func))
#define SHR_IS_TOUCH(ent, func) ((ent)->touch == (func))
#define SHR_KnockedPain(ent, attacker) NPC_PainBy((ent), (attacker), 0, MOD_MELEE)
#define SHR_PutOutSaber(ent) WP_DeactivateSaber(ent)
#define SHR_Flies(ent) ((ent)->client->ps.eFlags2 & EF2_FLYING)
#define SHR_Sound(ent, index) G_Sound((ent), CHAN_AUTO, (index))
#define SHR_EntitiesInBox(mins, maxs, list, max) G_EntitiesInBox((mins), (maxs), (list), (max))
#define SHR_STAFFKATA_IN_PLACE(ent) BG_StaffKataInPlace(G_EntAnims(ent), (ent)->client->ps.legsAnim)
#define SHR_AnimateStun(self, inflictor, impact) AnimateStun((self), (inflictor), (impact))
#define SHR_SlowBounce(self) sab_beh_animate_slow_bounce_blocker(self)
#define SHR_AnimLength(ent, anim) BG_AnimLength((ent)->localAnimIndex, (anim))
#define SHR_IsOwner(ent, who) ((ent)->r.ownerNum == (who)->s.number)
#define SHR_KICK_RANGE(ent) G_KickRange(ent)
#define SHR_PlayEffect(name, org, dir) G_PlayEffectID(G_EffectIndex(name), (float*)(org), (float*)(dir))
#define SHR_PlayEffectUp(name, org) G_PlayEffectID(G_EffectIndex(name), (org), (float[3]){ 0.0f, 0.0f, 1.0f })
#define SHR_PlayEffectOnEnt(name, entnum) G_PlayEffectID(G_EffectIndex(name), g_entities[(entnum)].r.currentOrigin, (float[3]){ 0.0f, 0.0f, 1.0f })
#define SHR_PlayEffectID(id, org, dir) G_PlayEffectID((id), (float*)(org), (float*)(dir))
#define SHR_GClearLOSEnt(ent, other) G_ClearLOS4((ent), (other))

#define SHR_AddBolt(ent, name)					trap->G2API_AddBolt((ent)->ghoul2, 0, (name))
#define SHR_ClearLOSEnt(ent)			NPC_ClearLOS4(ent)
#define SHR_EntIsBreakable(num, breaker)	G_EntIsBreakable(num)	// MP has no breaker parameter
#define SHR_FindItemForAmmo		BG_FindItemForAmmo
#define SHR_FindItemForWeapon	BG_FindItemForWeapon
#define SHR_GiveMeVector(matrix, flags, out)	BG_GiveMeVectorFromMatrix(&(matrix), (flags), (out))
#define SHR_HasAnimation(ent, anim)	BG_HasAnimation((ent)->localAnimIndex, (anim))
#define SHR_PickAnim(ent, first, last)	PM_PickAnim((ent)->localAnimIndex, (first), (last))
#define SHR_PAIN_PARAMS gentity_t* self, gentity_t* other, const int damage
#define SHR_TaskIDComplete(ent, tid)	trap->ICARUS_TaskIDComplete((sharedEntity_t*)(ent), (tid))
#define SHR_TaskIDPending(ent, tid)	trap->ICARUS_TaskIDPending((sharedEntity_t*)(ent), (tid))
#endif

// Rules that end at 2 (hard), SP's last level until 2026-12-28: there 3 (Jedi Master) counts as 2
#define SHR_SPSKILL_MAX2 Q_min(SHR_SPSKILL, 2)
