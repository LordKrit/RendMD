#pragma once

// Functions and variables that more than one file uses, by the file they are in.
// A file does not declare them itself: a new one comes here, once.

// AI_AssassinDroid.c
void bubble_shield_update();

// AI_Atst.c
void NPC_ATST_Precache();

// AI_BobaFett.c
void Boba_FireDecide(void);
void Boba_Precache(void);

// AI_Droid.c
void NPC_Gonk_Precache();
void NPC_Mouse_Precache();
void NPC_Protocol_Precache();
void NPC_R2D2_Precache();
void NPC_R5D2_Precache();

// AI_GalakMech.c
void NPC_GalakMech_Precache();

// AI_Howler.c
void NPC_Howler_Precache();

// AI_ImperialProbe.c
void NPC_Probe_Precache();

// AI_Interrogator.c
void NPC_Interrogator_Precache();

// AI_Jedi.c
void NPC_CheckEvasion(void);
qboolean NPC_MoveDirClear(int forwardmove, int rightmove, qboolean reset);
void npc_rosh_dark_precache();
void npc_shadow_trooper_precache();

// AI_Mark1.c
void NPC_Mark1_Precache();

// AI_Mark2.c
void NPC_Mark2_Precache();

// AI_MineMonster.c
void NPC_MineMonster_Precache();

// AI_Remote.c
void NPC_Remote_Precache();

// AI_Seeker.c
void NPC_Seeker_Precache();

// AI_Sentry.c
void NPC_Sentry_Precache();

// AI_Stormtrooper.c
void NPC_BSST_Patrol(void);

// AI_Wampa.c
void NPC_Wampa_Precache();

// bg_panimate.c
qboolean BG_FullBodyEmoteAnim(int anim);
qboolean BG_FullBodyTauntAnim(int anim);
int BG_InGrappleMove(int anim);
qboolean BG_IsAlreadyinTauntAnim(int anim);
qboolean BG_SaberSprintAnim(int anim);
qboolean BG_SprintAnim(int anim);
qboolean BG_WeaponSprintAnim(int anim);
qboolean PM_CanRollFromSoulCal(const playerState_t* ps);
qboolean PM_DeathCinAnim(int anim);
qboolean PM_FaceProtectAnim(int anim);
qboolean PM_GetupAnimNoMove(int legs_anim);
qboolean PM_InAirKickingAnim(int anim);
qboolean PM_InAnimForSaberMove(int anim, int saberMove);
qboolean PM_InAttackRoll(int anim);
qboolean PM_InCartwheel(const int anim);
qboolean PM_KnockDownAnim(const int anim);
qboolean PM_KnockDownAnimExtended(int anim);
qboolean PM_LockedAnim(int anim);
qboolean PM_NPCRandomDFAAllowed();
qboolean PM_SaberDoDamageAnim(int anim);
qboolean PM_SaberInAttackPure(int move);
qboolean PM_SaberInBounce(int move);
qboolean PM_SaberInBrokenParry(int move);
qboolean PM_SaberInDamageMove(int move);
qboolean PM_SaberInKillMove(int move);
qboolean PM_SaberInKnockaway(int move);
qboolean PM_SaberInnonblockableAttack(int anim);
qboolean PM_SaberInParry(int move);
qboolean PM_SaberInReflect(int move);
qboolean PM_SaberInReturn(int move);
qboolean PM_SaberInStart(int move);
qboolean PM_SaberInTransition(int move);
qboolean PM_SaberInTransitionAny(int move);
qboolean PM_StabDownAnim(int anim);
qboolean PM_StaggerAnim(int anim);
qboolean PM_StandingAnim(int anim);
qboolean PM_SuperBreakLoseAnim(const int anim);
qboolean PM_SuperBreakWinAnim(const int anim);

// bg_pmove.c
qboolean BG_InFlipBack(int anim);
qboolean BG_InKnockDown(const int anim);
qboolean BG_InSlowBounce(const playerState_t* ps);
void PM_AddBlockFatigue(playerState_t* ps, int fatigue);
void PM_AddFatigue(playerState_t* ps, int fatigue);
qboolean PM_BoltBlockingAnim(const int anim);
qboolean PM_CrouchAnim(const int anim);
qboolean PM_DodgeAnim(int anim);
qboolean PM_DodgeHoldAnim(int anim);
qboolean PM_Dyinganim(const playerState_t* ps);
qboolean PM_ForceAnim(int anim);
qboolean PM_InForceGetUp(const playerState_t* ps);
qboolean PM_InGetUp(const playerState_t* ps);
qboolean PM_InKnockDown(const playerState_t* ps);
qboolean PM_InRoll(const playerState_t* ps);
qboolean PM_InSlopeAnim(int anim);
qboolean PM_MeleeblockAnim(int anim);
qboolean PM_PainAnim(const int anim);
qboolean PM_ReloadAnim(const int anim);
qboolean PM_RestAnim(const int anim);
qboolean PM_RollingAnim(const int anim);
qboolean PM_RunningAnim(const int anim);
qboolean PM_SaberDrawPutawayAnim(const int anim);
qboolean PM_SaberInBashedAnim(int anim);
qboolean PM_SaberInMassiveBounce(int move);
qboolean PM_Saberinstab(int move);
qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps);
qboolean PM_SaberStanceAnim(int anim);
qboolean PM_SpinningAnim(const int anim);
qboolean PM_WalkingAnim(const int anim);
qboolean PM_WalkingOrRunningAnim(int anim);
qboolean PM_WeponRestAnim(const int anim);

// bg_saber.c
qboolean PM_SaberKataDone(const int curmove, const int newmove);

// bg_vehicleLoad.c
void BG_VehicleLoadParms();

// g_main.c
extern int eventClearTime;
extern int killPlayerTimer;

// g_mover.c
qboolean G_EntIsDoor(int entityNum);
qboolean G_EntIsUnlockedDoor(int entityNum);

// NPC.c
void NPC_BehaviorSet_Default(int b_state);

// NPC_behavior.c
qboolean NPC_CheckSurrender(void);

// NPC_combat.c
void NPC_AimAdjust(int change);
void NPC_CheckGetNewWeapon(void);

// NPC_senses.c
qboolean G_ClearLineOfSight(const vec3_t point1, const vec3_t point2, int ignore, int clipmask);

// NPC_sounds.c
void NPC_AngerSound(void);

// NPC_spawn.c
extern qboolean showBBoxes;

// NPC_stats.c
extern stringID_table_t FPTable[];
void NPC_PrecacheAnimationCFG(const char* npc_type);
saber_colors_t TranslateSaberColor(const char* name);

// NPC_utils.c
float NPC_EnemyRangeFromBolt(int bolt_index);

// Q3_Interface.cpp
extern stringID_table_t BSTable[];
extern qboolean player_locked;
void Q3_SetParm(int entID, int parmNum, const char* parmValue);
extern stringID_table_t WPTable[];

// SpeederNPC.c
float BG_VehApproachAngle(float cur, float target, float maxRate, float gain, float dt);
qboolean BG_VehicleModern(const Vehicle_t* p_veh);
void BG_VehModernThrottle(const Vehicle_t* p_veh, playerState_t* ps, float speedInc, float speedIdleDec, float speedIdle, float speedMin, qboolean boosting, float* speedMax);

// WalkerNPC.c
float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw);

// wp_saber.c
extern int parryDebounce[];
int WP_MissileBlockForBlock(int saber_block);

// wp_saberblocking.c
int G_DynSkill(int base);

// wp_saberLoad.c
qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);
void WP_SaberLoadParms();

#ifdef SP_GAME
#include "game/wp_saber.h"
#else
// AI_Jedi.c
qboolean Jedi_SmartDFAOn(void);

// ai_main.c
int Bot_CurrentEnemy(int client);
qboolean Bot_DFAWanted(const int client);
qboolean Bot_StabDownWanted(const int client);

// ai_wpnav.c
void G_TestLine(vec3_t start, vec3_t end, int color, int time);
extern int gWPNum;
void LoadPath_ThisLevel(void);

// AnimalNPC.c
void G_CreateAnimalNPC(Vehicle_t** p_veh, const char* strAnimalType);

// bg_g2_utils.c
qboolean BG_GetRootSurfNameWithVariant(void* ghoul2, const char* rootSurfName, char* return_surf_name, int return_size);

// bg_misc.c
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);
gitem_t* BG_FindItemForAmmo(const ammo_t ammo);
qboolean BG_IsValidCharacterModel(const char* model_name, const char* skin_name);

// bg_pangles.c
int G_MinGetUpTime(playerState_t* ps);

// bg_panimate.c
qboolean BG_KnockDownAnim(int anim);
void BG_SetAnim(playerState_t* ps, const animation_t* animations, int setAnimParts, int anim, int setAnimFlags);
void BG_SetLegsAnimTimer(playerState_t* ps, int time);
void BG_SetTorsoAnimTimer(playerState_t* ps, int time);
int BG_BobaFlameAnim(const entityState_t* s, int animIndex);
int PM_BobaFlameAnim(void);
saberMoveName_t PM_BrokenParryForParry(int move);
qboolean PM_InKnockDownOnly(int anim);
qboolean PM_InOnGroundAnim(const int anim);
saberMoveName_t PM_KnockawayForParry(int move);
int PM_PowerLevelForSaberAnim(const playerState_t* ps);
saberMoveName_t PM_SaberBounceForAttack(int move);
qboolean PM_SaberInSmashdown(saberMoveName_t saberMove);
float PM_WaterDeathFrame(const playerState_t* ps, const animation_t* anims);
extern saberMoveName_t transitionMove[Q_NUM_QUADS][Q_NUM_QUADS];

// bg_pmove.c
qboolean BG_InForcePose(const playerState_t* ps);
qboolean BG_SabersOff(const playerState_t* ps);
extern bgEntity_t* pm_entSelf;
qboolean PM_InSlapDown(const playerState_t* ps);
int PM_PullAttackTarget(const playerState_t* ps);
qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, const int animSetIndex);
void PM_SetPMViewAngle(playerState_t* ps, vec3_t angle, const usercmd_t* ucmd);
qboolean PM_TooHeavyToPull(int npcClass);

// bg_saber.c
qboolean BG_CheckIncrementLockAnim(const int anim, const int win_or_lose);

// bg_saga.c
int BG_SiegeGetPairedValue(const char* buf, char* key, char* outbuf);

// bg_vehicleLoad.c
void BG_GetVehicleModelName(char* modelName, const char* vehicleName, size_t len);
const char* BG_VehicleSkinName(const char* skinList, int entNum);

// cg_camera.c
extern qboolean in_camera;

// FighterNPC.c
qboolean FighterIsLanded(const Vehicle_t* p_veh, const playerState_t* parent_ps);
void G_CreateFighterNPC(Vehicle_t** p_veh, const char* strType);

// g_active.c
qboolean Bot_Is_Saber_ClassNum(const int botclass);

// g_breakable.c
qboolean G_EntIsBreakable(const int entityNum);

// g_ICARUScb.c
qboolean G_CameraSkipped(void);
void G_DebugPrint(int level, const char* format, ...);
qboolean G_IsMission(void);
qboolean G_MissionFastSkip(void);
qboolean G_MissionInCutscene(void);
qboolean G_MissionJoinMenuChange(int clientNum);
qboolean G_MissionJoinMenuSpot(vec3_t origin, vec3_t angles);
int G_MissionLightSide(void);
qboolean G_MissionReplayBlocksScript(const char* script);
void G_MissionSetSide(int team, int enemy);
qboolean G_MissionSolo(void);
qboolean G_MissionStoryGear(void);
extern qboolean inGameCinematic;
void UpdatePlayerScriptTarget(void);

// g_inventory.c
qboolean INV_SecurityKeyCheck(const char* keyname);
void INV_SecurityKeyTake(const char* keyname);

// g_main.c
int BG_GetTime(void);
void CheckExitRules(void);
extern int g_TimeSinceLastFrame;
void LogExit(const char* string);

// g_misc.c
void Precashe_Key(void);

// g_nav.c
void G_DrawEdge(vec3_t start, vec3_t end, int type);

// g_saga.c
extern qboolean gSiegeRoundBegun;
extern qboolean gSiegeRoundEnded;

// g_target.c
qboolean CheckforGoodSpawnPoint(vec3_t location, qboolean playersolidcheck);
const char* G_MissionCampaign(const char* map);

// g_team.c
qboolean SPSpawnpointCheck(vec3_t spawnloc);

// g_usable.c
qboolean G_EntIsRemovableUsable(int entNum);

// g_utils.c
void G_AllocateVehicleObject(Vehicle_t** p_veh);

// g_weapon.c
extern vec3_t muzzle;
int WP_SPSkillDamage(const int easy, const int normal, const int hard);

// g_weather.c
const bgWeatherState_t* G_ServerWeather(void);

// NPC_senses.c
qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, const int hFOV, const int vFOV);

// NPC_stats.c
qboolean NPC_UseSPParms(void);
extern stringID_table_t TeamTable[];

// NPC_utils.c
qboolean InPlayersPVS(vec3_t point);

// q_math.c
float ShortestLineSegBewteen2LineSegs(vec3_t start1, vec3_t end1, vec3_t start2, vec3_t end2, vec3_t close_pnt1, vec3_t close_pnt2);

// SpeederNPC.c
void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType);

// WalkerNPC.c
void G_CreateWalkerNPC(Vehicle_t** p_veh, const char* strAnimalType);

// wp_saber.c
qboolean BG_SaberInPartialDamageMove(const playerState_t* ps, const int AnimIndex);
int G_GetParryForBlock(const int block);

// wp_saberLoad.c
qboolean BG_SaberIsCrossguard(const saberInfo_t* saber);
void WP_RemoveSaber(saberInfo_t* sabers, int saberNum);
qboolean WP_SaberStyleValidForSaber(const saberInfo_t* saber1, const saberInfo_t* saber2, int saberHolstered, int saberAnimLevel);
void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);
qboolean WP_UseFirstValidSaberStyle(const saberInfo_t* saber1, const saberInfo_t* saber2, int saberHolstered, int* saberAnimLevel);

// elsewhere
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
#endif

#ifdef _GAME
// AI_AssassinDroid.c
qboolean Droideka_IsNPC(const gentity_t* ent);
void Droideka_ShieldOff(gentity_t* self);
void Droideka_ShieldOn(gentity_t* self);

// AI_BobaFett.c
qboolean Boba_Class(const gentity_t* self);
void Boba_FireWristMissile(gentity_t* self, int whichMissile);
#endif

#ifndef _CGAME
// AI_BobaFett.c
qboolean Boba_Flying(const gentity_t* self);
void Boba_FlyStart(gentity_t* self);
void Boba_FlyStop(gentity_t* self);
#endif
#ifdef SP_GAME
void Boba_StopFlameThrower(const gentity_t* self);
#endif

#ifndef _CGAME
// AI_BobaFett.c
qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir, qboolean force_knockdown);

// AI_Character.c
qboolean Calo_Nord(const gentity_t* self);
qboolean jedi_is_kick_resistant(gentity_t* self);
qboolean jedi_jedi_master_low(const gentity_t* self);
qboolean jedi_win_po(const gentity_t* self);
#endif

#ifdef SP_GAME
qboolean Char_Dual_Pistols(const gentity_t* self);
qboolean char_has_beskar_armor(const gentity_t* self);
qboolean char_is_force_user_attacker(const gentity_t* self);
qboolean droideka_npc(const gentity_t* ent);
qboolean Grievious_Classes(const gentity_t* self);
qboolean HeIsJedi(const gentity_t* ent);

// AI_HazardTrooper.c
bool NPC_IsTrooper(const gentity_t* actor);
void NPC_LeaveTroop(const gentity_t* actor);
#elif !defined(_CGAME)
// AI_Default.c
void npc_check_speak(gentity_t* speaker_npc);

// AI_HazardTrooper.c
qboolean NPC_IsTrooper(const gentity_t* self);
#endif

#ifndef _CGAME
// AI_Jedi.c
void jedi_ambush(gentity_t* self);
void jedi_cloak(gentity_t* self);
qboolean jedi_cultist_destroyer(const gentity_t* self);
void jedi_decloak(gentity_t* self);
#endif
#ifdef _GAME
qboolean Jedi_DFAStyle(const gentity_t* self);
#endif
#ifndef _CGAME
qboolean Jedi_DFAWanted(gentity_t* self);
#endif
#ifdef _GAME
qboolean jedi_being_drained(const gentity_t* ent);
qboolean jedi_being_grasped(const gentity_t* ent);
qboolean jedi_npc_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc);
#endif
#ifndef _CGAME
void jedi_play_blocked_push_sound(const gentity_t* self);
void jedi_play_deflect_sound(const gentity_t* self);
#endif
#ifdef SP_GAME
qboolean jedi_saber_busy(const gentity_t* self);
#endif
#ifndef _CGAME
qboolean Jedi_StabDownWanted(gentity_t* self);
qboolean jedi_stop_knockdown(gentity_t* self, const vec3_t push_dir);
qboolean jedi_waiting_ambush(const gentity_t* self);
qboolean npc_is_dark_jedi(const gentity_t* self);
qboolean npc_is_light_jedi(const gentity_t* self);
#endif
#ifdef SP_GAME
void player_Decloak(gentity_t* self);
#elif !defined(_CGAME)
void player_cloak(gentity_t* self);
#endif
#ifndef _CGAME
qboolean Rosh_BeingHealed(const gentity_t* self);
#endif
#ifdef _GAME
void Sphereshield_Off(gentity_t* self);
void Sphereshield_On(gentity_t* self);
#endif

#ifndef _CGAME
// AI_RocketTrooper.c
qboolean RT_Flying(const gentity_t* self);
void RT_FlyStart(gentity_t* self);
void RT_FlyStop(gentity_t* self);

// AI_Stormtrooper.c
void Noghri_StickTracenew(gentity_t* self);
void Saboteur_Cloak(gentity_t* self);

// AI_Tusken.c
qboolean G_TuskenAttackAnimDamage(gentity_t* self);
void Tusken_StaffTracenew(gentity_t* self);
#endif

#ifndef _CGAME
// bg_pangles.c
qboolean PM_AdjustAnglesToPuller(gentity_t* ent, const gentity_t* puller, usercmd_t* ucmd, qboolean face_away);
#endif

#ifdef SP_GAME
// bg_misc.c
gitem_t* FindItemForAmmo(ammo_t ammo);

// bg_pangles.c
int G_MinGetUpTime(const gentity_t* ent);
qboolean PM_AdjustAnglesForSpinningFlip(gentity_t* ent, usercmd_t* ucmd, qboolean angles_only);
qboolean PM_AdjustAnglesToGripper(gentity_t* gent, usercmd_t* cmd);

// bg_panimate.c
qboolean BG_InDeathAnim(int anim);
int PM_BobaFlameAnim(const gentity_t* ent);
float pm_get_time_scale_mod(const gentity_t* gent);
qboolean PM_HasAnimation(const gentity_t* ent, int animation);
qboolean PM_InKataAnim(int anim);
qboolean PM_InOnGroundAnim(playerState_t* ps);
qboolean PM_KickingAnim(int anim);
qboolean PM_KickMove(int move);
int PM_PickAnim(const gentity_t* self, int min_anim, int max_anim);
int PM_PowerLevelForSaberAnim(const playerState_t* ps, int saberNum = 0);
saberMoveName_t PM_SaberFlipOverAttackMove();
qboolean PM_SaberInAttack(int move);
qboolean PM_SaberInIdle(int move);
qboolean PM_SaberInKata(saberMoveName_t saberMove);
qboolean PM_SaberInSpecialAttack(const int anim);
extern float pm_setAnimStartQ;
void PM_SetLegsAnimTimer(gentity_t* ent, int* legs_anim_timer, int time);
void PM_SetTorsoAnimTimer(gentity_t* ent, int* torso_anim_timer, int time);
float PM_WaterDeathFrame(const gentity_t* gent);
#endif

#ifndef _CGAME
// bg_panimate.c
qboolean WP_SaberAttacking(const gentity_t* self);
#endif

#ifdef SP_GAME
// bg_pmove.c
qboolean BG_LedgePullAnim(int anim);
#endif

#ifndef _CGAME
// bg_pmove.c
qboolean FlyingCreature(const gentity_t* ent);
void G_GunStancePlay(gentity_t* ent, int clip);
void G_GunStanceReloadClip(gentity_t* ent);
qboolean PM_DroidMelee(int npc_class);
#endif
#ifdef SP_GAME
void PM_CmdForRoll(playerState_t* ps, usercmd_t* p_cmd);
qboolean PM_ControlledByPlayer();
qboolean PM_FlippingAnim(const int anim);
qboolean PM_GunStanceStanding(const gentity_t* ent, const usercmd_t* cmd, int* gun_class);
qboolean PM_InForceFall();
qboolean PM_InReboundHold(int anim);
qboolean PM_InReboundJump(int anim);
qboolean PM_InSpecialJump(const int anim);
qboolean PM_LandingAnim(int anim);
qboolean PM_MeleeblockHoldAnim(int anim);
qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps);
qboolean PM_SpinningSaberAnim(const int anim);
qboolean PM_StrafeAnim(int anim);
qboolean PM_StrafeLeftAnim(int anim);
qboolean PM_SwimmingAnim(int anim);
#endif
#ifndef _CGAME
qboolean WalkCheck(const gentity_t* self);
#endif

#ifdef SP_GAME
// cg_camera.c
extern bool in_camera;

// cg_ents.c
void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
void CG_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color);
extern qboolean MatrixMode;

// cg_main.c
void CG_RegisterClientModels(int entityNum);
extern vmCvar_t cg_thirdPersonAlpha;
extern qboolean NPCsPrecached;

// cg_players.c
void CG_RegisterNPCCustomSounds(clientInfo_t* ci);
qboolean CG_TryPlayCustomSound(vec3_t origin, int entityNum, soundChannel_t channel, const char* sound_name, int custom_sound_set);
qboolean ValidAnimFileIndex(int index);

// cg_view.c
extern float cg_zoomFov;

// cg_weapons.c
void CG_ChangeWeapon(int num);
void CG_PlayerLockedWeaponSpeech(int jumping);

// FighterNPC.c
qboolean FighterIsLanded(const Vehicle_t* p_veh, playerState_t* parent_ps);
#endif

#ifndef _CGAME
// g_active.c
void cancel_firing(gentity_t* ent);
#endif
#ifdef SP_GAME
void DoImpact(gentity_t* self, gentity_t* other, qboolean damage_self, const trace_t* trace);
int fire_deley_time();
qboolean G_ClearViewEntity(gentity_t* ent);
#elif !defined(_CGAME)
// bg_saber.c
saberInfo_t* BG_MySaber(int clientNum, int saberNum);

// g_active.c
void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf);
qboolean G_HandBusy(const gentity_t* ent);
void G_StoodUpon(gentity_t* ent, gentity_t* below);
#endif
#ifndef _CGAME
// bg_pmove.c
qboolean PM_InGetUpNoRoll(const playerState_t* ps);
qboolean PM_InKnockDownOnGround(playerState_t* ps);

// g_active.c
qboolean G_CheckRollSafety(const gentity_t* self, int anim, float test_dist);
qboolean G_ControlledByPlayer(const gentity_t* self);
qboolean WP_AbsorbKick(gentity_t* hitEnt, gentity_t* pusher, const vec3_t push_dir);
#endif
#ifdef SP_GAME
void G_MatchPlayerWeapon(gentity_t* ent);
#endif
#ifndef _CGAME
void G_MoverTouchPushTriggers(gentity_t* ent, vec3_t old_org);
#endif
#ifndef _CGAME
qboolean G_NPCCinematicNoBlock(const gentity_t* ent);
#endif
#ifdef SP_GAME
void G_SetViewEntity(gentity_t* self, gentity_t* view_entity);
#endif
#ifndef _CGAME
qboolean IsHoldingReloadableGun(const gentity_t* ent);
#endif

#ifdef SP_GAME
// g_breakable.c
qboolean G_EntIsBreakable(int entityNum, const gentity_t* breaker);
#endif

#ifndef _CGAME
// g_breakable.c
void SP_func_breakable(gentity_t* self);
#endif

#ifdef SP_GAME
// g_client.c
void G_ChangePlayerModel(gentity_t* ent, const char* new_model);
void G_InitPlayerFromCvars(gentity_t* ent);
qboolean G_PlayerHasOwnCharacter();
qboolean G_PlayerSpawned();
void G_ReloadSaberData(const gentity_t* ent);
#elif !defined(_CGAME)
// g_camera.c
qboolean G_PlayerAtCamera(const gentity_t* ent);

// g_client.c
void G_SaberModelSetupAll(const gentity_t* ent);
#endif
#ifndef _CGAME
qboolean g_standard_humanoid(gentity_t* self);
#endif
#ifdef SP_GAME
extern vec3_t playerMaxs;
extern vec3_t playerMins;
#elif !defined(_CGAME)
void SP_info_jedimaster_start(gentity_t* ent);
#endif
#ifndef _CGAME
void SP_info_player_start(gentity_t* ent);
qboolean SpotWouldTelefrag2(const gentity_t* mover, vec3_t dest);
#endif

#ifdef _GAME
// g_cmds.c
void G_LeaveVehicle(gentity_t* ent, qboolean con_check);
qboolean G_SetSaber(const gentity_t* ent, const int saberNum, const char* saber_name, const qboolean siege_override);
void G_SetTauntAnim(gentity_t* ent, int taunt);
qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);

// g_combat.c
void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath);
#endif

#ifndef _CGAME
// g_combat.c
void AddFatigueMeleeBonus(const gentity_t* attacker, const gentity_t* victim);
#endif
#ifdef SP_GAME
qboolean G_GetRootSurfNameWithVariant(gentity_t* ent, const char* rootSurfName, char* returnSurfName, const int returnSize);
#elif !defined(_CGAME)
void G_DamageFromKiller(gentity_t* pEnt, const gentity_t* pVehEnt, gentity_t* attacker, vec3_t org, int damage, int dflags, int mod);
void G_Dismember(const gentity_t* ent, const gentity_t* enemy, vec3_t point, int limb_type);
qboolean G_HeavyMelee(const gentity_t* attacker);
void G_SabersOffInFall(gentity_t* self);
#endif
#ifndef _CGAME
int G_CheckLedgeDive(gentity_t* self, float check_dist, const vec3_t check_vel, qboolean try_opposite, qboolean try_perp);
void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
void G_KnockOver(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
void G_Slapdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
#endif
#ifdef SP_GAME
qboolean G_LimbPhysicsOn();
#endif
#ifndef _CGAME
void ObjectDie(gentity_t* self, gentity_t* attacker);
#endif

#ifdef _GAME
// g_fx.c
void fx_target_beam_think(gentity_t* ent);
#endif

#ifndef _CGAME
// g_fx.c
void SP_fx_runner(gentity_t* ent);
#endif

#ifdef _GAME
// g_ICARUScb.c
qboolean G_MissionJoinMenuLater(const gentity_t* ent);
void G_MissionLockedWeaponSpeech(const gentity_t* ent);
qboolean G_ScriptForcesTorsoAnim(int entNum);

// g_inventory.c
qboolean INV_GoodieKeyGive(const gentity_t* target);
qboolean INV_SecurityKeyGive(const gentity_t* target, const char* keyname);
#endif

#ifndef _CGAME
// g_items.c
qboolean G_CanPickUpWeapons(const gentity_t* other);
#endif

#ifdef SP_GAME
void ItemUse_Jetpack(const gentity_t* ent);
void Jetpack_Off(const gentity_t* ent);
gentity_t* LaunchItem(gitem_t* item, const vec3_t origin, const vec3_t velocity, const char* target);
void RemoveBarrier(gentity_t* ent);
void TurnBarrierOff(gentity_t* ent);

// g_main.c
extern cvar_t* com_kotor;
extern cvar_t* com_outcast;
extern cvar_t* debug_subdivision;
extern cvar_t* g_ActivateAnimationStyle;
extern cvar_t* g_aiReload;
extern cvar_t* g_allowdualpistols;
extern cvar_t* g_Bloodmist;
extern cvar_t* g_char_color_blue;
extern cvar_t* g_char_color_green;
extern cvar_t* g_char_color_red;
extern cvar_t* g_char_model;
extern cvar_t* g_char_skin_head;
extern cvar_t* g_char_skin_legs;
extern cvar_t* g_char_skin_torso;
extern cvar_t* g_corpseRemovalTime;
extern cvar_t* g_delayedShutdown;
extern cvar_t* g_dismemberment;
extern cvar_t* g_ffamode;
extern cvar_t* g_fighterArcade;
extern cvar_t* g_HitTracking;
extern cvar_t* g_IconBackgroundSlow;
extern cvar_t* g_lightningdamage;
extern cvar_t* g_noIgniteTwirl;
Animationstyles_t G_PlayerAnimationStyleFor(const gentity_t* ent);
qboolean G_RagDoll(gentity_t* ent, vec3_t forcedAngles);
qboolean G_RagFalling(const gentity_t* ent);
int G_RagGoneEffectors(const gentity_t* ent);
qboolean G_RagGripSwingPlace(const gentity_t* ent, vec3_t place);
extern cvar_t* g_RealisticBlockingMode;
extern cvar_t* g_saber;
extern cvar_t* g_saber2_color;
extern cvar_t* g_saber_color;
extern cvar_t* g_saberAIDFA;
extern cvar_t* g_saberAITactics;
extern cvar_t* g_SaberAttackSpeedMD;
extern cvar_t* g_saberAutoBlocking;
extern cvar_t* g_saberNewControlScheme;
extern cvar_t* g_saberPerfectParry;
extern cvar_t* g_saberPickuppableDroppedSabers;
extern cvar_t* g_saberRealisticCombat;
extern cvar_t* g_SerenityJediEngineMode;
extern cvar_t* g_skippingcin;
extern cvar_t* g_speederControlScheme;
extern cvar_t* g_spskill;
extern cvar_t* g_stepSlideFix;
extern cvar_t* g_timescale;
extern cvar_t* g_transitionSaberFix;
extern cvar_t* in_joystick;
extern qboolean stop_icarus;
#elif !defined(_CGAME)
// g_misc.c
void SP_item_security_key(gentity_t* self);
#endif

#ifndef _CGAME
// g_misc.c
void SP_misc_teleporter_dest(gentity_t* ent);
#endif

#ifdef SP_GAME
// g_missile.c
void G_BounceMissile(gentity_t* ent, trace_t* trace);
#endif

#ifndef _CGAME
// g_missile.c
void G_MissileReflectEffect(const gentity_t* ent, vec3_t dir);

// g_mover.c
gentity_t* G_FindDoorTrigger(const gentity_t* ent);
gentity_t* G_TestEntityPosition(const gentity_t* ent);
void SP_func_rotating(gentity_t* ent);
#endif

#ifdef SP_GAME
// g_navnew.c
qboolean nav_check_ahead(const gentity_t* self, vec3_t end, trace_t& trace, int clipmask);
#elif !defined(_CGAME)
void Touch_Button(gentity_t* ent, gentity_t* other, trace_t* trace);
#endif

#ifndef _CGAME
// g_navnew.c
qboolean NAV_DirSafe(const gentity_t* self, vec3_t dir, float dist);
#endif

#ifdef SP_GAME
// g_ragphys.c
void G_JoltRagDraw(gentity_t* ent, float* origin, const float* angles);
qboolean G_JoltRagged(const gentity_t* ent);
qboolean G_JoltRagLed(const gentity_t* ent);
qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front);
qboolean G_JoltRagsOn();

// g_spawn.c
extern int delayedShutDown;

// g_svcmds.c
qboolean G_ReleaseEntity(const gentity_t* grabber);
#elif !defined(_CGAME)
// g_saga.c
void SetTeamQuick(const gentity_t* ent, const int team, const qboolean doBegin);

// g_target.c
void Use_Autosave(gentity_t* ent, gentity_t* other, const gentity_t* activator);

// g_trigger.c
void trigger_push_net(gentity_t* self);
#endif

#ifndef _CGAME
// g_turret.c
void SP_misc_turretG2(gentity_t* base);
#endif

#ifdef SP_GAME
// g_utils.c
int G_FindConfigstringIndex(const char* name, int start, int max, qboolean create);
qboolean G_PointInBounds(const vec3_t point, const vec3_t mins, const vec3_t maxs);
void G_SoundAtSpot(vec3_t org, int sound_index, qboolean broadcast);
void G_SpeechEvent(const gentity_t* self, int event);

// g_vehicles.c
void G_DriveATST(gentity_t* ent, gentity_t* atst);
#elif !defined(_CGAME)
void turretG2_set_models(gentity_t* self, const qboolean dying);

// g_turret_G2.c
void turretG2_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath);
#endif

#ifndef _CGAME
// g_vehicles.c
Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
#endif
#ifdef SP_GAME
void Svcmd_FighterTest_f();
#elif !defined(_CGAME)
void G_VehicleSpawn(gentity_t* self);
void G_VehUpdateShields(const gentity_t* targ);
#endif
#ifndef _CGAME
void Vehicle_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags, int iBlend);
#endif

#ifdef SP_GAME
// g_weapon.c
qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir);
void WP_TraceSetStart(const gentity_t* ent, vec3_t start);

// Debug builds only
extern cvar_t* d_animLog;
extern cvar_t* d_animLogEnt;
extern cvar_t* g_AnimWarning;
extern cvar_t* g_bobaDebug;

// NPC.c
extern cvar_t* d_slowmoaction;
extern cvar_t* d_slowmodeath;
extern cvar_t* g_longLeapCinematic;
qboolean NPC_IsMando(const gentity_t* self);
#elif !defined(_CGAME)
// g_nav.c
extern int fatalErrors; // Debug builds only

// AI_Tusken.c
void G_StaffHasHit(gentity_t* self);
qboolean G_StaffMayHurt(const gentity_t* self, const gentity_t* other);

// g_weapon.c
qboolean G_HeldWeaponBolt(const gentity_t* ent, const int time, mdxaBone_t* bolt);
qboolean G_WeaponPlayerAim(const gentity_t* ent);
void laserTrapExplode(gentity_t* self);
void laserTrapStick(gentity_t* ent, vec3_t endpos, vec3_t normal);
qboolean WP_EmplacedShotSP(const gentity_t* user, int* damage, int* velocity);
void WP_flechette_alt_blow(gentity_t* ent);
qboolean WP_MissionNPCShot(const gentity_t* ent);
qboolean WP_MissionNPCSpread(const gentity_t* ent, vec3_t angs, const float spread);
qboolean WP_MissionPlayerShot(const gentity_t* ent);
qboolean WP_MissionPlayerSpread(const gentity_t* ent, vec3_t angs, const float run, const float walk, const float stand, const int warm);
qboolean WP_MissionSpread(const gentity_t* ent, vec3_t angs, const qboolean alt_fire);
void WP_TraceSetStart(const gentity_t* ent, vec3_t start, vec3_t entMins, vec3_t maxs);
#endif

#ifndef _CGAME
// NPC.c
qboolean NPC_IsOversized(const gentity_t* self);
#endif
#ifdef _GAME
void NPC_RemoveBody(gentity_t* ent);
#endif

#ifndef _CGAME
// NPC_combat.c
void ChangeWeapon(const gentity_t* ent, int new_weapon);
#endif
#ifdef SP_GAME
void G_SetEnemy(gentity_t* self, gentity_t* enemy);
#endif

#ifndef _CGAME
// NPC_move.c
void G_UcmdMoveForDir(const gentity_t* self, usercmd_t* cmd, vec3_t dir);
qboolean npc_check_fall_position_ok(const gentity_t* npc, vec3_t position);

// NPC_reactions.c
gentity_t* G_CheckControlledTurretEnemy(const gentity_t* self, gentity_t* enemy, qboolean validate);
#endif
#ifdef SP_GAME
extern int g_crosshairEntNum;
#elif !defined(_CGAME)
void NPC_Pain(gentity_t* self, gentity_t* attacker, int damage);
void NPC_PainBy(gentity_t* self, gentity_t* attacker, int damage, int mod);
#endif
#ifndef _CGAME
void NPC_SetPainEvent(gentity_t* self);
void NPC_UseResponse(gentity_t* self, const gentity_t* user, qboolean useWhenDone);

// NPC_senses.c
void G_ForgetAlertOwner(const gentity_t* owner);

// NPC_sounds.c
void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
#endif

#ifdef SP_GAME
// NPC_spawn.c
gentity_t* NPC_Spawn_Do(gentity_t* ent, qboolean fullSpawnNow);
#elif !defined(_CGAME)
// NPC_spawn.c
void NPC_Begin(gentity_t* ent);
gentity_t* NPC_Spawn_Do(gentity_t* ent);
gentity_t* NPC_SpawnType(const gentity_t* ent, const char* npc_type, const char* targetname, qboolean isVehicle);
#endif
#ifndef _CGAME
void SP_NPC_Droid_Seeker(gentity_t* self);
void SP_NPC_Projection_close(gentity_t* self);
void SP_NPC_Projection_far(gentity_t* self);
void SP_NPC_Projection_near(gentity_t* self);
void SP_NPC_Vehicle(gentity_t* self);
#endif

#ifdef SP_GAME
// NPC_stats.c
int G_AnimGLAOffset(int file_index, int gla_slot);
void G_LoadAnimFileSet(gentity_t* ent, const char* p_model_name);
#elif !defined(_CGAME)
// NPC_stats.c
int NPC_SaberConfigIndex(const gentity_t* npc, int saberNum);
#endif

#ifndef _CGAME
// NPC_utils.c
void G_CheckCharmed(gentity_t* self);
#endif
#ifdef SP_GAME
void G_CheckFeared(gentity_t* self);
#elif !defined(_CGAME)
void G_GetBoltPosition(gentity_t* self, int boltIndex, vec3_t pos, int modelIndex);
#endif
#ifndef _CGAME
qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);
void jet_fly_stop(gentity_t* self);
qboolean JET_Flying(const gentity_t* self);
void JET_FlyStart(gentity_t* self);
qboolean NPC_CheckLookTarget(const gentity_t* self);
#endif
#ifdef SP_GAME
void NPC_ClearLookTarget(const gentity_t* self);
#endif
#ifndef _CGAME
float NPC_EntRangeFromBolt(const gentity_t* targEnt, int bolt_index);
#endif
#ifdef SP_GAME
int NPC_GetEntsNearBolt(gentity_t** radius_ents, float radius, int bolt_index, vec3_t bolt_org);
qboolean rocket_trooper_player(const gentity_t* self);

// Q3_Interface.cpp
extern stringID_table_t BSETTable[];
void G_SetWeapon(gentity_t* self, int wp);
qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);

// wp_saber.c
qboolean BG_SaberInPartialDamageMove(gentity_t* self);
void ForceAbsorb(gentity_t* self);
void ForceBlast(gentity_t* self);
#elif !defined(_CGAME)
void NPC_SetSurfaceOnOff(gentity_t* ent, const char* surfaceName, int surfaceFlags);
qboolean NPC_SomeoneLookingAtMe(const gentity_t* ent);

// w_force.c
void DetermineDodgeMax(const gentity_t* ent);
qboolean G_IsForceProjection(const gentity_t* ent);
void WP_ChokeEnd(gentity_t* held, int lvl);
void WP_GripChokeAnim(gentity_t* held, int lvl, qboolean arc);
void WP_GripPutOut(const gentity_t* ent, const qboolean byGrip);
qboolean WP_MayPullAttack(const gentity_t* self, const gentity_t* target);
void WP_PowerPose(gentity_t* self, forcePowers_t power, int anim);
qboolean WP_PushAlwaysKnocksDown(const gentity_t* pusher, const gentity_t* target);
void WP_ForcePoseAnim(gentity_t* self, int anim, int moreFlags);
qboolean WP_ShortLightning(const gentity_t* self);
void WP_LightningBegins(gentity_t* self);
qboolean WP_HandFree(const gentity_t* self);
void WP_StartPullAttack(gentity_t* self, gentity_t* victim, int clip);

// w_saber.c
qboolean G_CanBeEnemy(const gentity_t* self, const gentity_t* enemy);
qboolean G_DoDodge(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc, int* dmg, const int mod);
void WP_ActivateSaber(gentity_t* self);
qboolean WP_ComputerSaberistBlocking(const gentity_t* ent);
int wp_player_must_dodge(const gentity_t* self, const gentity_t* shooter);
void WP_SaberAddG2Model(gentity_t* saberent, const char* saber_model, qhandle_t saber_skin);
void WP_saberBackToOwner(gentity_t* saberent);
void WP_saberReactivate(gentity_t* saberent, gentity_t* saber_owner);
void WP_SaberRemoveG2Model(gentity_t* saberent);
qboolean WP_SaberStuckInBody(const gentity_t* saberEnt);
#endif

#ifndef _CGAME
// wp_saber.c
void ForceDarkStasis(gentity_t* self);
void ForceDashAnimDash(gentity_t* self);
#endif
#ifdef SP_GAME
void ForceDeadlySight(gentity_t* self);
#endif
#ifndef _CGAME
void ForceDestruction(gentity_t* self);
#endif
#ifdef SP_GAME
qboolean ForceDrain2(gentity_t* self);
void ForceFear(gentity_t* self);
void ForceGrasp(gentity_t* self);
void ForceGrip(gentity_t* self);
void ForceHeal(gentity_t* self);
void ForceJediRepulse(gentity_t* self);
#elif !defined(_CGAME)
void ForceDrain(gentity_t* self);
void ForceFear(gentity_t* self);
int WP_MostHealSP(const gentity_t* self);
void WP_DropProtectionSP(gentity_t* self);
qboolean WP_TwoHandedLightning(const gentity_t* self);
int WP_CommandsSP(const gentity_t* self);
qboolean WP_GraspDroid(const gentity_t* self, const gentity_t* ent);
qboolean WP_ForceArcHoldsSP(const gentity_t* self, const gentity_t* ent, const forcePowers_t power);
float WP_ForceArcReach(void);
qboolean WP_PushesFreeSP(gentity_t* self, gentity_t* victim, forcePowers_t power);
void WP_DeactivateSaber(gentity_t* self);
float Manual_Forceblocking(const gentity_t* defender);
qboolean WP_NPCAbsorbsKick(const gentity_t* defender, const vec3_t push_dir);
#endif
#ifndef _CGAME
int BotCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
int PlayerCanAbsorbKick(const gentity_t* defender, const vec3_t push_dir);
void ForceJump(gentity_t* self, const usercmd_t* ucmd);
void ForceLightning(gentity_t* self);
void ForceLightningStrike(gentity_t* self);
void ForceProjection(gentity_t* self);
#endif
#ifdef SP_GAME
void ForceProtect(gentity_t* self);
void ForceRage(gentity_t* self);
void ForceSeeing(gentity_t* self);
#elif !defined(_CGAME)
void ForceSpeedDash(gentity_t* self);
void ForceSpeedHop(gentity_t* self);
#endif
#ifndef _CGAME
void ForceStasis(gentity_t* self);
#endif
#ifdef SP_GAME
void ForceTelepathy(gentity_t* self);
#endif
#ifndef _CGAME
qboolean g_accurate_blocking(const gentity_t* blocker, const gentity_t* attacker, vec3_t hit_loc);
#endif
#ifndef _CGAME
qboolean G_InCinematicSaberAnim(const gentity_t* self);
void G_MawStagger(gentity_t* hitEnt);
void G_SetOnFire(gentity_t* self, gentity_t* attacker);
void G_Stagger(gentity_t* hitEnt);
void G_Stumble(gentity_t* hitEnt);
#endif
#ifdef SP_GAME
qboolean G_TryingCartwheel(const gentity_t* self, const usercmd_t* cmd);
qboolean G_TryingKataAttack(const usercmd_t* cmd);
#endif
#ifndef _CGAME
qboolean IsCowering(const gentity_t* self);
int IsPressingDashButton(const gentity_t* self);
qboolean IsSurrendering(const gentity_t* self);
qboolean manual_saberblocking(const gentity_t* defender);
qboolean NPC_Should_Block(const gentity_t* npc);
void player_Burn(const gentity_t* self);
void Player_CheckBurn(const gentity_t* self);
#endif
#ifdef SP_GAME
void Player_CheckFreeze(gentity_t* self);
qboolean PlayerAffectedByStasis();
#endif
#ifndef _CGAME
int WP_AbsorbConversion(const gentity_t* attacked, int atd_abs_level, int at_power, int at_power_level, int at_force_spent);
void wp_block_points_regenerate_over_ride(const gentity_t* self, int override_amt);
void WP_BlockPointsDrain(const gentity_t* self, int fatigue);
void WP_BlockPointsRegenerate(const gentity_t* self, int override_amt);
int WP_ClassBlockPointCost(const gentity_t* blocker, int cost, qboolean vs_blaster);
qboolean WP_DoingForcedAnimationForForcePowers(const gentity_t* ent);
qboolean WP_ForcePowerAvailable(const gentity_t* self, forcePowers_t forcePower, int overrideAmt);
#endif
#ifdef SP_GAME
void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);
#endif
#ifndef _CGAME
void WP_ForceKnockdown(gentity_t* self, gentity_t* pusher, qboolean pull, qboolean strong_knockdown, qboolean breakSaberLock);
void WP_ForcePowerRegenerate(const gentity_t* self, int override_amt);
#endif
#ifdef SP_GAME
void WP_ForcePowerStart(gentity_t* self, forcePowers_t force_power, int override_amt);
void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);
qboolean WP_ForcePowerUsable(const gentity_t* self, forcePowers_t force_power, int override_amt);
#elif !defined(_CGAME)
void WP_ForcePowerStart(const gentity_t* self, const forcePowers_t forcePower, int overrideAmt);
qboolean WP_ForcePowerUsable(const gentity_t* self, const forcePowers_t force_power);
#endif
#ifndef _CGAME
void WP_ResistForcePush(gentity_t* self, const gentity_t* pusher, qboolean no_penalty);
qboolean WP_SaberBlockBolt_MD(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_locs);
qboolean WP_SaberBlockNonRandom(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
qboolean WP_SaberBlockNonRandom_MD(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
qboolean WP_SaberBodyNoCut(const gentity_t* body);
#endif
#ifdef SP_GAME
void WP_SaberCatch(gentity_t* self, gentity_t* saber, qboolean switch_to_saber);
qboolean WP_SaberDisarmed(gentity_t* self, vec3_t throw_dir);
qboolean WP_saberKnockOutOfHand(gentity_t* self, vec3_t throw_dir);
qboolean WP_SaberLose(gentity_t* self, vec3_t throw_dir);
#elif !defined(_CGAME)
qboolean WP_SaberDisarmed(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
qboolean WP_saberKnockOutOfHand(gentity_t* saberent, gentity_t* saber_owner, vec3_t velocity);
#endif
#ifndef _CGAME
int WP_SaberMustDisruptorBlock(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
qboolean WP_SabersCheckLock(gentity_t* ent1, gentity_t* ent2);
#endif
#ifdef SP_GAME
qboolean WP_SabersCheckLock2(gentity_t* attacker, gentity_t* defender, sabersLockMode_t lock_mode);
void WP_SaberSwingSound(const gentity_t* ent, int saberNum, swingType_t swing_type);
void WP_SaberUpdateOldBladeData(gentity_t* ent);
#endif

#ifndef _CGAME
// wp_saberblocking.c
qboolean WP_SaberAIEnemyTurtling(const gentity_t* enemy);
qboolean WP_SaberAISpamming(const gentity_t* enemy);
qboolean WP_SaberClashParryHold(gentity_t* self, const gentity_t* enemy);
#endif

#ifdef SP_GAME
// wp_saberLoad.c
void WP_RemoveSaber(gentity_t* ent, int saberNum);
void WP_RemoveSecondSaber(gentity_t* ent, int saberNum);
qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, int saberAnimLevel);
void WP_SetSaber(gentity_t* ent, int saberNum, const char* saber_name);
qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel);

// elsewhere
int G_ParseAnimFileSet(const char* skeletonName, const char* model_name = nullptr);
#endif
