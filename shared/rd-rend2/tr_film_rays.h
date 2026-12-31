#pragma once
// Ray tracing on the graphics card for the film mode (rmd_filmRays). OpenGL has none: a Vulkan device works beside it, both see the
// same buffers through main memory. Knows nothing of the renderer. See tr_film_rays.cpp, rt/film_rays.comp.
#include <cstdint>
#include <cstddef>
struct rayTri_t { float uv[3][2]; uint32_t n[3]; uint32_t mat, light, spare; };	// normals: RAY_Oct; mat: picture 0..11, glow 12..19 (in eighths); light of the map on it: rgb bytes, root of linear, 255 = 4
struct rayLamp_t { float at[4], left[4], front[4], color[4], more[4]; };
struct rayParams_t { float inv[16]; float eye[4]; int32_t width, height, seed, lamps; float amb[4]; int32_t shadowRays, bounceRays, bounces, mirrors; rayLamp_t lamp[8]; };
bool RAY_Init(char* say, size_t max);			// false: this computer cannot do it, say tells why
void RAY_Shutdown();
bool RAY_Ready();
// what stands still. pos: 3 numbers a corner, 3 corners a triangle
bool RAY_World(const float* pos, const rayTri_t* tri, int count);
bool RAY_Pictures(const uint8_t* rgba, int size, int layers);	// sRGB
uint32_t* RAY_Input(int width, int height);		// 4 numbers a point, to be filled before RAY_Trace
const uint32_t* RAY_Trace(const rayParams_t& p, const float* pos, const rayTri_t* tri, int count);	// three pictures after each other, 2 numbers a point: bounce, mirror (half floats), shadows (bytes). null if it failed. pos, tri, count: what moves
uint32_t RAY_Oct(const float* n);
