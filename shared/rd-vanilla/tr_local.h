#pragma once

#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

#include "qcommon/q_shared.h"
#include "qcommon/qfiles.h"
#include "tr_common.h"
#include "tr_public.h"
#include "mdx_format.h"
#include "rd-vanilla/qgl.h"

#define GL_INDEX_TYPE		GL_UNSIGNED_INT
using glIndex_t = unsigned int;

extern refimport_t ri;

// 13 bits
// can't be increased without changing bit packing for drawsurfs
// see QSORT_SHADERNUM_SHIFT
#define SHADERNUM_BITS	13
#define MAX_SHADERS		(1<<SHADERNUM_BITS)

using dlight_t = struct dlight_s {
	vec3_t	origin;
#else
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

#ifdef DEDICATED
using GLuint = unsigned int;

#include "qcommon/qfiles.h"
#include "rd-common/tr_public.h"
#include "game/ghoul2_shared.h" //rwwRMG - added
#else
#include "qcommon/qfiles.h"
#include "rd-common/tr_public.h"
#include "rd-common/tr_common.h"
#include "game/ghoul2_shared.h" //rwwRMG - added
#include "rd-vanilla/qgl.h"
#endif

#define GL_INDEX_TYPE		GL_UNSIGNED_INT
using glIndex_t = unsigned int;

#ifndef DEDICATED
#define LL(x) x=LittleLong(x)
#endif

// 14 bits
// can't be increased without changing bit packing for drawsurfs
// see QSORT_SHADERNUM_SHIFT
#define SHADERNUM_BITS	14
#define MAX_SHADERS		(1<<SHADERNUM_BITS)

#define MAX_STATES_PER_SHADER 32
#define MAX_STATE_NAME 32

using eDLightTypes = enum
{
	DLIGHT_VERTICAL = 0,
	DLIGHT_PROJECTED
};

#ifndef DEDICATED
typedef enum {
	MOD_BAD,
	MOD_BRUSH,
	MOD_MESH,
	/*
	Ghoul2 Insert Start
	*/
	MOD_MDXM,
	MOD_MDXA
	/*
	Ghoul2 Insert End
	*/
} modtype_t;

typedef struct model_s {
	char		name[MAX_QPATH];
	modtype_t	type;
	int			index;				// model = tr.models[model->index]

	int			dataSize;			// just for listing purposes
	struct bmodel_s* bmodel;			// only if type == MOD_BRUSH
	md3Header_t* md3[MD3_MAX_LODS];	// only if type == MOD_MESH
	/*
	Ghoul2 Insert Start
	*/
	mdxmHeader_t* mdxm;				// only if type == MOD_GL2M which is a GHOUL II Mesh file NOT a GHOUL II animation file
	mdxaHeader_t* mdxa;				// only if type == MOD_GL2A which is a GHOUL II Animation file
	/*
	Ghoul2 Insert End
	*/
	int			 numLods;
	qboolean	bspInstance;
} model_t;
#endif

using dlight_t = struct dlight_s {
	eDLightTypes	mType;

	vec3_t			origin;
	vec3_t			mProjOrigin;		// projected light's origin
#endif
	vec3_t	color;				// range from 0.0 to 1.0, should be color normalized
	float	radius;
#ifndef SP_GAME
	float			mProjRadius;		// desired radius of light

	int				additive;			// texture detail is lost tho when the lightmap is dark
#endif

	vec3_t	transformed;		// origin in local coordinate system
#ifdef SP_GAME
};

// a trRefEntity_t has all the information passed in by
// the client game, as well as some locally derived info
using trRefEntity_t = struct trRefEntity_t {
#else
	vec3_t			mProjTransformed;	// projected light's origin in local coordinate system

	vec3_t			mDirection;
	vec3_t			mBasis2;
	vec3_t			mBasis3;

	vec3_t			mTransDirection;
	vec3_t			mTransBasis2;
	vec3_t			mTransBasis3;
};

// a trMiniRefEntity_t has all the information passed in by
// the client game, other info will come from it's parent main ref entity
using trMiniRefEntity_t = struct
{
	miniRefEntity_t	e;
};

// a trRefEntity_t has all the information passed in by
// the client game, as well as some locally derived info
using trRefEntity_t = struct trRefEntity_s {
#endif
	refEntity_t	e;

	float		axisLength;		// compensate for non-normalized axis

	qboolean	needDlights;	// true for bmodels that touch a dlight
	qboolean	lightingCalculated;
	vec3_t		lightDir;		// normalized direction towards light
	vec3_t		ambientLight;	// color normalized to 0-255
	int			ambientLightInt;	// 32 bit rgba packed
	vec3_t		directedLight;
	int			dlightBits;
};

#ifdef SP_GAME
// trRefdef_t holds everything that comes in refdef_t,
// as well as the locally generated scene information
using trRefdef_t = struct trRefdef_t {
	int			x, y, width, height;
	float		fov_x, fov_y;
	vec3_t		vieworg;
	vec3_t		viewaxis[3];		// transformation matrix

	int			time;				// time in milliseconds for shader effects and other time dependent rendering issues
	int			frametime;
	int			rdflags;			// RDF_NOWORLDMODEL, etc

	// 1 bits will prevent the associated area from rendering at all
	byte		areamask[MAX_MAP_AREA_BYTES];
	qboolean	areamaskModified;	// qtrue if areamask changed since last scene

	float		floatTime;			// tr.refdef.time / 1000.0

	// text messages for deform text shaders
//	char		text[MAX_RENDER_STRINGS][MAX_RENDER_STRING_LENGTH];

	int			num_entities;
	trRefEntity_t* entities;

	int			num_dlights;
	dlight_s* dlights;

	int			numPolys;
	struct srfPoly_s* polys;

	int			numDrawSurfs;
	struct drawSurf_s* drawSurfs;

	qboolean	doLAGoggles;

	int			fogIndex;	//what fog brush the vieworg is in
};

using orientationr_t = struct orientationr_t {
	vec3_t		origin;			// in world coordinates
	vec3_t		axis[3];		// orientation in world
	vec3_t		viewOrigin;		// viewParms->or.origin in local coordinates
	float		model_matrix[16];
#else
using orientationr_t = struct orientationr_s {
	vec3_t		origin;			// in world coordinates
	matrix3_t	axis;		// orientation in world
	vec3_t		viewOrigin;		// viewParms->or.origin in local coordinates
	float		modelMatrix[16];
#endif
};

using image_t = struct image_s {
	char		imgName[MAX_QPATH];		// game path, including extension
#ifdef SP_GAME
	int			frameUsed;			// for texture usage in frame statistics
#endif
	word		width, height;				// source image

	GLuint		texnum;					// gl texture binding

#ifndef SP_GAME
	int			frameUsed;			// for texture usage in frame statistics
#endif
	int			internalFormat;
	int			wrapClampMode;		// GL_CLAMP or GL_REPEAT

	bool		mipmap;

	bool		allowPicmip;
	short		iLastLevelUsedOn;
};

//===============================================================================

using shaderSort_t = enum {
	SS_BAD,
	SS_PORTAL,			// mirrors, portals, viewscreens
	// mirrors, portals, viewscreens
	SS_ENVIRONMENT,		// sky box
	// sky box
	SS_OPAQUE,			// opaque
	// opaque

	SS_DECAL,			// scorch marks, etc.
	// scorch marks, etc.
	SS_SEE_THROUGH,		// ladders, grates, grills that may have small blended edges
	// in addition to alpha test
	SS_BANNER,

	SS_INSIDE,			// inside body parts (i.e. heart)
	// inside body parts (i.e. heart)
	SS_MID_INSIDE,
	SS_MIDDLE,
	SS_MID_OUTSIDE,
	SS_OUTSIDE,			// outside body parts (i.e. ribs)
	// outside body parts (i.e. ribs)

	SS_FOG,

	SS_UNDERWATER,		// for items that should be drawn in front of the water plane
	// for items that should be drawn in front of the water plane

	SS_BLEND0,			// regular transparency and filters
	// regular transparency and filters
	SS_BLEND1,			// generally only used for additive type effects
	// generally only used for additive type effects
	SS_BLEND2,
	SS_BLEND3,

	SS_BLEND6,
	SS_STENCIL_SHADOW,
	SS_ALMOST_NEAREST,	// gun smoke puffs
	// gun smoke puffs

	SS_NEAREST			// blood blobs
};

#define MAX_SHADER_STAGES 8

using genFunc_t = enum {
	GF_NONE,

	GF_SIN,
	GF_SQUARE,
	GF_TRIANGLE,
	GF_SAWTOOTH,
	GF_INVERSE_SAWTOOTH,

	GF_NOISE,
#ifdef SP_GAME
	GF_RAND,
};
#else
	GF_RAND
};
#endif

using deform_t = enum {
	DEFORM_NONE,
	DEFORM_WAVE,
	DEFORM_NORMALS,
	DEFORM_BULGE,
	DEFORM_MOVE,
	DEFORM_PROJECTION_SHADOW,
	DEFORM_AUTOSPRITE,
	DEFORM_AUTOSPRITE2,
	DEFORM_TEXT0,
	DEFORM_TEXT1,
	DEFORM_TEXT2,
	DEFORM_TEXT3,
	DEFORM_TEXT4,
	DEFORM_TEXT5,
	DEFORM_TEXT6,
	DEFORM_TEXT7
};

using alphaGen_t = enum {
	AGEN_IDENTITY,
	AGEN_SKIP,
	AGEN_ENTITY,
	AGEN_ONE_MINUS_ENTITY,
	AGEN_VERTEX,
	AGEN_ONE_MINUS_VERTEX,
	AGEN_LIGHTING_SPECULAR,
	AGEN_WAVEFORM,
	AGEN_PORTAL,
	AGEN_BLEND,
	AGEN_CONST,
	AGEN_DOT,
	AGEN_ONE_MINUS_DOT
};

#ifdef SP_GAME
using colorGen_t = enum colorGen_t {
#else
enum colorGen_t {
#endif
	CGEN_BAD,
	CGEN_IDENTITY_LIGHTING,	// tr.identityLight
	// tr.identityLight
	CGEN_IDENTITY,			// always (1,1,1,1)
#ifndef DEDICATED
	CGEN_SKIP,
#endif
	// always (1,1,1,1)
	CGEN_ENTITY,			// grabbed from entity's modulate field
	// grabbed from entity's modulate field
	CGEN_ONE_MINUS_ENTITY,	// grabbed from 1 - entity.modulate
	// grabbed from 1 - entity.modulate
	CGEN_EXACT_VERTEX,		// tess.vertexColors
	// tess.vertexColors
	CGEN_VERTEX,			// tess.vertexColors * tr.identityLight
	// tess.vertexColors * tr.identityLight
	CGEN_ONE_MINUS_VERTEX,
	CGEN_WAVEFORM,			// programmatically generated
	// programmatically generated
	CGEN_LIGHTING_DIFFUSE,
	CGEN_LIGHTING_DIFFUSE_ENTITY, //diffuse lighting * entity
	//diffuse lighting * entity
	CGEN_FOG,				// standard fog
	// standard fog
	CGEN_CONST,				// fixed color
	// fixed color
	CGEN_LIGHTMAPSTYLE,
#ifdef SP_GAME
};

using texCoordGen_t = enum {
#else
#ifndef DEDICATED
	CGEN_ENTITY_NEW,
	CGEN_LIGHTING_DIFFUSE_ENTITY_NEW,
#endif
};

enum texCoordGen_t {
#endif
	TCGEN_BAD,
	TCGEN_IDENTITY,			// clear to 0,0
	// clear to 0,0
	TCGEN_LIGHTMAP,
	TCGEN_LIGHTMAP1,
	TCGEN_LIGHTMAP2,
	TCGEN_LIGHTMAP3,
	TCGEN_TEXTURE,
	TCGEN_ENVIRONMENT_MAPPED,
	TCGEN_FOG,
	TCGEN_VECTOR			// S and T from world coordinates
};

using acff_t = enum {
	ACFF_NONE,
	ACFF_MODULATE_RGB,
	ACFF_MODULATE_RGBA,
	ACFF_MODULATE_ALPHA
};

using EGLFogOverride = enum {
	GLFOGOVERRIDE_NONE = 0,
	GLFOGOVERRIDE_BLACK,
	GLFOGOVERRIDE_WHITE,

	GLFOGOVERRIDE_MAX
};

#ifdef SP_GAME
using waveForm_t = struct waveForm_t {
#else
using waveForm_t = struct waveForm_s {
#endif
	genFunc_t	func;

	float base;
	float amplitude;
	float phase;
	float frequency;
};

#define TR_MAX_TEXMODS 4

using texMod_t = enum {
	TMOD_NONE,
	TMOD_TRANSFORM,
	TMOD_TURBULENT,
	TMOD_SCROLL,
	TMOD_SCALE,
	TMOD_STRETCH,
	TMOD_ROTATE,
	TMOD_ENTITY_TRANSLATE
};

#define	MAX_SHADER_DEFORMS	3
#ifdef SP_GAME
using deformStage_t = struct {
#else
using deformStage_t = struct deformStage_s {
#endif
	deform_t	deformation;			// vertex coordinate modification type

	vec3_t		moveVector;
	waveForm_t	deformationWave;
	float		deformationSpread;

	float		bulgeWidth;
	float		bulgeHeight;
	float		bulgeSpeed;
};

#ifdef SP_GAME
using texModInfo_t = struct texModInfo_t {
#else
using texModInfo_t = struct texModInfo_s {
#endif
	texMod_t		type;

	// used for TMOD_TURBULENT and TMOD_STRETCH
	waveForm_t		wave;

	// used for TMOD_TRANSFORM
	float			matrix[2][2];		// s' = s * m[0][0] + t * m[1][0] + trans[0]
	float			translate[2];		// t' = s * m[0][1] + t * m[0][1] + trans[1]

	// used for TMOD_SCALE
//	float			scale[2];			// s *= scale[0]
										// t *= scale[1]

	// used for TMOD_SCROLL
//	float			scroll[2];			// s' = s + scroll[0] * time
										// t' = t + scroll[1] * time

	// used for TMOD_ROTATE
	// + = clockwise
	// - = counterclockwise
	//float			rotateSpeed;
};

#define SURFSPRITE_NONE			0
#define SURFSPRITE_VERTICAL		1
#define SURFSPRITE_ORIENTED		2
#define SURFSPRITE_EFFECT		3
#define SURFSPRITE_WEATHERFX	4
#define SURFSPRITE_FLATTENED	5

#define SURFSPRITE_FACING_NORMAL	0
#define SURFSPRITE_FACING_UP		1
#define SURFSPRITE_FACING_DOWN		2
#define SURFSPRITE_FACING_ANY		3

using surfaceSprite_t = struct surfaceSprite_s
{
	int				surfaceSpriteType;
	float			width, height, density, wind, windIdle, fadeDist, fadeMax, fadeScale;
	float			fxAlphaStart, fxAlphaEnd, fxDuration, vertSkew;
	vec2_t			variance, fxGrow;
	int				facing;		// Hangdown on vertical sprites, faceup on others.
};

#ifdef SP_GAME
using textureBundle_t = struct textureBundle_t {
#else
using textureBundle_t = struct textureBundle_s {
#endif
	image_t* image;

	texCoordGen_t	tcGen;
	vec3_t* tcGenVectors;

	texModInfo_t* texMods;
	short			numTexMods;
	short			numImageAnimations;
	float			imageAnimationSpeed;

	bool			isLightmap;
	bool			oneShotAnimMap;
	bool			vertexLightmap;
	bool			isVideoMap;

	int				videoMapHandle;
};

#define NUM_TEXTURE_BUNDLES 2

#ifdef SP_GAME
using shaderStage_t = struct shaderStage_t {
#else
using shaderStage_t = struct shaderStage_s {
#endif
	bool			active;
	bool			isDetail;
	byte			index;						// index of stage
	byte			lightmapStyle;

	textureBundle_t	bundle[NUM_TEXTURE_BUNDLES];

	waveForm_t		rgbWave;
	colorGen_t		rgbGen;

	waveForm_t		alphaWave;
	alphaGen_t		alphaGen;

	byte			constantColor[4];			// for CGEN_CONST and AGEN_CONST

	uint32_t		stateBits;					// GLS_xxxx mask

	acff_t			adjustColorsForFog;

	EGLFogOverride	mGLFogColorOverride;

	surfaceSprite_t* ss;

	// Whether this object emits a glow or not.
	bool			glow;
};

struct shaderCommands_s;

#define LIGHTMAP_2D			-4		// shader is for 2D rendering
#define LIGHTMAP_BY_VERTEX	-3		// pre-lit triangle models
#define LIGHTMAP_WHITEIMAGE	-2
#define	LIGHTMAP_NONE		-1

using cullType_t = enum {
	CT_FRONT_SIDED,
	CT_BACK_SIDED,
	CT_TWO_SIDED
};

using fogPass_t = enum {
	FP_NONE,		// surface is translucent and will just be adjusted properly
	// surface is translucent and will just be adjusted properly
	FP_EQUAL,		// surface is opaque but possibly alpha tested
#ifdef SP_GAME
	FP_LE			// surface is trnaslucent, but still needs a fog pass (fog surface)
};

using skyParms_t = struct {
	float		cloudHeight;
	image_t* outerbox[6];
};

using fogParms_t = struct {
#else
	// surface is opaque but possibly alpha tested
	FP_LE,			// surface is trnaslucent, but still needs a fog pass (fog surface)
	// surface is trnaslucent, but still needs a fog pass (fog surface)
	FP_GLFOG
};

using skyParms_t = struct skyParms_s {
	float		cloudHeight;
	image_t* outerbox[6];
};

using fogParms_t = struct fogParms_s {
#endif
	vec3_t	color;
	float	depthForOpaque;
};

using shader_t = struct shader_s {
	char		name[MAX_QPATH];		// game path, including extension
	int			lightmapIndex[MAXLIGHTMAPS];	// for a shader to match, both name and lightmapIndex must match
	byte		styles[MAXLIGHTMAPS];

	int			index;					// this shader == tr.shaders[index]
	int			sortedIndex;			// this shader == tr.sortedShaders[sortedIndex]

	float		sort;					// lower numbered shaders draw before higher numbered

	int			surfaceFlags;			// if explicitlyDefined, this will have SURF_* flags
	int			contentFlags;

	bool		defaultShader;			// we want to return index 0 if the shader failed to
	// load for some reason, but R_FindShader should
	// still keep a name allocated for it, so if
	// something calls RE_RegisterShader again with
	// the same name, we don't try looking for it again
	bool		explicitlyDefined;		// found in a .shader file
	bool		entityMergable;			// merge across entites optimizable (smoke, blood)

	skyParms_t* sky;
	fogParms_t* fogParms;

	float		portalRange;			// distance to fog out at

	int			multitextureEnv;		// 0, GL_MODULATE, GL_ADD (FIXME: put in stage)

	cullType_t	cullType;				// CT_FRONT_SIDED, CT_BACK_SIDED, or CT_TWO_SIDED
	bool		polygonOffset;			// set for decals and other items that must be offset
	bool		noMipMaps;				// for console fonts, 2D elements, etc.
	bool		noPicMip;				// for images that must always be full resolution
	bool		noTC;					// for images that don't want to be texture compressed (namely skies)

	fogPass_t	fogPass;				// draw a blended pass, possibly with depth test equals

	deformStage_t* deforms[MAX_SHADER_DEFORMS];
	short		numDeforms;

	short		numUnfoggedPasses;
	shaderStage_t* stages;

#ifndef SP_GAME
	float clampTime;                                  // time this shader is clamped to
#endif

	float			timeOffset;                                 // current time offset for this shader

	// True if this shader has a stage with glow in it (just an optimization).
	bool hasGlow;

#ifndef DEDICATED
	// grass cutting: a yavin plant model shader (rd-common tr_grasscut_plant.h)
	bool grassCutPlant;
#endif

	shader_s* remappedShader;                  // current shader this one is remapped too
	shader_s* next;
};

#ifdef SP_GAME
/*
Ghoul2 Insert Start
*/
// bogus little registration system for hit and location based damage files in hunk memory
/*
typedef struct
{
	byte	*loc;
	int		width;
	int		height;
	char	name[MAX_QPATH];
} hitMatReg_t;

#define MAX_HITMAT_ENTRIES 1000

extern hitMatReg_t		hitMatReg[MAX_HITMAT_ENTRIES];
*/
/*
Ghoul2 Insert End
*/

//=================================================================================

// skins allow models to be retextured without modifying the model file
using skinSurface_t = struct {
	char		name[MAX_QPATH];
	shader_t* shader;
};

using skin_t = struct skin_s {
#else
/*
Ghoul2 Insert Start
*/
// bogus little registration system for hit and location based damage files in hunk memory
using hitMatReg_t = struct hitMatReg_s {
	byte* loc;
	int		width;
	int		height;
#endif
	char		name[MAX_QPATH];		// game path, including extension
#ifdef SP_GAME
	int			numSurfaces;
	skinSurface_t* surfaces[128];
};

using fog_t = struct {
#else
};

#define MAX_HITMAT_ENTRIES 1000

extern hitMatReg_t		hitMatReg[MAX_HITMAT_ENTRIES];

/*
Ghoul2 Insert End
*/

// trRefdef_t holds everything that comes in refdef_t,
// as well as the locally generated scene information
using trRefdef_t = struct trRefdef_s {
	int			x, y, width, height;
	float		fov_x, fov_y;
	vec3_t		vieworg;
	matrix3_t	viewaxis;		// transformation matrix

	int			time;				// time in milliseconds for shader effects and other time dependent rendering issues
	int			frametime;
	int			rdflags;			// RDF_NOWORLDMODEL, etc

	// 1 bits will prevent the associated area from rendering at all
	byte		areamask[MAX_MAP_AREA_BYTES];
	qboolean	areamaskModified;	// qtrue if areamask changed since last scene

	float		floatTime;			// tr.refdef.time / 1000.0

	// text messages for deform text shaders
	char		text[MAX_RENDER_STRINGS][MAX_RENDER_STRING_LENGTH];

	int			num_entities;
	trRefEntity_t* entities;
	trMiniRefEntity_t* miniEntities;

	int			num_dlights;
	dlight_s* dlights;

	int			numPolys;
	struct srfPoly_s* polys;

	int			numDrawSurfs;
	struct drawSurf_s* drawSurfs;

	int			fogIndex;	//what fog brush the vieworg is in
};

//=================================================================================

// skins allow models to be retextured without modifying the model file
using skinSurface_t = struct skinSurface_s {
	char		name[MAX_QPATH];
	shader_t* shader;
};

using fog_t = struct fog_s {
#endif
	int			originalBrushNumber;
	vec3_t		bounds[2];

	unsigned	colorInt;				// in packed byte format
	float		tcScale;				// texture coordinate vector scales
	fogParms_t	parms;

	// for clipping distance in fog when outside
	qboolean	hasSurface;
	float		surface[4];
};

#ifdef SP_GAME
using viewParms_t = struct viewParms_t {
#else
using viewParms_t = struct viewParms_s {
#endif
	orientationr_t	ori;				// Can't use "or" as it is a reserved word with gcc DREWS 2/2/2002
	orientationr_t	world;
	vec3_t		pvsOrigin;			// may be different than or.origin for portals
#ifdef SP_GAME
	qboolean	is_portal;			// true if this view is through a portal
#else
	qboolean	isPortal;			// true if this view is through a portal
#endif
	qboolean	isMirror;			// the portal is a mirror, invert the face culling
#ifndef DEDICATED
	qboolean	hadPortal;			// a mirror / portal view was drawn for this view: its picture has to stay (r_voidFog)
#endif
	int			frameSceneNum;		// copied from tr.frameSceneNum
	int			frameCount;			// copied from tr.frameCount
	cplane_t	portalPlane;		// clip anything behind this if mirroring
	int			viewportX, viewportY, viewportWidth, viewportHeight;
	float		fovX, fovY;
	float		projectionMatrix[16];
#ifdef SP_GAME
	cplane_t	frustum[5];
#else
	cplane_t	frustum[4];
#endif
	vec3_t		visBounds[2];
	float		zFar;
};

/*
==============================================================================

SURFACES

==============================================================================
*/

// any changes in surfaceType must be mirrored in rb_surfaceTable[]
#ifndef DEDICATED
typedef enum {
#else
using surfaceType_t = enum
{
#endif
	SF_BAD,
	SF_SKIP,				// ignore
	// ignore
	SF_FACE,
	SF_GRID,
	SF_TRIANGLES,
	SF_POLY,
	SF_MD3,
	/*
	Ghoul2 Insert Start
	*/
	SF_MDX,
	/*
	Ghoul2 Insert End
	*/

	SF_FLARE,
	SF_ENTITY,				// beams, rails, lightning, etc that can be determined by entity
	// beams, rails, lightning, etc that can be determined by entity
	SF_DISPLAY_LIST,
	SF_STATIC,				// large maps: kept on the graphics card (tr_bigworld.cpp)

	SF_NUM_SURFACE_TYPES,
#ifndef DEDICATED
	SF_MAX = 0xffffffff			// ensures that sizeof( surfaceType_t ) == sizeof( int )
} surfaceType_t;
#else
	SF_MAX = 0xffffffff // ensures that sizeof( surfaceType_t ) == sizeof( int )
};
#endif

using drawSurf_t = struct drawSurf_s {
	unsigned			sort;			// bit combination for fast compares
	surfaceType_t* surface;		// any of surface*_t
};

#ifndef DEDICATED
#define	MAX_FACE_POINTS		64

#define	MAX_PATCH_SIZE		32			// max dimensions of a patch mesh in map file
#define	MAX_GRID_SIZE		65			// max dimensions of a grid mesh in memory
#else
constexpr auto MAX_FACE_POINTS = 64;
constexpr auto MAX_PATCH_SIZE = 32; // max dimensions of a patch mesh in map file;
constexpr auto MAX_GRID_SIZE = 65; // max dimensions of a grid mesh in memory;
#endif

// when cgame directly specifies a polygon, it becomes a srfPoly_t
// as soon as it is called
using srfPoly_t = struct srfPoly_s {
	surfaceType_t	surfaceType;
	qhandle_t		hShader;
	int				fogIndex;
	int				numVerts;
	polyVert_t* verts;
};

using srfDisplayList_t = struct srfDisplayList_s {
	surfaceType_t	surfaceType;
	int				listNum;
};

using srfFlare_t = struct srfFlare_s {
	surfaceType_t	surfaceType;
	vec3_t			origin;
	vec3_t			normal;
	vec3_t			color;

#ifndef DEDICATED
	// visibility asked from the GPU (RB_TestZFlare, tr_surface.cpp)
	int				queryFrame;		// frame + 1 of the last test, 0 = none
	int				querySlot;		// query + 1, 0 = none
	int				queryVisible;	// the last answer
};

void R_ShutdownFlareQueries();
void RB_DrawFlareTests();
extern int flare_testCount;	// flares waiting for RB_DrawFlareTests
#else
};
#endif

#ifndef SP_GAME
#define	VERTEXSIZE			(6+(MAXLIGHTMAPS*3))
#define VERTEX_LM			5
#define	VERTEX_COLOR		(5+(MAXLIGHTMAPS*2))

#define	VERTEX_FINAL_COLOR	(5+(MAXLIGHTMAPS*3))
#endif

using srfGridMesh_t = struct srfGridMesh_s {
	surfaceType_t	surfaceType;

	// dynamic lighting information
	int				dlightBits;

	// culling information
	vec3_t			meshBounds[2];
	vec3_t			localOrigin;
	float			meshRadius;

	// lod information, which may be different
	// than the culling information to allow for
	// groups of curves that LOD as a unit
	vec3_t			lodOrigin;
	float			lodRadius;
#ifndef SP_GAME
	int				lodFixed;
	int				lodStitched;
#endif

	// vertexes
	int				width, height;
	float* widthLodError;
	float* heightLodError;
	drawVert_t		verts[1];		// variable sized
};

#ifdef SP_GAME
#define	VERTEXSIZE			(6+(MAXLIGHTMAPS*3))
#define VERTEX_LM			5
#define	VERTEX_COLOR		(5+(MAXLIGHTMAPS*2))

#define	VERTEX_FINAL_COLOR	(5+(MAXLIGHTMAPS*3))

using srfSurfaceFace_t = struct {
#else
using srfSurfaceFace_t = struct srfSurfaceFace_s {
#endif
	surfaceType_t	surfaceType;
	cplane_t	plane;

	// dynamic lighting information
	int			dlightBits;

	// triangle definitions (no normals at points)
	int			numPoints;
	int			numIndices;
	int			ofsIndices;
	float		points[1][VERTEXSIZE];	// variable sized
	// there is a variable length list of indices here also
};

// misc_models in maps are turned into direct geometry by q3map
#ifdef SP_GAME
using srfTriangles_t = struct {
#else
using srfTriangles_t = struct srfTriangles_s {
#endif
	surfaceType_t	surfaceType;

	// dynamic lighting information
	int				dlightBits;

	// culling information (FIXME: use this!)
	vec3_t			bounds[2];

	// triangle definitions
	int				numIndexes;
	int* indexes;

	int				numVerts;
	drawVert_t* verts;
};

// a triangle soup of a large map (tr_bigworld.cpp)
using srfStatic_t = struct srfStatic_s {
	surfaceType_t	surfaceType;
	int				dlightBits;
	vec3_t			bounds[2];
	int				chunk, firstVert, numVerts, firstIndex, numIndexes;	// where it lies
	float			range;			// seen this far, 0 = always
	float			box[2][4];		// finer and simpler shape taking turns: x, y, half width, distance
	int				cls, hide;		// kind; the building whose inside hides it
};

extern	void (*rb_surfaceTable[SF_NUM_SURFACE_TYPES])(void*);

#ifdef DEDICATED
/*
==============================================================================

TERRAIN DATA

==============================================================================
*/

void RE_InitRendererTerrain(const char* info);
#endif

/*
==============================================================================

BRUSH MODELS

==============================================================================
*/

//
// in memory representation
//

#define	SIDE_FRONT	0
#define	SIDE_BACK	1
#define	SIDE_ON		2

using msurface_t = struct msurface_s {
	int					viewCount;		// if == tr.viewCount, already added
	shader_s* shader;
	int					fogIndex;

	surfaceType_t* data;			// any of srf*_t
};

#define	CONTENTS_NODE		-1

using mnode_t = struct mnode_s {
	// common with leaf and node
	int			contents;		// -1 for nodes, to differentiate from leafs
	int			visframe;		// node needs to be traversed if current
	vec3_t		mins, maxs;		// for bounding box culling
	mnode_s* parent;

	// node specific
	cplane_t* plane;
	mnode_s* children[2];

	// leaf specific
	int			cluster;
	int			area;

	msurface_t** firstmarksurface;
	int			nummarksurfaces;
};

#ifdef SP_GAME
using bmodel_t = struct bmodel_t {
#else
using bmodel_t = struct bmodel_s {
#endif
	vec3_t		bounds[2];		// for culling
	msurface_t* firstSurface;
	int			numSurfaces;
};

using mgrid_t = struct {
	byte		ambientLight[MAXLIGHTMAPS][3];
	byte		directLight[MAXLIGHTMAPS][3];
	byte		styles[MAXLIGHTMAPS];
	byte		latLong[2];
	//	byte		pad[2];								// to align to a cache line
};

#ifdef SP_GAME
using world_t = struct world_t {
#else
using world_t = struct world_s {
#endif
	char		name[MAX_QPATH];		// ie: maps/tim_dm2.bsp
	char		baseName[MAX_QPATH];	// ie: tim_dm2

#ifndef SP_GAME
	int			dataSize;
#endif

	int			numShaders;
	dshader_t* shaders;

	bmodel_t* bmodels;

#ifdef SP_GAME
	int			numPlanes;
#else
	int			numplanes;
#endif
	cplane_t* planes;

	int			numnodes;		// includes leafs
	int			numDecisionNodes;
	mnode_t* nodes;

	int			numsurfaces;
	msurface_t* surfaces;

	int			nummarksurfaces;
	msurface_t** marksurfaces;

	int			numfogs;
	fog_t* fogs;
	int			globalFog;

#ifdef SP_GAME
	int			startLightMapIndex;
#endif

	vec3_t		lightGridOrigin;
	vec3_t		lightGridSize;
	vec3_t		lightGridInverseSize;
	int			lightGridBounds[3];

#ifdef SP_GAME
	mgrid_t* lightGridData;
	unsigned short* lightGridArray;
#else
	int			lightGridOffsets[8];

	vec3_t		lightGridStep;

	mgrid_t* lightGridData;
	word* lightGridArray;
#endif
	int			numGridArrayElements;

	int			numClusters;
	int			clusterBytes;

	const byte* vis;			// may be passed in by CM_LoadMap to save space

	byte* novis;			// clusterBytes of 0xff

#ifdef SP_GAME
};

//======================================================================

using modtype_t = enum {
#elif defined(DEDICATED)
	char* entityString;
	char* entityParsePoint;
};

//======================================================================

typedef enum {
#endif
#if defined(SP_GAME) || defined(DEDICATED)
	MOD_BAD,
	MOD_BRUSH,
	MOD_MESH,
	/*
	Ghoul2 Insert Start
	*/
	MOD_MDXM,
#endif
#ifdef SP_GAME
	MOD_MDXA
	/*
	Ghoul2 Insert End
	*/
};

using model_t = struct model_s {
#elif defined(DEDICATED)
	MOD_MDXA
	/*
	Ghoul2 Insert End
	*/
} modtype_t;

typedef struct model_s {
#endif
#if defined(SP_GAME) || defined(DEDICATED)
	char		name[MAX_QPATH];
	modtype_t	type;
	int			index;				// model = tr.models[model->mod_index]

	int			dataSize;			// just for listing purposes
	bmodel_t* bmodel;			// only if type == MOD_BRUSH
	md3Header_t* md3[MD3_MAX_LODS];	// only if type == MOD_MESH
	/*
	Ghoul2 Insert Start
	*/
	mdxmHeader_t* mdxm;				// only if type == MOD_GL2M which is a GHOUL II Mesh file NOT a GHOUL II animation file
	mdxaHeader_t* mdxa;				// only if type == MOD_GL2A which is a GHOUL II Animation file
	/*
	Ghoul2 Insert End
	*/
	unsigned char	numLods;
	bool			bspInstance;			// model is a bsp instance
#endif

#ifdef SP_GAME
};

#define	MAX_MOD_KNOWN	8192	// large maps, was 1024

void		R_ModelInit();
model_t* R_GetModelByHandle(qhandle_t index);
#elif !defined(DEDICATED)
	char* entityString;
	char* entityParsePoint;
};
#else
} model_t;
#endif

#ifndef SP_GAME
//======================================================================

#define	MAX_MOD_KNOWN	1024

void		R_ModelInit(void);
#endif
#ifdef DEDICATED
void R_InitDecals();
#endif

#ifndef SP_GAME
model_t* R_GetModelByHandle(const qhandle_t index);
#endif

int R_LerpTag(orientation_t* tag, const qhandle_t handle, const int startFrame, const int endFrame, const float frac, const char* tagName);

void		R_ModelBounds(qhandle_t handle, vec3_t mins, vec3_t maxs);
#ifdef SP_GAME
void		R_Modellist_f();
#else
void R_model_list_f(void);
#endif

//====================================================
constexpr auto MAX_LIGHTMAPS = 2048;	// large maps, was 256
constexpr auto MAX_SKINS = 1024;

constexpr auto MAX_DRAWSURFS = 0x40000;	// large maps, was 0x10000
#define	DRAWSURF_MASK			(MAX_DRAWSURFS-1)

/*

the drawsurf sort data is packed into a single 32 bit value so it can be
compared quickly during the qsorting process

the bits are allocated as follows:

22 - 31	: sorted shader index
12 - 21	: entity index
3 - 7	: fog index
2		: used to be clipped flag
0 - 1	: dlightmap index
#define	QSORT_SHADERNUM_SHIFT	22
#define	QSORT_ENTITYNUM_SHIFT	12
#define	QSORT_FOGNUM_SHIFT		3

	TTimo - 1.32
31	:  used for alpha fading models (drawn last)
18-30 : sorted shader index
7-17  : entity index
2-6   : fog index
0-1   : dlightmap index
*/

#define	QSORT_FOGNUM_SHIFT		2
#define	QSORT_REFENTITYNUM_SHIFT	7
#define	QSORT_SHADERNUM_SHIFT	(QSORT_REFENTITYNUM_SHIFT+REFENTITYNUM_BITS)
#ifdef SP_GAME
// Note: 32nd bit is reserved for RF_ALPHA_FADE voodoo magic
// see R_AddEntitySurfaces tr.shiftedEntityNum
#if (QSORT_SHADERNUM_SHIFT+SHADERNUM_BITS) > 31
#error "Need to update sorting, too many bits."
#endif
#else
#if (QSORT_SHADERNUM_SHIFT+SHADERNUM_BITS) > 32
#error "Need to update sorting, too many bits."
#endif
#endif

extern	int			gl_filter_min, gl_filter_max;

/*
** performanceCounters_t
*/
#ifdef SP_GAME
using frontEndCounters_t = struct {
#else
using frontEndCounters_t = struct frontEndCounters_s {
#endif
	int		c_sphere_cull_patch_in, c_sphere_cull_patch_clip, c_sphere_cull_patch_out;
	int		c_box_cull_patch_in, c_box_cull_patch_clip, c_box_cull_patch_out;
	int		c_sphere_cull_md3_in, c_sphere_cull_md3_clip, c_sphere_cull_md3_out;
	int		c_box_cull_md3_in, c_box_cull_md3_clip, c_box_cull_md3_out;

	int		c_leafs;
	int		c_dlightSurfaces;
	int		c_dlightSurfacesCulled;
};

#define	FOG_TABLE_SIZE		256
#define FUNCTABLE_SIZE		1024
#define FUNCTABLE_SIZE2		10
#define FUNCTABLE_MASK		(FUNCTABLE_SIZE-1)

// the renderer front end should never modify glstate_t
#ifdef SP_GAME
using glstate_t = struct glstate_t {
#else
using glstate_t = struct glstate_s {
#endif
	int			currenttextures[2];
	int			currenttmu;
	qboolean	finishCalled;
	int			texEnv[2];
	int			faceCulling;
	uint32_t	glStateBits;
};

#ifdef SP_GAME
using backEndCounters_t = struct {
#else
using backEndCounters_t = struct backEndCounters_s {
#endif
	int		c_surfaces, c_shaders, c_vertexes, c_indexes, c_totalIndexes;
	float	c_overDraw;

	int		c_dlightVertexes;
	int		c_dlightIndexes;

	int		c_flareAdds;
	int		c_flareTests;
	int		c_flareRenders;

	int		msec;			// total msec for backend run
};

#ifndef DEDICATED
// r_smp: front end state the back end reads, as it was when the frame was handed over
// (R_SmpCaptureFrameState). The front end changes the live values while the frame is drawn.
using smpFrameState_t = struct smpFrameState_s {
	trRefdef_t	refdef;				// tr.refdef: the frame's last scene
	int			frameCount;			// tr.frameCount
	int			sceneCount;			// tr.sceneCount
	int			skyboxportal;
	int			drawskyboxportal;
	int			bigTime;			// time of day on a large map
	color4ub_t	styleColors[MAX_LIGHT_STYLES];
#endif
#if !defined(SP_GAME) && !defined(DEDICATED)
	float		timescale;			// the timescale cvar (the back end used to read it itself)
	int			dynamicGlow;		// r_DynamicGlow: the first pass deletes ghoul2 surfaces the glow pass would draw, both must agree
#endif
#ifndef DEDICATED
};

// the back end's view of those values: the frame's copy when it runs on the render thread,
// else the live ones (r_smp 0, or a list drawn on the main thread after a sync)
#define RB_SMP(field, live)	( backEnd.smp ? backEnd.smp->field : ( live ) )
#endif

// all state modified by the back end is seperated
// from the front end state
#ifdef SP_GAME
using backEndState_t = struct backEndState_t {
#else
using backEndState_t = struct backEndState_s {
#endif
#ifndef DEDICATED
	const smpFrameState_t* smp;		// r_smp: this frame's copy of the front end's state, else nullptr
#endif
	trRefdef_t	refdef;
	viewParms_t	viewParms;
	orientationr_t	ori;		// Can't use or as it is a c++ reserved word DREWS 2/2/2002
	backEndCounters_t	pc;
	qboolean	isHyperspace;
	trRefEntity_t* currentEntity;
	qboolean	skyRenderedThisView;	// flag for drawing sun

	qboolean	projection2D;	// if qtrue, drawstretchpic doesn't need to change modes
	byte		color2D[4];
#ifndef DEDICATED
	float		hudFade2D;	// dynamic HUD fade of the current 2D colour (see RB_HudFadeStage)
#endif
	qboolean	vertexes2D;		// shader needs to be finished
	trRefEntity_t	entity2D;	// currentEntity will point at this when doing 2D rendering
};

/*
** trGlobals_t
**
** Most renderer globals are defined here.
** backend functions should never modify any of these fields,
** but may read fields that aren't dynamically modified
** by the frontend.
*/
// one per cinematic handle: must match MAX_VIDEO_HANDLES (cl_cin.cpp, 32) as rend2 and MP vanilla do. With 16, handles
// 16 and 17 uploaded their video frames into fogImage and dlightImage (the next members), and every dlight became a streak.
#define NUM_SCRATCH_IMAGES 32

#ifdef SP_GAME
using trGlobals_t = struct trGlobals_t {
#else
using trGlobals_t = struct trGlobals_s {
#endif
	qboolean				registered;		// cleared at shutdown, set at beginRegistration

#if !defined(SP_GAME) && !defined(DEDICATED)
	window_t				window;
#endif

	int						visCount;		// incremented every time a new vis cluster is entered
	int						frameCount;		// incremented every frame
	int						sceneCount;		// incremented every scene
	int						viewCount;		// incremented every view (twice a scene if portaled)
	// and every R_MarkFragments call

	int						frameSceneNum;	// zeroed at RE_BeginFrame

	qboolean				worldMapLoaded;
	world_t* world;
	char					worldDir[MAX_QPATH];		// ie: maps/tim_dm2 (copy of world_t::name sans extension but still includes the path)

	const byte* externalVisData;	// from RE_SetWorldVisData, shared with CM_Load

	image_t* defaultImage;
	image_t* scratchImage[NUM_SCRATCH_IMAGES];
	image_t* fogImage;
	image_t* dlightImage;	// inverse-quare highlight for projective adding
#ifndef SP_GAME
	image_t* flareImage;
#endif
	image_t* whiteImage;			// full of 0xff
	image_t* identityLightImage;	// full of tr.identityLightByte

	image_t* screenImage; //reserve us a gl texnum to use with RF_DISTORTION

	// Handle to the Glow Effect Vertex Shader. - AReis
	GLuint					glowVShader;

	// Handle to the Glow Effect Pixel Shader. - AReis
	GLuint					glowPShader;

	// Image the glowing objects are rendered to. - AReis
	GLuint					screenGlow;

	// A rectangular texture representing the normally rendered scene.
	GLuint					sceneImage;
	qboolean				sceneImageGamma;	// it has the format of the gamma pass (RB_GammaCorrectRender)

	// Image used to downsample and blur scene to.	- AReis
	GLuint					blurImage;

#ifndef DEDICATED
	// SJE: gamma correction using vertex/pixel programs (r_gammaShaders, ported from MP)
	GLuint					gammaCorrectLUTImage;
	GLuint					gammaCorrectVtxShader;
	GLuint					gammaCorrectPxShader;

	// SJE: bloom bright-pass pixel program (r_dynamicGlowBloom)
	GLuint					bloomPShader;
#endif

	shader_t* defaultShader;
	shader_t* shadowShader;
	shader_t* distortionShader;
	shader_t* projectionShadowShader;

	shader_t* sunShader;
#ifndef DEDICATED
	shader_t* saberSliceInsideShader[4]; // saber slice: glowing inside of a cut model, hot -> cool
	shader_t* saberSliceMetalShader[4]; // saber slice: hot metal inside (super battle droid), hot -> cool
	shader_t* saberSliceSeamShader; // SJE saber slice: glowing band along the cut edge (r_saberSliceSeam), vertex coloured
#endif

	int						numLightmaps;
	image_t* lightmaps[MAX_LIGHTMAPS];

	trRefEntity_t* currentEntity;
	trRefEntity_t			worldEntity;		// point currentEntity at this when rendering world
	int						currentEntityNum;
#ifdef SP_GAME
	unsigned				shiftedEntityNum;	// currentEntityNum << QSORT_REFENTITYNUM_SHIFT (possible with high bit set for RF_ALPHA_FADE)
#else
	int						shiftedEntityNum;	// currentEntityNum << QSORT_REFENTITYNUM_SHIFT
#endif
	model_t* currentModel;

	viewParms_t				viewParms;

	float					identityLight;		// 1.0 / ( 1 << overbrightBits )
	int						identityLightByte;	// identityLight * 255
	int						overbrightBits;		// r_overbrightBits->integer, but set to 0 if no hw gamma
#ifndef DEDICATED
	float						overbright;		// r_overBrightBits->value, scalable (0.5 = half a step); overbrightBits is 1 when it is above 0
#endif

	orientationr_t			ori;					// for current entity

	trRefdef_t				refdef;

	int						viewCluster;

	vec3_t					sunLight;			// from the sky shader for this level
	vec3_t					sunDirection;
	int						sunSurfaceLight;	// from the sky shader for this level
	vec3_t					sunAmbient;			// from the sky shader	(only used for John's terrain system)

	frontEndCounters_t		pc;
	int						frontEndMsec;		// not in pc due to clearing issue

	//
	// put large tables at the end, so most elements will be
	// within the +/32K indexed range on risc processors
	//
	model_t* models[MAX_MOD_KNOWN];
	int						numModels;

	world_t					bspModels[MAX_SUB_BSP];
	int						numBSPModels;

	// shader indexes from other modules will be looked up in tr.shaders[]
	// shader indexes from drawsurfs will be looked up in sortedShaders[]
	// lower indexed sortedShaders must be rendered first (opaque surfaces before translucent)
	int						numShaders;
	shader_t* shaders[MAX_SHADERS];
	shader_t* sortedShaders[MAX_SHADERS];
#ifdef SP_GAME
	int						iNumDeniedShaders;	// used for error-messages only
#endif

	int						numSkins;
	skin_t* skins[MAX_SKINS];

	float					sinTable[FUNCTABLE_SIZE];

	float					squareTable[FUNCTABLE_SIZE];
	float					triangleTable[FUNCTABLE_SIZE];
	float					sawToothTable[FUNCTABLE_SIZE];
	float					inverseSawToothTable[FUNCTABLE_SIZE];
	float					fogTable[FOG_TABLE_SIZE];

	float					rangedFog;

	float					distanceCull;
#ifndef DEDICATED
	float					distanceCullMap;	// what the map asked for (worldspawn "distanceCull" or the default); r_distanceCull overrides it
#ifndef SP_GAME
};

struct glconfigExt_t
{
	glconfig_t* glConfig;

	qboolean doGammaCorrectionWithShaders;
	qboolean doBloomWithShaders;		// SJE: r_dynamicGlowBloom
	qboolean doAlphaToCoverage;			// SJE: r_ext_alpha_to_coverage (multisampled framebuffer)
	qboolean doStencilShadowsInOneDrawcall;
	const char* originalExtensionString;
#endif
#endif
};

int		 R_Images_StartIteration();
image_t* R_Images_GetNextIteration();
void	 R_Images_Clear();
void	 R_Images_DeleteLightMaps(void);
void	 R_Images_DeleteImage(image_t* pImage);

extern backEndState_t	backEnd;
extern trGlobals_t	tr;
extern glconfig_t	glConfig;		// outside of TR since it shouldn't be cleared during ref re-init

#ifdef SP_GAME
// SJE: renderer-only GL capabilities (kept out of glconfig_t, which the engine shares)
struct glconfigExt_t
{
	qboolean doGammaCorrectionWithShaders;	// r_gammaShaders (or no hardware gamma)
	qboolean doBloomWithShaders;			// r_dynamicGlowBloom
	qboolean doAlphaToCoverage;				// r_ext_alpha_to_coverage (multisampled framebuffer)
};
#endif
#ifndef DEDICATED
extern glconfigExt_t glConfigExt;
#endif
extern glstate_t	glState;		// outside of TR since it shouldn't be cleared during ref re-init
#ifndef DEDICATED
extern window_t		window;
#endif

//
// cvars
//
extern cvar_t* r_ignore;				// used for debugging anything
extern cvar_t* r_verbose;				// used for verbose debug spew

extern cvar_t* r_znear;				// near Z clip plane

extern cvar_t* r_stencilbits;			// number of desired stencil bits
extern cvar_t* r_depthbits;			// number of desired depth bits
extern cvar_t* r_colorbits;			// number of desired color bits, only relevant for fullscreen
extern cvar_t* r_stereo;				// desired pixelformat stereo flag
extern cvar_t* r_texturebits;			// number of desired texture bits
// 0 = use framebuffer depth
// 16 = use 16-bit textures
// 32 = use 32-bit textures
// all else = error
extern cvar_t* r_texturebitslm;		// number of desired lightmap texture bits

extern cvar_t* r_measureOverdraw;		// enables stencil buffer overdraw measurement

extern cvar_t* r_lodbias;				// push/pull LOD transitions
extern cvar_t* r_lodscale;
#ifndef SP_GAME
extern cvar_t* r_autolodscalevalue;
#endif

extern cvar_t* r_primitives;			// "0" = based on compiled vertex array existance
#ifndef SP_GAME
// "1" = glDrawElemet tristrips
// "2" = glDrawElements triangles
// "-1" = no drawing

extern cvar_t* r_inGameVideo;				// controls whether in game video should be draw
#endif
// "1" = glDrawElemet tristrips
// "2" = glDrawElements triangles
// "-1" = no drawing

extern cvar_t* r_fastsky;				// controls whether sky should be cleared or drawn
#if !defined(SP_GAME) && !defined(DEDICATED)
extern cvar_t* r_distanceCull;
extern cvar_t* r_voidFog;
#endif
extern cvar_t* r_drawSun;				// controls drawing of sun quad
extern cvar_t* r_dynamiclight;		// dynamic lights enabled/disabled
#ifndef SP_GAME
extern cvar_t* r_Turn_Off_dynamiclight; // dynamic lights enabled/disabled
#endif
// rjr - removed for hacking extern cvar_t	*r_dlightBacks;			// dlight non-facing surfaces for continuity

extern	cvar_t* r_norefresh;			// bypasses the ref rendering
extern	cvar_t* r_drawentities;		// disable/enable entity rendering
extern	cvar_t* r_drawworld;			// disable/enable world rendering
extern	cvar_t* r_drawfog;				// disable/enable fog rendering
extern	cvar_t* r_speeds;				// various levels of information display
extern  cvar_t* r_detailTextures;		// enables/disables detail texturing stages

extern	cvar_t* r_novis;				// disable/enable usage of PVS
extern	cvar_t* r_nocull;
extern	cvar_t* r_facePlaneCull;		// enables culling of planar surfaces with back side test
#ifndef SP_GAME
extern	cvar_t* r_cullRoofFaces; //attempted smart method of culling out upwards facing surfaces on roofs for automap shots -rww
//attempted smart method of culling out upwards facing surfaces on roofs for automap shots -rww
extern	cvar_t* r_roofCullCeilDist; //ceiling distance cull tolerance -rww
extern	cvar_t* r_roofCullFloorDist; //floor distance cull tolerance -rww
#endif
extern	cvar_t* r_nocurves;
extern	cvar_t* r_showcluster;

#ifndef SP_GAME
extern	cvar_t* r_autoMap; //automap renderside toggle for debugging -rww
extern	cvar_t* r_autoMapBackAlpha; //alpha of automap bg -rww
extern	cvar_t* r_autoMapDisable;
#endif

extern cvar_t* r_dlightStyle;
extern cvar_t* r_surfaceSprites;
extern cvar_t* r_surfaceWeather;
extern cvar_t* r_AdvancedsurfaceSprites;

extern cvar_t* r_windSpeed;
extern cvar_t* r_windAngle;
extern cvar_t* r_windGust;
extern cvar_t* r_windDampFactor;
extern cvar_t* r_windPointForce;
extern cvar_t* r_windPointX;
extern cvar_t* r_windPointY;

extern cvar_t* r_mode;				// video mode
extern cvar_t* r_fullscreen;
#ifndef DEDICATED
extern cvar_t* r_noborder;			// disable border in windowed mode
extern cvar_t* r_centerWindow;		// override vid_x/ypos and center the window
#endif
extern cvar_t* r_gamma;
extern cvar_t* r_displayRefresh;		// optional display refresh option
extern cvar_t* r_ignorehwgamma;		// overrides hardware gamma capabilities

extern cvar_t* r_allowExtensions;				// global enable/disable of OpenGL extensions
extern cvar_t* r_ext_compressed_textures;		// these control use of specific extensions
extern cvar_t* r_ext_compressed_lightmaps;	// turns on compression of lightmaps, off by default
extern cvar_t* r_ext_preferred_tc_method;
extern cvar_t* r_ext_gamma_control;
extern cvar_t* r_ext_texenv_op;
extern cvar_t* r_ext_multitexture;
extern cvar_t* r_ext_compiled_vertex_array;
extern cvar_t* r_ext_texture_env_add;
extern cvar_t* r_ext_texture_filter_anisotropic;

#if !defined(SP_GAME) && !defined(DEDICATED)
extern cvar_t* r_environmentMapping;
#endif

extern cvar_t* r_DynamicGlow;
extern cvar_t* r_DynamicGlowPasses;
extern cvar_t* r_DynamicGlowDelta;
extern cvar_t* r_DynamicGlowIntensity;
extern cvar_t* r_DynamicGlowSoft;
extern cvar_t* r_DynamicGlowWidth;
extern cvar_t* r_DynamicGlowHeight;

#ifdef DEDICATED
extern cvar_t* r_nobind; // turns off binding to appropriate textures
#else
#ifdef SP_GAME
extern cvar_t* r_Dynamic_AMD_Fix;
#else
extern	cvar_t* r_nobind;						// turns off binding to appropriate textures
#endif
extern cvar_t* r_dynamicGlowBloom;
extern cvar_t* r_dynamicGlowBloomThreshold;
extern cvar_t* r_ext_alpha_to_coverage;
extern cvar_t* r_gammaShaders;
#ifdef SP_GAME
extern cvar_t* r_distanceCull;
extern cvar_t* r_voidFog;

extern	cvar_t* r_nobind;						// turns off binding to appropriate textures
#endif
#endif
extern	cvar_t* r_singleShader;				// make most world faces use default shader
extern	cvar_t* r_colorMipLevels;				// development aid to see texture mip usage
extern	cvar_t* r_picmip;						// controls picmip values
extern	cvar_t* r_finish;
extern	cvar_t* r_swapInterval;
#ifndef SP_GAME
extern	cvar_t* r_markcount;
#endif
extern	cvar_t* r_textureMode;
extern	cvar_t* r_offsetFactor;
extern	cvar_t* r_offsetUnits;

extern	cvar_t* r_fullbright;					// avoid lightmap pass
extern	cvar_t* r_lightmap;					// render lightmaps only
extern	cvar_t* r_vertexLight;					// vertex lighting mode for better performance
#ifndef SP_GAME
extern	cvar_t* r_uiFullScreen;				// ui is running fullscreen
#endif

extern	cvar_t* r_logFile;						// number of frames to emit GL logs
extern	cvar_t* r_showtris;					// enables wireframe rendering of the world
#ifdef SP_GAME
extern	cvar_t* r_showtriscolor;				// changes wireframe color
#endif
extern	cvar_t* r_showsky;						// forces sky in front of all surfaces
extern	cvar_t* r_shownormals;					// draws wireframe normals
extern	cvar_t* r_clear;						// force screen clear every frame

extern cvar_t* r_shadows; // controls shadows: 0 = none, 1 = blur, 2 = stencil, 3 = black planar projection
#ifndef DEDICATED
extern	cvar_t* r_meshCloth;			// simulate robe surfaces listed in ext_data/meshcloth.dat
extern	cvar_t* r_meshClothSubdiv;		// SJE: draw cloth with its triangles split on a smooth curved patch (0 off, 1 on, 2 twice)
extern	cvar_t* r_meshClothGravity;
extern	cvar_t* r_meshClothDrag;
extern	cvar_t* r_meshClothIter;
extern cvar_t* r_meshClothLodNear;		// cloth beyond this distance: half the passes, updated at most every 32 ms (0 = off)
extern cvar_t* r_meshClothWalls;		// cloth stays in front of walls round near characters (0 = off)
extern cvar_t* r_meshClothBodyFit;		// cloth collides with the body's real shape, fitted from the mesh (0 = off)
extern cvar_t* r_meshClothLodFar;		// cloth beyond this distance: not simulated (0 = off)
extern cvar_t* r_threads;				// renderer job workers: -1 automatic, 0 off (draws exactly as before), N workers
extern	cvar_t* r_meshClothShape;
extern	cvar_t* r_meshClothInertia;
extern	cvar_t* r_meshClothMaxAccel;
extern cvar_t* r_meshClothAirDrag;
extern cvar_t* r_meshClothWind;
extern cvar_t* r_meshClothGust;
void R_MeshClothLoadConfig();
void R_MeshClothShutdown();						// controls shadows: 0 = none, 1 = blur, 2 = stencil, 3 = black planar projection
#endif
// controls shadows: 0 = none, 1 = blur, 2 = stencil, 3 = black planar projection
extern	cvar_t* r_flares;						// light flares

extern	cvar_t* r_intensity;

extern	cvar_t* r_lockpvs;
extern	cvar_t* r_noportals;
extern	cvar_t* r_portalOnly;

extern	cvar_t* r_subdivisions;
extern	cvar_t* r_lodCurveError;
extern	cvar_t* r_skipBackEnd;

extern	cvar_t* r_ignoreGLErrors;

extern	cvar_t* r_overBrightBits;
#ifndef DEDICATED
extern	cvar_t* r_mapOverBrightBits;
#endif

extern	cvar_t* r_debugSurface;
extern	cvar_t* r_simpleMipMaps;

extern	cvar_t* r_showImages;
extern	cvar_t* r_debugSort;
extern	cvar_t* r_debugStyle;

#ifdef SP_GAME
/*
Ghoul2 Insert Start
*/
extern	cvar_t* r_noGhoul2;
/*
Ghoul2 Insert End
*/

extern	cvar_t* r_environmentMapping;

extern	cvar_t* r_ratiofix;
#else
#ifndef DEDICATED
extern	cvar_t* r_marksOnTriangleMeshes;

extern	cvar_t* r_aspectCorrectFonts;
#endif

/*
Ghoul2 Insert Start
*/
#ifdef _DEBUG
extern	cvar_t* r_noPrecacheGLA;
#endif

extern	cvar_t* r_noServerGhoul2;
/*
Ghoul2 Insert End
*/

extern	cvar_t* r_patchStitching;
#ifdef DEDICATED
//====================================================================

float R_NoiseGet4f(const float x, const float y, const float z, const float t);
void R_NoiseInit();
#endif
#endif
//====================================================================

void R_RenderView(const viewParms_t* parms);

void R_AddMD3Surfaces(trRefEntity_t* ent);

void R_AddPolygonSurfaces(void);

void R_DecomposeSort(const unsigned sort, int* entityNum, shader_t** shader, int* fogNum, int* dlightMap);

void R_AddDrawSurf(surfaceType_t* surface, const shader_t* shader, int fogIndex, const int dlightMap);

#define	CULL_IN		0		// completely unclipped
#define	CULL_CLIP	1		// clipped by one or more planes
#define	CULL_OUT	2		// completely outside the clipping planes
void R_LocalNormalToWorld(const vec3_t local, vec3_t world);
void R_LocalPointToWorld(const vec3_t local, vec3_t world);
void R_WorldNormalToEntity(const vec3_t worldvec, vec3_t entvec);
int R_CullLocalBox(const vec3_t bounds[2]);
#ifdef SP_GAME
int R_CullPointAndRadius(const vec3_t pt, float radius);
int R_CullLocalPointAndRadius(const vec3_t pt, float radius);

void R_RotateForEntity(const trRefEntity_t* ent, const viewParms_t* view_parms, orientationr_t* ori);

/*
** GL wrapper/helper functions
*/
void	GL_Bind(image_t* image);
void	GL_SetDefaultState();
#else
int R_CullPointAndRadius(const vec3_t pt, const float radius);
int R_CullLocalPointAndRadius(const vec3_t pt, const float radius);

void R_RotateForEntity(const trRefEntity_t* ent, const viewParms_t* viewParms, orientationr_t* ori);

/*
** GL wrapper/helper functions
*/
void	GL_Bind(image_t* image);
void	GL_SetDefaultState(void);
#endif
#ifndef DEDICATED
void	GL_SelectTexture(int unit);
#else
void GL_SelectTexture(const int unit);
#endif
void	GL_TextureMode(const char* string);
#ifdef DEDICATED
void GL_CheckErrors(void);
void GL_State(const uint32_t stateBits);
void GL_TexEnv(const int env);
#else
void	GL_CheckErrors(void);
void	GL_State(uint32_t stateBits);
void	GL_TexEnv(int env);
#endif
void	GL_Cull(int cullType);

#define GLS_SRCBLEND_ZERO						0x00000001
#define GLS_SRCBLEND_ONE						0x00000002
#define GLS_SRCBLEND_DST_COLOR					0x00000003
#define GLS_SRCBLEND_ONE_MINUS_DST_COLOR		0x00000004
#define GLS_SRCBLEND_SRC_ALPHA					0x00000005
#define GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA		0x00000006
#define GLS_SRCBLEND_DST_ALPHA					0x00000007
#define GLS_SRCBLEND_ONE_MINUS_DST_ALPHA		0x00000008
#define GLS_SRCBLEND_ALPHA_SATURATE				0x00000009
#define		GLS_SRCBLEND_BITS					0x0000000f

#define GLS_DSTBLEND_ZERO						0x00000010
#define GLS_DSTBLEND_ONE						0x00000020
#define GLS_DSTBLEND_SRC_COLOR					0x00000030
#define GLS_DSTBLEND_ONE_MINUS_SRC_COLOR		0x00000040
#define GLS_DSTBLEND_SRC_ALPHA					0x00000050
#define GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA		0x00000060
#define GLS_DSTBLEND_DST_ALPHA					0x00000070
#define GLS_DSTBLEND_ONE_MINUS_DST_ALPHA		0x00000080
#define		GLS_DSTBLEND_BITS					0x000000f0

#define GLS_DEPTHMASK_TRUE						0x00000100

#define GLS_POLYMODE_LINE						0x00001000

#define GLS_DEPTHTEST_DISABLE					0x00010000
#define GLS_DEPTHFUNC_EQUAL						0x00020000

#define GLS_ATEST_GT_0							0x10000000
#define GLS_ATEST_LT_80							0x20000000
#define GLS_ATEST_GE_80							0x40000000
#define GLS_ATEST_GE_C0							0x80000000
#define	GLS_ATEST_BITS							0xF0000000

#ifndef DEDICATED
// SJE: alpha-to-coverage / multisample constants (not in the GL 1.1 headers)
#ifndef GL_SAMPLE_ALPHA_TO_COVERAGE_ARB
#define GL_SAMPLE_ALPHA_TO_COVERAGE_ARB			0x809E
#endif
#ifndef GL_SAMPLE_BUFFERS_ARB
#define GL_SAMPLE_BUFFERS_ARB					0x80A8
#endif
#endif

#define GLS_DEFAULT			GLS_DEPTHMASK_TRUE
#define GLS_ALPHA			(GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA)

#ifdef SP_GAME
void	RE_StretchRaw(const int x, const int y, const int w, const int h, int cols, int rows, const byte* data, const int client, const qboolean dirty);
void	RE_UploadCinematic(int cols, int rows, const byte* data, int client, qboolean dirty);
void	RE_GetScreenShot(byte* buffer, int w, int h);
byte* RE_TempRawImage_ReadFromFile(const char* psLocalFilename, int* piWidth, int* piHeight, byte* pb_re_sample_buffer, const qboolean qbVertFlip);
void	RE_TempRawImage_CleanUp();

void		RE_BeginRegistration(glconfig_t* glconfig_out);
#else
void	RE_StretchRaw(const int x, const int y, const int w, const int h, const int cols, const int rows, const byte* data, const int client, const qboolean dirty);
#ifndef DEDICATED
void	RE_UploadCinematic(int cols, int rows, const byte* data, int client, qboolean dirty);

void		RE_BeginFrame(stereoFrame_t stereoFrame);
#else
void RE_UploadCinematic(const int cols, const int rows, const byte* data, const int client, const qboolean dirty);

void RE_BeginFrame(const stereoFrame_t stereoFrame);
#endif
void		RE_BeginRegistration(glconfig_t* glconfigOut);
#ifndef DEDICATED
void		R_ColorShiftLightingBytes(byte in[4], byte out[4]); //rwwRMG - added
#endif
#endif
void		RE_LoadWorldMap(const char* name);
void		RE_SetWorldVisData(const byte* vis);

#ifndef SP_GAME
qhandle_t	RE_RegisterServerModel(const char* name);
#endif
qhandle_t	RE_RegisterModel(const char* name);
qhandle_t	RE_RegisterSkin(const char* name);

#ifdef SP_GAME
int			RE_GetAnimationCFG(const char* ps_cfg_filename, char* ps_dest, int i_dest_size);
void		RE_Shutdown(const qboolean destroyWindow, const qboolean restarting);

void		RE_RegisterMedia_LevelLoadBegin(const char* ps_map_name, ForceReload_e e_force_reload, qboolean b_allow_screen_dissolve);
void		RE_RegisterMedia_LevelLoadEnd();
int			RE_RegisterMedia_GetLevel();
qboolean	RE_RegisterModels_LevelLoadEnd(qboolean b_delete_everything_not_used_this_level = qfalse);
#else
#ifdef DEDICATED
void RE_RegisterMedia_LevelLoadBegin(const char* psMapName, const ForceReload_e eForceReload);
#else
void RE_Shutdown(const qboolean destroyWindow, const qboolean restarting);

void		RE_RegisterMedia_LevelLoadBegin(const char* psMapName, ForceReload_e eForceReload);
#endif
void		RE_RegisterMedia_LevelLoadEnd(void);
int			RE_RegisterMedia_GetLevel(void);
//
qboolean	RE_RegisterModels_LevelLoadEnd(qboolean bDeleteEverythingNotUsedThisLevel = qfalse);
#endif
void* RE_RegisterModels_Malloc(const int iSize, void* pvDiskBufferIfJustLoaded, const char* psModelFileName, qboolean* pqbAlreadyFound, const memtag_t eTag);
#ifdef SP_GAME
void		RE_RegisterModels_StoreShaderRequest(const char* psModelFileName, const char* ps_shader_name, const int* pi_shader_index_poke);
void		RE_RegisterModels_Info_f();
#else
void		RE_RegisterModels_StoreShaderRequest(const char* psModelFileName, const char* psShaderName, int* piShaderIndexPoke);
void		RE_RegisterModels_Info_f(void);
#endif
//
qboolean	RE_RegisterImages_LevelLoadEnd();
void		RE_RegisterImages_Info_f();

#ifdef SP_GAME
model_t* R_AllocModel();

void    	R_Init();
image_t* R_FindImageFile(const char* name, qboolean mipmap, qboolean allowPicmip, qboolean allowTC, int glWrapClampMode);

image_t* R_CreateImage(const char* name, const byte* pic, int width, int height, GLenum format, qboolean mipmap, qboolean allow_picmip, qboolean allow_tc, int gl_wrap_clamp_mode);
#else
qboolean	R_GetEntityToken(char* buffer, int size);

model_t* R_AllocModel(void);

#ifndef DEDICATED
void    	R_Init();
#else
void R_Init(void);
#endif

image_t* R_FindImageFile(const char* name, qboolean mipmap, qboolean allow_picmip, qboolean allow_tc, int gl_wrap_clamp_mode);

#ifndef DEDICATED
image_t* R_CreateImage(const char* name, const byte* pic, const int width, const int height, const GLenum format, const qboolean mipmap, const qboolean allow_picmip, const qboolean allow_tc, int gl_wrap_clamp_mode, const bool b_rectangle = false);
#endif
#endif

qboolean	R_GetModeInfo(int* width, int* height, int mode);

#ifdef SP_GAME
void		R_SetGammaCorrectionLUT();
void		R_SetColorMappings();
void		R_GammaCorrect(byte* buffer, int bufSize);

void	R_ImageList_f();
void	R_SkinList_f();
void	R_FontList_f();
void	R_ScreenShot_f();
void	R_ScreenShotTGA_f();

void	R_InitFogTable();
#else
#ifdef DEDICATED
void R_SetColorMappings();
void R_GammaCorrect(byte* buffer, int buf_size);

void R_ImageList_f(void);
#else
void		R_SetColorMappings();
void		R_SetGammaCorrectionLUT();
void		R_GammaCorrect(byte* buffer, int buf_size);

void	R_ImageList_f();
#endif
void	R_SkinList_f(void);
void	R_FontList_f(void);

void	R_InitFogTable(void);
#endif
float	R_FogFactor(float s, float t);
void	R_InitImages();
void	R_DeleteTextures();
#ifdef SP_GAME
float	R_SumOfUsedImages(qboolean bUseFormat);
void	R_InitSkins();
skin_t* R_GetSkinByHandle(qhandle_t h_skin);
#else
#ifdef DEDICATED
float R_SumOfUsedImages(const qboolean b_use_format);
#else
float	R_SumOfUsedImages(qboolean b_use_format);
#endif
void	R_InitSkins(void);
skin_t* R_GetSkinByHandle(const qhandle_t hSkin);
const void* RB_TakeVideoFrameCmd(const void* data);
void RE_HunkClearCrap(void);
#endif

//
// tr_shader.c
//
extern	const int	lightmapsNone[MAXLIGHTMAPS];
extern	const int	lightmaps2d[MAXLIGHTMAPS];
extern	const int	lightmapsVertex[MAXLIGHTMAPS];
const int* R_ModelLightmaps(const char* model); // (the light of the shaders of a model file: tr_shader.cpp)
extern	const int	lightmapsFullBright[MAXLIGHTMAPS];
extern	const byte	stylesDefault[MAXLIGHTMAPS];

#ifndef SP_GAME
qhandle_t RE_RegisterShaderLightMap(const char* name, const int* lightmapIndexes, const byte* styles);
#endif

qhandle_t		 RE_RegisterShader(const char* name);
qhandle_t		 RE_RegisterShaderNoMip(const char* name);

#ifdef SP_GAME
shader_t* R_FindShader(const char* name, const int* lightmap_index, const byte* styles, qboolean mip_raw_image);
shader_t* R_GetShaderByHandle(qhandle_t hShader);
void		R_InitShaders();
void		R_ShaderList_f();

//
// tr_arb.c
//
void ARB_InitGPUShaders();

/*
====================================================================

IMPLEMENTATION SPECIFIC FUNCTIONS

====================================================================
*/
static void GLimp_LogComment(char* comment) {}
#else
const char* RE_ShaderNameFromIndex(int index);

shader_t* R_FindShader(const char* name, const int* lightmapIndexes, const byte* styles, const qboolean mipRawImage);
shader_t* R_GetShaderByHandle(const qhandle_t hShader);
shader_t* R_FindShaderByName(const char* name);
void R_InitShaders(const qboolean server);
void R_ShaderList_f(void);
void R_RemapShader(const char* shaderName, const char* newShaderName, const char* timeOffset);

#ifdef DEDICATED
/*
====================================================================

IMPLEMENTATION SPECIFIC FUNCTIONS

====================================================================
*/

void GLimp_LogComment(char* comment);
void GLimp_Minimize(void);
#else
//
// tr_arb.c
//
void ARB_InitGPUShaders(void);

/*
====================================================================

IMPLEMENTATION SPECIFIC FUNCTIONS

====================================================================
*/

static QINLINE void	GLimp_LogComment(char* comment) {}
#endif
#endif

/*
====================================================================

TESSELATOR/SHADER DECLARATIONS

====================================================================
*/
using color4ub_t = byte[4];

using stageVars_t = struct stageVars
{
	color4ub_t	colors[SHADER_MAX_VERTEXES];
	vec2_t		texcoords[NUM_TEXTURE_BUNDLES][SHADER_MAX_VERTEXES];
};

#define	NUM_TEX_COORDS		(MAXLIGHTMAPS+1)

struct shaderCommands_s
{
	glIndex_t	indexes[SHADER_MAX_INDEXES] QALIGN(16);
	vec4_t		xyz[SHADER_MAX_VERTEXES] QALIGN(16);
	vec4_t		normal[SHADER_MAX_VERTEXES] QALIGN(16);
	vec2_t		texCoords[SHADER_MAX_VERTEXES][NUM_TEX_COORDS] QALIGN(16);
	color4ub_t	vertexColors[SHADER_MAX_VERTEXES] QALIGN(16);
#ifdef SP_GAME
	byte		vertexAlphas[SHADER_MAX_VERTEXES][4] QALIGN(16);
	int			vertexDlightBits[SHADER_MAX_VERTEXES] QALIGN(16);

	stageVars_t	svars QALIGN(16);

	shader_t* shader;
#else
#ifdef DEDICATED
	byte vertexAlphas[SHADER_MAX_VERTEXES][4];
	QALIGN(16) //rwwRMG - added support
		int vertexDlightBits[SHADER_MAX_VERTEXES];
	QALIGN(16)

		stageVars_t svars QALIGN(16);
#else
	byte		vertexAlphas[SHADER_MAX_VERTEXES][4]; QALIGN(16) //rwwRMG - added support
		int			vertexDlightBits[SHADER_MAX_VERTEXES]; QALIGN(16)

		stageVars_t	svars QALIGN(16);
#endif

	shader_t* shader;
	float   shaderTime;
#endif
	int			fogNum;

	int			dlightBits;	// or together of all vertexDlightBits

	int			numIndexes;
	int			numVertexes;

	// info extracted from current shader
	int			numPasses;
	void		(*currentStageIteratorFunc)();
	shaderStage_t* xstages;

	int			registration;

	qboolean	SSInitializedWind;

	//rww - doing a fade, don't compute shader color/alpha overrides
	bool		fading;

#ifndef DEDICATED
	// SJE r_meshClothFolds: mesh cloth darkens the valleys of its folds. clothShade[i] (255 = as lit) holds for the first
	// clothShadeNum vertices of the batch; 0 = none (RB_BeginSurface). Set by RB_SurfaceGhoul, used by ComputeColors.
	int			clothShadeNum;
	byte		clothShade[SHADER_MAX_VERTEXES];
};

#ifdef _MSC_VER
using shaderCommands_t = __declspec(align(16)) shaderCommands_s;
#else
#ifdef SP_GAME
typedef shaderCommands_s	shaderCommands_t;
#else
typedef struct shaderCommands_s  shaderCommands_t;
#endif
#endif

extern	shaderCommands_t	tess;
#else
};
#endif

extern	color4ub_t	styleColors[MAX_LIGHT_STYLES];
#ifdef SP_GAME
extern	bool		styleUpdated[MAX_LIGHT_STYLES];
#endif

void RB_BeginSurface(shader_t* shader, const int fogNum);
void RB_EndSurface(void);
void RB_CheckOverflow(const int verts, const int indexes);
#define RB_CHECKOVERFLOW(v,i) if (tess.numVertexes + (v) >= SHADER_MAX_VERTEXES || tess.numIndexes + (i) >= SHADER_MAX_INDEXES ) {RB_CheckOverflow(v,i);}

void RB_StageIteratorGeneric(void);
void RB_StageIteratorSky(void);

void RB_AddQuadStamp(vec3_t origin, vec3_t left, vec3_t up, byte* color);
void RB_AddQuadStampExt(vec3_t origin, vec3_t left, vec3_t up, byte* color, float s1, float t1, float s2, float t2);

void RB_ShowImages(void);

/*
============================================================

WORLD MAP

============================================================
*/

void R_AddBrushModelSurfaces(trRefEntity_t* ent);
#ifdef SP_GAME
void R_AddWorldSurfaces();

/*
============================================================

LIGHTS

============================================================
*/

void R_DlightBmodel(const bmodel_t* bmodel, qboolean NoLight);
#else
void R_AddWorldSurfaces(void);
qboolean R_inPVS(const vec3_t p1, const vec3_t p2, byte* mask);

#ifndef DEDICATED
/*
============================================================

FLARES

============================================================
*/

void R_ClearFlares(void);

void RB_AddFlare(void* surface, int fogNum, vec3_t point, vec3_t color, vec3_t normal);
#endif

/*
============================================================

LIGHTS

============================================================
*/

void R_DlightBmodel(const bmodel_t* bmodel, const bool NoLight);
#endif
void R_SetupEntityLighting(const trRefdef_t* refdef, trRefEntity_t* ent);
#ifdef SP_GAME
void R_TransformDlights(int count, dlight_t* dl, const orientationr_t* ori);

/*
============================================================

SHADOWS

============================================================
*/

void RB_ShadowTessEnd();
void RB_ShadowFinish();
void RB_ProjectionShadowDeform();
#else
void R_TransformDlights(const int count, dlight_t* dl, const orientationr_t* ori);
int R_LightForPoint(vec3_t point, vec3_t ambient_light, vec3_t directed_light, vec3_t lightDir);

/*
============================================================

SHADOWS

============================================================
*/

void RB_ShadowTessEnd(void);
void RB_ShadowFinish(void);
void RB_ProjectionShadowDeform(void);
#endif

#ifndef DEDICATED
/*
============================================================

SKIES

============================================================
*/

void R_BuildCloudData(const shaderCommands_t* input);
#endif
#ifdef SP_GAME
void R_InitSkyTexCoords(float height_cloud);
void RB_DrawSun();
#elif !defined(DEDICATED)
void R_InitSkyTexCoords(const float heightCloud);
void RB_DrawSun(void);
#endif
#ifndef DEDICATED
void RB_ClipSkyPolygons(const shaderCommands_t* input);
#endif

/*
============================================================

CURVE TESSELATION

============================================================
*/
srfGridMesh_t* R_SubdividePatchToGrid(int width, int height,
	drawVert_t points[MAX_PATCH_SIZE * MAX_PATCH_SIZE]);

#ifdef SP_GAME
/*
Ghoul2 Insert Start
*/

float ProjectRadius(float r, vec3_t location);
/*
Ghoul2 Insert End
*/

/*
============================================================

MARKERS, POLYGON PROJECTION ON WORLD POLYGONS

============================================================
*/

int R_MarkFragments(int num_points, const vec3_t* points, const vec3_t projection,
	int max_points, vec3_t point_buffer, int max_fragments, markFragment_t* fragment_buffer);

/*
============================================================

SCENE GENERATION

============================================================
*/

void R_InitNextFrame();

void RE_ClearScene();
#else
srfGridMesh_t* R_GridInsertColumn(srfGridMesh_t* grid, int column, int row, vec3_t point, float loderror);
srfGridMesh_t* R_GridInsertRow(srfGridMesh_t* grid, int row, int column, vec3_t point, float loderror);
void R_FreeSurfaceGridMesh(srfGridMesh_t* grid);
/*
Ghoul2 Insert Start
*/

float ProjectRadius(const float r, vec3_t location);
/*
Ghoul2 Insert End
*/
/*
============================================================

MARKERS, POLYGON PROJECTION ON WORLD POLYGONS

============================================================
*/

int R_MarkFragments(int numPoints, const vec3_t* points, const vec3_t projection, const int maxPoints, vec3_t pointBuffer, const int maxFragments, markFragment_t* fragmentBuffer);

/*
============================================================

SCENE GENERATION

============================================================
*/

void R_InitNextFrame(void);

void RE_ClearScene(void);
#endif
#ifdef DEDICATED
void RE_ClearDecals();
#endif
void RE_AddRefEntityToScene(const refEntity_t* ent);
#ifdef SP_GAME
void RE_AddPolyToScene(qhandle_t hShader, int numVerts, const polyVert_t* verts, int numPolys);
void RE_AddLightToScene(const vec3_t org, float intensity, float r, float g, float b);
void RE_RenderScene(const refdef_t* fd);

qboolean RE_GetLighting(const vec3_t origin, vec3_t ambientLight, vec3_t directedLight, vec3_t lightDir);

// Only returns a four sided face and normal of the best face to break ( this is for glass right now )
void RE_GetBModelVerts(int bmodelIndex, vec3_t* verts, vec3_t normal);

/*
=============================================================

ANIMATED MODELS

=============================================================
*/

/*
Ghoul2 Insert Start
*/
class CBoneCache;
#else
void RE_AddMiniRefEntityToScene(const miniRefEntity_t* ent);
void RE_AddPolyToScene(const qhandle_t hShader, const int numVerts, const polyVert_t* verts, const int numPolys);

#ifdef DEDICATED
void RE_AddDecalToScene(const qhandle_t decalShader, const vec3_t origin, const vec3_t dir, const float orientation, const float red, const float green, const float blue, const float alpha, qboolean alphaFade, const float radius, const qboolean temporary);
#endif
void RE_AddLightToScene(const vec3_t org, const float intensity, const float r, const float g, const float b);
void RE_AddAdditiveLightToScene(const vec3_t org, const float intensity, const float r, const float g, const float b);
void RE_RenderScene(const refdef_t* fd);
#endif

/*
=============================================================

ANIMATED MODELS

=============================================================
*/

/*
Ghoul2 Insert Start
*/
class CRenderableSurface
{
public:
#ifdef _G2_GORE
	int				ident;
#else
	const int		ident;			// ident of this surface - required so the materials renderer knows what sort of surface this refers to
#endif
	CBoneCache* boneCache;		// pointer to transformed bone list for this surf
	mdxmSurface_t* surfaceData;	// pointer to surface data loaded into file - only used by client renderer DO NOT USE IN GAME SIDE - if there is a vid restart this will be out of wack on the game
	// pointer to surface data loaded into file - only used by client renderer DO NOT USE IN GAME SIDE - if there is a vid restart this will be out of wack on the game
#ifdef _G2_GORE
	float* alternateTex;		// alternate texture coordinates.
	void* goreChain;

	float			scale;
	float			fade;
	float			impactTime; // this is a number between 0 and 1 that dictates the progression of the bullet impact
#endif

#ifdef _G2_GORE
	CRenderableSurface& operator= (const CRenderableSurface& src)
	{
		ident = src.ident;
		boneCache = src.boneCache;
		surfaceData = src.surfaceData;
		alternateTex = src.alternateTex;
		goreChain = src.goreChain;

		return *this;
	}
#endif

	CRenderableSurface() :
		ident(SF_MDX),
		boneCache(nullptr),
#ifdef _G2_GORE
		surfaceData(nullptr),
		alternateTex(nullptr),
#ifdef SP_GAME
		goreChain(nullptr), scale(0), fade(0), impactTime(0)
#else
		goreChain(nullptr),
		scale(1.0f),
		fade(0.0f),
		impactTime(0.0f)
#endif
#else
		surfaceData(0)
#endif
	{}

#ifdef SP_GAME
	void Init()
	{
		boneCache = nullptr;
		surfaceData = nullptr;
#endif
#ifdef _G2_GORE
#ifdef SP_GAME
		ident = SF_MDX;
		alternateTex = nullptr;
		goreChain = nullptr;
#else
		void Init()
		{
			ident = SF_MDX;
			boneCache = nullptr;
			surfaceData = nullptr;
			alternateTex = nullptr;
			goreChain = nullptr;
#ifndef DEDICATED
			smpXyz = nullptr;
			smpNormal = nullptr;
#endif
		}
#endif
#endif
#ifdef SP_GAME
		smpXyz = nullptr;
		smpNormal = nullptr;
	}
#endif

#ifndef DEDICATED
	// r_smp: skinned (and cloth simulated) by the front end into this frame's memory, 4 floats
	// per vertex like tess.xyz / tess.normal. The back end then never touches the bone cache.
	const float* smpXyz = nullptr;
	const float* smpNormal = nullptr;
#endif
};

void R_AddGhoulSurfaces(trRefEntity_t* ent);
#ifndef DEDICATED
void R_HolsteredGuns(trRefdef_t* rd);	// 2026-12-22 r_holsterPhysics
#endif
void RB_SurfaceGhoul(CRenderableSurface* surf);
#ifndef DEDICATED
void RB_SliceMemoClear(); // SJE r_saberSliceFast 16: what cut models kept from earlier frames

// threaded ghoul2 skinning + mesh cloth (tr_ghoul2.cpp), around each draw list
void RB_G2PrepareDrawSurfs(drawSurf_t* drawSurfs, int numDrawSurfs);
void RB_G2FinishDrawSurfs();
void R_ShutdownRenderJobs();
// r_smp: the same work done by the front end for one view (R_AddDrawSurfCmd), and a new frame's memory
void R_G2SmpPrepareDrawSurfs(drawSurf_t* drawSurfs, int numDrawSurfs);
void R_G2SmpNewFrame(int frame);
#endif
/*
Ghoul2 Insert End
*/

/*
=============================================================
=============================================================
*/
#ifdef SP_GAME
void	R_TransformModelToClip(const vec3_t src, const float* model_matrix, const float* projection_matrix,
	vec4_t eye, vec4_t dst);
#else
void	R_TransformModelToClip(const vec3_t src, const float* modelMatrix, const float* projectionMatrix,
	vec4_t eye, vec4_t dst);
#endif
void	R_TransformClipToWindow(const vec4_t clip, const viewParms_t* view, vec4_t normalized, vec4_t window);

#ifdef SP_GAME
void	RB_DeformTessGeometry();

void	RB_CalcScaleTexCoords(const float scale[2], float* dst_tex_coords);
void	RB_CalcScrollTexCoords(const float scroll_speed[2], float* dst_tex_coords);
void	RB_CalcStretchTexCoords(const waveForm_t* wf, float* tex_coords);
void	RB_CalcTransformTexCoords(const texModInfo_t* tmi, float* dst_tex_coords);
void	RB_CalcRotateTexCoords(float degs_per_second, float* dst_tex_coords);

void	RB_CalcEnvironmentTexCoords(float* dst_tex_coords);
void	RB_CalcFogTexCoords(float* dst_tex_coords);
void	RB_CalcTurbulentTexCoords(const waveForm_t* wf, float* dst_tex_coords);
#else
void	RB_DeformTessGeometry(void);

void	RB_CalcEnvironmentTexCoords(float* dstTexCoords);
void	RB_CalcFogTexCoords(float* dstTexCoords);
void	RB_CalcScrollTexCoords(const float scroll_speed[2], float* dstTexCoords);
#ifdef DEDICATED
void RB_CalcRotateTexCoords(const float degs_per_second, float* dstTexCoords);
#else
void	RB_CalcRotateTexCoords(float degs_per_second, float* dstTexCoords);
#endif
void	RB_CalcScaleTexCoords(const float scale[2], float* dstTexCoords);
void	RB_CalcTurbulentTexCoords(const waveForm_t* wf, float* dstTexCoords);
void	RB_CalcTransformTexCoords(const texModInfo_t* tmi, float* dstTexCoords);
void	RB_CalcStretchTexCoords(const waveForm_t* wf, float* texCoords);
void	RB_CalcModulateColorsByFog(unsigned char* dst_colors);
void	RB_CalcModulateAlphasByFog(unsigned char* dst_colors);
void	RB_CalcModulateRGBAsByFog(unsigned char* dst_colors);
void	RB_CalcWaveAlpha(const waveForm_t* wf, unsigned char* dst_colors);
#endif

void	RB_CalcWaveColor(const waveForm_t* wf, unsigned char* dst_colors);
#ifndef SP_GAME
void	RB_CalcAlphaFromEntity(unsigned char* dst_colors);
void	RB_CalcAlphaFromOneMinusEntity(unsigned char* dst_colors);
#endif
void	RB_CalcColorFromEntity(unsigned char* dst_colors);
void	RB_CalcColorFromOneMinusEntity(unsigned char* dst_colors);
#ifdef SP_GAME
void	RB_CalcWaveAlpha(const waveForm_t* wf, unsigned char* dst_colors);
#endif
void	RB_CalcSpecularAlpha(unsigned char* alphas);
#ifdef SP_GAME
void	RB_CalcAlphaFromEntity(unsigned char* dst_colors);
void	RB_CalcAlphaFromOneMinusEntity(unsigned char* dst_colors);
void	RB_CalcModulateColorsByFog(unsigned char* dstColors);
void	RB_CalcModulateAlphasByFog(unsigned char* dstColors);
void	RB_CalcModulateRGBAsByFog(unsigned char* dstColors);
#elif !defined(DEDICATED)
void	RB_CalcDisintegrateColors(unsigned char* colors, colorGen_t rgbGen);
#else
void RB_CalcDisintegrateColors(unsigned char* colors, const colorGen_t rgbGen);
#endif

void	RB_CalcDiffuseColor(unsigned char* colors);
void	RB_CalcDiffuseEntityColor(unsigned char* colors);
#ifdef SP_GAME
void	RB_CalcDisintegrateColors(unsigned char* colors, colorGen_t rgb_gen);
#endif
#if defined(SP_GAME) || defined(DEDICATED)
void	RB_CalcDisintegrateVertDeform();
#else
void	RB_CalcDisintegrateVertDeform(void);
#endif
/*
=============================================================

RENDERER BACK END FUNCTIONS

=============================================================
*/

void RB_ExecuteRenderCommands(const void* data);

/*
=============================================================

RENDERER BACK END COMMAND QUEUE

=============================================================
*/

#define	MAX_RENDER_COMMANDS	0x80000

#ifdef SP_GAME
using renderCommandList_t = struct {
#else
using renderCommandList_t = struct renderCommandList_s {
#endif
	byte	cmds[MAX_RENDER_COMMANDS];
	int		used;
};

#ifdef SP_GAME
using setColorCommand_t = struct {
#else
using setColorCommand_t = struct setColorCommand_s {
#endif
	int		commandId;
	float	color[4];
#ifndef DEDICATED
	float	hudFade;	// dynamic HUD: how far this 2D colour is faded (0 = not at all, 1 = gone)
};
#endif

#ifdef SP_GAME
using drawBufferCommand_t = struct {
	int		commandId;
	int		buffer;
};

using subImageCommand_t = struct {
#elif defined(DEDICATED)
};
#endif

#ifndef SP_GAME
using drawBufferCommand_t = struct drawBufferCommand_s {
	int		commandId;
	int		buffer;
};

using subImageCommand_t = struct subImageCommand_s {
#endif
	int		commandId;
	image_t* image;
	int		width;
	int		height;
	void* data;
};

#ifdef SP_GAME
using swapBuffersCommand_t = struct {
	int		commandId;
};

using endFrameCommand_t = struct {
	int		commandId;
	int		buffer;
};

using stretchPicCommand_t = struct {
#else
using swapBuffersCommand_t = struct swapBuffersCommand_s {
	int		commandId;
};

using endFrameCommand_t = struct endFrameCommand_s {
	int		commandId;
	int		buffer;
};

using stretchPicCommand_t = struct stretchPicCommand_s {
#endif
	int		commandId;
	shader_t* shader;
	float	x, y;
	float	w, h;
	float	s1, t1;
	float	s2, t2;
};

#ifdef SP_GAME
using rotatePicCommand_t = struct {
#else
using rotatePicCommand_t = struct rotatePicCommand_s {
#endif
	int		commandId;
	shader_t* shader;
	float	x, y;
	float	w, h;
	float	s1, t1;
	float	s2, t2;
	float	a;
};

#ifdef SP_GAME
using setModeCommand_t = struct
{
	int			commandId;
};

using scissorCommand_t = struct
{
	int		commandId;
	float	x, y;
	float	w, h;
};

using drawSurfsCommand_t = struct {
#else
using drawSurfsCommand_t = struct drawSurfsCommand_s {
#endif
	int		commandId;
	trRefdef_t	refdef;
	viewParms_t	viewParms;
	drawSurf_t* drawSurfs;
	int		numDrawSurfs;
};

#ifdef SP_GAME
// video recording (as MP)
using videoFrameCommand_t = struct {
#else
using videoFrameCommand_t = struct videoFrameCommand_s {
#endif
	int		commandId;
	int		width;
	int		height;
	byte* captureBuffer;
	byte* encodeBuffer;
	qboolean	motionJpeg;
};

using renderCommand_t = enum {
#ifdef SP_GAME
	RC_END_OF_LIST,
	RC_SET_COLOR,
	RC_STRETCH_PIC,
	RC_SCISSOR,
#else
	RC_END_OF_LIST = 0,
	RC_SET_COLOR,
	RC_STRETCH_PIC,
#endif
	RC_ROTATE_PIC,
	RC_ROTATE_PIC2,
	RC_DRAW_SURFS,
	RC_DRAW_BUFFER,
	RC_SWAP_BUFFERS,
	RC_WORLD_EFFECTS,
#ifdef SP_GAME
	RC_VIDEOFRAME,
};

// these are sort of arbitrary limits.
// the limits apply to the sum of all scenes in a frame --
// the main view, all the 3D icons, etc
#define	MAX_POLYS		2048
#define	MAX_POLYVERTS	( MAX_POLYS * 4 )

// all of the information needed by the back end must be
// contained in a backEndData_t.
using backEndData_t = struct backEndData_t {
#else
	RC_AUTO_MAP,
	RC_VIDEOFRAME
};

// all of the information needed by the back end must be
// contained in a backEndData_t.
using backEndData_t = struct backEndData_s {
#endif
	drawSurf_t	drawSurfs[MAX_DRAWSURFS];
	dlight_t	dlights[MAX_DLIGHTS];
	trRefEntity_t	entities[MAX_REFENTITIES];
#ifdef SP_GAME
	srfPoly_t	polys[MAX_POLYS];
	polyVert_t	polyVerts[MAX_POLYVERTS];
#else
	trMiniRefEntity_t	miniEntities[MAX_MINI_ENTITIES];
	srfPoly_t* polys;//[MAX_POLYS];
	polyVert_t* polyVerts;//[MAX_POLYVERTS];
#endif
	renderCommandList_t	commands;
#ifndef DEDICATED
	smpFrameState_t	smp;			// r_smp only (R_SmpCaptureFrameState)
#endif
};

#ifndef SP_GAME
extern	int		max_polys;
extern	int		max_polyverts;
#endif

extern	backEndData_t* backEndData;	// the frame the front end is filling (with r_smp: one of two)

void* R_GetCommandBuffer(const unsigned int bytes);
void RB_ExecuteRenderCommands(const void* data);

#ifdef DEDICATED
void R_IssuePendingRenderCommands();
#else
void R_IssuePendingRenderCommands(void);

/*
r_smp (tr_smp.cpp): the back end on its own thread. r_smp 0 (default) = everything as before,
these return at once. With r_smp 1 the front end fills one backEndData while the back end
draws the other, and any main thread GL call must come after R_SyncRenderThread().
*/
#define SMP_FRAMES	2
extern cvar_t* r_smp;
qboolean R_SmpActive();							// the render thread is running
qboolean R_SmpOnRenderThread();					// called on the render thread
void R_SmpInit();								// R_Init, after the GL context and backEndData exist
void R_SmpShutdown();							// RE_Shutdown, before any GL is freed
void R_SyncRenderThread();						// main thread: render thread idle, GL context here
void R_SmpWaitIdle();							// main thread: the last frame is drawn (GL context stays put)
void R_SmpWaitRenderThread();					// main thread: render thread idle, GL context stays put
void R_SmpEndFrame(const void* cmds);			// R_IssueRenderCommands at the end of a frame
void R_SmpForceMainThreadFrame();				// this frame must be drawn on the main thread (video capture)
void R_SmpPresent();							// render thread, RB_SwapBuffers: swap the window's buffers
int R_SmpFrame();								// which backEndData the front end is filling
int R_SmpLastBackEndMsec();						// back end time of the last frame drawn
void R_SmpWantCinematic(int handle);				// render thread: a video map was drawn, decode its next picture
void R_SmpRunCinematics();						// RE_BeginFrame: decode + upload the video maps the back end asked for
void R_WorldEffectsSmpCache();					// tr_WorldEffects.cpp, RE_BeginFrame: the weather's outside cache
void R_WorldEffectsWind();						// tr_WorldEffects.cpp, RE_BeginFrame: the wind zones, once a frame
#ifndef SP_GAME
void R_WorldEffectsSceneTime(int time);			// tr_WorldEffects.cpp, RE_RenderScene: the server time of a view of the world
#endif
backEndData_t* R_SmpAllocBackEndData();			// tr_init.cpp: a second backEndData like the first
void R_SmpCaptureFrameState(smpFrameState_t* fs);	// tr_init.cpp: front end state the back end reads
#endif

void R_AddDrawSurfCmd(drawSurf_t* drawSurfs, const int numDrawSurfs);

void RE_SetColor(const float* rgba);
void RE_StretchPic(const float x, const float y, const float w, const float h, const float s1, const float t1, const float s2, const float t2, const qhandle_t hShader);
void RE_RotatePic(const float x, const float y, const float w, const float h, const float s1, const float t1, const float s2, const float t2, const float a, const qhandle_t hShader);
void RE_RotatePic2(const float x, const float y, const float w, const float h, const float s1, const float t1, const float s2, const float t2, const float a, const qhandle_t hShader);
#ifdef SP_GAME
void RE_RenderWorldEffects();
void RE_LAGoggles(void);
void RE_Scissor(const float x, const float y, const float w, const float h);
#endif
void RE_BeginFrame(const stereoFrame_t stereoFrame);
void RE_EndFrame(int* frontEndMsec, int* backEndMsec);
void RE_TakeVideoFrame(int width, int height, byte* captureBuffer, byte* encodeBuffer, qboolean motionJpeg);
#ifdef SP_GAME
const void* RB_TakeVideoFrameCmd(const void* data);
qboolean	RE_ProcessDissolve();
qboolean	RE_InitDissolve(qboolean bForceCircularExtroWipe);

long generateHashValue(const char* fname);
void R_LoadImage(const char* shortname, byte** pic, int* width, int* height);
void		RE_InsertModelIntoHash(const char* name, const model_t* mod);
qboolean R_FogParmsMatch(int fog1, int fog2);

/*
Ghoul2 Insert Start
*/

// tr_ghoul2.cpp
void		Create_Matrix(const float* angle, mdxaBone_t* matrix);
#endif

/*
Ghoul2 Insert Start
*/
// tr_ghoul2.cpp
void		Multiply_3x4Matrix(mdxaBone_t* out, const mdxaBone_t* in2, const mdxaBone_t* in);
#ifdef SP_GAME
extern qboolean R_LoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& b_already_cached);
extern qboolean R_LoadMDXA(model_t* mod, void* buffer, const char* mod_name, qboolean& b_already_cached);
/*
Ghoul2 Insert End
*/

// tr_surfacesprites
void RB_DrawSurfaceSprites(shaderStage_t* stage, shaderCommands_t* input);
#else
extern qboolean R_LoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached);
extern qboolean R_LoadMDXA(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached);
void		RE_InsertModelIntoHash(const char* name, const model_t* mod);
/*
Ghoul2 Insert End
*/

#ifdef DEDICATED
#define	MAX_VERTS_ON_DECAL_POLY	10
#define	MAX_DECAL_POLYS			500

using decalPoly_t = struct decalPoly_s
{
	int time;
	int fadetime;
	qhandle_t shader;
	float color[4];
	poly_t poly;
	polyVert_t verts[MAX_VERTS_ON_DECAL_POLY];
};
#else
void R_InitDecals();
void RE_ClearDecals();
void RE_AddDecalToScene(const qhandle_t decalShader, const vec3_t origin, const vec3_t dir, const float orientation, const float red, const float green, const float blue, const float alpha, qboolean alphaFade, const float radius, const qboolean temporary);
void R_AddDecals(void);

// tr_surfacesprites
void RB_DrawSurfaceSprites(shaderStage_t* stage, shaderCommands_t* input);
#endif

extern refimport_t ri;

qboolean ShaderHashTableExists();
#endif
