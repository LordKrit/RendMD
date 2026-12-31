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

// Script Command Sequencer
//
//	-- jweier

// this include must remain at the top of every Icarus CPP file
#include "icarus/StdAfx.h"
#include "icarus/IcarusImplementation.h"

#include "icarus/blockstream.h"
#include "icarus/sequence.h"
#include "icarus/taskmanager.h"
#include "icarus/sequencer.h"

// g_pazaak.cpp: a pazaak challenge question before this run( ) (true: wait on the signal "pazaak_challenge" first)
bool G_Pazaak_HoldRun(int entNum, const char* script);

#define S_FAILED(a) (a!=SEQ_OK)

#define STL_ITERATE( a, b )		for ( a = b.begin(); a != b.end(); ++a )
#define STL_INSERT( a, b )		a.insert( a.end(), b );

// Save/Load restructuring.
// Date: 10/29/02
// By: Aurelio Reis
// Purpose: In an effort to reduce file size and overhead, it was decided that
// using a chunks for EVERYTHING is vastly inefficient and wasteful. Thus, the saving
// is now primary focused on saving large chunks with *expected* data read from there.

// Sequencer

CSequencer::CSequencer() : m_ownerID(0), m_taskManager(nullptr)
{
	static int unique_id = 1;
	m_id = unique_id++;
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

// Script Command Sequencer
//
//	-- jweier

// this include must remain at the top of every Icarus CPP file
#include "icarus/icarus.h"

#include "assert.h"
#include <algorithm>

// Sequencer

CSequencer::CSequencer(void)
{
	m_owner = nullptr;
	m_ownerID = 0;
	m_ie = nullptr;
	m_taskManager = nullptr;
#endif

	m_numCommands = 0;

	m_curStream = nullptr;
	m_curSequence = nullptr;

	m_elseValid = 0;
	m_elseOwner = nullptr;

	m_curGroup = nullptr;
}

#ifdef SP_GAME
CSequencer::~CSequencer()
= default;
#else
CSequencer::~CSequencer(void)
{
	Free(); //Safe even if already freed
}
#endif

/*
========================
Create

Static creation function
========================
*/
CSequencer* CSequencer::Create()
{
	const auto sequencer = new CSequencer;

	return sequencer;
}

/*
========================
Init

Initializes the sequencer
========================
*/
#ifdef SP_GAME
int CSequencer::Init(const int owner_id, CTaskManager * task_manager)
{
	m_ownerID = owner_id;
	m_taskManager = task_manager;

	return SEQ_OK;
}
#else
int CSequencer::Init(const int ownerID, interface_export_t * ie, CTaskManager * task_manager, ICARUS_Instance * i_icarus)
{
	m_ownerID = ownerID;
	m_owner = i_icarus;
	m_taskManager = task_manager;
	m_ie = ie;

	return SEQ_OK;
}
#endif

/*
========================
Free

Releases all resources and re-inits the sequencer
========================
*/
#ifdef SP_GAME
void CSequencer::Free(CIcarus * icarus)
{
#else
int CSequencer::Free(void)
{
#endif
	//Flush the sequences

	for (auto sli = m_sequences.begin(); sli != m_sequences.end(); ++sli)
	{
#ifdef SP_GAME
		icarus->DeleteSequence(*sli);
#else
		m_owner->DeleteSequence(*sli);
#endif
	}
	m_sequences.clear();

	m_taskSequences.clear();

	//Clean up any other info
	m_numCommands = 0;
	m_curSequence = nullptr;

	while (!m_streamsCreated.empty())
	{
		const bstream_t* stream_to_del = m_streamsCreated.back();
		DeleteStream(stream_to_del);
	}

#ifdef SP_GAME
	delete this;
#else
	return SEQ_OK;
#endif
}

/*
-------------------------
Flush
-------------------------
*/
#ifdef SP_GAME
int CSequencer::Flush(CSequence * owner, CIcarus * icarus)
{
#else
int CSequencer::Flush(CSequence * owner)
{
#endif
	if (owner == nullptr)
		return SEQ_FAILED;

#ifdef SP_GAME
	Recall(icarus);
#else
	Recall();
#endif

	//Flush the sequences
	for (auto sli = m_sequences.begin(); sli != m_sequences.end();)
	{
#ifdef SP_GAME
		if (*sli == owner || owner->HasChild(*sli) || (*sli)->HasFlag(CSequence::SQ_PENDING) || (*sli)->
			HasFlag(CSequence::SQ_TASK))
		{
			++sli;
			continue;
		}

		//Remove it from the map
		//m_sequenceMap.erase( (*sli)->GetID() );

		//Delete it, and remove all references
		RemoveSequence(*sli, icarus);
		icarus->DeleteSequence(*sli);
#else
		if (*sli == owner || owner->HasChild(*sli) || (*sli)->HasFlag(SQ_PENDING) || (*sli)->HasFlag(SQ_TASK))
		{
			++sli;
			continue;
		}

		//Delete it, and remove all references
		RemoveSequence(*sli);
		m_owner->DeleteSequence(*sli);
#endif

		//Delete from the sequence list and move on
		sli = m_sequences.erase(sli);
	}

	//Make sure this owner knows it's now the root sequence
	owner->SetParent(nullptr);
	owner->SetReturn(nullptr);

	return SEQ_OK;
}

/*
========================
AddStream

Creates a stream for parsing
========================
*/
bstream_t* CSequencer::AddStream()
{
	const auto stream = new bstream_t; //deleted in Route()
	stream->stream = new CBlockStream; //deleted in Route()
	stream->last = m_curStream;

	m_streamsCreated.push_back(stream);

	return stream;
}

/*
========================
DeleteStream

Deletes parsing stream
========================
*/
void CSequencer::DeleteStream(const bstream_t * bstream)
{
	const auto finder = std::find(m_streamsCreated.begin(), m_streamsCreated.end(), bstream);
	if (finder != m_streamsCreated.end())
	{
		m_streamsCreated.erase(finder);
	}

	bstream->stream->Free();

	delete bstream->stream;
	delete bstream;

	bstream = nullptr;
}

/*
-------------------------
AddTaskSequence
-------------------------
*/

void CSequencer::AddTaskSequence(CSequence * sequence, CTaskGroup * group)
{
	m_taskSequences[group] = sequence;
}

/*
-------------------------
GetTaskSequence
-------------------------
*/

CSequence* CSequencer::GetTaskSequence(CTaskGroup * group)
{
	const auto tsi = m_taskSequences.find(group);

	if (tsi == m_taskSequences.end())
		return nullptr;

	return (*tsi).second;
}

/*
========================
AddSequence

Creates and adds a sequence to the sequencer
========================
*/
#ifdef SP_GAME
CSequence* CSequencer::AddSequence(CIcarus * icarus)
{
	const auto sequence = icarus->GetSequence();
#else
CSequence* CSequencer::AddSequence(void)
{
	CSequence* sequence = m_owner->GetSequence();
#endif

	assert(sequence);
	if (sequence == nullptr)
		return nullptr;

	//The rest is handled internally to the class
	//m_sequenceMap[ sequence->GetID() ] = sequence;

	// OLD STUFF!
	//Add it to the list
	m_sequences.insert(m_sequences.end(), sequence);

	//FIXME: Temp fix
#ifdef SP_GAME
	sequence->SetFlag(CSequence::SQ_PENDING);
#else
	sequence->SetFlag(SQ_PENDING);
#endif

	return sequence;
}

#ifdef SP_GAME
CSequence* CSequencer::AddSequence(CSequence * parent, CSequence * return_seq, const int flags, CIcarus * icarus)
{
	const auto sequence = icarus->GetSequence();
#else
CSequence* CSequencer::AddSequence(CSequence * parent, CSequence * return_seq, const int flags)
{
	CSequence* sequence = m_owner->GetSequence();
#endif

	assert(sequence);
	if (sequence == nullptr)
		return nullptr;

	//The rest is handled internally to the class
	//	m_sequenceMap[ sequence->GetID() ] = sequence;

	// OLD STUFF!
	//Add it to the list
	m_sequences.insert(m_sequences.end(), sequence);

	sequence->SetFlags(flags);
	sequence->SetParent(parent);
	sequence->SetReturn(return_seq);

	return sequence;
}

/*
========================
GetSequence

Retrieves a sequence by its ID
========================
*/

CSequence* CSequencer::GetSequence(const int id)
{
	/*	sequenceID_m::iterator mi;

		mi = m_sequenceMap.find( id );

		if ( mi == m_sequenceMap.end() )
			return NULL;

		return (*mi).second;*/
#ifdef SP_GAME
	sequence_l::iterator iter_seq;
	STL_ITERATE(iter_seq, m_sequences)
	{
		if ((*iter_seq)->GetID() == id)
			return *iter_seq;
#else
	sequence_l::iterator iterSeq;
	STL_ITERATE(iterSeq, m_sequences)
	{
		if ((*iterSeq)->GetID() == id)
			return *iterSeq;
#endif
	}

	return nullptr;
	}

/*
-------------------------
Interrupt
-------------------------
*/
void CSequencer::Interrupt()
{
	CBlock* command = m_taskManager->GetCurrentTask();

	if (command == nullptr)
		return;

	//Save it
#ifdef SP_GAME
	PushCommand(command, CSequence::PUSH_BACK);
#else
	PushCommand(command, PUSH_BACK);
#endif
}

/*
========================
Run

Runs a script
========================
*/
#ifdef SP_GAME
int CSequencer::Run(char* buffer, const long size, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();

	Recall(icarus);
#else
int CSequencer::Run(char* buffer, const long size)
{
	Recall();
#endif

	//Create a new stream
	bstream_t* block_stream = AddStream();

	//Open the stream as an IBI stream
	if (!block_stream->stream->Open(buffer, size))
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "invalid stream");
		return SEQ_FAILED;
	}

	CSequence* sequence = AddSequence(nullptr, m_curSequence, CSequence::SQ_COMMON, icarus);

	// Interpret the command blocks and route them properly
	if (S_FAILED(Route(sequence, block_stream, icarus)))
	{
#else
		m_ie->I_DPrintf(WL_ERROR, "invalid stream");
		return SEQ_FAILED;
	}

	CSequence* sequence = AddSequence(nullptr, m_curSequence, SQ_COMMON);

	// Interpret the command blocks and route them properly
	if (S_FAILED(Route(sequence, block_stream)))
	{
#endif
		//Error code is set inside of Route()
		return SEQ_FAILED;
	}

	return SEQ_OK;
}

/*
========================
ParseRun

Parses a user triggered run command
========================
*/
#ifdef SP_GAME
int CSequencer::ParseRun(CBlock * block, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
	char* buffer = nullptr;
	char newname[CIcarus::MAX_STRING_SIZE];
#else
int CSequencer::ParseRun(CBlock * block)
{
	char* buffer = nullptr;
	char newname[MAX_STRING_SIZE];
#endif

	//Get the name and format it
	COM_StripExtension(static_cast<char*>(block->GetMemberData(0)), newname, sizeof newname);

	//Get the file from the game engine
#ifdef SP_GAME
	const int buffer_size = game->LoadFile(newname, reinterpret_cast<void**>(&buffer));

	if (buffer_size <= 0)
	{
		game->DebugPrint(IGameInterface::WL_ERROR, "'%s' : could not open file\n",
			static_cast<char*>(block->GetMemberData(0)));
		block->Free(icarus);
#else
	const int buffer_size = m_ie->I_LoadFile(newname, reinterpret_cast<void**>(&buffer));

	if (buffer_size <= 0)
	{
		m_ie->I_DPrintf(WL_ERROR, "'%s' : could not open file\n", static_cast<char*>(block->GetMemberData(0)));
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	//Create a new stream for this file
	bstream_t* new_stream = AddStream();

	//Begin streaming the file
	if (!new_stream->stream->Open(buffer, buffer_size))
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "invalid stream");
		block->Free(icarus);
#else
		m_ie->I_DPrintf(WL_ERROR, "invalid stream");
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	//Create a new sequence
#ifdef SP_GAME
	CSequence* new_sequence = AddSequence(m_curSequence, m_curSequence, CSequence::SQ_RUN | CSequence::SQ_PENDING,
		icarus);
#else
	CSequence* new_sequence = AddSequence(m_curSequence, m_curSequence, SQ_RUN | SQ_PENDING);
#endif

	m_curSequence->AddChild(new_sequence);

	// Interpret the command blocks and route them properly
#ifdef SP_GAME
	if (S_FAILED(Route(new_sequence, new_stream, icarus)))
	{
		//Error code is set inside of Route()
		block->Free(icarus);
#else
	if (S_FAILED(Route(new_sequence, new_stream)))
	{
#endif
		//Error code is set inside of Route()
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	m_curSequence = m_curSequence->GetReturn();

	assert(m_curSequence);

#ifdef SP_GAME
	block->Write(CIcarus::TK_FLOAT, static_cast<float>(new_sequence->GetID()), icarus);
	PushCommand(block, CSequence::PUSH_FRONT);
#else
	block->Write(TK_FLOAT, static_cast<float>(new_sequence->GetID()));
	PushCommand(block, PUSH_FRONT);
#endif

	return SEQ_OK;
	}

/*
========================
ParseIf

Parses an if statement
========================
*/
#ifdef SP_GAME
int CSequencer::ParseIf(CBlock * block, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();

	//Create the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, CSequence::SQ_CONDITIONAL, icarus);
#else
int CSequencer::ParseIf(CBlock * block, bstream_t * bstream)
{
	//Create the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, SQ_CONDITIONAL);
#endif

	assert(sequence);
	if (sequence == nullptr)
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "ParseIf: failed to allocate container sequence");
		block->Free(icarus);
#else
		m_ie->I_DPrintf(WL_ERROR, "ParseIf: failed to allocate container sequence");
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	m_curSequence->AddChild(sequence);

	//Add a unique conditional identifier to the block for reference later
#ifdef SP_GAME
	block->Write(CIcarus::TK_FLOAT, static_cast<float>(sequence->GetID()), icarus);

	//Push this onto the stack to mark the conditional entrance
	PushCommand(block, CSequence::PUSH_FRONT);

	//Recursively obtain the conditional body
	Route(sequence, bstream, icarus);
#else
	block->Write(TK_FLOAT, static_cast<float>(sequence->GetID()));

	//Push this onto the stack to mark the conditional entrance
	PushCommand(block, PUSH_FRONT);

	//Recursively obtain the conditional body
	Route(sequence, bstream);
#endif

	m_elseValid = 2;
	m_elseOwner = block;

	return SEQ_OK;
}

/*
========================
ParseElse

Parses an else statement
========================
*/
#ifdef SP_GAME
int CSequencer::ParseElse(CBlock * block, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
	//The else is not retained
	block->Free(icarus);
	delete block;
	block = nullptr;

	//Create the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, CSequence::SQ_CONDITIONAL, icarus);

	assert(sequence);
	if (sequence == nullptr)
	{
		game->DebugPrint(IGameInterface::WL_ERROR, "ParseIf: failed to allocate container sequence");
#else
int CSequencer::ParseElse(const CBlock * block, bstream_t * bstream)
{
	//The else is not retained
	delete block;
	block = nullptr;

	//Create the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, SQ_CONDITIONAL);

	assert(sequence);
	if (sequence == nullptr)
	{
		m_ie->I_DPrintf(WL_ERROR, "ParseIf: failed to allocate container sequence");
#endif
		return SEQ_FAILED;
	}

	m_curSequence->AddChild(sequence);

	//Add a unique conditional identifier to the block for reference later
	if (m_elseOwner == nullptr)
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "Invalid 'else' found!\n");
		return SEQ_FAILED;
	}

	m_elseOwner->Write(CIcarus::TK_FLOAT, static_cast<float>(sequence->GetID()), icarus);

	m_elseOwner->SetFlag(BF_ELSE);

	//Recursively obtain the conditional body
	Route(sequence, bstream, icarus);

	m_elseValid = 0;
	m_elseOwner = nullptr;

	return SEQ_OK;
}
#else
		m_ie->I_DPrintf(WL_ERROR, "Invalid 'else' found!\n");
		return SEQ_FAILED;
	}

	m_elseOwner->Write(TK_FLOAT, static_cast<float>(sequence->GetID()));

	m_elseOwner->SetFlag(BF_ELSE);

	//Recursively obtain the conditional body
	Route(sequence, bstream);

	m_elseValid = 0;
	m_elseOwner = nullptr;

	return SEQ_OK;
}
#endif

/*
========================
ParseLoop

Parses a loop command
========================
*/
#ifdef SP_GAME
int CSequencer::ParseLoop(CBlock * block, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
	int member_num = 0;

	//Set the parent
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, CSequence::SQ_LOOP | CSequence::SQ_RETAIN,
		icarus);
#else
int CSequencer::ParseLoop(CBlock * block, bstream_t * bstream)
{
	int member_num = 0;

	//Set the parent
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, SQ_LOOP | SQ_RETAIN);
#endif

	assert(sequence);
	if (sequence == nullptr)
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "ParseLoop : failed to allocate container sequence");
		block->Free(icarus);
#else
		m_ie->I_DPrintf(WL_ERROR, "ParseLoop : failed to allocate container sequence");
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	m_curSequence->AddChild(sequence);

	//Set the number of iterations of this sequence

	const CBlockMember* bm = block->GetMember(member_num++);

#ifdef SP_GAME
	if (bm->GetID() == CIcarus::ID_RANDOM)
	{
#else
	if (bm->GetID() == ID_RANDOM)
	{
#endif
		//Parse out the random number
		const float min = *static_cast<float*>(block->GetMemberData(member_num++));
		const float max = *static_cast<float*>(block->GetMemberData(member_num++));

#ifdef SP_GAME
		const int r_iter = static_cast<int>(game->Random(min, max));
#else
		const int r_iter = static_cast<int>(m_ie->I_Random(min, max));
#endif
		sequence->SetIterations(r_iter);
	}
	else
	{
		sequence->SetIterations(static_cast<int>(*static_cast<float*>(bm->GetData())));
	}

	//Add a unique loop identifier to the block for reference later
#ifdef SP_GAME
	block->Write(CIcarus::TK_FLOAT, static_cast<float>(sequence->GetID()), icarus);

	//Push this onto the stack to mark the loop entrance
	PushCommand(block, CSequence::PUSH_FRONT);

	//Recursively obtain the loop
	Route(sequence, bstream, icarus);
#else
	block->Write(TK_FLOAT, static_cast<float>(sequence->GetID()));

	//Push this onto the stack to mark the loop entrance
	PushCommand(block, PUSH_FRONT);

	//Recursively obtain the loop
	Route(sequence, bstream);
#endif

	return SEQ_OK;
	}

/*
========================
AddAffect

Adds a sequence that is saved until the affect is called by the parent
========================
*/
#ifdef SP_GAME
int CSequencer::AddAffect(const bstream_t * bstream, const int retain, int* id, CIcarus * icarus)
{
	CSequence* sequence = AddSequence(icarus);
	bstream_t new_stream{};

	sequence->SetFlag(CSequence::SQ_AFFECT | CSequence::SQ_PENDING);

	if (retain)
		sequence->SetFlag(CSequence::SQ_RETAIN);
#else
int CSequencer::AddAffect(const bstream_t * bstream, const int retain, int* id)
{
	CSequence* sequence = AddSequence();
	bstream_t new_stream{};

	sequence->SetFlag(SQ_AFFECT | SQ_PENDING);

	if (retain)
		sequence->SetFlag(SQ_RETAIN);
#endif

	//This will be replaced once it's actually used, but this will restore the route state properly
	sequence->SetReturn(m_curSequence);

	//We need this as a temp holder
	new_stream.last = m_curStream;
	new_stream.stream = bstream->stream;

#ifdef SP_GAME
	if S_FAILED(Route(sequence, &new_stream, icarus))
	{
#else
	if S_FAILED(Route(sequence, &new_stream))
	{
#endif
		return SEQ_FAILED;
	}

	*id = sequence->GetID();

	sequence->SetReturn(nullptr);

	return SEQ_OK;
	}

/*
========================
ParseAffect

Parses an affect command
========================
*/
#ifdef SP_GAME
int CSequencer::ParseAffect(CBlock * block, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CSequencer::ParseAffect(CBlock * block, bstream_t * bstream)
{
#endif
	CSequencer* stream_sequencer = nullptr;
	int ret = 0;

	const auto entname = static_cast<char*>(block->GetMemberData(0));
#ifdef SP_GAME
	int ent = game->GetByName(entname);

	if (ent < 0) // if there wasn't a valid entname in the affect, we need to check if it's a get command
	{
#else
	const sharedEntity_t* ent = m_ie->I_GetEntityByName(entname);

	if (!ent) // if there wasn't a valid entname in the affect, we need to check if it's a get command
	{
#endif
		//try to parse a 'get' command that is embeded in this 'affect'

		char* p1 = nullptr;
		//
		//	Get the first parameter (this should be the get)
		//
		const CBlockMember* bm = block->GetMember(0);
		const int id = bm->GetID();

		switch (id)
		{
			// these 3 cases probably aren't necessary
#ifdef SP_GAME
		case CIcarus::TK_STRING:
		case CIcarus::TK_IDENTIFIER:
		case CIcarus::TK_CHAR:
#else
		case TK_STRING:
		case TK_IDENTIFIER:
		case TK_CHAR:
#endif
			p1 = static_cast<char*>(bm->GetData());
			break;

#ifdef SP_GAME
		case CIcarus::ID_GET:
#else
		case ID_GET:
#endif
		{
			//get( TYPE, NAME )
			const int type = static_cast<int>(*static_cast<float*>(block->GetMemberData(1)));
			const char* name = static_cast<char*>(block->GetMemberData(2));

			switch (type) // what type are they attempting to get
			{
#ifdef SP_GAME
			case CIcarus::TK_STRING:
				//only string is acceptable for affect, store result in p1
				if (game->GetString(m_ownerID, name, &p1) == false)
				{
					block->Free(icarus);
#else
			case TK_STRING:
				//only string is acceptable for affect, store result in p1
				if (m_ie->I_GetString(m_ownerID, type, name, &p1) == false)
				{
#endif
					delete block;
					block = nullptr;
					return false;
				}
				break;
			default:
				//FIXME: Make an enum id for the error...
#ifdef SP_GAME
				game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on affect _1");
				block->Free(icarus);
#else
				m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on affect _1");
#endif
				delete block;
				block = nullptr;
				return false;
				}

			break;
			}

		default:
			//FIXME: Make an enum id for the error...
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on affect _2");
			block->Free(icarus);
#else
			m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on affect _2");
#endif
			delete block;
			block = nullptr;
			return false;
		} //end id switch

		if (p1)
		{
#ifdef SP_GAME
			ent = game->GetByName(p1);
		}
		if (ent < 0)
		{
			// a valid entity name was not returned from the get command
			game->DebugPrint(IGameInterface::WL_WARNING, "'%s' : invalid affect() target\n", p1 ? p1 : "(no name)"); // the name was missing: %s read garbage and crashed (2026-10-24)
		}
		} // end if(!ent)

	if (ent >= 0)
	{
		const int sequencerID = game->CreateIcarus(ent);
		stream_sequencer = icarus->FindSequencer(sequencerID);
#else
			ent = m_ie->I_GetEntityByName(p1);
	}
		if (!ent)
		{
			// a valid entity name was not returned from the get command
			m_ie->I_DPrintf(WL_WARNING, "'%s' : invalid affect() target\n", p1 ? p1 : "(no name)"); // the name was missing: %s read garbage and crashed (2026-10-24)
		}
	} // end if(!ent)

	if (ent)
	{
		stream_sequencer = gSequencers[ent->s.number]; //ent->sequencer;
#endif
	}

	if (stream_sequencer == nullptr)
	{
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_WARNING, "'%s' : invalid affect() target\n", entname);
#else
		m_ie->I_DPrintf(WL_WARNING, "'%s' : invalid affect() target\n", entname);
#endif

		//Fast-forward out of this affect block onto the next valid code
		CSequence* back_seq = m_curSequence;

#ifdef SP_GAME
		const auto trash_seq = icarus->GetSequence();
		Route(trash_seq, bstream, icarus);
		Recall(icarus);
		DestroySequence(trash_seq, icarus);
		m_curSequence = back_seq;
		block->Free(icarus);
#else
		CSequence* trash_seq = m_owner->GetSequence();
		Route(trash_seq, bstream);
		Recall();
		DestroySequence(trash_seq);
		m_curSequence = back_seq;
#endif
		delete block;
		block = nullptr;
		return SEQ_OK;
	}

#ifdef SP_GAME
	if S_FAILED(stream_sequencer->AddAffect(bstream, m_curSequence->HasFlag(CSequence::SQ_RETAIN), &ret, icarus))
	{
		block->Free(icarus);
#else
	if S_FAILED(stream_sequencer->AddAffect(bstream, (int)m_curSequence->HasFlag(SQ_RETAIN), &ret))
	{
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	//Hold onto the id for later use
	//FIXME: If the target sequence is freed, what then?		(!suspect!)
#ifdef SP_GAME
	block->Write(CIcarus::TK_FLOAT, static_cast<float>(ret), icarus);

	PushCommand(block, CSequence::PUSH_FRONT);
#else
	block->Write(TK_FLOAT, static_cast<float>(ret));

	PushCommand(block, PUSH_FRONT);
#endif
	/*
	//Don't actually do these right now, we're just pre-processing (parsing) the affect
	if( ent )
	{	// ents need to update upon being affected
		ent->taskManager->Update();
	}
	*/

	return SEQ_OK;
	}

/*
-------------------------
ParseTask
-------------------------
*/
#ifdef SP_GAME
int CSequencer::ParseTask(CBlock * block, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();

	//Setup the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, CSequence::SQ_TASK | CSequence::SQ_RETAIN, icarus);
#else
int CSequencer::ParseTask(const CBlock * block, bstream_t * bstream)
{
	//Setup the container sequence
	CSequence* sequence = AddSequence(m_curSequence, m_curSequence, SQ_TASK | SQ_RETAIN);
#endif
	m_curSequence->AddChild(sequence);

	//Get the name of this task for reference later
	const auto task_name = static_cast<const char*>(block->GetMemberData(0));

	//Get a new task group from the task manager
#ifdef SP_GAME
	CTaskGroup* group = m_taskManager->AddTaskGroup(task_name, icarus);

	if (group == nullptr)
	{
		game->DebugPrint(IGameInterface::WL_ERROR, "error : unable to allocate a new task group");
		block->Free(icarus);
#else
	CTaskGroup* group = m_taskManager->AddTaskGroup(task_name);

	if (group == nullptr)
	{
		m_ie->I_DPrintf(WL_ERROR, "error : unable to allocate a new task group");
#endif
		delete block;
		block = nullptr;
		return SEQ_FAILED;
	}

	//The current group is set to this group, all subsequent commands (until a block end) will fall into this task group
	group->SetParent(m_curGroup);
	m_curGroup = group;

	//Keep an association between this task and the container sequence
	AddTaskSequence(sequence, group);

#ifdef SP_GAME
	block->Free(icarus);
	delete block;
	block = nullptr;

	//Recursively obtain the loop
	Route(sequence, bstream, icarus);
#else
	delete block;
	block = nullptr;

	//Recursively obtain the loop
	Route(sequence, bstream);
#endif

	return SEQ_OK;
	}

/*
========================
Route

Properly handles and routes commands to the sequencer
========================
*/

//FIXME: Re-entering this code will produce unpredictable results if a script has already been routed and is running currently

//FIXME: A sequencer cannot properly affect itself
#ifdef SP_GAME
int CSequencer::Route(CSequence * sequence, bstream_t * bstream, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CSequencer::Route(CSequence * sequence, bstream_t * bstream)
{
#endif
	CBlock* block = nullptr;

	//Take the stream as the current stream
	m_curStream = bstream;
	CBlockStream* stream = bstream->stream;

	m_curSequence = sequence;

	//Obtain all blocks
	while (stream->BlockAvailable())
	{
		block = new CBlock; //deleted in Free()
#ifdef SP_GAME
		stream->ReadBlock(block, icarus);

		//TEMP: HACK!
		if (m_elseValid)
			m_elseValid--;

		switch (block->GetBlockID())
		{
			//Marks the end of a blocked section
		case CIcarus::ID_BLOCK_END:

			//Save this as a pre-process marker
			PushCommand(block, CSequence::PUSH_FRONT);

			if (m_curSequence->HasFlag(CSequence::SQ_RUN) || m_curSequence->HasFlag(CSequence::SQ_AFFECT))
			{
				//Go back to the last stream
				m_curStream = bstream->last;
			}

			if (m_curSequence->HasFlag(CSequence::SQ_TASK))
			{
#else
		stream->ReadBlock(block);

		//TEMP: HACK!
		if (m_elseValid)
			m_elseValid--;

		switch (block->GetBlockID())
		{
			//Marks the end of a blocked section
		case ID_BLOCK_END:

			//Save this as a pre-process marker
			PushCommand(block, PUSH_FRONT);

			if (m_curSequence->HasFlag(SQ_RUN) || m_curSequence->HasFlag(SQ_AFFECT))
			{
				//Go back to the last stream
				m_curStream = bstream->last;
			}

			if (m_curSequence->HasFlag(SQ_TASK))
			{
#endif
				//Go back to the last stream
				m_curStream = bstream->last;
				m_curGroup = m_curGroup->GetParent();
			}

			m_curSequence = m_curSequence->GetReturn();

			return SEQ_OK;

			//Affect pre-processor
#ifdef SP_GAME
		case CIcarus::ID_AFFECT:

			if S_FAILED(ParseAffect(block, bstream, icarus))
				return SEQ_FAILED;

			break;

			//Run pre-processor
		case CIcarus::ID_RUN:

			if S_FAILED(ParseRun(block, icarus))
				return SEQ_FAILED;

			break;

			//Loop pre-processor
		case CIcarus::ID_LOOP:

			if S_FAILED(ParseLoop(block, bstream, icarus))
				return SEQ_FAILED;

			break;

			//Conditional pre-processor
		case CIcarus::ID_IF:

			if S_FAILED(ParseIf(block, bstream, icarus))
				return SEQ_FAILED;

			break;

		case CIcarus::ID_ELSE:

			if (m_elseValid == 0)
			{
				game->DebugPrint(IGameInterface::WL_ERROR, "Invalid 'else' found!\n");
				return SEQ_FAILED;
			}

			if S_FAILED(ParseElse(block, bstream, icarus))
				return SEQ_FAILED;

			break;

		case CIcarus::ID_TASK:

			if S_FAILED(ParseTask(block, bstream, icarus))
				return SEQ_FAILED;

			break;

			//FIXME: For now this is to catch problems, but can ultimately be removed
		case CIcarus::ID_WAIT:
		case CIcarus::ID_PRINT:
		case CIcarus::ID_SOUND:
		case CIcarus::ID_MOVE:
		case CIcarus::ID_ROTATE:
		case CIcarus::ID_SET:
		case CIcarus::ID_USE:
		case CIcarus::ID_REMOVE:
		case CIcarus::ID_KILL:
		case CIcarus::ID_FLUSH:
		case CIcarus::ID_CAMERA:
		case CIcarus::ID_DO:
		case CIcarus::ID_DECLARE:
		case CIcarus::ID_FREE:
		case CIcarus::ID_SIGNAL:
		case CIcarus::ID_WAITSIGNAL:
		case CIcarus::ID_PLAY:

			//Commands go directly into the sequence without pre-process
			PushCommand(block, CSequence::PUSH_FRONT);
			break;

			//Error
		default:

			game->DebugPrint(IGameInterface::WL_ERROR, "'%d' : invalid block ID", block->GetBlockID());

			return SEQ_FAILED;
		}
			}

	//Check for a run sequence, it must be marked
	if (m_curSequence->HasFlag(CSequence::SQ_RUN))
	{
		block = new CBlock;
		block->Create(CIcarus::ID_BLOCK_END);
		PushCommand(block, CSequence::PUSH_FRONT); //mark the end of the run

		/*
		//Free the stream
		m_curStream = bstream->last;
		DeleteStream( bstream );
		*/

		return SEQ_OK;
	}

	//Check to start the communication
	if (bstream->last == nullptr && m_numCommands > 0)
	{
		//Everything is routed, so get it all rolling
		Prime(m_taskManager, PopCommand(CSequence::POP_BACK), icarus);
	}

	m_curStream = bstream->last;

	//Free the stream
	DeleteStream(bstream);

	return SEQ_OK;
		}
#else
		case ID_AFFECT:

			if S_FAILED(ParseAffect(block, bstream))
				return SEQ_FAILED;

			break;

			//Run pre-processor
		case ID_RUN:

			if S_FAILED(ParseRun(block))
				return SEQ_FAILED;

			break;

			//Loop pre-processor
		case ID_LOOP:

			if S_FAILED(ParseLoop(block, bstream))
				return SEQ_FAILED;

			break;

			//Conditional pre-processor
		case ID_IF:

			if S_FAILED(ParseIf(block, bstream))
				return SEQ_FAILED;

			break;

		case ID_ELSE:

			//TODO: Emit warning
			if (m_elseValid == 0)
			{
				m_ie->I_DPrintf(WL_ERROR, "Invalid 'else' found!\n");
				return SEQ_FAILED;
			}

			if S_FAILED(ParseElse(block, bstream))
				return SEQ_FAILED;

			break;

		case ID_TASK:

			if S_FAILED(ParseTask(block, bstream))
				return SEQ_FAILED;

			break;

			//FIXME: For now this is to catch problems, but can ultimately be removed
		case ID_WAIT:
		case ID_PRINT:
		case ID_SOUND:
		case ID_MOVE:
		case ID_ROTATE:
		case ID_SET:
		case ID_USE:
		case ID_REMOVE:
		case ID_KILL:
		case ID_FLUSH:
		case ID_CAMERA:
		case ID_DO:
		case ID_DECLARE:
		case ID_FREE:
		case ID_SIGNAL:
		case ID_WAITSIGNAL:
		case ID_PLAY:

			//Commands go directly into the sequence without pre-process
			PushCommand(block, PUSH_FRONT);
			break;

			//Error
		default:

			m_ie->I_DPrintf(WL_ERROR, "'%d' : invalid block ID", block->GetBlockID());

			return SEQ_FAILED;
	}
}

	//Check for a run sequence, it must be marked
	if (m_curSequence->HasFlag(SQ_RUN))
	{
		block = new CBlock;
		block->Create(ID_BLOCK_END);
		PushCommand(block, PUSH_FRONT); //mark the end of the run

		/*
		//Free the stream
		m_curStream = bstream->last;
		DeleteStream( bstream );
		*/

		return SEQ_OK;
	}

	//Check to start the communication
	if (bstream->last == nullptr && m_numCommands > 0)
	{
		//Everything is routed, so get it all rolling
		Prime(m_taskManager, PopCommand(POP_BACK));
	}

	m_curStream = bstream->last;

	//Free the stream
	DeleteStream(bstream);

	return SEQ_OK;
}
#endif

/*
========================
CheckRun

Checks for run command pre-processing
========================
*/

//Directly changes the parameter to avoid excess push/pop
#ifdef SP_GAME
void CSequencer::CheckRun(CBlock * *command, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
void CSequencer::CheckRun(CBlock * *command)
{
#endif
	CBlock* block = *command;

	if (block == nullptr)
		return;

	//Check for a run command
#ifdef SP_GAME
	if (block->GetBlockID() == CIcarus::ID_RUN)
	{
		if (!m_curSequence->HasFlag(CSequence::SQ_RETAIN)
			&& G_Pazaak_HoldRun(m_ownerID, static_cast<char*>(block->GetMemberData(0))))
		{
			// A pazaak challenge question first (g_pazaak.cpp): the run waits behind a waitsignal, and comes
			// again once the signal is given (after the answer, or the match); it is not held twice
			PushCommand(block, CSequence::PUSH_BACK);
			CBlock* wait = new CBlock;
			wait->Create(CIcarus::ID_WAITSIGNAL);
			wait->Write(CIcarus::TK_STRING, "pazaak_challenge", icarus);
			*command = wait;
			return;
		}
#else
	if (block->GetBlockID() == ID_RUN)
	{
#endif

		const int id = static_cast<int>(*static_cast<float*>(block->GetMemberData(1)));

#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_DEBUG, "%4d run( \"%s\" ); [%d]", m_ownerID,
			static_cast<char*>(block->GetMemberData(0)), game->GetTime());

		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		m_ie->I_DPrintf(WL_DEBUG, "%4d run( \"%s\" ); [%d]", m_ownerID, static_cast<char*>(block->GetMemberData(0)),
			m_ie->I_GetTime());

		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;

			*command = nullptr;
		}

		m_curSequence = GetSequence(id);

		//TODO: Emit warning
		assert(m_curSequence);
		if (m_curSequence == nullptr)
		{
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find 'run' sequence!\n");
#else
			m_ie->I_DPrintf(WL_ERROR, "Unable to find 'run' sequence!\n");
#endif
			* command = nullptr;
			return;
		}

		if (m_curSequence->GetNumCommands() > 0)
		{
#ifdef SP_GAME
			* command = PopCommand(CSequence::POP_BACK);

			Prep(command, icarus); //Account for any other pre-processes
			return;
		}

		return;
		}

	//Check for the end of a run
	if (block->GetBlockID() == CIcarus::ID_BLOCK_END && m_curSequence->HasFlag(CSequence::SQ_RUN))
	{
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
			* command = PopCommand(POP_BACK);

			Prep(command); //Account for any other pre-processes
			return;
		}

		return;
	}

	//Check for the end of a run
	if (block->GetBlockID() == ID_BLOCK_END && m_curSequence->HasFlag(SQ_RUN))
	{
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		m_curSequence = ReturnSequence(m_curSequence);

		if (m_curSequence && m_curSequence->GetNumCommands() > 0)
		{
#ifdef SP_GAME
			* command = PopCommand(CSequence::POP_BACK);

			Prep(command, icarus); //Account for any other pre-processes
#else
			* command = PopCommand(POP_BACK);

			Prep(command); //Account for any other pre-processes
#endif
		}

		//FIXME: Check this...
	}
	}

/*
-------------------------
EvaluateConditional
-------------------------
*/

//FIXME: This function will be written better later once the functionality of the ideas here are tested
#ifdef SP_GAME
int CSequencer::EvaluateConditional(CBlock * block, CIcarus * icarus) const
{
	IGameInterface* game = icarus->GetGame();
	CBlockMember* bm = nullptr;
	char temp_string1[128]{}, temp_string2[128]{};
	vec3_t vec{};
#else
int CSequencer::EvaluateConditional(CBlock * block) const
{
	CBlockMember* bm = nullptr;
	char temp_string1[128], tempString2[128];
	vector_t vec{};
#endif
	int id = 0, i = 0, oper = 0, member_num = 0;
	char* p1 = nullptr, * p2 = nullptr;
	int t1 = 0, t2 = 0;

	//
	//	Get the first parameter
	//

	bm = block->GetMember(member_num++);
	id = bm->GetID();

	t1 = id;

	switch (id)
	{
#ifdef SP_GAME
	case CIcarus::TK_FLOAT:
		sprintf(static_cast<char*>(temp_string1), "%.3f", *static_cast<float*>(bm->GetData()));
#else
	case TK_FLOAT:
		Com_sprintf(temp_string1, sizeof temp_string1, "%.3f", *static_cast<float*>(bm->GetData()));
#endif
		p1 = static_cast<char*>(temp_string1);
		break;

#ifdef SP_GAME
	case CIcarus::TK_VECTOR:
#else
	case TK_VECTOR:
#endif

		temp_string1[0] = '\0';

		for (i = 0; i < 3; i++)
		{
			bm = block->GetMember(member_num++);
			vec[i] = *static_cast<float*>(bm->GetData());
		}

#ifdef SP_GAME
		sprintf(static_cast<char*>(temp_string1), "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
#else
		Com_sprintf(temp_string1, sizeof temp_string1, "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
#endif
		p1 = static_cast<char*>(temp_string1);

		break;

#ifdef SP_GAME
	case CIcarus::TK_STRING:
	case CIcarus::TK_IDENTIFIER:
	case CIcarus::TK_CHAR:
#else
	case TK_STRING:
	case TK_IDENTIFIER:
	case TK_CHAR:
#endif

		p1 = static_cast<char*>(bm->GetData());
		break;

#ifdef SP_GAME
	case CIcarus::ID_GET:
#else
	case ID_GET:
#endif
	{
		int type = 0;
		char* name = nullptr;

		//get( TYPE, NAME )
		type = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num++)));
		name = static_cast<char*>(block->GetMemberData(member_num++));

		//Get the type returned and hold onto it
		t1 = type;

		switch (type)
		{
#ifdef SP_GAME
		case CIcarus::TK_FLOAT:
		{
			float f_val = 0.0f;

			if (game->GetFloat(m_ownerID, name, &f_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string1), "%.3f", f_val);
#else
		case TK_FLOAT:
		{
			float f_val = 0.0f;

			if (m_ie->I_GetFloat(m_ownerID, type, name, &f_val) == false)
				return false;

			Com_sprintf(temp_string1, sizeof temp_string1, "%.3f", f_val);
#endif
			p1 = static_cast<char*>(temp_string1);
		}

		break;

#ifdef SP_GAME
		case CIcarus::TK_INT:
		{
			float f_val = 0.0f;

			if (game->GetFloat(m_ownerID, name, &f_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string1), "%d", static_cast<int>(f_val));
#else
		case TK_INT:
		{
			float f_val = 0.0f;

			if (m_ie->I_GetFloat(m_ownerID, type, name, &f_val) == false)
				return false;

			Com_sprintf(temp_string1, sizeof temp_string1, "%d", static_cast<int>(f_val));
#endif
			p1 = static_cast<char*>(temp_string1);
		}
		break;

#ifdef SP_GAME
		case CIcarus::TK_STRING:

			if (game->GetString(m_ownerID, name, &p1) == false)
				return false;

			break;

		case CIcarus::TK_VECTOR:
		{
			vec3_t v_val;

			if (game->GetVector(m_ownerID, name, v_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string1), "%.3f %.3f %.3f", v_val[0], v_val[1], v_val[2]);
#else
		case TK_STRING:

			if (m_ie->I_GetString(m_ownerID, type, name, &p1) == false)
				return false;

			break;

		case TK_VECTOR:
		{
			vector_t v_val;

			if (m_ie->I_GetVector(m_ownerID, type, name, v_val) == false)
				return false;

			Com_sprintf(temp_string1, sizeof temp_string1, "%.3f %.3f %.3f", v_val[0], v_val[1], v_val[2]);
#endif
			p1 = static_cast<char*>(temp_string1);
		}

		break;
		default:;
		}

		break;
		}

#ifdef SP_GAME
	case CIcarus::ID_RANDOM:
#else
	case ID_RANDOM:
#endif
	{
		float min = 0.0f, max = 0.0f;
		//FIXME: This will not account for nested Q_flrand(0.0f, 1.0f) statements

		min = *static_cast<float*>(block->GetMemberData(member_num++));
		max = *static_cast<float*>(block->GetMemberData(member_num++));

		//A float value is returned from the function
#ifdef SP_GAME
		t1 = CIcarus::TK_FLOAT;

		sprintf(static_cast<char*>(temp_string1), "%.3f", game->Random(min, max));
#else
		t1 = TK_FLOAT;

		Com_sprintf(temp_string1, sizeof temp_string1, "%.3f", m_ie->I_Random(min, max));
#endif
		p1 = static_cast<char*>(temp_string1);
	}

	break;

#ifdef SP_GAME
	case CIcarus::ID_TAG:
#else
	case ID_TAG:
#endif
	{
		char* name = nullptr;
		float type = 0.0f;

		name = static_cast<char*>(block->GetMemberData(member_num++));
		type = *static_cast<float*>(block->GetMemberData(member_num++));

#ifdef SP_GAME
		t1 = CIcarus::TK_VECTOR;

		if (game->GetTag(m_ownerID, name, static_cast<int>(type), vec) == false)
		{
			game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find tag \"%s\"!\n", name);
			return false;
		}

		sprintf(static_cast<char*>(temp_string1), "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
#else
		t1 = TK_VECTOR;

		//TODO: Emit warning
		if (m_ie->I_GetTag(m_ownerID, name, static_cast<int>(type), vec) == false)
		{
			m_ie->I_DPrintf(WL_ERROR, "Unable to find tag \"%s\"!\n", name);
			return false;
		}

		Com_sprintf(temp_string1, sizeof temp_string1, "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
#endif
		p1 = static_cast<char*>(temp_string1);

		break;
	}

	default:
		//FIXME: Make an enum id for the error...
#ifdef SP_GAME
		game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on conditional");
#else
		m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on conditional");
#endif
		return false;
		}

	//
	//	Get the comparison operator
	//

	bm = block->GetMember(member_num++);
	id = bm->GetID();

	switch (id)
	{
#ifdef SP_GAME
	case CIcarus::TK_EQUALS:
	case CIcarus::TK_GREATER_THAN:
	case CIcarus::TK_LESS_THAN:
	case CIcarus::TK_NOT:
		oper = id;
		break;

	default:
		game->DebugPrint(IGameInterface::WL_ERROR, "Invalid operator type found on conditional!\n");
#else
	case TK_EQUALS:
	case TK_GREATER_THAN:
	case TK_LESS_THAN:
	case TK_NOT:
		oper = id;
		break;

	default:
		m_ie->I_DPrintf(WL_ERROR, "Invalid operator type found on conditional!\n");
#endif
		return false; //FIXME: Emit warning
	}

	//
	//	Get the second parameter
	//

	bm = block->GetMember(member_num++);
	id = bm->GetID();

	t2 = id;

	switch (id)
	{
#ifdef SP_GAME
	case CIcarus::TK_FLOAT:
		sprintf(static_cast<char*>(temp_string2), "%.3f", *static_cast<float*>(bm->GetData()));
		p2 = static_cast<char*>(temp_string2);
		break;

	case CIcarus::TK_VECTOR:

		temp_string2[0] = '\0';
#else
	case TK_FLOAT:
		Com_sprintf(tempString2, sizeof tempString2, "%.3f", *static_cast<float*>(bm->GetData()));
		p2 = static_cast<char*>(tempString2);
		break;

	case TK_VECTOR:

		tempString2[0] = '\0';
#endif

		for (i = 0; i < 3; i++)
		{
			bm = block->GetMember(member_num++);
			vec[i] = *static_cast<float*>(bm->GetData());
		}

#ifdef SP_GAME
		sprintf(static_cast<char*>(temp_string2), "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
		p2 = static_cast<char*>(temp_string2);

		break;

	case CIcarus::TK_STRING:
	case CIcarus::TK_IDENTIFIER:
	case CIcarus::TK_CHAR:
#else
		Com_sprintf(tempString2, sizeof tempString2, "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
		p2 = static_cast<char*>(tempString2);

		break;

	case TK_STRING:
	case TK_IDENTIFIER:
	case TK_CHAR:
#endif

		p2 = static_cast<char*>(bm->GetData());
		break;

#ifdef SP_GAME
	case CIcarus::ID_GET:
#else
	case ID_GET:
#endif
	{
		int type = 0;
		char* name = nullptr;

		//get( TYPE, NAME )
		type = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num++)));
		name = static_cast<char*>(block->GetMemberData(member_num++));

		//Get the type returned and hold onto it
		t2 = type;

		switch (type)
		{
#ifdef SP_GAME
		case CIcarus::TK_FLOAT:
		{
			float f_val = 0.0f;

			if (game->GetFloat(m_ownerID, name, &f_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string2), "%.3f", f_val);
			p2 = static_cast<char*>(temp_string2);
		}

		break;

		case CIcarus::TK_INT:
		{
			float f_val = 0.0f;

			if (game->GetFloat(m_ownerID, name, &f_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string2), "%d", static_cast<int>(f_val));
			p2 = static_cast<char*>(temp_string2);
		}
		break;

		case CIcarus::TK_STRING:

			if (game->GetString(m_ownerID, name, &p2) == false)
				return false;

			break;

		case CIcarus::TK_VECTOR:
		{
			vec3_t v_val;

			if (game->GetVector(m_ownerID, name, v_val) == false)
				return false;

			sprintf(static_cast<char*>(temp_string2), "%.3f %.3f %.3f", v_val[0], v_val[1], v_val[2]);
			p2 = static_cast<char*>(temp_string2);
		}

		break;
		default:;
		}

		break;
	}

	case CIcarus::ID_RANDOM:
#else
		case TK_FLOAT:
		{
			float f_val = 0.0f;

			if (m_ie->I_GetFloat(m_ownerID, type, name, &f_val) == false)
				return false;

			Com_sprintf(tempString2, sizeof tempString2, "%.3f", f_val);
			p2 = static_cast<char*>(tempString2);
		}

		break;

		case TK_INT:
		{
			float f_val = 0.0f;

			if (m_ie->I_GetFloat(m_ownerID, type, name, &f_val) == false)
				return false;

			Com_sprintf(tempString2, sizeof tempString2, "%d", static_cast<int>(f_val));
			p2 = static_cast<char*>(tempString2);
		}
		break;

		case TK_STRING:

			if (m_ie->I_GetString(m_ownerID, type, name, &p2) == false)
				return false;

			break;

		case TK_VECTOR:
		{
			vector_t v_val;

			if (m_ie->I_GetVector(m_ownerID, type, name, v_val) == false)
				return false;

			Com_sprintf(tempString2, sizeof tempString2, "%.3f %.3f %.3f", v_val[0], v_val[1], v_val[2]);
			p2 = static_cast<char*>(tempString2);
		}

		break;
		default:;
	}

		break;
		}

	case ID_RANDOM:
#endif

	{
		float min = 0.0f, max = 0.0f;
		//FIXME: This will not account for nested Q_flrand(0.0f, 1.0f) statements

		min = *static_cast<float*>(block->GetMemberData(member_num++));
		max = *static_cast<float*>(block->GetMemberData(member_num++));

		//A float value is returned from the function
#ifdef SP_GAME
		t2 = CIcarus::TK_FLOAT;

		sprintf(static_cast<char*>(temp_string2), "%.3f", game->Random(min, max));
		p2 = static_cast<char*>(temp_string2);
	}

	break;

	case CIcarus::ID_TAG:
#else
		t2 = TK_FLOAT;

		Com_sprintf(tempString2, sizeof tempString2, "%.3f", m_ie->I_Random(min, max));
		p2 = static_cast<char*>(tempString2);
	}

	break;

	case ID_TAG:
#endif

	{
		char* name = nullptr;
		float type = 0.0f;

		name = static_cast<char*>(block->GetMemberData(member_num++));
		type = *static_cast<float*>(block->GetMemberData(member_num++));

#ifdef SP_GAME
		t2 = CIcarus::TK_VECTOR;

		if (game->GetTag(m_ownerID, name, static_cast<int>(type), vec) == false)
		{
			game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find tag \"%s\"!\n", name);
			return false;
		}

		sprintf(static_cast<char*>(temp_string2), "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
		p2 = static_cast<char*>(temp_string2);

		break;
	}

	default:
		//FIXME: Make an enum id for the error...
		game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on conditional");
		return false;
	}

	return game->Evaluate(t1, p1, t2, p2, oper);
#else
		t2 = TK_VECTOR;

		//TODO: Emit warning
		if (m_ie->I_GetTag(m_ownerID, name, static_cast<int>(type), vec) == false)
		{
			m_ie->I_DPrintf(WL_ERROR, "Unable to find tag \"%s\"!\n", name);
			return false;
		}

		Com_sprintf(tempString2, sizeof tempString2, "%.3f %.3f %.3f", vec[0], vec[1], vec[2]);
		p2 = static_cast<char*>(tempString2);

		break;
}

	default:
		//FIXME: Make an enum id for the error...
		m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on conditional");
		return false;
}

	return m_ie->I_Evaluate(t1, p1, t2, p2, oper);
#endif
	}

/*
========================
CheckIf

Checks for if statement pre-processing
========================
*/
#ifdef SP_GAME
void CSequencer::CheckIf(CBlock * *command, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
void CSequencer::CheckIf(CBlock * *command)
{
#endif
	CBlock* block = *command;

	if (block == nullptr)
		return;

#ifdef SP_GAME
	if (block->GetBlockID() == CIcarus::ID_IF)
	{
		const int ret = EvaluateConditional(block, icarus);
#else
	if (block->GetBlockID() == ID_IF)
	{
		const int ret = EvaluateConditional(block);
#endif

		if (ret /*TRUE*/)
		{
			int success_id = 0;
			if (block->HasFlag(BF_ELSE))
			{
				success_id = static_cast<int>(*static_cast<float*>(block->GetMemberData(block->GetNumMembers() - 2)));
			}
			else
			{
				success_id = static_cast<int>(*static_cast<float*>(block->GetMemberData(block->GetNumMembers() - 1)));
			}

			CSequence* success_seq = GetSequence(success_id);

			//TODO: Emit warning
			assert(success_seq);
			if (success_seq == nullptr)
			{
#ifdef SP_GAME
				game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find conditional success sequence!\n");
				*command = nullptr;
				return;
			}

			//Only save the conditional statement if the calling sequence is retained
			if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
			{
				PushCommand(block, CSequence::PUSH_FRONT);
			}
			else
			{
				block->Free(icarus);
#else
				m_ie->I_DPrintf(WL_ERROR, "Unable to find conditional success sequence!\n");
				*command = nullptr;
				return;
			}

			//Only save the conditional statement if the calling sequence is retained
			if (m_curSequence->HasFlag(SQ_RETAIN))
			{
				PushCommand(block, PUSH_FRONT);
			}
			else
			{
#endif
				delete block;
				block = nullptr;
				*command = nullptr;
			}

			m_curSequence = success_seq;

			//Recursively work out any other pre-processors
#ifdef SP_GAME
			* command = PopCommand(CSequence::POP_BACK);
			Prep(command, icarus);
#else
			* command = PopCommand(POP_BACK);
			Prep(command);
#endif

			return;
		}

		if (ret == false && block->HasFlag(BF_ELSE))
		{
			const int failure_id = static_cast<int>(*static_cast<float*>(block->
				GetMemberData(block->GetNumMembers() - 1)));
			CSequence* failure_seq = GetSequence(failure_id);

			//TODO: Emit warning
			assert(failure_seq);
			if (failure_seq == nullptr)
			{
#ifdef SP_GAME
				game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find conditional failure sequence!\n");
				*command = nullptr;
				return;
			}

			//Only save the conditional statement if the calling sequence is retained
			if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
			{
				PushCommand(block, CSequence::PUSH_FRONT);
			}
			else
			{
				block->Free(icarus);
#else
				m_ie->I_DPrintf(WL_ERROR, "Unable to find conditional failure sequence!\n");
				*command = nullptr;
				return;
			}

			//Only save the conditional statement if the calling sequence is retained
			if (m_curSequence->HasFlag(SQ_RETAIN))
			{
				PushCommand(block, PUSH_FRONT);
			}
			else
			{
#endif
				delete block;
				block = nullptr;
				*command = nullptr;
			}

			m_curSequence = failure_seq;

			//Recursively work out any other pre-processors
#ifdef SP_GAME
			* command = PopCommand(CSequence::POP_BACK);
			Prep(command, icarus);

			return;
		}

		//Only save the conditional statement if the calling sequence is retained
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
			* command = PopCommand(POP_BACK);
			Prep(command);

			return;
		}

		//Only save the conditional statement if the calling sequence is retained
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		//Conditional failed, just move on to the next command
#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);

		return;
	}

	if (block->GetBlockID() == CIcarus::ID_BLOCK_END && m_curSequence->HasFlag(CSequence::SQ_CONDITIONAL))
	{
#else
		* command = PopCommand(POP_BACK);
		Prep(command);

		return;
	}

	if (block->GetBlockID() == ID_BLOCK_END && m_curSequence->HasFlag(SQ_CONDITIONAL))
	{
#endif
		assert(m_curSequence->GetReturn());
		if (m_curSequence->GetReturn() == nullptr)
		{
			*command = nullptr;
			return;
		}

		//Check to retain it
#ifdef SP_GAME
		if (m_curSequence->GetParent()->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		if (m_curSequence->GetParent()->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		//Back out of the conditional and resume the previous sequence
		m_curSequence = ReturnSequence(m_curSequence);

		//This can safely happen
		if (m_curSequence == nullptr)
		{
			*command = nullptr;
			return;
		}

#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
#else
		* command = PopCommand(POP_BACK);
		Prep(command);
#endif
		}
	}

/*
========================
CheckLoop

Checks for loop command pre-processing
========================
*/
#ifdef SP_GAME
void CSequencer::CheckLoop(CBlock * *command, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
void CSequencer::CheckLoop(CBlock * *command)
{
#endif
	CBlock* block = *command;

	if (block == nullptr)
		return;

	//Check for a loop
#ifdef SP_GAME
	if (block->GetBlockID() == CIcarus::ID_LOOP)
	{
#else
	if (block->GetBlockID() == ID_LOOP)
	{
#endif
		int member_num = 0;
		int iterations = 0;
		//Get the loop ID
		const CBlockMember* bm = block->GetMember(member_num++);

#ifdef SP_GAME
		if (bm->GetID() == CIcarus::ID_RANDOM)
		{
#else
		if (bm->GetID() == ID_RANDOM)
		{
#endif
			//Parse out the random number
			const float min = *static_cast<float*>(block->GetMemberData(member_num++));
			const float max = *static_cast<float*>(block->GetMemberData(member_num++));

#ifdef SP_GAME
			iterations = static_cast<int>(game->Random(min, max));
#else
			iterations = static_cast<int>(m_ie->I_Random(min, max));
#endif
		}
		else
		{
			iterations = static_cast<int>(*static_cast<float*>(bm->GetData()));
		}

		const int loop_id = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num++)));

		CSequence* loop = GetSequence(loop_id);

		//TODO: Emit warning
		assert(loop);
		if (loop == nullptr)
		{
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_ERROR, "Unable to find 'loop' sequence!\n");
#else
			m_ie->I_DPrintf(WL_ERROR, "Unable to find 'loop' sequence!\n");
#endif
			* command = nullptr;
			return;
		}

		assert(loop->GetParent());
		if (loop->GetParent() == nullptr)
		{
			*command = nullptr;
			return;
		}

		//Restore the count if it has been lost
		loop->SetIterations(iterations);

		//Only save the loop command if the calling sequence is retained
#ifdef SP_GAME
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		m_curSequence = loop;

		//Recursively work out any other pre-processors
#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);

		return;
		}

	//Check for the end of the loop
	if (block->GetBlockID() == CIcarus::ID_BLOCK_END && m_curSequence->HasFlag(CSequence::SQ_LOOP))
	{
#else
		* command = PopCommand(POP_BACK);
		Prep(command);

		return;
	}

	//Check for the end of the loop
	if (block->GetBlockID() == ID_BLOCK_END && m_curSequence->HasFlag(SQ_LOOP))
	{
#endif
		//We don't want to decrement -1
		if (m_curSequence->GetIterations() > 0)
			m_curSequence->SetIterations(m_curSequence->GetIterations() - 1); //Nice, eh?

		//Either there's another iteration, or it's infinite
		if (m_curSequence->GetIterations() != 0)
		{
			//Another iteration is going to happen, so this will need to be considered again
#ifdef SP_GAME
			PushCommand(block, CSequence::PUSH_FRONT);

			*command = PopCommand(CSequence::POP_BACK);
			Prep(command, icarus);
#else
			PushCommand(block, PUSH_FRONT);

			*command = PopCommand(POP_BACK);
			Prep(command);
#endif

			return;
		}
		assert(m_curSequence->GetReturn());
		if (m_curSequence->GetReturn() == nullptr)
		{
			*command = nullptr;
			return;
		}

		//Check to retain it
#ifdef SP_GAME
		if (m_curSequence->GetParent()->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		if (m_curSequence->GetParent()->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		//Back out of the loop and resume the previous sequence
		m_curSequence = ReturnSequence(m_curSequence);

		//This can safely happen
		if (m_curSequence == nullptr)
		{
			*command = nullptr;
			return;
		}

#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
#else
		* command = PopCommand(POP_BACK);
		Prep(command);
#endif
		}
	}

/*
========================
CheckFlush

Checks for flush command pre-processing
========================
*/
#ifdef SP_GAME
void CSequencer::CheckFlush(CBlock * *command, CIcarus * icarus)
{
#else
void CSequencer::CheckFlush(CBlock * *command)
{
#endif
	CBlock* block = *command;

	if (block == nullptr)
		return;

#ifdef SP_GAME
	if (block->GetBlockID() == CIcarus::ID_FLUSH)
	{
		//Flush the sequence
		Flush(m_curSequence, icarus);

		//Check to retain it
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
	if (block->GetBlockID() == ID_FLUSH)
	{
		//Flush the sequence
		Flush(m_curSequence);

		//Check to retain it
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
#else
		* command = PopCommand(POP_BACK);
		Prep(command);
#endif
	}
		}

/*
========================
CheckAffect

Checks for affect command pre-processing
========================
*/
#ifdef SP_GAME
void CSequencer::CheckAffect(CBlock * *command, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
	CBlock* block = *command;
	int ent = -1;

	if (block == nullptr)
	{
		return;
	}

	if (block->GetBlockID() == CIcarus::ID_AFFECT)
	{
#else
void CSequencer::CheckAffect(CBlock * *command)
{
	CBlock* block = *command;
	const sharedEntity_t* ent = nullptr;

	if (block == nullptr)
	{
		return;
	}

	if (block->GetBlockID() == ID_AFFECT)
	{
#endif
		int member_num = 0;
		CSequencer* sequencer = nullptr;
		const char* entname = static_cast<char*>(block->GetMemberData(member_num++));
#ifdef SP_GAME
		ent = game->GetByName(entname);

		if (ent < 0) // if there wasn't a valid entname in the affect, we need to check if it's a get command
		{
#else
		ent = m_ie->I_GetEntityByName(entname);

		if (!ent) // if there wasn't a valid entname in the affect, we need to check if it's a get command
		{
#endif
			//try to parse a 'get' command that is embeded in this 'affect'

			char* p1 = nullptr;
			//
			//	Get the first parameter (this should be the get)
			//
			const CBlockMember* bm = block->GetMember(0);
			const int id = bm->GetID();

			switch (id)
			{
				// these 3 cases probably aren't necessary
#ifdef SP_GAME
			case CIcarus::TK_STRING:
			case CIcarus::TK_IDENTIFIER:
			case CIcarus::TK_CHAR:
#else
			case TK_STRING:
			case TK_IDENTIFIER:
			case TK_CHAR:
#endif
				p1 = static_cast<char*>(bm->GetData());
				break;

#ifdef SP_GAME
			case CIcarus::ID_GET:
#else
			case ID_GET:
#endif
			{
				//get( TYPE, NAME )
				const int type = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num++)));
				const char* name = static_cast<char*>(block->GetMemberData(member_num++));

				switch (type) // what type are they attempting to get
				{
#ifdef SP_GAME
				case CIcarus::TK_STRING:
					//only string is acceptable for affect, store result in p1
					if (game->GetString(m_ownerID, name, &p1) == false)
					{
						return;
					}
					break;
				default:
					//FIXME: Make an enum id for the error...
					game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on affect _1");
					return;
				}

				break;
			}

			default:
				//FIXME: Make an enum id for the error...
				game->DebugPrint(IGameInterface::WL_ERROR, "Invalid parameter type on affect _2");
				return;
			} //end id switch

			if (p1)
			{
				ent = game->GetByName(p1);
			}
			if (ent < 0)
			{
				// a valid entity name was not returned from the get command
				game->DebugPrint(IGameInterface::WL_WARNING, "'%s' : invalid affect() target\n", p1 ? p1 : "(no name)"); // the name was missing: %s read garbage and crashed (2026-10-24)
			}
		} // end if(!ent)

		if (ent >= 0)
		{
			const int sequencer_id = game->CreateIcarus(ent);
			sequencer = icarus->FindSequencer(sequencer_id);
#else
				case TK_STRING:
					//only string is acceptable for affect, store result in p1
					if (m_ie->I_GetString(m_ownerID, type, name, &p1) == false)
					{
						return;
					}
					break;
				default:
					//FIXME: Make an enum id for the error...
					m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on affect _1");
					return;
		}

				break;
		}

			default:
				//FIXME: Make an enum id for the error...
				m_ie->I_DPrintf(WL_ERROR, "Invalid parameter type on affect _2");
				return;
	} //end id switch

			if (p1)
			{
				ent = m_ie->I_GetEntityByName(p1);
			}
			if (!ent)
			{
				// a valid entity name was not returned from the get command
				m_ie->I_DPrintf(WL_WARNING, "'%s' : invalid affect() target\n", p1 ? p1 : "(no name)"); // the name was missing: %s read garbage and crashed (2026-10-24)
			}
} // end if(!ent)

		if (ent)
		{
			sequencer = gSequencers[ent->s.number]; //ent->sequencer;
#endif
		}
		if (member_num == 0)
		{
			//there was no get, increment manually before next step
			member_num++;
		}
		const int type = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num)));
		const int id = static_cast<int>(*static_cast<float*>(block->GetMemberData(member_num + 1)));

#ifdef SP_GAME
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		//NOTENOTE: If this isn't found, continue on to the next command
		if (sequencer == nullptr)
		{
#ifdef SP_GAME
			* command = PopCommand(CSequence::POP_BACK);
			Prep(command, icarus);
			return;
		}

		sequencer->Affect(id, type, icarus);

		*command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
		if (ent >= 0)
		{
			// ents need to update upon being affected
			const int sequencer_id = game->CreateIcarus(ent);
			const CSequencer* entsequencer = icarus->FindSequencer(sequencer_id);
			CTaskManager* taskmanager = entsequencer->GetTaskManager();
			if (taskmanager)
			{
				taskmanager->Update(icarus);
			}
		}

		return;
		}

	if (block->GetBlockID() == CIcarus::ID_BLOCK_END && m_curSequence->HasFlag(CSequence::SQ_AFFECT))
	{
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
			* command = PopCommand(POP_BACK);
			Prep(command);
			return;
		}

		sequencer->Affect(id, type);

		*command = PopCommand(POP_BACK);
		Prep(command);
		if (ent)
		{
			// ents need to update upon being affected
			//ent->task_manager->Update();
			gTaskManagers[ent->s.number]->Update();
		}

		return;
	}

	if (block->GetBlockID() == ID_BLOCK_END && m_curSequence->HasFlag(SQ_AFFECT))
	{
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		m_curSequence = ReturnSequence(m_curSequence);

		if (m_curSequence == nullptr)
		{
			*command = nullptr;
			return;
		}

#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
		if (ent >= 0)
		{
			// ents need to update upon being affected
			const int sequencer_id = game->CreateIcarus(ent);
			const CSequencer* entsequencer = icarus->FindSequencer(sequencer_id);
			CTaskManager* taskmanager = entsequencer->GetTaskManager();
			if (taskmanager)
			{
				taskmanager->Update(icarus);
			}
#else
		* command = PopCommand(POP_BACK);
		Prep(command);
		if (ent)
		{
			// ents need to update upon being affected
			//ent->task_manager->Update();
			gTaskManagers[ent->s.number]->Update();
#endif
		}
		}
	}

/*
-------------------------
CheckDo
-------------------------
*/
#ifdef SP_GAME
void CSequencer::CheckDo(CBlock * *command, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
void CSequencer::CheckDo(CBlock * *command)
{
#endif
	CBlock* block = *command;

	if (block == nullptr)
		return;

#ifdef SP_GAME
	if (block->GetBlockID() == CIcarus::ID_DO)
	{
#else
	if (block->GetBlockID() == ID_DO)
	{
#endif
		//Get the sequence
		const auto group_name = static_cast<const char*>(block->GetMemberData(0));
#ifdef SP_GAME
		CTaskGroup* group = m_taskManager->GetTaskGroup(group_name, icarus);
#else
		CTaskGroup* group = m_taskManager->GetTaskGroup(group_name);
#endif
		CSequence* sequence = GetTaskSequence(group);

		//TODO: Emit warning
		assert(group);
		if (group == nullptr)
		{
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_ERROR, "ICARUS Unable to find task group \"%s\"!\n", group_name);
#else
			//TODO: Give name/number of entity trying to execute, too
			m_ie->I_DPrintf(WL_ERROR, "ICARUS Unable to find task group \"%s\"!\n", group_name);
#endif
			* command = nullptr;
			return;
		}

		//TODO: Emit warning
		assert(sequence);
		if (sequence == nullptr)
		{
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_ERROR, "ICARUS Unable to find task 'group' sequence!\n", group_name);
			*command = nullptr;
			return;
		}

		//Only save the loop command if the calling sequence is retained
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
			//TODO: Give name/number of entity trying to execute, too
			m_ie->I_DPrintf(WL_ERROR, "ICARUS Unable to find task 'group' sequence!\n", group_name);
			*command = nullptr;
			return;
		}

		//Only save the loop command if the calling sequence is retained
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

		//Set this to our current sequence
		sequence->SetReturn(m_curSequence);
		m_curSequence = sequence;

		group->SetParent(m_curGroup);
		m_curGroup = group;

		//Mark all the following commands as being in the task
#ifdef SP_GAME
		m_taskManager->MarkTask(group->GetGUID(), TASK_START, icarus);

		//Recursively work out any other pre-processors
		*command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);

		return;
	}

	if (block->GetBlockID() == CIcarus::ID_BLOCK_END && m_curSequence->HasFlag(CSequence::SQ_TASK))
	{
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN))
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		m_taskManager->MarkTask(group->GetGUID(), TASK_START);

		//Recursively work out any other pre-processors
		*command = PopCommand(POP_BACK);
		Prep(command);

		return;
		}

	if (block->GetBlockID() == ID_BLOCK_END && m_curSequence->HasFlag(SQ_TASK))
	{
		if (m_curSequence->HasFlag(SQ_RETAIN))
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
			*command = nullptr;
		}

#ifdef SP_GAME
		m_taskManager->MarkTask(m_curGroup->GetGUID(), TASK_END, icarus);
#else
		m_taskManager->MarkTask(m_curGroup->GetGUID(), TASK_END);
#endif
		m_curGroup = m_curGroup->GetParent();

		CSequence* return_seq = ReturnSequence(m_curSequence);
		m_curSequence->SetReturn(nullptr);
		m_curSequence = return_seq;

		if (m_curSequence == nullptr)
		{
			*command = nullptr;
			return;
		}

#ifdef SP_GAME
		* command = PopCommand(CSequence::POP_BACK);
		Prep(command, icarus);
#else
		* command = PopCommand(POP_BACK);
		Prep(command);
#endif
	}
	}

/*
========================
Prep

Handles internal sequencer maintenance
========================
*/
#ifdef SP_GAME
void CSequencer::Prep(CBlock * *command, CIcarus * icarus)
{
	//Check all pre-processes
	CheckAffect(command, icarus);
	CheckFlush(command, icarus);
	CheckLoop(command, icarus);
	CheckRun(command, icarus);
	CheckIf(command, icarus);
	CheckDo(command, icarus);
}
#else
void CSequencer::Prep(CBlock * *command)
{
	//Check all pre-processes
	CheckAffect(command);
	CheckFlush(command);
	CheckLoop(command);
	CheckRun(command);
	CheckIf(command);
	CheckDo(command);
}
#endif

/*
========================
Prime

Starts communication between the task manager and this sequencer
========================
*/
#ifdef SP_GAME
int CSequencer::Prime(CTaskManager * task_manager, CBlock * command, CIcarus * icarus)
{
	Prep(&command, icarus);

	if (command)
	{
		task_manager->SetCommand(command, CSequence::PUSH_BACK, icarus);
	}

	return SEQ_OK;
}
#else
int CSequencer::Prime(CTaskManager * task_manager, CBlock * command)
{
	Prep(&command);

	if (command)
	{
		task_manager->SetCommand(command, PUSH_BACK);
	}

	return SEQ_OK;
}
#endif

/*
========================
Callback

Handles a completed task and returns a new task to be completed
========================
*/
#ifdef SP_GAME
int CSequencer::Callback(CTaskManager * task_manager, CBlock * block, const int return_code, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CSequencer::Callback(CTaskManager * task_manager, CBlock * block, const int return_code)
{
#endif
	CBlock* command = nullptr;

	if (return_code == TASK_RETURN_COMPLETE)
	{
		//There are no more pending commands
		if (m_curSequence == nullptr)
		{
#ifdef SP_GAME
			block->Free(icarus);
#endif
			delete block;
			block = nullptr;
			return SEQ_OK;
		}

		//Check to retain the command
#ifdef SP_GAME
		if (m_curSequence->HasFlag(CSequence::SQ_RETAIN)) //This isn't true for affect sequences...?
		{
			PushCommand(block, CSequence::PUSH_FRONT);
		}
		else
		{
			block->Free(icarus);
#else
		if (m_curSequence->HasFlag(SQ_RETAIN)) //This isn't true for affect sequences...?
		{
			PushCommand(block, PUSH_FRONT);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
		}

		//Check for pending commands
		if (m_curSequence->GetNumCommands() <= 0)
		{
			if (m_curSequence->GetReturn() == nullptr)
				return SEQ_OK;

			m_curSequence = m_curSequence->GetReturn();
		}

#ifdef SP_GAME
		command = PopCommand(CSequence::POP_BACK);
		Prep(&command, icarus);

		if (command)
			task_manager->SetCommand(command, CSequence::PUSH_FRONT, icarus);

		return SEQ_OK;
		}

	//FIXME: This could be more descriptive
	game->DebugPrint(IGameInterface::WL_ERROR, "command could not be called back\n");
#else
		command = PopCommand(POP_BACK);
		Prep(&command);

		if (command)
			task_manager->SetCommand(command, PUSH_FRONT);

		return SEQ_OK;
	}

	//FIXME: This could be more descriptive
	m_ie->I_DPrintf(WL_ERROR, "command could not be called back\n");
#endif
	assert(0);

	return SEQ_FAILED;
}

/*
-------------------------
Recall
-------------------------
*/
#ifdef SP_GAME
int CSequencer::Recall(const CIcarus * icarus)
{
	CBlock* block = nullptr;
#else
int CSequencer::Recall(void)
{
	CBlock* block = nullptr;

	if (!m_taskManager)
	{
		//uh.. ok.
		assert(0);
		return true;
	}
#endif

	while ((block = m_taskManager->RecallTask()) != nullptr)
	{
		if (m_curSequence)
		{
#ifdef SP_GAME
			PushCommand(block, CSequence::PUSH_BACK);
		}
		else
		{
			block->Free(icarus);
#else
			PushCommand(block, PUSH_BACK);
		}
		else
		{
#endif
			delete block;
			block = nullptr;
		}
	}

	return true;
}

/*
-------------------------
Affect
-------------------------
*/
#ifdef SP_GAME
int CSequencer::Affect(const int id, const int type, CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CSequencer::Affect(const int id, const int type)
{
#endif
	CSequence* sequence = GetSequence(id);

	if (sequence == nullptr)
	{
		return SEQ_FAILED;
	}

	switch (type)
	{
#ifdef SP_GAME
	case CIcarus::TYPE_FLUSH:

		//Get rid of all old code
		Flush(sequence, icarus);

		sequence->RemoveFlag(CSequence::SQ_PENDING, true);

		m_curSequence = sequence;

		Prime(m_taskManager, PopCommand(CSequence::POP_BACK), icarus);

		break;

	case CIcarus::TYPE_INSERT:

		Recall(icarus);

		sequence->SetReturn(m_curSequence);

		sequence->RemoveFlag(CSequence::SQ_PENDING, true);

		m_curSequence = sequence;

		Prime(m_taskManager, PopCommand(CSequence::POP_BACK), icarus);

		break;

	default:
		game->DebugPrint(IGameInterface::WL_ERROR, "unknown affect type found");
		break;
	}

	return SEQ_OK;
}
#else
	case TYPE_FLUSH:

		//Get rid of all old code
		Flush(sequence);

		sequence->RemoveFlag(SQ_PENDING, true);

		m_curSequence = sequence;

		Prime(m_taskManager, PopCommand(POP_BACK));

		break;

	case TYPE_INSERT:

		Recall();

		sequence->SetReturn(m_curSequence);

		sequence->RemoveFlag(SQ_PENDING, true);

		m_curSequence = sequence;

		Prime(m_taskManager, PopCommand(POP_BACK));

		break;

	default:
		m_ie->I_DPrintf(WL_ERROR, "unknown affect type found");
		break;
}

	return SEQ_OK;
}
#endif

/*
========================
PushCommand

Pushes a commands onto the current sequence
========================
*/

int CSequencer::PushCommand(CBlock * command, const int flag)
{
	//Make sure everything is ok
	assert(m_curSequence);
	if (m_curSequence == nullptr)
		return SEQ_FAILED;

	m_curSequence->PushCommand(command, flag);
	m_numCommands++;

	//Invalid flag
	return SEQ_OK;
}

/*
========================
PopCommand

Pops a command off the current sequence
========================
*/

CBlock* CSequencer::PopCommand(const int flag)
{
	//Make sure everything is ok
	if (m_curSequence == nullptr)
		return nullptr;

	CBlock* block = m_curSequence->PopCommand(flag);

	if (block != nullptr)
		m_numCommands--;

	return block;
}

/*
-------------------------
RemoveSequence
-------------------------
*/

//NOTENOTE: This only removes references to the sequence, IT DOES NOT FREE THE ALLOCATED MEMORY!  You've be warned! =)
#ifdef SP_GAME
int CSequencer::RemoveSequence(CSequence * sequence, const CIcarus * icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CSequencer::RemoveSequence(CSequence * sequence) const
{
#endif

	const int num_children = sequence->GetNumChildren();

	//Add all the children
	for (int i = 0; i < num_children; i++)
	{
		CSequence* temp = sequence->GetChildByIndex(i);

		//TODO: Emit warning
		assert(temp);
		if (temp == nullptr)
		{
#ifdef SP_GAME
			game->DebugPrint(IGameInterface::WL_WARNING, "Unable to find child sequence on RemoveSequence call!\n");
#else
			m_ie->I_DPrintf(WL_WARNING, "Unable to find child sequence on RemoveSequence call!\n");
#endif
			continue;
		}

		//Remove the references to this sequence
		temp->SetParent(nullptr);
		temp->SetReturn(nullptr);
	}

	return SEQ_OK;
}

#ifdef SP_GAME
int CSequencer::DestroySequence(CSequence * sequence, CIcarus * icarus)
{
	if (!sequence || !icarus)
		return SEQ_FAILED;
#else
int CSequencer::DestroySequence(CSequence * sequence)
{
	if (!sequence)
		return SEQ_FAILED;
#endif

	m_sequences.remove(sequence);

	for (auto tsi = m_taskSequences.begin(); tsi != m_taskSequences.end();)
	{
		if ((*tsi).second == sequence)
		{
			m_taskSequences.erase(tsi++);
		}
		else
		{
			++tsi;
		}
	}

	// Remove this guy from his parents list.
	CSequence* parent = sequence->GetParent();
	if (parent)
	{
		parent->RemoveChild(sequence);
		parent = nullptr;
	}

	int cur_child = sequence->GetNumChildren();
	while (cur_child)
	{
		// Stop if we're about to go negative (invalid index!).
		if (cur_child > 0)
		{
#ifdef SP_GAME
			DestroySequence(sequence->GetChildByIndex(--cur_child), icarus);
		}
		else
			break;
	}

	icarus->DeleteSequence(sequence);
#else
			DestroySequence(sequence->GetChildByIndex(--cur_child));
}
		else
			break;
}

	m_owner->DeleteSequence(sequence);
#endif

	return SEQ_OK;
}

/*
-------------------------
ReturnSequence
-------------------------
*/

inline CSequence* CSequencer::ReturnSequence(CSequence * sequence)
{
	while (sequence->GetReturn())
	{
		assert(sequence != sequence->GetReturn());
		if (sequence == sequence->GetReturn())
			return nullptr;

		sequence = sequence->GetReturn();

		if (sequence->GetNumCommands() > 0)
			return sequence;
	}
	return nullptr;
}

//Save / Load

/*
-------------------------
Save
-------------------------
*/
#ifdef SP_GAME
int CSequencer::Save()
{
	taskSequence_m::iterator ti;
	int num_sequences = 0, id = 0, num_tasks = 0;

	// Data saved here.
	//	Owner Sequence.
	//	Number of Sequences.
	//	Sequences (data).
	//	Taskmanager.
	//	Number of Task Sequences.
	//	Task Sequences (data):
	//				-Task group ID.
	//				-Sequence ID.
	//	Group ID.
	//	Number of Commands.
	//	ID of current Sequence.

	const auto p_icarus = static_cast<CIcarus*>(IIcarusInterface::GetIcarus());

	//Get the number of sequences to save out
	num_sequences = /*m_sequenceMap.size();*/ m_sequences.size();

	//Save out the owner sequence
	p_icarus->BufferWrite(&m_ownerID, sizeof m_ownerID);

	//Write out the number of sequences we need to read
	p_icarus->BufferWrite(&num_sequences, sizeof num_sequences);

	//Second pass, save out all sequences, in order
	auto iter_seq = m_sequences.end();
	STL_ITERATE(iter_seq, m_sequences)
	{
		id = (*iter_seq)->GetID();
		p_icarus->BufferWrite(&id, sizeof id);
	}

	//Save out the taskManager
	m_taskManager->Save();

	//Save out the task sequences mapping the name to the GUIDs
	num_tasks = m_taskSequences.size();
	p_icarus->BufferWrite(&num_tasks, sizeof num_tasks);

	STL_ITERATE(ti, m_taskSequences)
	{
		//Save the task group's ID
		id = (*ti).first->GetGUID();
		p_icarus->BufferWrite(&id, sizeof id);

		//Save the sequence's ID
		id = (*ti).second->GetID();
		p_icarus->BufferWrite(&id, sizeof id);
	}

	const int cur_group_id = m_curGroup == nullptr ? -1 : m_curGroup->GetGUID();

	// Right the group ID.
	p_icarus->BufferWrite(&cur_group_id, sizeof cur_group_id);

	//Output the number of commands
	p_icarus->BufferWrite(&m_numCommands, sizeof m_numCommands);

	//Output the ID of the current sequence
	id = m_curSequence != nullptr ? m_curSequence->GetID() : -1;
	p_icarus->BufferWrite(&id, sizeof id);

	return true;
}

/*
-------------------------
Load
-------------------------
*/
int CSequencer::Load(CIcarus * icarus, IGameInterface * game)
{
	// Data expected/loaded here.
	//	Owner Sequence.
	//	Number of Sequences.
	//	Sequences (data).
	//	Taskmanager.
	//	Number of Task Sequences.
	//	Task Sequences (data):
	//				-Task group ID.
	//				-Sequence ID.
	//	Group ID.
	//	Number of Commands.
	//	ID of current Sequence.

	const auto p_icarus = static_cast<CIcarus*>(IIcarusInterface::GetIcarus());

	//Get the owner of this sequencer
	p_icarus->BufferRead(&m_ownerID, sizeof m_ownerID);

	//Link the entity back to the sequencer
	game->LinkGame(m_ownerID, m_id);

	CSequence* seq = nullptr;
	int num_sequences = 0, seq_id = 0, task_id = 0, num_tasks = 0;

	//Get the number of sequences to read
	p_icarus->BufferRead(&num_sequences, sizeof num_sequences);

	//Read in all the sequences
	for (int i = 0; i < num_sequences; i++)
	{
		p_icarus->BufferRead(&seq_id, sizeof seq_id);

		seq = icarus->GetSequence(seq_id);

		assert(seq);

		STL_INSERT(m_sequences, seq);
	}

	//Setup the task manager
	m_taskManager->Init(this);

	//Load the task manager
	m_taskManager->Load(icarus);

	//Get the number of tasks in the map
	p_icarus->BufferRead(&num_tasks, sizeof num_tasks);

	//Read in, and reassociate the tasks to the sequences
	for (int i = 0; i < num_tasks; i++)
	{
		//Read in the task's ID
		p_icarus->BufferRead(&task_id, sizeof task_id);

		//Read in the sequence's ID
		p_icarus->BufferRead(&seq_id, sizeof seq_id);

		CTaskGroup* task_group = m_taskManager->GetTaskGroup(task_id, icarus);

		assert(task_group);

		seq = icarus->GetSequence(seq_id);

		assert(seq);

		//Associate the values
		m_taskSequences[task_group] = seq;
	}

	int cur_group_id = 0;

	//Get the current task group
	p_icarus->BufferRead(&cur_group_id, sizeof cur_group_id);

	m_curGroup = cur_group_id == -1 ? nullptr : m_taskManager->GetTaskGroup(cur_group_id, icarus);

	//Get the number of commands
	p_icarus->BufferRead(&m_numCommands, sizeof m_numCommands);

	//Get the current sequence
	p_icarus->BufferRead(&seq_id, sizeof seq_id);

	m_curSequence = seq_id != -1 ? icarus->GetSequence(seq_id) : nullptr;

	return true;
}
#else
int CSequencer::Save(void)
{
	return false;
}

/*
-------------------------
Load
-------------------------
*/
int CSequencer::Load(void)
{
	return false;
}
#endif