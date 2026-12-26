#pragma once

#ifdef SP_GAME
/*
===========================================================================
Holstered guns (singleplayer), see cg_holster.cpp
===========================================================================
*/

// Draws the guns this character carries but is not holding on his body (after his model is added,
// with the angles and origin his model was drawn with)
void CG_HolsteredWeapons(centity_t* cent, const vec3_t g2Angles, const vec3_t origin, int playerRenderfx,
	float shadowPlane);

// Whether a gun has the left or right hip place of this character (the holstered saber then goes to the
// front of that hip, wp_saber.cpp)
qboolean CG_HolsterHipTaken(int entNum, qboolean left);

// Frees the holstered gun models and forgets the loaded holster.cfg files (CG_Shutdown)
void CG_HolsterShutdown();
#else
//header file for holstered weapons data

typedef struct holster_s holster_t;

struct holster_s
{
	qhandle_t boneIndex; //bolt index to base this weapon off of.
	vec3_t posOffset; //the positional offset of the weapon
	vec3_t angOffset; //the angular offset of the weapon
};

//enum for the types of holstered weapons you can have
enum
{
	HLR_NONE,
	HLR_SINGLESABER_1,
	//first single saber
	HLR_SINGLESABER_2,
	//second single saber
	HLR_STAFFSABER,
	//staff saber
	HLR_PISTOL_L,
	//left hip blaster pistol
	HLR_PISTOL_R,
	//right hip blaster pistol
	HLR_BLASTER_L,
	//left hip blaster rifle
	HLR_BLASTER_R,
	//right hip blaster rifle
	HLR_BRYARPISTOL_L,
	//left hip bryer pistol
	HLR_BRYARPISTOL_R,
	//right hip bryer pistol
	HLR_BOWCASTER,
	//bowcaster
	HLR_ROCKET_LAUNCHER,
	//rocket launcher
	HLR_DEMP2,
	//demp2
	HLR_CONCUSSION,
	//concussion
	HLR_REPEATER,
	//repeater
	HLR_FLECHETTE,
	//flechette
	HLR_DISRUPTOR,
	//disruptor
	HLR_Z6,
	//Z6 rotary cannon
	MAX_HOLSTER //max possible holster weapon positions
};

enum
{
	HOLSTER_NONE,
	HOLSTER_UPPERBACK,
	HOLSTER_LOWERBACK,
	HOLSTER_LEFTHIP,
	HOLSTER_RIGHTHIP,
};

//max char size of individual holster.cfg files
#define		MAX_HOLSTER_INFO_SIZE					8192
//max char size for the individual holster.cfg holster type data
#define		MAX_HOLSTER_GROUP_SIZE					MAX_HOLSTER_INFO_SIZE/3

// SP's saber holster tags (code/game/wp_saber.cpp WP_SaberAddHolsteredG2SaberModels; cg_players.c CG_SaberHolstersSP)
enum
{
	SHT_HIP_L,
	SHT_HIP_R,
	SHT_HIP_FL,
	SHT_HIP_FR,
	SHT_HIP_BL,
	SHT_HIP_BR,
	SHT_BACK,
	SHT_LCHEST_L,
	SHT_LCHEST_R,
	SHT_UCHEST_L,
	SHT_UCHEST_R,
	SABER_HOLSTER_TAG_COUNT
};
#endif
