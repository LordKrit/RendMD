/*
===========================================================================
Copyright (C) 2013 - 2015, MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.
===========================================================================
*/

// g_grievous.h -- General Grievous with two arms and with four (g_grievous.c, 2026-12-26)
#pragma once

qboolean G_FourArmsModel(const gentity_t* ent);						// his model on its own skeleton
qboolean G_FourArmsOut(const gentity_t* ent);						// ... with four arms now
void G_FourArmsThink(gentity_t* ent);								// G_RunFrame, everyone, every frame
qboolean G_FourArmsStyleKey(gentity_t* ent);						// the saber style key; qtrue: handled
qboolean G_FourArmsTaunt(gentity_t* ent, int taunt, qboolean play);	// a taunt; qtrue: it is one of his own (play: do it)
void G_FourArmSpinForce(gentity_t* ent);							// his held spin (md_fourarmspin.h): it takes the Force
qboolean G_FourArmSpinHeld(const gentity_t* ent);					// ... and none comes back meanwhile
qboolean G_FourArmSpinGuards(const gentity_t* ent, const vec3_t dir);	// ... and stops what comes along dir
qboolean G_FourArmSpinTurnsBolt(const gentity_t* ent, const gentity_t* missile);
qboolean G_FourArmSpinBlocksSaber(gentity_t* ent, const gentity_t* attacker, const vec3_t point, int mod);

#ifdef SP_GAME
int G_FourArmsHilt(gentity_t* ent, int saberNum);					// the hilt in his rear right / left hand, -1: none
void G_FourArmsReopen(gentity_t* ent);								// a loaded game had his four arms out
void G_FourArmsCmd(const gentity_t* ent, usercmd_t* ucmd);			// ... his move, while his entrance draws the sabers
void G_FourArmsTwoSabers(gentity_t* ent);							// the player: a saber in each hand
#else
#define FOURARMS_HILT_SLOT	3										// ... on the server's model: 3 the right, 4 the left
void G_FourArmsDropHilts(gentity_t* ent);
int G_FourArmsHiltSlot(const gentity_t* ent, int saberNum, int bladeNum);
qboolean G_FourArmsSaberName(int saberNum, const char* first, char* name, int size);
qboolean G_ModelFourArms(const char* model);							// g_client.c: a model string, a client's userinfo
qboolean G_ClientModelFourArms(const gentity_t* ent);
#endif
