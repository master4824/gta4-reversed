cmake_minimum_required(VERSION 3.20)
project(gta4_reversed LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>")

set(CORE_AND_GAME_SOURCES
    source/Core/Hook.cpp
    source/Core/Log.cpp
    source/Core/Vector.cpp
    source/Core/Matrix.cpp
    source/Core/Pool.cpp
    source/Game/Timer.cpp
    source/Game/Clock.cpp
    source/Game/Weather.cpp
    source/Game/Cheat.cpp
    source/Game/Stats.cpp
    source/Game/General.cpp
    source/Game/Entity.cpp
    source/Game/DynamicEntity.cpp
    source/Game/Physical.cpp
    source/Game/Ped.cpp
    source/Game/PedData.cpp
    source/Game/PedIntelligence.cpp
    source/Game/PedMoveBlend.cpp
    source/Game/PedAudio.cpp
    source/Game/Vehicle.cpp
    source/Game/Automobile.cpp
    source/Game/Bike.cpp
    source/Game/Boat.cpp
    source/Game/Heli.cpp
    source/Game/Train.cpp
    source/Game/Plane.cpp
    source/Game/Object.cpp
    source/Game/LoadingScreens.cpp
    source/Game/World.cpp
    source/Game/WeaponInfo.cpp
    source/Game/Cam.cpp
    source/Game/Camera.cpp
    source/Game/Explosion.cpp
    source/Game/FileMgr.cpp
    source/Game/DummyObject.cpp
    source/Game/IplStore.cpp
    source/Game/Font.cpp
    source/Game/Radar.cpp
    source/Rage/fiStream.cpp
    source/Game/PlayerInfo.cpp
    source/Game/Wanted.cpp
    source/Game/Building.cpp
    source/Game/ModelInfo.cpp
    source/Game/TxdStore.cpp
    source/Game/Streaming.cpp
    source/Game/Pad.cpp
    source/Game/Pickups.cpp
    source/Game/Game.cpp
    source/Game/Zones.cpp
    source/Game/Explosion.cpp
    source/Game/Garages.cpp
    source/Game/Task.cpp
    source/Game/TaskMove.cpp
    source/Game/TasksSimple.cpp
    source/Game/TasksSimpleMisc.cpp
    source/Game/TasksMove.cpp
    source/Game/TasksMoveNav.cpp
    source/Game/TasksVehicle.cpp
    source/Game/TasksVehicleDrive.cpp
    source/Game/TasksCombat.cpp
    source/Game/TasksCombatArrest.cpp
    source/Game/TasksComplex.cpp
    source/Game/TasksComplexMiscA.cpp
    source/Game/TasksComplexMiscB.cpp
    source/Game/Fire.cpp
    source/Game/Hud.cpp
    source/Game/Effect2d.cpp
    source/Game/FactoriesMisc.cpp
    source/Game/PedFormation.cpp
    source/Game/PedAttractor.cpp
    source/Game/Scanners.cpp
    source/Game/PortalTracker.cpp
    source/Game/AnimPlayer.cpp
    source/Game/IkManager.cpp
    source/Game/EventHandler.cpp
    source/Game/Events.cpp
    source/Game/EventsAI.cpp
    source/Game/InteriorPortal.cpp
    source/Game/PlayerDummyPed.cpp
    source/Game/AnimScriptMisc.cpp
    source/Rage/phBound.cpp
    source/Rage/phBoundComposite.cpp
    source/Rage/phBoundBVH.cpp
    source/Rage/phArchetype.cpp
    source/Rage/phInst.cpp
    source/Rage/phCollider.cpp
    source/Rage/phArticulatedCollider.cpp
    source/Rage/phConstraint.cpp
    source/Rage/phLevelNew.cpp
    source/Rage/phSimulator.cpp
)

add_library(gta4_reversed SHARED
    source/dllmain.cpp
    ${CORE_AND_GAME_SOURCES}
    source/Tools/DebugMenu.cpp
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui_impl_win32.cpp
    third_party/imgui/imgui_impl_dx9.cpp
)

set_source_files_properties(
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui_impl_win32.cpp
    third_party/imgui/imgui_impl_dx9.cpp
    PROPERTIES
        SKIP_PRECOMPILE_HEADERS ON
        COMPILE_OPTIONS "/w"
)

set_target_properties(gta4_reversed PROPERTIES
    OUTPUT_NAME "gta4_reversed"
    SUFFIX ".asi"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

target_include_directories(gta4_reversed PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/third_party/imgui"
)

target_precompile_headers(gta4_reversed PRIVATE
    source/StdInc.h
)

target_compile_definitions(gta4_reversed PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

target_compile_options(gta4_reversed PRIVATE
    /W4
    /MP
    /Zi
    /GS-
)

target_link_options(gta4_reversed PRIVATE
    /DEBUG
)

target_link_libraries(gta4_reversed PRIVATE
    shlwapi
    winmm
)

# Auto-generate QuickCheck registry from all InjectHooks() across source/
add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/generated/qc_registry_gen.inl"
    COMMAND python "${CMAKE_SOURCE_DIR}/tools/gen_qc_registry.py"
            --src "${CMAKE_SOURCE_DIR}/source"
            --out "${CMAKE_BINARY_DIR}/generated/qc_registry_gen.inl"
    DEPENDS ${CORE_AND_GAME_SOURCES} "${CMAKE_SOURCE_DIR}/tools/gen_qc_registry.py"
    COMMENT "Generating QuickCheck auto-registry for all hooked classes"
)

# Hot-reloadable QuickCheck sandbox DLL (loaded as QuickCheckTests_live.dll by DebugMenu)
add_library(QuickCheckTests SHARED
    source/Tools/QuickCheckTests.cpp
    ${CORE_AND_GAME_SOURCES}
    "${CMAKE_BINARY_DIR}/generated/qc_registry_gen.inl"
)

set_target_properties(QuickCheckTests PROPERTIES
    OUTPUT_NAME "QuickCheckTests"
    SUFFIX ".dll"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

target_include_directories(QuickCheckTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_BINARY_DIR}/generated"
)

target_precompile_headers(QuickCheckTests PRIVATE
    source/StdInc.h
)

target_compile_definitions(QuickCheckTests PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

target_compile_options(QuickCheckTests PRIVATE
    /W4
    /MP
    /Zi
    /arch:SSE2
    /fp:precise
)

target_link_options(QuickCheckTests PRIVATE
    /DEBUG
)

target_link_libraries(QuickCheckTests PRIVATE
    shlwapi
    winmm
)
