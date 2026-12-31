#============================================================================
# Copyright (C) 2013 - 2015,MovieDuels contributors
#
# This file is part of the MovieDuels source code.
#
# MovieDuels is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, see <http://www.gnu.org/licenses/>.
#============================================================================

# Make sure the user is not executing this script directly
if(NOT InMovieDuels)
	message(FATAL_ERROR "Use the top-level cmake script!")
endif(NOT InMovieDuels)

set(MPUIIncludeDirectories
	"${MPDir}"
	"${SharedDir}"
	"${GSLIncludeDirectory}"
	"${SharedDir}/game"
	"${SharedDir}/cgame"
	"${SharedDir}/ui"
	"${SharedDir}/client"
	"${SharedDir}/qcommon"
	"${SharedDir}/icarus"
	"${SharedDir}/rd-common"
	)
if(WIN32)
	set(MPUILibraries "odbc32" "odbccp32") # what are these even?
endif(WIN32)
set(MPUIDefines ${MPSharedDefines} "UI_BUILD")

set(MPUIGameFiles
	"${SharedDir}/game/bg_misc.c"
	"${MPDir}/game/bg_skeleton.c"
	"${MPDir}/game/bg_classmodel.c"
	"${MPDir}/game/bg_classmodel.h"
	"${SharedDir}/game/wp_saberLoad.c"
	"${MPDir}/game/bg_saga.c"
	"${SharedDir}/game/bg_vehicleLoad.c"
	"${MPDir}/game/bg_weapons.c"
	"${SharedDir}/game/anims.h"
	"${SharedDir}/game/bg_local.h"
	"${SharedDir}/game/bg_public.h"
	"${MPDir}/game/bg_saga.h"
	"${MPDir}/game/bg_weapons.h"
	"${SharedDir}/game/surfaceflags.h"
	)
source_group("game" FILES ${MPUIGameFiles})
set(MPUIFiles ${MPUIFiles} ${MPUIGameFiles})

set(MPUICommonFiles
	"${SharedDir}/qcommon/q_shared.c"
	"${MPDir}/qcommon/disablewarnings.h"
	"${MPDir}/qcommon/game_version.h"
	"${SharedDir}/qcommon/q_shared.h"
	"${SharedDir}/qcommon/qfiles.h"
	"${SharedDir}/qcommon/tags.h"
	
	${SharedCommonFiles}
	)
source_group("common" FILES ${MPUICommonFiles})
set(MPUIFiles ${MPUIFiles} ${MPUICommonFiles})

set(MPUICommonSafeFiles
	${SharedCommonSafeFiles}
	)
source_group("common/safe" FILES ${MPUICommonSafeFiles})
set(MPUIFiles ${MPUIFiles} ${MPUICommonSafeFiles})

set(MPUIUIFiles
	"${SharedDir}/ui/ui_atoms.c"
	"${SharedDir}/ui/ui_pazaak.c"
	"${SharedDir}/ui/ui_pazaak.h"
	"${SharedDir}/ui/md_previewstance.h"
	"${MPDir}/ui/ui_cvar.c"
	"${MPDir}/ui/ui_force.c"
	"${MPDir}/ui/ui_gameinfo.c"
	"${SharedDir}/ui/ui_main.c"
	"${SharedDir}/ui/ui_saber.c"
	"${SharedDir}/ui/ui_settings.c"
	"${SharedDir}/ui/ui_settings.h"
	"${SharedDir}/ui/ui_shared.c"
	"${SharedDir}/ui/ui_syscalls.c"
	"${SharedDir}/client/keycodes.h"
	"${SharedDir}/ui/menudef.h"
	"${MPDir}/ui/ui_force.h"
	"${SharedDir}/ui/ui_local.h"
	"${SharedDir}/ui/ui_public.h"
	"${SharedDir}/ui/ui_shared.h"
	"${MPDir}/ui/ui_xcvar.h"
	)
source_group("ui" FILES ${MPUIUIFiles})
set(MPUIFiles ${MPUIFiles} ${MPUIUIFiles})

set(MPUIRendererFiles
	"${SharedDir}/rd-common/tr_types.h"
	)
source_group("rd-common" FILES ${MPUIRendererFiles})
set(MPUIFiles ${MPUIFiles} ${MPUIRendererFiles})

add_library(${MPUI} SHARED ${MPUIFiles})
if(MSVC)
	# a call to a function that is not declared is an error: C would take it for one that returns int, and a float would be read
	# from the wrong register
	target_compile_options(${MPUI} PRIVATE "/we4013")
endif()

if(NOT MSVC)
	# remove "lib" prefix for .so/.dylib files
	set_target_properties(${MPUI} PROPERTIES PREFIX "")
endif()

if(MakeApplicationBundles AND BuildMPEngine)
	install(TARGETS ${MPUI}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/MovieDuels2026"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPUI}
		LIBRARY
		DESTINATION "${JKAInstallDir}/${MPEngine}.app/Contents/MacOS/base"
		COMPONENT ${JKAMPCoreComponent})
elseif(WIN32)
	install(TARGETS ${MPUI}
		RUNTIME
		DESTINATION "${JKAInstallDir}/MovieDuels2026"
		COMPONENT ${JKAMPCoreComponent})
	if (WIN64)
		# Don't do this on 32-bit Windows to avoid overwriting
		# vanilla JKA's DLLs
		install(TARGETS ${MPUI}
			RUNTIME
			DESTINATION "${JKAInstallDir}/base"
			COMPONENT ${JKAMPCoreComponent})
	endif()
else()
	install(TARGETS ${MPUI}
		LIBRARY
		DESTINATION "${JKAInstallDir}/MovieDuels2026"
		COMPONENT ${JKAMPCoreComponent})
	install(TARGETS ${MPUI}
		LIBRARY
		DESTINATION "${JKAInstallDir}/base"
		COMPONENT ${JKAMPCoreComponent})
endif()

set_target_properties(${MPUI} PROPERTIES COMPILE_DEFINITIONS "${MPUIDefines}")

# Hide symbols not explicitly marked public.
set_property(TARGET ${MPUI} APPEND PROPERTY COMPILE_OPTIONS ${MovieDuels_VISIBILITY_FLAGS})

set_target_properties(${MPUI} PROPERTIES INCLUDE_DIRECTORIES "${MPUIIncludeDirectories}")
set_target_properties(${MPUI} PROPERTIES PROJECT_LABEL "MP UI Library")
# no libraries used
if(MPUILibraries)
	target_link_libraries(${MPUI} ${MPUILibraries})
endif(MPUILibraries)
