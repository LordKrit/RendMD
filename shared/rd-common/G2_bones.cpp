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

#ifndef __Q_SHARED_H
#include "qcommon/q_shared.h"
#endif

#if !defined(TR_LOCAL_H)
#ifdef REND2
#include "tr_local.h"
#else
#include "rd-vanilla/tr_local.h"
#endif
#endif
#if !defined(_QCOMMON_H_)
#include "qcommon/qcommon.h"
#endif
#endif

#if defined(SP_GAME) && !defined(REND2)
#include "qcommon/matcomp.h"
#endif

#ifdef SP_GAME
#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif
#endif

#if defined(SP_GAME) && !defined(REND2)
//rww - RAGDOLL_BEGIN
#include <cfloat>
#include "ghoul2/ghoul2_gore.h"
//rww - RAGDOLL_END

extern cvar_t* r_Ghoul2BlendMultiplier;

void G2_Bone_Not_Found(const char* boneName);
#elif defined(SP_GAME)
#include <float.h>
#include "ghoul2/ghoul2_gore.h"
//rww - RAGDOLL_END

extern mdxaBone_t worldMatrix;
#else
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

#include "qcommon/matcomp.h"

#include "ghoul2/G2.h"
#endif
#ifdef DEDICATED
#include "ghoul2/ghoul2_gore.h"
#include "ghoul2/g2_local.h"

#include "rd-vanilla/tr_local.h"
#elif !defined(SP_GAME)
#include "ghoul2/g2_local.h"
#endif
#if !defined(SP_GAME) && defined(REND2)
#include "tr_local.h"
#endif

#if !defined(SP_GAME) || defined(REND2)
//////////////////////////////////

//rww - RAGDOLL_BEGIN
#ifndef __linux__
#ifdef REND2
#include <float.h>
#else
#include <cfloat>
#endif
#else
#include <math.h>
#endif
#endif
#if !defined(SP_GAME) && !defined(DEDICATED)
#include "ghoul2/ghoul2_gore.h"
#endif
#if !defined(SP_GAME) && !defined(DEDICATED) && !defined(REND2)
#include "rd-vanilla/tr_local.h"
#endif

#if !defined(SP_GAME) || defined(REND2)
#include "client/client.h" //while this is all "shared" code, there are some places where we want to make cgame callbacks (for ragdoll) only if the cgvm exists
#endif
#if defined(SP_GAME) && defined(REND2)
//rww - RAGDOLL_END

#define RAG_PCJ						(0x00001)
#define RAG_PCJ_POST_MULT			(0x00002)	// has the pcj flag as well
#define RAG_PCJ_MODEL_ROOT			(0x00004)	// has the pcj flag as well
#define RAG_PCJ_PELVIS				(0x00008)	// has the pcj flag and POST_MULT as well
#define RAG_EFFECTOR				(0x00100)
#define RAG_WAS_NOT_RENDERED		(0x01000)		// not particularily reliable, more of a hint
#define RAG_WAS_EVER_RENDERED		(0x02000)		// not particularily reliable, more of a hint
#define RAG_BONE_LIGHTWEIGHT		(0x04000)		//used to indicate a bone's velocity treatment
#define RAG_PCJ_IK_CONTROLLED		(0x08000)		//controlled from IK move input
#define RAG_UNSNAPPABLE				(0x10000)		//cannot be broken out of constraints ever

// thiese flags are on the model and correspond to...
//#define		GHOUL2_RESERVED_FOR_RAGDOLL 0x0ff0  // these are not defined here for dependecies sake
#define		GHOUL2_RAG_STARTED						0x0010  // we are actually a ragdoll
#define		GHOUL2_RAG_PENDING						0x0100  // got start death anim but not end death anim
#define		GHOUL2_RAG_DONE							0x0200		// got end death anim
#define		GHOUL2_RAG_COLLISION_DURING_DEATH		0x0400		// ever have gotten a collision (da) event
#define		GHOUL2_RAG_COLLISION_SLIDE				0x0800		// ever have gotten a collision (slide) event
#define		GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled

// functions predefinition
static void G2_DoIK(CGhoul2Info_v& ghoul2_v, const int g2_index, CRagDollUpdateParams* params);
static void G2_RagDoll(CGhoul2Info_v& ghoul2_v, const int g2_index, CRagDollUpdateParams* params, const int curTime);
#endif

#ifdef SP_GAME
//=====================================================================================================================
// Bone List handling routines - so entities can override bone info on a bone by bone level, and also interrogate this info

// Given a bone name, see if that bone is already in our bone list - note the model_t pointer that gets passed in here MUST point at the
// gla file, not the glm file type.
int G2_Find_Bone(const CGhoul2Info* ghlInfo, const boneInfo_v& blist, const char* boneName)
{
#endif
#if defined(SP_GAME) && !defined(REND2)
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
#elif !defined(SP_GAME) && defined(REND2)
	//rww - RAGDOLL_END

	//=====================================================================================================================
	// Bone List handling routines - so entities can override bone info on a bone by bone level, and also interrogate this info

	// Given a bone name, see if that bone is already in our bone list - note the model_t pointer that gets passed in here MUST point at the
	// gla file, not the glm file type.
	int G2_Find_Bone(const model_t * ghlInfo, const boneInfo_v & blist, const char* boneName)
	{
#endif
#ifdef REND2
		mdxaSkel_t* skel = nullptr;
		mdxaSkelOffsets_t* offsets = nullptr;
#endif
#if defined(SP_GAME) && defined(REND2)
		offsets = (mdxaSkelOffsets_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
		skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[0]);
#endif

#ifdef SP_GAME
		// look through entire list
		for (size_t i = 0; i < blist.size(); i++)
		{
			// if this bone entry has no info in it, bounce over it
			if (blist[i].boneNumber == -1)
			{
				continue;
			}
#endif

#if defined(SP_GAME) && defined(REND2)
			// figure out what skeletal info structure this bone entry is looking at
			skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);

			// if name is the same, we found it
			if (!Q_stricmp(skel->name, boneName))
			{
				return i;
			}
		}

		// didn't find it
		return -1;
	}

	// Given a bone name, see if that bone is already in our bone list - note the model_t pointer that gets passed in here MUST point at the
	// gla file, not the glm file type.
	int G2_Find_Bone(const model_t * mod, boneInfo_v & blist, const char* boneName)
	{
		mdxaSkel_t* skel = nullptr;
		mdxaSkelOffsets_t* offsets = nullptr;
		mdxaHeader_t* mdxa = mod->data.gla;
#elif defined(REND2)
			mdxaHeader_t* mdxa = ghlInfo->data.gla;
#endif
#ifdef REND2
			offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));
			skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[0]);

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// if this bone entry has no info in it, bounce over it
				if (blist[i].boneNumber == -1)
				{
					continue;
				}

				// figure out what skeletal info structure this bone entry is looking at
				skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#elif !defined(SP_GAME)
			int G2_Find_Bone(const model_t * ghlInfo, const boneInfo_v & blist, const char* boneName)
			{
				// look through entire list
				for (size_t i = 0; i < blist.size(); i++)
				{
					const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(ghlInfo->mdxa) + sizeof(mdxaHeader_t));
					// if this bone entry has no info in it, bounce over it
					if (blist[i].boneNumber == -1)
					{
						continue;
					}

					// figure out what skeletal info structure this bone entry is looking at
					const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(ghlInfo->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#endif

#if !defined(SP_GAME) || defined(REND2)
					// if name is the same, we found it
					if (!Q_stricmp(skel->name, boneName))
					{
						return i;
					}
				}

				// didn't find it
				return -1;
			}
#else
					const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[
						i].
						boneNumber]);

					// if name is the same, we found it
					if (!Q_stricmp(skel->name, boneName))
					{
						return i;
					}
			}
#if _DEBUG
				G2_Bone_Not_Found(boneName);
#endif
				// didn't find it
				return -1;
	}

#define DEBUG_G2_BONES (0)
#endif

			// we need to add a bone to the list - find a free one and see if we can find a corresponding bone in the gla file
			int G2_Add_Bone(const model_t * mod, boneInfo_v & blist, const char* boneName)
			{
#if !defined(SP_GAME) || defined(REND2)
				int x = 0;
#endif
				mdxaSkel_t* skel = nullptr;
#ifdef REND2
				mdxaSkelOffsets_t* offsets = nullptr;
				boneInfo_t			tempBone;
				mdxaHeader_t* mdxa = mod->data.gla;

				//rww - RAGDOLL_BEGIN
				memset(&tempBone, 0, sizeof(tempBone));
				//rww - RAGDOLL_END

				offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

				// walk the entire list of bones in the gla file for this model and see if any match the name of the bone we want to find
				for (x = 0; x < mdxa->numBones; x++)
				{
					skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[x]);
#else
				boneInfo_t tempBone;

				//rww - RAGDOLL_BEGIN
				memset(&tempBone, 0, sizeof tempBone);
				//rww - RAGDOLL_END

				const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(mdxaHeader_t));

#ifdef SP_GAME
				// walk the entire list of bones in the gla file for this model and see if any match the name of the bone we want to find
				int x = 0;
#endif

				// walk the entire list of bones in the gla file for this model and see if any match the name of the bone we want to find
				for (x = 0; x < mod->mdxa->numBones; x++)
				{
					skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[x]);
#endif
					// if name is the same, we found it
					if (!Q_stricmp(skel->name, boneName))
					{
						break;
					}
				}

#if defined(SP_GAME) && !defined(REND2)
				// check to see we did actually make a match with a bone in the model
				if (x == mod->mdxa->numBones)
				{
#if _DEBUG
					G2_Bone_Not_Found(boneName);
#endif
#else
#ifdef SP_GAME
				if (x == mdxa->numBones)
				{
#elif defined(REND2)
				// check to see we did actually make a match with a bone in the model
				if (x == mdxa->numBones)
				{
#else
				if (x == mod->mdxa->numBones)
				{
#endif
					// didn't find it? Error
					//assert(0);
#ifdef _DEBUG
#ifndef REND2
					if (ri.Cvar_VariableIntegerValue("developer"))
					{
#ifdef DEDICATED
						// (a model without that bone - a droid, a ship - asked for it every frame: only for developers)
						Com_Printf("WARNING: Failed to add bone %s\n", boneName);
#else
						ri.Printf(PRINT_ALL, "WARNING: Failed to add bone %s\n", boneName);
#endif
					}
#endif
#endif
#endif
					return -1;
				}

				// look through entire list - see if it's already there first
				for (size_t i = 0; i < blist.size(); i++)
				{
					// if this bone entry has info in it, bounce over it
					if (blist[i].boneNumber != -1)
					{
#ifndef REND2
						skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#else
						skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#endif
						// if name is the same, we found it
						if (!Q_stricmp(skel->name, boneName))
						{
#if defined(SP_GAME) && !defined(REND2)
#if DEBUG_G2_BONES
							{
								char mess[1000];
								sprintf(mess, "ADD BONE1 blistIndex=%3d    physicalIndex=%3d   %s\n",
									i,
									x,
									boneName);
								OutputDebugString(mess);
							}
#endif
#endif
							return i;
						}
					}
					else
					{
						// if we found an entry that had a -1 for the bonenumber, then we hit a bone slot that was empty
						blist[i].boneNumber = x;
						blist[i].flags = 0;
#if defined(SP_GAME) && !defined(REND2)
#if DEBUG_G2_BONES
						{
							char mess[1000];
							sprintf(mess, "ADD BONE1 blistIndex=%3d    physicalIndex=%3d   %s\n",
								i,
								x,
								boneName);
							OutputDebugString(mess);
						}
#endif
						return i;
					}
				}
#else
						return i;
				}
				}
#endif

				// ok, we didn't find an existing bone of that name, or an empty slot. Lets add an entry
				tempBone.boneNumber = x;
				tempBone.flags = 0;
				blist.push_back(tempBone);
#if defined(SP_GAME) && !defined(REND2)
#if DEBUG_G2_BONES
				{
					char mess[1000];
					sprintf(mess, "ADD BONE1 blistIndex=%3d    physicalIndex=%3d   %s\n",
						blist.size() - 1,
						x,
						boneName);
					OutputDebugString(mess);
				}
#endif
#endif
				return blist.size() - 1;
				}

			// Given a model handle, and a bone name, we want to remove this bone from the bone override list
			qboolean G2_Remove_Bone_Index(boneInfo_v & blist, const int index)
			{
				// did we find it?
				if (index != -1)
				{
#ifndef SP_GAME
					if (blist[index].flags & BONE_ANGLES_RAGDOLL)
					{
						return qtrue; // don't accept any calls on ragdoll bones
					}
				}

				// did we find it?
				if (index != -1)
				{
#endif
					// check the flags first - if it's still being used Do NOT remove it
					if (!blist[index].flags)
					{
						// set this bone to not used
						blist[index].boneNumber = -1;

#if defined(SP_GAME) && !defined(REND2)
					}
					return qtrue;
#else
						unsigned int new_size = blist.size();
						// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
						for (int i = blist.size() - 1; i > -1; i--)
						{
							if (blist[i].boneNumber == -1)
							{
								new_size = i;
							}
							// once we hit one that isn't a -1, we are done.
							else
							{
								break;
							}
						}
						// do we need to resize?
						if (new_size != blist.size())
						{
							// yes, so lets do it
							blist.resize(new_size);
						}

						return qtrue;
				}
#endif
			}

				//	assert(0);
					// no
				return qfalse;
				}

			// given a bone number, see if there is an override bone in the bone list
			int G2_Find_Bone_In_List(const boneInfo_v & blist, const int bone_num)
			{
				// look through entire list
				for (size_t i = 0; i < blist.size(); i++)
				{
					if (blist[i].boneNumber == bone_num)
					{
						return i;
					}
				}
				return -1;
			}

			// given a model, bonelist and bonename, lets stop an anim if it's playing.
			static qboolean G2_Stop_Bone_Index(boneInfo_v & blist, const int index, const int flags)
			{
				// did we find it?
				if (index != -1)
				{
#ifndef REND2
					blist[index].flags &= ~flags;
#else
					blist[index].flags &= ~(flags);
#endif
					// try and remove this bone if we can
					return G2_Remove_Bone_Index(blist, index);
				}

				assert(0);
				return qfalse;
			}

			// generate a matrix for a given bone given some new angles for it.
#ifdef SP_GAME
			static void G2_Generate_Matrix(const model_t * mod, boneInfo_v & blist, const int index, const float* angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, const vec3_t offset = nullptr)
			{
#else
			static void G2_Generate_Matrix(const model_t * mod, boneInfo_v & blist, const int index, const float* angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward)
			{
#endif
#ifdef REND2
				mdxaSkel_t* skel = nullptr;
				mdxaSkelOffsets_t* offsets = nullptr;
#endif
				mdxaBone_t temp1;
#if defined(SP_GAME) || !defined(REND2)
				mdxaBone_t permutation{};
#else
				mdxaBone_t		permutation;
#endif
				mdxaBone_t* bone_override = &blist[index].matrix;
#ifdef REND2
				vec3_t			newer_angles;
#endif

				if (flags & (BONE_ANGLES_PREMULT | BONE_ANGLES_POSTMULT))
				{
#ifdef SP_GAME
					// build us a matrix out of the angles we are fed - but swap y and z because of wacky Quake setup
					vec3_t newer_angles{};
#elif defined(REND2)
					// build us a matrix out of the angles we are fed - but swap y and z because of wacky Quake setup
					vec3_t	newer_angles;
#endif

#if defined(SP_GAME) || defined(REND2)
					// determine what axis newAngles Yaw should revolve around
					switch (up)
					{
					case NEGATIVE_X:
						newer_angles[1] = angles[2] + 180;
						break;
					case POSITIVE_X:
						newer_angles[1] = angles[2];
						break;
					case NEGATIVE_Y:
						newer_angles[1] = angles[0];
						break;
					case POSITIVE_Y:
						newer_angles[1] = angles[0];
						break;
					case NEGATIVE_Z:
						newer_angles[1] = angles[1] + 180;
						break;
					case POSITIVE_Z:
						newer_angles[1] = angles[1];
#else
					// build us a matrix out of the angles we are fed - but swap y and z because of wacky Quake setup
					vec3_t	new_angles{};

					// determine what axis newAngles Yaw should revolve around
					switch (up)
					{
					case NEGATIVE_X:
						new_angles[1] = angles[2] + 180;
						break;
					case POSITIVE_X:
						new_angles[1] = angles[2];
						break;
					case NEGATIVE_Y:
						new_angles[1] = angles[0];
						break;
					case POSITIVE_Y:
						new_angles[1] = angles[0];
						break;
					case NEGATIVE_Z:
						new_angles[1] = angles[1] + 180;
						break;
					case POSITIVE_Z:
						new_angles[1] = angles[1];
#endif
						break;
					default:
						break;
					}

					// determine what axis newAngles pitch should revolve around
					switch (left)
					{
					case NEGATIVE_X:
#if defined(SP_GAME) || defined(REND2)
						newer_angles[0] = angles[2];
						break;
					case POSITIVE_X:
						newer_angles[0] = angles[2] + 180;
						break;
					case NEGATIVE_Y:
						newer_angles[0] = angles[0];
						break;
					case POSITIVE_Y:
						newer_angles[0] = angles[0] + 180;
						break;
					case NEGATIVE_Z:
						newer_angles[0] = angles[1];
						break;
					case POSITIVE_Z:
						newer_angles[0] = angles[1];
#else
						new_angles[0] = angles[2];
						break;
					case POSITIVE_X:
						new_angles[0] = angles[2] + 180;
						break;
					case NEGATIVE_Y:
						new_angles[0] = angles[0];
						break;
					case POSITIVE_Y:
						new_angles[0] = angles[0] + 180;
						break;
					case NEGATIVE_Z:
						new_angles[0] = angles[1];
						break;
					case POSITIVE_Z:
						new_angles[0] = angles[1];
#endif
						break;
					default:
						break;
					}

					// determine what axis newAngles Roll should revolve around
					switch (forward)
					{
					case NEGATIVE_X:
#if defined(SP_GAME) || defined(REND2)
						newer_angles[2] = angles[2];
						break;
					case POSITIVE_X:
						newer_angles[2] = angles[2];
						break;
					case NEGATIVE_Y:
						newer_angles[2] = angles[0];
						break;
					case POSITIVE_Y:
						newer_angles[2] = angles[0] + 180;
						break;
					case NEGATIVE_Z:
						newer_angles[2] = angles[1];
						break;
					case POSITIVE_Z:
						newer_angles[2] = angles[1] + 180;
						break;
					default:
						break;
					}

					Create_Matrix(newer_angles, bone_override);
#endif

#ifdef SP_GAME
					if (offset) // (2026-12-15) as the old renderer: the offset of G2API_SetBoneAnglesOffset
					{
						bone_override->matrix[0][3] = offset[0];
						bone_override->matrix[1][3] = offset[1];
						bone_override->matrix[2][3] = offset[2];
					}
#elif !defined(REND2)
					new_angles[2] = angles[2];
					break;
		case POSITIVE_X:
			new_angles[2] = angles[2];
			break;
		case NEGATIVE_Y:
			new_angles[2] = angles[0];
			break;
		case POSITIVE_Y:
			new_angles[2] = angles[0] + 180;
			break;
		case NEGATIVE_Z:
			new_angles[2] = angles[1];
			break;
		case POSITIVE_Z:
			new_angles[2] = angles[1] + 180;
			break;
		default:
			break;
					}

				Create_Matrix(new_angles, bone_override);
#endif

#ifndef REND2
				// figure out where the bone hirearchy info is
				const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(
					mdxaHeader_t));
#endif
#if defined(SP_GAME) && !defined(REND2)
				const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(mdxaHeader_t) + offsets->
					offsets[blist[index].
					boneNumber]);
#elif !defined(REND2)
				const auto skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[blist[index].
					boneNumber]);
#endif

#ifndef REND2
				Multiply_3x4Matrix(&temp1, bone_override, &skel->BasePoseMatInv);
				Multiply_3x4Matrix(bone_override, &skel->BasePoseMat, &temp1);
				}
			else
			{
				vec3_t new_angles;
				VectorCopy(angles, new_angles);

				// why I should need do this Fuck alone knows. But I do.
				if (left == POSITIVE_Y)
				{
					new_angles[0] += 180;
				}

				Create_Matrix(new_angles, &temp1);
#else
				// figure out where the bone hirearchy info is
				mdxaHeader_t* mdxa = mod->data.gla;
				offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));
				skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[blist[index].boneNumber]);

				Mat3x4_Multiply(&temp1, bone_override, &skel->BasePoseMatInv);
				Mat3x4_Multiply(bone_override, &skel->BasePoseMat, &temp1);
			}
			else
			{
				VectorCopy(angles, newer_angles);

				// why I should need do this Fuck alone knows. But I do.
				if (left == POSITIVE_Y)
				{
					newer_angles[0] += 180;
				}

				Create_Matrix(newer_angles, &temp1);
#endif

#ifdef SP_GAME
				if (offset) // (2026-12-15) as the old renderer: the offset of G2API_SetBoneAnglesOffset
				{
					temp1.matrix[0][3] = offset[0];
					temp1.matrix[1][3] = offset[1];
					temp1.matrix[2][3] = offset[2];
				}
#endif

				permutation.matrix[0][0] = permutation.matrix[0][1] = permutation.matrix[0][2] = permutation.matrix[0][3] = 0;
				permutation.matrix[1][0] = permutation.matrix[1][1] = permutation.matrix[1][2] = permutation.matrix[1][3] = 0;
				permutation.matrix[2][0] = permutation.matrix[2][1] = permutation.matrix[2][2] = permutation.matrix[2][3] = 0;

				// determine what axis newAngles Yaw should revolve around
				switch (forward)
				{
				case NEGATIVE_X:
					permutation.matrix[0][0] = -1; // works
					break;
				case POSITIVE_X:
					permutation.matrix[0][0] = 1; // works
					break;
				case NEGATIVE_Y:
					permutation.matrix[1][0] = -1;
					break;
				case POSITIVE_Y:
					permutation.matrix[1][0] = 1;
					break;
				case NEGATIVE_Z:
					permutation.matrix[2][0] = -1;
					break;
				case POSITIVE_Z:
					permutation.matrix[2][0] = 1;
					break;
				default:
					break;
				}

				// determine what axis newAngles pitch should revolve around
				switch (left)
				{
				case NEGATIVE_X:
					permutation.matrix[0][1] = -1;
					break;
				case POSITIVE_X:
					permutation.matrix[0][1] = 1;
					break;
				case NEGATIVE_Y:
					permutation.matrix[1][1] = -1; // works
					break;
				case POSITIVE_Y:
					permutation.matrix[1][1] = 1; // works
					break;
				case NEGATIVE_Z:
					permutation.matrix[2][1] = -1;
					break;
				case POSITIVE_Z:
					permutation.matrix[2][1] = 1;
					break;
				default:
					break;
				}

				// determine what axis newAngles Roll should revolve around
				switch (up)
				{
				case NEGATIVE_X:
					permutation.matrix[0][2] = -1;
					break;
				case POSITIVE_X:
					permutation.matrix[0][2] = 1;
					break;
				case NEGATIVE_Y:
					permutation.matrix[1][2] = -1;
					break;
				case POSITIVE_Y:
					permutation.matrix[1][2] = 1;
					break;
				case NEGATIVE_Z:
					permutation.matrix[2][2] = -1; // works
					break;
				case POSITIVE_Z:
					permutation.matrix[2][2] = 1; // works
					break;
				default:
					break;
				}

#ifndef REND2
				Multiply_3x4Matrix(bone_override, &temp1, &permutation);
#else
				Mat3x4_Multiply(bone_override, &temp1, &permutation);
#endif
			}

			// keep a copy of the matrix in the newmatrix which is actually what we use
			memcpy(&blist[index].newMatrix, &blist[index].matrix, sizeof(mdxaBone_t));
			}

		//=========================================================================================
		//// Public Bone Routines

		// Given a model handle, and a bone name, we want to remove this bone from the bone override list
		qboolean G2_Remove_Bone(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName)
		{
#if defined(SP_GAME) && !defined(REND2)
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				return qfalse;
			}
#elif defined(SP_GAME)
			assert(ghlInfo->animModel);
			int index = G2_Find_Bone(ghlInfo->animModel, blist, boneName);
			if (index == -1)
			{
				return qfalse;
			}
#elif !defined(REND2)
			assert(ghlInfo->animModel);
			const int index = G2_Find_Bone(ghlInfo->animModel, blist, boneName);
#else
			int index = 0;

			assert(ghlInfo->animModel);
			index = G2_Find_Bone(ghlInfo->animModel, blist, boneName);
#endif

			return G2_Remove_Bone_Index(blist, index);
		}

#define DEBUG_PCJ (0)

		// Given a model handle, and a bone name, we want to set angles specifically for overriding
#ifdef SP_GAME
		qboolean G2_Set_Bone_Angles_Index(CGhoul2Info * ghlInfo, boneInfo_v & blist, const int index, const float* angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, const int blend_time, const int currentTime, const vec3_t offset)
		{
#ifdef REND2
			if (index < 0 || (index >= (int)blist.size()) || (blist[index].boneNumber == -1))
			{
				return qfalse;
			}

			// yes, so set the angles and flags correctly
			blist[index].flags &= ~BONE_ANGLES_TOTAL;
#else
			if (index < 0 || index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
				return qfalse;
			}

			// yes, so set the angles and flags correctly
			blist[index].flags &= ~(BONE_ANGLES_TOTAL);
#endif
			blist[index].flags |= flags;
			blist[index].boneBlendStart = currentTime;
			blist[index].boneBlendTime = blend_time;
#else
		qboolean G2_Set_Bone_Angles_Index(boneInfo_v & blist, const int index, const float* angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, qhandle_t * modelList, const int blend_time, const int blendTime, const int currentTime)
		{
			if (index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
#ifndef REND2
				// we are attempting to set a bone override that doesn't exist
				assert(0);
#endif
				// we are attempting to set a bone override that doesn't exist
				return qfalse;
			}

			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
					// don't accept any calls on ragdoll bones
					return qtrue; // don't accept any calls on ragdoll bones
				}
			}

			if (flags & (BONE_ANGLES_PREMULT | BONE_ANGLES_POSTMULT))
			{
#ifndef REND2
				// you CANNOT call this with an index with these kinds of bone overrides - we need the model details for these kinds of bone angle overrides
				assert(0);
				return qfalse;
			}

			// yes, so set the angles and flags correctly
			blist[index].flags &= ~(BONE_ANGLES_TOTAL);
#else
				// you CANNOT call this with an index with these kinds of bone
				// overrides - we need the model details for these kinds of bone angle
				// overrides
				return qfalse;
		}

			// yes, so set the angles and flags correctly
			blist[index].flags &= ~BONE_ANGLES_TOTAL;
#endif
			blist[index].flags |= flags;
			blist[index].boneBlendStart = currentTime;
			blist[index].boneBlendTime = blendTime;
#endif
#if DEBUG_PCJ
#ifdef SP_GAME
			OutputDebugString(va("%8x  %2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", (int)ghlInfo, index, currentTime, angles[0], angles[1], angles[2], yaw, pitch, roll, flags));
#elif defined(DEDICATED)
			OutputDebugString(va("PCJ %2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], yaw, pitch, roll, flags));
#else
			Com_OPrintf("PCJ %2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], yaw, pitch, roll, flags);
#endif
#endif

#if defined(SP_GAME) && !defined(REND2)
			G2_Generate_Matrix(ghlInfo->animModel, blist, index, angles, flags, yaw, pitch, roll, offset);
			return qtrue;
		}

		// Given a model handle, and a bone name, we want to set angles specifically for overriding
		qboolean G2_Set_Bone_Angles(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const float* angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, const int blend_time, const int currentTime, const vec3_t offset)
		{
			int index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				index = G2_Add_Bone(ghlInfo->animModel, blist, boneName);
			}
			if (index != -1)
			{
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				blist[index].flags |= flags;
				blist[index].boneBlendStart = currentTime;
				blist[index].boneBlendTime = blend_time;

				G2_Generate_Matrix(ghlInfo->animModel, blist, index, angles, flags, up, left, forward, offset);
				return qtrue;
			}
			return qfalse;
		}

		// Given a model handle, and a bone name, we want to set angles specifically for overriding - using a matrix directly
		qboolean G2_Set_Bone_Angles_Matrix_Index(boneInfo_v & blist, const int index, const mdxaBone_t & matrix, const int flags, const int blend_time, const int currentTime)
		{
			if (index < 0 || index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
				// we are attempting to set a bone override that doesn't exist
				assert(0);
				return qfalse;
#else
#ifdef SP_GAME
			G2_Generate_Matrix(ghlInfo->animModel, blist, index, angles, flags, yaw, pitch, roll, offset);
			return qtrue;
			}
		qboolean G2_Set_Bone_Angles(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const float* angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, const int blend_time, const int currentTime, const vec3_t offset)
		{
			model_t* mod_a = (model_t*)ghlInfo->animModel;

			int index = G2_Find_Bone(mod_a, blist, boneName);
			if (index == -1)
			{
				index = G2_Add_Bone(mod_a, blist, boneName);
			}
#else
			G2_Generate_Matrix(nullptr, blist, index, angles, flags, yaw, pitch, roll);
			return qtrue;
		}

		// Given a model handle, and a bone name, we want to set angles specifically for overriding
		qboolean G2_Set_Bone_Angles(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const float* angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t * modelList, const int blend_time, const int blendTime, const int currentTime)
		{
#ifdef REND2
			model_t* mod_a = nullptr;

			mod_a = (model_t*)ghlInfo->animModel;
#else
			const model_t* mod_a = const_cast<model_t*>(ghlInfo->animModel);
#endif

			int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif

			// did we find it?
			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
					return qtrue; // don't accept any calls on ragdoll bones
				}

				// yes, so set the angles and flags correctly
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				blist[index].flags |= flags;
				blist[index].boneBlendStart = currentTime;
#ifdef SP_GAME
				blist[index].boneBlendTime = blend_time;
#else
				blist[index].boneBlendTime = blendTime;
#endif
#if DEBUG_PCJ
#ifdef DEDICATED
				OutputDebugString(va("%2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], up, left, forward, flags));
#else
				Com_OPrintf("%2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], up, left, forward, flags);
#endif
#endif

#ifdef SP_GAME
				G2_Generate_Matrix(mod_a, blist, index, angles, flags, up, left, forward, offset);
#else
				G2_Generate_Matrix(mod_a, blist, index, angles, flags, up, left, forward);
				return qtrue;
			}

			// no - lets try and add this bone in
			index = G2_Add_Bone(mod_a, blist, boneName);

			// did we find a free one?
			if (index != -1)
			{
				// yes, so set the angles and flags correctly
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				blist[index].flags |= flags;
				blist[index].boneBlendStart = currentTime;
				blist[index].boneBlendTime = blendTime;
#if DEBUG_PCJ
#ifdef DEDICATED
				OutputDebugString(va("%2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], up, left, forward, flags));
#else
				Com_OPrintf("%2d %6d   (%6.2f,%6.2f,%6.2f) %d %d %d %d\n", index, currentTime, angles[0], angles[1], angles[2], up, left, forward, flags);
#endif
#endif

				G2_Generate_Matrix(mod_a, blist, index, angles, flags, up, left, forward);
#endif
				return qtrue;
			}
			//	assert(0);
				//Jeese, we don't need an assert here too. There's already a warning in G2_Add_Bone if it fails.

				// no
			return qfalse;
		}

		// Given a model handle, and a bone name, we want to set angles specifically for overriding - using a matrix directly
#ifdef SP_GAME
		qboolean G2_Set_Bone_Angles_Matrix_Index(boneInfo_v & blist, const int index, const mdxaBone_t & matrix, const int flags, const int blend_time, const int currentTime)
		{
#else
		qboolean G2_Set_Bone_Angles_Matrix_Index(boneInfo_v & blist, const int index, const mdxaBone_t & matrix, const int flags, qhandle_t * modelList, const int modelIndex, const int blend_time, const int currentTime)
		{
#endif
#ifndef REND2
			if (index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
				// we are attempting to set a bone override that doesn't exist
				assert(0);
				return qfalse;
			}
			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
#else
			if ((index >= (int)blist.size()) || (blist[index].boneNumber == -1))
			{
				// we are attempting to set a bone override that doesn't exist
				assert(0);
				return qfalse;
			}
#endif

#ifdef SP_GAME
			if (index != -1 && (blist[index].flags & BONE_ANGLES_RAGDOLL))
			{
#elif defined(REND2)
			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
#endif
					return qtrue; // don't accept any calls on ragdoll bones
#ifndef SP_GAME
				}
#endif
#endif
			}
			// yes, so set the angles and flags correctly
			blist[index].flags &= ~(BONE_ANGLES_TOTAL);
			blist[index].flags |= flags;
			blist[index].boneBlendStart = currentTime;
			blist[index].boneBlendTime = blend_time;

			memcpy(&blist[index].matrix, &matrix, sizeof(mdxaBone_t));
			memcpy(&blist[index].newMatrix, &matrix, sizeof(mdxaBone_t));
			return qtrue;
			}

		// Given a model handle, and a bone name, we want to set angles specifically for overriding - using a matrix directly
#ifdef SP_GAME
		qboolean G2_Set_Bone_Angles_Matrix(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const mdxaBone_t & matrix, const int flags, const int blend_time, const int currentTime)
		{
			int	index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				index = G2_Add_Bone(ghlInfo->animModel, blist, boneName);
#else
		qboolean G2_Set_Bone_Angles_Matrix(const char* ghlInfo, boneInfo_v & blist, const char* boneName, const mdxaBone_t & matrix, const int flags, const qhandle_t * modelList, const int modelIndex, const int blendTime, const int currentTime)
		{
			model_t* mod_m = nullptr;
			if (!ghlInfo[0])
			{
				mod_m = R_GetModelByHandle(modelList[modelIndex]);
			}
			else
			{
				mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			}
#ifdef REND2
			model_t* mod_a = R_GetModelByHandle(mod_m->data.glm->header->animIndex);
#else
			const model_t* mod_a = R_GetModelByHandle(mod_m->mdxm->animIndex);
#endif
			int			index = G2_Find_Bone(mod_a, blist, boneName);

			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
					return qtrue; // don't accept any calls on ragdoll bones
				}
#endif
			}

			// did we find it?
			if (index != -1)
			{
				// yes, so set the angles and flags correctly
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				blist[index].flags |= flags;
				memcpy(&blist[index].matrix, &matrix, sizeof(mdxaBone_t));
				memcpy(&blist[index].newMatrix, &matrix, sizeof(mdxaBone_t));
				return qtrue;
			}

#ifndef SP_GAME
			// no - lets try and add this bone in
			index = G2_Add_Bone(mod_a, blist, boneName);

			// did we find a free one?
			if (index != -1)
			{
				// yes, so set the angles and flags correctly
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				blist[index].flags |= flags;

				memcpy(&blist[index].matrix, &matrix, sizeof(mdxaBone_t));
				memcpy(&blist[index].newMatrix, &matrix, sizeof(mdxaBone_t));
				return qtrue;
			}
			assert(0);
#endif

			// no
			return qfalse;
		}

#define DEBUG_G2_TIMING (0)

#ifndef DEDICATED
		// (MD team) the running-blend table (tr_ghoul2.cpp): a blend whose old loop runs on (BONE_ANIM_BLEND_RUNNING)
		void G2_NoteRunningBlend(const boneInfo_t & bone, int startFrame, int endFrame, float animSpeed, int refTime, float refFrame);
		void G2_ForgetRunningBlend(const boneInfo_t & bone);
		void G2_StopRunningBlend(boneInfo_t & bone, int time);
#endif

		// kjk Q-0017: a new blend set while the last blend is still under half done keeps blending from
		// that older pose (still most of what is on screen) instead of popping to the barely started anim.
		static bool G2_KeepBlendSource(const boneInfo_t & bone, const int currentTime)
		{
			if (!(bone.flags & BONE_ANIM_BLEND) || bone.blendTime <= 0)
			{
				return false;
			}
			const int elapsed = currentTime - bone.blendStart;
			return elapsed > 0 && elapsed * 2 < bone.blendTime;
		}

#if defined(SP_GAME) && !defined(REND2)
		// given a model, bone name, a bonelist, a start/end frame number, a anim speed and some anim flags, set up or modify an existing bone entry for a new set of anims
		qboolean G2_Set_Bone_Anim_Index(
			boneInfo_v & blist,
			const int index,
			const int startFrame,
			const int endFrame,
			const int flags,
			const float animSpeed,
			const int currentTime,
			const float set_frame,
			const int ablend_time,
			const int numFrames)
		{
			int modFlags = flags;
			int blend_time = ablend_time;

			// Blend multiplier logic
			if (r_Ghoul2BlendMultiplier)
			{
				if (r_Ghoul2BlendMultiplier->value != 1.0f)
				{
					if (r_Ghoul2BlendMultiplier->value <= 0.0f)
					{
						modFlags &= ~BONE_ANIM_BLEND;
					}
					else
					{
						blend_time = ceil((float)ablend_time * r_Ghoul2BlendMultiplier->value);
					}
				}
			}

			// Invalid bone index or missing bone
			if (index < 0 || index >= (int)blist.size() || blist[index].boneNumber < 0)
			{
#elif !defined(SP_GAME) && defined(REND2)
		// given a model, bone name, a bonelist, a start/end frame number, a anim speed and some anim flags, set up or modify an existing bone entry for a new set of anims
		qboolean G2_Set_Bone_Anim_Index(boneInfo_v & blist, const int index, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float set_frame, const int blend_time, const int numFrames)
		{
			int			modFlags = flags;

			if ((index >= (int)blist.size()) || (blist[index].boneNumber == -1))
			{
#else
		qboolean G2_Set_Bone_Anim_Index(
			boneInfo_v & blist,
			const int index,
			const int startFrame,
			const int endFrame,
			const int flags,
			const float animSpeed,
			const int currentTime,
			const float set_frame,
			const int blend_time,
			const int numFrames)
		{
			int modFlags = flags;

			// Invalid bone index or missing bone
			if (index >= (int)blist.size() || blist[index].boneNumber == -1)
			{
#endif
#ifdef SP_GAME
				Com_Printf("G2_Set_Bone_Anim_Index: Invalid bone index %d (boneNumber=%d)\n",
					index, (index < (int)blist.size() ? blist[index].boneNumber : -999));
				return qfalse;
			}
#endif

#if defined(SP_GAME) && !defined(REND2)
			// Validate set_frame
			if (!(set_frame == -1 ||
				(set_frame >= startFrame && set_frame < endFrame) ||
				(set_frame > endFrame && set_frame <= startFrame + 1)))
			{
#elif defined(SP_GAME)
			// Sanity check for set_frame
			if (!(
				set_frame == -1 ||
				(set_frame >= startFrame && set_frame < endFrame) ||
				(set_frame > endFrame && set_frame <= (startFrame + 1))
				))
			{
#endif
#ifdef SP_GAME
				Com_Printf("G2_Set_Bone_Anim_Index: set_frame %.2f out of range (%d–%d)\n",
					set_frame, startFrame, endFrame);
				return qfalse;
			}

			// Blending logic
			if (modFlags & BONE_ANIM_BLEND)
			{
				float currentFrame = 0.0f, frame_anim_speed = 0.0f;
				int frame = 0, end_frame1 = 0, flags1 = 0;

				if (G2_Get_Bone_Anim_Index(
					blist, index, currentTime,
					&currentFrame, &frame, &end_frame1, &flags1, &frame_anim_speed, numFrames))
				{
#else
				// we are attempting to set a bone override that doesn't exist
				assert(0);
				return qfalse;
				}

			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
					return qtrue; // don't accept any calls on ragdoll bones
				}

				//mark it for needing a transform for the cached trace transform stuff
				blist[index].flags |= BONE_NEED_TRANSFORM;
			}

			if (set_frame != -1)
			{
#endif
#ifndef SP_GAME
				// (a clip that plays backwards starts above its end: as SP checks it)
				assert((set_frame >= startFrame && set_frame <= endFrame) || (set_frame > endFrame && set_frame <= startFrame + 1));
#endif
#ifndef SP_GAME
			}
			if (flags & BONE_ANIM_BLEND)
			{
				float currentFrame = 0.0f, animSpeed = 0.0f;
				int startFrame = 0, end_frame1 = 0, flags1 = 0;
				// figure out where we are now
				if (G2_Get_Bone_Anim_Index(blist, index, currentTime, &currentFrame, &startFrame, &end_frame1, &flags1, &animSpeed, NULL, numFrames))
				{
#endif
					if (blist[index].blendStart == currentTime)	//we're replacing a blend in progress which hasn't started
					{
#ifdef SP_GAME
						blist[index].blend_time = blend_time;
#else
						// set the amount of time it's going to take to blend this anim with the last frame of the last one
						blist[index].blendTime = blend_time;
#endif
#ifndef DEDICATED
						if (!(modFlags & BONE_ANIM_BLEND_RUNNING))
						{
							G2_StopRunningBlend(blist[index], currentTime); // (MD team) see G2_StopRunningBlend
						}
#endif
					}
					else if (G2_KeepBlendSource(blist[index], currentTime))
					{
#ifndef DEDICATED
						// (MD team) a running source keeps running only if the new blend runs too, else it stops where it is now
						if (!(modFlags & BONE_ANIM_BLEND_RUNNING))
						{
							G2_StopRunningBlend(blist[index], currentTime);
						}
#endif
#ifdef SP_GAME
						blist[index].blend_time = blend_time;
#else
						blist[index].blendTime = blend_time;
#endif
						blist[index].blendStart = currentTime;
					}
					else
					{
#ifdef SP_GAME
						if (frame_anim_speed < 0.0f)
						{
#else
						if (animSpeed < 0.0f)
						{
#endif
							blist[index].blendFrame = floor(currentFrame);
							blist[index].blendLerpFrame = floor(currentFrame);
						}
						else
						{
							blist[index].blendFrame = currentFrame;
							blist[index].blendLerpFrame = currentFrame + 1;

#if defined(SP_GAME) && !defined(REND2)
							if (blist[index].blendFrame >= blist[index].endFrame)
							{
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
									blist[index].blendFrame = blist[index].startFrame;
								else
									blist[index].blendFrame = (blist[index].endFrame > 0 ?
										blist[index].endFrame - 1 : 0);
							}

							// Clamp blendLerpFrame
							if (blist[index].blendLerpFrame >= blist[index].endFrame)
							{
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
									blist[index].blendLerpFrame = blist[index].startFrame;
								else
									blist[index].blendLerpFrame = (blist[index].endFrame > 0 ?
										blist[index].endFrame - 1 : 0);
							}
						}

						blist[index].blend_time = blend_time;
#else
							// Clamp blendFrame
							if (blist[index].blendFrame >= end_frame1)
							{
#ifdef SP_GAME
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
									blist[index].blendFrame = frame;
								else
									blist[index].blendFrame = (end_frame1 > 0 ? end_frame1 - 1 : 0);
#else
								// we only want to lerp with the first frame of the anim if we are looping
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
								{
									blist[index].blendFrame = startFrame;
								}
								// if we intend to end this anim or freeze after this, then just keep on the last frame
								else
								{
									if (end_frame1 <= 0)
									{
										blist[index].blendLerpFrame = 0;
									}
									else
									{
										blist[index].blendFrame = end_frame1 - 1;
									}
								}
#endif
							}

							// Clamp blendLerpFrame
							if (blist[index].blendLerpFrame >= end_frame1)
							{
#ifdef SP_GAME
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
									blist[index].blendLerpFrame = frame;
								else
									blist[index].blendLerpFrame = (end_frame1 > 0 ? end_frame1 - 1 : 0);
							}
						}

						blist[index].blend_time = blend_time;
#else
								// we only want to lerp with the first frame of the anim if we are looping
								if (blist[index].flags & BONE_ANIM_OVERRIDE_LOOP)
								{
									blist[index].blendLerpFrame = startFrame;
								}
								// if we intend to end this anim or freeze after this, then just keep on the last frame
								else
								{
									if (end_frame1 <= 0)
									{
										blist[index].blendLerpFrame = 0;
									}
									else
									{
										blist[index].blendLerpFrame = end_frame1 - 1;
									}
								}
					}
				}
						// set the amount of time it's going to take to blend this anim with the last frame of the last one
						blist[index].blendTime = blend_time;
#endif
#endif
						blist[index].blendStart = currentTime;
#ifndef DEDICATED
						// (MD team) the old loop runs on during the blend (BONE_ANIM_BLEND_RUNNING): it is at blendFrame now
#ifdef SP_GAME
						if (modFlags & BONE_ANIM_BLEND_RUNNING && flags1 & BONE_ANIM_OVERRIDE_LOOP && frame_anim_speed > 0.0f && end_frame1 - frame > 1)
						{
							G2_NoteRunningBlend(blist[index], frame, end_frame1, frame_anim_speed, currentTime, blist[index].blendFrame);
#else
						if (modFlags & BONE_ANIM_BLEND_RUNNING && flags1 & BONE_ANIM_OVERRIDE_LOOP && animSpeed > 0.0f && end_frame1 - startFrame > 1)
						{
							G2_NoteRunningBlend(blist[index], startFrame, end_frame1, animSpeed, currentTime, blist[index].blendFrame);
#endif
						}
						else
						{
							G2_ForgetRunningBlend(blist[index]);
						}
#endif
						}
			}
				// hmm, we weren't animating on this bone. In which case disable the blend
				else
				{
#ifdef SP_GAME
					// No existing anim → disable blend
					blist[index].blendFrame = 0;
					blist[index].blendLerpFrame = 0;
					blist[index].blend_time = 0;
#else
					blist[index].blendFrame = blist[index].blendLerpFrame = 0;
					blist[index].blendTime = 0;
#endif
#ifndef DEDICATED
					modFlags &= ~(BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING);
					G2_ForgetRunningBlend(blist[index]);
#endif
#ifdef SP_GAME
				}
			}
			else
			{
				blist[index].blendFrame = 0;
				blist[index].blendLerpFrame = 0;
				blist[index].blend_time = 0;
				blist[index].blendStart = 0;
#elif defined(DEDICATED)
					modFlags &= ~BONE_ANIM_BLEND;
#endif
#ifndef SP_GAME
			}
			}
			else
			{
				blist[index].blendFrame = blist[index].blendLerpFrame = 0;
				blist[index].blendTime = blist[index].blendStart = 0;
#endif
#ifndef DEDICATED
				// we aren't blending, so remove the option to do so
				modFlags &= ~(BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING);
				G2_ForgetRunningBlend(blist[index]);
#else
				modFlags &= ~BONE_ANIM_BLEND;
#endif
			}

			// Set anim data
			blist[index].endFrame = endFrame;
			blist[index].startFrame = startFrame;
			blist[index].animSpeed = animSpeed;
			blist[index].pauseTime = 0;

#ifdef SP_GAME
			// Validate blend frames
			if (blist[index].blendFrame < 0 || blist[index].blendFrame >= numFrames)
			{
				Com_Printf("G2_Set_Bone_Anim_Index: blendFrame %d out of range (0–%d)\n",
					blist[index].blendFrame, numFrames - 1);
				blist[index].blendFrame = 0;
			}

			if (blist[index].blendLerpFrame < 0 || blist[index].blendLerpFrame >= numFrames)
			{
				Com_Printf("G2_Set_Bone_Anim_Index: blendLerpFrame %d out of range (0–%d)\n",
					blist[index].blendLerpFrame, numFrames - 1);
				blist[index].blendLerpFrame = 0;
			}

			// Start animation
			if (set_frame != -1)
			{
#ifndef REND2
				blist[index].startTime =
					currentTime - ((set_frame - (float)startFrame) * 50.0f / animSpeed);
#else
				blist[index].startTime =
					currentTime - (((set_frame - (float)startFrame) * 50.0f) / animSpeed);
#endif
			}
			else
			{
				blist[index].startTime = currentTime;
			}

			blist[index].flags &= ~BONE_ANIM_TOTAL;
			blist[index].flags |= modFlags;

#ifndef REND2
			return qtrue;
		}
#else
			return qtrue;
			}
#endif
#else
			// start up the animation:)
			if (set_frame != -1)
			{
#ifdef REND2
				blist[index].lastTime = blist[index].startTime = (currentTime - (((set_frame - (float)startFrame) * 50.0) / animSpeed));
#else
				blist[index].lastTime = blist[index].startTime = currentTime - (set_frame - static_cast<float>(startFrame)) * 50.0 / animSpeed;
#endif
			}
			else
			{
				blist[index].lastTime = blist[index].startTime = currentTime;
			}
			blist[index].flags &= ~(BONE_ANIM_TOTAL);
			if (blist[index].flags < 0)
			{
				blist[index].flags = 0;
			}
			blist[index].flags |= modFlags;

#if DEBUG_G2_TIMING
			if (index == 2)
			{
				const boneInfo_t& bone = blist[index];
				char mess[1000];
				if (bone.flags & BONE_ANIM_BLEND)
				{
					sprintf(mess, "sab[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x   bt(%5d-%5d) %7.2f %5d\n",
						index,
						currentTime,
						bone.startTime,
						bone.startFrame,
						bone.endFrame,
						bone.animSpeed,
						bone.flags,
						bone.blendStart,
						bone.blendStart + bone.blendTime,
						bone.blendFrame,
						bone.blendLerpFrame
					);
				}
				else
				{
					sprintf(mess, "saa[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x\n",
						index,
						currentTime,
						bone.startTime,
						bone.startFrame,
						bone.endFrame,
						bone.animSpeed,
						bone.flags
					);
				}
#ifdef DEDICATED
				OutputDebugString(mess);
#else
				Com_OPrintf("%s", mess);
#endif
			}
#endif

			return qtrue;
		}
#endif

		// given a model, bone name, a bonelist, a start/end frame number, a anim speed and some anim flags, set up or modify an existing bone entry for a new set of anims
		qboolean G2_Set_Bone_Anim(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float set_frame, const int blend_time)
		{
#ifdef SP_GAME
#ifdef REND2
			model_t* mod_a = (model_t*)ghlInfo->animModel;
			int modFlags = flags;
			int index = G2_Find_Bone(mod_a, blist, boneName);

			// did we find it?
			if (index != -1)
			{
				return G2_Set_Bone_Anim_Index(blist, index, startFrame, endFrame, modFlags, animSpeed, currentTime, set_frame, blend_time, ghlInfo->aHeader->numFrames);
#else
			int modFlags = flags;
			int index = G2_Find_Bone(ghlInfo, blist, boneName);

			// sanity check to see if setfram is within animation bounds
			if (set_frame != -1)
			{
				assert(set_frame >= startFrame && set_frame <= endFrame);
			}

			// did we find it?
			if (index != -1)
			{
				return G2_Set_Bone_Anim_Index(blist, index, startFrame, endFrame, flags, animSpeed, currentTime, set_frame,
					blend_time, ghlInfo->aHeader->numFrames);
#endif
			}
			// no - lets try and add this bone in
			index = G2_Add_Bone(ghlInfo->animModel, blist, boneName);

			// did we find a free one?
			if (index != -1)
			{
				blist[index].blendFrame = blist[index].blendLerpFrame = 0;
				blist[index].blend_time = 0;
				// we aren't blending, so remove the option to do so
				modFlags &= ~BONE_ANIM_BLEND;
				// yes, so set the anim data and flags correctly
				blist[index].endFrame = endFrame;
				blist[index].startFrame = startFrame;
				blist[index].animSpeed = animSpeed;
				blist[index].pauseTime = 0;
				// start up the animation:)
				if (set_frame != -1)
				{
					// start time rounded to the nearest ms (was truncated: every re-set of a playing anim nudged it by up to 1 ms, which at high frame rates added up)
					blist[index].startTime = currentTime - static_cast<int>(floor((set_frame - static_cast<float>(startFrame)) * 50.0 / animSpeed + 0.5));
				}
				else
				{
					blist[index].startTime = currentTime;
				}
				blist[index].flags &= ~BONE_ANIM_TOTAL;
				blist[index].flags |= modFlags;
				assert(blist[index].blendFrame >= 0 && blist[index].blendFrame < ghlInfo->aHeader->numFrames);
				assert(blist[index].blendLerpFrame >= 0 && blist[index].blendLerpFrame < ghlInfo->aHeader->numFrames);
#ifndef REND2
#if DEBUG_G2_TIMING
				if (index > -10)
				{
					const boneInfo_t& bone = blist[index];
					char mess[1000];
					if (bone.flags & BONE_ANIM_BLEND)
					{
						sprintf(mess, "s2b[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x   bt(%5d-%5d) %7.2f %5d\n",
							index,
							currentTime,
							bone.startTime,
							bone.startFrame,
							bone.endFrame,
							bone.animSpeed,
							bone.flags,
							bone.blendStart,
							bone.blendStart + bone.blend_time,
							bone.blendFrame,
							bone.blendLerpFrame
						);
					}
					else
					{
						sprintf(mess, "s2a[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x\n",
							index,
							currentTime,
							bone.startTime,
							bone.startFrame,
							bone.endFrame,
							bone.animSpeed,
							bone.flags
						);
					}
					OutputDebugString(mess);
				}
#endif
#endif
				return qtrue;
			}

			//assert(index != -1);
			// no
			return qfalse;
			}

		qboolean G2_Get_Bone_Anim_Range_Index(const boneInfo_v & blist, const int boneIndex, int* startFrame, int* endFrame)
		{
			if (boneIndex != -1)
			{
				assert(boneIndex >= 0 && boneIndex < static_cast<int>(blist.size()));
				// are we an animating bone?
				if (blist[boneIndex].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
				{
					*startFrame = blist[boneIndex].startFrame;
					*endFrame = blist[boneIndex].endFrame;
					return qtrue;
				}
			}
			return qfalse;
		}
#else
#ifdef REND2
			model_t* mod_a = (model_t*)ghlInfo->animModel;
#else
			const model_t* mod_a = const_cast<model_t*>(ghlInfo->animModel);
#endif

			int			index = G2_Find_Bone(mod_a, blist, boneName);
			if (index == -1)
			{
				index = G2_Add_Bone(mod_a, blist, boneName);
			}

			if (index != -1)
			{
				if (blist[index].flags & BONE_ANGLES_RAGDOLL)
				{
					return qtrue; // don't accept any calls on ragdoll bones
				}
			}

			if (index != -1)
			{
				return G2_Set_Bone_Anim_Index(blist, index, startFrame, endFrame, flags, animSpeed, currentTime, set_frame, blend_time, ghlInfo->aHeader->numFrames);
			}
			return qfalse;
		}
#endif

		qboolean G2_Get_Bone_Anim_Range(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const char* boneName, int* startFrame, int* endFrame)
		{
#ifdef SP_GAME
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				return qfalse;
			}
			if (G2_Get_Bone_Anim_Range_Index(blist, index, startFrame, endFrame))
			{
				assert(*startFrame >= 0 && *startFrame < ghlInfo->aHeader->numFrames);
				assert(*endFrame > 0 && *endFrame <= ghlInfo->aHeader->numFrames);
				return qtrue;
#else
#ifdef REND2
			model_t* mod_a = (model_t*)ghlInfo->animModel;
			int			index = G2_Find_Bone(mod_a, blist, boneName);
#else
			const model_t* mod_a = const_cast<model_t*>(ghlInfo->animModel);
			const int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif

			// did we find it?
			if (index != -1)
			{
				// are we an animating bone?
				if (blist[index].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
				{
					*startFrame = blist[index].startFrame;
					*endFrame = blist[index].endFrame;
					return qtrue;
				}
#endif
			}
			return qfalse;
			}

#if !defined(SP_GAME) || defined(REND2)
		// given a model, bonelist and bonename, return the current frame, startframe and endframe of the current animation
		// NOTE if we aren't running an animation, then qfalse is returned
		void G2_TimingModel(boneInfo_t & bone, const int currentTime, const int numFramesInFile, int& currentFrame, int& newFrame, float& lerp);
#endif

#ifdef SP_GAME
		// given a model, bonelist and bonename, return the current frame, startframe and endframe of the current animation
		// NOTE if we aren't running an animation, then qfalse is returned
		qboolean G2_Get_Bone_Anim_Index(boneInfo_v & blist, const int index, const int currentTime, float* retcurrent_frame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed, const int numFrames)
		{
#else
		qboolean G2_Get_Bone_Anim_Index(boneInfo_v & blist, const int index, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed, qhandle_t * modelList, const int numFrames)
		{
#endif
#if defined(SP_GAME) || !defined(REND2)
			// did we find it?
			if (index >= 0 && !(index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1))
			{
#else
			if ((index >= 0) && !((index >= (int)blist.size()) || (blist[index].boneNumber == -1)))
			{
#endif
				// are we an animating bone?
				if (blist[index].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
				{
#ifdef SP_GAME
					int currentFrame = 0, newFrame = 0;
					float lerp = 0.0f;
					G2_TimingModel(blist[index], currentTime, numFrames, currentFrame, newFrame, lerp);

					if (retcurrent_frame)
					{
						*retcurrent_frame = static_cast<float>(currentFrame) + lerp;
					}
					if (startFrame)
					{
						*startFrame = blist[index].startFrame;
					}
					if (endFrame)
					{
						*endFrame = blist[index].endFrame;
					}
					if (flags)
					{
						*flags = blist[index].flags;
					}
					if (retAnimSpeed)
					{
						*retAnimSpeed = blist[index].animSpeed;
					}
					return qtrue;
				}
			}
			if (startFrame)
			{
				*startFrame = 0;
			}
			if (endFrame)
			{
				*endFrame = 1;
			}
			if (retcurrent_frame)
			{
				*retcurrent_frame = 0.0f;
			}
			if (flags)
			{
				*flags = 0;
			}
			if (retAnimSpeed)
			{
				*retAnimSpeed = 0.0f;
			}
#else
					int retcurrent_frame = 0, newFrame = 0;
					float lerp = 0.0f;
					G2_TimingModel(blist[index], currentTime, numFrames, retcurrent_frame, newFrame, lerp);

#ifdef REND2
					* currentFrame = float(retcurrent_frame) + lerp;
#else
					* currentFrame = static_cast<float>(retcurrent_frame) + lerp;
#endif
					* startFrame = blist[index].startFrame;
					*endFrame = blist[index].endFrame;
					*flags = blist[index].flags;
					*retAnimSpeed = blist[index].animSpeed;
					return qtrue;
			}
		}
			*startFrame = 0;
			*endFrame = 1;
			*currentFrame = 0.0f;
			*flags = 0;
			*retAnimSpeed = 0.0f;
#endif
			return qfalse;
		}

		// given a model, bonelist and bonename, return the current frame, startframe and endframe of the current animation
		// NOTE if we aren't running an animation, then qfalse is returned
#ifdef SP_GAME
		qboolean G2_Get_Bone_Anim(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed)
		{
#else
		qboolean G2_Get_Bone_Anim(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed, qhandle_t * modelList, int modelIndex)
		{
#endif
#ifdef REND2
			model_t* mod_a = (model_t*)ghlInfo->animModel;
#elif !defined(SP_GAME)
			const model_t* mod_a = const_cast<model_t*>(ghlInfo->animModel);
#endif
#if !defined(SP_GAME) || defined(REND2)
			int index = G2_Find_Bone(mod_a, blist, boneName);

			if (index == -1)
			{
				index = G2_Add_Bone(mod_a, blist, boneName);

				if (index == -1)
				{
					return qfalse;
				}
#else
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				return qfalse;
#endif
#ifdef SP_GAME
			}

			assert(ghlInfo->aHeader);
			if (G2_Get_Bone_Anim_Index(blist, index, currentTime, currentFrame, startFrame, endFrame, flags, retAnimSpeed,
				ghlInfo->aHeader->numFrames))
			{
#else
			}

			assert(ghlInfo->aHeader);

			if (G2_Get_Bone_Anim_Index(blist, index, currentTime, currentFrame, startFrame, endFrame, flags, retAnimSpeed, modelList, ghlInfo->aHeader->numFrames))
			{
#endif
				assert(*startFrame >= 0 && *startFrame < ghlInfo->aHeader->numFrames);
				assert(*endFrame > 0 && *endFrame <= ghlInfo->aHeader->numFrames);
#ifndef REND2
				assert(*currentFrame >= 0.0f && static_cast<int>(*currentFrame) < ghlInfo->aHeader->numFrames);
#else
				assert(*currentFrame >= 0.0f && ((int)(*currentFrame)) < ghlInfo->aHeader->numFrames);
#endif
				return qtrue;
			}
			return qfalse;
			}

#ifdef SP_GAME
		// given a model, bonelist and bonename, lets pause an anim if it's playing.
		qboolean G2_Pause_Bone_Anim_Index(boneInfo_v & blist, const int boneIndex, const int currentTime, const int numFrames)
		{
			if (boneIndex >= 0 && boneIndex < static_cast<int>(blist.size()))
			{
				// are we pausing or un pausing?
				if (blist[boneIndex].pauseTime)
				{
					int startFrame = 0, endFrame = 0, flags = 0;
					float currentFrame = 0.0f, animSpeed = 0.0f;

					// figure out what frame we are on now
					if (G2_Get_Bone_Anim_Index(blist, boneIndex, blist[boneIndex].pauseTime, &currentFrame, &startFrame,
						&endFrame, &flags, &animSpeed, numFrames))
					{
						// reset start time so we are actually on this frame right now
						G2_Set_Bone_Anim_Index(blist, boneIndex, startFrame, endFrame, flags, animSpeed, currentTime,
							currentFrame, 0, numFrames);
						// no pausing anymore
						blist[boneIndex].pauseTime = 0;
					}
					else
					{
						return qfalse;
					}
				}
				// ahh, just pausing, the easy bit
				else
				{
					blist[boneIndex].pauseTime = currentTime;
				}

				return qtrue;
			}
			assert(0);
			return qfalse;
		}
#endif

		// given a model, bonelist and bonename, lets pause an anim if it's playing.
		qboolean G2_Pause_Bone_Anim(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName, const int currentTime)
		{
#if defined(SP_GAME) && !defined(REND2)
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
			if (index == -1)
			{
				return qfalse;
			}

			return G2_Pause_Bone_Anim_Index(blist, index, currentTime, ghlInfo->aHeader->numFrames);
#else
#ifdef REND2
			model_t* mod_a = (model_t*)ghlInfo->animModel;
			int index = G2_Find_Bone(mod_a, blist, boneName);
#else
			const model_t* mod_a = const_cast<model_t*>(ghlInfo->animModel);

			const int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif

			// did we find it?
			if (index != -1)
			{
#ifdef SP_GAME
				return (G2_Pause_Bone_Anim_Index(blist, index, currentTime, ghlInfo->aHeader->numFrames));
			}
			return qfalse;
#else
				// are we pausing or un pausing?
				if (blist[index].pauseTime)
				{
					int		startFrame = 0, endFrame = 0, flags = 0;
#ifdef REND2
					float	currentFrame = 0.0f, animSpeed = 0.0f;
#else
					float	currentFrame = 0.0f, animSpeed = 1.0f;
#endif

					// figure out what frame we are on now
					G2_Get_Bone_Anim(ghlInfo, blist, boneName, blist[index].pauseTime, &currentFrame, &startFrame, &endFrame, &flags, &animSpeed, NULL, 0);
					// reset start time so we are actually on this frame right now
					G2_Set_Bone_Anim(ghlInfo, blist, boneName, startFrame, endFrame, flags, animSpeed, currentTime, currentFrame, 0);
					// no pausing anymore
					blist[index].pauseTime = 0;
				}
				// ahh, just pausing, the easy bit
				else
				{
					blist[index].pauseTime = currentTime;
				}

				return qtrue;
		}
			assert(0);

			return qfalse;
#endif
#endif
		}

#ifdef SP_GAME
		qboolean G2_IsPaused(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const char* boneName)
		{
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
#else
		qboolean	G2_IsPaused(const char* ghlInfo, const boneInfo_v & blist, const char* boneName)
		{
#ifdef REND2
			model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			model_t* mod_a = R_GetModelByHandle(mod_m->data.glm->header->animIndex);
			int			index = G2_Find_Bone(mod_a, blist, boneName);
#else
			const model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			const model_t* mod_a = R_GetModelByHandle(mod_m->mdxm->animIndex);
			const int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif
#endif

			// did we find it?
			if (index != -1)
			{
				// are we paused?
				if (blist[index].pauseTime)
				{
					// yup. paused.
					return qtrue;
				}
				return qfalse;
			}

			return qfalse;
		}

		// given a model, bonelist and bonename, lets stop an anim if it's playing.
		qboolean G2_Stop_Bone_Anim_Index(boneInfo_v & blist, const int index)
		{
#ifdef REND2
			if ((index >= (int)blist.size()) || (blist[index].boneNumber == -1))
			{
#ifndef SP_GAME
				// we are attempting to set a bone override that doesn't exist
				assert(0);
#endif
#else
#ifdef SP_GAME
			if (index < 0 || index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
#else
			if (index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
				// we are attempting to set a bone override that doesn't exist
				assert(0);
#endif
#endif
				// we are attempting to set a bone override that doesn't exist
				return qfalse;
			}

			blist[index].flags &= ~(BONE_ANIM_TOTAL);
			// try and remove this bone if we can
			return G2_Remove_Bone_Index(blist, index);
			}

		// given a model, bonelist and bonename, lets stop an anim if it's playing.
#ifdef SP_GAME
		qboolean G2_Stop_Bone_Anim(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName)
		{
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
#else
		qboolean G2_Stop_Bone_Anim(const char* ghlInfo, boneInfo_v & blist, const char* boneName)
		{
#ifdef REND2
			model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			model_t* mod_a = R_GetModelByHandle(mod_m->data.glm->header->animIndex);
			int			index = G2_Find_Bone(mod_a, blist, boneName);
#else
			const model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			const model_t* mod_a = R_GetModelByHandle(mod_m->mdxm->animIndex);
			const int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif
#endif

			// did we find it?
			if (index != -1)
			{
				blist[index].flags &= ~(BONE_ANIM_TOTAL);
				// try and remove this bone if we can
				return G2_Remove_Bone_Index(blist, index);
			}
			assert(0);
			return qfalse;
		}

		// given a model, bonelist and bonename, lets stop an anim if it's playing.
		qboolean G2_Stop_Bone_Angles_Index(boneInfo_v & blist, const int index)
		{
#ifdef REND2
			if ((index >= (int)blist.size()) || (blist[index].boneNumber == -1))
			{
#else
			if (index >= static_cast<int>(blist.size()) || blist[index].boneNumber == -1)
			{
#endif
				// we are attempting to set a bone override that doesn't exist
				assert(0);
				return qfalse;
			}
			blist[index].flags &= ~(BONE_ANGLES_TOTAL);
			// try and remove this bone if we can
			return G2_Remove_Bone_Index(blist, index);
			}

		// given a model, bonelist and bonename, lets stop an anim if it's playing.
#ifdef SP_GAME
		qboolean G2_Stop_Bone_Angles(const CGhoul2Info * ghlInfo, boneInfo_v & blist, const char* boneName)
		{
			const int index = G2_Find_Bone(ghlInfo, blist, boneName);
#else
		qboolean G2_Stop_Bone_Angles(const char* ghlInfo, boneInfo_v & blist, const char* boneName)
		{
#ifdef REND2
			model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			model_t* mod_a = R_GetModelByHandle(mod_m->data.glm->header->animIndex);
			int			index = G2_Find_Bone(mod_a, blist, boneName);
#else
			const model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghlInfo));
			const model_t* mod_a = R_GetModelByHandle(mod_m->mdxm->animIndex);
			const int			index = G2_Find_Bone(mod_a, blist, boneName);
#endif
#endif

			// did we find it?
			if (index != -1)
			{
				blist[index].flags &= ~(BONE_ANGLES_TOTAL);
				// try and remove this bone if we can
				return G2_Remove_Bone_Index(blist, index);
			}
			assert(0);
			return qfalse;
		}

#ifdef SP_GAME
#ifdef REND2
		// actually walk the bone list and update each and every bone if we have ended an animation for them.
		void G2_Animate_Bone_List(CGhoul2Info_v & ghoul2, const int currentTime, const int index, CRagDollUpdateParams * params)
		{
			bool anyRagDoll = false;
			bool any_ik = false;
			for (size_t i = 0; i < ghoul2[index].mBlist.size(); i++)
			{
				if (ghoul2[index].mBlist[i].boneNumber != -1)
				{
					if (ghoul2[index].mBlist[i].flags & BONE_ANGLES_RAGDOLL)
					{
						if (ghoul2[index].mBlist[i].RagFlags & RAG_PCJ_IK_CONTROLLED)
						{
							any_ik = true;
						}
						anyRagDoll = true;

						if (any_ik && anyRagDoll)
						{
							break;
						}
					}
				}
			}
			if (!index && params)
			{
				if (any_ik)
				{
					//we use ragdoll params so we know what our current position, etc. is.
					G2_DoIK(ghoul2, 0, params);
				}
				else
				{
					G2_RagDoll(ghoul2, 0, params, currentTime);
				}
			}
		}

		//rww - RAGDOLL_BEGIN
		/*

		  rag stuff

		*/
		static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, int frameNum, const vec3_t currentOrg, bool LimitAngles, CRagDollUpdateParams * params = nullptr);
#else
		//rww - RAGDOLL_BEGIN
		/*

		  rag stuff

		*/
		static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, bool limitAngles, CRagDollUpdateParams * params = nullptr);
#endif
#else
		// actually walk the bone list and update each and every bone if we have ended an animation for them.
		void G2_Animate_Bone_List(CGhoul2Info_v & ghoul2, const int currentTime, const int index)
		{
			boneInfo_v& blist = ghoul2[index].mBlist;

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// we we a valid bone override?
				if (blist[i].boneNumber != -1)
				{
					// are we animating?
					if (blist[i].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
					{
#ifndef REND2
						// yes - add in animation speed to current frame
						const float	animSpeed = blist[i].animSpeed;
						const float	endFrame = static_cast<float>(blist[i].endFrame);
#else
						float	animSpeed = blist[i].animSpeed;
						float	endFrame = (float)blist[i].endFrame;
#endif
						float	any_ik = (currentTime - blist[i].startTime) / 50.0f;
						// are we a paused anim?
						if (blist[i].pauseTime)
						{
							any_ik = (blist[i].pauseTime - blist[i].startTime) / 50.0f;
						}
						if (any_ik < 0.0f)
						{
							any_ik = 0.0f;
						}
#ifndef REND2
						float	new_frame_g = blist[i].startFrame + any_ik * animSpeed;

						const int		params = endFrame - blist[i].startFrame;
						// we are supposed to be animating right?
						if (params)
						{
							// did we run off the end?
							if (animSpeed > 0.0f && new_frame_g > endFrame - 1 ||
								animSpeed < 0.0f && new_frame_g < endFrame + 1)
							{
#else
						float	new_frame_g = blist[i].startFrame + (any_ik * animSpeed);

						int		params = endFrame - blist[i].startFrame;
						// we are supposed to be animating right?
						if (params)
						{
							// did we run off the end?
							if (((animSpeed > 0.0f) && (new_frame_g > endFrame - 1)) ||
								((animSpeed < 0.0f) && (new_frame_g < endFrame + 1)))
							{
#endif
								// yep - decide what to do
								if (blist[i].flags & BONE_ANIM_OVERRIDE_LOOP)
								{
									// get our new animation frame back within the bounds of the animation set
									if (animSpeed < 0.0f)
									{
										if (new_frame_g <= endFrame + 1)
										{
											new_frame_g = endFrame + fmod(new_frame_g - endFrame, params) - params;
										}
									}
									else
									{
										if (new_frame_g >= endFrame)
										{
											new_frame_g = endFrame + fmod(new_frame_g - endFrame, params) - params;
										}
									}
#ifdef REND2
									// figure out new start time
									float frame_time = new_frame_g - blist[i].startFrame;
									blist[i].startTime = currentTime - (int)((frame_time / animSpeed) * 50.0f);
#else
									const float frame_time = new_frame_g - blist[i].startFrame;
									blist[i].startTime = currentTime - static_cast<int>(frame_time / animSpeed * 50.0f);
#endif
									if (blist[i].startTime > currentTime)
									{
										blist[i].startTime = currentTime;
									}
									assert(blist[i].startTime <= currentTime);
									blist[i].lastTime = blist[i].startTime;
								}
								else
								{
									if ((blist[i].flags & BONE_ANIM_OVERRIDE_FREEZE) != BONE_ANIM_OVERRIDE_FREEZE)
									{
#ifdef REND2
										G2_Stop_Bone_Index(blist, i, (BONE_ANIM_TOTAL));
									}
								}
							}
						}
							}
						}
					}
				}
		static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, int frameNum, const vec3_t currentOrg, bool LimitAngles, CRagDollUpdateParams * params = NULL);
#else
										// nope, just stop it. And remove the bone if possible
										G2_Stop_Bone_Index(blist, i, BONE_ANIM_TOTAL);
			}
		}
		}
		}
		}
			}
		}
		}

		//rww - RAGDOLL_BEGIN
		/*

		  rag stuff

		*/
		static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, bool limitAngles, const CRagDollUpdateParams * params = nullptr);
#endif
#endif
		static void G2_RagDollCurrentPosition(CGhoul2Info_v & ghoul2_v, const int g2_index, const int frameNum, const vec3_t angles, const vec3_t position, const vec3_t scale);
#ifndef REND2
		static bool G2_RagDollSettlePositionNumeroTrois(CGhoul2Info_v & ghoul2_v, CRagDollUpdateParams * params, int curTime);
#else
		static bool G2_RagDollSettlePositionNumeroTrois(CGhoul2Info_v & ghoul2_v, const vec3_t currentOrg, CRagDollUpdateParams * params, int curTime);
#endif
		static bool G2_RagDollSetup(CGhoul2Info & ghoul2, int frameNum, bool resetOrigin, const vec3_t origin, bool anyRendered);
#ifdef SP_GAME
		void G2_GetBoneBasepose(const CGhoul2Info & ghoul2, const int bone_num, mdxaBone_t * &retBasepose, mdxaBone_t * &retBaseposeInv);
		int G2_GetBoneDependents(CGhoul2Info & ghoul2, const int bone_num, int* tempDependents, int maxDep);
		void G2_GetBoneMatrixLow(const CGhoul2Info & ghoul2, const int bone_num, const vec3_t scale, mdxaBone_t & retMatrix, mdxaBone_t * &retBasepose, mdxaBone_t * &retBaseposeInv);
		bool G2_WasBoneRendered(const CGhoul2Info & ghoul2, const int bone_num);
#else
		void G2_GetBoneBasepose(const CGhoul2Info & ghoul2, const int boneNum, mdxaBone_t * &retBasepose, mdxaBone_t * &retBaseposeInv);
		int G2_GetBoneDependents(CGhoul2Info & ghoul2, const int boneNum, int* tempDependents, int maxDep);
		void G2_GetBoneMatrixLow(const CGhoul2Info & ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t & retMatrix, mdxaBone_t * &retBasepose, mdxaBone_t * &retBaseposeInv);
		bool G2_WasBoneRendered(const CGhoul2Info & ghoul2, const int boneNum);
#endif

#define MAX_BONES_RAG (256)

		struct SRagEffector
		{
			vec3_t currentOrigin;
			vec3_t desiredDirection;
			vec3_t desiredOrigin;
			float radius;
			float weight;
		};

#ifdef SP_GAME
		// (CONTENTS_THINGBOX, DH 2026-12-11: a body lies on a crate - the box of a solid thing that is no figure is solid to it)
#define RAG_MASK (CONTENTS_SOLID|CONTENTS_TERRAIN|CONTENTS_THINGBOX)//|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN//(/*MASK_SOLID|*/CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN|CONTENTS_BODY)
#else
#define RAG_MASK (CONTENTS_SOLID|CONTENTS_TERRAIN)//|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN//(/*MASK_SOLID|*/CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN|CONTENTS_BODY)
#endif

		extern cvar_t* broadsword;
		extern cvar_t* broadsword_kickorigin;
		extern cvar_t* broadsword_dontstopanim;
		extern cvar_t* broadsword_waitforshot;

		extern cvar_t* broadsword_ragtobase;

		extern cvar_t* broadsword_dircap;

#if !defined(SP_GAME) || !defined(REND2)
#define RAG_PCJ						(0x00001)
#define RAG_PCJ_POST_MULT			(0x00002)	// has the pcj flag as well
#define RAG_PCJ_MODEL_ROOT			(0x00004)	// has the pcj flag as well
#define RAG_PCJ_PELVIS				(0x00008)	// has the pcj flag and POST_MULT as well
#define RAG_EFFECTOR				(0x00100)
#define RAG_WAS_NOT_RENDERED		(0x01000)		// not particularily reliable, more of a hint
#define RAG_WAS_EVER_RENDERED		(0x02000)		// not particularily reliable, more of a hint
#define RAG_BONE_LIGHTWEIGHT		(0x04000)		//used to indicate a bone's velocity treatment
#define RAG_PCJ_IK_CONTROLLED		(0x08000)		//controlled from IK move input
#define RAG_UNSNAPPABLE				(0x10000)		//cannot be broken out of constraints ever

		// thiese flags are on the model and correspond to...
		//#define		GHOUL2_RESERVED_FOR_RAGDOLL 0x0ff0  // these are not defined here for dependecies sake
#define		GHOUL2_RAG_STARTED						0x0010  // we are actually a ragdoll
#define		GHOUL2_RAG_PENDING						0x0100  // got start death anim but not end death anim
#define		GHOUL2_RAG_DONE							0x0200		// got end death anim
#define		GHOUL2_RAG_COLLISION_DURING_DEATH		0x0400		// ever have gotten a collision (da) event
#define		GHOUL2_RAG_COLLISION_SLIDE				0x0800		// ever have gotten a collision (slide) event
#define		GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled

#ifdef SP_GAME
#define flrand	Q_flrand
#endif
#endif

		static mdxaBone_t* ragBasepose[MAX_BONES_RAG];
		static mdxaBone_t* ragBaseposeInv[MAX_BONES_RAG];
		static mdxaBone_t ragBones[MAX_BONES_RAG];
		static SRagEffector ragEffectors[MAX_BONES_RAG];
		static boneInfo_t* ragBoneData[MAX_BONES_RAG];
		static int tempDependents[MAX_BONES_RAG];
		static int ragBlistIndex[MAX_BONES_RAG];
		static int numRags;
		static vec3_t ragBoneMins;
		static vec3_t ragBoneMaxs;
		static vec3_t ragBoneCM;
		static bool haveDesiredPelvisOffset = false;
		static vec3_t desiredPelvisOffset; // this is for the root
		static float ragOriginChange = 0.0f;
		static vec3_t ragOriginChangeDir;
		//debug
		//static vec3_t			handPos={0,0,0};
		//static vec3_t			handPos2={0,0,0};

		enum ERagState
		{
			ERS_DYNAMIC,
			ERS_SETTLING,
			ERS_SETTLED
		};

		static int ragState;

#if defined(SP_GAME) && !defined(REND2)
		static std::vector<boneInfo_t*>* rag = nullptr; // once we get the dependents precomputed this can be local
#else
		static std::vector<boneInfo_t*>		rag;  // once we get the dependents precomputed this can be local
#endif

		static void G2_Generate_MatrixRag(boneInfo_v & blist, const int index)
		{
			boneInfo_t& bone = blist[index]; //.sent;

			memcpy(&bone.matrix, &bone.ragOverrideMatrix, sizeof(mdxaBone_t));
#ifdef _DEBUG
#ifdef REND2
			int i, j;
			for (i = 0; i < 3; i++)
			{
				for (j = 0; j < 4; j++)
				{
#else
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 4; j++)
				{
#endif
					assert(!Q_isnan(bone.matrix.matrix[i][j]));
				}
			}
#endif// _DEBUG
			memcpy(&blist[index].newMatrix, &bone.matrix, sizeof(mdxaBone_t));
				}

		int G2_Find_Bone_Rag(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const char* boneName)
		{
#ifndef REND2
			const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
#else
			mdxaSkel_t* skel = nullptr;
			mdxaSkelOffsets_t* offsets = nullptr;

			offsets = (mdxaSkelOffsets_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
			skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[0]);
#endif

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// if this bone entry has no info in it, bounce over it
				if (blist[i].boneNumber == -1)
				{
					continue;
				}

#ifndef REND2
				// figure out what skeletal info structure this bone entry is looking at
				const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#else
				skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);
#endif

				// if name is the same, we found it
				if (!Q_stricmp(skel->name, boneName))
				{
					return i;
				}
			}
			// didn't find it
			return -1;
		}

#ifndef REND2
		static int G2_Set_Bone_Rag(boneInfo_v & blist, const char* boneName, const CGhoul2Info & ghoul2, const vec3_t scale, const vec3_t origin)
		{
#else
		static int G2_Set_Bone_Rag(const mdxaHeader_t * mod_a, boneInfo_v & blist, const char* boneName, CGhoul2Info & ghoul2, const vec3_t scale, const vec3_t origin)
		{
#endif
			// do not change the state of the skeleton here
			int index = G2_Find_Bone_Rag(&ghoul2, blist, boneName);

			if (index == -1)
			{
				index = G2_Add_Bone(ghoul2.animModel, blist, boneName);
			}

			if (index != -1)
			{
				boneInfo_t& bone = blist[index];
				VectorCopy(origin, bone.extraVec1);

				G2_GetBoneMatrixLow(ghoul2, bone.boneNumber, scale, bone.originalTrueBoneMatrix, bone.basepose,
					bone.baseposeInv);
				assert(!Q_isnan(bone.originalTrueBoneMatrix.matrix[1][1]));
				assert(!Q_isnan(bone.originalTrueBoneMatrix.matrix[1][3]));
				bone.originalOrigin[0] = bone.originalTrueBoneMatrix.matrix[0][3];
				bone.originalOrigin[1] = bone.originalTrueBoneMatrix.matrix[1][3];
				bone.originalOrigin[2] = bone.originalTrueBoneMatrix.matrix[2][3];
			}
			return index;
		}

#ifndef REND2
		static int G2_Set_Bone_Angles_Rag(const CGhoul2Info & ghoul2, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr, const int blend_time = 500)
		{
#elif defined(SP_GAME)
		static int G2_Set_Bone_Angles_Rag(CGhoul2Info & ghoul2, const mdxaHeader_t * mod_a, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr, const int blend_time = 500)
		{
#else
		static int G2_Set_Bone_Angles_Rag(CGhoul2Info & ghoul2, const mdxaHeader_t * mod_a, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr, const int blendTime = 500)
		{
#endif
			int index = G2_Find_Bone_Rag(&ghoul2, blist, boneName);

			if (index == -1)
			{
				index = G2_Add_Bone(ghoul2.animModel, blist, boneName);
			}
			if (index != -1)
			{
				boneInfo_t& bone = blist[index];
				bone.flags &= ~(BONE_ANGLES_TOTAL);
				bone.flags |= BONE_ANGLES_RAGDOLL;
				if (flags & RAG_PCJ)
				{
					if (flags & RAG_PCJ_POST_MULT)
					{
						bone.flags |= BONE_ANGLES_POSTMULT;
					}
					else if (flags & RAG_PCJ_MODEL_ROOT)
					{
						bone.flags |= BONE_ANGLES_PREMULT;
					}
					else
					{
						assert(!"Invalid RAG PCJ\n");
					}
				}
				bone.ragStartTime = G2API_GetTime(0);
				bone.boneBlendStart = bone.ragStartTime;
#if defined(SP_GAME) || !defined(REND2)
				bone.boneBlendTime = blend_time;
#else
				bone.boneBlendTime = blendTime;
#endif
				bone.radius = radius;
				bone.weight = 1.0f;

				//init the others to valid values
				bone.epGravFactor = 0;
				VectorClear(bone.epVelocity);
				bone.solidCount = 0;
				bone.physicsSettled = false;
				bone.snapped = false;

				bone.parentBoneIndex = -1;

				bone.offsetRotation = 0.0f;

				bone.overGradSpeed = 0.0f;
				VectorClear(bone.overGoalSpot);
				bone.hasOverGoal = false;
				bone.hasAnimFrameMatrix = -1;

				//		bone.weight=pow(radius,1.7f); //cubed was too harsh
				//		bone.weight=radius*radius*radius;
				if (angleMin && angleMax)
				{
					VectorCopy(angleMin, bone.minAngles);
					VectorCopy(angleMax, bone.maxAngles);
				}
				else
				{
					VectorCopy(bone.currentAngles, bone.minAngles); // I guess this isn't a rag pcj then
					VectorCopy(bone.currentAngles, bone.maxAngles);
				}
				if (!bone.lastTimeUpdated)
				{
					static mdxaBone_t id =
					{
						{
							{ 1.0f, 0.0f, 0.0f, 0.0f },
							{ 0.0f, 1.0f, 0.0f, 0.0f },
							{ 0.0f, 0.0f, 1.0f, 0.0f }
						}
					};
					memcpy(&bone.ragOverrideMatrix, &id, sizeof(mdxaBone_t));
					VectorClear(bone.anglesOffset);
					VectorClear(bone.positionOffset);
					VectorClear(bone.velocityEffector); // this is actually a velocity now
					VectorClear(bone.velocityRoot); // this is actually a velocity now
					VectorClear(bone.lastPosition);
					VectorClear(bone.lastShotDir);
					bone.lastContents = 0;
					// if this is non-zero, we are in a dynamic state
					bone.firstCollisionTime = bone.ragStartTime;
					// if this is non-zero, we are in a settling state
					bone.restTime = 0;
					// if they are both zero, we are in a settled state

					bone.firstTime = 0;

					bone.RagFlags = flags;
					bone.DependentRagIndexMask = 0;

					G2_Generate_MatrixRag(blist, index); // set everything to th id

					{
#ifdef REND2
						if (
							(flags & RAG_PCJ_MODEL_ROOT) ||
							(flags & RAG_PCJ_PELVIS) ||
							!(flags & RAG_PCJ))
						{
							VectorClear(bone.currentAngles);
						}
						else
						{
							int k = 0;
							for (k = 0; k < 3; k++)
							{
#else
						if (
							flags & RAG_PCJ_MODEL_ROOT ||
							flags & RAG_PCJ_PELVIS ||
							!(flags & RAG_PCJ))
						{
							VectorClear(bone.currentAngles);
						}
						else
						{
							for (int k = 0; k < 3; k++)
							{
#endif
								float scalar = flrand(-1.0f, 1.0f);
								scalar *= flrand(-1.0f, 1.0f) * flrand(-1.0f, 1.0f);
								// this is a heavily central distribution
								// center it on .5 (and make it small)
								scalar *= 0.5f;
								scalar += 0.5f;

								bone.currentAngles[k] = (bone.minAngles[k] - bone.maxAngles[k]) * scalar + bone.maxAngles[k];
							}
						}
							}
					VectorCopy(bone.currentAngles, bone.lastAngles);
						}
					}
			return index;
				}

		class CRagDollParams;
#ifndef REND2
		const mdxaHeader_t* G2_GetModA(const CGhoul2Info & ghoul2);
#else
		const mdxaHeader_t* G2_GetModA(CGhoul2Info & ghoul2); // as the shared rend2 (2026-11-05)
#endif

		static void G2_RagDollMatchPosition()
		{
			haveDesiredPelvisOffset = false;
#ifndef REND2
			for (int i = 0; i < numRags; i++)
			{
#else
			int i = 0;
			for (i = 0; i < numRags; i++)
			{
#endif
				boneInfo_t& bone = *ragBoneData[i];
				SRagEffector& e = ragEffectors[i];

				vec3_t& desired_pos = e.desiredOrigin; // we will save this

#ifdef REND2
				if (0 && (bone.RagFlags & RAG_PCJ_PELVIS))
				{
					// just move to quake origin
					VectorCopy(bone.originalOrigin, desired_pos);
					VectorSubtract(desired_pos, e.currentOrigin, desiredPelvisOffset); // last arg is dest
					haveDesiredPelvisOffset = true;
					VectorCopy(e.currentOrigin, bone.lastPosition); // last arg is dest
					continue;
				}
#endif

				if (!(bone.RagFlags & RAG_EFFECTOR))
				{
					continue;
				}
				VectorCopy(bone.originalOrigin, desired_pos);
				VectorSubtract(desired_pos, e.currentOrigin, e.desiredDirection);
				VectorCopy(e.currentOrigin, bone.lastPosition); // last arg is dest
			}
			}

#if defined(SP_GAME) && !defined(REND2)
		static qboolean G2_Set_Bone_Anim_No_BS(const CGhoul2Info & ghoul2, const mdxaHeader_t * mod, boneInfo_v & blist, const char* boneName, const int argStartFrame, const int argEndFrame, const int flags, const float animSpeed)
		{
#elif defined(SP_GAME)
		static qboolean G2_Set_Bone_Anim_No_BS(const CGhoul2Info & ghoul2, const mdxaHeader_t * mod, boneInfo_v & blist, const char* boneName, const int argStartFrame, const int argEndFrame, const int flags, const float animSpeed, const int currentTime, const float set_frame, const int blend_time, const int creationID, bool resetBonemap = true)
		{
#elif !defined(DEDICATED) && !defined(REND2)
		static qboolean G2_Set_Bone_Anim_No_BS(const CGhoul2Info & ghoul2, boneInfo_v & blist, const char* boneName, const int argStartFrame, const int argEndFrame, const int flags, const float animSpeed)
		{
#elif defined(DEDICATED)
		static qboolean G2_Set_Bone_Anim_No_BS(const CGhoul2Info & ghoul2, boneInfo_v & blist, const char* boneName, const int arg_startFrame, const int arg_endFrame, const int flags, const float animSpeed)
		{
#else
		static qboolean G2_Set_Bone_Anim_No_BS(CGhoul2Info & ghoul2, const mdxaHeader_t * mod, boneInfo_v & blist, const char* boneName, const int argStartFrame, const int argEndFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime, const int creationID, bool resetBonemap = true)
		{
#endif
			int index = G2_Find_Bone_Rag(&ghoul2, blist, boneName);
			int modFlags = flags;

#ifdef DEDICATED
			const int startFrame = arg_startFrame;
			const int endFrame = arg_endFrame;
#elif defined(SP_GAME) || !defined(REND2)
			const int startFrame = argStartFrame;
			const int endFrame = argEndFrame;
#else
			int startFrame = argStartFrame;
			int endFrame = argEndFrame;
#endif

			if (index != -1)
			{
				blist[index].blendFrame = blist[index].blendLerpFrame = 0;
#ifdef SP_GAME
				blist[index].blend_time = blist[index].blendStart = 0;
#else
				blist[index].blendTime = blist[index].blendStart = 0;
#endif
#ifndef REND2
				modFlags &= ~BONE_ANIM_BLEND;
#else
				modFlags &= ~(BONE_ANIM_BLEND);
#endif

				blist[index].endFrame = endFrame;
				blist[index].startFrame = startFrame;
				blist[index].animSpeed = animSpeed;
				blist[index].pauseTime = 0;
				blist[index].flags &= ~(BONE_ANIM_TOTAL);
				blist[index].flags |= modFlags;

				return qtrue;
			}

			index = G2_Add_Bone(ghoul2.animModel, blist, boneName);

			if (index != -1)
			{
				blist[index].blendFrame = blist[index].blendLerpFrame = 0;
#ifdef REND2
#ifdef SP_GAME
				blist[index].blend_time = 0;
#else
				blist[index].blendTime = 0;
#endif
				modFlags &= ~(BONE_ANIM_BLEND);
#else
#ifdef SP_GAME
				blist[index].blend_time = 0;
				modFlags &= ~BONE_ANIM_BLEND;
#else
				blist[index].blendTime = 0;
				modFlags &= ~BONE_ANIM_BLEND;
#endif
#endif
				blist[index].endFrame = endFrame;
				blist[index].startFrame = startFrame;
				blist[index].animSpeed = animSpeed;
				blist[index].pauseTime = 0;
				blist[index].flags &= ~(BONE_ANIM_TOTAL);
				blist[index].flags |= modFlags;

				return qtrue;
			}

			assert(0);
			return qfalse;
		}

		void G2_ResetRagDoll(CGhoul2Info_v & ghoul2_v)
		{
			int model = 0;

			for (model = 0; model < ghoul2_v.size(); model++)
			{
				if (ghoul2_v[model].mModelindex != -1)
				{
					break;
				}
			}

			if (model == ghoul2_v.size())
			{
				return;
			}

			CGhoul2Info& ghoul2 = ghoul2_v[model];

			if (!(ghoul2.mFlags & GHOUL2_RAG_STARTED))
			{ //no use in doing anything if we aren't ragging
				//no use in doing anything if we aren't ragging
				return;
			}

			boneInfo_v& blist = ghoul2.mBlist;
			//Eh, screw it. Ragdoll does a lot of terrible things to the bones that probably aren't directly reversible, so just reset it all.
			//rwwFIXMEFIXME: I think SP might store bone indecies gameside.. which would make this cause terrible terrible things to happen.
			//If so this needs to be done a better way somehow. Providing SP ever even needs to reset ragdoll, it's only used in MP on respawn.
			G2_Init_Bone_List(blist, ghoul2.aHeader->numBones);
			ghoul2.mFlags &= ~(GHOUL2_RAG_PENDING | GHOUL2_RAG_DONE | GHOUL2_RAG_STARTED);
		}

#ifdef SP_GAME
#ifndef REND2
		//This is just a shell to avoid asserts on the initial position tracing
		class CRagDollInitialUpdateParams : public CRagDollUpdateParams
		{
		public:
			void EffectorCollision(const SRagDollEffectorCollision& data) override
			{}

			void RagDollBegin() override
			{}

			void RagDollSettled() override
			{}

			void Collision() override
			{}

#ifdef _DEBUG
			void DebugLine(vec3_t p1, vec3_t p2, int color, bool bbox) override
			{}
#endif
		};
#endif
#else
		// MovieDuels (port of SJE MP): the bones G2_SetRagDoll animates and constrains (the effector bones are optional). A player
		// model on its own skeleton (creatures, droids, rockettrooper...) may lack some; such a skeleton gets no ragdoll at all (the
		// corpse keeps its death anim) instead of a half set-up one (G2_Set_Bone_Anim_No_BS asserted on the missing bones, and in
		// Release the body stayed upright). This makes the renderer safe against any caller.
		static bool G2_RagDollBonesPresent(const CGhoul2Info & ghoul2)
		{
			static const char* const ragBones[] = {
				"model_root", "pelvis", "Motion", "lower_lumbar", "upper_lumbar", "thoracic", "cranium", "rhumerus", "lhumerus",
				"rradius", "lradius", "rfemurYZ", "lfemurYZ", "rtibia", "ltibia"
			};
			const model_t* mod = ghoul2.animModel;

#ifdef REND2
			if (!mod || !mod->data.gla)
			{
				return false;
			}
			const mdxaHeader_t* mdxa = mod->data.gla;
#else
			if (!mod || !mod->mdxa)
			{
				return false;
			}
			const mdxaHeader_t* mdxa = mod->mdxa;
#endif
			const mdxaSkelOffsets_t* offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(mdxa) + sizeof(mdxaHeader_t));

			for (const char* const boneName : ragBones)
			{
				bool found = false;
				for (int x = 0; x < mdxa->numBones && !found; x++)
				{
					const mdxaSkel_t* skel = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[x]);
					found = !Q_stricmp(skel->name, boneName);
				}
				if (!found)
				{
					return false;
				}
			}
			return true;
		}
#endif

		/*
		====================
		G2_SetRagDoll

		Cleaned and modernized:
		- Removes all asserts
		- Adds debug prints + clamping
		- Preserves behaviour unless invalid data would crash
		- Fixes startFrame/endFrame out-of-range crash
		====================
		*/
		void G2_SetRagDoll(CGhoul2Info_v & ghoul2_v, CRagDollParams * parms)
		{
			if (parms)
			{
#ifdef SP_GAME
				parms->CallRagDollBegin = false;
#else
				parms->CallRagDollBegin = qfalse;
#endif
			}
			if (!broadsword || !broadsword->integer || !parms)
			{
				return;
			}
			int model = 0;
			for (model = 0; model < ghoul2_v.size(); model++)
			{
				if (ghoul2_v[model].mModelindex != -1)
				{
					break;
				}
			}
			if (model == ghoul2_v.size())
			{
				return;
			}
			CGhoul2Info& ghoul2 = ghoul2_v[model];
			const mdxaHeader_t* mod_a = G2_GetModA(ghoul2);
			if (!mod_a)
			{
				return;
			}
#ifdef REND2
			int curTime = G2API_GetTime(0);
#else
			const int curTime = G2API_GetTime(0);
#endif
			boneInfo_v& blist = ghoul2.mBlist;
#ifndef DEDICATED
			int	index = G2_Find_Bone_Rag(&ghoul2, blist, "model_root");
			switch (parms->RagPhase)
			{
			case CRagDollParams::RP_START_DEATH_ANIM:
				ghoul2.mFlags |= GHOUL2_RAG_PENDING;
				return;  /// not doing anything with this yet
#ifdef REND2
				break;
#endif
			case CRagDollParams::RP_END_DEATH_ANIM:
				ghoul2.mFlags |= GHOUL2_RAG_PENDING | GHOUL2_RAG_DONE;
				if (broadsword_waitforshot &&
					broadsword_waitforshot->integer)
				{
					if (broadsword_waitforshot->integer == 2)
					{
						if (!(ghoul2.mFlags & (GHOUL2_RAG_COLLISION_DURING_DEATH | GHOUL2_RAG_COLLISION_SLIDE)))
						{
							//nothing was encountered, lets just wait for the first shot
							return; // we ain't starting yet
						}
					}
					else
					{
						return; // we ain't starting yet
					}
				}
				break;
			case CRagDollParams::RP_DEATH_COLLISION:
				if (parms->collisionType)
				{
					ghoul2.mFlags |= GHOUL2_RAG_COLLISION_SLIDE;
				}
				else
				{
					ghoul2.mFlags |= GHOUL2_RAG_COLLISION_DURING_DEATH;
				}
				if (broadsword_dontstopanim && broadsword_waitforshot &&
					(broadsword_dontstopanim->integer || broadsword_waitforshot->integer)
					)
				{
					if (!(ghoul2.mFlags & GHOUL2_RAG_DONE))
					{
						return; // we ain't starting yet
					}
				}
				break;
			case CRagDollParams::RP_CORPSE_SHOT:
				if (broadsword_kickorigin &&
					broadsword_kickorigin->integer)
				{
					if (index >= 0 && index < static_cast<int>(blist.size()))
					{
#if defined(SP_GAME) && !defined(REND2)
						const boneInfo_t& bone = blist[index];
#else
						boneInfo_t& bone = blist[index];
#endif
						if (bone.boneNumber >= 0)
						{
							if (bone.flags & BONE_ANGLES_RAGDOLL)
							{
								//
							}
						}
					}
				}
				break;
			case CRagDollParams::RP_GET_PELVIS_OFFSET:
				if (parms->RagPhase == CRagDollParams::RP_GET_PELVIS_OFFSET)
				{
					VectorClear(parms->pelvisAnglesOffset);
					VectorClear(parms->pelvisPositionOffset);
				}
				// intentional lack of a break
				[[fallthrough]];
			case CRagDollParams::RP_SET_PELVIS_OFFSET:
				if (index >= 0 && index < static_cast<int>(blist.size()))
				{
					boneInfo_t& bone = blist[index];
					if (bone.boneNumber >= 0)
					{
						if (bone.flags & BONE_ANGLES_RAGDOLL)
						{
							if (parms->RagPhase == CRagDollParams::RP_GET_PELVIS_OFFSET)
							{
								VectorCopy(bone.anglesOffset, parms->pelvisAnglesOffset);
								VectorCopy(bone.positionOffset, parms->pelvisPositionOffset);
							}
							else
							{
								VectorCopy(parms->pelvisAnglesOffset, bone.anglesOffset);
								VectorCopy(parms->pelvisPositionOffset, bone.positionOffset);
							}
						}
					}
				}
				return;
#ifdef REND2
				break;
#endif
			case CRagDollParams::RP_DISABLE_EFFECTORS:
			{
				// DH 2026-11-30: the collision points (effectors) named in effectorsToTurnOff are effectors no more. The game names
				// those of limbs that have been cut off: they are not drawn any more, but the body still lay on them and caught on
				// things with them. (Raven left this case empty.) The bone stays in the ragdoll - its joint keeps its angles.
				static const struct
				{
					int flag;
					const char* bone;
				} effector_names[] = {
					{ CRagDollParams::RE_MODEL_ROOT, "model_root" },{ CRagDollParams::RE_PELVIS, "pelvis" },
					{ CRagDollParams::RE_LOWER_LUMBAR, "lower_lumbar" },{ CRagDollParams::RE_UPPER_LUMBAR, "upper_lumbar" },
					{ CRagDollParams::RE_THORACIC, "thoracic" },{ CRagDollParams::RE_CRANIUM, "cranium" },
					{ CRagDollParams::RE_RHUMEROUS, "rhumerus" },{ CRagDollParams::RE_LHUMEROUS, "lhumerus" },
					{ CRagDollParams::RE_RRADIUS, "rradius" },{ CRagDollParams::RE_LRADIUS, "lradius" },
					{ CRagDollParams::RE_RFEMURYZ, "rfemurYZ" },{ CRagDollParams::RE_LFEMURYZ, "lfemurYZ" },
					{ CRagDollParams::RE_RTIBIA, "rtibia" },{ CRagDollParams::RE_LTIBIA, "ltibia" },
					{ CRagDollParams::RE_RHAND, "rhand" },{ CRagDollParams::RE_LHAND, "lhand" },
					{ CRagDollParams::RE_RTARSAL, "rtarsal" },{ CRagDollParams::RE_LTARSAL, "ltarsal" },
					{ CRagDollParams::RE_RTALUS, "rtalus" },{ CRagDollParams::RE_LTALUS, "ltalus" },
					{ CRagDollParams::RE_RRADIUSX, "rradiusX" },{ CRagDollParams::RE_LRADIUSX, "lradiusX" },
					{ CRagDollParams::RE_RFEMURX, "rfemurX" },{ CRagDollParams::RE_LFEMURX, "lfemurX" },
					{ CRagDollParams::RE_CEYEBROW, "ceyebrow" }
				};
				const auto skel_offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(mod_a) + sizeof(mdxaHeader_t));
				for (auto& rag_bone : blist)
				{
					if (rag_bone.boneNumber < 0 || rag_bone.boneNumber >= mod_a->numBones || !(rag_bone.flags & BONE_ANGLES_RAGDOLL)
						|| !(rag_bone.RagFlags & RAG_EFFECTOR))
					{
						continue;
					}
					const auto skel_bone = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(mod_a) + sizeof(mdxaHeader_t)
						+ skel_offsets->offsets[rag_bone.boneNumber]);
					for (const auto& name : effector_names)
					{
						if ((static_cast<int>(parms->effectorsToTurnOff) & name.flag) && Q_stricmp(skel_bone->name, name.bone) == 0)
						{
							rag_bone.RagFlags &= ~RAG_EFFECTOR;
							break;
						}
					}
				}
				return;
			}
#ifdef SP_GAME
			case CRagDollParams::RP_END_RAGDOLL:
			{
				// DH 2026-12-11: the ragdoll ends - one knocked down as a ragdoll gets up again (the game's G_RagFall). Only what the
				// ragdoll put on the bones is taken off: their ragdoll and IK flags and angles (the game sets its own angles again every
				// frame), the frozen frames its start put on the bones it took over (above: G2_Set_Bone_Anim_No_BS) - the game sets its
				// animations again -, the goals and speeds the game gave it, and the model's ragdoll flags. Unlike G2_ResetRagDoll the
				// bone list stays as it is: the game keeps the places of bones in it (gentity_t rootBone, lowerLumbarBone ...).
				if (!(ghoul2.mFlags & GHOUL2_RAG_STARTED))
				{
					return;
				}
				static const char* const frozen[] = { "upper_lumbar", "lower_lumbar", "Motion", "lfemurYZ", "rfemurYZ", "rhumerus",
					"lhumerus" };
				const auto skel_offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(mod_a) + sizeof(mdxaHeader_t));
				for (auto& rag_bone : blist)
				{
					if (rag_bone.boneNumber < 0 || rag_bone.boneNumber >= mod_a->numBones)
					{
						continue;
					}
					if (rag_bone.flags & (BONE_ANGLES_RAGDOLL | BONE_ANGLES_IK))
					{
						rag_bone.flags &= ~(BONE_ANGLES_RAGDOLL | BONE_ANGLES_IK | BONE_ANGLES_TOTAL);
						rag_bone.RagFlags = 0;
						rag_bone.hasOverGoal = false;
						rag_bone.overGradSpeed = 0.0f;
						// and set up anew when the next ragdoll begins (G2_Set_Bone_Angles_Rag does it only for a bone not yet
						// updated): else the next one - knocked down again, or killed - had bones without their joints and
						// effectors, and the body folded up into a lump under the floor, unseen (DH 2026-12-11: "so oft mit der
						// Box geragdollt das er irgendwann unsichtbar wurde")
						rag_bone.lastTimeUpdated = 0;
					}
					const auto skel_bone = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(mod_a) + sizeof(mdxaHeader_t)
						+ skel_offsets->offsets[rag_bone.boneNumber]);
					for (const char* name : frozen)
					{
						if (Q_stricmp(skel_bone->name, name) == 0)
						{
							rag_bone.flags &= ~BONE_ANIM_TOTAL;
							break;
						}
					}
				}
				ghoul2.mFlags &= ~(GHOUL2_RAG_PENDING | GHOUL2_RAG_DONE | GHOUL2_RAG_STARTED | GHOUL2_RAG_COLLISION_DURING_DEATH
					| GHOUL2_RAG_COLLISION_SLIDE | GHOUL2_RAG_FORCESOLVE);
				return;
			}
			default:
#ifdef REND2
				return;
				break;
#else
				return;
#endif
#else
#ifdef REND2
			default:
				assert(0);
				return;
				break;
#else
			default:
				assert(0);
				return;
#endif
#endif
			}
#endif

			if (ghoul2.mFlags & GHOUL2_RAG_STARTED)
			{
#ifndef SP_GAME
				// only going to begin ragdoll once, everything else depends on what happens to the origin
				return;
			}

			if (!G2_RagDollBonesPresent(ghoul2))
			{
				// MovieDuels (port of SJE MP): not a ragdoll skeleton (see above); say so once per model
				static char lastNoRag[MAX_QPATH];
				if (Q_stricmp(lastNoRag, ghoul2.mFileName))
				{
					Q_strncpyz(lastNoRag, ghoul2.mFileName, sizeof lastNoRag);
					Com_Printf("G2_SetRagDoll: %s: skeleton has no ragdoll bones, no ragdoll\n", ghoul2.mFileName);
				}
#endif
				// only going to begin ragdoll once, everything else depends on what happens to the origin
				return;
			}

			ghoul2.mFlags |= GHOUL2_RAG_PENDING | GHOUL2_RAG_DONE | GHOUL2_RAG_STARTED;  // well anyway we are going live
#if defined(SP_GAME) && !defined(REND2)
			parms->CallRagDollBegin = true;
#else
			parms->CallRagDollBegin = qtrue;
#endif

			G2_GenerateWorldMatrix(parms->angles, parms->position);
			G2_ConstructGhoulSkeleton(ghoul2_v, curTime, false, parms->scale);

#ifndef REND2
			G2_Set_Bone_Rag(blist, "model_root", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "pelvis", ghoul2, parms->scale, parms->position);

			G2_Set_Bone_Rag(blist, "lower_lumbar", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "upper_lumbar", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "thoracic", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "cranium", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rhumerus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lhumerus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rradius", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lradius", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rfemurYZ", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lfemurYZ", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rtibia", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "ltibia", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rhand", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lhand", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rtalus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "ltalus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rradiusX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lradiusX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "rfemurX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "lfemurX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(blist, "ceyebrow", ghoul2, parms->scale, parms->position);
#else
			G2_Set_Bone_Rag(mod_a, blist, "model_root", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "pelvis", ghoul2, parms->scale, parms->position);

			G2_Set_Bone_Rag(mod_a, blist, "lower_lumbar", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "upper_lumbar", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "thoracic", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "cranium", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rhumerus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lhumerus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rradius", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lradius", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rfemurYZ", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lfemurYZ", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rtibia", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "ltibia", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rhand", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lhand", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rtalus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "ltalus", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rradiusX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lradiusX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "rfemurX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "lfemurX", ghoul2, parms->scale, parms->position);
			G2_Set_Bone_Rag(mod_a, blist, "ceyebrow", ghoul2, parms->scale, parms->position);
#endif
			int startFrame = parms->startFrame, endFrame = parms->endFrame;

#ifdef REND2
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "upper_lumbar", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lower_lumbar", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "Motion", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
			//	G2_Set_Bone_Anim_No_BS(ghoul2, mod_a,blist,"model_root",startFrame,endFrame-1,
			//		BONE_ANIM_OVERRIDE_FREEZE|BONE_ANIM_BLEND,
			//		1.0f,curTime,float(startFrame),150,0,true);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lfemurYZ", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "rfemurYZ", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);

			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "rhumerus", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lhumerus", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f, curTime, float(startFrame), 150, 0, true);
#elif defined(SP_GAME)
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "upper_lumbar", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lower_lumbar", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "Motion", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lfemurYZ", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "rfemurYZ", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);

			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "rhumerus", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, mod_a, blist, "lhumerus", startFrame, endFrame - 1,
				BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
#else
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "upper_lumbar", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "lower_lumbar", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "Motion", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			//	G2_Set_Bone_Anim_No_BS(ghoul2, mod_a,blist,"model_root",startFrame,endFrame-1,
			//		BONE_ANIM_OVERRIDE_FREEZE|BONE_ANIM_BLEND,
			//		1.0f,curTime,float(startFrame),150,0,true);
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "lfemurYZ", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "rfemurYZ", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);

			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "rhumerus", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
			G2_Set_Bone_Anim_No_BS(ghoul2, blist, "lhumerus", startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
				1.0f);
#endif

			//    should already be set					G2_GenerateWorldMatrix(parms->angles, parms->position);
			G2_ConstructGhoulSkeleton(ghoul2_v, curTime, false, parms->scale);

#ifndef REND2
			static constexpr float f_rad_scale = 0.3f;//0.5f;
#else
			static const float fRadScale = 0.3f;//0.5f;
#endif

			vec3_t pcj_min, pcj_max;
			VectorSet(pcj_min, -90.0f, -45.0f, -45.0f);
			VectorSet(pcj_max, 90.0f, 45.0f, 45.0f);
#ifndef REND2
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "model_root", RAG_PCJ_MODEL_ROOT | RAG_PCJ | RAG_UNSNAPPABLE, 10.0f * f_rad_scale, pcj_min, pcj_max, 100);
#else
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "model_root", RAG_PCJ_MODEL_ROOT | RAG_PCJ | RAG_UNSNAPPABLE, 10.0f * fRadScale, pcj_min, pcj_max, 100);
#endif
			VectorSet(pcj_min, -45.0f, -45.0f, -45.0f);
			VectorSet(pcj_max, 45.0f, 45.0f, 45.0f);
#ifndef REND2
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "pelvis", RAG_PCJ_PELVIS | RAG_PCJ | RAG_PCJ_POST_MULT | RAG_UNSNAPPABLE, 10.0f * f_rad_scale, pcj_min, pcj_max, 100);
#else
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "pelvis", RAG_PCJ_PELVIS | RAG_PCJ | RAG_PCJ_POST_MULT | RAG_UNSNAPPABLE, 10.0f * fRadScale, pcj_min, pcj_max, 100);
#endif

			// new base anim, unconscious flop
			// SJE (Jace 2026-11-04): natural joints. The elbows, hips and knees are RAG_UNSNAPPABLE now: before, the solver let
			// them go 1.5x past these limits and, once past that, "snapped" them (a broken limb, no limits at all), so knees
			// and elbows bent backwards. The ranges are what the solver really allowed before (1.5x these numbers; hips 1.3x),
			// less any backward bend: knees 0 - 150, elbows 0 - 135 (the right knee could bend 20 backwards, the elbows 25 / 30).
			int pcjflags = RAG_PCJ | RAG_PCJ_POST_MULT;//|RAG_EFFECTOR;

			VectorSet(pcj_min, -15.0f, -15.0f, -15.0f);
			VectorSet(pcj_max, 15.0f, 15.0f, 15.0f);
#ifndef REND2
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lower_lumbar", pcjflags | RAG_UNSNAPPABLE, 10.0f * f_rad_scale, pcj_min, pcj_max, 500);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "upper_lumbar", pcjflags | RAG_UNSNAPPABLE, 10.0f * f_rad_scale, pcj_min, pcj_max, 500);
#else
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lower_lumbar", pcjflags | RAG_UNSNAPPABLE, 10.0f * fRadScale, pcj_min, pcj_max, 500);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "upper_lumbar", pcjflags | RAG_UNSNAPPABLE, 10.0f * fRadScale, pcj_min, pcj_max, 500);
#endif
			VectorSet(pcj_min, -25.0f, -25.0f, -25.0f);
			VectorSet(pcj_max, 25.0f, 25.0f, 25.0f);
#ifndef REND2
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "thoracic", pcjflags | RAG_EFFECTOR | RAG_UNSNAPPABLE, 12.0f * f_rad_scale, pcj_min, pcj_max, 500);
#else
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "thoracic", pcjflags | RAG_EFFECTOR | RAG_UNSNAPPABLE, 12.0f * fRadScale, pcj_min, pcj_max, 500);
#endif

			VectorSet(pcj_min, -10.0f, -10.0f, -90.0f);
			VectorSet(pcj_max, 10.0f, 10.0f, 90.0f);
#ifndef REND2
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "cranium", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 6.0f * f_rad_scale, pcj_min, pcj_max, 500);

			static constexpr float s_fact_leg = 1.0f;
			static constexpr float s_fact_arm = 1.0f;
			static constexpr float s_rad_arm = 1.0f;
			static constexpr float s_rad_leg = 1.0f;
#else
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "cranium", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 6.0f * fRadScale, pcj_min, pcj_max, 500);

			static const float sFactLeg = 1.0f;
			static const float sFactArm = 1.0f;
			static const float sRadArm = 1.0f;
			static const float sRadLeg = 1.0f;
#endif

			VectorSet(pcj_min, -100.0f, -40.0f, -15.0f);
			VectorSet(pcj_max, -15.0f, 80.0f, 15.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_arm, pcj_min);
			VectorScale(pcj_max, s_fact_arm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rhumerus", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 4.0f * s_rad_arm * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactArm, pcj_min);
			VectorScale(pcj_max, sFactArm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rhumerus", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (4.0f * sRadArm) * fRadScale, pcj_min, pcj_max, 500);
#endif
			VectorSet(pcj_min, -50.0f, -80.0f, -15.0f);
			VectorSet(pcj_max, 15.0f, 40.0f, 15.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_arm, pcj_min);
			VectorScale(pcj_max, s_fact_arm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lhumerus", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 4.0f * s_rad_arm * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactArm, pcj_min);
			VectorScale(pcj_max, sFactArm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lhumerus", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (4.0f * sRadArm) * fRadScale, pcj_min, pcj_max, 500);
#endif

			VectorSet(pcj_min, 0.0f, -30.0f, -30.0f);
			VectorSet(pcj_max, 135.0f, 30.0f, -30.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_arm, pcj_min);
			VectorScale(pcj_max, s_fact_arm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rradius", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 3.0f * s_rad_arm * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactArm, pcj_min);
			VectorScale(pcj_max, sFactArm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rradius", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (3.0f * sRadArm) * fRadScale, pcj_min, pcj_max, 500);
#endif
			VectorSet(pcj_min, -135.0f, -30.0f, -30.0f);
			VectorSet(pcj_max, 0.0f, 30.0f, -30.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_arm, pcj_min);
			VectorScale(pcj_max, s_fact_arm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lradius", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 3.0f * s_rad_arm * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactArm, pcj_min);
			VectorScale(pcj_max, sFactArm, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lradius", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (3.0f * sRadArm) * fRadScale, pcj_min, pcj_max, 500);
#endif

			VectorSet(pcj_min, -104.0f, -65.0f, -26.0f);
			VectorSet(pcj_max, 39.0f, 6.5f, 26.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_leg, pcj_min);
			VectorScale(pcj_max, s_fact_leg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rfemurYZ", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 6.0f * s_rad_leg * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactLeg, pcj_min);
			VectorScale(pcj_max, sFactLeg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rfemurYZ", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (6.0f * sRadLeg) * fRadScale, pcj_min, pcj_max, 500);
#endif
			VectorSet(pcj_min, -78.0f, -6.5f, -26.0f);
			VectorSet(pcj_max, 65.0f, 65.0f, 26.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_leg, pcj_min);
			VectorScale(pcj_max, s_fact_leg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lfemurYZ", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 6.0f * s_rad_leg * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactLeg, pcj_min);
			VectorScale(pcj_max, sFactLeg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lfemurYZ", pcjflags | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (6.0f * sRadLeg) * fRadScale, pcj_min, pcj_max, 500);
#endif

			VectorSet(pcj_min, 0.0f, -15.0f, -15.0f);
			VectorSet(pcj_max, 150.0f, 15.0f, 15.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_leg, pcj_min);
			VectorScale(pcj_max, s_fact_leg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rtibia", pcjflags | RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 4.0f * s_rad_leg * f_rad_scale, pcj_min, pcj_max, 500);
#else
			VectorScale(pcj_min, sFactLeg, pcj_min);
			VectorScale(pcj_max, sFactLeg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rtibia", pcjflags | RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (4.0f * sRadLeg) * fRadScale, pcj_min, pcj_max, 500);
#endif
			VectorSet(pcj_min, 0.0f, -15.0f, -15.0f);
			VectorSet(pcj_max, 150.0f, 15.0f, 15.0f);
#ifndef REND2
			VectorScale(pcj_min, s_fact_leg, pcj_min);
			VectorScale(pcj_max, s_fact_leg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "ltibia", pcjflags | RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, 4.0f * s_rad_leg * f_rad_scale, pcj_min, pcj_max, 500);

			constexpr float s_rad_e_arm = 1.2f;
			constexpr float s_rad_e_leg = 1.2f;

			//	int rhand=
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rhand", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 6.0f * s_rad_e_arm * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lhand", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 6.0f * s_rad_e_arm * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rtalus", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 4.0f * s_rad_e_leg * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "ltalus", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 4.0f * s_rad_e_leg * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rradiusX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 6.0f * s_rad_e_arm * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lradiusX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 6.0f * s_rad_e_arm * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "rfemurX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 10.0f * s_rad_e_leg * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "lfemurX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 10.0f * s_rad_e_leg * f_rad_scale);
			G2_Set_Bone_Angles_Rag(ghoul2, blist, "ceyebrow", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 5.0f);
#else
			VectorScale(pcj_min, sFactLeg, pcj_min);
			VectorScale(pcj_max, sFactLeg, pcj_max);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "ltibia", pcjflags | RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT | RAG_UNSNAPPABLE, (4.0f * sRadLeg) * fRadScale, pcj_min, pcj_max, 500);

			float s_rad_e_arm = 1.2f;
			float s_rad_e_leg = 1.2f;

			//	int rhand=
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rhand", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (6.0f * s_rad_e_arm) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lhand", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (6.0f * s_rad_e_arm) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rtalus", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (4.0f * s_rad_e_leg) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "ltalus", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (4.0f * s_rad_e_leg) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rradiusX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (6.0f * s_rad_e_arm) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lradiusX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (6.0f * s_rad_e_arm) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "rfemurX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (10.0f * s_rad_e_leg) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "lfemurX", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, (10.0f * s_rad_e_leg) * fRadScale);
			G2_Set_Bone_Angles_Rag(ghoul2, mod_a, blist, "ceyebrow", RAG_EFFECTOR | RAG_BONE_LIGHTWEIGHT, 5.0f);
#endif
			//match the currrent animation
#ifdef SP_GAME
			if (!G2_RagDollSetup(ghoul2, curTime, qtrue, parms->position, qfalse))
			{
				static qboolean warned_missing_rag_bones = qfalse;
				if (!warned_missing_rag_bones)
				{
					warned_missing_rag_bones = qtrue;
				}
#else
			if (!G2_RagDollSetup(ghoul2, curTime, true, parms->position, false))
			{
				assert(!"failed to add any rag bones");
#endif
				return;
			}
			G2_RagDollCurrentPosition(ghoul2_v, model, curTime, parms->angles, parms->position, parms->scale);

#ifdef REND2
			int k = 0;

			CRagDollUpdateParams fparms;
#elif defined(SP_GAME)
			CRagDollInitialUpdateParams fparms;
#else
			CRagDollUpdateParams fparms;
#endif
			VectorCopy(parms->position, fparms.position);
			VectorCopy(parms->angles, fparms.angles);
			VectorCopy(parms->scale, fparms.scale);
			VectorClear(fparms.velocity);
			fparms.me = parms->me;
			fparms.settleFrame = parms->endFrame;
#ifdef SP_GAME
			fparms.groundEnt = parms->groundEnt;
#endif

			//Guess I don't need to do this, do I?
			G2_ConstructGhoulSkeleton(ghoul2_v, curTime, false, parms->scale);

			vec3_t d_pos;
			VectorCopy(parms->position, d_pos);

#ifndef REND2
			for (int k = 0; k </*10*/20; k++)
			{
				G2_RagDollSettlePositionNumeroTrois(ghoul2_v, &fparms, curTime);
#else
			for (k = 0; k </*10*/20; k++)
			{
				G2_RagDollSettlePositionNumeroTrois(ghoul2_v, d_pos, &fparms, curTime);
#endif

				G2_RagDollCurrentPosition(ghoul2_v, model, curTime, parms->angles, d_pos, parms->scale);
				G2_RagDollMatchPosition();
#ifndef REND2
				G2_RagDollSolve(ghoul2_v, model, 1.0f * (1.0f - k / 40.0f), false);
#else
				G2_RagDollSolve(ghoul2_v, model, 1.0f * (1.0f - k / 40.0f), curTime, d_pos, false);
#endif
			}
			}

#ifndef REND2
		static float G2_RagSetState(const CGhoul2Info & ghoul2, boneInfo_t & bone, const int frameNum, const vec3_t origin)
		{
#elif defined(SP_GAME)
		static float G2_RagSetState(const CGhoul2Info & ghoul2, boneInfo_t & bone, const int frameNum, const vec3_t origin, bool& resetOrigin)
		{
#else
		static float G2_RagSetState(CGhoul2Info & ghoul2, boneInfo_t & bone, int frameNum, const vec3_t origin, bool& resetOrigin)
		{
#endif
			ragOriginChange = DistanceSquared(origin, bone.extraVec1);
			VectorSubtract(origin, bone.extraVec1, ragOriginChangeDir);

			float decay = 1.0f;

#ifndef REND2
			constexpr int dynamic_time = 1000;
#else
			int dynamic_time = 1000;
			int settle_time = 1000;
#endif

			if (ghoul2.mFlags & GHOUL2_RAG_FORCESOLVE)
			{
				ragState = ERS_DYNAMIC;
				if (frameNum > bone.firstCollisionTime + dynamic_time)
				{
					VectorCopy(origin, bone.extraVec1);
					if (ragOriginChange > 15.0f)
					{ //if we moved, or if this bone is still in solid
						//if we moved, or if this bone is still in solid
						bone.firstCollisionTime = frameNum;
					}
					else
					{
						// settle out
						bone.firstCollisionTime = 0;
						bone.restTime = frameNum;
						ragState = ERS_SETTLING;
					}
				}
			}
			else if (bone.firstCollisionTime > 0)
			{
				ragState = ERS_DYNAMIC;
				if (frameNum > bone.firstCollisionTime + dynamic_time)
				{
					VectorCopy(origin, bone.extraVec1);
					if (ragOriginChange > 15.0f)
					{ //if we moved, or if this bone is still in solid
						//if we moved
						bone.firstCollisionTime = frameNum;
					}
					else
					{
						// settle out
						bone.firstCollisionTime = 0;
						bone.restTime = frameNum;
						ragState = ERS_SETTLING;
					}
				}
			}
			else if (bone.restTime > 0)
			{
#ifndef REND2
				constexpr int settle_time = 1000;
				decay = 1.0f - (frameNum - bone.restTime) / static_cast<float>(dynamic_time);
#else
				decay = 1.0f - (frameNum - bone.restTime) / float(dynamic_time);
#endif
				if (decay < 0.0f)
				{
					decay = 0.0f;
				}
				if (decay > 1.0f)
				{
					decay = 1.0f;
				}
#ifndef REND2
				constexpr float magic_factor8 = 1.0f; // Power for decay
#else
				float	magic_factor8 = 1.0f; // Power for decay
#endif
				decay = pow(decay, magic_factor8);
				ragState = ERS_SETTLING;
				if (frameNum > bone.restTime + settle_time)
				{
					VectorCopy(origin, bone.extraVec1);
					if (ragOriginChange > 15.0f)
					{
						bone.restTime = frameNum;
					}
					else
					{
						// stop
						bone.restTime = 0;
						ragState = ERS_SETTLED;
					}
				}
			}
			else
			{
				if (bone.RagFlags & RAG_PCJ_IK_CONTROLLED)
				{
					bone.firstCollisionTime = frameNum;
					ragState = ERS_DYNAMIC;
				}
				else if (ragOriginChange > 15.0f)
				{
					bone.firstCollisionTime = frameNum;
					ragState = ERS_DYNAMIC;
				}
				else
				{
					ragState = ERS_SETTLED;
				}
				decay = 0.0f;
			}
			return decay;
		}

#if !defined(SP_GAME) || !defined(REND2)
		static bool G2_RagDollSetup(CGhoul2Info & ghoul2, const int frameNum, const bool resetOrigin, const vec3_t origin, const bool anyRendered)
		{
#else
		static bool G2_RagDollSetup(CGhoul2Info & ghoul2, int frameNum, bool resetOrigin, const vec3_t origin, bool anyRendered)
		{
#endif
			int min_surviving_bone = 10000;
			int min_surviving_bone_alt = 10000;

			assert(ghoul2.mFileName[0]);
			boneInfo_v& blist = ghoul2.mBlist;
#if defined(SP_GAME) && !defined(REND2)
			if (!rag)
			{
				rag = new std::vector<boneInfo_t*>;
			}
			rag->clear();
#else
			rag.clear();
#endif
			int num_rendered = 0;
			int num_not_rendered = 0;
			for (size_t i = 0; i < blist.size(); i++)
			{
				boneInfo_t& bone = blist[i];
				if (bone.boneNumber >= 0)
				{
					assert(bone.boneNumber < MAX_BONES_RAG);
#ifndef REND2
					if (bone.flags & BONE_ANGLES_RAGDOLL || bone.flags & BONE_ANGLES_IK)
					{
						//rww - this was (!anyRendered) before. Isn't that wrong? (if anyRendered, then wasRendered should be true)
						const bool was_rendered =
							!anyRendered || // offscreeen or something
							G2_WasBoneRendered(ghoul2, bone.boneNumber);
#else
					if ((bone.flags & BONE_ANGLES_RAGDOLL) || (bone.flags & BONE_ANGLES_IK))
					{
						//rww - this was (!anyRendered) before. Isn't that wrong? (if anyRendered, then wasRendered should be true)
						bool was_rendered =
							(!anyRendered) ||   // offscreeen or something
							G2_WasBoneRendered(ghoul2, bone.boneNumber);
#endif
						if (!was_rendered)
						{
							bone.RagFlags |= RAG_WAS_NOT_RENDERED;
							num_not_rendered++;
						}
						else
						{
							bone.RagFlags &= ~RAG_WAS_NOT_RENDERED;
							bone.RagFlags |= RAG_WAS_EVER_RENDERED;
							num_rendered++;
						}
						if (bone.RagFlags & RAG_PCJ_PELVIS)
						{
						}
						else if (bone.RagFlags & RAG_PCJ_MODEL_ROOT)
						{
						}
#ifdef REND2
						else if (was_rendered && (bone.RagFlags & RAG_PCJ))
						{
#else
						else if (was_rendered && bone.RagFlags & RAG_PCJ)
						{
#endif
							if (min_surviving_bone > bone.boneNumber)
							{
								min_surviving_bone = bone.boneNumber;
							}
						}
						else if (was_rendered)
						{
							if (min_surviving_bone_alt > bone.boneNumber)
							{
								min_surviving_bone_alt = bone.boneNumber;
							}
						}
#ifdef REND2
						if (
							anyRendered &&
							(bone.RagFlags & RAG_WAS_EVER_RENDERED) &&
							!(bone.RagFlags & RAG_PCJ_MODEL_ROOT) &&
							!(bone.RagFlags & RAG_PCJ_PELVIS) &&
							!was_rendered &&
							(bone.RagFlags & RAG_EFFECTOR)
							)
						{
							// this thing was rendered in the past, but wasn't now, although other bones were, lets get rid of it
		//					bone.flags &= ~BONE_ANGLES_RAGDOLL;
		//					bone.RagFlags = 0;
		//Com_OPrintf("Deleted Effector %d\n",i);
		//					continue;
						}
						if ((int)rag.size() < bone.boneNumber + 1)
						{
							rag.resize(bone.boneNumber + 1, 0);
						}
						rag[bone.boneNumber] = &bone;
#else
						if (
							anyRendered &&
							bone.RagFlags & RAG_WAS_EVER_RENDERED &&
							!(bone.RagFlags & RAG_PCJ_MODEL_ROOT) &&
							!(bone.RagFlags & RAG_PCJ_PELVIS) &&
							!was_rendered &&
							bone.RagFlags & RAG_EFFECTOR
							)
						{
							// this thing was rendered in the past, but wasn't now, although other bones were, lets get rid of it
							//					bone.flags &= ~BONE_ANGLES_RAGDOLL;
							//					bone.RagFlags = 0;
							//OutputDebugString(va("Deleted Effector %d\n",i));
							//					continue;
						}
#ifdef SP_GAME
						if (static_cast<int>(rag->size()) < bone.boneNumber + 1)
						{
							rag->resize(bone.boneNumber + 1, nullptr);
						}
						(*rag)[bone.boneNumber] = &bone;
#else
						if (static_cast<int>(rag.size()) < bone.boneNumber + 1)
						{
							rag.resize(bone.boneNumber + 1, nullptr);
						}
						rag[bone.boneNumber] = &bone;
#endif
#endif
						ragBlistIndex[bone.boneNumber] = i;

						bone.lastTimeUpdated = frameNum;
						if (resetOrigin)
						{
							VectorCopy(origin, bone.extraVec1); // this is only done incase a limb is removed
						}
						}
					}
					}
			numRags = 0;
#ifdef REND2
			for (size_t i = 0; i < rag.size(); i++)
			{
				if (rag[i])
				{
					boneInfo_t& bone = *rag[i];
#else
#ifdef SP_GAME
			for (const auto& i : *rag)
			{
#else
			for (const auto& i : rag)
			{
#endif
				if (i)
				{
					boneInfo_t& bone = *i;
#endif
					assert(bone.boneNumber >= 0);
					assert(numRags < MAX_BONES_RAG);

					bone.ragIndex = numRags;
					ragBoneData[numRags] = &bone;
					ragEffectors[numRags].radius = bone.radius;
					ragEffectors[numRags].weight = bone.weight;
					G2_GetBoneBasepose(ghoul2, bone.boneNumber, bone.basepose, bone.baseposeInv);
					numRags++;
				}
			}
			if (!numRags)
			{
				return false;
			}
			return true;
			}

		static void G2_RagDoll(CGhoul2Info_v & ghoul2_v, const int g2_index, CRagDollUpdateParams * params, const int curTime)
		{
			if (!broadsword || !broadsword->integer)
			{
				return;
			}

			if (!params)
			{
				assert(0);
				return;
			}

			vec3_t d_pos;
			VectorCopy(params->position, d_pos);

#ifndef REND2
			const int frameNum = G2API_GetTime(0);
#else
			int frameNum = G2API_GetTime(0);
#endif
			CGhoul2Info& ghoul2 = ghoul2_v[g2_index];
			assert(ghoul2.mFileName[0]);
			boneInfo_v& blist = ghoul2.mBlist;

			// hack for freezing ragdoll (no idea if it works)
			float decay = 1.0f;
#ifndef REND2
			bool anyRendered = false;

			// this loop checks for settled
			for (boneInfo_t& bone : blist)
			{
#else
			bool resetOrigin = false;
			bool anyRendered = false;

			// this loop checks for settled
			for (size_t i = 0; i < blist.size(); i++)
			{
				boneInfo_t& bone = blist[i];
#endif
				if (bone.boneNumber >= 0)
				{
					assert(bone.boneNumber < MAX_BONES_RAG);
					if (bone.flags & BONE_ANGLES_RAGDOLL)
					{
#ifndef REND2
						// check for state transitions
						decay = G2_RagSetState(ghoul2, bone, frameNum, d_pos); // set the current state
#else
						decay = G2_RagSetState(ghoul2, bone, frameNum, d_pos, resetOrigin); // set the current state
#endif
						if (ragState == ERS_SETTLED)
						{
							params->RagDollSettled();
							return;
						}
						if (G2_WasBoneRendered(ghoul2, bone.boneNumber))
						{
							anyRendered = true;
							break;
						}
					}
				}
			}

#if !defined(SP_GAME) && !defined(REND2)
			int iters = ragState == ERS_DYNAMIC ? 4 : 2;
#elif defined(REND2)
			int iters = (ragState == ERS_DYNAMIC) ? 4 : 2;
#endif
#if defined(SP_GAME) && defined(REND2)
			/*
			//bool kicked=false;
			if (ragOriginChangeDir[2]<-100.0f)
			{
				//kicked=true;
				//iters*=8;
				iters*=2; //rww - changed to this.. it was getting up to around 600 traces at times before (which is insane)
			}
			*/
			if (iters)
			{
#elif defined(SP_GAME)
			int iters = ragState == ERS_DYNAMIC ? 4 : 2;
#else
			if (ragOriginChangeDir[2] < -100.0f)
			{
				iters *= 2; //rww - changed to this.. it was getting up to around 600 traces at times before (which is insane)
			}
#endif
#ifndef REND2
			/*
				bool kicked=false;
				if (ragOriginChangeDir[2]<-100.0f)
				{
					kicked=true;
					//iters*=8;
					iters*=5; //rww - changed to this.. it was getting up to around 600 traces at times before (which is insane)
				}
			*/
			if (iters)
			{
				constexpr bool resetOrigin = false;
#elif !defined(SP_GAME)
			if (iters)
			{
#endif
				if (!G2_RagDollSetup(ghoul2, frameNum, resetOrigin, d_pos, anyRendered))
				{
					return;
				}
				// ok, now our data structures are compact and set up in topological order

				for (int i = 0; i < iters; i++)
				{
					G2_RagDollCurrentPosition(ghoul2_v, g2_index, frameNum, params->angles, d_pos, params->scale);

#ifdef REND2
					if (G2_RagDollSettlePositionNumeroTrois(ghoul2_v, d_pos, params, curTime))
					{
					}
					G2_RagDollSolve(ghoul2_v, g2_index, decay * 2.0f, frameNum, d_pos, true, params);
#else
					if (G2_RagDollSettlePositionNumeroTrois(ghoul2_v, params, curTime))
					{
					}
					G2_RagDollSolve(ghoul2_v, g2_index, decay * 2.0f, true, params);
#endif
				}
			}

			if (params->me != ENTITYNUM_NONE)
			{
				G2_RagDollCurrentPosition(ghoul2_v, g2_index, frameNum, params->angles, params->position, params->scale);
			}
			}

#ifdef REND2
#ifdef SP_GAME
#ifdef _DEBUG
#define _DEBUG_BONE_NAMES
#endif
#else
#ifdef _DEBUG
#define _DEBUG_BONE_NAMES
#endif
#endif
		static inline char* G2_Get_Bone_Name(CGhoul2Info * ghlInfo, boneInfo_v & blist, int boneNum)
		{
			mdxaSkel_t* skel = nullptr;
			mdxaSkelOffsets_t* offsets = nullptr;
			offsets = (mdxaSkelOffsets_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
			skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[0]);

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// if this bone entry has no info in it, bounce over it
				if (blist[i].boneNumber != boneNum)
				{
					continue;
				}

				// figure out what skeletal info structure this bone entry is looking at
				skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);

				return skel->name;
			}

			// didn't find it
			return "BONE_NOT_FOUND";
		}
#else
#ifdef SP_GAME
#ifdef _DEBUG_BONE_NAMES
		static inline char* G2_Get_Bone_Name(CGhoul2Info * ghlInfo, boneInfo_v & blist, int bone_num)
		{
			mdxaSkel_t* skel;
			mdxaSkelOffsets_t* offsets;
			offsets = (mdxaSkelOffsets_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));
			skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[0]);

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// if this bone entry has no info in it, bounce over it
				if (blist[i].boneNumber != bone_num)
				{
					continue;
				}

				// figure out what skeletal info structure this bone entry is looking at
				skel = (mdxaSkel_t*)((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].boneNumber]);

				return skel->name;
			}

			// didn't find it
			return "BONE_NOT_FOUND";
		}
#endif
#elif defined(DEDICATED)
#ifdef _DEBUG
#define _DEBUG_BONE_NAMES
#endif

#ifdef _DEBUG_BONE_NAMES
		static char* G2_Get_Bone_Name(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const int boneNum)
		{
			const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));

			// look through entire list
			for (size_t i = 0; i < blist.size(); i++)
			{
				// if this bone entry has no info in it, bounce over it
				if (blist[i].boneNumber != boneNum)
				{
					continue;
				}

				// figure out what skeletal info structure this bone entry is looking at
				const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[blist[i].
					boneNumber]);

				return skel->name;
			}

			// didn't find it
			return "BONE_NOT_FOUND";
		}
#endif
#else
#ifdef _DEBUG
#define _DEBUG_BONE_NAMES
#endif

		static char* G2_Get_Bone_Name(const CGhoul2Info * ghlInfo, const boneInfo_v & blist, const int boneNum)
		{
			const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t));

			// look through entire list
			for (const auto& i : blist)
			{
				// if this bone entry has no info in it, bounce over it
				if (i.boneNumber != boneNum)
				{
					continue;
				}

				// figure out what skeletal info structure this bone entry is looking at
				const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghlInfo->aHeader + sizeof(mdxaHeader_t) + offsets->offsets[i.boneNumber]);

				return skel->name;
			}

			// didn't find it
			return "BONE_NOT_FOUND";
		}
#endif
#endif

		static void G2_RagDollCurrentPosition(CGhoul2Info_v & ghoul2_v, const int g2_index, const int frameNum, const vec3_t angles, const vec3_t position, const vec3_t scale)
		{
#if defined(SP_GAME) || defined(DEDICATED) || defined(REND2)
			CGhoul2Info& ghoul2 = ghoul2_v[g2_index];
#else
			const CGhoul2Info& ghoul2 = ghoul2_v[g2_index];
#endif
			assert(ghoul2.mFileName[0]);
			G2_GenerateWorldMatrix(angles, position);
			G2_ConstructGhoulSkeleton(ghoul2_v, frameNum, false, scale);

			float total_wt = 0.0f;
#ifndef REND2
			for (int i = 0; i < numRags; i++)
			{
#else
			int i = 0;
			for (i = 0; i < numRags; i++)
			{
#endif
#if defined(SP_GAME) || defined(REND2)
				boneInfo_t& bone = *ragBoneData[i];
#else
				const boneInfo_t& bone = *ragBoneData[i];
#endif
				G2_GetBoneMatrixLow(ghoul2, bone.boneNumber, scale, ragBones[i], ragBasepose[i], ragBaseposeInv[i]);

#ifdef _DEBUG_BONE_NAMES
#if defined(SP_GAME) || defined(REND2)
				char* debugBoneName = G2_Get_Bone_Name(&ghoul2, ghoul2.mBlist, bone.boneNumber);
#else
				const char* debugBoneName = G2_Get_Bone_Name(&ghoul2, ghoul2.mBlist, bone.boneNumber);
#endif
				assert(debugBoneName);
#endif

#ifdef REND2
				int k = 0;
				float cmweight = 1.0f;
				for (k = 0; k < 3; k++)
				{
#else
				constexpr float cmweight = 1.0f;
				for (int k = 0; k < 3; k++)
				{
#endif
					ragEffectors[i].currentOrigin[k] = ragBones[i].matrix[k][3];
					assert(!Q_isnan(ragEffectors[i].currentOrigin[k]));
					if (!i)
					{
						// set mins, maxs and cm
						ragBoneCM[k] = ragEffectors[i].currentOrigin[k] * cmweight;
						ragBoneMaxs[k] = ragEffectors[i].currentOrigin[k];
						ragBoneMins[k] = ragEffectors[i].currentOrigin[k];
					}
					else
					{
						ragBoneCM[k] += ragEffectors[i].currentOrigin[k] * ragEffectors[i].weight;
						if (ragEffectors[i].currentOrigin[k] > ragBoneMaxs[k])
						{
							ragBoneMaxs[k] = ragEffectors[i].currentOrigin[k];
						}
						if (ragEffectors[i].currentOrigin[k] < ragBoneMins[k])
						{
							ragBoneMins[k] = ragEffectors[i].currentOrigin[k];
						}
					}
				}

				total_wt += cmweight;
				}

			assert(total_wt > 0.0f);
#ifndef REND2
			{
				const float wt_inv = 1.0f / total_wt;
				for (int k = 0; k < 3; k++)
				{
#else
			int k = 0;
			{
				float wt_inv = 1.0f / total_wt;
				for (k = 0; k < 3; k++)
				{
#endif
					ragBoneMaxs[k] -= position[k];
					ragBoneMins[k] -= position[k];
					ragBoneMaxs[k] += 10.0f;
					ragBoneMins[k] -= 10.0f;
					ragBoneCM[k] *= wt_inv;

					ragBoneCM[k] = ragEffectors[0].currentOrigin[k]; // use the pelvis
				}
			}
				}

#if defined(SP_GAME) && !defined(REND2)
		void VectorAdvance(const vec3_t veca, float scale, const vec3_t vecb, vec3_t vecc);
#endif

#ifdef _DEBUG
		int ragTraceTime = 0;
		int ragSSCount = 0;
		int ragTraceCount = 0;
#endif

#ifdef SP_GAME
		static void Rag_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, const int passEntityNum, const int contentmask, const EG2_Collision eG2TraceType, const int useLod)
		{
#elif defined(DEDICATED)
		void Rag_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, const int contentmask)
		{
#elif defined(REND2)
		void Rag_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, const int passEntityNum, const int contentmask, const EG2_Collision eG2TraceType, const int useLod)
		{
#else
		// (DH 2026-12-11: the calls below passed RAG_MASK as pass_entity_num and G2_NOCOLLIDE (0) as contentmask - a body's bones
		// met nothing of the world and sank into the floor in multiplayer; they now pass the body and RAG_MASK, as rend2 does)
		void Rag_Trace(trace_t * results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, const int passEntityNum, const int contentmask)
		{
#endif
#ifdef _DEBUG
#ifdef REND2
			int ragPreTrace = ri.Milliseconds();
#else
			const int rag_pre_trace = ri.Milliseconds();
#endif
#endif
#ifdef SP_GAME
#ifdef REND2
			// AntiAnti: should we set entityNum?
			results->entityNum = ENTITYNUM_NONE;
#endif
			ri.SV_Trace(results, start, mins, maxs, end, passEntityNum, contentmask, eG2TraceType, useLod);
#ifdef REND2
			results->entityNum = results->fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
#endif
#else
#ifdef DEDICATED
			{
#else
#ifdef REND2
			if (ri.CGVMLoaded())
			{
				ragCallbackTraceLine_t* call_data = (ragCallbackTraceLine_t*)ri.GetSharedMemory();
#else
			if (ri.CGVMLoaded())
			{
				const auto call_data = reinterpret_cast<ragCallbackTraceLine_t*>(ri.GetSharedMemory());
#endif

				VectorCopy(start, call_data->start);
				VectorCopy(end, call_data->end);
				VectorCopy(mins, call_data->mins);
				VectorCopy(maxs, call_data->maxs);
				call_data->ignore = passEntityNum;
				call_data->mask = contentmask;

				ri.CGVM_RagCallback(RAG_CALLBACK_TRACELINE);

				*results = call_data->tr;
			}
			else
			{
#endif
				results->entityNum = ENTITYNUM_NONE;
				ri.CM_BoxTrace(results, start, end, mins, maxs, 0, contentmask, 0);
				results->entityNum = results->fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
			}
#endif
#ifdef _DEBUG
#ifdef REND2
			int rag_post_trace = ri.Milliseconds();

			ragTraceTime += (rag_post_trace - ragPreTrace);
#else
			const int rag_post_trace = ri.Milliseconds();

			ragTraceTime += rag_post_trace - rag_pre_trace;
#endif
			if (results->startsolid)
			{
				ragSSCount++;
			}
			ragTraceCount++;
#endif
			}

		//run advanced physics on each bone indivudually
		//an adaption of my "exphys" custom game physics model
#define MAX_GRAVITY_PULL 256//512

#ifdef DEDICATED
		static bool G2_BoneOnGround(const vec3_t org, const vec3_t mins, const vec3_t maxs)
		{
#else
#ifndef REND2
		static bool G2_BoneOnGround(const vec3_t org, const vec3_t mins, const vec3_t maxs, const int ignore_num)
		{
#elif defined(SP_GAME)
		static inline bool G2_BoneOnGround(const vec3_t org, const vec3_t mins, const vec3_t maxs, const int ignore_num)
		{
#else
		static inline bool G2_BoneOnGround(const vec3_t org, const vec3_t mins, const vec3_t maxs, const int ignoreNum)
		{
#endif
#endif
			trace_t tr;
			vec3_t g_spot;

			VectorCopy(org, g_spot);
			g_spot[2] -= 1.0f; //seems reasonable to me

#ifdef SP_GAME
			Rag_Trace(&tr, org, mins, maxs, g_spot, ignore_num, RAG_MASK, G2_NOCOLLIDE, 0);
#elif defined(DEDICATED)
			Rag_Trace(&tr, org, mins, maxs, g_spot, RAG_MASK);
#elif defined(REND2)
			Rag_Trace(&tr, org, mins, maxs, g_spot, ignoreNum, RAG_MASK, G2_NOCOLLIDE, 0);
#else
			Rag_Trace(&tr, org, mins, maxs, g_spot, ignore_num, RAG_MASK);
#endif

			if (tr.fraction != 1.0f && !tr.startsolid && !tr.allsolid)
			{ //not in solid, and hit something. Guess it's ground.
				//not in solid, and hit something. Guess it's ground.
				return true;
			}

			return false;
		}

#ifdef REND2
#ifdef SP_GAME
		static inline bool G2_ApplyRealBonePhysics(boneInfo_t & bone, const SRagEffector & e, const CRagDollUpdateParams * params, vec3_t goalSpot, const vec3_t goalBase, const vec3_t testMins, const vec3_t testMaxs, const float gravity, const float mass, const float bounce)
		{
#else
		static inline bool G2_ApplyRealBonePhysics(boneInfo_t & bone, SRagEffector & e, CRagDollUpdateParams * params, vec3_t goalSpot, const vec3_t testMins, const vec3_t testMaxs,
			const float gravity, const float mass, const float bounce)
		{
#endif
			trace_t tr;
			vec3_t projected_origin;
			vec3_t v_norm;
			vec3_t ground;
#ifdef SP_GAME
			vec3_t used_origin;
#endif
			float vel_scaling = 0.1f;
			float v_total = 0.0f;
#else
#ifdef SP_GAME
		static bool G2_ApplyRealBonePhysics(boneInfo_t & bone, const SRagEffector & e, const CRagDollUpdateParams * params, vec3_t goalSpot, const vec3_t goalBase, const vec3_t testMins, const vec3_t testMaxs, const float gravity, const float mass, const float bounce)
		{
#elif !defined(DEDICATED)
		static bool G2_ApplyRealBonePhysics(boneInfo_t & bone, const SRagEffector & e, const CRagDollUpdateParams * params, vec3_t goalSpot, const vec3_t testMins, const vec3_t testMaxs, const float gravity, const float mass, const float bounce)
		{
#else
		static bool G2_ApplyRealBonePhysics(boneInfo_t & bone, const SRagEffector & e, const CRagDollUpdateParams * params, vec3_t goal_spot, const vec3_t goalBase, const vec3_t test_maxs, const float gravity, const float mass, const float bounce)
		{
#endif
			trace_t tr;
			vec3_t projected_origin;
			vec3_t v_norm;
#ifdef SP_GAME
			vec3_t used_origin;
#endif
			constexpr float vel_scaling = 0.1f;
#endif
			bool bone_on_ground = false;

			assert(mass <= 1.0f && mass >= 0.01f);

			if (bone.physicsSettled)
			{ //then we have no need to continue
				//then we have no need to continue
				return true;
			}

#ifdef SP_GAME
			if (goalBase)
			{
				VectorCopy(goalBase, used_origin);
			}
			else
			{
				VectorCopy(e.currentOrigin, used_origin);
			}

			if (gravity)
			{
#ifndef REND2
				vec3_t ground;
#endif
				//factor it in before we do anything.
				VectorCopy(used_origin, ground);
				ground[2] -= 1.0f;

				Rag_Trace(&tr, used_origin, testMins, testMaxs, ground, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
#else
#ifdef REND2
			if (gravity)
			{ //factor it in before we do anything.
				VectorCopy(e.currentOrigin, ground);
				ground[2] -= 1.0f;

				Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, ground, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
#else
			if (gravity)
			{
				vec3_t ground;
				//factor it in before we do anything.
				VectorCopy(e.currentOrigin, ground);
				ground[2] -= 1.0f;

#ifdef DEDICATED
				Rag_Trace(&tr, e.currentOrigin, goalBase, test_maxs, ground, RAG_MASK);
#else
				Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, ground, params->me, RAG_MASK);
#endif
#endif
#endif

				if (tr.entityNum == ENTITYNUM_NONE)
				{
					bone_on_ground = false;
				}
				else
				{
					bone_on_ground = true;
				}

				if (!bone_on_ground)
				{
					if (!params->velocity[2])
					{ //only increase gravitational pull once the actual entity is still
						//only increase gravitational pull once the actual entity is still
						bone.epGravFactor += gravity;
					}

					if (bone.epGravFactor > MAX_GRAVITY_PULL)
					{ //cap it off if needed
						//cap it off if needed
						bone.epGravFactor = MAX_GRAVITY_PULL;
					}

					bone.epVelocity[2] -= bone.epGravFactor;
				}
				else
				{ //if we're sitting on something then reset the gravity factor.
					//if we're sitting on something then reset the gravity factor.
					bone.epGravFactor = 0;
				}
			}
			else
			{
#ifdef SP_GAME
				bone_on_ground = G2_BoneOnGround(used_origin, testMins, testMaxs, params->me);
#elif defined(DEDICATED)
				bone_on_ground = G2_BoneOnGround(e.currentOrigin, goalBase, test_maxs);
#else
				bone_on_ground = G2_BoneOnGround(e.currentOrigin, testMins, testMaxs, params->me);
#endif
			}

			if (!bone.epVelocity[0] && !bone.epVelocity[1] && !bone.epVelocity[2])
			{ //nothing to do if we have no velocity even after gravity.
#ifdef SP_GAME
		//nothing to do if we have no velocity even after gravity.
				VectorCopy(used_origin, goalSpot);
				return true;
			}

			//get the projected origin based on velocity.
			VectorMA(used_origin, vel_scaling, bone.epVelocity, projected_origin);
#else
#ifdef DEDICATED
		//nothing to do if we have no velocity even after gravity.
				VectorCopy(e.currentOrigin, goal_spot);
#else
				VectorCopy(e.currentOrigin, goalSpot);
#endif
				return true;
			}

			//get the projected origin based on velocity.
			VectorMA(e.currentOrigin, vel_scaling, bone.epVelocity, projected_origin);
#endif

			//scale it down based on mass
			VectorScale(bone.epVelocity, 1.0f - mass, bone.epVelocity);

			VectorCopy(bone.epVelocity, v_norm);
#ifdef REND2
			v_total = VectorNormalize(v_norm);
#else
			float v_total = VectorNormalize(v_norm);
#endif

			if (v_total < 1 && bone_on_ground)
			{ //we've pretty much stopped moving anyway, just clear it out then.
				//we've pretty much stopped moving anyway, just clear it out then.
				VectorClear(bone.epVelocity);
				bone.epGravFactor = 0;
#ifdef SP_GAME
				VectorCopy(used_origin, goalSpot);
				return true;
			}

			Rag_Trace(&tr, used_origin, testMins, testMaxs, projected_origin, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
#elif defined(DEDICATED)
				VectorCopy(e.currentOrigin, goal_spot);
				return true;
			}

			Rag_Trace(&tr, e.currentOrigin, goalBase, test_maxs, projected_origin, RAG_MASK);
#elif defined(REND2)
				VectorCopy(e.currentOrigin, goalSpot);
				return true;
		}

			Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, projected_origin, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
#else
				VectorCopy(e.currentOrigin, goalSpot);
				return true;
		}
			Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, projected_origin, params->me, RAG_MASK);
#endif

			if (tr.startsolid || tr.allsolid)
			{ //can't go anywhere from here
				//can't go anywhere from here
				return false;
			}

			//Go ahead and set it to the trace endpoint regardless of what it hit
#ifdef DEDICATED
			VectorCopy(tr.endpos, goal_spot);
#else
			VectorCopy(tr.endpos, goalSpot);
#endif

			if (tr.fraction == 1.0f)
			{ //Nothing was in the way.
				//Nothing was in the way.
				return true;
			}

			if (bounce)
			{
				v_total *= bounce; //scale it by bounce

				VectorScale(tr.plane.normal, v_total, v_norm); //scale the trace plane normal by the bounce factor

				if (v_norm[2] > 0)
				{
					bone.epGravFactor -= v_norm[2] * (1.0f - mass); //The lighter it is the more gravity will be reduced by bouncing vertically.
					//The lighter it is the more gravity will be reduced by bouncing vertically.
					if (bone.epGravFactor < 0)
					{
						bone.epGravFactor = 0;
					}
				}

				VectorAdd(bone.epVelocity, v_norm, bone.epVelocity); //add it into the existing velocity.

				//I suppose it could be sort of neat to make a game callback here to actual do stuff
				//when bones slam into things. But it could be slow too.
				/*
				if (tr.entityNum != ENTITYNUM_NONE && ent->touch)
				{ //then call the touch function
					ent->touch(ent, &g_entities[tr.entityNum], &tr);
				}
				*/
			}
			else
			{ //if no bounce, kill when it hits something.
				//if no bounce, kill when it hits something.
				bone.epVelocity[0] = 0;
				bone.epVelocity[1] = 0;

				if (!gravity)
				{
					bone.epVelocity[2] = 0;
				}
			}
			return true;
		}

#ifdef _DEBUG_BONE_NAMES
#ifdef SP_GAME
		static inline void G2_RagDebugBox(vec3_t mins, vec3_t maxs, int duration)
		{
			return; //do something
		}

		static inline void G2_RagDebugLine(vec3_t start, vec3_t end, int time, int color, int radius)
		{
			return; //do something
		}
#elif defined(DEDICATED)
		static void G2_RagDebugBox(vec3_t mins, vec3_t maxs, int duration)
		{}

		static void G2_RagDebugLine(vec3_t start, vec3_t end, int time, int color, int radius)
		{}
#elif defined(REND2)
		static inline void G2_RagDebugBox(vec3_t mins, vec3_t maxs, int duration)
		{
			if (!ri.CGVMLoaded())
				return;

			ragCallbackDebugBox_t* callData = (ragCallbackDebugBox_t*)ri.GetSharedMemory();

			callData->duration = duration;
			VectorCopy(mins, callData->mins);
			VectorCopy(maxs, callData->maxs);

			ri.CGVM_RagCallback(RAG_CALLBACK_DEBUGBOX);
		}

		static inline void G2_RagDebugLine(vec3_t start, vec3_t end, int time, int color, int radius)
		{
			if (!ri.CGVMLoaded())
				return;

			ragCallbackDebugLine_t* callData = (ragCallbackDebugLine_t*)ri.GetSharedMemory();

			VectorCopy(start, callData->start);
			VectorCopy(end, callData->end);
			callData->time = time;
			callData->color = color;
			callData->radius = radius;

			ri.CGVM_RagCallback(RAG_CALLBACK_DEBUGLINE);
		}
#else
		static void G2_RagDebugBox(vec3_t mins, vec3_t maxs, const int duration)
		{
			if (!ri.CGVMLoaded())
				return;

			const auto call_data = reinterpret_cast<ragCallbackDebugBox_t*>(ri.GetSharedMemory());

			call_data->duration = duration;
			VectorCopy(mins, call_data->mins);
			VectorCopy(maxs, call_data->maxs);

			ri.CGVM_RagCallback(RAG_CALLBACK_DEBUGBOX);
		}

		static void G2_RagDebugLine(vec3_t start, vec3_t end, const int time, const int color, const int radius)
		{
			if (!ri.CGVMLoaded())
				return;

			const auto call_data = reinterpret_cast<ragCallbackDebugLine_t*>(ri.GetSharedMemory());

			VectorCopy(start, call_data->start);
			VectorCopy(end, call_data->end);
			call_data->time = time;
			call_data->color = color;
			call_data->radius = radius;

			ri.CGVM_RagCallback(RAG_CALLBACK_DEBUGLINE);
		}
#endif
#endif

#if defined(SP_GAME) && !defined(REND2)
		extern mdxaBone_t worldMatrix;
#else
#endif

#ifdef SP_GAME
		void G2_RagGetBoneBasePoseMatrixLow(const CGhoul2Info & ghoul2, const int bone_num, const mdxaBone_t & boneMatrix, mdxaBone_t & retMatrix, vec3_t scale);
		void G2_RagGetAnimMatrix(CGhoul2Info & ghoul2, const int bone_num, mdxaBone_t & matrix, const int frame);
#else
		void G2_RagGetBoneBasePoseMatrixLow(const CGhoul2Info & ghoul2, const int boneNum, const mdxaBone_t & boneMatrix, mdxaBone_t & retMatrix, vec3_t scale);
		void G2_RagGetAnimMatrix(CGhoul2Info & ghoul2, const int boneNum, mdxaBone_t & matrix, const int frame);
#endif

#ifndef REND2
		static void G2_RagGetWorldAnimMatrix(CGhoul2Info & ghoul2, const boneInfo_t & bone, CRagDollUpdateParams * params, mdxaBone_t & retMatrix)
		{
			static mdxaBone_t true_base_matrix, base_bone_matrix;

			//get matrix for the settleFrame to use as an ideal
			G2_RagGetAnimMatrix(ghoul2, bone.boneNumber, true_base_matrix, params->settleFrame);
			assert(bone.hasAnimFrameMatrix == params->settleFrame);

			G2_RagGetBoneBasePoseMatrixLow(ghoul2, bone.boneNumber,
				true_base_matrix, base_bone_matrix, params->scale);

			//Use params to multiply world coordinate/dir matrix into the
			//bone matrix and give us a useable world position
			Multiply_3x4Matrix(&retMatrix, &worldMatrix, &base_bone_matrix);

			assert(!Q_isnan(retMatrix.matrix[2][3]));
		}
#else
		static inline void G2_RagGetWorldAnimMatrix(CGhoul2Info & ghoul2, boneInfo_t & bone, CRagDollUpdateParams * params, mdxaBone_t & retMatrix)
		{
			static mdxaBone_t trueBaseMatrix, baseBoneMatrix;

			//get matrix for the settleFrame to use as an ideal
			G2_RagGetAnimMatrix(ghoul2, bone.boneNumber, trueBaseMatrix, params->settleFrame);
			assert(bone.hasAnimFrameMatrix == params->settleFrame);

			G2_RagGetBoneBasePoseMatrixLow(ghoul2, bone.boneNumber,
				trueBaseMatrix, baseBoneMatrix, params->scale);

			//Use params to multiply world coordinate/dir matrix into the
			//bone matrix and give us a useable world position
			Mat3x4_Multiply(&retMatrix, &worldMatrix, &baseBoneMatrix);

			assert(!Q_isnan(retMatrix.matrix[2][3]));
		}
#endif

		//get the current pelvis Z direction and the base anim matrix Z direction
		//so they can be compared and used to offset -rww
#ifndef SP_GAME
		void G2_GetBoltMatrixLow(CGhoul2Info & ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t & retMatrix);
#elif !defined(REND2)
		static void G2_RagGetPelvisLumbarOffsets(CGhoul2Info & ghoul2, CRagDollUpdateParams * params, vec3_t & pos, vec3_t & dir, vec3_t & anim_pos, vec3_t & anim_dir)
		{
#else
		static inline void G2_RagGetPelvisLumbarOffsets(CGhoul2Info & ghoul2, CRagDollUpdateParams * params, vec3_t & pos, vec3_t & dir, vec3_t & animPos, vec3_t & animDir)
		{
#endif
#ifdef SP_GAME
			static mdxaBone_t final;
			static mdxaBone_t x;
			//	static mdxaBone_t *unused1, *unused2;
			//static vec3_t lumbarPos;

			assert(ghoul2.animModel);
#endif

#if defined(SP_GAME) && !defined(REND2)
			const int boneIndex = G2_Find_Bone(&ghoul2, ghoul2.mBlist, "pelvis");
#elif defined(SP_GAME)
			int boneIndex = G2_Find_Bone(&ghoul2, ghoul2.mBlist, "pelvis");
#elif !defined(REND2)
			static void G2_RagGetPelvisLumbarOffsets(CGhoul2Info & ghoul2, CRagDollUpdateParams * params, vec3_t pos, vec3_t dir, vec3_t anim_pos, vec3_t anim_dir)
			{
#else
			static inline void G2_RagGetPelvisLumbarOffsets(CGhoul2Info & ghoul2, CRagDollUpdateParams * params, vec3_t pos, vec3_t dir, vec3_t animPos, vec3_t animDir)
			{
#endif
#ifndef SP_GAME
				static mdxaBone_t final;
				static mdxaBone_t x;
				//	static mdxaBone_t *unused1, *unused2;
				//static vec3_t lumbarPos;

				assert(ghoul2.animModel);
				int boneIndex = G2_Find_Bone(ghoul2.animModel, ghoul2.mBlist, "pelvis");
#endif
				assert(boneIndex != -1);

				G2_RagGetWorldAnimMatrix(ghoul2, ghoul2.mBlist[boneIndex], params, final);
#ifdef SP_GAME
#ifdef REND2
				G2API_GiveMeVectorFromMatrix(final, ORIGIN, animPos);
				G2API_GiveMeVectorFromMatrix(final, POSITIVE_X, animDir);

				//We have the anim matrix pelvis pos now, so get the normal one as well
				int bolt = G2API_AddBolt(&ghoul2, "pelvis");
#else
				G2API_GiveMeVectorFromMatrix(final, ORIGIN, anim_pos);
				G2API_GiveMeVectorFromMatrix(final, POSITIVE_X, anim_dir);

				//We have the anim matrix pelvis pos now, so get the normal one as well
				const int bolt = G2API_AddBolt(&ghoul2, "pelvis");
#endif
#else
#ifdef REND2
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, animPos);
				G2API_GiveMeVectorFromMatrix(&final, POSITIVE_X, animDir);
#else
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, anim_pos);
				G2API_GiveMeVectorFromMatrix(&final, POSITIVE_X, anim_dir);
#endif

				//We have the anim matrix pelvis pos now, so get the normal one as well
				const int bolt = G2_Add_Bolt(&ghoul2, ghoul2.mBltlist, ghoul2.mSlist, "pelvis");
#endif
				G2_GetBoltMatrixLow(ghoul2, bolt, params->scale, x);
#ifndef REND2
				Multiply_3x4Matrix(&final, &worldMatrix, &x);
#else
				Mat3x4_Multiply(&final, &worldMatrix, &x);
#endif
#ifdef SP_GAME
				G2API_GiveMeVectorFromMatrix(final, ORIGIN, pos);
				G2API_GiveMeVectorFromMatrix(final, POSITIVE_X, dir);

				/*
				//now get lumbar
				boneIndex = G2_Find_Bone(ghoul2.animModel, ghoul2.mBlist, "lower_lumbar");
				assert(boneIndex != -1);

				G2_RagGetWorldAnimMatrix(ghoul2, ghoul2.mBlist[boneIndex], params, final);
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, lumbarPos);

				VectorSubtract(animPos, lumbarPos, animDir);
				VectorNormalize(animDir);

				//We have the anim matrix lumbar dir now, so get the normal one as well
				G2_GetBoneMatrixLow(ghoul2, boneIndex, params->scale, final, unused1, unused2);
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, lumbarPos);

				VectorSubtract(pos, lumbarPos, dir);
				VectorNormalize(dir);
				*/
			}
#else
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, pos);
				G2API_GiveMeVectorFromMatrix(&final, POSITIVE_X, dir);

				/*
				//now get lumbar
				boneIndex = G2_Find_Bone(ghoul2.animModel, ghoul2.mBlist, "lower_lumbar");
				assert(boneIndex != -1);

				G2_RagGetWorldAnimMatrix(ghoul2, ghoul2.mBlist[boneIndex], params, final);
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, lumbarPos);

				VectorSubtract(animPos, lumbarPos, animDir);
				VectorNormalize(animDir);

				//We have the anim matrix lumbar dir now, so get the normal one as well
				G2_GetBoneMatrixLow(ghoul2, boneIndex, params->scale, final, unused1, unused2);
				G2API_GiveMeVectorFromMatrix(&final, ORIGIN, lumbarPos);

				VectorSubtract(pos, lumbarPos, dir);
				VectorNormalize(dir);
				*/
			}
#endif

#ifdef REND2
			static bool G2_RagDollSettlePositionNumeroTrois(CGhoul2Info_v & ghoul2_v, const vec3_t currentOrg, CRagDollUpdateParams * params, int curTime)
			{ //now returns true if any bone was in solid, otherwise false
				int ignoreNum = params->me;
				static int i;
				static vec3_t goalSpot;
				static trace_t tr;
#endif
#if defined(SP_GAME) && defined(REND2)
				static trace_t solidTr;
#endif
#ifdef REND2
				//static trace_t solidTr;
				static int k;
				static const float velocityDampening = 1.0f;
				static const float velocityMultiplier = 60.0f;
				static vec3_t testMins;
				static vec3_t testMaxs;
				vec3_t velDir;
				static bool startSolid;
				bool anySolid = false;
				static mdxaBone_t worldBaseMatrix;
				static vec3_t parentOrigin;
				static vec3_t basePos;
				static vec3_t entScale;
				static bool hasDaddy;
				static bool hasBasePos;
				static vec3_t animPelvisDir, pelvisDir, animPelvisPos, pelvisPos;

				//Maybe customize per-bone?
				static const float gravity = 3.0f;
				static const float mass = 0.09f;
				static const float bounce = 0.0f;//1.3f;
				//Bouncing and stuff unfortunately does not work too well at the moment.
				//Need to keep a seperate "physics origin" or make the filthy solve stuff
				//better.

				bool inAir = false;
#else
				static bool G2_RagDollSettlePositionNumeroTrois(CGhoul2Info_v & ghoul2_v, CRagDollUpdateParams * params, const int curTime)
				{ //now returns true if any bone was in solid, otherwise false
#endif
#if defined(SP_GAME) && !defined(REND2)
	//now returns true if any bone was in solid, otherwise false
					const int ignore_num = params->me;
					static int i;
					static vec3_t goalSpot;
					static trace_t tr;
					static trace_t solid_tr;
#elif !defined(REND2)
					static int i;
					static vec3_t goal_spot;
					static trace_t tr;
#endif
#ifndef REND2
					//static trace_t solidTr;
					static int k;
					vec3_t vel_dir;
					static bool start_solid;
					bool any_solid = false;
#endif
#if defined(SP_GAME) && !defined(REND2)
					static vec3_t base_pos;
#elif !defined(REND2)
					static mdxaBone_t world_base_matrix;
#endif
#ifndef REND2
					static vec3_t entScale;
					static bool has_daddy;
					static bool has_base_pos;
					static vec3_t anim_pelvis_dir, pelvis_dir, anim_pelvis_pos, pelvis_pos;

					//Maybe customize per-bone?
					//Bouncing and stuff unfortunately does not work too well at the moment.
					//Need to keep a seperate "physics origin" or make the filthy solve stuff
					//better.

					bool in_air = false;
#endif

					if (params->velocity[0] || params->velocity[1] || params->velocity[2])
					{
#ifdef REND2
						inAir = true;
#else
						in_air = true;
#endif
					}

					if (!params->scale[0] && !params->scale[1] && !params->scale[2])
					{
						VectorSet(entScale, 1.0f, 1.0f, 1.0f);
					}
					else
					{
						VectorCopy(params->scale, entScale);
					}

					if (broadsword_ragtobase &&
						broadsword_ragtobase->integer > 1)
					{
#ifdef REND2
						//grab the pelvis directions to offset base positions for bones
						G2_RagGetPelvisLumbarOffsets(ghoul2_v[0], params, pelvisPos, pelvisDir, animPelvisPos,
							animPelvisDir);

						//don't care about the pitch offsets
						pelvisDir[2] = 0;
						animPelvisDir[2] = 0;

						//just convert to angles now, that's all we'll ever use them for
						vectoangles(pelvisDir, pelvisDir);
						vectoangles(animPelvisDir, animPelvisDir);
					}

					for (i = 0; i < numRags; i++)
					{
#else
						G2_RagGetPelvisLumbarOffsets(ghoul2_v[0], params, pelvis_pos, pelvis_dir, anim_pelvis_pos,
							anim_pelvis_dir);

						//don't care about the pitch offsets
						pelvis_dir[2] = 0;
						anim_pelvis_dir[2] = 0;

						//just convert to angles now, that's all we'll ever use them for
						vectoangles(pelvis_dir, pelvis_dir);
						vectoangles(anim_pelvis_dir, anim_pelvis_dir);
					}

					for (i = 0; i < numRags; i++)
					{
#ifdef SP_GAME
						static vec3_t parent_origin;
						static vec3_t testMaxs;
						static vec3_t testMins;
#else
						static vec3_t base_pos;
						static vec3_t parent_origin;
						static vec3_t test_maxs;
						static vec3_t test_mins;
#endif
						static constexpr float velocity_multiplier = 60.0f;
						static constexpr float velocity_dampening = 1.0f;
#endif
						boneInfo_t& bone = *ragBoneData[i];
						SRagEffector& e = ragEffectors[i];

#ifdef REND2
						if (inAir)
						{
#else
						if (in_air)
						{
#endif
							bone.airTime = curTime + 30;
						}

						if (bone.RagFlags & RAG_PCJ_PELVIS)
						{
#ifdef REND2
							VectorSet(goalSpot, params->position[0], params->position[1], (params->position[2] + DEFAULT_MINS_2) + ((bone.radius * entScale[2]) + 2));

							VectorSubtract(goalSpot, e.currentOrigin, desiredPelvisOffset);
#elif defined(SP_GAME)
							VectorSet(goalSpot, params->position[0], params->position[1],
								params->position[2] + DEFAULT_MINS_2 + (bone.radius * entScale[2] + 2));

							VectorSubtract(goalSpot, e.currentOrigin, desiredPelvisOffset);
#else
							VectorSet(goal_spot, params->position[0], params->position[1], params->position[2] + DEFAULT_MINS_2 + (bone.radius * entScale[2] + 2));

							VectorSubtract(goal_spot, e.currentOrigin, desiredPelvisOffset);
#endif
							haveDesiredPelvisOffset = true;
							VectorCopy(e.currentOrigin, bone.lastPosition);
							continue;
						}

						if (!(bone.RagFlags & RAG_EFFECTOR))
						{
							continue;
						}

						if (bone.hasOverGoal)
						{ //api call was made to override the goal spot
#if defined(SP_GAME) || defined(REND2)
			//api call was made to override the goal spot
							VectorCopy(bone.overGoalSpot, goalSpot);
#else
							VectorCopy(bone.overGoalSpot, goal_spot);
#endif
							bone.solidCount = 0;
							for (k = 0; k < 3; k++)
							{
#ifdef REND2
								e.desiredDirection[k] = (goalSpot[k] - e.currentOrigin[k]);
								e.desiredDirection[k] += (velocityMultiplier * bone.velocityEffector[k]);
								bone.velocityEffector[k] *= velocityDampening;
#else
#ifdef SP_GAME
								e.desiredDirection[k] = goalSpot[k] - e.currentOrigin[k];
#else
								e.desiredDirection[k] = goal_spot[k] - e.currentOrigin[k];
#endif
								e.desiredDirection[k] += velocity_multiplier * bone.velocityEffector[k];
								bone.velocityEffector[k] *= velocity_dampening;
#endif
							}
							VectorCopy(e.currentOrigin, bone.lastPosition);

							continue;
						}

#if defined(SP_GAME) || defined(REND2)
						VectorSet(testMins, -e.radius * entScale[0], -e.radius * entScale[1], -e.radius * entScale[2]);
						VectorSet(testMaxs, e.radius * entScale[0], e.radius * entScale[1], e.radius * entScale[2]);
#else
						VectorSet(test_mins, -e.radius * entScale[0], -e.radius * entScale[1], -e.radius * entScale[2]);
						VectorSet(test_maxs, e.radius * entScale[0], e.radius * entScale[1], e.radius * entScale[2]);
#endif

						assert(ghoul2_v[0].mBoneCache);

#ifndef REND2
						//get the parent bone's position
						has_daddy = false;
#else
						hasDaddy = false;
#endif
						if (bone.boneNumber)
						{
							assert(ghoul2_v[0].animModel);
							assert(ghoul2_v[0].aHeader);

							if (bone.parentBoneIndex == -1)
							{
#ifdef REND2
								mdxaSkel_t* skel = nullptr;
								mdxaSkelOffsets_t* offsets = nullptr;
								int bParentIndex = 0, bParentListIndex = -1;

								offsets = (mdxaSkelOffsets_t*)((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t));
								skel = (mdxaSkel_t*)((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t) + offsets->offsets[bone.boneNumber]);

								bParentIndex = skel->parent;

								while (bParentIndex > 0)
								{ //go upward through hierarchy searching for the first parent that is a rag bone
									skel = (mdxaSkel_t*)((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t) + offsets->offsets[bParentIndex]);
									bParentIndex = skel->parent;
									bParentListIndex = G2_Find_Bone(ghoul2_v[0].animModel, ghoul2_v[0].mBlist, skel->name);

									if (bParentListIndex != -1)
									{
										boneInfo_t& pbone = ghoul2_v[0].mBlist[bParentListIndex];
#else
#if defined(SP_GAME) || defined(DEDICATED)
								int b_parent_list_index = -1;
#else
								int bParentListIndex = -1;
#endif

								auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t));
								auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t) + offsets->offsets[bone.
									boneNumber]);

								int b_parent_index = skel->parent;

								while (b_parent_index > 0)
								{ //go upward through hierarchy searching for the first parent that is a rag bone
									//go upward through hierarchy searching for the first parent that is a rag bone
									skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2_v[0].aHeader + sizeof(mdxaHeader_t) + offsets->offsets[
										b_parent_index]);
									b_parent_index = skel->parent;
#ifdef SP_GAME
									b_parent_list_index = G2_Find_Bone(&ghoul2_v[0], ghoul2_v[0].mBlist, skel->name);
#elif defined(DEDICATED)
									b_parent_list_index = G2_Find_Bone(ghoul2_v[0].animModel, ghoul2_v[0].mBlist, skel->name);
#endif

#if defined(SP_GAME) || defined(DEDICATED)
									if (b_parent_list_index != -1)
									{
										const boneInfo_t& pbone = ghoul2_v[0].mBlist[b_parent_list_index];
#else
									bParentListIndex = G2_Find_Bone(ghoul2_v[0].animModel, ghoul2_v[0].mBlist, skel->name);

									if (bParentListIndex != -1)
									{
										const boneInfo_t& pbone = ghoul2_v[0].mBlist[bParentListIndex];
#endif
#endif
										if (pbone.flags & BONE_ANGLES_RAGDOLL)
										{ //valid rag bone
											//valid rag bone
											break;
										}
									}

#if defined(_CONSOLE) || defined(_JK2EXE)
									//didn't work out, reset to -1 again
									b_parent_list_index = -1;
									}

								bone.parentBoneIndex = b_parent_list_index;
#else
									bParentListIndex = -1;
								}

								bone.parentBoneIndex = bParentListIndex;
#endif
									}

							if (bone.parentBoneIndex != -1)
							{
#ifndef REND2
								const boneInfo_t& pbone = ghoul2_v[0].mBlist[bone.parentBoneIndex];
#else
								boneInfo_t& pbone = ghoul2_v[0].mBlist[bone.parentBoneIndex];
#endif

								if (pbone.flags & BONE_ANGLES_RAGDOLL)
								{ //has origin calculated for us already
#ifndef REND2
					//has origin calculated for us already
									VectorCopy(ragEffectors[pbone.ragIndex].currentOrigin, parent_origin);
									has_daddy = true;
								}
							}
								}

						//get the position this bone would be in if we were in the desired frame
						has_base_pos = false;
#else
									VectorCopy(ragEffectors[pbone.ragIndex].currentOrigin, parentOrigin);
									hasDaddy = true;
							}
						}
						}

						//get the position this bone would be in if we were in the desired frame
						hasBasePos = false;
#endif
						if (broadsword_ragtobase &&
							broadsword_ragtobase->integer)
						{
#ifdef REND2
							vec3_t v, a;
							float f = 0.0f;

							G2_RagGetWorldAnimMatrix(ghoul2_v[0], bone, params, worldBaseMatrix);
#ifdef SP_GAME
							G2API_GiveMeVectorFromMatrix(worldBaseMatrix, ORIGIN, basePos);
#else
							G2API_GiveMeVectorFromMatrix(&worldBaseMatrix, ORIGIN, basePos);
#endif
#else
#ifdef SP_GAME
							static mdxaBone_t world_base_matrix;
#endif
							G2_RagGetWorldAnimMatrix(ghoul2_v[0], bone, params, world_base_matrix);

#ifdef SP_GAME
							G2API_GiveMeVectorFromMatrix(world_base_matrix, ORIGIN, base_pos);
#else
							G2API_GiveMeVectorFromMatrix(&world_base_matrix, ORIGIN, base_pos);
#endif
#endif

							if (broadsword_ragtobase->integer > 1)
							{
#ifndef REND2
								vec3_t a;
								vec3_t v;
								float fa = AngleNormalize180(anim_pelvis_dir[YAW] - pelvis_dir[YAW]);
								const float d = fa - bone.offsetRotation;
#endif

#if defined(SP_GAME) && !defined(REND2)
								constexpr float tolerance = 16.0f;

								if (d > tolerance ||
									d < -tolerance)
								{
#elif defined(REND2)
								float fa = AngleNormalize180(animPelvisDir[YAW] - pelvisDir[YAW]);
								float d = fa - bone.offsetRotation;
#endif

#if defined(SP_GAME) && defined(REND2)
								const float tolerance = 16.0f;

								if (d > tolerance || d < -tolerance)
								{ //don't update unless x degrees away from the ideal to avoid moving goal spots too much if pelvis rotates
#elif !defined(SP_GAME)
								if (d > 16.0f ||
									d < -16.0f)
								{ //don't update unless x degrees away from the ideal to avoid moving goal spots too much if pelvis rotates
#endif
					//don't update unless x degrees away from the ideal to avoid moving goal spots too much if pelvis rotates
									bone.offsetRotation = fa;
								}
								else
								{
									fa = bone.offsetRotation;
								}
#ifdef REND2
								//Rotate the point around the pelvis based on the offsets between pelvis positions
								VectorSubtract(basePos, animPelvisPos, v);
								f = VectorLength(v);
								vectoangles(v, a);
								a[YAW] -= fa;
								AngleVectors(a, v, 0, 0);
								VectorNormalize(v);
								VectorMA(animPelvisPos, f, v, basePos);

								//re-orient the position of the bone to the current position of the pelvis
								VectorSubtract(basePos, animPelvisPos, v);
								//push the spots outward? (to stretch the skeleton more)
								//v[0] *= 1.5f;
								//v[1] *= 1.5f;
								VectorAdd(pelvisPos, v, basePos);
								}
							hasBasePos = true;
								}

						//Are we in solid?
						if (hasDaddy)
						{
							Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, parentOrigin, ignoreNum, RAG_MASK, G2_NOCOLLIDE, 0);
						}
						else
						{
							Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, params->position, ignoreNum, RAG_MASK, G2_NOCOLLIDE, 0);
#else
								VectorSubtract(base_pos, anim_pelvis_pos, v);
								const float f = VectorLength(v);
								vectoangles(v, a);
								a[YAW] -= fa;
								AngleVectors(a, v, nullptr, nullptr);
								VectorNormalize(v);
								VectorMA(anim_pelvis_pos, f, v, base_pos);

								//re-orient the position of the bone to the current position of the pelvis
								VectorSubtract(base_pos, anim_pelvis_pos, v);
								//push the spots outward? (to stretch the skeleton more)
								//v[0] *= 1.5f;
								//v[1] *= 1.5f;
								VectorAdd(pelvis_pos, v, base_pos);
						}
							has_base_pos = true;
							}

						//Are we in solid?
						if (has_daddy)
						{
#ifdef SP_GAME
							Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, parent_origin, ignore_num, RAG_MASK, G2_NOCOLLIDE, 0);
						}
						else
						{
							Rag_Trace(&tr, e.currentOrigin, testMins, testMaxs, params->position, ignore_num, RAG_MASK, G2_NOCOLLIDE, 0);
#elif defined(DEDICATED)
							Rag_Trace(&tr, e.currentOrigin, test_mins, test_maxs, parent_origin, RAG_MASK);
						}
						else
						{
							Rag_Trace(&tr, e.currentOrigin, test_mins, test_maxs, params->position, RAG_MASK);
#else
							Rag_Trace(&tr, e.currentOrigin, test_mins, test_maxs, parent_origin, params->me, RAG_MASK);
						}
						else
						{
							Rag_Trace(&tr, e.currentOrigin, test_mins, test_maxs, params->position, params->me, RAG_MASK);
#endif
#endif
						}

						if (tr.startsolid || tr.allsolid || tr.fraction != 1.0f)
						{ //currently in solid, see what we can do about it
#ifdef REND2
							vec3_t vSub;

							startSolid = true;
							anySolid = true;

							if (hasBasePos)// && bone.solidCount < 32)
							{ //only go to the base pos for slightly in solid bones
								VectorCopy(basePos, goalSpot);
								goalSpot[2] = (params->position[2] - 23) - testMins[2];
							}
							else
							{ //if deep in solid want to try to rise up out of solid before hinting back to base
								VectorSubtract(e.currentOrigin, params->position, vSub);
								VectorNormalize(vSub);
								VectorMA(params->position, 40.0f, vSub, goalSpot);

								//should be 1 unit above the ground taking bounding box sizes into account
								goalSpot[2] = (params->position[2] - 23) - testMins[2];
							}

							//Trace from the entity origin in the direction between the origin and current bone position to
							//find a good eventual goal position
							Rag_Trace(&tr, params->position, testMins, testMaxs, goalSpot, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
							VectorCopy(tr.endpos, goalSpot);
						}
						else
						{
							startSolid = false;

							//Hint the bone back to the base origin
							if (hasDaddy || hasBasePos)
							{
								if (hasBasePos)
								{
									VectorSubtract(basePos, e.currentOrigin, velDir);
								}
								else
								{
									VectorSubtract(e.currentOrigin, parentOrigin, velDir);
								}
							}
							else
							{
								VectorSubtract(e.currentOrigin, params->position, velDir);
							}

							if (VectorLength(velDir) > 2.0f)
							{ //don't bother if already close
								VectorNormalize(velDir);
								VectorScale(velDir, 8.0f, velDir);
								velDir[2] = 0; //don't want to nudge on Z, the gravity will take care of things.
								VectorAdd(bone.epVelocity, velDir, bone.epVelocity);
#else
			//currently in solid, see what we can do about it
							start_solid = true;
							any_solid = true;

							if (has_base_pos) // && bone.solidCount < 32)
							{
								//only go to the base pos for slightly in solid bones
#ifdef SP_GAME
								VectorCopy(base_pos, goalSpot);
								goalSpot[2] = params->position[2] - 23 - testMins[2];
#else
								VectorCopy(base_pos, goal_spot);
								goal_spot[2] = params->position[2] - 23 - test_mins[2];
#endif
							}
							else
							{
								vec3_t v_sub;
								//if deep in solid want to try to rise up out of solid before hinting back to base
								VectorSubtract(e.currentOrigin, params->position, v_sub);
								VectorNormalize(v_sub);
#ifdef SP_GAME
								VectorMA(params->position, 40.0f, v_sub, goalSpot);

								//should be 1 unit above the ground taking bounding box sizes into account
								goalSpot[2] = params->position[2] - 23 - testMins[2];
							}

							//Trace from the entity origin in the direction between the origin and current bone position to
							//find a good eventual goal position
							Rag_Trace(&tr, params->position, testMins, testMaxs, goalSpot, params->me, RAG_MASK, G2_NOCOLLIDE, 0);
							VectorCopy(tr.endpos, goalSpot);
#else
								VectorMA(params->position, 40.0f, v_sub, goal_spot);

								//should be 1 unit above the ground taking bounding box sizes into account
								goal_spot[2] = params->position[2] - 23 - test_mins[2];
							}

#ifdef DEDICATED
							//Trace from the entity origin in the direction between the origin and current bone position to
							//find a good eventual goal position
							Rag_Trace(&tr, params->position, test_mins, test_maxs, goal_spot, RAG_MASK);
#else
							Rag_Trace(&tr, params->position, test_mins, test_maxs, goal_spot, params->me, RAG_MASK);
#endif
							VectorCopy(tr.endpos, goal_spot);
#endif
						}
						else
						{
							static constexpr float bounce = 0.0f;
							static constexpr float mass = 0.09f;
							static constexpr float gravity = 3.0f;
							start_solid = false;

							//Hint the bone back to the base origin
							if (has_daddy || has_base_pos)
							{
								if (has_base_pos)
								{
									VectorSubtract(base_pos, e.currentOrigin, vel_dir);
								}
								else
								{
									VectorSubtract(e.currentOrigin, parent_origin, vel_dir);
								}
							}
							else
							{
								VectorSubtract(e.currentOrigin, params->position, vel_dir);
							}

							if (VectorLength(vel_dir) > 2.0f)
							{ //don't bother if already close
								//don't bother if already close
								VectorNormalize(vel_dir);
								VectorScale(vel_dir, 8.0f, vel_dir);
								vel_dir[2] = 0; //don't want to nudge on Z, the gravity will take care of things.
								VectorAdd(bone.epVelocity, vel_dir, bone.epVelocity);
#endif
							}

							//Factor the object's velocity into the bone's velocity, by pushing the bone
							//opposite the velocity to give the apperance the lighter limbs are being "dragged"
							//behind those of greater mass.
							if (bone.RagFlags & RAG_BONE_LIGHTWEIGHT)
							{
								vec3_t vel;
#ifdef REND2
								float vellen = 0.0f;
#endif

								VectorCopy(params->velocity, vel);

								//Scale down since our velocity scale is different from standard game physics
								VectorScale(vel, 0.5f, vel);

#ifndef REND2
								const float vellen = VectorLength(vel);
#else
								vellen = VectorLength(vel);
#endif

								if (vellen > 64.0f)
								{ //cap it off
									//cap it off
									VectorScale(vel, 64.0f / vellen, vel);
								}

								//Invert the velocity so we go opposite the heavier parts and drag behind
								VectorInverse(vel);

								if (vel[2])
								{ //want to override entirely instead then
									//want to override entirely instead then
									VectorCopy(vel, bone.epVelocity);
								}
								else
								{
									VectorAdd(bone.epVelocity, vel, bone.epVelocity);
								}
							}

#ifdef SP_GAME
							//We're not in solid so we can apply physics freely now.
							if (!G2_ApplyRealBonePhysics(bone, e, params, goalSpot, nullptr, testMins, testMaxs,
								gravity, mass, bounce))
							{
								//if this is the case then somehow we failed to apply physics/get a good goal spot, just use the ent origin
								VectorCopy(params->position, goalSpot);
#ifdef REND2
							}
						}

						//Set this now so we know what to do for angle limiting
						if (startSolid)
						{
							bone.solidCount++;

							Rag_Trace(&solidTr, params->position, testMins, testMaxs, e.currentOrigin, ignoreNum, RAG_MASK, G2_NOCOLLIDE, 0);

							if (solidTr.fraction != 1.0f &&
								(solidTr.plane.normal[0] || solidTr.plane.normal[1]) &&
								(solidTr.plane.normal[2] < 0.1f || solidTr.plane.normal[2] > -0.1f))// && //don't do anything against flat around
								//	e.currentOrigin[2] > pelvisPos[2])
							{ //above pelvis, means not "even" with on ground level
#else
							}
						}

						//Set this now so we know what to do for angle limiting
						if (start_solid)
						{
							bone.solidCount++;

							/*
							if (cgvm)
							{ //make a callback and see if the cgame wants to help us out
								ragCallbackBoneInSolid_t *callData = (ragCallbackBoneInSolid_t *)cl.mSharedMemory;

								VectorCopy(e.currentOrigin, callData->bonePos);
								callData->entNum = params->me;
								callData->solidCount = bone.solidCount;

								VM_Call(cgvm, CG_RAG_CALLBACK, RAG_CALLBACK_BONEINSOLID);
							}
							*/

							Rag_Trace(&solid_tr, params->position, testMins, testMaxs, e.currentOrigin, ignore_num, RAG_MASK,
								G2_NOCOLLIDE, 0);

							if (solid_tr.fraction != 1.0f &&
								(solid_tr.plane.normal[0] || solid_tr.plane.normal[1]) &&
								(solid_tr.plane.normal[2] < 0.1f || solid_tr.plane.normal[2] > -0.1f))
								// && //don't do anything against flat around
								//	e.currentOrigin[2] > pelvisPos[2])
							{
#endif
								//above pelvis, means not "even" with on ground level
								SRagDollEffectorCollision args(e.currentOrigin, tr);
								args.useTracePlane = false;
								params->EffectorCollision(args);
							}
#else
#ifdef REND2
							//We're not in solid so we can apply physics freely now.
							if (!G2_ApplyRealBonePhysics(bone, e, params, goalSpot, testMins, testMaxs,
								gravity, mass, bounce))
							{ //if this is the case then somehow we failed to apply physics/get a good goal spot, just use the ent origin
								VectorCopy(params->position, goalSpot);
							}
						}

						//Set this now so we know what to do for angle limiting
						if (startSolid)
						{
							bone.solidCount++;
#else
							if (!G2_ApplyRealBonePhysics(bone, e, params, goal_spot, test_mins, test_maxs,
								gravity, mass, bounce))
							{ //if this is the case then somehow we failed to apply physics/get a good goal spot, just use the ent origin
								//if this is the case then somehow we failed to apply physics/get a good goal spot, just use the ent origin
								VectorCopy(params->position, goal_spot);
							}
						}

						//Set this now so we know what to do for angle limiting
						if (start_solid)
						{
							bone.solidCount++;
#endif
#endif

#ifdef _DEBUG_BONE_NAMES
							if (bone.solidCount > 64)
							{
#if defined(SP_GAME) && !defined(REND2)
								char* debugBoneName = G2_Get_Bone_Name(&ghoul2V[0], ghoul2V[0].mBlist, bone.boneNumber);
#elif defined(REND2)
								char* debugBoneName = G2_Get_Bone_Name(&ghoul2_v[0], ghoul2_v[0].mBlist, bone.boneNumber);
#endif
#if defined(SP_GAME) || defined(REND2)
								vec3_t absmin, absmax;

								assert(debugBoneName);

								VectorAdd(e.currentOrigin, testMins, absmin);
								VectorAdd(e.currentOrigin, testMaxs, absmax);
#else
								const char* debug_bone_name = G2_Get_Bone_Name(&ghoul2_v[0], ghoul2_v[0].mBlist, bone.boneNumber);
								vec3_t absmin, absmax;

								assert(debug_bone_name);

								VectorAdd(e.currentOrigin, test_mins, absmin);
								VectorAdd(e.currentOrigin, test_maxs, absmax);
#endif
								G2_RagDebugBox(absmin, absmax, 50);

#if defined(SP_GAME) || defined(REND2)
								G2_RagDebugLine(e.currentOrigin, goalSpot, 50, 0x00ff00, 1);
#else
								G2_RagDebugLine(e.currentOrigin, goal_spot, 50, 0x00ff00, 1);
#endif
							}
#endif
						}
						else
						{
							bone.solidCount = 0;
						}

						//Set the desired direction based on the goal position and other factors.
						for (k = 0; k < 3; k++)
						{
#ifdef REND2
							e.desiredDirection[k] = (goalSpot[k] - e.currentOrigin[k]);
#elif defined(SP_GAME)
							e.desiredDirection[k] = goalSpot[k] - e.currentOrigin[k];
#else
							e.desiredDirection[k] = goal_spot[k] - e.currentOrigin[k];
#endif

							if (broadsword_dircap &&
								broadsword_dircap->value)
							{
								float cap = broadsword_dircap->value;

								if (bone.solidCount > 5)
								{
#if defined(_CONSOLE) || defined(_JK2EXE)
									float solid_factor = bone.solidCount * 0.2f;

									if (solid_factor > 16.0f)
									{
										//don't go too high or something ugly might happen
										solid_factor = 16.0f;
									}

									e.desiredDirection[k] *= solid_factor;
#else
									float solidFactor = bone.solidCount * 0.2f;

									if (solidFactor > 16.0f)
									{ //don't go too high or something ugly might happen
										solidFactor = 16.0f;
									}

									e.desiredDirection[k] *= solidFactor;
#endif
									cap *= 8;
								}

								if (e.desiredDirection[k] > cap)
								{
									e.desiredDirection[k] = cap;
								}
								else if (e.desiredDirection[k] < -cap)
								{
									e.desiredDirection[k] = -cap;
								}
							}

#ifndef REND2
							e.desiredDirection[k] += velocity_multiplier * bone.velocityEffector[k];
							e.desiredDirection[k] += flrand(-0.75f, 0.75f) * flrand(-0.75f, 0.75f);

							bone.velocityEffector[k] *= velocity_dampening;
#else
							e.desiredDirection[k] += (velocityMultiplier * bone.velocityEffector[k]);
							e.desiredDirection[k] += (flrand(-0.75f, 0.75f) * flrand(-0.75f, 0.75f));

							bone.velocityEffector[k] *= velocityDampening;
#endif
						}
						VectorCopy(e.currentOrigin, bone.lastPosition);
						}

#ifndef REND2
					return any_solid;
#else
					return anySolid;
#endif
					}

#if defined(SP_GAME) && defined(REND2)
				static float AngleNormZero(float theta)
				{
#else
				static float AngleNormZero(const float theta)
				{
#endif
					float ret = fmodf(theta, 360.0f);
					if (ret < -180.0f)
					{
						ret += 360.0f;
					}
					else if (ret > 180.0f)
					{
						ret -= 360.0f;
					}
					assert(ret >= -180.0f && ret <= 180.0f);
					return ret;
				}

#ifdef REND2
				static inline void G2_BoneSnap(CGhoul2Info_v & ghoul2_v, boneInfo_t & bone, CRagDollUpdateParams * params)
				{
#ifdef SP_GAME
				}

				static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, const int g2_index, const float decay, int frameNum, const vec3_t currentOrg, bool limitAngles, CRagDollUpdateParams * params)
				{
					int i = 0;
#else
					if (!ri.CGVMLoaded() || !params)
					{
						return;
					}

					ragCallbackBoneSnap_t* call_data = (ragCallbackBoneSnap_t*)ri.GetSharedMemory();

					call_data->entNum = params->me;
					strcpy(call_data->boneName, G2_Get_Bone_Name(&ghoul2_v[0], ghoul2_v[0].mBlist, bone.boneNumber));

					ri.CGVM_RagCallback(RAG_CALLBACK_BONESNAP);
				}

				static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, int frameNum, const vec3_t currentOrg, bool limitAngles, CRagDollUpdateParams * params)
				{
					int i = 0;
#endif
#else
#ifdef SP_GAME
				static void G2_BoneSnap(CGhoul2Info_v & ghoul2V, boneInfo_t & bone, CRagDollUpdateParams * params)
				{
					//fixme: add params callback I suppose
				}

				static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, const int g2_index, const float decay, const bool limitAngles, CRagDollUpdateParams * params)
				{
#else
#ifdef DEDICATED
				static void G2_BoneSnap(CGhoul2Info_v & ghoul2_v, const boneInfo_t & bone, const CRagDollUpdateParams * params)
				{}
#else
				static void G2_BoneSnap(CGhoul2Info_v & ghoul2V, const boneInfo_t & bone, const CRagDollUpdateParams * params)
				{
					if (!ri.CGVMLoaded() || !params)
					{
						return;
					}

					const auto call_data = reinterpret_cast<ragCallbackBoneSnap_t*>(ri.GetSharedMemory());

					call_data->entNum = params->me;
					strcpy(call_data->boneName, G2_Get_Bone_Name(&ghoul2V[0], ghoul2V[0].mBlist, bone.boneNumber));

					ri.CGVM_RagCallback(RAG_CALLBACK_BONESNAP);
				}
#endif

				static void G2_RagDollSolve(CGhoul2Info_v & ghoul2_v, const int g2_index, const float decay, const bool limitAngles, const CRagDollUpdateParams
					* params)
				{
#endif
#endif
					CGhoul2Info& ghoul2 = ghoul2_v[g2_index];

					mdxaBone_t N;
					mdxaBone_t P;
					mdxaBone_t temp1;
					mdxaBone_t temp2;
					mdxaBone_t cur_rot;
					mdxaBone_t cur_rot_inv;
#ifdef REND2
					mdxaBone_t gs[3];
					mdxaBone_t enew[3];
#endif

					assert(ghoul2.mFileName[0]);
					boneInfo_v& blist = ghoul2.mBlist;

#ifndef REND2
					// END this is the objective function thing
					for (int i = 0; i < numRags; i++)
					{
#else
					for (i = 0; i < numRags; i++)
					{
#endif
						// these are used for affecting the end result
						boneInfo_t& bone = *ragBoneData[i];
						if (!(bone.RagFlags & RAG_PCJ))
						{
							continue; // not an active ragdoll PCJ
						}
						/* the situation is thus. (the dependent bone is in essence an effector)

							The effector true bone matrix is:
								Ecur = ragBones[depIndex] =
									EntToWorld * [skeletal heirachy1] *
									MyAnimMatrix * ragBasepose[i] * current_rot_matrix * ragBaseposeInv[i] *
									[skeletal heirachy2] * EffectorAnimMatrix * ragBasepose[depIndex]

						My ( sub-i) true bone matrix is:
								M = ragBones[i] = EntToWorld * [skeletal heirachry1] *
								MyAnimMatrix * ragBasepose[i] * current_rot_matrix * ragBaseposeInv[i] * ragBasepose[i]

							Simplifies to:
								M = ragBones[i] = EntToWorld * [skeletal heirachry1] *
								MyAnimMatrix * ragBasepose[i] * current_rot_matrix

							Enew is:

								Enew = M *
									inv(current_rot_matrix) * ragBaseposeInv[i] *
									ragBasepose[i] * new_rot_matrix * ragBaseposeInv[i] *
									inv(M*ragBaseposeInv[i]) * Ecur

							We can simplify a bit:

								Enew = M *
									inv(current_rot_matrix) * ragBaseposeInv[i] *
									ragBasepose[i] * new_rot_matrix * ragBaseposeInv[i] *
									ragBasepose[i] * inv(M) * Ecur

								Enew =
									M * inv(current_rot_matrix) *
									new_rot_matrix * inv(M) * Ecur

							We define P to be:
								P = M * inv(current_rot_matrix)

							We define N to be:
								N = inv(M)

							then it is just:

								Enew= P * new_rot_matrix * N * Ecur

							Ri=new_rot_matrix (for each euler angle)
							we are gonna use three R's, so will will precompute them as Gi = P * Ri * N

							and then Enewi= Gi * Ecur

							we are gonna evaluate Enewi for "goodness" and accumulate changes in delAngles

						*/

						Inverse_Matrix(&ragBones[i], &N); // dest 2nd arg

						int k = 0;
						vec3_t t_angles;
						VectorCopy(bone.currentAngles, t_angles);
						Create_Matrix(t_angles, &cur_rot); //dest 2nd arg
						Inverse_Matrix(&cur_rot, &cur_rot_inv); // dest 2nd arg

#ifndef REND2
						Multiply_3x4Matrix(&P, &ragBones[i], &cur_rot_inv); //dest first arg
#else
						Mat3x4_Multiply(&P, &ragBones[i], &cur_rot_inv); //dest first arg
#endif

						if (bone.RagFlags & RAG_PCJ_MODEL_ROOT)
						{
							if (haveDesiredPelvisOffset)
							{
#ifdef REND2
								float	magic_factor12 = 0.25f; // dampfactor for pelvis pos
								float	magic_factor13 = 0.20f; //controls the speed of the gradient descent (pelvis pos)
#endif
								assert(!Q_isnan(bone.ragOverrideMatrix.matrix[2][3]));
								vec3_t delta_in_entity_space;
								TransformPoint(desiredPelvisOffset, delta_in_entity_space, &N); // dest middle arg
								for (k = 0; k < 3; k++)
								{
#ifndef REND2
									constexpr float magic_factor13 = 0.20f;
									constexpr float magic_factor12 = 0.25f;
									const float move_to = bone.velocityRoot[k] + delta_in_entity_space[k] * magic_factor13;
#else
									float move_to = bone.velocityRoot[k] + delta_in_entity_space[k] * magic_factor13;
#endif
									bone.velocityRoot[k] = (bone.velocityRoot[k] - move_to) * magic_factor12 + move_to;
									//No -rww
									bone.ragOverrideMatrix.matrix[k][3] = bone.velocityRoot[k];
								}
							}
						}
						else
						{
#ifndef REND2
							mdxaBone_t gs[3]{};
#endif
							vec3_t delAngles;
							VectorClear(delAngles);

							for (k = 0; k < 3; k++)
							{
								t_angles[k] += 0.5f;
								Create_Matrix(t_angles, &temp2); //dest 2nd arg
								t_angles[k] -= 0.5f;
#ifndef REND2
								Multiply_3x4Matrix(&temp1, &P, &temp2); //dest first arg
								Multiply_3x4Matrix(&gs[k], &temp1, &N); //dest first arg
#else
								Mat3x4_Multiply(&temp1, &P, &temp2); //dest first arg
								Mat3x4_Multiply(&gs[k], &temp1, &N); //dest first arg
#endif
							}

							int all_solid_count = 0; //bone.solidCount;

#ifdef REND2
							// fixme precompute this
							int num_dep = G2_GetBoneDependents(ghoul2, bone.boneNumber, tempDependents, MAX_BONES_RAG);
							int j = 0;
							int num_rag_dep = 0;
							for (j = 0; j < num_dep; j++)
							{
								//fixme why do this for the special roots?
								if (!(tempDependents[j] < (int)rag.size() && rag[tempDependents[j]]))
								{
									continue;
								}
								int dep_index = rag[tempDependents[j]]->ragIndex;
#else
							const int num_dep = G2_GetBoneDependents(ghoul2, bone.boneNumber, tempDependents, MAX_BONES_RAG);
							int num_rag_dep = 0;
							for (int j = 0; j < num_dep; j++)
							{
								//fixme why do this for the special roots?
#ifdef SP_GAME
								if (!(tempDependents[j] < static_cast<int>(rag->size()) && (*rag)[tempDependents[j]]))
								{
									continue;
								}
								const int dep_index = (*rag)[tempDependents[j]]->ragIndex;
#else
								if (!(tempDependents[j] < static_cast<int>(rag.size()) && rag[tempDependents[j]]))
								{
									continue;
								}
								const int dep_index = rag[tempDependents[j]]->ragIndex;
#endif
#endif
								assert(dep_index > i); // these are supposed to be topologically sorted
								assert(ragBoneData[dep_index]);
#ifndef REND2
								const boneInfo_t& dep_bone = *ragBoneData[dep_index];
#else
								boneInfo_t& dep_bone = *ragBoneData[dep_index];
#endif
								if (dep_bone.RagFlags & RAG_EFFECTOR) // rag doll effector
								{
									// this is a dependent of me, and also a rag
									num_rag_dep++;
									for (k = 0; k < 3; k++)
									{
#ifndef REND2
										mdxaBone_t enew[3]{};
										Multiply_3x4Matrix(&enew[k], &gs[k], &ragBones[dep_index]); //dest first arg
										vec3_t t_position{};
#else
										Mat3x4_Multiply(&enew[k], &gs[k], &ragBones[dep_index]); //dest first arg
										vec3_t t_position;
#endif
										t_position[0] = enew[k].matrix[0][3];
										t_position[1] = enew[k].matrix[1][3];
										t_position[2] = enew[k].matrix[2][3];

										vec3_t change;
										VectorSubtract(t_position, ragEffectors[dep_index].currentOrigin, change); // dest is last arg
										float goodness = DotProduct(change, ragEffectors[dep_index].desiredDirection);
										assert(!Q_isnan(goodness));
										goodness *= dep_bone.weight;
										delAngles[k] += goodness; // keep bigger stuff more out of wall or something
										assert(!Q_isnan(delAngles[k]));
									}
									all_solid_count += dep_bone.solidCount;
								}
							}

							all_solid_count += bone.solidCount;

							VectorCopy(bone.currentAngles, bone.lastAngles);
							//		Update angles
							float magic_factor9 = 0.75f; // dampfactor for angle changes
							float magic_factor1 = 0.40f; //controls the speed of the gradient descent
							float magic_factor32 = 1.5f;
							float recip = 0.0f;
							if (num_rag_dep)
							{
#ifndef REND2
								recip = sqrt(4.0f / static_cast<float>(num_rag_dep));
#else
								recip = sqrt(4.0f / float(num_rag_dep));
#endif
							}

							if (all_solid_count > 32)
							{
								magic_factor1 = 0.6f;
							}
							else if (all_solid_count > 10)
							{
								magic_factor1 = 0.5f;
							}

							if (bone.overGradSpeed)
							{ //api call was made to specify a speed for this bone
								//api call was made to specify a speed for this bone
								magic_factor1 = bone.overGradSpeed;
							}

#ifndef REND2
							const float fac = decay * recip * magic_factor1;
#else
							float fac = decay * recip * magic_factor1;
#endif
							assert(fac >= 0.0f);
							if (ragState == ERS_DYNAMIC)
							{
								magic_factor9 = .85f; // we don't want this swinging radically, make the whole thing kindof unstable
							}

							if (bone.RagFlags & RAG_UNSNAPPABLE)
							{
								magic_factor32 = 1.0f;
							}

							for (k = 0; k < 3; k++)
							{
								bone.currentAngles[k] += delAngles[k] * fac;

								bone.currentAngles[k] = (bone.lastAngles[k] - bone.currentAngles[k]) * magic_factor9 + bone.currentAngles
									[k];
								bone.currentAngles[k] = AngleNormZero(bone.currentAngles[k]);
#ifdef REND2
								if (limitAngles && (all_solid_count < 32 || (bone.RagFlags & RAG_UNSNAPPABLE))) //32 tries and still in solid? Then we'll let you move freely
								{
									if (!bone.snapped || (bone.RagFlags & RAG_UNSNAPPABLE))
									{
#else
#ifdef SP_GAME
								if (limitAngles && (all_solid_count < 16 || bone.RagFlags & RAG_UNSNAPPABLE))
									//16 tries and still in solid? Then we'll let you move freely
#else
								if (limitAngles && (all_solid_count < 32 || bone.RagFlags & RAG_UNSNAPPABLE)) //32 tries and still in solid? Then we'll let you move freely
#endif
								{
									if (!bone.snapped || bone.RagFlags & RAG_UNSNAPPABLE)
									{
#endif

										if (bone.currentAngles[k] > bone.maxAngles[k] * magic_factor32)
										{
											bone.currentAngles[k] = bone.maxAngles[k] * magic_factor32;
										}
										if (bone.currentAngles[k] < bone.minAngles[k] * magic_factor32)
										{
											bone.currentAngles[k] = bone.minAngles[k] * magic_factor32;
										}
									}
								}
									}

							bool is_snapped = false;
							for (k = 0; k < 3; k++)
							{
								if (bone.currentAngles[k] > bone.maxAngles[k] * magic_factor32)
								{
									is_snapped = true;
									break;
								}
								if (bone.currentAngles[k] < bone.minAngles[k] * magic_factor32)
								{
									is_snapped = true;
									break;
								}
							}

							if (is_snapped != bone.snapped)
							{
								G2_BoneSnap(ghoul2_v, bone, params);
								bone.snapped = is_snapped;
							}

							Create_Matrix(bone.currentAngles, &temp1);
#ifdef REND2
							Mat3x4_Multiply(&temp2, &temp1, bone.baseposeInv);
							Mat3x4_Multiply(&bone.ragOverrideMatrix, bone.basepose, &temp2);
#else
							Multiply_3x4Matrix(&temp2, &temp1, bone.baseposeInv);
							Multiply_3x4Matrix(&bone.ragOverrideMatrix, bone.basepose, &temp2);
#endif
							assert(!Q_isnan(bone.ragOverrideMatrix.matrix[2][3]));
								}
						G2_Generate_MatrixRag(blist, ragBlistIndex[bone.boneNumber]);
							}
							}

#ifdef REND2
#ifdef SP_GAME
				static void G2_IKReposition(const vec3_t currentOrg, CRagDollUpdateParams * params)
				{
#else
				static void G2_IKReposition(const vec3_t currentOrg, const CRagDollUpdateParams * params)
				{
#endif
					int i = 0;

					assert(params);

					for (i = 0; i < numRags; i++)
					{
#else
				static void G2_IKReposition(const CRagDollUpdateParams * params)
				{
					assert(params);

					for (int i = 0; i < numRags; i++)
					{
#endif
						boneInfo_t& bone = *ragBoneData[i];
						SRagEffector& e = ragEffectors[i];

						if (!(bone.RagFlags & RAG_EFFECTOR))
						{
							continue;
						}

#ifdef REND2
						//Most effectors are not going to be PCJ, so this is not appplicable.
						//The actual desired angle of the PCJ is factored around the desired
						//directions of the effectors which are dependant on it.
						int k = 0;
						float		magic_factor12 = 0.8f; // dampening of velocity applied
						float		magic_factor16 = 10.0f; // effect multiplier of velocity applied
						for (k = 0; k < 3; k++)
						{
#else
						for (int k = 0; k < 3; k++)
						{
							constexpr float magic_factor16 = 10.0f;
							constexpr float magic_factor12 = 0.8f;
#endif
							e.desiredDirection[k] = bone.ikPosition[k] - e.currentOrigin[k];
							e.desiredDirection[k] += magic_factor16 * bone.velocityEffector[k];
							e.desiredDirection[k] += flrand(-0.75f, 0.75f) * flrand(-0.75f, 0.75f);
							bone.velocityEffector[k] *= magic_factor12;
						}
						VectorCopy(e.currentOrigin, bone.lastPosition); // last arg is dest
						}
					}

#if defined(SP_GAME) && !defined(REND2)
				static void G2_IKSolve(CGhoul2Info_v & ghoul2_v, const int g2_index, const float decay, const bool limitAngles)
				{
#elif defined(SP_GAME)
				static void G2_IKSolve(CGhoul2Info_v & ghoul2_v, int g2_index, float decay, int frameNum, const vec3_t currentOrg, bool limitAngles)
				{
#else
				static void G2_IKSolve(CGhoul2Info_v & ghoul2_v, const int g2_index, const float decay, int frameNum, const vec3_t currentOrg, const bool limitAngles)
				{
#endif
#ifdef REND2
					int i = 0;
#endif
					CGhoul2Info& ghoul2 = ghoul2_v[g2_index];

					mdxaBone_t N;
					mdxaBone_t P;
					mdxaBone_t temp1;
					mdxaBone_t temp2;
					mdxaBone_t cur_rot;
					mdxaBone_t cur_rot_inv;
#ifdef REND2
					mdxaBone_t gs[3];
					mdxaBone_t enew[3];
#endif

					assert(ghoul2.mFileName[0]);
					boneInfo_v& blist = ghoul2.mBlist;

#ifndef REND2
					// END this is the objective function thing
					for (int i = 0; i < numRags; i++)
					{
						mdxaBone_t gs[3]{};
#else
					for (i = 0; i < numRags; i++)
					{
#endif
						// these are used for affecting the end result
						boneInfo_t& bone = *ragBoneData[i];

						if (bone.RagFlags & RAG_PCJ_MODEL_ROOT)
						{
							continue;
						}

						if (!(bone.RagFlags & RAG_PCJ_IK_CONTROLLED))
						{
							continue;
						}

						Inverse_Matrix(&ragBones[i], &N); // dest 2nd arg

						int k = 0;
						vec3_t t_angles;
						VectorCopy(bone.currentAngles, t_angles);
						Create_Matrix(t_angles, &cur_rot); //dest 2nd arg
						Inverse_Matrix(&cur_rot, &cur_rot_inv); // dest 2nd arg

#ifdef REND2
						Mat3x4_Multiply(&P, &ragBones[i], &cur_rot_inv); //dest first arg
#else
						Multiply_3x4Matrix(&P, &ragBones[i], &cur_rot_inv); //dest first arg
#endif

						vec3_t del_angles;
						VectorClear(del_angles);

						for (k = 0; k < 3; k++)
						{
							t_angles[k] += 0.5f;
							Create_Matrix(t_angles, &temp2); //dest 2nd arg
							t_angles[k] -= 0.5f;
#ifdef REND2
							Mat3x4_Multiply(&temp1, &P, &temp2); //dest first arg
							Mat3x4_Multiply(&gs[k], &temp1, &N); //dest first arg
						}

						// fixme precompute this
						int num_dep = G2_GetBoneDependents(ghoul2, bone.boneNumber, tempDependents, MAX_BONES_RAG);
						int j = 0;
						int num_rag_dep = 0;
						for (j = 0; j < num_dep; j++)
						{
							//fixme why do this for the special roots?
							if (!(tempDependents[j] < (int)rag.size() && rag[tempDependents[j]]))
							{
								continue;
							}
							int dep_index = rag[tempDependents[j]]->ragIndex;
							if (!ragBoneData[dep_index])
							{
								continue;
							}
							boneInfo_t& dep_bone = *ragBoneData[dep_index];
#else
							Multiply_3x4Matrix(&temp1, &P, &temp2); //dest first arg
							Multiply_3x4Matrix(&gs[k], &temp1, &N); //dest first arg
						}

						// fixme precompute this
						const int num_dep = G2_GetBoneDependents(ghoul2, bone.boneNumber, tempDependents, MAX_BONES_RAG);
						int num_rag_dep = 0;
						for (int j = 0; j < num_dep; j++)
						{
							//fixme why do this for the special roots?
#ifdef SP_GAME
							if (!(tempDependents[j] < static_cast<int>((*rag).size()) && (*rag)[tempDependents[j]]))
							{
								continue;
							}
							const int dep_index = (*rag)[tempDependents[j]]->ragIndex;
#else
							if (!(tempDependents[j] < static_cast<int>(rag.size()) && rag[tempDependents[j]]))
							{
								continue;
							}
							const int dep_index = rag[tempDependents[j]]->ragIndex;
#endif
							if (!ragBoneData[dep_index])
							{
								continue;
							}
							const boneInfo_t& dep_bone = *ragBoneData[dep_index];
#endif

							if (dep_bone.RagFlags & RAG_EFFECTOR)
							{
								// this is a dependent of me, and also a rag
								num_rag_dep++;
								for (k = 0; k < 3; k++)
								{
#ifdef REND2
									Mat3x4_Multiply(&enew[k], &gs[k], &ragBones[dep_index]); //dest first arg
									vec3_t t_position;
#else
									mdxaBone_t enew[3]{};
									Multiply_3x4Matrix(&enew[k], &gs[k], &ragBones[dep_index]); //dest first arg
									vec3_t t_position{};
#endif
									t_position[0] = enew[k].matrix[0][3];
									t_position[1] = enew[k].matrix[1][3];
									t_position[2] = enew[k].matrix[2][3];

									vec3_t change;
									VectorSubtract(t_position, ragEffectors[dep_index].currentOrigin, change); // dest is last arg
									float goodness = DotProduct(change, ragEffectors[dep_index].desiredDirection);
									assert(!Q_isnan(goodness));
									goodness *= dep_bone.weight;
									del_angles[k] += goodness; // keep bigger stuff more out of wall or something
									assert(!Q_isnan(del_angles[k]));
								}
							}
						}

						VectorCopy(bone.currentAngles, bone.lastAngles);

						//		Update angles
						float magic_factor9 = 0.75f; // dampfactor for angle changes
						float magic_factor1 = bone.ikSpeed; //controls the speed of the gradient descent
#ifdef REND2
						float	magic_factor32 = 1.0f;
						float	recip = 0.0f;
#endif
						bool free_this_bone = false;

						if (!magic_factor1)
						{
							magic_factor1 = 0.40f;
						}

#ifndef REND2
						const float recip = sqrt(4.0f / 1.0f);

						const float fac = decay * recip * magic_factor1;
#else
						recip = sqrt(4.0f / 1.0f);

						float fac = (decay * recip * magic_factor1);
#endif
						assert(fac >= 0.0f);

						if (ragState == ERS_DYNAMIC)
						{
							magic_factor9 = 0.85f; // we don't want this swinging radically, make the whole thing kindof unstable
						}

						if (!bone.maxAngles[0] && !bone.maxAngles[1] && !bone.maxAngles[2] &&
							!bone.minAngles[0] && !bone.minAngles[1] && !bone.minAngles[2])
						{
							free_this_bone = true;
						}

						for (k = 0; k < 3; k++)
						{
							bone.currentAngles[k] += del_angles[k] * fac;

							bone.currentAngles[k] = (bone.lastAngles[k] - bone.currentAngles[k]) * magic_factor9 + bone.currentAngles[k];
							bone.currentAngles[k] = AngleNormZero(bone.currentAngles[k]);
							if (limitAngles && !free_this_bone)
							{
#ifndef REND2
								constexpr float magic_factor32 = 1.0f;
#endif
								if (bone.currentAngles[k] > bone.maxAngles[k] * magic_factor32)
								{
									bone.currentAngles[k] = bone.maxAngles[k] * magic_factor32;
								}
								if (bone.currentAngles[k] < bone.minAngles[k] * magic_factor32)
								{
									bone.currentAngles[k] = bone.minAngles[k] * magic_factor32;
								}
							}
						}
						Create_Matrix(bone.currentAngles, &temp1);
#ifndef REND2
						Multiply_3x4Matrix(&temp2, &temp1, bone.baseposeInv);
						Multiply_3x4Matrix(&bone.ragOverrideMatrix, bone.basepose, &temp2);
#elif defined(SP_GAME)
						Mat3x4_Multiply(&temp2, &temp1, bone.baseposeInv);
						Mat3x4_Multiply(&bone.ragOverrideMatrix, bone.basepose, &temp2);
#else
						bone.ragOverrideMatrix = *bone.basepose * (temp1 * *bone.baseposeInv);
#endif
						assert(!Q_isnan(bone.ragOverrideMatrix.matrix[2][3]));

						G2_Generate_MatrixRag(blist, ragBlistIndex[bone.boneNumber]);
					}
					}

#ifdef SP_GAME
				static void G2_DoIK(CGhoul2Info_v & ghoul2_v, const int g2_index, CRagDollUpdateParams * params)
				{
#else
				static void G2_DoIK(CGhoul2Info_v & ghoul2_v, const int g2_index, const CRagDollUpdateParams * params)
				{
#endif
#ifndef REND2
					if (!params)
					{
						assert(0);
						return;
					}

					const int frameNum = G2API_GetTime(0);
#else
					int i = 0;

					if (!params)
					{
						assert(0);
						return;
					}

					int frameNum = G2API_GetTime(0);
#endif
					CGhoul2Info& ghoul2 = ghoul2_v[g2_index];
					assert(ghoul2.mFileName[0]);

#ifndef REND2
					if (true)
					{
						constexpr int iters = 12;
						constexpr bool anyRendered = false;
						constexpr bool resetOrigin = false;
#else
					float decay = 1.0f;
					bool resetOrigin = false;
					bool anyRendered = false;

					int iters = 12; //since we don't trace or anything, we can afford this.

					if (iters)
					{
#endif
						if (!G2_RagDollSetup(ghoul2, frameNum, resetOrigin, params->position, anyRendered))
						{
							return;
						}

#ifndef REND2
						// ok, now our data structures are compact and set up in topological order
						for (int i = 0; i < iters; i++)
						{
							constexpr float decay = 1.0f;
#else
						for (i = 0; i < iters; i++)
						{
#endif
							G2_RagDollCurrentPosition(ghoul2_v, g2_index, frameNum, params->angles, params->position, params->scale);

#if defined(SP_GAME) && !defined(REND2)
							G2_IKReposition(params);

							G2_IKSolve(ghoul2_v, g2_index, decay * 2.0f, true);
#else
#ifdef REND2
							G2_IKReposition(params->position, params);
#else
							G2_IKReposition(params);
#endif

							G2_IKSolve(ghoul2_v, g2_index, decay * 2.0f, frameNum, params->position, true);
#endif
						}
						}

					if (params->me != ENTITYNUM_NONE)
					{
						G2_RagDollCurrentPosition(ghoul2_v, g2_index, frameNum, params->angles, params->position, params->scale);
					}
					}

#if defined(SP_GAME) && defined(REND2)
				static int G2_Set_Bone_Angles_IK(CGhoul2Info & ghoul2, const mdxaHeader_t * mod_a, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr, const int blend_time = 500)
				{
#else
				//rww - cut out the entire non-ragdoll section of this..
				void G2_Animate_Bone_List(CGhoul2Info_v & ghoul2, const int currentTime, const int index, CRagDollUpdateParams * params)
				{
#ifndef REND2
					bool any_ik = false;
					for (const auto& i : ghoul2[index].mBlist)
					{
						if (i.boneNumber != -1)
						{
							if (i.flags & BONE_ANGLES_RAGDOLL)
							{
								if (i.RagFlags & RAG_PCJ_IK_CONTROLLED)
								{
									any_ik = true;
								}

								if (any_ik)
								{
									break;
								}
							}
						}
					}
					if (!index && params)
					{
						if (any_ik)
						{ //we use ragdoll params so we know what our current position, etc. is.
#else
					bool anyRagDoll = false;
					bool anyIK = false;
					for (size_t i = 0; i < ghoul2[index].mBlist.size(); i++)
					{
						if (ghoul2[index].mBlist[i].boneNumber != -1)
						{
							if (ghoul2[index].mBlist[i].flags & BONE_ANGLES_RAGDOLL)
							{
								if (ghoul2[index].mBlist[i].RagFlags & RAG_PCJ_IK_CONTROLLED)
								{
									anyIK = true;
								}
								anyRagDoll = true;

								if (anyIK && anyRagDoll)
								{
									break;
								}
							}
						}
					}
					if (!index && params)
					{
						if (anyIK)
						{ //we use ragdoll params so we know what our current position, etc. is.
#endif
			//we use ragdoll params so we know what our current position, etc. is.
							G2_DoIK(ghoul2, 0, params);
						}
						else
						{
							G2_RagDoll(ghoul2, 0, params, currentTime);
						}
					}
						}

#ifndef REND2
				//rww - RAGDOLL_END

				static int G2_Set_Bone_Angles_IK(const CGhoul2Info & ghoul2, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr)
				{
#else
				//rww - RAGDOLL_END

				static int G2_Set_Bone_Angles_IK(CGhoul2Info & ghoul2, const mdxaHeader_t * mod_a, boneInfo_v & blist, const char* boneName, const int flags, const float radius, const vec3_t angleMin = nullptr, const vec3_t angleMax = nullptr, const int blendTime = 500)
				{
#endif
#endif
					int index = G2_Find_Bone_Rag(&ghoul2, blist, boneName);

					if (index == -1)
					{
						index = G2_Add_Bone(ghoul2.animModel, blist, boneName);
					}
					if (index != -1)
					{
						boneInfo_t& bone = blist[index];
						bone.flags |= BONE_ANGLES_IK;
						bone.flags &= ~BONE_ANGLES_RAGDOLL;

						bone.ragStartTime = G2API_GetTime(0);
						bone.radius = radius;
						bone.weight = 1.0f;

						if (angleMin && angleMax)
						{
							VectorCopy(angleMin, bone.minAngles);
							VectorCopy(angleMax, bone.maxAngles);
						}
						else
						{
							VectorCopy(bone.currentAngles, bone.minAngles); // I guess this isn't a rag pcj then
							VectorCopy(bone.currentAngles, bone.maxAngles);
						}
						if (!bone.lastTimeUpdated)
						{
							static mdxaBone_t id =
							{
								{
									{ 1.0f, 0.0f, 0.0f, 0.0f },
									{ 0.0f, 1.0f, 0.0f, 0.0f },
				#if defined(SP_GAME) && !defined(REND2)
									{ 0.0f, 0.0f, 1.0f, 0.0 }
				#else
									{ 0.0f, 0.0f, 1.0f, 0.0f }
				#endif
								}
							};
							memcpy(&bone.ragOverrideMatrix, &id, sizeof(mdxaBone_t));
							VectorClear(bone.anglesOffset);
							VectorClear(bone.positionOffset);
							VectorClear(bone.velocityEffector); // this is actually a velocity now
							VectorClear(bone.velocityRoot); // this is actually a velocity now
							VectorClear(bone.lastPosition);
							VectorClear(bone.lastShotDir);
							bone.lastContents = 0;
							// if this is non-zero, we are in a dynamic state
							bone.firstCollisionTime = bone.ragStartTime;
							// if this is non-zero, we are in a settling state
							bone.restTime = 0;
							// if they are both zero, we are in a settled state

							bone.firstTime = 0;

							bone.RagFlags = flags;
							bone.DependentRagIndexMask = 0;

							G2_Generate_MatrixRag(blist, index); // set everything to th id

							VectorClear(bone.currentAngles);
							VectorCopy(bone.currentAngles, bone.lastAngles);
						}
					}
					return index;
				}

#ifdef REND2
				static void G2_InitIK(CGhoul2Info_v & ghoul2_v, sharedRagDollUpdateParams_t * parms, int time, const mdxaHeader_t * mod_a, int model)
				{
					CGhoul2Info& ghoul2 = ghoul2_v[model];
					int curTime = time;
					boneInfo_v& blist = ghoul2.mBlist;

					G2_GenerateWorldMatrix(parms->angles, parms->position);
					G2_ConstructGhoulSkeleton(ghoul2_v, curTime, false, parms->scale);

					// new base anim, unconscious flop
					int pcjFlags = 0;

					//Only need the standard effectors for this.
					pcjFlags = RAG_PCJ | RAG_PCJ_POST_MULT | RAG_EFFECTOR;

					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "rhand", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "lhand", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "rtibia", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "ltibia", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "rtalus", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "ltalus", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "rradiusX", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "lradiusX", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "rfemurX", pcjFlags, 10.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "lfemurX", pcjFlags, 10.0f);
					G2_Set_Bone_Angles_IK(ghoul2, mod_a, blist, "ceyebrow", pcjFlags, 10.0f);
				}
#else
				static void G2_InitIK(CGhoul2Info_v & ghoul2_v, sharedRagDollUpdateParams_t * parms, const int time, const int model)
				{
					CGhoul2Info& ghoul2 = ghoul2_v[model];
					int curTime = time;
					boneInfo_v& blist = ghoul2.mBlist;

					G2_GenerateWorldMatrix(parms->angles, parms->position);
					G2_ConstructGhoulSkeleton(ghoul2_v, curTime, false, parms->scale);

					// new base anim, unconscious flop
					int pcjFlags = 0;
					//Only need the standard effectors for this.
					pcjFlags = RAG_PCJ | RAG_PCJ_POST_MULT | RAG_EFFECTOR;

					G2_Set_Bone_Angles_IK(ghoul2, blist, "rhand", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "lhand", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "rtibia", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "ltibia", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "rtalus", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "ltalus", pcjFlags, 4.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "rradiusX", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "lradiusX", pcjFlags, 6.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "rfemurX", pcjFlags, 10.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "lfemurX", pcjFlags, 10.0f);
					G2_Set_Bone_Angles_IK(ghoul2, blist, "ceyebrow", pcjFlags, 10.0f);
				}
#endif

				qboolean G2_SetBoneIKState(CGhoul2Info_v & ghoul2, const int time, const char* boneName, const int ikState, sharedSetBoneIKStateParams_t * params)
				{
#ifdef REND2
					model_t* mod_a = nullptr;
					int g2_index = 0;
					int curTime = time;
#else
					constexpr int g2_index = 0;
					const int curTime = time;
#endif
					CGhoul2Info& g2 = ghoul2[g2_index];
					const mdxaHeader_t* rmod_a = G2_GetModA(g2);

					boneInfo_v& blist = g2.mBlist;
#ifdef REND2
					mod_a = (model_t*)g2.animModel;

					if (!boneName)
					{ //null bonename param means it's time to init the ik stuff on this instance
						sharedRagDollUpdateParams_t s_rdup;
#else
#if defined(SP_GAME) || defined(DEDICATED)
					const model_t* mod_a = const_cast<model_t*>(g2.animModel);
#else
					const model_t* mod_a = (model_t*)g2.animModel;
#endif

					if (!boneName)
					{ //null bonename param means it's time to init the ik stuff on this instance
						//null bonename param means it's time to init the ik stuff on this instance
						sharedRagDollUpdateParams_t s_rdup{};
#endif

						if (ikState == IKS_NONE)
						{ //this means we want to reset the IK state completely.. run through the bone list, and reset all the appropriate flags
							//this means we want to reset the IK state completely.. run through the bone list, and reset all the appropriate flags
							size_t i = 0;
							while (i < blist.size())
							{ //we can't use this method for ragdoll. However, since we expect them to set their anims/angles again on the PCJ
								//we can't use this method for ragdoll. However, since we expect them to set their anims/angles again on the PCJ
								//limb after they reset it gameside, it's reasonable for IK bones.
								boneInfo_t& bone = blist[i];
								if (bone.boneNumber != -1)
								{
									bone.flags &= ~BONE_ANGLES_RAGDOLL;
									bone.flags &= ~BONE_ANGLES_IK;
									bone.RagFlags = 0;
									bone.lastTimeUpdated = 0;
								}
								i++;
							}
							return qtrue;
						}
						assert(params);

						if (!params)
						{
							return qfalse;
						}

						s_rdup.me = 0;
						VectorCopy(params->angles, s_rdup.angles);
						VectorCopy(params->origin, s_rdup.position);
						VectorCopy(params->scale, s_rdup.scale);
						VectorClear(s_rdup.velocity);
#ifndef REND2
						G2_InitIK(ghoul2, &s_rdup, curTime, g2_index);
#else
						G2_InitIK(ghoul2, &s_rdup, curTime, rmod_a, g2_index);
#endif
						return qtrue;
					}

					if (!rmod_a || !mod_a)
					{
						return qfalse;
					}

#if defined(SP_GAME) && !defined(REND2)
					int index = G2_Find_Bone(&g2, blist, boneName);
#else
					int index = G2_Find_Bone(mod_a, blist, boneName);
#endif

					if (index == -1)
					{
						index = G2_Add_Bone(mod_a, blist, boneName);
					}

					if (index == -1)
					{ //couldn't find or add the bone..
						//couldn't find or add the bone..
						return qfalse;
					}

					boneInfo_t& bone = blist[index];

					if (ikState == IKS_NONE)
					{ //remove the bone from the list then, so it has to reinit. I don't think this should hurt anything since
						//remove the bone from the list then, so it has to reinit. I don't think this should hurt anything since
						//we don't store bone index handles gameside anywhere.
						if (!(bone.flags & BONE_ANGLES_RAGDOLL))
						{ //you can't set the ik state to none if it's not a rag/ik bone.
							//you can't set the ik state to none if it's not a rag/ik bone.
							return qfalse;
						}
						//bone.flags = 0;
						//G2_Remove_Bone_Index(blist, index);
						//actually, I want to keep it on the rag list, and remove it as an IK bone instead.
						bone.flags &= ~BONE_ANGLES_RAGDOLL;
						bone.flags |= BONE_ANGLES_IK;
						bone.RagFlags &= ~RAG_PCJ_IK_CONTROLLED;
						return qtrue;
					}

					//need params if we're not resetting.
					if (!params)
					{
						assert(0);
#ifndef SP_GAME
						return qfalse;
					}

					if (bone.flags & BONE_ANGLES_RAGDOLL)
					{ //otherwise if the bone is already flagged as rag, then we can't set it again. (non-active ik bones will be BONE_ANGLES_IK, active are considered rag)
#endif
		//otherwise if the bone is already flagged as rag, then we can't set it again. (non-active ik bones will be BONE_ANGLES_IK, active are considered rag)
						return qfalse;
					}

					/*
					if (bone.flags & BONE_ANGLES_RAGDOLL)
					{ //otherwise if the bone is already flagged as rag, then we can't set it again. (non-active ik bones will be BONE_ANGLES_IK, active are considered rag)
						return qfalse;
					}
					*/
					G2_GenerateWorldMatrix(params->angles, params->origin);
					G2_ConstructGhoulSkeleton(ghoul2, curTime, false, params->scale);

					int pcj_flags = RAG_PCJ | RAG_PCJ_IK_CONTROLLED | RAG_PCJ_POST_MULT | RAG_EFFECTOR;

					if (params->pcjOverrides)
					{
						pcj_flags = params->pcjOverrides;
					}

					bone.ikSpeed = 0.4f;
					VectorClear(bone.ikPosition);

#ifdef REND2
					G2_Set_Bone_Rag(rmod_a, blist, boneName, g2, params->scale, params->origin);

					int startFrame = params->startFrame, endFrame = params->endFrame;

#ifdef SP_GAME
					if (bone.startFrame != startFrame || bone.endFrame != endFrame)
					{ //if it's already on this anim leave it alone, to allow smooth transitions into IK on the current anim if it is so desired.
#else
					if (bone.startFrame != startFrame || bone.endFrame != endFrame || params->forceAnimOnBone)
					{ //if it's already on this anim leave it alone, to allow smooth transitions into IK on the current anim if it is so desired.
#endif
						G2_Set_Bone_Anim_No_BS(g2, rmod_a, blist, boneName, startFrame, endFrame - 1,
							BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
							1.0f, curTime, float(startFrame), 150, 0, true);
					}
#else
					G2_Set_Bone_Rag(blist, boneName, g2, params->scale, params->origin);

					const int startFrame = params->startFrame, endFrame = params->endFrame;

#ifdef SP_GAME
					G2_Set_Bone_Anim_No_BS(g2, rmod_a, blist, boneName, startFrame, endFrame - 1,
						BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
						1.0f);
#else
					if (bone.startFrame != startFrame || bone.endFrame != endFrame || params->forceAnimOnBone)
					{ //if it's already on this anim leave it alone, to allow smooth transitions into IK on the current anim if it is so desired.
						//if it's already on this anim leave it alone, to allow smooth transitions into IK on the current anim if it is so desired.
						G2_Set_Bone_Anim_No_BS(g2, blist, boneName, startFrame, endFrame - 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND,
							1.0f);
					}
#endif
#endif

					G2_ConstructGhoulSkeleton(ghoul2, curTime, false, params->scale);

					bone.lastTimeUpdated = 0;
#if defined(SP_GAME) && !defined(REND2)
					G2_Set_Bone_Angles_Rag(g2, blist, boneName, pcj_flags, params->radius, params->pcjMins, params->pcjMaxs, params->blend_time);
#elif defined(SP_GAME)
					G2_Set_Bone_Angles_Rag(g2, rmod_a, blist, boneName, pcj_flags, params->radius, params->pcjMins, params->pcjMaxs, params->blend_time);
#elif !defined(REND2)
					G2_Set_Bone_Angles_Rag(g2, blist, boneName, pcj_flags, params->radius, params->pcjMins, params->pcjMaxs, params->blendTime);
#else
					G2_Set_Bone_Angles_Rag(g2, rmod_a, blist, boneName, pcj_flags, params->radius, params->pcjMins, params->pcjMaxs, params->blendTime);
#endif

					if (!G2_RagDollSetup(g2, curTime, true, params->origin, false))
					{
#ifdef SP_GAME
						static qboolean warned_ik_missing_rag_bones = qfalse;
						if (!warned_ik_missing_rag_bones)
						{
							Com_Printf("WARNING: G2_IKChain - failed to add rag bones; aborting IK rag setup for this model\n");
							warned_ik_missing_rag_bones = qtrue;
						}
#else
						assert(!"failed to add any rag bones");
#endif
						return qfalse;
					}

					return qtrue;
					}

				qboolean G2_IKMove(CGhoul2Info_v & ghoul2, int time, sharedIKMoveParams_t * params)
				{
#if defined(SP_GAME) && defined(REND2)
					int g2_index = 0;
					int curTime = time;
#elif defined(SP_GAME)
					constexpr int g2_index = 0;
					const int curTime = time;
#elif defined(DEDICATED)
					constexpr int g2_index = 0;
					int curTime = time;
#else
					int g2_index = 0;
					int curTime = time;
#endif
					CGhoul2Info& g2 = ghoul2[g2_index];

					//rwwFIXMEFIXME: Doing this on all bones at the moment, fix this later?
					if (!G2_RagDollSetup(g2, curTime, true, params->origin, false))
					{ //changed models, possibly.
						//changed models, possibly.
						return qfalse;
					}

					for (int i = 0; i < numRags; i++)
					{
#ifndef REND2
						{
#endif
							boneInfo_t& bone = *ragBoneData[i];

#ifdef REND2
							{
#endif
								VectorCopy(params->desiredOrigin, bone.ikPosition);
								bone.ikSpeed = params->movementSpeed;
							}
						}
						return qtrue;
					}

					// set the bone list to all unused so the bone transformation routine ignores it.
					void G2_Init_Bone_List(boneInfo_v & blist, const int numBones)
					{
						blist.clear();
						blist.reserve(numBones);
					}

#if defined(SP_GAME) && !defined(REND2)
					int G2_Get_Bone_Index(CGhoul2Info * ghoul2, const char* boneName, const qboolean bAddIfNotFound)
					{
						if (bAddIfNotFound)
						{
							return G2_Add_Bone(ghoul2->animModel, ghoul2->mBlist, boneName);
						}
						return G2_Find_Bone(ghoul2, ghoul2->mBlist, boneName);
					}
#else
#ifdef SP_GAME
					void G2_RemoveRedundantBoneOverrides(boneInfo_v & blist, int* active_bones)
					{
#else
					void G2_RemoveRedundantBoneOverrides(boneInfo_v & blist, const int* active_bones)
					{
#endif
						// walk the surface list, removing surface overrides or generated surfaces that are pointing at surfaces that aren't active anymore
						for (size_t i = 0; i < blist.size(); i++)
						{
							if (blist[i].boneNumber != -1)
							{
								if (!active_bones[blist[i].boneNumber])
								{
									blist[i].flags = 0;
									G2_Remove_Bone_Index(blist, i);
								}
							}
						}
					}

#ifdef REND2
					int	G2_Get_Bone_Index(CGhoul2Info * ghoul2, const char* boneName)
					{
						model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghoul2->mFileName));
						model_t* mod_a = R_GetModelByHandle(mod_m->data.glm->header->animIndex);

						return (G2_Find_Bone(mod_a, ghoul2->mBlist, boneName));
#ifdef SP_GAME
					}

					int G2_Get_Bone_Index(CGhoul2Info * ghoul2, const char* boneName, const qboolean bAddIfNotFound)
					{
						if (bAddIfNotFound)
						{
							return G2_Add_Bone(ghoul2->animModel, ghoul2->mBlist, boneName);
						}
						else
						{
							return G2_Find_Bone(ghoul2, ghoul2->mBlist, boneName);
						}
#endif
					}
#else
					int	G2_Get_Bone_Index(CGhoul2Info * ghoul2, const char* boneName)
					{
						const model_t* mod_m = R_GetModelByHandle(RE_RegisterModel(ghoul2->mFileName));
						const model_t* mod_a = R_GetModelByHandle(mod_m->mdxm->animIndex);

						return G2_Find_Bone(mod_a, ghoul2->mBlist, boneName);
					}
#endif
#endif