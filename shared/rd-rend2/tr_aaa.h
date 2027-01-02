#pragma once
#include "rend_name.h"
// "Cinematic" rend2 path (r_aaa), only on the maps named in r_aaaMaps (default duel_dotf). See tr_aaa.cpp.

// the renderer interfaces of SP and MP differ here
inline cvar_t* RMD_Cvar(const char* name, const char* def, const int flags)
{
#ifdef SP_GAME
	return ri.Cvar_Get(name, def, flags);
#else
	return ri.Cvar_Get(name, def, flags, REND_LOOK_NAME);
#endif
}
inline void RMD_BeginParse()
{
#ifdef SP_GAME
	COM_BeginParseSession();
#else
	COM_BeginParseSession(REND_LOOK_NAME);
#endif
}
inline void RMD_EndParse()
{
#ifdef SP_GAME
	COM_EndParseSession();	// MP has no sessions to end
#endif
}
void		R_AAA_LevelLoadBegin(const char* mapName);
cvar_t* R_AAA_DlightMode(cvar_t* mode);	// r_dlightMode as this renderer uses it
void		R_AAA_Register();			// cvars; decides whether the map being loaded uses the path
void		R_AAA_Shutdown(bool contextLost);
bool		R_AAA();					// path on for the current map
void		R_AAA_CubemapPass(int begin);
bool		R_AAA_Linear();				// lighting done in linear light
void R_AAA_FillBody(trRefEntity_t* ent, vec3_t lightDir);
void		R_AAA_LitBody(const trRefEntity_t* ent);	// light on a character near the camera, for the automatic brightness
void		R_AAA_CheckLook();			// once a frame: rmd_preset names a look only while the values are that look's
float		R_AAA_PaintedNow();			// painted colours to light for this frame, the film mode with its own exposure
float		R_AAA_TrailScale();			// how bright the streak behind a solid blade is (rmd_saberTrail)
float		R_AAA_PaintedScale();		// brings a picture to the screen as bright as it was painted, whatever the automatic brightness does
bool		R_AAA_SaberPicture(const shader_t* sh);
bool		R_AAA_FlatSabers();			// blades are the game's pictures (rmd_3dSabers 0)
bool		R_AAA_BladeLayer();			// ... and go on their own layer in this view, finished as rend2 does it
void		R_AAA_BladeDrawn();
void		R_AAA_Rend2Tone(float* exposure, float* white);	// how rend2 would show this scene
void		R_AAA_FogColor(vec4_t color);	// the map's fog for the shaders
float		R_AAA_ToLinear(float v);	// display value -> linear, unchanged when the path is off
int			R_AAA_ShaderKind(const char* name);	// 1 plasma, 2 its glass, 3 light strip (scene.cfg)
bool		R_AAA_DropStage(const shaderStage_t* stage, const char* shaderName);
void		R_AAA_LoadOutdoor(int surfaces);
void		R_AAA_MovedCorners(drawVert_t* verts, int count);	// rendmd/<map>/moved.rmd
bool		R_AAA_Moved(int first, int count);					// one of these corners was moved
const char* R_AAA_Retex(const char* shader, drawVert_t* v, int count);	// scene.cfg: another shader for a surface of the map
void		R_AAA_LoadBake();			// rendmd/<map>/light.rmd: lightmaps, vertex light, light volume
bool		R_AAA_BakeActive();
bool		R_AAA_Mirrors();						// the map has a mirror or portal
bool		R_AAA_BakeVertex(int vertex, float* rgb);
bool		R_AAA_HasRoomLights();		// rendmd/<map>/light_off.rmd, rmd_roomLights
void		R_AAA_BakeSurface(int firstVert, int numVerts, struct srfBspSurface_s* cv);
void		R_AAA_RoomProbes(void (*render)(int cubemap, bool bounce));
void		R_AAA_RoomLights();			// once a frame
void		R_FILM_Views(trRefdef_t* refdef);	// film mode (rmd_film), tr_film.inl: the views of its lamps
void		R_FILM_Entity(trRefEntity_t* ent, const vec3_t point);	// ... with the lamps of the map: tr_film_map.inl
bool		R_FILM_MapLight();
float		R_FILM_Front();				// how much light of these lamps falls on the side of the last figure that the camera sees
void		R_FILM_Gather(const struct drawSurf_s* surfs, int count);	// ... characters and things for its rays, tr_film_scene.inl
void		R_FILM_Mark(const char* name);	// rmd_filmTimes: here a step begins, tr_film_time.inl
bool		R_FILM_Buffers();			// ... the lit pass writes what they need to know
bool		R_AAA_BakeEntity(const vec3_t point, trRefEntity_t* ent);
void		R_AAA_Body(const vec3_t bounds, const vec4_t* spheres, int count);	// a character this frame
void		R_AAA_Bolts(trRefdef_t* rd);	// (2026-12-31) lightning: takes the place of the flat lines of the game
void		R_AAA_Sabers(trRefdef_t* rd);	// finds the blades in the scene, replaces their pictures and light
image_t* R_AAA_LavaImage();
void		R_AAA_FindLava(const world_t* w);
void		R_AAA_HoloLight(const trRefEntity_t* ent, vec3_t dir);	// where the lamp of a hologram is
bool		R_AAA_HoloLayer();			// holograms are drawn to a picture of their own in this view, see DrawHolos
int			R_AAA_HoloIndex(const trRefEntity_t* ent);	// which one this is, -1 = drawn into the scene
const float*	R_AAA_HoloBlade(const trRefEntity_t* ent);	// colour and strength of a blade held by a hologram, null = not one
void		R_AAA_HiltBolt(const class CGhoul2Info& g, int bolt, const mdxaBone_t& m);	// the game asked where the tag of a blade is
bool		R_AAA_HidePoly(const srfPoly_t* poly, const shader_t* sh);
bool		R_AAA_HideGore(const shader_t* sh);	// (2027-01-01) the small burn marks of the game, while tr_aaa_burn.inl makes its own
void		R_AAA_BurnPicture(int kind, int size, byte* out);
bool		R_AAA_PickShadows(trRefdef_t* rd);
bool		R_AAA_Film();				// the rooms are lit like the film
float		R_AAA_LightScale();			// strength of dynamic lights, 1 when the path is off
void		R_AAA_InitImages(int width, int height, int hdrFormat);
void		R_AAA_InitFBOs();
void		R_AAA_JitterView(viewParms_t* vp);
void		R_AAA_Jitter(vec2_t cur, vec2_t prev);
void		R_AAA_FillCamera(aaaConst_t* out, const viewParms_t* vp, bool mainView);
void		RB_AAA_BindInputs();
bool		RB_AAA_PostProcess(FBO_t* srcFbo, vec4i_t box);
// open worlds (tr_outdoor.cpp)
bool		R_OUT();
GLuint		R_OUT_SkyPicture(int which);	// 0 stars, 1 moon; 0 when there is none
int			R_OUT_Lights(dlight_t* to, int room, const vec3_t eye, int time);	// live lights of the place the camera is in
int			R_OUT_Beams(vec4_t* to, int room, const vec3_t eye);				// its light shafts, steam and haze, 4 vectors each
image_t* R_OUT_Picture(const char* name, imgType_t type, int flags);	// packed .dds of an open world
int			R_SunMode();	// r_sunlightMode; an open world always has its sun
void		R_OUT_Load(const char* map);
void		R_OUT_LoadWorld(const char* map, int surfaces);
const byte*	R_OUT_Sight(const viewParms_t* v);			// what is not behind walls (vis.rmd)
void		R_OUT_Order(glIndex_t* index, int count, int corners);
void		R_OUT_Actors(const refdef_t* fd);
bool		R_OUT_RideView(const refdef_t* fd, refdef_t* to);
void		R_OUT_FreeActors();
void		R_OUT_Dust(const refdef_t* fd, const trRefEntity_t* ents, int count);
int			R_OUT_DustLook(vec4_t* head, vec4_t* whirl, vec4_t* place, float* dense, int room, const vec3_t eye);
bool		R_OUT_Day();
void		R_OUT_Shutdown(bool contextLost);
int			R_OUT_ShaderKind(const char* name);
float		R_OUT_ShadowFar(float usual);
bool		R_OUT_Splits(int level, float* n, float* f);
void		R_OUT_Sun(vec4_t dir);
float		R_OUT_Exposure();
void		R_OUT_Surface(int index, int count, const float* lodbounds);
bool		R_OUT_Vertex(const byte(*color)[4], float* out, uint32_t* night = nullptr);
bool		R_OUT_Map();
bool		R_OUT_Wind(const vec3_t p, int ms, vec3_t wind, float* gust);	// what moves cloth in an open world
bool		R_OUT_Inside(const vec3_t p);
bool		R_OUT_WideKept(const vec3_t eye, const vec3_t sun, float* mvp);
void		R_OUT_WideDrawn(const vec3_t eye, const vec3_t sun, const float* mvp);
bool		R_OUT_Far(int index, const vec3_t bounds[2]);
bool		R_AAA_Own();						// this map has a scene.cfg
bool		R_OUT_Ranges();						// surfaces of this map come and go with distance
bool		R_OUT_Entity(const vec3_t p, trRefEntity_t* ent);
void		R_OUT_Fill(vec4_t* o);
void		R_OUT_Air(vec4_t* o, const vec3_t eye);
void		RB_OUT_Bind();
float		R_AAA_Wrinkles();	// rmd_wrinkles
bool		R_AAA_BareSurface(const char* name);	// a face, a head or a hand by the name of the surface
void		R_AAA_Surface(const char* name);		// the picture registered next is on this one, "" = nothing known
bool		R_AAA_Material(shaderStage_t* stage, const char* diffuseName, int flags, int* defs);
