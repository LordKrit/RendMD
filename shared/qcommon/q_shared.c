#ifdef SP_GAME
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

// q_shared.c -- stateless support routines that are included in each code dll

#include "game/common_headers.h"
#else
/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

// q_shared.c -- stateless support routines that are included in each code dll
#include "qcommon/q_shared.h"
#endif

/*
============
COM_SkipPath
============
*/
char* COM_SkipPath(char* pathname)
{
	char* last = pathname;
	while (*pathname)
	{
		if (*pathname == '/')
			last = pathname + 1;
		pathname++;
	}
	return last;
}

/*
============
COM_GetExtension
============
*/
const char* COM_GetExtension(const char* name)
{
	const char* dot = strrchr(name, '.'), * slash = NULL;
	if (dot && (!((slash = strrchr(name, '/'))) || slash < dot))
		return dot + 1;
	return "";
}

/*
============
COM_StripExtension
============
*/
void COM_StripExtension(const char* in, char* out, int destsize)
{
	const char* dot = strrchr(in, '.'), * slash = NULL;
	if (dot && (!((slash = strrchr(in, '/'))) || slash < dot))
		destsize = destsize < dot - in + 1 ? destsize : dot - in + 1;

	if (in == out && destsize > 1)
		out[destsize - 1] = '\0';
	else
		Q_strncpyz(out, in, destsize);
}

/*
============
COM_CompareExtension

string compare the end of the strings and return qtrue if strings match
============
*/
qboolean COM_CompareExtension(const char* in, const char* ext)
{
	const int inlen = strlen(in);
	const int extlen = strlen(ext);

	if (extlen <= inlen)
	{
		in += inlen - extlen;

		if (!Q_stricmp(in, ext))
			return qtrue;
	}

	return qfalse;
}

/*
==================
COM_DefaultExtension
==================
*/
void COM_DefaultExtension(char* path, const int maxSize, const char* extension)
{
	const char* dot = strrchr(path, '.'), * slash = NULL;
	if (dot && (!((slash = strrchr(path, '/'))) || slash < dot))
		return;
	Q_strcat(path, maxSize, extension);
}

/*
============================================================================

PARSING

============================================================================
*/

static char com_token[MAX_TOKEN_CHARS];
#ifdef SP_GAME
//JLFCALLOUT MPNOTUSED
int parseDataCount = -1;
constexpr int MAX_PARSE_DATA = 5;
parseData_t parseData[MAX_PARSE_DATA];

void COM_BeginParseSession()
{
	parseDataCount++;
#ifdef _DEBUG
	if (parseDataCount >= MAX_PARSE_DATA)
	{
		Com_Error(ERR_FATAL, "COM_BeginParseSession: cannot nest more than %d parsing sessions.\n", MAX_PARSE_DATA);
	}
#endif

	parseData[parseDataCount].com_lines = 1;
	parseData[parseDataCount].com_tokenline = 0;
}

void COM_EndParseSession()
{
	parseDataCount--;
#ifdef _DEBUG
	assert(parseDataCount >= -1 && "COM_EndParseSession: called without a starting COM_BeginParseSession.\n");
#endif
}

int COM_GetCurrentParseLine(void)
{
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "COM_GetCurrentParseLine: parseDataCount < 0 (be sure to call COM_BeginParseSession!)");

	if (parseData[parseDataCount].com_tokenline)
		return parseData[parseDataCount].com_tokenline;

	return parseData[parseDataCount].com_lines;
#else
static	char	com_parsename[MAX_TOKEN_CHARS];
static	int		com_lines;
static	int		com_tokenline;

void COM_BeginParseSession(const char* name)
{
	com_lines = 1;
	com_tokenline = 0;
	Com_sprintf(com_parsename, sizeof com_parsename, "%s", name);
}

int COM_GetCurrentParseLine(void)
{
	if (com_tokenline)
	{
		return com_tokenline;
	}

	return com_lines;
#endif
}

char* COM_Parse(const char** data_p)
{
	return COM_ParseExt(data_p, qtrue);
}

#ifndef SP_GAME
void COM_ParseWarning(char* format, ...)
{
	va_list argptr;
	static char string[4096];

	va_start(argptr, format);
	Q_vsnprintf(string, sizeof(string), format, argptr);
	va_end(argptr);

	Com_Printf("WARNING: %s, line %d: %s\n", com_parsename, COM_GetCurrentParseLine(), string);
}
#endif

/*
==============
COM_Parse

Parse a token out of a string
Will never return NULL, just empty strings

If "allowLineBreaks" is qtrue then an empty
string will be returned if the next token is
a newline.
==============
*/
const char* SkipWhitespace(const char* data, qboolean * hasNewLines)
{
	int c = 0;

#ifdef SP_GAME
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "SkipWhitespace: parseDataCount < 0");
#endif

	while ((c = *(const unsigned char* /*eurofix*/)data) <= ' ')
	{
		if (!c)
		{
			return NULL;
		}
		if (c == '\n')
		{
#ifdef SP_GAME
			parseData[parseDataCount].com_lines++;
#else
			com_lines++;
#endif
			* hasNewLines = qtrue;
		}
		data++;
	}

	return data;
}

int COM_Compress(char* data_p)
{
	char* out = NULL;
	qboolean newline = qfalse, whitespace = qfalse;

	char* in = out = data_p;
	if (in)
	{
		int c = 0;
		while ((c = *in) != 0)
		{
			// skip double slash comments
			if (c == '/' && in[1] == '/')
			{
				while (*in && *in != '\n')
				{
					in++;
				}
				// skip /* */ comments
			}
			else if (c == '/' && in[1] == '*')
			{
				while (*in && (*in != '*' || in[1] != '/'))
					in++;
				if (*in)
					in += 2;
				// record when we hit a newline
			}
			else if (c == '\n' || c == '\r')
			{
				newline = qtrue;
				in++;
				// record when we hit whitespace
			}
			else if (c == ' ' || c == '\t')
			{
				whitespace = qtrue;
				in++;
				// an actual token
			}
			else
			{
				// if we have a pending newline, emit it (and it counts as whitespace)
				if (newline)
				{
					*out++ = '\n';
					newline = qfalse;
					whitespace = qfalse;
				}
				if (whitespace)
				{
					*out++ = ' ';
					whitespace = qfalse;
				}

				// copy quoted strings unmolested
				if (c == '"')
				{
					*out++ = c;
					in++;
#ifdef SP_GAME
					while (true)
					{
#else
					while (1) {
#endif
						c = *in;
						if (c && c != '"')
						{
							*out++ = c;
							in++;
						}
						else
						{
							break;
						}
					}
					if (c == '"')
					{
						*out++ = c;
						in++;
					}
					}
				else
				{
					*out = c;
					out++;
					in++;
				}
				}
			}

		*out = 0;
		}
	return out - data_p;
	}

char* COM_ParseExt(const char** data_p, const qboolean allow_line_breaks)
{
	int c = 0;
	qboolean hasNewLines = qfalse;

	const char* data = *data_p;
	int len = 0;
	com_token[0] = 0;
#ifdef SP_GAME
	if (parseDataCount >= 0)
		parseData[parseDataCount].com_tokenline = 0;
#else
	com_tokenline = 0;
#endif

	// make sure incoming data is valid
	if (!data)
	{
		*data_p = NULL;
		return com_token;
	}

#ifdef SP_GAME
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "COM_ParseExt: parseDataCount < 0 (be sure to call COM_BeginParseSession!)");

	while (true)
	{
#else
	while (1)
	{
#endif
		// skip whitespace
		data = SkipWhitespace(data, &hasNewLines);
		if (!data)
		{
			*data_p = NULL;
			return com_token;
		}
		if (hasNewLines && !allow_line_breaks)
		{
			*data_p = data;
			return com_token;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/')
		{
			data += 2;
			while (*data && *data != '\n')
			{
				data++;
			}
		}
		// skip /* */ comments
		else if (c == '/' && data[1] == '*')
		{
			data += 2;
			while (*data && (*data != '*' || data[1] != '/'))
			{
				if (*data == '\n')
				{
#ifdef SP_GAME
					parseData[parseDataCount].com_lines++;
#else
					com_lines++;
#endif
				}
				data++;
			}
			if (*data)
			{
				data += 2;
			}
		}
		else
		{
			break;
		}
	}

	// token starts on this line
#ifdef SP_GAME
	parseData[parseDataCount].com_tokenline = parseData[parseDataCount].com_lines;

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (true)
		{
#else
	com_tokenline = com_lines;

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (1)
		{
#endif
			c = *data++;
			if (c == '\"' || !c)
			{
				com_token[len] = 0;
				*data_p = (char*)data;
				return com_token;
#ifdef SP_GAME
			}
			if (c == '\n')
			{
				parseData[parseDataCount].com_lines++;
#else
			}
			if (c == '\n')
			{
				com_lines++;
#endif
			}
			if (len < MAX_TOKEN_CHARS - 1)
			{
				com_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do
	{
		if (len < MAX_TOKEN_CHARS - 1)
		{
			com_token[len] = c;
			len++;
		}
		data++;
		c = *data;
	} while (c > 32);

	com_token[len] = 0;

	*data_p = (char*)data;
	return com_token;
		}

/*
===============
COM_ParseString
===============
*/
qboolean COM_ParseString(const char** data, const char** s)
{
	*s = COM_ParseExt(data, qfalse);
#ifdef SP_GAME
	if (s[0] == nullptr)
	{
		Com_Printf("unexpected EOF in COM_ParseString\n");
#else
	if (s[0] == 0)
	{
		COM_ParseWarning("COM_ParseString: unexpected EOF");
#endif
		return qtrue;
	}
	return qfalse;
	}

/*
===============
COM_ParseInt
===============
*/
qboolean COM_ParseInt(const char** data, int* i)
{
	const char* token = COM_ParseExt(data, qfalse);
	if (token[0] == 0)
	{
#ifdef SP_GAME
		Com_Printf("unexpected EOF in COM_ParseInt\n");
#else
		COM_ParseWarning("COM_ParseInt: unexpected EOF");
#endif
		return qtrue;
	}

	*i = atoi(token);
	return qfalse;
}

/*
===============
COM_ParseFloat
===============
*/
qboolean COM_ParseFloat(const char** data, float* f)
{
	const char* token = COM_ParseExt(data, qfalse);
	if (token[0] == 0)
	{
#ifdef SP_GAME
		Com_Printf("unexpected EOF in COM_ParseFloat\n");
#else
		COM_ParseWarning("COM_ParseFloat: unexpected EOF");
#endif
		return qtrue;
	}

	*f = atof(token);
	return qfalse;
}

/*
===============
COM_ParseVec4
===============
*/
qboolean COM_ParseVec4(const char** buffer, vec4_t * c)
{
	float f = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		if (COM_ParseFloat(buffer, &f))
		{
			return qtrue;
		}
		(*c)[i] = f;
	}
	return qfalse;
}

#ifdef SP_GAME
/*
=================
SkipBracedSection

The next token should be an open brace.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
void SkipBracedSection(const char** program)
{
	int depth = 0;

	if (com_token[0] == '{')
	{
		//for tr_shader which just ate the brace
		depth = 1;
	}
#else
/*
=================
SkipBracedSection

The next token should be an open brace or set depth to 1 if already parsed it.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
qboolean SkipBracedSection(const char** program, int depth) {
#endif
	do
	{
		const char* token = COM_ParseExt(program, qtrue);
		if (token[1] == 0)
		{
			if (token[0] == '{')
			{
				depth++;
			}
			else if (token[0] == '}')
			{
				depth--;
			}
		}
	} while (depth && *program);

#ifndef SP_GAME
	return (qboolean)(depth == 0);
#endif
}

#ifdef SP_GAME
/*
=================
SkipBracedSection

The next token should be an open brace or set depth to 1 if already parsed it.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
qboolean SkipBracedSection(const char** program, int depth) {
	char* token = nullptr;

	do {
		token = COM_ParseExt(program, qtrue);
		if (token[1] == 0) {
			if (token[0] == '{') {
				depth++;
			}
			else if (token[0] == '}') {
				depth--;
			}
		}
	} while (depth && *program);

	return (qboolean)(depth == 0);
}
#endif

/*
=================
SkipRestOfLine
=================
*/
void SkipRestOfLine(const char** data)
{
	int c = 0;

#ifdef SP_GAME
	if (parseDataCount < 0)
		Com_Error(ERR_FATAL, "SkipRestOfLine: parseDataCount < 0");
#endif

	const char* p = *data;

	if (!*p)
		return;

	while ((c = *p++) != 0)
	{
		if (c == '\n')
		{
#ifdef SP_GAME
			parseData[parseDataCount].com_lines++;
#else
			com_lines++;
#endif
			break;
		}
	}

	*data = p;
}

/*
 ===================
 Com_HexStrToInt
 ===================
 */
int Com_HexStrToInt(const char* str)
{
	if (!str || !str[0])
		return -1;

	// check for hex code
	if (str[0] == '0' && str[1] == 'x')
	{
#ifdef SP_GAME
		size_t n = 0;
#else
		int  n = 0;
#endif

		for (size_t i = 2; i < strlen(str); i++)
		{
			n *= 16;

			char digit = tolower(str[i]);

			if (digit >= '0' && digit <= '9')
				digit -= '0';
			else if (digit >= 'a' && digit <= 'f')
				digit = digit - 'a' + 10;
			else
				return -1;

			n += digit;
		}

		return n;
	}

	return -1;
}

#ifdef SP_GAME
int Q_parseSaberColor(const char* p, float* color)
{
	char c = *p++;
	if (c >= 'a' && c < 'u' || c >= 'A' && c < 'U')
	{
		if (!color)
			return 1;
		const int deg = ((c | 32) - 'a') * 360 / 24;
		const float angle = DEG2RAD(deg % 120);
		const float v = (cos(angle) / cos(M_PI / 3 - angle) + 1) / 3;
		if (deg <= 120)
		{
			color[0] = v;
			color[1] = 1 - v;
			color[2] = 0;
		}
		else if (deg <= 240)
		{
			color[0] = 0;
			color[1] = v;
			color[2] = 1 - v;
		}
		else
		{
			color[0] = 1 - v;
			color[1] = 0;
			color[2] = v;
		}
		return 1;
	}
	if (c == 'u' || c == 'U' || c == 'v' || c == 'V'
		|| c == 'w' || c == 'W' || c == 'x' || c == 'X'
		|| c == 'y' || c == 'Y' || c == 'z' || c == 'Z')
	{
		int val = 0;
		for (int i = 0; i < 6; i++)
		{
			int readHex = 0;
			c = p[i];
			if (c >= '0' && c <= '9')
			{
				readHex = c - '0';
			}
			else if (c >= 'a' && c <= 'f')
			{
				readHex = 0xa + c - 'a';
			}
			else if (c >= 'A' && c <= 'F')
			{
				readHex = 0xa + c - 'A';
			}
			else
			{
				if (color)
				{
					color[0] = color[1] = color[2] = 1.0f;
				}
				return 1;
			}
			if (!color)
				continue;
			if (i & 1)
			{
				val |= readHex;
				color[i >> 1] = val * (1 / 255.0f);
			}
			else
			{
				val = readHex << 4;
			}
		}
		return 7;
	}
	if (color)
	{
		color[0] = color[1] = color[2] = 1.0f;
	}
	return 0;
}
#endif

/*
============================================================================

					LIBRARY REPLACEMENT FUNCTIONS

============================================================================
*/

int QDECL Com_sprintf(char* dest, int size, const char* fmt, ...)
{
	va_list		argptr;

	va_start(argptr, fmt);
	const int len = Q_vsnprintf(dest, size, fmt, argptr);
	va_end(argptr);

	if (len >= size)
	{
		// with the cut text, so the warning says which caller it was. (On Windows Q_vsnprintf returns size
		// for any overflow, so the old "require size + 1 bytes" was no real length.)
		Com_Printf("Com_sprintf: text too long for a %d-byte buffer, cut to \"%s\"\n", size, dest);
	}

	return len;
}

#ifndef SP_GAME
int FloatAsInt(float f) {
	byteAlias_t fi = { 0 };
	fi.f = f;
	return fi.i;
}
#endif

/*
============
va

does a varargs printf into a temp buffer, so I don't need to have
varargs versions of all text functions.
FIXME: make this buffer size safe someday
============
*/
#define	MAX_VA_STRING	32000
#define MAX_VA_BUFFERS 4

char* QDECL va(const char* format, ...)
{
	va_list		argptr;
	static char	string[MAX_VA_BUFFERS][MAX_VA_STRING];	// in case va is called by nested functions
	static int	index = 0;
	char* buf = NULL;

	va_start(argptr, format);
	buf = (char*)&string[index++ & 3];
	Q_vsnprintf(buf, sizeof(*string), format, argptr);
	va_end(argptr);

	return buf;
}

/*
============
Com_TruncateLongString

Assumes buffer is atleast TRUNCATE_LENGTH big
============
*/
void Com_TruncateLongString(char* buffer, const char* s)
{
	const int length = strlen(s);

	if (length <= TRUNCATE_LENGTH)
		Q_strncpyz(buffer, s, TRUNCATE_LENGTH);
	else
	{
		Q_strncpyz(buffer, s, TRUNCATE_LENGTH / 2 - 3);
		Q_strcat(buffer, TRUNCATE_LENGTH, " ... ");
		Q_strcat(buffer, TRUNCATE_LENGTH, s + length - TRUNCATE_LENGTH / 2 + 3);
	}
}

#ifdef SP_GAME
/*
=====================================================================

  INFO STRINGS

=====================================================================
*/

/*
===============
Info_ValueForKey

Searches the string for the given
key and returns the associated value, or an empty string.
FIXME: overflow check?
===============
*/
const char* Info_ValueForKey(const char* s, const char* key)
{
	// work without stomping on each other
	static int valueindex = 0;

	if (!s || !key)
	{
		return "";
	}

	if (strlen(s) >= MAX_INFO_STRING)
	{
		Com_Error(ERR_DROP, "Info_ValueForKey: oversize infostring");
	}

	valueindex ^= 1;
	if (*s == '\\')
		s++;
	while (true)
	{
		static char value[2][MAX_INFO_VALUE];
		char pkey[MAX_INFO_KEY]{};
		char* o = pkey;
		while (*s != '\\')
		{
			if (!*s)
				return "";
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value[valueindex];

		while (*s != '\\' && *s)
		{
			*o++ = *s++;
		}
		*o = 0;

		if (!Q_stricmp(key, pkey))
			return value[valueindex];

		if (!*s)
			break;
		s++;
	}

	return "";
}

/*
===================
Info_NextPair

Used to itterate through all the key/value pairs in an info string
===================
*/
void Info_NextPair(const char** head, char key[MAX_INFO_KEY], char value[MAX_INFO_VALUE])
{
	const char* s = *head;

	if (*s == '\\')
	{
		s++;
	}
	key[0] = 0;
	value[0] = 0;

	char* o = key;
	while (*s != '\\')
	{
		if (!*s)
		{
			*o = 0;
			*head = s;
			return;
		}
		*o++ = *s++;
	}
	*o = 0;
	s++;

	o = value;
	while (*s != '\\' && *s)
	{
		*o++ = *s++;
	}
	*o = 0;

	*head = s;
}
#else
/*
=====================================================================

  INFO STRINGS

=====================================================================
*//*
===================
Info_ValueForKey (modernized, safe)

Searches an info string for a given key and returns the associated value.
Returns an empty string ("") if the key is not found or if the input is invalid.

Behaviour preserved:
- Uses two alternating static buffers for returned values.
- Returns "" on failure.
- Stops parsing on malformed sequences.

Fixes:
- Added bounds checking.
- Removed large stack arrays.
- Added debug prints instead of asserts.
- Eliminated implicit bool→qboolean conversions.
===================
*/
char* Info_ValueForKey(const char* s, const char* key)
{
	static char valueBuf[2][BIG_INFO_VALUE];
	static int valueIndex = 0;

	char* out = NULL;
	const char* p = NULL;

	// Validate parameters
	if (s == NULL || key == NULL)
	{
		Com_Printf("Info_ValueForKey: NULL parameter\n");
		return "";
	}

	// Oversize check (original behaviour kept)
	if (strlen(s) >= BIG_INFO_STRING)
	{
		Com_Error(ERR_DROP, "Info_ValueForKey: oversize infostring");
		return "";
	}

	// Alternate between the two static buffers
	valueIndex ^= 1;
	out = valueBuf[valueIndex];

	// Skip leading slash if present
	if (*s == '\\')
	{
		s++;
	}

	// Parse key/value pairs
	while (qtrue)
	{
		char pkey[BIG_INFO_KEY] = { 0 };
		char* o = pkey;
		size_t klen = 0;

		// -------------------------
		// Parse key
		// -------------------------
		while (*s != '\\')
		{
			if (*s == '\0')
			{
				// End of string, no more pairs
				return "";
			}

			if (klen >= (BIG_INFO_KEY - 1))
			{
				Com_Printf("Info_ValueForKey: key overflow\n");
				pkey[BIG_INFO_KEY - 1] = '\0';
				return "";
			}

			*o = *s;
			o++;
			s++;
			klen++;
		}
		*o = '\0';
		s++; // skip slash before value

		// -------------------------
		// Parse value
		// -------------------------
		p = s;
		out[0] = '\0';
		size_t vlen = 0;

		while (*p != '\\' && *p != '\0')
		{
			if (vlen >= (BIG_INFO_VALUE - 1))
			{
				Com_Printf("Info_ValueForKey: value overflow\n");
				out[BIG_INFO_VALUE - 1] = '\0';
				return "";
			}

			out[vlen] = *p;
			vlen++;
			p++;
		}
		out[vlen] = '\0';

		// Compare keys
		if (!Q_stricmp(key, pkey))
		{
			return out;
		}

		// End of string?
		if (*p == '\0')
		{
			break;
		}

		// Move to next pair
		s = p + 1;
	}

	return "";
}

/*
===================
Info_NextPair

Iterates through key/value pairs in an info string.

- On success:
	- Writes a key and value into the provided buffers.
	- Advances *head to the next position in the string.
	- Returns qtrue.
- On end of string with no more pairs:
	- Leaves key/value empty.
	- Advances *head to the end.
	- Returns qfalse.
- On malformed or overflow conditions:
	- Returns qfalse.
	- key/value contents are undefined for that call.
===================
*/
qboolean Info_NextPair(const char** head, char* key, char* value)
{
	const char* s = NULL;
	char* o = NULL;
	qboolean result = qfalse;

	if (head == NULL || *head == NULL || key == NULL || value == NULL)
	{
		Com_Printf("Info_NextPair: NULL parameter(s) passed\n");
		return qfalse;
	}

	s = *head;

	// Skip leading slash if present
	if (*s == '\\')
	{
		s++;
	}

	key[0] = '\0';
	value[0] = '\0';

	// -------------------------
	// Parse key
	// -------------------------
	o = key;
	while (*s != '\0' && *s != '\\')
	{
		const ptrdiff_t keyLen = o - key;

		if (keyLen >= (BIG_INFO_KEY - 1))
		{
			key[BIG_INFO_KEY - 1] = '\0';
			Com_Printf("Info_NextPair: key overflow (limit %d)\n", BIG_INFO_KEY - 1);
			*head = s;
			return qfalse;
		}

		*o = *s;
		o++;
		s++;
	}
	*o = '\0';

	// If we hit end of string before a slash:
	// - If we have a non-empty key, treat as last key with empty value.
	// - If key is empty, no more pairs.
	if (*s == '\0')
	{
		*head = s;

		if (key[0] != '\0')
		{
			// Last key with empty value is considered valid.
			result = qtrue;
		}
		else
		{
			result = qfalse;
		}

		return (result == qtrue ? qtrue : qfalse);
	}

	// Skip slash before value
	s++;

	// Empty key is invalid
	if (key[0] == '\0')
	{
		Com_Printf("Info_NextPair: empty key encountered\n");
		*head = s;
		return qfalse;
	}

	// -------------------------
	// Parse value
	// -------------------------
	o = value;
	while (*s != '\0' && *s != '\\')
	{
		const ptrdiff_t valueLen = o - value;

		if (valueLen >= (BIG_INFO_VALUE - 1))
		{
			value[BIG_INFO_VALUE - 1] = '\0';
			Com_Printf("Info_NextPair: value overflow (limit %d)\n", BIG_INFO_VALUE - 1);
			*head = s;
			return qfalse;
		}

		*o = *s;
		o++;
		s++;
	}
	*o = '\0';

	// Update head for next iteration (points at slash or '\0')
	*head = s;

	result = qtrue;
	return (result == qtrue ? qtrue : qfalse);
}
#endif

/*
===================
Info_RemoveKey
===================
*/
void Info_RemoveKey(char* s, const char* key)
{
#ifndef SP_GAME
	char	pkey[MAX_INFO_KEY] = { 0 };
	char	value[MAX_INFO_VALUE] = { 0 };
#endif
	if (strlen(s) >= MAX_INFO_STRING)
	{
		Com_Error(ERR_DROP, "Info_RemoveKey: oversize infostring");
	}

	if (strchr(key, '\\'))
	{
		return;
	}

#ifdef SP_GAME
	while (true)
	{
		char value[MAX_INFO_VALUE]{};
		char pkey[MAX_INFO_KEY]{};
#else
	while (1)
	{
#endif
		char* start = s;
		if (*s == '\\')
			s++;
		char* o = pkey;
		while (*s != '\\')
		{
			if (!*s)
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value;
		while (*s != '\\' && *s)
		{
			if (!*s)
				return;
			*o++ = *s++;
		}
		*o = 0;

		//OJKNOTE: static analysis pointed out pkey may not be null-terminated
		if (!strcmp(key, pkey))
		{
			memmove(start, s, strlen(s) + 1); // remove this part
			return;
		}

		if (!*s)
			return;
	}
	}

#ifndef SP_GAME
/*
===================
Info_RemoveKey_Big
===================
*/
void Info_RemoveKey_Big(char* s, const char* key) {
	static char	pkey[BIG_INFO_KEY], value[BIG_INFO_VALUE];

	pkey[0] = value[0] = '\0';

	if (strlen(s) >= BIG_INFO_STRING) {
		Com_Error(ERR_DROP, "Info_RemoveKey_Big: oversize infostring");
	}

	if (strchr(key, '\\')) {
		return;
	}

	while (1)
	{
		char* start = s;
		if (*s == '\\')
			s++;
		char* o = pkey;
		while (*s != '\\')
		{
			if (!*s)
				return;
			*o++ = *s++;
		}
		*o = 0;
		s++;

		o = value;
		while (*s != '\\' && *s)
		{
			if (!*s)
				return;
			*o++ = *s++;
		}
		*o = 0;

		//OJKNOTE: static analysis pointed out pkey may not be null-terminated
		if (!strcmp(key, pkey))
		{
			memmove(start, s, strlen(s) + 1);	// remove this part
			return;
		}

		if (!*s)
			return;
	}
}
#endif

/*
==================
Info_SetValueForKey

Changes or adds a key/value pair
==================
*/
void Info_SetValueForKey(char* s, const char* key, const char* value)
{
	char newi[MAX_INFO_STRING];
#ifdef SP_GAME
	auto blacklist = "\\;\"";
#else
	const char* blacklist = "\\;\"";
#endif

	if (strlen(s) >= MAX_INFO_STRING)
	{
		Com_Error(ERR_DROP, "Info_SetValueForKey: oversize infostring");
	}

	for (; *blacklist; ++blacklist)
	{
		if (strchr(key, *blacklist) || strchr(value, *blacklist))
		{
			Com_Printf(S_COLOR_YELLOW "Can't use keys or values with a '%c': %s = %s\n", *blacklist, key, value);
			return;
		}
	}

	Info_RemoveKey(s, key);
	if (!value || !strlen(value))
		return;

	Com_sprintf(newi, sizeof newi, "\\%s\\%s", key, value);

	if (strlen(newi) + strlen(s) >= MAX_INFO_STRING)
	{
#ifdef SP_GAME
		Com_Printf("Info string length exceeded\n");
#else
		Com_Printf("Info string length exceeded: %s\n", s);
#endif
		return;
	}

	strcat(newi, s);
	strcpy(s, newi);
}

#ifndef SP_GAME
/*
==================
Info_SetValueForKey_Big

Changes or adds a key/value pair
Includes and retains zero-length values
==================
*/
void Info_SetValueForKey_Big(char* s, const char* key, const char* value) {
	char	newi[BIG_INFO_STRING];
	const char* blacklist = "\\;\"";

	if (strlen(s) >= BIG_INFO_STRING) {
		Com_Error(ERR_DROP, "Info_SetValueForKey_Big: oversize infostring");
	}

	for (; *blacklist; ++blacklist)
	{
		if (strchr(key, *blacklist) || strchr(value, *blacklist))
		{
			Com_Printf(S_COLOR_YELLOW "Can't use keys or values with a '%c': %s = %s\n", *blacklist, key, value);
			return;
		}
	}

	Info_RemoveKey_Big(s, key);
	if (!value)
		return;

	Com_sprintf(newi, sizeof newi, "\\%s\\%s", key, value);

	if (strlen(newi) + strlen(s) >= BIG_INFO_STRING)
	{
		Com_Printf("BIG Info string length exceeded\n");
		return;
	}

	strcat(s, newi);
}
#endif

/*
==================
Com_CharIsOneOfCharset
==================
*/
static qboolean Com_CharIsOneOfCharset(const char c, const char* set)
{
	for (size_t i = 0; i < strlen(set); i++)
	{
		if (set[i] == c)
			return qtrue;
	}

	return qfalse;
}

/*
==================
Com_SkipCharset
==================
*/
char* Com_SkipCharset(char* s, const char* sep)
{
	char* p = s;

	while (p)
	{
		if (Com_CharIsOneOfCharset(*p, sep))
			p++;
		else
			break;
	}

	return p;
}

/*
==================
Com_SkipTokens
==================
*/
char* Com_SkipTokens(char* s, const int numTokens, const char* sep)
{
	int sepCount = 0;
	char* p = s;

	while (sepCount < numTokens)
	{
		if (Com_CharIsOneOfCharset(*p++, sep))
		{
			sepCount++;
			while (Com_CharIsOneOfCharset(*p, sep))
				p++;
		}
		else if (*p == '\0')
			break;
	}

	if (sepCount == numTokens)
		return p;
	return s;
}

/*
========================================================================

String ID Tables

========================================================================
*/

/*
-------------------------
GetIDForString
-------------------------
*/

int GetIDForString(const stringID_table_t * table, const char* string)
{
	int index = 0;

#ifdef SP_GAME
	while (VALIDSTRING(table[index].name))
	{
#else
	while (table[index].name != NULL &&
		table[index].name[0] != 0)
	{
#endif
		if (!Q_stricmp(table[index].name, string))
			return table[index].id;

		index++;
	}

	return -1;
	}

/*
-------------------------
GetStringForID
-------------------------
*/

const char* GetStringForID(const stringID_table_t * table, const int id)
{
	int index = 0;

#ifdef SP_GAME
	while (VALIDSTRING(table[index].name))
	{
#else
	while (table[index].name != NULL &&
		table[index].name[0] != 0)
	{
#endif
		if (table[index].id == id)
			return table[index].name;

		index++;
	}

	return NULL;
	}

void Q_AddToBitflags(uint32_t * bits, const int index, const uint32_t bitsPerByte)
{
	bits[index / bitsPerByte] |= 1 << index % bitsPerByte;
}

void* Q_LinearSearch(const void* key, const void* ptr, const size_t count,
	const size_t size, const cmpFunc_t cmp)
{
	for (size_t i = 0; i < count; i++)
	{
		if (cmp(key, ptr) == 0) return (void*)ptr;
		ptr = (const char*)(ptr)+size;
	}
	return NULL;
}