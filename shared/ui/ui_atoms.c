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

/**********************************************************************
	UI_ATOMS.C

	User interface building blocks and support functions.
**********************************************************************/

#include "server/exe_headers.h"

#include "ui/ui_local.h"
#include "ui/ui_pazaak.h"
#include "ui/gameinfo.h"
#include "qcommon/stv_version.h"

uiimport_t ui;
uiStatic_t uis;

//externs
static void UI_LoadMenu_f();
static void UI_SaveMenu_f();

//locals

/*
=================
UI_ForceMenuOff
=================
*/
void UI_ForceMenuOff()
{
	ui.Key_SetCatcher(ui.Key_GetCatcher() & ~KEYCATCH_UI);
	ui.Key_ClearStates();
	ui.Cvar_Set("cl_paused", "0");
}

/*
=================
UI_SetActiveMenu -
	this should be the ONLY way the menu system is brought up

=================
*/
void UI_SetActiveMenu(const char* menuname, const char* menuID)
{
	// this should be the ONLY way the menu system is brought up (besides the UI_ConsoleCommand below)

	if (cls.state != CA_DISCONNECTED && !ui.SG_GameAllowedToSaveHere(qtrue)) //don't check full sytem, only if incamera
	{
		return;
	}

	if (!menuname)
	{
		UI_ForceMenuOff();
		return;
	}

	//make sure force-speed and slowmodeath doesn't slow down menus - NOTE: they should reset the timescale when the game un-pauses
	Cvar_SetValue("timescale", 1.0f);

	UI_Cursor_Show(qtrue);

	// enusure minumum menu data is cached
	Menu_Cache();

	if (Q_stricmp(menuname, "mainMenu") == 0)
	{
		UI_MainMenu();
		return;
	}

	if (Q_stricmp(menuname, "ingame") == 0)
	{
		ui.Cvar_Set("cl_paused", "1");
		UI_InGameMenu(menuID);
		return;
	}

	if (Q_stricmp(menuname, "datapad") == 0)
	{
		ui.Cvar_Set("cl_paused", "1");
		UI_DataPadMenu();
		return;
	}
	if (Q_stricmp(menuname, "missionfailed_menu") == 0)
	{
		Menus_CloseAll();
		Menus_ActivateByName("missionfailed_menu");
		ui.Key_SetCatcher(KEYCATCH_UI);
	}
}

/*
=================
UI_Argv
=================
*/
static char* UI_Argv(const int arg)
{
	static char buffer[MAX_STRING_CHARS];

	ui.Argv(arg, buffer, sizeof(buffer));

	return buffer;
}

/*
=================
UI_Cvar_VariableString
=================
*/
char* UI_Cvar_VariableString(const char* var_name)
{
	static char buffer[MAX_STRING_CHARS];

	ui.Cvar_VariableStringBuffer(var_name, buffer, sizeof(buffer));

	return buffer;
}

/*
=================
UI_Cache
=================
*/
static void UI_Cache_f()
{
	Menu_Cache();
	for (int index = 0; index < 5; index++)
	{
		extern const char* kyleForceStatusSounds[];
		extern const char* lukeForceStatusSounds[];
		DC->registerSound(lukeForceStatusSounds[index], qfalse);
		DC->registerSound(kyleForceStatusSounds[index], qfalse);
	}
	for (int index = 1; index <= 18; index++)
	{
		DC->registerSound(va("sound/chars/storyinfo/%d", index), qfalse);
	}
	trap_S_RegisterSound("sound/chars/kyle/04kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/05kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/07kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/14kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/21kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/24kyk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/kyle/25kyk001.mp3", qfalse);

	trap_S_RegisterSound("sound/chars/luke/06luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/08luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/22luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/luke/23luk001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/12pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/15pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/protocol/16pro001.mp3", qfalse);
	trap_S_RegisterSound("sound/chars/wedge/13wea001.mp3", qfalse);

	Menus_ActivateByName("ingameMissionSelect1");
	Menus_ActivateByName("ingameMissionSelect2");
	Menus_ActivateByName("ingameMissionSelect3");
}

/*
=================
UI_ConsoleCommand
=================
*/
void UI_Load(); //in UI_main.cpp

#ifdef NEW_FEEDER
void UI_OpenMenu_f(void) {
	Menus_CloseAll();
	if (Menus_ActivateByName(UI_Argv(1)))
		trap_Key_SetCatcher(KEYCATCH_UI);
}
#endif

qboolean UI_ConsoleCommand()
{
	if (UI_Pazaak_ConsoleCommand(UI_Argv(0)))
	{
		return qtrue; // uipzk_start, uipzk_stop
	}

	if (!ui.SG_GameAllowedToSaveHere(qtrue)) //only check if incamera
	{
		return qfalse;
	}

	const char* cmd = UI_Argv(0);

	if (Q_stricmp(cmd, "ui_cache") && Q_stricmp(cmd, "levelselect") && Q_stricmp(cmd, "ui_teamOrders")
		&& Q_stricmp(cmd, "ui_report") && Q_stricmp(cmd, "ui_load") && Q_stricmp(cmd, "ui_openmenu"))
	{
		return qfalse; // a command of the game: it comes by here on its way, and Menu_Cache loaded a picture of the menu for it in the middle of a fight
	}

	// ensure minimum menu data is available
	Menu_Cache();

	if (Q_stricmp(cmd, "ui_cache") == 0)
	{
		UI_Cache_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "levelselect") == 0)
	{
		UI_LoadMenu_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_teamOrders") == 0)
	{
		UI_SaveMenu_f();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_report") == 0)
	{
		UI_Report();
		return qtrue;
	}

	if (Q_stricmp(cmd, "ui_load") == 0)
	{
		UI_Load();
		return qtrue;
	}
#ifdef NEW_FEEDER
	if (Q_stricmp(cmd, "ui_openmenu") == 0)
	{
		UI_OpenMenu_f();
		return qtrue;
	}
#endif

	return qfalse;
}

/*
=================
UI_Init
=================
*/
void UI_Init(const int apiVersion, const uiimport_t* uiimport, const qboolean inGameLoad)
{
	ui = *uiimport;

	if (apiVersion != UI_API_VERSION)
	{
		ui.Error(ERR_FATAL, "Bad UI_API_VERSION: expected %i, got %i\n", UI_API_VERSION, apiVersion);
	}

	// get static data (glconfig, media)
	ui.GetGlconfig(&uis.glconfig);

	uis.scaley = uis.glconfig.vidHeight * (1.0 / 480.0);
	uis.scalex = uis.glconfig.vidWidth * (1.0 / 640.0);

	Menu_Cache();

	ui.Cvar_Create("cg_drawCrosshair", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_marks", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("s_language", "english", CVAR_ARCHIVE | CVAR_NORESTART);
	ui.Cvar_Create("g_char_model", "jedi_hm", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_head", "head_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_torso", "torso_b1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_skin_legs", "lower_d1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_red", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_green", "255", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_char_color_blue", "0", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber_type", "single", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber", "single_1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber2", "", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber_color", "green", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_saber2_color", "yellow", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	ui.Cvar_Create("g_NPCsaber", "single_1", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_NPCsabertwo", "", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_NPCsabercolor", "red", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("g_NPCsabertwocolor", "red", CVAR_ARCHIVE | CVAR_SAVEGAME | CVAR_NORESTART);

	ui.Cvar_Create("ui_forcepower_inc", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("tier_storyinfo", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("tiers_complete", "", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("ui_prisonerobj_currtotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);
	ui.Cvar_Create("ui_prisonerobj_mintotal", "0", CVAR_ROM | CVAR_SAVEGAME | CVAR_NORESTART);

	ui.Cvar_Create("g_dismemberment", "3", CVAR_ARCHIVE); //0 = none, 1 = arms and hands, 2 = legs, 3 = waist and head
	ui.Cvar_Create("cg_gunAutoFirst", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_crosshairIdentifyTarget", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("g_subtitles", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_marks", "1", CVAR_ARCHIVE);
	ui.Cvar_Create("d_slowmodeath", "0", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_shadows", "3", CVAR_ARCHIVE);

	ui.Cvar_Create("cg_runpitch", "0.002", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_runroll", "0.005", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobup", "0.005", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobpitch", "0.002", CVAR_ARCHIVE);
	ui.Cvar_Create("cg_bobroll", "0.002", CVAR_ARCHIVE);

	ui.Cvar_Create("ui_disableWeaponSway", "0", CVAR_ARCHIVE);

	ui.Cvar_Create("d_slowmoaction", "1", CVAR_ARCHIVE);

	_UI_Init(inGameLoad);
}

/*
================
UI_DrawHandlePic
=================
*/
void UI_DrawHandlePic(const float x, const float y, float w, float h, const qhandle_t hShader)
{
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

/**********************************************************************
	UI_ATOMS.C

	User interface building blocks and support functions.
**********************************************************************/
#include "ui/ui_local.h"
#include "ui/ui_pazaak.h"

#define NUM_UI_ARGSTRS (4)
#define UI_ARGSTR_MASK (NUM_UI_ARGSTRS-1)
static char tempArgStrs[NUM_UI_ARGSTRS][MAX_STRING_CHARS];

static char* UI_Argv(int arg) {
	static int index = 0;
	char* s = tempArgStrs[index++ & UI_ARGSTR_MASK];
	trap->Cmd_Argv(arg, s, MAX_STRING_CHARS);
	return s;
}

#define NUM_UI_CVARSTRS (4)
static char tempCvarStrs[NUM_UI_CVARSTRS][MAX_CVAR_VALUE_STRING];

char* UI_Cvar_VariableString(const char* var_name) {
	static int index = 0;
	char* s = tempCvarStrs[index++ & UI_ARGSTR_MASK];
	trap->Cvar_VariableStringBuffer(var_name, s, MAX_CVAR_VALUE_STRING);
	return s;
}

static void	UI_Cache_f(void) {
	Display_CacheAll();
	if (trap->Cmd_Argc() == 2) {
		for (int index = 0; index < uiInfo.q3HeadCount; index++) {
			trap->Print("model %s\n", uiInfo.q3HeadNames[index]);
		}
	}
}

static void UI_OpenMenu_f(void) {
	Menus_CloseAll();
	if (Menus_ActivateByName(UI_Argv(1)))
		trap->Key_SetCatcher(KEYCATCH_UI);
}

static void UI_OpenSiegeMenu_f(void) {
	if (trap->Cvar_VariableValue("g_gametype") == GT_SIEGE) {
		Menus_CloseAll();
		if (Menus_ActivateByName(UI_Argv(1)))
			trap->Key_SetCatcher(KEYCATCH_UI);
	}
}

typedef struct consoleCommand_s {
	const char* cmd;
	void		(*func)(void);
} consoleCommand_t;

static int cmdcmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((consoleCommand_t*)b)->cmd);
}

static consoleCommand_t	commands[] = {
	{ "ui_cache",			UI_Cache_f },
	{ "ui_load",			UI_Load },
	{ "ui_openmenu",		UI_OpenMenu_f },
	{ "ui_opensiegemenu",	UI_OpenSiegeMenu_f },
	{ "ui_report",			UI_Report },
};

static const size_t num_commands = ARRAY_LEN(commands);

/*
=================
UI_ConsoleCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
qboolean UI_ConsoleCommand(int cmd) {
	// as UI_Refresh: no previous time yet (realTime 0) = no frame time, and never a negative or huge one
	uiInfo.uiDC.frameTime = uiInfo.uiDC.realTime ? cmd - uiInfo.uiDC.realTime : 0;
	if (uiInfo.uiDC.frameTime < 0)
		uiInfo.uiDC.frameTime = 0;
	else if (uiInfo.uiDC.frameTime > 1000)
		uiInfo.uiDC.frameTime = 1000;
	uiInfo.uiDC.realTime = cmd;

	if (UI_Pazaak_ConsoleCommand(UI_Argv(0)))
	{
		return qtrue; // uipzk
	}

	const consoleCommand_t* command = (consoleCommand_t*)Q_LinearSearch(UI_Argv(0), commands, num_commands,
		sizeof commands[0], cmdcmp);

	if (!command)
		return qfalse;

	command->func();
	return qtrue;
}

void UI_DrawHandlePic(float x, float y, float w, float h, qhandle_t hShader) {
#endif
	float s0 = 0.0f;
	float s1 = 0.0f;
	float t0 = 0.0f;
	float t1 = 0.0f;

	if (w < 0) {	// flip about vertical
		// flip about horizontal
		w = -w;
		s0 = 1;
		s1 = 0;
	}
	else
	{
		s0 = 0;
		s1 = 1;
	}

	if (h < 0) {	// flip about horizontal
		// flip about vertical
		h = -h;
		t0 = 1;
		t1 = 0;
	}
	else
	{
		t0 = 0;
		t1 = 1;
	}

#ifdef SP_GAME
	ui.R_DrawStretchPic(x, y, w, h, s0, t0, s1, t1, hShader);
#else
	trap->R_DrawStretchPic(x, y, w, h, s0, t0, s1, t1, hShader);
#endif
}

/*
================
UI_FillRect

Coordinates are 640*480 virtual values
=================
*/
#ifdef SP_GAME
void UI_FillRect(const float x, const float y, const float width, const float height, const float* color)
{
	ui.R_SetColor(color);

	ui.R_DrawStretchPic(x, y, width, height, 0, 0, 0, 0, uis.whiteShader);

	ui.R_SetColor(nullptr);
}

/*
=================
UI_UpdateScreen
=================
*/
void UI_UpdateScreen()
{
	ui.UpdateScreen();
}

/*
===============
UI_LoadMenu_f
===============
*/
static void UI_LoadMenu_f()
{
	trap_Key_SetCatcher(KEYCATCH_UI);
	Menus_ActivateByName("ingameloadMenu");
}

/*
===============
UI_SaveMenu_f
===============
*/
static void UI_SaveMenu_f()
{
	if (com_outcast && com_outcast->integer == 1) // JKO: grab the game view for the save game screenshot
	{
		ui.PrecacheScreenshot();
	}

	trap_Key_SetCatcher(KEYCATCH_UI);
	Menus_ActivateByName("ingamesaveMenu");
}

//--------------------------------------------

/*
=================
UI_SetColor
=================
*/
void UI_SetColor(const float* rgba)
{
	trap_R_SetColor(rgba);
}

/*
=================
UI_RegisterFont
=================
*/

int UI_RegisterFont(const char* fontName)
{
	int iFontIndex = ui.R_RegisterFont(fontName);
	if (iFontIndex == 0)
	{
		iFontIndex = ui.R_RegisterFont("ergoec"); // fall back
	}

	return iFontIndex;
}
#else
void UI_FillRect(float x, float y, float width, float height, const float* color) {
	trap->R_SetColor(color);
	trap->R_DrawStretchPic(x, y, width, height, 0, 0, 0, 0, uiInfo.uiDC.whiteShader);
	trap->R_SetColor(NULL);
}
#endif
