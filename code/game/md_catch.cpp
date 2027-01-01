/*
===========================================================================
Movie Duels: catching force lightning (1 Jan 2027).

Hold Block with empty hands (or the saber off) while lightning comes at you:
  catch     both palms go up, the hit shoves him back, his feet slide, the bolts end in his hands
  draw in   he takes the energy, it grows while the lightning lasts, then he pulls it in front of his chest as one ball
  throw     let go of Block: a shockwave goes back at whoever threw it. He is pushed back by it as well
Too little energy and it just fades. Too much for too long and it goes off by itself. NPCs who can hold lightning off
with their hands do the same, and Yoda puts his saber away for it.

  md_catch          1 on, 0 as before
  md_catchPush      how hard it shoves him back (1)
  md_catchPower     how hard the shockwave hits (1)
  md_catchTime      seconds of lightning until the energy is full (2.6)
  md_catchDebug     1 prints what happens
  md_yodaRepulse    1 Yoda's Force Repulse as in the film: on his feet, a move of his own, it pushes him back. 0 as the others

The clips are BOTH_FORCEABSORBSTART, ...IDLE, BOTH_FORCEBARRIER, ...IDLE, ...RELEASE and BOTH_FORCEREPULSE, names the game
had but never used. Without them in animation.cfg everything is as before.
===========================================================================
*/
#include "../cgame/cg_local.h"
#include "g_local.h"
#include "b_local.h"
#include "g_functions.h"
#include "wp_saber.h"
#include "bg_local.h"
#include "../cgame/cg_media.h"
#include "md_catch.h"

#include <cmath>
#include <cstring>

extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern void CGCam_Shake(float intensity, int duration);
extern void G_Throw(gentity_t* targ, const vec3_t new_dir, float push);
extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);
extern void WP_ForceKnockdown(gentity_t* self, gentity_t* pusher, qboolean pull, qboolean strong_knockdown, qboolean breakSaberLock);
extern void WP_ForcePowerRegenerate(const gentity_t* self, int override_amt);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern bool in_camera;

namespace
{
	enum Phase { OFF, CATCH, HOLD, GATHER, BALL, THROW };
	constexpr int BLAST_AT = 200;                // ms into the throw (frame 6 of 30 a second)
	constexpr int THROW_TIME = 1300;
	constexpr int MARK_BALL = -7000, MARK_WAVE = -8000;  // in saberLength of an RT_ELECTRICITY: RendMD draws a ball or a wave there
	struct State
	{
		Phase phase = OFF;
		int since = 0, hit = 0, seen = 0, full = 0, refill = 0, air = 0;
		float energy = 0, want = 0.75f;
		int caster = ENTITYNUM_NONE;
		float push[2] = {};                       // the way it shoves him
		bool blasted = false, relight = false; int loop = 0;
		float shown = 0;                          // energy as drawn
	};
	State states[MAX_GENTITIES];
	struct Wave { int born = -100000; float power = 0, radius = 0; vec3_t at = {}, way = {}; } waves[4];
	int offered[MAX_GENTITIES];

	float Num(const char* name, const char* def, const float lo, const float hi)
	{
		const cvar_t* c = gi.cvar(name, def, CVAR_ARCHIVE);
		return c->value < lo ? lo : c->value > hi ? hi : c->value;
	}
	float R01() { return Q_flrand(0.0f, 1.0f); }
	bool Player(const gentity_t* self) { return self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self); }
	bool Has(const gentity_t* self, const int anim)
	{
		const int file = self->client->clientInfo.animFileIndex;
		return ValidAnimFileIndex(file) && level.knownAnimFileSets[file].animations[anim].numFrames > 1;
	}
	bool Yoda(const gentity_t* self)
	{
		if (!self->client) return false;
		if (self->client->NPC_class == CLASS_YODA || self->NPC_type && Q_stristr(self->NPC_type, "yoda")) return true;
		return self->s.number == 0 && (!self->NPC_type || !Q_stricmp(self->NPC_type, "player")) && Q_stristr(gi.cvar("g_char_model", "", 0)->string, "yoda") != nullptr;
	}
	void Play(gentity_t* self, const int anim, const bool again)
	{
		NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | (again ? SETANIM_FLAG_RESTART : 0));
		playerState_t& ps = self->client->ps;
		if (ps.torsoAnimTimer < 150) ps.torsoAnimTimer = 150;       // held until the next phase
		if (ps.legsAnimTimer < 150) ps.legsAnimTimer = 150;
		if (ps.weaponTime < 150) ps.weaponTime = 150;
		ps.saberMove = ps.saberBounceMove = LS_READY;
		ps.saberBlocked = BLOCKED_NONE;
	}
	void Say(const gentity_t* self, const State& s, const char* what)
	{
		if (Num("md_catchDebug", "0", 0, 1) > 0.0f) gi.Printf("catch %d %s %s: energy %.2f at %d, speed %.0f\n", self->s.number, self->NPC_type ? self->NPC_type : "", what, s.energy, level.time, self->client ? VectorLength(self->client->ps.velocity) : 0.0f);
	}
	void Go(gentity_t* self, State& s, const Phase p)
	{
		static const char* const name[] = { "end", "catch", "hold", "gather", "ball", "throw" }; Say(self, s, name[p]);
		s.phase = p; s.since = level.time;
		static const int clip[] = { 0, BOTH_FORCEABSORBSTART, BOTH_FORCEABSORBIDLE, BOTH_FORCEBARRIER, BOTH_FORCEBARRIERIDLE, BOTH_FORCEBARRIERRELEASE };
		if (p != OFF) Play(self, clip[p], true);
	}
	void End(gentity_t* self, State& s)
	{
		if (self->client && s.phase != OFF)
		{
			Say(self, s, "end");
			if (s.loop && self->s.loopSound == s.loop) self->s.loopSound = 0;
			self->client->ps.torsoAnimTimer = self->client->ps.legsAnimTimer = self->client->ps.weaponTime = 0;
			if (s.relight && self->health > 0 && self->client->ps.weapon == WP_SABER && !self->client->ps.SaberActive()) self->client->ps.SaberActivate();
		}
		s = State();
	}
	// shoves him over the ground, but not over an edge
	void Shove(gentity_t* self, const float x, const float y, const float speed)
	{
		playerState_t& ps = self->client->ps;
		if (speed <= 0.0f || ps.groundEntityNum == ENTITYNUM_NONE) return;
		trace_t tr; vec3_t from, to;
		VectorSet(from, self->currentOrigin[0] + x * 26.0f, self->currentOrigin[1] + y * 26.0f, self->currentOrigin[2] + 8.0f);
		VectorCopy(from, to); to[2] -= 90.0f;
		gi.trace(&tr, from, vec3_origin, vec3_origin, to, self->s.number, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);
		if (!tr.startsolid && tr.fraction >= 1.0f) return;
		ps.velocity[0] = x * speed; ps.velocity[1] = y * speed;
	}
	void Middle(const gentity_t* self, vec3_t out)
	{
		const renderInfo_t& r = self->client->renderInfo;
		for (int i = 0; i < 3; i++) out[i] = 0.5f * (r.handRPoint[i] + r.handLPoint[i]);
		if (Distance(out, self->currentOrigin) > 120.0f) { VectorCopy(self->currentOrigin, out); out[2] += 20.0f; }    // (not drawn for a while)
	}

	void Blast(gentity_t* self, State& s)
	{
		const float e = s.energy, power = Num("md_catchPower", "1", 0.0f, 4.0f), radius = 190.0f + 290.0f * e;
		vec3_t at, fwd; Middle(self, at);
		VectorSet(fwd, -s.push[0], -s.push[1], 0.0f);
		s.blasted = true;

		static int next = 0; Wave& w = waves[next++ & 3];
		w.born = level.time; w.power = e; w.radius = radius; VectorCopy(at, w.at); VectorCopy(fwd, w.way);
		G_Sound(self, G_SoundIndex("sound/weapons/force/repulsepush.mp3"));
		G_SoundOnEnt(self, CHAN_BODY, "sound/weapons/force/blast.wav");
		self->client->ps.powerups[PW_FORCE_REPULSE] = level.time + 700;      // the air bends, grass and capes blow away from him
		self->client->pushEffectFadeTime = 0;
		if (player && player->client)
		{
			const float far_ = Distance(player->currentOrigin, self->currentOrigin) / (radius * 2.2f);
			if (far_ < 1.0f) CGCam_Shake((0.35f + 0.65f * e) * (1.0f - far_), 500 + static_cast<int>(400.0f * e));
		}

		vec3_t mins, maxs; for (int i = 0; i < 3; i++) { mins[i] = at[i] - radius; maxs[i] = at[i] + radius; }
		static gentity_t* list[MAX_GENTITIES];
		const int n = gi.EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
		for (int i = 0; i < n; i++)
		{
			gentity_t* o = list[i];
			if (!o || !o->inuse || o == self) continue;
			vec3_t to, dir; VectorCopy(o->currentOrigin, to);
			if (!o->client) { for (int k = 0; k < 3; k++) to[k] = 0.5f * (o->absmin[k] + o->absmax[k]); }
			VectorSubtract(to, at, dir); const float far_ = VectorNormalize(dir);
			if (far_ > radius) continue;
			if (!o->client)
			{	// what flies at him goes back
				if (o->s.eType == ET_MISSILE && o->s.pos.trType != TR_STATIONARY && o->s.weapon != WP_SABER && DotProduct(dir, fwd) > -0.3f)
				{
					const float speed = VectorLength(o->s.pos.trDelta);
					VectorScale(dir, speed > 200.0f ? speed : 200.0f, o->s.pos.trDelta); VectorCopy(o->currentOrigin, o->s.pos.trBase); o->s.pos.trTime = level.time; o->owner = self;
				}
				continue;
			}
			const bool his = o->s.number == s.caster;
			if (!his && o->client->playerTeam == self->client->playerTeam && self->client->playerTeam != TEAM_NEUTRAL && o->enemy != self && self->enemy != o) continue;    // friends
			if (o->client->ps.stats[STAT_HEALTH] <= 0 || o->client->NPC_class == CLASS_OBJECT) continue;
			trace_t tr; gi.trace(&tr, at, vec3_origin, vec3_origin, to, self->s.number, CONTENTS_SOLID, static_cast<EG2_Collision>(0), 0);
			if (tr.fraction < 1.0f && tr.entityNum != o->s.number) continue;
			// the wave goes forward, behind him little of it is left
			const float ahead = dir[0] * fwd[0] + dir[1] * fwd[1], side = ahead > 0.1f ? 1.0f : ahead > -0.4f ? 0.6f : 0.25f;
			const float k = side * (1.0f - 0.55f * far_ / radius) * power * (his ? 1.15f : 1.0f);
			if (o->client->ps.forcePowersActive & 1 << FP_LIGHTNING) WP_ForcePowerStop(o, FP_LIGHTNING);
			if (Num("md_catchDebug", "0", 0, 1) > 0.0f) gi.Printf("  hits %d at %.0f of %.0f, strength %.2f\n", o->s.number, far_, radius, k);
			const int damage = static_cast<int>((6.0f + 44.0f * e) * k);
			if (damage > 0) G_Damage(o, self, self, dir, to, damage, DAMAGE_NO_KNOCKBACK, MOD_FORCE_LIGHTNING);
			if (o->flags & FL_NO_KNOCKBACK || o->message || k < 0.15f) continue;
			vec3_t away; VectorCopy(dir, away); away[2] = 0.0f; VectorNormalize(away); away[2] = 0.25f; VectorNormalize(away);
			G_Throw(o, away, (60.0f + 85.0f * e) * k);          // (100 is 400 units a second)
			if (o->client->ps.groundEntityNum != ENTITYNUM_NONE && o->client->ps.velocity[2] < 90.0f + 130.0f * e * k) o->client->ps.velocity[2] = 90.0f + 130.0f * e * k;
			if (o->health > 0 && k * (0.4f + e) > 0.35f) WP_ForceKnockdown(o, self, qfalse, e > 0.5f ? qtrue : qfalse, qtrue);
			o->forcePushTime = level.time + 600;
		}
		MD_Catch_Recoil(self, 0.45f + 0.75f * e);
		s.energy = 0.0f;
	}
}

void MD_Catch_Clear()
{
	for (State& s : states) s = State();
	for (Wave& w : waves) w = Wave();
	memset(offered, 0, sizeof offered);
	Num("md_catchPush", "1", 0, 4); Num("md_catchPower", "1", 0, 4); Num("md_catchTime", "2.6", 0.5f, 10); Num("md_catch", "1", 0, 1); Num("md_yodaRepulse", "1", 0, 1);
}

bool MD_Catch_Active(const gentity_t* self)
{
	return self && self->client && self->s.number < MAX_GENTITIES && states[self->s.number].phase != OFF;
}

bool MD_Catch_OwnPicture(const gentity_t* self)
{
	static const cvar_t* r = nullptr; if (!r) r = gi.cvar("cl_renderer", "", 0);
	return MD_Catch_Active(self) && r->string && Q_stristr(r->string, "RendMD") != nullptr;
}

void MD_Catch_Recoil(gentity_t* self, const float strength)
{
	if (!self || !self->client) return;
	vec3_t fwd, flat; VectorSet(flat, 0, self->client->ps.viewangles[YAW], 0); AngleVectors(flat, fwd, nullptr, nullptr);
	Shove(self, -fwd[0], -fwd[1], 300.0f * strength * Num("md_catchPush", "1", 0, 4));
	self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK; self->client->ps.pm_time = static_cast<int>(200.0f * strength);
}

bool MD_Catch_YodaRepulse(const gentity_t* self)
{
	return self && Yoda(self) && Num("md_yodaRepulse", "1", 0, 1) > 0.0f && Has(self, BOTH_FORCEREPULSE);
}

bool MD_Catch_Lightning(gentity_t* self, gentity_t* caster)
{
	if (!self || !self->client || !caster || self->s.number >= MAX_GENTITIES || in_camera || self->health <= 0) return false;
	if (Num("md_catch", "1", 0, 1) <= 0.0f || !Has(self, BOTH_FORCEABSORBSTART) || !Has(self, BOTH_FORCEBARRIERRELEASE)) return false;
	State& s = states[self->s.number];
	vec3_t d; VectorSubtract(self->currentOrigin, caster->currentOrigin, d); d[2] = 0.0f; if (VectorNormalize(d) < 1.0f) return false;
	s.push[0] = d[0]; s.push[1] = d[1]; s.caster = caster->s.number; s.hit = level.time;
	if (s.phase == OFF)
	{
		const float a = s.push[0], b = s.push[1]; const int c = s.caster;
		s = State(); s.push[0] = a; s.push[1] = b; s.caster = c; s.hit = s.seen = level.time; s.want = 0.60f + 0.40f * R01();
		Go(self, s, CATCH);
		G_SoundOnEnt(self, CHAN_ITEM, "sound/weapons/force/absorb.mp3");
	}
	return true;
}

// Yoda puts his saber away to take it with his hands
static void Offer(gentity_t* self, gentity_t* caster)
{
	if (!self || !self->client || !self->NPC || self->health <= 0 || in_camera || !Yoda(self) || Player(self)) return;
	playerState_t& ps = self->client->ps; const int n = self->s.number;
	if (Num("md_catch", "1", 0, 1) <= 0.0f || !Has(self, BOTH_FORCEABSORBSTART) || ps.weapon != WP_SABER || !ps.SaberActive() || ps.saberInFlight || ps.saberLockTime > level.time
		|| ps.weaponTime > 0 || ps.groundEntityNum == ENTITYNUM_NONE || ps.forcePower < 40 || PM_InKnockDown(&ps) || PM_InRoll(&ps)) return;
	if (level.time < offered[n]) return;
	vec3_t d, flat, fwd; VectorSubtract(caster->currentOrigin, self->currentOrigin, d); d[2] = 0.0f; VectorNormalize(d);
	VectorSet(flat, 0, ps.viewangles[YAW], 0); AngleVectors(flat, fwd, nullptr, nullptr);
	if (DotProduct(d, fwd) < 0.5f) return;
	offered[n] = level.time + 2500;
	if (R01() < 0.2f) return;                    // now and then he takes it with the blade
	ps.SaberDeactivate(); G_SoundIndexOnEnt(self, CHAN_WEAPON, ps.saber[0].soundOff);
	if (MD_Catch_Lightning(self, caster)) states[n].relight = true;
}

// the player: Block held, nothing lit in his hands, Force Absorb 3, and he looks that way (the game itself wants it within 20 degrees and never in a run)
static bool Ready(gentity_t* self, const gentity_t* caster)
{
	const playerState_t& ps = self->client->ps;
	if (!(self->client->usercmd.buttons & BUTTON_BLOCK) || ps.forcePowerLevel[FP_ABSORB] < FORCE_LEVEL_3 || ps.forcePower <= 20 || ps.groundEntityNum == ENTITYNUM_NONE || PM_InKnockDown(&ps) || PM_InRoll(&ps) || ps.repulseChargeStart) return false;
	if (ps.weapon != WP_MELEE && ps.weapon != WP_NONE && !(ps.weapon == WP_SABER && !self->client->ps.SaberActive() && !ps.saberInFlight)) return false;
	vec3_t d, flat, fwd; VectorSubtract(caster->currentOrigin, self->currentOrigin, d); d[2] = 0.0f; VectorNormalize(d);
	VectorSet(flat, 0, ps.viewangles[YAW], 0); AngleVectors(flat, fwd, nullptr, nullptr);
	return DotProduct(d, fwd) > 0.5f;
}

bool MD_Catch_Hit(gentity_t* self, gentity_t* caster)
{
	if (!self || !self->client || !caster || !caster->client) return false;
	if (!MD_Catch_Active(self)) Offer(self, caster);
	if (!MD_Catch_Active(self) && Player(self) && Ready(self, caster)) MD_Catch_Lightning(self, caster);
	if (!MD_Catch_Active(self)) return false;
	if (states[self->s.number].phase != THROW) MD_Catch_Lightning(self, caster);
	return true;
}

void MD_Catch_Think(gentity_t* self, usercmd_t* cmd)
{
	if (!self || !self->client || self->s.number >= MAX_GENTITIES) return;
	State& s = states[self->s.number];
	if (s.phase == OFF) return;
	playerState_t& ps = self->client->ps; const int age = level.time - s.since, ms = level.time - s.seen; s.seen = level.time;
	s.air = ps.groundEntityNum == ENTITYNUM_NONE ? s.air + ms : 0;
	if (self->health <= 0 || in_camera || PM_InKnockDown(&ps) || PM_InRoll(&ps) || ps.saberLockTime > level.time || s.air > 400 || ms > 1000 || ms < 0
		|| ps.weapon == WP_SABER && ps.SaberActive() && !self->NPC || self->s.eFlags & (EF_FORCE_GRIPPED | EF_FORCE_DRAINED))
	{
		End(self, s);
		return;
	}
	if (self->NPC && ps.weapon == WP_SABER && ps.SaberActive()) ps.SaberDeactivate();       // his own thoughts would light it again
	const bool block = (cmd->buttons & BUTTON_BLOCK) != 0, pl = Player(self), coming = level.time - s.hit < 220;
	const bool let_go = pl ? !block : s.energy >= s.want || !coming && level.time - s.hit > 500;
	cmd->forwardmove = cmd->rightmove = cmd->upmove = 0;
	cmd->buttons &= BUTTON_WALKING;
	if (self->NPC && !pl)
	{	// no other thoughts now, and he faces whoever does this to him
		const float yaw = static_cast<float>(std::atan2(-s.push[1], -s.push[0]) * 57.29578), now = ps.viewangles[YAW], turn = Com_Clamp(-0.36f * ms, 0.36f * ms, AngleNormalize180(yaw - now));
		cmd->angles[YAW] = ANGLE2SHORT(now + turn) - ps.delta_angles[YAW]; cmd->angles[PITCH] = -ps.delta_angles[PITCH];
		self->NPC->desiredYaw = self->NPC->lockedDesiredYaw = yaw; self->NPC->desiredPitch = 0.0f;
	}

	if (coming && s.phase != THROW)
	{	// takes it in
		s.energy += ms / (1000.0f * Num("md_catchTime", "2.6", 0.5f, 10.0f)); if (s.energy > 1.0f) s.energy = 1.0f;
		if (level.time >= s.refill) { s.refill = level.time + 120; WP_ForcePowerRegenerate(self, 3); }
		const float skill = ps.forcePowerLevel[FP_ABSORB] >= FORCE_LEVEL_3 ? 1.0f : 1.35f, hard = s.phase == CATCH ? (age < 180 ? 0.0f : 330.0f * std::exp(-(age - 180) / 150.0f) + 45.0f) : s.phase == BALL ? 30.0f : 45.0f + 20.0f * std::sin(level.time * 0.006f);
		Shove(self, s.push[0], s.push[1], hard * skill * Num("md_catchPush", "1", 0, 4));
	}
	switch (s.phase)
	{
	case CATCH:
		Play(self, BOTH_FORCEABSORBSTART, false);
		if (age >= 450) Go(self, s, HOLD);
		break;
	case HOLD:
		Play(self, BOTH_FORCEABSORBIDLE, false);
		if (let_go && s.energy < 0.12f) { End(self, s); return; }
		if (let_go || level.time - s.hit > 450 || s.energy >= 0.45f && age > 500) Go(self, s, GATHER);
		break;
	case GATHER:
		Play(self, BOTH_FORCEBARRIER, false);
		if (let_go && age > 260) Go(self, s, THROW);
		else if (age >= 515) Go(self, s, BALL);
		break;
	case BALL:
		Play(self, BOTH_FORCEBARRIERIDLE, false);
		if (s.energy >= 1.0f) s.full += ms;
		if (let_go || s.full > 1600 || age > 6000) Go(self, s, THROW);      // more than he can hold
		break;
	case THROW:
		if (!s.blasted && age >= BLAST_AT) Blast(self, s);
		if (age >= THROW_TIME || age > 850 && pl && block) { End(self, s); return; }
		Play(self, BOTH_FORCEBARRIERRELEASE, false);
		break;
	default: break;
	}
	if (s.phase != THROW && s.phase != OFF)
	{
		s.loop = G_SoundIndex("sound/weapons/force/absorbloop.wav"); self->s.loopSound = s.loop;
	}
	else if (s.loop && self->s.loopSound == s.loop) self->s.loopSound = 0;
}

// what the renderer needs to know. RendMD draws a ball of light and a wave there, other renderers a few sparks
void MD_Catch_Draw(centity_t* cent)
{
	const int n = cent->currentState.number;
	if (n < 0 || n >= MAX_GENTITIES || !cent->gent || !cent->gent->client) return;
	State& s = states[n];
	const auto mark = [](const vec3_t at, const int kind, const float power, const float radius, const float over = 0.0f, const float* way = nullptr)
	{
		refEntity_t e; memset(&e, 0, sizeof e);
		e.reType = RT_ELECTRICITY; VectorCopy(at, e.origin); VectorCopy(at, e.oldorigin);
		vec3_t d; for (int i = 0; i < 3; i++) d[i] = Q_flrand(-1.0f, 1.0f); VectorNormalize(d); VectorMA(at, kind == MARK_BALL ? radius * 1.6f : radius * 0.8f, d, e.oldorigin);
		e.radius = 1.3f; e.frame = Q_irand(1, 1 << 24); e.angles[0] = 1.0f; e.angles[1] = 60.0f;
		e.customShader = cgi_R_RegisterShader("gfx/misc/blueLine"); for (byte& c : e.shaderRGBA) c = 255;
		e.saberLength = kind - power; e.shaderTime = radius; e.shaderTexCoord[0] = over; if (way) VectorCopy(way, e.axis[0]);
		cgi_R_AddRefEntityToScene(&e);
	};
	if (n == 0 || s.phase != OFF)
		for (Wave& w : waves) if (n == 0 && cg.time >= w.born && cg.time - w.born < 750)
		{
			const float t = (cg.time - w.born) / 750.0f; mark(w.at, MARK_WAVE, w.power * 0.999f, w.radius * (1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t)) + 6.0f, t, w.way);
			if (!MD_Catch_OwnPicture(cent->gent)) cgi_R_AddLightToScene(w.at, 420.0f * (1.0f - t), 0.3f, 0.7f, 1.0f);
		}
	s.shown += (s.energy - s.shown) * (s.energy > s.shown ? 0.1f : 0.35f);
	if (s.phase == OFF || s.phase == THROW && s.blasted) return;
	const renderInfo_t& r = cent->gent->client->renderInfo;
	const int age = cg.time - s.since; const float tall = cent->currentState.modelScale[2] > 0.05f ? cent->currentState.modelScale[2] : 1.0f, size = std::sqrt(tall);    // Yoda is .45
	if (s.phase == CATCH && age < 160) return;
	vec3_t mid; for (int i = 0; i < 3; i++) mid[i] = 0.5f * (r.handRPoint[i] + r.handLPoint[i]);
	const float one = s.phase == BALL || s.phase == THROW ? 1.0f : s.phase == GATHER ? Com_Clamp(0.0f, 1.0f, (age - 120) / 300.0f) : 0.0f, power = 0.35f + 0.64f * s.shown;
	if (one < 1.0f)
	{
		vec3_t a; const float q = (1.9f + 2.0f * s.shown) * (1.0f - 0.6f * one) * size;
		for (const float* hand : { r.handRPoint, r.handLPoint }) { for (int i = 0; i < 3; i++) a[i] = hand[i] + (mid[i] - hand[i]) * one * 0.8f; mark(a, MARK_BALL, power * (1.0f - 0.5f * one), q); }
	}
	if (one > 0.0f)
	{
		vec3_t a, fwd; AngleVectors(cent->lerpAngles, fwd, nullptr, nullptr); VectorMA(mid, 2.0f * size, fwd, a);
		mark(a, MARK_BALL, power, (2.4f + 3.5f * s.shown) * one * size);
	}
	if (!MD_Catch_OwnPicture(cent->gent)) cgi_R_AddLightToScene(mid, 90.0f + 130.0f * s.shown + 12.0f * Q_flrand(0.0f, 1.0f), 0.25f, 0.7f, 1.0f);
}
