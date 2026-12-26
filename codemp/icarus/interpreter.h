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

#pragma once

// Interpreter.h

#define ICARUS_VERSION	1.33

#define MAX_STRING_SIZE	256
#define	MAX_VAR_NAME	64

typedef float	vector_t[3];

//If you modify this, you MUST modify in g_ICARUScb.c as well.
//Token defines
enum
{
	TK_BLOCK_START = TK_USERDEF,
	TK_BLOCK_END,
	TK_VECTOR_START,
	TK_VECTOR_END,
	TK_OPEN_PARENTHESIS,
	TK_CLOSED_PARENTHESIS,
	TK_VECTOR,
	TK_GREATER_THAN,
	TK_LESS_THAN,
	TK_EQUALS,
	TK_NOT,

	NUM_USER_TOKENS
};

//ID defines
enum
{
	ID_AFFECT = NUM_USER_TOKENS,
	ID_SOUND,
	ID_MOVE,
	ID_ROTATE,
	ID_WAIT,
	ID_BLOCK_START,
	ID_BLOCK_END,
	ID_SET,
	ID_LOOP,
	ID_LOOPEND,
	ID_PRINT,
	ID_USE,
	ID_FLUSH,
	ID_RUN,
	ID_KILL,
	ID_REMOVE,
	ID_CAMERA,
	ID_GET,
	ID_RANDOM,
	ID_IF,
	ID_ELSE,
	ID_REM,
	ID_TASK,
	ID_DO,
	ID_DECLARE,
	ID_FREE,
	ID_DOWAIT,
	ID_SIGNAL,
	ID_WAITSIGNAL,
	ID_PLAY,

	ID_TAG,
	ID_EOF,
	NUM_IDS
};

//Type defines
enum
{
	//Wait types
	TYPE_WAIT_COMPLETE = NUM_IDS,
	TYPE_WAIT_TRIGGERED,

	//Set types
	TYPE_ANGLES,
	TYPE_ORIGIN,

	//Affect types
	TYPE_INSERT,
	TYPE_FLUSH,

	//Camera types
	TYPE_PAN,
	TYPE_ZOOM,
	TYPE_MOVE,
	TYPE_FADE,
	TYPE_PATH,
	TYPE_ENABLE,
	TYPE_DISABLE,
	TYPE_SHAKE,
	TYPE_ROLL,
	TYPE_TRACK,
	TYPE_DISTANCE,
	TYPE_FOLLOW,

	//Variable type
	TYPE_VARIABLE,

	TYPE_EOF,
	NUM_TYPES
};

enum
{
	MSG_COMPLETED,
	MSG_EOF,
	NUM_MESSAGES,
};

#ifdef __cplusplus
using variable_t = struct variable_s
{
	char	name[MAX_VAR_NAME];
	int		type;
	void* data;
};

typedef std::map< std::string, variable_t* >	variable_m;
typedef std::vector < variable_t* > variable_v;

//CInterpreter

class CInterpreter
{
public:

	CInterpreter();
	~CInterpreter();

	int GetSet(void);			//Handles the set() function

	int	GetTag(CBlock* block);		//Handles the tag() identifier
	int GetVector(CBlock* block);

	int GetType(char* get);

	int GetString(CBlock*);			//Attempts to match and retrieve the value of a string token
	int	GetInteger(CBlock*);		//Attempts to match and retrieve the value of a int token
	int GetFloat(CBlock*);		//Attempts to match and retrieve the value of a float token

	int GetID(char*);	//Attempts to match and interpret an identifier

	static keywordArray_t* GetSymbols() { return reinterpret_cast<keywordArray_t*>(&m_symbolKeywords); }	//Returns the interpreter's symbol table
	static keywordArray_t* GetIDs() { return reinterpret_cast<keywordArray_t*>(&m_IDKeywords); }	//Returns the interpreter's ID table
	static keywordArray_t* GetTypes() { return reinterpret_cast<keywordArray_t*>(&m_typeKeywords); }		//Returns the interpreter's type table

protected:

	int Error(char*, ...);			//Prints an error message

	CTokenizer* m_tokenizer;			//Pointer to the tokenizer
	CBlockStream* m_blockStream;		//Pointer to the block stream

	variable_v	m_vars;
	variable_m	m_varMap;

	std::string	m_sCurrentLine;				// used in IBIze error reporting for more clarity
	std::string	m_sCurrentFile;				// full-pathed name of .TXT file (needed because of above, which affects parsestreams)
	int		m_iCurrentLine;				// also needed now because of 'm_sCurrentLine'
	int		m_iBadCBlockNumber;			// used for final app return code (NZ = err)

	static keywordArray_t	m_symbolKeywords[];		//Symbols
	static keywordArray_t	m_IDKeywords[];			//Identifiers
	static keywordArray_t	m_typeKeywords[];			//Types
	static keywordArray_t	m_conditionalKeywords[];	//Conditional
};
#endif //__cplusplus
