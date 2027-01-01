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

#include "game/shr_names.h"

#include "game/g_local.h"
#include "game/g_things.h"
#include "game/g_grievous.h"
#include "game/md_physics.h"
#ifdef SP_GAME
#include "q_profile.h"
#include "game/g_pazaak.h"
#include "game/g_functions.h"
#include "game/Q3_Interface.h"
#include "game/g_roff.h"
#include "game/g_navigator.h"
#include "game/b_local.h"
#include "game/anims.h"
#include "game/objectives.h"
#include "cgame/cg_local.h"	// yeah I know this is naughty, but we're shipping soon...

//rww - RAGDOLL_BEGIN
#include "ghoul2/ghoul2_gore.h"
//rww - RAGDOLL_END

#include "qcommon/ojk_saved_game_helper.h"
#include "qcommon/md_animsets.h"
#include <rd-common/mdx_format.h>

extern void Rail_Initialize();
extern void Rail_Update();
extern void Rail_Reset();

extern void Troop_Initialize();
extern void Troop_Update();
extern void Troop_Reset();

extern void Pilot_Reset();
extern void Pilot_Update();

extern void G_ASPreCacheFree();

int eventClearTime = 0;

extern qboolean g_bCollidableRoffs;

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

extern void G_PostThink(void);
extern void G_CivilianThink(void);
void G_RunFrame(int level_time);
extern void G_RefreshPlayerStandIns(); // g_client.cpp: a scene's figure for the player has his look
extern void G_ForgetPlayerStandIns();
extern void WP_SaberHolsterCheckGuns(gentity_t* ent);
void G_EnforceUpdateSettings();
static void G_LatchAnimationStyle();
static int g_animRestartCount = 0;                    // characters whose animation set changed in the last loaded save
static qboolean g_animRestartPending[MAX_GENTITIES]; // which ones (G_RefreshAnimFileSetsAfterLoad)
static qboolean g_playerAnimStyleApplied = qfalse;    // g_PlayerAnimationStyle given to the player on this map
void ClearNPCGlobals();
extern void AI_UpdateGroups();
extern void NPC_ShowDebugInfo();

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
	VectorCopy(player->SHR_currentOrigin, center);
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

		if (!SHR_InPVS(player->SHR_currentOrigin, ent->SHR_currentOrigin))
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
					const int distSq = DistanceSquared(ent->SHR_currentOrigin, player->SHR_currentOrigin);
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
					break;
				case AEL_SUSPICIOUS:
					break;
				case AEL_MINOR:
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
#else
#include "game/g_pazaak.h"
#include "game/g_ICARUScb.h"
#include "game/g_nav.h"
#include "game/bg_saga.h"
#include "game/b_local.h"
#include "game/g_dynmusic.h"
#include "game/anims.h"
#include <qcommon/q_color.h>
#if defined(_WIN32)
#include <corecrt.h>
#endif
#include <time.h>
#include <stdarg.h>
#include <search.h>
#include "game/b_public.h"
#include "game/g_public.h"
#include <qcommon/q_shared.h>
#include <qcommon/q_math.h>
#include "game/surfaceflags.h"
#include <ctype.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "game/bg_public.h"
#include "game/g_team.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>
#define RAGFALL_LEAST_MS 1200 // ms: he lies at least so long
#define RAGFALL_KNOCK_LEFT 300 // ... a knockdown with less than this left is not one that begins
#define RAGFALL_KNOCK_LEAST 600 // ms: one knocked down lies at least so long ...
#define CORPSE_THING_LOOK 96.0f // (a crate at 600 units / s, the most a push gives)
#define CORPSE_THING_AHEAD 0.15f
#include "ghoul2/G2.h" // BONE_ANIM_OVERRIDE_FREEZE (a jolt rag's getup pose)
#include "rd-common/tr_types.h" // saber slice helpers (SaberSlice_*)
static void TransitionBetweenState(void);
extern gentity_t* player;
extern ragFall_t s_ragFall[MAX_GENTITIES];
extern int s_ragFallAnimWas[MAX_GENTITIES];

level_locals_t level;

int eventClearTime = 0;
static int navCalcPathTime = 0;

int killPlayerTimer = 0;

gentity_t g_entities[MAX_GENTITIES];
gclient_t g_clients[MAX_CLIENTS];

qboolean gDuelExit = qfalse;
extern void G_LimbBodyReset(void); // g_limbbody.c
extern void G_CivilianThink(void);
extern void G_NPCWorldEffects(gentity_t* ent); // (2026-12-14) drowning, lava / slime, poison, stun, space for NPCs (g_active.c)
void G_ROFF_NotetrackCallback(gentity_t* cent, const char* notetrack);

extern stringID_table_t setTable[];

qboolean G_ParseSpawnVars(qboolean inSubBSP);
void G_SpawnGEntityFromSpawnVars(qboolean inSubBSP);
int NAVNEW_ClearPathBetweenPoints(vec3_t start, vec3_t end, vec3_t mins, vec3_t maxs, int ignore, int clipmask);
qboolean NAV_CheckNodeFailedForEnt(const gentity_t* ent, int nodeNum);
void CP_FindCombatPointWaypoints(void);
extern void WP_BlockPointsUpdate(const gentity_t* self);
extern void WP_NPCBlockPointsRegen(const gentity_t* ent);
#endif

/*
================
G_FindTeams

Chain together all entities with a matching team field.
Entity teams are used for item groups and multi-entity mover groups.

All but the first will have the FL_TEAMSLAVE flag set and teammaster field set
All but the last will have the teamchain field set to the next one
================
*/
static void G_FindTeams(void)
{
#ifdef SP_GAME
	int c = 0;
	int c2 = 0;
	for (int i = MAX_CLIENTS; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;
		gentity_t* e = &g_entities[i];
#else
	gentity_t* e = NULL, * e2 = NULL;
	int i = 0, j = 0;

	int c = 0;
	int c2 = 0;
	for (i = MAX_CLIENTS, e = g_entities + i; i < level.num_entities; i++, e++)
	{
		if (!e->inuse)
			continue;
#endif

		if (!e->team)
			continue;
		if (e->flags & FL_TEAMSLAVE)
			continue;
#ifdef SP_GAME
		e->teammaster = e;
		c++;
		c2++;
		for (int j = i + 1; j < globals.num_entities; j++)
		{
			if (!PInUse(j))
				continue;

			gentity_t* e2 = &g_entities[j];
#else
		if (e->r.contents == CONTENTS_TRIGGER)
			continue; //triggers NEVER link up in teams!
		e->teammaster = e;
		c++;
		c2++;
		for (j = i + 1, e2 = e + 1; j < level.num_entities; j++, e2++)
		{
			if (!e2->inuse)
				continue;
#endif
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
#ifdef SP_GAME
					e->targetname = G_NewString(e2->targetname);
#else
					e->targetname = e2->targetname;
#endif
					e2->targetname = NULL;
				}
			}
		}
		}
	}

#ifdef SP_GAME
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
	g_sex = gi.cvar("sex", "m", CVAR_USERINFO | CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_spskill = gi.cvar("g_spskill", "3", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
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
	g_saberRealisticCombat = gi.cvar("g_saberMoreRealistic", "2", CVAR_ARCHIVE);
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
	g_char_skin_head = gi.cvar("g_char_skin_head", "head_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_skin_torso = gi.cvar("g_char_skin_torso", "torso_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_skin_legs = gi.cvar("g_char_skin_legs", "lower_d1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_red = gi.cvar("g_char_color_red", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_green = gi.cvar("g_char_color_green", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_char_color_blue = gi.cvar("g_char_color_blue", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber = gi.cvar("g_saber", "single_1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber2 = gi.cvar("g_saber2", "", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_saber_color = gi.cvar("g_saber_color", "green", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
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
	g_NPCsabertwo = gi.cvar("g_NPCsabertwo", "", CVAR_ARCHIVE | CVAR_NORESTART);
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

	g_noIgniteTwirl = gi.cvar("g_noIgniteTwirl", "0", CVAR_ARCHIVE); //if 1, don't do ignite twirl

	g_SerenityJediEngineMode = gi.cvar("g_SerenityJediEngineMode", "2", CVAR_ARCHIVE); //Alternate saber combat system (default 0 as cgame / ui / MD 8; was "2")
	G_InitSJEModeScope(); // cutscenes and scripted events run with mode 0 (g_active.cpp)

	g_SaberPerfectBlockingTimerMissile = gi.cvar("g_SaberPerfectBlockingTimerMissile", "750", CVAR_ARCHIVE);
	//Alternate saber combat system 3 sec

	g_SaberPerfectBlockingTimerEasy = gi.cvar("g_SaberPerfectBlockingTimerEasy", "500", CVAR_ARCHIVE); // 2026-11-10: one table in SJE + MD 9, SP + MP (500 / 200 / 80, was 250 / 150 / 50)
	//Alternate saber combat system 2 sec
	g_SaberPerfectBlockingTimerNormal = gi.cvar("g_SaberPerfectBlockingTimerNormal", "200", CVAR_ARCHIVE);
	//Alternate saber combat system 1.5 sec
	g_SaberPerfectBlockingTimerHard = gi.cvar("g_SaberPerfectBlockingTimerHard", "80", CVAR_ARCHIVE);
	//Alternate saber combat system 1 sec

	g_SaberAttackSpeedMD = gi.cvar("g_SaberAttackSpeedMD", "1", CVAR_ARCHIVE); //how fast saber animations run

	g_VaderBreath = gi.cvar("g_VaderBreath", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	com_outcast = gi.cvar("com_outcast", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_gundismemberment = gi.cvar("g_gundismemberment", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_update9firststartup = gi.cvar("g_update9firststartup", "1", CVAR_ARCHIVE);

	g_totgfirststartup = gi.cvar("g_totgfirststartup", "1", 0);

	g_allowgunnerbash = gi.cvar("g_allowgunnerbash", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	// Squad tactics: only g_squadAdvancers gunners per target push in, the others hold position (AI_Stormtrooper.cpp)
	g_squadTactics = gi.cvar("g_squadTactics", "1", CVAR_ARCHIVE);
	g_saberTargetLock = gi.cvar("g_saberTargetLock", "1", CVAR_ARCHIVE); // hold block with a saber: the view turns to the enemy nearest the crosshair
	g_vehicleTargetLock = gi.cvar("g_vehicleTargetLock", "1", CVAR_ARCHIVE); // hold block piloting an armed vehicle: it steers gently to the enemy nearest the crosshair
	g_gunTargetLock = gi.cvar("g_gunTargetLock", "1", CVAR_ARCHIVE); // 1: aiming a gun (walk + block), 2: any gun in the hand - the aim is pulled onto the enemy nearest the crosshair (a small arc)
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
	g_saberscanstickinenemy = gi.cvar("g_saberscanstickinenemy", "1", CVAR_ARCHIVE);
	g_saberscanstickinwall = gi.cvar("g_saberscanstickinwall", "1", CVAR_ARCHIVE);
	g_candojumpdash = gi.cvar("g_candojumpdash", "1", CVAR_ARCHIVE);
	g_candodoublejump = gi.cvar("g_candodoublejump", "1", CVAR_ARCHIVE);

	in_joystick = gi.cvar("in_joystick", "1", CVAR_ARCHIVE_ND | CVAR_LATCH);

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

	g_WeaponRemovalTime = gi.cvar("g_WeaponRemovalTime", "30", CVAR_ARCHIVE);
	//number of seconds weapons stick around for, at least... 0 = never go away

	g_IconBackgroundSlow = gi.cvar("g_iconbackgroundslow", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_allowcallout = gi.cvar("g_allowattackorder", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_remove_unused_weapons = gi.cvar("g_removedroppedweapons", "0", CVAR_ARCHIVE);

	g_allowslipping = gi.cvar("g_allowslipping", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	g_npcQuickGetUp = gi.cvar("g_npcQuickGetUp", "1", CVAR_ARCHIVE);

	g_RealisticBlockingMode = gi.cvar("g_RealisticBlockingMode", "1", CVAR_ARCHIVE); //Alternate saber combat system

	g_debugFatigueBars = gi.cvar("cg_drawfatiguepointbar", "0", CVAR_ARCHIVE);

	g_AdvancedWeaponPickup = gi.cvar("g_AdvancedWeaponPickup", "1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_Advancedaitalk = gi.cvar("g_Advancedaitalk", "1", CVAR_ARCHIVE);

	com_kotor = gi.cvar("com_kotor", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	g_attackskill = gi.cvar("g_attackskill", "3", CVAR_ARCHIVE);

	g_npcSpecialAttackFreq = gi.cvar("g_npcSpecialAttackFreq", "0.7", CVAR_ARCHIVE);

	g_saberLockCinematicCamera = gi.cvar("g_saberLockCinematicCamera", "1", CVAR_ARCHIVE);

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
	gi.cvar("g_npcReactionDelay", "0", CVAR_ARCHIVE);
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
extern void MD_Catch_Clear(); // md_catch.cpp
extern void G_FighterRoute_Load();

void G_RagFallClear();

extern void G_LimbBodyReset(); // g_combat.cpp (g_limbbody.h): no cut-off part is a body yet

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

	SHR_Print("------- Game Initialization -------\n");
	SHR_Print("gamename: %s\n", GAMEVERSION);
	SHR_Print("gamedate: %s\n", SOURCE_DATE);

	srand(randomSeed);

	G_InitCvars();
	MD_Catch_Clear();
	WP_RepulseClearPending(); // per-entity Repulse blasts / saber relights of the last level or game
	G_RagFallClear(); // the knocked down who lay as ragdolls in the last level or game
	G_EnforceUpdateSettings();

	// the animation style of this map, before any model or animation.cfg is loaded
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
		G_LimbBodyReset(); // (no part of the last level is a body: g_limbbody.c)
		G_ThingsReset(); // (nor a thing somebody holds: g_things.c)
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

extern "C" Q_EXPORT game_export_t* QDECL GetGameAPI(const game_import_t * import)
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

static void G_CheckTasksCompleted(gentity_t * ent)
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
#endif

static void G_CheckSpecialPersistentEvents(gentity_t * ent)
{
	//special-case alerts that would be a pain in the ass to have the ent's think funcs generate
	if (ent == NULL)
	{
		return;
	}
	if (ent->s.eType == ET_MISSILE && ent->s.weapon == WP_THERMAL && ent->s.pos.trType == TR_STATIONARY)
	{
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
			//events were just cleared out so add me again
#ifdef SP_GAME
			AddSoundEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
			AddSightEvent(ent->owner, ent->currentOrigin, ent->splashRadius * 2, AEL_DANGER);
#else
			AddSoundEvent(&g_entities[ent->s.owner], ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, qfalse,
				qtrue);
			AddSightEvent(&g_entities[ent->s.owner], ent->r.currentOrigin, ent->splashRadius * 2, AEL_DANGER, 0);
#endif
		}
	}
	if (ent->forcePushTime >= level.time)
	{
		//being pushed
		if (eventClearTime == level.time + ALERT_CLEAR_TIME)
		{
#ifdef SP_GAME
			//events were just cleared out so add me again
			//NOTE: presumes the player did the pushing, this is not always true, but shouldn't really matter?
			if (ent->item && ent->item->giTag == INV_SECURITY_KEY)
			{
				AddSightEvent(player, ent->currentOrigin, 128, AEL_DISCOVERED); //security keys are more important
			}
			else
			{
#endif
				//events were just cleared out so add me again
				//NOTE: presumes the player did the pushing, this is not always true, but shouldn't really matter?
				//if ( ent->item && ent->item->giTag == INV_SECURITY_KEY )
				//{
				//AddSightEvent( player, ent->r.currentOrigin, 128, AEL_DISCOVERED, 0);//security keys are more important
				//}
				//else
				//{
				AddSightEvent(player, ent->SHR_currentOrigin, 128, AEL_SUSPICIOUS, 0.0f);
#ifdef SP_GAME
				//hmm... or should this always be discovered?
			}
#endif
			//hmm... or should this always be discovered?
			//}
		}
	}
	if (ent->SHR_contents == CONTENTS_LIGHTSABER && !Q_stricmp("lightsaber", ent->classname))
	{
		//lightsaber
#ifdef SP_GAME
		if (ent->owner && ent->owner->client)
		{
			if (ent->owner->client->ps.SaberLength() > 0)
			{
				//it's on
				//sight event
				AddSightEvent(ent->owner, ent->currentOrigin, 512, AEL_DISCOVERED);
#else
		// (2026-12-24: s.owner is only set for a saber that was knocked out of his hand. All others counted as the first
		// player's, the enemies' too, and only with every blade on)
		gentity_t* saber_own = &g_entities[ent->r.ownerNum];

		if (saber_own->inuse && saber_own->client && saber_own->health > 0)
		{
			if (saber_own->client->ps.saberHolstered < 2)
			{
				static int lit_time[MAX_GENTITIES] = { 0 }; // when it was last seen on
				const playerState_t* ps = &saber_own->client->ps;
				const float blade = saber_own->client->saber[0].blade[0].lengthMax;

				if (lit_time[ent->r.ownerNum] > level.time || level.time - lit_time[ent->r.ownerNum] > 200)
				{
					// just turned on: they hear it (SP: WP_SaberUpdateOldBladeData)
					AddSoundEvent(saber_own, ent->r.currentOrigin, 256, AEL_SUSPICIOUS, qfalse,
						ps->groundEntityNum == ENTITYNUM_WORLD ? qtrue : qfalse);
				}
				lit_time[ent->r.ownerNum] = level.time;
				if ((ps->saberInFlight || ps->weaponTime && !Q_irand(0, 100)) && !Q_irand(0, 10))
				{
					// enemies run from a lit saber in flight or from him when he attacks (SP: WP_RunSaber)
					AddSightEvent(saber_own, ent->r.currentOrigin, blade * 3, AEL_DANGER, 100);
				}
				//it's on
				//sight event
				AddSightEvent(saber_own, ent->r.currentOrigin, 512, AEL_DISCOVERED, 0);
#endif
			}
		}
			}
		}

#ifndef SP_GAME
sharedBuffer_t gSharedBuffer;

extern void INV_KeysReset(void);

static void G_CacheGametype(void)
{
	// check some things
	if (g_gametype.string[0] && isalpha(g_gametype.string[0]))
	{
		const int gt = BG_GetGametypeForString(g_gametype.string);
		if (gt == -1)
		{
			trap->Print("Gametype '%s' unrecognised, defaulting to FFA/Deathmatch\n", g_gametype.string);
			level.gametype = GT_FFA;
		}
		else
			level.gametype = gt;
	}
	else if (g_gametype.integer < 0 || g_gametype.integer >= GT_MAX_GAME_TYPE)
	{
		trap->Print("g_gametype %i is out of range, defaulting to 0 (FFA/Deathmatch)\n", g_gametype.integer);
		level.gametype = GT_FFA;
	}
	else
		level.gametype = atoi(g_gametype.string);

	bg_shotClip = level.gametype == GT_SINGLE_PLAYER ? CONTENTS_SHOTCLIP : 0; // SP's MASK_SHOT (bg_public.h)
	// SP's numbers for the weapons, the Force and the moves (bg_pmove.c; the players' games do the same from the server info)
	BG_SPNumbers(level.gametype, g_missionSPWeapons.integer, g_missionSPForce.integer, g_missionSPMoves.integer,
		g_missionSPSaber.integer);
	bg_opaqueMask = level.gametype == GT_SINGLE_PLAYER ? MASK_OPAQUE_SP : MASK_OPAQUE_BASE; // SP's MASK_OPAQUE

	trap->Cvar_Set("g_gametype", va("%i", level.gametype));
	trap->Cvar_Update(&g_gametype);
}

static void G_CacheMapname(const vmCvar_t * mapname)
{
	Com_sprintf(level.mapname, sizeof level.mapname, "maps/%s.bsp", mapname->string);
}

// creates a ctf flag spawn point
extern void sje_set_entity_field(gentity_t * ent, const char* key, const char* value);
extern void sje_spawn_entity(gentity_t * ent);
extern void sje_main_set_entity_field(const gentity_t * ent, const char* key, const char* value);
extern void sje_main_spawn_entity(gentity_t * ent);

static void sje_create_info_player_deathmatch(const int x, const int y, const int z, const int yaw)
{
	gentity_t* spawn_ent = G_Spawn();
	if (spawn_ent)
	{
		const gentity_t* spawn_point_ent = NULL;

		for (int i = 0; i < level.num_entities; i++)
		{
			const gentity_t* this_ent = &g_entities[i];
			if (Q_stricmp(this_ent->classname, "info_player_deathmatch") == 0)
			{
				// found the original SP map spawn point
				spawn_point_ent = this_ent;
				break;
			}
		}

		sje_set_entity_field(spawn_ent, "classname", "info_player_deathmatch");
		sje_set_entity_field(spawn_ent, "origin", va("%d %d %d", x, y, z));
		sje_set_entity_field(spawn_ent, "angles", va("0 %d 0", yaw));
		if (spawn_point_ent && spawn_point_ent->target)
		{
			// setting the target for SP map spawn points so they will work properly
			sje_set_entity_field(spawn_ent, "target", spawn_point_ent->target);
		}

		sje_spawn_entity(spawn_ent);
	}
}

static void sje_create_ctf_flag_spawn(const int x, const int y, const int z, const qboolean redteam)
{
	gentity_t* spawn_ent = G_Spawn();
	if (spawn_ent)
	{
		if (redteam == qtrue)
			sje_set_entity_field(spawn_ent, "classname", "team_CTF_redflag");
		else
			sje_set_entity_field(spawn_ent, "classname", "team_CTF_blueflag");

		sje_set_entity_field(spawn_ent, "origin", va("%d %d %d", x, y, z));
		sje_spawn_entity(spawn_ent);
	}
}

// creates a ctf player spawn point
static void sje_create_ctf_player_spawn(const int x, const int y, const int z, const int yaw, const qboolean redteam,
	const qboolean team_begin_spawn_point)
{
	gentity_t* spawn_ent = G_Spawn();
	if (spawn_ent)
	{
		if (redteam == qtrue)
		{
			if (team_begin_spawn_point == qtrue)
				sje_set_entity_field(spawn_ent, "classname", "team_CTF_redplayer");
			else
				sje_set_entity_field(spawn_ent, "classname", "team_CTF_redspawn");
		}
		else
		{
			if (team_begin_spawn_point == qtrue)
				sje_set_entity_field(spawn_ent, "classname", "team_CTF_blueplayer");
			else
				sje_set_entity_field(spawn_ent, "classname", "team_CTF_bluespawn");
		}

		sje_set_entity_field(spawn_ent, "origin", va("%d %d %d", x, y, z));
		sje_set_entity_field(spawn_ent, "angles", va("0 %d 0", yaw));

		sje_spawn_entity(spawn_ent);
	}
}

// used to fix func_door entities in SP maps that wont work and must be removed without causing the door glitch
static void fix_sp_func_door(gentity_t * ent)
{
	ent->spawnflags = 0;
	ent->flags = 0;
	GlobalUse(ent, ent, ent);
	G_FreeEntity(ent);
}

/*
============
G_InitGame

============
*/
gentity_t* SelectRandomDeathmatchSpawnPoint(qboolean isbot);
extern void InitSpawnScriptValues(void);
extern void Load_Autosaves(void);

/*
============
MovieDuels: animation style (SP g_ActivateAnimationStyle / g_animationStyleActive, g_main.cpp)

The host's / server's setting g_ActivateAnimationStyle (0 Classic, 1 Master) is used in every game, solo, listen
server or dedicated (online since 2026-11-02, DH). With Master every player picks his own style in his menu (userinfo
md_animstyle, "default" = his model's style; g_client.c G_AnimStyleForClient), bots and NPCs use their model's style,
and a client without Update 9 (userinfo md_version < 9) is refused at connect. Classic: every model plays its own
dedicated animation set. md_soloGame still tells the menus whether the game is solo.

The style in force is latched at map load into g_animationStyleActive (systeminfo, so every client gets it before
its models load). The renderers (which GLA a model loads), bg (which animation.cfg) and the style code all read it, so
the server and the clients always agree. As in SP (save + reload), a change can't be applied to loaded models: when
the setting changes during a map (menu, console), the current map is loaded again and the new map load uses the new
style. A player's own style choice needs no reload (it only changes which anims of the loaded set he plays).

g_animStyleRemoteHumans counts the other humans every frame. It survives the map load (the reconnecting clients are
connected to the game only after G_InitGame), so the reloaded map latches the right style.
============
*/
int g_mdAnimStyleActive = 0;

static qboolean G_AnimStyleSoloNow(const int remoteHumans)
{
	return !trap->Cvar_VariableIntegerValue("dedicated") && remoteHumans <= 0 ? qtrue : qfalse;
}

static void G_LatchAnimationStyle(void)
{
	const qboolean solo = G_AnimStyleSoloNow(g_animStyleRemoteHumans.integer);

	// 2026-11-22 (DH: every model on the Master set only, the per-character set folders go): always the Master set,
	// every character plays its own style's versions there (its model's set, g_client.c G_AnimStyleForModel).
	// g_ActivateAnimationStyle now only decides the players' style: 1 = the one picked in their menu, 0 = their model's.
	g_mdAnimStyleActive = 1;
	trap->Cvar_Set("g_animationStyleActive", g_mdAnimStyleActive ? "1" : "0");
	trap->Cvar_Set("md_soloGame", solo ? "1" : "0");
	trap->Cvar_Set("md_soloMasterStyle", g_mdAnimStyleActive ? "1" : "0");
	trap->Cvar_Update(&g_animationStyleActive);
	trap->Cvar_Update(&md_soloGame);
	trap->Cvar_Update(&md_soloMasterStyle);

	trap->Print("Animation Style: %s (%s game)\n", g_mdAnimStyleActive ? "Master" : "Classic", solo ? "solo" : "server");
}

// every frame: count the other humans, keep md_soloGame up to date, and load the map again when the style must change
static void G_CheckAnimationStyle(void)
{
	static int nextRequestTime = 0;
	static int announcedTarget = -1;
	static int seenStartTime = -1;
	int remote = 0;

	if (seenStartTime != level.startTime)
	{
		// a new map (the module may stay loaded): forget the previous map's request
		seenStartTime = level.startTime;
		nextRequestTime = 0;
		announcedTarget = -1;
	}

	for (int i = 0; i < level.maxclients; i++)
	{
		const gclient_t* cl = &level.clients[i];

		if (cl->pers.connected == CON_DISCONNECTED || g_entities[i].r.svFlags & SVF_BOT || cl->pers.localClient)
		{
			continue;
		}
		remote++;
	}

	if (remote != g_animStyleRemoteHumans.integer)
	{
		trap->Cvar_Set("g_animStyleRemoteHumans", va("%i", remote));
		trap->Cvar_Update(&g_animStyleRemoteHumans);
	}

	const qboolean solo = G_AnimStyleSoloNow(remote);
	if (solo != md_soloGame.integer)
	{
		trap->Cvar_Set("md_soloGame", solo ? "1" : "0");
		trap->Cvar_Update(&md_soloGame);
	}

	// md_soloMasterStyle tells the menus whether the players pick their style (g_ActivateAnimationStyle 1)
	const int picking = g_ActivateAnimationStyle.integer == 1 ? 1 : 0;
	if (picking != md_soloMasterStyle.integer)
	{
		trap->Cvar_Set("md_soloMasterStyle", picking ? "1" : "0");
		trap->Cvar_Update(&md_soloMasterStyle);
		for (int i = 0; i < level.maxclients; i++)
		{
			if (level.clients[i].pers.connected == CON_CONNECTED && g_entities[i].client)
			{
				G_SetClientAnimStyle(&g_entities[i]); // the players' style follows the setting at once
			}
		}
	}
	const int target = 1; // always the Master set since 2026-11-22 (G_LatchAnimationStyle): the setting needs no reload
	if (target == g_mdAnimStyleActive)
	{
		announcedTarget = -1;
		return;
	}

	// let the clients of a fresh map connect first; never in the intermission (the next map latches it anyway)
	if (level.time - level.startTime < 3000 || level.intermissiontime || level.time < nextRequestTime)
	{
		return;
	}

	if (announcedTarget != target)
	{
		announcedTarget = target;
		trap->SendServerCommand(-1, va("print \"Animation Style %s: setting changed, the map is loaded again.\n\"",
			target ? "Master" : "Classic"));
	}

	char mapName[MAX_QPATH] = { 0 };
	trap->Cvar_VariableStringBuffer("mapname", mapName, sizeof mapName);
	if (!mapName[0])
	{
		return;
	}
	nextRequestTime = level.time + 5000; // if the map could not be loaded now, ask again later
	trap->SendConsoleCommand(EXEC_APPEND, va("%s %s\n", sv_cheats.integer ? "devmap" : "map", mapName));
}

extern void G_FighterRoute_Load(void);
extern void Pilot_Reset(void);

extern qboolean G_MissionCheckpointLevelStart(void);

extern qboolean G_MPEntsExist(const char* mapname); // g_spawn.c: ext_data/mp_ents/<map>.ent for FFA / TEAM

void G_InitGame(int levelTime, int randomSeed, int restart)
{
	int i = 0;
	vmCvar_t mapname = { 0 };
	vmCvar_t ckSum = { 0 };
	char serverinfo[MAX_INFO_STRING] = { 0 };

	// variable used in the SP buged maps fix
	char sje_mapname[128] = { 0 };

	//Init RMG to 0, it will be autoset to 1 if there is terrain on the level.
	trap->Cvar_Set("RMG", "0");
	RMG.integer = 0;

	//Clean up any client-server ghoul2 instance attachments that may still exist exe-side
	trap->G2API_CleanEntAttachments();

	BG_InitAnimsets(); //clear it out

	B_InitAlloc(); //make sure everything is clean
	G_RagFallClear(); // the knocked down who lay as ragdolls in the last level (g_combat.c)

	trap->SV_RegisterSharedMemory(gSharedBuffer.raw);

	//Load external vehicle data
	BG_VehicleLoadParms();

	SHR_Print("------- Game Initialization -------\n");
	SHR_Print("gamename: %s\n", GAMEVERSION);
	SHR_Print("gamedate: %s\n", SOURCE_DATE);

	srand(randomSeed);

	G_RegisterCvars();

	// Realistic blocking (SP's g_RealisticBlockingMode) changes saber anim speeds, so the server and every client must
	// use the same value: the server's own g_RealisticBlockingMode - in a local game the host's menu choice, on a
	// dedicated server what its config says (the launcher's server presets set 1).
	// Until 2026-12-20 a dedicated server was always on, whatever it was set to: with realistic blocking everybody
	// stands in the plain block stance, so the characters' own saber stances could never be had on a server.
	// bg_realisticBlocking is a systeminfo cvar, so the clients get it before their animations load.
	trap->Cvar_Set("bg_realisticBlocking", g_RealisticBlockingMode.integer ? "1" : "0");

	// the animation style of this map, before any model or animation.cfg is loaded
	G_LatchAnimationStyle(); // before any model or animation.cfg of this map is loaded

	G_ProcessIPBans();

	G_InitMemory();

	// set some level globals
	memset(&level, 0, sizeof level);
	level.time = levelTime;
	G_Pazaak_Init();
	level.startTime = levelTime;

	// weather damage state: picks up the weather a map_restart kept, before the entities spawn (g_weather.c)
	G_WeatherInit();

	level.follow1 = level.follow2 = -1;

	level.snd_fry = G_SoundIndex("sound/player/fry.wav"); // FIXME standing in lava / slime

	level.snd_hack = G_SoundIndex("sound/player/hacking.wav");
	level.snd_medHealed = G_SoundIndex("sound/player/supp_healed.wav");
	level.snd_medSupplied = G_SoundIndex("sound/player/supp_supplied.wav");

	if (g_log.string[0])
	{
		trap->FS_Open(g_log.string, &level.logFile, g_logSync.integer ? FS_APPEND_SYNC : FS_APPEND);
		if (level.logFile)
			trap->Print("Logging to %s\n", g_log.string);
		else
			trap->Print("WARNING: Couldn't open logfile: %s\n", g_log.string);
	}
	else
		trap->Print("Not logging game events to disk.\n");

	trap->GetServerinfo(serverinfo, sizeof serverinfo);
	G_LogPrintf("------------------------------------------------------------\n");
	G_LogPrintf("InitGame: %s\n", serverinfo);

	if (g_securityLog.integer)
	{
		if (g_securityLog.integer == 1)
			trap->FS_Open(SECURITY_LOG, &level.security.log, FS_APPEND);
		else if (g_securityLog.integer == 2)
			trap->FS_Open(SECURITY_LOG, &level.security.log, FS_APPEND_SYNC);

		if (level.security.log)
			trap->Print("Logging to "SECURITY_LOG"\n");
		else
			trap->Print("WARNING: Couldn't open logfile: "SECURITY_LOG"\n");
	}
	else
		trap->Print("Not logging security events to disk.\n");

	G_LogWeaponInit();

	G_CacheGametype();

	INV_KeysReset(); // (Missions) no key comes along from the map before, as in SP

	G_InitWorldSession();

	// initialize all entities for this game
	memset(g_entities, 0, MAX_GENTITIES * sizeof g_entities[0]);
	level.gentities = g_entities;

	// initialize all clients for this game
	level.maxclients = sv_maxclients.integer;
	memset(g_clients, 0, MAX_CLIENTS * sizeof g_clients[0]);
	level.clients = g_clients;

	// set client fields on player ents
	for (i = 0; i < level.maxclients; i++)
	{
		g_entities[i].client = level.clients + i;
	}

	// always leave room for the max number of clients,
	// even if they aren't all used, so numbers inside that
	// range are NEVER anything but clients
	level.num_entities = MAX_CLIENTS;

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		g_entities[i].classname = "clientslot";
	}

	// let the server system know where the entites are
	trap->LocateGameData((sharedEntity_t*)level.gentities, level.num_entities, sizeof(gentity_t),
		&level.clients[0].ps, sizeof level.clients[0]);

	//Load sabers.cfg data
	WP_SaberLoadParms();

	NPC_InitGame();
	G_LimbBodyReset(); // (no part of the last level is a body: g_limbbody.c)
	G_ThingsReset(); // (nor a thing somebody holds: g_things.c)

	TIMER_Clear();

	trap->ICARUS_Init();

	// reserve some spots for dead player bodies
	//InitBodyQue();

	InitSpawnScriptValues();

	ClearRegisteredItems();

	//make sure saber data is loaded before this! (so we can precache the appropriate hilts)

	InitSiegeMode();

	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);
	G_CacheMapname(&mapname);
	trap->Cvar_Register(&ckSum, "sv_mapChecksum", "", CVAR_ROM);

	// navCalculatePaths	= ( trap->Nav_Load( mapname.string, ckSum.integer ) == qfalse );
	// commented line above. Was taking a lot of time to load some maps, example mp/duel7 and mp/siege_desert in FFA Mode
	// now it will always force calculating paths
	navCalculatePaths = qtrue;
	// Nav_Load also emptied the server's waypoint graph first; without it the nodes of every map and map_restart were
	// kept: ns_starpad had 384 nodes for its 192 waypoints, and after a map change the old map's nodes (at their old
	// places) were still there for "the nearest node". So: an empty graph, and no stored waypoints, for each map.
	// (DH 2026-12-10)
	trap->Nav_Init();
	NAV_ClearStoredWaypoints();

	// getting mapname
	Q_strncpyz(sje_mapname, Info_ValueForKey(serverinfo, "mapname"), sizeof sje_mapname);
	strcpy(level.sjemapname, sje_mapname);

	level.is_vjun3_map = qfalse;
	level.is_t3_rift_map = qfalse;
	level.is_t3_hevil_map = qfalse;
	level.is_t1_fatal_map = qfalse;
	level.is_t1_danger_map = qfalse;
	level.is_t1_rail_map = qfalse;
	level.is_t1_sour_map = qfalse;
	level.is_t2_rouge_map = qfalse;
	level.is_t2_trip_map = qfalse;
	level.is_t3_byss_map = qfalse;
	level.NoCubeMapping_Maps = qfalse;
	level.sp_map = qfalse;
	level.is_outcast_map = qfalse;
	level.is_outcast_mp_map = qfalse;
	level.is_duel_mp_map = qfalse;
	level.is_no_Dlight_map = qfalse;

	if (Q_stricmp(sje_mapname, "vjun3") == 0)
	{
		level.is_vjun3_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t3_rift") == 0)
	{
		level.is_t3_rift_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t3_hevil") == 0)
	{
		level.is_t3_hevil_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t1_fatal") == 0)
	{
		level.is_t1_fatal_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t1_danger") == 0)
	{
		level.is_t1_danger_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t1_rail") == 0)
	{
		level.is_t1_rail_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t1_sour") == 0)
	{
		level.is_t1_sour_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t2_rogue") == 0)
	{
		level.is_t2_rouge_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t2_trip") == 0)
	{
		level.is_t2_trip_map = qtrue;
	}
	if (Q_stricmp(sje_mapname, "t3_byss") == 0)
	{
		level.is_t3_byss_map = qtrue;
	}

	if (Q_stricmp(sje_mapname, "yavin1") == 0 || Q_stricmp(sje_mapname, "yavin1b") == 0)
	{
		level.NoCubeMapping_Maps = qtrue;
	}

	if (Q_stricmp(sje_mapname, "yavin1") == 0 || Q_stricmp(sje_mapname, "yavin1b") == 0 ||
		Q_stricmp(sje_mapname, "yavin2") == 0 || Q_stricmp(sje_mapname, "t1_danger") == 0 ||
		Q_stricmp(sje_mapname, "t1_fatal") == 0 || Q_stricmp(sje_mapname, "t1_inter") == 0 ||
		Q_stricmp(sje_mapname, "t1_rail") == 0 || Q_stricmp(sje_mapname, "t1_sour") == 0 ||
		Q_stricmp(sje_mapname, "t1_surprise") == 0 || Q_stricmp(sje_mapname, "hoth2") == 0 ||
		Q_stricmp(sje_mapname, "hoth3") == 0 || Q_stricmp(sje_mapname, "t2_dpred") == 0 ||
		Q_stricmp(sje_mapname, "t2_rancor") == 0 || Q_stricmp(sje_mapname, "t2_rogue") == 0 ||
		Q_stricmp(sje_mapname, "t2_trip") == 0 || Q_stricmp(sje_mapname, "t2_wedge") == 0 ||
		Q_stricmp(sje_mapname, "vjun1") == 0 || Q_stricmp(sje_mapname, "vjun2") == 0 ||
		Q_stricmp(sje_mapname, "vjun3") == 0 || Q_stricmp(sje_mapname, "t3_bounty") == 0 ||
		Q_stricmp(sje_mapname, "t3_byss") == 0 || Q_stricmp(sje_mapname, "t3_hevil") == 0 ||
		Q_stricmp(sje_mapname, "t3_rift") == 0 || Q_stricmp(sje_mapname, "t3_stamp") == 0 ||
		Q_stricmp(sje_mapname, "taspir1") == 0 || Q_stricmp(sje_mapname, "taspir2") == 0 ||
		Q_stricmp(sje_mapname, "kor1") == 0 || Q_stricmp(sje_mapname, "kor2") == 0 ||
		Q_stricmp(sje_mapname, "kejim_post") == 0 || Q_stricmp(sje_mapname, "kejim_base") == 0 ||
		Q_stricmp(sje_mapname, "artus_mine") == 0 || Q_stricmp(sje_mapname, "artus_detention") == 0 ||
		Q_stricmp(sje_mapname, "artus_topside") == 0 || Q_stricmp(sje_mapname, "valley") == 0 ||
		Q_stricmp(sje_mapname, "yavin_temple") == 0 || Q_stricmp(sje_mapname, "yavin_trial") == 0 ||
		Q_stricmp(sje_mapname, "ns_streets") == 0 || Q_stricmp(sje_mapname, "ns_hideout") == 0 ||
		Q_stricmp(sje_mapname, "ns_starpad") == 0 || Q_stricmp(sje_mapname, "bespin_undercity") == 0 ||
		Q_stricmp(sje_mapname, "bespin_streets") == 0 || Q_stricmp(sje_mapname, "bespin_platform") == 0 ||
		Q_stricmp(sje_mapname, "cairn_bay") == 0 || Q_stricmp(sje_mapname, "cairn_assembly") == 0 ||
		Q_stricmp(sje_mapname, "cairn_reactor") == 0 || Q_stricmp(sje_mapname, "cairn_dock1") == 0 ||
		Q_stricmp(sje_mapname, "doom_comm") == 0 || Q_stricmp(sje_mapname, "doom_detention") == 0 ||
		Q_stricmp(sje_mapname, "doom_shields") == 0 || Q_stricmp(sje_mapname, "yavin_swamp") == 0 ||
		Q_stricmp(sje_mapname, "yavin_canyon") == 0 || Q_stricmp(sje_mapname, "yavin_courtyard") == 0 ||
		Q_stricmp(sje_mapname, "yavin_final") == 0 || Q_stricmp(sje_mapname, "pit") == 0 ||
		Q_stricmp(sje_mapname, "dtention") == 0 || Q_stricmp(sje_mapname, "fuelstat") == 0 ||
		Q_stricmp(sje_mapname, "gromas") == 0 || Q_stricmp(sje_mapname, "jabship") == 0 ||
		Q_stricmp(sje_mapname, "narshada") == 0 || Q_stricmp(sje_mapname, "robotics") == 0 ||
		Q_stricmp(sje_mapname, "secbase") == 0 || Q_stricmp(sje_mapname, "sewers") == 0 ||
		Q_stricmp(sje_mapname, "talay") == 0 || Q_stricmp(sje_mapname, "testbase") == 0 ||
		Q_stricmp(sje_mapname, "demo") == 0 ||
		// MD's own missions (2026-12-07): every md_ map is one (MD_Missions_*.pk3, 127 maps, all with only an
		// info_player_start), their scripts come from scripts/ when there is no MP version (ICARUS_RegisterScript)
		Q_stricmpn(sje_mapname, "md_", 3) == 0)
	{
		level.sp_map = qtrue;
	}

	// Missions only in GT_SINGLE_PLAYER (2026-11-25, Jace): an SP mission map in any other gametype (an edited
	// missions.arena, a devmap from the console...) is not supported and can crash, so the gametype is set to
	// Missions and the map is loaded again. (g_missionGametypeFix: the map this was tried for, so it can't loop.)
	{
		const qboolean academy = !Q_stricmpn(sje_mapname, "academy", 7) && sje_mapname[7] >= '1' && sje_mapname[7] <= '6'
			&& !sje_mapname[8] ? qtrue : qfalse;
		char tried[MAX_QPATH] = { 0 };

		trap->Cvar_VariableStringBuffer("g_missionGametypeFix", tried, sizeof tried);
		// (not one with ext_data/mp_ents/<map>.ent in FFA / TEAM: its entities are made for them, g_spawn.c)
		if (level.gametype != GT_SINGLE_PLAYER && (level.sp_map || BG_IsOutcastSPMap(sje_mapname) || academy)
			&& !G_MPEntsExist(sje_mapname))
		{
			if (Q_stricmp(tried, sje_mapname))
			{
				trap->Print(S_COLOR_YELLOW "%s is a mission map: gametype set to Missions, loading it again\n", sje_mapname);
				trap->Cvar_Set("g_missionGametypeFix", sje_mapname);
				trap->Cvar_Set("g_gametype", va("%i", GT_SINGLE_PLAYER));
				// always "map" (2026-12-24): sv_cheats is still the main menu's 1 here, so "devmap" turned the cheats on
				trap->SendConsoleCommand(EXEC_APPEND, va("map %s\n", sje_mapname));
			}
			else
			{
				trap->Print(S_COLOR_RED "%s is a mission map, but the gametype could not be set to Missions\n", sje_mapname);
			}
		}
		else if (tried[0])
		{
			trap->Cvar_Set("g_missionGametypeFix", "");
		}
	}

	if (BG_IsOutcastSPMap(sje_mapname))
	{
		level.is_outcast_map = qtrue;
	}
	// Missions on Jedi Outcast's maps: every player has the light amp goggles (g_ICARUScb.c G_MissionGiveGoggles)
	level.laGogglesMap = level.gametype == GT_SINGLE_PLAYER && BG_IsOutcastSPMap(sje_mapname) ? qtrue : qfalse;

	if (Q_stricmp(sje_mapname, "ctf_bespin") == 0 || Q_stricmp(sje_mapname, "ctf_imperial") == 0 ||
		Q_stricmp(sje_mapname, "ctf_ns_streets") == 0 || Q_stricmp(sje_mapname, "ctf_yavin") == 0 ||
		Q_stricmp(sje_mapname, "duel_bay") == 0 || Q_stricmp(sje_mapname, "duel_bespin") == 0 ||
		Q_stricmp(sje_mapname, "duel_carbon") == 0 || Q_stricmp(sje_mapname, "duel_hangar") == 0 ||
		Q_stricmp(sje_mapname, "duel_jedi") == 0 || Q_stricmp(sje_mapname, "duel_pit") == 0 ||
		Q_stricmp(sje_mapname, "duel_temple") == 0 || Q_stricmp(sje_mapname, "duel_training") == 0 ||
		Q_stricmp(sje_mapname, "ffa_bespin") == 0 || Q_stricmp(sje_mapname, "ffa_deathstar") == 0 ||
		Q_stricmp(sje_mapname, "ffa_imperial") == 0 || Q_stricmp(sje_mapname, "ffa_ns_hideout") == 0 ||
		Q_stricmp(sje_mapname, "ffa_ns_streets") == 0 || Q_stricmp(sje_mapname, "ffa_raven") == 0 ||
		Q_stricmp(sje_mapname, "mp/ffa_bonus1") == 0 || Q_stricmp(sje_mapname, "mp/ffa_bonus2") == 0 ||
		Q_stricmp(sje_mapname, "mp/ffa_bonus2") == 0 || Q_stricmp(sje_mapname, "ctf_bonus1") == 0 ||
		Q_stricmp(sje_mapname, "ffa_yavin") == 0)
	{
		level.is_outcast_mp_map = qtrue;
	}

	if (Q_stricmp(sje_mapname, "mp/duel1") == 0 || Q_stricmp(sje_mapname, "mp/duel2") == 0 ||
		Q_stricmp(sje_mapname, "mp/duel3") == 0 || Q_stricmp(sje_mapname, "mp/duel4") == 0 ||
		Q_stricmp(sje_mapname, "mp/duel5") == 0 || Q_stricmp(sje_mapname, "mp/duel6") == 0 ||
		Q_stricmp(sje_mapname, "mp/duel7") == 0 || Q_stricmp(sje_mapname, "mp/duel8") == 0 ||
		Q_stricmp(sje_mapname, "mp/duel9") == 0 || Q_stricmp(sje_mapname, "mp/duel10") == 0)
	{
		level.is_duel_mp_map = qtrue;
	}

	if (Q_stricmp(sje_mapname, "duel_hangar") == 0 && com_rend2.integer == 0)
	{
		level.is_no_Dlight_map = qtrue;
	}

	if (level.is_outcast_mp_map == qtrue || level.is_outcast_map == qtrue)
	{
		if (com_outcast.integer != 1)
		{
			trap->Cvar_Set("com_outcast", "1");
		}
	}
	else if (level.is_duel_mp_map == qtrue)
	{
		if (com_outcast.integer != 2)
		{
			trap->Cvar_Set("com_outcast", "2");
		}
	}
	else
	{
		trap->Cvar_Set("com_outcast", "0");
	}

	if (level.is_no_Dlight_map == qtrue)
	{
		if (r_Turn_Off_dynamiclight.integer != 1)
		{
			trap->Cvar_Set("r_turn_off_dynamiclight", "1");
		}
	}
	else
	{
		trap->Cvar_Set("r_turn_off_dynamiclight", "0");
	}

	// Only operate when Rend2 is active
	qboolean rend2Active = (com_rend2.integer == 1) ? qtrue : qfalse;

	if (rend2Active == qtrue)
	{
		// ------------------------------------------------------------------
		// Check if map is in the NoCubeMapping list
		// ------------------------------------------------------------------
		qboolean mapIsBlocked = qfalse;

		if (level.NoCubeMapping_Maps == qtrue)
		{
			mapIsBlocked = qtrue;
		}

		// ------------------------------------------------------------------
		// If map is blocked → force cubeMapping OFF
		// ------------------------------------------------------------------
		if (mapIsBlocked == qtrue)
		{
			if (r_cubeMapping.integer != 0)
			{
				trap->Cvar_Set("r_cubeMapping", "0");
			}
		}
		else
		{
			// ------------------------------------------------------------------
			// Map is NOT blocked → check bounce count
			// ------------------------------------------------------------------
			qboolean hasBounces = (r_cubeMappingBounces.integer > 0) ? qtrue : qfalse;

			if (hasBounces == qtrue)
			{
				// Turn cube mapping ON
				if (r_cubeMapping.integer != 1)
				{
					trap->Cvar_Set("r_cubeMapping", "1");
				}
			}
			else
			{
				// No bounces → cube mapping OFF
				if (r_cubeMapping.integer != 0)
				{
					trap->Cvar_Set("r_cubeMapping", "0");
				}
			}
		}
	}

	// parse the key/value pairs and spawn gentities (the rail system as SP: emptied before, hooked up after)
	Rail_Reset();
	G_SpawnEntitiesFromString(qfalse);
	Rail_Initialize();

	// the map's default weather (Weather/<mapname>.cfg) as server weather (g_weather.c). map_restart keeps the
	// configstrings, and with them the weather (the map's, or what the weather command set)
	if (!restart)
	{
		G_WeatherNewMap();
		G_WeatherLoadMapDefault();
	}

	// general initialization
	G_FindTeams();

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions: a map start that goes back to a checkpoint gets its reached checkpoints done (g_target.c)
		G_MissionCheckpointLevelStart();
	}
	G_FighterRoute_Load(); // the ships' route on an MP space map (AI_Fighter.cpp)

	Pilot_Reset(); // the swoop pilots' bookkeeping (AI_Vehicle.c)

	// make sure we have flags for CTF, etc
	if (level.gametype >= GT_TEAM)
	{
		G_CheckTeamItems();
	}
	else if (level.gametype == GT_JEDIMASTER)
	{
		trap->SetConfigstring(CS_CLIENT_JEDIMASTER, "-1");
	}

	if (level.gametype == GT_POWERDUEL)
	{
		trap->SetConfigstring(CS_CLIENT_DUELISTS, va("-1|-1|-1"));
	}
	else
	{
		trap->SetConfigstring(CS_CLIENT_DUELISTS, va("-1|-1"));
	}
	// nmckenzie: DUEL_HEALTH: Default.
	trap->SetConfigstring(CS_CLIENT_DUELHEALTHS, va("-1|-1|!"));
	trap->SetConfigstring(CS_CLIENT_DUELWINNER, va("-1"));

	SaveRegisteredItems();

	if (level.gametype == GT_SINGLE_PLAYER || trap->Cvar_VariableIntegerValue("com_buildScript"))
	{
		G_ModelIndex(SP_PODIUM_MODEL);
		G_SoundIndex("sound/player/gurp1.wav");
		G_SoundIndex("sound/player/gurp2.wav");
	}

	if (trap->Cvar_VariableIntegerValue("bot_enable"))
	{
		bot_ai_setup(restart);
		BotAILoadMap();
		G_InitBots();
	}
	else
	{
		if (level.gametype != GT_SINGLE_PLAYER)
		{
			g_load_arenas();
		}
		else
		{
			g_load_sp_arenas();
		}
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		G_LogPrintf("Duel Tournament Begun: kill limit %d, win limit: %d\n", fraglimit.integer, duel_fraglimit.integer);
	}

	if (navCalculatePaths)
	{
		//not loaded - need to calc paths
		navCalcPathTime = level.time + START_TIME_NAV_CALC; //make sure all ents are in and linked
	}
	else
	{
		//loaded
		trap->Nav_SetPathsCalculated(qtrue);
		//need to do this, because combatpoint waypoints aren't saved out...?
		CP_FindCombatPointWaypoints();
		navCalcPathTime = 0;
	}

	//just get these configstrings registered now...
	if (level.gametype == GT_SIEGE)
	{
		//just get these configstrings registered now...
		while (i < MAX_CUSTOM_SIEGE_SOUNDS)
		{
			if (!bg_customSiegeSoundNames[i])
			{
				break;
			}
			G_SoundIndex((char*)bg_customSiegeSoundNames[i]);
			i++;
		}
	}

	if (level.gametype == GT_HOLOCRON)
	{
		//load in all the manually added holocrons
		Create_Holocrons();
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		//load in all the manually added savepoints
		Load_Autosaves();
		// a map changed during a cutscene skipped at timescale 100 (g_ICARUScb.c G_MissionCutsceneSkip): back to normal
		if (trap->Cvar_VariableIntegerValue("timescale") != 1)
		{
			trap->Cvar_Set("timescale", "1");
		}
	}

	if (level.gametype == GT_JEDIMASTER)
	{
		gentity_t* ent = NULL;
		int i1 = 0;
		for (i1 = 0, ent = g_entities; i1 < level.num_entities; i1++, ent++)
		{
			if (ent->isSaberEntity)
				break;
		}

		if (i1 == level.num_entities)
		{
			// no JM saber found. drop one at one of the player spawnpoints
			gentity_t* spawnpoint = SelectRandomDeathmatchSpawnPoint(qfalse);

			if (!spawnpoint)
			{
				trap->Error(ERR_DROP, "Couldn't find an FFA spawnpoint to drop the jedimaster saber at!\n");
				return;
			}

			ent = G_Spawn();
			G_SetOrigin(ent, spawnpoint->s.origin);
			SP_info_jedimaster_start(ent);
		}
	}

	if (level.sp_map == qtrue)
	{
		// (Missions: the campaign goes on to the next map, so the level change stays; DH 2026-11-02)
		if (level.gametype == GT_SINGLE_PLAYER || (level.is_t2_rouge_map == qtrue && g_allowNPC.integer))
		{
		}
		else
		{
			int i1 = 0;
			gentity_t* ent = NULL;
			for (i1 = 0; i1 < level.num_entities; i1++)
				// dont do map change at end of levels so players can stay on maps and erm...play
			{
				ent = &g_entities[i1];
				if (Q_stricmp(ent->targetname, "end_level") == 0)
				{
					// remove the map change entity
					G_FreeEntity(ent);
				}
			}
		}

		// added this fix for SP maps
		// (2026-12-22: none of it in Missions. It is for free-for-all games on these maps: it takes doors, consoles, force
		// field posts and walls away, some by entity number, which hits other things by now - t1_fatal lost its level change
		// (443), so the mission never ended. In a mission the map works as in SP: scripts, keys and switches open it.)
		if (Q_stricmp(sje_mapname, "academy1") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);
		}
		else if (Q_stricmp(sje_mapname, "academy2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);
		}
		else if (Q_stricmp(sje_mapname, "academy3") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);
		}
		else if (Q_stricmp(sje_mapname, "academy4") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);
		}
		else if (Q_stricmp(sje_mapname, "academy5") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);
		}
		else if (Q_stricmp(sje_mapname, "academy6") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-1308, 272, 729, -90);
			sje_create_info_player_deathmatch(-1508, 272, 729, -90);

			// hangar spawn points
			sje_create_info_player_deathmatch(-23, 458, -486, 0);
			sje_create_info_player_deathmatch(2053, 3401, -486, -90);
			sje_create_info_player_deathmatch(4870, 455, -486, -179);
		}
		else if (Q_stricmp(sje_mapname, "yavin1") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(472, -4833, 437, 74);
			sje_create_info_player_deathmatch(-167, -4046, 480, 0);
		}
		else if (Q_stricmp(sje_mapname, "yavin1b") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "door1") == 0)
				{
					fix_sp_func_door(ent);
				}
				else if (Q_stricmp(ent->classname, "trigger_hurt") == 0 && Q_stricmp(
					ent->targetname, "tree_hurt_trigger") != 0)
				{
					// trigger_hurt entity of the bridge area
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(472, -4833, 437, 74);
			sje_create_info_player_deathmatch(-167, -4046, 480, 0);
		}
		else if (Q_stricmp(sje_mapname, "yavin2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "t530") == 0 || Q_stricmp(ent->targetname, "Putz_door") == 0 ||
					Q_stricmp(ent->targetname, "afterdroid_door") == 0 || Q_stricmp(ent->targetname, "pit_door") == 0 ||
					Q_stricmp(ent->targetname, "door1") == 0)
				{
					fix_sp_func_door(ent);
				}
				else if (Q_stricmp(ent->classname, "trigger_hurt") == 0 && ent->spawnflags == 62)
				{
					// removes the trigger hurt entity of the second bridge
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(2516, -5593, 89, -179);
			sje_create_info_player_deathmatch(2516, -5443, 89, -179);
		}
		else if (Q_stricmp(sje_mapname, "hoth2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-2114, 10195, 1027, -14);
			sje_create_info_player_deathmatch(-1808, 9640, 982, -17);
		}
		else if (Q_stricmp(sje_mapname, "hoth3") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (i2 == 232 || i2 == 233)
				{
					// fixing the final door
					ent->targetname = NULL;
					sje_main_set_entity_field(ent, "targetname", "sjeremovekey");
					sje_main_spawn_entity(ent);
				}
			}

			if (level.gametype != GT_SINGLE_PLAYER)
			{
				sje_create_info_player_deathmatch(-1908, 562, 992, -90);
				sje_create_info_player_deathmatch(-1907, 356, 801, -90);
			}
		}
		else if (Q_stricmp(sje_mapname, "t1_danger") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->classname, "NPC_Monster_Sand_Creature") == 0)
				{
					// remove the map change entity
					G_FreeEntity(ent);
				}
			}

			sje_create_info_player_deathmatch(-3705, -3362, 1121, 90);
			sje_create_info_player_deathmatch(-3705, -2993, 1121, 90);
		}
		else if (Q_stricmp(sje_mapname, "t1_fatal") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];

				if (Q_stricmp(ent->targetname, "door_trap") == 0)
				{
					// zyk: fixing this door so it will not lock
					fix_sp_func_door(ent);
				}

				if (Q_stricmp(ent->targetname, "lobbydoor1") == 0 || Q_stricmp(ent->targetname, "lobbydoor2") == 0 ||
					Q_stricmp(ent->targetname, "t7708018") == 0 || Q_stricmp(ent->targetname, "t7708017") == 0)
				{
					// zyk: fixing these doors so they will not lock
					GlobalUse(ent, ent, ent);
				}

				if (i2 == 443)
				{
					// trigger_hurt at the spawn area
					G_FreeEntity(ent);
				}
			}

			if (level.gametype != GT_SINGLE_PLAYER)
			{
				sje_create_info_player_deathmatch(-1563, -4241, 4569, -157);
				sje_create_info_player_deathmatch(-1135, -4303, 4569, 179);
			}

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(-3083, -2683, 4696, -90, qtrue, qtrue);
				sje_create_ctf_player_spawn(-2371, -3325, 4536, 90, qtrue, qtrue);
				sje_create_ctf_player_spawn(-1726, -2957, 4536, 90, qtrue, qtrue);

				sje_create_ctf_player_spawn(1277, 2947, 4540, -45, qfalse, qtrue);
				sje_create_ctf_player_spawn(3740, 482, 4536, 135, qfalse, qtrue);
				sje_create_ctf_player_spawn(2489, 1451, 4536, 135, qfalse, qtrue);

				sje_create_ctf_player_spawn(-3083, -2683, 4696, -90, qtrue, qfalse);
				sje_create_ctf_player_spawn(-2371, -3325, 4536, 90, qtrue, qfalse);
				sje_create_ctf_player_spawn(-1726, -2957, 4536, 90, qtrue, qfalse);

				sje_create_ctf_player_spawn(1277, 2947, 4540, -45, qfalse, qfalse);
				sje_create_ctf_player_spawn(3740, 482, 4536, 135, qfalse, qfalse);
				sje_create_ctf_player_spawn(2489, 1451, 4536, 135, qfalse, qfalse);

				sje_create_ctf_flag_spawn(-2366, -2561, 4536, qtrue);
				sje_create_ctf_flag_spawn(2484, 1732, 4656, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "t1_inter") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-65, -686, 89, 90);
			sje_create_info_player_deathmatch(56, -686, 89, 90);
		}
		else if (Q_stricmp(sje_mapname, "t1_rail") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-3135, 1, 33, 0);
			sje_create_info_player_deathmatch(-3135, 197, 25, 0);

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(-2569, -2, 25, 179, qtrue, qtrue);
				sje_create_ctf_player_spawn(-1632, 257, 136, -90, qtrue, qtrue);
				sje_create_ctf_player_spawn(-1743, 0, 500, 0, qtrue, qtrue);

				sje_create_ctf_player_spawn(22760, -128, 152, 90, qfalse, qtrue);
				sje_create_ctf_player_spawn(22866, 0, 440, -179, qfalse, qtrue);
				sje_create_ctf_player_spawn(21102, 2, 464, 179, qfalse, qtrue);

				sje_create_ctf_player_spawn(-2569, -2, 25, 179, qtrue, qfalse);
				sje_create_ctf_player_spawn(-1632, 257, 136, -90, qtrue, qfalse);
				sje_create_ctf_player_spawn(-1743, 0, 500, 0, qtrue, qfalse);

				sje_create_ctf_player_spawn(22760, -128, 152, 90, qfalse, qfalse);
				sje_create_ctf_player_spawn(22866, 0, 440, -179, qfalse, qfalse);
				sje_create_ctf_player_spawn(21102, 2, 464, 179, qfalse, qfalse);

				sje_create_ctf_flag_spawn(-2607, -4, 24, qtrue);
				sje_create_ctf_flag_spawn(23146, -3, 216, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "t1_sour") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(9828, -5521, 153, 90);
			sje_create_info_player_deathmatch(9845, -5262, 153, 153);
		}
		else if (Q_stricmp(sje_mapname, "t1_surprise") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;
			qboolean found_bugged_switch = qfalse;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];

				if (Q_stricmp(ent->targetname, "fire_hurt") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "droid_door") == 0)
				{
					fix_sp_func_door(ent);
				}
				if (Q_stricmp(ent->targetname, "tube_door") == 0)
				{
					fix_sp_func_door(ent);
				}
				if (found_bugged_switch == qfalse && Q_stricmp(ent->classname, "misc_model_breakable") == 0 &&
					Q_stricmp(ent->model, "models/map_objects/desert/switch3.md3") == 0)
				{
					G_FreeEntity(ent);
					found_bugged_switch = qtrue;
				}
				if (Q_stricmp(ent->classname, "func_static") == 0 && (int)ent->s.origin[0] == 3064 && (int)ent->s.origin
					[1] == 5040 && (int)ent->s.origin[2] == 892)
				{
					// elevator inside sand crawler near the wall fire
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->classname, "func_door") == 0 && i2 > 200 && Q_stricmp(ent->model, "*63") == 0)
				{
					// tube door in which the droid goes in SP
					G_FreeEntity(ent);
				}
			}

			if (level.gametype != GT_SINGLE_PLAYER)
			{
				sje_create_info_player_deathmatch(1913, -6151, 222, 153);
				sje_create_info_player_deathmatch(1921, -5812, 222, -179);
			}

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(1948, -6020, 222, 138, qtrue, qtrue);
				sje_create_ctf_player_spawn(1994, -4597, 908, 19, qtrue, qtrue);
				sje_create_ctf_player_spawn(404, -4521, 249, -21, qtrue, qtrue);

				sje_create_ctf_player_spawn(2341, 4599, 1056, 83, qfalse, qtrue);
				sje_create_ctf_player_spawn(1901, 5425, 916, -177, qfalse, qtrue);
				sje_create_ctf_player_spawn(918, 3856, 944, 0, qfalse, qtrue);

				sje_create_ctf_player_spawn(1948, -6020, 222, 138, qtrue, qfalse);
				sje_create_ctf_player_spawn(1994, -4597, 908, 19, qtrue, qfalse);
				sje_create_ctf_player_spawn(404, -4521, 249, -21, qtrue, qfalse);

				sje_create_ctf_player_spawn(2341, 4599, 1056, 83, qfalse, qfalse);
				sje_create_ctf_player_spawn(1901, 5425, 916, -177, qfalse, qfalse);
				sje_create_ctf_player_spawn(918, 3856, 944, 0, qfalse, qfalse);

				sje_create_ctf_flag_spawn(1337, -6492, 224, qtrue);
				sje_create_ctf_flag_spawn(2098, 4966, 800, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "t2_rancor") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];

				if (Q_stricmp(ent->targetname, "t857") == 0)
				{
					fix_sp_func_door(ent);
				}
				if (Q_stricmp(ent->targetname, "Kill_Brush_Canyon") == 0)
				{
					// trigger_hurt at the spawn area
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(-898, 1178, 1718, 90);
			sje_create_info_player_deathmatch(-898, 1032, 1718, 90);
		}
		else if (Q_stricmp(sje_mapname, "t2_rogue") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "t475") == 0)
				{
					// remove the invisible wall at the end of the bridge at start
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->target, "field_counter1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->target, "field_counter2") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->target, "field_counter3") == 0)
				{
					G_FreeEntity(ent);
				}

				if (level.gametype != GT_SINGLE_PLAYER)
				{
					if (Q_stricmp(ent->targetname, "ractoroomdoor") == 0)
					{
						// remove office door
						G_FreeEntity(ent);
					}
					if (i2 == 142)
					{
						// remove the elevator
						G_FreeEntity(ent);
					}
					if (i2 == 166)
					{
						// remove the elevator button
						G_FreeEntity(ent);
					}
				}
			}

			if (level.gametype != GT_SINGLE_PLAYER)
			{
				// adding new elevator and buttons that work properly
				ent = G_Spawn();

				sje_main_set_entity_field(ent, "classname", "func_plat");
				sje_main_set_entity_field(ent, "spawnflags", "4096");
				sje_main_set_entity_field(ent, "targetname", "sje_lift_1");
				sje_main_set_entity_field(ent, "lip", "8");
				sje_main_set_entity_field(ent, "height", "1280");
				sje_main_set_entity_field(ent, "speed", "200");
				sje_main_set_entity_field(ent, "model", "*38");
				sje_main_set_entity_field(ent, "origin", "2848 2144 700");
				sje_main_set_entity_field(ent, "soundSet", "platform");

				sje_main_spawn_entity(ent);

				ent = G_Spawn();

				sje_main_set_entity_field(ent, "classname", "trigger_multiple");
				sje_main_set_entity_field(ent, "spawnflags", "4");
				sje_main_set_entity_field(ent, "target", "sje_lift_1");
				sje_main_set_entity_field(ent, "origin", "2664 2000 728");
				sje_main_set_entity_field(ent, "mins", "-32 -32 -32");
				sje_main_set_entity_field(ent, "maxs", "32 32 32");
				sje_main_set_entity_field(ent, "wait", "1");
				sje_main_set_entity_field(ent, "delay", "2");

				sje_main_spawn_entity(ent);

				ent = G_Spawn();

				sje_main_set_entity_field(ent, "classname", "trigger_multiple");
				sje_main_set_entity_field(ent, "spawnflags", "4");
				sje_main_set_entity_field(ent, "target", "sje_lift_1");
				sje_main_set_entity_field(ent, "origin", "2577 2023 -551");
				sje_main_set_entity_field(ent, "mins", "-32 -32 -32");
				sje_main_set_entity_field(ent, "maxs", "32 32 32");
				sje_main_set_entity_field(ent, "wait", "1");
				sje_main_set_entity_field(ent, "delay", "2");

				sje_main_spawn_entity(ent);
			}

			sje_create_info_player_deathmatch(1974, -1983, -550, 90);
			sje_create_info_player_deathmatch(1779, -1983, -550, 90);
		}
		else if (Q_stricmp(sje_mapname, "t2_trip") == 0)
		{
			// (the race mode's clean-up, not in a mission: there g_allowNPC does nothing since DH 2026-12-10, and this took
			// the mission's doors and the swoop at its end away)
			if (!g_allowNPC.integer && level.gametype != GT_SINGLE_PLAYER)
			{
				gentity_t* ent = NULL;
				int i2 = 0;
				for (i2 = 0; i2 < level.num_entities; i2++)
				{
					ent = &g_entities[i2];

					if (Q_stricmp(ent->targetname, "t546") == 0)
					{
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->targetname, "cin_door") == 0)
					{
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->targetname, "endJaden") == 0)
					{
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->targetname, "endJaden2") == 0)
					{
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->targetname, "endswoop") == 0)
					{
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->classname, "func_door") == 0 && i2 > 200)
					{
						// door after the teleports of the race mode
						G_FreeEntity(ent);
					}
					else if (Q_stricmp(ent->targetname, "t547") == 0)
					{
						// removes swoop at end of map. Must be removed to prevent bug in racemode
						G_FreeEntity(ent);
					}
				}
			}
			sje_create_info_player_deathmatch(-5698, -22304, 1705, 90);
			sje_create_info_player_deathmatch(-5433, -22328, 1705, 90);

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(-20705, 18794, 1704, 0, qtrue, qtrue);
				sje_create_ctf_player_spawn(-20729, 17692, 1704, 0, qtrue, qtrue);
				sje_create_ctf_player_spawn(-20204, 18736, 1503, 0, qtrue, qtrue);

				sje_create_ctf_player_spawn(20494, -2922, 1672, 90, qfalse, qtrue);
				sje_create_ctf_player_spawn(19321, -2910, 1672, 90, qfalse, qtrue);
				sje_create_ctf_player_spawn(19428, -2404, 1470, 90, qfalse, qtrue);

				sje_create_ctf_player_spawn(-20705, 18794, 1704, 0, qtrue, qfalse);
				sje_create_ctf_player_spawn(-20729, 17692, 1704, 0, qtrue, qfalse);
				sje_create_ctf_player_spawn(-20204, 18736, 1503, 0, qtrue, qfalse);

				sje_create_ctf_player_spawn(20494, -2922, 1672, 90, qfalse, qfalse);
				sje_create_ctf_player_spawn(19321, -2910, 1672, 90, qfalse, qfalse);
				sje_create_ctf_player_spawn(19428, -2404, 1470, 90, qfalse, qfalse);

				sje_create_ctf_flag_spawn(-20421, 18244, 1704, qtrue);
				sje_create_ctf_flag_spawn(19903, -2638, 1672, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "t2_wedge") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(6328, 539, -110, -178);
			sje_create_info_player_deathmatch(6332, 743, -110, -178);
		}
		else if (Q_stricmp(sje_mapname, "t2_dpred") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "prisonshield1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "t556") == 0)
				{
					fix_sp_func_door(ent);
				}
				if (Q_stricmp(ent->target, "field_counter1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->target, "t62241") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->target, "t62243") == 0)
				{
					G_FreeEntity(ent);
				}
			}

			sje_create_info_player_deathmatch(-2152, -3885, -134, 90);
			sje_create_info_player_deathmatch(-2152, -3944, -134, 90);

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(0, -4640, 664, 90, qtrue, qtrue);
				sje_create_ctf_player_spawn(485, -3721, 632, -179, qtrue, qtrue);
				sje_create_ctf_player_spawn(-212, -3325, 656, -179, qtrue, qtrue);

				sje_create_ctf_player_spawn(0, 125, 24, -90, qfalse, qtrue);
				sje_create_ctf_player_spawn(-1242, 128, 24, 0, qfalse, qtrue);
				sje_create_ctf_player_spawn(369, 67, 296, -179, qfalse, qtrue);

				sje_create_ctf_player_spawn(0, -4640, 664, 90, qtrue, qfalse);
				sje_create_ctf_player_spawn(485, -3721, 632, -179, qtrue, qfalse);
				sje_create_ctf_player_spawn(-212, -3325, 656, -179, qtrue, qfalse);

				sje_create_ctf_player_spawn(0, 125, 24, -90, qfalse, qfalse);
				sje_create_ctf_player_spawn(-1242, 128, 24, 0, qfalse, qfalse);
				sje_create_ctf_player_spawn(369, 67, 296, -179, qfalse, qfalse);

				sje_create_ctf_flag_spawn(3, -3974, 664, qtrue);
				sje_create_ctf_flag_spawn(-701, 126, 24, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "vjun1") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;
			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (i2 == 123 || i2 == 124)
				{
					// removing tie fighter misc_model_breakable entities to prevent client crashes
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(-6897, 7035, 857, -90);
			sje_create_info_player_deathmatch(-7271, 7034, 857, -90);
		}
		else if (Q_stricmp(sje_mapname, "vjun2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-831, 166, 217, 90);
			sje_create_info_player_deathmatch(-700, 166, 217, 90);
		}
		else if (Q_stricmp(sje_mapname, "vjun3") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-8272, -391, 1433, 179);
			sje_create_info_player_deathmatch(-8375, -722, 1433, 179);
		}
		else if (Q_stricmp(sje_mapname, "t3_hevil") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (i2 == 42)
				{
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(512, -2747, -742, 90);
			sje_create_info_player_deathmatch(872, -2445, -742, 108);
		}
		else if (Q_stricmp(sje_mapname, "t3_bounty") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(-3721, -726, 73, 75);
			sje_create_info_player_deathmatch(-3198, -706, 73, 90);

			if (level.gametype == GT_CTF)
			{
				// in CTF, add the team player spawns
				sje_create_ctf_player_spawn(-7740, -543, -263, 0, qtrue, qtrue);
				sje_create_ctf_player_spawn(-8470, -210, 24, 90, qtrue, qtrue);
				sje_create_ctf_player_spawn(-7999, -709, -7, 132, qtrue, qtrue);

				sje_create_ctf_player_spawn(616, -978, 344, 0, qfalse, qtrue);
				sje_create_ctf_player_spawn(595, 482, 360, -90, qfalse, qtrue);
				sje_create_ctf_player_spawn(1242, 255, 36, -179, qfalse, qtrue);

				sje_create_ctf_player_spawn(-7740, -543, -263, 0, qtrue, qfalse);
				sje_create_ctf_player_spawn(-8470, -210, 24, 90, qtrue, qfalse);
				sje_create_ctf_player_spawn(-7999, -709, -7, 132, qtrue, qfalse);

				sje_create_ctf_player_spawn(616, -978, 344, 0, qfalse, qfalse);
				sje_create_ctf_player_spawn(595, 482, 360, -90, qfalse, qfalse);
				sje_create_ctf_player_spawn(1242, 255, 36, -179, qfalse, qfalse);

				sje_create_ctf_flag_spawn(-7538, -545, -327, qtrue);
				sje_create_ctf_flag_spawn(614, -509, 344, qfalse);
			}
		}
		else if (Q_stricmp(sje_mapname, "t3_byss") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];

				if (Q_stricmp(ent->target, "field_counter1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave1_tie1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave1_tie2") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave1_tie3") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave2_tie1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave2_tie2") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "wave2_tie3") == 0)
				{
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(968, 111, 25, -90);
			sje_create_info_player_deathmatch(624, 563, 25, -90);
		}
		else if (Q_stricmp(sje_mapname, "t3_rift") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "fakewall1") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "t778") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "t779") == 0)
				{
					G_FreeEntity(ent);
				}
			}

			sje_create_info_player_deathmatch(2195, 7611, 4380, -90);
			sje_create_info_player_deathmatch(2305, 7640, 4380, -90);
		}
		else if (Q_stricmp(sje_mapname, "t3_stamp") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(1208, 445, 89, 179);
			sje_create_info_player_deathmatch(1208, 510, 89, 179);
		}
		else if (Q_stricmp(sje_mapname, "taspir1") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "t278") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "bldg2_ext_door") == 0)
				{
					fix_sp_func_door(ent);
				}
			}
			sje_create_info_player_deathmatch(-1609, -1792, 649, 112);
			sje_create_info_player_deathmatch(-1791, -1838, 649, 90);
		}
		else if (Q_stricmp(sje_mapname, "taspir2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "force_field") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "kill_toggle") == 0)
				{
					G_FreeEntity(ent);
				}
			}

			sje_create_info_player_deathmatch(286, -2859, 345, 92);
			sje_create_info_player_deathmatch(190, -2834, 345, 90);
		}
		else if (Q_stricmp(sje_mapname, "kor1") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (i2 >= 418 && i2 <= 422)
				{
					// remove part of the door on the floor on the first puzzle
					G_FreeEntity(ent);
				}
			}
			sje_create_info_player_deathmatch(190, 632, -1006, -89);
			sje_create_info_player_deathmatch(-249, 952, -934, -89);
		}
		else if (Q_stricmp(sje_mapname, "kor2") == 0 && level.gametype != GT_SINGLE_PLAYER)
		{
			sje_create_info_player_deathmatch(2977, 3137, -2526, 0);
			sje_create_info_player_deathmatch(3072, 2992, -2526, 0);
		}
		else if (Q_stricmp(sje_mapname, "mp/siege_korriban") == 0 && g_gametype.integer == GT_FFA && level.gametype !=
			GT_SINGLE_PLAYER)
		{
			// if its a FFA game, then remove some entities
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "cyrstalsinplace") == 0)
				{
					G_FreeEntity(ent);
				}
				if (i2 >= 236 && i2 <= 238)
				{
					// removing the trigger_hurt from the lava in Guardian of Universe arena
					G_FreeEntity(ent);
				}
			}
		}
		else if (Q_stricmp(sje_mapname, "mp/siege_desert") == 0 && g_gametype.integer == GT_FFA && level.gametype !=
			GT_SINGLE_PLAYER)
		{
			// if its a FFA game, then remove the shield in the final part
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "rebel_obj_2_doors") == 0)
				{
					fix_sp_func_door(ent);
				}
				if (Q_stricmp(ent->targetname, "shield") == 0)
				{
					G_FreeEntity(ent);
				}
				if (Q_stricmp(ent->targetname, "gatedestroy_doors") == 0)
				{
					G_FreeEntity(ent);
				}
				if (i2 >= 153 && i2 <= 160)
				{
					G_FreeEntity(ent);
				}
			}
		}
		else if (Q_stricmp(sje_mapname, "mp/siege_destroyer") == 0 && g_gametype.integer == GT_FFA && level.gametype !=
			GT_SINGLE_PLAYER)
		{
			// if its a FFA game, then remove the shield at the destroyer
			int i2 = 0;
			gentity_t* ent = NULL;

			for (i2 = 0; i2 < level.num_entities; i2++)
			{
				ent = &g_entities[i2];
				if (Q_stricmp(ent->targetname, "ubershield") == 0)
				{
					G_FreeEntity(ent);
				}
				else if (Q_stricmp(ent->classname, "info_player_deathmatch") == 0)
				{
					G_FreeEntity(ent);
				}
			}
			// rebel area spawnpoints
			sje_create_info_player_deathmatch(31729, -32219, 33305, 90);
			sje_create_info_player_deathmatch(31229, -32219, 33305, 90);
			sje_create_info_player_deathmatch(30729, -32219, 33305, 90);
			sje_create_info_player_deathmatch(32229, -32219, 33305, 90);
			sje_create_info_player_deathmatch(32729, -32219, 33305, 90);
			sje_create_info_player_deathmatch(31729, -32019, 33305, 90);

			// imperial area spawnpoints
			sje_create_info_player_deathmatch(2545, 8987, 1817, -90);
			sje_create_info_player_deathmatch(2345, 8987, 1817, -90);
			sje_create_info_player_deathmatch(2745, 8987, 1817, -90);

			sje_create_info_player_deathmatch(2597, 7403, 1817, 90);
			sje_create_info_player_deathmatch(2397, 7403, 1817, 90);
			sje_create_info_player_deathmatch(2797, 7403, 1817, 90);
		}
	}
}

/*
=================
G_ShutdownGame
=================
*/
extern void G_CameraSkipShutdown(void); // (g_ICARUScb.c: a solo cutscene skip's timescale)
extern void G_CameraRestart(void); // (g_ICARUScb.c: a map_restart in the middle of a cutscene)

void G_ShutdownGame(const int restart)
{
	int i = 0;

	G_CameraSkipShutdown();
	if (restart)
	{
		G_CameraRestart();
	}

	G_CleanAllFakeClients(); //get rid of dynamically allocated fake client structs.
	G_ThingsShutdown(); // (the brushes of the map's crates that were taken out come back: g_things.c)
	G_ResetMatrixEffect(); // (2026-12-16) never leave the server in SP's slow motion
	MDP_Stop(); // (the things' physics world: shared/game/md_physics.cpp)

	G_Pazaak_Shutdown();

	BG_ClearAnimsets(); //free all dynamic allocations made through the engine

	while (i < MAX_GENTITIES)
	{
		//clean up all the ghoul2 instances
		gentity_t* ent = &g_entities[i];

		if (ent->ghoul2 && trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
		{
			trap->G2API_CleanGhoul2Models(&ent->ghoul2);
			ent->ghoul2 = NULL;
		}
		if (ent->client)
		{
			int j = 0;

			while (j < MAX_SABERS)
			{
				if (ent->client->weaponGhoul2[j] && trap->G2API_HaveWeGhoul2Models(ent->client->weaponGhoul2[j]))
				{
					trap->G2API_CleanGhoul2Models(&ent->client->weaponGhoul2[j]);
				}
				j++;
			}
		}
		i++;
	}
	if (g2SaberInstance && trap->G2API_HaveWeGhoul2Models(g2SaberInstance))
	{
		trap->G2API_CleanGhoul2Models(&g2SaberInstance);
		g2SaberInstance = NULL;
	}
	if (precachedKyle && trap->G2API_HaveWeGhoul2Models(precachedKyle))
	{
		trap->G2API_CleanGhoul2Models(&precachedKyle);
		precachedKyle = NULL;
	}
	G_ScepterShutdown(); // the Possessed Tavion bot's scepter model (ai_main.c)

	trap->ICARUS_Shutdown(); //Shut ICARUS down

	TAG_Init(); //Clear the reference tags

	G_LogWeaponOutput();

	if (level.logFile)
	{
		G_LogPrintf("ShutdownGame:\n------------------------------------------------------------\n");
		trap->FS_Close(level.logFile);
		level.logFile = 0;
	}

	if (level.security.log)
	{
		G_SecurityLogPrintf("ShutdownGame\n\n");
		trap->FS_Close(level.security.log);
		level.security.log = 0;
	}

	// write all the client session data so we can get it back
	G_WriteSessionData();

	trap->ROFF_Clean();

	if (trap->Cvar_VariableIntegerValue("bot_enable"))
	{
		bot_ai_shutdown(restart);
	}

	B_CleanupAlloc(); //clean up all allocations made with B_Alloc
}

/*
========================================================================

PLAYER COUNTING / SCORE SORTING

========================================================================
*/

/*
=============
AddTournamentPlayer

If there are less than two tournament players, put a
spectator in the game and restart
=============
*/
static void AddTournamentPlayer(void)
{
	if (level.numPlayingClients >= 2)
	{
		return;
	}

	// never change during intermission
	//	if ( level.intermissiontime ) {
	//		return;
	//	}

	const gclient_t* nextInLine = NULL;

	for (int i = 0; i < level.maxclients; i++)
	{
		const gclient_t* client = &level.clients[i];
		if (client->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (!g_allowHighPingDuelist.integer && client->ps.ping >= 999)
		{
			//don't add people who are lagging out if cvar is not set to allow it.
			continue;
		}
		if (client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			continue;
		}
		// never select the dedicated follow or scoreboard clients
		if (client->sess.spectatorState == SPECTATOR_SCOREBOARD ||
			client->sess.spectatorClient < 0)
		{
			continue;
		}

		if (!nextInLine || client->sess.spectatorNum > nextInLine->sess.spectatorNum)
			nextInLine = client;
	}

	if (!nextInLine)
	{
		return;
	}

	level.warmupTime = -1;

	// set them to free-for-all team
	SetTeam(&g_entities[nextInLine - level.clients], "f");
}

/*
=======================
AddTournamentQueue

Add client to end of tournament queue
=======================
*/

void AddTournamentQueue(const gclient_t * client)
{
	for (int index = 0; index < level.maxclients; index++)
	{
		gclient_t* curclient = &level.clients[index];

		if (curclient->pers.connected != CON_DISCONNECTED)
		{
			if (curclient == client)
				curclient->sess.spectatorNum = 0;
			else if (curclient->sess.sessionTeam == TEAM_SPECTATOR)
				curclient->sess.spectatorNum++;
		}
	}
}

/*
=======================
RemoveTournamentLoser

Make the loser a spectator at the back of the line
=======================
*/
static void RemoveTournamentLoser(void)
{
	if (level.numPlayingClients != 2)
	{
		return;
	}

	const int clientNum = level.sortedClients[1];

	if (level.clients[clientNum].pers.connected != CON_CONNECTED)
	{
		return;
	}

	// make them a spectator
	SetTeam(&g_entities[clientNum], "s");
}

void G_PowerDuelCount(int* loners, int* doubles, const qboolean countSpec)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gclient_t* cl = g_entities[i].client;

		if (g_entities[i].inuse && cl && (countSpec || cl->sess.sessionTeam != TEAM_SPECTATOR))
		{
			if (cl->sess.duelTeam == DUELTEAM_LONE)
			{
				(*loners)++;
			}
			else if (cl->sess.duelTeam == DUELTEAM_DOUBLE)
			{
				(*doubles)++;
			}
		}
		i++;
	}
}

qboolean g_duelAssigning = qfalse;

static void AddPowerDuelPlayers(void)
{
	int loners = 0;
	int doubles = 0;
	int nonspecLoners = 0;
	int nonspecDoubles = 0;

	if (level.numPlayingClients >= 3)
	{
		return;
	}

	const gclient_t* nextInLine = NULL;

	G_PowerDuelCount(&nonspecLoners, &nonspecDoubles, qfalse);
	if (nonspecLoners >= 1 && nonspecDoubles >= 2)
	{
		//we have enough people, stop
		return;
	}

	//Could be written faster, but it's not enough to care I suppose.
	G_PowerDuelCount(&loners, &doubles, qtrue);

	if (loners < 1 || doubles < 2)
	{
		//don't bother trying to spawn anyone yet if the balance is not even set up between spectators
		return;
	}

	//Count again, with only in-game clients in mind.
	loners = nonspecLoners;
	doubles = nonspecDoubles;

	for (int i = 0; i < level.maxclients; i++)
	{
		const gclient_t* client = &level.clients[i];
		if (client->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			continue;
		}
		if (client->sess.duelTeam == DUELTEAM_FREE)
		{
			continue;
		}
		if (client->sess.duelTeam == DUELTEAM_LONE && loners >= 1)
		{
			continue;
		}
		if (client->sess.duelTeam == DUELTEAM_DOUBLE && doubles >= 2)
		{
			continue;
		}

		// never select the dedicated follow or scoreboard clients
		if (client->sess.spectatorState == SPECTATOR_SCOREBOARD ||
			client->sess.spectatorClient < 0)
		{
			continue;
		}

		if (!nextInLine || client->sess.spectatorNum > nextInLine->sess.spectatorNum)
			nextInLine = client;
	}

	if (!nextInLine)
	{
		return;
	}

	level.warmupTime = -1;

	// set them to free-for-all team
	SetTeam(&g_entities[nextInLine - level.clients], "f");

	//Call recursively until everyone is in
	AddPowerDuelPlayers();
}

qboolean g_dontFrickinCheck = qfalse;

static void RemovePowerDuelLosers(void)
{
	int remClients[3] = { 0 };
	int remNum = 0;
	int i = 0;

	while (i < MAX_CLIENTS && remNum < 3)
	{
		const gclient_t* cl = &level.clients[i];

		if (cl->pers.connected == CON_CONNECTED)
		{
			if ((cl->ps.stats[STAT_HEALTH] <= 0 || cl->iAmALoser) &&
				(cl->sess.sessionTeam != TEAM_SPECTATOR || cl->iAmALoser))
			{
				//he was dead or he was spectating as a loser
				remClients[remNum] = i;
				remNum++;
			}
		}

		i++;
	}

	if (!remNum)
	{
		//Time ran out or something? Oh well, just remove the main guy.
		remClients[remNum] = level.sortedClients[0];
		remNum++;
	}

	i = 0;
	while (i < remNum)
	{
		//set them all to spectator
		SetTeam(&g_entities[remClients[i]], "s");
		i++;
	}

	g_dontFrickinCheck = qfalse;

	//recalculate stuff now that we have reset teams.
	CalculateRanks();
}

static void RemoveDuelDrawLoser(void)
{
	int cl_failure = 0;

	if (level.clients[level.sortedClients[0]].pers.connected != CON_CONNECTED)
	{
		return;
	}
	if (level.clients[level.sortedClients[1]].pers.connected != CON_CONNECTED)
	{
		return;
	}

	const int clFirst = level.clients[level.sortedClients[0]].ps.stats[STAT_HEALTH] + level.clients[level.sortedClients[0]].ps.stats[STAT_ARMOR];
	const int clSec = level.clients[level.sortedClients[1]].ps.stats[STAT_HEALTH] + level.clients[level.sortedClients[1]].ps.stats[STAT_ARMOR];

	if (clFirst > clSec)
	{
		cl_failure = 1;
	}
	else if (clSec > clFirst)
	{
		cl_failure = 0;
	}
	else
	{
		cl_failure = 2;
	}

	if (cl_failure != 2)
	{
		SetTeam(&g_entities[level.sortedClients[cl_failure]], "s");
	}
	else
	{
		//we could be more elegant about this, but oh well.
		SetTeam(&g_entities[level.sortedClients[1]], "s");
	}
}

/*
=======================
AdjustTournamentScores
=======================
*/
static void AdjustTournamentScores(void)
{
	int clientNum = 0;

	if (level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE] ==
		level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE] &&
		level.clients[level.sortedClients[0]].pers.connected == CON_CONNECTED &&
		level.clients[level.sortedClients[1]].pers.connected == CON_CONNECTED)
	{
		const int clFirst = level.clients[level.sortedClients[0]].ps.stats[STAT_HEALTH] + level.clients[level.
			sortedClients[0]].ps.stats[STAT_ARMOR];
		const int clSec = level.clients[level.sortedClients[1]].ps.stats[STAT_HEALTH] + level.clients[level.
			sortedClients[1]].ps.stats[STAT_ARMOR];
		int cl_failure = 0;
		int cl_success = 0;

		if (clFirst > clSec)
		{
			cl_failure = 1;
			cl_success = 0;
		}
		else if (clSec > clFirst)
		{
			cl_failure = 0;
			cl_success = 1;
		}
		else
		{
			cl_failure = 2;
			cl_success = 2;
		}

		if (cl_failure != 2)
		{
			clientNum = level.sortedClients[cl_success];

			level.clients[clientNum].sess.wins++;
			client_userinfo_changed(clientNum);
			trap->SetConfigstring(CS_CLIENT_DUELWINNER, va("%i", clientNum));

			clientNum = level.sortedClients[cl_failure];

			level.clients[clientNum].sess.losses++;
			client_userinfo_changed(clientNum);
		}
		else
		{
			cl_success = 0;
			cl_failure = 1;

			clientNum = level.sortedClients[cl_success];

			level.clients[clientNum].sess.wins++;
			client_userinfo_changed(clientNum);
			trap->SetConfigstring(CS_CLIENT_DUELWINNER, va("%i", clientNum));

			clientNum = level.sortedClients[cl_failure];

			level.clients[clientNum].sess.losses++;
			client_userinfo_changed(clientNum);
		}
	}
	else
	{
		clientNum = level.sortedClients[0];
		if (level.clients[clientNum].pers.connected == CON_CONNECTED)
		{
			level.clients[clientNum].sess.wins++;
			client_userinfo_changed(clientNum);

			trap->SetConfigstring(CS_CLIENT_DUELWINNER, va("%i", clientNum));
		}

		clientNum = level.sortedClients[1];
		if (level.clients[clientNum].pers.connected == CON_CONNECTED)
		{
			level.clients[clientNum].sess.losses++;
			client_userinfo_changed(clientNum);
		}
	}
}

/*
=============
SortRanks

=============
*/
static int QDECL SortRanks(const void* a, const void* b)
{
	const gclient_t* ca = &level.clients[*(int*)a];
	const gclient_t* cb = &level.clients[*(int*)b];

	if (level.gametype == GT_POWERDUEL)
	{
		//sort single duelists first
		if (ca->sess.duelTeam == DUELTEAM_LONE && ca->sess.sessionTeam != TEAM_SPECTATOR)
		{
			return -1;
		}
		if (cb->sess.duelTeam == DUELTEAM_LONE && cb->sess.sessionTeam != TEAM_SPECTATOR)
		{
			return 1;
		}

		//others will be auto-sorted below but above spectators.
	}

	// sort special clients last
	if (ca->sess.spectatorState == SPECTATOR_SCOREBOARD || ca->sess.spectatorClient < 0)
	{
		return 1;
	}
	if (cb->sess.spectatorState == SPECTATOR_SCOREBOARD || cb->sess.spectatorClient < 0)
	{
		return -1;
	}

	// then connecting clients
	if (ca->pers.connected == CON_CONNECTING)
	{
		return 1;
	}
	if (cb->pers.connected == CON_CONNECTING)
	{
		return -1;
	}

	// then spectators
	if (ca->sess.sessionTeam == TEAM_SPECTATOR && cb->sess.sessionTeam == TEAM_SPECTATOR)
	{
		if (ca->sess.spectatorNum > cb->sess.spectatorNum)
		{
			return -1;
		}
		if (ca->sess.spectatorNum < cb->sess.spectatorNum)
		{
			return 1;
		}
		return 0;
	}
	if (ca->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return 1;
	}
	if (cb->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return -1;
	}

	// then sort by score
	if (ca->ps.persistant[PERS_SCORE]
		> cb->ps.persistant[PERS_SCORE])
	{
		return -1;
	}
	if (ca->ps.persistant[PERS_SCORE]
		< cb->ps.persistant[PERS_SCORE])
	{
		return 1;
	}
	return 0;
}

qboolean gQueueScoreMessage = qfalse;
int gQueueScoreMessageTime = 0;

//A new duel started so respawn everyone and make sure their stats are reset
static qboolean G_CanResetDuelists(void)
{
	int i = 0;
	while (i < 3)
	{
		//precheck to make sure they are all respawnable
		const gentity_t* ent = &g_entities[level.sortedClients[i]];

		if (!ent->inuse || !ent->client || ent->health <= 0 ||
			ent->client->sess.sessionTeam == TEAM_SPECTATOR ||
			ent->client->sess.duelTeam <= DUELTEAM_FREE)
		{
			return qfalse;
		}
		i++;
	}

	return qtrue;
}

qboolean g_noPDuelCheck = qfalse;

static void G_ResetDuelists(void)
{
	int i = 0;
	while (i < 3)
	{
		gentity_t* ent = &g_entities[level.sortedClients[i]];

		g_noPDuelCheck = qtrue;
		player_die(ent, ent, ent, 999, MOD_SUICIDE);
		g_noPDuelCheck = qfalse;
		trap->UnlinkEntity((sharedEntity_t*)ent);
		ClientSpawn(ent);
		i++;
	}
}

/*
============
CalculateRanks

Recalculates the score ranks of all players
This will be called on every client connect, begin, disconnect, death,
and team change.
============
*/
void CalculateRanks(void)
{
	int i = 0;
	gclient_t* cl = NULL;

	level.follow1 = -1;
	level.follow2 = -1;
	level.numConnectedClients = 0;
	level.numNonSpectatorClients = 0;
	level.numPlayingClients = 0;
	level.numVotingClients = 0; // don't count bots

	for (i = 0; i < ARRAY_LEN(level.numteamVotingClients); i++)
	{
		level.numteamVotingClients[i] = 0;
	}
	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected != CON_DISCONNECTED)
		{
			level.sortedClients[level.numConnectedClients] = i;
			level.numConnectedClients++;

			if (level.clients[i].sess.sessionTeam != TEAM_SPECTATOR || level.gametype == GT_DUEL || level.gametype ==
				GT_POWERDUEL)
			{
				if (level.clients[i].sess.sessionTeam != TEAM_SPECTATOR)
				{
					level.numNonSpectatorClients++;
				}

				// decide if this should be auto-followed
				if (level.clients[i].pers.connected == CON_CONNECTED)
				{
					if (level.clients[i].sess.sessionTeam != TEAM_SPECTATOR || level.clients[i].iAmALoser)
					{
						level.numPlayingClients++;
					}
					if (!(g_entities[i].r.svFlags & SVF_BOT))
					{
						level.numVotingClients++;
						if (level.clients[i].sess.sessionTeam == TEAM_RED)
							level.numteamVotingClients[0]++;
						else if (level.clients[i].sess.sessionTeam == TEAM_BLUE)
							level.numteamVotingClients[1]++;
					}
					if (level.follow1 == -1)
					{
						level.follow1 = i;
					}
					else if (level.follow2 == -1)
					{
						level.follow2 = i;
					}
				}
			}
		}
	}

	if (!g_warmup.integer || level.gametype == GT_SIEGE)
		level.warmupTime = 0;

	qsort(level.sortedClients, level.numConnectedClients,
		sizeof level.sortedClients[0], SortRanks);

	// set the rank value for all clients that are connected and not spectators
	if (level.gametype >= GT_TEAM)
	{
		// in team games, rank is just the order of the teams, 0=red, 1=blue, 2=tied
		for (i = 0; i < level.numConnectedClients; i++)
		{
			cl = &level.clients[level.sortedClients[i]];
			if (level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE])
			{
				cl->ps.persistant[PERS_RANK] = 2;
			}
			else if (level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE])
			{
				cl->ps.persistant[PERS_RANK] = 0;
			}
			else
			{
				cl->ps.persistant[PERS_RANK] = 1;
			}
		}
	}
	else
	{
		int rank = -1;
		int score = 0;
		for (i = 0; i < level.numPlayingClients; i++)
		{
			cl = &level.clients[level.sortedClients[i]];
			const int newScore = cl->ps.persistant[PERS_SCORE];
			if (i == 0 || newScore != score)
			{
				rank = i;
				// assume we aren't tied until the next client is checked
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank;
			}
			else if (i != 0)
			{
				// we are tied with the previous client
				level.clients[level.sortedClients[i - 1]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
			score = newScore;
			if (level.gametype == GT_SINGLE_PLAYER && level.numPlayingClients == 1)
			{
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
		}
	}

	// set the CS_SCORES1/2 configstrings, which will be visible to everyone
	if (level.gametype >= GT_TEAM)
	{
		trap->SetConfigstring(CS_SCORES1, va("%i", level.teamScores[TEAM_RED]));
		trap->SetConfigstring(CS_SCORES2, va("%i", level.teamScores[TEAM_BLUE]));
	}
	else
	{
		if (level.numConnectedClients == 0)
		{
			trap->SetConfigstring(CS_SCORES1, va("%i", SCORE_NOT_PRESENT));
			trap->SetConfigstring(CS_SCORES2, va("%i", SCORE_NOT_PRESENT));
		}
		else if (level.numConnectedClients == 1)
		{
			trap->SetConfigstring(
				CS_SCORES1, va("%i", level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE]));
			trap->SetConfigstring(CS_SCORES2, va("%i", SCORE_NOT_PRESENT));
		}
		else
		{
			trap->SetConfigstring(
				CS_SCORES1, va("%i", level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE]));
			trap->SetConfigstring(
				CS_SCORES2, va("%i", level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE]));
		}

		if (level.gametype != GT_DUEL && level.gametype != GT_POWERDUEL)
		{
			//when not in duel, use this configstring to pass the index of the player currently in first place
			if (level.numConnectedClients >= 1)
			{
				trap->SetConfigstring(CS_CLIENT_DUELWINNER, va("%i", level.sortedClients[0]));
			}
			else
			{
				trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");
			}
		}
	}

	// see if it is time to end the level
	CheckExitRules();

	// if we are at the intermission or in multi-frag Duel game mode, send the new info to everyone
	if (level.intermissiontime || level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		gQueueScoreMessage = qtrue;
		gQueueScoreMessageTime = level.time + 500;
		//SendScoreboardMessageToAllClients();
		//rww - Made this operate on a "queue" system because it was causing large overflows
	}
}

/*
========================================================================

MAP CHANGING

========================================================================
*/

/*
========================
SendScoreboardMessageToAllClients

Do this at BeginIntermission time and whenever ranks are recalculated
due to enters/exits/forced team changes
========================
*/
void SendScoreboardMessageToAllClients(void)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			DeathmatchScoreboardMessage(g_entities + i);
		}
	}
}

/*
========================
MoveClientToIntermission

When the intermission starts, this will be called for all players.
If a new client connects, this will be called after the spawn function.
========================
*/

void MoveClientToIntermission(gentity_t * ent)
{
	// take out of follow mode if needed
	if (ent->client->sess.spectatorState == SPECTATOR_FOLLOW)
	{
		StopFollowing(ent);
	}

	FindIntermissionPoint();
	// move to the spot
	VectorCopy(level.intermission_origin, ent->s.origin);
	VectorCopy(level.intermission_origin, ent->client->ps.origin);
	VectorCopy(level.intermission_angle, ent->client->ps.viewangles);
	ent->client->ps.pm_type = PM_INTERMISSION;

	// clean up powerup info
	memset(ent->client->ps.powerups, 0, sizeof ent->client->ps.powerups);

	G_LeaveVehicle(ent, qfalse);

	ent->client->ps.rocketLockIndex = ENTITYNUM_NONE;
	ent->client->ps.rocketLockTime = 0;

	ent->client->ps.eFlags = 0;
	ent->s.eFlags = 0;
	ent->client->ps.eFlags2 = 0;
	ent->s.eFlags2 = 0;
	ent->s.eType = ET_GENERAL;
	ent->s.modelIndex = 0;
	ent->s.loopSound = 0;
	ent->s.loopIsSoundset = qfalse;
	ent->s.event = 0;
	ent->r.contents = 0;
}

/*
==================
FindIntermissionPoint

This is also used for spectator spawns
==================
*/
extern int gSiegeRoundWinningTeam;

void FindIntermissionPoint(void)
{
	gentity_t* ent = NULL;

	// find the intermission spot
	if (level.gametype == GT_SIEGE
		&& level.intermissiontime
		&& level.intermissiontime <= level.time
		&& gSiegeRoundEnded)
	{
		if (gSiegeRoundWinningTeam == SIEGETEAM_TEAM1)
		{
			ent = G_Find(NULL, FOFS(classname), "info_player_intermission_red");
			if (ent && ent->target2)
			{
				G_UseTargets2(ent, ent, ent->target2);
			}
		}
		else if (gSiegeRoundWinningTeam == SIEGETEAM_TEAM2)
		{
			ent = G_Find(NULL, FOFS(classname), "info_player_intermission_blue");
			if (ent && ent->target2)
			{
				G_UseTargets2(ent, ent, ent->target2);
			}
		}
	}
	if (!ent)
	{
		ent = G_Find(NULL, FOFS(classname), "info_player_intermission");
	}
	if (!ent)
	{
		// the map creator forgot to put in an intermission point...
		SelectSpawnPoint(vec3_origin, level.intermission_origin, level.intermission_angle, TEAM_SPECTATOR, qfalse);
	}
	else
	{
		VectorCopy(ent->s.origin, level.intermission_origin);
		VectorCopy(ent->s.angles, level.intermission_angle);
		// if it has a target, look towards it
		if (ent->target)
		{
			const gentity_t* target = G_PickTarget(ent->target);
			if (target)
			{
				vec3_t dir = { 0 };
				VectorSubtract(target->s.origin, level.intermission_origin, dir);
				vectoangles(dir, level.intermission_angle);
			}
		}
	}
}

qboolean DuelLimitHit(void);

/*
==================
BeginIntermission
==================
*/
void BeginIntermission(void)
{
	if (level.intermissiontime)
	{
		return; // already active
	}

	// if in tournament mode, change the wins / losses
	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");

		if (level.gametype != GT_POWERDUEL)
		{
			AdjustTournamentScores();
		}
		if (DuelLimitHit())
		{
			gDuelExit = qtrue;
		}
		else
		{
			gDuelExit = qfalse;
		}
	}

	level.intermissiontime = level.time;

	// move all clients to the intermission point
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* client = g_entities + i;
		if (!client->inuse)
			continue;
		// respawn if dead
		if (client->health <= 0)
		{
			if (level.gametype != GT_POWERDUEL ||
				!client->client ||
				client->client->sess.sessionTeam != TEAM_SPECTATOR)
			{
				//don't respawn spectators in powerduel or it will mess the line order all up
				ClientRespawn(client);
			}
		}
		MoveClientToIntermission(client);
	}

	// send the current scoring to all clients
	SendScoreboardMessageToAllClients();
}

qboolean DuelLimitHit(void)
{
	for (int i = 0; i < sv_maxclients.integer; i++)
	{
		const gclient_t* cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}

		if (duel_fraglimit.integer && cl->sess.wins >= duel_fraglimit.integer)
		{
			return qtrue;
		}
	}

	return qfalse;
}

static void DuelResetWinsLosses(void)
{
	for (int i = 0; i < sv_maxclients.integer; i++)
	{
		gclient_t* cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}

		cl->sess.wins = 0;
		cl->sess.losses = 0;
	}
}

/*
=============
ExitLevel

When the intermission has been exited, the server is either killed
or moved to a new level based on the "nextmap" cvar

=============
*/
extern void SiegeDoTeamAssign(void); //g_saga.c
extern siegePers_t g_siegePersistant; //g_saga.c
void ExitLevel(void)
{
	int i = 0;

	// if we are running a tournament map, kick the loser to spectator status,
	// which will automatically grab the next spectator and restart
	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		if (!DuelLimitHit())
		{
			if (!level.restarted)
			{
				trap->SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
				level.restarted = qtrue;
				level.changemap = NULL;
				level.intermissiontime = 0;
			}
			return;
		}

		DuelResetWinsLosses();
	}

	if (level.gametype == GT_SIEGE &&
		g_siegeTeamSwitch.integer &&
		g_siegePersistant.beatingTime)
	{
		//restart same map...
		trap->SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
	}
	else
	{
		trap->SendConsoleCommand(EXEC_APPEND, "vstr nextmap\n");
	}
	level.changemap = NULL;
	level.intermissiontime = 0;

	if (level.gametype == GT_SIEGE &&
		g_siegeTeamSwitch.integer)
	{
		//switch out now
		SiegeDoTeamAssign();
	}

	// reset all the scores so we don't enter the intermission again
	level.teamScores[TEAM_RED] = 0;
	level.teamScores[TEAM_BLUE] = 0;
	for (i = 0; i < sv_maxclients.integer; i++)
	{
		gclient_t* cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		cl->ps.persistant[PERS_SCORE] = 0;
	}

	// we need to do this here before chaning to CON_CONNECTING
	G_WriteSessionData();

	// change all client states to connecting, so the early players into the
	// next level will know the others aren't done reconnecting
	for (i = 0; i < sv_maxclients.integer; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			level.clients[i].pers.connected = CON_CONNECTING;
		}
	}
}

/*
=================
G_LogPrintf

Print to the logfile with a time stamp if it is open
=================
*/
void QDECL G_LogPrintf(const char* fmt, ...)
{
	va_list		argptr = { 0 };
	char		string[1024] = { 0 };
	int			mins = 0, seconds = 0, msec = 0, l = 0;

	msec = level.time - level.startTime;

	seconds = msec / 1000;
	mins = seconds / 60;
	seconds %= 60;

	Com_sprintf(string, sizeof(string), "%i:%02i ", mins, seconds);

	l = strlen(string);

	va_start(argptr, fmt);
	Q_vsnprintf(string + l, sizeof(string) - l, fmt, argptr);
	va_end(argptr);

	if (dedicated.integer)
		trap->Print("%s", string + l);

	if (!level.logFile)
		return;

	trap->FS_Write(string, strlen(string), level.logFile);
}

/*
=================
G_SecurityLogPrintf

Print to the security logfile with a time stamp if it is open
=================
*/
void QDECL G_SecurityLogPrintf(const char* fmt, ...)
{
	va_list argptr = { 0 };
	char string[1024] = { 0 };
	time_t rawtime = 0;

	time(&rawtime);
	localtime(&rawtime);
	strftime(string, sizeof string, "[%Y-%m-%d] [%H:%M:%S] ", gmtime(&rawtime));
	const int timeLen = strlen(string);

	va_start(argptr, fmt);
	Q_vsnprintf(string + timeLen, sizeof string - timeLen, fmt, argptr);
	va_end(argptr);

	if (dedicated.integer)
		trap->Print("%s", string + timeLen);

	if (!level.security.log)
		return;

	trap->FS_Write(string, strlen(string), level.security.log);
}

/*
================
LogExit

Append information about this game to the log file
================
*/
void LogExit(const char* string)
{
	G_LogPrintf("Exit: %s\n", string);

	level.intermissionQueued = level.time;

	// this will keep the clients from playing any voice sounds
	// that will get cut off when the queued intermission starts
	trap->SetConfigstring(CS_INTERMISSION, "1");

	// don't send more than 32 scores (FIXME?)
	int numSorted = level.numConnectedClients;
	if (numSorted > 32)
	{
		numSorted = 32;
	}

	if (level.gametype >= GT_TEAM)
	{
		G_LogPrintf("red:%i  blue:%i\n",
			level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE]);
	}

	for (int i = 0; i < numSorted; i++)
	{
		gclient_t* cl = &level.clients[level.sortedClients[i]];

		if (cl->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		if (cl->pers.connected == CON_CONNECTING)
		{
			continue;
		}

		const int ping = cl->ps.ping < 999 ? cl->ps.ping : 999;

		if (level.gametype >= GT_TEAM)
		{
			G_LogPrintf("(%s) score: %i  ping: %i  client: [%s] %i \"%s^7\"\n", TeamName(cl->ps.persistant[PERS_TEAM]),
				cl->ps.persistant[PERS_SCORE], ping, cl->pers.guid, level.sortedClients[i], cl->pers.netname);
		}
		else
		{
			G_LogPrintf("score: %i  ping: %i  client: [%s] %i \"%s^7\"\n", cl->ps.persistant[PERS_SCORE], ping,
				cl->pers.guid, level.sortedClients[i], cl->pers.netname);
		}
	}
}

qboolean gDidDuelStuff = qfalse; //gets reset on game reinit

/*
=================
CheckIntermissionExit

The level will stay at the intermission for a minimum of 5 seconds
If all players wish to continue, the level will then exit.
If one or more players have not acknowledged the continue, the game will
wait 10 seconds before going on.
=================
*/
static void CheckIntermissionExit(void)
{
	int i = 0;
	gclient_t* cl = NULL;

	// see which players are ready
	int ready = 0;
	int notReady = 0;
	int readyMask = 0;
	for (i = 0; i < sv_maxclients.integer; i++)
	{
		cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (g_entities[i].r.svFlags & SVF_BOT)
		{
			continue;
		}

		if (cl->readyToExit)
		{
			ready++;
			if (i < 16)
			{
				readyMask |= 1 << i;
			}
		}
		else
		{
			notReady++;
		}
	}

	if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL) && !gDidDuelStuff &&
		level.time > level.intermissiontime + 2000)
	{
		gDidDuelStuff = qtrue;

		if (g_austrian.integer && level.gametype != GT_POWERDUEL)
		{
			G_LogPrintf("Duel Results:\n");
			G_LogPrintf("winner: %s, score: %d, wins/losses: %d/%d\n",
				level.clients[level.sortedClients[0]].pers.netname,
				level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE],
				level.clients[level.sortedClients[0]].sess.wins,
				level.clients[level.sortedClients[0]].sess.losses);
			G_LogPrintf("loser: %s, score: %d, wins/losses: %d/%d\n",
				level.clients[level.sortedClients[1]].pers.netname,
				level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE],
				level.clients[level.sortedClients[1]].sess.wins,
				level.clients[level.sortedClients[1]].sess.losses);
		}
		// if we are running a tournament map, kick the loser to spectator status,
		// which will automatically grab the next spectator and restart
		if (!DuelLimitHit())
		{
			if (level.gametype == GT_POWERDUEL)
			{
				RemovePowerDuelLosers();
				AddPowerDuelPlayers();
			}
			else
			{
				if (level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE] ==
					level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE] &&
					level.clients[level.sortedClients[0]].pers.connected == CON_CONNECTED &&
					level.clients[level.sortedClients[1]].pers.connected == CON_CONNECTED)
				{
					RemoveDuelDrawLoser();
				}
				else
				{
					RemoveTournamentLoser();
				}
				AddTournamentPlayer();
			}

			if (g_austrian.integer)
			{
				if (level.gametype == GT_POWERDUEL)
				{
					G_LogPrintf("Power Duel Initiated: %s %d/%d vs %s %d/%d and %s %d/%d, kill limit: %d\n",
						level.clients[level.sortedClients[0]].pers.netname,
						level.clients[level.sortedClients[0]].sess.wins,
						level.clients[level.sortedClients[0]].sess.losses,
						level.clients[level.sortedClients[1]].pers.netname,
						level.clients[level.sortedClients[1]].sess.wins,
						level.clients[level.sortedClients[1]].sess.losses,
						level.clients[level.sortedClients[2]].pers.netname,
						level.clients[level.sortedClients[2]].sess.wins,
						level.clients[level.sortedClients[2]].sess.losses,
						fraglimit.integer);
				}
				else
				{
					G_LogPrintf("Duel Initiated: %s %d/%d vs %s %d/%d, kill limit: %d\n",
						level.clients[level.sortedClients[0]].pers.netname,
						level.clients[level.sortedClients[0]].sess.wins,
						level.clients[level.sortedClients[0]].sess.losses,
						level.clients[level.sortedClients[1]].pers.netname,
						level.clients[level.sortedClients[1]].sess.wins,
						level.clients[level.sortedClients[1]].sess.losses,
						fraglimit.integer);
				}
			}

			if (level.gametype == GT_POWERDUEL)
			{
				if (level.numPlayingClients >= 3 && level.numNonSpectatorClients >= 3)
				{
					trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i|%i", level.sortedClients[0],
						level.sortedClients[1], level.sortedClients[2]));
					trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");
				}
			}
			else
			{
				if (level.numPlayingClients >= 2)
				{
					trap->SetConfigstring(
						CS_CLIENT_DUELISTS, va("%i|%i", level.sortedClients[0], level.sortedClients[1]));
					trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");
				}
			}

			return;
		}

		if (g_austrian.integer && level.gametype != GT_POWERDUEL)
		{
			G_LogPrintf("Duel Tournament Winner: %s wins/losses: %d/%d\n",
				level.clients[level.sortedClients[0]].pers.netname,
				level.clients[level.sortedClients[0]].sess.wins,
				level.clients[level.sortedClients[0]].sess.losses);
		}

		if (level.gametype == GT_POWERDUEL)
		{
			RemovePowerDuelLosers();
			AddPowerDuelPlayers();

			if (level.numPlayingClients >= 3 && level.numNonSpectatorClients >= 3)
			{
				trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i|%i", level.sortedClients[0], level.sortedClients[1],
					level.sortedClients[2]));
				trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");
			}
		}
		else
		{
			//this means we hit the duel limit so reset the wins/losses
			//but still push the loser to the back of the line, and retain the order for
			//the map change
			if (level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE] ==
				level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE] &&
				level.clients[level.sortedClients[0]].pers.connected == CON_CONNECTED &&
				level.clients[level.sortedClients[1]].pers.connected == CON_CONNECTED)
			{
				RemoveDuelDrawLoser();
			}
			else
			{
				RemoveTournamentLoser();
			}

			AddTournamentPlayer();

			if (level.numPlayingClients >= 2)
			{
				trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i", level.sortedClients[0], level.sortedClients[1]));
				trap->SetConfigstring(CS_CLIENT_DUELWINNER, "-1");
			}
		}
	}

	if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL) && !gDuelExit)
	{
		//in duel, we have different behaviour for between-round intermissions
		if (level.time > level.intermissiontime + 4000)
		{
			//automatically go to next after 4 seconds
			ExitLevel();
			return;
		}

		for (i = 0; i < sv_maxclients.integer; i++)
		{
			//being in a "ready" state is not necessary here, so clear it for everyone
			//yes, I also thinking holding this in a ps value uniquely for each player
			//is bad and wrong, but it wasn't my idea.
			cl = level.clients + i;
			if (cl->pers.connected != CON_CONNECTED)
			{
				continue;
			}
			cl->ps.stats[STAT_CLIENTS_READY] = 0;
		}
		return;
	}

	// copy the readyMask to each player's stats so
	// it can be displayed on the scoreboard
	for (i = 0; i < sv_maxclients.integer; i++)
	{
		cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		cl->ps.stats[STAT_CLIENTS_READY] = readyMask;
	}

	// never exit in less than five seconds
	if (level.time < level.intermissiontime + 5000)
	{
		return;
	}

	if (d_noIntermissionWait.integer)
	{
		//don't care who wants to go, just go.
		ExitLevel();
		return;
	}

	// if nobody wants to go, clear timer
	if (!ready)
	{
		level.readyToExit = qfalse;
		return;
	}

	// if everyone wants to go, go now
	if (!notReady)
	{
		ExitLevel();
		return;
	}

	// the first person to ready starts the ten second timeout
	if (!level.readyToExit)
	{
		level.readyToExit = qtrue;
		level.exitTime = level.time;
	}

	// if we have waited ten seconds since at least one player
	// wanted to exit, go ahead
	if (level.time < level.exitTime + 10000)
	{
		return;
	}

	ExitLevel();
}

/*
=============
ScoreIsTied
=============
*/
static qboolean ScoreIsTied(void)
{
	if (level.numPlayingClients < 2)
	{
		return qfalse;
	}

	if (level.gametype >= GT_TEAM)
	{
		return level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE];
	}

	const int a = level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE];
	const int b = level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE];

	return a == b;
}

#define LMSRESETTIME		5000		//amount of time LMS being found and the LMS round reset.
qboolean LMSReset = qfalse;
int LMSResetTime = 0;

static void CheckLMS(void)
{
	int i = 0;
	if (!LMSReset //not already reseting
		&& g_lms.integer > 0 && BG_IsLMSGametype(g_gametype.integer)
		&& LMS_EnoughPlayers())
	{
		//check to see if there's only one LAST MAN STANDING!
		int counts[TEAM_NUM_TEAMS] = { 0 };
		counts[TEAM_FREE] = 0;
		counts[TEAM_RED] = 0;
		counts[TEAM_BLUE] = 0;

		for (i = 0; i < level.numNonSpectatorClients; i++)
		{
			const gentity_t* ent = &g_entities[level.sortedClients[i]];
			if (ent->health > 0 && ent->client->tempSpectate < level.time //actively alive ingame
				|| ent->lives >= 1) //or still has lives left and can respawn
			{
				//this dude is alive and has lives
				counts[ent->client->sess.sessionTeam]++;
			}
		}

		if (level.gametype >= GT_TEAM)
		{
			//either team must have no players
			if (counts[TEAM_RED] <= 0 || counts[TEAM_BLUE] <= 0)
			{
				//only one side has players left
				LMSReset = qtrue;
				LMSResetTime = level.time + LMSRESETTIME;
			}
		}
		else
		{
			if (counts[TEAM_FREE] <= 1)
			{
				//one or fewer left, LMS!
				LMSReset = qtrue;
				LMSResetTime = level.time + LMSRESETTIME;
			}
		}
	}
	else if (LMSReset && LMSResetTime < level.time)
	{
		//reset all the players if we've finished a LMS round.
		const gentity_t* winner = NULL;
		for (i = 0; i < level.numNonSpectatorClients; i++)
		{
			gentity_t* ent = &g_entities[level.sortedClients[i]];
			ent->lives = g_lmslives.integer >= 1 ? g_lmslives.integer : 1;
			if (ent->health <= 0 || ent->client->tempSpectate > level.time)
			{
				ClientRespawn(ent);
				ent->client->tempSpectate = 0;
				if (!(ent->r.svFlags & SVF_BOT))
				{
					//let them know that they suck.
					trap->SendServerCommand(ent->s.number, va("LMSLose"));
				}
			}
			else
			{
				winner = ent;
				ent->lives--; //deduct survivor's initial life since they're already alive.
				if (!(ent->r.svFlags & SVF_BOT))
				{
					//let them know that they suck.
					trap->SendServerCommand(ent->s.number, va("LMSWin"));
				}
			}
		}

		if (winner)
		{
			if (level.gametype < GT_TEAM)
			{
				trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_YELLOW " was the last man standing!\n\"",
					winner->client->pers.netname));
			}
			else
			{
				switch (winner->client->sess.sessionTeam)
				{
				case TEAM_BLUE:
					trap->SendServerCommand(
						-1, va("cp \"" S_COLOR_BLUE "Blue team" S_COLOR_YELLOW " was the last team standing!\n\""));
					break;
				case TEAM_RED:
					trap->SendServerCommand(
						-1, va("cp \"" S_COLOR_RED "Red team" S_COLOR_YELLOW " was the last team standing!\n\""));
					break;
				default:;
				}
			}
		}

		LMSReset = qfalse;
		LMSResetTime = 0;
	}
}

/*
=================
CheckExitRules

There will be a delay between the time the exit is qualified for
and the time everyone is moved to the intermission spot, so you
can see the last frag.
=================
*/
qboolean g_endPDuel = qfalse;

void CheckExitRules(void)
{
	int i = 0;
	char* sKillLimit = NULL;
	qboolean printLimit = qtrue;
	// if at the intermission, wait for all non-bots to
	// signal ready, then go to next level
	if (level.intermissiontime)
	{
		CheckIntermissionExit();
		return;
	}

	if (gDoSlowMoDuel)
	{
		//don't go to intermission while in slow motion
		return;
	}

	if (gEscaping)
	{
		int numLiveClients = 0;

		for (i = 0; i < MAX_CLIENTS; i++)
		{
			if (g_entities[i].inuse && g_entities[i].client && g_entities[i].health > 0)
			{
				if (g_entities[i].client->sess.sessionTeam != TEAM_SPECTATOR &&
					!(g_entities[i].client->ps.pm_flags & PMF_FOLLOW))
				{
					numLiveClients++;
				}
			}
		}
		if (gEscapeTime < level.time)
		{
			gEscaping = qfalse;
			LogExit("Escape time ended.");
			return;
		}
		if (!numLiveClients)
		{
			gEscaping = qfalse;
			LogExit("Everyone failed to escape.");
			return;
		}
	}

	if (level.intermissionQueued)
	{
		const int time = INTERMISSION_DELAY_TIME;
		if (level.time - level.intermissionQueued >= time)
		{
			level.intermissionQueued = 0;
			BeginIntermission();
		}
		return;
	}

	// check for sudden death
	if (level.gametype != GT_SIEGE)
	{
		if (ScoreIsTied())
		{
			// always wait for sudden death
			if (level.gametype != GT_DUEL || !timelimit.value)
			{
				if (level.gametype != GT_POWERDUEL)
				{
					return;
				}
			}
		}
	}

	if (level.gametype != GT_SIEGE)
	{
		// no time limit in the missions (as in SP)
		if (timelimit.value > 0.0f && !level.warmupTime && level.gametype != GT_SINGLE_PLAYER)
		{
			if (level.time - level.startTime >= timelimit.value * 60000)
			{
				trap->SendServerCommand(-1, va("print \"%s.\n\"", G_GetStringEdString("MD_MP_SVGAME", "TIMELIMIT_HIT")));
				if (d_powerDuelPrint.integer)
				{
					Com_Printf("POWERDUEL WIN CONDITION: Timelimit hit (1)\n");
				}
				LogExit("Timelimit hit.");
				return;
			}
		}
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		//don't check for fraglimit hit.
		return;
	}

	if (level.gametype == GT_POWERDUEL && level.numPlayingClients >= 3)
	{
		if (g_endPDuel)
		{
			g_endPDuel = qfalse;
			LogExit("Powerduel ended.");
		}
		return;
	}

	if (level.numPlayingClients < 2)
	{
		return;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		if (fraglimit.integer > 1)
		{
			sKillLimit = "Kill limit hit.";
		}
		else
		{
			sKillLimit = "";
			printLimit = qfalse;
		}
	}
	else
	{
		sKillLimit = "Kill limit hit.";
	}
	if (level.gametype < GT_SIEGE && fraglimit.integer)
	{
		if (level.teamScores[TEAM_RED] >= fraglimit.integer)
		{
			trap->SendServerCommand(
				-1, va("print \"Red %s\n\"", G_GetStringEdString("MD_MP_SVGAME", "HIT_THE_KILL_LIMIT")));
			if (d_powerDuelPrint.integer)
			{
				Com_Printf("POWERDUEL WIN CONDITION: Kill limit (1)\n");
			}
			LogExit(sKillLimit);
			return;
		}

		if (level.teamScores[TEAM_BLUE] >= fraglimit.integer)
		{
			trap->SendServerCommand(-1, va("print \"Blue %s\n\"",
				G_GetStringEdString("MD_MP_SVGAME", "HIT_THE_KILL_LIMIT")));
			if (d_powerDuelPrint.integer)
			{
				Com_Printf("POWERDUEL WIN CONDITION: Kill limit (2)\n");
			}
			LogExit(sKillLimit);
			return;
		}

		for (i = 0; i < sv_maxclients.integer; i++)
		{
			gclient_t* cl = level.clients + i;
			if (cl->pers.connected != CON_CONNECTED)
			{
				continue;
			}
			if (cl->sess.sessionTeam != TEAM_FREE)
			{
				continue;
			}

			if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL) && duel_fraglimit.integer && cl->sess.wins
				>= duel_fraglimit.integer)
			{
				if (d_powerDuelPrint.integer)
				{
					Com_Printf("POWERDUEL WIN CONDITION: Duel limit hit (1)\n");
				}
				LogExit("Duel limit hit.");
				gDuelExit = qtrue;
				trap->SendServerCommand(-1, va("print \"%s" S_COLOR_WHITE " hit the win limit.\n\"",
					cl->pers.netname));
				return;
			}

			if (cl->ps.persistant[PERS_SCORE] >= fraglimit.integer)
			{
				if (d_powerDuelPrint.integer)
				{
					Com_Printf("POWERDUEL WIN CONDITION: Kill limit (3)\n");
				}
				LogExit(sKillLimit);
				gDuelExit = qfalse;
				if (printLimit)
				{
					trap->SendServerCommand(-1, va("print \"%s" S_COLOR_WHITE " %s.\n\"",
						cl->pers.netname,
						G_GetStringEdString("MD_MP_SVGAME", "HIT_THE_KILL_LIMIT")
					)
					);
				}
				return;
			}
		}
	}

	if (level.gametype >= GT_CTF && capturelimit.integer)
	{
		if (level.teamScores[TEAM_RED] >= capturelimit.integer)
		{
			trap->SendServerCommand(-1, va("print \"%s \"", G_GetStringEdString("MD_MP_SVGAME", "PRINTREDTEAM")));
			trap->SendServerCommand(-1, va("print \"%s.\n\"", G_GetStringEdString("MD_MP_SVGAME", "HIT_CAPTURE_LIMIT")));
			LogExit("Capturelimit hit.");
			return;
		}

		if (level.teamScores[TEAM_BLUE] >= capturelimit.integer)
		{
			trap->SendServerCommand(-1, va("print \"%s \"", G_GetStringEdString("MD_MP_SVGAME", "PRINTBLUETEAM")));
			trap->SendServerCommand(-1, va("print \"%s.\n\"", G_GetStringEdString("MD_MP_SVGAME", "HIT_CAPTURE_LIMIT")));
			LogExit("Capturelimit hit.");
		}
	}
}

/*
========================================================================

FUNCTIONS CALLED EVERY FRAME

========================================================================
*/

static void G_RemoveDuelist(const int team)
{
	int i = 0;
	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent->inuse && ent->client && ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
			ent->client->sess.duelTeam == team)
		{
			SetTeam(ent, "s");
		}
		i++;
	}
}

/*
=============
CheckTournament

Once a frame, check for changes in tournament player state
=============
*/
int g_duelPrintTimer = 0;

static void CheckTournament(void)
{
	// check because we run 3 game frames before calling Connect and/or ClientBegin
	// for clients on a map_restart
	//	if ( level.numPlayingClients == 0 && (level.gametype != GT_POWERDUEL) ) {
	//		return;
	//	}

	if (level.gametype == GT_POWERDUEL)
	{
		if (level.numPlayingClients >= 3 && level.numNonSpectatorClients >= 3)
		{
			trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i|%i", level.sortedClients[0], level.sortedClients[1],
				level.sortedClients[2]));
		}
	}
	else
	{
		if (level.numPlayingClients >= 2)
		{
			trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i", level.sortedClients[0], level.sortedClients[1]));
		}
	}

	if (level.gametype == GT_DUEL)
	{
		// pull in a spectator if needed
		if (level.numPlayingClients < 2 && !level.intermissiontime && !level.intermissionQueued)
		{
			AddTournamentPlayer();

			if (level.numPlayingClients >= 2)
			{
				trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i", level.sortedClients[0], level.sortedClients[1]));
			}
		}

		if (level.numPlayingClients >= 2)
		{
			// nmckenzie: DUEL_HEALTH
			if (g_showDuelHealths.integer >= 1)
			{
				const playerState_t* ps1 = &level.clients[level.sortedClients[0]].ps;
				const playerState_t* ps2 = &level.clients[level.sortedClients[1]].ps;
				trap->SetConfigstring(CS_CLIENT_DUELHEALTHS, va("%i|%i|!",
					ps1->stats[STAT_HEALTH], ps2->stats[STAT_HEALTH]));
			}
		}

		//rww - It seems we have decided there will be no warmup in duel.
		//if (!g_warmup.integer)
		{
			//don't care about any of this stuff then, just add people and leave me alone
			level.warmupTime = 0;
			return;
		}
	}
	if (level.gametype == GT_POWERDUEL)
	{
		if (level.numPlayingClients < 2)
		{
			//hmm, ok, pull more in.
			g_dontFrickinCheck = qfalse;
		}

		if (level.numPlayingClients > 3)
		{
			//umm..yes..lets take care of that then.
			int lone = 0, dbl = 0;

			G_PowerDuelCount(&lone, &dbl, qfalse);
			if (lone > 1)
			{
				G_RemoveDuelist(DUELTEAM_LONE);
			}
			else if (dbl > 2)
			{
				G_RemoveDuelist(DUELTEAM_DOUBLE);
			}
		}
		else if (level.numPlayingClients < 3)
		{
			//hmm, someone disconnected or something and we need em
			int lone = 0, dbl = 0;

			G_PowerDuelCount(&lone, &dbl, qfalse);
			if (lone < 1)
			{
				g_dontFrickinCheck = qfalse;
			}
			else if (dbl < 1)
			{
				g_dontFrickinCheck = qfalse;
			}
		}

		// pull in a spectator if needed
		if (level.numPlayingClients < 3 && !g_dontFrickinCheck)
		{
			AddPowerDuelPlayers();

			if (level.numPlayingClients >= 3 &&
				G_CanResetDuelists())
			{
				gentity_t* te = G_TempEntity(vec3_origin, EV_GLOBAL_DUEL);
				te->r.svFlags |= SVF_BROADCAST;
				//this is really pretty nasty, but..
				te->s.otherEntityNum = level.sortedClients[0];
				te->s.otherentityNum2 = level.sortedClients[1];
				te->s.groundEntityNum = level.sortedClients[2];

				trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i|%i", level.sortedClients[0], level.sortedClients[1],
					level.sortedClients[2]));
				G_ResetDuelists();

				g_dontFrickinCheck = qtrue;
			}
			else if (level.numPlayingClients > 0 ||
				level.numConnectedClients > 0)
			{
				if (g_duelPrintTimer < level.time)
				{
					//print once every 10 seconds
					int lone = 0, dbl = 0;

					G_PowerDuelCount(&lone, &dbl, qtrue);
					if (lone < 1)
					{
						trap->SendServerCommand(-1, va("cp \"%s\n\"",
							G_GetStringEdString("MD_MP_SVGAME", "DUELMORESINGLE")));
					}
					else
					{
						trap->SendServerCommand(-1, va("cp \"%s\n\"",
							G_GetStringEdString("MD_MP_SVGAME", "DUELMOREPAIRED")));
					}
					g_duelPrintTimer = level.time + 10000;
				}
			}

			if (level.numPlayingClients >= 3 && level.numNonSpectatorClients >= 3)
			{
				//pulled in a needed person
				if (G_CanResetDuelists())
				{
					gentity_t* te = G_TempEntity(vec3_origin, EV_GLOBAL_DUEL);
					te->r.svFlags |= SVF_BROADCAST;
					//this is really pretty nasty, but..
					te->s.otherEntityNum = level.sortedClients[0];
					te->s.otherentityNum2 = level.sortedClients[1];
					te->s.groundEntityNum = level.sortedClients[2];

					trap->SetConfigstring(CS_CLIENT_DUELISTS, va("%i|%i|%i", level.sortedClients[0],
						level.sortedClients[1], level.sortedClients[2]));

					if (g_austrian.integer)
					{
						G_LogPrintf("Duel Initiated: %s %d/%d vs %s %d/%d and %s %d/%d, kill limit: %d\n",
							level.clients[level.sortedClients[0]].pers.netname,
							level.clients[level.sortedClients[0]].sess.wins,
							level.clients[level.sortedClients[0]].sess.losses,
							level.clients[level.sortedClients[1]].pers.netname,
							level.clients[level.sortedClients[1]].sess.wins,
							level.clients[level.sortedClients[1]].sess.losses,
							level.clients[level.sortedClients[2]].pers.netname,
							level.clients[level.sortedClients[2]].sess.wins,
							level.clients[level.sortedClients[2]].sess.losses,
							fraglimit.integer);
					}
					//trap->SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
					//FIXME: This seems to cause problems. But we'd like to reset things whenever a new opponent is set.
				}
			}
		}
		else
		{
			//if you have proper num of players then don't try to add again
			g_dontFrickinCheck = qtrue;
		}

		level.warmupTime = 0;
		return;
	}
	if (level.warmupTime != 0)
	{
		qboolean notEnough = qfalse;

		if (level.gametype > GT_TEAM)
		{
			int counts[TEAM_NUM_TEAMS] = { 0 };
			counts[TEAM_BLUE] = TeamCount(-1, TEAM_BLUE);
			counts[TEAM_RED] = TeamCount(-1, TEAM_RED);

			if (counts[TEAM_RED] < 1 || counts[TEAM_BLUE] < 1)
			{
				notEnough = qtrue;
			}
		}
		else if (level.numPlayingClients < 2)
		{
			notEnough = qtrue;
		}

		if (notEnough)
		{
			if (level.warmupTime != -1)
			{
				level.warmupTime = -1;
				trap->SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
				G_LogPrintf("Warmup:\n");
			}
			return; // still waiting for team members
		}

		if (level.warmupTime == 0)
		{
			return;
		}

		// if all players have arrived, start the countdown
		if (level.warmupTime < 0)
		{
			// fudge by -1 to account for extra delays
			if (g_warmup.integer > 1)
			{
				level.warmupTime = level.time + (g_warmup.integer - 1) * 1000;
			}
			else
			{
				level.warmupTime = 0;
			}
			trap->SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
			return;
		}

		// if the warmup time has counted down, restart
		if (level.time > level.warmupTime)
		{
			level.warmupTime += 10000;
			trap->Cvar_Set("g_restarted", "1");
			trap->Cvar_Update(&g_restarted);
			trap->SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
			level.restarted = qtrue;
		}
	}
}

/*
==================
CheckVote
==================
*/
static void CheckVote(void)
{
	if (level.voteExecuteTime && level.voteExecuteTime < level.time)
	{
		level.voteExecuteTime = 0;
		trap->SendConsoleCommand(EXEC_APPEND, va("%s\n", level.voteString));

		if (level.votingGametype)
		{
			if (level.gametype != level.votingGametypeTo)
			{
				//If we're voting to a different game type, be sure to refresh all the map stuff
				const char* nextMap = G_RefreshNextMap(level.votingGametypeTo, qtrue);

				//if (level.votingGametypeTo == GT_SIEGE)
				//{ //ok, kick all the bots, cause the aren't supported!
				//  G_KickAllBots();
				//	//just in case, set this to 0 too... I guess...maybe?
				//	//trap->Cvar_Set("bot_minplayers", "0");
				//}

				if (nextMap && nextMap[0])
				{
					trap->SendConsoleCommand(EXEC_APPEND, va("map %s\n", nextMap));
				}
			}
			else
			{
				//otherwise, just leave the map until a restart
				G_RefreshNextMap(level.votingGametypeTo, qfalse);
			}

			if (g_fraglimitVoteCorrection.integer)
			{
				//This means to auto-correct fraglimit when voting to and from duel.
				const int currentGT = level.gametype;
				const int currentFL = fraglimit.integer;
				const int currentTL = timelimit.integer;

				if ((level.votingGametypeTo == GT_DUEL || level.votingGametypeTo == GT_POWERDUEL) && currentGT !=
					GT_DUEL && currentGT != GT_POWERDUEL)
				{
					if (currentFL > 3 || !currentFL)
					{
						//if voting to duel, and fraglimit is more than 3 (or unlimited), then set it down to 3
						trap->SendConsoleCommand(EXEC_APPEND, "fraglimit 3\n");
					}
					if (currentTL)
					{
						//if voting to duel, and timelimit is set, make it unlimited
						trap->SendConsoleCommand(EXEC_APPEND, "timelimit 0\n");
					}
				}
				else if (level.votingGametypeTo != GT_DUEL && level.votingGametypeTo != GT_POWERDUEL &&
					(currentGT == GT_DUEL || currentGT == GT_POWERDUEL))
				{
					if (currentFL && currentFL < 20)
					{
						//if voting from duel, an fraglimit is less than 20, then set it up to 20
						trap->SendConsoleCommand(EXEC_APPEND, "fraglimit 20\n");
					}
				}
			}

			level.votingGametype = qfalse;
			level.votingGametypeTo = 0;
		}
	}
	if (!level.voteTime)
	{
		return;
	}
	if (level.time - level.voteTime >= VOTE_TIME || level.voteYes + level.voteNo == 0)
	{
		trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "VOTEFAILED"),
			level.voteStringClean));
	}
	else
	{
		if (level.voteYes > level.numVotingClients / 2)
		{
			// execute the command, then remove the vote
			trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "VOTEPASSED"),
				level.voteStringClean));
			level.voteExecuteTime = level.time + level.voteExecuteDelay;
		}

		// same behavior as a timeout
		else if (level.voteNo >= (level.numVotingClients + 1) / 2)
			trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "VOTEFAILED"),
				level.voteStringClean));

		else // still waiting for a majority
			return;
	}
	level.voteTime = 0;
	trap->SetConfigstring(CS_VOTE_TIME, "");
}

/*
==================
PrintTeam
==================
*/
static void PrintTeam(const int team, const char* message)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		trap->SendServerCommand(i, message);
	}
}

/*
==================
SetLeader
==================
*/
void SetLeader(const int team, const int client)
{
	if (level.clients[client].pers.connected == CON_DISCONNECTED)
	{
		PrintTeam(team, va("print \"%s is not connected\n\"", level.clients[client].pers.netname));
		return;
	}
	if (level.clients[client].sess.sessionTeam != team)
	{
		PrintTeam(team, va("print \"%s is not on the team anymore\n\"", level.clients[client].pers.netname));
		return;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		if (level.clients[i].sess.teamLeader)
		{
			level.clients[i].sess.teamLeader = qfalse;
			client_userinfo_changed(i);
		}
	}
	level.clients[client].sess.teamLeader = qtrue;
	client_userinfo_changed(client);
	PrintTeam(team, va("print \"%s %s\n\"", level.clients[client].pers.netname,
		G_GetStringEdString("MD_MP_SVGAME", "NEWTEAMLEADER")));
}

/*
==================
CheckTeamLeader
==================
*/
void CheckTeamLeader(const int team)
{
	int i = 0;

	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)
			continue;
		if (level.clients[i].sess.teamLeader)
			break;
	}
	if (i >= level.maxclients)
	{
		for (i = 0; i < level.maxclients; i++)
		{
			if (level.clients[i].sess.sessionTeam != team)
				continue;
			if (!(g_entities[i].r.svFlags & SVF_BOT))
			{
				level.clients[i].sess.teamLeader = qtrue;
				break;
			}
		}
		if (i >= level.maxclients)
		{
			for (i = 0; i < level.maxclients; i++)
			{
				if (level.clients[i].sess.sessionTeam != team)
					continue;
				level.clients[i].sess.teamLeader = qtrue;
				break;
			}
		}
	}
}

/*
==================
CheckTeamVote
==================
*/
static void CheckTeamVote(const int team)
{
	int cs_offset = 0;

	if (team == TEAM_RED)
		cs_offset = 0;
	else if (team == TEAM_BLUE)
		cs_offset = 1;
	else
		return;

	if (level.teamVoteExecuteTime[cs_offset] && level.teamVoteExecuteTime[cs_offset] < level.time)
	{
		level.teamVoteExecuteTime[cs_offset] = 0;
		if (!Q_strncmp("leader", level.teamVoteString[cs_offset], 6))
		{
			//set the team leader
			SetLeader(team, atoi(level.teamVoteString[cs_offset] + 7));
		}
		else
		{
			trap->SendConsoleCommand(EXEC_APPEND, va("%s\n", level.teamVoteString[cs_offset]));
		}
	}

	if (!level.teamVoteTime[cs_offset])
	{
		return;
	}

	if (level.time - level.teamVoteTime[cs_offset] >= VOTE_TIME || level.teamVoteYes[cs_offset] + level.teamVoteNo[
		cs_offset] == 0)
	{
		trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "TEAMVOTEFAILED"),
			level.teamVoteStringClean[cs_offset]));
	}
	else
	{
		if (level.teamVoteYes[cs_offset] > level.numteamVotingClients[cs_offset] / 2)
		{
			// execute the command, then remove the vote
			trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "TEAMVOTEPASSED"),
				level.teamVoteStringClean[cs_offset]));
			level.voteExecuteTime = level.time + 3000;
		}

		// same behavior as a timeout
		else if (level.teamVoteNo[cs_offset] >= (level.numteamVotingClients[cs_offset] + 1) / 2)
			trap->SendServerCommand(-1, va("print \"%s (%s)\n\"", G_GetStringEdString("MD_MP_SVGAME", "TEAMVOTEFAILED"),
				level.teamVoteStringClean[cs_offset]));

		else // still waiting for a majority
			return;
	}
	level.teamVoteTime[cs_offset] = 0;
	trap->SetConfigstring(CS_TEAMVOTE_TIME + cs_offset, "");
}

/*
==================
CheckCvars
==================
*/
static void CheckCvars(void)
{
	static int lastMod = -1;

	if (g_password.modificationCount != lastMod)
	{
		char password[MAX_INFO_STRING] = { 0 };
		char* c = password;
		lastMod = g_password.modificationCount;

		strcpy(password, g_password.string);
		while (*c)
		{
			if (*c == '%')
			{
				*c = '.';
			}
			c++;
		}
		trap->Cvar_Set("g_password", password);

		if (*g_password.string && Q_stricmp(g_password.string, "none"))
		{
			trap->Cvar_Set("g_needpass", "1");
		}
		else
		{
			trap->Cvar_Set("g_needpass", "0");
		}
	}
}

//This checks for the end of a sound script being played on this entity
static void ICARUS_SoundCheck(gentity_t * ent)
{
	if (trap->ICARUS_TaskIDPending((sharedEntity_t*)ent, TID_CHAN_VOICE) && ent->IcarusSoundTime < level.time)
	{
		trap->ICARUS_TaskIDComplete((sharedEntity_t*)ent, TID_CHAN_VOICE);
	}
}
#endif

/*
=============
G_RunThink

Runs thinking code for this frame if necessary
=============
*/
void G_RunThink(gentity_t * ent)
{
#ifdef SP_GAME
	if (ent->nextthink <= 0 || ent->nextthink > level.time)
	{
#else
	const float thinktime = ent->nextthink;
	if (thinktime <= 0)
	{
		goto runicarus;
	}
	if (thinktime > level.time)
	{
#endif
		goto runicarus;
	}

	ent->nextthink = 0;
#ifdef SP_GAME
	if (ent->e_ThinkFunc == thinkF_NULL) // actually you don't need this since I check for it in the next function -slc
	{
		goto runicarus;
	}

	GEntity_ThinkFunc(ent);
#else
	if (!ent->think)
	{
		goto runicarus;
	}
	ent->think(ent);
#endif

runicarus:
	if (ent->inuse) // GEntity_ThinkFunc( ent ) can have freed up this ent if it was a type flier_child (stasis1 crash)
	{
#ifdef SP_GAME
		if (ent->NPC == nullptr)
		{
			if (ent->m_iIcarusID != IIcarusInterface::ICARUS_INVALID && !stop_icarus)
			{
				IIcarusInterface::GetIcarus()->Update(ent->m_iIcarusID);
			}
		}
#else
		SaveNPCGlobals();
		if (NPCS.NPCInfo == NULL && ent->NPC != NULL)
		{
			SetNPCGlobals(ent);
		}
		//total hack to let ICARUS know that dowaits on sound files have ended
		ICARUS_SoundCheck(ent);
		trap->ICARUS_MaintainTaskManager(ent->s.number);
		RestoreNPCGlobals();
#endif
	}
	}

#ifndef SP_GAME
int g_LastFrameTime = 0;
int g_TimeSinceLastFrame = 0;

qboolean gDoSlowMoDuel = qfalse;
int gSlowMoDuelTime = 0;

static void NAV_CheckCalcPaths(void)
{
	if (navCalcPathTime && navCalcPathTime < level.time)
	{
		//first time we've ever loaded this map...
		vmCvar_t mapname = { 0 };
		vmCvar_t ckSum = { 0 };

		trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);
		trap->Cvar_Register(&ckSum, "sv_mapChecksum", "", CVAR_ROM);

		//clear all the failed edges
		trap->Nav_ClearAllFailedEdges();

		//Calculate all paths
		NAV_CalculatePaths(mapname.string, ckSum.integer);

		trap->Nav_CalculatePaths(qfalse);

#ifndef FINAL_BUILD
		if (fatalErrors)
		{
			Com_Printf(S_COLOR_RED"Not saving .nav file due to fatal nav errors\n");
		}
		else
#endif
			if (trap->Nav_Save(mapname.string, ckSum.integer) == qfalse)
			{
				Com_Printf("Unable to save navigations data for map \"%s\" (checksum:%d)\n", mapname.string, ckSum.integer);
			}
		navCalcPathTime = 0;
	}
}
#endif

/*
-------------------------
G_Animate
-------------------------
*/

static void G_Animate(gentity_t * self)
{
	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		return;
	}
	if (self->s.frame == self->endFrame)
	{
		if (self->SHR_svFlags & SVF_ANIMATING)
		{
#ifdef SP_GAME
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
#else
				{
#endif
					if (self->loopAnim)
					{
						self->s.frame = self->startFrame;
					}
					else
					{
						self->SHR_svFlags &= ~SVF_ANIMATING;
					}

					//Finished sequence - FIXME: only do this once even on looping anims?
					SHR_TaskIDComplete(self, TID_ANIM_BOTH);
				}
			}
		return;
		}

	self->SHR_svFlags |= SVF_ANIMATING;

#ifdef SP_GAME
	// With ghoul2, we'll just set the desired start and end frame and let it do it's thing.
	if (self->ghoul2.size())
	{
		self->s.frame = self->endFrame;

		gi.G2API_SetBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone,
			self->startFrame, self->endFrame, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, cg.time, -1, -1);
		return;
	}
#endif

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

#ifdef SP_GAME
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

extern void NPC_SetAnim(gentity_t * ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend);
extern void G_MakeTeamVulnerable();
int killPlayerTimer = 0;

static void G_CheckEndLevelTimers(gentity_t * ent)
{
	if (killPlayerTimer && level.time > killPlayerTimer)
	{
		killPlayerTimer = 0;
		ent->health = 0;
		if (ent->client && ent->client->ps.stats[STAT_HEALTH] > 0)
		{
			G_PlayerGuiltDeath();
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

static void G_BodyDragUpdate(const gentity_t * ent, const gentity_t * dragger)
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

		ent->client->ps.velocity[0] = hand_vec[0];
		ent->client->ps.velocity[1] = hand_vec[1];
	}
}

//we want to see which way the pelvis is facing to get a relatively oriented base settling frame
//this is to avoid the arms stretching in opposite directions on the body trying to reach the base
//pose if the pelvis is flipped opposite of the base pose or something -rww
static int G_RagAnimForPositioning(gentity_t * ent)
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

static inline qboolean G_RagWantsHumanoidsOnly(CGhoul2Info * ghlInfo)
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

static qboolean G_RagGripped(const gentity_t * ent)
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
qboolean G_RagHeldUp(const gentity_t * ent)
{
	return ent && ent->client ? G_RagGripped(ent) : qfalse;
}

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

static ragSwing_t* G_RagSwingOf(const gentity_t * ent, const qboolean make)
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

static qboolean G_RagSwingBolt(gentity_t * ent, const char* bone, vec3_t ragAngles, vec3_t origin, vec3_t out)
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
static qboolean G_RagSwingWorld(const gentity_t * ent, const vec3_t from, vec3_t to, const float size, const vec3_t anchor)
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
static void G_RagGripSwingLoose(gentity_t * ent, const qboolean held)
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
static void G_RagGripSwingGoals(gentity_t * ent, const ragSwing_t * sw, const qboolean on)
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
static void G_RagGripSwing(gentity_t * ent, vec3_t ragAngles, vec3_t used_org)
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
qboolean G_RagGripSwingPlace(const gentity_t * ent, vec3_t place)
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
static void G_RagGripSwingHead(const gentity_t * ent, vec3_t head)
{
	const ragSwing_t* sw = G_RagSwingOf(ent, qfalse);
	if (sw && !sw->backTime && sw->lastTime)
	{
		VectorCopy(sw->head, head);
	}
}

// A force gripped corpse hangs by the head: the head (the ceyebrow effector) stays where it was when the ragdoll began,
// moving with the grip, and the rest of the body dangles. Released, the head is let go and it falls as a normal ragdoll.
static void G_RagGripHang(gentity_t * ent, vec3_t ragAngles)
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

// DH 2026-11-30: the ragdoll's collision points (effectors) that lie beyond this body's cuts - a limb that has been cut
// off is not drawn any more, but the body still lay on it. By the cut slot of each saber slice (the far side of the
// cut is gone) and by the classic dismemberment's locationDamage. Named to the solver with RP_DISABLE_EFFECTORS.
extern qboolean G_SaberSliceBoneModes(gentity_t * ent, int cut, const char* const* bones, int count, signed char* modes); // g_combat.cpp
int G_RagGoneEffectors(const gentity_t * ent)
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
static qboolean G_RagStepBonePos(gentity_t * ent, const char* bone, const vec3_t angles, const vec3_t origin, const vec3_t scale,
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
static void G_RagStepJointSpeed(gentity_t * ent, const float speed)
{
	for (const char* joint : s_ragStepJoints)
	{
		gi.G2API_RagPCJGradientSpeed(ent->ghoul2, joint, speed);
	}
}

static void G_RagStepLetGo(gentity_t * ent)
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

static void G_RagStepPush(gentity_t * ent, const vec3_t angles, const vec3_t origin)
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
#endif

void G_RagFallClear(void)
{
	memset(s_ragFall, 0, sizeof s_ragFall);
	memset(s_ragFallAnimWas, 0, sizeof s_ragFallAnimWas);
}

qboolean G_RagFalling(const gentity_t * ent)
{
#ifndef SP_GAME
	const ragFall_t* f = NULL;
#endif
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const ragFall_t& f = s_ragFall[ent->s.number];
	return f.start && f.start <= level.time && f.life == ent->freetime ? qtrue : qfalse;
#else
	f = &s_ragFall[ent->s.number];
	return f->start && f->start <= level.time && f->life == ent->freetime ? qtrue : qfalse;
#endif
}

#ifdef SP_GAME
// can he fall as a ragdoll (and lie at least 'least' ms)? He does from now on (pmove's knockdown holds him down)
static qboolean G_RagFallBegin(gentity_t * ent, const int least)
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
#else
// can he fall as a ragdoll (and lie at least 'least' ms)? He does from now on (pmove's knockdown holds him down). qfalse: he
// does not (a knockdown as before) - the player, a creature or vehicle (not of the humanoid skeleton), no knockdown.
static qboolean G_RagFallBegin(gentity_t * ent, const int least)
{
	ragFall_t* f = NULL;
	float speed = 0.0f;
	if (!ent || !ent->client || !ent->NPC || ent->health <= 0 || ent->s.number < MAX_CLIENTS
		|| ent->s.NPC_class == CLASS_VEHICLE
		|| !BG_AnimSetIsHumanoid(ent->localAnimIndex) || ent->client->ps.eFlags & (EF_RAG | EF_DEAD)
		|| !PM_InKnockDown(&ent->client->ps))
	{
		return qfalse;
	}
	f = &s_ragFall[ent->s.number];
	memset(f, 0, sizeof * f);
	f->start = level.time;
	f->least = least;
	f->life = ent->freetime;
	speed = sqrtf(ent->client->ps.velocity[0] * ent->client->ps.velocity[0]
		+ ent->client->ps.velocity[1] * ent->client->ps.velocity[1]);
	f->fallYaw = speed > 1.0f ? vectoyaw(ent->client->ps.velocity) : AngleNormalize360(ent->client->ps.viewangles[YAW] + 180.0f);
	VectorCopy(ent->client->ps.origin, f->from);
	ent->client->ps.eFlags |= EF_RAG;
	G_JoltRagNow(ent); // (g_joltRag: his body is a ragdoll of the server's physics - else the clients' ragdoll, as before)
	return qtrue;
}
#endif

// a heavy thing knocked him down (G_Knockdown has put him down): his body falls as a ragdoll. qfalse: it does not (a
// knockdown as before) - the player, a creature without a ragdoll, no knockdown.
qboolean G_RagFallStart(gentity_t * ent)
{
#ifdef SP_GAME
	static cvar_t* rag_fall = nullptr;
	if (!rag_fall)
	{
		rag_fall = gi.cvar("g_thingRagFall", "1", CVAR_ARCHIVE);
	}
	return rag_fall->integer ? G_RagFallBegin(ent, RAGFALL_LEAST_MS) : qfalse;
#else
	return g_thingRagFall.integer ? G_RagFallBegin(ent, RAGFALL_LEAST_MS) : qfalse;
#endif
}

#ifdef SP_GAME
// any knockdown that begins (the legs' animation one now, not as the frame before - G_RagFallGetUp's own, put in its last
// frame, has nothing left): he falls as a ragdoll of the physics, and lies at least as long as the knockdown would have
// kept him down (pmove gets one up when G_MinGetUpTime is left). Not one a script or a cinematic puts down.
static void G_RagFallKnocked(gentity_t * ent, const int anim_was)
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

extern void G_JoltRagRise(gentity_t * ent, const float* from, qboolean forget);

// the ragdoll ends: the animations lead his bones again (and one of the physics stood up where it lay - g_ragphys.cpp).
// 'forget': a living ragdoll nobody leads (a loaded game)
static void G_RagFallEndRag(gentity_t * ent, const qboolean forget = qfalse)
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
static void G_RagFallFront(gentity_t * ent, const vec3_t angles, const vec3_t origin, const vec3_t scale, const vec3_t pelvis,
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

static void G_RagFallGetUp(gentity_t * ent)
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
				VectorCopy(tr.endpos, ent->SHR_currentOrigin);
				VectorCopy(tr.endpos, ent->s.pos.trBase);
				SHR_LinkEntity(ent);
			}
		}
	}
}

extern qboolean G_ThingsPinning(const gentity_t * who);
extern qboolean G_ThingsShoveFrom(const gentity_t * who, const vec3_t at, const vec3_t mins, const vec3_t maxs);
extern qboolean G_JoltRagStandAt(const gentity_t * ent, const float* from, vec3_t place, vec3_t mins, vec3_t maxs);

// every frame, before he thinks: hold him down while he is a ragdoll, and get him up when it has come to rest
void G_RagFallFrame(gentity_t * ent)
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
extern qboolean G_JoltRagWanted(gentity_t * ent);
extern qboolean G_JoltRag(gentity_t * ent, const vec3_t angles, const vec3_t origin);

qboolean G_RagDoll(gentity_t * ent, vec3_t forcedAngles)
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

static void G_LatchAnimationStyle(void)
{
	gi.cvar_set(MD_ANIMSTYLE_ACTIVE_CVAR, va("%i", G_WantedAnimationStyle()));
}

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

// Hold a dead body in the last frame of its death animation (so it does not fall down again).
static void G_FreezeOnLastFrame(gentity_t * ent, const int anim)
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
Animationstyles_t G_PlayerAnimationStyleFor(const gentity_t * ent)
{
	if (!ent || !ent->client)
	{
		return CS_DEFAULT;
	}
	if (G_AnimSetFourArms(ent->client->clientInfo.animFileIndex))
	{// (2026-12-26) Grievous on his own skeleton: two arms or the four he has out, his set has no other style's clips
		return ent->client->animationstyle == CS_GRIEVOUS4 ? CS_GRIEVOUS4 : CS_GRIEVOUS;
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
#endif

// With the Master style the player picks which character's animations they use ("Select Animation Style"
// in the setup menus, or the "animationstyle" console command, which also sets g_PlayerAnimationStyle);
// "default" = his own model's style (G_PlayerAnimationStyleFor).
// Given to the player once they are in the map, and again every time the choice changes.
static void G_ApplyPlayerAnimationStyle(void)
{
	static int applied_modification = -1;

#ifdef SP_GAME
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
	player_ent->client->animationstyle = style == CS_DEFAULT || G_AnimSetFourArms(player_ent->client->clientInfo.animFileIndex)
		? G_PlayerAnimationStyleFor(player_ent) : static_cast<Animationstyles_t>(style);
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
#else
	if (applied_modification == g_PlayerAnimationStyle.modificationCount)
	{
		return;
	}
	applied_modification = g_PlayerAnimationStyle.modificationCount;
	if (!g_mdAnimStyleActive)
	{
		return;
	}

	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player_ent = &g_entities[i];
		if (!player_ent->inuse || !player_ent->client || player_ent->r.svFlags & SVF_BOT || player_ent->client->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		G_SetClientAnimStyle(player_ent);
	}
}
#endif

static qboolean G_CorpseThingAhead(const gentity_t * thing, const vec3_t mins, const vec3_t maxs, const gentity_t * corpse,
	vec3_t move)
{
#ifdef SP_GAME
	vec3_t vel = {};
#else
	vec3_t to_body = { 0 }, vel = { 0 };
	int i = 0;
#endif
	if (thing->client || thing->s.eType == ET_ITEM || !G_ThingVelocity(thing, vel))
	{
		return qfalse;
	}
	VectorSet(move, vel[0], vel[1], 0.0f);
#ifdef SP_GAME
	vec3_t to_body = {};
#endif
	for (int i = 0; i < 2; i++)
	{
		to_body[i] = (corpse->SHR_absmin[i] + corpse->SHR_absmax[i] - thing->SHR_absmin[i] - thing->SHR_absmax[i]) * 0.5f;
	}
	if (DotProduct(move, to_body) <= 0.0f)
	{
		return qfalse; // (going away from it)
	}
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		// its box now and where it will be, together
		const float ahead = vel[i] * CORPSE_THING_AHEAD;
		const float low = thing->SHR_absmin[i] + (ahead < 0.0f ? ahead : 0.0f);
		const float high = thing->SHR_absmax[i] + (ahead > 0.0f ? ahead : 0.0f);
		if (low > maxs[i] || high < mins[i])
		{
			return qfalse;
		}
	}
	return qtrue;
	}

#ifdef SP_GAME
static void G_CorpseTouchPush(gentity_t * corpse)
{
	static gentity_t* touch[MAX_GENTITIES]; // static: too big for the stack
	vec3_t mins = {}, maxs = {}, look_mins = {}, look_maxs = {};

	if (!corpse->client || corpse->health > 0 && !G_RagFalling(corpse) || s_corpseTouchTime[corpse->s.number] > level.time
		|| corpse->client->NPC_class == CLASS_VEHICLE || G_RagDollDisallowedClass(corpse->client->NPC_class)
		|| G_JoltRagged(corpse))
	{
		return; // (a ragdoll of the physics world: the living push its limbs there, a crate meets it - g_ragphys.cpp)
	}
	VectorSet(mins, corpse->SHR_absmin[0] - 8, corpse->SHR_absmin[1] - 8, corpse->SHR_absmin[2]);
	VectorSet(maxs, corpse->SHR_absmax[0] + 8, corpse->SHR_absmax[1] + 8, corpse->SHR_absmax[2] + 8);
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
			if (other->SHR_absmin[0] > maxs[0] || other->SHR_absmin[1] > maxs[1] || other->SHR_absmin[2] > maxs[2]
				|| other->SHR_absmax[0] < mins[0] || other->SHR_absmax[1] < mins[1] || other->SHR_absmax[2] < mins[2])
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

extern void G_SetSJEModeScope(const gentity_t * ent);

extern void G_RancorPitThink();
extern void G_FighterRoute_Frame();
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
#else
//so shared code can get the local time depending on the side it's executed on
int BG_GetTime(void)
{
	return level.time;
}

/*
================
G_RunFrame

Advances the non-player objects in the world
================
*/
void ClearNPCGlobals(void);
void AI_UpdateGroups(void);
void SiegeCheckTimers(void);
extern void wp_saber_start_missile_block_check(gentity_t * self, const usercmd_t * ucmd);
qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs);
extern void UpdatePlayerCameraPos(void);
extern void G_MissionSoloThink(void); // (Missions: a solo player watches the cutscenes, g_ICARUScb.c)
extern void G_MissionHoldSkipThink(void); // (Missions: a scene without a camera is skipped, g_ICARUScb.c)
extern void G_MissionJoinMenuThink(void); // (Missions: a SOLO game's join menu after the intro, g_ICARUScb.c)
extern void G_MissionSkipThink(void); // (Missions: a skip script's movers go through the players, g_ICARUScb.c)
extern void G_MissionMaintainScripts(const gentity_t * ent); // (Missions: a player's scripts, which may be a skip's)
extern void G_MissionStandInsThink(void);
int g_siegeRespawnCheck = 0;
int g_ffaRespawnTimerCheck = 0;
void SetMoverState(gentity_t * ent, moverState_t moverState, int time);
extern void G_Roff(gentity_t * ent);
extern void TieFighterThink(gentity_t * self);

#define CLOAK_DEFUEL_RATE		150 //approx. 20 seconds of idle use from a fully charged fuel amt
#define CLOAK_REFUEL_RATE		100 //seems fair

#define JETPACK_DEFUEL_RATE		(bg_spMoves ? 249 : 500) //approx. 50 seconds of idle use from a fully charged fuel amt (SP, on its 50 ms frames: 25)
#define JETPACK_REFUEL_RATE		150 //seems fair
#define JETPACK_RECHARGE_RATE	(bg_spMoves ? 49 : JETPACK_REFUEL_RATE) // SP: a point every 50 ms, a full tank in about 5 seconds

#define SPRINT_DEFUEL_RATE		150
#define ENHANCED_REFUEL_RATE	75 //seems fair

void G_RancorPitThink(void);

// (Bug 72, DH 2026-12-01; as SP) Sprint costs stamina only while the figure really gets on: its way since the last
// look, as a speed, is over 5 units a second. Standing with a sprint flag set - pressed against a wall - costs nothing.
static qboolean G_SprintReallyMoves(const gentity_t * ent)
{
	static vec3_t last_org[MAX_GENTITIES];
	static int last_time[MAX_GENTITIES];
	const int num = ent->s.number;
	qboolean moves = qtrue;

	if (num < 0 || num >= MAX_GENTITIES)
	{
		return qtrue;
	}
	if (last_time[num] && level.time > last_time[num] && level.time - last_time[num] <= 1000)
	{
		const float way = Distance(ent->client->ps.origin, last_org[num]);
		moves = way * 1000.0f / (float)(level.time - last_time[num]) > 5.0f ? qtrue : qfalse;
	}
	VectorCopy(ent->client->ps.origin, last_org[num]);
	last_time[num] = level.time;
	return moves;
}

extern void WP_RagHeldExpire(void);
extern void G_FighterRoute_Frame(void);
extern void Pilot_Update(void);

extern void G_MissionStateThink(void);

void G_RunFrame(const int level_time)
{
	int i = 0;
	gentity_t* ent = NULL;

	if (inGameCinematic)
	{
		//don't update the game world if an ROQ files is running.
		// (2026-12-20) But its clock goes on, as the server's does: left standing, it jumped by the video's length in
		// the first frame after it - 81 s for the text crawl of kejim_post and yavin1. The player's first command after
		// the video was cut back to that old time (ClientThink_real: no more than 200 ms ahead of level.time), and one
		// frame later that looked like 81 s without a command from him: over g_timeouttospec's 70 s, so he was killed
		// and made a spectator (G_CheckClientTimeouts). The cockpit cutscene then stood still at the first thing its
		// script does on the player, and once skipped he had no model. That frame also ran the crates' physics, the
		// blocked movers and the camera with a step of 81 s.
		level.previousTime = level.time;
		level.time = level_time;
		g_LastFrameTime = level.time;
		return;
	}

	G_CheckAnimationStyle();
	G_ApplyPlayerAnimationStyle();
	if (G_IsMission())
	{
		G_MissionSoloThink(); // (after md_soloGame is counted, before any script runs)
		G_MissionJoinMenuThink(); // (SOLO: the join menu once the intro is over, and what was picked in it)
		G_MissionHoldSkipThink(); // (a scripted event that locks the players, a skip script without a camera)
		G_MissionSkipThink(); // (a skip script's movers solid again once they stand and nobody is inside them)
	}

	if (level.gametype == GT_SIEGE &&
		g_siegeRespawn.integer &&
		g_siegeRespawnCheck < level.time)
	{
		//check for a respawn wave
		for (i = 0; i < MAX_CLIENTS; i++)
		{
			gentity_t* clEnt = &g_entities[i];

			if (clEnt->inuse && clEnt->client &&
				clEnt->client->tempSpectate >= level.time &&
				clEnt->client->sess.sessionTeam != TEAM_SPECTATOR)
			{
				ClientRespawn(clEnt);
				clEnt->client->tempSpectate = 0;
			}
		}

		g_siegeRespawnCheck = level.time + g_siegeRespawn.integer * 1000;
	}

	if ((level.gametype == GT_FFA
		|| level.gametype == GT_TEAM
		|| level.gametype == GT_CTF) &&
		g_ffaRespawnTimer.integer &&
		g_ffaRespawnTimerCheck < level.time)
	{
		while (i < MAX_CLIENTS)
		{
			gentity_t* clEnt = &g_entities[i];

			if (clEnt->inuse && clEnt->client &&
				clEnt->client->tempSpectate > level.time &&
				clEnt->client->sess.sessionTeam != TEAM_SPECTATOR)
			{
				ClientRespawn(clEnt);

				clEnt->client->tempSpectate = 0;
			}
			i++;
		}
		g_ffaRespawnTimerCheck = level.time + Q_irand(5000, 15000);
	}

	G_RunMatrixEffect(); // (2026-12-16) SP's slow motion (g_combat.c)
	G_RunForceWorldScale(); // ... and what Force speed and rage do to the world

	if (gDoSlowMoDuel)
	{
		if (level.restarted)
		{
			char buf[128] = { 0 };

			trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);

			const float tFVal = atof(buf);

			trap->Cvar_Set("timescale", "1");
			if (tFVal == 1.0f)
			{
				gDoSlowMoDuel = qfalse;
			}
		}
		else
		{
			const float timeDif = level.time - gSlowMoDuelTime;
			//difference in time between when the slow motion was initiated and now

			if (timeDif < 150)
			{
				trap->Cvar_Set("timescale", "0.1f");
			}
			else if (timeDif < 1150)
			{
				float useDif = timeDif / 1000; //scale from 0.1 up to 1
				if (useDif < 0.1f)
				{
					useDif = 0.1f;
				}
				if (useDif > 1.0f)
				{
					useDif = 1.0f;
				}
				trap->Cvar_Set("timescale", va("%f", useDif));
			}
			else
			{
				char buf[128] = { 0 };

				trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);

				const float tFVal = atof(buf);

				trap->Cvar_Set("timescale", "1");
				if (timeDif > 1500 && tFVal == 1.0f)
				{
					gDoSlowMoDuel = qfalse;
				}
			}
		}
	}

	// if we are waiting for the level to restart, do nothing
	if (level.restarted)
	{
		return;
	}
#endif

	level.framenum++;
	level.previousTime = level.time;
	level.time = level_time;
	G_Pazaak_RunFrame(); // a Pazaak match starts once the player sits
#ifdef SP_GAME
	g_entities[0].nearAllies = ENTITYNUM_NONE;

	if (g_animRestartCount)
	{
		G_RestartAnimsAfterLoad(); // after a loaded save changed characters' animation sets
	}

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
#else
	WP_RagHeldExpire(); // a body no longer held by Force Grip / Grasp: its clients' ragdoll lets go (w_force.c)
	G_FighterRoute_Frame(); // AI pilots for the empty ships, ship_wp_show (ai_fighter.c)
	Pilot_Update(); // free swoops for the swoop pilots, fly-by sounds (AI_Vehicle.c)

	if (level.gametype == GT_SINGLE_PLAYER) // (DH 2026-11-02: also at g_allowNPC 0, the needed NPCs walk)
	{
		NAV_CheckCalcPaths();
	}
#endif
	AI_UpdateGroups();
	G_CivilianThink(); // wandering civilians (2026-11-16, NPC_spawn)
#ifdef SP_GAME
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
#else
	if (level.gametype == GT_SINGLE_PLAYER) // (DH 2026-11-02: also at g_allowNPC 0, the needed NPCs walk)
	{
		// Missions: blocked edges are checked again always, not only at d_altRoutes (DH 2026-12-10). An edge through a
		// door locked at map load (CheckBlockedEdges) or one a door / breakable / usable blocked (NAV_TestBestNode) kept
		// Q3_INFINITE for good otherwise - kejim_post: Jan never got to control_booth1 through tripmines_door2 (nodes 3-5)
		// even with that door standing open. CheckFailedEdge frees such an edge once nothing blocks it or the door in the
		// way is one an NPC may open (G_EntIsUnlockedDoor) - a door behind a player-only switch stays blocked until the
		// switch unlocks it.
		trap->Nav_CheckAllFailedEdges();
		trap->Nav_ClearCheckedNodes();

		//remember last waypoint, clear current one
		for (i = 0; i < level.num_entities; i++)
		{
			ent = &g_entities[i];

			if (!ent->inuse)
				continue;

			if (ent->waypoint != WAYPOINT_NONE
				&& ent->noWaypointTime < level.time)
			{
				ent->lastWaypoint = ent->waypoint;
				ent->waypoint = WAYPOINT_NONE;
			}
			if (d_altRoutes.integer)
			{
				trap->Nav_CheckFailedNodes((sharedEntity_t*)ent);
			}
		}

		//Look to clear out old events
		ClearPlayerAlertEvents();
	}

	g_TimeSinceLastFrame = level.time - g_LastFrameTime;

	// get any cvar changes
	G_UpdateCvars();

	G_RancorPitThink(); // the rancor on mp/duel7, the wampa on mp/ctf2 + mp/duel9 (NPC_spawn.c)
	Rail_Update(); // t1_rail's passing buildings and supports (g_rail.c)

	//
	// go through all allocated objects
	//
	ent = &g_entities[0];
	for (i = 0; i < level.num_entities; i++, ent++)
	{
		if (!ent->inuse)
		{
			continue;
		}
#endif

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
#ifdef SP_GAME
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
#else
				if (ent->s.eFlags & EF_SOUNDTRACKER)
				{
					// previously: only cleared event fields and left entity in-use -> leak
					ent->s.event = 0;
					ent->s.eventParm = 0;
					ent->s.eType = 0;
					ent->eventTime = 0;

					// FIX: free the sound-tracker temp entity so it doesn't accumulate
					G_FreeEntity(ent);
					continue;
				}
				else
				{
					G_FreeEntity(ent);
					continue;
				}
	}
			else if (ent->unlinkAfterEvent)
			{
				// items that will respawn will hide themselves after their pickup event
				ent->unlinkAfterEvent = qfalse;
				trap->UnlinkEntity((sharedEntity_t*)ent);
			}
	}

		// temporary entities don't think
		if (ent->freeAfterEvent)
		{
			continue;
		}

		G_Roff(ent);
#endif

		if (!ent->client)
		{
			//handle map entity animations
			if (!(ent->SHR_svFlags & SVF_SELF_ANIMATING))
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

#ifdef SP_GAME
		G_CheckSpecialPersistentEvents(ent);

		{
			// a thing that is held, thrown or stacked moves by its own rules (g_things.cpp, DH 2026-12-08)
#else
		if (!ent->r.linked && ent->neverFree)
		{
			continue;
		}

		G_CheckSpecialPersistentEvents(ent);

		if (ent->client && ent->health > 0)
		{// one knocked down as a ragdoll: held down, and got up when it lies still (DH 2026-12-11)
			G_RagFallFrame(ent);
		}
		if (ent->corpsePushUntil || G_RagFalling(ent))
		{// ragdoll: walking into the body pushes it (any time, Jace 2026-11-04) - and the knocked down's
			G_CorpseTouchPush(ent);
		}
#endif
		if (G_ThingRun(ent))
		{
			continue;
		}
#ifdef SP_GAME
		}
#endif
	if (ent->s.eType == ET_MISSILE)
	{
		G_RunMissile(ent);
		continue;
	}
#ifdef SP_GAME
	if (ent->s.eType == ET_ITEM)
	{
#else
	if (ent->s.eType == ET_ITEM || ent->physicsObject)
	{
#endif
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

#ifdef SP_GAME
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
#else
	//fix for self-deactivating areaportals in Siege
	if (ent->s.eType == ET_MOVER && level.gametype == GT_SIEGE && level.intermissiontime)
	{
		if (!Q_stricmp("func_door", ent->classname) && ent->moverState != MOVER_POS1)
		{
			SetMoverState(ent, MOVER_POS1, level.time);
			if (ent->teammaster == ent || !ent->teammaster)
			{
				trap->AdjustAreaPortalState((sharedEntity_t*)ent, qfalse);
			}

			//stop the looping sound
			ent->s.loopSound = 0;
			ent->s.loopIsSoundset = qfalse;
		}
		continue;
	}

	if (ent->client && (ent->s.eType == ET_PLAYER || ent->s.eType == ET_NPC))
	{//  NPCs can hack/use too!!!
		if (ent->client->isHacking > MAX_CLIENTS)
		{ //hacking checks
			gentity_t* hacked = &g_entities[ent->client->isHacking];
			vec3_t angDif = { 0 };

			VectorSubtract(ent->client->ps.viewangles, ent->client->hackingAngles, angDif);

			//keep him in the "use" anim
			if (ent->client->ps.torsoAnim != BOTH_CONSOLE1)
			{
				G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else
			{
				ent->client->ps.torsoTimer = 500;
			}

			ent->client->ps.weaponTime = ent->client->ps.torsoTimer;

			if (!(ent->client->pers.cmd.buttons & BUTTON_USE) && (ent->s.eType == ET_PLAYER || ent->s.eType == ET_NPC))
			{ //have to keep holding use
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (!hacked->inuse)
			{ //shouldn't happen, but safety first
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (!G_PointInBounds(ent->client->ps.origin, hacked->r.absmin, hacked->r.absmax))
			{ //they stepped outside the thing they're hacking, so reset hacking time
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (VectorLength(angDif) > 10.0f && (ent->s.eType == ET_PLAYER || ent->s.eType == ET_NPC))
			{ //must remain facing generally the same angle as when we start (But only for players)
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
		}
	}

	if (i < MAX_CLIENTS)
	{
		G_CheckClientTimeouts(ent);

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
					if (ent->health > 0 && ent->takedamage)
					{
						//if they're still alive..
						G_Damage(ent, spacetrigger, spacetrigger, NULL, ent->client->ps.origin, Q_irand(50, 70),
							DAMAGE_NO_ARMOR, MOD_SUICIDE);

						if (ent->health > 0)
						{
							//did that last one kill them?
							//play the choking sound
							G_EntitySound(ent, CHAN_VOICE, G_SoundIndex(va("*choke%d.wav", Q_irand(1, 3))));

							//make them grasp their throat
							G_SetAnim(ent, NULL, SETANIM_BOTH, ent->health > 70 ? BOTH_CHOKE4 : ent->health > 50 ? BOTH_CHOKE3
								: BOTH_CHOKE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
						}
					}

					ent->client->inSpaceSuffocation = level.time + Q_irand(100, 200);
				}
#endif
			}
		}

		if (ent->client->isHacking)
		{ //hacking checks
			gentity_t* hacked = &g_entities[ent->client->isHacking];
			vec3_t angDif = { 0 };

			VectorSubtract(ent->client->ps.viewangles, ent->client->hackingAngles, angDif);

			//keep him in the "use" anim
			if (ent->client->ps.torsoAnim != BOTH_CONSOLE1)
			{ //have to keep holding use
#ifndef SP_GAME
				G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
			}
			else
			{
				ent->client->ps.torsoTimer = 500;
			}
			ent->client->ps.weaponTime = ent->client->ps.torsoTimer;

			if (!(ent->client->pers.cmd.buttons & BUTTON_USE))
			{//have to keep holding use
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (!hacked || !hacked->inuse)
			{//shouldn't happen, but safety first
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (!G_PointInBounds(ent->client->ps.origin, hacked->r.absmin, hacked->r.absmax))
			{//they stepped outside the thing they're hacking, so reset hacking time
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
			}
			else if (VectorLength(angDif) > 10.0f)
			{//must remain facing generally the same angle as when we start
#endif
				ent->client->isHacking = 0;
				ent->client->ps.hackingTime = 0;
#ifdef SP_GAME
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
#else
					}
				}

		if ((ent->client->jetPackOn || ent->client->flamethrowerOn))
		{
			//using jetpack, drain fuel
			if (ent->client->jetPackDebReduce < level.time)
			{
				const qboolean thrusting = ent->client->pers.cmd.forwardmove || ent->client->pers.cmd.upmove
					|| ent->client->pers.cmd.rightmove;

				if (bg_spMoves && !(ent->r.svFlags & SVF_BOT))
				{
					// as SP: 4 with the flamethrower in flight, 2 for thrust, otherwise 1
					ent->client->ps.jetpackFuel -= !ent->client->jetPackOn ? 1
						: ent->client->flamethrowerOn ? 4 : thrusting ? 2 : 1;
				}
				else if (thrusting)
				{
					if (!(ent->r.svFlags & SVF_BOT))
					{
						//take more if they're thrusting
						ent->client->ps.jetpackFuel -= 4;
					}
				}
				else
				{
					if (!(ent->r.svFlags & SVF_BOT))
					{
						if (ent->client->ps.groundEntityNum == ENTITYNUM_NONE)
						{
							//in midair
							ent->client->ps.jetpackFuel--;
						}
						else
						{
							if (ent->client->flamethrowerOn)
							{
								ent->client->ps.jetpackFuel--;
							}
						}
					}
#endif
				}

				if (ent->client->ps.jetpackFuel <= 0)
				{
					//turn it off
					ent->client->ps.jetpackFuel = 0;
					Jetpack_Off(ent);
#ifdef SP_GAME
					if (JET_Flying(ent))
					{
						jet_fly_stop(ent);
					}
					Boba_StopFlameThrower(ent);
#endif
				}
				ent->client->jetPackDebReduce = level.time + JETPACK_DEFUEL_RATE;
			}
		}
		else if (ent->client->ps.jetpackFuel < 100 && ent->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//recharge jetpack
#ifdef SP_GAME
			if (ent->client->jetPackDebRecharge < level.time && !ent->client->flamethrowerOn && !ent->client->
				jetPackOn)
			{
				ent->client->ps.jetpackFuel++;
				ent->client->jetPackDebRecharge = level.time + JETPACK_RECHARGE_RATE;
			}
		}
			}

	G_FourArmSpinForce(ent); // (2026-12-26) General Grievous' held spin with four sabers
	if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING)
	{
		//using sprint fuel
		// (only while he really moves - lastMoveTime is kept by Pmove from the way he really got on. Standing with a
		// sprint flag left set, e.g. pressed against a wall, cost stamina all the time; Bug 72, DH 2026-12-01)
		if (ent->client->sprintDebReduce < level.time && level.time - ent->lastMoveTime <= 250)
		{
#else
			if (ent->client->jetPackDebRecharge < level.time && !ent->client->flamethrowerOn)
			{
				ent->client->ps.jetpackFuel++;
				ent->client->jetPackDebRecharge = level.time + JETPACK_RECHARGE_RATE;
			}
		}

		G_FourArmSpinForce(ent); // (2026-12-26) General Grievous' held spin with four sabers
		if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING || ent->client->ps.PlayerEffectFlags & 1 <<
			PEF_WEAPONSPRINTING)
		{
			//using jetpack, drain fuel
			// (sprint fuel: only while he really moves - G_SprintReallyMoves)
			if (ent->client->sprintDebReduce < level.time && G_SprintReallyMoves(ent))
			{
#endif
				ent->client->ps.sprintFuel--;

				if (ent->client->ps.sprintFuel <= 0)
				{
					//turn it off
					ent->client->ps.sprintFuel = 0;
				}
				ent->client->sprintDebReduce = level.time + SPRINT_DEFUEL_RATE;
			}
		}
#ifdef SP_GAME
		else if (ent->client->ps.sprintFuel < 100 &&
			!ent->client->IsSprinting &&
			!(ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING))
		{
			//recharge sprint
			if (ent->client->sprintkDebRecharge < level.time)
			{
#else
		else if (ent->client->ps.sprintFuel < 100 && !(ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING) && !(
			ent->client->ps.PlayerEffectFlags & 1 << PEF_WEAPONSPRINTING))
		{
			//recharge jetpack
			if (ent->client->sprintkDebRecharge < level.time && !ent->client->IsSprinting)
			{
#endif
				ent->client->ps.sprintFuel++;
				if (PM_RestAnim(ent->client->ps.legsAnim) || PM_CrouchAnim(ent->client->ps.legsAnim))
				{
					ent->client->sprintkDebRecharge = level.time + ENHANCED_REFUEL_RATE;
				}
				else
				{
#ifdef SP_GAME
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
		G_FourArmsThink(&g_entities[i]); // Grievous: two arms or four (g_grievous.c)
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
#else
					ent->client->sprintkDebRecharge = level.time + JETPACK_REFUEL_RATE;
		}
	}
			}

		if (ent->client->ps.powerups[PW_CLOAKED] && !ent->client->viewEntityGhostCloak) // (not the cloak of a body left standing while he steers an NPC, 2026-12-17)
		{
			//using cloak, drain battery
			if (ent->client->cloakDebReduce < level.time)
			{
				ent->client->ps.cloakFuel--;

				if (ent->client->ps.cloakFuel <= 0)
				{
					//turn it off
					ent->client->ps.cloakFuel = 0;
					jedi_decloak(ent);
				}
				ent->client->cloakDebReduce = level.time + CLOAK_DEFUEL_RATE;
			}
		}
		else if (ent->client->ps.powerups[PW_SPHERESHIELDED])
		{ //using cloak, drain battery
			if (ent->client->cloakDebReduce < level.time)
			{
				ent->client->ps.cloakFuel--;

				if (ent->client->ps.cloakFuel <= 0)
				{ //turn it off
					ent->client->ps.cloakFuel = 0;
					Sphereshield_Off(ent);
				}
				ent->client->cloakDebReduce = level.time + CLOAK_DEFUEL_RATE;
			}
		}
		else if (ent->client->ps.cloakFuel < 100)
		{
			//recharge cloak
			if (ent->client->cloakDebRecharge < level.time)
			{
				ent->client->ps.cloakFuel++;
				ent->client->cloakDebRecharge = level.time + CLOAK_REFUEL_RATE;
				ent->client->cloak_is_charging = qtrue;
			}
		}
		else if (ent->client->ps.cloakFuel >= 90)
		{
			ent->client->cloak_is_charging = qfalse;
		}

		if (level.gametype == GT_SIEGE &&
			ent->client->siegeClass != -1 &&
			bgSiegeClasses[ent->client->siegeClass].classflags & 1 << CFL_STATVIEWER)
		{
			//see if it's time to send this guy an update of extended info
			if (ent->client->siegeEDataSend < level.time)
			{
				G_SiegeClientExData(ent);
				ent->client->siegeEDataSend = level.time + 1000; //once every sec seems ok
			}
		}

		if (!level.intermissiontime && !(ent->client->ps.pm_flags & PMF_FOLLOW) && ent->client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			WP_ForcePowersUpdate(ent, &ent->client->pers.cmd);
			WP_SaberPositionUpdate(ent, &ent->client->pers.cmd);
			wp_saber_start_missile_block_check(ent, &ent->client->pers.cmd);

			if (ent->client->ps.fd.blockPoints < BLOCK_POINTS_MAX)
			{
				WP_BlockPointsUpdate(ent);
			}
		}

		if (level.gametype == GT_SINGLE_PLAYER) // (DH 2026-11-02: also at g_allowNPC 0, the needed NPCs walk)
		{
			//This was originally intended to only be done for client 0.
			//Make sure it doesn't slow things down too much with lots of clients in game.
			NAV_FindPlayerWaypoint(i);
		}
		//total hack to let ICARUS know that dowaits on sound files have ended
		ICARUS_SoundCheck(ent);

		G_MissionMaintainScripts(ent); // (ICARUS_MaintainTaskManager - Missions: is it a skip script's doing, g_ICARUScb.c)

		G_RunClient(ent);
		continue;
		}
	G_RunThink(ent);

	if (ent->inuse && ent->client && ent->s.eType == ET_NPC)
	{// (as SP: when he has thought and moved. A swing of his came a turn late)
		// turn off any expired powerups
		for (int j = 0; j < MAX_POWERUPS; j++)
		{
			if (ent->client->ps.powerups[j] < level.time)
			{
				ent->client->ps.powerups[j] = 0;
			}
		}

		WP_ForcePowersUpdate(ent, &ent->client->pers.cmd);
		WP_SaberPositionUpdate(ent, &ent->client->pers.cmd);

		// an NPC's block points come back as SP's: one every 2 seconds (it ran the player's 10 a second, 2026-12-14)
		WP_NPCBlockPointsRegen(ent);

		// acid rain damage (players get it in P_WorldEffects, NPCs all of it but this)
		G_WeatherDamageCheck(ent);
		G_NPCWorldEffects(ent); // (2026-12-14) as SP: an NPC drowns in deep water (it never did in MP)
	}

	if (level.gametype == GT_SINGLE_PLAYER) // (DH 2026-11-02: also at g_allowNPC 0, the needed NPCs walk)
	{
		ClearNPCGlobals();
	}
	}

SiegeCheckTimers();
UpdatePlayerScriptTarget();
UpdatePlayerCameraPos();
if (G_IsMission())
{
	G_MissionStandInsThink(); // (in co-op a stand-in for the player is there for its scripts only)
}

if (DMSData.valid)
{
	//if we're using DMS so we need to update the system.
	G_DynamicMusicUpdate();
}

trap->ROFF_UpdateEntities();

for (i = 0; i < level.num_entities; i++)
{
	if (g_entities[i].inuse && g_entities[i].client)
	{
		G_FourArmsThink(&g_entities[i]); // Grievous: two arms or four (g_grievous.c)
	}
}

// perform final fixups on the players
ent = &g_entities[0];
for (i = 0; i < level.maxclients; i++, ent++)
{
	if (ent->inuse)
	{
		ClientEndFrame(ent);
	}
}

// see if it is time to do a tournament restart
CheckTournament();

G_MissionSquadThink(); // Missions: the squad's queue (g_cmds.c)
G_MissionSpawnTargetsThink(); // Missions: start spot targets that waited for the map's NPCs (g_target.c)
{
	G_MissionStateThink(); // Missions: a checkpoint's state written / put back once more (g_missionstate.c)
}

// see if it is time to end the level
CheckExitRules();

CheckLMS();

// update to team status?
CheckTeamStatus();

// cancel vote if timed out
CheckVote();

// check team votes
CheckTeamVote(TEAM_RED);
CheckTeamVote(TEAM_BLUE);

// for tracking changes
CheckCvars();

// Adminmute mutes the voice chat too: tell the server who is muted (2026-12-25)
G_AdminVoiceMutes();

// SJE cg_clothFans: the map's pushers as wind for mesh cloth (CS_CLOTH_ZONES, when they change)
G_ClothWindZones();

//At the end of the frame, send out the ghoul2 kill queue, if there is one
G_SendG2KillQueue();

if (gQueueScoreMessage)
{
	if (gQueueScoreMessageTime < level.time)
	{
		SendScoreboardMessageToAllClients();

		gQueueScoreMessageTime = 0;
		gQueueScoreMessage = 0;
	}
}

g_LastFrameTime = level.time;
	}

	const char* G_GetStringEdString(char* refSection, char* refName)
	{
		//Well, it would've been lovely doing it the above way, but it would mean mixing
		//languages for the client depending on what the server is. So we'll mark this as
		//a stringed reference with @@@ and send the refname to the client, and when it goes
		//to print it will get scanned for the stringed reference indication and dealt with
		//properly.
		static char text[1024] = { 0 };
		Com_sprintf(text, sizeof text, "@@@%s", refName);
		return text;
	}

	static void G_SpawnRMGEntity(void)
	{
		if (G_ParseSpawnVars(qfalse))
			G_SpawnGEntityFromSpawnVars(qfalse);
	}

	static void _G_ROFF_NotetrackCallback(const int entID, const char* notetrack)
	{
		G_ROFF_NotetrackCallback(&g_entities[entID], notetrack);
	}

	static int G_ICARUS_PlaySound(void)
	{
		const T_G_ICARUS_PLAYSOUND* sharedMem = &gSharedBuffer.playSound;
		return Q3_PlaySound(sharedMem->taskID, sharedMem->entID, sharedMem->name, sharedMem->channel);
	}

	// The engine hands a script command's text over in the one shared buffer. What a command does can start another script
	// at once (the use script of a used entity, an NPC's anger script), and the first get() or set() of that script puts its
	// own text into the same buffer. So set, use, kill and remove work on a copy. (kejim_base: use( "dangerblocks" ) reached
	// the first of 90 floor blocks only - that block's script asked for a variable, and the name was gone for the other 89.
	// SP passes pointers and never had this.)
	static qboolean G_ICARUS_Set(void)
	{
		const T_G_ICARUS_SET command = gSharedBuffer.set;
		return Q3_Set(command.taskID, command.entID, command.type_name, command.data);
	}

	static void G_ICARUS_Lerp2Pos(void)
	{
		T_G_ICARUS_LERP2POS* sharedMem = &gSharedBuffer.lerp2Pos;
		Q3_Lerp2Pos(sharedMem->taskID, sharedMem->entID, sharedMem->origin,
			sharedMem->nullAngles ? NULL : sharedMem->angles, sharedMem->duration);
	}

	static void G_ICARUS_Lerp2Origin(void)
	{
		T_G_ICARUS_LERP2ORIGIN* sharedMem = &gSharedBuffer.lerp2Origin;
		Q3_Lerp2Origin(sharedMem->taskID, sharedMem->entID, sharedMem->origin, sharedMem->duration);
	}

	static void G_ICARUS_Lerp2Angles(void)
	{
		T_G_ICARUS_LERP2ANGLES* sharedMem = &gSharedBuffer.lerp2Angles;
		Q3_Lerp2Angles(sharedMem->taskID, sharedMem->entID, sharedMem->angles, sharedMem->duration);
	}

	static int G_ICARUS_GetTag(void)
	{
		T_G_ICARUS_GETTAG* sharedMem = &gSharedBuffer.getTag;
		return Q3_GetTag(sharedMem->entID, sharedMem->name, sharedMem->lookup, sharedMem->info);
	}

	static void G_ICARUS_Lerp2Start(void)
	{
		const T_G_ICARUS_LERP2START* sharedMem = &gSharedBuffer.lerp2Start;
		Q3_Lerp2Start(sharedMem->entID, sharedMem->taskID, sharedMem->duration);
	}

	static void G_ICARUS_Lerp2End(void)
	{
		const T_G_ICARUS_LERP2END* sharedMem = &gSharedBuffer.lerp2End;
		Q3_Lerp2End(sharedMem->entID, sharedMem->taskID, sharedMem->duration);
	}

	static void G_ICARUS_Use(void)
	{
		const T_G_ICARUS_USE command = gSharedBuffer.use; // (a copy, see G_ICARUS_Set)
		Q3_Use(command.entID, command.target);
	}

	static void G_ICARUS_Kill(void)
	{
		const T_G_ICARUS_KILL command = gSharedBuffer.kill; // (a copy, see G_ICARUS_Set)
		Q3_Kill(command.entID, command.name);
	}

	static void G_ICARUS_Remove(void)
	{
		const T_G_ICARUS_REMOVE command = gSharedBuffer.remove; // (a copy, see G_ICARUS_Set)
		Q3_Remove(command.entID, command.name);
	}

	static void G_ICARUS_Play(void)
	{
		const T_G_ICARUS_PLAY* sharedMem = &gSharedBuffer.play;
		Q3_Play(sharedMem->taskID, sharedMem->entID, sharedMem->type, sharedMem->name);
	}

	static int G_ICARUS_GetFloat(void)
	{
		T_G_ICARUS_GETFLOAT* sharedMem = &gSharedBuffer.getFloat;
		return Q3_GetFloat(sharedMem->entID, sharedMem->type, sharedMem->name, &sharedMem->value);
	}

	static int G_ICARUS_GetVector(void)
	{
		T_G_ICARUS_GETVECTOR* sharedMem = &gSharedBuffer.getVector;
		return Q3_GetVector(sharedMem->entID, sharedMem->type, sharedMem->name, sharedMem->value);
	}

	static int G_ICARUS_GetString(void)
	{
		T_G_ICARUS_GETSTRING* sharedMem = &gSharedBuffer.getString;
		char* crap = NULL; //I am sorry for this -rww
		char** morecrap = &crap; //and this
		const int r = Q3_GetString(sharedMem->entID, sharedMem->type, sharedMem->name, morecrap);

		if (crap)
			strcpy(sharedMem->value, crap);

		return r;
	}

	static void G_ICARUS_SoundIndex(void)
	{
		const T_G_ICARUS_SOUNDINDEX* sharedMem = &gSharedBuffer.soundIndex;
		G_SoundIndex(sharedMem->filename);
	}

	static int G_ICARUS_GetSetIDForString(void)
	{
		const T_G_ICARUS_GETSETIDFORSTRING* sharedMem = &gSharedBuffer.getSetIDForString;
		return GetIDForString(setTable, sharedMem->string);
	}

	static qboolean G_NAV_ClearPathToPoint(const int entID, vec3_t pmins, vec3_t pmaxs, vec3_t point, const int clipmask,
		const int okToHitEnt)
	{
		return NAV_ClearPathToPoint(&g_entities[entID], pmins, pmaxs, point, clipmask, okToHitEnt);
	}

	static qboolean G_NPC_ClearLOS2(const int entID, const vec3_t end)
	{
		return NPC_ClearLOS2(&g_entities[entID], end);
	}

	static qboolean G_NAV_CheckNodeFailedForEnt(const int entID, const int nodeNum)
	{
		return NAV_CheckNodeFailedForEnt(&g_entities[entID], nodeNum);
	}

	/*
	============
	GetModuleAPI
	============
	*/

	gameImport_t* trap = NULL;

	Q_EXPORT gameExport_t* QDECL GetModuleAPI(const int apiVersion, gameImport_t * import)
	{
		static gameExport_t ge = { 0 };

		assert(import);
		trap = import;
		Com_Printf = trap->Print;
		Com_Error = trap->Error;

		memset(&ge, 0, sizeof ge);

		if (apiVersion != GAME_API_VERSION)
		{
			trap->Print("Mismatched GAME_API_VERSION: expected %i, got %i\n", GAME_API_VERSION, apiVersion);
			return NULL;
		}

		ge.InitGame = G_InitGame;
		ge.ShutdownGame = G_ShutdownGame;
		ge.ClientConnect = ClientConnect;
		ge.ClientBegin = ClientBegin;
		ge.client_userinfo_changed = client_userinfo_changed;
		ge.ClientDisconnect = ClientDisconnect;
		ge.ClientCommand = ClientCommand;
		ge.ClientThink = ClientThink;
		ge.RunFrame = G_RunFrame;
		ge.ConsoleCommand = ConsoleCommand;
		ge.BotAIStartFrame = bot_ai_startframe;
		ge.ROFF_NotetrackCallback = _G_ROFF_NotetrackCallback;
		ge.SpawnRMGEntity = G_SpawnRMGEntity;
		ge.ICARUS_PlaySound = G_ICARUS_PlaySound;
		ge.ICARUS_Set = G_ICARUS_Set;
		ge.ICARUS_Lerp2Pos = G_ICARUS_Lerp2Pos;
		ge.ICARUS_Lerp2Origin = G_ICARUS_Lerp2Origin;
		ge.ICARUS_Lerp2Angles = G_ICARUS_Lerp2Angles;
		ge.ICARUS_GetTag = G_ICARUS_GetTag;
		ge.ICARUS_Lerp2Start = G_ICARUS_Lerp2Start;
		ge.ICARUS_Lerp2End = G_ICARUS_Lerp2End;
		ge.ICARUS_Use = G_ICARUS_Use;
		ge.ICARUS_Kill = G_ICARUS_Kill;
		ge.ICARUS_Remove = G_ICARUS_Remove;
		ge.ICARUS_Play = G_ICARUS_Play;
		ge.ICARUS_GetFloat = G_ICARUS_GetFloat;
		ge.ICARUS_GetVector = G_ICARUS_GetVector;
		ge.ICARUS_GetString = G_ICARUS_GetString;
		ge.ICARUS_SoundIndex = G_ICARUS_SoundIndex;
		ge.ICARUS_GetSetIDForString = G_ICARUS_GetSetIDForString;
		ge.NAV_ClearPathToPoint = G_NAV_ClearPathToPoint;
		ge.NPC_ClearLOS2 = G_NPC_ClearLOS2;
		ge.NAVNEW_ClearPathBetweenPoints = NAVNEW_ClearPathBetweenPoints;
		ge.NAV_CheckNodeFailedForEnt = G_NAV_CheckNodeFailedForEnt;
		ge.NAV_EntIsUnlockedDoor = G_EntIsUnlockedDoor;
		ge.NAV_EntIsDoor = G_EntIsDoor;
		ge.NAV_EntIsBreakable = G_EntIsBreakable;
		ge.NAV_EntIsRemovableUsable = G_EntIsRemovableUsable;
		ge.NAV_FindCombatPointWaypoints = CP_FindCombatPointWaypoints;
		ge.BG_GetItemIndexByTag = BG_GetItemIndexByTag;

		return &ge;
	}

	/*
	================
	vmMain

	This is the only way control passes into the module.
	This must be the very first function compiled into the .q3vm file
	================
	*/
	Q_EXPORT intptr_t vmMain(const int command, const intptr_t arg0, const intptr_t arg1, const intptr_t arg2,
		const intptr_t arg3, const intptr_t arg4,
		const intptr_t arg5, intptr_t arg6, intptr_t arg7, intptr_t arg8, intptr_t arg9,
		intptr_t arg10,
		intptr_t arg11)
	{
		switch (command)
		{
		case GAME_INIT:
			G_InitGame(arg0, arg1, arg2);
			return 0;

		case GAME_SHUTDOWN:
			G_ShutdownGame(arg0);
			return 0;

		case GAME_CLIENT_CONNECT:
			return (intptr_t)ClientConnect(arg0, arg1, arg2);

		case GAME_CLIENT_THINK:
			ClientThink(arg0, NULL);
			return 0;

		case GAME_CLIENT_USERINFO_CHANGED:
			client_userinfo_changed(arg0);
			return 0;

		case GAME_CLIENT_DISCONNECT:
			ClientDisconnect(arg0);
			return 0;

		case GAME_CLIENT_BEGIN:
			ClientBegin(arg0, qtrue);
			return 0;

		case GAME_CLIENT_COMMAND:
			ClientCommand(arg0);
			return 0;

		case GAME_RUN_FRAME:
			G_RunFrame(arg0);
			return 0;

		case GAME_CONSOLE_COMMAND:
			return ConsoleCommand();

		case BOTAI_startFrame:
			return bot_ai_startframe(arg0);

		case GAME_ROFF_NOTETRACK_CALLBACK:
			_G_ROFF_NotetrackCallback(arg0, (const char*)arg1);
			return 0;

		case GAME_SPAWN_RMG_ENTITY:
			G_SpawnRMGEntity();
			return 0;

		case GAME_ICARUS_PLAYSOUND:
			return G_ICARUS_PlaySound();

		case GAME_ICARUS_SET:
			return G_ICARUS_Set();

		case GAME_ICARUS_LERP2POS:
			G_ICARUS_Lerp2Pos();
			return 0;

		case GAME_ICARUS_LERP2ORIGIN:
			G_ICARUS_Lerp2Origin();
			return 0;

		case GAME_ICARUS_LERP2ANGLES:
			G_ICARUS_Lerp2Angles();
			return 0;

		case GAME_ICARUS_GETTAG:
			return G_ICARUS_GetTag();

		case GAME_ICARUS_LERP2START:
			G_ICARUS_Lerp2Start();
			return 0;

		case GAME_ICARUS_LERP2END:
			G_ICARUS_Lerp2End();
			return 0;

		case GAME_ICARUS_USE:
			G_ICARUS_Use();
			return 0;

		case GAME_ICARUS_KILL:
			G_ICARUS_Kill();
			return 0;

		case GAME_ICARUS_REMOVE:
			G_ICARUS_Remove();
			return 0;

		case GAME_ICARUS_PLAY:
			G_ICARUS_Play();
			return 0;

		case GAME_ICARUS_GETFLOAT:
			return G_ICARUS_GetFloat();

		case GAME_ICARUS_GETVECTOR:
			return G_ICARUS_GetVector();

		case GAME_ICARUS_GETSTRING:
			return G_ICARUS_GetString();

		case GAME_ICARUS_SOUNDINDEX:
			G_ICARUS_SoundIndex();
			return 0;

		case GAME_ICARUS_GETSETIDFORSTRING:
			return G_ICARUS_GetSetIDForString();

		case GAME_NAV_CLEARPATHTOPOINT:
			return G_NAV_ClearPathToPoint(arg0, (float*)arg1, (float*)arg2, (float*)arg3, arg4, arg5);

		case GAME_NAV_CLEARLOS:
			return G_NPC_ClearLOS2(arg0, (const float*)arg1);

		case GAME_NAV_CLEARPATHBETWEENPOINTS:
			return NAVNEW_ClearPathBetweenPoints((float*)arg0, (float*)arg1, (float*)arg2, (float*)arg3, arg4, arg5);

		case GAME_NAV_CHECKNODEFAILEDFORENT:
			return NAV_CheckNodeFailedForEnt(&g_entities[arg0], arg1);

		case GAME_NAV_ENTISUNLOCKEDDOOR:
			return G_EntIsUnlockedDoor(arg0);

		case GAME_NAV_ENTISDOOR:
			return G_EntIsDoor(arg0);

		case GAME_NAV_ENTISBREAKABLE:
			return G_EntIsBreakable(arg0);

		case GAME_NAV_ENTISREMOVABLEUSABLE:
			return G_EntIsRemovableUsable(arg0);

		case GAME_NAV_FINDCOMBATPOINTWAYPOINTS:
			CP_FindCombatPointWaypoints();
			return 0;

		case GAME_GETITEMINDEXBYTAG:
			return BG_GetItemIndexByTag(arg0, arg1);
		default:;
		}

		return -1;
	}

	//ported from SP
	void G_DynamicMusicUpdate(void)
	{
		int battle = 0;
		int entTeam = 0;
		vec3_t mins = { 0, 0, 0 }, maxs = { 0, 0, 0 };

		if (DMSData.dmDebounceTime >= 0 && DMSData.dmDebounceTime < level.time)
		{
			DMSData.dmDebounceTime = -1;
			DMSData.dmState = DM_AUTO;
			DMSData.olddmState = DM_AUTO;
		}

		if (DMSData.dmState == DM_DEATH)
		{
			if (DMSData.olddmState != DM_DEATH)
			{
				trap->SetConfigstring(CS_MUSIC, DMS_DEATH_MUSIC);
				DMSData.olddmState = DM_DEATH;
				DMSData.dmDebounceTime = level.time + DMS_DEATH_MUSIC_TIME;
			}
			return;
		}

		if (DMSData.dmState == DM_BOSS)
		{
			if (DMSData.olddmState != DM_BOSS)
			{
				trap->SetConfigstring(CS_MUSIC, DMSData.bossMusic.fileName);
				DMSData.olddmState = DM_BOSS;
			}
			return;
		}

		if (DMSData.dmState == DM_SILENCE)
		{
			if (DMSData.olddmState != DM_SILENCE)
			{
				trap->SetConfigstring(CS_MUSIC, "");
				DMSData.olddmState = DM_SILENCE;
			}
			return;
		}

		if (DMSData.dmBeatTime > level.time)
		{
			return;
		}

		DMSData.dmBeatTime = level.time + 1000;

		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			// FIX: move large array off the stack
			static int entity_list[MAX_GENTITIES];

			vec3_t center = { 0 };
			gentity_t* player = &g_entities[i];

			if (!player || !player->inuse
				|| player->client->pers.connected == CON_DISCONNECTED
				|| player->client->sess.sessionTeam == TEAM_SPECTATOR)
			{
				continue;
			}

			VectorCopy(player->SHR_currentOrigin, center);

			for (int x = 0; x < 3; x++)
			{
				const int radius = 2048;
				mins[x] = center[x] - radius;
				maxs[x] = center[x] + radius;
			}

			const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);

			for (int e = 0; e < num_listed_entities; e++)
			{
				const gentity_t* ent = &g_entities[entity_list[e]];

				if (!ent || !ent->inuse)
				{
					continue;
				}

				if (!ent->client || !ent->NPC)
				{
					if (ent->classname &&
						(!Q_stricmp("PAS", ent->classname) ||
							!Q_stricmp("misc_turret", ent->classname)))
					{
						entTeam = ent->teamnodmg;
					}
					else
					{
						continue;
					}
				}
				else
				{
					entTeam = ent->client->playerTeam;
				}

				if (entTeam == player->client->playerTeam)
				{
					continue;
				}

				if (entTeam == NPCTEAM_FREE &&
					(!ent->enemy || !ent->enemy->client ||
						ent->enemy->client->playerTeam != player->client->playerTeam))
				{
					continue;
				}

				if (!SHR_InPVS(player->SHR_currentOrigin, ent->SHR_currentOrigin))
				{
					continue;
				}

				if (ent->client && ent->s.weapon == WP_NONE)
				{
					continue;
				}

				if (ent->enemy == player &&
					((!ent->NPC || ent->NPC->confusionTime < level.time) ||
						(ent->client && ent->client->ps.weaponTime) ||
						(!ent->client && ent->attackDebounceTime > level.time)))
				{
					if (ent->health > 0)
					{
						if (ent->s.weapon == WP_SABER &&
							ent->client &&
							ent->client->ps.saberHolstered == 2 &&
							ent->enemy != player)
						{
							continue;
						}

						if (ent->NPC && ent->NPC->behaviorState == BS_CINEMATIC)
						{
							continue;
						}

						if (!ent->client &&
							ent->s.weapon == WP_TURRET &&
							ent->fly_sound_debounce_time &&
							ent->fly_sound_debounce_time - level.time < 10000)
						{
						}
						else if (ent->NPC && level.time < ent->NPC->shotTime)
						{
						}
						else
						{
							const int distSq = DistanceSquared(ent->SHR_currentOrigin, player->SHR_currentOrigin);

							if (distSq > 4194304)
							{
								continue;
							}

							if (distSq > 1048576)
							{
								const qboolean clearLOS =
									G_ClearLOS3(player, player->client->renderInfo.eyePoint, ent);

								if (clearLOS == qfalse)
								{
									continue;
								}
							}
						}

						battle++;
					}
				}
			}

			if (!battle)
			{
				const int alert = G_CheckAlertEvents(player, qtrue, qtrue, 1024, 1024, -1, qfalse, AEL_SUSPICIOUS);

				if (alert != -1)
				{
					if (G_CheckForDanger(player, alert))
					{
						battle = 1;
					}
				}
			}
		}

		if (battle)
		{
			SetDMSState(DM_ACTION);
		}
		else
		{
			SetDMSState(DM_EXPLORE);
		}

		if (DMSData.dmState != DMSData.olddmState)
		{
			TransitionBetweenState();
		}
	}

	// somebody walking or running into the body pushes it along (at most once per 100 ms) - and so does a crate that moves into
	// it (DH 2026-12-11, G_CorpseThingAhead)
	void G_CorpseTouchPush(gentity_t * corpse)
	{
		// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
		static int touch[MAX_GENTITIES];
		vec3_t mins = { 0 }, maxs = { 0 }, look_mins = { 0 }, look_maxs = { 0 }, cur = { 0 };
		int i = 0, num = 0;

		if (!G_CorpsePushable(corpse) && !G_RagFalling(corpse) || corpse->corpseTouchTime > level.time)
		{
			return;
		}
		VectorSet(mins, corpse->SHR_absmin[0] - 8, corpse->SHR_absmin[1] - 8, corpse->SHR_absmin[2]);
		VectorSet(maxs, corpse->SHR_absmax[0] + 8, corpse->SHR_absmax[1] + 8, corpse->SHR_absmax[2] + 8);
		// (a crate is looked for further out: G_CorpseThingAhead)
		VectorSet(look_mins, mins[0] - CORPSE_THING_LOOK, mins[1] - CORPSE_THING_LOOK, mins[2] - CORPSE_THING_LOOK);
		VectorSet(look_maxs, maxs[0] + CORPSE_THING_LOOK, maxs[1] + CORPSE_THING_LOOK, maxs[2]);
		if (corpse->client)
		{
			VectorCopy(corpse->client->ps.velocity, cur);
		}
		else if (corpse->s.pos.trType == TR_STATIONARY)
		{
			VectorClear(cur);
		}
		else
		{
			EvaluateTrajectoryDelta(&corpse->s.pos, level.time, cur);
		}
		num = trap->EntitiesInBox(look_mins, look_maxs, touch, MAX_GENTITIES);
		for (int i = 0; i < num; i++)
		{
			gentity_t* other = &g_entities[touch[i]];
			vec3_t move = { 0 }, push = { 0 };
			float speed = 0.0f, along = 0.6f; // (of his speed the body gets)

			if (other == corpse)
			{
				continue;
			}
			if (other->client && other->health > 0)
			{
				if (other->SHR_absmin[0] > maxs[0] || other->SHR_absmin[1] > maxs[1] || other->SHR_absmin[2] > maxs[2]
					|| other->SHR_absmax[0] < mins[0] || other->SHR_absmax[1] < mins[1] || other->SHR_absmax[2] < mins[2])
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
			speed = VectorLength(move);
			if (speed < 60.0f)
			{
				continue;
			}
			if ((cur[0] * move[0] + cur[1] * move[1]) / speed >= speed * along)
			{
				continue; // already going along with him
			}
			VectorScale(move, along, push);
			// a body on the floor slides over it, a bit, whoever pushes it - one who walks into it or a crate (DH 2026-12-11: "dass
			// die Leiche wirklich ein Stück mitrutscht"). Lifted off it, it was on the floor again in the same pmove, and a landing
			// stops it dead (PM_CrashLand): it did not move by a hair. (The body que copy is no client: it flies its arc.)
			push[2] = corpse->client && corpse->client->ps.groundEntityNum != ENTITYNUM_NONE ? 0.0f : 60.0f;
			if (corpse->client && G_RagFalling(corpse))
			{
				// one knocked down who lies as a ragdoll is pushed as a body (a crate that comes on does not go into him)
				VectorAdd(corpse->client->ps.velocity, push, corpse->client->ps.velocity);
				if (push[2] > 0.0f)
				{
					corpse->client->ps.groundEntityNum = ENTITYNUM_NONE;
				}
			}
			else
			{
				G_PushCorpse(corpse, push);
			}
			corpse->corpseTouchTime = level.time + 100;
			return;
		}
	}

	// any knockdown that begins (the legs' animation one now, not as the frame before - G_RagFallGetUp's own, put in its last
	// frame, has nothing left): he falls as a ragdoll of the server's physics, and lies at least as long as the knockdown would
	// have kept him down (pmove gets one up when G_MinGetUpTime is left). Not one a script puts down. (As single player.)
	void G_RagFallKnocked(gentity_t * ent, const int anim_was)
	{
		playerState_t* ps = &ent->client->ps;
		int least = 0;
		if (!g_ragKnockdown.integer || ent->health <= 0 || !ent->NPC || ent->s.number < MAX_CLIENTS || !PM_KnockDownAnim(ps->legsAnim)
			|| PM_KnockDownAnim(anim_was) || ps->legsTimer < RAGFALL_KNOCK_LEFT || ps->eFlags & (EF_RAG | EF_DEAD)
			|| trap->ICARUS_TaskIDPending((sharedEntity_t*)ent, TID_ANIM_LOWER) || trap->ICARUS_TaskIDPending((sharedEntity_t*)ent, TID_ANIM_BOTH)
			|| !G_JoltRagsOn())
		{
			return;
		}
		least = ps->legsTimer - G_MinGetUpTime(ps);
		least = least < RAGFALL_KNOCK_LEAST ? RAGFALL_KNOCK_LEAST : least > RAGFALL_LEAST_MS ? RAGFALL_LEAST_MS : least;
		G_RagFallBegin(ent, least);
	}

	// his ragdoll ends: he is turned the way he lies and put in the end of the knockdown that lies so - pmove gets him up. A
	// ragdoll of the server's (g_ragphys.c): as its parts lie (as single player) - face up or down by the way the front of
	// its body looks, his head the way it lies; he stands up over its hips (G_JoltRagRise), the knockdown's last frame drawn
	// so that its pelvis lies where the ragdoll's did, as far as his box goes that way
	void G_RagFallGetUp(gentity_t * ent)
	{
		ragFall_t* f = &s_ragFall[ent->s.number];
		qboolean face_up = f->restTime ? f->restFaceUp : qfalse;
		float yaw = f->restTime ? f->restYaw : f->fallYaw;
		int knock = 0;
		vec3_t angles = { 0 }, pelvis = { 0 }, chest = { 0 }, front = { 0 };
		const qboolean jolt = G_JoltRagLies(ent, pelvis, chest, front);
		if (jolt)
		{
			vec3_t head = { 0 };
			face_up = front[2] > 0.0f ? qtrue : qfalse;
			VectorSet(head, chest[0] - pelvis[0], chest[1] - pelvis[1], 0.0f);
			if (VectorNormalize(head) > 0.1f)
			{
				yaw = AngleNormalize360(vectoyaw(head) + (face_up ? 180.0f : 0.0f));
			}
			G_JoltRagRise(ent, f->start ? f->from : NULL);
		}
		knock = face_up ? BOTH_KNOCKDOWN1 : BOTH_KNOCKDOWN3;
		angles[YAW] = yaw;
		SetClientViewAngle(ent, angles);
		if (ent->NPC)
		{
			ent->NPC->desiredYaw = ent->NPC->lockedDesiredYaw = yaw;
		}
		G_SetAnim(ent, NULL, SETANIM_BOTH, knock, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		ent->client->ps.legsTimer = ent->client->ps.torsoTimer = 0;
		ent->client->ps.eFlags &= ~EF_RAG;
		if (jolt && ent->ghoul2 && ent->localAnimIndex >= 0 && ent->localAnimIndex < MAX_ANIM_FILES)
		{
			// the knockdown's last frame on the server's model: where is its pelvis in it?
			static const char* const root_bones[3] = { "model_root", "lower_lumbar", "Motion" };
			const animation_t* anim = &bgAllAnims[ent->localAnimIndex].anims[knock];
			const int last = anim->firstFrame + (anim->numFrames > 0 ? anim->numFrames - 1 : 0);
			const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "pelvis");
			mdxaBone_t m;
			vec3_t none = { 0 }, want = { 0 };
			int i = 0;
			for (i = 0; i < 3; i++)
			{
				trap->G2API_SetBoneAnim(ent->ghoul2, 0, root_bones[i], last, last + 1, BONE_ANIM_OVERRIDE_FREEZE, 1.0f, level.time,
					(float)last, 0);
			}
			memset(&m, 0, sizeof m);
			if (bolt >= 0 && trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, &m, angles, none, level.time, NULL, ent->modelScale))
			{
				trace_t tr;
				VectorSet(want, pelvis[0] - m.matrix[0][3], pelvis[1] - m.matrix[1][3], ent->client->ps.origin[2]);
				memset(&tr, 0, sizeof tr);
				trap->Trace(&tr, ent->client->ps.origin, ent->r.mins, ent->r.maxs, want, ent->s.number,
					ent->clipmask ? ent->clipmask : MASK_PLAYERSOLID, qfalse, 0, 0);
				if (!tr.startsolid && !tr.allsolid)
				{
					VectorCopy(tr.endpos, ent->client->ps.origin);
					VectorCopy(tr.endpos, ent->SHR_currentOrigin);
					VectorCopy(tr.endpos, ent->s.pos.trBase);
					SHR_LinkEntity(ent);
				}
			}
		}
		memset(f, 0, sizeof * f);
	}

	//Do the transitions between DMS action/explore DMS states
	static void TransitionBetweenState(void)
	{
		DynamicMusicSet_t* oldSongGroup = NULL;
		DynamicMusicSet_t* newSongGroup = NULL;

		if (DMSData.olddmState != DM_ACTION && DMSData.olddmState != DM_EXPLORE
			|| !DMSData.dmStartTime)
		{
			//not transitioning between action and explore, just start the music
			if (DMSData.dmState == DM_ACTION)
			{
				//want to switch to action
				trap->SetConfigstring(CS_MUSIC, DMSData.actionMusic.fileName);
			}
			else
			{
				//want to switch to explore
				trap->SetConfigstring(CS_MUSIC, DMSData.exploreMusic.fileName);
			}
			DMSData.olddmState = DMSData.dmState;
			DMSData.dmStartTime = level.time;
			return;
		}

		if (DMSData.dmState == DM_ACTION)
		{
			//transition is from explore's group
			oldSongGroup = &DMSData.exploreMusic;
			newSongGroup = &DMSData.actionMusic;
		}
		else
		{
			//transition from action
			oldSongGroup = &DMSData.actionMusic;
			newSongGroup = &DMSData.exploreMusic;
		}

		//find the closest transition point for this song state
		int songTime = level.time - DMSData.dmStartTime;
		if (oldSongGroup->fileLength > 0)
		{
			//convert the start time to be in relation to the file length
			//(guarded: with a 0 length this loop never ended and froze the game when the music changed state)
			while (songTime > oldSongGroup->fileLength)
			{
				songTime -= oldSongGroup->fileLength;
			}
		}

		//have the relative songTime, check to see if we're at one of the transition points
		for (int i = 0; i < oldSongGroup->numTransitions; i++)
		{
			for (int x = 0; x < oldSongGroup->Transitions[i].numExitPoints; x++)
			{
				const int TransitionTime = songTime - oldSongGroup->Transitions[i].exitPoints[x];
				if (TransitionTime == 0
					|| TransitionTime > 0 && TransitionTime < DMS_TRANSITIONFUDGEFACTOR)
				{
					//on the money or close enough
					trap->SetConfigstring(CS_MUSIC, va("%s %s",
						oldSongGroup->Transitions[i].fileName,
						newSongGroup->fileName));
					DMSData.olddmState = DMSData.dmState;
					DMSData.dmStartTime = level.time + oldSongGroup->Transitions[i].fileLength;
					return;
				}
			}
		}
	}
#endif