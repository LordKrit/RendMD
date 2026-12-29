/*
===========================================================================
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

/*
===========================================================================
General Grievous with two arms and with four (2026-12-26), SP and MP

His model on its own skeleton (md_animstyle_sets.h MD_IsFourArmSet) has a second pair of arms that lies on the first one
until he opens it. He always fights with a saber in each hand and has two ways to do it: two sabers (his animation style
CS_GRIEVOUS / ANIMSTYLE_GRIEVOUS) and four (CS_GRIEVOUS4 / ANIMSTYLE_GRIEVOUS4). The saber style key goes from the one to
the other (BOTH_GRIEV4_OPEN, BOTH_GRIEV4_CLOSE); it does not turn his second saber off. With two arms and the sabers off, the
taunt is his entrance (BOTH_GRIEV4_INTRO): he opens the arms, lights all four and stands there with four.

The style is the whole state: his animation table (bg_panimate.c BG_FourArmAnims, NPC_stats.c G_FourArmAnimFileIndex)
and, in MP, what the clients see of it (entityState.animStyle). With four arms each of his two sabers has a second blade
(BG_FourArmSabers) - so every loop over the blades lights, draws, hits and blocks with it -, which is not on the hilt in
the front hand but on a second hilt in the rear hand of its side (*r_hand_b, *l_hand_b): SP's G_FourArmsHilt, MP's
FOURARMS_HILT_SLOT here and in the cgame (cg_players.c CG_FourArms).

The arms open and close with the sabers lit, and stay as they are when he turns them off: then he stands with four arms
(BOTH_STAND1IDLE1_GRIEV4 ...) and walks as with the four sabers (md_fourarms.h); a taunt draws and lights them again.
Another weapon, a saber knocked away, a vehicle or his death: back to two.

The saber key takes the fists (cg_weapons.c CG_Weapon_f), his sabers hang on his belt then: that is "the sabers off" too.
===========================================================================
*/
#include "game/shr_names.h"

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/b_local.h"
#include "game/wp_saber.h"
#include "ghoul2/G2.h"
#include "qcommon/md_animstyle_sets.h" // MD_FOUR_ARM_BELT_OUT
#else
#include "game/w_saber.h"
#endif
#include "game/g_grievous.h"
#include "game/md_fourarmspin.h"

#ifdef SP_GAME
extern void NPC_SetAnim(gentity_t* ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend);
extern void WP_SaberAddG2SaberModels(gentity_t* ent, int specific_saber_num);
extern void G_RemoveHolsterModels(gentity_t* ent);
extern void G_RemoveWeaponModels(gentity_t* ent);
extern void CG_ChangeWeapon(int num);
#else
extern void G_ScriptWeaponSwitch(gentity_t* ent, int wp);
extern qboolean WP_SaberParseParms(const char* saber_name, saberInfo_t* saber);
#endif

#define FOURARMS_KEY_TIME		1000	// ms the style key waits for the end of what he is doing (a swing: as long as it takes)
#define FOURARMS_INTRO_LIGHT	1200	// ms into the entrance the sabers light (frame 36 of BOTH_GRIEV4_INTRO)
#define FOURARMS_DRAW_TIME		500		// SP: ms his moves may still ask for the fists after he drew the sabers for it
#define FOURARMS_NPC_WAIT		600		// ms with his sabers lit before one who fights with four arms opens them
#define FOURARMS_BOT_WAIT		4000	// ... and a bot, plus up to as long again
#define FOURARMS_SABER			"single_1"

typedef struct fourArms_s
{
	int keyTime;		// the style key was pressed then (0: not)
	int introTime;		// his entrance began then, the sabers are not lit yet (0: none)
	int openTime;		// one who opens his arms himself (an NPC, a bot) does it then (0: his sabers are not lit)
	int drawTime;		// SP, the player: his entrance drew the sabers then, his moves do not ask for them yet (0: they do)
	const char* first;	// SP, the player: his first saber's name as it was last looked at (G_FourArmsTwoSabers)
} fourArms_t;

static fourArms_t g_fourArms[MAX_GENTITIES];

qboolean G_FourArmsModel(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
#ifdef SP_GAME
	return ent->playerModel >= 0 && G_AnimSetFourArms(ent->client->clientInfo.animFileIndex) ? qtrue : qfalse;
#else
	return ent->ghoul2 && BG_AnimSetFourArms(ent->localAnimIndex) ? qtrue : qfalse;
#endif
}

qboolean G_FourArmsOut(const gentity_t* ent)
{
#ifdef SP_GAME
	return ent && ent->client && ent->client->animationstyle == CS_GRIEVOUS4 ? qtrue : qfalse;
#else
	return ent && ent->client && ent->client->ps.animStyle == ANIMSTYLE_GRIEVOUS4 ? qtrue : qfalse;
#endif
}

// both sabers in his hands
static qboolean G_FourArmsArmed(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (ent->health <= 0 || ps->weapon != WP_SABER || ps->saberInFlight)
	{
		return qfalse;
	}
#ifdef SP_GAME
	return ps->dualSabers && !G_IsRidingVehicle(ent) ? qtrue : qfalse;
#else
	return ps->saberEntityNum && !ps->m_iVehicleNum && ent->client->saber[0].model[0] && ent->client->saber[1].model[0]
		? qtrue : qfalse;
#endif
}

// ... and lit
static qboolean G_FourArmsLit(const gentity_t* ent)
{
	if (!G_FourArmsArmed(ent))
	{
		return qfalse;
	}
#ifdef SP_GAME
	return ent->client->ps.saber[0].Active() && ent->client->ps.saber[1].Active() ? qtrue : qfalse;
#else
	return ent->client->ps.saberHolstered == 0 ? qtrue : qfalse;
#endif
}

static qboolean G_FourArmsAllOff(const gentity_t* ent)
{
#ifdef SP_GAME
	return ent->client->ps.saber[0].Active() || ent->client->ps.saber[1].Active() ? qfalse : qtrue;
#else
	return ent->client->ps.saberHolstered == 2 ? qtrue : qfalse;
#endif
}

static void G_FourArmsLight(gentity_t* ent)
{
#ifdef SP_GAME
	if (ent->weaponModel[1] <= 0)
	{
		G_RemoveHolsterModels(ent);
		WP_SaberAddG2SaberModels(ent, 1);
	}
	ent->client->ps.SaberActivate(); // (its sound: the cgame, with the first of the blade)
#else
	if (ent->client->ps.saberHolstered)
	{
		G_Sound(ent, CHAN_WEAPON, ent->client->saber[0].soundOn);
		G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
	}
	ent->client->ps.saberHolstered = 0;
#endif
}

// his fists up, both sabers on his belt
static qboolean G_FourArmsSheathed(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (ent->health <= 0 || ps->saberInFlight || ps->weapon != WP_MELEE && ps->weapon != WP_NONE || ent->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
#ifdef SP_GAME
	return ps->weapons[WP_SABER] && ps->dualSabers && !G_IsRidingVehicle(ent) && !(ent->flags & FL_LOCK_PLAYER_WEAPONS) ? qtrue : qfalse;
#else
	return ps->saberEntityNum && !ps->m_iVehicleNum && BG_HasWeapon(ps->stats, WP_SABER) && !(ent->flags & FL_LOCK_PLAYER_WEAPONS)
		&& ent->client->saber[0].model[0] && ent->client->saber[1].model[0] ? qtrue : qfalse;
#endif
}

// four arms stay open: both sabers his, in his hands or on his belt, lit or not
static qboolean G_FourArmsStay(const gentity_t* ent)
{
	return G_FourArmsArmed(ent) || G_FourArmsSheathed(ent) ? qtrue : qfalse;
}

// ... into his hands, not lit
static void G_FourArmsDraw(gentity_t* ent)
{
	playerState_t* ps = &ent->client->ps;

#ifdef SP_GAME
	CG_ChangeWeapon(WP_SABER);
	G_RemoveWeaponModels(ent);
	G_RemoveHolsterModels(ent);
	ps->weapon = WP_SABER;
	ps->weaponstate = WEAPON_READY;
	ps->SaberDeactivate();
	ps->SetSaberLength(0.0f);
	WP_SaberAddG2SaberModels(ent, -1);
	g_fourArms[ent->s.number].drawTime = level.time;
	gi.cvar_set("cg_thirdperson", "1");
#else
	ps->weapon = WP_SABER;
	ps->weaponstate = WEAPON_READY;
	ps->saberHolstered = 2;
	G_ScriptWeaponSwitch(ent, WP_SABER);
#endif
}

#ifdef SP_GAME
// his next move (ClientThink_real), until it asks for the sabers his entrance drew
void G_FourArmsCmd(const gentity_t* ent, usercmd_t* ucmd)
{
	fourArms_t* state = &g_fourArms[ent->s.number];

	if (!state->drawTime)
	{
		return;
	}
	if (ucmd->weapon == WP_SABER || level.time < state->drawTime || level.time - state->drawTime > FOURARMS_DRAW_TIME)
	{
		state->drawTime = 0;
		return;
	}
	ucmd->weapon = WP_SABER;
}
#endif

// nothing on his body that has to run to its end, no fight for a blade, not on the floor
static qboolean G_FourArmsFree(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;

	if (ps->weaponTime > 0 || ps->saberLockTime >= level.time || ps->SHR_torsoAnimTimer > 0 || ps->SHR_legsAnimTimer > 0)
	{
		return qfalse;
	}
#ifndef SP_GAME
	if (ps->forceHandExtend != HANDEXTEND_NONE)
	{
		return qfalse;
	}
#endif
	return PM_InKnockDown(ps) ? qfalse : qtrue;
}

static void G_FourArmsAnim(gentity_t* ent, const int parts, const int anim, const int flags)
{
#ifdef SP_GAME
	NPC_SetAnim(ent, parts, anim, flags, SETANIM_BLEND_DEFAULT);
#else
	G_SetAnim(ent, NULL, parts, anim, flags, 0);
#endif
}

// ----------------------------------------------------------------------------------------------------------------------
// the hilts in his rear hands
// ----------------------------------------------------------------------------------------------------------------------
#ifdef SP_GAME
static int G_FourArmsHandBolt(gentity_t* ent, const int saberNum)
{
	return gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], saberNum ? "*l_hand_b" : "*r_hand_b");
}

// the model that hangs on this bolt of his, -1: none
static int G_FourArmsHiltAt(gentity_t* ent, const int bolt)
{
	const int link = ent->playerModel << MODEL_SHIFT | bolt << BOLT_SHIFT;
	for (int i = 0; i < ent->ghoul2.size(); i++)
	{
		if (i != ent->playerModel && ent->ghoul2[i].mModelindex != -1 && ent->ghoul2[i].mModelBoltLink == link)
		{
			return i;
		}
	}
	return -1;
}

// The model index of the hilt in his rear right (0) or left (1) hand, -1: none there. Found by the bolt it hangs on: so
// nothing about it has to be saved, a loaded game has it with the rest of his models.
int G_FourArmsHilt(gentity_t* ent, const int saberNum)
{
	if (!ent || !ent->client || ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size() || !G_FourArmsModel(ent))
	{
		return -1;
	}
	const int bolt = G_FourArmsHandBolt(ent, saberNum);
	return bolt < 0 ? -1 : G_FourArmsHiltAt(ent, bolt);
}

// one more hilt like his first (0) or second (1) saber's, on this bolt of his model; -1: none
static int G_FourArmsAddHilt(gentity_t* ent, const int saberNum, const int bolt)
{
	const saberInfo_t* saber = &ent->client->ps.saber[saberNum];
	const int model_index = bolt >= 0 && saber->model && saber->model[0] ? G_ModelIndex(saber->model) : 0;
	if (!model_index)
	{
		return -1;
	}
	const int hilt = gi.G2API_InitGhoul2Model(ent->ghoul2, saber->model, model_index, NULL_HANDLE, NULL_HANDLE, 0, 0);
	if (hilt == -1)
	{
		return -1;
	}
	gi.G2API_AttachG2Model(&ent->ghoul2[hilt], &ent->ghoul2[ent->playerModel], bolt, ent->playerModel);
	if (saber->skin)
	{
		const int skin = gi.RE_RegisterSkin(saber->skin);
		if (skin > 0)
		{
			gi.G2API_SetSkin(&ent->ghoul2[hilt], G_SkinIndex(saber->skin), skin);
		}
	}
	return hilt;
}

// The sabers of his rear hands while all four hang on his belt with the arms still out: at the back of the hips (the other
// two hang on their sides: wp_saber.c WP_SaberAddHolsteredG2SaberModels, turned the same way)
static void G_FourArmsBelt(gentity_t* ent, const qboolean want)
{
	for (int s = 0; s < 2; s++)
	{
		const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], s ? "*hip_bl" : "*hip_br");
		if (bolt < 0)
		{
			continue;
		}
		const int have = G_FourArmsHiltAt(ent, bolt);
		if (!want)
		{
			if (have > 0)
			{
				gi.G2API_RemoveGhoul2Model(ent->ghoul2, have);
			}
			continue;
		}
		const int hilt = have < 0 ? G_FourArmsAddHilt(ent, s, bolt) : -1;
		if (hilt > 0)
		{
			const vec3_t g2_angles = { 180.0f, 180.0f, 0.0f };
			const vec3_t off = { s ? MD_FOUR_ARM_BELT_OUT : -MD_FOUR_ARM_BELT_OUT, MD_FOUR_ARM_BELT_BACK, -MD_FOUR_ARM_BELT_DOWN };
			vec3_t axis[3] = {};
			mdxaBone_t matrix{};

			AnglesToAxis(g2_angles, axis);
			for (int i = 0; i < 3; i++)
			{
				matrix.matrix[i][0] = axis[0][i];
				matrix.matrix[i][1] = axis[1][i];
				matrix.matrix[i][2] = axis[2][i];
				matrix.matrix[i][3] = off[i];
			}
			gi.G2API_SetBoneAnglesMatrix(&ent->ghoul2[hilt], "ModView internal default", matrix, BONE_ANGLES_PREMULT, nullptr, 0, 0);
		}
	}
}

static void G_FourArmsHilts(gentity_t* ent, const qboolean want)
{
	for (int s = 0; s < 2; s++)
	{
		const int have = G_FourArmsHilt(ent, s);

		if (!want)
		{
			if (have > 0)
			{
				gi.G2API_RemoveGhoul2Model(ent->ghoul2, have);
			}
			continue;
		}
		if (have < 0)
		{
			G_FourArmsAddHilt(ent, s, G_FourArmsHandBolt(ent, s));
		}
	}
}
#else
// (the server's hilts, for the blades' places: w_saber.c)
static void G_FourArmsHilts(gentity_t* ent, const qboolean want)
{
	for (int s = 0; s < MAX_SABERS; s++)
	{
		const int slot = FOURARMS_HILT_SLOT + s;
		const qboolean have = trap->G2API_HasGhoul2ModelOnIndex(&ent->ghoul2, slot);

		if (!want || !ent->client->weaponGhoul2[s])
		{
			if (have)
			{
				trap->G2API_RemoveGhoul2Model(&ent->ghoul2, slot);
			}
			continue;
		}
		if (!have)
		{
			const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, s ? "*l_hand_b" : "*r_hand_b");
			if (bolt >= 0)
			{
				trap->G2API_CopySpecificGhoul2Model(ent->client->weaponGhoul2[s], 0, ent->ghoul2, slot);
				trap->G2API_SetBoltInfo(ent->ghoul2, slot, bolt);
			}
		}
	}
}

// his sabers' models are made anew (G_SaberModelSetup): so are the rear ones, with the next think
void G_FourArmsDropHilts(gentity_t* ent)
{
	if (G_FourArmsModel(ent))
	{
		G_FourArmsHilts(ent, qfalse);
	}
}

// The model whose blade 0 is this blade of his (w_saber.c): the rear hand's hilt for the second one, -1: none
int G_FourArmsHiltSlot(const gentity_t* ent, const int saberNum, const int bladeNum)
{
	const int slot = FOURARMS_HILT_SLOT + saberNum;

	return bladeNum == 1 && ent->client->saber[saberNum].saberFlags & SFL_FOUR_ARMS
		&& trap->G2API_HasGhoul2ModelOnIndex((void*)&ent->ghoul2, slot) ? slot : -1;
}
#endif

// ----------------------------------------------------------------------------------------------------------------------
// from two arms to four and back
// ----------------------------------------------------------------------------------------------------------------------
static void G_FourArmsSwitch(gentity_t* ent, const qboolean four, const qboolean play)
{
	gclient_t* client = ent->client;

#ifdef SP_GAME
	const int was = client->clientInfo.animFileIndex;
	client->animationstyle = four ? CS_GRIEVOUS4 : CS_GRIEVOUS;
	if (ent->s.number == 0)
	{
		client->parsedAnimationStyle = CS_GRIEVOUS; // (the player: his own choice from now on)
	}
	G_SyncAnimStyleSet(ent);
	const int now = client->clientInfo.animFileIndex;
	const int legs = client->ps.legsAnim, torso = client->ps.torsoAnim;
	if (now != was && ent->health > 0)
	{// the anims that run have other frames in the other table (the step he is in goes on with the blend)
		const animation_t* old_anims = level.knownAnimFileSets[was].animations;
		const animation_t* new_anims = level.knownAnimFileSets[now].animations;
		if (legs >= 0 && legs < MAX_ANIMATIONS && old_anims[legs].firstFrame != new_anims[legs].firstFrame)
		{
			G_FourArmsAnim(ent, SETANIM_LEGS, legs, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART);
		}
		if (!play && torso >= 0 && torso < MAX_ANIMATIONS && old_anims[torso].firstFrame != new_anims[torso].firstFrame)
		{
			G_FourArmsAnim(ent, SETANIM_TORSO, torso, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART);
		}
	}
	if (play && !four)
	{
		G_SoundIndexOnEnt(ent, CHAN_WEAPON, client->ps.saber[0].soundOff);
	}
#else
	client->ps.animStyle = four ? ANIMSTYLE_GRIEVOUS4 : ANIMSTYLE_GRIEVOUS;
	// (the server's own model; the clients see it by the style: cg_players.c CG_OtherAnimTable)
	if (BG_FourArmAnimDiffers(client->ps.legsAnim))
	{
		client->legsAnimExecute = -1;
	}
	if (BG_FourArmAnimDiffers(client->ps.torsoAnim))
	{
		client->torsoAnimExecute = -1;
	}
	if (play)
	{
		G_Sound(ent, CHAN_AUTO, four ? client->saber[0].soundOn : client->saber[0].soundOff);
	}
#endif
	if (play)
	{
		G_FourArmsAnim(ent, SETANIM_TORSO, four ? BOTH_GRIEV4_OPEN : BOTH_GRIEV4_CLOSE,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
}

#ifdef SP_GAME
// a loaded game had them out (ClientSpawn)
void G_FourArmsReopen(gentity_t* ent)
{
	if (G_FourArmsModel(ent) && !G_FourArmsOut(ent) && G_FourArmsStay(ent))
	{
		G_FourArmsSwitch(ent, qtrue, qfalse);
	}
}
#endif

// Does this one open his arms himself? The NPC files' CS_GRIEVOUS4, and bots
static qboolean G_FourArmsOwnWill(const gentity_t* ent, int* wait)
{
	*wait = FOURARMS_NPC_WAIT;
#ifdef SP_GAME
	return !in_camera && ent->client->parsedAnimationStyle == CS_GRIEVOUS4 ? qtrue : qfalse;
#else
	if (ent->s.eType == ET_NPC)
	{
		return !in_camera && ent->client->fourArmsNPC ? qtrue : qfalse;
	}
	if (ent->r.svFlags & SVF_BOT)
	{
		*wait = FOURARMS_BOT_WAIT + Q_irand(0, FOURARMS_BOT_WAIT);
		return qtrue;
	}
	return qfalse;
#endif
}

// one of the NPC files' CS_GRIEVOUS4 in a mission's scene: he has his four arms out in it from the start (Utapau)
static qboolean G_FourArmsScene(const gentity_t* ent)
{
#ifdef SP_GAME
	return in_camera && ent->s.number && ent->client->parsedAnimationStyle == CS_GRIEVOUS4 ? qtrue : qfalse;
#else
	return in_camera && ent->s.eType == ET_NPC && ent->client->fourArmsNPC ? qtrue : qfalse;
#endif
}

// every game frame, for everyone (G_RunFrame)
void G_FourArmsThink(gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return;
	}
	gclient_t* client = ent->client;
	fourArms_t* state = &g_fourArms[ent->s.number];

	if (!G_FourArmsModel(ent))
	{// another model now
		if (client->SHR_saber[0].saberFlags & SFL_FOUR_ARMS || client->SHR_saber[1].saberFlags & SFL_FOUR_ARMS)
		{
			BG_FourArmSabers(client->SHR_saber, qfalse, qtrue);
		}
		if (G_FourArmsOut(ent))
		{
#ifdef SP_GAME
			client->animationstyle = CS_GRIEVOUS;
#else
			client->ps.animStyle = ANIMSTYLE_GRIEVOUS;
#endif
		}
		memset(state, 0, sizeof *state);
		return;
	}

#ifdef SP_GAME
	if (ent->s.number == 0 && client->ps.weapons[WP_SABER] && state->first != client->ps.saber[0].name && !client->ps.saberInFlight)
	{// he got the model or another saber (each one read from its file has a name of its own)
		G_FourArmsTwoSabers(ent);
		state->first = client->ps.saber[0].name;
	}
#endif

	// his entrance
	if (state->introTime)
	{
		if (!G_FourArmsArmed(ent) || client->ps.torsoAnim != BOTH_GRIEV4_INTRO || state->introTime > level.time)
		{
			state->introTime = 0; // cut short
		}
		else if (level.time - state->introTime >= FOURARMS_INTRO_LIGHT)
		{
			state->introTime = 0;
			G_FourArmsLight(ent);
		}
	}

	const qboolean lit = G_FourArmsLit(ent);
	if (G_FourArmsOut(ent))
	{
		if (!G_FourArmsStay(ent) && !state->introTime)
		{
			G_FourArmsSwitch(ent, qfalse, qfalse);
		}
	}
	else if (G_FourArmsScene(ent) && G_FourArmsStay(ent))
	{
		G_FourArmsSwitch(ent, qtrue, qfalse);
	}
	else if (!lit)
	{
		state->openTime = 0;
	}
	else
	{
		int wait = 0;
		if (G_FourArmsOwnWill(ent, &wait))
		{
			if (!state->openTime || state->openTime > level.time + 2 * FOURARMS_BOT_WAIT)
			{
				state->openTime = level.time + wait;
			}
			else if (level.time >= state->openTime && G_FourArmsFree(ent))
			{
				G_FourArmsSwitch(ent, qtrue, qtrue);
			}
		}
	}

	if (state->keyTime)
	{
		if (!lit || state->keyTime > level.time || level.time - state->keyTime > FOURARMS_KEY_TIME)
		{
			state->keyTime = 0;
		}
		else if (G_FourArmsFree(ent))
		{
			state->keyTime = 0;
			G_FourArmsSwitch(ent, G_FourArmsOut(ent) ? qfalse : qtrue, qtrue);
		}
		else if (client->ps.weaponstate == WEAPON_FIRING || PM_InKnockDown(&client->ps))
		{
			state->keyTime = level.time; // a swing, or he is down: when that is over, however long it takes
		}
	}

	const qboolean out = G_FourArmsOut(ent);
	BG_FourArmSabers(client->SHR_saber, out, qfalse);
	// (closing: the hilts stay in the rear hands until these lie in the front ones, their blades are gone by then)
	G_FourArmsHilts(ent, client->ps.weapon == WP_SABER && (out || client->SHR_saber[0].saberFlags & SFL_FOUR_ARMS
		|| client->ps.torsoAnim == BOTH_GRIEV4_CLOSE) ? qtrue : qfalse);
#ifdef SP_GAME
	G_FourArmsBelt(ent, out && client->ps.weapon != WP_SABER && client->ps.weapons[WP_SABER] ? qtrue : qfalse); // (MP: cg_players.c CG_SaberHolstersSP)
#endif
}

// The saber style key (SP Svcmd_SaberAttackCycle_f, MP Cmd_SaberAttackCycle_f). qtrue: it was for him
qboolean G_FourArmsStyleKey(gentity_t* ent)
{
	if (!G_FourArmsModel(ent) || ent->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}
	// on a vehicle: nothing (2026-12-26). It put out the second saber there, and he came off it with one blade
#ifdef SP_GAME
	if (G_IsRidingVehicle(ent))
#else
	if (ent->client->ps.m_iVehicleNum)
#endif
	{
		return qtrue;
	}
	if (!G_FourArmsArmed(ent))
	{
		return ent->client->ps.saberInFlight || ent->health <= 0 ? qtrue : qfalse; // (one saber left: as anybody's)
	}
	if (!G_FourArmsLit(ent))
	{
		if (!g_fourArms[ent->s.number].introTime)
		{
			G_FourArmsLight(ent); // both of them
		}
		return qtrue;
	}
#ifndef SP_GAME
	if (ent->r.svFlags & SVF_BOT)
	{
		return qtrue; // (ai_main.c presses it for the staff or the second saber; he opens his arms by his own will)
	}
#endif
	g_fourArms[ent->s.number].keyTime = level.time;
	return qtrue;
}

// His own taunts (G_SetTauntAnim): the entrance with two arms and the sabers off, two with four arms (these light the sabers
// first). The gloat and the two-armed flourish are the ones for two sabers (2026-12-27: they were the single saber's, which
// every fighter without the Force gets; the gloat's frames are his own, NAME_GRIEV and NAME_GRIEV4).
// taunt: 0 the taunt, 3 the flourish, 4 the gloat (tauntTypes_t). qtrue: he has one for it (play: and does it now)
qboolean G_FourArmsTaunt(gentity_t* ent, const int taunt, const qboolean play)
{
	if (!G_FourArmsModel(ent))
	{
		return qfalse;
	}
	const qboolean out = G_FourArmsOut(ent);
	const qboolean sheathed = (taunt == 0 || (taunt == 3 || taunt == 4) && out) && G_FourArmsSheathed(ent) ? qtrue : qfalse;
	if (!sheathed && !G_FourArmsArmed(ent))
	{
		return qfalse;
	}
	const qboolean moving = PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim) ? qtrue : qfalse;
	const int parts = moving ? SETANIM_TORSO : SETANIM_BOTH;

	if (!out && (sheathed || taunt == 0 && G_FourArmsAllOff(ent)))
	{
		if (!play)
		{
			return qtrue;
		}
		if (sheathed)
		{
			G_FourArmsDraw(ent);
		}
		G_FourArmsSwitch(ent, qtrue, qfalse);
		g_fourArms[ent->s.number].introTime = level.time;
		G_FourArmsAnim(ent, parts, BOTH_GRIEV4_INTRO, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		return qtrue;
	}
	if (!g_fourArms[ent->s.number].introTime && (taunt == 0 && out || taunt == 3 || taunt == 4))
	{
		if (!play)
		{
			return qtrue;
		}
		if (sheathed)
		{
			G_FourArmsDraw(ent);
		}
		if (!G_FourArmsLit(ent))
		{
			G_FourArmsLight(ent);
		}
		G_FourArmsAnim(ent, parts, taunt == 4 ? BOTH_VICTORY_DUAL : !out ? BOTH_SHOWOFF_DUAL
			: taunt == 0 ? BOTH_DUAL_TAUNT_GRIEV4 : BOTH_SHOWOFF_DUAL_GRIEV4,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		return qtrue;
	}
	return qfalse;
}

// ----------------------------------------------------------------------------------------------------------------------
// a saber in each hand, always: no single one, no staff
// ----------------------------------------------------------------------------------------------------------------------
static qboolean G_FourArmsWrongSaber(const saberInfo_t* saber)
{
	return !saber->model || !saber->model[0] || saber->saberFlags & SFL_TWO_HANDED
		|| saber->numBlades > 1 && !(saber->saberFlags & SFL_FOUR_ARMS) ? qtrue : qfalse;
}

/*
-------------------------
The held spin attack with four sabers (md_fourarmspin.h, bg_pmove.c PM_FourArmSpin)
-------------------------
*/
// He spins - or still holds both buttons after his Force was used up: nothing gives him any before he lets go
// (WP_ForcePowerRegenerate: not the time, not the bonus for a hit), so it has an end and never starts again by itself
qboolean G_FourArmSpinHeld(const gentity_t* ent)
{
	const playerState_t* ps = &ent->client->ps;
#ifdef SP_GAME
	const int buttons = ent->client->usercmd.buttons;
	const qboolean four = ent->client->animationstyle == CS_GRIEVOUS4 ? qtrue : qfalse;
#else
	const int buttons = ent->client->pers.cmd.buttons;
	const qboolean four = ps->animStyle == ANIMSTYLE_GRIEVOUS4 ? qtrue : qfalse;
#endif

	return ps->torsoAnim == BOTH_GRIEV4_SPIN_START || ps->torsoAnim == BOTH_GRIEV4_SPIN
		|| four && ps->weapon == WP_SABER && buttons & BUTTON_ATTACK && buttons & BUTTON_ALT_ATTACK ? qtrue : qfalse;
}

// G_RunFrame, a player: a point of the Force every MD_SPIN_FORCE_RATE ms
void G_FourArmSpinForce(gentity_t* ent)
{
	if (ent->client->ps.torsoAnim != BOTH_GRIEV4_SPIN_START && ent->client->ps.torsoAnim != BOTH_GRIEV4_SPIN
		|| ent->client->sprintDebReduce > level.time)
	{
		return;
	}
	ent->client->sprintDebReduce = level.time + MD_SPIN_FORCE_RATE; // (he does not sprint meanwhile)
#ifdef SP_GAME
	WP_ForcePowerDrain(ent, FP_SABER_OFFENSE, 1);
#else
	WP_ForcePowerDrain(&ent->client->ps, FP_SABER_OFFENSE, 1);
#endif
}

// what comes along dir does not get through the sabers that whirl in front of him
qboolean G_FourArmSpinGuards(const gentity_t* ent, const vec3_t dir)
{
	vec3_t yaw = { 0 }, forward = { 0 }, flat = { 0 };

	if (!ent || !ent->client || ent->client->ps.torsoAnim != BOTH_GRIEV4_SPIN || ent->health <= 0)
	{
		return qfalse;
	}
	yaw[YAW] = ent->client->ps.viewangles[YAW];
	AngleVectors(yaw, forward, NULL, NULL);
	VectorSet(flat, dir[0], dir[1], 0.0f);
	return VectorNormalize(flat) > 0.0f && DotProduct(flat, forward) < -MD_SPIN_GUARD_DOT ? qtrue : qfalse;
}

// G_MissileImpact: a bolt from in front of him goes back, not what blows up
qboolean G_FourArmSpinTurnsBolt(const gentity_t* ent, const gentity_t* missile)
{
	return !missile->splashDamage && !missile->splashRadius && !(missile->dflags & DAMAGE_HEAVY_WEAP_CLASS)
		&& missile->s.weapon != WP_SABER && missile->s.weapon != WP_NOGHRI_STICK
		&& (!missile->classname || Q_stricmp(missile->classname, "stun"))
		&& G_FourArmSpinGuards(ent, missile->s.pos.trDelta) ? qtrue : qfalse;
}

// G_Damage: a blade from in front of him meets his
qboolean G_FourArmSpinBlocksSaber(gentity_t* ent, const gentity_t* attacker, const vec3_t point, const int mod)
{
	static int nextClash[MAX_GENTITIES];
	vec3_t dir = { 0 };

	if (mod != MOD_SABER || !ent || !ent->client || !attacker || !attacker->client || attacker == ent)
	{
		return qfalse;
	}
	VectorSubtract(ent->SHR_currentOrigin, attacker->SHR_currentOrigin, dir);
	if (!G_FourArmSpinGuards(ent, dir))
	{
		return qfalse;
	}
	if (point && (nextClash[ent->s.number] <= level.time || nextClash[ent->s.number] > level.time + 200))
	{
		nextClash[ent->s.number] = level.time + 200;
#ifdef SP_GAME
		VectorScale(dir, -1.0f, dir);
		VectorNormalize(dir);
		G_PlayEffect(g_SerenityJediEngineMode->integer == 2 ? "saber/saber_block_AMD"
			: g_SerenityJediEngineMode->integer ? "saber/saber_block_MD" : "saber/saber_block", point, dir);
		G_Sound(ent, G_SoundIndex(va("sound/weapons/saber/saberblock%d.mp3", Q_irand(1, 90))));
#else
		vec3_t at;
		VectorCopy(point, at);
		gentity_t* te = G_TempEntity(at, EV_SABER_BLOCK);
		VectorCopy(at, te->s.origin);
		VectorScale(dir, -1.0f, te->s.angles);
		VectorNormalize(te->s.angles);
		te->s.eventParm = 1;
		te->s.weapon = 0; // saberNum
		te->s.legsAnim = 0; // bladeNum
#endif
	}
	return qtrue;
}

#ifdef SP_GAME
// the player's, when he gets the model or other sabers (a saber lost in a fight stays lost)
void G_FourArmsTwoSabers(gentity_t* ent)
{
	if (!G_FourArmsModel(ent) || ent->client->ps.saberInFlight)
	{
		return;
	}
	saberInfo_t* sabers = ent->client->ps.saber;

	if (G_FourArmsWrongSaber(&sabers[0]))
	{
		const saber_colors_t color = sabers[0].blade[0].color;
		WP_SetSaber(ent, 0, FOURARMS_SABER);
		sabers[0].blade[0].color = color;
	}
	if (!ent->client->ps.dualSabers || G_FourArmsWrongSaber(&sabers[1]))
	{
		WP_SetSaber(ent, 1, sabers[0].name && sabers[0].name[0] ? sabers[0].name : FOURARMS_SABER);
		sabers[1].blade[0].color = sabers[0].blade[0].color == SABER_GREEN ? SABER_BLUE : SABER_GREEN;
	}
}
#else
// A saber of the player's userinfo: name is changed to one he can have. first: the name of his first saber (for the
// second). qtrue: it was changed
qboolean G_FourArmsSaberName(const int saberNum, const char* first, char* name, const int size)
{
	saberInfo_t saber = { 0 };

	if (name[0] && Q_stricmp(name, "none") && Q_stricmp(name, "remove") && WP_SaberParseParms(name, &saber)
		&& !G_FourArmsWrongSaber(&saber))
	{
		return qfalse;
	}
	Q_strncpyz(name, saberNum && first && first[0] && Q_stricmp(first, "none") ? first : FOURARMS_SABER, size);
	return qtrue;
}
#endif
