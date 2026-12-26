#pragma once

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

// Task Manager header file

#include "qcommon/q_shared.h"

constexpr auto MAX_TASK_NAME = 64;
constexpr auto TASKFLAG_NORMAL = 0x00000000;
#else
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

// Task Manager header file

#include <map>
#include <string>

#include "icarus/sequencer.h"
class CSequencer;

#define MAX_TASK_NAME	64

#define TASKFLAG_NORMAL	0x00000000
#endif
constexpr int RUNAWAY_LIMIT = 256;

enum
{
	TASK_RETURN_COMPLETE,
	TASK_RETURN_FAILED,
};

enum
{
	TASK_OK,
	TASK_FAILED,
	TASK_START,
	TASK_END,
};

// CTask

class CTask
{
public:
	CTask();
	~CTask();

	static CTask* Create(int guid, CBlock* block);

	void Free(void) const;

	unsigned int GetTimeStamp(void) const { return m_timeStamp; }
	CBlock* GetBlock(void) const { return m_block; }
	int GetGUID(void) const { return m_id; }
	int GetID(void) const { return m_block->GetBlockID(); }

	void SetTimeStamp(const unsigned int timeStamp) { m_timeStamp = timeStamp; }
	void SetBlock(CBlock* block) { m_block = block; }
	void SetGUID(const int id) { m_id = id; }

#ifdef SP_GAME
	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return IGameInterface::GetGame()->Malloc(size);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		IGameInterface::GetGame()->Free(pRawData);
	}
#endif

protected:
	int m_id = 0;
	unsigned int m_timeStamp = 0;
	CBlock* m_block = nullptr;
};

// CTaskGroup

class CTaskGroup
{
public:
	using taskCallback_m = std::map<int, bool>;

	CTaskGroup(void);
	~CTaskGroup(void);

	void Init(void);

	int Add(const CTask* task);

	void SetGUID(int guid);
	void SetParent(CTaskGroup* group) { m_parent = group; }

#ifdef SP_GAME
	bool Complete() const { return m_numCompleted == m_completedTasks.size(); }

	bool MarkTaskComplete(int id);

	CTaskGroup* GetParent() const { return m_parent; }
	int GetGUID() const { return m_GUID; }

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return IGameInterface::GetGame()->Malloc(size);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		IGameInterface::GetGame()->Free(pRawData);
	}
#else
	bool Complete(void) const { return m_numCompleted == static_cast<int>(m_completedTasks.size()); }

	bool MarkTaskComplete(int id);

	CTaskGroup* GetParent(void) const { return m_parent; }
	int GetGUID(void) const { return m_GUID; }
#endif

	//protected:

	taskCallback_m m_completedTasks;

	CTaskGroup* m_parent;

#ifdef SP_GAME
	unsigned int m_numCompleted;
	int m_GUID;
};

// CTaskManager
class CSequencer;
#else
	int m_numCompleted;
	int m_GUID;
};
#endif

// CTaskManager

class CTaskManager
{
	using taskID_m = std::map<int, CTask*>;
	using taskGroupName_m = std::map<std::string, CTaskGroup*>;
	using taskGroupID_m = std::map<int, CTaskGroup*>;
	using taskGroup_v = std::vector<CTaskGroup*>;
	using tasks_l = std::list<CTask*>;

public:
	CTaskManager();
	~CTaskManager();

#ifdef SP_GAME
	int GetID() const;
#endif
	static CTaskManager* Create(void);

	CBlock* GetCurrentTask(void);

	int Init(CSequencer* owner);
	int Free(void);

	static int Flush(void);
#ifdef SP_GAME
	int SetCommand(CBlock* command, int type, const CIcarus* icarus);
	int Completed(int id);

	int Update(CIcarus* icarus);
	int IsRunning() const { return !m_tasks.empty(); };
	bool IsResident() const { return m_resident; };

	CTaskGroup* AddTaskGroup(const char* name, const CIcarus* icarus);
	CTaskGroup* GetTaskGroup(const char* name, const CIcarus* icarus);
	CTaskGroup* GetTaskGroup(int id, const CIcarus* icarus);

	int MarkTask(int id, int operation, const CIcarus* icarus);
	CBlock* RecallTask();

	void Save();
	void Load(CIcarus* icarus);

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return IGameInterface::GetGame()->Malloc(size);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		IGameInterface::GetGame()->Free(pRawData);
	}

protected:
	int Go(CIcarus* icarus); //Heartbeat function called once per game frame
	int CallbackCommand(const CTask* task, int return_code, CIcarus* icarus);
#else
	int SetCommand(CBlock* command, int type);
	int Completed(int id);

	int Update(void);
	qboolean IsRunning(void) const;

	CTaskGroup* AddTaskGroup(const char* name);
	CTaskGroup* GetTaskGroup(const char* name);
	CTaskGroup* GetTaskGroup(int id);

	int MarkTask(int id, int operation);
	CBlock* RecallTask(void);

	static void Save(void);
	static void Load(void);

protected:
	int Go(void); //Heartbeat function called once per game frame
	int CallbackCommand(CTask* task, int returnCode);
#endif

	static inline bool Check(int target_id, const CBlock* block, int member_num);

#ifdef SP_GAME
	static int GetVector(int ent_id, CBlock* block, int& member_num, vec3_t& value, CIcarus* icarus);
	static int GetFloat(int ent_id, const CBlock* block, int& member_num, float& value, const CIcarus* icarus);
	static int Get(int ent_id, CBlock* block, int& member_num, char** value, CIcarus* icarus);
#else
	int GetVector(int entID, CBlock* block, int& memberNum, vector_t& value);
	int GetFloat(int entID, const CBlock* block, int& memberNum, float& value) const;
	int Get(int entID, CBlock* block, int& memberNum, char** value);
#endif

	int PushTask(CTask* task, int flag);
	CTask* PopTask(int flag);

	// Task functions
#ifdef SP_GAME
	int Rotate(const CTask* task, CIcarus* icarus) const;
	int Remove(const CTask* task, CIcarus* icarus);
	int Camera(const CTask* task, CIcarus* icarus);
	int Print(const CTask* task, CIcarus* icarus);
	int Sound(const CTask* task, CIcarus* icarus);
	int Move(const CTask* task, CIcarus* icarus) const;
	int Kill(const CTask* task, CIcarus* icarus);
	int Set(const CTask* task, CIcarus* icarus) const;
	int Use(const CTask* task, CIcarus* icarus);
	int DeclareVariable(const CTask* task, CIcarus* icarus);
	int FreeVariable(const CTask* task, CIcarus* icarus);
	int Signal(const CTask* task, CIcarus* icarus);
	int Play(const CTask* task, CIcarus* icarus) const;

	int Wait(const CTask* task, bool& completed, CIcarus* icarus);
	int WaitSignal(const CTask* task, bool& completed, CIcarus* icarus) const;

	static int SaveCommand(const CBlock* block);

	// Variables

	CSequencer* m_owner;
	int m_ownerID;

	CTaskGroup* m_curGroup;

	taskGroup_v m_taskGroups;
	tasks_l m_tasks;

	int m_GUID;
	int m_count;
#else
	int Rotate(CTask* task);
	int Remove(CTask* task);
	int Camera(CTask* task);
	int Print(CTask* task);
	int Sound(CTask* task);
	int Move(CTask* task);
	int Kill(CTask* task);
	int Set(CTask* task);
	int Use(CTask* task);
	int DeclareVariable(CTask* task);
	int FreeVariable(CTask* task);
	int Signal(CTask* task);
	int Play(CTask* task);

	int Wait(CTask* task, bool& completed);
	int WaitSignal(CTask* task, bool& completed);

	int SaveCommand(CBlock* block) const;

	// Variables

	CSequencer* m_owner = nullptr;
	int m_ownerID = 0;

	CTaskGroup* m_curGroup = nullptr;

	taskGroup_v m_taskGroups = {};
	tasks_l m_tasks = {};

	int m_GUID = 0;
	int m_count = 0;
#endif

	taskGroupName_m m_taskGroupNameMap;
	taskGroupID_m m_taskGroupIDMap;

#ifdef SP_GAME
	bool m_resident;

	int m_id;
#else
	bool m_resident = false;
#endif

	//CTask	*m_waitTask;		//Global pointer to the current task that is waiting for callback completion
};
