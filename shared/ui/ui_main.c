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

/*
=======================================================================

USER INTERFACE MAIN

=======================================================================
*/

#include <algorithm>
#include <string>
#include <vector>

#include "server/exe_headers.h"
#include "q_profile.h"

#include "ui/ui_local.h"

#include "ui/menudef.h"

#include "ui/ui_shared.h"
#include "ui/ui_settings.h"
#include "ui/ui_pazaak.h"

#include "game/bg_public.h"
#include "game/anims.h"
#include "ui/md_previewstance.h"
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
extern int AnimTable_GetID(const char* name); // cgame/animtable.h: fast name -> id for the cfg parsers

#include "qcommon/stringed_ingame.h"
#include "qcommon/stv_version.h"
#include "qcommon/q_shared.h"
#if defined(_WIN32)
#include <corecrt.h>
#endif
#include <cstdint>
#include <cctype>
#include <qcommon/qcommon.h>
#include <client/client.h>
#include <qcommon/qfiles.h>
#include <search.h>
#include <ctime>
#include <game/statindex.h>
#include <game/weapons.h>
#include "ui/ui_public.h"
#include <sys/sys_public.h>
#include <qcommon/q_color.h>
#include <malloc.h>
#include <game/ghoul2_shared.h>
#include <client/keycodes.h>
#include <cmath>
#include <server/server.h>
#include <cstdlib>

#ifdef NEW_FEEDER
static int uiModelIndex = 0;
static int uiVariantIndex = 0;

extern qhandle_t mdBorder;
extern qhandle_t mdBorderSel;
extern qhandle_t mdBackground;

typedef enum {
	ERA_OLD_REPUBLIC,
	ERA_SITH_EMPIRE,
	ERA_REPUBLIC,
	ERA_SEPARATIST,
	ERA_REBELS,
	ERA_EMPIRE,
	ERA_RESISTANCE,
	ERA_FIRST_ORDER,
	TOTAL_ERAS,
} eraMD_t;
static int uiEra = 0;

#ifdef NEW_FEEDER_V1
stringID_table_t era_table[TOTAL_ERAS] = {
	ENUM2STRING(ERA_OLD_REPUBLIC),
	ENUM2STRING(ERA_SITH_EMPIRE),
	ENUM2STRING(ERA_REPUBLIC),
	ENUM2STRING(ERA_SEPARATIST),
	ENUM2STRING(ERA_REBELS),
	ENUM2STRING(ERA_EMPIRE),
	ENUM2STRING(ERA_RESISTANCE),
	ENUM2STRING(ERA_FIRST_ORDER),
};
#endif

static constexpr char* eraNames[TOTAL_ERAS]{
	"Old Republic",
	"Sith Empire",
	"Galactic Republic",
	"Separatist Alliance",
	"Rebel Alliance",
	"Galactic Empire",
	"Resistance",
	"First Order",
	//"TOTAL_ERA",
};

typedef struct {
	const char* name;
	const char* title;
	const char* icon;
	const char* npc;

	const char* model;
	const char* skin;

	const char* saber1;
	const char* saber2;

	const char* color1;
	const char* color2;

	int				style;
	int				styleBitFlag;

	eraMD_t			era;

	int 		    selectAnimation;
	int				plyAnimation; // Disabled as menu closes on selection
	int 		    npcAnimation; // Disabled as menu closes on selection

	const char* plySelectSound;
	const char* npcSelectSound;

	float		fov;
	const char* desc;

	bool		isSubDiv; // hasSubDiv
} charMD_t;

static constexpr charMD_t charMD[] = {
	//name								title									icon			npc								model					skin							saber1						saber2					color1			color2		style	sbFlag	era

	// Old Republic
	{ "Atris",							"[KOTOR]",								"",				"md_atris",						"atris",				"model_default",				"revan",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/atris/misc/anger2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ATRIS",						qfalse },
	{ "Atton Rand",						"[KOTOR]",								"",				"md_atton",						"atton",				"model_default",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/atton/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ATTON_RAND",					qfalse },
	{ "Bao Dur",						"[KOTOR]",								"",				"md_baodur",					"bao_dur",				"model_default",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bao/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_BAO_DUR",					qfalse },
	{ "Bastila Shan",					"[KOTOR]",								"",				"md_bastila",					"bastila",				"model_default",				"bastila_staff",			"",						"yellow",		"",			7,		128,	ERA_OLD_REPUBLIC,	BOTH_SABERSTAFF_STANCE,				BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bastila/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BASTILA_SHAN",				qfalse },
	{ "Bastila Shan",					"[KOTOR - Single Saber]",				"",				"md_bastila_single",			"bastila",				"model_default",				"bastila_single",			"",						"yellow",		"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bastila/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BASTILA_SHAN",				 qtrue },
	{ "Bastila Shan",					"[KOTOR - Hooded]",						"",				"md_bastila_robed",				"bastila",				"model_robe",					"bastila_staff",			"",						"yellow",		"",			7,		128,	ERA_OLD_REPUBLIC,	BOTH_SABERSTAFF_STANCE,				BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bastila/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BASTILA_SHAN",				 qtrue },
	{ "Bastila Shan",					"[KOTOR - Dark Jedi]",					"",				"md_bastila_dark",				"jedi_kotor_fem",		"model_bastila",				"bastila_staff",			"",						"red",			"",			7,		128,	ERA_OLD_REPUBLIC,	BOTH_SABERSTAFF_STANCE,				BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bastila/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BASTILA_SHAN",				 qtrue },
	{ "Canderous Ordo",					"[KOTOR]",								"",				"md_canderous",					"canderous",			"model_default",				"menu_wp_repeater_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/canderous/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CANDEROUS_ORDO",				qfalse },
	{ "Canderous Ordo",					"[KOTOR - Mandalorian Armor]",			"",				"md_canderous_armor",			"canderous_mando",		"model_default",				"menu_wp_repeater_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/canderous/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CANDEROUS_ORDO",				 qtrue },
	{ "Canderous Ordo",					"[KOTOR - Mandalorian Armor No Helmet]", "",			"md_canderous_armor_nh",		"canderous_mando",		"model_nohelmet",				"menu_wp_repeater_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/canderous/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CANDEROUS_ORDO",				 qtrue },
	{ "Canderous Ordo",					"[KOTOR - Mandalorian Armor Beard]",	"",				"md_canderous_armor_nh2",		"canderous_mando",		"model_nohelmet2",				"menu_wp_repeater_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/canderous/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CANDEROUS_ORDO",				 qtrue },
	{ "Carth Onasi",					"[KOTOR]",								"",				"md_carth",						"carth",				"model_default",				"menu_wp_clonepistol_kotor", "menu_wp_clonepistol_kotor", "",		"",			0,		0,		ERA_OLD_REPUBLIC,	BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CARTH_ONASI",				qfalse },
	{ "Dorak",							"[KOTOR]",								"",				"jedi_dorak",					"jedi_kotor",			"model_dorak",					"single_2",					"",						"purple",		"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dorak/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DORAK",						qfalse },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor",					"jedi_kotor",			"model_default_new",			"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/exile/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					qfalse },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor2",					"jedi_kotor",			"model_deadeye",				"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jediconsular/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor3",					"jedi_kotor",			"model_gerevick",				"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedimaster/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor4",					"jedi_kotor",			"model_marl",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedimaster/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor5",					"jedi_kotor",			"model_jedi1",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jediguardian/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor6",					"jedi_kotor",			"model_jedi2",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_tor/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor7",					"jedi_kotor",			"model_jedi3",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedisentinel/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor8",					"jedi_kotor",			"model_jedi4",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jediguardian/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Knight",					"[KOTOR]",								"",				"jedi_kotor9",					"jedi_kotor",			"model_twilek",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/twilek/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KOTOR",					 qtrue },
	{ "Jedi Warrior",					"[KOTOR]",								"",				"md_jedi_warrior",				"sith_eradicator",		"model_jedi",					"aayla",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jtguard/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_WARRIOR",				qfalse },
	{ "Jolee Bindo",					"[KOTOR]",								"",				"md_jolee",						"jolee_bindo",			"model_default",				"jolee",					"",						"green",		"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jolee/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JOLEE_BINDO",				qfalse },
	{ "Jolee Bindo",					"[KOTOR]",								"",				"jedi_jolee",					"jedi_kotor",			"model_jolee",					"jolee",					"",						"green",		"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jolee/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JOLEE_BINDO",				 qtrue },
	{ "Juhani",							"[KOTOR]",								"",				"md_juhani",					"juhani",				"model_default",				"juhani",					"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/juhani/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JUHANI",						qfalse },
	{ "Juhani",							"[KOTOR - Alternative]",				"",				"md_juhani_alt",				"juhani",				"model_alt",					"juhani",					"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/juhani/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JUHANI",						 qtrue },
	{ "Juhani",							"[KOTOR - Robed]",						"",				"md_juhani_jedir",				"jedi_kotor_fem",		"model_default",				"juhani",					"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/juhani/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JUHANI",						 qtrue },
	{ "Kao Cen Darach",					"[KOTOR]",								"",				"md_kao",						"jedi_tor",				"model_default",				"jolee",					"",						"green",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_tor/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KAO_CEN_DARACH",				qfalse },
	{ "Kreia",							"[KOTOR - Jedi]",						"",				"md_kreia",						"kreia",				"model_default",				"revan",					"",						"green",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kreia/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KREIA",						qfalse },
	{ "Meetra Surik",					"[KOTOR]",								"",				"md_meetra",					"meetra",				"model_default",				"jolee",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MEETRA_SURIK",				qfalse },
	{ "Meetra Surik",					"[KOTOR - Robed]",						"",				"md_meetra_robed",				"meetra",				"model_robed",					"jolee",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MEETRA_SURIK",				 qtrue },
	{ "Meetra Surik",					"[KOTOR - Hooded]",						"",				"md_meetra_hooded",				"meetra",				"model_hooded",					"jolee",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MEETRA_SURIK",				 qtrue },
	{ "Republic Officer",				"[KOTOR]",								"",				"md_officer_or",				"OR_officer",			"model_default",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_OFFICER",			qfalse },
	{ "Republic Officer",				"[KOTOR]",								"",				"md_officer2_or",				"OR_officer",			"model_default2",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_OFFICER",			 qtrue },
	{ "Republic Soldier",				"[KOTOR]",								"",				"md_trooper_or",				"OR_trooper",			"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER",			qfalse },
	{ "Republic Trooper",				"[KOTOR - Rifle]",						"",				"md_reptrooper",				"republictrooper",		"model_default",				"menu_wp_rebelrifle_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		qfalse },
	{ "Republic Trooper",				"[KOTOR - Sniper]",						"",				"md_reptrooper_disruptor",		"republictrooper",		"model_default",				"menu_wp_disruptor_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		 qtrue },
	{ "Republic Trooper",				"[KOTOR - Belsavis]",					"",				"md_reptrooper_belsavis",		"republictrooper",		"model_belsavis",				"menu_wp_rebelrifle_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		 qtrue },
	{ "Republic Trooper",				"[KOTOR - Havoc]",						"",				"md_reptrooper_havoc",			"republictrooper",		"model_havoc",					"menu_wp_rebelrifle_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		 qtrue },
	{ "Republic Trooper",				"[KOTOR - Havoc Minigun]",				"",				"md_reptrooper_havoc_minigun",	"republictrooper",		"model_havoc",					"menu_wp_z6_rotary_cannon",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		 qtrue },
	{ "Republic Trooper",				"[KOTOR - MA-35]",						"",				"md_reptrooper_ma35",			"republictrooper",		"model_ma35",					"menu_wp_rebelrifle_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/republictrooper/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_TROOPER_KOTOR",		 qtrue },
	{ "Revan",							"[KOTOR - Star Forge Masked]",			"",				"md_revan_jedi",				"revan_jedi",			"model_default",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				qfalse },
	{ "Revan",							"[KOTOR - Star Forge Unmasked]",		"",				"md_revan_jedi_nomask",			"revan_jedi",			"model_nomask",					"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Star Forge]",					"",				"md_revan_jedi_nomask_nh",		"revan_jedi",			"model_nomask_nohood",			"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Mandalorian Wars Masked]",	"",				"md_revan_mw",					"revan_mw",				"model_default",				"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Mandalorian Wars Unmasked]",	"",				"md_revan_mw_nomask",			"revan_mw",				"model_nomask",					"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Mandalorian Wars]",			"",				"md_revan_mw_nomask_nh",		"revan_mw",				"model_nomask_nohood",			"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Cathar Masked]",				"",				"md_revan_pk",					"revan_prekotor",		"model_default",				"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Cathar Unmasked]",			"",				"md_revan_pk_nomask",			"revan_prekotor",		"model_nomask",					"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Cathar]",						"",				"md_revan_pk_nomask_nh",		"revan_prekotor",		"model_nomask_nohood",			"revan_jedi",				"",						"purple",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Republic Trooper]",			"",				"md_revan_trooper",				"OR_trooper",			"model_revan",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Republic Trooper Damaged]",	"",				"md_revan_trooper_dmg",			"OR_trooper",			"model_revanDM",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Republic Trooper Helmet]",	"",				"md_revan_trooper_helmet",		"OR_trooper",			"model_revan_helmet",			"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Jedi]",						"",				"md_revan_jedir",				"jedi_robe_revan",		"model_default",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Jedi]",						"",				"md_revan_jedir2",				"jedi_robe_revan",		"model_default2",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Jedi]",						"",				"md_revan_jedir3",				"jedi_robe_revan",		"model_default3",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Jedi]",						"",				"md_revan_jedir4",				"jedi_robe_revan",		"model_default4",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Jedi]",						"",				"md_revan_jedir5",				"jedi_robe_revan",		"model_default5",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan",							"[KOTOR - Student]",					"",				"md_revan_student",				"jedi_robe_revan",		"model_student",				"revan_jedi",				"",						"blue",			"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Trask Ulgo",						"[KOTOR]",								"",				"md_trask",						"OR_trooper",			"model_trask",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_OLD_REPUBLIC,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TRASK_ULGO",					qfalse },
	{ "Vandar Tokare",					"[KOTOR]",								"",				"md_vandar",					"vandar",				"model_default",				"",							"",						"",				"",			5,		32,		ERA_OLD_REPUBLIC,	BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vandar/misc/gloat2.mp3",				"",		0.7f,	"@MD_CHAR_DESC_VANDAR_TOKARE",				qfalse },
	{ "Ven Zallow",						"[KOTOR]",								"",				"md_ven",						"jedi_tor",				"model_ven",					"jolee",					"",						"green",		"",			1,		30,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_tor/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_VEN_ZALLOW",					qfalse },
	{ "Vrook Lamar",					"[KOTOR]",								"",				"jedi_vrook",					"jedi_kotor",			"model_vrook",					"single_2",					"",						"green",		"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vrook/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_VROOK_LAMAR",				qfalse },
	{ "Zhar Lestin",					"[KOTOR]",								"",				"jedi_zhar",					"jedi_kotor",			"model_zhar",					"single_2",					"",						"blue",			"",			1,		14,		ERA_OLD_REPUBLIC,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/zhar/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_ZHAR_LESTIN",				qfalse },

	// Sith Empire
	{ "Arcann",							"[KOTOR]",								"",				"md_arcann",					"thexan",				"model_arcann",					"galenmarek_cjr",			"",						"yellow",		"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/arcann/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ARCANN",						qfalse },
	{ "Arcann",							"[KOTOR - Masked]",						"",				"md_arcann_mask",				"arcann",				"model_default",				"galenmarek_cjr",			"",						"yellow",		"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/arcann/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ARCANN",						 qtrue },
	{ "Calo Nord",						"[KOTOR]",								"",				"md_calonord",					"calonord",				"model_default",				"menu_wp_rebelblaster_kotor", "",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/calonord/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CALO_NORD",					qfalse },
	{ "Dark Jedi",						"[KOTOR]",								"",				"md_darkjedi",					"darkjedi",				"model_default",				"shadowtrooper",			"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darkjedi/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARK_JEDI",					qfalse },
	{ "Dark Jedi",						"[KOTOR]",								"",				"md_darkjedi2",					"darkjedi",				"model_default2",				"shadowtrooper",			"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darkjedi/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARK_JEDI",					 qtrue },
	{ "Dark Jedi",						"[KOTOR]",								"",				"md_darkjedi3",					"darkjedi",				"model_default3",				"shadowtrooper",			"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darkjedi/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARK_JEDI",					 qtrue },
	{ "Darth Bandon",					"[KOTOR]",								"",				"md_bandon",					"sith_warrior",			"model_bandon",					"phobos",					"",						"red",			"",			7,		128,	ERA_SITH_EMPIRE,	BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bandon/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANDON",				qfalse },
	{ "Darth Bane",						"[KOTOR]",								"",				"md_bane",						"darthbane",			"model_default",				"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					qfalse },
	{ "Darth Bane",						"[KOTOR - Alternative]",				"",				"md_bane_alt",					"darthbane",			"model_alt",					"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					 qtrue },
	{ "Darth Bane",						"[KOTOR - Armor]",						"",				"md_bane_armor",				"darthbane",			"model_armor",					"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					 qtrue },
	{ "Darth Bane",						"[KOTOR - Alternative Armor]",			"",				"md_bane_armor_alt",			"darthbane",			"model_armor_alt",				"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					 qtrue },
	{ "Darth Bane",						"[KOTOR - Shirtless]",					"",				"md_bane_shirtless",			"darthbane",			"model_shirtless",				"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					 qtrue },
	{ "Darth Bane",						"[The Clone Wars - Armor]",				"",				"md_bane_armortcw",				"darthbane2",			"model_default",				"bane",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bane/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_BANE",					 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith]",						"",				"md_malgus",					"darthmalgus",			"model_default",				"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				qfalse },
	{ "Darth Malgus",					"[KOTOR - Sith Hooded]",				"",				"md_malgus_hooded",				"darthmalgus",			"model_hood",					"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith No Cape]",				"",				"md_malgus_nocape",				"darthmalgus",			"model_nocape",					"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith Lord]",					"",				"md_malgus_lord",				"darthmalgus",			"model_lord",					"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith Lord Damaged]",			"",				"md_malgus_lorddm",				"darthmalgus",			"model_lordDM",					"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith Lord Young]",			"",				"md_malgus_young",				"darthmalgus",			"model_nomask",					"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Sith Lord Young Hooded]",		"",				"md_malgus_youngh",				"darthmalgus",			"model_nomask_hood",			"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Onslaught]",					"",				"md_malgus_onslaught",			"darthmalgus_onslaught", "model_default",				"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Onslaught No Mask]",			"",				"md_malgus_onslaught_nomask",	"darthmalgus_onslaught", "model_nomask",				"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malgus",					"[KOTOR - Onslaught No Cape]",			"",				"md_malgus_onslaught_nocape",	"darthmalgus_onslaught", "model_nocape",				"malgus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthmalgus/misc/victory3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALGUS",				 qtrue },
	{ "Darth Malak",					"[KOTOR - Sith Lord]",					"",				"md_malak",						"malak",				"model_default",				"malak",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/malak/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALAK",				qfalse },
	{ "Darth Malak",					"[KOTOR - Sith Lord Damaged]",			"",				"md_malak_mdmg",				"malak",				"model_mouth_damaged",			"malak",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/malak/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MALAK",				 qtrue },
	{ "Darth Nihilus",					"[KOTOR - Sith]",						"",				"md_nihilus",					"nihilus",				"model_default",				"nihilus",					"",						"red",			"",			5,		62,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nihilus/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_NIHILUS",				qfalse },
	{ "Darth Nihilus",					"[KOTOR - Sith Alternative]",			"",				"md_nihilus_alt",				"nihilus",				"model_new",					"nihilus",					"",						"red",			"",			5,		62,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nihilus/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_NIHILUS",				 qtrue },
	{ "Darth Nihilus",					"[KOTOR - Sith Alternative]",			"",				"md_nihilus_alt2",				"nihilus",				"model_new2",					"nihilus",					"",						"red",			"",			5,		62,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nihilus/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_NIHILUS",				 qtrue },
	{ "Darth Revan",					"[KOTOR - Hooded Masked]",				"",				"md_revan",						"revan",				"model_default",				"revan",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				qfalse },
	{ "Darth Revan",					"[KOTOR - Hooded Unmasked]",			"",				"md_revan_nomask",				"revan",				"model_nomask",					"revan",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Darth Revan",					"[KOTOR - Unmasked]",					"",				"md_revan_nomask_nh",			"revan",				"model_nomask_nohood",			"revan",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan Reborn",					"[KOTOR - Hooded Masked]",				"",				"md_revanr",					"revan_reborn",			"model_default",				"revan",					"revan2",				"red",			"purple",	6,		64,		ERA_SITH_EMPIRE,	BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan Reborn",					"[KOTOR - Hooded Unmasked]",			"",				"md_revanr_nomask",				"revan_reborn",			"model_nomask",					"revan",					"revan2",				"red",			"purple",	6,		64,		ERA_SITH_EMPIRE,	BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Revan Reborn",					"[KOTOR - Unmasked]",					"",				"md_revanr_nomask_nh",			"revan_reborn",			"model_nomask_nohood",			"revan",					"revan2",				"red",			"purple",	6,		64,		ERA_SITH_EMPIRE,	BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/revan/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_REVAN",				 qtrue },
	{ "Darth Sion",						"[KOTOR]",								"",				"md_sion",						"sion",					"model_default",				"sion",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sion/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_SION",					qfalse },
	{ "Darth Sion",						"[KOTOR - Alternative]",				"",				"md_sion_alt",					"sion",					"model_k2",						"sion",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sion/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_SION",					 qtrue },
	{ "Darth Sion",						"[The Force Unleashed]",				"",				"md_sion_tfu",					"sion",					"model_tfu",					"sion",						"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sion/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DARTH_SION",					 qtrue },
	{ "Darth Traya",					"[KOTOR - Sith]",						"",				"md_traya",						"traya",				"model_default",				"revan",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/traya/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_TRAYA",				qfalse },
	{ "Darth Vindican",					"[KOTOR]",								"",				"md_vindican",					"vindican",				"model_default",				"phobos",					"",						"red",			"",			7,		128,	ERA_SITH_EMPIRE,	BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_DARTH_VINDICAN",				qfalse },
	{ "Darth Vindican",					"[KOTOR - Hooded]",						"",				"md_vindican_hooded",			"vindican",				"model_hood",					"phobos",					"",						"red",			"",			7,		128,	ERA_SITH_EMPIRE,	BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_DARTH_VINDICAN",				 qtrue },
	{ "Davik Kang",						"[KOTOR]",								"",				"md_davik",						"davik",				"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/calonord/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAVIK_KANG",					qfalse },
	{ "Davik Kang",						"[KOTOR - Alternative]",				"",				"md_davik_alt",					"davik",				"model_armorold",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/calonord/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAVIK_KANG",					 qtrue },
	{ "Emperor Valkorion",				"[KOTOR]",								"",				"md_valkorion",					"valkorion",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/valkorion/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_EMPEROR_VALKORION",			qfalse },
	{ "HK 47",							"[KOTOR]",								"",				"md_hk47",						"hk47",					"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hk47/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_HK47",						qfalse },
	{ "Imperial Trooper",				"[KOTOR - Rifle]",						"",				"md_sithtrooper_tor",			"sithtrooper_tor",		"model_default",				"menu_wp_rebelrifle_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper_tor/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_TROOPER_KOTOR",		qfalse },
	{ "Imperial Trooper",				"[KOTOR - Sniper]",						"",				"md_sithtrooper_tor_disruptor",	"sithtrooper_tor",		"model_default",				"menu_wp_disruptor_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper_tor/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_TROOPER_KOTOR",		 qtrue },
	{ "Jorak Uln",						"[KOTOR]",								"",				"md_jorak",						"sith_officer",			"model_jorak",					"dual_5",					"",						"red",			"",			7,		128,	ERA_SITH_EMPIRE,	BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jorak/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JORAK_ULN",					qfalse },
	{ "Lord Scourge",					"[KOTOR]",								"",				"md_scourge",					"scourge",				"model_default",				"nihilus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_LORD_SCOURGE",				qfalse },
	{ "Mandalore The Ultimate",			"[KOTOR]",								"",				"md_mandalore_ultimate",		"mandalore_ultimate",	"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mandalore_ultimate/misc/taunt1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_MANDALORE_ULTIMATE",			qfalse },
	{ "Neo-Crusader",					"[KOTOR - Blue]",						"",				"md_neocrusader",				"neocrusader",			"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_NEO_CRUSADER",				qfalse },
	{ "Neo-Crusader",					"[KOTOR - Gold]",						"",				"md_neocrusader_gold",			"neocrusader",			"model_gold",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_NEO_CRUSADER",				 qtrue },
	{ "Neo-Crusader",					"[KOTOR - Red]",						"",				"md_neocrusader_red",			"neocrusader",			"model_red",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_NEO_CRUSADER",				 qtrue },
	{ "Saul Karath",					"[KOTOR]",								"",				"md_saul",						"sith_officer",			"model_saul",					"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SAUL_KARATH",				qfalse },
	{ "Sith Eradicator",				"[KOTOR]",								"",				"md_sith_eradicator",			"sith_eradicator",		"model_default",				"nihilus",					"",						"red",			"",			1,		30,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sith_eradicator/misc/taunt4.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SITH_ERADICATOR",			qfalse },
	{ "Sith Officer",					"[KOTOR]",								"",				"md_sith_officer",				"sith_officer",			"model_default",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SITH_OFFICER",				qfalse },
	{ "Sith Officer",					"[KOTOR]",								"",				"md_sith_officer2",				"sith_officer",			"model_default2",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SITH_OFFICER",				 qtrue },
	{ "Sith Officer",					"[KOTOR]",								"",				"md_sith_officer3",				"sith_officer",			"model_officer2",				"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SITH_OFFICER",				 qtrue },
	{ "Sith Officer",					"[KOTOR]",								"",				"md_sith_officer_afro",			"sith_officer",			"model_officer_afro",			"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SITH_OFFICER",				 qtrue },
	{ "Sith Officer",					"[KOTOR]",								"",				"md_sith_officer_asian",		"sith_officer",			"model_officer_asian",			"menu_wp_blaster_pistol_kotor",	"",					"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saul/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SITH_OFFICER",				 qtrue },
	{ "Sith Trooper",					"[KOTOR - White]",						"",				"md_sithtrooper_kotor",			"sithtrooper_kotor",	"model_default",				"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_TROOPER_KOTOR",			qfalse },
	{ "Sith Trooper",					"[KOTOR - Gold]",						"",				"md_sithtrooper_kotor_gold",	"sithtrooper_kotor",	"model_gold",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_TROOPER_KOTOR",			 qtrue },
	{ "Sith Trooper",					"[KOTOR - Red]",						"",				"md_sithtrooper_kotor_red",		"sithtrooper_kotor",	"model_red",					"menu_wp_blaster_kotor",	"",						"",				"",			0,		0,		ERA_SITH_EMPIRE,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithtrooper/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_TROOPER_KOTOR",			 qtrue },
	{ "Sith Warrior",					"[KOTOR]",								"",				"sith_kotor",					"jedi_kotor",			"model_baturem",				"single_2",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sith_acolyte/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_KOTOR",					qfalse },
	{ "Sith Warrior",					"[KOTOR]",								"",				"sith_kotor2",					"jedi_kotor",			"model_sith1",					"single_2",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sith_acolyte/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_KOTOR",					 qtrue },
	{ "Sith Warrior",					"[KOTOR]",								"",				"sith_kotor3",					"jedi_kotor",			"model_sith2",					"single_2",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sith_acolyte/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_KOTOR",					 qtrue },
	{ "Sith Warrior",					"[KOTOR]",								"",				"sith_kotor4",					"jedi_kotor",			"model_sith3",					"single_2",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sith_acolyte/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SITH_KOTOR",					 qtrue },
	{ "Thexan",							"[KOTOR]",								"",				"md_thexan",					"thexan",				"model_default",				"galenmarek_cjr",			"",						"yellow",		"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/thexan/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_THEXAN",						qfalse },
	{ "Uthar Wynn",						"[KOTOR]",								"",				"md_uthar",						"sith_officer",			"model_uthar",					"dual_4",					"",						"red",			"",			7,		128,	ERA_SITH_EMPIRE,	BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/uthar/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_UTHAR_WYNN",					qfalse },
	{ "Visas Marr",						"[KOTOR]",								"",				"md_visas",						"visas",				"model_default",				"dagan",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/visas/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_VISAS_MARR",					qfalse },
	{ "Visas Marr",						"[KOTOR - Alternative]",				"",				"md_visas_dark",				"visas",				"model_dark",					"dagan",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/visas/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_VISAS_MARR",					 qtrue },
	{ "Yuthura Ban",					"[KOTOR]",								"",				"md_yuthura",					"yuthura",				"model_default",				"single_1",					"",						"red",			"",			1,		14,		ERA_SITH_EMPIRE,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yuthura/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_YUTHURA_BAN",				qfalse },

	// Galactic Republic
	{ "Aayla Secura",					"[Episode I-III]",						"",				"md_aayla",						"aayla",				"model_default",				"aayla",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/aayla/misc/gloat3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AAYLA_SECURA",				qfalse },
	{ "Adi Gallia",						"[Episode I-III]",						"",				"md_adi_gallia",				"adi_gallia",			"model_robed",					"adi_gallia",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/adi_gallia/misc/gloat2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ADI_GALLIA",					qfalse },
	{ "Adi Gallia",						"[The Clone Wars]",						"",				"md_adi_tcw",					"adi_gallia",			"model_cw",						"adi_gallia",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/adi_gallia/misc/gloat2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ADI_GALLIA",					 qtrue },
	{ "Agen Kolar",						"[Episode I-III]",						"",				"md_agen",						"agen_kolar",			"model_default",				"shaak",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/eeth_koth/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AGEN_KOLAR",					qfalse },
	{ "Agen Kolar",						"[Episode I-III - Robed]",				"",				"md_agen_robed",				"agen_kolar",			"model_robed",					"shaak",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/eeth_koth/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AGEN_KOLAR",					 qtrue },
	{ "Ahmar",							"[Tales of the Empire]",				"",				"md_ahmar",						"ahmar",				"model_default",				"luminara",					"",						"blue",			"",			2,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHMAR",						qfalse },
	{ "Ahsoka Tano",					"[The Clone Wars - Padawan]",			"",				"md_ahsoka",					"ahsoka",				"model_default",				"ahsoka",					"",						"green",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				qfalse },
	{ "Ahsoka Tano",					"[The Clone Wars - Padawan]",			"",				"md_ahsoka_padawan",			"ahsoka",				"model_padawan",				"ahsoka",					"",						"green",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Clone Wars - Padawan]",			"",				"md_ahsoka_tcw",				"ahsoka",				"model_tcw",					"ahsoka",					"ahsoka_short",			"green",		"yellow",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Clone Wars - Eva Suit]",			"",				"md_ahsoka_eva",				"ahsoka",				"model_eva",					"ahsoka",					"",						"green",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Tales of the Jedi]",					"",				"md_ahsoka_totj",				"ahsoka",				"model_totj",					"ahsoka",					"",						"green",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Clone Wars - Mortis]",			"",				"md_ahsoka_mortis",				"ahsoka",				"model_mortis",					"ahsoka",					"ahsoka_short",			"green",		"yellow",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Clone Wars - Season 7]",			"",				"md_ahsoka_s7",					"ahsoka_s7",			"model_default",				"ahsoka_alt",				"ahsoka_short_alt",		"blue",			"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Clone Wars - Season 7 Robed]",	"",				"md_ahsoka_s7_r",				"ahsoka_s7",			"model_robe",					"ahsoka_alt",				"ahsoka_short_alt",		"blue",			"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Ahsoka - Season 7]",					"",				"md_ahsoka_s7_y",				"ahsoka_s7",			"model_young",					"ahsoka_alt",				"ahsoka_short_alt",		"blue",			"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Ahsoka - Season 7 Robed]",			"",				"md_ahsoka_s7_y_r",				"ahsoka_s7",			"model_young_robe",				"ahsoka_alt",				"ahsoka_short_alt",		"blue",			"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Rebels]",								"",				"md_ahsoka_rebels",				"ahsoka_rebels",		"model_default",				"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_rebels/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Rebels - Fulcrum Poncho]",			"",				"md_ahsoka_rebels_poncho",		"ahsoka_rebels",		"model_poncho",					"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_rebels/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Mandolorian]",					"",				"md_ahsoka_tm",					"ahsoka_tm",			"model_default",				"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Mandolorian - Poncho]",			"",				"md_ahsoka_p_tm",				"ahsoka_tm",			"model_poncho",					"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[The Mandolorian - Hooded]",			"",				"md_ahsoka_h_tm",				"ahsoka_tm",			"model_hood",					"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Ahsoka]",								"",				"md_ahsoka_ahs",				"ahsoka_tm",			"model_white",					"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Ahsoka - Poncho]",					"",				"md_ahsoka_p_ahs",				"ahsoka_tm",			"model_white_poncho",			"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Ahsoka Tano",					"[Ahsoka - Hooded]",					"",				"md_ahsoka_h_ahs",				"ahsoka_tm",			"model_white_hood",				"ahsoka_reb1",				"ahsoka_reb2",			"white",		"white",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ahsoka_tm/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_AHSOKA_TANO",				 qtrue },
	{ "Anakin Skywalker",				"[Episode III]",						"",				"md_ani_ep3",					"anakin",				"model_default",				"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep3/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			qfalse },
	{ "Anakin Skywalker",				"[Episode III - Robed]",				"",				"md_ani_ep3_robed",				"anakin",				"model_robed",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep3/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode III - Hooded]",				"",				"md_ani_ep3_hooded",			"anakin",				"model_hood",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep3/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode III - Pyjama]",				"",				"md_ani_ep3_pj",				"anakin",				"model_shirtless_robe",			"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep3/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode III - Shirtless]",			"",				"md_ani_ep3_pj2",				"anakin",				"model_shirtless",				"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep3/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode II]",							"",				"md_ani_ep2",					"anakin_ep2",			"model_default",				"anakin_ep2",				"",						"blue",			"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode II - Robed]",					"",				"md_ani_ep2_robed",				"anakin_ep2",			"model_robed",					"anakin_ep2",				"",						"blue",			"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode II - Hooded]",				"",				"md_ani_ep2_hooded",			"anakin_ep2",			"model_hooded",					"anakin_ep2",				"",						"blue",			"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Episode II - Dual Lightsabers]",		"",				"md_ani_ep2_dual",				"anakin_ep2",			"model_default",				"obiwan_ep2b",				"anakin_ep2b",			"blue",			"green",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars]",						"",				"md_ani_tcw",					"anakin",				"model_tcw",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars - Cape]",				"",				"md_ani_tcw_caped",				"anakin",				"model_tcw_caped",				"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars - Season 3]",			"",				"md_ani_tcw_s3",				"anakin",				"model_tcw_s3",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars Animated]",			"",				"md_ani_tcwa",					"anakin",				"model_tcwa",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars Animated - Robed]",	"",				"md_ani_tcwa_robed",			"anakin",				"model_tcwa_robed",				"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars Animated - Hooded]",	"",				"md_ani_tcwa_hooded",			"anakin",				"model_tcwa_hooded",			"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003]",					"",				"md_ani_cw",					"anakin",				"model_cw",						"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003 - Cape]",				"",				"md_ani_cw_caped",				"anakin",				"model_cw_caped",				"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003 - Jedi Trials]",		"",				"md_ani_jtrial",				"anakin",				"model_jtrial",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003 - Nelvaan Trials]",	"",				"md_ani_cw_nelvaan",			"anakin",				"model_swolo",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003 - Yavin]",			"",				"md_ani_cw_yavin",				"anakin",				"model_ep2_cw",					"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Anakin Skywalker",				"[Clone Wars 2003 - Yavin Battleworn]",	"",				"md_ani_cw_yavin_bw",			"anakin",				"model_ep2_cw_bw",				"anakin_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_cw/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ANAKIN_SKYWALKER",			 qtrue },
	{ "Bail Organa",					"[Episode III]",						"",				"md_bail_organa_tfu",			"bailorgana",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/Bail_organa/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BAIL_ORGANA",				qfalse },
	{ "Barris Offee",					"[Episode II]",							"",				"md_barriss",					"barriss_offee",		"model_default",				"barriss",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				qfalse },
	{ "Barris Offee",					"[The Clone Wars]",						"",				"md_barriss_tcw",				"barriss_offee",		"model_nocape",					"barriss",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[The Clone Wars - Cloak]",				"",				"md_barriss_tcw_c",				"barriss_offee",		"model_cloak",					"barriss",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Prisoner]",		"",				"md_barriss_prisoner",			"barriss_offee_inq",	"model_prisoner",				"luminara",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_rogue/misc/anger1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Academy]",		"",				"md_barriss_academy",			"barriss_offee_ac",		"model_default",				"inquisitor",				"",						"red",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_rogue/misc/anger1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Academy Damaged]", "",			"md_barriss_academy_dmg",		"barriss_offee_ac",		"model_dmg",					"inquisitor",				"",						"red",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_rogue/misc/anger1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Inquisitor]",	"",				"md_barriss_inq",				"barriss_offee_inq",	"model_default",				"inquisitor",				"",						"red",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_inq/misc/taunt1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Inquisitor No Helmet]", "",		"md_barriss_inq_nh",			"barriss_offee_inq",	"model_nh",						"inquisitor",				"",						"red",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_inq/misc/taunt1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Old]",			"",				"md_barriss_old",				"barriss_offee_old",	"model_default",				"barriss",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_rogue/misc/anger1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Barris Offee",					"[Tales of the Empire - Old Cape]",		"",				"md_barriss_old_c",				"barriss_offee_old",	"model_caped",					"barriss",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/barriss_offee_rogue/misc/anger1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_BARRISS_OFFEE",				 qtrue },
	{ "Bo-Katan Kryze",					"[The Clone Wars - Helmet]",			"",				"bokatan",						"bokatan",				"model_default",				"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BO_KATAN_KRYZE",				qfalse },
	{ "Bo-Katan Kryze",					"[The Clone Wars - No Helmet]",			"",				"bokatan_nohelm",				"bokatan",				"model_nohelm",					"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BO_KATAN_KRYZE",				 qtrue },
	{ "Bo-Katan Kryze",					"[The Clone Wars - Jetpack]",			"",				"bokatan_jp2",					"bokatan",				"model_default_jp2",			"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BO_KATAN_KRYZE",				 qtrue },
	{ "Bo-Katan Kryze",					"[The Clone Wars - Jetpack No Helmet]",	"",				"bokatan_nohelm_jp2",			"bokatan",				"model_nohelm_jp2",				"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BO_KATAN_KRYZE",				 qtrue },
	{ "Bolla Ropal",					"[The Clone Wars]",						"",				"md_bolla_ropal",				"bolla_ropal",			"model_default",				"aayla",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BOLLA_ROPAL",				qfalse },
	{ "Bultar Swan",					"[Episode II-III]",						"",				"md_bultar",					"bultar",				"model_default",				"shaak",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BULTAR_SWAN",				qfalse },
	{ "Bultar Swan",					"[Episode II-III - Robed]",				"",				"md_bultar_robed",				"bultar",				"model_robed",					"shaak",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BULTAR_SWAN",				 qtrue },
	{ "Cin Drallig",					"[Episode III]",						"",				"md_drallig",					"cin_drallig",			"model_default",				"drallig",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cin_drallig/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CIN_DRALLIG",				qfalse },
	{ "Cin Drallig",					"[The Clone Wars]",						"",				"md_drallig_tcw",				"cin_drallig",			"model_cw",						"drallig",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cin_drallig/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CIN_DRALLIG",				 qtrue },
	{ "Cin Drallig",					"[Episode III - Legends]",				"",				"md_drallig_old",				"cin_drallig",			"model_old",					"drallig",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cin_drallig/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CIN_DRALLIG",				 qtrue },
	{ "Captain Rex",					"[The Clone Wars]",						"",				"md_clo_rex",					"clonetrooper_p2",		"model_501_rex",				"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CAPTAIN_REX",				qfalse },
	{ "Commander Cody",					"[The Clone Wars]",						"",				"md_clo_cody",					"clonetrooper_p2",		"model_212_cody",				"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_COMMANDER_CODY",				 qtrue },
	{ "Commander Fox",					"[The Clone Wars]",						"",				"md_clo_fox",					"clonetrooper_p2",		"model_fox",					"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_COMMANDER_FOX",				 qtrue },
	{ "Commander Neyo",					"[The Clone Wars]",						"",				"md_clo_neyo",					"clonetrooper_p2",		"model_91_neyo",				"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_COMMANDER_NEYO",				 qtrue },
	{ "Commander Vaughn",				"[The Clone Wars]",						"",				"md_clo_vaughn",				"clonetrooper_p2",		"model_332_vaughn",				"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_COMMANDER_VAUGHN",			 qtrue },
	{ "Fives",							"[The Clone Wars]",						"",				"md_clo_fives",					"clonetrooper_p2",		"model_fives",					"menu_wp_clonepistol",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_FIVES",						 qtrue },
	{ "Clone Commando",					"[Republic Commando - Clone Wars]",		"",				"md_clo_rc",					"clonerc2",				"model_default",				"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clone_rc/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_COMMANDO",			qfalse },
	{ "Clone Commando",					"[Republic Commando - Night Ops]",		"",				"md_clo_rc2",					"clonerc2",				"model_commando",				"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clone_rc/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REPUBLIC_COMMANDO",			 qtrue },
	{ "Boss",							"[Republic Commando]",					"",				"md_clo_boss",					"clonerc2",				"model_boss",					"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/deltas/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BOSS",						 qtrue },
	{ "Fixer",							"[Republic Commando]",					"",				"md_clo_fixer",					"clonerc2",				"model_fixer",					"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_FIXER",						 qtrue },
	{ "Gregor",							"[Republic Commando]",					"",				"md_clo_gregor",				"clonerc2",				"model_gregor",					"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_GREGOR",						 qtrue },
	{ "Scorch",							"[Republic Commando]",					"",				"md_clo_scorch",				"clonerc2",				"model_scorch",					"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/scorch/misc/anger2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SCORCH",						 qtrue },
	{ "Sev",							"[Republic Commando]",					"",				"md_clo_sev",					"clonerc2",				"model_sev",					"menu_wp_clonecommando",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sev/misc/taunt5.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SEV",						 qtrue },
	{ "Clone Trooper",					"[The Clone Wars - Phase 1]",			"",				"md_clo_ep2",					"clonetrooper_p1",		"model_default",				"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p1/misc/victory1.mp3",	"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				qfalse },
	{ "Clone Trooper",					"[The Clone Wars - 212th Battalion]",	"",				"md_clo_212th",					"clonetrooper_p2",		"model_212",					"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Paratrooper",				"[The Clone Wars - 212th Battalion]",	"",				"md_clo_212_airborne",			"clonetrooper_p2",		"model_212_airborne",			"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Trooper",					"[The Clone Wars - 13th Battalion]",	"",				"md_clo_13th",					"clonetrooper_p2",		"model_13",						"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Sharpshooter",				"[The Clone Wars - 501st Legion]",		"",				"md_clo4_rt",					"clonetrooper_p2",		"model_airborne_rgb",			"menu_wp_disruptor",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Trooper",					"[The Clone Wars - 501st Legion]",		"",				"md_clo1_jt",					"clonetrooper_p2",		"model_501",					"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Commander",				"[The Clone Wars - 501st Legion]",		"",				"md_clo2_jt",					"clonetrooper_p2",		"model_deviss_rgb",				"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Shock Trooper",			"[The Clone Wars - Shock Trooper]",		"",				"md_clo_red_player",			"clonetrooper_p2",		"model_shock",					"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Commander Deviss",				"[The Clone Wars - The Clone Wars]",	"",				"md_clo_red2_player",			"clonetrooper_p2",		"model_327_deviss",				"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Heavy Trooper",			"[The Clone Wars - Shock Trooper]",		"",				"md_clo6_rt_player",			"clonetrooper_p2",		"model_327_deviss",				"menu_wp_rocket_launcher",	"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Trooper",					"[The Clone Wars - 332nd Company]",		"",				"md_clo_332",					"clonetrooper_p2",		"model_332",					"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Trooper",					"[The Clone Wars - 327th Star Corps]",	"",				"md_clo_327",					"clonetrooper_p2",		"model_327",					"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Shadow Trooper",			"[The Clone Wars - Shadow Trooper]",	"",				"md_clo_shadow",				"clonetrooper_p2",		"model_shadow",					"menu_wp_clonecarbine",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Galactic Marine",				"[The Clone Wars - 21st Nova Corps]",	"",				"md_clonemarine",				"clonemarine",			"model_default",				"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/clonetrooper_p2/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_CLONE_TROOPER",				 qtrue },
	{ "Clone Assassin",					"[Episode III]",						"",				"md_clone_assassin",			"clonetrooper_p2",		"model_assassin",				"",							"",						"",				"",			6,		64,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ultraclones/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CLONE_ASSASSIN",				 qtrue },
	{ "Coleman Trebor",					"[Episode I-II]",						"",				"md_coleman",					"coleman",				"model_default",				"coleman",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/coleman/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COLEMAN_TREBOR",				qfalse },
	{ "Depa Billaba",					"[The Clone Wars - Robed]",				"",				"md_depa_tcw_robed",			"depabillaba_tcw",		"model_robed",					"depa",						"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/depabillaba/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEPA_BILLABA",				qfalse },
	{ "Depa Billaba",					"[The Clone Wars - Hooded]",			"",				"md_depa_tcw_hooded",			"depabillaba_tcw",		"model_hooded",					"depa",						"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/depabillaba/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEPA_BILLABA",				 qtrue },
	{ "Depa Billaba",					"[Episode I-III]",						"",				"md_depa",						"depabillaba",			"model_default",				"depa",						"",						"green",		"",			1,		14, 	ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/depabillaba/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEPA_BILLABA",				 qtrue },
	{ "Eekar Oki",						"[The Clone Wars]",						"",				"md_eekar",						"eekar",				"model_default",				"quigon",					"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_EEKAR_OKI",					qfalse },
	{ "Eeth Koth",						"[Episode I-II]",						"",				"md_eeth_koth",					"eeth_koth",			"model_cw",						"fisto",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/eeth_koth/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_EETH_KOTH",					qfalse },
	{ "Even Piell",						"[Episode I-III]",						"",				"md_even_piell",				"even_piell",			"model_default",				"even_piell",				"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/even_piell/misc/victory2.mp3",			"",		0.7f,	"@MD_CHAR_DESC_EVEN_PIELL",					qfalse },
	{ "Falon Grey",						"[Battlefront III]",					"",				"md_falon_grey",				"falon_grey",			"model_default",				"galenmarek_alt",			"",						"blue",			"",			1,		14, 	ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_FALON_GREY",					qfalse },
	{ "Fi-Ek Sirch",					"[Episode II]",							"",				"md_sirch",						"sirch",				"model_robed",					"luminara",					"",						"blue",			"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_FI_EK_SIRCH",				qfalse },
	{ "Foul Moudama",					"[The Clone Wars]",						"",				"md_foul_moudama",				"foul_moudama",			"model_default",				"coleman",					"",						"blue",			"",			4,		24,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/talz/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_FOUL_MOUDAMA",				qfalse },
	{ "Gungan Warrior",					"[Episode I - Shield]",					"",				"md_gungan_warrior",			"gungan",				"model_default",				"gungan_shield",			"gammobaxe",			"",				"",			6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gungan/misc/pain75.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GUNGAN_WARRIOR",				qfalse },
	{ "Gungan Warrior",					"[Episode I - Staff]",					"",				"md_gungan_warrior2",			"gungan",				"model_green",					"gungan_battle_staff",		"",						"",				"",			7,		128,	ERA_REPUBLIC,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gungan/misc/pain75.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GUNGAN_WARRIOR",				 qtrue },
	{ "Halsey",							"[The Clone Wars]",						"",				"md_halsey",					"halsey",				"model_cw",						"shaak",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_HALSEY",						qfalse },
	{ "Ima-Gun Di",						"[The Clone Wars]",						"",				"md_ima_gundi",					"ima_gundi",			"model_default",				"saesee",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_IMA_GUN_DI",					qfalse },
	{ "Indara",							"[The Acolyte]",						"",				"md_indara",					"indara",				"model_default",				"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						qfalse },
	{ "Indara",							"[The Acolyte - Robed]",				"",				"md_indara_robed",				"indara",				"model_robed",					"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						 qtrue },
	{ "Indara",							"[The Acolyte - Hooded]",				"",				"md_indara_hooded",				"indara",				"model_hooded",					"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						 qtrue },
	{ "Indara",							"[The Acolyte - Old]",					"",				"md_indara_old",				"indara",				"model_clothes2",				"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						 qtrue },
	{ "Indara",							"[The Acolyte - Old Robed]",			"",				"md_indara_old_robed",			"indara",				"model_clothes2_robed",			"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						 qtrue },
	{ "Indara",							"[The Acolyte - Old Hooded]",			"",				"md_indara_old_hooded",			"indara",				"model_clothes2_hooded",		"indara",					"",						"green",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/indara/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_INDARA",						 qtrue },
	{ "J'oopi She",						"[The Clone Wars]",						"",				"md_joopi_robed",				"joopi_she",			"model_robed",					"coleman",					"",						"blue",			"",			2,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_J_OOPI_SHE",					qfalse },
	{ "Jar Jar Binks",					"[Episode I]",							"",				"md_jarjar",					"jarjar",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jarjar/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JAR_JAR_BINKS",				qfalse },
	{ "Jedi Master",					"[Episode I-III]",						"",				"md_jed1",						"jedi_spanki",			"|head_b4|torso_a4|lower_f1",	"quinlan",					"",						"green",		"",			2,		4,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_MASTER",				qfalse },
	{ "Jedi Master",					"[Episode I-III]",						"",				"md_jed10",						"jedi_spanki",			"|head_b2|torso_a3|lower_a1",	"shaak",					"",						"blue",			"",			3,		8,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_MASTER",				 qtrue },
	{ "Jedi Veteran",					"[Episode I-III - Dual Lightsabers]",	"",				"md_jed11",						"jedi_spanki",			"|head_d4|torso_b2|lower_b1",	"quinlan",					"shaak",				"blue",			"green",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_VETERAN",				 qtrue },
	{ "Jedi Veteran",					"[Episode I-III - Dual Lightsabers]",	"",				"md_jed13",						"jedi_spanki",			"|head_f1|torso_b4|lower_c1",	"shaak",					"quigon",				"green",		"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_VETERAN",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III]",						"",				"md_jed4",						"jedi_spanki",			"|head_f1|torso_f2|lower_g1",	"shaak",					"",						"green",		"",			3,		8,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III - Dual Lightsabers]",	"",				"md_jed6",						"jedi_female1",			"|head_c2|torso_d2|lower_f1",	"shaak",					"shaak",				"blue",			"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III]",						"",				"md_jed8",						"zabrak_rots",			"model_default",				"quigon",					"",						"blue",			"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III]",						"",				"md_jed9",						"jedi_spanki",			"|head_d1|torso_g1|lower_d1",	"quinlan",					"",						"blue",			"",			3,		8,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III]",						"",				"md_jed15",						"jedi_tf",				"|head_b4|torso_b1|lower_a1",	"saesee",					"",						"blue",			"",			1,		2,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Episode I-III]",						"",				"md_jed16",						"jedi_zf",				"|head_c1|torso_b1|lower_a1",	"shaak",					"",						"blue",			"",			3,		8,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Padawan",					"[Episode I-III]",						"",				"md_jed2",						"jedi_spanki",			"|head_e5|torso_c1|lower_d1",	"shaak",					"",						"blue",			"",			2,		4,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_PADAWAN",				 qtrue },
	{ "Jedi Padawan",					"[Episode I-III]",						"",				"md_jed3",						"jedi_spanki",			"|head_d5|torso_f1|lower_g1",	"shaak",					"",						"green",		"",			2,		4,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_PADAWAN",				 qtrue },
	{ "Jedi Padawan",					"[Episode I-III]",						"",				"md_jed5",						"jedi_female1",			"|head_d3|torso_f1|lower_e1",	"shaak",					"",						"green",		"",			2,		4,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_PADAWAN",				 qtrue },
	{ "Jedi Brute",						"[Episode I-III]",						"",				"md_jbrute",					"jedibrute",			"model_default",				"dual_4",					"",						"green",		"",			7,		128,	ERA_REPUBLIC,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_brute/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_BRUTE",					 qtrue },
	{ "Joi Her'era",					"[Movie Duels]",						"",				"md_joey",						"md_joey",				"model_default",				"boc",						"",						"purple",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/joey/misc/victory2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JOEY",						 qtrue },
	{ "Ti'Ori",							"[Movie Duels]",						"",				"theory",						"Theory",				"model_default",				"quigon",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/theory/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_THEORY",						 qtrue },
	{ "Jedi Temple Guard",				"[The Clone Wars]",						"",				"md_templeguard",				"jtguard",				"model_default",				"temple_guard",				"",						"yellow",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jtguard/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_TEMPLE_GUARD",			qfalse },
	{ "Jedi Temple Guard",				"[Rebels]",								"",				"md_templeguard_rebels",		"GI_rebels",			"model_jtguard",				"temple_guard_reb",			"",						"yellow",		"",			7,		128,	ERA_REPUBLIC,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jtguard/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_TEMPLE_GUARD",			 qtrue },
	{ "Jocasta Nu",						"[Episode I-III]",						"",				"md_jocasta",					"jocasta",				"model_default",				"jocasta_nu",				"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jocasta/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JOCASTA_NU",					qfalse },
	{ "Kelnacca",						"[The Acolyte]",						"",				"md_kelnacca",					"kelnacca",				"model_default",				"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					qfalse },
	{ "Kelnacca",						"[The Acolyte - Robed]",				"",				"md_kelnacca_robed",			"kelnacca",				"model_robed",					"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Hooded]",				"",				"md_kelnacca_hooded",			"kelnacca",				"model_hooded",					"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed]",				"",				"md_kelnacca_clothes",			"kelnacca",				"model_clothes",				"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Arm Sleeves]",	"",				"md_kelnacca_clothes_arms",		"kelnacca",				"model_clothes_arms",			"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Robed]",		"",				"md_kelnacca_clothes_robed",	"kelnacca",				"model_clothes_robed",			"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Hooded]",		"",				"md_kelnacca_clothes_hooded",	"kelnacca",				"model_clothes_hooded",			"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Alt]",			"",				"md_kelnacca_clothes2",			"kelnacca",				"model_clothes2",				"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Alt Arm Sleeves]", "",			"md_kelnacca_clothes2_arms",	"kelnacca",				"model_clothes2_arms",			"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Alt Robed]",	"",				"md_kelnacca_clothes2_robed",	"kelnacca",				"model_clothes2_robed",			"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelnacca",						"[The Acolyte - Clothed Alt Hooded]",	"",				"md_kelnacca_clothes2_hooded",	"kelnacca",				"model_clothes2_hooded",		"kelnacca",					"",						"green",		"",			2,		12,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KELNACCA",					 qtrue },
	{ "Kelleran Beq",					"[The Mandalorian]",					"",				"md_kelleran",					"kelleran_beq",			"model_robed",					"adi_gallia",				"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kelleran/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KELLERAN_BEQ",				qfalse },
	{ "Kelleran Beq",					"[The Mandalorian - Dual Lightsabers]",	"",				"md_kelleran_dual",				"kelleran_beq",			"model_robed",					"adi_gallia",				"coleman",				"green",		"blue",		6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kelleran/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KELLERAN_BEQ",			 	 qtrue },
	{ "Ki-Adi Mundi",					"[Episode I-III]",						"",				"md_mundi",						"ki_adi_mundi",			"model_default",				"mundi",					"",						"blue",			"",			1,		14, 	ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ki_adi_mundi/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KI_ADI_MUNDI",				qfalse },
	{ "Kit Fisto",						"[Episode I-III]",						"",				"md_fisto",						"fisto",				"model_default",				"fisto",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/fisto/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KIT_FISTO",					qfalse },
	{ "Kit Fisto",						"[Episode I-III - Robed]",				"",				"md_fisto_robed",				"fisto",				"model_robed",					"fisto",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/fisto/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KIT_FISTO",					 qtrue },
	{ "Kit Fisto",						"[The Clone Wars]",						"",				"md_fisto_tcw",					"fisto",				"model_cw",						"fisto",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/fisto/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KIT_FISTO",					 qtrue },
	{ "Kit Fisto",						"[The Clone Wars - Shirtless]",			"",				"md_fisto_tcw_noshirt",			"kitfisto_cw",			"model_default",				"fisto",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/fisto/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KIT_FISTO",					 qtrue },
	{ "Knox",							"[The Clone Wars]",						"",				"md_knox",						"knox",					"model_default",				"rig",						"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_KNOX",						qfalse },
	{ "Koffi Arana",					"[Star Wars Purge]",					"",				"md_koffi_robed",				"koffi_arana",			"model_robed",					"aayla",					"",						"blue",			"",			3,		12,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_KOFFI_ARANA",				qfalse },
	{ "Luminara Unduli",				"[Episode I-III]",						"",				"md_luminara",					"luminara",				"model_default",				"luminara",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luminara/misc/gloat3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUMINARA_UNDULI",			qfalse },
	{ "Luminara Unduli",				"[Tales of the Empire - Prisoner]",		"",				"md_luminara_p",				"luminara_prisoner",	"model_default",				"luminara",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luminara/misc/gloat3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUMINARA_UNDULI",			 qtrue },
	{ "Luminara Unduli",				"[Tales of the Empire - Mummy]",		"",				"md_luminara_pm",				"luminara_prisoner",	"model_mummy",					"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luminara/misc/gloat3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUMINARA_UNDULI",			 qtrue },
	{ "Ma'kis'shaalas",					"[The Clone Wars]",						"",				"md_jed_nikto",					"jedi_nikto",			"model_default",				"luminara",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedibrute/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MA_KIS_SHAALAS",				qfalse },
	{ "Ma'kis'shaalas",					"[The Clone Wars - Robed]",				"",				"md_jed_nikto_robed",			"jedi_nikto",			"model_robed",					"luminara",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedibrute/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MA_KIS_SHAALAS",				 qtrue },
	{ "Mace Windu",						"[Episode II-III]",						"",				"md_windu",						"macewindu",			"model_default",				"windu",					"",						"purple",		"",			3,		28,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_windu/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					qfalse },
	{ "Mace Windu",						"[Episode II-III - Robed]",				"",				"md_windu_robed",				"macewindu",			"model_robed",					"windu",					"",						"purple",		"",			3,		28,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_windu/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Mace Windu",						"[Episode II-III - Hooded]",			"",				"md_windu_hooded",				"macewindu",			"model_hooded",					"windu_ep1",				"",						"purple",		"",			3,		28,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_windu/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Mace Windu",						"[Clone Wars 2003]",					"",				"md_windu_cw",					"macewindu_cw",			"model_default",				"windu",					"",						"purple",		"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_tcw/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Mace Windu",						"[The Clone Wars]",						"",				"md_windu_tcw",					"macewindu",			"model_cw",						"windu",					"",						"purple",		"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_tcw/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Mace Windu",						"[Tales of the Jedi]",					"",				"md_windu_totj",				"macewindu",			"model_totj",					"windu",					"",						"purple",		"",			1,		30,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_tcw/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Mace Windu",						"[Episode III - Force Ghost]",			"",				"md_windu_ghost",				"macewindu",			"model_ghost",					"windu",					"",						"purple",		"",			3,		28,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mace_windu/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MACE_WINDU",					 qtrue },
	{ "Micah Giiett",					"[The Clone Wars]",						"",				"md_micah_robed",				"micah_giiett",			"model_robed",					"coleman",					"coleman",				"yellow",		"yellow",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_MICAH_GIIETT",				qfalse },
	{ "Nahdar Vebb",					"[The Clone Wars]",						"",				"md_nahdar",					"nahdar",				"model_default",				"quigon",					"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_NAHDAR_VEBB",				qfalse },
	{ "Nahdar Vebb",					"[The Clone Wars - Robed]",				"",				"md_nahdar_robed",				"nahdar",				"model_robed",					"quigon",					"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_NAHDAR_VEBB",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode III]",						"",				"md_obi_ep3",					"obiwan_ep3",			"model_default",				"obiwan_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				qfalse },
	{ "Obi-Wan Kenobi",					"[Episode III - Robed]",				"",				"md_obi_ep3_robed",				"obiwan_ep3",			"model_robed",					"obiwan_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode III - Hooded]",				"",				"md_obi_ep3_hooded",			"obiwan_ep3",			"model_hood",					"obiwan_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode III - Mustafar Worn]",		"",				"md_obi_ep3_mus",				"obiwan_ep3",			"model_bw",						"obiwan_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode II]",							"",				"md_obi_ep2",					"obiwan_ep2",			"model_default",				"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode II - Robed]",					"",				"md_obi_ep2_robed",				"obiwan_ep2",			"model_robed",					"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode II - Hooded]",				"",				"md_obi_ep2_hooded",			"obiwan_ep2",			"model_hooded",					"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep2/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode I]",							"",				"md_obi_ep1",					"obiwan_ep1",			"model_default",				"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode I - Robed]",					"",				"md_obi_ep1_robed",				"obiwan_ep1",			"model_robed",					"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Episode I - Hooded]",					"",				"md_obi_ep1_hooded",			"obiwan_ep1",			"model_hooded",					"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Kenobi - Tatooine]",					"",				"md_obi_preanh",				"obiwan_jabiim",		"model_defaultb",				"obiwan_owk",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Kenobi - Tatooine Robed]",			"",				"md_obi_preanh_desert",			"obiwan_jabiim",		"model_robedc",					"obiwan_owk",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Kenobi - Jabiim]",					"",				"md_obi_jabiim",				"obiwan_jabiim",		"model_default",				"obiwan_owk",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Kenobi - Jabiim Robed]",				"",				"md_obi_jabiim_robed",			"obiwan_jabiim",		"model_robed",					"obiwan_owk",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Old Wounds - Exiled]",				"",				"md_obi_exile",					"obiwan_ep3",			"model_exile",					"obiwan_owk",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_ep3/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[The Clone Wars]",						"",				"md_obi_tcw",					"obiwan_tcw",			"model_default",				"obiwan_ep3",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_tcw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Clone Wars 2003 - General]",			"",				"md_obi_cw",					"obiwan_cw",			"model_default",				"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_cw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Obi-Wan Kenobi",					"[Clone Wars 2003 - General]",			"",				"md_obi_cw_helmet",				"obiwan_cw",			"model_helmet",					"obiwan_ep1",				"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/obiwan_cw/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_OBI_WAN_KENOBI",				 qtrue },
	{ "Oppo Rancisis",					"[Episode I-III]",						"",				"md_oppo_rancisis",				"oppo_rancisis",		"model_default",				"oppo",						"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_OPPO_RANCISIS",				qfalse },
	{ "Pablo Jill",						"[Episode I-III]",						"",				"md_ongree",					"ongree",				"model_robed",					"coleman",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ongree/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PABLO_JILL",					qfalse },
	{ "Padme Amidala",					"[Episode I - Queen]",					"",				"queen_amidala",				"queen_amidala",		"model_default",				"menu_wp_jango",			"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/Queenamidala/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PADME_AMIDALA",				qfalse },
	{ "Padme Amidala",					"[Episode II - Geonosis]",				"",				"md_pad_ga",					"padme_ep2",			"model_default_bw",				"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_REPUBLIC,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/padme/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PADME_AMIDALA",				 qtrue },
	{ "Padme Amidala",					"[Episode III - Nightgown]",			"",				"md_pad_po",					"Padme_senate",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/padme/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PADME_AMIDALA",				 qtrue },
	{ "Padme Amidala",					"[Episode III - Pregnant]",				"",				"md_padme_mus",					"Padme_Mus",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/padme/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PADME_AMIDALA",				 qtrue },
	{ "Plo Koon",						"[Episode I-III]",						"",				"md_plo_koon",					"plo_koon",				"model_default",				"plo_koon",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/plo_koon/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PLO_KOON",					qfalse },
	{ "Plo Koon",						"[The Clone Wars]",						"",				"md_plo_tcw",					"plo_tcw",				"model_default",				"plo_koon",					"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/plo_koon/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PLO_KOON",					 qtrue },
	{ "Plo Koon",						"[Jedi Power Battles]",					"",				"md_plo_jpb",					"plo_koon",				"model_jpb",					"plo_koon",					"",						"yellow",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/plo_koon/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_PLO_KOON",					 qtrue },
	{ "Pong Krell",						"[The Clone Wars]",						"",				"md_pong_krell",				"pong_krell",			"model_default",				"pong_krell",				"pong_krell",			"blue",			"green",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/pong_krell/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PONG_KRELL",					qfalse },
	{ "Que-Mars Redath-Gom",			"[The Clone Wars]",						"",				"md_redath_robed",				"redathgom",			"model_robed",					"saesee",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sora_bulq/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_QUE_MARS_REDATH_GOM",		qfalse },
	{ "Qui-Gon Jinn",					"[Episode I]",							"",				"md_quigon",					"quigon",				"model_default",				"quigon",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quigon/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QUI_GON_JINN",				qfalse },
	{ "Qui-Gon Jinn",					"[Episode I - Robed]",					"",				"md_quigon_robed",				"quigon",				"model_robed",					"quigon",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quigon/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QUI_GON_JINN",				 qtrue },
	{ "Qui-Gon Jinn",					"[Episode I - Poncho]",					"",				"md_quigon_poncho",				"quigon",				"model_poncho",					"quigon",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quigon/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QUI_GON_JINN",				 qtrue },
	{ "Qui-Gon Jinn",					"[Force Ghost]",						"",				"md_quigon_ghost",				"quigon",				"model_ghost",					"quigon",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quigon/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QUI_GON_JINN",				 qtrue },
	{ "Quinlan Vos",					"[The Clone Wars]",						"",				"md_quinlan",					"quinlan_vos",			"model_default",				"quinlan",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quinlan/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QUINLAN_VOS",				qfalse },
	{ "Satine Kryze",					"[The Clone Wars]",						"",				"md_duchess_satine",			"satine",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_SATINE_KRYZE",				qfalse },
	{ "Saesee Tiin",					"[Episode I-III]",						"",				"md_saesee",					"saesee_tiin",			"model_default",				"saesee",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saesee/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SAESEE_TIIN",				qfalse },
	{ "Saesee Tiin",					"[Episode I-III - Robed]",				"",				"md_saesee_robed",				"saesee_tiin",			"model_robed",					"saesee",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/saesee/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SAESEE_TIIN",				 qtrue },
	{ "Sarissa Jeng",					"[The Clone Wars]",						"",				"md_sarissa_jeng",				"sarissa_jeng",			"model_default",				"luminara",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_SARISSA_JENG",				qfalse },
	{ "Shaak Ti",						"[Episode I-III]",						"",				"md_shaak_ti",					"shaak_ti",				"model_default",				"shaak",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shaak_ti/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SHAAK_TI",					qfalse },
	{ "Shaak Ti",						"[The Force Unleashed - Felucia]",		"",				"md_shaakti_tfu",				"shaakti_TFU",			"model_default",				"shaak",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shaak_ti/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SHAAK_TI",					 qtrue },
	{ "Shakkra Kien",					"[The Clone Wars]",						"",				"md_guardboss_jt",				"jtguard_boss",			"model_default",				"temple_guard",				"",						"orange",		"",			7,		128,	ERA_REPUBLIC,		BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jtguard/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SHAKKRA_KIEN",				qfalse },
	{ "Sora Bulq",						"[The Clone Wars]",						"",				"md_sora",						"sora_bulq",			"model_default",				"saesee",					"",						"blue",			"",			1,		10,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sora_bulq/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SORA_BULQ",					qfalse },
	{ "Serra Keto",						"[Episode III]",						"",				"md_serra",						"serraketo",			"model_default",				"quigon",					"quigon",				"green",		"green",	6,		64,		ERA_REPUBLIC,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/serraketo/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_SERRA_KETO",					qfalse },
	{ "Sol",							"[The Acolyte]",						"",				"md_sol",						"sol",					"model_default",				"sol",						"",						"blue",			"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sol/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SOL",						qfalse },
	{ "Sol",							"[The Acolyte - Robed]",				"",				"md_sol_robed",					"sol",					"model_robed",					"sol",						"",						"blue",			"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sol/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SOL",						 qtrue },
	{ "Sol",							"[The Acolyte - Ceremonial]",			"",				"md_sol_c",						"sol",					"model_ceremonial",				"sol",						"",						"blue",			"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sol/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SOL",						 qtrue },
	{ "Sol",							"[The Acolyte - Ceremonial Robed]",		"",				"md_sol_c_robed",				"sol",					"model_ceremonial_robed",		"sol",						"",						"blue",			"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sol/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SOL",						 qtrue },
	{ "Stass Allie",					"[Episode I-III]",						"",				"md_stass_allie",				"stass_allie",			"model_default",				"coleman",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_STASS_ALLIE",				qfalse },
	{ "Stass Allie",					"[Episode I-III - Robed]",				"",				"md_stass_allie_robed",			"stass_allie",			"model_robed",					"coleman",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_STASS_ALLIE",				 qtrue },
	{ "Tarados Gon",					"[The Clone Wars]",						"",				"md_tarados",					"tarados_gon",			"model_default",				"luminara",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedibrute/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_TARADOS_GON",				qfalse },
	{ "Tera Sinube",					"[The Clone Wars]",						"",				"md_tera_sinube",				"tera_sinube",			"model_default",				"sinube",					"",						"white",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_TERA_SINUBE",				qfalse },
	{ "Thongla Jur",					"[The Clone Wars]",						"",				"md_thongla_jur",				"thongla_jur",			"model_default",				"windu",					"",						"green",		"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.9f,	"@MD_CHAR_DESC_THONGLA_JUR",				qfalse },
	{ "Tiplar",							"[The Clone Wars]",						"",				"md_tiplar",					"tiplee",				"model_tiplar",					"shaak",					"",						"green",		"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tiplee/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TIPLAR",						qfalse },
	{ "Tiplee",							"[The Clone Wars]",						"",				"md_tiplee",					"tiplee",				"model_default",				"shaak",					"",						"blue",			"",			1,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tiplee/misc/gloat2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TIPLEE",						qfalse },
	{ "Tsui Choi",						"[The Clone Wars]",						"",				"md_tsuichoi",					"tsuichoi",				"model_default",				"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.8f,	"@MD_CHAR_DESC_TSUI_CHOI",					qfalse },
	{ "Vernestra Rwoh",					"[The Acolyte]",						"",				"md_vernestra",					"vernestra",			"model_default",				"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					qfalse },
	{ "Vernestra Rwoh",					"[The Acolyte - Robed]",				"",				"md_vernestra_robed",			"vernestra",			"model_robed",					"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Hooded]",				"",				"md_vernestra_hooded",			"vernestra",			"model_hooded",					"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Casual]",				"",				"md_vernestra_casual",			"vernestra",			"model_casual",					"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Casual Robed]",			"",				"md_vernestra_casual_robed",	"vernestra",			"model_casual_robed",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Casual Hooded]",		"",				"md_vernestra_casual_hooded",	"vernestra",			"model_casual_hooded",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Ceremonial]",			"",				"md_vernestra_ceremonial",		"vernestra",			"model_ceremonial",				"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Ceremonial Robed]",		"",				"md_vernestra_ceremonial_robed", "vernestra",			"model_ceremonial_robed",		"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Ceremonial Hooded]",	"",				"md_vernestra_ceremonial_hooded", "vernestra",			"model_ceremonial_hooded",		"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young]",				"",				"md_vernestra_young",			"vernestra",			"model_young",					"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young Robed]",			"",				"md_vernestra_young_robed",		"vernestra",			"model_young_robed",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young Hooded]",			"",				"md_vernestra_young_hooded",	"vernestra",			"model_young_hooded",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young Ceremonial]",		"",				"md_vernestra_young_c",			"vernestra",			"model_young_c",				"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young Ceremonial Robed]", "",			"md_vernestra_young_c_robed",	"vernestra",			"model_young_c_robed",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Vernestra Rwoh",					"[The Acolyte - Young Ceremonial Hooded]", "",			"md_vernestra_young_c_hooded",	"vernestra",			"model_young_c_hooded",			"vernestra",				"",						"purple",		"",			2,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/vernestra/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_VERNESTRA",					 qtrue },
	{ "Yaddle",							"[Episode I]",							"",				"md_yaddle",					"yaddle",				"model_default",				"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yaddle/misc/taunt1.mp3",				"",		0.7f,	"@MD_CHAR_DESC_YADDLE",						qfalse },
	{ "Yarael Poof",					"[Episode I-III]",						"",				"md_yarael",					"yarael",				"model_default",				"yarael",					"",						"blue",			"",			1,		14,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yarael/misc/taunt4.mp3",				"",		0.9f,	"@MD_CHAR_DESC_YARAEL_POOF",				qfalse },
	{ "Yoda",							"[Episode III]",						"",				"md_yoda",						"yoda",					"model_default",				"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt3.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						qfalse },
	{ "Yoda",							"[Episode I-II]",						"",				"md_yoda_ep2",					"yoda",					"model_ep2",					"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt1.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Yoda",							"[Episode V]",							"",				"md_yoda_ot",					"yoda",					"model_OT",						"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt1.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Yoda",							"[Episode VI - Force Ghost]",			"",				"md_yoda_ghost",				"yoda",					"model_ghost",					"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt1.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Yoda",							"[High Republic]",						"",				"md_yoda_hr",					"yoda",					"model_hr",						"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt1.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Yoda",							"[The Clone Wars]",						"",				"md_yoda_cw",					"yoda",					"model_cw",						"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda/misc/taunt1.mp3",					"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Shadow Yoda",					"[The Clone Wars - Shadow]",			"",				"md_yoda_shadow",				"yoda_shadow",			"model_default",				"",							"",						"",				"",			5,		32,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yoda_shadow/misc/taunt1.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YODA",						 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling",					"youngling",			"model_default",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					qfalse },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_h",				"youngling",			"model_default_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_brunet",			"youngling",			"model_brunet",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_brunet_h",		"youngling",			"model_brunet_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_brunet2",			"youngling",			"model_brunet2",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_brunet2_h",		"youngling",			"model_brunet2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_asia",			"youngling",			"model_asia",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_asia_h",			"youngling",			"model_asia_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_asia2",			"youngling",			"model_asia2",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_asia2_h",			"youngling",			"model_asia2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_indi",			"youngling",			"model_indi",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_indi_h",			"youngling",			"model_indi_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_indi2",			"youngling",			"model_indi2",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_indi2_h",			"youngling",			"model_indi2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri",			"youngling",			"model_afri",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri_h",			"youngling",			"model_afri_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri2",			"youngling",			"model_afri2",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri2_h",			"youngling",			"model_afri2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri3",			"youngling",			"model_afri3",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri3_h",			"youngling",			"model_afri3_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri4",			"youngling",			"model_afri4",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_afri4_h",			"youngling",			"model_afri4_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_blonde",			"youngling",			"model_blonde",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngling_blonde_h",		"youngling",			"model_blonde_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem",					"youngfem",				"model_default",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_h",				"youngfem",				"model_default_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_brunet",			"youngfem",				"model_brunet",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_brunet_h",			"youngfem",				"model_brunet_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_brunet2",			"youngfem",				"model_brunet2",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_brunet2_h",		"youngfem",				"model_brunet2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_asia",				"youngfem",				"model_asia",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_asia_h",			"youngfem",				"model_asia_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_asia2",			"youngfem",				"model_asia2",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_asia2_h",			"youngfem",				"model_asia2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_indi",				"youngfem",				"model_indi",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_indi_h",			"youngfem",				"model_indi_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_indi2",			"youngfem",				"model_indi2",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_indi2_h",			"youngfem",				"model_indi2_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_afri",				"youngfem",				"model_afri",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_afri_h",			"youngfem",				"model_afri_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_afri4",			"youngfem",				"model_afri4",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_afri4_h",			"youngfem",				"model_afri4_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_blonde",			"youngfem",				"model_blonde",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngfem_blonde_h",			"youngfem",				"model_blonde_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien",				"youngalien",			"model_default",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien_h",				"youngalien",			"model_helmet",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien2",				"youngalien",			"model_cerean",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien2_h",				"youngalien",			"model_cerean_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien3",				"youngalien",			"model_rodian",					"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien3_h",				"youngalien",			"model_rodian_helmet",			"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien4",				"youngalien",			"model_nautolan",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien4_h",				"youngalien",			"model_nautolan_helmet",		"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien5",				"youngalien",			"model_nautolan_y",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien5_h",				"youngalien",			"model_nautolan_y_helmet",		"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien6",				"youngalien",			"model_nautolan_p",				"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Youngling",						"[Episode I-III]",						"",				"md_youngalien6_h",				"youngalien",			"model_nautolan_p_helmet",		"",							"",						"",				"",			1,		14,		ERA_REPUBLIC,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/youngling/misc/taunt4.mp3",			"",		0.7f,	"@MD_CHAR_DESC_YOUNGLING",					 qtrue },
	{ "Zett Jukassa",					"[Episode III]",						"",				"md_zett_jukassa",				"zett_jukassa",			"model_default",				"coleman",					"",						"blue",			"",			2,		6,		ERA_REPUBLIC,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_ZETT_JUKASSA",				qfalse },

	// Separatist Alliance
	{ "Asajj Ventress",					"[The Clone Wars]",						"",				"md_ventress",					"asajj",				"model_default",				"ventress_tcw",				"ventress_tcw",			"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/assajj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ASAJJ_VENTRESS",				qfalse },
	{ "Asajj Ventress",					"[The Clone Wars - Staff]",				"",				"md_ven_dual",					"asajj",				"model_default",				"ventress_tcw_dual",		"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/assajj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ASAJJ_VENTRESS",				 qtrue },
	{ "Asajj Ventress",					"[The Clone Wars - Nightsister]",		"",				"md_ven_ns",					"asajj",				"model_ns",						"ventress_tcw",				"ventress_tcw",			"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/assajj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ASAJJ_VENTRESS",				 qtrue },
	{ "Asajj Ventress",					"[The Clone Wars - Bounty Hunter]",		"",				"md_ven_bh",					"asajj_bh",				"model_default",				"ventress_tcw",				"ventress_tcw",			"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/assajj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ASAJJ_VENTRESS",				 qtrue },
	{ "Asajj Ventress",					"[The Clone Wars - Disguised]",			"",				"md_ven_dg",					"asajj_bh",				"model_disguise",				"ventress_tcw",				"ventress_tcw",			"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/assajj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ASAJJ_VENTRESS",				 qtrue },
	{ "B1 Battle Droid",				"[Episode I-III - Infantry]",			"",				"battledroid",					"battledroid",			"model_default",				"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			qfalse },
	{ "B1 Battle Droid",				"[Episode I-III - Security]",			"",				"battledroid_security",			"battledroid",			"model_security",				"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			 qtrue },
	{ "B1 Battle Droid",				"[Episode I-III - Pilot]",				"",				"battledroid_pilot",			"battledroid",			"model_pilot",					"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			 qtrue },
	{ "B1 Battle Droid",				"[Episode I-III - Commander]",			"",				"battledroid_comm",				"battledroid",			"model_comm",					"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			 qtrue },
	{ "B1 Battle Droid",				"[Episode I-III - Sniper]",				"",				"battledroid_sniper",			"battledroid",			"model_sniper",					"menu_wp_disruptor",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			 qtrue },
	{ "B1 Battle Droid",				"[Episode II - Geonosis]",				"",				"battledroid_geonosis",			"battledroid",			"model_geonosis",				"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/battledroid/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_B1_BATTLE_DROID",			 qtrue },
	{ "B2 Super Battle Droid",			"[Episode I-III]",						"",				"md_sbd_am",					"SBD",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sbd/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_B2_SUPER_BATTLE_DROID",		qfalse },
	{ "BX-Series Droid Commando",		"[The Clone Wars]",						"",				"bxdroid",						"bxdroid",				"model_default",				"menu_wp_battledroid",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bxdroid/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BX_SERIES_DROID_COMMANDO",	qfalse },
	{ "BX-Series Droid Commando",		"[The Clone Wars - Vibrosword]",		"",				"bxdroid_vibrosword",			"bxdroid",				"model_default",				"droid_vibrosword",			"",						"",				"",			1,		14,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bxdroid/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BX_SERIES_DROID_COMMANDO",	 qtrue },
	{ "Cad Bane",						"[The Clone Wars]",						"",				"md_cadbane",					"cadbane",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cadbane/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CAD_BANE",					qfalse },
	{ "Count Dooku",					"[Episode II-III]",						"",				"md_dooku",						"dooku",				"model_default",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				qfalse },
	{ "Count Dooku",					"[The Clone Wars]",						"",				"md_dooku_tcw_unrobed",			"dooku_tcw",			"model_unrobed",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Count Dooku",					"[The Clone Wars - Robed]",				"",				"md_dooku_tcw",					"dooku_tcw",			"model_default",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Count Dooku",					"[The Clone Wars - Dark Ritual]",		"",				"md_dooku_dr",					"dooku_dr",				"model_default",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Count Dooku",					"[The Clone Wars - Pyjama]",			"",				"md_dooku_pj",					"dooku_pyjama",			"model_default",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Count Dooku",					"[The Clone Wars - Pyjama Shoeless]",	"",				"md_dooku_pj_sl",				"dooku_pyjama",			"model_shoeless",				"dooku",					"",						"red",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Count Dooku",					"[Tales of the Jedi]",					"",				"md_dooku_totj",				"dooku_totj",			"model_default",				"dooku_jedi",				"",						"blue",			"",			4,		48,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dooku/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_COUNT_DOOKU",				 qtrue },
	{ "Darth Maul",						"[Episode I]",							"",				"md_maul",						"darthmaul",			"model_default",				"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_bf2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					qfalse },
	{ "Darth Maul",						"[Episode I - Robed]",					"",				"md_maul_robed",				"darthmaul",			"model_robed",					"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_bf2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Episode I - Hooded]",					"",				"md_maul_hooded",				"darthmaul",			"model_hood",					"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_bf2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Episode I - Warrior]",				"",				"md_maul_wots",					"darthmaul",			"model_noshirt_gloves",			"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_bf2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[The Clone Wars]",						"",				"md_maul_tcw",					"maul_tcw",				"model_default",				"single_maul",				"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_tcw/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[The Clone Wars - Hooded]",			"",				"md_maul_tcw_hood",				"maul_tcw",				"model_hood",					"single_maul",				"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_tcw/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[The Clone Wars - Reborn]",			"",				"md_maul_cyber_tcw",			"maul_cyber_tcw",		"model_default",				"single_maul",				"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_tcw/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[The Clone Wars - Darksaber]",			"",				"md_maul_tcw_dual",				"maul_tcw",				"model_default",				"single_maul",				"darksaber_tcw",		"red",			"black",	6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_tcw/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[The Clone Wars - Staff]",				"",				"md_maul_tcw_staff",			"maul_tcw",				"model_default",				"maul_tcw",					"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_tcw/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels]",								"",				"md_maul_rebels",				"maul_rebels",			"model_default",				"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels - Hooded]",					"",				"md_maul_rebels3",				"maul_rebels",			"model_shirtless_hooded",		"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels - Cowel]",						"",				"md_maul_rebels4",				"maul_rebels",			"model_shirtless_cowelbase",	"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels - Coweless]",					"",				"md_maul_rebels2",				"maul_rebels",			"model_shirtless",				"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels - Tatooine]",					"",				"md_maul_rebels5",				"maul_rebels",			"model_desert",					"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Rebels - Twin Suns Duel]",			"",				"md_maul_rebels6",				"maul_rebels",			"model_twinsuns",				"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Solo - Crimson Dawn]",				"",				"md_maul_solo",					"maul_tcw",				"model_solo",					"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Solo - Crimson Dawn Hooded]",			"",				"md_maul_solo_hood",			"maul_tcw",				"model_solo_hood",				"maul_rebels",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maul_rebels/misc/gloat3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Old Wounds]",							"",				"md_mau_luke",					"cyber_maul",			"model_default",				"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cyber_maul/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Old Wounds - Robed]",					"",				"md_mau_luke_robed",			"cyber_maul",			"model_robed",					"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cyber_maul/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Maul",						"[Old Wounds - Hooded]",				"",				"md_mau_luke_hooded",			"cyber_maul",			"model_hood",					"dual_maul",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_CIN_8,							BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cyber_maul/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_MAUL",					 qtrue },
	{ "Darth Plagueis",					"[Episode I]",							"",				"md_plagueis",					"darthplagueis",		"model_default",				"yarael",					"",						"red",			"",			1,		14,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthplagueis/misc/victory1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_PLAGUESIS",			qfalse },
	{ "Darth Sidious",					"[Episode I]",							"",				"md_sidious",					"palpatine",			"model_senate",					"sidious",					"",						"red",			"",			5,		62,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_sith/misc/taunt4.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				qfalse },
	{ "Darth Sidious",					"[Episode I-II]",						"",				"md_sidious_ep2",				"palpatine",			"model_robed",					"sidious",					"",						"red",			"",			5,		62,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_sith/misc/gloat3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				 qtrue },
	{ "Darth Sidious",					"[Episode III]",						"",				"md_sidious_ep3_red",			"palpatine",			"model_sith_hood",				"sidious",					"",						"red",			"",			5,		62,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_sith/misc/gloat3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				 qtrue },
	{ "Darth Sidious",					"[Episode III - Robed]",				"",				"md_sidious_ep3_robed",			"palpatine",			"model_sith_hood2",				"sidious2_m",				"",						"red",			"",			5,		62,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_sith/misc/taunt4.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				 qtrue },
	{ "Sheev Palpatine",				"[Episode III - Senate]",				"",				"md_palpatine",					"palpatine",			"model_default",				"sidious",					"",						"red",			"",			5,		62,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				 qtrue },
	{ "Darth Sidious",					"[The Clone Wars]",						"",				"md_sidious_tcw",				"palpatine",			"model_robed_tcw",				"sidious2",					"sidious",				"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_sith/misc/gloat3.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_SIDIOUS",				 qtrue },
	{ "Droideka",						"[Episode I-III]",						"",				"md_dro_am",					"droideka",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.4f,	"@MD_CHAR_DESC_DROIDEKA",					qfalse },
	{ "Durge",							"[The Clone Wars]",						"",				"md_durge",						"durge",				"model_default",				"menu_wp_rocket_launcher",	"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/durge/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DURGE",						qfalse },
	{ "Durge",							"[The Clone Wars - Jetpack]",			"",				"md_durge_jetpack",				"durge",				"model_jetpack",				"menu_wp_rocket_launcher",	"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/durge/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DURGE",						 qtrue },
	{ "Embo",							"[The Clone Wars]",						"",				"md_embo",						"embo",					"model_default",				"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/embo/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_EMBO",						qfalse },
	{ "General Grievous",				"[Episode III]",						"",				"md_grievous",					"grievous_fa",			"model_nocape",				"single_1",					"single_1",				"blue",			"green",	6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/grievous_bf2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GENERAL_GRIEVOUS",			qfalse },
	{ "General Grievous",				"[Episode III - Robed]",				"",				"md_grievous_robed",			"grievous_fa",			"model_default",				"single_1",					"single_1",				"blue",			"green",	6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/grievous_bf2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GENERAL_GRIEVOUS",			 qtrue },
	{ "Hondo Ohnaka",					"[The Clone Wars]",						"",				"md_hondo",						"hondo",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hondo/misc/taunt2.mp3"		,			"",		1.0f,	"@MD_CHAR_DESC_HONDO_OHNAKA",				qfalse },
	{ "Jango Fett",						"[Episode II]",							"",				"md_jango",						"jangofett",			"model_default",				"menu_wp_jango",			"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jango_bf2/misc/anger2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JANGO_FETT",					qfalse },
	{ "Jango Fett",						"[Episode II - Geonosis]",				"",				"md_jango_geo",					"jangofett",			"model_jetpack2",				"menu_wp_jango",			"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jango_bf2/misc/anger2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JANGO_FETT",					 qtrue },
	{ "Jango Fett",						"[Episode II - Geonosis No Helmet]",	"",				"md_jango_geo_nh",				"jangofett",			"model_helmetless",				"menu_wp_jango",			"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jango_bf2/misc/anger2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JANGO_FETT",					 qtrue },
	{ "Jango Fett",						"[Episode II - Dual Pistols]",			"",				"md_jango_dual",				"jangofett",			"model_default",				"menu_wp_jango",			"menu_wp_jango",		"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jango_bf2/misc/anger2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JANGO_FETT",					 qtrue },
	{ "Jedi Hunter Droid",				"[The Clone Wars]",						"",				"jhd",							"jhd",					"model_default_cape",			"single_2",					"single_2",				"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jhd/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_JEDI_HUNTER_DROID",			qfalse },
	{ "Jedi Hunter Droid",				"[The Clone Wars - Prototype]",			"",				"md_jhd_proto",					"jhd",					"model_alloy_cape",				"single_2",					"single_2",				"red",			"red",		6,		64,		ERA_SEPARATIST,		BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jhd/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_JEDI_HUNTER_DROID",			 qtrue },
	{ "Magnaguard",						"[Episode III - Grievous's Bodyguard]",	"",				"md_magnaguard",				"magnaguard",			"model_utapau",					"electrostaff",				"",						"",				"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/magnaguard/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MAGNAGUARD",					qfalse },
	{ "Magnaguard",						"[The Clone Wars - Dooku's Bodyguard]",	"",				"md_magnaguard_tcw",			"magnaguard",			"model_tcw",					"magnaguard_staff2",		"",						"",				"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/magnaguard/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_MAGNAGUARD",					 qtrue },
	{ "Mandalorian",					"[The Clone Wars - Death Watch]",		"",				"md_mando_dw",					"deathwatch",			"model_default",				"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mando_dw/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_WATCH",				qfalse },
	{ "Mandalorian",					"[The Clone Wars - Death Watch]",		"",				"md_mando_maul",				"deathwatch",			"model_red",					"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mando_maul/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_WATCH_MAUL",			 qtrue },
	{ "Mandalorian",					"[The Clone Wars - Death Watch Warrior]", "",			"md_mando_maul2",				"deathwatch",			"model_redhand",				"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mando_maul/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_WATCH_MAUL",			 qtrue },
	{ "Mandalorian",					"[The Clone Wars - Death Watch Super Commando]", "",	"md_mando_maul3",				"deathwatch",			"model_mauldalorian",			"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mando_maul/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_WATCH_MAUL",			 qtrue },
	{ "Mother Talzin",					"[The Clone Wars]",						"",				"md_mother_talzin",				"MotherTalzin",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_MOTHER_TALZIN",				qfalse },
	{ "Neimoidian Guard",				"[Episode III]",						"",				"md_gua_am",					"NeimoidianSecurity",	"model_default",				"electrostaff",				"",						"",				"",			7,		128,	ERA_SEPARATIST,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/neimoidian_guard/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_NEIMOIDIAN_GUARD",			qfalse },
	{ "Neimoidian Brute",				"[Episode III]",						"",				"md_gua2_am",					"neimoidian_guard",		"model_default",				"gammobaxe",				"",						"",				"",			7,		128,	ERA_SEPARATIST,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/neimoidian_guard/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_NEIMOIDIAN_BRUTE",			 qtrue },
	{ "Nute Gunray",					"[Episode I-III]",						"",				"md_gunray",					"gunray_ep3",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gunray/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_NUTE_GUNRAY",				qfalse },
	{ "Pre Vizsla",						"[The Clone Wars - Season 2]",			"",				"md_mando_vizsla",				"deathwatch",			"model_vizsla",					"darksaber_tcw",			"",						"black",		"",			5,		36,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRE_VIZSLA",					qfalse },
	{ "Pre Vizsla",						"[The Clone Wars - Season 4]",			"",				"md_mando_vizsla2",				"deathwatch",			"model_vizsla2",				"darksaber_tcw",			"",						"black",		"",			5,		36,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRE_VIZSLA",					 qtrue },
	{ "Qimir",							"[The Acolyte]",						"",				"md_qimir",						"qimir",				"model_default",				"qimir",					"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/qimir_nm/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QIMIR",						qfalse },
	{ "Qimir",							"[The Acolyte - Masked]",				"",				"md_qimir_masked",				"qimir",				"model_masked",					"qimir",					"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/qimir/misc/victory3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QIMIR",						 qtrue },
	{ "Qimir",							"[The Acolyte - Shirt]",				"",				"md_qimir_shirt",				"qimir",				"model_shirt",					"qimir",					"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/qimir_nm/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QIMIR",						 qtrue },
	{ "Qimir",							"[The Acolyte - Shirtless]",			"",				"md_qimir_shirtless",			"qimir",				"model_shirtless",				"qimir",					"",						"red",			"",			5,		46,		ERA_SEPARATIST,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/qimir_nm/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_QIMIR",						 qtrue },
	{ "Savage Opress",					"[The Clone Wars]",						"",				"md_savage",					"savage_opress",		"model_default",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				qfalse },
	{ "Savage Opress",					"[The Clone Wars - Shirtless]",			"",				"md_savage_sl",					"savage_opress",		"model_shirtless",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Broken Horn]",		"",				"md_savage_bhorn",				"savage_opress",		"model_bhorn",					"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Necklace]",			"",				"md_savage_necklace",			"savage_opress",		"model_necklace",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Necklace Glowing]",	"",				"md_savage_necklace_g",			"savage_opress",		"model_necklace_glow",			"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Armless]",			"",				"md_savage_al",					"savage_opress",		"model_armless",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Robotic Arm]",		"",				"md_savage_robotic",			"savage_opress",		"model_robotic",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Savage Opress",					"[The Clone Wars - Bandaged]",			"",				"md_savage_robotic_b",			"savage_opress",		"model_robotic_b",				"dual_opress",				"",						"red",			"",			7,		128,	ERA_SEPARATIST,		BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/savage_opress/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_SAVAGE_OPRESS",				 qtrue },
	{ "Shu Mai",						"[Episode II-III]",						"",				"md_shu_mai",					"shu_mai",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_SHU_MAI",					qfalse },
	{ "Tusken Raider",					"[Episode II-IV]",						"",				"md_tus1_tc",					"tusken_ep1n2",			"model_default",				"menu_wp_tusken_staff",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tusken/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TUSKAN_RAIDER",				qfalse },
	{ "Tusken Sniper",					"[Episode II-IV]",						"",				"md_tus2_tc",					"tusken_ep1n2",			"model_default",				"menu_wp_tusken_rifle",		"",						"",				"",			0,		0,		ERA_SEPARATIST,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tusken/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TUSKAN_RAIDER",				 qtrue },
	{ "Tusken Chieftain",				"[Episode II-IV]",						"",				"md_tus5_tc",					"tusken_quarak",		"model_ep2",					"tusken_chieftain_gaffi",	"",						"",				"",			7,		128,	ERA_SEPARATIST,		BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tusken/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TUSKAN_RAIDER",				 qtrue },
	{ "Wat Tambor",						"[Episode II-III]",						"",				"md_wat_tambor",				"wat_tambor",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_SEPARATIST,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/wat_tambor/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_WAT_TAMBOR",					qfalse },

	// Rebel Alliance
	{ "A'Sharad Hett",					"[Star Wars Legacy]",					"",				"md_asharad",					"asharad_hett",			"model_default",				"asharad",					"asharad2",				"green",		"green",	6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/asharad_hett/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_A_SHARAD_HETT",				qfalse },
	{ "A'Sharad Hett",					"[Star Wars Legacy - Tusken Mask]",		"",				"md_asharad_tus",				"asharad_hett",			"model_tusken",					"asharad",					"asharad2",				"green",		"green",	6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/asharad_hett/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_A_SHARAD_HETT",				 qtrue },
	{ "Admiral Ackbar",					"[Episode VI]",							"",				"md_ackbar",					"ackbar",				"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ackbar/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ADMIRAL_ACKBAR",				qfalse },
	{ "Baze Malbus",					"[Rogue One]",							"",				"md_baze_malbus",				"Baze",					"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/baze/misc/victory2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BAZE_MALBUS",				qfalse },
	{ "Ben Kenobi",						"[Episode IV - Robed]",					"",				"md_ben_robed",					"obiwan_ot",			"model_default_robed",			"obiwan_ep4",				"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/benkenobi/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BEN_KENOBI",					qfalse },
	{ "Ben Kenobi",						"[Episode IV - Hooded]",				"",				"md_ben_hooded",				"obiwan_ot",			"model_default_hooded",			"obiwan_ep4",				"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/benkenobi/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BEN_KENOBI",					 qtrue },
	{ "Ben Kenobi",						"[Episode V - Force Ghost]",			"",				"md_ben_ghost",					"obiwan_ot",			"model_ghost",					"obiwan_ep4",				"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/benkenobi/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BEN_KENOBI",					 qtrue },
	{ "Bespin Security",				"[Episode V]",							"",				"bespincop",					"bespin_cop",			"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bespincop1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BESPIN_SECURITY",			qfalse },
	{ "Bespin Pilot",					"[Episode V]",							"",				"bespinpilot",					"bespilot",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bespincop1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BESPIN_SECURITY",			 qtrue },
	{ "Bespin Elite",					"[Episode V]",							"",				"bespinelite",					"bescopelite",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bespincop2/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BESPIN_SECURITY",			 qtrue },
	{ "Lobot",							"[Episode V]",							"",				"bespinlobot",					"Psk_Lobot",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bespincop2/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BESPIN_SECURITY",			 qtrue },
	{ "Lobot",							"[Episode V]",							"",				"bespinlobot2",					"Psk_Lobot",			"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bespincop1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BESPIN_SECURITY",			 qtrue },
	{ "Bodhi Rook",						"[Rogue One]",							"",				"md_bodhi",						"bodhi",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bodhi/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BODHI_ROOK",					qfalse },
	{ "C-3PO",							"[Episode I-IX]",						"",				"md_c3po_char",					"protocol",				"model_ep3",					"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/protocol/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_C3PO",						qfalse },
	{ "Cade Skywalker",					"[Star Wars Legacy]",					"",				"md_cade",						"cade",					"model_default",				"anakin_ep3",				"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cade/misc/taunt6.mp3",					"",		1.0f,	"@MD_CHAR_DESC_CADE_SKYWALKER",				qfalse },
	{ "Cal Kestis",						"[Jedi Fallen Order]",					"",				"cal_kestis",					"cal_kestis",			"model_default",				"cal",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					qfalse },
	{ "Cal Kestis",						"[Jedi Fallen Order - Poncho]",			"",				"cal_kestis_cape",				"cal_kestis",			"model_cape",					"cal",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Cal Kestis",						"[Jedi Fallen Order - Staff]",			"",				"cal_kestis_staff",				"cal_kestis",			"model_default2",				"cal_staff",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Cal Kestis",						"[Jedi Fallen Order - Padawan]",		"",				"cal_kestis_jedi",				"cal_kestis_jedi",		"model_default",				"cal",						"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Cal Kestis",						"[Jedi Fallen Order - Inquisitor]",		"",				"cal_inquisitor",				"cal_inquisitor",		"model_default",				"cal_staff",				"",						"red",			"",			7,		128,	ERA_REBELS,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Cal Kestis",						"[Jedi Survivor]",						"",				"cal_survivor",					"cal_survivor",			"model_default",				"cal_js",					"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Cal Kestis",						"[Jedi Survivor - Staff]",				"",				"cal_survivor_staff",			"cal_survivor",			"model_default",				"cal_staff_js",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cal_kestis/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAL_KESTIS",					 qtrue },
	{ "Caleb Dume",						"[Rebels]",								"",				"md_caleb",						"caleb_dume",			"model_default",				"kanan_tbb",				"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/caleb_dume/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CALEB_DUME",					qfalse },
	{ "Caleb Dume",						"[Rebels - Robed]",						"",				"md_caleb_robed",				"caleb_dume",			"model_robed",					"kanan_tbb",				"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/caleb_dume/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CALEB_DUME",					 qtrue },
	{ "Caleb Dume",						"[Rebels - Hooded]",					"",				"md_caleb_hooded",				"caleb_dume",			"model_hooded",					"kanan_tbb",				"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/caleb_dume/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CALEB_DUME",					 qtrue },
	{ "Captain Rex",					"[Rebels]",								"",				"md_rex_old",					"rex_old",				"model_default",				"menu_wp_clonepistol",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rex_rebels/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAPTAIN_REX_OT",				qfalse },
	{ "Captain Rex",					"[Episode VI - Endor]",					"",				"md_rex_endor",					"rex_endor",			"model_default",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rex_rebels/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CAPTAIN_REX_OT",				 qtrue },
	{ "Cassian Andor",					"[Rogue One]",							"",				"md_cassian",					"cassian",				"model_default",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cassian/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CASSIAN_ANDOR",				qfalse },
	{ "Cassian Andor",					"[Rogue One - Parka Jacket]",			"",				"md_cassian_parka",				"cassian",				"model_parka",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cassian/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CASSIAN_ANDOR",				 qtrue },
	{ "Cassian Andor",					"[Rogue One - Protective Vest]",		"",				"md_cassian_vest",				"cassian",				"model_vest",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cassian/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CASSIAN_ANDOR",				 qtrue },
	{ "Cassian Andor",					"[Rogue One - Scarif]",					"",				"md_cassian_scarif",			"cassian",				"model_scarif",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cassian/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CASSIAN_ANDOR",				 qtrue },
	{ "Cere Junda",						"[Jedi Fallen Order]",					"",				"md_cere",						"cere_junda",			"model_default",				"inquisitor_single",		"",						"red",			"",			5,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CERE_JUNDA",					qfalse },
	{ "Cere Junda",						"[Jedi Fallen Order - Jedi]",			"",				"md_cere_jedi",					"cere_jedi",			"model_default",				"luminara",					"",						"green",		"",			5,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CERE_JUNDA",					 qtrue },
	{ "Cere Junda",						"[Jedi Fallen Order - Jedi Robed]",		"",				"md_cere_jedi_robed",			"cere_jedi",			"model_robed",					"luminara",					"",						"green",		"",			5,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CERE_JUNDA",					 qtrue },
	{ "Chewbacca",						"[Episode IV]",							"",				"md_chewie",					"chewbacca",			"model_ot",						"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CHEWBACCA",					qfalse },
	{ "Chewbacca",						"[Episode V - Bespin]",					"",				"md_chewie_bespin",				"chewbacca",			"model_bespin",					"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CHEWBACCA",					 qtrue },
	{ "Chirrut Imwe",					"[Rogue One]",							"",				"md_chirrut",					"Chirrut",				"model_default",				"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chirrut/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CHIRRUT_IMWE",				qfalse },
	{ "Corran Horn",					"[X-Wing Rogue Squadron]",				"",				"md_corran",					"corran",				"model_default",				"galenmarek_alt",			"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CORRAN_HORN",				qfalse },
	{ "Corran Horn",					"[X-Wing Rogue Squadron - Robed]",		"",				"md_corran_robed",				"corran",				"model_robe",					"galenmarek_alt",			"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CORRAN_HORN",				 qtrue },
	{ "Corran Horn",					"[X-Wing Rogue Squadron - Hooded]",		"",				"md_corran_hooded",				"corran",				"model_hood",					"galenmarek_alt",			"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi_spanki/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_CORRAN_HORN",				 qtrue },
	{ "Ezra Bridger",					"[Rebels - Seasons 1-2]",				"",				"md_ezra_s1",					"ezra",					"model_default",				"ezra",						"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ezra/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_EZRA_BRIDGER",				qfalse },
	{ "Ezra Bridger",					"[Rebels - Seasons 3-4]",				"",				"md_ezra",						"ezrabridger",			"model_default",				"ezra2",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/ezra/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_EZRA_BRIDGER",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Jedi Adventure Robes]",	"",		"md_galen",						"stk_adventure_robes",	"model_default",				"starkiller_m",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				qfalse },
	{ "Galen Marek",					"[The Force Unleashed - Temple Exploration]", "",		"md_galen_jt",					"stk_temple_eg",		"model_default",				"starkiller_m",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Corellian Flight Suit]", "",	"md_galen_cor",					"stk_corellian_fs",		"model_default",				"starkiller_m",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Ceremonial Jedi Robes]", "",	"md_galencjr",					"stk_ceremonial_robes",	"model_default",				"galenmarek_cjr_m",			"",						"green",		"",			7,		128,	ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Tie Flightsuit]", "",			"md_galen_tie",					"stk_tiepilot",			"model_default",				"galenmarek",				"galenmarek",			"red",			"red",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Arena Combat]",	"",				"md_galen_arena",				"stk_arena",			"model_default",				"galenmarek",				"galenmarek",			"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Hero's Armor]",	"",				"md_galen_hero",				"stk_rebel_general",	"model_default",				"galenmarek",				"galenmarek",			"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Test Subject Garments]", "",	"md_galen_kamino",				"stk_kamino",			"model_default",				"galenmarek",				"galenmarek",			"red",			"red",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "Galen Marek",					"[The Force Unleashed - Evil Clone Experiment]", "",	"md_galen_clone",				"stk_kamino",			"model_clone",					"galenmarek",				"galenmarek",			"red",			"red",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GALEN_MAREK",				 qtrue },
	{ "GNK Droid",						"[Episode IV]",							"",				"gonk",							"gonk",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gonk/misc/gonktalk1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GNK_DROID",					qfalse },
	{ "Han Solo",						"[Episode IV]",							"",				"md_han_anh",					"captain_solo",			"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/han_anh/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_HAN_SOLO",					qfalse },
	{ "Han Solo",						"[Episode V]",							"",				"md_han_esb",					"captain_solo",			"model_esb",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/han_esb/misc/taunt5.mp3",				"",		1.0f,	"@MD_CHAR_DESC_HAN_SOLO",					 qtrue },
	{ "Han Solo",						"[Episode VI]",							"",				"md_han_rotj",					"captain_solo",			"model_rotj",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/han_esb/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_HAN_SOLO",					 qtrue },
	{ "Han Solo",						"[Solo]",								"",				"md_han_young",					"han_young",			"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/han_anh/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_HAN_SOLO",					 qtrue },
	{ "Hera Syndulla",					"[Rebels]",								"",				"md_hera",						"hera",					"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hera/misc/victory2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_HERA_SYNDULLA",				qfalse },
	{ "Jan Ors",						"[Jedi Outcast]",						"",				"jan",							"jan",					"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jan/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_JAN_ORS",					qfalse },
	{ "Jan Ors",						"[Dark Forces II]",						"",				"md_jan_df2",					"jan",					"model_df2",					"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jan/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_JAN_ORS",					 qtrue },
	{ "Jaro Tapal",						"[Jedi Fallen Order]",					"",				"jaro_tapal",					"jaro_tapal",			"model_default",				"cal_staff",				"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jarotapal/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JARO_TAPAL",					qfalse },
	{ "Jawa",							"[Episode IV]",							"",				"jawa",							"jawa",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jawa/misc/anger2.mp3",					"",		0.7f,	"@MD_CHAR_DESC_JAWA",						qfalse },
	{ "Jawa",							"[Episode IV - Weapon]",				"",				"jawa_armed",					"jawa",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jawa/misc/anger2.mp3",					"",		0.7f,	"@MD_CHAR_DESC_JAWA",						 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm1",						"jedi_hm",				"|head_A1|torso_A1|lower_D1",	"single_4",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				qfalse },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm2",						"jedi_hm",				"|head_A2|torso_B1|lower_A1",	"single_5",					"",						"green",		"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm3",						"jedi_hm",				"|head_B1|torso_C1|lower_B1",	"single_7",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm4",						"jedi_hm",				"|head_B2|torso_D2|lower_C1",	"single_8",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm5",						"jedi_hm",				"|head_C1|torso_E1|lower_B1",	"single_2",					"single_3",				"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hm6",						"jedi_hm",				"|head_C1|torso_F1|lower_A1",	"dual_2",					"",						"green",		"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf1",						"jedi_hf",				"|head_A1|torso_A1|lower_C1",	"single_1",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf2",						"jedi_hf",				"|head_B1|torso_B1|lower_D1",	"single_2",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf3",						"jedi_hf",				"|head_C1|torso_C1|lower_A1",	"single_3",					"",						"green",		"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf4",						"jedi_hf",				"|head_A1|torso_D1|lower_B1",	"single_4",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf5",						"jedi_hf",				"|head_B1|torso_E1|lower_A1",	"single_5",					"single_6",				"green",		"green",	6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_hf6",						"jedi_hf",				"|head_C1|torso_F1|lower_B1",	"dual_1",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm1",					"jedi_kdm",				"|head_B1|torso_A1|lower_B1",	"single_1",					"",						"blue",			"",			3,		12,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm2",					"jedi_kdm",				"|head_C1|torso_B1|lower_C1",	"single_3",					"",						"green",		"",			3,		12,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm3",					"jedi_kdm",				"|head_A1|torso_C1|lower_D1",	"single_6",					"",						"blue",			"",			3,		12,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm4",					"jedi_kdm",				"|head_B1|torso_D1|lower_A1",	"single_7",					"",						"green",		"",			3,		12,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm5",					"jedi_kdm",				"|head_C1|torso_E1|lower_C1",	"single_8",					"single_9",				"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_kdm6",					"jedi_kdm",				"|head_A1|torso_F1|lower_D1",	"dual_3",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm1",						"jedi_rm",				"|head_C1|torso_A1|lower_A1",	"single_2",					"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm2",						"jedi_rm",				"|head_A1|torso_B1|lower_B1",	"single_5",					"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm3",						"jedi_rm",				"|head_B1|torso_C1|lower_C1",	"single_8",					"",						"green",		"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm4",						"jedi_rm",				"|head_C1|torso_D1|lower_D1",	"single_9",					"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm5",						"jedi_rm",				"|head_A1|torso_E1|lower_D1",	"single_1",					"single_4",				"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_rm6",						"jedi_rm",				"|head_B1|torso_F1|lower_C1",	"dual_4",					"",						"green",		"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf1",						"jedi_tf",				"|head_A1|torso_A1|lower_B1",	"single_3",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf2",						"jedi_tf",				"|head_A2|torso_B1|lower_D1",	"single_4",					"",						"green",		"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf3",						"jedi_tf",				"|head_A3|torso_C1|lower_C1",	"single_6",					"",						"green",		"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf4",						"jedi_tf",				"|head_A4|torso_D1|lower_A1",	"single_9",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf5",						"jedi_tf",				"|head_B1|torso_E1|lower_D1",	"single_7",					"single_8",				"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_tf6",						"jedi_tf",				"|head_B2|torso_F1|lower_A1",	"dual_5",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm1",						"jedi_zm",				"|head_B1|torso_B1|lower_B1",	"single_3",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm2",						"jedi_zm",				"|head_D2|torso_D1|lower_A1",	"single_4",					"",						"green",		"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm3",						"jedi_zm",				"|head_C1|torso_F1|lower_C1",	"single_2",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm4",						"jedi_zm",				"|head_A1|torso_A1|lower_C1",	"single_2",					"",						"green",		"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm5",						"jedi_zm",				"|head_D1|torso_B1|lower_D1",	"single_8",					"single_1",				"blue",			"blue",		6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zm6",						"jedi_zm",				"|head_E1|torso_E1|lower_D1",	"dual_2",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf1",						"jedi_zf",				"|head_A1|torso_A1|lower_D1",	"single_1",					"",						"green",		"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf2",						"jedi_zf",				"|head_C1|torso_B1|lower_C1",	"single_6",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf3",						"jedi_zf",				"|head_B1|torso_C1|lower_B1",	"single_7",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf4",						"jedi_zf",				"|head_A1|torso_D1|lower_A1",	"single_9",					"",						"blue",			"",			2,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf5",						"jedi_zf",				"|head_C1|torso_E1|lower_C1",	"single_2",					"single_5",				"green",		"green",	6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi2/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi_zf6",						"jedi_zf",				"|head_B1|torso_F1|lower_B1",	"dual_1",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/female_jedi1/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi",							"jedi",					"model_default",				"single_2",					"",						"yellow",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Knight",					"[Jedi Academy]",						"",				"jedi2",						"jedi",					"model_j2",						"single_7",					"",						"orange",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_KNIGHT",				 qtrue },
	{ "Jedi Trainer",					"[Jedi Academy]",						"",				"JediTrainer",					"jeditrainer",			"model_default",				"jedi",						"jedi",					"purple",		"purple",	6,		64,		ERA_REBELS,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_TRAINER",				 qtrue },
	{ "Jedi Master",					"[Jedi Academy]",						"",				"JediMaster",					"jedi",					"model_master",					"dual_3",					"",						"green",		"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_MASTER",				 qtrue },
	{ "Jedi Master",					"[Jedi Academy]",						"",				"JediMaster2",					"jedi",					"model_red",					"dual_3",					"",						"orange",		"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_MASTER",				 qtrue },
	{ "Jedi Master",					"[Jedi Academy]",						"",				"JediMaster3",					"jedi",					"model_blue",					"dual_3",					"",						"blue",			"",			7,		128,	ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jedi2/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEDI_MASTER",				 qtrue },
	{ "Jod Na Nawood",					"[Skeleton Crew]",						"",				"md_jodnanawood",				"jodnanawood",			"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jodnanawood/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_JO_NA_NAWOOD",				qfalse },
	{ "Jyn Erso",						"[Rogue One]",							"",				"md_jyn_erso",					"jynerso",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jynerso/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JYN_ERSO",					qfalse },
	{ "K-2SO",							"[Rogue One]",							"",				"md_k2so",						"k2so",					"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/k2so/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_K2SO",						qfalse },
	{ "Kanan Jarrus",					"[Rebels]",								"",				"md_kanan",						"kanan",				"model_default",				"kanan",					"",						"blue",			"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kanan/misc/victory2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KANAN_JARRUS",				qfalse },
	{ "Kanan Jarrus",					"[Rebels - Scorched]",					"",				"md_kanan_scorched",			"kanan",				"model_scorch",					"kanan",					"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kanan/misc/gloat2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KANAN_JARRUS",				 qtrue },
	{ "Kanan Jarrus",					"[Rebels - Blind]",						"",				"md_kanan_blind",				"kanan",				"model_blind",					"kanan",					"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kanan/misc/gloat2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KANAN_JARRUS",				 qtrue },
	{ "Kanan Jarrus",					"[Rebels - Blind No Mask]",				"",				"md_kanan_blind_nm",			"kanan",				"model_blind_nm",				"kanan",					"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kanan/misc/gloat2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KANAN_JARRUS",				 qtrue },
	{ "Kanan Jarrus",					"[Rebels - Temple Guard Mask]",			"",				"md_kanan_blind_jtg",			"kanan",				"model_jtg",					"kanan",					"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kanan/misc/gloat2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KANAN_JARRUS",				 qtrue },
	{ "Kento Marek",					"[The Force Unleashed]",				"",				"md_kento_marek",				"kentomarek",			"model_default",				"drallig",					"",						"blue",			"",			1,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kentomarek/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KENTO_MAREK",				qfalse },
	{ "Kento Marek",					"[The Force Unleashed - Alternative]",	"",				"md_kento_marek2",				"kentomarek",			"model_wii",					"drallig",					"",						"blue",			"",			1,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kentomarek/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KENTO_MAREK",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast]",						"",				"md_kyle",						"kyle",					"model_default",				"Kyle",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_jo/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				qfalse },
	{ "Kyle Katarn",					"[Jedi Outcast - Dark]",				"",				"md_kyle_alt",					"kyle_alternate",		"model_default",				"Kyle",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Mercenary]",			"",				"md_kyle_df1",					"kyleDF1",				"model_default",				"stunbaton",				"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Stealth Jedi Gear]",	"",				"md_kyle_sj",					"kyle_SJ",				"model_default",				"Kyle",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_jo/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Jedi Master]",			"",				"md_kyle_jm",					"kyle_jedimaster",		"model_default",				"Kyle",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_master/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Sith]",				"",				"md_kyle_emp",					"kyle_jedimaster",		"model_default_emperor",		"rahn",						"",						"red",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_emperor/misc/anger2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Imperial Officer]",	"",				"md_kyle_officer",				"Kyle_officer",			"model_default",				"stunbaton",				"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Jedi Outcast - Old]",					"",				"md_kyle_old",					"kyle_old",				"model_default",				"Kyle",						"",						"blue",			"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_master/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Dark Forces II]",						"",				"md_kyle_df2",					"kyleDF2",				"model_default",				"rahn",						"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/victory2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Dark Forces II - Coat]",				"",				"md_kyle_df2_coat",				"kyleDF2",				"model_coat",					"rahn",						"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Dark Forces II - In-Game]",			"",				"md_kyle_df2ig",				"kyle_lowRemake",		"model_default",				"yun",						"",						"yellow",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Dark Forces II - 1997 Low-Poly]",		"",				"md_kyle_df2lowpoly",			"kyle_df2low",			"model_default",				"yun",						"",						"yellow",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_df2/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Kyle Katarn",					"[Mysteries of the Sith]",				"",				"md_kyle_mots",					"kyle_mots",			"model_default",				"yun",						"",						"orange",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kyle_mots/misc/anger3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLE_KATARN",				 qtrue },
	{ "Lando Calrissian",				"[Episode V]",							"",				"md_lando",						"landoT",				"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lando/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LANDO_CALRISSIAN",			qfalse },
	{ "Lando Calrissian",				"[Episode V - Bespin]",					"",				"md_lando_bespin",				"landoT",				"model_bespin",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lando/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LANDO_CALRISSIAN",			 qtrue },
	{ "Lando Calrissian",				"[Episode VI - Disguise]",				"",				"md_lando_jabba",				"landoskiff",			"model_default",				"tusken_chieftain_gaffi",	"",						"",				"",			2,		4,		ERA_REBELS,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lando/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LANDO_CALRISSIAN",			 qtrue },
	{ "Lando Calrissian",				"[Episode VI - General]",				"",				"md_lando_endor",				"landoT",				"model_endor",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lando/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LANDO_CALRISSIAN",			 qtrue },
	{ "Leia Organa",					"[Episode IV]",							"",				"md_leia_anh",					"leia_anh",				"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				qfalse },
	{ "Leia Organa",					"[Episode V - Hoth]",					"",				"md_leia_esb_hoth",				"leia_esb",				"model_hoth",					"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				 qtrue },
	{ "Leia Organa",					"[Episode V - Bespin]",					"",				"md_leia_esb",					"leia_esb",				"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/victory2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				 qtrue },
	{ "Leia Organa",					"[Episode VI - Slave]",					"",				"md_leia_slave",				"leia_slave",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				 qtrue },
	{ "Leia Organa",					"[Episode VI - Endor]",					"",				"md_leia_endor",				"leia_endor",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/victory2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				 qtrue },
	{ "Leia Organa",					"[Episode VI - Endor Poncho]",			"",				"md_leia_endor_poncho",			"leia_endor",			"model_poncho",					"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/leiaorgana/misc/victory2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LEIA_ORGANA",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI]",							"",				"md_luke_rotj",					"luke_rotj",			"model_default",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				qfalse },
	{ "Luke Skywalker",					"[Episode VI - Exposed Flap]",			"",				"md_luke_fd",					"luke_rotj",			"model_default_fd",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI - Endor]",					"",				"md_luke_endor",				"luke_rotj",			"model_endor",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI - Endor No Helmet]",		"",				"md_luke_endor2",				"luke_rotj",			"model_endor_nohelmet",			"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI - Tunic]",					"",				"md_luke_tunic",				"luke_rotj",			"model_tunic",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI - Robed]",					"",				"md_luke_robed",				"luke_rotj",			"model_tunic_robe",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode VI - Hooded]",				"",				"md_luke_hooded",				"luke_rotj",			"model_tunic_hood",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Hoth]",					"",				"md_luke_hoth",					"luke_hoth",			"model_default",				"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Pilot]",					"",				"md_luke_pilot",				"luke_pilot",			"model_default",				"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Pilot Helmet]",			"",				"md_luke_pilothlm",				"luke_pilot",			"model_helmet",					"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Force Unleashed - Sith]",			"",				"md_luke_sith",					"luke_pilot",			"model_sith",					"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_fallen/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Dagobah]",				"",				"md_luke_dago",					"luke_dago",			"model_default",				"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Yoda In Backpack]",		"",				"md_luke_dago_backpack",		"luke_dago",			"model_backpack",				"luke_ep5",					"",						"blue",			"",			2,		6, 		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Bespin]",					"",				"md_luke_esb",					"luke_esb",				"model_default",				"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Bespin Dirty]",			"",				"md_luke_esb_dirty",			"luke_esb",				"model_dirty",					"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Bespin Battleworn]",		"",				"md_luke_esb_bw",				"luke_esb",				"model_bw",						"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode V - Bespin Black]",			"",				"md_luke_esb_ds",				"luke_esb",				"model_ds",						"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode IV - Yavin Ceremony]",		"",				"md_luke_yavin",				"luke_yavin",			"model_default",				"luke_ep4",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Episode IV - Farm Boy]",				"",				"md_luke_anh",					"luke_anh",				"model_default",				"luke_ep4",					"",						"blue",			"",			2,		4,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_anh/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Mandalorian - Robed]",			"",				"md_luke_robed_tm",				"luke_rotj",			"model_tm_robe",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Mandalorian - Hooded]",			"",				"md_luke_hooded_tm",			"luke_rotj",			"model_tm_hood",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Book of Boba Fett]",				"",				"md_luke_tbobf",				"luke_trainer",			"model_nobag",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_anh/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Book of Boba Fett - Grogu In Backpack]", "",		"md_luke_tbobf_bag",			"luke_trainer",			"model_default",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_anh/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Jedi Academy]",						"",				"md_luke_jka",					"luke_rotj",			"model_jka",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Battlefront II]",						"",				"md_luke_bf2",					"luke_rotj",			"model_bf2",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Pre-ROTJ - Temple]",					"",				"md_luke_temple",				"luke_temple",			"model_default",				"temple_guard2_single",		"",						"yellow",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[The Rise of Kylo Ren]",				"",				"md_luke_jedi_master",			"luke_rotj",			"model_master",					"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Star Wars Legacy - Grand Master]",	"",				"luke_gm",						"luke_gm",				"model_default",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Shadows of the Empire]",				"",				"md_luke_sote",					"luke_sote",			"model_default",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luke Skywalker",					"[Dark Empire]",						"",				"md_luke_de",					"luke_de",				"model_default",				"luke_ep6",					"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luuke Skywalker",				"[The Last Command - Evil Clone]",		"",				"md_luuke",						"luuke",				"model_default",				"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luuke Skywalker",				"[The Last Command - Evil Clone Hooded]", "",			"md_luuke2",					"luuke",				"model_hood",					"luke_ep5",					"",						"blue",			"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_rotj/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Deak Starkiller",				"[McQuarrie Concept Art]",				"",				"md_deak_starkiller",			"starkiller_mcquarrie", "model_default",				"mqstarkiller",				"",						"yellow",		"",			2,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_esb/misc/gloat1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER",				 qtrue },
	{ "Luthen Rael",					"[Andor]",								"",				"md_luthen",					"luthen",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luthen/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUTHEN_RAEL",				qfalse },
	{ "Mara Jade",						"[Star Wars Mara Jade]",				"",				"md_mara",						"mara_jumpsuit",		"model_nocape",					"mara",						"",						"purple",		"",			5,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mara/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_MARA_JADE",					qfalse },
	{ "Mara Jade",						"[Mysteries of the Sith]",				"",				"md_mara_mots",					"mara",					"model_default",				"mara_mots",				"",						"purple",		"",			5,		38,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mara/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_MARA_JADE",					 qtrue },
	{ "Merchant",						"[Jedi Academy]",						"",				"Merchant",						"prisoner",				"model_merchant",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_MERCHANT",					qfalse },
	{ "Bartender",						"[Jedi Academy]",						"",				"Bartender",					"chiss",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_BARTENDER",					 qtrue },
	{ "Prisoner",						"[Jedi Academy]",						"",				"Elder",						"prisoner",				"model_elder",					"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRISONER",					 qtrue },
	{ "Prisoner",						"[Jedi Academy]",						"",				"Elder2",						"prisoner",				"model_elder2",					"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRISONER",					 qtrue },
	{ "Prisoner",						"[Jedi Outcast]",						"",				"Prisoner",						"prisoner",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRISONER",					 qtrue },
	{ "Prisoner",						"[Jedi Outcast]",						"",				"Prisoner2",					"prisoner",				"model_prisoner2",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRISONER",					 qtrue },
	{ "Mon Mothma",						"[Episode IV]",							"",				"md_mon_mothma",				"monmothma",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mothma/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MON_MOTHMA",					qfalse },
	{ "Mon Mothma",						"[Andor]",								"",				"md_mon_mothma_young",			"mothma_young",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mothma/misc/victory1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MON_MOTHMA",					 qtrue },
	{ "Nien Nunb",						"[Episode VI]",							"",				"md_nien_nunb",					"niennunb",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/niennunb/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_NIEN_NUNB",					qfalse },
	{ "Qu Rahn",						"[Dark Forces II]",						"",				"md_rahn",						"Qu_Rahn",				"model_default",				"rahn",						"",						"green",		"",			1,		14,		ERA_REBELS,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_QU_RAHN",					qfalse },
	{ "R2-D2",							"[Episode I-IX]",						"",				"md_r2d2_char",					"r2d2",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/r2d2/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_R2D2",						qfalse },
	{ "R5-D2",							"[Episode IV]",							"",				"r5d2",							"r5d2",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/r5d2/misc/r5talk1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_R5D2",						 qtrue },
	{ "Rahm Kota",						"[The Force Unleashed]",				"",				"md_kota",						"kota",					"model_default",				"kota",						"",						"green",		"",			2,		36,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kota/misc/taunt2.wav",					"",		1.0f,	"@MD_CHAR_DESC_RAHM_KOTA",					qfalse },
	{ "Rahm Kota",						"[The Force Unleashed - Drunken]",		"",				"md_kota_drunk",				"kota_drunk",			"model_default",				"kota",						"",						"green",		"",			2,		36,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kota_drunk/misc/victory1.wav",			"",		1.0f,	"@MD_CHAR_DESC_RAHM_KOTA",					 qtrue },
	{ "Rahm Kota",						"[The Force Unleashed - General]",		"",				"md_kota_blind",				"kota",					"model_blind",					"kota",						"",						"green",		"",			2,		36,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kota/misc/taunt2.wav",					"",		1.0f,	"@MD_CHAR_DESC_RAHM_KOTA",					 qtrue },
	{ "Rebel Alliance Trooper",			"[Episode IV]",							"",				"rebel2",						"rebel",				"model_default",				"menu_wp_rebelblaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		qfalse },
	{ "Rebel Alliance Pilot",			"[Episode IV]",							"",				"md_rebel_pilot",				"rebel_pilot_tfu",		"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/militiatrooper/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_PILOT",		 qtrue },
	{ "Rebel Alliance Officer",			"[Mysteries of the Sith]",				"",				"rebel_officer1",				"mots_rebel_officer",	"model_default",				"menu_wp_rebelblaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_OFFICER",		 qtrue },
	{ "Rebel Alliance Officer",			"[Mysteries of the Sith]",				"",				"rebel_officer2",				"mots_rebel_officer2",	"model_default",				"menu_wp_rebelblaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel1/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_OFFICER",		 qtrue },
	{ "Kota's Militia",					"[The Force Unleashed - Saboteur]",		"",				"militiasaboteur",				"militiasaboteur",		"model_default",				"menu_wp_rebelblaster",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/militiasaboteur/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KOTAS_MILITIA",				 qtrue },
	{ "Kota's Militia",					"[The Force Unleashed - Trooper]",		"",				"militiatrooper",				"militiatrooper",		"model_default",				"militia_baton",			"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/militiasaboteur/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KOTAS_MILITIA",				 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Human Forest]",		"",				"Rebel_HumanF",					"rebel_commando",		"model_default",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel_com/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Aqualish Forest]",	"",				"Rebel_AqualishF",				"rebel_commando",		"model_aqualish",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/aqualish/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Bith Forest]",		"",				"Rebel_BithF",					"rebel_commando",		"model_bith",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bith/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Duros Forest]",		"",				"Rebel_DurosF",					"rebel_commando",		"model_duros",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/duros/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Gotal Forest]",		"",				"Rebel_GotalF",					"rebel_commando",		"model_gotal",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gotal/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Nikto Forest]",		"",				"Rebel_NiktoF",					"rebel_commando",		"model_nikto",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nikto/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Quarren Forest]",		"",				"Rebel_QuarrenF",				"rebel_commando",		"model_quarren",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quarren/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Snivvian Forest]",	"",				"Rebel_SnivvianF",				"rebel_commando",		"model_snivvian",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/snivvian/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Sullustan Forest]",	"",				"Rebel_SullustanF",				"rebel_commando",		"model_sullustan",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sullustan/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Human Desert]",		"",				"Rebel_HumanD",					"rebel_commando",		"model_desert",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel_com/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Aqualish Desert]",	"",				"Rebel_AqualishD",				"rebel_commando",		"model_aqualish_desert",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/aqualish/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Bith Desert]",		"",				"Rebel_BithD",					"rebel_commando",		"model_bith_desert",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bith/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Duros Desert]",		"",				"Rebel_DurosD",					"rebel_commando",		"model_duros_desert",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/duros/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Gotal Desert]",		"",				"Rebel_GotalD",					"rebel_commando",		"model_gotal_desert",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gotal/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Nikto Desert]",		"",				"Rebel_NiktoD",					"rebel_commando",		"model_nikto_desert",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nikto/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Quarren Desert]",		"",				"Rebel_QuarrenD",				"rebel_commando",		"model_quarren_desert",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quarren/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Snivvian Desert]",	"",				"Rebel_SnivvianD",				"rebel_commando",		"model_snivvian_desert",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/snivvian/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Sullustan Desert]",	"",				"Rebel_SullustanD",				"rebel_commando",		"model_sullustan_desert",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sullustan/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Human Hoth]",			"",				"Rebel_HumanH",					"rebel_commando",		"model_hoth",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel_com/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Aqualish Hoth]",		"",				"Rebel_AqualishH",				"rebel_commando",		"model_aqualish_hoth",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/aqualish/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Bith Hoth]",			"",				"Rebel_BithH",					"rebel_commando",		"model_bith_hoth",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bith/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Duros Hoth]",			"",				"Rebel_DurosH",					"rebel_commando",		"model_duros_hoth",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/duros/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Gotal Hoth]",			"",				"Rebel_GotalH",					"rebel_commando",		"model_gotal_hoth",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gotal/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Nikto Hoth]",			"",				"Rebel_NiktoH",					"rebel_commando",		"model_nikto_hoth",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nikto/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Quarren Hoth]",		"",				"Rebel_QuarrenH",				"rebel_commando",		"model_quarren_hoth",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quarren/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Snivvian Hoth]",		"",				"Rebel_SnivvianH",				"rebel_commando",		"model_snivvian_hoth",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/snivvian/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Sullustan Hoth]",		"",				"Rebel_SullustanH",				"rebel_commando",		"model_sullustan_hoth",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sullustan/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Human Scarif]",		"",				"Rebel_HumanS",					"rebel_commando",		"model_scarif",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel_com/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Aqualish Scarif]",	"",				"Rebel_AqualishS",				"rebel_commando",		"model_aqualish_scarif",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/aqualish/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Bith Scarif]",		"",				"Rebel_BithS",					"rebel_commando",		"model_bith_scarif",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/bith/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Duros Scarif]",		"",				"Rebel_DurosS",					"rebel_commando",		"model_duros_scarif",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/duros/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Gotal Scarif]",		"",				"Rebel_GotalS",					"rebel_commando",		"model_gotal_scarif",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gotal/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Nikto Scarif]",		"",				"Rebel_NiktoS",					"rebel_commando",		"model_nikto_scarif",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/nikto/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Quarren Scarif]",		"",				"Rebel_QuarrenS",				"rebel_commando",		"model_quarren_scarif",			"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/quarren/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Snivvian Scarif]",	"",				"Rebel_SnivvianS",				"rebel_commando",		"model_snivvian_scarif",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/snivvian/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rebel Alliance Commando",		"[Episode IV-VI - Sullustan Scarif]",	"",				"Rebel_SullustanS",				"rebel_commando",		"model_sullustan_scarif",		"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sullustan/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBEL_ALLIANCE_TROOPER",		 qtrue },
	{ "Rosh Penin",						"[Jedi Academy]",						"",				"rosh_penin",					"rosh_penin_new",		"model_default",				"training",					"",						"yellow",		"",			3,		8,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rosh/misc/victory2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ROSH_PENIN",					qfalse },
	{ "Sabine Wren",					"[Rebels]",								"",				"md_sabine",					"sabine",				"model_default",				"darksaber_reb",			"",						"black",		"",			1,		6,		ERA_REBELS,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sabine/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SABINE_WREN",				qfalse },
	{ "Sabine Wren",					"[Rebels - Helmet]",					"",				"md_sabine_helmet",				"sabine",				"model_helmet",					"menu_wp_clonepistol",		"menu_wp_clonepistol",	"",				"",			0,		0,		ERA_REBELS,			BOTH_WEAPONREST2P,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sabine/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SABINE_WREN",				 qtrue },
	{ "Tobias Beckett",					"[Solo]",								"",				"md_beckett",					"beckett",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_REBELS,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/beckett/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TOBIAS_BECKETT",				qfalse },
	{ "Ugnaught",						"[Episode V - Bag]",					"",				"Ugnaught",						"Ugnaught",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.8f,	"@MD_CHAR_DESC_UGNAUGHT",					qfalse },
	{ "Ugnaught",						"[Episode V - Tool]",					"",				"Ugnaught2",					"Ugnaught",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_REBELS,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.8f,	"@MD_CHAR_DESC_UGNAUGHT",					 qtrue },

	// Galactic Empire
	{ "Alora",							"[Jedi Academy]",						"",				"alora",						"alora",				"model_default",				"single_4",					"",						"red",			"",			1,		14,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/alora/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ALORA",						qfalse },
	{ "Alora",							"[Jedi Academy]",						"",				"alora2_dual",					"alora2",				"model_default",				"single_4",					"single_4",				"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/alora/misc/anger1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_ALORA",						 qtrue },
	{ "Baylan Skoll",					"[Ahsoka]",								"",				"md_baylan",					"baylan",				"model_default",				"baylan",					"",						"red",			"",			2,		12,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/baylan/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BAYLAN_SKOLL",				qfalse },
	{ "Baylan Skoll",					"[Ahsoka - Robed]",						"",				"md_baylan_robed",				"baylan",				"model_cape",					"baylan",					"",						"red",			"",			2,		12,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/baylan/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BAYLAN_SKOLL",				 qtrue },
	{ "Baylan Skoll",					"[Ahsoka - Hooded]",					"",				"md_baylan_hooded",				"baylan",				"model_hood",					"baylan",					"",						"red",			"",			2,		12,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/baylan/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BAYLAN_SKOLL",				 qtrue },
	{ "Boba Fett",						"[Episode V]",							"",				"boba_fett_esb",				"bobafett",				"model_ESB",					"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_fett/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					qfalse },
	{ "Boba Fett",						"[Episode VI]",							"",				"boba_fett_rotj",				"bobafett",				"model_default",				"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_bf2/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					 qtrue },
	{ "Boba Fett",						"[The Mandalorian]",					"",				"boba_fett_mand1",				"bobafett",				"model_mand1",					"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_fett/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					 qtrue },
	{ "Boba Fett",						"[The Mandalorian - No Helmet]",		"",				"boba_fett_nohelmet",			"bobafett",				"model_nohelm",					"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_fett/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					 qtrue },
	{ "Boba Fett",						"[The Mandalorian - New Armor]",		"",				"boba_fett_mand2",				"bobafett",				"model_mand2",					"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_fett/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					 qtrue },
	{ "Boba Fett",						"[The Mandalorian - New Armor No Helmet]",	"",			"boba_fett_nohelmet2",			"bobafett",				"model_nohelm2",				"menu_wp_boba",				"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boba_fett/misc/anger1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOBA_FETT",					 qtrue },
	{ "Boc",							"[Dark Forces II]",						"",				"md_boc",						"boc",					"model_default",				"boc",						"boc",					"purple",		"purple",	6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/boc/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_BOC",						qfalse },
	{ "Bossk",							"[Episode V]",							"",				"md_bossk",						"bossk",				"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/trandoshan/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BOSSK",						qfalse },
	{ "Dagan Gera",						"[Jedi Fallen Order]",					"",				"md_dagan",						"dagan_gera",			"model_default",				"dagan_staff",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dagan/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAGAN_GERA",					qfalse },
	{ "Dagan Gera",						"[Jedi Fallen Order - No Arm]",			"",				"md_dagan_noarm",				"dagan_gera",			"model_noarm",					"dagan_staff",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERSTAFF_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dagan/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAGAN_GERA",					 qtrue },
	{ "Dagan Gera",						"[Jedi Fallen Order - Shirtless]",		"",				"md_dagan_shirtless",			"dagan_gera_sl",		"model_default",				"dagan",					"",						"red",			"",			2,		12,		ERA_EMPIRE,			BOTH_STAND_BLOCKING_ON,				BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dagan/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAGAN_GERA",					 qtrue },
	{ "Dagan Gera",						"[Jedi Fallen Order - Jedi]",			"",				"md_dagan_jedi",				"dagan_gera",			"model_jedi",					"dagan",					"",						"yellow",		"",			1,		14,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/dagan/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DAGAN_GERA",					 qtrue },
	{ "Daine",							"[Episode IV]",							"",				"Daine",						"daine",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/io2/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_DAINE",						qfalse },
	{ "Dark Trooper",					"[The Mandalorian]",					"",				"md_darktrooper",				"darktrooper_tv",		"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/3rd_dt/misc/taunt1.mp3",				"",		0.7f,	"@MD_CHAR_DESC_DARK_TROOPER",				qfalse },
	{ "Darth Desolous",					"[The Force Unleashed]",				"",				"darthdesolous",				"darthdesolous",		"model_default",				"desolous",					"desolous_shield",		"red",			"",			6,		64,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthdesolous/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_DESOLOUS",				qfalse },
	{ "Darth Krayt",					"[Star Wars Legacy - Emperor]",			"",				"md_krayt",						"darthkrayt",			"model_default",				"asharad",					"asharad2",				"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthkrayt/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_KRAYT",				qfalse },
	{ "Darth Krayt",					"[Star Wars Legacy - Reborn]",			"",				"md_krayt_reborn",				"darthkrayt_r",			"model_default",				"asharad",					"asharad2",				"red",			"green",	6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthkrayt/misc/taunt5.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_KRAYT",				 qtrue },
	{ "Darth Phobos",					"[The Force Unleashed]",				"",				"darthphobos",					"darthphobos",			"model_default",				"phobos",					"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthphobos/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_PHOBOS",				qfalse },
	{ "Darth Talon",					"[Star Wars Legacy]",					"",				"md_talon",						"darthtalon",			"model_default",				"talon",					"",						"red",			"",			5,		48,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthtalon/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_TALON",				qfalse },
	{ "Darth Vader",					"[Episode III]",						"",				"md_vader_ep3",					"darthvader",			"model_ep3",					"vader_ro_m",				"",						"red",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				qfalse },
	{ "Darth Vader",					"[Episode IV]",							"",				"md_vader_anh",					"darthvader",			"model_anh",					"vader_ep4_m",				"",						"red",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				 qtrue },
	{ "Darth Vader",					"[Episode V-VI]",						"",				"md_vader",						"darthvader",			"model_default",				"vader_m",					"",						"red",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				 qtrue },
	{ "Darth Vader",					"[Kenobi - Damaged]",					"",				"md_vader_tv",					"darthvader",			"model_tv",						"vader_ro_m",				"",						"red",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader_tv/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				 qtrue },
	{ "Darth Vader",					"[The Force Unleashed - Damaged]",		"",				"md_vader_bw",					"darthvader",			"model_battle",					"vader_ro_m",				"",						"red",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				 qtrue },
	{ "Darth Vader",					"[McQuarrie Concept Art]",				"",				"md_vader_mcquarrie",			"vader_mcquarrie",		"model_default",				"mqvader",					"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/darthvader/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DARTH_VADER",				 qtrue },
	{ "Lord Vader",						"[Episode III]",						"",				"md_ani_sith",					"anakin",				"model_sith",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_sith/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LORD_VADER",					 qtrue },
	{ "Lord Vader",						"[Episode III - Robed]",				"",				"md_ani_sith_robed",			"anakin",				"model_srobed",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_sith/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LORD_VADER",					 qtrue },
	{ "Lord Vader",						"[Episode III - Hooded]",				"",				"md_ani_sith_hooded",			"anakin",				"model_shood",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_sith/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LORD_VADER",					 qtrue },
	{ "Lord Vader",						"[Episode III - Mustafar]",				"",				"md_ani_bw",					"anakin",				"model_smus",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_sith/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LORD_VADER",					 qtrue },
	{ "Anakin Skywalker",				"[The Clone Wars - Mortis]",			"",				"md_ani_tcw_mortis",			"anakin",				"model_mortis",					"anakin_ep3",				"",						"blue",			"",			1,		30,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/anakin_sith/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LORD_VADER",					 qtrue },
	{ "Desann",							"[Jedi Outcast]",						"",				"md_desann",					"desann",				"model_default",				"desann",					"",						"red",			"",			4,		16, 	ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/desann/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DESANN",						qfalse },
	{ "Lord Desann",					"[Jedi Outcast]",						"",				"md_desann_robed",				"desann",				"model_robed",					"desann",					"",						"red",			"",			4,		16,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/desann/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DESANN",						 qtrue },
	{ "Director Orson Krennic",			"[Rogue One]",							"",				"md_krennic",					"krennic",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/krennic/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DIRECTOR_ORSON_KRENNIC",		qfalse },
	{ "Emperor Palpatine",				"[Episode VI]",							"",				"md_emperor",					"palpatine_fa",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_emperor/misc/victory2.mp3",	"",		1.0f,	"@MD_CHAR_DESC_EMPEROR_PALPATINE",			qfalse },
	{ "Emperor Palpatine",				"[Episode VI - Lightsaber]",			"",				"md_emperor2",					"palpatine_fa",			"model_default",				"sidious_m",				"",						"red",			"",			5,		62,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_emperor2/misc/taunt3.mp3",	"",		1.0f,	"@MD_CHAR_DESC_EMPEROR_PALPATINE",			 qtrue },
	{ "Galak Fyyar",					"[Jedi Outcast]",						"",				"galak",						"imperial",				"model_galak",					"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/galak/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GALAK_FYYAR",				qfalse },
	{ "Galak Fyyar",					"[Jedi Outcast - Mech]",				"",				"Galak_Mech",					"galak_mech",			"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/galak/misc/taunt1.mp3",				"",		0.7f,	"@MD_CHAR_DESC_GALAK_FYYAR",				 qtrue },
	{ "Gamorrean Gaurd",				"[Episode VI]",							"",				"gamorrean",					"gamorrean",			"model_default",				"gammobaxe",				"",						"",				"",			2,		12,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gamorrean/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_GAMORREAN_GUARD",			qfalse },
	{ "Gorc",							"[Dark Forces II]",						"",				"md_gorc",						"Gorc",					"model_default",				"Gorc",						"",						"orange",		"",			3,		8,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gorc/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_GORC",						qfalse },
	{ "Gran",							"[Jedi Academy - Thermal]",				"",				"Gran",							"gran",					"model_sp",						"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gran1/misc/taunt.mp3",					"",		1.0f,	"@MD_CHAR_DESC_GRAN",						qfalse },
	{ "Gran",							"[Jedi Academy - Boxer]",				"",				"GranBoxer",					"gran",					"model_sp",						"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gran1/misc/taunt.mp3",					"",		1.0f,	"@MD_CHAR_DESC_GRAN",						 qtrue },
	{ "Gran",							"[Jedi Academy - Blaster]",				"",				"GranShooter",					"gran",					"model_sp",						"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/gran1/misc/taunt.mp3",					"",		1.0f,	"@MD_CHAR_DESC_GRAN",						 qtrue },
	{ "Grand Admiral Thrawn",			"[Rebels]",								"",				"md_thrawn",					"thrawn",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/thrawn/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GRAND_ADMIRAL_THRAWN",		qfalse },
	{ "Grand Moff Tarkin",				"[Episode IV]",							"",				"md_tarkin",					"tarkin",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tarkin/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GRAND_MOFF_TARKIN",			qfalse },
	{ "Greedo",							"[Episode IV]",							"",				"md_greedo",					"greedo",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/greedo/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GREEDO",						qfalse },
	{ "Howler",							"[Jedi Academy]",						"",				"Howler",						"howler",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/howler/howl_talk1.mp3",				"",		0.7f,	"@MD_CHAR_DESC_HOWLER",						qfalse },
	{ "Imperial",						"[Episode IV-VI]",						"",				"Imperial",						"imperial",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/io1/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_OFFICER",			qfalse },
	{ "Imperial",						"[Episode IV-VI - Officer]",			"",				"ImpOfficer",					"imperial",				"model_officer",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/io1/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_OFFICER",			 qtrue },
	{ "Imperial",						"[Episode IV-VI - Commander]",			"",				"ImpCommander",					"imperial",				"model_commander",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/io2/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_OFFICER",			 qtrue },
	{ "Imperial",						"[Episode IV-VI - Worker]",				"",				"impworker",					"imperial_worker",		"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/worker1/misc/taunt.mp3",				"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_WORKER",			 qtrue },
	{ "Imperial Royal Guard",			"[Episode VI]",							"",				"md_royalguard",				"royal",				"model_default",				"forcepike",				"",						"",				"",			3,		8,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/royalguard/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_ROYAL_GUARD",		qfalse },
	{ "Imperial Shadow Guard",			"[The Force Unleashed]",				"",				"md_shadowguard",				"royal",				"model_default_b",				"pikesaber",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/royalguard/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_IMPERIAL_SHADOW_GUARD",		 qtrue },
	{ "Royal Combat Guard",				"[The Force Unleashed]",				"",				"md_royalcombat",				"royalcombatguard",		"model_default",				"pikesaber",				"",						"red",			"",			3,		8,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/royalguard/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_ROYAL_COMBAT_GUARD",			 qtrue },
	{ "Jerec",							"[Dark Forces II]",						"",				"md_jerec",						"jerec",				"model_robed",					"jerec",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jerec/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEREC",						qfalse },
	{ "Jerec",							"[Dark Forces II - No Cape]",			"",				"md_jerec_valley",				"jerec",				"model_default",				"jerec",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jerec/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEREC",						 qtrue },
	{ "Jerec",							"[Dark Forces II - In-Game]",			"",				"md_jerec_classic",				"jerec",				"model_classic",				"jerec",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jerec/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEREC",						 qtrue },
	{ "Jerec",							"[Dark Forces II - 1997 Low Poly]",		"",				"md_jerec_lowpoly",				"jerec_lowpoly",		"model_default",				"jerec",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERTAVION_STANCE_JKA,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/jerec/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_JEREC",						 qtrue },
	{ "Lannik Racto",					"[Jedi Academy]",						"",				"lannik_racto",					"human_merc",			"model_racto",					"menu_wp_concussion",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LANNIK_RACTO",				qfalse },
	{ "Maw",							"[Dark Forces II]",						"",				"md_maw_legs",					"maw_intro",			"model_default",				"Maw",						"",						"red",			"",			4,		16,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maw/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_MAW",						qfalse },
	{ "Maw",							"[Dark Forces II - Dismembered]",		"",				"md_maw",						"Maw",					"model_default",				"Maw",						"",						"red",			"",			4,		16,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/maw/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_MAW",						 qtrue },
	{ "Mercenary",						"[Jedi Academy - Blaster]",				"",				"human_merc",					"human_merc",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_HUMAN_MERCENARY",			qfalse },
	{ "Mercenary",						"[Jedi Academy - Bowcaster]",			"",				"human_merc_bow",				"human_merc",			"model_default",				"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_HUMAN_MERCENARY",			 qtrue },
	{ "Mercenary",						"[Jedi Academy - Repeater]",			"",				"human_merc_rep",				"human_merc",			"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_HUMAN_MERCENARY",			 qtrue },
	{ "Mercenary",						"[Jedi Academy - Flechette]",			"",				"human_merc_flc",				"human_merc",			"model_default",				"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_HUMAN_MERCENARY",			 qtrue },
	{ "Mercenary",						"[Jedi Academy - Concussion]",			"",				"human_merc_cnc",				"human_merc",			"model_default",				"menu_wp_concussion",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/humanmerc1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_HUMAN_MERCENARY",			 qtrue },
	{ "Moff Gideon",					"[The Mandalorian]",					"",				"md_gideon",					"gideon",				"model_default",				"darksaber_tm",				"",						"black",		"",			2,		4,		ERA_EMPIRE,			BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/finn/gideon/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MOFF_GIDEON",				qfalse },
	{ "Noghri",							"[Jedi Academy]",						"",				"Noghri",						"noghri",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/noghri1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_NOGHRI",						qfalse },
	{ "Pic",							"[Dark Forces II]",						"",				"md_pic",						"Pic",					"model_default",				"",							"",						"",				"",			1,		2,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/pic/misc/taunt1.mp3",					"",		0.6f,	"@MD_CHAR_DESC_PIC",						qfalse },
	{ "Reborn",							"[Jedi Academy - Lightsaber]",			"",				"reborn",						"reborn",				"model_default",				"reborn",					"",						"red",			"",			1,		2,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1JO/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBORN",						qfalse },
	{ "Reborn",							"[Jedi Academy - Force User]",			"",				"rebornforceuser",				"reborn",				"model_forceuser",				"reborn",					"",						"red",			"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1JO/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Acrobat]",				"",				"rebornacrobat",				"reborn",				"model_acrobat",				"reborn",					"",						"red",			"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1JO/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Fencer]",				"",				"rebornfencer",					"reborn",				"model_fencer",					"reborn",					"",						"red",			"",			1,		2,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1JO/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Boss]",				"",				"rebornboss",					"reborn",				"model_boss",					"shadowtrooper",			"",						"red",			"",			1,		14,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1JO/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Shadowtrooper]",		"",				"shadowtrooper",				"shadowtrooper",		"model_default",				"shadowtrooper",			"",						"red",			"",			1,		14,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shadowtrooper/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Dual]",				"",				"reborn_dual",					"reborn_new_f",			"model_red",					"reborn",					"reborn",				"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/alora/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Staff]",				"",				"reborn_staff",					"reborn_new",			"model_red",					"dual_1",					"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Master]",				"",				"rebornmaster",					"reborn_twin",			"model_boss",					"rebornmaster",				"",						"red",			"",			1,		14,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/reborn1/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Lightsaber]",			"",				"cultist_saber_all",			"reborn_concept",		"model_default",				"reborn",					"",						"red",			"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cultist1/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Lightsaber]",			"",				"cultist_saber2",				"reborn_concept",		"model_force",					"reborn",					"",						"red",			"",			1,		2,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cultist1/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Reborn",							"[Jedi Academy - Lightsaber]",			"",				"cultist_saber_all2",			"reborn_concept",		"model_fencer",					"reborn",					"",						"red",			"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cultist1/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_REBORN",						 qtrue },
	{ "Saboteur",						"[Jedi Academy]",						"",				"saboteur",						"saboteur",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sab1/misc/taunt.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SABOTEUR",					 qtrue },
	{ "Purge Trooper",					"[Jedi Fallen Order]",					"",				"purge_trooper",				"purgetrooper",			"model_staff",					"purge_staff",				"",						"",				"",			7,		128,	ERA_EMPIRE,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/purgetrooper/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PURGE_TROOPER",				qfalse },
	{ "Purge Trooper",					"[Jedi Fallen Order - Commander]",		"",				"purge_trooper_comm",			"purgetrooper",			"model_default",				"menu_wp_clonerifle",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/purgetrooper/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PURGE_TROOPER",				 qtrue },
	{ "Purge Trooper",					"[Jedi Fallen Order - Hammer]",			"",				"purge_trooper_hammer",			"purgetrooper",			"model_hammer",					"purge_hammer",				"",						"",				"",			7,		128,	ERA_EMPIRE,			BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/purgetrooper/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PURGE_TROOPER",				 qtrue },
	{ "Purge Trooper",					"[Jedi Fallen Order - Dagger]",			"",				"purge_trooper_dual",			"purgetrooper",			"model_baton",					"purge_dagger",				"purge_dagger",			"",				"",			6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/purgetrooper/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_PURGE_TROOPER",				 qtrue },
	{ "R2-Q5",							"[Episode VI]",							"",				"r2d2_imp",						"r2d2",					"model_imp",					"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/r2d2/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_R2_Q5",						qfalse },
	{ "Probe Droid",					"[Episode V]",							"",				"probe",						"probe",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/probe/misc/probetalk1.mp3",			"",		0.3f,	"@MD_CHAR_DESC_PROBE_DROID",				 qtrue },
	{ "Interrogator Droid",				"[Episode IV]",							"",				"interrogator",					"interrogator",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/interrogator/misc/torture_droid_inject.mp3", "", 1.0f,	"@MD_CHAR_DESC_INTERROGATOR_DROID",			 qtrue },
	{ "Mouse Droid",					"[Episode IV-VI]",						"",				"mouse",						"mouse",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/mouse/misc/mousego1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_MOUSE_DROID",				 qtrue },
	{ "4D6-J-A7",						"[Rogue One]",							"",				"protocol_imp",					"protocol",				"model_imp",					"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/protocol/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_4D6_J_A7",					 qtrue },
	{ "Rax Joris",						"[Jedi Academy]",						"",				"rax",							"rax_joris",			"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rax/misc/taunt.mp3",					"",		1.0f,	"@MD_CHAR_DESC_RAX_JORIS",					qfalse },
	{ "Saber Training Droid",			"[The Force Unleashed]",				"",				"sabertraining_droid",			"sabertraining_droid",	"model_default",				"training",					"",						"blue",			"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_SABER_TRAINING_DROID",		qfalse },
	{ "Force Training Droid",			"[The Force Unleashed]",				"",				"combattraining_droid",			"sabertraining_droid",	"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_FORCE_TRAINING_DROID",		 qtrue },
	{ "Sariss",							"[Dark Forces II]",						"",				"md_sariss",					"sariss",				"model_default",				"sariss",					"",						"blue",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sariss/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SARISS",						qfalse },
	{ "Sariss",							"[Dark Forces II - Cloaked]",			"",				"md_sariss_cape",				"sariss",				"model_cape",					"sariss",					"",						"blue",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sariss/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SARISS",						 qtrue },
	{ "Shin Hati",						"[Ahsoka]",								"",				"md_shin",						"shin",					"model_default",				"shin",						"",						"red",			"",			1,		6,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shin/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SHIN_HATI",					qfalse },
	{ "Shin Hati",						"[Ahsoka - Robed]",						"",				"md_shin_robed",				"shin",					"model_cloak",					"shin",						"",						"red",			"",			1,		6,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shin/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SHIN_HATI",					 qtrue },
	{ "Shin Hati",						"[Ahsoka - Hooded]",					"",				"md_shin_hooded",				"shin",					"model_hood",					"shin",						"",						"red",			"",			1,		6,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/shin/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SHIN_HATI",					 qtrue },
	{ "Starkiller",						"[The Force Unleashed]",				"",				"md_starkiller",				"stk_training_gear",	"model_default",				"starkiller_m",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt.wav",			"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					qfalse },
	{ "Starkiller",						"[The Force Unleashed - Sith Stalker]",	"",				"md_sithstalker",				"sithstalker",			"model_default",				"sith_stalker",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/sithstalker/misc/taunt.wav",			"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					 qtrue },
	{ "Lord Starkiller",				"[The Force Unleashed]",				"",				"md_stk_lord",					"lord_stk",				"model_default",				"sith_stalker",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lord_stk/misc/taunt.wav",				"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					 qtrue },
	{ "Lord Starkiller",				"[The Force Unleashed - Tatooine]",		"",				"md_stk_tat",					"lord_stk_tat",			"model_default",				"sith_stalker",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/lord_stk/misc/taunt.wav",				"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					 qtrue },
	{ "Lord Starkiller",				"[The Force Unleashed - Endor]",		"",				"md_stk_endor2",				"SithStarkiller",		"model_default2",				"galenmarek",				"galenmarek",			"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt.wav",			"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					 qtrue },
	{ "Lord Starkiller",				"[The Force Unleashed - Endor Hooded]",	"",				"md_stk_endor",					"SithStarkiller",		"model_default",				"galenmarek",				"galenmarek",			"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/starkiller/misc/taunt.wav",			"",		1.0f,	"@MD_CHAR_DESC_STARKILLER",					 qtrue },
	{ "Stormtrooper",					"[Episode IV-VI]",						"",				"stormtrooper",					"stormtrooper",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				qfalse },
	{ "Stormtrooper",					"[Episode IV-VI - Officer]",			"",				"stofficer",					"stormtrooper",			"model_officer",				"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Stormtrooper",					"[Episode IV-VI - Commander]",			"",				"STCommander",					"stormtrooper",			"model_officer",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Scout Trooper",					"[Episode IV-VI - Scout]",				"",				"scouttrooper",					"scouttrooper",			"model_default",				"menu_wp_disruptor",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Scout Trooper",					"[Episode IV-VI - Scout Commander]",	"",				"scouttrooper_officer",			"scouttrooper",			"model_captain",				"militia_baton",			"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Snowtrooper",					"[Episode IV-VI]",						"",				"SnowTrooper",					"snowtrooper",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Tie Fighter Pilot",				"[Episode IV-VI - Pilot]",				"",				"StormPilot",					"stormpilot",			"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Shock Trooper",					"[Coruscant Guard]",					"",				"stshock",						"stshock",				"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Shock Trooper Commander",		"[Coruscant Guard]",					"",				"stshock2",						"stshock",				"model_commander",				"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Stormtrooper",					"[Vader's Fist]",						"",				"501st_st",						"501st_stormie",		"model_stcommando",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Stormtrooper",					"[Vader's Fist - Officer]",				"",				"501st_stofficer",				"501st_stormie",		"model_officer",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Death Trooper",					"[Rogue One]",							"",				"md_deathtrooper",				"deathtrooper",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/deathtrooper/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_TROOPER",				 qtrue },
	{ "Death Trooper",					"[Rogue One - Commander]",				"",				"md_deathtrooper_commander",	"deathtrooper",			"model_commander",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/deathtrooper/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_DEATH_TROOPER",				 qtrue },
	{ "Shoretrooper",					"[Rogue One]",							"",				"md_shoretrooper",				"shoretrooper",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Shoretrooper Elite",				"[Rogue One]",							"",				"md_shoretrooper_elite",		"shoretrooper",			"model_elite",					"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Tank Trooper",					"[Rogue One]",							"",				"md_tanktrooper",				"shoretrooper",			"model_tank",					"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Stormtrooper",					"[Triton Squad]",						"",				"Stormie_TS",					"stormie_TS",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_TRITON_SQUAD",	 qtrue },
	{ "Stormtrooper",					"[Triton Squad - Officer]",				"",				"STOfficer_TS",					"stormie_TS",			"model_officer",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_TRITON_SQUAD",	 qtrue },
	{ "Stormtrooper",					"[Triton Squad - Heavy]",				"",				"STHeavy_TS",					"stormie_TS",			"model_heavy",					"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_TRITON_SQUAD",	 qtrue },
	{ "Stormtrooper",					"[Triton Squad - Heavy]",				"",				"STHeavy2_TS",					"stormie_TS",			"model_blue",					"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_TRITON_SQUAD",	 qtrue },
	{ "Stormtrooper",					"[Triton Squad - Heavy]",				"",				"STHeavy3_TS",					"stormie_TS",			"model_red",					"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/stofficer1/misc/victory1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_TRITON_SQUAD",	 qtrue },
	{ "Shadow Trooper",					"[Jedi Academy]",						"",				"shadowst",						"shadow_stormtrooper",	"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Imperial Evo Trooper",			"[Jedi Academy]",						"",				"evotrooper",					"evotrooper",			"model_default",				"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Shadow Evo Trooper",				"[Jedi Academy]",						"",				"evoshadow",					"evotrooper",			"model_shadow",					"menu_wp_concussion",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Swamptrooper",					"[Jedi Academy]",						"",				"swamptrooper",					"swamptrooper",			"model_default",				"menu_wp_flechette",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER",				 qtrue },
	{ "Rockettrooper",					"[Jedi Academy]",						"",				"rockettrooper2officer",		"rockettrooper",		"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rockettrooper/misc/anger3.mp3",		"",		0.6f,	"@MD_CHAR_DESC_ROCKETTROOPER",				 qtrue },
	{ "Hazardtrooper",					"[Jedi Academy]",						"",				"hazardtrooperconcussion",		"hazardtrooper",		"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hazardtrooper1/misc/anger3.mp3",		"",		0.5f,	"@MD_CHAR_DESC_HAZARDTROOPER",				 qtrue },
	{ "Taron Malicos",					"[Jedi Fallen Order]",					"",				"md_malicos",					"taron_malicos",		"model_default",				"malicos",					"malicos",				"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/malicos/misc/anger3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TARON_MALICOS",				qfalse },
	{ "Tavion Axmis",					"[Jedi Academy]",						"",				"tavion",						"tavion",				"model_default",				"tavion",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tavion/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TAVION_AXMIS",				qfalse },
	{ "Tavion Axmis",					"[Jedi Academy - Cult of Ragnos]",		"",				"tavion_new",					"tavion_new",			"model_default",				"tavion",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tavion/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TAVION_AXMIS",				 qtrue },
	{ "Tavion Axmis",					"[Jedi Academy - Ragnos' Scepter]",		"",				"tavion_scepter",				"tavion_new",			"model_default",				"tavion",					"",						"red",			"",			6,		64,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tavion/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TAVION_AXMIS",				 qtrue },
	{ "Tavion Axmis",					"[Jedi Academy - Alternate]",			"",				"tavion2",						"reborn_concept",		"model_tavion",					"tavion",					"",						"red",			"",			5,		32,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tavion/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TAVION_AXMIS",				 qtrue },
	{ "The Grand Inquisitor",			"[Rebels]",								"",				"md_inquisitor_rebels",			"GI_rebels",			"model_default",				"inquisitor",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/inquisitor/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_GRAND_INQUISITOR",		qfalse },
	{ "The Grand Inquisitor",			"[Rebels - Temple Guard]",				"",				"md_templeguard_inquisitor",	"GI_rebels",			"model_jtguard_gi",				"temple_guard_reb",			"",						"yellow",		"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/inquisitor/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_GRAND_INQUISITOR",		 qtrue },
	{ "The Second Sister",				"[Jedi Fallen Order]",					"",				"md_2ndsister",					"secondsister",			"model_default",				"inquisitor6",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/secondsister/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_SECOND_SISTER",			qfalse },
	{ "The Third Sister",				"[Kenobi]",								"",				"md_reva",						"reva",					"model_default",				"inquisitor7",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_THE_THIRD_SISTER",			qfalse },
	{ "The Fifth Brother",				"[Rebels]",								"",				"md_5thbrother",				"5thbrother",			"model_default",				"inquisitor2",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/5th_brother/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_FIFTH_BROTHER",			qfalse },
	{ "The Seventh Sister",				"[Rebels]",								"",				"md_7thsister",					"7thsister",			"model_default",				"inquisitor3",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/7th_sister/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_SEVENTH_SISTER",			qfalse },
	{ "The Eighth Brother",				"[Rebels]",								"",				"md_8thbrother",				"8thbrother",			"model_default",				"inquisitor4",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/5th_brother/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_EIGHTH_BROTHER",			qfalse },
	{ "The Ninth Sister",				"[Rebels]",								"",				"md_9thsister",					"9thsister",			"model_default",				"inquisitor5",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_THE_NINTH_SISTER",			qfalse },
	{ "The Tenth Brother",				"[Darth Vader: Dark Lord of the Sith]",	"",				"md_10thbrother",				"10thbrother",			"model_default",				"inquisitor_shoto",			"inquisitor_shoto",		"red",			"red",		6,		64,		ERA_EMPIRE,			BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/10thbrother/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_TENTH_BROTHER",			qfalse },
	{ "The Eleventh Brother",			"[Maul Shadow Lord]",					"",				"md_11thbrother",				"11thbrother",			"model_default",				"inquisitor_crow",			"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/11thbrother/misc/taunt4.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_ELEVENTH_BROTHER",		qfalse },
	{ "The Thirteenth Sister",			"[Inquisitor: Rise of the Red Blade]",	"",				"md_13thsister",				"13thsister",			"model_default",				"inquisitor6",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/13thsister/misc/taunt3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_THE_THIRTEENTH_SISTER",		qfalse },
	{ "Tualon Yaluna",					"[Inquisitor: Rise of the Red Blade]",	"",				"md_tualon",					"tualon",				"model_default",				"inquisitor",				"",						"red",			"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/tualon/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_TUALON_YALUNA",				qfalse },
	{ "Trandoshan",						"[Jedi Academy]",						"",				"Trandoshan",					"Trandoshan",			"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/trandoshan1/misc/taunt.mp3",			"",		1.0f,	"@MD_CHAR_DESC_TRANDOSHAN",					qfalse },
	{ "Vizam",							"[Episode VI]",							"",				"vizam_tgpoc",					"vizam",				"model_default",				"tusken_chieftain_gaffi",	"",						"",				"",			7,		128,	ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/weequay/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_VIZAM",						qfalse },
	{ "Wampa",							"[Episode V - Snow]",					"",				"wampa",						"wampa",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/wampa/misc/anger3.mp3",				"",		0.6f,	"@MD_CHAR_DESC_WAMPA",						qfalse },
	{ "Wampa",							"[Episode V - Jungle]",					"",				"junglewampa",					"wampa",				"model_jungle",					"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/wampa/misc/anger3.mp3",				"",		0.6f,	"@MD_CHAR_DESC_WAMPA",						 qtrue },
	{ "Wampa",							"[Episode V - Swamp]",					"",				"swampwampa",					"wampa",				"model_swamp",					"",							"",						"",				"",			0,		0,		ERA_EMPIRE,			BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/wampa/misc/anger3.mp3",				"",		0.6f,	"@MD_CHAR_DESC_WAMPA",						 qtrue },
	{ "Weequay",						"[Jedi Academy]",						"",				"weequay",						"weequay",				"model_sp",						"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_EMPIRE,			TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/weequay/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_WEEQUAY",					qfalse },
	{ "Yun",							"[Dark Forces II]",						"",				"md_yun",						"yun",					"model_default",				"Yun",						"",						"yellow",		"",			2,		4,		ERA_EMPIRE,			BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/yun/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_YUN",						qfalse },
	//{ "Imperial Jumptrooper",	?
	//{ "ATST" ?
	// Resistance
	{ "Black Krrsantan",				"[The Mandalorian]",					"",				"md_krrsantan",					"krrsantan",			"model_default",				"menu_wp_bowcaster",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/chewbacca/misc/ffturn.mp3",			"",		1.0f,	"@MD_CHAR_DESC_BLACK_KRRSTANTAN",			qfalse },
	{ "Cara Dune",						"[The Mandalorian]",					"",				"md_cara_dune",					"caradune",				"model_default",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cara/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_CARA_DUNE",					qfalse },
	{ "Din Djarin",						"[The Mandalorian]",					"",				"md_dindjarin",					"dindjarin",			"model_default",				"darksaber_tm",				"",						"black",		"",			2,		4,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/themando/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DIN_DJARIN",					qfalse },
	{ "Din Djarin",						"[The Mandalorian - Jetpack]",			"",				"md_dindjarin_s3",				"dindjarin",			"model_jetpack",				"darksaber_tm",				"",						"black",		"",			2,		4,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/themando/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_DIN_DJARIN",					 qtrue },
	{ "Fennec Shand",					"[The Mandalorian]",					"",				"md_fennec",					"fennec",				"model_default",				"menu_wp_disruptor",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_FENNEC_SHAND",				qfalse },
	{ "Fennec Shand",					"[The Mandalorian - Helmet]",			"",				"md_fennec_helmet",				"fennec",				"model_helmet",					"menu_wp_disruptor",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_FENNEC_SHAND",				 qtrue },
	{ "Finn",							"[Episode VII]",						"",				"md_finn",						"finn",					"model_default",				"rey_ep7",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/finn/misc/taunt5.mp3",					"",		1.0f,	"@MD_CHAR_DESC_FINN",						qfalse },
	{ "Greef Karga",					"[The Mandalorian]",					"",				"md_greef",						"greef",				"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/greef/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_GREEF_KARGA",				qfalse },
	{ "Grogu",							"[The Mandalorian]",					"",				"md_grogu",						"grogu",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_RESISTANCE,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		0.5f,	"@MD_CHAR_DESC_GROGU",						qfalse },
	{ "Kuiil",							"[The Mandalorian]",					"",				"md_kuiil",						"kuiil",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_RESISTANCE,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/cara/misc/taunt2.mp3",					"",		0.7f,	"@MD_CHAR_DESC_KUIIL",						qfalse },
	{ "Luke Skywalker",					"[Episode VII - Robed]",				"",				"md_luke_tfa",					"luke_tfa",				"model_cloak_glove",			"luke",						"",						"green",		"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_tlj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER_SEQUEL",		qfalse },
	{ "Luke Skywalker",					"[Episode VII - Hooded]",				"",				"md_luke_tfa_hooded",			"luke_tfa",				"model_hood_glove",				"luke",						"",						"green",		"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_tlj/misc/taunt2.mp3",				"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER_SEQUEL",		 qtrue },
	{ "Luke Skywalker",					"[Episode VIII - Crait]",				"",				"md_luke_crait",				"luke_crait",			"model_default",				"rey_ep7",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/luke_tlj/misc/victory3.mp3",			"",		1.0f,	"@MD_CHAR_DESC_LUKE_SKYWALKER_SEQUEL",		 qtrue },
	{ "New Republic Soldier",			"[The Mandalorian]",					"",				"nrep_sold",					"nrep_sold",			"model_default",				"menu_wp_rebelblaster",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rebel/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_NEW_REPUBLIC_SOLDIER",		qfalse },
	{ "New Republic Security Droid",	"[The Mandalorian]",					"",				"md_new_rep_sec_droid",			"NRSD",					"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_NEW_REPUBLIC_SECURITY_DROID", qfalse },
	{ "Paz Vizsla",						"[The Mandalorian]",					"",				"pazvizsla",					"pazvizsla",			"model_default",				"menu_wp_repeater_kotor",	"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PAZ_VIZSLA",					qfalse },
	{ "Poe Dameron",					"[Episode VII]",						"",				"md_poe_resistance",			"poe",					"model_resistance",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/poe/misc/gloat2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_POE_DAMERON",				qfalse },
	{ "Poe Dameron",					"[Episode VII - Officer]",				"",				"md_poe_officer",				"poe",					"model_officer",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/poe/misc/gloat2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_POE_DAMERON",				 qtrue },
	{ "Poe Dameron",					"[Episode VII - Pilot]",				"",				"md_poe",						"poe",					"model_default",				"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/poe/misc/gloat2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_POE_DAMERON",				 qtrue },
	{ "Poe Dameron",					"[Episode VII - Pilot Helmet]",			"",				"md_poe_helmet",				"poe",					"model_helmet",					"menu_wp_blaster_pistol",	"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST2,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/poe/misc/gloat2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_POE_DAMERON",				 qtrue },
	{ "Resistance Trooper",				"[Episode VII-IX]",						"",				"md_resistance2",				"resistance",			"model_soldier",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/resistance/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_RESISTANCE_TROOPER",			qfalse },
	{ "Resistance Trooper",				"[Episode VII-IX]",						"",				"md_resistance",				"resistance",			"model_default",				"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/resistance/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_RESISTANCE_TROOPER",			 qtrue },
	{ "Resistance Trooper",				"[Episode VII-IX]",						"",				"md_resistance_elite",			"resistance",			"model_elite",					"menu_wp_rebelrifle",		"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/resistance/misc/taunt2.mp3",			"",		1.0f,	"@MD_CHAR_DESC_RESISTANCE_TROOPER",			 qtrue },
	{ "Rey",							"[Episode VII - Jakku]",				"",				"md_rey_qs",					"rey",					"model_default",				"rey_qs",					"",						"",				"",			7,		128,	ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						qfalse },
	{ "Rey",							"[Episode VII - Jakku Lightsaber]",		"",				"md_rey",						"rey",					"model_default",				"rey_ep7",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt2.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rey",							"[Episode VII - Resistance Scout]",		"",				"md_rey_res",					"rey",					"model_resistance",				"rey_ep7",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rey",							"[Episode VIII - Grey Jedi Wrap]",		"",				"md_rey_jedi",					"rey",					"model_jedi",					"rey_ep7",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rey",							"[Episode IX - White Jedi Wrap]",		"",				"md_rey_ros",					"rey_skywalker",		"model_default",				"rey_ep9",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rey",							"[Episode IX - White Jedi Wrap Hooded]", "",			"md_rey_ros_hooded",			"rey_skywalker",		"model_hood",					"rey_ep9",					"",						"blue",			"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rey Skywalker",					"[Episode IX - Skywalker]",				"",				"md_rey_skywalker",				"rey_skywalker",		"model_default",				"rey2_ep9",					"",						"yellow",		"",			1,		14,		ERA_RESISTANCE,		BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rey/misc/taunt4.mp3",					"",		1.0f,	"@MD_CHAR_DESC_REY",						 qtrue },
	{ "Rose Tico",						"[Episode VIII]",						"",				"md_rose_tico",					"rose_tico",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_RESISTANCE,		TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/rose/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_ROSE_TICO",					qfalse },
	{ "The Armorer",					"[The Mandalorian]",					"",				"armorer",						"mando_arm",			"model_default",				"mando_arm",				"mando_arm2",			"",				"",			0,		0,		ERA_RESISTANCE,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_THE_ARMORER",				qfalse },
	{ "The Armorer",					"[The Mandalorian - Jetpack]",			"",				"armorer_jet",					"mando_arm",			"model_jetpack",				"mando_arm",				"mando_arm2",			"",				"",			0,		0,		ERA_RESISTANCE,		BOTH_MD_CIN_1,						BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_THE_ARMORER",				 qtrue },

	// First Order
	{ "Armitage Hux",					"[Episode VII]",						"",				"md_hux",						"hux",					"model_default",				"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hux/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_ARMITAGE_HUX",				qfalse },
	{ "Armitage Hux",					"[Episode VII - Coat]",					"",				"md_hux_coat",					"hux",					"model_coat",					"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hux/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_ARMITAGE_HUX",				 qtrue },
	{ "Armitage Hux",					"[Episode VII - Coat & Hat]",			"",				"md_hux_coat_hat",				"hux",					"model_coat_hat",				"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND4,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/hux/misc/taunt1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_ARMITAGE_HUX",				 qtrue },
	{ "Captain Phasma",					"[Episode VII]",						"",				"md_phasma",					"phasma",				"model_default",				"menu_wp_firstorder",		"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/phasma/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CAPTAIN_PHASMA",				qfalse },
	{ "Captain Phasma",					"[Episode VII - Baton]",				"",				"md_phasma_baton",				"phasma",				"model_default",				"phasma_baton",				"",						"",				"",			2,		4,		ERA_FIRST_ORDER,	BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/phasma/misc/taunt1.mp3",				"",		1.0f,	"@MD_CHAR_DESC_CAPTAIN_PHASMA",				 qtrue },
	{ "Emperor Palpatine",				"[Episode IX - Reborn]",				"",				"md_emperor_ros",				"palpatine_ros",		"model_default",				"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_ros/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_EMPEROR_PALPATINE_SEQUEL",	qfalse },
	{ "Emperor Palpatine",				"[Episode IX - Blind]",					"",				"md_emperor_ros_blind",			"palpatine_ros",		"model_blind",					"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/palpatine_ros/misc/taunt1.mp3",		"",		1.0f,	"@MD_CHAR_DESC_EMPEROR_PALPATINE_SEQUEL",	 qtrue },
	{ "Kylo Ren",						"[Episode VII - No Helmet]",			"",				"md_kylo_tfa",					"kylo_ren",				"model_nomask",					"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					qfalse },
	{ "Kylo Ren",						"[Episode VII - Helmet]",				"",				"md_kylo_tfa_helmet",			"kylo_ren",				"model_nohood",					"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode VII - Hooded]",				"",				"md_kylo_tfa_hooded",			"kylo_ren",				"model_default",				"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode VIII - No Helmet]",			"",				"md_kylo_tlj",					"kylo_ren",				"model_tlj_nomaskb",			"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode VIII - Helmet]",				"",				"md_kylo_tlj_helmet",			"kylo_ren",				"model_tlj",					"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode VIII - Shirtless]",			"",				"md_kylo_shirtless",			"ben_swolo",			"model_default",				"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode VIII - Robed]",				"",				"md_kylo_tlj_cape",				"kylo_ren",				"model_tlj_nomaska",			"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode IX - Robed]",					"",				"md_kylo_ros_cape",				"kylo_ren",				"model_ros_nomask",				"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode IX - Helmet]",				"",				"md_kylo_ros_helmet",			"kylo_ren",				"model_ros",					"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren/misc/taunt3.mp3",				"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode IX - Hooded]",				"",				"md_kylo_ros_hooded",			"kylo_ren",				"model_ros_hood",				"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Episode IX - Redeemed]",				"",				"md_ben_solo",					"ben_solo",				"model_default",				"rey_ep9",					"",						"blue",			"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/kylo_ren_nomask/misc/taunt2.mp3",		"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Kylo Ren",						"[Matt the Radar Technician]",			"",				"md_kylo_matt",					"matradartech",			"model_default",				"kylo_ren",					"",						"unstable_red",	"",			1,		46,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/matradartech/misc/taunt1.mp3",			"",		1.0f,	"@MD_CHAR_DESC_KYLO_REN",					 qtrue },
	{ "Praetorian Guard",				"[Episode VIII - Lance]",				"",				"md_pguard",					"praetorian_guard",		"model_default",				"vibro-voluge",				"",						"",				"",			2,		4,		ERA_FIRST_ORDER,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRAETORIAN_GUARD",			qfalse },
	{ "Praetorian Guard",				"[Episode VIII - Axe]",					"",				"md_pguard2",					"praetorian_guard",		"model_thirdguard",				"electro-bisento",			"",						"",				"",			3,		8,		ERA_FIRST_ORDER,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRAETORIAN_GUARD",			 qtrue },
	{ "Praetorian Guard",				"[Episode VIII - Sword]",				"",				"md_pguard3",					"praetorian_guard",		"model_thirdguard",				"electro-chain_whip",		"",						"",				"",			1,		2,		ERA_FIRST_ORDER,	BOTH_SABERFAST_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRAETORIAN_GUARD",			 qtrue },
	{ "Praetorian Guard",				"[Episode VIII - Vibroaxe]",			"",				"md_pguard4",					"praetorian_guard",		"model_secondguard",			"vibro-arbir_blades",		"vibro-arbir_blades",	"",				"",			6,		64,		ERA_FIRST_ORDER,	BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRAETORIAN_GUARD",			 qtrue },
	{ "Praetorian Guard",				"[Episode VIII - Vibrostaff]",			"",				"md_pguard5",					"praetorian_guard",		"model_secondguard",			"vibro-arbir_blades_staff",	"",						"",				"",			7,		128,	ERA_FIRST_ORDER,	BOTH_STAND_BLOCKING_ON_STAFF,		BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_PRAETORIAN_GUARD",			 qtrue },
	{ "Ren",							"[Knights of Ren]",						"",				"md_ren",						"ren",					"model_default",				"ren",						"",						"red",			"",			3,		12,		ERA_FIRST_ORDER,	BOTH_SABERSLOW_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"",													"",		1.0f,	"@MD_CHAR_DESC_REN",						qfalse },
	{ "Stormtrooper",					"[Episode VII-IX]",						"",				"stormie_tfa",					"stormie_tfa",			"model_default",				"menu_wp_firstorder",		"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_FIRST_ORDER",	qfalse },
	{ "Stormtrooper",					"[Episode VII-IX - Officer]",			"",				"stormie_tfa_officer",			"stormie_tfa",			"model_pauldron",				"menu_wp_firstorder",		"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_STORMTROOPER_FIRST_ORDER",	 qtrue },
	{ "Riot Stormtrooper",				"[Episode VII-IX - Riot]",				"",				"stormie_tfa_riot",				"stormie_tfa",			"model_default",				"riot_baton",				"riot_shield",			"",				"",			6,		64,		ERA_FIRST_ORDER,	BOTH_SABERDUAL_STANCE_JKA,			BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger1.mp3",					"",		1.0f,	"@MD_CHAR_DESC_RIOT_STORMTROOPER_FIRST_ORDER", qtrue },
	{ "Sith Trooper",					"[Episode IX]",							"",				"md_sithtrooper",				"sithtrooper",			"model_default",				"menu_wp_blaster",			"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SITH_TROOPER",				 qtrue },
	{ "Sith Trooper",					"[Episode IX - Commander]",				"",				"md_sithtrooper_commander",		"sithtrooper",			"model_officer",				"menu_wp_repeater",			"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	TORSO_WEAPONREST3,					BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/st1/misc/anger3.mp3",					"",		1.0f,	"@MD_CHAR_DESC_SITH_TROOPER",				 qtrue },
	{ "Supreme Leader Snoke",			"[Episode VIII]",						"",				"md_snoke",						"snoke",				"model_default",				"",							"",						"",				"",			0,		0,		ERA_FIRST_ORDER,	BOTH_STAND1,						BOTH_PAIN1,			BOTH_PAIN2,			"sound/chars/snoke/misc/taunt4.mp3",				"",		1.0f,	"@MD_CHAR_DESC_SUPREME_LEADER_SNOKE",		qfalse },

	{ "",								"",										"",				"",								"",						"",								"",							"",						"",				"",			0,		0,		TOTAL_ERAS,			0,						0,					0,						"",			"",		1.0f,	"",											qfalse },
};
constexpr int NO_OF_MD_MODELS = sizeof(charMD) / sizeof(charMD[0]);

static qhandle_t mdHeadIcons[NO_OF_MD_MODELS];

static int eraIndex[TOTAL_ERAS + 1];
static void MD_BG_GenerateEraIndexes(void) {
	int i = 0;
	int factionMD = 0;
	eraIndex[factionMD] = 0;

	for (i = 0; i < NO_OF_MD_MODELS; i++)
	{ // Search only in our index location, we have been given a class
		if (charMD[i].era != factionMD) {
			factionMD++;
			eraIndex[factionMD] = i;
		}
	}
	//	eraIndex[factionMD + 1] = i; // Set up out of bounds case.
}

static const char* MD_UI_SelectedTeamHead(int index, int* actual) {
	int i = 0, c = 0;
	for (i = eraIndex[uiEra]; i < eraIndex[uiEra + 1]; i++) {
		if (i >= eraIndex[uiEra] && i < eraIndex[uiEra + 1]) {
			if (c == index) {
				*actual = i;
				return charMD[i].model;
			}
			else {
				c++;
			}
		}
	}
	return "";
}

static const char* MD_UI_SelectedTeamHead_SubDivs(int index, int* actual) {
	int i = 0, c = 0;

	for (i = eraIndex[uiEra]; i < eraIndex[uiEra + 1]; i++) {
		if (i >= eraIndex[uiEra] && i < eraIndex[uiEra + 1]) {
			if (!charMD[i].isSubDiv) { // hasSubDiv
				int k = 0;
				for (k = 1; k < NO_OF_MD_MODELS; k++) {
					if (charMD[i + k].isSubDiv)
						c--;
					else
						k = NO_OF_MD_MODELS;
				}
			}

			if (c == index) {
				while (charMD[i].isSubDiv)
					i--;

				*actual = i;
				return charMD[i].model;
			}
			else {
				c++;
			}
		}
	}
	return "";
}
#endif

static int duelMapIndex = 1;

typedef struct {
	const char* duelMapName;
	const char* duelMapDesc;
	const char* duelMapBSP;
	const char* duelMapImage;
} duelMaps_t;

static constexpr duelMaps_t duelMaps[] = {
	// duelMapName							// duelMapDesc							// duelMapBSP					// duelMapImage
	// Episode 1
	{ "@MD_MENU_MAIN_DM_EPISODE_1",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_N_TFF",				"@MD_MENU_MAIN_DM_N_TFF_DESC",			"duel_tradefed",				"levelshots/bg_tradefed" },
	{ "@MD_MENU_MAIN_DM_N_COT",				"@MD_MENU_MAIN_DM_N_COT_DESC",			"duel_theed",					"levelshots/bg_theed" },
	{ "@MD_MENU_MAIN_DM_N_OG",				"@MD_MENU_MAIN_DM_N_OG_DESC",			"duel_otoh_gunga",				"levelshots/bg_otoh_gunga" },
	{ "@MD_MENU_MAIN_DM_T_MES",				"@MD_MENU_MAIN_DM_T_MES_DESC",			"duel_mos_espa",				"levelshots/bg_mos_espa" },
	{ "@MD_MENU_MAIN_DM_N_TGC",				"@MD_MENU_MAIN_DM_N_TGC_DESC",			"duel_dotf",					"levelshots/bg_dotf" },
	{ "@MD_MENU_MAIN_DM_N_QGF",				"@MD_MENU_MAIN_DM_N_QGF_DESC",			"duel_quigonfuneral",			"levelshots/bg_quigonfuneral" },

	// Episode 2
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_2",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_K_CF",				"@MD_MENU_MAIN_DM_K_CF_DESC",			"duel_kamino",					"levelshots/bg_kamino" },
	{ "@MD_MENU_MAIN_DM_K_LP",				"@MD_MENU_MAIN_DM_K_LP_DESC",			"duel_kamino_lp",				"levelshots/bg_kamino_lp" },
	{ "@MD_MENU_MAIN_DM_T_TC",				"@MD_MENU_MAIN_DM_T_TC_DESC",			"duel_tusken",					"levelshots/bg_tusken" },
	{ "@MD_MENU_MAIN_DM_G_PA",				"@MD_MENU_MAIN_DM_G_PA_DESC",			"duel_geonosis_arena",			"levelshots/bg_geonosis_arena" },
	{ "@MD_MENU_MAIN_DM_G_B",				"@MD_MENU_MAIN_DM_G_B_DESC",			"duel_geonosis_battle",			"levelshots/bg_geonosis_battle" },
	{ "@MD_MENU_MAIN_DM_G_DSH",				"@MD_MENU_MAIN_DM_G_DSH_DESC",			"duel_geonosis_hangar",			"levelshots/bg_geonosis_hangar" },

	// Episode 3
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_3",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_C_TIH",				"@MD_MENU_MAIN_DM_C_TIH_DESC",			"duel_invisible_hand",			"levelshots/bg_invisible_hand" },
	{ "@MD_MENU_MAIN_DM_U_PC",				"@MD_MENU_MAIN_DM_U_PC_DESC",			"duel_utapau",					"levelshots/bg_utapau" },
	{ "@MD_MENU_MAIN_DM_U_SLP",				"@MD_MENU_MAIN_DM_U_SLP_DESC",			"duel_utapau_lp",				"levelshots/bg_utapau_lp" },
	{ "@MD_MENU_MAIN_DM_M_B",				"@MD_MENU_MAIN_DM_M_B_DESC",			"duel_mygeeto",					"levelshots/bg_mygeeto" },
	{ "@MD_MENU_MAIN_DM_C_C",				"@MD_MENU_MAIN_DM_C_C_DESC",			"duel_coruscantcity",			"levelshots/bg_coruscantcity" },
	{ "@MD_MENU_MAIN_DM_C_PA",				"@MD_MENU_MAIN_DM_C_PA_DESC",			"duel_padme_home",				"levelshots/bg_padme_home" },
	{ "@MD_MENU_MAIN_DM_C_PO",				"@MD_MENU_MAIN_DM_C_PO_DESC",			"duel_office",					"levelshots/bg_office" },
	{ "@MD_MENU_MAIN_DM_C_JTO",				"@MD_MENU_MAIN_DM_C_JTO_DESC",			"duel_jt_outside",				"levelshots/bg_jt_outside" },
	{ "@MD_MENU_MAIN_DM_C_JT",				"@MD_MENU_MAIN_DM_C_JT_DESC",			"duel_jeditemple",				"levelshots/bg_jeditemple" },
	{ "@MD_MENU_MAIN_DM_JT_TR",				"@MD_MENU_MAIN_DM_JT_TR_DESC",			"duel_jt_training",				"levelshots/bg_jt_training" },
	{ "@MD_MENU_MAIN_DM_C_SC",				"@MD_MENU_MAIN_DM_C_SC_DESC",			"duel_senate",					"levelshots/bg_senate" },
	{ "@MD_MENU_MAIN_DM_M_MF",				"@MD_MENU_MAIN_DM_M_MF_DESC",			"duel_mustafar",				"levelshots/bg_mustafar" },
	{ "@MD_MENU_MAIN_DM_M_MFD",				"@MD_MENU_MAIN_DM_M_MFD_DESC",			"duel_mus_both",				"levelshots/bg_mus_both" },
	{ "@MD_MENU_MAIN_DM_M_LR",				"@MD_MENU_MAIN_DM_M_LR_DESC",			"duel_mus_both2",				"levelshots/bg_mus_both2" },

	// Clone Wars and Rebels
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_CW_REBELS",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_A_PW",				"@MD_MENU_MAIN_DM_A_PW_DESC",			"duel_abafar",					"levelshots/bg_abafar" },
	{ "@MD_MENU_MAIN_DM_JT_D",				"@MD_MENU_MAIN_DM_JT_D_DESC",			"duel_jedi_dojo",				"levelshots/bg_jedi_dojo" },
	{ "@MD_MENU_MAIN_DM_JT_TG",				"@MD_MENU_MAIN_DM_JT_TG_DESC",			"duel_jt_garden",				"levelshots/bg_jt_garden" },
	{ "@MD_MENU_MAIN_DM_M_SPD",				"@MD_MENU_MAIN_DM_M_SPD_DESC",			"duel_mandalore",				"levelshots/bg_mandalore" },
	{ "@MD_MENU_MAIN_DM_M_SPN",				"@MD_MENU_MAIN_DM_M_SPN_DESC",			"duel_mandalore_night",			"levelshots/bg_mandalore_night" },
	{ "@MD_MENU_MAIN_DM_S_WBW",				"@MD_MENU_MAIN_DM_S_WBW_DESC",			"duel_wbw",						"levelshots/bg_wbw" },

	// The Force Unleashed
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_THE_FORCE_UNLEASHED", "",									"",								"" },
	{ "@MD_MENU_MAIN_DM_RS_TR",				"@MD_MENU_MAIN_DM_RS_TR_DESC",			"duel_rogue_tr",				"levelshots/bg_rogue_tr" },
	{ "@MD_MENU_MAIN_DM_JT_LP",				"@MD_MENU_MAIN_DM_JT_LP_DESC",			"duel_coruscantlp",				"levelshots/bg_coruscantlp" },
	{ "@MD_MENU_MAIN_DM_JT_LA",				"@MD_MENU_MAIN_DM_JT_LA_DESC",			"duel_jt_tfu",					"levelshots/bg_jt_library" },
	{ "@MD_MENU_MAIN_DM_DS_TFU",			"@MD_MENU_MAIN_DM_DS_TFU_DESC",			"duel_deathstar_tfu",			"levelshots/bg_deathstar_tfu" },
	{ "@MD_MENU_MAIN_DM_SD_TFH",			"@MD_MENU_MAIN_DM_SD_TFH_DESC",			"duel_tfu_tie_hangar",			"levelshots/bg_tfu_tie_hangar" },
	{ "@MD_MENU_MAIN_DM_K_TC",				"@MD_MENU_MAIN_DM_K_TC_DESC",			"duel_tfu2_kamino",				"levelshots/bg_tfu2_kamino" },

	// Rogue One
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_ROGUE_ONE",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_J_HC",				"@MD_MENU_MAIN_DM_J_HC_DESC",			"duel_jedhacity",				"levelshots/bg_jedhacity" },
	{ "@MD_MENU_MAIN_DM_M_VC",				"@MD_MENU_MAIN_DM_M_VC_DESC",			"duel_vad_castle",				"levelshots/bg_vad_castle" },
	{ "@MD_MENU_MAIN_DM_S_ISC",				"@MD_MENU_MAIN_DM_S_ISC_DESC",			"duel_scarif",					"levelshots/bg_scarif" },
	{ "@MD_MENU_MAIN_DM_SC_PH",				"@MD_MENU_MAIN_DM_SC_PH_DESC",			"duel_profundity",				"levelshots/bg_profundity" },

	// Episode 4
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_4",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_T_TS",				"@MD_MENU_MAIN_DM_T_TS_DESC",			"duel_twinsuns",				"levelshots/bg_twinsuns" },
	{ "@MD_MENU_MAIN_DM_T_LHD",				"@MD_MENU_MAIN_DM_T_LHD_DESC",			"duel_lars_homestead_day",		"levelshots/bg_lars_homestead_day" },
	{ "@MD_MENU_MAIN_DM_T_LHS",				"@MD_MENU_MAIN_DM_T_LHS_DESC",			"duel_lars_homestead_sunset",	"levelshots/bg_lars_homestead_sunset" },
	{ "@MD_MENU_MAIN_DM_T_LHN",				"@MD_MENU_MAIN_DM_T_LHN_DESC",			"duel_lars_homestead_night",	"levelshots/bg_lars_homestead_night" },
	{ "@MD_MENU_MAIN_DM_T_LHO",				"@MD_MENU_MAIN_DM_T_LHO_DESC",			"duel_luke",					"levelshots/bg_luke" },
	{ "@MD_MENU_MAIN_DM_T_O",				"@MD_MENU_MAIN_DM_T_O_DESC",			"duel_tatooine_outpost",		"levelshots/bg_tatooine_outpost" },
	{ "@MD_MENU_MAIN_DM_T_RBR",				"@MD_MENU_MAIN_DM_T_RBR_DESC",			"duel_tantiveiv",				"levelshots/bg_tantiveiv" },
	{ "@MD_MENU_MAIN_DM_TE_MC",				"@MD_MENU_MAIN_DM_TE_MC_DESC",			"duel_executor",				"levelshots/bg_executor" },
	{ "@MD_MENU_MAIN_DM_DS_SS",				"@MD_MENU_MAIN_DM_DS_SS_DESC",			"duel_deathstar",				"levelshots/bg_deathstar" },
	{ "@MD_MENU_MAIN_DM_Y_TGT",				"@MD_MENU_MAIN_DM_Y_TGT_DESC",			"duel_yavin",					"levelshots/bg_yavin" },
	{ "@MD_MENU_MAIN_DM_Y_CH",				"@MD_MENU_MAIN_DM_Y_CH_DESC",			"duel_yavin_jk2",				"levelshots/bg_yavin_jk2" },

	// Episode 5
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_5",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_H_EB",				"@MD_MENU_MAIN_DM_H_EB_DESC",			"duel_hoth",					"levelshots/bg_hoth" },
	{ "@MD_MENU_MAIN_DM_B_CCCFD",			"@MD_MENU_MAIN_DM_B_CCCFD_DESC",		"duel_cloudcity",				"levelshots/bg_cloudcity" },
	{ "@MD_MENU_MAIN_DM_B_CCCD",			"@MD_MENU_MAIN_DM_B_CCCD_DESC",			"duel_cloudy",					"levelshots/bg_cloudy" },
	{ "@MD_MENU_MAIN_DM_B_CFC",				"@MD_MENU_MAIN_DM_B_CFC_DESC",			"duel_carbon",					"levelshots/bg_carbon" },

	// Episode 6
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_6",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_T_JPD",				"@MD_MENU_MAIN_DM_T_JPD_DESC",			"duel_jabba",					"levelshots/bg_jabba" },
	{ "@MD_MENU_MAIN_DM_T_JPN",				"@MD_MENU_MAIN_DM_T_JPN_DESC",			"duel_jabba_night",				"levelshots/bg_jabba_night" },
	{ "@MD_MENU_MAIN_DM_T_GPOC",			"@MD_MENU_MAIN_DM_T_GPOC_DESC",			"duel_sarlacc",					"levelshots/bg_sarlacc" },
	{ "@MD_MENU_MAIN_DM_DS_ETR",			"@MD_MENU_MAIN_DM_DS_ETR_DESC",			"duel_emperor",					"levelshots/bg_emperor" },

	// Episode 7
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_7",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_J_T",				"@MD_MENU_MAIN_DM_J_T_DESC",			"duel_jakku",					"levelshots/bg_jakku" },
	{ "@MD_MENU_MAIN_DM_E_BF",				"@MD_MENU_MAIN_DM_E_BF_DESC",			"duel_eravana",					"levelshots/bg_eravana" },
	{ "@MD_MENU_MAIN_DM_SB_C",				"@MD_MENU_MAIN_DM_SB_C_DESC",			"duel_star_base",				"levelshots/bg_star_base" },
	{ "@MD_MENU_MAIN_DM_SB_F",				"@MD_MENU_MAIN_DM_SB_F_DESC",			"duel_star_basef",				"levelshots/bg_star_basef" },

	// Episode 8
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_8",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_TS_STR",			"@MD_MENU_MAIN_DM_TS_STR_DESC",			"duel_supremacy",				"levelshots/bg_supremacy" },
	{ "@MD_MENU_MAIN_DM_C_RO",				"@MD_MENU_MAIN_DM_C_RO_DESC",			"duel_crait",					"levelshots/bg_crait" },

	// Episode 9
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EPISODE_9",			"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_E_SC",				"@MD_MENU_MAIN_DM_E_SC_DESC",			"duel_exegol",					"levelshots/bg_exegol" },

	// KOTOR
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_KOTOR",				"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_DA_EN",				"@MD_MENU_MAIN_DM_DA_EN_DESC",			"duel_dantooine_enclave",		"levelshots/bg_dantooine_enclave" },
	{ "@MD_MENU_MAIN_DM_K_SA",				"@MD_MENU_MAIN_DM_K_SA_DESC",			"duel_korriban_sith_academy",	"levelshots/bg_korriban_sith_academy" },
	{ "@MD_MENU_MAIN_DM_L_B",				"@MD_MENU_MAIN_DM_L_B_DESC",			"duel_leviathan_bridge",		"levelshots/bg_leviathan_bridge" },
	{ "@MD_MENU_MAIN_DM_M_TA",				"@MD_MENU_MAIN_DM_M_TA_DESC",			"duel_malachor_trayus_academy",	"levelshots/bg_malachor_trayus_academy" },
	{ "@MD_MENU_MAIN_DM_M_TC",				"@MD_MENU_MAIN_DM_M_TC_DESC",			"duel_malachor_trayus_core",	"levelshots/bg_malachor_trayus_core" },
	{ "@MD_MENU_MAIN_DM_I_OP",				"@MD_MENU_MAIN_DM_I_OP_DESC",			"duel_onderon_palace",			"levelshots/bg_onderon_palace" },
	{ "@MD_MENU_MAIN_DM_P_OD",				"@MD_MENU_MAIN_DM_P_OD_DESC",			"duel_peragus_observation_deck","levelshots/bg_peragus_observation_deck" },
	{ "@MD_MENU_MAIN_DM_R_OD",				"@MD_MENU_MAIN_DM_R_OD_DESC",			"duel_ravager",					"levelshots/bg_ravager" },
	{ "@MD_MENU_MAIN_DM_SF_OD",				"@MD_MENU_MAIN_DM_SF_OD_DESC",			"duel_starforge",				"levelshots/bg_starforge" },
	{ "@MD_MENU_MAIN_DM_T_H",				"@MD_MENU_MAIN_DM_T_H_DESC",			"duel_taris_horizons",			"levelshots/bg_taris_horizons" },
	{ "@MD_MENU_MAIN_DM_T_CS",				"@MD_MENU_MAIN_DM_T_CS_DESC",			"duel_telos_citadel_station",	"levelshots/bg_telos_citadel_station" },
	{ "@MD_MENU_MAIN_DM_T_PA",				"@MD_MENU_MAIN_DM_T_PA_DESC",			"duel_telos_polar_academy",		"levelshots/bg_telos_polar_academy" },

	// Extra
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_EXTRA",				"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_C_CA",				"@MD_MENU_MAIN_DM_C_CA_DESC",			"duel_calodan",					"levelshots/bg_calodan" },
	{ "@MD_MENU_MAIN_DM_K_F",				"@MD_MENU_MAIN_DM_K_F_DESC",			"duel_khofar",					"levelshots/bg_khofar" },
	{ "@MD_MENU_MAIN_DM_M_DVSH",			"@MD_MENU_MAIN_DM_M_DVSH_DESC",			"duel_vader_sanctuary",			"levelshots/bg_vader_sanctuary" },
	{ "@MD_MENU_MAIN_DM_V_B",				"@MD_MENU_MAIN_DM_V_B_DESC",			"duel_vj_bastcastle",			"levelshots/bg_vj_bastcastle" },
	{ "@MD_MENU_MAIN_DM_YV_DA",				"@MD_MENU_MAIN_DM_YV_DA_DESC",			"duel_vong",					"levelshots/bg_vong" },

	// Dark Force 2
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_DARK_FORCES_2",		"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_DF2_SC",			"@MD_MENU_MAIN_DM_DF2_SC_DESC",			"duel_sithcatacombs",			"levelshots/bg_sithcatacombs" },
	{ "@MD_MENU_MAIN_DM_DF2_TV",			"@MD_MENU_MAIN_DM_DF2_TV_DESC",			"duel_vengeance",				"levelshots/bg_vengeance" },
	{ "@MD_MENU_MAIN_DM_DF2_DP",			"@MD_MENU_MAIN_DM_DF2_DP_DESC",			"duel_dark_palace",				"levelshots/bg_dark_palace" },
	{ "@MD_MENU_MAIN_DM_DF2_SS",			"@MD_MENU_MAIN_DM_DF2_SS_DESC",			"duel_sulon_star",				"levelshots/bg_sulon_star" },
	{ "@MD_MENU_MAIN_DM_DF2_JB",			"@MD_MENU_MAIN_DM_DF2_JB_DESC",			"duel_jedi_battleground",		"levelshots/bg_jedi_battleground" },
	{ "@MD_MENU_MAIN_DM_DF2_R",				"@MD_MENU_MAIN_DM_DF2_R_DESC",			"duel_tower",					"levelshots/bg_tower" },
	{ "@MD_MENU_MAIN_DM_R_VOTJ",			"@MD_MENU_MAIN_DM_R_VOTJ_DESC",			"duel_votj",					"levelshots/bg_votj" },

	// Jedi Outcast
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_JEDI_OUTCAST",		"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_JKO_D_BA",			"@MD_MENU_MAIN_DM_JKO_D_BA_DESC",		"duel_bay",						"levelshots/bg_duel_bay" },
	{ "@MD_MENU_MAIN_DM_JKO_D_BE",			"@MD_MENU_MAIN_DM_JKO_D_BE_DESC",		"duel_bespin",					"levelshots/bg_duel_bespin" },
	{ "@MD_MENU_MAIN_DM_JKO_D_HA",			"@MD_MENU_MAIN_DM_JKO_D_HA_DESC",		"duel_hangar",					"levelshots/bg_duel_hangar" },
	{ "@MD_MENU_MAIN_DM_JKO_D_PI",			"@MD_MENU_MAIN_DM_JKO_D_PI_DESC",		"duel_pit",						"levelshots/bg_duel_pit" },
	{ "@MD_MENU_MAIN_DM_JKO_F_BE",			"@MD_MENU_MAIN_DM_JKO_F_BE_DESC",		"ffa_bespin",					"levelshots/bg_ffa_bespin" },
	{ "@MD_MENU_MAIN_DM_JKO_F_DE",			"@MD_MENU_MAIN_DM_JKO_F_DE_DESC",		"ffa_deathstar",				"levelshots/bg_ffa_deathstar" },
	{ "@MD_MENU_MAIN_DM_JKO_F_IM",			"@MD_MENU_MAIN_DM_JKO_F_IM_DESC",		"ffa_imperial",					"levelshots/bg_ffa_imperial" },
	{ "@MD_MENU_MAIN_DM_JKO_F_NH",			"@MD_MENU_MAIN_DM_JKO_F_NH_DESC",		"ffa_ns_hideout",				"levelshots/bg_ffa_ns_hideout" },
	{ "@MD_MENU_MAIN_DM_JKO_F_NS",			"@MD_MENU_MAIN_DM_JKO_F_NS_DESC",		"ffa_ns_streets",				"levelshots/bg_ffa_ns_streets" },
	{ "@MD_MENU_MAIN_DM_JKO_F_RA",			"@MD_MENU_MAIN_DM_JKO_F_RA_DESC",		"ffa_raven",					"levelshots/bg_ffa_raven" },
	{ "@MD_MENU_MAIN_DM_JKO_F_YA",			"@MD_MENU_MAIN_DM_JKO_F_YA_DESC",		"ffa_yavin",					"levelshots/bg_ffa_yavin" },
	{ "@MD_MENU_MAIN_DM_JKO_C_IM",			"@MD_MENU_MAIN_DM_JKO_C_IM_DESC",		"ctf_imperial",					"levelshots/bg_ctf_imperial" },
	{ "@MD_MENU_MAIN_DM_JKO_C_YA",			"@MD_MENU_MAIN_DM_JKO_C_YA_DESC",		"ctf_yavin",					"levelshots/bg_ctf_yavin" },

	// Jedi Academy
	{ "",									"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_JEDI_ACADEMY",		"",										"",								"" },
	{ "@MD_MENU_MAIN_DM_K_TOR",				"@MD_MENU_MAIN_DM_K_TOR_DESC",			"duel_kor",						"levelshots/bg_kor" },
	{ "@MD_MENU_MAIN_DM_D1_BC",				"@MD_MENU_MAIN_DM_D1_BC_DESC",			"mp/duel1",						"levelshots/mp/duel1" },
	{ "@MD_MENU_MAIN_DM_D3_IS",				"@MD_MENU_MAIN_DM_D3_IS_DESC",			"mp/duel3",						"levelshots/mp/duel3" },
	{ "@MD_MENU_MAIN_DM_D4_ICR",			"@MD_MENU_MAIN_DM_D4_ICR_DESC",			"mp/duel4",						"levelshots/mp/duel4" },
	{ "@MD_MENU_MAIN_DM_D5_TL",				"@MD_MENU_MAIN_DM_D5_TL_DESC",			"mp/duel5",						"levelshots/mp/duel5" },
	{ "@MD_MENU_MAIN_DM_D6_YTG",			"@MD_MENU_MAIN_DM_D6_YTG_DESC",			"mp/duel6",						"levelshots/mp/duel6" },
	{ "@MD_MENU_MAIN_DM_D7_RP",				"@MD_MENU_MAIN_DM_D7_RP_DESC",			"mp/duel7",						"levelshots/mp/duel7" },
	{ "@MD_MENU_MAIN_DM_D8_AC",				"@MD_MENU_MAIN_DM_D8_AC_DESC",			"mp/duel8",						"levelshots/mp/duel8" },
	{ "@MD_MENU_MAIN_DM_D10_VFP",			"@MD_MENU_MAIN_DM_D10_VFP_DESC",		"mp/duel10",					"levelshots/mp/duel10" },
	{ "@MD_MENU_MAIN_DM_CTF1_IDZ",			"@MD_MENU_MAIN_DM_CTF1_IDZ_DESC",		"mp/ctf1",						"levelshots/mp/ctf1" },
	{ "@MD_MENU_MAIN_DM_CF2_HW",			"@MD_MENU_MAIN_DM_CF2_HW_DESC",			"mp/ctf2",						"levelshots/mp/ctf2" },
	{ "@MD_MENU_MAIN_DM_CF3_YH",			"@MD_MENU_MAIN_DM_CF3_YH_DESC",			"mp/ctf3",						"levelshots/mp/ctf3" },
	{ "@MD_MENU_MAIN_DM_CF4_CS",			"@MD_MENU_MAIN_DM_CF4_CS_DESC",			"mp/ctf4",						"levelshots/mp/ctf4" },
	{ "@MD_MENU_MAIN_DM_CF5_F",				"@MD_MENU_MAIN_DM_CF5_F_DESC",			"mp/ctf5",						"levelshots/mp/ctf5" },
	{ "@MD_MENU_MAIN_DM_FFA1_VS",			"@MD_MENU_MAIN_DM_FFA1_VS_DESC",		"mp/ffa1",						"levelshots/mp/ffa1" },
	{ "@MD_MENU_MAIN_DM_FFA2_K",			"@MD_MENU_MAIN_DM_FFA2_K_DESC",			"mp/ffa2",						"levelshots/mp/ffa2" },
	{ "@MD_MENU_MAIN_DM_FFA3_T",			"@MD_MENU_MAIN_DM_FFA3_T_DESC",			"mp/ffa3",						"levelshots/mp/ffa3" },
	{ "@MD_MENU_MAIN_DM_FFA4_RS",			"@MD_MENU_MAIN_DM_FFA4_RS_DESC",		"mp/ffa4",						"levelshots/mp/ffa4" },
	{ "@MD_MENU_MAIN_DM_FFA5_T",			"@MD_MENU_MAIN_DM_FFA5_T_DESC",			"mp/ffa5",						"levelshots/mp/ffa5" },
	{ "@MD_MENU_MAIN_DM_SIEGE_DR",			"@MD_MENU_MAIN_DM_SIEGE_DR_DESC",		"mp/siege_desert",				"levelshots/mp/siege_desert" },
	{ "@MD_MENU_MAIN_DM_SIEGE_K",			"@MD_MENU_MAIN_DM_SIEGE_K_DESC",		"mp/siege_korriban",			"levelshots/mp/siege_korriban" },

	{ "",									"",										"",								"" },
};
constexpr int NO_OF_DUEL_MAPS = sizeof(duelMaps) / sizeof(duelMaps[0]);

static int saberHiltIndex = 1;

typedef struct {
	const char* singleSaberHiltName;
	const char* singleSaberHilt;
} singleSaberHilts_t;

static constexpr singleSaberHilts_t singleSaberHilts[] = {
	// singleSaberHiltName					// singleSaberHilt
	{ "@MENUS_SINGLE_HILT1",				"single_1" },
	{ "@MENUS_SINGLE_HILT2",				"single_2" },
	{ "@MENUS_SINGLE_HILT3",				"single_3" },
	{ "@MENUS_SINGLE_HILT4",				"single_4" },
	{ "@MENUS_SINGLE_HILT5",				"single_5" },
	{ "@MENUS_SINGLE_HILT6",				"single_6" },
	{ "@MENUS_SINGLE_HILT7",				"single_7" },
	{ "@MENUS_SINGLE_HILT8",				"single_8" },
	{ "@MENUS_SINGLE_HILT9",				"single_9" },
	{ "@MD_MENU_SABER_AAYLA",				"aayla" },
	{ "@MD_MENU_SABER_AHSOKA",				"ahsoka" },
	{ "@MD_MENU_SABER_AHSOKA_SHORT",		"ahsoka_short" },
	{ "@MD_MENU_SABER_AHSOKA_REBELS",		"ahsoka_reb1" },
	{ "@MD_MENU_SABER_AHSOKA_REBELS_SHORT", "ahsoka_reb2" },
	{ "@MD_MENU_SABER_ANAKIN_EP2",			"anakin_ep2" },
	{ "@MD_MENU_SABER_ANAKIN_EP3",			"anakin_ep3" },
	{ "@MD_MENU_SABER_VENTRESS_CW",			"ventress_cw" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",		"ventress_tcw" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",		"ventress2_tcw" },
	{ "@MD_MENU_SABER_ASHARAD",				"asharad" },
	{ "@MD_MENU_SABER_ASHARAD_ALT",			"asharad2" },
	{ "@MD_MENU_SABER_BARRISS",				"barriss" },
	{ "@MD_MENU_SABER_BASTILA",				"bastila_single" },
	{ "@MD_MENU_SABER_BOC",					"boc" },
	{ "@MD_MENU_SABER_CAL_KESTIS",			"cal" },
	{ "@MD_MENU_SABER_CAL_KESTIS",			"cal_js" },
	{ "@MD_MENU_SABER_CAL_KESTIS",			"cal_cg_js" },
	{ "@MD_MENU_SABER_COLEMAN",				"coleman" },
	{ "@MD_MENU_SABER_COUNT_DOOKU",			"dooku2" },
	{ "@MD_MENU_SABER_COUNT_DOOKU_TFU",		"dooku_tfu" },
	{ "@MD_MENU_SABER_DAGAN",				"dagan" },
	{ "@MD_MENU_SABER_DARKSABER_TCW",		"darksaber_tcw" },
	{ "@MD_MENU_SABER_DARKSABER_REBELS",	"darksaber_reb" },
	{ "@MD_MENU_SABER_DARKSABER_TM",		"darksaber_tm" },
	{ "@MD_MENU_SABER_D_DESOLOUS",			"desolous" },
	{ "@MD_MENU_SABER_D_MAUL",				"single_maul" },
	{ "@MD_MENU_SABER_BANE",				"bane" },
	{ "@MD_MENU_SABER_MALGUS",				"malgus" },
	{ "@MD_MENU_SABER_MALAK",				"malak" },
	{ "@MD_MENU_SABER_NIHILUS",				"nihilus" },
	{ "@MD_MENU_SABER_D_SIDIOUS",			"sidious" },
	{ "@MD_MENU_SABER_D_SIDIOUS_ALT",		"sidious2" },
	{ "@MD_MENU_SABER_D_VADER_EP3",			"vader_ro" },
	{ "@MD_MENU_SABER_D_VADER_EP4",			"vader_ep4" },
	{ "@MD_MENU_SABER_D_VADER_EP5",			"vader" },
	{ "@MD_MENU_SABER_D_VADER_EP6",			"vader_ep6" },
	{ "@MD_MENU_SABER_D_VADER_CONCEPT",		"mqvader" },
	{ "@MD_MENU_SABER_DEPA",				"depa" },
	{ "@MD_MENU_SABER_ELECTRO_BATON",		"electro_baton" },
	{ "@MD_MENU_SABER_EVEN",				"even_piell" },
	{ "@MD_MENU_SABER_EZRA",				"ezra" },
	{ "@MD_MENU_SABER_EZRA_S3",				"ezra2" },
	{ "@MD_MENU_SABER_FORCE_PIKE",			"forcepike" },
	{ "@MD_MENU_SABER_GAMMOREAN_BATTLE_AXE", "gammobaxe" },
	{ "@MD_MENU_SABER_GALEN_MAREK",			"galenmarek" },
	{ "@MD_MENU_SABER_GALEN_MAREK_ALT",		"galenmarek_alt" },
	{ "@MD_MENU_SABER_GALEN_MAREK_CJR",		"galenmarek_cjr" },
	{ "@MD_MENU_SABER_GORC",				"gorc" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR",		"inquisitor_single" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR_OWK", "inquisitor_owk_single" },
	{ "@MD_MENU_SABER_FIFTHBROTHER",		"inquisitor2_single" },
	{ "@MD_MENU_SABER_SEVENTHSISTER",		"inquisitor3_single" },
	{ "@MD_MENU_SABER_INDARA",				"indara" },
	{ "@MD_MENU_SABER_JEREC",				"jerec" },
	{ "@MD_MENU_SABER_JOLEE",				"jolee" },
	{ "@MD_MENU_SABER_KANAN",				"kanan" },
	{ "@MD_MENU_SABER_KELNACCA",			"kelnacca" },
	{ "@MD_MENU_SABER_KYLE",				"kyle" },
	{ "@MD_MENU_SABER_KI_ADI",				"mundi" },
	{ "@MD_MENU_SABER_KYLO",				"kylo_ren" },
	{ "@MD_MENU_SABER_LEIA_EP9",			"leia_ep9" },
	{ "@MD_MENU_SABER_LUKE_EP4",			"luke_ep4" },
	{ "@MD_MENU_SABER_LUKE_EP5",			"luke_ep5" },
	{ "@MD_MENU_SABER_LUKE_EP6",			"luke_ep6" },
	{ "@MD_MENU_SABER_LUKE_CONCEPT",		"mqstarkiller" },
	{ "@MD_MENU_SABER_LUMINARA",			"luminara" },
	{ "@MD_MENU_SABER_MACE_EP1",			"windu_ep1" },
	{ "@MD_MENU_SABER_MACE",				"windu" },
	{ "@MD_MENU_SABER_MARA",				"mara" },
	{ "@MD_MENU_SABER_MARA_MOTS",			"mara_mots" },
	{ "@MD_MENU_SABER_MAW",					"maw" },
	{ "@MD_MENU_SABER_MILITIA_STUN_BATON",	"militia_baton" },
	{ "@MD_MENU_SABER_OBI_EP1",				"obiwan_ep1" },
	{ "@MD_MENU_SABER_OBI_EP3",				"obiwan_ep3" },
	{ "@MD_MENU_SABER_OBI_OWK",				"obiwan_owk" },
	{ "@MD_MENU_SABER_OBI_EP4",				"obiwan_ep4" },
	{ "@MD_MENU_SABER_OPPO",				"oppo" },
	{ "@MD_MENU_SABER_PIC",					"pic" },
	{ "@MD_MENU_SABER_PLO",					"plo_koon" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_DAGGER", "purge_dagger" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_HAMMER", "purge_hammer" },
	{ "@MD_MENU_SABER_QIMIR",				"qimir" },
	{ "@MD_MENU_SABER_QUI",					"quigon" },
	{ "@MD_MENU_SABER_QUINLAN",				"quinlan" },
	{ "@MD_MENU_SABER_RAHN",				"rahn" },
	{ "@MD_MENU_SABER_KOTA",				"kota" },
	{ "@MD_MENU_SABER_REY_EP7",				"rey_ep7" },
	{ "@MD_MENU_SABER_REY_EP8",				"rey_ep8" },
	{ "@MD_MENU_SABER_REY_EP9",				"rey_ep9" },
	{ "@MD_MENU_SABER_REY2_EP9",			"rey2_ep9" },
	{ "@MD_MENU_SABER_REY_DARKFOLD_EP9",	"rey_darkfold_ep9" },
	{ "@MD_MENU_SABER_REVAN",				"revan" },
	{ "@MD_MENU_SABER_RIG_NEMA",			"rig" },
	{ "@MD_MENU_SABER_SAESSEE",				"saesee" },
	{ "@MD_MENU_SABER_SARISS",				"sariss" },
	{ "@MD_MENU_SABER_SHAAK",				"shaak" },
	{ "@MD_MENU_SABER_SOL",					"sol" },
	{ "@MD_MENU_SABER_STALKER",				"sith_stalker" },
	{ "@MD_MENU_SABER_STALKER2",			"sith_stalker2" },
	{ "@MD_MENU_SABER_STARKILLER",			"starkiller" },
	{ "@MD_MENU_SABER_STUN_BATON",			"stunbaton" },
	{ "@MD_MENU_SABER_TARON",				"malicos" },
	{ "@MD_MENU_SABER_TAVION",				"tavion" },
	{ "@MD_MENU_SABER_VERNESTRA",			"vernestra" },
	{ "@MD_MENU_SABER_VIBROSWORD",			"droid_vibrosword" },
	{ "@MD_MENU_SABER_YARAEL",				"yarael" },
	{ "@MD_MENU_SABER_YODA",				"yoda" },
	{ "@MD_MENU_SABER_YUN",					"yun" },

	{ "",									"" },
};
constexpr int NO_OF_SINGLE_SABER_HILTS = sizeof(singleSaberHilts) / sizeof(singleSaberHilts[0]);

typedef struct {
	const char* staffSaberHiltName;
	const char* staffSaberHilt;
} staffSaberHilts_t;

static constexpr staffSaberHilts_t staffSaberHilts[] = {
	// staffSaberHiltName					// staffSaberHilt
	{ "@MENUS_STAFF_HILT1",					"dual_1" },
	{ "@MENUS_STAFF_HILT2",					"dual_2" },
	{ "@MENUS_STAFF_HILT3",					"dual_3" },
	{ "@MENUS_STAFF_HILT4",					"dual_4" },
	{ "@MENUS_STAFF_HILT5",					"dual_5" },
	{ "@MD_MENU_SABER_VENTRESS_CW",			"ventress_cw_dual" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",		"ventress_tcw_dual" },
	{ "@MD_MENU_SABER_BASTILA",				"bastila_staff" },
	{ "@MD_MENU_SABER_CAL_KESTIS",			"cal_staff" },
	{ "@MD_MENU_SABER_CAL_KESTIS",			"cal_staff_js" },
	{ "@MD_MENU_SABER_DAGAN_STAFF",			"dagan_staff" },
	{ "@MD_MENU_SABER_D_MAUL_STAFF",		"dual_maul" },
	{ "@MD_MENU_SABER_D_MAUL_TCW",			"maul_tcw" },
	{ "@MD_MENU_SABER_D_MAUL_REBELS",		"maul_rebels" },
	{ "@MD_MENU_SABER_ELECTROSTAFF",		"electrostaff" },
	{ "@MD_MENU_SABER_GUNGAN_BATTLE_STAFF",	"gungan_battle_staff" },
	{ "@MD_MENU_SABER_D_PHOBOS",			"phobos" },
	{ "@MD_MENU_SABER_PHASMA_QUICKSILVER_BATON", "phasma_baton" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_STAFF", "purge_staff" },
	{ "@MD_MENU_SABER_MAGNAGUARD_STAFF",	"magnaguard_staff" },
	{ "@MD_MENU_SABER_MAGNAGUARD_STAFF_YELLOW",	"magnaguard_staff2" },
	{ "@MD_MENU_SABER_REY_DARKSTAFF_EP9",	"rey_darkstaff_ep9" },
	{ "@MD_MENU_SABER_REY_QUARTERSTAFF",	"rey_qs" },
	{ "@MD_MENU_SABER_SAVAGE",				"dual_opress" },
	{ "@MD_MENU_SABER_JT_GUARD",			"temple_guard" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR",		"inquisitor" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR_OWK", "inquisitor_owk" },
	{ "@MD_MENU_SABER_SECONDSISTER",		"inquisitor6" },
	{ "@MD_MENU_SABER_THIRDSISTER",			"inquisitor7" },
	{ "@MD_MENU_SABER_FIFTHBROTHER",		"inquisitor2" },
	{ "@MD_MENU_SABER_SEVENTHSISTER",		"inquisitor3" },
	{ "@MD_MENU_SABER_EIGHTHBROTHER",		"inquisitor4" },

	{ "",									"" },
};
constexpr int NO_OF_STAFF_SABER_HILTS = sizeof(staffSaberHilts) / sizeof(staffSaberHilts[0]);
#else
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

/*
=======================================================================

USER INTERFACE MAIN

=======================================================================
*/

// use this to get a demo build without an explicit demo build, i.e. to get the demo ui files to build

#include <stdlib.h>

#include "ghoul2/G2.h"
#include "ui/ui_local.h"
#include "ui/ui_pazaak.h"
#include "qcommon/qfiles.h"
#include "qcommon/game_version.h"
#include "ui/ui_force.h"
#include "cgame/animtable.h" //we want this to be compiled into the module because we access it in the shared module.
#include "game/bg_saga.h"
#include "ui/ui_shared.h"
#include "ui/ui_settings.h"
#include <string.h>
#include <qcommon/q_shared.h>
#include <game/bg_weapons.h>
#include "ui/ui_public.h"
#include "client/keycodes.h"
#include <qcommon/q_color.h>
#include <qcommon/q_string.h>
#include <assert.h>
#include <game/bg_public.h>
#include <qcommon/q_platform.h>
#include <game/anims.h>
#include <math.h>
#include <qcommon/q_math.h>
#include "ui/menudef.h"
#include <search.h>
#include "ui/ui_mdchars.h"
#include "ui/md_previewstance.h"
#include "game/bg_classmodel.h" // SJE->MD parity (2026-10-13): BG_ModelBlocked, BG_ClassModelBotclass (the server's class table)
#endif

extern qboolean ItemParse_model_g2anim_go(itemDef_t* item, const char* animName);
#ifdef SP_GAME
extern qboolean ItemParse_asset_model_go(itemDef_t* item, const char* name);
#else
extern void UI_SaberAttachToChar(itemDef_t* item);

/*
==================
MovieDuels character menu ("ingamecharacter")

Ported from the SP character menu (code/ui/ui_main.cpp, NEW_FEEDER): faction tabs, portrait grid, variants,
description and a 3D preview with the character's own sabers. It looks like SP, but works like the old MP
character menus: SELECT CHARACTER ("md_player") sets the player model (the class system picks the class from
the model name) and the menu then opens the saber menu.
==================
*/
static int uiEra = 0;
static int uiModelIndex = 0;   // table row of the selected character (the main row, not a variant)
static int uiVariantIndex = 0; // table row of the selected variant (the character itself or one of its variants)
static qboolean mdCharMenuOpened = qfalse; // SP: firstTimeLoad
static int mdAnimSelected = -1; // the variant whose select animation is playing on the preview

// The menu's table: the characters of charMDAll that MP can play (MD_BG_FilterCharacters).
static charMD_t charMD[NO_OF_MD_MODELS_ALL];
static int mdNumModels = 0;
#define NO_OF_MD_MODELS mdNumModels

// SJE->MD parity (2026-10-13): the menu offers what the server lets a player play, with the server's rules (as SJE MP's
// ui_sjechars.c): not a blocked model (BG_ModelBlocked), a model.glm, and either a glm that stays on a humanoid set
// (BG_ModelUsesHumanoidGLA: the master or a dedicated _humanoid_* set, or the master fallback) or an own skeleton
// (BG_ModelSkeletonFlags) that the class the server gives the model may use (BG_ClassModelBotclass, BG_ClassSkeletonOk).
// So the creatures and droids the server accepts (r2d2, gonk, rancor, howler, minemonster, protocol, saber droid,
// assassin droid, hazard trooper...) can be picked too. (Was: the GLA has 53 bones, or a _humanoid_* folder with an
// animation.cfg.) model: a userinfo model string ("folder", "folder/skin" or "folder/head|torso|lower").
static qboolean MD_CharModelSupported(const char* model)
{
	char folder[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;

	if (!model[0])
	{
		return qtrue;
	}

	Q_strncpyz(folder, model, sizeof folder);
	{
		char* slash = strchr(folder, '/');
		if (slash)
		{
			*slash = 0;
		}
	}

	// the Wampa is a bot only, not a player choice (DH 2026-10-13)
	if (!Q_stricmp(folder, "wampa"))
	{
		return qfalse;
	}

	if (BG_ModelBlocked(model))
	{
		return qfalse;
	}

	const int len = trap->FS_Open(va("models/players/%s/model.glm", folder), &f, FS_READ);
	if (f)
	{
		trap->FS_Close(f);
	}
	if (len <= 0)
	{
		return qfalse;
	}

	const int skelFlags = BG_ModelSkeletonFlags(model);
	if (!skelFlags)
	{
		return BG_ModelUsesHumanoidGLA(model);
	}
	return BG_ClassSkeletonOk(BG_ClassModelBotclass(model), skelFlags);
}

static void MD_PlayerModelForCharacter(const charMD_t* c, char* model, size_t modelSize);

// charMD = the playable rows of charMDAll. When a character's main row goes, its first playable variant
// takes its place.
static void MD_BG_FilterCharacters(void)
{
	qboolean mainDropped = qfalse;

	mdNumModels = 0;
	for (int i = 0; i < NO_OF_MD_MODELS_ALL; i++)
	{
		const charMD_t* c = &charMDAll[i];

		char modelString[MAX_QPATH] = { 0 };

		MD_PlayerModelForCharacter(c, modelString, sizeof modelString); // SJE->MD parity (2026-10-13): the class depends on the skin
		if (c->era != TOTAL_ERAS && !MD_CharModelSupported(modelString))
		{
			if (!c->isSubDiv)
			{
				mainDropped = qtrue;
			}
			continue;
		}
		charMD[mdNumModels] = *c;
		if (!c->isSubDiv)
		{
			mainDropped = qfalse;
		}
		else if (mainDropped)
		{
			charMD[mdNumModels].isSubDiv = qfalse;
			mainDropped = qfalse;
		}
		mdNumModels++;
	}
}
static qhandle_t mdHeadIcons[NO_OF_MD_MODELS_ALL];
static int eraIndex[TOTAL_ERAS + 1];

extern qhandle_t mdBorder;
extern qhandle_t mdBorderSel;
extern qhandle_t mdBackground;
extern char uiMDPreviewSaber[2][MAX_QPATH];
extern char uiMDPreviewColor[2][MAX_QPATH];
extern void UI_MDSaberAttachToChar(itemDef_t* item);
#endif
extern qboolean ItemParse_model_g2skin_go(itemDef_t* item, const char* skinName);

#ifdef SP_GAME
extern qboolean UI_SaberModelForSaber(const char* saber_name, char* saber_model);
extern qboolean UI_SaberSkinForSaber(const char* saber_name, char* saber_skin);
extern void UI_SaberAttachToChar(itemDef_t* item);
extern void FS_Restart();

extern qboolean PC_Script_Parse(const char** out);

constexpr auto LISTBUFSIZE = 10240;

static struct
{
	char listBuf[LISTBUFSIZE]; //	The list of file names read in

	// For scrolling through file names
	int currentLine; //	Index to currentSaveFileComments[] currently highlighted
	int saveFileCnt; //	Number of save files read in

	int awaitingSave; //	Flag to see if user wants to overwrite a game.

	char* savegameMap;
	int savegameFromFlag;
} s_savegame;

constexpr auto MAX_SAVELOADFILES = 100;
constexpr auto MAX_SAVELOADNAME = 32;

using savedata_t = struct
{
	char* currentSaveFileName; // file name of savegame
	char currentSaveFileComments[iSG_COMMENT_SIZE]; // file comment
	char currentSaveFileDateTimeString[iSG_COMMENT_SIZE]; // file time and date
	time_t currentSaveFileDateTime;
	char currentSaveFileMap[MAX_TOKEN_CHARS]; // map save game is from
};

static savedata_t s_savedata[MAX_SAVELOADFILES];
void UI_SetActiveMenu(const char* menuname, const char* menuID);
void ReadSaveDirectory();
void Item_RunScript(itemDef_t* item, const char* s);
qboolean Item_SetFocus(itemDef_t* item, float x, float y);

qboolean Asset_Parse(char** buffer);
menuDef_t* Menus_FindByName(const char* p);
int Text_Height(const char* text, float scale, int iFontIndex);
int Text_Width(const char* text, float scale, int iFontIndex);
void _UI_DrawTopBottom(float x, float y, float w, float h, float size);
void _UI_DrawSides(float x, float y, float w, float h, float size);
void UI_CheckVid1Data(const char* menuTo, const char* warningMenuName);
void UI_GetVideoSetup();
void UI_UpdateVideoSetup();
static void UI_UpdateCharacterCvars();
static void UI_GetCharacterCvars();
static void UI_UpdateSaberCvars();
static void UI_GetSaberCvars();
static void UI_ResetSaberCvars();
static void UI_InitAllocForcePowers(const char* forceName);
static void UI_AffectForcePowerLevel(const char* forceName);
static void UI_ShowForceLevelDesc(const char* forceName);
static void UI_ResetForceLevels();
static void UI_ClearWeapons();
static void UI_clearsabers();
static void UI_GiveAmmo(int ammoIndex, int ammoAmount, const char* soundfile);
static void UI_GiveWeapon(int weaponIndex);
static void UI_EquipWeapon(int weaponIndex);
static void UI_LoadMissionSelectMenu(const char* cvarName);
static void UI_AddWeaponSelection(int weaponIndex, int ammoIndex, int ammoAmount, const char* iconItemName,
	const char* litIconItemName, const char* hexBackground, const char* soundfile);
static void UI_AddPistolSelection(int weaponIndex, int ammoIndex, int ammoAmount, const char* iconItemName,
	const char* litIconItemName, const char* hexBackground, const char* soundfile);
static void UI_AddThrowWeaponSelection(int weaponIndex, int ammoIndex, int ammoAmount, const char* iconItemName,
	const char* litIconItemName, const char* hexBackground, const char* soundfile);
static void UI_RemoveWeaponSelection(int weapon_selection_index);
static void UI_Removepistolselection();
static void UI_RemoveThrowWeaponSelection();
static void UI_HighLightWeaponSelection(int selectionslot);
static void UI_Highlightpistolselection();
static void UI_NormalWeaponSelection(int selectionslot);
static void UI_Normalpistolselection();
static void UI_NormalThrowSelection();
static void UI_HighLightThrowSelection();
static void UI_ClearInventory();
static void UI_GiveInventory(int itemIndex, int amount);
static void UI_ForcePowerWeaponsButton(qboolean activeFlag);
static void UI_ViewWeaponWheel();
static void UI_ViewForceWheel();
static void UI_UpdateCharacterSkin();
#ifdef NEW_FEEDER_V7
static void UI_UpdateCharacter(qboolean changedModel, qboolean newLoad);
#else
static void UI_UpdateCharacter(qboolean changedModel);
#endif
static void UI_UpdateSaberType();
static void UI_UpdateSaberHilt(qboolean secondSaber);
static void UI_InitWeaponSelect();
static void UI_WeaponHelpActive();

static void UI_UpdateFightingStyle();
static void UI_UpdateFightingStyleChoices();
static void UI_CalcForceStatus();

static void UI_DecrementForcePowerLevel();
static void UI_DecrementCurrentForcePower();
static void UI_ShutdownForceHelp();
static void UI_ForceHelpActive();

static void UI_DemoSetForceLevels();

static void UI_RecordForceLevels();
static void UI_RecordWeapons();
static void UI_ResetCharacterListBoxes();

void UI_LoadMenus(const char* menuFile, const qboolean reset);
static void UI_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw,
	int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader,
	int textStyle, int iFontIndex);
static qboolean UI_OwnerDrawVisible(int flags);
int UI_OwnerDrawWidth(int ownerDraw, float scale);
static void UI_Update(const char* name);
void UI_UpdateCvars();
void UI_ResetDefaults();
void UI_AdjustSaveGameListBox(int currentLine);

void Menus_CloseByName(const char* p);
#else
// First table row of each faction (the table is sorted by faction and ends with a TOTAL_ERAS row).
static void MD_BG_GenerateEraIndexes(void)
{
	int era = 0;

	eraIndex[0] = 0;
	for (int i = 0; i < NO_OF_MD_MODELS; i++)
	{
		while (era < TOTAL_ERAS && (int)charMD[i].era > era)
		{
			era++;
			eraIndex[era] = i;
		}
	}
}

// Table row of portrait "index" of the faction, where a character and its variants are one portrait.
static const char* MD_UI_SelectedTeamHead_SubDivs(const int index, int* actual)
{
	int c = 0;
	for (int i = eraIndex[uiEra]; i < eraIndex[uiEra + 1]; i++)
	{
		if (!charMD[i].isSubDiv)
		{
			for (int k = 1; k < NO_OF_MD_MODELS; k++)
			{
				if (charMD[i + k].isSubDiv)
				{
					c--;
				}
				else
				{
					break;
				}
			}
		}

		if (c == index)
		{
			while (charMD[i].isSubDiv)
			{
				i--;
			}
			*actual = i;
			return charMD[i].model;
		}
		c++;
	}
	return "";
}

// Number of variants of the selected character, the character itself included.
static int MD_VariantCount(void)
{
	for (int i = 1; uiModelIndex + i < NO_OF_MD_MODELS; i++)
	{
		if (!charMD[uiModelIndex + i].isSubDiv)
		{
			return i;
		}
	}
	return 1;
}

static void MD_SetCharacterCvars(const int index)
{
	trap->Cvar_Set("ui_char_model", charMD[index].model);
	trap->Cvar_Set("ui_char_skin", charMD[index].skin);
}

static void MD_SetListCursor(const menuDef_t* menu, const char* itemName, const int pos)
{
	itemDef_t* item = menu ? Menu_FindItemByName(menu, itemName) : NULL;
	if (item)
	{
		if (item->typeData.listbox)
		{
			item->typeData.listbox->cursorPos = pos;
		}
		item->cursorPos = pos;
	}
}

static void MD_SetCharacterDesc(const menuDef_t* menu)
{
	if (menu)
	{
		Item_TextScroll_SetText(Menu_FindItemByName(menu, "char_desc"), charMD[uiVariantIndex].desc);
	}
}

// The player model for a character: "model" for the default skin, "model/skin" for model_<skin>.skin and
// "model/head|torso|lower" for a multipart skin (the same strings the old MP character menus used).
static void MD_PlayerModelForCharacter(const charMD_t* c, char* model, const size_t modelSize)
{
	if (!Q_stricmp(c->skin, "model_default") || !c->skin[0])
	{
		Q_strncpyz(model, c->model, (int)modelSize);
	}
	else if (!Q_strncmp(c->skin, "model_", 6))
	{
		Com_sprintf(model, (int)modelSize, "%s/%s", c->model, &c->skin[6]);
	}
	else if (c->skin[0] == '|')
	{
		Com_sprintf(model, (int)modelSize, "%s/%s", c->model, &c->skin[1]);
	}
	else
	{
		Com_sprintf(model, (int)modelSize, "%s/%s", c->model, c->skin);
	}
}

static int MD_FeederCount(const int feederID)
{
	if (feederID == FEEDER_MD_FACTION)
	{
		return TOTAL_ERAS;
	}
	if (feederID == FEEDER_MD_MODELS)
	{
		int count = 0;
		for (int i = eraIndex[uiEra]; i < eraIndex[uiEra + 1]; i++)
		{
			if (!charMD[i].isSubDiv)
			{
				count++;
			}
		}
		return count;
	}
	return MD_VariantCount(); // FEEDER_MD_VARIANTS
}

static qhandle_t MD_FeederItemImage(const int feederID, int index)
{
	int actual = 0;
	int start = eraIndex[uiEra];
	int end = eraIndex[uiEra + 1];

	if (feederID == FEEDER_MD_MODELS)
	{
		MD_UI_SelectedTeamHead_SubDivs(index, &actual);
		index = actual;
	}
	else
	{
		// the variants of the selected character
		start = uiModelIndex;
		end = uiModelIndex + MD_VariantCount();
		index += uiModelIndex;
	}

	if (index >= start && index < end)
	{
		if (!mdHeadIcons[index])
		{
			mdHeadIcons[index] = trap->R_RegisterShaderNoMip(va("gfx/menus/charactermenuicons/%s",
				charMD[index].icon[0] ? charMD[index].icon : charMD[index].npc));
		}
		return mdHeadIcons[index];
	}
	return 0;
}

static void MD_FeederSelection(const int feederID, int index)
{
	const menuDef_t* menu = Menus_FindByName("ingamecharacter");

	if (feederID == FEEDER_MD_FACTION)
	{
		uiEra = index;
		return;
	}
	if (feederID == FEEDER_MD_VARIANTS)
	{
		index = uiModelIndex + index;
		uiVariantIndex = index;
	}
	else
	{
		int actual = 0;
		MD_UI_SelectedTeamHead_SubDivs(index, &actual);
		uiModelIndex = actual;
		uiVariantIndex = actual;
		index = actual;
		MD_SetListCursor(menu, "variantlist", 0);
	}

	MD_SetCharacterDesc(menu);

	if (index >= eraIndex[uiEra] && index < eraIndex[uiEra + 1])
	{
		MD_SetCharacterCvars(index);
	}
}

// "md_char_init" (menu opened) and the faction tabs ("ERA_OLD_REPUBLIC"...). Returns qfalse for other scripts.
static qboolean MD_RunEraScript(const char* name)
{
	int era = -1;

	if (!Q_stricmp(name, "md_char_init"))
	{
		mdAnimSelected = -1; // play the select animation again
		if (mdCharMenuOpened)
		{
			return qtrue; // the menu remembers where it was
		}
		era = uiEra;
	}
	else
	{
		for (int i = 0; i < TOTAL_ERAS; i++)
		{
			if (!Q_stricmp(name, era_table[i].name))
			{
				era = i;
				break;
			}
		}
		if (era < 0)
		{
			return qfalse;
		}
	}

	uiEra = era;
	{
		const menuDef_t* menu = Menus_FindByName("ingamecharacter");
		int select = eraIndex[uiEra];
		int positionM = 0;
		int positionV = 0;

		if (!mdCharMenuOpened)
		{
			// first time: show the remembered character
			int subDivs = 0;
			for (int j = eraIndex[uiEra]; j < uiModelIndex; j++)
			{
				if (charMD[j].isSubDiv)
				{
					subDivs++;
				}
			}
			positionM = uiModelIndex - eraIndex[uiEra] - subDivs;
			positionV = uiVariantIndex - uiModelIndex;
			select = uiVariantIndex;
		}
		else
		{
			// a faction tab: the first character of the faction
			uiModelIndex = eraIndex[uiEra];
			uiVariantIndex = eraIndex[uiEra];
		}

		MD_SetCharacterCvars(select);
		mdCharMenuOpened = qtrue;

		MD_SetListCursor(menu, "modellist", positionM);
		MD_SetListCursor(menu, "variantlist", positionV);
		MD_SetCharacterDesc(menu);
	}
	return qtrue;
}

extern qboolean UI_SaberModelForSaber(const char* saber_name, char* saberModel);
static void UI_UpdateSaberCvars(void);

// The MP name of a saber of the character table (SP names): MP's sabers (ext_data/MD_MP_SABERS) are mostly the
// SP saber with "_mp" on the end. "" when MP has no such saber (then the preview shows none, instead of a blade
// without a hilt).
static void MD_MPSaberName(const char* sp_name, char* mp_name, const size_t size)
{
	char model_path[MAX_QPATH] = { 0 };

	mp_name[0] = 0;
	if (!sp_name[0])
	{
		return;
	}
	if (UI_SaberModelForSaber(sp_name, model_path))
	{
		Q_strncpyz(mp_name, sp_name, (int)size);
	}
	else if (UI_SaberModelForSaber(va("%s_mp", sp_name), model_path))
	{
		Com_sprintf(mp_name, (int)size, "%s_mp", sp_name);
	}
}

extern const char* UI_GetBotInfoByModel(const char* model);
extern stringID_table_t WPTable[];
extern char uiMDPreviewWeaponModel[MAX_QPATH];

// The bot (botfiles/*.bot) that uses the character's model, looked up once per character.
static const char* MD_CharBotInfo(const int index)
{
	static const char* bot_info[NO_OF_MD_MODELS_ALL];
	static qboolean looked_up[NO_OF_MD_MODELS_ALL];

	if (!looked_up[index])
	{
		char model[MAX_QPATH] = { 0 };
		MD_PlayerModelForCharacter(&charMD[index], model, sizeof model);
		bot_info[index] = UI_GetBotInfoByModel(model);
		looked_up[index] = qtrue;
	}
	return bot_info[index];
}

// The character's sabers in MP: the ones his bot uses (botfiles, MP saber names); none when his bot has no
// saber (a gunner). Characters without a bot: the table's sabers as their "_mp" versions.
static void MD_CharSabers(const int index, char* saber1, char* saber2, const size_t size)
{
	const char* info = MD_CharBotInfo(index);
	char model_path[MAX_QPATH] = { 0 };

	saber1[0] = saber2[0] = 0;
	if (info)
	{
		char s1[MAX_QPATH] = { 0 };
		char s2[MAX_QPATH] = { 0 };
		Q_strncpyz(s1, Info_ValueForKey(info, "saber1"), sizeof s1);
		Q_strncpyz(s2, Info_ValueForKey(info, "saber2"), sizeof s2);

		if (!Q_stricmp(s1, "none"))
		{
			return; // his bot is a gunner
		}
		if (s1[0] && UI_SaberModelForSaber(s1, model_path))
		{
			Q_strncpyz(saber1, s1, (int)size);
			if (s2[0] && Q_stricmp(s2, "none") && UI_SaberModelForSaber(s2, model_path))
			{
				Q_strncpyz(saber2, s2, (int)size);
			}
			return;
		}
	}
	MD_MPSaberName(charMD[index].saber1, saber1, size);
	MD_MPSaberName(saber1[0] ? charMD[index].saber2 : "", saber2, size);
}

// A gunner's weapon: the weapon his bot's personality (botfiles/*.jkb) weighs highest, not counting the saber,
// melee and the stun baton. WP_NONE when there is no bot or no such weapon.
static int MD_CharWeapon(const int index)
{
	static int weapon[NO_OF_MD_MODELS_ALL];
	static qboolean looked_up[NO_OF_MD_MODELS_ALL];
	static char buf[16384];
	const char* info = NULL;

	if (looked_up[index])
	{
		return weapon[index];
	}
	looked_up[index] = qtrue;
	weapon[index] = WP_NONE;

	info = MD_CharBotInfo(index);
	if (info)
	{
		char path[MAX_QPATH] = { 0 };
		fileHandle_t f = 0;
		const char* personality = Info_ValueForKey(info, "personality");

		while (*personality == '/' || *personality == '\\')
		{
			personality++;
		}
		Q_strncpyz(path, personality, sizeof path);

		const int len = path[0] ? trap->FS_Open(path, &f, FS_READ) : 0;
		if (path[0] && f)
		{
			if (len > 0 && len < (int)sizeof buf)
			{
				const char* p = NULL;
				trap->FS_Read(buf, len, f);
				buf[len] = 0;

				p = strstr(buf, "BotWeaponWeights");
				p = p ? strchr(p, '{') : NULL;
				if (p)
				{
					int best = 0;
					p++;
					while (1)
					{
						char name[MAX_QPATH] = { 0 };
						const char* token = COM_ParseExt(&p, qtrue);
						if (!token[0] || !strcmp(token, "}"))
						{
							break;
						}
						Q_strncpyz(name, token, sizeof name);
						token = COM_ParseExt(&p, qtrue);
						if (!token[0])
						{
							break;
						}
						const int wp = GetIDForString(WPTable, name);
						const int w = atoi(token);
						if (wp > WP_NONE && wp != WP_SABER && wp != WP_MELEE && wp != WP_STUN_BATON && w > best)
						{
							best = w;
							weapon[index] = wp;
						}
					}
				}
			}
			trap->FS_Close(f);
		}
	}

	if (weapon[index] == WP_NONE && !Q_strncmp(charMD[index].saber1, "menu_wp_", 8))
	{
		// no bot: the weapon the table shows in the SP menu (menu_wp_<weapon>[_kotor] -> WP_<WEAPON>)
		char name[MAX_QPATH] = { 0 };
		char* kotor = NULL;

		Q_strncpyz(name, &charMD[index].saber1[8], sizeof name);
		kotor = strstr(name, "_kotor");
		if (kotor)
		{
			*kotor = 0;
		}
		if (!Q_stricmp(name, "blaster_pistol"))
		{
			Q_strncpyz(name, "bryar_pistol", sizeof name);
		}
		else if (!Q_stricmp(name, "firstorder"))
		{
			Q_strncpyz(name, "thefirstorder", sizeof name);
		}
		const int wp = GetIDForString(WPTable, va("WP_%s", Q_strupr(name)));
		if (wp > WP_NONE && wp != WP_SABER)
		{
			weapon[index] = wp;
		}
	}
	return weapon[index];
}

// The preview: skin, size (fov), the character's sabers and blade colours.
static void MD_UpdateCharacterSkin(itemDef_t* item)
{
	const charMD_t* c = &charMD[uiVariantIndex];
	char skin[MAX_QPATH] = { 0 };
	char saber1[MAX_QPATH] = { 0 };
	char saber2[MAX_QPATH] = { 0 };

	if (c->skin[0] == '|')
	{
		// multipart: models/players/<model>/|head|torso|lower
		Com_sprintf(skin, sizeof skin, "models/players/%s/%s", c->model, c->skin);
	}
	else
	{
		Com_sprintf(skin, sizeof skin, "models/players/%s/%s.skin", c->model, c->skin);
	}
	ItemParse_model_g2skin_go(item, skin);

	if (item->typeData.model && c->fov > 0.0f)
	{
		item->typeData.model->fov_x = 32.0f / c->fov;
		item->typeData.model->fov_y = 32.0f / c->fov;
	}

	MD_CharSabers(uiVariantIndex, saber1, saber2, sizeof saber1);

	// a gunner holds his weapon (his bot's personality)
	uiMDPreviewWeaponModel[0] = 0;
	if (!saber1[0])
	{
		const int wp = MD_CharWeapon(uiVariantIndex);
		const gitem_t* weapon_item = wp > WP_NONE ? BG_FindItemForWeapon((weapon_t)wp) : NULL;
		if (weapon_item && weapon_item->world_model[0])
		{
			Q_strncpyz(uiMDPreviewWeaponModel, weapon_item->world_model[0], sizeof uiMDPreviewWeaponModel);
		}
	}

	if (trap->Cvar_VariableValue("developer"))
	{
		trap->Print("MD character menu: %s %s, model %s/%s, bot %s, sabers \"%s\" \"%s\", weapon model \"%s\"\n",
			c->name, c->title, c->model, c->skin, MD_CharBotInfo(uiVariantIndex) ? "yes" : "no", saber1, saber2,
			uiMDPreviewWeaponModel);
	}

	Q_strncpyz(uiMDPreviewSaber[0], saber1, sizeof uiMDPreviewSaber[0]);
	Q_strncpyz(uiMDPreviewSaber[1], saber2, sizeof uiMDPreviewSaber[1]);
	Q_strncpyz(uiMDPreviewColor[0], c->color1, sizeof uiMDPreviewColor[0]);
	Q_strncpyz(uiMDPreviewColor[1], c->color2[0] ? c->color2 : c->color1, sizeof uiMDPreviewColor[1]);

	item->flags &= ~(ITF_ISSABER | ITF_ISSABER2);
	if (uiMDPreviewSaber[0][0])
	{
		item->flags |= ITF_ISSABER;
		if (uiMDPreviewSaber[1][0])
		{
			item->flags |= ITF_ISSABER2;
		}

		// A real saber (not a menu_wp_ weapon) is also the starting choice of the saber menu opened next.
		if (Q_strncmp(saber1, "menu_wp_", 8))
		{
			trap->Cvar_Set("ui_saber", saber1);
			trap->Cvar_Set("ui_saber2", saber2[0] && Q_strncmp(saber2, "menu_wp_", 8) ? saber2 : "none");
			if (c->color1[0])
			{
				trap->Cvar_Set("ui_saber_color", c->color1);
			}
			if (c->color2[0])
			{
				trap->Cvar_Set("ui_saber2_color", c->color2);
			}
		}
	}
	UI_MDSaberAttachToChar(item);
}

int UI_ParseAnimationFile(const char* filename, animation_t* animset, qboolean is_humanoid);

// The character's select animation (the same as SP: MP uses the master _humanoid with the SP animations), in the
// character's own version if the animation set his model is on has one (2026-12-23, as SP UI_PlayOwnPreviewAnim).
// Animations an animation set lacks are replaced in ItemParse_asset_model_go (UI_MPFallbackAnim).
static int MD_SelectAnimation(const int index)
{
	const int anim = charMD[index].selectAnimation;
	char path[MAX_QPATH] = { 0 }, buf[136] = { 0 }, animName[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;

	Com_sprintf(path, sizeof path, "models/players/%s/model.glm", charMD[index].model);
	const int len = trap->FS_Open(path, &f, FS_READ);
	if (!f)
	{
		return anim;
	}
	const int got = len < (int)sizeof buf ? len : (int)sizeof buf;
	if (got > 0)
	{
		trap->FS_Read(buf, got, f);
	}
	trap->FS_Close(f);
	MD_GlmAnimName(buf, got, animName, sizeof animName);

	const int style = MD_StyleForModel(charMD[index].model, animName);
	char* slash = strrchr(animName, '/');
	if (!style || !slash)
	{
		return anim;
	}
	Q_strncpyz(slash, "/animation.cfg", (int)(sizeof animName - (slash - animName)));
	const int animIndex = UI_ParseAnimationFile(animName, NULL, qfalse);
	return animIndex < 0 ? anim : MD_PreviewOwnAnim(anim, style, bgAllAnims[animIndex].anims, animTable);
}

// The preview's animation: the character's select animation, started again when another variant is picked.
static void MD_UpdateCharacterAnim(itemDef_t* item)
{
	const int anim = MD_SelectAnimation(uiVariantIndex);

	if (uiVariantIndex != mdAnimSelected)
	{
		mdAnimSelected = uiVariantIndex;
		uiInfo.movesBaseAnim = animTable[anim].name;
		uiInfo.moveAnimTime = 0;
	}
	ItemParse_model_g2anim_go(item, animTable[anim].name);
}

const char* forcepowerDesc[NUM_FORCE_POWERS] =
{
	"@MENUS_OF_EFFECT_JEDI_ONLY_NEFFECT",
	"@MENUS_DURATION_IMMEDIATE_NAREA",
	"@MENUS_DURATION_5_SECONDS_NAREA",
	"@MENUS_DURATION_INSTANTANEOUS",
	"@MENUS_INSTANTANEOUS_EFFECT_NAREA",
	"@MENUS_DURATION_VARIABLE_20",
	"@MENUS_DURATION_INSTANTANEOUS_NAREA",
	"@MENUS_OF_EFFECT_LIVING_PERSONS",
	"@MENUS_DURATION_VARIABLE_10",
	"@MENUS_DURATION_VARIABLE_NAREA",
	"@MENUS_DURATION_CONTINUOUS_NAREA",
	"@MENUS_OF_EFFECT_JEDI_ALLIES_NEFFECT",
	"@MENUS_EFFECT_JEDI_ALLIES_NEFFECT",
	"@MENUS_VARIABLE_NAREA_OF_EFFECT",
	"@MENUS_EFFECT_NAREA_OF_EFFECT",
	"@MD_MP_GAME_FORCE_SABER_OFFENSE_DESC",
	"@MD_MP_GAME_FORCE_SABER_DEFENSE_DESC",
	"@MD_MP_GAME_FORCE_SABER_THROW_DESC",
	"@SP_INGAME_FORCE_STASIS_DESC",
	"@SP_INGAME_FORCE_DESTRUCTION_DESC",
	"@SP_INGAME_FORCE_GRASP_DESC",
	"@SP_INGAME_FORCE_REPULSE_DESC",
	"@SP_INGAME_FORCE_LIGHTNINGSTRIKE_DESC",
	"@SP_INGAME_FORCE_FEAR_DESC",
	"@SP_INGAME_FORCE_DEADLYSIGHT_DESC",
	"@SP_INGAME_FORCE_BLAST_DESC",
	"@SP_INGAME_FORCE_INSANITY_DESC",
	"@SP_INGAME_FORCE_BLINDING_DESC",
	"@DARKSTASIS_DESC",
	"@SP_INGAME_FORCE_PROJECTION_DESC"
};
#endif

// Movedata Sounds
enum
{
	MDS_NONE = 0,
	MDS_FORCE_JUMP,
	MDS_ROLL,
	MDS_SABER,
	MDS_MOVE_SOUNDS_MAX
};

enum
{
	MD_ACROBATICS = 0,
	MD_SINGLE_FAST,
	MD_SINGLE_MEDIUM,
	MD_SINGLE_STRONG,
	MD_DUAL_SABERS,
	MD_SABER_STAFF,
	MD_MOVE_TITLE_MAX
};

// Some hard coded badness
// At some point maybe this should be externalized to a .dat file
const char* datapadMoveTitleData[MD_MOVE_TITLE_MAX] =
{
	"@MENUS_ACROBATICS",
	"@MENUS_SINGLE_FAST",
	"@MENUS_SINGLE_MEDIUM",
	"@MENUS_SINGLE_STRONG",
	"@MENUS_DUAL_SABERS",
	"@MENUS_SABER_STAFF",
};

const char* datapadMoveTitleBaseAnims[MD_MOVE_TITLE_MAX] =
{
	"BOTH_RUN1",
	"BOTH_SABERFAST_STANCE",
	"BOTH_STAND2",
	"BOTH_SABERSLOW_STANCE",
	"BOTH_SABERDUAL_STANCE",
	"BOTH_SABERSTAFF_STANCE",
};

#ifdef SP_GAME
constexpr auto MAX_MOVES = 16;

using datpadmovedata_t = struct
{
#else
#define MAX_MOVES 16

typedef struct datpadmovedata_s
{
#endif
	const char* title;
	const char* desc;
	const char* anim;
	short sound;
#ifdef SP_GAME
};
#else
} datpadmovedata_t;
#endif

static datpadmovedata_t datapadMoveData[MD_MOVE_TITLE_MAX][MAX_MOVES] =
{
	{
		// Acrobatics
		{ "@MENUS_FORCE_JUMP1", "@MENUS_FORCE_JUMP1_DESC", "BOTH_FORCEJUMP1", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_FLIP", "@MENUS_FORCE_FLIP_DESC", "BOTH_FLIP_F", MDS_FORCE_JUMP },
		{ "@MENUS_ROLL", "@MENUS_ROLL_DESC", "BOTH_ROLL_F", MDS_ROLL },
		{ "@MENUS_BACKFLIP_OFF_WALL", "@MENUS_BACKFLIP_OFF_WALL_DESC", "BOTH_WALL_FLIP_BACK1", MDS_FORCE_JUMP },
		{ "@MENUS_SIDEFLIP_OFF_WALL", "@MENUS_SIDEFLIP_OFF_WALL_DESC", "BOTH_WALL_FLIP_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_WALL_RUN", "@MENUS_WALL_RUN_DESC", "BOTH_WALL_RUN_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_LONG_JUMP", "@MENUS_LONG_JUMP_DESC", "BOTH_FORCELONGLEAP_START", MDS_FORCE_JUMP },
		{ "@MENUS_WALL_GRAB_JUMP", "@MENUS_WALL_GRAB_JUMP_DESC", "BOTH_FORCEWALLREBOUND_FORWARD", MDS_FORCE_JUMP },
		{
			"@MENUS_RUN_UP_WALL_BACKFLIP", "@MENUS_RUN_UP_WALL_BACKFLIP_DESC", "BOTH_FORCEWALLRUNFLIP_START",
			MDS_FORCE_JUMP
		},
		{ "@MENUS_JUMPUP_FROM_KNOCKDOWN", "@MENUS_JUMPUP_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN3", MDS_NONE },
		{ "@MENUS_JUMPKICK_FROM_KNOCKDOWN", "@MENUS_JUMPKICK_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN2", MDS_NONE },
		{ "@MENUS_ROLL_FROM_KNOCKDOWN", "@MENUS_ROLL_FROM_KNOCKDOWN_DESC", "BOTH_KNOCKDOWN1", MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Fast Style
		{ "@MENUS_STAB_BACK", "@MENUS_STAB_BACK_DESC", "BOTH_A2_STABBACK1", MDS_SABER },
		{ "@MENUS_LUNGE_ATTACK", "@MENUS_LUNGE_ATTACK_DESC", "BOTH_LUNGE2_B__T_", MDS_SABER },
		{ "@MENUS_FORCE_PULL_IMPALE", "@MENUS_FORCE_PULL_IMPALE_DESC", "BOTH_PULL_IMPALE_STAB", MDS_SABER },
		{ "@MENUS_FAST_ATTACK_KATA", "@MENUS_FAST_ATTACK_KATA_DESC", "BOTH_A1_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Medium Style
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_FLIP_ATTACK", "@MENUS_FLIP_ATTACK_DESC", "BOTH_JUMPFLIPSLASHDOWN1", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_PULL_SLASH", "@MENUS_FORCE_PULL_SLASH_DESC", "BOTH_PULL_IMPALE_SWING", MDS_SABER },
		{ "@MENUS_MEDIUM_ATTACK_KATA", "@MENUS_MEDIUM_ATTACK_KATA_DESC", "BOTH_A2_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Single Saber, Strong Style
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_JUMP_ATTACK", "@MENUS_JUMP_ATTACK_DESC", "BOTH_FORCELEAP2_T__B_", MDS_FORCE_JUMP },
		{ "@MENUS_FORCE_PULL_SLASH", "@MENUS_FORCE_PULL_SLASH_DESC", "BOTH_PULL_IMPALE_SWING", MDS_SABER },
		{ "@MENUS_STRONG_ATTACK_KATA", "@MENUS_STRONG_ATTACK_KATA_DESC", "BOTH_A3_SPECIAL", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN", MDS_FORCE_JUMP },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		//Dual Sabers
		{ "@MENUS_SLASH_BACK", "@MENUS_SLASH_BACK_DESC", "BOTH_ATTACK_BACK", MDS_SABER },
		{ "@MENUS_FLIP_FORWARD_ATTACK", "@MENUS_FLIP_FORWARD_ATTACK_DESC", "BOTH_JUMPATTACK6", MDS_FORCE_JUMP },
		{ "@MENUS_DUAL_SABERS_TWIRL", "@MENUS_DUAL_SABERS_TWIRL_DESC", "BOTH_SPINATTACK6", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN_DUAL", MDS_FORCE_JUMP },
		{ "@MENUS_DUAL_SABER_BARRIER", "@MENUS_DUAL_SABER_BARRIER_DESC", "BOTH_A6_SABERPROTECT", MDS_SABER },
		{ "@MENUS_DUAL_STAB_FRONT_BACK", "@MENUS_DUAL_STAB_FRONT_BACK_DESC", "BOTH_A6_FB", MDS_SABER },
		{ "@MENUS_DUAL_STAB_LEFT_RIGHT", "@MENUS_DUAL_STAB_LEFT_RIGHT_DESC", "BOTH_A6_LR", MDS_SABER },
		{ "@MENUS_CARTWHEEL", "@MENUS_CARTWHEEL_DESC", "BOTH_ARIAL_RIGHT", MDS_FORCE_JUMP },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	},

	{
		// Saber Staff
		{ "@MENUS_STAB_BACK", "@MENUS_STAB_BACK_DESC", "BOTH_A2_STABBACK1", MDS_SABER },
		{ "@MENUS_BACK_FLIP_ATTACK", "@MENUS_BACK_FLIP_ATTACK_DESC", "BOTH_JUMPATTACK7", MDS_FORCE_JUMP },
		{ "@MENUS_SABER_STAFF_TWIRL", "@MENUS_SABER_STAFF_TWIRL_DESC", "BOTH_SPINATTACK7", MDS_SABER },
		{ "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_ATTACK_ENEMYONGROUND_DESC", "BOTH_STABDOWN_STAFF", MDS_FORCE_JUMP },
		{ "@MENUS_SPINNING_KATA", "@MENUS_SPINNING_KATA_DESC", "BOTH_A7_SOULCAL", MDS_SABER },
		{ "@MENUS_KICK1", "@MENUS_KICK1_DESC", "BOTH_A7_KICK_F", MDS_FORCE_JUMP },
		{ "@MENUS_JUMP_KICK", "@MENUS_JUMP_KICK_DESC", "BOTH_A7_KICK_F_AIR", MDS_FORCE_JUMP },
		{ "@MENUS_SPLIT_KICK", "@MENUS_SPLIT_KICK_DESC", "BOTH_A7_KICK_RL", MDS_FORCE_JUMP },
		{ "@MENUS_SPIN_KICK", "@MENUS_SPIN_KICK_DESC", "BOTH_A7_KICK_S", MDS_FORCE_JUMP },
		{ "@MENUS_FLIP_KICK", "@MENUS_FLIP_KICK_DESC", "BOTH_A7_KICK_BF", MDS_FORCE_JUMP },
		{ "@MENUS_BUTTERFLY_ATTACK", "@MENUS_BUTTERFLY_ATTACK_DESC", "BOTH_BUTTERFLY_FR1", MDS_SABER },
		{ "@MENUS_BOTH_ROLL_STAB", "@MENUS_BOTH_ROLL_STAB2_DESC", "BOTH_ROLL_STAB", MDS_SABER },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
		{ NULL, NULL, NULL, MDS_NONE },
	}
};

#ifdef SP_GAME
static int gamecodetoui[] = { 4, 2, 3, 0, 5, 1, 6 };

uiInfo_t uiInfo;

static void UI_RegisterCvars();
void UI_Load();

static int UI_GetScreenshotFormatForString(const char* str)
{
	if (!Q_stricmp(str, "jpg") || !Q_stricmp(str, "jpeg"))
		return SSF_JPEG;
	if (!Q_stricmp(str, "tga"))
		return SSF_TGA;
	if (!Q_stricmp(str, "png"))
		return SSF_PNG;
	return -1;
}

static const char* UI_GetScreenshotFormatString(const int format)
{
	switch (format)
	{
	default:
	case SSF_JPEG:
		return "jpg";
	case SSF_TGA:
		return "tga";
	case SSF_PNG:
		return "png";
	}
}

using cvarTable_t = struct cvarTable_s
{
	vmCvar_t* vmCvar;
	const char* cvarName;
	const char* defaultString;
	void (*update)();
	uint32_t cvarFlags;
};

vmCvar_t ui_menuFiles;
vmCvar_t ui_hudFiles;

vmCvar_t ui_char_anim;
vmCvar_t ui_char_model;
#ifdef NEW_FEEDER
vmCvar_t ui_char_skin;
vmCvar_t ui_model;
#endif
#ifdef NEW_FEEDER_V6
vmCvar_t ui_char_team_select;
vmCvar_t ui_char_health_select;
vmCvar_t ui_char_mute_voice_line;
#endif
vmCvar_t ui_char_skin_head;
vmCvar_t ui_char_skin_torso;
vmCvar_t ui_char_skin_legs;
vmCvar_t ui_saber_type;
vmCvar_t ui_saber;
vmCvar_t ui_saber2;
vmCvar_t ui_saber_color;
vmCvar_t ui_saber2_color;
#ifdef NEW_FEEDER_V9
vmCvar_t ui_saber_type_md;
vmCvar_t ui_saber_md;
vmCvar_t ui_saber2_md;
vmCvar_t ui_saber_color_md;
vmCvar_t ui_saber2_color_md;
#endif
vmCvar_t ui_char_color_red;
vmCvar_t ui_char_color_green;
vmCvar_t ui_char_color_blue;
vmCvar_t ui_PrecacheModels;
vmCvar_t ui_screenshotType;

vmCvar_t ui_rgb_saber_red;
vmCvar_t ui_rgb_saber_green;
vmCvar_t ui_rgb_saber_blue;

vmCvar_t ui_rgb_saber2_red;
vmCvar_t ui_rgb_saber2_green;
vmCvar_t ui_rgb_saber2_blue;

vmCvar_t ui_SFXSabers;
vmCvar_t ui_SFXSabersGlowSize;
vmCvar_t ui_SFXSabersCoreSize;
vmCvar_t ui_SFXLerpOrigin;
//
vmCvar_t ui_SFXSabersGlowSizeEP1;
vmCvar_t ui_SFXSabersCoreSizeEP1;
vmCvar_t ui_SFXSabersGlowSizeEP2;
vmCvar_t ui_SFXSabersCoreSizeEP2;
vmCvar_t ui_SFXSabersGlowSizeEP3;
vmCvar_t ui_SFXSabersCoreSizeEP3;
vmCvar_t ui_SFXSabersGlowSizeSFX;
vmCvar_t ui_SFXSabersCoreSizeSFX;
vmCvar_t ui_SFXSabersGlowSizeOT;
vmCvar_t ui_SFXSabersCoreSizeOT;
vmCvar_t ui_SFXSabersGlowSizeROTJ;
vmCvar_t ui_SFXSabersCoreSizeROTJ;
vmCvar_t ui_SFXSabersGlowSizeTFA;
vmCvar_t ui_SFXSabersCoreSizeTFA;
vmCvar_t ui_SFXSabersGlowSizeUSB;
vmCvar_t ui_SFXSabersCoreSizeUSB;
vmCvar_t ui_SFXSabersGlowSizeRebels;
vmCvar_t ui_SFXSabersCoreSizeRebels;
vmCvar_t ui_SFXSabersGlowSizeCW;
vmCvar_t ui_SFXSabersCoreSizeCW;
vmCvar_t ui_SFXSabersGlowSizeMaul;
vmCvar_t ui_SFXSabersCoreSizeMaul;

vmCvar_t ui_SerenityJediEngineMode;

vmCvar_t ui_char_model_angle;

vmCvar_t ui_com_outcast;
vmCvar_t ui_update9firststartup;
vmCvar_t ui_totgfirststartup;
vmCvar_t ui_cursor;

vmCvar_t ui_npc_saber;
vmCvar_t ui_npc_sabertwo;

vmCvar_t ui_npc_sabercolor;
vmCvar_t ui_npc_sabertwocolor;

cvar_t* g_NPCsabercolor;
cvar_t* g_NPCsabertwo;
cvar_t* g_NPCsabertwocolor;
vmCvar_t ui_com_kotor;
vmCvar_t ui_com_rend2;
vmCvar_t ui_ActivateAnimationStyle;
vmCvar_t ui_md_update;
vmCvar_t UI_AnimationStyle;

static void UI_UpdateScreenshot()
{
	qboolean changed = qfalse;
	// check some things
	if (ui_screenshotType.string[0] && isalpha(ui_screenshotType.string[0]))
	{
		const int ssf = UI_GetScreenshotFormatForString(ui_screenshotType.string);
		if (ssf == -1)
		{
			ui.Printf("UI Screenshot Format Type '%s' unrecognised, defaulting to JPEG\n", ui_screenshotType.string);
			uiInfo.uiDC.screenshotFormat = SSF_JPEG;
			changed = qtrue;
		}
		else
			uiInfo.uiDC.screenshotFormat = ssf;
	}
	else if (ui_screenshotType.integer < SSF_JPEG || ui_screenshotType.integer > SSF_PNG)
	{
		ui.Printf("ui_screenshotType %i is out of range, defaulting to 0 (JPEG)\n", ui_screenshotType.integer);
		uiInfo.uiDC.screenshotFormat = SSF_JPEG;
		changed = qtrue;
	}
	else
	{
		uiInfo.uiDC.screenshotFormat = atoi(ui_screenshotType.string);
		changed = qtrue;
	}

	if (changed)
	{
		Cvar_Set("ui_screenshotType", UI_GetScreenshotFormatString(uiInfo.uiDC.screenshotFormat));
		Cvar_Update(&ui_screenshotType);
	}
}

vmCvar_t r_ratiofix;

static void UI_Set2DRatio()
{
	if (r_ratiofix.integer)
	{
		uiInfo.uiDC.widthRatioCoef = static_cast<float>(SCREEN_WIDTH * uiInfo.uiDC.glconfig.vidHeight) / static_cast<
			float>(SCREEN_HEIGHT * uiInfo.uiDC.glconfig.vidWidth);
	}
	else
	{
		uiInfo.uiDC.widthRatioCoef = 1.0f;
	}
}

static cvarTable_t cvarTable[] =
{
	{ &ui_menuFiles, "ui_menuFiles", "ui/menus.txt", nullptr, CVAR_ARCHIVE },
	{ &ui_hudFiles, "cg_hudFiles", "ui/jahud.txt", nullptr, CVAR_ARCHIVE },

	{ &ui_char_anim, "ui_char_anim", "BOTH_MENUIDLE1", nullptr, 0 },

	{ &ui_char_model, "ui_char_model", "", nullptr, 0 }, //these are filled in by the "g_*" versions on load
#ifdef NEW_FEEDER
	{ &ui_char_skin, "ui_char_skin", "", nullptr, 0 },
	{ &ui_model, "ui_model", "", nullptr, 0 },
#endif
#ifdef NEW_FEEDER_V6
	{ &ui_char_team_select, "ui_char_team_select", "", nullptr, 0 },
	{ &ui_char_health_select, "ui_char_health_select", "0", nullptr, 0 },
	{ &ui_char_mute_voice_line, "ui_char_mute_voice_line", "0", nullptr, CVAR_ARCHIVE },
#endif
	{ &ui_char_skin_head, "ui_char_skin_head", "", nullptr, 0 },
	//the "g_*" versions are initialized in UI_Init, ui_atoms.cpp
	{ &ui_char_skin_torso, "ui_char_skin_torso", "", nullptr, 0 },
	{ &ui_char_skin_legs, "ui_char_skin_legs", "", nullptr, 0 },

	{ &ui_saber_type, "ui_saber_type", "", nullptr, 0 },
	{ &ui_saber, "ui_saber", "", nullptr, 0 },
	{ &ui_saber2, "ui_saber2", "", nullptr, 0 },
	{ &ui_saber_color, "ui_saber_color", "", nullptr, 0 },
	{ &ui_saber2_color, "ui_saber2_color", "", nullptr, 0 },

#ifdef NEW_FEEDER_V9
	{ &ui_saber_type_md, "ui_saber_type_md", "single", nullptr, 0 },
	{ &ui_saber_md, "ui_saber_md", "single_1", nullptr, 0 },
	{ &ui_saber2_md, "ui_saber2_md", "", nullptr, 0 },
	{ &ui_saber_color_md, "ui_saber_color_md", "yellow", nullptr, 0 },
	{ &ui_saber2_color_md, "ui_saber2_color_md", "yellow", nullptr, 0 },
#endif

	{ &ui_char_color_red, "ui_char_color_red", "", nullptr, 0 },
	{ &ui_char_color_green, "ui_char_color_green", "", nullptr, 0 },
	{ &ui_char_color_blue, "ui_char_color_blue", "", nullptr, 0 },

	{ &ui_PrecacheModels, "ui_PrecacheModels", "1", nullptr, CVAR_ARCHIVE },

	{ &ui_screenshotType, "ui_screenshotType", "jpg", UI_UpdateScreenshot, CVAR_ARCHIVE },

	{ &ui_rgb_saber_red, "ui_rgb_saber_red", "", nullptr, 0 },
	{ &ui_rgb_saber_blue, "ui_rgb_saber_blue", "", nullptr, 0 },
	{ &ui_rgb_saber_green, "ui_rgb_saber_green", "", nullptr, 0 },
	{ &ui_rgb_saber2_red, "ui_rgb_saber2_red", "", nullptr, 0 },
	{ &ui_rgb_saber2_blue, "ui_rgb_saber2_blue", "", nullptr, 0 },
	{ &ui_rgb_saber2_green, "ui_rgb_saber2_green", "", nullptr, 0 },

	{ &ui_SFXSabers, "cg_SFXSabers", "7", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSize, "cg_SFXSabersGlowSize", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSize, "cg_SFXSabersCoreSize", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXLerpOrigin, "cg_SFXLerpOrigin", "0", nullptr, CVAR_ARCHIVE },
	//
	{ &ui_SFXSabersGlowSizeEP1, "cg_SFXSabersGlowSizeEP1", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP1, "cg_SFXSabersCoreSizeEP1", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeEP2, "cg_SFXSabersGlowSizeEP2", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP2, "cg_SFXSabersCoreSizeEP2", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeEP3, "cg_SFXSabersGlowSizeEP3", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeEP3, "cg_SFXSabersCoreSizeEP3", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeSFX, "cg_SFXSabersGlowSizeSFX", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeSFX, "cg_SFXSabersCoreSizeSFX", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeOT, "cg_SFXSabersGlowSizeOT", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeOT, "cg_SFXSabersCoreSizeOT", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeROTJ, "cg_SFXSabersGlowSizeROTJ", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeROTJ, "cg_SFXSabersCoreSizeROTJ", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeTFA, "cg_SFXSabersGlowSizeTFA", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeTFA, "cg_SFXSabersCoreSizeTFA", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeUSB, "cg_SFXSabersGlowSizeUSB", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeUSB, "cg_SFXSabersCoreSizeUSB", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeRebels, "cg_SFXSabersGlowSizeRebels", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeRebels, "cg_SFXSabersCoreSizeRebels", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeCW, "cg_SFXSabersGlowSizeCW", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeCW, "cg_SFXSabersCoreSizeCW", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersGlowSizeMaul, "cg_SFXSabersGlowSizeMaul", "1.0", nullptr, CVAR_ARCHIVE },
	{ &ui_SFXSabersCoreSizeMaul, "cg_SFXSabersCoreSizeMaul", "1.0", nullptr, CVAR_ARCHIVE },

	{ &ui_SerenityJediEngineMode, "g_SerenityJediEngineMode", "2", nullptr, CVAR_ARCHIVE }, // default 0 everywhere (game, cgame, ui)

	{ &ui_char_model_angle, "ui_char_model_angle", "175", nullptr, 0 },

	{ &ui_com_outcast, "com_outcast", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &ui_update9firststartup, "g_update9firststartup", "1", nullptr, 0 },

	{ &ui_totgfirststartup, "g_totgfirststartup", "1", nullptr, 0 },

	{ &ui_cursor, "g_cursor", "8", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART }, //11 or 12 with base cursor

	{ &r_ratiofix, "r_ratiofix", "0", UI_Set2DRatio, CVAR_ARCHIVE },

	{ &ui_npc_saber, "ui_npc_saber", "", nullptr },
	{ &ui_npc_sabertwo, "ui_npc_sabertwo", "", nullptr },

	{ &ui_npc_sabercolor, "ui_npc_sabercolor", "", nullptr },
	{ &ui_npc_sabertwocolor, "ui_npc_sabertwocolor", "", nullptr },

	{ &ui_com_kotor, "com_kotor", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &ui_com_rend2, "com_rend2", "0", nullptr, CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART },

	{ &ui_ActivateAnimationStyle, "g_ActivateAnimationStyle", "0", nullptr, CVAR_ARCHIVE },

	{ &ui_md_update, "md_update", "9", nullptr, CVAR_ROM }, // set by ui/main.menu: uiScript mdUpdate 9

	{ &UI_AnimationStyle, "g_AnimationStyle", "0", nullptr, CVAR_ARCHIVE },// I may need this later.

	{ nullptr, "ui_menuSlide", "0", nullptr, 0 }, // internal, in no menu: 1 = the text of a menu page moves into position (ui_shared.c)
};

constexpr auto FP_UPDATED_NONE = -1;
constexpr auto NOWEAPON = -1;

static constexpr size_t cvarTableSize = std::size(cvarTable);

extern void SE_CheckForLanguageUpdates();

void Text_Paint(float x, float y, float scale, vec4_t color, const char* text, int iMaxPixelWidth, int style, int iFontIndex);
int Key_GetCatcher();

constexpr auto UI_FPS_FRAMES = 4;

// Update 9 lock for g_ActivateAnimationStyle while no map is loaded (main menu). The game module does
// the same check in a map (G_EnforceUpdateSettings), but it doesn't run until a map is loaded.
// md_update is the default 8 until the main menu's "uiScript mdUpdate" has run, so a check before that
// (the UI frames of the intro video at startup) would turn an Update 9 player's setting off. So it only
// starts once the main menu has opened (UI_MainMenu), then runs every UI frame.
static qboolean ui_mainMenuOpened = qfalse;

static void UI_EnforceUpdateSettings()
{
	if (!ui_mainMenuOpened)
	{
		return;
	}
	if (Cvar_VariableIntegerValue("md_update") < 9 && Cvar_VariableIntegerValue("g_ActivateAnimationStyle") != 0)
	{
		Cvar_Set("g_ActivateAnimationStyle", "0");
		ui.Printf(S_COLOR_YELLOW "g_ActivateAnimationStyle is not available in MovieDuels Update %i, it stays 0.\n",
			Cvar_VariableIntegerValue("md_update"));
	}
}

void _UI_Refresh(const int realtime)
{
	static int index;
	static int previousTimes[UI_FPS_FRAMES];

	UI_Pazaak_Frame(); // the singleplayer Pazaak match

	UI_EnforceUpdateSettings(); // every UI frame once the main menu has opened

	if (!(Key_GetCatcher() & KEYCATCH_UI))
	{
		return;
	}
	SE_CheckForLanguageUpdates();

	if (Menus_AnyFullScreenVisible())
	{
		//if not in full screen, don't mess with ghoul2
		//rww - ghoul2 needs to know what time it is even if the client/server are not running
		//FIXME: this screws up the game when you go back to the game...
		re.G2API_SetTime(realtime, 0);
		re.G2API_SetTime(realtime, 1);
	}

	uiInfo.uiDC.frameTime = realtime - uiInfo.uiDC.realTime;
	uiInfo.uiDC.realTime = realtime;

	previousTimes[index % UI_FPS_FRAMES] = uiInfo.uiDC.frameTime;
	index++;
	if (index > UI_FPS_FRAMES)
	{
		// average multiple frames together to smooth changes out a bit
		int total = 0;
		for (const int previousTime : previousTimes)
		{
			total += previousTime;
		}
		if (!total)
		{
			total = 1;
		}
		uiInfo.uiDC.FPS = static_cast<float>(1000 * UI_FPS_FRAMES) / total;
	}

	UI_UpdateCvars();

	if (Menu_Count() > 0)
	{
		// paint all the menus
		Menu_PaintAll();
	}

	// draw cursor
	UI_SetColor(nullptr);

	if (Menu_Count() > 0)
	{
		if (uiInfo.uiDC.cursorShow == qtrue)
		{
			if (ui_cursor.integer == 0)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor);
			}
			else if (ui_cursor.integer == 1)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_anakin);
			}
			else if (ui_cursor.integer == 2)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_jk);
			}
			else if (ui_cursor.integer == 3)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_katarn);
			}
			else if (ui_cursor.integer == 4)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_kylo);
			}
			else if (ui_cursor.integer == 5)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_luke);
			}
			else if (ui_cursor.integer == 6)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_obiwan);
			}
			else if (ui_cursor.integer == 7)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_oldrepublic);
			}
			else if (ui_cursor.integer == 8)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_quigon);
			}
			else if (ui_cursor.integer == 9)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_rey);
			}
			else if (ui_cursor.integer == 10)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_vader);
			}
			else if (ui_cursor.integer == 11)
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_windu);
			}
			else
			{
				UI_DrawHandlePic(uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory, 48, 48, uiInfo.uiDC.Assets.cursor_kylo);
			}
		}
	}
}

#define MODSBUFSIZE (MAX_MODS * MAX_QPATH)

/*
===============
UI_LoadMods
===============
*/
static void UI_LoadMods()
{
	char dirlist[MODSBUFSIZE];

	uiInfo.modCount = 0;

	const int numdirs = FS_GetFileList("$modlist", "", dirlist, sizeof dirlist);
	char* dirptr = dirlist;
	for (int i = 0; i < numdirs; i++)
	{
		const int dirlen = strlen(dirptr) + 1;
		const char* descptr = dirptr + dirlen;
		uiInfo.modList[uiInfo.modCount].mod_name = String_Alloc(dirptr);
		uiInfo.modList[uiInfo.modCount].modDescr = String_Alloc(descptr);
		dirptr += dirlen + strlen(descptr) + 1;
		uiInfo.modCount++;
		if (uiInfo.modCount >= MAX_MODS)
		{
			break;
		}
	}
}

/*
================
vmMain

This is the only way control passes into the module.
This must be the very first function compiled into the .qvm file
================
*/
extern "C" Q_EXPORT intptr_t QDECL vmMain(int command, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5,
	int arg6, int arg7, int arg8, int arg9, int arg10, int arg11)
{
	return 0;
}

/*
================
Text_PaintChar
================
*/
/*
static void Text_PaintChar(float x, float y, float width, float height, float scale, float s, float t, float s2, float t2, qhandle_t hShader)
{
	float w, h;

	w = width * scale;
	h = height * scale;
	ui.R_DrawStretchPic((int)x, (int)y, w, h, s, t, s2, t2, hShader );	//make the coords (int) or else the chars bleed
}
*/

/*
================
Text_Paint
================
*/
// iMaxPixelWidth is 0 here for no limit (but gets converted to -1), else max printable pixel width relative to start pos
//
void Text_Paint(const float x, const float y, const float scale, vec4_t color, const char* text, const int iMaxPixelWidth, const int style,
	int iFontIndex)
{
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	// kludge.. convert JK2 menu styles to SOF2 printstring ctrl codes...
	//
	int iStyleOR = 0;
	switch (style)
	{
		//	case  ITEM_TEXTSTYLE_NORMAL:			iStyleOR = 0;break;					// JK2 normal text
		//	case  ITEM_TEXTSTYLE_BLINK:				iStyleOR = STYLE_BLINK;break;		// JK2 fast blinking
	case ITEM_TEXTSTYLE_PULSE: iStyleOR = STYLE_BLINK;
		break; // JK2 slow pulsing
	case ITEM_TEXTSTYLE_SHADOWED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_OUTLINESHADOWED: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	case ITEM_TEXTSTYLE_SHADOWEDMORE: iStyleOR = STYLE_DROPSHADOW;
		break; // JK2 drop shadow ( need a color for this )
	default:;
	}

	ui.R_Font_DrawString(x, // int ox
		y, // int oy
		text, // const char *text
		color, // paletteRGBA_c c
		iStyleOR | iFontIndex, // const int iFontHandle
		!iMaxPixelWidth ? -1 : iMaxPixelWidth, // iMaxPixelWidth (-1 = none)
		scale // const float scale = 1.0f
	);
}

/*
================
Text_PaintWithCursor
================
*/
// iMaxPixelWidth is 0 here for no-limit
static void Text_PaintWithCursor(const float x,
	const float y,
	const float scale,
	vec4_t color,
	const char* text,
	const int cursorPos,
	const char cursor,
	const int iMaxPixelWidth,
	const int style,
	const int iFontIndex)
{
	// Draw the base text
	Text_Paint(x, y, scale, color, text, iMaxPixelWidth, style, iFontIndex);

	// Prepare temporary buffer for measuring cursor position
	char sTemp[1024];

	// Determine how many characters to copy
	int textLen = (int)strlen(text);
	int iCopyCount = textLen;

	if (iMaxPixelWidth > 0)
	{
		iCopyCount = Q_min(iCopyCount, iMaxPixelWidth);
	}
#else
static siegeClassDesc_t g_UIClassDescriptions[MAX_SIEGE_CLASSES];
static siegeTeam_t* siegeTeam1 = NULL, * siegeTeam2 = NULL;
static int g_UIGloballySelectedSiegeClass = -1;

//Cut down version of the stuff used in the game code
//This is just the bare essentials of what we need to load animations properly for ui ghoul2 models.
//This function doesn't need to be sync'd with the BG_ version in bg_panimate.c unless some sort of fundamental change
//is made. Just make sure the variables/functions accessed in ui_shared.c exist in both modules.
qboolean UIPAFtextLoaded = qfalse;
animation_t uiHumanoidAnimations[MAX_TOTALANIMATIONS];
//humanoid animations are the only ones that are statically allocated.

bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];
int uiNumAllAnims = 1; //start off at 0, because 0 will always be assigned to humanoid.

static animation_t* UI_AnimsetAlloc(void)
{
	if (uiNumAllAnims >= MAX_ANIM_FILES)
	{
		// release-build guard (was only an assert): UI_ParseAnimationFile returns -1 and the preview keeps its
		// default pose (slot 0 may not be loaded in the ui, so it is no safe fallback here)
		Com_Printf(S_COLOR_YELLOW "WARNING: UI_AnimsetAlloc: no free animation slot (MAX_ANIM_FILES %d)\n", MAX_ANIM_FILES);
		return NULL;
	}
	bgAllAnims[uiNumAllAnims].anims = (animation_t*)BG_Alloc(sizeof(animation_t) * MAX_TOTALANIMATIONS);

	return bgAllAnims[uiNumAllAnims].anims;
}

/*
======================
UI_ParseAnimationFile

Read a configuration file containing animation counts and rates
models/players/visor/animation.cfg, etc

======================
*/
static const char* humanoid_prefixes[] =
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
	"models/players/_humanoid_yoda",
	"models/players/darktrooper_tv",
	"models/players/hazardtrooper/hazardtrooper",
	"models/players/rockettrooper/rockettrooper",
	"models/players/protocol/protocol",
	"models/players/assassin_droid/model",
	"models/players/saber_droid/model",
	"models/players/wampa/wampa"
};

static qboolean UI_IsHumanoidPath(const char* path)
{
	if (!path || !path[0])
		return qfalse;

	// super battle droid / droideka: their own skeleton and animation.cfg (the "_humanoid" prefix would match them)
	if (BG_IsOwnSkeletonPath(path))
		return qfalse;

	for (int i = 0; i < ARRAY_LEN(humanoid_prefixes); i++)
	{
		const char* prefix = humanoid_prefixes[i];
		if (!Q_strncmp(path, prefix, strlen(prefix)))
			return qtrue;
	}

	return qfalse;
}
static char UIPAFtext[1048576]; // was 200000: the Master _humanoid animation.cfg is ~426 KB since the 2026-11-22 set variants (game side: BG_ANIM_TEXT_BUFFER_SIZE)

int UI_ParseAnimationFile(const char* filename, animation_t * animations, qboolean is_humanoid)
{
	char* text_p = NULL;
	int i = 0;
	int used_index = 0;
	int nextIndex = uiNumAllAnims;
	fileHandle_t f = 0;

	// ------------------------------------------------------------
	// HUMANOID DETECTION USING PREFIX LIST
	// (Classic animation style: a model's dedicated humanoid set keeps its own animation.cfg, as the renderer keeps
	// its own GLA - BG_HumanoidPathUsesMaster)
	// ------------------------------------------------------------
	if (UI_IsHumanoidPath(filename) && BG_HumanoidPathUsesMaster(filename))
	{
		is_humanoid = qtrue;

		// FIX: UI must use the static humanoid animset
		if (!animations)
		{
			animations = uiHumanoidAnimations;
		}
	}

	// ------------------------------------------------------------
	// REUSE EXISTING NON-HUMANOID SETS
	// ------------------------------------------------------------
	if (!is_humanoid)
	{
		for (i = 1; i < uiNumAllAnims; i++)
		{
			if (!Q_stricmp(bgAllAnims[i].filename, filename))
			{
				animations = bgAllAnims[i].anims;
				return i;
			}
		}

		// Allocate if needed
		if (!animations)
		{
			animations = UI_AnimsetAlloc();
			if (!animations)
			{
				return -1; // all slots taken (UI_AnimsetAlloc warned); the caller skips the animation
			}
		}
	}
#ifdef _DEBUG
	else
	{
		// This assert is now safe because animset is guaranteed non-null
		assert(animations);
	}
#endif

	// ------------------------------------------------------------
	// NORMALIZE HUMANOID PATH TO MP HUMANOID
	// ------------------------------------------------------------
	const char* af_filename = filename;

	if (is_humanoid)
	{
		af_filename = "models/players/_humanoid/animation.cfg";
	}

	// ------------------------------------------------------------
	// LOAD FILE (only once for humanoid)
	// ------------------------------------------------------------
	if (!UIPAFtextLoaded || !is_humanoid)
	{
		const int len = trap->FS_Open(af_filename, &f, FS_READ);

		if (!f)
		{
			return -1;
		}
		/* Defensive: FS_Open may return a negative length on error. */
		if (len < 0)
		{
			trap->FS_Close(f);
			return -1;
		}
		if (len >= (int)sizeof(UIPAFtext) - 1)
		{
			trap->FS_Close(f);
			Com_Error(ERR_DROP, "%s exceeds the allowed ui-side animation buffer!", af_filename);
		}

		trap->FS_Read(UIPAFtext, len, f);
		UIPAFtext[len] = 0;
		trap->FS_Close(f);
	}
	else
	{
		// Humanoid already loaded
		return 0;
	}

	// ------------------------------------------------------------
	// PARSE ANIMATION.CFG
	// ------------------------------------------------------------
	text_p = UIPAFtext;

	for (i = 0; i < MAX_ANIMATIONS; i++)
	{
		animations[i].firstFrame = 0;
		animations[i].numFrames = 0;
		animations[i].loopFrames = -1;
		animations[i].frameLerp = 100;
	}

	COM_BeginParseSession("UI_ParseAnimationFile");

	while (1)
	{
		const char* token = COM_Parse(&text_p);
		if (!token || !token[0])
			break;

		const int animNum = AnimTable_GetID(token);
		if (animNum == -1)
			continue;

		token = COM_Parse(&text_p);
		if (!token) break;
		animations[animNum].firstFrame = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		animations[animNum].numFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		animations[animNum].loopFrames = atoi(token);

		token = COM_Parse(&text_p);
		if (!token) break;
		float fps = atof(token);
		if (fps == 0) fps = 1;

		if (fps < 0)
			animations[animNum].frameLerp = floor(1000.0f / fps);
		else
			animations[animNum].frameLerp = ceil(1000.0f / fps);
	}

	// ------------------------------------------------------------
	// STORE RESULT
	// ------------------------------------------------------------
	if (is_humanoid)
	{
		bgAllAnims[0].anims = animations;
		Q_strncpyz(bgAllAnims[0].filename, af_filename, sizeof(bgAllAnims[0].filename));
		UIPAFtextLoaded = qtrue;
		used_index = 0;
	}
	else
	{
		bgAllAnims[nextIndex].anims = animations;
		Q_strncpyz(bgAllAnims[nextIndex].filename, af_filename, sizeof(bgAllAnims[nextIndex].filename));

		used_index = nextIndex;

		uiNumAllAnims++;
	}

	return used_index;
}

void Menu_ShowItemByName(menuDef_t * menu, const char* p, qboolean bShow);

void UpdateForceUsed();

char holdSPString[MAX_STRING_CHARS] = { 0 };

uiInfo_t uiInfo;

static void UI_StartServerRefresh(qboolean full);
static void UI_StopServerRefresh(void);
static void UI_DoServerRefresh(void);
static void UI_BuildServerDisplayList(int force);
static void UI_BuildServerStatus(qboolean force);
static void UI_BuildFindPlayerList(qboolean force);
static int QDECL UI_ServersQsortCompare(const void* arg1, const void* arg2);
static int UI_MapCountByGameType(qboolean singlePlayer);
static int UI_HeadCountByColor(void);
static void UI_ParseGameInfo(const char* teamFile);
static const char* UI_SelectedMap(int index, int* actual);
static int UI_GetIndexFromSelection(int actual);
static void UI_SiegeClassCnt(int team);

int uiSkinColor = TEAM_FREE;
int uiHoldSkinColor = TEAM_FREE;
// Stores the skin color so that in non-team games, the player screen remembers the team you chose, in case you're coming back from the force powers screen.

static const char* skillLevels[] = {
	"SKILL1", // "Initiate"
	"SKILL2", // "Padawan"
	"SKILL3", // "Jedi"
	"SKILL4", // "Jedi Knight"
	"SKILL5" // "Jedi Master"
};
static const size_t numSkillLevels = ARRAY_LEN(skillLevels);

static const char* gameTypes[] =
{
	"FFA",
	"Holocron",
	"JediMaster",
	"Duel",
	"PowerDuel",
	"SP",
	"Team FFA",
	"Siege",
	"CTF",
	"CTY",
	"MB",
};
static const int numGameTypes = ARRAY_LEN(gameTypes);

static char* netNames[] = {
	"???",
	"UDP",
	NULL
};

static const int numNetNames = ARRAY_LEN(netNames) - 1;

const char* UI_GetStringEdString(const char* refSection, const char* refName);

const char* UI_TeamName(int team)
{
	if (team == TEAM_RED)
		return "RED";
	if (team == TEAM_BLUE)
		return "BLUE";
	if (team == TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

// returns either string or NULL for OOR...
//
static const char* GetCRDelineatedString(const char* psStripFileRef, const char* psStripStringRef, int iIndex)
{
	static char sTemp[256];
	const char* psList = UI_GetStringEdString(psStripFileRef, psStripStringRef);

	while (iIndex--)
	{
		psList = strchr(psList, '\n');
		if (!psList)
		{
			return NULL; // OOR
		}
		psList++;
	}

	Q_strncpyz(sTemp, psList, sizeof sTemp);
	char* p = strchr(sTemp, '\n');
	if (p)
	{
		*p = '\0';
	}

	return sTemp;
}

static const char* GetMonthAbbrevString(int iMonth)
{
	const char* p = GetCRDelineatedString("MD_MP_INGAME", "MONTHS", iMonth);

	return p ? p : "Jan"; // sanity
}

#define UIAS_LOCAL				0
#define UIAS_GLOBAL1			1
#define UIAS_GLOBAL2			2
#define UIAS_GLOBAL3			3
#define UIAS_GLOBAL4			4
#define UIAS_GLOBAL5			5
#define UIAS_FAVORITES			6

// Convert ui's net source to AS_* used by trap calls.
static int UI_SourceForLAN(void)
{
	switch (ui_netSource.integer)
	{
	default:
	case UIAS_LOCAL:
		return AS_LOCAL;
	case UIAS_GLOBAL1:
	case UIAS_GLOBAL2:
	case UIAS_GLOBAL3:
	case UIAS_GLOBAL4:
	case UIAS_GLOBAL5:
		return AS_GLOBAL;
	case UIAS_FAVORITES:
		return AS_FAVORITES;
	}
}

static const int numNetSources = 7; // now hard-entered in StringEd file
static const char* GetNetSourceString(int iSource)
{
	static char result[256] = { 0 };

	Q_strncpyz(result, GetCRDelineatedString("MD_MP_INGAME", "NET_SOURCES", UI_SourceForLAN()), sizeof result);

	if (iSource >= UIAS_GLOBAL1 && iSource <= UIAS_GLOBAL5)
	{
		Q_strcat(result, sizeof result, va(" %d", iSource));
	}

	return result;
}

static qboolean UI_InDatapad(void);

int MenuFontToHandle(int i_menu_font)
{
	// SP's datapad menus mean SP's fonts (its numbers are the order ui/main.menu registers them in). MP's font 2 is the big
	// albertus_bold, which MP's own menus draw at a scale of 0.14: at SP's 1.0 it filled the screen (2026-12-22)
	if (UI_InDatapad())
	{
		static const char* const names[] = { "ergoec", "aurabesh", "ergoec", "anewhope", "arialnb", "albertus_bold" };

		return trap->R_RegisterFont(names[i_menu_font > 0 && i_menu_font < (int)ARRAY_LEN(names) ? i_menu_font : 0]);
	}

	switch (i_menu_font)
	{
	case 1: return uiInfo.uiDC.Assets.qhSmallFont;
	case 2: return uiInfo.uiDC.Assets.qhMediumFont;
	case 3: return uiInfo.uiDC.Assets.qhBigFont;
	case 4: return uiInfo.uiDC.Assets.qhSmall2Font;
	default:;
	}

	return uiInfo.uiDC.Assets.qhMediumFont; // 0;
}

static void Text_Paint(float x, float y, float scale, vec4_t color, const char* text, float adjust, int iMaxPixelWidth, int style,
	int i_menu_font)
{
	int iStyleOR = 0;

	const int iFontIndex = MenuFontToHandle(i_menu_font);
	//
	// kludge.. convert JK2 menu styles to SOF2 printstring ctrl codes...
	//
	switch (style)
	{
	case ITEM_TEXTSTYLE_NORMAL: iStyleOR = 0;
		break; // JK2 normal text
	case ITEM_TEXTSTYLE_BLINK: iStyleOR = STYLE_BLINK;
		break; // JK2 fast blinking
	case ITEM_TEXTSTYLE_PULSE: iStyleOR = STYLE_BLINK;
		break; // JK2 slow pulsing
	case ITEM_TEXTSTYLE_SHADOWED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_OUTLINED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_OUTLINESHADOWED: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	case ITEM_TEXTSTYLE_SHADOWEDMORE: iStyleOR = (int)STYLE_DROPSHADOW;
		break; // JK2 drop shadow
	default:;
	}

	trap->R_Font_DrawString(x, // int ox
		y, // int oy
		text, // const char *text
		color, // paletteRGBA_c c
		iStyleOR | iFontIndex, // const int iFontHandle
		!iMaxPixelWidth ? -1 : iMaxPixelWidth, // iCharLimit (-1 = none)
		scale // const float scale = 1.0f
	);
}

static void Text_PaintWithCursor(float x, float y, float scale, vec4_t color, const char* text, int cursorPos, char cursor,
	int iMaxPixelWidth, int style, int i_menu_font)
{
	Text_Paint(x, y, scale, color, text, 0, iMaxPixelWidth, style, i_menu_font);

	// now print the cursor as well...  (excuse the braces, it's for porting C++ to C)
	//
	{
		char sTemp[1024] = { 0 };
		int iCopyCount = iMaxPixelWidth > 0 ? Q_min((int)strlen(text), iMaxPixelWidth) : (int)strlen(text);
#endif

		iCopyCount = Q_min(iCopyCount, cursorPos);
		iCopyCount = Q_min(iCopyCount, (int)sizeof(sTemp) - 1); // leave room for '\0'

#ifdef SP_GAME
		// Copy substring safely
		Q_strncpyz(sTemp, text, iCopyCount + 1);

		// Measure pixel width of substring
		const int iNextXpos = ui.R_Font_StrLenPixels(sTemp, iFontIndex, scale);

		// Draw the blinking cursor at the computed position
		Text_Paint(x + iNextXpos,
			y,
			scale,
			color,
			va("%c", cursor),
			iMaxPixelWidth,
			style | ITEM_TEXTSTYLE_BLINK,
			iFontIndex);
}
#else
		// copy text into temp buffer for pixel measure...
		//
		if (iCopyCount < 0)
		{
			iCopyCount = 0; // the cursor is before the part of the text that is shown: the copy ran over the end and crashed
		}
		strncpy(sTemp, text, iCopyCount);
		sTemp[iCopyCount] = '\0';

		{
			const int iFontIndex = MenuFontToHandle(i_menu_font);
			const int iNextXpos = trap->R_Font_StrLenPixels(sTemp, iFontIndex, scale);

			Text_Paint(x + iNextXpos, y, scale, color, va("%c", cursor), 0, iMaxPixelWidth, style | ITEM_TEXTSTYLE_BLINK,
				i_menu_font);
		}
}
}
#endif

#ifdef SP_GAME
static const char* UI_FeederItemText(const float feederID, const int index, const int column, qhandle_t* handle)
{
	*handle = -1;

	if (feederID == FEEDER_SAVEGAMES)
	{
		if (column == 0)
		{
			return s_savedata[index].currentSaveFileComments;
		}
		return s_savedata[index].currentSaveFileDateTimeString;
	}
	if (feederID == FEEDER_MOVES)
	{
		return datapadMoveData[uiInfo.movesTitleIndex][index].title;
	}
	if (feederID == FEEDER_MOVES_TITLES)
	{
		return datapadMoveTitleData[index];
	}
	if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			return uiInfo.playerSpecies[index].Name;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		return SE_GetLanguageName(index);
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].
				name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].
				name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			*handle = ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name;
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			*handle = ui.R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader;
		}
	}
	else if (feederID == FEEDER_MODS)
	{
		if (index >= 0 && index < uiInfo.modCount)
		{
			if (uiInfo.modList[index].modDescr && *uiInfo.modList[index].modDescr)
			{
				return uiInfo.modList[index].modDescr;
			}
			return uiInfo.modList[index].mod_name;
		}
	}
#ifdef NEW_FEEDER
	else if (feederID == FEEDER_MD_FACTION)
	{
		if (index >= 0 && index < TOTAL_ERAS)
		{
			return eraNames[index];
		}
	}
#endif
	else if (feederID == FEEDER_DUEL_MAPS)
	{
		if (index >= 0 && index < NO_OF_DUEL_MAPS)
		{
			return duelMaps[index].duelMapName;
		}
	}
	else if (feederID == FEEDER_SINGLE_SABER_HILTS)
	{
		if (index >= 0 && index < NO_OF_SINGLE_SABER_HILTS)
		{
			return singleSaberHilts[index].singleSaberHiltName;
		}
	}
	else if (feederID == FEEDER_STAFF_SABER_HILTS)
	{
		if (index >= 0 && index < NO_OF_STAFF_SABER_HILTS)
		{
			return staffSaberHilts[index].staffSaberHiltName;
		}
	}

	return "";
}

#ifdef NEW_FEEDER
static qhandle_t UI_FeederItemImage(const float feederID, int index)
#else
static qhandle_t UI_FeederItemImage(const float feederID, const int index)
#endif
{
	if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			return ui.R_RegisterShaderNoMip(va("models/players/%s/icon_%s.jpg",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name));
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			return ui.R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
		}
	}
#ifdef NEW_FEEDER
	else if ((feederID == FEEDER_MD_MODELS) || (feederID == FEEDER_MD_VARIANTS))
	{
		int actual = 0;
		int start = eraIndex[uiEra];
		int end = eraIndex[uiEra + 1];

		if (feederID == FEEDER_MD_MODELS)
			MD_UI_SelectedTeamHead_SubDivs(index, &actual);
		else
			MD_UI_SelectedTeamHead(index, &actual);
		index = actual;

		if (feederID == FEEDER_MD_VARIANTS)
		{
			int i = 1;
			for (i = 1; i < NO_OF_MD_MODELS; i++) {
				if (!charMD[uiModelIndex + i].isSubDiv)
					break;
			}

			start = uiModelIndex;
			end = uiModelIndex + i;

			index += uiModelIndex - eraIndex[uiEra];
		}

		if (index >= start && index < end)
		{
			if (!mdHeadIcons[index])
				mdHeadIcons[index] = ui.R_RegisterShaderNoMip(va("gfx/menus/charactermenuicons/%s", ((!strcmp(charMD[index].icon, "")) ? charMD[index].npc : charMD[index].icon)));//(va("models/players/%s/%s", charMD[index].model, charMD[index].icon));

			return mdHeadIcons[index];
		}
	}
#endif
	return 0;
}

/*
=================
CreateNextSaveName
=================
*/
static int CreateNextSaveName(char* fileName)
{
	// Loop through all the save games and look for the first open name
	for (int i = 0; i < MAX_SAVELOADFILES; i++)
	{
		if (com_outcast && com_outcast->integer == 0) //playing academy
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "MovieDuels_%02d", i);
		}
		else if (com_outcast && com_outcast->integer == 1) //playing outcast
		{
			Com_sprintf(fileName, MAX_SAVELOADNAME, "MovieDuels_Outcast_%02d", i);
		}

		if (!ui.SG_GetSaveGameComment(fileName, nullptr, nullptr))
		{
			return qtrue;
		}
	}

	return qfalse;
}
#else
// maxX param is initially an X limit, but is also used as feedback. 0 = text was clipped to fit within, else maxX = next pos
//
static void Text_Paint_Limit(float* maxX, float x, float y, float scale, vec4_t color, const char* text, float adjust,
	int limit, int i_menu_font)
{
	// this is kinda dirty, but...
	//
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	const int iPixelLen = trap->R_Font_StrLenPixels(text, iFontIndex, scale);
	if (x + iPixelLen > *maxX)
	{
		// whole text won't fit, so we need to print just the amount that does...
		//  Ok, this is slow and tacky, but only called occasionally, and it works...
		//
		char sTemp[4096] = { 0 }; // lazy assumption
		const char* psText = text;
		char* psOut = &sTemp[0];
		char* psOutLastGood = psOut;

		while (*psText && x + trap->R_Font_StrLenPixels(sTemp, iFontIndex, scale) <= *maxX
			&& psOut < &sTemp[sizeof sTemp - 1])
		{
			int iAdvanceCount = 0;
			psOutLastGood = psOut;

			const unsigned int uiLetter = trap->R_AnyLanguage_ReadCharFromString(psText, &iAdvanceCount, NULL);
			psText += iAdvanceCount;

			if (uiLetter > 255)
			{
				*psOut++ = uiLetter >> 8;
				*psOut++ = uiLetter & 0xFF;
			}
			else
			{
				*psOut++ = uiLetter & 0xFF;
			}
		}
		*psOutLastGood = '\0';

		*maxX = 0; // feedback
		Text_Paint(x, y, scale, color, sTemp, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
	else
	{
		// whole text fits fine, so print it all...
		//
		*maxX = x + iPixelLen; // feedback the next position, as the caller expects
		Text_Paint(x, y, scale, color, text, adjust, limit, ITEM_TEXTSTYLE_NORMAL, i_menu_font);
	}
}

static void UI_LoadNonIngame(void)
{
	const char* menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/MovieDuels-MP-Menus.txt";
	}
	UI_LoadMenus(menuSet, qfalse);
	uiInfo.inGameLoad = qfalse;
}

/*
===============
UI_BuildPlayerList
===============
*/
static void UI_BuildPlayerList(void)
{
	uiClientState_t cs = { 0 };
	int n = 0;
	char info[MAX_INFO_STRING] = { 0 };

	trap->GetClientState(&cs);
	trap->GetConfigString(CS_PLAYERS + cs.clientNum, info, MAX_INFO_STRING);
	uiInfo.playerNumber = cs.clientNum;
	uiInfo.teamLeader = atoi(Info_ValueForKey(info, "tl"));
	const int team = atoi(Info_ValueForKey(info, "t"));
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);
	const int count = atoi(Info_ValueForKey(info, "sv_maxclients"));
	uiInfo.playerCount = 0;
	uiInfo.myTeamCount = 0;
	int playerTeamNumber = 0;
	for (n = 0; n < count; n++)
	{
		trap->GetConfigString(CS_PLAYERS + n, info, MAX_INFO_STRING);

		if (info[0])
		{
			Q_strncpyz(uiInfo.playerNames[uiInfo.playerCount], Info_ValueForKey(info, "n"), MAX_NETNAME);
			Q_StripColor(uiInfo.playerNames[uiInfo.playerCount]);
			uiInfo.playerIndexes[uiInfo.playerCount] = n;
			uiInfo.playerCount++;
			const int team2 = atoi(Info_ValueForKey(info, "t"));
			if (team2 == team && n != uiInfo.playerNumber)
			{
				Q_strncpyz(uiInfo.teamNames[uiInfo.myTeamCount], Info_ValueForKey(info, "n"), MAX_NETNAME);
				Q_StripColor(uiInfo.teamNames[uiInfo.myTeamCount]);
				uiInfo.teamclientNums[uiInfo.myTeamCount] = n;
				if (uiInfo.playerNumber == n)
				{
					playerTeamNumber = uiInfo.myTeamCount;
				}
				uiInfo.myTeamCount++;
			}
		}
	}

	if (!uiInfo.teamLeader)
	{
		trap->Cvar_Set("cg_selectedPlayer", va("%d", playerTeamNumber));
	}

	n = trap->Cvar_VariableValue("cg_selectedPlayer");
	if (n < 0 || n > uiInfo.myTeamCount)
	{
		n = 0;
	}

	if (n < uiInfo.myTeamCount)
	{
		trap->Cvar_Set("cg_selectedPlayerName", uiInfo.teamNames[n]);
	}
	else
	{
		trap->Cvar_Set("cg_selectedPlayerName", "Everyone");
	}

	if (!team || team == TEAM_SPECTATOR || !uiInfo.teamLeader)
	{
		n = uiInfo.myTeamCount;
		trap->Cvar_Set("cg_selectedPlayer", va("%d", n));
		trap->Cvar_Set("cg_selectedPlayerName", "N/A");
	}
}

void UI_ParseMenu(const char* menuFile);

static void UI_LoadSingleMenuFile(const char* menuFile)
{
	//load in a single menu file
	trap->PC_LoadGlobalDefines("ui/MD_MP/menudef.h"); //Load globaldefines for parsing.
	UI_ParseMenu(menuFile);
	trap->PC_RemoveAllGlobalDefines(); //Close globaldefines.
}

// a SOLO cutscene skip runs the game fast (g_ICARUScb.c G_CameraSkip: timescale above 1 until the cutscene's camera
// goes off). The in-game menu pauses a solo game, so the camera could not go off and the game stayed fast behind the
// menu - its videos (gfx/menus/tutorial) ran fast too, and the engine's video player crashed (Jace 2026-12-19,
// kejim_post). So a menu that pauses the game puts it back to normal speed; the skipped cutscene goes on unseen and
// unheard at normal speed when the game goes on. Only in a game on this machine (a remote server's timescale is its own)
static void UI_PauseNormalSpeed(void)
{
	if (trap->Cvar_VariableValue("sv_running") && trap->Cvar_VariableValue("timescale") > 1.0f)
	{
		trap->Cvar_Set("timescale", "1");
	}
}

/*
-------------------------
The datapad (the missions' objective list) closes on its own key, as SP's (Jace 2026-12-22; SP: ui_shared.cpp
Menu_HandleKey). The key only counts when it is pressed while the menu is open and then let go: held down it repeats, and
would close the menu it has just opened, or open it again.
-------------------------
*/
static qboolean ui_datapadKeyReady; // the key that opened it was let go
static qboolean ui_datapadKeyDown; // ... and pressed again

static qboolean UI_IsDatapadKey(int key)
{
	char bind[256] = { 0 };

	if (key & K_CHAR_FLAG || key < 0 || key >= MAX_KEYS)
	{
		return qfalse;
	}
	if (key >= 'a' && key <= 'z')
	{
		key += 'A' - 'a'; // (binds are kept on the capital)
	}
	trap->Key_GetBindingBuf(key, bind, sizeof bind);
	return !Q_stricmp(bind, "datapad") || !Q_stricmp(bind, "missionobjectives") ? qtrue : qfalse;
}

// SP's datapad (2026-12-22): its five menus, SP's own files
static qboolean UI_InDatapad(void)
{
	const menuDef_t* menu = Menu_GetFocused();

	return menu && menu->window.name && !Q_stricmpn(menu->window.name, "datapad", 7) ? qtrue : qfalse;
}

// the moves page: the datapad's, or the rules menu's
static menuDef_t* UI_MovesMenu(void)
{
	return Menus_FindByName(UI_InDatapad() ? "datapadMovesMenu" : "rulesMenu_moves");
}

static void UI_DatapadLoad(const char* menuFile, const char* menuName)
{
	fileHandle_t f = 0;

	if (menuName && Menus_FindByName(menuName) || trap->FS_Open(menuFile, &f, FS_READ) <= 0)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		return; // it is loaded, or not there
	}
	trap->FS_Close(f);
	UI_LoadSingleMenuFile(menuFile);
}

// opens SP's datapad: on the new force power, else on the mission page (SP ui_main.cpp UI_DataPadMenu). qfalse: SP's menus
// are not there
static qboolean UI_DatapadOpen(void)
{
	static const char* const pages[][2] = {
		{ "ui/datapadmission.menu", "datapadMissionMenu" },
		{ "ui/datapadweapons.menu", "datapadWeaponsMenu" },
		{ "ui/datapadinventory.menu", "datapadInventoryMenu" },
		{ "ui/datapadforcepowers.menu", "datapadForcePowersMenu" },
		{ "ui/datapadmoves.menu", "datapadMovesMenu" },
	};

	if (!trap->CG_DrawDataPad)
	{
		return qfalse;
	}
	for (int i = 0; i < (int)ARRAY_LEN(pages); i++)
	{
		menuDef_t* menu = NULL;

		UI_DatapadLoad(pages[i][0], pages[i][1]);
		menu = Menus_FindByName(pages[i][1]);
		if (menu)
		{
			// SP's files have "visible 1": just loaded they are all open at once, and the hidden moves page took the mouse
			// (crash 2026-12-22). Only the page activated below is open
			menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
			// SP's numbers for the lists of the moves page are MP's for the player's torso and leg skins
			for (int k = 0; k < menu->itemCount; k++)
			{
				if (menu->items[k]->special == 21)
				{
					menu->items[k]->special = FEEDER_MOVES;
				}
				else if (menu->items[k]->special == 22)
				{
					menu->items[k]->special = FEEDER_MOVES_TITLES;
				}
			}
			menu->fullScreen = qfalse; // (the client hardly runs the cgame behind a full screen menu; its black covers all)
		}
	}
	if (!Menus_FindByName("datapadMissionMenu"))
	{
		return qfalse;
	}
	// a SOLO game stops meanwhile, as SP's
	UI_PauseNormalSpeed();
	trap->Cvar_Set("cl_paused", "1");
	if (trap->Cvar_VariableValue("cg_updatedDataPadForcePower1") && Menus_FindByName("datapadForcePowersMenu"))
	{
		Menus_ActivateByName("datapadForcePowersMenu");
	}
	else
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	return qtrue;
}

static void UI_DatapadClose(void)
{
	trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
	trap->Key_ClearStates();
	trap->Cvar_Set("cl_paused", "0");
	Menus_CloseAll();
	// what was new was seen
	trap->Cvar_Set("cg_updatedDataPadForcePower1", "0");
	trap->Cvar_Set("cg_updatedDataPadForcePower2", "0");
	trap->Cvar_Set("cg_updatedDataPadForcePower3", "0");
	trap->Cvar_Set("cg_updatedDataPadObjective", "0");
}

static void UI_DatapadOpened(void)
{
	ui_datapadKeyReady = qtrue;
	ui_datapadKeyDown = qfalse;
	for (int i = 0; i < MAX_KEYS; i++)
	{
		if (trap->Key_IsDown(i) && UI_IsDatapadKey(i))
		{
			ui_datapadKeyReady = qfalse;
			break;
		}
	}
}

// qtrue: it was the datapad's key in the datapad
static qboolean UI_DatapadKey(const int key, const qboolean down)
{
	const menuDef_t* menu = Menu_GetFocused();

	if (!menu || !menu->window.name)
	{
		return qfalse;
	}
	if (UI_InDatapad() && key == A_ESCAPE)
	{
		if (down)
		{
			trap->S_StartLocalSound(trap->S_RegisterSound("sound/interface/esc.wav"), CHAN_LOCAL_SOUND);
			UI_DatapadClose();
		}
		return qtrue;
	}
	if (!UI_InDatapad() && !Q_stristr(menu->window.name, "/missionobjectives") || !UI_IsDatapadKey(key))
	{
		return qfalse;
	}
	if (down)
	{
		if (ui_datapadKeyReady)
		{
			ui_datapadKeyDown = qtrue;
		}
	}
	else if (ui_datapadKeyDown)
	{
		// as the menu's own onESC (uiScript closeingame)
		ui_datapadKeyDown = qfalse;
		trap->S_StartLocalSound(trap->S_RegisterSound("sound/interface/button1.wav"), CHAN_LOCAL_SOUND);
		UI_DatapadClose();
	}
	else
	{
		ui_datapadKeyReady = qtrue;
	}
	return qtrue;
}

static void UI_SetActiveMenu(uiMenuCommand_t menu)
{
	// this should be the ONLY way the menu system is brought up
	// enusure minumum menu data is cached
	if (Menu_Count() > 0)
	{
		char buf[256] = { 0 };
		vec3_t v = { 0 };
		v[0] = v[1] = v[2] = 0;
		switch (menu)
		{
		case UIMENU_NONE:
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
			Menus_CloseAll();

			return;
		case UIMENU_MAIN:
		{
			trap->Key_SetCatcher(KEYCATCH_UI);
			if (uiInfo.inGameLoad)
				UI_LoadNonIngame();

			Menus_CloseAll();
			Menus_ActivateByName("main");
			trap->Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);

			if (buf[0])
			{
				if (!ui_singlePlayerActive.integer)
				{
					Menus_ActivateByName("error_popmenu");
				}
				else
				{
					trap->Cvar_Set("com_errorMessage", "");
				}
			}
			return;
		}

		case UIMENU_TEAM:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_ActivateByName("team");
			return;
		case UIMENU_POSTGAME:
			trap->Key_SetCatcher(KEYCATCH_UI);
			if (uiInfo.inGameLoad)
				UI_LoadNonIngame();
			Menus_CloseAll();
			Menus_ActivateByName("endofgame");
			return;
		case UIMENU_INGAME:
			UI_PauseNormalSpeed();
			trap->Cvar_Set("cl_paused", "1");
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			Menus_ActivateByName("ingame");
			return;
		case UIMENU_PLAYERCONFIG:
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			// the same stack as Escape -> PROFILE: the in-game bar (ingame.menu) behind, the player page on top with the
			// focus; on its own the player page left a gap where the bar goes (DH 2026-10-13)
			Menus_ActivateByName("ingame");
			Menus_ActivateByName("ingame_player");
			UpdateForceUsed();
			return;
		case UIMENU_PLAYERFORCE:
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			Menus_CloseAll();
			Menus_ActivateByName("ingame_playerforce");
			UpdateForceUsed();
			return;
		case UIMENU_SIEGEMESSAGE:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("siege_popmenu");
			return;
		case UIMENU_SIEGEOBJECTIVES:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_siegeobjectives");
			return;
		case UIMENU_VOICECHAT:
			// trap->Cvar_Set( "cl_paused", "1" );
			// No chatin non-siege games.

			if (trap->Cvar_VariableValue("g_gametype") < GT_TEAM)
			{
				return;
			}

			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_voicechat");
			return;
		case UIMENU_CLOSEALL:
			Menus_CloseAll();
			return;
		case UIMENU_CLASSSEL:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_siegeclass");
			return;
		case UIMENU_BRIEFING:
			trap->Cvar_VariableStringBuffer("ui_menubrief", buf, sizeof buf);
			UI_DatapadOpened(); // (before Key_SetCatcher: it forgets which keys are held)
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			if (Q_stristr(buf, "/missionobjectives") && UI_DatapadOpen())
			{
				return; // SP's datapad
			}
			if (!Menus_ActivateByName(buf))
			{
				//menu not loaded.  Try loading a .menu with the same name as this menu.
				UI_LoadSingleMenuFile(va("ui/%s.menu", buf));
				Menus_ActivateByName(buf);
			}
			return;
		case UIMENU_ADMIN:
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("ingame_admin");
			return;
		}
	}
}

int frameCount = 0;
int startTime;

static void UI_BuildPlayerList();
char parsedFPMessage[1024];

extern int FPMessageTime;

void Text_PaintCenter(float x, float y, float scale, vec4_t color, const char* text, float adjust, int i_menu_font);

const char* UI_GetStringEdString(const char* refSection, const char* refName)
{
	static char text[1024] = { 0 };

	trap->SE_GetStringTextString(va("%s_%s", refSection, refName), text, sizeof text);
	return text;
}

static void UI_SetColor(const float* rgba)
{
	trap->R_SetColor(rgba);
}

/*
=================
_UI_Shutdown
=================
*/
void UI_CleanupGhoul2(void);
void UI_FreeAllSpecies(void);

char* defaultMenu = NULL;

static char* GetMenuBuffer(const char* filename)
{
	fileHandle_t f = 0;
	static char buf[MAX_MENUFILE];

	const int len = trap->FS_Open(filename, &f, FS_READ);
	if (!f)
	{
		trap->Print(S_COLOR_RED "menu file not found: %s, using default\n", filename);
		return defaultMenu;
	}
	if (len >= MAX_MENUFILE)
	{
		trap->Print(S_COLOR_RED "menu file too large: %s is %i, max allowed is %i\n", filename, len, MAX_MENUFILE);
		trap->FS_Close(f);
		return defaultMenu;
	}

	trap->FS_Read(buf, len, f);
	buf[len] = 0;
	trap->FS_Close(f);
	return buf;
}

typedef struct {
	const char* tokenName;      // keyword in .menu/.cfg
	char** stringTarget;   // pointer to the char* that stores the path
	qhandle_t* shaderTarget;   // pointer to the qhandle_t that stores the shader
} cursorAssetDef_t;

static cursorAssetDef_t cursorAssets[] = {
	{ "cursor",            &uiInfo.uiDC.Assets.cursorStr,            &uiInfo.uiDC.Assets.cursor },
	{ "cursor_anakin",     &uiInfo.uiDC.Assets.cursor_anakinStr,     &uiInfo.uiDC.Assets.cursor_anakin },
	{ "cursor_jk",         &uiInfo.uiDC.Assets.cursor_jkStr,         &uiInfo.uiDC.Assets.cursor_jk },
	{ "cursor_katarn",     &uiInfo.uiDC.Assets.cursor_katarnStr,     &uiInfo.uiDC.Assets.cursor_katarn },
	{ "cursor_kylo",       &uiInfo.uiDC.Assets.cursor_kyloStr,       &uiInfo.uiDC.Assets.cursor_kylo },
	{ "cursor_luke",       &uiInfo.uiDC.Assets.cursor_lukeStr,       &uiInfo.uiDC.Assets.cursor_luke },
	{ "cursor_obiwan",     &uiInfo.uiDC.Assets.cursor_obiwanStr,     &uiInfo.uiDC.Assets.cursor_obiwan },
	{ "cursor_oldrepublic",&uiInfo.uiDC.Assets.cursor_oldrepublicStr,&uiInfo.uiDC.Assets.cursor_oldrepublic },
	{ "cursor_quigon",     &uiInfo.uiDC.Assets.cursor_quigonStr,     &uiInfo.uiDC.Assets.cursor_quigon },
	{ "cursor_rey",        &uiInfo.uiDC.Assets.cursor_reyStr,        &uiInfo.uiDC.Assets.cursor_rey },
	{ "cursor_vader",      &uiInfo.uiDC.Assets.cursor_vaderStr,      &uiInfo.uiDC.Assets.cursor_vader },
	{ "cursor_windu",      &uiInfo.uiDC.Assets.cursor_winduStr,      &uiInfo.uiDC.Assets.cursor_windu }
};

char sAll[15] = { 0 };
char sJediAcademy[30] = { 0 };

static const char* UI_FilterDir(int value)
{
	if (value <= 0 || value > uiInfo.modCount)
	{
		return "";
	}

	return uiInfo.modList[value - 1].modName;
}

static const char* handicapValues[] = {
	"None", "95", "90", "85", "80", "75", "70", "65", "60", "55", "50", "45", "40", "35", "30", "25", "20", "15", "10",
	"5",NULL
};

static void UI_DrawHandicap(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	const int h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
	const int i = 20 - h / 5;

	Text_Paint(rect->x, rect->y, scale, color, handicapValues[i], 0, 0, textStyle, i_menu_font);
}

static void UI_DrawClanName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("ui_teamName"), 0, 0, textStyle, i_menu_font);
}

static void UI_SetCapFragLimits(qboolean uiVars)
{
	const int cap = 5;
	const int frag = 10;

	if (uiVars)
	{
		trap->Cvar_Set("ui_captureLimit", va("%d", cap));
		trap->Cvar_Set("ui_fragLimit", va("%d", frag));
	}
	else
	{
		trap->Cvar_Set("capturelimit", va("%d", cap));
		trap->Cvar_Set("fraglimit", va("%d", frag));
	}
}

static const char* UI_GetGameTypeName(int gtEnum)
{
	switch (gtEnum)
	{
	case GT_FFA:
		return UI_GetStringEdString("MENUS", "FREE_FOR_ALL"); //"Free For All";
	case GT_HOLOCRON:
		return UI_GetStringEdString("MENUS", "HOLOCRON_FFA"); //"Holocron FFA";
	case GT_JEDIMASTER:
		return UI_GetStringEdString("MD_MENU_MP", "JEDIMASTER"); //"Jedi Master";??
	case GT_SINGLE_PLAYER:
		return UI_GetStringEdString("MD_MENU_MP", "COOP"); //"Team FFA";
	case GT_DUEL:
		return UI_GetStringEdString("MENUS", "DUEL"); //"Team FFA";
	case GT_POWERDUEL:
		return UI_GetStringEdString("MENUS", "POWERDUEL"); //"Team FFA";
	case GT_TEAM:
		return UI_GetStringEdString("MENUS", "TEAM_FFA"); //"Team FFA";
	case GT_SIEGE:
		return UI_GetStringEdString("MENUS", "SIEGE"); //"Siege";
	case GT_CTF:
		return UI_GetStringEdString("MENUS", "CAPTURE_THE_FLAG"); //"Capture the Flag";
	case GT_CTY:
		return UI_GetStringEdString("MENUS", "CAPTURE_THE_YSALIMARI"); //"Capture the Ysalamiri";
	default:;
	}
	return UI_GetStringEdString("MENUS", "SAGA"); //"Team FFA";
}

// ui_gameType assumes gametype 0 is -1 ALL and will not show
static void UI_DrawGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_GetGameTypeName(uiInfo.gameTypes[ui_gametype.integer].gtEnum), 0, 0,
		textStyle, i_menu_font);
}

static void UI_DrawNetGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int gt = ui_netGametype.integer;

	// Clamp to valid range so the analyzer can see it's safe
	if (gt < 0 || gt >= uiInfo.numGameTypes)
	{
		gt = 0;
		trap->Cvar_Set("ui_netGametype", "0");
		trap->Cvar_Update(&ui_netGametype);
		trap->Cvar_Set("ui_actualNetGametype", "0");
		trap->Cvar_Update(&ui_actualNetGametype);
	}

	Text_Paint(
		rect->x,
		rect->y,
		scale,
		color,
		UI_GetGameTypeName(uiInfo.gameTypes[gt].gtEnum),
		0,
		0,
		textStyle,
		i_menu_font
	);
}

static void UI_DrawAutoSwitch(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	const int switchVal = trap->Cvar_VariableValue("cg_autoswitch");
	const char* switchString = "AUTOSWITCH1";

	switch (switchVal)
	{
	case 2:
		switchString = "AUTOSWITCH2";
		break;
	case 3:
		switchString = "AUTOSWITCH3";
		break;
	case 0:
		switchString = "AUTOSWITCH0";
		break;
	default:
		break;
	}

	const char* stripString = UI_GetStringEdString("MD_MP_INGAME", (char*)switchString);

	if (stripString)
	{
		Text_Paint(rect->x, rect->y, scale, color, stripString, 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawJoinGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int gt = ui_joinGametype.integer;

	// Clamp to valid range so the analyzer can verify safety
	if (gt < 0 || gt >= uiInfo.numJoinGameTypes)
	{
		gt = 0;
		trap->Cvar_Set("ui_joinGametype", "0");
		trap->Cvar_Update(&ui_joinGametype);
	}

	Text_Paint(
		rect->x,
		rect->y,
		scale,
		color,
		UI_GetGameTypeName(uiInfo.joinGameTypes[gt].gtEnum),
		0,
		0,
		textStyle,
		i_menu_font
	);
}

static int UI_TeamIndexFromName(const char* name)
{
	if (name && *name)
	{
		for (int i = 0; i < uiInfo.teamCount; i++)
		{
			if (Q_stricmp(name, uiInfo.teamList[i].teamName) == 0)
			{
				return i;
			}
		}
	}

	return 0;
}

static void UI_DrawClanLogo(rectDef_t* rect, float scale, vec4_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		trap->R_SetColor(color);

		if (uiInfo.teamList[i].teamIcon == -1)
		{
			uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
			uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(
				va("%s_metal", uiInfo.teamList[i].imageName));
			uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
		}

		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
		trap->R_SetColor(NULL);
	}
}

static void UI_DrawClanCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		if (uiInfo.teamList[i].cinematic >= -2)
		{
			if (uiInfo.teamList[i].cinematic == -1)
			{
				uiInfo.teamList[i].cinematic = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.teamList[i].imageName), 0, 0,
					0, 0, CIN_loop | CIN_silent);
			}
			if (uiInfo.teamList[i].cinematic >= 0)
			{
				trap->CIN_RunCinematic(uiInfo.teamList[i].cinematic);
				trap->CIN_SetExtents(uiInfo.teamList[i].cinematic, rect->x, rect->y, rect->w, rect->h);
				trap->CIN_DrawCinematic(uiInfo.teamList[i].cinematic);
			}
			else
			{
				trap->R_SetColor(color);
				UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
				trap->R_SetColor(NULL);
				uiInfo.teamList[i].cinematic = -2;
			}
		}
		else
		{
			trap->R_SetColor(color);
			UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
			trap->R_SetColor(NULL);
		}
	}
}

static void UI_DrawPreviewCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	if (uiInfo.previewMovie > -2)
	{
		uiInfo.previewMovie = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.movieList[uiInfo.movieIndex]), 0, 0, 0, 0,
			CIN_loop | CIN_silent);
		if (uiInfo.previewMovie >= 0)
		{
			trap->CIN_RunCinematic(uiInfo.previewMovie);
			trap->CIN_SetExtents(uiInfo.previewMovie, rect->x, rect->y, rect->w, rect->h);
			trap->CIN_DrawCinematic(uiInfo.previewMovie);
		}
		else
		{
			uiInfo.previewMovie = -2;
		}
	}
}

static void UI_DrawSkill(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("g_spSkill");
	if (i < 1 || i > numSkillLevels)
	{
		i = 1;
	}
	Text_Paint(rect->x, rect->y, scale, color, (char*)UI_GetStringEdString("MD_MP_INGAME", (char*)skillLevels[i - 1]), 0,
		0, textStyle, i_menu_font);
}

static void UI_DrawGenericNum(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int type, int i_menu_font)
{
	char s[256] = { 0 };

	int i = val;
	if (i < min || i > max)
	{
		i = min;
	}

	Com_sprintf(s, sizeof s, "%i\0", val);
	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawForceMastery(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	int i = val;
	if (i < min)
	{
		i = min;
	}
	if (i > max)
	{
		i = max;
	}

	const char* s = (char*)UI_GetStringEdString("MD_MP_INGAME", forceMasteryLevels[i]);
	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawSkinColor(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };

	switch (val)
	{
	case TEAM_RED:
		trap->SE_GetStringTextString("MENUS_TEAM_RED", s, sizeof s);
		break;
	case TEAM_BLUE:
		trap->SE_GetStringTextString("MENUS_TEAM_BLUE", s, sizeof s);
		break;
	default:
		trap->SE_GetStringTextString("MENUS_DEFAULT", s, sizeof s);
		break;
	}

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawForceSide(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };
	menuDef_t* menu = NULL;

	char info[MAX_INFO_VALUE] = { 0 };

	info[0] = '\0';
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	if (atoi(Info_ValueForKey(info, "g_forceBasedTeams")))
	{
		switch ((int)trap->Cvar_VariableValue("ui_myteam"))
		{
		case TEAM_RED:
			uiForceSide = FORCE_DARKSIDE;
			color[0] = 0.2f;
			color[1] = 0.2f;
			color[2] = 0.2f;
			break;
		case TEAM_BLUE:
			uiForceSide = FORCE_LIGHTSIDE;
			color[0] = 0.2f;
			color[1] = 0.2f;
			color[2] = 0.2f;
			break;
		default:
			break;
		}
	}

	if (val == FORCE_LIGHTSIDE)
	{
		trap->SE_GetStringTextString("MENUS_FORCEDESC_LIGHT", s, sizeof s);
		menu = Menus_FindByName("forcealloc");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qtrue);
			Menu_ShowItemByName(menu, "darkpowers", qfalse);
			Menu_ShowItemByName(menu, "darkpowers_team", qfalse);

			Menu_ShowItemByName(menu, "lightpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
		// both force menus (the normal one and the MovieDuels character force menu)
		UI_ForceMenusShowItem("lightpowers", qtrue);
		UI_ForceMenusShowItem("darkpowers", qfalse);
		UI_ForceMenusShowItem("darkpowers_team", qfalse);
		UI_ForceMenusShowItem("lightpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
	}
	else
	{
		trap->SE_GetStringTextString("MENUS_FORCEDESC_DARK", s, sizeof s);
		menu = Menus_FindByName("forcealloc");
		if (menu)
		{
			Menu_ShowItemByName(menu, "lightpowers", qfalse);
			Menu_ShowItemByName(menu, "lightpowers_team", qfalse);
			Menu_ShowItemByName(menu, "darkpowers", qtrue);

			Menu_ShowItemByName(menu, "darkpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
		}
		// both force menus (the normal one and the MovieDuels character force menu)
		UI_ForceMenusShowItem("lightpowers", qfalse);
		UI_ForceMenusShowItem("lightpowers_team", qfalse);
		UI_ForceMenusShowItem("darkpowers", qtrue);
		UI_ForceMenusShowItem("darkpowers_team", qtrue); //(ui_gameType.integer >= GT_TEAM));
	}

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static qboolean UI_HasSetSaberOnly(const char* info, const int gametype)
{
	int i = 0;
	int wDisable = 0;

	if (gametype == GT_JEDIMASTER)
	{
		//set to 0
		return qfalse;
	}

	if (gametype == GT_DUEL || gametype == GT_POWERDUEL)
	{
		wDisable = atoi(Info_ValueForKey(info, "g_duelWeaponDisable"));
	}
	else
	{
		wDisable = atoi(Info_ValueForKey(info, "g_weaponDisable"));
	}

	while (i < WP_NUM_OWNABLE_WEAPONS)
	{
		if (!(WP_MASK_HAS(wDisable, i)) &&
			i != WP_SABER && i != WP_NONE)
		{
			return qfalse;
		}

		i++;
	}

	return qtrue;
}

static qboolean UI_AllForceDisabled(int force)
{
	if (force)
	{
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (!(force & 1 << i))
			{
				return qfalse;
			}
		}

		return qtrue;
	}

	return qfalse;
}

qboolean UI_TrueJediEnabled(void)
{
	char info[MAX_INFO_STRING] = { 0 };
	int trueJedi = 0;

	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	//already have serverinfo at this point for stuff below. Don't bother trying to use ui_forcePowerDisable.
	const int disabledForce = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));
	const qboolean allForceDisabled = UI_AllForceDisabled(disabledForce);
	const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));
	const qboolean saberOnly = UI_HasSetSaberOnly(info, gametype);

	if (gametype == GT_HOLOCRON
		|| gametype == GT_JEDIMASTER
		|| saberOnly
		|| allForceDisabled)
	{
		trueJedi = 0;
	}
	else
	{
		trueJedi = atoi(Info_ValueForKey(info, "g_jediVmerc"));
	}
	return trueJedi != 0;
}

static void UI_DrawJediNonJedi(rectDef_t* rect, float scale, vec4_t color, int textStyle, int val, int min, int max,
	int i_menu_font)
{
	char s[256] = { 0 };

	char info[MAX_INFO_VALUE] = { 0 };

	int i = val;
	if (i < min || i > max)
	{
		i = min;
	}

	info[0] = '\0';
	trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

	if (!UI_TrueJediEnabled())
	{
		//true jedi mode is not on, do not draw this button type
		return;
	}

	if (val == FORCE_NONJEDI)
		trap->SE_GetStringTextString("MENUS_NO", s, sizeof s);
	else
		trap->SE_GetStringTextString("MENUS_YES", s, sizeof s);

	Text_Paint(rect->x, rect->y, scale, color, s, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawTeamName(rectDef_t* rect, float scale, vec4_t color, qboolean blue, int textStyle, int i_menu_font)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString(blue ? "ui_blueTeam" : "ui_redTeam"));
	if (i >= 0 && i < uiInfo.teamCount)
	{
		Text_Paint(rect->x, rect->y, scale, color, va("%s: %s", blue ? "Blue" : "Red", uiInfo.teamList[i].teamName),
			0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawTeamMember(rectDef_t* rect, float scale, vec4_t color, qboolean blue, int num, int textStyle,
	int i_menu_font)
{
	// 0 - None
	// 1 - Human
	// 2..NumCharacters - Bot
	int value = trap->Cvar_VariableValue(va(blue ? "ui_blueteam%i" : "ui_redteam%i", num));
	const char* text = NULL;
	const int maxcl = trap->Cvar_VariableValue("sv_maxClients");
	vec4_t finalColor = { 0 };
	int numval = num;

	numval *= 2;

	if (blue)
	{
		numval -= 1;
	}

	finalColor[0] = color[0];
	finalColor[1] = color[1];
	finalColor[2] = color[2];
	finalColor[3] = color[3];

	if (numval > maxcl)
	{
		finalColor[0] *= 0.5;
		finalColor[1] *= 0.5;
		finalColor[2] *= 0.5;

		value = -1;
	}

	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
	{
		if (value > 1)
		{
			value = 1;
		}
	}

	if (value <= 1)
	{
		if (value == -1)
		{
			text = UI_GetStringEdString("MENUS", "CLOSED");
		}
		else
		{
			text = UI_GetStringEdString("MENUS", "HUMAN");
		}
	}
	else
	{
		value -= 2;
		if (value >= UI_GetNumBots())
		{
			value = 1;
		}
		text = UI_GetBotNameByNumber(value);
	}

	Text_Paint(rect->x, rect->y, scale, finalColor, text, 0, 0, textStyle, i_menu_font);
}

int SCREENSHOT_TOTAL = -1;
int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;
static char* UI_GetCurrentLevelshot(void);

static void UI_DrawMapPreview(rectDef_t* rect, float scale, vec4_t color, qboolean net)
{
	int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map < 0 || map > uiInfo.mapCount)
	{
		if (net)
		{
			trap->Cvar_Set("ui_currentNetMap", "0");
			trap->Cvar_Update(&ui_currentNetMap);
		}
		else
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
		}
		map = 0;
	}

	if (uiInfo.mapList[map].levelShot == -1)
	{
		uiInfo.mapList[map].levelShot = trap->R_RegisterShaderNoMip(uiInfo.mapList[map].imageName);
	}

	if (uiInfo.mapList[map].levelShot > 0)
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.mapList[map].levelShot);
	}
	else
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, trap->R_RegisterShaderNoMip(UI_GetCurrentLevelshot()));
	}
}

static void UI_DrawMapCinematic(rectDef_t* rect, float scale, vec4_t color, qboolean net)
{
	int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map < 0 || map > uiInfo.mapCount)
	{
		if (net)
		{
			trap->Cvar_Set("ui_currentNetMap", "0");
			trap->Cvar_Update(&ui_currentNetMap);
		}
		else
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
		}
		map = 0;
	}

	if (uiInfo.mapList[map].cinematic >= -1)
	{
		if (uiInfo.mapList[map].cinematic == -1)
		{
			uiInfo.mapList[map].cinematic = trap->CIN_PlayCinematic(va("%s.roq", uiInfo.mapList[map].mapLoadName), 0, 0,
				0, 0, CIN_loop | CIN_silent);
		}
		if (uiInfo.mapList[map].cinematic >= 0)
		{
			trap->CIN_RunCinematic(uiInfo.mapList[map].cinematic);
			trap->CIN_SetExtents(uiInfo.mapList[map].cinematic, rect->x, rect->y, rect->w, rect->h);
			trap->CIN_DrawCinematic(uiInfo.mapList[map].cinematic);
		}
		else
		{
			uiInfo.mapList[map].cinematic = -2;
		}
	}
	else
	{
		UI_DrawMapPreview(rect, scale, color, net);
	}
}

static void UI_SetForceDisabled(int force)
{
	int i = 0;

	if (force != 0)
	{
		while (i < NUM_FORCE_POWERS)
		{
			if ((force & (1 << i)) != 0)
			{
				// Mark this power as disabled
				uiForcePowersDisabled[i] = qtrue;

				// ------------------------------------------------------------
				// No free powers at all — including FP_LEVITATION.
				// Only Saber Offense/Defense keep Raven's special-case behaviour.
				// ------------------------------------------------------------
				if (i == FP_SABER_OFFENSE)
				{
					uiForcePowersRank[i] = 3;   // Raven behaviour preserved
				}
				else if (i == FP_SABER_DEFENSE)
				{
					uiForcePowersRank[i] = 3;   // Raven behaviour preserved
				}
				else
				{
					uiForcePowersRank[i] = 0;   // Everything else becomes 0
				}
			}
			else
			{
				// Power is not disabled
				uiForcePowersDisabled[i] = qfalse;
			}

			i++;
		}
	}
	else
	{
		// No powers disabled — clear all flags
		i = 0;
		while (i < NUM_FORCE_POWERS)
		{
			uiForcePowersDisabled[i] = qfalse;
			i++;
		}
	}
}

// The game type on create server has changed - make the HUMAN/BOTS fields active
static void UpdateBotButtons(void)
{
	menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return;
	}

	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE
		|| uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER && !trap->Cvar_VariableValue("g_missionBots"))
	{
		// (Missions with g_missionBots 0: humans only - 2026-11-25)
		Menu_ShowItemByName(menu, "humanbotfield", qfalse);
		Menu_ShowItemByName(menu, "humanbotnonfield", qtrue);
	}
	else
	{
		Menu_ShowItemByName(menu, "humanbotfield", qtrue);
		Menu_ShowItemByName(menu, "humanbotnonfield", qfalse);
	}
}

static void UpdateForceStatus(void)
{
	menuDef_t* menu = Menus_FindByName("ingame_player");
	if (menu)
	{
		char info[MAX_INFO_STRING] = { 0 };

		trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

		//already have serverinfo at this point for stuff below. Don't bother trying to use ui_forcePowerDisable.
		const int disabledForce = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));
		const qboolean allForceDisabled = UI_AllForceDisabled(disabledForce);
		const qboolean trueJedi = UI_TrueJediEnabled();

		if (!trueJedi || allForceDisabled)
		{
			Menu_ShowItemByName(menu, "jedinonjedi", qfalse);
		}
		else
		{
			Menu_ShowItemByName(menu, "jedinonjedi", qtrue);
		}
		if (allForceDisabled == qtrue || trueJedi && uiJediNonJedi == FORCE_NONJEDI)
		{
			// No force stuff
			Menu_ShowItemByName(menu, "noforce", qtrue);
			Menu_ShowItemByName(menu, "yesforce", qfalse);
			// We don't want the saber explanation to say "configure saber attack 1" since we can't.
			Menu_ShowItemByName(menu, "sabernoneconfigme", qfalse);
		}
		else
		{
			UI_SetForceDisabled(disabledForce);
			Menu_ShowItemByName(menu, "noforce", qfalse);
			Menu_ShowItemByName(menu, "yesforce", qtrue);
		}

		//Moved this to happen after it's done with force power disabling stuff
		if (uiForcePowersRank[FP_SABER_OFFENSE] > 0 || ui_freeSaber.integer)
		{
			// Show lightsaber stuff.
			Menu_ShowItemByName(menu, "nosaber", qfalse);
			Menu_ShowItemByName(menu, "yessaber", qtrue);
		}
		else
		{
			Menu_ShowItemByName(menu, "nosaber", qtrue);
			Menu_ShowItemByName(menu, "yessaber", qfalse);
		}

		// The leftmost button should be "apply" unless you are in spectator, where you can join any team.
		if ((int)trap->Cvar_VariableValue("ui_myteam") != TEAM_SPECTATOR)
		{
			Menu_ShowItemByName(menu, "playerapply", qtrue);
			Menu_ShowItemByName(menu, "playerforcejoin", qfalse);
			Menu_ShowItemByName(menu, "playerforcered", qtrue);
			Menu_ShowItemByName(menu, "playerforceblue", qtrue);
			Menu_ShowItemByName(menu, "playerforcespectate", qtrue);
		}
		else
		{
			// Set or reset buttons based on choices
			if (atoi(Info_ValueForKey(info, "g_gametype")) >= GT_TEAM)
			{
				// This is a team-based game.
				Menu_ShowItemByName(menu, "playerforcespectate", qtrue);

				// This is disabled, always show both sides from spectator.
				Menu_ShowItemByName(menu, "playerforcered", qtrue);
				Menu_ShowItemByName(menu, "playerforceblue", qtrue);
			}
			else
			{
				Menu_ShowItemByName(menu, "playerforcered", qfalse);
				Menu_ShowItemByName(menu, "playerforceblue", qfalse);
			}

			Menu_ShowItemByName(menu, "playerapply", qfalse);
			Menu_ShowItemByName(menu, "playerforcejoin", qtrue);
			Menu_ShowItemByName(menu, "playerforcespectate", qtrue);
		}
	}

	if (!UI_TrueJediEnabled())
	{
		// Take the current team and force a skin color based on it.
		char info[MAX_INFO_STRING] = { 0 };

		trap->GetConfigString(CS_SERVERINFO, info, sizeof info);

		const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));

		if (gametype == GT_SINGLE_PLAYER)
		{
			//even thou players are on a team for CoOp, they act like they're not
			uiSkinColor = uiHoldSkinColor;
		}
		else
		{
			switch ((int)trap->Cvar_VariableValue("ui_myteam"))
			{
			case TEAM_RED:
				uiSkinColor = TEAM_RED;
				break;
			case TEAM_BLUE:
				uiSkinColor = TEAM_BLUE;
				break;
			default:
				if (gametype >= GT_TEAM)
				{
					uiSkinColor = TEAM_FREE;
				}
				else // A bit of a hack so non-team games will remember which skin set you chose in the player menu
				{
					uiSkinColor = uiHoldSkinColor;
				}
				break;
			}
		}
	}
}

static void UI_DrawNetSource(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (ui_netSource.integer < 0 || ui_netSource.integer >= numNetSources)
	{
		trap->Cvar_Set("ui_netSource", "0");
		trap->Cvar_Update(&ui_netSource);
	}

	trap->SE_GetStringTextString("MENUS_SOURCE", holdSPString, sizeof holdSPString);
	Text_Paint(rect->x, rect->y, scale, color, va("%s %s", holdSPString,
		GetNetSourceString(ui_netSource.integer)), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawNetMapPreview(rectDef_t* rect, float scale, vec4_t color)
{
	if (uiInfo.serverStatus.currentServerPreview > 0)
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.serverStatus.currentServerPreview);
	}
	else
	{
		UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, trap->R_RegisterShaderNoMip(UI_GetCurrentLevelshot()));
	}
}

static void UI_DrawNetMapCinematic(rectDef_t* rect, float scale, vec4_t color)
{
	if (ui_currentNetMap.integer < 0 || ui_currentNetMap.integer > uiInfo.mapCount)
	{
		trap->Cvar_Set("ui_currentNetMap", "0");
		trap->Cvar_Update(&ui_currentNetMap);
	}

	if (uiInfo.serverStatus.currentServerCinematic >= 0)
	{
		trap->CIN_RunCinematic(uiInfo.serverStatus.currentServerCinematic);
		trap->CIN_SetExtents(uiInfo.serverStatus.currentServerCinematic, rect->x, rect->y, rect->w, rect->h);
		trap->CIN_DrawCinematic(uiInfo.serverStatus.currentServerCinematic);
	}
	else
	{
		UI_DrawNetMapPreview(rect, scale, color);
	}
}

static void UI_DrawNetFilter(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	// Load the localized "Game:" label
	trap->SE_GetStringTextString("MENUS_GAME", holdSPString, sizeof holdSPString);

	//Only show MovieDuels as the filter option, since that's the only one that works for MP
	const char* fixedGameName = "MovieDuels";  //SERVER FILTER

	Text_Paint(
		rect->x,
		rect->y,
		scale,
		color,
		va("%s %s", holdSPString, fixedGameName),
		0,
		0,
		textStyle,
		i_menu_font
	);
}

//static void UI_DrawNetFilter(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
//{
//	trap->SE_GetStringTextString("MENUS_GAME", holdSPString, sizeof holdSPString);
//
//	Text_Paint(rect->x, rect->y, scale, color,
//		va("%s %s", holdSPString, UI_FilterDescription(ui_serverFilterType.integer)), 0, 0, textStyle,
//		i_menu_font);
//}

static void UI_DrawTier(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	Text_Paint(rect->x, rect->y, scale, color, va("Tier: %s", uiInfo.tierList[i].tierName), 0, 0, textStyle, i_menu_font);
}

static void UI_DrawTierMap(rectDef_t* rect, int index)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}

	if (uiInfo.tierList[i].mapHandles[index] == -1)
	{
		uiInfo.tierList[i].mapHandles[index] = trap->R_RegisterShaderNoMip(
			va("levelshots/%s", uiInfo.tierList[i].maps[index]));
	}

	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.tierList[i].mapHandles[index]);
}

static const char* UI_EnglishMapName(const char* map)
{
	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (Q_stricmp(map, uiInfo.mapList[i].mapLoadName) == 0)
		{
			return uiInfo.mapList[i].mapName;
		}
	}
	return "";
}

static void UI_DrawTierMapName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	int j = trap->Cvar_VariableValue("ui_currentMap");
	if (j < 0 || j >= MAPS_PER_TIER)
	{
		j = 0;
	}

	Text_Paint(rect->x, rect->y, scale, color, UI_EnglishMapName(uiInfo.tierList[i].maps[j]), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawTierGameType(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int i = trap->Cvar_VariableValue("ui_currentTier");
	if (i < 0 || i >= uiInfo.tierCount)
	{
		i = 0;
	}
	int j = trap->Cvar_VariableValue("ui_currentMap");
	if (j < 0 || j >= MAPS_PER_TIER)
	{
		j = 0;
	}

	Text_Paint(rect->x, rect->y, scale, color, uiInfo.gameTypes[uiInfo.tierList[i].gameTypes[j]].gameType, 0, 0,
		textStyle, i_menu_font);
}

static const char* UI_AIFromName(const char* name)
{
	for (int j = 0; j < uiInfo.aliasCount; j++)
	{
		if (Q_stricmp(uiInfo.aliasList[j].name, name) == 0)
		{
			return uiInfo.aliasList[j].ai;
		}
	}
	return "_humanoid";
}

static void UI_NextOpponent(void)
{
	int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	const int j = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	i++;
	if (i >= uiInfo.teamCount)
	{
		i = 0;
	}
	if (i == j)
	{
		i++;
		if (i >= uiInfo.teamCount)
		{
			i = 0;
		}
	}
	trap->Cvar_Set("ui_opponentName", uiInfo.teamList[i].teamName);
}

static void UI_PriorOpponent(void)
{
	int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	const int j = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	i--;
	if (i < 0)
	{
		i = uiInfo.teamCount - 1;
	}
	if (i == j)
	{
		i--;
		if (i < 0)
		{
			i = uiInfo.teamCount - 1;
		}
	}
	trap->Cvar_Set("ui_opponentName", uiInfo.teamList[i].teamName);
}

static void UI_DrawPlayerLogo(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
	trap->R_SetColor(NULL);
}

static void UI_DrawPlayerLogoMetal(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
	trap->R_SetColor(NULL);
}

static void UI_DrawPlayerLogoName(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Name);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogo(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogoMetal(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Metal);
	trap->R_SetColor(NULL);
}

static void UI_DrawOpponentLogoName(rectDef_t* rect, vec3_t color)
{
	const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));
	if (uiInfo.teamList[i].teamIcon == -1)
	{
		uiInfo.teamList[i].teamIcon = trap->R_RegisterShaderNoMip(uiInfo.teamList[i].imageName);
		uiInfo.teamList[i].teamIcon_Metal = trap->R_RegisterShaderNoMip(va("%s_metal", uiInfo.teamList[i].imageName));
		uiInfo.teamList[i].teamIcon_Name = trap->R_RegisterShaderNoMip(va("%s_name", uiInfo.teamList[i].imageName));
	}

	trap->R_SetColor(color);
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.teamList[i].teamIcon_Name);
	trap->R_SetColor(NULL);
}

static void UI_DrawAllMapsSelection(rectDef_t* rect, float scale, vec4_t color, int textStyle, qboolean net,
	int i_menu_font)
{
	const int map = net ? ui_currentNetMap.integer : ui_currentMap.integer;
	if (map >= 0 && map < uiInfo.mapCount)
	{
		Text_Paint(rect->x, rect->y, scale, color, uiInfo.mapList[map].mapName, 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawOpponentName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("ui_opponentName"), 0, 0, textStyle, i_menu_font);
}
static int Text_Width(const char* text, float scale, int i_menu_font);

static int UI_OwnerDrawWidth(int ownerDraw, float scale)
{
	int i = 0;
	int h = 0;
	int value = 0;
	int findex = 0;
	int iUse = 0;
	const char* text = NULL;
	const char* s = NULL;

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
		i = 20 - h / 5;
		s = handicapValues[i];
		break;
	case UI_SKIN_COLOR:
		switch (uiSkinColor)
		{
		case TEAM_RED:
			s = (char*)UI_GetStringEdString("MENUS", "TEAM_RED");
			break;
		case TEAM_BLUE:
			s = (char*)UI_GetStringEdString("MENUS", "TEAM_BLUE");
			break;
		default:
			s = (char*)UI_GetStringEdString("MENUS", "DEFAULT");
			break;
		}
		break;
	case UI_FORCE_SIDE:
		i = uiForceSide;
		if (i < 1 || i > 2)
		{
			i = 1;
		}

		if (i == FORCE_LIGHTSIDE)
		{
			s = (char*)UI_GetStringEdString("MENUS", "FORCEDESC_LIGHT");
		}
		else
		{
			s = (char*)UI_GetStringEdString("MENUS", "FORCEDESC_DARK");
		}
		break;
	case UI_JEDI_NONJEDI:
		i = uiJediNonJedi;
		if (i < 0 || i > 1)
		{
			i = 0;
		}

		if (i == FORCE_NONJEDI)
		{
			s = (char*)UI_GetStringEdString("MENUS", "NO");
		}
		else
		{
			s = (char*)UI_GetStringEdString("MENUS", "YES");
		}
		break;
	case UI_FORCE_RANK:
		i = uiForceRank;
		if (i < 1 || i > MAX_FORCE_RANK)
		{
			i = 1;
		}

		s = (char*)UI_GetStringEdString("MD_MP_INGAME", forceMasteryLevels[i]);
		break;
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		i = uiForcePowersRank[findex];

		if (i < 0 || i > NUM_FORCE_POWER_LEVELS - 1)
		{
			i = 0;
		}

		s = va("%i", uiForcePowersRank[findex]);
		break;
	case UI_CLANNAME:
		s = UI_Cvar_VariableString("ui_teamName");
		break;
	case UI_GAMETYPE:
		s = uiInfo.gameTypes[ui_gametype.integer].gameType;
		break;
	case UI_SKILL:
		i = trap->Cvar_VariableValue("g_spSkill");
		if (i < 1 || i > numSkillLevels)
		{
			i = 1;
		}
		s = (char*)UI_GetStringEdString("MD_MP_INGAME", (char*)skillLevels[i - 1]);
		break;
	case UI_BLUETEAMNAME:
		i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_blueTeam"));
		if (i >= 0 && i < uiInfo.teamCount)
		{
			s = va("%s: %s", (char*)UI_GetStringEdString("MENUS", "TEAM_BLUE"), uiInfo.teamList[i].teamName);
		}
		break;
	case UI_REDTEAMNAME:
		i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_redTeam"));
		if (i >= 0 && i < uiInfo.teamCount)
		{
			s = va("%s: %s", (char*)UI_GetStringEdString("MENUS", "TEAM_RED"), uiInfo.teamList[i].teamName);
		}
		break;
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		value = trap->Cvar_VariableValue(va("ui_blueteam%i", iUse));
		if (value <= 1)
		{
			text = "Human";
		}
		else
		{
			value -= 2;
			if (value >= uiInfo.aliasCount)
			{
				value = 1;
			}
			text = uiInfo.aliasList[value].name;
		}
		s = va("%i. %s", iUse, text);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		value = trap->Cvar_VariableValue(va("ui_redteam%i", iUse));
		if (value <= 1)
		{
			text = "Human";
		}
		else
		{
			value -= 2;
			if (value >= uiInfo.aliasCount)
			{
				value = 1;
			}
			text = uiInfo.aliasList[value].name;
		}
		s = va("%i. %s", iUse, text);
		break;
	case UI_NETSOURCE:
		if (ui_netSource.integer < 0 || ui_netSource.integer >= numNetSources)
		{
			trap->Cvar_Set("ui_netSource", "0");
			trap->Cvar_Update(&ui_netSource);
		}
		trap->SE_GetStringTextString("MENUS_SOURCE", holdSPString, sizeof holdSPString);
		s = va("%s %s", holdSPString, GetNetSourceString(ui_netSource.integer));
		break;
	case UI_NETFILTER:
		trap->SE_GetStringTextString("MENUS_GAME", holdSPString, sizeof holdSPString);

		//Only show MovieDuels as the filter option, since that's the only one that works for MP
		s = va("%s %s", holdSPString, "MovieDuels"); //SERVER FILTER
		break;
	case UI_TIER:
		break;
	case UI_TIER_MAPNAME:
		break;
	case UI_TIER_GAMETYPE:
		break;
	case UI_ALLMAPS_SELECTION:
		break;
	case UI_OPPONENT_NAME:
		break;
	case UI_KEYBINDSTATUS:
		if (Display_KeyBindPending())
		{
			s = UI_GetStringEdString("MD_MP_INGAME", "WAITING_FOR_NEW_KEY");
		}
		else
		{
		}
		break;
	case UI_SERVERREFRESHDATE:
		s = UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer));
		break;
	default:
		break;
	}

	if (s)
	{
		return Text_Width(s, scale, 0);
	}
	return 0;
}

static void UI_DrawBotName(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	int value = uiInfo.botIndex;
	if (value >= UI_GetNumBots())
	{
		value = 0;
	}
	const char* text = UI_GetBotNameByNumber(value);
	Text_Paint(rect->x, rect->y, scale, color, text, 0, 0, textStyle, i_menu_font);
}

static void UI_DrawBotSkill(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.skillIndex >= 0 && uiInfo.skillIndex < numSkillLevels)
	{
		Text_Paint(rect->x, rect->y, scale, color,
			(char*)UI_GetStringEdString("MD_MP_INGAME", (char*)skillLevels[uiInfo.skillIndex]), 0, 0, textStyle,
			i_menu_font);
	}
}

static void UI_DrawRedBlue(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER)
	{
		//print different team names for CoOp
		Text_Paint(rect->x, rect->y, scale, color,
			uiInfo.redBlue == 2
			? UI_GetStringEdString("MD_MENU_MP", "PLAYERTEAM")
			: UI_GetStringEdString("MD_MENU_MP", "ENEMYTEAM"), 0, 0, textStyle, i_menu_font);
	}
	else
	{
		Text_Paint(rect->x, rect->y, scale, color,
			uiInfo.redBlue == 1
			? UI_GetStringEdString("MD_MP_INGAME", "RED")
			: uiInfo.redBlue == 2
			? UI_GetStringEdString("MD_MP_INGAME", "BLUE")
			: "Auto (faction)", 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawSelectedPlayer(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
	{
		uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
		UI_BuildPlayerList();
	}
	Text_Paint(rect->x, rect->y, scale, color, UI_Cvar_VariableString("cg_selectedPlayerName"), 0, 0, textStyle,
		i_menu_font);
}

static void UI_DrawServerRefreshDate(rectDef_t* rect, float scale, vec4_t color, int textStyle, int i_menu_font)
{
	if (uiInfo.serverStatus.refreshActive)
	{
		vec4_t lowLight = { 0 }, newColor = { 0 };
		lowLight[0] = 0.8 * color[0];
		lowLight[1] = 0.8 * color[1];
		lowLight[2] = 0.8 * color[2];
		lowLight[3] = 0.8 * color[3];
		LerpColor(color, lowLight, newColor,
			0.5f + 0.5f * sinf((float)uiInfo.uiDC.realTime / (float)PULSE_DIVISOR));

		trap->SE_GetStringTextString("MD_MP_INGAME_GETTINGINFOFORSERVERS", holdSPString, sizeof holdSPString);
		Text_Paint(rect->x, rect->y, scale, newColor,
			va((char*)holdSPString, trap->LAN_GetServerCount(UI_SourceForLAN())), 0, 0, textStyle, i_menu_font);
	}
	else
	{
		char buff[64] = { 0 };
		Q_strncpyz(buff, UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer)), sizeof buff);
		trap->SE_GetStringTextString("MD_MP_INGAME_SERVER_REFRESHTIME", holdSPString, sizeof holdSPString);

		Text_Paint(rect->x, rect->y, scale, color, va("%s: %s", holdSPString, buff), 0, 0, textStyle, i_menu_font);
	}
}

static void UI_DrawServerMOTD(rectDef_t* rect, float scale, vec4_t color, int i_menu_font)
{
	if (uiInfo.serverStatus.motdLen)
	{
		float maxX = 0.0f;

		if (uiInfo.serverStatus.motdWidth == -1)
		{
			uiInfo.serverStatus.motdWidth = 0;
			uiInfo.serverStatus.motdPaintX = rect->x + 1;
			uiInfo.serverStatus.motdPaintX2 = -1;
		}

		if (uiInfo.serverStatus.motdOffset > uiInfo.serverStatus.motdLen)
		{
			uiInfo.serverStatus.motdOffset = 0;
			uiInfo.serverStatus.motdPaintX = rect->x + 1;
			uiInfo.serverStatus.motdPaintX2 = -1;
		}

		if (uiInfo.uiDC.realTime > uiInfo.serverStatus.motdTime)
		{
			uiInfo.serverStatus.motdTime = uiInfo.uiDC.realTime + 10;
			if (uiInfo.serverStatus.motdPaintX <= rect->x + 2)
			{
				if (uiInfo.serverStatus.motdOffset < uiInfo.serverStatus.motdLen)
				{
					uiInfo.serverStatus.motdPaintX += Text_Width(
						&uiInfo.serverStatus.motd[uiInfo.serverStatus.motdOffset], scale, 1) - 1;
					uiInfo.serverStatus.motdOffset++;
				}
				else
				{
					uiInfo.serverStatus.motdOffset = 0;
					if (uiInfo.serverStatus.motdPaintX2 >= 0)
					{
						uiInfo.serverStatus.motdPaintX = uiInfo.serverStatus.motdPaintX2;
					}
					else
					{
						uiInfo.serverStatus.motdPaintX = rect->x + rect->w - 2;
					}
					uiInfo.serverStatus.motdPaintX2 = -1;
				}
			}
			else
			{
				uiInfo.serverStatus.motdPaintX -= 2;
				if (uiInfo.serverStatus.motdPaintX2 >= 0)
				{
					uiInfo.serverStatus.motdPaintX2 -= 2;
				}
			}
		}

		maxX = rect->x + rect->w - 2;
		Text_Paint_Limit(&maxX, uiInfo.serverStatus.motdPaintX, rect->y + rect->h - 3, scale, color,
			&uiInfo.serverStatus.motd[uiInfo.serverStatus.motdOffset], 0, 0, i_menu_font);
		if (uiInfo.serverStatus.motdPaintX2 >= 0)
		{
			float maxX2 = rect->x + rect->w - 2;
			Text_Paint_Limit(&maxX2, uiInfo.serverStatus.motdPaintX2, rect->y + rect->h - 3, scale, color,
				uiInfo.serverStatus.motd, 0, uiInfo.serverStatus.motdOffset, i_menu_font);
		}
		if (uiInfo.serverStatus.motdOffset && maxX > 0)
		{
			// if we have an offset ( we are skipping the first part of the string ) and we fit the string
			if (uiInfo.serverStatus.motdPaintX2 == -1)
			{
				uiInfo.serverStatus.motdPaintX2 = rect->x + rect->w - 2;
			}
		}
		else
		{
			uiInfo.serverStatus.motdPaintX2 = -1;
		}
	}
}
static void UI_DrawCrosshair(rectDef_t* rect, float scale, vec4_t color);
static void UI_DrawGLInfo(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex);
static void UI_DrawKeyBindStatus(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex);
static void UI_Version(rectDef_t* rect, float scale, vec4_t color, int iFontIndex);

/*
=================
UI_OwnerDraw
=================
*/
// FIXME: table drive
//
static void UI_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw,
	int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader,
	int textStyle, int iFontIndex)
{
	rectDef_t rect = { 0 };
	int findex = 0;
	int drawRank = 0;
	int iUse = 0;

	rect.x = x + text_x;
	rect.y = y + text_y;
	rect.w = w;
	rect.h = h;

	// SP's datapad menus: 203 - 206 are SP's numbers for its pages (other things in MP's own menus)
	if (ownerDraw >= 203 && ownerDraw <= 206 && UI_InDatapad())
	{
		trap->CG_DrawDataPad(ownerDraw - 203);
		return;
	}

	if (UI_Pazaak_OwnerDraw(ownerDraw, x, y, w, h, shader))
	{
		return;
	}

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		UI_DrawHandicap(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_SKIN_COLOR:
		UI_DrawSkinColor(&rect, scale, color, textStyle, uiSkinColor, TEAM_FREE, TEAM_BLUE, iFontIndex);
		break;
	case UI_FORCE_SIDE:
		UI_DrawForceSide(&rect, scale, color, textStyle, uiForceSide, 1, 2, iFontIndex);
		break;
	case UI_JEDI_NONJEDI:
		UI_DrawJediNonJedi(&rect, scale, color, textStyle, uiJediNonJedi, 0, 1, iFontIndex);
		break;
	case UI_FORCE_POINTS:
		UI_DrawGenericNum(&rect, scale, color, textStyle, uiForceAvailable, 1, forceMasteryPoints[MAX_FORCE_RANK],
			ownerDraw, iFontIndex);
		break;
	case UI_FORCE_MASTERY_SET:
		UI_DrawForceMastery(&rect, scale, color, textStyle, uiForceRank, 0, MAX_FORCE_RANK, iFontIndex);
		break;
	case UI_FORCE_RANK:
		UI_DrawForceMastery(&rect, scale, color, textStyle, uiForceRank, 0, MAX_FORCE_RANK, iFontIndex);
		break;
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		if (uiForcePowerDarkLight[findex] && uiForceSide != uiForcePowerDarkLight[findex])
		{
			color[0] *= 0.5;
			color[1] *= 0.5;
			color[2] *= 0.5;
		}
		drawRank = uiForcePowersRank[findex];

		UI_DrawForceStars(&rect, scale, color, textStyle, findex, drawRank, 0, NUM_FORCE_POWER_LEVELS - 1);
		break;
	case UI_EFFECTS:
		break;
	case UI_PLAYERMODEL:
		break;
	case UI_CLANNAME:
		UI_DrawClanName(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_CLANLOGO:
		UI_DrawClanLogo(&rect, scale, color);
		break;
	case UI_CLANCINEMATIC:
		UI_DrawClanCinematic(&rect, scale, color);
		break;
	case UI_PREVIEWCINEMATIC:
		UI_DrawPreviewCinematic(&rect, scale, color);
		break;
	case UI_GAMETYPE:
		UI_DrawGameType(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_NETGAMETYPE:
		UI_DrawNetGameType(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_AUTOSWITCHLIST:
		UI_DrawAutoSwitch(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_JOINGAMETYPE:
		UI_DrawJoinGameType(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_MAPPREVIEW:
		UI_DrawMapPreview(&rect, scale, color, qtrue);
		break;
	case UI_MAP_TIMETOBEAT:
		break;
	case UI_MAPCINEMATIC:
		UI_DrawMapCinematic(&rect, scale, color, qfalse);
		break;
	case UI_STARTMAPCINEMATIC:
		UI_DrawMapCinematic(&rect, scale, color, qtrue);
		break;
	case UI_SKILL:
		UI_DrawSkill(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_TOTALFORCESTARS:
		break;
	case UI_BLUETEAMNAME:
		UI_DrawTeamName(&rect, scale, color, qtrue, textStyle, iFontIndex);
		break;
	case UI_REDTEAMNAME:
		UI_DrawTeamName(&rect, scale, color, qfalse, textStyle, iFontIndex);
		break;
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_DrawTeamMember(&rect, scale, color, qtrue, iUse, textStyle, iFontIndex);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_DrawTeamMember(&rect, scale, color, qfalse, iUse, textStyle, iFontIndex);
		break;
	case UI_NETSOURCE:
		UI_DrawNetSource(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_NETMAPPREVIEW:
		UI_DrawNetMapPreview(&rect, scale, color);
		break;
	case UI_NETMAPCINEMATIC:
		UI_DrawNetMapCinematic(&rect, scale, color);
		break;
	case UI_NETFILTER:
		UI_DrawNetFilter(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_TIER:
		UI_DrawTier(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_OPPONENTMODEL:
		break;
	case UI_TIERMAP1:
		UI_DrawTierMap(&rect, 0);
		break;
	case UI_TIERMAP2:
		UI_DrawTierMap(&rect, 1);
		break;
	case UI_TIERMAP3:
		UI_DrawTierMap(&rect, 2);
		break;
	case UI_PLAYERLOGO:
		UI_DrawPlayerLogo(&rect, color);
		break;
	case UI_PLAYERLOGO_METAL:
		UI_DrawPlayerLogoMetal(&rect, color);
		break;
	case UI_PLAYERLOGO_NAME:
		UI_DrawPlayerLogoName(&rect, color);
		break;
	case UI_OPPONENTLOGO:
		UI_DrawOpponentLogo(&rect, color);
		break;
	case UI_OPPONENTLOGO_METAL:
		UI_DrawOpponentLogoMetal(&rect, color);
		break;
	case UI_OPPONENTLOGO_NAME:
		UI_DrawOpponentLogoName(&rect, color);
		break;
	case UI_TIER_MAPNAME:
		UI_DrawTierMapName(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_TIER_GAMETYPE:
		UI_DrawTierGameType(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_ALLMAPS_SELECTION:
		UI_DrawAllMapsSelection(&rect, scale, color, textStyle, qtrue, iFontIndex);
		break;
	case UI_MAPS_SELECTION:
		UI_DrawAllMapsSelection(&rect, scale, color, textStyle, qfalse, iFontIndex);
		break;
	case UI_OPPONENT_NAME:
		UI_DrawOpponentName(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_BOTNAME:
		UI_DrawBotName(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_BOTSKILL:
		UI_DrawBotSkill(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_REDBLUE:
		UI_DrawRedBlue(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_CROSSHAIR:
		UI_DrawCrosshair(&rect, scale, color);
		break;
	case UI_SELECTEDPLAYER:
		UI_DrawSelectedPlayer(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_SERVERREFRESHDATE:
		UI_DrawServerRefreshDate(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_SERVERMOTD:
		UI_DrawServerMOTD(&rect, scale, color, iFontIndex);
		break;
	case UI_GLINFO:
		UI_DrawGLInfo(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_KEYBINDSTATUS:
		UI_DrawKeyBindStatus(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_VERSION:
		UI_Version(&rect, scale, color, iFontIndex);
		break;
	default:
		break;
	}
}

static qboolean UI_OwnerDrawVisible(int flags)
{
	qboolean vis = qtrue;

	while (flags)
	{
		if (flags & UI_SHOW_FFA)
		{
			if (trap->Cvar_VariableValue("g_gametype") != GT_FFA &&
				trap->Cvar_VariableValue("g_gametype") != GT_HOLOCRON &&
				trap->Cvar_VariableValue("g_gametype") != GT_JEDIMASTER)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_FFA;
		}
		if (flags & UI_SHOW_NOTFFA)
		{
			if (trap->Cvar_VariableValue("g_gametype") == GT_FFA ||
				trap->Cvar_VariableValue("g_gametype") == GT_HOLOCRON ||
				trap->Cvar_VariableValue("g_gametype") != GT_JEDIMASTER)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NOTFFA;
		}
		if (flags & UI_SHOW_LEADER)
		{
			// these need to show when this client can give orders to a player or a group
			if (!uiInfo.teamLeader)
			{
				vis = qfalse;
			}
			else
			{
				// if showing yourself
				if (cg_selectedPlayer.integer < uiInfo.myTeamCount && uiInfo.teamclientNums[cg_selectedPlayer.
					integer] == uiInfo.playerNumber)
				{
					vis = qfalse;
				}
			}
			flags &= ~UI_SHOW_LEADER;
		}
		if (flags & UI_SHOW_NOTLEADER)
		{
			// these need to show when this client is assigning their own status or they are NOT the leader
			if (uiInfo.teamLeader)
			{
				// if not showing yourself
				if (!(cg_selectedPlayer.integer < uiInfo.myTeamCount && uiInfo.teamclientNums[cg_selectedPlayer.
					integer] == uiInfo.playerNumber))
				{
					vis = qfalse;
				}
				// these need to show when this client can give orders to a player or a group
			}
			flags &= ~UI_SHOW_NOTLEADER;
		}
		if (flags & UI_SHOW_FAVORITESERVERS)
		{
			// this assumes you only put this type of display flag on something showing in the proper context
			if (ui_netSource.integer != UIAS_FAVORITES)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_FAVORITESERVERS;
		}
		if (flags & UI_SHOW_NOTFAVORITESERVERS)
		{
			// this assumes you only put this type of display flag on something showing in the proper context
			if (ui_netSource.integer == UIAS_FAVORITES)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NOTFAVORITESERVERS;
		}
		if (flags & UI_SHOW_ANYTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_gametype.integer].gtEnum <= GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_ANYTEAMGAME;
		}
		if (flags & UI_SHOW_ANYNONTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_gametype.integer].gtEnum > GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_ANYNONTEAMGAME;
		}
		if (flags & UI_SHOW_NETANYTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum <= GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NETANYTEAMGAME;
		}
		if (flags & UI_SHOW_NETANYNONTEAMGAME)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum > GT_TEAM)
			{
				vis = qfalse;
			}
			flags &= ~UI_SHOW_NETANYNONTEAMGAME;
		}
		else
		{
			flags = 0;
		}
	}
	return vis;
}

static qboolean UI_Handicap_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int h = Com_Clamp(5, 100, trap->Cvar_VariableValue("handicap"));
		if (key == A_MOUSE2)
		{
			h -= 5;
		}
		else
		{
			h += 5;
		}
		if (h > 100)
		{
			h = 5;
		}
		else if (h < 5)
		{
			h = 100;
		}
		trap->Cvar_Set("handicap", va("%i", h));
		return qtrue;
	}
	return qfalse;
}

extern void Item_RunScript(itemDef_t* item, const char* s); //from ui_shared;

// For hot keys on the chat main menu.
static qboolean UI_Chat_Main_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "attack");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "defend");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "request");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "reply");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "spot");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "tactics");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Attack_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "att_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "att_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "att_03");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Defend_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "def_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "def_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "def_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "def_04");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Request_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "req_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "req_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "req_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "req_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "req_05");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "req_06");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Reply_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "rep_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "rep_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "rep_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "rep_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "rep_05");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Spot_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "spot_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "spot_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "spot_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "spot_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "spot_05");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

// For hot keys on the chat main menu.
static qboolean UI_Chat_Tactical_HandleKey(int key)
{
	itemDef_t* item = NULL;

	const menuDef_t* menu = Menu_GetFocused();

	if (!menu)
	{
		return qfalse;
	}

	if (key == A_1 || key == A_PLING)
	{
		item = Menu_FindItemByName(menu, "tac_01");
	}
	else if (key == A_2 || key == A_AT)
	{
		item = Menu_FindItemByName(menu, "tac_02");
	}
	else if (key == A_3 || key == A_HASH)
	{
		item = Menu_FindItemByName(menu, "tac_03");
	}
	else if (key == A_4 || key == A_STRING)
	{
		item = Menu_FindItemByName(menu, "tac_04");
	}
	else if (key == A_5 || key == A_PERCENT)
	{
		item = Menu_FindItemByName(menu, "tac_05");
	}
	else if (key == A_6 || key == A_CARET)
	{
		item = Menu_FindItemByName(menu, "tac_06");
	}
	else
	{
		return qfalse;
	}

	if (item)
	{
		Item_RunScript(item, item->action);
	}

	return qtrue;
}

static qboolean UI_GameType_HandleKey(int flags, float* special, int key, qboolean resetMap)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		const int oldCount = UI_MapCountByGameType(qtrue);
		int value = ui_gametype.integer;

		// hard coded mess here
		if (key == A_MOUSE2)
		{
			value--;
			if (value == 2)
			{
				value = 1;
			}
			else if (value < 2)
			{
				value = uiInfo.numGameTypes - 1;
			}
		}
		else
		{
			value++;
			if (value >= uiInfo.numGameTypes)
			{
				value = 1;
			}
			else if (value == 2)
			{
				value = 3;
			}
		}

		trap->Cvar_Set("ui_gametype", va("%d", value));
		trap->Cvar_Update(&ui_gametype);
		UI_SetCapFragLimits(qtrue);
		if (resetMap && oldCount != UI_MapCountByGameType(qtrue))
		{
			trap->Cvar_Set("ui_currentMap", "0");
			trap->Cvar_Update(&ui_currentMap);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, 0, NULL);
		}
		return qtrue;
	}
	return qfalse;
}

// If we're in the solo menu, don't let them see siege maps.
static qboolean UI_InSoloMenu(void)
{
	const char* name = "solo_gametypefield";

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return qfalse;
	}

	const itemDef_t* item = Menu_FindItemByName(menu, name);
	if (item)
	{
		return qtrue;
	}

	return qfalse;
}

static qboolean UI_NetGameType_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_netGametype.integer;

		if (key == A_MOUSE2)
		{
			value--;
			if (UI_InSoloMenu())
			{
				if (uiInfo.gameTypes[value].gtEnum == GT_SIEGE)
				{
					value--;
				}
			}
		}
		else
		{
			value++;
			if (UI_InSoloMenu())
			{
				if (uiInfo.gameTypes[value].gtEnum == GT_SIEGE)
				{
					value++;
				}
			}
		}

		if (value < 0)
		{
			value = uiInfo.numGameTypes - 1;
		}
		else if (value >= uiInfo.numGameTypes)
		{
			value = 0;
		}

		trap->Cvar_Set("ui_netGametype", va("%d", value));
		trap->Cvar_Update(&ui_netGametype);
		trap->Cvar_Set("ui_actualNetGametype", va("%d", uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
		trap->Cvar_Update(&ui_actualNetGametype);
		trap->Cvar_Set("ui_currentNetMap", "0");
		trap->Cvar_Update(&ui_currentNetMap);
		UI_MapCountByGameType(qfalse);
		Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, 0, NULL);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_AutoSwitch_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int switchVal = trap->Cvar_VariableValue("cg_autoswitch");

		if (key == A_MOUSE2)
		{
			switchVal--;
		}
		else
		{
			switchVal++;
		}

		if (switchVal < 0)
		{
			switchVal = 2;
		}
		else if (switchVal >= 3)
		{
			switchVal = 0;
		}

		trap->Cvar_Set("cg_autoswitch", va("%i", switchVal));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_JoinGameType_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_joinGametype.integer;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		if (value < 0)
		{
			value = uiInfo.numJoinGameTypes - 1;
		}
		else if (value >= uiInfo.numJoinGameTypes)
		{
			value = 0;
		}

		trap->Cvar_Set("ui_joinGametype", va("%d", value));
		trap->Cvar_Update(&ui_joinGametype);
		UI_BuildServerDisplayList(qtrue);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_Skill_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int i = trap->Cvar_VariableValue("g_spSkill");

		if (key == A_MOUSE2)
		{
			i--;
		}
		else
		{
			i++;
		}

		if (i < 1)
		{
			i = numSkillLevels;
		}
		else if (i > numSkillLevels)
		{
			i = 1;
		}

		trap->Cvar_Set("g_spSkill", va("%i", i));
		trap->Cvar_Update(&g_spSkill);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_TeamName_HandleKey(int flags, float* special, int key, qboolean blue)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int i = UI_TeamIndexFromName(UI_Cvar_VariableString(blue ? "ui_blueTeam" : "ui_redTeam"));

		if (key == A_MOUSE2)
		{
			i--;
		}
		else
		{
			i++;
		}

		if (i >= uiInfo.teamCount)
		{
			i = 0;
		}
		else if (i < 0)
		{
			i = uiInfo.teamCount - 1;
		}

		trap->Cvar_Set(blue ? "ui_blueTeam" : "ui_redTeam", uiInfo.teamList[i].teamName);

		return qtrue;
	}
	return qfalse;
}

static qboolean UI_TeamMember_HandleKey(int flags, float* special, int key, qboolean blue, int num)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		// 0 - None
		// 1 - Human
		// 2..NumCharacters - Bot
		const char* cvar = va(blue ? "ui_blueteam%i" : "ui_redteam%i", num);
		int value = trap->Cvar_VariableValue(cvar);
		const int maxcl = trap->Cvar_VariableValue("sv_maxClients");
		int numval = num;

		numval *= 2;

		if (blue)
		{
			numval -= 1;
		}

		if (numval > maxcl)
		{
			return qfalse;
		}

		if (value < 1)
		{
			value = 1;
		}

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		/*if (ui_actualNetGameType.integer >= GT_TEAM) {
		if (value >= uiInfo.characterCount + 2) {
		value = 0;
		} else if (value < 0) {
		value = uiInfo.characterCount + 2 - 1;
		}
		} else {*/
		if (value >= UI_GetNumBots() + 2)
		{
			value = 1;
		}
		else if (value < 1)
		{
			value = UI_GetNumBots() + 2 - 1;
		}
		//}

		trap->Cvar_Set(cvar, va("%i", value));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_NetSource_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_netSource.integer;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		if (value >= UIAS_GLOBAL1 && value <= UIAS_GLOBAL5)
		{
			while (value >= UIAS_GLOBAL1 && value <= UIAS_GLOBAL5)
			{
				char cvarname[sizeof"sv_master1"] = { 0 };
				char masterstr[2] = { 0 };
				Com_sprintf(cvarname, sizeof cvarname, "sv_master%d", value);
				trap->Cvar_VariableStringBuffer(cvarname, masterstr, sizeof masterstr);
				if (*masterstr)
					break;

				if (key == A_MOUSE2)
				{
					value--;
				}
				else
				{
					value++;
				}
			}
		}

		if (value >= numNetSources)
		{
			value = 0;
		}
		else if (value < 0)
		{
			value = numNetSources - 1;
		}

		trap->Cvar_Set("ui_netSource", va("%d", value));
		trap->Cvar_Update(&ui_netSource);

		UI_BuildServerDisplayList(qtrue);
		if (!(ui_netSource.integer >= UIAS_GLOBAL1 && ui_netSource.integer <= UIAS_GLOBAL5))
		{
			UI_StartServerRefresh(qtrue);
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_NetFilter_HandleKey(int flags, float* special, int key)
{ //SERVER FILTER
	//Only show MovieDuels as the filter option, since that's the only one that works for MP
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = ui_serverFilterType.integer;

		if (key == A_MOUSE2)
		{
			value = 0;
		}
		else
		{
			value = 0;
		}

		trap->Cvar_Set("ui_serverFilterType", va("%d", value));
		trap->Cvar_Update(&ui_serverFilterType);

		UI_BuildServerDisplayList(qtrue);
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_OpponentName_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			UI_PriorOpponent();
		}
		else
		{
			UI_NextOpponent();
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_BotName_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		int value = uiInfo.botIndex;

		if (key == A_MOUSE2)
		{
			value--;
		}
		else
		{
			value++;
		}

		/*
		if (game >= GT_TEAM) {
		if (value >= uiInfo.characterCount + 2) {
		value = 0;
		} else if (value < 0) {
		value = uiInfo.characterCount + 2 - 1;
		}
		} else {
		*/
		if (value >= UI_GetNumBots()/* + 2*/)
		{
			value = 0;
		}
		else if (value < 0)
		{
			value = UI_GetNumBots()/* + 2*/ - 1;
		}
		//}
		uiInfo.botIndex = value;
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_BotSkill_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			uiInfo.skillIndex--;
		}
		else
		{
			uiInfo.skillIndex++;
		}
		if (uiInfo.skillIndex >= numSkillLevels)
		{
			uiInfo.skillIndex = 0;
		}
		else if (uiInfo.skillIndex < 0)
		{
			uiInfo.skillIndex = numSkillLevels - 1;
		}
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_RedBlue_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		uiInfo.redBlue = (uiInfo.redBlue + 1) % 3; // 0 Auto (the bot's faction picks the team), 1 Red, 2 Blue
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_SelectedPlayer_HandleKey(int flags, float* special, int key)
{
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		UI_BuildPlayerList();
		if (!uiInfo.teamLeader)
		{
			return qfalse;
		}
		int selected = trap->Cvar_VariableValue("cg_selectedPlayer");

		if (key == A_MOUSE2)
		{
			selected--;
		}
		else
		{
			selected++;
		}

		if (selected > uiInfo.myTeamCount)
		{
			selected = 0;
		}
		else if (selected < 0)
		{
			selected = uiInfo.myTeamCount;
		}

		if (selected == uiInfo.myTeamCount)
		{
			trap->Cvar_Set("cg_selectedPlayerName", "Everyone");
		}
		else
		{
			trap->Cvar_Set("cg_selectedPlayerName", uiInfo.teamNames[selected]);
		}
		trap->Cvar_Set("cg_selectedPlayer", va("%d", selected));
	}
	return qfalse;
}
static qboolean UI_Crosshair_HandleKey(int flags, float* special, int key);

static qboolean UI_OwnerDrawHandleKey(int ownerDraw, int flags, float* special, int key)
{
	int findex = 0;
	int iUse = 0;

	switch (ownerDraw)
	{
	case UI_HANDICAP:
		return UI_Handicap_HandleKey(flags, special, key);
	case UI_SKIN_COLOR:
		return UI_SkinColor_HandleKey(flags, special, key, uiSkinColor, TEAM_FREE, TEAM_BLUE, ownerDraw);
	case UI_FORCE_SIDE:
		return UI_ForceSide_HandleKey(flags, special, key, uiForceSide, 1, 2, ownerDraw);
	case UI_JEDI_NONJEDI:
		return UI_JediNonJedi_HandleKey(flags, special, key, uiJediNonJedi, 0, 1, ownerDraw);
	case UI_FORCE_MASTERY_SET:
		return UI_ForceMaxRank_HandleKey(flags, special, key, uiForceRank, 1, MAX_FORCE_RANK, ownerDraw);
	case UI_FORCE_RANK:
		break;
	case UI_CHAT_MAIN:
		return UI_Chat_Main_HandleKey(key);
	case UI_CHAT_ATTACK:
		return UI_Chat_Attack_HandleKey(key);
	case UI_CHAT_DEFEND:
		return UI_Chat_Defend_HandleKey(key);
	case UI_CHAT_REQUEST:
		return UI_Chat_Request_HandleKey(key);
	case UI_CHAT_REPLY:
		return UI_Chat_Reply_HandleKey(key);
	case UI_CHAT_SPOT:
		return UI_Chat_Spot_HandleKey(key);
	case UI_CHAT_TACTICAL:
		return UI_Chat_Tactical_HandleKey(key);
	case UI_FORCE_RANK_HEAL:
	case UI_FORCE_RANK_LEVITATION:
	case UI_FORCE_RANK_SPEED:
	case UI_FORCE_RANK_PUSH:
	case UI_FORCE_RANK_PULL:
	case UI_FORCE_RANK_TELEPATHY:
	case UI_FORCE_RANK_GRIP:
	case UI_FORCE_RANK_LIGHTNING:
	case UI_FORCE_RANK_RAGE:
	case UI_FORCE_RANK_PROTECT:
	case UI_FORCE_RANK_ABSORB:
	case UI_FORCE_RANK_TEAM_HEAL:
	case UI_FORCE_RANK_TEAM_FORCE:
	case UI_FORCE_RANK_DRAIN:
	case UI_FORCE_RANK_SEE:
	case UI_FORCE_RANK_SABERATTACK:
	case UI_FORCE_RANK_SABERDEFEND:
	case UI_FORCE_RANK_SABERTHROW:
	case UI_FORCE_RANK_STASIS:
	case UI_FORCE_RANK_DESTRUCTION:
	case UI_FORCE_RANK_GRASP:
	case UI_FORCE_RANK_REPULSE:
	case UI_FORCE_RANK_LIGHTNING_STRIKE:
	case UI_FORCE_RANK_FEAR:
	case UI_FORCE_RANK_DEADLYSIGHT:
	case UI_FORCE_RANK_BLAST:
	case UI_FORCE_RANK_INSANITY:
	case UI_FORCE_RANK_BLINDING:
	case UI_FORCE_RANK_DARK_STASIS:
	case UI_FORCE_RANK_PROJECTION:
		findex = UI_FORCE_RANK_INDEX(ownerDraw);
		//this will give us the index as long as UI_FORCE_RANK is always one below the first force rank index
		return UI_ForcePowerRank_HandleKey(flags, special, key, uiForcePowersRank[findex], 0,
			NUM_FORCE_POWER_LEVELS - 1, ownerDraw);
	case UI_EFFECTS:
		break;
	case UI_GAMETYPE:
		return UI_GameType_HandleKey(flags, special, key, qtrue);
	case UI_NETGAMETYPE:
		return UI_NetGameType_HandleKey(flags, special, key);
	case UI_AUTOSWITCHLIST:
		return UI_AutoSwitch_HandleKey(flags, special, key);
	case UI_JOINGAMETYPE:
		return UI_JoinGameType_HandleKey(flags, special, key);
	case UI_SKILL:
		return UI_Skill_HandleKey(flags, special, key);
	case UI_BLUETEAMNAME:
		return UI_TeamName_HandleKey(flags, special, key, qtrue);
	case UI_REDTEAMNAME:
		return UI_TeamName_HandleKey(flags, special, key, qfalse);
	case UI_BLUETEAM1:
	case UI_BLUETEAM2:
	case UI_BLUETEAM3:
	case UI_BLUETEAM4:
	case UI_BLUETEAM5:
	case UI_BLUETEAM6:
	case UI_BLUETEAM7:
	case UI_BLUETEAM8:
		if (ownerDraw <= UI_BLUETEAM5)
		{
			iUse = ownerDraw - UI_BLUETEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 274; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}

		UI_TeamMember_HandleKey(flags, special, key, qtrue, iUse);
		break;
	case UI_REDTEAM1:
	case UI_REDTEAM2:
	case UI_REDTEAM3:
	case UI_REDTEAM4:
	case UI_REDTEAM5:
	case UI_REDTEAM6:
	case UI_REDTEAM7:
	case UI_REDTEAM8:
		if (ownerDraw <= UI_REDTEAM5)
		{
			iUse = ownerDraw - UI_REDTEAM1 + 1;
		}
		else
		{
			iUse = ownerDraw - 277; //unpleasent hack because I don't want to move up all the UI_BLAHTEAM# defines
		}
		UI_TeamMember_HandleKey(flags, special, key, qfalse, iUse);
		break;
	case UI_NETSOURCE:
		UI_NetSource_HandleKey(flags, special, key);
		break;
	case UI_NETFILTER:
		UI_NetFilter_HandleKey(flags, special, key);
		break;
	case UI_OPPONENT_NAME:
		UI_OpponentName_HandleKey(flags, special, key);
		break;
	case UI_BOTNAME:
		return UI_BotName_HandleKey(flags, special, key);
	case UI_BOTSKILL:
		return UI_BotSkill_HandleKey(flags, special, key);
	case UI_REDBLUE:
		UI_RedBlue_HandleKey(flags, special, key);
		break;
	case UI_CROSSHAIR:
		UI_Crosshair_HandleKey(flags, special, key);
		break;
	case UI_SELECTEDPLAYER:
		UI_SelectedPlayer_HandleKey(flags, special, key);
		break;
	default:
		break;
	}

	return qfalse;
}

/*
=================
UI_ServersQsortCompare
=================
*/
static int QDECL UI_ServersQsortCompare(const void* arg1, const void* arg2)
{
	return trap->LAN_CompareServers(UI_SourceForLAN(), uiInfo.serverStatus.sortKey, uiInfo.serverStatus.sortDir,
		*(int*)arg1, *(int*)arg2);
}

/*
=================
UI_ServersSort
=================
*/
static void UI_ServersSort(int column, qboolean force)
{
	if (!force)
	{
		if (uiInfo.serverStatus.sortKey == column)
		{
			return;
		}
	}

	uiInfo.serverStatus.sortKey = column;
	qsort(&uiInfo.serverStatus.displayServers[0], uiInfo.serverStatus.numDisplayServers, sizeof(int),
		UI_ServersQsortCompare);
}

#define MODSBUFSIZE (MAX_MODS * MAX_QPATH)

/*
===============
UI_LoadMods
===============
*/
static void UI_LoadMods(void)
{
	char dirlist[MODSBUFSIZE] = { 0 };
	char version[MAX_CVAR_VALUE_STRING] = { 0 };

	trap->SE_GetStringTextString("MENUS_ALL", sAll, sizeof sAll);

	// To still display base game with old engine
	Q_strncpyz(version, UI_Cvar_VariableString("version"), sizeof version);
	if (strstr(version, "2026"))
	{
		trap->SE_GetStringTextString("MENUS_JEDI_ACADEMY", sJediAcademy, sizeof sJediAcademy);
		uiInfo.modList[0].modName = String_Alloc("");
		uiInfo.modList[0].modDescr = String_Alloc(sJediAcademy);
		uiInfo.modCount = 1;
	}
	else
		uiInfo.modCount = 0;

	const int numdirs = trap->FS_GetFileList("$modlist", "", dirlist, sizeof dirlist);
	char* dirptr = dirlist;
	for (int i = 0; i < numdirs; i++)
	{
		const int dirlen = strlen(dirptr) + 1;
		const char* descptr = dirptr + dirlen;
		uiInfo.modList[uiInfo.modCount].modName = String_Alloc(dirptr);
		uiInfo.modList[uiInfo.modCount].modDescr = String_Alloc(descptr);
		dirptr += dirlen + strlen(descptr) + 1;
		uiInfo.modCount++;
		if (uiInfo.modCount >= MAX_MODS)
		{
			break;
		}
	}
}

/*
===============
UI_LoadMovies
===============
*/
static void UI_LoadMovies(void)
{
	char movielist[4096] = { 0 };

	uiInfo.movieCount = trap->FS_GetFileList("video", "roq", movielist, 4096);

	if (uiInfo.movieCount)
	{
		if (uiInfo.movieCount > MAX_MOVIES)
		{
			uiInfo.movieCount = MAX_MOVIES;
		}
		char* moviename = movielist;
		for (int i = 0; i < uiInfo.movieCount; i++)
		{
			const int len = strlen(moviename);
			if (!Q_stricmp(moviename + len - 4, ".roq"))
			{
				moviename[len - 4] = '\0';
			}
			Q_strupr(moviename);
			uiInfo.movieList[i] = String_Alloc(moviename);
			moviename += len + 1;
		}
	}
}

/*
===============
UI_LoadDemos
===============
*/
#define MAX_DEMO_FOLDER_DEPTH (8)

typedef struct loadDemoContext_s
{
	int depth;
	qboolean warned;
	char demoList[MAX_DEMOLIST];
	char directoryList[MAX_DEMOLIST];
	char* dirListHead;
} loadDemoContext_t;

static void UI_LoadDemosInDirectory(loadDemoContext_t* ctx, const char* directory)
{
	char demoExt[32] = { 0 };
	int protocol = trap->Cvar_VariableValue("com_protocol");
	int protocolLegacy = trap->Cvar_VariableValue("com_legacyprotocol");

	if (ctx->depth > MAX_DEMO_FOLDER_DEPTH)
	{
		if (!ctx->warned)
		{
			ctx->warned = qtrue;
			Com_Printf(S_COLOR_YELLOW "WARNING: Maximum demo folder depth (%d) was reached.\n",
				MAX_DEMO_FOLDER_DEPTH);
		}

		return;
	}

	ctx->depth++;

	if (!protocol)
		protocol = trap->Cvar_VariableValue("protocol");
	if (protocolLegacy == protocol)
		protocolLegacy = 0;

	Com_sprintf(demoExt, sizeof demoExt, ".%s%d", DEMO_EXTENSION, protocol);

	uiInfo.demoCount += trap->FS_GetFileList(directory, demoExt, ctx->demoList, sizeof ctx->demoList);

	char* demoname = ctx->demoList;

	for (int j = 0; j < 2; j++)
	{
		if (uiInfo.demoCount > MAX_DEMOS)
			uiInfo.demoCount = MAX_DEMOS;

		for (; uiInfo.loadedDemos < uiInfo.demoCount; uiInfo.loadedDemos++)
		{
			char dirPath[MAX_QPATH] = { 0 };

			Q_strncpyz(dirPath, directory + strlen(DEMO_DIRECTORY), sizeof dirPath);
			Q_strcat(dirPath, sizeof dirPath, "/");
			const size_t len = strlen(demoname);
			Com_sprintf(uiInfo.demoList[uiInfo.loadedDemos], sizeof uiInfo.demoList[0], "%s%s", dirPath + 1,
				demoname);
			demoname += len + 1;
		}

		if (!j)
		{
			if (protocolLegacy > 0 && uiInfo.demoCount < MAX_DEMOS)
			{
				Com_sprintf(demoExt, sizeof demoExt, ".%s%d", DEMO_EXTENSION, protocolLegacy);
				uiInfo.demoCount += trap->FS_GetFileList(directory, demoExt, ctx->demoList, sizeof ctx->demoList);
				demoname = ctx->demoList;
			}
			else
				break;
		}
	}

	const char* dirListEnd = ctx->directoryList + sizeof ctx->directoryList;
	if (ctx->dirListHead < dirListEnd)
	{
		int i = 0;
		const int dirListSpaceRemaining = dirListEnd - ctx->dirListHead;
		const int numFiles = trap->FS_GetFileList(directory, "/", ctx->dirListHead, dirListSpaceRemaining);

		// Find end of this list so we have a base pointer for the child folders to use
		char* dirList = ctx->dirListHead;
		for (i = 0; i < numFiles; i++)
		{
			ctx->dirListHead += strlen(ctx->dirListHead) + 1;
		}
		ctx->dirListHead++;

		// Iterate through child directories
		char* childDirListBase = ctx->dirListHead;
		char* fileName = dirList;
		for (i = 0; i < numFiles; i++)
		{
			const size_t len = strlen(fileName);

			if (Q_stricmp(fileName, ".") && Q_stricmp(fileName, "..") && len)
				UI_LoadDemosInDirectory(ctx, va("%s/%s", directory, fileName));

			ctx->dirListHead = childDirListBase;
			fileName += len + 1;
		}

		assert(fileName + 1 == childDirListBase);
	}

	ctx->depth--;
}

static void InitLoadDemoContext(loadDemoContext_t* ctx)
{
	ctx->warned = qfalse;
	ctx->depth = 0;
	ctx->dirListHead = ctx->directoryList;
}

static void UI_LoadDemos(void)
{
	static loadDemoContext_t loadDemoContext;   // FIXED: no stack usage
	InitLoadDemoContext(&loadDemoContext);

	uiInfo.demoCount = 0;
	uiInfo.loadedDemos = 0;
	memset(uiInfo.demoList, 0, sizeof uiInfo.demoList);

	UI_LoadDemosInDirectory(&loadDemoContext, DEMO_DIRECTORY);
}

static qboolean UI_SetNextMap(int actual, int index)
{
	for (int i = actual + 1; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, index + 1, "skirmish");
			return qtrue;
		}
	}
	return qfalse;
}

static void UI_StartSkirmish(qboolean next)
{
	int i = 0;
	char buff[MAX_STRING_CHARS] = { 0 };

	int temp = trap->Cvar_VariableValue("g_gametype");
	trap->Cvar_Set("ui_gameType", va("%i", temp));

	if (next)
	{
		int actual = 0;
		const int index = trap->Cvar_VariableValue("ui_mapIndex");
		UI_MapCountByGameType(qtrue);
		UI_SelectedMap(index, &actual);
		if (UI_SetNextMap(actual, index))
		{
		}
		else
		{
			UI_GameType_HandleKey(0, 0, A_MOUSE1, qfalse);
			UI_MapCountByGameType(qtrue);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, 0, "skirmish");
		}
	}

	const int g = uiInfo.gameTypes[ui_gametype.integer].gtEnum;
	trap->Cvar_SetValue("g_gametype", g);
	trap->Cmd_ExecuteText(EXEC_APPEND,
		va("wait ; wait ; map %s\n", uiInfo.mapList[ui_currentMap.integer].mapLoadName));
	const float skill = trap->Cvar_VariableValue("g_spSkill");
	trap->Cvar_Set("ui_scoreMap", uiInfo.mapList[ui_currentMap.integer].mapName);

	int k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_opponentName"));

	trap->Cvar_Set("ui_singlePlayerActive", "1");

	// set up sp overrides, will be replaced on postgame
	temp = trap->Cvar_VariableValue("capturelimit");
	trap->Cvar_Set("ui_saveCaptureLimit", va("%i", temp));
	temp = trap->Cvar_VariableValue("fraglimit");
	trap->Cvar_Set("ui_saveFragLimit", va("%i", temp));
	temp = trap->Cvar_VariableValue("duel_fraglimit");
	trap->Cvar_Set("ui_saveDuelLimit", va("%i", temp));

	UI_SetCapFragLimits(qfalse);

	temp = trap->Cvar_VariableValue("cg_drawTimer");
	trap->Cvar_Set("ui_drawTimer", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_doWarmup");
	trap->Cvar_Set("ui_doWarmup", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_friendlyFire");
	trap->Cvar_Set("ui_friendlyFire", va("%i", temp));
	temp = trap->Cvar_VariableValue("sv_maxClients");
	trap->Cvar_Set("ui_maxClients", va("%i", temp));
	temp = trap->Cvar_VariableValue("g_warmup");
	trap->Cvar_Set("ui_Warmup", va("%i", temp));
	temp = trap->Cvar_VariableValue("sv_pure");
	trap->Cvar_Set("ui_pure", va("%i", temp));

	trap->Cvar_Set("cg_cameraOrbit", "0");
	trap->Cvar_Set("cg_drawTimer", "1");
	trap->Cvar_Set("g_doWarmup", "1");
	trap->Cvar_Set("g_warmup", "15");
	trap->Cvar_Set("sv_pure", "0");
	trap->Cvar_Set("g_friendlyFire", "0");

	if (trap->Cvar_VariableValue("ui_recordSPDemo"))
	{
		Com_sprintf(buff, MAX_STRING_CHARS, "%s_%i", uiInfo.mapList[ui_currentMap.integer].mapLoadName, g);
		trap->Cvar_Set("ui_recordSPDemoName", buff);
	}

	int delay = 500;

	if (g == GT_DUEL || g == GT_POWERDUEL)
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		Com_sprintf(buff, sizeof buff, "wait ; addbot %s %f "", %i \n",
			uiInfo.mapList[ui_currentMap.integer].opponentName, skill, delay);
		trap->Cmd_ExecuteText(EXEC_APPEND, buff);
	}
	else if (g == GT_HOLOCRON || g == GT_JEDIMASTER)
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_HOLOCRON ? "" : "Blue",
				delay, uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
		k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers - 1; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_HOLOCRON ? "" : "Red",
				delay, uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
	}
	else
	{
		temp = uiInfo.mapList[ui_currentMap.integer].teamMembers * 2;
		trap->Cvar_Set("sv_maxClients", va("%d", temp));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_FFA ? "" : "Blue", delay,
				uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
		k = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
		for (i = 0; i < uiInfo.mapList[ui_currentMap.integer].teamMembers - 1; i++)
		{
			Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s %i %s\n",
				UI_AIFromName(uiInfo.teamList[k].teamMembers[i]), skill, g == GT_FFA ? "" : "Red", delay,
				uiInfo.teamList[k].teamMembers[i]);
			trap->Cmd_ExecuteText(EXEC_APPEND, buff);
			delay += 500;
		}
	}
	if (g >= GT_TEAM)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, "wait 5; team Red\n");
	}
}

int gUISelectedMap = 0;
#endif

/*
===============
UI_DeferMenuScript

Return true if the menu script should be deferred for later
===============
*/
#ifdef SP_GAME
static qboolean UI_DeferMenuScript(const char** args)
{
#else
static qboolean UI_DeferMenuScript(char** args)
{
#endif
	const char* name = NULL;

	// Whats the reason for being deferred?
	if (!String_Parse(args, &name))
	{
		return qfalse;
	}

	// Handle the custom cases
	if (!Q_stricmp(name, "VideoSetup"))
	{
		const char* warningMenuName = NULL;

		// No warning menu specified
		if (!String_Parse(args, &warningMenuName))
		{
			return qfalse;
		}

		// Defer if the video options were modified
#ifdef SP_GAME
		const qboolean deferred = Cvar_VariableIntegerValue("ui_r_modified") ? qtrue : qfalse;
#else
		const qboolean deferred = trap->Cvar_VariableValue("ui_r_modified") ? qtrue : qfalse;
#endif

		if (deferred)
		{
			// Open the warning menu
			Menus_OpenByName(warningMenuName);
		}

#ifndef SP_GAME
		return deferred;
	}
	if (!Q_stricmp(name, "RulesBackout"))
	{
		const qboolean deferred = trap->Cvar_VariableValue("ui_rules_backout") ? qtrue : qfalse;

		trap->Cvar_Set("ui_rules_backout", "0");
#endif

		return deferred;
	}

	return qfalse;
}

#ifdef SP_GAME
#ifdef NEW_FEEDER_V5
static void UI_ClearForce()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		memset(pState->forcePowerLevel, 0, sizeof(pState->forcePowerLevel));
		pState->forcePowersKnown = 0;
		pState->saberStylesKnown = 0;
	}
}
#endif
#ifdef NEW_FEEDER_V6
static bool firstTimeLoad = false;
#endif

/*
===============
UI_RunMenuScript
===============
*/
static qboolean UI_RunMenuScript(const char** args)
{
	const char* name = nullptr, * name2 = nullptr, * mapName = nullptr, * menuName = nullptr, * warningMenuName = nullptr;

	if (String_Parse(args, &name))
	{
		if (UI_Pazaak_Script(name, args))
		{
			return qtrue; // pzk_*
		}
#ifdef NEW_FEEDER_V1
		int i = 0;
#ifdef NEW_FEEDER_V6
		if (Q_stricmp(name, "md_char_init") == 0)
		{
			if (!firstTimeLoad) {
#ifndef NEW_FEEDER_V7
				firstTimeLoad = true;
#endif
				goto runEra;
			}
			return qtrue;
		}
#endif
		for (i = 0; i < TOTAL_ERAS; i++) {
			if (Q_stricmp(name, era_table[i].name) == 0) {
				uiEra = i;
#ifdef NEW_FEEDER_V6
				runEra :
#endif
#ifdef NEW_FEEDER_V7
				int select = eraIndex[uiEra];
				int positionM = 0;
				int positionV = 0;

				if (!firstTimeLoad) {
					int actual = 0;
					for (int j = eraIndex[uiEra]; j < uiModelIndex; j++) {
						if (charMD[j].isSubDiv) // hasSubDiv
							actual++;
					}
					positionM = uiModelIndex - eraIndex[uiEra] - actual;
					positionV = uiVariantIndex - uiModelIndex;
					select = uiVariantIndex;
				}
				else
				{
					uiModelIndex = eraIndex[uiEra];
					uiVariantIndex = eraIndex[uiEra];
				}

				if (Q_strncmp(charMD[select].skin, "model_", 6) == 0)
					Cvar_Set("ui_model", va("%s/%s", charMD[select].model, &charMD[select].skin[6]));
				else
					Cvar_Set("ui_model", va("%s/%s", charMD[select].model, charMD[select].skin));

				Cvar_Set("ui_char_model", charMD[select].model);
				Cvar_Set("ui_char_skin", charMD[select].skin);

				if (!firstTimeLoad)
					UI_UpdateCharacter(qtrue, qtrue);

				firstTimeLoad = true;
#else
				uiModelIndex = eraIndex[uiEra];
				uiVariantIndex = eraIndex[uiEra];

				if (Q_strncmp(charMD[eraIndex[uiEra]].skin, "model_", 6) == 0)
					Cvar_Set("ui_model", va("%s/%s", charMD[eraIndex[uiEra]].model, &charMD[eraIndex[uiEra]].skin[6])); //standard model // strip model_
				else
					Cvar_Set("ui_model", va("%s/%s", charMD[eraIndex[uiEra]].model, charMD[eraIndex[uiEra]].skin));

				Cvar_Set("ui_char_model", charMD[eraIndex[uiEra]].model);//UI_Cvar_VariableString("ui_model"));
				Cvar_Set("ui_char_skin", charMD[eraIndex[uiEra]].skin);//
#endif
				menuDef_t* menu = Menus_FindByName("ingamecharacter");
				if (menu) {
#ifdef NEW_FEEDER_V3
					itemDef_t* item = Menu_FindItemByName(menu, "modellist");
					if (item) {
						listBoxDef_t* list = static_cast<listBoxDef_t*>(item->typeData);
#ifdef NEW_FEEDER_V7
						if (list) {
							list->cursorPos = positionM;
						}
						item->cursorPos = positionM;
#else
						if (list) {
							list->cursorPos = 0;
						}
						item->cursorPos = 0;
#endif
					}
#endif

					itemDef_t* itemFeeder = Menu_FindItemByName(menu, "variantlist");
					if (itemFeeder) {
						listBoxDef_t* listPtr = static_cast<listBoxDef_t*>(itemFeeder->typeData);
#ifdef NEW_FEEDER_V7
						if (listPtr) {
							listPtr->cursorPos = positionV;
						}
						itemFeeder->cursorPos = positionV;
#else
						if (listPtr) {
							listPtr->cursorPos = 0;
						}
						itemFeeder->cursorPos = 0;
#endif
					}

#ifdef NEW_FEEDER_V2
					itemDef_t* itemDesc = Menu_FindItemByName(menu, "char_desc");
					if (itemDesc) {
						itemDesc->text = (char*)charMD[uiVariantIndex].desc;
					}
#endif
				}
				return qtrue;
			}
		}
#endif

		if (Q_stricmp(name, "mdUpdate") == 0)
		{
			// ui/main.menu tells the code which MovieDuels update its assets are: uiScript mdUpdate 9
			// md_update is read-only, so only this script (not the console) can change it.
			if (String_Parse(args, &name2))
			{
				const int update = atoi(name2);
				if (update >= 9)
				{
					Cvar_Set("md_update", va("%i", update));
					if (update < 10)
					{
						Cvar_Set("g_ActivateAnimationStyle", "0"); // the new animation system is Update 9
					}
				}
			}
		}
		else if (Q_stricmp(name, "resetdefaults") == 0)
		{
			UI_ResetDefaults();
		}
		else if (Q_stricmp(name, "saveControls") == 0)
		{
			Controls_SetConfig();
		}
		else if (Q_stricmp(name, "loadControls") == 0)
		{
			Controls_GetConfig();
		}
		else if (Q_stricmp(name, "clearError") == 0)
		{
			Cvar_Set("com_errorMessage", "");
		}
		else if (Q_stricmp(name, "ReadSaveDirectory") == 0)
		{
			s_savegame.saveFileCnt = -1; //force a refresh at drawtime
		}
		else if (Q_stricmp(name, "loadAuto") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "load auto\n"); //load game menu
		}
		else if (Q_stricmp(name, "loadgame") == 0)
		{
			if (s_savedata[s_savegame.currentLine].currentSaveFileName) // && (*s_file_desc_field.field.buffer))
			{
				Menus_CloseAll();
				ui.Cmd_ExecuteText(EXEC_APPEND,
					va("load %s\n", s_savedata[s_savegame.currentLine].currentSaveFileName));
			}
			// after loading a game, the list box (and it's highlight) get's reset back to 0, but currentLine sticks around, so set it to 0 here
			s_savegame.currentLine = 0;
		}
		else if (Q_stricmp(name, "deletegame") == 0)
		{
			if (s_savedata[s_savegame.currentLine].currentSaveFileName) // A line was chosen
			{
#ifndef FINAL_BUILD
				ui.Printf(va("%s\n", "Attempting to delete game"));
#endif

				ui.Cmd_ExecuteText(EXEC_NOW, va("wipe %s\n", s_savedata[s_savegame.currentLine].currentSaveFileName));

				if (s_savegame.currentLine > 0 && s_savegame.currentLine + 1 == s_savegame.saveFileCnt)
				{
					s_savegame.currentLine--;
					// yeah this is a pretty bad hack
					// adjust cursor position of listbox so correct item is highlighted
					UI_AdjustSaveGameListBox(s_savegame.currentLine);
				}

				s_savegame.saveFileCnt = -1; //force a refresh at drawtime
			}
		}
		else if (Q_stricmp(name, "savegame") == 0)
		{
			char fileName[MAX_SAVELOADNAME];
			char description[64];
			// Create a new save game
			//			if ( !s_savedata[s_savegame.currentLine].currentSaveFileName)	// No line was chosen
			{
				CreateNextSaveName(fileName); // Get a name to save to
			}
			//			else	// Overwrite a current save game? Ask first.
			{
				//				strcpy(fileName,s_savedata[s_savegame.currentLine].currentSaveFileName);
				//				s_savegame.awaitingSave = qtrue;
				//				s_savegame.deletegame.generic.flags	= QMF_GRAYED;	// Turn off delete button
				//				break;
			}

			// Save description line
			ui.Cvar_VariableStringBuffer("ui_gameDesc", description, sizeof description);
			ui.SG_StoreSaveGameComment(description);

			ui.Cmd_ExecuteText(EXEC_APPEND, va("save %s\n", fileName));
			s_savegame.saveFileCnt = -1; //force a refresh the next time around
		}
		else if (Q_stricmp(name, "LoadMods") == 0)
		{
			UI_LoadMods();
		}
		else if (Q_stricmp(name, "RunMod") == 0)
		{
			if (uiInfo.modList[uiInfo.modIndex].mod_name)
			{
				Cvar_Set("fs_game", uiInfo.modList[uiInfo.modIndex].mod_name);
				FS_Restart();
				Cbuf_ExecuteText(EXEC_APPEND, "vid_restart;");
			}
		}
		else if (Q_stricmp(name, "Quit") == 0)
		{
			Cbuf_ExecuteText(EXEC_NOW, "quit");
		}
		else if (Q_stricmp(name, "Controls") == 0)
		{
			Cvar_Set("cl_paused", "1");
			trap_Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("setup_menu2");
		}
		else if (Q_stricmp(name, "Leave") == 0)
		{
			Cbuf_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap_Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
		}
		else if (Q_stricmp(name, "getvideosetup") == 0)
		{
			UI_GetVideoSetup();
		}
		else if (Q_stricmp(name, "updatevideosetup") == 0)
		{
			UI_UpdateVideoSetup();
		}
		else if (Q_stricmp(name, "nextDataPadForcePower") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpforcenext\n");
		}
		else if (Q_stricmp(name, "prevDataPadForcePower") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpforceprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadWeapon") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpweapnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadWeapon") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpweapprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadInventory") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpinvnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadInventory") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "dpinvprev\n");
		}
		else if (Q_stricmp(name, "checkvid1data") == 0) // Warn user data has changed before leaving screen?
		{
			String_Parse(args, &menuName);

			String_Parse(args, &warningMenuName);

			UI_CheckVid1Data(menuName, warningMenuName);
		}
#ifdef NEW_FEEDER
		else if (Q_stricmp(name, "md_char") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && !strcmp(menu->window.name, "ingamecharacter"))
			{
				{
					const auto item = Menu_FindItemByName(menu, "char_name");
					if (item) {
						item->text = (char*)charMD[uiVariantIndex].name;
					}
				}
				{
					const auto item = Menu_FindItemByName(menu, "char_title");
					if (item) {
						item->text = (char*)charMD[uiVariantIndex].title;
					}
				}
			}
		}
		else if (Q_stricmp(name, "md_npc") == 0)
		{
			const char* targetname = va("%s%d", charMD[uiVariantIndex].npc, Q_irand(0, 9999));
			const char* team = nullptr;
			const int npcHealth = ui_char_health_select.integer;

			switch (ui_char_team_select.integer)
			{
			case 1: team = "TEAM_PLAYER";		break;
			case 2: team = "TEAM_ENEMY";		break;
			case 3: team = "TEAM_SOLO";			break;
			case 4: team = "TEAM_NEUTRAL";		break;
			default: team = "TEAM_DEFAULT";		break;
			}

			if (strcmp(team, "TEAM_DEFAULT") == 0 && npcHealth == 0) {
				// Default npc spawn
				ui.Cmd_ExecuteText(EXEC_APPEND, va("npc spawn %s %s\n", charMD[uiVariantIndex].npc, targetname));
				ui.Cmd_ExecuteText(EXEC_APPEND, va("set npc_spawn_recent npc spawn %s %s\n", charMD[uiVariantIndex].npc, targetname));
			}
			else {
				// Spawn NPC with set team and health
				ui.Cmd_ExecuteText(EXEC_APPEND, va("npc spawn %s %s %s %d\n", charMD[uiVariantIndex].npc, targetname, team, npcHealth));
				ui.Cmd_ExecuteText(EXEC_APPEND, va("set npc_spawn_recent npc spawn %s %s %s %d\n", charMD[uiVariantIndex].npc, targetname, team, npcHealth));
			}

			if (strcmp(charMD[uiVariantIndex].npcSelectSound, "") && ui_char_mute_voice_line.integer == 0)
				DC->startLocalSound(DC->registerSound(charMD[uiVariantIndex].npcSelectSound, qfalse), CHAN_VOICE);
		}
		else if (Q_stricmp(name, "md_player") == 0)
		{
#ifdef NEW_FEEDER_V5
			UI_ClearInventory();
			UI_ClearForce();
#endif
			UI_ClearWeapons();
			ui.Cmd_ExecuteText(EXEC_APPEND, va("playermodel %s\n", charMD[uiVariantIndex].npc));
			switch (ui_char_team_select.integer)
			{
			case 1:	ui.Cmd_ExecuteText(EXEC_APPEND, "playerteam player\n");			break;
			case 2:	ui.Cmd_ExecuteText(EXEC_APPEND, "playerteam enemy\n");			break;
			case 3:	ui.Cmd_ExecuteText(EXEC_APPEND, "playerteam solo\n");			break;
			case 4:	ui.Cmd_ExecuteText(EXEC_APPEND, "playerteam neutral\n");		break;

			default: break;
			}

			const int playerHealth = ui_char_health_select.integer;
			if (playerHealth != 0)
			{
				// Set player health
				ui.Cmd_ExecuteText(EXEC_APPEND, va("give maxhealth %d\n", playerHealth));
			}
			else
			{
				// Make sure player starts with full health
				ui.Cmd_ExecuteText(EXEC_APPEND, "give health\n");
				ui.Cmd_ExecuteText(EXEC_APPEND, "give armor\n");
			}

			if (strcmp(charMD[uiVariantIndex].plySelectSound, "") && ui_char_mute_voice_line.integer == 0)
				DC->startLocalSound(DC->registerSound(charMD[uiVariantIndex].plySelectSound, qfalse), CHAN_VOICE);

			ui.Cmd_ExecuteText(EXEC_APPEND, va("setsaberstances %i %i\n", charMD[uiVariantIndex].style, charMD[uiVariantIndex].styleBitFlag));
		}
#endif
		else if (Q_stricmp(name, "md_updateduelmap") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && (!strcmp(menu->window.name, "duelmapsMenu") || !strcmp(menu->window.name, "ingameduelmapsMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "duelmapdesc");
				if (item && duelMaps[duelMapIndex].duelMapBSP != "") {
					item->text = (char*)duelMaps[duelMapIndex].duelMapDesc;
				}
			}
		}
		else if (Q_stricmp(name, "md_playduelmap") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && (!strcmp(menu->window.name, "duelmapsMenu") || !strcmp(menu->window.name, "ingameduelmapsMenu")))
			{
				if (duelMaps[duelMapIndex].duelMapBSP != "")
				{
					Menus_CloseAll();
					ui.Cmd_ExecuteText(EXEC_APPEND, va("devmap %s\n", duelMaps[duelMapIndex].duelMapBSP));
					duelMapIndex = 1; // Reset index back to 1
				}
			}
		}
		else if (Q_stricmp(name, "md_assignsaber1") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			// These menus affect JKA character saber cvars
			if (menu && (!strcmp(menu->window.name, "saberMenu") || !strcmp(menu->window.name, "ingamespsaberMenu") || !strcmp(menu->window.name, "challengesaberMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist");
				if (item) {
					Cvar_Set("ui_saber", singleSaberHilts[saberHiltIndex].singleSaberHilt);
				}
			}

			// Player saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamesabercustomizationMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist");
				if (item) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("saber %s\n", singleSaberHilts[saberHiltIndex].singleSaberHilt));
				}
			}

			// NPC saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamespawncommandsMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist");
				if (item) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("workshop_set_sabersingle %s\n", singleSaberHilts[saberHiltIndex].singleSaberHilt));
					Cvar_Set("npc_recent_command", va("aiworkshop; cl_noprint 1; workshop_select; workshop_set_sabersingle %s; aiworkshop; wait 10; cl_noprint 0", singleSaberHilts[saberHiltIndex].singleSaberHilt));
				}
			}
		}
		else if (Q_stricmp(name, "md_assignsaber2") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			// These menus affect JKA character saber cvars
			if (menu && (!strcmp(menu->window.name, "saberMenu") || !strcmp(menu->window.name, "ingamespsaberMenu") || !strcmp(menu->window.name, "challengesaberMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist2");
				if (item) {
					Cvar_Set("ui_saber2", singleSaberHilts[saberHiltIndex].singleSaberHilt);
				}
			}

			// Play saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamesabercustomizationMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist2");
				if (item) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("saber %s %s\n", singleSaberHilts[saberHiltIndex].singleSaberHilt, singleSaberHilts[saberHiltIndex].singleSaberHilt));
				}
			}

			// NPC saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamespawncommandsMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "singlesaberhiltslist2");
				if (item) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("workshop_set_sabersecond none %s\n", singleSaberHilts[saberHiltIndex].singleSaberHilt));
					Cvar_Set("npc_recent_command", va("aiworkshop; cl_noprint 1; workshop_select; workshop_set_sabersecond none %s; aiworkshop; wait 10; cl_noprint 0", singleSaberHilts[saberHiltIndex].singleSaberHilt));
				}
			}
		}
		else if (Q_stricmp(name, "md_assignsaberstaff") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			// These menus affect JKA character saber cvars
			if (menu && (!strcmp(menu->window.name, "saberMenu") || !strcmp(menu->window.name, "ingamespsaberMenu") || !strcmp(menu->window.name, "challengesaberMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "staffsaberhiltslist");
				if (item && saberHiltIndex < NO_OF_STAFF_SABER_HILTS) {
					Cvar_Set("ui_saber", staffSaberHilts[saberHiltIndex].staffSaberHilt);
				}
			}

			// Player saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamesabercustomizationMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "staffsaberhiltslist");
				if (item && saberHiltIndex < NO_OF_STAFF_SABER_HILTS) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("saber %s\n", staffSaberHilts[saberHiltIndex].staffSaberHilt));
				}
			}

			// NPC saber cheat menu
			if (menu && (!strcmp(menu->window.name, "ingamespawncommandsMenu")))
			{
				const auto item = Menu_FindItemByName(menu, "staffsaberhiltslist");
				if (item && saberHiltIndex < NO_OF_STAFF_SABER_HILTS) {
					ui.Cmd_ExecuteText(EXEC_APPEND, va("workshop_set_sabersingle %s\n", staffSaberHilts[saberHiltIndex].staffSaberHilt));
					Cvar_Set("npc_recent_command", va("aiworkshop; cl_noprint 1; workshop_select; workshop_set_sabersingle %s; aiworkshop; wait 10; cl_noprint 0", staffSaberHilts[saberHiltIndex].staffSaberHilt));
				}
			}
		}
		else if (Q_stricmp(name, "md_viewweaponwheel") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && !strcmp(menu->window.name, "ingameWeaponWheelMenu"))
			{
				UI_ViewWeaponWheel();
			}
		}
		else if (Q_stricmp(name, "md_wheelpick") == 0)
		{
			// a gun icon of the weapon wheel: in "Equip" mode (ui_wheelmode 0) take it and close the wheel, in "On Person"
			// mode toggle whether it is drawn on the body when carried (cg_holsterHide, a hex mask of weapon numbers)
			const char* weaponText = nullptr;
			const int weapon = String_Parse(args, &weaponText) ? atoi(weaponText) : 0;
			if (weapon > 0)
			{
				// (thermal / trip mine / det pack use the wheel's 1010+ numbers: they are never holstered, just taken)
				if (Cvar_VariableIntegerValue("ui_wheelmode") == 0 || weapon >= 64)
				{
					ui.Cmd_ExecuteText(EXEC_APPEND, va("weapon %d\n", weapon));
					trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
					trap_Key_ClearStates();
					Cvar_Set("cl_paused", "0");
					Menus_CloseAll();
				}
				else
				{
					char hide[32];
					ui.Cvar_VariableStringBuffer("cg_holsterHide", hide, sizeof hide);
					const unsigned long long mask = strtoull(hide, nullptr, 16) ^ 1ull << weapon;
					Cvar_Set("cg_holsterHide", mask ? va("%llx", mask) : "");
					UI_ViewWeaponWheel();
				}
			}
		}
		else if (Q_stricmp(name, "md_viewforcewheel") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && !strcmp(menu->window.name, "ingameForceWheelMenu"))
			{
				UI_ViewForceWheel();
			}
		}
		else if (Q_stricmp(name, "startgame") == 0)
		{
			Menus_CloseAll();
			if (Cvar_VariableIntegerValue("com_demo"))
			{
				ui.Cmd_ExecuteText(EXEC_APPEND, "map demo\n");
			}
			else
			{
				ui.Cmd_ExecuteText(EXEC_APPEND, "map yavin1\n");
			}
		}
		else if (Q_stricmp(name, "startoutcast") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map kejim_post\n");
		}
		else if (Q_stricmp(name, "startdemo") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map demo\n"); // (2026-12-20) the map is maps/demo.bsp, there is no jodemo
		}
		else if (Q_stricmp(name, "startdarkforces") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map secbase\n");
		}
		else if (Q_stricmp(name, "startdarkforces2") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map 01nar\n");
		}
		else if (Q_stricmp(name, "startdeception") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map yavindec\n");
		}
		else if (Q_stricmp(name, "starthoth") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map imphoth_a\n");
		}
		else if (Q_stricmp(name, "startkessel") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map kessel\n");
		}
		else if (Q_stricmp(name, "starttournament") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map tournament_ruins\n");
		}
		else if (Q_stricmp(name, "startprivateer") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map intro\n");
		}
		else if (Q_stricmp(name, "startredemption") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map redemption1\n");
		}
		else if (Q_stricmp(name, "startrendar") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map drlevel1\n");
		}
		else if (Q_stricmp(name, "startvalley") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map sith_valley\n");
		}
		else if (Q_stricmp(name, "starttatooine") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map cot\n");
		}
		else if (Q_stricmp(name, "startvengance") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map part_1\n");
		}
		else if (Q_stricmp(name, "startpuzzle") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map puzzler\n");
		}
		else if (Q_stricmp(name, "startnina") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map nina01\n");
		}
		else if (Q_stricmp(name, "startyav") == 0)
		{
			Menus_CloseAll();
			ui.Cmd_ExecuteText(EXEC_APPEND, "map level0\n");
		}
		else if (Q_stricmp(name, "startmap") == 0)
		{
			Menus_CloseAll();

			String_Parse(args, &mapName);

			ui.Cmd_ExecuteText(EXEC_APPEND, va("maptransition %s\n", mapName));
		}
		else if (Q_stricmp(name, "closeingame") == 0)
		{
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
			Menus_CloseAll();

			if (1 == Cvar_VariableIntegerValue("ui_missionfailed"))
			{
				Menus_ActivateByName("missionfailed_menu");
				ui.Key_SetCatcher(KEYCATCH_UI);
			}
			else
			{
				Menus_ActivateByName("mainhud");
			}
		}
		else if (Q_stricmp(name, "closedatapad") == 0)
		{
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
			Menus_CloseAll();
			Menus_ActivateByName("mainhud");

			Cvar_Set("cg_updatedDataPadForcePower1", "0");
			Cvar_Set("cg_updatedDataPadForcePower2", "0");
			Cvar_Set("cg_updatedDataPadForcePower3", "0");
			Cvar_Set("cg_updatedDataPadObjective", "0");
		}
		else if (Q_stricmp(name, "closesabermenu") == 0)
		{
			// if we're in the saber menu when creating a character, close this down
			if (!Cvar_VariableIntegerValue("saber_menu"))
			{
				Menus_CloseByName("saberMenu");
				Menus_OpenByName("characterMenu");
			}
		}
		else if (Q_stricmp(name, "clearmouseover") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				const char* itemName = nullptr;
				String_Parse(args, &itemName);
				const auto item = Menu_FindItemByName(menu, itemName);
				if (item)
				{
					item->window.flags &= ~WINDOW_MOUSEOVER;
				}
			}
		}
		else if (Q_stricmp(name, "setMovesListDefault") == 0)
		{
			uiInfo.movesTitleIndex = 2;
		}
		else if (Q_stricmp(name, "resetMovesDesc") == 0)
		{
			const menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				const auto item = Menu_FindItemByName(menu, "item_desc");
				if (item)
				{
					const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
					if (listPtr)
					{
						listPtr->cursorPos = 0;
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "resetMovesList") == 0)
		{
			const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");
			//update saber models
			if (menu)
			{
				const auto item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					UI_SaberAttachToChar(item);
				}
			}

			Cvar_Set("ui_move_desc", " ");
		}
		else if (Q_stricmp(name, "setMoveCharacter") == 0)
		{
			UI_GetCharacterCvars();
			UI_GetSaberCvars();

			uiInfo.movesTitleIndex = 0;

			const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");

			if (menu)
			{
				const auto item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					const modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);
					if (modelPtr)
					{
						char skin[MAX_QPATH];
						uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
						ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);

						uiInfo.moveAnimTime = 0;
						DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", modelPtr->g2anim, qtrue);
						Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
							Cvar_VariableString("g_char_model"),
							Cvar_VariableString("g_char_skin_head"),
							Cvar_VariableString("g_char_skin_torso"),
							Cvar_VariableString("g_char_skin_legs")
						);

						ItemParse_model_g2skin_go(item, skin);
						UI_SaberAttachToChar(item);
					}
				}
			}
		}
		else if (Q_stricmp(name, "glCustom") == 0)
		{
			Cvar_Set("ui_r_glCustom", "4");
		}
		else if (Q_stricmp(name, "character") == 0)
		{
#ifdef NEW_FEEDER_V7
			UI_UpdateCharacter(qfalse, qfalse);
#else
			UI_UpdateCharacter(qfalse);
#endif
		}
		else if (Q_stricmp(name, "characterchanged") == 0)
		{
#ifdef NEW_FEEDER_V7
			UI_UpdateCharacter(qtrue, qfalse);
#else
			UI_UpdateCharacter(qtrue);
#endif
		}
		else if (Q_stricmp(name, "char_skin") == 0)
		{
			UI_UpdateCharacterSkin();
		}
		else if (Q_stricmp(name, "saber_type") == 0)
		{
			UI_UpdateSaberType();
		}
		else if (Q_stricmp(name, "saber_hilt") == 0)
		{
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber_color") == 0)
		{
		}
		else if (Q_stricmp(name, "saber2_hilt") == 0)
		{
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber2_color") == 0)
		{
		}
		else if (Q_stricmp(name, "updatecharcvars") == 0)
		{
			UI_UpdateCharacterCvars();
		}
		else if (Q_stricmp(name, "getcharcvars") == 0)
		{
			UI_GetCharacterCvars();
		}
		else if (Q_stricmp(name, "updatesabercvars") == 0)
		{
			UI_UpdateSaberCvars();
		}
		else if (Q_stricmp(name, "getsabercvars") == 0)
		{
			UI_GetSaberCvars();
		}
		else if (Q_stricmp(name, "resetsabercvardefaults") == 0)
		{
			// NOTE : ONLY do this if saber menu is set properly (ie. first time we enter this menu)
			if (!Cvar_VariableIntegerValue("saber_menu"))
			{
				UI_ResetSaberCvars();
			}
		}
		else if (Q_stricmp(name, "updatefightingstylechoices") == 0)
		{
			UI_UpdateFightingStyleChoices();
		}
		else if (Q_stricmp(name, "initallocforcepower") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_InitAllocForcePowers(forceName);
		}
		else if (Q_stricmp(name, "affectforcepowerlevel") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_AffectForcePowerLevel(forceName);
		}
		else if (Q_stricmp(name, "decrementcurrentforcepower") == 0)
		{
			UI_DecrementCurrentForcePower();
		}
		else if (Q_stricmp(name, "shutdownforcehelp") == 0)
		{
			UI_ShutdownForceHelp();
		}
		else if (Q_stricmp(name, "forcehelpactive") == 0)
		{
			UI_ForceHelpActive();
		}
		else if (Q_stricmp(name, "demosetforcelevels") == 0)
		{
			UI_DemoSetForceLevels();
		}
		else if (Q_stricmp(name, "recordforcelevels") == 0)
		{
			UI_RecordForceLevels();
		}
		else if (Q_stricmp(name, "recordweapons") == 0)
		{
			UI_RecordWeapons();
		}
		else if (Q_stricmp(name, "showforceleveldesc") == 0)
		{
			const char* forceName = nullptr;
			String_Parse(args, &forceName);

			UI_ShowForceLevelDesc(forceName);
		}
		else if (Q_stricmp(name, "resetforcelevels") == 0)
		{
			UI_ResetForceLevels();
		}
		else if (Q_stricmp(name, "weaponhelpactive") == 0)
		{
			UI_WeaponHelpActive();
		}
		// initialize weapon selection screen
		else if (Q_stricmp(name, "initweaponselect") == 0)
		{
			UI_InitWeaponSelect();
		}
		else if (Q_stricmp(name, "clearweapons") == 0)
		{
			UI_ClearWeapons();
		}
		else if (Q_stricmp(name, "clearsabers") == 0)
		{
			UI_clearsabers();
		}
		else if (Q_stricmp(name, "stopgamesounds") == 0)
		{
			trap_S_StopSounds();
		}
		else if (Q_stricmp(name, "loadmissionselectmenu") == 0)
		{
			const char* cvarName = nullptr;
			String_Parse(args, &cvarName);

			if (cvarName)
			{
				UI_LoadMissionSelectMenu(cvarName);
			}
		}
		else if (Q_stricmp(name, "calcforcestatus") == 0)
		{
			UI_CalcForceStatus();
		}
		else if (Q_stricmp(name, "giveweapon") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			UI_GiveWeapon(atoi(weaponIndex));
		}
		else if (Q_stricmp(name, "giveammo") == 0)
		{
			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_GiveAmmo(atoi(ammoIndex), atoi(ammoAmount), soundfile);
		}
		else if (Q_stricmp(name, "equipweapon") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			UI_EquipWeapon(atoi(weaponIndex));
		}
		else if (Q_stricmp(name, "addweaponselection") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			if (!weaponIndex)
			{
				return qfalse;
			}

			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);
			if (!ammoIndex)
			{
				return qfalse;
			}

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);
			if (!ammoAmount)
			{
				return qfalse;
			}

			const char* itemName = nullptr;
			String_Parse(args, &itemName);
			if (!itemName)
			{
				return qfalse;
			}

			const char* litItemName = nullptr;
			String_Parse(args, &litItemName);
			if (!litItemName)
			{
				return qfalse;
			}

			const char* backgroundName = nullptr;
			String_Parse(args, &backgroundName);
			if (!backgroundName)
			{
				return qfalse;
			}

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_AddWeaponSelection(atoi(weaponIndex), atoi(ammoIndex), atoi(ammoAmount), itemName, litItemName,
				backgroundName, soundfile);
		}
		else if (Q_stricmp(name, "addpistolselection") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			if (!weaponIndex)
			{
				return qfalse;
			}

			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);
			if (!ammoIndex)
			{
				return qfalse;
			}

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);
			if (!ammoAmount)
			{
				return qfalse;
			}

			const char* itemName = nullptr;
			String_Parse(args, &itemName);
			if (!itemName)
			{
				return qfalse;
			}

			const char* litItemName = nullptr;
			String_Parse(args, &litItemName);
			if (!litItemName)
			{
				return qfalse;
			}

			const char* backgroundName = nullptr;
			String_Parse(args, &backgroundName);
			if (!backgroundName)
			{
				return qfalse;
			}

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_AddPistolSelection(atoi(weaponIndex), atoi(ammoIndex), atoi(ammoAmount), itemName, litItemName,
				backgroundName, soundfile);
		}
		else if (Q_stricmp(name, "addthrowweaponselection") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			if (!weaponIndex)
			{
				return qfalse;
			}

			const char* ammoIndex = nullptr;
			String_Parse(args, &ammoIndex);
			if (!ammoIndex)
			{
				return qfalse;
			}

			const char* ammoAmount = nullptr;
			String_Parse(args, &ammoAmount);
			if (!ammoAmount)
			{
				return qfalse;
			}

			const char* itemName = nullptr;
			String_Parse(args, &itemName);
			if (!itemName)
			{
				return qfalse;
			}

			const char* litItemName = nullptr;
			String_Parse(args, &litItemName);
			if (!litItemName)
			{
				return qfalse;
			}

			const char* backgroundName = nullptr;
			String_Parse(args, &backgroundName);
			if (!backgroundName)
			{
				return qfalse;
			}

			const char* soundfile = nullptr;
			String_Parse(args, &soundfile);

			UI_AddThrowWeaponSelection(atoi(weaponIndex), atoi(ammoIndex), atoi(ammoAmount), itemName, litItemName,
				backgroundName, soundfile);
		}
		else if (Q_stricmp(name, "removeweaponselection") == 0)
		{
			const char* weaponIndex = nullptr;
			String_Parse(args, &weaponIndex);
			if (weaponIndex)
			{
				UI_RemoveWeaponSelection(atoi(weaponIndex));
			}
		}
		else if (Q_stricmp(name, "removepistolselection") == 0)
		{
			UI_Removepistolselection();
		}
		else if (Q_stricmp(name, "removethrowweaponselection") == 0)
		{
			UI_RemoveThrowWeaponSelection();
		}
		else if (Q_stricmp(name, "normalthrowselection") == 0)
		{
			UI_NormalThrowSelection();
		}
		else if (Q_stricmp(name, "highlightthrowselection") == 0)
		{
			UI_HighLightThrowSelection();
		}
		else if (Q_stricmp(name, "normalweaponselection") == 0)
		{
			const char* slotIndex = nullptr;
			String_Parse(args, &slotIndex);
			if (!slotIndex)
			{
				return qfalse;
			}

			UI_NormalWeaponSelection(atoi(slotIndex));
		}
		else if (Q_stricmp(name, "normalpistolselection") == 0)
		{
			UI_Normalpistolselection();
		}
		else if (Q_stricmp(name, "highlightweaponselection") == 0)
		{
			const char* slotIndex = nullptr;
			String_Parse(args, &slotIndex);
			if (!slotIndex)
			{
				return qfalse;
			}

			UI_HighLightWeaponSelection(atoi(slotIndex));
		}
		else if (Q_stricmp(name, "highlightpistolselection") == 0)
		{
			UI_Highlightpistolselection();
		}
		else if (Q_stricmp(name, "clearinventory") == 0)
		{
			UI_ClearInventory();
		}
		else if (Q_stricmp(name, "giveinventory") == 0)
		{
			const char* inventoryIndex = nullptr, * amount = nullptr;
			String_Parse(args, &inventoryIndex);
			String_Parse(args, &amount);
			UI_GiveInventory(atoi(inventoryIndex), atoi(amount));
		}
		else if (Q_stricmp(name, "updatefightingstyle") == 0)
		{
			UI_UpdateFightingStyle();
		}
		else if (Q_stricmp(name, "update") == 0)
		{
			if (String_Parse(args, &name2))
			{
				UI_Update(name2);
			}
			else
			{
				Com_Printf("update missing cmd\n");
			}
		}
		else if (Q_stricmp(name, "load_quick") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "load quick\n");
		}
		else if (Q_stricmp(name, "load_auto") == 0)
		{
			ui.Cmd_ExecuteText(EXEC_APPEND, "load *respawn\n");
			//death menu, might load a saved game instead if they just loaded on this map
		}
		else if (Q_stricmp(name, "decrementforcepowerlevel") == 0)
		{
			UI_DecrementForcePowerLevel();
		}
		else if (Q_stricmp(name, "getmousepitch") == 0)
		{
			Cvar_Set("ui_mousePitch", trap_Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
		}
		else if (Q_stricmp(name, "resetcharacterlistboxes") == 0)
		{
			UI_ResetCharacterListBoxes();
		}
		else if (Q_stricmp(name, "LaunchMP") == 0)
		{
			// TODO for MAC_PORT, will only be valid for non-JK2 mode
		}
		else
		{
			Com_Printf("unknown UI script %s\n", name);
		}
	}

	return qtrue;
}

/*
=================
UI_GetValue
=================
*/
static float UI_GetValue(int ownerDraw)
{
	return 0;
}

//Force Warnings
enum
{
	FW_VERY_LIGHT = 0,
	FW_SEMI_LIGHT,
	FW_NEUTRAL,
	FW_SEMI_DARK,
	FW_VERY_DARK
};

const char* lukeForceStatusSounds[] =
{
	"sound/chars/luke/misc/MLUK_03.mp3", // Very Light
	"sound/chars/luke/misc/MLUK_04.mp3", // Semi Light
	"sound/chars/luke/misc/MLUK_05.mp3", // Neutral
	"sound/chars/luke/misc/MLUK_01.mp3", // Semi dark
	"sound/chars/luke/misc/MLUK_02.mp3", // Very dark
};

const char* kyleForceStatusSounds[] =
{
	"sound/chars/kyle/misc/MKYK_05.mp3", // Very Light
	"sound/chars/kyle/misc/MKYK_04.mp3", // Semi Light
	"sound/chars/kyle/misc/MKYK_03.mp3", // Neutral
	"sound/chars/kyle/misc/MKYK_01.mp3", // Semi dark
	"sound/chars/kyle/misc/MKYK_02.mp3", // Very dark
};

static void UI_CalcForceStatus()
{
	short index = 0;
	qboolean lukeFlag = qtrue;
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	char value[256];

	if (!cl)
	{
		return;
	}
	if (!cl->gentity || !cl->gentity->client)
	{
		return;
	}
	const playerState_t* pState = cl->gentity->client;

	memset(value, 0, sizeof value);

	const float lightSide = pState->forcePowerLevel[FP_HEAL] +
		pState->forcePowerLevel[FP_TELEPATHY] +
		pState->forcePowerLevel[FP_PROTECT] +
		pState->forcePowerLevel[FP_ABSORB] +
		pState->forcePowerLevel[FP_REPULSE] +
		pState->forcePowerLevel[FP_LIGHTNING_STRIKE] +
		pState->forcePowerLevel[FP_PROJECTION] +
		pState->forcePowerLevel[FP_BLAST];

	const float darkSide = pState->forcePowerLevel[FP_GRIP] +
		pState->forcePowerLevel[FP_LIGHTNING] +
		pState->forcePowerLevel[FP_RAGE] +
		pState->forcePowerLevel[FP_DRAIN] +
		pState->forcePowerLevel[FP_DESTRUCTION] +
		pState->forcePowerLevel[FP_STASIS] +
		pState->forcePowerLevel[FP_FEAR] +
		pState->forcePowerLevel[FP_DEADLYSIGHT] +
		pState->forcePowerLevel[FP_DARK_STASIS];

	const float total = lightSide + darkSide;

	const float percent = lightSide / total;

	const short who = Q_irand(0, 100);
	if (percent >= 0.90f) //  90 - 100%
	{
		index = FW_VERY_LIGHT;
		if (who < 50)
		{
			strcpy(value, "vlk"); // Very light Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "vll"); // Very light Luke
		}
	}
	else if (percent > 0.60f)
	{
		index = FW_SEMI_LIGHT;
		if (who < 50)
		{
			strcpy(value, "slk"); // Semi-light Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "sll"); // Semi-light light Luke
		}
	}
	else if (percent > 0.40f)
	{
		index = FW_NEUTRAL;
		if (who < 50)
		{
			strcpy(value, "ntk"); // Neutral Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "ntl"); // Netural Luke
		}
	}
	else if (percent > 0.10f)
	{
		index = FW_SEMI_DARK;
		if (who < 50)
		{
			strcpy(value, "sdk"); // Semi-dark Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "sdl"); // Semi-Dark Luke
		}
	}
	else
	{
		index = FW_VERY_DARK;
		if (who < 50)
		{
			strcpy(value, "vdk"); // Very dark Kyle
			lukeFlag = qfalse;
		}
		else
		{
			strcpy(value, "vdl"); // Very Dark Luke
		}
	}

	Cvar_Set("ui_forcestatus", value);

	if (lukeFlag)
	{
		DC->startLocalSound(DC->registerSound(lukeForceStatusSounds[index], qfalse), CHAN_VOICE);
	}
	else
	{
		DC->startLocalSound(DC->registerSound(kyleForceStatusSounds[index], qfalse), CHAN_VOICE);
	}
}

/*
=================
UI_StopCinematic
=================
*/
static void UI_StopCinematic(int handle)
{
	if (handle >= 0)
	{
		trap_CIN_StopCinematic(handle);
	}
	else
	{
		handle = abs(handle);
		if (handle == UI_MAPCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			if (uiInfo.mapList[ui_currentMap.integer].cinematic >= 0)
			//			{
			//				trap_CIN_StopCinematic(uiInfo.mapList[ui_currentMap.integer].cinematic);
			//				uiInfo.mapList[ui_currentMap.integer].cinematic = -1;
			//			}
		}
		else if (handle == UI_NETMAPCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			if (uiInfo.serverStatus.currentServerCinematic >= 0)
			//			{
			//				trap_CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
			//				uiInfo.serverStatus.currentServerCinematic = -1;
			//			}
		}
		else if (handle == UI_CLANCINEMATIC)
		{
			// FIXME - BOB do we need this?
			//			int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
			//			if (i >= 0 && i < uiInfo.teamCount)
			//			{
			//				if (uiInfo.teamList[i].cinematic >= 0)
			//				{
			//					trap_CIN_StopCinematic(uiInfo.teamList[i].cinematic);
			//					uiInfo.teamList[i].cinematic = -1;
			//				}
			//			}
		}
	}
}

static void UI_HandleLoadSelection()
{
	Cvar_Set("ui_SelectionOK", va("%d", s_savegame.currentLine < s_savegame.saveFileCnt));
	if (s_savegame.currentLine >= s_savegame.saveFileCnt)
		return;
}

/*
=================
UI_FeederCount
=================
*/
static int UI_FeederCount(const float feederID)
{
	if (feederID == FEEDER_SAVEGAMES)
	{
		if (s_savegame.saveFileCnt == -1)
		{
			ReadSaveDirectory(); //refresh
			UI_HandleLoadSelection();
			UI_AdjustSaveGameListBox(s_savegame.currentLine);
		}
		return s_savegame.saveFileCnt;
	}
	// count number of moves for the current title
	if (feederID == FEEDER_MOVES)
	{
		int count = 0;

		for (int i = 0; i < MAX_MOVES; i++)
		{
			if (datapadMoveData[uiInfo.movesTitleIndex][i].title)
			{
				count++;
			}
		}

		return count;
	}
	if (feederID == FEEDER_MOVES_TITLES)
	{
		return MD_MOVE_TITLE_MAX;
	}
	if (feederID == FEEDER_MODS)
	{
		return uiInfo.modCount;
	}
	if (feederID == FEEDER_LANGUAGES)
	{
		return uiInfo.languageCount;
	}
	if (feederID == FEEDER_PLAYER_SPECIES)
	{
		return uiInfo.playerSpeciesCount;
	}
	if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount;
	}
	if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount;
	}
	if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount;
	}
	if (feederID == FEEDER_COLORCHOICES)
	{
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount;
	}
#ifdef NEW_FEEDER
	if (feederID == FEEDER_MD_FACTION)
	{
		return TOTAL_ERAS;
	}
	if (feederID == FEEDER_MD_MODELS)
	{
		int finalCount = eraIndex[uiEra + 1] - eraIndex[uiEra];
		int count = eraIndex[uiEra + 1] - eraIndex[uiEra];

		for (int i = 0; i < count; i++) {
			if (charMD[eraIndex[uiEra] + i].isSubDiv)
				finalCount--;
		}
		return finalCount;
	}
	if (feederID == FEEDER_MD_VARIANTS)
	{
		for (int i = 1; i < NO_OF_MD_MODELS; i++) {
			if (!charMD[uiModelIndex + i].isSubDiv)
				return i;
		}
		return 1; // Should not happen...
	}
#endif
	if (feederID == FEEDER_DUEL_MAPS)
	{
		return NO_OF_DUEL_MAPS;
	}
	if (feederID == FEEDER_SINGLE_SABER_HILTS)
	{
		return NO_OF_SINGLE_SABER_HILTS;
	}
	if (feederID == FEEDER_STAFF_SABER_HILTS)
	{
		return NO_OF_STAFF_SABER_HILTS;
	}

	return 0;
}

/*
=================
UI_FeederSelection
=================
*/
#ifdef NEW_FEEDER
static void UI_FeederSelection(const float feederID, int index, itemDef_t * item)
#else
static void UI_FeederSelection(const float feederID, const int index, itemDef_t * item)
#endif
{
	if (feederID == FEEDER_SAVEGAMES)
	{
		s_savegame.currentLine = index;
		UI_HandleLoadSelection();
	}
	else if (feederID == FEEDER_MOVES)
	{
		const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");

		if (menu)
		{
			const auto item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
				const modelDef_t* modelPtr = static_cast<modelDef_t*>(item_def_s->typeData);
				if (modelPtr)
				{
					if (datapadMoveData[uiInfo.movesTitleIndex][index].anim)
					{
						char skin[MAX_QPATH];
						ItemParse_model_g2anim_go(item_def_s, datapadMoveData[uiInfo.movesTitleIndex][index].anim);
						uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item_def_s->ghoul2[0], "model_root",
							modelPtr->g2anim, qtrue);

						uiInfo.moveAnimTime += uiInfo.uiDC.realTime;

						// Play sound for anim
						if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_FORCE_JUMP)
						{
							DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveJumpSound, CHAN_LOCAL);
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_ROLL)
						{
							DC->startLocalSound(uiInfo.uiDC.Assets.datapadmoveRollSound, CHAN_LOCAL);
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_SABER)
						{
							// Randomly choose one sound
							const int soundI = Q_irand(1, 6);
							const sfxHandle_t* soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound1;
							if (soundI == 2)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound2;
							}
							else if (soundI == 3)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound3;
							}
							else if (soundI == 4)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound4;
							}
							else if (soundI == 5)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound5;
							}
							else if (soundI == 6)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound6;
							}

							DC->startLocalSound(*soundPtr, CHAN_LOCAL);
						}

						if (datapadMoveData[uiInfo.movesTitleIndex][index].desc)
						{
							Cvar_Set("ui_move_desc", datapadMoveData[uiInfo.movesTitleIndex][index].desc);
						}

						Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
							Cvar_VariableString("g_char_model"),
							Cvar_VariableString("g_char_skin_head"),
							Cvar_VariableString("g_char_skin_torso"),
							Cvar_VariableString("g_char_skin_legs")
						);

						ItemParse_model_g2skin_go(item_def_s, skin);
					}
				}
			}
		}
	}
	else if (feederID == FEEDER_MOVES_TITLES)
	{
		uiInfo.movesTitleIndex = index;
		uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
		const menuDef_t* menu = Menus_FindByName("datapadMovesMenu");

		if (menu)
		{
			const auto item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
				const modelDef_t* modelPtr = static_cast<modelDef_t*>(item_def_s->typeData);
				if (modelPtr)
				{
					ItemParse_model_g2anim_go(item_def_s, uiInfo.movesBaseAnim);
					uiInfo.moveAnimTime = DC->g2hilev_SetAnim(&item_def_s->ghoul2[0], "model_root", modelPtr->g2anim,
						qtrue);
				}
			}
		}
	}
	else if (feederID == FEEDER_MODS)
	{
		uiInfo.modIndex = index;
	}
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			uiInfo.playerSpeciesIndex = index;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		uiInfo.languageCountIndex = index;
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			Cvar_Set("ui_char_skin_head", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			Cvar_Set("ui_char_skin_torso", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			Cvar_Set("ui_char_skin_legs", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name);
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		extern void Item_RunScript(itemDef_t * item_def_item, const char* s); //from ui_shared;
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			Item_RunScript(item, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].actionText);
		}
	}
#ifdef NEW_FEEDER
	else if (feederID == FEEDER_MD_FACTION)
	{
		uiEra = index;
		return;
	}
	else if ((feederID == FEEDER_MD_MODELS) || (feederID == FEEDER_MD_VARIANTS))
	{
		int actual = 0;
#ifdef NEW_FEEDER_V2
		menuDef_t* menu = Menus_FindByName("ingamecharacter");
#endif
		if (feederID == FEEDER_MD_MODELS)
			MD_UI_SelectedTeamHead_SubDivs(index, &actual);
		else
			MD_UI_SelectedTeamHead(index, &actual);

		if (feederID == FEEDER_MD_VARIANTS) {
			index = uiModelIndex + index;
			uiVariantIndex = index;
		}
		if (feederID != FEEDER_MD_VARIANTS) {
			uiModelIndex = actual;
			uiVariantIndex = actual;
			index = actual;
#ifdef NEW_FEEDER_V1
			if (menu) {
				itemDef_t* itemFeeder = Menu_FindItemByName(menu, "variantlist");
				if (itemFeeder) {
					listBoxDef_t* listPtr = static_cast<listBoxDef_t*>(itemFeeder->typeData);
					if (listPtr) {
						listPtr->cursorPos = 0;
					}
					itemFeeder->cursorPos = 0;
				}
			}
#endif
		}

#ifdef NEW_FEEDER_V2
		if (menu) {
			itemDef_t* itemDesc = Menu_FindItemByName(menu, "char_desc");
			if (itemDesc) {
				itemDesc->text = (char*)charMD[uiVariantIndex].desc;
			}
		}
#endif

		if (index >= eraIndex[uiEra] && index < eraIndex[uiEra + 1]) {
			if (Q_strncmp(charMD[index].skin, "model_", 6) == 0)
				Cvar_Set("ui_model", va("%s/%s", charMD[index].model, &charMD[index].skin[6])); //standard model // strip model_
			else
				Cvar_Set("ui_model", va("%s/%s", charMD[index].model, charMD[index].skin));

			Cvar_Set("ui_char_model", charMD[index].model);//UI_Cvar_VariableString("ui_model"));
			Cvar_Set("ui_char_skin", charMD[index].skin);//
		}
	}
#endif

	else if (feederID == FEEDER_DUEL_MAPS)
	{
		// Don't change the index if heading/empty space is selected
		if (duelMaps[index].duelMapBSP != "") {
			duelMapIndex = index;
		}
	}
	else if (feederID == FEEDER_SINGLE_SABER_HILTS)
	{
		if (singleSaberHilts[index].singleSaberHilt != "") {
			saberHiltIndex = index;
			DC->startLocalSound(DC->registerSound("sound/interface/choose_hilt.wav", qfalse), CHAN_LOCAL);
		}
	}
	else if (feederID == FEEDER_STAFF_SABER_HILTS)
	{
		if (staffSaberHilts[index].staffSaberHilt != "") {
			saberHiltIndex = index;
			DC->startLocalSound(DC->registerSound("sound/interface/choose_hilt.wav", qfalse), CHAN_LOCAL);
		}
	}
}

void Key_KeynumToStringBuf(int keynum, char* buf, int buflen);
void Key_GetBindingBuf(int keynum, char* buf, int buflen);

static qboolean UI_Crosshair_HandleKey(int flags, float* special, const int key)
{
#else
// If the game type is siege, hide the addbot button. I would have done a cvar text on that item,
// but it already had one on it.
static void UI_SetBotButton(void)
{
	const int gameType = trap->Cvar_VariableValue("g_gametype");

	const int server = trap->Cvar_VariableValue("sv_running");

	// If in siege or a client, don't show add bot button
	if (gameType == GT_SIEGE || server == 0) // If it's not siege, don't worry about it
	{
		const char* name = "addBot";
		menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

		if (!menu)
		{
			return;
		}

		const itemDef_t* item = Menu_FindItemByName(menu, name);
		if (item)
		{
			Menu_ShowItemByName(menu, name, qfalse);
		}
	}
}

// Update the model cvar and everything is good.
static void UI_UpdateCharacterCvars(void)
{
	char skin[MAX_QPATH] = { 0 };
	char model[MAX_QPATH] = { 0 };
	char head[MAX_QPATH] = { 0 };
	char torso[MAX_QPATH] = { 0 };
	char legs[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("ui_char_model", model, sizeof model);
	trap->Cvar_VariableStringBuffer("ui_char_skin_head", head, sizeof head);
	trap->Cvar_VariableStringBuffer("ui_char_skin_torso", torso, sizeof torso);
	trap->Cvar_VariableStringBuffer("ui_char_skin_legs", legs, sizeof legs);

	Com_sprintf(skin, sizeof skin, "%s/%s|%s|%s",
		model,
		head,
		torso,
		legs
	);

	trap->Cvar_Set("model", skin);

	trap->Cvar_Set("char_color_red", UI_Cvar_VariableString("ui_char_color_red"));
	trap->Cvar_Set("char_color_green", UI_Cvar_VariableString("ui_char_color_green"));
	trap->Cvar_Set("char_color_blue", UI_Cvar_VariableString("ui_char_color_blue"));
	trap->Cvar_Set("ui_selectedmodel_index", "-1");
}

static void UI_GetCharacterCvars(void)
{
	int i = 0;

	trap->Cvar_Set("ui_char_color_red", UI_Cvar_VariableString("char_color_red"));
	trap->Cvar_Set("ui_char_color_green", UI_Cvar_VariableString("char_color_green"));
	trap->Cvar_Set("ui_char_color_blue", UI_Cvar_VariableString("char_color_blue"));

	const char* model = UI_Cvar_VariableString("model");
	char* skin = strrchr(model, '/');
	if (skin && strchr(model, '|')) //we have a multipart custom jedi
	{
		char skinhead[MAX_QPATH] = { 0 };
		char skintorso[MAX_QPATH] = { 0 };
		char skinlower[MAX_QPATH] = { 0 };

		*skin = 0;
		skin++;
		//now get the the individual files

		//advance to second
		char* p2 = strchr(skin, '|');
		assert(p2);
		*p2 = 0;
		p2++;
		Q_strncpyz(skinhead, skin, sizeof skinhead);

		//advance to third
		skin = strchr(p2, '|');
		assert(skin);
		*skin = 0;
		skin++;
		Q_strncpyz(skintorso, p2, sizeof skintorso);

		Q_strncpyz(skinlower, skin, sizeof skinlower);

		trap->Cvar_Set("ui_char_model", model);
		trap->Cvar_Set("ui_char_skin_head", skinhead);
		trap->Cvar_Set("ui_char_skin_torso", skintorso);
		trap->Cvar_Set("ui_char_skin_legs", skinlower);

		for (i = 0; i < uiInfo.playerSpeciesCount; i++)
		{
			if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
			{
				uiInfo.playerSpeciesIndex = i;
				break;
			}
		}
	}
	else
	{
		model = UI_Cvar_VariableString("ui_char_model");
		for (i = 0; i < uiInfo.playerSpeciesCount; i++)
		{
			if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
			{
				uiInfo.playerSpeciesIndex = i;
				return; //FOUND IT, don't fall through
			}
		}
		//nope, didn't find it.
		uiInfo.playerSpeciesIndex = 0; //jic
		trap->Cvar_Set("ui_char_model", uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name);
		trap->Cvar_Set("ui_char_skin_head", "head_a1");
		trap->Cvar_Set("ui_char_skin_torso", "torso_a1");
		trap->Cvar_Set("ui_char_skin_legs", "lower_a1");
	}
}

static void UI_SetSiegeObjectiveGraphicPos(menuDef_t * menu, const char* itemName, const char* cvarName)
{
	const char* holdVal = NULL;
	char* hold_buf = NULL;

	itemDef_t* item = Menu_FindItemByName(menu, itemName);

	if (item)
	{
		char cvarBuf[1024] = { 0 };
		// get cvar data
		trap->Cvar_VariableStringBuffer(cvarName, cvarBuf, sizeof cvarBuf);

		hold_buf = cvarBuf;
		if (String_Parse(&hold_buf, &holdVal))
		{
			item->window.rectClient.x = atof(holdVal);
			if (String_Parse(&hold_buf, &holdVal))
			{
				item->window.rectClient.y = atof(holdVal);
				if (String_Parse(&hold_buf, &holdVal))
				{
					item->window.rectClient.w = atof(holdVal);
					if (String_Parse(&hold_buf, &holdVal))
					{
						item->window.rectClient.h = atof(holdVal);

						item->window.rect.x = item->window.rectClient.x;
						item->window.rect.y = item->window.rectClient.y;

						item->window.rect.w = item->window.rectClient.w;
						item->window.rect.h = item->window.rectClient.h;
					}
				}
			}
		}
	}
}

static void UI_FindCurrentSiegeTeamClass(void)
{
	const int myTeam = (int)trap->Cvar_VariableValue("ui_myteam");
	char* itemname = NULL;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (myTeam != TEAM_RED && myTeam != TEAM_BLUE)
	{
		return;
	}

	// If the player is on a team,
	if (myTeam == TEAM_RED)
	{
		itemDef_t* item = Menu_FindItemByName(menu, "onteam1");
		if (item)
		{
			Item_RunScript(item, item->action);
		}
	}
	else if (myTeam == TEAM_BLUE)
	{
		itemDef_t* item = Menu_FindItemByName(menu, "onteam2");
		if (item)
		{
			Item_RunScript(item, item->action);
		}
	}

	const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

	// Find correct class button and activate it.
	switch (baseClass)
	{
	case SPC_INFANTRY:
		itemname = "class1_button";
		break;
	case SPC_HEAVY_WEAPONS:
		itemname = "class2_button";
		break;
	case SPC_DEMOLITIONIST:
		itemname = "class3_button";
		break;
	case SPC_VANGUARD:
		itemname = "class4_button";
		break;
	case SPC_SUPPORT:
		itemname = "class5_button";
		break;
	case SPC_JEDI:
		itemname = "class6_button";
		break;
	default:
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, itemname);
	if (item)
	{
		Item_RunScript(item, item->action);
	}
}

static void UI_UpdateSiegeObjectiveGraphics(void)
{
	int teamI = 0, objI = 0;

	menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Hiding a bunch of fields because the opening section of the siege menu was getting too long
	Menu_ShowGroup(menu, "class_button", qfalse);
	Menu_ShowGroup(menu, "class_count", qfalse);
	Menu_ShowGroup(menu, "feeders", qfalse);
	Menu_ShowGroup(menu, "classdescription", qfalse);
	Menu_ShowGroup(menu, "minidesc", qfalse);
	Menu_ShowGroup(menu, "obj_longdesc", qfalse);
	Menu_ShowGroup(menu, "objective_pic", qfalse);
	Menu_ShowGroup(menu, "stats", qfalse);
	Menu_ShowGroup(menu, "forcepowerlevel", qfalse);

	// Get objective icons for each team
	for (teamI = 1; teamI < 3; teamI++)
	{
		for (objI = 1; objI < 8; objI++)
		{
			Menu_SetItemBackground(menu, va("tm%i_icon%i", teamI, objI),
				va("*team%i_objective%i_mapicon", teamI, objI));
			Menu_SetItemBackground(menu, va("tm%i_l_icon%i", teamI, objI),
				va("*team%i_objective%i_mapicon", teamI, objI));
		}
	}

	// Now get their placement on the map
	for (teamI = 1; teamI < 3; teamI++)
	{
		for (objI = 1; objI < 8; objI++)
		{
			UI_SetSiegeObjectiveGraphicPos(menu, va("tm%i_icon%i", teamI, objI),
				va("team%i_objective%i_mappos", teamI, objI));
		}
	}
}

saber_colors_t TranslateSaberColor(const char* name);

static void UI_UpdateSaberCvars(void)
{
	trap->Cvar_Set("saber1", UI_Cvar_VariableString("ui_saber"));
	trap->Cvar_Set("saber2", UI_Cvar_VariableString("ui_saber2"));

	saber_colors_t colorI = TranslateSaberColor(UI_Cvar_VariableString("ui_saber_color"));
	trap->Cvar_Set("color1", va("%d", colorI));
	trap->Cvar_Set("g_saber_color", UI_Cvar_VariableString("ui_saber_color"));

	colorI = TranslateSaberColor(UI_Cvar_VariableString("ui_saber2_color"));
	trap->Cvar_Set("color2", va("%d", colorI));
	trap->Cvar_Set("g_saber2_color", UI_Cvar_VariableString("ui_saber2_color"));
}

// More hard coded goodness for the menus.
static void UI_SetSaberBoxesandHilts(void)
{
	qboolean getBig = qfalse;
	char sType[MAX_QPATH] = { 0 };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return;
	}

	trap->Cvar_VariableStringBuffer("ui_saber_type", sType, sizeof sType);

	if (Q_stricmp("dual", sType) != 0)
	{
		getBig = qtrue;
	}

	else if (Q_stricmp("staff", sType) != 0)
	{
		getBig = qtrue;
	}

	if (!getBig)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "box2middle");

	if (item)
	{
		item->window.rect.x = 212;
		item->window.rect.y = 126;
		item->window.rect.w = 219;
		item->window.rect.h = 44;
	}

	item = Menu_FindItemByName(menu, "box2bottom");

	if (item)
	{
		item->window.rect.x = 212;
		item->window.rect.y = 170;
		item->window.rect.w = 219;
		item->window.rect.h = 60;
	}

	item = Menu_FindItemByName(menu, "box3middle");

	if (item)
	{
		item->window.rect.x = 418;
		item->window.rect.y = 126;
		item->window.rect.w = 219;
		item->window.rect.h = 44;
	}

	item = Menu_FindItemByName(menu, "box3bottom");

	if (item)
	{
		item->window.rect.x = 418;
		item->window.rect.y = 170;
		item->window.rect.w = 219;
		item->window.rect.h = 60;
	}
}

extern qboolean UI_SaberSkinForSaber(const char* saber_name, char* saberSkin);
extern qboolean ItemParse_asset_model_go(itemDef_t * item, const char* name, int* runTimeLength);
extern qboolean ItemParse_model_g2skin_go(itemDef_t * item, const char* skinName);

static void UI_UpdateSaberColor(qboolean second_saber)
{
	char str[32] = { 0 };

	// Saber 1 RGB
	Com_sprintf(str, sizeof(str), "%i,%i,%i",
		ui_rgb_saber_red.integer,
		ui_rgb_saber_green.integer,
		ui_rgb_saber_blue.integer);

	trap->Cvar_Set("rgb_saber1", str);

	// Saber 2 RGB
	Com_sprintf(str, sizeof(str), "%i,%i,%i",
		ui_rgb_saber2_red.integer,

		ui_rgb_saber2_green.integer,
		ui_rgb_saber2_blue.integer);

	trap->Cvar_Set("rgb_saber2", str);
}

const char* SaberColorToString(saber_colors_t color);
void ParseRGBSaber(char* str, vec3_t c);
void UI_ParseScriptedSaber(char* script, int snum);

static void UI_GetSaberCvars(void)
{
	char strgb1[64] = { 0 }, strgb2[64] = { 0 };
	char scr1[256] = { 0 }, scr2[256] = { 0 };
	vec3_t c1 = { 0 }, c2 = { 0 };

	trap->Cvar_Set("ui_saber", UI_Cvar_VariableString("saber1"));
	trap->Cvar_Set("ui_saber2", UI_Cvar_VariableString("saber2"));

	trap->Cvar_Set("g_saber_color", SaberColorToString(trap->Cvar_VariableValue("color1")));
	trap->Cvar_Set("g_saber2_color", SaberColorToString(trap->Cvar_VariableValue("color2")));

	trap->Cvar_Set("ui_saber_color", UI_Cvar_VariableString("g_saber_color"));
	trap->Cvar_Set("ui_saber2_color", UI_Cvar_VariableString("g_saber2_color"));

	strncpy(strgb1, UI_Cvar_VariableString("rgb_saber1"), sizeof strgb1);
	strncpy(strgb2, UI_Cvar_VariableString("rgb_saber2"), sizeof strgb2);

	ParseRGBSaber(strgb1, c1);
	ParseRGBSaber(strgb2, c2);

	trap->Cvar_Set("ui_rgb_saber_red", va("%f", c1[0]));
	trap->Cvar_Set("ui_rgb_saber_green", va("%f", c1[1]));
	trap->Cvar_Set("ui_rgb_saber_blue", va("%f", c1[2]));

	trap->Cvar_Set("ui_rgb_saber2_red", va("%f", c2[0]));
	trap->Cvar_Set("ui_rgb_saber2_green", va("%f", c2[1]));
	trap->Cvar_Set("ui_rgb_saber2_blue", va("%f", c2[2]));

	strncpy(scr1, UI_Cvar_VariableString("rgb_script1"), sizeof scr1);
	strncpy(scr2, UI_Cvar_VariableString("rgb_script2"), sizeof scr2);

	if (scr1[0] != ':')
	{
		trap->Cvar_Set("rgb_script1", ":255,0,255:500:0,0,255:500:");
		strncpy(scr1, ":255,0,255:500:0,0,255:500:\0", sizeof scr1);
	}
	if (scr2[0] != ':')
	{
		trap->Cvar_Set("rgb_script2", ":0,255,255:500:0,0,255:500:");
		strncpy(scr2, ":0,255,255:500:0,0,255:500:\0", sizeof scr2);
	}

	UI_ParseScriptedSaber(scr1, 0);
	UI_ParseScriptedSaber(scr2, 1);
}

extern qboolean ItemParse_model_g2anim_go(itemDef_t * item, const char* animName);

void UI_UpdateCharacterSkin(void)
{
	char skin[MAX_QPATH] = { 0 };
	char model_path[MAX_QPATH] = { 0 };
	char head[MAX_QPATH] = { 0 };
	char torso[MAX_QPATH] = { 0 };
	char legs[MAX_QPATH] = { 0 };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "character");

	if (!item && UI_InDatapad())
	{
		return; // (a page of the datapad without the figure)
	}

	if (!item)
	{
		// (2026-12-26) the focused page has no such preview (a script of the page before it can still run): nothing to
		// show. It was a fatal error and ended the game ("uimenu welcomeMenu" in SP's main menu)
		Com_Printf(S_COLOR_YELLOW "UI_UpdateCharacterSkin: no item (character) in menu (%s)\n", menu->window.name);
		return;
	}

	if (!Q_stricmp(menu->window.name, "ingamecharacter"))
	{
		MD_UpdateCharacterSkin(item);
		return;
	}

	trap->Cvar_VariableStringBuffer("ui_char_model", model_path, sizeof model_path);
	trap->Cvar_VariableStringBuffer("ui_char_skin_head", head, sizeof head);
	trap->Cvar_VariableStringBuffer("ui_char_skin_torso", torso, sizeof torso);
	trap->Cvar_VariableStringBuffer("ui_char_skin_legs", legs, sizeof legs);

	Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
		model_path,
		head,
		torso,
		legs
	);

	ItemParse_model_g2skin_go(item, skin);
}

// Profile menu (ingame_player): the player's own character in its "character" model item, from the "model" cvar:
// "model", "model/skin" (model_<skin>.skin) or "model/head|torso|lower" (multipart). DH 2026-10-27.
static void MD_ShowPlayerModel(void)
{
	char model[MAX_QPATH] = { 0 };
	char path[MAX_QPATH] = { 0 };
	int animRunLength = 0;
	const menuDef_t* menu = Menu_GetFocused();
	itemDef_t* item = menu ? Menu_FindItemByName(menu, "character") : NULL;

	if (!item)
	{
		return;
	}

	trap->Cvar_VariableStringBuffer("model", model, sizeof model);
	char* skin = strchr(model, '/');
	if (skin)
	{
		*skin++ = 0;
	}
	if (!model[0])
	{
		return;
	}

	// The figure is drawn with ui_char_color_*, so give it the player's saved tint
	trap->Cvar_Set("ui_char_color_red", UI_Cvar_VariableString("char_color_red"));
	trap->Cvar_Set("ui_char_color_green", UI_Cvar_VariableString("char_color_green"));
	trap->Cvar_Set("ui_char_color_blue", UI_Cvar_VariableString("char_color_blue"));

	ItemParse_model_g2anim_go(item, ui_char_anim.string);
	Com_sprintf(path, sizeof path, "models/players/%s/model.glm", model);
	ItemParse_asset_model_go(item, path, &animRunLength);

	if (!skin || !skin[0])
	{
		Com_sprintf(path, sizeof path, "models/players/%s/model_default.skin", model);
	}
	else if (strchr(skin, '|'))
	{
		Com_sprintf(path, sizeof path, "models/players/%s/|%s", model, skin);
	}
	else
	{
		Com_sprintf(path, sizeof path, "models/players/%s/model_%s.skin", model, skin);
	}
	ItemParse_model_g2skin_go(item, path);
}

const char* saberSingleHiltInfo[MAX_SABER_HILTS];
const char* saberStaffHiltInfo[MAX_SABER_HILTS];

qboolean UI_SaberProperNameForSaber(const char* saber_name, char* saberProperName);
void WP_SaberGetHiltInfo(const char* singleHilts[MAX_SABER_HILTS], const char* staffHilts[MAX_SABER_HILTS]);

// MovieDuels: the hilt lists of the SP saber menus (MD SP ui_main.cpp singleSaberHilts / staffSaberHilts: same
// names and order, with the MP saber names), shown by the big hilt list (FEEDER_SINGLE_SABER_HILTS /
// FEEDER_STAFF_SABER_HILTS) of the MP saber menus. Any other MP hilt the SP lists don't have follows at the end.
typedef struct
{
	const char* name; // menu text (string reference)
	const char* hilt; // MP saber
} mdSaberHilt_t;

static const mdSaberHilt_t mdSingleSaberHilts[] = {
	{ "@MENUS_SINGLE_HILT1",                 "saber_1" },
	{ "@MENUS_SINGLE_HILT2",                 "saber_2" },
	{ "@MENUS_SINGLE_HILT3",                 "saber_3" },
	{ "@MENUS_SINGLE_HILT4",                 "saber_4" },
	{ "@MENUS_SINGLE_HILT5",                 "saber_5" },
	{ "@MENUS_SINGLE_HILT6",                 "saber_6" },
	{ "@MENUS_SINGLE_HILT7",                 "saber_7" },
	{ "@MENUS_SINGLE_HILT8",                 "saber_8" },
	{ "@MENUS_SINGLE_HILT9",                 "saber_9" },
	{ "@MD_MENU_SABER_AAYLA",                "aayla_mp" },
	{ "@MD_MENU_SABER_AHSOKA",               "ahsoka_mp" },
	{ "@MD_MENU_SABER_AHSOKA_SHORT",         "ahsoka_short_mp" },
	{ "@MD_MENU_SABER_AHSOKA_REBELS",        "ahsoka_reb1_mp" },
	{ "@MD_MENU_SABER_AHSOKA_REBELS_SHORT",  "ahsoka_reb2_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP2",           "anakin_ep2_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP3",           "anakin_ep3_mp" },
	{ "@MD_MENU_SABER_VENTRESS_CW",          "ventress_cw_mp" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",         "ventress_tcw_mp" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",         "ventress2_tcw_mp" },
	{ "@MD_MENU_SABER_ASHARAD",              "asharad_mp" },
	{ "@MD_MENU_SABER_ASHARAD_ALT",          "asharad2_mp" },
	{ "@MD_MENU_SABER_BARRISS",              "barriss_mp" },
	{ "@MD_MENU_SABER_BASTILA",              "bastila_single_mp" },
	{ "@MD_MENU_SABER_BOC",                  "Boc_mp" },
	{ "@MD_MENU_SABER_CAL_KESTIS",           "cal_mp" },
	{ "@MD_MENU_SABER_CAL_KESTIS",           "cal_js_mp" },
	{ "@MD_MENU_SABER_CAL_KESTIS",           "cal_cg_js_mp" },
	{ "@MD_MENU_SABER_COLEMAN",              "coleman_mp" },
	{ "@MD_MENU_SABER_COUNT_DOOKU",          "dooku2_mp" },
	{ "@MD_MENU_SABER_COUNT_DOOKU_TFU",      "dooku_tfu_mp" },
	{ "@MD_MENU_SABER_DAGAN",                "dagan_mp" },
	{ "@MD_MENU_SABER_DARKSABER_TCW",        "darksaber_tcw_mp" },
	{ "@MD_MENU_SABER_DARKSABER_REBELS",     "darksaber_reb_mp" },
	{ "@MD_MENU_SABER_DARKSABER_TM",         "darksaber_tm_mp" },
	{ "@MD_MENU_SABER_D_DESOLOUS",           "desolous_mp" },
	{ "@MD_MENU_SABER_D_MAUL",               "single_maul_mp" },
	{ "@MD_MENU_SABER_BANE",                 "bane_mp" },
	{ "@MD_MENU_SABER_MALGUS",               "malgus_mp" },
	{ "@MD_MENU_SABER_MALAK",                "malak_mp" },
	{ "@MD_MENU_SABER_NIHILUS",              "nihilus_mp" },
	{ "@MD_MENU_SABER_D_SIDIOUS",            "sidious_mp" },
	{ "@MD_MENU_SABER_D_SIDIOUS_ALT",        "sidious2_mp" },
	{ "@MD_MENU_SABER_D_VADER_EP3",          "vader_ro_mp" },
	{ "@MD_MENU_SABER_D_VADER_EP4",          "vader_ep4_mp" },
	{ "@MD_MENU_SABER_D_VADER_EP5",          "vader_mp" },
	{ "@MD_MENU_SABER_D_VADER_EP6",          "vader_ep6_mp" },
	{ "@MD_MENU_SABER_DEPA",                 "depa_mp" },
	{ "@MD_MENU_SABER_EVEN",                 "even_piell_mp" },
	{ "@MD_MENU_SABER_EZRA",                 "ezra_mp" },
	{ "@MD_MENU_SABER_EZRA_S3",              "ezra2_mp" },
	{ "@MD_MENU_SABER_GALEN_MAREK",          "galenmarek_mp" },
	{ "@MD_MENU_SABER_GALEN_MAREK_ALT",      "galenmarek_alt_mp" },
	{ "@MD_MENU_SABER_GALEN_MAREK_CJR",      "galenmarek_cjr_mp" },
	{ "@MD_MENU_SABER_GORC",                 "Gorc_mp" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR",      "inquisitor_single_mp" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR_OWK",  "inquisitor_owk_single_mp" },
	{ "@MD_MENU_SABER_FIFTHBROTHER",         "inquisitor2_single_mp" },
	{ "@MD_MENU_SABER_SEVENTHSISTER",        "inquisitor3_single_mp" },
	{ "@MD_MENU_SABER_JEREC",                "jerec_mp" },
	{ "@MD_MENU_SABER_JOLEE",                "jolee_mp" },
	{ "@MD_MENU_SABER_KANAN",                "kanan_mp" },
	{ "@MD_MENU_SABER_KYLE",                 "kyle_mp" },
	{ "@MD_MENU_SABER_KI_ADI",               "mundi_mp" },
	{ "@MD_MENU_SABER_KYLO",                 "kylo_ren_mp" },
	{ "@MD_MENU_SABER_LEIA_EP9",             "leia_ep9_mp" },
	{ "@MD_MENU_SABER_LUKE_EP4",             "luke_ep4_mp" },
	{ "@MD_MENU_SABER_LUKE_EP5",             "luke_ep5_mp" },
	{ "@MD_MENU_SABER_LUKE_EP6",             "luke_ep6_mp" },
	{ "@MD_MENU_SABER_LUMINARA",             "luminara_mp" },
	{ "@MD_MENU_SABER_MACE_EP1",             "windu_ep1_mp" },
	{ "@MD_MENU_SABER_MACE",                 "windu_mp" },
	{ "@MD_MENU_SABER_MARA",                 "mara_mp" },
	{ "@MD_MENU_SABER_MARA_MOTS",            "mara_mots_mp" },
	{ "@MD_MENU_SABER_MAW",                  "Maw_mp" },
	{ "@MD_MENU_SABER_OBI_EP1",              "obiwan_ep1_mp" },
	{ "@MD_MENU_SABER_OBI_EP3",              "obiwan_ep3_mp" },
	{ "@MD_MENU_SABER_OBI_OWK",              "obiwan_owk_mp" },
	{ "@MD_MENU_SABER_OBI_EP4",              "obiwan_ep4_mp" },
	{ "@MD_MENU_SABER_OPPO",                 "oppo_mp" },
	{ "@MD_MENU_SABER_PIC",                  "Pic_mp" },
	{ "@MD_MENU_SABER_PLO",                  "plo_koon_mp" },
	{ "@MD_MENU_SABER_QUI",                  "quigon_mp" },
	{ "@MD_MENU_SABER_QUINLAN",              "quinlan_mp" },
	{ "@MD_MENU_SABER_RAHN",                 "rahn_mp" },
	{ "@MD_MENU_SABER_KOTA",                 "kota_mp" },
	{ "@MD_MENU_SABER_REY_EP7",              "rey_ep7_mp" },
	{ "@MD_MENU_SABER_REY_EP8",              "rey_ep8_mp" },
	{ "@MD_MENU_SABER_REY_EP9",              "rey_ep9_mp" },
	{ "@MD_MENU_SABER_REY2_EP9",             "rey2_ep9_mp" },
	{ "@MD_MENU_SABER_REY_DARKFOLD_EP9",     "rey_darkfold_ep9_mp" },
	{ "@MD_MENU_SABER_REVAN",                "revan_mp" },
	{ "@MD_MENU_SABER_RIG_NEMA",             "rig_mp" },
	{ "@MD_MENU_SABER_SAESSEE",              "saesee_mp" },
	{ "@MD_MENU_SABER_SARISS",               "Sariss_mp" },
	{ "@MD_MENU_SABER_SHAAK",                "shaak_mp" },
	{ "@MD_MENU_SABER_STALKER",              "sith_stalker_mp" },
	{ "@MD_MENU_SABER_STALKER2",             "sith_stalker2_mp" },
	{ "@MD_MENU_SABER_STARKILLER",           "starkiller_mp" },
	{ "@MD_MENU_SABER_TARON",                "malicos_mp" },
	{ "@MD_MENU_SABER_TAVION",               "tavion_mp" },
	{ "@MD_MENU_SABER_YARAEL",               "yarael_mp" },
	{ "@MD_MENU_SABER_YODA",                 "yoda_mp" },
	{ "@MD_MENU_SABER_YUN",                  "yun_mp" },
	// MovieDuels Update 9 (2026-11-02): the MP sabers that were only at the end of the list, and the new MP copies
	{ "@MD_MENU_SABER_ADI_GALLIA",           "adi_gallia_mp" },
	{ "@MD_MENU_SABER_AHSOKA_ALT",           "ahsoka_alt_mp" },
	{ "@MD_MENU_SABER_AHSOKA_SHORT_ALT",     "ahsoka_short_alt_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP2_M",         "anakin_ep2_m_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP2B_M",        "anakin_ep2b_m_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP2B",          "anakin_ep2b_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP3_JT_M",      "anakin_ep3_jt_m_mp" },
	{ "@MD_MENU_SABER_ANAKIN_EP3_M",         "anakin_ep3_m_mp" },
	{ "@MD_MENU_SABER_BAYLAN",               "baylan_mp" },
	{ "@MD_MENU_SABER_CYBERNINJA",           "cyberninja_mp" },
	{ "@MD_MENU_SABER_DESANN",               "desann_mp" },
	{ "@MD_MENU_SABER_DESOLOUS_SHIELD",      "desolous_shield_mp" },
	{ "@MD_MENU_SABER_DOOKU_JEDI",           "dooku_jedi_mp" },
	{ "@MD_MENU_SABER_DRALLIG",              "drallig_mp" },
	{ "@MD_MENU_SABER_VIBROSWORD",           "droid_vibrosword_mp" },
	{ "@MD_MENU_SABER_DUAL_MAUL_SINGLE",     "dual_maul_single_mp" },
	{ "@MD_MENU_SABER_ELECTRO_BATON",        "electro_baton_mp" },
	{ "@MD_MENU_SABER_ELECTRO_BISENTO",      "electro-bisento_mp" },
	{ "@MD_MENU_SABER_ELECTRO_CHAIN_WHIP",   "electro-chain_whip_mp" },
	{ "@MD_MENU_SABER_FISTO",                "fisto_mp" },
	{ "@MD_MENU_SABER_FORCE_PIKE",           "forcepike_mp" },
	{ "@MD_MENU_SABER_GAMMOREAN_BATTLE_AXE", "gammobaxe_mp" },
	{ "@MD_MENU_SABER_GAMMOBAXE2",           "gammobaxe2_mp" },
	{ "@MD_MENU_SABER_GREEVEEB4",            "greeveeb4_mp" },
	{ "@MD_MENU_SABER_GREEVEEG4",            "greeveeg4_mp" },
	{ "@MD_MENU_SABER_GRIEVOUS",             "grievous_mp" },
	{ "@MD_MENU_SABER_GUNGAN_SHIELD",        "gungan_shield_mp" },
	{ "@MD_MENU_SABER_INDARA",               "indara_mp" },
	{ "@MD_MENU_SABER_INQUISITOR_SHOTO",     "inquisitor_shoto_mp" },
	{ "@MD_MENU_SABER_INQUISITOR4_SINGLE",   "inquisitor4_single_mp" },
	{ "@MD_MENU_SABER_INQUISITOR5_SINGLE",   "inquisitor5_single_mp" },
	{ "@MD_MENU_SABER_INQUISITOR6_SINGLE",   "inquisitor6_single_mp" },
	{ "@MD_MENU_SABER_INQUISITOR7_SINGLE",   "inquisitor7_single_mp" },
	{ "@MD_MENU_SABER_INQUISITOR8_SINGLE",   "inquisitor8_single_mp" },
	{ "@MD_MENU_SABER_JOCASTA_NU",           "jocasta_nu_mp" },
	{ "@MD_MENU_SABER_JUHANI",               "juhani_mp" },
	{ "@MD_MENU_SABER_KELNACCA",             "kelnacca_mp" },
	{ "@MD_MENU_SABER_KYLE_BOSS",            "kyle_boss_mp" },
	{ "@MD_MENU_SABER_LUKE",                 "luke_mp" },
	{ "@MD_MENU_SABER_MANDO_ARM",            "mando_arm_mp" },
	{ "@MD_MENU_SABER_MANDO_ARM2",           "mando_arm2_mp" },
	{ "@MD_MENU_SABER_MILITIA_STUN_BATON",   "militia_baton_mp" },
	{ "@MD_MENU_SABER_LUKE_CONCEPT",         "mqstarkiller_mp" },
	{ "@MD_MENU_SABER_D_VADER_CONCEPT",      "mqvader_mp" },
	{ "@MD_MENU_SABER_OBIWAN_EP1_M",         "obiwan_ep1_m_mp" },
	{ "@MD_MENU_SABER_OBIWAN_EP2B_M",        "obiwan_ep2b_m_mp" },
	{ "@MD_MENU_SABER_OBIWAN_EP2B",          "obiwan_ep2b_mp" },
	{ "@MD_MENU_SABER_OBIWAN_EP3_M",         "obiwan_ep3_m_mp" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_DAGGER", "purge_dagger_mp" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_HAMMER", "purge_hammer_mp" },
	{ "@MD_MENU_SABER_QIMIR",                "qimir_mp" },
	{ "@MD_MENU_SABER_QUIGON_M",             "quigon_m_mp" },
	{ "@MD_MENU_SABER_REBORN",               "reborn" },
	{ "@MD_MENU_SABER_REN",                  "ren_mp" },
	{ "@MD_MENU_SABER_REVAN_JEDI",           "revan_jedi_mp" },
	{ "@MD_MENU_SABER_REVAN2",               "revan2_mp" },
	{ "@MD_MENU_SABER_RIOT_BATON",           "riot_baton_mp" },
	{ "@MD_MENU_SABER_RIOT_SHIELD",          "riot_shield_mp" },
	{ "@MD_MENU_SABER_SHIN",                 "shin_mp" },
	{ "@MD_MENU_SABER_SIDIOUS_M",            "sidious_m_mp" },
	{ "@MD_MENU_SABER_SIDIOUS2_M",           "sidious2_m_mp" },
	{ "@MD_MENU_SABER_SINUBE",               "sinube_mp" },
	{ "@MD_MENU_SABER_SION",                 "sion_mp" },
	{ "@MD_MENU_SABER_SITH_SWORD",           "sith_sword_mp" },
	{ "@MD_MENU_SABER_SOL",                  "sol_mp" },
	{ "@MD_MENU_SABER_STUN_BATON",           "stunbaton_mp" },
	{ "@MD_MENU_SABER_TALON",                "talon_mp" },
	{ "@MD_MENU_SABER_TEMPLE_GUARD2_FOLDED", "temple_guard2_folded_mp" },
	{ "@MD_MENU_SABER_TEMPLE_GUARD2_SINGLE", "temple_guard2_single_mp" },
	{ "@MD_MENU_SABER_VADER_EP4_M",          "vader_ep4_m_mp" },
	{ "@MD_MENU_SABER_VADER_EP6_M",          "vader_ep6_m_mp" },
	{ "@MD_MENU_SABER_VADER_M",              "vader_m_mp" },
	{ "@MD_MENU_SABER_VADER_RO_M",           "vader_ro_m_mp" },
	{ "@MD_MENU_SABER_VERNESTRA",            "vernestra_mp" },
	{ "@MD_MENU_SABER_VIBRO_ARBIR_BLADES",   "vibro-arbir_blades_mp" },
	{ "@MD_MENU_SABER_VIBRO_VOLUGE",         "vibro-voluge_mp" },
	{ "@MD_MENU_SABER_VISAS",                "visas_mp" },
	{ "@MD_MENU_SABER_WINDU_M",              "windu_m_mp" },
	{ "@MD_MENU_SABER_YADDLE",               "yaddle_mp" },
	{ "@MD_MENU_SABER_YOUNGLING",            "youngling_mp" },
};

static const mdSaberHilt_t mdStaffSaberHilts[] = {
	{ "@MENUS_STAFF_HILT1",                  "staff_1" },
	{ "@MENUS_STAFF_HILT2",                  "staff_2" },
	{ "@MENUS_STAFF_HILT3",                  "staff_3" },
	{ "@MENUS_STAFF_HILT4",                  "staff_4" },
	{ "@MENUS_STAFF_HILT5",                  "staff_5" },
	{ "@MD_MENU_SABER_VENTRESS_CW",          "ventress_cw_dual_mp" },
	{ "@MD_MENU_SABER_VENTRESS_TCW",         "ventress_tcw_dual_mp" },
	{ "@MD_MENU_SABER_CAL_KESTIS",           "cal_staff_mp" },
	{ "@MD_MENU_SABER_CAL_KESTIS",           "cal_staff_js_mp" },
	{ "@MD_MENU_SABER_DAGAN_STAFF",          "dagan_staff_mp" },
	{ "@MD_MENU_SABER_D_MAUL_STAFF",         "dual_maul_mp" },
	{ "@MD_MENU_SABER_D_MAUL_TCW",           "maul_tcw_mp" },
	{ "@MD_MENU_SABER_D_MAUL_REBELS",        "maul_rebels_mp" },
	{ "@MD_MENU_SABER_D_PHOBOS",             "phobos_mp" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR",      "inquisitor_mp" },
	{ "@MD_MENU_SABER_GRANDINQUISITOR_OWK",  "inquisitor_owk_mp" },
	{ "@MD_MENU_SABER_FIFTHBROTHER",         "inquisitor2_mp" },
	{ "@MD_MENU_SABER_SEVENTHSISTER",        "inquisitor3_mp" },
	{ "@MD_MENU_SABER_EIGHTHBROTHER",        "inquisitor4_mp" },
	{ "@MD_MENU_SABER_REY_DARKSTAFF_EP9",    "rey_darkstaff_ep9_mp" },
	{ "@MD_MENU_SABER_SAVAGE",               "dual_opress_mp" },
	{ "@MD_MENU_SABER_JT_GUARD",             "temple_guard_mp" },
	{ "@MD_MENU_SABER_BASTILA",              "bastila_staff_mp" },
	// MovieDuels Update 9 (2026-11-02): the MP sabers that were only at the end of the list, and the new MP copies
	{ "@MD_MENU_SABER_ARC_SHIV_DUAL",        "arc_shiv_dual_mp" },
	{ "@MD_MENU_SABER_ARC_SHIV",             "arc_shiv_mp" },
	{ "@MD_MENU_SABER_ELECTROSTAFF",         "electrostaff_mp" },
	{ "@MD_MENU_SABER_GALENMAREK_CJR_M",     "galenmarek_cjr_m_mp" },
	{ "@MD_MENU_SABER_GUNGAN_BATTLE_STAFF",  "gungan_battle_staff_mp" },
	{ "@MD_MENU_SABER_INQUISITOR_CROW",      "inquisitor_crow_mp" },
	{ "@MD_MENU_SABER_INQUISITOR5",          "inquisitor5_mp" },
	{ "@MD_MENU_SABER_SECONDSISTER",         "inquisitor6_mp" },
	{ "@MD_MENU_SABER_THIRDSISTER",          "inquisitor7_mp" },
	{ "@MD_MENU_SABER_INQUISITOR8",          "inquisitor8_mp" },
	{ "@MD_MENU_SABER_MAGNAGUARD_STAFF",     "magnaguard_staff_mp" },
	{ "@MD_MENU_SABER_MAGNAGUARD_STAFF_YELLOW", "magnaguard_staff2_mp" },
	{ "@MD_MENU_SABER_PHASMA_QUICKSILVER_BATON", "phasma_baton_mp" },
	{ "@MD_MENU_SABER_PIKESABER",            "pikesaber_mp" },
	{ "@MD_MENU_SABER_PONG_KRELL",           "pong_krell_mp" },
	{ "@MD_MENU_SABER_PURGE_TROOPER_STAFF",  "purge_staff_mp" },
	{ "@MD_MENU_SABER_REY_QUARTERSTAFF",     "rey_qs_mp" },
	{ "@MD_MENU_SABER_SABER_TRILLA",         "saber_trilla_mp" },
	{ "@MD_MENU_SABER_SITH_STALKER_M",       "sith_stalker_m_mp" },
	{ "@MD_MENU_SABER_STARKILLER_M",         "starkiller_m_mp" },
	{ "@MD_MENU_SABER_TEMPLE_GUARD_REB",     "temple_guard_reb_mp" },
	{ "@MD_MENU_SABER_TUSKEN_CHIEFTAIN_GAFFI", "tusken_chieftain_gaffi_mp" },
	{ "@MD_MENU_SABER_VIBRO_ARBIR_BLADES_STAFF", "vibro-arbir_blades_staff_mp" },
};

typedef struct
{
	const char* hilt[MAX_SABER_HILTS];
	const char* name[MAX_SABER_HILTS]; // string reference, NULL = the saber's own name
	int count;
} mdSaberHiltList_t;

static mdSaberHiltList_t mdSingleHiltList, mdStaffHiltList;
static int mdSaberHiltIndex = 0;

static qboolean MD_HiltLoaded(const char* hilt, const char** loaded)
{
	for (int i = 0; i < MAX_SABER_HILTS && loaded[i]; i++)
	{
		if (!Q_stricmp(loaded[i], hilt))
		{
			return qtrue;
		}
	}
	return qfalse;
}

static void MD_BuildSaberHiltList(mdSaberHiltList_t * list, const mdSaberHilt_t * table, const int table_count,
	const char** loaded)
{
	list->count = 0;

	for (int i = 0; i < table_count && list->count < MAX_SABER_HILTS; i++)
	{
		if (MD_HiltLoaded(table[i].hilt, loaded))
		{
			list->hilt[list->count] = table[i].hilt;
			list->name[list->count] = table[i].name;
			list->count++;
		}
	}

	for (int i = 0; i < MAX_SABER_HILTS && loaded[i] && list->count < MAX_SABER_HILTS; i++)
	{
		int j = 0;
		for (j = 0; j < table_count; j++)
		{
			if (!Q_stricmp(loaded[i], table[j].hilt))
			{
				break;
			}
		}
		if (j == table_count)
		{
			list->hilt[list->count] = loaded[i];
			list->name[list->count] = NULL;
			list->count++;
		}
	}
}

// after WP_SaberGetHiltInfo (uiScript getsaberhiltinfo, run by the saber menus' onOpen)
static void MD_BuildSaberHiltLists(void)
{
	MD_BuildSaberHiltList(&mdSingleHiltList, mdSingleSaberHilts, (int)ARRAY_LEN(mdSingleSaberHilts), saberSingleHiltInfo);
	MD_BuildSaberHiltList(&mdStaffHiltList, mdStaffSaberHilts, (int)ARRAY_LEN(mdStaffSaberHilts), saberStaffHiltInfo);
	if (mdSaberHiltIndex >= mdSingleHiltList.count && mdSaberHiltIndex >= mdStaffHiltList.count)
	{
		mdSaberHiltIndex = 0;
	}
}

static qboolean MD_HiltInList(const mdSaberHiltList_t * list, const char* hilt)
{
	for (int i = 0; i < list->count; i++)
	{
		if (!Q_stricmp(list->hilt[i], hilt))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// a staff (two blades on one hilt): the staff hilt list, or a saber whose sabers.cfg type is a SABER_STAFF kind
static qboolean MD_IsStaffSaber(const char* saber)
{
	char saberTypeString[MAX_QPATH] = { 0 };

	if (MD_HiltInList(&mdStaffHiltList, saber))
	{
		return qtrue;
	}
	return UI_SaberTypeForSaber(saber, saberTypeString) && !Q_stricmpn(saberTypeString, "SABER_STAFF", 11)
		? qtrue : qfalse;
}

// a saber the menu can use as one of one or two sabers ("" and "none" are no saber)
static qboolean MD_IsSingleSaber(const char* saber)
{
	return saber[0] && Q_stricmp(saber, "none") && !MD_IsStaffSaber(saber) ? qtrue : qfalse;
}

// The saber menus show one saber, the staff (Staff style) or two sabers (Dual style), placed like SP's
static void MD_PlaceMenuSabers(const qboolean dual)
{
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}
	itemDef_t* item = Menu_FindItemByName(menu, "saber");
	if (item)
	{
		item->window.rect.y = (dual ? -207 : -182) + menu->window.rect.y;
	}
	item = Menu_FindItemByName(menu, "saber2");
	if (item)
	{
		item->window.rect.y = (dual ? -156 : -182) + menu->window.rect.y;
	}
}
static void UI_UpdateSaberHilt(qboolean secondSaber);

// uiScript md_saberstyletype, the Lightsaber Style button of the saber menus: Dual style = two sabers, Staff style =
// the staff, the other styles one saber (2026-10-27, DH). Keeps the hilts picked when they fit the new type.
static void MD_SaberTypeFromStyle(void)
{
	const int style = (int)trap->Cvar_VariableValue("saberStyleDescriptions");
	char saber[MAX_QPATH] = { 0 };
	char saber2[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("ui_saber", saber, sizeof saber);
	trap->Cvar_VariableStringBuffer("ui_saber2", saber2, sizeof saber2);

	if (style == 4)
	{
		trap->Cvar_Set("ui_saber_type", "staff");
		if (!MD_IsStaffSaber(saber))
		{
			trap->Cvar_Set("ui_saber", mdStaffHiltList.count ? mdStaffHiltList.hilt[0] : DEFAULT_SABER_STAFF);
		}
		trap->Cvar_Set("ui_saber2", "none");
	}
	else
	{
		trap->Cvar_Set("ui_saber_type", style == 3 ? "dual" : "single");
		if (!MD_IsSingleSaber(saber))
		{
			Q_strncpyz(saber, mdSingleHiltList.count ? mdSingleHiltList.hilt[0] : DEFAULT_SABER, sizeof saber);
			trap->Cvar_Set("ui_saber", saber);
		}
		if (style == 3)
		{
			trap->Cvar_Set("ui_saber2", MD_IsSingleSaber(saber2) ? saber2 : saber);
		}
		else
		{
			trap->Cvar_Set("ui_saber2", "none");
		}
	}
	UI_UpdateSaberHilt(qfalse);
	UI_UpdateSaberHilt(qtrue);
	MD_PlaceMenuSabers(style == 3 ? qtrue : qfalse);
}

// uiScript md_saberstylefromtype, the saber menus' onOpen (after getsaberhiltinfo + getsabercvars): the Lightsaber
// Style shown matches the sabers in use (a staff = Staff, two sabers = Dual, else Medium)
static void MD_SaberStyleFromType(void)
{
	char saber[MAX_QPATH] = { 0 };
	char saber2[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("ui_saber", saber, sizeof saber);
	trap->Cvar_VariableStringBuffer("ui_saber2", saber2, sizeof saber2);
	if (MD_IsStaffSaber(saber))
	{
		trap->Cvar_Set("saberStyleDescriptions", "4");
	}
	else if (MD_IsSingleSaber(saber2))
	{
		trap->Cvar_Set("saberStyleDescriptions", "3");
	}
	else
	{
		trap->Cvar_Set("saberStyleDescriptions", "1");
	}
	MD_SaberTypeFromStyle();
}

static void UI_UpdateCharacter(qboolean changedModel)
{
	char modelPath[MAX_QPATH] = { 0 };
	int animRunLength = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	itemDef_t* item = Menu_FindItemByName(menu, "character");

	if (!item && UI_InDatapad())
	{
		return; // (a page of the datapad without the figure)
	}

	if (!item)
	{
		// (2026-12-26) the focused page has no such preview (a script of the page before it can still run): nothing to
		// show. It was a fatal error and ended the game ("uimenu welcomeMenu" in SP's main menu)
		Com_Printf(S_COLOR_YELLOW "UI_UpdateCharacter: no item (character) in menu (%s)\n", menu->window.name);
		return;
	}

	if (!Q_stricmp(menu->window.name, "ingamecharacter"))
	{
		MD_UpdateCharacterAnim(item);
	}
	else
	{
		ItemParse_model_g2anim_go(item, ui_char_anim.string);
	}

	Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm",
		UI_Cvar_VariableString("ui_char_model"));
	ItemParse_asset_model_go(item, modelPath, &animRunLength);

	if (changedModel && Q_stricmp(menu->window.name, "ingamecharacter"))
	{
		//set all skins to first skin since we don't know you always have all skins
		//FIXME: could try to keep the same spot in each list as you swtich models
		UI_FeederSelection(FEEDER_PLAYER_SKIN_HEAD, 0, item); //fixme, this is not really the right item!!
		UI_FeederSelection(FEEDER_PLAYER_SKIN_TORSO, 0, item);
		UI_FeederSelection(FEEDER_PLAYER_SKIN_LEGS, 0, item);
		UI_FeederSelection(FEEDER_COLORCHOICES, 0, item);
	}
	UI_UpdateCharacterSkin();
}

/*
==================
UI_CheckServerName
==================
*/
static void UI_CheckServerName(void)
{
	qboolean changed = qfalse;

	char hostname[MAX_HOSTNAMELENGTH] = { 0 };
	char* c = hostname;

	trap->Cvar_VariableStringBuffer("sv_hostname", hostname, sizeof hostname);

	while (*c)
	{
		if (*c == '\\' || *c == ';' || *c == '"')
		{
			*c = '.';
			changed = qtrue;
		}
		c++;
	}
	if (changed)
	{
		trap->Cvar_Set("sv_hostname", hostname);
	}
}

/*
==================
UI_CheckPassword
==================
*/
static qboolean UI_CheckPassword(void)
{
	static char info[MAX_STRING_CHARS];

	const int index = uiInfo.serverStatus.currentServer;
	if (index < 0 || index >= uiInfo.serverStatus.numDisplayServers)
	{
		// warning?
		return qfalse;
	}

	trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info, MAX_STRING_CHARS);

	if (atoi(Info_ValueForKey(info, "needpass")))
	{
		Menus_OpenByName("password_request");
		return qfalse;
	}

	// This isn't going to make it (too late in dev), like James said I should check to see when we receive
	// a packet *if* we do indeed get a 0 ping just make it 1 so then a 0 ping is guaranteed to be bad
	/*
	// also check ping!
	ping = atoi(Info_ValueForKey(info, "ping"));
	// NOTE : PING -- it's very questionable as to whether a ping of < 0 or <= 0 indicates a bad server
	// what I do know, is that getting "ping" from the ServerInfo on a bad server returns 0.
	// So I'm left with no choice but to not allow you to enter a server with a ping of 0
	if( ping <= 0 )
	{
		Menus_OpenByName("bad_server");
		return qfalse;
	}
	*/

	return qtrue;
}

/*
==================
UI_JoinServer
==================
*/
static void UI_JoinServer(void)
{
	char buff[1024] = { 0 };

	trap->Cvar_Set("cg_cameraOrbit", "0");
	trap->Cvar_Set("ui_singlePlayerActive", "0");
	if (uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.
		numDisplayServers)
	{
		trap->LAN_GetServerAddressString(UI_SourceForLAN()/*ui_netSource.integer*/,
			uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer],
			buff, sizeof buff);
		trap->Cmd_ExecuteText(EXEC_APPEND, va("connect %s\n", buff));
	}
}

static int UI_SiegeClassNum(siegeClass_t * scl)
{
	for (int i = 0; i < bgNumSiegeClasses; i++)
	{
		if (&bgSiegeClasses[i] == scl)
			return i;
	}

	return 0;
}

//called every time a class is selected from a feeder, sets info for shaders to be displayed in the menu about the class -rww
static void UI_SiegeSetCvarsForClass(siegeClass_t * scl)
{
	int i = 0;
	int count = 0;
	char shader[MAX_QPATH] = { 0 };

	//let's clear the things out first
	while (i < WP_NUM_OWNABLE_WEAPONS)
	{
		trap->Cvar_Set(va("ui_class_weapon%i", i), "gfx/2d/select");
		i++;
	}
	//now for inventory items
	i = 0;
	while (i < HI_NUM_HOLDABLE)
	{
		trap->Cvar_Set(va("ui_class_item%i", i), "gfx/2d/select");
		i++;
	}
	//now for force powers
	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		trap->Cvar_Set(va("ui_class_power%i", i), "gfx/2d/select");
		i++;
	}

	//now health and armor
	trap->Cvar_Set("ui_class_health", "0");
	trap->Cvar_Set("ui_class_armor", "0");

	trap->Cvar_Set("ui_class_icon", "");

	if (!scl)
	{
		//no select?
		return;
	}

	//set cvars for which weaps we have
	i = 0;
	trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
	while (i < WP_NUM_OWNABLE_WEAPONS)
	{
		if (WP_MASK_HAS(scl->weapons, i))
		{
			if (i == WP_SABER)
			{
				//we want to see what kind of saber they have, and set the cvar based on that
				char saberType[1024] = { 0 };

				if (scl->saber1[0] &&
					scl->saber2[0])
				{
					Q_strncpyz(saberType, "gfx/hud/w_icon_duallightsaber", sizeof saberType);
				} //fixme: need saber data access on ui to determine if staff, "gfx/hud/w_icon_saberstaff"
				else
				{
					char buf[1024] = { 0 };
					if (scl->saber1[0] && UI_SaberTypeForSaber(scl->saber1, buf))
					{
						if (!Q_stricmp(buf, "SABER_STAFF") || !Q_stricmp(buf, "SABER_STAFF_UNSTABLE") || !
							Q_stricmp(buf, "SABER_STAFF_SFX") || !Q_stricmp(buf, "SABER_STAFF_THIN") || !Q_stricmp(
								buf, "SABER_STAFF_MAUL"))
						{
							Q_strncpyz(saberType, "gfx/hud/w_icon_saberstaff", sizeof saberType);
						}
						else
						{
							Q_strncpyz(saberType, "gfx/hud/w_icon_lightsaber", sizeof saberType);
						}
					}
					else
					{
						Q_strncpyz(saberType, "gfx/hud/w_icon_lightsaber", sizeof saberType);
					}
				}

				trap->Cvar_Set(va("ui_class_weapon%i", count), saberType);
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), "@MENUS_AN_ELEGANT_WEAPON_FOR");
				count++;
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
			}
			else
			{
				const gitem_t* item = BG_FindItemForWeapon(i);
				trap->Cvar_Set(va("ui_class_weapon%i", count), item->icon);
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), item->description);
				count++;
				trap->Cvar_Set(va("ui_class_weapondesc%i", count), " "); // Blank it out to start with
			}
		}

		i++;
	}

	//now for inventory items
	i = 0;
	count = 0;

	while (i < HI_NUM_HOLDABLE)
	{
		if (scl->invenItems & 1 << i)
		{
			const gitem_t* item = BG_FindItemForHoldable(i);
			trap->Cvar_Set(va("ui_class_item%i", count), item->icon);
			trap->Cvar_Set(va("ui_class_itemdesc%i", count), item->description);
			count++;
		}
		else
		{
			trap->Cvar_Set(va("ui_class_itemdesc%i", count), " ");
		}
		i++;
	}

	//now for force powers
	i = 0;
	count = 0;

	while (i < NUM_FORCE_POWERS)
	{
		trap->Cvar_Set(va("ui_class_powerlevel%i", i), "0"); // Zero this out to start.
		if (i < 9)
		{
			trap->Cvar_Set(va("ui_class_powerlevelslot%i", i), "0"); // Zero this out to start.
		}

		if (scl->forcePowerLevels[i])
		{
			trap->Cvar_Set(va("ui_class_powerlevel%i", count), va("%i", scl->forcePowerLevels[i]));
			trap->Cvar_Set(va("ui_class_power%i", count), HolocronIcons[i]);
			count++;
		}

		i++;
	}

	//now health and armor
	trap->Cvar_Set("ui_class_health", va("%i", scl->maxhealth));
	trap->Cvar_Set("ui_class_armor", va("%i", scl->maxarmor));
	trap->Cvar_Set("ui_class_speed", va("%3.2f", scl->speed));

	//now get the icon path based on the shader index
	if (scl->classShader)
	{
		trap->R_ShaderNameFromIndex(shader, scl->classShader);
	}
	else
	{
		//no shader
		shader[0] = 0;
	}
	trap->Cvar_Set("ui_class_icon", shader);
}

static int g_siegedFeederForcedSet = 0;

static void UI_UpdateCvarsForClass(const int team, const int baseClass, const int index)
{
	// Is it a valid team
	if (team == SIEGETEAM_TEAM1 ||
		team == SIEGETEAM_TEAM2)
	{
		// Is it a valid base class?
		if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
		{
			// A valid index?
			if (index >= 0 && index < BG_SiegeCountBaseClass(team, baseClass))
			{
				if (!g_siegedFeederForcedSet)
				{
					siegeClass_t* holdClass = BG_GetClassOnBaseClass(team, baseClass, index);
					if (holdClass) //clicked a valid item
					{
						g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(holdClass);
						trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);
						g_siegedFeederForcedSet = 1;
						Menu_SetFeederSelection(NULL, FEEDER_SIEGE_BASE_CLASS, -1, NULL);
						UI_SiegeSetCvarsForClass(holdClass);

						const char* hold_buf = BG_GetUIPortraitFile(team, baseClass, index);
						if (hold_buf)
						{
							trap->Cvar_Set("ui_classPortrait", hold_buf);
						}
					}
				}
				g_siegedFeederForcedSet = 0;
			}
			else
			{
				trap->Cvar_Set("ui_classDesc", " ");
			}
		}
	}
}

static void UI_ClampMaxPlayers(void)
{
	// duel requires 2 players
	if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_DUEL)
	{
		if ((int)trap->Cvar_VariableValue("sv_maxClients") < 2)
			trap->Cvar_Set("sv_maxClients", "2");
	}

	// power duel requires 3 players
	else if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_POWERDUEL)
	{
		if ((int)trap->Cvar_VariableValue("sv_maxClients") < 3)
			trap->Cvar_Set("sv_maxClients", "3");
	}

	// can never exceed MAX_CLIENTS
	if ((int)trap->Cvar_VariableValue("sv_maxClients") > MAX_CLIENTS)
	{
		trap->Cvar_Set("sv_maxClients", XSTRING(MAX_CLIENTS));
	}
}

static void UI_UpdateSiegeStatusIcons(void)
{
	const menuDef_t* menu = Menu_GetFocused();

	if (menu)
	{
		int i = 0;
		for (i = 0; i < 7; i++) Menu_SetItemBackground(menu, va("wpnicon0%d", i), va("*ui_class_weapon%d", i));
		for (i = 0; i < 7; i++) Menu_SetItemBackground(menu, va("itemicon0%d", i), va("*ui_class_item%d", i));
		for (i = 0; i < 10; i++) Menu_SetItemBackground(menu, va("forceicon0%d", i), va("*ui_class_power%d", i));
		for (i = 10; i < 15; i++) Menu_SetItemBackground(menu, va("forceicon%d", i), va("*ui_class_power%d", i));
	}
}

void UI_SetArenasSolo(qboolean solo); // ui_gameinfo.c: the SOLO menu's map list (Jace 2026-12-20)
static void UI_GetVideoSetup(void);
static void UI_UpdateVideoSetup(void);
static void UI_ViewWeaponWheel(void);
static void UI_ResetCharacterListBoxes(void);
static void UI_Update(const char* name);
static void UI_UpdateSaberType(void);

// The admin menu's Spawn NPC and Spawn Vehicle panels (2026-12-27, dennis): two lists of names, read from this mod's own
// files the first time a panel is opened: the NPC types of UI_NPC_FOLDER, and the vehicles of ext_data/vehicles that have
// an NPC definition there (without one the server can't spawn them). "Find" shows only the names with that text in them.
// The server checks the admin login and the room (NPC_AdminSpawn_f, NPC_spawn.c).
#define UI_NPC_FOLDER "ext_data/MD_MP_NPC"
#define MAX_SPAWN_NAMES 4096
#define MAX_SPAWN_FILE 0x80000

typedef struct spawnList_s
{
	int feeder;
	const char* findCvar;
	int count;
	char names[MAX_SPAWN_NAMES][MAX_QPATH];
	qboolean defined[MAX_SPAWN_NAMES]; // vehicles: there is an NPC definition of that name
	int numShown;
	int shown[MAX_SPAWN_NAMES];
	qboolean built;
	char find[MAX_QPATH];
	char picked[MAX_QPATH];
} spawnList_t;

static spawnList_t spawnNPCs = { FEEDER_ADMIN_NPCS, "ui_adminFindNPC" };
static spawnList_t spawnVehicles = { FEEDER_ADMIN_VEHICLES, "ui_adminFindVehicle" };

static spawnList_t* UI_SpawnListFor(const int feeder)
{
	return feeder == FEEDER_ADMIN_NPCS ? &spawnNPCs : feeder == FEEDER_ADMIN_VEHICLES ? &spawnVehicles : NULL;
}

static int UI_SpawnNameIndex(const spawnList_t * list, const char* name)
{
	for (int i = 0; i < list->count; i++)
	{
		if (!Q_stricmp(list->names[i], name))
		{
			return i;
		}
	}
	return -1;
}

static void UI_SpawnNameAdd(spawnList_t * list, const char* name)
{
	if (list->count < MAX_SPAWN_NAMES && strlen(name) < MAX_QPATH && !strpbrk(name, ";\"%")
		&& UI_SpawnNameIndex(list, name) < 0)
	{
		Q_strncpyz(list->names[list->count++], name, sizeof list->names[0]);
	}
}

static int QDECL UI_SpawnNameCompare(const void* a, const void* b)
{
	return Q_stricmp((const char*)a, (const char*)b);
}

// every "name { ... }" of the folder's files
static void UI_SpawnNamesRead(const char* folder, const char* extension, char* buffer, const qboolean vehicles)
{
	static char files[0x8000];
	const char* file = files;
	const int numFiles = trap->FS_GetFileList(folder, extension, files, sizeof files);

	if (!buffer)
	{
		return;
	}
	for (int i = 0; i < numFiles; i++, file += strlen(file) + 1)
	{
		fileHandle_t f = 0;
		const int len = trap->FS_Open(va("%s/%s", folder, file), &f, FS_READ);

		if (!f)
		{
			continue;
		}
		if (len <= 0 || len >= MAX_SPAWN_FILE)
		{
			trap->FS_Close(f);
			continue;
		}
		trap->FS_Read(buffer, len, f);
		buffer[len] = 0;
		trap->FS_Close(f);

		const char* p = buffer;
		COM_BeginParseSession("UI_SpawnNamesRead");
		while (p)
		{
			char name[MAX_TOKEN_CHARS] = { 0 };
			qboolean vehicleClass = qfalse;
			int depth = 0;

			Q_strncpyz(name, COM_ParseExt(&p, qtrue), sizeof name);
			if (!name[0])
			{
				break;
			}
			do
			{
				const char* token = COM_ParseExt(&p, qtrue);

				if (!token[0])
				{
					break;
				}
				if (!strcmp(token, "{"))
				{
					depth++;
				}
				else if (!strcmp(token, "}"))
				{
					depth--;
				}
				else if (!Q_stricmp(token, "class"))
				{
					vehicleClass = !Q_stricmp(COM_ParseExt(&p, qfalse), "CLASS_VEHICLE") ? qtrue : qfalse;
				}
			} while (depth > 0 && p);

			if (vehicles)
			{
				UI_SpawnNameAdd(&spawnVehicles, name);
				continue;
			}
			const int vehicle = UI_SpawnNameIndex(&spawnVehicles, name);
			if (vehicle >= 0)
			{
				spawnVehicles.defined[vehicle] = qtrue;
			}
			else if (!vehicleClass && Q_stricmp(name, "player") && Q_stricmp(name, "test") && Q_stricmp(name, "nullDriver"))
			{
				UI_SpawnNameAdd(&spawnNPCs, name);
			}
		}
	}
}

static void UI_LoadSpawnNames(void)
{
	int kept = 0;

	if (spawnNPCs.count)
	{
		return; // read already
	}
	char* buffer = (char*)malloc(MAX_SPAWN_FILE);
	if (!buffer)
	{
		return;
	}
	spawnVehicles.count = 0;
	memset(spawnVehicles.defined, 0, sizeof spawnVehicles.defined);
	UI_SpawnNamesRead("ext_data/vehicles", ".veh", buffer, qtrue);
	UI_SpawnNamesRead(UI_NPC_FOLDER, ".npc", buffer, qfalse);
	free(buffer);

	for (int i = 0; i < spawnVehicles.count; i++)
	{
		if (spawnVehicles.defined[i])
		{
			if (kept != i)
			{
				Q_strncpyz(spawnVehicles.names[kept], spawnVehicles.names[i], sizeof spawnVehicles.names[0]);
			}
			kept++;
		}
	}
	spawnVehicles.count = kept;
	qsort(spawnNPCs.names, spawnNPCs.count, sizeof spawnNPCs.names[0], UI_SpawnNameCompare);
	qsort(spawnVehicles.names, spawnVehicles.count, sizeof spawnVehicles.names[0], UI_SpawnNameCompare);
	spawnNPCs.built = spawnVehicles.built = qfalse;
}

// how many names the list shows; after a change of "Find" the list starts at its top again
static int UI_SpawnListCount(spawnList_t * list)
{
	char find[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer(list->findCvar, find, sizeof find);
	if (!list->built || strcmp(find, list->find))
	{
		list->built = qtrue;
		Q_strncpyz(list->find, find, sizeof list->find);
		list->numShown = 0;
		for (int i = 0; i < list->count; i++)
		{
			if (!find[0] || Q_stristr(list->names[i], find))
			{
				list->shown[list->numShown++] = i;
			}
		}
		list->picked[0] = 0;
		Menu_SetFeederSelection(NULL, list->feeder, 0, "ingame_admin"); // (picks the first one)
	}
	return list->numShown;
}

static const char* UI_SpawnListName(const spawnList_t * list, const int index)
{
	return index >= 0 && index < list->numShown ? list->names[list->shown[index]] : "";
}

static void UI_RunMenuScript(char** args)
{
	const char* name = NULL, * name2 = NULL;

	if (String_Parse(args, &name))
	{
		if (UI_Pazaak_Script(name, args))
		{
			return; // pzk_*
		}
		char buff[1024] = { 0 };
		if (Q_stricmp(name, "StartServer") == 0)
		{
			int i = 0, added = 0;
			float skill = 0.0f;
			int warmupTime = 0;
			int doWarmup = 0;

			trap->Cvar_Set("cg_cameraOrbit", "0");

			// always off: this exe can't be a dedicated server (the DED exe is), but the renderer reads "dedicated" and then loads
			// models without the part it needs to draw them, which crashed the game as soon as a player or saber was drawn
			trap->Cvar_Set("dedicated", "0");
			trap->Cvar_SetValue("g_gametype", Com_Clamp(0, GT_MAX_GAME_TYPE, uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER && trap->Cvar_VariableValue("sv_maxClients") < 8)
			{
				// Missions (2026-11-25): room for players waiting in the squad's queue (g_missionMaxPlayers in the game)
				trap->Cvar_Set("sv_maxClients", "8");
			}
			trap->Cmd_ExecuteText(EXEC_APPEND, va("wait ; wait ; map %s\n", uiInfo.mapList[ui_currentNetMap.integer].mapLoadName));
			skill = trap->Cvar_VariableValue("g_spSkill");

			//Cap the warmup values in case the user tries a dumb setting.
			warmupTime = trap->Cvar_VariableValue("g_warmup");
			doWarmup = trap->Cvar_VariableValue("g_doWarmup");

			if (doWarmup && warmupTime < 1)
			{
				trap->Cvar_Set("g_doWarmup", "0");
			}
			if (warmupTime < 5)
			{
				trap->Cvar_Set("g_warmup", "5");
			}
			if (warmupTime > 120)
			{
				trap->Cvar_Set("g_warmup", "120");
			}

			if (trap->Cvar_VariableValue("g_gametype") == GT_DUEL ||
				trap->Cvar_VariableValue("g_gametype") == GT_POWERDUEL)
			{
				//always set fraglimit 1 when starting a duel game
				trap->Cvar_Set("fraglimit", "1");
				trap->Cvar_Set("timelimit", "0");
			}

			for (i = 0; i < PLAYERS_PER_TEAM; i++)
			{
				if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER
					&& (i >= 2 || !trap->Cvar_VariableValue("g_missionBots")))
				{
					break; // Missions: the menu's 4 places only, and bots only with g_missionBots 1
				}
				int bot = trap->Cvar_VariableValue(va("ui_blueteam%i", i + 1));
				int maxcl = trap->Cvar_VariableValue("sv_maxClients");

				if (bot > 1)
				{
					int numval = i + 1;

					numval *= 2;

					numval -= 1;

					if (numval <= maxcl)
					{
						if (ui_actualNetGametype.integer >= GT_TEAM)
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s\n", UI_GetBotNameByNumber(bot - 2),
								skill, "Blue");
						}
						else
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f \n", UI_GetBotNameByNumber(bot - 2),
								skill);
						}
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						added++;
					}
				}
				bot = trap->Cvar_VariableValue(va("ui_redteam%i", i + 1));
				if (bot > 1)
				{
					int numval = i + 1;

					numval *= 2;

					if (numval <= maxcl)
					{
						if (ui_actualNetGametype.integer >= GT_TEAM)
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f %s\n", UI_GetBotNameByNumber(bot - 2),
								skill, "Red");
						}
						else
						{
							Com_sprintf(buff, sizeof buff, "addbot \"%s\" %f \n", UI_GetBotNameByNumber(bot - 2),
								skill);
						}
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						added++;
					}
				}
				if (added >= maxcl)
				{
					//this means the client filled up all their slots in the UI with bots. So stretch out an extra slot for them, and then stop adding bots.
					trap->Cvar_Set("sv_maxClients", va("%i", added + 1));
					break;
				}
			}
		}
		else if (Q_stricmp(name, "updateSPMenu") == 0)
		{
			UI_SetCapFragLimits(qtrue);
			UI_MapCountByGameType(qtrue);
			trap->Cvar_SetValue("ui_mapIndex", UI_GetIndexFromSelection(ui_currentMap.integer));
			trap->Cvar_Update(&ui_mapIndex);
			Menu_SetFeederSelection(NULL, FEEDER_MAPS, ui_mapIndex.integer, "skirmish");
			UI_GameType_HandleKey(0, 0, A_MOUSE1, qfalse);
			UI_GameType_HandleKey(0, 0, A_MOUSE2, qfalse);
		}
		else if (Q_stricmp(name, "resetDefaults") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "cvar_restart\n");
			Controls_SetDefaults();
			trap->Cmd_ExecuteText(EXEC_APPEND, "exec MovieDuels-MP-default.cfg\n");
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
		}
		else if (Q_stricmp(name, "loadArenas") == 0)
		{
			if (trap->Cvar_VariableValue("g_gametype") != GT_SINGLE_PLAYER)
			{
				UI_LoadArenas();
			}
			else
			{
				UI_LoadSPArenas();
			}
			UI_MapCountByGameType(qfalse);
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, gUISelectedMap, "createserver");
			uiForceRank = trap->Cvar_VariableValue("g_maxForceRank");
		}
		else if (Q_stricmp(name, "loadArenasSolo") == 0 || Q_stricmp(name, "loadArenasGame") == 0)
		{
			// (Jace 2026-12-20) the SOLO menu: as loadArenas, a <name>.arenasolo in place of its <name>.arena (ui_gameinfo.c)
			// (2026-12-21) loadArenasGame, the in-game menus (ingame_admin): the list of the game being played, so the SOLO
			// list only in a SOLO game this client is running (a listen server: sv_running, not dedicated)
			UI_SetArenasSolo(Q_stricmp(name, "loadArenasSolo") == 0
				|| (trap->Cvar_VariableValue("ui_singlePlayerActive") && trap->Cvar_VariableValue("sv_running")
					&& !trap->Cvar_VariableValue("dedicated")) ? qtrue : qfalse);
			if (trap->Cvar_VariableValue("g_gametype") != GT_SINGLE_PLAYER)
			{
				UI_LoadArenas();
			}
			else
			{
				UI_LoadSPArenas();
			}
			UI_MapCountByGameType(qfalse);
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, gUISelectedMap, "createserver");
			uiForceRank = trap->Cvar_VariableValue("g_maxForceRank");
			UI_SetArenasSolo(qfalse);
		}
		else if (Q_stricmp(name, "saveControls") == 0)
		{
			Controls_SetConfig();
		}
		else if (Q_stricmp(name, "loadControls") == 0)
		{
			Controls_GetConfig();
		}
		else if (Q_stricmp(name, "clearError") == 0)
		{
			trap->Cvar_Set("com_errorMessage", "");
		}
		else if (Q_stricmp(name, "loadGameInfo") == 0)
		{
			UI_ParseGameInfo("ui/MD_MP/gameinfo.txt");
		}
		else if (Q_stricmp(name, "RefreshServers") == 0)
		{
			UI_StartServerRefresh(qtrue);
			UI_BuildServerDisplayList(qtrue);
		}
		else if (Q_stricmp(name, "RefreshFilter") == 0)
		{
			UI_StartServerRefresh(qfalse);
			UI_BuildServerDisplayList(qtrue);
		}
		else if (Q_stricmp(name, "LoadDemos") == 0)
		{
			UI_LoadDemos();
		}
		else if (Q_stricmp(name, "LoadMovies") == 0)
		{
			UI_LoadMovies();
		}
		else if (Q_stricmp(name, "LoadMods") == 0)
		{
			UI_LoadMods();
		}
		else if (Q_stricmp(name, "playMovie") == 0)
		{
			if (uiInfo.previewMovie >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.previewMovie);
			}
			trap->Cmd_ExecuteText(EXEC_APPEND, va("cinematic %s.roq 2\n", uiInfo.movieList[uiInfo.movieIndex]));
		}
		else if (Q_stricmp(name, "RunMod") == 0)
		{
			trap->Cvar_Set("fs_game", uiInfo.modList[uiInfo.modIndex].modName);
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
		}
		else if (Q_stricmp(name, "RunDemo") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, va("demo \"%s\"\n", uiInfo.demoList[uiInfo.demoIndex]));
		}
		else if (Q_stricmp(name, "Quake3") == 0)
		{
			trap->Cvar_Set("fs_game", "");
			trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
		}
		else if (Q_stricmp(name, "closeJoin") == 0)
		{
			if (uiInfo.serverStatus.refreshActive)
			{
				UI_StopServerRefresh();
				uiInfo.serverStatus.nextDisplayRefresh = 0;
				uiInfo.nextServerStatusRefresh = 0;
				uiInfo.nextFindPlayerRefresh = 0;
				UI_BuildServerDisplayList(qtrue);
			}
			else
			{
				Menus_CloseByName("joinserver");
				Menus_OpenByName("main");
			}
		}
		else if (Q_stricmp(name, "StopRefresh") == 0)
		{
			UI_StopServerRefresh();
			uiInfo.serverStatus.nextDisplayRefresh = 0;
			uiInfo.nextServerStatusRefresh = 0;
			uiInfo.nextFindPlayerRefresh = 0;
		}
		else if (Q_stricmp(name, "UpdateFilter") == 0)
		{
			trap->Cvar_Update(&ui_netSource);
			if (ui_netSource.integer == UIAS_LOCAL || !uiInfo.serverStatus.numDisplayServers)
			{
				UI_StartServerRefresh(qtrue);
			}
			UI_BuildServerDisplayList(qtrue);
			UI_FeederSelection(FEEDER_SERVERS, 0, NULL);

			UI_LoadMods();
		}
		else if (Q_stricmp(name, "ServerStatus") == 0)
		{
			trap->LAN_GetServerAddressString(UI_SourceForLAN(),
				uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer],
				uiInfo.serverStatusAddress, sizeof uiInfo.serverStatusAddress);
			UI_BuildServerStatus(qtrue);
		}
		else if (Q_stricmp(name, "FoundPlayerServerStatus") == 0)
		{
			Q_strncpyz(uiInfo.serverStatusAddress,
				uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer],
				sizeof uiInfo.serverStatusAddress);
			UI_BuildServerStatus(qtrue);
			Menu_SetFeederSelection(NULL, FEEDER_FINDPLAYER, 0, NULL);
		}
		else if (Q_stricmp(name, "FindPlayer") == 0)
		{
			UI_BuildFindPlayerList(qtrue);
			// clear the displayed server status info
			uiInfo.serverStatusInfo.numLines = 0;
			Menu_SetFeederSelection(NULL, FEEDER_FINDPLAYER, 0, NULL);
		}
		else if (Q_stricmp(name, "missionSaves") == 0)
		{
			// Missions (DH 2026-11-03): the host game menu's Continue buttons are active only when there is a saved mission
			// (missions/ja.sav, missions/jo.sav: written by the game at each checkpoint, g_target.c)
			static const char* campaigns[2][2] = { { "ja", "ui_missionSaveJA" },{ "jo", "ui_missionSaveJO" } };
			for (int c = 0; c < 2; c++)
			{
				fileHandle_t f = 0;
				const int len = trap->FS_Open(va("missions/%s.sav", campaigns[c][0]), &f, FS_READ);
				if (f)
				{
					trap->FS_Close(f);
				}
				trap->Cvar_Set(campaigns[c][1], f && len > 0 ? "1" : "0");
			}
		}
		else if (Q_stricmp(name, "checkservername") == 0)
		{
			UI_CheckServerName();
		}
		else if (Q_stricmp(name, "checkpassword") == 0)
		{
			if (UI_CheckPassword())
			{
				UI_JoinServer();
			}
		}
		else if (Q_stricmp(name, "JoinServer") == 0)
		{
			UI_JoinServer();
		}
		else if (Q_stricmp(name, "FoundPlayerJoinServer") == 0)
		{
			trap->Cvar_Set("ui_singlePlayerActive", "0");
			if (uiInfo.currentFoundPlayerServer >= 0 && uiInfo.currentFoundPlayerServer < uiInfo.
				numFoundPlayerServers)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("connect %s\n",
						uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer]));
			}
		}
		else if (Q_stricmp(name, "Quit") == 0)
		{
			trap->Cvar_Set("ui_singlePlayerActive", "0");
			trap->Cmd_ExecuteText(EXEC_NOW, "quit");
		}
		else if (Q_stricmp(name, "Controls") == 0)
		{
			UI_PauseNormalSpeed();
			trap->Cvar_Set("cl_paused", "1");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("setup_menu2");
		}
		else if (Q_stricmp(name, "Leave") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("main");
		}
		else if (Q_stricmp(name, "getvideosetup") == 0)
		{
			UI_GetVideoSetup();
		}
		else if (Q_stricmp(name, "getsaberhiltinfo") == 0)
		{
			WP_SaberGetHiltInfo(saberSingleHiltInfo, saberStaffHiltInfo);
			MD_BuildSaberHiltLists();
		}
		// On the solo game creation screen, we can't see siege maps
		else if (Q_stricmp(name, "checkforsiege") == 0)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
			{
				// fake out the handler to advance to the next game type
				UI_NetGameType_HandleKey(0, NULL, A_MOUSE1);
			}
		}
		else if (Q_stricmp(name, "updatevideosetup") == 0)
		{
			UI_UpdateVideoSetup();
		}
		else if (Q_stricmp(name, "ServerSort") == 0)
		{
			int sortColumn = 0;
			if (Int_Parse(args, &sortColumn))
			{
				// if same column we're already sorting on then flip the direction
				if (sortColumn == uiInfo.serverStatus.sortKey)
				{
					uiInfo.serverStatus.sortDir = !uiInfo.serverStatus.sortDir;
				}
				// make sure we sort again
				UI_ServersSort(sortColumn, qtrue);
			}
		}
		else if (Q_stricmp(name, "nextSkirmish") == 0)
		{
			UI_StartSkirmish(qtrue);
		}
		else if (Q_stricmp(name, "SkirmishStart") == 0)
		{
			UI_StartSkirmish(qfalse);
		}
		else if (Q_stricmp(name, "closeingame") == 0)
		{
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
			Menus_CloseAll();
		}
		else if (Q_stricmp(name, "md_viewweaponwheel") == 0)
		{
			UI_ViewWeaponWheel();
		}
		else if (Q_stricmp(name, "md_wheelpick") == 0)
		{
			// a gun icon of the weapon wheel (port of MovieDuels SP): in "Equip" mode (ui_wheelmode 0) take it with the
			// normal weapon command and close the wheel, in "On Person" mode toggle whether it is drawn on the body when
			// carried (cg_holsterHide: a hex mask of weapon numbers, a userinfo cvar, so the others see it too)
			int weapon = 0;
			if (Int_Parse(args, &weapon) && weapon > WP_NONE && weapon < WP_NUM_OWNABLE_WEAPONS)
			{
				if (trap->Cvar_VariableValue("ui_wheelmode") == 0 || weapon == WP_THERMAL || weapon == WP_TRIP_MINE
					|| weapon == WP_DET_PACK)
				{
					// "weaponclean": the real weapon number ("weapon" is the slot number, +2 above the stun baton)
					trap->Cmd_ExecuteText(EXEC_APPEND, va("weaponclean %d\n", weapon));
					trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
					trap->Key_ClearStates();
					trap->Cvar_Set("cl_paused", "0");
					Menus_CloseAll();
				}
				else
				{
					char hide[32] = { 0 };
					trap->Cvar_VariableStringBuffer("cg_holsterHide", hide, sizeof hide);
					const unsigned int playerHealth = (unsigned int)strtoul(hide, NULL, 16) ^ (weapon < 32 ? 1u << weapon : 0u); // the hide mask holds weapons 0-31
					trap->Cvar_Set("cg_holsterHide", playerHealth ? va("%x", playerHealth) : "");
					UI_ViewWeaponWheel();
				}
			}
		}
		else if (Q_stricmp(name, "voteMap") == 0)
		{
			if (ui_currentNetMap.integer >= 0 && ui_currentNetMap.integer < uiInfo.mapCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote map %s\n",
						uiInfo.mapList[ui_currentNetMap.integer].mapLoadName));
			}
		}
		else if (Q_stricmp(name, "voteKick") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote clientkick \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "voteGame") == 0)
		{
			if (ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callvote g_gametype %i\n",
						uiInfo.gameTypes[ui_netGametype.integer].gtEnum));
			}
		}
		else if (Q_stricmp(name, "voteLeader") == 0)
		{
			if (uiInfo.teamIndex >= 0 && uiInfo.teamIndex < uiInfo.myTeamCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callteamvote leader \"%s\"\n", uiInfo.teamNames[uiInfo.teamIndex]));
			}
		}
		else if (Q_stricmp(name, "voteTeamKick") == 0)
		{
			if (uiInfo.teamIndex >= 0 && uiInfo.teamIndex < uiInfo.myTeamCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("callteamvote kick \"%s\"\n", uiInfo.teamNames[uiInfo.teamIndex]));
			}
		}
		else if (Q_stricmp(name, "addBot") == 0)
		{
			if (trap->Cvar_VariableValue("g_gametype") >= GT_SINGLE_PLAYER)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("addbot \"%s\" %i %s\n", UI_GetBotNameByNumber(uiInfo.botIndex),
						uiInfo.skillIndex + 1, trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER ? (uiInfo.redBlue == 2 ? "Blue" : "Red") : uiInfo.redBlue == 1 ? "Red" : uiInfo.redBlue == 2 ? "Blue" : "auto"));
			}
			else
			{
				trap->Cmd_ExecuteText(EXEC_APPEND,
					va("addbot \"%s\" %i %s\n", UI_GetBotNameByNumber(uiInfo.botIndex),
						uiInfo.skillIndex + 1, trap->Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER ? (uiInfo.redBlue == 2 ? "Blue" : "Red") : uiInfo.redBlue == 1 ? "Red" : uiInfo.redBlue == 2 ? "Blue" : "auto"));
			}
		}
		else if (Q_stricmp(name, "addFavorite") == 0)
		{
			if (ui_netSource.integer != UIAS_FAVORITES)
			{
				char string[MAX_HOSTNAMELENGTH] = { 0 };
				char addr[MAX_ADDRESSLENGTH] = { 0 };

				trap->LAN_GetServerInfo(UI_SourceForLAN(),
					uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff,
					MAX_STRING_CHARS);
				string[0] = addr[0] = '\0';
				Q_strncpyz(string, Info_ValueForKey(buff, "hostname"), sizeof string);
				Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), sizeof addr);
				if (strlen(string) > 0 && strlen(addr) > 0)
				{
					int res = 0;
					res = trap->LAN_AddServer(AS_FAVORITES, string, addr);
					if (res == 0)
					{
						// server already in the list
						Com_Printf("Favorite already in list\n");
					}
					else if (res == -1)
					{
						// list full
						Com_Printf("Favorite list full\n");
					}
					else
					{
						// successfully added
						Com_Printf("Added favorite server %s\n", addr);
					}
				}
			}
		}
		else if (Q_stricmp(name, "deleteFavorite") == 0)
		{
			if (ui_netSource.integer == UIAS_FAVORITES)
			{
				char addr[MAX_ADDRESSLENGTH] = { 0 };
				trap->LAN_GetServerInfo(
					AS_FAVORITES, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff,
					MAX_STRING_CHARS);
				addr[0] = '\0';
				Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), sizeof addr);
				if (strlen(addr) > 0)
				{
					trap->LAN_RemoveServer(AS_FAVORITES, addr);
				}
			}
		}
		else if (Q_stricmp(name, "createFavorite") == 0)
		{
			//	if (ui_netSource.integer == UIAS_FAVORITES)
			//rww - don't know why this check was here.. why would you want to only add new favorites when the filter was favorites?
			{
				char string[MAX_HOSTNAMELENGTH] = { 0 };
				char addr[MAX_ADDRESSLENGTH] = { 0 };

				string[0] = addr[0] = '\0';
				Q_strncpyz(string, UI_Cvar_VariableString("ui_favoriteName"), sizeof string);
				Q_strncpyz(addr, UI_Cvar_VariableString("ui_favoriteAddress"), sizeof addr);
				if (/*strlen(name) > 0 &&*/ strlen(addr) > 0)
				{
					int res = 0;
					res = trap->LAN_AddServer(AS_FAVORITES, string, addr);
					if (res == 0)
					{
						// server already in the list
						Com_Printf("Favorite already in list\n");
					}
					else if (res == -1)
					{
						// list full
						Com_Printf("Favorite list full\n");
					}
					else
					{
						// successfully added
						Com_Printf("Added favorite server %s\n", addr);
					}
				}
			}
		}
		else if (Q_stricmp(name, "orders") == 0)
		{
			const char* weaponText = NULL;
			if (String_Parse(args, &weaponText))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");
				if (selectedPlayer < uiInfo.myTeamCount)
				{
					Q_strncpyz(buff, weaponText, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamclientNums[selectedPlayer]));
					trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
				}
				else
				{
					int i = 0;
					for (i = 0; i < uiInfo.myTeamCount; i++)
					{
						if (uiInfo.playerNumber == uiInfo.teamclientNums[i])
						{
							continue;
						}
						Com_sprintf(buff, sizeof buff, weaponText, uiInfo.teamclientNums[i]);
						trap->Cmd_ExecuteText(EXEC_APPEND, buff);
						trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
					}
				}
				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "voiceOrdersTeam") == 0)
		{
			const char* weaponText = NULL;
			if (String_Parse(args, &weaponText))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");
				if (selectedPlayer == uiInfo.myTeamCount)
				{
					trap->Cmd_ExecuteText(EXEC_APPEND, weaponText);
					trap->Cmd_ExecuteText(EXEC_APPEND, "\n");
				}
				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "voiceOrders") == 0)
		{
			const char* weaponText = NULL;
			if (String_Parse(args, &weaponText))
			{
				int selectedPlayer = trap->Cvar_VariableValue("cg_selectedPlayer");

				if (selectedPlayer == uiInfo.myTeamCount)
				{
					selectedPlayer = -1;
					Q_strncpyz(buff, weaponText, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, selectedPlayer));
				}
				else
				{
					Q_strncpyz(buff, weaponText, sizeof buff);
					trap->Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamclientNums[selectedPlayer]));
				}
				trap->Cmd_ExecuteText(EXEC_APPEND, "\n");

				trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
				trap->Key_ClearStates();
				trap->Cvar_Set("cl_paused", "0");
				Menus_CloseAll();
			}
		}
		else if (Q_stricmp(name, "setForce") == 0)
		{
			const char* weaponIndex = NULL;

			if (String_Parse(args, &weaponIndex))
			{
				if (Q_stricmp("none", weaponIndex) == 0)
				{
					UI_UpdateClientForcePowers(NULL);
				}
				else if (Q_stricmp("same", weaponIndex) == 0)
				{
					//stay on current team
					int myTeam = (int)trap->Cvar_VariableValue("ui_myteam");
					if (myTeam != TEAM_SPECTATOR)
					{
						UI_UpdateClientForcePowers(UI_TeamName(myTeam));
						//will cause him to respawn, if it's been 5 seconds since last one
					}
					else
					{
						UI_UpdateClientForcePowers(NULL); //just update powers
					}
				}
				else
				{
					UI_UpdateClientForcePowers(weaponIndex);
				}
			}
			else
			{
				UI_UpdateClientForcePowers(NULL);
			}
		}
		else if (Q_stricmp(name, "setsiegeclassandteam") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_holdteam");
			int oldteam = (int)trap->Cvar_VariableValue("ui_startsiegeteam");
			qboolean goTeam = qtrue;
			char newclassString[512] = { 0 };
			char startclassString[512] = { 0 };

			trap->Cvar_VariableStringBuffer("ui_mySiegeClass", newclassString, sizeof newclassString);
			trap->Cvar_VariableStringBuffer("ui_startsiegeclass", startclassString, sizeof startclassString);

			// Was just a spectator - is still just a spectator
			if (oldteam == team && oldteam == 3)
			{
				goTeam = qfalse;
			}
			// If new team and class match old team and class, just return to the game.
			else if (oldteam == team)
			{
				// Classes match?
				if (g_UIGloballySelectedSiegeClass != -1)
				{
					if (strcmp(startclassString, bgSiegeClasses[g_UIGloballySelectedSiegeClass].name) == 0)
					{
						goTeam = qfalse;
					}
				}
			}

			if (goTeam)
			{
				if (team == 1) // Team red
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}
				else if (team == 2) // Team blue
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}
				else if (team == 3) // Team spectator
				{
					trap->Cvar_Set("ui_team", va("%d", team));
				}

				if (g_UIGloballySelectedSiegeClass != -1)
				{
					trap->Cmd_ExecuteText(EXEC_APPEND,
						va("siegeclass \"%s\"\n",
							bgSiegeClasses[g_UIGloballySelectedSiegeClass].name));
				}
			}
		}
		else if (Q_stricmp(name, "setBotButton") == 0)
		{
			UI_SetBotButton();
		}
		else if (Q_stricmp(name, "saveTemplate") == 0)
		{
			UI_SaveForceTemplate();
		}
		else if (Q_stricmp(name, "refreshForce") == 0)
		{
			UI_UpdateForcePowers();
		}
		else if (Q_stricmp(name, "glCustom") == 0)
		{
			trap->Cvar_Set("ui_r_glCustom", "4");
		}
		else if (Q_stricmp(name, "closedatapad") == 0)
		{
			UI_DatapadClose();
		}
		// (SP's datapad: the arrows; the cgame's commands)
		else if (Q_stricmp(name, "nextDataPadForcePower") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpforcenext\n");
		}
		else if (Q_stricmp(name, "prevDataPadForcePower") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpforceprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadWeapon") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpweapnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadWeapon") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpweapprev\n");
		}
		else if (Q_stricmp(name, "nextDataPadInventory") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpinvnext\n");
		}
		else if (Q_stricmp(name, "prevDataPadInventory") == 0)
		{
			trap->Cmd_ExecuteText(EXEC_APPEND, "dpinvprev\n");
		}
		else if (Q_stricmp(name, "setMovesListDefault") == 0)
		{
			uiInfo.movesTitleIndex = 2;
			if (UI_InDatapad())
			{
				// the figure at once: SP's menu only sets it up when the mouse moves
				char* set = "setMoveCharacter";
				UI_RunMenuScript(&set);
			}
		}
		else if (Q_stricmp(name, "resetMovesList") == 0)
		{
			menuDef_t* menu = NULL;
			menu = UI_MovesMenu();
			//update saber models
			if (menu)
			{
				itemDef_t* item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					UI_SaberAttachToChar(item);
				}
			}

			trap->Cvar_Set("ui_move_desc", " ");
		}
		else if (Q_stricmp(name, "resetcharacterlistboxes") == 0)
		{
			UI_ResetCharacterListBoxes();
		}
		else if (Q_stricmp(name, "setMoveCharacter") == 0)
		{
			menuDef_t* menu = NULL;
			int animRunLength = 0;

			UI_GetCharacterCvars();

			uiInfo.movesTitleIndex = 0;
			if (UI_InDatapad())
			{
				// (the list stays with the title shown above it)
				uiInfo.movesTitleIndex = Com_Clampi(0, MD_MOVE_TITLE_MAX - 1, (int)trap->Cvar_VariableValue("ui_move_title"));
			}

			menu = UI_MovesMenu();

			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "character");
				if (item)
				{
					modelDef_t* modelPtr = NULL;
					modelPtr = item->typeData.model;
					if (modelPtr)
					{
						char modelPath[MAX_QPATH] = { 0 };

						uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
						ItemParse_model_g2anim_go(item, uiInfo.movesBaseAnim);
						uiInfo.moveAnimTime = 0;

						Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm",
							UI_Cvar_VariableString("ui_char_model"));
						ItemParse_asset_model_go(item, modelPath, &animRunLength);

						UI_UpdateCharacterSkin();
						UI_SaberAttachToChar(item);
					}
				}
			}
		}
		else if (Q_stricmp(name, "character") == 0)
		{
			UI_UpdateCharacter(qfalse);
		}
		else if (MD_RunEraScript(name))
		{
			// "md_char_init" and the faction tabs of the character menu
		}
		else if (Q_stricmp(name, "md_char") == 0)
		{
			// character menu: name and [title] of the selected character
			const menuDef_t* menu = Menu_GetFocused();
			if (menu && !Q_stricmp(menu->window.name, "ingamecharacter"))
			{
				itemDef_t* item = Menu_FindItemByName(menu, "char_name");
				if (item)
				{
					item->text = (char*)charMD[uiVariantIndex].name;
				}
				item = Menu_FindItemByName(menu, "char_title");
				if (item)
				{
					item->text = (char*)charMD[uiVariantIndex].title;
				}
			}
		}
		else if (Q_stricmp(name, "md_charforce_init") == 0)
		{
			// the character force menu (ingame_charforce.menu) opens like the normal force menu (UIMENU_PLAYERFORCE)
			trap->Key_SetCatcher(KEYCATCH_UI);
			UI_BuildPlayerList();
			UpdateForceUsed();
		}
		else if (Q_stricmp(name, "md_player") == 0)
		{
			// character menu SELECT CHARACTER: like the old MP character menus, set the player model (the class
			// system picks the class from it), with the character's own sabers. md_charsel goes to the server in
			// the same userinfo: for a saber class (Jedi/Sith) it opens the character force menu (md_charforce,
			// cg_servercmds.c), a gunner just respawns.
			char model[MAX_QPATH] = { 0 };
			char saber1[MAX_QPATH] = { 0 };
			char saber2[MAX_QPATH] = { 0 };
			const charMD_t* c = &charMD[uiVariantIndex];

			MD_PlayerModelForCharacter(c, model, sizeof model);
			trap->Cvar_Set("model", model);

			// the character's sabers (his bot's, or the table's as "_mp"), the same as choosing them in the saber
			// menu; never the menu_wp_ weapons of the gunners
			MD_CharSabers(uiVariantIndex, saber1, saber2, sizeof saber1);
			if (saber1[0] && Q_strncmp(saber1, "menu_wp_", 8))
			{
				trap->Cvar_Set("ui_saber", saber1);
				trap->Cvar_Set("ui_saber2", saber2[0] && Q_strncmp(saber2, "menu_wp_", 8) ? saber2 : "none");
				if (c->color1[0])
				{
					trap->Cvar_Set("ui_saber_color", c->color1);
				}
				if (c->color2[0] || c->color1[0])
				{
					trap->Cvar_Set("ui_saber2_color", c->color2[0] ? c->color2 : c->color1);
				}
				UI_UpdateSaberCvars();
			}

			trap->Cvar_Set("md_charsel", va("%i", (int)trap->Cvar_VariableValue("md_charsel") + 1));

			if (c->plySelectSound[0] && !ui_char_mute_voice_line.integer)
			{
				trap->S_StartLocalSound(trap->S_RegisterSound(c->plySelectSound), CHAN_VOICE);
			}
		}
		else if (Q_stricmp(name, "characterchanged") == 0)
		{
			UI_UpdateCharacter(qtrue);
		}
		else if (Q_stricmp(name, "md_profile_model") == 0)
		{
			MD_ShowPlayerModel(); // Profile menu: the player's own character
		}
		else if (Q_stricmp(name, "updatecharcvars") == 0
			|| Q_stricmp(name, "updatecharmodel") == 0)
		{
			UI_UpdateCharacterCvars();
		}
		else if (Q_stricmp(name, "getcharcvars") == 0)
		{
			UI_GetCharacterCvars();
		}
		else if (Q_stricmp(name, "char_skin") == 0)
		{
			UI_UpdateCharacterSkin();
		}
		else if (Q_stricmp(name, "setui_dualforcepower") == 0)
		{
			int forcePowerDisable = trap->Cvar_VariableValue("g_forcePowerDisable");
			int	i = 0, forceBitFlag = 0;

			// Turn off all powers but a few
			for (i = 0; i < NUM_FORCE_POWERS; i++)
			{
				if ((i != FP_LEVITATION) &&
					(i != FP_PUSH) &&
					(i != FP_PULL) &&
					(i != FP_SABERTHROW) &&
					(i != FP_SABER_DEFENSE) &&
					(i != FP_SABER_OFFENSE))
				{
					forceBitFlag |= (1 << i);
				}
			}

			if (forcePowerDisable == 0)
			{
				trap->Cvar_Set("ui_dualforcepower", "0");
			}
			else if (forcePowerDisable == forceBitFlag)
			{
				trap->Cvar_Set("ui_dualforcepower", "2");
			}
			else
			{
				trap->Cvar_Set("ui_dualforcepower", "1");
			}
		}
		else if (Q_stricmp(name, "dualForcePowers") == 0)
		{
			int	dualforcePower = 0, i = 0, forcePowerDisable = 0;
			dualforcePower = trap->Cvar_VariableValue("ui_dualforcepower");

			if (dualforcePower == 0)	// All force powers
			{
				forcePowerDisable = 0;
			}
			else if (dualforcePower == 1)	// Remove All force powers
			{
				// It was set to something, so might as well make sure it got all flags set.
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					forcePowerDisable |= (1 << i);
				}
			}
			else if (dualforcePower == 2)	// Limited force powers
			{
				forcePowerDisable = 0;

				// Turn off all powers but a few
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					if ((i != FP_LEVITATION) &&
						(i != FP_PUSH) &&
						(i != FP_PULL) &&
						(i != FP_SABERTHROW) &&
						(i != FP_SABER_DEFENSE) &&
						(i != FP_SABER_OFFENSE))
					{
						forcePowerDisable |= (1 << i);
					}
				}
			}

			trap->Cvar_Set("g_forcePowerDisable", va("%i", forcePowerDisable));
		}
		else if (Q_stricmp(name, "forcePowersDisable") == 0)
		{
			int	forcePowerDisable = 0, i = 0;

			forcePowerDisable = trap->Cvar_VariableValue("g_forcePowerDisable");

			// It was set to something, so might as well make sure it got all flags set.
			if (forcePowerDisable)
			{
				for (i = 0; i < NUM_FORCE_POWERS; i++)
				{
					forcePowerDisable |= (1 << i);
				}

				trap->Cvar_Set("g_forcePowerDisable", va("%i", forcePowerDisable));
			}
		}
		else if (Q_stricmp(name, "weaponDisable") == 0)
		{
			int	weaponDisable = 0, i = 0;
			const char* cvarString = NULL;

			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_DUEL ||
				uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_POWERDUEL)
			{
				cvarString = "g_duelWeaponDisable";
			}
			else
			{
				cvarString = "g_weaponDisable";
			}

			weaponDisable = trap->Cvar_VariableValue(cvarString);

			// It was set to something, so might as well make sure it got all flags set.
			if (weaponDisable)
			{
				for (i = 0; i < WP_NUM_OWNABLE_WEAPONS; i++)
				{
					if (i != WP_SABER)
					{
						WP_MASK_ADD(weaponDisable, i);
					}
				}

				trap->Cvar_Set(cvarString, va("%i", weaponDisable));
			}
		}
		// If this is siege, change all the bots to humans, because we faked it earlier
		//  swapping humans for bots on the menu
		else if (Q_stricmp(name, "setSiegeNoBots") == 0)
		{
			if (uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SIEGE)
			{
				int i = 0;
				int redValue = 0;
				int blueValue = 0;
				//hmm, I guess I'll set bot_minplayers to 0 here too. -rww
				trap->Cvar_Set("bot_minplayers", "0");

				for (i = 1; i < 9; i++)
				{
					blueValue = trap->Cvar_VariableValue(va("ui_blueteam%i", i));
					if (blueValue > 1)
					{
						trap->Cvar_Set(va("ui_blueteam%i", i), "1");
					}

					redValue = trap->Cvar_VariableValue(va("ui_redteam%i", i));
					if (redValue > 1)
					{
						trap->Cvar_Set(va("ui_redteam%i", i), "1");
					}
				}
			}
		}
		else if (Q_stricmp(name, "clearmouseover") == 0)
		{
			menuDef_t* menu = Menu_GetFocused();

			if (menu)
			{
				itemDef_t* item = NULL;
				int count = 0, j = 0;
				const char* itemName = NULL;
				String_Parse(args, &itemName);

				count = Menu_ItemsMatchingGroup(menu, itemName);

				for (j = 0; j < count; j++)
				{
					item = Menu_GetMatchingItemByNumber(menu, j, itemName);
					if (item != NULL)
					{
						item->window.flags &= ~WINDOW_MOUSEOVER;
					}
				}
			}
		}
		else if (Q_stricmp(name, "updateForceStatus") == 0)
		{
			UpdateForceStatus();
		}
		else if (Q_stricmp(name, "update") == 0)
		{
			if (String_Parse(args, &name2))
			{
				UI_Update(name2);
			}
		}
		else if (Q_stricmp(name, "setBotButtons") == 0)
		{
			UpdateBotButtons();
		}
		else if (Q_stricmp(name, "getsabercvars") == 0)
		{
			UI_GetSaberCvars();
		}
		else if (Q_stricmp(name, "setsaberboxesandhilts") == 0)
		{
			UI_SetSaberBoxesandHilts();
		}
		else if (Q_stricmp(name, "saber_type") == 0)
		{
			UI_UpdateSaberType();
		}
		else if (Q_stricmp(name, "saber_hilt") == 0)
		{
			UI_UpdateSaberHilt(qfalse);
		}
		else if (Q_stricmp(name, "saber_color") == 0)
		{
			UI_UpdateSaberColor(qfalse);
		}
		else if (Q_stricmp(name, "setscreensaberhilt") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberhilt1") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut1");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberhilt2") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut2");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber2", saberSingleHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		else if (Q_stricmp(name, "setscreensaberstaff") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "hiltbut_staves");
				if (item)
				{
					if (saberSingleHiltInfo[item->cursorPos])
					{
						trap->Cvar_Set("ui_saber", saberStaffHiltInfo[item->cursorPos]);
					}
				}
			}
		}
		// MovieDuels: the SP saber menus' big hilt lists (the row picked in UI_FeederSelection)
		else if (Q_stricmp(name, "md_assignsaber1") == 0)
		{
			if (mdSaberHiltIndex < mdSingleHiltList.count)
			{
				trap->Cvar_Set("ui_saber", mdSingleHiltList.hilt[mdSaberHiltIndex]);
			}
		}
		else if (Q_stricmp(name, "md_assignsaber2") == 0)
		{
			if (mdSaberHiltIndex < mdSingleHiltList.count)
			{
				trap->Cvar_Set("ui_saber2", mdSingleHiltList.hilt[mdSaberHiltIndex]);
			}
		}
		else if (Q_stricmp(name, "md_saberstyletype") == 0)
		{
			MD_SaberTypeFromStyle();
		}
		else if (Q_stricmp(name, "md_saberstylefromtype") == 0)
		{
			MD_SaberStyleFromType();
		}
		else if (Q_stricmp(name, "md_assignsaberstaff") == 0)
		{
			if (mdSaberHiltIndex < mdStaffHiltList.count)
			{
				trap->Cvar_Set("ui_saber", mdStaffHiltList.hilt[mdSaberHiltIndex]);
			}
		}
		else if (Q_stricmp(name, "saber2_hilt") == 0)
		{
			UI_UpdateSaberHilt(qtrue);
		}
		else if (Q_stricmp(name, "saber2_color") == 0)
		{
			UI_UpdateSaberColor(qtrue);
		}
		else if (Q_stricmp(name, "updatesabercvars") == 0)
		{
			UI_UpdateSaberCvars();
		}
		else if (Q_stricmp(name, "updatesiegeobjgraphics") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_team");
			trap->Cvar_Set("ui_holdteam", va("%d", team));

			UI_UpdateSiegeObjectiveGraphics();
		}
		else if (Q_stricmp(name, "setsiegeobjbuttons") == 0)
		{
			const char* itemArg = NULL;
			const char* cvarLitArg = NULL;
			const char* cvarNormalArg = NULL;
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				// Set the new item to the background
				if (String_Parse(args, &itemArg))
				{
					itemDef_t* item = NULL;
					char string[512] = { 0 };
					// Set the old button to it's original background
					trap->Cvar_VariableStringBuffer("currentObjMapIconItem", string, sizeof string);
					item = Menu_FindItemByName(menu, string);
					if (item)
					{
						char string2[512] = { 0 };
						// A cvar holding the name of a cvar - how crazy is that?
						trap->Cvar_VariableStringBuffer("currentObjMapIconBackground", string, sizeof string);
						trap->Cvar_VariableStringBuffer(string, string2, sizeof string2);
						Menu_SetItemBackground(menu, item->window.name, string2);

						// Re-enable this button
						Menu_ItemDisable(menu, item->window.name, qfalse);
					}

					// Set the new item to the given background
					item = Menu_FindItemByName(menu, itemArg);
					if (item)
					{
						// store item name
						trap->Cvar_Set("currentObjMapIconItem", item->window.name);
						if (String_Parse(args, &cvarNormalArg))
						{
							// Store normal background
							trap->Cvar_Set("currentObjMapIconBackground", cvarNormalArg);
							// Get higlight background
							if (String_Parse(args, &cvarLitArg))
							{
								// set hightlight background
								trap->Cvar_VariableStringBuffer(cvarLitArg, string, sizeof string);
								Menu_SetItemBackground(menu, item->window.name, string);
								// Disable button
								Menu_ItemDisable(menu, item->window.name, qtrue);
							}
						}
					}
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeclasscnt") == 0)
		{
			const char* weaponIndex = NULL;

			if (String_Parse(args, &weaponIndex))
			{
				UI_SiegeClassCnt(atoi(weaponIndex));
			}
		}
		else if (Q_stricmp(name, "updatesiegecvars") == 0)
		{
			int team = 0, baseClass = 0;

			team = (int)trap->Cvar_VariableValue("ui_holdteam");
			baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

			UI_UpdateCvarsForClass(team, baseClass, 0);
		}
		// Save current team and class
		else if (Q_stricmp(name, "setteamclassicons") == 0)
		{
			int team = (int)trap->Cvar_VariableValue("ui_holdteam");
			char classString[512] = { 0 };

			trap->Cvar_VariableStringBuffer("ui_mySiegeClass", classString, sizeof classString);

			trap->Cvar_Set("ui_startsiegeteam", va("%d", team));
			trap->Cvar_Set("ui_startsiegeclass", classString);

			// If player is already on a team, set up icons to show it.
			UI_FindCurrentSiegeTeamClass();
		}
		else if (Q_stricmp(name, "updatesiegeweapondesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_weapons_feed");
				if (item)
				{
					char info[MAX_INFO_VALUE] = { 0 };
					trap->Cvar_VariableStringBuffer(va("ui_class_weapondesc%i", item->cursorPos), info,
						sizeof info);
					trap->Cvar_Set("ui_itemforceinvdesc", info);
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeinventorydesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_inventory_feed");
				if (item)
				{
					char info[MAX_INFO_VALUE] = { 0 };
					trap->Cvar_VariableStringBuffer(va("ui_class_itemdesc%i", item->cursorPos), info, sizeof info);
					trap->Cvar_Set("ui_itemforceinvdesc", info);
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegeforcedesc") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "base_class_force_feed");
				if (item)
				{
					int i = 0;
					char info[MAX_STRING_CHARS] = { 0 };

					trap->Cvar_VariableStringBuffer(va("ui_class_power%i", item->cursorPos), info, sizeof info);

					//count them up
					for (i = 0; i < NUM_FORCE_POWERS; i++)
					{
						if (strcmp(HolocronIcons[i], info) == 0)
						{
							trap->Cvar_Set("ui_itemforceinvdesc", forcepowerDesc[i]);
						}
					}
				}
			}
		}
		else if (Q_stricmp(name, "resetitemdescription") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "itemdescription");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
						listPtr->cursorPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "resetsiegelistboxes") == 0)
		{
			menuDef_t* menu = NULL;
			itemDef_t* item = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				item = Menu_FindItemByName(menu, "description");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				item = Menu_FindItemByName(menu, "base_class_weapons_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}

				item = Menu_FindItemByName(menu, "base_class_inventory_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}

				item = Menu_FindItemByName(menu, "base_class_force_feed");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						listPtr->startPos = 0;
					}
					item->cursorPos = 0;
				}
			}
		}
		else if (Q_stricmp(name, "updatesiegestatusicons") == 0)
		{
			UI_UpdateSiegeStatusIcons();
		}
		else if (Q_stricmp(name, "setcurrentNetMap") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "maplist");
				if (item)
				{
					listBoxDef_t* listPtr = item->typeData.listbox;
					if (listPtr)
					{
						trap->Cvar_Set("ui_currentNetMap", va("%d", listPtr->cursorPos));
					}
				}
			}
		}
		else if (Q_stricmp(name, "adminSyncGametype") == 0)
		{
			// The admin menu's change map panel (2026-12-12, as SJE): its game type selector (UI_NETGAMETYPE) starts at
			// the game being played, the map list shows that game type's maps and the map being played is picked.
			// Changing the game type there lists that type's maps (UI_NetGameType_HandleKey); "Adminchangemap" sends
			// the type with the map, the NPCs and the bots.
			char info[MAX_INFO_STRING] = { 0 };
			const char* mapName;
			int gametype, gt = 0, sel = 0, shown = 0;

			trap->GetConfigString(CS_SERVERINFO, info, sizeof info);
			gametype = atoi(Info_ValueForKey(info, "g_gametype"));
			mapName = Info_ValueForKey(info, "mapname");
			for (gt = 0; gt < uiInfo.numGameTypes; gt++)
			{
				if (uiInfo.gameTypes[gt].gtEnum == gametype)
				{
					trap->Cvar_Set("ui_netGametype", va("%d", gt));
					trap->Cvar_Update(&ui_netGametype);
					trap->Cvar_Set("ui_actualNetGametype", va("%d", gametype));
					trap->Cvar_Update(&ui_actualNetGametype);
					break;
				}
			}
			UI_MapCountByGameType(qfalse);
			for (int i = 0; i < uiInfo.mapCount; i++)
			{
				if (!uiInfo.mapList[i].active)
				{
					continue;
				}
				if (mapName[0] && !Q_stricmp(uiInfo.mapList[i].mapLoadName, mapName))
				{
					sel = shown;
					break;
				}
				shown++;
			}
			Menu_SetFeederSelection(NULL, FEEDER_ALLMAPS, sel, "ingame_admin");
			// the new map's NPCs and bots start as they are now (2026-12-12): g_allowNPC and bot_minplayers from the
			// server info (as the launcher's Allow NPCs / Bots rows)
			{
				const char* slotIndex = Info_ValueForKey(info, "g_allowNPC");
				const char* bots = Info_ValueForKey(info, "bot_minplayers");

				trap->Cvar_Set("ui_adminAllowNPC", slotIndex[0] ? (atoi(slotIndex) ? "1" : "0") : "1");
				trap->Cvar_Set("ui_adminBots", bots[0] ? va("%d", atoi(bots)) : "0");
			}
		}
		else if (Q_stricmp(name, "resetmaplist") == 0)
		{
			menuDef_t* menu = NULL;

			menu = Menu_GetFocused(); // Get current menu
			if (menu)
			{
				itemDef_t* item = NULL;
				item = Menu_FindItemByName(menu, "maplist");
				if (item)
				{
					uiInfo.uiDC.feederSelection(item->special, item->cursorPos, item);
				}
			}
		}
		else if (Q_stricmp(name, "getmousepitch") == 0)
		{
			trap->Cvar_Set("ui_mousePitch", trap->Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
		}
		else if (Q_stricmp(name, "clampmaxplayers") == 0)
		{
			UI_ClampMaxPlayers();
		}
		else if (Q_stricmp(name, "loadmissionselectmenu") == 0)
		{
			//used by menus to load up the approprate menus for the mission selection menus
			trap->Cmd_ExecuteText(EXEC_APPEND, "disconnect\n");
			trap->Key_SetCatcher(KEYCATCH_UI);
			Menus_CloseAll();
			Menus_ActivateByName("main");
		}
		else if (Q_stricmp(name, "AdminMenuKick") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminkick \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "AdminMenuChangeMap") == 0)
		{
			if (ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes && ui_currentNetMap.integer >= 0 && ui_currentNetMap.integer < uiInfo.mapCount)
			{
				// with the panel's Allow NPCs and Bots (2026-12-12, as the launcher)
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminchangemap %i %s %i %i\n", uiInfo.gameTypes[ui_netGametype.integer].gtEnum,
					uiInfo.mapList[ui_currentNetMap.integer].mapLoadName, trap->Cvar_VariableValue("ui_adminAllowNPC") ? 1 : 0,
					(int)trap->Cvar_VariableValue("ui_adminBots")));
			}
		}
		else if (Q_stricmp(name, "AdminMenuPunish") == 0)
		{
			if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount)
			{
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminpunish \"%i\"\n", uiInfo.playerIndexes[uiInfo.playerIndex]));
			}
		}
		else if (Q_stricmp(name, "AdminMenuPlayer") == 0 || Q_stricmp(name, "AdminMenuCommand") == 0)
		{
			// The admin menu's new panels (2026-11-18): "uiScript AdminMenuPlayer <command> [cvar...]" runs an admin
			// command on the player picked in the list, "uiScript AdminMenuCommand <command> [cvar...]" one without a
			// player; each cvar's value goes after it (a time, a reason, a message, a ban id)
			const qboolean on_player = Q_stricmp(name, "AdminMenuPlayer") == 0 ? qtrue : qfalse;
			const char* word = NULL;
			char command[64] = { 0 };
			char line[512] = { 0 };

			if (!String_Parse(args, &word) || !word || !word[0] || strpbrk(word, ";\"\n\r "))
			{
				return;
			}
			Q_strncpyz(command, word, sizeof command);
			if (on_player)
			{
				if (uiInfo.playerIndex < 0 || uiInfo.playerIndex >= uiInfo.playerCount)
				{
					return;
				}
				Com_sprintf(line, sizeof line, "%s \"%i\"", command, uiInfo.playerIndexes[uiInfo.playerIndex]);
			}
			else
			{
				Q_strncpyz(line, command, sizeof line);
			}
			while (String_Parse(args, &word) && word && word[0] && word[0] != ';')
			{
				char value[256] = { 0 };
				Q_strncpyz(value, UI_Cvar_VariableString(word), sizeof value);
				Q_strstrip(value, ";\"\n\r", "    ");
				if (value[0])
				{
					Q_strcat(line, sizeof line, " ");
					Q_strcat(line, sizeof line, value);
				}
			}
			Q_strcat(line, sizeof line, "\n");
			trap->Cmd_ExecuteText(EXEC_APPEND, line);
		}
		else if (Q_stricmp(name, "adminSpawnNames") == 0)
		{
			UI_LoadSpawnNames();
		}
		else if (Q_stricmp(name, "AdminMenuSpawnNPC") == 0 || Q_stricmp(name, "AdminMenuSpawnVehicle") == 0)
		{
			const qboolean vehicle = Q_stricmp(name, "AdminMenuSpawnVehicle") == 0 ? qtrue : qfalse;
			spawnList_t* list = vehicle ? &spawnVehicles : &spawnNPCs;

			if (UI_SpawnListCount(list) && list->picked[0])
			{
				trap->Cmd_ExecuteText(EXEC_APPEND, va("Adminnpc spawn %s\"%s\"\n", vehicle ? "vehicle " : "", list->picked));
			}
		}
		else if (Q_stricmp(name, "AdminMenuSpawnHolocron") == 0)
		{
			char typeBuf[MAX_QPATH] = { 0 };
			const char* raw = UI_Cvar_VariableString("ui_selectedHolocron");

			// Defensive: no value, bail
			if (!raw || !raw[0])
			{
				return;
			}

			// Make a real copy, avoid dangling cvar pointer
			Q_strncpyz(typeBuf, raw, sizeof(typeBuf));

			if (!typeBuf[0])
			{
				return;
			}

			// Build command safely, no va()
			char cmd[256] = { 0 };
			Com_sprintf(cmd, sizeof(cmd), "addholocron \"%s\"\n", typeBuf);

			trap->Cmd_ExecuteText(EXEC_APPEND, cmd);
		}
		else
		{
			Com_Printf("unknown UI script %s\n", name);
		}
	}
}

static float UI_GetValue(int ownerDraw)
{
	return 0;
}

static void UI_GetTeamColor(vec4_t * color)
{}
static void UI_SetSiegeTeams(void)
{
	static char info[MAX_INFO_VALUE];
	char* mapname = NULL;
	char levelname[MAX_QPATH] = { 0 };
	static char btime[1024];
	static char teams[2048];
	static char teamInfo[MAX_SIEGE_INFO_SIZE];
	static char team1[1024];
	static char team2[1024];
	fileHandle_t f = 0;

	// Get the map name from the server info
	if (trap->GetConfigString(CS_SERVERINFO, info, sizeof info))
	{
		mapname = Info_ValueForKey(info, "mapname");
	}

	if (!mapname || !mapname[0])
	{
		return;
	}

	const int gametype = atoi(Info_ValueForKey(info, "g_gametype"));

	// If the server we are connected to is not siege we cannot choose a class anyway
	if (gametype != GT_SIEGE)
	{
		return;
	}

	Com_sprintf(levelname, sizeof levelname, "maps/%s.siege", mapname);

	if (!levelname[0])
	{
		return;
	}

	const int len = trap->FS_Open(levelname, &f, FS_READ);

	if (!f)
	{
		return;
	}

	if (len >= MAX_SIEGE_INFO_SIZE)
	{
		trap->FS_Close(f);
		return;
	}

	trap->FS_Read(siege_info, len, f);
	siege_info[len] = 0; // ensure null terminated

	trap->FS_Close(f);

	// Found the .siege file
	if (BG_SiegeGetValueGroup(siege_info, "Teams", teams))
	{
		char buf[1024] = { 0 };

		trap->Cvar_VariableStringBuffer("cg_siegeTeam1", buf, 1024);
		if (buf[0] && Q_stricmp(buf, "none"))
		{
			Q_strncpyz(team1, buf, sizeof team1);
		}
		else
		{
			BG_SiegeGetPairedValue(teams, "team1", team1);
		}

		trap->Cvar_VariableStringBuffer("cg_siegeTeam2", buf, 1024);
		if (buf[0] && Q_stricmp(buf, "none"))
		{
			Q_strncpyz(team2, buf, sizeof team2);
		}
		else
		{
			BG_SiegeGetPairedValue(teams, "team2", team2);
		}
	}
	else
	{
		return;
	}

	// Set the team themes so we know what classes to make available for selection
	if (BG_SiegeGetValueGroup(siege_info, team1, teamInfo))
	{
		if (BG_SiegeGetPairedValue(teamInfo, "UseTeam", btime))
		{
			BG_SiegeSetTeamTheme(SIEGETEAM_TEAM1, btime);
		}
	}
	if (BG_SiegeGetValueGroup(siege_info, team2, teamInfo))
	{
		if (BG_SiegeGetPairedValue(teamInfo, "UseTeam", btime))
		{
			BG_SiegeSetTeamTheme(SIEGETEAM_TEAM2, btime);
		}
	}

	siegeTeam1 = BG_SiegeFindThemeForTeam(SIEGETEAM_TEAM1);
	siegeTeam2 = BG_SiegeFindThemeForTeam(SIEGETEAM_TEAM2);

	// set the default description for the default selection
	if (!siegeTeam1 || !siegeTeam1->classes[0])
	{
		Com_Error(ERR_DROP, "Error loading teams in UI");
	}

	Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM1, 0, NULL);
	Menu_SetFeederSelection(NULL, FEEDER_SIEGE_TEAM2, -1, NULL);
}

static void UI_SiegeClassCnt(const int team)
{
	UI_SetSiegeTeams();

	trap->Cvar_Set("ui_infantry_cnt", va("%d", BG_SiegeCountBaseClass(team, 0)));
	trap->Cvar_Set("ui_vanguard_cnt", va("%d", BG_SiegeCountBaseClass(team, 1)));
	trap->Cvar_Set("ui_support_cnt", va("%d", BG_SiegeCountBaseClass(team, 2)));
	trap->Cvar_Set("ui_jedi_cnt", va("%d", BG_SiegeCountBaseClass(team, 3)));
	trap->Cvar_Set("ui_demo_cnt", va("%d", BG_SiegeCountBaseClass(team, 4)));
	trap->Cvar_Set("ui_heavy_cnt", va("%d", BG_SiegeCountBaseClass(team, 5)));
}

/*
==================
UI_MapCountByGameType
==================
*/
static int UI_MapCountByGameType(qboolean singlePlayer)
{
	int c = 0;
	int game = singlePlayer
		? uiInfo.gameTypes[ui_gametype.integer].gtEnum
		: uiInfo.gameTypes[ui_netGametype.integer].gtEnum;

	//Since GT_CTY uses the same entities as CTF, use the same map sets
	if (game == GT_CTY)
		game = GT_CTF;

	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		uiInfo.mapList[i].active = qfalse;
		if (uiInfo.mapList[i].typeBits & 1 << game)
		{
			if (singlePlayer)
			{
				if (!(uiInfo.mapList[i].typeBits & 1 << GT_SINGLE_PLAYER))
				{
					continue;
				}
			}
			c++;
			uiInfo.mapList[i].active = qtrue;
		}
	}
	return c;
}

/*
==================
UI_HeadCountByColor
==================
*/
static int UI_HeadCountByColor(void)
{
	char* teamname = NULL;

	int c = 0;

	switch (uiSkinColor)
	{
	case TEAM_BLUE:
		teamname = "/blue";
		break;
	case TEAM_RED:
		teamname = "/red";
		break;
	default:
		teamname = "/default";
	}

	// Count each head with this color
	for (int i = 0; i < uiInfo.q3HeadCount; i++)
	{
		if (uiInfo.q3HeadNames[i][0] && strstr(uiInfo.q3HeadNames[i], teamname))
		{
			c++;
		}
	}
	return c;
}

int Q_isprintext(int c);
int Q_isgraph(int c);
/*
==================
UI_ServerInfoIsValid

Return false if the infostring contains nonprinting characters,
or if the hostname is blank/undefined
==================
*/
static qboolean UI_ServerInfoIsValid(char* info)
{
	char* c = NULL;

	for (c = info; *c; c++)
	{
		if (!Q_isprintext(*(unsigned char*)c)) //isprint
			return qfalse;
	}

	for (c = Info_ValueForKey(info, "hostname"); *c; c++)
	{
		if (Q_isgraph(*(unsigned char*)c)) //isgraph
			return qtrue;
	}

	return qfalse;
}

/*
==================
UI_InsertServerIntoDisplayList
==================
*/
static void UI_InsertServerIntoDisplayList(int num, int position)
{
	static char info[MAX_STRING_CHARS] = { 0 };

	if (position < 0 || position > uiInfo.serverStatus.numDisplayServers)
	{
		return;
	}

	trap->LAN_GetServerInfo(UI_SourceForLAN(), num, info, sizeof info);

	uiInfo.serverStatus.numDisplayServers++;
	for (int i = uiInfo.serverStatus.numDisplayServers; i > position; i--)
	{
		uiInfo.serverStatus.displayServers[i] = uiInfo.serverStatus.displayServers[i - 1];
	}
	uiInfo.serverStatus.displayServers[position] = num;
}

/*
==================
UI_RemoveServerFromDisplayList
==================
*/
static void UI_RemoveServerFromDisplayList(int num)
{
	for (int i = 0; i < uiInfo.serverStatus.numDisplayServers; i++)
	{
		if (uiInfo.serverStatus.displayServers[i] == num)
		{
			uiInfo.serverStatus.numDisplayServers--;
			for (int j = i; j < uiInfo.serverStatus.numDisplayServers; j++)
			{
				uiInfo.serverStatus.displayServers[j] = uiInfo.serverStatus.displayServers[j + 1];
			}
			return;
		}
	}
}

/*
==================
UI_BinaryServerInsertion
==================
*/
static void UI_BinaryServerInsertion(int num)
{
	// use binary search to insert server
	int len = uiInfo.serverStatus.numDisplayServers;
	int mid = len;
	int offset = 0;
	int res = 0;
	while (mid > 0)
	{
		mid = len >> 1;
		//
		res = trap->LAN_CompareServers(UI_SourceForLAN(), uiInfo.serverStatus.sortKey,
			uiInfo.serverStatus.sortDir, num,
			uiInfo.serverStatus.displayServers[offset + mid]);
		// if equal
		if (res == 0)
		{
			UI_InsertServerIntoDisplayList(num, offset + mid);
			return;
		}
		// if larger
		if (res == 1)
		{
			offset += mid;
			len -= mid;
		}
		// if smaller
		else
		{
			len -= mid;
		}
	}
	if (res == 1)
	{
		offset++;
	}
	UI_InsertServerIntoDisplayList(num, offset);
}

/*
==================
UI_BuildServerDisplayList
==================
*/
static void UI_BuildServerDisplayList(int force) {
	int i = 0, count = 0, clients = 0, maxClients = 0, ping = 0, game = 0, len = 0, passw = 0/*, visible*/;
	char info[MAX_STRING_CHARS] = { 0 };
	//	qboolean startRefresh = qtrue; TTimo: unused
	int	lanSource = 0;

	if (!(force || uiInfo.uiDC.realTime > uiInfo.serverStatus.nextDisplayRefresh)) {
		return;
	}
	// if we shouldn't reset
	if (force == 2) {
		force = 0;
	}

	// do motd updates here too
	trap->Cvar_VariableStringBuffer("cl_motdString", uiInfo.serverStatus.motd, sizeof(uiInfo.serverStatus.motd));
	len = strlen(uiInfo.serverStatus.motd);
	if (len == 0) {
		Q_strncpyz(uiInfo.serverStatus.motd, "Welcome to MovieDuels MP!", sizeof(uiInfo.serverStatus.motd));
		len = strlen(uiInfo.serverStatus.motd);
	}
	if (len != uiInfo.serverStatus.motdLen) {
		uiInfo.serverStatus.motdLen = len;
		uiInfo.serverStatus.motdWidth = -1;
	}

	lanSource = UI_SourceForLAN();

	if (force) {
		// clear number of displayed servers
		uiInfo.serverStatus.numDisplayServers = 0;
		uiInfo.serverStatus.numPlayersOnServers = 0;
		// set list box index to zero
		Menu_SetFeederSelection(NULL, FEEDER_SERVERS, 0, NULL);
		// mark all servers as visible so we store ping updates for them
		trap->LAN_MarkServerVisible(lanSource, -1, qtrue);
	}

	// get the server count (comes from the master)
	count = trap->LAN_GetServerCount(lanSource);
	if (count == -1 || (ui_netSource.integer == UIAS_LOCAL && count == 0)) {
		// still waiting on a response from the master
		uiInfo.serverStatus.numDisplayServers = 0;
		uiInfo.serverStatus.numPlayersOnServers = 0;
		uiInfo.serverStatus.nextDisplayRefresh = uiInfo.uiDC.realTime + 500;
		return;
	}

	trap->Cvar_Update(&ui_browserFilterInvalidInfo);
	trap->Cvar_Update(&ui_browserShowEmpty);
	trap->Cvar_Update(&ui_browserShowFull);
	trap->Cvar_Update(&ui_browserShowPasswordProtected);
	trap->Cvar_Update(&ui_serverFilterType);
	trap->Cvar_Update(&ui_joinGametype);

	for (i = 0; i < count; i++) {
		// if we already got info for this server
		if (!trap->LAN_ServerIsVisible(lanSource, i)) {
			continue;
		}
		//		visible = qtrue;
				// get the ping for this server
		ping = trap->LAN_GetServerPing(lanSource, i);
		if (ping > 0 || ui_netSource.integer == UIAS_FAVORITES) {
			trap->LAN_GetServerInfo(lanSource, i, info, MAX_STRING_CHARS);

			// don't list servers with invalid info
			if (ui_browserFilterInvalidInfo.integer != 0 && !UI_ServerInfoIsValid(info)) {
				trap->LAN_MarkServerVisible(lanSource, i, qfalse);
				continue;
			}

			//Only show MovieDuels as the filter option, since that's the only one that works for MP
			{
				const char* hostname = Info_ValueForKey(info, "hostname");

				if (Q_stricmp(hostname, "MovieDuels") != 0)//SERVER FILTER
				{
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			clients = atoi(Info_ValueForKey(info, "clients"));
			uiInfo.serverStatus.numPlayersOnServers += clients;

			if (ui_browserShowEmpty.integer == 0) {
				if (clients == 0) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_browserShowFull.integer == 0) {
				maxClients = atoi(Info_ValueForKey(info, "sv_maxclients"));
				if (clients == maxClients) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_browserShowPasswordProtected.integer == 0) {
				passw = atoi(Info_ValueForKey(info, "needpass"));
				if (passw && !ui_browserShowPasswordProtected.integer) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (uiInfo.joinGameTypes[ui_joinGametype.integer].gtEnum != -1) {
				game = atoi(Info_ValueForKey(info, "gametype"));
				if (game != uiInfo.joinGameTypes[ui_joinGametype.integer].gtEnum) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}

			if (ui_serverFilterType.integer > 0 && ui_serverFilterType.integer <= uiInfo.modCount) {
				if (Q_stricmp(Info_ValueForKey(info, "game"), UI_FilterDir(ui_serverFilterType.integer)) != 0) {
					trap->LAN_MarkServerVisible(lanSource, i, qfalse);
					continue;
				}
			}
			// make sure we never add a favorite server twice
			if (ui_netSource.integer == UIAS_FAVORITES) {
				UI_RemoveServerFromDisplayList(i);
			}
			// insert the server into the list
			UI_BinaryServerInsertion(i);
			// done with this server
			if (ping > 0) {
				trap->LAN_MarkServerVisible(lanSource, i, qfalse);
			}
		}
	}

	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime;

	// if there were no servers visible for ping updates
//	if (!visible) {
//		UI_StopServerRefresh();
//		uiInfo.serverStatus.nextDisplayRefresh = 0;
//	}
}

typedef struct serverStatusCvar_s
{
	char* name, * altName;
} serverStatusCvar_t;

serverStatusCvar_t serverStatusCvars[] = {
	{ "sv_hostname", "Name" },
	{ "Address", "" },
	{ "gamename", "Game name" },
	{ "g_gametype", "Game type" },
	{ "mapname", "Map" },
	{ "version", "" },
	{ "protocol", "" },
	{ "timelimit", "" },
	{ "fraglimit", "" },
	{ NULL, NULL }
};

/*
==================
UI_SortServerStatusInfo
==================
*/
static void UI_SortServerStatusInfo(serverStatusInfo_t * info)
{
	// FIXME: if "gamename" == "base" or "missionpack" then
	// replace the gametype number by FFA, CTF etc.
	//
	int index = 0;
	const int numLines = Com_Clampi(0, MAX_SERVERSTATUS_LINES, info->numLines);
	for (int i = 0; serverStatusCvars[i].name; i++)
	{
		for (int j = 0; j < numLines; j++)
		{
			if (!info->lines[j][1] || info->lines[j][1][0])
			{
				continue;
			}
			if (!Q_stricmp(serverStatusCvars[i].name, info->lines[j][0]))
			{
				// swap lines
				char* tmp1 = info->lines[index][0];
				char* tmp2 = info->lines[index][3];
				info->lines[index][0] = info->lines[j][0];
				info->lines[index][3] = info->lines[j][3];
				info->lines[j][0] = tmp1;
				info->lines[j][3] = tmp2;
				//
				if (strlen(serverStatusCvars[i].altName))
				{
					info->lines[index][0] = serverStatusCvars[i].altName;
				}
				index++;
			}
		}
	}
}

/*
==================
UI_GetServerStatusInfo
==================
*/
static int UI_GetServerStatusInfo(const char* serverAddress, serverStatusInfo_t * info)
{
	if (!info)
	{
		trap->LAN_ServerStatus(serverAddress, NULL, 0);
		return qfalse;
	}
	memset(info, 0, sizeof * info);
	if (trap->LAN_ServerStatus(serverAddress, info->text, sizeof info->text))
	{
		Q_strncpyz(info->address, serverAddress, sizeof info->address);
		char* p = info->text;
		info->numLines = 0;
		info->lines[info->numLines][0] = "Address";
		info->lines[info->numLines][1] = "";
		info->lines[info->numLines][2] = "";
		info->lines[info->numLines][3] = info->address;
		info->numLines++;
		// get the cvars
		while (p && *p)
		{
			p = strchr(p, '\\');
			if (!p) break;
			*p++ = '\0';
			if (*p == '\\')
				break;
			info->lines[info->numLines][0] = p;
			info->lines[info->numLines][1] = "";
			info->lines[info->numLines][2] = "";
			p = strchr(p, '\\');
			if (!p) break;
			*p++ = '\0';
			info->lines[info->numLines][3] = p;

			info->numLines++;
			if (info->numLines >= MAX_SERVERSTATUS_LINES)
				break;
		}
		// get the player list
		if (info->numLines < MAX_SERVERSTATUS_LINES - 3)
		{
			// empty line
			info->lines[info->numLines][0] = "";
			info->lines[info->numLines][1] = "";
			info->lines[info->numLines][2] = "";
			info->lines[info->numLines][3] = "";
			info->numLines++;
			// header
			info->lines[info->numLines][0] = "num";
			info->lines[info->numLines][1] = "score";
			info->lines[info->numLines][2] = "ping";
			info->lines[info->numLines][3] = "name";
			info->numLines++;
			// parse players
			int i = 0;
			int len = 0;
			while (p && *p)
			{
				if (*p == '\\')
					*p++ = '\0';
				char* score = p;
				p = strchr(p, ' ');
				if (!p)
					break;
				*p++ = '\0';
				char* ping = p;
				p = strchr(p, ' ');
				if (!p)
					break;
				*p++ = '\0';
				char* name = p;
				Com_sprintf(&info->pings[len], sizeof info->pings - len, "%d", i);
				info->lines[info->numLines][0] = &info->pings[len];
				len += strlen(&info->pings[len]) + 1;
				info->lines[info->numLines][1] = score;
				info->lines[info->numLines][2] = ping;
				info->lines[info->numLines][3] = name;
				info->numLines++;
				if (info->numLines >= MAX_SERVERSTATUS_LINES)
					break;
				p = strchr(p, '\\');
				if (!p)
					break;
				*p++ = '\0';
				//
				i++;
			}
		}
		UI_SortServerStatusInfo(info);
		return qtrue;
	}
	return qfalse;
}

/*
==================
UI_BuildFindPlayerList
==================
*/
static void UI_BuildFindPlayerList(qboolean force)
{
	static int num_found;
	int i = 0;
	serverStatusInfo_t info = { 0 };

	if (!force)
	{
		if (!uiInfo.nextFindPlayerRefresh || uiInfo.nextFindPlayerRefresh > uiInfo.uiDC.realTime)
		{
			return;
		}
	}
	else
	{
		memset(&uiInfo.pendingServerStatus, 0, sizeof uiInfo.pendingServerStatus);
		uiInfo.numFoundPlayerServers = 0;
		uiInfo.currentFoundPlayerServer = 0;
		trap->Cvar_VariableStringBuffer("ui_findPlayer", uiInfo.findPlayerName, sizeof uiInfo.findPlayerName);
		Q_StripColor(uiInfo.findPlayerName);
		// should have a string of some length
		if (!strlen(uiInfo.findPlayerName))
		{
			uiInfo.nextFindPlayerRefresh = 0;
			return;
		}
		// set resend time
		int resend = ui_serverStatusTimeOut.integer / 2 - 10;
		if (resend < 50)
		{
			resend = 50;
		}
		trap->Cvar_Set("cl_serverStatusResendTime", va("%d", resend));
		// reset all server status requests
		trap->LAN_ServerStatus(NULL, NULL, 0);
		//
		uiInfo.numFoundPlayerServers = 1;

		trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
		trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
		num_found = 0;
	}
	for (i = 0; i < MAX_SERVERSTATUSREQUESTS; i++)
	{
		// if this pending server is valid
		if (uiInfo.pendingServerStatus.server[i].valid)
		{
			// try to get the server status for this server
			if (UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].adrstr, &info))
			{
				//
				num_found++;
				// parse through the server status lines
				for (int j = 0; j < info.numLines; j++)
				{
					char name[MAX_NAME_LENGTH + 2] = { 0 };
					// should have ping info
					if (!info.lines[j][2] || !info.lines[j][2][0])
					{
						continue;
					}
					// clean string first
					Q_strncpyz(name, info.lines[j][3], sizeof name);
					Q_StripColor(name);
					// if the player name is a substring
					if (Q_stristr(name, uiInfo.findPlayerName))
					{
						// add to found server list if we have space (always leave space for a line with the number found)
						if (uiInfo.numFoundPlayerServers < MAX_FOUNDPLAYER_SERVERS - 1)
						{
							//
							Q_strncpyz(uiInfo.foundPlayerServerAddresses[uiInfo.numFoundPlayerServers - 1],
								uiInfo.pendingServerStatus.server[i].adrstr,
								sizeof uiInfo.foundPlayerServerAddresses[0]);
							Q_strncpyz(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1],
								uiInfo.pendingServerStatus.server[i].name,
								sizeof uiInfo.foundPlayerServerNames[0]);
							uiInfo.numFoundPlayerServers++;
						}
						else
						{
							// can't add any more so we're done
							uiInfo.pendingServerStatus.num = uiInfo.serverStatus.numDisplayServers;
						}
					}
				}

				trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
				trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
				uiInfo.pendingServerStatus.server[i].valid = qfalse;
			}
		}
		// if empty pending slot or timed out
		if (!uiInfo.pendingServerStatus.server[i].valid ||
			uiInfo.pendingServerStatus.server[i].startTime < uiInfo.uiDC.realTime - ui_serverStatusTimeOut.integer)
		{
			if (uiInfo.pendingServerStatus.server[i].valid)
			{
				// timed out
			}
			// reset server status request for this address
			UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].adrstr, NULL);
			// reuse pending slot
			uiInfo.pendingServerStatus.server[i].valid = qfalse;
			// if we didn't try to get the status of all servers in the main browser yet
			if (uiInfo.pendingServerStatus.num < uiInfo.serverStatus.numDisplayServers)
			{
				char infoString[MAX_STRING_CHARS] = { 0 };
				uiInfo.pendingServerStatus.server[i].startTime = uiInfo.uiDC.realTime;
				const int lanSource = UI_SourceForLAN();
				trap->LAN_GetServerAddressString(
					lanSource, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num],
					uiInfo.pendingServerStatus.server[i].adrstr,
					sizeof uiInfo.pendingServerStatus.server[i].adrstr);
				trap->LAN_GetServerInfo(
					lanSource, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num], infoString,
					sizeof infoString);
				Q_strncpyz(uiInfo.pendingServerStatus.server[i].name, Info_ValueForKey(infoString, "hostname"),
					sizeof uiInfo.pendingServerStatus.server[0].name);
				uiInfo.pendingServerStatus.server[i].valid = qtrue;
				uiInfo.pendingServerStatus.num++;

				trap->SE_GetStringTextString("MENUS_SEARCHING", holdSPString, sizeof holdSPString);
				trap->Cvar_Set("ui_playerServersFound", va(holdSPString, uiInfo.pendingServerStatus.num, num_found));
			}
		}
	}
	for (i = 0; i < MAX_SERVERSTATUSREQUESTS; i++)
	{
		if (uiInfo.pendingServerStatus.server[i].valid)
		{
			break;
		}
	}
	// if still trying to retrieve server status info
	if (i < MAX_SERVERSTATUSREQUESTS)
	{
		uiInfo.nextFindPlayerRefresh = uiInfo.uiDC.realTime + 25;
	}
	else
	{
		trap->SE_GetStringTextString("MENUS_SERVERS_FOUNDWITH", holdSPString, sizeof holdSPString);
		// add a line that shows the number of servers found
		if (!uiInfo.numFoundPlayerServers)
		{
			trap->Cvar_Set("ui_playerServersFound", va(holdSPString,
				0,
				"s",
				uiInfo.findPlayerName));
		}
		else
		{
			trap->Cvar_Set("ui_playerServersFound", va(holdSPString,
				uiInfo.numFoundPlayerServers - 1,
				uiInfo.numFoundPlayerServers == 2 ? "" : "s",
				uiInfo.findPlayerName));
		}
		uiInfo.nextFindPlayerRefresh = 0;
		// show the server status info for the selected server
		UI_FeederSelection(FEEDER_FINDPLAYER, uiInfo.currentFoundPlayerServer, NULL);
	}
}

/*
==================
UI_BuildServerStatus
==================
*/
static void UI_BuildServerStatus(qboolean force)
{
	if (uiInfo.nextFindPlayerRefresh)
	{
		return;
	}
	if (!force)
	{
		if (!uiInfo.nextServerStatusRefresh || uiInfo.nextServerStatusRefresh > uiInfo.uiDC.realTime)
		{
			return;
		}
	}
	else
	{
		Menu_SetFeederSelection(NULL, FEEDER_SERVERSTATUS, 0, NULL);
		uiInfo.serverStatusInfo.numLines = 0;
		// reset all server status requests
		trap->LAN_ServerStatus(NULL, NULL, 0);
	}
	if (uiInfo.serverStatus.currentServer < 0 || uiInfo.serverStatus.currentServer > uiInfo.serverStatus.
		numDisplayServers || uiInfo.serverStatus.numDisplayServers == 0)
	{
		return;
	}
	if (UI_GetServerStatusInfo(uiInfo.serverStatusAddress, &uiInfo.serverStatusInfo))
	{
		uiInfo.nextServerStatusRefresh = 0;
		UI_GetServerStatusInfo(uiInfo.serverStatusAddress, NULL);
	}
	else
	{
		uiInfo.nextServerStatusRefresh = uiInfo.uiDC.realTime + 500;
	}
}

/*
==================
UI_FeederCount
==================
*/
static int UI_FeederCount(float feederID)
{
	int team = 0, baseClass = 0, count = 0, i = 0;
	static char info[MAX_STRING_CHARS];

	switch ((int)feederID)
	{
	case FEEDER_MD_FACTION:
	case FEEDER_MD_MODELS:
	case FEEDER_MD_VARIANTS:
		return MD_FeederCount((int)feederID);
	case FEEDER_SINGLE_SABER_HILTS:
		return mdSingleHiltList.count;
	case FEEDER_STAFF_SABER_HILTS:
		return mdStaffHiltList.count;
	case FEEDER_SABER_SINGLE_INFO:

		for (i = 0; i < MAX_SABER_HILTS; i++)
		{
			if (saberSingleHiltInfo[i])
			{
				count++;
			}
			else
			{
				//done
				break;
			}
		}
		return count;

	case FEEDER_SABER_STAFF_INFO:

		for (i = 0; i < MAX_SABER_HILTS; i++)
		{
			if (saberStaffHiltInfo[i])
			{
				count++;
			}
			else
			{
				//done
				break;
			}
		}
		return count;

	case FEEDER_Q3HEADS:
		return UI_HeadCountByColor();

	case FEEDER_SIEGE_TEAM1:
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return 0;
			}
		}
		return siegeTeam1->numClasses;
	case FEEDER_SIEGE_TEAM2:
		if (!siegeTeam2)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam2)
			{
				return 0;
			}
		}
		return siegeTeam2->numClasses;

	case FEEDER_FORCECFG:
	{
		if (uiForceSide == FORCE_LIGHTSIDE)
		{
			return uiInfo.forceConfigCount - uiInfo.forceConfigLightIndexBegin;
		}
		return uiInfo.forceConfigLightIndexBegin + 1;
	}

	case FEEDER_CINEMATICS:
		return uiInfo.movieCount;

	case FEEDER_MAPS:
	case FEEDER_ALLMAPS:
		return UI_MapCountByGameType(feederID == FEEDER_MAPS ? qtrue : qfalse);

	case FEEDER_SERVERS:
		return uiInfo.serverStatus.numDisplayServers;

	case FEEDER_SERVERSTATUS:
		return Com_Clampi(0, MAX_SERVERSTATUS_LINES, uiInfo.serverStatusInfo.numLines);

	case FEEDER_FINDPLAYER:
		return uiInfo.numFoundPlayerServers;

	case FEEDER_PLAYER_LIST:
		if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
		{
			uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
			UI_BuildPlayerList();
		}
		return uiInfo.playerCount;

	case FEEDER_TEAM_LIST:
		if (uiInfo.uiDC.realTime > uiInfo.playerRefresh)
		{
			uiInfo.playerRefresh = uiInfo.uiDC.realTime + 3000;
			UI_BuildPlayerList();
		}
		return uiInfo.myTeamCount;

	case FEEDER_MODS:
		return uiInfo.modCount;

	case FEEDER_DEMOS:
		return uiInfo.demoCount;

	case FEEDER_MOVES:

		for (i = 0; i < MAX_MOVES; i++)
		{
			if (datapadMoveData[uiInfo.movesTitleIndex][i].title)
			{
				count++;
			}
		}

		return count;

	case FEEDER_MOVES_TITLES:
		return MD_MOVE_TITLE_MAX;

	case FEEDER_PLAYER_SPECIES:
		return uiInfo.playerSpeciesCount;

	case FEEDER_PLAYER_SKIN_HEAD:
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount;

	case FEEDER_PLAYER_SKIN_TORSO:
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount;

	case FEEDER_PLAYER_SKIN_LEGS:
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount;

	case FEEDER_COLORCHOICES:
		return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount;

	case FEEDER_SIEGE_BASE_CLASS:
		team = (int)trap->Cvar_VariableValue("ui_team");
		baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		if (team == SIEGETEAM_TEAM1 ||
			team == SIEGETEAM_TEAM2)
		{
			// Is it a valid base class?
			if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
			{
				return BG_SiegeCountBaseClass(team, baseClass);
			}
		}
		return 0;

		// Get the count of weapons
	case FEEDER_SIEGE_CLASS_WEAPONS:
		//count them up
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_weapon%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				count++;
			}
		}

		return count;

		// Get the count of inventory
	case FEEDER_SIEGE_CLASS_INVENTORY:
		//count them up
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_item%i", i), info, sizeof info);
			// A hack so health and ammo dispenser icons don't show up.
			if (Q_stricmp(info, "gfx/2d/select") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_health_disp") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_ammo_disp") != 0)
			{
				count++;
			}
		}
		return count;

		// Get the count of force powers
	case FEEDER_SIEGE_CLASS_FORCE:
		//count them up
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_power%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				count++;
			}
		}
		return count;
	case FEEDER_HOLOCRON_LIST:
		return uiInfo.holocronCount;
	case FEEDER_ADMIN_NPCS:
	case FEEDER_ADMIN_VEHICLES:
		return UI_SpawnListCount(UI_SpawnListFor((int)feederID));
	default:;
	}

	return 0;
}

static qboolean UI_Crosshair_HandleKey(int flags, float* special, int key)
{
#endif
	if (key == A_MOUSE1 || key == A_MOUSE2 || key == A_ENTER || key == A_KP_ENTER)
	{
		if (key == A_MOUSE2)
		{
			uiInfo.currentCrosshair--;
		}
		else
		{
			uiInfo.currentCrosshair++;
		}

		if (uiInfo.currentCrosshair >= NUM_CROSSHAIRS)
		{
			uiInfo.currentCrosshair = 0;
		}
		else if (uiInfo.currentCrosshair < 0)
		{
			uiInfo.currentCrosshair = NUM_CROSSHAIRS - 1;
		}
#ifdef SP_GAME
		Cvar_Set("cg_drawCrosshair", va("%d", uiInfo.currentCrosshair));
		return qtrue;
	}
	return qfalse;
}

static qboolean UI_OwnerDrawHandleKey(const int ownerDraw, const int flags, float* special, const int key)
{
	switch (ownerDraw)
	{
	case UI_CROSSHAIR:
		UI_Crosshair_HandleKey(flags, special, key);
		break;
	default:
		break;
	}

	return qfalse;
}

//unfortunately we cannot rely on any game/cgame module code to do our animation stuff,
//because the ui can be loaded while the game/cgame are not loaded. So we're going to recreate what we need here.
#undef MAX_ANIM_FILES
#define MAX_ANIM_FILES 32

class ui_animFileSet_t
{
public:
	char filename[MAX_QPATH];
	animation_t animations[MAX_ANIMATIONS];
}; // ui_animFileSet_t
static ui_animFileSet_t ui_knownAnimFileSets[MAX_ANIM_FILES];

int ui_numKnownAnimFileSets;

/*
==============================
UI_ParseAnimationFile

Parses animation.cfg into the UI animation table.
Modern version using shared AnimCFG helpers.
==============================
*/
static qboolean UI_ParseAnimationFile(const char* af_filename)
{
	// Sized to the file instead of a fixed 180 KB buffer.
	std::vector<char> text;

	animation_t* animations = ui_knownAnimFileSets[ui_numKnownAnimFileSets].animations;

	// Load animation.cfg using renderer cache
	if (!AnimCFG_Load(re.GetAnimationCFG, af_filename, text))
	{
		return qfalse;
	}

	const char* text_p = text.data();

	// Initialise all animations with defaults
	for (int i = 0; i < MAX_ANIMATIONS; i++)
	{
		animations[i].firstFrame = 0;
		animations[i].numFrames = 0;
		animations[i].loopFrames = -1;
		animations[i].frameLerp = 100;
	}

	COM_BeginParseSession();

	while (qtrue)
	{
		// Read animation name
		const char* token = COM_Parse(&text_p);
		if (!token || !token[0])
		{
			break; // EOF
		}

		const int animNum = AnimTable_GetID(token);
		if (animNum < 0 || animNum >= MAX_ANIMATIONS)
		{
			// Skip unknown tokens until end of line
			do
			{
				token = COM_ParseExt(&text_p, qfalse);
			} while (token && token[0] != '\0');

			continue;
		}

		// Preserve name for warnings
		char anim_name[MAX_QPATH];
		Q_strncpyz(anim_name, token, sizeof(anim_name));

		// Read row values
		AnimCFG_Row row;
		if (!AnimCFG_ReadRow(&text_p, row))
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: %s has an incomplete row for %s, ignored\n",
				af_filename, anim_name);
			continue;
		}

		// Store validated row
		AnimCFG_Store(animations[animNum], row, anim_name, af_filename);
	}

	COM_EndParseSession();
	return qtrue;
}

static qboolean UI_ParseAnimFileSet(const char* animCFG, int* animFileIndex)
{
	//Not going to bother parsing the sound config here.
	char afilename[MAX_QPATH];
	char strippedName[MAX_QPATH];
	int i = 0;

	Q_strncpyz(strippedName, animCFG, sizeof strippedName);
	char* slash = strrchr(strippedName, '/');
	if (slash)
	{
		// truncate modelName to find just the dir not the extension
		*slash = 0;
	}

	//if this anims file was loaded before, don't parse it again, just point to the correct table of info
	for (i = 0; i < ui_numKnownAnimFileSets; i++)
	{
		if (Q_stricmp(ui_knownAnimFileSets[i].filename, strippedName) == 0)
		{
			*animFileIndex = i;
			return qtrue;
		}
	}

	if (ui_numKnownAnimFileSets == MAX_ANIM_FILES)
	{
		//TOO MANY!
		for (i = 0; i < MAX_ANIM_FILES; i++)
		{
			Com_Printf("animfile[%d]: %s\n", i, ui_knownAnimFileSets[i].filename);
		}
		Com_Error(ERR_FATAL, "UI_ParseAnimFileSet: %d == MAX_ANIM_FILES == %d", ui_numKnownAnimFileSets,
			MAX_ANIM_FILES);
	}

	//Okay, time to parse in a new one
	Q_strncpyz(ui_knownAnimFileSets[ui_numKnownAnimFileSets].filename, strippedName,
		sizeof ui_knownAnimFileSets[ui_numKnownAnimFileSets].filename);

	// Load and parse animations.cfg file
	Com_sprintf(afilename, sizeof afilename, "%s/animation.cfg", strippedName);
	if (!UI_ParseAnimationFile(afilename))
	{
		*animFileIndex = -1;
		return qfalse;
	}

	//set index and increment
	*animFileIndex = ui_numKnownAnimFileSets++;

	return qtrue;
}

static int UI_G2SetAnim(CGhoul2Info * ghlInfo, const char* boneName, const int animNum, const qboolean freeze)
{
	int animIndex = 0;

	const char* GLAName = re.G2API_GetGLAName(ghlInfo);

	if (!GLAName || !GLAName[0])
	{
		return 0;
	}

	UI_ParseAnimFileSet(GLAName, &animIndex);

	if (animIndex != -1)
	{
		const animation_t* anim = &ui_knownAnimFileSets[animIndex].animations[animNum];
		if (anim->numFrames <= 0)
		{
			return 0;
		}
		const int sFrame = anim->firstFrame;
		const int eFrame = anim->firstFrame + anim->numFrames;
		int flags = BONE_ANIM_OVERRIDE;
		const int time = uiInfo.uiDC.realTime;
		const float animSpeed = 50.0f / anim->frameLerp;

		// Freeze anim if it's not looping, special hack for datapad moves menu
		if (freeze)
		{
			if (anim->loopFrames == -1)
			{
				flags = BONE_ANIM_OVERRIDE_FREEZE;
			}
			else
			{
				flags = BONE_ANIM_OVERRIDE_LOOP;
			}
		}
		else if (anim->loopFrames != -1)
		{
			flags = BONE_ANIM_OVERRIDE_LOOP;
		}
		flags |= BONE_ANIM_BLEND;
		constexpr int blend_time = 150;

		re.G2API_SetBoneAnim(ghlInfo, boneName, sFrame, eFrame, flags, animSpeed, time, -1, blend_time);

		return anim->frameLerp * (anim->numFrames - 2);
	}

	return 0;
}

static qboolean UI_ParseColorData(const char* buf, playerSpeciesInfo_t & species)
{
	const char* p = buf;

	COM_BeginParseSession();

	species.ColorCount = 0;
	species.ColorMax = 16;

	// Initial allocation
	species.Color = static_cast<playerColor_t*>(
		malloc(species.ColorMax * sizeof(playerColor_t)));

	if (!species.Color)
	{
		COM_EndParseSession();
		return qfalse;
	}

	while (p)
	{
		// Read shader token
		const char* token = COM_ParseExt(&p, qtrue);
		if (token[0] == '\0')
		{
			COM_EndParseSession();
			return (species.ColorCount != 0) ? qtrue : qfalse;
		}

		// Expand array if needed (SAFE REALLOC)
		if (species.ColorCount >= species.ColorMax)
		{
			species.ColorMax *= 2;

			void* newPtr = realloc(species.Color,
				species.ColorMax * sizeof(playerColor_t));

			if (!newPtr)
			{
				// Free everything allocated so far
				free(species.Color);
				species.Color = nullptr;

				COM_EndParseSession();
				return qfalse;
			}

			species.Color = static_cast<playerColor_t*>(newPtr);
		}

		// Prepare new entry
		memset(&species.Color[species.ColorCount], 0, sizeof(playerColor_t));
		Q_strncpyz(species.Color[species.ColorCount].shader, token, MAX_QPATH);

		// Expect '{'
		token = COM_ParseExt(&p, qtrue);
		if (token[0] != '{')
		{
			COM_EndParseSession();
			return qfalse;
		}

		// Parse action block
		token = COM_ParseExt(&p, qtrue);
		while (token[0] != '}')
		{
			if (token[0] == '\0')
			{
				COM_EndParseSession();
				return qfalse;
			}

			Q_strcat(species.Color[species.ColorCount].actionText,
				ACTION_BUFFER_SIZE, token);
			Q_strcat(species.Color[species.ColorCount].actionText,
				ACTION_BUFFER_SIZE, " ");

			token = COM_ParseExt(&p, qtrue);
		}

		species.ColorCount++;
	}

	COM_EndParseSession();
	return qtrue; // logically unreachable, but kept for completeness
}

/*
=================
bIsImageFile
builds path and scans for valid image extentions
=================
*/
static qboolean IsImageFile(const char* dirptr, const char* skinname, const qboolean building)
{
	char fpath[MAX_QPATH];
	int f = 0;

	Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.jpg", dirptr, skinname);
	ui.FS_FOpenFile(fpath, &f, FS_READ);
	if (!f)
	{
		//not there, try png
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.png", dirptr, skinname);
		ui.FS_FOpenFile(fpath, &f, FS_READ);
	}
	if (!f)
	{
		//not there, try tga
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.tga", dirptr, skinname);
		ui.FS_FOpenFile(fpath, &f, FS_READ);
	}
	if (f)
	{
		ui.FS_FCloseFile(f);
		if (building) ui.R_RegisterShaderNoMip(fpath);
		return qtrue;
	}

	return qfalse;
}
#else
		trap->Cvar_Set("cg_drawCrosshair", va("%d", uiInfo.currentCrosshair));
		return qtrue;
}
	return qfalse;
}

static const char* UI_SelectedMap(int index, int* actual)
{
	int c = 0;
	*actual = 0;

	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			if (c == index)
			{
				*actual = i;
				return uiInfo.mapList[i].mapName;
			}
			c++;
		}
	}
	return "";
}

/*
==================
UI_HeadCountByColor
==================
*/
static const char* UI_SelectedTeamHead(int index, int* actual)
{
	char* teamname = NULL;
	int c = 0;

	switch (uiSkinColor)
	{
	case TEAM_BLUE:
		teamname = "/blue";
		break;
	case TEAM_RED:
		teamname = "/red";
		break;
	default:
		teamname = "/default";
		break;
	}

	// Count each head with this color

	for (int i = 0; i < uiInfo.q3HeadCount; i++)
	{
		if (uiInfo.q3HeadNames[i][0] && strstr(uiInfo.q3HeadNames[i], teamname))
		{
			if (c == index)
			{
				*actual = i;
				return uiInfo.q3HeadNames[i];
			}
			c++;
		}
	}
	return "";
}

static int UI_GetIndexFromSelection(int actual)
{
	int c = 0;
	for (int i = 0; i < uiInfo.mapCount; i++)
	{
		if (uiInfo.mapList[i].active)
		{
			if (i == actual)
			{
				return c;
			}
			c++;
		}
	}
	return 0;
}

static void UI_UpdatePendingPings(void)
{
	trap->LAN_ResetPings(UI_SourceForLAN());
	uiInfo.serverStatus.refreshActive = qtrue;
	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
}

static const char* UI_FeederItemText(float feederID, int index, int column,
	qhandle_t* handle, qhandle_t* handle2, qhandle_t* handle3)
{
	static char info[MAX_STRING_CHARS];
	// don't change this size without changing the sizes inside the SaberProperName calls
	static char hostname[MAX_HOSTNAMELENGTH] = { 0 };
	static int lastColumn = -1;
	*handle = *handle2 = *handle3 = -1;

	if (feederID == FEEDER_MD_FACTION)
	{
		return index >= 0 && index < TOTAL_ERAS ? eraNames[index] : "";
	}
	if (feederID == FEEDER_SINGLE_SABER_HILTS || feederID == FEEDER_STAFF_SABER_HILTS)
	{
		const mdSaberHiltList_t* list = feederID == FEEDER_STAFF_SABER_HILTS ? &mdStaffHiltList : &mdSingleHiltList;
		if (index < 0 || index >= list->count)
		{
			return "";
		}
		if (list->name[index] && list->name[index][0] == '@')
		{
			trap->SE_GetStringTextString(&list->name[index][1], info, sizeof info);
		}
		else if (!UI_SaberProperNameForSaber(list->hilt[index], info) || !info[0])
		{
			Q_strncpyz(info, list->hilt[index], sizeof info);
		}
		return info;
	}
	if (feederID == FEEDER_SABER_SINGLE_INFO)
	{
		UI_SaberProperNameForSaber(saberSingleHiltInfo[index], info);
		return info;
	}
	if (feederID == FEEDER_SABER_STAFF_INFO)
	{
		UI_SaberProperNameForSaber(saberStaffHiltInfo[index], info);
		return info;
	}
	if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		return UI_SelectedTeamHead(index, &actual);
	}
	if (feederID == FEEDER_SIEGE_TEAM1)
	{
		return ""; //nothing I guess, the description part can cover this
	}
	if (feederID == FEEDER_SIEGE_TEAM2)
	{
		return ""; //nothing I guess, the description part can cover this
	}
	if (feederID == FEEDER_FORCECFG)
	{
		if (index >= 0 && index < uiInfo.forceConfigCount)
		{
			if (index == 0)
			{
				//always show "custom"
				return uiInfo.forceConfigNames[index];
			}
			if (uiForceSide == FORCE_LIGHTSIDE)
			{
				index += uiInfo.forceConfigLightIndexBegin;
				if (index < 0)
				{
					return NULL;
				}
				if (index >= uiInfo.forceConfigCount)
				{
					return NULL;
				}
				return uiInfo.forceConfigNames[index];
			}
			if (uiForceSide == FORCE_DARKSIDE)
			{
				index += uiInfo.forceConfigDarkIndexBegin;
				if (index < 0)
				{
					return NULL;
				}
				if (index > uiInfo.forceConfigLightIndexBegin)
				{
					//dark gets read in before light
					return NULL;
				}
				if (index >= uiInfo.forceConfigCount)
				{
					return NULL;
				}
				return uiInfo.forceConfigNames[index];
			}
			return NULL;
		}
	}
	else if (feederID == FEEDER_MAPS || feederID == FEEDER_ALLMAPS)
	{
		int actual = 0;
		return UI_SelectedMap(index, &actual);
	}
	else if (feederID == FEEDER_SERVERS)
	{
		if (index >= 0 && index < uiInfo.serverStatus.numDisplayServers)
		{
			static int lastTime = 0;
			static char needPass[32];
			static char clientBuff[32];
			int game = 0;
			if (lastColumn != column || lastTime > uiInfo.uiDC.realTime + 5000)
			{
				trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info,
					MAX_STRING_CHARS);
				lastColumn = column;
				lastTime = uiInfo.uiDC.realTime;
			}
			const int ping = atoi(Info_ValueForKey(info, "ping"));
			if (ping == -1)
			{
				// if we ever see a ping that is out of date, do a server refresh
				// UI_UpdatePendingPings();
			}
			switch (column)
			{
			case SORT_HOST:
			{
				if (ping < 0)
				{
					return Info_ValueForKey(info, "addr");
				}
				const int gametype = atoi(Info_ValueForKey(info, "gametype"));
				//check for password
				if (atoi(Info_ValueForKey(info, "needpass")))
				{
					*handle3 = uiInfo.uiDC.Assets.needPass;
				}
				//check for saberonly and restricted force powers
				if (gametype != GT_JEDIMASTER)
				{
					qboolean saberOnly = qtrue;
					qboolean allForceDisabled = qfalse;
					int i = 0;

					//check force
					const qboolean restrictedForce = atoi(Info_ValueForKey(info, "fdisable"));
					if (UI_AllForceDisabled(restrictedForce))
					{
						//all force powers are disabled
						allForceDisabled = qtrue;
						*handle2 = uiInfo.uiDC.Assets.noForce;
					}
					else if (restrictedForce)
					{
						//at least one force power is disabled
						*handle2 = uiInfo.uiDC.Assets.forceRestrict;
					}

					//check weaps
					const int wDisable = atoi(Info_ValueForKey(info, "wdisable"));

					while (i < WP_NUM_OWNABLE_WEAPONS)
					{
						if (!(WP_MASK_HAS(wDisable, i)) && i != WP_SABER && i != WP_NONE)
						{
							saberOnly = qfalse;
						}

						i++;
					}
					if (saberOnly)
					{
						*handle = uiInfo.uiDC.Assets.saberOnly;
					}
					else if (atoi(Info_ValueForKey(info, "truejedi")) != 0)
					{
						if (gametype != GT_HOLOCRON
							&& gametype != GT_JEDIMASTER
							&& !saberOnly
							&& !allForceDisabled)
						{
							//truejedi is on and allowed in this mode
							*handle = uiInfo.uiDC.Assets.trueJedi;
						}
					}
				}
				if (ui_netSource.integer == UIAS_LOCAL)
				{
					int nettype = atoi(Info_ValueForKey(info, "nettype"));

					if (nettype < 0 || nettype >= numNetNames)
					{
						nettype = 0;
					}

					Com_sprintf(hostname, sizeof hostname, "%s [%s]",
						Info_ValueForKey(info, "hostname"),
						netNames[nettype]);
					return hostname;
				}
				if (atoi(Info_ValueForKey(info, "sv_allowAnonymous")) != 0)
				{
					// anonymous server
					Com_sprintf(hostname, sizeof hostname, "(A) %s",
						Info_ValueForKey(info, "hostname"));
				}
				else
				{
					Com_sprintf(hostname, sizeof hostname, "%s",
						Info_ValueForKey(info, "hostname"));
				}
				return hostname;
			}
			case SORT_MAP:
				return Info_ValueForKey(info, "mapname");
			case SORT_CLIENTS:
				Com_sprintf(clientBuff, sizeof clientBuff, "%s (%s)", Info_ValueForKey(info, "clients"),
					Info_ValueForKey(info, "sv_maxclients"));
				return clientBuff;
			case SORT_GAME:
				game = atoi(Info_ValueForKey(info, "gametype"));
				if (game >= 0 && game < numGameTypes)
				{
					Q_strncpyz(needPass, gameTypes[game], sizeof needPass);
				}
				else
				{
					if (ping <= 0)
						Q_strncpyz(needPass, "Inactive", sizeof needPass);
					Q_strncpyz(needPass, "Unknown", sizeof needPass);
				}

				return needPass;
			case SORT_PING:
			{
				if (ping < 0)
				{
					return "...";
				}
				return Info_ValueForKey(info, "ping");
			}
			default:;
			}
		}
	}
	else if (feederID == FEEDER_SERVERSTATUS)
	{
		if (index >= 0 && index < uiInfo.serverStatusInfo.numLines)
		{
			if (column >= 0 && column < 4)
			{
				return uiInfo.serverStatusInfo.lines[index][column];
			}
		}
	}
	else if (feederID == FEEDER_FINDPLAYER)
	{
		if (index >= 0 && index < uiInfo.numFoundPlayerServers)
		{
			return uiInfo.foundPlayerServerNames[index];
		}
	}
	else if (feederID == FEEDER_PLAYER_LIST)
	{
		if (index >= 0 && index < uiInfo.playerCount)
		{
			return uiInfo.playerNames[index];
		}
	}
	else if (feederID == FEEDER_TEAM_LIST)
	{
		if (index >= 0 && index < uiInfo.myTeamCount)
		{
			return uiInfo.teamNames[index];
		}
	}
	else if (feederID == FEEDER_MODS)
	{
		if (index >= 0 && index < uiInfo.modCount)
		{
			if (uiInfo.modList[index].modDescr && *uiInfo.modList[index].modDescr)
			{
				return uiInfo.modList[index].modDescr;
			}
			return uiInfo.modList[index].modName;
		}
	}
	else if (feederID == FEEDER_CINEMATICS)
	{
		if (index >= 0 && index < uiInfo.movieCount)
		{
			return uiInfo.movieList[index];
		}
	}
	else if (feederID == FEEDER_DEMOS)
	{
		if (index >= 0 && index < uiInfo.demoCount)
		{
			return uiInfo.demoList[index];
		}
	}
	else if (feederID == FEEDER_MOVES)
	{
		return datapadMoveData[uiInfo.movesTitleIndex][index].title;
	}
	else if (feederID == FEEDER_MOVES_TITLES)
	{
		return datapadMoveTitleData[index];
	}
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			return uiInfo.playerSpecies[index].Name;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		return 0;
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			*handle = trap->R_RegisterShaderNoMip(
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[
					index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[
					index].name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			*handle = trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index]
				.name));
			return uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name;
		}
	}
	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		return "";
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
		return "";
	}
	else if (feederID == FEEDER_HOLOCRON_LIST)
	{
		if (index >= 0 && index < uiInfo.holocronCount)
		{
			return uiInfo.holocronNames[index];
		}
		return "";
	}
	else if (feederID == FEEDER_ADMIN_NPCS || feederID == FEEDER_ADMIN_VEHICLES)
	{
		return UI_SpawnListName(UI_SpawnListFor((int)feederID), index);
	}

	return "";
}

static qhandle_t UI_FeederItemImage(float feederID, int index)
{
	int validCnt = 0, i = 0;
	static char info[MAX_STRING_CHARS];

	if (feederID == FEEDER_MD_MODELS || feederID == FEEDER_MD_VARIANTS)
	{
		return MD_FeederItemImage((int)feederID, index);
	}

	if (feederID == FEEDER_SABER_SINGLE_INFO)
	{
		return 0;
	}
	if (feederID == FEEDER_SABER_STAFF_INFO)
	{
		return 0;
	}
	if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		UI_SelectedTeamHead(index, &actual);
		index = actual;

		if (index >= 0 && index < uiInfo.q3HeadCount)
		{
			//we want it to load them as it draws them, like the TA feeder
			//return uiInfo.q3HeadIcons[index];
			const int selModel = trap->Cvar_VariableValue("ui_selectedmodel_index");

			if (selModel != -1)
			{
				if (uiInfo.q3SelectedHead != selModel)
				{
					uiInfo.q3SelectedHead = selModel;
					Menu_SetFeederSelection(NULL, FEEDER_Q3HEADS, selModel, NULL);
				}
			}

			if (!uiInfo.q3HeadIcons[index])
			{
				//this isn't the best way of doing this I guess, but I didn't want a whole seperate string array
				//for storing shader names. I can't just replace q3HeadNames with the shader name, because we
				//print what's in q3HeadNames and the icon name would look funny.
				char iconNameFromSkinName[256] = { 0 };

				int i1 = strlen(uiInfo.q3HeadNames[index]);

				while (uiInfo.q3HeadNames[index][i1] != '/')
				{
					i1--;
				}

				i1++;
				int skinPlace = i1; //remember that this is where the skin name begins

				//now, build a full path out of what's in q3HeadNames, into iconNameFromSkinName
				Com_sprintf(iconNameFromSkinName, sizeof iconNameFromSkinName, "models/players/%s",
					uiInfo.q3HeadNames[index]);

				i1 = strlen(iconNameFromSkinName);

				while (iconNameFromSkinName[i1] != '/')
				{
					i1--;
				}

				i1++;
				iconNameFromSkinName[i1] = 0; //terminate, and append..
				Q_strcat(iconNameFromSkinName, 256, "icon_");

				//and now, for the final step, append the skin name from q3HeadNames onto the end of iconNameFromSkinName
				i1 = strlen(iconNameFromSkinName);

				while (uiInfo.q3HeadNames[index][skinPlace])
				{
					iconNameFromSkinName[i1] = uiInfo.q3HeadNames[index][skinPlace];
					i1++;
					skinPlace++;
				}
				iconNameFromSkinName[i1] = 0;

				//and now we are ready to register (thankfully this will only happen once)
				uiInfo.q3HeadIcons[index] = trap->R_RegisterShaderNoMip(iconNameFromSkinName);
			}
			return uiInfo.q3HeadIcons[index];
		}
	}
	else if (feederID == FEEDER_SIEGE_TEAM1)
	{
		if (!siegeTeam1)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam1)
			{
				return 0;
			}
		}

		if (siegeTeam1->classes[index])
		{
			return siegeTeam1->classes[index]->uiPortraitShader;
		}
		return 0;
	}
	else if (feederID == FEEDER_SIEGE_TEAM2)
	{
		if (!siegeTeam2)
		{
			UI_SetSiegeTeams();
			if (!siegeTeam2)
			{
				return 0;
			}
		}

		if (siegeTeam2->classes[index])
		{
			return siegeTeam2->classes[index]->uiPortraitShader;
		}
		return 0;
	}
	else if (feederID == FEEDER_ALLMAPS || feederID == FEEDER_MAPS)
	{
		int actual = 0;
		UI_SelectedMap(index, &actual);
		index = actual;
		if (index >= 0 && index < uiInfo.mapCount)
		{
			if (uiInfo.mapList[index].levelShot == -1)
			{
				uiInfo.mapList[index].levelShot = trap->R_RegisterShaderNoMip(uiInfo.mapList[index].imageName);
			}
			return uiInfo.mapList[index].levelShot;
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].
				name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].
				name));
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			return trap->R_RegisterShaderNoMip(va("models/players/%s/icon_%s",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Name,
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].
				name));
		}
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			return trap->R_RegisterShaderNoMip(uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].shader);
		}
	}

	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		const int team = (int)trap->Cvar_VariableValue("ui_team");
		const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		if (team == SIEGETEAM_TEAM1 ||
			team == SIEGETEAM_TEAM2)
		{
			// Is it a valid base class?
			if (baseClass >= SPC_INFANTRY && baseClass < SPC_MAX)
			{
				if (index >= 0)
				{
					return BG_GetUIPortrait(team, baseClass, index);
				}
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
		validCnt = 0;
		//count them up
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_weapon%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				if (validCnt == index)
				{
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_INVENTORY)
	{
		validCnt = 0;
		//count them up
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_item%i", i), info, sizeof info);
			// A hack so health and ammo dispenser icons don't show up.
			if (Q_stricmp(info, "gfx/2d/select") != 0
				&& Q_stricmp(info, "gfx/hud/i_icon_health_disp") != 0 &&
				Q_stricmp(info, "gfx/hud/i_icon_ammo_disp") != 0)
			{
				if (validCnt == index)
				{
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_CLASS_FORCE)
	{
		int slotI = 0;

		validCnt = 0;

		const menuDef_t* menu = Menu_GetFocused(); // Get current menu
		if (menu)
		{
			const itemDef_t* item = Menu_FindItemByName(menu, "base_class_force_feed");
			if (item)
			{
				const listBoxDef_t* listPtr = item->typeData.listbox;
				if (listPtr)
				{
					slotI = listPtr->startPos;
				}
			}
		}

		//count them up
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			trap->Cvar_VariableStringBuffer(va("ui_class_power%i", i), info, sizeof info);
			if (Q_stricmp(info, "gfx/2d/select") != 0)
			{
				if (validCnt == index)
				{
					static char info2[MAX_STRING_CHARS];
					trap->Cvar_VariableStringBuffer(va("ui_class_powerlevel%i", validCnt), info2, sizeof info2);

					trap->Cvar_Set(va("ui_class_powerlevelslot%i", index - slotI), info2);
					return trap->R_RegisterShaderNoMip(info);
				}
				validCnt++;
			}
		}
	}

	return 0;
}

qboolean UI_FeederSelection(float feederFloat, int index, itemDef_t* item)
{
	static char info[MAX_STRING_CHARS];
	const int feederID = feederFloat;

	if (feederID == FEEDER_MD_FACTION || feederID == FEEDER_MD_MODELS || feederID == FEEDER_MD_VARIANTS)
	{
		MD_FeederSelection(feederID, index);
	}
	else if (feederID == FEEDER_Q3HEADS)
	{
		int actual = 0;
		UI_SelectedTeamHead(index, &actual);
		uiInfo.q3SelectedHead = index;
		trap->Cvar_Set("ui_selectedmodel_index", va("%i", index));
		index = actual;
		if (index >= 0 && index < uiInfo.q3HeadCount)
		{
			trap->Cvar_Set("model", uiInfo.q3HeadNames[index]); //standard model
			trap->Cvar_Set("char_color_red", "255"); //standard colors
			trap->Cvar_Set("char_color_green", "255");
			trap->Cvar_Set("char_color_blue", "255");
		}
	}
	else if (feederID == FEEDER_MOVES)
	{
		const menuDef_t* menu = UI_MovesMenu();

		if (menu)
		{
			itemDef_t* item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
				const modelDef_t* modelPtr = item_def_s->typeData.model;
				if (modelPtr)
				{
					char modelPath[MAX_QPATH] = { 0 };
					int animRunLength = 0;

					ItemParse_model_g2anim_go(item_def_s, datapadMoveData[uiInfo.movesTitleIndex][index].anim);

					Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm",
						UI_Cvar_VariableString("ui_char_model"));
					ItemParse_asset_model_go(item_def_s, modelPath, &animRunLength);
					UI_UpdateCharacterSkin();

					uiInfo.moveAnimTime = uiInfo.uiDC.realTime + animRunLength;

					if (datapadMoveData[uiInfo.movesTitleIndex][index].anim)
					{
						// Play sound for anim
						if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_FORCE_JUMP)
						{
							trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveJumpSound, CHAN_LOCAL);
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_ROLL)
						{
							trap->S_StartLocalSound(uiInfo.uiDC.Assets.moveRollSound, CHAN_LOCAL);
						}
						else if (datapadMoveData[uiInfo.movesTitleIndex][index].sound == MDS_SABER)
						{
							// Randomly choose one sound
							const int soundI = Q_irand(1, 6);
							const sfxHandle_t* soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound1;
							if (soundI == 2)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound2;
							}
							else if (soundI == 3)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound3;
							}
							else if (soundI == 4)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound4;
							}
							else if (soundI == 5)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound5;
							}
							else if (soundI == 6)
							{
								soundPtr = &uiInfo.uiDC.Assets.datapadmoveSaberSound6;
							}

							trap->S_StartLocalSound(*soundPtr, CHAN_LOCAL);
						}

						if (datapadMoveData[uiInfo.movesTitleIndex][index].desc)
						{
							trap->Cvar_Set("ui_move_desc", datapadMoveData[uiInfo.movesTitleIndex][index].desc);
						}
					}
					UI_SaberAttachToChar(item_def_s);
				}
			}
		}
	}
	else if (feederID == FEEDER_MOVES_TITLES)
	{
		uiInfo.movesTitleIndex = index;
		uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
		const menuDef_t* menu = UI_MovesMenu();

		if (menu)
		{
			itemDef_t* item_def_s = Menu_FindItemByName(menu, "character");
			if (item_def_s)
			{
				const modelDef_t* modelPtr = item_def_s->typeData.model;
				if (modelPtr)
				{
					char modelPath[MAX_QPATH] = { 0 };
					int animRunLength = 0;

					uiInfo.movesBaseAnim = datapadMoveTitleBaseAnims[uiInfo.movesTitleIndex];
					ItemParse_model_g2anim_go(item_def_s, uiInfo.movesBaseAnim);

					Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm",
						UI_Cvar_VariableString("ui_char_model"));
					ItemParse_asset_model_go(item_def_s, modelPath, &animRunLength);

					UI_UpdateCharacterSkin();
				}
			}
		}
	}
	else if (feederID == FEEDER_SIEGE_TEAM1)
	{
		if (!g_siegedFeederForcedSet)
		{
			g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(siegeTeam1->classes[index]);
			trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);

			UI_SiegeSetCvarsForClass(siegeTeam1->classes[index]);
		}
		g_siegedFeederForcedSet = 0;
	}
	else if (feederID == FEEDER_SIEGE_TEAM2)
	{
		if (!g_siegedFeederForcedSet)
		{
			g_UIGloballySelectedSiegeClass = UI_SiegeClassNum(siegeTeam2->classes[index]);
			trap->Cvar_Set("ui_classDesc", g_UIClassDescriptions[g_UIGloballySelectedSiegeClass].desc);

			UI_SiegeSetCvarsForClass(siegeTeam2->classes[index]);
		}
		g_siegedFeederForcedSet = 0;
	}
	else if (feederID == FEEDER_FORCECFG)
	{
		int newindex = index;

		if (uiForceSide == FORCE_LIGHTSIDE)
		{
			newindex += uiInfo.forceConfigLightIndexBegin;
			if (newindex >= uiInfo.forceConfigCount)
			{
				return qfalse;
			}
		}
		else
		{
			//else dark
			newindex += uiInfo.forceConfigDarkIndexBegin;
			if (newindex >= uiInfo.forceConfigCount || newindex > uiInfo.forceConfigLightIndexBegin)
			{
				//dark gets read in before light
				return qfalse;
			}
		}

		if (index >= 0 && index < uiInfo.forceConfigCount)
		{
			UI_ForceConfigHandle(uiInfo.forceConfigSelected, index);
			uiInfo.forceConfigSelected = index;
		}
	}
	else if (feederID == FEEDER_MAPS || feederID == FEEDER_ALLMAPS)
	{
		int actual = 0;

		const int map = feederID == FEEDER_ALLMAPS ? ui_currentNetMap.integer : ui_currentMap.integer;
		if (uiInfo.mapList[map].cinematic >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.mapList[map].cinematic);
			uiInfo.mapList[map].cinematic = -1;
		}
		const char* checkValid = UI_SelectedMap(index, &actual);

		if (!checkValid || !checkValid[0])
		{
			//this isn't a valid map to select, so reselect the current
			index = ui_mapIndex.integer;
			UI_SelectedMap(index, &actual);
		}

		trap->Cvar_Set("ui_mapIndex", va("%d", index));
		gUISelectedMap = index;
		ui_mapIndex.integer = index;

		if (feederID == FEEDER_MAPS)
		{
			trap->Cvar_Set("ui_currentMap", va("%d", actual));
			trap->Cvar_Update(&ui_currentMap);
			uiInfo.mapList[ui_currentMap.integer].cinematic = trap->CIN_PlayCinematic(
				va("%s.roq", uiInfo.mapList[ui_currentMap.integer].mapLoadName), 0, 0, 0, 0,
				CIN_loop | CIN_silent);
		}
		else
		{
			trap->Cvar_Set("ui_currentNetMap", va("%d", actual));
			trap->Cvar_Update(&ui_currentNetMap);
			uiInfo.mapList[ui_currentNetMap.integer].cinematic = trap->CIN_PlayCinematic(
				va("%s.roq", uiInfo.mapList[ui_currentNetMap.integer].mapLoadName), 0, 0, 0, 0,
				CIN_loop | CIN_silent);
		}
	}
	else if (feederID == FEEDER_SERVERS)
	{
		uiInfo.serverStatus.currentServer = index;
		trap->LAN_GetServerInfo(UI_SourceForLAN(), uiInfo.serverStatus.displayServers[index], info,
			MAX_STRING_CHARS);
		uiInfo.serverStatus.currentServerPreview = trap->R_RegisterShaderNoMip(
			va("levelshots/%s", Info_ValueForKey(info, "mapname")));
		if (uiInfo.serverStatus.currentServerCinematic >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
			uiInfo.serverStatus.currentServerCinematic = -1;
		}
		const char* mapName = Info_ValueForKey(info, "mapname");
		if (mapName && *mapName)
		{
			uiInfo.serverStatus.currentServerCinematic = trap->CIN_PlayCinematic(
				va("%s.roq", mapName), 0, 0, 0, 0, CIN_loop | CIN_silent);
		}
	}
	else if (feederID == FEEDER_SERVERSTATUS)
	{
		//
	}
	else if (feederID == FEEDER_FINDPLAYER)
	{
		uiInfo.currentFoundPlayerServer = index;
		//
		if (index < uiInfo.numFoundPlayerServers - 1)
		{
			// build a new server status for this server
			Q_strncpyz(uiInfo.serverStatusAddress,
				uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer],
				sizeof uiInfo.serverStatusAddress);
			Menu_SetFeederSelection(NULL, FEEDER_SERVERSTATUS, 0, NULL);
			UI_BuildServerStatus(qtrue);
		}
	}
	else if (feederID == FEEDER_PLAYER_LIST)
	{
		uiInfo.playerIndex = index;
	}
	else if (feederID == FEEDER_TEAM_LIST)
	{
		uiInfo.teamIndex = index;
	}
	else if (feederID == FEEDER_MODS)
	{
		uiInfo.modIndex = index;
	}
	else if (feederID == FEEDER_CINEMATICS)
	{
		uiInfo.movieIndex = index;
		if (uiInfo.previewMovie >= 0)
		{
			trap->CIN_StopCinematic(uiInfo.previewMovie);
		}
		uiInfo.previewMovie = -1;
	}
	else if (feederID == FEEDER_DEMOS)
	{
		uiInfo.demoIndex = index;
	}
	else if (feederID == FEEDER_COLORCHOICES)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].ColorCount)
		{
			Item_RunScript(item, uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].Color[index].actionText);
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_HEAD)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHeadCount)
		{
			trap->Cvar_Set("ui_char_skin_head",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinHead[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_TORSO)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorsoCount)
		{
			trap->Cvar_Set("ui_char_skin_torso",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinTorso[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SKIN_LEGS)
	{
		if (index >= 0 && index < uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLegCount)
		{
			trap->Cvar_Set("ui_char_skin_legs",
				uiInfo.playerSpecies[uiInfo.playerSpeciesIndex].SkinLeg[index].name);
		}
	}
	else if (feederID == FEEDER_PLAYER_SPECIES)
	{
		if (index >= 0 && index < uiInfo.playerSpeciesCount)
		{
			uiInfo.playerSpeciesIndex = index;
		}
	}
	else if (feederID == FEEDER_LANGUAGES)
	{
		uiInfo.languageCountIndex = index;
	}
	else if (feederID == FEEDER_SIEGE_BASE_CLASS)
	{
		const int team = (int)trap->Cvar_VariableValue("ui_team");
		const int baseClass = (int)trap->Cvar_VariableValue("ui_siege_class");

		UI_UpdateCvarsForClass(team, baseClass, index);
	}
	else if (feederID == FEEDER_SIEGE_CLASS_WEAPONS)
	{
	}
	else if (feederID == FEEDER_SIEGE_CLASS_INVENTORY)
	{
	}
	else if (feederID == FEEDER_SIEGE_CLASS_FORCE)
	{
		trap->Cvar_VariableStringBuffer(va("ui_class_power%i", index), info, sizeof info);

		//count them up
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (strcmp(HolocronIcons[i], info) == 0)
			{
				trap->Cvar_Set("ui_itemforceinvdesc", forcepowerDesc[i]);
			}
		}
	}
	else if (feederID == FEEDER_HOLOCRON_LIST)
	{
		uiInfo.holocronIndex = index;  // store the selection
		trap->Cvar_Set("ui_selectedHolocron", uiInfo.holocronNames[index]);
	}
	else if (feederID == FEEDER_ADMIN_NPCS || feederID == FEEDER_ADMIN_VEHICLES)
	{
		spawnList_t* list = UI_SpawnListFor((int)feederID);

		Q_strncpyz(list->picked, UI_SpawnListName(list, index), sizeof list->picked);
	}
	else if (feederID == FEEDER_SINGLE_SABER_HILTS || feederID == FEEDER_STAFF_SABER_HILTS)
	{
		// as SP: the md_assignsaber scripts of the list's action set the hilt
		const mdSaberHiltList_t* list = feederID == FEEDER_STAFF_SABER_HILTS ? &mdStaffHiltList : &mdSingleHiltList;
		if (index >= 0 && index < list->count)
		{
			mdSaberHiltIndex = index;
			trap->S_StartLocalSound(trap->S_RegisterSound("sound/interface/choose_hilt.wav"), CHAN_LOCAL);
		}
	}

	return qtrue;
}

static qboolean GameType_Parse(char** p, qboolean join)
{
	const char* token = COM_ParseExt(p, qtrue);

	if (token[0] != '{')
	{
		return qfalse;
	}

	if (join)
	{
		uiInfo.numJoinGameTypes = 0;
	}
	else
	{
		uiInfo.numGameTypes = 0;
	}

	while (1)
	{
		token = COM_ParseExt(p, qtrue);

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		if (!token || token[0] == 0)
		{
			return qfalse;
		}

		if (token[0] == '{')
		{
			// two tokens per line, character name and sex
			if (join)
			{
				if (!String_Parse(p, &uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gameType) || !Int_Parse(
					p, &uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gtEnum))
				{
					return qfalse;
				}
			}
			else
			{
				if (!String_Parse(p, &uiInfo.gameTypes[uiInfo.numGameTypes].gameType) || !Int_Parse(
					p, &uiInfo.gameTypes[uiInfo.numGameTypes].gtEnum))
				{
					return qfalse;
				}
			}

			if (join)
			{
				if (uiInfo.numJoinGameTypes < MAX_GAMETYPES)
				{
					uiInfo.numJoinGameTypes++;
				}
				else
				{
					Com_Printf("Too many net game types, last one replace!\n");
				}
			}
			else
			{
				if (uiInfo.numGameTypes < MAX_GAMETYPES)
				{
					uiInfo.numGameTypes++;
				}
				else
				{
					Com_Printf("Too many game types, last one replace!\n");
				}
			}

			token = COM_ParseExt(p, qtrue);
			if (token[0] != '}')
			{
				return qfalse;
			}
		}
	}
}

static qboolean MapList_Parse(char** p)
{
	const char* token = COM_ParseExt(p, qtrue);

	if (token[0] != '{')
	{
		return qfalse;
	}

	uiInfo.mapCount = 0;

	while (1)
	{
		token = COM_ParseExt(p, qtrue);

		if (Q_stricmp(token, "}") == 0)
		{
			return qtrue;
		}

		if (!token || token[0] == 0)
		{
			return qfalse;
		}

		if (token[0] == '{')
		{
			if (!String_Parse(p, &uiInfo.mapList[uiInfo.mapCount].mapName) || !String_Parse(
				p, &uiInfo.mapList[uiInfo.mapCount].mapLoadName)
				|| !Int_Parse(p, &uiInfo.mapList[uiInfo.mapCount].teamMembers))
			{
				return qfalse;
			}

			if (!String_Parse(p, &uiInfo.mapList[uiInfo.mapCount].opponentName))
			{
				return qfalse;
			}

			uiInfo.mapList[uiInfo.mapCount].typeBits = 0;

			while (1)
			{
				token = COM_ParseExt(p, qtrue);
				if (token[0] >= '0' && token[0] <= '9')
				{
					uiInfo.mapList[uiInfo.mapCount].typeBits |= (1 << (token[0] - 0x030));
				}
				else
				{
					break;
				}
			}
			uiInfo.mapList[uiInfo.mapCount].cinematic = -1;
			uiInfo.mapList[uiInfo.mapCount].levelShot = trap->R_RegisterShaderNoMip(
				va("levelshots/%s_small", uiInfo.mapList[uiInfo.mapCount].mapLoadName));

			if (uiInfo.mapCount < MAX_MAPS)
			{
				uiInfo.mapCount++;
			}
			else
			{
				Com_Printf("Too many maps, last one replaced!\n");
			}
		}
	}
}

static void UI_ParseGameInfo(const char* teamFile) {
	char* token = NULL;
	char* p = NULL;
	char* buff = NULL;
	//int mode = 0; TTimo: unused

	buff = GetMenuBuffer(teamFile);
	if (!buff) {
		return;
	}

	p = buff;

	COM_BeginParseSession("UI_ParseGameInfo");

	while (1) {
		token = COM_ParseExt((const char**)(&p), qtrue);
		if (!token || token[0] == 0 || token[0] == '}') {
			break;
		}

		if (Q_stricmp(token, "}") == 0) {
			break;
		}

		if (Q_stricmp(token, "gametypes") == 0) {
			if (GameType_Parse(&p, qfalse)) {
				continue;
			}
			else {
				break;
			}
		}

		if (Q_stricmp(token, "joingametypes") == 0) {
			if (GameType_Parse(&p, qtrue)) {
				continue;
			}
			else {
				break;
			}
		}

		if (Q_stricmp(token, "maps") == 0) {
			// start a new menu
			MapList_Parse(&p);
		}
	}
}

static void UI_Pause(qboolean b)
{
	if (b)
	{
		// pause the game and set the ui keycatcher
		UI_PauseNormalSpeed();
		trap->Cvar_Set("cl_paused", "1");
		trap->Key_SetCatcher(KEYCATCH_UI);
	}
	else
	{
		// unpause the game and clear the ui keycatcher
		trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
		trap->Key_ClearStates();
		trap->Cvar_Set("cl_paused", "0");
	}
}

static int UI_PlayCinematic(const char* name, float x, float y, float w, float h)
{
	return trap->CIN_PlayCinematic(name, x, y, w, h, CIN_loop | CIN_silent);
}

static void UI_StopCinematic(int handle)
{
	if (handle >= 0)
	{
		trap->CIN_StopCinematic(handle);
	}
	else
	{
		handle = abs(handle);
		if (handle == UI_MAPCINEMATIC)
		{
			if (uiInfo.mapList[ui_currentMap.integer].cinematic >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.mapList[ui_currentMap.integer].cinematic);
				uiInfo.mapList[ui_currentMap.integer].cinematic = -1;
			}
		}
		else if (handle == UI_NETMAPCINEMATIC)
		{
			if (uiInfo.serverStatus.currentServerCinematic >= 0)
			{
				trap->CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
				uiInfo.serverStatus.currentServerCinematic = -1;
			}
		}
		else if (handle == UI_CLANCINEMATIC)
		{
			const int i = UI_TeamIndexFromName(UI_Cvar_VariableString("ui_teamName"));
			if (i >= 0 && i < uiInfo.teamCount)
			{
				if (uiInfo.teamList[i].cinematic >= 0)
				{
					trap->CIN_StopCinematic(uiInfo.teamList[i].cinematic);
					uiInfo.teamList[i].cinematic = -1;
				}
			}
		}
	}
}

static void UI_DrawCinematic(int handle, float x, float y, float w, float h)
{
	trap->CIN_SetExtents(handle, x, y, w, h);
	trap->CIN_DrawCinematic(handle);
}

static void UI_RunCinematicFrame(int handle)
{
	trap->CIN_RunCinematic(handle);
}

/*
=================
UI_LoadForceConfig_List
=================
Looks in the directory for force config files (.fcf) and loads the name in
*/
void UI_LoadForceConfig_List(void)
{
	int numfiles = 0;
	char filelist[2048] = { 0 };
	int filelen = 0;
	qboolean lightSearch = qfalse;

	uiInfo.forceConfigCount = 0;
	Com_sprintf(uiInfo.forceConfigNames[uiInfo.forceConfigCount],
		sizeof uiInfo.forceConfigNames[uiInfo.forceConfigCount], "Custom");
	uiInfo.forceConfigCount++;
	//Always reserve index 0 as the "custom" config

nextSearch:
	if (lightSearch)
	{
		//search light side folder
		numfiles = trap->FS_GetFileList("Account/Rebels", "fcf", filelist, 2048);
		uiInfo.forceConfigLightIndexBegin = uiInfo.forceConfigCount - 1;
	}
	else
	{
		//search dark side folder
		numfiles = trap->FS_GetFileList("Account/Empire", "fcf", filelist, 2048);
		uiInfo.forceConfigDarkIndexBegin = uiInfo.forceConfigCount - 1;
	}

	char* fileptr = filelist;

	for (int j = 0; j < numfiles && uiInfo.forceConfigCount < MAX_FORCE_CONFIGS; j++, fileptr += filelen + 1)
	{
		char configname[128] = { 0 };
		filelen = strlen(fileptr);
		COM_StripExtension(fileptr, configname, sizeof configname);

		if (lightSearch)
		{
			uiInfo.forceConfigSide[uiInfo.forceConfigCount] = qtrue; //light side config
		}
		else
		{
			uiInfo.forceConfigSide[uiInfo.forceConfigCount] = qfalse; //dark side config
		}

		Com_sprintf(uiInfo.forceConfigNames[uiInfo.forceConfigCount],
			sizeof uiInfo.forceConfigNames[uiInfo.forceConfigCount], configname);
		uiInfo.forceConfigCount++;
	}

	if (!lightSearch)
	{
		lightSearch = qtrue;
		goto nextSearch;
	}
}

/*
=================
bIsImageFile
builds path and scans for valid image extentions
=================
*/
static qboolean bIsImageFile(const char* dirptr, const char* skinname)
{
	char fpath[MAX_QPATH] = { 0 };
	int f = 0;

	Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.jpg", dirptr, skinname);
	trap->FS_Open(fpath, &f, FS_READ);
	if (!f)
	{
		//not there, try png
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.png", dirptr, skinname);
		trap->FS_Open(fpath, &f, FS_READ);
	}
	if (!f)
	{
		//not there, try tga
		Com_sprintf(fpath, MAX_QPATH, "models/players/%s/icon_%s.tga", dirptr, skinname);
		trap->FS_Open(fpath, &f, FS_READ);
	}
	if (f)
	{
		trap->FS_Close(f);
		return qtrue;
	}

	return qfalse;
}

/*
=================
PlayerModel_BuildList
=================
*/static void UI_BuildQ3Model_List(void)
{
	static char dirlist[16384];
	static char filelist[16384];
	char skinname[64] = { 0 };
	int dirlen = 0;
	int filelen = 0;

	uiInfo.q3HeadCount = 0;

	// iterate directory of all player models
	const int numdirs = trap->FS_GetFileList("models/players", "/", dirlist, 16384);
	char* dirptr = dirlist;

	for (int i = 0; i < numdirs && uiInfo.q3HeadCount < MAX_Q3PLAYERMODELS; i++, dirptr += dirlen + 1)
	{
		dirlen = strlen(dirptr);

		if (dirlen && dirptr[dirlen - 1] == '/')
			dirptr[dirlen - 1] = '\0';

		if (strcmp(dirptr, ".") == 0 || strcmp(dirptr, "..") == 0)
			continue;

		if (dirptr[0] == '_')
		{// _humanoid, _humanoid_*: the shared skeletons / animation sets, not characters
			continue;
		}

		if (!MD_CharModelSupported(dirptr))
		{// not playable as a player (the server's rules, see MD_CharModelSupported)
			continue;
		}

		const int numfiles = trap->FS_GetFileList(va("models/players/%s", dirptr), "skin", filelist, 16384);
		char* fileptr = filelist;

		for (int j = 0; j < numfiles && uiInfo.q3HeadCount < MAX_Q3PLAYERMODELS; j++, fileptr += filelen + 1)
		{
			filelen = strlen(fileptr);

			COM_StripExtension(fileptr, skinname, sizeof skinname);

			const int skin_len = strlen(skinname);
			int k = 0;

			while (k < skin_len && skinname[k] && skinname[k] != '_')
			{
				k++;
			}

			if (skinname[k] == '_')
			{
				int p = 0;

				while (skinname[k])
				{
					skinname[p] = skinname[k];
					k++;
					p++;
				}
				skinname[p] = '\0';
			}

			const char* check = &skinname[1];

			if (bIsImageFile(dirptr, check))
			{
				qboolean icon_exists = qfalse;

				if (skinname[0] == '_')
				{
					skinname[0] = '/';
				}

				int s = 0;

				while (s < uiInfo.q3HeadCount)
				{
					if (!Q_stricmp(va("%s%s", dirptr, skinname), uiInfo.q3HeadNames[s]))
					{
						icon_exists = qtrue;
						break;
					}
					s++;
				}

				if (icon_exists)
				{
					continue;
				}

				Com_sprintf(
					uiInfo.q3HeadNames[uiInfo.q3HeadCount],
					sizeof uiInfo.q3HeadNames[uiInfo.q3HeadCount],
					va("%s%s", dirptr, skinname)
				);

				uiInfo.q3HeadIcons[uiInfo.q3HeadCount++] = 0;
			}

			if (uiInfo.q3HeadCount >= MAX_Q3PLAYERMODELS)
			{
				return;
			}
		}
	}
}

static void UI_SiegeInit(void)
{
	//Load the player class types
	BG_SiegeLoadClasses(g_UIClassDescriptions);

	if (!bgNumSiegeClasses)
	{
		//We didn't find any?!
		Com_Error(ERR_DROP, "Couldn't find any player classes for Siege");
	}

	//Now load the teams since we have class data.
	BG_SiegeLoadTeams();

	if (!bgNumSiegeTeams)
	{
		//React same as with classes.
		Com_Error(ERR_DROP, "Couldn't find any player teams for Siege");
	}
}

/*
=================
UI_ParseColorData
=================
*/static qboolean UI_ParseColorData(char* buf, playerSpeciesInfo_t* species, char* file)
{
	const char* p = buf;

	COM_BeginParseSession(file);
	species->ColorCount = 0;
	species->ColorMax = 16;

	// Initial allocation
	playerColor_t* tmp = (playerColor_t*)malloc(species->ColorMax * sizeof(playerColor_t));
	if (!tmp)
	{
		return qfalse;
	}
	species->Color = tmp;

	while (p)
	{
		const char* token = COM_ParseExt(&p, qtrue); // looking for the shader
		if (token[0] == 0)
		{
			return species->ColorCount;
		}

		// Grow array if needed
		if (species->ColorCount >= species->ColorMax)
		{
			species->ColorMax *= 2;

			playerColor_t* newPtr = (playerColor_t*)realloc(
				species->Color,
				species->ColorMax * sizeof(playerColor_t)
			);

			if (!newPtr)
			{
				// Keep old pointer valid, but parsing must stop
				return qfalse;
			}

			species->Color = newPtr;
		}

		memset(&species->Color[species->ColorCount], 0, sizeof(playerColor_t));

		Q_strncpyz(species->Color[species->ColorCount].shader, token, MAX_QPATH);

		token = COM_ParseExt(&p, qtrue); // looking for '{'
		if (token[0] != '{')
		{
			return qfalse;
		}

		token = COM_ParseExt(&p, qtrue); // action commands
		while (token[0] != '}')
		{
			if (token[0] == 0)
			{
				return qfalse; // EOF
			}

			Q_strcat(species->Color[species->ColorCount].actionText, ACTION_BUFFER_SIZE, token);
			Q_strcat(species->Color[species->ColorCount].actionText, ACTION_BUFFER_SIZE, " ");

			token = COM_ParseExt(&p, qtrue);
		}

		species->ColorCount++; // next color
	}

	return qtrue; // unreachable, but keeps compiler happy
}
#endif

static void UI_FreeSpecies(playerSpeciesInfo_t* species)
{
	free(species->SkinHead);
	free(species->SkinTorso);
	free(species->SkinLeg);
	free(species->Color);
	memset(species, 0, sizeof(playerSpeciesInfo_t));
}

#ifdef SP_GAME
static void UI_FreeAllSpecies()
{
#else
void UI_FreeAllSpecies(void)
{
#endif
	for (int i = 0; i < uiInfo.playerSpeciesCount; i++)
	{
		UI_FreeSpecies(&uiInfo.playerSpecies[i]);
	}
	free(uiInfo.playerSpecies);

	uiInfo.playerSpeciesCount = 0;
	uiInfo.playerSpecies = NULL;
}

#ifdef SP_GAME
// Every level load restarts the UI, which rebuilt the player model list from the files (about half
// a second with 600+ model folders, most of it failed PlayerChoice.txt lookups in every pk3). The list
// only depends on the files, so in-game restarts reuse the list built last time as long as the file
// system (FS_Generation) and the list of model folders are unchanged.
static playerSpeciesInfo_t* ui_speciesCache = nullptr;
static int ui_speciesCacheCount = 0;
static int ui_speciesCacheMax = 0;
static int ui_speciesCacheFsGeneration = -1;
static std::string ui_speciesCacheDirs;

template <typename T>
static bool UI_CopySpeciesArray(T * &dst, const T * src, const int count, const int max)
{
	dst = nullptr;
	if (src == nullptr || max <= 0)
	{
		return true;
	}
	dst = static_cast<T*>(malloc(static_cast<size_t>(max) * sizeof(T)));
	if (dst == nullptr)
	{
		return false;
	}
	if (count > 0)
	{
		memcpy(dst, src, static_cast<size_t>(count) * sizeof(T));
	}
	return true;
}

static bool UI_CopySpecies(playerSpeciesInfo_t * dst, const playerSpeciesInfo_t * src)
{
	*dst = *src;
	// All four copies must run, even after one fails: *dst = *src left dst holding src's pointers, and each copy
	// replaces one of them with its own buffer (or nullptr). Stopping early (&&) would leave src's pointers in dst
	// and UI_FreeSpecies(dst) below would free src's arrays. Written out so the analyser sees it is intended.
	bool ok = UI_CopySpeciesArray(dst->SkinHead, src->SkinHead, src->SkinHeadCount, src->SkinHeadMax);
	if (!UI_CopySpeciesArray(dst->SkinTorso, src->SkinTorso, src->SkinTorsoCount, src->SkinTorsoMax))
	{
		ok = false;
	}
	if (!UI_CopySpeciesArray(dst->SkinLeg, src->SkinLeg, src->SkinLegCount, src->SkinLegMax))
	{
		ok = false;
	}
	if (!UI_CopySpeciesArray(dst->Color, src->Color, src->ColorCount, src->ColorMax))
	{
		ok = false;
	}
	if (!ok)
	{
		UI_FreeSpecies(dst);
	}
	return ok;
}

static void UI_FreeSpeciesCache()
{
	for (int i = 0; i < ui_speciesCacheCount; i++)
	{
		UI_FreeSpecies(&ui_speciesCache[i]);
	}
	free(ui_speciesCache);
	ui_speciesCache = nullptr;
	ui_speciesCacheCount = 0;
	ui_speciesCacheFsGeneration = -1;
	ui_speciesCacheDirs.clear();
}

static void UI_StoreSpeciesCache(const std::string & dirs)
{
	UI_FreeSpeciesCache();
	if (uiInfo.playerSpeciesCount <= 0 || uiInfo.playerSpecies == nullptr)
	{
		return;
	}
	ui_speciesCache = static_cast<playerSpeciesInfo_t*>(calloc(static_cast<size_t>(uiInfo.playerSpeciesCount), sizeof(playerSpeciesInfo_t)));
	if (ui_speciesCache == nullptr)
	{
		return;
	}
	for (int i = 0; i < uiInfo.playerSpeciesCount; i++)
	{
		if (!UI_CopySpecies(&ui_speciesCache[i], &uiInfo.playerSpecies[i]))
		{
			ui_speciesCacheCount = i;
			UI_FreeSpeciesCache();
			return;
		}
	}
	ui_speciesCacheCount = uiInfo.playerSpeciesCount;
	ui_speciesCacheMax = uiInfo.playerSpeciesMax;
	ui_speciesCacheFsGeneration = FS_Generation();
	ui_speciesCacheDirs = dirs;
}

// uiInfo.playerSpecies must be the freshly allocated, still empty list
static bool UI_RestoreSpeciesCache(const std::string & dirs)
{
	if (ui_speciesCache == nullptr || ui_speciesCacheFsGeneration != FS_Generation() || ui_speciesCacheDirs != dirs)
	{
		return false;
	}
	auto* species = static_cast<playerSpeciesInfo_t*>(calloc(static_cast<size_t>(ui_speciesCacheMax), sizeof(playerSpeciesInfo_t)));
	if (species == nullptr)
	{
		return false;
	}
	for (int i = 0; i < ui_speciesCacheCount; i++)
	{
		if (!UI_CopySpecies(&species[i], &ui_speciesCache[i]))
		{
			for (int k = 0; k < i; k++)
			{
				UI_FreeSpecies(&species[k]);
			}
			free(species);
			return false;
		}
	}
	free(uiInfo.playerSpecies);
	uiInfo.playerSpecies = species;
	uiInfo.playerSpeciesMax = ui_speciesCacheMax;
	uiInfo.playerSpeciesCount = ui_speciesCacheCount;
	return true;
}

/*
=================
PlayerModel_BuildList
=================
*/
// Build the list of player species/models from models/players
static void UI_BuildPlayerModel_List(const qboolean inGameLoad)
{
	PROFILE_ZONE("Load: UI player model list");
	static constexpr size_t DIR_LIST_SIZE = 16384;

	// Allocate directory list on heap (avoid large stack usage)
	char* dirlist = static_cast<char*>(malloc(DIR_LIST_SIZE));
	if (dirlist == nullptr)
	{
		Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: Failed to allocate %zu bytes for player model directory list.\n",
			DIR_LIST_SIZE);
		return;
	}

	const int building = Cvar_VariableIntegerValue("com_buildscript");
#else
/*
=================
UI_BuildPlayerModel_List
=================
*/
/*
==========================
UI_BuildPlayerModel_List

Builds the list of available player species and their skins by scanning
models/players/* and parsing playerchoice_mp.txt plus .skin files.

- Uses a heap buffer for directory listing, with a safe stack fallback.
- Grows species and skin arrays with realloc in a safe pattern.
- Keeps original behaviour, only fixing real safety issues.
==========================
*/
static void UI_BuildPlayerModel_List(const qboolean inGameLoad)
{
	/* Preferred directory list size on the heap */
	static const size_t DIR_LIST_SIZE = 16384;

	char  stackDirList[8192] = { 0 }; /* Fallback buffer on the stack */
	char* dirlist = NULL;
	size_t dirListSize = DIR_LIST_SIZE;
	int   dirlen = 0;

	/* Try to allocate directory list on the heap */
	dirlist = (char*)malloc(DIR_LIST_SIZE);
	if (!dirlist)
	{
		/* Fallback to stack buffer if heap allocation fails */
		Com_Printf(S_COLOR_YELLOW
			"WARNING: Failed to allocate %u bytes of memory for player model "
			"directory list. Using stack allocated buffer of %u bytes instead.\n",
			(unsigned int)DIR_LIST_SIZE,
			(unsigned int)sizeof(stackDirList));

		dirlist = stackDirList;
		dirListSize = sizeof(stackDirList);
	}
#endif

	// Reset species info
	uiInfo.playerSpeciesCount = 0;
	uiInfo.playerSpeciesIndex = 0;
	uiInfo.playerSpeciesMax = 8;

	uiInfo.playerSpecies = (playerSpeciesInfo_t*)(
		malloc(uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t)));

#ifdef SP_GAME
	if (uiInfo.playerSpecies == nullptr)
	{
		free(dirlist);
		Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: Failed to allocate initial playerSpecies array.\n");
		return;
	}

	// Get list of player model directories
	int dirlen = 0;
	const int numdirs = ui.FS_GetFileList("models/players", "/", dirlist, static_cast<int>(DIR_LIST_SIZE));
	char* dirptr = dirlist;

	// the folder names identify the list together with FS_Generation (see UI_RestoreSpeciesCache)
	std::string dirSignature;
	for (int i = 0, pos = 0; i < numdirs && pos < static_cast<int>(DIR_LIST_SIZE); i++)
	{
		const int len = static_cast<int>(strlen(dirlist + pos));
		dirSignature.append(dirlist + pos, static_cast<size_t>(len) + 1);
		pos += len + 1;
	}
	if (inGameLoad && building == 0 && UI_RestoreSpeciesCache(dirSignature))
	{
		free(dirlist);
		return;
	}

	for (int i = 0; i < numdirs; i++, dirptr += dirlen + 1)
	{
		int f = 0;
		char fpath[MAX_QPATH];

		dirlen = static_cast<int>(strlen(dirptr));
		if (dirlen <= 0)
		{
			continue;
		}

		// Strip trailing slash
		if (dirptr[dirlen - 1] == '/')
		{
			dirptr[dirlen - 1] = '\0';
			dirlen--;
			if (dirlen <= 0)
			{
				continue;
			}
		}

		// Skip "." and ".."
#else
	if (!uiInfo.playerSpecies)
	{
		if (dirlist != stackDirList)
		{
			free(dirlist);
		}
		Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: malloc failed for playerSpecies");
		return;
	}

	/* Get list of subdirectories under models/players */
	const int numdirs = trap->FS_GetFileList("models/players", "/", dirlist, (int)dirListSize);
	char* dirptr = dirlist;

	for (int i = 0; i < numdirs; i++, dirptr += dirlen + 1)
	{
		int  f = 0;
		char fpath[MAX_QPATH] = { 0 };

		dirlen = strlen(dirptr);

		if (dirlen > 0)
		{
			/* Strip trailing slash if present */
			if (dirptr[dirlen - 1] == '/')
			{
				dirptr[dirlen - 1] = '\0';
				dirlen--;
			}
		}
		else
		{
			continue;
		}

		/* Skip "." and ".." */
#endif
		if (strcmp(dirptr, ".") == 0 || strcmp(dirptr, "..") == 0)
		{
			continue;
		}
#ifdef SP_GAME
		// Look for PlayerChoice.txt
		Com_sprintf(fpath, sizeof(fpath), "models/players/%s/PlayerChoice.txt", dirptr);
		const int filelenChoice = ui.FS_FOpenFile(fpath, &f, FS_READ);

		if (f == 0 || filelenChoice <= 0)
		{
			if (f != 0)
			{
				ui.FS_FCloseFile(f);
			}
			continue;
		}

		// Read PlayerChoice.txt into buffer
		std::vector<char> buffer(static_cast<size_t>(filelenChoice) + 1u);
		ui.FS_Read(buffer.data(), filelenChoice, f);
		ui.FS_FCloseFile(f);

		buffer[static_cast<size_t>(filelenChoice)] = '\0';
#else
		/* Build path to playerchoice_mp.txt */
		Com_sprintf(fpath, sizeof(fpath), "models/players/%s/playerchoice_mp.txt", dirptr);

		int filelen = trap->FS_Open(fpath, &f, FS_READ);

		if (f)
		{
			char filelist[2048] = { 0 };
			int  iSkinParts = 0;

			/* Read playerchoice_mp.txt into buffer */
			char* buffer = (char*)malloc(filelen + 1.0f);
			if (!buffer)
			{
				trap->FS_Close(f);
				if (dirlist != stackDirList)
				{
					free(dirlist);
				}
				Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: Could not allocate buffer to read %s", fpath);
				return;
			}

			trap->FS_Read(buffer, filelen, f);
			trap->FS_Close(f);

			buffer[filelen] = '\0';
#endif

			// Expand species array if needed
			if (uiInfo.playerSpeciesCount >= uiInfo.playerSpeciesMax)
			{
				uiInfo.playerSpeciesMax *= 2;

#ifdef SP_GAME
				void* newPtr = realloc(uiInfo.playerSpecies,
					uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t));

				if (newPtr == nullptr)
				{
					free(dirlist);
					Com_Printf(S_COLOR_RED "ERROR: UI_BuildPlayerModel_List: realloc failed for playerSpecies.\n");
					return;
				}

				uiInfo.playerSpecies = static_cast<playerSpeciesInfo_t*>(newPtr);
#else
				size_t newSize = uiInfo.playerSpeciesMax * sizeof(playerSpeciesInfo_t);
				playerSpeciesInfo_t* newPtr = (playerSpeciesInfo_t*)realloc(uiInfo.playerSpecies, newSize);

				if (!newPtr)
				{
					free(buffer);
					if (dirlist != stackDirList)
					{
						free(dirlist);
					}
					Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: realloc failed for playerSpecies");
					return;
				}

				uiInfo.playerSpecies = newPtr;
#endif
			}

			// Initialize new species entry
			playerSpeciesInfo_t* species = &uiInfo.playerSpecies[uiInfo.playerSpeciesCount];
			memset(species, 0, sizeof(playerSpeciesInfo_t));
			Q_strncpyz(species->Name, dirptr, MAX_QPATH);

#ifdef SP_GAME
			if (UI_ParseColorData(buffer.data(), *species) == qfalse)
			{
				ui.Printf("UI_BuildPlayerModel_List: Errors parsing '%s'\n", fpath);
#else
			if (!UI_ParseColorData(buffer, species, fpath))
			{
				Com_Printf(S_COLOR_RED "UI_BuildPlayerModel_List: Errors parsing '%s'\n", fpath);
#endif
			}

			// Initial skin array sizes
			species->SkinHeadMax = 8;
			species->SkinTorsoMax = 8;
			species->SkinLegMax = 8;

			species->SkinHead = (skinName_t*)(malloc(species->SkinHeadMax * sizeof(skinName_t)));
			species->SkinTorso = (skinName_t*)(malloc(species->SkinTorsoMax * sizeof(skinName_t)));
			species->SkinLeg = (skinName_t*)(malloc(species->SkinLegMax * sizeof(skinName_t)));

#ifdef SP_GAME
			if (species->SkinHead == nullptr || species->SkinTorso == nullptr || species->SkinLeg == nullptr)
			{
				UI_FreeSpecies(species);
				continue;
			}

			int iSkinParts = 0;

			// Scan .skin files for this model
			char filelist[2048];
			const int numfiles = ui.FS_GetFileList(
				va("models/players/%s", dirptr),
				".skin",
				filelist,
				sizeof(filelist));

			char* fileptr = filelist;

			for (int j = 0; j < numfiles; j++)
			{
				// Always compute filelen BEFORE advancing fileptr
				const int filelen = static_cast<int>(strlen(fileptr));
				if (filelen <= 0)
				{
					fileptr++;
					continue;
				}

				char skinname[64];
				COM_StripExtension(fileptr, skinname, sizeof(skinname));

				// Advance pointer safely to next entry
				fileptr += filelen + 1;

				if (building != 0)
				{
					ui.FS_FOpenFile(va("models/players/%s/%s", dirptr, skinname), &f, FS_READ);
					if (f != 0)
					{
						ui.FS_FCloseFile(f);
					}

					ui.FS_FOpenFile(va("models/players/%s/sounds.cfg", dirptr), &f, FS_READ);
					if (f != 0)
					{
						ui.FS_FCloseFile(f);
					}

					ui.FS_FOpenFile(va("models/players/%s/animevents.cfg", dirptr), &f, FS_READ);

					if (f != 0)
					{
						ui.FS_FCloseFile(f);
					}
				}

				if (IsImageFile(dirptr, skinname, (building != 0) ? qtrue : qfalse) == qfalse)
				{
					continue;
				}
#else
			if (!species->SkinHead || !species->SkinTorso || !species->SkinLeg)
			{
				free(buffer);
				UI_FreeSpecies(species);
				if (dirlist != stackDirList)
				{
					free(dirlist);
				}
				Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: malloc failed for skin arrays");
				return;
			}

			free(buffer);

			/* Enumerate .skin files for this model */
			const int numfiles = trap->FS_GetFileList(va("models/players/%s", dirptr),
				".skin", filelist, sizeof(filelist));
			char* fileptr = filelist;

			for (int j = 0; j < numfiles; j++, fileptr += filelen + 1)
			{
				char skinname[64] = { 0 };

				/* Optional copyfiles behaviour */
				if (trap->Cvar_VariableValue("fs_copyfiles") > 0.0f)
				{
					trap->FS_Open(va("models/players/%s/%s", dirptr, fileptr), &f, FS_READ);
					if (f)
					{
						trap->FS_Close(f);
					}
				}

				filelen = (int)strlen(fileptr);
				COM_StripExtension(fileptr, skinname, sizeof(skinname));

				if (bIsImageFile(dirptr, skinname))
				{
#endif

					// -----------------------------
					// HEAD SKINS
					// -----------------------------
					if (Q_stricmpn(skinname, "head_", 5) == 0)
					{
						if (species->SkinHeadCount >= species->SkinHeadMax)
						{
							species->SkinHeadMax *= 2;

#ifdef SP_GAME
							void* newPtr = realloc(species->SkinHead,
								species->SkinHeadMax * sizeof(skinName_t));

							if (newPtr == nullptr)
							{
								UI_FreeSpecies(species);
								species->SkinHead = nullptr;
								species->SkinTorso = nullptr;
								species->SkinLeg = nullptr;
								break;
							}

							species->SkinHead = static_cast<skinName_t*>(newPtr);
						}

						Q_strncpyz(species->SkinHead[species->SkinHeadCount].name, skinname, SKIN_LENGTH);
						species->SkinHeadCount++;
#else
							size_t newSize = species->SkinHeadMax * sizeof(skinName_t);
							skinName_t* newPtr = (skinName_t*)realloc(species->SkinHead, newSize);

							if (!newPtr)
							{
								UI_FreeSpecies(species);
								if (dirlist != stackDirList)
								{
									free(dirlist);
								}
								Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: realloc failed for SkinHead");
								return;
							}

							species->SkinHead = newPtr;
					}

						Q_strncpyz(species->SkinHead[species->SkinHeadCount++].name,
							skinname, SKIN_LENGTH);
#endif
						iSkinParts |= (1 << 0);
					}
					// -----------------------------
					// TORSO SKINS
					// -----------------------------
					else if (Q_stricmpn(skinname, "torso_", 6) == 0)
					{
						if (species->SkinTorsoCount >= species->SkinTorsoMax)
						{
							species->SkinTorsoMax *= 2;

#ifdef SP_GAME
							void* newPtr = realloc(species->SkinTorso,
								species->SkinTorsoMax * sizeof(skinName_t));

							if (newPtr == nullptr)
							{
								UI_FreeSpecies(species);
								species->SkinHead = nullptr;
								species->SkinTorso = nullptr;
								species->SkinLeg = nullptr;
								break;
							}

							species->SkinTorso = static_cast<skinName_t*>(newPtr);
						}

						Q_strncpyz(species->SkinTorso[species->SkinTorsoCount].name, skinname, SKIN_LENGTH);
						species->SkinTorsoCount++;
#else
							size_t newSize = species->SkinTorsoMax * sizeof(skinName_t);
							skinName_t* newPtr = (skinName_t*)realloc(species->SkinTorso, newSize);

							if (!newPtr)
							{
								UI_FreeSpecies(species);
								if (dirlist != stackDirList)
								{
									free(dirlist);
								}
								Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: realloc failed for SkinTorso");
								return;
							}

							species->SkinTorso = newPtr;
					}

						Q_strncpyz(species->SkinTorso[species->SkinTorsoCount++].name,
							skinname, SKIN_LENGTH);
#endif
						iSkinParts |= (1 << 1);
					}
					// -----------------------------
					// LEG SKINS
					// -----------------------------
					else if (Q_stricmpn(skinname, "lower_", 6) == 0)
					{
						if (species->SkinLegCount >= species->SkinLegMax)
						{
							species->SkinLegMax *= 2;

#ifdef SP_GAME
							void* newPtr = realloc(species->SkinLeg,
								species->SkinLegMax * sizeof(skinName_t));

							if (newPtr == nullptr)
							{
								UI_FreeSpecies(species);
								species->SkinHead = nullptr;
								species->SkinTorso = nullptr;
								species->SkinLeg = nullptr;
								break;
							}

							species->SkinLeg = static_cast<skinName_t*>(newPtr);
						}

						Q_strncpyz(species->SkinLeg[species->SkinLegCount].name, skinname, SKIN_LENGTH);
						species->SkinLegCount++;
						iSkinParts |= (1 << 2);
					}
			}

				// Must have head + torso + legs (bits 0,1,2 set → 7)
				if (iSkinParts != 7)
				{
					UI_FreeSpecies(species);
					continue;
				}

				uiInfo.playerSpeciesCount++;

				// Optional precache (skip for rend2)
				if (ui_com_rend2.integer == 0)
				{
					if (inGameLoad == qfalse && ui_PrecacheModels.integer != 0)
					{
						CGhoul2Info_v ghoul2;
						Com_sprintf(fpath, sizeof(fpath), "models/players/%s/model.glm", dirptr);

						const int g2Model = DC->g2_InitGhoul2Model(ghoul2, fpath, 0, 0, 0, 0, 0);
						if (g2Model >= 0)
						{
							DC->g2_RemoveGhoul2Model(ghoul2, 0);
						}
					}
				}
	}

			if (building == 0)
			{
				UI_StoreSpeciesCache(dirSignature);
			}
			free(dirlist);
}

		/*
		================
		UI_Shutdown
		=================
		*/
		void UI_Shutdown()
		{
			UI_FreeAllSpecies();
		}

		/*
		=================
		UI_Init
		=================
		*/
		void _UI_Init(const qboolean inGameLoad)
		{
			PROFILE_ZONE("Load: UI init");
			// Get the list of possible languages
			uiInfo.languageCount = SE_GetNumLanguages(); // this does a dir scan, so use carefully

			uiInfo.inGameLoad = inGameLoad;

			UI_RegisterCvars();
			// (no UI_EnforceUpdateSettings here: the main menu hasn't set md_update yet, so an Update 9 install
			//  would still read the default 8. It starts in UI_MainMenu, after the menu's "uiScript mdUpdate".)

			UI_InitMemory();

			// cache redundant calulations
			trap_GetGlconfig(&uiInfo.uiDC.glconfig);
#else
							size_t newSize = species->SkinLegMax * sizeof(skinName_t);
							skinName_t* newPtr = (skinName_t*)realloc(species->SkinLeg, newSize);

							if (!newPtr)
							{
								UI_FreeSpecies(species);
								if (dirlist != stackDirList)
								{
									free(dirlist);
								}
								Com_Error(ERR_FATAL, "UI_BuildPlayerModel_List: realloc failed for SkinLeg");
								return;
							}

							species->SkinLeg = newPtr;
		}

						Q_strncpyz(species->SkinLeg[species->SkinLegCount++].name,
							skinname, SKIN_LENGTH);
						iSkinParts |= (1 << 2);
	}
	}
}

			/* Require head, torso, and leg skins (bits 0,1,2 set) */
			if (iSkinParts < 7)
			{
				UI_FreeSpecies(species);
				continue;
			}

			uiInfo.playerSpeciesCount++;

			/* Optional precache of Ghoul2 models (vanilla renderer only) */
			if (com_rend2.integer == 0)
			{
				if (!inGameLoad && ui_PrecacheModels.integer)
				{
					void* ghoul2 = NULL;
					Com_sprintf(fpath, sizeof(fpath), "models/players/%s/model.glm", dirptr);
					const int g2Model = trap->G2API_InitGhoul2Model(&ghoul2, fpath, 0, 0, 0, 0, 0);
					if (g2Model >= 0)
					{
						trap->G2API_CleanGhoul2Models(&ghoul2);
					}
				}
			}
}
}

	/* Free heap directory list if used */
	if (dirlist != stackDirList)
	{
		free(dirlist);
	}
}

static void UI_Shutdown(void)
{
	trap->LAN_SaveCachedServers();
	UI_CleanupGhoul2();
	UI_FreeAllSpecies();
}

static qhandle_t UI_RegisterShaderNoMip(const char* name)
{
	if (*name == '*')
	{
		char buf[MAX_CVAR_VALUE_STRING] = { 0 };

		trap->Cvar_VariableStringBuffer(name + 1, buf, sizeof buf);

		if (buf[0])
			return trap->R_RegisterShaderNoMip(buf);
	}

	return trap->R_RegisterShaderNoMip(name);
}

/*
Missions, "Show Cutscenes" (g_missionCutscenes; 2026-12-21): until now a solo game showed its cutscenes whatever the setting
said, and its default was 0 - so every profile holds an archived 0 nobody chose. Now that the setting counts, that 0 is
taken out once: the solo player goes on seeing the cutscenes until he switches them off himself.
*/
static void UI_MissionCutscenesDefault(void)
{
	if (!trap->Cvar_VariableValue("ui_missionCutscenesDefault"))
	{
		trap->Cvar_Set("g_missionCutscenes", "1");
		trap->Cvar_Set("ui_missionCutscenesDefault", "1");
	}
}

/*
The NPCs' difficulty (g_npcspskill) starts on the hardest now, 3, as everything about difficulty (2026-12-28). It was hard,
and every old profile holds that archived 2 (or the 1 that this function put there until now): taken out once. Any other
value was chosen, and stays.
*/
static void UI_NPCSkillDefault(void)
{
	const int seen = (int)trap->Cvar_VariableValue("ui_npcSkillDefault");

	if (seen < 2)
	{
		if ((int)trap->Cvar_VariableValue("g_npcspskill") == (seen ? 1 : 2))
		{
			trap->Cvar_Set("g_npcspskill", "3");
		}
		trap->Cvar_Set("ui_npcSkillDefault", "2");
	}
}
static int Text_Height(const char* text, float scale, int i_menu_font);
static void _UI_DrawRect(float x, float y, float width, float height, float size, const float* color);
static void _UI_DrawSides(float x, float y, float w, float h, float size);
static void _UI_DrawTopBottom(float x, float y, float w, float h, float size);
static void AssetCache(void);
void UI_LoadMenus(const char* menuFile, const qboolean reset);

/*
=================
UI_Init
=================
*/
static void UI_Init(qboolean inGameLoad)
{
	// Get the list of possible languages
	uiInfo.languageCount = trap->SE_GetNumLanguages(); // this does a dir scan, so use carefully

	uiInfo.inGameLoad = inGameLoad;
	uiInfo.skillIndex = (int)numSkillLevels - 1; // (the Add Bot menu starts on the hardest, as every difficulty setting)

	//initialize all these cvars to "0"
	UI_SiegeSetCvarsForClass(NULL);

	UI_SiegeInit();

	UI_UpdateForcePowers();

	UI_RegisterCvars();
	UI_MissionCutscenesDefault();
	UI_NPCSkillDefault();
	UI_InitMemory();

	// cache redundant calulations
	trap->GetGlconfig(&uiInfo.uiDC.glconfig);
#endif

	// for 640x480 virtualized screen
	uiInfo.uiDC.yscale = uiInfo.uiDC.glconfig.vidHeight * (1.0 / 480.0);
	uiInfo.uiDC.xscale = uiInfo.uiDC.glconfig.vidWidth * (1.0 / 640.0);
	if (uiInfo.uiDC.glconfig.vidWidth * 480 > uiInfo.uiDC.glconfig.vidHeight * 640)
	{
		// wide screen
		uiInfo.uiDC.bias = 0.5 * (uiInfo.uiDC.glconfig.vidWidth - uiInfo.uiDC.glconfig.vidHeight * (640.0 / 480.0));
	}
	else
	{
		// no wide screen
		uiInfo.uiDC.bias = 0;
	}

#ifdef SP_GAME
	Init_Display(&uiInfo.uiDC);

	uiInfo.uiDC.drawText = &Text_Paint;
	uiInfo.uiDC.drawHandlePic = &UI_DrawHandlePic;
#else
	uiInfo.uiDC.registerShaderNoMip = UI_RegisterShaderNoMip;
	uiInfo.uiDC.setColor = &UI_SetColor;
	uiInfo.uiDC.drawHandlePic = &UI_DrawHandlePic;
	uiInfo.uiDC.drawStretchPic = trap->R_DrawStretchPic;
	uiInfo.uiDC.drawText = &Text_Paint;
	uiInfo.uiDC.textWidth = &Text_Width;
	uiInfo.uiDC.textHeight = &Text_Height;
	uiInfo.uiDC.registerModel = trap->R_RegisterModel;
	uiInfo.uiDC.modelBounds = trap->R_ModelBounds;
	uiInfo.uiDC.fillRect = &UI_FillRect;
#endif
	uiInfo.uiDC.drawRect = &_UI_DrawRect;
	uiInfo.uiDC.drawSides = &_UI_DrawSides;
#ifdef SP_GAME
	uiInfo.uiDC.drawTextWithCursor = &Text_PaintWithCursor;
	uiInfo.uiDC.executeText = &Cbuf_ExecuteText;
	uiInfo.uiDC.drawTopBottom = &_UI_DrawTopBottom;
	uiInfo.uiDC.feederCount = &UI_FeederCount;
	uiInfo.uiDC.feederSelection = &UI_FeederSelection;
	uiInfo.uiDC.fillRect = &UI_FillRect;
	uiInfo.uiDC.getBindingBuf = &Key_GetBindingBuf;
	uiInfo.uiDC.getCVarString = Cvar_VariableStringBuffer;
	uiInfo.uiDC.getCVarValue = trap_Cvar_VariableValue;
	uiInfo.uiDC.getOverstrikeMode = &trap_Key_GetOverstrikeMode;
	uiInfo.uiDC.getValue = &UI_GetValue;
	uiInfo.uiDC.keynumToStringBuf = &Key_KeynumToStringBuf;
	uiInfo.uiDC.modelBounds = &trap_R_ModelBounds;
	uiInfo.uiDC.ownerDrawVisible = &UI_OwnerDrawVisible;
	uiInfo.uiDC.ownerDrawWidth = &UI_OwnerDrawWidth;
	uiInfo.uiDC.ownerDrawItem = &UI_OwnerDraw;
	uiInfo.uiDC.Print = &Com_Printf;
	uiInfo.uiDC.registerSound = &trap_S_RegisterSound;
	uiInfo.uiDC.registerModel = ui.R_RegisterModel;
	uiInfo.uiDC.clearScene = &trap_R_ClearScene;
	uiInfo.uiDC.addRefEntityToScene = &trap_R_AddRefEntityToScene;
	uiInfo.uiDC.renderScene = &trap_R_RenderScene;
#else
	uiInfo.uiDC.drawTopBottom = &_UI_DrawTopBottom;
	uiInfo.uiDC.clearScene = trap->R_ClearScene;
	uiInfo.uiDC.drawSides = &_UI_DrawSides;
	uiInfo.uiDC.addRefEntityToScene = trap->R_AddRefEntityToScene;
	uiInfo.uiDC.renderScene = trap->R_RenderScene;
	uiInfo.uiDC.RegisterFont = trap->R_RegisterFont;
	uiInfo.uiDC.Font_StrLenPixels = trap->R_Font_StrLenPixels;
	uiInfo.uiDC.Font_StrLenChars = trap->R_Font_StrLenChars;
	uiInfo.uiDC.Font_HeightPixels = trap->R_Font_HeightPixels;
	uiInfo.uiDC.Font_DrawString = trap->R_Font_DrawString;
	uiInfo.uiDC.Language_IsAsian = trap->R_Language_IsAsian;
	uiInfo.uiDC.Language_UsesSpaces = trap->R_Language_UsesSpaces;
	uiInfo.uiDC.AnyLanguage_ReadCharFromString = trap->R_AnyLanguage_ReadCharFromString;
	uiInfo.uiDC.ownerDrawItem = &UI_OwnerDraw;
	uiInfo.uiDC.getValue = &UI_GetValue;
	uiInfo.uiDC.ownerDrawVisible = &UI_OwnerDrawVisible;
#endif
	uiInfo.uiDC.runScript = &UI_RunMenuScript;
	uiInfo.uiDC.deferScript = &UI_DeferMenuScript;
#ifdef SP_GAME
	uiInfo.uiDC.setBinding = &trap_Key_SetBinding;
	uiInfo.uiDC.setColor = &UI_SetColor;
	uiInfo.uiDC.setCVar = Cvar_Set;
	uiInfo.uiDC.setOverstrikeMode = &trap_Key_SetOverstrikeMode;
	uiInfo.uiDC.startLocalSound = &trap_S_StartLocalSound;
	uiInfo.uiDC.stopCinematic = &UI_StopCinematic;
	uiInfo.uiDC.textHeight = &Text_Height;
	uiInfo.uiDC.textWidth = &Text_Width;
#else
	uiInfo.uiDC.getTeamColor = &UI_GetTeamColor;
	uiInfo.uiDC.setCVar = trap->Cvar_Set;
	uiInfo.uiDC.getCVarString = trap->Cvar_VariableStringBuffer;
	uiInfo.uiDC.getCVarValue = trap->Cvar_VariableValue;
	uiInfo.uiDC.drawTextWithCursor = &Text_PaintWithCursor;
	uiInfo.uiDC.setOverstrikeMode = trap->Key_SetOverstrikeMode;
	uiInfo.uiDC.getOverstrikeMode = trap->Key_GetOverstrikeMode;
	uiInfo.uiDC.startLocalSound = trap->S_StartLocalSound;
	uiInfo.uiDC.ownerDrawHandleKey = &UI_OwnerDrawHandleKey;
	uiInfo.uiDC.feederCount = &UI_FeederCount;
#endif
	uiInfo.uiDC.feederItemImage = &UI_FeederItemImage;
	uiInfo.uiDC.feederItemText = &UI_FeederItemText;
#ifdef SP_GAME
	uiInfo.uiDC.ownerDrawHandleKey = &UI_OwnerDrawHandleKey;

	uiInfo.uiDC.registerSkin = re.RegisterSkin;
	uiInfo.uiDC.registerShaderNoMip = ui.R_RegisterShaderNoMip; // the keywords asset_shader and font called an empty pointer
	uiInfo.uiDC.registerFont = ui.R_RegisterFont;

	uiInfo.uiDC.g2_SetSkin = re.G2API_SetSkin;
	uiInfo.uiDC.g2_SetBoneAnim = re.G2API_SetBoneAnim;
	uiInfo.uiDC.g2_RemoveGhoul2Model = re.G2API_RemoveGhoul2Model;
	uiInfo.uiDC.g2_InitGhoul2Model = re.G2API_InitGhoul2Model;
	uiInfo.uiDC.g2_CleanGhoul2Models = re.G2API_CleanGhoul2Models;
	uiInfo.uiDC.g2_AddBolt = re.G2API_AddBolt;
	uiInfo.uiDC.g2_GetBoltMatrix = re.G2API_GetBoltMatrix;
	uiInfo.uiDC.g2_GiveMeVectorFromMatrix = re.G2API_GiveMeVectorFromMatrix;

	uiInfo.uiDC.g2hilev_SetAnim = UI_G2SetAnim;

	UI_BuildPlayerModel_List(inGameLoad);

	String_Init();

	const char* menuSet = UI_Cvar_VariableString("ui_menuFiles");

	if (menuSet == nullptr || menuSet[0] == '\0')
	{
		menuSet = "ui/menus.txt";
	}

	if (inGameLoad)
	{
		UI_LoadMenus("ui/ingame.txt", qtrue);
	}
	else
	{
		UI_LoadMenus(menuSet, qtrue);
	}

	Menus_CloseAll();

	uiInfo.uiDC.whiteShader = ui.R_RegisterShaderNoMip("white");

	AssetCache();

	uis.debugMode = qfalse;

	// sets defaults for ui temp cvars
	uiInfo.effectsColor = static_cast<int>(trap_Cvar_VariableValue("color")) - 1;
	if (uiInfo.effectsColor < 0)
	{
		uiInfo.effectsColor = 0;
	}
	uiInfo.effectsColor = gamecodetoui[uiInfo.effectsColor];
	uiInfo.currentCrosshair = static_cast<int>(trap_Cvar_VariableValue("cg_drawCrosshair"));
	Cvar_Set("ui_mousePitch", trap_Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");

	Cvar_Set("cg_endcredits", "0"); // Reset value
	Cvar_Set("ui_missionfailed", "0"); // reset

	uiInfo.forcePowerUpdated = FP_UPDATED_NONE;
	uiInfo.selectedWeapon1 = NOWEAPON;
	uiInfo.selectedWeapon2 = NOWEAPON;
	uiInfo.selectedThrowWeapon = NOWEAPON;
	uiInfo.selectedPistolWeapon = NOWEAPON;

	uiInfo.uiDC.Assets.nullSound = trap_S_RegisterSound("sound/null", qfalse);

	//FIXME hack to prevent error in jk2 by disabling
	trap_S_RegisterSound("sound/interface/weapon_deselect", qfalse);

#ifdef NEW_FEEDER
	memset(mdHeadIcons, 0, sizeof(mdHeadIcons));
	MD_BG_GenerateEraIndexes();
	mdBorder = ui.R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_border.tga");
	mdBorderSel = ui.R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_border_gold.tga");
	mdBackground = ui.R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_background.tga");
#endif
#ifdef NEW_FEEDER_V6
	firstTimeLoad = false;
#endif
#ifdef NEW_FEEDER_V9
	uiEra = 0;
	uiModelIndex = 0;
	uiVariantIndex = 0;
#endif
		}

/*
=================
UI_RegisterCvars
=================
*/
static void UI_RegisterCvars()
{
	size_t i = 0;
	const cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		Cvar_Register(cv->vmCvar, cv->cvarName, cv->defaultString, cv->cvarFlags);
		if (cv->update)
			cv->update();
	}
}

/*
=================
UI_ParseMenu
=================
*/
void UI_ParseMenu(const char* menuFile) // not static: the Pazaak board loads its menu on demand (ui_pazaak.cpp)
{
	char* buffer = nullptr, * holdBuffer = nullptr;

	const int len = PC_StartParseSession(menuFile, &buffer);

	holdBuffer = buffer;

	if (len <= 0)
	{
		Com_Printf("UI_ParseMenu: Unable to load menu %s\n", menuFile);
		return;
	}

	while (true)
	{
		char* token2 = PC_ParseExt();

		if (!*token2)
		{
			break;
		}
		if (*token2 == '{')
		{
			continue;
		}
		if (*token2 == '}')
		{
			break;
		}
		if (Q_stricmp(token2, "assetGlobalDef") == 0)
		{
			if (Asset_Parse(&holdBuffer))
			{
				continue;
			}
			break;
		}
		if (Q_stricmp(token2, "menudef") == 0)
		{
			// start a new menu
			Menu_New(holdBuffer);
			continue;
		}

		PC_ParseWarning(va("Invalid keyword '%s'", token2));
	}

	PC_EndParseSession(buffer);
}

/*
=================
Load_Menu
	Load current menu file
=================
*/
static qboolean Load_Menu(const char** holdBuffer)
{
	const char* token2 = COM_ParseExt(holdBuffer, qtrue);

	if (!token2[0])
	{
		return qfalse;
	}

	if (*token2 != '{')
	{
		return qfalse;
	}

	while (true)
	{
		token2 = COM_ParseExt(holdBuffer, qtrue);

		if (!token2 || token2 == nullptr)
		{
			return qfalse;
		}

		if (*token2 == '}')
		{
			return qtrue;
		}

		UI_ParseMenu(token2);
	}
}

/*
=================
UI_LoadMenus
	Load all menus based on the files listed in the data file in menuFile (default "ui/menus.txt")
=================
*/
void UI_LoadMenus(const char* menuFile, const qboolean reset)
{
	PROFILE_ZONE("Load: UI menus");
	PROFILE_TEXT(menuFile);
	char* buffer = nullptr;
	const char* holdBuffer = nullptr;

	const int start = Sys_Milliseconds();

	int len = ui.FS_ReadFile(menuFile, reinterpret_cast<void**>(&buffer));

	if (len < 1)
	{
		Com_Printf(va(S_COLOR_YELLOW "menu file not found: %s, using default\n", menuFile));
		len = ui.FS_ReadFile("ui/menus.txt", reinterpret_cast<void**>(&buffer));

		if (len < 1)
		{
			Com_Error(ERR_FATAL, "%s",
				va("default menu file not found: ui/menus.txt, unable to continue!\n", menuFile));
		}
	}

	if (reset)
	{
		Menu_Reset();
	}

	holdBuffer = buffer;
	COM_BeginParseSession();
	while (true)
	{
		const char* token2 = COM_ParseExt(&holdBuffer, qtrue);
		if (!*token2)
		{
			break;
		}

		if (*token2 == 0 || *token2 == '}') // End of the menus file
		{
			break;
		}

		if (*token2 == '{')
		{
			continue;
		}
		if (Q_stricmp(token2, "loadmenu") == 0)
		{
			if (Load_Menu(&holdBuffer))
			{
				continue;
			}
			break;
		}
		Com_Printf("Unknown keyword '%s' in menus file %s\n", token2, menuFile);
	}
	COM_EndParseSession();

	Com_Printf("UI menu load time = %d milli seconds\n", Sys_Milliseconds() - start);
#else
	uiInfo.uiDC.feederSelection = &UI_FeederSelection;
	uiInfo.uiDC.setBinding = trap->Key_SetBinding;
	uiInfo.uiDC.getBindingBuf = trap->Key_GetBindingBuf;
	uiInfo.uiDC.keynumToStringBuf = trap->Key_KeynumToStringBuf;
	uiInfo.uiDC.executeText = trap->Cmd_ExecuteText;
	uiInfo.uiDC.Error = Com_Error;
	uiInfo.uiDC.Print = Com_Printf;
	uiInfo.uiDC.Pause = &UI_Pause;
	uiInfo.uiDC.ownerDrawWidth = &UI_OwnerDrawWidth;
	uiInfo.uiDC.registerSound = trap->S_RegisterSound;
	uiInfo.uiDC.startBackgroundTrack = trap->S_StartBackgroundTrack;
	uiInfo.uiDC.stopBackgroundTrack = trap->S_StopBackgroundTrack;
	uiInfo.uiDC.playCinematic = &UI_PlayCinematic;
	uiInfo.uiDC.stopCinematic = &UI_StopCinematic;
	uiInfo.uiDC.drawCinematic = &UI_DrawCinematic;
	uiInfo.uiDC.runCinematicFrame = &UI_RunCinematicFrame;
	uiInfo.uiDC.ext.Font_StrLenPixels = trap->ext.R_Font_StrLenPixels;

	Init_Display(&uiInfo.uiDC);

	UI_BuildPlayerModel_List(inGameLoad);

	String_Init();

	uiInfo.uiDC.cursor = trap->R_RegisterShaderNoMip("menu/art/3_cursor2");
	uiInfo.uiDC.whiteShader = trap->R_RegisterShaderNoMip("white");

	AssetCache();

	uiInfo.teamCount = 0;
	uiInfo.characterCount = 0;
	uiInfo.aliasCount = 0;

	UI_ParseGameInfo("ui/MD_MP/gameinfo.txt");

	const char* menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/MovieDuels-MP-Menus.txt";
	}

	if (inGameLoad)
	{
		UI_LoadMenus("ui/MovieDuels-MP-Ingame.txt", qtrue);
	}
	else if (!ui_bypassMainMenuLoad.integer)
	{
		UI_LoadMenus(menuSet, qtrue);
	}

	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("name"), sizeof buf);
		trap->Cvar_Register(NULL, "ui_Name", buf, CVAR_INTERNAL);
		trap->Cvar_Register(NULL, "ui_adminpass", UI_Cvar_VariableString("g_adminpassword"), CVAR_INTERNAL);
	}

	Menus_CloseAll();

	trap->LAN_LoadCachedServers();

	UI_BuildQ3Model_List();
	UI_LoadBots();

	UI_LoadForceConfig_List();

	UI_InitForceShaders();

	// sets defaults for ui temp cvars
	uiInfo.currentCrosshair = (int)trap->Cvar_VariableValue("cg_drawCrosshair");
	trap->Cvar_Set("ui_mousePitch", trap->Cvar_VariableValue("m_pitch") >= 0 ? "0" : "1");
	trap->Cvar_Set("ui_mousePitchVeh", trap->Cvar_VariableValue("m_pitchVeh") >= 0 ? "0" : "1");

	uiInfo.serverStatus.currentServerCinematic = -1;
	uiInfo.previewMovie = -1;

	trap->Cvar_Register(NULL, "debug_protocol", "", 0);

	trap->Cvar_Set("ui_actualNetGameType", va("%d", ui_netGametype.integer));
	trap->Cvar_Update(&ui_actualNetGametype);

	uiInfo.holocronCount = 10;
	uiInfo.holocronNames[0] = "Push";
	uiInfo.holocronNames[1] = "Pull";
	uiInfo.holocronNames[2] = "Speed";
	uiInfo.holocronNames[3] = "Grip";
	uiInfo.holocronNames[4] = "Lightning";
	uiInfo.holocronNames[5] = "Rage";
	uiInfo.holocronNames[6] = "Protect";
	uiInfo.holocronNames[7] = "Absorb";
	uiInfo.holocronNames[8] = "Heal";
	uiInfo.holocronNames[9] = "Sight";
}
static qboolean Asset_Parse(int handle);

void UI_ParseMenu(const char* menuFile)
{
	pc_token_t token = { 0 };

	const int len = trap->PC_LoadSource(menuFile);
	if (!len)
	{
		return;
	}

	while (1)
	{
		memset(&token, 0, sizeof(pc_token_t));
		if (!trap->PC_ReadToken(len, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token.string, "assetGlobalDef") == 0)
		{
			if (Asset_Parse(len))
			{
				continue;
			}
			break;
		}

		if (Q_stricmp(token.string, "menudef") == 0)
		{
			// start a new menu
			Menu_New(len);
		}
	}
	trap->PC_FreeSource(len);
}

static qboolean Load_Menu(int handle)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (token.string[0] != '{')
	{
		return qfalse;
	}

	while (1)
	{
		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;

		if (token.string[0] == 0)
		{
			return qfalse;
		}

		if (token.string[0] == '}')
		{
			return qtrue;
		}

		UI_ParseMenu(token.string);
	}
}

void UI_LoadMenus(const char* menuFile, const qboolean reset)
{
	pc_token_t token = { 0 };

	const int start = trap->Milliseconds();

	trap->PC_LoadGlobalDefines("ui/MD_MP/menudef.h");

	int len = trap->PC_LoadSource(menuFile);
	if (!len)
	{
		Com_Printf(S_COLOR_YELLOW "menu file not found: %s, using default\n", menuFile);
		len = trap->PC_LoadSource("ui/MovieDuels-MP-Menus.txt");
		if (!len)
		{
			trap->Error(ERR_DROP, S_COLOR_RED "default menu file not found: ui/MovieDuels-MP-Menus.txt, unable to continue!\n");
		}
	}

	if (reset)
	{
		Menu_Reset();
	}

	while (1)
	{
		if (!trap->PC_ReadToken(len, &token))
			break;
		if (token.string[0] == 0 || token.string[0] == '}')
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (Q_stricmp(token.string, "loadmenu") == 0)
		{
			if (Load_Menu(len))
			{
				continue;
			}
			break;
		}
	}

	Com_Printf("UI menu load time = %d milli seconds\n", trap->Milliseconds() - start);
#endif

	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("--------------------- Client Initialization ---------------------\n");
	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("---- Genuine MovieDuels SerenityJediEngine (Solaris Edition) ----\n");
#ifdef SP_GAME
	Com_Printf("----------------------- MovieDuels-SJE-SP -----------------------\n");
#else
	Com_Printf("----------------------- MovieDuels-SJE-MP -----------------------\n");
#endif
	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("-------------------------- Update 9.0 ---------------------------\n");
	Com_Printf("--------------------- Build Date 31/12/2026 ---------------------\n");// build date
	Com_Printf("--------------------------- Build 18 ----------------------------\n");
	Com_Printf("-----------------------------------------------------------------\n");
	Com_Printf("-------------------------- Lightsaber ---------------------------\n");
	Com_Printf("---------- An elegant weapon for a more civilized age -----------\n");
	Com_Printf("-----------------------------------------------------------------\n");

#ifdef SP_GAME
	ui.FS_FreeFile(buffer); //let go of the buffer
}

/*
=================
UI_Load
=================
*/
void UI_Load()
{
	const char* menuSet = nullptr;
	char lastName[1024];
#else
	Com_Printf("---------Type (Adminlogin <password>) to log in as admin---------\n"); // (2026-12-10: the other two are for admins only, g_cmds.c Admin_PrintHelp)

	trap->PC_FreeSource(len);

	trap->PC_RemoveAllGlobalDefines();
}

void UI_Load(void)
{
	char* menuSet = NULL;
	char lastName[1024] = { 0 };
	const int gametype = 0;
#endif
	const menuDef_t* menu = Menu_GetFocused();

	if (menu && menu->window.name)
	{
#ifdef SP_GAME
		strcpy(lastName, menu->window.name);
	}
	else
	{
		lastName[0] = 0;
	}

	if (uiInfo.inGameLoad)
	{
		menuSet = "ui/ingame.txt";
	}
	else
	{
		menuSet = UI_Cvar_VariableString("ui_menuFiles");
	}
	if (menuSet == nullptr || menuSet[0] == '\0')
	{
		menuSet = "ui/menus.txt";
	}

	String_Init();
#else
		Q_strncpyz(lastName, menu->window.name, sizeof lastName);
}
	else
	{
		lastName[0] = 0;
	}

	if (uiInfo.inGameLoad)
	{
		menuSet = "ui/MovieDuels-MP-Ingame.txt";
	}
	else
	{
		menuSet = UI_Cvar_VariableString("ui_menuFilesMP");
	}
	if (menuSet == NULL || menuSet[0] == '\0')
	{
		menuSet = "ui/MovieDuels-MP-Menus.txt";
	}

	String_Init();

	UI_ParseGameInfo("ui/MD_MP/gameinfo.txt");

	if (gametype != GT_SINGLE_PLAYER)
	{
		UI_LoadBots();
		UI_LoadArenas();
	}
#endif

	UI_LoadMenus(menuSet, qtrue);
	Menus_CloseAll();
	Menus_ActivateByName(lastName);
}

#ifdef SP_GAME
/*
=================
Asset_Parse
=================
*/
qboolean Asset_Parse(char** buffer)
{
	const char* tempStr = nullptr;
	int pointSize = 0;

	char* token = PC_ParseExt();

	if (!token)
	{
		return qfalse;
	}

	if (*token != '{')
	{
		return qfalse;
	}

	while (true)
	{
		token = PC_ParseExt();

		if (!token)
		{
			return qfalse;
		}

		if (*token == '}')
		{
			return qtrue;
		}

		// fonts
		if (Q_stricmp(token, "smallFont") == 0) //legacy, really it only matters which order they are registered
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'smallFont'");
				return qfalse;
			}

			UI_RegisterFont(tempStr);

			//not used anymore
			if (PC_ParseInt(&pointSize))
			{
			}

			continue;
		}

		if (Q_stricmp(token, "mediumFont") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'font'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.qhMediumFont = UI_RegisterFont(tempStr);
			uiInfo.uiDC.Assets.fontRegistered = qtrue;

			//not used
			if (PC_ParseInt(&pointSize))
			{
			}
			continue;
		}

		if (Q_stricmp(token, "bigFont") == 0) //legacy
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'bigFont'");
				return qfalse;
			}

			UI_RegisterFont(tempStr);

			if (PC_ParseInt(&pointSize))
			{
			}

			continue;
		}

		// gradientbar
		if (Q_stricmp(token, "gradientbar") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'gradientbar'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.gradientBar = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token, "menuEnterSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuEnterSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.menuEnterSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token, "menuExitSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuExitSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuExitSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token, "itemFocusSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'itemFocusSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.itemFocusSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token, "menuBuzzSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'menuBuzzSound'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuBuzzSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// Chose a force power from the ingame force allocation screen (the one where you get to allocate a force power point)
		if (Q_stricmp(token, "forceChosenSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'forceChosenSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.forceChosenSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		// Unchose a force power from the ingame force allocation screen (the one where you get to allocate a force power point)
		if (Q_stricmp(token, "forceUnchosenSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'forceUnchosenSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.forceUnchosenSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveRollSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveRollSound'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveRollSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveJumpSound") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveRoll'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveJumpSound = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound1") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound1'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound1 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound2") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound2'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound2 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound3") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound3'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound3 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound4") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound4'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound4 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound5") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound5'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound5 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		if (Q_stricmp(token, "datapadmoveSaberSound6") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'datapadmoveSaberSound6'");
				return qfalse;
			}

			uiInfo.uiDC.Assets.datapadmoveSaberSound6 = trap_S_RegisterSound(tempStr, qfalse);
			continue;
		}

		////////////////////////////////////////////////////////////////////////////////////

		if (Q_stricmp(token, "cursor") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_anakin") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_anakin'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_anakin = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_jk") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_jk3'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_jk = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_katarn") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_katarn'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_katarn = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_kylo") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_kylo'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_kylo = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_luke") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_luke'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_luke = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_obiwan") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_obiwan'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_obiwan = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_oldrepublic") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_oldrepublic'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_oldrepublic = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_quigon") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_quigon'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_quigon = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_rey") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_rey'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_rey = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_vader") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_vader'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_vader = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		if (Q_stricmp(token, "cursor_windu") == 0)
		{
			if (PC_ParseString(&tempStr))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'cursor_windu'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.cursor_windu = ui.R_RegisterShaderNoMip(tempStr);
			continue;
		}

		///////////////////////////////////////////////////////////////////////////////////////

		if (Q_stricmp(token, "fadeClamp") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.fadeClamp))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeClamp'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "fadeCycle") == 0)
		{
			if (PC_ParseInt(&uiInfo.uiDC.Assets.fadeCycle))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeCycle'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "fadeAmount") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.fadeAmount))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'fadeAmount'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowX") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.shadowX))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowX'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowY") == 0)
		{
			if (PC_ParseFloat(&uiInfo.uiDC.Assets.shadowY))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowY'");
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token, "shadowColor") == 0)
		{
			if (PC_ParseColor(&uiInfo.uiDC.Assets.shadowColor))
			{
				PC_ParseWarning("Bad 1st parameter for keyword 'shadowColor'");
				return qfalse;
			}
			uiInfo.uiDC.Assets.shadowFadeClamp = uiInfo.uiDC.Assets.shadowColor[3];
			continue;
		}

		// precaching various sound files used in the menus
		if (Q_stricmp(token, "precacheSound") == 0)
		{
			if (PC_Script_Parse(&tempStr))
			{
				char* soundFile = nullptr;
				do
				{
					soundFile = COM_ParseExt(&tempStr, qfalse);
					if (soundFile[0] != 0 && soundFile[0] != ';')
					{
						if (!trap_S_RegisterSound(soundFile, qfalse))
						{
							PC_ParseWarning("Can't locate precache sound");
						}
					}
				} while (soundFile[0]);
			}
		}
	}
}

/*
=================
UI_Update
=================
*/
static void UI_Update(const char* name)
{
	const int val = trap_Cvar_VariableValue(name);

	if (Q_stricmp(name, "s_khz") == 0)
	{
		ui.Cmd_ExecuteText(EXEC_APPEND, "snd_restart\n");
		return;
	}

	if (Q_stricmp(name, "ui_SetName") == 0)
	{
		Cvar_Set("name", UI_Cvar_VariableString("ui_Name"));
	}
	else if (Q_stricmp(name, "ui_GetName") == 0)
	{
		Cvar_Set("ui_Name", UI_Cvar_VariableString("name"));
	}
	else if (Q_stricmp(name, "ui_r_colorbits") == 0)
	{
		switch (val)
		{
		case 0:
			Cvar_SetValue("ui_r_depthbits", 0);
			break;

		case 16:
			Cvar_SetValue("ui_r_depthbits", 16);
			break;

		case 32:
			Cvar_SetValue("ui_r_depthbits", 24);
#else
static qboolean Asset_Parse(int handle)
{
	pc_token_t token = { 0 };

	if (!trap->PC_ReadToken(handle, &token))
		return qfalse;
	if (Q_stricmp(token.string, "{") != 0)
	{
		return qfalse;
	}

	while (1)
	{
		memset(&token, 0, sizeof(pc_token_t));

		if (!trap->PC_ReadToken(handle, &token))
			return qfalse;

		if (Q_stricmp(token.string, "}") == 0)
		{
			return qtrue;
		}

		// font
		if (Q_stricmp(token.string, "font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.qhMediumFont = trap->R_RegisterFont(token.string);
			uiInfo.uiDC.Assets.fontRegistered = qtrue;
			continue;
		}

		if (Q_stricmp(token.string, "smallFont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.qhSmallFont = trap->R_RegisterFont(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "small2Font") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.qhSmall2Font = trap->R_RegisterFont(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "bigFont") == 0)
		{
			int pointSize = 0;
			if (!trap->PC_ReadToken(handle, &token) || !PC_Int_Parse(handle, &pointSize))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.qhBigFont = trap->R_RegisterFont(token.string);
			continue;
		}

		// Cursor asset parsing
		for (int c = 0; c < ARRAY_LEN(cursorAssets); c++)
		{
			if (Q_stricmp(token.string, cursorAssets[c].tokenName) == 0)
			{
				if (!PC_String_Parse(handle, cursorAssets[c].stringTarget))
				{
					Com_Printf(S_COLOR_YELLOW "Bad 1st parameter for keyword '%s'\n",
						cursorAssets[c].tokenName);
					return qfalse;
				}

				*cursorAssets[c].shaderTarget =
					trap->R_RegisterShaderNoMip(*cursorAssets[c].stringTarget);

				continue;
			}
		}

		// gradientbar
		if (Q_stricmp(token.string, "gradientbar") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(token.string);
			continue;
		}

		// enterMenuSound
		if (Q_stricmp(token.string, "menuEnterSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuEnterSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// exitMenuSound
		if (Q_stricmp(token.string, "menuExitSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuExitSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// itemFocusSound
		if (Q_stricmp(token.string, "itemFocusSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.itemFocusSound = trap->S_RegisterSound(token.string);
			continue;
		}

		// menuBuzzSound
		if (Q_stricmp(token.string, "menuBuzzSound") == 0)
		{
			if (!trap->PC_ReadToken(handle, &token))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.menuBuzzSound = trap->S_RegisterSound(token.string);
			continue;
		}

		if (Q_stricmp(token.string, "fadeClamp") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.fadeClamp))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeCycle") == 0)
		{
			if (!PC_Int_Parse(handle, &uiInfo.uiDC.Assets.fadeCycle))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "fadeAmount") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.fadeAmount))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowX") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.shadowX))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowY") == 0)
		{
			if (!PC_Float_Parse(handle, &uiInfo.uiDC.Assets.shadowY))
			{
				return qfalse;
			}
			continue;
		}

		if (Q_stricmp(token.string, "shadowColor") == 0)
		{
			if (!PC_Color_Parse(handle, &uiInfo.uiDC.Assets.shadowColor))
			{
				return qfalse;
			}
			uiInfo.uiDC.Assets.shadowFadeClamp = uiInfo.uiDC.Assets.shadowColor[3];
			continue;
		}

		if (Q_stricmp(token.string, "moveRollSound") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.moveRollSound = trap->S_RegisterSound(token.string);
			}
			continue;
		}

		if (Q_stricmp(token.string, "moveJumpSound") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.moveJumpSound = trap->S_RegisterSound(token.string);
			}

			continue;
		}
		if (Q_stricmp(token.string, "datapadmoveSaberSound1") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound1 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound2") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound2 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound3") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound3 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound4") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound4 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound5") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound5 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		if (Q_stricmp(token.string, "datapadmoveSaberSound6") == 0)
		{
			if (trap->PC_ReadToken(handle, &token))
			{
				uiInfo.uiDC.Assets.datapadmoveSaberSound6 = trap->S_RegisterSound(token.string);
			}

			continue;
		}

		// precaching various sound files used in the menus
		if (Q_stricmp(token.string, "precacheSound") == 0)
		{
			const char* tempStr = NULL;
			if (PC_Script_Parse(handle, &tempStr))
			{
				char* soundFile = NULL;
				do
				{
					soundFile = COM_ParseExt(&tempStr, qfalse);
					if (soundFile[0] != 0 && soundFile[0] != ';')
					{
						trap->S_RegisterSound(soundFile);
					}
				} while (soundFile[0]);
			}
		}
	}
}

static void UI_Update(const char* name)
{
	const int val = trap->Cvar_VariableValue(name);

	if (Q_stricmp(name, "s_khz") == 0)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, "snd_restart\n");
		return;
	}

	if (!Q_stricmp(name, "ui_SetName"))
	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("ui_Name"), sizeof buf);
		trap->Cvar_Set("name", buf);
	}
	else if (Q_stricmp(name, "ui_SetAdminPass") == 0)
	{
		trap->Cmd_ExecuteText(EXEC_APPEND, va("adminlogin \"%s\"\n", UI_Cvar_VariableString("ui_adminpass")));
	}
	else if (Q_stricmp(name, "ui_setRate") == 0)
	{
		const float rate = trap->Cvar_VariableValue("rate");
		if (rate >= 5000)
		{
			trap->Cvar_Set("cl_maxpackets", "30");
			trap->Cvar_Set("cl_packetdup", "1");
		}
		else if (rate >= 4000)
		{
			trap->Cvar_Set("cl_maxpackets", "15");
			trap->Cvar_Set("cl_packetdup", "2"); // favor less prediction errors when there's packet loss
		}
		else
		{
			trap->Cvar_Set("cl_maxpackets", "15");
			trap->Cvar_Set("cl_packetdup", "1"); // favor lower bandwidth
		}
	}
	else if (Q_stricmp(name, "ui_GetAdminPass") == 0)
	{
		trap->Cvar_Set("ui_adminpass", UI_Cvar_VariableString("g_adminpassword"));
	}
	else if (!Q_stricmp(name, "ui_GetName"))
	{
		char buf[MAX_NETNAME] = { 0 };
		Q_strncpyz(buf, UI_Cvar_VariableString("name"), sizeof buf);
		trap->Cvar_Set("ui_Name", buf);
	}
	else if (Q_stricmp(name, "ui_r_colorbits") == 0)
	{
		switch (val)
		{
		case 0:
			trap->Cvar_SetValue("ui_r_depthbits", 0);
			break;

		case 16:
			trap->Cvar_SetValue("ui_r_depthbits", 16);
			break;

		case 32:
			trap->Cvar_SetValue("ui_r_depthbits", 24);
#endif
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_lodbias") == 0)
	{
		switch (val)
		{
		case 0:
#ifdef SP_GAME
			Cvar_SetValue("ui_r_subdivisions", 4);
			break;
		case 1:
			Cvar_SetValue("ui_r_subdivisions", 12);
			break;

		case 2:
			Cvar_SetValue("ui_r_subdivisions", 20);
#else
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			break;
		case 1:
			trap->Cvar_SetValue("ui_r_subdivisions", 12);
			break;

		case 2:
			trap->Cvar_SetValue("ui_r_subdivisions", 20);
#endif
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_r_glCustom") == 0)
	{
		switch (val)
		{
		case 0: // high quality

#ifdef SP_GAME
			Cvar_SetValue("ui_r_fullScreen", 1);
			Cvar_SetValue("ui_r_subdivisions", 4);
			Cvar_SetValue("ui_r_lodbias", 0);
			Cvar_SetValue("ui_r_colorbits", 32);
			Cvar_SetValue("ui_r_depthbits", 24);
			Cvar_SetValue("ui_r_picmip", 0);
			Cvar_SetValue("ui_r_mode", 4);
			Cvar_SetValue("ui_r_texturebits", 32);
			Cvar_SetValue("ui_r_fastSky", 0);
			Cvar_SetValue("ui_r_inGameVideo", 1);
			Cvar_SetValue("ui_cg_shadows", 1);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 1: // normal
			Cvar_SetValue("ui_r_fullScreen", 1);
			Cvar_SetValue("ui_r_subdivisions", 4);
			Cvar_SetValue("ui_r_lodbias", 0);
			Cvar_SetValue("ui_r_colorbits", 0);
			Cvar_SetValue("ui_r_depthbits", 24);
			Cvar_SetValue("ui_r_picmip", 1);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_texturebits", 0);
			Cvar_SetValue("ui_r_fastSky", 0);
			Cvar_SetValue("ui_r_inGameVideo", 1);
			Cvar_SetValue("ui_cg_shadows", 1);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 2: // fast

			Cvar_SetValue("ui_r_fullScreen", 1);
			Cvar_SetValue("ui_r_subdivisions", 12);
			Cvar_SetValue("ui_r_lodbias", 1);
			Cvar_SetValue("ui_r_colorbits", 0);
			Cvar_SetValue("ui_r_depthbits", 0);
			Cvar_SetValue("ui_r_picmip", 2);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_texturebits", 0);
			Cvar_SetValue("ui_r_fastSky", 1);
			Cvar_SetValue("ui_r_inGameVideo", 0);
			Cvar_SetValue("ui_cg_shadows", 1);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;

		case 3: // fastest

			Cvar_SetValue("ui_r_fullScreen", 1);
			Cvar_SetValue("ui_r_subdivisions", 20);
			Cvar_SetValue("ui_r_lodbias", 2);
			Cvar_SetValue("ui_r_colorbits", 16);
			Cvar_SetValue("ui_r_depthbits", 16);
			Cvar_SetValue("ui_r_mode", 3);
			Cvar_SetValue("ui_r_picmip", 3);
			Cvar_SetValue("ui_r_texturebits", 16);
			Cvar_SetValue("ui_r_fastSky", 1);
			Cvar_SetValue("ui_r_inGameVideo", 0);
			Cvar_SetValue("ui_cg_shadows", 0);
			Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_mousePitch") == 0)
	{
		if (val == 0)
		{
			Cvar_SetValue("m_pitch", 0.022f);
		}
		else
		{
			Cvar_SetValue("m_pitch", -0.022f);
		}
	}
	else
	{
		//failure!!
		Com_Printf("unknown UI script UPDATE %s\n", name);
	}
}

constexpr auto ASSET_SCROLLBAR = "gfx/menus/scrollbar.tga";
constexpr auto ASSET_SCROLLBAR_ARROWDOWN = "gfx/menus/scrollbar_arrow_dwn_a.tga";
constexpr auto ASSET_SCROLLBAR_ARROWUP = "gfx/menus/scrollbar_arrow_up_a.tga";
constexpr auto ASSET_SCROLLBAR_ARROWLEFT = "gfx/menus/scrollbar_arrow_left.tga";
constexpr auto ASSET_SCROLLBAR_ARROWRIGHT = "gfx/menus/scrollbar_arrow_right.tga";
constexpr auto ASSET_SCROLL_THUMB = "gfx/menus/scrollbar_thumb.tga";
//
constexpr auto ASSET_ANAKIN = "gfx/menus/cursor_anakin.tga";
constexpr auto ASSET_JK = "gfx/menus/cursor_jk.tga";
constexpr auto ASSET_KATARN = "gfx/menus/cursor_katarn.tga";
constexpr auto ASSET_KYLO = "gfx/menus/cursor_kylo.tga";
constexpr auto ASSET_LUKE = "gfx/menus/cursor_luke.tga";
constexpr auto ASSET_OBIWAN = "gfx/menus/cursor_obiwan.tga";
constexpr auto ASSET_OLDREPUBLIC = "gfx/menus/cursor_oldrepublic.tga";
constexpr auto ASSET_QUIGON = "gfx/menus/cursor_quigon.tga";
constexpr auto ASSET_RAY = "gfx/menus/cursor_rey.tga";
constexpr auto ASSET_VADER = "gfx/menus/cursor_vader.tga";
constexpr auto ASSET_WINDU = "gfx/menus/cursor_windu.tga";

/*
=================
AssetCache
=================
*/
void AssetCache()
{
	PROFILE_ZONE("Load: UI asset cache");
	uiInfo.uiDC.Assets.scrollBar = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR);
	uiInfo.uiDC.Assets.scrollBarArrowDown = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWDOWN);
	uiInfo.uiDC.Assets.scrollBarArrowUp = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWUP);
	uiInfo.uiDC.Assets.scrollBarArrowLeft = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWLEFT);
	uiInfo.uiDC.Assets.scrollBarArrowRight = ui.R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWRIGHT);
	uiInfo.uiDC.Assets.scrollBarThumb = ui.R_RegisterShaderNoMip(ASSET_SCROLL_THUMB);

	uiInfo.uiDC.Assets.sliderBar = ui.R_RegisterShaderNoMip("menu/new/slider");
	uiInfo.uiDC.Assets.sliderThumb = ui.R_RegisterShaderNoMip("menu/new/sliderthumb");

	uiInfo.uiDC.Assets.cursor_anakin = ui.R_RegisterShaderNoMip(ASSET_ANAKIN);
	uiInfo.uiDC.Assets.cursor_jk = ui.R_RegisterShaderNoMip(ASSET_JK);
	uiInfo.uiDC.Assets.cursor_katarn = ui.R_RegisterShaderNoMip(ASSET_KATARN);
	uiInfo.uiDC.Assets.cursor_kylo = ui.R_RegisterShaderNoMip(ASSET_KYLO);
	uiInfo.uiDC.Assets.cursor_luke = ui.R_RegisterShaderNoMip(ASSET_LUKE);
	uiInfo.uiDC.Assets.cursor_obiwan = ui.R_RegisterShaderNoMip(ASSET_OBIWAN);
	uiInfo.uiDC.Assets.cursor_oldrepublic = ui.R_RegisterShaderNoMip(ASSET_OLDREPUBLIC);
	uiInfo.uiDC.Assets.cursor_quigon = ui.R_RegisterShaderNoMip(ASSET_QUIGON);
	uiInfo.uiDC.Assets.cursor_rey = ui.R_RegisterShaderNoMip(ASSET_RAY);
	uiInfo.uiDC.Assets.cursor_vader = ui.R_RegisterShaderNoMip(ASSET_VADER);
	uiInfo.uiDC.Assets.cursor_windu = ui.R_RegisterShaderNoMip(ASSET_WINDU);
}

/*
================
_UI_DrawSides
=================
*/
void _UI_DrawSides(const float x, const float y, const float w, const float h, float size)
{
	size *= uiInfo.uiDC.xscale;
	trap_R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap_R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
_UI_DrawTopBottom
=================
*/
void _UI_DrawTopBottom(const float x, const float y, const float w, const float h, float size)
{
	size *= uiInfo.uiDC.yscale;
	trap_R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap_R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
UI_DrawRect

Coordinates are 640*480 virtual values
=================
*/
void _UI_DrawRect(const float x, const float y, const float width, const float height, const float size, const float* color)
{
	trap_R_SetColor(color);

	_UI_DrawTopBottom(x, y, width, height, size);
	_UI_DrawSides(x, y, width, height, size);

	trap_R_SetColor(nullptr);
}

/*
=================
UI_UpdateCvars
=================
*/
void UI_UpdateCvars()
{
	size_t i = 0;
	const cvarTable_t* cv = nullptr;

	for (i = 0, cv = cvarTable; i < cvarTableSize; i++, cv++)
	{
		if (cv->vmCvar)
		{
			const int modCount = cv->vmCvar->modificationCount;
			Cvar_Update(cv->vmCvar);
			if (cv->vmCvar->modificationCount != modCount)
			{
				if (cv->update)
					cv->update();
			}
		}
	}
}

/*
=================
UI_DrawEffects
=================
*/
static void UI_DrawEffects(const rectDef_t * rect, float scale, vec4_t color)
{
	UI_DrawHandlePic(rect->x, rect->y - 14, 128, 8, 0/*uiInfo.uiDC.Assets.fxBasePic*/);
	UI_DrawHandlePic(rect->x + uiInfo.effectsColor * 16 + 8, rect->y - 16, 16, 12,
		0/*uiInfo.uiDC.Assets.fxPic[uiInfo.effectsColor]*/);
}

/*
=================
UI_Version
=================
*/
static void UI_Version(const rectDef_t * rect, const float scale, vec4_t color, const int iFontIndex)
{
	const int width = DC->textWidth(Q3_VERSION, scale, 0);

	DC->drawText(rect->x - width, rect->y, scale, color, Q3_VERSION, 0, ITEM_TEXTSTYLE_SHADOWED, iFontIndex);
}
#else
			trap->Cvar_SetValue("ui_r_fullScreen", 1);
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			trap->Cvar_SetValue("ui_r_lodbias", 0);
			trap->Cvar_SetValue("ui_r_colorbits", 32);
			trap->Cvar_SetValue("ui_r_depthbits", 24);
			trap->Cvar_SetValue("ui_r_picmip", 0);
			trap->Cvar_SetValue("ui_r_mode", 4);
			trap->Cvar_SetValue("ui_r_texturebits", 32);
			trap->Cvar_SetValue("ui_r_fastSky", 0);
			trap->Cvar_SetValue("ui_r_inGameVideo", 1);
			trap->Cvar_SetValue("ui_cg_shadows", 3);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 1: // normal
			trap->Cvar_SetValue("ui_r_fullScreen", 1);
			trap->Cvar_SetValue("ui_r_subdivisions", 4);
			trap->Cvar_SetValue("ui_r_lodbias", 0);
			trap->Cvar_SetValue("ui_r_colorbits", 0);
			trap->Cvar_SetValue("ui_r_depthbits", 24);
			trap->Cvar_SetValue("ui_r_picmip", 1);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 0);
			trap->Cvar_SetValue("ui_r_fastSky", 0);
			trap->Cvar_SetValue("ui_r_inGameVideo", 1);
			trap->Cvar_SetValue("ui_cg_shadows", 3);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_LINEAR");
			break;

		case 2: // fast

			trap->Cvar_SetValue("ui_r_fullScreen", 1);
			trap->Cvar_SetValue("ui_r_subdivisions", 12);
			trap->Cvar_SetValue("ui_r_lodbias", 1);
			trap->Cvar_SetValue("ui_r_colorbits", 0);
			trap->Cvar_SetValue("ui_r_depthbits", 0);
			trap->Cvar_SetValue("ui_r_picmip", 2);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 0);
			trap->Cvar_SetValue("ui_r_fastSky", 1);
			trap->Cvar_SetValue("ui_r_inGameVideo", 0);
			trap->Cvar_SetValue("ui_cg_shadows", 1);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;

		case 3: // fastest

			trap->Cvar_SetValue("ui_r_fullScreen", 1);
			trap->Cvar_SetValue("ui_r_subdivisions", 20);
			trap->Cvar_SetValue("ui_r_lodbias", 2);
			trap->Cvar_SetValue("ui_r_colorbits", 16);
			trap->Cvar_SetValue("ui_r_depthbits", 16);
			trap->Cvar_SetValue("ui_r_mode", 3);
			trap->Cvar_SetValue("ui_r_picmip", 3);
			trap->Cvar_SetValue("ui_r_texturebits", 16);
			trap->Cvar_SetValue("ui_r_fastSky", 1);
			trap->Cvar_SetValue("ui_r_inGameVideo", 0);
			trap->Cvar_SetValue("ui_cg_shadows", 0);
			trap->Cvar_Set("ui_r_texturemode", "GL_LINEAR_MIPMAP_NEAREST");
			break;
		default:;
		}
	}
	else if (Q_stricmp(name, "ui_mousePitch") == 0)
	{
		if (val == 0) trap->Cvar_SetValue("m_pitch", 0.022f);
		else trap->Cvar_SetValue("m_pitch", -0.022f);
	}
	else if (Q_stricmp(name, "ui_mousePitchVeh") == 0)
	{
		if (val == 0) trap->Cvar_SetValue("m_pitchVeh", 0.022f);
		else trap->Cvar_SetValue("m_pitchVeh", -0.022f);
	}
}

static void AssetCache(void)
{
	//if (Assets.textFont == NULL) {
	//}
	//Com_Printf("Menu Size: %i bytes\n", sizeof(Menus));
	// MovieDuels character menu portrait frames (the same art as SP)
	memset(mdHeadIcons, 0, sizeof mdHeadIcons);
	MD_BG_FilterCharacters();
	MD_BG_GenerateEraIndexes();
	mdBorder = trap->R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_border.tga");
	mdBorderSel = trap->R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_border_gold.tga");
	mdBackground = trap->R_RegisterShaderNoMip("gfx/menus/charactermenuicons/icon_background.tga");

	uiInfo.uiDC.Assets.gradientBar = trap->R_RegisterShaderNoMip(ASSET_GRADIENTBAR);
	uiInfo.uiDC.Assets.fxBasePic = trap->R_RegisterShaderNoMip(ART_FX_BASE);
	uiInfo.uiDC.Assets.fxPic[0] = trap->R_RegisterShaderNoMip(ART_FX_RED);
	uiInfo.uiDC.Assets.fxPic[1] = trap->R_RegisterShaderNoMip(ART_FX_ORANGE);
	uiInfo.uiDC.Assets.fxPic[2] = trap->R_RegisterShaderNoMip(ART_FX_YELLOW);
	uiInfo.uiDC.Assets.fxPic[3] = trap->R_RegisterShaderNoMip(ART_FX_GREEN);
	uiInfo.uiDC.Assets.fxPic[4] = trap->R_RegisterShaderNoMip(ART_FX_BLUE);
	uiInfo.uiDC.Assets.fxPic[5] = trap->R_RegisterShaderNoMip(ART_FX_PURPLE);
	uiInfo.uiDC.Assets.fxPic[6] = trap->R_RegisterShaderNoMip(ART_FX_WHITE);
	uiInfo.uiDC.Assets.scrollBar = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR);
	uiInfo.uiDC.Assets.scrollBarArrowDown = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWDOWN);
	uiInfo.uiDC.Assets.scrollBarArrowUp = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWUP);
	uiInfo.uiDC.Assets.scrollBarArrowLeft = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWLEFT);
	uiInfo.uiDC.Assets.scrollBarArrowRight = trap->R_RegisterShaderNoMip(ASSET_SCROLLBAR_ARROWRIGHT);
	uiInfo.uiDC.Assets.scrollBarThumb = trap->R_RegisterShaderNoMip(ASSET_SCROLL_THUMB);
	uiInfo.uiDC.Assets.sliderBar = trap->R_RegisterShaderNoMip(ASSET_SLIDER_BAR);
	uiInfo.uiDC.Assets.sliderThumb = trap->R_RegisterShaderNoMip(ASSET_SLIDER_THUMB);

	uiInfo.uiDC.Assets.cursor_anakin = trap->R_RegisterShaderNoMip(ASSET_ANAKIN);
	uiInfo.uiDC.Assets.cursor_jk = trap->R_RegisterShaderNoMip(ASSET_JK);
	uiInfo.uiDC.Assets.cursor_katarn = trap->R_RegisterShaderNoMip(ASSET_KATARN);
	uiInfo.uiDC.Assets.cursor_kylo = trap->R_RegisterShaderNoMip(ASSET_KYLO);
	uiInfo.uiDC.Assets.cursor_luke = trap->R_RegisterShaderNoMip(ASSET_LUKE);
	uiInfo.uiDC.Assets.cursor_obiwan = trap->R_RegisterShaderNoMip(ASSET_OBIWAN);
	uiInfo.uiDC.Assets.cursor_oldrepublic = trap->R_RegisterShaderNoMip(ASSET_OLDREPUBLIC);
	uiInfo.uiDC.Assets.cursor_quigon = trap->R_RegisterShaderNoMip(ASSET_QUIGON);
	uiInfo.uiDC.Assets.cursor_rey = trap->R_RegisterShaderNoMip(ASSET_RAY);
	uiInfo.uiDC.Assets.cursor_vader = trap->R_RegisterShaderNoMip(ASSET_VADER);
	uiInfo.uiDC.Assets.cursor_windu = trap->R_RegisterShaderNoMip(ASSET_WINDU);

	// Icons for various server settings.
	uiInfo.uiDC.Assets.needPass = trap->R_RegisterShaderNoMip("gfx/menus/needpass");
	uiInfo.uiDC.Assets.noForce = trap->R_RegisterShaderNoMip("gfx/menus/noforce");
	uiInfo.uiDC.Assets.forceRestrict = trap->R_RegisterShaderNoMip("gfx/menus/forcerestrict");
	uiInfo.uiDC.Assets.saberOnly = trap->R_RegisterShaderNoMip("gfx/menus/saberonly");
	uiInfo.uiDC.Assets.trueJedi = trap->R_RegisterShaderNoMip("gfx/menus/truejedi");

	for (int n = 0; n < NUM_CROSSHAIRS; n++)
	{
		uiInfo.uiDC.Assets.crosshairShader[n] = trap->R_RegisterShaderNoMip(va("gfx/2d/crosshair%c", 'a' + n));
	}
}

static void _UI_DrawSides(float x, float y, float w, float h, float size)
{
	size *= uiInfo.uiDC.xscale;
	trap->R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

static void _UI_DrawTopBottom(float x, float y, float w, float h, float size)
{
	size *= uiInfo.uiDC.yscale;
	trap->R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
}

/*
================
UI_DrawRect

Coordinates are 640*480 virtual values
=================
*/
static void _UI_DrawRect(float x, float y, float width, float height, float size, const float* color)
{
	trap->R_SetColor(color);

	_UI_DrawTopBottom(x, y, width, height, size);
	// the sides only between the top and bottom lines: the corners were drawn twice, so see-through boxes had darker
	// corners (2026-11-16, fix from Jedi Knight Galaxies)
	_UI_DrawSides(x, y + size * uiInfo.uiDC.yscale, width, height - 2 * size * uiInfo.uiDC.yscale, size);

	trap->R_SetColor(NULL);
}

/*
=================
UI_Version
=================
*/
static void UI_Version(rectDef_t* rect, float scale, vec4_t color, int iFontIndex)
{
	const int width = uiInfo.uiDC.textWidth(JK_VERSION, scale, iFontIndex);

	uiInfo.uiDC.drawText(rect->x - width, rect->y, scale, color, JK_VERSION, 0, 0, 0, iFontIndex);
}
#endif

/*
=================
UI_DrawKeyBindStatus
=================
*/
static void UI_DrawKeyBindStatus(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex)
{
	if (Display_KeyBindPending())
	{
#ifdef SP_GAME
		Text_Paint(rect->x, rect->y, scale, color, SE_GetString("MENUS_WAITINGFORKEY"), 0, textStyle, iFontIndex);
	}
	else
	{
	}
}

/*
=================
UI_DrawKeyBindStatus
=================
*/
static void UI_DrawGLInfo(const rectDef_t* rect, const float scale, vec4_t color, const int textStyle, const int iFontIndex)
{
	constexpr auto MAX_LINES = 64;
	char buff[4096]{};
	char* eptr = buff;
	const char* lines[MAX_LINES]{};
	int numLines = 0, i = 0;

	int y = rect->y;
	Text_Paint(rect->x, y, scale, color, va("GL_VENDOR: %s", uiInfo.uiDC.glconfig.vendor_string), rect->w, textStyle,
		iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color,
		va("GL_VERSION: %s: %s", uiInfo.uiDC.glconfig.version_string, uiInfo.uiDC.glconfig.renderer_string),
		rect->w, textStyle, iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color, "GL_PIXELFORMAT:", rect->w, textStyle, iFontIndex);
	y += 15;
	Text_Paint(rect->x, y, scale, color,
		va("Color(%d-bits) Z(%d-bits) stencil(%d-bits)", uiInfo.uiDC.glconfig.colorBits,
			uiInfo.uiDC.glconfig.depthBits, uiInfo.uiDC.glconfig.stencilBits), rect->w, textStyle, iFontIndex);
	y += 15;
	// build null terminated extension strings
	Q_strncpyz(buff, uiInfo.uiDC.glconfig.extensions_string, sizeof buff);
	int testy = y - 16;
	while (testy <= rect->y + rect->h && *eptr && numLines < MAX_LINES)
	{
		while (*eptr && *eptr == ' ')
			*eptr++ = '\0';

		// track start of valid string
		if (*eptr && *eptr != ' ')
		{
			lines[numLines++] = eptr;
			testy += 16;
		}

		while (*eptr && *eptr != ' ')
			eptr++;
	}

	numLines--;
	while (i < numLines)
	{
		Text_Paint(rect->x, y, scale, color, lines[i++], rect->w, textStyle, iFontIndex);
		y += 16;
	}
}

static void UI_DrawCrosshair(const rectDef_t* rect, float scale, vec4_t color)
{
	trap_R_SetColor(color);
#else
		Text_Paint(rect->x, rect->y, scale, color, UI_GetStringEdString("MD_MP_INGAME", "WAITING_FOR_NEW_KEY"), 0, 0,
			textStyle, iFontIndex);
}
	else
	{
	}
}

static void UI_DrawGLInfo(rectDef_t* rect, float scale, vec4_t color, int textStyle, int iFontIndex)
{
	char buff[4096] = { 0 };
	int i = 0;

	Text_Paint(rect->x + 2, rect->y, scale, color, va("GL_VENDOR: %s", uiInfo.uiDC.glconfig.vendor_string), 0, rect->w,
		textStyle, iFontIndex);
	Text_Paint(rect->x + 2, rect->y + 15, scale, color,
		va("GL_VERSION: %s: %s", uiInfo.uiDC.glconfig.version_string, uiInfo.uiDC.glconfig.renderer_string), 0,
		rect->w, textStyle, iFontIndex);
	Text_Paint(rect->x + 2, rect->y + 30, scale, color,
		va("GL_PIXELFORMAT: color(%d-bits) Z(%d-bits) stencil(%d-bits)", uiInfo.uiDC.glconfig.colorBits,
			uiInfo.uiDC.glconfig.depthBits, uiInfo.uiDC.glconfig.stencilBits), 0, rect->w, textStyle, iFontIndex);

	// build null terminated extension strings
	Q_strncpyz(buff, uiInfo.uiDC.glconfig.extensions_string, sizeof buff);
	int y = rect->y + 45;

	const char* extensionName = strtok(buff, " ");
	while (y < rect->y + rect->h && extensionName != NULL)
	{
		if (i % 2 == 0)
		{
			Text_Paint(rect->x + 2, y, scale, color, extensionName, 0, rect->w / 2, textStyle, iFontIndex);
		}
		else
		{
			Text_Paint(rect->x + rect->w / 2, y, scale, color, extensionName, 0, rect->w / 2, textStyle, iFontIndex);
			y += 11;
		}

		extensionName = strtok(NULL, " ");
		i++;
	}
}

static void UI_DrawCrosshair(rectDef_t* rect, float scale, vec4_t color)
{
	trap->R_SetColor(color);
#endif
	if (uiInfo.currentCrosshair < 0 || uiInfo.currentCrosshair >= NUM_CROSSHAIRS)
	{
		uiInfo.currentCrosshair = 0;
	}

#ifdef SP_GAME
	UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.uiDC.Assets.crosshairShader[uiInfo.currentCrosshair]);
	trap_R_SetColor(nullptr);
}

/*
=================
UI_OwnerDraw
=================
*/
static void UI_OwnerDraw(float x, float y, float w, float h, const float text_x, const float text_y, const int ownerDraw,
	int ownerDrawFlags, int align, float special, const float scale, vec4_t color, qhandle_t shader,
	const int textStyle, const int iFontIndex)
{
	rectDef_t rect{};

	rect.x = x + text_x;
	rect.y = y + text_y;
	rect.w = w;
	rect.h = h;

	if (UI_Pazaak_OwnerDraw(ownerDraw, x, y, w, h, shader))
	{
		return;
	}

	switch (ownerDraw)
	{
	case UI_EFFECTS:
		UI_DrawEffects(&rect, scale, color);
		break;
	case UI_VERSION:
		UI_Version(&rect, scale, color, iFontIndex);
		break;

	case UI_DATAPAD_MISSION:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_OBJECTIVES);
		break;

	case UI_DATAPAD_WEAPONS:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_WEAPONS);
		break;

	case UI_DATAPAD_INVENTORY:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_INVENTORY);
		break;

	case UI_DATAPAD_FORCEPOWERS:
		ui.Draw_DataPad(DP_HUD);
		ui.Draw_DataPad(DP_FORCEPOWERS);
		break;

	case UI_ALLMAPS_SELECTION: //saved game thumbnail

		int levelshot;
		levelshot = ui.
			R_RegisterShaderNoMip(va("levelshots/%s", s_savedata[s_savegame.currentLine].currentSaveFileMap));
		if (levelshot)
		{
			ui.R_DrawStretchPic(x, y, w, h, 0, 0, 1, 1, levelshot);
		}
		else
		{
			UI_DrawHandlePic(x, y, w, h, uis.menuBackShader);
		}

		ui.R_Font_DrawString(x, // int ox
			y + h, // int oy
			s_savedata[s_savegame.currentLine].currentSaveFileMap, // const char *text
			color, // paletteRGBA_c c
			iFontIndex, // const int iFontHandle
			w, //-1,		// iMaxPixelWidth (-1 = none)
			scale // const float scale = 1.0f
		);
		break;
	case UI_PREVIEWCINEMATIC:
		// FIXME BOB - make this work?
		//			UI_DrawPreviewCinematic(&rect, scale, color);
		break;
	case UI_CROSSHAIR:
		UI_DrawCrosshair(&rect, scale, color);
		break;
	case UI_GLINFO:
		UI_DrawGLInfo(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_KEYBINDSTATUS:
		UI_DrawKeyBindStatus(&rect, scale, color, textStyle, iFontIndex);
		break;
	case UI_DUELMAPS_SELECTION: // Duel maps

		int duelMapImage;
		duelMapImage = ui.
			R_RegisterShaderNoMip(duelMaps[duelMapIndex].duelMapImage);
		if (duelMapImage)
		{
			ui.R_DrawStretchPic(x, y, w, h, 0, 0, 1, 1, duelMapImage);
		}
		else
		{
			UI_DrawHandlePic(x, y, w, h, uis.menuBackShader);
		}
		break;
	default:
		break;
	}
}

/*
=================
UI_OwnerDrawVisible
=================
*/
static qboolean UI_OwnerDrawVisible(int flags)
{
	constexpr qboolean vis = qtrue;

	while (flags)
	{
		{
			flags = 0;
		}
	}
	return vis;
}

/*
=================
Text_Width
=================
*/
int Text_Width(const char* text, const float scale, int iFontIndex)
{
	// temp code until Bob retro-fits all menus to have font specifiers...
	//
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	return ui.R_Font_StrLenPixels(text, iFontIndex, scale);
}

/*
=================
UI_OwnerDrawWidth
=================
*/
int UI_OwnerDrawWidth(const int ownerDraw, const float scale)
{
	//	int i, h, value;
	//	const char *text;
	const char* s = nullptr;

	switch (ownerDraw)
	{
	case UI_KEYBINDSTATUS:
		if (Display_KeyBindPending())
		{
			s = SE_GetString("MENUS_WAITINGFORKEY");
		}
		else
		{
		}
		break;

		// FIXME BOB
		//	case UI_SERVERREFRESHDATE:
		//		s = UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer));
		//		break;
	default:
		break;
	}

	if (s)
	{
		return Text_Width(s, scale, 0);
	}
	return 0;
}

/*
=================
Text_Height
=================
*/
int Text_Height(const char* text, const float scale, int iFontIndex)
{
	// temp until Bob retro-fits all menu files with font specifiers...
	//
	if (iFontIndex == 0)
	{
		iFontIndex = uiInfo.uiDC.Assets.qhMediumFont;
	}
	return ui.R_Font_HeightPixels(iFontIndex, scale);
}

/*
=================
UI_MouseEvent
=================
*/
//JLFMOUSE  CALLED EACH FRAME IN UI
void _UI_MouseEvent(const int dx, const int dy)
{
	// update mouse screen position
	uiInfo.uiDC.cursorx += dx;
	if (uiInfo.uiDC.cursorx < 0)
	{
		uiInfo.uiDC.cursorx = 0;
	}
	else if (uiInfo.uiDC.cursorx > SCREEN_WIDTH)
	{
		uiInfo.uiDC.cursorx = SCREEN_WIDTH;
	}

	uiInfo.uiDC.cursory += dy;
	if (uiInfo.uiDC.cursory < 0)
	{
		uiInfo.uiDC.cursory = 0;
	}
	else if (uiInfo.uiDC.cursory > SCREEN_HEIGHT)
	{
		uiInfo.uiDC.cursory = SCREEN_HEIGHT;
	}
#else
	const float size = Q_min(rect->w, rect->h);
	UI_DrawHandlePic(rect->x, rect->y, size, size, uiInfo.uiDC.Assets.crosshairShader[uiInfo.currentCrosshair]);
	trap->R_SetColor(NULL);
}

static int Text_Width(const char* text, float scale, int i_menu_font)
{
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	return trap->R_Font_StrLenPixels(text, iFontIndex, scale);
}

static int Text_Height(const char* text, float scale, int i_menu_font)
{
	const int iFontIndex = MenuFontToHandle(i_menu_font);

	return trap->R_Font_HeightPixels(iFontIndex, scale);
}

/*
=================
UI_MouseEvent
=================
*/
static void UI_MouseEvent(int dx, int dy)
{
	// update mouse screen position
	uiInfo.uiDC.cursorx += dx;
	if (uiInfo.uiDC.cursorx < 0)
		uiInfo.uiDC.cursorx = 0;
	else if (uiInfo.uiDC.cursorx > SCREEN_WIDTH)
		uiInfo.uiDC.cursorx = SCREEN_WIDTH;

	uiInfo.uiDC.cursory += dy;
	if (uiInfo.uiDC.cursory < 0)
		uiInfo.uiDC.cursory = 0;
	else if (uiInfo.uiDC.cursory > SCREEN_HEIGHT)
		uiInfo.uiDC.cursory = SCREEN_HEIGHT;
#endif

	if (Menu_Count() > 0)
	{
		Display_MouseMove(NULL, uiInfo.uiDC.cursorx, uiInfo.uiDC.cursory);
	}
}

#ifndef SP_GAME
static qhandle_t* uiCursors[] =
{
	&uiInfo.uiDC.Assets.cursor,            // 0
	&uiInfo.uiDC.Assets.cursor_anakin,     // 1
	&uiInfo.uiDC.Assets.cursor_jk,         // 2
	&uiInfo.uiDC.Assets.cursor_katarn,     // 3
	&uiInfo.uiDC.Assets.cursor_kylo,       // 4
	&uiInfo.uiDC.Assets.cursor_luke,       // 5
	&uiInfo.uiDC.Assets.cursor_obiwan,     // 6
	&uiInfo.uiDC.Assets.cursor_oldrepublic,// 7
	&uiInfo.uiDC.Assets.cursor_quigon,     // 8
	&uiInfo.uiDC.Assets.cursor_rey,        // 9
	&uiInfo.uiDC.Assets.cursor_vader,      // 10
	&uiInfo.uiDC.Assets.cursor_windu       // 11
};

// Missions (DH 2026-11-03): the host game menu's Continue JA / JO buttons (createserver.menu) test one cvar each:
// ui_missionContinueJA / JO = 0 hidden (the game type is not Missions), 1 shown greyed out (Missions, no save yet),
// 2 shown and usable (Missions and missions/<campaign>.sav exists: ui_missionSaveJA / JO, uiScript missionSaves).
// Set every frame the value changes, so it follows the game type selector.
static void UI_MissionContinueCvars(void)
{
	static const char* campaigns[2][2] = { { "ui_missionSaveJA", "ui_missionContinueJA" },{ "ui_missionSaveJO", "ui_missionContinueJO" } };
	static int last[2] = { -1, -1 };
	const qboolean missions = ui_netGametype.integer >= 0 && ui_netGametype.integer < uiInfo.numGameTypes
		&& uiInfo.gameTypes[ui_netGametype.integer].gtEnum == GT_SINGLE_PLAYER ? qtrue : qfalse;

	for (int c = 0; c < 2; c++)
	{
		const int value = !missions ? 0 : trap->Cvar_VariableValue(campaigns[c][0]) ? 2 : 1;
		if (value != last[c])
		{
			last[c] = value;
			trap->Cvar_Set(campaigns[c][1], va("%i", value));
		}
	}
}
#define	UI_FPS_FRAMES	4

static void UI_Refresh(int realtime)
{
	static int index;
	static int previousTimes[UI_FPS_FRAMES];

	trap->G2API_SetTime(realtime, 0);
	trap->G2API_SetTime(realtime, 1);
	//ghoul2 timer must be explicitly updated during ui rendering.

	UI_MissionContinueCvars(); // (Missions: the Continue buttons)

	// the first frame after the UI starts (also after vid_restart) has no previous time: realTime is still 0 and the
	// difference would be the whole session time, which drove the menu fades far out of range (Fade); clamp the rest
	uiInfo.uiDC.frameTime = uiInfo.uiDC.realTime ? realtime - uiInfo.uiDC.realTime : 0;
	if (uiInfo.uiDC.frameTime < 0)
		uiInfo.uiDC.frameTime = 0;
	else if (uiInfo.uiDC.frameTime > 1000)
		uiInfo.uiDC.frameTime = 1000;
	uiInfo.uiDC.realTime = realtime;

	previousTimes[index % UI_FPS_FRAMES] = uiInfo.uiDC.frameTime;
	index++;
	if (index > UI_FPS_FRAMES)
	{
		// average multiple frames together to smooth changes out a bit
		int total = 0;
		for (int i = 0; i < UI_FPS_FRAMES; i++)
		{
			total += previousTimes[i];
		}
		if (!total)
		{
			total = 1;
		}
		uiInfo.uiDC.FPS = 1000.0f * UI_FPS_FRAMES / total;
	}

	UI_UpdateCvars();

	if (Menu_Count() > 0)
	{
		// paint all the menus
		Menu_PaintAll();
		// refresh server browser list
		UI_DoServerRefresh();
		// refresh server status
		UI_BuildServerStatus(qfalse);
		// refresh find player list
		UI_BuildFindPlayerList(qfalse);
	}
	// draw cursor
	UI_SetColor(NULL);

	if (Menu_Count() > 0 && (trap->Key_GetCatcher() & KEYCATCH_UI))
	{
		int index = g_cursor.integer;

		// Out of range: the Kylo cursor, like SP
		if (index < 0 || index >= (int)(sizeof(uiCursors) / sizeof(uiCursors[0])))
		{
			index = 4;
		}

		// 48x48 like SP (ui_main.cpp _UI_Refresh)
		UI_DrawHandlePic(
			(float)uiInfo.uiDC.cursorx,
			(float)uiInfo.uiDC.cursory,
			48.0f,
			48.0f,
			*uiCursors[index]
		);
	}

	if (ui_rankChange.integer)
	{
		FPMessageTime = realtime + 3000;

		if (!parsedFPMessage[0] /*&& uiMaxRank > ui_rankChange.integer*/)
		{
			const char* printMessage = UI_GetStringEdString("MD_MP_INGAME", "SET_NEW_RANK");

			int i = 0;
			int p = 0;
			int linecount = 0;

			while (printMessage[i] && p < 1024)
			{
				parsedFPMessage[p] = printMessage[i];
				p++;
				i++;
				linecount++;

				if (linecount > 64 && printMessage[i] == ' ')
				{
					parsedFPMessage[p] = '\n';
					p++;
					linecount = 0;
				}
			}
			parsedFPMessage[p] = '\0';
		}

		uiMaxRank = ui_rankChange.integer;
		uiForceRank = uiMaxRank;

		//Use BG_LegalizedForcePowers and transfer the result into the UI force settings
		UI_ReadLegalForce();

		if (ui_freeSaber.integer && uiForcePowersRank[FP_SABER_OFFENSE] < 1)
		{
			uiForcePowersRank[FP_SABER_OFFENSE] = 1;
		}
		if (ui_freeSaber.integer && uiForcePowersRank[FP_SABER_DEFENSE] < 1)
		{
			uiForcePowersRank[FP_SABER_DEFENSE] = 1;
		}
		trap->Cvar_Set("ui_rankChange", "0");

		//remember to update the force power count after changing the max rank
		UpdateForceUsed();
	}

	if (ui_freeSaber.integer)
	{
		bgForcePowerCost[FP_SABER_OFFENSE][FORCE_LEVEL_1] = 0;
		bgForcePowerCost[FP_SABER_DEFENSE][FORCE_LEVEL_1] = 0;
	}
	else
	{
		bgForcePowerCost[FP_SABER_OFFENSE][FORCE_LEVEL_1] = 1;
		bgForcePowerCost[FP_SABER_DEFENSE][FORCE_LEVEL_1] = 1;
	}
}
#endif

/*
=================
UI_KeyEvent
=================
*/
// A game controller works the menus like a mouse and keyboard: a stick moves the pointer (IN_GamepadMenuPointer),
// A clicks, X is the right mouse button, B and Start go back (Escape), Y is Enter, the D-pad is the arrow keys
// and the shoulder buttons scroll like the mouse wheel.
// Not while the controls menu waits for a key to bind: it needs the real button.
static int UI_GamepadMenuKey(const int key)
{
	if (Display_KeyBindPending())
	{
		return key;
	}

	const int settings = Settings_GamepadKey(Menu_GetFocused(), key); // the settings pages: A on a row, the shoulder buttons
	if (settings)
	{
		return settings;
	}

	switch (key)
	{
	case A_PAD0_A: return A_MOUSE1;
	case A_PAD0_X: return A_MOUSE2;
	case A_PAD0_B:
	case A_PAD0_START: return A_ESCAPE;
	case A_PAD0_Y: return A_ENTER;
	case A_PAD0_DPAD_UP: return A_CURSOR_UP;
	case A_PAD0_DPAD_DOWN: return A_CURSOR_DOWN;
	case A_PAD0_DPAD_LEFT: return A_CURSOR_LEFT;
	case A_PAD0_DPAD_RIGHT: return A_CURSOR_RIGHT;
	case A_PAD0_LEFTSHOULDER: return A_MWHEELUP;
	case A_PAD0_RIGHTSHOULDER: return A_MWHEELDOWN;
	default: return key;
	}
}

#ifdef SP_GAME
void _UI_KeyEvent(const int pressed_key, const qboolean down)
{
	const int key = UI_GamepadMenuKey(pressed_key);

	if (down && UI_Pazaak_ChallengeKey(key))
	{
#else
static void UI_KeyEvent(int key, qboolean down)
{
	if (UI_DatapadKey(key, down))
	{
#endif
		return; // the pazaak challenge question: escape / N = no, Y = yes
	}

#ifndef SP_GAME
	key = UI_GamepadMenuKey(key);
#endif

	if (key == A_ESCAPE && down && UI_Pazaak_Active())
	{
		UI_Pazaak_OnEsc(); // the Pazaak board asks to forfeit or quit instead of closing
		return;
	}

	if (Menu_Count() > 0)
	{
		menuDef_t* menu = Menu_GetFocused();
		if (menu)
		{
#ifdef SP_GAME
			if (key == A_ESCAPE && down && !Menus_AnyFullScreenVisible() && !(menu->window.flags & WINDOW_IGNORE_ESCAPE))
			{
#else
			if (key == A_ESCAPE && down && !Menus_AnyFullScreenVisible())
			{
#endif
				Menus_CloseAll();
			}
			else
			{
				Menu_HandleKey(menu, key, down);
			}
		}
		else
		{
#ifdef SP_GAME
			trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
			trap_Key_ClearStates();
			Cvar_Set("cl_paused", "0");
#else
			trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_UI);
			trap->Key_ClearStates();
			trap->Cvar_Set("cl_paused", "0");
#endif
		}
	}
}

void UI_Report(void)
{
	String_Report();
}

#ifdef SP_GAME
/*
=================
UI_DataPadMenu
=================
*/
void UI_DataPadMenu()
{
	Menus_CloseByName("mainhud");

	const int newForcePower = static_cast<int>(trap_Cvar_VariableValue("cg_updatedDataPadForcePower1"));
	const int newObjective = static_cast<int>(trap_Cvar_VariableValue("cg_updatedDataPadObjective"));

	if (newForcePower)
	{
		Menus_ActivateByName("datapadForcePowersMenu");
	}
	else if (newObjective)
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	else
	{
		Menus_ActivateByName("datapadMissionMenu");
	}
	ui.Key_SetCatcher(KEYCATCH_UI);
}

/*
=================
UI_InGameMenu
=================
*/
void UI_InGameMenu(const char* menuID)
{
	if (com_outcast && com_outcast->integer == 1) // JKO: grab the game view (before the menu covers it) for the save game screenshot
	{
		ui.PrecacheScreenshot();
	}
	Menus_CloseByName("mainhud");

	if (menuID)
	{
		Menus_ActivateByName(menuID);
	}
	else
	{
		Menus_ActivateByName("ingameMainMenu");
	}
	ui.Key_SetCatcher(KEYCATCH_UI);
}

qboolean _UI_IsFullscreen()
{
	return Menus_AnyFullScreenVisible();
}

/*
=======================================================================

MAIN MENU

=======================================================================
*/

/*
===============
UI_MainMenu

The main menu only comes up when not in a game,
so make sure that the attract loop server is down
and that local cinematics are killed
===============
*/
void UI_MainMenu()
{
	char buf[256];
	ui.Cvar_Set("sv_killserver", "1"); // let the demo server know it should shut down

	ui.Key_SetCatcher(KEYCATCH_UI);

	const menuDef_t* m = Menus_ActivateByName("mainMenu");
	if (!m)
	{
		//wha? try again
		UI_LoadMenus("ui/menus.txt", qfalse);
	}
	ui_mainMenuOpened = qtrue; // the menu's onOpen ("uiScript mdUpdate") has set md_update
	UI_EnforceUpdateSettings();
	ui.Cvar_VariableStringBuffer("com_errorMessage", buf, sizeof buf);
	if (strlen(buf))
	{
		Menus_ActivateByName("error_popmenu");
	}
}

int SCREENSHOT_TOTAL = 8;
int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;

static char* UI_GetCurrentLevelshot()
{
	const int time = Sys_Milliseconds();
#else
static char* UI_GetCurrentLevelshot(void)
{
	const int time = trap->Milliseconds();
#endif

	if (SCREENSHOT_NEXT_UPDATE_TIME < time)
	{
#ifdef SP_GAME
		SCREENSHOT_NEXT_UPDATE_TIME = time + 5000;
		SCREENSHOT_CHOICE = Q_irand(0, SCREENSHOT_TOTAL);
#else
		if (SCREENSHOT_TOTAL < 0)
		{
			// Count and register them...
			SCREENSHOT_TOTAL = 0;

			while (1)
			{
				char screenShot[128] = { 0 };

				strcpy(screenShot, va("menu/art/unknownmap%i", SCREENSHOT_TOTAL));

				if (!trap->R_RegisterShaderNoMip(screenShot))
				{
					// Found the last one...
					break;
				}

				SCREENSHOT_TOTAL++;
			}

			SCREENSHOT_TOTAL--;
		}

		SCREENSHOT_NEXT_UPDATE_TIME = time + 2500;
		SCREENSHOT_CHOICE++;

		if (SCREENSHOT_CHOICE > SCREENSHOT_TOTAL) SCREENSHOT_CHOICE = 0;
#endif
	}

	return va("menu/art/unknownmap%i", SCREENSHOT_CHOICE);
}

#ifdef SP_GAME
/*
=================
Menu_Cache
=================
*/
void Menu_Cache()
{
	uis.cursor = ui.R_RegisterShaderNoMip("menu/new/crosshairb");
	// Common menu graphics
	uis.whiteShader = ui.R_RegisterShader("white");
	uis.menuBackShader = ui.R_RegisterShaderNoMip(va("menu/art/unknownmap%d", Q_irand(0, SCREENSHOT_TOTAL)));
}

/*
=================
UI_UpdateVideoSetup

Copies the temporary user interface version of the video cvars into
their real counterparts.  This is to create a interface which allows
you to discard your changes if you did something you didnt want
=================
*/
void UI_UpdateVideoSetup()
{
	Cvar_Set("r_mode", Cvar_VariableString("ui_r_mode"));
	Cvar_Set("r_fullscreen", Cvar_VariableString("ui_r_fullscreen"));
	Cvar_Set("r_colorbits", Cvar_VariableString("ui_r_colorbits"));
	Cvar_Set("r_lodbias", Cvar_VariableString("ui_r_lodbias"));
	Cvar_Set("r_picmip", Cvar_VariableString("ui_r_picmip"));
	Cvar_Set("r_texturebits", Cvar_VariableString("ui_r_texturebits"));
	Cvar_Set("r_texturemode", Cvar_VariableString("ui_r_texturemode"));
	Cvar_Set("r_detailtextures", Cvar_VariableString("ui_r_detailtextures"));
	Cvar_Set("r_ext_compress_textures", Cvar_VariableString("ui_r_ext_compress_textures"));
	Cvar_Set("r_depthbits", Cvar_VariableString("ui_r_depthbits"));
	Cvar_Set("r_subdivisions", Cvar_VariableString("ui_r_subdivisions"));
	Cvar_Set("r_fastSky", Cvar_VariableString("ui_r_fastSky"));
	Cvar_Set("r_inGameVideo", Cvar_VariableString("ui_r_inGameVideo"));
	Cvar_Set("r_allowExtensions", Cvar_VariableString("ui_r_allowExtensions"));
	Cvar_Set("cg_shadows", Cvar_VariableString("ui_cg_shadows"));
	Cvar_Set("ui_r_modified", "0");

	Cbuf_ExecuteText(EXEC_APPEND, "vid_restart;");
}

/*
=================
UI_GetVideoSetup

Retrieves the current actual video settings into the temporary user
interface versions of the cvars.
=================
*/
void UI_GetVideoSetup()
{
	Cvar_Register(nullptr, "ui_r_glCustom", "4", CVAR_ARCHIVE);

	// Make sure the cvars are registered as read only.
	Cvar_Register(nullptr, "ui_r_mode", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_fullscreen", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_colorbits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_lodbias", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_picmip", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_texturebits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_texturemode", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_detailtextures", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_ext_compress_textures", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_depthbits", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_subdivisions", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_fastSky", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_inGameVideo", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_allowExtensions", "0", CVAR_ROM);
	Cvar_Register(nullptr, "ui_cg_shadows", "1", CVAR_ROM);
	Cvar_Register(nullptr, "ui_r_modified", "0", CVAR_ROM);

	// Copy over the real video cvars into their temporary counterparts
	Cvar_Set("ui_r_mode", Cvar_VariableString("r_mode"));
	Cvar_Set("ui_r_colorbits", Cvar_VariableString("r_colorbits"));
	Cvar_Set("ui_r_fullscreen", Cvar_VariableString("r_fullscreen"));
	Cvar_Set("ui_r_lodbias", Cvar_VariableString("r_lodbias"));
	Cvar_Set("ui_r_picmip", Cvar_VariableString("r_picmip"));
	Cvar_Set("ui_r_texturebits", Cvar_VariableString("r_texturebits"));
	Cvar_Set("ui_r_texturemode", Cvar_VariableString("r_texturemode"));
	Cvar_Set("ui_r_detailtextures", Cvar_VariableString("r_detailtextures"));
	Cvar_Set("ui_r_ext_compress_textures", Cvar_VariableString("r_ext_compress_textures"));
	Cvar_Set("ui_r_depthbits", Cvar_VariableString("r_depthbits"));
	Cvar_Set("ui_r_subdivisions", Cvar_VariableString("r_subdivisions"));
	Cvar_Set("ui_r_fastSky", Cvar_VariableString("r_fastSky"));
	Cvar_Set("ui_r_inGameVideo", Cvar_VariableString("r_inGameVideo"));
	Cvar_Set("ui_r_allowExtensions", Cvar_VariableString("r_allowExtensions"));
	Cvar_Set("ui_cg_shadows", Cvar_VariableString("cg_shadows"));
	Cvar_Set("ui_r_modified", "0");
}

static void UI_SetSexandSoundForModel(const char* char_model)
{
	int f = 0;
	char soundpath[MAX_QPATH]{};
	qboolean isFemale = qfalse;

	int i = ui.FS_FOpenFile(va("models/players/%s/sounds.cfg", char_model), &f, FS_READ);
	if (!f)
	{
		//no?  oh bother.
		Cvar_Reset("snd");
		Cvar_Reset("sex");
		return;
	}

	soundpath[0] = 0;

	ui.FS_Read(&soundpath, i, f);

	while (i >= 0 && soundpath[i] != '\n')
	{
		if (soundpath[i] == 'f')
		{
			isFemale = qtrue;
			soundpath[i] = 0;
		}

		i--;
	}

	i = 0;

	while (soundpath[i] && soundpath[i] != '\r' && soundpath[i] != '\n')
	{
		i++;
	}
	soundpath[i] = 0;

	ui.FS_FCloseFile(f);

	Cvar_Set("snd", soundpath);
	if (isFemale)
	{
		Cvar_Set("sex", "f");
	}
	else
	{
		Cvar_Set("sex", "m");
	}
}

static void UI_UpdateCharacterCvars()
{
	const char* char_model = Cvar_VariableString("ui_char_model");
	UI_SetSexandSoundForModel(char_model);
	Cvar_Set("g_char_model", char_model);
	Cvar_Set("g_char_skin_head", Cvar_VariableString("ui_char_skin_head"));
	Cvar_Set("g_char_skin_torso", Cvar_VariableString("ui_char_skin_torso"));
	Cvar_Set("g_char_skin_legs", Cvar_VariableString("ui_char_skin_legs"));
	Cvar_Set("g_char_color_red", Cvar_VariableString("ui_char_color_red"));
	Cvar_Set("g_char_color_green", Cvar_VariableString("ui_char_color_green"));
	Cvar_Set("g_char_color_blue", Cvar_VariableString("ui_char_color_blue"));
}

static void UI_GetCharacterCvars()
{
	Cvar_Set("ui_char_skin_head", Cvar_VariableString("g_char_skin_head"));
	Cvar_Set("ui_char_skin_torso", Cvar_VariableString("g_char_skin_torso"));
	Cvar_Set("ui_char_skin_legs", Cvar_VariableString("g_char_skin_legs"));
	Cvar_Set("ui_char_color_red", Cvar_VariableString("g_char_color_red"));
	Cvar_Set("ui_char_color_green", Cvar_VariableString("g_char_color_green"));
	Cvar_Set("ui_char_color_blue", Cvar_VariableString("g_char_color_blue"));

	const char* model = Cvar_VariableString("g_char_model");
	Cvar_Set("ui_char_model", model);

	for (int i = 0; i < uiInfo.playerSpeciesCount; i++)
	{
		if (!Q_stricmp(model, uiInfo.playerSpecies[i].Name))
		{
			uiInfo.playerSpeciesIndex = i;
		}
	}
}

extern saber_colors_t TranslateSaberColor(const char* name);

static void UI_UpdateSaberCvars()
{
	if (!Cvar_VariableIntegerValue("g_NPCsaber") && !Cvar_VariableIntegerValue("g_NPCsabertwo"))
	{
		Cvar_Set("g_saber_type", Cvar_VariableString("ui_saber_type"));
		Cvar_Set("g_saber", Cvar_VariableString("ui_saber"));
		Cvar_Set("g_saber2", Cvar_VariableString("ui_saber2"));
		Cvar_Set("g_saber_color", Cvar_VariableString("ui_saber_color"));
		Cvar_Set("g_saber2_color", Cvar_VariableString("ui_saber2_color"));
#ifdef NEW_FEEDER_V9
		Cvar_Set("ui_saber_type_md", Cvar_VariableString("ui_saber_type"));
		Cvar_Set("ui_saber_md", Cvar_VariableString("ui_saber"));
		Cvar_Set("ui_saber2_md", Cvar_VariableString("ui_saber2"));
		Cvar_Set("ui_saber_color_md", Cvar_VariableString("ui_saber_color"));
		Cvar_Set("ui_saber2_color_md", Cvar_VariableString("ui_saber2_color"));
#endif
	}
	else
	{
		Cvar_Set("g_NPCsaber", Cvar_VariableString("ui_npc_saber"));
		Cvar_Set("g_NPCsabertwo", Cvar_VariableString("ui_npc_sabertwo"));

		Cvar_Set("g_NPCsabercolor", Cvar_VariableString("ui_npc_sabercolor"));
		Cvar_Set("g_NPCsabertwocolor", Cvar_VariableString("ui_npc_sabertwocolor"));
	}

	// SJE: only a colour the menu really set (an empty one, as in a fresh profile, came out as custom RGB black "x000000":
	// the first drawn saber was a white core without colour or glow)
	if (Cvar_VariableString("ui_saber_color")[0] && TranslateSaberColor(Cvar_VariableString("ui_saber_color")) >= SABER_RGB)
	{
		char rgbColor[8];
		Com_sprintf(rgbColor, 8, "x%02x%02x%02x", Cvar_VariableIntegerValue("ui_rgb_saber_red"),
			Cvar_VariableIntegerValue("ui_rgb_saber_green"),
			Cvar_VariableIntegerValue("ui_rgb_saber_blue"));
		if (!Cvar_VariableIntegerValue("g_NPCsaber") && !Cvar_VariableIntegerValue("g_NPCsabertwo"))
		{
			Cvar_Set("g_saber_color", rgbColor);
		}
		else
		{
			Cvar_Set("g_NPCsabercolor", rgbColor);
		}
	}

	if (Cvar_VariableString("ui_saber2_color")[0] && TranslateSaberColor(Cvar_VariableString("ui_saber2_color")) >= SABER_RGB)
	{
		char rgbColor[8];
		Com_sprintf(rgbColor, 8, "x%02x%02x%02x", Cvar_VariableIntegerValue("ui_rgb_saber2_red"),
			Cvar_VariableIntegerValue("ui_rgb_saber2_green"),
			Cvar_VariableIntegerValue("ui_rgb_saber2_blue"));
		if (!Cvar_VariableIntegerValue("g_NPCsaber") && !Cvar_VariableIntegerValue("g_NPCsabertwo"))
		{
			Cvar_Set("g_saber2_color", rgbColor);
		}
		else
		{
			Cvar_Set("g_NPCsabertwocolor", rgbColor);
		}
	}
}

static void UI_UpdateFightingStyleChoices()
{
	//
	if (!Q_stricmp("staff", Cvar_VariableString("ui_saber_type")))
	{
		Cvar_Set("ui_fightingstylesallowed", "0");
		Cvar_Set("ui_newfightingstyle", "4"); // SS_STAFF
	}
	else if (!Q_stricmp("dual", Cvar_VariableString("ui_saber_type")))
	{
		Cvar_Set("ui_fightingstylesallowed", "0");
		Cvar_Set("ui_newfightingstyle", "3"); // SS_DUAL
	}
	else
	{
		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (cl && cl->gentity && cl->gentity->client)
		{
			const playerState_t* pState = cl->gentity->client;

			// Knows Fast style?
			if (pState->saberStylesKnown & 1 << SS_FAST)
			{
				// And Medium?
				if (pState->saberStylesKnown & 1 << SS_MEDIUM)
				{
					Cvar_Set("ui_fightingstylesallowed", "6"); // Has FAST and MEDIUM, so can only choose STRONG
					Cvar_Set("ui_newfightingstyle", "2"); // STRONG
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "1"); // Has FAST, so can choose from MEDIUM and STRONG
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
			}
			// Knows Medium style?
			else if (pState->saberStylesKnown & 1 << SS_MEDIUM)
			{
				// And Strong?
				if (pState->saberStylesKnown & 1 << SS_STRONG)
				{
					Cvar_Set("ui_fightingstylesallowed", "4"); // Has MEDIUM and STRONG, so can only choose FAST
					Cvar_Set("ui_newfightingstyle", "0"); // FAST
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "2"); // Has MEDIUM, so can choose from FAST and STRONG
					Cvar_Set("ui_newfightingstyle", "0"); // FAST
				}
			}
			// Knows Strong style?
			else if (pState->saberStylesKnown & 1 << SS_STRONG)
			{
				// And Fast
				if (pState->saberStylesKnown & 1 << SS_FAST)
				{
					Cvar_Set("ui_fightingstylesallowed", "5"); // Has STRONG and FAST, so can only take MEDIUM
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
				else
				{
					Cvar_Set("ui_fightingstylesallowed", "3"); // Has STRONG, so can choose from FAST and MEDIUM
					Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
				}
			}
			else // They have nothing, which should not happen
			{
				Cvar_Set("ui_currentfightingstyle", "1"); // Default MEDIUM
				Cvar_Set("ui_newfightingstyle", "0"); // FAST??
				Cvar_Set("ui_fightingstylesallowed", "0"); // Default to no new styles allowed
			}

			// Determine current style
			if (pState->saberAnimLevel == SS_FAST)
			{
				Cvar_Set("ui_currentfightingstyle", "0"); // FAST
			}
			else if (pState->saberAnimLevel == SS_STRONG)
			{
				Cvar_Set("ui_currentfightingstyle", "2"); // STRONG
			}
			else
			{
				Cvar_Set("ui_currentfightingstyle", "1"); // default MEDIUM
			}
		}
		else // No client so this must be first time
		{
			Cvar_Set("ui_currentfightingstyle", "1"); // Default to MEDIUM
			Cvar_Set("ui_fightingstylesallowed", "0"); // Default to no new styles allowed
			Cvar_Set("ui_newfightingstyle", "1"); // MEDIUM
		}
	}
}

constexpr auto MAX_POWER_ENUMS = 26;

using powerEnum_t = struct
{
	const char* title;
	short powerEnum;
};

static powerEnum_t powerEnums[MAX_POWER_ENUMS] =
{
	{ "absorb", FP_ABSORB },

	{ "heal", FP_HEAL },
	{ "mindtrick", FP_TELEPATHY },

	{ "protect", FP_PROTECT },
	{ "stasis", FP_STASIS },

	// Core powers
	{ "jump", FP_LEVITATION },
	{ "pull", FP_PULL },
	{ "push", FP_PUSH },

	{ "sense", FP_SEE },

	{ "speed", FP_SPEED },
	{ "sabdef", FP_SABER_DEFENSE },
	{ "saboff", FP_SABER_OFFENSE },
	{ "sabthrow", FP_SABERTHROW },

	// Dark powers
	{ "drain", FP_DRAIN },

	{ "grip", FP_GRIP },
	{ "lightning", FP_LIGHTNING },

	{ "rage", FP_RAGE },
	{ "destruction", FP_DESTRUCTION },

	{ "grasp", FP_GRASP },
	{ "repulse", FP_REPULSE },
	{ "strike", FP_LIGHTNING_STRIKE },
	{ "fear", FP_FEAR },
	{ "deadlysight", FP_DEADLYSIGHT },
	{ "projection", FP_PROJECTION },
	{ "blast", FP_BLAST },
	{ "darkstasis", FP_DARK_STASIS },
};

// Find the index to the Force Power in powerEnum array
static qboolean UI_GetForcePowerIndex(const char* forceName, short* forcePowerI)
{
	// Find a match for the forceName passed in
	for (int i = 0; i < MAX_POWER_ENUMS; i++)
	{
		if (!Q_stricmp(forceName, powerEnums[i].title))
		{
			*forcePowerI = i;
			return qtrue;
		}
	}

	*forcePowerI = FP_UPDATED_NONE; // Didn't find it

	return qfalse;
}

// Set the fields for the allocation of force powers (Used by Force Power Allocation screen)
static void UI_InitAllocForcePowers(const char* forceName)
{
	short forcePowerI = 0;
	int forcelevel = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE: this UIScript can be called outside the running game now, so handle that case
	// by getting info frim UIInfo instead of PlayerState
	if (cl && cl->gentity && cl->gentity->client)
	{
		const playerState_t* pState = cl->gentity->client;
		forcelevel = pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	char itemName[128];
	Com_sprintf(itemName, sizeof itemName, "%s_hexpic", powerEnums[forcePowerI].title);
	auto item = Menu_FindItemByName(menu, itemName);

	if (item)
	{
		char itemGraphic[128];
		Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d", forcelevel >= 4 ? 3 : forcelevel);
		item->window.background = ui.R_RegisterShaderNoMip(itemGraphic);

		// If maxed out on power - don't allow update
		if (forcelevel >= 3)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[forcePowerI].title);
			item = Menu_FindItemByName(menu, itemName);
			if (item)
			{
				item->action = nullptr; //you are bad, no action for you!
				item->descText = nullptr; //no desc either!
			}
		}
	}

	// Set weapons button to inactive
	UI_ForcePowerWeaponsButton(qfalse);
}

// Flip flop between being able to see the text showing the Force Point has or hasn't been allocated (Used by Force Power Allocation screen)
static void UI_SetPowerTitleText(const qboolean showAllocated)
{
	itemDef_t* item = nullptr;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (showAllocated)
	{
		// Show the text saying the force point has been allocated
		item = Menu_FindItemByName(menu, "allocated_text");
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}

		// Hide text saying the force point needs to be allocated
		item = Menu_FindItemByName(menu, "allocate_text");
		if (item)
		{
			item->window.flags &= ~WINDOW_VISIBLE;
		}
	}
	else
	{
		// Hide the text saying the force point has been allocated
		item = Menu_FindItemByName(menu, "allocated_text");
		if (item)
		{
			item->window.flags &= ~WINDOW_VISIBLE;
		}

		// Show text saying the force point needs to be allocated
		item = Menu_FindItemByName(menu, "allocate_text");
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}
}

static int UI_CountForcePowers(void)
{
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity)
	{
		const playerState_t* ps = cl->gentity->client;

		return ps->forcePowerLevel[FP_HEAL] +
			ps->forcePowerLevel[FP_TELEPATHY] +
			ps->forcePowerLevel[FP_PROTECT] +
			ps->forcePowerLevel[FP_ABSORB] +
			ps->forcePowerLevel[FP_GRIP] +
			ps->forcePowerLevel[FP_LIGHTNING] +
			ps->forcePowerLevel[FP_RAGE] +
			ps->forcePowerLevel[FP_DRAIN];
	}
	else
	{
		return uiInfo.forcePowerLevel[FP_HEAL] +
			uiInfo.forcePowerLevel[FP_TELEPATHY] +
			uiInfo.forcePowerLevel[FP_PROTECT] +
			uiInfo.forcePowerLevel[FP_ABSORB] +
			uiInfo.forcePowerLevel[FP_GRIP] +
			uiInfo.forcePowerLevel[FP_LIGHTNING] +
			uiInfo.forcePowerLevel[FP_RAGE] +
			uiInfo.forcePowerLevel[FP_DRAIN];
	}
}

//. Find weapons button and make active/inactive  (Used by Force Power Allocation screen)
static void UI_ForcePowerWeaponsButton(qboolean activeFlag)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Cheats are on so lets always let us pass
	if ((trap_Cvar_VariableValue("helpUsObi") != 0) || (UI_CountForcePowers() >= 24))
	{
		activeFlag = qtrue;
	}

	const auto item = Menu_FindItemByName(menu, "weaponbutton");
	if (item)
	{
		// Make it active
		if (activeFlag)
		{
			item->window.flags &= ~WINDOW_INACTIVE;
		}
		else
		{
			item->window.flags |= WINDOW_INACTIVE;
		}
	}
}

static void UI_ViewWeaponWheel() {
	struct WeaponIcon
	{
		const char* iconName;
		int weaponIndex;
	};
	const WeaponIcon weaponIcons[] = {
		{ "melee_icon", 14 },
		{ "saber_icon", 1 },
		{ "stun_baton_icon", 17 },
		{ "noghristick_icon", 33 },
		{ "blaster_pistol_icon", 2 },
		{ "clone_pistol_icon", 45 },
		{ "lpann14_icon", 42 },
		{ "westar_icon", 43 },
		{ "briar_icon", 18 },
		{ "dh17_icon", 37 },
		{ "blaster_icon", 3 },
		{ "a280_icon", 41 },
		{ "clone_rifle_icon", 38 },
		{ "dc15s_icon", 36 },
		{ "dc17m_icon", 39 },
		{ "e5_icon", 34 },
		{ "ee3_icon", 44 },
		{ "f11d_icon", 35 },
		{ "repeater_icon", 6 },
		{ "rotary_cannon_icon", 40 },
		{ "bowcaster_icon", 5 },
		{ "rocket_launcher_icon", 9 },
		{ "demp2_icon", 7 },
		{ "concussion_icon", 13 },
		{ "flechette_icon", 8 },
		{ "disruptor_icon", 4 },
		{ "thermal_icon", 10 },
		{ "trip_mine_icon", 11 },
		{ "det_pack_icon", 12 },
	};

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl || !cl->gentity || !cl->gentity->client)
	{
		return; // No client, get out
	}

	const playerState_t* pState = cl->gentity->client;
	const menuDef_t* menu = Menu_GetFocused();

	// the guns not carried on the body (cg_holsterHide, weapon wheel "On Person" mode) are shown tinted red
	char hide[32];
	ui.Cvar_VariableStringBuffer("cg_holsterHide", hide, sizeof hide);
	const unsigned long long hideMask = strtoull(hide, nullptr, 16);

	// Enable/disable weapon icons if in player inventory
	for (const auto& weaponIcon : weaponIcons)
	{
		const auto item = Menu_FindItemByName(menu, weaponIcon.iconName);
		if (item)
		{
			if (pState->weapons[weaponIcon.weaponIndex]) {
				item->disabled = qfalse;
				const bool hidden = weaponIcon.weaponIndex < 64 && hideMask & 1ull << weaponIcon.weaponIndex;
				item->window.foreColor[0] = 1.0f;
				item->window.foreColor[1] = hidden ? 0.4f : 1.0f;
				item->window.foreColor[2] = hidden ? 0.4f : 1.0f;
				item->window.foreColor[3] = 1.0f;
			}
			else {
				item->window.foreColor[3] = 0.4f;
				item->disabled = qtrue;
			}
		}
	}
}

static void UI_ViewForceWheel() {
	struct ForceIcon
	{
		const char* iconName;
		int forceIndex;
	};
	const ForceIcon forceIcons[] = {
		{ "absorb_icon", 0 },
		{ "heal_icon", 1 },
		{ "telepathy_icon", 2 },
		{ "protect_icon", 3 },
		{ "stasis_icon", 4 },
		{ "pull_icon", 6 },
		{ "push_icon", 7 },
		{ "sight_icon", 8 },
		{ "speed_icon", 9 },
		{ "drain_icon", 13 },
		{ "grip_icon", 14 },
		{ "lightning_icon", 15 },
		{ "rage_icon", 16 },
		{ "destruction_icon", 17 },
		{ "grasp_icon", 18 },
		{ "repulse_icon", 19 },
		{ "strike_icon", 20 },
		{ "fear_icon", 21 },
		{ "deadly_sight_icon", 22 },
		{ "projection_icon", 23 },
		{ "blast_icon", 24 },
	};

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl || !cl->gentity || !cl->gentity->client)
	{
		return; // No client, get out
	}

	const playerState_t* pState = cl->gentity->client;
	const menuDef_t* menu = Menu_GetFocused();

	// Enable/disable force icons if player has ability
	for (const auto& forceIcon : forceIcons)
	{
		const auto item = Menu_FindItemByName(menu, forceIcon.iconName);
		if (item)
		{
			if (pState->forcePowerLevel[powerEnums[forceIcon.forceIndex].powerEnum] > 0)
			{
				item->disabled = qfalse;
				item->window.foreColor[3] = 1.0f;
			}
			else {
				item->window.foreColor[3] = 0.4f;
				item->disabled = qtrue;
			}
		}
	}
}

void UI_SetItemColor(const itemDef_t * item, const char* itemname, const char* name, vec4_t color);

static void UI_SetHexPicLevel(const menuDef_t * menu, const int forcePowerI, const int powerLevel,
	const qboolean goldFlag)
{
	char itemName[128];

	// Find proper hex picture on menu
	Com_sprintf(itemName, sizeof itemName, "%s_hexpic", powerEnums[forcePowerI].title);
	auto item = Menu_FindItemByName(menu, itemName);

	// Now give it the proper hex graphic
	if (item)
	{
		char itemGraphic[128];
		if (goldFlag)
		{
			Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d_gold",
				powerLevel >= 4 ? 3 : powerLevel);
		}
		else
		{
			Com_sprintf(itemGraphic, sizeof itemGraphic, "gfx/menus/hex_pattern_%d", powerLevel >= 4 ? 3 : powerLevel);
		}

		item->window.background = ui.R_RegisterShaderNoMip(itemGraphic);

		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[forcePowerI].title);
		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			if (goldFlag)
			{
				// Change description text to tell player they can decrement the force point
				item->descText = "@MENUS_REMOVEFP";
			}
			else
			{
				// Change description text to tell player they can increment the force point
				item->descText = "@MENUS_ADDFP";
			}
		}
	}
}

void UI_SetItemVisible(const menuDef_t * menu, const char* itemname, qboolean visible);

// if this is the first time into the force power allocation screen, show the INSTRUCTION screen
static void UI_ForceHelpActive()
{
	const int tier_storyinfo = Cvar_VariableIntegerValue("tier_storyinfo");

	// First time, show instructions
	if (tier_storyinfo == 1)
	{
		Menus_ActivateByName("ingameForceHelp");
	}
}

// Set the force levels depending on the level chosen
static void UI_DemoSetForceLevels()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	char buffer[MAX_STRING_CHARS];

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	const playerState_t* pState = nullptr;
	if (cl)
	{
		pState = cl->gentity->client;
	}

	ui.Cvar_VariableStringBuffer("ui_demo_level", buffer, sizeof buffer);
	if (Q_stricmp(buffer, "t1_sour") == 0)
	{
		// NOTE : always set the uiInfo powers
		// level 1 in all core powers
		uiInfo.forcePowerLevel[FP_LEVITATION] = 1;
		uiInfo.forcePowerLevel[FP_SPEED] = 1;
		uiInfo.forcePowerLevel[FP_PUSH] = 1;
		uiInfo.forcePowerLevel[FP_PULL] = 1;
		uiInfo.forcePowerLevel[FP_SEE] = 1;
		uiInfo.forcePowerLevel[FP_SABER_OFFENSE] = 1;
		uiInfo.forcePowerLevel[FP_SABER_DEFENSE] = 1;
		uiInfo.forcePowerLevel[FP_SABERTHROW] = 1;
		// plus these extras
		uiInfo.forcePowerLevel[FP_HEAL] = 1;
		uiInfo.forcePowerLevel[FP_TELEPATHY] = 1;
		uiInfo.forcePowerLevel[FP_GRIP] = 1;

		// and set the rest to zero
		uiInfo.forcePowerLevel[FP_ABSORB] = 0;
		uiInfo.forcePowerLevel[FP_PROTECT] = 0;
		uiInfo.forcePowerLevel[FP_DRAIN] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING] = 0;
		uiInfo.forcePowerLevel[FP_RAGE] = 0;

		uiInfo.forcePowerLevel[FP_DESTRUCTION] = 0;
		uiInfo.forcePowerLevel[FP_STASIS] = 0;

		uiInfo.forcePowerLevel[FP_GRASP] = 0;
		uiInfo.forcePowerLevel[FP_REPULSE] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = 0;
		uiInfo.forcePowerLevel[FP_FEAR] = 0;
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = 0;
		uiInfo.forcePowerLevel[FP_BLAST] = 0;
		uiInfo.forcePowerLevel[FP_PROJECTION] = 0;
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = 0;
	}
	else
	{
		// level 3 in all core powers
		uiInfo.forcePowerLevel[FP_LEVITATION] = 3;
		uiInfo.forcePowerLevel[FP_SPEED] = 3;
		uiInfo.forcePowerLevel[FP_PUSH] = 3;
		uiInfo.forcePowerLevel[FP_PULL] = 3;
		uiInfo.forcePowerLevel[FP_SEE] = 3;
		uiInfo.forcePowerLevel[FP_SABER_OFFENSE] = 3;
		uiInfo.forcePowerLevel[FP_SABER_DEFENSE] = 3;
		uiInfo.forcePowerLevel[FP_SABERTHROW] = 3;

		// plus these extras
		uiInfo.forcePowerLevel[FP_HEAL] = 1;
		uiInfo.forcePowerLevel[FP_TELEPATHY] = 1;
		uiInfo.forcePowerLevel[FP_GRIP] = 2;
		uiInfo.forcePowerLevel[FP_LIGHTNING] = 1;
		uiInfo.forcePowerLevel[FP_PROTECT] = 1;

		// and set the rest to zero

		uiInfo.forcePowerLevel[FP_ABSORB] = 0;
		uiInfo.forcePowerLevel[FP_DRAIN] = 0;
		uiInfo.forcePowerLevel[FP_RAGE] = 0;

		uiInfo.forcePowerLevel[FP_DESTRUCTION] = 0;
		uiInfo.forcePowerLevel[FP_STASIS] = 0;

		uiInfo.forcePowerLevel[FP_GRASP] = 0;
		uiInfo.forcePowerLevel[FP_REPULSE] = 0;
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = 0;
		uiInfo.forcePowerLevel[FP_FEAR] = 0;
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = 0;
		uiInfo.forcePowerLevel[FP_BLAST] = 0;
		uiInfo.forcePowerLevel[FP_PROJECTION] = 0;
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = 0;
	}

	if (pState)
	{
		//i am carrying over from a previous level, so get the increased power! (non-core only)
		uiInfo.forcePowerLevel[FP_ABSORB] = Q_max(pState->forcePowerLevel[FP_ABSORB], uiInfo.forcePowerLevel[FP_ABSORB]);
		uiInfo.forcePowerLevel[FP_HEAL] = Q_max(pState->forcePowerLevel[FP_HEAL], uiInfo.forcePowerLevel[FP_HEAL]);
		uiInfo.forcePowerLevel[FP_TELEPATHY] = Q_max(pState->forcePowerLevel[FP_TELEPATHY], uiInfo.forcePowerLevel[FP_TELEPATHY]);
		uiInfo.forcePowerLevel[FP_PROTECT] = Q_max(pState->forcePowerLevel[FP_PROTECT], uiInfo.forcePowerLevel[FP_PROTECT]);
		uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE] = Q_max(pState->forcePowerLevel[FP_LIGHTNING_STRIKE], uiInfo.forcePowerLevel[FP_LIGHTNING_STRIKE]);
		uiInfo.forcePowerLevel[FP_PROJECTION] = Q_max(pState->forcePowerLevel[FP_PROJECTION], uiInfo.forcePowerLevel[FP_PROJECTION]);
		uiInfo.forcePowerLevel[FP_BLAST] = Q_max(pState->forcePowerLevel[FP_BLAST], uiInfo.forcePowerLevel[FP_BLAST]);
		uiInfo.forcePowerLevel[FP_REPULSE] = Q_max(pState->forcePowerLevel[FP_REPULSE], uiInfo.forcePowerLevel[FP_REPULSE]);

		uiInfo.forcePowerLevel[FP_DRAIN] = Q_max(pState->forcePowerLevel[FP_DRAIN], uiInfo.forcePowerLevel[FP_DRAIN]);
		uiInfo.forcePowerLevel[FP_RAGE] = Q_max(pState->forcePowerLevel[FP_RAGE], uiInfo.forcePowerLevel[FP_RAGE]);
		uiInfo.forcePowerLevel[FP_GRIP] = Q_max(pState->forcePowerLevel[FP_GRIP], uiInfo.forcePowerLevel[FP_GRIP]);
		uiInfo.forcePowerLevel[FP_LIGHTNING] = Q_max(pState->forcePowerLevel[FP_LIGHTNING], uiInfo.forcePowerLevel[FP_LIGHTNING]);
		uiInfo.forcePowerLevel[FP_DESTRUCTION] = Q_max(pState->forcePowerLevel[FP_DESTRUCTION], uiInfo.forcePowerLevel[FP_DESTRUCTION]);
		uiInfo.forcePowerLevel[FP_STASIS] = Q_max(pState->forcePowerLevel[FP_STASIS], uiInfo.forcePowerLevel[FP_STASIS]);
		uiInfo.forcePowerLevel[FP_DEADLYSIGHT] = Q_max(pState->forcePowerLevel[FP_DEADLYSIGHT], uiInfo.forcePowerLevel[FP_DEADLYSIGHT]);
		uiInfo.forcePowerLevel[FP_FEAR] = Q_max(pState->forcePowerLevel[FP_FEAR], uiInfo.forcePowerLevel[FP_FEAR]);
		uiInfo.forcePowerLevel[FP_GRASP] = Q_max(pState->forcePowerLevel[FP_GRASP], uiInfo.forcePowerLevel[FP_GRASP]);
		uiInfo.forcePowerLevel[FP_DARK_STASIS] = Q_max(pState->forcePowerLevel[FP_DARK_STASIS], uiInfo.forcePowerLevel[FP_DARK_STASIS]);
	}
}

// record the force levels into a cvar so when restoring player from map transition
// the force levels are set up correctly
static void UI_RecordForceLevels()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	auto s2 = "";
	for (const int i : uiInfo.forcePowerLevel)
	{
		s2 = va("%s %i", s2, i);
	}
	Cvar_Set("demo_playerfplvl", s2);
}

// record the weapons into a cvar so when restoring player from map transition
// the force levels are set up correctly
static void UI_RecordWeapons()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	int wpns = 0;
	// always add blaster and saber
	wpns |= 1 << WP_SABER;
	wpns |= 1 << WP_BLASTER_PISTOL;
	wpns |= 1 << uiInfo.selectedWeapon1;
	wpns |= 1 << uiInfo.selectedWeapon2;
	wpns |= 1 << uiInfo.selectedThrowWeapon;
	wpns |= 1 << uiInfo.selectedPistolWeapon;
	const char* s2 = va("%i", wpns);

	Cvar_Set("demo_playerwpns", s2);
}

// Shut down the help screen in the force power allocation screen
static void UI_ShutdownForceHelp()
{
	char itemName[128];
	itemDef_t* item = nullptr;
	vec4_t color = { 0.65f, 0.65f, 0.65f, 1.0f };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Not in upgrade mode so turn on all the force buttons, the big forceicon and description text
	if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
	{
		// We just decremented a field so turn all buttons back on
		// Make it so all  buttons can be clicked
		for (const auto& powerEnum : powerEnums)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnum.title);

			UI_SetItemVisible(menu, itemName, qtrue);
		}

		UI_SetItemVisible(menu, "force_icon", qtrue);
		UI_SetItemVisible(menu, "force_desc", qtrue);
		UI_SetItemVisible(menu, "leveltext", qtrue);

		// Set focus on the top left button
		item = Menu_FindItemByName(menu, "absorb_fbutton");
		item->window.flags |= WINDOW_HASFOCUS;

		if (item->onFocus)
		{
			Item_RunScript(item, item->onFocus);
		}
	}
	// In upgrade mode so just turn the deallocate button on
	else
	{
		UI_SetItemVisible(menu, "force_icon", qtrue);
		UI_SetItemVisible(menu, "force_desc", qtrue);
		UI_SetItemVisible(menu, "deallocate_fbutton", qtrue);

		item = Menu_FindItemByName(menu, va("%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title));
		if (item)
		{
			item->window.flags |= WINDOW_HASFOCUS;
		}

		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (!cl || !cl->gentity || !cl->gentity->client) // No client, get out
		{
			return;
		}

		const playerState_t* pState = cl->gentity->client;

		if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
		{
			return;
		}

		// Update level description
		Com_sprintf(
			itemName,
			sizeof itemName,
			"%s_level%ddesc",
			powerEnums[uiInfo.forcePowerUpdated].title,
			pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]
		);

		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}

	// If one was a chosen force power, high light it again.
	if (uiInfo.forcePowerUpdated > FP_UPDATED_NONE)
	{
		char itemhexName[128];
		char itemiconName[128];
		vec4_t color2 = { 1.0f, 1.0f, 1.0f, 1.0f };

		Com_sprintf(itemhexName, sizeof itemhexName, "%s_hexpic", powerEnums[uiInfo.forcePowerUpdated].title);
		Com_sprintf(itemiconName, sizeof itemiconName, "%s_iconpic", powerEnums[uiInfo.forcePowerUpdated].title);

		UI_SetItemColor(item, itemhexName, "forecolor", color2);
		UI_SetItemColor(item, itemiconName, "forecolor", color2);
	}
	else
	{
		// Un-grey-out all icons
		UI_SetItemColor(item, "hexpic", "forecolor", color);
		UI_SetItemColor(item, "iconpic", "forecolor", color);
	}
}

// Decrement force power level (Used by Force Power Allocation screen)
static void UI_DecrementCurrentForcePower()
{
	itemDef_t* item = nullptr;
	vec4_t color = { 0.65f, 0.65f, 0.65f, 1.0f };

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	playerState_t* pState = nullptr;
	int forcelevel = 0;

	if (cl)
	{
		pState = cl->gentity->client;
		forcelevel = pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
	}

	if (uiInfo.forcePowerUpdated == FP_UPDATED_NONE)
	{
		return;
	}

	DC->startLocalSound(uiInfo.uiDC.Assets.forceUnchosenSound, CHAN_AUTO);

	if (forcelevel > 0)
	{
		if (pState)
		{
			pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--; // Decrement it
			forcelevel = pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
			// Turn off power if level is 0
			if (pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum] < 1)
			{
				pState->forcePowersKnown &= ~(1 << powerEnums[uiInfo.forcePowerUpdated].powerEnum);
			}
		}
		else
		{
			uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--; // Decrement it
			forcelevel = uiInfo.forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum];
		}
	}

	UI_SetHexPicLevel(menu, uiInfo.forcePowerUpdated, forcelevel, qfalse);

	UI_ShowForceLevelDesc(powerEnums[uiInfo.forcePowerUpdated].title);

	// We just decremented a field so turn all buttons back on
	// Make it so all  buttons can be clicked
	for (const auto& powerEnum : powerEnums)
	{
		char itemName[128];
		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnum.title);
		item = Menu_FindItemByName(menu, itemName);
		if (item) // This is okay, because core powers don't have a hex button
		{
			item->window.flags |= WINDOW_VISIBLE;
		}
	}

	// Show point has not been allocated
	UI_SetPowerTitleText(qfalse);

	// Make weapons button inactive
	UI_ForcePowerWeaponsButton(qfalse);

	// Hide the deallocate button
	item = Menu_FindItemByName(menu, "deallocate_fbutton");
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE; //

		// Un-grey-out all icons
		UI_SetItemColor(item, "hexpic", "forecolor", color);
		UI_SetItemColor(item, "iconpic", "forecolor", color);
	}

	item = Menu_FindItemByName(menu, va("%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title));
	if (item)
	{
		item->window.flags |= WINDOW_HASFOCUS;
	}

	uiInfo.forcePowerUpdated = FP_UPDATED_NONE; // It's as if nothing happened.
}

void Item_MouseEnter(itemDef_t * item, float x, float y);

// Try to increment force power level (Used by Force Power Allocation screen)
static void UI_AffectForcePowerLevel(const char* forceName)
{
	short forcePowerI = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player
	playerState_t* pState = nullptr;
	int forcelevel = 0;
	if (cl)
	{
		pState = cl->gentity->client;
		forcelevel = pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	if (forcelevel > 2)
	{
		// Too big, can't be incremented
		return;
	}

	// Increment power level.
	DC->startLocalSound(uiInfo.uiDC.Assets.forceChosenSound, CHAN_AUTO);

	uiInfo.forcePowerUpdated = forcePowerI; // Remember which power was updated

	if (pState)
	{
		pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum]++; // Increment it
		pState->forcePowersKnown |= 1 << powerEnums[forcePowerI].powerEnum;
		forcelevel = pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}
	else
	{
		uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum]++; // Increment it
		forcelevel = uiInfo.forcePowerLevel[powerEnums[forcePowerI].powerEnum];
	}

	UI_SetHexPicLevel(menu, uiInfo.forcePowerUpdated, forcelevel, qtrue);

	UI_ShowForceLevelDesc(forceName);

	// A field was updated, so make it so others can't be
	if (uiInfo.forcePowerUpdated > FP_UPDATED_NONE)
	{
		itemDef_t* item = nullptr;
		vec4_t color = { 0.25f, 0.25f, 0.25f, 1.0f };

		// Make it so none of the other buttons can be clicked
		for (short i = 0; i < MAX_POWER_ENUMS; i++)
		{
			char itemName[128];
			if (i == uiInfo.forcePowerUpdated)
			{
				continue;
			}

			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[i].title);
			item = Menu_FindItemByName(menu, itemName);
			if (item) // This is okay, because core powers don't have a hex button
			{
				item->window.flags &= ~WINDOW_VISIBLE;
			}
		}

		// Show point has been allocated
		UI_SetPowerTitleText(qtrue);

		// Make weapons button active
		UI_ForcePowerWeaponsButton(qtrue);

		// Make user_info
		Cvar_Set("ui_forcepower_inc", va("%d", uiInfo.forcePowerUpdated));

		// Just grab an item to hand it to the function.
		item = Menu_FindItemByName(menu, "deallocate_fbutton");
		if (item)
		{
			// Show all icons as greyed-out
			UI_SetItemColor(item, "hexpic", "forecolor", color);
			UI_SetItemColor(item, "iconpic", "forecolor", color);

			item->window.flags |= WINDOW_HASFOCUS;
		}
	}
}

static void UI_DecrementForcePowerLevel()
{
	const int forcePowerI = Cvar_VariableIntegerValue("ui_forcepower_inc");
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	playerState_t* pState = cl->gentity->client;

	pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum]--; // Decrement it
}

// Show force level description that matches current player level (Used by Force Power Allocation screen)
static void UI_ShowForceLevelDesc(const char* forceName)
{
	short forcePowerI = 0;
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	if (!UI_GetForcePowerIndex(forceName, &forcePowerI))
	{
		return;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl || !cl->gentity || !cl->gentity->client) // No client, get out
	{
		return;
	}
	const playerState_t* pState = cl->gentity->client;

	char itemName[128];

	// Update level description
	Com_sprintf(
		itemName,
		sizeof itemName,
		"%s_level%ddesc",
		powerEnums[forcePowerI].title,
		pState->forcePowerLevel[powerEnums[forcePowerI].powerEnum]
	);

	const auto item = Menu_FindItemByName(menu, itemName);
	if (item)
	{
		item->window.flags |= WINDOW_VISIBLE;
	}
}

// Reset force level powers screen to what it was before player upgraded them (Used by Force Power Allocation screen)
static void UI_ResetForceLevels()
{
	// What force ppower had the point added to it?
	if (uiInfo.forcePowerUpdated != FP_UPDATED_NONE)
	{
		// Get player state
		const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

		if (!cl) // No client, get out
		{
			return;
		}
		playerState_t* pState = cl->gentity->client;

		// Decrement that power
		pState->forcePowerLevel[powerEnums[uiInfo.forcePowerUpdated].powerEnum]--;

		itemDef_t* item = nullptr;

		const menuDef_t* menu = Menu_GetFocused(); // Get current menu

		if (!menu)
		{
			return;
		}

		char itemName[128];

		// Make it so all  buttons can be clicked
		for (const auto& powerEnum : powerEnums)
		{
			Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnum.title);
			item = Menu_FindItemByName(menu, itemName);
			if (item) // This is okay, because core powers don't have a hex button
			{
				item->window.flags |= WINDOW_VISIBLE;
			}
		}

		UI_SetPowerTitleText(qfalse);

		Com_sprintf(itemName, sizeof itemName, "%s_fbutton", powerEnums[uiInfo.forcePowerUpdated].title);
		item = Menu_FindItemByName(menu, itemName);
		if (item)
		{
			// Change description text to tell player they can increment the force point
			item->descText = "@MENUS_ADDFP";
		}

		uiInfo.forcePowerUpdated = FP_UPDATED_NONE;
	}

	UI_ForcePowerWeaponsButton(qfalse);
}

// Set the Players known saber style
static void UI_UpdateFightingStyle()
{
	int saberStyle = 0;

	const int fightingStyle = Cvar_VariableIntegerValue("ui_newfightingstyle");

	if (fightingStyle == 1)
	{
		saberStyle = SS_MEDIUM;
	}
	else if (fightingStyle == 2)
	{
		saberStyle = SS_STRONG;
	}
	else if (fightingStyle == 3)
	{
		saberStyle = SS_DUAL;
	}
	else if (fightingStyle == 4)
	{
		saberStyle = SS_STAFF;
	}
	else // 0 is Fast
	{
		saberStyle = SS_FAST;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// No client, get out
	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;
		pState->saberStylesKnown |= 1 << saberStyle;
	}
	else // Must be at the beginning of the game so the client hasn't been created, shove data in a cvar
	{
		Cvar_Set("g_fighting_style", va("%d", saberStyle));
	}
}

static void UI_ResetCharacterListBoxes()
{
	const menuDef_t* menu = Menus_FindByName("characterMenu");

	if (menu)
	{
		listBoxDef_t* listPtr = nullptr;
		auto item = Menu_FindItemByName(menu, "headlistbox");
		if (item)
		{
			const auto list_box_def_s = static_cast<listBoxDef_t*>(item->typeData);
			if (list_box_def_s)
			{
				list_box_def_s->cursorPos = 0;
#else
/*
=================
UI_UpdateVideoSetup

Copies the temporary user interface version of the video cvars into
their real counterparts.  This is to create a interface which allows
you to discard your changes if you did something you didnt want
=================
*/
static void UI_UpdateVideoSetup(void)
{
	trap->Cvar_Set("r_mode", UI_Cvar_VariableString("ui_r_mode"));
	trap->Cvar_Set("r_fullscreen", UI_Cvar_VariableString("ui_r_fullscreen"));
	trap->Cvar_Set("r_colorbits", UI_Cvar_VariableString("ui_r_colorbits"));
	trap->Cvar_Set("r_lodbias", UI_Cvar_VariableString("ui_r_lodbias"));
	trap->Cvar_Set("r_picmip", UI_Cvar_VariableString("ui_r_picmip"));
	trap->Cvar_Set("r_texturebits", UI_Cvar_VariableString("ui_r_texturebits"));
	trap->Cvar_Set("r_texturemode", UI_Cvar_VariableString("ui_r_texturemode"));
	trap->Cvar_Set("r_detailtextures", UI_Cvar_VariableString("ui_r_detailtextures"));
	trap->Cvar_Set("r_ext_compress_textures", UI_Cvar_VariableString("ui_r_ext_compress_textures"));
	trap->Cvar_Set("r_depthbits", UI_Cvar_VariableString("ui_r_depthbits"));
	trap->Cvar_Set("r_subdivisions", UI_Cvar_VariableString("ui_r_subdivisions"));
	trap->Cvar_Set("r_fastSky", UI_Cvar_VariableString("ui_r_fastSky"));
	trap->Cvar_Set("r_inGameVideo", UI_Cvar_VariableString("ui_r_inGameVideo"));
	trap->Cvar_Set("r_allowExtensions", UI_Cvar_VariableString("ui_r_allowExtensions"));
	trap->Cvar_Set("cg_shadows", UI_Cvar_VariableString("ui_cg_shadows"));
	trap->Cvar_Set("ui_r_modified", "0");

	trap->Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
}

/*
=================
UI_GetVideoSetup

Retrieves the current actual video settings into the temporary user
interface versions of the cvars.
=================
*/
static void UI_GetVideoSetup(void)
{
	trap->Cvar_Register(NULL, "ui_r_glCustom", "4", CVAR_INTERNAL | CVAR_ARCHIVE);

	// Make sure the cvars are registered as read only.
	trap->Cvar_Register(NULL, "ui_r_mode", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_fullscreen", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_colorbits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_lodbias", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_picmip", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_texturebits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_texturemode", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_detailtextures", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_ext_compress_textures", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_depthbits", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_subdivisions", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_fastSky", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_inGameVideo", "0", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_allowExtensions", "1", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_cg_shadows", "2", CVAR_ROM | CVAR_INTERNAL);
	trap->Cvar_Register(NULL, "ui_r_modified", "0", CVAR_ROM | CVAR_INTERNAL);

	// Copy over the real video cvars into their temporary counterparts
	trap->Cvar_Set("ui_r_mode", UI_Cvar_VariableString("r_mode"));
	trap->Cvar_Set("ui_r_colorbits", UI_Cvar_VariableString("r_colorbits"));
	trap->Cvar_Set("ui_r_fullscreen", UI_Cvar_VariableString("r_fullscreen"));
	trap->Cvar_Set("ui_r_lodbias", UI_Cvar_VariableString("r_lodbias"));
	trap->Cvar_Set("ui_r_picmip", UI_Cvar_VariableString("r_picmip"));
	trap->Cvar_Set("ui_r_texturebits", UI_Cvar_VariableString("r_texturebits"));
	trap->Cvar_Set("ui_r_texturemode", UI_Cvar_VariableString("r_texturemode"));
	trap->Cvar_Set("ui_r_detailtextures", UI_Cvar_VariableString("r_detailtextures"));
	trap->Cvar_Set("ui_r_ext_compress_textures", UI_Cvar_VariableString("r_ext_compress_textures"));
	trap->Cvar_Set("ui_r_depthbits", UI_Cvar_VariableString("r_depthbits"));
	trap->Cvar_Set("ui_r_subdivisions", UI_Cvar_VariableString("r_subdivisions"));
	trap->Cvar_Set("ui_r_fastSky", UI_Cvar_VariableString("r_fastSky"));
	trap->Cvar_Set("ui_r_inGameVideo", UI_Cvar_VariableString("r_inGameVideo"));
	trap->Cvar_Set("ui_r_allowExtensions", UI_Cvar_VariableString("r_allowExtensions"));
	trap->Cvar_Set("ui_cg_shadows", UI_Cvar_VariableString("cg_shadows"));
	trap->Cvar_Set("ui_r_modified", "0");
}

// The weapon wheel (port of MovieDuels SP, ui/MD_MP/ingameweaponwheel.menu): the icons of the weapons the player doesn't
// have are greyed out and can't be clicked, the ones set to "not on person" are tinted red. The weapon bits come from
// cgame (cg_view.c sets ui_wheelweapons when they change). Icon names as MovieDuels SP's menu, MP weapon numbers.
static void UI_ViewWeaponWheel(void)
{
	static const struct
	{
		const char* iconName;
		int weapon;
	} wheelIcons[] = {
		{ "melee_icon", WP_MELEE },{ "saber_icon", WP_SABER },{ "stun_baton_icon", WP_STUN_BATON },
		{ "blaster_pistol_icon", WP_BRYAR_PISTOL },{ "clone_pistol_icon", WP_CLONEPISTOL },{ "lpann14_icon", WP_REY },
		{ "westar_icon", WP_JANGO },{ "briar_icon", WP_BRYAR_OLD },{ "dh17_icon", WP_REBELBLASTER },
		{ "blaster_icon", WP_BLASTER },{ "a280_icon", WP_REBELRIFLE },{ "clone_rifle_icon", WP_CLONERIFLE },
		{ "dc15s_icon", WP_CLONECARBINE },{ "dc17m_icon", WP_CLONECOMMANDO },{ "e5_icon", WP_BATTLEDROID },
		{ "ee3_icon", WP_BOBA },{ "f11d_icon", WP_THEFIRSTORDER },{ "repeater_icon", WP_REPEATER },
		{ "rotary_cannon_icon", WP_Z6_ROTARY_CANNON },{ "bowcaster_icon", WP_BOWCASTER },
		{ "rocket_launcher_icon", WP_ROCKET_LAUNCHER },{ "demp2_icon", WP_DEMP2 },{ "concussion_icon", WP_CONCUSSION },
		{ "flechette_icon", WP_FLECHETTE },{ "disruptor_icon", WP_DISRUPTOR },{ "thermal_icon", WP_THERMAL },
		{ "trip_mine_icon", WP_TRIP_MINE },{ "det_pack_icon", WP_DET_PACK },
	};
	const menuDef_t* menu = Menus_FindByName("ingameWeaponWheelMenu");
	char buf[32] = { 0 };

	if (!menu)
	{
		return;
	}
	trap->Cvar_VariableStringBuffer("ui_wheelweapons", buf, sizeof buf);
	const unsigned int pState = (unsigned int)strtoul(buf, NULL, 10);
	trap->Cvar_VariableStringBuffer("ui_wheelweapons2", buf, sizeof buf);
	const unsigned int have2 = (unsigned int)strtoul(buf, NULL, 10); // weapons 32-63
	trap->Cvar_VariableStringBuffer("cg_holsterHide", buf, sizeof buf);
	const unsigned int hide = (unsigned int)strtoul(buf, NULL, 16);

	for (int i = 0; i < (int)ARRAY_LEN(wheelIcons); i++)
	{
		itemDef_t* item = Menu_FindItemByName(menu, wheelIcons[i].iconName);
		if (!item)
		{
			continue;
		}
		const int w = wheelIcons[i].weapon;
		const unsigned int bit = w < 32 ? 1u << w : 0; // the hide mask only holds weapons 0-31
		if (w < 32 ? (pState & 1u << w) != 0 : (have2 & 1u << (w - 32)) != 0)
		{
			item->disabled = qfalse;
			item->window.foreColor[0] = 1.0f;
			item->window.foreColor[1] = hide & bit ? 0.4f : 1.0f;
			item->window.foreColor[2] = hide & bit ? 0.4f : 1.0f;
			item->window.foreColor[3] = 1.0f;
		}
		else
		{
			item->disabled = qtrue;
			item->window.foreColor[3] = 0.4f;
		}
	}
}

static void UI_ResetCharacterListBoxes(void)
{
	const menuDef_t* menu = Menu_GetFocused();

	if (menu)
	{
		listBoxDef_t* listPtr = NULL;
		itemDef_t* item = Menu_FindItemByName(menu, "headlistbox");
		if (item)
		{
			listPtr = item->typeData.listbox;
			if (listPtr)
			{
				listPtr->cursorPos = 0;
#endif
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "torsolistbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "lowerlistbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}

		item = Menu_FindItemByName(menu, "colorbox");
		if (item)
		{
#ifdef SP_GAME
			listPtr = static_cast<listBoxDef_t*>(item->typeData);
#else
			listPtr = item->typeData.listbox;
#endif
			if (listPtr)
			{
				listPtr->cursorPos = 0;
			}
			item->cursorPos = 0;
		}
	}
}

#ifdef SP_GAME
static void UI_ClearInventory()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		for (int& i : pState->inventory)
		{
			i = 0;
		}
	}
}

static void UI_GiveInventory(const int itemIndex, const int amount)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		if (itemIndex < MAX_INVENTORY)
		{
			pState->inventory[itemIndex] = amount;
		}
	}
}

//. Find weapons allocation screen BEGIN button and make active/inactive
static void UI_WeaponAllocBeginButton(const qboolean activeFlag)
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const int weap = Cvar_VariableIntegerValue("weapon_menu");

	itemDef_t* item = Menu_GetMatchingItemByNumber(menu, weap, "beginmission");

	if (item)
	{
		// Make it active
		if (activeFlag)
		{
			item->window.flags &= ~WINDOW_INACTIVE;
		}
		else
		{
			item->window.flags |= WINDOW_INACTIVE;
		}
	}
}

// If we have both weapons and the throwable weapon, turn on the begin mission button,
// otherwise, turn it off
static void UI_WeaponsSelectionsComplete()
{
	// We need two weapons and one throwable
	if (uiInfo.selectedWeapon1 != NOWEAPON &&
		uiInfo.selectedWeapon2 != NOWEAPON &&
		uiInfo.selectedThrowWeapon != NOWEAPON &&
		uiInfo.selectedPistolWeapon != NOWEAPON)
	{
		UI_WeaponAllocBeginButton(qtrue); // Turn it on
	}
	else
	{
		UI_WeaponAllocBeginButton(qfalse); // Turn it off
	}
}

// if this is the first time into the weapon allocation screen, show the INSTRUCTION screen
static void UI_WeaponHelpActive()
{
	const int tier_storyinfo = Cvar_VariableIntegerValue("tier_storyinfo");

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	// First time, show instructions
	if (tier_storyinfo == 1)
	{
		UI_SetItemVisible(menu, "weapon_button", qfalse);

		UI_SetItemVisible(menu, "inst_stuff", qtrue);
	}
	// just act like normal
	else
	{
		UI_SetItemVisible(menu, "weapon_button", qtrue);

		UI_SetItemVisible(menu, "inst_stuff", qfalse);
	}
}

static void UI_InitWeaponSelect()
{
	UI_WeaponAllocBeginButton(qfalse);
	uiInfo.selectedWeapon1 = NOWEAPON;
	uiInfo.selectedWeapon2 = NOWEAPON;
	uiInfo.selectedThrowWeapon = NOWEAPON;
	uiInfo.selectedPistolWeapon = NOWEAPON;
}

static void UI_clearsabers()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		// Clear out any weapons for the player
		if (pState->stats[STAT_WEAPONS] |= 1 << WP_SABER)
		{
			pState->stats[STAT_WEAPONS] |= 1 << WP_MELEE;

			pState->weapon = WP_MELEE;
		}
	}
}

static void UI_ClearWeapons()
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		// Clear out any weapons for the player
		for (char& weapon : pState->weapons)
		{
			weapon = 0;
		}

		pState->weapon = WP_NONE;
	}
}

static void UI_GiveAmmo(const int ammoIndex, const int ammoAmount, const char* soundfile)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		if (ammoIndex < AMMO_MAX)
		{
			pState->ammo[ammoIndex] = ammoAmount;
		}

		if (soundfile)
		{
			DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
		}
	}
}

static void UI_GiveWeapon(const int weaponIndex)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		if (weaponIndex < WP_NUM_WEAPONS)
		{
			pState->weapons[weaponIndex] = 1;
		}
	}
}

static void UI_EquipWeapon(const int weaponIndex)
{
	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (!cl) // No client, get out
	{
		return;
	}

	if (cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		if (weaponIndex < WP_NUM_WEAPONS)
		{
			pState->weapon = weaponIndex;
			//force it to change
			//CG_ChangeWeapon( wp );
		}
	}
}

static void UI_LoadMissionSelectMenu(const char* cvarName)
{
	const int holdLevel = static_cast<int>(trap_Cvar_VariableValue(cvarName));

	// Figure out which tier menu to load
	if (holdLevel > 0 && holdLevel < 5)
	{
		UI_LoadMenus("ui/tier1.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect1");
	}
	else if (holdLevel > 6 && holdLevel < 10)
	{
		UI_LoadMenus("ui/tier2.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect2");
	}
	else if (holdLevel > 11 && holdLevel < 15)
	{
		UI_LoadMenus("ui/tier3.txt", qfalse);

		Menus_CloseByName("ingameMissionSelect3");
	}
}

// Update the player weapons with the chosen weapon

static void UI_AddWeaponSelection(const int weaponIndex,
	const int ammoIndex,
	const int ammoAmount,
	const char* iconItemName,
	const char* litIconItemName,
	const char* hexBackground,
	const char* soundfile)
{
	// Get current menu
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}

	// Retrieve icon items
	const itemDef_s* iconItem = Menu_FindItemByName(menu, iconItemName);
	const itemDef_s* litIconItem = Menu_FindItemByName(menu, litIconItemName);

	if (!iconItem || !litIconItem)
	{
		return;
	}

	const char* chosenItemName = NULL;
	const char* chosenButtonName = NULL;

	// If weapon already selected in slot 1 or 2, clicking again removes it
	if (weaponIndex == uiInfo.selectedWeapon1)
	{
		UI_RemoveWeaponSelection(1);
		return;
	}
	if (weaponIndex == uiInfo.selectedWeapon2)
	{
		UI_RemoveWeaponSelection(2);
		return;
	}

	// Determine which slot to fill
	if (uiInfo.selectedWeapon1 == NOWEAPON)
	{
		chosenItemName = "chosenweapon1_icon";
		chosenButtonName = "chosenweapon1_button";

		uiInfo.selectedWeapon1 = weaponIndex;
		uiInfo.selectedWeapon1AmmoIndex = ammoIndex;

		// Safe copy (fixes original memcpy bug)
		Q_strncpyz(uiInfo.selectedWeapon1ItemName,
			hexBackground,
			sizeof(uiInfo.selectedWeapon1ItemName));

		uiInfo.litWeapon1Icon = litIconItem->window.background;
		uiInfo.unlitWeapon1Icon = iconItem->window.background;

		uiInfo.weapon1ItemButton = uiInfo.runScriptItem;
		if (uiInfo.weapon1ItemButton)
		{
			uiInfo.weapon1ItemButton->descText = "@MENUS_CLICKREMOVE";
		}
	}
	else if (uiInfo.selectedWeapon2 == NOWEAPON)
	{
		chosenItemName = "chosenweapon2_icon";
		chosenButtonName = "chosenweapon2_button";

		uiInfo.selectedWeapon2 = weaponIndex;
		uiInfo.selectedWeapon2AmmoIndex = ammoIndex;

		Q_strncpyz(uiInfo.selectedWeapon2ItemName,
			hexBackground,
			sizeof(uiInfo.selectedWeapon2ItemName));

		uiInfo.litWeapon2Icon = litIconItem->window.background;
		uiInfo.unlitWeapon2Icon = iconItem->window.background;

		uiInfo.weapon2ItemButton = uiInfo.runScriptItem;
		if (uiInfo.weapon2ItemButton)
		{
			uiInfo.weapon2ItemButton->descText = "@MENUS_CLICKREMOVE";
		}
	}
	else
	{
		// Both slots full
		return;
	}

	// Update chosen weapon icon
	itemDef_s* item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Update chosen weapon button
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Highlight hex background
	item = Menu_FindItemByName(menu, hexBackground);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 1.0f;
		item->window.foreColor[2] = 0.0f;
		item->window.foreColor[3] = 1.0f;
	}

	// Update player state (UI may run outside gameplay)
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		// Give weapon
		if (weaponIndex > 0 && weaponIndex < WP_NUM_WEAPONS)
		{
			pState->weapons[weaponIndex] = 1;
		}

		// Give ammo
		if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
		{
			pState->ammo[ammoIndex] = ammoAmount;
		}
	}

	// Play UI sound
	if (soundfile)
	{
		DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
	}

	// Check if mission begin button should activate
	UI_WeaponsSelectionsComplete();
}

static void UI_AddPistolSelection(const int weaponIndex,
	const int ammoIndex,
	const int ammoAmount,
	const char* iconItemName,
	const char* litIconItemName,
	const char* hexBackground,
	const char* soundfile)
{
	// Get current menu
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}

	// Retrieve icon items
	const itemDef_s* iconItem = Menu_FindItemByName(menu, iconItemName);
	const itemDef_s* litIconItem = Menu_FindItemByName(menu, litIconItemName);

	// If icons are missing, abort safely
	if (!iconItem || !litIconItem)
	{
		return;
	}

	// If a pistol is already selected
	if (uiInfo.selectedPistolWeapon != NOWEAPON)
	{
		// Clicking the same pistol deselects it
		if (uiInfo.selectedPistolWeapon == weaponIndex)
		{
			UI_Removepistolselection();
		}
		return;
	}

	// Set selection state
	uiInfo.selectedPistolWeapon = weaponIndex;
	uiInfo.selectedPistolWeaponAmmoIndex = ammoIndex;
	uiInfo.PistolArmButton = uiInfo.runScriptItem;

	if (uiInfo.PistolArmButton)
	{
		uiInfo.PistolArmButton->descText = "@MENUS_CLICKREMOVE";
	}

	// Copy hex background name safely (fixes original memcpy bug)
	Q_strncpyz(uiInfo.selectedPistolWeaponItemName,
		hexBackground,
		sizeof(uiInfo.selectedPistolWeaponItemName));

	// Save lit/unlit icons for UI highlight logic
	uiInfo.litPistolIcon = litIconItem->window.background;
	uiInfo.unlitPistolIcon = iconItem->window.background;

	// Update chosen pistol icon
	itemDef_s* item = Menu_FindItemByName(menu, "chosenpistol1_icon");
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Update chosen pistol button
	item = Menu_FindItemByName(menu, "chosenpistol1_button");
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Highlight hex background
	item = Menu_FindItemByName(menu, hexBackground);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 1.0f;
		item->window.foreColor[3] = 1.0f;
	}

	// Get player state (UI may run outside gameplay)
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		// Give weapon
		if (weaponIndex > 0 && weaponIndex < WP_NUM_WEAPONS)
		{
			pState->weapons[weaponIndex] = 1;
		}

		// Give ammo
		if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
		{
			pState->ammo[ammoIndex] = ammoAmount;
		}
	}

	// Play UI sound
	if (soundfile)
	{
		DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
	}

	// Check if mission begin button should activate
	UI_WeaponsSelectionsComplete();
}

// Update the player weapons with the chosen weapon
static void UI_RemoveWeaponSelection(const int weapon_selection_index)
{
	const char* chosen_item_name = nullptr, * chosen_button_name = nullptr, * background = nullptr;
	int ammo_index = 0, weapon_index = 0;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	// Which item has it?
	if (weapon_selection_index == 1)
	{
		chosen_item_name = "chosenweapon1_icon";
		chosen_button_name = "chosenweapon1_button";
		background = uiInfo.selectedWeapon1ItemName;
		ammo_index = uiInfo.selectedWeapon1AmmoIndex;
		weapon_index = uiInfo.selectedWeapon1;

		if (uiInfo.weapon1ItemButton)
		{
			uiInfo.weapon1ItemButton->descText = "@MENUS_CLICKSELECT";
			uiInfo.weapon1ItemButton = nullptr;
		}
	}
	else if (weapon_selection_index == 2)
	{
		chosen_item_name = "chosenweapon2_icon";
		chosen_button_name = "chosenweapon2_button";
		background = uiInfo.selectedWeapon2ItemName;
		ammo_index = uiInfo.selectedWeapon2AmmoIndex;
		weapon_index = uiInfo.selectedWeapon2;

		if (uiInfo.weapon2ItemButton)
		{
			uiInfo.weapon2ItemButton->descText = "@MENUS_CLICKSELECT";
			uiInfo.weapon2ItemButton = nullptr;
		}
	}
	else
	{
		return;
	}

	// Reset background of upper icon
	auto item = Menu_FindItemByName(menu, background);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.5f;
		item->window.foreColor[2] = 0.0f;
		item->window.foreColor[3] = 1.0f;
	}

	// Hide it icon
	item = Menu_FindItemByName(menu, chosen_item_name);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Hide button
	item = Menu_FindItemByName(menu, chosen_button_name);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Get player state
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE : this UIScript can now be run from outside the game, so don't
	// return out here, just skip this part
	if (cl) // No client, get out
	{
		// Remove weapon
		if (cl->gentity && cl->gentity->client)
		{
			playerState_t* pState = cl->gentity->client;

			if (weapon_index > 0 && weapon_index < WP_NUM_WEAPONS)
			{
				pState->weapons[weapon_index] = 0;
			}

			// Remove ammo too
			if (ammo_index > 0 && ammo_index < AMMO_MAX)
			{
				// But don't take it away if the other weapon is using that ammo
				if (uiInfo.selectedWeapon1AmmoIndex != uiInfo.selectedWeapon2AmmoIndex)
				{
					pState->ammo[ammo_index] = 0;
				}
			}
		}
	}

	// Now do a little clean up
	if (weapon_selection_index == 1)
	{
		uiInfo.selectedWeapon1 = NOWEAPON;
		memset(uiInfo.selectedWeapon1ItemName, 0, sizeof uiInfo.selectedWeapon1ItemName);
		uiInfo.selectedWeapon1AmmoIndex = 0;
	}
	else if (weapon_selection_index == 2)
	{
		uiInfo.selectedWeapon2 = NOWEAPON;
		memset(uiInfo.selectedWeapon2ItemName, 0, sizeof uiInfo.selectedWeapon2ItemName);
		uiInfo.selectedWeapon2AmmoIndex = 0;
	}

	//FIXME hack to prevent error in jk2 by disabling
	DC->startLocalSound(DC->registerSound("sound/interface/weapon_deselect.mp3", qfalse), CHAN_LOCAL);

	UI_WeaponsSelectionsComplete(); // Test to see if the mission begin button should turn on or off
}

static void UI_Removepistolselection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	// Weapon not chosen
	if (uiInfo.selectedPistolWeapon == NOWEAPON)
	{
		return;
	}

	const auto chosenItemName = "chosenpistol1_icon";
	const auto chosenButtonName = "chosenpistol1_button";
	const char* background = uiInfo.selectedPistolWeaponItemName;

	// Reset background of upper icon
	auto item = Menu_FindItemByName(menu, background);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 0.5f;
		item->window.foreColor[3] = 1.0f;
	}

	// Hide it icon
	item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Hide button
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Get player state

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE : this UIScript can now be run from outside the game, so don't
	// return out here, just skip this part
	if (cl) // No client, get out
	{
		// Remove weapon
		if (cl->gentity && cl->gentity->client)
		{
			playerState_t* pState = cl->gentity->client;

			if (uiInfo.selectedPistolWeapon > 0 && uiInfo.selectedPistolWeapon < WP_NUM_WEAPONS)
			{
				pState->weapons[uiInfo.selectedPistolWeapon] = 0;
			}

			// Remove ammo too
			if (uiInfo.selectedPistolWeaponAmmoIndex > 0 && uiInfo.selectedPistolWeaponAmmoIndex < AMMO_MAX)
			{
				pState->ammo[uiInfo.selectedPistolWeaponAmmoIndex] = 0;
			}
		}
	}

	// Now do a little clean up
	uiInfo.selectedPistolWeapon = NOWEAPON;
	memset(uiInfo.selectedPistolWeaponItemName, 0, sizeof uiInfo.selectedPistolWeaponItemName);
	uiInfo.selectedPistolWeaponAmmoIndex = 0;

	if (uiInfo.PistolArmButton)
	{
		uiInfo.PistolArmButton->descText = "@MENUS_CLICKSELECT";
		uiInfo.PistolArmButton = nullptr;
	}

	//FIXME hack to prevent error in jk2 by disabling
	DC->startLocalSound(DC->registerSound("sound/interface/weapon_deselect.mp3", qfalse), CHAN_LOCAL);

	UI_WeaponsSelectionsComplete(); // Test to see if the mission begin button should turn on or off
}

static void UI_NormalWeaponSelection(const int selectionslot)
{
	// Determine which menu is currently active
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}

	itemDef_s* item = nullptr;

	// Slot 1 reset
	if (selectionslot == 1)
	{
		item = Menu_FindItemByName(menu, "chosenweapon1_icon");
		if (!item)
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: chosenweapon1_icon not found in current menu\n");
			return;
		}

		item->window.background = uiInfo.unlitWeapon1Icon;
		return;
	}

	// Slot 2 reset
	if (selectionslot == 2)
	{
		item = Menu_FindItemByName(menu, "chosenweapon2_icon");
		if (!item)
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: chosenweapon2_icon not found in current menu\n");
			return;
		}

		item->window.background = uiInfo.unlitWeapon2Icon;
		return;
	}

	// Invalid slot index
	Com_Printf(S_COLOR_YELLOW "WARNING: UI_NormalWeaponSelection called with invalid slot %d\n", selectionslot);
}

static void UI_Normalpistolselection()
{
	// Determine which menu is currently active
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}

	// Find the UI item that displays the chosen pistol icon
	itemDef_t* item = Menu_FindItemByName(menu, "chosenpistol1_icon");
	if (!item)
	{
		// Missing UI element — avoid a crash
		Com_Printf(S_COLOR_YELLOW "WARNING: chosenpistol1_icon not found in current menu\n");
		return;
	}

	// Restore the unlit pistol icon
	item->window.background = uiInfo.unlitPistolIcon;
}

static void UI_HighLightWeaponSelection(const int selectionslot)
{
	itemDef_s* item = nullptr;

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	if (selectionslot == 1)
	{
		item = Menu_FindItemByName(menu, "chosenweapon1_icon");
		if (item)
		{
			item->window.background = uiInfo.litWeapon1Icon;
		}
	}

	if (selectionslot == 2)
	{
		item = Menu_FindItemByName(menu, "chosenweapon2_icon");
		if (item)
		{
			item->window.background = uiInfo.litWeapon2Icon;
		}
	}
}

static void UI_Highlightpistolselection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	const auto item = Menu_FindItemByName(menu, "chosenpistol1_icon");
	item->window.background = uiInfo.litPistolIcon;
}

// Update the player throwable weapons (okay it's a bad description) with the chosen weapon
static void UI_AddThrowWeaponSelection(const int weaponIndex,
	const int ammoIndex,
	const int ammoAmount,
	const char* iconItemName,
	const char* litIconItemName,
	const char* hexBackground,
	const char* soundfile)
{
	// Get current menu
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		return;
	}

	// Retrieve icon items
	const itemDef_s* iconItem = Menu_FindItemByName(menu, iconItemName);
	const itemDef_s* litIconItem = Menu_FindItemByName(menu, litIconItemName);

	// If icons are missing, abort safely
	if (!iconItem || !litIconItem)
	{
		return;
	}

	// If a throw weapon is already selected
	if (uiInfo.selectedThrowWeapon != NOWEAPON)
	{
		// Clicking the same weapon deselects it
		if (uiInfo.selectedThrowWeapon == weaponIndex)
		{
			UI_RemoveThrowWeaponSelection();
		}
		return;
	}

	// Set selection state
	uiInfo.selectedThrowWeapon = weaponIndex;
	uiInfo.selectedThrowWeaponAmmoIndex = ammoIndex;
	uiInfo.weaponThrowButton = uiInfo.runScriptItem;

	if (uiInfo.weaponThrowButton)
	{
		uiInfo.weaponThrowButton->descText = "@MENUS_CLICKREMOVE";
	}

	// Copy hex background name safely
	Q_strncpyz(uiInfo.selectedThrowWeaponItemName,
		hexBackground,
		sizeof(uiInfo.selectedThrowWeaponItemName));

	// Save lit/unlit icons for UI highlight logic
	uiInfo.litThrowableIcon = litIconItem->window.background;
	uiInfo.unlitThrowableIcon = iconItem->window.background;

	// Update chosen weapon icon
	itemDef_s* item = Menu_FindItemByName(menu, "chosenthrowweapon_icon");
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Update chosen weapon button
	item = Menu_FindItemByName(menu, "chosenthrowweapon_button");
	if (item)
	{
		item->window.background = iconItem->window.background;
		item->window.flags |= WINDOW_VISIBLE;
	}

	// Highlight hex background
	item = Menu_FindItemByName(menu, hexBackground);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 1.0f;
		item->window.foreColor[3] = 1.0f;
	}

	// Get player state (UI may run outside gameplay)
	const client_t* cl = &svs.clients[0];

	if (cl && cl->gentity && cl->gentity->client)
	{
		playerState_t* pState = cl->gentity->client;

		// Give weapon
		if (weaponIndex > 0 && weaponIndex < WP_NUM_WEAPONS)
		{
			pState->weapons[weaponIndex] = 1;
		}

		// Give ammo
		if (ammoIndex > 0 && ammoIndex < AMMO_MAX)
		{
			pState->ammo[ammoIndex] = ammoAmount;
		}
	}

	// Play UI sound
	if (soundfile)
	{
		DC->startLocalSound(DC->registerSound(soundfile, qfalse), CHAN_LOCAL);
	}

	// Check if mission begin button should activate
	UI_WeaponsSelectionsComplete();
}

// Update the player weapons with the chosen throw weapon
static void UI_RemoveThrowWeaponSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	// Weapon not chosen
	if (uiInfo.selectedThrowWeapon == NOWEAPON)
	{
		return;
	}

	const auto chosenItemName = "chosenthrowweapon_icon";
	const auto chosenButtonName = "chosenthrowweapon_button";
	const char* background = uiInfo.selectedThrowWeaponItemName;

	// Reset background of upper icon
	auto item = Menu_FindItemByName(menu, background);
	if (item)
	{
		item->window.foreColor[0] = 0.0f;
		item->window.foreColor[1] = 0.0f;
		item->window.foreColor[2] = 0.5f;
		item->window.foreColor[3] = 1.0f;
	}

	// Hide it icon
	item = Menu_FindItemByName(menu, chosenItemName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Hide button
	item = Menu_FindItemByName(menu, chosenButtonName);
	if (item)
	{
		item->window.flags &= ~WINDOW_VISIBLE;
	}

	// Get player state

	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	// NOTE : this UIScript can now be run from outside the game, so don't
	// return out here, just skip this part
	if (cl) // No client, get out
	{
		// Remove weapon
		if (cl->gentity && cl->gentity->client)
		{
			playerState_t* pState = cl->gentity->client;

			if (uiInfo.selectedThrowWeapon > 0 && uiInfo.selectedThrowWeapon < WP_NUM_WEAPONS)
			{
				pState->weapons[uiInfo.selectedThrowWeapon] = 0;
			}

			// Remove ammo too
			if (uiInfo.selectedThrowWeaponAmmoIndex > 0 && uiInfo.selectedThrowWeaponAmmoIndex < AMMO_MAX)
			{
				pState->ammo[uiInfo.selectedThrowWeaponAmmoIndex] = 0;
			}
		}
	}

	// Now do a little clean up
	uiInfo.selectedThrowWeapon = NOWEAPON;
	memset(uiInfo.selectedThrowWeaponItemName, 0, sizeof uiInfo.selectedThrowWeaponItemName);
	uiInfo.selectedThrowWeaponAmmoIndex = 0;

	if (uiInfo.weaponThrowButton)
	{
		uiInfo.weaponThrowButton->descText = "@MENUS_CLICKSELECT";
		uiInfo.weaponThrowButton = nullptr;
	}

	//FIXME hack to prevent error in jk2 by disabling
	DC->startLocalSound(DC->registerSound("sound/interface/weapon_deselect.mp3", qfalse), CHAN_LOCAL);

	UI_WeaponsSelectionsComplete(); // Test to see if the mission begin button should turn on or off
}

static void UI_NormalThrowSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	const auto item = Menu_FindItemByName(menu, "chosenthrowweapon_icon");
	item->window.background = uiInfo.unlitThrowableIcon;
}

static void UI_HighLightThrowSelection()
{
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu
	if (!menu)
	{
		return;
	}

	const auto item = Menu_FindItemByName(menu, "chosenthrowweapon_icon");
	item->window.background = uiInfo.litThrowableIcon;
}

static void UI_GetSaberCvars()
{
	Cvar_Set("ui_saber_type", Cvar_VariableString("g_saber_type"));
	if (!Cvar_VariableIntegerValue("ui_npc_saber") && !Cvar_VariableIntegerValue("ui_npc_sabertwo"))
	{
		Cvar_Set("ui_saber", Cvar_VariableString("g_saber"));
		Cvar_Set("ui_saber2", Cvar_VariableString("g_saber2"));
		Cvar_Set("ui_saber_color", Cvar_VariableString("g_saber_color"));
		Cvar_Set("ui_saber2_color", Cvar_VariableString("g_saber2_color"));
	}
	else
	{
		Cvar_Set("ui_npc_saber", Cvar_VariableString("g_NPCsaber"));
		Cvar_Set("ui_npc_sabertwo", Cvar_VariableString("g_NPCsabertwo"));
		Cvar_Set("ui_npc_sabercolor", Cvar_VariableString("g_NPCsabercolor"));
		Cvar_Set("ui_npc_sabertwocolor", Cvar_VariableString("g_NPCsabertwocolor"));
	}

	const saber_colors_t saberColour = TranslateSaberColor(Cvar_VariableString("ui_saber_color"));

	if (saberColour >= SABER_RGB)
	{
		Cvar_SetValue("ui_rgb_saber_red", saberColour & 0xff);
		Cvar_SetValue("ui_rgb_saber_green", saberColour >> 8 & 0xff);
		Cvar_SetValue("ui_rgb_saber_blue", saberColour >> 16 & 0xff);
	}

	const saber_colors_t saber2Colour = TranslateSaberColor(Cvar_VariableString("ui_saber2_color"));

	if (saber2Colour >= SABER_RGB)
	{
		Cvar_SetValue("ui_rgb_saber2_red", saber2Colour & 0xff);
		Cvar_SetValue("ui_rgb_saber2_green", saber2Colour >> 8 & 0xff);
		Cvar_SetValue("ui_rgb_saber2_blue", saber2Colour >> 16 & 0xff);
	}

	Cvar_Set("ui_newfightingstyle", "0");
}

static void UI_ResetSaberCvars()
{
	Cvar_Set("g_saber_type", "single");
	Cvar_Set("g_saber", "single_1");
	Cvar_Set("g_saber2", "");

	Cvar_Set("ui_saber_type", "single");
	Cvar_Set("ui_saber", "single_1");
	Cvar_Set("ui_saber2", "");
}

extern qboolean ItemParse_asset_model_go(itemDef_t * item, const char* name);
extern qboolean ItemParse_model_g2skin_go(itemDef_t * item, const char* skinName);

static void UI_UpdateCharacterSkin()
{
	char skin[MAX_QPATH];

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const auto item = Menu_FindItemByName(menu, "character");

	if (!item)
	{
		// (2026-12-26) the focused page has no such preview (a script of the page before it can still run): nothing to
		// show. It was a fatal error and ended the game ("uimenu welcomeMenu" in SP's main menu)
		Com_Printf(S_COLOR_YELLOW "UI_UpdateCharacterSkin: no item (character) in menu (%s)\n", menu->window.name);
		return;
	}

#ifdef NEW_FEEDER
#ifdef NEW_FEEDER_V2
	if (!strcmp(menu->window.name, "ingamecharacter"))
	{
		if (!strchr(UI_Cvar_VariableString("ui_model"), '|'))
		{
			Com_sprintf(skin, sizeof skin, "models/players/%s/%s.skin",
				Cvar_VariableString("ui_char_model"),
				Cvar_VariableString("ui_char_skin")
			);
		}
		else
		{
			Com_sprintf(skin, sizeof skin, "models/players/%s",
				Cvar_VariableString("ui_model")
			);
		}
	}
	else
#else
	if (!strcmp(menu->window.name, "ingamecharacter") && !strchr(UI_Cvar_VariableString("ui_model"), '|')) // Not a multipart custom character
	{
		Com_sprintf(skin, sizeof skin, "models/players/%s/%s.skin",
			Cvar_VariableString("ui_char_model"),
			Cvar_VariableString("ui_char_skin")
		);
	}
	else
#endif
#endif
		Com_sprintf(skin, sizeof skin, "models/players/%s/|%s|%s|%s",
			Cvar_VariableString("ui_char_model"),
			Cvar_VariableString("ui_char_skin_head"),
			Cvar_VariableString("ui_char_skin_torso"),
			Cvar_VariableString("ui_char_skin_legs")
		);

	ItemParse_model_g2skin_go(item, skin);

#ifdef NEW_FEEDER // Saber
	if (!strcmp(menu->window.name, "ingamecharacter"))
	{
#ifdef NEW_FEEDER_V5 // Saber
		modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);
		if (modelPtr) { // Using divide instead so its consistant
			modelPtr->fov_x = (32.0f / charMD[uiVariantIndex].fov);
			modelPtr->fov_y = (32.0f / charMD[uiVariantIndex].fov);
		}
#endif

		int num_sabers = 1;

		if (item->ghoul2.size() > 2 && item->ghoul2[2].mModelindex >= 0)
			DC->g2_RemoveGhoul2Model(item->ghoul2, 2); //remove any extra models
		if (item->ghoul2.size() > 1 && item->ghoul2[1].mModelindex >= 0)
			DC->g2_RemoveGhoul2Model(item->ghoul2, 1); //remove any extra models

		if (!strcmp(charMD[uiVariantIndex].saber1, "")) {
			item->flags &= ~ITF_ISSABER;
			item->flags &= ~ITF_ISSABER2;
			return;
		}

		item->flags |= ITF_ISSABER;
		if (strcmp(charMD[uiVariantIndex].saber2, ""))//(uiInfo.movesTitleIndex == 4 /*MD_DUAL_SABERS*/)
		{
			num_sabers = 2;
			item->flags |= ITF_ISSABER2;
		}

		Cvar_Set("ui_saber", charMD[uiVariantIndex].saber1);
		Cvar_Set("ui_saber2", charMD[uiVariantIndex].saber2);
#ifndef NEW_FEEDER_V8
		Cvar_Set("g_saber", charMD[uiVariantIndex].saber1);
		Cvar_Set("g_saber2", charMD[uiVariantIndex].saber2);
#endif
		Cvar_Set("ui_saber_color", charMD[uiVariantIndex].color1);
		Cvar_Set("ui_saber2_color", charMD[uiVariantIndex].color2);
#ifndef NEW_FEEDER_V8
		Cvar_Set("g_saber_color", charMD[uiVariantIndex].color1);
		Cvar_Set("g_saber2_color", charMD[uiVariantIndex].color2);
#endif

		for (int saberNum = 0; saberNum < num_sabers; saberNum++)
		{
			//bolt sabers
			char model_path[MAX_QPATH];

			if (UI_SaberModelForSaber(saberNum ? charMD[uiVariantIndex].saber2 : charMD[uiVariantIndex].saber1, model_path))
			{ //successfully found a model
				const int g2_saber = DC->g2_InitGhoul2Model(item->ghoul2, model_path, 0, 0, 0, 0, 0); //add the model
				if (g2_saber) {
					DC->g2_SetSkin(&item->ghoul2[g2_saber], -1, 0); //turn off custom skin, only use default for sabers and guns
					re.G2API_AttachG2Model(&item->ghoul2[g2_saber], &item->ghoul2[0], DC->g2_AddBolt(&item->ghoul2[0], saberNum ? "*l_hand" : "*r_hand"), 0);
				}
			}
		}
#ifndef NEW_FEEDER_V5
#ifdef NEW_FEEDER_V2
		modelDef_t* modelPtr = static_cast<modelDef_t*>(item->typeData);
		if (modelPtr) {
			modelPtr->fov_x = (32.0f * charMD[uiVariantIndex].fov);
			modelPtr->fov_y = (32.0f * charMD[uiVariantIndex].fov);
		}
#endif
#endif
	}
#endif
}

// The character menu's preview, just loaded with its select animation: the character's own version of it, if the
// animation set the model is on has one (2026-12-23: Anakin, Dooku, Vader... all stood in the general stance)
static void UI_PlayOwnPreviewAnim(itemDef_t * item, const char* model_path)
{
	const auto model_ptr = static_cast<modelDef_t*>(item->typeData);
	if (!model_ptr || !model_ptr->g2anim || !(item->flags & ITF_G2VALID) || !item->ghoul2.size())
	{
		return;
	}

	fileHandle_t f = 0;
	char buf[136] = {};
	char anim_name[MAX_QPATH] = {};
	const int len = ui.FS_FOpenFile(model_path, &f, FS_READ);
	if (!f)
	{
		return;
	}
	const int got = len < static_cast<int>(sizeof buf) ? len : static_cast<int>(sizeof buf);
	if (got > 0)
	{
		ui.FS_Read(buf, got, f);
	}
	ui.FS_FCloseFile(f);
	MD_GlmAnimName(buf, got, anim_name, sizeof anim_name);

	const char* gla_name = re.G2API_GetGLAName(&item->ghoul2[0]);
	int anim_index = -1;
	if (!gla_name || !gla_name[0] || !UI_ParseAnimFileSet(gla_name, &anim_index) || anim_index < 0)
	{
		return;
	}
	const int own = MD_PreviewOwnAnim(model_ptr->g2anim, MD_StyleForModel(model_path, anim_name),
		ui_knownAnimFileSets[anim_index].animations, animTable);
	if (own != model_ptr->g2anim)
	{
		model_ptr->g2anim = own;
		uiInfo.movesBaseAnim = animTable[own].name; // Item_Model_Paint starts this one again
		DC->g2hilev_SetAnim(&item->ghoul2[0], "model_root", own, qfalse);
	}
}

#ifdef NEW_FEEDER_V7
static void UI_UpdateCharacter(qboolean changedModel, qboolean newLoad)
#else
static void UI_UpdateCharacter(const qboolean changedModel)
#endif
{
	char modelPath[MAX_QPATH];

	const menuDef_t* menu = Menu_GetFocused(); // Get current menu

	if (!menu)
	{
		return;
	}

	const auto item = Menu_FindItemByName(menu, "character");

	if (!item)
	{
		// (2026-12-26) the focused page has no such preview (a script of the page before it can still run): nothing to
		// show. It was a fatal error and ended the game ("uimenu welcomeMenu" in SP's main menu)
		Com_Printf(S_COLOR_YELLOW "UI_UpdateCharacter: no item (character) in menu (%s)\n", menu->window.name);
		return;
	}

#ifdef NEW_FEEDER // Animation
#ifdef NEW_FEEDER_V4
	static int mdSelected = -1;
	if (!strcmp(menu->window.name, "ingamecharacter"))
	{
#ifdef NEW_FEEDER_V7
		if ((uiVariantIndex != mdSelected) || newLoad)
#else
		if (uiVariantIndex != mdSelected)
#endif
		{
			mdSelected = uiVariantIndex;
#ifdef NEW_FEEDER_V5
			uiInfo.movesBaseAnim = animTable[charMD[uiVariantIndex].selectAnimation].name;
#endif
			ItemParse_model_g2anim_go(item, animTable[charMD[uiVariantIndex].selectAnimation].name);
			uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
		}
		else
			return;
	}
	else
#else
	if (!strcmp(menu->window.name, "ingamecharacter"))
	{
		ItemParse_model_g2anim_go(item, animTable[charMD[uiVariantIndex].selectAnimation].name);
		uiInfo.moveAnimTime += uiInfo.uiDC.realTime;
	}
	else
#endif
#endif
		ItemParse_model_g2anim_go(item, ui_char_anim.string);

	Com_sprintf(modelPath, sizeof modelPath, "models/players/%s/model.glm", Cvar_VariableString("ui_char_model"));
	ItemParse_asset_model_go(item, modelPath);
	if (!strcmp(menu->window.name, "ingamecharacter"))
	{
		UI_PlayOwnPreviewAnim(item, modelPath);
	}

	if (changedModel)
	{
		//set all skins to first skin since we don't know you always have all skins
		//FIXME: could try to keep the same spot in each list as you swtich models
		UI_FeederSelection(FEEDER_PLAYER_SKIN_HEAD, 0, item); //fixme, this is not really the right item!!
		UI_FeederSelection(FEEDER_PLAYER_SKIN_TORSO, 0, item);
		UI_FeederSelection(FEEDER_PLAYER_SKIN_LEGS, 0, item);
		UI_FeederSelection(FEEDER_COLORCHOICES, 0, item);
	}
	UI_UpdateCharacterSkin();
}

void UI_UpdateSaberType()
{
	char sType[MAX_QPATH];
	DC->getCVarString("ui_saber_type", sType, sizeof sType);
#else
static void UI_UpdateSaberType(void)
{
	char sType[MAX_QPATH] = { 0 };
	trap->Cvar_VariableStringBuffer("ui_saber_type", sType, sizeof sType);
#endif
	if (Q_stricmp("single", sType) == 0 ||
		Q_stricmp("staff", sType) == 0)
	{
#ifdef SP_GAME
		DC->setCVar("ui_saber2", "");
#else
		trap->Cvar_Set("ui_saber2", "");
#endif
	}
}

#ifdef SP_GAME
static void UI_UpdateSaberHilt(const qboolean secondSaber)
{
	char model[MAX_QPATH];
	char modelPath[MAX_QPATH];
#else
static void UI_UpdateSaberHilt(qboolean secondSaber)
{
	char model[MAX_QPATH] = { 0 };
	char modelPath[MAX_QPATH] = { 0 };
	char* itemName = NULL;
	char* saberCvarName = NULL;
	int animRunLength = 0;
#endif
	const menuDef_t* menu = Menu_GetFocused(); // Get current menu (either video or ingame video, I would assume)

	if (!menu)
	{
		return;
	}

#ifdef SP_GAME
	const char* itemName = nullptr;
	const char* saberCvarName = nullptr;
#endif
	if (secondSaber)
	{
		itemName = "saber2";
		saberCvarName = "ui_saber2";
	}
	else
	{
		itemName = "saber";
		saberCvarName = "ui_saber";
	}

#ifdef SP_GAME
	const auto item = Menu_FindItemByName(menu, itemName);
#else
	itemDef_t* item = Menu_FindItemByName(menu, itemName);
#endif

	if (!item)
	{
		// (2026-12-26) the focused page has no such preview (a script of the page before it can still run): nothing to
		// show. It was a fatal error and ended the game ("uimenu welcomeMenu" in SP's main menu)
		Com_Printf(S_COLOR_YELLOW "UI_UpdateSaberHilt: no item (%s) in menu (%s)\n", itemName, menu->window.name);
		return;
	}

#ifdef SP_GAME
	DC->getCVarString(saberCvarName, model, sizeof model);
#else
	trap->Cvar_VariableStringBuffer(saberCvarName, model, sizeof model);

	item->text = model;
#endif
	//read this from the sabers.cfg
	if (UI_SaberModelForSaber(model, modelPath))
	{
#ifdef SP_GAME
		char skinPath[MAX_QPATH];
		//successfully found a model
		ItemParse_asset_model_go(item, modelPath); //set the model
#else
		char skinPath[MAX_QPATH] = { 0 };

		ItemParse_asset_model_go(item, modelPath, &animRunLength);
#endif
		//get the customSkin, if any
		//COM_StripExtension( modelPath, skinPath, sizeof(skinPath) );
		//COM_DefaultExtension( skinPath, sizeof( skinPath ), ".skin" );
		if (UI_SaberSkinForSaber(model, skinPath))
		{
			ItemParse_model_g2skin_go(item, skinPath); //apply the skin
		}
		else
		{
			ItemParse_model_g2skin_go(item, NULL); //apply the skin
		}
	}
}

#ifdef SP_GAME
char GoToMenu[1024];

/*
=================
UI_CheckVid1Data
=================
*/
void UI_CheckVid1Data(const char* menuTo, const char* warningMenuName)
{
	// Determine which menu is currently active (video or in‑game video)
	const menuDef_t* menu = Menu_GetFocused();
	if (!menu)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: No videoMenu was found. Video data could not be checked\n");
		return;
	}

	// Look for the "applyChanges" button in the current menu
	const itemDef_t* applyChanges = Menu_FindItemByName(menu, "applyChanges");

	// If the menu doesn't even have an applyChanges button,
	// then there is nothing to warn about — just go to the next menu.
	if (!applyChanges)
	{
		Menus_OpenByName(menuTo);
		return;
	}

	// If the APPLY CHANGES button is visible, the user has unsaved changes.
	if (applyChanges->window.flags & WINDOW_VISIBLE)
	{
		// Warn the user before leaving the menu
		Menus_OpenByName(warningMenuName);
	}
	else
	{
		// No unsaved changes — safe to leave.
		// (Original code intentionally leaves this commented out.)
		// Menus_OpenByName(menuTo);
	}
}

/*
=================
UI_ResetDefaults
=================
*/
void UI_ResetDefaults()
{
	ui.Cmd_ExecuteText(EXEC_APPEND, "cvar_restart\n");
	Controls_SetDefaults();
	ui.Cmd_ExecuteText(EXEC_APPEND, "exec MovieDuels-SP-default.cfg\n");
	ui.Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
}

/*
=======================
UI_SortSaveGames
=======================
*/
static int UI_SortSaveGames(const void* A, const void* B)
{
	const int& a = ((savedata_t*)A)->currentSaveFileDateTime;
	const int& b = ((savedata_t*)B)->currentSaveFileDateTime;

	if (a > b)
	{
		return -1;
	}
	return a < b;
}

/*
=======================
UI_AdjustSaveGameListBox
=======================
*/
// Yeah I could get fired for this... in a world of good and bad, this is bad
// I wish we passed in the menu item to RunScript(), oh well...
void UI_AdjustSaveGameListBox(const int currentLine)
{
	// could be in either the ingame or shell load menu (I know, I know it's bad)
	const menuDef_t* menu = Menus_FindByName("loadgameMenu");
	if (!menu)
	{
		menu = Menus_FindByName("ingameloadMenu");
	}

	if (menu)
	{
		const auto item = Menu_FindItemByName(menu, "loadgamelist");
		if (item)
		{
			const auto listPtr = static_cast<listBoxDef_t*>(item->typeData);
			if (listPtr)
			{
				listPtr->cursorPos = currentLine;
			}

			item->cursorPos = currentLine;
		}
	}
}

/*
=================
ReadSaveDirectory
=================
*/
//JLFSAVEGAME MPNOTUSED
void ReadSaveDirectory()
{
	// Clear all save data
	memset(s_savedata, 0, sizeof(s_savedata));
	s_savegame.saveFileCnt = 0;

	Cvar_Set("ui_gameDesc", "");
	Cvar_Set("ui_SelectionOK", "0");
	Cvar_Set("ui_ResumeOK", "0");

	// Retrieve list of .sav files
	int fileCnt = ui.FS_GetFileList(
		"Account/Saved-Missions-MovieDuels/",
		".sav",
		s_savegame.listBuf,
		LISTBUFSIZE
	);

	char* holdChar = s_savegame.listBuf;

	for (int i = 0; i < fileCnt; i++)
	{
		int len = strlen(holdChar);

		// Safety: ensure filename is long enough to strip ".sav"
		if (len >= 4)
		{
			holdChar[len - 4] = '\0';
		}

		// Skip "current.sav"
		if (Q_stricmp("current", holdChar) != 0)
		{
			// Auto-save detection
			if (Q_stricmp("auto", holdChar) == 0)
			{
				Cvar_Set("ui_ResumeOK", "1");
			}
			else
			{
				// Validate save file and retrieve metadata
				time_t timestamp = ui.SG_GetSaveGameComment(
					holdChar,
					s_savedata[s_savegame.saveFileCnt].currentSaveFileComments,
					s_savedata[s_savegame.saveFileCnt].currentSaveFileMap
				);

				if (timestamp != 0)
				{
					// Store filename pointer
					s_savedata[s_savegame.saveFileCnt].currentSaveFileName = holdChar;
					s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTime = timestamp;

					// Convert timestamp to readable string safely
					const tm* localTime = localtime(&timestamp);
					if (localTime)
					{
						// Use safer bounded copy
						Q_strncpyz(
							s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTimeString,
							asctime(localTime),
							sizeof(s_savedata[s_savegame.saveFileCnt].currentSaveFileDateTimeString)
						);
					}

					s_savegame.saveFileCnt++;

					if (s_savegame.saveFileCnt == MAX_SAVELOADFILES)
					{
						break;
					}
				}
			}
		}

		// Move to next filename in list buffer
		holdChar += len + 1;
	}

	// Sort save files by timestamp
	qsort(s_savedata, s_savegame.saveFileCnt, sizeof(savedata_t), UI_SortSaveGames);
}
#else
static void UI_ReadableSize(char* buf, int bufsize, int value)
{
	if (value > 1024 * 1024 * 1024)
	{
		// gigs
		Com_sprintf(buf, bufsize, "%d", value / (1024 * 1024 * 1024));
		Com_sprintf(buf + strlen(buf), bufsize - strlen(buf), ".%02d GB",
			value % (1024 * 1024 * 1024) * 100 / (1024 * 1024 * 1024));
	}
	else if (value > 1024 * 1024)
	{
		// megs
		Com_sprintf(buf, bufsize, "%d", value / (1024 * 1024));
		Com_sprintf(buf + strlen(buf), bufsize - strlen(buf), ".%02d MB",
			value % (1024 * 1024) * 100 / (1024 * 1024));
	}
	else if (value > 1024)
	{
		// kilos
		Com_sprintf(buf, bufsize, "%d KB", value / 1024);
	}
	else
	{
		// bytes
		Com_sprintf(buf, bufsize, "%d bytes", value);
	}
}

// Assumes time is in msec
static void UI_PrintTime(char* buf, int bufsize, int time)
{
	time /= 1000; // change to seconds

	if (time > 3600)
	{
		// in the hours range
		Com_sprintf(buf, bufsize, "%d hr %2d min", time / 3600, time % 3600 / 60);
	}
	else if (time > 60)
	{
		// mins
		Com_sprintf(buf, bufsize, "%2d min %2d sec", time / 60, time % 60);
	}
	else
	{
		// secs
		Com_sprintf(buf, bufsize, "%2d sec", time);
	}
}

void Text_PaintCenter(float x, float y, float scale, vec4_t color, const char* text, float adjust, int i_menu_font)
{
	const int len = Text_Width(text, scale, i_menu_font);
	Text_Paint(x - len / 2.0f, y, scale, color, text, 0, 0, ITEM_TEXTSTYLE_SHADOWEDMORE, i_menu_font);
}

static void UI_DisplayDownloadInfo(const char* downloadName, float centerPoint, float yStart, float scale,
	int i_menu_font)
{
	char sDownLoading[256] = { 0 };
	char sEstimatedTimeLeft[256] = { 0 };
	char sTransferRate[256] = { 0 };
	char sOf[20] = { 0 };
	char sCopied[256] = { 0 };
	char sSec[20] = { 0 };
	char dlSizeBuf[64] = { 0 }, totalSizeBuf[64] = { 0 };

	const vec4_t colorLtGreyAlpha = { 0, 0, 0, .5 };

	UI_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, colorLtGreyAlpha);

	const char* s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 0); // "Downloading:"
	Q_strncpyz(sDownLoading, s ? s : "", sizeof sDownLoading);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 1); // "Estimated time left:"
	Q_strncpyz(sEstimatedTimeLeft, s ? s : "", sizeof sEstimatedTimeLeft);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 2); // "Transfer rate:"
	Q_strncpyz(sTransferRate, s ? s : "", sizeof sTransferRate);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 3); // "of"
	Q_strncpyz(sOf, s ? s : "", sizeof sOf);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 4); // "copied"
	Q_strncpyz(sCopied, s ? s : "", sizeof sCopied);
	s = GetCRDelineatedString("MENUS", "DOWNLOAD_STUFF", 5); // "sec."
	Q_strncpyz(sSec, s ? s : "", sizeof sSec);

	const int downloadSize = trap->Cvar_VariableValue("cl_downloadSize");
	const int downloadCount = trap->Cvar_VariableValue("cl_downloadCount");
	const int downloadTime = trap->Cvar_VariableValue("cl_downloadTime");

	const int leftWidth = 320;

	UI_SetColor(colorWhite);

	Text_PaintCenter(centerPoint, yStart + 112, scale, colorWhite, sDownLoading, 0, i_menu_font);
	Text_PaintCenter(centerPoint, yStart + 192, scale, colorWhite, sEstimatedTimeLeft, 0, i_menu_font);
	Text_PaintCenter(centerPoint, yStart + 248, scale, colorWhite, sTransferRate, 0, i_menu_font);

	if (downloadSize > 0)
	{
		s = va("%s (%d%%)", downloadName, (int)((float)downloadCount * 100.0f / downloadSize));
	}
	else
	{
		s = downloadName;
	}

	Text_PaintCenter(centerPoint, yStart + 136, scale, colorWhite, s, 0, i_menu_font);

	UI_ReadableSize(dlSizeBuf, sizeof dlSizeBuf, downloadCount);
	UI_ReadableSize(totalSizeBuf, sizeof totalSizeBuf, downloadSize);

	if (downloadCount < 4096 || !downloadTime)
	{
		Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, "estimating", 0, i_menu_font);
		Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
			va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
	}
	else
	{
		int xferRate = 0;
		char xferRateBuf[64] = { 0 };
		if ((uiInfo.uiDC.realTime - downloadTime) / 1000)
		{
			xferRate = downloadCount / ((uiInfo.uiDC.realTime - downloadTime) / 1000);
		}
		else
		{
			xferRate = 0;
		}
		UI_ReadableSize(xferRateBuf, sizeof xferRateBuf, xferRate);

		// Extrapolate estimated completion time
		if (downloadSize && xferRate)
		{
			char dlTimeBuf[64] = { 0 };
			const int n = downloadSize / xferRate; // estimated time for entire d/l in secs

			// We do it in K (/1024) because we'd overflow around 4MB
			UI_PrintTime(dlTimeBuf, sizeof dlTimeBuf,
				(n - downloadCount / 1024 * n / (downloadSize / 1024)) * 1000);

			Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, dlTimeBuf, 0, i_menu_font);
			Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
				va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
		}
		else
		{
			Text_PaintCenter(leftWidth, yStart + 216, scale, colorWhite, "estimating", 0, i_menu_font);
			if (downloadSize)
			{
				Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite,
					va("(%s %s %s %s)", dlSizeBuf, sOf, totalSizeBuf, sCopied), 0, i_menu_font);
			}
			else
			{
				Text_PaintCenter(leftWidth, yStart + 160, scale, colorWhite, va("(%s %s)", dlSizeBuf, sCopied), 0,
					i_menu_font);
			}
		}

		if (xferRate)
		{
			Text_PaintCenter(leftWidth, yStart + 272, scale, colorWhite, va("%s/%s", xferRateBuf, sSec), 0,
				i_menu_font);
		}
	}
}

/*
========================
UI_DrawConnectScreen

This will also be overlaid on the cgame info screen during loading
to prevent it from blinking away too rapidly on local or lan games.
========================
*/
static void UI_DrawConnectScreen(qboolean overlay)
{
	const char* s = NULL;
	uiClientState_t cstate = { 0 };
	char info[MAX_INFO_VALUE] = { 0 };
	float centerPoint = 0.0f, yStart = 0.0f, scale = 0.0f;

	char sStringEdTemp[256] = { 0 };

	menuDef_t* menu = Menus_FindByName("Connect");

	if (!overlay && menu)
	{
		Menu_Paint(menu, qtrue);
	}

	if (!overlay)
	{
		centerPoint = 320;
		yStart = 130;
		scale = 1.0f; // -ste
	}
	else
	{
		centerPoint = 320;
		yStart = 32;
		scale = 1.0f; // -ste
		return;
	}

	// see what information we should display
	trap->GetClientState(&cstate);

	info[0] = '\0';
	if (trap->GetConfigString(CS_SERVERINFO, info, sizeof info))
	{
		trap->SE_GetStringTextString("MENUS_LOADING_MAPNAME", sStringEdTemp, sizeof sStringEdTemp);
		Text_PaintCenter(centerPoint, yStart, scale, colorWhite,
			va(/*"Loading %s"*/sStringEdTemp, Info_ValueForKey(info, "mapname")), 0, FONT_SMALL2);
	}

	if (!Q_stricmp(cstate.servername, "localhost"))
	{
		trap->SE_GetStringTextString("MD_MENU_MP_STARTING_UP", sStringEdTemp, sizeof sStringEdTemp);
		Text_PaintCenter(centerPoint, yStart + 48, scale, colorWhite, sStringEdTemp, ITEM_TEXTSTYLE_SHADOWEDMORE,
			FONT_SMALL2);
	}
	else
	{
		char text[256] = { 0 };
		trap->SE_GetStringTextString("MENUS_CONNECTING_TO", sStringEdTemp, sizeof sStringEdTemp);
		Q_strncpyz(text, va(/*"Connecting to %s"*/sStringEdTemp, cstate.servername), sizeof text);
		Text_PaintCenter(centerPoint, yStart + 48, scale, colorWhite, text, ITEM_TEXTSTYLE_SHADOWEDMORE,
			FONT_SMALL2);
	}

	// display global MOTD at bottom
	Text_PaintCenter(centerPoint, 425, scale, colorWhite, Info_ValueForKey(cstate.updateInfoString, "motd"), 0,
		FONT_SMALL2);
	// print any server info (server full, bad version, etc)
	if (cstate.connState < CA_CONNECTED)
	{
		Text_PaintCenter(centerPoint, yStart + 176, scale, colorWhite, cstate.messageString, 0, FONT_SMALL2);
	}

	switch (cstate.connState)
	{
	case CA_CONNECTING:
	{
		trap->SE_GetStringTextString("MENUS_AWAITING_CONNECTION", sStringEdTemp, sizeof sStringEdTemp);
		s = va(/*"Awaiting connection...%i"*/sStringEdTemp, cstate.connectPacketCount);
	}
	break;
	case CA_CHALLENGING:
	{
		trap->SE_GetStringTextString("MENUS_AWAITING_CHALLENGE", sStringEdTemp, sizeof sStringEdTemp);
		s = va(/*"Awaiting challenge...%i"*/sStringEdTemp, cstate.connectPacketCount);
	}
	break;
	case CA_CONNECTED:
	{
		char downloadName[MAX_INFO_VALUE] = { 0 };

		trap->Cvar_VariableStringBuffer("cl_downloadName", downloadName, sizeof downloadName);
		if (*downloadName)
		{
			UI_DisplayDownloadInfo(downloadName, centerPoint, yStart, scale, FONT_SMALL2);
			return;
		}
	}
	trap->SE_GetStringTextString("MENUS_AWAITING_GAMESTATE", sStringEdTemp, sizeof sStringEdTemp);
	s = /*"Awaiting gamestate..."*/sStringEdTemp;
	break;
	case CA_LOADING:
		return;
	case CA_PRIMED:
		return;
	default:
		return;
	}

	if (Q_stricmp(cstate.servername, "localhost"))
	{
		Text_PaintCenter(centerPoint, yStart + 80, scale, colorWhite, s, 0, FONT_SMALL2);
	}
	// password required / connection rejected information goes here
}

/*
=================
ArenaServers_StopRefresh
=================
*/
static void UI_StopServerRefresh(void)
{
	if (!uiInfo.serverStatus.refreshActive)
	{
		// not currently refreshing
		return;
	}
	uiInfo.serverStatus.refreshActive = qfalse;
	Com_Printf("%d servers listed in browser with %d players.\n",
		uiInfo.serverStatus.numDisplayServers,
		uiInfo.serverStatus.numPlayersOnServers);
	const int count = trap->LAN_GetServerCount(UI_SourceForLAN());
	if (count - uiInfo.serverStatus.numDisplayServers > 0)
	{
		Com_Printf("%d servers not listed due to filters, packet loss, invalid info, or pings higher than %d\n",
			count - uiInfo.serverStatus.numDisplayServers,
			(int)trap->Cvar_VariableValue("cl_maxPing"));
	}
}

/*
=================
UI_DoServerRefresh
=================
*/
static void UI_DoServerRefresh(void)
{
	qboolean wait = qfalse;

	if (!uiInfo.serverStatus.refreshActive)
	{
		return;
	}
	if (ui_netSource.integer != UIAS_FAVORITES)
	{
		if (ui_netSource.integer == UIAS_LOCAL)
		{
			if (!trap->LAN_GetServerCount(AS_LOCAL))
			{
				wait = qtrue;
			}
		}
		else
		{
			if (trap->LAN_GetServerCount(AS_GLOBAL) < 0)
			{
				wait = qtrue;
			}
		}
	}

	if (uiInfo.uiDC.realTime < uiInfo.serverStatus.refreshtime)
	{
		if (wait)
		{
			return;
		}
	}

	// if still trying to retrieve pings
	if (trap->LAN_UpdateVisiblePings(UI_SourceForLAN()))
	{
		uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
	}
	else if (!wait)
	{
		// get the last servers in the list
		UI_BuildServerDisplayList(2);
		// stop the refresh
		UI_StopServerRefresh();
	}
	//
	UI_BuildServerDisplayList(qfalse);
}

/*
=================
UI_StartServerRefresh
=================
*/
static void UI_StartServerRefresh(qboolean full)
{
	qtime_t q = { 0 };
	trap->RealTime(&q);
	trap->Cvar_Set(va("ui_lastServerRefresh_%i", ui_netSource.integer),
		va("%s-%i, %i @ %i:%02i", GetMonthAbbrevString(q.tm_mon), q.tm_mday, 1900 + q.tm_year, q.tm_hour,
			q.tm_min));

	if (!full)
	{
		UI_UpdatePendingPings();
		return;
	}

	uiInfo.serverStatus.refreshActive = qtrue;
	uiInfo.serverStatus.nextDisplayRefresh = uiInfo.uiDC.realTime + 1000;
	// clear number of displayed servers
	uiInfo.serverStatus.numDisplayServers = 0;
	uiInfo.serverStatus.numPlayersOnServers = 0;
	const int lanSource = UI_SourceForLAN();
	// mark all servers as visible so we store ping updates for them
	trap->LAN_MarkServerVisible(lanSource, -1, qtrue);
	// reset all the pings
	trap->LAN_ResetPings(lanSource);
	//
	if (ui_netSource.integer == UIAS_LOCAL)
	{
		trap->Cmd_ExecuteText(EXEC_NOW, "localservers\n");
		uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 1000;
		return;
	}

	uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime + 5000;
	if (ui_netSource.integer >= UIAS_GLOBAL1 && ui_netSource.integer <= UIAS_GLOBAL5)
	{
		char* ptr = UI_Cvar_VariableString("debug_protocol");
		if (strlen(ptr))
		{
			trap->Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %s full empty\n", ui_netSource.integer - 1, ptr));
		}
		else
		{
			trap->Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %d full empty\n", ui_netSource.integer - 1,
				(int)trap->Cvar_VariableValue("protocol")));
		}
	}
}

/*
============
GetModuleAPI
============
*/

uiImport_t* trap = NULL;

Q_EXPORT uiExport_t* QDECL GetModuleAPI(int apiVersion, uiImport_t * import)
{
	static uiExport_t uie = { 0 };

	assert(import);
	trap = import;
	Com_Printf = trap->Print;
	Com_Error = trap->Error;

	memset(&uie, 0, sizeof uie);

	if (apiVersion != UI_API_VERSION)
	{
		trap->Print("Mismatched UI_API_VERSION: expected %i, got %i\n", UI_API_VERSION, apiVersion);
		return NULL;
	}

	uie.Init = UI_Init;
	uie.Shutdown = UI_Shutdown;
	uie.KeyEvent = UI_KeyEvent;
	uie.MouseEvent = UI_MouseEvent;
	uie.Refresh = UI_Refresh;
	uie.IsFullscreen = Menus_AnyFullScreenVisible;
	uie.SetActiveMenu = UI_SetActiveMenu;
	uie.ConsoleCommand = UI_ConsoleCommand;
	uie.DrawConnectScreen = UI_DrawConnectScreen;
	uie.MenuReset = Menu_Reset;

	return &uie;
}

/*
============
vmMain
============
*/

Q_EXPORT intptr_t vmMain(int command, intptr_t arg0, intptr_t arg1, intptr_t arg2, intptr_t arg3, intptr_t arg4,
	intptr_t arg5, intptr_t arg6, intptr_t arg7, intptr_t arg8, intptr_t arg9, intptr_t arg10,
	intptr_t arg11)
{
	switch (command)
	{
	case UI_GETAPIVERSION:
		return UI_LEGACY_API_VERSION;

	case UI_INIT:
		UI_Init(arg0);
		return 0;

	case UI_SHUTDOWN:
		UI_Shutdown();
		return 0;

	case UI_KEY_EVENT:
		UI_KeyEvent(arg0, arg1);
		return 0;

	case UI_MOUSE_EVENT:
		UI_MouseEvent(arg0, arg1);
		return 0;

	case UI_REFRESH:
		UI_Refresh(arg0);
		return 0;

	case UI_IS_FULLSCREEN:
		return Menus_AnyFullScreenVisible();

	case UI_SET_ACTIVE_MENU:
		UI_SetActiveMenu(arg0);
		return 0;

	case UI_CONSOLE_COMMAND:
		return UI_ConsoleCommand(arg0);

	case UI_DRAW_CONNECT_SCREEN:
		UI_DrawConnectScreen(arg0);
		return 0;

	case UI_MENU_RESET:
		Menu_Reset();
		return 0;
	default:;
	}

	return -1;
}
#endif