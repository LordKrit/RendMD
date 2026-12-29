// Effects and sounds that the game used to load only when they were needed for the first time (2026-12-26): reading the
// file, its shaders and its pictures in the middle of a fight could stop the picture for a moment, once per game start.
// CG_RegisterFirstUse loads them with the map. One list for SP and MP; included by cg_main.c only.
// Not in here: what only some maps have (weather, turrets, ships, breakable things load with the map's entities).
// The names are written as the game asks for them: the effect lists tell upper and lower case apart.
// A mod does not have every file: those names are skipped without a word.
#pragma once

static const char* const cg_firstUseEffects[] = {
	// guns
	"blaster/muzzle_flash", "blaster/flesh_impact", "blaster/beskar_impact", "bowcaster/bounce_wall", "bowcaster/deflect",
	"concussion/altmuzzle_flash", "impacts/droid_impact1", "noghri_stick/gas_cloud", "repeater/deflectblock",
	"repeater/muzzle_smoke", "weapon/remove",
	// grenades
	"cryoban/explosion", "cryoban/stasis", "cryoban/stuck", "explosives/burnmedium_fire", "flash/faceflash", "smoke/smokegrenade",
	// sabers, kicks and Force powers
	"force/HBlockLightning", "force/crush_snap", "force/grip_neck", "force/heal", "force/heal2", "force/pushblur",
	"melee/kick_impact", "melee/kick_impact_silent", "saber/saber_Lightninghit", "saber/sabersmash",
	// deaths, burning, dead droids
	"env/small_fire", "force/JediDeath", "force/LukeDeath", "force/desannDeath", "force/sithdeath", "force/sithlorddeath",
	"sje_burn/burning", "sparks/spark", "sparks/wreck_sparks",
	// moving
	"boba/jet", "env/impact_dustonly", "env/slide_dust"
};

typedef struct firstUseSound_s
{
	const char* name; // with %d: one file for each number from first to last
	int first, last;
} firstUseSound_t;

static const firstUseSound_t cg_firstUseSounds[] = {
	{ "sound/weapons/saber/saberlock%d.mp3", 1, 9 },
	{ "sound/weapons/saber/saberhit%d.mp3", 1, 15 },
	{ "sound/weapons/saber/saberhitwall%d.wav", 1, 3 },
	{ "sound/weapons/saber/lowswing%d.wav", 1, 7 },
	{ "sound/weapons/saber/saber_strike_grass%d.mp3", 1, 8 },
	{ "sound/weapons/saber/saberspin%d.wav", 1, 3 },
	{ "sound/weapons/saber/saberspin.wav", 0, 0 },
	{ "sound/weapons/saber/saberspinoff.wav", 0, 0 },
	{ "sound/weapons/saber/saberon.wav", 0, 0 },
	{ "sound/weapons/saber/hitwater.wav", 0, 0 },
	{ "sound/weapons/reload.mp3", 0, 0 },
	{ "sound/weapons/reloadfail.mp3", 0, 0 },
	{ "sound/weapons/noammo.wav", 0, 0 },
	{ "sound/weapons/baton/idle.wav", 0, 0 },
	{ "sound/weapons/concussion/idle_lp.wav", 0, 0 },
	{ "sound/weapons/z6/spinny.wav", 0, 0 },
	{ "sound/ambience/spark%d.wav", 1, 6 },
	{ "sound/barrier/barrier_loop.wav", 0, 0 },
	{ "sound/chars/boba/jethover.wav", 0, 0 },
	{ "sound/effects/glassbreak1.wav", 0, 0 },
	{ "sound/player/bodyfall_human%d.wav", 1, 3 }
};

static void CG_RegisterFirstUse(void)
{
	size_t i = 0;

	for (i = 0; i < sizeof cg_firstUseEffects / sizeof cg_firstUseEffects[0]; i++)
	{
		const char* path = va("effects/%s.efx", cg_firstUseEffects[i]);
		fileHandle_t f = 0;
#ifdef SP_GAME
		const int len = cgi_FS_FOpenFile(path, &f, FS_READ);
		if (f)
		{
			cgi_FS_FCloseFile(f);
		}
		if (len > 0)
		{
			theFxScheduler.RegisterEffect(cg_firstUseEffects[i]);
		}
#else
		const int len = trap->FS_Open(path, &f, FS_READ);
		if (f)
		{
			trap->FS_Close(f);
		}
		if (len > 0)
		{
			trap->FX_RegisterEffect(cg_firstUseEffects[i]);
		}
#endif
	}

	for (i = 0; i < sizeof cg_firstUseSounds / sizeof cg_firstUseSounds[0]; i++)
	{
		const firstUseSound_t* s = &cg_firstUseSounds[i];
		int k = 0;

		for (k = s->first; k <= s->last; k++)
		{
			char name[MAX_QPATH] = { 0 };
			Com_sprintf(name, sizeof name, s->name, k); // (a name without %d ignores the number)
#ifdef SP_GAME
			cgi_S_RegisterSound(name);
#else
			trap->S_RegisterSound(name);
#endif
		}
	}
}
