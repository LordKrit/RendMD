/*
===========================================================================
Pazaak - singleplayer game module side

The match itself runs in the UI (ui_pazaak.cpp) against the AI, the world is paused
meanwhile. This file starts it and settles it. Everyone at the match first sits down to meditate
(BOTH_MEDITATE), facing the opponent, and is invulnerable until it is over, then stands up again.

The Play Pazaak key ("pazaak") does one of two things, depending on what is in the crosshair:
1. nobody: a match against a nameless AI.
2. an NPC: he is challenged. If he is close enough (PZK_CHALLENGE_RANGE, "too far away" otherwise),
   not hostile and not busy fighting, he accepts, sits down with you and is the opponent on the
   board: really the AI plays with his name, he only sits there (his AI rests meanwhile, NPC.cpp).
   An NPC who can't sit (a droid, an animal) still lends his name to the AI.
- "pazaak_result": sent back by the UI when the match is over
No match during a cutscene (camera, a script holding the player, a video): "Pazaak is unavailable".

Scripts (ICARUS, see Q3_Interface.cpp and PAZAAK_SCRIPTING.txt):
- SET_PAZAAK_PLAY "<targetname>": a match between the player and that NPC (he sits down too, no distance
  rule), or with the AI under that name if no entity has it ("" or "AI": a nameless AI)
- SET_PAZAAK_WAGER "<credits>": the wager of the next SET_PAZAAK_PLAY match (taken from PERS_CREDITS)
- SET_PAZAAK_ALLOWED "true" / "false": whether the player's Play Pazaak key works (g_pazaakAllowed)
- SET_PAZAAK_END "<script>": the script the entity that set it runs when the next match is over (once;
  "NULL" clears it); pazaak_result is already set then
- when a match is over: the global float "pazaak_result" (if the script declared it) becomes
  1 = the player won, 2 = the opponent won, 0 = called off, then the signal "pazaak_done" is set

Challenges before a map's own scripts (PZK_CHALLENGE_FILE, e.g. the bar of ns_streets): when a listed script is
about to start, it is held back, once per map load, and
the UI asks "challenge him to a pazaak match? Yes / No" (cinematic bars, the game paused, the cursor on:
ui_pazaak.cpp "uipzk_challenge"). The answer comes back as "pazaak_challenge 1/0":
- No: the held script runs as normal
- Yes: a bar match: the player stands (BOTH_STAND1IDLE1, no meditating), the opponent stays as he is (his AI
  rests), the sound is not muted; when it is over the held script runs
Two ways a script starts, two ways to hold it:
- RunScript (a trigger's or an entity's own script; G_Pazaak_InterceptScript from Q3_Interface.cpp): it is
  not run, and run later (as SET_PAZAAK_END after a match)
- an ICARUS run( ) inside a running script (G_Pazaak_HoldRun from icarus/Sequencer.cpp CheckRun): the sequencer
  waits on the signal "pazaak_challenge" in front of the run, which is given after the answer (or the match),
  so the script goes on exactly there (e.g. after Kyle's line, before the patrons answer)
g_pazaakScriptLog 1 prints every script that starts, to find the name of the one to list.
===========================================================================
*/

#include "game/shr_names.h"

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_pazaak.h"
#include "game/b_local.h"
#include "game/Q3_Interface.h"
#include "icarus/IcarusImplementation.h"
#else
#include "ui/pazaak_core.h"
#include "game/g_pazaak.h"

#define PZK_CHALLENGE_TIME	20000
#endif

#define PZK_LOOK_RANGE		2048	// who is in the crosshair (further away: nobody, the AI)
#define PZK_CHALLENGE_RANGE	256		// an NPC must be this close to be challenged
#ifndef SP_GAME
#define PZK_ACCEPT_RANGE	384		// and still this close when the challenge is accepted
#endif
#define PZK_SIT_TIME	1500	// time to sit down before the board opens, if the anim does not tell
#define PZK_ENEMY_RANGE	1024	// no match while an enemy who is after the player is this close (and in his PVS)

#ifdef SP_GAME
static int pzkWager = 0;            // credits taken for the running match
static int pzkOpponent = -1;        // NPC entity number
static qboolean pzkRunning = qfalse;
static int pzkStartAt = 0;          // time the board opens (0 = open, or nothing pending)
static char pzkName[64];
static qboolean pzkHadGod = qfalse; // the player had god mode before the match
static qboolean pzkNPCSits = qfalse;     // the opponent NPC sits at the match
static qboolean pzkNPCHadGod = qfalse;   // he had god mode before it
static int pzkScriptWager = 0;      // SET_PAZAAK_WAGER: the wager of the next SET_PAZAAK_PLAY match
static int pzkEndScriptEnt = -1;    // SET_PAZAAK_END: who runs pzkEndScript when the next match is over (-1 = nobody)
static char pzkEndScript[MAX_QPATH];

static cvar_t* g_pazaakAllowed;     // SET_PAZAAK_ALLOWED: 0 = the Play Pazaak key does nothing (saved with the game)

// Not in the movie missions (2026-11-09, DH): the Play Pazaak key, the Shop Menu key and the talk question (the NPC use
// icon) work everywhere except MovieDuels' own movie missions, which are all md_* maps (the JKA / JKO campaign maps, the
// duel_* maps and the rest keep them). Scripted matches (SET_PAZAAK_PLAY) and the bar challenges are left alone: a map's
// own script asked for them.
static qboolean pzkCampaignMap = qfalse; // level.mapname is not an md_* map (set in G_Pazaak_Init)
static const char pzkNotCampaign[] = "Only available in campaign mode.";

static qboolean Pzk_IsCampaignMap(const char* map)
{
	return Q_stricmpn(map, "md_", 3) ? qtrue : qfalse;
}

// Challenges before a map's own scripts (see the top of the file)
#define PZK_CHALLENGE_FILE	"ext_data/MD_pazaak_challenges.dat"
#define PZK_MAX_CHALLENGES	16
#define PZK_BAR_RANGE		384	// "*": the opponent is the NPC nearest the player within this

struct pzkChallenge_t
{
	char script[MAX_QPATH];   // without "scripts/" and the extension
	char opponent[64];        // targetname, or "*": the NPC nearest the player
	int wager;
	qboolean asked;           // once per map load
};

static pzkChallenge_t pzkChallenges[PZK_MAX_CHALLENGES];
static int pzkNumChallenges = 0;
static char pzkChallengeMap[MAX_QPATH];  // the map the list was read for ("" = read it again)
static int pzkPendingEnt = -1;           // the held script's entity (-1 = no question open)
static char pzkPendingScript[MAX_QPATH];
static int pzkPendingOpponent = -1;
static int pzkPendingWager = 0;
static qboolean pzkScriptBypass = qfalse; // running the held script ourselves
static qboolean pzkBarMode = qfalse;      // the running match is a bar match (standing, sound on)
static qboolean pzkPendingSignal = qfalse; // the question holds an ICARUS run( ) (answered with the signal)
static qboolean pzkSignalAfterMatch = qfalse; // give the signal when the running match is over
#define PZK_HOLD_SIGNAL	"pazaak_challenge"
static cvar_t* g_pazaakScriptLog;         // 1: print every script that starts

static void Pzk_RunHeldScript(int entNum, const char* script);
// the shop (2026-11-01, at the end of the file)
static void G_Shop_Init();
#else
#define PZK_BOT_FIGHT_RANGE	1024	// a bot fighting someone else this close turns a challenge down
extern qboolean G_BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);

static pzkGame_t pzkGames[MAX_CLIENTS];
static int pzkClientGame[MAX_CLIENTS];      // game index + 1, 0 = not playing
static int pzkClientPid[MAX_CLIENTS];       // 1 or 2
static int pzkClientHadGod[MAX_CLIENTS];    // had FL_GODMODE before the match
static int pzkChallenger[MAX_CLIENTS];      // client number + 1 of who challenged this client
static int pzkChallengeTime[MAX_CLIENTS];
static int pzkStartAt[MAX_CLIENTS];         // per game: time its board opens (0 = started)
static int pzkGameBot[MAX_CLIENTS];         // per game: client number + 1 of the bot who sits in for the AI
static int pzkBotGame[MAX_CLIENTS];         // per client: game index + 1 of the match he sits in for the AI
static int pzkBotSitAt[MAX_CLIENTS];        // per game: the bot accepted in the air (bots hop about), he sits once he lands (0 = sits)
static const char pzkNoGround[] = "You need solid ground to sit down.";

// the shop (2026-11-01, at the end of the file)
static void G_Shop_Init(void);
static void Shop_ClientGone(int clientNum);
#endif
static qboolean Shop_ClientCommand(gentity_t* ent, const char* cmd);

#ifdef SP_GAME
static qboolean Shop_AskBarChallenge(const gentity_t* npc, int wager);
static const char* Shop_BusyReason(const gentity_t* ent);

void G_Pazaak_Init(void)
{
	pzkWager = 0;
	pzkOpponent = -1;
	pzkRunning = qfalse;
	pzkStartAt = 0;
	pzkHadGod = qfalse;
	pzkNPCSits = qfalse;
	pzkNPCHadGod = qfalse;
	pzkScriptWager = 0;
	pzkEndScriptEnt = -1;
	pzkEndScript[0] = 0;
	pzkNumChallenges = 0;
	pzkChallengeMap[0] = 0;
	pzkPendingEnt = -1;
	pzkPendingScript[0] = 0;
	pzkPendingOpponent = -1;
	pzkScriptBypass = qfalse;
	pzkBarMode = qfalse;
	pzkPendingSignal = qfalse;
	pzkSignalAfterMatch = qfalse;
	g_pazaakAllowed = gi.cvar("g_pazaakAllowed", "1", CVAR_ROM | CVAR_SAVEGAME);
	g_pazaakScriptLog = gi.cvar("g_pazaakScriptLog", "0", 0);
	pzkCampaignMap = Pzk_IsCampaignMap(level.mapname);
	G_Shop_Init();
}

static void Pzk_Print(const gentity_t* ent, const char* text)
{
	gi.SendServerCommand(ent->s.number, va("print \"%s\n\"", text));
}

static void Pzk_CenterPrint(const gentity_t* ent, const char* text)
{
	gi.SendServerCommand(ent->s.number, va("cp \"%s\"", text));
}

static const char* Pzk_NPCName(const gentity_t* npc)
{
	if (npc->fullName && npc->fullName[0])
	{
		return npc->fullName;
	}
	if (npc->NPC_type && npc->NPC_type[0])
	{
		return npc->NPC_type;
	}
	return "AI";
}
#else
// the bar patrons' question (2026-12-22, at the end of the file)
static void Pzk_AskInit(void);
static void Pzk_AskClientGone(int clientNum);
static void Pzk_AskFrame(void);

void G_Pazaak_Init(void)
{
	memset(pzkGames, 0, sizeof(pzkGames));
	memset(pzkClientGame, 0, sizeof(pzkClientGame));
	memset(pzkClientPid, 0, sizeof(pzkClientPid));
	memset(pzkClientHadGod, 0, sizeof(pzkClientHadGod));
	memset(pzkChallenger, 0, sizeof(pzkChallenger));
	memset(pzkChallengeTime, 0, sizeof(pzkChallengeTime));
	memset(pzkStartAt, 0, sizeof(pzkStartAt));
	memset(pzkGameBot, 0, sizeof(pzkGameBot));
	memset(pzkBotGame, 0, sizeof(pzkBotGame));
	memset(pzkBotSitAt, 0, sizeof(pzkBotSitAt));
	G_Shop_Init();
	Pzk_AskInit();
}

// Sits at a Pazaak match: a player at his board, or a bot who sits in for the AI
qboolean G_Pazaak_IsPlaying(const int clientNum)
{
	return clientNum >= 0 && clientNum < MAX_CLIENTS && (pzkClientGame[clientNum] || pzkBotGame[clientNum]) ? qtrue : qfalse;
}

static void Pzk_Print(const int clientNum, const char* text)
{
	trap->SendServerCommand(clientNum, va("print \"%s\n\"", text));
}
static void Pzk_StandUp(gentity_t* ent);

// The bot of a match gets up and goes back to his business (the AI may go on with his name)
static void Pzk_ReleaseBot(const int index)
{
	const int bot = pzkGameBot[index] - 1;
	gentity_t* ent = NULL;

	pzkGameBot[index] = 0;
	pzkBotSitAt[index] = 0;
	if (bot < 0 || bot >= MAX_CLIENTS)
	{
		return;
	}
	pzkBotGame[bot] = 0;
	ent = &g_entities[bot];
	if (ent->inuse && ent->client)
	{
		Pzk_StandUp(ent);
	}
	pzkClientHadGod[bot] = 0;
}

static void Pzk_HostSend(pzkGame_t* g, const int pid, const char* text)
{
	const int clientNum = g->hostData[pid - 1];
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		trap->SendServerCommand(clientNum, va("pzk %s", text));
	}
}

static void Pzk_HostFinish(pzkGame_t* g, const int winnerPid)
{
	char winnerName[64] = { 0 };
	int pid = 0;

	winnerName[0] = 0;
	if (winnerPid)
	{
		Q_strncpyz(winnerName, g->players[winnerPid - 1].name, sizeof(winnerName));
	}

	for (pid = 1; pid <= 2; pid++)
	{
		const int clientNum = g->hostData[pid - 1];
		gentity_t* ent = NULL;
		if (clientNum < 0 || clientNum >= MAX_CLIENTS)
		{
			continue;
		}
		pzkClientGame[clientNum] = 0;
		pzkClientPid[clientNum] = 0;
		ent = &g_entities[clientNum];
		if (ent->inuse && ent->client)
		{
			Pzk_StandUp(ent);
			if (winnerPid)
			{
				Pzk_Print(clientNum, va("^5Pazaak:^7 %s^7 wins the match.", winnerName));
			}
			else
			{
				Pzk_Print(clientNum, "^5Pazaak:^7 the match was called off.");
			}
		}
		pzkClientHadGod[clientNum] = 0;
	}
	Pzk_ReleaseBot(g - pzkGames);
	pzkStartAt[g - pzkGames] = 0;
	g->hostData[0] = g->hostData[1] = -1;
}

static int Pzk_FreeGame(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (!pzkGames[i].inUse)
		{
			return i;
		}
	}
	return -1;
}
#endif

// A cutscene runs (camera, a script holds the player, or it is being skipped)
static qboolean Pzk_InCutscene(void)
{
#ifdef SP_GAME
	return in_camera || player_locked || g_skippingcin && g_skippingcin->integer ? qtrue : qfalse;
#else
	return in_camera || player_locked || inGameCinematic ? qtrue : qfalse;
#endif
}

// An enemy who is after the player is close by (the match would make him a sitting, invulnerable target)
static qboolean Pzk_EnemyNear(const gentity_t* ent)
{
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
#ifdef SP_GAME
	static gentity_t* list[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 };
#else
	static int list[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 };
	int i = 0, num = 0;
#endif

	for (int i = 0; i < 3; i++)
	{
		mins[i] = ent->SHR_currentOrigin[i] - PZK_ENEMY_RANGE;
		maxs[i] = ent->SHR_currentOrigin[i] + PZK_ENEMY_RANGE;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (int i = 0; i < num; i++)
	{
		const gentity_t* other = list[i];
		if (other && other != ent && other->client && other->NPC && other->health > 0 && other->enemy == ent
			&& gi.inPVS(other->currentOrigin, ent->currentOrigin))
		{
#else
	num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < num; i++)
	{
		const gentity_t* other = &g_entities[list[i]];
		if (other != ent && other->inuse && other->client && other->NPC && other->health > 0 && other->enemy == ent
			&& trap->InPVS(other->r.currentOrigin, ent->r.currentOrigin))
		{
#endif
			return qtrue;
		}
	}
	return qfalse;
		}

#ifdef SP_GAME
static const char pzkNoGround[] = "You need solid ground to sit down."; // Pzk_BusyReason; a jump doesn't close the shop
#endif

// DH: on kejim_post (Jan) and vjun1 (Kyle) nobody can be talked to for 30 seconds after the opening: the USE press that
// skips it would otherwise go straight to the pazaak / shop question. (2026-12-27) Counted from the END of the opening;
// from the map's start, as before, the opening itself used the time up (a skip runs at 100 times the speed).
#define SHOP_OPENING_WAIT	30000
#ifndef SP_GAME
extern qboolean G_MissionFastSkip(void);    // g_ICARUScb.c: a skip runs on fast behind the black screen, its camera is off
#endif
static int shopTalkWait = 0;                // ms left (0 = NPCs can be talked to)
static int shopWaitGame = 0;                // ... in the game's time
static int shopWaitReal = 0;                // ... in real time (what still runs on fast can't use the wait up)
static int shopWaitLast = 0;                // real time of the last frame
static qboolean shopOpeningMap = qfalse;    // this map has such an opening, and it isn't over yet
static qboolean shopOpeningSeen = qfalse;   // its cutscene has run

static void Shop_OpeningInit(void)
{
#ifdef SP_GAME
	const char* map = level.mapname;
	shopWaitLast = gi.Milliseconds();
#else
	char map[MAX_QPATH] = { 0 }; // (level.mapname isn't set yet here, and is "maps/<map>.bsp" in MP)
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	shopWaitLast = trap->Milliseconds();
#endif
	shopOpeningMap = !Q_stricmp(map, "kejim_post") || !Q_stricmp(map, "vjun1") ? qtrue : qfalse;
	shopOpeningSeen = qfalse;
	shopTalkWait = shopWaitGame = shopWaitReal = shopOpeningMap ? SHOP_OPENING_WAIT : 0;
}

// Every frame
static void Shop_OpeningFrame(void)
{
	int step = 0, real = 0, now = 0;
	qboolean opening = qfalse;

	if (!shopOpeningMap)
	{
		return;
	}
#ifdef SP_GAME
	now = gi.Milliseconds();
	opening = Pzk_InCutscene();
#else
	now = trap->Milliseconds();
	opening = Pzk_InCutscene() || G_MissionFastSkip() ? qtrue : qfalse;
#endif
	step = level.time - level.previousTime;
	real = now - shopWaitLast;
	shopWaitLast = now;
	if (opening)
	{
		shopOpeningSeen = qtrue;
		shopTalkWait = shopWaitGame = shopWaitReal = SHOP_OPENING_WAIT;
		return;
	}
#ifndef SP_GAME
	{
		// Not while everybody is still loading or only looks on
		int i = 0;
		while (i < MAX_CLIENTS && (!g_entities[i].inuse || !g_entities[i].client || g_entities[i].r.svFlags & SVF_BOT
			|| g_entities[i].client->pers.connected != CON_CONNECTED
			|| g_entities[i].client->sess.sessionTeam == TEAM_SPECTATOR))
		{
			i++;
		}
		if (i == MAX_CLIENTS)
		{
			return;
		}
	}
#endif
	// (at most 1 s a frame: the clock jumps after a video or a loaded game)
	shopWaitGame -= step < 0 ? 0 : step > 1000 ? 1000 : step;
	shopWaitReal -= real < 0 ? 0 : real > 1000 ? 1000 : real;
	shopTalkWait = shopWaitGame > shopWaitReal ? shopWaitGame : shopWaitReal;
	if (shopTalkWait <= 0 && shopOpeningSeen)
	{
		shopOpeningMap = qfalse; // over: later cutscenes on the map don't count
	}
}

// (2026-12-29, Jace) A revive is done: for 10 s neither the one who revived nor the one who was revived gets the shop, the
// talk question or a pazaak match. (USE, held for the revive, opened the menu at once.) SP and MP
#define PZK_REVIVE_WAIT	10000
static int pzkReviveUntil[MAX_GENTITIES];

void G_Pazaak_Revived(const gentity_t* reviver, const gentity_t* revived)
{
	if (reviver)
	{
		pzkReviveUntil[reviver->s.number] = level.time + PZK_REVIVE_WAIT;
	}
	if (revived)
	{
		pzkReviveUntil[revived->s.number] = level.time + PZK_REVIVE_WAIT;
	}
}

static qboolean Pzk_JustRevived(const gentity_t* ent)
{
	const int left = pzkReviveUntil[ent->s.number] - level.time;
	return left > 0 && left <= PZK_REVIVE_WAIT ? qtrue : qfalse; // (more than that: from before a loaded game)
}

// Why the player can't start a match now (nullptr: he can)
static const char* Pzk_BusyReason(const gentity_t * ent)
{
	const playerState_t* ps = &ent->client->ps;
#ifdef SP_GAME
	const int flags = ps->eFlags | ent->s.eFlags;
#endif

	if (Pzk_InCutscene())
	{
		return "A cutscene is playing.";
	}
	if (Pzk_JustRevived(ent))
	{
		return "Someone has only just been revived.";
	}
#ifdef SP_GAME
	if (ent->s.m_iVehicleNum || ps->m_iVehicleNum)
	{
#else
	if (level.intermissiontime)
	{
		return "The round is over.";
	}
	if (ps->duelInProgress)
	{
		return "Not during a duel.";
	}
	if (ps->m_iVehicleNum)
	{
#endif
		return "Not while riding a vehicle.";
	}
#ifdef SP_GAME
	if (flags & EF_LOCKED_TO_WEAPON || ps->viewEntity > 0 && ps->viewEntity < ENTITYNUM_WORLD)
	{
#else
	if (ps->emplacedIndex || ps->viewEntity > 0 && ps->viewEntity < ENTITYNUM_WORLD)
	{
#endif
		return "Not while controlling something else.";
	}
#ifdef SP_GAME
	if (flags & (EF_HELD_BY_RANCOR | EF_HELD_BY_WAMPA | EF_HELD_BY_SAND_CREATURE | EF_FORCE_GRIPPED | EF_FORCE_DRAINED)
		|| ps->saberLockTime > level.time || PM_InKnockDown(ps))
	{
#else
	if (ps->eFlags2 & EF2_HELD_BY_MONSTER || ps->fd.forceGripBeingGripped > level.time
		|| ps->saberLockTime > level.time || PM_InKnockDown(ps))
	{
#endif
		return "Not in the middle of a fight.";
	}
	if (ps->groundEntityNum == ENTITYNUM_NONE || ent->waterlevel >= 2)
	{
		return pzkNoGround;
	}
	if (Pzk_EnemyNear(ent))
	{
		return "Enemies are nearby.";
	}
	return NULL;
	}

#ifdef SP_GAME
// On screen, also during a cutscene camera (cgame "pzkcp")
static void Pzk_Unavailable(const gentity_t * ent, const char* reason)
{
	gi.SendServerCommand(ent->s.number, va("pzkcp \"Pazaak is unavailable at this time.\n%s\"", reason ? reason : ""));
}

static qboolean Pzk_CanPlay(const gentity_t * ent)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
		return qfalse;
	}
	return qtrue;
}
#else
// Why a bot can't sit in for the AI now (NULL: he can). Bots hop about a lot: one in the air still
// accepts, he sits down once he lands.
static const char* Pzk_BotBusy(const gentity_t * bot)
{
	const char* busy = Pzk_BusyReason(bot);
	return busy == pzkNoGround && bot->waterlevel < 2 ? NULL : busy;
}

// A bot who is fighting someone other than the challenger turns the challenge down
static qboolean Pzk_BotFighting(const gentity_t * bot, const gentity_t * challenger)
{
	const int enemy = Bot_CurrentEnemy(bot->s.number);
	const gentity_t* e = NULL;

	if (enemy < 0 || enemy >= ENTITYNUM_MAX_NORMAL || enemy == challenger->s.number)
	{
		return qfalse;
	}
	e = &g_entities[enemy];
	return e->inuse && e->health > 0 && Distance(e->r.currentOrigin, bot->r.currentOrigin) < PZK_BOT_FIGHT_RANGE
		? qtrue : qfalse;
}

static void Pzk_Unavailable(const int clientNum, const char* reason)
{
	trap->SendServerCommand(clientNum, va("cp \"Pazaak is unavailable at this time.\n%s\"", reason ? reason : ""));
}

static qboolean Pzk_CanPlay(gentity_t * ent, const qboolean tell)
{
	if (!ent || !ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED)
	{
		return qfalse;
	}
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->health <= 0
		|| ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD
		|| ent->client->ps.pm_type == PM_SPECTATOR || ent->client->tempSpectate >= level.time) // waiting to respawn
	{
		if (tell)
		{
			Pzk_Unavailable(ent->s.number, "");
		}
		return qfalse;
	}
	return qtrue;
}
#endif

// Turns to face the other one (yaw only), before sitting down: the meditate pose then holds the view
static void Pzk_Face(gentity_t * ent, const gentity_t * other)
{
	vec3_t dir = { 0 }, angles = { 0 };

	if (!other)
	{
		return;
	}
	VectorSubtract(other->SHR_currentOrigin, ent->SHR_currentOrigin, dir);
	dir[2] = 0;
	if (VectorLength(dir) < 1.0f)
	{
		return;
	}
	vectoangles(dir, angles);
	angles[PITCH] = 0;
	angles[ROLL] = 0;
#ifdef SP_GAME
	if (ent->NPC)
	{
		ent->NPC->lockedDesiredYaw = ent->NPC->desiredYaw = angles[YAW];
		ent->NPC->lockedDesiredPitch = ent->NPC->desiredPitch = 0;
	}
	SetClientViewAngle(ent, angles);
}

// Saber off, sit down to meditate (g_active.cpp holds the pose while there is no input), invulnerable.
// Returns whether he had god mode before.
static qboolean Pzk_SitDown(gentity_t * ent, const gentity_t * opponent)
{
	Pzk_Face(ent, opponent);
	if (ent->client->ps.SaberActive())
	{
		G_Sound(ent, ent->client->ps.saber[0].soundOff);
#else
	SetClientViewAngle(ent, angles);
	}

// Saber off, sit down to meditate (the meditate code of bg_pmove.c holds the pose while there is no input,
// which g_active.c makes sure of), invulnerable while playing
static void Pzk_SitDown(gentity_t * ent, const gentity_t * opponent)
{
	Pzk_Face(ent, opponent);
	if (ent->client->ps.weapon == WP_SABER && ent->client->ps.saberHolstered != 2)
	{
		G_Sound(ent, CHAN_WEAPON, ent->client->saber[0].soundOff);
#endif
		SHR_SabersOff(&ent->client->ps);
	}
	VectorClear(ent->client->ps.velocity);
	NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#ifdef SP_GAME
	const qboolean hadGod = ent->flags & FL_GODMODE ? qtrue : qfalse;
	ent->flags |= FL_GODMODE;
	return hadGod;
}

// Stand up again, no longer invulnerable
static void Pzk_StandUp(gentity_t * ent, const qboolean hadGod)
{
	if (!hadGod)
	{
		ent->flags &= ~FL_GODMODE;
	}
	if (ent->client && ent->client->ps.legsAnim == BOTH_MEDITATE && ent->health > 0)
	{
#else
	pzkClientHadGod[ent->s.number] = ent->flags & FL_GODMODE ? 1 : 0;
	ent->flags |= FL_GODMODE;
	}

// Stand up again, no longer invulnerable
static void Pzk_StandUp(gentity_t * ent)
{
	if (!pzkClientHadGod[ent->s.number])
	{
		ent->flags &= ~FL_GODMODE;
	}
	pzkClientHadGod[ent->s.number] = 0;
	if (ent->client->ps.legsAnim == BOTH_MEDITATE && ent->health > 0)
	{
#endif
		NPC_SetAnim(ent, SETANIM_BOTH, BOTH_MEDITATE_END, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

// How long the sitting down takes (the length of BOTH_MEDITATE, which then holds its last frame)
static int Pzk_SitTime(const gentity_t * ent)
{
	const int t = ent->client->ps.legsAnim == BOTH_MEDITATE ? ent->client->ps.SHR_legsAnimTimer : 0;
	return t >= 300 && t <= 4000 ? t : PZK_SIT_TIME;
}

#ifdef SP_GAME
// Whether this NPC can sit at the board: a humanoid with the meditate anim
static qboolean Pzk_NPCCanSit(const gentity_t * npc)
{
	return npc && npc->client && npc->NPC && npc->health > 0 && PM_HasAnimation(npc, BOTH_MEDITATE) ? qtrue : qfalse;
}

// The opponent NPC of the match is sitting there (NPC.cpp lets his AI rest)
qboolean G_Pazaak_IsNPCPlaying(const gentity_t * ent)
{
	return pzkRunning && (pzkNPCSits || pzkBarMode) && ent && ent->s.number == pzkOpponent ? qtrue : qfalse;
}

// npc: the opponent (his name is used; npcSits: he sits down too), or nullptr: the AI as name
static void Pzk_Start(gentity_t * player, gentity_t * npc, const int wager, const qboolean npcSits, const char* name)
{
	Q_strncpyz(pzkName, npc ? Pzk_NPCName(npc) : name && name[0] ? name : "AI", sizeof(pzkName));
	IIcarusInterface* icarus = IIcarusInterface::GetIcarus();
	if (icarus)
	{
		static_cast<CIcarus*>(icarus)->ClearSignal("pazaak_done"); // an old one nobody waited for
	}
	pzkRunning = qtrue;
	pzkOpponent = npc ? npc->s.number : -1;
	pzkWager = wager;
	pzkHadGod = Pzk_SitDown(player, npc);
	int sit = Pzk_SitTime(player);
	pzkNPCSits = npc && npcSits ? qtrue : qfalse;
	if (pzkNPCSits)
	{
		pzkNPCHadGod = Pzk_SitDown(npc, player);
		if (Pzk_SitTime(npc) > sit)
		{
			sit = Pzk_SitTime(npc);
		}
	}
	// The board opens once they sit (G_Pazaak_RunFrame): BOTH_MEDITATE is the sitting down, then it holds
	pzkStartAt = level.time + sit;
}

// Tells the scripts how it went: the global float "pazaak_result" (if declared) and the signal "pazaak_done"
static void Pzk_TellScripts(const int winner)
{
	Quake3Game()->SetDeclaredFloat("pazaak_result", static_cast<float>(winner));
	IIcarusInterface* icarus = IIcarusInterface::GetIcarus();
	if (icarus)
	{
		static_cast<CIcarus*>(icarus)->Signal("pazaak_done");
	}
}

// SET_PAZAAK_END has a script run once the match is over (after pazaak_result is set)
static void Pzk_RunEndScript()
{
	const int entNum = pzkEndScriptEnt;
	char script[MAX_QPATH] = {};

	if (entNum < 0 || !pzkEndScript[0])
	{
		return;
	}
	Q_strncpyz(script, pzkEndScript, sizeof(script));
	pzkEndScriptEnt = -1; // once: the script may set the next one
	pzkEndScript[0] = 0;
	Pzk_RunHeldScript(entNum, script);
}

// Lets a script held by G_Pazaak_HoldRun go on (its sequencer waits on PZK_HOLD_SIGNAL)
static void Pzk_ReleaseHeldRun()
{
	IIcarusInterface* icarus = IIcarusInterface::GetIcarus();
	if (icarus)
	{
		static_cast<CIcarus*>(icarus)->Signal(PZK_HOLD_SIGNAL);
	}
}

// The match is over (winner: 1 = player, 2 = opponent, 0 = called off): stand up, settle the wager
static void Pzk_Result(gentity_t * ent, const int winner)
{
	pzkRunning = qfalse;
	pzkStartAt = 0;
	if (pzkBarMode)
	{// a bar match: he only stood there
		if (!pzkHadGod)
		{
			ent->flags &= ~FL_GODMODE;
		}
		if (ent->client && ent->client->ps.legsAnim == BOTH_STAND1IDLE1)
		{
			ent->client->ps.legsAnimTimer = 0;
			ent->client->ps.torsoAnimTimer = 0;
		}
		pzkBarMode = qfalse;
	}
	else
	{
		Pzk_StandUp(ent, pzkHadGod);
	}
	pzkHadGod = qfalse;
	if (pzkNPCSits && pzkOpponent >= 0 && pzkOpponent < ENTITYNUM_WORLD)
	{
		gentity_t* npc = &g_entities[pzkOpponent];
		if (npc->inuse && npc->client)
		{
			Pzk_StandUp(npc, pzkNPCHadGod);
		}
	}
	pzkNPCSits = qfalse;
	pzkNPCHadGod = qfalse;
	if (ent->client && pzkWager > 0)
	{
		if (winner == 1)
		{
			ent->client->ps.persistant[PERS_CREDITS] += pzkWager * 2;
			Pzk_Print(ent, va("^5Pazaak:^7 you win %i credits.", pzkWager * 2));
		}
		else if (winner == 0)
		{
			ent->client->ps.persistant[PERS_CREDITS] += pzkWager; // called off: money back
		}
		else
		{
			Pzk_Print(ent, va("^5Pazaak:^7 you lose %i credits.", pzkWager));
		}
	}
	else if (winner == 1)
	{
		Pzk_Print(ent, "^5Pazaak:^7 you win the match.");
	}
	else if (winner == 2)
	{
		Pzk_Print(ent, "^5Pazaak:^7 you lose the match.");
	}
	pzkWager = 0;
	pzkOpponent = -1;
	Pzk_TellScripts(winner);
	Pzk_RunEndScript();
	if (pzkSignalAfterMatch)
	{// a bar match asked from inside a script: it goes on now
		pzkSignalAfterMatch = qfalse;
		Pzk_ReleaseHeldRun();
	}
}

// Every frame: open the board once they sit
void G_Pazaak_RunFrame(void)
{
	Shop_OpeningFrame();
	if (!pzkStartAt)
	{
		return;
	}
	if (!Pzk_CanPlay(&g_entities[0]))
	{
		// He died while sitting down: no match
		Pzk_Result(&g_entities[0], 0);
		return;
	}
	if (Pzk_InCutscene())
	{
		// A cutscene started while he sat down: no match now
		Pzk_Unavailable(&g_entities[0], "A cutscene is playing.");
		Pzk_Result(&g_entities[0], 0);
		return;
	}
	if (pzkNPCSits && (pzkOpponent < 0 || !Pzk_CanPlay(&g_entities[pzkOpponent])))
	{
		// The opponent died (or went away) while sitting down
		Pzk_Result(&g_entities[0], 0);
		return;
	}
	if (level.time >= pzkStartAt)
	{
		pzkStartAt = 0;
		gi.SendConsoleCommand(va("uipzk_start \"%s\" %i %i %i\n", pzkName, pzkOpponent, pzkWager, pzkBarMode ? 1 : 0)); // 1: no mute
	}
}

// A wager (credits taken now) and the match; qfalse if he can't pay
static qboolean Pzk_TakeWager(gentity_t * player, const int wager)
{
	if (wager <= 0)
	{
		return qtrue;
	}
	if (player->client->ps.persistant[PERS_CREDITS] < wager)
	{
		Pzk_Print(player, va("^5Pazaak:^7 you need %i credits to play.", wager));
		return qfalse;
	}
	player->client->ps.persistant[PERS_CREDITS] -= wager;
	Pzk_Print(player, va("^5Pazaak:^7 you wager %i credits.", wager));
	return qtrue;
}

qboolean G_Pazaak_StartVsNPC(gentity_t * player, gentity_t * npc, const int wager)
{
	if (!Pzk_CanPlay(player) || pzkRunning)
	{
		return qfalse;
	}
	const char* busy = Pzk_BusyReason(player);
	if (busy)
	{
		Pzk_Unavailable(player, busy);
		return qfalse;
	}
	if (!Pzk_TakeWager(player, wager))
	{
		return qfalse;
	}
	Pzk_Start(player, npc, wager > 0 ? wager : 0, Pzk_NPCCanSit(npc), nullptr);
	return qtrue;
}

// SET_PAZAAK_END (Q3_Interface.cpp): entNum runs this script when the next match is over ("NULL" or "": none)
void G_Pazaak_SetEndScript(const int entNum, const char* script)
{
	if (!script || !script[0] || !Q_stricmp(script, "NULL"))
	{
		pzkEndScriptEnt = -1;
		pzkEndScript[0] = 0;
		return;
	}
	pzkEndScriptEnt = entNum;
	Q_strncpyz(pzkEndScript, script, sizeof(pzkEndScript));
}

// SET_PAZAAK_WAGER (Q3_Interface.cpp)
void G_Pazaak_SetScriptWager(const int wager)
{
	pzkScriptWager = wager > 0 ? wager : 0;
}

// SET_PAZAAK_PLAY (Q3_Interface.cpp): a match the script wants, no distance or "enemies near" rules.
// who: the targetname of the opponent NPC, or the name the AI plays under ("" / "AI": nameless).
void G_Pazaak_StartScripted(const char* who)
{
	gentity_t* player = &g_entities[0];
	gentity_t* npc = nullptr;
	const int wager = pzkScriptWager;

	pzkScriptWager = 0;
	if (who && who[0] && Q_stricmp(who, "AI"))
	{
		npc = G_Find(nullptr, FOFS(targetname), who);
		if (npc && (!npc->client || npc->health <= 0))
		{
			npc = nullptr;
		}
	}
	if (!Pzk_CanPlay(player) || pzkRunning)
	{
		Quake3Game()->DebugPrint(IGameInterface::WL_WARNING, "SET_PAZAAK_PLAY: the player can't play now\n");
		Pzk_TellScripts(0);
		Pzk_RunEndScript();
		return;
	}
	if (Pzk_InCutscene())
	{
		Quake3Game()->DebugPrint(IGameInterface::WL_WARNING, "SET_PAZAAK_PLAY: a cutscene is running (camera or player locked), no match\n");
		Pzk_Unavailable(player, "A cutscene is playing.");
		Pzk_TellScripts(0);
		Pzk_RunEndScript();
		return;
	}
	if (!Pzk_TakeWager(player, wager))
	{
		Pzk_TellScripts(0);
		Pzk_RunEndScript();
		return;
	}
	Pzk_Start(player, npc, wager, Pzk_NPCCanSit(npc), who);
}

// ---------------------------------------------------------------------------------------------------------------
// Challenges before a map's own scripts
// ---------------------------------------------------------------------------------------------------------------

// A script name as listed: no "scripts/" (or "scriptsjk2/"), no extension, '/' slashes
static void Pzk_ScriptName(const char* in, char* out, const int size)
{
	char tmp[MAX_QPATH] = {};
	Q_strncpyz(tmp, in, sizeof(tmp));
	for (char* c = tmp; *c; c++)
	{
		if (*c == '\\')
		{
			*c = '/';
		}
	}
	const char* s = tmp;
	if (!Q_stricmpn(s, "scripts/", 8))
	{
		s += 8;
	}
	else if (!Q_stricmpn(s, "scriptsjk2/", 11))
	{
		s += 11; // the JKO scripts (com_outcast)
	}
	Q_strncpyz(out, s, size);
	char* dot = strrchr(out, '.');
	if (dot && !strchr(dot, '/'))
	{
		*dot = 0;
	}
}

// PZK_CHALLENGE_FILE, the lines for this map: <map> <script> [opponent targetname or *] [wager]
static void Pzk_LoadChallenges()
{
	char* buf = nullptr;

	if (pzkChallengeMap[0] && !Q_stricmp(pzkChallengeMap, level.mapname))
	{
		return;
	}
	Q_strncpyz(pzkChallengeMap, level.mapname[0] ? level.mapname : "-", sizeof(pzkChallengeMap));
	pzkNumChallenges = 0;
	const long len = gi.FS_ReadFile(PZK_CHALLENGE_FILE, reinterpret_cast<void**>(&buf));
	if (len <= 0 || !buf)
	{
		return;
	}
	COM_ParseSession session; // COM_ParseExt needs a parse session (ended when this goes out of scope)
	const char* p = buf;
	while (*p && pzkNumChallenges < PZK_MAX_CHALLENGES)
	{
		// one line at a time ("//" comments are skipped by the parser)
		char line[256]{};
		int n = 0;
		while (*p && *p != '\n' && n < static_cast<int>(sizeof(line)) - 1)
		{
			line[n++] = *p++;
		}
		line[n] = 0;
		while (*p && *p != '\n')
		{
			p++; // a line too long: the rest is ignored
		}
		if (*p == '\n')
		{
			p++;
		}

		char map[MAX_QPATH] = {}, script[MAX_QPATH] = {}, opponent[64] = {};
		const char* l = line;
		Q_strncpyz(map, COM_ParseExt(&l, qfalse), sizeof(map));
		Q_strncpyz(script, COM_ParseExt(&l, qfalse), sizeof(script));
		Q_strncpyz(opponent, COM_ParseExt(&l, qfalse), sizeof(opponent));
		const int wager = atoi(COM_ParseExt(&l, qfalse));
		if (!map[0] || !script[0] || Q_stricmp(map, level.mapname))
		{
			continue;
		}
		pzkChallenge_t* c = &pzkChallenges[pzkNumChallenges++];
		Pzk_ScriptName(script, c->script, sizeof(c->script));
		Q_strncpyz(c->opponent, opponent[0] ? opponent : "*", sizeof(c->opponent));
		c->wager = wager > 0 ? wager : 0;
		c->asked = qfalse;
	}
	gi.FS_FreeFile(buf);
}

// The opponent of a challenge: the named NPC, or ("*") the script's own NPC, else the living NPC nearest the
// player (not after him) within PZK_BAR_RANGE
static gentity_t* Pzk_ChallengeOpponent(const pzkChallenge_t * c, const gentity_t * owner, const gentity_t * player)
{
	if (c->opponent[0] && Q_stricmp(c->opponent, "*"))
	{
		gentity_t* npc = G_Find(nullptr, FOFS(targetname), c->opponent);
		return npc && npc->client && npc->health > 0 ? npc : nullptr;
	}
	if (owner && owner->client && owner->NPC && owner->health > 0)
	{
		return const_cast<gentity_t*>(owner);
	}
	gentity_t* best = nullptr;
	float bestDist = PZK_BAR_RANGE;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->client || !ent->NPC || ent->health <= 0 || ent->enemy == player)
		{
			continue;
		}
		const float dist = Distance(ent->currentOrigin, player->currentOrigin);
		if (dist < bestDist)
		{
			bestDist = dist;
			best = ent;
		}
	}
	return best;
}

// Runs the held script ourselves (not held back again)
static void Pzk_RunHeldScript(const int entNum, const char* script)
{
	if (entNum < 0 || entNum >= ENTITYNUM_WORLD || !script[0] || !g_entities[entNum].inuse)
	{
		return;
	}
	pzkScriptBypass = qtrue;
	Quake3Game()->RunScript(&g_entities[entNum], script);
	pzkScriptBypass = qfalse;
}

// A listed script is about to start: ask the question (qtrue: hold it). bySignal: it is an ICARUS run( ),
// answered with the signal; else a RunScript, run again after the answer
static qboolean Pzk_TryChallenge(const gentity_t * ent, const char* script, const qboolean bySignal)
{
	char name[MAX_QPATH] = {};

	if (pzkScriptBypass || !ent || !script || !script[0])
	{
		return qfalse;
	}
	Pzk_ScriptName(script, name, sizeof(name));
	if (g_pazaakScriptLog && g_pazaakScriptLog->integer)
	{
		Com_Printf(S_COLOR_CYAN "Pazaak script log:" S_COLOR_WHITE " %s %s runs \"%s\" (map %s)\n", ent->classname ? ent->classname : "?",
			ent->targetname ? ent->targetname : "", name, level.mapname);
	}
	Pzk_LoadChallenges();
	if (!pzkNumChallenges || pzkPendingEnt >= 0 || pzkRunning)
	{
		return qfalse;
	}
	for (int i = 0; i < pzkNumChallenges; i++)
	{
		pzkChallenge_t* c = &pzkChallenges[i];
		if (c->asked || Q_stricmp(c->script, name) || Pzk_JustRevived(&g_entities[0]))
		{
			continue;
		}
		c->asked = qtrue;
		gentity_t* player = &g_entities[0];
		if (!Pzk_CanPlay(player) || Pzk_InCutscene() || g_pazaakAllowed && !g_pazaakAllowed->integer)
		{
			return qfalse; // no question now: the script runs as normal
		}
		const gentity_t* npc = Pzk_ChallengeOpponent(c, ent, player);
		pzkPendingEnt = ent->s.number;
		Q_strncpyz(pzkPendingScript, script, sizeof(pzkPendingScript));
		pzkPendingOpponent = npc ? npc->s.number : -1;
		pzkPendingWager = c->wager;
		pzkPendingSignal = bySignal;
		if (bySignal)
		{
			IIcarusInterface* icarus = IIcarusInterface::GetIcarus();
			if (icarus)
			{
				static_cast<CIcarus*>(icarus)->ClearSignal(PZK_HOLD_SIGNAL); // an old one
			}
		}

		if (Shop_AskBarChallenge(npc, c->wager))
		{
			return qtrue; // the shop (2026-11-01): "Challenge to pazaak" / "Buy items" / "Leave" instead of yes / no
		}

		char who[64] = {};
		Q_strncpyz(who, npc && npc->fullName && npc->fullName[0] ? npc->fullName : "this character", sizeof(who));
		for (char* q = who; *q; q++)
		{
			if (*q == '"')
			{
				*q = '\'';
			}
		}
		const char* text = c->wager > 0
			? va("Do you want to challenge %s to a pazaak match for %i credits?", who, c->wager)
			: va("Do you want to challenge %s to a pazaak match?", who);
		gi.SendConsoleCommand(va("uipzk_challenge \"%s\"\n", text));
		return qtrue;
	}
	return qfalse;
}

// Q3_Interface.cpp RunScript: qtrue = held back for the challenge question (it runs after the answer)
qboolean G_Pazaak_InterceptScript(const gentity_t * ent, const char* script)
{
	return Pzk_TryChallenge(ent, script, qfalse);
}

// icarus/Sequencer.cpp CheckRun, a run( ) inside a running script of entity entNum: true = the sequencer waits on
// the signal PZK_HOLD_SIGNAL first (given after the answer, or after the match)
bool G_Pazaak_HoldRun(const int entNum, const char* script)
{
	if (entNum < 0 || entNum >= ENTITYNUM_WORLD || !g_entities[entNum].inuse)
	{
		return false;
	}
	return Pzk_TryChallenge(&g_entities[entNum], script, qtrue) ? true : false;
}

// A bar match: standing, the opponent stays as he is, sound on (the UI); qfalse if it can't start
static qboolean Pzk_StartBar(gentity_t * player, gentity_t * npc, const int wager)
{
	if (!Pzk_CanPlay(player) || pzkRunning || Pzk_InCutscene())
	{
		return qfalse;
	}
	if (!Pzk_TakeWager(player, wager))
	{
		return qfalse;
	}
	Q_strncpyz(pzkName, npc ? Pzk_NPCName(npc) : "AI", sizeof(pzkName));
	IIcarusInterface* icarus = IIcarusInterface::GetIcarus();
	if (icarus)
	{
		static_cast<CIcarus*>(icarus)->ClearSignal("pazaak_done");
	}
	pzkRunning = qtrue;
	pzkBarMode = qtrue;
	pzkOpponent = npc ? npc->s.number : -1;
	pzkWager = wager;
	pzkNPCSits = qfalse;
	pzkNPCHadGod = qfalse;
	Pzk_Face(player, npc);
	if (player->client->ps.SaberActive())
	{
		G_Sound(player, player->client->ps.saber[0].soundOff);
		player->client->ps.SaberDeactivate();
	}
	VectorClear(player->client->ps.velocity);
	NPC_SetAnim(player, SETANIM_BOTH, BOTH_STAND1IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	pzkHadGod = player->flags & FL_GODMODE ? qtrue : qfalse;
	player->flags |= FL_GODMODE;
	pzkStartAt = level.time + 100; // no sitting down: the board opens straight away (G_Pazaak_RunFrame)
	return qtrue;
}

// "pazaak_challenge 1/0": the answer to the question (ui_pazaak.cpp)
static void Pzk_ChallengeAnswer(gentity_t * player, const qboolean yes)
{
	char script[MAX_QPATH] = {};

	if (pzkPendingEnt < 0)
	{
		return;
	}
	const int owner = pzkPendingEnt;
	Q_strncpyz(script, pzkPendingScript, sizeof(script));
	const int opponent = pzkPendingOpponent;
	const int wager = pzkPendingWager;
	const qboolean bySignal = pzkPendingSignal;
	pzkPendingSignal = qfalse;
	pzkPendingEnt = -1;
	pzkPendingScript[0] = 0;
	pzkPendingOpponent = -1;
	pzkPendingWager = 0;

	if (yes)
	{
		gentity_t* npc = opponent >= 0 && opponent < ENTITYNUM_WORLD ? &g_entities[opponent] : nullptr;
		if (npc && (!npc->inuse || !npc->client || npc->health <= 0))
		{
			npc = nullptr;
		}
		if (Pzk_StartBar(player, npc, wager))
		{
			if (bySignal)
			{
				pzkSignalAfterMatch = qtrue; // the held script goes on when the match is over
			}
			else
			{
				G_Pazaak_SetEndScript(owner, script); // the held script runs when the match is over
			}
			return;
		}
		Pzk_Unavailable(player, "");
	}
	if (bySignal)
	{
		Pzk_ReleaseHeldRun();
	}
	else
	{
		Pzk_RunHeldScript(owner, script);
	}
}

// The entity in the player's crosshair (up to PZK_LOOK_RANGE away)
static gentity_t* Pzk_LookTarget(const gentity_t * ent)
{
#else
// p2: the other player, or NULL for the AI (with aiName; bot: the bot who sits in for it)
static void Pzk_StartMatch(gentity_t * p1, gentity_t * p2, const char* aiName, gentity_t * bot)
{
	int cards[PZK_NUM_SIDECARDS] = { 0 };
	int aiDeck[PZK_SIDEDECK_SIZE] = { 0 };
	const int index = Pzk_FreeGame();
	pzkGame_t* g = NULL;
	int sit = 0;

	if (index < 0)
	{
		Pzk_Print(p1->s.number, "^5Pazaak:^7 too many matches at once, try again later.");
		return;
	}
	g = &pzkGames[index];
	Pzk_Init(g, Pzk_HostSend, Pzk_HostFinish, (unsigned int)(level.time * 2654435761u) ^ (unsigned int)rand());
	g->hostData[0] = p1->s.number;
	g->hostData[1] = p2 ? p2->s.number : -1;

	Pzk_DefaultCards(cards);
	Pzk_SetPlayer(g, 1, p1->client->pers.netname, 0);
	Pzk_SetCards(g, 1, cards);
	if (p2)
	{
		Pzk_SetPlayer(g, 2, p2->client->pers.netname, 0);
		Pzk_SetCards(g, 2, cards);
	}
	else
	{
		Pzk_SetPlayer(g, 2, aiName && aiName[0] ? aiName : "AI", 1);
		Pzk_SetCards(g, 2, cards);
		Pzk_DefaultAISideDeck(aiDeck);
		Pzk_SetSideDeck(g, 2, aiDeck);
	}
	Pzk_ShowCardSelection(g, 1);

	pzkClientGame[p1->s.number] = index + 1;
	pzkClientPid[p1->s.number] = 1;
	Pzk_SitDown(p1, p2 ? p2 : bot);
	sit = Pzk_SitTime(p1);
	if (p2)
	{
		pzkClientGame[p2->s.number] = index + 1;
		pzkClientPid[p2->s.number] = 2;
		Pzk_SitDown(p2, p1);
		if (Pzk_SitTime(p2) > sit)
		{
			sit = Pzk_SitTime(p2);
		}
	}
	else if (bot)
	{
		pzkGameBot[index] = bot->s.number + 1;
		pzkBotGame[bot->s.number] = index + 1;
		if (bot->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			// in the air: his AI stops now, he sits once he lands (G_Pazaak_RunFrame)
			pzkBotSitAt[index] = level.time;
		}
		else
		{
			Pzk_SitDown(bot, p1);
			if (Pzk_SitTime(bot) > sit)
			{
				sit = Pzk_SitTime(bot);
			}
		}
	}

	// The boards open once they sit (G_Pazaak_RunFrame): BOTH_MEDITATE is the sitting down, then it holds
	pzkStartAt[index] = level.time + sit;
}

// Whether a challenge to this client is still open
static qboolean Pzk_HasChallenge(const int clientNum)
{
	return pzkChallenger[clientNum] && level.time - pzkChallengeTime[clientNum] < PZK_CHALLENGE_TIME ? qtrue : qfalse;
}

static void Pzk_Answer(gentity_t * ent, const qboolean accept);
static gentity_t* Pzk_LookTarget(gentity_t * ent);

static void Pzk_Challenge(gentity_t * ent)
{
	gentity_t* target = NULL;
	const char* busy = NULL;
	const char* aiName = "AI";

	if (!Pzk_CanPlay(ent, qtrue))
	{
		return;
	}
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 you are already playing.");
		return;
	}
	if (Pzk_HasChallenge(ent->s.number))
	{
		// Somebody challenged him: his Play Pazaak key accepts
		Pzk_Answer(ent, qtrue);
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}

	target = Pzk_LookTarget(ent);
	if (target && target->client && Distance(ent->r.currentOrigin, target->r.currentOrigin) > PZK_CHALLENGE_RANGE)
	{
		// Somebody in the crosshair, but too far away to sit down with
		const char* name = target->s.number < MAX_CLIENTS ? target->client->pers.netname
			: target->fullName && target->fullName[0] ? target->fullName : "He";
		trap->SendServerCommand(ent->s.number, va("cp \"%s^7 is too far away.\nYou must be closer to challenge someone to Pazaak.\"", name));
		return;
	}
	if (target && target->client && Pzk_JustRevived(target))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 he has only just been revived. Try later.");
		return;
	}
	if (target && target->client && target->s.number < MAX_CLIENTS && !(target->r.svFlags & SVF_BOT))
	{
		// 3. Another player: challenge him, he answers with his own Play Pazaak key
		if (!Pzk_CanPlay(target, qfalse) || G_Pazaak_IsPlaying(target->s.number) || Pzk_BusyReason(target))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", target->client->pers.netname));
			return;
		}
		if (Pzk_HasChallenge(target->s.number) && pzkChallenger[target->s.number] != ent->s.number + 1)
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 has already been challenged, ask again later.", target->client->pers.netname));
			return;
		}
		pzkChallenger[target->s.number] = ent->s.number + 1;
		pzkChallengeTime[target->s.number] = level.time;
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game.", target->client->pers.netname));
		trap->SendServerCommand(ent->s.number, va("cp \"You have challenged %s^7 to a Pazaak game.\nWaiting for an answer...\"", target->client->pers.netname));
		trap->SendServerCommand(target->s.number, va("cp \"You have been challenged to a Pazaak game by %s^7\nPress your Play Pazaak key to accept.\"", ent->client->pers.netname));
		Pzk_Print(target->s.number, va("^5Pazaak:^7 You have been challenged to a Pazaak game by %s^7. Press your Play Pazaak key to accept, or type ^3/pazaak decline^7.", ent->client->pers.netname));
		return;
	}
	if (target && target->client && target->s.number < MAX_CLIENTS)
	{
		// 2. A bot: he accepts and sits down with you, the AI plays with his name
		if (!Pzk_CanPlay(target, qfalse) || G_Pazaak_IsPlaying(target->s.number) || Pzk_BotBusy(target)
			|| Pzk_BotFighting(target, ent))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", target->client->pers.netname));
			return;
		}
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", target->client->pers.netname, target->client->pers.netname));
		trap->SendServerCommand(ent->s.number, va("cp \"You have challenged %s^7 to a Pazaak game.\n%s^7 accepts.\"", target->client->pers.netname, target->client->pers.netname));
		Pzk_StartMatch(ent, NULL, target->client->pers.netname, target);
		return;
	}
	if (target && target->client)
	{
		// An NPC lends his name to the AI
		if (target->fullName && target->fullName[0])
		{
			aiName = target->fullName;
		}
		else if (target->NPC_type && target->NPC_type[0])
		{
			aiName = target->NPC_type;
		}
	}
	// 1. Nobody (or an NPC): the AI
	Pzk_StartMatch(ent, NULL, aiName, NULL);
}

static void Pzk_Answer(gentity_t * ent, const qboolean accept)
{
	const int challenger = pzkChallenger[ent->s.number] - 1;
	gentity_t* other = NULL;
	const char* busy = NULL;

	if (!Pzk_HasChallenge(ent->s.number) || challenger < 0)
	{
		pzkChallenger[ent->s.number] = 0;
		Pzk_Print(ent->s.number, "^5Pazaak:^7 nobody challenged you.");
		return;
	}
	pzkChallenger[ent->s.number] = 0;
	other = &g_entities[challenger];

	if (!accept)
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 challenge declined.");
		if (other->inuse && other->client)
		{
			Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 declined your challenge.", ent->client->pers.netname));
			trap->SendServerCommand(challenger, va("cp \"%s^7 declined your Pazaak challenge.\"", ent->client->pers.netname));
		}
		return;
	}
	if (!Pzk_CanPlay(ent, qtrue) || G_Pazaak_IsPlaying(ent->s.number))
	{
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}
	if (!Pzk_CanPlay(other, qfalse) || G_Pazaak_IsPlaying(challenger) || Pzk_BusyReason(other))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 your challenger can't play now.");
		return;
	}
	if (Distance(ent->r.currentOrigin, other->r.currentOrigin) > PZK_ACCEPT_RANGE)
	{
		// They moved apart since the challenge
		trap->SendServerCommand(ent->s.number, va("cp \"%s^7 is too far away.\nYou must be closer to play Pazaak.\"", other->client->pers.netname));
		trap->SendServerCommand(challenger, va("cp \"%s^7 is too far away.\nYou must be closer to play Pazaak.\"", ent->client->pers.netname));
		return;
	}
	Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 accepts your challenge.", ent->client->pers.netname));
	Pzk_StartMatch(other, ent, NULL, NULL);
}

// Returns qtrue if the command was ours
qboolean G_Pazaak_ClientCommand(gentity_t * ent, const char* cmd)
{
	if (Shop_ClientCommand(ent, cmd))
	{
		return qtrue; // shop, shopbuy, shoptalk, shopclosed, shopcredits
	}
	if (!Q_stricmp(cmd, "pazaak"))
	{
		char arg[MAX_TOKEN_CHARS] = { 0 };
		trap->Argv(1, arg, sizeof(arg));
		if (!Q_stricmp(arg, "accept"))
		{
			Pzk_Answer(ent, qtrue);
		}
		else if (!Q_stricmp(arg, "decline"))
		{
			Pzk_Answer(ent, qfalse);
		}
		else
		{
			Pzk_Challenge(ent);
		}
		return qtrue;
	}
	if (!Q_stricmp(cmd, "~pzk"))
	{
		static char args[16][64];
		const char* argv[16] = { 0 };
		const int clientNum = ent->s.number;
		int argc = 0, i = 0;

		if (!pzkClientGame[clientNum])
		{
			return qtrue;
		}
		argc = trap->Argc() - 1;
		if (argc > 16)
		{
			argc = 16;
		}
		for (i = 0; i < argc; i++)
		{
			trap->Argv(i + 1, args[i], sizeof(args[i]));
			argv[i] = args[i];
		}
		Pzk_Command(&pzkGames[pzkClientGame[clientNum] - 1], pzkClientPid[clientNum], argc, argv, level.time);
		return qtrue;
	}
	return qfalse;
}

void G_Pazaak_ClientDisconnect(const int clientNum)
{
	int i = 0;
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	Shop_ClientGone(clientNum); // the shop: his open menu and talk question are forgotten
	Pzk_AskClientGone(clientNum);
	pzkChallenger[clientNum] = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (pzkChallenger[i] == clientNum + 1)
		{
			pzkChallenger[i] = 0;
		}
	}
	if (pzkBotGame[clientNum])
	{
		// The bot of a match left: the AI goes on without him
		pzkGameBot[pzkBotGame[clientNum] - 1] = 0;
		pzkBotGame[clientNum] = 0;
		pzkClientHadGod[clientNum] = 0;
	}
	if (pzkClientGame[clientNum])
	{
		pzkGame_t* g = &pzkGames[pzkClientGame[clientNum] - 1];
		const int pid = pzkClientPid[clientNum];
		g->hostData[pid - 1] = -1; // nothing more to send to him
		pzkClientGame[clientNum] = 0;
		pzkClientPid[clientNum] = 0;
		pzkClientHadGod[clientNum] = 0;
		if (pzkStartAt[g - pzkGames])
		{
			Pzk_Abort(g); // not started yet
			return;
		}
		Pzk_PlayerGone(g, pid, level.time);
	}
}

// Challenges nobody answered in time
static void Pzk_ExpireChallenges(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		const int challenger = pzkChallenger[i] - 1;
		if (challenger < 0 || Pzk_HasChallenge(i))
		{
			continue;
		}
		pzkChallenger[i] = 0;
		if (g_entities[challenger].inuse && g_entities[challenger].client && g_entities[i].inuse && g_entities[i].client)
		{
			Pzk_Print(challenger, va("^5Pazaak:^7 %s^7 did not answer your challenge.", g_entities[i].client->pers.netname));
		}
	}
}

void G_Pazaak_RunFrame(void)
{
	const qboolean cutscene = Pzk_InCutscene();
	int i = 0;

	Shop_OpeningFrame();
	Pzk_ExpireChallenges();
	Pzk_AskFrame();

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		pzkGame_t* g = &pzkGames[i];
		int pid = 0;
		if (!g->inUse)
		{
			continue;
		}
		if (cutscene)
		{
			// A cutscene started (coop): the match is called off, the players stand up and watch it
			for (pid = 1; pid <= 2; pid++)
			{
				const int clientNum = g->hostData[pid - 1];
				if (clientNum >= 0 && clientNum < MAX_CLIENTS)
				{
					Pzk_Unavailable(clientNum, "A cutscene is playing.");
				}
			}
			Pzk_Abort(g);
			continue;
		}
		if (pzkGameBot[i] && !Pzk_CanPlay(&g_entities[pzkGameBot[i] - 1], qfalse))
		{
			// The bot of the match went to spectator (he can't die meanwhile): the AI goes on without him
			Pzk_ReleaseBot(i);
		}
		if (pzkGameBot[i] && pzkBotSitAt[i])
		{
			// The bot accepted in the air: he sits down once he lands (or after a while anyway)
			gentity_t* bot = &g_entities[pzkGameBot[i] - 1];
			if (bot->client->ps.groundEntityNum != ENTITYNUM_NONE || level.time - pzkBotSitAt[i] > 3000)
			{
				pzkBotSitAt[i] = 0;
				Pzk_SitDown(bot, g->hostData[0] >= 0 ? &g_entities[g->hostData[0]] : NULL);
				if (pzkStartAt[i] && pzkStartAt[i] < level.time + Pzk_SitTime(bot))
				{
					pzkStartAt[i] = level.time + Pzk_SitTime(bot);
				}
			}
		}
		if (pzkStartAt[i])
		{
			// A player who died or left for spectator while sitting down: no match
			for (pid = 1; pid <= 2; pid++)
			{
				const int clientNum = g->hostData[pid - 1];
				if (clientNum >= 0 && clientNum < MAX_CLIENTS && !Pzk_CanPlay(&g_entities[clientNum], qfalse))
				{
					break;
				}
			}
			if (pid <= 2)
			{
				Pzk_Abort(g);
				continue;
			}
			// Sitting down: the match starts (and the boards open) when the time is up
			if (level.time >= pzkStartAt[i])
			{
				const char* err = NULL;
				pzkStartAt[i] = 0;
				err = Pzk_StartGame(g, level.time);
				if (err)
				{
					Pzk_Print(g->hostData[0], va("^5Pazaak:^7 could not start (%s).", err));
					g->inUse = 0;
					Pzk_HostFinish(g, 0);
				}
			}
			continue;
		}
		// A player who died or went to spectator leaves the match
		for (pid = 1; pid <= 2 && g->inUse; pid++)
		{
			const int clientNum = g->hostData[pid - 1];
			if (clientNum >= 0 && clientNum < MAX_CLIENTS && g->players[pid - 1].present && !Pzk_CanPlay(&g_entities[clientNum], qfalse))
			{
				trap->SendServerCommand(clientNum, "pzk stop"); // close his board, the core sends him nothing more
				Pzk_PlayerGone(g, pid, level.time);
			}
		}
		if (g->inUse)
		{
			Pzk_Frame(g, level.time);
		}
	}
}

// The entity in the player's crosshair (up to PZK_LOOK_RANGE away)
static gentity_t* Pzk_LookTarget(gentity_t * ent)
{
#endif
	vec3_t start = { 0 }, end = { 0 }, fwd = { 0 };
	trace_t tr;

	VectorCopy(ent->client->ps.origin, start);
	start[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
	VectorMA(start, PZK_LOOK_RANGE, fwd, end);
	SHR_Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SHOT);
#ifdef SP_GAME
	if (tr.entityNum >= ENTITYNUM_WORLD || tr.entityNum == ent->s.number)
	{
		return NULL;
	}
	return &g_entities[tr.entityNum];
}

// Why this NPC won't sit down with the player now (nullptr: he will)
static const char* Pzk_NPCBusy(const gentity_t * npc, const gentity_t * player)
{
	if (npc->enemy == player || npc->client->playerTeam == TEAM_ENEMY)
	{
		return "refuses to play Pazaak with you.";
	}
	if (npc->enemy && npc->enemy->health > 0)
	{
		return "is busy fighting and cannot respond.";
	}
	if (npc->client->ps.groundEntityNum == ENTITYNUM_NONE || npc->waterlevel >= 2 || npc->client->ps.m_iVehicleNum
		|| npc->svFlags & SVF_ICARUS_FREEZE || player->client->ps.viewEntity == npc->s.number || Pzk_JustRevived(npc))
	{
		return "is busy and cannot respond.";
	}
	return nullptr;
}

qboolean G_Pazaak_ClientCommand(gentity_t * ent, const char* cmd)
{
	if (Shop_ClientCommand(ent, cmd))
	{
		return qtrue; // shop, shopbuy, shoptalk, shopclosed, shopcredits
	}
	if (!Q_stricmp(cmd, "pazaak"))
	{
		if (!pzkCampaignMap)
		{
			gi.SendServerCommand(ent->s.number, va("pzkcp \"Pazaak is unavailable.\n%s\"", pzkNotCampaign));
			return qtrue;
		}
		if (!Pzk_CanPlay(ent))
		{
			Pzk_Unavailable(ent, "");
			return qtrue;
		}
		if (pzkRunning)
		{
			return qtrue; // already sitting down for one
		}
		if (g_pazaakAllowed && !g_pazaakAllowed->integer)
		{
			Pzk_Unavailable(ent, ""); // a script switched it off (SET_PAZAAK_ALLOWED)
			return qtrue;
		}
		const char* busy = Pzk_BusyReason(ent);
		if (busy)
		{
			Pzk_Unavailable(ent, busy);
			return qtrue;
		}
		gentity_t* target = Pzk_LookTarget(ent);
		if (target && target->client && target->NPC && target->health > 0)
		{
			// 2. An NPC: challenge him
			const char* name = Pzk_NPCName(target);
			if (Distance(ent->currentOrigin, target->currentOrigin) > PZK_CHALLENGE_RANGE)
			{
				Pzk_CenterPrint(ent, va("%s^7 is too far away.\nYou must be closer to challenge someone to Pazaak.", name));
				return qtrue;
			}
			const char* npcBusy = Pzk_NPCBusy(target, ent);
			if (npcBusy)
			{
				Pzk_CenterPrint(ent, va("You have challenged %s^7 to a Pazaak game.\n%s^7 %s", name, name, npcBusy));
				Pzk_Print(ent, va("^5Pazaak:^7 %s^7 %s", name, npcBusy));
				return qtrue;
			}
			Pzk_CenterPrint(ent, va("You have challenged %s^7 to a Pazaak game.\n%s^7 accepts.", name, name));
			Pzk_Print(ent, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", name, name));
			Pzk_Start(ent, target, 0, Pzk_NPCCanSit(target), nullptr);
			return qtrue;
		}
		// 1. Nobody: the AI
		Pzk_Start(ent, nullptr, 0, qfalse, nullptr);
		return qtrue;
	}
	if (!Q_stricmp(cmd, "pazaak_challenge"))
	{
		// pazaak_challenge <1 = yes, 0 = no>: the answer to the question before a map's script
		Pzk_ChallengeAnswer(ent, atoi(gi.argv(1)) ? qtrue : qfalse);
		return qtrue;
	}
	if (!Q_stricmp(cmd, "pazaak_result"))
	{
		// pazaak_result <winner: 1 = player, 2 = opponent, 0 = called off> [unavailable]
		const int winner = atoi(gi.argv(1));
		if (!pzkRunning)
		{
			return qtrue;
		}
		if (!Q_stricmp(gi.argv(2), "unavailable"))
		{
			Pzk_Unavailable(ent, "A video is playing."); // it started while he sat down
		}
		Pzk_Result(ent, winner);
		return qtrue;
	}
	return qfalse;
}

/*
===========================================================================
The shop (2026-11-01, DH: the SJE shop, credits and talk menu with MovieDuels' own weapons; MD 9 SP + MP, MP twin in
codemp/game/g_pazaak.c)

Credits: ps.persistant[PERS_CREDITS] (the pazaak wagers use them too). A new game starts with g_shopStartCredits
(1000). Kills earn them like the award streaks: an enemy killed by the player gives g_shopKillCredits (25) times the
kills in a row (each within g_shopStreakTime ms of the last, up to g_shopStreakMax times), double for a saber user;
dying costs g_shopDeathLoss percent. Saved with the game and carried over level changes (the cvar md_playersave_shop:
the exe's playersave string has no room for it).

What is sold: MovieDuels' own weapons, listed in ext_data/md_shop.dat (name, weapon, tab, icon, price; the UI reads the
same file, the item number is the block's place in the file). A weapon comes with half its ammo; explosives (thermals,
trip mines, det packs) are a pack of 3; an ammo refill; a bacta canister.

The menu runs in the UI (ui_pazaak.cpp shop code): "shop" (the Shop Menu key) opens it with "uishop open ...", the
UI answers with "shopbuy <item | SHOP_ITEM_AMMO | SHOP_ITEM_BACTA>" and gets "uishop state ..." back. The world runs
on while it is open (it closes when the player is attacked).

Talking (DH): using a friendly NPC (who shows the use icon, G_Shop_CanTalk; NPCs a script made usable keep their own
use) asks, in the pazaak challenge style, "Challenge to pazaak" / "Buy items" / "Leave": "uishop talk ...", answered
with "shoptalk 1 / 2 / 0". The bar patrons' pazaak challenges (ns_streets) ask the same. g_npcTalk 0 = the old use.
===========================================================================
*/

static cvar_t* g_shop;              // 0 = no shop and no credits for kills
static cvar_t* g_shopStartCredits;
static cvar_t* g_shopKillCredits;
static cvar_t* g_shopStreakTime;
static cvar_t* g_shopStreakMax;
static cvar_t* g_shopDeathLoss;     // percent of the credits lost on dying
static cvar_t* g_shopAmmoPrice;
static cvar_t* g_shopBactaPrice;
static cvar_t* g_npcTalk;           // using a friendly NPC asks pazaak / shop
static int shopTalkNPC = -1;        // the NPC of the open talk question (-1 = none)
static qboolean shopIsOpen = qfalse; // the shop menu is open (the world runs on: it closes when he is attacked)
static int shopOpenHealth = 0;
static int shopNextCheck = 0;
static qboolean shopTalkBar = qfalse; // the open talk question is a bar challenge (Pzk_TryChallenge)
static qboolean shopBarHeld = qfalse; // the bar's held script waits until the shop menu is closed
#else
	if (tr.entityNum >= ENTITYNUM_MAX_NORMAL || tr.entityNum == ent->s.number)
	{
		return NULL;
	}
	return &g_entities[tr.entityNum];
}

void G_Pazaak_Shutdown(void)
{
	int i = 0;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (pzkGames[i].inUse)
		{
			Pzk_Abort(&pzkGames[i]);
		}
	}
}
#endif

/*
===========================================================================
The shop (2026-11-01, DH: the SJE shop, credits and talk menu with MovieDuels' own weapons; MD 9 SP + MP, SP twin in
code/game/g_pazaak.cpp)

Per player and per map (pers, ClientConnect clears it): credits (start g_shopStartCredits). Kills of enemies
(players, bots, NPCs; not team mates or allied NPCs) give g_shopKillCredits times the kills in a row (each within
g_shopStreakTime ms, up to g_shopStreakMax), double for a saber user; dying costs g_shopDeathLoss percent. Bots don't
shop.

What is sold: MovieDuels' own weapons, listed in ext_data/md_shop.dat (the UI reads the same file; the item number is
the block's place in the file). A weapon comes with half its ammo; explosives are a pack of 3; an ammo refill; a medpac.

The menu runs in the UI (ui_pazaak.c shop code). The server talks to it through the "pzk" server command that the
cgame passes on as "uipzk": "pzk shop <open|state> <credits> <owned bits> <in hand bits> <ammo price> <medpac price>
"<message>"" and "pzk talk "<question>" <pazaak allowed>". The UI answers with the client commands shopbuy / shoptalk.
Talking: using a friendly NPC asks "Challenge to pazaak" / "Buy items" / "Leave" (g_npcTalk 0 = the old use).
===========================================================================
*/

#define SHOP_MAX_CREDITS	9999999
#define SHOP_PACK			3		// explosives in a pack
#define SHOP_FILE			"ext_data/md_shop.dat"
#ifndef SP_GAME
#define SHOP_FILE_MAX		32768
#endif
#define SHOP_MAX_ITEMS		255		// the UI gets owned / in hand as 256 bits
#define SHOP_ITEM_AMMO		1000
#define SHOP_ITEM_BACTA		1001
#define SHOP_CAT_EXPLOSIVES	3

// What ext_data/md_shop.dat sells (item number = place in the file, from 1)
typedef struct
{
	int weapon; // WP_NONE: not sold in SP (an MP-only weapon, or an unknown name)
	int price;
	int cat;
	char name[64];
} shopItem_t;

static shopItem_t shopItems[SHOP_MAX_ITEMS + 1];
static int shopNumItems = -1; // -1 = the file was not read yet
#ifndef SP_GAME
static char shopFileBuf[SHOP_FILE_MAX + 1];

static vmCvar_t g_shop, g_shopStartCredits, g_shopKillCredits, g_shopReviveCredits, g_shopStreakTime, g_shopStreakMax, g_shopDeathLoss,
g_shopAmmoPrice, g_shopBactaPrice, g_npcTalk;
static int shopTalkNPC[MAX_CLIENTS];    // entity number + 1 of the NPC of the open talk question
static int shopIsOpen[MAX_CLIENTS];     // the shop menu is open (it closes when he is attacked)
static int shopOpenDamage[MAX_CLIENTS]; // ps.damageEvent when the shop opened (health was used, but MP health above max ticks down every second)
static int shopNextCheck[MAX_CLIENTS];
static int shopTalkTime[MAX_CLIENTS];   // level.time the talk question opened
static int shopPartner[MAX_CLIENTS];    // client number + 1 of the bot who shows the goods in the open shop
#endif

// ---------------------------------------------------------------------------------------------------------------
// Holdable items in the shop (2026-11-02, DH): the "Items" tab, bought like a pickup (up to the pickup limit).
// id = SHOP_ITEM_HOLD + index; one price cvar each. The UI gets "price:count:max,..." in this table's order
// (ui_pazaak.cpp shopHoldNames). Bacta stays on the Supplies tab.
// ---------------------------------------------------------------------------------------------------------------
#define SHOP_ITEM_HOLD		1100

typedef struct
{
	const char* cvarName;
	const char* defPrice;
#ifdef SP_GAME
	int inv; // INV_*
	int max;
	const char* name;
	cvar_t* price;
#else
	int holdable; // HI_*
	const char* name;
	vmCvar_t price;
#endif
} shopHoldable_t;

static shopHoldable_t shopHoldables[] = {
#ifdef SP_GAME
	{ "g_shopPriceBinoculars", "100", INV_ELECTROBINOCULARS, 1, "electrobinoculars", nullptr },
	{ "g_shopPriceGoggles", "150", INV_LIGHTAMP_GOGGLES, 1, "light amp goggles", nullptr },
	{ "g_shopPriceSeeker", "400", INV_SEEKER, 5, "seeker drone", nullptr },
	{ "g_shopPriceSentry", "500", INV_SENTRY, 5, "sentry gun", nullptr },
};
constexpr int SHOP_NUM_HOLDABLES = static_cast<int>(sizeof shopHoldables / sizeof shopHoldables[0]);

static int Shop_HoldPrice(const int i)
{
	return shopHoldables[i].price && shopHoldables[i].price->integer > 0 ? shopHoldables[i].price->integer : 0;
}

// "price:count:max,..." for the UI's Items tab
static const char* Shop_HoldList(const gentity_t * ent)
{
	static char list[256];
	list[0] = 0;
	for (int i = 0; i < SHOP_NUM_HOLDABLES; i++)
	{
		char one[32] = {};
		Com_sprintf(one, sizeof one, "%s%i:%i:%i", i ? "," : "", Shop_HoldPrice(i),
			ent->client->ps.inventory[shopHoldables[i].inv], shopHoldables[i].max);
		Q_strcat(list, sizeof list, one);
	}
	return list;
}
#else
{ "g_shopPriceSeeker", "400", HI_SEEKER, "seeker drone" },
{ "g_shopPriceShield", "300", HI_SHIELD, "portable shield" },
{ "g_shopPriceBigBacta", "350", HI_MEDPAC_BIG, "big bacta" },
{ "g_shopPriceBinoculars", "100", HI_BINOCULARS, "binoculars" },
{ "g_shopPriceSentry", "500", HI_SENTRY_GUN, "sentry gun" },
{ "g_shopPriceJetpack", "800", HI_JETPACK, "jetpack" },
{ "g_shopPriceHealthDisp", "400", HI_HEALTHDISP, "health dispenser" },
{ "g_shopPriceAmmoDisp", "400", HI_AMMODISP, "ammo dispenser" },
{ "g_shopPriceEweb", "700", HI_EWEB, "E-Web" },
{ "g_shopPriceCloak", "600", HI_CLOAK, "cloak" },
};
#define SHOP_NUM_HOLDABLES	((int)(sizeof(shopHoldables) / sizeof(shopHoldables[0])))
#endif

static void G_Shop_Init(void)
{
	SHR_CVAR_REGISTER(g_shop, "g_shop", "1", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopStartCredits, "g_shopStartCredits", "1000", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopKillCredits, "g_shopKillCredits", "25", CVAR_ARCHIVE);
#ifndef SP_GAME
	trap->Cvar_Register(&g_shopReviveCredits, "g_shopReviveCredits", "100", CVAR_ARCHIVE);
#endif
	SHR_CVAR_REGISTER(g_shopStreakTime, "g_shopStreakTime", "5000", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopStreakMax, "g_shopStreakMax", "5", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopDeathLoss, "g_shopDeathLoss", "10", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopAmmoPrice, "g_shopAmmoPrice", "150", CVAR_ARCHIVE);
	SHR_CVAR_REGISTER(g_shopBactaPrice, "g_shopBactaPrice", "200", CVAR_ARCHIVE);
#ifdef SP_GAME
	for (auto& h : shopHoldables)
	{
		h.price = gi.cvar(h.cvarName, h.defPrice, CVAR_ARCHIVE);
	}
	SHR_CVAR_REGISTER(g_npcTalk, "g_npcTalk", "1", CVAR_ARCHIVE);
	shopTalkNPC = -1;
	shopIsOpen = qfalse;
	shopTalkBar = qfalse;
	shopBarHeld = qfalse;
	Shop_OpeningInit();
}
#else
{
	int i = 0;
	for (i = 0; i < SHOP_NUM_HOLDABLES; i++)
	{
		trap->Cvar_Register(&shopHoldables[i].price, shopHoldables[i].cvarName, shopHoldables[i].defPrice, CVAR_ARCHIVE);
	}
}
SHR_CVAR_REGISTER(g_npcTalk, "g_npcTalk", "1", CVAR_ARCHIVE);
memset(shopTalkNPC, 0, sizeof(shopTalkNPC));
memset(shopIsOpen, 0, sizeof(shopIsOpen));
memset(shopOpenDamage, 0, sizeof(shopOpenDamage));
memset(shopNextCheck, 0, sizeof(shopNextCheck));
memset(shopTalkTime, 0, sizeof(shopTalkTime));
memset(shopPartner, 0, sizeof(shopPartner));
Shop_OpeningInit();
shopNumItems = -1; // read again on this map (the file may have changed)
}

// A client left: his open menu and talk question are forgotten (a bot may get this slot)
static void Shop_ClientGone(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	shopIsOpen[clientNum] = 0;
	shopTalkNPC[clientNum] = 0;
	shopPartner[clientNum] = 0;
}

static int Shop_Cvar(vmCvar_t * cv)
{
	trap->Cvar_Update(cv);
	return cv->integer;
}

static int Shop_HoldPrice(const int i)
{
	const int p = Shop_Cvar(&shopHoldables[i].price);
	return p > 0 ? p : 0;
}

// "price:count:max,..." for the UI's Items tab
static const char* Shop_HoldList(const gentity_t * ent)
{
	static char list[256];
	int i = 0;

	list[0] = 0;
	for (int i = 0; i < SHOP_NUM_HOLDABLES; i++)
	{
		char one[32] = { 0 };
		Com_sprintf(one, sizeof(one), "%s%i:%i:1", i ? "," : "", Shop_HoldPrice(i),
			ent->client->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << shopHoldables[i].holdable ? 1 : 0);
		Q_strcat(list, sizeof list, one);
	}
	return list;
}

static qboolean Shop_IsHuman(const gentity_t * ent)
{
	return ent && ent->client && ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}
#endif

// The SP weapon of a md_shop.dat weapon name (WP_NONE: not in SP)
static int Shop_WeaponByName(const char* name)
{
	static const struct
	{
		const char* name;
		int weapon;
	} table[] = {
#ifdef SP_GAME
		{ "WP_BLASTER_PISTOL", WP_BLASTER_PISTOL },{ "WP_BRYAR_PISTOL", WP_BRYAR_PISTOL },
#else
		{ "WP_BLASTER_PISTOL", WP_BRYAR_PISTOL },
#endif
		{ "WP_CLONEPISTOL", WP_CLONEPISTOL },{ "WP_REY", WP_REY },{ "WP_JANGO", WP_JANGO },
		{ "WP_BLASTER", WP_BLASTER },{ "WP_BATTLEDROID", WP_BATTLEDROID },{ "WP_REBELBLASTER", WP_REBELBLASTER },
		{ "WP_CLONECARBINE", WP_CLONECARBINE },{ "WP_CLONERIFLE", WP_CLONERIFLE },{ "WP_REBELRIFLE", WP_REBELRIFLE },
		{ "WP_THEFIRSTORDER", WP_THEFIRSTORDER },{ "WP_BOBA", WP_BOBA },{ "WP_CLONECOMMANDO", WP_CLONECOMMANDO },
		{ "WP_BOWCASTER", WP_BOWCASTER },{ "WP_DISRUPTOR", WP_DISRUPTOR },{ "WP_TUSKEN_RIFLE", WP_TUSKEN_RIFLE },
		{ "WP_REPEATER", WP_REPEATER },{ "WP_Z6_ROTARY_CANNON", WP_Z6_ROTARY_CANNON },{ "WP_DEMP2", WP_DEMP2 },
		{ "WP_FLECHETTE", WP_FLECHETTE },{ "WP_CONCUSSION", WP_CONCUSSION },{ "WP_ROCKET_LAUNCHER", WP_ROCKET_LAUNCHER },
		{ "WP_THERMAL", WP_THERMAL },{ "WP_TRIP_MINE", WP_TRIP_MINE },{ "WP_DET_PACK", WP_DET_PACK },
		{ "WP_STUN_BATON", WP_STUN_BATON },{ "WP_NOGHRI_STICK", WP_NOGHRI_STICK },{ "WP_TUSKEN_STAFF", WP_TUSKEN_STAFF },
	};
#ifdef SP_GAME
	for (const auto& t : table)
	{
		if (!Q_stricmp(name, t.name))
		{
			return t.weapon;
#else
	int i = 0;
	for (i = 0; i < (int)ARRAY_LEN(table); i++)
	{
		if (!Q_stricmp(name, table[i].name))
		{
			return table[i].weapon;
#endif
		}
	}
	return WP_NONE;
		}

// The tab of a md_shop.dat "cat" (the UI has the same list)
static int Shop_CatByName(const char* name)
{
	static const char* cats[] = { "pistols", "rifles", "heavy", "explosives", "melee" };
#ifndef SP_GAME
	int i = 0;
#endif
	for (int i = 0; i < (int)(ARRAY_LEN(cats)); i++)
	{
		if (!Q_stricmp(name, cats[i]))
		{
			return i;
		}
	}
	return 1;
}

// A small tokenizer for md_shop.dat: words, "quoted strings", { }, // and /* */ comments (as the UI's)
static const char* Shop_Token(const char** p, char* out, const int size)
{
	const char* s = *p;
	int n = 0;

	out[0] = 0;
	for (;;)
	{
		while (*s && (unsigned char)*s <= ' ')
		{
			s++;
		}
		if (s[0] == '/' && s[1] == '/')
		{
			while (*s && *s != '\n')
			{
				s++;
			}
			continue;
		}
		if (s[0] == '/' && s[1] == '*')
		{
			s += 2;
			while (*s && !(s[0] == '*' && s[1] == '/'))
			{
				s++;
			}
			if (*s)
			{
				s += 2;
			}
			continue;
		}
		break;
	}
	if (!*s)
	{
		*p = s;
		return NULL;
	}
	if (*s == '"')
	{
		s++;
		while (*s && *s != '"')
		{
			if (n < size - 1)
			{
				out[n++] = *s;
			}
			s++;
		}
		if (*s)
		{
			s++;
		}
	}
	else
	{
		while (*s && (unsigned char)*s > ' ')
		{
			if (n < size - 1)
			{
				out[n++] = *s;
			}
			s++;
		}
	}
	out[n] = 0;
	*p = s;
	return out;
}

static void Shop_LoadItems(void)
{
#ifdef SP_GAME
	char* buf = nullptr;
#else
	fileHandle_t buf = 0;
	int len = 0;
	const char* p = NULL;
	char tok[MAX_QPATH] = { 0 }, key[64] = { 0 };
#endif

	if (shopNumItems >= 0)
	{
		return;
	}
	shopNumItems = 0;
	memset(shopItems, 0, sizeof shopItems);
#ifdef SP_GAME
	const int len = gi.FS_ReadFile(SHOP_FILE, reinterpret_cast<void**>(&buf));
	if (len <= 0 || !buf)
	{
		if (buf)
		{
			gi.FS_FreeFile(buf);
#else
	len = trap->FS_Open(SHOP_FILE, &buf, FS_READ);
	if (len <= 0 || !buf)
	{
		if (buf)
		{
			trap->FS_Close(buf);
#endif
		}
		SHR_Print(S_COLOR_YELLOW "Shop: %s not found, the shop only sells supplies\n", SHOP_FILE);
		return;
	}
#ifdef SP_GAME
	const char* p = buf;
	char tok[MAX_QPATH] = {}, key[64] = {};
#else
	if (len > SHOP_FILE_MAX)
	{
		len = SHOP_FILE_MAX;
	}
	trap->FS_Read(shopFileBuf, len, buf);
	trap->FS_Close(buf);
	shopFileBuf[len] = 0;

	p = shopFileBuf;
#endif
	while (Shop_Token(&p, tok, sizeof tok) && shopNumItems < SHOP_MAX_ITEMS)
	{
#ifndef SP_GAME
		shopItem_t* it = NULL;
		qboolean mpOnly = qfalse;
#endif
		// <anything> { key value ... }: every block is an item, numbered from 1 in file order (as the UI does)
		if (!Shop_Token(&p, tok, sizeof tok) || Q_stricmp(tok, "{"))
		{
			break;
		}
#ifdef SP_GAME
		shopItem_t* it = &shopItems[++shopNumItems];
		qboolean mpOnly = qfalse;
#else
		it = &shopItems[++shopNumItems];
#endif
		it->price = 300;
		it->cat = 1;
		Q_strncpyz(it->name, "?", sizeof it->name);
		while (Shop_Token(&p, key, sizeof key) && Q_stricmp(key, "}"))
		{
			if (!Shop_Token(&p, tok, sizeof tok))
			{
				break;
			}
			if (!Q_stricmp(key, "name"))
			{
				Q_strncpyz(it->name, tok, sizeof it->name);
			}
			else if (!Q_stricmp(key, "weapon"))
			{
				it->weapon = Shop_WeaponByName(tok);
			}
			else if (!Q_stricmp(key, "cat"))
			{
				it->cat = Shop_CatByName(tok);
			}
			else if (!Q_stricmp(key, "price"))
			{
#ifdef SP_GAME
				it->price = atoi(tok) < 0 ? 0 : atoi(tok) > 100000 ? 100000 : atoi(tok);
#else
				const int v = atoi(tok);
				it->price = v < 0 ? 0 : v > 100000 ? 100000 : v;
#endif
			}
			else if (!Q_stricmp(key, "only"))
			{
#ifdef SP_GAME
				mpOnly = !Q_stricmp(tok, "mp") ? qtrue : qfalse;
#else
				mpOnly = !Q_stricmp(tok, "sp") ? qtrue : qfalse;
#endif
			}
		}
		if (mpOnly || it->weapon <= WP_NONE || it->weapon >= WP_NUM_WEAPONS || it->weapon == WP_SABER)
		{
			it->weapon = WP_NONE; // keeps its number, never sold here
		}
	}
#ifdef SP_GAME
	gi.FS_FreeFile(buf);
#endif
		}

#ifdef SP_GAME
// The shop menu of a bar challenge closed: the held script goes on now
static void Shop_ReleaseBar(gentity_t * ent)
{
	if (shopBarHeld)
	{
		shopBarHeld = qfalse;
		Pzk_ChallengeAnswer(ent, qfalse);
	}
}

// g_client.cpp: the credits of a new game
int G_Shop_StartCredits()
{
	return g_shopStartCredits && g_shopStartCredits->integer > 0 ? g_shopStartCredits->integer : 0;
}

static void Shop_Print(const gentity_t * ent, const char* text)
{
	gi.SendServerCommand(ent->s.number, va("print \"%s\n\"", text));
}
#endif

static void Shop_AddCredits(const gentity_t * ent, const int n)
{
#ifdef SP_GAME
	int* c = &ent->client->ps.persistant[PERS_CREDITS];
#else
	int* c = &ent->client->pers.shopCredits;
#endif
	* c += n;
	if (*c < 0)
	{
		*c = 0;
	}
	else if (*c > SHOP_MAX_CREDITS)
	{
		*c = SHOP_MAX_CREDITS;
	}
}

#ifdef SP_GAME
// The level change keeps the credits in md_playersave_shop (read by G_Shop_RestoreFromPrevLevel)
static void Shop_KeepForNextLevel(const gentity_t * ent)
{
	static int lastKept = -1;
	const int credits = ent->client->ps.persistant[PERS_CREDITS];
	if (credits == lastKept)
	{
		return;
	}
	lastKept = credits;
	gi.cvar_set("md_playersave_shop", va("%i", credits));
}

// g_client.cpp Player_RestoreFromPrevLevel: a level change, the credits of the last level
void G_Shop_RestoreFromPrevLevel(gentity_t * ent)
{
	char s[64] = {};

	if (!ent || !ent->client)
	{
		return;
	}
	gi.Cvar_VariableStringBuffer("md_playersave_shop", s, sizeof s);
	if (!s[0])
	{
		return; // nothing kept: the level's own start
	}
	const int credits = atoi(s);
	ent->client->ps.persistant[PERS_CREDITS] = credits < 0 ? 0 : credits > SHOP_MAX_CREDITS ? SHOP_MAX_CREDITS : credits;
	ent->client->pers.shopInit = 1;
}

// g_active.cpp ClientEndFrame, every frame of the player
void G_Shop_PlayerThink(gentity_t * ent)
{
	gclient_t* cl = ent->client;

	if (!cl)
	{
		return;
	}
	if (!cl->pers.shopInit)
	{
		cl->pers.shopInit = 1; // g_client.cpp gave the starting credits
	}
	Shop_KeepForNextLevel(ent);

	// the shop menu is open and the world runs on: it closes when he gets hurt, or as soon as the pazaak rules would
	// not let it open (an enemy comes for him, a fight, a cutscene...; a jump doesn't count)
	if (shopIsOpen && level.time >= shopNextCheck)
	{
		shopNextCheck = level.time + 500;
		const char* busy = Shop_BusyReason(ent);
		if (busy == pzkNoGround)
		{
			busy = nullptr;
		}
		if (ent->health <= 0 || ent->health < shopOpenHealth || busy)
		{
			shopIsOpen = qfalse;
			gi.SendConsoleCommand("uishop close\n");
			gi.SendServerCommand(ent->s.number, ent->health > 0 && ent->health >= shopOpenHealth && busy && busy[0]
				? va("cp \"The shop closed.\n%s\"", busy) : "cp \"The shop closed: you are under attack.\"");
			Shop_ReleaseBar(ent);
		}
		shopOpenHealth = ent->health;
	}
}

// g_combat.cpp player_die: credits for the player's kills, the loss when he dies
void G_Shop_Died(gentity_t * victim, gentity_t * attacker)
{
	if (!g_shop || !g_shop->integer || !victim || !victim->client)
	{
		return;
	}
	gentity_t* player = &g_entities[0];
	if (!player->client)
	{
		return;
	}
	if (victim == player)
	{
		const int loss = player->client->ps.persistant[PERS_CREDITS] * (g_shopDeathLoss->integer > 0 ? g_shopDeathLoss->integer : 0) / 100;
		player->client->pers.shopStreak = 0;
		if (loss > 0)
		{
			Shop_AddCredits(player, -loss);
			Shop_Print(player, va("^1-%i credits^7 (killed)", loss));
		}
		return;
	}
	if (attacker && !attacker->client && attacker->owner == player)
	{
		attacker = player; // his turret, mine...
	}
	if (attacker != player || victim->client->NPC_class == CLASS_VEHICLE || g_shopKillCredits->integer <= 0)
	{
		return;
	}
	const team_t team = victim->client->playerTeam;
	if ((team == player->client->playerTeam || team == TEAM_NEUTRAL) && victim->enemy != player)
	{
		return; // friends and bystanders earn nothing
	}

	gclient_t* cl = player->client;
	const int max = g_shopStreakMax->integer > 1 ? g_shopStreakMax->integer : 1;
	if (cl->pers.shopStreak > 0 && level.time - cl->pers.shopStreakTime <= g_shopStreakTime->integer
		&& level.time >= cl->pers.shopStreakTime)
	{
#else
static const char* Shop_BusyReason(gentity_t * ent);
static void Shop_TalkHint(gentity_t * ent);

// g_active.c ClientEndFrame, every frame of a human player: the starting credits, the open menu's attack check, the
// use icon for someone to talk to
void G_Shop_PlayerThink(gentity_t * ent)
{
	gclient_t* cl = NULL;
	int n = 0;

	if (!ent || !ent->client || ent->s.number >= MAX_CLIENTS)
	{
		return;
	}
	cl = ent->client;
	n = ent->s.number;
	if (!cl->pers.shopInit)
	{
		cl->pers.shopInit = 1;
		cl->pers.shopCredits = Shop_Cvar(&g_shopStartCredits) > 0 ? g_shopStartCredits.integer : 0;
		cl->pers.shopStreak = 0;
		cl->pers.shopStreakTime = 0;
	}

	// the shop menu is open: it closes when he gets hurt, or as soon as the pazaak rules would not let it open (an enemy
	// NPC comes for him, a fight, a duel...; a jump doesn't count)
	if (shopIsOpen[n] && level.time >= shopNextCheck[n])
	{
		const qboolean hurt = ent->health <= 0 || ent->client->ps.damageEvent != shopOpenDamage[n] ? qtrue : qfalse;
		const char* busy = Shop_BusyReason(ent);

		if (busy == pzkNoGround)
		{
			busy = NULL;
		}
		shopNextCheck[n] = level.time + 500;
		if (hurt || busy)
		{
			shopIsOpen[n] = 0;
			trap->SendServerCommand(n, "pzk shop close");
			trap->SendServerCommand(n, !hurt && busy[0] ? va("cp \"The shop closed.\n%s\"", busy) : "cp \"The shop closed: you are under attack.\"");
		}
		shopOpenDamage[n] = ent->client->ps.damageEvent;
	}
	Shop_TalkHint(ent);
}

// g_target.c: he has revived a downed player, bot or mission NPC (2026-12-23, Jace: 100 credits, g_shopReviveCredits)
void G_Shop_Revived(gentity_t * reviver)
{
	if (!Shop_Cvar(&g_shop) || !Shop_IsHuman(reviver) || Shop_Cvar(&g_shopReviveCredits) <= 0)
	{
		return;
	}
	Shop_AddCredits(reviver, g_shopReviveCredits.integer);
	Pzk_Print(reviver->s.number, va("^3+%i credits^7 (revive)", g_shopReviveCredits.integer));
}

// g_combat.c player_die: credits for a player's kills, the loss when a player dies
void G_Shop_Died(gentity_t * victim, gentity_t * attacker)
{
	gclient_t* cl = NULL;
	int max = 0, streak = 0, reward = 0;

	if (!Shop_Cvar(&g_shop) || !victim || !victim->client)
	{
		return;
	}
	if (Shop_IsHuman(victim))
	{
		const int loss = victim->client->pers.shopCredits * (Shop_Cvar(&g_shopDeathLoss) > 0 ? g_shopDeathLoss.integer : 0) / 100;
		victim->client->pers.shopStreak = 0;
		if (loss > 0)
		{
			Shop_AddCredits(victim, -loss);
			Pzk_Print(victim->s.number, va("^1-%i credits^7 (killed)", loss));
		}
	}
	if (!Shop_IsHuman(attacker) || attacker == victim || victim->s.NPC_class == CLASS_VEHICLE
		|| Shop_Cvar(&g_shopKillCredits) <= 0)
	{
		return;
	}
	if (OnSameTeam(attacker, victim))
	{
		return; // team mates earn nothing
	}
	if (victim->s.eType == ET_NPC && (victim->client->playerTeam == attacker->client->playerTeam
		|| victim->client->playerTeam == NPCTEAM_NEUTRAL) && victim->enemy != attacker)
	{
		return; // allied NPCs and bystanders neither
	}

	cl = attacker->client;
	max = Shop_Cvar(&g_shopStreakMax) > 1 ? g_shopStreakMax.integer : 1;
	if (cl->pers.shopStreak > 0 && level.time - cl->pers.shopStreakTime <= Shop_Cvar(&g_shopStreakTime)
		&& level.time >= cl->pers.shopStreakTime)
	{
#endif
		cl->pers.shopStreak++;
	}
	else
	{
		cl->pers.shopStreak = 1;
	}
	cl->pers.shopStreakTime = level.time;

#ifdef SP_GAME
	const int streak = cl->pers.shopStreak < max ? cl->pers.shopStreak : max;
	int reward = g_shopKillCredits->integer * streak;
	if (victim->client->ps.weapons[WP_SABER])
	{
		reward *= 2; // a saber user
	}
	Shop_AddCredits(player, reward);
	if (cl->pers.shopStreak > 1)
	{
		Shop_Print(player, va("^3+%i credits^7 (%i kills in a row)", reward, cl->pers.shopStreak));
	}
	else
	{
		Shop_Print(player, va("^3+%i credits", reward));
	}
}

// Why the player can't shop now (nullptr: he can): the pazaak rules (DH 2026-11-02: the shop's are the same)
static const char* Shop_BusyReason(const gentity_t * ent)
{
	if (!Pzk_CanPlay(ent))
	{
		return "";
	}
	if (pzkRunning)
	{
		return "You are playing pazaak.";
	}
	return Pzk_BusyReason(ent);
}
#else
	streak = cl->pers.shopStreak < max ? cl->pers.shopStreak : max;
	reward = g_shopKillCredits.integer * streak;
	if (BG_HasWeapon(victim->client->ps.stats, WP_SABER))
	{
		reward *= 2; // a saber user
	}
	Shop_AddCredits(attacker, reward);
	if (cl->pers.shopStreak > 1)
	{
		Pzk_Print(attacker->s.number, va("^3+%i credits^7 (%i kills in a row)", reward, cl->pers.shopStreak));
	}
	else
	{
		Pzk_Print(attacker->s.number, va("^3+%i credits", reward));
	}
	}

// Why this player can't shop now (NULL: he can)
static const char* Shop_BusyReason(gentity_t * ent)
{
	const char* busy = NULL;

	if (!Pzk_CanPlay(ent, qfalse))
	{
		return "";
	}
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		return "You are playing pazaak.";
	}
	busy = Pzk_BusyReason(ent);
	return busy; // the pazaak rules (DH 2026-11-02: the shop's are the same, solid ground too)
}
#endif

static qboolean Shop_HasWeapon(const gentity_t * ent, const int weapon)
{
#ifdef SP_GAME
	return weapon > WP_NONE && weapon < WP_NUM_WEAPONS && ent->client->ps.weapons[weapon] ? qtrue : qfalse;
#else
	return weapon > WP_NONE && weapon < WP_NUM_WEAPONS && BG_HasWeapon(ent->client->ps.stats, weapon) ? qtrue : qfalse;
#endif
}

// What the UI shows: "uishop <what> <credits> <owned bits> <in hand bits> <ammo price> <bacta price> "<message>""
// (64 hex digits each: bit n = item n of md_shop.dat)
static void Shop_Send(const gentity_t * ent, const char* what, const char* message)
{
#ifndef SP_GAME
	const gclient_t* cl = ent->client;
#endif
	unsigned int owned[8] = { 0 }, inHand[8] = { 0 };
	char ownedHex[8 * 8 + 1] = { 0 }, handHex[8 * 8 + 1] = { 0 };
	char msg[128] = { 0 };

#ifndef SP_GAME
	char* q = NULL;
	int i = 0;
#endif

	// first: the caller's message is often a va() string, and the va() calls below write over it
	Q_strncpyz(msg, message ? message : "", sizeof msg);
	Shop_LoadItems();
#ifdef SP_GAME
	for (int i = 1; i <= shopNumItems; i++)
	{
#else
	memset(owned, 0, sizeof(owned));
	memset(inHand, 0, sizeof(inHand));
	for (i = 1; i <= shopNumItems && i <= SHOP_MAX_ITEMS; i++)
	{
#endif
		const int w = shopItems[i].weapon;
		if (Shop_HasWeapon(ent, w))
		{
			owned[i >> 5] |= 1u << (i & 31);
#ifdef SP_GAME
			if (ent->client->ps.weapon == w)
			{
#else
			if (cl->ps.weapon == w)
			{
#endif
				inHand[i >> 5] |= 1u << (i & 31);
			}
			}
		}
	ownedHex[0] = handHex[0] = 0;
	for (int i = 0; i < 8; i++)
	{
		Q_strcat(ownedHex, sizeof ownedHex, va("%08x", owned[i]));
		Q_strcat(handHex, sizeof handHex, va("%08x", inHand[i]));
	}
#ifdef SP_GAME
	for (char* q = msg; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	gi.SendConsoleCommand(va("uishop %s %i %s %s %i %i \"%s\" \"%s\"\n", what, ent->client->ps.persistant[PERS_CREDITS], ownedHex,
		handHex, g_shopAmmoPrice->integer > 0 ? g_shopAmmoPrice->integer : 0,
		g_shopBactaPrice->integer > 0 ? g_shopBactaPrice->integer : 0, msg, Shop_HoldList(ent)));
#else
	for (q = msg; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	trap->SendServerCommand(ent->s.number, va("pzk shop %s %i %s %s %i %i \"%s\" \"%s\"", what, cl->pers.shopCredits, ownedHex, handHex,
		Shop_Cvar(&g_shopAmmoPrice) > 0 ? g_shopAmmoPrice.integer : 0, Shop_Cvar(&g_shopBactaPrice) > 0 ? g_shopBactaPrice.integer : 0, msg, Shop_HoldList(ent)));
#endif
	}

#ifdef SP_GAME
static void Shop_Open(gentity_t * ent, const char* message)
{
	if (!g_shop->integer)
	{
		Shop_Print(ent, "The shop is switched off (g_shop 0).");
		return;
	}
	const char* busy = Shop_BusyReason(ent);
	if (busy)
	{
		gi.SendServerCommand(ent->s.number, va("cp \"The shop is unavailable at this time.\n%s\"", busy));
		return;
	}
	Shop_Send(ent, "open", message);
	shopIsOpen = qtrue;
	shopOpenHealth = ent->health;
	shopNextCheck = level.time + 500;
}
#else
static void Shop_Open(gentity_t * ent, const char* message)
{
	const char* busy = NULL;

	shopPartner[ent->s.number] = 0; // Shop_TalkAnswer sets the bot after
	if (!Shop_Cvar(&g_shop))
	{
		Pzk_Print(ent->s.number, "The shop is switched off (g_shop 0).");
		return;
	}
	busy = Shop_BusyReason(ent);
	if (busy)
	{
		trap->SendServerCommand(ent->s.number, va("cp \"The shop is unavailable at this time.\n%s\"", busy));
		return;
	}
	Shop_Send(ent, "open", message);
	shopIsOpen[ent->s.number] = 1;
	shopOpenDamage[ent->s.number] = ent->client->ps.damageEvent;
	shopNextCheck[ent->s.number] = level.time + 500;
}
#endif

// The ammo of every gun he carries, to the full (qfalse: nothing to fill)
static qboolean Shop_FillAmmo(const gentity_t * ent)
{
	qboolean filled = qfalse;
	playerState_t* ps = &ent->client->ps;

#ifndef SP_GAME
	int w = 0;
#endif

	for (int w = WP_NONE + 1; w < WP_NUM_WEAPONS; w++)
	{
#ifdef SP_GAME
		if (w == WP_SABER || w == WP_MELEE || w == WP_STUN_BATON || !ps->weapons[w])
		{
			continue;
		}
		const int a = weaponData[w].ammoIndex;
#else
		int a = 0;
		if (w == WP_SABER || w == WP_MELEE || w == WP_STUN_BATON || !BG_HasWeapon(ps->stats, w))
		{
			continue;
		}
		a = weaponData[w].ammoIndex;
#endif
		if (a <= AMMO_NONE || a >= AMMO_MAX || a == AMMO_FORCE)
		{
			continue;
		}
		if (ps->ammo[a] < ammoData[a].max)
		{
			ps->ammo[a] = ammoData[a].max;
			filled = qtrue;
		}
	}
	return filled;
}

#ifdef SP_GAME
// The weapon's models and sounds (a bought weapon may not be on the level)
static void Shop_RegisterWeapon(const int weapon)
{
	const gitem_t* item = FindItemForWeapon(static_cast<weapon_t>(weapon));
	if (item)
	{
		RegisterItem(item);
	}
}
#endif

// A holdable item from the Items tab (index into shopHoldables)
static void Shop_BuyHoldable(gentity_t * ent, const int i)
{
	gclient_t* cl = ent->client;
	const shopHoldable_t* h = &shopHoldables[i];
	const int price = Shop_HoldPrice(i);

#ifdef SP_GAME
	if (cl->ps.persistant[PERS_CREDITS] < price)
	{
#else
	if (cl->pers.shopCredits < price)
	{
#endif
		Shop_Send(ent, "state", va("You need %i credits for the %s.", price, h->name));
		return;
	}
#ifdef SP_GAME
	if (cl->ps.inventory[h->inv] >= h->max)
	{
		Shop_Send(ent, "state", h->max > 1 ? va("You can't carry more than %i.", h->max) : "You already have one.");
		return;
	}
	cl->ps.stats[STAT_ITEMS] |= 1 << h->inv;
	cl->ps.inventory[h->inv]++;
#else
	if (cl->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << h->holdable)
	{
		Shop_Send(ent, "state", va("You already carry the %s.", h->name));
		return;
	}
	cl->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << h->holdable;
	if (!cl->ps.stats[STAT_HOLDABLE_ITEM])
	{
		cl->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(h->holdable, IT_HOLDABLE);
	}
#endif
	Shop_AddCredits(ent, -price);
	Shop_Send(ent, "state", va("Bought the %s.", h->name));
	}

static void Shop_Buy(gentity_t * ent, const int item)
{
	gclient_t* cl = ent->client;
#ifdef SP_GAME
	const int* credits = &cl->ps.persistant[PERS_CREDITS];

	if (!g_shop->integer || Shop_BusyReason(ent))
	{
#else
	const shopItem_t* it = NULL;
	int weapon = 0, price = 0;

	if (!Shop_Cvar(&g_shop) || Shop_BusyReason(ent))
	{
#endif
		return;
	}
	if (item >= SHOP_ITEM_HOLD && item < SHOP_ITEM_HOLD + SHOP_NUM_HOLDABLES)
	{
		Shop_BuyHoldable(ent, item - SHOP_ITEM_HOLD);
		return;
	}
	if (item == SHOP_ITEM_AMMO)
	{
#ifdef SP_GAME
		const int price = g_shopAmmoPrice->integer > 0 ? g_shopAmmoPrice->integer : 0;
		if (*credits < price)
		{
#else
		price = Shop_Cvar(&g_shopAmmoPrice) > 0 ? g_shopAmmoPrice.integer : 0;
		if (cl->pers.shopCredits < price)
		{
#endif
			Shop_Send(ent, "state", va("You need %i credits for an ammo refill.", price));
			return;
		}
		if (!Shop_FillAmmo(ent))
		{
			Shop_Send(ent, "state", "Your ammo is full.");
			return;
		}
		Shop_AddCredits(ent, -price);
		Shop_Send(ent, "state", "Ammo refilled.");
		return;
		}
	if (item == SHOP_ITEM_BACTA)
	{
#ifdef SP_GAME
		const int price = g_shopBactaPrice->integer > 0 ? g_shopBactaPrice->integer : 0;
		if (*credits < price)
		{
			Shop_Send(ent, "state", va("You need %i credits for a bacta canister.", price));
			return;
		}
		if (cl->ps.inventory[INV_BACTA_CANISTER] >= 5)
		{
			Shop_Send(ent, "state", "You can't carry more bacta.");
			return;
		}
		cl->ps.inventory[INV_BACTA_CANISTER]++;
		Shop_AddCredits(ent, -price);
		Shop_Send(ent, "state", "Bought a bacta canister.");
		return;
	}
	Shop_LoadItems();
	if (item <= 0 || item > shopNumItems)
	{
		return;
	}

	const shopItem_t* it = &shopItems[item];
	const int weapon = it->weapon;
	const int price = it->price;
#else
		price = Shop_Cvar(&g_shopBactaPrice) > 0 ? g_shopBactaPrice.integer : 0;
		if (cl->pers.shopCredits < price)
		{
			Shop_Send(ent, "state", va("You need %i credits for a medpac.", price));
			return;
		}
		if (cl->ps.stats[STAT_HOLDABLE_ITEMS] & 1 << HI_MEDPAC)
		{
			Shop_Send(ent, "state", "You already carry a medpac.");
			return;
		}
		cl->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << HI_MEDPAC;
		if (!cl->ps.stats[STAT_HOLDABLE_ITEM])
		{
			cl->ps.stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(HI_MEDPAC, IT_HOLDABLE);
		}
		Shop_AddCredits(ent, -price);
		Shop_Send(ent, "state", "Bought a medpac.");
		return;
	}
	Shop_LoadItems();
	if (item <= 0 || item > shopNumItems || item > SHOP_MAX_ITEMS)
	{
		return;
	}

	it = &shopItems[item];
	weapon = it->weapon;
	price = it->price;
#endif
	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS || weapon == WP_SABER)
	{
		return;
	}
	if (it->cat == SHOP_CAT_EXPLOSIVES)
	{
		// a pack of explosives
		const int a = weaponData[weapon].ammoIndex;
#ifdef SP_GAME
		if (*credits < price)
		{
#else
		if (cl->pers.shopCredits < price)
		{
#endif
			Shop_Send(ent, "state", va("You need %i credits for %s.", price, it->name));
			return;
		}
		if (Shop_HasWeapon(ent, weapon) && a > AMMO_NONE && a < AMMO_MAX && cl->ps.ammo[a] >= ammoData[a].max)
		{
			Shop_Send(ent, "state", va("You can't carry more %s.", it->name));
			return;
		}
		Shop_AddCredits(ent, -price);
#ifdef SP_GAME
		Shop_RegisterWeapon(weapon);
		cl->ps.weapons[weapon] = 1;
		Add_Ammo(ent, weapon, SHOP_PACK);
#else
		BG_GiveWeapon(cl->ps.stats, weapon);
		G_AddEvent(ent, EV_WEAPINVCHANGE, cl->ps.stats[STAT_WEAPONS]);
		if (a > AMMO_NONE && a < AMMO_MAX)
		{
			Add_Ammo(ent, a, SHOP_PACK);
		}
#endif
		Shop_Send(ent, "state", va("Bought %i x %s.", SHOP_PACK, it->name));
		return;
		}
	if (Shop_HasWeapon(ent, weapon))
	{
#ifdef SP_GAME
		// he has it: in hand, free
		if (cl->ps.weapon != weapon)
		{
			CG_ChangeWeapon(weapon);
		}
#endif
		// he has it already (pick it on the weapon wheel)
		Shop_Send(ent, "state", va("You already have the %s.", it->name));
		return;
	}
#ifdef SP_GAME
	if (*credits < price)
	{
#else
	if (cl->pers.shopCredits < price)
	{
#endif
		Shop_Send(ent, "state", va("You need %i credits for the %s.", price, it->name));
		return;
	}
	Shop_AddCredits(ent, -price);
#ifdef SP_GAME
	Shop_RegisterWeapon(weapon);
	cl->ps.weapons[weapon] = 1;
#else
	BG_GiveWeapon(cl->ps.stats, weapon);
	G_AddEvent(ent, EV_WEAPINVCHANGE, cl->ps.stats[STAT_WEAPONS]);
#endif
	{
		const int a = weaponData[weapon].ammoIndex;
		if (a > AMMO_NONE && a < AMMO_MAX && a != AMMO_FORCE && cl->ps.ammo[a] < ammoData[a].max / 2)
		{
			cl->ps.ammo[a] = ammoData[a].max / 2;
		}
#ifdef SP_GAME
	}
	if (cl->ps.weapon != weapon && cl->ps.weapon != WP_SABER)
	{
		CG_ChangeWeapon(weapon); // in hand, to see it
#endif
	}
	Shop_Send(ent, "state", va("Bought the %s.", it->name));
	}

// Classes that don't talk (droids, animals, monsters, vehicles)
static qboolean Shop_SilentClass(const int c)
{
	switch (c)
	{
	case CLASS_VEHICLE:
	case CLASS_GONK:
	case CLASS_MOUSE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_ATST:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_SAND_CREATURE:
	case CLASS_HOWLER:
	case CLASS_MINEMONSTER:
	case CLASS_SWAMP:
		return qtrue;
	default:
		return qfalse;
	}
}

#ifdef SP_GAME
// g_utils.cpp CanUseInfrontOf (the use icon) and TryUse: this friendly NPC can be talked to now. The one check for both,
// so the icon only shows when the talk would open: the NPC's own (team, alive, not fighting, not busy, the pazaak
// challenge rules: Pzk_NPCBusy) and the player's pazaak rules (no fight, no enemy close, solid ground...: Shop_BusyReason)
qboolean G_Shop_CanTalk(const gentity_t * player, const gentity_t * npc)
{
	if (!pzkCampaignMap || !g_npcTalk || !g_npcTalk->integer || !player || player->s.number != 0 || !player->client || !npc || !npc->NPC
		|| !npc->client || npc->health <= 0 || npc->client->ps.pm_type >= PM_DEAD || Pzk_InCutscene()
		|| shopTalkWait > 0)
	{
		return qfalse;
	}
	if (npc->client->playerTeam != player->client->playerTeam && npc->client->playerTeam != TEAM_NEUTRAL)
	{
		return qfalse;
	}
	if (npc->NPC->scriptFlags & SCF_NO_RESPONSE || npc->svFlags & SVF_ICARUS_FREEZE
		|| npc->enemy && npc->enemy->health > 0 || Shop_SilentClass(npc->client->NPC_class))
	{
		return qfalse;
	}
	if (Pzk_NPCBusy(npc, player) || Shop_BusyReason(player))
	{
		return qfalse;
	}
	return qtrue;
}

// g_utils.cpp TryUse: the talk question (qtrue: asked)
qboolean G_Shop_TryTalk(gentity_t * player, const gentity_t * npc)
{
	if (!G_Shop_CanTalk(player, npc) || shopTalkNPC >= 0 || pzkRunning || pzkPendingEnt >= 0)
	{
		return qfalse;
	}
	char who[64] = {};
	Q_strncpyz(who, Pzk_NPCName(npc), sizeof who);
	for (char* q = who; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	shopTalkNPC = npc->s.number;
	gi.SendConsoleCommand(va("uishop talk \"You are talking to %s^7. What do you want to do?\" %i\n", who,
		g_pazaakAllowed && !g_pazaakAllowed->integer ? 0 : 1));
	return qtrue;
}

// Pzk_TryChallenge (a bar challenge, e.g. ns_streets): the talk question instead of the yes / no one (qtrue: asked).
// The held script goes on after the match, straight away (leave), or when the shop menu closes (buy items).
static qboolean Shop_AskBarChallenge(const gentity_t * npc, const int wager)
{
	if (!g_shop || !g_shop->integer || !g_npcTalk || !g_npcTalk->integer || shopTalkNPC >= 0 || shopIsOpen)
	{
		return qfalse;
	}
	char who[64] = {};
	Q_strncpyz(who, npc ? Pzk_NPCName(npc) : "this character", sizeof who);
	for (char* q = who; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	shopTalkBar = qtrue;
	shopTalkNPC = npc ? npc->s.number : ENTITYNUM_NONE;
	const char* text = wager > 0
		? va("You are talking to %s^7. Play pazaak for %i credits, or buy items?", who, wager)
		: va("You are talking to %s^7. What do you want to do?", who);
	gi.SendConsoleCommand(va("uishop talk \"%s\" 1\n", text));
	return qtrue;
}

// "shoptalk <1 = pazaak, 2 = shop, 0 = leave>"
static void Shop_TalkAnswer(gentity_t * ent, const int answer)
{
	if (shopTalkBar)
	{
		// a bar challenge: 1 = the bar match (Pzk_ChallengeAnswer yes), 2 = the shop, the held script waits for it
		shopTalkBar = qfalse;
		const int n = shopTalkNPC;
		shopTalkNPC = -1;
		if (answer == 2)
		{
			const gentity_t* npc = n >= 0 && n < ENTITYNUM_WORLD && g_entities[n].inuse && g_entities[n].client ? &g_entities[n] : nullptr;
			Shop_Open(ent, npc ? va("%s^7 shows you the goods.", Pzk_NPCName(npc)) : "");
			if (shopIsOpen)
			{
				shopBarHeld = qtrue;
				return;
			}
		}
		Pzk_ChallengeAnswer(ent, answer == 1 ? qtrue : qfalse);
		return;
	}
	const int n = shopTalkNPC;
	shopTalkNPC = -1;
	if (n < 0 || n >= ENTITYNUM_WORLD)
	{
		return;
	}
	gentity_t* npc = &g_entities[n];
	if (!npc->inuse || !npc->client || npc->health <= 0)
	{
		return;
	}
	if (answer == 2)
	{
		Shop_Open(ent, va("%s^7 shows you the goods.", Pzk_NPCName(npc)));
		return;
	}
	if (answer != 1)
	{
		return;
	}
	// challenge him, like the Play Pazaak key on him (G_Pazaak_ClientCommand)
	if (!Pzk_CanPlay(ent) || pzkRunning)
	{
		return;
	}
	if (g_pazaakAllowed && !g_pazaakAllowed->integer)
	{
		Pzk_Unavailable(ent, "");
		return;
	}
	const char* busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent, busy);
		return;
	}
	const char* name = Pzk_NPCName(npc);
	const char* npcBusy = Pzk_NPCBusy(npc, ent);
	if (npcBusy)
	{
		Pzk_CenterPrint(ent, va("You have challenged %s^7 to a Pazaak game.\n%s^7 %s", name, name, npcBusy));
		return;
	}
	Pzk_CenterPrint(ent, va("You have challenged %s^7 to a Pazaak game.\n%s^7 accepts.", name, name));
	Pzk_Print(ent, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", name, name));
	Pzk_Start(ent, npc, 0, Pzk_NPCCanSit(npc), nullptr);
}
#else
// The talk question with this NPC or bot would open now. The one check for the use icon (Shop_TalkHint) and the use key
// (G_Shop_TryTalk), so the icon only shows when the talk opens (DH 2026-11-02): the player's pazaak rules (no fight, no
// enemy close, solid ground...: Shop_BusyReason) and the other one's pazaak challenge rules: an NPC on the player's team
// (or neutral) who is alive, not fighting and not busy (SP Pzk_NPCBusy); a bot on the player's team, or in a game
// without teams any bot the pazaak challenge takes (not playing, not busy, not fighting someone else, not after him).
static qboolean Shop_CanTalk(gentity_t * player, gentity_t * other)
{
	if (!Shop_Cvar(&g_npcTalk) || !Shop_IsHuman(player) || !other || other == player || !other->inuse || !other->client
		|| other->health <= 0 || other->client->ps.pm_type == PM_DEAD || Shop_BusyReason(player))
	{
		return qfalse;
	}
	// (2026-12-21) Missions: not with someone who is down, nor next to one, nor while USE is still held after a revive -
	// USE revives then (held; the talk menu took the key: next to t2_rancor's downed prisoners "buy / pazaak" came up)
	if (G_MissionIsDowned(other->s.number) || G_MissionUseIsRevive(player) || Pzk_JustRevived(other))
	{
		return qfalse;
	}
	if (other->s.eType == ET_NPC)
	{
		if (shopTalkWait > 0)
		{
			return qfalse; // the opening of kejim_post / vjun1 has only just ended
		}
		if (!other->NPC || other->client->playerTeam != player->client->playerTeam && other->client->playerTeam != NPCTEAM_NEUTRAL)
		{
			return qfalse;
		}
		if (other->NPC->scriptFlags & SCF_NO_RESPONSE || other->r.svFlags & SVF_ICARUS_FREEZE || other->enemy && other->enemy->health > 0
			|| Shop_SilentClass(other->client->NPC_class))
		{
			return qfalse;
		}
		if (other->client->ps.groundEntityNum == ENTITYNUM_NONE || other->waterlevel >= 2 || other->client->ps.m_iVehicleNum)
		{
			return qfalse; // busy and cannot respond
		}
		return qtrue;
	}
	if (other->s.number < MAX_CLIENTS && other->r.svFlags & SVF_BOT)
	{
		if (level.gametype >= GT_TEAM && !OnSameTeam(player, other))
		{
			return qfalse;
		}
		if (!Pzk_CanPlay(other, qfalse) || G_Pazaak_IsPlaying(other->s.number) || Pzk_BotBusy(other) || Pzk_BotFighting(other, player)
			|| Bot_CurrentEnemy(other->s.number) == player->s.number)
		{
			return qfalse;
		}
		return qtrue;
	}
	return qfalse;
}

// Who the player would use: TryUse's trace (g_utils.c, USE_DISTANCE 64 from the eyes)
static gentity_t* Shop_UseTarget(const gentity_t * ent)
{
	trace_t tr = { 0 };
	vec3_t src = { 0 }, dest = { 0 }, fwd = { 0 };

	VectorCopy(ent->client->ps.origin, src);
	src[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
	VectorMA(src, 64.0f, fwd, dest);
	trap->Trace(&tr, src, vec3_origin, vec3_origin, dest, ent->s.number,
		MASK_OPAQUE | CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_ITEM | CONTENTS_CORPSE, qfalse, 0, 0);
	if (tr.fraction == 1.0f || tr.entityNum >= ENTITYNUM_MAX_NORMAL)
	{
		return NULL;
	}
	return &g_entities[tr.entityNum];
}

// (2026-12-26) USE is still down since the talk question was sent. TryUse runs every 100 ms while USE is held, so the
// question went out again and again; SP asks once per press
static qboolean shopTalkHeld[MAX_CLIENTS];

// The use icon (cgame CG_DrawTalkHint): FLAG_TALKHINT in ps.userInt3 while the one he faces can be talked to
static void Shop_TalkHint(gentity_t * ent)
{
	if (!(ent->client->pers.cmd.buttons & (BUTTON_USE | BUTTON_BOTUSE)))
	{
		shopTalkHeld[ent->s.number] = qfalse; // USE is let go: the next press may ask again
	}
	if (Shop_Cvar(&g_npcTalk) && !shopTalkNPC[ent->s.number] && !shopIsOpen[ent->s.number]
		&& Shop_CanTalk(ent, Shop_UseTarget(ent)))
	{
		ent->client->ps.userInt3 |= 1 << FLAG_TALKHINT;
	}
	else
	{
		ent->client->ps.userInt3 &= ~(1 << FLAG_TALKHINT);
	}
}

// what an NPC or bot is called in the menus: the Jedi Outcast types without their ending ("RodianJK2")
static const char* Shop_TalkName(const gentity_t * other)
{
	static char name[64];
	size_t len = 0;

	if (other->s.number < MAX_CLIENTS)
	{
		return other->client->pers.netname;
	}
	if (other->fullName && other->fullName[0])
	{
		return other->fullName;
	}
	Q_strncpyz(name, other->NPC_type && other->NPC_type[0] ? other->NPC_type : "this character", sizeof(name));
	len = strlen(name);
	if (len > 3 && !Q_stricmp(name + len - 3, "jk2"))
	{
		name[len - 3] = 0;
	}
	return name;
}

// opens the talk question for the player ("challenge to pazaak / buy items / leave")
static void Shop_SendTalk(const gentity_t * player, const gentity_t * other)
{
	char who[64] = { 0 };
	char* q = NULL;

	Q_strncpyz(who, Shop_TalkName(other), sizeof(who));
	for (q = who; *q; q++)
	{
		if (*q == '"')
		{
			*q = '\'';
		}
	}
	shopTalkNPC[player->s.number] = other->s.number + 1;
	shopTalkTime[player->s.number] = level.time;
	trap->SendServerCommand(player->s.number, va("pzk talk \"You are talking to %s^7. What do you want to do?\" 1", who));
}

// g_utils.c TryUse: a friendly NPC or bot asks "challenge to pazaak / buy items / leave" (qtrue: asked)
qboolean G_Shop_TryTalk(gentity_t * player, const gentity_t * npc)
{
	gentity_t* other = npc ? &g_entities[npc->s.number] : NULL;

	if (!npc || !other || !Shop_CanTalk(player, other))
	{
		return qfalse;
	}
	if (shopTalkHeld[player->s.number])
	{
		return qtrue; // this press has asked already
	}
	shopTalkHeld[player->s.number] = qtrue;
	if (other->s.number < MAX_CLIENTS)
	{
		Pzk_Face(other, player); // a bot turns to him and stands still while they talk (G_Shop_BotTalkingTo)
	}
	Shop_SendTalk(player, other);
	return qtrue;
}

// ai_main.c / g_active.c: the player a bot talks to now (the talk question, or the shop he shows) or -1. The bot stands
// still facing him with the talk balloon (2026-11-02, DH) while the player's menu is open (his talk balloon: the UI
// sends BUTTON_TALK; 1.5 s for the menu to open), he stays within 300 units, and no enemy NPC comes for either.
int G_Shop_BotTalkingTo(const int botNum)
{
	const gentity_t* bot = NULL;
	int i = 0;

	if (botNum < 0 || botNum >= MAX_CLIENTS)
	{
		return -1;
	}
	bot = &g_entities[botNum];
	if (!bot->inuse || !bot->client || !(bot->r.svFlags & SVF_BOT))
	{
		return -1;
	}
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* pl = &g_entities[i];
		const qboolean talk = shopTalkNPC[i] == botNum + 1 && level.time - shopTalkTime[i] < 60000 ? qtrue : qfalse;

		if (!talk && !(shopIsOpen[i] && shopPartner[i] == botNum + 1))
		{
			continue;
		}
		if (!pl->inuse || !pl->client || pl->health <= 0 || pl->client->pers.connected != CON_CONNECTED
			|| talk && level.time - shopTalkTime[i] >= 1500 && !(pl->client->ps.eFlags & EF_TALK)
			|| !talk && !(pl->client->ps.eFlags & EF_TALK)
			|| DistanceSquared(pl->r.currentOrigin, bot->r.currentOrigin) > 300.0f * 300.0f
			|| bot->health <= 0 || Pzk_BotBusy(bot) || Pzk_EnemyNear(pl))
		{
			continue;
		}
		return i;
	}
	return -1;
}

// "shoptalk <1 = pazaak, 2 = shop, 0 = leave>"
static void Shop_TalkAnswer(gentity_t * ent, const int answer)
{
	const int n = shopTalkNPC[ent->s.number] - 1;
	gentity_t* npc = NULL;
	const char* busy = NULL;
	const char* name = NULL;

	shopTalkNPC[ent->s.number] = 0;
	if (n < 0 || n >= ENTITYNUM_MAX_NORMAL)
	{
		return;
	}
	npc = &g_entities[n];
	if (!npc->inuse || !npc->client || npc->health <= 0)
	{
		return;
	}
	if (n < MAX_CLIENTS)
	{
		// a bot (2026-11-02): the shop, or he sits in for the AI, as the Play Pazaak key on him (Pzk_Challenge)
		if (!(npc->r.svFlags & SVF_BOT))
		{
			return;
		}
		if (answer == 2)
		{
			Shop_Open(ent, va("%s^7 shows you the goods.", npc->client->pers.netname));
			shopPartner[ent->s.number] = shopIsOpen[ent->s.number] ? n + 1 : 0;
			return;
		}
		if (answer != 1 || !Pzk_CanPlay(ent, qtrue) || G_Pazaak_IsPlaying(ent->s.number))
		{
			return;
		}
		const char* busy = Pzk_BusyReason(ent);
		if (busy)
		{
			Pzk_Unavailable(ent->s.number, busy);
			return;
		}
		if (!Pzk_CanPlay(npc, qfalse) || G_Pazaak_IsPlaying(npc->s.number) || Pzk_BotBusy(npc) || Pzk_BotFighting(npc, ent))
		{
			Pzk_Print(ent->s.number, va("^5Pazaak:^7 %s^7 is busy and cannot respond. Try later.", npc->client->pers.netname));
			return;
		}
		Pzk_Print(ent->s.number, va("^5Pazaak:^7 You have challenged %s^7 to a Pazaak game. %s^7 accepts.", npc->client->pers.netname, npc->client->pers.netname));
		Pzk_StartMatch(ent, NULL, npc->client->pers.netname, npc);
		return;
	}
	name = Shop_TalkName(npc);
	if (answer == 2)
	{
		Shop_Open(ent, va("%s^7 shows you the goods.", name));
		return;
	}
	if (answer != 1 || !Pzk_CanPlay(ent, qtrue))
	{
		return;
	}
	// challenge him: an NPC lends his name to the AI (Pzk_StartMatch)
	if (G_Pazaak_IsPlaying(ent->s.number))
	{
		Pzk_Print(ent->s.number, "^5Pazaak:^7 you are already playing.");
		return;
	}
	busy = Pzk_BusyReason(ent);
	if (busy)
	{
		Pzk_Unavailable(ent->s.number, busy);
		return;
	}
	Pzk_StartMatch(ent, NULL, name, NULL);
}
#endif

// The shop's commands (G_Pazaak_ClientCommand passes them on): shop, shopbuy, shoptalk, shopclosed, shopcredits (cheat)
static qboolean Shop_ClientCommand(gentity_t * ent, const char* cmd)
{
#ifdef SP_GAME
	if (!ent || !ent->client || ent->s.number != 0)
	{
		return qfalse;
	}
	if (!Q_stricmp(cmd, "shop"))
	{
		if (!pzkCampaignMap)
		{
			gi.SendServerCommand(ent->s.number, va("pzkcp \"The shop is unavailable.\n%s\"", pzkNotCampaign));
			return qtrue;
		}
#else
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (!Shop_IsHuman(ent))
	{
		return qfalse;
	}
	trap->Argv(1, arg, sizeof(arg));
	if (!Q_stricmp(cmd, "shop"))
	{
#endif
		Shop_Open(ent, "");
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shopbuy"))
	{
#ifdef SP_GAME
		Shop_Buy(ent, atoi(gi.argv(1)));
#else
		Shop_Buy(ent, atoi(arg));
#endif
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shoptalk"))
	{
#ifdef SP_GAME
		Shop_TalkAnswer(ent, atoi(gi.argv(1)));
#else
		Shop_TalkAnswer(ent, atoi(arg));
#endif
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shopclosed"))
	{
#ifdef SP_GAME
		shopIsOpen = qfalse; // the player closed the menu
		Shop_ReleaseBar(ent);
#else
		shopIsOpen[ent->s.number] = 0; // the player closed the menu
#endif
		return qtrue;
	}
	if (!Q_stricmp(cmd, "shopcredits"))
	{
		// shopcredits [amount] (cheat): shows, or sets, the credits
#ifdef SP_GAME
		if (gi.argc() > 1)
		{
			if (!g_cheats || !g_cheats->integer)
			{
				Shop_Print(ent, "Cheats are not enabled on this server.");
				return qtrue;
			}
			ent->client->ps.persistant[PERS_CREDITS] = 0;
			Shop_AddCredits(ent, atoi(gi.argv(1)));
		}
		Shop_Print(ent, va("Credits: %i", ent->client->ps.persistant[PERS_CREDITS]));
#else
		if (arg[0])
		{
			if (!(ent->r.svFlags & SVF_ADMIN)) // cheats: admins only (2026-12-24)
			{
				Pzk_Print(ent->s.number, "Only admins can use cheats.");
				return qtrue;
			}
			ent->client->pers.shopCredits = 0;
			Shop_AddCredits(ent, atoi(arg));
		}
		Pzk_Print(ent->s.number, va("Credits: %i", ent->client->pers.shopCredits));
#endif
		return qtrue;
	}
	return qfalse;
	}

#ifndef SP_GAME
// ---------------------------------------------------------------------------------------------------------------
// The bar patrons' question (2026-12-22, Jace: "add the pazaak / shop open feature when talking to patrons of the bar"),
// as SP's challenge before a map's own scripts (code/game/g_pazaak.cpp G_Pazaak_InterceptScript; ns_streets' three tables).
// SP's list: PZK_ASK_FILE, "<map> <script> [opponent targetname] [wager]"; without the file the same three tables.
// SP holds the listed script until the answer. A server can't: the talk goes on, and the talk menu opens for the player
// who came to the table, a moment later (Kyle's line comes first). Each player is asked once per table and map.
// The listed scripts are run( ) by a trigger's script (bar_conv1 runs bar_conv1b), and the game only sees the trigger's:
// it belongs to a line if it is the listed one or has its name in it. Missions only, bots are not asked.
// ---------------------------------------------------------------------------------------------------------------
#define PZK_ASK_FILE	"ext_data/MD_pazaak_challenges.dat"
#define PZK_ASK_MAX		32		// lines for one map (a bit each in pzkAsked)
#define PZK_ASK_DELAY	2500	// after the trigger: Kyle's line
#define PZK_ASK_TIME	8000	// and no longer than this (he jumps about, another menu is open)
#define PZK_ASK_RANGE	384		// still this close to the opponent

typedef struct
{
	char script[MAX_QPATH];
	char opponent[64];
} pzkAsk_t;

static pzkAsk_t pzkAsks[PZK_ASK_MAX];
static int pzkNumAsks = -1;                  // -1 = the list was not read yet
static signed char pzkAskOfEnt[MAX_GENTITIES]; // per trigger: line + 1, 0 = not looked up yet, -1 = none
static unsigned int pzkAsked[MAX_CLIENTS];   // per client: the lines he was asked
static int pzkAskPending[MAX_CLIENTS];       // per client: line + 1 of the question to open
static int pzkAskAt[MAX_CLIENTS];            // ... and when

static void Pzk_AskInit(void)
{
	pzkNumAsks = -1;
	memset(pzkAskOfEnt, 0, sizeof(pzkAskOfEnt));
	memset(pzkAsked, 0, sizeof(pzkAsked));
	memset(pzkAskPending, 0, sizeof(pzkAskPending));
	memset(pzkAskAt, 0, sizeof(pzkAskAt));
}

static void Pzk_AskClientGone(const int clientNum)
{
	if (clientNum >= 0 && clientNum < MAX_CLIENTS)
	{
		pzkAsked[clientNum] = 0;
		pzkAskPending[clientNum] = 0;
	}
}

// a script name as the list has it: lower case, no script folder, no extension, forward slashes
static void Pzk_AskScriptName(const char* in, char* out, const int size)
{
	static const char* const folders[] = { "scriptsmp/", "scriptsjk2/", "scripts/" };
	char tmp[MAX_QPATH] = { 0 };
	const char* s = tmp;
	char* c = NULL;
	int i = 0;

	Q_strncpyz(tmp, in, sizeof(tmp));
	for (c = tmp; *c; c++)
	{
		*c = *c == '\\' ? '/' : (char)tolower((unsigned char)*c);
	}
	for (i = 0; i < (int)ARRAY_LEN(folders); i++)
	{
		if (!Q_strncmp(tmp, folders[i], strlen(folders[i])))
		{
			s = tmp + strlen(folders[i]);
			break;
		}
	}
	Q_strncpyz(out, s, size);
	c = strrchr(out, '.');
	if (c && !strchr(c, '/'))
	{
		*c = 0;
	}
}

// reads a small file as text (its zero bytes, a script has them, become spaces); its length, 0 = none
static int Pzk_AskReadFile(const char* name, char* buf, const int size)
{
	fileHandle_t f = 0;
	int len = trap->FS_Open(name, &f, FS_READ);
	int i = 0;

	if (!f)
	{
		return 0;
	}
	if (len <= 0)
	{
		trap->FS_Close(f);
		return 0;
	}
	if (len > size - 1)
	{
		len = size - 1;
	}
	trap->FS_Read(buf, len, f);
	trap->FS_Close(f);
	for (i = 0; i < len; i++)
	{
		if (!buf[i])
		{
			buf[i] = ' ';
		}
	}
	buf[len] = 0;
	return len;
}

static void Pzk_AskLoad(void)
{
	static const char* const tables =
		"ns_streets ns_streets/bar_conv1b cinematic15_patron3\n"
		"ns_streets ns_streets/bar_conv3b table2_thug\n"
		"ns_streets ns_streets/bar_conv4b table3_thug\n";
	static char buf[16384];
	char map[MAX_QPATH] = { 0 };
	const char* p = buf;

	if (pzkNumAsks >= 0)
	{
		return;
	}
	pzkNumAsks = 0;
	if (!Pzk_AskReadFile(PZK_ASK_FILE, buf, sizeof(buf)))
	{
		Q_strncpyz(buf, tables, sizeof(buf));
	}
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	while (*p && pzkNumAsks < PZK_ASK_MAX)
	{
		char line[256] = { 0 }, lmap[MAX_QPATH] = { 0 }, script[MAX_QPATH] = { 0 }, opponent[64] = { 0 };
		char* comment = NULL;
		int n = 0;

		while (*p && *p != '\n')
		{
			if (n < (int)sizeof(line) - 1)
			{
				line[n++] = *p;
			}
			p++;
		}
		if (*p)
		{
			p++;
		}
		comment = strstr(line, "//");
		if (comment)
		{
			*comment = 0;
		}
		if (sscanf(line, "%63s %63s %63s", lmap, script, opponent) < 2 || Q_stricmp(lmap, map))
		{
			continue;
		}
		Pzk_AskScriptName(script, pzkAsks[pzkNumAsks].script, sizeof(pzkAsks[0].script));
		Q_strncpyz(pzkAsks[pzkNumAsks].opponent, opponent[0] ? opponent : "*", sizeof(pzkAsks[0].opponent));
		pzkNumAsks++;
	}
}

// the line a trigger belongs to: its script is the listed one, or runs it (line + 1, -1 = none)
static int Pzk_AskFind(const char* script)
{
	static const char* const folders[] = { "scriptsmp", "scriptsjk2", "scripts" };
	static char buf[16384];
	char name[MAX_QPATH] = { 0 };
	int i = 0, k = 0;

	Pzk_AskScriptName(script, name, sizeof(name));
	for (i = 0; i < pzkNumAsks; i++)
	{
		if (!Q_stricmp(name, pzkAsks[i].script))
		{
			return i + 1;
		}
	}
	for (k = 0; k < (int)ARRAY_LEN(folders); k++)
	{
		if (!Pzk_AskReadFile(va("%s/%s.IBI", folders[k], name), buf, sizeof(buf)))
		{
			continue;
		}
		for (i = 0; i < pzkNumAsks; i++)
		{
			if (Q_stristr(buf, pzkAsks[i].script))
			{
				return i + 1;
			}
		}
		return -1;
	}
	return -1;
}

// g_trigger.c multi_trigger_run: a trigger is about to run its script. The players in it are asked (not its activator
// alone: the trigger then waits for all, and the first one in it would be its activator each time).
void G_Pazaak_TriggerRan(const gentity_t * trigger)
{
	int i = 0, ask = 0;

	if (!G_IsMission() || !trigger || !trigger->behaviorSet[BSET_USE] || !trigger->behaviorSet[BSET_USE][0])
	{
		return;
	}
	Pzk_AskLoad();
	if (pzkNumAsks <= 0)
	{
		return;
	}
	if (!pzkAskOfEnt[trigger->s.number])
	{
		pzkAskOfEnt[trigger->s.number] = (signed char)Pzk_AskFind(trigger->behaviorSet[BSET_USE]);
	}
	ask = pzkAskOfEnt[trigger->s.number];
	if (ask <= 0)
	{
		return;
	}
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (!ent->inuse || !Shop_IsHuman(ent) || pzkAskPending[i] || pzkAsked[i] & 1u << (ask - 1) || !Pzk_CanPlay(ent, qfalse)
			|| ent != trigger->activator && !G_BoundsOverlap(ent->r.absmin, ent->r.absmax, trigger->r.absmin, trigger->r.absmax))
		{
			continue;
		}
		pzkAskPending[i] = ask;
		pzkAskAt[i] = level.time + PZK_ASK_DELAY;
	}
}

// may this one be asked for a match, or for his goods, now? (the map makes the patrons enemies who do nothing, and not solid)
static qboolean Pzk_AskOpponentOK(const gentity_t * npc, const gentity_t * player)
{
	return npc && npc->inuse && npc->client && npc->NPC && npc->health > 0 && !(npc->s.eFlags & EF_NODRAW)
		&& !(npc->r.svFlags & SVF_NOCLIENT) && !(npc->enemy && npc->enemy->health > 0) && !Shop_SilentClass(npc->client->NPC_class)
		&& Distance(npc->r.currentOrigin, player->r.currentOrigin) <= PZK_ASK_RANGE ? qtrue : qfalse;
}

// the opponent of a line: the named NPC, or ("*") the nearest one
static gentity_t* Pzk_AskOpponent(const pzkAsk_t * ask, const gentity_t * player)
{
	const qboolean any = !Q_stricmp(ask->opponent, "*") ? qtrue : qfalse;
	gentity_t* best = NULL;
	float best_dist = PZK_ASK_RANGE + 1.0f;
	int i = 0;

	for (i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* npc = &g_entities[i];
		float dist = 0.0f;

		if (!Pzk_AskOpponentOK(npc, player)
			|| !any && Q_stricmp(npc->targetname, ask->opponent) && Q_stricmp(npc->script_targetname, ask->opponent))
		{
			continue;
		}
		dist = Distance(npc->r.currentOrigin, player->r.currentOrigin);
		if (dist < best_dist)
		{
			best_dist = dist;
			best = npc;
		}
	}
	return best;
}

// every frame: opens the questions that are due
static void Pzk_AskFrame(void)
{
	int i = 0;

	for (i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* ent = &g_entities[i];
		const int ask = pzkAskPending[i];
		gentity_t* npc = NULL;

		if (!ask || level.time < pzkAskAt[i])
		{
			continue;
		}
		if (!Shop_IsHuman(ent) || !Pzk_CanPlay(ent, qfalse) || !Shop_Cvar(&g_npcTalk) || level.time > pzkAskAt[i] + PZK_ASK_TIME)
		{
			pzkAskPending[i] = 0; // not now: he is asked when he comes to the table again
			continue;
		}
		if (shopIsOpen[i] || Shop_BusyReason(ent))
		{
			continue; // in a moment
		}
		pzkAskPending[i] = 0;
		npc = Pzk_AskOpponent(&pzkAsks[ask - 1], ent);
		if (!npc)
		{
			continue; // he went away, or the patron did
		}
		pzkAsked[i] |= 1u << (ask - 1);
		Shop_SendTalk(ent, npc);
	}
}
#endif