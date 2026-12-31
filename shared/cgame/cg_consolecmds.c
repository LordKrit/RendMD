#include "game/shr_names.h"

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

// cg_consolecmds.c -- text commands typed in at the local console, or
// executed by a key binding

#include "cgame/cg_media.h"	//just for cgs....
#include "cgame/cg_face.h"
void CG_NextInventory_f();
void CG_PrevInventory_f();
void CG_SelectForcePower_f();
void CG_NextForcePower_f();
void CG_PrevForcePower_f();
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

// cg_consolecmds.c -- text commands typed in at the local console, or
// executed by a key binding

#include "cgame/cg_local.h"
#include "cgame/cg_face.h"
#include "game/bg_saga.h"
#include "ui/ui_shared.h"
#include <qcommon/q_string.h>
#endif

/*
=================
CG_TargetCommand_f

=================
*/
void CG_TargetCommand_f(void)
{
	char test[4] = { 0 };

	const int target_num = CG_CrosshairPlayer();
	if (target_num == -1)
	{
		return;
	}

	cgi_Argv(1, test, 4);
	cgi_SendClientCommand(va("gc %i %i", target_num, atoi(test)));
}

#ifndef SP_GAME
/*
=================
CG_SizeUp_f

Keybinding command
=================
*/
static void CG_SizeUp_f(void)
{
	trap->Cvar_Set("cg_viewsize", va("%i", Q_min(cg_viewsize.integer + 10, 100)));
}

/*
=================
CG_SizeDown_f

Keybinding command
=================
*/
static void CG_SizeDown_f(void)
{
	trap->Cvar_Set("cg_viewsize", va("%i", Q_max(cg_viewsize.integer - 10, 30)));
}
#endif

/*
=============
CG_Viewpos_f

Debugging command to print the current position
=============
*/
static void CG_Viewpos_f(void)
{
	SHR_CG_Printf("%s (%i %i %i) : %i %i %i\n", cgs.mapname, (int)(cg.refdef.vieworg[0]),
		(int)(cg.refdef.vieworg[1]), (int)(cg.refdef.vieworg[2]),
		(int)(cg.SHR_refdefViewAngles[PITCH]),
		(int)(cg.SHR_refdefViewAngles[YAW]), (int)(cg.SHR_refdefViewAngles[ROLL]));
}

#ifdef SP_GAME
void CG_WriteCam_f()
{
	char text[1024] = {};
	static int num_cams;

	num_cams++;

	const char* targetname = CG_Argv(1);

	if (!targetname || !targetname[0])
	{
		targetname = "nameme!";
	}

	CG_Printf("Camera #%d ('%s') written to: ", num_cams, targetname);
	Com_sprintf(text, sizeof text,
		"//entity %d\n{\n\"classname\"	\"ref_tag\"\n\"targetname\"	\"%s\"\n\"origin\" \"%i %i %i\"\n\"angles\" \"%i %i %i\"\n\"fov\" \"%i\"\n}\n",
		num_cams, targetname, static_cast<int>(cg.refdef.vieworg[0]), static_cast<int>(cg.refdef.vieworg[1]),
		static_cast<int>(cg.refdef.vieworg[2]), static_cast<int>(cg.refdefViewAngles[0]),
		static_cast<int>(cg.refdefViewAngles[1]), static_cast<int>(cg.refdefViewAngles[2]), cg_fov.integer);
	gi.WriteCam(text);
}

void Lock_Disable()
{
	player_locked = qfalse;
}

void CG_ToggleBinoculars()
{
	if (in_camera || !cg.snap)
	{
		return;
	}

	if (cg.zoomMode == 0 || cg.zoomMode >= 2) // not zoomed or currently zoomed with the disruptor or LA goggles
	{
		if (cg.snap->ps.saber[0].Active() && cg.snap->ps.saberInFlight || cg.snap->ps.stats[STAT_HEALTH] <= 0)
		{
			return;
		}

		if (cg.snap->ps.viewEntity || cg_entities[cg.snap->ps.clientNum].currentState.eFlags & (EF_LOCKED_TO_WEAPON |
			EF_IN_ATST))
		{
			// can't zoom when you have a viewEntity or driving an atst or in an emplaced gun
			return;
		}

		cg.zoomMode = 1;
		cg.zoomLocked = qfalse;

		if (cg.weaponSelect == WP_SABER)
		{
			cg.weaponSelect = WP_NONE;
		}

		if (cg.snap->ps.batteryCharge)
		{
			// when you have batteries, you can actually zoom in
			cg_zoomFov = 40.0f;
		}
		else if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			cg_zoomFov = cg.overrides.fov;
		}
		else
		{
			cg_zoomFov = cg_fov.value;
		}
#else
//==========================================================================

void CG_ToggleBinoculars(const centity_t * cent, const int force_zoom)
{
	if (cent->currentState.number != cg.snap->ps.clientNum
		|| cgs.laGogglesMap) // (the light amp goggles: the server's "lagoggles" puts them on, with the sound)
	{
		return;
	}

	if (cg.snap->ps.weaponstate != WEAPON_READY)
	{
		//So we can't fool it and reactivate while switching to the saber or something.
		return;
	}

	if (force_zoom)
	{
		if (force_zoom == 2)
		{
			cg.snap->ps.zoomMode = 0;
		}
		else if (force_zoom == 1)
		{
			cg.snap->ps.zoomMode = 2;
		}
	}

	if (cg.snap->ps.zoomMode == 0)
	{
#endif

		cgi_S_StartSound(NULL, cg.snap->ps.clientNum, CHAN_AUTO, cgs.media.zoomStart);
	}
#ifdef SP_GAME
	else
	{
		cg.zoomMode = 0;
		cg.zoomTime = cg.time;
		cgi_S_StartSound(NULL, cg.snap->ps.clientNum, CHAN_AUTO, cgs.media.zoomEnd);

		if (cg.weaponSelect == WP_NONE && cg.snap->ps.weapons[WP_SABER])
		{
			// FIXME: this is pretty damn ugly but whatever
			cg.weaponSelect = WP_SABER;
		}
	}
}

void CG_ToggleLAGoggles()
{
	if (in_camera || !cg.snap)
	{
		return;
	}

	if (cg.zoomMode == 0 || cg.zoomMode < 3) // not zoomed or currently zoomed with the disruptor or regular binoculars
	{
		if (cg.snap->ps.saber[0].Active() && cg.snap->ps.saberInFlight || cg.snap->ps.stats[STAT_HEALTH] <= 0)
		{
			//can't select binoculars when throwing saber
			//FIXME: indicate this to the player
			return;
		}

		if (cg.snap->ps.viewEntity || cg_entities[cg.snap->ps.clientNum].currentState.eFlags & (EF_LOCKED_TO_WEAPON |
			EF_IN_ATST))
		{
			// can't zoom when you have a viewEntity or driving an atst or in an emplaced gun
			return;
		}

		cg.zoomMode = 3;
		cg.zoomLocked = qfalse;
		if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			cg_zoomFov = cg.overrides.fov;
		}
		else
		{
			cg_zoomFov = cg_fov.value; // does not zoom!!
		}

		cgi_S_StartSound(nullptr, cg.snap->ps.clientNum, CHAN_AUTO, cgs.media.zoomStart);
	}
	else
	{
		cg.zoomMode = 0;
		cg.zoomTime = cg.time;
		cgi_S_StartSound(nullptr, cg.snap->ps.clientNum, CHAN_AUTO, cgs.media.zoomEnd);
	}
}
#else
	else if (cg.snap->ps.zoomMode == 2)
	{
		cgi_S_StartSound(NULL, cg.snap->ps.clientNum, CHAN_AUTO, cgs.media.zoomEnd);
	}
	}

/*
=================
CG_ScoresDown_f

=================
*/
static void CG_ScoresDown_f(void)
{
	CG_BuildSpectatorString();
	if (cg.scoresRequestTime + 2000 < cg.time)
	{
		// the scores are more than two seconds out of data,
		// so request new ones
		cg.scoresRequestTime = cg.time;
		trap->SendClientCommand("score");

		// leave the current scores up if they were already
		// displayed, but if this is the first hit, clear them out
		if (!cg.showScores)
		{
			cg.showScores = qtrue;
			cg.numScores = 0;
		}
	}
	else
	{
		// show the cached contents even if they just pressed if it
		// is within two seconds
		cg.showScores = qtrue;
	}
}

/*
=================
CG_ScoresUp_f

=================
*/
static void CG_ScoresUp_f(void)
{
	if (cg.showScores)
	{
		cg.showScores = qfalse;
		cg.scoreFadeTime = cg.time;
	}
}

void CG_ClientList_f(void)
{
	int count = 0;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		clientInfo_t* ci = &cgs.clientinfo[i];
		if (!ci->infoValid)
			continue;

		switch (ci->team)
		{
		case TEAM_FREE:
			Com_Printf("%2d " S_COLOR_YELLOW "F   " S_COLOR_WHITE "%s" S_COLOR_WHITE "%s\n", i, ci->name,
				ci->botSkill != -1 ? " (bot)" : "");
			break;

		case TEAM_RED:
			Com_Printf("%2d " S_COLOR_RED "R   " S_COLOR_WHITE "%s" S_COLOR_WHITE "%s\n", i,
				ci->name, ci->botSkill != -1 ? " (bot)" : "");
			break;

		case TEAM_BLUE:
			Com_Printf("%2d " S_COLOR_BLUE "B   " S_COLOR_WHITE "%s" S_COLOR_WHITE "%s\n", i,
				ci->name, ci->botSkill != -1 ? " (bot)" : "");
			break;

		default:
		case TEAM_SPECTATOR:
			Com_Printf("%2d " S_COLOR_YELLOW "S   " S_COLOR_WHITE "%s" S_COLOR_WHITE "%s\n", i, ci->name,
				ci->botSkill != -1 ? " (bot)" : "");
			break;
		}

		count++;
	}

	Com_Printf("Listed %2d clients\n", count);
}

static void CG_TellTarget_f(void)
{
	char command[MAX_SAY_TEXT + 10] = { 0 };
	char message[MAX_SAY_TEXT] = { 0 };

	const int clientNum = CG_CrosshairPlayer();
	if (clientNum == -1)
	{
		return;
	}

	trap->Cmd_Args(message, sizeof message);
	Com_sprintf(command, sizeof command, "tell %i %s", clientNum, message);
	trap->SendClientCommand(command);
}

static void CG_TellAttacker_f(void)
{
	char command[MAX_SAY_TEXT + 10] = { 0 };
	char message[MAX_SAY_TEXT] = { 0 };

	const int clientNum = CG_LastAttacker();
	if (clientNum == -1)
	{
		return;
	}

	trap->Cmd_Args(message, sizeof message);
	Com_sprintf(command, sizeof command, "tell %i %s", clientNum, message);
	trap->SendClientCommand(command);
}

/*
==================
CG_StartOrbit_f
==================
*/

static void CG_StartOrbit_f(void)
{
	char var[MAX_TOKEN_CHARS] = { 0 };

	trap->Cvar_VariableStringBuffer("developer", var, sizeof var);
	if (!atoi(var))
	{
		return;
	}
	if (cg_cameraOrbit.value != 0)
	{
		trap->Cvar_Set("cg_cameraOrbit", "0");
		trap->Cvar_Set("cg_thirdPerson", "0");
	}
	else
	{
		trap->Cvar_Set("cg_cameraOrbit", "5");
		trap->Cvar_Set("cg_thirdPerson", "1");
		trap->Cvar_Set("cg_thirdPersonAngle", "0");
		trap->Cvar_Set("cg_thirdPersonRange", "80");
	}
}

static void CG_SiegeBriefing_f(void)
{
	if (cgs.gametype != GT_SIEGE)
	{
		//Cannot be displayed unless in this gametype
		return;
	}

	const int team = cg.predictedPlayerState.persistant[PERS_TEAM];

	if (team != SIEGETEAM_TEAM1 &&
		team != SIEGETEAM_TEAM2)
	{
		//cannot be displayed if not on a valid team
		return;
	}

	CG_SiegeBriefingDisplay(team, 0);
}

static void CG_SiegeCvarUpdate_f(void)
{
	if (cgs.gametype != GT_SIEGE)
	{
		//Cannot be displayed unless in this gametype
		return;
	}

	const int team = cg.predictedPlayerState.persistant[PERS_TEAM];

	if (team != SIEGETEAM_TEAM1 &&
		team != SIEGETEAM_TEAM2)
	{
		//cannot be displayed if not on a valid team
		return;
	}

	CG_SiegeBriefingDisplay(team, 1);
}

static void CG_SiegeCompleteCvarUpdate_f(void)
{
	if (cgs.gametype != GT_SIEGE)
	{
		//Cannot be displayed unless in this gametype
		return;
	}

	// Set up cvars for both teams
	CG_SiegeBriefingDisplay(SIEGETEAM_TEAM1, 1);
	CG_SiegeBriefingDisplay(SIEGETEAM_TEAM2, 1);
}
#endif

void CG_LoadHud_f(void)
{
	const char* hud_set = cg_hudFiles.string;
	if (hud_set[0] == '\0')
	{
#ifdef SP_GAME
		hud_set = "ui/jahud.txt";
	}

	CG_LoadMenus(hud_set);
}

using consoleCommand_t = struct
{
	const char* cmd;
	void (*func)();
};

int cmdcmp(const void* a, const void* b)
{
	return Q_stricmp((const char*)(a), ((consoleCommand_t*)b)->cmd);
}

extern void CG_VehicleCam_f(); // (2026-12-14) cg_view.cpp

/* This array MUST be sorted correctly by alphabetical name field */
static consoleCommand_t commands[] = {
#else
		hud_set = "ui/MovieDuels-MP-Hud.txt";
}

	String_Init();
	Menu_Reset();
	CG_LoadMenus(hud_set);
}

/*
=================
CG_Weather_f

"weather <type>" sets the server's weather (for everybody, game Svcmd_Weather_f, host / admin / cheats only).
The in-game menu's weather selector runs "weather clear; wait 100; r_weather" after setting r_weather: that "clear"
is only meant for this client's view, so while the menu is up it just re-applies the weather this client shows.
(The renderers used to own "weather" and "r_weather" as local commands, which is why "weather acidrain" in a client
console never reached the game.)
=================
*/
static void CG_Weather_f(void)
{
	char args[MAX_STRING_CHARS] = { 0 };

	trap->Cmd_Args(args, sizeof args);

	const int catcher = trap->Key_GetCatcher();
	if (!Q_stricmp(args, "clear") && catcher & KEYCATCH_UI && !(catcher & KEYCATCH_CONSOLE))
	{
		CG_ApplyWeather();
		return;
	}

	if (!args[0])
	{
		trap->Print("Shown weather: r_weather %d (0 = the map's / server's, 1-9 own preset), cg_weather %d (0 = none)\n",
			r_weather.integer, cg_weather.integer);
	}

	trap->SendClientCommand(va("weather %s", args));
}

typedef struct consoleCommand_s
{
	const char* cmd;
	void (*func)(void);
} consoleCommand_t;

static int cmdcmp(const void* a, const void* b)
{
	return Q_stricmp((const char*)(a), ((consoleCommand_t*)b)->cmd);
}

// SP's datapad: the arrows of its menus (cg_newDraw.c)
extern void CG_DPNextWeapon_f(void);
extern void CG_DPPrevWeapon_f(void);
extern void CG_DPNextInventory_f(void);
extern void CG_DPPrevInventory_f(void);
extern void CG_DPNextForcePower_f(void);
extern void CG_DPPrevForcePower_f(void);
extern void CG_MissionObjectives_f(void); // (cg_servercmds.c: Missions, the objective list)

// SP's direct force power binds (SP force_stasis etc., DH 2026-11-12). MP has these powers but only through the force
// selection: holding the key selects the power and holds Use Force; letting go releases it and puts the old selection
// back (CG_ForceBind_Frame). The press and the release wait for the next picture: with it the new selection goes into the
// usercmd, and the button comes after it. (2026-12-26: they waited with "wait", which holds the commands back only once,
// and they run twice a frame. The power chosen before went off.)
static int cg_forceBindPower = -1; // power held through a bind, -1 = none
static qboolean cg_forceBindPress = qfalse; // Use Force goes down with the next picture
static qboolean cg_forceBindRelease = qfalse; // it goes up again with the one after
static int cg_forceBindPrev = -1; // the force selection before it
static int cg_forceBindRestoreTime = 0; // put cg_forceBindPrev back at this time

static void CG_ForceBind_Down(const int power)
{
	if (!cg.snap || cg.snap->ps.stats[STAT_HEALTH] <= 0 || !(cg.snap->ps.fd.forcePowersKnown & 1 << power))
	{
		return;
	}
	if (cg_forceBindPower == -1 && !cg_forceBindRestoreTime)
	{
		cg_forceBindPrev = cg.forceSelect;
	}
	cg_forceBindRestoreTime = 0;
	cg_forceBindPower = power;
	cg.forceSelect = power;
	cg.forcepowerSelectTime = cg.time;
	cg_forceBindPress = qtrue;
	cg_forceBindRelease = qfalse;
}

static void CG_ForceBind_Up(void)
{
	if (cg_forceBindPower == -1)
	{
		return;
	}
	cg_forceBindRelease = qtrue;
}

// called every frame from CG_DrawActiveFrame (cg_view.c), before the selection goes into the usercmd: put the player's
// own force selection back after a bind
void CG_ForceBind_Frame(void)
{
	if (cg_forceBindPower != -1)
	{
		cg.forceSelect = cg_forceBindPower;
		cg.forcepowerSelectTime = cg.time;
		if (cg_forceBindPress)
		{
			cg_forceBindPress = qfalse;
			trap->SendConsoleCommand("+useforce\n");
		}
		else if (cg_forceBindRelease)
		{
			cg_forceBindRelease = qfalse;
			cg_forceBindPower = -1;
			trap->SendConsoleCommand("-useforce\n");
			cg_forceBindRestoreTime = cg.time + 250; // after the release has reached the server
		}
		return;
	}
	if (cg_forceBindRestoreTime && cg.time >= cg_forceBindRestoreTime)
	{
		cg_forceBindRestoreTime = 0;
		if (cg_forceBindPrev >= 0 && cg.snap && cg.snap->ps.fd.forcePowersKnown & 1 << cg_forceBindPrev)
		{
			cg.forceSelect = cg_forceBindPrev;
			cg.forcepowerSelectTime = cg.time;
		}
		cg_forceBindPrev = -1;
	}
}

static void CG_ForceStasisDown_f(void) { CG_ForceBind_Down(FP_STASIS); }
static void CG_ForceDestructionDown_f(void) { CG_ForceBind_Down(FP_DESTRUCTION); }
static void CG_ForceGraspDown_f(void) { CG_ForceBind_Down(FP_GRASP); }
static void CG_ForceRepulseDown_f(void) { CG_ForceBind_Down(FP_REPULSE); }
static void CG_ForceFearDown_f(void) { CG_ForceBind_Down(FP_FEAR); }
static void CG_ForceDeadlySightDown_f(void) { CG_ForceBind_Down(FP_DEADLYSIGHT); }
static void CG_ForceBlastDown_f(void) { CG_ForceBind_Down(FP_BLAST); }
static void CG_ForceStrikeDown_f(void) { CG_ForceBind_Down(FP_LIGHTNING_STRIKE); }

extern void CG_VehicleCam_f(void); // (2026-12-14) cg_view.c

static consoleCommand_t commands[] = {
	{ "missionobjectives", CG_MissionObjectives_f },
	{ "datapad", CG_MissionObjectives_f }, // SP's datapad key (TAB in the SP configs; controls menu "Datapad"): the objective list (2026-12-12)
	{ "+md_forcewheel", CG_MDWheel_ForceDown_f }, // the same wheel on the force ring (the "Force Wheel" bind)
	{ "+force_stasis", CG_ForceStasisDown_f }, // SP's direct force power binds (DH 2026-11-12)
	{ "+force_destruction", CG_ForceDestructionDown_f },
	{ "+force_grasp", CG_ForceGraspDown_f },
	{ "+force_repulse", CG_ForceRepulseDown_f },
	{ "+force_fear", CG_ForceFearDown_f },
	{ "+force_deadlysight", CG_ForceDeadlySightDown_f },
	{ "+force_blast", CG_ForceBlastDown_f },
	{ "+force_strike", CG_ForceStrikeDown_f },
	{ "-force_stasis", CG_ForceBind_Up },
	{ "-force_destruction", CG_ForceBind_Up },
	{ "-force_grasp", CG_ForceBind_Up },
	{ "-force_repulse", CG_ForceBind_Up },
	{ "-force_fear", CG_ForceBind_Up },
	{ "-force_deadlysight", CG_ForceBind_Up },
	{ "-force_blast", CG_ForceBind_Up },
	{ "-force_strike", CG_ForceBind_Up },
#endif
	{ "+md_wheel", CG_MDWheel_Down_f }, // the radial weapon / force wheel (cg_main.cpp), held
#ifdef SP_GAME
	{ "-md_wheel", CG_MDWheel_Up_f },
	{ "cam_disable", CMD_CGCam_Disable }, //gets out of camera mode for debuggin
	{ "cam_enable", CGCam_Enable }, //gets into camera mode for precise camera placement
#else
	{ "+scores", CG_ScoresDown_f },
	{ "-md_forcewheel", CG_MDWheel_ForceUp_f },
	{ "-md_wheel", CG_MDWheel_Up_f },
	{ "-scores", CG_ScoresUp_f },
	{ "briefing", CG_SiegeBriefing_f },
	{ "clientlist", CG_ClientList_f },
#endif
	{ "cineaudio", CG_CineAudio_f }, // (this and face...: Face9, cg_face.cpp)
	{ "dpforcenext", CG_DPNextForcePower_f },
	{ "dpforceprev", CG_DPPrevForcePower_f },
	{ "dpinvnext", CG_DPNextInventory_f },
	{ "dpinvprev", CG_DPPrevInventory_f },
	{ "dpweapnext", CG_DPNextWeapon_f },
	{ "dpweapprev", CG_DPPrevWeapon_f },
	{ "faceexpr", CG_FaceExpr_f },
	{ "faceidle", CG_FaceIdle_f },
	{ "faceinfo", CG_FaceInfo_f },
	{ "facelip", CG_FaceLip_f },
	{ "facelook", CG_FaceLook_f },
	{ "forcenext", CG_NextForcePower_f },
	{ "forceprev", CG_PrevForcePower_f },
#ifdef SP_GAME
	{ "forceselect", CG_SelectForcePower_f },
#endif
	{ "invnext", CG_NextInventory_f },
	{ "invprev", CG_PrevInventory_f },
#ifdef SP_GAME
	{ "la_zoom", CG_ToggleLAGoggles },
	{ "loadhud", CG_LoadHud_f },
	{ "md_wheel_menu", CG_MDWheel_Menu_f }, // run by the old wheel menus (cg_main.cpp)
	{ "lock_disable", Lock_Disable }, //player can move now
#else
	{ "loaddeferred", CG_LoadDeferredPlayers },
	{ "loadhud", CG_LoadHud_f },
	{ "md_wheel_open", CG_MDWheel_Open_f }, // the old wheel bind, turned into this by CG_IncomingConsoleCommand
#endif
	{ "nextframe", CG_TestModelNextFrame_f },
	{ "nextskin", CG_TestModelNextSkin_f },
	{ "prevframe", CG_TestModelPrevFrame_f },
	{ "prevskin", CG_TestModelPrevSkin_f },
#ifdef SP_GAME
	{ "tcmd", CG_TargetCommand_f },
	{ "testG2Model", CG_TestG2Model_f },
	{ "testanglespost", CG_TestModelSetAnglespost_f },
	{ "testanglespre", CG_TestModelSetAnglespre_f },
	{ "testanimate", CG_TestModelAnimate_f },
	{ "testlistbones", CG_ListModelBones_f },
	{ "testlistsurfaces", CG_ListModelSurfaces_f },
	{ "testmodel", CG_TestModel_f },
	{ "testsurface", CG_TestModelSurfaceOnOff_f },
#else
	{ "siegeCompleteCvarUpdate", CG_SiegeCompleteCvarUpdate_f },
	{ "siegeCvarUpdate", CG_SiegeCvarUpdate_f },
	{ "sizedown", CG_SizeDown_f },
	{ "sizeup", CG_SizeUp_f },
	{ "startOrbit", CG_StartOrbit_f },
	{ "tcmd", CG_TargetCommand_f },
	{ "tell_attacker", CG_TellAttacker_f },
	{ "tell_target", CG_TellTarget_f },
	{ "testgun", CG_TestGun_f },
	{ "testmodel", CG_TestModel_f },
#endif
	{ "trueview_save", CG_TrueViewSave_f }, // saves the player's model with cg_trueeyeposition in trueview.cfg
	{ "vehcam", CG_VehicleCam_f }, // (2026-12-14) the vehicle camera's distance: normal, far, very far, close
	{ "viewpos", CG_Viewpos_f },
	{ "weapnext", CG_NextWeapon_f },
	{ "weapon", CG_Weapon_f },
#ifdef SP_GAME
	{ "weapprev", CG_PrevWeapon_f },
	{ "writecam", CG_WriteCam_f },
	{ "zoom", CG_ToggleBinoculars },
};

static constexpr size_t num_commands = std::size(commands);

/*
=================
CG_ConsoleCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
qboolean CG_ConsoleCommand(void)
{
	const consoleCommand_t* command = static_cast<consoleCommand_t*>(Q_LinearSearch(CG_Argv(0), commands, num_commands,
		sizeof commands[0], cmdcmp));

	if (!command)
		return qfalse;

	command->func();
	return qtrue;
}

static const char* gcmds[] =
{
	"bow",
	"entitylist",
	"difficulty",
	"flourish",
	"force_absorb",
	"force_distract",
	"force_grip",
	"force_heal",
	"force_protect",
	"force_pull",
	"force_rage",
	"force_sight",
	"force_speed",
	"force_destruction",
	"force_stasis",
	"force_grasp",
	"force_repulse",
	"force_strike",
	"force_fear",
	"force_deadlysight",
	"force_projection",
	"force_blast",
	"force_darkstasis",
	"force_throw",
	"give",
	"gloat",
	"god",
	"unlimitedpower",
	"thisweaponisyourlife",
	"invuse",
	"kill",
	"meditate",
	"nav",
	"noclip",
	"notarget",
	"npc",
	"playermodel",
	"playerteam",
	"playertint",
	"runscript",
	"saber",
	"saberAttackCycle",
	"saberColor",
	"saberblade",
	"secrets",
	"setForceAll",
	"setSaberAll",
	"setobjective",
	"setviewpos",
	"taunt",
	"undying",
	"use_bacta",
	"use_electrobinoculars",
	"use_lightamp_goggles",
	"use_seeker",
	"use_sentry",
	"viewobjective",
	"+button9",
	"+button10",
	"+button11",
	"+button12",
	"+button13",
	"+button14",
	"+button15",
	"+button16",
	"+button17",
	"+button18",
	"+button19",
	"+button20",
	"giveForceAll",
	"use_Cloak",
	"use_barrier",
	"weather",
	"saberdown",
#else
	{ "weaponclean", CG_WeaponClean_f },
	{ "weapprev", CG_PrevWeapon_f },
	{ "weather", CG_Weather_f },
};

static const size_t num_commands = ARRAY_LEN(commands);

/*
=================
CG_ConsoleCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
extern qboolean CG_ServerCameraBlocksCommand(const char* cmd);
qboolean CG_ConsoleCommand(void)
{
	const consoleCommand_t* command = (consoleCommand_t*)Q_LinearSearch(CG_Argv(0), commands, num_commands,
		sizeof commands[0], cmdcmp);

	if (CG_ChatBox_Command(CG_Argv(0)))
	{
		return qtrue; // messagemode and its like: the engine asks here first (cl_console.cpp)
	}

	if (!command || !command->func)
		return qfalse;

	if (CG_ServerCameraBlocksCommand(command->cmd))
	{
		return qtrue; // (a cutscene: no weapon / force selection, cg_camera.c)
	}
	command->func();
	return qtrue;
}

static const char* gcmds[] = {
	"addbot",
	"callteamvote",
	"callvote",
	"duelteam",
	"follow",
	"follownext",
	"followprev",
	"forcechanged",
	"give",
	"god",
	"kill",
	"levelshot",
	"loaddefered",
	"noclip",
	"notarget",
	"NPC",
	"say",
	"say_team",
	"setviewpos",
	"siegeclass",
	"stats",
	//"stopfollow",
	"team",
	"teamtask",
	"teamvote",
	"tell",
	"voice_cmd",
	"vote",
	"where",
	"zoom",
	"togglesaber",
	"hitmarker",
#endif
	//emotes
	"myhead",
	"cower",
	"smack",
	"enraged",
	"victory2",
	"victory3",
	"swirl",
	"dance",
	"dance2",
	"dance3",
	"sit2",
	"point",
	"kneel2",
	"kneel",
	"laydown",
	"breakdance",
	"cheer",
	"comeon",
	"headshake",
	"headnod",
	"surrender",
	"combatstance",
	"reload",
	"atease",
	"punch",
	"intimidate",
	"slash",
	"sit",
	"harlem",
	"hello",
	"hips",
	"won",
	"emote",
#ifdef SP_GAME
	"vstr npc_spawn_recent",
	"vstr npc_recent_command",
	"d_npcfreeze !",
	"g_allowdualpistols !",
	"cl_run !",
	"uimenu ingamecharacter",
	"uimenu ingameforcewheelMenu",
	"uimenu ingamesabercustomizationMenu",
	"uimenu ingamespawncommandsMenu",
	"uimenu ingameweaponwheelMenu",
	"scale",
	"r_weather"
};

static constexpr size_t numgcmds = std::size(gcmds);
#else
	// no "r_weather": it is the player's weather selector cvar (CG_ApplyWeather)
	"Adminlogin",
	"Adminlogout",
	"Adminnpc",
	"Adminchangemap",
	"Adminpunish",
	"Adminkick",
	"Adminmenu"
};
static const size_t numgcmds = ARRAY_LEN(gcmds);
#endif

/*
=================
CG_InitConsoleCommands

Let the client system know about all of our commands
so it can perform tab completion
=================
*/
void CG_InitConsoleCommands(void)
{
	size_t i = 0;

	for (i = 0; i < num_commands; i++)
		cgi_AddCommand(commands[i].cmd);

	//
	// the game server will interpret these commands, which will be automatically
	// forwarded to the server after they are not recognized locally
	//
	for (i = 0; i < numgcmds; i++)
		cgi_AddCommand(gcmds[i]);
}