// cg_weathersound.c -- the weather's sounds (2026-12-30), SP and MP
//
// Rain, wind, snow, sand and lava embers each have a loop in sound/weather/ (wav: the mixer can't loop an mp3), heavy rain
// also has thunder. Only the player's own game makes them, from the weather he sees; nothing goes over the net. A file that
// is not there is left out.
// - MP: every weather command the renderer gets comes here too (cg_main.c CG_WeatherSend).
// - SP: the maps' Weather/<map>.cfg and the menu talk to the renderer directly, so the renderer keeps a list of what
//   falls in the cvar r_weatherNow (rd-common/tr_weathernote.h).
// - Out of doors it is at full volume. Near a door or window it is lower. Under a roof with the sky above it the rain
//   drums on the roof. Deep inside a building it is silent.
// - Maps that have rain or wind in their own background sound (sound/sound.txt) keep that one.
// cg_weatherSounds: the volume, 0 (off) to 1

#include "cgame/cgi_names.h"
#include "game/shr_names.h"
#include "cgame/cg_local.h"
#ifdef SP_GAME
#include "game/g_local.h"
#endif

enum
{
	WS_RAIN_LIGHT,
	WS_RAIN_HEAVY,
	WS_RAIN_ROOF,
	WS_WIND,
	WS_SNOW,
	WS_SAND,
	WS_LAVA,
	WS_NUM_LOOPS
};

#define WS_NUM_THUNDER	6
#define WS_LOOK_MSEC	250			// how often it looks whether the player is out of doors
#define WS_SKY_DIST		16384.0f
#define WS_NEAR_DIST	320.0f		// a door or window this far away lets the weather in

static const char* const wsLoopNames[WS_NUM_LOOPS] = {
	"sound/weather/rain_light.wav",
	"sound/weather/rain_heavy.wav",
	"sound/weather/rain_roof.wav",
	"sound/weather/wind.wav",
	"sound/weather/snow.wav",
	"sound/weather/sand.wav",
	"sound/weather/lava.wav",
};

static struct
{
	// the weather: what falls
	int rain; // 0 none, 1 light, 2 rain, 3 heavy
	qboolean wind, snow, sand, lava;

	// the sounds
#ifdef SP_GAME
	int epoch; // cg_mediaEpoch they were loaded in
#endif
	qboolean loaded[WS_NUM_LOOPS], thunderLoaded;
	sfxHandle_t loop[WS_NUM_LOOPS];
	sfxHandle_t thunder[WS_NUM_THUNDER];
	int numThunder;
	int nextThunder;

	// where the player is
	int nextLook;
	vec3_t lookedAt;
	float open; // how much of the weather is heard here, 1 = out of doors
	float roof; // how much drums on the roof above
	qboolean water;

	float volume[WS_NUM_LOOPS]; // now, on its way to what it should be
	float gust;
} ws;

static qboolean WS_Word(const char* list, const char* word)
{
	const int len = strlen(word);

	for (const char* p = list; *p;)
	{
		const char* end = strchr(p, ' ');
		const int n = end ? (int)(end - p) : (int)strlen(p);

		if (n == len && !Q_stricmpn(p, word, len))
		{
			return qtrue;
		}
		p += n;
		while (*p == ' ')
		{
			p++;
		}
	}
	return qfalse;
}

static void WS_ClearWeather(void)
{
	ws.rain = 0;
	ws.wind = ws.snow = ws.sand = ws.lava = qfalse;
}

/*
=================
CG_WeatherSoundCommand

One weather command, as the renderer gets it. What makes no sound (fog, space dust, zones ...) is ignored.
=================
*/
void CG_WeatherSoundCommand(const char* command)
{
	char word[32] = { 0 };
	int n = 0;

	while (*command == '*' || *command == ' ')
	{
		command++;
	}
	while (*command && *command != ' ' && *command != '\t' && n < (int)sizeof word - 1)
	{
		word[n++] = *command++;
	}

	if (WS_Word("clear die 0", word))
	{
		WS_ClearWeather();
	}
	else if (WS_Word("lightrain", word))
	{
		ws.rain = ws.rain > 1 ? ws.rain : 1;
	}
	else if (WS_Word("rain 2 acidrain 7", word))
	{
		ws.rain = ws.rain > 2 ? ws.rain : 2;
	}
	else if (WS_Word("heavyrain", word))
	{
		ws.rain = 3;
	}
	else if (WS_Word("snow 1", word))
	{
		ws.snow = qtrue;
	}
	else if (WS_Word("sand sandstorm 4", word))
	{
		ws.sand = qtrue;
	}
	else if (WS_Word("lava 3", word))
	{
		ws.lava = qtrue;
	}
	else if (WS_Word("wind gustingwind swirlingwind constantwind windzone 8", word))
	{
		ws.wind = qtrue;
	}
}

static sfxHandle_t WS_Register(const char* name)
{
	fileHandle_t f = 0;
	const int len = cgi_FS_FOpenFile(name, &f, FS_READ);

	if (f)
	{
		cgi_FS_FCloseFile(f);
	}
	return len > 0 ? cgi_S_RegisterSound(name) : 0;
}

static void WS_LoadThunder(void)
{
	ws.thunderLoaded = qtrue;
	ws.numThunder = 0;
	for (int i = 0; i < WS_NUM_THUNDER; i++)
	{
		const sfxHandle_t sfx = WS_Register(va("sound/weather/thunder%i.wav", i + 1));
		if (sfx)
		{
			ws.thunder[ws.numThunder++] = sfx;
		}
	}
}

static qboolean WS_Outside(vec3_t point)
{
#ifdef SP_GAME
	return gi.WE_IsOutside(point) ? qtrue : qfalse;
#else
	return BG_WeatherPointOutside(point, ENTITYNUM_NONE);
#endif
}

// what is above this point: 1 = nothing but air up to the sky, 0 = something else, -1 = the point is in a wall
static int WS_SkyAbove(vec3_t point)
{
	trace_t tr;
	vec3_t up;

	VectorCopy(point, up);
	up[2] += WS_SKY_DIST;
	CG_Trace(&tr, point, NULL, NULL, up, ENTITYNUM_NONE, MASK_SOLID);
	if (tr.startsolid || tr.allsolid)
	{
		return -1;
	}
	return tr.fraction < 1.0f && tr.surfaceFlags & SURF_SKY ? 1 : 0;
}

// is he out of doors, near an opening, or under a roof that stands in the rain?
static void WS_Look(vec3_t eye)
{
	trace_t tr;
	vec3_t end;
	int openings = 0;

	ws.water = CG_PointContents(eye, ENTITYNUM_NONE) & MASK_WATER ? qtrue : qfalse;
	ws.roof = 0.0f;
	if (WS_Outside(eye))
	{
		ws.open = 1.0f;
		return;
	}

	for (int i = 0; i < 8; i++)
	{
		const float yaw = i * (M_PI / 4.0f);

		VectorSet(end, eye[0] + cosf(yaw) * WS_NEAR_DIST, eye[1] + sinf(yaw) * WS_NEAR_DIST, eye[2]);
		CG_Trace(&tr, eye, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
		if (tr.startsolid || tr.allsolid)
		{
			break;
		}
		const float dist = tr.fraction * WS_NEAR_DIST - 8.0f;
		if (dist > 16.0f)
		{
			VectorSet(end, eye[0] + cosf(yaw) * dist, eye[1] + sinf(yaw) * dist, eye[2]);
			if (WS_Outside(end))
			{
				openings++;
			}
		}
	}
	ws.open = openings ? 0.25f + 0.15f * (openings > 3 ? 3 : openings) : 0.0f;

	// the ceiling, and then what is above it
	VectorCopy(eye, end);
	end[2] += 4096.0f;
	CG_Trace(&tr, eye, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID);
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f && !(tr.surfaceFlags & SURF_SKY))
	{
		VectorCopy(tr.endpos, end);
		const float ceiling = end[2];
		for (int thick = 16; thick <= 384; thick += thick < 64 ? 16 : 32)
		{
			end[2] = ceiling + thick;
			const int sky = WS_SkyAbove(end);
			if (sky >= 0)
			{
				ws.roof = sky ? 1.0f - ws.open * 0.5f : 0.0f; // (0: another floor above)
				break;
			}
		}
	}
}

// the map's own background sound has rain (or wind) in it already
static void WS_OwnAmbience(qboolean* rain, qboolean* wind)
{
#ifdef SP_GAME
	const char* set = CG_ConfigString(CS_AMBIENT_SET);
#else
	const char* set = CG_ConfigString(CS_GLOBAL_AMBIENT_SET);
#endif

	*rain = set && WS_Word("rainy yavin_ext_rain", set) ? qtrue : qfalse;
	*wind = set && WS_Word("windy windmix1 bespin_wind rift_cavern hoth_ext secbase_exterior desert1 desert2 desert3", set)
		? qtrue : qfalse;
}

// The mixer gives a loop its volume by its distance only (snd_dma.cpp S_SpatializeOrigin), so it is hung that far above the
// listener: straight up is the same in both ears
static void WS_PlaceAt(const vec3_t eye, const float volume, const qboolean openAL, vec3_t origin)
{
	VectorCopy(eye, origin);
	origin[2] += openAL ? 300.0f / volume : 256.0f + (1.0f - volume) / 0.0008f;
}

static qboolean WS_OpenAL(void)
{
	char value[16] = { 0 };

#ifdef SP_GAME
	gi.Cvar_VariableStringBuffer("s_UseOpenAL", value, sizeof value);
#else
	trap->Cvar_VariableStringBuffer("s_UseOpenAL", value, sizeof value);
#endif
	return atoi(value) ? qtrue : qfalse;
}

static void WS_Thunder(vec3_t eye, const float volume, const float here)
{
	if (ws.rain < 3 || here <= 0.0f)
	{
		return;
	}
	if (!ws.nextThunder || ws.nextThunder > cg.time + 60000)
	{
		ws.nextThunder = cg.time + Q_irand(4000, 15000);
		return;
	}
	if (cg.time < ws.nextThunder)
	{
		return;
	}
	ws.nextThunder = cg.time + Q_irand(12000, 40000);
	if (!ws.thunderLoaded)
	{
		WS_LoadThunder();
	}
	if (ws.numThunder)
	{
		// from somewhere round him, now near, now far
		const float yaw = Q_flrand(0.0f, 2.0f * M_PI);
		const float loud = volume * here * Q_flrand(0.4f, 1.0f);
		const float dist = 256.0f + (1.0f - loud) / 0.0008f;
		vec3_t origin;

		VectorSet(origin, eye[0] + cosf(yaw) * dist * 0.7f, eye[1] + sinf(yaw) * dist * 0.7f, eye[2] + dist * 0.7f);
		cgi_S_StartSound(origin, ENTITYNUM_NONE, CHAN_AUTO, ws.thunder[Q_irand(0, ws.numThunder - 1)]);
	}
}

#ifdef SP_GAME
// the renderer's list of what falls ("rain;gustingwind;")
static void WS_ReadWeather(void)
{
	static char last[256];
	char now[256] = { 0 };

	gi.Cvar_VariableStringBuffer("r_weatherNow", now, sizeof now);
	if (!strcmp(now, last))
	{
		return;
	}
	Q_strncpyz(last, now, sizeof last);
	WS_ClearWeather();
	for (char* p = now; p && *p;)
	{
		char* next = strchr(p, ';');
		if (next)
		{
			*next++ = 0;
		}
		CG_WeatherSoundCommand(p);
		p = next;
	}
}
#endif

/*
=================
CG_WeatherSounds

Every frame, before the listener is placed (cg_view.c).
=================
*/
void CG_WeatherSounds(void)
{
	float target[WS_NUM_LOOPS] = { 0.0f };
	qboolean ownRain, ownWind;
	vec3_t eye, origin;

#ifdef SP_GAME
	if (ws.epoch != cg_mediaEpoch)
	{
		// a new map or a restart: the handles are gone (MP: the cgame is loaded anew then)
		ws.epoch = cg_mediaEpoch;
		memset(ws.loaded, 0, sizeof ws.loaded);
		memset(ws.volume, 0, sizeof ws.volume);
		ws.thunderLoaded = qfalse;
		ws.numThunder = ws.nextThunder = ws.nextLook = 0;
	}
	WS_ReadWeather();
#endif

	float volume = cg_weatherSounds.value;
	volume = volume < 0.0f ? 0.0f : volume > 1.0f ? 1.0f : volume;
	const int msec = cg.frametime < 0 ? 0 : cg.frametime > 200 ? 200 : cg.frametime;

	if (volume <= 0.0f || !ws.rain && !ws.wind && !ws.snow && !ws.sand && !ws.lava)
	{
		qboolean playing = qfalse;
		for (int i = 0; i < WS_NUM_LOOPS; i++)
		{
			playing = ws.volume[i] > 0.0f ? qtrue : playing;
		}
		if (volume <= 0.0f || !playing)
		{
			memset(ws.volume, 0, sizeof ws.volume);
			return;
		}
	}

	VectorCopy(cg.refdef.vieworg, eye);
	const qboolean jumped = DistanceSquared(eye, ws.lookedAt) > 400.0f * 400.0f ? qtrue : qfalse; // a camera cut, a teleport
	if (cg.time >= ws.nextLook || ws.nextLook > cg.time + WS_LOOK_MSEC || jumped)
	{
		ws.nextLook = cg.time + WS_LOOK_MSEC;
		VectorCopy(eye, ws.lookedAt);
		WS_Look(eye);
	}

	// how hard the wind blows
	float gust = 0.5f;
	if (ws.wind)
	{
#ifdef SP_GAME
		gust = gi.WE_GetWindGusting(eye) ? 1.0f : 0.5f;
#else
		vec3_t dir;
		gust = 0.35f + BG_WeatherWindAt(&cgs.weather, cg.time, eye, dir) / 2000.0f;
		gust = gust > 1.0f ? 1.0f : gust;
#endif
	}
	ws.gust += (gust - ws.gust) * (msec < 1000 ? msec * 0.001f : 1.0f);

	WS_OwnAmbience(&ownRain, &ownWind);
	if (ws.rain && !ownRain)
	{
		static const float light[4] = { 0.0f, 0.6f, 0.55f, 0.3f }, heavy[4] = { 0.0f, 0.0f, 0.35f, 0.9f };
		static const float roof[4] = { 0.0f, 0.4f, 0.6f, 0.8f };

		target[WS_RAIN_LIGHT] = light[ws.rain] * ws.open;
		target[WS_RAIN_HEAVY] = heavy[ws.rain] * ws.open;
		target[WS_RAIN_ROOF] = roof[ws.rain] * ws.roof;
	}
	if (!ownWind)
	{
		const float inside = ws.roof * 0.2f; // the wind round the house
		const float here = ws.open > inside ? ws.open : inside;

		target[WS_WIND] = ws.wind ? ws.gust * here * 0.9f : 0.0f;
		target[WS_SNOW] = ws.snow ? here * 0.5f : 0.0f;
		target[WS_SAND] = ws.sand ? here * 0.8f : 0.0f;
	}
	target[WS_LAVA] = ws.lava ? ws.open * 0.6f : 0.0f;

	const qboolean openAL = WS_OpenAL();
	const float step = msec * (jumped ? 0.01f : 0.001f); // from silent to full in a second
	for (int i = 0; i < WS_NUM_LOOPS; i++)
	{
		const float to = target[i] * volume * (ws.water ? 0.2f : 1.0f);

		if (to > 0.0f && !ws.loaded[i])
		{
			ws.loaded[i] = qtrue;
			ws.loop[i] = WS_Register(wsLoopNames[i]);
		}
		if (ws.volume[i] < to)
		{
			ws.volume[i] = ws.volume[i] + step < to ? ws.volume[i] + step : to;
		}
		else
		{
			ws.volume[i] = ws.volume[i] - step > to ? ws.volume[i] - step : to;
		}
		if (ws.volume[i] > 0.02f && ws.loaded[i] && ws.loop[i])
		{
			WS_PlaceAt(eye, ws.volume[i], openAL, origin);
			cgi_S_AddLoopingSound(ENTITYNUM_NONE, origin, vec3_origin, ws.loop[i]);
		}
	}

	if (!ownRain)
	{
		const float drums = ws.roof * 0.5f;
		WS_Thunder(eye, volume, (ws.open > drums ? ws.open : drums) * (ws.water ? 0.3f : 1.0f));
	}
}
