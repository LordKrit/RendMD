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

// cl_parse.c  -- parse a message received from the server

#include "server/exe_headers.h"

#include "client/client.h"
#include "client/client_ui.h"

const char* svc_strings[256] = {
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

// cl_parse.c  -- parse a message received from the server

#include "client/client.h"
#include "client/cl_cgameapi.h"
#include "client/cl_voip.h"
#include "qcommon/stringed_ingame.h"

#ifdef USE_INTERNAL_ZLIB
#include "zlib/zlib.h"
#else
#include <zlib.h>
#endif
#include <qcommon/q_color.h>
#include <memory>
#include <vector>

static char hiddenCvarVal[128];

char* svc_strings[256] = {
#endif
	"svc_bad",

	"svc_nop",
	"svc_gamestate",
	"svc_configstring",
	"svc_baseline",
	"svc_serverCommand",
	"svc_download",
#ifdef SP_GAME
	"svc_snapshot"
};

static void SHOWNET(const msg_t* msg, const char* s)
{
#else
	"svc_snapshot",
	"svc_setgame",
	"svc_mapchange",
	"svc_EOF",
	"svc_voip",
};

void SHOWNET(msg_t* msg, char* s)
{
#endif
	if (cl_shownet->integer >= 2)
	{
		Com_Printf("%3i:%s\n", msg->readcount - 1, s);
	}
}

/*
=========================================================================

MESSAGE PARSING

=========================================================================
*/

/*
==================
CL_DeltaEntity

Parses deltas from the given base and adds the resulting entity
to the current frame
==================
*/
#ifdef SP_GAME
static void CL_DeltaEntity(msg_t* msg, clSnapshot_t* frame)
{
	// save the parsed entity state into the big circular buffer so
	// it can be used as the source for a later delta
	entityState_t* state = &cl.parseEntities[cl.parseEntitiesNum & (MAX_PARSE_ENTITIES - 1)];

	MSG_ReadEntity(msg, state);

	if (state->number == (MAX_GENTITIES - 1))
	{
		return; // entity was delta removed
	}
	cl.parseEntitiesNum++;
	frame->numEntities++;
}
#else
void CL_DeltaEntity(msg_t* msg, clSnapshot_t* frame, const int newnum, entityState_t* old,
	const qboolean unchanged)
{
	// save the parsed entity state into the big circular buffer so
	// it can be used as the source for a later delta
	entityState_t* state = &cl.parseEntities[cl.parseEntitiesNum & MAX_PARSE_ENTITIES - 1];

	if (unchanged)
	{
		*state = *old;
	}
	else
	{
		MSG_ReadDeltaEntity(msg, old, state, newnum);
	}

	if (state->number == MAX_GENTITIES - 1)
	{
		return; // entity was delta removed
	}
	cl.parseEntitiesNum++;
	frame->numEntities++;
}
#endif

/*
==================
CL_ParsePacketEntities

==================
*/
#ifdef SP_GAME
static void CL_ParsePacketEntities(msg_t* msg, const clSnapshot_t* oldframe, clSnapshot_t* newframe)
{
#else
void CL_ParsePacketEntities(msg_t * msg, const clSnapshot_t * oldframe, clSnapshot_t * newframe)
{
#endif
	int oldnum = 0;

	newframe->parseEntitiesNum = cl.parseEntitiesNum;
	newframe->numEntities = 0;

	// delta from the entities present in oldframe
	int oldindex = 0;
#ifdef SP_GAME
	const entityState_t* oldstate = nullptr;

	/* ---------------------------------------------------------
	   Establish initial oldnum safely
	   --------------------------------------------------------- */
	if (oldframe == nullptr)
	{
#else
	entityState_t* oldstate = nullptr;
	if (!oldframe)
	{
#endif
		oldnum = 99999;
	}
	else
	{
		if (oldindex >= oldframe->numEntities)
		{
			oldnum = 99999;
		}
		else
		{
#ifdef SP_GAME
			const int ofs = (oldframe->parseEntitiesNum + oldindex) & (MAX_PARSE_ENTITIES - 1);
			oldstate = &cl.parseEntities[ofs];
			oldnum = oldstate->number;
		}
	}

	/* ---------------------------------------------------------
	   Main delta loop
	   --------------------------------------------------------- */
	while (qtrue)
	{
#else
			oldstate = &cl.parseEntities[
				oldframe->parseEntitiesNum + oldindex & MAX_PARSE_ENTITIES - 1];
			oldnum = oldstate->number;
		}
	}

	while (true)
	{
#endif
		// read the entity index number
		const int newnum = MSG_ReadBits(msg, GENTITYNUM_BITS);

		if (newnum == MAX_GENTITIES - 1)
		{
			break;
		}

		if (msg->readcount > msg->cursize)
		{
			Com_Error(ERR_DROP, "CL_ParsePacketEntities: end of message");
		}

		/* -----------------------------------------------------
		   Copy unchanged entities from oldframe
		   ----------------------------------------------------- */
		while (oldnum < newnum)
		{
			// one or more entities from the old packet are unchanged
			if (cl_shownet->integer == 3)
			{
				Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
			}

#ifdef SP_GAME
			CL_DeltaEntity(msg, newframe);

			oldindex++;

			if (oldframe == nullptr || oldindex >= oldframe->numEntities)
			{
				oldnum = 99999;
			}
			else
			{
				const int ofs = (oldframe->parseEntitiesNum + oldindex) & (MAX_PARSE_ENTITIES - 1);
				oldstate = &cl.parseEntities[ofs];
#else
			CL_DeltaEntity(msg, newframe, oldnum, oldstate, qtrue);

			oldindex++;

			if (!oldframe || oldindex >= oldframe->numEntities)
			{
				oldnum = 99999;
			}
			else
			{
				oldstate = &cl.parseEntities[
					oldframe->parseEntitiesNum + oldindex & MAX_PARSE_ENTITIES - 1];
#endif
				oldnum = oldstate->number;
			}
		}

		/* -----------------------------------------------------
		   Delta from previous state
		   ----------------------------------------------------- */
		if (oldnum == newnum)
		{
			// delta from previous state
			if (cl_shownet->integer == 3)
			{
				Com_Printf("%3i:  delta: %i\n", msg->readcount, newnum);
			}

#ifdef SP_GAME
			CL_DeltaEntity(msg, newframe);

			oldindex++;

			if (oldframe == NULL || oldindex >= oldframe->numEntities)
			{
				oldnum = 99999;
			}
			else
			{
				const int ofs = (oldframe->parseEntitiesNum + oldindex) & (MAX_PARSE_ENTITIES - 1);
				oldstate = &cl.parseEntities[ofs];
#else
			CL_DeltaEntity(msg, newframe, newnum, oldstate, qfalse);

			oldindex++;

			if (!oldframe || oldindex >= oldframe->numEntities)
			{
				oldnum = 99999;
			}
			else
			{
				oldstate = &cl.parseEntities[
					oldframe->parseEntitiesNum + oldindex & MAX_PARSE_ENTITIES - 1];
#endif
				oldnum = oldstate->number;
			}

			continue;
		}

		/* -----------------------------------------------------
		   Delta from baseline
		   ----------------------------------------------------- */
		if (oldnum > newnum)
		{
			// delta from baseline
			if (cl_shownet->integer == 3)
			{
				Com_Printf("%3i:  baseline: %i\n", msg->readcount, newnum);
			}

#ifdef SP_GAME
			CL_DeltaEntity(msg, newframe);
#else
			CL_DeltaEntity(msg, newframe, newnum, &cl.entityBaselines[newnum], qfalse);
#endif
		}
	}

	/* ---------------------------------------------------------
	   Copy remaining unchanged entities
	   --------------------------------------------------------- */
	while (oldnum != 99999)
	{
		// one or more entities from the old packet are unchanged
		if (cl_shownet->integer == 3)
		{
			Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
		}

#ifdef SP_GAME
		CL_DeltaEntity(msg, newframe);

		oldindex++;

		if (oldframe == NULL || oldindex >= oldframe->numEntities)
		{
			oldnum = 99999;
		}
		else
		{
			const int ofs = (oldframe->parseEntitiesNum + oldindex) & (MAX_PARSE_ENTITIES - 1);
			oldstate = &cl.parseEntities[ofs];
#else
		CL_DeltaEntity(msg, newframe, oldnum, oldstate, qtrue);

		oldindex++;

		if (oldindex >= oldframe->numEntities)
		{
			oldnum = 99999;
		}
		else
		{
			oldstate = &cl.parseEntities[
				oldframe->parseEntitiesNum + oldindex & MAX_PARSE_ENTITIES - 1];
#endif
			oldnum = oldstate->number;
		}
	}
}

#ifdef SP_GAME
/*
================
CL_ParseSnapshot

If the snapshot is parsed properly, it will be copied to
cl.frame and saved in cl.frames[].  If the snapshot is invalid
for any reason, no changes to the state will be made at all.
================
*/
static void CL_ParseSnapshot(msg_t * msg)
{
#else
/*
================
CL_ParseSnapshot

If the snapshot is parsed properly, it will be copied to
cl.snap and saved in cl.snapshots[].  If the snapshot is invalid
for any reason, no changes to the state will be made at all.
================
*/
void CL_ParseSnapshot(msg_t * msg)
{
#endif
	clSnapshot_t* old = nullptr;
	clSnapshot_t new_snap;

#ifdef SP_GAME
	// get the reliable sequence acknowledge number
	clc.reliableAcknowledge = MSG_ReadLong(msg);

	// read in the new snapshot to a temporary buffer
	// we will only copy to cl.frame if it is valid
	memset(&new_snap, 0, sizeof new_snap);
#else
	// get the reliable sequence acknowledge number
	// NOTE: now sent with all server to client messages
	//clc.reliableAcknowledge = MSG_ReadLong( msg );

	// read in the new snapshot to a temporary buffer
	// we will only copy to cl.snap if it is valid
	Com_Memset(&new_snap, 0, sizeof new_snap);
#endif

	// we will have read any new server commands in this
	// message before we got to svc_snapshot
	new_snap.serverCommandNum = clc.serverCommandSequence;

	new_snap.serverTime = MSG_ReadLong(msg);

	// if we were just unpaused, we can only *now* really let the
	// change come into effect or the client hangs.
	cl_paused->modified = qfalse;

#ifdef SP_GAME
	new_snap.messageNum = MSG_ReadLong(msg);
#else
	new_snap.messageNum = clc.serverMessageSequence;
#endif
	const int delta_num = MSG_ReadByte(msg);
	if (!delta_num)
	{
		new_snap.deltaNum = -1;
	}
	else
	{
		new_snap.deltaNum = new_snap.messageNum - delta_num;
	}
#ifdef SP_GAME
	new_snap.cmdNum = MSG_ReadLong(msg);
#endif
	new_snap.snapFlags = MSG_ReadByte(msg);

	// If the frame is delta compressed from data that we
	// no longer have available, we must suck up the rest of
	// the frame, but not use it, then ask for a non-compressed
	// message
	if (new_snap.deltaNum <= 0)
	{
		new_snap.valid = qtrue; // uncompressed frame
		old = nullptr;
#ifdef SP_GAME
	}
	else
	{
		old = &cl.frames[new_snap.deltaNum & PACKET_MASK];
#else
		clc.demowaiting = qfalse; // we can start recording now
	}
	else
	{
		old = &cl.snapshots[new_snap.deltaNum & PACKET_MASK];
#endif
		if (!old->valid)
		{
			// should never happen
			Com_Printf("Delta from invalid frame (not supposed to happen!).\n");
#ifndef SP_GAME
			while ((new_snap.deltaNum & PACKET_MASK) != (new_snap.messageNum & PACKET_MASK) && !old->valid)
			{
				new_snap.deltaNum++;
				old = &cl.snapshots[new_snap.deltaNum & PACKET_MASK];
			}
			if (old->valid)
			{
				Com_Printf("Found more recent frame to delta from.\n");
			}
		}
		if (!old->valid)
		{
			Com_Printf("Failed to find more recent frame to delta from.\n");
#endif
		}
		else if (old->messageNum != new_snap.deltaNum)
		{
			// The frame that the server did the delta from
			// is too old, so we can't reconstruct it properly.
			Com_Printf("Delta frame too old.\n");
		}
#ifdef SP_GAME
		else if (cl.parseEntitiesNum - old->parseEntitiesNum > MAX_PARSE_ENTITIES)
		{
			Com_Printf("Delta parseEntitiesNum too old.\n");
#else
		else if (cl.parseEntitiesNum - old->parseEntitiesNum > MAX_PARSE_ENTITIES - 128)
		{
			Com_DPrintf("Delta parseEntitiesNum too old.\n");
#endif
		}
		else
		{
			new_snap.valid = qtrue; // valid delta parse
		}
	}

	// read areamask
	const int len = MSG_ReadByte(msg);

#ifndef SP_GAME
	if (static_cast<unsigned>(len) > sizeof new_snap.areamask)
	{
		Com_Error(ERR_DROP, "CL_ParseSnapshot: Invalid size %d for areamask", len);
	}
#endif
	MSG_ReadData(msg, &new_snap.areamask, len);

	// read playerinfo
	SHOWNET(msg, "playerstate");
	if (old)
	{
		MSG_ReadDeltaPlayerstate(msg, &old->ps, &new_snap.ps);
#ifndef SP_GAME
		if (new_snap.ps.m_iVehicleNum)
		{
			//this means we must have written our vehicle's ps too
			MSG_ReadDeltaPlayerstate(msg, &old->vps, &new_snap.vps, qtrue);
		}
#endif
	}
	else
	{
		MSG_ReadDeltaPlayerstate(msg, nullptr, &new_snap.ps);
#ifndef SP_GAME
		if (new_snap.ps.m_iVehicleNum)
		{
			//this means we must have written our vehicle's ps too
			MSG_ReadDeltaPlayerstate(msg, nullptr, &new_snap.vps, qtrue);
		}
#endif
	}

	// read packet entities
	SHOWNET(msg, "packet entities");
	CL_ParsePacketEntities(msg, old, &new_snap);

	// if not valid, dump the entire thing now that it has
	// been properly read
	if (!new_snap.valid)
	{
		return;
	}

#ifdef SP_GAME
	// clear the valid flags of any snapshots between the last
	// received and this one
	int oldMessageNum = cl.frame.messageNum + 1;

	if (cl.frame.messageNum - oldMessageNum >= PACKET_BACKUP)
	{
		oldMessageNum = cl.frame.messageNum - (PACKET_BACKUP - 1);
#else
	// clear the valid flags of any snapshots between the last
	// received and this one, so if there was a dropped packet
	// it won't look like something valid to delta from next
	// time we wrap around in the buffer
	int oldMessageNum = cl.snap.messageNum + 1;

	if (new_snap.messageNum - oldMessageNum >= PACKET_BACKUP)
	{
		oldMessageNum = new_snap.messageNum - (PACKET_BACKUP - 1);
#endif
	}
	for (; oldMessageNum < new_snap.messageNum; oldMessageNum++)
	{
#ifdef SP_GAME
		cl.frames[oldMessageNum & PACKET_MASK].valid = qfalse;
	}

	// copy to the current good spot
	cl.frame = new_snap;
#else
		cl.snapshots[oldMessageNum & PACKET_MASK].valid = qfalse;
	}

	// copy to the current good spot
	cl.snap = new_snap;
	cl.snap.ping = 999;
#endif

	// calculate ping time
	for (int i = 0; i < PACKET_BACKUP; i++)
	{
		const int packetNum = (clc.netchan.outgoingSequence - 1 - i) & PACKET_MASK;
#ifdef SP_GAME
		if (cl.frame.cmdNum == cl.packetCmdNumber[packetNum])
		{
			cl.frame.ping = cls.realtime - cl.packetTime[packetNum];
			break;
		}
	}
	// save the frame off in the backup array for later delta comparisons
	cl.frames[cl.frame.messageNum & PACKET_MASK] = cl.frame;

	if (cl_shownet->integer == 3)
	{
		Com_Printf("   frame:%i  delta:%i\n", cl.frame.messageNum,
			cl.frame.deltaNum);
#else
		if (cl.snap.ps.commandTime >= cl.outPackets[packetNum].p_serverTime)
		{
			cl.snap.ping = cls.realtime - cl.outPackets[packetNum].p_realtime;
			break;
		}
	}
	// save the frame off in the backup array for later delta comparisons
	cl.snapshots[cl.snap.messageNum & PACKET_MASK] = cl.snap;

	if (cl_shownet->integer == 3)
	{
		Com_Printf("   snapshot:%i  delta:%i  ping:%i\n", cl.snap.messageNum,
			cl.snap.deltaNum, cl.snap.ping);
#endif
	}

	// actions for valid frames
	cl.newSnapshots = qtrue;
}

#ifndef SP_GAME
/*
================
CL_ParseSetGame

rww - Update fs_game, this message is so we can use the ext_data
*_overrides.txt files for mods.
================
*/
void MSG_CheckNETFPSFOverrides(qboolean psfOverrides);
void FS_UpdateGamedir(void);

static void CL_ParseSetGame(msg_t * msg)
{
	char newGameDir[MAX_QPATH]{};
	int i = 0;

	while (i < MAX_QPATH)
	{
		const char next = MSG_ReadByte(msg);

		if (next)
		{
			//if next is 0 then we have finished reading to the end of the message
			newGameDir[i] = next;
		}
		else
		{
			break;
		}
		i++;
	}
	newGameDir[i] = 0;

	if (FS_CheckDirTraversal(newGameDir))
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: Server sent invalid fs_game value %s\n", newGameDir);
		return;
	}

	if (!FS_FilenameCompare(newGameDir, BASEGAME))
		Cvar_Set("fs_game", "");
	else
		Cvar_Set("fs_game", newGameDir);

	if (!(Cvar_Flags("fs_game") & CVAR_MODIFIED))
		return;

	//Update the search path for the mod dir
	FS_UpdateGamedir();

	//Now update the overrides manually
	MSG_CheckNETFPSFOverrides(qfalse);
	MSG_CheckNETFPSFOverrides(qtrue);
}

//=====================================================================

int cl_connectedToPureServer;
#endif

//=====================================================================

int cl_connectedToCheatServer;

/*
==================
CL_SystemInfoChanged

The systeminfo configstring has been changed, so parse
new information out of it.  This will happen at every
gamestate, and possibly during gameplay.
==================
*/
void CL_SystemInfoChanged()
{
	const char* systemInfo = cl.gameState.stringData + cl.gameState.stringOffsets[CS_SYSTEMINFO];
	// NOTE TTimo:
	// when the serverId changes, any further messages we send to the server will use this new serverId
	// https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=475
	// in some cases, outdated cp commands might get sent with this new serverId
	cl.serverId = atoi(Info_ValueForKey(systemInfo, "sv_serverid"));

#ifdef SP_GAME
	const char* s = Info_ValueForKey(systemInfo, "helpUsObi");
#else
	// (DH 2026-12-07) does the server pass voice on (and which targets does it allow)
	CL_VoipSystemInfo(systemInfo);

	// don't set any vars when playing a demo
	if (clc.demoplaying)
	{
		return;
	}

	const char* s = Info_ValueForKey(systemInfo, "sv_cheats");
#endif
	cl_connectedToCheatServer = atoi(s);
	if (!cl_connectedToCheatServer)
	{
#ifdef SP_GAME
		Cvar_SetCheatState();
#else
		// (2026-12-24, dennis) slow motion runs in a SOLO mission, as in SP, and in no other game. The timescale is system info
		// in MP, so without cheats this reset would end it at once. A map load still resets it (cl_cgame.cpp).
		Cvar_SetCheatState(cls.state == CA_ACTIVE && SV_SoloMission() ? com_timescale : nullptr);
#endif
	}

#ifdef SP_GAME
	// scan through all the variables in the systeminfo and locally set cvars to match
	s = systemInfo;
	while (s)
	{
		char value[MAX_INFO_VALUE];
		char key[MAX_INFO_KEY];
#else
	// check pure server string
	s = Info_ValueForKey(systemInfo, "sv_paks");
	const char* t = Info_ValueForKey(systemInfo, "sv_pakNames");
	FS_PureServerSetLoadedPaks(s, t);

	s = Info_ValueForKey(systemInfo, "sv_referencedPaks");
	t = Info_ValueForKey(systemInfo, "sv_referencedPakNames");
	FS_PureServerSetReferencedPaks(s, t);

	qboolean gameSet = qfalse;
	// scan through all the variables in the systeminfo and locally set cvars to match
	s = systemInfo;
	// heap, not stack (C6262; 16 KB): reached from a cgame syscall (configstring change)
	std::vector<char> valueBuf(BIG_INFO_VALUE);
	std::vector<char> keyBuf(BIG_INFO_KEY);
	char* value = valueBuf.data();
	char* key = keyBuf.data();
	while (s)
	{
#endif
		Info_NextPair(&s, key, value);
		if (!key[0])
		{
			break;
		}

#ifdef SP_GAME
		Cvar_Set(key, value);
	}
#else
		// ehw!
		if (!Q_stricmp(key, "fs_game"))
		{
			if (FS_CheckDirTraversal(value))
			{
				Com_Printf(S_COLOR_YELLOW "WARNING: Server sent invalid fs_game value %s\n", value);
				continue;
			}

			if (!FS_FilenameCompare(value, BASEGAME))
			{
				Q_strncpyz(value, "", BIG_INFO_VALUE);
			}

			gameSet = qtrue;
		}
		// (2026-12-16) this game runs the server itself: the timescale is the server's own already. A late copy of the
		// system info (the server's slow motion changes it every few frames: g_combat.c G_RunMatrixEffect) would set an
		// old value back - and the server would send that on again
		// (these two belong to the server that runs in this program. Its client can still be reading an older list: with the
		// sv_serverid of before a map_restart put back, the server took all it sent for old and the player's keys were dead)
		if (com_sv_running && com_sv_running->integer
			&& (!Q_stricmp(key, "timescale") || !Q_stricmp(key, "sv_serverid")))
		{
			continue;
		}
		Cvar_Server_Set(key, value);
	}
	// (2026-12-11) a server without sv_outcast (an older program): its maps are taken for Jedi Academy's (FS_OutcastData)
	if (!Info_ValueForKey(systemInfo, "sv_outcast")[0])
	{
		Cvar_Server_Set("sv_outcast", "0");
	}
	// if game folder should not be set and it is set at the client side
	if (!gameSet && *Cvar_VariableString("fs_game"))
	{
		Cvar_Set("fs_game", "");
	}
	cl_connectedToPureServer = Cvar_VariableValue("sv_pure");
#endif
}

#ifdef SP_GAME
void UI_UpdateConnectionString(const char* string);

/*
==================
CL_ParseGamestate
==================
*/
static void CL_ParseGamestate(msg_t * msg)
{
	Con_Close();

	UI_UpdateConnectionString("");
#else
/*
==================
CL_ParseGamestate
==================
*/
void CL_ParseGamestate(msg_t * msg)
{
	entityState_t nullstate;

	Con_Close();

	clc.connectPacketCount = 0;
#endif

	// wipe local client state
	CL_ClearState();

	// a gamestate always marks a server command sequence
	clc.serverCommandSequence = MSG_ReadLong(msg);

	// parse all the configstrings and baselines
	cl.gameState.dataCount = 1; // leave a 0 at the beginning for uninitialized configstrings
	while (true)
	{
		const int cmd = MSG_ReadByte(msg);

#ifdef SP_GAME
		if (cmd <= 0)
		{
#else
		if (cmd == svc_EOF)
		{
#endif
			break;
		}

		if (cmd == svc_configstring)
		{
#ifndef SP_GAME
			const int start = msg->readcount;
#endif
			const int i = MSG_ReadShort(msg);
			if (i < 0 || i >= MAX_CONFIGSTRINGS)
			{
				Com_Error(ERR_DROP, "configstring > MAX_CONFIGSTRINGS");
			}
#ifdef SP_GAME
			char* s = MSG_ReadString(msg);
#else
			char* s = MSG_ReadBigString(msg);

			if (cl_shownet->integer >= 2)
			{
				Com_Printf("%3i: %d: %s\n", start, i, s);
			}
#endif
			const int len = strlen(s);

			if (len + 1 + cl.gameState.dataCount > MAX_GAMESTATE_CHARS)
			{
				Com_Error(ERR_DROP, "MAX_GAMESTATE_CHARS exceeded");
			}

			// append it to the gameState string buffer
			cl.gameState.stringOffsets[i] = cl.gameState.dataCount;
#ifdef SP_GAME
			memcpy(cl.gameState.stringData + cl.gameState.dataCount, s, static_cast<size_t>(len) + 1);
			cl.gameState.dataCount += len + 1;
			if (cl_shownet->integer == 3)
			{
				Com_Printf("%3i:  CS# %d %s (%d)\n", msg->readcount, i, s, len);
			}
		}
		else if (cmd == svc_baseline)
		{
			assert(0);
#else
			Com_Memcpy(cl.gameState.stringData + cl.gameState.dataCount, s, static_cast<size_t>(len) + 1);
			cl.gameState.dataCount += len + 1;
		}
		else if (cmd == svc_baseline)
		{
			const int newnum = MSG_ReadBits(msg, GENTITYNUM_BITS);
			if (newnum < 0 || newnum >= MAX_GENTITIES)
			{
				Com_Error(ERR_DROP, "Baseline number out of range: %i", newnum);
			}
			Com_Memset(&nullstate, 0, sizeof nullstate);
			entityState_t* es = &cl.entityBaselines[newnum];
			MSG_ReadDeltaEntity(msg, &nullstate, es, newnum);
#endif
		}
		else
		{
			Com_Error(ERR_DROP, "CL_ParseGamestate: bad command byte");
		}
	}

#ifdef SP_GAME
	// parse serverId and other cvars
	CL_SystemInfoChanged();

	// reinitialize the filesystem if the game directory has changed
	// let the client game init and load data
	cls.state = CA_LOADING;

	CL_StartHunkUsers();
#else
	clc.clientNum = MSG_ReadLong(msg);
	// read the checksum feed
	clc.checksumFeed = MSG_ReadLong(msg);

	// Throw away the info for the old RMG system.
	MSG_ReadShort(msg);

	// parse serverId and other cvars
	CL_SystemInfoChanged();

	// reinitialize the filesystem if the game directory has changed
	if (FS_ConditionalRestart(clc.checksumFeed))
	{
		// don't set to true because we yet have to start downloading
		// enabling this can cause double loading of a map when connecting to
		// a server which has a different game directory set
		//clc.downloadRestart = qtrue;
	}

	// This used to call CL_StartHunkUsers, but now we enter the download state before loading the
	// cgame
	CL_InitDownloads();
#endif

	// make sure the game starts
	Cvar_Set("cl_paused", "0");
}

#ifdef SP_GAME
//=====================================================================

void CL_FreeServerCommands()
{
	for (int i = 0; i < MAX_RELIABLE_COMMANDS; i++)
	{
		if (clc.serverCommands[i])
		{
			Z_Free(clc.serverCommands[i]);
			clc.serverCommands[i] = nullptr;
		}
	}
}
#else
//=====================================================================

/*
=====================
CL_ParseDownload

A download message has been received from the server
=====================
*/
void CL_ParseDownload(msg_t * msg)
{
	// heap, not stack (C6262). Not zeroed, as on the stack.
	const std::unique_ptr<unsigned char[]> dataBuf(new unsigned char[MAX_MSGLEN]);
	unsigned char* data = dataBuf.get();

	if (!*clc.downloadTempName)
	{
		Com_Printf("Server sending download, but no download was requested\n");
		CL_AddReliableCommand("stopdl", qfalse);
		return;
	}

	// read the data
	const uint16_t block = MSG_ReadShort(msg);

	if (!block && !clc.downloadBlock)
	{
		// block zero is special, contains file size
		clc.downloadSize = MSG_ReadLong(msg);

		Cvar_SetValue("cl_downloadSize", clc.downloadSize);

		if (clc.downloadSize < 0)
		{
			Com_Error(ERR_DROP, "%s", MSG_ReadString(msg));
		}
	}

	const int size = /*(unsigned short)*/MSG_ReadShort(msg);
	if (size < 0 || size > MAX_MSGLEN)
	{
		Com_Error(ERR_DROP, "CL_ParseDownload: Invalid size %d for download chunk", size);
	}

	MSG_ReadData(msg, data, size);

	if ((clc.downloadBlock & 0xFFFF) != block)
	{
		Com_DPrintf("CL_ParseDownload: Expected block %d, got %d\n", clc.downloadBlock & 0xFFFF, block);
		return;
	}

	// open the file if not opened yet
	if (!clc.download)
	{
		clc.download = FS_SV_FOpenFileWrite(clc.downloadTempName);

		if (!clc.download)
		{
			Com_Printf("Could not create %s\n", clc.downloadTempName);
			CL_AddReliableCommand("stopdl", qfalse);
			CL_NextDownload();
			return;
		}
	}

	if (size)
		FS_Write(data, size, clc.download);

	CL_AddReliableCommand(va("nextdl %d", clc.downloadBlock), qfalse);
	clc.downloadBlock++;

	clc.downloadCount += size;

	// So UI gets access to it
	Cvar_SetValue("cl_downloadCount", clc.downloadCount);

	if (!size)
	{
		// A zero length block means EOF
		if (clc.download)
		{
			FS_FCloseFile(clc.download);
			clc.download = 0;

			// rename the file
			FS_SV_Rename(clc.downloadTempName, clc.downloadName, qfalse);
		}

		// send intentions now
		// We need this because without it, we would hold the last nextdl and then start
		// loading right away.  If we take a while to load, the server is happily trying
		// to send us that last block over and over.
		// Write it twice to help make sure we acknowledge the download
		CL_WritePacket();
		CL_WritePacket();

		// get another file if needed
		CL_NextDownload();
	}
}

int CL_GetValueForHidden(const char* s)
{
	//string arg here just in case I want to add more sometime and make a lookup table
	return atoi(hiddenCvarVal);
}
#endif

/*
=====================
CL_ParseCommandString

Command strings are just saved off until cgame asks for them
when it transitions a snapshot
=====================
*/
#ifdef SP_GAME
static void CL_ParseCommandString(msg_t * msg)
{
#else
void CL_ParseCommandString(msg_t * msg)
{
#endif
	const int seq = MSG_ReadLong(msg);
	const char* s = MSG_ReadString(msg);

	// see if we have already executed stored it off
	if (clc.serverCommandSequence >= seq)
	{
		return;
	}
	clc.serverCommandSequence = seq;

	const int index = seq & (MAX_RELIABLE_COMMANDS - 1);
#ifdef SP_GAME
	if (clc.serverCommands[index])
	{
		Z_Free(clc.serverCommands[index]);
	}
	clc.serverCommands[index] = CopyString(s);
#else
	Q_strncpyz(clc.serverCommands[index], s, sizeof clc.serverCommands[index]);
#endif
}

/*
=====================
CL_ParseServerMessage
=====================
*/
void CL_ParseServerMessage(msg_t * msg)
{
	if (cl_shownet->integer == 1)
	{
		Com_Printf("%i ", msg->cursize);
	}
	else if (cl_shownet->integer >= 2)
	{
		Com_Printf("------------------\n");
	}

#ifndef SP_GAME
	MSG_Bitstream(msg);

	// get the reliable sequence acknowledge number
	clc.reliableAcknowledge = MSG_ReadLong(msg);
	//
	if (clc.reliableAcknowledge < clc.reliableSequence - MAX_RELIABLE_COMMANDS)
	{
		clc.reliableAcknowledge = clc.reliableSequence;
	}
#endif

	//
	// parse the message
	//
	while (true)
	{
		if (msg->readcount > msg->cursize)
		{
			Com_Error(ERR_DROP, "CL_ParseServerMessage: read past end of server message");
		}

		const int cmd = MSG_ReadByte(msg);

#ifdef SP_GAME
		if (cmd == -1)
		{
#else
		if (cmd == svc_EOF)
		{
#endif
			SHOWNET(msg, "END OF MESSAGE");
			break;
		}

		if (cl_shownet->integer >= 2)
		{
			if (!svc_strings[cmd])
			{
				Com_Printf("%3i:BAD CMD %i\n", msg->readcount - 1, cmd);
			}
			else
			{
				SHOWNET(msg, svc_strings[cmd]);
			}
		}

		// other commands
		switch (cmd)
		{
		default:
			Com_Error(ERR_DROP, "CL_ParseServerMessage: Illegible server message\n");
		case svc_nop:
			break;
		case svc_serverCommand:
			CL_ParseCommandString(msg);
			break;
		case svc_gamestate:
			CL_ParseGamestate(msg);
			break;
		case svc_snapshot:
			CL_ParseSnapshot(msg);
#ifndef SP_GAME
			break;
		case svc_setgame:
			CL_ParseSetGame(msg);
			break;
		case svc_download:
			CL_ParseDownload(msg);
			break;
		case svc_mapchange:
			if (cls.cgameStarted)
				CGVM_MapChange();
			break;
		case svc_voip:
			CL_VoipParse(msg);
#endif
			break;
		}
	}
}