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

//NPC_stats.cpp
#include "b_local.h"
#include "b_public.h"
#include "anims.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "../cgame/cg_local.h"
#if !defined(RUFL_HSTRING_INC)
#include "../Rufl/hstring.h"
#endif
#include "../Ratl/string_vs.h"
#include "../Rufl/hstring.h"
#include "Ratl/vector_vs.h"
#include "g_local.h"
#include "bg_public.h"
#include <qcommon/q_platform.h>
#include <qcommon/q_math.h>
#include <qcommon/q_shared.h>
#include "teams.h"
#include "g_shared.h"
#include <qcommon/q_string.h>
#include "ai.h"
#include <qcommon/q_color.h>
#include <cstdlib>
#include <cassert>
#include <string.h>
#include "../qcommon/md_animsets.h"
#include "qcommon/md_animstyle_sets.h"
#include <map>
#include <string>

extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern void WP_RemoveSecondSaber(gentity_t* ent, int saberNum);
extern qboolean NPCsPrecached;
extern vec3_t playerMins;
extern vec3_t playerMaxs;
extern stringID_table_t WPTable[];
extern cvar_t* g_SerenityJediEngineMode;
extern cvar_t* g_SaberAttackSpeedMD;
extern cvar_t* g_RealisticBlockingMode;
extern cvar_t* com_outcast;
extern cvar_t* com_kotor;

extern cvar_t* g_allowAlignmentChange;

extern qboolean G_StandardHumanoid(const char* gla_name);

constexpr auto MAX_MODELS_PER_LEVEL = 120;

hstring modelsAlreadyDone[MAX_MODELS_PER_LEVEL];

extern cvar_t* g_ActivateAnimationStyle;
extern cvar_t* g_AnimationStyle;

stringID_table_t animEventTypeTable[] =
{
	ENUM2STRING(AEV_SOUND), //# animID AEV_SOUND framenum soundpath randomlow randomhi chancetoplay
	ENUM2STRING(AEV_FOOTSTEP), //# animID AEV_FOOTSTEP framenum footstepType
	ENUM2STRING(AEV_EFFECT), //# animID AEV_EFFECT framenum effectpath boltName
	ENUM2STRING(AEV_FIRE), //# animID AEV_FIRE framenum altfire chancetofire
	ENUM2STRING(AEV_MOVE), //# animID AEV_MOVE framenum forwardpush rightpush uppush
	ENUM2STRING(AEV_SOUNDCHAN), //# animID AEV_SOUNDCHAN framenum CHANNEL soundpath randomlow randomhi chancetoplay
	ENUM2STRING(AEV_SABER_SWING), //# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chancetoplay
	ENUM2STRING(AEV_SABER_SPIN), //# animID AEV_SABER_SPIN framenum CHANNEL chancetoplay
	//must be terminated
	{ nullptr, -1 }
};

stringID_table_t footstepTypeTable[] =
{
	ENUM2STRING(FOOTSTEP_R),
	ENUM2STRING(FOOTSTEP_L),
	ENUM2STRING(FOOTSTEP_HEAVY_R),
	ENUM2STRING(FOOTSTEP_HEAVY_L),
	//must be terminated
	{ nullptr, -1 }
};

stringID_table_t FPTable[] =
{
	ENUM2STRING(FP_HEAL),
	ENUM2STRING(FP_LEVITATION),
	ENUM2STRING(FP_SPEED),
	ENUM2STRING(FP_PUSH),
	ENUM2STRING(FP_PULL),
	ENUM2STRING(FP_TELEPATHY),
	ENUM2STRING(FP_GRIP),
	ENUM2STRING(FP_LIGHTNING),
	ENUM2STRING(FP_SABERTHROW),
	ENUM2STRING(FP_SABER_DEFENSE),
	ENUM2STRING(FP_SABER_OFFENSE),
	//new Jedi Academy powers
	ENUM2STRING(FP_RAGE),
	ENUM2STRING(FP_PROTECT),
	ENUM2STRING(FP_ABSORB),
	ENUM2STRING(FP_DRAIN),
	ENUM2STRING(FP_SEE),
	//new bonus powers
	ENUM2STRING(FP_DESTRUCTION),
	ENUM2STRING(FP_STASIS),
	ENUM2STRING(FP_GRASP),
	ENUM2STRING(FP_REPULSE),
	ENUM2STRING(FP_LIGHTNING_STRIKE),
	ENUM2STRING(FP_FEAR),
	ENUM2STRING(FP_DEADLYSIGHT),
	ENUM2STRING(FP_PROJECTION),
	ENUM2STRING(FP_BLAST),
	ENUM2STRING(FP_DARK_STASIS),
	{ "", -1 }
};

stringID_table_t TeamTable[] =
{
	{ "free", TEAM_FREE },
	// caution, some code checks a team_t via "if (!team_t_varname)" so I guess this should stay as entry 0, great or what? -slc
	ENUM2STRING(TEAM_FREE),
	// caution, some code checks a team_t via "if (!team_t_varname)" so I guess this should stay as entry 0, great or what? -slc
	{ "player", TEAM_PLAYER },
	ENUM2STRING(TEAM_PLAYER),
	{ "enemy", TEAM_ENEMY },
	ENUM2STRING(TEAM_ENEMY),
	{ "neutral", TEAM_NEUTRAL }, // most droids are team_neutral, there are some exceptions like Probe,Seeker,Interrogator
	ENUM2STRING(TEAM_NEUTRAL), // most droids are team_neutral, there are some exceptions like Probe,Seeker,Interrogator
	{ "solo", TEAM_SOLO },
	ENUM2STRING(TEAM_SOLO),
	{ "projection", TEAM_PROJECTION },
	ENUM2STRING(TEAM_PROJECTION),
	{ "", -1 }
};

stringID_table_t FactionTable[] =
{
	{ "solo", FACTION_SOLO },
	ENUM2STRING(FACTION_SOLO),
	{ "friendly", FACTION_LIGHT },
	ENUM2STRING(FACTION_LIGHT),
	{ "enemy", FACTION_DARK },
	ENUM2STRING(FACTION_DARK),
	{ "neutral", FACTION_NEUTRAL },
	ENUM2STRING(FACTION_NEUTRAL),
	{ "kotor", FACTION_KOTOR },
	ENUM2STRING(FACTION_KOTOR),
	{ "", -1 }
};

stringID_table_t AnimationstylesTable[] =
{
	{ "default",        CS_DEFAULT },
	ENUM2STRING(CS_DEFAULT),
	{ "anakin",         CS_ANAKIN },
	ENUM2STRING(CS_ANAKIN),
	{ "battle_droid",   CS_BATTLEDROID },
	ENUM2STRING(CS_BATTLEDROID),
		{ "ben_kenobi",     CS_BENKENOBI },
	ENUM2STRING(CS_BENKENOBI),
	{ "cal_kestis",     CS_CAL_KESTIS },
	ENUM2STRING(CS_CAL_KESTIS),
	{ "clone_trooper",  CS_CLONETROOPER },
	ENUM2STRING(CS_CLONETROOPER),
	{ "darkforces2",    CS_DARKFORCES2 },
	ENUM2STRING(CS_DARKFORCES2),
	{ "count_dooku",    CS_COUNT_DOOKU },
	ENUM2STRING(CS_COUNT_DOOKU),
	{ "galen_marek",    CS_GALEN_MAREK },
	ENUM2STRING(CS_GALEN_MAREK),
	{ "qui_gon_jinn",   CS_QUI_GON_JINN },
	ENUM2STRING(CS_QUI_GON_JINN),
	{ "grievous",       CS_GRIEVOUS },
	ENUM2STRING(CS_GRIEVOUS),
	{ "jango",          CS_JANGO },
	ENUM2STRING(CS_JANGO),
	{ "kotor",          CS_KOTOR },
	ENUM2STRING(CS_KOTOR),
	{ "luke_skywalker", CS_LUKE_SKYWALKER },
	ENUM2STRING(CS_LUKE_SKYWALKER),
	{ "mace_windu",     CS_MACE_WINDU },
	ENUM2STRING(CS_MACE_WINDU),
	{ "maul",           CS_MAUL },
	ENUM2STRING(CS_MAUL),
	{ "movie_duels",    CS_MOVIEDUELS },
	ENUM2STRING(CS_MOVIEDUELS),
	{ "obiwan",         CS_OBIWAN },
	ENUM2STRING(CS_OBIWAN),
	{ "obiwan_ep3",     CS_OBIWAN_EP3 },
	ENUM2STRING(CS_OBIWAN_EP3),
	{ "palpatine",      CS_PALPATINE },
	ENUM2STRING(CS_PALPATINE),
	{ "rebels",         CS_REBELS },
	ENUM2STRING(CS_REBELS),
	{ "kylo_ren",       CS_KYLO_REN },
	ENUM2STRING(CS_KYLO_REN),
	{ "rey",            CS_REY },
	ENUM2STRING(CS_REY),
	{ "vader",          CS_VADER },
	ENUM2STRING(CS_VADER),
	{ "yoda",           CS_YODA },
	ENUM2STRING(CS_YODA),
	{ "", -1 }
};

// this list was made using the model directories, this MUST be in the same order as the CLASS_ enum in teams.h
stringID_table_t ClassTable[] =
{
	ENUM2STRING(CLASS_NONE), // hopefully this will never be used by an npc), just covering all bases
	ENUM2STRING(CLASS_ATST), // technically droid...
	ENUM2STRING(CLASS_BARTENDER),
	ENUM2STRING(CLASS_BESPIN_COP),
	ENUM2STRING(CLASS_CLAW),
	ENUM2STRING(CLASS_COMMANDO),
	ENUM2STRING(CLASS_DESANN),
	ENUM2STRING(CLASS_FISH),
	ENUM2STRING(CLASS_FLIER2),
	ENUM2STRING(CLASS_GALAK),
	ENUM2STRING(CLASS_GLIDER),
	ENUM2STRING(CLASS_GONK), // droid
	ENUM2STRING(CLASS_GRAN),
	ENUM2STRING(CLASS_HOWLER),
	ENUM2STRING(CLASS_RANCOR),
	ENUM2STRING(CLASS_SAND_CREATURE),
	ENUM2STRING(CLASS_WAMPA),
	ENUM2STRING(CLASS_IMPERIAL),
	ENUM2STRING(CLASS_IMPWORKER),
	ENUM2STRING(CLASS_INTERROGATOR), // droid
	ENUM2STRING(CLASS_JAN),
	ENUM2STRING(CLASS_JEDI),
	ENUM2STRING(CLASS_KYLE),
	ENUM2STRING(CLASS_LANDO),
	ENUM2STRING(CLASS_LIZARD),
	ENUM2STRING(CLASS_LUKE),
	ENUM2STRING(CLASS_MARK1), // droid
	ENUM2STRING(CLASS_MARK2), // droid
	ENUM2STRING(CLASS_GALAKMECH), // droid
	ENUM2STRING(CLASS_MINEMONSTER),
	ENUM2STRING(CLASS_MONMOTHA),
	ENUM2STRING(CLASS_MORGANKATARN),
	ENUM2STRING(CLASS_MOUSE), // droid
	ENUM2STRING(CLASS_MURJJ),
	ENUM2STRING(CLASS_PRISONER),
	ENUM2STRING(CLASS_PROBE), // droid
	ENUM2STRING(CLASS_PROTOCOL), // droid
	ENUM2STRING(CLASS_R2D2), // droid
	ENUM2STRING(CLASS_R5D2), // droid
	ENUM2STRING(CLASS_REBEL),
	ENUM2STRING(CLASS_REBORN),
	ENUM2STRING(CLASS_REELO),
	ENUM2STRING(CLASS_REMOTE),
	ENUM2STRING(CLASS_RODIAN),
	ENUM2STRING(CLASS_SEEKER), // droid
	ENUM2STRING(CLASS_SENTRY),
	ENUM2STRING(CLASS_SHADOWTROOPER),
	ENUM2STRING(CLASS_SABOTEUR),
	ENUM2STRING(CLASS_STORMTROOPER),
	ENUM2STRING(CLASS_SWAMP),
	ENUM2STRING(CLASS_SWAMPTROOPER),
	ENUM2STRING(CLASS_NOGHRI),
	ENUM2STRING(CLASS_TAVION),
	ENUM2STRING(CLASS_ALORA),
	ENUM2STRING(CLASS_TRANDOSHAN),
	ENUM2STRING(CLASS_UGNAUGHT),
	ENUM2STRING(CLASS_JAWA),
	ENUM2STRING(CLASS_WEEQUAY),
	ENUM2STRING(CLASS_TUSKEN),
	ENUM2STRING(CLASS_BOBAFETT),
	ENUM2STRING(CLASS_ROCKETTROOPER),
	ENUM2STRING(CLASS_SABER_DROID),
	ENUM2STRING(CLASS_PLAYER),
	ENUM2STRING(CLASS_ASSASSIN_DROID),
	ENUM2STRING(CLASS_HAZARD_TROOPER),
	ENUM2STRING(CLASS_VEHICLE),
	ENUM2STRING(CLASS_MANDALORIAN),
	ENUM2STRING(CLASS_JANGO),
	ENUM2STRING(CLASS_SBD),
	ENUM2STRING(CLASS_BATTLEDROID),
	ENUM2STRING(CLASS_DROIDEKA),
	ENUM2STRING(CLASS_WOOKIE),
	ENUM2STRING(CLASS_CLONETROOPER),
	ENUM2STRING(CLASS_STORMCOMMANDO),
	ENUM2STRING(CLASS_VADER),
	ENUM2STRING(CLASS_SITHLORD),
	ENUM2STRING(CLASS_GALEN),
	ENUM2STRING(CLASS_GUARD),
	ENUM2STRING(CLASS_YODA),
	ENUM2STRING(CLASS_OBJECT),
	ENUM2STRING(CLASS_AHSOKA),
	ENUM2STRING(CLASS_JANGODUAL),
	ENUM2STRING(CLASS_BOC),
	ENUM2STRING(CLASS_PROJECTION),
	ENUM2STRING(CLASS_JEDIMASTER),
	ENUM2STRING(CLASS_GROGU),
	ENUM2STRING(CLASS_CALONORD),
	{ "CLASS_GALAK_MECH", CLASS_GALAKMECH },
	{ "", -1 }
};

/*
NPC_ReactionTime
*/
//FIXME use grandom in here
int NPC_ReactionTime()
{
	return 200 * (6 - NPCInfo->stats.reactions);
}

//
// parse support routines
//

qboolean G_ParseLiteral(const char** data, const char* string)
{
	const char* token = COM_ParseExt(data, qtrue);
	if (token[0] == 0)
	{
		gi.Printf("unexpected EOF\n");
		return qtrue;
	}

	if (Q_stricmp(token, string))
	{
		gi.Printf("required string '%s' missing\n", string);
		return qtrue;
	}

	return qfalse;
}

//
// NPC parameters file : ext_data/NPCs/*.npc*
//
//constexpr auto MAX_NPC_DATA_SIZE = 0x100000; // 1 MB was running until 27/08/2026
constexpr auto MAX_NPC_DATA_SIZE = 0x200000; // 2 MB // this will run 400 NPCs,
//constexpr auto MAX_NPC_DATA_SIZE = 0x400000; // 4 MB  // this will run 800 NPCs, 4 MB is more than enough for any NPC data file
//constexpr auto MAX_NPC_DATA_SIZE = 0x800000; // 8 MB Absolut max can cause a crash if exceeded, but 4 MB is more than enough for any NPC data file

char NPCParms[MAX_NPC_DATA_SIZE];

/*
static rank_t TranslateRankName( const char *name )

  Should be used to determine pip bolt-ons
*/
static rank_t TranslateRankName(const char* name)
{
	if (!Q_stricmp(name, "civilian"))
	{
		return RANK_CIVILIAN;
	}

	if (!Q_stricmp(name, "crewman"))
	{
		return RANK_CREWMAN;
	}

	if (!Q_stricmp(name, "ensign"))
	{
		return RANK_ENSIGN;
	}

	if (!Q_stricmp(name, "ltjg"))
	{
		return RANK_LT_JG;
	}

	if (!Q_stricmp(name, "lt"))
	{
		return RANK_LT;
	}

	if (!Q_stricmp(name, "ltcomm"))
	{
		return RANK_LT_COMM;
	}

	if (!Q_stricmp(name, "commander"))
	{
		return RANK_COMMANDER;
	}

	if (!Q_stricmp(name, "captain"))
	{
		return RANK_CAPTAIN;
	}

	return RANK_CIVILIAN;
}

saber_colors_t TranslateSaberColor(const char* name)
{
	if (!Q_stricmp(name, "red"))
	{
		return SABER_RED;
	}
	if (!Q_stricmp(name, "orange"))
	{
		return SABER_ORANGE;
	}
	if (!Q_stricmp(name, "yellow"))
	{
		return SABER_YELLOW;
	}
	if (!Q_stricmp(name, "green"))
	{
		return SABER_GREEN;
	}
	if (!Q_stricmp(name, "blue"))
	{
		return SABER_BLUE;
	}
	if (!Q_stricmp(name, "purple"))
	{
		return SABER_PURPLE;
	}
	if (!Q_stricmp(name, "unstable_red"))
	{
		return SABER_UNSTABLE_RED;
	}
	if (!Q_stricmp(name, "black"))
	{
		return SABER_BLACK;
	}
	if (!Q_stricmp(name, "rgb"))
	{
		return SABER_RGB;
	}
	if (!Q_stricmp(name, "white"))
	{
		return SABER_WHITE;
	}
	// Custom saber glow, blade & dlight color code
	if (!Q_stricmp(name, "custom"))
	{
		return SABER_CUSTOM;
	}
	if (!Q_stricmp(name, "random"))
	{
		return static_cast<saber_colors_t>(Q_irand(SABER_ORANGE, SABER_PURPLE));
	}
	if (!Q_stricmp(name, "prequel_random"))
	{
		return static_cast<saber_colors_t>(Q_irand(SABER_GREEN, SABER_BLUE));
	}
	float colors[3] = {};
	Q_parseSaberColor(name, colors);
	int colour_array[3]{};
	for (int i = 0; i < 3; i++)
	{
		colour_array[i] = static_cast<int>(colors[i] * 255);
	}
	return static_cast<saber_colors_t>(colour_array[0] + (colour_array[1] << 8) + (colour_array[2] << 16) + (1 << 24));
}

static int MoveTypeNameToEnum(const char* name)
{
	if (!Q_stricmp("runjump", name))
	{
		return MT_RUNJUMP;
	}
	if (!Q_stricmp("walk", name))
	{
		return MT_WALK;
	}
	if (!Q_stricmp("flyswim", name))
	{
		return MT_FLYSWIM;
	}
	if (!Q_stricmp("static", name))
	{
		return MT_STATIC;
	}

	return MT_STATIC;
}

extern void CG_RegisterClientRenderInfo(clientInfo_t* ci, const renderInfo_t* ri);
extern void CG_RegisterClientModels(int entityNum);
extern void CG_RegisterNPCCustomSounds(clientInfo_t* ci);

//#define CONVENIENT_ANIMATION_FILE_DEBUG_THING

#ifdef CONVENIENT_ANIMATION_FILE_DEBUG_THING
static void SpewDebugStuffToFile(animation_t* bgGlobalAnimations)
{
	char BGPAFtext[40000];
	fileHandle_t f;
	int i = 0;

	gi.FS_FOpenFile("file_of_debug_stuff_SP.txt", &f, FS_WRITE);

	if (!f)
	{
		return;
	}

	BGPAFtext[0] = 0;

	while (i < MAX_ANIMATIONS)
	{
		strcat(BGPAFtext, va("%i %i\n", i, bgGlobalAnimations[i].frameLerp));
		i++;
	}

	gi.FS_Write(BGPAFtext, strlen(BGPAFtext), f);
	gi.FS_FCloseFile(f);
}
#endif

static int CG_CheckAnimFrameForEventType(const animevent_t* anim_events, const int key_frame, const animEventType_t event_type, const unsigned short modelIndex)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		// (2026-12-21) the events fill the block from the start without gaps (G_PurgeAnimEvents closes them):
		// the first empty one is the end - no need to walk the rest of the (now 2048) slots for every event read
		if (anim_events[i].eventType == AEV_NONE)
		{
			break;
		}
		if (anim_events[i].keyFrame == key_frame)
		{
			//there is an animevent on this frame already
			if (anim_events[i].eventType == event_type)
			{
				//and it is of the same type
				if (anim_events[i].modelOnly == modelIndex)
				{
					//and it is for the same model
					return i;
				}
			}
		}
	}
	//nope
	return -1;
}

// ---------------------------------------------------------------------------------------------------------------------
// Animation styles on the Master _humanoid set (2026-11-22, g_ActivateAnimationStyle 1)
// The Master set holds every humanoid set's own version of an anim as NAME_SET (BOTH_RUN2_ANI = _humanoid_ani's
// BOTH_RUN2; game/anims_variants.h, enum ids after BOTH_FORCEJUMPDASH_LAND). Each style gets its own copy of the
// Master animation set ("_humanoid@ANI"...) in which the base anim takes its style's frames and timing, plus that
// set's own anim events (models/players/_humanoid/styles/animevents.cfg). The anim ids stay the base ones, so every
// anim check, timer and event works as it did with the character's own set. The style comes from the NPC file
// (animationstyle CS_*), or the player's choice, through client->animationstyle; G_SyncAnimStyleSet keeps the
// client's animFileIndex on its style's copy. The hand-made style anims (BOTH_RUN1_VADER...) are not touched.
// ---------------------------------------------------------------------------------------------------------------------

// Suffix of each style's own humanoid set (the NPC files pair every CS_* style with one set: CS_ANAKIN -> _humanoid_ani)
static const char* const g_animStyleSetSuffix[CS_NUM_ANIMATION_STYLES] =
{
	nullptr,  // CS_DEFAULT: the Master set itself
	"ANI",    // CS_ANAKIN
	"BDROID", // CS_BATTLEDROID
	"BEN",    // CS_BENKENOBI
	"CAL",    // CS_CAL_KESTIS
	"CLO",    // CS_CLONETROOPER
	"DF2",    // CS_DARKFORCES2
	"DOOKU",  // CS_COUNT_DOOKU
	"GALEN",  // CS_GALEN_MAREK
	"GON",    // CS_QUI_GON_JINN
	"GRIEV",  // CS_GRIEVOUS
	"JANGO",  // CS_JANGO
	"KOTOR",  // CS_KOTOR
	"LUKE",   // CS_LUKE_SKYWALKER
	"MACE",   // CS_MACE_WINDU
	"MAUL",   // CS_MAUL
	"MD",     // CS_MOVIEDUELS
	"OBI",    // CS_OBIWAN
	"OBI3",   // CS_OBIWAN_EP3
	"PAL",    // CS_PALPATINE
	"REB",    // CS_REBELS
	"REN",    // CS_KYLO_REN
	"REY",    // CS_REY
	"VADER",  // CS_VADER
	"YODA"    // CS_YODA
};

#define MD_STYLE_SET_PREFIX "_humanoid@"
#define MD_STYLE_EVENTS_DIR "_humanoid/styles"

static short g_styleVariantBase[MAX_ANIMATIONS];        // NAME_SET id -> NAME id (-1: not a style variant)
static signed char g_styleVariantStyle[MAX_ANIMATIONS]; // NAME_SET id -> its CS_* style
static qboolean g_styleVariantsBuilt = qfalse;
static int g_animEvtStyleFilter = CS_DEFAULT;           // ParseAnimationEvtBlock: only this style's variants
static char g_styleSharedFrames[MAX_ANIMATIONS];        // the style version plays Master's own frames (other timing / events)

// Drops a block's events on frames first .. first + num - 1 (the set-wide ones of the set's own GLA; per-model events
// stay): a style version on Master's frames brings its set's events for them instead of Master's
static void G_PurgeAnimEvents(animevent_t* anim_events, int& count, const int first, const int num)
{
	int w = 0;
	for (int r = 0; r < count; r++)
	{
		const bool drop = anim_events[r].glaIndex == 0 && anim_events[r].modelOnly == 0
			&& anim_events[r].keyFrame >= first && anim_events[r].keyFrame < first + num;
		if (!drop)
		{
			if (w != r)
			{
				anim_events[w] = anim_events[r];
			}
			w++;
		}
	}
	for (int r = w; r < count; r++)
	{
		anim_events[r].eventType = AEV_NONE;
		anim_events[r].keyFrame = -1;
		anim_events[r].stringData = nullptr;
		anim_events[r].modelOnly = 0;
		anim_events[r].glaIndex = 0;
		for (int j = 0; j < AED_ARRAY_SIZE; j++)
		{
			anim_events[r].eventData[j] = -1;
		}
	}
	count = w;
}

static void G_BuildStyleVariants()
{
	if (g_styleVariantsBuilt)
	{
		return;
	}
	for (int a = 0; a < MAX_ANIMATIONS; a++)
	{
		g_styleVariantBase[a] = -1;
		g_styleVariantStyle[a] = CS_DEFAULT;
	}
	for (int i = 0; animTable[i].name; i++)
	{
		const int id = animTable[i].id;
		if (id <= BOTH_FORCEJUMPDASH_LAND || id >= MAX_ANIMATIONS)
		{
			continue; // only the merged set variants
		}
		const char* name = animTable[i].name;
		const int len = static_cast<int>(strlen(name));
		for (int s = CS_DEFAULT + 1; s < CS_NUM_ANIMATION_STYLES; s++)
		{
			const int suf_len = static_cast<int>(strlen(g_animStyleSetSuffix[s]));
			if (len <= suf_len + 1 || name[len - suf_len - 1] != '_' || Q_stricmp(name + len - suf_len, g_animStyleSetSuffix[s]))
			{
				continue;
			}
			char base_name[MAX_QPATH] = {};
			Q_strncpyz(base_name, name, len - suf_len < MAX_QPATH ? len - suf_len : MAX_QPATH);
			const int base = AnimTable_GetID(base_name);
			if (base >= 0 && base < MAX_ANIMATIONS)
			{
				g_styleVariantBase[id] = static_cast<short>(base);
				g_styleVariantStyle[id] = static_cast<signed char>(s);
				break;
			}
		}
	}
	g_styleVariantsBuilt = qtrue;
}

/*
======================
ParseAnimationEvtBlock
======================
*/
static void ParseAnimationEvtBlock(const int gla_index, const unsigned short modelIndex, const char* aeb_filename,
	animevent_t* anim_events, const animation_t* animations,
	int& last_anim_event,
	const char** text_p, const bool b_is_frame_skipped)
{
	const char* token = nullptr;
	int num = 0, n = 0, lowest_val = 0, highest_val = 0;
	std::vector<char> style_purged; // style copies: anims whose Master events on shared frames were dropped in this block

	// get past starting bracket
	while (qtrue)
	{
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			// malformed block, nothing more to do
			return;
		}

		if (Q_stricmp(token, "{") == 0)
		{
			break;
		}
	}

	// read information for each frame
	while (qtrue)
	{
		char string_data[MAX_QPATH] = {};

		// Get base frame of sequence
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			break;
		}

		if (Q_stricmp(token, "}") == 0) // At end of block
		{
			break;
		}

		// Compare to same table as animations used
		const int anim_num = AnimTable_GetID(token);
		if (anim_num == -1)
		{
			// Unrecognized ANIM ENUM name
			Com_Printf(S_COLOR_YELLOW"WARNING: Unknown ANIM %s in file %s\n", token, aeb_filename);
			// skip this entry
			SkipRestOfLine(text_p);
			continue;
		}

		// a style's copy of the Master set takes only its own style's variant events (G_StyledAnimFileIndex)
		if (g_animEvtStyleFilter != CS_DEFAULT)
		{
			if (anim_num >= MAX_ANIMATIONS || g_styleVariantStyle[anim_num] != g_animEvtStyleFilter)
			{
				SkipRestOfLine(text_p);
				continue;
			}
			// on Master's own frames: the set's events replace Master's there (once per block)
			if (g_styleSharedFrames[anim_num] && animations[anim_num].numFrames > 0)
			{
				if (style_purged.empty())
				{
					style_purged.assign(MAX_ANIMATIONS, 0);
				}
				if (!style_purged[anim_num])
				{
					style_purged[anim_num] = 1;
					G_PurgeAnimEvents(anim_events, last_anim_event, animations[anim_num].firstFrame, animations[anim_num].numFrames);
				}
			}
		}

		if (animations[anim_num].numFrames == 0)
		{
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_YELLOW"WARNING: %s: anim %s not used by this model\n", aeb_filename, token);
#endif
			SkipRestOfLine(text_p);
			continue;
		}

		token = COM_Parse(text_p);
		const animEventType_t event_type = static_cast<animEventType_t>(GetIDForString(animEventTypeTable, token));
		if (event_type == AEV_NONE || event_type == static_cast<animEventType_t>(-1))
		{
			// Unrecognized ANIM EVENT TYPE
			Com_Printf(S_COLOR_RED"ERROR: Unknown EVENT %s in animEvent file %s\n", token, aeb_filename);
			SkipRestOfLine(text_p);
			continue;
		}

		// Get offset to frame within sequence
		token = COM_Parse(text_p);
		if (!token)
		{
			break;
		}

		int key_frame = atoi(token);

		if ((b_is_frame_skipped == qtrue) &&
			animations[anim_num].numFrames > 2)
		{
			// important, else frame 1 gets divided down and becomes frame 0
			key_frame /= 2;
		}

		if (key_frame >= animations[anim_num].numFrames)
		{
			key_frame = animations[anim_num].numFrames - 1; // clamp it
		}

		// set our start frame
		key_frame += animations[anim_num].firstFrame;

		// see if this frame already has an event of this type on it, if so, overwrite it
		int curAnimEvent = CG_CheckAnimFrameForEventType(anim_events, key_frame, event_type, modelIndex);
		if (curAnimEvent == -1)
		{
			// this anim frame doesn't already have an event of this type on it
			if (last_anim_event >= MAX_ANIM_EVENTS)
			{
				Com_Printf(S_COLOR_RED"ERROR: %s: more than %d events in one block, event ignored\n",
					aeb_filename, MAX_ANIM_EVENTS);
				SkipRestOfLine(text_p);
				continue;
			}
			curAnimEvent = last_anim_event;
		}

		// now that we know which event index we're going to plug the data into, start doing it
		anim_events[curAnimEvent].eventType = event_type;
		anim_events[curAnimEvent].keyFrame = key_frame;
		anim_events[curAnimEvent].glaIndex = gla_index;
		anim_events[curAnimEvent].modelOnly = modelIndex;
		int temp_val = 0;

		// now read out the proper data based on the type
		switch (anim_events[curAnimEvent].eventType)
		{
		case AEV_SOUNDCHAN: //# animID AEV_SOUNDCHAN framenum CHANNEL soundpath randomlow randomhi chancetoplay
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (Q_stricmp(token, "CHAN_VOICE_ATTEN") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			}
			else if (Q_stricmp(token, "CHAN_VOICE_GLOBAL") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			}
			else if (Q_stricmp(token, "CHAN_ANNOUNCER") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			}
			else if (Q_stricmp(token, "CHAN_BODY") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			}
			else if (Q_stricmp(token, "CHAN_WEAPON") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			}
			else if (Q_stricmp(token, "CHAN_VOICE") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			}
			else
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;
			}
			// fall through to normal sound

			[[fallthrough]];
		case AEV_SOUND: //# animID AEV_SOUND framenum soundpath randomlow randomhi chancetoplay
			// get soundstring
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (strlen(token) >= sizeof(string_data))
			{
				Com_Printf(S_COLOR_YELLOW"WARNING: %s: path too long, truncated: %s\n", aeb_filename, token);
			}
			Q_strncpyz(string_data, token, sizeof(string_data));

			// get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			lowest_val = atoi(token);

			// get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			highest_val = atoi(token);

			// Now precache all the sounds
			if (lowest_val && highest_val)
			{
				assert(highest_val - lowest_val < MAX_RANDOM_ANIM_SOUNDS);
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num++)
				{
					anim_events[curAnimEvent].eventData[num] = G_SoundIndex(va(string_data, n));
				}
				anim_events[curAnimEvent].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDINDEX_START] = G_SoundIndex(string_data);
				anim_events[curAnimEvent].eventData[AED_SOUND_NUMRANDOMSNDS] = 0;
			}

			// get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			// saber swing / spin overrides
			if (Q_stricmpn("sound/weapons/saber/saberhup", string_data, 28) == 0)
			{
				anim_events[curAnimEvent].eventType = AEV_SABER_SWING;
				anim_events[curAnimEvent].eventData[AED_SABER_SWING_saber_num] = 0;
				anim_events[curAnimEvent].eventData[AED_SABER_SWING_PROBABILITY] =
					anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY];

				if (lowest_val < 4)
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_FAST;
				}
				else if (lowest_val < 7)
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_MEDIUM;
				}
				else
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_STRONG;
				}
			}
			else if (Q_stricmpn("sound/weapons/saber/saberspin", string_data, 29) == 0)
			{
				anim_events[curAnimEvent].eventType = AEV_SABER_SPIN;
				anim_events[curAnimEvent].eventData[AED_SABER_SPIN_saber_num] = 0;
				anim_events[curAnimEvent].eventData[AED_SABER_SPIN_PROBABILITY] =
					anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY];

				if (string_data[29] == 'o')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 0;
				}
				else if (string_data[29] == '1')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 2;
				}
				else if (string_data[29] == '2')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 3;
				}
				else if (string_data[29] == '3')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 4;
				}
				else if (string_data[29] == '%')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 5;
				}
				else
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 1;
				}
			}
			break;

		case AEV_FOOTSTEP: //# animID AEV_FOOTSTEP framenum footstepType
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FOOTSTEP_TYPE] = GetIDForString(footstepTypeTable, token);

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FOOTSTEP_PROBABILITY] = atoi(token);
			break;

		case AEV_EFFECT: //# animID AEV_EFFECT framenum effectpath boltName
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (token[0] && Q_stricmp("special", token) == 0)
			{
				anim_events[curAnimEvent].eventData[AED_EFFECTINDEX] = -1;
				token = COM_Parse(text_p);
				anim_events[curAnimEvent].stringData = G_NewString(token);
			}
			else
			{
				temp_val = G_EffectIndex(token);
				assert(temp_val > -32767 && temp_val < 32767);
				anim_events[curAnimEvent].eventData[AED_EFFECTINDEX] = temp_val;

				token = COM_Parse(text_p);
				if (!token)
				{
					break;
				}
				if (Q_stricmp("none", token) != 0 && Q_stricmp("NULL", token) != 0)
				{
					anim_events[curAnimEvent].stringData = G_NewString(token);
				}
			}

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_EFFECT_PROBABILITY] = atoi(token);
			break;

		case AEV_FIRE: //# animID AEV_FIRE framenum altfire chancetofire
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FIRE_ALT] = atoi(token);

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FIRE_PROBABILITY] = atoi(token);
			break;

		case AEV_MOVE: //# animID AEV_MOVE framenum forwardpush rightpush uppush
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_FWD] = temp_val;

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_RT] = temp_val;

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_UP] = temp_val;
			break;

		default:
			SkipRestOfLine(text_p);
			continue;
		}

		if (curAnimEvent == last_anim_event)
		{
			last_anim_event++;
		}
	}
}

// -----------------------------------------------------------------------------
// G_ParseAnimationEvtFile
// Loads animevents.cfg for a given skeleton and fills animation event tables.
// Updated version: uses a sized heap buffer instead of a fixed 80 KB static
// buffer, and keeps behaviour while avoiding hard size limits.
// -----------------------------------------------------------------------------
static void G_ParseAnimationEvtFile(const int gla_index, const char* events_directory, const int file_index,
	const int i_real_gla_index = -1,
	const bool model_specific = false)
{
	// Sized to the file instead of a fixed 80000 byte buffer.
	std::vector<char> text;

	fileHandle_t f = 0;
	char events_path[MAX_QPATH] = {};
	int modelIndex = 0;

	// Validate file index
	if (!(file_index >= 0 && file_index < MAX_ANIM_FILES))
	{
		Com_Printf("G_ParseAnimationEvtFile: invalid file_index %d\n", file_index);
		return;
	}

	// Determine if this animation file is flagged as *_skip
	const char* ps_anim_file_internal_name =
		(i_real_gla_index == -1)
		? nullptr
		: gi.G2API_GetAnimFileInternalNameIndex(i_real_gla_index);

	const qboolean b_is_frame_skipped =
		(ps_anim_file_internal_name &&
			strlen(ps_anim_file_internal_name) > 5 &&
			Q_stricmp(&ps_anim_file_internal_name[strlen(ps_anim_file_internal_name) - 5], "_skip") == 0)
		? qtrue : qfalse;

	// -------------------------------------------------------------------------
	// Open animevents.cfg
	// -------------------------------------------------------------------------

	Com_sprintf(events_path, MAX_QPATH, "models/players/%s/animevents.cfg", events_directory);

	const int len = cgi_FS_FOpenFile(events_path, &f, FS_READ);

	if (len <= 0)
	{
		// No file → nothing to parse
		return;
	}

	// -------------------------------------------------------------------------
	// Read file into buffer sized to the file
	// -------------------------------------------------------------------------
	text.assign(static_cast<size_t>(len) + 1, '\0');
	cgi_FS_Read(text.data(), len, f);
	cgi_FS_FCloseFile(f);

	const char* text_p = text.data();

	// -------------------------------------------------------------------------
	// Get animation event arrays
	// -------------------------------------------------------------------------
	animFileSet_t& afileset = level.knownAnimFileSets[file_index];
	animevent_t* legs_anim_events = afileset.legsAnimEvents;
	animevent_t* torso_anim_events = afileset.torsoAnimEvents;
	const animation_t* animations = afileset.animations;

	// Model‑specific event blocks
	if (model_specific == true)
	{
		const hstring model_name(events_directory);
		modelIndex = model_name.handle();
	}

	// -------------------------------------------------------------------------
	// Parse event blocks
	// -------------------------------------------------------------------------
	COM_BeginParseSession();

	while (qtrue)
	{
		const char* token = COM_Parse(&text_p);

		if (!token || token[0] == '\0')
		{
			break; // End of file
		}

		// UPPER BODY EVENT BLOCK
		if (Q_stricmp(token, "UPPEREVENTS") == 0)
		{
			ParseAnimationEvtBlock(
				gla_index,
				modelIndex,
				events_path,
				torso_anim_events,
				animations,
				afileset.torsoAnimEventCount,
				&text_p,
				b_is_frame_skipped
			);
		}

		// LOWER BODY EVENT BLOCK
		else if (Q_stricmp(token, "LOWEREVENTS") == 0)
		{
			ParseAnimationEvtBlock(
				gla_index,
				modelIndex,
				events_path,
				legs_anim_events,
				animations,
				afileset.legsAnimEventCount,
				&text_p,
				b_is_frame_skipped
			);
		}
	}

	COM_EndParseSession();
}

// MD-mode saber attack slowdown (g_SerenityJediEngineMode 2 + g_SaberAttackSpeedMD + g_RealisticBlockingMode):
// applied to an anim when it is read from animation.cfg, and to a base anim that takes a style's frames
static void G_SaberAnimSlowdown(animation_t* animations, const int anim_num)
{
	if (g_SerenityJediEngineMode->integer == 2 &&
		g_SaberAttackSpeedMD->integer &&
		g_RealisticBlockingMode->integer)
	{
		for (int x = 4; x < LS_MOVE_MAX; x++)
		{
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 4 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.2f);
				break;
			}
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 5 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.1f);
				break;
			}
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 6 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.1f);
				break;
			}
		}
	}
}

// -----------------------------------------------------------------------------
// G_ParseAnimationFile
// Loads and parses an animation.cfg for a given skeleton.
// Updated version: uses a sized heap buffer instead of a fixed 160 KB static
// buffer, and keeps behaviour while avoiding hard size limits.
// -----------------------------------------------------------------------------
static qboolean G_ParseAnimationFile(const int gla_index, const char* skeletonName, const int file_index)
{
	// The renderer caches the whole file and answers a size query, so the buffer
	// is sized to the file instead of a fixed 160000 bytes. No "too long" case.
	std::vector<char> text;
	animation_t* animations = level.knownAnimFileSets[file_index].animations;

	char skeleton_path[MAX_QPATH] = {};

	// -------------------------------------------------------------------------
	// Load animation.cfg
	// -------------------------------------------------------------------------
	Com_sprintf(skeleton_path, MAX_QPATH, "models/players/%s/%s.cfg", skeletonName, skeletonName);

	if (!AnimCFG_Load(gi.RE_GetAnimationCFG, skeleton_path, text))
	{
		Com_sprintf(skeleton_path, MAX_QPATH, "models/players/%s/animation.cfg", skeletonName);

		if (!AnimCFG_Load(gi.RE_GetAnimationCFG, skeleton_path, text))
		{
			return qfalse;
		}
	}

	const char* text_p = text.data();

	// -------------------------------------------------------------------------
	// Begin parsing
	// -------------------------------------------------------------------------
	COM_BeginParseSession();

	while (qtrue)
	{
		const char* token = COM_Parse(&text_p);

		// End of file
		if (!token || token[0] == '\0')
		{
			break;
		}

		// Convert token to animation index
		const int anim_num = AnimTable_GetID(token);

		if (anim_num < 0 || anim_num >= MAX_ANIMATIONS)
		{
			// Skip unknown tokens until end of line
			do
			{
				token = COM_ParseExt(&text_p, qfalse);
			} while (token && token[0] != '\0');

			continue;
		}

		// COM_Parse overwrites com_token on the next call, so keep the name for
		// the warning messages below.
		char anim_name[MAX_QPATH] = {};
		Q_strncpyz(anim_name, token, sizeof(anim_name));

		// ---------------------------------------------------------------------
		// Parse animation fields
		// ---------------------------------------------------------------------
		AnimCFG_Row row = {};
		if (!AnimCFG_ReadRow(&text_p, row))
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: %s: %s has an incomplete row, ignored\n",
				skeleton_path, anim_name);
			continue;
		}

		if (!AnimCFG_Store(animations[anim_num], row, anim_name, skeleton_path))
		{
			continue;
		}

		animations[anim_num].glaIndex = gla_index;

		G_SaberAnimSlowdown(animations, anim_num);
	}

	COM_EndParseSession();

	return qtrue;
}

////////////////////////////////////////////////////////////////////////
// G_ParseAnimFileSet
//
// This function is responsible for building the animation file and
// the animation event file.
//
////////////////////////////////////////////////////////////////////////
// The map's cutscene animations (models/players/_humanoid_<map>/_humanoid_<map>.gla, e.g. academy1) play on a
// character by giving its ghoul2 model a GLA handle offset (G2API_SetAnimIndex): its own GLA handle + offset = the
// cutscene GLA. animation_t / animevent_t glaIndex only say which GLA an anim is in (0 = the set's own, 1 = the
// map's cutscene GLA); G_AnimGLAOffset turns that into the real offset from the GLA handles of this map load.
// (Item 355, DH 2026-11-12: the code assumed the cutscene GLA always got the handle right after the set's own GLA,
// offset 1. It rarely does now - other models load in between, and every humanoid set shares one cutscene GLA - so
// the offset pointed at an unrelated model: "Ghoul2 model was reloaded and has changed" loading academy1.)
static qboolean G_CinematicGLAHandles(const char* skeletonName, int& normal_gla, int& cine_gla, char* skeleton_map_name)
{
	normal_gla = 0;
	cine_gla = 0;
	skeleton_map_name[0] = '\0';

	if (!skeletonName || !skeletonName[0] || !G_StandardHumanoid(skeletonName))
	{
		return qfalse;
	}

	const char* map_name = strrchr(level.mapname, '/');
	map_name = map_name ? map_name + 1 : level.mapname;
	Com_sprintf(skeleton_map_name, MAX_QPATH, "_humanoid_%s", map_name);

	char normal_path[MAX_QPATH] = {};
	Com_sprintf(normal_path, sizeof normal_path, "models/players/%s/_humanoid.gla", skeletonName);
	normal_gla = gi.G2API_PrecacheGhoul2Model(normal_path);
	if (normal_gla <= 0)
	{
		normal_gla = 0;
		return qfalse; // no GLA of its own to measure the offset from
	}

	// The cutscene GLA is optional. Its path can only be a file if it fits in MAX_QPATH, so for long map names
	// (duel_tradefed: 66 chars) skip the probe instead of the renderer warning on every map load.
	char cine_path[MAX_QPATH * 3] = {};
	Com_sprintf(cine_path, sizeof cine_path, "models/players/%s/%s.gla", skeleton_map_name, skeleton_map_name);
	if (strlen(cine_path) >= MAX_QPATH)
	{
		return qfalse;
	}
	const int cine = gi.G2API_PrecacheGhoul2Model(cine_path);
	if (cine <= 0 || cine == normal_gla)
	{
		return qfalse;
	}
	cine_gla = cine;
	return qtrue;
}

// Real G2API_SetAnimIndex offset for an anim of animation set file_index in GLA slot gla_slot (0 or 1, see above).
// Worked out from the handles every time (two name lookups), so it is right after a map change or a loaded save;
// only cutscene anims (slot 1) get here, so it costs nothing in normal play. 0 if the set has no cutscene GLA.
int G_AnimGLAOffset(const int file_index, const int gla_slot)
{
	if (gla_slot == 0 || file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return 0;
	}
	int normal_gla = 0;
	int cine_gla = 0;
	char skeleton_map_name[MAX_QPATH] = {};
	// a style's copy of the Master set ("_humanoid@ANI") has the Master set's GLAs
	char set_name[MAX_QPATH] = {};
	Q_strncpyz(set_name, level.knownAnimFileSets[file_index].filename, sizeof set_name);
	char* style_mark = strchr(set_name, '@');
	if (style_mark)
	{
		*style_mark = '\0';
	}
	if (!G_CinematicGLAHandles(set_name, normal_gla, cine_gla, skeleton_map_name))
	{
		return 0;
	}
	return cine_gla - normal_gla;
}

int G_ParseAnimFileSet(const char* skeletonName, const char* model_name = nullptr)
{
	int file_index = 0;

	// Try To Find An Existing Skeleton File For This Animation Set
	//--------------------------------------------------------------
	for (file_index = 0; file_index < level.numKnownAnimFileSets; file_index++)
	{
		if (Q_stricmp(level.knownAnimFileSets[file_index].filename, skeletonName) == 0)
		{
			break;
		}
	}

	// Ok, We Don't Already Have One, So Time To Create A New One And Initialize It
	//------------------------------------------------------------------------------
	if (file_index >= level.numKnownAnimFileSets)
	{
		if (level.numKnownAnimFileSets == MAX_ANIM_FILES)
		{
			G_Error("G_ParseAnimFileSet: MAX_ANIM_FILES");
		}

		// Allocate A new File Set, And Get Some Shortcut Pointers
		//---------------------------------------------------------
		file_index = level.numKnownAnimFileSets;
		level.numKnownAnimFileSets++;
		strcpy(level.knownAnimFileSets[file_index].filename, skeletonName);

		level.knownAnimFileSets[file_index].torsoAnimEventCount = 0;
		level.knownAnimFileSets[file_index].legsAnimEventCount = 0;

		animation_t* animations = level.knownAnimFileSets[file_index].animations;
		animevent_t* legs_anim_events = level.knownAnimFileSets[file_index].legsAnimEvents;
		animevent_t* torso_anim_events = level.knownAnimFileSets[file_index].torsoAnimEvents;

		int i = 0;

		// Initialize The Frames Information
		//-----------------------------------
		for (i = 0; i < MAX_ANIMATIONS; i++)
		{
			animations[i].firstFrame = 0;
			animations[i].numFrames = 0;
			animations[i].loopFrames = -1;
			animations[i].frameLerp = 100;
			//			animations[i].initialLerp	= 100;
			animations[i].glaIndex = 0;
		}

		// Initialize Animation Event Array
		//----------------------------------
		for (i = 0; i < MAX_ANIM_EVENTS; i++)
		{
			torso_anim_events[i].eventType = AEV_NONE; //Type of event
			legs_anim_events[i].eventType = AEV_NONE;
			torso_anim_events[i].keyFrame = static_cast<unsigned short>(-1); //65535 should never be a valid frame... :)
			legs_anim_events[i].keyFrame = static_cast<unsigned short>(-1); //Frame to play event on
			torso_anim_events[i].stringData = nullptr;
			//we allow storage of one string, temporarily (in case we have to look up an index later,
			legs_anim_events[i].stringData = nullptr;
			//then make sure to set stringData to NULL so we only do the look-up once)
			torso_anim_events[i].modelOnly = 0;
			legs_anim_events[i].modelOnly = 0;
			torso_anim_events[i].glaIndex = 0;
			legs_anim_events[i].glaIndex = 0;

			for (int j = 0; j < AED_ARRAY_SIZE; j++)
				//Unique IDs, can be soundIndex of sound file to play OR effect index or footstep type, etc.
			{
				torso_anim_events[i].eventData[j] = -1;
				legs_anim_events[i].eventData[j] = -1;
			}
		}

		// Get The Cinematic GLA Name
		//--------------------------------------------
		if (G_StandardHumanoid(skeletonName))
		{
			// This set's own GLA and the map's cutscene GLA (optional), with their real handles (item 355)
			int normalGLAIndex = 0;
			int cineGLAIndex = 0;
			char skeletonMapName[MAX_QPATH] = {};
			G_CinematicGLAHandles(skeletonName, normalGLAIndex, cineGLAIndex, skeletonMapName);

			G_ParseAnimationFile(0, skeletonName, file_index);
			G_ParseAnimationEvtFile(0, skeletonName, file_index, normalGLAIndex, false);

			if (cineGLAIndex)
			{
				// slot 1 = the cutscene GLA; G_AnimGLAOffset gives the handle offset when an anim is played
				G_ParseAnimationFile(1, skeletonMapName, file_index);
				G_ParseAnimationEvtFile(1, skeletonMapName, file_index, cineGLAIndex, false);
			}
		}
		else
		{
			// non-humanoid...
			//
			// Make Sure To Precache The GLAs (both regular and cinematic), And Remember Their Indicies
			//------------------------------------------------------------------------------------------

			G_ParseAnimationFile(0, skeletonName, file_index);
			G_ParseAnimationEvtFile(0, skeletonName, file_index);
		}
	}

	// Tack Any Additional Per Model Events
	//--------------------------------------
	if (model_name)
	{
		// Quick Search To See If We've Already Loaded This Model
		//--------------------------------------------------------
		int cur_model = 0;
		const hstring cur_model_name(model_name);
		while (cur_model < MAX_MODELS_PER_LEVEL && !modelsAlreadyDone[cur_model].empty())
		{
			if (modelsAlreadyDone[cur_model] == cur_model_name)
			{
				return file_index;
			}
			cur_model++;
		}

		if (cur_model == MAX_MODELS_PER_LEVEL)
		{
			Com_Error(ERR_DROP, "About to overflow modelsAlreadyDone, increase MAX_MODELS_PER_LEVEL\n");
		}

		// Nope, Ok, Record The Model As Found And Parse It's Event File
		//---------------------------------------------------------------
		modelsAlreadyDone[cur_model] = cur_model_name;

		// Only Do The Event File If The Model Is Not The Same As The Skeleton
		//---------------------------------------------------------------------
		if (Q_stricmp(skeletonName, model_name) != 0)
		{
			const int i_gla_index_to_check_for_skip = Q_stricmp(skeletonName, "_humanoid")
				? -1
				: gi.G2API_PrecacheGhoul2Model(
					"models/players/_humanoid/_humanoid.gla"); // ;-)

			G_ParseAnimationEvtFile(0, model_name, file_index, i_gla_index_to_check_for_skip, true);

			// the styles' copies of the Master set made before this model came get its events too
			if (!Q_stricmp(skeletonName, MD_MASTER_HUMANOID_DIR))
			{
				for (int s = 0; s < level.numKnownAnimFileSets; s++)
				{
					if (!Q_stricmpn(level.knownAnimFileSets[s].filename, MD_STYLE_SET_PREFIX, strlen(MD_STYLE_SET_PREFIX)))
					{
						G_ParseAnimationEvtFile(0, model_name, s, i_gla_index_to_check_for_skip, true);
					}
				}
			}
		}
	}

	return file_index;
}

// The animation set a client with this style plays (g_ActivateAnimationStyle 1, see G_BuildStyleVariants): for a
// client on the Master set (or on another style's copy of it), its style's copy, made the first time it is needed;
// the Master set for CS_DEFAULT; any other set unchanged.
int G_StyledAnimFileIndex(const int file_index, const int style)
{
	if (!g_ActivateAnimationStyle || g_ActivateAnimationStyle->integer != 1
		|| file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return file_index;
	}

	const char* set_name = level.knownAnimFileSets[file_index].filename;
	const qboolean on_master = Q_stricmp(set_name, MD_MASTER_HUMANOID_DIR) ? qfalse : qtrue;
	if (!on_master && Q_stricmpn(set_name, MD_STYLE_SET_PREFIX, strlen(MD_STYLE_SET_PREFIX)))
	{
		return file_index; // not the Master set: a model with its own skeleton keeps its set
	}

	int master = file_index;
	if (!on_master)
	{
		for (master = 0; master < level.numKnownAnimFileSets; master++)
		{
			if (!Q_stricmp(level.knownAnimFileSets[master].filename, MD_MASTER_HUMANOID_DIR))
			{
				break;
			}
		}
		if (master >= level.numKnownAnimFileSets)
		{
			return file_index;
		}
	}

	if (style <= CS_DEFAULT || style >= CS_NUM_ANIMATION_STYLES)
	{
		return master;
	}

	char styled_name[MAX_QPATH] = {};
	Com_sprintf(styled_name, sizeof styled_name, "%s%s", MD_STYLE_SET_PREFIX, g_animStyleSetSuffix[style]);
	for (int i = 0; i < level.numKnownAnimFileSets; i++)
	{
		if (!Q_stricmp(level.knownAnimFileSets[i].filename, styled_name))
		{
			return i;
		}
	}

	if (level.numKnownAnimFileSets >= MAX_ANIM_FILES)
	{
		static qboolean warned = qfalse;
		if (!warned)
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: no free animation set slot for %s (MAX_ANIM_FILES %d), it plays the Master set\n",
				styled_name, MAX_ANIM_FILES);
			warned = qtrue;
		}
		return master;
	}

	G_BuildStyleVariants();

	const int styled = level.numKnownAnimFileSets++;
	animFileSet_t& set = level.knownAnimFileSets[styled];
	set = level.knownAnimFileSets[master];
	Q_strncpyz(set.filename, styled_name, sizeof set.filename);

	// the base anims take this style's frames and timing
	int swapped = 0;
	memset(g_styleSharedFrames, 0, sizeof g_styleSharedFrames);
	for (int v = BOTH_FORCEJUMPDASH_LAND + 1; v < MAX_ANIMATIONS; v++)
	{
		if (g_styleVariantStyle[v] != style || g_styleVariantBase[v] < 0 || set.animations[v].numFrames <= 0)
		{
			continue;
		}
		const int base = g_styleVariantBase[v];
		g_styleSharedFrames[v] = set.animations[v].firstFrame == set.animations[base].firstFrame
			&& set.animations[v].glaIndex == set.animations[base].glaIndex ? 1 : 0;
		set.animations[base] = set.animations[v];
		G_SaberAnimSlowdown(set.animations, base);
		swapped++;
	}

	// and this style's set's own anim events, on those frames
	g_animEvtStyleFilter = style;
	G_ParseAnimationEvtFile(0, MD_STYLE_EVENTS_DIR, styled, gi.G2API_PrecacheGhoul2Model(MD_MASTER_HUMANOID_GLA ".gla"), false);
	g_animEvtStyleFilter = CS_DEFAULT;

	if (g_developer && g_developer->integer)
	{
		Com_Printf("Animation style set %s: %d anims take the style's version\n", styled_name, swapped);
	}
	return styled;
}

// The animation style of the humanoid set a model was made for (its model.glm, md_animstyle_sets.h): 0 for models on
// the plain _humanoid set or their own skeleton. Read once per model name.
int G_ModelSetStyle(const char* model_name)
{
	static std::map<std::string, int> cache;

	if (!model_name || !model_name[0])
	{
		return 0;
	}
	char key[MAX_QPATH] = {};
	Q_strncpyz(key, model_name, sizeof key);
	char* skin = strchr(key, '/');
	if (skin)
	{
		*skin = '\0'; // "folder/skin"
	}
	Q_strlwr(key);
	const auto it = cache.find(key);
	if (it != cache.end())
	{
		return it->second;
	}

	int style = 0;
	char path[MAX_QPATH] = {};
	Com_sprintf(path, sizeof path, "models/players/%s/model.glm", key);
	fileHandle_t f = 0;
	const int len = cgi_FS_FOpenFile(path, &f, FS_READ);
	if (len > 0 && f)
	{
		char buf[136] = {};
		const int got = len < static_cast<int>(sizeof buf) ? len : static_cast<int>(sizeof buf);
		cgi_FS_Read(buf, got, f);
		char anim_name[MAX_QPATH] = {};
		MD_GlmAnimName(buf, got, anim_name, sizeof anim_name);
		style = MD_StyleForAnimSet(anim_name);
	}
	if (f)
	{
		cgi_FS_FCloseFile(f);
	}
	cache[key] = style;
	return style;
}

// Does this character's animation set play its own version of anim - other frames than the Master set's base
// animation (its style's copy took the set's NAME_SET in its place)? The Master set itself and a set without the anim:
// no. Used where a figure's own animation must win over a base one (PM_StrafeLegsAnim: its own side step).
qboolean G_AnimSetHasOwnVersion(const gentity_t* ent, const int anim)
{
	if (!ent || !ent->client || anim < 0 || anim >= MAX_ANIMATIONS)
	{
		return qfalse;
	}
	const int file_index = ent->client->clientInfo.animFileIndex;
	if (file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return qfalse;
	}
	const animation_t& own = level.knownAnimFileSets[file_index].animations[anim];
	if (own.numFrames <= 0)
	{
		return qfalse;
	}
	for (int master = 0; master < level.numKnownAnimFileSets; master++)
	{
		if (!Q_stricmp(level.knownAnimFileSets[master].filename, MD_MASTER_HUMANOID_DIR))
		{
			const animation_t& base = level.knownAnimFileSets[master].animations[anim];
			return master != file_index && (own.firstFrame != base.firstFrame || own.glaIndex != base.glaIndex) ? qtrue : qfalse;
		}
	}
	return qfalse;
}

// Keeps a client's animFileIndex on the animation set of its current style (style changes by NPC file, the player's
// menu choice, svcmds or a model change all come through here); called every client think
void G_SyncAnimStyleSet(const gentity_t* ent)
{
	if (!ent || !ent->client || !g_ActivateAnimationStyle || g_ActivateAnimationStyle->integer != 1)
	{
		return;
	}
	gclient_t* client = ent->client;
	const int wanted = G_StyledAnimFileIndex(client->clientInfo.animFileIndex, client->animationstyle);
	if (wanted != client->clientInfo.animFileIndex)
	{
		client->clientInfo.animFileIndex = wanted;
	}
}

extern cvar_t* g_char_model;
extern Animationstyles_t G_PlayerAnimationStyleFor(const gentity_t* ent);
int G_ModelSetStyle(const char* model_name);

void G_LoadAnimFileSet(gentity_t* ent, const char* p_model_name)
{
	if (!ent || !ent->client || ent->playerModel == -1)
		return;

	const char* model_name = nullptr;

	if (!Q_stricmp("player", p_model_name))
		model_name = g_char_model->string;
	else
		model_name = p_model_name;

	const char* gla_name = NULL;

	// Validate Ghoul2 before calling G2API_GetGLAName
	if (ent->ghoul2.IsValid() &&
		ent->ghoul2.size() > ent->playerModel &&
		ent->ghoul2[ent->playerModel].mModel != 0)
	{
		gla_name = gi.G2API_GetGLAName(&ent->ghoul2[ent->playerModel]);
	}

	const char* stripped_name = nullptr;
	// Must live for the whole function: stripped_name points into it and is used after the if/else below.
	char anim_name[MAX_QPATH] = {};

	if (!gla_name)
	{
		Com_Printf(S_COLOR_RED "Failed to find animation file for model '%s'\n", model_name);
		stripped_name = "_humanoid"; // fallback
	}
	else
	{
		Q_strncpyz(anim_name, gla_name, sizeof(anim_name));

		char* slash = strrchr(anim_name, '/');
		if (slash)
			*slash = 0;

		stripped_name = COM_SkipPath(anim_name);

		// A character playing a map's cutscene anim reports that map's cinematic GLA
		// (_humanoid_<map>/_humanoid_<map>.gla). That is not an animation set of its own: it belongs to the
		// _humanoid set (G_ParseAnimFileSet adds it there). Picking it as the set after a save-load
		// (G_RefreshAnimFileSetsAfterLoad) left the character with none of its normal or cutscene anims:
		// the player copy in the t1_rail intro stood up out of his seat after loading the checkpoint.
		const char* map_name = strrchr(level.mapname, '/');
		map_name = map_name ? map_name + 1 : level.mapname;
		if (!Q_stricmp(stripped_name, va("_humanoid_%s", map_name)))
		{
			stripped_name = "_humanoid";
		}
	}

	// g_ActivateAnimationStyle 1: nothing to do here. gla_name is the GLA the model really loaded, so for a
	// humanoid set the renderer switched to the master set it is already models/players/_humanoid/..., and
	// for a model whose skeleton does not fit the master set it is still its own (md_animsets.h).

	ent->client->clientInfo.animFileIndex = G_ParseAnimFileSet(stripped_name, model_name);

	// The model's own humanoid set decides its animation style (md_animstyle_sets.h): NPCs play it, the player keeps
	// it unless he picked another (G_PlayerAnimationStyleFor). Models on the plain _humanoid set keep their NPC file's.
	const int set_style = G_ModelSetStyle(model_name);
	if (set_style > CS_DEFAULT && set_style < CS_NUM_ANIMATION_STYLES)
	{
		ent->client->parsedAnimationStyle = set_style;
		ent->client->animationstyle = ent->s.number == 0 ? G_PlayerAnimationStyleFor(ent) : static_cast<Animationstyles_t>(set_style);
	}

	if (ent->client->clientInfo.animFileIndex < 0)
	{
		Com_Printf(S_COLOR_RED "Failed to load animation file set models/players/%s/animation.cfg\n", model_name);

#ifndef FINAL_BUILD
		Com_Error(ERR_FATAL,
			"Failed to load animation file set models/players/%s/animation.cfg\n",
			model_name);
#endif
	}
}

void NPC_PrecacheAnimationCFG(const char* npc_type)
{
	const char* token = nullptr;
	const char* value = nullptr;
	const char* p = nullptr;

	if (!Q_stricmp("random", npc_type))
	{
		//sorry, can't precache a random just yet
		return;
	}

	p = NPCParms;
	COM_BeginParseSession();

	// look for the right NPC
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, npc_type))
		{
			break;
		}

		SkipBracedSection(&p);
	}

	if (!p)
	{
		COM_EndParseSession();
		return;
	}

	if (G_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return;
	}

	// parse the NPC info block
	while (true)
	{
		char filename[MAX_QPATH] = {};
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", npc_type);
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		// legsmodel
		if (!Q_stricmp(token, "legsmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			//must copy data out of this pointer into a different part of memory because the funcs we're about to call will call COM_ParseExt
			Q_strncpyz(filename, value, sizeof filename);
			G_ParseAnimFileSet(filename);
			COM_EndParseSession();
			return;
		}

		// playerModel
		if (!Q_stricmp(token, "playerModel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			const int handle = gi.G2API_PrecacheGhoul2Model(va("models/players/%s/model.glm", value));
			if (handle > 0) //FIXME: isn't 0 a valid handle?
			{
				const char* gla_name = gi.G2API_GetAnimFileNameIndex(handle);
				if (gla_name)
				{
					char anim_name[MAX_QPATH] = {};
					Q_strncpyz(anim_name, gla_name, sizeof anim_name);
					char* slash = strrchr(anim_name, '/');
					if (slash)
					{
						*slash = 0;
					}
					const char* stripped_name = g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1 && MD_IsMasterHumanoidSet(gla_name)
						? MD_MASTER_HUMANOID_DIR // master _humanoid set (md_animsets.h)
						: COM_SkipPath(anim_name);

					//must copy data out of this pointer into a different part of memory because the funcs we're about to call will call COM_ParseExt
					Q_strncpyz(filename, value, sizeof filename);

					G_ParseAnimFileSet(stripped_name, filename);
					COM_EndParseSession();
					return;
				}
			}
		}
	}
	COM_EndParseSession();
}

extern int NPC_WeaponsForTeam(team_t team, int spawnflags, const char* npc_type);

static void NPC_PrecacheWeapons(const team_t player_team, const int spawnflags, const char* np_ctype)
{
	const int weapons = NPC_WeaponsForTeam(player_team, spawnflags, np_ctype);

	for (int cur_weap = WP_SABER; cur_weap < WP_NUM_WEAPONS; cur_weap++)
	{
		if (weapons & 1 << cur_weap)
		{
			const gitem_t* item = FindItemForWeapon(static_cast<weapon_t>(cur_weap)); //precache the weapon
			CG_RegisterItemSounds(item - bg_itemlist);
			CG_RegisterItemVisuals(item - bg_itemlist);
			//precache the in-hand/in-world ghoul2 weapon model

			char weapon_model[64] = {};

			if (com_kotor->integer == 1) //playing kotor
			{
				strcpy(weapon_model, weaponData[cur_weap].altweaponMdl);
			}
			else
			{
				strcpy(weapon_model, weaponData[cur_weap].weaponMdl);
			}
			if (char* spot = strstr(weapon_model, ".md3"))
			{
				*spot = 0;
				spot = strstr(weapon_model, "_w");
				//i'm using the in view weapon array instead of scanning the item list, so put the _w back on
				if (!spot)
				{
					strcat(weapon_model, "_w");
				}
				strcat(weapon_model, ".glm"); //and change to ghoul2
			}
			gi.G2API_PrecacheGhoul2Model(weapon_model); // correct way is item->world_model
		}
	}
}

extern void npc_shadow_trooper_precache();
extern void NPC_Gonk_Precache();
extern void NPC_Mouse_Precache();
extern void NPC_Seeker_Precache();
extern void NPC_Remote_Precache();
extern void NPC_R2D2_Precache();
extern void NPC_R5D2_Precache();
extern void NPC_Probe_Precache();
extern void NPC_Interrogator_Precache();
extern void NPC_MineMonster_Precache();
extern void NPC_Howler_Precache();
extern void NPC_Rancor_Precache();
extern void NPC_MutantRancor_Precache();
extern void NPC_Wampa_Precache();
extern void NPC_ATST_Precache();
extern void NPC_Sentry_Precache();
extern void NPC_Mark1_Precache();
extern void NPC_Mark2_Precache();
extern void NPC_Protocol_Precache();
extern void Boba_Precache();
extern void RT_Precache();
extern void SandCreature_Precache();
extern void npc_tavion_scepter_precache();
extern void npc_tavion_sith_sword_precache();
extern void npc_rosh_dark_precache();
extern void NPC_Tusken_Precache();
extern void NPC_Saboteur_Precache();
extern void npc_cultist_destroyer_precache();
extern void NPC_GalakMech_Precache();

static void NPC_Jawa_Precache()
{
	for (int i = 1; i < 7; i++)
	{
		G_SoundIndex(va("sound/chars/jawa/misc/chatter%d.wav", i));
	}
	G_SoundIndex("sound/chars/jawa/misc/ooh-tee-nee.wav");
}

void NPC_PrecacheByClassName(const char* type)
{
	if (!type || !type[0])
	{
		return;
	}

	if (!Q_stricmp("gonk", type))
	{
		NPC_Gonk_Precache();
	}
	else if (!Q_stricmp("mouse", type))
	{
		NPC_Mouse_Precache();
	}
	else if (!Q_stricmpn("r2d2", type, 4))
	{
		NPC_R2D2_Precache();
	}
	else if (!Q_stricmp("atst", type))
	{
		NPC_ATST_Precache();
	}
	else if (!Q_stricmpn("r5d2", type, 4))
	{
		NPC_R5D2_Precache();
	}
	else if (!Q_stricmp("mark1", type))
	{
		NPC_Mark1_Precache();
	}
	else if (!Q_stricmp("mark2", type))
	{
		NPC_Mark2_Precache();
	}
	else if (!Q_stricmp("interrogator", type))
	{
		NPC_Interrogator_Precache();
	}
	else if (!Q_stricmp("probe", type))
	{
		NPC_Probe_Precache();
	}
	else if (!Q_stricmp("seeker", type))
	{
		NPC_Seeker_Precache();
	}
	else if (!Q_stricmpn("remote", type, 6))
	{
		NPC_Remote_Precache();
	}
	else if (!Q_stricmpn("shadowtrooper", type, 13))
	{
		npc_shadow_trooper_precache();
	}
	else if (!Q_stricmp("minemonster", type))
	{
		NPC_MineMonster_Precache();
	}
	else if (!Q_stricmp("howler", type))
	{
		NPC_Howler_Precache();
	}
	else if (!Q_stricmp("rancor", type))
	{
		NPC_Rancor_Precache();
	}
	else if (!Q_stricmp("mutant_rancor", type))
	{
		NPC_Rancor_Precache();
		NPC_MutantRancor_Precache();
	}
	else if (!Q_stricmp("wampa", type))
	{
		NPC_Wampa_Precache();
	}
	else if (!Q_stricmp("sand_creature", type))
	{
		SandCreature_Precache();
	}
	else if (!Q_stricmp("sentry", type))
	{
		NPC_Sentry_Precache();
	}
	else if (!Q_stricmp("protocol", type))
	{
		NPC_Protocol_Precache();
	}
	else if (!Q_stricmp("galak_mech", type))
	{
		NPC_GalakMech_Precache();
	}
	else if (!Q_stricmp("boba_fett", type))
	{
		Boba_Precache();
	}
	else if (!Q_stricmp("rockettrooper2", type))
	{
		RT_Precache();
	}
	else if (!Q_stricmp("rockettrooper2Officer", type))
	{
		RT_Precache();
	}
	else if (!Q_stricmp("tavion_scepter", type))
	{
		npc_tavion_scepter_precache();
	}
	else if (!Q_stricmp("tavion_sith_sword", type))
	{
		npc_tavion_sith_sword_precache();
	}
	else if (!Q_stricmp("rosh_dark", type))
	{
		npc_rosh_dark_precache();
	}
	else if (!Q_stricmpn("tusken", type, 6))
	{
		NPC_Tusken_Precache();
	}
	else if (!Q_stricmpn("saboteur", type, 8))
	{
		NPC_Saboteur_Precache();
	}
	else if (!Q_stricmp("cultist_destroyer", type))
	{
		npc_cultist_destroyer_precache();
	}
	else if (!Q_stricmpn("jawa", type, 4))
	{
		NPC_Jawa_Precache();
	}
}

/*
void NPC_Precache ( char *NPCName )

Precaches NPC skins, tgas and md3s.

*/
void CG_NPC_Precache(gentity_t* spawner)
{
	clientInfo_t ci = {};
	renderInfo_t ri = {};
	team_t player_team = TEAM_FREE;
	faction_t friendlyfaction = FACTION_SOLO;
	faction_t enemyfaction = FACTION_DARK;
	const char* token = nullptr;
	const char* value = nullptr;
	const char* p = nullptr;
	char* patch = nullptr;
	qboolean md3_model = qfalse;
	char player_model[MAX_QPATH] = { 0 };
	char customSkin[MAX_QPATH] = {};
	Animationstyles_t animationstyle = CS_DEFAULT;

	if (!Q_stricmp("random", spawner->NPC_type))
	{
		//sorry, can't precache a random just yet
		return;
	}

	strcpy(customSkin, "default");

	p = NPCParms;
	COM_BeginParseSession();

	// look for the right NPC
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, spawner->NPC_type))
		{
			break;
		}

		SkipBracedSection(&p);
	}

	if (!p)
	{
		COM_EndParseSession();
		return;
	}

	if (G_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return;
	}

	// parse the NPC info block
	while (true)
	{
		char sound[MAX_QPATH] = {};
		COM_EndParseSession(); // if still in session (or using continue;)
		COM_BeginParseSession();
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", spawner->NPC_type);
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		// headmodel
		if (!Q_stricmp(token, "headmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			if (!Q_stricmp("none", value))
			{
			}
			else
			{
				Q_strncpyz(ri.headModelName, value, sizeof ri.headModelName);
			}
			md3_model = qtrue;
			continue;
		}

		// torsomodel
		if (!Q_stricmp(token, "torsomodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			if (!Q_stricmp("none", value))
			{
			}
			else
			{
				Q_strncpyz(ri.torsoModelName, value, sizeof ri.torsoModelName);
			}
			md3_model = qtrue;
			continue;
		}

		// legsmodel
		if (!Q_stricmp(token, "legsmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			Q_strncpyz(ri.legsModelName, value, sizeof ri.legsModelName);
			md3_model = qtrue;
			continue;
		}

		// playerModel
		if (!Q_stricmp(token, "playerModel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			Q_strncpyz(player_model, value, sizeof player_model);
			md3_model = qfalse;
			continue;
		}

		// customSkin
		if (!Q_stricmp(token, "customSkin"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			Q_strncpyz(customSkin, value, sizeof customSkin);
			continue;
		}

		// playerTeam
		if (!Q_stricmp(token, "playerTeam") /*&& spawner != player*/)
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			player_team = static_cast<team_t>(GetIDForString(TeamTable, token));
			continue;
		}

		// playerfaction
		if (!Q_stricmp(token, "friendlyfaction"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			friendlyfaction = static_cast<faction_t>(GetIDForString(FactionTable, token));
			continue;
		}

		if (!Q_stricmp(token, "enemyfaction"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			enemyfaction = static_cast<faction_t>(GetIDForString(FactionTable, value));
			continue;
		}

		if (!Q_stricmp(token, "animationstyle"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			animationstyle = static_cast<Animationstyles_t>(GetIDForString(AnimationstylesTable, value));

			continue;
		}

		// snd
		if (!Q_stricmp(token, "snd"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->svFlags & SVF_NO_BASIC_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
				ci.customBasicSoundDir = G_NewString(sound);
			}
			continue;
		}

		// sndcombat
		if (!Q_stricmp(token, "sndcombat"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->svFlags & SVF_NO_COMBAT_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
				ci.customCombatSoundDir = G_NewString(sound);
			}
			continue;
		}

		// sndextra
		if (!Q_stricmp(token, "sndextra"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->svFlags & SVF_NO_EXTRA_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
				ci.customExtraSoundDir = G_NewString(sound);
			}
			continue;
		}

		// sndjedi
		if (!Q_stricmp(token, "sndjedi"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->svFlags & SVF_NO_EXTRA_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
				ci.customJediSoundDir = G_NewString(sound);
			}
			continue;
		}

		//cache weapons
		if (!Q_stricmp(token, "weapon"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			int weap = GetIDForString(WPTable, value);
			if (weap >= WP_NONE && weap < WP_NUM_WEAPONS)
			{
				if (weap > WP_NONE)
				{
					RegisterItem(FindItemForWeapon(static_cast<weapon_t>(weap))); //precache the weapon
				}
			}
			continue;
		}
		//cache sabers
		//saber name
		if (!Q_stricmp(token, "saber"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			char* saber_name = G_NewString(value);
			saberInfo_t saber = {};
			WP_SaberParseParms(saber_name, &saber);
			if (saber.model && saber.model[0])
			{
				G_ModelIndex(saber.model);
			}
			if (saber.skin && saber.skin[0])
			{
				gi.RE_RegisterSkin(saber.skin);
				G_SkinIndex(saber.skin);
			}
			if (saber.g2MarksShader[0])
			{
				cgi_R_RegisterShader(saber.g2MarksShader);
			}
			if (saber.g2MarksShader2[0])
			{
				cgi_R_RegisterShader(saber.g2MarksShader2);
			}
			if (saber.g2WeaponMarkShader[0])
			{
				cgi_R_RegisterShader(saber.g2WeaponMarkShader);
			}
			if (saber.g2WeaponMarkShader2[0])
			{
				cgi_R_RegisterShader(saber.g2WeaponMarkShader2);
			}
			continue;
		}

		//second saber name
		if (!Q_stricmp(token, "saber2"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			char* saber_name = G_NewString(value);
			saberInfo_t saber = {};
			WP_SaberParseParms(saber_name, &saber);
			if (saber.model && saber.model[0])
			{
				G_ModelIndex(saber.model);
			}
			if (saber.skin && saber.skin[0])
			{
				gi.RE_RegisterSkin(saber.skin);
				G_SkinIndex(saber.skin);
			}
		}
	}

	COM_EndParseSession();

	if (md3_model)
	{
		CG_RegisterClientRenderInfo(&ci, &ri);
	}
	else
	{
		char skin_name[MAX_QPATH] = {};
		//precache ghoul2 model
		gi.G2API_PrecacheGhoul2Model(va("models/players/%s/model.glm", player_model));
		//precache skin
		if (strchr(customSkin, '|'))
		{
			//three part skin
			Com_sprintf(skin_name, sizeof skin_name, "models/players/%s/|%s", player_model, customSkin);
		}
		else
		{
			//standard skin
			Com_sprintf(skin_name, sizeof skin_name, "models/players/%s/model_%s.skin", player_model, customSkin);
		}
		// lets see if it's out there
		gi.RE_RegisterSkin(skin_name);
	}

	//precache this NPC's possible weapons
	NPC_PrecacheWeapons(player_team, spawner->spawnflags, spawner->NPC_type);

	// Anything else special about them
	NPC_PrecacheByClassName(spawner->NPC_type);

	CG_RegisterNPCCustomSounds(&ci);
}

static void NPC_BuildRandom()
{}

extern void G_MatchPlayerWeapon(gentity_t* ent);
extern void G_InitPlayerFromCvars(gentity_t* ent);
extern void g_set_g2_player_model(gentity_t* ent, const char* model_name, const char* customSkin, const char* surf_off, const char* surf_on);

// The surfOff / surfOn lists of an NPC's block in the .npc files ("" when it has none, or no such NPC), the way
// NPC_ParseParms collects them (comma separated).
void NPC_GetSurfaceParms(const char* npc_name, char* surf_off, const int off_size, char* surf_on, const int on_size)
{
	surf_off[0] = surf_on[0] = '\0';
	if (!npc_name || !npc_name[0])
	{
		return;
	}

	const char* p = NPCParms;
	COM_BeginParseSession();
	while (p)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			COM_EndParseSession();
			return;
		}
		if (!Q_stricmp(token, npc_name))
		{
			break;
		}
		SkipBracedSection(&p);
	}
	if (!p || G_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return;
	}

	while (true)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0] || !Q_stricmp(token, "}"))
		{
			break;
		}
		const qboolean off = static_cast<qboolean>(!Q_stricmp(token, "surfOff"));
		if (off || !Q_stricmp(token, "surfOn"))
		{
			const char* value = nullptr;
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			char* list = off ? surf_off : surf_on;
			const int size = off ? off_size : on_size;
			if (list[0])
			{
				Q_strcat(list, size, ",");
			}
			Q_strcat(list, size, value);
			continue;
		}
		SkipRestOfLine(&p);
	}
	COM_EndParseSession();
}

extern qboolean G_InitPlayerLookFromPlayer(gentity_t* ent);
extern qboolean G_IsPlayerStandIn(const gentity_t* ent, const char* type);
extern qboolean G_PlayerHasOwnCharacter();

qboolean NPC_ParseParms(const char* npc_name, gentity_t* npc)
{
	const char* value = nullptr;
	const char* p = nullptr;
	int n = 0;
	float f = 0.0f;
	char player_model[MAX_QPATH] = {};
	char customSkin[MAX_QPATH] = {};
	clientInfo_t* ci = &npc->client->clientInfo;
	renderInfo_t* ri = &npc->client->renderInfo;
	gNPCstats_t* stats = nullptr;
	qboolean md3_model = qtrue;
	char surfOff[1024] = { 0 };
	char surfOn[1024] = { 0 };
	qboolean parsing_player = qfalse;

	qboolean forced_rgb_saber_colours[MAX_SABERS][MAX_BLADES] = {
		{ qfalse, qfalse, qfalse, qfalse, qfalse, qfalse, qfalse, qfalse },
		{ qfalse, qfalse, qfalse, qfalse, qfalse, qfalse, qfalse, qfalse }
	};

	strcpy(customSkin, "default");
	if (!npc_name || !npc_name[0])
	{
		npc_name = "Player";
	}

	if (!npc->s.number && npc->client != nullptr)
	{
		//player, only want certain data
		parsing_player = qtrue;
	}

	if (npc->NPC)
	{
		stats = &npc->NPC->stats;

		if ((g_SerenityJediEngineMode->integer > 1 /*&& g_spskill->integer > 1*/) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0))
		{
			// fill in defaults
			stats->sex = SEX_MALE;
			stats->aggression = 5;
			stats->aim = 5;
			if (npc->client->NPC_class == CLASS_STORMTROOPER && (com_outcast && com_outcast->integer == 1))
			{
				stats->earshot = 1024;
			}
			else
			{
				stats->earshot = 2048;
			}
			stats->evasion = 5;
			stats->hfov = 140;
			stats->intelligence = 5;
			stats->move = 5;
			stats->reactions = 5;
			stats->vfov = 120;
			if (npc->client->NPC_class == CLASS_STORMTROOPER && (com_outcast && com_outcast->integer == 1))
			{
				stats->vigilance = 0.5f;
			}
			else
			{
				stats->vigilance = 1.0f;
			}
			if (npc->client->NPC_class == CLASS_STORMTROOPER && (com_outcast && com_outcast->integer == 1))
			{
				stats->visrange = 1024;
			}
			else
			{
				stats->visrange = 2048;
			}

			stats->health = 0;

			if (npc->client->ps.weapon == WP_SABER)
			{
				stats->moveType = MT_WALK;
			}
			else
			{
				stats->moveType = MT_RUNJUMP;
			}

			stats->yawSpeed = 190;
			stats->walkSpeed = 90;
			stats->runSpeed = 300;
			stats->acceleration = 25;
		}
		else
		{
			// fill in defaults
			stats->sex = SEX_MALE;
			stats->aggression = 3;
			stats->aim = 3;
			stats->earshot = 1024;
			stats->evasion = 3;
			stats->hfov = 90;
			stats->intelligence = 3;
			stats->move = 3;
			stats->reactions = 3;
			stats->vfov = 60;
			stats->vigilance = 0.1f;
			stats->visrange = 1024;
			if (g_entities[ENTITYNUM_WORLD].max_health && stats->visrange > g_entities[ENTITYNUM_WORLD].max_health)
			{
				stats->visrange = g_entities[ENTITYNUM_WORLD].max_health;
			}
			stats->health = 0;

			stats->yawSpeed = 90;
			stats->walkSpeed = 90;
			stats->runSpeed = 300;
			stats->acceleration = 15; //Increase/descrease speed this much per frame (20fps)
		}
	}
	else
	{
		stats = nullptr;
	}

	Q_strncpyz(ci->name, npc_name, sizeof ci->name);

	npc->playerModel = -1;

	//Set defaults
	ri->headModelName[0] = 0;
	ri->torsoModelName[0] = 0;
	ri->legsModelName[0] = 0;

	ri->headYawRangeLeft = 80;
	ri->headYawRangeRight = 80;
	ri->headPitchRangeUp = 45;
	ri->headPitchRangeDown = 45;
	ri->torsoYawRangeLeft = 60;
	ri->torsoYawRangeRight = 60;
	ri->torsoPitchRangeUp = 30;
	ri->torsoPitchRangeDown = 50;

	VectorCopy(playerMins, npc->mins);
	VectorCopy(playerMaxs, npc->maxs);
	npc->client->crouchheight = CROUCH_MAXS_2;
	npc->client->standheight = DEFAULT_MAXS_2;

	if (npc->client->NPC_class == CLASS_BOC)
	{
		npc->client->moveType = MT_RUNJUMP;
	}
	else
	{
		npc->client->moveType = MT_RUNJUMP;
	}

	npc->client->dismemberProbHead = 100;
	npc->client->dismemberProbArms = 100;
	npc->client->dismemberProbHands = 100;
	npc->client->dismemberProbWaist = 100;
	npc->client->dismemberProbLegs = 100;

	npc->s.modelScale[0] = npc->s.modelScale[1] = npc->s.modelScale[2] = 1.0f;

	// MD NPC attributes defaults
	npc->client->charDualPistols = 0;
	npc->client->charForceUser = 0;
	npc->client->charNoKnockback = 0;
	npc->client->charBeskar = 0;
	npc->client->charGunBash = 0;
	npc->client->charKOTORWeapons = 0;

	ri->customRGBA[0] = ri->customRGBA[1] = ri->customRGBA[2] = ri->customRGBA[3] = 0xFFu;

	if (!Q_stricmp("random", npc_name))
	{
		//Randomly assemble an NPC
		NPC_BuildRandom();
	}
	else
	{
		char* patch = nullptr;
		const char* token = nullptr;
		p = NPCParms;
		COM_BeginParseSession();
#ifdef _WIN32
#pragma region(NPC Stats)
#endif
		// look for the right NPC
		while (p)
		{
			token = COM_ParseExt(&p, qtrue);
			if (token[0] == 0)
			{
				COM_EndParseSession();
				return qfalse;
			}

			if (!Q_stricmp(token, npc_name))
			{
				break;
			}

			SkipBracedSection(&p);
		}
		if (!p)
		{
			COM_EndParseSession();
			return qfalse;
		}

		if (G_ParseLiteral(&p, "{"))
		{
			COM_EndParseSession();
			return qfalse;
		}

		// SJE: whether this file names a second saber (a new first saber without one drops one left from before)
		bool parsed_saber2 = false;
		// parse the NPC info block
		while (true)
		{
			char sound[MAX_QPATH] = {};
			token = COM_ParseExt(&p, qtrue);
			if (!token[0])
			{
				gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", npc_name);
				COM_EndParseSession();
				return qfalse;
			}

			if (!Q_stricmp(token, "}"))
			{
				break;
			}
			//===MODEL PROPERTIES===========================================================
			// custom color
			if (!Q_stricmp(token, "customRGBA"))
			{
				// TODO: Put these into functions, damn it! They're too big!

				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp(value, "random"))
				{
					ri->customRGBA[0] = Q_irand(0, 255);
					ri->customRGBA[1] = Q_irand(0, 255);
					ri->customRGBA[2] = Q_irand(0, 255);
					ri->customRGBA[3] = 255;
				}
				else if (!Q_stricmp(value, "random1"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 5))
					{
					default:
					case 0:
						ri->customRGBA[0] = 127;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 255;
						break;
					case 1:
						ri->customRGBA[0] = 177;
						ri->customRGBA[1] = 29;
						ri->customRGBA[2] = 13;
						break;
					case 2:
						ri->customRGBA[0] = 47;
						ri->customRGBA[1] = 90;
						ri->customRGBA[2] = 40;
						break;
					case 3:
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 4:
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 5:
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 199;
						ri->customRGBA[2] = 14;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_hf"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //red1
						ri->customRGBA[0] = 165;
						ri->customRGBA[1] = 48;
						ri->customRGBA[2] = 21;
						break;
					case 1: //yellow1
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 230;
						ri->customRGBA[2] = 132;
						break;
					case 2: //bluegray
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 3: //pink
						ri->customRGBA[0] = 233;
						ri->customRGBA[1] = 183;
						ri->customRGBA[2] = 208;
						break;
					case 4: //lt blue
						ri->customRGBA[0] = 161;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 240;
						break;
					case 5: //blue
						ri->customRGBA[0] = 101;
						ri->customRGBA[1] = 159;
						ri->customRGBA[2] = 255;
						break;
					case 6: //orange
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 157;
						ri->customRGBA[2] = 114;
						break;
					case 7: //violet
						ri->customRGBA[0] = 216;
						ri->customRGBA[1] = 160;
						ri->customRGBA[2] = 255;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_hm"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //yellow
						ri->customRGBA[0] = 252;
						ri->customRGBA[1] = 243;
						ri->customRGBA[2] = 180;
						break;
					case 1: //blue
						ri->customRGBA[0] = 69;
						ri->customRGBA[1] = 109;
						ri->customRGBA[2] = 255;
						break;
					case 2: //gold
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 197;
						ri->customRGBA[2] = 73;
						break;
					case 3: //orange
						ri->customRGBA[0] = 178;
						ri->customRGBA[1] = 78;
						ri->customRGBA[2] = 18;
						break;
					case 4: //bluegreen
						ri->customRGBA[0] = 112;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 161;
						break;
					case 5: //blue2
						ri->customRGBA[0] = 123;
						ri->customRGBA[1] = 182;
						ri->customRGBA[2] = 255;
						break;
					case 6: //green2
						ri->customRGBA[0] = 0;
						ri->customRGBA[1] = 88;
						ri->customRGBA[2] = 105;
						break;
					case 7: //violet
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 0;
						ri->customRGBA[2] = 0;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_kdm"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 8))
					{
					default:
					case 0: //blue
						ri->customRGBA[0] = 85;
						ri->customRGBA[1] = 120;
						ri->customRGBA[2] = 255;
						break;
					case 1: //violet
						ri->customRGBA[0] = 173;
						ri->customRGBA[1] = 142;
						ri->customRGBA[2] = 219;
						break;
					case 2: //brown1
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 197;
						ri->customRGBA[2] = 73;
						break;
					case 3: //orange
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 4: //gold
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 199;
						ri->customRGBA[2] = 14;
						break;
					case 5: //blue2
						ri->customRGBA[0] = 68;
						ri->customRGBA[1] = 194;
						ri->customRGBA[2] = 217;
						break;
					case 6: //red1
						ri->customRGBA[0] = 170;
						ri->customRGBA[1] = 3;
						ri->customRGBA[2] = 30;
						break;
					case 7: //yellow1
						ri->customRGBA[0] = 225;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 144;
						break;
					case 8: //violet2
						ri->customRGBA[0] = 167;
						ri->customRGBA[1] = 202;
						ri->customRGBA[2] = 255;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_rm"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 8))
					{
					default:
					case 0: //blue
						ri->customRGBA[0] = 127;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 255;
						break;
					case 1: //green1
						ri->customRGBA[0] = 208;
						ri->customRGBA[1] = 249;
						ri->customRGBA[2] = 85;
						break;
					case 2: //blue2
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 3: //gold
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 4: //gold
						ri->customRGBA[0] = 224;
						ri->customRGBA[1] = 171;
						ri->customRGBA[2] = 44;
						break;
					case 5: //green2
						ri->customRGBA[0] = 49;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 131;
						break;
					case 6: //red1
						ri->customRGBA[0] = 163;
						ri->customRGBA[1] = 79;
						ri->customRGBA[2] = 17;
						break;
					case 7: //violet2
						ri->customRGBA[0] = 148;
						ri->customRGBA[1] = 104;
						ri->customRGBA[2] = 228;
						break;
					case 8: //green3
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 136;
						ri->customRGBA[2] = 0;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_tf"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 5))
					{
					default:
					case 0: //green1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 235;
						ri->customRGBA[2] = 100;
						break;
					case 1: //blue1
						ri->customRGBA[0] = 62;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 255;
						break;
					case 2: //red1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 110;
						ri->customRGBA[2] = 120;
						break;
					case 3: //purple
						ri->customRGBA[0] = 180;
						ri->customRGBA[1] = 150;
						ri->customRGBA[2] = 255;
						break;
					case 4: //flesh
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 200;
						ri->customRGBA[2] = 212;
						break;
					case 5: //base
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 255;
						ri->customRGBA[2] = 255;
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_zf"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //red1
						ri->customRGBA[0] = 204;
						ri->customRGBA[1] = 19;
						ri->customRGBA[2] = 21;
						break;
					case 1: //orange1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 107;
						ri->customRGBA[2] = 40;
						break;
					case 2: //pink1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 148;
						ri->customRGBA[2] = 155;
						break;
					case 3: //gold
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 164;
						ri->customRGBA[2] = 59;
						break;
					case 4: //violet1
						ri->customRGBA[0] = 216;
						ri->customRGBA[1] = 160;
						ri->customRGBA[2] = 255;
						break;
					case 5: //blue1
						ri->customRGBA[0] = 101;
						ri->customRGBA[1] = 159;
						ri->customRGBA[2] = 255;
						break;
					case 6: //blue2
						ri->customRGBA[0] = 161;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 240;
						break;
					case 7: //blue3
						ri->customRGBA[0] = 37;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 181;
						break;
					}
				}
				else
				{
					ri->customRGBA[0] = atoi(value);

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[1] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[2] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[3] = n;
				}
				continue;
			}

			// headmodel
			if (!Q_stricmp(token, "headmodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp("none", value))
				{
					ri->headModelName[0] = '\0';
					//Zero the head clamp range so the torso & legs don't lag behind
					ri->headYawRangeLeft =
						ri->headYawRangeRight =
						ri->headPitchRangeUp =
						ri->headPitchRangeDown = 0;
				}
				else
				{
					Q_strncpyz(ri->headModelName, value, sizeof ri->headModelName);
				}
				continue;
			}

			// torsomodel
			if (!Q_stricmp(token, "torsomodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp("none", value))
				{
					ri->torsoModelName[0] = '\0';
					//Zero the torso clamp range so the legs don't lag behind
					ri->torsoYawRangeLeft =
						ri->torsoYawRangeRight =
						ri->torsoPitchRangeUp =
						ri->torsoPitchRangeDown = 0;
				}
				else
				{
					Q_strncpyz(ri->torsoModelName, value, sizeof ri->torsoModelName);
				}
				continue;
			}

			// legsmodel
			if (!Q_stricmp(token, "legsmodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				Q_strncpyz(ri->legsModelName, value, sizeof ri->legsModelName);
				//Need to do this here to get the right index
				ci->animFileIndex = G_ParseAnimFileSet(ri->legsModelName);
				continue;
			}

			// playerModel
			if (!Q_stricmp(token, "playerModel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				Q_strncpyz(player_model, value, sizeof player_model);
				md3_model = qfalse;
				continue;
			}

			// customSkin
			if (!Q_stricmp(token, "customSkin"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				Q_strncpyz(customSkin, value, sizeof customSkin);
				continue;
			}

			// surfOff
			if (!Q_stricmp(token, "surfOff"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (surfOff[0])
				{
					Q_strcat(surfOff, sizeof surfOff, ",");
					Q_strcat(surfOff, sizeof surfOff, value);
				}
				else
				{
					Q_strncpyz(surfOff, value, sizeof surfOff);
				}
				continue;
			}

			// surfOn
			if (!Q_stricmp(token, "surfOn"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (surfOn[0])
				{
					Q_strcat(surfOn, sizeof surfOn, ",");
					Q_strcat(surfOn, sizeof surfOn, value);
				}
				else
				{
					Q_strncpyz(surfOn, value, sizeof surfOn);
				}
				continue;
			}

			//headYawRangeLeft
			if (!Q_stricmp(token, "headYawRangeLeft"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->headYawRangeLeft = n;
				continue;
			}

			//headYawRangeRight
			if (!Q_stricmp(token, "headYawRangeRight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->headYawRangeRight = n;
				continue;
			}

			//headPitchRangeUp
			if (!Q_stricmp(token, "headPitchRangeUp"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->headPitchRangeUp = n;
				continue;
			}

			//headPitchRangeDown
			if (!Q_stricmp(token, "headPitchRangeDown"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->headPitchRangeDown = n;
				continue;
			}

			//torsoYawRangeLeft
			if (!Q_stricmp(token, "torsoYawRangeLeft"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->torsoYawRangeLeft = n;
				continue;
			}

			//torsoYawRangeRight
			if (!Q_stricmp(token, "torsoYawRangeRight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->torsoYawRangeRight = n;
				continue;
			}

			//torsoPitchRangeUp
			if (!Q_stricmp(token, "torsoPitchRangeUp"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->torsoPitchRangeUp = n;
				continue;
			}

			//torsoPitchRangeDown
			if (!Q_stricmp(token, "torsoPitchRangeDown"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				ri->torsoPitchRangeDown = n;
				continue;
			}

			// Uniform XYZ scale
			if (!Q_stricmp(token, "scale"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[0] = npc->s.modelScale[1] = npc->s.modelScale[2] = n / 100.0f;
				}
				continue;
			}

			//X scale
			if (!Q_stricmp(token, "scaleX"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[0] = n / 100.0f;
				}
				continue;
			}

			//Y scale
			if (!Q_stricmp(token, "scaleY"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[1] = n / 100.0f;
				}
				continue;
			}

			//Z scale
			if (!Q_stricmp(token, "scaleZ"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[2] = n / 100.0f;
				}
				continue;
			}

			//===AI STATS=====================================================================
			if (!parsing_player)
			{
				// aggression
				if (!Q_stricmp(token, "aggression"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->aggression = n;
					}
					continue;
				}

				// aim
				if (!Q_stricmp(token, "aim"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->aim = n;
					}
					continue;
				}

				// earshot
				if (!Q_stricmp(token, "earshot"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->earshot = f;
					}
					continue;
				}

				// evasion
				if (!Q_stricmp(token, "evasion"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->evasion = n;
					}
					continue;
				}

				// hfov
				if (!Q_stricmp(token, "hfov"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 180)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->hfov = n; // / 2;	//FIXME: Why was this being done?!
					}
					continue;
				}

				// intelligence
				if (!Q_stricmp(token, "intelligence"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->intelligence = n;
					}
					continue;
				}

				// move
				if (!Q_stricmp(token, "move"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->move = n;
					}
					continue;
				}

				// reactions
				if (!Q_stricmp(token, "reactions"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->reactions = n;
					}
					continue;
				}

				// shootDistance
				if (!Q_stricmp(token, "shootDistance"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->shootDistance = f;
					}
					continue;
				}

				// vfov
				if (!Q_stricmp(token, "vfov"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 2 || n > 360)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->vfov = n / 2;
					}
					continue;
				}

				// vigilance
				if (!Q_stricmp(token, "vigilance"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->vigilance = f;
					}
					continue;
				}

				// visrange
				if (!Q_stricmp(token, "visrange"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->visrange = f;
						if (g_entities[ENTITYNUM_WORLD].max_health && stats->visrange > g_entities[ENTITYNUM_WORLD].
							max_health)
						{
							stats->visrange = g_entities[ENTITYNUM_WORLD].max_health;
						}
					}
					continue;
				}

				// rank
				if (!Q_stricmp(token, "rank"))
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					if (npc->NPC)
					{
						npc->NPC->rank = TranslateRankName(value);
					}
					continue;
				}
			}

			// health
			if (!Q_stricmp(token, "health"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					stats->health = n;
				}
				else if (parsing_player)
				{
					npc->client->ps.stats[STAT_MAX_HEALTH] = npc->client->pers.maxHealth = npc->max_health = n;
				}
				continue;
			}

			// fullName
			if (!Q_stricmp(token, "fullName"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->fullName = G_NewString(value);
				continue;
			}

			// playerTeam
			if (!Q_stricmp(token, "playerTeam")
				/*&& (NPC != player || (NPC == player && g_allowAlignmentChange->integer))*/)
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->playerTeam = static_cast<team_t>(GetIDForString(TeamTable, value));
				continue;
			}

			if (!Q_stricmp(token, "friendlyfaction"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->friendlyfaction = static_cast<faction_t>(GetIDForString(FactionTable, value));
				continue;
			}

			// enemyTeam
			if (!Q_stricmp(token, "enemyTeam")
				/*&& (NPC != player || (NPC == player && g_allowAlignmentChange->integer))*/)
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->enemyTeam = static_cast<team_t>(GetIDForString(TeamTable, value));
				continue;
			}

			if (!Q_stricmp(token, "enemyfaction"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->enemyfaction = static_cast<faction_t>(GetIDForString(FactionTable, value));
				continue;
			}

			if (!Q_stricmp(token, "animationstyle"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->animationstyle = static_cast<Animationstyles_t>(GetIDForString(AnimationstylesTable, value));
				npc->client->parsedAnimationStyle = npc->client->animationstyle; // the model's own style (the player keeps it, G_PlayerAnimationStyleFor)
				continue;
			}

			// class
			if (!Q_stricmp(token, "class"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->client->NPC_class = static_cast<class_t>(GetIDForString(ClassTable, value));

				// No md3's for vehicles.
				if (npc->client->NPC_class == CLASS_VEHICLE)
				{
					if (!npc->m_pVehicle)
					{
						//you didn't spawn this guy right!
						Com_Printf(
							S_COLOR_RED
							"ERROR: Tried to spawn a vehicle NPC (%s) without using NPC_Vehicle or 'NPC spawn vehicle <vehiclename>'!!!  Bad, bad, bad!  Shame on you!\n",
							npc_name);
						COM_EndParseSession();
						return qfalse;
					}
					md3_model = qfalse;
				}

				continue;
			}

			// dismemberment probability for head
			if (!Q_stricmp(token, "dismemberProbHead"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbHead = n;
				}
				continue;
			}

			// dismemberment probability for arms
			if (!Q_stricmp(token, "dismemberProbArms"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbArms = n;
				}
				continue;
			}

			// dismemberment probability for hands
			if (!Q_stricmp(token, "dismemberProbHands"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbHands = n;
				}
				continue;
			}

			// dismemberment probability for waist
			if (!Q_stricmp(token, "dismemberProbWaist"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbWaist = n;
				}
				continue;
			}

			// dismemberment probability for legs
			if (!Q_stricmp(token, "dismemberProbLegs"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbLegs = n;
				}
				continue;
			}

			//===MOVEMENT STATS============================================================

			if (!Q_stricmp(token, "width"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

				npc->mins[0] = npc->mins[1] = -n;
				npc->maxs[0] = npc->maxs[1] = n;
				continue;
			}

			if (!Q_stricmp(token, "height"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

				if (npc->client->NPC_class == CLASS_VEHICLE
					&& npc->m_pVehicle
					&& npc->m_pVehicle->m_pVehicleInfo
					&& npc->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
				{
					//a flying vehicle's origin must be centered in bbox
					npc->maxs[2] = npc->client->standheight = n / 2.0f;
					npc->mins[2] = -npc->maxs[2];
					npc->s.origin[2] += DEFAULT_MINS_2 - npc->mins[2] + 0.125f;
					VectorCopy(npc->s.origin, npc->client->ps.origin);
					VectorCopy(npc->s.origin, npc->currentOrigin);
					G_SetOrigin(npc, npc->s.origin);
					gi.linkentity(npc);
				}
				else
				{
					npc->mins[2] = DEFAULT_MINS_2; //Cannot change
					npc->maxs[2] = npc->client->standheight = n + DEFAULT_MINS_2;
				}
				npc->s.radius = n;
				continue;
			}

			if (!Q_stricmp(token, "crouchheight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

				npc->client->crouchheight = n + DEFAULT_MINS_2;
				continue;
			}

			if (!parsing_player)
			{
				if (!Q_stricmp(token, "movetype"))
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}

					npc->client->moveType = static_cast<movetype_t>(MoveTypeNameToEnum(value));
					continue;
				}

				// yawSpeed
				if (!Q_stricmp(token, "yawSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n <= 0)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->yawSpeed = static_cast<float>(n);
					}
					continue;
				}

				// walkSpeed
				if (!Q_stricmp(token, "walkSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->walkSpeed = n;
					}
					continue;
				}

				//runSpeed
				if (!Q_stricmp(token, "runSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->runSpeed = n;
					}
					continue;
				}

				//acceleration
				if (!Q_stricmp(token, "acceleration"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						stats->acceleration = n;
					}
					continue;
				}

				//sex
				if (!Q_stricmp(token, "sex"))
				{
					if (COM_ParseString(&p, &value))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (value[0] == 'm')
					{
						//male
						stats->sex = SEX_MALE;
					}
					else if (value[0] == 'n')
					{
						//neutral
						stats->sex = SEX_NEUTRAL;
					}
					else if (value[0] == 'a')
					{
						//asexual?
						stats->sex = SEX_NEUTRAL;
					}
					else if (value[0] == 'f')
					{
						//female
						stats->sex = SEX_FEMALE;
					}
					else if (value[0] == 's')
					{
						//shemale?
						stats->sex = SEX_SHEMALE;
					}
					else if (value[0] == 'h')
					{
						//hermaphrodite?
						stats->sex = SEX_SHEMALE;
					}
					else if (value[0] == 't')
					{
						//transsexual/transvestite?
						stats->sex = SEX_SHEMALE;
					}
					continue;
				}
				//===MISC===============================================================================
				// default behavior
				if (!Q_stricmp(token, "behavior"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < BS_DEFAULT || n >= NUM_BSTATES)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
						continue;
					}
					if (npc->NPC)
					{
						npc->NPC->defaultBehavior = static_cast<bState_t>(n);
					}
					continue;
				}
			}

			// snd
			if (!Q_stricmp(token, "snd"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->svFlags & SVF_NO_BASIC_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
					ci->customBasicSoundDir = G_NewString(sound);
				}
				continue;
			}

			// sndcombat
			if (!Q_stricmp(token, "sndcombat"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->svFlags & SVF_NO_COMBAT_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
					ci->customCombatSoundDir = G_NewString(sound);
				}
				continue;
			}

			// sndextra
			if (!Q_stricmp(token, "sndextra"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->svFlags & SVF_NO_EXTRA_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
					ci->customExtraSoundDir = G_NewString(sound);
				}
				continue;
			}

			// sndjedi
			if (!Q_stricmp(token, "sndjedi"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->svFlags & SVF_NO_EXTRA_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
					ci->customJediSoundDir = G_NewString(sound);
				}
				continue;
			}

			//New NPC/jedi stats:
			//starting weapon
			if (!Q_stricmp(token, "weapon"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				//FIXME: need to precache the weapon, too?  (in above func)
				int weap = GetIDForString(WPTable, value);
				if (weap >= WP_NONE && weap < WP_NUM_WEAPONS)
				{
					npc->client->ps.weapon = weap;
					npc->client->ps.weapons[weap] = 1;
					if (weap > WP_NONE)
					{
						RegisterItem(FindItemForWeapon(static_cast<weapon_t>(weap))); //precache the weapon
						npc->client->ps.ammo[weaponData[weap].ammoIndex] = ammoData[weaponData[weap].ammoIndex].max;
					}
				}
				continue;
			}

			if (!parsing_player)
			{
				//alt_fire
				if (!Q_stricmp(token, "altFire"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (npc->NPC)
					{
						if (n != 0)
						{
							npc->NPC->scriptFlags |= SCF_ALT_FIRE;
						}
					}
					continue;
				}
				if (!Q_stricmp(token, "alt_fire"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (npc->NPC)
					{
						if (n != 0)
						{
							npc->NPC->scriptFlags |= SCF_ALT_FIRE;
						}
					}
					continue;
				}
				//Other unique behaviors/numbers that are currently hardcoded?
			}

			//force powers
			const int fp = GetIDForString(FPTable, token);
			if (fp >= FP_FIRST && fp < NUM_FORCE_POWERS)
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//FIXME: need to precache the fx, too?  (in above func)
				//cap
				if (n > 5)
				{
					n = 5;
				}
				else if (n < 0)
				{
					n = 0;
				}
				if (n)
				{
					//set
					npc->client->ps.forcePowersKnown |= 1 << fp;
				}
				else
				{
					//clear
					npc->client->ps.forcePowersKnown &= ~(1 << fp);
				}
				npc->client->ps.forcePowerLevel[fp] = n;
				continue;
			}

			//max force power
			if (!Q_stricmp(token, "forcePowerMax"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.forcePowerMax = n;
				continue;
			}

			if (!Q_stricmp(token, "BlockPointsMax"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.blockPointsMax = n;
				continue;
			}

			//force regen rate - default is 100ms
			if (!Q_stricmp(token, "forceRegenRate"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.forcePowerRegenRate = n;
				continue;
			}

			if (!Q_stricmp(token, "BlockPointRegenRate"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.BlockPointRegenRate = n;
				continue;
			}

			//force regen amount - default is 1 (points per second)
			if (!Q_stricmp(token, "forceRegenAmount"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.forcePowerRegenAmount = n;
				continue;
			}

			if (!Q_stricmp(token, "BlockPointRegenAmount"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.BlockPointRegenAmount = n;
				continue;
			}

			if (!Q_stricmp(token, "dualPistols"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charDualPistols = 1;
				continue;
			}

			if (!Q_stricmp(token, "forceUser"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charForceUser = 1;
				continue;
			}

			if (!Q_stricmp(token, "noKnockback"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charNoKnockback = 1;
				continue;
			}

			if (!Q_stricmp(token, "beskar"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charBeskar = 1;
				continue;
			}

			if (!Q_stricmp(token, "gunBash"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charGunBash = 1;
				continue;
			}

			if (!Q_stricmp(token, "kotorWeapons"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->charKOTORWeapons = 1;
				continue;
			}

			//have a sabers.cfg and just name your saber in your NPCs.cfg/ICARUS script
			//saber name
			if (!Q_stricmp(token, "saber"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				const char* saber_name = G_NewString(value);
				WP_SaberParseParms(saber_name, &npc->client->ps.saber[0]);
				// SJE: a new first saber from this file - a second saber left from the character before goes, unless this file
				// names its own (a script changing the player from Ahsoka to Dooku: Dooku held her second saber). A new NPC
				// has none to drop.
				if (!parsed_saber2 && npc->client->ps.dualSabers)
				{
					WP_RemoveSecondSaber(npc, 1);
				}
				//if it requires a specific style, make sure we know how to use it
				if (npc->client->ps.saber[0].stylesLearned)
				{
					npc->client->ps.saberStylesKnown |= npc->client->ps.saber[0].stylesLearned;
				}
				if (npc->client->ps.saber[0].singleBladeStyle)
				{
					npc->client->ps.saberStylesKnown |= npc->client->ps.saber[0].singleBladeStyle;
				}
				continue;
			}

			//second saber name
			if (!Q_stricmp(token, "saber2"))
			{
				parsed_saber2 = true;	// SJE
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!(npc->client->ps.saber[0].saberFlags & SFL_TWO_HANDED))
				{
					//can't use a second saber if first one is a two-handed saber...?
					const char* saber_name = G_NewString(value);
					WP_SaberParseParms(saber_name, &npc->client->ps.saber[1]);
					if (npc->client->ps.saber[1].stylesLearned)
					{
						npc->client->ps.saberStylesKnown |= npc->client->ps.saber[1].stylesLearned;
					}
					if (npc->client->ps.saber[1].singleBladeStyle)
					{
						npc->client->ps.saberStylesKnown |= npc->client->ps.saber[1].singleBladeStyle;
					}
					if (npc->client->ps.saber[1].saberFlags & SFL_TWO_HANDED)
					{
						//tsk tsk, can't use a twoHanded saber as second saber
						WP_RemoveSaber(npc, 1);
					}
					else
					{
						npc->client->ps.dualSabers = qtrue;
					}
				}
				continue;
			}

			// saberColor
			if (!Q_stricmpn(token, "saberColor", 10))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 10)
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					const saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						if (!forced_rgb_saber_colours[0][n])
						{
							npc->client->ps.saber[0].blade[n].color = color;
						}
					}
				}
				else if (strlen(token) == 11)
				{
					const int index = atoi(&token[10]) - 1;
					if (index > 7 || index < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColor '%s' in %s\n", token, npc_name);
						continue;
					}
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					if (!forced_rgb_saber_colours[0][index])
					{
						npc->client->ps.saber[0].blade[index].color = TranslateSaberColor(value);
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColor '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Color", 11))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 11)
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					const saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						if (!forced_rgb_saber_colours[1][n])
						{
							npc->client->ps.saber[1].blade[n].color = color;
						}
					}
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Color '%s' in %s\n", token, npc_name);
						continue;
					}
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					if (!forced_rgb_saber_colours[1][n])
					{
						npc->client->ps.saber[1].blade[n].color = TranslateSaberColor(value);
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Color '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			// saberColor
			if (!Q_stricmpn(token, "saberColorRGB", 13))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 13)
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					const saber_colors_t color = TranslateSaberColor(value);
					forced_rgb_saber_colours[0][0] = qtrue;
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].color = color;
					}
				}
				else if (strlen(token) == 14)
				{
					const int index = atoi(&token[13]) - 1;
					if (index > 7 || index < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColorRGB '%s' in %s\n", token, npc_name);
						continue;
					}
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					forced_rgb_saber_colours[0][index] = qtrue;
					npc->client->ps.saber[0].blade[index].color = TranslateSaberColor(value);
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColorRGB '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2ColorRGB", 14))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 14)
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					forced_rgb_saber_colours[1][0] = qtrue;
					const saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].color = color;
					}
				}
				else if (strlen(token) == 15)
				{
					n = atoi(&token[14]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2ColorRGB '%s' in %s\n", token, npc_name);
						continue;
					}
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					forced_rgb_saber_colours[1][n] = qtrue;
					npc->client->ps.saber[1].blade[n].color = TranslateSaberColor(value);
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2ColorRGB '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			//saber length
			if (!Q_stricmpn(token, "saberLength", 11))
			{
				if (strlen(token) == 11)
				{
					n = -1;
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberLength '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberLength '%s' in %s\n", token, npc_name);
					continue;
				}

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}

				if (n == -1) //do them all
				{
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].lengthMax = f;
					}
				}
				else //just one
				{
					npc->client->ps.saber[0].blade[n].lengthMax = f;
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Length", 12))
			{
				if (strlen(token) == 12)
				{
					n = -1;
				}
				else if (strlen(token) == 13)
				{
					n = atoi(&token[12]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Length '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Length '%s' in %s\n", token, npc_name);
					continue;
				}

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}

				if (n == -1) //do them all
				{
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].lengthMax = f;
					}
				}
				else //just one
				{
					npc->client->ps.saber[1].blade[n].lengthMax = f;
				}
				continue;
			}

			//saber radius
			if (!Q_stricmpn(token, "saberRadius", 11))
			{
				if (strlen(token) == 11)
				{
					n = -1;
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberRadius '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberRadius '%s' in %s\n", token, npc_name);
					continue;
				}

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}

				if (n == -1)
				{
					//NOTE: this fills in the rest of the blades with the same length by default
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].radius = f;
					}
				}
				else
				{
					npc->client->ps.saber[0].blade[n].radius = f;
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Radius", 12))
			{
				if (strlen(token) == 12)
				{
					n = -1;
				}
				else if (strlen(token) == 13)
				{
					n = atoi(&token[12]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Radius '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Radius '%s' in %s\n", token, npc_name);
					continue;
				}

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}

				if (n == -1)
				{
					//NOTE: this fills in the rest of the blades with the same length by default
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].radius = f;
					}
				}
				else
				{
					npc->client->ps.saber[1].blade[n].radius = f;
				}
				continue;
			}

			//ADD:
			//saber sounds (on, off, loop)
			//loop sound (like Vader's breathing or droid bleeps, etc.)

			//starting saber style
			if (!Q_stricmp(token, "saberStyle"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (n > SS_BLASTER) // SS_BLASTER
				{
					n = SS_BLASTER;
				}
				else if (n < SS_FAST)
				{
					n = SS_FAST;
				}
				if (n)
				{
					//set
					npc->client->ps.saberStylesKnown |= 1 << n;
				}
				else
				{
					//clear
					npc->client->ps.saberStylesKnown &= ~(1 << n);
				}
				npc->client->ps.saberAnimLevel = n;
				if (parsing_player)
				{
					cg.saberAnimLevelPending = n;
				}
				continue;
			}

			if (!parsing_player)
			{
				gi.Printf("WARNING: unknown keyword '%s' while parsing '%s'\n", token, npc_name);
			}
			SkipRestOfLine(&p);
		}
#ifdef _WIN32
#pragma endregion
#endif
		COM_EndParseSession();
	}

	ci->infoValid = qfalse;

	/*
	Ghoul2 Insert Start
	*/
	if (!md3_model)
	{
		npc->weaponModel[0] = -1;
		if (Q_stricmp("player", player_model) == 0)
		{
			// a force projection and a scene's figure for the player are the player exactly as he looks now (he may have
			// changed character in game, the cvars only hold the one chosen for a new game); otherwise set the model
			// from the console cvars
			if (npc->client->NPC_class != CLASS_PROJECTION
				&& !(G_IsPlayerStandIn(npc, npc_name) && G_PlayerHasOwnCharacter()) || !G_InitPlayerLookFromPlayer(npc))
			{
				G_InitPlayerFromCvars(npc);
			}
			//now set the weapon, etc.
			G_MatchPlayerWeapon(npc);
			//NPC->NPC->aiFlags |= NPCAI_MATCHPLAYERWEAPON;//FIXME: may not always want this
		}
		else
		{
			//do a normal model load
			// If this is a vehicle, set the model name from the vehicle type array.
			if (npc->client->NPC_class == CLASS_VEHICLE)
			{
				const int i_veh_index = BG_VehicleGetIndex(npc->NPC_type);
				strcpy(customSkin, "default"); // Ignore any custom skin that may have come from the NPC File
				Q_strncpyz(player_model, g_vehicleInfo[i_veh_index].model, sizeof player_model);
				if (g_vehicleInfo[i_veh_index].skin && g_vehicleInfo[i_veh_index].skin[0])
				{
					bool force_skin = false;

					// Iterate Over All Possible Skins
					//---------------------------------
					ratl::vector_vs<hstring, 15> skinarray;
					ratl::string_vs<256> skins(g_vehicleInfo[i_veh_index].skin);
					for (ratl::string_vs<256>::tokenizer i = skins.begin("|"); i != skins.end(); i++)
					{
						if (npc->soundSet && npc->soundSet[0] && Q_stricmp(*i, npc->soundSet) == 0)
						{
							force_skin = true;
						}
						skinarray.push_back(*i);
					}

					// Soundset Is The Designer Set Way To Supply A Skin
					//---------------------------------------------------
					if (force_skin)
					{
						Q_strncpyz(customSkin, npc->soundSet, sizeof customSkin);
					}

					// Otherwise Choose A Random Skin
					//--------------------------------
					else
					{
						if (npc->soundSet && npc->soundSet[0])
						{
							gi.Printf(S_COLOR_RED"WARNING: Unable to use skin (%s)", npc->soundSet);
						}
						Q_strncpyz(customSkin, *skinarray[Q_irand(0, skinarray.size() - 1)], sizeof customSkin);
					}
					if (npc->soundSet && gi.bIsFromZone(npc->soundSet, TAG_G_ALLOC))
					{
						gi.Free(npc->soundSet);
					}
					npc->soundSet = nullptr; // clear the pointer
				}
			}

			g_set_g2_player_model(npc, player_model, customSkin, surfOff, surfOn);
			if (G_IsPlayerStandIn(npc, npc_name) && G_PlayerHasOwnCharacter())
			{
				// (Jedi Outcast's scenes: "kyle" / "kylejk2" is the player there, g_client.cpp)
				G_InitPlayerLookFromPlayer(npc);
			}
		}
	}
	/*
	Ghoul2 Insert End
	*/
	if (NPCsPrecached)
	{
		//Spawning in after initial precache, our models are precached, we just need to set our clientInfo
		CG_RegisterClientModels(npc->s.number);
		CG_RegisterNPCCustomSounds(ci);
	}

	return qtrue;
}

void NPC_LoadParms(void)
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off the stack (static storage) to avoid excessive stack usage.
	static char npc_extension_list_buf[16384];

	// Set where to store the first concatenated NPC definition.
	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/npcs.
	const int file_cnt = gi.FS_GetFileList("ext_data/npcs", ".npc",
		npc_extension_list_buf, sizeof(npc_extension_list_buf));

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		// Current filename length.
		npc_ext_fn_len = static_cast<int>(strlen(hold_char));

		// Read the .npc file into buffer (engine allocates buffer).
		int len = gi.FS_ReadFile(va("ext_data/npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer));

		if (len == -1)
		{
			// Failed to read this NPC file; log and continue.
			gi.Printf("NPC_LoadParms: error reading file %s\n", hold_char);
		}
		else
		{
			// If previous file ended with '}', ensure it is token-separated.
			if (totallen > 0 && *(marker - 1) == '}')
			{
				if (totallen + 1 >= MAX_NPC_DATA_SIZE)
				{
					G_Error("NPC_LoadParms: ran out of space while inserting separator before %s\n"
						"(you must make the .npc files smaller)", hold_char);
				}

				strcat(marker, " ");
				totallen++;
				marker++;
			}

			// Compress the loaded buffer in-place.
			len = COM_Compress(buffer);

			// Ensure we have enough space in NPCParms for this file.
			if (totallen + len >= MAX_NPC_DATA_SIZE)
			{
				G_Error("NPC_LoadParms: ran out of space before reading %s\n"
					"(you must make the .npc files smaller)", hold_char);
			}

			// Append compressed data to the NPCParms buffer.
			strcat(marker, buffer);

			// Free the file buffer allocated by FS_ReadFile.
			gi.FS_FreeFile(buffer);

			// Advance marker and total length.
			totallen += len;
			marker += len;
		}
	}
}