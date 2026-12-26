/*
===========================================================================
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

#include "game/g_public.h"
#include "Q3_Registers.h"

extern void Q3_DebugPrint(int level, const char* format, ...);

varString_m varStrings;
varFloat_m varFloats;
varString_m varVectors; //Work around for vector types

int numVariables = 0;

/*
-------------------------
Q3_VariableDeclared
-------------------------
*/

int Q3_VariableDeclared(const char* name)
{
	//Check the strings
	const auto vsi = varStrings.find(name);

	if (vsi != varStrings.end())
		return VTYPE_STRING;

	//Check the floats
	const auto vfi = varFloats.find(name);

	if (vfi != varFloats.end())
		return VTYPE_FLOAT;

	//Check the vectors
	const auto vvi = varVectors.find(name);

	if (vvi != varVectors.end())
		return VTYPE_VECTOR;

	return VTYPE_NONE;
}

/*
-------------------------
Q3_DeclareVariable
-------------------------
*/

void Q3_DeclareVariable(const int type, const char* name)
{
	//Cannot declare the same variable twice
	if (Q3_VariableDeclared(name) != VTYPE_NONE)
		return;

	if (numVariables > MAX_VARIABLES)
	{
		Q3_DebugPrint(WL_ERROR, "too many variables already declared, maximum is %d\n", MAX_VARIABLES);
		return;
	}

	switch (type)
	{
	case TK_FLOAT:
		varFloats[name] = 0.0f;
		break;

	case TK_STRING:
		varStrings[name] = "NULL";
		break;

	case TK_VECTOR:
		varVectors[name] = "0.0 0.0 0.0";
		break;

	default:
		Q3_DebugPrint(WL_ERROR, "unknown 'type' for declare() function!\n");
		return;
	}

	numVariables++;
}

/*
-------------------------
Q3_FreeVariable
-------------------------
*/

void Q3_FreeVariable(const char* name)
{
	//Check the strings
	const auto vsi = varStrings.find(name);

	if (vsi != varStrings.end())
	{
		varStrings.erase(vsi);
		numVariables--;
		return;
	}

	//Check the floats
	const auto vfi = varFloats.find(name);

	if (vfi != varFloats.end())
	{
		varFloats.erase(vfi);
		numVariables--;
		return;
	}

	//Check the strings
	const auto vvi = varVectors.find(name);

	if (vvi != varVectors.end())
	{
		varVectors.erase(vvi);
		numVariables--;
	}
}

/*
-------------------------
Q3_GetFloatVariable
-------------------------
*/

int Q3_GetFloatVariable(const char* name, float* value)
{
	//Check the floats
	const auto vfi = varFloats.find(name);

	if (vfi != varFloats.end())
	{
		*value = (*vfi).second;
		return true;
	}

	return false;
}

/*
-------------------------
Q3_GetStringVariable
-------------------------
*/

int Q3_GetStringVariable(const char* name, const char** value)
{
	//Check the strings
	const auto vsi = varStrings.find(name);

	if (vsi != varStrings.end())
	{
		*value = (*vsi).second.c_str();
		return true;
	}

	return false;
}

/*
-------------------------
Q3_GetVectorVariable
-------------------------
*/

int Q3_GetVectorVariable(const char* name, vec3_t value)
{
	// Look up the vector variable by name.
	const auto vvi = varVectors.find(name);

	if (vvi != varVectors.end())
	{
		const char* str = (*vvi).second.c_str();

		// FIX: Capture sscanf return value to satisfy MSVC C6031.
		int parsed = sscanf(str, "%f %f %f", &value[0], &value[1], &value[2]);
		(void)parsed; // Explicitly acknowledge the return value.

		// Behaviour preserved: always return true if the variable exists.
		return 1;
	}

	return 0;
}

/*
-------------------------
Q3_SetVariable_Float
-------------------------
*/

int Q3_SetFloatVariable(const char* name, const float value)
{
	//Check the floats
	const auto vfi = varFloats.find(name);

	if (vfi == varFloats.end())
		return VTYPE_FLOAT;

	(*vfi).second = value;

	return true;
}

/*
-------------------------
Q3_SetVariable_String
-------------------------
*/

int Q3_SetStringVariable(const char* name, const char* value)
{
	//Check the strings
	const auto vsi = varStrings.find(name);

	if (vsi == varStrings.end())
		return false;

	(*vsi).second = value;

	return true;
}

/*
-------------------------
Q3_SetVariable_Vector
-------------------------
*/

int Q3_SetVectorVariable(const char* name, const char* value)
{
	//Check the strings
	const auto vvi = varVectors.find(name);

	if (vvi == varVectors.end())
		return false;

	(*vvi).second = value;

	return true;
}
