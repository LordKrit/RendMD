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

#include "qcommon/q_shared.h"
#include "qcommon/matcomp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <memory.h>	// for memcpy

#define MC_SCALE_VECT (1.0f/(float)((1<<(MC_BITS_VECT-1))-2))

void MC_UnCompress(float mat[3][4], const unsigned char* comp)
{
	int val = ((unsigned short*)comp)[0];
	val -= 1 << (MC_BITS_X - 1);
	mat[0][3] = static_cast<float>(val) * MC_SCALE_X;

	val = static_cast<int>(((unsigned short*)(comp))[1]);
	val -= 1 << (MC_BITS_Y - 1);
	mat[1][3] = static_cast<float>(val) * MC_SCALE_Y;

	val = static_cast<int>(((unsigned short*)(comp))[2]);
	val -= 1 << (MC_BITS_Z - 1);
	mat[2][3] = static_cast<float>(val) * MC_SCALE_Z;

	val = static_cast<int>(((unsigned short*)(comp))[3]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[0][0] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[4]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[0][1] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[5]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[0][2] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[6]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[1][0] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[7]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[1][1] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[8]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[1][2] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[9]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[2][0] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[10]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[2][1] = static_cast<float>(val) * MC_SCALE_VECT;

	val = static_cast<int>(((unsigned short*)(comp))[11]);
	val -= 1 << (MC_BITS_VECT - 1);
	mat[2][2] = static_cast<float>(val) * MC_SCALE_VECT;
}

void MC_UnCompressQuat(float mat[3][4], const unsigned char* comp)
{
	const unsigned short* pw_in = (unsigned short*)comp;

	float w = *pw_in++;
	w /= 16383.0f;
	w -= 2.0f;
	float x = *pw_in++;
	x /= 16383.0f;
	x -= 2.0f;
	float y = *pw_in++;
	y /= 16383.0f;
	y -= 2.0f;
	float z = *pw_in++;
	z /= 16383.0f;
	z -= 2.0f;

	const float f_tx = 2.0f * x;
	const float f_ty = 2.0f * y;
	const float f_tz = 2.0f * z;
	const float f_twx = f_tx * w;
	const float f_twy = f_ty * w;
	const float f_twz = f_tz * w;
	const float f_txx = f_tx * x;
	const float f_txy = f_ty * x;
	const float f_txz = f_tz * x;
	const float f_tyy = f_ty * y;
	const float f_tyz = f_tz * y;
	const float f_tzz = f_tz * z;

	// rot...
	//
	mat[0][0] = 1.0f - (f_tyy + f_tzz);
	mat[0][1] = f_txy - f_twz;
	mat[0][2] = f_txz + f_twy;
	mat[1][0] = f_txy + f_twz;
	mat[1][1] = 1.0f - (f_txx + f_tzz);
	mat[1][2] = f_tyz - f_twx;
	mat[2][0] = f_txz - f_twy;
	mat[2][1] = f_tyz + f_twx;
	mat[2][2] = 1.0f - (f_txx + f_tyy);

	// xlat...
	//
	float f = *pw_in++;
	f /= 64;
	f -= 512;
	mat[0][3] = f;

	f = *pw_in++;
	f /= 64;
	f -= 512;
	mat[1][3] = f;

	f = *pw_in++;
	f /= 64;
	f -= 512;
	mat[2][3] = f;
}
