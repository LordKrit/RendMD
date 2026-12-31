// g_forcebeast.h -- the Force and the great beasts (g_forcebeast.c), SP and MP, 2026-12-30
#pragma once

qboolean G_ForceBeast(const gentity_t* ent); // a rancor, a wampa, a sand creature, an AT-ST: alive, and not a script's
qboolean G_BeastMayBeHeld(const gentity_t* beast, int power_level);
int G_BeastHeld(gentity_t* self, gentity_t* beast, int power_level, qboolean hurts); // each frame. 0: free, 2: pay for it
void G_ForcePushBeasts(gentity_t* self, const vec3_t center, const vec3_t forward, float radius, float cone, int power_level);
void G_BeastShocked(gentity_t* beast, gentity_t* by);
