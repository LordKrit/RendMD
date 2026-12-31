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

#include "rd-vanilla/tr_local.h"

#ifdef SP_GAME
#include <map>

#include "qcommon/sstring.h"
#else
#ifdef DEDICATED
#include <map>
#else
/*
============================================================================

SKINS

============================================================================
*/

static char* CommaParse(char** data_p);
#endif
//can't be dec'd here since we need it for non-dedicated builds now as well.

/*
===============
RE_RegisterSkin

===============
*/

bool gServerSkinHack = false;

shader_t* R_FindServerShader(const char* name, const int* lightmapIndexes, const byte* styles);
static char* CommaParse(char** data_p);
#define MAX_SKINNAME_LONG 256 // a multi-part skin name may be this long (2026-11-16)
#endif

/*
============================================================================

SKINS

============================================================================
*/

/*
==================
CommaParse

This is unfortunate, but the skin files aren't
compatible with our normal parsing rules.
==================
*/
static char* CommaParse(char** data_p) {
	int c = 0;
	static	char	com_token[MAX_TOKEN_CHARS];

	char* data = *data_p;
	int len = 0;
	com_token[0] = 0;

	// make sure incoming data is valid
	if (!data) {
		*data_p = nullptr;
		return com_token;
	}

	while (true) {
		// skip whitespace
#if defined(SP_GAME) || defined(DEDICATED)
		while ((c = *reinterpret_cast<const unsigned char*>(data)) <= ' ') {
#else
		while ((c = *(const unsigned char* /*eurofix*/)data) <= ' ') {
#endif
			if (!c) {
				break;
			}
			data++;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/')
		{
			while (*data && *data != '\n')
				data++;
		}
		// skip /* */ comments
		else if (c == '/' && data[1] == '*')
		{
			while (*data && (*data != '*' || data[1] != '/'))
			{
				data++;
			}
			if (*data)
			{
				data += 2;
			}
		}
		else
		{
			break;
		}
		}

	if (c == 0) {
		return "";
	}

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (true)
		{
			c = *data++;
			if (c == '\"' || !c)
			{
				com_token[len] = 0;
				*data_p = data;
				return com_token;
			}
			if (len < MAX_TOKEN_CHARS - 1)
			{
				com_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do
	{
		if (len < MAX_TOKEN_CHARS - 1)
		{
			com_token[len] = c;
			len++;
		}
		data++;
		c = *data;
	} while (c > 32 && c != ',');

	com_token[len] = 0;

	*data_p = data;
	return com_token;
	}

#ifdef SP_GAME
/*
class CStringComparator
{
public:
	bool operator()(const char *s1, const char *s2) const { return(stricmp(s1, s2) < 0); }
};
*/
using AnimationCFGs_t = std::map<sstring_t, char* /*, CStringComparator*/ >;
AnimationCFGs_t AnimationCFGs;

// I added this function for development purposes (and it's VM-safe) so we don't have problems
//	with our use of cached models but uncached animation.cfg files (so frame sequences are out of sync
//	if someone rebuild the model while you're ingame and you change levels)...
//
// Usage:  call with psDest == NULL for a size enquire (for malloc),
//				then with NZ ptr for it to copy to your supplied buffer...
//
int RE_GetAnimationCFG(const char* ps_cfg_filename, char* ps_dest, const int i_dest_size)
{
	char* ps_text = nullptr;

	const auto it = AnimationCFGs.find(ps_cfg_filename);
	if (it != AnimationCFGs.end())
	{
		ps_text = (*it).second;
	}
	else
	{
		// not found, so load it...
		//
		fileHandle_t f = 0;
		const int i_len = ri.FS_FOpenFileRead(ps_cfg_filename, &f, qfalse);
		if (i_len <= 0)
		{
			return 0;
		}

		ps_text = static_cast<char*>(R_Malloc(i_len + 1, TAG_ANIMATION_CFG, qfalse));

		ri.FS_Read(ps_text, i_len, f);
		ps_text[i_len] = '\0';
		ri.FS_FCloseFile(f);

		AnimationCFGs[ps_cfg_filename] = ps_text;
	}

	if (ps_text)	// sanity, but should always be NZ
	{
		if (ps_dest)
		{
			Q_strncpyz(ps_dest, ps_text, i_dest_size);
		}

		return strlen(ps_text);
	}

	return 0;
}

// only called from devmapbsp, devmapall, or ...
//
void RE_AnimationCFGs_DeleteAll()
{
	for (const auto& animation_cfg : AnimationCFGs)
	{
		char* ps_text = animation_cfg.second;
		R_Free(ps_text);
	}

	AnimationCFGs.clear();
}

/*
===============
RE_SplitSkins
input = skinname, possibly being a macro for three skins
return= true if three part skins found
output= qualified names to three skins if return is true, undefined if false
===============
*/
bool RE_SplitSkins(const char* i_nname, char* skinhead, char* skintorso, char* skinlower)
{	//INname= "models/players/jedi_tf/|head01_skin1|torso01|lower01";
	if (strchr(i_nname, '|'))
	{
		char name[MAX_QPATH];
		strcpy(name, i_nname);
#else
/*
===============
RE_SplitSkins
input = skinname, possibly being a macro for three skins
return= true if three part skins found
output= qualified names to three skins if return is true, undefined if false
===============
*/
#ifdef DEDICATED
static bool RE_SplitSkins(const char* INname, char* skinhead, char* skintorso, char* skinlower)
{
	if (strchr(INname, '|'))
	{
		char name[MAX_SKINNAME_LONG];
		Q_strncpyz(name, INname, sizeof name);
#else
static bool RE_SplitSkins(const char* i_nname, char* skinhead, char* skintorso, char* skinlower)
{	//INname= "models/players/jedi_tf/|head01_skin1|torso01|lower01";
	if (strchr(i_nname, '|'))
	{
		char name[MAX_SKINNAME_LONG];
		Q_strncpyz(name, i_nname, sizeof name);
#endif
#endif
		char* p = strchr(name, '|');
		*p = 0;
		p++;
		//fill in the base path
		Q_strncpyz(skinhead, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them
		Q_strncpyz(skintorso, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them
		Q_strncpyz(skinlower, name, MAX_QPATH); // callers' buffers are MAX_QPATH: a long skin name overflowed them

		//now get the the individual files

		//advance to second
		char* p2 = strchr(p, '|');
#ifdef DEDICATED
		assert(p2);
#endif
		if (!p2)
		{
			return false;
		}
		*p2 = 0;
		p2++;
		Q_strcat(skinhead, MAX_QPATH, p);
		Q_strcat(skinhead, MAX_QPATH, ".skin");

		//advance to third
		p = strchr(p2, '|');
#ifdef DEDICATED
		assert(p);
#endif
		if (!p)
		{
			return false;
		}
		*p = 0;
		p++;
		Q_strcat(skintorso, MAX_QPATH, p2);
		Q_strcat(skintorso, MAX_QPATH, ".skin");

		Q_strcat(skinlower, MAX_QPATH, p);
		Q_strcat(skinlower, MAX_QPATH, ".skin");

		return true;
	}
	return false;
}

// given a name, go get the skin we want and return
#ifdef SP_GAME
qhandle_t RE_RegisterIndividualSkin(const char* name, const qhandle_t h_skin)
{
	skinSurface_t* surf = nullptr;
#elif !defined(DEDICATED)
static qhandle_t RE_RegisterIndividualSkin(const char* name, const qhandle_t h_skin)
{
#else
static qhandle_t RE_RegisterIndividualSkin(const char* name, const qhandle_t hSkin)
{
#endif
	char* text = nullptr, * text_p = nullptr;
	char		surf_name[MAX_QPATH];

	// load and parse the skin file
#ifdef DEDICATED
	ri.FS_ReadFile(name, reinterpret_cast<void**>(&text));
	if (!text)
	{
#ifndef FINAL_BUILD
		Com_Printf("WARNING: RE_RegisterSkin( '%s' ) failed to load!\n", name);
#endif
		return 0;
	}

	assert(tr.skins[hSkin]); //should already be setup, but might be an 3part append

	skin_t* skin = tr.skins[hSkin];
#else
#ifdef SP_GAME
	ri.FS_ReadFile(name, reinterpret_cast<void**>(&text));
	if (!text) {
#else
	ri.FS_ReadFile(name, (void**)&text);
	if (!text) {
#ifndef FINAL_BUILD
		ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) failed to load!\n", name);
#endif
#endif
		return 0;
	}

	assert(tr.skins[h_skin]);	//should already be setup, but might be an 3part append

	skin_t* skin = tr.skins[h_skin];
#endif

	text_p = text;
	while (text_p && *text_p) {
		// get surface name
		const char* token = CommaParse(&text_p);
		Q_strncpyz(surf_name, token, sizeof surf_name);

		if (!token[0]) {
			break;
		}
		// lowercase the surface name so skin compares are faster
		Q_strlwr(surf_name);

		if (*text_p == ',') {
			text_p++;
		}

		if (strncmp(token, "tag_", 4) == 0) {	//these aren't in there, but just in case you load an id style one...
			//these aren't in there, but just in case you load an id style one...
			continue;
		}

		// parse the shader name
		token = CommaParse(&text_p);

		if (strlen(surf_name) >= 4 && strcmp(&surf_name[strlen(surf_name) - 4], "_off") == 0)
		{
			if (strcmp(token, "*off") == 0)
			{
				continue;	//don't need these double offs
			}
			surf_name[strlen(surf_name) - 4] = 0;	//remove the "_off"
		}
#ifdef DEDICATED
		if (static_cast<int>(std::size(skin->surfaces)) <= skin->numSurfaces)
		{
			assert(static_cast<int>(sizeof skin->surfaces / sizeof skin->surfaces[0]) > skin->numSurfaces);
			Com_Printf("WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
			break;
		}
		const auto surf = static_cast<skinSurface_t*>(Hunk_Alloc(sizeof * skin->surfaces[0], h_low));
		skin->surfaces[skin->numSurfaces] = reinterpret_cast<_skinSurface_t*>(surf);
#else
		// skip a surface this skin already has (3-part skins made of full copies list each surface three times;
		// the renderer uses the first match anyway) so they don't run into the surface limit; "*off" entries are always kept
		bool skinDupSurface = false;
		for (int existing = 0; existing < skin->numSurfaces; existing++)
		{
			if (!strcmp(skin->surfaces[existing]->name, surf_name))
			{
				skinDupSurface = true;
				break;
			}
		}
		if (skinDupSurface && strcmp(token, "*off") != 0) // an "*off" entry still turns its surface off
		{
			continue;
		}
		if (static_cast<unsigned>(skin->numSurfaces) >= std::size(skin->surfaces))
		{
			assert(ARRAY_LEN(skin->surfaces) > static_cast<unsigned>(skin->numSurfaces));
#ifdef SP_GAME
			ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
			break;
		}
		surf = skin->surfaces[skin->numSurfaces] = static_cast<skinSurface_t*>(R_Hunk_Alloc(sizeof * skin->surfaces[0], qtrue));
#else
			ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) more than %u surfaces!\n", name, std::size(skin->surfaces));
			break;
	}
		const auto surf = static_cast<skinSurface_t*>(Hunk_Alloc(sizeof * skin->surfaces[0], h_low));
		skin->surfaces[skin->numSurfaces] = (_skinSurface_t*)surf;
#endif
#endif
		Q_strncpyz(surf->name, surf_name, sizeof surf->name);

#ifdef SP_GAME
		surf->shader = R_FindShader(token, lightmapsNone, stylesDefault, qtrue);
#else
		if (gServerSkinHack)	surf->shader = R_FindServerShader(token, lightmapsNone, stylesDefault);
		else					surf->shader = R_FindShader(token, lightmapsNone, stylesDefault, qtrue);
#endif
		skin->numSurfaces++;
	}

	ri.FS_FreeFile(text);

	// never let a skin have 0 shaders
	if (skin->numSurfaces == 0) {
		return 0;		// use default skin
	}

#ifndef DEDICATED
	return h_skin;
#else
	return hSkin;
#endif
}

#ifndef SP_GAME
// (2026-11-16, DH) a multi-part skin name ("models/players/<folder>/|head|torso|lower") may be longer than MAX_QPATH
// when the character's folder name is long (omicron_iridonian_nohood): each part file must still fit in MAX_QPATH,
// and the skin table keeps a short key for the long name (its start plus a hash)
static qboolean RE_LongSkinNameOk(const char* name)
{
	const char* bar = strchr(name, '|');
	if (!bar)
	{
		return qtrue;
	}
	const int base = static_cast<int>(bar - name);
	const char* p = bar + 1;
	while (*p)
	{
		const char* end = strchr(p, '|');
		const int len = end ? static_cast<int>(end - p) : static_cast<int>(strlen(p));
		if (base + len + 5 >= MAX_QPATH)
		{
			return qfalse;
		}
		if (!end)
		{
			break;
		}
		p = end + 1;
	}
	return qtrue;
}

static const char* RE_SkinKey(const char* name)
{
	static char key[MAX_QPATH];
	const size_t len = strlen(name);
	if (len < MAX_QPATH)
	{
		return name;
	}
	unsigned int h = 2166136261u;
	for (size_t i = 0; i < len; i++)
	{
		h ^= static_cast<unsigned char>(tolower(static_cast<unsigned char>(name[i])));
		h *= 16777619u;
	}
	Com_sprintf(key, sizeof key, "%.48s#%08x", name, h);
	return key;
}
#endif

/*
===============
RE_RegisterSkin

===============
*/
qhandle_t RE_RegisterSkin(const char* name)
{
	qhandle_t	h_skin = 0;
	skin_t* skin = nullptr;

#ifdef SP_GAME
	if (!tr.numSkins)
	{
		R_InitSkins(); //make sure we have numSkins set to at least one.
	}

	if (!name || !name[0])
	{
		Com_Printf("Empty name passed to RE_RegisterSkin\n");
		return 0;
	}

	if (strlen(name) >= MAX_QPATH)
	{
		Com_Printf("Skin name exceeds MAX_QPATH\n");
#else
#ifdef DEDICATED
	if (!name || !name[0])
	{
		Com_Printf("Empty name passed to RE_RegisterSkin\n");
#else
	if (!name || !name[0]) {
		ri.Printf(PRINT_ALL, "Empty name passed to RE_RegisterSkin\n");
#endif
		return 0;
	}

	if (strlen(name) >= (strchr(name, '|') ? MAX_SKINNAME_LONG : MAX_QPATH) || !RE_LongSkinNameOk(name))
	{
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "Skin name exceeds MAX_QPATH\n");
#else
		Com_Printf("Skin name exceeds MAX_QPATH\n");
#endif
#endif
		return 0;
	}

	// see if the skin is already loaded
	for (h_skin = 1; h_skin < tr.numSkins; h_skin++)
	{
		skin = tr.skins[h_skin];
#ifdef SP_GAME
		if (!Q_stricmp(skin->name, name))
		{
#else
		if (!Q_stricmp(skin->name, RE_SkinKey(name)))
		{
#endif
			if (skin->numSurfaces == 0)
			{
				return 0;		// default skin
			}
			return h_skin;
		}
		}

	// allocate a new skin
	if (tr.numSkins == MAX_SKINS) {
#ifdef SP_GAME
		ri.Printf(PRINT_WARNING, "WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
		return 0;
	}
	// allocate a new skin
	tr.numSkins++;
	skin = static_cast<skin_t*>(R_Hunk_Alloc(sizeof(skin_t), qtrue));
	tr.skins[h_skin] = skin;
	Q_strncpyz(skin->name, name, sizeof skin->name);	//always make one so it won't search for it again
#else
#ifdef DEDICATED
		Com_Printf("WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
#else
		ri.Printf(PRINT_ALL, "WARNING: RE_RegisterSkin( '%s' ) MAX_SKINS hit\n", name);
#endif
		return 0;
	}
	tr.numSkins++;
	skin = static_cast<skin_s*>(Hunk_Alloc(sizeof(skin_t), h_low));
	tr.skins[h_skin] = skin;
	Q_strncpyz(skin->name, RE_SkinKey(name), sizeof skin->name);
	skin->numSurfaces = 0;

	// make sure the render thread is stopped
	R_IssuePendingRenderCommands();
#endif

	// If not a .skin file, load as a single shader	- then return
	if (strcmp(name + strlen(name) - 5, ".skin") != 0) {
	}

	char skinhead[MAX_QPATH] = { 0 };
	char skintorso[MAX_QPATH] = { 0 };
	char skinlower[MAX_QPATH] = { 0 };
	if (RE_SplitSkins(name, reinterpret_cast<char*>(&skinhead), reinterpret_cast<char*>(&skintorso), reinterpret_cast<char*>(&skinlower)))
	{//three part
		h_skin = RE_RegisterIndividualSkin(skinhead, h_skin);

		if (h_skin && strcmp(skinhead, skintorso) != 0)
		{
			h_skin = RE_RegisterIndividualSkin(skintorso, h_skin);
		}

		if (h_skin && strcmp(skinhead, skinlower) != 0 && strcmp(skintorso, skinlower) != 0)
		{
			// Very ugly way of doing this, need to stop the game from registering the last listed "model_" skin in the menu as the lower skin can get cut off.
			// If using a model_ skin, we'll register the head (which shouldn't be cut off). Otherwise, keep the original behavior for the custom skins.
			char* skin = nullptr;
			skin = strrchr(skinhead, '/');
			if (!strncmp(skin, "/model_", 7))
			{
				h_skin = RE_RegisterIndividualSkin(skinhead, h_skin);
			}
			else
			{
				h_skin = RE_RegisterIndividualSkin(skinlower, h_skin);
			}
		}
	}
	else
	{//single skin
		h_skin = RE_RegisterIndividualSkin(name, h_skin);
	}
	return h_skin;
	}

#ifdef SP_GAME
/*
===============
R_InitSkins
===============
*/
void	R_InitSkins() {
	tr.numSkins = 1;

	// make the default skin have all default shaders
	skin_t* skin = tr.skins[0] = static_cast<skin_t*>(R_Hunk_Alloc(sizeof(skin_t), qtrue));
#else
/*
===============
RE_RegisterServerSkin

Mangled version of the above function to load .skin files on the server.
===============
*/
qhandle_t RE_RegisterServerSkin(const char* name) {
	if (ri.Cvar_VariableIntegerValue("cl_running") &&
		ri.Com_TheHunkMarkHasBeenMade() &&
		ShaderHashTableExists())
	{ //If the client is running then we can go straight into the normal registerskin func
		//If the client is running then we can go straight into the normal registerskin func
		return RE_RegisterSkin(name);
	}

	gServerSkinHack = true;
	const qhandle_t r = RE_RegisterSkin(name);
	gServerSkinHack = false;

	return r;
}

/*
===============
R_InitSkins
===============
*/
void	R_InitSkins(void) {
	tr.numSkins = 1;

	// make the default skin have all default shaders
	skin_t* skin = tr.skins[0] = static_cast<skin_s*>(ri.Hunk_Alloc(sizeof(skin_t), h_low));
#endif
	Q_strncpyz(skin->name, "<default skin>", sizeof skin->name);
	skin->numSurfaces = 1;
#ifdef SP_GAME
	skin->surfaces[0] = static_cast<skinSurface_t*>(R_Hunk_Alloc(sizeof * skin->surfaces[0], qtrue));
#else
	skin->surfaces[0] = static_cast<_skinSurface_t*>(ri.Hunk_Alloc(sizeof(skinSurface_t), h_low));
#endif
	skin->surfaces[0]->shader = tr.defaultShader;
}

/*
===============
R_GetSkinByHandle
===============
*/
skin_t* R_GetSkinByHandle(const qhandle_t h_skin) {
	if (h_skin < 1 || h_skin >= tr.numSkins) {
		return tr.skins[0];
	}
	return tr.skins[h_skin];
}

#ifndef DEDICATED
/*
===============
R_SkinList_f
===============
*/
void	R_SkinList_f() {
	ri.Printf(PRINT_ALL, "------------------\n");

	for (int i = 0; i < tr.numSkins; i++) {
		skin_t* skin = tr.skins[i];
		ri.Printf(PRINT_ALL, "%3i:%s\n", i, skin->name);
		for (int j = 0; j < skin->numSurfaces; j++) {
			ri.Printf(PRINT_ALL, "       %s = %s\n",
#ifdef SP_GAME
				skin->surfaces[j]->name, skin->surfaces[j]->shader->name);
#else
				skin->surfaces[j]->name, static_cast<shader_t*>(skin->surfaces[j]->shader)->name);
#endif
		}
	}
	ri.Printf(PRINT_ALL, "------------------\n");
}
#endif