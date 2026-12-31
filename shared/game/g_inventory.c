#ifdef SP_GAME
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

//g_inventory.cpp
#include "game/g_local.h"
#else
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
#include "game/g_things.h"
#include "ghoul2/G2.h"
#include "game/ai_main.h" //for the g2animents
extern int GoodieKeys;
extern char KeyPool[KEYPOOL_MAX][MAX_QPATH];
#endif

/*
================
Goodie Keys
================
*/
qboolean INV_GoodieKeyGive(const gentity_t* target)
{
	if (!target || !target->client)
	{
		return qfalse;
	}

#ifdef SP_GAME
	target->client->ps.inventory[INV_GOODIE_KEY]++;
#else
	GoodieKeys++;
#endif
	return qtrue;
}

#ifdef SP_GAME
qboolean INV_GoodieKeyTake(const gentity_t* target)
{
	if (!target || !target->client)
	{
		return qfalse;
	}

	if (target->client->ps.inventory[INV_GOODIE_KEY])
	{
		target->client->ps.inventory[INV_GOODIE_KEY]--;
#else
qboolean INV_GoodieKeyTake(void)
{
	if (GoodieKeys > 0)
	{
		GoodieKeys--;
#endif
		return qtrue;
	}

	//had no keys
	return qfalse;
}

#ifdef SP_GAME
int INV_GoodieKeyCheck(const gentity_t * target)
{
	if (!target || !target->client)
	{
		return qfalse;
	}

	if (target->client->ps.inventory[INV_GOODIE_KEY])
	{
		//found a key
		return INV_GOODIE_KEY;
	}

	//no keys
	return qfalse;
}
#endif

/*
================
Security Keys
================
*/
qboolean INV_SecurityKeyGive(const gentity_t * target, const char* keyname)
{
#ifdef SP_GAME
	if (target == nullptr || keyname == nullptr || target->client == nullptr)
	{
		return qfalse;
	}

	for (int i = 0; i < MAX_SECURITY_KEYS; i++)
	{
		if (target->client->ps.security_key_message[i][0] == '\0')
		{
			//fill in the first empty slot we find with this key
			target->client->ps.inventory[INV_SECURITY_KEY]++; // He got the key
			Q_strncpyz(target->client->ps.security_key_message[i], keyname, MAX_SECURITY_KEY_MESSSAGE);
#else
	if (!target || !target->client || !keyname)
	{
		return qfalse;
	}
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (!KeyPool[i][0])
		{
			//fill in the first empty slot we find with this key
			Q_strncpyz(KeyPool[i], keyname, sizeof KeyPool[i]);
#endif
			return qtrue;
		}
	}
	//couldn't find an empty slot
	return qfalse;
		}

#ifdef SP_GAME
void INV_SecurityKeyTake(const gentity_t * target, const char* keyname)
{
	if (!target || !keyname || !target->client)
	{
		return;
	}

	for (int i = 0; i < MAX_SECURITY_KEYS; i++)
	{
		if (target->client->ps.security_key_message[i])
		{
			if (!Q_stricmp(keyname, target->client->ps.security_key_message[i]))
			{
				target->client->ps.inventory[INV_SECURITY_KEY]--; // Take the key
				target->client->ps.security_key_message[i][0] = '\0';
				return;
			}
		}
	}
}

qboolean INV_SecurityKeyCheck(const gentity_t * target, const char* keyname)
{
	if (!target || !keyname || !target->client)
	{
		return qfalse;
	}

	for (int i = 0; i < MAX_SECURITY_KEYS; i++)
	{
		if (target->client->ps.inventory[INV_SECURITY_KEY] && target->client->ps.security_key_message[i])
		{
			if (!Q_stricmp(keyname, target->client->ps.security_key_message[i]))
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}
#else
// takes one key of that name away; without a name, every key
void INV_SecurityKeyTake(const char* keyname)
{
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (!keyname)
		{
			KeyPool[i][0] = 0;
		}
		else if (KeyPool[i][0] && !Q_stricmp(keyname, KeyPool[i]))
		{
			KeyPool[i][0] = 0;
			return;
		}
	}
}

qboolean INV_SecurityKeyCheck(const char* keyname)
{
	if (!keyname || !keyname[0])
	{
		return qfalse;
	}
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (KeyPool[i][0] && !Q_stricmp(keyname, KeyPool[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif