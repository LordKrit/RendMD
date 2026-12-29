/*
===========================================================================
This file is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// cg_chatbox.c -- MP: the chat box (2026-12-25, asked for by the team; the idea is from Jedi Knight Galaxies' chat box,
// the code is new). While a player types, a box with the last messages and a line to type in stands where the chat
// always was; the game goes on behind it.
//
// Who does what: the engine still owns the chat's keys (messagemode to messagemode4, KEYCATCH_MESSAGE, cl_keys.cpp and
// cl_console.cpp). It offers the messagemode commands to CG_ChatBox_Command and, once that takes them, passes every key
// and character on to CG_KeyEvent. A cgame that doesn't know them gets the engine's old chat line.
//
// Nothing changes for the server: say, say_team and tell are sent as ever, so Adminmute, allies and logs work as before.

#include "cg_local.h"
#include "ui/ui_shared.h"

#define CB_HISTORY			256		// lines, not messages
#define CB_LINE				200
#define CB_ROWS				9		// lines of history that show at once
#define CB_SCALE			0.65f	// as the chat without the box
#define CB_ROW_HEIGHT		13.0f
#define CB_X				6.0f
#define CB_WIDTH			232.0f	// ends left of the player's own model in the middle of the screen (dennis 2026-12-25)
#define CB_LABEL_WIDTH		90		// "To <name>:" at most, the rest of the line is for the message
#define CB_PAD				4.0f
#define CB_TEXT_UP			3.0f	// the font draws its letters low in their row: up into it (seen in the game 2026-12-26)
#define CB_FADE				150		// ms
#define CB_NOTE_TIME		4000	// ms

typedef enum
{
	CBM_ALL,
	CBM_TEAM,
	CBM_PRIVATE
} chatBoxMode_t;

typedef struct
{
	qboolean open;
	int openTime; // real time: the box also fades in while the game is paused or in slow motion
	chatBoxMode_t mode;
	int target; // CBM_PRIVATE
	char targetName[MAX_NETNAME]; // the slot can go to somebody else while the player types

	char text[MAX_SAY_TEXT]; // the server cuts at the same length
	int len;
	int cursor;
	int scroll; // first character that shows

	char note[128]; // a word to the player, in place of the help line
	int noteTime;
} chatBox_t;

static chatBox_t box;

static char cbHistory[CB_HISTORY][CB_LINE];
static int cbHistoryCount = 0; // all lines ever added
static int cbHistoryBack = 0; // how many lines the player has scrolled back

static int cbLastTell = -1; // who the last private message was from or to: for /r and TAB

/*
====================================
the history
====================================
*/
static int CG_ChatBox_LinesKept(void)
{
	return cbHistoryCount < CB_HISTORY ? cbHistoryCount : CB_HISTORY;
}

static void CG_ChatBox_Scroll(const int lines)
{
	const int most = CG_ChatBox_LinesKept() - CB_ROWS;

	cbHistoryBack += lines;
	if (cbHistoryBack > most)
	{
		cbHistoryBack = most;
	}
	if (cbHistoryBack < 0)
	{
		cbHistoryBack = 0;
	}
}

static void CG_ChatBox_AddLine(const char* line)
{
	Q_strncpyz(cbHistory[cbHistoryCount % CB_HISTORY], line, CB_LINE);
	cbHistoryCount++;
	if (cbHistoryBack)
	{
		CG_ChatBox_Scroll(1); // the player reads older lines: they stay where they are
	}
}

// a chat message, as it is drawn: broken into lines that fit the box, each with the colour the one before ended with
void CG_ChatBox_AddHistory(const char* message)
{
	const float width = CB_WIDTH - 2 * CB_PAD;
	char line[CB_LINE] = { 0 };
	char color = COLOR_WHITE;
	const char* p = message;

	while (*p)
	{
		int len;
		int space = -1; // where the last space of this line is, in the message
		int used = 0;

		Com_sprintf(line, sizeof line, "%c%c", Q_COLOR_ESCAPE, color);
		len = (int)strlen(line);

		while (p[used] && len < CB_LINE - 3)
		{
			if (Q_IsColorString(p + used))
			{
				line[len++] = p[used++];
				line[len++] = p[used++];
				line[len] = 0;
				continue;
			}
			line[len++] = p[used];
			line[len] = 0;
			if (CG_Text_Width(line, CB_SCALE, FONT_SMALL) > width)
			{
				line[--len] = 0;
				break;
			}
			if (p[used] == ' ')
			{
				space = used;
			}
			used++;
		}

		if (p[used] && space > 0)
		{
			// the word that did not fit goes to the next line whole
			len -= used - space;
			line[len] = 0;
			used = space + 1;
		}
		else if (!used)
		{
			used = 1; // (never stand still)
		}

		for (int i = 0; i < used; i++)
		{
			if (Q_IsColorString(p + i))
			{
				color = p[i + 1];
				i++;
			}
		}
		p += used;
		CG_ChatBox_AddLine(line);
	}
}

// the server's text of a message before the escape characters are out, and the number of who sent it (G_SayTo): a
// private one starts with EC"[", which no player can type
void CG_ChatBox_NoteTell(const char* text, const int client)
{
	if (text[0] == '\x19' && text[1] == '[' && client >= 0 && client < MAX_CLIENTS && client != cg.clientNum)
	{
		cbLastTell = client;
	}
}

/*
====================================
who hears it
====================================
*/
static void CG_ChatBox_Note(const char* text)
{
	Q_strncpyz(box.note, text, sizeof box.note);
	box.noteTime = trap->Milliseconds() + CB_NOTE_TIME;
}

static qboolean CG_ChatBox_CanTell(const int client)
{
	return client >= 0 && client < MAX_CLIENTS && client != cg.clientNum && cgs.clientinfo[client].infoValid
		? qtrue : qfalse;
}

static void CG_ChatBox_SetPrivate(const int client)
{
	box.mode = CBM_PRIVATE;
	box.target = client;
	Q_strncpyz(box.targetName, cgs.clientinfo[client].name, sizeof box.targetName);
}

static void CG_ChatBox_SetText(const char* text)
{
	char temp[MAX_SAY_TEXT] = { 0 };

	Q_strncpyz(temp, text, sizeof temp); // (may be a part of box.text)
	Q_strncpyz(box.text, temp, sizeof box.text);
	box.len = box.cursor = (int)strlen(box.text);
	box.scroll = 0;
}

// a player by a part of the name, colours and case left out; -1 = nobody, -2 = more than one
static int CG_ChatBox_FindPlayer(const char* part)
{
	int found = -1;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		char name[MAX_NETNAME] = { 0 };

		if (!CG_ChatBox_CanTell(i))
		{
			continue;
		}
		Q_strncpyz(name, cgs.clientinfo[i].name, sizeof name);
		Q_StripColor(name);
		if (!Q_stricmp(name, part))
		{
			return i;
		}
		if (Q_stristr(name, part))
		{
			found = found == -1 ? i : -2;
		}
	}
	return found;
}

// "/s ", "/t ", "/r " and "/p name " at the start of the line switch who hears it. Called when a space was typed, and
// before the line is sent (sending). Returns qfalse if the line must not go out as it stands: it was meant to be private
static qboolean CG_ChatBox_CheckSwitch(const qboolean sending)
{
	const char* t = box.text;

	if (t[0] != '/' || !t[1] || (t[2] && t[2] != ' '))
	{
		return qtrue;
	}

	switch (t[1])
	{
	case 's':
	case 'S':
		box.mode = CBM_ALL;
		break;
	case 't':
	case 'T':
		box.mode = CBM_TEAM;
		break;
	case 'r':
	case 'R':
		if (!CG_ChatBox_CanTell(cbLastTell))
		{
			CG_ChatBox_Note("Nobody to reply to.");
			return qfalse;
		}
		CG_ChatBox_SetPrivate(cbLastTell);
		break;
	case 'p':
	case 'P':
	{
		char name[MAX_NETNAME] = { 0 };
		const char* rest;
		int client;

		if (!t[2] || !t[3])
		{
			if (sending)
			{
				CG_ChatBox_Note("Type /p, a part of the player's name, and the message.");
			}
			return qfalse;
		}
		rest = strchr(t + 3, ' ');
		if (!rest)
		{
			if (!sending)
			{
				return qfalse; // still typing the name
			}
			rest = t + strlen(t);
		}
		Q_strncpyz(name, t + 3, sizeof name);
		if (rest - (t + 3) < (int)sizeof name)
		{
			name[rest - (t + 3)] = 0;
		}
		client = name[0] ? CG_ChatBox_FindPlayer(name) : -1;
		if (client < 0)
		{
			CG_ChatBox_Note(va(client == -2 ? "More than one player fits \"%s\"." : "No player fits \"%s\".", name));
			return qfalse;
		}
		CG_ChatBox_SetPrivate(client);
		CG_ChatBox_SetText(*rest ? rest + 1 : "");
		return qtrue;
	}
	default:
		return qtrue;
	}
	CG_ChatBox_SetText(t[2] ? t + 3 : "");
	return qtrue;
}

// TAB: everybody, the team, the last private partner
static void CG_ChatBox_NextMode(void)
{
	if (box.mode == CBM_ALL)
	{
		box.mode = CBM_TEAM;
	}
	else if (box.mode == CBM_TEAM && CG_ChatBox_CanTell(cbLastTell))
	{
		CG_ChatBox_SetPrivate(cbLastTell);
	}
	else
	{
		box.mode = CBM_ALL;
	}
}

/*
====================================
opening, closing, sending
====================================
*/
static void CG_ChatBox_Close(void)
{
	box.open = qfalse;
	cbHistoryBack = 0;
	trap->Key_SetCatcher(trap->Key_GetCatcher() & ~KEYCATCH_MESSAGE);
}

// the engine takes KEYCATCH_MESSAGE away by itself too (a new map, a video restart)
static qboolean CG_ChatBox_IsOpen(void)
{
	if (box.open && !(trap->Key_GetCatcher() & KEYCATCH_MESSAGE))
	{
		box.open = qfalse;
		cbHistoryBack = 0;
	}
	return box.open;
}

// messagemode (all), messagemode2 (team), messagemode3 (the player in the crosshair), messagemode4 (the last attacker).
// qtrue = taken, the engine leaves its own chat line out
qboolean CG_ChatBox_Command(const char* cmd)
{
	int client = -1;
	chatBoxMode_t mode = CBM_ALL;

	if (Q_stricmpn(cmd, "messagemode", 11) || (cmd[11] && cmd[12]))
	{
		return qfalse;
	}

	switch (cmd[11])
	{
	case 0:
		break;
	case '2':
		mode = CBM_TEAM;
		break;
	case '3':
	case '4':
		mode = CBM_PRIVATE;
		client = cmd[11] == '3' ? CG_CrosshairPlayer() : CG_LastAttacker();
		break;
	default:
		return qfalse;
	}

	if (!cg.snap || cg.demoPlayback)
	{
		return qtrue;
	}
	if (mode == CBM_PRIVATE && !CG_ChatBox_CanTell(client))
	{
		return qtrue; // nobody there: as ever, nothing opens
	}

	memset(&box, 0, sizeof box);
	box.open = qtrue;
	box.openTime = trap->Milliseconds();
	box.mode = mode;
	if (mode == CBM_PRIVATE)
	{
		CG_ChatBox_SetPrivate(client);
	}
	cbHistoryBack = 0;
	trap->Key_SetCatcher(trap->Key_GetCatcher() | KEYCATCH_MESSAGE);
	return qtrue;
}

static void CG_ChatBox_Send(void)
{
	const qboolean typed = box.text[0] ? qtrue : qfalse;

	if (!CG_ChatBox_CheckSwitch(qtrue))
	{
		return; // the note says why; the line stays
	}
	if (!box.text[0])
	{
		if (!typed)
		{
			CG_ChatBox_Close();
		}
		return; // ("/t" and ENTER: switched, now the message)
	}

	for (char* c = box.text; *c; c++)
	{
		if (*c == '"')
		{
			*c = '\''; // a quote would end the text on its way to the server
		}
	}

	switch (box.mode)
	{
	case CBM_PRIVATE:
		if (!CG_ChatBox_CanTell(box.target))
		{
			CG_ChatBox_Note("That player has left. TAB: somebody else.");
			return;
		}
		if (strcmp(box.targetName, cgs.clientinfo[box.target].name))
		{
			// another name, maybe another player: never send a private word to the wrong one
			CG_ChatBox_SetPrivate(box.target);
			CG_ChatBox_Note("The name has changed. ENTER again to send.");
			return;
		}
		cbLastTell = box.target;
		trap->SendClientCommand(va("tell %i \"%s\"\n", box.target, box.text));
		break;
	case CBM_TEAM:
		trap->SendClientCommand(va("say_team \"%s\"\n", box.text));
		break;
	default:
		trap->SendClientCommand(va("say \"%s\"\n", box.text));
		break;
	}
	CG_ChatBox_Close();
}

/*
====================================
the keys
====================================
*/
static void CG_ChatBox_Delete(const int at)
{
	if (at < 0 || at >= box.len)
	{
		return;
	}
	memmove(box.text + at, box.text + at + 1, box.len - at);
	box.len--;
	if (box.cursor > at)
	{
		box.cursor--;
	}
}

static void CG_ChatBox_Char(const int ch)
{
	switch (ch)
	{
	case 'h' - 'a' + 1: // backspace
		CG_ChatBox_Delete(box.cursor - 1);
		return;
	case 'c' - 'a' + 1: // as on the old line: ctrl-c clears, ctrl-a and ctrl-e go to the ends
		CG_ChatBox_SetText("");
		return;
	case 'a' - 'a' + 1:
		box.cursor = 0;
		return;
	case 'e' - 'a' + 1:
		box.cursor = box.len;
		return;
	default:
		break;
	}

	if (ch < 32 || ch > 255 || box.len >= MAX_SAY_TEXT - 1)
	{
		return;
	}
	memmove(box.text + box.cursor + 1, box.text + box.cursor, box.len + 1 - box.cursor);
	box.text[box.cursor++] = (char)ch;
	box.len++;

	if (ch == ' ' && box.cursor == box.len)
	{
		CG_ChatBox_CheckSwitch(qfalse);
	}
}

// qtrue = the key was the chat box's
qboolean CG_ChatBox_KeyEvent(const int key, const qboolean down)
{
	if (!CG_ChatBox_IsOpen())
	{
		return qfalse;
	}
	if (!down)
	{
		return qtrue;
	}
	if (key & K_CHAR_FLAG)
	{
		CG_ChatBox_Char(key & ~K_CHAR_FLAG);
		return qtrue;
	}

	switch (key)
	{
	case A_ESCAPE:
		CG_ChatBox_Close();
		break;
	case A_ENTER:
	case A_KP_ENTER:
		CG_ChatBox_Send();
		break;
	case A_TAB:
		CG_ChatBox_NextMode();
		break;
	case A_DELETE:
		CG_ChatBox_Delete(box.cursor);
		break;
	case A_CURSOR_LEFT:
		if (box.cursor > 0)
		{
			box.cursor--;
		}
		break;
	case A_CURSOR_RIGHT:
		if (box.cursor < box.len)
		{
			box.cursor++;
		}
		break;
	case A_HOME:
		box.cursor = 0;
		break;
	case A_END:
		box.cursor = box.len;
		break;
	case A_CURSOR_UP:
		CG_ChatBox_Scroll(1);
		break;
	case A_CURSOR_DOWN:
		CG_ChatBox_Scroll(-1);
		break;
	case A_MWHEELUP:
		CG_ChatBox_Scroll(2);
		break;
	case A_MWHEELDOWN:
		CG_ChatBox_Scroll(-2);
		break;
	case A_PAGE_UP:
		CG_ChatBox_Scroll(CB_ROWS - 1);
		break;
	case A_PAGE_DOWN:
		CG_ChatBox_Scroll(1 - CB_ROWS);
		break;
	default:
		break;
	}
	return qtrue;
}

/*
====================================
drawing
====================================
*/

// how wide the first count characters of text are
static int CG_ChatBox_PartWidth(const char* text, const int count)
{
	char part[MAX_SAY_TEXT + 1] = { 0 };

	Q_strncpyz(part, text, count + 1 < (int)sizeof part ? count + 1 : (int)sizeof part);
	return CG_Text_Width(part, CB_SCALE, FONT_SMALL);
}

static void CG_ChatBox_DrawLine(const float y, const float alpha)
{
	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };
	char label[MAX_NETNAME + 16] = { 0 };
	char part[MAX_SAY_TEXT + 1] = { 0 };
	float x = CB_X + CB_PAD;
	float width;
	int count;

	switch (box.mode)
	{
	case CBM_PRIVATE:
	{
		char name[MAX_NETNAME] = { 0 };
		int len;

		Q_strncpyz(name, box.targetName, sizeof name);
		len = (int)strlen(name);
		Com_sprintf(label, sizeof label, "^6To %s^6:", name);
		while (len > 1 && CG_Text_Width(label, CB_SCALE, FONT_SMALL) > CB_LABEL_WIDTH)
		{
			// a long name: its beginning (and no half of a colour code at the end)
			name[--len] = 0;
			if (len > 1 && name[len - 1] == Q_COLOR_ESCAPE)
			{
				name[--len] = 0;
			}
			Com_sprintf(label, sizeof label, "^6To %s^6..:", name);
		}
		break;
	}
	case CBM_TEAM:
		// outside of the team games the server sends it to the allies, or to all without any (Cmd_SayTeam_f)
		Q_strncpyz(label, cgs.gametype >= GT_TEAM ? "^5Team:" : "^5Allies/all:", sizeof label);
		break;
	default:
		Q_strncpyz(label, "^2Say:", sizeof label);
		break;
	}

	color[3] = alpha;
	CG_Text_Paint(x, y - CB_TEXT_UP, CB_SCALE, color, label, 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
	x += CG_Text_Width(label, CB_SCALE, FONT_SMALL) + 5;
	width = CB_X + CB_WIDTH - CB_PAD - 2 - x;

	// a line longer than the box: move along with the cursor
	if (box.scroll > box.cursor)
	{
		box.scroll = box.cursor;
	}
	while (box.scroll < box.cursor && CG_ChatBox_PartWidth(box.text + box.scroll, box.cursor - box.scroll) > width)
	{
		box.scroll++;
	}
	while (box.scroll > 0 && CG_ChatBox_PartWidth(box.text + box.scroll - 1, box.len - box.scroll + 1) <= width)
	{
		box.scroll--; // (something was deleted: use the room)
	}
	count = box.len - box.scroll;
	while (count > 0 && CG_ChatBox_PartWidth(box.text + box.scroll, count) > width)
	{
		count--;
	}

	Q_strncpyz(part, box.text + box.scroll, count + 1);
	CG_Text_Paint(x, y - CB_TEXT_UP, CB_SCALE, color, part, 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);

	if (trap->Milliseconds() >> 8 & 1)
	{
		CG_FillRect(x + CG_ChatBox_PartWidth(box.text + box.scroll, box.cursor - box.scroll), y + 1, 1,
			CB_ROW_HEIGHT - 2, color);
	}
}

// the small line at the foot of the box, made smaller if it would run out of it
static void CG_ChatBox_DrawFoot(const float y, const char* text, vec4_t color)
{
	const float room = CB_WIDTH - 2 * CB_PAD;
	const float width = (float)CG_Text_Width(text, 0.55f, FONT_SMALL);

	CG_Text_Paint(CB_X + CB_PAD, y - CB_TEXT_UP, width > room ? 0.55f * room / width : 0.55f, color, text, 0, 0,
		ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
}

// bottom = where the chat without the box ends. qtrue = the box is open and drawn
qboolean CG_ChatBox_DrawOpen(float bottom)
{
	vec4_t back = { 0.0f, 0.03f, 0.08f, 0.6f };
	vec4_t field = { 0.0f, 0.0f, 0.0f, 0.5f };
	vec4_t frame = { 0.3f, 0.55f, 0.85f, 0.7f };
	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float rows = CB_ROWS * CB_ROW_HEIGHT;
	const float height = CB_PAD + rows + 2 * CB_ROW_HEIGHT + 6;
	const int kept = CG_ChatBox_LinesKept();
	float alpha, top;

	if (!CG_ChatBox_IsOpen())
	{
		return qfalse;
	}

	alpha = (float)(trap->Milliseconds() - box.openTime) / CB_FADE;
	alpha = Com_Clamp(0.0f, 1.0f, alpha);
	back[3] *= alpha;
	field[3] *= alpha;
	frame[3] *= alpha;
	color[3] *= alpha;

	top = bottom - rows - CB_PAD;
	if (top + height > SCREEN_HEIGHT - 4)
	{
		top = SCREEN_HEIGHT - 4 - height;
	}
	if (top < 4)
	{
		top = 4;
	}
	bottom = top + CB_PAD + rows;

	CG_FillRect(CB_X, top, CB_WIDTH, height, back);
	CG_FillRect(CB_X, bottom + 1, CB_WIDTH, CB_ROW_HEIGHT + 3, field);
	CG_DrawRect(CB_X, top, CB_WIDTH, height, 1, frame);

	for (int i = 0; i < CB_ROWS; i++)
	{
		const int back_lines = cbHistoryBack + i; // 0 = the newest

		if (back_lines >= kept)
		{
			break;
		}
		CG_Text_Paint(CB_X + CB_PAD, bottom - (i + 1) * CB_ROW_HEIGHT - CB_TEXT_UP, CB_SCALE, color,
			cbHistory[(cbHistoryCount - 1 - back_lines) % CB_HISTORY], 0, 0, ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL);
	}

	// how far back: a bar at the right edge
	if (kept > CB_ROWS)
	{
		const float size = rows * CB_ROWS / kept < 6 ? 6 : rows * CB_ROWS / kept;
		const float at = (rows - size) * cbHistoryBack / (kept - CB_ROWS);

		CG_FillRect(CB_X + CB_WIDTH - 4, bottom - size - at, 2, size, frame);
	}

	CG_ChatBox_DrawLine(bottom + 2, alpha);

	if (box.noteTime > trap->Milliseconds())
	{
		CG_ChatBox_DrawFoot(bottom + CB_ROW_HEIGHT + 5, va("^3%s", box.note), color);
	}
	else
	{
		color[3] *= 0.6f;
		CG_ChatBox_DrawFoot(bottom + CB_ROW_HEIGHT + 5, "TAB: who hears it   /p name: private   /r: reply", color);
	}
	return qtrue;
}
