#pragma once

// Functions and variables that more than one file uses, by the file they are in.
// A file does not declare them itself: a new one comes here, once.

// cg_draw.c
qboolean CG_InFighter();

#ifdef SP_GAME
// cg_camera.c
void CMD_CGCam_Disable();

// cg_main.c
extern vmCvar_t cg_com_kotor;
extern vmCvar_t cg_debugBlockBars;
extern vmCvar_t cg_debugFatigueBars;
extern vmCvar_t cg_debugHealthBars;
extern vmCvar_t cg_jkoeffects;
extern vmCvar_t cg_SerenityJediEngineHudMode;
extern vmCvar_t cg_SerenityJediEngineMode;

// cg_players.c
void CG_ForcePushBlur(const vec3_t org, qboolean dark_side = qfalse);

// cg_syscalls.c
void cgi_R_WorldEffectCommand(const char* command);

// cg_text.c
const char* CG_DisplayBoxedText(int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight, const char* psText, int iFontHandle, float fScale, const vec4_t v4Color);

// wp_saber.c
qboolean WP_SaberBlasterChargeState(gentity_t* ent, vec3_t muzzle, float* frac, int* cost);

// elsewhere
void G_StartNextItemEffect(gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
#endif

#ifndef SP_GAME
// AnimalNPC.c
void G_CreateAnimalNPC(Vehicle_t** p_veh, const char* strAnimalType);

// bg_g2_utils.c
qboolean BG_GetRootSurfNameWithVariant(void* ghoul2, const char* rootSurfName, char* returnSurfName, int returnSize);

// bg_misc.c
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);
qboolean BG_IsValidCharacterModel(const char* model_name, const char* skin_name);

// bg_panimate.c
qboolean PM_InKnockDownOnly(int anim);

// bg_pmove.c
qboolean PM_PainAnim(int anim);
qboolean PM_ReloadAnim(int anim);
qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int AnimIndex);
qboolean PM_SaberInTransitionDamageMove(const playerState_t* ps);

// bg_saber.c
qboolean BG_SaberInPartialDamageMove(const playerState_t* ps, const int AnimIndex);

// bg_saga.c
int BG_SiegeGetPairedValue(const char* buf, char* key, char* outbuf);

// bg_vehicleLoad.c
void BG_GetVehicleModelName(char* modelName, const char* vehicleName, size_t len);
const char* BG_VehicleSkinName(const char* skinList, int entNum);

// cg_camera.c
qboolean CG_InServerCamera(void);

// cg_draw.c
extern int cg_beatingSiegeTime;
void CG_ChatBox_AddString(char* chat_str);
qboolean CG_InATST(void);
extern vec3_t cg_saberFlashPos;
extern int cg_saberFlashTime;
int MenuFontToHandle(const int i_menu_font);
extern char* showPowersName[];

// cg_ents.c
void CG_CalcEntityLerpPositions(centity_t* cent);
void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
void CG_CubeOutline(vec3_t mins, vec3_t maxs, int time, unsigned int color);
extern char* forceHolocronModels[];

// cg_joltrag.c
qboolean CG_JoltRagPlace(const centity_t* cent, vec3_t origin);
int CG_JoltRagState(const centity_t* cent);
void CG_JoltRagUndraw(centity_t* cent);

// cg_main.c
const char* CG_GetLocationString(const char* loc);

// cg_players.c
void CG_CacheG2AnimInfo(const char* model_name);
int CG_HandleAppendedSkin(const char* model_name);

// cg_saga.c
void CG_ParseSiegeObjectiveStatus(const char* str);
void CG_SiegeBriefingDisplay(int team, int dontshow);
extern int cgSiegeRoundState;
extern int cgSiegeRoundTime;

// cg_scoreboard.c
extern int cg_siegeWinTeam;

// cg_servercmds.c
extern qboolean InCinematic;

// cg_view.c
qboolean CG_CullPointAndRadius(const vec3_t pt, float radius);

// FighterNPC.c
void G_CreateFighterNPC(Vehicle_t** p_veh, const char* strType);

// FX_Blaster.c
void FX_ShotTailScale(const centity_t* cent, vec3_t forward);

// q_math.c
float ShortestLineSegBewteen2LineSegs(vec3_t start1, vec3_t end1, vec3_t start2, vec3_t end2, vec3_t close_pnt1, vec3_t close_pnt2);

// SpeederNPC.c
void G_CreateSpeederNPC(Vehicle_t** p_veh, const char* strType);

// WalkerNPC.c
float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw);
void G_CreateWalkerNPC(Vehicle_t** p_veh, const char* strAnimalType);

// wp_saberLoad.c
void WP_RemoveSaber(saberInfo_t* sabers, int saberNum);
qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
void WP_SaberLoadParms();
void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);
#endif
