// Music and air of a place: rendmd/<map>/sound.cfg
//
// Several layers of sound (a band in a cantina, the street, the wind) that come and go with where the listener is.
// They are long MP3 files, decoded a little at a time, any number at once, played one after the other for ever.
// Ships and vehicles of rendmd/<map>/rides.cfg bring their own engines (rmd_rides.h): heard from their side, with Doppler.
// The sum goes where the background music goes, so volume sliders, video recording and OpenAL work as before.
//
//   layer <name> <music|air> <seconds from one file into the next>     music: the music slider, air: the effects slider
//     file <path.mp3> <gain>                     one or more, played in turn, then again
//     all  <level>                               everywhere
//     near x y z r0 r1 <level outdoors>          full inside r0, gone at r1; walls take the rest
//     zone x y r0 r1 <level>                     a town: height does not matter
//     roof <f>                                   what is left of it under a roof
//     time <day> <sunset> <night>                level at each rmd_time
//     duck <f> <layer>                           goes down to f while that layer sounds
#include "../server/exe_headers.h"
#include "client.h"
#include "snd_local.h"
#include <vector>
#include <string>
#include <cmath>
#include "rmd_rides.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_STDIO
#include "minimp3.h"

extern vec3_t listener_origin;
extern vec3_t listener_axis[3];
extern int s_rawend, s_soundtime;
extern cvar_t* s_volume;
float S_World_MusicVolume();	// snd_dma.cpp

namespace
{
	struct file_t { std::vector<byte> data; float gain = 1.0f; int hz = 44100; long long frames = 0; };
	struct spot_t { int kind; float p[3], r0, r1, level; };	// 0 all, 1 near, 2 zone
	struct voice_t
	{
		int file = -1; size_t at = 0; long long played = 0; mp3dec_t dec{};
		short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]{}; int have = 0, channels = 2; double pos = 0.0; float last[2]{};
	};
	struct layer_t
	{
		std::string name; bool music = false; float fade = 1.0f, roof = 1.0f, time[3] = { 1, 1, 1 }; std::vector<file_t> files; std::vector<spot_t> spots;
		std::vector<std::pair<float, std::string>> duck;
		voice_t v[2]; int now = 0; float cross = 1.0f; float level = 0.0f, want = 0.0f, dull = 0.0f, dullWant = 0.0f, low[2]{};
		int ride = -1, noise = 0; float pan = 0.0f, panWant = 0.0f, pitch = 1.0f, pitchWant = 1.0f;
	};
	std::vector<layer_t> s_layers;
	std::vector<ride_t> s_rides;
	std::string s_map;
	float s_roof = 0.0f; int s_lookTime = 0;

	void Start(layer_t& l, voice_t& v, const int file) { v = voice_t(); v.file = file; mp3dec_init(&v.dec); }

	// the next picture frame of samples; false at the end of the file
	bool More(const layer_t& l, voice_t& v)
	{
		const file_t& f = l.files[v.file];
		while (v.at < f.data.size())
		{
			mp3dec_frame_info_t info{};
			const int n = mp3dec_decode_frame(&v.dec, f.data.data() + v.at, static_cast<int>(f.data.size() - v.at), v.pcm, &info);
			if (info.frame_bytes <= 0) break;
			v.at += info.frame_bytes;
			if (n > 0) { v.have = n; v.channels = info.channels; v.played += n; return true; }
		}
		v.have = 0;
		return false;
	}
	// one stereo sample at the rate of the mixer
	inline bool Take(const layer_t& l, voice_t& v, const double step, float& a, float& b)
	{
		while (v.pos >= v.have)
		{
			if (v.have > 0) { const short* e = v.pcm + (v.have - 1) * v.channels; v.last[0] = e[0]; v.last[1] = e[v.channels - 1]; v.pos -= v.have; }
			if (!More(l, v)) return false;
		}
		const int i = static_cast<int>(v.pos); const float t = static_cast<float>(v.pos - i);
		const short* q = v.pcm + i * v.channels;
		const float p0 = i ? q[-v.channels] : v.last[0], p1 = i ? q[-1] : v.last[1];
		a = p0 + (q[0] - p0) * t; b = p1 + (q[v.channels - 1] - p1) * t;
		v.pos += step;
		return true;
	}

	bool LoadFile(file_t& f, const char* path)
	{
		void* buf = nullptr; const int n = FS_ReadFile(path, &buf);
		if (n <= 0 || !buf) { Com_Printf(S_COLOR_YELLOW "Sound of the map: %s is missing\n", path); return false; }
		f.data.assign(static_cast<byte*>(buf), static_cast<byte*>(buf) + n); FS_FreeFile(buf);
		mp3dec_t d; mp3dec_init(&d);
		for (size_t at = 0; at < f.data.size();)
		{
			mp3dec_frame_info_t i{}; const int k = mp3dec_decode_frame(&d, f.data.data() + at, static_cast<int>(f.data.size() - at), nullptr, &i);
			if (i.frame_bytes <= 0) break;
			at += i.frame_bytes; if (k > 0) { f.frames += k; f.hz = i.hz; }
		}
		return f.frames > 0;
	}

	void Load(const char* map)
	{
		s_layers.clear(); s_rides.clear(); s_map = map;
		void* buf = nullptr;
		if (FS_ReadFile(va("rendmd/%s/rides.cfg", map), &buf) > 0 && buf)
		{
			s_rides = Rides_Read(static_cast<const char*>(buf)); FS_FreeFile(buf); buf = nullptr;
			for (size_t i = 0; i < s_rides.size(); i++) for (size_t n = 0; n < s_rides[i].noise.size(); n++)
			{
				file_t f; f.gain = s_rides[i].noise[n].gain;
				if (!LoadFile(f, s_rides[i].noise[n].file.c_str())) continue;
				s_layers.emplace_back(); layer_t& l = s_layers.back(); l.name = s_rides[i].name; l.fade = 0.25f; l.ride = static_cast<int>(i); l.noise = static_cast<int>(n); l.files.push_back(std::move(f)); Start(l, l.v[0], 0);
			}
		}
		if (FS_ReadFile(va("rendmd/%s/sound.cfg", map), &buf) <= 0 || !buf) return;
		const char* p = static_cast<const char*>(buf); size_t bytes = 0;
		COM_BeginParseSession();
		for (;;)
		{
			const char* t = COM_ParseExt(&p, qtrue);
			if (!t[0]) break;
			const std::string key = t;
			auto word = [&]() { return std::string(COM_ParseExt(&p, qfalse)); };
			auto num = [&]() { return static_cast<float>(atof(COM_ParseExt(&p, qfalse))); };
			if (key == "layer") { s_layers.emplace_back(); layer_t& l = s_layers.back(); l.name = word(); l.music = word() == "music"; l.fade = Q_max(0.02f, num()); }
			else if (!s_layers.empty())
			{
				layer_t& l = s_layers.back(); spot_t s{};
				if (key == "file") { file_t f; const std::string path = word(); f.gain = num(); if (LoadFile(f, path.c_str())) { bytes += f.data.size(); l.files.push_back(std::move(f)); } }
				else if (key == "all") { s.level = num(); l.spots.push_back(s); }
				else if (key == "near") { s.kind = 1; for (float& f : s.p) f = num(); s.r0 = num(); s.r1 = num(); s.level = num(); l.spots.push_back(s); }
				else if (key == "zone") { s.kind = 2; s.p[0] = num(); s.p[1] = num(); s.r0 = num(); s.r1 = num(); s.level = num(); l.spots.push_back(s); }
				else if (key == "roof") l.roof = num();
				else if (key == "time") for (float& f : l.time) f = num();
				else if (key == "duck") { const float f = num(); l.duck.emplace_back(f, word()); }
			}
			SkipRestOfLine(&p);
		}
		COM_EndParseSession();
		FS_FreeFile(buf);
		for (size_t i = 0; i < s_layers.size();) if (s_layers[i].files.empty()) s_layers.erase(s_layers.begin() + i); else i++;
		for (layer_t& l : s_layers) if (l.v[0].file < 0) Start(l, l.v[0], 0);
		Com_Printf("Sound of the map: %d layers, %.1f MB\n", static_cast<int>(s_layers.size()), bytes / 1048576.0f);
	}

	inline float Fall(const float d, const float r0, const float r1) { const float t = Com_Clamp(0.0f, 1.0f, (d - r0) / Q_max(1.0f, r1 - r0)); return 1.0f - t * t * (3.0f - 2.0f * t); }

	void Look()
	{	// where the listener is, ten times a second
		const int now = Sys_Milliseconds();
		if (now - s_lookTime < 100 && now >= s_lookTime) return;
		s_lookTime = now;
		trace_t tr; vec3_t up; VectorCopy(listener_origin, up); up[2] += 3000.0f;
		CM_BoxTrace(&tr, listener_origin, up, vec3_origin, vec3_origin, 0, CONTENTS_SOLID);
		s_roof = tr.fraction < 1.0f && !tr.startsolid ? 1.0f : 0.0f;
		const int time = Com_Clampi(0, 2, Cvar_VariableIntegerValue("rmd_time"));
		for (layer_t& l : s_layers)
		{
			if (l.ride >= 0)
			{
				const ride_t& r = s_rides[l.ride]; const ride_noise_t& n = r.noise[l.noise]; float a[8], b[8]; vec3_t to, was;
				Ride_At(r, cl.serverTime * 0.001, a); VectorSubtract(a, listener_origin, to); const float d = VectorNormalize(to);
				if (d > n.r1) { l.want = 0.0f; continue; }
				Ride_At(r, cl.serverTime * 0.001 - 0.1, b); VectorSubtract(b, listener_origin, was);
				const float speed = Com_Clamp(-3500.0f, 3500.0f, (d - VectorLength(was)) * 10.0f), p = fabsf(n.p1 - n.p0) > 0.001f ? Com_Clamp(0.0f, 1.0f, (a[7] - n.p0) / (n.p1 - n.p0)) : 1.0f;
				l.want = Fall(d, n.r0, n.r1) * p * (s_roof ? 0.35f : 1.0f); l.dullWant = Q_min(1.0f, 0.55f * d / n.r1 + s_roof * 0.4f);
				l.panWant = -DotProduct(to, listener_axis[1]) * 0.75f * Q_min(1.0f, d / Q_max(1.0f, n.r0)); l.pitchWant = 12350.0f / (12350.0f + speed) * (0.86f + 0.18f * a[7]);
				continue;
			}
			float best = 0.0f, dull = 0.0f;
			for (const spot_t& s : l.spots)
			{
				float v = s.level, d = s_roof * 0.6f;
				if (s.kind == 0) v *= 1.0f + (l.roof - 1.0f) * s_roof;
				else if (s.kind == 1)
				{
					const float r = Distance(s.p, listener_origin); v = Fall(r, s.r0, s.r1) * (s_roof ? 1.0f : s.level);
					d = Q_min(1.0f, 0.8f * Q_max(0.0f, (r - s.r0) / Q_max(1.0f, s.r1 - s.r0)) + (s_roof ? 0.0f : 0.55f * (1.0f - Com_Clamp(0.0f, 1.0f, s.level))));
				}
				else
				{
					const float x = s.p[0] - listener_origin[0], y = s.p[1] - listener_origin[1];
					v *= Fall(sqrtf(x * x + y * y), s.r0, s.r1) * (1.0f + (l.roof - 1.0f) * s_roof);
				}
				if (v > best) { best = v; dull = d; }
			}
			l.want = best * l.time[time]; if (best > 0.0f) l.dullWant = dull;
		}
		for (layer_t& l : s_layers) for (const auto& k : l.duck) for (const layer_t& o : s_layers)
			if (o.name == k.second) l.want *= 1.0f + (k.first - 1.0f) * Com_Clamp(0.0f, 1.0f, o.level * 1.25f);
	}

	void Mix(layer_t& l, float* to, const int frames, const float volume)
	{
		const float dt = static_cast<float>(frames) / dma.speed, before = l.level;
		l.level += (l.want - l.level) * Q_min(1.0f, dt * (l.ride < 0 ? 1.6f : 6.0f)); l.pan += (l.panWant - l.pan) * Q_min(1.0f, dt * 8.0f); l.pitch += (l.pitchWant - l.pitch) * Q_min(1.0f, dt * 6.0f); l.dull += (l.dullWant - l.dull) * Q_min(1.0f, dt * 3.0f);
		if (l.level < 0.0005f && l.want <= 0.0f) { l.level = 0.0f; return; }	// waits where it is until somebody can hear it
		const float cut = 17000.0f * powf(0.035f, l.dull), a = l.dull < 0.01f ? 1.0f : 1.0f - expf(-6.2832f * cut / dma.speed);
		for (int i = 0; i < frames; i++)
		{
			voice_t& v = l.v[l.now], & old = l.v[l.now ^ 1]; const file_t& f = l.files[v.file];
			const float vol = (before + (l.level - before) * i / frames) * volume;
			float x = 0.0f, y = 0.0f, p = 0.0f, q = 0.0f;
			const bool on = Take(l, v, static_cast<double>(f.hz) * l.pitch / dma.speed, p, q);
			const float in = l.cross < 1.0f ? sinf(1.5708f * l.cross) : 1.0f;
			x = p * f.gain * in; y = q * f.gain * in;
			if (l.cross < 1.0f)
			{
				if (old.file >= 0) { const file_t& g = l.files[old.file]; const float out = cosf(1.5708f * l.cross); p = q = 0.0f; Take(l, old, static_cast<double>(g.hz) * l.pitch / dma.speed, p, q); x += p * g.gain * out; y += q * g.gain * out; }
				l.cross += 1.0f / (l.fade * dma.speed);
				if (l.cross >= 1.0f) { l.cross = 1.0f; old.file = -1; }
			}
			else if (!on || f.frames - v.played + v.have - v.pos < l.fade * f.hz)
			{	// the next one, or this one from its beginning, while this ends
				Start(l, old, (v.file + 1) % static_cast<int>(l.files.size())); l.now ^= 1; l.cross = 0.0f;
			}
			l.low[0] += (x - l.low[0]) * a; l.low[1] += (y - l.low[1]) * a;
			if (l.ride < 0) { to[i * 2] += l.low[0] * vol; to[i * 2 + 1] += l.low[1] * vol; continue; }
			const float m = (l.low[0] + l.low[1]) * 0.5f * vol; to[i * 2] += m * sqrtf(1.0f - l.pan); to[i * 2 + 1] += m * sqrtf(1.0f + l.pan);
		}
	}
}

// true: this map has its own sound, the background music of the game rests
// a map with its own air: the same air as sound sets (for builds without this file) stays silent
bool S_World_Active() { return !s_layers.empty(); }

bool S_World_Update()
{
	if (cls.state != CA_ACTIVE) { if (cls.state < CA_PRIMED) { s_layers.clear(); s_rides.clear(); s_map.clear(); } return false; }
	char map[MAX_QPATH]; COM_StripExtension(COM_SkipPath(cl.mapname), map, sizeof(map));
	if (s_map != map) Load(map);
	if (s_layers.empty() || dma.speed <= 0) return false;
	Look();
	if (s_rawend < s_soundtime) s_rawend = s_soundtime;
	const float music = S_World_MusicVolume(), air = s_volume ? s_volume->value : 0.0f;
	while (s_soundtime + MAX_RAW_SAMPLES - s_rawend >= 64)
	{
		float sum[1024 * 2]; short out[1024 * 2];
		const int n = Q_min(1024, s_soundtime + MAX_RAW_SAMPLES - s_rawend);
		memset(sum, 0, sizeof(sum));
		for (layer_t& l : s_layers) Mix(l, sum, n, l.music ? music : air);
		for (int i = 0; i < n * 2; i++) out[i] = static_cast<short>(Com_Clamp(-32767.0f, 32767.0f, sum[i]));
		S_RawSamples(n, dma.speed, 2, 2, reinterpret_cast<byte*>(out), 1.0f, qtrue);
	}
	return true;
}
