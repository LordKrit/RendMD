/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015,MovieDuels contributors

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

/*****************************************************************************
 * name:		l_memory.c
 *
 * desc:		memory allocation
 *
 * $Archive: /MissionPack/code/botlib/l_memory.c $
 * $Author: Ttimo $
 * $Revision: 6 $
 * $Modtime: 4/22/01 8:52a $
 * $Date: 4/22/01 8:52a $
 *
 *****************************************************************************/

#include "qcommon/q_shared.h"
#include "botlib.h"
#include "l_log.h"
#include "l_memory.h"
#include "be_interface.h"
#include <cstddef>

constexpr auto MEM_ID = 0x12345678l;
constexpr auto HUNK_ID = 0x87654321l;

//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void* GetMemory(const unsigned long size)
{
	void* ptr = botimport.GetMemory(size + sizeof(qmax_align_t));
	if (!ptr) return nullptr;
	const auto memid = static_cast<unsigned long*>(ptr);
	*memid = MEM_ID;
	return reinterpret_cast<unsigned long int*>(static_cast<char*>(ptr) + sizeof(qmax_align_t));
} //end of the function GetMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void* GetClearedMemory(unsigned long size)
{
	void* ptr = nullptr;
	ptr = GetMemory(size);
	Com_Memset(ptr, 0, size);
	return ptr;
} //end of the function GetClearedMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void* GetHunkMemory(const unsigned long size)
{
	void* ptr = botimport.HunkAlloc(size + sizeof(qmax_align_t));
	if (!ptr) return nullptr;
	const auto memid = static_cast<unsigned long*>(ptr);
	*memid = HUNK_ID;
	return reinterpret_cast<unsigned long int*>(static_cast<char*>(ptr) + sizeof(qmax_align_t));
} //end of the function GetHunkMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void* GetClearedHunkMemory(unsigned long size)
{
	void* ptr = nullptr;
	ptr = GetHunkMemory(size);
	Com_Memset(ptr, 0, size);
	return ptr;
} //end of the function GetClearedHunkMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void FreeMemory(void* ptr)
{
	const auto memid = reinterpret_cast<unsigned long int*>(static_cast<char*>(ptr) - sizeof(qmax_align_t));

	if (*memid == MEM_ID)
	{
		botimport.FreeMemory(memid);
	} //end if
} //end of the function FreeMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
int AvailableMemory(void)
{
	return botimport.AvailableMemory();
} //end of the function AvailableMemory
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void PrintUsedMemorySize(void)
{} //end of the function PrintUsedMemorySize
//===========================================================================
//
// Parameter:			-
// Returns:				-
// Changes Globals:		-
//===========================================================================
void PrintMemoryLabels(void)
{} //end of the function PrintMemoryLabels
