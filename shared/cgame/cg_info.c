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

#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "game/objectives.h"
#include <string.h>
#include <g_public.h>
#include <bg_public.h>
#include <weapons.h>
#include <cassert>
#include <qcommon/q_math.h>
#include <qcommon/q_color.h>
#include <cstdlib>
#include "cgame/cg_local.h"
#include <g_shared.h>
#include <qcommon/q_shared.h>
#include <qcommon/q_platform.h>
#include <qcommon/q_string.h>

// For printing objectives
static constexpr short objectiveStartingYpos = 75; // Y starting position for objective text
static constexpr short objectiveStartingXpos = 60; // X starting position for objective text
static constexpr int objectiveTextBoxWidth = 500; // Width (in pixels) of text box
static constexpr int objectiveTextBoxHeight = 300; // Height (in pixels) of text box
extern vmCvar_t cg_com_outcast;

const char* showLoadPowersName[] =
{
	"SP_INGAME_HEAL2",
	"SP_INGAME_JUMP2",
	"SP_INGAME_SPEED2",
	"SP_INGAME_PUSH2",
	"SP_INGAME_PULL2",
	"SP_INGAME_MINDTRICK2",
	"SP_INGAME_GRIP2",
	"SP_INGAME_LIGHTNING2",
	"SP_INGAME_SABER_THROW2",
	"SP_INGAME_SABER_OFFENSE2",
	"SP_INGAME_SABER_DEFENSE2",
	"SP_INGAME_STASIS2",
	"SP_INGAME_DESTRUCTION2",
	"SP_INGAME_GRASP2",
	"SP_INGAME_REPULSE2",
	"SP_INGAME_LIGHTNING_STRIKE2",
	"SP_INGAME_BLAST2",
	"SP_INGAME_FEAR2",
	"SP_INGAME_DEADLYSIGHT2",
	"SP_INGAME_PROJECTION2",
	"DARKSTASIS_NAME",
	nullptr,
};

constexpr auto MAX_OBJ_GRAPHICS = 4;
constexpr auto OBJ_GRAPHIC_SIZE = 240;
int obj_graphics[MAX_OBJ_GRAPHICS];

qboolean CG_ForcePower_Valid(int forceKnownBits, int index);

// (2026-12-25) the door codes some objectives come with (kejim_post, doom_comm): in one row, left to right in the order of
// their objectives, in the lower part of the blue box. They stood below each other and in the text.
constexpr auto MAX_OBJ_CODES = 4;
constexpr auto OBJ_CODE_HEIGHT = 32;
constexpr auto OBJ_CODE_GAP = 24;
constexpr auto OBJ_CODE_YPOS = 232; // the box ends at 279
constexpr auto OBJ_CODE_YPOS_MAX = 244; // with so many lines that the text comes down to the codes

struct objectiveCode_t
{
	const char* shader;
	int width;
};

static objectiveCode_t objectiveCodes[MAX_OBJ_CODES];
static int numObjectiveCodes;

static void CG_AddObjectiveCode(const char* shader, const int width)
{
	if (numObjectiveCodes < MAX_OBJ_CODES)
	{
		objectiveCodes[numObjectiveCodes].shader = shader;
		objectiveCodes[numObjectiveCodes].width = width;
		numObjectiveCodes++;
	}
}

static void CG_DrawObjectiveCodes(const int textBottom)
{
	int rowWidth = (numObjectiveCodes - 1) * OBJ_CODE_GAP;
	int y = OBJ_CODE_YPOS;

	if (!numObjectiveCodes)
	{
		return;
	}
	for (int i = 0; i < numObjectiveCodes; i++)
	{
		rowWidth += objectiveCodes[i].width;
	}
	if (y < textBottom + 4)
	{
		y = textBottom + 4 < OBJ_CODE_YPOS_MAX ? textBottom + 4 : OBJ_CODE_YPOS_MAX;
	}

	int x = 320 - rowWidth / 2;

	cgi_R_SetColor(colorTable[CT_WHITE]);
	for (int i = 0; i < numObjectiveCodes; i++)
	{
		CG_DrawPic(x, y, objectiveCodes[i].width, OBJ_CODE_HEIGHT, cgi_R_RegisterShaderNoMip(objectiveCodes[i].shader));
		x += objectiveCodes[i].width + OBJ_CODE_GAP;
	}
}

/*
====================
ObjectivePrint_Line

Print a single mission objective
====================
*/
static void ObjectivePrint_Line(const int color, const int objectIndex, int& missionYcnt)
{
	int y = 0;
	char finalText[2048] = {};
	qhandle_t graphic = 0;

	const int iYPixelsPerLine = cgi_R_Font_HeightPixels(cgs.media.qhFontMedium, 1.0f);

	cgi_SP_GetStringTextString(va("OBJECTIVES_%s", objectiveTable[objectIndex].name), finalText, sizeof finalText);

	// A hack to be able to count prisoners
	if (objectIndex == T2_RANCOR_OBJ5)
	{
		char value[64] = {};

		gi.Cvar_VariableStringBuffer("ui_prisonerobj_currtotal", value, sizeof value);
		const int currTotal = atoi(value);
		gi.Cvar_VariableStringBuffer("ui_prisonerobj_maxtotal", value, sizeof value);
		const int minTotal = atoi(value);

		Q_strncpyz(finalText, va(finalText, currTotal, minTotal), sizeof finalText);
	}

	int pixelLen = cgi_R_Font_StrLenPixels(finalText, cgs.media.qhFontMedium, 1.0f);

	char* str = finalText;

	if (cgi_Language_IsAsian())
	{
		// this is execrable, and should NOT have had to've been done now, but...
		//
		extern const char* CG_DisplayBoxedText(int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight,
			const char* psText, int iFontHandle, float fScale,
			const vec4_t v4Color);
		extern int giLinesOutput;
		extern float gfAdvanceHack;

		gfAdvanceHack = 1.0f; // override internal vertical advance
		y = objectiveStartingYpos + iYPixelsPerLine * missionYcnt;

		// Advance line if a graphic has printed
		for (const int obj_graphic : obj_graphics)
		{
			if (obj_graphic)
			{
				y += OBJ_GRAPHIC_SIZE + 4;
			}
		}

		CG_DisplayBoxedText(
			objectiveStartingXpos,
			y,
			objectiveTextBoxWidth,
			objectiveTextBoxHeight,
			finalText, // int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight, const char *psText
			cgs.media.qhFontMedium, // int iFontHandle,
			1.0f, // float fScale,
			colorTable[color] // const vec4_t v4Color
		);

		gfAdvanceHack = 0.0f; // restore
		missionYcnt += giLinesOutput;
	}
	else
	{
		// western...
		//
		if (pixelLen < objectiveTextBoxWidth) // One shot - small enough to print entirely on one line
		{
			y = objectiveStartingYpos + iYPixelsPerLine * missionYcnt;

			cgi_R_Font_DrawString(
				objectiveStartingXpos,
				y,
				str,
				colorTable[color],
				cgs.media.qhFontMedium,
				-1,
				1.0f);

			++missionYcnt;
		}
		// Text is too long, break into lines.
		else
		{
			constexpr int maxHoldText = 1024;
			char holdText[maxHoldText] = {};
			char holdText2[2]{};
			pixelLen = 0;
			int charLen = 0;
			holdText2[1] = '\0';
			const char* strBegin = str;

			while (*str)
			{
				holdText2[0] = *str;
				pixelLen += cgi_R_Font_StrLenPixels(holdText2, cgs.media.qhFontMedium, 1.0f);

				pixelLen += 2; // For kerning
				++charLen;

				if (pixelLen > objectiveTextBoxWidth)
				{
					//Reached max length of this line
					//step back until we find a space
					while (charLen > 10 && *str != ' ')
					{
						--str;
						--charLen;
					}

					if (*str == ' ')
					{
						++str; // To get past space
					}

					assert(charLen < maxHoldText); // Too big?

					Q_strncpyz(holdText, strBegin, charLen);
					holdText[charLen] = '\0';
					strBegin = str;
					pixelLen = 0;
					charLen = 1;

					y = objectiveStartingYpos + iYPixelsPerLine * missionYcnt;

					CG_DrawProportionalString(
						objectiveStartingXpos,
						y,
						holdText,
						CG_SMALLFONT,
						colorTable[color]);

					++missionYcnt;
				}
				else if (*(str + 1) == '\0')
				{
					++charLen;

					assert(charLen < maxHoldText); // Too big?

					y = objectiveStartingYpos + iYPixelsPerLine * missionYcnt;

					Q_strncpyz(holdText, strBegin, charLen);
					CG_DrawProportionalString(
						objectiveStartingXpos,
						y, holdText,
						CG_SMALLFONT,
						colorTable[color]);

					++missionYcnt;
					break;
				}
				++str;
			}
		}
	}

	if (objectIndex == T3_BOUNTY_OBJ1)
	{
		graphic = cgi_R_RegisterShaderNoMip("textures/system/viewscreen1");
		CG_DrawPic(355, 50, OBJ_GRAPHIC_SIZE, OBJ_GRAPHIC_SIZE, graphic);
		obj_graphics[3] = qtrue;
	} //// Special case hack
	else if (objectIndex == DOOM_COMM_OBJ4)
	{
		CG_AddObjectiveCode("textures/system/securitycode", 128);
	}
	else if (objectIndex == KEJIM_POST_OBJ3)
	{
		CG_AddObjectiveCode("textures/system/securitycode_red", 32);
	}
	else if (objectIndex == KEJIM_POST_OBJ4)
	{
		CG_AddObjectiveCode("textures/system/securitycode_green", 32);
	}
	else if (objectIndex == KEJIM_POST_OBJ5)
	{
		CG_AddObjectiveCode("textures/system/securitycode_blue", 32);
	}
}

/*
====================
CG_DrawDataPadObjectives

Draw routine for the objective info screen of the data pad.
====================
*/
void CG_DrawDataPadObjectives(const centity_t* cent)
{
	int i = 0;
	const int iYPixelsPerLine = cgi_R_Font_HeightPixels(cgs.media.qhFontMedium, 1.0f);

	constexpr short titleXPos = objectiveStartingXpos - 22; // X starting position for title text
	constexpr short titleYPos = objectiveStartingYpos - 23; // Y starting position for title text
	constexpr short graphic_size = 16; // Size (width and height) of graphic used to show status of objective
	constexpr short graphicXpos = objectiveStartingXpos - graphic_size - 8;
	// Amount of X to backup from text starting position
	const short graphicYOffset = (iYPixelsPerLine - graphic_size) / 2;
	// Amount of Y to raise graphic so it's in the center of the text line

	missionInfo_Updated = qfalse; // This will stop the text from flashing
	cg.missionInfoFlashTime = 0;

	numObjectiveCodes = 0;

	// zero out objective graphics
	for (i = 0; i < MAX_OBJ_GRAPHICS; i++)
	{
		obj_graphics[i] = qfalse;
	}

	// Title Text at the top
	char text[1024] = { 0 };
	cgi_SP_GetStringTextString("SP_INGAME_OBJECTIVES", text, sizeof text);
	cgi_R_Font_DrawString(titleXPos, titleYPos, text, colorTable[CT_TITLE], cgs.media.qhFontMedium, -1, 1.0f);

	int missionYcnt = 0;

	// Print all active objectives
	for (i = 0; i < MAX_OBJECTIVES; i++)
	{
		// Is there an objective to see?
		if (cent->gent->client->sess.mission_objectives[i].display)
		{
			// Calculate the Y position
			const int totalY = objectiveStartingYpos + iYPixelsPerLine * missionYcnt + iYPixelsPerLine / 2;

			//	Draw graphics that show if mission has been accomplished or not
			cgi_R_SetColor(colorTable[CT_BLUE3]);
			CG_DrawPic(graphicXpos, totalY - graphicYOffset, graphic_size, graphic_size,
				cgs.media.messageObjCircle); // Circle in front
			if (cent->gent->client->sess.mission_objectives[i].status == OBJECTIVE_STAT_SUCCEEDED)
			{
				CG_DrawPic(graphicXpos, totalY - graphicYOffset, graphic_size, graphic_size,
					cgs.media.messageLitOn); // Center Dot
			}

			// Print current objective text
			ObjectivePrint_Line(CT_BLUE3, i, missionYcnt);
		}
	}
	CG_DrawObjectiveCodes(objectiveStartingYpos + iYPixelsPerLine * missionYcnt);

	// No mission text?
	if (!missionYcnt)
	{
		// (2026-12-22, as MP's datapad) many maps show their objectives later on (t1_sour: at the locked door): the
		// mission's brief until then, the one of the loading screen (BRIEFINGS_<map>)
		char brief[2048] = { 0 };

		if (cgi_SP_GetStringTextString(va("BRIEFINGS_%s", Info_ValueForKey(CG_ConfigString(CS_SERVERINFO), "mapname")),
			brief, sizeof brief) && brief[0])
		{
			extern const char* CG_DisplayBoxedText(int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight,
				const char* psText, int iFontHandle, float fScale,
				const vec4_t v4Color);
			extern float gfAdvanceHack;

			gfAdvanceHack = 1.2f; // lines closer together than its own 1.5
			CG_DisplayBoxedText(objectiveStartingXpos, objectiveStartingYpos + 4, objectiveTextBoxWidth, 200, brief,
				4, // (arialnb, as the force page's text)
				1.0f, colorTable[CT_BLUE3]);
			gfAdvanceHack = 0.0f; // restore
			return;
		}

		// Set the message a quarter of the way down and in the center of the text box
		constexpr int messageYPosition = objectiveStartingYpos + objectiveTextBoxHeight / 4;

		cgi_SP_GetStringTextString("SP_INGAME_OBJNONE", text, sizeof text);
		const int messageXPosition = objectiveStartingXpos + objectiveTextBoxWidth / 2 - cgi_R_Font_StrLenPixels(
			text, cgs.media.qhFontMedium, 1.0f) / 2;

		cgi_R_Font_DrawString(
			messageXPosition,
			messageYPosition,
			text,
			colorTable[CT_LTBLUE1],
			cgs.media.qhFontMedium,
			-1,
			1.0f);
	}
}

constexpr auto LOADBAR_CLIP_WIDTH = 256;
constexpr auto LOADBAR_CLIP_HEIGHT = 64;

static void CG_LoadBar(void)
{
	constexpr int numticks = 9, tickwidth = 40, tickheight = 8;
	constexpr int tickpadx = 20, tickpady = 12;
	constexpr int capwidth = 8;
	constexpr int barwidth = numticks * tickwidth + tickpadx * 2 + capwidth * 2, barleft = (640 - barwidth) / 2;
	constexpr int barheight = tickheight + tickpady * 2, bartop = 475 - barheight;
	constexpr int capleft = barleft + tickpadx, tickleft = capleft + capwidth, ticktop = bartop + tickpady;

	cgi_R_SetColor(colorTable[CT_WHITE]);
	// Draw background
	CG_DrawPic(barleft, bartop, barwidth, barheight, cgs.media.levelLoad);

	// Draw left cap (backwards)
	CG_DrawPic(tickleft, ticktop, -capwidth, tickheight, cgs.media.loadTickCap);

	// Draw bar
	CG_DrawPic(tickleft, ticktop, tickwidth * cg.loadLCARSStage, tickheight, cgs.media.loadTick);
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

// cg_info.c -- display information while data is being loading

#include "cgame/cg_local.h"
#include <qcommon/q_shared.h>
#include <qcommon/qfiles.h>
#include <string.h>
#include <stdlib.h>
#include <game/bg_weapons.h>
#include <qcommon/q_color.h>
#include <qcommon/q_math.h>
#include <game/bg_public.h>
#include <qcommon/q_string.h>

//Force Disable Settings
#define FORCE_ALLOFF				262143  //All Force Powers Off
#define FORCE_JUMPONLY				262141
#define FORCE_NEUTRALSONLY			16353

/*
===================
CG_LoadingItem
===================
*/
void CG_LoadingItem(const int itemNum)
{
	char upper_key[1024] = { 0 };

	const gitem_t* item = &bg_itemlist[itemNum];

	if (!item->classname || !item->classname[0])
	{
		return;
	}

	strcpy(upper_key, item->classname);
	CG_LoadingString(CG_GetStringEdString("MD_MP_GAME", Q_strupr(upper_key)));
}

/*
===================
CG_LoadingClient
===================
*/
void CG_LoadingClient(const int clientNum)
{
	char personality[MAX_QPATH] = { 0 };

	const char* info = CG_ConfigString(CS_PLAYERS + clientNum);

	Q_strncpyz(personality, Info_ValueForKey(info, "n"), sizeof personality);

	CG_LoadingString(personality);
}

/*
====================
CG_DrawInformation

Draw all the status / pacifier stuff during level loading
====================
overlays UI_DrawConnectScreen
*/
#define UI_INFOFONT (UI_SMALLFONT)

int SCREENSHOT_TOTAL = -1;

int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;
char SCREENSHOT_CURRENT[64] = { 0 };

static void CG_LoadBar(void)
{
	const int numticks = 9, tickwidth = 40, tickheight = 8;
	const int tickpadx = 20, tickpady = 12;
	const int capwidth = 8;
	const int barwidth = numticks * tickwidth + tickpadx * 2 + capwidth * 2, barleft = (640 - barwidth) / 2;
	const int barheight = tickheight + tickpady * 2, bartop = 480 - barheight;
	const int capleft = barleft + tickpadx, tickleft = capleft + capwidth, ticktop = bartop + tickpady;

	trap->R_SetColor(colorWhite);
	// Draw background
	CG_DrawPic(barleft, bartop, barwidth, barheight, cgs.media.loadBarLEDSurround);

	// Draw left cap (backwards)
	CG_DrawPic(tickleft, ticktop, -capwidth, tickheight, cgs.media.loadTickCap);

	// Draw bar
	CG_DrawPic(tickleft, ticktop, tickwidth * cg.loadLCARSStage, tickheight, cgs.media.loadBarLED);
#endif

	// Draw right cap
	CG_DrawPic(tickleft + tickwidth * cg.loadLCARSStage, ticktop, capwidth, tickheight, cgs.media.loadTickCap);

	if (cg.loadLCARSStage >= 3)
	{
		if (cg.loadLCARSStage <= 6)
		{
#ifdef SP_GAME
			if (cg_com_rend2.integer == 1) //rend2 is on
			{
				cgi_R_Font_DrawString(10, 10, va("Warning: Rend2 may increase loading times and cause graphical issues."), colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 0.5f);
			}
		}
	}
}

// For printing load screen icons
constexpr int MAXLOADICONSPERROW = 8; // Max icons displayed per row
constexpr int MAXLOADWEAPONS = WP_NUM_WEAPONS;
constexpr int maxload_forceiconsize = 40; // Size of force power icons
constexpr int MAXLOAD_FORCEICONPAD = 12; // Padding space between icons

static int CG_DrawLoadWeaponsPrintRow(const char* itemName, const char* weapons, const int rowIconCnt, const int startIndex)
{
	int endIndex = 0, printedIconCnt = 0;
	int x = 0, y = 0;
	int width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;
	const gentity_t* cent = &g_entities[g_entities[0].client->ps.clientNum];

	if (!cgi_UI_GetMenuItemInfo(
		"loadScreen",
		itemName,
		&x,
		&y,
		&width,
		&height,
		color,
		&background))
	{
		return 0;
	}

	cgi_R_SetColor(color);

	constexpr int iconSize = 60;
	constexpr int pad = 12;

	// calculate placement of weapon icons
	int holdX = x + (width - (iconSize * rowIconCnt + pad * (rowIconCnt - 1))) / 2;

	for (int i = startIndex; i < MAXLOADWEAPONS; i++)
	{
		if (!weapons[i]) // Does he have this weapon?
		{
			continue;
		}

		if (cg_com_kotor.integer == 1) //playing kotor
		{
			if (weaponData[i].alt_weapon_Icon_file[0])
			{
				CG_RegisterWeapon(i);
				const weaponInfo_t* weaponInfo = &cg_weapons[i];
				endIndex = i;

				constexpr int yOffset = 0;
				CG_DrawPic(holdX, y + yOffset, iconSize, iconSize, weaponInfo->altweaponIcon);

				printedIconCnt++;
				if (printedIconCnt == MAXLOADICONSPERROW)
				{
					break;
				}

				holdX += iconSize + pad;
			}
		}
		else
		{
			if (cent->client->charKOTORWeapons == 1)
			{
				if (weaponData[i].alt_weapon_Icon_file[0])
				{
					CG_RegisterWeapon(i);
					const weaponInfo_t* weaponInfo = &cg_weapons[i];
					endIndex = i;

					constexpr int yOffset = 0;
					CG_DrawPic(holdX, y + yOffset, iconSize, iconSize, weaponInfo->altweaponIcon);

					printedIconCnt++;
					if (printedIconCnt == MAXLOADICONSPERROW)
					{
						break;
					}

					holdX += iconSize + pad;
				}
			}
			else
			{
				if (weaponData[i].weapon_Icon_file[0])
				{
					CG_RegisterWeapon(i);
					const weaponInfo_t* weaponInfo = &cg_weapons[i];
					endIndex = i;

					constexpr int yOffset = 0;
					CG_DrawPic(holdX, y + yOffset, iconSize, iconSize, weaponInfo->weaponIcon);

					printedIconCnt++;
					if (printedIconCnt == MAXLOADICONSPERROW)
					{
						break;
					}

					holdX += iconSize + pad;
				}
			}
		}
	}

	return endIndex;
}

// Print weapons the player is carrying
// Two rows print if there are too many
static void CG_DrawLoadWeapons(const char* weapons)
{
	// count the number of weapons owned
	int iconCnt = 0;
	for (int i = 1; i < MAXLOADWEAPONS; i++)
	{
		if (weapons[i])
		{
			iconCnt++;
		}
	}

	if (!iconCnt) // If no weapons, don't display
	{
		return;
	}

	//TODO: allow for more rows of icons??
	// Single line of icons
	if (iconCnt <= MAXLOADICONSPERROW)
	{
		CG_DrawLoadWeaponsPrintRow("weaponicons_singlerow", weapons, iconCnt, 0);
	}
	// Two lines of icons
	else
	{
		// Print top row
		const int endIndex = CG_DrawLoadWeaponsPrintRow("weaponicons_row1", weapons, MAXLOADICONSPERROW, 0);

		// Print second row
		const int rowIconCnt = iconCnt - MAXLOADICONSPERROW;
		CG_DrawLoadWeaponsPrintRow("weaponicons_row2", weapons, rowIconCnt, endIndex + 1);
	}

	cgi_R_SetColor(nullptr);
}

static int CG_DrawLoadForcePrintRow(const char* itemName, const int forceBits, const int rowIconCnt,
	const int startIndex)
{
	int endIndex = 0, printedIconCnt = 0;
	int x = 0, y = 0;
	int width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;

	if (!cgi_UI_GetMenuItemInfo(
		"loadScreen",
		itemName,
		&x,
		&y,
		&width,
		&height,
		color,
		&background))
	{
		return 0;
	}

	cgi_R_SetColor(color);

	// calculate placement of weapon icons
	int holdX = x + (width - (maxload_forceiconsize * rowIconCnt + MAXLOAD_FORCEICONPAD * (rowIconCnt - 1))) / 2;

	for (int i = startIndex; i < MAX_SHOWPOWERS; i++)
	{
		if (!CG_ForcePower_Valid(forceBits, i)) // Does he have this power?
		{
			continue;
		}

		if (force_icons[showPowers[i]])
		{
			constexpr int yOffset = 0;
			endIndex = i;

			CG_DrawPic(holdX, y + yOffset, maxload_forceiconsize, maxload_forceiconsize, force_icons[showPowers[i]]);

			printedIconCnt++;
			if (printedIconCnt == MAXLOADICONSPERROW)
			{
				break;
			}

			holdX += maxload_forceiconsize + MAXLOAD_FORCEICONPAD;
		}
	}

	return endIndex;
}

int loadForcePowerLevel[NUM_FORCE_POWERS];

/*
===============
ForcePowerDataPad_Valid
===============
*/
qboolean CG_ForcePower_Valid(const int forceKnownBits, const int index)
{
	if (forceKnownBits & 1 << showPowers[index] &&
		loadForcePowerLevel[showPowers[index]]) // Does he have the force power?
	{
		return qtrue;
	}

	return qfalse;
}

// Print force powers the player is using
// Two rows print if there are too many
static void CG_DrawLoadForcePowers(const int forceBits)
{
	int iconCnt = 0;

	// Count the number of force powers known
	for (int i = 0; i < MAX_SHOWPOWERS; ++i)
	{
		if (CG_ForcePower_Valid(forceBits, i))
		{
			iconCnt++;
		}
	}

	if (!iconCnt) // If no force powers, don't display
	{
		return;
	}

	// Single line of icons
	if (iconCnt <= MAXLOADICONSPERROW)
	{
		CG_DrawLoadForcePrintRow("forceicons_singlerow", forceBits, iconCnt, 0);
	}
	// Two lines of icons
	else
	{
		// Print top row
		const int endIndex = CG_DrawLoadForcePrintRow("forceicons_row1", forceBits, MAXLOADICONSPERROW, 0);

		// Print second row
		const int rowIconCnt = iconCnt - MAXLOADICONSPERROW;
		CG_DrawLoadForcePrintRow("forceicons_row2", forceBits, rowIconCnt, endIndex + 1);
	}

	cgi_R_SetColor(nullptr);
}

// Get the player weapons and force power info
static void CG_GetLoadScreenInfo(char* weapons, int* forceBits)
{
	char s[MAX_STRING_CHARS] = {};
	int iDummy = 0;
	float fDummy = 0.0f;
	const char* var = nullptr;

	// Load the saved player state string
	gi.Cvar_VariableStringBuffer(sCVARNAME_PLAYERSAVE, s, sizeof(s));

	// Get player weapons and force powers known from the save string
	if (s[0] != '\0')
	{
		//              |general info                 |-force powers
		// We care only about forceBits here; other fields go into dummy vars.
		const int numRead = sscanf(
			s,
			"%i %i %i %i %i %i %f %f %f %i %i",
			&iDummy, // &client->ps.stats[STAT_HEALTH],
			&iDummy, // &client->ps.stats[STAT_ARMOR],
			&iDummy, // &client->ps.stats[STAT_ITEMS],
			&iDummy, // &client->ps.weapon,
			&iDummy, // &client->ps.weaponstate,
			&iDummy, // &client->ps.batteryCharge,
			&fDummy, // &client->ps.viewangles[0],
			&fDummy, // &client->ps.viewangles[1],
			&fDummy, // &client->ps.viewangles[2],
			forceBits, // &client->ps.forcePowersKnown,
			&iDummy    // &client->ps.forcePower
		);

		// Basic sanity check: if parsing failed, clear forceBits to a safe default.
		if (numRead < 10)
		{
			*forceBits = 0;
		}
	}

	// Load the weapon list string
	gi.Cvar_VariableStringBuffer("playerweaps", s, sizeof(s));

	int i = 0;

	if (s[0] != '\0')
	{
		var = strtok(s, " ");
		while (var != NULL && i < WP_NUM_WEAPONS)
		{
			// While there are tokens in "s"
			weapons[i] = (char)atoi(var);
			++i;

			// Get next token
			var = strtok(NULL, " ");
		}

		// If we didn't get the expected number of weapons, log it but keep running.
		if (i != WP_NUM_WEAPONS)
		{
			Com_Printf("CG_GetLoadScreenInfo: expected %d weapons, got %d\n",
				WP_NUM_WEAPONS, i);
		}
	}
	else
	{
		// No weapon data; mark first slot invalid.
		weapons[0] = -1;
	}

	// The new JK2 stuff - force powers, etc...
	gi.Cvar_VariableStringBuffer("playerfplvl", s, sizeof(s));

	i = 0;
	var = strtok(s, " ");
	while (var != NULL && i < NUM_FORCE_POWERS)
	{
		// While there are tokens in "s"
		loadForcePowerLevel[i] = atoi(var);
		++i;

		// Get next token
		var = strtok(NULL, " ");
	}
}

/*
====================
CG_DrawLoadingScreen

Load screen displays the map pic, the mission briefing and weapons/force powers
====================
*/

static void CG_DrawLoadingScreen(const qhandle_t levelshot, const char* map_name)
{
	int x_pos = 0, y_pos = 0, width = 0, height = 0;
	vec4_t color = {};
	qhandle_t background = 0;
	int forcepowers = 0;
	char weapons[WP_NUM_WEAPONS] = {}; // SJE: zeroed - a short playerweaps string (old save) left the rest as garbage icons

	// Get mission briefing for load screen
	if (cgi_SP_GetStringTextString(va("BRIEFINGS_%s", map_name), nullptr, 0) == 0)
	{
		cgi_Cvar_Set("ui_missionbriefing", "@BRIEFINGS_NONE");
	}
	else
	{
		cgi_Cvar_Set("ui_missionbriefing", va("@BRIEFINGS_%s", map_name));
	}

	// Print background
	if (cgi_UI_GetMenuItemInfo(
		"loadScreen",
		"background",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, background);
	}

	// Print level pic
	if (cgi_UI_GetMenuItemInfo(
		"loadScreen",
		"mappic",
		&x_pos,
		&y_pos,
		&width,
		&height,
		color,
		&background))
	{
		cgi_R_SetColor(color);
		CG_DrawPic(x_pos, y_pos, width, height, levelshot);

		extern SavedGameJustLoaded_e g_eSavedGameJustLoaded;
		if (cg_com_outcast.integer == 1 && g_eSavedGameJustLoaded == eFULL)
		{
			// JKO (as JK2): a loaded save shows the picture taken when it was saved, over the levelshot
			// (the engine draws nothing if the save has no picture, so the levelshot stays)
			cgi_R_SetColor(nullptr);
			cgi_R_DrawScreenShot(x_pos, y_pos, width, height);
		}
	}

	// Get player weapons and force power info
	CG_GetLoadScreenInfo(weapons, &forcepowers);

	// Print weapon icons
	if (weapons[0] > -1)
	{
		CG_DrawLoadWeapons(weapons);
	}

	// Print force power icons
	if (forcepowers)
	{
		CG_DrawLoadForcePowers(forcepowers);
	}
}

/*
====================
CG_DrawInformation

Draw all the status / pacifier stuff during level loading
====================
*/

int SCREENTIP_NEXT_UPDATE_TIME = 0;

static void LoadTips(void)
{
	const int time = cgi_Milliseconds();

	if (SCREENTIP_NEXT_UPDATE_TIME == 0 || SCREENTIP_NEXT_UPDATE_TIME < time)
	{
		static int lastIndex = -1;
		int index = 0;

		do {
			index = Q_irand(1, 20);
		} while (index == lastIndex);

		lastIndex = index;

		cgi_Cvar_Set("ui_tipsbriefing", va("@LOADTIPS_TIP%d", index));
		SCREENTIP_NEXT_UPDATE_TIME = time + 3500;
	}
}

int SCREENSHOT_TOTAL = 8;
int SCREENSHOT_CHOICE = 0;
int SCREENSHOT_NEXT_UPDATE_TIME = 0;
char SCREENSHOT_CURRENT[64] = { 0 };
#else
			if (com_rend2.integer == 1) //rend2 is on
			{
				CG_DrawSmallProportionalString(400, 2, CG_GetStringEdString("MD_MENU_MP", "REND2TIP"), UI_CENTER | UI_SMALLFONT | UI_DROPSHADOW, colorWhite);
			}
		}

	}
}
#endif

static char* cg_GetCurrentLevelshot1(const char* s)
{
	const qhandle_t levelshot1 = cgi_R_RegisterShaderNoMip(va("levelshots/%s", s));
	const int time = cgi_Milliseconds();

	if (levelshot1 && SCREENSHOT_NEXT_UPDATE_TIME == 0)
	{
#ifdef SP_GAME
		SCREENSHOT_NEXT_UPDATE_TIME = time + 10000;
#else
		SCREENSHOT_NEXT_UPDATE_TIME = time + 2500;
#endif
		memset(SCREENSHOT_CURRENT, 0, sizeof SCREENSHOT_CURRENT);
		strcpy(SCREENSHOT_CURRENT, va("levelshots/%s", s));
		return SCREENSHOT_CURRENT;
	}

	if (SCREENSHOT_NEXT_UPDATE_TIME < time || SCREENSHOT_NEXT_UPDATE_TIME == 0)
	{
#ifdef SP_GAME
		SCREENSHOT_NEXT_UPDATE_TIME = time + 10000;
		SCREENSHOT_CHOICE = Q_irand(0, SCREENSHOT_TOTAL);
#else
		if (SCREENSHOT_TOTAL < 0)
		{
			// Count and register them...
			SCREENSHOT_TOTAL = 0;

			while (1)
			{
				char screenShot[128] = { 0 };

				strcpy(screenShot, va("menu/art/unknownmap_mp%i", SCREENSHOT_TOTAL));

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

		SCREENSHOT_CHOICE = Q_flrand(0, SCREENSHOT_TOTAL);
#endif
		memset(SCREENSHOT_CURRENT, 0, sizeof SCREENSHOT_CURRENT);
#ifdef SP_GAME
		strcpy(SCREENSHOT_CURRENT, va("menu/art/unknownmap%i", SCREENSHOT_CHOICE));
#else
		strcpy(SCREENSHOT_CURRENT, va("menu/art/unknownmap_mp%i", SCREENSHOT_CHOICE));
#endif
	}
	return SCREENSHOT_CURRENT;
}

static char* cg_GetCurrentLevelshot2(const char* s)
{
	const qhandle_t levelshot2 = cgi_R_RegisterShaderNoMip(va("levelshots/%s2", s));
	const int time = cgi_Milliseconds();

	if (levelshot2 && SCREENSHOT_NEXT_UPDATE_TIME == 0)
	{
		SCREENSHOT_NEXT_UPDATE_TIME = time + 2500;
		memset(SCREENSHOT_CURRENT, 0, sizeof SCREENSHOT_CURRENT);
#ifdef SP_GAME
		strcpy(SCREENSHOT_CURRENT, va("levelshots/%s2", s));
#else
		strcpy(SCREENSHOT_CURRENT, va("levelshots/%s", s));
#endif
		return SCREENSHOT_CURRENT;
	}

	if (SCREENSHOT_NEXT_UPDATE_TIME < time || SCREENSHOT_NEXT_UPDATE_TIME == 0)
	{
#ifndef SP_GAME
		if (SCREENSHOT_TOTAL < 0)
		{
			// Count and register them...
			SCREENSHOT_TOTAL = 0;

			while (1)
			{
				char screenShot[128] = { 0 };

				strcpy(screenShot, va("menu/art/unknownmap_mp%i", SCREENSHOT_TOTAL));

				if (!trap->R_RegisterShaderNoMip(screenShot))
				{
					// Found the last one...
					break;
				}

				SCREENSHOT_TOTAL++;
			}

			SCREENSHOT_TOTAL--;
		}
#endif
		SCREENSHOT_NEXT_UPDATE_TIME = time + 2500;

#ifdef SP_GAME
		SCREENSHOT_CHOICE = Q_irand(0, SCREENSHOT_TOTAL);
#else
		SCREENSHOT_CHOICE = Q_flrand(0, SCREENSHOT_TOTAL);
#endif
		memset(SCREENSHOT_CURRENT, 0, sizeof SCREENSHOT_CURRENT);
#ifdef SP_GAME
		strcpy(SCREENSHOT_CURRENT, va("menu/art/unknownmap%i", SCREENSHOT_CHOICE));
#else
		strcpy(SCREENSHOT_CURRENT, va("menu/art/unknownmap_mp%i", SCREENSHOT_CHOICE));
#endif
	}
	return SCREENSHOT_CURRENT;
}

#ifdef SP_GAME
void CG_DrawInformation(void)
{
	// draw the dialog background
	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	extern SavedGameJustLoaded_e g_eSavedGameJustLoaded;
#else
int SCREENTIP_NEXT_UPDATE_TIME = 0;
int SCREENTIP_CURRENT_INDEX = -1;

static void LoadTips(void)
{
	const int time = cgi_Milliseconds();

	static const char* tipKeys[20] = {
		"TIP1",  "TIP2",  "TIP3",  "TIP4",  "TIP5",
		"TIP6",  "TIP7",  "TIP8",  "TIP9",  "TIP10",
		"TIP11", "TIP12", "TIP13", "TIP14", "TIP15",
		"TIP16", "TIP17", "TIP18", "TIP19", "TIP20"
	};

	// Pick a new tip every 3.5 seconds
	if (SCREENTIP_NEXT_UPDATE_TIME == 0 || SCREENTIP_NEXT_UPDATE_TIME < time)
	{
		int index = 0;

		// Prevent repeating the same tip
		do {
			index = rand() % 20;
		} while (index == SCREENTIP_CURRENT_INDEX);

		SCREENTIP_CURRENT_INDEX = index;

		// 3500 ms = 3.5 seconds
		SCREENTIP_NEXT_UPDATE_TIME = time + 3500;
	}

	// Draw the current tip EVERY frame
	if (SCREENTIP_CURRENT_INDEX >= 0)
	{
		CG_DrawSmallProportionalString(
			560, 400,
			CG_GetStringEdString("LOADTIPSMP", (char*)tipKeys[SCREENTIP_CURRENT_INDEX]),
			UI_RIGHT | UI_SMALLFONT | UI_DROPSHADOW,
			colorWhite
		);
	}
}

void CG_DrawInformation(void)
{
	int value = 0;
	char buf[1024] = { 0 };
	const int i_prop_height = 18; // I know, this is total crap, but as a post release asian-hack....  -Ste

	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* sys_info = CG_ConfigString(CS_SYSTEMINFO);

	const char* s = Info_ValueForKey(info, "mapname");
#endif

	qhandle_t levelshot = cgi_R_RegisterShaderNoMip(va("levelshots/%s", s));
	qhandle_t levelshot2 = cgi_R_RegisterShaderNoMip(va("levelshots/%s2", s));
#ifdef SP_GAME
	qhandle_t Loadshot = cgi_R_RegisterShaderNoMip("menu/art/loadshot");
	qhandle_t Loadshot2 = cgi_R_RegisterShaderNoMip("menu/art/loadshot2");
#endif

	if (!levelshot)
	{
		levelshot = cgi_R_RegisterShaderNoMip(cg_GetCurrentLevelshot1(s));
	}
	if (!levelshot2)
	{
		levelshot2 = cgi_R_RegisterShaderNoMip(cg_GetCurrentLevelshot2(s));
	}

#ifdef SP_GAME
	if (!Loadshot)
	{
		Loadshot = cgi_R_RegisterShaderNoMip(cg_GetCurrentLevelshot1(s));
	}
	if (!Loadshot2)
	{
		Loadshot2 = cgi_R_RegisterShaderNoMip(cg_GetCurrentLevelshot1(s));
	}

	if (g_eSavedGameJustLoaded != eFULL
		&& (strcmp(s, "yavin1") == 0
			|| strcmp(s, "demo") == 0
			|| strcmp(s, "01nar") == 0
			|| strcmp(s, "md2_bd_ch") == 0
			|| strcmp(s, "md_sn_intro_jedi") == 0
			|| strcmp(s, "md_sn_intro_jedi2") == 0
			|| strcmp(s, "md_ch_battledroids") == 0
			|| strcmp(s, "md_ep4_intro") == 0
			|| strcmp(s, "secbase") == 0
			|| strcmp(s, "level0") == 0
			|| strcmp(s, "part_1") == 0
			|| strcmp(s, "kejim_post") == 0)) //special case for first map!
	{
		constexpr char text[1024] = { 0 };
		if (cg.loadLCARSStage <= 4 && cg_com_rend2.integer == 1)
		{
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Loadshot2);
		}
		else
		{
			CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Loadshot);

			const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontMedium, 1.0f);
			cgi_R_Font_DrawString(320 - w / 2, 140, text, colorTable[CT_ICON_BLUE], cgs.media.qhFontMedium, -1, 1.0f);
		}
	}
	else
	{
		if (cg_com_outcast.integer == 1)
		{
			if (cg.loadLCARSStage >= 4)
			{
				CG_DrawLoadingScreen(levelshot2, s);
				if (cg_com_outcast.integer == 1)
				{
					CG_MissionCompletion();
				}
			}
			else
			{
				CG_DrawLoadingScreen(levelshot, s);
			}
		}
		else
		{
			CG_DrawLoadingScreen(levelshot, s);
		}
		cgi_UI_Menu_Paint(cgi_UI_GetMenuByName("loadscreen"), qtrue);
		CG_LoadBar();
		LoadTips();
	}

	// draw info string information

	// map-specific message (long map name)
	s = CG_ConfigString(CS_MESSAGE);

	if (s[0])
	{
		constexpr int y = 20;
		if (s[0] == '@')
		{
			char text[1024] = { 0 };
			cgi_SP_GetStringTextString(s + 1, text, sizeof text);
			cgi_R_Font_DrawString(15, y, va("\"%s\"", text), colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 1.0f);
		}
		else
		{
			cgi_R_Font_DrawString(15, y, va("\"%s\"", s), colorTable[CT_WHITE], cgs.media.qhFontMedium, -1, 1.0f);
		}
	}
}
#else
	trap->R_SetColor(NULL);

	if (cg.loadLCARSStage >= 4)
	{
		CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, levelshot2);
	}
	else
	{
		CG_DrawPic(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, levelshot);
	}

	CG_LoadBar();

	LoadTips();

	int y = 180 - 32;

	// don't print server lines if playing a local game
	trap->Cvar_VariableStringBuffer("sv_running", buf, sizeof buf);

	if (!atoi(buf))
	{
		// server hostname
		Q_strncpyz(buf, Info_ValueForKey(info, "sv_hostname"), sizeof buf);
		Q_CleanStr(buf);
		CG_DrawProportionalString(320, y, buf, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
		y += i_prop_height;

		// pure server
		s = Info_ValueForKey(sys_info, "sv_pure");
		if (s[0] == '1')
		{
			const char* psPure = CG_GetStringEdString("MD_MP_INGAME", "PURE_SERVER");
			CG_DrawProportionalString(320, y, psPure, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}

		// server-specific message of the day
		s = CG_ConfigString(CS_MOTD);
		if (s[0])
		{
			CG_DrawProportionalString(320, y, s, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}

		{
			// display global MOTD at bottom (mirrors ui_main UI_DrawConnectScreen
			char motd_string[1024] = { 0 };
			trap->Cvar_VariableStringBuffer("cl_motdString", motd_string, sizeof motd_string);

			if (motd_string[0])
			{
				CG_DrawProportionalString(320, 425, motd_string, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			}
		}

		// some extra space after hostname and motd
		y += 10;
	}

	// map-specific message (long map name)
	s = CG_ConfigString(CS_MESSAGE);
	if (s[0])
	{
		CG_DrawProportionalString(320, y, s, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
		y += i_prop_height;
	}

	// cheats warning
	s = Info_ValueForKey(sys_info, "sv_cheats");
	if (s[0] == '1')
	{
		CG_DrawProportionalString(320, y, CG_GetStringEdString("MD_MP_INGAME", "CHEATSAREENABLED"),
			UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
		y += i_prop_height;
	}

	// game type
	s = BG_GetGametypeString(cgs.gametype);
	CG_DrawProportionalString(320, y, s, UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
	y += i_prop_height;

	if (cgs.gametype != GT_SIEGE)
	{
		if (cgs.gametype != GT_SINGLE_PLAYER)
		{
			value = atoi(Info_ValueForKey(info, "timelimit"));
			if (value)
			{
				CG_DrawProportionalString(320, y, va("%s %i", CG_GetStringEdString("MD_MP_INGAME", "TIMELIMIT"), value),
					UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
				y += i_prop_height;
			}
		}

		if (cgs.gametype < GT_CTF && cgs.gametype != GT_SINGLE_PLAYER)
		{
			value = atoi(Info_ValueForKey(info, "fraglimit"));
			if (value)
			{
				CG_DrawProportionalString(320, y, va("%s %i", CG_GetStringEdString("MD_MP_INGAME", "FRAGLIMIT"), value),
					UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
				y += i_prop_height;
			}

			if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
			{
				value = atoi(Info_ValueForKey(info, "duel_fraglimit"));
				if (value)
				{
					CG_DrawProportionalString(320, y, va("%s %i", CG_GetStringEdString("MD_MP_INGAME", "WINLIMIT"), value),
						UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
					y += i_prop_height;
				}
			}
		}
	}

	if (cgs.gametype >= GT_CTF)
	{
		value = atoi(Info_ValueForKey(info, "capturelimit"));
		if (value)
		{
			CG_DrawProportionalString(320, y, va("%s %i", CG_GetStringEdString("MD_MP_INGAME", "CAPTURELIMIT"), value),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
	}

	if (cgs.gametype >= GT_TEAM)
	{
		value = atoi(Info_ValueForKey(info, "g_forceBasedTeams"));
		if (value)
		{
			CG_DrawProportionalString(320, y, CG_GetStringEdString("MD_MP_INGAME", "FORCEBASEDTEAMS"),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
	}

	if (cgs.gametype != GT_SIEGE)
	{
		const int value_nofp = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));

		value = atoi(Info_ValueForKey(info, "g_maxForceRank"));
		if (value && value_nofp != FORCE_ALLOFF && value < NUM_FORCE_MASTERY_LEVELS)
		{
			char text[1024] = { 0 };

			trap->SE_GetStringTextString("MD_MP_INGAME_MAXFORCERANK", text, sizeof text);

			CG_DrawProportionalString(
				320, y, va("%s %s", text, CG_GetStringEdString("MD_MP_INGAME", forceMasteryLevels[value])),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value_nofp != FORCE_ALLOFF)
		{
			char text[1024] = { 0 };
			trap->SE_GetStringTextString("MD_MP_INGAME_MAXFORCERANK", text, sizeof text);

			CG_DrawProportionalString(
				320, y, va("%s %s", text, (char*)CG_GetStringEdString("MD_MP_INGAME", forceMasteryLevels[7])),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}

		if (value_nofp == FORCE_ALLOFF)
		{
			CG_DrawProportionalString(320, y, va("%s", (char*)CG_GetStringEdString("MD_MP_INGAME", "NOFPSET")),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value_nofp == FORCE_JUMPONLY)
		{
			CG_DrawProportionalString(320, y, va("%s", (char*)CG_GetStringEdString("MD_MP_INGAME", "NOFPSET")),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value_nofp == FORCE_NEUTRALSONLY)
		{
			CG_DrawProportionalString(320, y, "Neutral Force Powers Only", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW,
				colorWhite);
			y += i_prop_height;
		}
		else if (value_nofp)
		{
			CG_DrawProportionalString(320, y, "Custom Force Setup", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW,
				colorWhite);
			y += i_prop_height;
		}

		if (cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL)
		{
			value = atoi(Info_ValueForKey(info, "g_duelWeaponDisable"));
		}
		else
		{
			value = atoi(Info_ValueForKey(info, "g_weaponDisable"));
		}
		if (cgs.gametype != GT_JEDIMASTER && value == WP_SABERSONLY)
		{
			CG_DrawProportionalString(320, y, va("%s", (char*)CG_GetStringEdString("MD_MP_INGAME", "SABERONLYSET")),
				UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value == WP_MELEEONLY)
		{
			CG_DrawProportionalString(320, y, "Melee Only", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value == WP_MELEESABERS)
		{
			CG_DrawProportionalString(320, y, "Sabers & Melee Only", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW,
				colorWhite);
			y += i_prop_height;
		}
		else if (value == WP_NOEXPLOS)
		{
			CG_DrawProportionalString(320, y, "No Explosives", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW, colorWhite);
			y += i_prop_height;
		}
		else if (value)
		{
			CG_DrawProportionalString(320, y, "Custom Weapon Setup", UI_CENTER | UI_INFOFONT | UI_DROPSHADOW,
				colorWhite);
			y += i_prop_height;
		}
	}
}

/*
===================
CG_LoadBar
===================
*/

#define LOADBAR_CLIP_WIDTH		256
#define LOADBAR_CLIP_HEIGHT		64
#endif
