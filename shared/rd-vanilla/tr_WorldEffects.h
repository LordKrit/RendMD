#pragma once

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

////////////////////////////////////////////////////////////////////////////////////////
// RAVEN SOFTWARE - STAR WARS: JK II
//  (c) 2002 Activision
//
// World Effects
//
////////////////////////////////////////////////////////////////////////////////////////

#include "qcommon/q_shared.h"		// For Vec3_t

////////////////////////////////////////////////////////////////////////////////////////
// Supported Commands
////////////////////////////////////////////////////////////////////////////////////////
void R_AddWeatherZone(vec3_t mins, vec3_t maxs);
#endif
/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, MovieDuels contributors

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

void R_InitWorldEffects();
void R_ShutdownWorldEffects();
void RB_RenderWorldEffects(void);

void RE_WorldEffectCommand(const char* command);
void R_WorldEffect_f(void);
void R_SetWeatherEffect_f(void);
void R_WeatherEffect_f(void);

////////////////////////////////////////////////////////////////////////////////////////
// Exported Functionality
////////////////////////////////////////////////////////////////////////////////////////
bool R_GetWindVector(vec3_t windVector, vec3_t atpoint);	// atpoint: + the local wind zones it is in (nullptr: global)
bool R_GetWindSpeed(float& windSpeed, vec3_t atpoint);
#ifndef SP_GAME
bool R_GetWindVectorAt(vec3_t windVector, vec3_t atpoint);
#endif
bool R_GetWindGusting(vec3_t atpoint);
bool R_IsOutside(vec3_t pos);
bool R_IsInsideMarked(vec3_t pos);
bool R_WeatherSkyAbove(const vec3_t pos);	// tr_ghoul2.cpp: open sky straight above (R_IsOutside on a map without weather brushes)
float R_IsOutsideCausingPain(vec3_t pos);
#ifdef SP_GAME
float R_GetChanceOfSaberFizz();
bool R_IsShaking(vec3_t pos);
bool R_SetTempGlobalFogColor(vec3_t color);
#endif

bool R_IsRaining();
bool R_IsPuffing();
#ifndef SP_GAME
void RE_AddWeatherZone(vec3_t mins, vec3_t maxs);
#endif
