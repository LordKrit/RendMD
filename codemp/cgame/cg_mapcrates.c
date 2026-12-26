/*
===========================================================================
The map's big crates of brushes (g_things.c, shared/game/md_brushcrates.h - DH 2026-12-12: "dann lass uns den karten
geometry bauen bitte. das auch bei uns die grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das
es nicht leer ist? und durchsichtig?"; single player's is cg_main.cpp, the same rules).

They are surfaces of the world, as the map compiler left them: no side under them, none against the next crate. One the
server makes a thing is drawn as its entity, with a model made here of the crate - a closed box, its textures on all six
sides, read by the renderer as a file made in memory (FS_VirtualFile) -, and its surfaces of the world are hidden (the
renderer's HideWorldSurface). So are those of the crates that share a surface with it (the map compiler joined their
sides into one) and of those it touches (their side against it has no surface): those are drawn here as such models,
where they stand. CS_MAP_CRATES: "" off; "+" on, then "<crate>:<entity>;" each the server made a thing of - its brush is
taken out of this client's collision too (its predicted movement would run into it). A crate is so:
  WORLD - drawn by the renderer as the world's surfaces (as the map is)
  MODEL - drawn here as its model, where it stands (its brush is still the world's)
  THING - an entity of the game, drawn as one (from when that entity is drawn)
What the string has no more - a map_restart - comes back, all of it; and the brushes when the client game ends.
===========================================================================
*/
#include "cg_local.h"
#include "../../shared/game/md_brushcrates.h"
#include "../../shared/game/md_closedmodel.h"
#include <stdlib.h>
extern void CG_CrateSurfaces(const int crate);
extern void CG_CrateThing(const int crate);

#define CG_CRATE_HIDE_LATEST 500 // ms

cgCrate_t cg_crates[MDC_MOST];
qboolean cg_cratesWorld = qfalse; // the renderer has the world they are of: its surfaces can be hidden

// all as the map has them: drawn as the world's, their brushes back in this client's collision
static void CG_CratesAllBack(void)
{
	const int count = MDC_Count();
	int c = 0;
	for (c = 0; c < count; c++)
	{
		if (cg_crates[c].listed && trap->CM_BrushContents)
		{
			trap->CM_BrushContents(MDC_Crate(c)->brush, -1);
		}
		cg_crates[c].listed = 0;
		cg_crates[c].hideFor = 0;
		if (cg_crates[c].state != CRATE_WORLD)
		{
			cg_crates[c].state = CRATE_WORLD;
			CG_CrateSurfaces(c);
		}
	}
}

// CS_MAP_CRATES changed (or this client came): which the server made things of
void CG_MapCratesUpdate(void)
{
	static byte now[MDC_MOST];
	static int now_ent[MDC_MOST];
	const char* s = CG_ConfigString(CS_MAP_CRATES);
	const int count = MDC_Count();
	int c = 0;
	if (!cg_cratesWorld)
	{
		return;
	}
	memset(now, 0, sizeof now);
	if (*s == '+')
	{
		s++;
	}
	while (*s)
	{
		char* end = NULL;
		const long crate = strtol(s, &end, 10);
		long entnum = -1;
		if (end == s)
		{
			break; // (not a number: the rest is not read)
		}
		s = end;
		if (*s == ':')
		{
			entnum = strtol(s + 1, &end, 10);
			s = end;
		}
		if (crate >= 0 && crate < count)
		{
			now[crate] = 1;
			now_ent[crate] = entnum >= 0 && entnum < MAX_GENTITIES ? (int)entnum : -1;
		}
		while (*s && *s != ';')
		{
			s++;
		}
		if (*s == ';')
		{
			s++;
		}
	}
	for (c = 0; c < count; c++)
	{
		if (cg_crates[c].listed && !now[c])
		{
			CG_CratesAllBack(); // (a map_restart: all of them as the map has them, those still listed again below)
			break;
		}
	}
	for (c = 0; c < count; c++)
	{
		if (!now[c] || cg_crates[c].listed)
		{
			continue;
		}
		cg_crates[c].listed = 1;
		if (trap->CM_BrushContents)
		{
			trap->CM_BrushContents(MDC_Crate(c)->brush, 0);
		}
		if (now_ent[c] >= 0)
		{
			cg_crates[c].hideFor = now_ent[c] + 1; // (CG_DrawCrates makes it a thing when that is drawn)
			cg_crates[c].hideBy = cg.time + CG_CRATE_HIDE_LATEST;
		}
		else
		{
			CG_CrateThing(c);
		}
	}
}

// the client game ends: the brushes this client took out come back (the collision map can outlive it), and the surfaces
void CG_MapCratesRestore(void)
{
	if (cg_cratesWorld)
	{
		CG_CratesAllBack();
	}
	cg_cratesWorld = qfalse;
}
