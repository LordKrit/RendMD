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

#include "game/shr_names.h"

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"

extern void InitMover(gentity_t* ent);

void func_wait_return_solid(gentity_t* self)
{
#else
#include "game/g_things.h"
extern void func_usable_use(gentity_t * self, const gentity_t * other, gentity_t * activator);
extern void InitMover(gentity_t * ent);

static void func_wait_return_solid(gentity_t * self)
{
#endif
	//once a frame, see if it's clear.
	self->clipmask = CONTENTS_BODY; //|CONTENTS_MONSTERCLIP|CONTENTS_BOTCLIP;
	if (!(self->spawnflags & 16) || G_TestEntityPosition(self) == NULL)
	{
		SHR_SetBrushModel(self, self->model);
#ifdef SP_GAME
		VectorCopy(self->currentOrigin, self->pos1);
		InitMover(self);
		//if we moved, we want the *current* origin, not our start origin!
		VectorCopy(self->currentOrigin, self->s.pos.trBase);
		gi.linkentity(self);
#else
		InitMover(self);
		VectorCopy(self->s.origin, self->s.pos.trBase);
		VectorCopy(self->s.origin, self->r.currentOrigin);
#endif
		self->SHR_svFlags &= ~SVF_NOCLIENT;
		self->s.eFlags &= ~EF_NODRAW;
#ifdef SP_GAME
		self->e_UseFunc = useF_func_usable_use;
#else
		self->use = func_usable_use;
#endif
		self->clipmask = 0;
		if (self->target2 && self->target2[0])
		{
			G_UseTargets2(self, self->activator, self->target2);
		}
		if (self->s.eFlags & EF_ANIM_ONCE)
		{
			//Start our anim
			self->s.frame = 0;
		}
		//NOTE: be sure to reset the brushmodel before doing this or else CONTENTS_OPAQUE may not be on when you call this
		if (!(self->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			SHR_AdjustAreaPortalState(self, qfalse);
		}
	}
	else
	{
		self->clipmask = 0;
		SHR_SET_THINK(self, func_wait_return_solid);
		self->nextthink = level.time + FRAMETIME;
	}
}

void func_usable_think(gentity_t * self)
{
	if (self->spawnflags & 8)
	{
		self->SHR_svFlags |= SVF_PLAYER_USABLE; //Replace the usable flag
#ifdef SP_GAME
		self->e_UseFunc = useF_func_usable_use;
		self->e_ThinkFunc = thinkF_NULL;
#else
		self->use = func_usable_use;
		self->think = 0;
#endif
	}
}

qboolean G_EntIsRemovableUsable(const int entNum)
{
	const gentity_t* ent = &g_entities[entNum];
	if (ent->classname && !Q_stricmp("func_usable", ent->classname))
	{
		if (!(ent->s.eFlags & EF_SHADER_ANIM) && !(ent->spawnflags & 8) && ent->targetname)
		{
			//not just a shader-animator and not ALWAYS_ON, so it must be removable somehow
			return qtrue;
		}
	}
	return qfalse;
}

void func_usable_use(gentity_t * self, const gentity_t * other, gentity_t * activator)
{
#ifdef SP_GAME
	//Toggle on and off
	if (other == activator)
	{
		//directly used by use button trace
		if (self->spawnflags & 32)
		{
			//only usable by NPCs
			if (activator->NPC == nullptr)
			{
				//Not an NPC
				return;
			}
		}
	}
#endif
	//Toggle on and off
	G_ActivateBehavior(self, BSET_USE);
	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		//animate shader when used
		self->s.frame++; //inc frame
#ifdef SP_GAME
		if (self->s.frame > self->endFrame)
		{
#else
		if (self->s.frame > self->genericValue5)
		{
#endif
			//wrap around
			self->s.frame = 0;
		}
		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
		}
	else if (self->spawnflags & 8)
	{
		//ALWAYS_ON
		//Remove the ability to use the entity directly
		self->SHR_svFlags &= ~SVF_PLAYER_USABLE;
		//also remove ability to call any use func at all!
#ifdef SP_GAME
		self->e_UseFunc = useF_NULL;
#else
		self->use = 0;
#endif

		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}

		if (self->wait)
		{
			SHR_SET_THINK(self, func_usable_think);
			self->nextthink = level.time + self->wait * 1000;
		}
	}
	else if (!self->count)
	{
		//become solid again
		self->count = 1;
#ifdef SP_GAME
		self->activator = activator;
#endif
		func_wait_return_solid(self);
	}
	else
	{
		//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
		if (!(self->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			SHR_AdjustAreaPortalState(self, qtrue);
		}
		self->s.solid = 0;
		self->SHR_contents = 0;
		self->clipmask = 0;
		self->SHR_svFlags |= SVF_NOCLIENT;
		self->s.eFlags |= EF_NODRAW;
		self->count = 0;

		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
#ifdef SP_GAME
		self->e_ThinkFunc = thinkF_NULL;
		self->nextthink = -1;
	}
	}

void func_usable_pain(gentity_t * self, gentity_t * inflictor, gentity_t * attacker, const vec3_t point, int damage,
	int mod, int hit_loc)
{
	if (self->paintarget)
	{
		G_UseTargets2(self, self->activator, self->paintarget);
	}
	else
	{
		GEntity_UseFunc(self, attacker, attacker);
	}
}

void func_usable_die(SHR_DIE_PARAMS)
{
	self->takedamage = qfalse;
	GEntity_UseFunc(self, inflictor, attacker);
#else
		self->think = 0;
		self->nextthink = -1;
}
}

void func_usable_pain(gentity_t * self, gentity_t * attacker, int damage)
{
	if (self->paintarget && self->paintarget[0])
	{
		// As SP: one with a "paintarget" fires that when it is hit and stays as it is (the practice targets of
		// t2_dpred: here a hit switched the target itself off and its script never ran)
		G_UseTargets2(self, self->activator ? self->activator : attacker, self->paintarget);
	}
	else
	{
		GlobalUse(self, attacker, attacker);
	}
}

void func_usable_die(SHR_DIE_PARAMS)
{
	self->takedamage = qfalse;
	GlobalUse(self, inflictor, attacker);
#endif
}

/*QUAKED func_usable (0 .5 .8) ? STARTOFF AUTOANIMATE ANIM_ONCE ALWAYS_ON BLOCKCHECK NPC_USE PLAYER_USE INACTIVE
START_OFF - the wall will not be there
AUTOANIMATE - if a model is used it will animate
ANIM_ONCE - When turned on, goes through anim once
ALWAYS_ON - Doesn't toggle on and off when used, just runs usescript and fires target
NPC_ONLY - Only NPCs can directly use this
PLAYER_USE - Player can use it with the use button
BLOCKCHECK - Will not turn on while something is inside it

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"targetname" - When used, will toggle on and off
"target"	Will fire this target every time it is toggled OFF
"target2"	Will fire this target every time it is toggled ON
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"color"		constantLight color
"light"		constantLight radius
"usescript" script to run when turned on
"deathscript"  script to run when turned off
"wait"		amount of time before the object is usable again (only valid with ALWAYS_ON flag)
"health"	if it has health, it will be used whenever shot at/killed - if you want it to only be used once this way, set health to 1
"endframe"	Will make it animate to next shader frame when used, not turn on/off... set this to number of frames in the shader, minus 1
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
*/

void SP_func_usable(gentity_t * self)
{
	SHR_SetBrushModel(self, self->model);
	InitMover(self);
	VectorCopy(self->s.origin, self->s.pos.trBase);
	VectorCopy(self->s.origin, self->SHR_currentOrigin);
	VectorCopy(self->s.origin, self->pos1);

#ifndef SP_GAME
	G_SpawnInt("endframe", "0", &self->genericValue5);

	if (self->model2 && self->model2[0])
	{
		if (strstr(self->model2, ".glm"))
		{
			//for now, not supported in MP.
			self->s.modelindex2 = 0;
		}
		else
		{
			self->s.modelindex2 = G_ModelIndex(self->model2);
		}
	}
#endif

	self->count = 1;
	if (self->spawnflags & 1)
	{
#ifdef SP_GAME
		self->spawnContents = self->contents; // It Navs can temporarly turn it "on"
#endif
		self->s.solid = 0;
		self->SHR_contents = 0;
		self->clipmask = 0;
		self->SHR_svFlags |= SVF_NOCLIENT;
		self->s.eFlags |= EF_NODRAW;
		self->count = 0;
	}

	if (self->spawnflags & 2)
	{
		self->s.eFlags |= EF_ANIM_ALLFAST;
	}

	if (self->spawnflags & 4)
	{
		//FIXME: need to be able to do change to something when it's done?  Or not be usable until it's done?
		self->s.eFlags |= EF_ANIM_ONCE;
	}

#ifdef SP_GAME
	self->e_UseFunc = useF_func_usable_use;
#else
	self->use = func_usable_use;
#endif

	if (self->health)
	{
		self->takedamage = qtrue;
		SHR_SET_DIE(self, func_usable_die);
		SHR_SET_PAIN(self, func_usable_pain);
#ifdef SP_GAME
	}

	if (self->endFrame > 0)
	{
		self->s.frame = self->startFrame = 0;
#else
		if (level.gametype == GT_SINGLE_PLAYER)
		{
			// An SP map's func_usable with "health" has that health, as in SP: a hit takes from it and goes to its
			// pain (its "paintarget", or a use), and at none it dies - used once more, then it is past hurting. Here a
			// mover has no health unless it says so (G_Damage): every hit was a plain use, for ever, and the pain
			// function was never reached.
			self->genericValue4 = 1;
		}
	}

	if (self->genericValue5 > 0)
	{
		self->s.frame = 0;
#endif
		self->s.eFlags |= EF_SHADER_ANIM;
#ifndef SP_GAME
		self->s.time = self->genericValue5 + 1;
#endif
	}

	SHR_LinkEntity(self);

	int forceVisible = 0;
	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(self->s.origin, vec3_origin))
		{
			//no origin brush
			self->SHR_svFlags |= SVF_BROADCAST;
		}
		self->s.eFlags |= EF_FORCE_VISIBLE;
	}
}