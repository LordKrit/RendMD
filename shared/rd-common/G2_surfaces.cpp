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

#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif

#ifdef REND2
#include "rd-common/tr_types.h"
#include "tr_local.h"
#ifdef _MSC_VER
#pragma warning(disable : 4512)		//assignment op could not be genereated
#endif
#endif

#define G2_MODEL_OK(g) ((g)&&(g)->mValid&&(g)->aHeader&&(g)->currentModel&&(g)->animModel)

#ifndef REND2
class CQuickOverride
{
	int mOverride[512];
	int mAt[512];
	int mCurrentTouch;

public:
	CQuickOverride() : mAt{}
	{
		mCurrentTouch = 1;
		for (int i = 0; i < 512; i++)
		{
			mOverride[i] = 0;
		}
	}

	void Invalidate()
	{
		mCurrentTouch++;
	}

	void Set(const int index, const int pos)
	{
		if (index == 10000)
		{
			return;
		}
		assert(index >= 0 && index < 512);
		mOverride[index] = mCurrentTouch;
		mAt[index] = pos;
	}

	int Test(const int index) const
	{
		assert(index >= 0 && index < 512);
		if (mOverride[index] != mCurrentTouch)
		{
			return -1;
		}
		return mAt[index];
	}
};

static CQuickOverride QuickOverride;
#else
class CConstructBoneList
{
public:
	int				surfaceNum;
	int* boneUsedList;
	surfaceInfo_v& rootSList;
	model_t* currentModel;
	boneInfo_v& boneList;

	CConstructBoneList(
		int				initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList
	)
		: surfaceNum(initsurfaceNum)
		, boneUsedList(initboneUsedList)
		, rootSList(initrootSList)
		, currentModel(initcurrentModel)
		, boneList(initboneList)
	{}
};

class CQuickOverride
{
	int mOverride[512];
	int mAt[512] = {};
	int mCurrentTouch;
public:
	CQuickOverride()
	{
		mCurrentTouch = 1;
		memset(mOverride, 0, sizeof(int) * 512);
	}
	void Invalidate()
	{
		mCurrentTouch++;
	}
	void Set(int index, int pos)
	{
		if (index == 10000)
		{
			return;
		}
		assert(index >= 0 && index < 512);
		mOverride[index] = mCurrentTouch;
		mAt[index] = pos;
	}
	int Test(int index) const
	{
		assert(index >= 0 && index < 512);
		return (mOverride[index] == mCurrentTouch)
			? mAt[index]
			: -1;
	}
};

// functions preferinition
extern void G2_ConstructUsedBoneList(CConstructBoneList& CBL);
extern int G2_DecideTraceLod(CGhoul2Info& ghoul2, int useLod);

//=====================================================================================================================
// Surface List handling routines - so entities can determine what surfaces attached to a model are operational or not.

// find a particular surface in the surface override list
static CQuickOverride QuickOverride;
#endif

// find a particular surface in the surface override list
const surfaceInfo_t* G2_FindOverrideSurface(const int surfaceNum, const surfaceInfo_v& surface_list)
{
	if (surfaceNum < 0)
	{
		// starting a new lookup
		QuickOverride.Invalidate();
		for (size_t i = 0; i < surface_list.size(); i++)
		{
			if (surface_list[i].surface >= 0)
			{
				QuickOverride.Set(surface_list[i].surface, i);
			}
		}
		return nullptr;
	}
#ifdef REND2
	int idx = QuickOverride.Test(surfaceNum);
	if (idx < 0)
	{
		if (surfaceNum == 10000)
		{
			for (size_t i = 0; i < surface_list.size(); i++)
			{
				if (surface_list[i].surface == surfaceNum)
				{
					return &surface_list[i];
#else
	const int idx = QuickOverride.Test(surfaceNum);
	if (idx < 0)
	{
		if (surfaceNum == 10000)
		{
			for (const auto& i : surface_list)
			{
				if (i.surface == surfaceNum)
				{
					return &i;
#endif
				}
			}
		}
#if _DEBUG
		// look through entire list
		size_t i;
		for (i = 0; i < surface_list.size(); i++)
		{
			if (surface_list[i].surface == surfaceNum)
			{
				break;
			}
		}
		// didn't find it.
		assert(i == surface_list.size()); // our quickoverride is not working right
#endif
		return nullptr;
	}
	assert(idx >= 0 && idx < static_cast<int>(surface_list.size()));
	assert(surface_list[idx].surface == surfaceNum);
	return &surface_list[idx];
#ifndef REND2
				}
#else
			}
#endif

// given a surface name, lets see if it's legal in the model
int G2_IsSurfaceLegal(const model_s * mod_m, const char* surfaceName, uint32_t * flags)
{
	assert(mod_m);
#ifndef REND2
	assert(mod_m->mdxm);
	auto surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod_m->mdxm) + mod_m->mdxm->
		ofsSurfHierarchy);

	for (int i = 0; i < mod_m->mdxm->numSurfaces; i++)
	{
#else
	assert(mod_m->data.glm->header);
	// damn include file dependancies
	mdxmSurfHierarchy_t* surf = nullptr;
	surf = (mdxmSurfHierarchy_t*)((byte*)mod_m->data.glm->header + mod_m->data.glm->header->ofsSurfHierarchy);

	for (int i = 0; i < mod_m->data.glm->header->numSurfaces; i++)
	{
#endif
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

#include "rd-common/tr_types.h"
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#ifndef REND2
#include "rd-vanilla/tr_local.h"
#else
#include "tr_local.h"
#ifdef _MSC_VER
#pragma warning(disable : 4512)		//assignment op could not be genereated
#endif
#endif

class CConstructBoneList
{
public:
	int				surfaceNum;
	int* boneUsedList;
	surfaceInfo_v& rootSList;
	model_t* currentModel;
	boneInfo_v& boneList;

#ifndef REND2
	CConstructBoneList(
		const int				initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList) :
#else
	CConstructBoneList(
		int				initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList) :
#endif

		surfaceNum(initsurfaceNum),
		boneUsedList(initboneUsedList),
		rootSList(initrootSList),
		currentModel(initcurrentModel),
		boneList(initboneList) {}
};

extern void G2_ConstructUsedBoneList(CConstructBoneList & CBL);

//=====================================================================================================================
// Surface List handling routines - so entities can determine what surfaces attached to a model are operational or not.

// find a particular surface in the surface override list
#ifndef REND2
surfaceInfo_t* G2_FindOverrideSurface(const int surfaceNum, surfaceInfo_v & surfaceList)
{
	// look through entire list
	for (auto& i : surfaceList)
	{
		if (i.surface == surfaceNum)
		{
			return &i;
		}
	}
	// didn't find it.
	return nullptr;
}
#else
surfaceInfo_t* G2_FindOverrideSurface(int surfaceNum, surfaceInfo_v & surfaceList)
{
	// look through entire list
	for (size_t i = 0; i < surfaceList.size(); i++)
	{
		if (surfaceList[i].surface == surfaceNum)
		{
			return &surfaceList[i];
		}
	}
	// didn't find it.
	return NULL;
}
#endif

// given a surface name, lets see if it's legal in the model
int G2_IsSurfaceLegal(void* mod, const char* surfaceName, int* flags)
{
#ifndef REND2
	const model_t* mod_m = static_cast<model_t*>(mod);
	auto surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod_m->mdxm) + mod_m->mdxm->ofsSurfHierarchy);

	for (int i = 0; i < mod_m->mdxm->numSurfaces; i++)
	{
#else
	// damn include file dependancies
	mdxmSurfHierarchy_t* surf = nullptr;
	model_t* mod_m = (model_t*)mod;
	mdxmHeader_t* mdxm = mod_m->data.glm->header;
	surf = (mdxmSurfHierarchy_t*)((byte*)mdxm + mdxm->ofsSurfHierarchy);

	for (int i = 0; i < mdxm->numSurfaces; i++)
	{
#endif
#endif
		if (!Q_stricmp(surfaceName, surf->name))
		{
			*flags = surf->flags;
			return i;
		}
		// find the next surface
#if defined(SP_GAME) && !defined(REND2)
		surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf) + reinterpret_cast<intptr_t>(&
			static_cast<mdxmSurfHierarchy_t*>(nullptr)->
			childIndexes[surf->numChildren]));
#elif !defined(REND2)
		surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf) + reinterpret_cast<size_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[
			surf->numChildren]));
#elif defined(SP_GAME)
		surf = (mdxmSurfHierarchy_t*)((byte*)surf + (intptr_t)(&((mdxmSurfHierarchy_t*)0)->childIndexes[surf->numChildren]));
#else
		surf = (mdxmSurfHierarchy_t*)((byte*)surf + (size_t)(&((mdxmSurfHierarchy_t*)0)->childIndexes[surf->numChildren]));
#endif
	}
	return -1;
	}

/************************************************************************************************
 * G2_FindSurface
 *    find a surface in a ghoul2 surface override list based on it's name
 *
 * Input
 *    filename of model, surface list of model instance, name of surface, int to be filled in
 * with the index of this surface (defaults to NULL)
 *
 * Output
 *    pointer to surface if successful, false otherwise
 *
 ************************************************************************************************/
#if defined(SP_GAME) && !defined(REND2)
static const mdxmSurface_t* G2_FindSurface(const CGhoul2Info * ghlInfo, const surfaceInfo_v & slist, const char* surfaceName, int* surf_index)
{
	// find the model we want
	assert(G2_MODEL_OK(ghlInfo));

	const mdxmHierarchyOffsets_t* surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(
		ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));

	// first find if we already have this surface in the list
	for (int i = slist.size() - 1; i >= 0; i--)
	{
		if (slist[i].surface != 10000 && slist[i].surface != -1)
		{
			const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(
				ghlInfo->currentModel, slist[i].surface, 0));
			// back track and get the surfinfo struct for this surface
			const mdxmSurfHierarchy_t* surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surf_indexes +
				surf_indexes->offsets[surf->thisSurfaceIndex]);

			// are these the droids we're looking for?
			if (!Q_stricmp(surf_info->name, surfaceName))
			{
				// yup
				if (surf_index)
				{
					*surf_index = i;
				}
				return surf;
			}
		}
	}
	// didn't find it
	if (surf_index)
	{
		*surf_index = -1;
	}
	return nullptr;
}

// set a named surface offFlags - if it doesn't find a surface with this name in the list then it will add one.
qboolean G2_SetSurfaceOnOff(CGhoul2Info * ghlInfo, const char* surfaceName, const int offFlags)
{
	int surf_index = -1;

	// find the model we want
	// first find if we already have this surface in the list
	const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, ghlInfo->mSlist, surfaceName, &surf_index);
	if (surf)
	{
		// set descendants value

		// slist[surf_index].offFlags = offFlags;
		// seems to me that we shouldn't overwrite the other flags.
		// the only bit we really care about in the incoming flags is the off bit
		ghlInfo->mSlist[surf_index].offFlags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		ghlInfo->mSlist[surf_index].offFlags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		return qtrue;
	}
	// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
	uint32_t flags = 0;
	const int surfaceNum = G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
	if (surfaceNum != -1)
	{
		uint32_t newflags = flags;
#else
#ifdef REND2
#ifdef SP_GAME
static const mdxmSurface_t* G2_FindSurface(const CGhoul2Info * ghlInfo, const surfaceInfo_v & slist, const char* surfaceName, int* surf_index)
{
#else
mdxmSurface_t* G2_FindSurface(CGhoul2Info * ghlInfo, surfaceInfo_v & slist, const char* surfaceName, int* surf_index)
{
#endif
	int						i = 0;
	// find the model we want
	model_t* mod = (model_t*)ghlInfo->currentModel;
	mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)mod->data.glm->header + sizeof(mdxmHeader_t));
#ifndef SP_GAME
	mdxmSurfHierarchy_t* surf_info = nullptr;
#endif

	// did we find a ghoul 2 model or not?
	if (!mod->data.glm || !mod->data.glm->header)
	{
		assert(0);
		if (surf_index)
		{
			*surf_index = -1;
		}
		return 0;
	}

	// first find if we already have this surface in the list
	for (i = slist.size() - 1; i >= 0; i--)
	{
		if ((slist[i].surface != 10000) && (slist[i].surface != -1))
		{
#ifdef SP_GAME
			mdxmSurface_t* surf = (mdxmSurface_t*)G2_FindSurface(mod, slist[i].surface, 0);
			// back track and get the surfinfo struct for this surface
			const mdxmSurfHierarchy_t* surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf->thisSurfaceIndex]);
#else
			mdxmSurface_t* surf = (mdxmSurface_t*)G2_FindSurface((void*)mod, slist[i].surface, 0);
			// back track and get the surfinfo struct for this surface
			surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf->thisSurfaceIndex]);
#endif
#else
mdxmSurface_t* G2_FindSurface(const CGhoul2Info * ghlInfo, const surfaceInfo_v & slist, const char* surfaceName, int* surf_index)
{
	// find the model we want
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
	const auto surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mod->mdxm) + sizeof(mdxmHeader_t));

	// did we find a ghoul 2 model or not?
	if (!mod->mdxm)
	{
		assert(0);
		if (surf_index)
		{
			*surf_index = -1;
		}
		return nullptr;
	}

	// first find if we already have this surface in the list
	for (int i = slist.size() - 1; i >= 0; i--)
	{
		if (slist[i].surface != 10000 && slist[i].surface != -1)
		{
			const auto surf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, slist[i].surface, 0));
			// back track and get the surfinfo struct for this surface
			const mdxmSurfHierarchy_t* surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf_indexes) + surf_indexes->offsets[surf->
				thisSurfaceIndex]);
#endif

			// are these the droids we're looking for?
			if (!Q_stricmp(surf_info->name, surfaceName))
			{
				// yup
				if (surf_index)
				{
					*surf_index = i;
				}
				return surf;
			}
		}
	}
	// didn't find it
	if (surf_index)
	{
		*surf_index = -1;
	}
#ifndef REND2
	return nullptr;
#else
	return 0;
#endif
}

#ifndef SP_GAME
// set a named surface offFlags - if it doesn't find a surface with this name in the list then it will add one.
qboolean G2_SetSurfaceOnOff(CGhoul2Info * ghlInfo, surfaceInfo_v & slist, const char* surfaceName, const int offFlags)
{
	int					surf_index = -1;
#endif

#ifndef REND2
	// find the model we want
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);

	// did we find a ghoul 2 model or not?
	if (!mod->mdxm)
	{
#elif defined(SP_GAME)
	static qboolean G2_SetSurfaceOnOff(CGhoul2Info * ghlInfo, surfaceInfo_v & slist, const char* surfaceName, const int offFlags)
	{
		int					surf_index = -1;
		surfaceInfo_t		temp_slist_entry;
#else
	surfaceInfo_t		temp_slist_entry;
	mdxmSurface_t* surf = nullptr;
#endif

#ifdef REND2
	// find the model we want
	model_t* mod = (model_t*)ghlInfo->currentModel;

	// did we find a ghoul 2 model or not?
	if (!mod->data.glm || !mod->data.glm->header)
	{
#endif
		assert(0);
		return qfalse;
	}

	// first find if we already have this surface in the list
#if defined(SP_GAME) || !defined(REND2)
	const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surf_index);
#else
	surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surf_index);
#endif
	if (surf)
	{
		// set descendants value

		// slist[surfIndex].offFlags = offFlags;
		// seems to me that we shouldn't overwrite the other flags.
		// the only bit we really care about in the incoming flags is the off bit
		slist[surf_index].offFlags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		slist[surf_index].offFlags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		return qtrue;
	}
#ifdef SP_GAME
	else
	{
		// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
		uint32_t flags = 0;
		int surfaceNum = G2_IsSurfaceLegal(mod, surfaceName, &flags);
		if (surfaceNum != -1)
		{
			uint32_t newflags = flags;
#else
#ifdef REND2
	else
	{
		// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
		int	flags = 0;
		int surfaceNum = G2_IsSurfaceLegal((void*)mod, surfaceName, &flags);
#else
	// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
	int	flags = 0;
	const int surfaceNum = G2_IsSurfaceLegal(mod, surfaceName, &flags);
#endif
	if (surfaceNum != -1)
	{
		int newflags = flags;
#endif
#endif
		// the only bit we really care about in the incoming flags is the off bit
		newflags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		newflags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);

		if (newflags != flags)
		{	// insert here then because it changed, no need to add an override otherwise
#ifndef REND2
			surfaceInfo_t temp_slist_entry;
#endif
			// insert here then because it changed, no need to add an override otherwise
			temp_slist_entry.offFlags = newflags;
			temp_slist_entry.surface = surfaceNum;

#if defined(SP_GAME) && !defined(REND2)
			ghlInfo->mSlist.push_back(temp_slist_entry);
#else
			slist.push_back(temp_slist_entry);
#endif
		}
		return qtrue;
#ifdef REND2
	}
#endif
	}
return qfalse;
		}

#ifdef SP_GAME
#ifdef REND2
		// set a named surface offFlags - if it doesn't find a surface with this name in the list then it will add one.
		qboolean G2_SetSurfaceOnOff(CGhoul2Info * ghlInfo, const char* surfaceName, const int offFlags)
		{
			return G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, surfaceName, offFlags);
		}

		void G2_SetSurfaceOnOffFromSkin(CGhoul2Info * ghlInfo, const qhandle_t renderSkin)
		{
			const skin_t* skin = R_GetSkinByHandle(renderSkin);

			//FIXME:  using skin handles means we have to increase the numsurfs in a skin, but reading directly would cause file hits, we need another way to cache or just deal with the larger skin_t

			if (skin)
			{
				ghlInfo->mSlist.clear(); // remove any overrides we had before.
				ghlInfo->mMeshFrameNum = 0;

				for (int j = 0; j < skin->numSurfaces; j++)
				{
					uint32_t flags = 0;
					int surfaceNum = G2_IsSurfaceLegal(ghlInfo->currentModel, skin->surfaces[j]->name, &flags);

					// the names have both been lowercased
					if (!(flags & G2SURFACEFLAG_OFF) && !strcmp(((shader_t*)(skin->surfaces[j]->shader))->name, "*off"))
					{
						G2_SetSurfaceOnOff(ghlInfo, skin->surfaces[j]->name, G2SURFACEFLAG_OFF);
					}
					else
					{
						// only turn on if it's not an "_off" surface
						if ((surfaceNum != -1) && (!(flags & G2SURFACEFLAG_OFF)))
						{
						}
					}
				}
			}
		}
#endif

		// return a named surfaces off flags - should tell you if this surface is on or off.
		/*
		int G2_IsSurfaceOff (CGhoul2Info *ghlInfo, surfaceInfo_v &slist, const char *surfaceName)
		{
			model_t				*mod = (model_t *)ghlInfo->currentModel;
			int					surf_index = -1;
			mdxmSurface_t		*surf = 0;
			mdxmHeader_t *mdxm = mod->data.glm->header;

			// did we find a ghoul 2 model or not?
			if (!mdxm)
			{
				return 0;
			}

			// first find if we already have this surface in the list
			surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surf_index);
			if (surf)
			{
				// set descendants value
				return slist[surf_index].offFlags;
			}
			// ok, we didn't find it in the surface list. Lets look at the original surface then.

			mdxmSurfHierarchy_t	*surface = (mdxmSurfHierarchy_t *) ( (byte *)mdxm + mdxm->ofsSurfHierarchy );

			for ( int i = 0 ; i < mdxm->numSurfaces ; i++)
			{
				if (!Q_stricmp(surfaceName, surface->name))
				{
					return surface->flags;
				}
				// find the next surface
				surface = (mdxmSurfHierarchy_t *)( (byte *)surface + (intptr_t)( &((mdxmSurfHierarchy_t *)0)->childIndexes[ surface->numChildren ] ));
			}

			assert(0);
			return 0;
		}
		*/
#else
#ifndef REND2
		void G2_SetSurfaceOnOffFromSkin(CGhoul2Info * ghlInfo, const qhandle_t renderSkin)
		{
#else
		void G2_SetSurfaceOnOffFromSkin(CGhoul2Info * ghlInfo, qhandle_t renderSkin)
		{
			int j = 0;
#endif
			const skin_t* skin = R_GetSkinByHandle(renderSkin);

			ghlInfo->mSlist.clear();	//remove any overrides we had before.
			ghlInfo->mMeshFrameNum = 0;

#ifndef REND2
			for (int j = 0; j < skin->numSurfaces; j++)
			{
				// the names have both been lowercased
				//FIXME: why is this using the shader name and not the surface name?
				if (strcmp(static_cast<shader_t*>(skin->surfaces[j]->shader)->name, "*off") == 0) {
#else
			for (j = 0; j < skin->numSurfaces; j++)
			{
				// the names have both been lowercased
				//Raz: why is this using the shader name and not the surface name?
				if (!strcmp(((shader_t*)skin->surfaces[j]->shader)->name, "*off")) {
#endif
					G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, skin->surfaces[j]->name, G2SURFACEFLAG_OFF);
				}
				else
				{
					int	flags = 0;
#ifndef REND2
					const int surfaceNum = G2_IsSurfaceLegal((void*)ghlInfo->currentModel, skin->surfaces[j]->name, &flags);
					if (surfaceNum != -1 && !(flags & G2SURFACEFLAG_OFF))	//only turn on if it's not an "_off" surface
					{
#else
					int surfaceNum = G2_IsSurfaceLegal((void*)ghlInfo->currentModel, skin->surfaces[j]->name, &flags);
					if ((surfaceNum != -1) && (!(flags & G2SURFACEFLAG_OFF)))	//only turn on if it's not an "_off" surface
					{
#endif
						G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, skin->surfaces[j]->name, 0);
					}
					}
				}
			}

		// return a named surfaces off flags - should tell you if this surface is on or off.
		int G2_IsSurfaceOff(CGhoul2Info * ghlInfo, surfaceInfo_v & slist, const char* surfaceName)
		{
#ifndef REND2
			const model_t* mod = const_cast<model_t*>(ghlInfo->currentModel);
			int					surfIndex = -1;

			// did we find a ghoul 2 model or not?
			if (!mod->mdxm)
			{
				return 0;
			}

			// first find if we already have this surface in the list
			const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surfIndex);
#else
			model_t* mod = (model_t*)ghlInfo->currentModel;
			int					surfIndex = -1;
			mdxmSurface_t* surf = 0;
			mdxmHeader_t* mdxm = mod->data.glm->header;

			// did we find a ghoul 2 model or not?
			if (!mdxm)
			{
				return 0;
			}

			// first find if we already have this surface in the list
			surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surfIndex);
#endif
			if (surf)
			{
				// set descendants value
				return slist[surfIndex].offFlags;
			}
			// ok, we didn't find it in the surface list. Lets look at the original surface then.

#ifndef REND2
			auto surface = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod->mdxm) + mod->mdxm->ofsSurfHierarchy);

			for (int i = 0; i < mod->mdxm->numSurfaces; i++)
			{
#else
			mdxmSurfHierarchy_t* surface = (mdxmSurfHierarchy_t*)((byte*)mdxm + mdxm->ofsSurfHierarchy);

			for (int i = 0; i < mdxm->numSurfaces; i++)
			{
#endif
				if (!Q_stricmp(surfaceName, surface->name))
				{
					return surface->flags;
				}
				// find the next surface
#ifndef REND2
				surface = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surface) + reinterpret_cast<intptr_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->
					childIndexes[surface->numChildren]));
#else
				surface = (mdxmSurfHierarchy_t*)((byte*)surface + (intptr_t)(&((mdxmSurfHierarchy_t*)0)->childIndexes[surface->numChildren]));
#endif
			}

			assert(0);
			return 0;
			}

		static void G2_FindRecursiveSurface(model_t * currentModel, int surfaceNum, surfaceInfo_v & root_list, int* active_surfaces)
		{
			const mdxmSurface_t* surface = (mdxmSurface_t*)G2_FindSurface(currentModel, surfaceNum, 0);
#ifdef REND2
			const byte* mdxm = (byte*)currentModel->data.glm->header;
#else
			const byte* mdxm = (byte*)currentModel->mdxm;
#endif
			const mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)(mdxm + sizeof(mdxmHeader_t));
			const mdxmSurfHierarchy_t* surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surface->thisSurfaceIndex]);

			// see if we have an override surface in the surface list
			const surfaceInfo_t* surf_override = G2_FindOverrideSurface(surfaceNum, root_list);

			// really, we should use the default flags for this surface unless it's been overriden
			int offFlags = surf_info->flags;

			// set the off flags if we have some
			if (surf_override)
			{
				offFlags = surf_override->offFlags;
			}

			// if this surface is not off, indicate as such in the active surface list
			if (!(offFlags & G2SURFACEFLAG_OFF))
			{
				active_surfaces[surfaceNum] = 1;
			}
			else
				// if we are turning off all descendants, then stop this recursion now
				if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
				{
					return;
				}

			// now recursively call for the children
			for (int i = 0; i < surf_info->numChildren; i++)
			{
				surfaceNum = surf_info->childIndexes[i];
				G2_FindRecursiveSurface(currentModel, surfaceNum, root_list, active_surfaces);
			}
		}
#endif

#if !defined(SP_GAME) || defined(REND2)
#ifdef REND2
		static void G2_RemoveRedundantGeneratedSurfaces(surfaceInfo_v & slist, int* activeSurfaces)
		{
#else
		void G2_RemoveRedundantGeneratedSurfaces(surfaceInfo_v & slist, const int* activeSurfaces)
		{
#endif
			// walk the surface list, removing surface overrides or generated surfaces that are pointing at surfaces that aren't active anymore
			for (size_t i = 0; i < slist.size(); i++)
			{
				if (slist[i].surface != -1)
				{
					// is this a generated surface?
					if (slist[i].offFlags & G2SURFACEFLAG_GENERATED)
					{
						// if it's not in the list, remove it
						if (!activeSurfaces[slist[i].genPolySurfaceIndex & 0xffff])
						{
							G2_RemoveSurface(slist, i);
						}
					}
					// no, so it does point back at a legal surface
					else
					{
						// if it's not in the list, remove it
						if (!activeSurfaces[slist[i].surface])
						{
							G2_RemoveSurface(slist, i);
						}
					}
				}
			}
		}
#endif

		qboolean G2_SetRootSurface(CGhoul2Info_v & ghoul2, const int modelIndex, const char* surfaceName)
		{
#if defined(SP_GAME) && !defined(REND2)
			uint32_t flags = 0;
			assert(modelIndex >= 0 && modelIndex < ghoul2.size());
			assert(ghoul2[modelIndex].currentModel);
			assert(ghoul2[modelIndex].currentModel->mdxm);
			// first find if we already have this surface in the list
			const int surf = G2_IsSurfaceLegal(ghoul2[modelIndex].currentModel, surfaceName, &flags);
			if (surf != -1)
			{
#else
#ifndef REND2
			int					flags = 0;
#elif defined(SP_GAME)
			int					surf = 0;
			uint32_t			flags = 0;

			assert(modelIndex >= 0 && modelIndex < ghoul2.size());
#else
			int					surf = 0;
			int					flags = 0;
			int* activeSurfaces = nullptr, * activeBones = nullptr;
#endif

			assert(ghoul2[modelIndex].currentModel && ghoul2[modelIndex].animModel);

#ifdef REND2
			model_t* mod_m = (model_t*)ghoul2[modelIndex].currentModel;
			model_t* mod_a = (model_t*)ghoul2[modelIndex].animModel;
			mdxmHeader_t* mdxm = mod_m->data.glm->header;
			mdxaHeader_t* mdxa = mod_a->data.gla;

			// did we find a ghoul 2 model or not?
			if (!mdxm)
			{
				return qfalse;
			}

			// first find if we already have this surface in the list
			surf = G2_IsSurfaceLegal(mod_m, surfaceName, &flags);
			if (surf != -1)
			{
#ifndef SP_GAME
				// first see if this ghoul2 model already has this as a root surface
				if (ghoul2[modelIndex].mSurfaceRoot == surf)
				{
					return qtrue;
				}
#endif
#else
			const auto mod_m = const_cast<model_t*>(ghoul2[modelIndex].currentModel);
			const model_t* mod_a = const_cast<model_t*>(ghoul2[modelIndex].animModel);

			// did we find a ghoul 2 model or not?
			if (!mod_m->mdxm)
			{
				return qfalse;
			}

			// first find if we already have this surface in the list
			const int surf = G2_IsSurfaceLegal(mod_m, surfaceName, &flags);
			if (surf != -1)
			{
				// first see if this ghoul2 model already has this as a root surface
				if (ghoul2[modelIndex].mSurfaceRoot == surf)
				{
					return qtrue;
				}
#endif
#endif

				// set the root surface
				ghoul2[modelIndex].mSurfaceRoot = surf;

#ifdef SP_GAME
				return qtrue;
			}
			assert(0);
			return qfalse;
			}

#ifndef REND2
		extern int G2_DecideTraceLod(CGhoul2Info & ghoul2, int useLod);
#endif

		int G2_AddSurface(CGhoul2Info * ghoul2, const int surfaceNumber, const int poly_number, const float barycentric_i, const float barycentric_j, int lod)
		{
#ifdef REND2
			surfaceInfo_t temp_slist_entry;
#endif

			// decide if LOD is legal
			lod = G2_DecideTraceLod(*ghoul2, lod);

			// first up, see if we have a free one already set up  - look only from the end of the constant surfaces onwards
			size_t i = 0;
			for (i = 0; i < ghoul2->mSlist.size(); i++)
			{
#else
				// ok, now the tricky bits.
				// firstly, generate a list of active / on surfaces below the root point

				// gimme some space to put this list into
#ifndef REND2
				const auto activeSurfaces = static_cast<int*>(Z_Malloc(mod_m->mdxm->numSurfaces * 4, TAG_GHOUL2, qtrue));
				memset(activeSurfaces, 0, static_cast<size_t>(mod_m->mdxm->numSurfaces) * 4);
				const auto active_bones = static_cast<int*>(Z_Malloc(mod_a->mdxa->numBones * 4, TAG_GHOUL2, qtrue));
				memset(active_bones, 0, static_cast<size_t>(mod_a->mdxa->numBones) * 4);
#else
				activeSurfaces = (int*)Z_Malloc(mdxm->numSurfaces * 4, TAG_GHOUL2, qtrue);
				memset(activeSurfaces, 0, (static_cast<size_t>(mdxm->numSurfaces) * 4));
				activeBones = (int*)Z_Malloc(mdxa->numBones * 4, TAG_GHOUL2, qtrue);
				memset(activeBones, 0, (static_cast<size_t>(mdxa->numBones) * 4));
#endif

				G2_FindRecursiveSurface(mod_m, surf, ghoul2[modelIndex].mSlist, activeSurfaces);

				// now generate the used bone list
#ifndef REND2
				CConstructBoneList	cbl(ghoul2[modelIndex].mSurfaceRoot,
					active_bones,
					ghoul2[modelIndex].mSlist,
					mod_m,
					ghoul2[modelIndex].mBlist);

				G2_ConstructUsedBoneList(cbl);
#else
				CConstructBoneList	CBL(ghoul2[modelIndex].mSurfaceRoot,
					activeBones,
					ghoul2[modelIndex].mSlist,
					mod_m,
					ghoul2[modelIndex].mBlist);

				G2_ConstructUsedBoneList(CBL);
#endif

				// now remove all procedural or override surfaces that refer to surfaces that arent on this list
				G2_RemoveRedundantGeneratedSurfaces(ghoul2[modelIndex].mSlist, activeSurfaces);

				// now remove all bones that are pointing at bones that aren't active
#ifndef REND2
				G2_RemoveRedundantBoneOverrides(ghoul2[modelIndex].mBlist, active_bones);

				// then remove all bolts that point at surfaces or bones that *arent* active.
				G2_RemoveRedundantBolts(ghoul2[modelIndex].mBltlist, ghoul2[modelIndex].mSlist, activeSurfaces, active_bones);
#else
				G2_RemoveRedundantBoneOverrides(ghoul2[modelIndex].mBlist, activeBones);

				// then remove all bolts that point at surfaces or bones that *arent* active.
				G2_RemoveRedundantBolts(ghoul2[modelIndex].mBltlist, ghoul2[modelIndex].mSlist, activeSurfaces, activeBones);
#endif

				// then remove all models on this ghoul2 instance that use those bolts that are being removed.
				for (int i = 0; i < ghoul2.size(); i++)
				{
					// are we even bolted to anything?
					if (ghoul2[i].mModelindex != -1 && ghoul2[i].mModelBoltLink != -1) // skip slots already removed (Debug assert in G2API_RemoveGhoul2Model when a saber cut a limb)
					{
#ifndef REND2
						const int	bolt_mod = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
						const int	bolt_num = ghoul2[i].mModelBoltLink >> BOLT_SHIFT & BOLT_AND;
						// if either the bolt list is too small, or the bolt we are pointing at references nothing, remove this model
						if (static_cast<int>(ghoul2[bolt_mod].mBltlist.size()) <= bolt_num ||
							ghoul2[bolt_mod].mBltlist[bolt_num].boneNumber == -1 &&
							ghoul2[bolt_mod].mBltlist[bolt_num].surfaceNumber == -1)
						{
							CGhoul2Info_v* g2i = &ghoul2;
							G2API_RemoveGhoul2Model(&g2i, i);
						}
					}
				}
				//No support for this, for now.

				// remember to free what we used
				Z_Free(activeSurfaces);
				Z_Free(active_bones);

				return qtrue;
#else
						int	bolt_mod = (ghoul2[i].mModelBoltLink >> MODEL_SHIFT) & MODEL_AND;
						int	bolt_num = (ghoul2[i].mModelBoltLink >> BOLT_SHIFT) & BOLT_AND;
						// if either the bolt list is too small, or the bolt we are pointing at references nothing, remove this model
						if (((int)ghoul2[bolt_mod].mBltlist.size() <= bolt_num) ||
							((ghoul2[bolt_mod].mBltlist[bolt_num].boneNumber == -1) &&
								(ghoul2[bolt_mod].mBltlist[bolt_num].surfaceNumber == -1)))
						{
							CGhoul2Info_v* g2i = &ghoul2;
							G2API_RemoveGhoul2Model((CGhoul2Info_v**)&g2i, i);
						}
			}
		}

				// remember to free what we used
				Z_Free(activeSurfaces);
				Z_Free(activeBones);

				return (qtrue);
#endif
			}
			return qfalse;
		}

#ifdef REND2
		extern int G2_DecideTraceLod(CGhoul2Info & ghoul2, int useLod);
		int G2_AddSurface(CGhoul2Info * ghoul2, int surfaceNumber, int poly_number, float barycentric_i, float barycentric_j, int lod)
		{
			surfaceInfo_t temp_slist_entry;

			// decide if LOD is legal
			lod = G2_DecideTraceLod(*(CGhoul2Info*)(ghoul2), lod);
#else
		extern int G2_DecideTraceLod(const CGhoul2Info & ghoul2, const int useLod);
		int G2_AddSurface(CGhoul2Info * ghoul2, const int surfaceNumber, const int poly_number, const float barycentric_i, const float barycentric_j, int lod)
		{
			surfaceInfo_t temp_slist_entry;

			// decide if LOD is legal
			lod = G2_DecideTraceLod(*ghoul2, lod);
#endif

			// first up, see if we have a free one already set up  - look only from the end of the constant surfaces onwards
			for (size_t i = 0; i < ghoul2->mSlist.size(); i++)
			{
#endif
				// is the surface count -1? That would indicate it's free
				if (ghoul2->mSlist[i].surface == -1)
				{
#ifdef SP_GAME
					break;
				}
			}
			if (i == ghoul2->mSlist.size())
			{
#ifdef REND2
				ghoul2->mSlist.push_back(surfaceInfo_t());
#else
				ghoul2->mSlist.emplace_back();
#endif
			}
#endif
			ghoul2->mSlist[i].offFlags = G2SURFACEFLAG_GENERATED;
			ghoul2->mSlist[i].surface = 10000; // no model will ever have 10000 surfaces
			ghoul2->mSlist[i].genBarycentricI = barycentric_i;
			ghoul2->mSlist[i].genBarycentricJ = barycentric_j;
#ifdef REND2
			ghoul2->mSlist[i].genPolySurfaceIndex = ((poly_number & 0xffff) << 16) | (surfaceNumber & 0xffff);
#else
			ghoul2->mSlist[i].genPolySurfaceIndex = (poly_number & 0xffff) << 16 | surfaceNumber & 0xffff;
#endif
			ghoul2->mSlist[i].genLod = lod;
			return i;
#ifndef SP_GAME
		}
		}

		// ok, didn't find one. Better create one

		temp_slist_entry.offFlags = G2SURFACEFLAG_GENERATED;
		temp_slist_entry.surface = 10000;
		temp_slist_entry.genBarycentricI = barycentric_i;
		temp_slist_entry.genBarycentricJ = barycentric_j;
#ifndef REND2
		temp_slist_entry.genPolySurfaceIndex = (poly_number & 0xffff) << 16 | surfaceNumber & 0xffff;
#else
		temp_slist_entry.genPolySurfaceIndex = ((poly_number & 0xffff) << 16) | (surfaceNumber & 0xffff);
#endif
		temp_slist_entry.genLod = lod;

		ghoul2->mSlist.push_back(temp_slist_entry);

#ifndef REND2
		return ghoul2->mSlist.size() - 1;
#else
		return (ghoul2->mSlist.size() - 1);
#endif
#endif
		}

		qboolean G2_RemoveSurface(surfaceInfo_v & slist, const int index)
		{
			// did we find it?
			if (index != -1)
			{
				// set us to be the 'not active' state
				slist[index].surface = -1;

#if defined(SP_GAME) && !defined(REND2)
				return qtrue;
			}
			assert(0);
			return qfalse;
		}

		int G2_GetParentSurface(const CGhoul2Info * ghlInfo, const int index)
		{
			assert(ghlInfo->currentModel);
			assert(ghlInfo->currentModel->mdxm);
			const mdxmHierarchyOffsets_t* surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(
				ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));

			// walk each surface and see if this index is listed in it's children
			const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(ghlInfo->currentModel, index, 0));
			const mdxmSurfHierarchy_t* surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surf_indexes + surf_indexes->
				offsets[surf->thisSurfaceIndex]);

			return surf_info->parentIndex;
		}

		int G2_GetSurfaceIndex(const CGhoul2Info * ghlInfo, const char* surfaceName)
		{
			uint32_t flags = 0;
			assert(ghlInfo->currentModel);
			return G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
		}

		int G2_IsSurfaceRendered(const CGhoul2Info * ghlInfo, const char* surfaceName, const surfaceInfo_v & slist)
		{
			uint32_t flags = 0u; //, surfFlags = 0;
#else
				unsigned int new_size = slist.size();
				// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
				for (int i = slist.size() - 1; i > -1; i--)
				{
					if (slist[i].surface == -1)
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
				if (new_size != slist.size())
				{
					// yes, so lets do it
					slist.resize(new_size);
				}

				return qtrue;
		}

			assert(0);

			// no
			return qfalse;
		}

#ifdef REND2
#ifdef SP_GAME
		int G2_GetParentSurface(const CGhoul2Info * ghlInfo, const int index)
		{
#else
		int G2_GetParentSurface(CGhoul2Info * ghlInfo, const int index)
		{
#endif
			model_t* mod = (model_t*)ghlInfo->currentModel;
			mdxmSurface_t* surf = 0;
			mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)mod->data.glm->header + sizeof(mdxmHeader_t));
			mdxmSurfHierarchy_t* surf_info = 0;

			// walk each surface and see if this index is listed in it's children
#ifdef SP_GAME
			surf = (mdxmSurface_t*)G2_FindSurface(mod, index, 0);
#else
			surf = (mdxmSurface_t*)G2_FindSurface((void*)mod, index, 0);
#endif
			surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf->thisSurfaceIndex]);

			return surf_info->parentIndex;
		}

#ifdef SP_GAME
		int G2_GetSurfaceIndex(const CGhoul2Info * ghlInfo, const char* surfaceName)
		{
#else
		int G2_GetSurfaceIndex(CGhoul2Info * ghlInfo, const char* surfaceName)
		{
#endif
			model_t* mod = (model_t*)ghlInfo->currentModel;
#ifdef SP_GAME
			uint32_t	flags = 0;
#else
			int			flags = 0;
#endif
#else
		int G2_GetParentSurface(CGhoul2Info * ghlInfo, const int index)
		{
			const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
			const auto surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mod->mdxm) + sizeof(mdxmHeader_t));

			// walk each surface and see if this index is listed in it's children
			const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, index, 0));
			const mdxmSurfHierarchy_t* surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf_indexes) + surf_indexes->offsets[surf->
				thisSurfaceIndex]);

			return surf_info->parentIndex;
		}

		int G2_GetSurfaceIndex(CGhoul2Info * ghlInfo, const char* surfaceName)
		{
			const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
			int			flags = 0;
#endif

			return G2_IsSurfaceLegal(mod, surfaceName, &flags);
		}

#ifdef SP_GAME
		int G2_IsSurfaceRendered(const CGhoul2Info * ghlInfo, const char* surfaceName, const surfaceInfo_v & slist)
		{
			uint32_t				flags = 0;//, surfFlags = 0;
#else
		int G2_IsSurfaceRendered(CGhoul2Info * ghlInfo, const char* surfaceName, surfaceInfo_v & slist)
		{
			int						flags = 0;//, surfFlags = 0;
#endif
#endif
			int surf_index = 0;
			assert(ghlInfo->currentModel);
#ifdef REND2
			assert(ghlInfo->currentModel->data.glm && ghlInfo->currentModel->data.glm->header);
			if (!ghlInfo->currentModel->data.glm || !ghlInfo->currentModel->data.glm->header)
			{
				return -1;
			}

			// now travel up the skeleton to see if any of it's ancestors have a 'no descendants' turned on

			// find the original surface in the surface list
			int surf_num = G2_IsSurfaceLegal((model_t*)ghlInfo->currentModel, surfaceName, &flags);
			if (surf_num != -1)
			{//must be legal
				const mdxmHierarchyOffsets_t* surf_indexes = (mdxmHierarchyOffsets_t*)((byte*)ghlInfo->currentModel->data.glm->header + sizeof(mdxmHeader_t));
				const mdxmSurfHierarchy_t* surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf_num]);
#else
			assert(ghlInfo->currentModel->mdxm);
			if (!ghlInfo->currentModel->mdxm)
			{
				return -1;
			}

			// now travel up the skeleton to see if any of it's ancestors have a 'no descendants' turned on

			// find the original surface in the surface list
#ifdef SP_GAME
			int surf_num = G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
#else
			int surf_num = G2_IsSurfaceLegal(const_cast<model_t*>(ghlInfo->currentModel), surfaceName, &flags);
#endif
			if (surf_num != -1)
			{//must be legal
				//must be legal
				const mdxmHierarchyOffsets_t* surf_indexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(
					ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));
				const mdxmSurfHierarchy_t* surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surf_indexes + surf_indexes->
					offsets[surf_num]);
#endif
				surf_num = surf_info->parentIndex;
				// walk the surface hierarchy up until we hit the root
				// a parent index outside the model (bad or stale model data) ends the walk instead of reading outside it
				// (SJE MP crash in CG_General -> BG_GetRootSurfNameWithVariant, 2026-11-17)
				int walk_guard = 0;
				while (surf_num != -1)
				{
#ifdef REND2
					if (surf_num < 0 || surf_num >= ghlInfo->currentModel->data.glm->header->numSurfaces || ++walk_guard > ghlInfo->currentModel->data.glm->header->numSurfaces
						|| surf_indexes->offsets[surf_num] <= 0 || surf_indexes->offsets[surf_num] >= ghlInfo->currentModel->data.glm->header->ofsEnd)
					{
						break;
					}
					const mdxmSurface_t* parent_surf = nullptr;
#ifdef SP_GAME
					uint32_t					parent_flags = 0;
#else
					int						parent_flags = 0;
#endif
					const mdxmSurfHierarchy_t* parent_surf_info = nullptr;

					parent_surf_info = (mdxmSurfHierarchy_t*)((byte*)surf_indexes + surf_indexes->offsets[surf_num]);

					// find the original surface in the surface list
					//G2 was bug, above comment was accurate, but we don't want the original flags, we want the parent flags
					G2_IsSurfaceLegal((model_t*)ghlInfo->currentModel, parent_surf_info->name, &parent_flags);

					// now see if we already have overriden this surface in the slist
					parent_surf = G2_FindSurface(ghlInfo, slist, parent_surf_info->name, &surf_index);
#else
					if (surf_num < 0 || surf_num >= ghlInfo->currentModel->mdxm->numSurfaces || ++walk_guard > ghlInfo->currentModel->mdxm->numSurfaces
						|| surf_indexes->offsets[surf_num] <= 0 || surf_indexes->offsets[surf_num] >= ghlInfo->currentModel->mdxm->ofsEnd)
					{
						break;
					}
#ifdef SP_GAME
					uint32_t parent_flags = 0u;
#else
					int						parent_flags = 0;
#endif

					const mdxmSurfHierarchy_t* parent_surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surf_indexes +
						surf_indexes->offsets[
							surf_num]);

					// find the original surface in the surface list
					//G2 was error, above comment was accurate, but we don't want the original flags, we want the parent flags
#ifdef SP_GAME
					G2_IsSurfaceLegal(ghlInfo->currentModel, parent_surf_info->name, &parent_flags);
#else
					G2_IsSurfaceLegal(const_cast<model_t*>(ghlInfo->currentModel), parent_surf_info->name, &parent_flags);
#endif

					// now see if we already have overriden this surface in the slist
					const mdxmSurface_t* parent_surf = G2_FindSurface(ghlInfo, slist, parent_surf_info->name, &surf_index);
#endif
					if (parent_surf)
					{
						// set descendants value
						parent_flags = slist[surf_index].offFlags;
					}
					// now we have the parent flags, lets see if any have the 'no descendants' flag set
					if (parent_flags & G2SURFACEFLAG_NODESCENDANTS)
					{
						flags |= G2SURFACEFLAG_OFF;
						break;
					}
					// set up scan of next parent
					surf_num = parent_surf_info->parentIndex;
				}
			}
			else
			{
				return -1;
			}
			if (flags == 0)
			{//it's not being overridden by a parent
				//it's not being overridden by a parent
				// now see if we already have overriden this surface in the slist
				const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surf_index);
				if (surf)
				{
					// set descendants value
					flags = slist[surf_index].offFlags;
				}
				// ok, at this point in flags we have what this surface is set to, and the index of the surface itself
			}
			return flags;
			}