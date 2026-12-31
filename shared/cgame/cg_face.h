// cg_face.h -- Face9 by LordKrit (cg_face.cpp): what the rest of the client game calls of it. Goes after cg_local.h.
// All of it is behind the cvar cg_face9 (0: the faces as they were): switched off, each of these does nothing.
#pragma once

#if defined(__cplusplus) && !defined(SP_GAME)
extern "C"
{
#endif

	void CG_FaceInit(void); // a map begins
	int CG_FaceUpdate(const centity_t* cent); // somebody is about to be drawn; 1: Face9 moves this face, nobody else should

	// the head
	int CG_FaceDrivesHead(int entityNum); // 1: Face9 moves this head too, no random bobbing with the voice then
	void CG_FaceHeadOffset(int entityNum, vec3_t neckAngles); // adds what Face9 turns the head by to the neck's angles
	int CG_FaceEaseLook(int entityNum, int lookTime, vec3_t lastHeadAngles, vec3_t lookAngles, float lookSpeed);

	// the voices
	void CG_FaceRememberSound(int handle, const char* name);
	void CG_FaceOnVoice(int entityNum, int channel, int handle);

#ifdef SP_GAME
	void CG_FaceBeforeSave(void); // nothing of Face9 goes into a saved game
#else
	void CG_FaceHookSounds(cgameImport_t* table); // the engine's calls: ours go in between for the sounds
	void CG_FaceLookOverride(centity_t* cent); // the console command facelook
#endif

	// console commands
	void CG_CineAudio_f(void);
	void CG_FaceExpr_f(void);
	void CG_FaceIdle_f(void);
	void CG_FaceInfo_f(void);
	void CG_FaceLip_f(void);
	void CG_FaceLook_f(void);

#if defined(__cplusplus) && !defined(SP_GAME)
}
#endif
