// cg_sabercontact.c -- the hiss of blades pressed together (2026-12-30), SP and MP
//
// A loop at the place where two lit blades touch, for as long as they do. A looping sound has to be added again every frame,
// so it is over with the first frame they are apart. The blades are the ones that were drawn (cg_players.c CG_AddSaberBlade),
// and the rule for "they touch" is the one the Cinematic renderer has for its glow (rd-rend2/tr_aaa_saber.inl).
// cg_saberContactSound: the volume, 0 (off) to 1

#include "cgame/cgi_names.h"
#include "game/shr_names.h"
#include "cgame/cg_local.h"
#ifdef SP_GAME
#include "game/g_local.h"
#endif

#define SC_MAX_BLADES	48
#define SC_MIN_LENGTH	8.0f	// a blade shorter than this is still coming out
#define SC_TOUCH		4.6f	// so near they touch
#define SC_HILT			2.5f	// not at the hilts
#define SC_HEARD		1500.0f

typedef struct
{
	int owner;
	const void* scent; // (the saber in his hand or the one that flies)
	int saber, blade;
	vec3_t base, dir;
	float len;
} scBlade_t;

static struct
{
	int num;
	scBlade_t blade[SC_MAX_BLADES];
#ifdef SP_GAME
	int epoch; // cg_mediaEpoch it was loaded in
#endif
	qboolean loaded;
	sfxHandle_t loop;
} sc;

/*
=================
CG_SaberContactBlade

A lit blade that is drawn in this frame.
=================
*/
void CG_SaberContactBlade(const int owner, const void* scent, const int saber, const int blade, const vec3_t base,
	const vec3_t dir, const float len)
{
	scBlade_t* b = NULL;

	if (len < SC_MIN_LENGTH || cg_saberContactSound.value <= 0.0f || DistanceSquared(base, cg.refdef.vieworg) > SC_HEARD * SC_HEARD)
	{
		return;
	}
	for (int i = 0; i < sc.num && !b; i++)
	{
		if (sc.blade[i].owner == owner && sc.blade[i].scent == scent && sc.blade[i].saber == saber && sc.blade[i].blade == blade)
		{
			b = &sc.blade[i]; // (drawn twice)
		}
	}
	if (!b)
	{
		if (sc.num >= SC_MAX_BLADES)
		{
			return;
		}
		b = &sc.blade[sc.num++];
	}
	b->owner = owner;
	b->scent = scent;
	b->saber = saber;
	b->blade = blade;
	VectorCopy(base, b->base);
	VectorCopy(dir, b->dir);
	b->len = len;
}

static float SC_Clamp(const float x)
{
	return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
}

// how far two blades are from each other, and the place between them
static float SC_Gap(const scBlade_t* p, const scBlade_t* q, vec3_t at)
{
	vec3_t r, onP, onQ;
	float s, t;

	VectorSubtract(p->base, q->base, r);

	// (the directions have a length of 1)
	const float b = DotProduct(p->dir, q->dir) * p->len * q->len;
	const float a = p->len * p->len, e = q->len * q->len;
	const float c = DotProduct(p->dir, r) * p->len, f = DotProduct(q->dir, r) * q->len;
	const float det = a * e - b * b;

	s = det > 0.001f * a * e ? SC_Clamp((b * f - c * e) / det) : 0.5f; // (side by side: from the middle)
	t = (b * s + f) / e;
	if (t < 0.0f || t > 1.0f)
	{
		t = SC_Clamp(t);
		s = SC_Clamp((b * t - c) / a);
	}
	VectorMA(p->base, s * p->len, p->dir, onP);
	VectorMA(q->base, t * q->len, q->dir, onQ);
	VectorAdd(onP, onQ, at);
	VectorScale(at, 0.5f, at);
	return Distance(onP, onQ);
}

/*
=================
CG_SaberContactSounds

Every frame, after the players are drawn (cg_view.c).
=================
*/
void CG_SaberContactSounds(void)
{
	const int num = sc.num;
	float volume = SC_Clamp(cg_saberContactSound.value);

	sc.num = 0;
	if (num < 2 || volume <= 0.0f)
	{
		return;
	}

#ifdef SP_GAME
	if (sc.epoch != cg_mediaEpoch)
	{
		sc.epoch = cg_mediaEpoch; // (a new map or a restart: the handle is gone)
		sc.loaded = qfalse;
	}
#endif

	// one sound, at the nearest place blades touch: two of the same loop would only make it louder
	qboolean touch = qfalse;
	vec3_t origin = { 0 };
	float nearest = SC_HEARD;

	for (int i = 0; i < num; i++)
	{
		for (int k = i + 1; k < num; k++)
		{
			vec3_t at;

			if (SC_Gap(&sc.blade[i], &sc.blade[k], at) > SC_TOUCH
				|| Distance(at, sc.blade[i].base) < SC_HILT || Distance(at, sc.blade[k].base) < SC_HILT)
			{
				continue;
			}

			const float dist = Distance(at, cg.refdef.vieworg);

			if (dist < nearest)
			{
				nearest = dist;
				touch = qtrue;
				VectorCopy(at, origin);
			}
		}
	}
	if (!touch)
	{
		return;
	}
	if (!sc.loaded)
	{
		fileHandle_t file = 0;
		const int len = cgi_FS_FOpenFile("sound/weapons/saber/saber_contact.wav", &file, FS_READ);

		if (file)
		{
			cgi_FS_FCloseFile(file);
		}
		sc.loop = len > 0 ? cgi_S_RegisterSound("sound/weapons/saber/saber_contact.wav") : 0;
		sc.loaded = qtrue;
	}
	if (!sc.loop)
	{
		return;
	}
	if (volume < 1.0f)
	{
		// (a loop is as loud as its place is near: full up to 256 units, nothing 1250 units further)
		const float away = 256.0f + (1.0f - volume) * 1250.0f;

		if (nearest < away)
		{
			vec3_t dir;

			VectorSubtract(origin, cg.refdef.vieworg, dir);
			if (!VectorNormalize(dir))
			{
				dir[0] = 1.0f;
			}
			VectorMA(cg.refdef.vieworg, away, dir, origin);
		}
	}
	cgi_S_AddLoopingSound(ENTITYNUM_NONE, origin, vec3_origin, sc.loop);
}
