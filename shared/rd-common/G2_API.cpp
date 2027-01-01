#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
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

#include "server/exe_headers.h"
#endif

#if defined(SP_GAME) && defined(REND2)
#include "ghoul2/G2.h"
#elif defined(DEDICATED)
/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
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
#include "qcommon/MiniHeap.h"

#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#endif
#if defined(REND2_SP) || defined(_CONSOLE)
#include "ghoul2/ghoul2_gore.h" // ragdoll
#endif

#if defined(SP_GAME) && defined(REND2)
#include "qcommon/q_shared.h"
#include "qcommon/MiniHeap.h"
#include "rd-common/tr_common.h"
#include "tr_local.h"
#elif defined(DEDICATED)
#include "rd-vanilla/tr_local.h"

#include <set>
#include <list>
#include <string>
#elif !defined(SP_GAME)
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#endif
#if !defined(SP_GAME) && defined(REND2)
#include "qcommon/MiniHeap.h"
#include "tr_local.h"

//rww - RAGDOLL_BEGIN
#include "ghoul2/ghoul2_gore.h"
#endif
#ifdef REND2
//rww - RAGDOLL_END

#include <set>

#ifdef _MSC_VER
#pragma warning (push, 3)	//go back down to 3 for the stl include
#endif
#include <list>
#ifdef _MSC_VER
#pragma warning (pop)
#endif
#endif

#if defined(SP_GAME) && defined(REND2)
extern mdxaBone_t worldMatrix;
extern mdxaBone_t worldMatrixInv;

#define NUM_G2T_TIME (2)
#define MAX_G2_MODELS (65536) // was 1024: "Out of ghoul2 info slots" with big NPC scenes on a listen server (server + client share it; NicJK, 2026-12-01) //jacesolaris was 512
#define G2_MODEL_BITS (16)   //jacesolaris was 9
#define G2_INDEX_MASK (MAX_G2_MODELS-1)
// rww - RAGDOLL_BEGIN
#define GHOUL2_RAG_STARTED						0x0010
#define GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled
#elif defined(SP_GAME)
#include <list>
#include <string>

#include "qcommon/q_shared.h"
#elif !defined(DEDICATED) && !defined(REND2)
#include "ghoul2/ghoul2_gore.h"

#include "qcommon/MiniHeap.h"
#endif
#if !defined(DEDICATED) && !defined(REND2)
#include "rd-vanilla/tr_local.h"
#endif
#if defined(SP_GAME) && !defined(REND2)
#include "tr_common.h"
#include "ghoul2/G2.h"
#include "qcommon/MiniHeap.h"

#ifdef FINAL_BUILD
#define G2API_DEBUG (0) // please don't change this
#else
#if defined(_DEBUG)
#define G2API_DEBUG (1)
#else
#define G2API_DEBUG (0) // change this to test g2api in release
#endif
#endif

//rww - RAGDOLL_BEGIN
#include "ghoul2/ghoul2_gore.h"
//rww - RAGDOLL_END

extern mdxaBone_t		worldMatrix;
extern mdxaBone_t		worldMatrixInv;

extern refexport_t	re;

#define G2_MODEL_OK(g) ((g)&&(g)->mValid&&(g)->aHeader&&(g)->currentModel&&(g)->animModel)

#define G2_DEBUG_TIME (0)

static int G2TimeBases[NUM_G2T_TIME];

bool G2_TestModelPointers(CGhoul2Info* ghlInfo);
#endif
#ifdef SP_GAME
// rww - RAGDOLL_END

#if G2API_DEBUG
#ifndef REND2
#include <float.h> //for isnan

#define MAX_ERROR_PRINTS (3)
class ErrorReporter
{
	std::string mName;
	std::map<std::string, int> mErrors;
public:
	ErrorReporter(const std::string& name) :
		mName(name)
	{}
	~ErrorReporter()
	{
		char mess[1000];
		int total = 0;
		sprintf(mess, "****** %s Error Report Begin******\n", mName.c_str());
		Com_DPrintf(mess);

		std::map<std::string, int>::iterator i;
		for (i = mErrors.begin(); i != mErrors.end(); ++i)
		{
			total += (*i).second;
			sprintf(mess, "%s (hits %d)\n", (*i).first.c_str(), (*i).second);
			Com_DPrintf(mess);
		}

		sprintf(mess, "****** %s Error Report End   %d errors of %zu kinds******\n", mName.c_str(), total, mErrors.size());
		Com_DPrintf(mess);
	}
	int AnimTest(CGhoul2Info_v& ghoul2, const char* m, const char*, int line)
	{
		if (G2_SetupModelPointers(ghoul2))
		{
			int i;
			for (i = 0; i < ghoul2.size(); i++)
			{
				AnimTest(&ghoul2[i], m, 0, line);
			}
			return i;
		}
		return 666; //these return values are to saisfy the optimizer
	}
	int AnimTest(CGhoul2Info* ghlInfo, const char* m, const char*, int line)
	{
		bool ok = G2_TestModelPointers(ghlInfo);
		if (!ok)
		{
			return 5; // I guess this happens from time to time
		}
		size_t i;
		int ret = 0;

		char GLAName1[1000];
		char GLAName2[1000];
		char GLMName1[1000];
		char GLMName2[1000];

		strcpy(GLAName1, ghlInfo->animModel->name);
		strcpy(GLAName2, ghlInfo->aHeader->name);
		strcpy(GLMName1, ghlInfo->mFileName);
		strcpy(GLMName2, ghlInfo->currentModel->name);

		int numFramesInFile = ghlInfo->aHeader->numFrames;

		int numActiveBones = 0;
		for (i = 0; i < ghlInfo->mBlist.size(); i++)
		{
			if (ghlInfo->mBlist[i].boneNumber != -1) // slot used?
			{
				if (ghlInfo->mBlist[i].flags & BONE_ANIM_TOTAL) // anim on this?
				{
					numActiveBones++;
					bool loop = !!(ghlInfo->mBlist[i].flags & BONE_ANIM_OVERRIDE_LOOP);
					bool not_loop = !!(ghlInfo->mBlist[i].flags & BONE_ANIM_OVERRIDE);

					if (loop == not_loop)
					{
						Error("Unusual animation flags, should have some sort of override, but not both", 1, 0, line);
					}

					bool freeze = (ghlInfo->mBlist[i].flags & BONE_ANIM_OVERRIDE_FREEZE) == BONE_ANIM_OVERRIDE_FREEZE;

					if (loop && freeze)
					{
						Error("Unusual animation flags, loop and freeze", 1, 0, line);
					}
					bool no_lerp = !!(ghlInfo->mBlist[i].flags & BONE_ANIM_NO_LERP);
					bool blend = !!(ghlInfo->mBlist[i].flags & BONE_ANIM_BLEND);

					//comments according to jake
					int			startFrame = ghlInfo->mBlist[i].startFrame;		// start frame for animation
					int			endFrame = ghlInfo->mBlist[i].endFrame;		// end frame for animation NOTE anim actually ends on endFrame+1
					int			startTime = ghlInfo->mBlist[i].startTime;		// time we started this animation
					int			pauseTime = ghlInfo->mBlist[i].pauseTime;		// time we paused this animation - 0 if not paused
					float		animSpeed = ghlInfo->mBlist[i].animSpeed;		// speed at which this anim runs. 1.0f means full speed of animation incoming - ie if anim is 20hrtz, we run at 20hrts. If 5hrts, we run at 5 hrts

					float		blendFrame = 0.0f;		// frame PLUS LERP value to blend
					int			blendLerpFrame = 0;	// frame to lerp the blend frame with.

					if (blend)
					{
						blendFrame = ghlInfo->mBlist[i].blendFrame;
						blendLerpFrame = ghlInfo->mBlist[i].blendLerpFrame;
						if (floor(blendFrame) < 0.0f)
						{
							Error("negative blendFrame", 1, 0, line);
						}
						if (ceil(blendFrame) >= float(numFramesInFile))
						{
							Error("blendFrame >= numFramesInFile", 1, 0, line);
						}
						if (blendLerpFrame < 0)
						{
							Error("negative blendLerpFrame", 1, 0, line);
						}
						if (blendLerpFrame >= numFramesInFile)
						{
							Error("blendLerpFrame >= numFramesInFile", 1, 0, line);
						}
					}
					if (startFrame < 0)
					{
						Error("negative startFrame", 1, 0, line);
					}
					if (startFrame >= numFramesInFile)
					{
						Error("startFrame >= numFramesInFile", 1, 0, line);
					}
					if (endFrame < 0)
					{
						Error("negative endFrame", 1, 0, line);
					}
					if (endFrame == 0 && animSpeed > 0.0f)
					{
						Error("Zero endFrame", 1, 0, line);
					}
					if (endFrame > numFramesInFile)
					{
						Error("endFrame > numFramesInFile", 1, 0, line);
					}
					// mikeg call out here for further checks.
					ret = (int)startTime + (int)pauseTime + (int)no_lerp; // quiet VC.
				}
			}
		}
		return ret;
	}
	int Error(const char* m, int kind, const char*, int line)
	{
		char mess[1000];
		assert(m);
		std::string full = mName;
		if (kind == 2)
		{
			full += ":NOTE:     ";
		}
		else if (kind == 1)
		{
			full += ":WARNING:  ";
		}
		else
		{
			full += ":ERROR  :  ";
		}
		full += m;
		sprintf(mess, "  [line %d]", line);
		full += mess;

		int ret = 0; //place a breakpoint here
		std::map<std::string, int>::iterator f = mErrors.find(full);
		if (f == mErrors.end())
		{
			ret++; // or a breakpoint here for the first occurance
			mErrors.insert(std::make_pair(full, 0));
			f = mErrors.find(full);
		}
		assert(f != mErrors.end());
		(*f).second++;
		if ((*f).second == 1000)
		{
			ret *= -1; // breakpoint to find a specific occurance of an error
		}
		if ((*f).second <= MAX_ERROR_PRINTS && kind < 2)
		{
			Com_Printf("%s (hit # %d)\n", full.c_str(), (*f).second);
			if (1)
			{
				sprintf(mess, "%s (hit # %d)\n", full.c_str(), (*f).second);
				Com_DPrintf(mess);
			}
		}
		return ret;
	}
};

#include "assert.h"
#include <cstddef>
#include <qcommon/q_string.h>
static ErrorReporter& G2APIError()
{
	static ErrorReporter singleton("G2API");
	return singleton;
}
#endif

#define G2ERROR(exp,m) (void)( (exp) || (G2APIError().Error(m,0,__FILE__,__LINE__), 0) )
#define G2WARNING(exp,m) (void)( (exp) || (G2APIError().Error(m,1,__FILE__,__LINE__), 0) )
#define G2NOTE(exp,m) (void)( (exp) || (G2APIError().Error(m,2,__FILE__,__LINE__), 0) )
#define G2ANIM(ghlInfo,m) (void)((G2APIError().AnimTest(ghlInfo,m,__FILE__,__LINE__), 0) )
#else
#define G2ERROR(exp,m)		((void)0)
#define G2WARNING(exp,m)     ((void)0)
#define G2NOTE(exp,m)     ((void)0)
#define G2ANIM(ghlInfo,m) ((void)0)
#endif
#endif

#if defined(SP_GAME) && defined(REND2)
// get/set time
static int G2TimeBases[NUM_G2T_TIME];

// used in tr_init.cpp
qboolean gG2_GBMNoReconstruct;
qboolean gG2_GBMUseSPMethod;

// Local functions pre-definition
qboolean G2_TestModelPointers(CGhoul2Info* ghlInfo);
void CL_InitRef(void);
#elif !defined(SP_GAME) && !defined(DEDICATED) && !defined(REND2)
#include <set>
#include <list>
#endif

#if !(!defined(SP_GAME) || defined(REND2))
#ifdef _DEBUG
void G2_Bone_Not_Found(const char* boneName)
{
	G2ERROR(boneName, "NULL Bone Name");
	G2ERROR(boneName[0], "Empty Bone Name");
	if (boneName)
	{
		G2NOTE(0, va("Bone Not Found (%s)", boneName));
	}
}

void G2_Bolt_Not_Found(const char* boneName)
{
	G2ERROR(boneName, "NULL Bolt/Bone Name");
	G2ERROR(boneName[0], "Empty Bolt/Bone Name");
	if (boneName)
	{
		G2NOTE(0, va("Bolt/Bone Not Found (%s)", boneName));
	}
}
#endif
#endif

#ifndef SP_GAME
qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo);
qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2);
qboolean G2_TestModelPointers(CGhoul2Info* ghlInfo);

//rww - RAGDOLL_BEGIN
#define NUM_G2T_TIME (2)
static int G2TimeBases[NUM_G2T_TIME];
#endif

// RAGDOLL_BEGIN
void G2API_SetTime(const int currentTime, const int clock)
{
	assert(clock >= 0 && clock < NUM_G2T_TIME);
#if G2_DEBUG_TIME
#if defined(SP_GAME) || defined(DEDICATED) || defined(REND2)
	Com_Printf("Set Time: before c%6d  s%6d", G2TimeBases[1], G2TimeBases[0]);
#else
	ri.Printf(PRINT_ALL, "Set Time: before c%6d  s%6d", G2TimeBases[1], G2TimeBases[0]);
#endif
#endif
	G2TimeBases[clock] = currentTime;
	if (G2TimeBases[1] > G2TimeBases[0] + 200)
	{
		G2TimeBases[1] = 0; // use server time instead
#ifdef REND2
		return;
#endif
	}
#if G2_DEBUG_TIME
#if defined(SP_GAME) || defined(DEDICATED) || defined(REND2)
	Com_Printf(" after c%6d  s%6d\n", G2TimeBases[1], G2TimeBases[0]);
#else
	ri.Printf(PRINT_ALL, " after c%6d  s%6d\n", G2TimeBases[1], G2TimeBases[0]);
#endif
#endif
}

int	G2API_GetTime(int argTime) // this may or may not return arg depending on ghoul2_time cvar
{
	int ret = G2TimeBases[1];
	if (!ret)
	{
		ret = G2TimeBases[0];
	}
	return ret;
}

#ifndef SP_GAME
//rww - RAGDOLL_END

//rww - Stuff to allow association of ghoul2 instances to entity numbers.
//This way, on listen servers when both the client and server are doing
//ghoul2 operations, we can copy relevant data off the client instance
//directly onto the server instance and slash the transforms and whatnot
//right in half.
#elif defined(REND2)
//rww - RAGDOLL_END

static void G2API_AttachInstanceToEntNum(CGhoul2Info_v& ghoul2, int entityNum, qboolean server)
{ //Assign the pointers in the arrays
#endif

#ifndef SP_GAME
	void G2API_AttachInstanceToEntNum(CGhoul2Info_v & ghoul2, int entityNum, qboolean server)
	{ //Assign the pointers in the arrays
#endif
#if !defined(SP_GAME) || defined(REND2)
	//Assign the pointers in the arrays
	}
#endif

#if defined(SP_GAME) && defined(REND2)
	static void G2API_ClearAttachedInstance(int entityNum)
	{
#elif !defined(SP_GAME)
	void G2API_ClearAttachedInstance(int entityNum)
	{
#endif
#if !defined(SP_GAME) || defined(REND2)
	}
#endif

#if defined(SP_GAME) && defined(REND2)
	static void G2API_CleanEntAttachments(void)
	{
#elif !defined(SP_GAME) && !defined(REND2)
	void G2API_CleanEntAttachments()
	{
#elif !defined(SP_GAME)
	void G2API_CleanEntAttachments(void)
	{
#endif
#if !defined(SP_GAME) || defined(REND2)
	}

	qboolean G2API_OverrideServerWithClientData(CGhoul2Info_v & ghoul2, int modelIndex)
	{
		return qfalse;
	}
#endif

#if !defined(SP_GAME) || !defined(REND2)
	// must be a power of two
#define MAX_G2_MODELS (65536) // was 1024: "Out of ghoul2 info slots" with big NPC scenes on a listen server (server + client share it; NicJK, 2026-12-01)
#define G2_MODEL_BITS (16)
#define G2_INDEX_MASK (MAX_G2_MODELS-1)
#endif

#if defined(SP_GAME) && !defined(REND2)
	extern void RemoveBoneCache(const CBoneCache * boneCache);
#elif defined(SP_GAME)
	void RemoveBoneCache(CBoneCache * boneCache);
#endif

#ifndef DEDICATED
	static size_t GetSizeOfGhoul2Info(const CGhoul2Info & g2Info)
	{
		size_t size = 0;

		// This is pretty ugly, but we don't want to save everything in the CGhoul2Info object.
		size += offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);

		// Surface vector + size
		size += sizeof(int);
		size += g2Info.mSlist.size() * sizeof(surfaceInfo_t);

		// Bone vector + size
		size += sizeof(int);
		size += g2Info.mBlist.size() * sizeof(boneInfo_t);

		// Bolt vector + size
		size += sizeof(int);
		size += g2Info.mBltlist.size() * sizeof(boltInfo_t);

		return size;
	}

	static size_t SerializeGhoul2Info(char* buffer, const CGhoul2Info & g2Info)
	{
#endif
#if !defined(DEDICATED) && !defined(REND2)
		const char* base = buffer;

		// Oh the ugliness...
		size_t block_size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#elif !defined(DEDICATED)
		char* base = buffer;
		size_t block_size = 0;

		// Oh the ugliness...
		block_size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#endif
#ifndef DEDICATED
		memcpy(buffer, &g2Info.mModelindex, block_size);
		buffer += block_size;
#endif

#if defined(SP_GAME) && !defined(REND2)
		// Surfaces vector + size
		* reinterpret_cast<int*>(buffer) = g2Info.mSlist.size();
#elif !defined(DEDICATED)
		// Surfaces vector + size
		* (int*)buffer = g2Info.mSlist.size();
#endif
#ifndef DEDICATED
		buffer += sizeof(int);

		block_size = g2Info.mSlist.size() * sizeof(surfaceInfo_t);
		memcpy(buffer, g2Info.mSlist.data(), g2Info.mSlist.size() * sizeof(surfaceInfo_t));
		buffer += block_size;
#endif

#if defined(SP_GAME) && !defined(REND2)
		// Bones vector + size
		* reinterpret_cast<int*>(buffer) = g2Info.mBlist.size();
#elif !defined(DEDICATED)
		// Bones vector + size
		* (int*)buffer = g2Info.mBlist.size();
#endif
#ifndef DEDICATED
		buffer += sizeof(int);

		block_size = g2Info.mBlist.size() * sizeof(boneInfo_t);
		memcpy(buffer, g2Info.mBlist.data(), g2Info.mBlist.size() * sizeof(boneInfo_t));
		buffer += block_size;
#endif

#if defined(SP_GAME) && !defined(REND2)
		// Bolts vector + size
		* reinterpret_cast<int*>(buffer) = g2Info.mBltlist.size();
#elif !defined(DEDICATED)
		// Bolts vector + size
		* (int*)buffer = g2Info.mBltlist.size();
#endif
#ifndef DEDICATED
		buffer += sizeof(int);

		block_size = g2Info.mBltlist.size() * sizeof(boltInfo_t);
		memcpy(buffer, g2Info.mBltlist.data(), g2Info.mBltlist.size() * sizeof(boltInfo_t));
		buffer += block_size;

		return static_cast<size_t>(buffer - base);
	}

	static size_t DeserializeGhoul2Info(const char* buffer, CGhoul2Info & g2Info) // vanilla mp
	{
		const char* base = buffer;
#endif

#if (!defined(SP_GAME) && !defined(DEDICATED) && !defined(REND2) && !defined(REND2_SP) && !defined(REND2_SP_GORE) && !defined(RENDERER) && !defined(_CONSOLE) && !defined(_JK2EXE)) || (defined(SP_GAME) && !defined(DEDICATED) && defined(REND2) && defined(REND2_SP) && defined(REND2_SP_GORE) && defined(RENDERER) && !defined(_CONSOLE) && !defined(_JK2EXE)) || (defined(SP_GAME) && !defined(DEDICATED) && !defined(REND2) && !defined(REND2_SP) && !defined(REND2_SP_GORE) && defined(RENDERER) && !defined(_CONSOLE) && defined(_JK2EXE))
		size_t size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#elif !defined(DEDICATED)
		size_t size = 0;

		size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#endif
#ifndef DEDICATED
		memcpy(&g2Info.mModelindex, buffer, size);
		buffer += size;

		// Surfaces vector
		size = *(int*)buffer;
		buffer += sizeof(int);

		g2Info.mSlist.assign((surfaceInfo_t*)buffer, (surfaceInfo_t*)buffer + size);
		buffer += sizeof(surfaceInfo_t) * size;

		// Bones vector
		size = *(int*)buffer;
		buffer += sizeof(int);

		g2Info.mBlist.assign((boneInfo_t*)buffer, (boneInfo_t*)buffer + size);
		buffer += sizeof(boneInfo_t) * size;

		// Bolt vector
		size = *(int*)buffer;
		buffer += sizeof(int);

		g2Info.mBltlist.assign((boltInfo_t*)buffer, (boltInfo_t*)buffer + size);
		buffer += sizeof(boltInfo_t) * size;

		return static_cast<size_t>(buffer - base);
	}
#endif

	class Ghoul2InfoArray : public IGhoul2InfoArray
	{
#ifdef SP_GAME
	g2vec<CGhoul2Info>	m_infos_[MAX_G2_MODELS];
		int					m_ids_[MAX_G2_MODELS];
		std::list<int>			m_free_indecies_;
#ifdef REND2
		void DeleteLow(int idx)
		{
			for (size_t model = 0; model < m_infos_[idx].size(); model++)
			{
				if (m_infos_[idx][model].mBoneCache)
				{
					RemoveBoneCache(m_infos_[idx][model].mBoneCache);
					m_infos_[idx][model].mBoneCache = 0;
#else
		void DeleteLow(const int idx)
		{
			{
				for (auto& model : m_infos_[idx])
				{
					RemoveBoneCache(model.mBoneCache);
					model.mBoneCache = nullptr;
#endif
				}
			}
			m_infos_[idx].clear();
#else
	g2vec<CGhoul2Info> mInfos[MAX_G2_MODELS];
		int m_ids_[MAX_G2_MODELS];
		std::list<int> mFreeIndecies;

#ifdef REND2
		void DeleteLow(int idx)
		{
			for (size_t model = 0; model < mInfos[idx].size(); model++)
			{
				if (mInfos[idx][model].mBoneCache)
				{
					RemoveBoneCache(mInfos[idx][model].mBoneCache);
					mInfos[idx][model].mBoneCache = 0;
				}
			}
#else
		void DeleteLow(const int idx)
		{
			for (auto& model : mInfos[idx])
			{
				if (model.mBoneCache)
				{
					RemoveBoneCache(model.mBoneCache);
					model.mBoneCache = nullptr;
				}
			}
#endif

			mInfos[idx].clear();
#endif

			if ((m_ids_[idx] >> G2_MODEL_BITS) > (1 << (31 - G2_MODEL_BITS)))
			{
				m_ids_[idx] = MAX_G2_MODELS + idx; //rollover reset id to minimum value
#ifdef SP_GAME
				m_free_indecies_.push_back(idx);
			}
			else
			{
				m_ids_[idx] += MAX_G2_MODELS;
				m_free_indecies_.push_front(idx);
			}
		}
	public:
		Ghoul2InfoArray()
		{
#ifdef REND2
			int i = 0;
			for (i = 0; i < MAX_G2_MODELS; i++)
			{
#else
			for (size_t i = 0; i < MAX_G2_MODELS; i++)
			{
#endif
				m_ids_[i] = MAX_G2_MODELS + i;
				m_free_indecies_.push_back(i);
#else
				mFreeIndecies.push_back(idx);
			}
			else
			{
				m_ids_[idx] += MAX_G2_MODELS;
				mFreeIndecies.push_front(idx);
			}
			}

	public:
		Ghoul2InfoArray()
		{
#ifdef REND2
			int i = 0;
			for (i = 0; i < MAX_G2_MODELS; i++)
			{
#else
			for (int i = 0; i < MAX_G2_MODELS; i++)
			{
#endif
				m_ids_[i] = MAX_G2_MODELS + i;
				mFreeIndecies.push_back(i);
#endif
			}
			}

#ifndef DEDICATED
		size_t GetSerializedSize() const
		{
			size_t size = 0;

			size += sizeof(int); // size of mFreeIndecies linked list
#ifdef SP_GAME
			size += m_free_indecies_.size() * sizeof(int);
#else
			size += mFreeIndecies.size() * sizeof(int);
#endif

#if !defined(SP_GAME) || defined(REND2)
			size += sizeof(m_ids_);
#endif

#ifdef REND2
			for (size_t i = 0; i < MAX_G2_MODELS; i++)
			{
#elif defined(SP_GAME)
			size += sizeof m_ids_;

			for (const auto& m_info : m_infos_)
			{
#else
			for (const auto& mInfo : mInfos)
			{
#endif
				size += sizeof(int); // size of the mInfos[i] vector

#if defined(SP_GAME) && !defined(REND2)
				for (const auto& j : m_info)
				{
					size += GetSizeOfGhoul2Info(j);
				}
			}

			return size;
			}

		size_t Serialize(char* buffer) const
		{
			const char* base = buffer;

			// Free indices
			*reinterpret_cast<int*>(buffer) = m_free_indecies_.size();
			buffer += sizeof(int);

			std::copy(m_free_indecies_.begin(), m_free_indecies_.end(), reinterpret_cast<int*>(buffer));
			buffer += sizeof(int) * m_free_indecies_.size();

			// IDs
			memcpy(buffer, m_ids_, sizeof m_ids_);
			buffer += sizeof m_ids_;

			// Ghoul2 infos
			for (const auto& m_info : m_infos_)
			{
				*reinterpret_cast<int*>(buffer) = m_info.size();
				buffer += sizeof(int);

				for (const auto& j : m_info)
				{
					buffer += SerializeGhoul2Info(buffer, j);
#else
#ifdef SP_GAME
				for (size_t j = 0; j < m_infos_[i].size(); j++)
				{
					size += GetSizeOfGhoul2Info(m_infos_[i][j]);
#elif defined(REND2)
				for (size_t j = 0; j < mInfos[i].size(); j++)
				{
					size += GetSizeOfGhoul2Info(mInfos[i][j]);
#else
				for (const auto& j : mInfo)
				{
					size += GetSizeOfGhoul2Info(j);
#endif
				}
				}

			return size;
				}

		size_t Serialize(char* buffer) const
		{
#ifdef SP_GAME
			char* base = buffer;

			// Free indices
			*(int*)buffer = m_free_indecies_.size();
			buffer += sizeof(int);

			std::copy(m_free_indecies_.begin(), m_free_indecies_.end(), (int*)buffer);
			buffer += sizeof(int) * m_free_indecies_.size();
#else
#ifdef REND2
			char* base = buffer;
#else
			const char* base = buffer;
#endif

			// Free indices
			* (int*)buffer = mFreeIndecies.size();
			buffer += sizeof(int);

			std::copy(mFreeIndecies.begin(), mFreeIndecies.end(), (int*)buffer);
			buffer += sizeof(int) * mFreeIndecies.size();
#endif

			// IDs
			memcpy(buffer, m_ids_, sizeof(m_ids_));
			buffer += sizeof(m_ids_);

#ifdef REND2
			// Ghoul2 infos
			for (size_t i = 0; i < MAX_G2_MODELS; i++)
			{
#ifdef SP_GAME
				* (int*)buffer = m_infos_[i].size();
				buffer += sizeof(int);

				for (size_t j = 0; j < m_infos_[i].size(); j++)
				{
					buffer += SerializeGhoul2Info(buffer, m_infos_[i][j]);
#else
				* (int*)buffer = mInfos[i].size();
				buffer += sizeof(int);

				for (size_t j = 0; j < mInfos[i].size(); j++)
				{
					buffer += SerializeGhoul2Info(buffer, mInfos[i][j]);
#endif
#else
			for (const auto& mInfo : mInfos)
			{
				*(int*)buffer = mInfo.size();
				buffer += sizeof(int);

				for (const auto& j : mInfo)
				{
					buffer += SerializeGhoul2Info(buffer, j);
#endif
#endif
				}
			}

			return static_cast<size_t>(buffer - base);
				}

#ifdef REND2
		size_t Deserialize(const char* buffer, size_t size)
		{
			const char* base = buffer;
			size_t count = 0;

			// Free indices
			count = *(int*)buffer;
#else
		size_t Deserialize(const char* buffer)
		{
			const char* base = buffer;

			// Free indices
			size_t count = *(int*)buffer;
#endif
			buffer += sizeof(int);

#ifdef SP_GAME
			m_free_indecies_.assign((int*)buffer, (int*)buffer + count);
#else
			mFreeIndecies.assign((int*)buffer, (int*)buffer + count);
#endif
			buffer += sizeof(int) * count;

#if defined(SP_GAME) && !defined(REND2)
			memcpy(m_ids_, buffer, sizeof m_ids_);
			buffer += sizeof m_ids_;

			// Ghoul2 infos
			for (auto& m_info : m_infos_)
			{
				m_info.clear();

				count = *(int*)buffer;
				buffer += sizeof(int);

				m_info.resize(count);

				for (size_t j = 0; j < count; j++)
				{
					buffer += DeserializeGhoul2Info(buffer, m_info[j]);
				}
			}

			return static_cast<size_t>(buffer - base);
		}

	~Ghoul2InfoArray()
		{
			if (m_free_indecies_.size() < MAX_G2_MODELS)
			{
#else
			// IDs
			memcpy(m_ids_, buffer, sizeof(m_ids_));
			buffer += sizeof(m_ids_);

#ifdef REND2
			// Ghoul2 infos
			for (size_t i = 0; i < MAX_G2_MODELS; i++)
			{
#ifdef SP_GAME
				m_infos_[i].clear();

				count = *(int*)buffer;
				buffer += sizeof(int);

				m_infos_[i].resize(count);

				for (size_t j = 0; j < count; j++)
				{
					buffer += DeserializeGhoul2Info(buffer, m_infos_[i][j]);
				}
			}

			return static_cast<size_t>(buffer - base);
			}

		~Ghoul2InfoArray()
		{
			if (m_free_indecies_.size() < MAX_G2_MODELS)
			{
#else
				mInfos[i].clear();

				count = *(int*)buffer;
				buffer += sizeof(int);

				mInfos[i].resize(count);

				for (size_t j = 0; j < count; j++)
				{
					buffer += DeserializeGhoul2Info(buffer, mInfos[i][j]);
				}
			}

			return static_cast<size_t>(buffer - base);
		}
#endif
#else
			for (auto& mInfo : mInfos)
			{
				mInfo.clear();

				count = *(int*)buffer;
				buffer += sizeof(int);

				mInfo.resize(count);

				for (size_t j = 0; j < count; j++)
				{
					buffer += DeserializeGhoul2Info(buffer, mInfo[j]);
				}
			}

			return static_cast<size_t>(buffer - base);
		}
#endif
#endif
#endif
#if G2API_DEBUG
#ifdef SP_GAME
		char mess[1000];
#ifdef REND2
		sprintf(mess, "************************\nLeaked %ld ghoul2info slots\n", MAX_G2_MODELS - m_free_indecies_.size());
#else
		sprintf(mess, "************************\nLeaked %zu ghoul2info slots\n", static_cast<size_t>(MAX_G2_MODELS) - m_free_indecies_.size());
#endif
		Com_DPrintf(mess);
#else
#ifdef DEDICATED
		~Ghoul2InfoArray()
		{
			if (mFreeIndecies.size() < MAX_G2_MODELS)
			{
				Com_OPrintf("************************\nLeaked %d ghoul2info slots\n", MAX_G2_MODELS - mFreeIndecies.size());
#else
		~Ghoul2InfoArray()
		{
			char mess[1000];
			if (mFreeIndecies.size() < MAX_G2_MODELS)
			{
				sprintf(mess, "************************\nLeaked %d ghoul2info slots\n", MAX_G2_MODELS - mFreeIndecies.size());
				OutputDebugString(mess);
#endif
				int i;
				for (i = 0; i < MAX_G2_MODELS; i++)
				{
					list<int>::iterator j;
#ifndef REND2
					for (j = mFreeIndecies.begin(); j != mFreeIndecies.end(); ++j)
					{
#else
					for (j = mFreeIndecies.begin(); j != mFreeIndecies.end(); j++)
					{
#endif
						if (*j == i)
							break;
					}
					if (j == mFreeIndecies.end())
					{
#ifndef DEDICATED
						sprintf(mess, "Leaked Info idx=%d id=%d sz=%d\n", i, m_ids_[i], mInfos[i].size());
						OutputDebugString(mess);
						if (mInfos[i].size())
						{
							sprintf(mess, "%s\n", mInfos[i][0].mFileName);
							OutputDebugString(mess);
						}
					}
					}
				}
			else
			{
				OutputDebugString("No ghoul2 info slots leaked\n");
#else
						Com_OPrintf("Leaked Info idx=%d id=%d sz=%d\n", i, m_ids_[i], mInfos[i].size());
						if (mInfos[i].size())
						{
							Com_OPrintf("%s\n", mInfos[i][0].mFileName);
						}
			}
			}
		}
			else
			{
				Com_OPrintf("No ghoul2 info slots leaked\n");
#endif
			}
			}
#endif
#endif
#ifdef SP_GAME
		for (int i = 0; i < MAX_G2_MODELS; i++)
		{
			std::list<int>::iterator j;
			for (j = m_free_indecies_.begin(); j != m_free_indecies_.end(); ++j)
			{
				if (*j == i)
					break;
			}
			if (j == m_free_indecies_.end())
			{
#if G2API_DEBUG
#ifdef REND2
				sprintf(mess, "Leaked Info idx=%d id=%d sz=%ld\n", i, m_ids_[i], m_infos_[i].size());
#else
				sprintf(mess, "Leaked Info idx=%d id=%d sz=%zu\n", i, m_ids_[i], m_infos_[i].size());
#endif
				Com_DPrintf(mess);
				if (m_infos_[i].size())
				{
					sprintf(mess, "%s\n", m_infos_[i][0].mFileName);
					Com_DPrintf(mess);
				}
#endif
				DeleteLow(i);
			}
		}
		}
#if G2API_DEBUG
		else
		{
			Com_DPrintf("No ghoul2 info slots leaked\n");
			}
#endif
		}

#ifdef REND2
int New()
{
	if (m_free_indecies_.empty())
	{
#else
int New() override
{
	if (m_free_indecies_.empty())
	{
#endif
		assert(0);
		Com_Error(ERR_FATAL, "Out of ghoul2 info slots");
	}
#ifndef REND2
	// gonna pull from the front, doing a
	const int idx = *m_free_indecies_.begin();
#else
	int idx = *m_free_indecies_.begin();
#endif
	m_free_indecies_.erase(m_free_indecies_.begin());
	return m_ids_[idx];
#ifndef REND2
}
bool IsValid(const int handle) const override
{
	if (!handle)
	{
		return false;
	}
	assert(handle > 0); //negative handle???
#else
}
bool IsValid(int handle) const
{
	if (handle <= 0)
	{
		return false;
	}
#endif
	assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
	if (m_ids_[handle & G2_INDEX_MASK] != handle) // not a valid handle, could be old
	{
#else
#ifdef REND2
		int New()
		{
			if (mFreeIndecies.empty())
			{
#else
		int New() override
		{
			if (mFreeIndecies.empty())
			{
#endif
				assert(0);
				Com_Error(ERR_FATAL, "Out of ghoul2 info slots");
			}
#ifndef REND2
			// gonna pull from the front, doing a
			const int idx = *mFreeIndecies.begin();
#else
			int idx = *mFreeIndecies.begin();
#endif
			mFreeIndecies.erase(mFreeIndecies.begin());
			return m_ids_[idx];
		}

		bool IsValid(const int handle) const override
		{
#ifndef REND2
			if (!handle)
			{
				return false;
			}
#endif

			if (handle <= 0)
			{
#ifndef FINAL_BUILD
#ifdef REND2
				Com_Printf(S_COLOR_RED "G2 WARNING: invalid handle (%d)\n", handle);
#else
				Com_Printf(S_COLOR_RED "G2 WARNING: negative or zero handle (%d)\n", handle);
#endif
#endif
				return false;
			}

			const int index = (handle & G2_INDEX_MASK);

			if (index < 0 || index >= MAX_G2_MODELS)
			{
#ifndef FINAL_BUILD
				Com_Printf(S_COLOR_RED "G2 WARNING: handle index out of range (%d)\n", index);
#endif
				return false;
			}

			if (m_ids_[index] != handle)
			{
#ifndef FINAL_BUILD
#ifdef REND2
				Com_Printf(S_COLOR_RED "G2 WARNING: stale or mismatched handle (%d)\n", handle);
#else
				Com_Printf(S_COLOR_RED "G2 WARNING: stale or invalid handle (%d)\n", handle);
#endif
#endif
#endif
				return false;
			}
			return true;
		}
#if defined(SP_GAME) && !defined(REND2)
		void Delete(const int handle) override
		{
			if (!handle)
			{
#ifdef _DEBUG
				Com_Printf("^3WARNING: CGhoul2InfoArray::Delete called with NULL handle\n");
#endif
				return;
			}

			const int index = (handle & G2_INDEX_MASK);

			// Validate index range
			if (index < 0 || index >= MAX_G2_MODELS)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: CGhoul2InfoArray::Delete index %d out of range (MAX %d)\n",
					index, MAX_G2_MODELS);
#endif
				return;
			}

			// Validate handle matches stored ID
			if (m_ids_[index] != handle)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: CGhoul2InfoArray::Delete handle mismatch: got %d, expected %d\n",
					handle, m_ids_[index]);
#endif
				return;
			}

			// All good — perform deletion
			DeleteLow(index);
		}
	g2vec<CGhoul2Info>& Get(const int handle) override
		{
			// Validate handle
			if (handle <= 0)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: CGhoul2InfoArray::Get called with invalid handle %d\n", handle);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			const int index = (handle & G2_INDEX_MASK);

			// Validate index range
			if (index < 0 || index >= MAX_G2_MODELS)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: CGhoul2InfoArray::Get index %d out of range (MAX %d)\n",
					index, MAX_G2_MODELS);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			// Validate handle matches stored ID
			if (m_ids_[index] != handle)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: CGhoul2InfoArray::Get handle mismatch: got %d, expected %d\n",
					handle, m_ids_[index]);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			// All good
			return m_infos_[index];
		}
	const g2vec<CGhoul2Info>& Get(const int handle) const override
		{
#else
#ifdef REND2
		void Delete(int handle)
		{
			if (handle <= 0)
			{
#ifdef SP_GAME
				return;
			}
			assert(handle > 0); //null handle
#else
				return;
		}
#endif
#else
		void Delete(const int handle) override
		{
			if (!handle)
			{
				return;
			}
			assert(handle > 0); //null handle
#endif
			assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
			assert(m_ids_[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
			if (m_ids_[handle & G2_INDEX_MASK] == handle)
			{
				DeleteLow(handle & G2_INDEX_MASK);
			}
		}
#ifndef REND2
	g2vec<CGhoul2Info>& Get(const int handle) override
		{
#else
	g2vec<CGhoul2Info>& Get(int handle)
		{
#endif
			assert(handle > 0); //null handle
			assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
			assert(m_ids_[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
#ifndef DEDICATED
			assert(!(handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || m_ids_[handle & G2_INDEX_MASK] != handle));
#endif

#ifdef SP_GAME
			return m_infos_[handle & G2_INDEX_MASK];
#elif defined(DEDICATED)
			if (handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || m_ids_[handle &
				G2_INDEX_MASK] != handle)
			{
			static g2vec<CGhoul2Info> null;
				null.clear();
				return null;
			}
#endif

#ifndef SP_GAME
			return mInfos[handle & G2_INDEX_MASK];
#endif
#ifndef REND2
		}
	const g2vec<CGhoul2Info>& Get(const int handle) const override
		{
#else
		}
	const g2vec<CGhoul2Info>& Get(int handle) const
		{
#endif
#endif
			assert(handle > 0);
			assert(m_ids_[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
#ifdef SP_GAME
			return m_infos_[handle & G2_INDEX_MASK];
#else
			return mInfos[handle & G2_INDEX_MASK];
#endif
		}

#if G2API_DEBUG
#ifdef SP_GAME
	g2vec<CGhoul2Info>& GetDebug(int handle)
		{
#ifdef REND2
			// Validate handle
			if (handle <= 0)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: GetDebug called with invalid handle %d\n", handle);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			const int index = (handle & G2_INDEX_MASK);

			// Validate index range
			if (index < 0 || index >= MAX_G2_MODELS)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: GetDebug index %d out of range (MAX %d)\n",
					index, MAX_G2_MODELS);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			// Validate handle matches stored ID
			if (m_ids_[index] != handle)
			{
#ifdef _DEBUG
				Com_Printf("^1ERROR: GetDebug handle mismatch: got %d, expected %d\n",
					handle, m_ids_[index]);
#endif
			static g2vec<CGhoul2Info> dummy;
				return dummy;
			}

			// All good
			return m_infos_[index];
		}
		void TestAllAnims()
		{
			int j;
			for (j = 0; j < MAX_G2_MODELS; j++)
			{
				vector<CGhoul2Info>& ghoul2 = m_infos_[j];
				int i;
				for (i = 0; i < ghoul2.size(); i++)
				{
#else
			assert(!(handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || m_ids_[handle & G2_INDEX_MASK] != handle));

			return m_infos_[handle & G2_INDEX_MASK];
				}
		void TestAllAnims()
		{
			for (size_t j = 0; j < MAX_G2_MODELS; j++)
			{
			g2vec<CGhoul2Info>& ghoul2 = m_infos_[j];
				for (size_t i = 0; i < ghoul2.size(); i++)
				{
#endif
#else
		vector<CGhoul2Info>& GetDebug(int handle)
		{
			static vector<CGhoul2Info> null;
			if (handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || m_ids_[handle & G2_INDEX_MASK] != handle)
			{
				return *(vector<CGhoul2Info> *)0; // null reference, intentional
			}
			return mInfos[handle & G2_INDEX_MASK];
		}
		void TestAllAnims()
		{
			int j;
			for (j = 0; j < MAX_G2_MODELS; j++)
			{
				vector<CGhoul2Info>& ghoul2 = mInfos[j];
				int i;
				for (i = 0; i < ghoul2.size(); i++)
				{
#endif
					if (G2_SetupModelPointers(&ghoul2[i]))
					{
						G2ANIM(&ghoul2[i], "Test All");
					}
				}
			}
		}
#endif
				};

	static Ghoul2InfoArray* singleton = nullptr;
	IGhoul2InfoArray& TheGhoul2InfoArray()
	{
		if (!singleton) {
			singleton = new Ghoul2InfoArray;
		}
		return *singleton;
	}

#ifdef DEDICATED
	// this is the ONLY function to read entity states directly
	void G2API_CleanGhoul2Models(CGhoul2Info_v * *ghoul2Ptr)
	{
		if (*ghoul2Ptr)
		{
			CGhoul2Info_v& ghoul2 = **ghoul2Ptr;
#else
#ifdef SP_GAME
#if G2API_DEBUG
g2vec<CGhoul2Info>& DebugG2Info(int handle)
	{
		return ((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->GetDebug(handle);
	}

	static CGhoul2Info& DebugG2InfoI(int handle, int item)
	{
		return ((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->GetDebug(handle)[item];
	}

	static void TestAllGhoul2Anims()
	{
		((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->TestAllAnims();
	}
#endif
#endif

#define PERSISTENT_G2DATA "g2infoarray"

	void RestoreGhoul2InfoArray()
	{
#ifndef SP_GAME
		if (singleton == nullptr)
		{
#endif
			// Create the ghoul2 info array. It can already exist here: after a vid_restart the
			// server frame (G_RunFrame) may touch ghoul2 before R_Init() runs, which creates a
			// new, empty array. Restore the stored data in that case too - otherwise every
			// entity keeps an invalid handle, loses its models and the game adds new models
			// into the wrong list (crash in G2API_AttachG2Model / G2_GetBoltMatrixLow).
			TheGhoul2InfoArray();

			size_t size = 0;
			const void* data = ri.PD_Load(PERSISTENT_G2DATA, &size);
			if (data == nullptr)
			{
				return;
			}

#ifdef REND2
#ifdef SP_GAME
#ifdef _DEBUG
			size_t read =
#endif // _DEBUG
				singleton->Deserialize((const char*)data, size);
			R_Free((void*)data);
#ifdef _DEBUG
			assert(read == size);
#endif
#else
			size_t read = singleton->Deserialize((const char*)data, size);
			Z_Free((void*)data);

			assert(read == size);
		}
#endif
#else
#ifdef _DEBUG
			const size_t read =
#endif // _DEBUG
				singleton->Deserialize(static_cast<const char*>(data));
#ifdef SP_GAME
			R_Free(const_cast<void*>(data));
#else
			Z_Free((void*)data);
#endif
#ifdef _DEBUG
			assert(read == size);
#endif
#ifndef SP_GAME
	}
#endif
#endif
		}

	void SaveGhoul2InfoArray()
	{
#if !defined(SP_GAME) || !defined(REND2)
		const size_t size = singleton->GetSerializedSize();
#else
		size_t size = singleton->GetSerializedSize();
#endif
#ifdef SP_GAME
		void* data = R_Malloc(size, TAG_GHOUL2, qfalse);
#else
		void* data = Z_Malloc(size, TAG_GHOUL2);
#endif
#ifndef REND2
#ifdef _DEBUG
		const size_t written =
#endif // _DEBUG
			singleton->Serialize(static_cast<char*>(data));
#else
		size_t written = singleton->Serialize((char*)data);
#endif

#ifdef SP_GAME
#ifdef _DEBUG
		assert(written == size);
#endif // _DEBUG
#else
		assert(written == size);
#endif
		if (!ri.PD_Store(PERSISTENT_G2DATA, data, size))
		{
			Com_Printf(S_COLOR_RED "ERROR: Failed to store persistent renderer data.\n");
		}
	}

	// this is the ONLY function to read entity states directly
#ifdef SP_GAME
	void G2API_CleanGhoul2Models(CGhoul2Info_v & ghoul2)
	{
#else
	void G2API_CleanGhoul2Models(CGhoul2Info_v * *ghoul2Ptr)
	{
		if (*ghoul2Ptr)
		{
#endif
#if !defined(SP_GAME) && !defined(REND2)
			CGhoul2Info_v& ghoul2 = **ghoul2Ptr;
#elif !defined(SP_GAME)
			CGhoul2Info_v& ghoul2 = *(*ghoul2Ptr);
#endif
#endif
#ifdef _G2_GORE
			G2API_ClearSkinGore(ghoul2);
#endif

#ifdef SP_GAME
			ghoul2.~CGhoul2Info_v();
		}

		qhandle_t G2API_PrecacheGhoul2Model(const char* fileName)
		{
			return RE_RegisterModel(fileName);
		}

		// initialise all that needs to be on a new Ghoul II model
		int G2API_InitGhoul2Model(
			CGhoul2Info_v & ghoul2,
			const char* fileName,
			const int modelIndex,
			const qhandle_t customSkin,
			const qhandle_t customShader,
			const int model_flags,
			const int lod_bias)
		{
			int model = 0;

			// ------------------------------------------------------------
			// Validate filename (avoid NULL dereference, fix C6011)
			// ------------------------------------------------------------
			if (fileName == NULL || fileName[0] == '\0')
			{
				Com_Printf("G2API_InitGhoul2Model: WARNING - NULL or empty filename\n");
				return -1;
			}

			// Keep existing macro call, now guaranteed safe
			G2ERROR(fileName && fileName[0], "NULL filename");

			// ------------------------------------------------------------
			// Find a free slot in the ghoul2 array
			// ------------------------------------------------------------
			for (model = 0; model < static_cast<int>(ghoul2.size()); model++)
			{
#else
			delete* ghoul2Ptr;
			*ghoul2Ptr = nullptr;
			}
		}

#ifndef DEDICATED
	qboolean G2_ShouldRegisterServer(void)
	{
#else
	static qboolean G2_ShouldRegisterServer(void)
	{
		if (!ri.GetCurrentVM)
			return qfalse;
#endif
#ifndef REND2
		const vm_t* currentVM = ri.GetCurrentVM();
#else
		vm_t* currentVM = ri.GetCurrentVM();
#endif

		if (currentVM && currentVM->slot == VM_GAME)
		{
			if (ri.Cvar_VariableIntegerValue("cl_running") &&
				ri.Com_TheHunkMarkHasBeenMade() && ShaderHashTableExists())
			{ //if the hunk has been marked then we are now loading client assets so don't load on server.
				//if the hunk has been marked then we are now loading client assets so don't load on server.
				return qfalse;
			}

			return qtrue;
		}
		return qfalse;
	}

	qhandle_t G2API_PrecacheGhoul2Model(const char* fileName)
	{
		if (G2_ShouldRegisterServer())
			return RE_RegisterServerModel(fileName);
#ifdef REND2
		else
			return RE_RegisterModel(fileName);
	}

	void CL_InitRef(void);
#else
		return RE_RegisterModel(fileName);
	}
#endif

	// initialise all that needs to be on a new Ghoul II model
	int G2API_InitGhoul2Model(CGhoul2Info_v * *ghoul2Ptr, const char* fileName, int modelIndex, const qhandle_t customSkin, const qhandle_t customShader, int model_flags, const int lod_bias)
	{
		int model = 0;
#ifdef REND2
		CGhoul2Info		newModel;
#endif

		// are we actually asking for a model to be loaded.
		if (!fileName || !fileName[0])
		{
			assert(0);
			return -1;
		}

#ifndef REND2
		if (!*ghoul2Ptr)
		{
#else
		if (!(*ghoul2Ptr))
		{
#endif
			* ghoul2Ptr = new CGhoul2Info_v;
		}

#ifndef REND2
		CGhoul2Info_v& ghoul2 = **ghoul2Ptr;
#else
		CGhoul2Info_v& ghoul2 = *(*ghoul2Ptr);
#endif

		// find a free spot in the list
		for (model = 0; model < ghoul2.size(); model++)
		{
#endif
			if (ghoul2[model].mModelindex == -1)
			{
				ghoul2[model] = CGhoul2Info();  // reset slot
				break;
			}
		}

#ifdef SP_GAME
		// ------------------------------------------------------------
		// If no free slot, append a new one
		// ------------------------------------------------------------
		if (model == static_cast<int>(ghoul2.size()))
		{
			// Only warn if we go beyond the old “expected” limit of 8
			if (model >= 8)
			{
				Com_Printf("G2API_InitGhoul2Model: WARNING - model index %d reached upper expected limit for model '%s'\n", model, fileName);
			}

			CGhoul2Info info;
			Q_strncpyz(info.mFileName, fileName, sizeof(info.mFileName));
			info.mModelindex = 0;

			if (G2_TestModelPointers(&info))
			{
				ghoul2.push_back(CGhoul2Info());
			}
			else
			{
				return -1;
			}
		}

		// ------------------------------------------------------------
		// Initialise chosen slot
		// ------------------------------------------------------------
		Q_strncpyz(ghoul2[model].mFileName, fileName, sizeof(ghoul2[model].mFileName));
#else
		if (model == ghoul2.size())
		{	//init should not be used to create additional models, only the first one
			//init should not be used to create additional models, only the first one
			assert(ghoul2.size() < 4); //use G2API_CopySpecificG2Model to add models
			ghoul2.push_back(CGhoul2Info());
		}

		strcpy(ghoul2[model].mFileName, fileName);
#endif
		ghoul2[model].mModelindex = model;

		// Validate model pointers
		if (!G2_TestModelPointers(&ghoul2[model]))
		{
#ifdef SP_GAME
			ghoul2[model].mFileName[0] = '\0';
#else
			ghoul2[model].mFileName[0] = 0;
#endif
			ghoul2[model].mModelindex = -1;
		}
		else
		{
			// Initialize bone and bolt lists
			G2_Init_Bone_List(ghoul2[model].mBlist, ghoul2[model].aHeader->numBones);
			G2_Init_Bolt_List(ghoul2[model].mBltlist);

			// Apply customizations
			ghoul2[model].mCustomShader = customShader;
			ghoul2[model].mCustomSkin = customSkin;
			ghoul2[model].mLodBias = lod_bias;
			ghoul2[model].mAnimFrameDefault = 0;
			ghoul2[model].mFlags = 0;

			// No bolt link by default
			ghoul2[model].mModelBoltLink = -1;
		}

		return ghoul2[model].mModelindex;
		}

	qboolean G2API_SetLodBias(CGhoul2Info * ghlInfo, const int lod_bias)
	{
#ifdef SP_GAME
#ifndef REND2
		G2ERROR(ghlInfo, "NULL ghlInfo");
#else
		G2ERROR(ghlInfo, "G2API_SetLodBias: NULL ghlInfo");
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
			ghlInfo->mLodBias = lod_bias;
			return qtrue;
		}
		return qfalse;
	}
#ifndef REND2
	extern void G2API_SetSurfaceOnOffFromSkin(CGhoul2Info * ghlInfo, qhandle_t render_skin);	//tr_ghoul2.cpp
#endif

	qboolean G2API_SetSkin(CGhoul2Info * ghlInfo, const qhandle_t customSkin, const qhandle_t render_skin)
	{
#ifndef REND2
		G2ERROR(ghlInfo, "NULL ghlInfo");
#else
		G2ERROR(ghlInfo, "G2API_SetSkin: NULL ghlInfo");
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
#else
#if defined(DEDICATED) || defined(REND2)
		if (ghlInfo)
		{
#else
		if (G2_SetupModelPointers(ghlInfo))
		{
#endif
			ghlInfo->mLodBias = lod_bias;
			return qtrue;
		}
		return qfalse;
		}

	void G2_SetSurfaceOnOffFromSkin(CGhoul2Info * ghlInfo, qhandle_t renderSkin);

	qboolean G2API_SetSkin(CGhoul2Info_v & ghoul2, const int modelIndex, const qhandle_t customSkin, const qhandle_t render_skin)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

#if defined(DEDICATED) || defined(REND2)
		if (ghlInfo)
		{
#else
		if (G2_SetupModelPointers(ghlInfo))
		{
#endif
#endif
			ghlInfo->mCustomSkin = customSkin;
			if (render_skin)
			{//this is going to set the surfs on/off matching the skin file
#if defined(SP_GAME) && !defined(REND2)
				G2API_SetSurfaceOnOffFromSkin(ghlInfo, render_skin);
#else
			//this is going to set the surfs on/off matching the skin file
				G2_SetSurfaceOnOffFromSkin(ghlInfo, render_skin);
#endif
			}
			return qtrue;
		}
		return qfalse;
		}

	qboolean G2API_SetShader(CGhoul2Info * ghlInfo, const qhandle_t customShader)
	{
#ifdef DEDICATED
		if (ghlInfo)
		{
#else
#ifdef REND2
#ifdef SP_GAME
		G2ERROR(ghlInfo, "G2API_SetShader: NULL ghlInfo");
		if (ghlInfo)
		{
#else
		if (ghlInfo)
		{
#endif
#else
#ifdef SP_GAME
		G2ERROR(ghlInfo, "NULL ghlInfo");
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
#endif
#endif
			ghlInfo->mCustomShader = customShader;
			return qtrue;
		}
		return qfalse;
		}

#ifdef SP_GAME
	qboolean G2API_SetSurfaceOnOff(CGhoul2Info * ghlInfo, const char* surfaceName, const int flags)
	{
#ifdef REND2
		G2ERROR(ghlInfo, "G2API_SetSurfaceOnOff: NULL ghlInfo");
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
			G2ERROR(!(flags & ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS)), "G2API_SetSurfaceOnOff Illegal Flags");
			// ensure we flush the cache
			ghlInfo->mMeshFrameNum = 0;
			return G2_SetSurfaceOnOff(ghlInfo, surfaceName, flags);
#ifdef REND2
		}
		return qfalse;
	}
#else
		}
		return qfalse;
		}
#endif
#else
	qboolean G2API_SetSurfaceOnOff(CGhoul2Info_v & ghoul2, const char* surfaceName, const int flags)
	{
		CGhoul2Info* ghlInfo = nullptr;

		if (ghoul2.size() > 0)
		{
			ghlInfo = &ghoul2[0];
		}

		if (ghlInfo && G2_SetupModelPointers(ghlInfo))
		{
			// ensure we flush the cache
			ghlInfo->mMeshFrameNum = 0;
			return G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, surfaceName, flags);
		}
		return qfalse;
	}

	int G2API_GetSurfaceOnOff(CGhoul2Info * ghlInfo, const char* surfaceName)
	{
#if defined(DEDICATED) || defined(REND2)
		if (ghlInfo)
		{
#else
		if (G2_SetupModelPointers(ghlInfo))
		{
#endif
			return G2_IsSurfaceOff(ghlInfo, ghlInfo->mSlist, surfaceName);
		}
		return -1;
		}
#endif

	qboolean G2API_SetRootSurface(CGhoul2Info_v & ghlInfo, const int modelIndex, const char* surfaceName)
	{
#ifdef SP_GAME
		G2ERROR(ghlInfo.IsValid(), "Invalid ghlInfo");
		G2ERROR(surfaceName, "Invalid surfaceName");
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
#ifdef SP_GAME
			G2ERROR(modelIndex >= 0 && modelIndex < ghlInfo.size(), "Bad Model Index");
#endif
			if (modelIndex >= 0 && modelIndex < ghlInfo.size() && ghlInfo[modelIndex].mValid)
			{
				return G2_SetRootSurface(ghlInfo, modelIndex, surfaceName);
			}
		}
		return qfalse;
	}

	int G2API_AddSurface(CGhoul2Info * ghlInfo, const int surfaceNumber, const int poly_number, const float barycentric_i, const float barycentric_j, const int lod)
	{
		if (G2_SetupModelPointers(ghlInfo))
		{
			// ensure we flush the cache
			ghlInfo->mMeshFrameNum = 0;
			return G2_AddSurface(ghlInfo, surfaceNumber, poly_number, barycentric_i, barycentric_j, lod);
		}
		return -1;
	}

	qboolean G2API_RemoveSurface(CGhoul2Info * ghlInfo, const int index)
	{
		if (G2_SetupModelPointers(ghlInfo))
		{
			// ensure we flush the cache
			ghlInfo->mMeshFrameNum = 0;
			return G2_RemoveSurface(ghlInfo->mSlist, index);
		}
		return qfalse;
	}

	int G2API_GetParentSurface(CGhoul2Info * ghlInfo, const int index)
	{
		if (G2_SetupModelPointers(ghlInfo))
		{
			return G2_GetParentSurface(ghlInfo, index);
		}
		return -1;
	}

#ifdef SP_GAME
	int G2API_GetSurfaceRenderStatus(CGhoul2Info * ghlInfo, const char* surfaceName)
	{
#ifdef REND2
		G2ERROR(surfaceName, "G2API_GetSurfaceRenderStatus: Invalid surfaceName");
#else
		G2ERROR(surfaceName, "Invalid surfaceName");
#endif
#else
	int G2API_GetSurfaceRenderStatus(CGhoul2Info_v & ghoul2, const int modelIndex, const char* surfaceName)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
			return G2_IsSurfaceRendered(ghlInfo, surfaceName, ghlInfo->mSlist);
		}
		return -1;
	}

#ifdef SP_GAME
	qboolean G2API_RemoveGhoul2Model(CGhoul2Info_v & ghlInfo, const int modelIndex)
	{
#ifndef REND2
		// sanity check
		if (!ghlInfo.size() || ghlInfo.size() <= modelIndex || modelIndex < 0 || ghlInfo[modelIndex].mModelindex < 0)
		{
#else
		if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || modelIndex < 0 || (ghlInfo[modelIndex].mModelindex < 0))
		{
#endif
			// This can happen during cleanup paths where a model was already removed.
			// Treat as a no-op to avoid crashing gameplay. Log only once to avoid
			// massive per-frame spam that kills performance.
			{
				static qboolean warned_remove_nonexistent = qfalse;
				if (!warned_remove_nonexistent)
				{
					G2WARNING(0, "Remove Nonexistant Model");
					warned_remove_nonexistent = qtrue;
				}
			}
			return qfalse;
		}

#ifdef REND2
		if (modelIndex < ghlInfo.size())
		{
#endif
#else
	qboolean G2API_HasGhoul2ModelOnIndex(CGhoul2Info_v * *ghlRemove, const int modelIndex)
	{
		CGhoul2Info_v& ghlInfo = **ghlRemove;

#ifndef REND2
		if (!ghlInfo.size() || ghlInfo.size() <= modelIndex || ghlInfo[modelIndex].mModelindex == -1)
		{
#else
		if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || (ghlInfo[modelIndex].mModelindex == -1))
		{
#endif
			return qfalse;
		}

		return qtrue;
		}

	qboolean G2API_RemoveGhoul2Model(CGhoul2Info_v * *ghlRemove, const int modelIndex)
	{
		CGhoul2Info_v& ghlInfo = **ghlRemove;

#ifndef REND2
		// sanity check
		if (!ghlInfo.size() || ghlInfo.size() <= modelIndex || ghlInfo[modelIndex].mModelindex == -1)
		{
#else
		if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || (ghlInfo[modelIndex].mModelindex == -1))
		{
#endif
			// if we hit this assert then we are trying to delete a ghoul2 model on a ghoul2 instance that
			// one way or another is already gone.
			assert(0);
			return qfalse;
		}

		if (ghlInfo.size() > modelIndex)
		{
#endif

#ifdef _G2_GORE
			// Cleanup the gore attached to this model
			if (ghlInfo[modelIndex].mGoreSetTag)
			{
				DeleteGoreSet(ghlInfo[modelIndex].mGoreSetTag);
				ghlInfo[modelIndex].mGoreSetTag = 0;
			}
#endif

#if !defined(SP_GAME) || defined(REND2)
			if (ghlInfo[modelIndex].mBoneCache)
			{
#endif

				RemoveBoneCache(ghlInfo[modelIndex].mBoneCache);
#ifndef REND2
				ghlInfo[modelIndex].mBoneCache = nullptr;
#else
				ghlInfo[modelIndex].mBoneCache = 0;
#endif
#if !defined(SP_GAME) || defined(REND2)
			}

			// clear out the vectors this model used.
			ghlInfo[modelIndex].mBlist.clear();
			ghlInfo[modelIndex].mBltlist.clear();
			ghlInfo[modelIndex].mSlist.clear();
#endif

			// set us to be the 'not active' state
			ghlInfo[modelIndex].mModelindex = -1;
#ifdef SP_GAME
			ghlInfo[modelIndex].mFileName[0] = 0;

			ghlInfo[modelIndex] = CGhoul2Info();
#endif

#if !defined(SP_GAME) || defined(REND2)
			int newSize = ghlInfo.size();
			// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
			for (int i = ghlInfo.size() - 1; i > -1; i--)
			{
				if (ghlInfo[i].mModelindex == -1)
				{
					newSize = i;
				}
				// once we hit one that isn't a -1, we are done.
				else
				{
					break;
				}
			}
			// do we need to resize?
			if (newSize != ghlInfo.size())
			{
				// yes, so lets do it
				ghlInfo.resize(newSize);
#endif
#ifndef SP_GAME
			}

			// if we are not using any space, just delete the ghoul2 vector entirely
			if (!ghlInfo.size())
			{
				delete* ghlRemove;
				*ghlRemove = nullptr;
#endif
#if !defined(SP_GAME) || defined(REND2)
			}
		}
#endif
		return qtrue;
		}

#ifdef SP_GAME
#ifdef REND2
	int G2API_GetAnimIndex(const CGhoul2Info * ghlInfo)
	{
		return (ghlInfo)
			? ghlInfo->animModelIndexOffset
			: 0;
#else
	//rww - RAGDOLL_BEGIN
#define		GHOUL2_RAG_STARTED						0x0010
#define		GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled
//rww - RAGDOLL_END

	int G2API_GetAnimIndex(const CGhoul2Info * ghlInfo)
	{
		if (ghlInfo)
		{
			return ghlInfo->animModelIndexOffset;
		}
		return 0;
#endif
	}

	qboolean G2API_SetAnimIndex(CGhoul2Info * ghlInfo, const int index)
	{
		// Is This A Valid G2 Model?
		//---------------------------
		if (ghlInfo)
		{
			// Is This A New Anim Index?
			//---------------------------
			if (ghlInfo->animModelIndexOffset != index)
			{
				ghlInfo->animModelIndexOffset = index;
				// Clear anim size so SetupModelPointers recalcs
				ghlInfo->currentAnimModelSize = 0;					// Clear anim size so SetupModelPointers recalcs

#ifdef REND2
				// Kill All Existing Animation, Blending, Etc.
				//---------------------------------------------
				for (size_t index = 0; index < ghlInfo->mBlist.size(); index++)
				{
					ghlInfo->mBlist[index].flags &= ~(BONE_ANIM_TOTAL);
					ghlInfo->mBlist[index].flags &= ~(BONE_ANGLES_TOTAL);
#else
				for (auto& bone_info : ghlInfo->mBlist)
				{
					bone_info.flags &= ~(BONE_ANIM_TOTAL);
					bone_info.flags &= ~(BONE_ANGLES_TOTAL);
#endif
				}
				}
			return qtrue;
			}
		return qfalse;
		}

	qboolean G2API_SetBoneAnimIndex(
		CGhoul2Info * ghlInfo,
		const int index,
		const int startFrame,
		const int endFrame,
		const int flags,
		const float animSpeed,
		const int acurrent_time,
		const float set_frame,
		const int blend_time)
	{
		// ------------------------------------------------------------
		// Validate ghlInfo pointer (fix C6011)
		// ------------------------------------------------------------
		if (ghlInfo == NULL)
		{
			if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - ghlInfo is NULL\n");
			return qfalse;
		}

		// ------------------------------------------------------------
		// Ragdoll check
		// ------------------------------------------------------------
		if ((ghlInfo->mFlags & GHOUL2_RAG_STARTED) != 0)
		{
			return qfalse;
		}

		qboolean ret = qfalse;

		// ------------------------------------------------------------
		// Validate model pointers
		// ------------------------------------------------------------
		if (G2_SetupModelPointers(ghlInfo))
		{
			// --------------------------------------------------------
			// Range validation (replace asserts with debug prints)
			// --------------------------------------------------------
			if (startFrame < 0)
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - startFrame < 0\n");
			}
			if (startFrame >= ghlInfo->aHeader->numFrames)
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - startFrame >= numFrames\n");
			}
			if (endFrame <= 0)
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - endFrame <= 0\n");
			}
			if (endFrame > ghlInfo->aHeader->numFrames)
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - endFrame > numFrames\n");
			}
			if (set_frame >= ghlInfo->aHeader->numFrames)
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - set_frame >= numFrames\n");
			}
			if (!(set_frame == -1.0f || set_frame >= 0.0f))
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - set_frame < 0 and not -1\n");
			}

			// --------------------------------------------------------
			// Clamp invalid values (original behaviour preserved)
			// --------------------------------------------------------
			int safeStart = startFrame;
			int safeEnd = endFrame;
			float safeSet = set_frame;

			if (safeStart < 0 || safeStart >= ghlInfo->aHeader->numFrames)
			{
				safeStart = 0;
			}
			if (safeEnd <= 0 || safeEnd > ghlInfo->aHeader->numFrames)
			{
				safeEnd = 1;
			}
			if (safeSet != -1.0f &&
				(safeSet < 0.0f || safeSet >= static_cast<float>(ghlInfo->aHeader->numFrames)))
			{
				safeSet = 0.0f;
			}

			ghlInfo->mSkelFrameNum = 0;

			// --------------------------------------------------------
			// Validate bone index
			// --------------------------------------------------------
			if (index < 0 || index >= static_cast<int>(ghlInfo->mBlist.size()))
			{
				if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - Bone index out of range (%s)\n",
					ghlInfo->mFileName);
			}
			else
			{
				if (ghlInfo->mBlist[index].boneNumber < 0)
				{
					if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - Bone index not active (%s)\n",
						ghlInfo->mFileName);
				}
				else
				{
					const int currentTime = G2API_GetTime(acurrent_time);

					ret = G2_Set_Bone_Anim_Index(
						ghlInfo->mBlist,
						index,
						safeStart,
						safeEnd,
						flags,
						animSpeed,
						currentTime,
						safeSet,
						blend_time,
						ghlInfo->aHeader->numFrames);

					G2ANIM(ghlInfo, "G2API_SetBoneAnimIndex");
				}
			}
		}

		// ------------------------------------------------------------
		// Final warning if animation failed
		// ------------------------------------------------------------
		if (ret == qfalse)
		{
			if (ri.Cvar_VariableIntegerValue("developer")) Com_Printf("G2API_SetBoneAnimIndex: WARNING - Failed (%s)\n", ghlInfo->mFileName);
		}

		return ret;
	}

	qboolean G2API_SetBoneAnim(CGhoul2Info * ghlInfo, const char* boneName, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int acurrent_time, const float set_frame, const int blend_time)
	{
		//rww - RAGDOLL_BEGIN
		if (ghlInfo && ghlInfo->mFlags & GHOUL2_RAG_STARTED)
		{
			return qfalse;
		}
		//rww - RAGDOLL_END

		qboolean ret = qfalse;
		G2ERROR(boneName, "NULL boneName");
		if (boneName && ghlInfo && G2_SetupModelPointers(ghlInfo))
		{
			G2ERROR(startFrame >= 0, "startframe<0");
			G2ERROR(startFrame < ghlInfo->aHeader->numFrames, "startframe>=numframes");
			G2ERROR(endFrame > 0, "endframe<=0");
			G2ERROR(endFrame <= ghlInfo->aHeader->numFrames, "endframe>numframes");
			G2ERROR(set_frame < ghlInfo->aHeader->numFrames, "setframe>=numframes");
			G2ERROR(set_frame == -1.0f || set_frame >= 0.0f, "setframe<0 but not -1");
			if (startFrame < 0 || startFrame >= ghlInfo->aHeader->numFrames)
			{
				*const_cast<int*>(&startFrame) = 0; // cast away const
			}
			if (endFrame <= 0 || endFrame > ghlInfo->aHeader->numFrames)
			{
				*const_cast<int*>(&endFrame) = 1;
			}
			if (set_frame != -1.0f && (set_frame < 0.0f || set_frame >= static_cast<float>(ghlInfo->aHeader->numFrames)))
			{
				*const_cast<float*>(&set_frame) = 0.0f;
			}
			ghlInfo->mSkelFrameNum = 0;
			const int currentTime = G2API_GetTime(acurrent_time);
			ret = G2_Set_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame, flags, animSpeed, currentTime, set_frame, blend_time);
			G2ANIM(ghlInfo, "G2API_SetBoneAnim");
		}
		G2WARNING(ret, "G2API_SetBoneAnim Failed");
		return ret;
	}

	qboolean G2API_GetBoneAnim(CGhoul2Info * ghlInfo, const char* boneName, const int acurrent_time, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t * model_list)
	{
#ifdef REND2
		G2ERROR(boneName, "G2API_GetBoneAnim: NULL boneName");

		assert(startFrame != endFrame); //this is bad
		assert(startFrame != flags); //this is bad
		assert(endFrame != flags); //this is bad
		assert(currentFrame != animSpeed); //this is bad

		if (G2_SetupModelPointers(ghlInfo))
		{
			int currentTime = G2API_GetTime(acurrent_time);
#ifdef _DEBUG
			if (*endFrame < 1)
			{
				*endFrame = 1;
			}
			// (MovieDuels 2026-12-02: the frame limits in this file were 10000000 - Raven's sanity check for a GLA of some 30000
			// frames. The Master _humanoid has more than 189000: an animation beyond frame 10000000 was played as frames 0 - 1.)
			if (*endFrame > 10000000)
			{
				*endFrame = 1;
			}
			if (*startFrame < 0)
			{
				*startFrame = 0;
			}
			if (*startFrame > 10000000)
			{
				*startFrame = 1;
			}
			if (*currentFrame < 0.0f)
			{
				*currentFrame = 0.0f;
			}
			if (*currentFrame > 10000000)
			{
				*currentFrame = 1;
			}
#endif

			qboolean ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime, currentFrame, startFrame, endFrame, flags, animSpeed);
			return ret;
		}

		G2WARNING(ret, "G2API_GetBoneAnim Failed");
		return qfalse;
	}
#else
		qboolean ret = qfalse;
		G2ERROR(boneName, "NULL boneName");
		if (G2_SetupModelPointers(ghlInfo))
		{
			const int currentTime = G2API_GetTime(acurrent_time);
			ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime, currentFrame,
				startFrame, endFrame, flags, animSpeed);
		}
		G2WARNING(ret, "G2API_GetBoneAnim Failed");
		return ret;
	}
#endif

	qboolean G2API_GetBoneAnimIndex(CGhoul2Info * ghlInfo, const int iBoneIndex, const int acurrent_time, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t * model_list)
	{
		qboolean ret = qfalse;
		if (G2_SetupModelPointers(ghlInfo))
		{
			const int currentTime = G2API_GetTime(acurrent_time);
			G2NOTE(iBoneIndex >= 0 && iBoneIndex < (int)ghlInfo->mBlist.size(), va("Bad Bone Index (%d:%s)", iBoneIndex, ghlInfo->mFileName));
			if (iBoneIndex >= 0 && iBoneIndex < static_cast<int>(ghlInfo->mBlist.size()))
			{
				G2NOTE(ghlInfo->mBlist[iBoneIndex].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE), "GetBoneAnim on non-animating bone.");
				if (ghlInfo->mBlist[iBoneIndex].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
				{
					int sf = 0, ef = 0;
					ret = G2_Get_Bone_Anim_Index(ghlInfo->mBlist,// boneInfo_v &blist,
						iBoneIndex,		// const int index,
						currentTime,	// const int currentTime,
						currentFrame,	// float *currentFrame,
						&sf,		// int *startFrame,
						&ef,		// int *endFrame,
						flags,			// int *flags,
						animSpeed,		// float *retAnimSpeed,
						ghlInfo->aHeader->numFrames
					);
					G2ERROR(sf >= 0, "returning startframe<0");
					G2ERROR(sf < ghlInfo->aHeader->numFrames, "returning startframe>=numframes");
					G2ERROR(ef > 0, "returning endframe<=0");
					G2ERROR(ef <= ghlInfo->aHeader->numFrames, "returning endframe>numframes");
					if (currentFrame)
					{
						G2ERROR(*currentFrame >= 0.0f, "returning currentframe<0");
						G2ERROR(((int)(*currentFrame)) < ghlInfo->aHeader->numFrames, "returning currentframe>=numframes");
					}
					if (endFrame)
					{
						*endFrame = ef;
					}
					if (startFrame)
					{
						*startFrame = sf;
					}
					G2ANIM(ghlInfo, "G2API_GetBoneAnimIndex");
				}
			}
		}
		if (!ret)
		{
			if (endFrame) *endFrame = 1;
			if (startFrame) *startFrame = 0;
			if (flags) *flags = 0;
			if (currentFrame) *currentFrame = 0.0f;
			if (animSpeed) *animSpeed = 1.0f;
		}
		G2NOTE(ret, "G2API_GetBoneAnimIndex Failed");
		return ret;
	}

	qboolean G2API_GetAnimRange(CGhoul2Info * ghlInfo, const char* boneName, int* startFrame, int* endFrame)
	{
#ifdef REND2
		G2ERROR(boneName, "G2API_GetAnimRange: NULL boneName");
		assert(startFrame != endFrame); //this is bad

		if (boneName && G2_SetupModelPointers(ghlInfo))
		{
			qboolean ret = G2_Get_Bone_Anim_Range(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame);
			G2ANIM(ghlInfo, "G2API_GetAnimRange");
#ifdef _DEBUG
			assert(*endFrame > 0);
			assert(*endFrame < 10000000);
			assert(*startFrame >= 0);
			assert(*startFrame < 10000000);
#endif
			return ret;
		}
		return qfalse;
	}
#else
		qboolean ret = qfalse;
		G2ERROR(boneName, "NULL boneName");
		if (boneName && G2_SetupModelPointers(ghlInfo))
		{
			ret = G2_Get_Bone_Anim_Range(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame);
			G2ANIM(ghlInfo, "G2API_GetAnimRange");
		}
		//	looks like the game checks the return value
		//	G2WARNING(ret,"G2API_GetAnimRange Failed");
		return ret;
	}
#endif

	qboolean G2API_GetAnimRangeIndex(CGhoul2Info * ghlInfo, const int boneIndex, int* startFrame, int* endFrame)
	{
#ifndef REND2
		qboolean ret = qfalse;
#endif
		if (G2_SetupModelPointers(ghlInfo))
		{
			G2ERROR(boneIndex >= 0 && boneIndex < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
			if (boneIndex >= 0 && boneIndex < static_cast<int>(ghlInfo->mBlist.size()))
			{
#ifndef REND2
				ret = G2_Get_Bone_Anim_Range_Index(ghlInfo->mBlist, boneIndex, startFrame, endFrame);
				G2ANIM(ghlInfo, "G2API_GetAnimRange");
			}
		}
		//	looks like the game checks the return value
		//	G2WARNING(ret,"G2API_GetAnimRangeIndex Failed");
		return ret;
#else
				return G2_Get_Bone_Anim_Range_Index(ghlInfo->mBlist, boneIndex, startFrame, endFrame);
	}
	}
		return qfalse;
#endif
	}

	qboolean G2API_PauseBoneAnim(CGhoul2Info * ghlInfo, const char* boneName, const int acurrent_time)
	{
		qboolean ret = qfalse;
		G2ERROR(boneName, "NULL boneName");
		if (boneName && G2_SetupModelPointers(ghlInfo))
		{
			const int currentTime = G2API_GetTime(acurrent_time);
			ret = G2_Pause_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime);
			G2ANIM(ghlInfo, "G2API_PauseBoneAnim");
		}
		G2NOTE(ret, "G2API_PauseBoneAnim Failed");
		return ret;
	}

	qboolean G2API_PauseBoneAnimIndex(CGhoul2Info * ghlInfo, const int boneIndex, const int acurrent_time)
	{
		qboolean ret = qfalse;
		if (G2_SetupModelPointers(ghlInfo))
		{
			const int currentTime = G2API_GetTime(acurrent_time);
			G2ERROR(boneIndex >= 0 && boneIndex < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
			if (boneIndex >= 0 && boneIndex < static_cast<int>(ghlInfo->mBlist.size()))
			{
				ret = G2_Pause_Bone_Anim_Index(ghlInfo->mBlist, boneIndex, currentTime, ghlInfo->aHeader->numFrames);
				G2ANIM(ghlInfo, "G2API_PauseBoneAnimIndex");
			}
		}
		G2WARNING(ret, "G2API_PauseBoneAnimIndex Failed");
		return ret;
	}

	qboolean G2API_IsPaused(CGhoul2Info * ghlInfo, const char* boneName)
	{
		qboolean ret = qfalse;
		G2ERROR(boneName, "NULL boneName");
		if (boneName && G2_SetupModelPointers(ghlInfo))
		{
			ret = G2_IsPaused(ghlInfo, ghlInfo->mBlist, boneName);
		}
		G2WARNING(ret, "G2API_IsPaused Failed");
		return ret;
#else
	qboolean G2API_RemoveGhoul2Models(CGhoul2Info_v * *ghlRemove)
	{//remove 'em ALL!
		//remove 'em ALL!
		CGhoul2Info_v& ghlInfo = **ghlRemove;
#ifdef REND2
		int	modelIndex = 0;
		int newSize = 0;
		int i = 0;
#endif

		// sanity check
		if (!ghlInfo.size())
		{// if we hit this then we are trying to delete a ghoul2 model on a ghoul2 instance that
			// if we hit this then we are trying to delete a ghoul2 model on a ghoul2 instance that
			// one way or another is already gone.
			return qfalse;
		}

#ifndef REND2
		for (int modelIndex = 0; modelIndex < ghlInfo.size(); modelIndex++)
		{
#else
		for (modelIndex = 0; modelIndex < ghlInfo.size(); modelIndex++)
		{
#endif
			if (ghlInfo[modelIndex].mModelindex == -1)
			{
				continue;
			}
#ifdef _G2_GORE
			// Cleanup the gore attached to this model
			if (ghlInfo[modelIndex].mGoreSetTag)
			{
				DeleteGoreSet(ghlInfo[modelIndex].mGoreSetTag);
				ghlInfo[modelIndex].mGoreSetTag = 0;
			}
#endif

			if (ghlInfo[modelIndex].mBoneCache)
			{
				RemoveBoneCache(ghlInfo[modelIndex].mBoneCache);
#ifndef REND2
				ghlInfo[modelIndex].mBoneCache = nullptr;
#else
				ghlInfo[modelIndex].mBoneCache = 0;
#endif
			}

			// clear out the vectors this model used.
			ghlInfo[modelIndex].mBlist.clear();
			ghlInfo[modelIndex].mBltlist.clear();
			ghlInfo[modelIndex].mSlist.clear();

			// set us to be the 'not active' state
			ghlInfo[modelIndex].mModelindex = -1;
		}

#ifndef REND2
		int newSize = ghlInfo.size();
		// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
		for (int i = ghlInfo.size() - 1; i > -1; i--)
		{
#else
		newSize = ghlInfo.size();
		// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
		for (i = ghlInfo.size() - 1; i > -1; i--)
		{
#endif
			if (ghlInfo[i].mModelindex == -1)
			{
				newSize = i;
			}
			// once we hit one that isn't a -1, we are done.
			else
			{
				break;
			}
		}
		// do we need to resize?
		if (newSize != ghlInfo.size())
		{
			// yes, so lets do it
			ghlInfo.resize(newSize);
		}

		// if we are not using any space, just delete the ghoul2 vector entirely
		if (!ghlInfo.size())
		{
			delete* ghlRemove;
			*ghlRemove = nullptr;
		}
		return qtrue;
		}

	//check if a bone exists on skeleton without actually adding to the bone list -rww
	qboolean G2API_DoesBoneExist(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

		if (G2_SetupModelPointers(ghlInfo))
		{ //model is valid
#ifdef REND2
			mdxaHeader_t* mdxa = ghlInfo->currentModel->data.gla;
			if (mdxa)
			{ //get the skeleton data and iterate through the bones
				int i = 0;
				mdxaSkel_t* skel = nullptr;
				mdxaSkelOffsets_t* offsets = nullptr;

				offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

				for (i = 0; i < mdxa->numBones; i++)
				{
					skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
					if (!Q_stricmp(skel->name, boneName))
					{ //got it
						return qtrue;
					}
				}
			}
		}

		//guess it doesn't exist
		return qfalse;
	}
#else
		//model is valid
			mdxaHeader_t* mdxa = ghlInfo->currentModel->mdxa;
			if (mdxa)
			{
#ifdef DEDICATED
				//get the skeleton data and iterate through the bones
				const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(mdxa) + sizeof(mdxaHeader_t));

				for (int i = 0; i < mdxa->numBones; i++)
				{
					const auto skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[i]);
#else
				const auto offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

				for (int i = 0; i < mdxa->numBones; i++)
				{
					const auto skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
#endif
					if (!Q_stricmp(skel->name, boneName))
					{
						//got it
						return qtrue;
					}
				}
				}
			}

		//guess it doesn't exist
		return qfalse;
		}
#endif

	//rww - RAGDOLL_BEGIN
#define		GHOUL2_RAG_STARTED						0x0010
#define		GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled

//rww - RAGDOLL_END

	qboolean G2API_SetBoneAnimIndex(CGhoul2Info * ghlInfo, const int index, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float set_frame, const int blend_time)
	{
		qboolean setPtrs = qfalse;
		qboolean res = qfalse;

		//rww - RAGDOLL_BEGIN
		if (ghlInfo)
		{
			res = G2_SetupModelPointers(ghlInfo);
			setPtrs = qtrue;

			if (res)
			{
				if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
				{
					return qfalse;
				}
			}
		}
		//rww - RAGDOLL_END

		int endFrame = aendFrame;
		int startFrame = astartFrame;
		float safeSet = set_frame;
		assert(endFrame > 0);
		assert(startFrame >= 0);
		// (MovieDuels 2026-12-02: the frame limits in this file were 10000000 - Raven's sanity check for a GLA of some 30000
		// frames. The Master _humanoid has more than 189000: an animation beyond frame 10000000 was played as frames 0 - 1.)
		assert(endFrame < 10000000);
		assert(startFrame < 10000000);
		assert(safeSet >= 0.0f || safeSet == -1.0f);
		assert(safeSet <= 10000000.0f);
		if (endFrame <= 0)
		{
			endFrame = 1;
		}
		if (endFrame >= 10000000)
		{
			endFrame = 1;
		}
		if (startFrame < 0)
		{
			startFrame = 0;
		}
		if (startFrame >= 10000000)
		{
			startFrame = 0;
		}
		if (safeSet < 0.0f && safeSet != -1.0f)
		{
			safeSet = 0.0f;
		}
		if (safeSet > 10000000.0f)
		{
			safeSet = 0.0f;
		}
		if (!setPtrs)
		{
			res = G2_SetupModelPointers(ghlInfo);
		}

		if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
		{
			// ensure we flush the cache
			ghlInfo->mSkelFrameNum = 0;
			return G2_Set_Bone_Anim_Index(ghlInfo->mBlist, index, startFrame, endFrame, flags, animSpeed, currentTime,
				safeSet, blend_time, ghlInfo->aHeader->numFrames);
		}
		return qfalse;
	}

#define _PLEASE_SHUT_THE_HELL_UP

	qboolean G2API_SetBoneAnim(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float set_frame, const int blend_time)
	{
		int endFrame = aendFrame;
		int startFrame = astartFrame;
		float setFrame = set_frame;
#ifndef _PLEASE_SHUT_THE_HELL_UP
		assert(endFrame > 0);
		assert(startFrame >= 0);
		assert(endFrame < 10000000);
		assert(startFrame < 10000000);
		assert(setFrame >= 0.0f || setFrame == -1.0f);
		assert(setFrame <= 10000000.0f);
#endif
		if (endFrame <= 0)
		{
			endFrame = 1;
		}
		if (endFrame >= 10000000)
		{
			endFrame = 1;
		}
		if (startFrame < 0)
		{
			startFrame = 0;
		}
		if (startFrame >= 10000000)
		{
			startFrame = 0;
		}
		if (setFrame < 0.0f && setFrame != -1.0f)
		{
			setFrame = 0.0f;
		}
		if (setFrame > 10000000.0f)
		{
			setFrame = 0.0f;
		}
		if (ghoul2.size() > modelIndex)
		{
			CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
			qboolean setPtrs = qfalse;
			qboolean res = qfalse;

			//rww - RAGDOLL_BEGIN
			if (ghlInfo)
			{
				res = G2_SetupModelPointers(ghlInfo);
				setPtrs = qtrue;

				if (res)
				{
					if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
					{
						return qfalse;
					}
				}
			}
			//rww - RAGDOLL_END

			if (!setPtrs)
			{
				res = G2_SetupModelPointers(ghlInfo);
			}

			if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Set_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame, flags, animSpeed,
					currentTime, setFrame, blend_time);
			}
		}
		return qfalse;
	}

#ifdef REND2
	qboolean G2API_GetBoneAnim(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* animSpeed, int* model_list)
	{
#else
	qboolean G2API_GetBoneAnim(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName, const int acurrent_time, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* animSpeed, int* model_list)
	{
#endif
		assert(startFrame != endFrame); //this is bad
		assert(startFrame != flags); //this is bad
		assert(endFrame != flags); //this is bad
		assert(currentFrame != animSpeed); //this is bad

		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

		if (G2_SetupModelPointers(ghlInfo))
		{
#ifndef REND2
			const int currentTime = G2API_GetTime(acurrent_time);
			const qboolean ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime, currentFrame, startFrame, endFrame, flags, animSpeed, model_list, ghlInfo->mModelindex);
#else
			const int aCurrentTime = G2API_GetTime(currentTime);
			const qboolean ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, aCurrentTime, currentFrame, startFrame, endFrame, flags, animSpeed, model_list, ghlInfo->mModelindex);
#endif
#ifdef _DEBUG
			if (*endFrame < 1)
			{
				*endFrame = 1;
			}
			if (*endFrame > 10000000)
			{
				*endFrame = 1;
			}
			if (*startFrame < 0)
			{
				*startFrame = 0;
			}
			if (*startFrame > 10000000)
			{
				*startFrame = 1;
			}
			if (*currentFrame < 0.0f)
			{
				*currentFrame = 0.0f;
			}
			if (*currentFrame > 10000000)
			{
				*currentFrame = 1;
			}
#endif
			return ret;
		}
		return qfalse;
	}

#if defined(DEDICATED) || defined(REND2)
	qboolean G2API_GetAnimRange(CGhoul2Info * ghlInfo, const char* boneName, int* startFrame, int* endFrame)
	{
#endif

#ifdef REND2
		assert(startFrame != endFrame); //this is bad
		if (G2_SetupModelPointers(ghlInfo))
		{
			qboolean ret = G2_Get_Bone_Anim_Range(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame);
#elif !defined(DEDICATED)
		qboolean G2API_GetAnimRange(CGhoul2Info * ghlInfo, const char* boneName, int* startFrame, int* endFrame)
		{
#endif
#ifndef REND2
			assert(startFrame != endFrame); //this is bad
			if (G2_SetupModelPointers(ghlInfo))
			{
				const qboolean ret = G2_Get_Bone_Anim_Range(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame);
#endif
#ifdef _DEBUG
				assert(*endFrame > 0);
				assert(*endFrame < 10000000);
				assert(*startFrame >= 0);
				assert(*startFrame < 10000000);
				if (*endFrame < 1)
				{
					*endFrame = 1;
				}
				if (*endFrame > 10000000)
				{
					*endFrame = 1;
				}
				if (*startFrame < 0)
				{
					*startFrame = 0;
				}
				if (*startFrame > 10000000)
				{
					*startFrame = 1;
				}
#endif
				return ret;
			}
			return qfalse;
		}

		qboolean G2API_PauseBoneAnim(CGhoul2Info * ghlInfo, const char* boneName, const int currentTime)
		{
			if (G2_SetupModelPointers(ghlInfo))
			{
				return G2_Pause_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime);
			}
			return qfalse;
		}

		qboolean G2API_IsPaused(CGhoul2Info * ghlInfo, const char* boneName)
		{
			if (G2_SetupModelPointers(ghlInfo))
			{
				return G2_IsPaused(ghlInfo->mFileName, ghlInfo->mBlist, boneName);
			}
			return qfalse;
#endif
		}

		qboolean G2API_StopBoneAnimIndex(CGhoul2Info * ghlInfo, const int index)
		{
#ifdef SP_GAME
			qboolean ret = qfalse;
			G2ERROR(ghlInfo, "NULL ghlInfo");
			if (G2_SetupModelPointers(ghlInfo))
			{
				G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
				if (index >= 0 && index < static_cast<int>(ghlInfo->mBlist.size()))
				{
					ret = G2_Stop_Bone_Anim_Index(ghlInfo->mBlist, index);
					G2ANIM(ghlInfo, "G2API_StopBoneAnimIndex");
				}
			}
			return ret;
		}

		qboolean G2API_StopBoneAnim(CGhoul2Info * ghlInfo, const char* boneName)
		{
			qboolean ret = qfalse;
			G2ERROR(boneName, "NULL boneName");
			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
				ret = G2_Stop_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName);
				G2ANIM(ghlInfo, "G2API_StopBoneAnim");
			}
			G2WARNING(ret, "G2API_StopBoneAnim Failed");
			return ret;
		}

		static qboolean G2API_SetBoneAnglesOffsetIndex(CGhoul2Info * ghlInfo, const int index, const vec3_t angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, qhandle_t * model_list, const int blend_time, const int acurrent_time, const vec3_t offset)
		{
			//rww - RAGDOLL_BEGIN
			if (ghlInfo && ghlInfo->mFlags & GHOUL2_RAG_STARTED)
			{
				return qfalse;
			}
			//rww - RAGDOLL_END

			qboolean ret = qfalse;
			if (ghlInfo && G2_SetupModelPointers(ghlInfo))
			{
				const int currentTime = G2API_GetTime(acurrent_time);
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "G2API_SetBoneAnglesIndex:Invalid bone index");
				if (index >= 0 && index < static_cast<int>(ghlInfo->mBlist.size()))
				{
					ret = G2_Set_Bone_Angles_Index(ghlInfo, ghlInfo->mBlist, index, angles, flags, yaw, pitch, roll, blend_time, currentTime, offset);
				}
			}
			G2WARNING(ret, "G2API_SetBoneAnglesIndex Failed");
			return ret;
		}
#else
			if (G2_SetupModelPointers(ghlInfo))
			{
				return G2_Stop_Bone_Anim_Index(ghlInfo->mBlist, index);
			}
			return qfalse;
		}

		qboolean G2API_StopBoneAnim(CGhoul2Info * ghlInfo, const char* boneName)
		{
			if (G2_SetupModelPointers(ghlInfo))
			{
				return G2_Stop_Bone_Anim(ghlInfo->mFileName, ghlInfo->mBlist, boneName);
			}
			return qfalse;
		}
#endif

		qboolean G2API_SetBoneAnglesIndex(CGhoul2Info * ghlInfo, const int index, const vec3_t angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, qhandle_t * model_list, const int blend_time, const int acurrent_time)
		{
#ifdef SP_GAME
#ifdef REND2
			return G2API_SetBoneAnglesOffsetIndex(ghlInfo, index, angles, flags, yaw, pitch, roll, 0, blend_time, acurrent_time, nullptr);
#else
			return G2API_SetBoneAnglesOffsetIndex(ghlInfo, index, angles, flags, yaw, pitch, roll, nullptr, blend_time, acurrent_time, nullptr);
#endif
		}

		qboolean G2API_SetBoneAnglesOffset(CGhoul2Info * ghlInfo, const char* boneName, const vec3_t angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t * model_list, const int blend_time, const int acurrent_time, const vec3_t offset)
		{
			//rww - RAGDOLL_BEGIN
			if (ghlInfo && ghlInfo->mFlags & GHOUL2_RAG_STARTED)
			{
				return qfalse;
			}
			//rww - RAGDOLL_END

			qboolean ret = qfalse;
			G2ERROR(boneName, "NULL boneName");
			if (boneName && ghlInfo && G2_SetupModelPointers(ghlInfo))
			{
				const int currentTime = G2API_GetTime(acurrent_time);
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				ret = G2_Set_Bone_Angles(ghlInfo, ghlInfo->mBlist, boneName, angles, flags, up, left, forward, blend_time, currentTime, offset);
			}
			G2WARNING(ret, "G2API_SetBoneAngles Failed");
			return ret;
		}

		qboolean G2API_SetBoneAngles(CGhoul2Info * ghlInfo, const char* boneName, const vec3_t angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t * model_list, const int blend_time, const int acurrent_time)
		{
			return G2API_SetBoneAnglesOffset(ghlInfo, boneName, angles, flags, up, left, forward, nullptr, blend_time, acurrent_time, nullptr);
		}

		qboolean G2API_SetBoneAnglesMatrixIndex(CGhoul2Info * ghlInfo, const int index, const mdxaBone_t & matrix, const int flags, qhandle_t * model_list, const int blend_time, const int acurrent_time)
		{
			qboolean ret = qfalse;
			if (G2_SetupModelPointers(ghlInfo))
			{
				const int currentTime = G2API_GetTime(acurrent_time);
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
				if (index >= 0 && index < static_cast<int>(ghlInfo->mBlist.size()))
				{
					ret = G2_Set_Bone_Angles_Matrix_Index(ghlInfo->mBlist, index, matrix, flags, blend_time, currentTime);
				}
			}
			G2WARNING(ret, "G2API_SetBoneAnglesMatrixIndex Failed");
			return ret;
		}

		qboolean G2API_SetBoneAnglesMatrix(CGhoul2Info * ghlInfo, const char* boneName, const mdxaBone_t & matrix, const int flags, qhandle_t * model_list, const int blend_time, const int acurrent_time)
		{
			qboolean ret = qfalse;
			G2ERROR(boneName, "NULL boneName");
			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
				const int currentTime = G2API_GetTime(acurrent_time);
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				ret = G2_Set_Bone_Angles_Matrix(ghlInfo, ghlInfo->mBlist, boneName, matrix, flags, blend_time, currentTime);
			}
			G2WARNING(ret, "G2API_SetBoneAnglesMatrix Failed");
			return ret;
		}
#else
			qboolean setPtrs = qfalse;
			qboolean res = qfalse;

			//rww - RAGDOLL_BEGIN
			if (ghlInfo)
			{
				res = G2_SetupModelPointers(ghlInfo);
				setPtrs = qtrue;

				if (res)
				{
					if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
					{
						return qfalse;
					}
				}
			}
			//rww - RAGDOLL_END

			if (!setPtrs)
			{
				res = G2_SetupModelPointers(ghlInfo);
			}

			if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Set_Bone_Angles_Index(ghlInfo->mBlist, index, angles, flags, yaw, pitch, roll, model_list, ghlInfo->mModelindex, blend_time, acurrent_time);
			}
			return qfalse;
	}

		qboolean G2API_SetBoneAngles(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName, const vec3_t angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t * model_list, const int blend_time, const int currentTime)
		{
			if (ghoul2.size() > modelIndex)
			{
				CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
				qboolean setPtrs = qfalse;
				qboolean res = qfalse;

				//rww - RAGDOLL_BEGIN
				if (ghlInfo)
				{
					res = G2_SetupModelPointers(ghlInfo);
					setPtrs = qtrue;

					if (res)
					{
						if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
						{
							return qfalse;
						}
					}
				}
				//rww - RAGDOLL_END

				if (!setPtrs)
				{
					res = G2_SetupModelPointers(ghoul2);
				}

				if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
				{
					// ensure we flush the cache
					ghlInfo->mSkelFrameNum = 0;
					return G2_Set_Bone_Angles(ghlInfo, ghlInfo->mBlist, boneName, angles, flags, up, left, forward, model_list, ghlInfo->mModelindex, blend_time, currentTime);
				}
			}
			return qfalse;
		}

		qboolean G2API_SetBoneAnglesMatrixIndex(CGhoul2Info * ghlInfo, const int index, const mdxaBone_t & matrix, const int flags, qhandle_t * model_list, const int blend_time, const int currentTime)
		{
			if (G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Set_Bone_Angles_Matrix_Index(ghlInfo->mBlist, index, matrix, flags, model_list, ghlInfo->mModelindex, blend_time, currentTime);
			}
			return qfalse;
		}

		qboolean G2API_SetBoneAnglesMatrix(CGhoul2Info * ghlInfo, const char* boneName, const mdxaBone_t & matrix, const int flags, const qhandle_t * model_list, const int blend_time, const int currentTime)
		{
			if (G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Set_Bone_Angles_Matrix(ghlInfo->mFileName, ghlInfo->mBlist, boneName, matrix, flags, model_list, ghlInfo->mModelindex, blend_time, currentTime);
			}
			return qfalse;
		}
#endif

		qboolean G2API_StopBoneAnglesIndex(CGhoul2Info * ghlInfo, const int index)
		{
#if defined(SP_GAME) && !defined(REND2)
			qboolean ret = qfalse;
#endif
			if (G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
#ifdef SP_GAME
				G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
				if (index >= 0 && index < static_cast<int>(ghlInfo->mBlist.size()))
				{
#ifdef REND2
					return G2_Stop_Bone_Angles_Index(ghlInfo->mBlist, index);
				}
			}
			return qfalse;
#else
					ret = G2_Stop_Bone_Angles_Index(ghlInfo->mBlist, index);
		}
	}
			G2WARNING(ret, "G2API_StopBoneAnglesIndex Failed");
			return ret;
#endif
#else
				return G2_Stop_Bone_Angles_Index(ghlInfo->mBlist, index);
	}
			return qfalse;
#endif
	}

		qboolean G2API_StopBoneAngles(CGhoul2Info * ghlInfo, const char* boneName)
		{
#if defined(SP_GAME) && !defined(REND2)
			qboolean ret = qfalse;
			G2ERROR(boneName, "NULL boneName");
			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				ret = G2_Stop_Bone_Angles(ghlInfo, ghlInfo->mBlist, boneName);
			}
			G2WARNING(ret, "G2API_StopBoneAngles Failed");
			return ret;
		}

		//rww - RAGDOLL_BEGIN
		class CRagDollParams;
		void G2_SetRagDoll(CGhoul2Info_v & ghoul2V, CRagDollParams * parms);
#else
#ifdef SP_GAME
			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Stop_Bone_Angles(
					ghlInfo, ghlInfo->mBlist, boneName);
			}
			return qfalse;
		}

		static void G2API_AbsurdSmoothing(CGhoul2Info_v & ghoul2, qboolean status)
		{
#else
			if (G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Stop_Bone_Angles(ghlInfo->mFileName, ghlInfo->mBlist, boneName);
			}
			return qfalse;
		}

#ifndef DEDICATED
		// the bolts of this model as the renderer draws them in this frame, or as always (GHOUL2_BOLTS_AS_DRAWN; 2026-12-22)
		void G2API_BoltsAsDrawn(CGhoul2Info_v & ghoul2, const int modelIndex, const qboolean on)
		{
			if (modelIndex < 0 || modelIndex >= ghoul2.size())
			{
				return;
			}
			if (on)
			{
				ghoul2[modelIndex].mFlags |= GHOUL2_BOLTS_AS_DRAWN;
			}
			else
			{
				ghoul2[modelIndex].mFlags &= ~GHOUL2_BOLTS_AS_DRAWN;
			}
		}
#endif

#ifndef REND2
		void G2API_AbsurdSmoothing(CGhoul2Info_v & ghoul2, const qboolean status)
		{
#else
		void G2API_AbsurdSmoothing(CGhoul2Info_v & ghoul2, qboolean status)
		{
#endif
#endif
			assert(ghoul2.size());
			CGhoul2Info* ghlInfo = &ghoul2[0];

#ifndef SP_GAME
			if (status)
			{ //turn it on
				//turn it on
				ghlInfo->mFlags |= GHOUL2_CRAZY_SMOOTH;
			}
			else
			{ //off
				//off
				ghlInfo->mFlags &= ~GHOUL2_CRAZY_SMOOTH;
			}
#endif
		}

		//rww - RAGDOLL_BEGIN
		class CRagDollParams;
		void G2_SetRagDoll(CGhoul2Info_v & ghoul2_v, CRagDollParams * parms);
#endif
		void G2API_SetRagDoll(CGhoul2Info_v & ghoul2, CRagDollParams * parms)
		{
			G2_SetRagDoll(ghoul2, parms);
		}

#if defined(SP_GAME) && !defined(REND2)
		//rww - RAGDOLL_END

		qboolean G2API_RemoveBone(CGhoul2Info * ghlInfo, const char* boneName)
		{
			qboolean ret = qfalse;
			G2ERROR(boneName, "NULL boneName");
			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				ret = G2_Remove_Bone(ghlInfo, ghlInfo->mBlist, boneName);
				G2ANIM(ghlInfo, "G2API_RemoveBone");
			}
			G2WARNING(ret, "G2API_RemoveBone Failed");
			return ret;
		}

		//rww - RAGDOLL_BEGIN
#ifdef _DEBUG
		extern int ragTraceTime;
		extern int ragSSCount;
		extern int ragTraceCount;
#endif

		void G2API_AnimateG2Models(CGhoul2Info_v & ghoul2, const int acurrent_time, CRagDollUpdateParams * params)
		{
			const int currentTime = G2API_GetTime(acurrent_time);

#ifdef _DEBUG
			ragTraceTime = 0;
			ragSSCount = 0;
			ragTraceCount = 0;
#endif

			// Walk the list and find all models that are active
			for (int model = 0; model < ghoul2.size(); model++)
			{
				if (ghoul2[model].mModel)
				{
					G2_Animate_Bone_List(ghoul2, currentTime, model, params);
				}
			}
		}
#else
		void G2_ResetRagDoll(CGhoul2Info_v & ghoul2_v);

#ifdef SP_GAME
		//rww - RAGDOLL_END

		qboolean G2API_RemoveBone(CGhoul2Info * ghlInfo, const char* boneName)
		{
			G2ERROR(boneName, "G2API_RemoveBone: NULL boneName");

			if (boneName && G2_SetupModelPointers(ghlInfo))
			{
#else
		void G2API_ResetRagDoll(CGhoul2Info_v & ghoul2)
		{
			G2_ResetRagDoll(ghoul2);
		}

		//rww - RAGDOLL_END

		qboolean G2API_RemoveBone(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName)
		{
			CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

			if (G2_SetupModelPointers(ghlInfo))
			{
#endif
				// ensure we flush the cache
				ghlInfo->mSkelFrameNum = 0;
				return G2_Remove_Bone(ghlInfo, ghlInfo->mBlist, boneName);
			}
			return qfalse;
		}

		// This is G2API_AnimateG2Models
		void G2API_AnimateG2ModelsRag(CGhoul2Info_v & ghoul2, const int acurrent_time, CRagDollUpdateParams * params)
		{
#ifdef DEDICATED
			const int currentTime = G2API_GetTime(acurrent_time);

			// Walk the list and find all models that are active
			for (int model = 0; model < ghoul2.size(); model++)
			{
				if (ghoul2[model].mModel)
				{
					G2_Animate_Bone_List(ghoul2, currentTime, model, params);
				}
			}
		}
#else
#ifdef REND2
			int model = 0;
			int currentTime = G2API_GetTime(acurrent_time);

			// Walk the list and find all models that are active
			for (model = 0; model < ghoul2.size(); model++)
			{
#endif
#if !defined(SP_GAME) && defined(REND2)
				if (ghoul2[model].mModel)
				{
					G2_Animate_Bone_List(ghoul2, currentTime, model, params);
				}
			}
			}
#elif !defined(SP_GAME)
				const int currentTime = G2API_GetTime(acurrent_time);

				// Walk the list and find all models that are active
				for (int model = 0; model < ghoul2.size(); model++)
				{
#endif
#if defined(SP_GAME) || !defined(REND2)
					if (ghoul2[model].mModel)
					{
						G2_Animate_Bone_List(ghoul2, currentTime, model, params);
					}
				}
		}
#endif
#endif
#endif
			//rww - RAGDOLL_END

			int G2_Find_Bone_Rag(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const char* boneName);
#define RAG_PCJ						(0x00001)
#define RAG_EFFECTOR				(0x00100)

			static boneInfo_t* G2_GetRagBoneConveniently(CGhoul2Info_v & ghoul2, const char* boneName)
			{
				assert(ghoul2.size());
				CGhoul2Info* ghlInfo = &ghoul2[0];

				if (!(ghlInfo->mFlags & GHOUL2_RAG_STARTED))
				{ //can't do this if not in ragdoll
					//can't do this if not in ragdoll
					return nullptr;
				}

#ifdef REND2
				int boneIndex = G2_Find_Bone_Rag(ghlInfo, ghlInfo->mBlist, boneName);
#else
				const int boneIndex = G2_Find_Bone_Rag(ghlInfo, ghlInfo->mBlist, boneName);
#endif

				if (boneIndex < 0)
				{ //bad bone specification
					//bad bone specification
					return nullptr;
				}

				boneInfo_t* bone = &ghlInfo->mBlist[boneIndex];

				if (!(bone->flags & BONE_ANGLES_RAGDOLL))
				{ //only want to return rag bones
					//only want to return rag bones
					return nullptr;
				}

				return bone;
			}

			qboolean G2API_RagPCJConstraint(CGhoul2Info_v & ghoul2, const char* boneName, vec3_t min, vec3_t max)
			{
				boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

				if (!bone)
				{
					return qfalse;
				}

				if (!(bone->RagFlags & RAG_PCJ))
				{ //this function is only for PCJ bones
					//this function is only for PCJ bones
					return qfalse;
				}

				VectorCopy(min, bone->minAngles);
				VectorCopy(max, bone->maxAngles);

				return qtrue;
			}

			qboolean G2API_RagPCJGradientSpeed(CGhoul2Info_v & ghoul2, const char* boneName, const float speed)
			{
				boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

				if (!bone)
				{
					return qfalse;
				}

				if (!(bone->RagFlags & RAG_PCJ))
				{ //this function is only for PCJ bones
					//this function is only for PCJ bones
					return qfalse;
				}

				bone->overGradSpeed = speed;

				return qtrue;
			}

			qboolean G2API_RagEffectorGoal(CGhoul2Info_v & ghoul2, const char* boneName, vec3_t pos)
			{
				boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

				if (!bone)
				{
					return qfalse;
				}

				if (!(bone->RagFlags & RAG_EFFECTOR))
				{ //this function is only for effectors
					//this function is only for effectors
					return qfalse;
				}

				if (!pos)
				{ //go back to none in case we have one then
					//go back to none in case we have one then
					bone->hasOverGoal = false;
				}
				else
				{
					VectorCopy(pos, bone->overGoalSpot);
					bone->hasOverGoal = true;
				}
				return qtrue;
			}

			qboolean G2API_GetRagBonePos(CGhoul2Info_v & ghoul2, const char* boneName, vec3_t pos, vec3_t entAngles, vec3_t ent_pos, vec3_t entScale)
			{ //do something?
				//do something?
				return qfalse;
			}

			qboolean G2API_RagEffectorKick(CGhoul2Info_v & ghoul2, const char* boneName, vec3_t velocity)
			{
				boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

				if (!bone)
				{
					return qfalse;
				}

				if (!(bone->RagFlags & RAG_EFFECTOR))
				{ //this function is only for effectors
					//this function is only for effectors
					return qfalse;
				}

				bone->epVelocity[2] = 0;
				VectorAdd(bone->epVelocity, velocity, bone->epVelocity);
				bone->physicsSettled = false;

				return qtrue;
			}

			qboolean G2API_RagForceSolve(CGhoul2Info_v & ghoul2, const qboolean force)
			{
				assert(ghoul2.size());
				CGhoul2Info* ghlInfo = &ghoul2[0];

				if (!(ghlInfo->mFlags & GHOUL2_RAG_STARTED))
				{ //can't do this if not in ragdoll
					//can't do this if not in ragdoll
					return qfalse;
				}

				if (force)
				{
					ghlInfo->mFlags |= GHOUL2_RAG_FORCESOLVE;
				}
				else
				{
					ghlInfo->mFlags &= ~GHOUL2_RAG_FORCESOLVE;
				}

				return qtrue;
			}

			qboolean G2_SetBoneIKState(CGhoul2Info_v & ghoul2, const int time, const char* boneName, const int ikState, sharedSetBoneIKStateParams_t * params);

#if defined(SP_GAME) && defined(REND2)
			qboolean G2API_SetBoneIKState(CGhoul2Info_v & ghoul2, int time, const char* boneName, int ikState, sharedSetBoneIKStateParams_t * params)
			{
#else
			qboolean G2API_SetBoneIKState(CGhoul2Info_v & ghoul2, const int time, const char* boneName, const int ikState, sharedSetBoneIKStateParams_t * params)
			{
#ifndef SP_GAME
#ifndef DEDICATED
				if (ikState == IKS_FOOT_IK)
				{
					// (MD team) foot IK numbers from the MP cgame (cg_players.c CG_FootIK; q_shared.h IKS_FOOT_IK): the matrix of SP's
					// G2API_SetBoneAnglesMatrix(..., BONE_FOOT_IK) call, row by row in pcjMins, pcjMaxs, origin, angles
					if (!boneName || !params || !ghoul2.size() || !ghoul2[0].mFileName[0])
					{
						return qfalse;
					}
					const float* from[4] = { params->pcjMins, params->pcjMaxs, params->origin, params->angles };
					mdxaBone_t matrix;
					for (int k = 0; k < 12; k++)
					{
						matrix.matrix[k / 4][k % 4] = from[k / 3][k % 3];
					}
					return G2API_SetBoneAnglesMatrix(&ghoul2[0], boneName, matrix, BONE_FOOT_IK, nullptr, 0, time);
				}
#endif
				if (ikState == IKS_BONE_MATRIX)
				{
					// (DH 2026-12-12) a bone's turn from the MP game or cgame (q_shared.h IKS_BONE_MATRIX: a ragdoll of the physics),
					// in the model's own axes; no flags: the bone's angles are stopped
					if (!boneName || !params || !ghoul2.size() || !ghoul2[0].mFileName[0])
					{
						return qfalse;
					}
					if (!params->pcjOverrides)
					{
						return G2API_StopBoneAngles(&ghoul2[0], boneName);
					}
					const float* from[4] = { params->pcjMins, params->pcjMaxs, params->origin, params->angles };
					mdxaBone_t matrix;
					for (int k = 0; k < 12; k++)
					{
						matrix.matrix[k / 4][k % 4] = from[k / 3][k % 3];
					}
					return G2API_SetBoneAnglesMatrix(&ghoul2[0], boneName, matrix, params->pcjOverrides, nullptr, params->blendTime, time);
				}
#endif
#endif
				return G2_SetBoneIKState(ghoul2, time, boneName, ikState, params);
			}

			qboolean G2_IKMove(CGhoul2Info_v & ghoul2, int time, sharedIKMoveParams_t * params);

#if !defined(SP_GAME) || !defined(REND2)
			qboolean G2API_IKMove(CGhoul2Info_v & ghoul2, const int time, sharedIKMoveParams_t * params)
			{
#else
			qboolean G2API_IKMove(CGhoul2Info_v & ghoul2, int time, sharedIKMoveParams_t * params)
			{
#endif
				return G2_IKMove(ghoul2, time, params);
			}

			qboolean G2API_RemoveBolt(CGhoul2Info * ghlInfo, const int index)
			{
#if defined(SP_GAME) && !defined(REND2)
				qboolean ret = qfalse;
#endif
				if (G2_SetupModelPointers(ghlInfo))
				{
#if defined(SP_GAME) && !defined(REND2)
					ret = G2_Remove_Bolt(ghlInfo->mBltlist, index);
				}
				G2WARNING(ret, "G2API_RemoveBolt Failed");
				return ret;
#else
					return G2_Remove_Bolt(ghlInfo->mBltlist, index);
			}
				return qfalse;
#endif
			}

#ifdef SP_GAME
			int G2API_AddBolt(CGhoul2Info * ghlInfo, const char* boneName)
			{
#ifndef REND2
				int ret = -1;
				G2ERROR(boneName, "NULL boneName");
#endif
				if (boneName && G2_SetupModelPointers(ghlInfo))
				{
#ifndef REND2
					ret = G2_Add_Bolt(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, boneName);
					G2NOTE(ret >= 0, va("G2API_AddBolt Failed (%s:%s)", boneName, ghlInfo->mFileName));
				}
				return ret;
			}
#else
					return G2_Add_Bolt(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, boneName);
			}
				return -1;
		}
#endif
#else
			int G2API_AddBolt(CGhoul2Info_v & ghoul2, const int modelIndex, const char* boneName)
			{
#ifdef DEDICATED
				assert(ghoul2.size() > modelIndex);
#endif
				if (ghoul2.size() > modelIndex)
				{
					CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
					if (G2_SetupModelPointers(ghlInfo))
					{
						return G2_Add_Bolt(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, boneName);
					}
				}
				return -1;
			}
#endif

			int G2API_AddBoltSurfNum(CGhoul2Info * ghlInfo, const int surf_index)
			{
#if defined(SP_GAME) && !defined(REND2)
				int ret = -1;
				if (G2_SetupModelPointers(ghlInfo))
				{
					ret = G2_Add_Bolt_Surf_Num(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, surf_index);
				}
				G2WARNING(ret >= 0, "G2API_AddBoltSurfNum Failed");
				return ret;
#else
				if (G2_SetupModelPointers(ghlInfo))
				{
					return G2_Add_Bolt_Surf_Num(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, surf_index);
				}
				return -1;
#endif
			}

#ifdef SP_GAME
			qboolean G2API_AttachG2Model(CGhoul2Info * ghlInfo, CGhoul2Info * ghlInfoTo, int toBoltIndex, int to_model)
			{
				qboolean ret = qfalse;
				if (G2_SetupModelPointers(ghlInfo) && G2_SetupModelPointers(ghlInfoTo))
				{
					G2ERROR(toBoltIndex >= 0 && toBoltIndex < (int)ghlInfoTo->mBltlist.size(), "Invalid Bolt Index");
					G2ERROR(ghlInfoTo->mBltlist.size() > 0, "Empty Bolt List");
					assert(toBoltIndex >= 0);
					if (toBoltIndex >= 0 && ghlInfoTo->mBltlist.size())
					{
#ifndef REND2
						// make sure we have a model to attach, a model to attach to, and a bolt on that model
						if (ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1 || ghlInfoTo->mBltlist[toBoltIndex].surfaceNumber != -1)
						{
#else
						if (((ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1) || (ghlInfoTo->mBltlist[toBoltIndex].surfaceNumber != -1)))
						{
#endif
							// encode the bolt address into the model bolt link
							to_model &= MODEL_AND;
							toBoltIndex &= BOLT_AND;
#ifndef REND2
							ghlInfo->mModelBoltLink = to_model << MODEL_SHIFT | toBoltIndex << BOLT_SHIFT;
#else
							ghlInfo->mModelBoltLink = (to_model << MODEL_SHIFT) | (toBoltIndex << BOLT_SHIFT);
#endif
							ret = qtrue;
						}
						}
					}
				G2WARNING(ret, "G2API_AttachG2Model Failed");
				return ret;
#ifndef REND2
				}
#else
			}
#endif
#else
			qboolean G2API_AttachG2Model(CGhoul2Info_v & ghlInfo, const int modelFrom, CGhoul2Info_v & ghlInfoTo, int toBoltIndex, int to_model)
			{
				assert(toBoltIndex >= 0);
				if (toBoltIndex < 0)
				{
					return qfalse;
				}
				if (G2_SetupModelPointers(ghlInfo) && G2_SetupModelPointers(ghlInfoTo))
				{
#ifndef REND2
					// make sure we have a model to attach, a model to attach to, and a bolt on that model
					if (ghlInfo.size() > modelFrom &&
						ghlInfoTo.size() > to_model &&
						(ghlInfoTo[to_model].mBltlist[toBoltIndex].boneNumber != -1 || ghlInfoTo[to_model].mBltlist[toBoltIndex].
							surfaceNumber != -1))
					{
#else
					// make sure we have a model to attach, a model to attach to, and a
					// bolt on that model
					if ((ghlInfo.size() > modelFrom) && (ghlInfoTo.size() > to_model) &&
						((ghlInfoTo[to_model].mBltlist[toBoltIndex].boneNumber != -1) ||
							(ghlInfoTo[to_model].mBltlist[toBoltIndex].surfaceNumber != -1)))
					{
#endif
						// encode the bolt address into the model bolt link
						to_model &= MODEL_AND;
						toBoltIndex &= BOLT_AND;
#ifndef REND2
						ghlInfo[modelFrom].mModelBoltLink = to_model << MODEL_SHIFT | toBoltIndex << BOLT_SHIFT;
#else
						ghlInfo[modelFrom].mModelBoltLink =
							(to_model << MODEL_SHIFT) | (toBoltIndex << BOLT_SHIFT);
#endif
						return qtrue;
					}
					}
				return qfalse;
				}

			void G2API_SetBoltInfo(CGhoul2Info_v & ghoul2, const int modelIndex, const int boltInfo)
			{
				if (ghoul2.size() > modelIndex)
				{
					ghoul2[modelIndex].mModelBoltLink = boltInfo;
				}
			}
#endif

			qboolean G2API_DetachG2Model(CGhoul2Info * ghlInfo)
			{
				if (G2_SetupModelPointers(ghlInfo))
				{
					ghlInfo->mModelBoltLink = -1;
					return qtrue;
				}
				return qfalse;
			}

#ifdef SP_GAME
			qboolean G2API_AttachEnt(int* boltInfo, CGhoul2Info * ghlInfoTo, int toBoltIndex, int entNum, int toModelNum)
			{
				qboolean ret = qfalse;

				G2ERROR(boltInfo, "NULL boltInfo");
				if (!boltInfo)
				{
					return qfalse;
				}

				if (!ghlInfoTo || !G2_SetupModelPointers(ghlInfoTo))
				{
					*boltInfo = 0;
					G2WARNING(ret, "G2API_AttachEnt Failed (no model or setup failed)");
					return qfalse;
				}

				const int bltCount = (int)ghlInfoTo->mBltlist.size();

				// validate bolt index bounds
				if (bltCount <= 0 || toBoltIndex < 0 || toBoltIndex >= bltCount)
				{
#ifdef _DEBUG
					Com_Printf("G2API_AttachEnt: invalid toBoltIndex %d for model %s (num bolts %d), entNum %d\n", toBoltIndex,
						(ghlInfoTo->mFileName && ghlInfoTo->mFileName[0]) ? ghlInfoTo->mFileName : "<unknown>", bltCount, entNum);
#endif
					* boltInfo = 0;
#ifdef _DEBUG
					G2WARNING(ret, "G2API_AttachEnt Failed (invalid bolt index)");
#endif
					return qfalse;
				}

				// safe to index now
				const boltInfo_t& bolt = ghlInfoTo->mBltlist[toBoltIndex];
				if (bolt.boneNumber != -1 || bolt.surfaceNumber != -1)
				{
					toModelNum &= MODEL_AND;
					toBoltIndex &= BOLT_AND;
					entNum &= ENTITY_AND;

					*boltInfo = (toBoltIndex << BOLT_SHIFT) |
						(toModelNum << MODEL_SHIFT) |
						(entNum << ENTITY_SHIFT);

					ret = qtrue;
				}
				else
				{
					*boltInfo = 0;
				}

				G2WARNING(ret, "G2API_AttachEnt Failed");
				return ret;
			}

			void G2API_DetachEnt(int* boltInfo)
			{
#ifdef REND2
				G2ERROR(boltInfo, "G2API_DetachEnt: NULL boltInfo");
#else
				G2ERROR(boltInfo, "NULL boltInfo");
#endif
				if (boltInfo)
				{
					*boltInfo = 0;
				}
			}

			bool G2_NeedsRecalc(CGhoul2Info * ghlInfo, int frameNum);

			qboolean G2API_GetBoltMatrix(CGhoul2Info_v & ghoul2, const int modelIndex, const int bolt_index, mdxaBone_t * matrix, const vec3_t angles, const vec3_t position, const int aframe_num, qhandle_t * model_list, const vec3_t scale)
			{
				G2ERROR(ghoul2.IsValid(), "Invalid ghlInfo");
				G2ERROR(matrix, "NULL matrix");
				G2ERROR(modelIndex >= 0 && modelIndex < ghoul2.size(), "Invalid ModelIndex");
				constexpr static mdxaBone_t		identity_matrix =
				{
			#else
			qboolean G2API_AttachEnt(int* boltInfo, CGhoul2Info_v & ghoul2, const int modelIndex, int toBoltIndex, int entNum, int toModelNum)
			{
				CGhoul2Info* ghlInfoTo = &ghoul2[modelIndex];

				if (boltInfo && G2_SetupModelPointers(ghlInfoTo))
				{
			#ifndef REND2
					// make sure we have a model to attach, a model to attach to, and a bolt on that model
					if (ghlInfoTo->mBltlist.size() && (ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1 || ghlInfoTo->mBltlist[
						toBoltIndex].surfaceNumber != -1))
					{
			#else
					// make sure we have a model to attach, a model to attach to, and a
					// bolt on that model
					if (ghlInfoTo->mBltlist.size() &&
						((ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1) ||
							(ghlInfoTo->mBltlist[toBoltIndex].surfaceNumber != -1)))
					{
			#endif
						// encode the bolt address into the model bolt link
						toModelNum &= MODEL_AND;
						toBoltIndex &= BOLT_AND;
						entNum &= ENTITY_AND;
			#ifndef REND2
						* boltInfo = toBoltIndex << BOLT_SHIFT | toModelNum << MODEL_SHIFT | entNum << ENTITY_SHIFT;
			#else
						* boltInfo = (toBoltIndex << BOLT_SHIFT) |
							(toModelNum << MODEL_SHIFT) |
							(entNum << ENTITY_SHIFT);
			#endif
						return qtrue;
					}
				}
				return qfalse;
			}

			qboolean gG2_GBMNoReconstruct;
			qboolean gG2_GBMUseSPMethod;

			#define G2ERROR(exp,m)		((void)0) //rwwFIXMEFIXME: This is because I'm lazy.
			#define G2WARNING(exp,m)     ((void)0)
			#define G2NOTE(exp,m)     ((void)0)
			#define G2ANIM(ghlInfo,m) ((void)0)
			bool G2_NeedsRecalc(CGhoul2Info * ghlInfo, const int frameNum);
			void G2_GetBoltMatrixLow(CGhoul2Info & ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t & retMatrix);
			void G2_GetBoneMatrixLow(const CGhoul2Info & ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t & retMatrix, mdxaBone_t * &retBasepose, mdxaBone_t * &retBaseposeInv);

			qboolean G2API_GetBoltMatrix(CGhoul2Info_v & ghoul2, const int modelIndex, const int bolt_index, mdxaBone_t * matrix, const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t * model_list, vec3_t scale)
			{
				vec3_t noScale = { 0.0f, 0.0f, 0.0f };
				if (!scale)
				{
					// no scale given (NULL): no scaling, instead of reading through a null pointer (2026-10-24)
					scale = noScale;
				}
				G2ERROR(matrix, "NULL matrix");
				G2ERROR(modelIndex >= 0 && modelIndex < ghoul2.size(), "Invalid modelIndex");
			#ifdef REND2
				const static mdxaBone_t identityMatrix = {
			#else
				constexpr static mdxaBone_t identityMatrix =
				{
			#endif
			#endif
					{
						{ 0.0f, -1.0f, 0.0f, 0.0f },
						{ 1.0f, 0.0f, 0.0f, 0.0f },
						{ 0.0f, 0.0f, 1.0f, 0.0f }
					}
				};
				G2_GenerateWorldMatrix(angles, position);
				if (G2_SetupModelPointers(ghoul2))
				{
					if (matrix && modelIndex >= 0 && modelIndex < ghoul2.size())
					{
			#ifdef SP_GAME
						const int frameNum = G2API_GetTime(aframe_num);
			#else
						int tframeNum = G2API_GetTime(frameNum);
			#endif
						CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
			#ifndef SP_GAME
						G2ERROR(bolt_index >= 0 && (bolt_index < ghlInfo->mBltlist.size()),
							va("Invalid Bolt Index (%d:%s)", bolt_index, ghlInfo->mFileName));
			#endif

			#if !defined(SP_GAME) && defined(REND2)
						if (bolt_index >= 0 && ghlInfo &&
							(bolt_index < (int)ghlInfo->mBltlist.size()))
						{
							mdxaBone_t bolt;
			#else
						if (bolt_index >= 0 && ghlInfo && bolt_index < static_cast<int>(ghlInfo->mBltlist.size()))
						{
							mdxaBone_t bolt;
			#endif

			#ifdef SP_GAME
							if (G2_NeedsRecalc(ghlInfo, frameNum))
							{
								G2_ConstructGhoulSkeleton(ghoul2, frameNum, true, scale);
			#else
							if (G2_NeedsRecalc(ghlInfo, tframeNum))
							{
								G2_ConstructGhoulSkeleton(ghoul2, tframeNum, true, scale);
			#endif
							}

							G2_GetBoltMatrixLow(*ghlInfo, bolt_index, scale, bolt);
							// scale the bolt position by the scale factor for this model since at this point its still in model space
							if (scale[0])
							{
								bolt.matrix[0][3] *= scale[0];
							}
							if (scale[1])
							{
								bolt.matrix[1][3] *= scale[1];
							}
							if (scale[2])
							{
								bolt.matrix[2][3] *= scale[2];
							}
			#if defined(SP_GAME) || !defined(REND2)
							VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[0]));
							VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[1]));
							VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[2]));
			#endif

			#ifndef REND2
							Multiply_3x4Matrix(matrix, &worldMatrix, &bolt);
			#elif !defined(SP_GAME)
							VectorNormalize((float*)&bolt.matrix[0]);
							VectorNormalize((float*)&bolt.matrix[1]);
							VectorNormalize((float*)&bolt.matrix[2]);
			#endif

			#ifdef REND2
							Mat3x4_Multiply(matrix, &worldMatrix, &bolt);
			#endif
			#if G2API_DEBUG
							for (int i = 0; i < 3; i++)
							{
								for (int j = 0; j < 4; j++)
								{
			#ifdef SP_GAME
									assert(!Q_isnan(matrix->matrix[i][j]));
			#else
									assert(!_isnan(matrix->matrix[i][j]));
			#endif
								}
							}
			#endif// _DEBUG
							G2ANIM(ghlInfo, "G2API_GetBoltMatrix");
			#ifdef REND2_RENDMD
							R_AAA_HiltBolt(*ghlInfo, bolt_index, *matrix);	// which way a flat blade faces
			#endif

			#ifdef SP_GAME
							return qtrue;
						}
					}
				}
				else
				{
			#ifdef REND2
				}
				{
			#endif
					static qboolean warned_getboltmatrix = qfalse;
					if (!warned_getboltmatrix)
					{
						G2WARNING(0, "G2API_GetBoltMatrix Failed on empty or bad model");
						warned_getboltmatrix = qtrue;
					}
				}
			#ifndef REND2
				Multiply_3x4Matrix(matrix, &worldMatrix, &identity_matrix);
			#else
				Mat3x4_Multiply(matrix, &worldMatrix, (mdxaBone_t*)&identity_matrix);
			#endif
			#else
			#ifdef REND2
							if (!gG2_GBMUseSPMethod)
							{
								// this is horribly stupid and I hate it. But lots of game
								// code is written to assume this 90 degree offset thing.
								mdxaBone_t rotMat, tempMatrix;
								vec3_t newangles = { 0, 270, 0 };
								Create_Matrix(newangles, &rotMat);

								// make the model space matrix we have for this bolt into a
								// world matrix
								Mat3x4_Multiply(&tempMatrix, &worldMatrix, &bolt);
								vec3_t origin;
								origin[0] = tempMatrix.matrix[0][3];
								origin[1] = tempMatrix.matrix[1][3];
								origin[2] = tempMatrix.matrix[2][3];
								tempMatrix.matrix[0][3] =
									tempMatrix.matrix[1][3] =
									tempMatrix.matrix[2][3] = 0;
								Mat3x4_Multiply(matrix, &tempMatrix, &rotMat);
								matrix->matrix[0][3] = origin[0];
								matrix->matrix[1][3] = origin[1];
								matrix->matrix[2][3] = origin[2];
			#else
							if (!gG2_GBMUseSPMethod)
							{
								//this is horribly stupid and I hate it. But lots of game code is written to assume this 90 degree offset thing.
								float ftemp = matrix->matrix[0][0];
								matrix->matrix[0][0] = -matrix->matrix[0][1];
								matrix->matrix[0][1] = ftemp;

								ftemp = matrix->matrix[1][0];
								matrix->matrix[1][0] = -matrix->matrix[1][1];
								matrix->matrix[1][1] = ftemp;

								ftemp = matrix->matrix[2][0];
								matrix->matrix[2][0] = -matrix->matrix[2][1];
								matrix->matrix[2][1] = ftemp;
			#endif
							}
							else
							{ // reset it
								//reset it
								gG2_GBMUseSPMethod = qfalse;
							}

							return qtrue;
						}
					}
				}
				else
				{
					G2WARNING(0, "G2API_GetBoltMatrix Failed on empty or bad model");
			#ifdef DEDICATED
				}
				Multiply_3x4Matrix(matrix, &worldMatrix, const_cast<mdxaBone_t*>(&identityMatrix));
			#elif defined(REND2)
				}
				Mat3x4_Multiply(matrix, &worldMatrix, (mdxaBone_t*)&identityMatrix);
			#else
				}
				Multiply_3x4Matrix(matrix, &worldMatrix, (mdxaBone_t*)&identityMatrix);
			#endif
			#endif
				return qfalse;
			}

			void G2API_ListSurfaces(CGhoul2Info * ghlInfo)
			{
				if (G2_SetupModelPointers(ghlInfo))
				{
					G2_List_Model_Surfaces(ghlInfo->mFileName);
				}
			}

			void G2API_ListBones(CGhoul2Info * ghlInfo, const int frame)
			{
				if (G2_SetupModelPointers(ghlInfo))
				{
					G2_List_Model_Bones(ghlInfo->mFileName);
				}
			}

			// decide if we have Ghoul2 models associated with this ghoul list or not
			#ifdef SP_GAME
			qboolean G2API_HaveWeGhoul2Models(const CGhoul2Info_v & ghoul2)
			{
			#ifdef REND2
				if (ghoul2.size())
				{
					for (int i = 0; i < ghoul2.size(); i++)
					{
						if (ghoul2[i].mModelindex != -1)
						{
							return qtrue;
						}
					}
				}
				return qfalse;
			}
			#else
				return static_cast<qboolean>(ghoul2.IsValid());
				}
#endif

			// run through the Ghoul2 models and set each of the mModel values to the correct one from the cgs.gameModel offset lsit
			void G2API_SetGhoul2ModelIndexes(CGhoul2Info_v & ghoul2, qhandle_t * model_list, const qhandle_t * skin_list)
			{
				G2ERROR(ghoul2.IsValid(), "Invalid ghlInfo");
				for (int i = 0; i < ghoul2.size(); i++)
				{
					if (ghoul2[i].mModelindex != -1)
					{
						ghoul2[i].mSkin = skin_list[ghoul2[i].mCustomSkin];
					}
				}
			}

#ifndef REND2
			char* G2API_GetAnimFileNameIndex(const qhandle_t modelIndex)
			{
				const model_t* mod_m = R_GetModelByHandle(modelIndex);
				G2ERROR(mod_m && mod_m->mdxm, "Bad Model");
				if (mod_m && mod_m->mdxm)
				{
					return mod_m->mdxm->animName;
				}
				return "";
			}
#else
			char* G2API_GetAnimFileNameIndex(const qhandle_t modelIndex)
			{
				model_t* mod_m = R_GetModelByHandle(modelIndex);

				G2ERROR(mod_m && mod_m->data.glm, "G2API_GetAnimFileNameIndex: Bad Model");
				if (mod_m && mod_m->data.glm && mod_m->data.glm->header)
				{
					return mod_m->data.glm->header->animName;
				}
				return "";
			}
#endif

			// as above, but gets the internal embedded name, not the name of the disk file.
			// This is needed for some unfortunate jiggery-hackery to do with frameskipping & the animevents.cfg file
			//
			char* G2API_GetAnimFileInternalNameIndex(const qhandle_t modelIndex)
			{
#ifndef REND2
				const model_t* mod_a = R_GetModelByHandle(modelIndex);
				G2ERROR(mod_a && mod_a->mdxa, "Bad Model");
				if (mod_a && mod_a->mdxa)
				{
					return mod_a->mdxa->name;
#else
				model_t* mod_a = R_GetModelByHandle(modelIndex);

				G2ERROR(mod_a && mod_a->data.gla, "G2API_GetAnimFileInternalNameIndex: Bad Model");
				if (mod_a && mod_a->data.gla)
				{
					return mod_a->data.gla->name;
#endif
				}
				return "";
				}
#else
			qboolean G2API_HaveWeGhoul2Models(CGhoul2Info_v & ghoul2)
			{
#ifndef DEDICATED
				if (ghoul2.size())
				{
#endif
					for (int i = 0; i < ghoul2.size(); i++)
					{
						if (ghoul2[i].mModelindex != -1)
						{
							return qtrue;
#ifndef DEDICATED
						}
#endif
					}
				}
				return qfalse;
			}

#ifdef DEDICATED
			// run through the Ghoul2 models and set each of the mModel values to the correct one from the cgs.gameModel offset lsit
			void G2API_SetGhoul2model_indexes(CGhoul2Info_v & ghoul2, qhandle_t * model_list, qhandle_t * skin_list)
			{}
#else
			void G2API_SetGhoul2model_indexes(CGhoul2Info_v & ghoul2, qhandle_t * model_list, qhandle_t * skin_list)
			{
#ifdef REND2
				return;
			}
#else
			}
#endif
#endif

			char* G2API_GetAnimFileNameIndex(const qhandle_t modelIndex)
			{
#ifdef REND2
				model_t* mod_m = R_GetModelByHandle(modelIndex);
				return mod_m->data.glm->header->animName;
			}
#else
				const model_t* mod_m = R_GetModelByHandle(modelIndex);
				return mod_m->mdxm->animName;
			}
#endif
#endif

			/************************************************************************************************
			 * G2API_GetAnimFileName
			 *    obtains the name of a model's .gla (animation) file
			 *
			 * Input
			 *    pointer to list of CGhoul2Info's, WraithID of specific model in that list
			 *
			 * Output
			 *    true if a good filename was obtained, false otherwise
			 *
			 ************************************************************************************************/
			qboolean G2API_GetAnimFileName(CGhoul2Info * ghlInfo, char** filename)
			{
#if defined(SP_GAME) && !defined(REND2)
				qboolean ret = qfalse;
				if (G2_SetupModelPointers(ghlInfo))
				{
					ret = G2_GetAnimFileName(ghlInfo->mFileName, filename);
				}
				G2WARNING(ret, "G2API_GetAnimFileName Failed");
				return ret;
#else
				if (G2_SetupModelPointers(ghlInfo))
				{
					return G2_GetAnimFileName(ghlInfo->mFileName, filename);
				}
				return qfalse;
#endif
			}

			/*
			=======================
			SV_QsortEntityNumbers
			=======================
			*/
			static int QDECL QsortDistance(const void* a, const void* b) {
#ifdef SP_GAME
				const float& ea = ((CCollisionRecord*)a)->mDistance;
				const float& eb = ((CCollisionRecord*)b)->mDistance;

#ifdef REND2
				return (ea < eb) ? -1 : 1;
			}

			void G2API_CollisionDetect(CCollisionRecord * coll_rec_map, CGhoul2Info_v & ghoul2, const vec3_t angles, const vec3_t position, int aframe_number, int entNum, vec3_t ray_start, vec3_t ray_end, vec3_t scale, CMiniHeap * G2VertSpace, EG2_Collision eG2TraceType, int useLod, float f_radius)
			{
				// not exactly correct, but doesn't matter
				G2ERROR(ghoul2.IsValid(), "G2API_CollisionDetect: Invalid ghlInfo");
				G2ERROR(coll_rec_map, "G2API_CollisionDetect: NULL Collision Rec");

				if (G2_SetupModelPointers(ghoul2) && coll_rec_map)
				{
					aframe_number = G2API_GetTime(aframe_number);
#else
				if (ea < eb) {
					return -1;
				}
				return 1;
				}

			void G2API_CollisionDetect(CCollisionRecord * coll_rec_map, CGhoul2Info_v & ghoul2, const vec3_t angles, const vec3_t position, const int aframe_number, int entNum, vec3_t ray_start, vec3_t ray_end, vec3_t scale, CMiniHeap * G2VertSpace, EG2_Collision eG2TraceType, int useLod, float f_radius)
			{
				G2ERROR(ghoul2.IsValid(), "Invalid ghlInfo");
				G2ERROR(coll_rec_map, "NULL Collision Rec");
				if (G2_SetupModelPointers(ghoul2) && coll_rec_map)
				{
					const int frame_number = G2API_GetTime(aframe_number);
#endif
#else
				const float& ea = ((CollisionRecord_t*)a)->mDistance;
				const float& eb = ((CollisionRecord_t*)b)->mDistance;

				if (ea < eb)
				{
					return -1;
				}
				return 1;
				}

			static bool G2_NeedRetransform(CGhoul2Info * g2, const int frameNum)
			{
#ifndef REND2
				//see if we need to do another transform
				size_t i = 0;
				bool needTrans = false;
				while (i < g2->mBlist.size())
				{
					float time = 0.0f;
					boneInfo_t& bone = g2->mBlist[i];
#else
				// see if we need to do another transform
				bool needTrans = false;
				for (auto& bone : g2->mBlist)
				{
					float time = 0.0f;
#endif

					if (bone.pauseTime)
					{
						time = (bone.pauseTime - bone.startTime) / 50.0f;
					}
					else
					{
						time = (frameNum - bone.startTime) / 50.0f;
					}

#ifndef REND2
					const int newFrame = bone.startFrame + time * bone.animSpeed;

					if (newFrame < bone.endFrame ||
						bone.flags & BONE_ANIM_OVERRIDE_LOOP ||
						bone.flags & BONE_NEED_TRANSFORM)
					{
#else
					const int newFrame = bone.startFrame + (time * bone.animSpeed);
					if (newFrame < bone.endFrame ||
						(bone.flags & BONE_ANIM_OVERRIDE_LOOP) ||
						(bone.flags & BONE_NEED_TRANSFORM))
					{
#endif
						//ok, we're gonna have to do it. bone is apparently animating.
						bone.flags &= ~BONE_NEED_TRANSFORM;
						needTrans = true;
					}
#ifndef REND2
					i++;
#endif
					}

				return needTrans;
				}

			void G2API_CollisionDetectCache(CollisionRecord_t * collRecMap, CGhoul2Info_v & ghoul2, const vec3_t angles, const vec3_t position, int frameNumber, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, IHeapAllocator * G2VertSpace, int traceFlags, int useLod, float fRadius)
			{
				//this will store off the transformed verts for the next trace - this is slower, but for models that do not animate
				//frequently it is much much faster. -rww
				if (G2_SetupModelPointers(ghoul2))
				{
					vec3_t transRayStart, transRayEnd;

#ifdef REND2
					int tframeNum = G2API_GetTime(frameNumber);
#else
					const int tframeNum = G2API_GetTime(frameNumber);
#endif
					// make sure we have transformed the whole skeletons for each model
					if (G2_NeedRetransform(&ghoul2[0], tframeNum) || !ghoul2[0].mTransformedVertsArray)
					{
						//optimization, only create new transform space if we need to, otherwise
						//store it off!
						int i = 0;
						while (i < ghoul2.size())
						{
							CGhoul2Info& g2 = ghoul2[i];

							/*
							if ((g2.mFlags & GHOUL2_ZONETRANSALLOC) && g2.mTransformedVertsArray)
							{ //clear it out, yo.
								Z_Free(g2.mTransformedVertsArray);
								g2.mTransformedVertsArray = 0;
							}
							*/
							if (!g2.mTransformedVertsArray || !(g2.mFlags & GHOUL2_ZONETRANSALLOC))
							{
#ifdef REND2
								// reworked so we only alloc once!  if we have a pointer,
								// but not a ghoul2_zonetransalloc flag, then that means it
								// is a miniheap pointer. Just stomp over it.
								int iSize =
									g2.currentModel->data.glm->header->numSurfaces * sizeof(size_t); // (2026-12-22: 4 was half of it, 64 bit)
#else
								//reworked so we only alloc once!
								//if we have a pointer, but not a ghoul2_zonetransalloc flag, then that means
								//it is a miniheap pointer. Just stomp over it.
								const int iSize = g2.currentModel->mdxm->numSurfaces * sizeof(size_t); // (2026-12-22: 4 was half of it, 64 bit)
#endif
								g2.mTransformedVertsArray = static_cast<size_t*>(Z_Malloc(iSize, TAG_GHOUL2, qtrue));
							}

							g2.mFlags |= GHOUL2_ZONETRANSALLOC;

							i++;
						}
						G2_ConstructGhoulSkeleton(ghoul2, frameNumber, true, scale);
						G2VertSpace->ResetHeap();

						// now having done that, time to build the model
#ifdef _G2_GORE
						G2_TransformModel(ghoul2, frameNumber, scale, G2VertSpace, useLod, false);
#else
						G2_TransformModel(ghoul2, frameNumber, scale, G2VertSpace, useLod);
#endif

						//don't need to do this anymore now that I am using a flag for zone alloc.
					}

					// pre generate the world matrix - used to transform the incoming ray
					G2_GenerateWorldMatrix(angles, position);

					// model is built. Lets check to see if any triangles are actually hit.
					// first up, translate the ray to model space
					TransformAndTranslatePoint(rayStart, transRayStart, &worldMatrixInv);
					TransformAndTranslatePoint(rayEnd, transRayEnd, &worldMatrixInv);

#ifdef REND2
					// now walk each model and check the ray against each poly - sigh, this
					// is SO expensive. I wish there was a better way to do this.
					G2_TraceModels(
						ghoul2,
						transRayStart,
						transRayEnd,
						collRecMap,
						entNum,
						traceFlags,
						useLod,
						fRadius
#ifdef _G2_GORE
						,
						0,
						0,
						0,
						0,
						0,
						qfalse
#endif
					);

					int i = 0;
					for (i = 0;
						i < MAX_G2_COLLISIONS && collRecMap[i].mEntityNum != -1;
						i++)
					{
					}
#else
					// now walk each model and check the ray against each poly - sigh, this is SO expensive. I wish there was a better way to do this.
#ifdef _G2_GORE
					G2_TraceModels(ghoul2, transRayStart, transRayEnd, collRecMap, entNum, traceFlags, useLod, fRadius, 0, 0, 0, 0,
						nullptr, qfalse);
#else
					G2_TraceModels(ghoul2, transRayStart, transRayEnd, collRecMap, entNum, traceFlags, useLod, fRadius);
#endif
					int i = 0;
					// ReSharper disable once CppPossiblyErroneousEmptyStatements
					for (i = 0; i < MAX_G2_COLLISIONS && collRecMap[i].mEntityNum != -1; i++);
#endif

					// now sort the resulting array of collision records so they are distance ordered
					qsort(collRecMap, i,
						sizeof(CollisionRecord_t), QsortDistance);
				}
			}

			void G2API_CollisionDetect(CollisionRecord_t * coll_rec_map, CGhoul2Info_v & ghoul2, const vec3_t angles, const vec3_t position, int frame_number, int entNum, vec3_t ray_start, vec3_t ray_end, vec3_t scale, IHeapAllocator * G2VertSpace, int traceFlags, int useLod, float f_radius)
			{
				// (a person's own model is not set up when its file isn't on this computer, but the weapon's in the same list is)
				if (G2_SetupModelPointers(ghoul2) && ghoul2[0].mValid)
				{
#endif

					vec3_t	trans_ray_start, trans_ray_end;

#if !defined(SP_GAME) || !defined(REND2)
					// make sure we have transformed the whole skeletons for each model
					G2_ConstructGhoulSkeleton(ghoul2, frame_number, true, scale);
#else
					G2_ConstructGhoulSkeleton(ghoul2, aframe_number, true, scale);
#endif

					// pre generate the world matrix - used to transform the incoming ray
					G2_GenerateWorldMatrix(angles, position);

#ifdef SP_GAME
					ri.GetG2VertSpaceServer()->ResetHeap();
#else
					G2VertSpace->ResetHeap();
#endif

					// now having done that, time to build the model
#ifdef _G2_GORE
#if defined(SP_GAME) && defined(REND2)
					G2_TransformModel(ghoul2, aframe_number, scale, ri.GetG2VertSpaceServer(), useLod, false);
#elif defined(SP_GAME)
					G2_TransformModel(ghoul2, frame_number, scale, ri.GetG2VertSpaceServer(), useLod, false);
#else
					G2_TransformModel(ghoul2, frame_number, scale, G2VertSpace, useLod, false);
#endif
#else
#if defined(SP_GAME) && defined(REND2)
					G2_TransformModel(ghoul2, frameNumber, scale, ri.GetG2VertSpaceServer(), useLod);
#elif defined(SP_GAME)
					G2_TransformModel(ghoul2, frame_number, scale, ri.GetG2VertSpaceServer(), useLod);
#else
					G2_TransformModel(ghoul2, frame_number, scale, G2VertSpace, useLod);
#endif
#endif

					// model is built. Lets check to see if any triangles are actually hit.
					// first up, translate the ray to model space
					TransformAndTranslatePoint(ray_start, trans_ray_start, &worldMatrixInv);
					TransformAndTranslatePoint(ray_end, trans_ray_end, &worldMatrixInv);

#if !defined(SP_GAME) && defined(REND2)
					// now walk each model and check the ray against each poly - sigh, this
					// is SO expensive. I wish there was a better way to do this.
					G2_TraceModels(
						ghoul2,
						trans_ray_start,
						trans_ray_end,
						coll_rec_map,
						entNum,
						traceFlags,
						useLod,
						f_radius
#ifdef _G2_GORE
						,
						0,
						0,
						0,
						0,
						0,
						qfalse
#endif
					);

					int i = 0;
					for (i = 0;
						i < MAX_G2_COLLISIONS && coll_rec_map[i].mEntityNum != -1;
						i++)
					{
					}
#else
					// now walk each model and check the ray against each poly - sigh, this is SO expensive. I wish there was a better way to do this.
#ifdef _G2_GORE
#ifdef REND2
					G2_TraceModels(ghoul2, trans_ray_start, trans_ray_end, coll_rec_map, entNum, eG2TraceType, useLod, f_radius, 0, 0, 0, 0, 0, qfalse);
#elif defined(SP_GAME)
					G2_TraceModels(ghoul2, trans_ray_start, trans_ray_end, coll_rec_map, entNum, eG2TraceType, useLod, f_radius, 0, 0, 0, 0, nullptr, qfalse);
#else
					G2_TraceModels(ghoul2, trans_ray_start, trans_ray_end, coll_rec_map, entNum, traceFlags, useLod, f_radius, 0, 0, 0, 0,
						nullptr, qfalse);
#endif
#else
#ifdef SP_GAME
					G2_TraceModels(ghoul2, trans_ray_start, trans_ray_end, coll_rec_map, entNum, eG2TraceType, useLod, f_radius);
#else
					G2_TraceModels(ghoul2, trans_ray_start, trans_ray_end, coll_rec_map, entNum, traceFlags, useLod, f_radius);
#endif
#endif
#endif

#ifdef SP_GAME
					ri.GetG2VertSpaceServer()->ResetHeap();
					// now sort the resulting array of collision records so they are distance ordered
					qsort(coll_rec_map, MAX_G2_COLLISIONS,
						sizeof(CCollisionRecord), QsortDistance);
					G2ANIM(ghoul2, "G2API_CollisionDetect");
#elif !defined(REND2)
					int i = 0;
					// ReSharper disable once CppPossiblyErroneousEmptyStatements
					for (i = 0; i < MAX_G2_COLLISIONS && coll_rec_map[i].mEntityNum != -1; i++);
#endif

#ifndef SP_GAME
					// now sort the resulting array of collision records so they are distance ordered
					qsort(coll_rec_map, i,
						sizeof(CollisionRecord_t), QsortDistance);
#endif
				}
			}

			qboolean G2API_SetGhoul2ModelFlags(CGhoul2Info * ghlInfo, const int flags)
			{
				if (G2_SetupModelPointers(ghlInfo))
				{
					ghlInfo->mFlags &= GHOUL2_NEWORIGIN;
					ghlInfo->mFlags |= flags;
					return qtrue;
				}
				return qfalse;
			}

			int G2API_GetGhoul2ModelFlags(CGhoul2Info * ghlInfo)
			{
				if (G2_SetupModelPointers(ghlInfo))
				{
#ifdef REND2
					return (ghlInfo->mFlags & ~GHOUL2_NEWORIGIN);
#else
					return ghlInfo->mFlags & ~GHOUL2_NEWORIGIN;
#endif
				}
				return 0;
			}

			// given a boltmatrix, return in vec a normalised vector for the axis requested in flags
#ifdef SP_GAME
			void G2API_GiveMeVectorFromMatrix(mdxaBone_t & boltMatrix, const Eorientations flags, vec3_t & vec)
			{
				switch (flags)
				{
				case ORIGIN:
					vec[0] = boltMatrix.matrix[0][3];
					vec[1] = boltMatrix.matrix[1][3];
					vec[2] = boltMatrix.matrix[2][3];
					break;
				case POSITIVE_Y:
					vec[0] = boltMatrix.matrix[0][1];
					vec[1] = boltMatrix.matrix[1][1];
					vec[2] = boltMatrix.matrix[2][1];
					break;
				case POSITIVE_X:
					vec[0] = boltMatrix.matrix[0][0];
					vec[1] = boltMatrix.matrix[1][0];
					vec[2] = boltMatrix.matrix[2][0];
					break;
				case POSITIVE_Z:
					vec[0] = boltMatrix.matrix[0][2];
					vec[1] = boltMatrix.matrix[1][2];
					vec[2] = boltMatrix.matrix[2][2];
					break;
				case NEGATIVE_Y:
					vec[0] = -boltMatrix.matrix[0][1];
					vec[1] = -boltMatrix.matrix[1][1];
					vec[2] = -boltMatrix.matrix[2][1];
					break;
				case NEGATIVE_X:
					vec[0] = -boltMatrix.matrix[0][0];
					vec[1] = -boltMatrix.matrix[1][0];
					vec[2] = -boltMatrix.matrix[2][0];
					break;
				case NEGATIVE_Z:
					vec[0] = -boltMatrix.matrix[0][2];
					vec[1] = -boltMatrix.matrix[1][2];
					vec[2] = -boltMatrix.matrix[2][2];
					break;
#ifndef REND2
				default:;
				}
			}
#else
				}
			}
#endif

			// copy a model from one ghoul2 instance to another, and reset the root surface on the new model if need be
			// NOTE if modelIndex = -1 then copy all the models
			void G2API_CopyGhoul2Instance(const CGhoul2Info_v & ghoul2_from, CGhoul2Info_v & ghoul2_to, int modelIndex)
			{
#ifndef REND2
				//Ensiform: I'm commenting this out because modelIndex appears unused and legitimately set in gamecode
				//assert(modelIndex==-1); // copy individual bolted parts is not used in jk2 and I didn't want to deal with it
										// if ya want it, we will add it back correctly

				G2ERROR(ghoul2_from.IsValid(), "Invalid ghlInfo");
				if (ghoul2_from.IsValid())
				{
#else
				G2ERROR(ghoul2From.IsValid(), "G2API_CopyGhoul2Instance: Invalid ghlInfo");

				if (ghoul2_from.IsValid())
				{
#endif
#else
			void G2API_GiveMeVectorFromMatrix(mdxaBone_t * boltMatrix, Eorientations flags, vec3_t vec)
			{
				switch (flags)
				{
				case ORIGIN:
					vec[0] = boltMatrix->matrix[0][3];
					vec[1] = boltMatrix->matrix[1][3];
					vec[2] = boltMatrix->matrix[2][3];
					break;
				case POSITIVE_Y:
					vec[0] = boltMatrix->matrix[0][1];
					vec[1] = boltMatrix->matrix[1][1];
					vec[2] = boltMatrix->matrix[2][1];
					break;
				case POSITIVE_X:
					vec[0] = boltMatrix->matrix[0][0];
					vec[1] = boltMatrix->matrix[1][0];
					vec[2] = boltMatrix->matrix[2][0];
					break;
				case POSITIVE_Z:
					vec[0] = boltMatrix->matrix[0][2];
					vec[1] = boltMatrix->matrix[1][2];
					vec[2] = boltMatrix->matrix[2][2];
					break;
				case NEGATIVE_Y:
					vec[0] = -boltMatrix->matrix[0][1];
					vec[1] = -boltMatrix->matrix[1][1];
					vec[2] = -boltMatrix->matrix[2][1];
					break;
				case NEGATIVE_X:
					vec[0] = -boltMatrix->matrix[0][0];
					vec[1] = -boltMatrix->matrix[1][0];
					vec[2] = -boltMatrix->matrix[2][0];
					break;
				case NEGATIVE_Z:
					vec[0] = -boltMatrix->matrix[0][2];
					vec[1] = -boltMatrix->matrix[1][2];
					vec[2] = -boltMatrix->matrix[2][2];
					break;
				}
			}

			int G2API_CopyGhoul2Instance(const CGhoul2Info_v & ghoul2_from, CGhoul2Info_v & ghoul2_to, const int modelIndex)
			{
				assert(modelIndex == -1); // copy individual bolted parts is not used in jk2 and I didn't want to deal with it
				// if ya want it, we will add it back correctly

				if (ghoul2_from.IsValid())
				{
#ifdef _DEBUG
					if (ghoul2_to.IsValid())
					{
						assert(!"Copying to a valid g2 instance?!");

						if (ghoul2_to[0].mBoneCache)
						{
							assert(!"Instance has a bonecache too.. it's gonna get stomped");
						}
					}
#endif
#endif
					ghoul2_to.DeepCopy(ghoul2_from);
#ifdef _G2_GORE //check through gore stuff then, as well.
					int model = 0;

					//(since we are sharing this gore set with the copied instance we will have to increment
					//the reference count - if the goreset is "removed" while the refcount is > 0, the refcount
					//is decremented to avoid giving other instances an invalid pointer -rww)
					while (model < ghoul2_to.size())
					{
						if (ghoul2_to[model].mGoreSetTag)
						{
							CGoreSet* gore = FindGoreSet(ghoul2_to[model].mGoreSetTag);
							assert(gore);
#ifdef SP_GAME
							if (gore)
							{
								gore->mRefCount++;
							}
#else
							gore->mRefCount++;
#endif
						}

						model++;
					}
#endif
#if defined(SP_GAME) && !defined(REND2)
					G2ANIM(const_cast<CGhoul2Info_v&>(ghoul2_from), "G2API_CopyGhoul2Instance (source)");
					G2ANIM(ghoul2_to, "G2API_CopyGhoul2Instance (dest)");
				}
			}

			char* G2API_GetSurfaceName(CGhoul2Info * ghlInfo, const int surf_number)
			{
				static char no_surface[1] = "";
				if (G2_SetupModelPointers(ghlInfo))
				{
					const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(ghlInfo->currentModel, surf_number, 0));
					if (surf)
					{
						assert(G2_MODEL_OK(ghlInfo));
						const auto surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));
						const auto surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf_indexes) + surf_indexes->offsets[surf->
							thisSurfaceIndex]);
						return surf_info->name;
					}
				}
				static qboolean warned_surface_not_found = qfalse;
				if (!warned_surface_not_found)
				{
					G2WARNING(0, "Surface Not Found");
					warned_surface_not_found = qtrue;
				}
				return no_surface;
			}

			int	G2API_GetSurfaceIndex(CGhoul2Info * ghlInfo, const char* surfaceName)
			{
				int ret = -1;
				G2ERROR(surfaceName, "NULL surfaceName");
				if (surfaceName && G2_SetupModelPointers(ghlInfo))
				{
					ret = G2_GetSurfaceIndex(ghlInfo, surfaceName);
				}
				G2WARNING(ret >= 0, "G2API_GetSurfaceIndex Failed");
				return ret;
#else
#if !defined(SP_GAME) && defined(REND2)
			}

				return -1;
#elif !defined(SP_GAME)
				}

				return -1;
#endif
#ifndef SP_GAME
				}

			void G2API_CopySpecificG2Model(CGhoul2Info_v & ghoul2From,
				const int modelFrom,
				CGhoul2Info_v & ghoul2To,
				const int modelTo)
			{
				// Ensure we actually have a model to copy from
				if (ghoul2From.size() <= modelFrom)
				{
#ifdef _DEBUG
					Com_Printf("G2API_CopySpecificG2Model: modelFrom index %d out of range (size %zu)\n",
						modelFrom, ghoul2From.size());
#endif
					return;
				}

				// If destination vector is too small, resize it
				if (ghoul2To.size() <= modelTo)
				{
#ifdef _DEBUG
					if (modelTo >= 5 && ri.Cvar_VariableIntegerValue("developer")) // (the holstered weapons take more: only for developers)
					{
						Com_Printf("G2API_CopySpecificG2Model: WARNING — modelTo index %d exceeds expected limit (max 4)\n",
							modelTo);
					}
#endif
					ghoul2To.resize(modelTo + 1);
				}

				// If the destination slot is valid, clear its bone cache before overwriting
				if (ghoul2To.IsValid() && ghoul2To.size() > modelTo)
				{
					if (ghoul2To[modelTo].mBoneCache)
					{
						RemoveBoneCache(ghoul2To[modelTo].mBoneCache);
						ghoul2To[modelTo].mBoneCache = nullptr;
					}
				}

				// Perform the actual copy
				ghoul2To[modelTo] = ghoul2From[modelFrom];
			}

			// This version will automatically copy everything about this model, and make a new one if necessary.
			void G2API_DuplicateGhoul2Instance(const CGhoul2Info_v & g2_from, CGhoul2Info_v * *g2_to)
			{
				if (*g2_to)
				{	// This is bad.  We only want to do this if there is not yet a to declared.
					// This is bad.  We only want to do this if there is not yet a to declared.
					assert(0);
					return;
				}

				*g2_to = new CGhoul2Info_v;
#endif
#ifndef REND2
				CGhoul2Info_v& ghoul2 = **g2_to;
#elif !defined(SP_GAME)
				CGhoul2Info_v& ghoul2 = *(*g2_to);
#endif

#ifndef SP_GAME
				/*ignore = */
				/*ignore = */G2API_CopyGhoul2Instance(g2_from, ghoul2, -1);
#endif

#if !defined(SP_GAME) && defined(REND2)
				return;
#endif

#ifndef SP_GAME
			}

			char* G2API_GetSurfaceName(CGhoul2Info_v & ghoul2, const int modelIndex, const int surf_number)
			{
				static char noSurface[1] = "";
				CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

				if (G2_SetupModelPointers(ghlInfo))
				{
#else
				G2ANIM(ghoul2From, "G2API_CopyGhoul2Instance (source)");
				G2ANIM(ghoul2To, "G2API_CopyGhoul2Instance (dest)");
				}
			}

		char* G2API_GetSurfaceName(CGhoul2Info * ghlInfo, const int surf_number)
		{
			static char noSurface[1] = "";

			if (G2_SetupModelPointers(ghlInfo))
			{
#endif
#if !defined(DEDICATED) && !defined(REND2)
				auto mod = (model_t*)ghlInfo->currentModel;
#elif defined(DEDICATED)
				auto mod = const_cast<model_t*>(ghlInfo->currentModel);
#endif
#ifndef REND2
				mdxmSurface_t* surf = nullptr;

#ifndef FINAL_BUILD
				if (!mod || !mod->mdxm)
				{
					Com_Error(ERR_DROP, "G2API_GetSurfaceName: Bad model on instance %s.", ghlInfo->mFileName);
				}
#endif

				//ok, I guess it's semi-valid for the user to be passing in surface > numSurfs because they don't know how many surfs a model
				//may have.. but how did they get that surf index to begin with? Oh well.
				if (surf_number < 0 || surf_number >= mod->mdxm->numSurfaces)
				{
#endif
#if !defined(DEDICATED) && !defined(REND2)
					ri.Printf(PRINT_ALL, "G2API_GetSurfaceName: You passed in an invalid surface number (%i) for model %s.\n",
						surf_number, ghlInfo->mFileName);
#elif !defined(DEDICATED)
					model_t* mod = (model_t*)ghlInfo->currentModel;
					mdxmSurface_t* surf = 0;
					mdxmSurfHierarchy_t* surf_info = 0;
					mdxmHeader_t* mdxm = nullptr;
#endif

#if !defined(SP_GAME) && defined(REND2)
#ifndef FINAL_BUILD
					if (!mod || !mod->data.glm || !mod->data.glm->header)
					{
						Com_Error(ERR_DROP, "G2API_GetSurfaceName: Bad model on instance %s.", ghlInfo->mFileName);
					}
#endif
#endif

#ifdef REND2
					mdxm = mod->data.glm->header;

					//ok, I guess it's semi-valid for the user to be passing in surface > numSurfs because they don't know how many surfs a model
					//may have.. but how did they get that surf index to begin with? Oh well.
					if (surf_number < 0 || surf_number >= mdxm->numSurfaces)
					{
#endif
#if defined(DEDICATED) || defined(REND2)
						Com_Printf("G2API_GetSurfaceName: You passed in an invalid surface number (%i) for model %s.\n", surf_number,
							ghlInfo->mFileName);
#endif
						return noSurface;
					}

#if defined(SP_GAME) || !defined(REND2)
					surf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, surf_number, 0));
					if (surf)
					{
#endif

#ifdef SP_GAME
						mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)ghlInfo->currentModel->data.glm->header + sizeof(mdxmHeader_t));
#elif !defined(REND2)
						mdxmSurfHierarchy_t* surf_info = nullptr;
#else
						surf = (mdxmSurface_t*)G2_FindSurface((void*)mod, surf_number, 0);
						if (surf)
						{
#endif
#ifndef SP_GAME
#ifndef FINAL_BUILD
#ifdef REND2
							if (surf->thisSurfaceIndex < 0 || surf->thisSurfaceIndex >= mdxm->numSurfaces)
							{
#else
							if (surf->thisSurfaceIndex < 0 || surf->thisSurfaceIndex >= mod->mdxm->numSurfaces)
							{
#endif
								Com_Error(ERR_DROP, "G2API_GetSurfaceName: Bad surf num (%i) on surf for instance %s.", surf->thisSurfaceIndex, ghlInfo->mFileName);
							}
#endif
#endif
#if !defined(DEDICATED) && !defined(REND2)
							const auto surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)mod->mdxm + sizeof(mdxmHeader_t));
#elif !defined(SP_GAME) && defined(REND2)
							mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)mdxm + sizeof(mdxmHeader_t));
#endif
#ifndef DEDICATED
							surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf->thisSurfaceIndex]);
#else
							const auto surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mod->mdxm) + sizeof(mdxmHeader_t));
							surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf_indexes) + surf_indexes->offsets[surf->thisSurfaceIndex]);
#endif
							return surf_info->name;
							}
						}
					return noSurface;
					}

				int G2API_GetSurfaceIndex(CGhoul2Info * ghlInfo, const char* surfaceName)
				{
#ifdef SP_GAME
					G2ERROR(surfaceName, "G2API_GetSurfaceIndex: NULL surfaceName");
#endif
					if (G2_SetupModelPointers(ghlInfo))
					{
						return G2_GetSurfaceIndex(ghlInfo, surfaceName);
					}
					return -1;
#endif
				}

#ifdef SP_GAME
				char* G2API_GetGLAName(CGhoul2Info * ghlInfo)
				{
					if (G2_SetupModelPointers(ghlInfo))
					{
#ifndef REND2
						assert(G2_MODEL_OK(ghlInfo));
						return const_cast<char*>(ghlInfo->aHeader->name);
					}
					return nullptr;
				}
#else
						assert(ghlInfo && ghlInfo->currentModel->data.glm);
						return (char*)ghlInfo->aHeader->name;
				}
					return NULL;
			}
#endif

				qboolean G2API_SetNewOrigin(CGhoul2Info * ghlInfo, const int bolt_index)
				{
					if (G2_SetupModelPointers(ghlInfo))
					{
#ifndef REND2
						G2ERROR(bolt_index >= 0 && bolt_index < (int)ghlInfo->mBltlist.size(), "invalid bolt_index");
#endif
						// check for valid boltIndex before applying new origin
						if (bolt_index >= 0 && bolt_index < static_cast<int>(ghlInfo->mBltlist.size()))
						{
							ghlInfo->mNewOrigin = bolt_index;
							ghlInfo->mFlags |= GHOUL2_NEWORIGIN;
						}
#ifndef REND2
						return qtrue;
					}
					return qfalse;
				}
#else
						return qtrue;
		}
					return qfalse;
			}
#endif

				int G2API_GetBoneIndex(CGhoul2Info * ghlInfo, const char* boneName, const qboolean bAddIfNotFound)
				{
#ifndef REND2
					int ret = -1;
					G2ERROR(boneName, "NULL boneName");
#else
					G2ERROR(boneName, "G2API_GetBoneIndex: NULL boneName");
#endif
					if (boneName && G2_SetupModelPointers(ghlInfo))
					{
#ifndef REND2
						ret = G2_Get_Bone_Index(ghlInfo, boneName, bAddIfNotFound);
						G2ANIM(ghlInfo, "G2API_GetBoneIndex");
					}
					G2NOTE(ret >= 0, "G2API_GetBoneIndex Failed");
					return ret;
				}
#else
						return G2_Get_Bone_Index(ghlInfo, boneName, bAddIfNotFound);
			}
					return -1;
			}
#endif

				void G2API_SaveGhoul2Models(CGhoul2Info_v & ghoul2)
				{
#ifdef REND2
					G2_SaveGhoul2Models(ghoul2);
#endif
					G2ANIM(ghoul2, "G2API_SaveGhoul2Models");
#ifndef REND2
					G2_SaveGhoul2Models(ghoul2);
				}
#else
			}
#endif

				void G2API_LoadGhoul2Models(CGhoul2Info_v & ghoul2, char* buffer)
				{
					G2_LoadGhoul2Model(ghoul2, buffer);
					G2ANIM(ghoul2, "G2API_LoadGhoul2Models");
				}
#else
				char* G2API_GetGLAName(CGhoul2Info_v & ghlInfo, const int modelIndex)
				{
					if (G2_SetupModelPointers(ghlInfo))
					{
						// (a person's own model is not set up when its file isn't on this computer, but the weapon's in the same list is)
						if (ghlInfo.size() > modelIndex && ghlInfo[modelIndex].mValid)
						{
#ifdef REND2
							assert(ghlInfo[modelIndex].currentModel && ghlInfo[modelIndex].currentModel->data.glm);
							return ghlInfo[modelIndex].currentModel->data.glm->header->animName;
						}
#else
							assert(ghlInfo[modelIndex].currentModel && ghlInfo[modelIndex].currentModel->mdxm);
							return ghlInfo[modelIndex].currentModel->mdxm->animName;
					}
#endif
				}
					return nullptr;
		}

				qboolean G2API_SetNewOrigin(CGhoul2Info_v & ghoul2, const int bolt_index)
				{
					CGhoul2Info* ghlInfo = nullptr;

					if (ghoul2.size() > 0)
					{
						ghlInfo = &ghoul2[0];
					}

					if (ghlInfo && G2_SetupModelPointers(ghlInfo))
					{
						if (bolt_index < 0)
						{
							char modelName[MAX_QPATH];
							if (ghlInfo->currentModel &&
								ghlInfo->currentModel->name[0])
							{
								strcpy(modelName, ghlInfo->currentModel->name);
							}
							else
							{
								strcpy(modelName, "None?!");
							}

							Com_Error(ERR_DROP, "Bad boltindex (%i) trying to SetNewOrigin (naughty naughty!)\nModel %s\n", bolt_index,
								modelName);
						}

						ghlInfo->mNewOrigin = bolt_index;
						ghlInfo->mFlags |= GHOUL2_NEWORIGIN;
						return qtrue;
					}
					return qfalse;
				}

				int G2API_GetBoneIndex(CGhoul2Info * ghlInfo, const char* boneName)
				{
					if (G2_SetupModelPointers(ghlInfo))
					{
						return G2_Get_Bone_Index(ghlInfo, boneName);
					}
					return -1;
				}

				qboolean G2API_SaveGhoul2Models(CGhoul2Info_v & ghoul2, char** buffer, int* size)
				{
					return G2_SaveGhoul2Models(ghoul2, buffer, size);
				}

				void G2API_LoadGhoul2Models(CGhoul2Info_v & ghoul2, const char* buffer)
				{
					G2_LoadGhoul2Model(ghoul2, buffer);
				}

				void G2API_FreeSaveBuffer(char* buffer)
				{
					Z_Free(buffer);
				}
#endif

				// this is kinda sad, but I need to call the destructor in this module (exe), not the game.dll...
				//
				void G2API_LoadSaveCodeDestructGhoul2Info(CGhoul2Info_v & ghoul2)
				{
#if !defined(SP_GAME) || defined(REND2)
#ifdef _G2_GORE
					G2API_ClearSkinGore(ghoul2);
#endif
#endif
					ghoul2.~CGhoul2Info_v();	// so I can load junk over it then memset to 0 without orphaning
				}

#if defined(SP_GAME) && !defined(REND2)
#ifdef _G2_GORE
				void ResetGoreTag(); // put here to reduce coupling

				void G2API_ClearSkinGore(CGhoul2Info_v & ghoul2)
				{
					for (int i = 0; i < ghoul2.size(); i++)
					{
						if (ghoul2[i].mGoreSetTag)
						{
							DeleteGoreSet(ghoul2[i].mGoreSetTag);
							ghoul2[i].mGoreSetTag = 0;
						}
					}
				}

				extern int G2_DecideTraceLod(CGhoul2Info & ghoul2, int useLod);
				void G2API_AddSkinGore(CGhoul2Info_v & ghoul2, SSkinGoreData & gore)
				{
					if (VectorLength(gore.rayDirection) < .1f)
					{
						assert(0); // can't add gore without a shot direction
						return;
					}

					// Refresh mValid / currentModel first, like G2API_CollisionDetect does. Right after a
					// save game is loaded they still describe the models from before the load, so a saber
					// hit mark could trace into a MOD_BAD model (mdxm == NULL) and crash in G2_DecideTraceLod.
					if (!G2_SetupModelPointers(ghoul2))
					{
						return;
					}

					// make sure we have transformed the whole skeletons for each model
					//G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, NULL, true, gore.angles, gore.position, gore.scale, false);
					G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, true, gore.scale);

					// pre generate the world matrix - used to transform the incoming ray
					G2_GenerateWorldMatrix(gore.angles, gore.position);

					// first up, translate the ray to model space
					vec3_t	trans_ray_direction, trans_hit_location;
					TransformAndTranslatePoint(gore.hitLocation, trans_hit_location, &worldMatrixInv);
					TransformPoint(gore.rayDirection, trans_ray_direction, &worldMatrixInv);
					if (!gore.useTheta)
					{
						vec3_t t;
						VectorCopy(gore.uaxis, t);
						TransformPoint(t, gore.uaxis, &worldMatrixInv);
					}

					ResetGoreTag();
					const int lodbias = Com_Clamp(0, 2, G2_DecideTraceLod(ghoul2[0], r_lodbias->integer));
					const int max_lod = Com_Clamp(0, ghoul2[0].currentModel->numLods, 3);	//limit to the number of lods the main model has
					for (int lod = lodbias; lod < max_lod; lod++)
					{
						// now having done that, time to build the model
						ri.GetG2VertSpaceServer()->ResetHeap();

						G2_TransformModel(ghoul2, gore.currentTime, gore.scale, ri.GetG2VertSpaceServer(), lod, true, &gore);

						// now walk each model and compute new texture coordinates
						G2_TraceModels(ghoul2, trans_hit_location, trans_ray_direction, nullptr, gore.entNum, G2_NOCOLLIDE, lod, 1.0f, gore.SSize, gore.TSize, gore.theta, gore.shader, &gore, qtrue);
					}
				}
#else
				void G2API_ClearSkinGore(CGhoul2Info_v & ghoul2)
				{}

				void G2API_AddSkinGore(CGhoul2Info_v & ghoul2, SSkinGoreData & gore)
				{}
#endif

				extern model_t* R_GetAnimModelByHandle(const CGhoul2Info * ghlInfo, qhandle_t index);
				// Returns true if the model is properly set up
				bool G2_TestModelPointers(CGhoul2Info * ghlInfo)
				{
					// ------------------------------------------------------------
					// Validate input pointer (fix C6011)
					// ------------------------------------------------------------
					if (ghlInfo == NULL)
					{
						Com_Printf("G2_TestModelPointers: WARNING - ghlInfo is NULL\n");
						return false;
					}

					ghlInfo->mValid = false;

					// ------------------------------------------------------------
					// Only proceed if this slot is active
					// ------------------------------------------------------------
					if (ghlInfo->mModelindex != -1)
					{
#else
#ifdef SP_GAME
				//see if surfs have any shader info...
				static qboolean G2API_SkinlessModel(CGhoul2Info_v & ghoul2, int modelIndex)
				{
#elif defined(REND2)
				//see if surfs have any shader info...
				qboolean G2API_SkinlessModel(CGhoul2Info_v & ghoul2, const int modelIndex)
				{
#endif
#ifdef REND2
					CGhoul2Info* g2 = &ghoul2[modelIndex];

					if (G2_SetupModelPointers(g2))
					{
						model_t* mod = (model_t*)g2->currentModel;

						if (mod &&
							mod->data.glm &&
							mod->data.glm->header)
						{
							mdxmSurfHierarchy_t* surf = nullptr;
							int i = 0;
							mdxmHeader_t* mdxm = mod->data.glm->header;

							surf = (mdxmSurfHierarchy_t*)((byte*)mdxm + mdxm->ofsSurfHierarchy);

							for (i = 0; i < mdxm->numSurfaces; i++)
							{
								if (surf->shader[0])
								{ //found a surface with a shader name, ok.
									return qfalse;
								}

								surf = (mdxmSurfHierarchy_t*)((byte*)surf + (intptr_t)(&((mdxmSurfHierarchy_t*)0)->childIndexes[surf->numChildren]));
							}
						}
					}

					//found nothing.
					return qtrue;
				}
#endif

#ifdef SP_GAME
#ifdef _G2_GORE
				void ResetGoreTag(); // put here to reduce coupling

				void G2API_ClearSkinGore(CGhoul2Info_v & ghoul2)
				{
					for (int i = 0; i < ghoul2.size(); i++)
					{
						if (ghoul2[i].mGoreSetTag)
						{
							DeleteGoreSet(ghoul2[i].mGoreSetTag);
							ghoul2[i].mGoreSetTag = 0;
						}
					}
				}

				extern int G2_DecideTraceLod(CGhoul2Info & ghoul2, int useLod);
				void G2API_AddSkinGore(CGhoul2Info_v & ghoul2, SSkinGoreData & gore)
				{
					if (VectorLength(gore.rayDirection) < .1f)
					{
						assert(0); // can't add gore without a shot direction
						return;
					}

					// Refresh mValid / currentModel first, like G2API_CollisionDetect does. Right after a
					// save game is loaded they still describe the models from before the load, so a saber
					// hit mark could trace into a MOD_BAD model (mdxm == NULL) and crash in G2_DecideTraceLod.
					if (!G2_SetupModelPointers(ghoul2))
					{
						return;
					}

					// make sure we have transformed the whole skeletons for each model
					G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, true, gore.scale);

					// pre generate the world matrix - used to transform the incoming ray
					G2_GenerateWorldMatrix(gore.angles, gore.position);

					// first up, translate the ray to model space
					vec3_t	transRayDirection, transHitLocation;
					TransformAndTranslatePoint(gore.hitLocation, transHitLocation, &worldMatrixInv);
					TransformPoint(gore.rayDirection, transRayDirection, &worldMatrixInv);
					if (!gore.useTheta)
					{
						vec3_t t;
						VectorCopy(gore.uaxis, t);
						TransformPoint(t, gore.uaxis, &worldMatrixInv);
					}

					int lod = 0;
					ResetGoreTag();
					const int lodbias = Com_Clamp(0, 2, G2_DecideTraceLod(ghoul2[0], r_lodbias->integer));
					const int maxLod = Com_Clamp(0, ghoul2[0].currentModel->numLods, 3);	//limit to the number of lods the main model has

					for (lod = lodbias; lod < maxLod; lod++)
					{
						// now having done that, time to build the model
						ri.GetG2VertSpaceServer()->ResetHeap();

						G2_TransformModel(ghoul2, gore.currentTime, gore.scale, ri.GetG2VertSpaceServer(), lod, true, &gore);

						// now walk each model and compute new texture coordinates
						G2_TraceModels(ghoul2, transHitLocation, transRayDirection, 0, gore.entNum, G2_NOCOLLIDE, lod, 1.0f, gore.SSize, gore.TSize, gore.theta, gore.shader, &gore, qtrue);
					}
				}
#else
				void G2API_ClearSkinGore(CGhoul2Info_v & ghoul2) {}
				void G2API_AddSkinGore(CGhoul2Info_v & ghoul2, SSkinGoreData & gore)
				{}
#endif
#elif defined(REND2)
				int G2API_Ghoul2Size(const CGhoul2Info_v & ghoul2)
				{
#else
				qboolean G2API_SkinlessModel(CGhoul2Info_v & ghoul2, const int modelIndex)
				{
					CGhoul2Info* g2 = &ghoul2[modelIndex];

					if (G2_SetupModelPointers(g2))
					{
#endif
#if !defined(DEDICATED) && !defined(REND2)
						const model_t* mod = (model_t*)g2->currentModel;

						if (mod &&
							mod->mdxm)
						{
							auto surf = (mdxmSurfHierarchy_t*)((byte*)mod->mdxm + mod->mdxm->ofsSurfHierarchy);
#elif defined(DEDICATED)
						const model_t* mod = const_cast<model_t*>(g2->currentModel);

						if (mod &&
							mod->mdxm)
						{
							auto surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod->mdxm) + mod->mdxm->ofsSurfHierarchy);
#endif

#ifndef REND2
							for (int i = 0; i < mod->mdxm->numSurfaces; i++)
							{
								if (surf->shader[0])
								{
									//found a surface with a shader name, ok.
									return qfalse;
								}
#endif

#if !defined(DEDICATED) && !defined(REND2)
								surf = (mdxmSurfHierarchy_t*)((byte*)surf + (intptr_t) & static_cast<mdxmSurfHierarchy_t*>(nullptr)->
									childIndexes[surf->numChildren]);
#elif defined(DEDICATED)
								surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf) + reinterpret_cast<intptr_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->
									childIndexes[surf->numChildren]));
#endif
#ifndef REND2
							}
						}
						}

					//found nothing.
					return qtrue;
					}

				int G2API_Ghoul2Size(const CGhoul2Info_v & ghoul2)
				{
#endif
#ifndef SP_GAME
					return ghoul2.size();
				}

#ifdef _G2_GORE
				void ResetGoreTag(); // put here to reduce coupling

				//way of seeing how many marks are on a model currently -rww
				int G2API_GetNumGoreMarks(CGhoul2Info_v & ghoul2, const int modelIndex)
				{
					const CGhoul2Info* g2 = &ghoul2[modelIndex];

					if (g2->mGoreSetTag)
					{
						const CGoreSet* goreSet = FindGoreSet(g2->mGoreSetTag);

						if (goreSet)
						{
							return goreSet->mGoreRecords.size();
						}
					}

					return 0;
				}

				void G2API_ClearSkinGore(CGhoul2Info_v & ghoul2)
				{
#ifndef REND2
					for (int i = 0; i < ghoul2.size(); i++)
					{
#else
					int i = 0;

					for (i = 0; i < ghoul2.size(); i++)
					{
#endif
						if (ghoul2[i].mGoreSetTag)
						{
							DeleteGoreSet(ghoul2[i].mGoreSetTag);
							ghoul2[i].mGoreSetTag = 0;
						}
					}
					}

#ifndef REND2
				extern int G2_DecideTraceLod(const CGhoul2Info & ghoul2, const int useLod);
#else
				extern int G2_DecideTraceLod(CGhoul2Info & ghoul2, int useLod);
#endif

				void G2API_AddSkinGore(CGhoul2Info_v & ghoul2, SSkinGoreData & gore)
				{
					if (VectorLength(gore.rayDirection) < .1f)
					{
						assert(0); // can't add gore without a shot direction
						return;
					}

					// Refresh mValid / currentModel first, like G2API_CollisionDetect does. Right after a
					// save game is loaded they still describe the models from before the load, so a saber
					// hit mark could trace into a MOD_BAD model (mdxm == NULL) and crash in G2_DecideTraceLod.
					// (The marks go onto the first model, the person's own: it is not set up when its file isn't on this computer.)
					if (!G2_SetupModelPointers(ghoul2) || !ghoul2[0].mValid)
					{
						return;
					}

					// make sure we have transformed the whole skeletons for each model
					//G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, NULL, true, gore.angles, gore.position, gore.scale, false);
					G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, true, gore.scale);

					// pre generate the world matrix - used to transform the incoming ray
					G2_GenerateWorldMatrix(gore.angles, gore.position);

					// first up, translate the ray to model space
					vec3_t transRayDirection, transHitLocation;
					TransformAndTranslatePoint(gore.hitLocation, transHitLocation, &worldMatrixInv);
					TransformPoint(gore.rayDirection, transRayDirection, &worldMatrixInv);

#ifdef REND2
					int lod = 0;
#endif

					ResetGoreTag();
					const int lodbias = Com_Clamp(0, 2, G2_DecideTraceLod(ghoul2[0], ri.Cvar_VariableIntegerValue("r_lodbias")));
					const int maxLod = Com_Clamp(0, ghoul2[0].currentModel->numLods, 3);	//limit to the number of lods the main model has
#ifndef REND2
					//limit to the number of lods the main model has
					for (int lod = lodbias; lod < maxLod; lod++)
					{
#else
					for (lod = lodbias; lod < maxLod; lod++)
					{
#endif
						// now having done that, time to build the model
						ri.GetG2VertSpaceServer()->ResetHeap();

						G2_TransformModel(ghoul2, gore.currentTime, gore.scale, ri.GetG2VertSpaceServer(), lod, true);

#ifndef REND2
						// now walk each model and compute new texture coordinates
						G2_TraceModels(ghoul2, transHitLocation, transRayDirection, nullptr, gore.entNum, 0, lod, 0.0f, gore.SSize,
							gore.TSize, gore.theta, gore.shader, &gore, qtrue);
#else
						G2_TraceModels(ghoul2, transHitLocation, transRayDirection, 0, gore.entNum, 0, lod, 0.0f, gore.SSize, gore.TSize, gore.theta, gore.shader, &gore, qtrue);
#endif
					}
					}
#endif
#endif
				// Returns true if the model is properly set up
				qboolean G2_TestModelPointers(CGhoul2Info * ghlInfo) // returns true if the model is properly set up
				{
#ifdef SP_GAME
					// ------------------------------------------------------------
					// Validate input pointer (fix C6011)
					// ------------------------------------------------------------
					if (ghlInfo == NULL)
					{
						Com_Printf("G2_TestModelPointers: WARNING - ghlInfo is NULL\n");
						return qfalse;
					}

					ghlInfo->mValid = qfalse;

					// ------------------------------------------------------------
					// Only proceed if this slot is active
					// ------------------------------------------------------------
					if (ghlInfo->mModelindex != -1)
					{
#else
					G2ERROR(ghlInfo, "NULL ghlInfo");
					if (!ghlInfo)
					{
						return qfalse;
					}
					ghlInfo->mValid = false;
					if (ghlInfo->mModelindex != -1)
					{
#ifdef REND2
						if (ri.Cvar_VariableIntegerValue("dedicated") ||
							(G2_ShouldRegisterServer())) //supreme hackery!
						{
#else
						if (ri.Cvar_VariableIntegerValue("dedicated") ||
							G2_ShouldRegisterServer()) //supreme hackery!
						{
#endif
							ghlInfo->mModel = RE_RegisterServerModel(ghlInfo->mFileName);
						}
						else
						{
#endif
#endif
							// --------------------------------------------------------
							// Load the .glm model
							// --------------------------------------------------------
							ghlInfo->mModel = RE_RegisterModel(ghlInfo->mFileName);
#ifndef SP_GAME
						}
#endif
						ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);

#ifdef SP_GAME
						if (ghlInfo->currentModel == NULL)
						{
							Com_Printf("G2_TestModelPointers: WARNING - Failed to load model '%s'\n",
								ghlInfo->mFileName);
#ifdef REND2
							return qfalse;
						}

						// --------------------------------------------------------
						// Ensure this is an MDXM (Ghoul2 mesh) model
						// --------------------------------------------------------
						if (ghlInfo->currentModel->type != MOD_MDXM)
						{
							Com_Printf("G2_TestModelPointers: WARNING - Model '%s' is not MDXM\n",
								ghlInfo->mFileName);
							return qfalse;
						}

						// --------------------------------------------------------
						// Validate MDXM header
						// --------------------------------------------------------
						if (ghlInfo->currentModel->data.glm == NULL ||
							ghlInfo->currentModel->data.glm->header == NULL)
						{
							Com_Printf("G2_TestModelPointers: WARNING - Model '%s' has no MDXM header\n",
								ghlInfo->mFileName);
							return qfalse;
						}

						mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;

						// --------------------------------------------------------
						// Detect model reload mismatch
						// --------------------------------------------------------
						if (ghlInfo->currentModelSize != 0 &&
							ghlInfo->currentModelSize != mdxm->ofsEnd)
						{
#else
							return false;
						}

						// --------------------------------------------------------
						// Validate MDXM (mesh) header
						// --------------------------------------------------------
						if (ghlInfo->currentModel->mdxm == NULL)
						{
							Com_Printf("G2_TestModelPointers: WARNING - Model '%s' has no MDXM\n",
								ghlInfo->mFileName);
							return false;
						}

						// --------------------------------------------------------
						// Detect model reload mismatch
						// --------------------------------------------------------
						if (ghlInfo->currentModelSize != 0 &&
							ghlInfo->currentModelSize != ghlInfo->currentModel->mdxm->ofsEnd)
						{
#endif
#else
#ifdef REND2
						if (ghlInfo->currentModel &&
							ghlInfo->currentModel->type == MOD_MDXM) //Rend2 - data is a union now, so we need to make sure it's also a glm that is loaded
						{
							if (ghlInfo->currentModel->data.glm &&
								ghlInfo->currentModel->data.glm->header)
							{
								mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != mdxm->ofsEnd)
									{
#else
						if (ghlInfo->currentModel)
						{
							if (ghlInfo->currentModel->mdxm)
							{
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != ghlInfo->currentModel->mdxm->ofsEnd)
									{
#endif
#endif
										Com_Error(ERR_DROP,
											"Ghoul2 model was reloaded and has changed, map must be restarted.\n");
#ifdef SP_GAME
#ifdef REND2
									}

									ghlInfo->currentModelSize = mdxm->ofsEnd;

									// --------------------------------------------------------
									// Load animation model (MDXA)
									// --------------------------------------------------------
									const int animHandle =
										mdxm->animIndex + ghlInfo->animModelIndexOffset;
#else
								}

									ghlInfo->currentModelSize = ghlInfo->currentModel->mdxm->ofsEnd;

									// --------------------------------------------------------
									// Load animation model (MDXA)
									// --------------------------------------------------------
									const int animHandle =
										ghlInfo->currentModel->mdxm->animIndex + ghlInfo->animModelIndexOffset;
#endif

									ghlInfo->animModel = R_GetModelByHandle(animHandle);

									if (ghlInfo->animModel == NULL)
									{
										Com_Printf("G2_TestModelPointers: WARNING - Missing animation model for '%s'\n",
											ghlInfo->mFileName);
#ifndef REND2
										return false;
									}

									// --------------------------------------------------------
									// Validate MDXA (animation) header
									// --------------------------------------------------------
									ghlInfo->aHeader = ghlInfo->animModel->mdxa;
#else
										return qfalse;
							}

									// --------------------------------------------------------
									// Validate MDXA header
									// --------------------------------------------------------
									ghlInfo->aHeader = ghlInfo->animModel->data.gla;
#endif

									if (ghlInfo->aHeader == NULL)
									{
										Com_Printf("G2_TestModelPointers: WARNING - Model '%s' has no MDXA (GLA)\n",
											ghlInfo->mFileName);
#ifndef REND2
										return false;
#else
										return qfalse;
#endif
									}

									// --------------------------------------------------------
									// Detect animation reload mismatch
									// --------------------------------------------------------
									if (ghlInfo->currentAnimModelSize != 0 &&
										ghlInfo->currentAnimModelSize != ghlInfo->aHeader->ofsEnd)
									{
#else
									}
						}
#ifdef REND2
								ghlInfo->currentModelSize = mdxm->ofsEnd;
								ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex);
								if (ghlInfo->animModel)
								{
									ghlInfo->aHeader = ghlInfo->animModel->data.gla;
#else
								ghlInfo->currentModelSize = ghlInfo->currentModel->mdxm->ofsEnd;
								ghlInfo->animModel = R_GetModelByHandle(ghlInfo->currentModel->mdxm->animIndex);
								if (ghlInfo->animModel)
								{
									ghlInfo->aHeader = ghlInfo->animModel->mdxa;
#endif
									if (ghlInfo->aHeader)
									{
										if (ghlInfo->currentAnimModelSize)
										{
											if (ghlInfo->currentAnimModelSize != ghlInfo->aHeader->ofsEnd)
											{
#endif
												Com_Error(ERR_DROP,
													"Ghoul2 model was reloaded and has changed, map must be restarted.\n");
#ifndef SP_GAME
											}
#endif
										}

										ghlInfo->currentAnimModelSize = ghlInfo->aHeader->ofsEnd;

#if defined(SP_GAME) && defined(REND2)
										// --------------------------------------------------------
										// Model is valid
										// --------------------------------------------------------
										ghlInfo->mValid = qtrue;
									}

									// ------------------------------------------------------------
									// If invalid, clear all pointers
									// ------------------------------------------------------------
									if (ghlInfo->mValid == qfalse)
									{
										ghlInfo->currentModel = NULL;
										ghlInfo->currentModelSize = 0;
										ghlInfo->animModel = NULL;
#else
#ifdef SP_GAME
										ghlInfo->mValid = true;
#else
										// --------------------------------------------------------
						// Model is valid
										// --------------------------------------------------------
										ghlInfo->mValid = true;
									}
								}
								}
									}
#endif
								}

					// ------------------------------------------------------------
					// If invalid, clear all pointers
					// ------------------------------------------------------------
					if (!ghlInfo->mValid)
					{
#ifndef REND2
						ghlInfo->currentModel = NULL;
						ghlInfo->currentModelSize = 0;
						ghlInfo->animModel = NULL;
#else
						ghlInfo->currentModel = 0;
						ghlInfo->currentModelSize = 0;
						ghlInfo->animModel = 0;
#endif
#endif
						ghlInfo->currentAnimModelSize = 0;
#if defined(SP_GAME) && !defined(REND2)
						ghlInfo->aHeader = NULL;
					}

					return ghlInfo->mValid;
							}

				bool G2_SetupModelPointers(CGhoul2Info * ghlInfo) // returns true if the model is properly set up
				{
					G2ERROR(ghlInfo, "NULL ghlInfo");
					char safe_model_name[MAX_QPATH];
					if (!ghlInfo)
					{
						return false;
#else
#ifdef SP_GAME
						ghlInfo->aHeader = nullptr;
					}
					return static_cast<qboolean>(ghlInfo->mValid);
				}
#else
#ifdef REND2
						ghlInfo->aHeader = 0;
						}
#else
						ghlInfo->aHeader = nullptr;
						}
#endif
					return static_cast<qboolean>(ghlInfo->mValid);
						}
#endif

#ifdef G2_PERFORMANCE_ANALYSIS
#include "qcommon/timing.h"
				extern timing_c G2PerformanceTimer_G2_SetupModelPointers;
				extern int G2Time_G2_SetupModelPointers;
#endif

#ifdef SP_GAME
				bool G2_SetupModelPointers(CGhoul2Info * ghlInfo) // returns true if the model is properly set up
				{
#else
#ifndef REND2
				/*
				g2_fastBones: model handle lookup cache for G2_SetupModelPointers (from NicJK Unlimited)

				The original looks the model up by file name on every call (the "dedicated" cvar by name, then
				RE_RegisterServerModel: a case-insensitive hash and string compare), several times for every
				Ghoul2 API call. For a name that is already registered RE_RegisterServerModel only returns the
				handle from its table, so a handle it returned for exactly the same name (byte for byte) while the
				table has not changed since (tr_modelHashGeneration) is what it would return again. Only server
				lookups are cached; client lookups (RE_RegisterModel) run as before. Entries are picked by the
				address of the name and checked by content, so a reused slot just misses.
				*/
				extern int tr_modelHashGeneration;
				extern cvar_t* g2_fastBones;
				extern cvar_t* g2_fastBonesVerify;
#include <cstdint>
				uint64_t g2FastLookupChecks, g2FastLookupDiffs; // g2_fastBonesVerify: cached handles checked / wrong

				struct g2ModelLookup_t
				{
					int generation; // tr_modelHashGeneration when stored (0 = empty)
					qhandle_t handle;
					char name[MAX_QPATH];
				};

#define G2_MODEL_LOOKUP_SIZE 1024
				static g2ModelLookup_t g2ModelLookup[G2_MODEL_LOOKUP_SIZE];

				static qhandle_t G2_RegisterModelForSetup(const char* fileName)
				{
					// "dedicated" cannot change while the renderer is loaded (it is latched), so read it once
					static int dedicatedValue = -1;
					if (dedicatedValue < 0)
					{
						dedicatedValue = ri.Cvar_VariableIntegerValue("dedicated") ? 1 : 0;
					}
					if (!dedicatedValue && !G2_ShouldRegisterServer())
					{
						return RE_RegisterModel(fileName); // client lookup: as before
					}

					g2ModelLookup_t* e = &g2ModelLookup[(reinterpret_cast<size_t>(fileName) >> 4) & (G2_MODEL_LOOKUP_SIZE - 1)];
					if (e->generation == tr_modelHashGeneration && !strcmp(e->name, fileName))
					{
						if (g2_fastBonesVerify && g2_fastBonesVerify->integer)
						{
							// look it up the original way as well and compare
							const qhandle_t orig = RE_RegisterServerModel(fileName);
							g2FastLookupChecks++;
							if (orig != e->handle)
							{
								g2FastLookupDiffs++;
								Com_Printf("G2FAST verify DIFF: model lookup %s cached %d original %d\n", fileName, e->handle, orig);
								return orig;
							}
						}
						return e->handle;
					}
					const qhandle_t h = RE_RegisterServerModel(fileName);
					if (h && strlen(fileName) < sizeof e->name)
					{
						// only names that are now in the table (a failed load is tried again next time, as before)
						e->generation = tr_modelHashGeneration;
						e->handle = h;
						Q_strncpyz(e->name, fileName, sizeof e->name);
					}
					return h;
				}
#endif

				qboolean G2_SetupModelPointers(CGhoul2Info * ghlInfo) // returns true if the model is properly set up
				{
#endif
#ifdef G2_PERFORMANCE_ANALYSIS
					G2PerformanceTimer_G2_SetupModelPointers.Start();
#endif
#ifdef SP_GAME
					G2ERROR(ghlInfo, "G2_SetupModelPointers: NULL ghlInfo");
					char safe_model_name[MAX_QPATH];
					if (!ghlInfo)
					{
						return qfalse;
#else
					G2ERROR(ghlInfo, "NULL ghlInfo");
#ifdef REND2
					if (!ghlInfo)
					{
						return qfalse;
					}

					if (0)
					{ //rww - Why are we bothering with all this? We can't change models like this anyway.
					  //This function goes over 200k on the precision timer (in debug, but still), so I'm
					  //cutting it off here because it gets called constantly.
#ifdef G2_PERFORMANCE_ANALYSIS
						G2Time_G2_SetupModelPointers += G2PerformanceTimer_G2_SetupModelPointers.End();
#endif
						return qtrue;
#else
					if (!ghlInfo)
					{
						return qfalse;
#endif
#endif
#endif
					}

					ghlInfo->mValid = false;
					if (ghlInfo->mModelindex != -1)
					{
#ifdef SP_GAME
						if (!ghlInfo->mFileName[0])
						{
							static qboolean warned_empty_filename = qfalse;
							if (!warned_empty_filename)
							{
								G2WARNING(0, "empty ghlInfo->mFileName");
								warned_empty_filename = qtrue;
							}
#ifdef REND2
							return qfalse;
#else
							return false;
#endif
						}

						Q_strncpyz(safe_model_name, ghlInfo->mFileName, sizeof(safe_model_name));

						// RJ - experimental optimization!
						ghlInfo->mModel = RE_RegisterModel(safe_model_name);
						ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);
						G2ERROR(ghlInfo->currentModel, va("NULL Model (glm) %s", safe_model_name));
						if (ghlInfo->currentModel)
						{
#ifndef REND2
							if (!ghlInfo->currentModel->mdxm)
							{
#else
							if (!ghlInfo->currentModel->data.glm)
							{
#endif
								static qboolean warned_no_mdxm = qfalse;
								if (!warned_no_mdxm)
								{
									G2WARNING(0, va("Model has no mdxm (glm) %s", safe_model_name));
									warned_no_mdxm = qtrue;
								}
							}

#ifndef REND2
							if (ghlInfo->currentModel->mdxm)
							{
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != ghlInfo->currentModel->mdxm->ofsEnd)
									{
#else
							if (ghlInfo->currentModel->data.glm && ghlInfo->currentModel->data.glm->header)
							{
								mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != mdxm->ofsEnd)
									{
#endif
#else
						G2ERROR(ghlInfo->mFileName[0], "empty ghlInfo->mFileName");

#ifdef REND2
						// RJ - experimental optimization!
						if (!ghlInfo->mModel || 1)
						{
							if (ri.Cvar_VariableIntegerValue("dedicated") ||
								(G2_ShouldRegisterServer())) //supreme hackery!
							{
#else
						if (g2_fastBones && g2_fastBones->integer)
						{
							ghlInfo->mModel = G2_RegisterModelForSetup(ghlInfo->mFileName);
							ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);
						}
						else if (!ghlInfo->mModel || true)
						{
							if (ri.Cvar_VariableIntegerValue("dedicated") ||
								G2_ShouldRegisterServer()) //supreme hackery!
							{
#endif
								ghlInfo->mModel = RE_RegisterServerModel(ghlInfo->mFileName);
							}
							else
							{
								ghlInfo->mModel = RE_RegisterModel(ghlInfo->mFileName);
							}
							ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);
						}

						G2ERROR(ghlInfo->currentModel, va("NULL Model (glm) %s", ghlInfo->mFileName));
						if (ghlInfo->currentModel)
						{
#ifdef REND2
							G2ERROR(ghlInfo->currentModel->modelData, va("Model has no mdxm (glm) %s", ghlInfo->mFileName));
							if (ghlInfo->currentModel->data.glm &&
								ghlInfo->currentModel->data.glm->header)
							{
								mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != mdxm->ofsEnd)
									{
#else
							G2ERROR(ghlInfo->currentModel->mdxm, va("Model has no mdxm (glm) %s", ghlInfo->mFileName));
							if (ghlInfo->currentModel->mdxm)
							{
								if (ghlInfo->currentModelSize)
								{
									if (ghlInfo->currentModelSize != ghlInfo->currentModel->mdxm->ofsEnd)
									{
#endif
#endif
										Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
									}
								}
#ifndef REND2
								ghlInfo->currentModelSize = ghlInfo->currentModel->mdxm->ofsEnd;
#else
								ghlInfo->currentModelSize = mdxm->ofsEnd;
#endif
#ifdef SP_GAME
								G2ERROR(ghlInfo->currentModelSize, va("Zero sized Model? (glm) %s", safe_model_name));
#endif

#if defined(SP_GAME) && !defined(REND2)
								ghlInfo->animModel = R_GetAnimModelByHandle(
									ghlInfo, ghlInfo->currentModel->mdxm->animIndex + ghlInfo->animModelIndexOffset);
#elif defined(SP_GAME)
								ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex + ghlInfo->animModelIndexOffset);
#endif
#ifdef SP_GAME
								G2ERROR(ghlInfo->animModel, va("NULL Model (gla) %s", safe_model_name));
#else
								G2ERROR(ghlInfo->currentModelSize, va("Zero sized Model? (glm) %s", ghlInfo->mFileName));
#endif

#if !defined(SP_GAME) && !defined(REND2)
								ghlInfo->animModel = R_GetModelByHandle(ghlInfo->currentModel->mdxm->animIndex);
#elif !defined(SP_GAME)
								ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex);
#endif
#ifndef SP_GAME
								G2ERROR(ghlInfo->animModel, va("NULL Model (gla) %s", ghlInfo->mFileName));
#endif

#ifndef REND2
								if (ghlInfo->animModel)
								{
									ghlInfo->aHeader = ghlInfo->animModel->mdxa;
#else
								if (ghlInfo->animModel)
								{
									ghlInfo->aHeader = ghlInfo->animModel->data.gla;
#endif
#ifdef SP_GAME
									G2ERROR(ghlInfo->aHeader, va("Model has no mdxa (gla) %s", safe_model_name));
#endif
#if defined(SP_GAME) && !defined(REND2)
									if (!ghlInfo->aHeader)
									{
										Com_Error(ERR_DROP, "Ghoul2 (set up model pointers)Model has no mdxa (gla) %s",
											safe_model_name);
									}
#elif !defined(SP_GAME)
									G2ERROR(ghlInfo->aHeader, va("Model has no mdxa (gla) %s", ghlInfo->mFileName));
#endif
#if !defined(SP_GAME) || defined(REND2)
									if (ghlInfo->aHeader)
									{
#endif
										if (ghlInfo->currentAnimModelSize)
										{
											if (ghlInfo->currentAnimModelSize != ghlInfo->aHeader->ofsEnd)
											{
												Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
											}
										}
										ghlInfo->currentAnimModelSize = ghlInfo->aHeader->ofsEnd;
										G2ERROR(ghlInfo->currentAnimModelSize, va("Zero sized Model? (gla) %s", ghlInfo->mFileName));
										ghlInfo->mValid = true;
#if !defined(SP_GAME) || defined(REND2)
									}
#endif
								}
								}
							}
									}
					if (!ghlInfo->mValid)
					{
#if defined(SP_GAME) || !defined(REND2)
						ghlInfo->currentModel = nullptr;
						ghlInfo->currentModelSize = 0;
						ghlInfo->animModel = nullptr;
#else
						ghlInfo->currentModel = 0;
						ghlInfo->currentModelSize = 0;
						ghlInfo->animModel = 0;
#endif
						ghlInfo->currentAnimModelSize = 0;
#if defined(SP_GAME) && !defined(REND2)
						ghlInfo->aHeader = nullptr;
					}
					return ghlInfo->mValid;
#else
#ifdef SP_GAME
						ghlInfo->aHeader = nullptr;
								}
#elif !defined(REND2)
						ghlInfo->aHeader = nullptr;
							}
#else
						ghlInfo->aHeader = 0;
						}
#endif

#ifdef G2_PERFORMANCE_ANALYSIS
					G2Time_G2_SetupModelPointers += G2PerformanceTimer_G2_SetupModelPointers.End();
#endif
					return static_cast<qboolean>(ghlInfo->mValid);
#endif
							}

#ifdef SP_GAME
				bool G2_SetupModelPointers(CGhoul2Info_v & ghoul2) // returns true if any model is properly set up
				{
					bool ret = false;
					for (int i = 0; i < ghoul2.size(); i++)
					{
						const bool r = G2_SetupModelPointers(&ghoul2[i]);
						ret = ret || r;
					}
					return ret;
				}
#else
				qboolean G2_SetupModelPointers(CGhoul2Info_v & ghoul2) // returns true if any model is properly set up
				{
					bool ret = false;
#ifndef REND2
					for (int i = 0; i < ghoul2.size(); i++)
					{
						const qboolean r = G2_SetupModelPointers(&ghoul2[i]);
#else
					int i = 0;
					for (i = 0; i < ghoul2.size(); i++)
					{
						qboolean r = G2_SetupModelPointers(&ghoul2[i]);
#endif
						ret = ret || r;
					}
					return static_cast<qboolean>(ret);
					}

				qboolean G2API_IsGhoul2InfovValid(const CGhoul2Info_v & ghoul2)
				{
					return static_cast<qboolean>(ghoul2.IsValid());
				}

#ifndef REND2
				const char* G2API_GetModelName(CGhoul2Info_v & ghoul2, const int modelIndex)
				{
#else
				const char* G2API_GetModelName(CGhoul2Info_v & ghoul2, int modelIndex)
				{
#endif
					return ghoul2[modelIndex].mFileName;
				}
#endif