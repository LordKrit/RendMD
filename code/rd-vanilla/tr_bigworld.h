#pragma once
#include "../../shared/rd-vanilla/tr_local.h"
#ifdef SP_GAME
// large maps: surfaces kept on the graphics card (tr_bigworld.cpp)
void R_BigWorld_Free();
void R_BigWorld_Begin(const char* map, const void* surfaces, int count, size_t corners);
bool R_BigWorld_On();
bool R_BigWorld_Surface(const void* surface, const void* corners, const int* indexes, msurface_t* out);	// false: not one of ours
void R_BigWorld_Upload(const world_t& w, bool cullGiven);
int R_BigWorld_Time();	// taken over once a view
void R_BigWorld_EntityLight(const vec3_t at, trRefEntity_t* ent);
void R_BigWorld_Sky();
bool R_BigWorld_Far(const srfStatic_t* s);
int R_BigWorld_Dlights(srfStatic_t* s, int bits);
void R_BigWorld_Triangle(const srfStatic_t* s, int first, const float* v[3]);
void RB_SurfaceStatic(const srfStatic_t* s);
void RB_BigWorld_Flush();
#else	// multiplayer has no large maps yet: nothing of it is built there
inline void R_BigWorld_Free() {}
inline void R_BigWorld_Begin(const char*, const void*, int, size_t) {}
inline bool R_BigWorld_Surface(const void*, const void*, const int*, msurface_t*) { return false; }
inline void R_BigWorld_Upload(const world_t&, bool) {}
inline int R_BigWorld_Time() { return 0; }
inline void R_BigWorld_EntityLight(const vec3_t, trRefEntity_t*) {}
inline bool R_BigWorld_Far(const srfStatic_t*) { return true; }
inline int R_BigWorld_Dlights(srfStatic_t*, int) { return 0; }
inline void R_BigWorld_Triangle(const srfStatic_t*, int, const float* v[3]) { v[0] = v[1] = v[2] = nullptr; }
inline void RB_SurfaceStatic(const srfStatic_t*) {}
inline void RB_BigWorld_Flush() {}
#endif
