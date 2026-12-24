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

#include "g_local.h"
#include "g_things.h"
#include "../../shared/game/md_physics.h"
#include "q_profile.h"
#include "g_pazaak.h"
#include "g_functions.h"
#include "Q3_Interface.h"
#include "g_roff.h"
#include "g_navigator.h"
#include "b_local.h"
#include "anims.h"
#include "objectives.h"
#include "../cgame/cg_local.h"	// yeah I know this is naughty, but we're shipping soon...

//rww - RAGDOLL_BEGIN
#include "../ghoul2/ghoul2_gore.h"
//rww - RAGDOLL_END

#include "qcommon/ojk_saved_game_helper.h"
#include "qcommon/md_animsets.h"
#include <rd-common/mdx_format.h>

extern void WP_SaberLoadParms();
extern qboolean G_PlayerSpawned();

extern void Rail_Initialize();
extern void Rail_Update();
extern void Rail_Reset();

extern void Troop_Initialize();
extern void Troop_Update();
extern void Troop_Reset();

extern void Pilot_Reset();
extern void Pilot_Update();

extern void G_ASPreCacheFree();
extern qboolean PM_RestAnim(const int anim);
extern qboolean PM_CrouchAnim(const	int anim);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void Boba_FlyStop(gentity_t* self);
extern void Jetpack_Off(const gentity_t* ent);
extern qboolean jedi_saber_busy(const gentity_t* self);
extern void player_Decloak(gentity_t* self);
extern void RemoveBarrier(gentity_t* ent);
extern qboolean G_PointInBounds(const vec3_t point, const vec3_t mins, const vec3_t maxs);

int eventClearTime = 0;

extern qboolean g_bCollidableRoffs;

#define	STEPSIZE		18

level_locals_t level;
game_import_t gi;
game_export_t globals;
gentity_t g_entities[MAX_GENTITIES];
unsigned int g_entityInUseBits[MAX_GENTITIES / 32];

static void ClearAllInUse()
{
	memset(g_entityInUseBits, 0, sizeof g_entityInUseBits);
}

void SetInUse(const gentity_t* ent)
{
	assert((uintptr_t)ent >= (uintptr_t)g_entities);
	assert((uintptr_t)ent <= (uintptr_t)(g_entities + MAX_GENTITIES - 1));
	const unsigned int entNum = ent - g_entities;
	g_entityInUseBits[entNum / 32] |= static_cast<unsigned>(1) << (entNum & 0x1f);
}

void ClearInUse(const gentity_t* ent)
{
	assert((uintptr_t)ent >= (uintptr_t)g_entities);
	assert((uintptr_t)ent <= (uintptr_t)(g_entities + MAX_GENTITIES - 1));
	const unsigned int entNum = ent - g_entities;
	g_entityInUseBits[entNum / 32] &= ~(static_cast<unsigned>(1) << (entNum & 0x1f));
}

qboolean PInUse(const unsigned int entNum)
{
	assert(entNum >= 0);
	assert(entNum < MAX_GENTITIES);
	return static_cast<qboolean>((g_entityInUseBits[entNum / 32] & static_cast<unsigned>(1) << (entNum & 0x1f)) != 0);
}

void WriteInUseBits()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.write_chunk<uint32_t>(
		INT_ID('I', 'N', 'U', 'S'),
		g_entityInUseBits);
}

void ReadInUseBits()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.read_chunk<uint32_t>(
		INT_ID('I', 'N', 'U', 'S'),
		g_entityInUseBits);

	// This is only temporary. Once I have converted all the ent->inuse refs,
	// it won;t be needed -MW.
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		g_entities[i].inuse = PInUse(i);
	}
}

#ifdef _DEBUG
static void ValidateInUseBits()
{
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		assert(g_entities[i].inuse == PInUse(i));
	}
}
#endif

gentity_t* player;

cvar_t* g_speed;
cvar_t* g_npcChatter; // NPC chatter (2026-11-16, NPC.cpp): idle NPCs talk to each other, 0 = off
cvar_t* g_civilians; // wandering civilians (2026-11-16, NPC_spawn.cpp): how many to keep about, 0 = off
cvar_t* g_civilianTypes; // their NPC types
cvar_t* g_gravity;
cvar_t* g_stepSlideFix;

cvar_t* g_sex;
cvar_t* g_spskill;
cvar_t* g_cheats;
cvar_t* g_developer;
cvar_t* g_timescale;
cvar_t* g_knockback;
cvar_t* g_dismemberment;
cvar_t* g_corpseRemovalTime;

cvar_t* g_synchSplitAnims;
#ifdef _DEBUG
cvar_t* d_animLog;	// Debug builds: print anim changes (bg_panimate.cpp PM_SetAnimFinal, 2026-11-03)
cvar_t* d_animLogEnt;
#endif
#ifndef FINAL_BUILD
cvar_t* g_AnimWarning;
#endif
cvar_t* g_noFootSlide;
cvar_t* g_gaitFootMatch;
cvar_t* g_gaitBlend;
cvar_t* g_jumpAirLoop;
cvar_t* g_gaitBlendRunning;
cvar_t* g_gaitBlendSide;
cvar_t* g_jetpackBlend;
cvar_t* g_jetpackBlendTurn;
cvar_t* g_blockedStandTime;
cvar_t* g_landKeepSpeed;
cvar_t* g_aimConverge;
cvar_t* g_gunStance;
cvar_t* g_noFootSlideRunScale;
cvar_t* g_noFootSlideWalkScale;

cvar_t* g_nav1;
cvar_t* g_nav2;
cvar_t* g_bobaDebug;

cvar_t* g_delayedShutdown;

cvar_t* g_inactivity;
cvar_t* g_debugMove;
cvar_t* g_debugDamage;
cvar_t* g_awardStreaks;
cvar_t* g_weaponRespawn;
cvar_t* g_subtitles;
cvar_t* g_ICARUSDebug;

cvar_t* com_buildScript;

cvar_t* g_skippingcin;
cvar_t* g_AIsurrender;
cvar_t* g_numEntities;
//cvar_t	*g_iscensored;

cvar_t* g_saberAutoBlocking;
cvar_t* g_cinematicblocking;
cvar_t* g_saberBreaking; // breakable saber staffs: 0 off, 1 NPCs only, 2 everyone
cvar_t* g_saberRealisticCombat;
cvar_t* debug_subdivision;
cvar_t* g_saberDamageCapping;
cvar_t* g_saberMoveSpeed;
cvar_t* g_saberAnimSpeed;
cvar_t* g_saberAutoAim;
cvar_t* g_saberNewControlScheme;
cvar_t* g_debugSaberLock;
cvar_t* g_saberLockRandomNess;
cvar_t* g_saberRestrictForce;
cvar_t* g_saberPickuppableDroppedSabers;
cvar_t* g_dismemberProbabilities;

cvar_t* g_speederControlScheme;
cvar_t* g_fighterArcade; // (2026-10-13) fighters: 1 = responsive flight, 0 = the old flight exactly (FighterNPC.cpp)
cvar_t* g_fighterTurnScale; // (2026-10-13) fighters, g_fighterArcade 1: top turn rate = turningSpeed x this x 12 deg/s
cvar_t* g_vehicleModernControls; // (2026-12-12) swoops / speeders: 1 = modern handling, 0 = the old handling exactly (SpeederNPC.cpp)
cvar_t* g_speederTurnScale; // (2026-12-12) swoops / speeders, g_vehicleModernControls 1: x the turn rate

cvar_t* g_char_model;
cvar_t* g_transitionSaberFix;
cvar_t* g_char_skin_head;
cvar_t* g_char_skin_torso;
cvar_t* g_char_skin_legs;
cvar_t* g_char_color_red;
cvar_t* g_char_color_green;
cvar_t* g_char_color_blue;
cvar_t* g_saber;
cvar_t* g_saber2;
cvar_t* g_saber_color;
cvar_t* g_saber2_color;
cvar_t* g_saberDarkSideSaberColor;

cvar_t* g_sentryexplode;
cvar_t* g_saberBlasterAimArc; // SS_BLASTER
cvar_t* g_saberBlasterAIFire;
cvar_t* g_saberBlasterAimRange;
cvar_t* g_saberBlasterLockCharge;

// NPC attributes
cvar_t* g_NPCtype;
cvar_t* g_NPCskin;
cvar_t* g_NPCteam;
cvar_t* g_NPCweapon;
cvar_t* g_NPCsaber;
cvar_t* g_NPCsabercolor;
cvar_t* g_NPCsabertwo;
cvar_t* g_NPCsabertwocolor;
cvar_t* g_NPChealth;
cvar_t* g_NPCspawnscript;
cvar_t* g_NPCfleescript;
cvar_t* g_NPCdeathscript;
cvar_t* g_NPChead;
cvar_t* g_NPCtorso;
cvar_t* g_NPClegs;

cvar_t* g_darkkorriban;

// kef -- used with DebugTraceForNPC
cvar_t* g_npcdebug;

// mcg -- testing: make NPCs obey do not enter brushes better?
cvar_t* g_navSafetyChecks;

cvar_t* g_broadsword;

cvar_t* g_allowBunnyhopping;

cvar_t* g_InvertedHolsteredSabers;
cvar_t* g_CannonHolsteredSabers;

cvar_t* g_noIgniteTwirl;
cvar_t* g_SerenityJediEngineMode;
cvar_t* g_SaberPerfectBlockingTimerMissile;
cvar_t* g_IsSaberDoingAttackDamage;
cvar_t* g_DebugSaberCombat;
cvar_t* g_lightningdamage;

cvar_t* g_SaberPerfectBlockingTimerEasy;
cvar_t* g_SaberPerfectBlockingTimerNormal;
cvar_t* g_SaberPerfectBlockingTimerHard;

cvar_t* g_SaberAttackSpeedMD;

cvar_t* g_VaderBreath;
cvar_t* com_outcast;

cvar_t* g_gundismemberment;
cvar_t* g_update9firststartup;

cvar_t* g_totgfirststartup;

cvar_t* g_allowgunnerbash;
cvar_t* g_squadTactics;
cvar_t* g_saberTargetLock; // g_active.cpp G_SaberTargetLock
cvar_t* g_vehicleTargetLock; // g_active.cpp G_VehicleTargetLock
cvar_t* g_gunTargetLock; // g_active.cpp G_GunTargetLock
cvar_t* g_squadAdvancers;
cvar_t* g_squadDebug;
cvar_t* g_squadCommandCooldown;
cvar_t* g_squadWoundedHealth;
cvar_t* g_aiReload; // AI clips and reloads (2026-11-02, from SJE): gunner NPCs stop to reload when their clip is empty
cvar_t* g_aiClipScale; // x every AI clip size

cvar_t* g_noAutoFollow;

cvar_t* g_AllowLedgeGrab;
cvar_t* g_ledgeGrabMinAir;
cvar_t* g_ledgeGrabModern;
cvar_t* g_ledgeGrabBigSpeed;
cvar_t* g_saberscanstickinwall;
cvar_t* g_saberscanstickinenemy; // 0 = thrown sabers never stick in an enemy's body
cvar_t* g_candojumpdash;         // 0 = no air (jump) dash
cvar_t* g_candodoublejump;       // 0 = no double jump
cvar_t* in_joystick;

cvar_t* g_AllowReload;

cvar_t* com_freeMelee;
cvar_t* g_allowdualpistols;

cvar_t* g_Bloodmist;

cvar_t* g_Weather;

cvar_t* g_allowAlignmentChange;
cvar_t* r_AdvancedsurfaceSprites;

qboolean stop_icarus = qfalse;

cvar_t* g_AllowMawKick;
cvar_t* g_AllowWeaponDropping;
cvar_t* g_WeaponRemovalTime;
cvar_t* g_IconBackgroundSlow;
cvar_t* g_AdvancedWeaponPickup;

cvar_t* g_remove_unused_weapons;

cvar_t* g_allowcallout;
cvar_t* g_allowslipping;
cvar_t* g_npcQuickGetUp; //item 319: non-Force NPCs get up 1-2 s sooner after a knockdown

cvar_t* g_RealisticBlockingMode;

cvar_t* g_debugFatigueBars;

cvar_t* g_Advancedaitalk;
cvar_t* com_kotor;
cvar_t* g_attackskill;
cvar_t* g_npcSpecialAttackFreq;
cvar_t* g_saberLockCinematicCamera;
cvar_t* g_AimingCinematicCamera;
cvar_t* g_ffamode;

cvar_t* g_SaberBounceOnWalls;
// saber combat refinement (2026-11-09): all of these only act under g_SerenityJediEngineMode 2
cvar_t* g_saberPerfectParry; // perfect parry: heavy swing cost, guard break, riposte
cvar_t* g_saberHitConfirm; // hit-confirm chain boost + wind-up armour bypass
cvar_t* g_saberAIAdapt; // saber NPCs read the player's favourite swings
cvar_t* g_saberAIRecover; // saber NPCs back off to meditate / heal when low
cvar_t* g_saberAITactics; // saber NPCs kick/slap at the right moments, feint and taunt now and then
cvar_t* g_saberNPCBlockBox; // NPC saber block box: tight, and a block always shows a parry
cvar_t* g_saberAIDefend; // saber NPCs defend first: quick parry re-think, no attack into a swing
cvar_t* g_saberClashParry; // wp_saberblocking.cpp: a run of saber clashes makes the AI guard for the next swing (2026-12-12)
cvar_t* g_saberClashParryStep;
cvar_t* g_saberClashParryMax;
cvar_t* g_saberAIStabDown; // mode 2: saber NPCs go in for the ground stab on a knocked-down enemy (item 367)
cvar_t* g_saberAIDFA; // mode 2: saber NPCs use the DFA jump attacks at good moments, not at random (item 369)
cvar_t* g_saberAIBlaster; // mode 2: Kyle NPCs fight in SS_BLASTER: pistol out of saber reach, saber close up (item 371)
cvar_t* g_SaberMustReturn;

cvar_t* com_rend2;

cvar_t* g_overpoweredsaberthrow;

cvar_t* g_autoHealthRegen;

cvar_t* g_allowSuperSaberLockBreaks;

cvar_t* g_AllowWeather;
cvar_t* g_debugItems;
cvar_t* g_fixJOItems;

cvar_t* g_npc_is_smart;
cvar_t* g_npc_is_smart_range;

cvar_t* g_jkoeffects;
cvar_t* g_HitTracking;
cvar_t* g_ActivateAnimationStyle; // the animation style in use for this map (g_animationStyleActive, read-only). 0 = classic, 1 = master
cvar_t* g_ActivateAnimationStyleSetting; // the player's choice (g_ActivateAnimationStyle, menu/console). Used from the next map load
cvar_t* g_PlayerAnimationStyle;       // the player's own animation style with the Master set ("default", "anakin"... menu/console)
cvar_t* md_update;                // which MovieDuels update the assets are (8, 9, ...). Read-only: set by ui/main.menu ("uiScript mdUpdate 9")
cvar_t* g_AnimationStyle;         // select between 0 -28 for specific style
cvar_t* g_NPCAnimationStyle;      // turns npc range based stance on/off
cvar_t* g_AllowSmashDown;         // allow smashdown attacks for NPCs and players. 0 = off, 1 = on

extern char* G_GetLocationForEnt(const gentity_t* ent);
extern void CP_FindCombatPointWaypoints();
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);

extern void G_CivilianThink(void);
extern void G_PostThink(void);
extern void G_CivilianReset(void);
void G_RunFrame(int level_time);
extern void G_RefreshPlayerStandIns(); // g_client.cpp: a scene's figure for the player has his look
extern void G_ForgetPlayerStandIns();
extern void WP_SaberHolsterCheckGuns(gentity_t* ent);
void G_EnforceUpdateSettings();
static void G_LatchAnimationStyle();
static void G_CheckAnimationStyleChange();
static void G_RestartAnimsAfterLoad();
static int g_animRestartCount = 0;                    // characters whose animation set changed in the last loaded save
static qboolean g_animRestartPending[MAX_GENTITIES]; // which ones (G_RefreshAnimFileSetsAfterLoad)
static void G_ApplyPlayerAnimationStyle();
static qboolean g_playerAnimStyleApplied = qfalse;    // g_PlayerAnimationStyle given to the player on this map
void ClearNPCGlobals();
extern void AI_UpdateGroups();

void ClearPlayerAlertEvents();
extern void NPC_ShowDebugInfo();
extern int killPlayerTimer;

static void G_DynamicMusicUpdate()
{
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t mins{}, maxs{};
	vec3_t center = {};
	int danger = 0;
	int battle = 0;
	int entTeam = 0;
	qboolean clearLOS = qfalse;

	//player-based
	if (!player)
	{
		//WTF?
		player = &g_entities[0];
		return;
	}

	if (!G_PlayerSpawned())
	{
		//player hasn't spawned yet!
		return;
	}

	if (player->health <= 0 && player->max_health > 0)
	{
		//defeat music
		if (level.dmState != DM_DEATH)
		{
			level.dmState = DM_DEATH;
		}
	}

	if (level.dmState == DM_DEATH)
	{
		gi.SetConfigstring(CS_DYNAMIC_MUSIC_STATE, "death");
		return;
	}

	if (level.dmState == DM_BOSS)
	{
		gi.SetConfigstring(CS_DYNAMIC_MUSIC_STATE, "boss");
		return;
	}

	if (level.dmState == DM_SILENCE)
	{
		gi.SetConfigstring(CS_DYNAMIC_MUSIC_STATE, "silence");
		return;
	}

	if (level.dmBeatTime > level.time)
	{
		//not on a beat
		return;
	}

	level.dmBeatTime = level.time + 1000; //1 second beats

	if (player->health <= 20)
	{
		danger = 1;
	}

	//enemy-based
	VectorCopy(player->currentOrigin, center);
	for (int i = 0; i < 3; i++)
	{
		constexpr int radius = 2048;
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* ent = entity_list[e];
		if (!ent || !ent->inuse)
		{
			continue;
		}

		if (!ent->client || !ent->NPC)
		{
			if (ent->classname && (!Q_stricmp("PAS", ent->classname) || !Q_stricmp("misc_turret", ent->classname)))
			{
				//a turret
				entTeam = ent->noDamageTeam;
			}
			else
			{
				continue;
			}
		}
		else
		{
			//an NPC
			entTeam = ent->client->playerTeam;
		}

		if (entTeam == player->client->playerTeam)
		{
			//ally
			continue;
		}

		if (entTeam == TEAM_NEUTRAL && (!ent->enemy || !ent->enemy->client || ent->enemy->client->playerTeam != player->
			client->playerTeam))
		{
			//a droid that is not mad at me or my allies
			continue;
		}

		if (!gi.inPVS(player->currentOrigin, ent->currentOrigin))
		{
			//not potentially visible
			continue;
		}

		if (ent->client && ent->s.weapon == WP_NONE)
		{
			//they don't have a weapon... FIXME: only do this for droids?
			continue;
		}

		qboolean LOScalced = clearLOS = qfalse;
		if (ent->enemy == player && (!ent->NPC || ent->NPC->confusionTime < level.time) || ent->client && ent->client
			->ps.weaponTime || !ent->client && ent->attackDebounceTime > level.time)
		{
			//mad
			if (ent->health > 0)
			{
				//alive
				//FIXME: do I really need this check?
				if (ent->s.weapon == WP_SABER && ent->client && !ent->client->ps.SaberActive() && ent->enemy != player)
				{
					//a Jedi who has not yet gotten made at me
					continue;
				}
				if (ent->NPC && ent->NPC->behaviorState == BS_CINEMATIC)
				{
					//they're not actually going to do anything about being mad at me...
					continue;
				}
				//okay, they're in my PVS, but how close are they?  Are they actively attacking me?
				if (!ent->client && ent->s.weapon == WP_TURRET && ent->fly_sound_debounce_time && ent->
					fly_sound_debounce_time - level.time < 10000)
				{
					//a turret that shot at me less than ten seconds ago
				}
				else if (ent->client && ent->client->ps.lastShotTime && ent->client->ps.lastShotTime - level.time <
					10000)
				{
					//an NPC that shot at me less than ten seconds ago
				}
				else
				{
					//not actively attacking me lately, see how far away they are
					const int distSq = DistanceSquared(ent->currentOrigin, player->currentOrigin);
					if (distSq > 4194304/*2048*2048*/)
					{
						//> 2048 away
						continue;
					}
					if (distSq > 1048576/*1024*1024*/)
					{
						//> 1024 away
						clearLOS = G_ClearLOS(player, player->client->renderInfo.eyePoint, ent);
						LOScalced = qtrue;
						if (clearLOS == qfalse)
						{
							//No LOS
							continue;
						}
					}
				}
				battle++;
			}
		}

		if (level.dmState == DM_EXPLORE)
		{
			//only do these visibility checks if you're still in exploration mode
			if (!InFront(ent->currentOrigin, player->currentOrigin, player->client->ps.viewangles, 0.0f))
			{
				//not in front
				continue;
			}

			if (!LOScalced)
			{
				clearLOS = G_ClearLOS(player, player->client->renderInfo.eyePoint, ent);
			}
			if (!clearLOS)
			{
				//can't see them directly
				continue;
			}
		}

		if (ent->health <= 0)
		{
			//dead
			if (!ent->client || level.time - ent->s.time > 10000)
			{
				//corpse has been dead for more than 10 seconds
				//FIXME: coming across corpses should cause danger sounds too?
				continue;
			}
		}
		//we see enemies and/or corpses
		danger++;
	}

	if (!battle)
	{
		//no active enemies, but look for missiles, shot impacts, etc...
		const int alert = G_CheckAlertEvents(player, qtrue, qtrue, 1024, 1024, -1, qfalse, AEL_SUSPICIOUS);
		if (alert != -1)
		{
			//FIXME: maybe tripwires and other FIXED things need their own sound, some kind of danger/caution theme
			if (G_CheckForDanger(player, alert))
			{
				//found danger near by
				danger++;
				battle = 1;
			}
			else if (level.alertEvents[alert].owner && (level.alertEvents[alert].owner == player->enemy || level.
				alertEvents[alert].owner->client && level.alertEvents[alert].owner->client->playerTeam == player->client
				->enemyTeam))
			{
				//NPC on enemy team of player made some noise
				switch (level.alertEvents[alert].level)
				{
				case AEL_DISCOVERED:
					//dangerNear = qtrue;
					break;
				case AEL_SUSPICIOUS:
					//suspicious = qtrue;
					break;
				case AEL_MINOR:
					//distraction = qtrue;
					break;
				default:
					break;
				}
			}
		}
	}

	if (battle)
	{
		//battle - this can interrupt level.dmDebounceTime of lower intensity levels
		//play battle
		if (level.dmState != DM_ACTION)
		{
			gi.SetConfigstring(CS_DYNAMIC_MUSIC_STATE, "action");
		}
		level.dmState = DM_ACTION;
		if (battle > 5)
		{
			//level.dmDebounceTime = level.time + 8000;//don't change again for 5 seconds
		}
		else
		{
			//level.dmDebounceTime = level.time + 3000 + 1000*battle;
		}
	}
	else
	{
		if (level.dmDebounceTime > level.time)
		{
			//not ready to switch yet
			return;
		}

		if (level.dmState != DM_EXPLORE)
		{
			//just went to explore, hold it for a couple seconds at least
			//level.dmDebounceTime = level.time + 2000;
			gi.SetConfigstring(CS_DYNAMIC_MUSIC_STATE, "explore");
		}
		level.dmState = DM_EXPLORE;
	}
}

static void G_ConnectNavs(const char* mapname, const int checkSum)
{
	NAV::LoadFromEntitiesAndSaveToFile(mapname, checkSum);
	CP_FindCombatPointWaypoints();
}

/*
================
G_FindTeams

Chain together all entities with a matching team field.
Entity teams are used for item groups and multi-entity mover groups.

All but the first will have the FL_TEAMSLAVE flag set and teammaster field set
All but the last will have the teamchain field set to the next one
================
*/
static void G_FindTeams()
{
	int c = 0;
	int c2 = 0;
	//	for ( i=1, e=g_entities,i ; i < globals.num_entities ; i++,e++ )
	for (int i = MAX_CLIENTS; i < globals.num_entities; i++)
	{
		//		if (!e->inuse)
		//			continue;
		if (!PInUse(i))
			continue;
		gentity_t* e = &g_entities[i];

		if (!e->team)
			continue;
		if (e->flags & FL_TEAMSLAVE)
			continue;
		e->teammaster = e;
		c++;
		c2++;
		//		for (j=i+1, e2=e+1 ; j < globals.num_entities ; j++,e2++)
		for (int j = i + 1; j < globals.num_entities; j++)
		{
			//			if (!e2->inuse)
			//				continue;
			if (!PInUse(j))
				continue;

			gentity_t* e2 = &g_entities[j];
			if (!e2->team)
				continue;
			if (e2->flags & FL_TEAMSLAVE)
				continue;
			if (strcmp(e->team, e2->team) == 0)
			{
				c2++;
				e2->teamchain = e->teamchain;
				e->teamchain = e2;
				e2->teammaster = e;
				e2->flags |= FL_TEAMSLAVE;

				// make sure that targets only point at the master
				if (e2->targetname)
				{
					e->targetname = G_NewString(e2->targetname);
					e2->targetname = nullptr;
				}
			}
		}
	}

	//gi.Printf ("%i teams with %i entities\n", c, c2);
}

extern void G_InitSJEModeScope();

/*
============
G_InitCvars

============
*/
static void G_InitCvars()
{
	// don't override the cheat state set by the system
	g_cheats = gi.cvar("helpUsObi", "", 0);
	g_developer = gi.cvar("developer", "", 0);

	// noset vars
	gi.cvar("gamename", GAMEVERSION, CVAR_SERVERINFO | CVAR_ROM);
	gi.cvar("gamedate", SOURCE_DATE, CVAR_ROM);
	g_skippingcin = gi.cvar("skippingCinematic", "0", CVAR_ROM);

	// latched vars

	// change anytime vars
	g_speed = gi.cvar("g_speed", "250", CVAR_CHEAT);
	g_npcChatter = gi.cvar("g_npcChatter", "1", CVAR_ARCHIVE);
	g_civilians = gi.cvar("g_civilians", "0", CVAR_ARCHIVE);
	g_civilianTypes = gi.cvar("g_civilianTypes", "rodian rodian2 gran gran2 trandoshan weequay jawa ugnaught prisoner protocol r2d2 r5d2", CVAR_ARCHIVE);
	g_gravity = gi.cvar("g_gravity", "800", CVAR_SAVEGAME | CVAR_ROM);
	g_stepSlideFix = gi.cvar("g_stepSlideFix", "1", CVAR_ARCHIVE);
	g_sex = gi.cvar("sex", "f", CVAR_USERINFO | CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_spskill = gi.cvar("g_spskill", "2", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_knockback = gi.cvar("g_knockback", "1000", CVAR_CHEAT);
	g_dismemberment = gi.cvar("g_dismemberment", "3", CVAR_ARCHIVE);
	//0 = none, 1 = arms and hands, 2 = legs, 3 = waist and head
	// for now I'm making default 10 seconds
	g_corpseRemovalTime = gi.cvar("g_corpseRemovalTime", "10", CVAR_ARCHIVE);
	//number of seconds bodies stick around for, at least... 0 = never go away
	g_synchSplitAnims = gi.cvar("g_synchSplitAnims", "1", 0);
#ifdef _DEBUG
	d_animLog = gi.cvar("d_animLog", "0", CVAR_CHEAT);
	d_animLogEnt = gi.cvar("d_animLogEnt", "-1", CVAR_CHEAT);
#endif
#ifndef FINAL_BUILD
	g_AnimWarning = gi.cvar("g_AnimWarning", "1", 0);
#endif
	g_noFootSlide = gi.cvar("g_noFootSlide", "1", 0);
	g_gaitFootMatch = gi.cvar("g_gaitFootMatch", "1", 0); // a new walk / run cycle starts at the step the old one was at (bg_panimate.cpp)
	g_gaitBlend = gi.cvar("g_gaitBlend", "250", 0); // ms the legs blend from one walk / run cycle into another (bg_panimate.cpp; 0 = 100 as before)
	g_jumpAirLoop = gi.cvar("g_jumpAirLoop", "250", 0); // ms of the blend from a jump's take-off into the in-air loop once it has played out (bg_pmove.cpp; 0 = the last frame stays)
	g_gaitBlendRunning = gi.cvar("g_gaitBlendRunning", "1", 0); // the walk / run cycle blended from keeps running during the blend (0 = held on one frame as before)
	g_gaitBlendSide = gi.cvar("g_gaitBlendSide", "400", 0); // ms of the blend from a side step into the one to the other side (bg_panimate.cpp; 0 = g_gaitBlend)
	g_jetpackBlend = gi.cvar("g_jetpackBlend", "350", 0); // ms of the blend from one jetpack flight direction into another (bg_panimate.cpp; 0 = 100 as before)
	g_jetpackBlendTurn = gi.cvar("g_jetpackBlendTurn", "500", 0); // ... into the opposite direction, forward <-> back, left <-> right
	g_blockedStandTime = gi.cvar("g_blockedStandTime", "200", 0); // ms the player presses against something without getting on before he stands and his sprint ends (bg_pmove.cpp; 0 = off)
	g_landKeepSpeed = gi.cvar("g_landKeepSpeed", "1", 0); // a landing after walking / running off an edge (no jump, no landing animation: a step of a staircase) keeps the speed over the ground (bg_pmove.cpp PM_CrashLand; 0 = every landing stops him dead, as before)
	g_aimConverge = gi.cvar("g_aimConverge", "1", 0); // a gun's shot goes from the muzzle AT what the shooter aims at, whatever the pose (g_weapon.cpp; 0 = along the view angles as before)
	g_gunStance = gi.cvar("g_gunStance", "2", 0); // standing with a gun plays the whole-body stance / fire / reload clips of the weapon set (bg_pmove.cpp; 0 = Raven's split poses, 1 = the player only, 2 = NPCs in a fight too)
	g_noFootSlideRunScale = gi.cvar("g_noFootSlideRunScale", "150.0", 0);
	g_noFootSlideWalkScale = gi.cvar("g_noFootSlideWalkScale", "50.0", 0);

	g_nav1 = gi.cvar("g_nav1", "", 0);
	g_nav2 = gi.cvar("g_nav2", "", 0);

	g_bobaDebug = gi.cvar("g_bobaDebug", "", 0);

	g_delayedShutdown = gi.cvar("g_delayedShutdown", "0", 0);

	g_inactivity = gi.cvar("g_inactivity", "0", 0);
	g_debugMove = gi.cvar("g_debugMove", "0", CVAR_CHEAT);
	g_debugDamage = gi.cvar("g_debugDamage", "0", CVAR_CHEAT);
	g_awardStreaks = gi.cvar("g_awardStreaks", "1", CVAR_ARCHIVE); // award sounds for kill / death / saber-3 kill streaks of 4 (0: the old awards)
	g_ICARUSDebug = gi.cvar("g_ICARUSDebug", "0", CVAR_CHEAT);
	g_timescale = gi.cvar("timescale", "1", 0);
	g_npcdebug = gi.cvar("g_npcdebug", "0", 0);
	g_navSafetyChecks = gi.cvar("g_navSafetyChecks", "0", 0);
	// NOTE : I also create this is UI_Init()
	g_subtitles = gi.cvar("g_subtitles", "0", CVAR_ARCHIVE);
	com_buildScript = gi.cvar("com_buildscript", "0", 0);

	g_saberAutoBlocking = gi.cvar("g_saberAutoBlocking", "1", CVAR_ARCHIVE);
	g_cinematicblocking = gi.cvar("g_cinematicblocking", "1", CVAR_ARCHIVE); // 1: NPCs in a cutscene / BS_CINEMATIC don't autoblock
	g_saberBreaking = gi.cvar("g_saberBreaking", "2", CVAR_ARCHIVE);
	//must press +block button to do any blocking
	g_saberRealisticCombat = gi.cvar("g_saberMoreRealistic", "1", CVAR_ARCHIVE);
	//makes collision more precise, increases damage
	debug_subdivision = gi.cvar("debug_subdivision", "0", CVAR_ARCHIVE); //debug for dismemberment
	g_dismemberProbabilities = gi.cvar("g_dismemberProbabilities", "1", CVAR_ARCHIVE);
	//0 = ignore probabilities, 1 = use probabilities
	g_saberDamageCapping = gi.cvar("g_saberDamageCapping", "1", CVAR_CHEAT);
	//caps damage of sabers vs players and NPC who use sabers
	g_saberMoveSpeed = gi.cvar("g_saberMoveSpeed", "1", CVAR_ARCHIVE); //how fast you run while attacking with a saber
	g_saberAnimSpeed = gi.cvar("g_saberAnimSpeed", "1", CVAR_ARCHIVE); //how fast saber animations run
	g_saberAutoAim = gi.cvar("g_saberAutoAim", "1", CVAR_ARCHIVE);
	//auto-aims at enemies when not moving or when just running forward
	g_saberNewControlScheme = gi.cvar("g_saberNewControlScheme", "0", CVAR_ARCHIVE);
	//use +forcefocus to pull off all the special moves
	g_debugSaberLock = gi.cvar("g_debugSaberLock", "0", CVAR_CHEAT);
	//just for debugging/development, makes saberlocks happen all the time
	g_saberLockRandomNess = gi.cvar("g_saberLockRandomNess", "1", CVAR_ARCHIVE);
	//just for debugging/development, controls frequency of saberlocks
	g_saberRestrictForce = gi.cvar("g_saberRestrictForce", "0", CVAR_ARCHIVE);
	//restricts certain force powers when using a 2-handed saber or 2 sabers
	g_saberPickuppableDroppedSabers = gi.cvar("g_saberPickuppableDroppedSabers", "0", CVAR_CHEAT);
	//lets you pick up sabers that are dropped

	g_AIsurrender = gi.cvar("g_AIsurrender", "0", CVAR_CHEAT);
	g_numEntities = gi.cvar("g_numEntities", "0", 0);

	g_sentryexplode = gi.cvar("g_sentryexplode", "3", CVAR_ARCHIVE);

	// SS_BLASTER: pistol auto aim half angle (degrees) and range, saberlock charge time (ms),
	// NPC pistol fire out of saber reach: average ms between bursts (0 = off)
	g_saberBlasterAimArc = gi.cvar("g_saberBlasterAimArc", "30", CVAR_ARCHIVE);
	g_saberBlasterAIFire = gi.cvar("g_saberBlasterAIFire", "2000", CVAR_ARCHIVE);
	g_saberBlasterAimRange = gi.cvar("g_saberBlasterAimRange", "4096", CVAR_ARCHIVE);
	g_saberBlasterLockCharge = gi.cvar("g_saberBlasterLockCharge", "1500", CVAR_ARCHIVE);

	gi.cvar("newTotalSecrets", "0", CVAR_ROM);
	gi.cvar_set("newTotalSecrets", "0"); //used to carry over the count from SP_target_secret to ClientBegin

	g_speederControlScheme = gi.cvar("g_speederControlScheme", "2", CVAR_ARCHIVE); //2 is default, 1 is alternate
	g_fighterArcade = gi.cvar("g_fighterArcade", "1", CVAR_ARCHIVE); // (2026-10-13)
	g_fighterTurnScale = gi.cvar("g_fighterTurnScale", "1.6", CVAR_ARCHIVE); // (2026-10-13)
	g_vehicleModernControls = gi.cvar("g_vehicleModernControls", "1", CVAR_ARCHIVE); // (2026-12-12)
	g_speederTurnScale = gi.cvar("g_speederTurnScale", "1", CVAR_ARCHIVE); // (2026-12-12)

	g_char_model = gi.cvar("g_char_model", "jedi_hm", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_transitionSaberFix = gi.cvar("g_transitionSaberFix", "1", CVAR_ARCHIVE); // no empty second saber after a level change (T-pose)
	g_char_skin_head = gi.cvar("g_char_skin_head", "head_a1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_skin_torso = gi.cvar("g_char_skin_torso", "torso_a1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_skin_legs = gi.cvar("g_char_skin_legs", "lower_a1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_red = gi.cvar("g_char_color_red", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_green = gi.cvar("g_char_color_green", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_blue = gi.cvar("g_char_color_blue", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber = gi.cvar("g_saber", "single_1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber2 = gi.cvar("g_saber2", "", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber_color = gi.cvar("g_saber_color", "yellow", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber2_color = gi.cvar("g_saber2_color", "yellow", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saberDarkSideSaberColor = gi.cvar("g_saberDarkSideSaberColor", "0", CVAR_ARCHIVE);
	//when you turn evil, it turns your saber red!

	g_NPCtype = gi.cvar("g_NPCtype", "stormtrooper", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCskin = gi.cvar("g_NPCskin", "default", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCteam = gi.cvar("g_NPCteam", "enemy", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPChealth = gi.cvar("g_NPChealth", "100", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCspawnscript = gi.cvar("g_NPCspawnscript", "spawnscripts/no_follow", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCfleescript = gi.cvar("g_NPCfleescript", "fleescripts/surrender", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCdeathscript = gi.cvar("g_NPCdeathscript", "deathscripts/losehead", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPChead = gi.cvar("g_NPChead", "model_default", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCtorso = gi.cvar("g_NPCtorso", "model_default", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPClegs = gi.cvar("g_NPClegs", "model_default", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCweapon = gi.cvar("g_NPCweapon", "WP_BLASTER", CVAR_ARCHIVE | CVAR_NORESTART);

	g_NPCsaber = gi.cvar("g_NPCsaber", "single_1", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCsabertwo = gi.cvar("g_NPCsabertwo", "single_1", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCsabercolor = gi.cvar("g_NPCsabercolor", "red", CVAR_ARCHIVE | CVAR_NORESTART);
	g_NPCsabertwocolor = gi.cvar("g_NPCsabertwocolor", "red", CVAR_ARCHIVE | CVAR_NORESTART);

	g_darkkorriban = gi.cvar("g_darkkorriban", "0", CVAR_INIT);

	g_broadsword = gi.cvar("broadsword", "1", 0);

	g_allowBunnyhopping = gi.cvar("g_allowBunnyhopping", "0", 0);

	gi.cvar("tier_storyinfo", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	gi.cvar("tiers_complete", "", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);

	gi.cvar("ui_prisonerobj_currtotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	gi.cvar("ui_prisonerobj_maxtotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);

	gi.cvar("g_clearstats", "1", CVAR_ROM | CVAR_NORESTART);

	g_InvertedHolsteredSabers = gi.cvar("g_InvertedHolsteredSabers", "0", CVAR_ARCHIVE);
	//if 1, saber faces up when holstered not down
	g_CannonHolsteredSabers = gi.cvar("g_CannonHolsteredSabers", "1", CVAR_ARCHIVE); //put the sabers in jka mode

	g_noIgniteTwirl = gi.cvar("g_noIgniteTwirl", "1", CVAR_ARCHIVE); //if 1, don't do ignite twirl

	g_SerenityJediEngineMode = gi.cvar("g_SerenityJediEngineMode", "0", CVAR_ARCHIVE); //Alternate saber combat system (default 0 as cgame / ui / MD 8; was "2")
	G_InitSJEModeScope(); // cutscenes and scripted events run with mode 0 (g_active.cpp)

	g_SaberPerfectBlockingTimerMissile = gi.cvar("g_SaberPerfectBlockingTimerMissile", "750", CVAR_ARCHIVE);
	//Alternate saber combat system 3 sec

	g_SaberPerfectBlockingTimerEasy = gi.cvar("g_SaberPerfectBlockingTimerEasy", "500", CVAR_ARCHIVE); // 2026-11-10: one table in SJE + MD 9, SP + MP (500 / 200 / 80, was 250 / 150 / 50)
	//Alternate saber combat system 2 sec
	g_SaberPerfectBlockingTimerNormal = gi.cvar("g_SaberPerfectBlockingTimerNormal", "200", CVAR_ARCHIVE);
	//Alternate saber combat system 1.5 sec
	g_SaberPerfectBlockingTimerHard = gi.cvar("g_SaberPerfectBlockingTimerHard", "80", CVAR_ARCHIVE);
	//Alternate saber combat system 1 sec

	g_SaberAttackSpeedMD = gi.cvar("g_SaberAttackSpeedMD", "0", CVAR_ARCHIVE); //how fast saber animations run

	g_VaderBreath = gi.cvar("g_VaderBreath", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	com_outcast = gi.cvar("com_outcast", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_gundismemberment = gi.cvar("g_gundismemberment", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_update9firststartup = gi.cvar("g_update9firststartup", "1", CVAR_ARCHIVE);

	g_totgfirststartup = gi.cvar("g_totgfirststartup", "1", 0);

	g_allowgunnerbash = gi.cvar("g_allowgunnerbash", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	// Squad tactics: only g_squadAdvancers gunners per target push in, the others hold position (AI_Stormtrooper.cpp)
	g_squadTactics = gi.cvar("g_squadTactics", "1", CVAR_ARCHIVE);
	g_saberTargetLock = gi.cvar("g_saberTargetLock", "0", CVAR_ARCHIVE); // hold block with a saber: the view turns to the enemy nearest the crosshair
	g_vehicleTargetLock = gi.cvar("g_vehicleTargetLock", "0", CVAR_ARCHIVE); // hold block piloting an armed vehicle: it steers gently to the enemy nearest the crosshair
	g_gunTargetLock = gi.cvar("g_gunTargetLock", "0", CVAR_ARCHIVE); // 1: aiming a gun (walk + block), 2: any gun in the hand - the aim is pulled onto the enemy nearest the crosshair (a small arc)
	// NPCs stuck against something on the way climb / jump onto it or go round it (NPC_ObstacleClimb) (DH 2026-11-12)
	g_obstacleClimb = gi.cvar("g_obstacleClimb", "1", CVAR_ARCHIVE);
	g_squadAdvancers = gi.cvar("g_squadAdvancers", "2", CVAR_ARCHIVE);
	g_squadDebug = gi.cvar("g_squadDebug", "0", 0); // 1: print each squad's roles once a second
	g_squadCommandCooldown = gi.cvar("g_squadCommandCooldown", "60", CVAR_ARCHIVE); // seconds between two orders on the same target
	g_squadWoundedHealth = gi.cvar("g_squadWoundedHealth", "20", CVAR_ARCHIVE); // percent health at which an enemy keeps a safe distance (0 = off)
	// gunner NPCs count their shots and stop to reload when the clip is empty: reload anim + sound, duck or run to
	// cover, a callout (DH 2026-11-02, the SJE AI port). 0 = the old endless fire
	g_aiReload = gi.cvar("g_aiReload", "1", CVAR_ARCHIVE | CVAR_NORESTART);
	g_aiClipScale = gi.cvar("g_aiClipScale", "1", CVAR_ARCHIVE | CVAR_NORESTART);

	g_noAutoFollow = gi.cvar("g_noAutoFollow", "0", CVAR_ARCHIVE);

	g_AllowLedgeGrab = gi.cvar("g_allowledgegrab", "1", CVAR_ARCHIVE);
	g_ledgeGrabMinAir = gi.cvar("g_ledgeGrabMinAir", "16", CVAR_ARCHIVE); // a ledge is grabbed only with the feet this high off the floor (DH 2026-10-26; 0 = old)
	g_ledgeGrabModern = gi.cvar("g_ledgeGrabModern", "1", CVAR_ARCHIVE); // 1 = the modern ledge grab (smooth, lands on the top, shimmy stops at the end; DH 2026-12-12), 0 = the old one
	g_ledgeGrabBigSpeed = gi.cvar("g_ledgeGrabBigSpeed", "200", CVAR_ARCHIVE); // modern ledge grab: he meets the ledge this fast or faster (speed into the wall + fall) -> the big grab clip, slower -> the small one; 0 = never the big one
	// internal move locks (no menu entries): 1 = allowed, 0 = turned off
	g_saberscanstickinenemy = gi.cvar("g_saberscanstickinenemy", "0", CVAR_ARCHIVE);
	g_saberscanstickinwall = gi.cvar("g_saberscanstickinwall", "0", CVAR_ARCHIVE);
	g_candojumpdash = gi.cvar("g_candojumpdash", "1", CVAR_ARCHIVE);
	g_candodoublejump = gi.cvar("g_candodoublejump", "1", CVAR_ARCHIVE);

	in_joystick = gi.cvar("in_joystick", "0", CVAR_ARCHIVE_ND | CVAR_LATCH);

	g_AllowReload = gi.cvar("g_AllowReload", "1", CVAR_ARCHIVE | CVAR_NORESTART);

	com_freeMelee = gi.cvar("com_freeMelee", "1", CVAR_ARCHIVE | CVAR_NORESTART);

	g_allowdualpistols = gi.cvar("g_allowdualpistols", "0", CVAR_ARCHIVE | CVAR_NORESTART);

	g_Bloodmist = gi.cvar("g_Bloodmist", "1", CVAR_ARCHIVE);

	g_Weather = gi.cvar("r_weather", "0", CVAR_ARCHIVE);

	g_allowAlignmentChange = gi.cvar("g_allowAlignmentChange", "0", CVAR_ARCHIVE | CVAR_NORESTART);

	g_AllowMawKick = gi.cvar("g_allowmawkick", "0", CVAR_ARCHIVE | CVAR_NORESTART); //maw has no legs

	g_IsSaberDoingAttackDamage = gi.cvar("g_IsSaberDoingAttackDamage", "0", CVAR_ARCHIVE);

	g_DebugSaberCombat = gi.cvar("g_DebugSaberCombat", "0", CVAR_ARCHIVE);

	g_lightningdamage = gi.cvar("g_lightningdamage", "0", CVAR_ARCHIVE);

	g_AllowWeaponDropping = gi.cvar("g_AllowWeaponDropping", "1", CVAR_ARCHIVE);

	g_WeaponRemovalTime = gi.cvar("g_WeaponRemovalTime", "10", CVAR_ARCHIVE);
	//number of seconds weapons stick around for, at least... 0 = never go away

	g_IconBackgroundSlow = gi.cvar("g_iconbackgroundslow", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_allowcallout = gi.cvar("g_allowattackorder", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_remove_unused_weapons = gi.cvar("g_removedroppedweapons", "0", CVAR_ARCHIVE);

	g_allowslipping = gi.cvar("g_allowslipping", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_npcQuickGetUp = gi.cvar("g_npcQuickGetUp", "1", CVAR_ARCHIVE);

	g_RealisticBlockingMode = gi.cvar("g_RealisticBlockingMode", "0", CVAR_ARCHIVE); //Alternate saber combat system

	g_debugFatigueBars = gi.cvar("cg_drawfatiguepointbar", "0", CVAR_ARCHIVE);

	g_AdvancedWeaponPickup = gi.cvar("g_AdvancedWeaponPickup", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_Advancedaitalk = gi.cvar("g_Advancedaitalk", "1", CVAR_ARCHIVE);

	com_kotor = gi.cvar("com_kotor", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_attackskill = gi.cvar("g_attackskill", "3", CVAR_ARCHIVE);

	g_npcSpecialAttackFreq = gi.cvar("g_npcSpecialAttackFreq", "1.0", CVAR_ARCHIVE);

	g_saberLockCinematicCamera = gi.cvar("g_saberLockCinematicCamera", "0", CVAR_ARCHIVE);

	g_AimingCinematicCamera = gi.cvar("g_AimingCinematicCamera", "1", CVAR_ARCHIVE);

	g_ffamode = gi.cvar("g_ffamode", "0", CVAR_ARCHIVE);

	g_SaberBounceOnWalls = gi.cvar("g_saberbounceonwalls", "0", CVAR_ARCHIVE);

	// saber combat refinement (2026-11-09), g_SerenityJediEngineMode 2 only
	g_saberPerfectParry = gi.cvar("g_saberPerfectParry", "1", CVAR_ARCHIVE);
	g_saberHitConfirm = gi.cvar("g_saberHitConfirm", "0", CVAR_ARCHIVE);
	g_saberAIAdapt = gi.cvar("g_saberAIAdapt", "1", CVAR_ARCHIVE);
	// 2026-11-23: the AI cvars of changelog 473-485 are read through local gi.cvar getters; register them here as well,
	// so they exist with their defaults (and the setup menu shows them) from the start of the game
	gi.cvar("g_npcEvasionFix", "1", CVAR_ARCHIVE);
	gi.cvar("g_saberAITurtleBreak", "1", CVAR_ARCHIVE);
	gi.cvar("g_saberAISpamPunish", "1", CVAR_ARCHIVE);
	gi.cvar("g_saberAIFinisher", "1", CVAR_ARCHIVE);
	gi.cvar("g_saberAIAdaptTypes", "1", CVAR_ARCHIVE);
	gi.cvar("g_saberAIRhythm", "1", CVAR_ARCHIVE);
	gi.cvar("g_squadCasualtyReact", "1", CVAR_ARCHIVE);
	gi.cvar("g_npcReactionDelay", "1", CVAR_ARCHIVE);
	gi.cvar("g_npcLastKnownSearch", "1", CVAR_ARCHIVE);
	gi.cvar("g_npcDangerAvoid", "1", CVAR_ARCHIVE);
	gi.cvar("g_allyTactics", "1", CVAR_ARCHIVE);
	gi.cvar("g_dynamicDifficulty", "0", CVAR_ARCHIVE);
	gi.cvar("g_dynamicDifficultyDebug", "0", 0);
	g_saberAIRecover = gi.cvar("g_saberAIRecover", "1", CVAR_ARCHIVE);
	g_saberAITactics = gi.cvar("g_saberAITactics", "1", CVAR_ARCHIVE);
	g_saberNPCBlockBox = gi.cvar("g_saberNPCBlockBox", "1", CVAR_ARCHIVE);
	g_saberAIDefend = gi.cvar("g_saberAIDefend", "1", CVAR_ARCHIVE);
	g_saberClashParry = gi.cvar("g_saberClashParry", "1", CVAR_ARCHIVE); // clash-run parry ramp for saber NPCs
	g_saberClashParryStep = gi.cvar("g_saberClashParryStep", "5", CVAR_ARCHIVE); // % parry chance per clash in the run
	g_saberClashParryMax = gi.cvar("g_saberClashParryMax", "75", CVAR_ARCHIVE); // % cap
	g_saberAIStabDown = gi.cvar("g_saberAIStabDown", "1", CVAR_ARCHIVE);
	g_saberAIDFA = gi.cvar("g_saberAIDFA", "1", CVAR_ARCHIVE);
	g_saberAIBlaster = gi.cvar("g_saberAIBlaster", "1", CVAR_ARCHIVE);

	g_SaberMustReturn = gi.cvar("g_sabermustreturn", "0", CVAR_ARCHIVE);

	com_rend2 = gi.cvar("com_rend2", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_overpoweredsaberthrow = gi.cvar("g_overpoweredsaberthrow", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_autoHealthRegen = gi.cvar("g_autoHealthRegen", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_allowSuperSaberLockBreaks = gi.cvar("g_allowSuperSaberLockBreaks", "1", CVAR_ARCHIVE);

	g_AllowWeather = gi.cvar("g_AllowWeather", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	r_AdvancedsurfaceSprites = gi.cvar("r_advancedlod", "1", CVAR_ARCHIVE | CVAR_SAVEGAME);

	g_debugItems = gi.cvar("g_debugItems", "0", CVAR_CHEAT);
	g_fixJOItems = gi.cvar("g_fixJOItems", "1", CVAR_ARCHIVE);

	g_npc_is_smart = gi.cvar("g_npc_is_smart", "1", CVAR_ARCHIVE | CVAR_SAVEGAME);
	g_npc_is_smart_range = gi.cvar("g_npc_is_smart_range", "3500", CVAR_ARCHIVE);

	g_jkoeffects = gi.cvar("cg_outcastpusheffect", "1", CVAR_ARCHIVE);

	g_HitTracking = gi.cvar("g_HitTracking", "0", CVAR_ARCHIVE);

	// CVAR_SAVEGAME: a save remembers both choices and loading it puts them back (before the map and its models
	// load), so a save made with the Master style still loads with it after a restart or an Update 9 session.
	g_ActivateAnimationStyleSetting = gi.cvar("g_activateanimationstyle", "0", CVAR_ARCHIVE | CVAR_SAVEGAME);
	g_ActivateAnimationStyle = gi.cvar(MD_ANIMSTYLE_ACTIVE_CVAR, "0", CVAR_ROM); // set by G_LatchAnimationStyle
	g_PlayerAnimationStyle = gi.cvar("g_playeranimationstyle", "default", CVAR_ARCHIVE | CVAR_SAVEGAME);
	md_update = gi.cvar("md_update", "9", CVAR_ROM); // default 9 so a start without the main menu (devmap) is Update 9 too
	// CVAR_INIT will be used for release, but CVAR_ARCHIVE will be used for testing and development.
	//This is to allow the user to change the animation style without having to restart the game.

	g_AnimationStyle = gi.cvar("g_animationstyle", "0", CVAR_ARCHIVE | CVAR_SAVEGAME); //Alternate animationstyle

	g_AllowSmashDown = gi.cvar("g_allowsmashdown", "1", CVAR_ARCHIVE);

	g_NPCAnimationStyle = gi.cvar("g_npcanimationstyle", "1", CVAR_ROM);
}

/*
============
InitGame

============
*/

// I'm just declaring a global here which I need to get at in NAV_GenerateSquadPaths for deciding if pre-calc'd
//	data is valid, and this saves changing the proto of G_SpawnEntitiesFromString() to include a checksum param which
//	may get changed anyway if a new nav system is ever used. This way saves messing with g_local.h each time -slc
int giMapChecksum;
SavedGameJustLoaded_e g_eSavedGameJustLoaded;
qboolean g_qbLoadTransition = qfalse;
extern void WP_RepulseClearPending();
extern void G_FighterRoute_Load();

void G_RagFallClear();

extern void G_LimbBodyReset(); // g_combat.cpp (g_limbbody.h): no cut-off part is a body yet
extern void G_ThingsReset(); // g_things.cpp: no thing is held or in motion yet

static void InitGame(const char* mapname, const char* spawntarget, const int checkSum, const char* entities,
	const int levelTime,
	const int randomSeed, const int globalTime, const SavedGameJustLoaded_e e_saved_game_just_loaded,
	const qboolean qbLoadTransition)
{
	//rww - default this to 0, we will auto-set it to 1 if we run into a terrain ent
	gi.cvar_set("RMG", "0");

	g_bCollidableRoffs = qfalse;

	giMapChecksum = checkSum;
	g_eSavedGameJustLoaded = e_saved_game_just_loaded;
	G_ForgetPlayerStandIns();
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		G_ForceCrushForget(i); // (g_combat.cpp: the last level's)
	}
	g_qbLoadTransition = qbLoadTransition;

	gi.Printf("------- Game Initialization -------\n");
	gi.Printf("gamename: %s\n", GAMEVERSION);
	gi.Printf("gamedate: %s\n", SOURCE_DATE);

	srand(randomSeed);

	G_InitCvars();
	WP_RepulseClearPending(); // per-entity Repulse blasts / saber relights of the last level or game
	G_RagFallClear(); // the knocked down who lay as ragdolls in the last level or game
	G_EnforceUpdateSettings();
	G_LatchAnimationStyle(); // before any model or animation.cfg of this map is loaded
	g_playerAnimStyleApplied = qfalse; // give the player g_PlayerAnimationStyle again once spawned

	G_InitMemory();

	// set some level globals
	memset(&level, 0, sizeof level);
	level.time = levelTime;
	level.globalTime = globalTime;
	Q_strncpyz(level.mapname, mapname, sizeof level.mapname);
	if (spawntarget != nullptr && spawntarget[0])
	{
		Q_strncpyz(level.spawntarget, spawntarget, sizeof level.spawntarget);
	}
	else
	{
		level.spawntarget[0] = 0;
	}

	G_InitWorldSession();

	// initialize all entities for this game
	memset(g_entities, 0, MAX_GENTITIES * sizeof g_entities[0]);
	globals.gentities = g_entities;
	ClearAllInUse();
	// initialize all clients for this game
	level.maxclients = 1;
	level.clients = static_cast<gclient_t*>(G_Alloc(level.maxclients * sizeof level.clients[0]));
	memset(level.clients, 0, level.maxclients * sizeof level.clients[0]);

	// set client fields on player
	g_entities[0].client = level.clients;

	// always leave room for the max number of clients,
	// even if they aren't all used, so numbers inside that
	// range are NEVER anything but clients
	globals.num_entities = MAX_CLIENTS;

	//Load sabers.cfg data
	WP_SaberLoadParms();
	//Set up NPC init data
	{
		G_LimbBodyReset();
		G_ThingsReset();
	}
	NPC_InitGame();
	G_Pazaak_Init();

	TIMER_Clear();
	Rail_Reset();
	Troop_Reset();
	Pilot_Reset();

	IT_LoadItemParms();

	IT_LoadWeatherParms();

	ClearRegisteredItems();

	// clear out old nav info, attempt to load from file
	NAV::LoadFromFile(level.mapname, giMapChecksum);

	// parse the key/value pairs and spawn gentities
	G_SpawnEntitiesFromString(entities);

	// general initialization
	G_FindTeams();

	gi.Printf("-----------------------------------\n");

	Rail_Initialize();
	Troop_Initialize();
	G_FighterRoute_Load(); // the ships' route on an MP space map (AI_Fighter.cpp)

	player = &g_entities[0];

	//Init dynamic music
	level.dmState = DM_EXPLORE;
	level.dmDebounceTime = 0;
	level.dmBeatTime = 0;

	level.curAlertID = 1; //0 is default for lastAlertEvent, so...
	eventClearTime = 0;
}

/*
=================
ShutdownGame
=================
*/
static void ShutdownGame()
{
	// write all the client session data so we can get it back
	G_WriteSessionData();

	// Destroy the Game Interface.
	IGameInterface::Destroy();

	// Shut ICARUS down.
	IIcarusInterface::DestroyIcarus();

	// Destroy the Game Interface again.  Only way to really free everything.
	IGameInterface::Destroy();

	TAG_Init(); //Clear the reference tags
	/*
	Ghoul2 Insert Start
	*/
	for (auto& g_entitie : g_entities)
	{
		gi.G2API_CleanGhoul2Models(g_entitie.ghoul2);
	}
	/*
Ghoul2 Insert End
*/
	G_ASPreCacheFree();
	MDP_Stop(); // (the things' physics world: shared/game/md_physics.cpp)
}

//===================================================================

static void G_Cvar_Create(const char* var_name, const char* var_value, const int flags)
{
	gi.cvar(var_name, var_value, flags);
}

//BEGIN GAMESIDE RMG
qboolean G_ParseSpawnVars(const char** data);
void G_SpawnGEntityFromSpawnVars();

static void G_GameSpawnRMGEntity(const char* s)
{
	if (G_ParseSpawnVars(&s))
	{
		G_SpawnGEntityFromSpawnVars();
	}
}

//END GAMESIDE RMG

/*
=================
GetGameAPI

Returns a pointer to the structure with all entry points
and global variables
=================
*/
extern int PM_ValidateAnimRange(int startFrame, int endFrame, float animSpeed);

#ifndef _WIN32
extern "C"
{
	using __cxa_atexit_func_t = void (*)(void*);
	extern int __cxa_atexit(__cxa_atexit_func_t func, void* arg, void* dso);
}
#endif

// Runs before any static destructor on module teardown (library unload or
// process exit): static destructors are registered at load time, this one is
// registered below in GetGameAPI, so LIFO ordering puts it first. It marks
// the engine as unavailable so Ghoul2 cleanup in static destructors (e.g.
// the g_entities array) cannot call into an already-unloaded renderer.
#ifdef _WIN32
static void GameModuleMarkTeardown()
#else
static void GameModuleMarkTeardown(void*)
#endif
{
	g_ghoul2EngineTeardown = true;
}

extern "C" Q_EXPORT game_export_t* QDECL GetGameAPI(const game_import_t* import)
{
	gameinfo_import_t gameinfo_import{};

	gi = *import;

#ifdef _WIN32
	atexit(GameModuleMarkTeardown);
#else
	__cxa_atexit(GameModuleMarkTeardown, nullptr, &__dso_handle);
#endif

	globals.apiversion = GAME_API_VERSION;
	globals.Init = InitGame;
	globals.Shutdown = ShutdownGame;

	globals.WriteLevel = WriteLevel;
	globals.ReadLevel = ReadLevel;
	globals.GameAllowedToSaveHere = GameAllowedToSaveHere;

	globals.ClientThink = ClientThink;
	globals.ClientConnect = ClientConnect;
	globals.client_userinfo_changed = client_userinfo_changed;
	globals.ClientDisconnect = ClientDisconnect;
	globals.ClientBegin = ClientBegin;
	globals.ClientCommand = ClientCommand;

	globals.RunFrame = G_RunFrame;
	globals.ConnectNavs = G_ConnectNavs;

	globals.ConsoleCommand = ConsoleCommand;

	globals.GameSpawnRMGEntity = G_GameSpawnRMGEntity;

	globals.gentitySize = sizeof(gentity_t);

	gameinfo_import.FS_FOpenFile = gi.FS_FOpenFile;
	gameinfo_import.FS_Read = gi.FS_Read;
	gameinfo_import.FS_FCloseFile = gi.FS_FCloseFile;
	gameinfo_import.Cvar_Set = gi.cvar_set;
	gameinfo_import.Cvar_VariableStringBuffer = gi.Cvar_VariableStringBuffer;
	gameinfo_import.Cvar_Create = G_Cvar_Create;

	GI_Init();

	return &globals;
}

void QDECL G_Error(const char* fmt, ...)
{
	va_list argptr = {};
	char text[1024] = {};

	va_start(argptr, fmt);
	Q_vsnprintf(text, sizeof text, fmt, argptr);
	va_end(argptr);

	gi.Error(ERR_DROP, "%s", text);
}

/*
-------------------------
Com_Error
-------------------------
*/

void Com_Error(const int level, const char* error, ...)
{
	va_list argptr = {};
	char text[1024] = {};

	va_start(argptr, error);
	Q_vsnprintf(text, sizeof text, error, argptr);
	va_end(argptr);

	gi.Error(level, "%s", text);
}

/*
-------------------------
Com_Printf
-------------------------
*/

void Com_Printf(const char* msg, ...)
{
	va_list argptr = {};
	char text[1024] = {};

	va_start(argptr, msg);
	Q_vsnprintf(text, sizeof text, msg, argptr);
	va_end(argptr);

	gi.Printf("%s", text);
}

/*
========================================================================

MAP CHANGING

========================================================================
*/

/*
========================================================================

FUNCTIONS CALLED EVERY FRAME

========================================================================
*/

static void G_CheckTasksCompleted(gentity_t* ent)
{
	if (Q3_TaskIDPending(ent, TID_CHAN_VOICE))
	{
		if (!gi.VoiceVolume[ent->s.number])
		{
			//not playing a voice sound
			//return task_complete
			Q3_TaskIDComplete(ent, TID_CHAN_VOICE);
		}
	}

	if (Q3_TaskIDPending(ent, TID_LOCATION))
	{
		const char* currentLoc = G_GetLocationForEnt(ent);

		if (currentLoc && currentLoc[0] && Q_stricmp(ent->message, currentLoc) == 0)
		{
			//we're in the desired location
			Q3_TaskIDComplete(ent, TID_LOCATION);
		}
		//FIXME: else see if were in other trigger_locations?
	}
}

static void G_CheckSpecialPersistentEvents(gentity_t* ent)
{
	//special-case alerts that would be a pain in the ass to have the ent's think funcs generate
	if (ent == nullptr)
	{
		return;
	}
	if (ent->s.eType == ET_MISSILE && ent->s.weapon == WP_THERMAL && ent->s.pos.trType == TR_STATIONARY)
	{
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
			//events were just cleared out so add me again
			AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DANGER);
		}
	}
	if (ent->forcePushTime >= level.time)
	{
		//being pushed
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
			//events were just cleared out so add me again
			//NOTE: presumes the player did the pushing, this is not always true, but shouldn't really matter?
			if (ent->item && ent->item->giTag == INV_SECURITY_KEY)
			{
				AddSightEvent(player, ent->currentOrigin, 128, AEL_DISCOVERED); //security keys are more important
			}
			else
			{
				AddSightEvent(player, ent->currentOrigin, 128, AEL_SUSPICIOUS);
				//hmm... or should this always be discovered?
			}
		}
	}
	if (ent->contents == CONTENTS_LIGHTSABER && !Q_stricmp("lightsaber", ent->classname))
	{
		//lightsaber
		if (ent->owner && ent->owner->client)
		{
			if (ent->owner->client->ps.SaberLength() > 0)
			{
				//it's on
				//sight event
				AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED);
			}
		}
	}
}

/*
=============
G_RunThink

Runs thinking code for this frame if necessary
=============
*/
void G_RunThink(gentity_t* ent)
{
	if (ent->nextthink <= 0 || ent->nextthink > level.time)
	{
		goto runicarus;
	}

	ent->nextthink = 0;
	if (ent->e_ThinkFunc == thinkF_NULL) // actually you don't need this since I check for it in the next function -slc
	{
		goto runicarus;
	}

	GEntity_ThinkFunc(ent);

runicarus:
	if (ent->inuse) // GEntity_ThinkFunc( ent ) can have freed up this ent if it was a type flier_child (stasis1 crash)
	{
		if (ent->NPC == nullptr)
		{
			if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
			{
				IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
			}
		}
	}
}

/*
-------------------------
G_Animate
-------------------------
*/

static void G_Animate(gentity_t* self)
{
	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		return;
	}
	if (self->s.frame == self->endFrame)
	{
		if (self->svFlags & SVF_ANIMATING)
		{
			// ghoul2 requires some extra checks to see if the animation is done since it doesn't set the current frame directly
			if (self->ghoul2.size())
			{
				float frame = 0.0f, junk2 = 0.0f;
				int junk = 0;

				// I guess query ghoul2 to find out what the current frame is and see if we are done.
				gi.G2API_GetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone,
					cg.time ? cg.time : level.time, &frame, &junk, &junk, &junk, &junk2,
					nullptr);

				// It NEVER seems to get to what you'd think the last frame would be, so I'm doing this to try and catch when the animation has stopped
				if (frame + 1 >= self->endFrame)
				{
					self->svFlags &= ~SVF_ANIMATING;
					Q3_TaskIDComplete(self, TID_ANIM_BOTH);
				}
			}
			else // not ghoul2
			{
				if (self->loopAnim)
				{
					self->s.frame = self->startFrame;
				}
				else
				{
					self->svFlags &= ~SVF_ANIMATING;
				}

				//Finished sequence - FIXME: only do this once even on looping anims?
				Q3_TaskIDComplete(self, TID_ANIM_BOTH);
			}
		}
		return;
	}

	self->svFlags |= SVF_ANIMATING;

	// With ghoul2, we'll just set the desired start and end frame and let it do it's thing.
	if (self->ghoul2.size())
	{
		self->s.frame = self->endFrame;

		gi.G2API_SetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone,
			self->startFrame, self->endFrame, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, -1, -1);
		return;
	}

	if (self->startFrame < self->endFrame)
	{
		if (self->s.frame < self->startFrame || self->s.frame > self->endFrame)
		{
			self->s.frame = self->startFrame;
		}
		else
		{
			self->s.frame++;
		}
	}
	else if (self->startFrame > self->endFrame)
	{
		if (self->s.frame > self->startFrame || self->s.frame < self->endFrame)
		{
			self->s.frame = self->startFrame;
		}
		else
		{
			self->s.frame--;
		}
	}
	else
	{
		self->s.frame = self->endFrame;
	}
}

/*
-------------------------
ResetTeamCounters
-------------------------
*/

/*
void ResetTeamCounters( void )
{
	//clear team enemy counters
	for ( int team = TEAM_FREE; team < TEAM_NUM_TEAMS; team++ )
	{
		teamEnemyCount[team] = 0;
		teamCount[team] = 0;
	}
}
*/

/*
-------------------------
UpdateTeamCounters
-------------------------
*/
/*
void UpdateTeamCounters( gentity_t *ent )
{
	if ( !ent->NPC )
	{
		return;
	}
	if ( !ent->client )
	{
		return;
	}
	if ( ent->health <= 0 )
	{
		return;
	}
	if ( (ent->s.eFlags&EF_NODRAW) )
	{
		return;
	}
	if ( ent->client->playerTeam == TEAM_FREE )
	{
		return;
	}
	//this is an NPC who is alive and visible and is on a specific team

	teamCount[ent->client->playerTeam]++;
	if ( !ent->enemy )
	{
		return;
	}

	//ent has an enemy
	if ( !ent->enemy->client )
	{//enemy is a normal ent
		if ( ent->noDamageTeam == ent->client->playerTeam )
		{//it's on my team, don't count it as an enemy
			return;
		}
	}
	else
	{//enemy is another NPC/player
		if ( ent->enemy->client->playerTeam == ent->client->playerTeam)
		{//enemy is on the same team, don't count it as an enemy
			return;
		}
	}

	//ent's enemy is not on the same team
	teamLastEnemyTime[ent->client->playerTeam] = level.time;
	teamEnemyCount[ent->client->playerTeam]++;
}
*/
void G_PlayerGuiltDeath()
{
	if (player && player->client)
	{
		//simulate death
		player->client->ps.stats[STAT_HEALTH] = 0;
		//turn off saber
		if (player->client->ps.weapon == WP_SABER && player->client->ps.SaberActive())
		{
			G_SoundIndexOnEnt(player, CHAN_WEAPON, player->client->ps.saber[0].soundOff);
			player->client->ps.SaberDeactivate();
		}
		//play the "what have I done?!" anim
		NPC_SetAnim(player, SETANIM_BOTH, BOTH_FORCEHEAL_START, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		player->client->ps.legsAnimTimer = player->client->ps.torsoAnimTimer = -1;
		//look at yourself
		player->client->ps.stats[STAT_DEAD_YAW] = player->client->ps.viewangles[YAW] + 180;
	}
}

extern void NPC_SetAnim(gentity_t* ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend);
extern void G_MakeTeamVulnerable();
int killPlayerTimer = 0;

static void G_CheckEndLevelTimers(gentity_t* ent)
{
	if (killPlayerTimer && level.time > killPlayerTimer)
	{
		killPlayerTimer = 0;
		ent->health = 0;
		if (ent->client && ent->client->ps.stats[STAT_HEALTH] > 0)
		{
			G_PlayerGuiltDeath();
			//cg.missionStatusShow = qtrue;
			statusTextIndex = MISSIONFAILED_TURNED;
			//denounce respawn time
			ent->client->respawnTime = level.time + 2000;
			//stop all scripts
			stop_icarus = qtrue;
			//make the team killable
			G_MakeTeamVulnerable();
		}
	}
}

//rww - RAGDOLL_BEGIN
class CGameRagDollUpdateParams final : public CRagDollUpdateParams
{
public:
	CGameRagDollUpdateParams()
	{
		// Initialize effector accumulation vector
		effectorTotal[0] = 0.0f;
		effectorTotal[1] = 0.0f;
		effectorTotal[2] = 0.0f;

		// No effector data yet
		hasEffectorData = qfalse;
	}

	void EffectorCollision(const SRagDollEffectorCollision& data) override
	{
		vec3_t effectorPosDif = {};

		if (data.useTracePlane)
		{
			constexpr float magicFactor42 = 64.0f;
			VectorScale(data.tr.plane.normal, magicFactor42, effectorPosDif);
		}
		else
		{
			const gentity_t* thisguy = &g_entities[me];

			if (thisguy && thisguy->client)
			{
				VectorSubtract(thisguy->client->ps.origin, data.effectorPosition, effectorPosDif);
			}
			else
			{
				return;
			}
		}

		VectorAdd(effectorTotal, effectorPosDif, effectorTotal);

		hasEffectorData = qtrue;
	}

	void RagDollBegin() override
	{}

	void RagDollSettled() override
	{}

	void Collision() override
	{
		// collision occurred; ragdoll system will handle RP_DEATH_COLLISION soon
	}

#ifdef _DEBUG
	void DebugLine(vec3_t p1, vec3_t p2, const int color, const bool bbox) override
	{
		if (!bbox)
		{
			CG_TestLine(p1, p2, 50, color, 1);
		}
	}
#endif

public:
	vec3_t effectorTotal;
	qboolean hasEffectorData;
};

//list of valid ragdoll effectors
static const char* g_effectorStringTable[] =
{
	//commented out the ones I don't want dragging to affect
	//	"thoracic",
	//	"rhand",
	"lhand",
	"rtibia",
	"ltibia",
	"rtalus",
	"ltalus",
	//	"rradiusX",
	"lradiusX",
	"rfemurX",
	"lfemurX",
	//	"ceyebrow",
	nullptr //always terminate
};

extern qboolean g_standard_humanoid(gentity_t* self);
extern void PM_SetTorsoAnimTimer(gentity_t* ent, int* torso_anim_timer, int time);
extern void PM_SetLegsAnimTimer(gentity_t* ent, int* legs_anim_timer, int time);
extern qboolean G_ReleaseEntity(const gentity_t* grabber);

extern qboolean G_JoltRagged(const gentity_t* ent);
extern qboolean G_JoltRagLed(const gentity_t* ent);

static void G_BodyDragUpdate(const gentity_t* ent, const gentity_t* dragger)
{
	vec3_t hand_vec = {};

	assert(ent && ent->inuse && ent->client && ent->ghoul2.size() &&
		dragger && dragger->inuse && dragger->client && dragger->ghoul2.size());

	if (G_JoltRagged(ent))
	{
		return; // a ragdoll of the physics world hangs on its hand at his and lets go itself (g_ragphys.cpp)
	}
	VectorSubtract(dragger->client->renderInfo.handRPoint, ent->client->renderInfo.torsoPoint, hand_vec);
	const float handDist = VectorLength(hand_vec);

	if (handDist > 64.0f)
	{
		G_ReleaseEntity(dragger);
	}
	else if (handDist > 12.0f)
	{
		VectorNormalize(hand_vec);
		VectorScale(hand_vec, 256.0f, hand_vec);
		hand_vec[2] = 0;

		//VectorAdd(ent->client->ps.velocity, handVec, ent->client->ps.velocity);
		//VectorCopy(handVec, ent->client->ps.velocity);
		ent->client->ps.velocity[0] = hand_vec[0];
		ent->client->ps.velocity[1] = hand_vec[1];
	}
}

//we want to see which way the pelvis is facing to get a relatively oriented base settling frame
//this is to avoid the arms stretching in opposite directions on the body trying to reach the base
//pose if the pelvis is flipped opposite of the base pose or something -rww
static int G_RagAnimForPositioning(gentity_t* ent)
{
	vec3_t dir = {};
	mdxaBone_t matrix = {};
	assert(ent->client);
	const vec3_t G2Angles = { 0, ent->client->ps.viewangles[YAW], 0 };

	assert(ent->ghoul2.size() > 0);
	assert(ent->crotchBolt > -1);

	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->crotchBolt, &matrix, G2Angles, ent->client->ps.origin,
		cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);
	gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Z, dir);

	if (dir[2] > 0.1f)
	{
		//facing up
		return BOTH_DEADFLOP2;
	}
	//facing down
	return BOTH_DEADFLOP1;
}

static inline qboolean G_RagWantsHumanoidsOnly(CGhoul2Info* ghlInfo)
{
	if (!ghlInfo || !ghlInfo->mModel)
	{
		return qfalse;
	}

	const char* GLAName = gi.G2API_GetGLAName(ghlInfo);
	if (!GLAName)
	{
		return qfalse; // Non‑humanoid or missing GLA (e.g., thrown saber)
	}

	// List of humanoid GLA roots used in the mod
	static const char* humanoidRoots[] =
	{
		"models/players/_humanoid",
		"models/players/JK2anims",
		"models/players/_humanoid_ani",
		"models/players/_humanoid_bdroid",
		"models/players/_humanoid_ben",
		"models/players/_humanoid_cal",
		"models/players/_humanoid_clo",
		"models/players/_humanoid_deka",
		"models/players/_humanoid_df2",
		"models/players/_humanoid_dooku",
		"models/players/_humanoid_galen",
		"models/players/_humanoid_gon",
		"models/players/_humanoid_grievous",
		"models/players/_humanoid_jabba",
		"models/players/_humanoid_jango",
		"models/players/_humanoid_kotor",
		"models/players/_humanoid_luke",
		"models/players/_humanoid_mace",
		"models/players/_humanoid_maul",
		"models/players/_humanoid_md",
		"models/players/_humanoid_melee",
		"models/players/_humanoid_obi",
		"models/players/_humanoid_obi3",
		"models/players/_humanoid_pal",
		"models/players/_humanoid_reb",
		"models/players/_humanoid_ren",
		"models/players/_humanoid_rey",
		"models/players/_humanoid_sbd",
		"models/players/_humanoid_vader",
		"models/players/_humanoid_yoda"
	};

	for (int i = 0; i < ARRAY_LEN(humanoidRoots); i++)
	{
		if (!Q_strncmp(GLAName, humanoidRoots[i], strlen(humanoidRoots[i])))
		{
			return qtrue;
		}
	}

	return qfalse;
}

extern qboolean G_RagDollDisallowedClass(const class_t npc_class);

// rww - game interface for the ragdoll stuff.
// Returns qtrue if the entity is now in a ragdoll state, otherwise qfalse.
// (ported from MP's CG version)
// A corpse held up by force grip (EF_FORCE_GRIPPED, or the player's grip on it)
int g_deathImpulseRagTime[MAX_GENTITIES]; // until when a thrown body starts its ragdoll (G_DeathImpulse, Jace 2026-11-04)

static qboolean G_RagGripped(const gentity_t* ent)
{
	// DH 2026-12-02: Force Grasp holds a body as Force Grip does (the grasped flag; the player's FP_GRASP on the same
	// entity field). Only the grip was known here: a body lifted with Force Grasp kept its ragdoll off and was carried
	// stiff in the pose it lay in.
	if (ent->client->ps.eFlags & (EF_FORCE_GRIPPED | EF_FORCE_GRASPED))
	{
		return qtrue;
	}
	const gentity_t* player = &g_entities[0];
	return static_cast<qboolean>(player->inuse && player->client
		&& player->client->ps.forcePowersActive & (1 << FP_GRIP | 1 << FP_GRASP)
		&& player->client->ps.forceGripEntityNum == ent->s.number);
}

// (g_ragphys.cpp: a ragdoll of the physics world is held up by its head so)
qboolean G_RagHeldUp(const gentity_t* ent)
{
	return ent && ent->client ? G_RagGripped(ent) : qfalse;
}

int G_RagGoneEffectors(const gentity_t* ent);

// ---------------------------------------------------------------------------------------------------------------------
// A HELD BODY SWINGS (DH 2026-12-02; g_ragGripSwing 1, 0 = as before)
// The engine's ragdoll has no momentum, and in the air it keeps a body almost in the pose it lay in: it puts the pelvis
// where the entity is and lets every point it moves by itself fall by a rule of its own. A held body hung over its
// pelvis like a plank. Here points of our own carry the body while it is held: the head goes with the entity - straight
// over where the pelvis hangs at rest -, the pelvis hangs on the head by a stick of the trunk's length and swings as a
// pendulum; knees and ankles hang on the pelvis, elbows and hands on the chest, each on a stick of its bone's length.
// They fall, swing, lose a part each second and are stopped by the world. The engine's ragdoll is left the work it can
// do: it bends the skeleton to our points - the pelvis through the place it is given, every point it moves by itself
// ("effector") as a goal. The cgame draws the body at the place the ragdoll was given (G_RagGripSwingPlace: the
// ragdoll's bones are kept against that place). At rest the pelvis hangs where the engine puts it anyway: the body's
// place is the entity's, and hits and cuts find it. Let go, the body's place goes back to the entity's over
// RAGSWING_BACK_MS and the engine's ragdoll has it again. Not saved: a held body of a loaded game begins again from
// where it hangs.
// ---------------------------------------------------------------------------------------------------------------------
constexpr int RAGSWING_POINTS = 9; // the pelvis; the knees, the ankles, the elbows, the hands (right, left)
constexpr int RAGSWING_BODIES = 8;
constexpr float RAGSWING_STEP = 0.012f; // seconds: the longest step
constexpr float RAGSWING_LEAD_RATE = 8.0f; // per second: how fast the head goes from where it lay to its place over the entity
constexpr float RAGSWING_DRAG = 1.6f; // per second: what a swing loses (the points' way against the head's; a held part: LIMB_HOLD_DRAG)
constexpr float RAGSWING_DRAG_FAST = 150.0f; // ... and as much again for every so many units a second it is fast (a body does not go round and round its head)
constexpr float RAGSWING_RUB = 8.0f; // per second: what a point loses that lies on the world
constexpr float RAGSWING_FAST = 1500.0f; // no point is faster
constexpr float RAGSWING_CHEST = 0.25f; // the chest's place on the way from head to pelvis, if the skeleton does not say
constexpr float RAGSWING_TRUNK = 22.0f; // the least the stick from head to pelvis is long (a body that lies bent)
constexpr float RAGSWING_FIT = 6.0f; // per second: how fast the place the ragdoll is given is set right by its real pelvis
constexpr int RAGSWING_BACK_MS = 300;

struct ragSwing_t
{
	int entNum; // the entity's number + 1; 0: free
	int lastTime; // of the last step
	qboolean has[RAGSWING_POINTS];
	vec3_t head; // where the head is led (world)
	vec3_t headOff; // ... against its place over the entity: where it was when the grip began, going to nothing
	float chestPart; // the chest's place on the way from head to pelvis
	float midPart[4]; // where on its limb the solver's point between two of ours is: the thighs, the forearms (right, left)
	vec3_t pos[RAGSWING_POINTS], vel[RAGSWING_POINTS];
	float len[RAGSWING_POINTS]; // of the stick each point hangs on
	float apart[3]; // the least the knees, the ankles, the elbows are from each other
	vec3_t toOrigin; // the place the ragdoll is given against its pelvis
	// where the ragdoll was put in the last frame: the cgame draws the body there (G_RagGripSwingPlace)
	vec3_t place;
	int placeTime;
	int backTime; // since when it has been let go (0: held)
	vec3_t backGame, backDrawn; // ... and how far its place was from the entity's then (the game's origin, the drawn one)
};
static ragSwing_t s_ragSwing[RAGSWING_BODIES];
static const char* const s_ragSwingBone[RAGSWING_POINTS] = { "pelvis", "rtibia", "ltibia", "rtalus", "ltalus", "rradius", "lradius", "rhand", "lhand" };
// what each point hangs on: a point of ours; -1 the head, -2 the chest
static const signed char s_ragSwingOn[RAGSWING_POINTS] = { -1, 0, 0, 1, 2, -2, -2, 5, 6 };
static const float s_ragSwingSize[RAGSWING_POINTS] = { 5.0f, 3.0f, 3.0f, 3.0f, 3.0f, 2.5f, 2.5f, 2.0f, 2.0f }; // half the box the world stops
// (a point whose bone is beyond a cut is not led: the solver's name for it, G_RagGoneEffectors)
static const int s_ragSwingGone[RAGSWING_POINTS] = { 0, CRagDollParams::RE_RTIBIA, CRagDollParams::RE_LTIBIA, CRagDollParams::RE_RTALUS,
	CRagDollParams::RE_LTALUS, CRagDollParams::RE_RRADIUS, CRagDollParams::RE_LRADIUS, CRagDollParams::RE_RHAND, CRagDollParams::RE_LHAND };

static ragSwing_t* G_RagSwingOf(const gentity_t* ent, const qboolean make)
{
	ragSwing_t* free_one = nullptr;
	for (auto& known : s_ragSwing)
	{
		if (known.entNum == ent->s.number + 1)
		{
			return &known;
		}
		if (!known.entNum && !free_one)
		{
			free_one = &known;
		}
	}
	if (!make)
	{
		return nullptr;
	}
	if (!free_one)
	{
		// (all in use: the one that was stepped longest ago)
		free_one = &s_ragSwing[0];
		for (auto& known : s_ragSwing)
		{
			if (known.lastTime < free_one->lastTime)
			{
				free_one = &known;
			}
		}
	}
	memset(free_one, 0, sizeof(*free_one));
	free_one->entNum = ent->s.number + 1;
	return free_one;
}

static qboolean G_RagSwingBolt(gentity_t* ent, const char* bone, vec3_t ragAngles, vec3_t origin, vec3_t out)
{
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	mdxaBone_t boltMatrix = {};
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &boltMatrix, ragAngles, origin, cg.time ? cg.time : level.time,
		nullptr, ent->s.modelScale);
	vec3_t at = {};
	gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, at);
	VectorCopy(at, out);
	return qtrue;
}

// 'from' holds 'point' by a stick of 'len'
static void G_RagSwingHold(const vec3_t from, vec3_t point, const float len)
{
	vec3_t way = {};
	VectorSubtract(point, from, way);
	const float is = VectorLength(way);
	if (is < 0.01f)
	{
		VectorCopy(from, point);
		point[2] -= len;
	}
	else
	{
		VectorMA(from, len / is, way, point);
	}
}

// two points are no nearer to each other than 'least' ('aside': the way they part if they are in one place)
static void G_RagSwingApart(vec3_t right_one, vec3_t left_one, const float least, const vec3_t aside)
{
	vec3_t way = {};
	VectorSubtract(right_one, left_one, way);
	float is = VectorLength(way);
	if (is >= least)
	{
		return;
	}
	if (is < 0.01f)
	{
		VectorCopy(aside, way);
		is = 1.0f;
	}
	const float each = (least - is) * 0.5f / is;
	VectorMA(right_one, each, way, right_one);
	VectorMA(left_one, -each, way, left_one);
}

// The world stops a point on its way from 'from' to 'to' (a box of 'size'): 'to' becomes where it gets to - along the
// wall or the floor it met, if it met one. qtrue: it met the world. 'anchor': a place that is free (what the point
// hangs on) - a point that is inside the world is taken back to the way from there
static qboolean G_RagSwingWorld(const gentity_t* ent, const vec3_t from, vec3_t to, const float size, const vec3_t anchor)
{
	const vec3_t mins = { -size, -size, -size }, maxs = { size, size, size };
	trace_t tr;
	gi.trace(&tr, from, mins, maxs, to, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.allsolid)
	{
		gi.trace(&tr, anchor, mins, maxs, to, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid)
		{
			return qfalse; // (what it hangs on is inside the world too: left alone)
		}
		VectorCopy(tr.endpos, to);
		return tr.fraction < 1.0f ? qtrue : qfalse;
	}
	if (tr.fraction >= 1.0f)
	{
		return qfalse;
	}
	// the rest of the way, without what goes into the wall
	vec3_t rest = {}, along = {};
	VectorSubtract(to, tr.endpos, rest);
	VectorMA(rest, -DotProduct(rest, tr.plane.normal), tr.plane.normal, rest);
	VectorMA(tr.endpos, 0.1f, tr.plane.normal, to);
	VectorAdd(to, rest, along);
	trace_t slide;
	gi.trace(&slide, to, mins, maxs, along, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (!slide.startsolid && !slide.allsolid)
	{
		VectorCopy(slide.endpos, to);
	}
	return qtrue;
}

// The engine's solver follows goals only as far as its joints' limits and its own pace allow. While a body is held, its
// turn as a whole is free - the root and the pelvis are no joints, and their limits (90 / 45 degrees about the pose it
// lay in) kept a body that lay from hanging - and every joint follows its goals faster. The joints' own limits stay.
// Let go, the pace is the solver's own again; the body's turn stays free (it lands as it comes down: put back into
// its limits, the whole body would jump round in one frame).
static const char* const s_ragSwingJoint[] = { "model_root", "pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cranium",
	"rhumerus", "lhumerus", "rradius", "lradius", "rfemurYZ", "lfemurYZ", "rtibia", "ltibia" };
static void G_RagGripSwingLoose(gentity_t* ent, const qboolean held)
{
	if (held)
	{
		vec3_t low = { -180.0f, -180.0f, -180.0f }, high = { 180.0f, 180.0f, 180.0f };
		gi.G2API_RagPCJConstraint(ent->ghoul2, "model_root", low, high);
		gi.G2API_RagPCJConstraint(ent->ghoul2, "pelvis", low, high);
	}
	// (the solver's pace for a held body's joints: its own is 0.4, a dragged arm's 1.5. Measured on the held body, 1.5
	// against 2.5: the head 10 / 7 units from where it is led at rest, the foot 14 / 8, as smooth; 4 was rougher)
	static cvar_t* pace_cv = nullptr;
	if (!pace_cv)
	{
		pace_cv = gi.cvar("g_ragGripSwingPace", "2.5", 0);
	}
	for (const char* joint : s_ragSwingJoint)
	{
		gi.G2API_RagPCJGradientSpeed(ent->ghoul2, joint, held ? pace_cv->value : 0.0f);
	}
}

// EVERY point of the ragdoll the solver moves by itself ("effector") is given its place from our points. One that has
// no goal falls by the solver's own rule, faster and faster while it meets nothing - and the solver turns the body to
// let them all fall: with only the head, the feet and the hands led, a held body hung head down over its pelvis (the
// chest and the arms outweigh the one head; hidden run ls_b3). 'from' / 'to': a point of ours (0 - 8), 9 the chest,
// 10 the head; 'mid': which of the measured places between the two (-1: at 'to')
struct ragSwingGoal_t
{
	const char* bone;
	int from, to, mid;
};
static const ragSwingGoal_t s_ragSwingGoal[] = {
	{ "ceyebrow", 10, 10, -1 },{ "thoracic", 9, 9, -1 },
	{ "rfemurX", 0, 1, 0 },{ "rtibia", 1, 1, -1 },{ "rtalus", 3, 3, -1 },
	{ "lfemurX", 0, 2, 1 },{ "ltibia", 2, 2, -1 },{ "ltalus", 4, 4, -1 },
	{ "rradiusX", 5, 7, 2 },{ "rhand", 7, 7, -1 },
	{ "lradiusX", 6, 8, 3 },{ "lhand", 8, 8, -1 } };
static void G_RagGripSwingGoals(gentity_t* ent, const ragSwing_t* sw, const qboolean on)
{
	vec3_t at[RAGSWING_POINTS + 2] = {};
	for (int k = 0; k < RAGSWING_POINTS; k++)
	{
		VectorCopy(sw->pos[k], at[k]);
	}
	VectorSubtract(sw->pos[0], sw->head, at[9]);
	VectorMA(sw->head, sw->chestPart, at[9], at[9]);
	VectorCopy(sw->head, at[10]);
	for (const ragSwingGoal_t& goal : s_ragSwingGoal)
	{
		// (a limb that has been cut off is left to the solver)
		if (!on || (goal.to < RAGSWING_POINTS && !sw->has[goal.to]) || (goal.from < RAGSWING_POINTS && !sw->has[goal.from]))
		{
			gi.G2API_RagEffectorGoal(ent->ghoul2, goal.bone, nullptr);
			continue;
		}
		vec3_t way = {}, to = {};
		VectorSubtract(at[goal.to], at[goal.from], way);
		VectorMA(at[goal.from], goal.mid >= 0 ? sw->midPart[goal.mid] : 1.0f, way, to);
		gi.G2API_RagEffectorGoal(ent->ghoul2, goal.bone, to);
	}
}

// where on the way from 'from' to 'to' the point 'at' is (0 - 1, kept inside 'least' - 'most')
static float G_RagSwingPart(const vec3_t from, const vec3_t to, const vec3_t at, const float least, const float most)
{
	vec3_t way = {}, off = {};
	VectorSubtract(to, from, way);
	VectorSubtract(at, from, off);
	const float all = DotProduct(way, way);
	const float part = all > 0.01f ? DotProduct(off, way) / all : 0.5f;
	return part < least ? least : part > most ? most : part;
}

// Called in G_RagDoll before the ragdoll is given its place: 'used_org' is the entity's origin and becomes the place the
// ragdoll is put at (its swinging pelvis, or on its way back after the grip)
static void G_RagGripSwing(gentity_t* ent, vec3_t ragAngles, vec3_t used_org)
{
	static cvar_t* swing_cv = nullptr;
	if (!swing_cv)
	{
		swing_cv = gi.cvar("g_ragGripSwing", "1", CVAR_ARCHIVE);
	}
	gclient_t* cl = ent->client;
	const int now = cg.time ? cg.time : level.time;
	// (from the frame after the grip began: G_RagGripHang has taken the head by then)
	const qboolean held = swing_cv->integer && cl->ragGripHang && G_RagGripped(ent) ? qtrue : qfalse;
	ragSwing_t* sw = G_RagSwingOf(ent, held);
	if (!sw)
	{
		return;
	}
	// the entity's origin as it is drawn: it goes evenly from frame to frame (the game's own goes in the game's steps -
	// a head led by those would be jerked 20 times a second)
	vec3_t drawn_org = {};
	VectorCopy(used_org, drawn_org);
	if (cg.time && ent->s.number >= 0 && ent->s.number < MAX_GENTITIES && cg_entities[ent->s.number].gent == ent)
	{
		VectorCopy(cg_entities[ent->s.number].lerpOrigin, drawn_org);
	}
	if (!held)
	{
		// let go: the goals are taken off, and the body's place goes back to the entity's
		if (!sw->backTime)
		{
			G_RagGripSwingGoals(ent, sw, qfalse);
			G_RagGripSwingLoose(ent, qfalse);
			sw->backTime = now;
			VectorSubtract(sw->place, used_org, sw->backGame);
			VectorSubtract(sw->place, drawn_org, sw->backDrawn);
		}
		const float left = 1.0f - static_cast<float>(now - sw->backTime) / static_cast<float>(RAGSWING_BACK_MS);
		if (left <= 0.0f || now < sw->backTime)
		{
			sw->entNum = 0;
			return;
		}
		VectorMA(used_org, left, sw->backGame, used_org);
		VectorMA(drawn_org, left, sw->backDrawn, sw->place);
		sw->placeTime = now;
		return;
	}

	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	vec3_t chest = {};
	if (sw->backTime || !sw->lastTime || now < sw->lastTime || now - sw->lastTime > 500)
	{
		// the grip has just begun: the points are where the body's joints are DRAWN - its bones against the place it is
		// drawn at (the entity's drawn origin, or still on its way back from an earlier grip) -, the sticks as long as
		// its bones are
		vec3_t start = {};
		VectorCopy(drawn_org, start);
		if (sw->placeTime && now >= sw->placeTime && now - sw->placeTime <= 100)
		{
			VectorCopy(sw->place, start);
		}
		if (!G_RagSwingBolt(ent, "ceyebrow", ragAngles, start, sw->head)
			|| !G_RagSwingBolt(ent, s_ragSwingBone[0], ragAngles, start, sw->pos[0]))
		{
			sw->entNum = 0;
			return;
		}
		sw->has[0] = qtrue;
		for (int k = 1; k < RAGSWING_POINTS; k++)
		{
			sw->has[k] = G_RagSwingBolt(ent, s_ragSwingBone[k], ragAngles, start, sw->pos[k]);
		}
		sw->len[0] = Distance(sw->head, sw->pos[0]);
		sw->len[0] = sw->len[0] < RAGSWING_TRUNK * scale ? RAGSWING_TRUNK * scale : sw->len[0];
		vec3_t joint = {};
		sw->chestPart = G_RagSwingBolt(ent, "thoracic", ragAngles, start, joint)
			? G_RagSwingPart(sw->head, sw->pos[0], joint, 0.1f, 0.6f) : RAGSWING_CHEST;
		VectorSubtract(sw->pos[0], sw->head, chest);
		VectorMA(sw->head, sw->chestPart, chest, chest);
		float hip_off[2] = {}, shoulder_off[2] = {};
		for (int side = 0; side < 2; side++)
		{
			const int knee = 1 + side, ankle = 3 + side, elbow = 5 + side, hand = 7 + side;
			// (the thigh hangs on the hip's joint, beside the pelvis' middle; the upper arm on the shoulder's, beside
			// the chest's: the stick from the middle is as long as the limb hangs from there)
			float bone_len = Distance(sw->pos[0], sw->pos[knee]);
			hip_off[side] = 6.0f * scale;
			if (G_RagSwingBolt(ent, side ? "lfemurYZ" : "rfemurYZ", ragAngles, start, joint))
			{
				hip_off[side] = Distance(sw->pos[0], joint);
				bone_len = Distance(joint, sw->pos[knee]);
			}
			sw->len[knee] = sqrtf(bone_len * bone_len + hip_off[side] * hip_off[side]);
			sw->len[ankle] = Distance(sw->pos[knee], sw->pos[ankle]);
			bone_len = Distance(chest, sw->pos[elbow]);
			shoulder_off[side] = 8.0f * scale;
			if (G_RagSwingBolt(ent, side ? "lhumerus" : "rhumerus", ragAngles, start, joint))
			{
				shoulder_off[side] = Distance(chest, joint);
				bone_len = Distance(joint, sw->pos[elbow]);
			}
			sw->len[elbow] = sqrtf(bone_len * bone_len + shoulder_off[side] * shoulder_off[side]);
			sw->len[hand] = Distance(sw->pos[elbow], sw->pos[hand]);
			sw->midPart[side] = G_RagSwingBolt(ent, side ? "lfemurX" : "rfemurX", ragAngles, start, joint)
				? G_RagSwingPart(sw->pos[0], sw->pos[knee], joint, 0.1f, 0.9f) : 0.5f;
			sw->midPart[2 + side] = G_RagSwingBolt(ent, side ? "lradiusX" : "rradiusX", ragAngles, start, joint)
				? G_RagSwingPart(sw->pos[elbow], sw->pos[hand], joint, 0.1f, 0.9f) : 0.5f;
		}
		for (int k = 1; k < RAGSWING_POINTS; k++)
		{
			sw->len[k] = sw->len[k] < 4.0f * scale ? 4.0f * scale : sw->len[k];
		}
		sw->apart[0] = (hip_off[0] + hip_off[1]) * 0.8f;
		sw->apart[1] = sw->apart[0] * 0.6f;
		sw->apart[2] = (shoulder_off[0] + shoulder_off[1]) * 0.8f;
		VectorSubtract(start, sw->pos[0], sw->toOrigin);
		// (the head's place over the entity: straight over where the pelvis hangs at rest)
		VectorSubtract(drawn_org, sw->toOrigin, joint);
		joint[2] += sw->len[0];
		VectorSubtract(sw->head, joint, sw->headOff);
		// no point begins inside the world (a hand that lies on the floor): taken back to the way from the entity's
		// middle, which is free
		for (int k = 0; k < RAGSWING_POINTS; k++)
		{
			VectorClear(sw->vel[k]);
			if (sw->has[k])
			{
				vec3_t to = {};
				VectorCopy(sw->pos[k], to);
				G_RagSwingWorld(ent, drawn_org, to, s_ragSwingSize[k], drawn_org);
				VectorCopy(to, sw->pos[k]);
			}
		}
		sw->backTime = 0;
		sw->lastTime = now;
	}
	// (a limb that is cut off - before the grip or while the body hangs - is not led: its points go, and those on them)
	{
		const int gone = G_RagGoneEffectors(ent);
		for (int k = 1; k < RAGSWING_POINTS; k++)
		{
			if (sw->has[k] && ((gone & s_ragSwingGone[k]) || (s_ragSwingOn[k] >= 0 && !sw->has[s_ragSwingOn[k]])))
			{
				sw->has[k] = qfalse;
			}
		}
	}
	float dt = static_cast<float>(now - sw->lastTime) * 0.001f;
	dt = dt > 0.05f ? 0.05f : dt;
	sw->lastTime = now;
	if (dt > 0.0f)
	{
		// the place the ragdoll is given is set right by where its pelvis really was in the last frame: the engine's
		// own rule for the pelvis' place is not ours to know
		vec3_t real = {};
		if (G_RagSwingBolt(ent, s_ragSwingBone[0], ragAngles, sw->place, real))
		{
			VectorSubtract(sw->pos[0], real, real);
			const float part = RAGSWING_FIT * dt > 1.0f ? 1.0f : RAGSWING_FIT * dt;
			VectorMA(sw->toOrigin, part, real, sw->toOrigin);
		}
		// the head goes with the entity: its place is straight over where the pelvis hangs at rest (the engine's own
		// place for it under the entity's origin), and it comes there from where it lay when the grip began
		vec3_t goal = {}, head_from = {}, head_way = {}, head_vel = {}, aside = {};
		VectorSubtract(drawn_org, sw->toOrigin, goal);
		goal[2] += sw->len[0];
		const float stays = 1.0f - RAGSWING_LEAD_RATE * dt;
		VectorScale(sw->headOff, stays < 0.0f ? 0.0f : stays, sw->headOff);
		VectorAdd(goal, sw->headOff, goal);
		VectorCopy(sw->head, head_from);
		VectorSubtract(goal, sw->head, head_way);
		VectorScale(head_way, 1.0f / dt, head_vel);
		AngleVectors(ragAngles, nullptr, aside, nullptr);

		const int steps = static_cast<int>(ceilf(dt / RAGSWING_STEP));
		const float h = dt / static_cast<float>(steps);
		const float gravity = cl->ps.gravity > 0 ? static_cast<float>(cl->ps.gravity) : 800.0f;
		for (int step = 0; step < steps; step++)
		{
			vec3_t before[RAGSWING_POINTS] = {};
			VectorMA(head_from, static_cast<float>(step + 1) / static_cast<float>(steps), head_way, sw->head);
			for (int k = 0; k < RAGSWING_POINTS; k++)
			{
				if (!sw->has[k])
				{
					continue;
				}
				VectorCopy(sw->pos[k], before[k]);
				// (what the swing loses: its way against the head's - carried evenly, the body does not trail)
				vec3_t against = {};
				VectorSubtract(sw->vel[k], head_vel, against);
				const float loses = (RAGSWING_DRAG + VectorLength(against) / RAGSWING_DRAG_FAST) * h;
				VectorMA(head_vel, loses < 1.0f ? 1.0f - loses : 0.0f, against, sw->vel[k]);
				sw->vel[k][2] -= gravity * h;
				VectorMA(sw->pos[k], h, sw->vel[k], sw->pos[k]);
			}
			for (int round = 0; round < 3; round++)
			{
				G_RagSwingHold(sw->head, sw->pos[0], sw->len[0]);
				VectorSubtract(sw->pos[0], sw->head, chest);
				VectorMA(sw->head, sw->chestPart, chest, chest);
				for (int k = 1; k < RAGSWING_POINTS; k++)
				{
					if (sw->has[k])
					{
						G_RagSwingHold(s_ragSwingOn[k] == -2 ? chest : sw->pos[s_ragSwingOn[k]], sw->pos[k], sw->len[k]);
					}
				}
				// (legs and arms hang beside each other, not in one place: they all hang on the body's middle here)
				for (int pair = 0; pair < 3; pair++)
				{
					const int right_one = 1 + pair * 2;
					if (sw->has[right_one] && sw->has[right_one + 1])
					{
						G_RagSwingApart(sw->pos[right_one], sw->pos[right_one + 1], sw->apart[pair], aside);
					}
				}
			}
			for (int k = 0; k < RAGSWING_POINTS; k++)
			{
				if (!sw->has[k])
				{
					continue;
				}
				const qboolean met = G_RagSwingWorld(ent, before[k], sw->pos[k], s_ragSwingSize[k],
					s_ragSwingOn[k] == -1 ? sw->head : s_ragSwingOn[k] == -2 ? chest : sw->pos[s_ragSwingOn[k]]);
				VectorSubtract(sw->pos[k], before[k], sw->vel[k]);
				VectorScale(sw->vel[k], 1.0f / h, sw->vel[k]);
				if (met)
				{
					const float keeps = 1.0f - RAGSWING_RUB * h;
					VectorScale(sw->vel[k], keeps < 0.0f ? 0.0f : keeps, sw->vel[k]);
				}
				const float fast = VectorLength(sw->vel[k]);
				if (fast > RAGSWING_FAST)
				{
					VectorScale(sw->vel[k], RAGSWING_FAST / fast, sw->vel[k]);
				}
			}
		}
	}
	VectorAdd(sw->pos[0], sw->toOrigin, sw->place);
	sw->placeTime = now;
	VectorCopy(sw->place, used_org);
	// the ragdoll's step of this frame bends the body to the points
	G_RagGripSwingLoose(ent, qtrue);
	G_RagGripSwingGoals(ent, sw, qtrue);
}

// cg_players.cpp (CG_Player): where a held body's ragdoll was put in this frame - the body is drawn there ('place' comes
// in as the entity's drawn origin). qfalse: it is where the entity is
qboolean G_RagGripSwingPlace(const gentity_t* ent, vec3_t place)
{
	const ragSwing_t* sw = ent && ent->client ? G_RagSwingOf(ent, qfalse) : nullptr;
	const int now = cg.time ? cg.time : level.time;
	if (!sw || !sw->placeTime || now < sw->placeTime || now - sw->placeTime > 100)
	{
		return qfalse;
	}
	VectorCopy(sw->place, place);
	return qtrue;
}

// G_RagGripHang: where the head of a body that swings is led ('head' is left alone if it does not)
static void G_RagGripSwingHead(const gentity_t* ent, vec3_t head)
{
	const ragSwing_t* sw = G_RagSwingOf(ent, qfalse);
	if (sw && !sw->backTime && sw->lastTime)
	{
		VectorCopy(sw->head, head);
	}
}

// A force gripped corpse hangs by the head: the head (the ceyebrow effector) stays where it was when the ragdoll began,
// moving with the grip, and the rest of the body dangles. Released, the head is let go and it falls as a normal ragdoll.
static void G_RagGripHang(gentity_t* ent, vec3_t ragAngles)
{
	gclient_t* cl = ent->client;

	if (!G_RagGripped(ent))
	{
		if (cl->ragGripHang)
		{
			gi.G2API_RagEffectorGoal(ent->ghoul2, "ceyebrow", nullptr);
			gi.G2API_RagForceSolve(ent->ghoul2, qfalse);
			cl->ragGripHang = qfalse;
		}
		return;
	}

	if (!cl->ragGripHang)
	{
		mdxaBone_t boltMatrix = {};
		vec3_t head = {};
		const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "ceyebrow");

		if (bolt < 0)
		{
			return;
		}
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &boltMatrix, ragAngles, cl->ps.origin,
			cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, head);
		VectorSubtract(head, cl->ps.origin, cl->ragGripHead);
		cl->ragGripHang = qtrue;
	}

	vec3_t goal = {};
	VectorAdd(cl->ps.origin, cl->ragGripHead, goal);
	G_RagGripSwingHead(ent, goal); // DH 2026-12-02: a body that swings - the head is where the swing leads it
	gi.G2API_RagEffectorGoal(ent->ghoul2, "ceyebrow", goal);
	gi.G2API_RagForceSolve(ent->ghoul2, qtrue);
}

extern qboolean WP_SaberBodyNoCut(const gentity_t* body);

// DH 2026-11-30: the ragdoll's collision points (effectors) that lie beyond this body's cuts - a limb that has been cut
// off is not drawn any more, but the body still lay on it. By the cut slot of each saber slice (the far side of the
// cut is gone) and by the classic dismemberment's locationDamage. Named to the solver with RP_DISABLE_EFFECTORS.
extern qboolean G_SaberSliceBoneModes(gentity_t* ent, int cut, const char* const* bones, int count, signed char* modes); // g_combat.cpp
int G_RagGoneEffectors(const gentity_t* ent)
{
	constexpr int head = CRagDollParams::RE_CRANIUM | CRagDollParams::RE_CEYEBROW;
	constexpr int arm_r = CRagDollParams::RE_RRADIUS | CRagDollParams::RE_RHAND | CRagDollParams::RE_RRADIUSX;
	constexpr int arm_l = CRagDollParams::RE_LRADIUS | CRagDollParams::RE_LHAND | CRagDollParams::RE_LRADIUSX;
	constexpr int leg_r = CRagDollParams::RE_RTIBIA | CRagDollParams::RE_RTALUS | CRagDollParams::RE_RTARSAL;
	constexpr int leg_l = CRagDollParams::RE_LTIBIA | CRagDollParams::RE_LTALUS | CRagDollParams::RE_LTARSAL;
	constexpr int chest = CRagDollParams::RE_THORACIC | CRagDollParams::RE_RHUMEROUS | CRagDollParams::RE_LHUMEROUS | arm_r | arm_l | head;
	constexpr int OWNED_BONES = 18;
	static const char* const owned_names[OWNED_BONES] = { "cranium", "ceyebrow", "thoracic", "upper_lumbar", "rhumerus", "lhumerus", "rradius",
		"lradius", "rradiusX", "lradiusX", "rhand", "lhand", "rtibia", "ltibia", "rtalus", "ltalus", "rtarsal", "ltarsal" };
	static const int owned_effector[OWNED_BONES] = { CRagDollParams::RE_CRANIUM, CRagDollParams::RE_CEYEBROW, CRagDollParams::RE_THORACIC,
		CRagDollParams::RE_UPPER_LUMBAR, CRagDollParams::RE_RHUMEROUS, CRagDollParams::RE_LHUMEROUS, CRagDollParams::RE_RRADIUS,
		CRagDollParams::RE_LRADIUS, CRagDollParams::RE_RRADIUSX, CRagDollParams::RE_LRADIUSX, CRagDollParams::RE_RHAND, CRagDollParams::RE_LHAND,
		CRagDollParams::RE_RTIBIA, CRagDollParams::RE_LTIBIA, CRagDollParams::RE_RTALUS, CRagDollParams::RE_LTALUS, CRagDollParams::RE_RTARSAL,
		CRagDollParams::RE_LTARSAL };
	int gone = 0;
	for (int i = 0; i < ent->saberSliceCount && i < MAX_SABER_SLICES; i++)
	{
		int by_slot = 0;
		switch (ent->saberSliceBone[i])
		{
		case SABERSLICE_BONE_RHUMERUS: by_slot |= arm_r; break; // through the upper arm: the elbow and what hangs on it
		case SABERSLICE_BONE_LHUMERUS: by_slot |= arm_l; break;
		case SABERSLICE_BONE_RRADIUS: by_slot |= CRagDollParams::RE_RHAND; break; // through the forearm: the hand
		case SABERSLICE_BONE_LRADIUS: by_slot |= CRagDollParams::RE_LHAND; break;
		case SABERSLICE_BONE_RFEMUR: by_slot |= leg_r; break; // through the thigh: the knee and what hangs on it
		case SABERSLICE_BONE_LFEMUR: by_slot |= leg_l; break;
		case SABERSLICE_BONE_RTIBIA: by_slot |= CRagDollParams::RE_RTALUS | CRagDollParams::RE_RTARSAL; break;
		case SABERSLICE_BONE_LTIBIA: by_slot |= CRagDollParams::RE_LTALUS | CRagDollParams::RE_LTARSAL; break;
		case SABERSLICE_BONE_CERVICAL:
		case SABERSLICE_BONE_NECK2:
		case SABERSLICE_BONE_THORACIC: by_slot |= head; break; // through the neck, or between chest and neck
		case SABERSLICE_BONE_UPPER_LUMBAR: by_slot |= chest; break; // through the trunk: the chest with arms and head
		case SABERSLICE_BONE_LOWER_LUMBAR: by_slot |= chest | CRagDollParams::RE_UPPER_LUMBAR; break;
		default: break;
		}
		// DH 2026-12-02: a cut whose owners the game decided as it cut (g_combat.cpp G_SaberSliceBoneModes): a bone that
		// went with the piece is gone and one that stayed is there, whatever the slot says in general - the arm below a
		// slanted cut through the chest stays on the body and lies on the floor with it, a forearm that went with the
		// head is not lain on any more. (A bone the plane itself cuts: as the slot says.)
		signed char modes[OWNED_BONES] = {};
		if (G_SaberSliceBoneModes(const_cast<gentity_t*>(ent), i, owned_names, OWNED_BONES, modes))
		{
			for (int k = 0; k < OWNED_BONES; k++)
			{
				if (modes[k] == 2)
				{
					by_slot |= owned_effector[k];
				}
				else if (modes[k] == 0)
				{
					by_slot &= ~owned_effector[k];
				}
			}
		}
		gone |= by_slot;
	}
	if (ent->saberSliceCount > 0)
	{
		// A body with saber slices is judged by its slices alone: G_SaberSlice also marks the blow's HIT LOCATION in
		// locationDamage (so the classic dismemberment leaves it alone), and that is not where the slice went - a blow
		// booked on the waist very often slices a thigh or an arm. Read as "the chest is gone" it switched the upper
		// body of a body that still has one out of its ragdoll (DH 2026-12-02).
		return gone;
	}
	if (ent->locationDamage[HL_HAND_RT] >= Q3_INFINITE) gone |= CRagDollParams::RE_RHAND;
	if (ent->locationDamage[HL_HAND_LT] >= Q3_INFINITE) gone |= CRagDollParams::RE_LHAND;
	if (ent->locationDamage[HL_ARM_RT] >= Q3_INFINITE) gone |= arm_r | CRagDollParams::RE_RHUMEROUS;
	if (ent->locationDamage[HL_ARM_LT] >= Q3_INFINITE) gone |= arm_l | CRagDollParams::RE_LHUMEROUS;
	if (ent->locationDamage[HL_FOOT_RT] >= Q3_INFINITE) gone |= CRagDollParams::RE_RTALUS | CRagDollParams::RE_RTARSAL;
	if (ent->locationDamage[HL_FOOT_LT] >= Q3_INFINITE) gone |= CRagDollParams::RE_LTALUS | CRagDollParams::RE_LTARSAL;
	if (ent->locationDamage[HL_LEG_RT] >= Q3_INFINITE) gone |= leg_r | CRagDollParams::RE_RFEMURX | CRagDollParams::RE_RFEMURYZ;
	if (ent->locationDamage[HL_LEG_LT] >= Q3_INFINITE) gone |= leg_l | CRagDollParams::RE_LFEMURX | CRagDollParams::RE_LFEMURYZ;
	if (ent->locationDamage[HL_HEAD] >= Q3_INFINITE) gone |= head;
	if (ent->locationDamage[HL_WAIST] >= Q3_INFINITE) gone |= chest | CRagDollParams::RE_UPPER_LUMBAR;
	return gone;
}

// ---------------------------------------------------------------------------------------------------------------------
// THE LIVING STEP THROUGH A BODY (DH 2026-12-11: "wenn ich ueber die leiche laufe ... dann rutscht die zwar aber es bewegt
// sich nicht. die leiche reagiert nicht sondern sie rutscht einfach nur. Bei modernen spielen bewegt sie sich")
// One who walks or runs through a body (the living go through the dead: CONTENTS_FIGUREMOVE) pushes what his feet go
// through: each point of its ragdoll that is led by itself (an "effector": chest, head, hands, forearms, thighs, feet) and
// lies at his feet, within RAGSTEP_REACH of his middle across, is led a bit along his way (as far as he goes in
// RAGSTEP_PUSH_TIME, the nearer the farther, at most RAGSTEP_PUSH_MAX), half that aside from his way and RAGSTEP_LIFT up
// (not over RAGSTEP_LIFT_TOP above his soles: a foot pushes a limb aside, it does not lift it)
// (G2API_RagEffectorGoal - a kick, G2API_RagEffectorKick, is lost on a body lying on the floor: the solver takes its points
// for ones in solid there), every RAGSTEP_EVERY ms anew while he is over it, let go RAGSTEP_HOLD ms after; the ragdoll is
// solved on meanwhile and RAGSTEP_SOLVE_MS after (one at rest is not), its arm and leg joints turning RAGSTEP_GRAD_SPEED
// fast (the solver's own speed, 0.4, takes a limb some 40 degrees a second: 1 - 2 units while a foot goes over it; the drag
// takes 1.5 so). A cut-off limb is left out (G_RagGoneEffectors).
// The whole body slides a bit as well (G_CorpseTouchPush).
// ---------------------------------------------------------------------------------------------------------------------
constexpr float RAGSTEP_REACH = 20.0f; // units across from his middle (his box: 16 to each side)
constexpr float RAGSTEP_HIGH = 30.0f; // how far over his soles a point may be (a body lies lower; one on a crate is not at his feet)
constexpr float RAGSTEP_SPEED = 40.0f; // units / s: he has to go at least so fast
constexpr float RAGSTEP_PUSH_TIME = 0.1f; // s
constexpr float RAGSTEP_PUSH_MAX = 16.0f;
constexpr float RAGSTEP_LIFT = 2.0f;
constexpr float RAGSTEP_LIFT_TOP = 8.0f;
constexpr int RAGSTEP_EVERY = 100;
constexpr int RAGSTEP_HOLD = 200;
constexpr int RAGSTEP_SOLVE_MS = 800;
constexpr float RAGSTEP_GRAD_SPEED = 1.5f;
static const char* const s_ragStepJoints[] = { "rhumerus", "rradius", "lhumerus", "lradius", "rfemurYZ", "rtibia", "lfemurYZ",
	"ltibia" };

struct ragStepPoint_t
{
	const char* bone;
	int effector;
};
static const ragStepPoint_t s_ragStepPoints[] = {
	{ "thoracic", CRagDollParams::RE_THORACIC },{ "ceyebrow", CRagDollParams::RE_CEYEBROW },
	{ "rhand", CRagDollParams::RE_RHAND },{ "lhand", CRagDollParams::RE_LHAND },
	{ "rradiusX", CRagDollParams::RE_RRADIUSX },{ "lradiusX", CRagDollParams::RE_LRADIUSX },
	{ "rfemurX", CRagDollParams::RE_RFEMURX },{ "lfemurX", CRagDollParams::RE_LFEMURX },
	{ "rtibia", CRagDollParams::RE_RTIBIA },{ "ltibia", CRagDollParams::RE_LTIBIA },
	{ "rtalus", CRagDollParams::RE_RTALUS },{ "ltalus", CRagDollParams::RE_LTALUS } };
constexpr int RAGSTEP_POINTS = sizeof s_ragStepPoints / sizeof s_ragStepPoints[0];
static int s_ragStepNext[MAX_GENTITIES]; // the next push not before
static int s_ragStepLed[MAX_GENTITIES]; // the points led by us (bit i: s_ragStepPoints[i])
static int s_ragStepLetGo[MAX_GENTITIES]; // ... until
static int s_ragStepSolve[MAX_GENTITIES]; // solved on until (0: not by us)

// where a bone of a ragdoll is now (the renderer's G2API_GetRagBonePos is a stub that gives none): through a bolt on it
static qboolean G_RagStepBonePos(gentity_t* ent, const char* bone, const vec3_t angles, const vec3_t origin, const vec3_t scale,
	vec3_t at)
{
	if (ent->playerModel < 0 || ent->playerModel >= static_cast<int>(ent->ghoul2.size()))
	{
		return qfalse;
	}
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], bone);
	if (bolt < 0)
	{
		return qfalse;
	}
	mdxaBone_t matrix = {};
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &matrix, angles, origin, cg.time ? cg.time : level.time, nullptr,
		scale);
	vec3_t where = {};
	gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, where);
	VectorCopy(where, at);
	return qtrue;
}

// the arm and leg joints turn so fast (0: the solver's own speed)
static void G_RagStepJointSpeed(gentity_t* ent, const float speed)
{
	for (const char* joint : s_ragStepJoints)
	{
		gi.G2API_RagPCJGradientSpeed(ent->ghoul2, joint, speed);
	}
}

static void G_RagStepLetGo(gentity_t* ent)
{
	const int n = ent->s.number;
	for (int i = 0; i < RAGSTEP_POINTS; i++)
	{
		if (s_ragStepLed[n] & 1 << i)
		{
			gi.G2API_RagEffectorGoal(ent->ghoul2, s_ragStepPoints[i].bone, nullptr);
		}
	}
	s_ragStepLed[n] = 0;
}

static void G_RagStepPush(gentity_t* ent, const vec3_t angles, const vec3_t origin)
{
	static gentity_t* touch[MAX_GENTITIES]; // static: too big for the stack
	const int n = ent->s.number;
	vec3_t ang = {}, org = {}, scale = {};
	VectorCopy(angles, ang);
	VectorCopy(origin, org);
	VectorCopy(ent->s.modelScale, scale);
	if (ent->client->ps.heldByClient <= ENTITYNUM_WORLD || ent->client->overridingBones)
	{ // held or dragged: G_RagGripSwing, the drag below lead it now
		G_RagStepLetGo(ent);
		if (s_ragStepSolve[n])
		{
			s_ragStepSolve[n] = 0;
			G_RagStepJointSpeed(ent, 0.0f);
		}
		return;
	}
	qboolean pushed = qfalse;
	if (level.time >= s_ragStepNext[n] || level.time < s_ragStepNext[n] - 1000) // (level.time goes back with a new map)
	{
		vec3_t mins = {}, maxs = {};
		VectorSet(mins, org[0] - 64.0f, org[1] - 64.0f, org[2] - 48.0f);
		VectorSet(maxs, org[0] + 64.0f, org[1] + 64.0f, org[2] + 48.0f);
		const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
		const int gone = G_RagGoneEffectors(ent);
		for (int i = 0; i < num; i++)
		{
			const gentity_t* other = touch[i];
			if (!other || other == ent || !other->client || other->health <= 0)
			{
				continue;
			}
			vec3_t way = {};
			VectorSet(way, other->client->ps.velocity[0], other->client->ps.velocity[1], 0.0f);
			const float speed = VectorNormalize(way);
			if (speed < RAGSTEP_SPEED)
			{
				continue;
			}
			const float soles = other->currentOrigin[2] + other->mins[2];
			for (int k = 0; k < RAGSTEP_POINTS; k++)
			{
				const ragStepPoint_t& point = s_ragStepPoints[k];
				vec3_t at = {};
				if (gone & point.effector || !G_RagStepBonePos(ent, point.bone, ang, org, scale, at)
					|| at[2] > soles + RAGSTEP_HIGH || at[2] < soles - 16.0f)
				{
					continue;
				}
				vec3_t off = {};
				VectorSet(off, at[0] - other->currentOrigin[0], at[1] - other->currentOrigin[1], 0.0f);
				const float across = VectorLength(off);
				if (across > RAGSTEP_REACH)
				{
					continue;
				}
				// aside: the part of 'off' square to his way
				vec3_t aside = {};
				VectorMA(off, -DotProduct(off, way), way, aside);
				if (VectorNormalize(aside) < 0.5f)
				{
					VectorClear(aside);
				}
				float push = speed * RAGSTEP_PUSH_TIME;
				if (push > RAGSTEP_PUSH_MAX)
				{
					push = RAGSTEP_PUSH_MAX;
				}
				push *= 1.0f - 0.5f * across / RAGSTEP_REACH;
				vec3_t goal = {};
				VectorMA(at, push, way, goal);
				VectorMA(goal, 0.5f * push, aside, goal);
				goal[2] = at[2] + RAGSTEP_LIFT;
				if (goal[2] > soles + RAGSTEP_LIFT_TOP)
				{
					goal[2] = at[2] > soles + RAGSTEP_LIFT_TOP ? at[2] : soles + RAGSTEP_LIFT_TOP;
				}
				gi.G2API_RagEffectorGoal(ent->ghoul2, point.bone, goal);
				s_ragStepLed[n] |= 1 << k;
				pushed = qtrue;
			}
		}
		if (pushed)
		{
			s_ragStepNext[n] = level.time + RAGSTEP_EVERY;
			s_ragStepLetGo[n] = level.time + RAGSTEP_HOLD;
			if (!s_ragStepSolve[n])
			{
				G_RagStepJointSpeed(ent, RAGSTEP_GRAD_SPEED);
			}
			s_ragStepSolve[n] = level.time + RAGSTEP_SOLVE_MS;
			gi.G2API_RagForceSolve(ent->ghoul2, qtrue);
		}
	}
	if (s_ragStepLed[n] && (level.time >= s_ragStepLetGo[n] || level.time < s_ragStepLetGo[n] - 1000))
	{
		G_RagStepLetGo(ent);
	}
	if (s_ragStepSolve[n] && (level.time >= s_ragStepSolve[n] || level.time < s_ragStepSolve[n] - 2000))
	{
		s_ragStepSolve[n] = 0;
		G_RagStepJointSpeed(ent, 0.0f);
		gi.G2API_RagForceSolve(ent->ghoul2, qfalse);
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// ONE KNOCKED DOWN FALLS AS A RAGDOLL AND GETS UP AGAIN (DH 2026-12-11: "ich dachte wenn ich ein model mit der box anstosse
// das die ragdollt. Selbst wenn sie noch lebt", "oder auf sie drauf werfe das er ragdollt auch wenn er noch lebt")
// As modern games do it - a ragdoll for a while, then a get-up animation from the pose it came to rest in -: a living NPC a
// heavy thing knocks down (Jolt_KnockDown, g_things.cpp) is down as by any knockdown (his AI and his moves wait: pmove
// PM_InKnockDown), but his body is a ragdoll instead of the knockdown animation. When he has come to rest (on the ground,
// slower than RAGFALL_STILL_SPEED for RAGFALL_STILL_MS, at least RAGFALL_LEAST_MS after the fall, at most RAGFALL_MOST_MS)
// he gets up: as the ragdoll lies - on its back or on its front (as the game tells a body's, G_RagAnimForPositioning) - he is
// put into the last frame of the knockdown that ends so (BOTH_KNOCKDOWN1 / BOTH_KNOCKDOWN3), turned so that its head lies
// the way the ragdoll's does, the ragdoll ends (RP_END_RAGDOLL) and pmove gets him up as from that knockdown (BOTH_GETUP1 /
// 3, a Jedi with the force). Killed meanwhile, he stays a ragdoll as any body. g_thingRagFall 0: knocked down as before.
// ---------------------------------------------------------------------------------------------------------------------
constexpr int RAGFALL_LEAST_MS = 1200;
constexpr int RAGFALL_MOST_MS = 4500;
constexpr int RAGFALL_STILL_MS = 600;
constexpr float RAGFALL_STILL_SPEED = 30.0f;
constexpr int RAGFALL_SHOVE_MS = 1500; // ms: he shoves what lies where he will stand at most so long, then gets up anyway
constexpr int RAGFALL_HOLD = 1500; // ms: his knockdown is held at least so long while he is a ragdoll (pmove gets one up when
// less is left than G_MinGetUpTime - up to 1000)

// Since DH 2026-12-11 ("Wenn man die Gegner trifft sie realistisch ragdollen und umfallen") every knockdown of a living NPC
// falls so - a Force push, a kick, a blast, a blow: some fifty places put one down, it is seen where it begins
// (G_RagFallKnocked) - with the physics' ragdolls (g_ragphys.cpp) only; he lies at least as long as his knockdown would
// have kept him down. g_ragKnockdown 0: only a heavy thing's knockdown falls as a ragdoll, as before.
constexpr int RAGFALL_KNOCK_LEAST = 600; // ms: one knocked down lies at least so long ...
constexpr int RAGFALL_KNOCK_LEFT = 300; // ... a knockdown with less than this left is not one that begins

struct ragFall_t
{
	int start; // level.time he fell (0: he does not)
	int least; // ms he lies at least
	vec3_t from; // where he stood as he fell
	int life; // his entity's 'freetime' then: the same through one life of the number (not one spawned after, nor on the next map)
	int still; // since when he lies still (0: he does not)
	int put; // when G_RagDoll last put his ragdoll ...
	vec3_t angles, origin; // ... so
	int seen; // when he and his ragdoll were last looked at (whether they lie still) ...
	vec3_t seenOrigin, seenPelvis; // ... there
	int pinned; // when a heavy thing last lay on him (G_ThingsPinning): he lies on as one who fell then
};
static ragFall_t s_ragFall[MAX_GENTITIES];
static int s_ragFallAnimWas[MAX_GENTITIES]; // the legs' animation as the last frame began (G_RagFallKnocked)

void G_RagFallClear()
{
	memset(s_ragFall, 0, sizeof s_ragFall);
	memset(s_ragFallAnimWas, 0, sizeof s_ragFallAnimWas);
}

qboolean G_RagFalling(const gentity_t* ent)
{
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const ragFall_t& f = s_ragFall[ent->s.number];
	return f.start && f.start <= level.time && f.life == ent->freetime ? qtrue : qfalse;
}

extern qboolean PM_InKnockDown(const playerState_t* ps);

// can he fall as a ragdoll (and lie at least 'least' ms)? He does from now on (pmove's knockdown holds him down)
static qboolean G_RagFallBegin(gentity_t* ent, const int least)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->s.number < MAX_CLIENTS || !ent->NPC
		|| !g_broadsword->integer || G_RagDollDisallowedClass(ent->client->NPC_class) || ent->client->NPC_class == CLASS_VEHICLE
		|| ent->playerModel < 0 || ent->playerModel >= static_cast<int>(ent->ghoul2.size()) || ent->crotchBolt < 0
		|| !G_RagWantsHumanoidsOnly(&ent->ghoul2[ent->playerModel]) || ent->client->isRagging || !PM_InKnockDown(&ent->client->ps))
	{
		return qfalse;
	}
	ragFall_t& f = s_ragFall[ent->s.number];
	f = {};
	f.start = level.time;
	f.least = least;
	VectorCopy(ent->client->ps.origin, f.from);
	f.life = ent->freetime;
	ent->client->isRagging = qtrue;
	return qtrue;
}

// a heavy thing knocked him down (G_Knockdown has put him down): his body falls as a ragdoll. qfalse: it does not (a
// knockdown as before) - the player, a creature without a ragdoll, no knockdown.
qboolean G_RagFallStart(gentity_t* ent)
{
	static cvar_t* rag_fall = nullptr;
	if (!rag_fall)
	{
		rag_fall = gi.cvar("g_thingRagFall", "1", CVAR_ARCHIVE);
	}
	return rag_fall->integer ? G_RagFallBegin(ent, RAGFALL_LEAST_MS) : qfalse;
}

extern qboolean PM_KnockDownAnim(int anim);
extern qboolean G_JoltRagsOn();
extern int G_MinGetUpTime(const gentity_t* ent);

// any knockdown that begins (the legs' animation one now, not as the frame before - G_RagFallGetUp's own, put in its last
// frame, has nothing left): he falls as a ragdoll of the physics, and lies at least as long as the knockdown would have
// kept him down (pmove gets one up when G_MinGetUpTime is left). Not one a script or a cinematic puts down.
static void G_RagFallKnocked(gentity_t* ent, const int anim_was)
{
	static cvar_t* rag_knockdown = nullptr;
	if (!rag_knockdown)
	{
		rag_knockdown = gi.cvar("g_ragKnockdown", "0", CVAR_ARCHIVE);
	}
	extern bool in_camera;
	const playerState_t& ps = ent->client->ps;
	if (!rag_knockdown->integer || ent->health <= 0 || !PM_KnockDownAnim(ps.legsAnim) || PM_KnockDownAnim(anim_was)
		|| ps.legsAnimTimer < RAGFALL_KNOCK_LEFT || in_camera || Q3_TaskIDPending(ent, TID_ANIM_LOWER)
		|| Q3_TaskIDPending(ent, TID_ANIM_BOTH) || !G_JoltRagsOn())
	{
		return;
	}
	int least = ps.legsAnimTimer - G_MinGetUpTime(ent);
	least = least < RAGFALL_KNOCK_LEAST ? RAGFALL_KNOCK_LEAST : least > RAGFALL_LEAST_MS ? RAGFALL_LEAST_MS : least;
	G_RagFallBegin(ent, least);
}

extern void G_JoltRagRise(gentity_t* ent, const float* from, qboolean forget);

// the ragdoll ends: the animations lead his bones again (and one of the physics stood up where it lay - g_ragphys.cpp).
// 'forget': a living ragdoll nobody leads (a loaded game)
static void G_RagFallEndRag(gentity_t* ent, const qboolean forget = qfalse)
{
	CRagDollParams end_parms = CRagDollParams();
	end_parms.me = ent->s.number;
	end_parms.RagPhase = CRagDollParams::RP_END_RAGDOLL;
	gi.G2API_SetRagDoll(ent->ghoul2, &end_parms);
	ent->client->isRagging = qfalse;
	const ragFall_t& f = s_ragFall[ent->s.number];
	G_JoltRagRise(ent, f.start ? f.from : nullptr, forget);
	s_ragFall[ent->s.number] = {};
}

// the way the front of his body looks (not of length 1): his spine, from pelvis to chest, across the line from his left
// hip and shoulder to his right ones
static void G_RagFallFront(gentity_t* ent, const vec3_t angles, const vec3_t origin, const vec3_t scale, const vec3_t pelvis,
	const vec3_t chest, vec3_t front)
{
	VectorClear(front);
	vec3_t right_hip = {}, left_hip = {}, right_shoulder = {}, left_shoulder = {};
	if (!G_RagStepBonePos(ent, "rfemurYZ", angles, origin, scale, right_hip) || !G_RagStepBonePos(ent, "lfemurYZ", angles, origin, scale, left_hip)
		|| !G_RagStepBonePos(ent, "rhumerus", angles, origin, scale, right_shoulder)
		|| !G_RagStepBonePos(ent, "lhumerus", angles, origin, scale, left_shoulder))
	{
		return;
	}
	vec3_t spine = {}, across = {};
	VectorSubtract(chest, pelvis, spine);
	for (int i = 0; i < 3; i++)
	{
		across[i] = right_hip[i] - left_hip[i] + right_shoulder[i] - left_shoulder[i];
	}
	CrossProduct(spine, across, front);
}

extern qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front);

static void G_RagFallGetUp(gentity_t* ent)
{
	ragFall_t& f = s_ragFall[ent->s.number];
	int knock = BOTH_KNOCKDOWN1;
	float yaw = ent->client->ps.viewangles[YAW];
	vec3_t scale = {};
	VectorCopy(ent->s.modelScale, scale);
	vec3_t pelvis = {}, chest = {}, front = {};
	const qboolean jolt = G_JoltRagLies(ent, pelvis, chest, front); // (a ragdoll of the physics: as its parts lie)
	if (jolt || f.put && level.time - f.put < 500 && G_RagStepBonePos(ent, "pelvis", f.angles, f.origin, scale, pelvis)
		&& G_RagStepBonePos(ent, "thoracic", f.angles, f.origin, scale, chest))
	{
		// face up or down: the way its front looks - its spine across its hips and shoulders, left to right. (Not as the
		// game tells a body's, G_RagAnimForPositioning, by its crotch: a ragdoll's pelvis lies about level whichever way.)
		if (!jolt)
		{
			G_RagFallFront(ent, f.angles, f.origin, scale, pelvis, chest, front);
		}
		const qboolean face_up = front[2] > 0.0f ? qtrue : qfalse;
		knock = face_up ? BOTH_KNOCKDOWN1 : BOTH_KNOCKDOWN3;
		// the way its head lies
		vec3_t head = {};
		VectorSet(head, chest[0] - pelvis[0], chest[1] - pelvis[1], 0.0f);
		if (VectorNormalize(head) > 0.1f)
		{
			yaw = AngleNormalize360(vectoyaw(head) + (face_up ? 180.0f : 0.0f));
		}
	}
	G_RagFallEndRag(ent);
	// turned so
	vec3_t angles = {};
	VectorSet(angles, 0.0f, yaw, 0.0f);
	SetClientViewAngle(ent, angles);
	if (ent->NPC)
	{
		ent->NPC->desiredYaw = ent->NPC->lockedDesiredYaw = yaw;
	}
	// ... in the last frame of that knockdown, with nothing of it left: pmove gets him up from it at once (and blends from it)
	NPC_SetAnim(ent, SETANIM_BOTH, knock, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	const animation_t& anim = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[knock];
	const int last = anim.firstFrame + (anim.numFrames > 0 ? anim.numFrames - 1 : 0);
	const int time = cg.time ? cg.time : level.time;
	for (const int bone : { static_cast<int>(ent->rootBone), static_cast<int>(ent->lowerLumbarBone), static_cast<int>(ent->motionBone) })
	{
		if (bone >= 0)
		{
			gi.G2API_SetBoneAnimIndex(&ent->ghoul2[ent->playerModel], bone, last, last + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f,
				time, static_cast<float>(last), 0);
		}
	}
	ent->client->ps.legsAnimTimer = ent->client->ps.torsoAnimTimer = 0;
	if (jolt)
	{
		// he stood up over the ragdoll's hips (G_JoltRagRise): the knockdown's last frame is drawn so that its pelvis lies
		// where the ragdoll's did, as far as his box goes that way - not the whole body a stride off where it lay
		vec3_t knock_pelvis = {};
		const vec3_t none = { 0.0f, 0.0f, 0.0f };
		if (G_RagStepBonePos(ent, "pelvis", angles, none, scale, knock_pelvis))
		{
			vec3_t want = {};
			VectorSet(want, pelvis[0] - knock_pelvis[0], pelvis[1] - knock_pelvis[1], ent->client->ps.origin[2]);
			trace_t tr = {};
			gi.trace(&tr, ent->client->ps.origin, ent->mins, ent->maxs, want, ent->s.number,
				ent->clipmask ? ent->clipmask : MASK_NPCSOLID, static_cast<EG2_Collision>(0), 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, ent->client->ps.origin);
				VectorCopy(tr.endpos, ent->currentOrigin);
				VectorCopy(tr.endpos, ent->s.pos.trBase);
				gi.linkentity(ent);
			}
		}
	}
}

extern qboolean G_ThingsPinning(const gentity_t* who);
extern qboolean G_ThingsShoveFrom(const gentity_t* who, const vec3_t at, const vec3_t mins, const vec3_t maxs);
extern qboolean G_JoltRagStandAt(const gentity_t* ent, const float* from, vec3_t place, vec3_t mins, vec3_t maxs);

// every frame, before he thinks: hold him down while he is a ragdoll, and get him up when it has come to rest
void G_RagFallFrame(gentity_t* ent)
{
	ragFall_t& f = s_ragFall[ent->s.number];
	const int anim_was = s_ragFallAnimWas[ent->s.number];
	s_ragFallAnimWas[ent->s.number] = ent->client ? ent->client->ps.legsAnim : 0;
	if (ent->client && !G_JoltRagged(ent))
	{
		ent->client->ps.pm_flags &= ~PMF_RAG_LYING; // (a loaded game keeps it, the ragdoll it was for is not)
	}
	if (!f.start)
	{
		if (ent->client)
		{
			G_RagFallKnocked(ent, anim_was);
		}
		return;
	}
	if (!G_RagFalling(ent))
	{
		f = {}; // (of an earlier life of the number, or the last map)
		return;
	}
	if (!ent->client || ent->health <= 0)
	{
		f = {}; // dead: a body as any other (still a ragdoll)
		return;
	}
	if (!ent->client->isRagging || !PM_InKnockDown(&ent->client->ps))
	{
		G_RagFallEndRag(ent); // something else got him up (a script, a force power)
		return;
	}
	playerState_t& ps = ent->client->ps;
	if (ps.legsAnimTimer < RAGFALL_HOLD)
	{
		ps.legsAnimTimer = RAGFALL_HOLD;
	}
	if (ps.torsoAnimTimer < RAGFALL_HOLD)
	{
		ps.torsoAnimTimer = RAGFALL_HOLD;
	}
	// lying still: he (pmove) and his ragdoll's pelvis both, by how far they went since last looked at (not by his speed: in
	// something solid - a crate that came down on him - pmove keeps a speed it does not go with)
	vec3_t pelvis = {}, scale = {}, chest = {}, front = {};
	VectorCopy(ent->s.modelScale, scale);
	const qboolean jolt = G_JoltRagLies(ent, pelvis, chest, front);
	const qboolean has_pelvis = jolt || f.put && G_RagStepBonePos(ent, "pelvis", f.angles, f.origin, scale, pelvis) ? qtrue : qfalse;
	if (f.seen && level.time > f.seen)
	{
		const float most = RAGFALL_STILL_SPEED * static_cast<float>(level.time - f.seen) * 0.001f;
		const qboolean still = Distance(ps.origin, f.seenOrigin) < most && (!has_pelvis || Distance(pelvis, f.seenPelvis) < most)
			? qtrue : qfalse;
		if (!still)
		{
			f.still = 0;
		}
		else if (!f.still)
		{
			f.still = level.time;
		}
	}
	if (level.time > f.seen)
	{
		f.seen = level.time;
		VectorCopy(ps.origin, f.seenOrigin);
		VectorCopy(pelvis, f.seenPelvis);
	}
	// a heavy thing on him (the crate that knocked him down, come down on him; one dropped on him as he lay): he stays down
	// till it is gone - however long (DH 2026-12-12) -, and then lies on as one who has just fallen
	if (jolt && G_ThingsPinning(ent))
	{
		f.pinned = level.time;
	}
	const int down = level.time - (f.pinned > f.start ? f.pinned : f.start);
	const int least = f.least > 0 ? f.least : RAGFALL_LEAST_MS;
	if (down >= RAGFALL_MOST_MS || down >= least && f.still && level.time - f.still >= RAGFALL_STILL_MS)
	{
		// a thing where he will stand (the crate that knocked him down, fallen by him): he shoves it off and rises when it is
		// gone - or would lie under it for good (pmove does not get one up into something solid). A ragdoll of the physics:
		// he stands up over its hips (G_JoltRagRise) - his origin was where the model was drawn, low in the floor
		vec3_t at = {}, lo = {}, hi = {};
		if (!G_JoltRagStandAt(ent, f.from, at, lo, hi))
		{
			VectorCopy(ent->currentOrigin, at);
			VectorCopy(ent->mins, lo);
			VectorCopy(ent->maxs, hi);
		}
		const vec3_t stand_maxs = { hi[0], hi[1], static_cast<float>(ent->client->standheight) };
		if (!G_ThingsShoveFrom(ent, at, lo, stand_maxs) && down < RAGFALL_MOST_MS + RAGFALL_SHOVE_MS)
		{
			return;
		}
		G_RagFallGetUp(ent);
	}
}

extern float PM_WaterDeathFrame(const gentity_t* gent);
extern qboolean G_JoltRagWanted(gentity_t* ent);
extern qboolean G_JoltRag(gentity_t* ent, const vec3_t angles, const vec3_t origin);
extern qboolean G_LimbPhysicsOn(); // g_combat.cpp (g_limbPhysics)

qboolean G_RagDoll(gentity_t* ent, vec3_t forcedAngles)
{
	vec3_t    G2Angles = {};
	vec3_t    usedOrg = {};
	qboolean  inSomething = qfalse;

	// ------------------------------------------------------------
	// Basic validation and global toggle
	// ------------------------------------------------------------
	if (ent == NULL || ent->inuse == qfalse || ent->client == NULL)
	{
		return qfalse;
	}

	// If Broadsword is off OR this NPC class is not allowed to ragdoll
	if (!g_broadsword->integer || G_RagDollDisallowedClass(ent->client->NPC_class))
	{
		return qfalse;
	}

	if (ent->health > 0 && ent->client->isRagging && !G_RagFalling(ent))
	{
		// a living ragdoll nobody leads (G_RagFall: e.g. after a load). One knocked down who is still down, with the physics'
		// ragdolls: he lies on - made anew from his bones as they are drawn - and gets up as any. Else it ends.
		ent->client->isRagging = qfalse;
		if (!G_JoltRagsOn() || !PM_InKnockDown(&ent->client->ps) || !G_RagFallBegin(ent, RAGFALL_KNOCK_LEAST))
		{
			ent->client->isRagging = qtrue;
			G_RagFallEndRag(ent, qtrue);
			return qfalse;
		}
	}

	// ------------------------------------------------------------
	// Eligibility checks for entering ragdoll
	// ------------------------------------------------------------
	if (ent->health > 0 && !G_RagFalling(ent) ||
		ent->client->noRagTime >= level.time ||
		ent->client->noRagTime == -1 ||
		(ent->s.powerups & (1 << PW_DISRUPTION)) != 0 ||
		ent->e_DieFunc == NULL ||
		ent->playerModel < 0 ||
		ent->ghoul2.size() == 0 ||
		!G_RagWantsHumanoidsOnly(&ent->ghoul2[ent->playerModel]))
	{
		return qfalse;
	}

	{
		// DH 2026-12-02 (his word: "wenn er stirbt waehrend das lichtschwert in ihm ist muss es dennoch ragdollen, trotz
		// lichtschwert"): a body a thrown saber is stuck in becomes a ragdoll as any other body does. Since 2026-11-01
		// it died a normal death and never was one, also after the saber had fallen out: lifted with the grip and killed
		// by the throw, it was carried stiff in its death animation - a plank lying in the air. The saber goes with the
		// ragdoll's chest (wp_saber.cpp WP_SaberBodyBoneFrame). g_saberStuckRag 0 = as before.
		static cvar_t* stuck_rag = nullptr;
		if (!stuck_rag)
		{
			stuck_rag = gi.cvar("g_saberStuckRag", "1", 0);
		}
		if (!stuck_rag->integer && !ent->client->isRagging && WP_SaberBodyNoCut(ent))
		{
			ent->client->noRagTime = -1;
			return qfalse;
		}
	}

	VectorCopy(forcedAngles, G2Angles);

	// ------------------------------------------------------------
	// If being held by another client, update drag state
	// ------------------------------------------------------------
	if (ent->client->ps.heldByClient <= ENTITYNUM_WORLD)
	{
		const gentity_t* grabbedBy = &g_entities[ent->client->ps.heldByClient];

		if (grabbedBy->inuse &&
			grabbedBy->client != NULL &&
			grabbedBy->ghoul2.size() != 0)
		{
			G_BodyDragUpdate(ent, grabbedBy);
		}
	}

	// ------------------------------------------------------------
	// Decide whether to enter ragdoll
	// ------------------------------------------------------------
	VectorCopy(ent->client->ps.origin, usedOrg);

	// dying in water (BOTH_DEATH19): the ragdoll starts at its frame 45, not before (DH 2026-10-25)
	if (!ent->client->isRagging && ent->waterlevel >= 2 && ent->client->ps.legsAnim == BOTH_DEATH19)
	{
		if (PM_WaterDeathFrame(ent) < 45.0f)
		{
			return qfalse;
		}
		ent->client->isRagging = qtrue;
	}

	if (ent->client->isRagging == qfalse)
	{
		// If held by a client, always allow rag
		if (ent->client->ps.heldByClient <= ENTITYNUM_WORLD)
		{
			inSomething = qtrue;
		}
		else if (G_RagGripped(ent))
		{// held up by force grip: hang by the head (G_RagGripHang)
			inSomething = qtrue;
		}
		else if (g_deathImpulseRagTime[ent->s.number] > level.time)
		{// thrown by an impact death or pushed by walking into it (Jace 2026-11-04)
			inSomething = qtrue;
		}
		else if (ent->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			// In air: check velocity magnitude
			vec3_t cVel = {};
			VectorCopy(ent->client->ps.velocity, cVel);

			if (VectorNormalize(cVel) > 400.0f)
			{
				inSomething = qtrue;
			}
		}

		// dead in water: always ragdoll, the body floats (bg_pmove PM_WaterMove) (DH 2026-10-25)
		if (ent->waterlevel >= 2 && ent->client->ps.legsAnim != BOTH_DEATH19 && ent->client->ps.legsAnimTimer <= 0)	// after the death anim
		{
			inSomething = qtrue;
		}

		// dead on a crate (the box of a solid thing that is no figure, as CONTENTS_THINGBOX): after the death anim the body
		// goes limp and hangs over its edges - stiff, its head and legs stuck out into the air (DH 2026-12-11: "die ragdolls
		// legen sich nicht gescheit über die Kisten")
		if (ent->client->ps.legsAnimTimer <= 0 && ent->client->ps.groundEntityNum >= 0
			&& ent->client->ps.groundEntityNum < ENTITYNUM_WORLD)
		{
			const gentity_t* under = &g_entities[ent->client->ps.groundEntityNum];
			if (under->inuse && !under->client && !under->bmodel && under->contents & CONTENTS_SOLID)
			{
				inSomething = qtrue;
			}
		}

		// Broadsword > 1: always rag on death (except disallowed classes)
		if (g_broadsword->integer > 1 &&
			!G_RagDollDisallowedClass(ent->client->NPC_class))
		{
			inSomething = qtrue;
			ent->client->ps.velocity[2] += 32.0f;
		}

		// DH 2026-12-11 ("ich wuerde gerne auf das neue und moderne umstellen"): a body the physics world can make a ragdoll
		// of (g_ragphys.cpp) becomes one when its death animation has ended at the latest - lying on the floor it is a body
		// crates fall on and the living walk through, as all else in that world
		if (inSomething == qfalse && G_JoltRagWanted(ent))
		{
			inSomething = qtrue;
		}

		// If still undecided, do bolt‑based obstruction checks
		if (inSomething == qfalse)
		{
			int        i = 0;
			int        boltChecks[5] = { 0 };
			vec3_t     boltPoints[5] = { 0 };
			vec3_t     tAng = {};
			trace_t    tr;
			mdxaBone_t boltMatrix = {};

			VectorSet(tAng, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);

			// Hands (if death anim done; currently always true)
			boltChecks[0] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "rhand");
			boltChecks[1] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "lhand");

			// Head and feet
			boltChecks[2] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "cranium");
			boltChecks[3] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "rtalus");
			boltChecks[4] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "ltalus");

			// Get head position first
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, boltChecks[2],
				&boltMatrix, tAng,
				ent->client->ps.origin,
				cg.time ? cg.time : level.time,
				NULL,
				ent->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, boltPoints[2]);

			while (i < 5)
			{
				vec3_t trStart = {};
				vec3_t trEnd = {};

				if (i < 2)
				{
					// Hands trace to head
					gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, boltChecks[i],
						&boltMatrix, tAng,
						ent->client->ps.origin,
						cg.time ? cg.time : level.time,
						NULL,
						ent->s.modelScale);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, boltPoints[i]);

					VectorCopy(boltPoints[i], trStart);
					VectorCopy(boltPoints[2], trEnd);
				}
				else
				{
					if (i > 2)
					{
						gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, boltChecks[i],
							&boltMatrix, tAng,
							ent->client->ps.origin,
							cg.time ? cg.time : level.time,
							NULL,
							ent->s.modelScale);
						gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, boltPoints[i]);
					}

					VectorCopy(boltPoints[i], trStart);
					VectorCopy(ent->client->ps.origin, trEnd);
				}

				// (CONTENTS_THINGBOX, DH 2026-12-11: a body that dies on a crate or falls over one ragdolls, as over a wall)
				gi.trace(&tr, trStart, NULL, NULL, trEnd,
					ent->s.number, MASK_SOLID | CONTENTS_THINGBOX,
					static_cast<EG2_Collision>(0), 0);

				if (tr.fraction != 1.0f || tr.startsolid || tr.allsolid)
				{
					inSomething = qtrue;
					break;
				}

				i++;
			}
		}

		if (inSomething == qtrue)
		{
			ent->client->isRagging = qtrue;
		}
	}

	// ------------------------------------------------------------
	// If ragging, drive the ragdoll simulation
	// ------------------------------------------------------------
	if (ent->client->isRagging)
	{
		// NEW: Prevent forbidden classes from ever reaching the renderer
		if (G_RagDollDisallowedClass(ent->client->NPC_class))
		{
			ent->client->isRagging = qfalse;   // clear rag state
			return qfalse;                     // skip ragdoll entirely
		}
		{
			// the physics world's ragdoll (g_ragphys.cpp, DH 2026-12-11) where it can be one - made now from the bones as
			// they stand, or made before: the physics moves it, the engine's ragdoll below is not run for it. The engine's
			// is for the others (in water, another skeleton, beyond the 64, g_joltRag 0).
			if (G_JoltRag(ent, G2Angles, usedOrg))
			{
				if (ent->health <= 0)
				{
					s_ragFall[ent->s.number] = {}; // (one knocked down who died lying: no getting up)
				}
				return qtrue;
			}
		}
		CRagDollParams          tParms = {};
		CGameRagDollUpdateParams tuParms;
		const int               ragAnim = G_RagAnimForPositioning(ent);

		// Value‑initialize objects instead of memset to preserve vptrs for polymorphic types
		// (memset on polymorphic objects can zero the vptr and cause crashes on virtual calls).
		tParms = CRagDollParams();
		tuParms = CGameRagDollUpdateParams();

		// Base frames for ragdoll settling
		tParms.startFrame =
			level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[ragAnim].firstFrame;
		tParms.endFrame =
			level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[ragAnim].firstFrame +
			level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[ragAnim].numFrames;

		// Lock current anim frame on some key bones
		{
			float currentFrame = 0.0f;
			int   startFrame = 0;
			int   endFrame = 0;
			int   flags = 0;
			float animSpeed = 0.0f;

			if (gi.G2API_GetBoneAnim(&ent->ghoul2[0], "model_root",
				cg.time ? cg.time : level.time,
				&currentFrame, &startFrame, &endFrame,
				&flags, &animSpeed, NULL))
			{
				const int blend_time = 500;

				gi.G2API_SetBoneAnim(&ent->ghoul2[0], "lower_lumbar",
					currentFrame, currentFrame + 1,
					flags, animSpeed,
					cg.time ? cg.time : level.time,
					currentFrame, blend_time);
				gi.G2API_SetBoneAnim(&ent->ghoul2[0], "model_root",
					currentFrame, currentFrame + 1,
					flags, animSpeed,
					cg.time ? cg.time : level.time,
					currentFrame, blend_time);
				gi.G2API_SetBoneAnim(&ent->ghoul2[0], "Motion",
					currentFrame, currentFrame + 1,
					flags, animSpeed,
					cg.time ? cg.time : level.time,
					currentFrame, blend_time);
			}
		}

		// Zero out spine angles to avoid fighting ragdoll
		gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "upper_lumbar",
			vec3_origin, BONE_ANGLES_POSTMULT,
			POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, 100, cg.time ? cg.time : level.time);
		gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "lower_lumbar",
			vec3_origin, BONE_ANGLES_POSTMULT,
			POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, 100, cg.time ? cg.time : level.time);
		gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "thoracic",
			vec3_origin, BONE_ANGLES_POSTMULT,
			POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, 100, cg.time ? cg.time : level.time);
		gi.G2API_SetBoneAngles(&ent->ghoul2[ent->playerModel], "cervical",
			vec3_origin, BONE_ANGLES_POSTMULT,
			POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, 100, cg.time ? cg.time : level.time);

		// DH 2026-12-02: a held body swings - the place its ragdoll is put at (G_RagGripSwing)
		G_RagGripSwing(ent, G2Angles, usedOrg);

		// Fill ragdoll params
		VectorCopy(G2Angles, tParms.angles);
		VectorCopy(usedOrg, tParms.position);
		VectorCopy(ent->s.modelScale, tParms.scale);
		tParms.me = ent->s.number;
		tParms.groundEnt = ent->client->ps.groundEntityNum;
		tParms.collisionType = 1;
		tParms.RagPhase = CRagDollParams::RP_DEATH_COLLISION;
		tParms.fShotStrength = 4.0f;

		gi.G2API_SetRagDoll(ent->ghoul2, &tParms);
		{
			// DH 2026-11-30: the collision points of limbs that have been cut off are switched off (every frame: the
			// solver sets its bones up when the ragdoll begins, and a cut can come later)
			const int gone_effectors = G_LimbPhysicsOn() ? G_RagGoneEffectors(ent) : 0;
			if (gone_effectors)
			{
				CRagDollParams off_parms = CRagDollParams();
				off_parms.me = ent->s.number;
				off_parms.RagPhase = CRagDollParams::RP_DISABLE_EFFECTORS;
				off_parms.effectorsToTurnOff = static_cast<CRagDollParams::ERagEffector>(gone_effectors);
				gi.G2API_SetRagDoll(ent->ghoul2, &off_parms);
			}
		}

		// Update params
		tuParms.hasEffectorData = qfalse;
		VectorClear(tuParms.effectorTotal);

		VectorCopy(G2Angles, tuParms.angles);
		VectorCopy(usedOrg, tuParms.position);
		VectorCopy(ent->s.modelScale, tuParms.scale);
		tuParms.me = ent->s.number;
		tuParms.settleFrame = tParms.endFrame - 1;
		tuParms.groundEnt = ent->client->ps.groundEntityNum;

		if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			VectorClear(tuParms.velocity);
		}
		else
		{
			VectorScale(ent->client->ps.velocity, 0.4f, tuParms.velocity);
		}

		gi.G2API_AnimateG2Models(ent->ghoul2, cg.time ? cg.time : level.time, &tuParms);

		G_RagGripHang(ent, G2Angles);
		if (G_RagFalling(ent))
		{ // where his ragdoll lies (G_RagFallGetUp)
			ragFall_t& f = s_ragFall[ent->s.number];
			f.put = level.time;
			VectorCopy(G2Angles, f.angles);
			VectorCopy(usedOrg, f.origin);
		}
		else
		{
			G_RagStepPush(ent, G2Angles, usedOrg); // the living step through it: its limbs give (DH 2026-12-11)
		}

		// --------------------------------------------------------
		// Handle being dragged by another entity
		// --------------------------------------------------------
		if (ent->client->ps.heldByClient <= ENTITYNUM_WORLD)
		{
			const gentity_t* grabEnt = &g_entities[ent->client->ps.heldByClient];

			if (grabEnt->client != NULL && grabEnt->ghoul2.size() != 0)
			{
				vec3_t bOrg = {};
				vec3_t thisHand = {};
				vec3_t hands = {};
				vec3_t pcjMin = {}, pcjMax = {};
				vec3_t pDif = {};
				vec3_t thorPoint = {};

				VectorCopy(grabEnt->client->renderInfo.handRPoint, bOrg);
				VectorCopy(ent->client->renderInfo.handRPoint, thisHand);
				VectorCopy(ent->client->renderInfo.torsoPoint, thorPoint);

				VectorSubtract(bOrg, thisHand, hands);

				if (VectorLength(hands) < 3.0f)
				{
					gi.G2API_RagForceSolve(ent->ghoul2, qfalse);
				}
				else
				{
					gi.G2API_RagForceSolve(ent->ghoul2, qtrue);
				}

				// Drive our hand toward the grabber's hand
				gi.G2API_RagEffectorGoal(ent->ghoul2, "rhand", bOrg);
				gi.G2API_RagEffectorGoal(ent->ghoul2, "rradius", bOrg);
				gi.G2API_RagEffectorGoal(ent->ghoul2, "rradiusX", bOrg);
				gi.G2API_RagEffectorGoal(ent->ghoul2, "rhumerusX", bOrg);
				gi.G2API_RagEffectorGoal(ent->ghoul2, "rhumerus", bOrg);

				gi.G2API_RagPCJGradientSpeed(ent->ghoul2, "rhumerus", 1.5f);
				gi.G2API_RagPCJGradientSpeed(ent->ghoul2, "rradius", 1.5f);

				VectorSet(pcjMin, -999.0f, -999.0f, -999.0f);
				VectorSet(pcjMax, 999.0f, 999.0f, 999.0f);
				gi.G2API_RagPCJConstraint(ent->ghoul2, "rhumerus", pcjMin, pcjMax);
				gi.G2API_RagPCJConstraint(ent->ghoul2, "rradius", pcjMin, pcjMax);

				ent->client->overridingBones = level.time + 2000;

				// Kick thoracic toward the hand
				VectorSubtract(bOrg, thorPoint, hands);
				VectorNormalize(hands);
				VectorScale(hands, 2048.0f, hands);
				gi.G2API_RagEffectorKick(ent->ghoul2, "thoracic", hands);
				gi.G2API_RagEffectorKick(ent->ghoul2, "ceyebrow", hands);

				VectorSubtract(ent->client->ragLastOrigin, ent->client->ps.origin, pDif);
				VectorCopy(ent->client->ps.origin, ent->client->ragLastOrigin);

				if (ent->client->ragLastOriginTime >= level.time &&
					ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					float difLen = VectorLength(pDif);

					if (difLen > 0.0f)
					{
						vec3_t dVel = {};
						int    i = 0;

						if (difLen < 12.0f)
						{
							VectorScale(pDif, 12.0f / difLen, pDif);
							difLen = 12.0f;
						}

						while (g_effectorStringTable[i])
						{
							vec3_t r_vel = {};

							VectorCopy(pDif, dVel);
							dVel[2] = 0.0f;

							VectorSet(r_vel,
								Q_flrand(-0.1f, 0.1f),
								Q_flrand(-0.1f, 0.1f),
								Q_flrand(0.1f, 0.5f));
							VectorScale(r_vel, 8.0f, r_vel);

							VectorAdd(dVel, r_vel, dVel);
							VectorScale(dVel, 10.0f, dVel);

							gi.G2API_RagEffectorKick(ent->ghoul2, g_effectorStringTable[i], dVel);

							i++;
						}
					}
				}

				ent->client->ragLastOriginTime = level.time + 1000;
			}
		}
		else if (ent->client->overridingBones)
		{
			// ----------------------------------------------------
			// Reset overridden bones back to normal rag state
			// ----------------------------------------------------
			vec3_t pcjMin = {}, pcjMax = {};
			vec3_t dVel = {};

			gi.G2API_RagEffectorGoal(ent->ghoul2, "rhand", NULL);
			gi.G2API_RagEffectorGoal(ent->ghoul2, "rradius", NULL);
			gi.G2API_RagEffectorGoal(ent->ghoul2, "rradiusX", NULL);
			gi.G2API_RagEffectorGoal(ent->ghoul2, "rhumerusX", NULL);
			gi.G2API_RagEffectorGoal(ent->ghoul2, "rhumerus", NULL);

			VectorSet(dVel, 0.0f, 0.0f, -64.0f);
			gi.G2API_RagEffectorKick(ent->ghoul2, "rhand", dVel);

			gi.G2API_RagPCJGradientSpeed(ent->ghoul2, "rhumerus", 0.0f);
			gi.G2API_RagPCJGradientSpeed(ent->ghoul2, "rradius", 0.0f);

			VectorSet(pcjMin, -100.0f, -40.0f, -15.0f);
			VectorSet(pcjMax, -15.0f, 80.0f, 15.0f);
			gi.G2API_RagPCJConstraint(ent->ghoul2, "rhumerus", pcjMin, pcjMax);

			VectorSet(pcjMin, -25.0f, -20.0f, -20.0f);
			VectorSet(pcjMax, 90.0f, 20.0f, -20.0f);
			gi.G2API_RagPCJConstraint(ent->ghoul2, "rradius", pcjMin, pcjMax);

			if (ent->client->overridingBones < level.time)
			{
				gi.G2API_RagForceSolve(ent->ghoul2, qfalse);
				ent->client->overridingBones = 0;
			}
			else
			{
				gi.G2API_RagForceSolve(ent->ghoul2, qtrue);
			}
		}

		// --------------------------------------------------------
		// Apply accumulated effector velocity to player state
		// --------------------------------------------------------
		if (tuParms.hasEffectorData == qtrue)
		{
			VectorNormalize(tuParms.effectorTotal);
			VectorScale(tuParms.effectorTotal, 7.0f, tuParms.effectorTotal);
			VectorAdd(ent->client->ps.velocity, tuParms.effectorTotal, ent->client->ps.velocity);
		}

		return qtrue;
	}

	return qfalse;
}

//rww - RAGDOLL_END

/*
================
G_RunFrame

Advances the non-player objects in the world
================
*/
#if	AI_TIMERS
int AITime = 0;
int navTime = 0;
#endif//	AI_TIMERS

extern qboolean JET_Flying(const gentity_t* self);
extern void jet_fly_stop(gentity_t* self);
extern void Boba_StopFlameThrower(const gentity_t* self);

constexpr auto SPRINT_DEFUEL_RATE = 150;
constexpr auto JETPACK_DEFUEL_RATE = 200; //approx. 20 seconds of idle use from a fully charged fuel amt;
constexpr auto JETPACK_REFUEL_RATE = 150; //seems fair;
constexpr auto JETPACK_RECHARGE_RATE = 40; //jetpack refill only: one fuel point every 50 ms server frame, full tank in about 5 s (was 150 = 20 s)
constexpr auto ENHANCED_REFUEL_RATE = 75; //seems fair;
constexpr auto SPRINT_SLOW_REFUEL_RATE = 250;

constexpr auto CLOAK_DEFUEL_RATE = 150; //approx. 20 seconds of idle use from a fully charged fuel amt;
constexpr auto CLOAK_REFUEL_RATE = 100; //seems fair;

constexpr auto BARRIER_DEFUEL_RATE = 100; //approx. 50 seconds of idle use from a fully charged fuel amt;
constexpr auto BARRIER_REFUEL_RATE = 200; //seems fair;
constexpr auto DROIDEKA_BARRIER_DEFUEL_RATE = 1000;

// Update 9 assets have no animations for the new animation system (that is Update 9), so keep it off
// even if it was typed in the console or saved in a config. Runs at every map start and every frame,
// before the setting is copied into the active style.
void G_EnforceUpdateSettings()
{
	if (md_update && md_update->integer < 9 && g_ActivateAnimationStyleSetting && g_ActivateAnimationStyleSetting->integer != 0)
	{
		gi.cvar_set("g_activateanimationstyle", "0");
		gi.Printf(S_COLOR_YELLOW "g_ActivateAnimationStyle is not available in MovieDuels Update %i, it stays 0.\n", md_update->integer);
	}
}

// The models (renderer: which .gla), the animation.cfg of every character and the animation code must
// all use the same style, and the models are only loaded at map load. So the player's setting is copied
// into the active style once, at map load (new map, map change or loaded save), and the game and the
// renderers only read the active style. A change in the middle of a map waits for the next map load.
// 2026-11-22 (DH: every model on the Master set only, the per-character set folders go): Update 9 always uses the
// Master set, every character plays its own style's versions there (NPC_stats.cpp G_StyledAnimFileIndex), which is
// what the per-character sets gave it. g_ActivateAnimationStyle now only decides the player's style: 1 = the style
// picked in the menu (g_PlayerAnimationStyle), 0 = his own model's style (G_PlayerAnimationStyleFor). Update 8 keeps
// the per-character sets.
static int G_WantedAnimationStyle()
{
	if (md_update && md_update->integer < 9)
	{
		return g_ActivateAnimationStyleSetting->integer == 1 ? 1 : 0;
	}
	return 1;
}

static void G_LatchAnimationStyle()
{
	gi.cvar_set(MD_ANIMSTYLE_ACTIVE_CVAR, va("%i", G_WantedAnimationStyle()));
}

extern qboolean GameAllowedToSaveHere();

// The setting was changed in the middle of a map (menu or console) and no longer matches the style in
// use: ask the engine to save the game and load it straight back (MD_ANIMSTYLE_RELOAD_CMD, sv_savegame.cpp).
// The load uses the new style. While the game can't be saved (cutscene, dying...), wait and ask again.
static void G_CheckAnimationStyleChange()
{
	static int announced_setting = -1;
	static int next_request_time = 0;
	static int save_allowed_since = 0;

	const int setting = G_WantedAnimationStyle(); // Update 9: always 1, the setting only changes the player's style

	if (setting == g_ActivateAnimationStyle->integer)
	{
		announced_setting = -1; // back in step (changed back, or reloaded with the new style)
		next_request_time = 0;
		save_allowed_since = 0;
		return;
	}
	if (setting != announced_setting)
	{
		announced_setting = setting;
		gi.Printf(S_COLOR_YELLOW "Animation Style %s: the game will be saved and reloaded to switch the animations.\n",
			setting ? "Master" : "Classic");
	}

	const gentity_t* player_ent = &g_entities[0];
	if (!player_ent->client || player_ent->health <= 0 || !GameAllowedToSaveHere())
	{
		save_allowed_since = 0; // try again on a later frame
		return;
	}
	// A cutscene switches the camera off for a moment between two shots: only save once saving has been
	// allowed for a while, so the game is never saved in the middle of a cutscene.
	if (!save_allowed_since || save_allowed_since > level.time)
	{
		save_allowed_since = level.time;
	}
	if (level.time - save_allowed_since < 1500 || level.time < next_request_time)
	{
		return;
	}
	next_request_time = level.time + 3000; // if the engine could not save now, ask again in 3 seconds
	gi.SendConsoleCommand(MD_ANIMSTYLE_RELOAD_CMD "\n");
}

extern void G_LoadAnimFileSet(gentity_t* ent, const char* p_model_name);
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern qboolean ValidAnimFileIndex(int index);
extern int G_AnimGLAOffset(int file_index, int gla_slot);

// Hold a dead body in the last frame of its death animation (so it does not fall down again).
static void G_FreezeOnLastFrame(gentity_t* ent, const int anim)
{
	if (anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return;
	}
	const animation_t& cur_anim = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[anim];
	if (cur_anim.numFrames <= 0)
	{
		return;
	}
	const int last_frame = cur_anim.firstFrame + cur_anim.numFrames - 1;
	const int time = cg.time ? cg.time : level.time;

	gi.G2API_SetAnimIndex(&ent->ghoul2[ent->playerModel],
		G_AnimGLAOffset(ent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
	for (const int bone : { ent->rootBone, ent->lowerLumbarBone, ent->motionBone })
	{
		if (bone != -1)
		{
			gi.G2API_SetBoneAnimIndex(&ent->ghoul2[ent->playerModel], bone, last_frame, last_frame + 1,
				BONE_ANIM_OVERRIDE_FREEZE, 1.0f, time, last_frame, 0);
		}
	}
}

// A save stores each character's animation set (animFileIndex) and the frames its bones are playing,
// but the models load their .gla with the style of this map load (G_LatchAnimationStyle). If the style
// was changed before loading the save, they no longer match.
// Part 1, called at the end of ReadLevel (all characters are loaded, the player's ClientSpawn has not
// run yet): pick the animation set again for every character and remember the ones that changed.
void G_RefreshAnimFileSetsAfterLoad()
{
	g_animRestartCount = 0;
	memset(g_animRestartPending, 0, sizeof g_animRestartPending);

	for (int i = 0; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !ent->client || !ent->NPC_type || !ent->NPC_type[0]
			|| ent->playerModel < 0 || !ent->ghoul2.IsValid())
		{
			continue;
		}

		const int old_index = ent->client->clientInfo.animFileIndex;
		G_LoadAnimFileSet(ent, ent->NPC_type);
		const int new_index = ent->client->clientInfo.animFileIndex;

		if (!ValidAnimFileIndex(new_index))
		{
			ent->client->clientInfo.animFileIndex = old_index; // keep what worked before
			continue;
		}
		if (new_index != old_index)
		{
			g_animRestartPending[i] = qtrue;
			g_animRestartCount++;
		}
	}
}

// Part 2, on the first frame after the load (level.time is set): restart the current animations of
// those characters with the frames of their new animation set.
static void G_RestartAnimsAfterLoad()
{
	const int changed = g_animRestartCount;
	g_animRestartCount = 0;

	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!g_animRestartPending[i])
		{
			continue;
		}
		g_animRestartPending[i] = qfalse;

		gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->client || ent->playerModel < 0 || !ent->ghoul2.IsValid()
			|| !ValidAnimFileIndex(ent->client->clientInfo.animFileIndex))
		{
			continue;
		}
		if (ent->client->isRagging)
		{
			continue; // the ragdoll moves the bones, not the animation
		}
		if (ent->health <= 0)
		{
			G_FreezeOnLastFrame(ent, ent->client->ps.legsAnim);
			continue;
		}

		// Same animations as before (the anim numbers are the same in every set), new frames.
		// No blend: the old frames belong to the other set.
		const int legs_anim = PM_HasAnimation(ent, ent->client->ps.legsAnim) ? ent->client->ps.legsAnim : BOTH_STAND1;
		const int torso_anim = PM_HasAnimation(ent, ent->client->ps.torsoAnim) ? ent->client->ps.torsoAnim : BOTH_STAND1;
		NPC_SetAnim(ent, SETANIM_LEGS, legs_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART, 0);
		NPC_SetAnim(ent, SETANIM_TORSO, torso_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART, 0);
	}

	gi.Printf("Animation Style %s: %i character(s) switched to the new animations.\n",
		g_ActivateAnimationStyle->integer == 1 ? "Master" : "Classic", changed);
}

// The player's animation style (DH 2026-11-02): with the Master style a style picked in the menu
// (g_PlayerAnimationStyle other than "default"); otherwise his own model's style, from its NPC file
// (client->parsedAnimationStyle, set by NPC_ParseParms and G_ChangePlayerModel).
Animationstyles_t G_PlayerAnimationStyleFor(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return CS_DEFAULT;
	}
	if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1 && g_PlayerAnimationStyle
		&& g_ActivateAnimationStyleSetting && g_ActivateAnimationStyleSetting->integer == 1) // 0: his model's own style
	{
		const int chosen = GetIDForString(AnimationstylesTable, g_PlayerAnimationStyle->string);
		if (chosen > CS_DEFAULT && chosen < CS_NUM_ANIMATION_STYLES)
		{
			return static_cast<Animationstyles_t>(chosen);
		}
	}
	const int own = ent->client->parsedAnimationStyle;
	return own > CS_DEFAULT && own < CS_NUM_ANIMATION_STYLES ? static_cast<Animationstyles_t>(own) : CS_DEFAULT;
}

// With the Master style the player picks which character's animations they use ("Select Animation Style"
// in the setup menus, or the "animationstyle" console command, which also sets g_PlayerAnimationStyle);
// "default" = his own model's style (G_PlayerAnimationStyleFor).
// Given to the player once they are in the map, and again every time the choice changes.
static void G_ApplyPlayerAnimationStyle()
{
	static int applied_modification = -1;
	static int applied_setting_modification = -1;

	if (g_ActivateAnimationStyle->integer != 1)
	{
		return; // Update 8 Classic: every character keeps its own animation set
	}
	gentity_t* player_ent = &g_entities[0];
	if (!player_ent->inuse || !player_ent->client)
	{
		return; // not spawned yet
	}
	if (g_playerAnimStyleApplied && applied_modification == g_PlayerAnimationStyle->modificationCount
		&& applied_setting_modification == g_ActivateAnimationStyleSetting->modificationCount)
	{
		return; // nothing new
	}
	g_playerAnimStyleApplied = qtrue;
	applied_modification = g_PlayerAnimationStyle->modificationCount;
	applied_setting_modification = g_ActivateAnimationStyleSetting->modificationCount;

	if (g_ActivateAnimationStyleSetting->integer != 1)
	{
		player_ent->client->animationstyle = G_PlayerAnimationStyleFor(player_ent); // his model's own style
		return;
	}

	const int style = GetIDForString(AnimationstylesTable, g_PlayerAnimationStyle->string);
	if (style < CS_DEFAULT || style >= CS_NUM_ANIMATION_STYLES)
	{
		gi.Printf(S_COLOR_RED "g_PlayerAnimationStyle: unknown animation style \"%s\", type animationstyle for the list.\n",
			g_PlayerAnimationStyle->string);
		return;
	}
	player_ent->client->animationstyle = style == CS_DEFAULT ? G_PlayerAnimationStyleFor(player_ent) : static_cast<Animationstyles_t>(style);
}

// Corpse interaction (Jace 2026-11-04, as SJE MP): walking or running into a dead body pushes it along (at most once per
// 100 ms) - and so does a crate that moves into it (DH 2026-12-11). A body thrown by an impact death starts its ragdoll even
// when slower than the 400 the air check wants.
static int s_corpseTouchTime[MAX_GENTITIES];

// A crate that moves - thrown, pushed, carried, sliding - pushes a body as one who walks into it does, a little faster than
// itself, so that the body goes ahead of it (DH 2026-12-11: "die müssen besser auf die Kisten reagieren"). In the physics
// a crate goes through a body (no wall, Jolt_Obstacle): once in it, the body is stuck in the crate's box and cannot be
// pushed out - so it is pushed a step before, where the crate will be in CORPSE_THING_AHEAD seconds (G_ThingVelocity).
// qtrue: it comes into the box 'mins' 'maxs' (round the body), its speed on the floor in 'move'.
static constexpr float CORPSE_THING_AHEAD = 0.15f;
static constexpr float CORPSE_THING_LOOK = 96.0f; // (a crate at 600 units / s, the most a push gives)

static qboolean G_CorpseThingAhead(const gentity_t* thing, const vec3_t mins, const vec3_t maxs, const gentity_t* corpse,
	vec3_t move)
{
	vec3_t vel = {};
	if (thing->client || thing->s.eType == ET_ITEM || !G_ThingVelocity(thing, vel))
	{
		return qfalse;
	}
	VectorSet(move, vel[0], vel[1], 0.0f);
	vec3_t to_body = {};
	for (int i = 0; i < 2; i++)
	{
		to_body[i] = (corpse->absmin[i] + corpse->absmax[i] - thing->absmin[i] - thing->absmax[i]) * 0.5f;
	}
	if (DotProduct(move, to_body) <= 0.0f)
	{
		return qfalse; // (going away from it)
	}
	for (int i = 0; i < 3; i++)
	{
		// its box now and where it will be, together
		const float ahead = vel[i] * CORPSE_THING_AHEAD;
		const float low = thing->absmin[i] + (ahead < 0.0f ? ahead : 0.0f);
		const float high = thing->absmax[i] + (ahead > 0.0f ? ahead : 0.0f);
		if (low > maxs[i] || high < mins[i])
		{
			return qfalse;
		}
	}
	return qtrue;
}

static void G_CorpseTouchPush(gentity_t* corpse)
{
	static gentity_t* touch[MAX_GENTITIES]; // static: too big for the stack
	vec3_t mins = {}, maxs = {}, look_mins = {}, look_maxs = {};

	if (!corpse->client || corpse->health > 0 && !G_RagFalling(corpse) || s_corpseTouchTime[corpse->s.number] > level.time
		|| corpse->client->NPC_class == CLASS_VEHICLE || G_RagDollDisallowedClass(corpse->client->NPC_class)
		|| G_JoltRagged(corpse))
	{
		return; // (a ragdoll of the physics world: the living push its limbs there, a crate meets it - g_ragphys.cpp)
	}
	VectorSet(mins, corpse->absmin[0] - 8, corpse->absmin[1] - 8, corpse->absmin[2]);
	VectorSet(maxs, corpse->absmax[0] + 8, corpse->absmax[1] + 8, corpse->absmax[2] + 8);
	// (a crate is looked for further out: G_CorpseThingAhead)
	VectorSet(look_mins, mins[0] - CORPSE_THING_LOOK, mins[1] - CORPSE_THING_LOOK, mins[2] - CORPSE_THING_LOOK);
	VectorSet(look_maxs, maxs[0] + CORPSE_THING_LOOK, maxs[1] + CORPSE_THING_LOOK, maxs[2]);
	const int num = gi.EntitiesInBox(look_mins, look_maxs, touch, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* other = touch[i];
		vec3_t move = {};
		float along = 0.6f; // (of his speed the body gets)

		if (!other || other == corpse)
		{
			continue;
		}
		if (other->client && other->health > 0)
		{
			if (other->absmin[0] > maxs[0] || other->absmin[1] > maxs[1] || other->absmin[2] > maxs[2]
				|| other->absmax[0] < mins[0] || other->absmax[1] < mins[1] || other->absmax[2] < mins[2])
			{
				continue; // (not at it: only a crate is looked for further out)
			}
			VectorSet(move, other->client->ps.velocity[0], other->client->ps.velocity[1], 0.0f);
		}
		else if (G_CorpseThingAhead(other, mins, maxs, corpse, move))
		{
			along = 1.1f;
		}
		else
		{
			continue;
		}
		const float speed = VectorLength(move);
		if (speed < 60.0f)
		{
			continue;
		}
		const float* cur = corpse->client->ps.velocity;
		if ((cur[0] * move[0] + cur[1] * move[1]) / speed >= speed * along)
		{
			continue; // already going along with him
		}
		corpse->client->ps.velocity[0] += move[0] * along;
		corpse->client->ps.velocity[1] += move[1] * along;
		if (corpse->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			// a body on the floor slides over it, a bit, whoever pushes it - one who walks into it or a crate (DH 2026-12-11:
			// "dass die Leiche wirklich ein Stück mitrutscht"). Lifted off it, it was on the floor again in the same pmove,
			// and a landing stops it dead (PM_CrashLand): it did not move by a hair.
		}
		else
		{
			corpse->client->ps.velocity[2] += 60.0f;
			corpse->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
		g_deathImpulseRagTime[corpse->s.number] = level.time + 300;
		s_corpseTouchTime[corpse->s.number] = level.time + 100;
		return;
	}
}

extern void G_SetSJEModeScope(const gentity_t* ent);

extern void G_RancorPitThink();
extern void G_FighterRoute_Frame();
extern qboolean G_ThingRun(gentity_t* ent);
extern void G_ThingsPhysicsFrame();

void G_RunFrame(const int level_time)
{
	PROFILE_ZONE("G_RunFrame");
	G_EnforceUpdateSettings();
	G_CheckAnimationStyleChange();
	G_ApplyPlayerAnimationStyle();
	G_RefreshPlayerStandIns();

	gentity_t* ent = nullptr;
	int ents_inuse = 0; // someone's gonna be pissed I put this here...
#if	AI_TIMERS
	AITime = 0;
	navTime = 0;
#endif//	AI_TIMERS

	level.framenum++;
	level.previousTime = level.time;
	level.time = level_time;
	G_Pazaak_RunFrame(); // a Pazaak match starts once the player sits
	g_entities[0].nearAllies = ENTITYNUM_NONE;

	if (g_animRestartCount)
	{
		G_RestartAnimsAfterLoad(); // after a loaded save changed characters' animation sets
	}

	//ResetTeamCounters();
	NAV::DecayDangerSenses();
	Rail_Update();
	Troop_Update();
	G_RancorPitThink(); // the rancor on mp/duel7, the wampa on mp/ctf2 + mp/duel9 (NPC_spawn.cpp)
	Pilot_Update();
	G_FighterRoute_Frame(); // ship_wp_show

	if (player && gi.WE_IsShaking(player->currentOrigin))
	{
		CGCam_Shake(0.45f, 100);
	}

	AI_UpdateGroups();
	G_CivilianThink(); // wandering civilians (2026-11-16, NPC_spawn)
	G_PostThink(); // sentries of open worlds (npc_post, NPC_spawn)

	//Look to clear out old events
	ClearPlayerAlertEvents();

	WorkshopThink();

	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;
		ents_inuse++;
		ent = &g_entities[i];
		G_SetSJEModeScope(ent); // cutscene / scripted event: g_SerenityJediEngineMode 0 while this entity runs

		// clear events that are too old
		if (level.time - ent->eventTime > EVENT_VALID_MSEC)
		{
			if (ent->s.event)
			{
				ent->s.event = 0; // &= EV_EVENT_BITS;
				if (ent->client)
				{
					ent->client->ps.externalEvent = 0;
				}
			}
			if (ent->freeAfterEvent)
			{
				// tempEntities or dropped items completely go away after their event
				G_FreeEntity(ent);
				continue;
			}
		}

		// temporary entities don't think
		if (ent->freeAfterEvent)
			continue;

		G_CheckTasksCompleted(ent);

		G_Roff(ent);

		if (ent->client && ent->svFlags & SVF_USE_CURRENT_ORIGIN && !G_JoltRagLed(ent))
		{// 2026-12-22: only one who hangs in a grip has it (G_JoltRagFrame) - a loaded game keeps it, the ragdoll it was for is
			// not. The living and the dead, so not with PMF_RAG_LYING in G_RagFallFrame
			ent->svFlags &= ~SVF_USE_CURRENT_ORIGIN;
			VectorCopy(ent->client->ps.origin, ent->currentOrigin);
		}

		if (ent->client && ent->health <= 0)
		{// walking into a body pushes it (Jace 2026-11-04)
			G_CorpseTouchPush(ent);
		}
		else if (ent->client)
		{// one knocked down as a ragdoll: held down, and got up when it lies still (DH 2026-12-11) - till then a body
			// that is pushed as any other (a crate that comes on does not go into him)
			G_RagFallFrame(ent);
			if (G_RagFalling(ent))
			{
				G_CorpseTouchPush(ent);
			}
		}

		if (!ent->client)
		{
			if (!(ent->svFlags & SVF_SELF_ANIMATING))
			{
				//FIXME: make sure this is done only for models with frames?
				//Or just flag as animating?
				if (ent->s.eFlags & EF_ANIM_ONCE)
				{
					ent->s.frame++;
				}
				else if (!(ent->s.eFlags & EF_ANIM_ALLFAST))
				{
					G_Animate(ent);
				}
			}
		}
		G_CheckSpecialPersistentEvents(ent);

		{
			// a thing that is held, thrown or stacked moves by its own rules (g_things.cpp, DH 2026-12-08)
			if (G_ThingRun(ent))
			{
				continue;
			}
		}

		if (ent->s.eType == ET_MISSILE)
		{
			G_RunMissile(ent);
			continue;
		}

		if (ent->s.eType == ET_ITEM)
		{
			G_RunItem(ent);
			continue;
		}

		if (ent->s.eType == ET_MOVER)
		{
			// FIXME string comparison in per-frame thinks wut???
			if (ent->model && Q_stricmp("models/test/mikeg/tie_fighter.md3", ent->model) == 0)
			{
				TieFighterThink(ent);
			}
			G_RunMover(ent);
			continue;
		}

		//The player
		if (i == 0 && ent->client) // the player (entity 0 always has a client; the check is for code analysis, C6011)
		{
			if (ent->client->ps.powerups[PW_CLOAKED])
			{
				//using cloak, drain battery
				if (ent->client->cloakDebReduce < level.time)
				{
					ent->client->ps.cloakFuel--;

					if (ent->client->ps.cloakFuel <= 0)
					{
						//turn it off
						ent->client->ps.cloakFuel = 0;
						player_Decloak(ent);
					}
					ent->client->cloakDebReduce = level.time + CLOAK_DEFUEL_RATE;
				}
			}
			else if (ent->client->ps.cloakFuel < 100)
			{
				//recharge cloak
				if (ent->client->cloakDebRecharge < level.time && !ent->client->ps.powerups[PW_CLOAKED])
				{
					ent->client->ps.cloakFuel++;
					ent->client->cloakDebRecharge = level.time + CLOAK_REFUEL_RATE;
				}
			}

			if (ent->client->ps.powerups[PW_GALAK_SHIELD])
			{
				if (ent->client->BarrierDebReduce < level.time)
				{
					ent->client->ps.BarrierFuel--;

					if (ent->client->ps.BarrierFuel <= 0)
					{
						//turn it off
						ent->client->ps.BarrierFuel = 0;
						RemoveBarrier(ent);
					}

					if (ent->client->NPC_class == CLASS_DROIDEKA)
					{
						ent->client->BarrierDebReduce = level.time + DROIDEKA_BARRIER_DEFUEL_RATE;
					}
					else
					{
						ent->client->BarrierDebReduce = level.time + BARRIER_DEFUEL_RATE;
					}
				}
			}
			else if (ent->client->ps.BarrierFuel < 100)
			{
				//recharge cloak
				if (ent->client->BarrierDebRecharge < level.time && !ent->client->ps.powerups[PW_GALAK_SHIELD])
				{
					ent->client->ps.BarrierFuel++;
					ent->client->BarrierDebRecharge = level.time + BARRIER_REFUEL_RATE;
				}
			}

			// decay batteries if the goggles are active
			if (cg.zoomMode == 1 && ent->client->ps.batteryCharge > 0)
			{
				ent->client->ps.batteryCharge--;
			}
			else if (cg.zoomMode == 3 && ent->client->ps.batteryCharge > 0)
			{
				ent->client->ps.batteryCharge -= 2;

				if (ent->client->ps.batteryCharge < 0)
				{
					ent->client->ps.batteryCharge = 0;
				}
			}

			if (ent->client->isHacking)
			{ //hacking checks
				gentity_t* hacked = &g_entities[ent->client->isHacking];
				vec3_t angDif = {};

				VectorSubtract(ent->client->ps.viewangles, ent->client->hackingAngles, angDif);

				if (ent->client->ps.torsoAnim != BOTH_CONSOLE1)
				{ //have to keep holding use
					ent->client->isHacking = 0;
					ent->client->ps.hackingTime = 0;
				}
			}

			//////////////////////JETPACKFUEL//////////////////////////////////////////////////////////

			if (g_SerenityJediEngineMode->integer)
			{
				if ((ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)) && (ent->client->jetPackOn || ent->client->flamethrowerOn))
				{
					//using jetpack, drain fuel
					if (ent->client->jetPackDebReduce < level.time)
					{
						if ((ent->client->usercmd.forwardmove || ent->client->usercmd.upmove || ent->client->usercmd.
							rightmove) && ent->client->jetPackOn && !ent->client->flamethrowerOn)
						{
							//take more if they're thrusting (usercmd: pers.cmd is never filled in SP)
							//2, not 10: since the usercmd fix (item 307) this really applies, and 10 emptied the tank in
							//about 2.5 s of flight. 2 = about 12.5 s of thrust. Flamethrower in flight keeps its 4 (below).
							ent->client->ps.jetpackFuel -= 2;
						}
						else if (ent->client->flamethrowerOn && ent->client->jetPackOn)
						{
							ent->client->ps.jetpackFuel -= 4;
						}
						else if (ent->client->ps.groundEntityNum == ENTITYNUM_NONE)
						{
							//in midair
							ent->client->ps.jetpackFuel--;
						}
						else if (ent->client->flamethrowerOn || ent->client->jetPackOn)
						{
							ent->client->ps.jetpackFuel--;
						}

						if (ent->client->ps.jetpackFuel <= 0)
						{
							//turn it off
							ent->client->ps.jetpackFuel = 0;
							Jetpack_Off(ent);
							if (JET_Flying(ent))
							{
								jet_fly_stop(ent);
							}
							Boba_StopFlameThrower(ent);
						}
						ent->client->jetPackDebReduce = level.time + JETPACK_DEFUEL_RATE;
					}
				}
				else if (ent->client->ps.jetpackFuel < 100 && ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//recharge jetpack
					if (ent->client->jetPackDebRecharge < level.time && !ent->client->flamethrowerOn && !ent->client->
						jetPackOn)
					{
						ent->client->ps.jetpackFuel++;
						ent->client->jetPackDebRecharge = level.time + JETPACK_RECHARGE_RATE;
					}
				}
			}

			if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING)
			{
				//using sprint fuel
				// (only while he really moves - lastMoveTime is kept by Pmove from the way he really got on. Standing with a
				// sprint flag left set, e.g. pressed against a wall, cost stamina all the time; Bug 72, DH 2026-12-01)
				if (ent->client->sprintDebReduce < level.time && level.time - ent->lastMoveTime <= 250)
				{
					ent->client->ps.sprintFuel--;

					if (ent->client->ps.sprintFuel <= 0)
					{
						//turn it off
						ent->client->ps.sprintFuel = 0;
					}
					ent->client->sprintDebReduce = level.time + SPRINT_DEFUEL_RATE;
				}
			}
			else if (ent->client->ps.sprintFuel < 100 &&
				!ent->client->IsSprinting &&
				!(ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING))
			{
				//recharge sprint
				if (ent->client->sprintkDebRecharge < level.time)
				{
					ent->client->ps.sprintFuel++;
					if (PM_RestAnim(ent->client->ps.legsAnim) || PM_CrouchAnim(ent->client->ps.legsAnim))
					{
						ent->client->sprintkDebRecharge = level.time + ENHANCED_REFUEL_RATE;
					}
					else
					{
						if (ent->client->ps.sprintFuel < 15)
						{
							ent->client->sprintkDebRecharge = level.time + SPRINT_SLOW_REFUEL_RATE;
						}
						else
						{
							ent->client->sprintkDebRecharge = level.time + JETPACK_REFUEL_RATE;
						}
					}
				}
			}

			G_CheckEndLevelTimers(ent);
			//Recalculate the nearest waypoint for the coming NPC updates
			NAV::GetNearestNode(ent);

			if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
			{
				IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
			}
			//dead
			if (ent->health <= 0)
			{
				if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//on the ground
					pitch_roll_for_slope(ent);
				}
			}

			continue; // players are ucmd driven
		}

		G_RunThink(ent); // be aware that ent may be free after returning from here, at least one func frees them
		ClearNPCGlobals(); //	but these 2 funcs are ok
		//UpdateTeamCounters( ent );	//	   to call anyway on a freed ent.
	}
	G_SetSJEModeScope(nullptr); // between entities only the cutscene camera counts
	{
		// the physics world goes on also in a frame no thing ran (a map without crates: its ragdolls, g_ragphys.cpp)
		G_ThingsPhysicsFrame();
	}

	// holstered sabers make room for the holstered guns on the hips (wp_saber.cpp)
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (g_entities[i].inuse && g_entities[i].client)
		{
			WP_SaberHolsterCheckGuns(&g_entities[i]);
		}
	}

	// perform final fixups on the player
	ent = &g_entities[0];
	if (ent->inuse)
	{
		ClientEndFrame(ent);
	}
	if (g_numEntities->integer)
	{
		gi.Printf(S_COLOR_WHITE"Number of Entities in use : %d\n", ents_inuse);
	}
	//DEBUG STUFF
	NAV::ShowDebugInfo(ent->currentOrigin, ent->waypoint);
	NPC_ShowDebugInfo();

	G_DynamicMusicUpdate();

#if	AI_TIMERS
	AITime -= navTime;
	if (AITime > 20)
	{
		gi.Printf(S_COLOR_RED"ERROR: total AI time: %d\n", AITime);
	}
	else if (AITime > 10)
	{
		gi.Printf(S_COLOR_YELLOW"WARNING: total AI time: %d\n", AITime);
	}
	else if (AITime > 2)
	{
		gi.Printf(S_COLOR_GREEN"total AI time: %d\n", AITime);
	}
	if (navTime > 20)
	{
		gi.Printf(S_COLOR_RED"ERROR: total nav time: %d\n", navTime);
	}
	else if (navTime > 10)
	{
		gi.Printf(S_COLOR_YELLOW"WARNING: total nav time: %d\n", navTime);
	}
	else if (navTime > 2)
	{
		gi.Printf(S_COLOR_GREEN"total nav time: %d\n", navTime);
	}
#endif//	AI_TIMERS

	extern int delayedShutDown;
	if (g_delayedShutdown->integer && delayedShutDown != 0 && delayedShutDown < level.time)
	{
		assert(0);
		G_Error("Game Errors. Scroll up the console to read them.\n");
	}

#ifdef _DEBUG
	if (!(level.framenum & 0xff))
	{
		ValidateInUseBits();
	}
#endif
}

extern qboolean player_locked;

void G_LoadSave_WriteMiscData()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.write_chunk<int32_t>(
		INT_ID('L', 'C', 'K', 'D'),
		player_locked);
}

void G_LoadSave_ReadMiscData()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.read_chunk<int32_t>(
		INT_ID('L', 'C', 'K', 'D'),
		player_locked);
}

IGhoul2InfoArray& TheGameGhoul2InfoArray()
{
	return gi.TheGhoul2InfoArray();
}