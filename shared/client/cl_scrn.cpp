#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

// cl_scrn.c -- master for refresh, status bar, console, chat, notify, etc

#include "server/exe_headers.h"
#include "q_profile.h"

#include "client/client.h"
#include "client/client_ui.h"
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

// cl_scrn.c -- master for refresh, status bar, console, chat, notify, etc

#include "client/client.h"
#include "q_profile.h"
#include "client/cl_uiapi.h"
#endif

extern console_t con;

qboolean scr_initialized; // ready to draw

cvar_t* cl_timegraph;
cvar_t* cl_debuggraph;
cvar_t* cl_graphheight;
cvar_t* cl_graphscale;
cvar_t* cl_graphshift;

extern cvar_t* cl_com_rend2;

/*
================
SCR_FillRect

Coordinates are 640*480 virtual values
=================
*/
void SCR_FillRect(const float x, const float y, const float width, const float height, const float* color)
{
#ifdef SP_GAME
	re.SetColor(color);

	re.DrawStretchPic(x, y, width, height, 0, 0, 0, 0, cls.whiteShader);

	re.SetColor(nullptr);
#else
	re->SetColor(color);

	re->DrawStretchPic(x, y, width, height, 0, 0, 0, 0, cls.whiteShader);

	re->SetColor(nullptr);
#endif
}

/*
================
SCR_DrawPic

Coordinates are 640*480 virtual values
A width of 0 will draw with the original image width
=================
*/
void SCR_DrawPic(const float x, const float y, const float width, const float height, const qhandle_t hShader)
{
#ifdef SP_GAME
	re.DrawStretchPic(x, y, width, height, 0, 0, 1, 1, hShader);
#else
	re->DrawStretchPic(x, y, width, height, 0, 0, 1, 1, hShader);
#endif
}

#ifdef SP_GAME
/*
** SCR_DrawBigChar
** big chars are drawn at 640*480 virtual screen size
*/
void SCR_DrawBigChar(const int x, const int y, int ch)
{
	ch &= 255;

	if (ch == ' ')
	{
		return;
	}

	if (y < -BIGCHAR_HEIGHT)
	{
#else
/*
** SCR_DrawChar
** chars are drawn at 640*480 virtual screen size
*/
static void SCR_DrawChar(const int x, const int y, float size, int ch)
{
	ch &= 255;

	if (ch == ' ')
	{
		return;
	}

	if (y < -size)
	{
#endif
		return;
	}

	const float ax = x;
	const float ay = y;
#ifdef SP_GAME
	constexpr float aw = BIGCHAR_WIDTH;
	constexpr float ah = BIGCHAR_HEIGHT;
#else
	const float aw = size;
	const float ah = size;
#endif

	const int row = ch >> 4;
	const int col = ch & 15;

	const float frow = row * 0.0625;
	const float fcol = col * 0.0625;
#ifdef SP_GAME
	constexpr float size = 0.03125;
	constexpr float size2 = 0.0625;

	re.DrawStretchPic(ax, ay, aw, ah,
		fcol, frow,
		fcol + size, frow + size2,
		cls.charSetShader);
#else
	size = 0.03125;
	constexpr float size2 = 0.0625;

	re->DrawStretchPic(ax, ay, aw, ah,
		fcol, frow,
		fcol + size, frow + size2,
		cls.charSetShader);
#endif
}

/*
** SCR_DrawSmallChar
** small chars are drawn at native screen resolution
*/
void SCR_DrawSmallChar(const int x, const int y, int ch)
{
	ch &= 255;

	if (ch == ' ')
	{
		return;
	}

	if (y < -SMALLCHAR_HEIGHT)
	{
		return;
	}

	const int row = ch >> 4;
	const int col = ch & 15;
	/*
		frow = row*0.0625;
		fcol = col*0.0625;
		size = 0.0625;

		re.DrawStretchPic( x, y, SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT,
						   fcol, frow,
						   fcol + size, frow + size,
						   cls.charSetShader );
	*/

	const float frow = row * 0.0625;
	const float fcol = col * 0.0625;
	constexpr float size = 0.03125;

	constexpr float size2 = 0.0625;

#ifdef SP_GAME
	re.DrawStretchPic(x * con.xadjust, y * con.yadjust,
		SMALLCHAR_WIDTH * con.xadjust, SMALLCHAR_HEIGHT * con.yadjust,
		fcol, frow,
		fcol + size, frow + size2,
		cls.charSetShader);
#else
	re->DrawStretchPic(x * con.xadjust, y * con.yadjust,
		SMALLCHAR_WIDTH * con.xadjust, SMALLCHAR_HEIGHT * con.yadjust,
		fcol, frow,
		fcol + size, frow + size2,
		cls.charSetShader);
#endif
}

/*
==================
SCR_DrawBigString[Color]

Draws a multi-colored string with a drop shadow, optionally forcing
to a fixed color.

Coordinates are at 640 by 480 virtual resolution
==================
*/
#ifdef SP_GAME
static void SCR_DrawBigStringExt(const int x, const int y, const char* string,
	const float* set_color,
	const qboolean force_color,
	const qboolean no_color_escape)
{
	// SAFETY: Prevent NULL dereference (fixes MSVC C6011)
	if (string == NULL)
	{
		Com_Printf(S_COLOR_RED "SCR_DrawBigStringExt: NULL string passed\n");
		return;
	}

	vec4_t color = { 0, 0, 0, 0 };

	// ---------------------------------------------------------
	// Draw drop shadow
	// ---------------------------------------------------------
	color[3] = set_color[3];
	re.SetColor(color);

	const char* s = string;
	int xx = x;

	while (*s != '\0')
	{
		if (no_color_escape == qfalse && Q_IsColorString(s) == qtrue)
		{
			s += 2;
			continue;
		}

		SCR_DrawBigChar(xx + 2, y + 2, *s);
		xx += BIGCHAR_WIDTH;
		s++;
	}

	// ---------------------------------------------------------
	// Draw colored text
	// ---------------------------------------------------------
	s = string;
	xx = x;

	re.SetColor(set_color);

	while (*s != '\0')
	{
		if (Q_IsColorString(s) == qtrue)
		{
			if (force_color == qfalse)
			{
				memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof(color));
				color[3] = set_color[3];
				re.SetColor(color);
			}

			if (no_color_escape == qfalse)
			{
				s += 2;
				continue;
			}
		}

		SCR_DrawBigChar(xx, y, *s);
		xx += BIGCHAR_WIDTH;
		s++;
	}

	re.SetColor(NULL);
}
#else
void SCR_DrawStringExt(const int x, const int y, const float size, const char* string, const float* setColor,
	const qboolean forceColor, const qboolean noColorEscape)
{
	if (string == nullptr) // callers always pass a string; lets the analyser see s is never NULL (C6011)
	{
		return;
	}

	vec4_t color{};

	// draw the drop shadow
	color[0] = color[1] = color[2] = 0;
	color[3] = setColor[3];
	re->SetColor(color);
	const char* s = string;
	int xx = x;
	while (*s)
	{
		if (!noColorEscape && Q_IsColorString(s))
		{
			s += 2;
			continue;
		}
		SCR_DrawChar(xx + 2, y + 2, size, *s);
		xx += size;
		s++;
	}

	// draw the colored text
	s = string;
	xx = x;
	re->SetColor(setColor);
	while (*s)
	{
		if (Q_IsColorString(s))
		{
			if (!forceColor)
			{
				Com_Memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof color);
				color[3] = setColor[3];
				re->SetColor(color);
			}
			if (!noColorEscape)
			{
				s += 2;
				continue;
			}
		}
		SCR_DrawChar(xx, y, size, *s);
		xx += size;
		s++;
	}
	re->SetColor(nullptr);
}
#endif

void SCR_DrawBigString(const int x, const int y, const char* s, const float alpha, const qboolean noColorEscape)
{
	float color[4]{};

	color[0] = color[1] = color[2] = 1.0;
	color[3] = alpha;
#ifdef SP_GAME
	SCR_DrawBigStringExt(x, y, s, color, qfalse, noColorEscape);
#else
	SCR_DrawStringExt(x, y, BIGCHAR_WIDTH, s, color, qfalse, noColorEscape);
#endif
}

void SCR_DrawBigStringColor(const int x, const int y, const char* s, vec4_t color, const qboolean noColorEscape)
{
#ifdef SP_GAME
	SCR_DrawBigStringExt(x, y, s, color, qtrue, noColorEscape);
#else
	SCR_DrawStringExt(x, y, BIGCHAR_WIDTH, s, color, qtrue, noColorEscape);
#endif
}

/*
==================
SCR_DrawSmallString[Color]

Draws a multi-colored string with a drop shadow, optionally forcing
to a fixed color.
==================
*/
void SCR_DrawSmallStringExt(const int x, const int y, const char* string,
	const float* setColor,
	const qboolean forceColor,
	const qboolean noColorEscape)
{
	// SAFETY: Prevent NULL dereference (fixes MSVC C6011)
	if (string == NULL)
	{ // callers always pass a string; lets the analyser see s is never NULL (C6011)
#ifdef SP_GAME
		Com_Printf(S_COLOR_RED "SCR_DrawSmallStringExt: NULL string passed\n");
		return;
	}

	vec4_t color = { 0, 0, 0, 0 };

	const char* s = string;
	int xx = x;

	re.SetColor(setColor);

	while (*s != '\0')
	{
		if (Q_IsColorString(s) == qtrue)
		{
			if (forceColor == qfalse)
			{
				memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof(color));
				color[3] = setColor[3];
				re.SetColor(color);
			}

			if (noColorEscape == qfalse)
			{
#else
		return;
	}

	vec4_t color;

	// draw the colored text
	const char* s = string;
	int xx = x;
	re->SetColor(setColor);
	while (*s)
	{
		if (Q_IsColorString(s))
		{
			if (!forceColor)
			{
				Com_Memcpy(color, g_color_table[ColorIndex(*(s + 1))], sizeof color);
				color[3] = setColor[3];
				re->SetColor(color);
			}
			if (!noColorEscape)
			{
#endif
				s += 2;
				continue;
			}
		}

		SCR_DrawSmallChar(xx, y, *s);
		xx += SMALLCHAR_WIDTH;
		s++;
	}

#ifdef SP_GAME
	re.SetColor(NULL);
#else
	re->SetColor(nullptr);
#endif
}

#ifdef SP_GAME
//===============================================================================

/*
===============================================================================

DEBUG GRAPH

===============================================================================
*/
using graphsamp_t = struct
{
#else
//===============================================================================

/*
=================
SCR_DrawDemoRecording
=================
*/
void SCR_DrawDemoRecording(void)
{
	char string[1024];

	if (!clc.demorecording)
	{
		return;
	}
	if (clc.spDemoRecording)
	{
		return;
	}

	if (!cl_drawRecording->integer)
	{
		return;
	}

	const int pos = FS_FTell(clc.demofile);
	Com_sprintf(string, sizeof string, "RECORDING %s: %ik", clc.demoName, pos / 1024);

	SCR_DrawStringExt(320 - strlen(string) * 4, 20, 8, string, g_color_table[7], qtrue, qfalse);
}

/*
===============================================================================

DEBUG GRAPH

===============================================================================
*/

using graphsamp_t = struct graphsamp_s
{
#endif
	float value;
	int color;
};

static int current;
static graphsamp_t values[1024];

/*
==============
SCR_DebugGraph
==============
*/
void SCR_DebugGraph(const float value, const int color)
{
	values[current & 1023].value = value;
	values[current & 1023].color = color;
	current++;
}

/*
==============
SCR_DrawDebugGraph
==============
*/
#ifdef SP_GAME
static void SCR_DrawDebugGraph()
{
	//
	// draw the graph
	//
	const int w = cls.glconfig.vidWidth;
	constexpr int x = 0;
	const int y = cls.glconfig.vidHeight;
	re.SetColor(g_color_table[0]);
	re.DrawStretchPic(x, y - cl_graphheight->integer,
		w, cl_graphheight->integer, 0, 0, 0, 0, 0);
	re.SetColor(nullptr);

	for (int a = 0; a < w; a++)
	{
		const int i = (current - 1 - a + 1024) & 1023;
#else
void SCR_DrawDebugGraph(void)
{
	//
	// draw the graph
	//
	constexpr int w = 640;
	constexpr int x = 0;
	constexpr int y = 480;
	re->SetColor(g_color_table[0]);
	re->DrawStretchPic(x, y - cl_graphheight->integer,
		w, cl_graphheight->integer, 0, 0, 0, 0, cls.whiteShader);
	re->SetColor(nullptr);

	for (int a = 0; a < w; a++)
	{
		const int i = current - 1 - a + 1024 & 1023;
#endif
		float v = values[i].value;
		v = v * cl_graphscale->integer + cl_graphshift->integer;

		if (v < 0)
			v += cl_graphheight->integer * (1 + static_cast<int>(-v / cl_graphheight->integer));
		const int h = static_cast<int>(v) % cl_graphheight->integer;
#ifdef SP_GAME
		re.DrawStretchPic(x + w - 1 - a, y - h, 1, h, 0, 0, 0, 0, 0);
#else
		re->DrawStretchPic(x + w - 1 - a, y - h, 1, h, 0, 0, 0, 0, cls.whiteShader);
#endif
	}
}

//=============================================================================

/*
==================
SCR_Init
==================
*/
void SCR_Init()
{
	cl_timegraph = Cvar_Get("timegraph", "0", CVAR_CHEAT);
	cl_debuggraph = Cvar_Get("debuggraph", "0", CVAR_CHEAT);
	cl_graphheight = Cvar_Get("graphheight", "32", CVAR_CHEAT);
	cl_graphscale = Cvar_Get("graphscale", "1", CVAR_CHEAT);
	cl_graphshift = Cvar_Get("graphshift", "0", CVAR_CHEAT);

	scr_initialized = qtrue;
}

#ifdef SP_GAME
//=======================================================

void UI_SetActiveMenu(const char* menuname, const char* menuID);
void _UI_Refresh(int realtime);
void UI_DrawConnect(const char* servername, const char* updateInfoString);
extern cvar_t* cl_com_rend2;

/*
==================
SCR_DrawScreenField

This will be called twice if rendering in stereo mode
==================
*/
static void SCR_DrawScreenField(const stereoFrame_t stereoFrame)
{
	re.BeginFrame(stereoFrame);

	const qboolean uiFullscreen = _UI_IsFullscreen();

	// if the menu is going to cover the entire screen, we
	// don't need to render anything under it
	if (!uiFullscreen)
	{
#else
//=======================================================

/*
==================
SCR_DrawScreenField

This will be called twice if rendering in stereo mode
==================
*/
void SCR_DrawScreenField(const stereoFrame_t stereoFrame)
{
	re->BeginFrame(stereoFrame);

	const auto uiFullscreen = static_cast<qboolean>(cls.uiStarted && UIVM_IsFullscreen());

	if (!cls.uiStarted)
	{
		Com_DPrintf("draw screen without UI loaded\n");
		return;
	}

	// if the menu is going to cover the entire screen, we
	// don't need to render anything under it
	//actually, yes you do, unless you want clients to cycle out their reliable
	//commands from sitting in the menu. -rww
	if (cls.uiStarted && !uiFullscreen || !(cls.framecount & 7) && cls.state == CA_ACTIVE)
	{
#endif
		switch (cls.state)
		{
		default:
			Com_Error(ERR_FATAL, "SCR_DrawScreenField: bad cls.state");
		case CA_CINEMATIC:
			SCR_DrawCinematic();
			break;
		case CA_DISCONNECTED:
			// force menu up
#ifdef SP_GAME
			UI_SetActiveMenu("mainMenu", nullptr);
#else
			S_StopAllSounds();
			UIVM_SetActiveMenu(UIMENU_MAIN);
#endif
			break;
		case CA_CONNECTING:
		case CA_CHALLENGING:
		case CA_CONNECTED:
#ifdef SP_GAME
			// connecting clients will only show the connection dialog
			UI_DrawConnect(clc.servername, cls.updateInfoString);
#else
			// connecting clients will only show the connection dialog
			// refresh to update the time
			UIVM_Refresh(cls.realtime);
			UIVM_DrawConnectScreen(qfalse);
#endif
			break;
		case CA_LOADING:
		case CA_PRIMED:
			// draw the game information screen and loading progress
			CL_CGameRendering(stereoFrame);

#ifdef SP_GAME
			break;
		case CA_ACTIVE:
			if (CL_IsRunningInGameCinematic() || CL_InGameCinematicOnStandBy())
			{
				SCR_DrawCinematic();
			}
			else
			{
#else
			// also draw the connection information, so it doesn't
			// flash away too briefly on local or lan games
			// refresh to update the time
			UIVM_Refresh(cls.realtime);
			UIVM_DrawConnectScreen(qtrue);
			break;
		case CA_ACTIVE:
#endif
				CL_CGameRendering(stereoFrame);
#ifdef SP_GAME
			}
			break;
		}
	}

	re.ProcessDissolve();

	// draw downloading progress bar

	// the menu draws next
	_UI_Refresh(cls.realtime);

	// video recording: capture the frame here, without the console and the recording status
	if (stereoFrame != STEREO_RIGHT)
	{
		CL_VideoRecordingFrame();
	}

	// console draws next
	Con_DrawConsole();

	// debug graph can be drawn on top of anything
	if (cl_debuggraph->integer || cl_timegraph->integer)
	{
		SCR_DrawDebugGraph();
	}

	// recording timer / where the video was saved
	CL_DrawVideoRecordingStatus();
#else
			SCR_DrawDemoRecording();
			break;
		}
	}

	// the menu draws next
	if (Key_GetCatcher() & KEYCATCH_UI && cls.uiStarted)
	{
		UIVM_Refresh(cls.realtime);
	}

	// console draws next
	Con_DrawConsole();

	// debug graph can be drawn on top of anything
	if (cl_debuggraph->integer || cl_timegraph->integer || cl_debugMove->integer)
	{
		SCR_DrawDebugGraph();
	}
#endif
}

/*
==================
SCR_UpdateScreen

This is called every frame, and can also be called explicitly to flush
text to the screen.
==================
*/
void SCR_UpdateScreen()
{
	PROFILE_ZONE("Screen update (cgame + renderer)");
	static int recursive;

	if (!scr_initialized)
	{
		return; // not initialized yet
	}

#ifdef SP_GAME
	// load the ref / ui / cgame if needed
	CL_StartHunkUsers();
#endif

	if (++recursive > 2)
	{
		Com_Error(ERR_FATAL, "SCR_UpdateScreen: recursively called");
	}
#ifdef SP_GAME
	recursive = qtrue;

	// If there is no VM, there are also no rendering commands issued. Stop the renderer in
	// that case.
	if (cls.uiStarted)
	{
#else
	recursive = 1;

	// If there is no VM, there are also no rendering commands issued. Stop the renderer in
	// that case.
	if (cls.uiStarted || com_dedicated->integer)
	{
#endif
		// if running in stereo, we need to draw the frame twice
		if (cls.glconfig.stereoEnabled)
		{
			SCR_DrawScreenField(STEREO_LEFT);
			SCR_DrawScreenField(STEREO_RIGHT);
		}
		else
		{
			SCR_DrawScreenField(STEREO_CENTER);
		}

		if (com_speeds->integer)
		{
#ifdef SP_GAME
			re.EndFrame(&time_frontend, &time_backend);
		}
		else
		{
			re.EndFrame(nullptr, nullptr);
#else
			re->EndFrame(&time_frontend, &time_backend);
		}
		else
		{
			re->EndFrame(nullptr, nullptr);
#endif
		}
	}

	recursive = 0;
}

#ifdef SP_GAME
// this stuff is only used by the savegame (SG) code for screenshots...
//

static byte bScreenData[SG_SCR_WIDTH * SG_SCR_HEIGHT * 4];
static qboolean screenDataValid = qfalse;

void SCR_PrecacheScreenshot()
{
	// No screenshots unless connected to single player local server...
	//
	//	char *psInfo = cl.gameState.stringData + cl.gameState.stringOffsets[ CS_SERVERINFO ];
	//	int iMaxClients = atoi(Info_ValueForKey( psInfo, "sv_maxclients" ));

	// (no need to check single-player status in voyager, this code base is all singleplayer)
	if (cls.state != CA_ACTIVE)
	{
		return;
	}

	if (!Key_GetCatcher())
	{
		// in-game...
		//
		//		SCR_UnprecacheScreenshot();
		//		pbScreenData = (byte *)Z_Malloc(SG_SCR_WIDTH * SG_SCR_HEIGHT * 4);
		S_ClearSoundBuffer(); // clear DMA etc because the following glReadPixels() call can take ages
		re.GetScreenShot(reinterpret_cast<byte*>(&bScreenData), SG_SCR_WIDTH, SG_SCR_HEIGHT);
		screenDataValid = qtrue;
	}
}

// Returns a SG_SCR_WIDTH x SG_SCR_HEIGHT screenshot buffer
// Must match color components with DrawStretchRaw: 4
byte* SCR_GetScreenshot(qboolean* qValid)
{
	if (!screenDataValid)
	{
		SCR_PrecacheScreenshot();
	}
	if (qValid)
	{
		*qValid = screenDataValid;
	}
	return reinterpret_cast<byte*>(&bScreenData);
}

// called from save-game code to set the lo-res loading screen to be the one from the save file...
//
void SCR_SetScreenshot(const byte* pbData, const int w, const int h)
{
	if (w == SG_SCR_WIDTH && h == SG_SCR_HEIGHT)
	{
		screenDataValid = qtrue;
		memcpy(&bScreenData, pbData, static_cast<size_t>(SG_SCR_WIDTH) * SG_SCR_HEIGHT * 4);
	}
	else
	{
		screenDataValid = qfalse;
		memset(&bScreenData, 0, static_cast<size_t>(SG_SCR_WIDTH) * SG_SCR_HEIGHT * 4);
	}
}

// (used by the JKO save game screenshots, com_outcast 1)
// This is just a client-side wrapper for the function RE_TempRawImage_ReadFromFile() in the renderer code...
//

byte* SCR_TempRawImage_ReadFromFile(const char* psLocalFilename, int* piWidth, int* piHeight, byte* pbReSampleBuffer, qboolean qbVertFlip)
{
	return re.TempRawImage_ReadFromFile(psLocalFilename, piWidth, piHeight, pbReSampleBuffer, qbVertFlip);
}
//
// ditto (sort of)...
//
void  SCR_TempRawImage_CleanUp()
{
	re.TempRawImage_CleanUp();
}
#endif
