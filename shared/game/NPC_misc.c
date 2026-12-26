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

#include "game/shr_names.h"

//
// NPC_misc.cpp
//

#include "game/b_local.h"
#include "qcommon/q_shared.h"

/*
Debug_Printf
*/
#ifdef SP_GAME
void Debug_Printf(const cvar_t* cv, const int debug_level, char* fmt, ...)
{
#else
void Debug_Printf(const vmCvar_t* cv, const int debug_level, char* fmt, ...)
{
#endif
	char* color = NULL;
	va_list argptr = SHR_ZERO;
	char msg[1024] = { 0 };

	if (cv->value < debug_level)
		return;

	if (debug_level == DEBUG_LEVEL_DETAIL)
		color = S_COLOR_WHITE;
	else if (debug_level == DEBUG_LEVEL_INFO)
		color = S_COLOR_GREEN;
	else if (debug_level == DEBUG_LEVEL_WARNING)
		color = S_COLOR_YELLOW;
#ifdef SP_GAME
	else if (debug_level == DEBUG_LEVEL_ERROR)
		color = S_COLOR_RED;
#endif
	else // if (debugLevel == DEBUG_LEVEL_ERROR)
		color = S_COLOR_RED;

	va_start(argptr, fmt);
	Q_vsnprintf(msg, sizeof msg, fmt, argptr);
	va_end(argptr);

	SHR_Printf("%s%5i:%s", color, level.time, msg);
}
