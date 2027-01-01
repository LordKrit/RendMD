#============================================================================
# Copyright (C) 2013 - 2015, OpenJK contributors
#
# This file is part of the OpenJK source code.
#
# OpenJK is free software; you can redistribute it and/or modify it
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

set(SPGameDefines ${SharedDefines} "SP_GAME")
set(SPGameIncludeDirectories
	${SharedDir}
	${SPDir}
	"${SPDir}/game"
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
	set(SPGameLibraries "winmm")
endif(WIN32)

set(SPGameGameFiles
	"${SharedDir}/game/AI_Character.c"
	"${SharedDir}/game/AI_Fighter.c"
	"${SharedDir}/game/g_active.c"
	"${SharedDir}/game/g_breakable.c"
	"${SharedDir}/game/g_forcebeast.c"
	"${SharedDir}/game/g_camera.c"
	"${SharedDir}/game/g_client.c"
	"${SharedDir}/game/g_cmds.c"
	"${SharedDir}/game/g_combat.c"
	"${SharedDir}/game/g_emplaced.c"
	"${SPDir}/game/g_functions.cpp"
	"${SharedDir}/game/g_fx.c"
	"${SharedDir}/game/g_inventory.c"
	"${SPDir}/game/g_itemLoad.cpp"
	"${SharedDir}/game/g_items.c"
	"${SharedDir}/game/g_main.c"
	"${SharedDir}/game/g_mem.c"
	"${SharedDir}/game/g_misc.c"
	"${SharedDir}/game/g_misc_model.c"
	"${SharedDir}/game/g_missile.c"
	"${SharedDir}/game/g_mover.c"
	"${SharedDir}/game/g_nav.c"
	"${SPDir}/game/g_navigator.cpp"
	"${SharedDir}/game/g_navnew.c"
	"${SharedDir}/game/g_object.c"
	"${SPDir}/game/g_objectives.cpp"
	"${SharedDir}/game/g_rail.c"
	"${SharedDir}/game/g_ref.c"
	"${SharedDir}/game/g_roff.c"
	"${SPDir}/game/g_savegame.cpp"
	"${SharedDir}/game/g_session.c"
	"${SharedDir}/game/g_spawn.c"
	"${SharedDir}/game/g_svcmds.c"
	"${SharedDir}/game/g_target.c"
	"${SharedDir}/game/g_things.c"
	"${SharedDir}/game/g_grievous.c"
	"${SharedDir}/game/g_things.h"
	"${SharedDir}/game/md_physics.cpp"
	"${SharedDir}/game/md_physics.h"
	"${SharedDir}/game/md_brushcrates.cpp"
	"${SharedDir}/game/md_brushcrates.h"
	"${SharedDir}/game/md_closedmodel.cpp"
	"${SharedDir}/game/md_closedmodel.h"
	"${SharedDir}/game/g_ragphys.c"
	"${SharedDir}/game/md_ragbody.h"
	"${SharedDir}/game/G_Timer.c"
	"${SharedDir}/game/g_trigger.c"
	"${SharedDir}/game/g_turret.c"
	"${SharedDir}/game/g_usable.c"
	"${SharedDir}/game/g_utils.c"
	"${SharedDir}/game/g_weapon.c"
	"${SPDir}/game/md_catch.cpp"
	"${SPDir}/game/md_catch.h"
	"${SPDir}/game/g_weaponLoad.cpp"
	"${SharedDir}/game/g_pazaak.c"
	"${SharedDir}/game/genericparser2.cpp"
	"${SharedDir}/game/NPC_behavior.c"
	"${SharedDir}/game/NPC_trail.c"
	"${SharedDir}/game/NPC_misc.c"
	"${SharedDir}/game/NPC_move.c"
	"${SharedDir}/game/NPC_sounds.c"
	"${SharedDir}/game/NPC_spawn.c"
	"${SharedDir}/game/NPC_stats.c"
	"${SharedDir}/game/Q3_Interface.h"
	"${SPDir}/game/wp_atst.cpp"
	"${SPDir}/game/wp_blaster_pistol.cpp"
	"${SharedDir}/game/wp_blaster_rifle.c"
	"${SPDir}/game/wp_bot_laser.cpp"
	"${SharedDir}/game/wp_bowcaster.c"
	"${SharedDir}/game/wp_concussion.c"
	"${SPDir}/game/wp_clone.cpp"
	"${SharedDir}/game/wp_demp2.c"
	"${SPDir}/game/wp_det_pack.cpp"
	"${SharedDir}/game/wp_disruptor.c"
	"${SharedDir}/game/wp_emplaced_gun.c"
	"${SharedDir}/game/wp_flechette.c"
	"${SPDir}/game/wp_melee.cpp"
	"${SharedDir}/game/wp_noghri_stick.c"
	"${SharedDir}/game/wp_repeater.c"
	"${SharedDir}/game/wp_rocket_launcher.c"
	"${SharedDir}/game/wp_saber.c"
	"${SharedDir}/game/wp_saberblocking.c"
	"${SharedDir}/game/wp_saberLoad.c"
	"${SPDir}/game/wp_stun_baton.cpp"
	"${SharedDir}/game/wp_thermal.c"
	"${SharedDir}/game/wp_trip_mine.c"
	"${SharedDir}/game/wp_tusken.c"
	"${SharedDir}/game/Q3_Interface.cpp"
	"${SharedDir}/game/bg_misc.c"
	"${SharedDir}/game/bg_pangles.c"
	"${SharedDir}/game/bg_panimate.c"
	"${SharedDir}/game/bg_pmove.c"
	"${SharedDir}/game/bg_slidemove.c"
	"${SharedDir}/game/AnimalNPC.c"
	"${SharedDir}/game/bg_vehicleLoad.c"
	"${SharedDir}/game/FighterNPC.c"
	"${SharedDir}/game/g_vehicles.c"
	"${SharedDir}/game/g_vehicleTurret.c"
	"${SharedDir}/game/SpeederNPC.c"
	"${SharedDir}/game/WalkerNPC.c"
	"${SharedDir}/game/ai.h"
	"${SharedDir}/game/anims.h"
	"${SharedDir}/game/b_local.h"
	"${SharedDir}/game/b_public.h"
	"${SharedDir}/game/bg_local.h"
	"${SharedDir}/game/bg_public.h"
	"${SPDir}/game/bset.h"
	"${SPDir}/game/bstate.h"
	"${SPDir}/game/channels.h"
	"${SPDir}/game/common_headers.h"
	"${SPDir}/game/dmstates.h"
	"${SPDir}/game/events.h"
	"${SPDir}/game/fields.h"
	"${SPDir}/game/g_functions.h"
	"${SPDir}/game/g_items.h"
	"${SharedDir}/game/g_funcs.h"
	"${SharedDir}/game/g_local.h"
	"${SharedDir}/game/g_nav.h"
	"${SPDir}/game/g_navigator.h"
	"${SharedDir}/game/g_public.h"
	"${SharedDir}/game/g_roff.h"
	"${SPDir}/game/g_shared.h"
	"${SharedDir}/game/genericparser2.h"
	"${SharedDir}/game/ghoul2_shared.h"
	"${SPDir}/game/hitlocs.h"
	"${SPDir}/game/objectives.h"
	"${SharedDir}/game/say.h"
	"${SPDir}/game/statindex.h"
	"${SharedDir}/game/surfaceflags.h"
	"${SharedDir}/game/teams.h"
	"${SharedDir}/game/weapons.h"
	"${SPDir}/game/w_local.h"
	"${SPDir}/game/wp_saber.h"
	"${SPDir}/game/g_vehicles.h"
	"${SPDir}/game/jke_aiworkshop.cpp"
	)
source_group("game" FILES ${SPGameGameFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameGameFiles})

# NPC code shared by the SP and MP games (shared/game, see g_npcshared.h)
set(SPGameSharedNPCFiles
	"${SharedDir}/game/g_npcshared.h"
	"${SharedDir}/game/NPC.c"
	"${SharedDir}/game/NPC_utils.c"
	"${SharedDir}/game/NPC_combat.c"
	"${SharedDir}/game/NPC_senses.c"
	"${SharedDir}/game/AI_Jedi.c"
	"${SharedDir}/game/AI_Stormtrooper.c"
	"${SharedDir}/game/NPC_reactions.c"
	"${SharedDir}/game/NPC_goal.c"
	"${SharedDir}/game/AI_Default.c"
	"${SharedDir}/game/AI_Utils.c"
	"${SharedDir}/game/AI_Vehicle.c"
	"${SharedDir}/game/AI_Animal.c"
	"${SharedDir}/game/AI_HazardTrooper.c"
	"${SharedDir}/game/AI_SandCreature.c"
	"${SharedDir}/game/AI_BobaFett.c"
	"${SharedDir}/game/AI_Wampa.c"
	"${SharedDir}/game/AI_Rancor.c"
	"${SharedDir}/game/AI_Seeker.c"
	"${SharedDir}/game/AI_Tusken.c"
	"${SharedDir}/game/AI_AssassinDroid.c"
	"${SharedDir}/game/AI_SaberDroid.c"
	"${SharedDir}/game/AI_RocketTrooper.c"
	"${SharedDir}/game/AI_GalakMech.c"
	"${SharedDir}/game/AI_Droid.c"
	"${SharedDir}/game/AI_Howler.c"
	"${SharedDir}/game/AI_Sniper.c"
	"${SharedDir}/game/AI_Grenadier.c"
	"${SharedDir}/game/AI_Civilian.c"
	"${SharedDir}/game/AI_Atst.c"
	"${SharedDir}/game/AI_Mark1.c"
	"${SharedDir}/game/AI_ImperialProbe.c"
	"${SharedDir}/game/AI_Sentry.c"
	"${SharedDir}/game/AI_Mark2.c"
	"${SharedDir}/game/AI_Interrogator.c"
	"${SharedDir}/game/AI_Remote.c"
	"${SharedDir}/game/AI_MineMonster.c"
	)
set(SPGameSharedNPCSources ${SPGameSharedNPCFiles})
list(FILTER SPGameSharedNPCSources INCLUDE REGEX "\\.c$")
set_source_files_properties(${SPGameSharedNPCSources} PROPERTIES LANGUAGE CXX)
source_group("game/shared npc" FILES ${SPGameSharedNPCFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameSharedNPCFiles})

set(SPGameCGameFiles
	"${SharedDir}/cgame/cg_camera.c"
	"${SharedDir}/cgame/cg_consolecmds.c"
	"${SharedDir}/cgame/cg_credits.c"
	"${SharedDir}/cgame/cg_draw.c"
	"${SharedDir}/cgame/cg_drawtools.c"
	"${SharedDir}/cgame/cg_effects.c"
	"${SharedDir}/cgame/cg_ents.c"
	"${SharedDir}/cgame/cg_event.c"
	"${SharedDir}/cgame/cg_holster.c"
	"${SharedDir}/cgame/cg_info.c"
	"${SharedDir}/cgame/cg_lights.c"
	"${SharedDir}/cgame/cg_localents.c"
	"${SharedDir}/cgame/cg_main.c"
	"${SharedDir}/cgame/cg_marks.c"
	"${SharedDir}/cgame/cg_face.cpp"
	"${SharedDir}/cgame/cg_players.c"
	"${SharedDir}/cgame/cg_playerstate.c"
	"${SharedDir}/cgame/cg_predict.c"
	"${SharedDir}/cgame/cg_scoreboard.c"
	"${SharedDir}/cgame/cg_servercmds.c"
	"${SharedDir}/cgame/cg_snapshot.c"
	"${SharedDir}/cgame/cg_syscalls.c"
	"${SharedDir}/cgame/cg_text.c"
	"${SharedDir}/cgame/cg_trueview.c"
	"${SharedDir}/cgame/cg_view.c"
	"${SharedDir}/cgame/cg_weapons.c"
	"${SharedDir}/cgame/cg_weathersound.c"
	"${SharedDir}/cgame/cg_sabercontact.c"
	"${SharedDir}/cgame/FX_ATSTMain.c"
	"${SharedDir}/cgame/FX_Blaster.c"
	"${SharedDir}/cgame/FX_Bowcaster.c"
	"${SharedDir}/cgame/FX_BryarPistol.c"
	"${SharedDir}/cgame/FX_Concussion.c"
	"${SharedDir}/cgame/FX_Clone.c"
	"${SharedDir}/cgame/FX_DEMP2.c"
	"${SharedDir}/cgame/FX_Disruptor.c"
	"${SharedDir}/cgame/FX_Emplaced.c"
	"${SharedDir}/cgame/FX_Flechette.c"
	"${SharedDir}/cgame/FX_HeavyRepeater.c"
	"${SharedDir}/cgame/FX_NoghriShot.c"
	"${SharedDir}/cgame/FX_RocketLauncher.c"
	"${SharedDir}/cgame/FX_TuskenShot.c"
	"${SharedDir}/cgame/FxPrimitives.cpp"
	"${SharedDir}/cgame/FxScheduler.cpp"
	"${SharedDir}/cgame/FxSystem.cpp"
	"${SharedDir}/cgame/FxTemplate.cpp"
	"${SharedDir}/cgame/FxUtil.cpp"
	"${SharedDir}/cgame/cg_camera.h"
	"${SharedDir}/cgame/animtable.h"
	"${SPDir}/cgame/cg_headers.h"
	"${SharedDir}/cgame/cg_holster.h"
	"${SharedDir}/cgame/cg_funcs.h"
	"${SharedDir}/cgame/cg_face.h"
	"${SharedDir}/cgame/cg_local.h"
	"${SPDir}/cgame/cg_media.h"
	"${SharedDir}/cgame/cg_public.h"
	"${SPDir}/cgame/common_headers.h"
	"${SharedDir}/cgame/FxPrimitives.h"
	"${SharedDir}/cgame/FxScheduler.h"
	"${SharedDir}/cgame/FxSystem.h"
	"${SharedDir}/cgame/FxUtil.h"
	)
source_group("cgame" FILES ${SPGameCGameFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameCGameFiles})

set(SPGameUIFiles
	"${SPDir}/ui/gameinfo.cpp"
	"${SPDir}/ui/gameinfo.h"
	)
source_group("ui" FILES ${SPGameUIFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameUIFiles})

set(SPGameCommonFiles
	"${SharedDir}/qcommon/tri_coll_test.c"
	"${SharedDir}/qcommon/sstring.h"
	"${SharedDir}/qcommon/tags.h"
	"${SharedDir}/qcommon/timing.h"
	"${SharedDir}/qcommon/q_shared.c"
	"${SharedDir}/qcommon/q_shared.h"
	"${SPDir}/qcommon/md_animsets.h"
	"${SPDir}/qcommon/ojk_i_saved_game.h"
	"${SPDir}/qcommon/ojk_saved_game_class_archivers.h"
	"${SPDir}/qcommon/ojk_saved_game_helper.h"
	"${SPDir}/qcommon/ojk_saved_game_helper_fwd.h"
	"${SPDir}/qcommon/ojk_scope_guard.h"
	${SharedCommonFiles}
	)
source_group("common" FILES ${SPGameCommonFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameCommonFiles})

set(SPGameCommonSafeFiles
	${SharedCommonSafeFiles}
	"${SharedDir}/qcommon/safe/files.h"
	"${SharedDir}/qcommon/safe/files.cpp"
	"${SPDir}/qcommon/safe/memory.h"
	)
source_group("common/safe" FILES ${SPGameCommonSafeFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameCommonSafeFiles})

set(SPGameIcarusFiles
	"${SharedDir}/icarus/BlockStream.cpp"
	"${SPDir}/icarus/IcarusImplementation.cpp"
	"${SharedDir}/icarus/Sequence.cpp"
	"${SharedDir}/icarus/Sequencer.cpp"
	"${SharedDir}/icarus/TaskManager.cpp"
	"${SharedDir}/icarus/blockstream.h"
	"${SPDir}/icarus/IcarusImplementation.h"
	"${SPDir}/icarus/IcarusInterface.h"
	"${SharedDir}/icarus/sequence.h"
	"${SharedDir}/icarus/sequencer.h"
	"${SPDir}/icarus/StdAfx.h"
	"${SharedDir}/icarus/taskmanager.h"
	)
source_group("icarus" FILES ${SPGameIcarusFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameIcarusFiles})

set(SPGameRatlFiles
	"${SPDir}/Ratl/ratl.cpp"
	"${SPDir}/Ratl/array_vs.h"
	"${SharedDir}/Ratl/bits_vs.h"
	"${SPDir}/Ratl/grid_vs.h"
	"${SPDir}/Ratl/handle_pool_vs.h"
	"${SPDir}/Ratl/hash_pool_vs.h"
	"${SPDir}/Ratl/map_vs.h"
	"${SPDir}/Ratl/pool_vs.h"
	"${SPDir}/Ratl/queue_vs.h"
	"${SharedDir}/Ratl/ratl_common.h"
	"${SPDir}/Ratl/stack_vs.h"
	"${SPDir}/Ratl/string_vs.h"
	"${SharedDir}/Ratl/vector_vs.h"
	)
source_group("ratl" FILES ${SPGameRatlFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameRatlFiles})

set(SPGameRavlFiles
	"${SPDir}/Ravl/CBounds.cpp"
	"${SPDir}/Ravl/CVec.cpp"
	"${SPDir}/Ravl/CBounds.h"
	"${SharedDir}/Ravl/CVec.h"
	)
source_group("ravl" FILES ${SPGameRavlFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameRavlFiles})

set(SPGameRuflFiles
	"${SPDir}/Rufl/hfile.cpp"
	"${SPDir}/Rufl/hstring.cpp"
	"${SPDir}/Rufl/hfile.h"
	"${SPDir}/Rufl/hstring.h"
	)
source_group("rufl" FILES ${SPGameRuflFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameRuflFiles})

set(SPGameRaglFiles
	"${SPDir}/Ragl/graph_region.h"
	"${SPDir}/Ragl/graph_vs.h"
	"${SPDir}/Ragl/ragl_common.h"
	)
source_group("ragl" FILES ${SPGameRaglFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameRaglFiles})

set(SPGameG2Files
	"${SharedDir}/ghoul2/G2.h"
	"${SharedDir}/ghoul2/ghoul2_gore.h"
	)
source_group("ghoul2" FILES ${SPGameG2Files})
set(SPGameFiles ${SPGameFiles} ${SPGameG2Files})

set(SPGameRendererFiles
	"${SharedDir}/rd-common/mdx_format.h"
	"${SharedDir}/rd-common/tr_types.h"
	)
source_group("renderer" FILES ${SPGameRendererFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameRendererFiles})

set(SPGameClientFiles
	"${SPDir}/client/vmachine.h"
	)
source_group("client" FILES ${SPGameClientFiles})
set(SPGameFiles ${SPGameFiles} ${SPGameClientFiles})

if(WIN32)
	set(SPGameWin32Files
		"${SPDir}/win32/MovieDuels-SP.rc")
	source_group("win32" FILES ${SPGameWin32Files})
	set(SPGameFiles ${SPGameFiles} ${SPGameWin32Files})
endif(WIN32)

add_library(${SPGame} SHARED ${SPGameFiles})

# Hide symbols not explicitly marked public.
set_property(TARGET ${SPGame} APPEND PROPERTY COMPILE_OPTIONS ${MovieDuels_VISIBILITY_FLAGS})

if(NOT MSVC)
	# remove "lib" prefix for .so/.dylib files
	set_target_properties(${SPGame} PROPERTIES PREFIX "")
endif()

if(WIN32)
	install(TARGETS ${SPGame}
		RUNTIME
		DESTINATION "${JKAInstallDir}/MD"
		COMPONENT ${JKASPClientComponent})
else(WIN32)
	if(MakeApplicationBundles AND BuildSPEngine)
		install(TARGETS ${SPGame}
			LIBRARY
			DESTINATION "${JKAInstallDir}/${SPEngine}.app/Contents/MacOS/MD"
			COMPONENT ${JKASPClientComponent})
	else()
		install(TARGETS ${SPGame}
			LIBRARY
			DESTINATION "${JKAInstallDir}/MD"
			COMPONENT ${JKASPClientComponent})
	endif()
endif()

set_target_properties(${SPGame} PROPERTIES COMPILE_DEFINITIONS "${SPGameDefines}")
set_target_properties(${SPGame} PROPERTIES INCLUDE_DIRECTORIES "${SPGameIncludeDirectories}")
set_target_properties(${SPGame} PROPERTIES PROJECT_LABEL "SP Game Library")
# no libraries used
if(SPGameLibraries)
	target_link_libraries(${SPGame} ${SPGameLibraries})
endif(SPGameLibraries)
# the rigid body physics of the things (shared/game/md_physics.cpp, lib/JoltPhysics)
target_link_libraries(${SPGame} Jolt)

# files of shared/ that SP and MP both build: C in MP, C++ here
set_source_files_properties(
	"${SharedDir}/cgame/cg_camera.c"
	"${SharedDir}/cgame/cg_consolecmds.c"
	"${SharedDir}/cgame/cg_credits.c"
	"${SharedDir}/cgame/cg_draw.c"
	"${SharedDir}/cgame/cg_drawtools.c"
	"${SharedDir}/cgame/cg_effects.c"
	"${SharedDir}/cgame/cg_ents.c"
	"${SharedDir}/cgame/cg_event.c"
	"${SharedDir}/cgame/cg_holster.c"
	"${SharedDir}/cgame/cg_info.c"
	"${SharedDir}/cgame/cg_lights.c"
	"${SharedDir}/cgame/cg_localents.c"
	"${SharedDir}/cgame/cg_main.c"
	"${SharedDir}/cgame/cg_marks.c"
	"${SharedDir}/cgame/cg_players.c"
	"${SharedDir}/cgame/cg_playerstate.c"
	"${SharedDir}/cgame/cg_predict.c"
	"${SharedDir}/cgame/cg_scoreboard.c"
	"${SharedDir}/cgame/cg_servercmds.c"
	"${SharedDir}/cgame/cg_snapshot.c"
	"${SharedDir}/cgame/cg_syscalls.c"
	"${SharedDir}/cgame/cg_view.c"
	"${SharedDir}/cgame/cg_weapons.c"
	"${SharedDir}/cgame/cg_weathersound.c"
	"${SharedDir}/cgame/cg_sabercontact.c"
	"${SharedDir}/cgame/FX_Blaster.c"
	"${SharedDir}/cgame/FX_Bowcaster.c"
	"${SharedDir}/cgame/FX_BryarPistol.c"
	"${SharedDir}/cgame/FX_DEMP2.c"
	"${SharedDir}/cgame/FX_Disruptor.c"
	"${SharedDir}/cgame/FX_Flechette.c"
	"${SharedDir}/cgame/FX_HeavyRepeater.c"
	"${SharedDir}/cgame/FX_RocketLauncher.c"
	"${SharedDir}/game/AI_Fighter.c"
	"${SharedDir}/game/AnimalNPC.c"
	"${SharedDir}/game/bg_misc.c"
	"${SharedDir}/game/bg_panimate.c"
	"${SharedDir}/game/bg_pmove.c"
	"${SharedDir}/game/bg_slidemove.c"
	"${SharedDir}/game/bg_vehicleLoad.c"
	"${SharedDir}/game/FighterNPC.c"
	"${SharedDir}/game/g_active.c"
	"${SharedDir}/game/g_breakable.c"
	"${SharedDir}/game/g_forcebeast.c"
	"${SharedDir}/game/g_camera.c"
	"${SharedDir}/game/g_client.c"
	"${SharedDir}/game/g_cmds.c"
	"${SharedDir}/game/g_combat.c"
	"${SharedDir}/game/g_items.c"
	"${SharedDir}/game/g_main.c"
	"${SharedDir}/game/g_mem.c"
	"${SharedDir}/game/g_misc.c"
	"${SharedDir}/game/g_missile.c"
	"${SharedDir}/game/g_mover.c"
	"${SharedDir}/game/g_nav.c"
	"${SharedDir}/game/g_navnew.c"
	"${SharedDir}/game/g_object.c"
	"${SharedDir}/game/g_pazaak.c"
	"${SharedDir}/game/g_ragphys.c"
	"${SharedDir}/game/g_rail.c"
	"${SharedDir}/game/g_roff.c"
	"${SharedDir}/game/g_session.c"
	"${SharedDir}/game/g_spawn.c"
	"${SharedDir}/game/g_svcmds.c"
	"${SharedDir}/game/g_target.c"
	"${SharedDir}/game/g_things.c"
	"${SharedDir}/game/g_grievous.c"
	"${SharedDir}/game/G_Timer.c"
	"${SharedDir}/game/g_trigger.c"
	"${SharedDir}/game/g_turret.c"
	"${SharedDir}/game/g_utils.c"
	"${SharedDir}/game/g_vehicles.c"
	"${SharedDir}/game/g_vehicleTurret.c"
	"${SharedDir}/game/g_weapon.c"
	"${SharedDir}/game/NPC_behavior.c"
	"${SharedDir}/game/NPC_trail.c"
	"${SharedDir}/game/NPC_misc.c"
	"${SharedDir}/game/NPC_move.c"
	"${SharedDir}/game/NPC_sounds.c"
	"${SharedDir}/game/NPC_spawn.c"
	"${SharedDir}/game/NPC_stats.c"
	"${SharedDir}/game/SpeederNPC.c"
	"${SharedDir}/game/WalkerNPC.c"
	"${SharedDir}/game/wp_saberblocking.c"
	"${SharedDir}/game/wp_saberLoad.c"
	"${SharedDir}/qcommon/q_shared.c"
	"${SharedDir}/qcommon/tri_coll_test.c"
	"${SharedDir}/game/wp_saber.c"
	"${SharedDir}/cgame/FX_ATSTMain.c"
	"${SharedDir}/cgame/cg_trueview.c"
	"${SharedDir}/game/g_fx.c"
	"${SharedDir}/game/g_ref.c"
	"${SharedDir}/game/g_misc_model.c"
	"${SharedDir}/game/g_inventory.c"
	"${SharedDir}/game/wp_blaster_rifle.c"
	"${SharedDir}/game/wp_emplaced_gun.c"
	"${SharedDir}/game/wp_disruptor.c"
	"${SharedDir}/game/wp_bowcaster.c"
	"${SharedDir}/game/wp_repeater.c"
	"${SharedDir}/game/wp_noghri_stick.c"
	"${SharedDir}/game/wp_tusken.c"
	"${SharedDir}/game/wp_demp2.c"
	"${SharedDir}/game/wp_flechette.c"
	"${SharedDir}/game/wp_rocket_launcher.c"
	"${SharedDir}/game/wp_thermal.c"
	"${SharedDir}/game/wp_trip_mine.c"
	"${SharedDir}/game/wp_concussion.c"
	"${SharedDir}/game/g_emplaced.c"
	"${SharedDir}/game/AI_Character.c"
	"${SharedDir}/game/g_usable.c"
	"${SharedDir}/game/bg_pangles.c"
	"${SharedDir}/cgame/FX_Emplaced.c"
	"${SharedDir}/cgame/FX_Concussion.c"
	"${SharedDir}/cgame/cg_text.c"
	"${SharedDir}/cgame/FX_Clone.c"
	"${SharedDir}/cgame/FX_NoghriShot.c"
	"${SharedDir}/cgame/FX_TuskenShot.c"
	PROPERTIES LANGUAGE CXX)
