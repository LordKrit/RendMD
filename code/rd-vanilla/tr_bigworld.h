#pragma once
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
