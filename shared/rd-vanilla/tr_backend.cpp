#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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
#include "q_profile.h"
#endif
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

#include "rd-vanilla/tr_local.h"
#ifdef SP_GAME
#include "tr_common.h"
#elif !defined(DEDICATED)
#include "q_profile.h"
#include "rd-vanilla/tr_WorldEffects.h"
#endif

backEndData_t* backEndData;
backEndState_t	backEnd;

bool tr_stencilled = false;
extern qboolean tr_distortionPrePost; //tr_shadows.cpp
extern void RB_CaptureScreenImage(); //tr_shadows.cpp
extern void RB_DistortionFill(); //tr_shadows.cpp
#ifndef DEDICATED
static void RB_DrawGlowOverlay();
static void RB_BlurGlowTexture();
#endif

// Whether we are currently rendering only glowing objects or not.
bool g_bRenderGlowingObjects = false;

// Whether the current hardware supports dynamic glows/flares.
bool g_bDynamicGlowSupported = false;

#ifdef DEDICATED
extern void R_RotateForViewer(void);
extern void R_SetupFrustum(void);
#else
#ifndef SP_GAME
extern void R_RotateForViewer(void);
extern void R_SetupFrustum(void);
#endif

static constexpr float s_flipMatrix[16] = {
	// convert from our coordinate system (looking down X)
	// to OpenGL's coordinate system (looking down -Z)
	0, 0, -1, 0,
	-1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 0, 1
};

/*
** GL_Bind
*/
void GL_Bind(image_t* image) {
	int texnum = 0;
#ifndef SP_GAME
	image_t* usedImage = image;
#endif

	if (!image) {
		// (a shader whose image did not load, drawn every frame: named once, for developers)
		static const shader_t* null_image_shader;
		// (the console variable is only looked up when the shader changes: this may run on the render thread)
		if (tess.shader != null_image_shader)
		{
			null_image_shader = tess.shader;
			if (ri.Cvar_VariableIntegerValue("developer"))
			{
#ifdef SP_GAME
				ri.Printf(PRINT_WARNING, S_COLOR_YELLOW "GL_Bind: NULL image in shader %s\n", tess.shader ? tess.shader->name : "?");
#else
				ri.Printf(PRINT_ALL, S_COLOR_YELLOW "GL_Bind: NULL image in shader %s\n", tess.shader ? tess.shader->name : "?");
#endif
			}
		}
		texnum = tr.defaultImage->texnum;
#ifndef SP_GAME
		usedImage = tr.defaultImage;
#endif
	}
	else {
		texnum = image->texnum;
	}

	if (r_nobind->integer && tr.dlightImage) {		// performance evaluation option
		texnum = tr.dlightImage->texnum;
#ifndef SP_GAME
		usedImage = tr.dlightImage;
#endif
	}

	if (glState.currenttextures[glState.currenttmu] != texnum) {
#ifdef SP_GAME
		if (image) {
			image->frameUsed = RB_SMP(frameCount, tr.frameCount);
		}
#else
		// use usedImage which is guaranteed non-null
		usedImage->frameUsed = RB_SMP(frameCount, tr.frameCount);
#endif
		glState.currenttextures[glState.currenttmu] = texnum;
		qglBindTexture(GL_TEXTURE_2D, texnum);
	}
}

/*
** GL_SelectTexture
*/
void GL_SelectTexture(const int unit)
{
	if (glState.currenttmu == unit)
	{
		return;
	}

	if (unit == 0)
	{
		qglActiveTextureARB(GL_TEXTURE0_ARB);
		GLimp_LogComment("glActiveTextureARB( GL_TEXTURE0_ARB )\n");
		qglClientActiveTextureARB(GL_TEXTURE0_ARB);
		GLimp_LogComment("glClientActiveTextureARB( GL_TEXTURE0_ARB )\n");
	}
	else if (unit == 1)
	{
		qglActiveTextureARB(GL_TEXTURE1_ARB);
		GLimp_LogComment("glActiveTextureARB( GL_TEXTURE1_ARB )\n");
		qglClientActiveTextureARB(GL_TEXTURE1_ARB);
		GLimp_LogComment("glClientActiveTextureARB( GL_TEXTURE1_ARB )\n");
	}
	else if (unit == 2)
	{
		qglActiveTextureARB(GL_TEXTURE2_ARB);
		GLimp_LogComment("glActiveTextureARB( GL_TEXTURE2_ARB )\n");
		qglClientActiveTextureARB(GL_TEXTURE2_ARB);
		GLimp_LogComment("glClientActiveTextureARB( GL_TEXTURE2_ARB )\n");
	}
	else if (unit == 3)
	{
		qglActiveTextureARB(GL_TEXTURE3_ARB);
		GLimp_LogComment("glActiveTextureARB( GL_TEXTURE3_ARB )\n");
		qglClientActiveTextureARB(GL_TEXTURE3_ARB);
		GLimp_LogComment("glClientActiveTextureARB( GL_TEXTURE3_ARB )\n");
	}
	else {
		Com_Error(ERR_DROP, "GL_SelectTexture: unit = %i", unit);
	}

	glState.currenttmu = unit;
}

/*
** GL_Cull
*/
void GL_Cull(int cullType)
{
	if (glState.faceCulling == cullType) {
		return;
	}
	glState.faceCulling = cullType;
	if (backEnd.projection2D) {	//don't care, we're in 2d when it's always disabled
		return;
	}

	if (cullType == CT_TWO_SIDED)
	{
		qglDisable(GL_CULL_FACE);
	}
	else
	{
		qglEnable(GL_CULL_FACE);

		if (cullType == CT_BACK_SIDED)
		{
			if (backEnd.viewParms.isMirror)
			{
				qglCullFace(GL_FRONT);
			}
			else
			{
				qglCullFace(GL_BACK);
			}
		}
		else
		{
			if (backEnd.viewParms.isMirror)
			{
				qglCullFace(GL_BACK);
			}
			else
			{
				qglCullFace(GL_FRONT);
			}
		}
	}
}

/*
** GL_TexEnv
*/
void GL_TexEnv(const int env)
{
	if (env == glState.texEnv[glState.currenttmu])
	{
		return;
	}

	glState.texEnv[glState.currenttmu] = env;

	switch (env)
	{
	case GL_MODULATE:
		qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		break;
	case GL_REPLACE:
		qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
		break;
	case GL_DECAL:
		qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
		break;
	case GL_ADD:
		qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
		break;
	default:
		Com_Error(ERR_DROP, "GL_TexEnv: invalid env '%d' passed\n", env);
	}
}

/*
** GL_State
**
** This routine is responsible for setting the most commonly changed state
** in Q3.
*/
// SJE: alpha-to-coverage currently switched on (see the end of GL_State)
static bool s_alpha_to_coverage_on = false;

void GL_State(const uint32_t stateBits)
{
	const uint32_t diff = stateBits ^ glState.glStateBits;

	if (!diff)
	{
		return;
	}

	//
	// check depthFunc bits
	//
	if (diff & GLS_DEPTHFUNC_EQUAL)
	{
		if (stateBits & GLS_DEPTHFUNC_EQUAL)
		{
			qglDepthFunc(GL_EQUAL);
		}
		else
		{
			qglDepthFunc(GL_LEQUAL);
		}
	}

	//
	// check blend bits
	//
	if (diff & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS))
	{
		if (stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS))
		{
#ifdef SP_GAME
			GLenum dst_factor = 0;
			GLenum src_factor = 0;
			switch (stateBits & GLS_SRCBLEND_BITS)
			{
			case GLS_SRCBLEND_ZERO:
				src_factor = GL_ZERO;
				break;
			case GLS_SRCBLEND_ONE:
				src_factor = GL_ONE;
				break;
			case GLS_SRCBLEND_DST_COLOR:
				src_factor = GL_DST_COLOR;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
				src_factor = GL_ONE_MINUS_DST_COLOR;
				break;
			case GLS_SRCBLEND_SRC_ALPHA:
				src_factor = GL_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
				src_factor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_DST_ALPHA:
				src_factor = GL_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
				src_factor = GL_ONE_MINUS_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ALPHA_SATURATE:
				src_factor = GL_SRC_ALPHA_SATURATE;
				break;
			default:
				src_factor = GL_ONE;		// to get warning to shut up
#else
			GLenum dstFactor = 0;
			GLenum srcFactor = 0;
			switch (stateBits & GLS_SRCBLEND_BITS)
			{
			case GLS_SRCBLEND_ZERO:
				srcFactor = GL_ZERO;
				break;
			case GLS_SRCBLEND_ONE:
				srcFactor = GL_ONE;
				break;
			case GLS_SRCBLEND_DST_COLOR:
				srcFactor = GL_DST_COLOR;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
				srcFactor = GL_ONE_MINUS_DST_COLOR;
				break;
			case GLS_SRCBLEND_SRC_ALPHA:
				srcFactor = GL_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
				srcFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_DST_ALPHA:
				srcFactor = GL_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
				srcFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ALPHA_SATURATE:
				srcFactor = GL_SRC_ALPHA_SATURATE;
				break;
			default:
				srcFactor = GL_ONE;		// to get warning to shut up
#endif
				Com_Error(ERR_DROP, "GL_State: invalid src blend state bits\n");
			}

			switch (stateBits & GLS_DSTBLEND_BITS)
			{
			case GLS_DSTBLEND_ZERO:
#ifdef SP_GAME
				dst_factor = GL_ZERO;
				break;
			case GLS_DSTBLEND_ONE:
				dst_factor = GL_ONE;
				break;
			case GLS_DSTBLEND_SRC_COLOR:
				dst_factor = GL_SRC_COLOR;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
				dst_factor = GL_ONE_MINUS_SRC_COLOR;
				break;
			case GLS_DSTBLEND_SRC_ALPHA:
				dst_factor = GL_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
				dst_factor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_DST_ALPHA:
				dst_factor = GL_DST_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
				dst_factor = GL_ONE_MINUS_DST_ALPHA;
				break;
			default:
				dst_factor = GL_ONE;		// to get warning to shut up
#else
				dstFactor = GL_ZERO;
				break;
			case GLS_DSTBLEND_ONE:
				dstFactor = GL_ONE;
				break;
			case GLS_DSTBLEND_SRC_COLOR:
				dstFactor = GL_SRC_COLOR;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
				dstFactor = GL_ONE_MINUS_SRC_COLOR;
				break;
			case GLS_DSTBLEND_SRC_ALPHA:
				dstFactor = GL_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
				dstFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_DST_ALPHA:
				dstFactor = GL_DST_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
				dstFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			default:
				dstFactor = GL_ONE;		// to get warning to shut up
#endif
				Com_Error(ERR_DROP, "GL_State: invalid dst blend state bits\n");
			}

			qglEnable(GL_BLEND);
#ifdef SP_GAME
			qglBlendFunc(src_factor, dst_factor);
#else
			qglBlendFunc(srcFactor, dstFactor);
#endif
			}
		else
		{
			qglDisable(GL_BLEND);
		}
		}

	//
	// check depthmask
	//
	if (diff & GLS_DEPTHMASK_TRUE)
	{
		if (stateBits & GLS_DEPTHMASK_TRUE)
		{
			qglDepthMask(GL_TRUE);
		}
		else
		{
			qglDepthMask(GL_FALSE);
		}
	}

	//
	// fill/line mode
	//
	if (diff & GLS_POLYMODE_LINE)
	{
		if (stateBits & GLS_POLYMODE_LINE)
		{
			qglPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		}
		else
		{
			qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}
	}

	//
	// depthtest
	//
	if (diff & GLS_DEPTHTEST_DISABLE)
	{
		if (stateBits & GLS_DEPTHTEST_DISABLE)
		{
			qglDisable(GL_DEPTH_TEST);
		}
		else
		{
			qglEnable(GL_DEPTH_TEST);
		}
	}

	//
	// alpha test
	//
	if (diff & GLS_ATEST_BITS)
	{
		switch (stateBits & GLS_ATEST_BITS)
		{
		case 0:
			qglDisable(GL_ALPHA_TEST);
			break;
		case GLS_ATEST_GT_0:
			qglEnable(GL_ALPHA_TEST);
			qglAlphaFunc(GL_GREATER, 0.0f);
			break;
		case GLS_ATEST_LT_80:
			qglEnable(GL_ALPHA_TEST);
			qglAlphaFunc(GL_LESS, 0.5f);
			break;
		case GLS_ATEST_GE_80:
			qglEnable(GL_ALPHA_TEST);
			qglAlphaFunc(GL_GEQUAL, 0.5f);
			break;
		case GLS_ATEST_GE_C0:
			qglEnable(GL_ALPHA_TEST);
			qglAlphaFunc(GL_GEQUAL, 0.75f);
			break;
		default:
			assert(0);
			break;
		}
	}

	//
	// SJE: alpha-to-coverage (r_ext_alpha_to_coverage). With multisampling on, cut-out textures
	// (alphaFunc GE128 / GE192 on non-blended stages: foliage, fences, grates, hair) get their alpha
	// turned into sample coverage, so their edges are anti-aliased instead of jagged. The alpha test
	// is kept at half its normal value so fully empty texels still cost nothing.
	//
	if (glConfigExt.doAlphaToCoverage && diff & (GLS_ATEST_BITS | GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS))
	{
		const uint32_t atest = stateBits & GLS_ATEST_BITS;
		const bool want = r_ext_alpha_to_coverage->integer && (atest == GLS_ATEST_GE_80 || atest == GLS_ATEST_GE_C0)
			&& !(stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS));

		if (want)
		{
			qglEnable(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB);
			qglAlphaFunc(GL_GEQUAL, atest == GLS_ATEST_GE_80 ? 0.25f : 0.375f);
			s_alpha_to_coverage_on = true;
		}
		else if (s_alpha_to_coverage_on)
		{
			qglDisable(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB);
			if (atest == GLS_ATEST_GE_80)
			{
				qglAlphaFunc(GL_GEQUAL, 0.5f);
			}
			else if (atest == GLS_ATEST_GE_C0)
			{
				qglAlphaFunc(GL_GEQUAL, 0.75f);
			}
			s_alpha_to_coverage_on = false;
		}
	}

	glState.glStateBits = stateBits;
	}

/*
================
RB_Hyperspace

A player has predicted a teleport, but hasn't arrived yet
================
*/
static void RB_Hyperspace(void) {
	if (!backEnd.isHyperspace) {
		// do initialization shit
	}

	const float c = (backEnd.refdef.time & 255) / 255.0f;
	qglClearColor(c, c, c, 1);
	qglClear(GL_COLOR_BUFFER_BIT);

	backEnd.isHyperspace = qtrue;
}

void SetViewportAndScissor(void) {
	qglMatrixMode(GL_PROJECTION);
	qglLoadMatrixf(backEnd.viewParms.projectionMatrix);
	qglMatrixMode(GL_MODELVIEW);

	// set the window clipping
	qglViewport(backEnd.viewParms.viewportX, backEnd.viewParms.viewportY,
		backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
	qglScissor(backEnd.viewParms.viewportX, backEnd.viewParms.viewportY,
		backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
}

/*
=================
RB_BeginDrawingView

Any mirrored or portaled views have already been drawn, so prepare
to actually render the visible surfaces for this view
=================
*/
static void RB_BeginDrawingView(void)
{
	PROFILE_ZONE("View setup + clear");
	int clear_bits = GL_DEPTH_BUFFER_BIT;

	// sync with gl if needed
	if (r_finish->integer == 1 && !glState.finishCalled) {
		qglFinish();
		glState.finishCalled = qtrue;
	}
	if (r_finish->integer == 0) {
		glState.finishCalled = qtrue;
	}

	// we will need to change the projection matrix before drawing
	// 2D images again
	backEnd.projection2D = qfalse;

	//
	// set the modelview matrix for the viewer
	//
	SetViewportAndScissor();

	// ensures that depth writes are enabled for the depth clear
	GL_State(GLS_DEFAULT);

	// clear relevant buffers
	if (r_measureOverdraw->integer || r_shadows->integer == 2 || tr_stencilled)
	{
		clear_bits |= GL_STENCIL_BUFFER_BIT;
		tr_stencilled = false;
	}

	if (RB_SMP(skyboxportal, skyboxportal))
	{
		if (backEnd.refdef.rdflags & RDF_SKYBOXPORTAL)
		{	// portal scene, clear whatever is necessary
			if (r_fastsky->integer || backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
			{	// fastsky: clear color
				// try clearing first with the portal sky fog color, then the world fog color, then finally a default
				clear_bits |= GL_COLOR_BUFFER_BIT;
#ifdef SP_GAME
				if (tr.world && tr.world->globalFog != -1)
				{
					const fog_t* fog = &tr.world->fogs[tr.world->globalFog];
					qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
				}
				else
				{
					qglClearColor(0.3f, 0.3f, 0.3f, 1.0);
				}
#else
				//rwwFIXMEFIXME: Clear with fog color if there is one
				qglClearColor(0.5, 0.5, 0.5, 1.0);
#endif
			}
		}
	}
	else
	{
		if (r_fastsky->integer && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && !g_bRenderGlowingObjects)
		{
#ifdef SP_GAME
			if (tr.world && tr.world->globalFog != -1)
			{
				const fog_t* fog = &tr.world->fogs[tr.world->globalFog];
				qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
			}
			else
			{
				qglClearColor(0.3f, 0.3f, 0.3f, 1);	// FIXME: get color of sky
			}
#endif
			clear_bits |= GL_COLOR_BUFFER_BIT;	// FIXME: only if sky shaders have been used
#ifdef SP_GAME
		}
	}

	if (!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && (r_DynamicGlow->integer && !g_bRenderGlowingObjects))
	{
#else
#ifdef _DEBUG
			qglClearColor(0.8f, 0.7f, 0.4f, 1.0f);	// FIXME: get color of sky
#else
			qglClearColor(0.0f, 0.0f, 0.0f, 1.0f);	// FIXME: get color of sky
#endif
	}
}

	if (RB_SMP(refdef, tr.refdef).rdflags & RDF_AUTOMAP || !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && RB_SMP(dynamicGlow, r_DynamicGlow->integer) && !g_bRenderGlowingObjects)
	{
#endif
		if (tr.world && tr.world->globalFog != -1)
		{ //this is because of a errror in multiple scenes I think, it needs to clear for the second scene but it doesn't normally.
			const fog_t* fog = &tr.world->fogs[tr.world->globalFog];

#ifndef SP_GAME
			clear_bits |= GL_COLOR_BUFFER_BIT;
#endif

			qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
#ifdef SP_GAME
			clear_bits |= GL_COLOR_BUFFER_BIT;
		}
	}
	// r_voidFog: where this view draws nothing - the view distance cut the world off and no sky lies behind - the
	// picture showed the black every frame starts from (the old game showed the smeared last frame there). A map
	// with a global fog clears to its fog colour above. Without one, clear to the colour of the fog the view point
	// stands in: that is what the cut-off world would have faded to. Not for a view that has a mirror / portal
	// picture or a sky portal's picture under it, and not for the mirror view itself.
	if (r_voidFog && r_voidFog->integer && !(clear_bits & GL_COLOR_BUFFER_BIT) && !g_bRenderGlowingObjects
		&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && tr.world && tr.world->globalFog == -1
		&& backEnd.refdef.fogIndex > 0 && backEnd.refdef.fogIndex < tr.world->numfogs
		&& !backEnd.viewParms.is_portal && !backEnd.viewParms.hadPortal
		&& (!RB_SMP(skyboxportal, skyboxportal) || backEnd.refdef.rdflags & RDF_SKYBOXPORTAL))
	{
#else
	}
}
	// r_voidFog (as the SP renderer): where this view draws nothing - the view distance cut the world off and no sky lies
	// behind - the picture showed the black every frame starts from. A map with a global fog clears to its fog colour
	// above. Without one, clear to the colour of the fog the view point stands in: that is what the cut-off world would
	// have faded to. Not for a view that has a mirror / portal picture or a sky portal's picture under it, and not for the
	// mirror view itself. (The SP renderer also walks the BSP nodes beyond its far plane for their sky faces; this one has
	// no far plane in its node walk, so its sky is never dropped by distance.)
	if (r_voidFog && r_voidFog->integer && !(clear_bits & GL_COLOR_BUFFER_BIT) && !g_bRenderGlowingObjects
		&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && tr.world && tr.world->globalFog == -1
		&& backEnd.refdef.fogIndex > 0 && backEnd.refdef.fogIndex < tr.world->numfogs
		&& !backEnd.viewParms.isPortal && !backEnd.viewParms.hadPortal
		&& (!RB_SMP(skyboxportal, skyboxportal) || backEnd.refdef.rdflags & RDF_SKYBOXPORTAL))
	{
#endif
		const fog_t* fog = &tr.world->fogs[backEnd.refdef.fogIndex];

		qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
		clear_bits |= GL_COLOR_BUFFER_BIT;
	}
	// If this pass is to just render the glowing objects, don't clear the depth buffer since
	// we're sharing it with the main scene (since the main scene has already been rendered). -AReis
	if (g_bRenderGlowingObjects)
	{
		clear_bits &= ~GL_DEPTH_BUFFER_BIT;
	}

	if (clear_bits)
	{
		qglClear(clear_bits);
	}

	if (backEnd.refdef.rdflags & RDF_HYPERSPACE)
	{
		RB_Hyperspace();
		return;
	}
	backEnd.isHyperspace = qfalse;

	glState.faceCulling = -1;		// force face culling to set next time

	// we will only draw a sun if there was sky rendered in this view
	backEnd.skyRenderedThisView = qfalse;

	// clip to the plane of the portal
#ifdef SP_GAME
	if (backEnd.viewParms.is_portal) {
#else
	if (backEnd.viewParms.isPortal) {
#endif
		float	plane[4]{};
		double	plane2[4]{};

		plane[0] = backEnd.viewParms.portalPlane.normal[0];
		plane[1] = backEnd.viewParms.portalPlane.normal[1];
		plane[2] = backEnd.viewParms.portalPlane.normal[2];
		plane[3] = backEnd.viewParms.portalPlane.dist;

		plane2[0] = DotProduct(backEnd.viewParms.ori.axis[0], plane);
		plane2[1] = DotProduct(backEnd.viewParms.ori.axis[1], plane);
		plane2[2] = DotProduct(backEnd.viewParms.ori.axis[2], plane);
		plane2[3] = DotProduct(plane, backEnd.viewParms.ori.origin) - plane[3];

		qglLoadMatrixf(s_flipMatrix);
		qglClipPlane(GL_CLIP_PLANE0, plane2);
		qglEnable(GL_CLIP_PLANE0);
	}
	else {
		qglDisable(GL_CLIP_PLANE0);
	}
	}

#ifndef SP_GAME
#endif

//used by RF_DISTORTION
static bool R_WorldCoordToScreenCoordFloat(vec3_t world_coord, float* x, float* y)
{
	vec3_t	local, transformed{};
	vec3_t	vfwd;
	vec3_t	vright;
	vec3_t	vup;

	const int xcenter = glConfig.vidWidth / 2;
	const int ycenter = glConfig.vidHeight / 2;

	VectorCopy(RB_SMP(refdef, tr.refdef).viewaxis[0], vfwd);
	VectorCopy(RB_SMP(refdef, tr.refdef).viewaxis[1], vright);
	VectorCopy(RB_SMP(refdef, tr.refdef).viewaxis[2], vup);

	VectorSubtract(world_coord, RB_SMP(refdef, tr.refdef).vieworg, local);

	transformed[0] = DotProduct(local, vright);
	transformed[1] = DotProduct(local, vup);
	transformed[2] = DotProduct(local, vfwd);

	// Make sure Z is not negative.
	if (transformed[2] < 0.01)
	{
		return false;
	}

	const float xzi = xcenter / transformed[2] * (90.0 / RB_SMP(refdef, tr.refdef).fov_x);
	const float yzi = ycenter / transformed[2] * (90.0 / RB_SMP(refdef, tr.refdef).fov_y);

	*x = xcenter + xzi * transformed[0];
	*y = ycenter - yzi * transformed[1];

	return true;
}

//used by RF_DISTORTION
static bool R_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y)
{
	float	x_f = 0.0f, y_f = 0.0f;
	const bool ret_val = R_WorldCoordToScreenCoordFloat(world_coord, &x_f, &y_f);
	*x = static_cast<int>(x_f);
	*y = static_cast<int>(y_f);
	return ret_val;
}

/*
==================
RB_RenderDrawSurfList
==================
*/
//number of possible surfs we can postrender.
//note that postrenders lack much of the optimization that the standard sort-render crap does,
//so it's slower.
#ifdef SP_GAME
#define MAX_POST_RENDERS	128

using postRender_t = struct
{
	int			fogNum;
	int			entNum;
	int			dlighted;
	int			depthRange;
	drawSurf_t* draw_surf;
	shader_t* shader;
#else
constexpr auto MAX_POST_RENDERS = 128;

using postRender_t = struct postRender_s {
	int			fogNum;
	int			entNum;
	int			dlighted;
	int			depthRange;
	drawSurf_t* drawSurf;
	shader_t* shader;
	qboolean	eValid;
#endif
};

static postRender_t g_postRenders[MAX_POST_RENDERS];
static int g_numPostRenders = 0;

static void RB_RenderDrawSurfList(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	shader_t* shader = nullptr;
	int				fogNum = 0;
	int				entityNum = 0;
	int				dlighted = 0;
	int				i = 0;
	drawSurf_t* draw_surf = nullptr;
	postRender_t* p_render = nullptr;
	bool			did_shadow_pass = false;

	if (g_bRenderGlowingObjects)
	{ //only shadow on initial passes
		did_shadow_pass = true;
	}

	// save original time for entity shader offsets
	const float original_time = backEnd.refdef.floatTime;

	// clear the z buffer, set the modelview, etc
	RB_BeginDrawingView();

	// draw everything
	int old_entity_num = -1;
	backEnd.currentEntity = &tr.worldEntity;
	shader_t* old_shader = nullptr;
	int old_fog_num = -1;
	int old_depth_range = qfalse;
	int old_dlighted = qfalse;
#ifdef SP_GAME
	auto old_sort = static_cast<unsigned>(-1);
#else
	unsigned int old_sort = static_cast<unsigned>(-1);
#endif
	int depth_range = qfalse;

	backEnd.pc.c_surfaces += numDrawSurfs;

	for (i = 0, draw_surf = drawSurfs; i < numDrawSurfs; i++, draw_surf++) {
		if (draw_surf->sort == old_sort) {
			// fast path, same as previous sort
			rb_surfaceTable[*draw_surf->surface](draw_surf->surface);
			continue;
		}
		R_DecomposeSort(draw_surf->sort, &entityNum, &shader, &fogNum, &dlighted);

		// If we're rendering glowing objects, but this shader has no stages with glow, skip it!
		if (g_bRenderGlowingObjects && !shader->hasGlow)
		{
			shader = old_shader;
			entityNum = old_entity_num;
			fogNum = old_fog_num;
			dlighted = old_dlighted;
			continue;
		}

		old_sort = draw_surf->sort;

		//
		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from seperate
		// entities merged into a single batch, like smoke and blood puff sprites
		if (entityNum != REFENTITYNUM_WORLD &&
			g_numPostRenders < MAX_POST_RENDERS)
		{
			if (backEnd.refdef.entities[entityNum].e.renderfx & RF_DISTORTION ||
#ifdef SP_GAME
				backEnd.refdef.entities[entityNum].e.renderfx & RF_FORCE_ENT_ALPHA)
			{ //must render last
#else
				backEnd.refdef.entities[entityNum].e.renderfx& RF_FORCEPOST ||
				backEnd.refdef.entities[entityNum].e.renderfx & RF_FORCE_ENT_ALPHA)
			{ //must render last
#endif
				const trRefEntity_t* cur_ent = &backEnd.refdef.entities[entityNum];
				p_render = &g_postRenders[g_numPostRenders];

				g_numPostRenders++;

				depth_range = 0;
				//figure this stuff out now and store it
				if (cur_ent->e.renderfx & RF_NODEPTH)
				{
					depth_range = 2;
				}
				else if (cur_ent->e.renderfx & RF_DEPTHHACK)
				{
					depth_range = 1;
				}
				p_render->depthRange = depth_range;

				//It is not necessary to update the old* values because
				//we are not updating now with the current values.
				depth_range = old_depth_range;

				//store off the ent num
				p_render->entNum = entityNum;

				//remember the other values necessary for rendering this surf
#ifdef SP_GAME
				p_render->draw_surf = draw_surf;
#else
				p_render->drawSurf = draw_surf;
#endif
				p_render->dlighted = dlighted;
				p_render->fogNum = fogNum;
				p_render->shader = shader;
#ifndef SP_GAME
				p_render->eValid = qtrue;
#endif

				//assure the info is back to the last set state
				shader = old_shader;
				entityNum = old_entity_num;
				fogNum = old_fog_num;
				dlighted = old_dlighted;

#ifdef SP_GAME
				old_sort = static_cast<unsigned>(-1); //invalidate this thing, cause we may want to postrender more surfs of the same sort
#else
				old_sort = -20; //invalidate this thing, cause we may want to postrender more surfs of the same sort
#endif

				//continue without bothering to begin a draw surf
				continue;
			}
			}

		if (shader != old_shader || fogNum != old_fog_num || dlighted != old_dlighted
			|| entityNum != old_entity_num && !shader->entityMergable)
		{
			if (old_shader != nullptr) {
				RB_EndSurface();

				if (!did_shadow_pass && shader && shader->sort > SS_BANNER)
				{
					RB_ShadowFinish();
					did_shadow_pass = true;
				}
			}
			RB_BeginSurface(shader, fogNum);
			old_shader = shader;
			old_fog_num = fogNum;
			old_dlighted = dlighted;
		}

		//
		// change the modelview matrix if needed
		//
		if (entityNum != old_entity_num) {
#ifdef SP_GAME
			depth_range = qfalse;
#else
			depth_range = 0;
#endif

			if (entityNum != REFENTITYNUM_WORLD) {
				backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
				backEnd.refdef.floatTime = original_time - backEnd.currentEntity->e.shaderTime;
#ifndef SP_GAME
				// we have to reset the shaderTime as well otherwise image animations start
				// from the wrong frame
				tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;
#endif

				// set up the transformation matrix
				R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.ori);

				// set up the dynamic lighting if needed
				if (backEnd.currentEntity->needDlights) {
					R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.ori);
				}

				if (backEnd.currentEntity->e.renderfx & RF_NODEPTH) {
					// No depth at all, very rare but some things for seeing through walls
					depth_range = 2;
				}
				else if (backEnd.currentEntity->e.renderfx & RF_DEPTHHACK) {
					// hack the depth range to prevent view model from poking into walls
#ifdef SP_GAME
					depth_range = qtrue;
#else
					depth_range = 1;
#endif
				}
			}
			else {
				backEnd.currentEntity = &tr.worldEntity;
				backEnd.refdef.floatTime = original_time;
				backEnd.ori = backEnd.viewParms.world;
#ifndef SP_GAME
				// we have to reset the shaderTime as well otherwise image animations on
				// the world (like water) continue with the wrong frame
				tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;
#endif
				R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.ori);
			}

#ifdef SP_GAME
			qglLoadMatrixf(backEnd.ori.model_matrix);
#else
			qglLoadMatrixf(backEnd.ori.modelMatrix);
#endif

			//
			// change depthrange if needed
			//
			if (old_depth_range != depth_range) {
				switch (depth_range) {
				default:
				case 0:
					qglDepthRange(0, 1);
					break;

				case 1:
					qglDepthRange(0, .3);
					break;

				case 2:
					qglDepthRange(0, 0);
					break;
				}

				old_depth_range = depth_range;
			}

			old_entity_num = entityNum;
		}

		// add the triangles for this surface
		rb_surfaceTable[*draw_surf->surface](draw_surf->surface);
		}

#ifndef SP_GAME
	backEnd.refdef.floatTime = original_time;
#endif

	// draw the contents of the last shader batch
	if (old_shader != nullptr) {
		RB_EndSurface();
	}

#ifndef SP_GAME
#endif

	if (tr_stencilled && tr_distortionPrePost)
	{ //ok, cap it now
		RB_CaptureScreenImage();
		RB_DistortionFill();
	}

	//render distortion surfs (or anything else that needs to be post-rendered)
	if (g_numPostRenders > 0)
	{
		int last_post_ent = -1;

		while (g_numPostRenders > 0)
		{
			g_numPostRenders--;
			p_render = &g_postRenders[g_numPostRenders];

			RB_BeginSurface(p_render->shader, p_render->fogNum);
#ifndef SP_GAME
			{ //ent
#endif

				backEnd.currentEntity = &backEnd.refdef.entities[p_render->entNum];

				backEnd.refdef.floatTime = original_time - backEnd.currentEntity->e.shaderTime;
#ifndef SP_GAME
				// we have to reset the shaderTime as well otherwise image animations start
				// from the wrong frame
				tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;
#endif

				// set up the transformation matrix
				R_RotateForEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.ori);

				// set up the dynamic lighting if needed
				if (backEnd.currentEntity->needDlights)
				{
					R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.ori);
				}

#ifdef SP_GAME
				qglLoadMatrixf(backEnd.ori.model_matrix);
#else
			}

			qglLoadMatrixf(backEnd.ori.modelMatrix);
#endif

			depth_range = p_render->depthRange;
			switch (depth_range)
			{
			default:
			case 0:
				qglDepthRange(0, 1);
				break;

			case 1:
				qglDepthRange(0, .3);
				break;

			case 2:
				qglDepthRange(0, 0);
				break;
			}

#ifdef SP_GAME
			if (backEnd.currentEntity->e.renderfx & RF_DISTORTION &&
				last_post_ent != p_render->entNum)
			{ //do the capture now, we only need to do it once per ent
				int x = 0, y = 0;
				const int rad = backEnd.currentEntity->e.radius;
				//We are going to just bind this, and then the CopyTexImage is going to
				//stomp over this texture num in texture memory.
				GL_Bind(tr.screenImage);

				if (R_WorldCoordToScreenCoord(backEnd.currentEntity->e.origin, &x, &y))
				{
#else
			if (!p_render->eValid)
			{
			}
			else if (backEnd.refdef.entities[p_render->entNum].e.renderfx & RF_DISTORTION &&
				last_post_ent != p_render->entNum)
			{ //do the capture now, we only need to do it once per ent
				int x = 0, y = 0;
				int rad = 0;
				bool r = false;
				//We are going to just bind this, and then the CopyTexImage is going to
				//stomp over this texture num in texture memory.
				GL_Bind(tr.screenImage);

				r = R_WorldCoordToScreenCoord(backEnd.currentEntity->e.origin, &x, &y);
				rad = backEnd.currentEntity->e.radius;

				if (r)
				{
#endif
					int c_x = glConfig.vidWidth - x - rad / 2;
					int c_y = glConfig.vidHeight - y - rad / 2;

					if (c_x + rad > glConfig.vidWidth)
					{ //would it go off screen?
						c_x = glConfig.vidWidth - rad;
					}
					else if (c_x < 0)
					{ //cap it off at 0
						c_x = 0;
					}

					if (c_y + rad > glConfig.vidHeight)
					{ //would it go off screen?
						c_y = glConfig.vidHeight - rad;
					}
					else if (c_y < 0)
					{ //cap it off at 0
						c_y = 0;
					}

					//now copy a portion of the screen to this texture
					qglCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16, c_x, c_y, rad, rad, 0);

					last_post_ent = p_render->entNum;
				}
			}

#ifdef SP_GAME
			rb_surfaceTable[*p_render->draw_surf->surface](p_render->draw_surf->surface);
			RB_EndSurface();
				}
			}

	// go back to the world modelview matrix
	qglLoadMatrixf(backEnd.viewParms.world.model_matrix);
#else
			rb_surfaceTable[*p_render->drawSurf->surface](p_render->drawSurf->surface);
			RB_EndSurface();
		}
	}

	// go back to the world modelview matrix
	qglLoadMatrixf(backEnd.viewParms.world.modelMatrix);
#endif
	if (depth_range) {
		qglDepthRange(0, 1);
	}

	if (tr_stencilled && !tr_distortionPrePost)
	{ //draw in the stencil buffer's cutout
		RB_DistortionFill();
	}
	if (!did_shadow_pass)
	{
		// darken down any stencil shadows
		RB_ShadowFinish();
#ifndef SP_GAME
		did_shadow_pass = true;
#endif
	}

	// add light flares on lights that aren't obscured
	//	RB_RenderFlares();
	}

/*
============================================================================

RENDER BACK END FUNCTIONS

============================================================================
*/

/*
================
RB_SetGL2D

================
*/
void	RB_SetGL2D(void) {
	backEnd.projection2D = qtrue;

	// set 2D virtual screen size
	qglViewport(0, 0, glConfig.vidWidth, glConfig.vidHeight);
	qglScissor(0, 0, glConfig.vidWidth, glConfig.vidHeight);
	qglMatrixMode(GL_PROJECTION);
	qglLoadIdentity();
	qglOrtho(0, 640, 480, 0, 0, 1);
	qglMatrixMode(GL_MODELVIEW);
	qglLoadIdentity();

	GL_State(GLS_DEPTHTEST_DISABLE |
		GLS_SRCBLEND_SRC_ALPHA |
		GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);

	qglDisable(GL_CULL_FACE);
	qglDisable(GL_CLIP_PLANE0);

	// set time for 2D shaders
#ifdef SP_GAME
	backEnd.refdef.time = ri.Milliseconds();
#else
	backEnd.refdef.time = ri.Milliseconds() * RB_SMP(timescale, ri.Cvar_VariableValue("timescale"));
#endif
	backEnd.refdef.floatTime = backEnd.refdef.time * 0.001f;
}

#ifndef SP_GAME
/*
=============
RE_StretchRaw

FIXME: not exactly backend
Stretches a raw 32 bit power of 2 bitmap image over the given screen rectangle.
Used for cinematics.
=============
*/
void RE_StretchRaw(const int x, const int y, const int w, const int h, const int cols, const int rows, const byte * data, const int client, const qboolean dirty)
{
	int end = 0;

	if (!tr.registered) {
		return;
	}
	R_IssuePendingRenderCommands();

	if (tess.numIndexes) {
		RB_EndSurface();
	}

	// we definately want to sync every frame for the cinematics
	qglFinish();

	int start = end = 0;
	if (r_speeds->integer) {
		start = ri.Milliseconds() * ri.Cvar_VariableValue("timescale");
	}

	// make sure rows and cols are powers of 2
	if (cols & cols - 1 || rows & rows - 1)
	{
		Com_Error(ERR_DROP, "Draw_StretchRaw: size not a power of 2: %i by %i", cols, rows);
	}

	GL_Bind(tr.scratchImage[client]);

	// if the scratchImage isn't in the format we want, specify it as a new texture
	if (cols != tr.scratchImage[client]->width || rows != tr.scratchImage[client]->height) {
		tr.scratchImage[client]->width = cols;
		tr.scratchImage[client]->height = rows;
		qglTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, cols, rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glConfig.clampToEdgeAvailable ? GL_CLAMP_TO_EDGE : GL_CLAMP);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glConfig.clampToEdgeAvailable ? GL_CLAMP_TO_EDGE : GL_CLAMP);
	}
	else {
		if (dirty) {
			// otherwise, just subimage upload it so that drivers can tell we are going to be changing
			// it and don't try and do a texture compression
			qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cols, rows, GL_RGBA, GL_UNSIGNED_BYTE, data);
		}
	}

	if (r_speeds->integer) {
		end = ri.Milliseconds() * ri.Cvar_VariableValue("timescale");
		ri.Printf(PRINT_ALL, "qglTexSubImage2D %i, %i: %i msec\n", cols, rows, end - start);
	}

	RB_SetGL2D();

	qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);

	qglBegin(GL_QUADS);
	qglTexCoord2f(0.5f / cols, 0.5f / rows);
	qglVertex2f(x, y);
	qglTexCoord2f((cols - 0.5f) / cols, 0.5f / rows);
	qglVertex2f(x + w, y);
	qglTexCoord2f((cols - 0.5f) / cols, (rows - 0.5f) / rows);
	qglVertex2f(x + w, y + h);
	qglTexCoord2f(0.5f / cols, (rows - 0.5f) / rows);
	qglVertex2f(x, y + h);
	qglEnd();
}

void RE_UploadCinematic(const int cols, const int rows, const byte * data, const int client, const qboolean dirty)
{
	R_SyncRenderThread();	// r_smp: GL here on the main thread

	GL_Bind(tr.scratchImage[client]);

	// if the scratchImage isn't in the format we want, specify it as a new texture
	if (cols != tr.scratchImage[client]->width || rows != tr.scratchImage[client]->height) {
		// Note: q3 has the commented sections being uploaded width/height
		tr.scratchImage[client]->width = /*tr.scratchImage[client]->width =*/ cols;
		tr.scratchImage[client]->height = /*tr.scratchImage[client]->height =*/ rows;
		qglTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, cols, rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glConfig.clampToEdgeAvailable ? GL_CLAMP_TO_EDGE : GL_CLAMP);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glConfig.clampToEdgeAvailable ? GL_CLAMP_TO_EDGE : GL_CLAMP);
	}
	else {
		if (dirty) {
			// otherwise, just subimage upload it so that drivers can tell we are going to be changing
			// it and don't try and do a texture compression
			qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cols, rows, GL_RGBA, GL_UNSIGNED_BYTE, data);
		}
	}
}
#endif

/*
=============
RB_SetColor

=============
*/
static const void* RB_SetColor(const void* data) {
	const auto cmd = static_cast<const setColorCommand_t*>(data);

	backEnd.color2D[0] = cmd->color[0] * 255;
	backEnd.color2D[1] = cmd->color[1] * 255;
	backEnd.color2D[2] = cmd->color[2] * 255;
	backEnd.color2D[3] = cmd->color[3] * 255;
	// the dynamic HUD fade is applied when a 2D batch is drawn (RB_HudFadeStage), so quads with a different fade
	// must not share a batch (it only changes when cgame starts and ends the HUD, so this flushes twice a frame at most)
	if (cmd->hudFade != backEnd.hudFade2D && tess.numIndexes)
	{
		RB_EndSurface();
	}
	backEnd.hudFade2D = cmd->hudFade;

	return cmd + 1;
}

/*
=============
RB_StretchPic
=============
*/
static const void* RB_StretchPic(const void* data)
{
	const auto cmd = static_cast<const stretchPicCommand_t*>(data);

	if (!backEnd.projection2D) {
		RB_SetGL2D();
	}

	shader_t* shader = cmd->shader;
	if (shader != tess.shader) {
		if (tess.numIndexes) {
			RB_EndSurface();
		}
		backEnd.currentEntity = &backEnd.entity2D;
		RB_BeginSurface(shader, 0);
	}

	RB_CHECKOVERFLOW(4, 6);
	const int numVerts = tess.numVertexes;
	const int numIndexes = tess.numIndexes;

	tess.numVertexes += 4;
	tess.numIndexes += 6;

	tess.indexes[numIndexes] = numVerts + 3;
	tess.indexes[numIndexes + 1] = numVerts + 0;
	tess.indexes[numIndexes + 2] = numVerts + 2;
	tess.indexes[numIndexes + 3] = numVerts + 2;
	tess.indexes[numIndexes + 4] = numVerts + 0;
	tess.indexes[numIndexes + 5] = numVerts + 1;

	const byteAlias_t* ba_source = reinterpret_cast<byteAlias_t*>(&backEnd.color2D);
	auto ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 0]); ba_dest->ui = ba_source->ui;
	ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 1]); ba_dest->ui = ba_source->ui;
	ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 2]); ba_dest->ui = ba_source->ui;
	ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 3]); ba_dest->ui = ba_source->ui;

	tess.xyz[numVerts][0] = cmd->x;
	tess.xyz[numVerts][1] = cmd->y;
	tess.xyz[numVerts][2] = 0;

	tess.texCoords[numVerts][0][0] = cmd->s1;
	tess.texCoords[numVerts][0][1] = cmd->t1;

	tess.xyz[numVerts + 1][0] = cmd->x + cmd->w;
	tess.xyz[numVerts + 1][1] = cmd->y;
	tess.xyz[numVerts + 1][2] = 0;

	tess.texCoords[numVerts + 1][0][0] = cmd->s2;
	tess.texCoords[numVerts + 1][0][1] = cmd->t1;

	tess.xyz[numVerts + 2][0] = cmd->x + cmd->w;
	tess.xyz[numVerts + 2][1] = cmd->y + cmd->h;
	tess.xyz[numVerts + 2][2] = 0;

	tess.texCoords[numVerts + 2][0][0] = cmd->s2;
	tess.texCoords[numVerts + 2][0][1] = cmd->t2;

	tess.xyz[numVerts + 3][0] = cmd->x;
	tess.xyz[numVerts + 3][1] = cmd->y + cmd->h;
	tess.xyz[numVerts + 3][2] = 0;

	tess.texCoords[numVerts + 3][0][0] = cmd->s1;
	tess.texCoords[numVerts + 3][0][1] = cmd->t2;

	return cmd + 1;
}

/*
=============
RB_RotatePic
=============
*/
static const void* RB_RotatePic(const void* data)
{
	const auto cmd = static_cast<const rotatePicCommand_t*>(data);

#ifndef SP_GAME
	shader_t* shader = cmd->shader;
	const image_t* image = &shader->stages[0].bundle[0].image[0];

	if (image) {
#endif

		if (!backEnd.projection2D) {
			RB_SetGL2D();
		}

#ifdef SP_GAME
		shader_t* shader = cmd->shader;
#else
		shader = cmd->shader;
#endif
		if (shader != tess.shader) {
			if (tess.numIndexes) {
				RB_EndSurface();
			}
			backEnd.currentEntity = &backEnd.entity2D;
			RB_BeginSurface(shader, 0);
		}

		RB_CHECKOVERFLOW(4, 6);
		const int numVerts = tess.numVertexes;
		const int numIndexes = tess.numIndexes;

		const float angle = DEG2RAD(cmd->a);
		const float s = sinf(angle);
		const float c = cosf(angle);

		const matrix3_t m = {
			{ c, s, 0.0f },
			{ -s, c, 0.0f },
			{ cmd->x + cmd->w, cmd->y, 1.0f }
		};

		tess.numVertexes += 4;
		tess.numIndexes += 6;

		tess.indexes[numIndexes] = numVerts + 3;
		tess.indexes[numIndexes + 1] = numVerts + 0;
		tess.indexes[numIndexes + 2] = numVerts + 2;
		tess.indexes[numIndexes + 3] = numVerts + 2;
		tess.indexes[numIndexes + 4] = numVerts + 0;
		tess.indexes[numIndexes + 5] = numVerts + 1;

		const byteAlias_t* ba_source = reinterpret_cast<byteAlias_t*>(&backEnd.color2D);
		auto ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 0]); ba_dest->ui = ba_source->ui;
		ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 1]); ba_dest->ui = ba_source->ui;
		ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 2]); ba_dest->ui = ba_source->ui;
		ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 3]); ba_dest->ui = ba_source->ui;

		tess.xyz[numVerts][0] = m[0][0] * -cmd->w + m[2][0];
		tess.xyz[numVerts][1] = m[0][1] * -cmd->w + m[2][1];
		tess.xyz[numVerts][2] = 0;

		tess.texCoords[numVerts][0][0] = cmd->s1;
		tess.texCoords[numVerts][0][1] = cmd->t1;

		tess.xyz[numVerts + 1][0] = m[2][0];
		tess.xyz[numVerts + 1][1] = m[2][1];
		tess.xyz[numVerts + 1][2] = 0;

		tess.texCoords[numVerts + 1][0][0] = cmd->s2;
		tess.texCoords[numVerts + 1][0][1] = cmd->t1;

		tess.xyz[numVerts + 2][0] = m[1][0] * cmd->h + m[2][0];
		tess.xyz[numVerts + 2][1] = m[1][1] * cmd->h + m[2][1];
		tess.xyz[numVerts + 2][2] = 0;

		tess.texCoords[numVerts + 2][0][0] = cmd->s2;
		tess.texCoords[numVerts + 2][0][1] = cmd->t2;

		tess.xyz[numVerts + 3][0] = m[0][0] * -cmd->w + m[1][0] * cmd->h + m[2][0];
		tess.xyz[numVerts + 3][1] = m[0][1] * -cmd->w + m[1][1] * cmd->h + m[2][1];
		tess.xyz[numVerts + 3][2] = 0;

		tess.texCoords[numVerts + 3][0][0] = cmd->s1;
		tess.texCoords[numVerts + 3][0][1] = cmd->t2;

#ifndef SP_GAME
		return cmd + 1;
	}
#endif

	return cmd + 1;
}

/*
=============
RB_RotatePic2
=============
*/
static const void* RB_RotatePic2(const void* data)
{
	const auto cmd = static_cast<const rotatePicCommand_t*>(data);

	shader_t* shader = cmd->shader;

	// FIXME is this needed
	if (shader->numUnfoggedPasses)
	{
#ifndef SP_GAME
		const image_t* image = &shader->stages[0].bundle[0].image[0];

		if (image)
		{
#endif
			if (!backEnd.projection2D) {
				RB_SetGL2D();
			}

			shader = cmd->shader;
			if (shader != tess.shader) {
				if (tess.numIndexes) {
					RB_EndSurface();
				}
				backEnd.currentEntity = &backEnd.entity2D;
				RB_BeginSurface(shader, 0);
			}

			RB_CHECKOVERFLOW(4, 6);
			const int numVerts = tess.numVertexes;
			const int numIndexes = tess.numIndexes;

			const float angle = DEG2RAD(cmd->a);
			const float s = sinf(angle);
			const float c = cosf(angle);

			const matrix3_t m = {
				{ c, s, 0.0f },
				{ -s, c, 0.0f },
				{ cmd->x, cmd->y, 1.0f }
			};

			tess.numVertexes += 4;
			tess.numIndexes += 6;

			tess.indexes[numIndexes] = numVerts + 3;
			tess.indexes[numIndexes + 1] = numVerts + 0;
			tess.indexes[numIndexes + 2] = numVerts + 2;
			tess.indexes[numIndexes + 3] = numVerts + 2;
			tess.indexes[numIndexes + 4] = numVerts + 0;
			tess.indexes[numIndexes + 5] = numVerts + 1;

			const byteAlias_t* ba_source = reinterpret_cast<byteAlias_t*>(&backEnd.color2D);
			auto ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 0]); ba_dest->ui = ba_source->ui;
			ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 1]); ba_dest->ui = ba_source->ui;
			ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 2]); ba_dest->ui = ba_source->ui;
			ba_dest = reinterpret_cast<byteAlias_t*>(&tess.vertexColors[numVerts + 3]); ba_dest->ui = ba_source->ui;

			tess.xyz[numVerts][0] = m[0][0] * (-cmd->w * 0.5f) + m[1][0] * (-cmd->h * 0.5f) + m[2][0];
			tess.xyz[numVerts][1] = m[0][1] * (-cmd->w * 0.5f) + m[1][1] * (-cmd->h * 0.5f) + m[2][1];
			tess.xyz[numVerts][2] = 0;

			tess.texCoords[numVerts][0][0] = cmd->s1;
			tess.texCoords[numVerts][0][1] = cmd->t1;

			tess.xyz[numVerts + 1][0] = m[0][0] * (cmd->w * 0.5f) + m[1][0] * (-cmd->h * 0.5f) + m[2][0];
			tess.xyz[numVerts + 1][1] = m[0][1] * (cmd->w * 0.5f) + m[1][1] * (-cmd->h * 0.5f) + m[2][1];
			tess.xyz[numVerts + 1][2] = 0;

			tess.texCoords[numVerts + 1][0][0] = cmd->s2;
			tess.texCoords[numVerts + 1][0][1] = cmd->t1;

			tess.xyz[numVerts + 2][0] = m[0][0] * (cmd->w * 0.5f) + m[1][0] * (cmd->h * 0.5f) + m[2][0];
			tess.xyz[numVerts + 2][1] = m[0][1] * (cmd->w * 0.5f) + m[1][1] * (cmd->h * 0.5f) + m[2][1];
			tess.xyz[numVerts + 2][2] = 0;

			tess.texCoords[numVerts + 2][0][0] = cmd->s2;
			tess.texCoords[numVerts + 2][0][1] = cmd->t2;

			tess.xyz[numVerts + 3][0] = m[0][0] * (-cmd->w * 0.5f) + m[1][0] * (cmd->h * 0.5f) + m[2][0];
			tess.xyz[numVerts + 3][1] = m[0][1] * (-cmd->w * 0.5f) + m[1][1] * (cmd->h * 0.5f) + m[2][1];
			tess.xyz[numVerts + 3][2] = 0;

			tess.texCoords[numVerts + 3][0][0] = cmd->s1;
			tess.texCoords[numVerts + 3][0][1] = cmd->t2;

#ifdef SP_GAME
		}

		return cmd + 1;
	}

	/*
	=============
	RB_ScissorPic
	=============
	*/
	static const void* RB_Scissor(const void* data)
	{
		const auto cmd = static_cast<const scissorCommand_t*>(data);

		if (!backEnd.projection2D)
		{
			RB_SetGL2D();
		}

		if (cmd->x >= 0)
		{
			qglScissor(cmd->x, glConfig.vidHeight - cmd->y - cmd->h, cmd->w, cmd->h);
		}
		else
		{
			qglScissor(0, 0, glConfig.vidWidth, glConfig.vidHeight);
		}

		return cmd + 1;
	}
#else
			return cmd + 1;
}
}

	return cmd + 1;
}
#endif

// SJE: bloom (r_dynamicGlowBloom 0-2, r_dynamicGlowBloomThreshold). The bright part of the normal scene is
// added into the glow buffer, so the existing glow blur and overlay spread it over the screen.
// Costs one extra full-screen quad; with r_dynamicglow 0 it runs the glow path for bloom alone.
static bool RB_BloomActive()
{
	return glConfigExt.doBloomWithShaders && tr.bloomPShader && r_dynamicGlowBloom->value > 0.0f;
}

static void RB_BloomBrightPass(const int src_x, const int src_y)
{
	PROFILE_ZONE("Bloom bright pass");
	const int w = backEnd.viewParms.viewportWidth;
	const int h = backEnd.viewParms.viewportHeight;

	float threshold = r_dynamicGlowBloomThreshold->value;
	if (threshold < 0.0f)
	{
		threshold = 0.0f;
	}
	else if (threshold > 0.95f)
	{
		threshold = 0.95f;
	}

	qglDisable(GL_CLIP_PLANE0);
	GL_Cull(CT_TWO_SIDED);
	GL_State(GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE | GLS_DEPTHTEST_DISABLE);

	qglMatrixMode(GL_PROJECTION);
	qglPushMatrix();
	qglLoadIdentity();
	qglOrtho(0, w, h, 0, -1, 1);
	qglMatrixMode(GL_MODELVIEW);
	qglPushMatrix();
	qglLoadIdentity();

	GL_SelectTexture(0);
	qglDisable(GL_TEXTURE_2D);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.sceneImage);

	qglEnable(GL_FRAGMENT_PROGRAM_ARB);
	qglBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, tr.bloomPShader);
	qglProgramEnvParameter4fARB(GL_FRAGMENT_PROGRAM_ARB, 1, threshold, r_dynamicGlowBloom->value, 1.0f / (1.0f - threshold), 0.0f);

	qglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	qglBegin(GL_QUADS);
	qglTexCoord2f(static_cast<float>(src_x), static_cast<float>(src_y + h));
	qglVertex2f(0.0f, 0.0f);
	qglTexCoord2f(static_cast<float>(src_x), static_cast<float>(src_y));
	qglVertex2f(0.0f, static_cast<float>(h));
	qglTexCoord2f(static_cast<float>(src_x + w), static_cast<float>(src_y));
	qglVertex2f(static_cast<float>(w), static_cast<float>(h));
	qglTexCoord2f(static_cast<float>(src_x + w), static_cast<float>(src_y + h));
	qglVertex2f(static_cast<float>(w), 0.0f);
	qglEnd();

	qglDisable(GL_FRAGMENT_PROGRAM_ARB);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);
	qglEnable(GL_TEXTURE_2D);

	qglMatrixMode(GL_PROJECTION);
	qglPopMatrix();
	qglMatrixMode(GL_MODELVIEW);
	qglPopMatrix();
}

/*
=============
RB_DrawSurfs

=============
*/
void RB_SliceGlowReset(); // tr_ghoul2.cpp
static const void* RB_DrawSurfs(const void* data)
{
	// finish any 2D drawing if needed
	if (tess.numIndexes) {
		RB_EndSurface();
	}

	const auto cmd = static_cast<const drawSurfsCommand_t*>(data);

	backEnd.refdef = cmd->refdef;
	backEnd.viewParms = cmd->viewParms;

	// SJE r_saberSliceFast 4: what the main pass keeps for the glow pass is this view's (tr_ghoul2.cpp)
	RB_SliceGlowReset();

	// skin every ghoul2 model, and simulate its cloth, on the job workers first (r_threads)
	RB_G2PrepareDrawSurfs(cmd->drawSurfs, cmd->numDrawSurfs);

	{
		PROFILE_ZONE("Draw surfs: main pass");
		RB_RenderDrawSurfList(cmd->drawSurfs, cmd->numDrawSurfs);
	}

	// Dynamic Glow/Flares:
	/*
		The basic idea is to render the glowing parts of the scene to an offscreen buffer, then take
		that buffer and blur it. After it is sufficiently blurred, re-apply that image back to
		the normal screen using a additive blending. To blur the scene I use a vertex program to supply
		four texture coordinate offsets that allow 'peeking' into adjacent pixels. In the register
		combiner (pixel shader), I combine the adjacent pixels using a weighting factor. - Aurelio
	*/

	// Render dynamic glowing/flaring objects.
#ifdef SP_GAME
	if (!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && g_bDynamicGlowSupported && (r_DynamicGlow->integer || RB_BloomActive()))
	{
#else
	if (!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && g_bDynamicGlowSupported && (RB_SMP(dynamicGlow, r_DynamicGlow->integer) || RB_BloomActive()))
	{
#endif
		// Copy the normal scene to texture.
		qglDisable(GL_TEXTURE_2D);
		qglEnable(GL_TEXTURE_RECTANGLE_ARB);
		qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.sceneImage);
#ifdef SP_GAME
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, backEnd.viewParms.viewportX, backEnd.viewParms.viewportY, backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
#else
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, 0, 0, glConfig.vidWidth, glConfig.vidHeight);
#endif
		qglDisable(GL_TEXTURE_RECTANGLE_ARB);
		qglEnable(GL_TEXTURE_2D);

		// Just clear colors, but leave the depth buffer intact so we can 'share' it.
		qglClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		qglClear(GL_COLOR_BUFFER_BIT);

		// Render the glowing objects.
		g_bRenderGlowingObjects = true;

#ifdef SP_GAME
		if (r_DynamicGlow->integer && r_Dynamic_AMD_Fix->integer == 0) // SJE: bloom alone skips the glow objects
		{
#else
		if (RB_SMP(dynamicGlow, r_DynamicGlow->integer)) // SJE: bloom alone skips the glow objects
		{
#endif
			PROFILE_ZONE("Draw surfs: glow pass");
			RB_RenderDrawSurfList(cmd->drawSurfs, cmd->numDrawSurfs);
		}

		g_bRenderGlowingObjects = false;

		// SJE: add the bright part of the scene (SP copies only the view into sceneImage, at 0,0)
		if (RB_BloomActive())
		{
#ifdef SP_GAME
			RB_BloomBrightPass(0, 0);
#else
			RB_BloomBrightPass(backEnd.viewParms.viewportX, backEnd.viewParms.viewportY);
#endif
		}

		// Copy the glow scene to texture.
		qglDisable(GL_TEXTURE_2D);
		qglEnable(GL_TEXTURE_RECTANGLE_ARB);
		qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.screenGlow);
#ifdef SP_GAME
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, backEnd.viewParms.viewportX, backEnd.viewParms.viewportY, backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
#else
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, 0, 0, glConfig.vidWidth, glConfig.vidHeight);
#endif
		qglDisable(GL_TEXTURE_RECTANGLE_ARB);
		qglEnable(GL_TEXTURE_2D);

		// Resize the viewport to the blur texture size.
		const int old_view_width = backEnd.viewParms.viewportWidth;
		const int old_view_height = backEnd.viewParms.viewportHeight;
		backEnd.viewParms.viewportWidth = r_DynamicGlowWidth->integer;
		backEnd.viewParms.viewportHeight = r_DynamicGlowHeight->integer;
		SetViewportAndScissor();

		// Blur the scene.
		RB_BlurGlowTexture();

		// Copy the finished glow scene back to texture. Every blur pass already ends with this copy,
		// so it is only needed when there were no blur passes.
		if (r_DynamicGlowPasses->integer <= 0)
		{
			qglDisable(GL_TEXTURE_2D);
			qglEnable(GL_TEXTURE_RECTANGLE_ARB);
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.blurImage);
			qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, 0, 0, backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
			qglDisable(GL_TEXTURE_RECTANGLE_ARB);
			qglEnable(GL_TEXTURE_2D);
		}

		// Set the viewport back to normal.
		backEnd.viewParms.viewportWidth = old_view_width;
		backEnd.viewParms.viewportHeight = old_view_height;
		SetViewportAndScissor();
		qglClear(GL_COLOR_BUFFER_BIT);

		// Draw the glow additively over the screen.
		RB_DrawGlowOverlay();
		}

	RB_G2FinishDrawSurfs();

	return cmd + 1;
	}

/*
=============
RB_DrawBuffer

=============
*/
static const void* RB_DrawBuffer(const void* data)
{
	const auto cmd = static_cast<const drawBufferCommand_t*>(data);

	if (R_SmpActive())
	{
		glState.finishCalled = qfalse;	// r_smp: RE_BeginFrame leaves the back end state alone
	}

	qglDrawBuffer(cmd->buffer);

	// SJE: with r_gammaShaders the gamma pass writes its corrected picture back into the frame. Anything that is
	// only blended over the old frame (menu fades, loading screens) then got the gamma applied again every frame
	// and burned out to white. Start every frame from black so the gamma is only ever applied once.
	if (glConfigExt.doGammaCorrectionWithShaders)
	{
		// the scissor test stays on in this renderer and glClear obeys it - clear the whole window,
		// not just whatever rectangle the last 2D/3D draw left set
		qglScissor(0, 0, glConfig.vidWidth, glConfig.vidHeight);
		// colour only - the framebuffer alpha is left exactly as it was without the gamma pass, because
		// some 2D shaders (menu fonts) blend against destination alpha
		qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
		qglClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		qglClear(GL_COLOR_BUFFER_BIT);
		qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	}

	// clear screen for debugging
#ifdef SP_GAME
	if (!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && tr.world && RB_SMP(refdef, tr.refdef).rdflags & RDF_doLAGoggles)
	{
		const fog_t* fog = &tr.world->fogs[tr.world->numfogs];

		qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
		qglClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}
	else if (!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && tr.world && tr.world->globalFog != -1 && RB_SMP(sceneCount, tr.sceneCount))//don't clear during menus, wait for real scene
	{
#else
	if (tr.world && tr.world->globalFog != -1)
	{
#endif
		const fog_t* fog = &tr.world->fogs[tr.world->globalFog];

		qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
		qglClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}
	else if (r_clear->integer)
	{	// clear screen for debugging
		int i = r_clear->integer;
		if (i == 42) {
			i = Q_irand(0, 8);
		}
		switch (i)
		{
		default:
			qglClearColor(1, 0, 0.5, 1); // default q3 pink
			break;
		case 1:
			qglClearColor(1.0, 0.0, 0.0, 1.0); //red
			break;
		case 2:
			qglClearColor(0.0, 1.0, 0.0, 1.0); //green
			break;
		case 3:
			qglClearColor(1.0, 1.0, 0.0, 1.0); //yellow
			break;
		case 4:
			qglClearColor(0.0, 0.0, 1.0, 1.0); //blue
			break;
		case 5:
			qglClearColor(0.0, 1.0, 1.0, 1.0); //cyan
			break;
		case 6:
			qglClearColor(1.0, 0.0, 1.0, 1.0); //magenta
			break;
		case 7:
			qglClearColor(1.0, 1.0, 1.0, 1.0); //white
			break;
		case 8:
			qglClearColor(0.0, 0.0, 0.0, 1.0); //black
			break;
		}
		qglClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	return cmd + 1;
	}

/*
===============
RB_ShowImages

Draw all the images to the screen, on top of whatever
was there.  This is used to test for texture thrashing.

Also called by RE_EndRegistration
===============
*/
void RB_ShowImages(void)
{
	image_t* image = nullptr;

	if (!backEnd.projection2D) {
		RB_SetGL2D();
	}

#ifndef SP_GAME
	qglClear(GL_COLOR_BUFFER_BIT);
#endif

	qglFinish();

	int i = 0;
	//	int iNumImages =
	R_Images_StartIteration();
	while ((image = R_Images_GetNextIteration()) != nullptr)
	{
		float w = glConfig.vidWidth / static_cast<float>(20);
		float h = glConfig.vidHeight / static_cast<float>(15);
		const float x = i % 20 * w;
		const float y = i / static_cast<float>(20) * h;

		// show in proportional size in mode 2
		if (r_showImages->integer == 2) {
			w *= image->width / 512.0;
			h *= image->height / 512.0;
		}

		GL_Bind(image);
		qglBegin(GL_QUADS);
		qglTexCoord2f(0, 0);
		qglVertex2f(x, y);
		qglTexCoord2f(1, 0);
		qglVertex2f(x + w, y);
		qglTexCoord2f(1, 1);
		qglVertex2f(x + w, y + h);
		qglTexCoord2f(0, 1);
		qglVertex2f(x, y + h);
		qglEnd();
		i++;
	}

	qglFinish();
}

// SJE: gamma/overbright as a final full-screen pass (r_gammaShaders) - ported from MP
static void RB_GammaCorrectRender()
{
	PROFILE_ZONE("Gamma shader pass");
	// SJE: GL_CLIENT_ALL_ATTRIB_BITS is 0xFFFFFFFF, so this pushes (and qglPopAttrib below restores) ALL server
	// state - blend, alpha test, enables, texture bindings, active unit. RB_SetGL2D/GL_State/GL_SelectTexture
	// below update the renderer's state cache, so the cache has to be put back too, or it no longer matches GL
	// after the pop: the next frame then skipped re-enabling blending for the menu font (lettering drawn as solid
	// blocks), unless something else (the console) happened to leave matching state.
	const uint32_t saved_state_bits = glState.glStateBits;
	const int saved_tmu = glState.currenttmu;
	const int saved_textures[2] = { glState.currenttextures[0], glState.currenttextures[1] };
	const bool saved_alpha_to_coverage = s_alpha_to_coverage_on;
	const qboolean saved_projection_2d = backEnd.projection2D;

	qglPushAttrib(GL_CLIENT_ALL_ATTRIB_BITS);

	RB_SetGL2D();

	// All this fixed-function texture type enabling/disabling is ludicrous :(
	// SJE: enable each target on its own unit and switch them off again afterwards - the old code left
	// GL_TEXTURE_3D and GL_TEXTURE_RECTANGLE_ARB enabled on unit 0, and those outrank GL_TEXTURE_2D, so
	// every normal texture drawn after the first gamma pass sampled the wrong texture (garbled screen).
	GL_SelectTexture(0);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.sceneImage);
	if (tr.sceneImageGamma)
	{
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, 0, 0, glConfig.vidWidth, glConfig.vidHeight);
	}
	else
	{
		// the first time only: this makes a new texture, which every frame did
		qglCopyTexImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, GL_RGBA, 0, 0, glConfig.vidWidth, glConfig.vidHeight, 0);
		tr.sceneImageGamma = qtrue;
	}

	GL_SelectTexture(1);
	qglEnable(GL_TEXTURE_3D);
	qglBindTexture(GL_TEXTURE_3D, tr.gammaCorrectLUTImage);

	qglBindProgramARB(GL_VERTEX_PROGRAM_ARB, tr.gammaCorrectVtxShader);
	qglBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, tr.gammaCorrectPxShader);

	qglEnable(GL_VERTEX_PROGRAM_ARB);
	qglEnable(GL_FRAGMENT_PROGRAM_ARB);

	// SJE: write colour only - the lookup texture's alpha is 1, which used to overwrite the frame's alpha
	// and broke 2D shaders that blend against destination alpha (menu lettering)
	qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

	qglBegin(GL_QUADS);
	qglTexCoord2f(0.0f, 0.0f);
	qglVertex2f(-1.0f, -1.0f);

	qglTexCoord2f(0.0f, static_cast<float>(glConfig.vidHeight));
	qglVertex2f(-1.0f, 1.0f);

	qglTexCoord2f(static_cast<float>(glConfig.vidWidth), static_cast<float>(glConfig.vidHeight));
	qglVertex2f(1.0f, 1.0f);

	qglTexCoord2f(static_cast<float>(glConfig.vidWidth), 0.0f);
	qglVertex2f(1.0f, -1.0f);
	qglEnd();

	qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

	qglDisable(GL_VERTEX_PROGRAM_ARB);
	qglDisable(GL_FRAGMENT_PROGRAM_ARB);

	qglDisable(GL_TEXTURE_3D);
	GL_SelectTexture(0);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);
	qglEnable(GL_TEXTURE_2D);

	qglPopAttrib();

	// SJE: the pop put GL back as it was - make the state cache say the same
	glState.glStateBits = saved_state_bits;
	glState.currenttmu = saved_tmu;
	glState.currenttextures[0] = saved_textures[0];
	glState.currenttextures[1] = saved_textures[1];
	s_alpha_to_coverage_on = saved_alpha_to_coverage;
	backEnd.projection2D = saved_projection_2d;
}

#ifdef SP_GAME
/*
=============
RB_SwapBuffers

=============
*/
extern void RB_RenderWorldEffects();
#endif

/*
=============
RB_SwapBuffers

=============
*/
void R_ResetGhoul2RenderSurfaces();	// tr_ghoul2.cpp

static const void* RB_SwapBuffers(const void* data)
{
	PROFILE_ZONE("Swap buffers command");
	// finish any 2D drawing if needed
	if (tess.numIndexes) {
		RB_EndSurface();
	}

	if (!R_SmpActive())	// r_smp: each frame buffer has its own surfaces, reset by the front end (R_G2SmpNewFrame)
	{
		R_ResetGhoul2RenderSurfaces();	// this frame's ghoul2 surfaces are all drawn: reuse them next frame
	}

	// SJE: gamma/overbright post-process (r_gammaShaders)
	if (glConfigExt.doGammaCorrectionWithShaders)
	{
		RB_GammaCorrectRender();
	}

	// texture swapping test
	if (r_showImages->integer && !backEnd.smp) {	// r_smp: it walks the image list, which the front end changes
		RB_ShowImages();
	}

	const auto cmd = static_cast<const swapBuffersCommand_t*>(data);

	// we measure overdraw by reading back the stencil buffer and
	// counting up the number of increments that have happened
	if (r_measureOverdraw->integer) {
		long sum = 0;

#ifdef SP_GAME
		const auto stencil_readback = static_cast<unsigned char*>(R_Malloc(glConfig.vidWidth * glConfig.vidHeight,
			TAG_TEMP_WORKSPACE, qfalse));
#else
		const auto stencil_readback = static_cast<unsigned char*>(malloc(static_cast<size_t>(glConfig.vidWidth) * glConfig.vidHeight));	// not the hunk: may run on the render thread (r_smp)
		if (stencil_readback) {
#endif
			qglReadPixels(0, 0, glConfig.vidWidth, glConfig.vidHeight, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, stencil_readback);

			for (int i = 0; i < glConfig.vidWidth * glConfig.vidHeight; i++) {
				sum += stencil_readback[i];
			}

			backEnd.pc.c_overDraw += sum;
#ifdef SP_GAME
			R_Free(stencil_readback);
#else
			free(stencil_readback);
		}
#endif
	}

	// r_finish 0: no wait here either. Frames with no 3D view (menus, loading screens) never reach
	// RB_BeginDrawingView, so they used to glFinish every swap - stalling map loads on the driver's uploads.
	if (!glState.finishCalled && r_finish->integer) {
		PROFILE_ZONE("Swap: wait for GPU (glFinish)");
		qglFinish();
	}

	// r_smp: RE_BeginFrame's GL error check, done here on the render thread instead
	if (backEnd.smp && !r_ignoreGLErrors->integer)
	{
		const GLenum err = qglGetError();
		if (err != GL_NO_ERROR)
		{
			Com_Error(ERR_FATAL, "RE_BeginFrame() - glGetError() failed (0x%x)!\n", err);
		}
	}

	GLimp_LogComment("***************** RB_SwapBuffers *****************\n\n\n");

	if (R_SmpOnRenderThread())
	{
		R_SmpPresent();	// r_smp: only the buffer swap; WIN_Present's window changes are made on the main thread
	}
	else
	{
		ri.WIN_Present(&window);
	}

	backEnd.projection2D = qfalse;

	return cmd + 1;
}

static const void* RB_WorldEffects(const void* data)
{
	PROFILE_ZONE("Weather / world effects");
#ifdef SP_GAME
	const auto cmd = static_cast<const setModeCommand_t*>(data);
#else
	const auto cmd = static_cast<const drawBufferCommand_t*>(data);
#endif

	// Always flush the tess buffer
	if (tess.shader && tess.numIndexes)
	{
		RB_EndSurface();
	}
	RB_RenderWorldEffects();

	if (tess.shader)
	{
		RB_BeginSurface(tess.shader, tess.fogNum);
	}

	return cmd + 1;
}

#ifndef SP_GAME
/*
====================
RB_ExecuteRenderCommands
====================
*/
extern const void* R_DrawWireframeAutomap(const void* data); //tr_world.cpp
#endif

/*
====================
RB_ExecuteRenderCommands
====================
*/
void RB_ExecuteRenderCommands(const void* data)
{
	PROFILE_ZONE("R back end");
#ifdef SP_GAME
	const int t1 = ri.Milliseconds();
#else
	const int t1 = ri.Milliseconds() * RB_SMP(timescale, ri.Cvar_VariableValue("timescale"));
#endif

	while (true) {
		data = PADP(data, sizeof(void*));

		switch (*static_cast<const int*>(data)) {
		case RC_SET_COLOR:
			data = RB_SetColor(data);
			break;
		case RC_STRETCH_PIC:
			data = RB_StretchPic(data);
			break;
		case RC_ROTATE_PIC:
			data = RB_RotatePic(data);
			break;
		case RC_ROTATE_PIC2:
			data = RB_RotatePic2(data);
#ifdef SP_GAME
			break;
		case RC_SCISSOR:
			data = RB_Scissor(data);
#endif
			break;
		case RC_DRAW_SURFS:
			data = RB_DrawSurfs(data);
			break;
		case RC_DRAW_BUFFER:
			data = RB_DrawBuffer(data);
			break;
		case RC_SWAP_BUFFERS:
			data = RB_SwapBuffers(data);
#ifndef SP_GAME
			break;
		case RC_VIDEOFRAME:
			data = RB_TakeVideoFrameCmd(data);
#endif
			break;
		case RC_WORLD_EFFECTS:
			data = RB_WorldEffects(data);
			break;
#ifdef SP_GAME
		case RC_VIDEOFRAME:
			data = RB_TakeVideoFrameCmd(data);
#else
		case RC_AUTO_MAP:
			data = R_DrawWireframeAutomap(data);
#endif
			break;
		case RC_END_OF_LIST:
		default:
			// stop rendering
#ifdef SP_GAME
			const int t2 = ri.Milliseconds();
#else
			const int t2 = ri.Milliseconds() * RB_SMP(timescale, ri.Cvar_VariableValue("timescale"));
#endif
			backEnd.pc.msec = t2 - t1;
			return;
		}
	}
}

// What Pixel Shader type is currently active (regcoms or fragment programs).
GLuint g_uiCurrentPixelShaderType = 0x0;

// Begin using a Pixel Shader.
#ifdef SP_GAME
static void BeginPixelShader(const GLuint ui_type, const GLuint ui_id)
{
	switch (ui_type)
	{
#else
static void BeginPixelShader(const GLuint uiType, const GLuint uiID)
{
	switch (uiType)
	{
#endif
		// Using Register Combiners, so call the Display List that stores it.
	case GL_REGISTER_COMBINERS_NV:
	{
		// Just in case...
		if (!qglCombinerParameterfvNV)
			return;

		// Call the list with the regcom in it.
		qglEnable(GL_REGISTER_COMBINERS_NV);
#ifdef SP_GAME
		qglCallList(ui_id);
#else
		qglCallList(uiID);
#endif

		g_uiCurrentPixelShaderType = GL_REGISTER_COMBINERS_NV;
	}
	return;

	// Using Fragment Programs, so call the program.
	case GL_FRAGMENT_PROGRAM_ARB:
	{
		// Just in case...
		if (!qglGenProgramsARB)
			return;

		qglEnable(GL_FRAGMENT_PROGRAM_ARB);
#ifdef SP_GAME
		qglBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, ui_id);
#else
		qglBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, uiID);
#endif

		g_uiCurrentPixelShaderType = GL_FRAGMENT_PROGRAM_ARB;
	}
	break;
	default:
		break;
	}
}

// Stop using a Pixel Shader and return states to normal.
static void EndPixelShader()
{
	if (g_uiCurrentPixelShaderType == 0x0)
		return;

	qglDisable(g_uiCurrentPixelShaderType);
}

// Hack variable for deciding which kind of texture rectangle thing to do (for some
// reason it acts different on radeon! It's against the spec!).
extern bool g_bTextureRectangleHack;

static void RB_BlurGlowTexture()
{
	PROFILE_ZONE("Glow blur");
	qglDisable(GL_CLIP_PLANE0);
	GL_Cull(CT_TWO_SIDED);
#ifndef SP_GAME
	qglDisable(GL_DEPTH_TEST);
#endif

	// Go into orthographic 2d mode.
	qglMatrixMode(GL_PROJECTION);
	qglPushMatrix();
	qglLoadIdentity();
	qglOrtho(0, backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight, 0, -1, 1);
	qglMatrixMode(GL_MODELVIEW);
	qglPushMatrix();
	qglLoadIdentity();

#ifdef SP_GAME
	GL_State(GLS_DEPTHTEST_DISABLE);
#else
	GL_State(0);
#endif

	/////////////////////////////////////////////////////////
	// Setup vertex and pixel programs.
	/////////////////////////////////////////////////////////

	// NOTE: The 0.25 is because we're blending 4 textures (so = 1.0) and we want a relatively normalized pixel
	// intensity distribution, but this won't happen anyways if intensity is higher than 1.0.
	const float f_blur_distribution = r_DynamicGlowIntensity->value * 0.25f;
	float f_blur_weight[4] = { f_blur_distribution, f_blur_distribution, f_blur_distribution, 1.0f };

	// Enable and set the Vertex Program.
	qglEnable(GL_VERTEX_PROGRAM_ARB);
	qglBindProgramARB(GL_VERTEX_PROGRAM_ARB, tr.glowVShader);

	// Apply Pixel Shaders.
	if (qglCombinerParameterfvNV)
	{
		BeginPixelShader(GL_REGISTER_COMBINERS_NV, tr.glowPShader);

		// Pass the blur weight to the regcom.
		qglCombinerParameterfvNV(GL_CONSTANT_COLOR0_NV, reinterpret_cast<float*>(&f_blur_weight));
	}
	else if (qglProgramEnvParameter4fARB)
	{
		BeginPixelShader(GL_FRAGMENT_PROGRAM_ARB, tr.glowPShader);

		// Pass the blur weight to the Fragment Program.
		qglProgramEnvParameter4fARB(GL_FRAGMENT_PROGRAM_ARB, 0, f_blur_weight[0], f_blur_weight[1], f_blur_weight[2], f_blur_weight[3]);
	}

	/////////////////////////////////////////////////////////
	// Set the blur texture to the 4 texture stages.
	/////////////////////////////////////////////////////////

	// How much to offset each texel by.
	float f_texel_width_offset = 0.1f, fTexelHeightOffset = 0.1f;

#ifdef SP_GAME
	GLuint ui_tex = tr.screenGlow;
#else
	GLuint uiTex = tr.screenGlow;
#endif

	qglActiveTextureARB(GL_TEXTURE3_ARB);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif

	qglActiveTextureARB(GL_TEXTURE2_ARB);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif

	qglActiveTextureARB(GL_TEXTURE1_ARB);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif

	qglActiveTextureARB(GL_TEXTURE0_ARB);
	qglDisable(GL_TEXTURE_2D);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif

	/////////////////////////////////////////////////////////
	// Draw the blur passes (each pass blurs it more, increasing the blur radius ).
	/////////////////////////////////////////////////////////

	int i_tex_width = glConfig.vidWidth, iTexHeight = glConfig.vidHeight;

	for (int i_num_blur_passes = 0; i_num_blur_passes < r_DynamicGlowPasses->integer; i_num_blur_passes++)
	{
		// Load the Texel Offsets into the Vertex Program.
		if (qglProgramEnvParameter4fARB) // always set when the glow vertex program exists; NULL would crash
		{
			qglProgramEnvParameter4fARB(GL_VERTEX_PROGRAM_ARB, 0, -f_texel_width_offset, -f_texel_width_offset, 0.0f, 0.0f);
			qglProgramEnvParameter4fARB(GL_VERTEX_PROGRAM_ARB, 1, -f_texel_width_offset, f_texel_width_offset, 0.0f, 0.0f);
			qglProgramEnvParameter4fARB(GL_VERTEX_PROGRAM_ARB, 2, f_texel_width_offset, -f_texel_width_offset, 0.0f, 0.0f);
			qglProgramEnvParameter4fARB(GL_VERTEX_PROGRAM_ARB, 3, f_texel_width_offset, f_texel_width_offset, 0.0f, 0.0f);
		}

		// After first pass put the tex coords to the viewport size.
		if (i_num_blur_passes == 1)
		{
			// OK, very weird, but dependent on which texture rectangle extension we're using, the
			// texture either needs to be always texure correct or view correct...
			if (!g_bTextureRectangleHack)
			{
				i_tex_width = backEnd.viewParms.viewportWidth;
				iTexHeight = backEnd.viewParms.viewportHeight;
			}

#ifdef SP_GAME
			ui_tex = tr.blurImage;
#else
			uiTex = tr.blurImage;
#endif
			qglActiveTextureARB(GL_TEXTURE3_ARB);
			qglDisable(GL_TEXTURE_2D);
			qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif
			qglActiveTextureARB(GL_TEXTURE2_ARB);
			qglDisable(GL_TEXTURE_2D);
			qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif
			qglActiveTextureARB(GL_TEXTURE1_ARB);
			qglDisable(GL_TEXTURE_2D);
			qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif
			qglActiveTextureARB(GL_TEXTURE0_ARB);
			qglDisable(GL_TEXTURE_2D);
			qglEnable(GL_TEXTURE_RECTANGLE_ARB);
#ifdef SP_GAME
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, ui_tex);
#else
			qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, uiTex);
#endif
			// blurImage already holds the result of pass 0 (copied at the end of that pass).
		}

		// Draw the fullscreen quad.
		qglBegin(GL_QUADS);
		qglMultiTexCoord2fARB(GL_TEXTURE0_ARB, 0, iTexHeight);
		qglVertex2f(0, 0);

		qglMultiTexCoord2fARB(GL_TEXTURE0_ARB, 0, 0);
		qglVertex2f(0, backEnd.viewParms.viewportHeight);

		qglMultiTexCoord2fARB(GL_TEXTURE0_ARB, i_tex_width, 0);
		qglVertex2f(backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);

		qglMultiTexCoord2fARB(GL_TEXTURE0_ARB, i_tex_width, iTexHeight);
		qglVertex2f(backEnd.viewParms.viewportWidth, 0);
		qglEnd();

		qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.blurImage);
		qglCopyTexSubImage2D(GL_TEXTURE_RECTANGLE_ARB, 0, 0, 0, 0, 0, backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);

		// Increase the texel offsets.
		// NOTE: This is possibly the most important input to the effect. Even by using an exponential function I've been able to
		// make it look better (at a much higher cost of course). This is cheap though and still looks pretty great. In the future
		// I might want to use an actual gaussian equation to correctly calculate the pixel coefficients and attenuates, texel
		// offsets, gaussian amplitude and radius...
		f_texel_width_offset += r_DynamicGlowDelta->value;
		fTexelHeightOffset += r_DynamicGlowDelta->value;
	}

	// Disable multi-texturing.
	qglActiveTextureARB(GL_TEXTURE3_ARB);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);

	qglActiveTextureARB(GL_TEXTURE2_ARB);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);

	qglActiveTextureARB(GL_TEXTURE1_ARB);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);

	qglActiveTextureARB(GL_TEXTURE0_ARB);
	qglDisable(GL_TEXTURE_RECTANGLE_ARB);
	qglEnable(GL_TEXTURE_2D);

	qglDisable(GL_VERTEX_PROGRAM_ARB);
	EndPixelShader();

	qglMatrixMode(GL_PROJECTION);
	qglPopMatrix();
	qglMatrixMode(GL_MODELVIEW);
	qglPopMatrix();

	qglDisable(GL_BLEND);
#ifndef SP_GAME
	qglEnable(GL_DEPTH_TEST);
#endif
	glState.currenttmu = 0;	//this matches the last one we activated
}

// Draw the glow blur over the screen additively.
static void RB_DrawGlowOverlay()
{
	PROFILE_ZONE("Glow overlay");
	qglDisable(GL_CLIP_PLANE0);
	GL_Cull(CT_TWO_SIDED);
#ifndef SP_GAME
	qglDisable(GL_DEPTH_TEST);
#endif

	// Go into orthographic 2d mode.
	qglMatrixMode(GL_PROJECTION);
	qglPushMatrix();
	qglLoadIdentity();
	qglOrtho(0, glConfig.vidWidth, glConfig.vidHeight, 0, -1, 1);
	qglMatrixMode(GL_MODELVIEW);
	qglPushMatrix();
	qglLoadIdentity();

#ifdef SP_GAME
	GL_State(GLS_DEPTHTEST_DISABLE);
#else
	GL_State(0);
#endif

	qglDisable(GL_TEXTURE_2D);
	qglEnable(GL_TEXTURE_RECTANGLE_ARB);

	// For debug purposes.
	if (r_DynamicGlow->integer != 2)
	{
		// Render the normal scene texture.
		qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.sceneImage);
		qglBegin(GL_QUADS);
		qglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
		qglTexCoord2f(0, glConfig.vidHeight);
		qglVertex2f(0, 0);

		qglTexCoord2f(0, 0);
		qglVertex2f(0, glConfig.vidHeight);

		qglTexCoord2f(glConfig.vidWidth, 0);
		qglVertex2f(glConfig.vidWidth, glConfig.vidHeight);

		qglTexCoord2f(glConfig.vidWidth, glConfig.vidHeight);
		qglVertex2f(glConfig.vidWidth, 0);
		qglEnd();
	}

	// One and Inverse Src Color give a very soft addition, while one one is a bit stronger. With one one we can
	// use additive blending through multitexture though.
	if (r_DynamicGlowSoft->integer)
	{
		qglBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
	}
	else
	{
		qglBlendFunc(GL_ONE, GL_ONE);
	}
	qglEnable(GL_BLEND);

	// Now additively render the glow texture.
	qglBindTexture(GL_TEXTURE_RECTANGLE_ARB, tr.blurImage);
	qglBegin(GL_QUADS);
	qglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	qglTexCoord2f(0, r_DynamicGlowHeight->integer);
	qglVertex2f(0, 0);

	qglTexCoord2f(0, 0);
	qglVertex2f(0, glConfig.vidHeight);

	qglTexCoord2f(r_DynamicGlowWidth->integer, 0);
	qglVertex2f(glConfig.vidWidth, glConfig.vidHeight);

	qglTexCoord2f(r_DynamicGlowWidth->integer, r_DynamicGlowHeight->integer);
	qglVertex2f(glConfig.vidWidth, 0);
	qglEnd();

	qglDisable(GL_TEXTURE_RECTANGLE_ARB);
	qglEnable(GL_TEXTURE_2D);
	qglBlendFunc(GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR);
	qglDisable(GL_BLEND);

	// NOTE: Multi-texture wasn't that much faster (we're obviously not bottlenecked by transform pipeline),
	// and besides, soft glow looks better anyways.

	qglMatrixMode(GL_PROJECTION);
	qglPopMatrix();
	qglMatrixMode(GL_MODELVIEW);
	qglPopMatrix();

#ifndef SP_GAME
	qglEnable(GL_DEPTH_TEST);
#endif
}
#endif