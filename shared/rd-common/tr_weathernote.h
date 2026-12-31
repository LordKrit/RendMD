// tr_weathernote.h -- SP: what falls now, for the cgame's weather sounds (cg_weathersound.c), 2026-12-30
//
// In SP a map's Weather/<map>.cfg, the menu and the map's own weather all end up in the renderer's RE_WorldEffectCommand,
// and only there. Both renderers note the commands in the cvar r_weatherNow ("rain;gustingwind;"), the presets by name.
// Included by rd-vanilla/tr_WorldEffects.cpp and rd-rend2/tr_weather.cpp, after their g_Weather.
#pragma once

static char weatherNote[256];

static void WE_NoteClear()
{
	weatherNote[0] = 0;
	ri.Cvar_Set("r_weatherNow", "");
}

static void WE_NoteCommand(const char* command)
{
	static const char* const presets[] = { "clear", "snow", "rain", "lava", "sand", "fog", "fog", "acidrain", "wind", "spacedust" };
	char word[32] = {};
	int n = 0;

	while (*command == ' ')
	{
		command++;
	}
	while (*command && *command != ' ' && *command != '\t' && *command != '\n' && n < static_cast<int>(sizeof word) - 1)
	{
		word[n++] = *command++;
	}
	if (!word[0] || (word[0] >= '0' && word[0] <= '9') || word[0] == '-')
	{
		// a preset: the number, or the menu's r_weather without one (below 0: "Off", the menu has cleared it already)
		if (word[0] == '-' || g_Weather->integer < 0)
		{
			return;
		}
		n = word[0] ? atoi(word) : g_Weather->integer;
		if (n >= static_cast<int>(sizeof presets / sizeof presets[0]))
		{
			return;
		}
		Q_strncpyz(word, presets[n], sizeof word);
	}
	if (!Q_stricmp(word, "clear") || !Q_stricmp(word, "die"))
	{
		WE_NoteClear();
		return;
	}
	Q_strcat(word, sizeof word, ";");
	if (!strstr(weatherNote, word) && strlen(weatherNote) + strlen(word) < sizeof weatherNote)
	{
		Q_strcat(weatherNote, sizeof weatherNote, word);
		ri.Cvar_Set("r_weatherNow", weatherNote);
	}
}
