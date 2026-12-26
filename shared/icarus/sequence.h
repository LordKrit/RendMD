#pragma once

#ifndef SP_GAME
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

// Sequence Header File

#include "icarus/blockstream.h"
#include "icarus/interface.h"
#include "icarus/taskmanager.h"

class ICARUS_Instance;
#endif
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

// Sequence Header File

class CSequence
{
	using sequence_l = std::list<CSequence*>;
#ifndef SP_GAME
	using sequenceID_m = std::map<int, CSequence*>;
#endif
	//	typedef	map	< int, CSequence *> sequenceID_m;
	using block_l = std::list<CBlock*>;

public:
	//Constructors / Destructors
	CSequence(void);
	~CSequence(void);

	//Creation and deletion
	static CSequence* Create(void);
#ifdef SP_GAME
	void Delete(const CIcarus* icarus);
#else
	void Delete(void);
#endif

	//Organization functions
	void AddChild(CSequence*);
	void RemoveChild(CSequence*);

	void SetParent(CSequence*);
	CSequence* GetParent(void) const { return m_parent; }

	//Block manipulation
	CBlock* PopCommand(int);
	int PushCommand(CBlock*, int);

	//Flag utilties
	void SetFlag(int);
	void RemoveFlag(int, bool = false);
	int HasFlag(int) const;
	int GetFlags(void) const { return m_flags; }
	void SetFlags(const int flags) { m_flags = flags; }

	//Various encapsulation utilities
	int GetIterations(void) const { return m_iterations; }
	void SetIterations(const int it) { m_iterations = it; }

	int GetID(void) const { return m_id; }
	void SetID(const int id) { m_id = id; }

	CSequence* GetReturn(void) const { return m_return; }

	void SetReturn(CSequence* sequence);

	int GetNumCommands(void) const { return m_numCommands; }
#ifdef SP_GAME
	int GetNumChildren() const { return m_children.size(); }

	CSequence* GetChildByID(int id);
#else
	int GetNumChildren(void) const { return static_cast<int>(m_children.size()); }
#endif
	CSequence* GetChildByIndex(int i_index);
#ifdef SP_GAME
	bool HasChild(CSequence* sequence);

	int Save();
	int Load(CIcarus* icarus);
#else
	bool HasChild(CSequence* sequence) const;

	void SetOwner(ICARUS_Instance* owner) { m_owner = owner; }

	static int Save(void);
	static int Load(void);
#endif

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
#ifdef SP_GAME
		return IGameInterface::GetGame()->Malloc(size);
#else
		return Z_Malloc(size, TAG_ICARUS3, qtrue);
#endif
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
#ifdef SP_GAME
		IGameInterface::GetGame()->Free(pRawData);
	}

	enum
	{
		SQ_COMMON = 0x00000000,
		//Common one-pass sequence
		SQ_LOOP = 0x00000001,
		//Looping sequence
		SQ_RETAIN = 0x00000002,
		//Inside a looping sequence list, retain the information
		SQ_AFFECT = 0x00000004,
		//Affect sequence
		SQ_RUN = 0x00000008,
		//A run block
		SQ_PENDING = 0x00000010,
		//Pending use, don't free when flushing the sequences
		SQ_CONDITIONAL = 0x00000020,
		//Conditional statement
		SQ_TASK = 0x00000040,
		//Task block
	};

	enum
	{
		POP_FRONT,
		POP_BACK,
		PUSH_FRONT,
		PUSH_BACK
	};

protected:
	static int SaveCommand(const CBlock* block);
	static int LoadCommand(CBlock* block, CIcarus* icarus);
#else
		Z_Free(pRawData);
	}

protected:
	int SaveCommand(const CBlock* block) const;

	ICARUS_Instance* m_owner;
#endif

	//Organization information
	sequence_l m_children;
	//sequenceID_m			m_childrenMap;

	CSequence* m_parent;
	CSequence* m_return;

	//Data information
	block_l m_commands;
	int m_flags;
	int m_iterations;
	int m_id;
	int m_numCommands;
};
