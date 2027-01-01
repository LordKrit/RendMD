/*
Catching force lightning with bare hands, drawing its energy in, throwing it back as a shockwave (1 Jan 2027).
As Yoda does it on Geonosis and in the Senate. See md_catch.cpp.
*/
#pragma once
struct gentity_s;
struct centity_s;
struct usercmd_s;

bool MD_Catch_Lightning(gentity_s* self, gentity_s* caster);    // bare hands stop lightning this moment (wp_saber.c). true: our move plays
bool MD_Catch_Active(const gentity_s* self);                    // he catches, holds or throws it: lightning can't hurt him
bool MD_Catch_OwnPicture(const gentity_s* self);                // the renderer draws the light in his hands, the old effect stays away
bool MD_Catch_Hit(gentity_s* self, gentity_s* caster);          // lightning reaches him. true: his hands take it, nothing else happens to him
void MD_Catch_Think(gentity_s* self, usercmd_s* cmd);           // before every move of his (g_active.c)
void MD_Catch_Draw(centity_s* cent);                            // cg_players.c
void MD_Catch_Clear();                                          // another level or game
bool MD_Catch_YodaRepulse(const gentity_s* self);               // his Force Repulse has a move of its own
void MD_Catch_Recoil(gentity_s* self, float strength);          // and throws him back a little
