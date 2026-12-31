// g_forcebeast.c -- the Force and the great beasts (2026-12-30), SP and MP
//
// Rancors, wampas, sand creatures and the AT-ST were too big for the Force: a grip, a grasp or a push did nothing to them and
// lightning hardly hurt a rancor. They are still too heavy to be lifted, choked or knocked down, but they feel it:
// - Force Grip and Force Grasp from level 2 on hold them where they stand: they can't walk, strike or shoot, and they let go of
//   whom they have in their hands. After a few seconds they tear themselves free, and for a while nobody can hold them again.
//   The grip hurts them, the grasp does not.
// - Force Push from level 2 on makes them stagger, at level 3 they are thrown back a step.
// - Force Lightning hurts a rancor and makes all of them stagger now and then.
// Not one a script moves (a cutscene), and not one whose .npc file or script says he is immune to the Force.

#include "game/shr_names.h"
#include "game/g_npcshared.h"
#include "game/g_forcebeast.h"

extern void Rancor_DropVictim(gentity_t* self);
extern void Wampa_DropVictim(gentity_t* self);
#ifdef SP_GAME
extern qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold = 0.0f);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
#endif

#define BEAST_HOLD_TIME		2500	// ms a level 2 hold lasts ...
#define BEAST_HOLD_TIME_3	4500	// ... and one of level 3
#define BEAST_FREE_TIME		5000	// free again: so long nobody can hold him
#define BEAST_SQUEEZE		500		// ms from one squeeze of the grip to the next
#define BEAST_SQUEEZE_HURTS	10		// (as much as anything can do to a rancor)
#define BEAST_REACH			700.0f	// from the middle of him (he is big)
#define BEAST_PUSH_AGAIN	2500
#define BEAST_SHOCK_AGAIN	4000

typedef struct
{
	int stamp; // (level.time of the last look: a new map starts it over)
	int holder;
	int since, last; // when the hold began, and its last frame
	int squeeze; // the next squeeze
	int freeUntil;
	int pushed, shocked; // when he staggered last
} beast_t;

static beast_t s_beasts[MAX_GENTITIES];

static beast_t* Beast_Get(const gentity_t* beast)
{
	beast_t* b = &s_beasts[beast->s.number];

	if (level.time < b->stamp)
	{
		memset(b, 0, sizeof * b);
	}
	b->stamp = level.time;
	return b;
}

// one of them, alive and with a mind of his own?
qboolean G_ForceBeast(const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || !ent->NPC || ent->health <= 0 || ent->s.number < MAX_CLIENTS
#ifdef SP_GAME
		|| G_ControlledByPlayer(ent)
#endif
		|| ent->NPC->behaviorState == BS_CINEMATIC || ent->NPC->scriptFlags & SCF_NO_FORCE)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_ATST:
		return qtrue;
	default:
		return qfalse;
	}
}

static void Beast_PainAnim(gentity_t* beast, const qboolean restart)
{
	if (beast->client->NPC_class == CLASS_SAND_CREATURE)
	{
		return; // (he has none)
	}
	NPC_SetAnim(beast, SETANIM_BOTH, BOTH_PAIN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | (restart ? SETANIM_FLAG_RESTART : 0));
}

// he does nothing on his own for so many ms
static void Beast_Freeze(gentity_t* beast, const int msec)
{
	beast->NPC->nextBStateThink = level.time + msec;
	beast->NPC->last_ucmd.forwardmove = beast->NPC->last_ucmd.rightmove = beast->NPC->last_ucmd.upmove = 0;
	beast->NPC->last_ucmd.buttons = 0;
	VectorClear(beast->client->ps.moveDir);
}

static void Beast_LetsGo(gentity_t* beast)
{
	if (!beast->count)
	{
		return;
	}
	if (beast->client->NPC_class == CLASS_RANCOR && beast->count == 1)
	{
		Rancor_DropVictim(beast); // (in his mouth it is too late)
	}
	else if (beast->client->NPC_class == CLASS_WAMPA)
	{
		Wampa_DropVictim(beast);
	}
}

static void Beast_Mad(gentity_t* beast, gentity_t* at)
{
	if (!beast->enemy && at && at->client && at->client->playerTeam != beast->client->playerTeam)
	{
		G_SetEnemy(beast, at);
	}
}

// a rancor's breath is not broken off (as his own pain, NPC_Rancor_Pain)
static qboolean Beast_Busy(const gentity_t* beast)
{
	return beast->client->NPC_class == CLASS_RANCOR && !TIMER_Done(beast, "breathAttack") ? qtrue : qfalse;
}

static void Beast_Stagger(gentity_t* beast, gentity_t* by)
{
	Beast_LetsGo(beast);
	Beast_Mad(beast, by);
	if (Beast_Busy(beast))
	{
		return;
	}
	TIMER_Remove(beast, "attacking");
	TIMER_Remove(beast, "attack_dmg");
	Beast_PainAnim(beast, qtrue);

	const int msec = beast->client->ps.SHR_legsAnimTimer;

	Beast_Freeze(beast, msec < 600 ? 600 : msec > 1500 ? 1500 : msec);
}

// may this one be held now? (else the hand slips off)
qboolean G_BeastMayBeHeld(const gentity_t* beast, const int power_level)
{
	return power_level >= FORCE_LEVEL_2 && G_ForceBeast(beast) && level.time >= Beast_Get(beast)->freeUntil ? qtrue : qfalse;
}

// every frame a grip (hurts) or a grasp has hold of him. 0: he is free, the power ends. 2: it is time to pay for it.
int G_BeastHeld(gentity_t* self, gentity_t* beast, const int power_level, const qboolean hurts)
{
	beast_t* b = Beast_Get(beast);
	vec3_t eye, middle;
	trace_t tr;

	if (!G_BeastMayBeHeld(beast, power_level))
	{
		return 0;
	}

	// in reach, before him and in sight
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	VectorCopy(beast->SHR_currentOrigin, middle);
	middle[2] += 0.5f * (beast->SHR_mins[2] + beast->SHR_maxs[2]);
	if (Distance(eye, middle) > BEAST_REACH || !InFront(middle, self->client->ps.origin, self->client->ps.viewangles, 0.3f))
	{
		return 0;
	}
	SHR_Trace(&tr, eye, vec3_origin, vec3_origin, middle, self->s.number, MASK_SOLID);
	if (tr.fraction < 1.0f && tr.entityNum != beast->s.number)
	{
		return 0;
	}

	if (b->holder != self->s.number || level.time - b->last > 300)
	{
		b->holder = self->s.number;
		b->since = level.time;
		b->squeeze = level.time + BEAST_SQUEEZE;
		Beast_LetsGo(beast);
		Beast_Mad(beast, self);
		if (!Beast_Busy(beast))
		{
			TIMER_Remove(beast, "attacking");
			TIMER_Remove(beast, "attack_dmg");
			Beast_PainAnim(beast, qtrue);
		}
	}
	b->last = level.time;
	if (level.time - b->since > (power_level > FORCE_LEVEL_2 ? BEAST_HOLD_TIME_3 : BEAST_HOLD_TIME))
	{
		b->freeUntil = level.time + BEAST_FREE_TIME; // he tears himself free
		beast->NPC->nextBStateThink = level.time;
		return 0;
	}
	if (!Beast_Busy(beast))
	{
		Beast_Freeze(beast, 200);
		if (beast->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			beast->client->ps.velocity[0] = beast->client->ps.velocity[1] = 0.0f;
		}
		if (beast->client->ps.SHR_legsAnimTimer <= 0)
		{
			Beast_PainAnim(beast, qtrue); // (he struggles)
		}
	}
	if (level.time < b->squeeze)
	{
		return 1;
	}
	b->squeeze = level.time + BEAST_SQUEEZE;
	if (hurts)
	{
#ifdef SP_GAME
		G_Damage(beast, self, self, vec3_origin, middle, BEAST_SQUEEZE_HURTS, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#else
		G_Damage(beast, self, self, NULL, NULL, BEAST_SQUEEZE_HURTS, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
#endif
		if (beast->health <= 0)
		{
			return 0;
		}
	}
	return 2;
}

// a push, or a repulse (cone -1), by its reach: whom of them it takes
void G_ForcePushBeasts(gentity_t* self, const vec3_t center, const vec3_t forward, const float radius, const float cone,
	const int power_level)
{
	if (power_level < FORCE_LEVEL_2)
	{
		return;
	}
#ifdef SP_GAME
	for (int i = 1; i < globals.num_entities && i < ENTITYNUM_WORLD; i++)
#else
	for (int i = MAX_CLIENTS; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
#endif
	{
		gentity_t* beast = &g_entities[i];
		vec3_t middle, dir, off;
		trace_t tr;

		if (beast == self || !G_ForceBeast(beast) || beast->client->playerTeam == self->client->playerTeam && beast->enemy != self)
		{
			continue;
		}
		for (int k = 0; k < 3; k++)
		{
			middle[k] = 0.5f * (beast->SHR_absmin[k] + beast->SHR_absmax[k]);
			off[k] = center[k] < beast->SHR_absmin[k] ? beast->SHR_absmin[k] - center[k]
				: center[k] > beast->SHR_absmax[k] ? center[k] - beast->SHR_absmax[k] : 0.0f;
		}
		if (VectorLength(off) > radius)
		{
			continue;
		}
		VectorSubtract(middle, center, dir);
		dir[2] *= 0.5f; // (right before him he is mostly above)
		VectorNormalize(dir);
		if (cone > -1.0f && DotProduct(dir, forward) < (cone > 0.8f ? 0.8f : cone))
		{
			continue;
		}
		SHR_Trace(&tr, center, vec3_origin, vec3_origin, middle, self->s.number, MASK_SOLID);
		if (tr.fraction < 1.0f && tr.entityNum != beast->s.number)
		{
			continue;
		}

		beast_t* b = Beast_Get(beast);

		if (b->pushed && level.time - b->pushed < BEAST_PUSH_AGAIN)
		{
			continue; // (he stands firm for a moment)
		}
		b->pushed = level.time;
		Beast_Stagger(beast, self);
		if (power_level > FORCE_LEVEL_2 && beast->client->NPC_class != CLASS_SAND_CREATURE && !Beast_Busy(beast))
		{
			dir[2] = 0.0f;
			VectorNormalize(dir);
			VectorScale(dir, beast->client->NPC_class == CLASS_WAMPA ? 350.0f : 220.0f, beast->client->ps.velocity);
			beast->client->ps.velocity[2] = 60.0f;
			beast->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
	}
}

// lightning has hit him (G_Damage)
void G_BeastShocked(gentity_t* beast, gentity_t* by)
{
	if (!G_ForceBeast(beast))
	{
		return;
	}

	beast_t* b = Beast_Get(beast);

	if (!b->shocked || level.time - b->shocked >= BEAST_SHOCK_AGAIN)
	{
		b->shocked = level.time;
		Beast_Stagger(beast, by);
	}
}
