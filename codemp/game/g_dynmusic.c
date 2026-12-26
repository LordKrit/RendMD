//dynamic music code file
#include "g_local.h"
#include "g_dynmusic.h"

DynamicMusicGroup_t DMSData; //holds all our dynamic music data

void LoadDynamicMusicGroup(char* mapname, char* buffer);

void LoadDynamicMusic(void)
{
	// Tries to load dynamic music data for this map.
	fileHandle_t f = 0;

	// FIX: move huge buffer off the stack
	static char buffer[DMS_INFO_SIZE];

	vmCvar_t mapname = { 0 };

	// Open up the dynamic music file
	const int len = trap->FS_Open("ext_data/dms.dat", &f, FS_READ);

	if (!f)
	{
		// file open error
		Com_Printf("LoadDynamicMusic() Error: Couldn't open ext_data/dms.dat\n");
		return;
	}

	if (len >= DMS_INFO_SIZE)
	{
		// file too large for buffer
		Com_Printf("LoadDynamicMusic() Error: dms.dat too big.\n");
		trap->FS_Close(f);
		return;
	}

	// read data into static buffer
	trap->FS_Read(buffer, len, f);

	trap->FS_Close(f);

	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);

	LoadDynamicMusicGroup(mapname.string, buffer);
}

extern int BG_SiegeGetValueGroup(const char* buf, char* group, char* outbuf);

//reads the exit points of one DMS transition ("exit") group the way SP does: every line whose key starts with "time",
//whatever the numbering. The JKA data writes both time0, time1.. and time00, time01..; the lookup of "time%i" found
//none of the time00 kind (14 mission maps never changed between explore and action music), and it returned on the
//9th point, dropping the whole song's transitions. The times are seconds with decimals (46.23 - atoi cut them).
static int DMS_LoadExitPoints(const char* group, int* exitPoints, const char* song)
{
	const char* p = group;
	int num = 0;

	while (*p)
	{
		char key[MAX_QPATH] = { 0 };
		char value[MAX_QPATH] = { 0 };
		int k = 0;
		int v = 0;

		while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '{' || *p == '}')
		{
			p++;
		}
		if (!*p)
		{
			break;
		}
		if (p[0] == '/' && p[1] == '/')
		{
			//comment line
			while (*p && *p != '\n')
			{
				p++;
			}
			continue;
		}

		//one "key value" pair per line
		while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && k < MAX_QPATH - 1)
		{
			key[k++] = *p++;
		}
		key[k] = 0;
		while (*p == ' ' || *p == '\t')
		{
			p++;
		}
		while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && v < MAX_QPATH - 1)
		{
			value[v++] = *p++;
		}
		value[v] = 0;
		while (*p && *p != '\n')
		{
			//rest of the line
			p++;
		}

		if (Q_stricmpn(key, "time", 4) || !value[0])
		{
			continue;
		}
		if (num >= MAX_DMS_EXITPOINTS)
		{
			Com_Printf("LoadDMSSongData Warning: too many exit points in DMS song %s, using the first %i.\n",
				song, MAX_DMS_EXITPOINTS);
			break;
		}
		exitPoints[num++] = (int)(atof(value) * 1000.0f + 0.5f);
	}

	return num;
}

static void LoadDMSSongData(const char* buffer, char* song, DynamicMusicSet_t* songData, char* mapname)
{
	// FIX: move huge buffers off the stack
	static char SongGroup[DMS_INFO_SIZE];
	static char transitionGroup[DMS_INFO_SIZE];

	int numTransitions = 0;
	int numExits = 0;

	BG_SiegeGetValueGroup(buffer, "musicfiles", SongGroup);

	// find our specific song
	if (!BG_SiegeGetValueGroup(SongGroup, song, SongGroup))
	{
		Com_Printf("LoadDMSSongData Error: Couldn't find song data for DMS song %s.\n", song);
		return;
	}

	// convert/store the name of the music file
	strcpy(songData->fileName, va("music/%s/%s.mp3", mapname, song));

	songData->numTransitions = 0; // init the struct's number of transitions.

	// start loading in transition data
	char* transition = strstr(SongGroup, "exit");
	while (transition)
	{
		char Value[MAX_QPATH] = { 0 };

		if (numTransitions >= MAX_DMS_TRANSITIONS)
		{
			// keep the transitions loaded so far
			Com_Printf("LoadDMSSongData Warning: too many transitions for DMS song %s, using the first %i.\n",
				song, MAX_DMS_TRANSITIONS);
			return;
		}

		// setting up the new transition data slot
		songData->Transitions[numTransitions].numExitPoints = 0;

		// grab this transition group
		BG_SiegeGetValueGroup(transition, "exit", transitionGroup);

		// find transition file name
		BG_SiegeGetPairedValue(transitionGroup, "nextfile", Value);
		strcpy(songData->Transitions[numTransitions].fileName,
			va("music/%s/%s.mp3", mapname, Value));

		// load in exit points for this transition file
		numExits = DMS_LoadExitPoints(transitionGroup, songData->Transitions[numTransitions].exitPoints, song);
		songData->Transitions[numTransitions].numExitPoints = numExits;

		// increase the number of transitions in the songData
		songData->numTransitions++;

		numTransitions++;
		numExits = 0;

		// advance the transition pointer past the current exit data group
		transition += 4;
		transition = strstr(transition, "exit");
	}
}

static void LoadLengthforSong(const char* buffer, DynamicMusicSet_t* song)
{
	//load in the song lengths for the given DMS song
	char TempLength[MAX_QPATH] = { 0 };
	char token[MAX_QPATH] = { 0 };
	int transNum = song->numTransitions;

	//get length for the primary song

	//grab the token name
	char* tokenpointer = strrchr(song->fileName, '/');
	tokenpointer++;
	strcpy(token, tokenpointer);
	tokenpointer = strrchr(token, '.');
	*tokenpointer = '\0';

	if (BG_SiegeGetPairedValue(buffer, token, TempLength))
	{
		// exact length like the transitions below (atoi cut 168.138 s to 168 s, and the exit points drifted by that
		// much on every loop of the song)
		song->fileLength = (int)(atof(TempLength) * 1000.0f + 0.5f);
	}
	else
	{
		song->fileLength = 0;
	}

	if (song->fileLength <= 0)
	{
		//no (or bad) length for this music file, use default (a 0 length froze the game in TransitionBetweenState)
		Com_Printf("LoadLengthforSong Warning: Couldn't find length for %s.\n", token);
		song->fileLength = DMS_MUSICFILE_DEFAULT;
	}

	//find the song length for the transitions
	for (; transNum > 0; transNum--)
	{
		//grab pointer
		tokenpointer = strrchr(song->Transitions[transNum - 1].fileName, '/');
		tokenpointer++;
		strcpy(token, tokenpointer);
		tokenpointer = strrchr(token, '.');
		*tokenpointer = '\0';

		if (BG_SiegeGetPairedValue(buffer, token, TempLength))
		{
			song->Transitions[transNum - 1].fileLength = (int)(atof(TempLength) * (float)1000);
		}
		else
		{
			//couldn't find this music file's length, use default
			Com_Printf("LoadLengthforSong Warning: Couldn't find length for %s.\n", token);
			song->Transitions[transNum - 1].fileLength = DMS_MUSICFILE_DEFAULT;
		}
	}
}

//loads in the song lengths for the DMS music files
static void LoadDMSSongLengths(void)
{
	// FIX: move huge buffer off the stack
	static char buffer[DMS_INFO_SIZE];

	fileHandle_t f = 0;

	if (!DMSData.valid)
	{
		// no DMSData means this map doesn't use DMS
		return;
	}

	// Open up the dynamic music file
	const int len = trap->FS_Open(DMS_MUSICLENGTH_FILENAME, &f, FS_READ);

	if (!f)
	{
		Com_Printf("LoadDynamicMusic() Error: Couldn't open ext_data/dms.dat\n");
		return;
	}

	if (len >= DMS_INFO_SIZE)
	{
		Com_Printf("LoadDynamicMusic() Error: dms.dat too big.\n");
		trap->FS_Close(f);
		return;
	}

	// read data into static buffer
	trap->FS_Read(buffer, len, f);

	trap->FS_Close(f);

	if (!BG_SiegeGetValueGroup(buffer, "musiclengths", buffer))
	{
		Com_Printf("LoadDMSSongLengths Error: Couldn't find musiclengths define group in musiclength.dat.\n");
	}

	if (DMSData.actionMusic.valid)
	{
		LoadLengthforSong(buffer, &DMSData.actionMusic);
	}

	if (DMSData.exploreMusic.valid)
	{
		LoadLengthforSong(buffer, &DMSData.exploreMusic);
	}

	if (DMSData.bossMusic.valid)
	{
		LoadLengthforSong(buffer, &DMSData.bossMusic);
	}
}

//loads in the DMS data for this map
void LoadDynamicMusicGroup(char* mapname, char* buffer)
{
	char text[MAX_QPATH] = { 0 };

	// FIX: move huge buffer off the stack
	static char MapMusicGroup[DMS_INFO_SIZE];

	// initialize DMSData
	DMSData.valid = qfalse;
	DMSData.actionMusic.valid = qfalse;
	DMSData.exploreMusic.valid = qfalse;
	DMSData.bossMusic.valid = qfalse;

	BG_SiegeGetValueGroup(buffer, "levelmusic", MapMusicGroup);

	if (!BG_SiegeGetValueGroup(MapMusicGroup, mapname, MapMusicGroup))
	{
		Com_Printf("LoadDynamicMusicGroup Error: Couldn't find DMS entry for this map.\n");
		return;
	}

	if (BG_SiegeGetPairedValue(MapMusicGroup, "uses", text))
	{
		// this map uses the dynamic music set of another map
		LoadDynamicMusicGroup(text, buffer);
		return;
	}

	// we have the dynamic music group for this map
	DMSData.valid = qtrue;
	DMSData.dmDebounceTime = -1;
	DMSData.dmBeatTime = 0;
	DMSData.dmState = DM_AUTO;
	DMSData.olddmState = DM_AUTO;

	if (BG_SiegeGetPairedValue(MapMusicGroup, "explore", text))
	{
		DMSData.exploreMusic.valid = qtrue;
		LoadDMSSongData(buffer, text, &DMSData.exploreMusic, mapname);
	}

	if (BG_SiegeGetPairedValue(MapMusicGroup, "action", text))
	{
		DMSData.actionMusic.valid = qtrue;
		LoadDMSSongData(buffer, text, &DMSData.actionMusic, mapname);
	}

	if (BG_SiegeGetPairedValue(MapMusicGroup, "boss", text))
	{
		DMSData.bossMusic.valid = qtrue;
		LoadDMSSongData(buffer, text, &DMSData.bossMusic, mapname);
	}

	LoadDMSSongLengths();
}

//set the dynamic music system's desired state
void SetDMSState(const int DMSState)
{
	if (DMSData.valid && DMSData.olddmState != DMSState)
	{
		DMSData.dmState = DMSState;
		DMSData.dmDebounceTime = -1;
	}
}
