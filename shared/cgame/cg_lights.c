#ifdef SP_GAME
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

#include "cgame/cg_headers.h"

using clightstyle_t = struct clightstyle_s
{
#else
/*
===========================================================================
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

#include "cgame/cg_local.h"

typedef struct clightstyle_s
{
#endif
	int length;
	color4ub_t value;
	color4ub_t map[MAX_QPATH];
#ifdef SP_GAME
};
#else
} clightstyle_t;
#endif

static clightstyle_t cl_lightstyle[MAX_LIGHT_STYLES];
static int lastofs;

/*
================
FX_ClearLightStyles
================
*/
void CG_ClearLightStyles(void)
{
	memset(cl_lightstyle, 0, sizeof cl_lightstyle);
	lastofs = -1;

	for (int i = 0; i < MAX_LIGHT_STYLES * 3; i++)
#ifdef SP_GAME
	{
		CG_SetLightstyle(i);
	}
#else
		CG_SetLightstyle(i);
#endif
}

/*
================
FX_RunLightStyles
================
*/
void CG_RunLightStyles(void)
{
	int i = 0;
	clightstyle_t* ls = NULL;

	const int ofs = cg.time / 50;
	lastofs = ofs;

	for (i = 0, ls = cl_lightstyle; i < MAX_LIGHT_STYLES; i++, ls++)
	{
#ifdef SP_GAME
		if (!ls->length)
		{
			ls->value[0] = ls->value[1] = ls->value[2] = ls->value[3] = 255;
#else
		const byteAlias_t* ba = (byteAlias_t*)&ls->value;

		ls->value[3] = 255;
		if (!ls->length)
		{
			ls->value[0] = ls->value[1] = ls->value[2] = 255;
#endif
		}
		else if (ls->length == 1)
		{
			ls->value[0] = ls->map[0][0];
			ls->value[1] = ls->map[0][1];
			ls->value[2] = ls->map[0][2];
#ifdef SP_GAME
			ls->value[3] = 255; //ls->map[0][3];
#endif
		}
		else
		{
			ls->value[0] = ls->map[ofs % ls->length][0];
			ls->value[1] = ls->map[ofs % ls->length][1];
			ls->value[2] = ls->map[ofs % ls->length][2];
#ifdef SP_GAME
			ls->value[3] = 255; //ls->map[ofs%ls->length][3];
		}
		const byteAlias_t* ba = reinterpret_cast<byteAlias_t*>(&ls->value);
		trap_R_SetLightStyle(i, ba->i);
#else
		}

		trap->R_SetLightStyle(i, ba->i);
#endif
	}
}

void CG_SetLightstyle(const int i)
{
	const char* s = CG_ConfigString(i + CS_LIGHT_STYLES);
	const int j = strlen(s);
	if (j >= MAX_QPATH)
	{
		Com_Error(ERR_DROP, "svc_lightstyle length=%i", j);
	}

	cl_lightstyle[(i / 3)].length = j;
	for (int k = 0; k < j; k++)
	{
		cl_lightstyle[(i / 3)].map[k][(i % 3)] = (float)(s[k] - 'a') / (float)('z' - 'a') * 255.0;
	}
}
