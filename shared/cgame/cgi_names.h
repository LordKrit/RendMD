/*
===========================================================================
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, MovieDuels contributors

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

// cgi_names.h -- SP's names of the engine calls of the client game, for the files in shared/cgame: MP's are in trap.
#pragma once

#ifndef SP_GAME
#define cgi_AS_AddPrecacheEntry trap->AS_AddPrecacheEntry
#define cgi_AS_GetBModelSound trap->AS_GetBModelSound
#define cgi_AS_ParseSets trap->AS_ParseSets
#define cgi_AddCommand trap->AddCommand
#define cgi_AnyLanguage_ReadCharFromString trap->R_AnyLanguage_ReadCharFromString
#define cgi_Argc trap->Cmd_Argc
#define cgi_Argv trap->Cmd_Argv
#define cgi_CM_BoxTrace trap->CM_BoxTrace
#define cgi_CM_InlineModel trap->CM_InlineModel
#define cgi_CM_LoadMap trap->CM_LoadMap
#define cgi_CM_MarkFragments trap->CM_MarkFragments
#define cgi_CM_NumInlineModels trap->CM_NumInlineModels
#define cgi_CM_PointContents trap->CM_PointContents
#define cgi_CM_RegisterTerrain trap->CM_RegisterTerrain
#define cgi_CM_SnapPVS trap->CM_SnapPVS
#define cgi_CM_TempBoxModel trap->CM_TempBoxModel
#define cgi_CM_TransformedBoxTrace trap->CM_TransformedBoxTrace
#define cgi_CM_TransformedPointContents trap->CM_TransformedPointContents
#define cgi_Cvar_Register trap->Cvar_Register
#define cgi_Cvar_Set trap->Cvar_Set
#define cgi_Cvar_Update trap->Cvar_Update
#define cgi_Error trap->Error
#define cgi_FF_Shake trap->FF_Shake
#define cgi_FS_FCloseFile trap->FS_Close
#define cgi_FS_FOpenFile trap->FS_Open
#define cgi_FS_Read trap->FS_Read
#define cgi_FS_VirtualFile trap->FS_VirtualFile
#define cgi_GetCurrentCmdNumber trap->GetCurrentCmdNumber
#define cgi_GetCurrentSnapshotNumber trap->GetCurrentSnapshotNumber
#define cgi_GetDefaultState trap->GetDefaultState
#define cgi_GetGameState trap->GetGameState
#define cgi_GetGlconfig trap->GetGlconfig
#define cgi_GetServerCommand trap->GetServerCommand
#define cgi_GetSnapshot trap->GetSnapshot
#define cgi_GetUserCmd trap->GetUserCmd
#define cgi_Language_IsAsian trap->R_Language_IsAsian
#define cgi_Language_UsesSpaces trap->R_Language_UsesSpaces
#define cgi_Milliseconds trap->Milliseconds
#define cgi_Printf trap->Printf
#define cgi_RE_InitRendererTerrain trap->RE_InitRendererTerrain
#define cgi_RMG_Init trap->RMG_Init
#define cgi_R_AddLightToScene trap->R_AddLightToScene
#define cgi_R_AddPolyToScene trap->R_AddPolyToScene
#define cgi_R_AddRefEntityToScene trap->R_AddRefEntityToScene
#define cgi_R_ClearScene trap->R_ClearScene
#define cgi_R_DrawRotatePic trap->R_DrawRotatePic
#define cgi_R_DrawRotatePic2 trap->R_DrawRotatePic2
#define cgi_R_DrawScreenShot trap->R_DrawScreenShot
#define cgi_R_DrawStretchPic trap->R_DrawStretchPic
#define cgi_R_Font_DrawString trap->R_Font_DrawString
#define cgi_R_Font_HeightPixels trap->R_Font_HeightPixels
#define cgi_R_Font_StrLenPixels trap->R_Font_StrLenPixels
#define cgi_R_GetBModelVerts trap->R_GetBModelVerts
#define cgi_R_GetLighting trap->R_GetLighting
#define cgi_R_HideWorldSurface trap->R_HideWorldSurface
#define cgi_R_LAGoggles trap->R_LAGoggles
#define cgi_R_LerpTag trap->R_LerpTag
#define cgi_R_LoadWorldMap trap->R_LoadWorld
#define cgi_R_ModelBounds trap->R_ModelBounds
#define cgi_R_RegisterFont trap->R_RegisterFont
#define cgi_R_RegisterModel trap->R_RegisterModel
#define cgi_R_RegisterShader trap->R_RegisterShader
#define cgi_R_RegisterShaderNoMip trap->R_RegisterShaderNoMip
#define cgi_R_RegisterSkin trap->R_RegisterSkin
#define cgi_R_RenderScene trap->R_RenderScene
#define cgi_R_SetColor trap->R_SetColor
#define cgi_R_SetRangeFog trap->R_SetRangedFog
#define cgi_R_SetRefractProp trap->R_SetRefractionProperties
#define cgi_R_WorldEffectCommand trap->R_WorldEffectCommand
#define cgi_R_WorldSurfacesApart trap->R_WorldSurfacesApart
#define cgi_SP_GetStringTextString trap->SE_GetStringTextString
#define cgi_S_AddLocalSet trap->S_AddLocalSet
#define cgi_S_AddLoopingSound trap->S_AddLoopingSound
#define cgi_S_ClearLoopingSounds trap->S_ClearLoopingSounds
#define cgi_S_GetSampleLength trap->S_GetSampleLength
#define cgi_S_RegisterSound trap->S_RegisterSound
#define cgi_S_Respatialize trap->S_Respatialize
#define cgi_S_StartBackgroundTrack trap->S_StartBackgroundTrack
#define cgi_S_StartLocalSound trap->S_StartLocalSound
#define cgi_S_StartSound trap->S_StartSound
#define cgi_S_StopSounds trap->S_StopSounds
#define cgi_S_UpdateAmbientSet trap->S_UpdateAmbientSet
#define cgi_S_UpdateEntityPosition trap->S_UpdateEntityPosition
#define cgi_SendClientCommand trap->SendClientCommand
#define cgi_SendConsoleCommand trap->SendConsoleCommand
#define cgi_SetUserCmdAngles trap->SetUserCmdAngles
#define cgi_SetUserCmdValue trap->SetUserCmdValue
#define cgi_UI_EndParseSession trap->UI_EndParseSession
#define cgi_UI_GetMenuByName trap->UI_GetMenuByName
#define cgi_UI_GetMenuInfo trap->UI_GetMenuInfo
#define cgi_UI_GetMenuItemInfo trap->UI_GetMenuItemInfo
#define cgi_UI_MenuCloseAll trap->UI_MenuCloseAll
#define cgi_UI_MenuPaintAll trap->UI_MenuPaintAll
#define cgi_UI_Menu_New trap->UI_Menu_New
#define cgi_UI_Menu_OpenByName trap->UI_Menu_OpenByName
#define cgi_UI_Menu_Paint trap->UI_Menu_Paint
#define cgi_UI_ParseExt trap->UI_ParseExt
#define cgi_UI_SetActive_Menu trap->UI_SetActive_Menu
#define cgi_UI_StartParseSession trap->UI_StartParseSession
#define cgi_UpdateScreen trap->UpdateScreen
#define cgi_Z_Free trap->Z_Free
#define cgi_Z_Malloc trap->Z_Malloc
#define cgi_names trap->names
#endif
