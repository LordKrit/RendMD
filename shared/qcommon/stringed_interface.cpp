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

// Filename:-	stringed_interface.cpp
//
// This file contains functions that StringEd wants to call to do things like load/save, they can be modified
//	for use ingame, but must remain functionally the same...
//
//  Please try and put modifications for whichever games this is used for inside #defines, so I can copy the same file
//		into each project.
//

//////////////////////////////////////////////////
//
// stuff common to all qcommon files...
#include "server/server.h"
#include "qcommon/q_shared.h"
#include "qcommon/qcommon.h"
//
//////////////////////////////////////////////////

#include "qcommon/stringed_interface.h"
#include "qcommon/stringed_ingame.h"

#include <string>

#ifdef _STRINGED
#include <stdlib.h>
#include <memory.h>
#include "generic.h"
#endif

// (2026-12-16) Umlauts written in UTF-8. A .str saved as UTF-8 holds an a-umlaut as two bytes (C3 A4), which the fonts
// draw as two letters - so MD's German texts wrote "ae", "ue", "ss" instead. The fonts carry umlauts, sharp s and accents as one byte
// each (Latin-1, as JKA's own German files are written), so for the Latin-1 languages the text is turned into that
// here, typographic quotes, dashes and the ellipsis into plain ones. Latin-1 files come through unchanged (their
// umlauts are single bytes, never these two-byte pairs). Returns the new length.
static int SE_Utf8ToLatin1(const char* psFileName, unsigned char* psText, const int iLen)
{
	static const char* const psLatin1Languages[] = { "/english/", "/german/", "/french/", "/spanish/", "/italian/" };
	char sName[MAX_OSPATH];
	Q_strncpyz(sName, psFileName, sizeof sName);
	Q_strlwr(sName);
	for (char* p = sName; *p; p++)
	{
		if (*p == '\\')
		{
			*p = '/';
		}
	}
	bool bLatin1 = false;
	for (const char* psLanguage : psLatin1Languages)
	{
		if (strstr(sName, psLanguage))
		{
			bLatin1 = true;
		}
	}
	if (!bLatin1)
	{
		return iLen;
	}

	const unsigned char* r = psText;
	const unsigned char* const pEnd = psText + iLen;
	unsigned char* w = psText;
	if (iLen >= 3 && r[0] == 0xEF && r[1] == 0xBB && r[2] == 0xBF)
	{
		r += 3; // UTF-8 byte order mark
	}
	while (r < pEnd)
	{
		if (r + 1 < pEnd && (r[0] == 0xC2 || r[0] == 0xC3) && (r[1] & 0xC0) == 0x80)
		{
			*w++ = static_cast<unsigned char>((r[0] & 0x03) << 6 | (r[1] & 0x3F)); // U+0080..U+00FF
			r += 2;
		}
		else if (r + 2 < pEnd && r[0] == 0xE2 && r[1] == 0x80)
		{
			switch (r[2])
			{
			case 0x93: case 0x94: // en and em dash
				*w++ = '-';
				break;
			case 0x98: case 0x99: case 0x9A: // single quotes
				*w++ = '\'';
				break;
			case 0x9C: case 0x9D: case 0x9E: // double quotes, the German low one too
				*w++ = '"';
				break;
			case 0xA6: // ellipsis
				*w++ = '.';
				*w++ = '.';
				*w++ = '.';
				break;
			default:
				*w++ = r[0];
				*w++ = r[1];
				*w++ = r[2];
				break;
			}
			r += 3;
		}
		else
		{
			*w++ = *r++;
		}
	}
	*w = '\0';
	return static_cast<int>(w - psText);
}

// this just gets the binary of the file into memory, so I can parse it. Called by main SGE loader
//
//  returns either char * of loaded file, else NULL for failed-to-open...
//
unsigned char* SE_LoadFileData(const char* psFileName, int* piLoadedLength /* = 0 */)
{
	unsigned char* psReturn = nullptr;
	if (piLoadedLength)
	{
		*piLoadedLength = 0;
	}

#ifdef _STRINGED
	if (psFileName[1] == ':')
	{
		// full-path filename...
		//
		FILE* fh = fopen(psFileName, "rb");
		if (fh)
		{
			long lLength = filesize(fh);

			if (lLength > 0)
			{
				psReturn = (unsigned char*)malloc(lLength + 1);
				if (psReturn)
				{
					int iBytesRead = fread(psReturn, 1, lLength, fh);
					if (iBytesRead != lLength)
					{
						// error reading file!!!...
						//
						free(psReturn);
						psReturn = NULL;
					}
					else
					{
						psReturn[lLength] = '\0';
						if (piLoadedLength)
						{
							*piLoadedLength = iBytesRead;
						}
					}
					fclose(fh);
				}
			}
		}
	}
	else
#endif
	{
		// local filename, so prepend the base dir etc according to game and load it however (from PAK?)
		//
		unsigned char* pvLoadedData = nullptr;
		const int iLen = FS_ReadFile(psFileName, reinterpret_cast<void**>(&pvLoadedData));

		if (iLen > 0)
		{
			psReturn = pvLoadedData;
			const int iTextLen = SE_Utf8ToLatin1(psFileName, psReturn, iLen);	// (2026-12-16) umlauts in UTF-8
			if (piLoadedLength)
			{
				*piLoadedLength = iTextLen;
			}
		}
	}

	return psReturn;
}

// called by main SGE code after loaded data has been parsedinto internal structures...
//
void SE_FreeFileDataAfterLoad(unsigned char* psLoadedFile)
{
#ifdef _STRINGED
	if (psLoadedFile)
	{
		free(psLoadedFile);
	}
#else
	if (psLoadedFile)
	{
		FS_FreeFile(psLoadedFile);
	}
#endif
}

#ifndef _STRINGED
// quake-style method of doing things since their file-list code doesn't have a 'recursive' flag...
//
int giFilesFound;

static void SE_R_ListFiles(const char* psExtension, const char* psDir, std::string& strResults)
{
	//	Com_Printf(va("Scanning Dir: %s\n",psDir));

	int numSysFiles = 0, i = 0, numdirs = 0;

	char** dirFiles = FS_ListFiles(psDir, "/", &numdirs);
	for (i = 0; i < numdirs; i++)
	{
		if (dirFiles[i][0] && dirFiles[i][0] != '.') // skip blanks, plus ".", ".." etc
		{
			char sDirName[MAX_QPATH];
			Com_sprintf(sDirName, sizeof sDirName, "%s/%s", psDir, dirFiles[i]);
			//
			// for some reason the quake filesystem in this game now returns an extra slash on the end,
			//	didn't used to. Sigh...
			//
			if (sDirName[strlen(sDirName) - 1] == '/')
			{
				sDirName[strlen(sDirName) - 1] = '\0';
			}
			SE_R_ListFiles(psExtension, sDirName, strResults);
		}
	}

	char** sysFiles = FS_ListFiles(psDir, psExtension, &numSysFiles);
	for (i = 0; i < numSysFiles; i++)
	{
		char sFilename[MAX_QPATH];
		Com_sprintf(sFilename, sizeof sFilename, "%s/%s", psDir, sysFiles[i]);

		//		Com_Printf("%sFound file: %s",!i?"\n":"",sFilename);

		strResults += sFilename;
		strResults += ';';
		giFilesFound++;

		// read it in...
		//
		/*		byte *pbData = NULL;
				int iSize = FS_ReadFile( sFilename, (void **)&pbData);

				if (pbData)
				{
					FS_FreeFile( pbData );
				}
		*/
	}
	FS_FreeFileList(sysFiles);
	FS_FreeFileList(dirFiles);
}
#endif

// replace this with a call to whatever your own code equivalent is.
//
// expected result is a ';'-delineated string (including last one) containing file-list search results
//
int SE_BuildFileList(const char* psStartDir, std::string& strResults)
{
#ifndef _STRINGED
	giFilesFound = 0;
	strResults = "";

	SE_R_ListFiles(sSE_INGAME_FILE_EXTENSION, psStartDir, strResults);

	return giFilesFound;
#else
	// .ST files...
	//
	int iFilesFound = BuildFileList(va("%s\\*%s", psStartDir, sSE_INGAME_FILE_EXTENSION),	// LPCSTR psPathAndFilter,
		true					// bool bRecurseSubDirs
	);

	extern string strResult;
	strResults = strResult;
	return iFilesFound;
#endif
}

/////////////////////// eof ///////////////////////