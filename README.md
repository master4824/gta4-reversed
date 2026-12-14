# gta4-reversed

[![Build ASI (x86)](https://github.com/master4824/gta4-reversed/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/master4824/gta4-reversed/actions/workflows/build.yml)

An open-source C++20 reverse engineering, documentation, and runtime reimplementation project targeting **Grand Theft Auto IV (`1.0.7.0` x86)** — inspired by [`gta-reversed`](https://github.com/gta-reversed/gta-reversed).

The long-term goal is to document every engine/game class and incrementally reimplement `GTAIV.exe` (`43,740` functions) in clean, verified C++20 (`0` `Core::Hook::Call` fallbacks). The project builds into `gta4_reversed.asi` and hooks reversed RAGE engine and game classes at runtime, allowing live replacement and verification inside a real copy of `GTAIV.exe` without modifying original game files on disk.

> **Disclaimer:** This repository contains **no copyrighted game assets, binaries, or proprietary data**. It is strictly an open-source research and runtime reimplementation effort and requires a legitimate copy of Grand Theft Auto IV (`1.0.7.0`) to run.
---

## Current Progress

See [CLASS_MAP.md](CLASS_MAP.md) for the full IDA RTTI/vtable coverage map and per-module `Hook::Call` dependency status.

- **Target Binary:** `GTAIV.exe` `1.0.7.0` (x86, `43,742` functions)
- **Hooked Functions:** `4,437` implemented (`~10.14%`, across `80` `Game`/`Rage` modules + `Core`)
- **Pure C++ Modules (`0` `Core::Hook::Call` fallbacks):**
  - `Core`: `Matrix.cpp`, `Pool.cpp`, `Vector.cpp`
  - `Game`: `Building.cpp`, `General.cpp`
  - `Rage`: `phBound.cpp`, `phBoundComposite.cpp`, `phConstraint.cpp`, `phLevelNew.cpp`

### Module Breakdown

| Module | File | Hooked Functions | Remaining `Hook::Call` | Notes |
| --- | --- | ---: | ---: | --- |
| Core | `source/Core/Matrix.cpp` | 1 | 0 | Pure C++ |
| Core | `source/Core/Pool.cpp` | 9 | 0 | Pure C++ |
| Core | `source/Core/Vector.cpp` | 2 | 0 | Pure C++ |
| Game | `source/Game/AnimPlayer.cpp` | 60 | 54 | |
| Game | `source/Game/AnimScriptMisc.cpp` | 8 | 10 | |
| Game | `source/Game/Automobile.cpp` | 46 | 349 | |
| Game | `source/Game/Bike.cpp` | 45 | 158 | |
| Game | `source/Game/Boat.cpp` | 24 | 64 | |
| Game | `source/Game/Building.cpp` | 5 | 0 | Pure C++ |
| Game | `source/Game/Cam.cpp` | 47 | 33 | |
| Game | `source/Game/Camera.cpp` | 61 | 67 | |
| Game | `source/Game/Cheat.cpp` | 40 | 21 | |
| Game | `source/Game/Clock.cpp` | 19 | 4 | |
| Game | `source/Game/DummyObject.cpp` | 13 | 1 | |
| Game | `source/Game/DynamicEntity.cpp` | 40 | 88 | |
| Game | `source/Game/Effect2d.cpp` | 23 | 2 | |
| Game | `source/Game/Entity.cpp` | 85 | 173 | |
| Game | `source/Game/EventHandler.cpp` | 55 | 50 | |
| Game | `source/Game/Events.cpp` | 300 | 120 | |
| Game | `source/Game/EventsAI.cpp` | 129 | 167 | |
| Game | `source/Game/Explosion.cpp` | 64 | 263 | |
| Game | `source/Game/FactoriesMisc.cpp` | 60 | 159 | |
| Game | `source/Game/FileMgr.cpp` | 19 | 39 | |
| Game | `source/Game/Fire.cpp` | 41 | 79 | |
| Game | `source/Game/Font.cpp` | 71 | 26 | |
| Game | `source/Game/Game.cpp` | 23 | 198 | |
| Game | `source/Game/Garages.cpp` | 50 | 95 | |
| Game | `source/Game/General.cpp` | 4 | 0 | Pure C++ |
| Game | `source/Game/Heli.cpp` | 52 | 212 | |
| Game | `source/Game/Hud.cpp` | 20 | 48 | |
| Game | `source/Game/IkManager.cpp` | 45 | 104 | |
| Game | `source/Game/InteriorPortal.cpp` | 41 | 106 | |
| Game | `source/Game/IplStore.cpp` | 33 | 54 | |
| Game | `source/Game/LoadingScreens.cpp` | 7 | 11 | Intro skip enabled |
| Game | `source/Game/ModelInfo.cpp` | 124 | 57 | |
| Game | `source/Game/Object.cpp` | 55 | 197 | |
| Game | `source/Game/Pad.cpp` | 22 | 22 | |
| Game | `source/Game/Ped.cpp` | 159 | 534 | |
| Game | `source/Game/PedAttractor.cpp` | 19 | 32 | |
| Game | `source/Game/PedAudio.cpp` | 79 | 371 | |
| Game | `source/Game/PedData.cpp` | 29 | 36 | |
| Game | `source/Game/PedFormation.cpp` | 11 | 15 | |
| Game | `source/Game/PedIntelligence.cpp` | 78 | 197 | |
| Game | `source/Game/PedMoveBlend.cpp` | 46 | 284 | `ProcessMovement` (`0xA3A200`) currently disabled |
| Game | `source/Game/Physical.cpp` | 62 | 208 | |
| Game | `source/Game/Pickups.cpp` | 50 | 111 | |
| Game | `source/Game/Plane.cpp` | 15 | 39 | |
| Game | `source/Game/PlayerDummyPed.cpp` | 43 | 211 | |
| Game | `source/Game/PlayerInfo.cpp` | 34 | 120 | |
| Game | `source/Game/PortalTracker.cpp` | 30 | 98 | |
| Game | `source/Game/Radar.cpp` | 25 | 63 | |
| Game | `source/Game/Scanners.cpp` | 37 | 121 | |
| Game | `source/Game/Stats.cpp` | 19 | 4 | |
| Game | `source/Game/Streaming.cpp` | 41 | 39 | |
| Game | `source/Game/Task.cpp` | 21 | 47 | |
| Game | `source/Game/TaskMove.cpp` | 16 | 8 | |
| Game | `source/Game/TasksCombat.cpp` | 36 | 31 | |
| Game | `source/Game/TasksCombatArrest.cpp` | 312 | 1037 | |
| Game | `source/Game/TasksComplex.cpp` | 55 | 26 | |
| Game | `source/Game/TasksComplexMiscA.cpp` | 141 | 587 | |
| Game | `source/Game/TasksComplexMiscB.cpp` | 135 | 516 | |
| Game | `source/Game/TasksMove.cpp` | 21 | 4 | |
| Game | `source/Game/TasksMoveNav.cpp` | 245 | 857 | |
| Game | `source/Game/TasksSimple.cpp` | 31 | 26 | |
| Game | `source/Game/TasksSimpleMisc.cpp` | 232 | 490 | |
| Game | `source/Game/TasksVehicle.cpp` | 49 | 33 | |
| Game | `source/Game/TasksVehicleDrive.cpp` | 239 | 671 | |
| Game | `source/Game/Timer.cpp` | 10 | 16 | |
| Game | `source/Game/Train.cpp` | 61 | 49 | |
| Game | `source/Game/TxdStore.cpp` | 23 | 3 | |
| Game | `source/Game/Vehicle.cpp` | 170 | 390 | |
| Game | `source/Game/Wanted.cpp` | 33 | 97 | |
| Game | `source/Game/WeaponInfo.cpp` | 70 | 139 | |
| Game | `source/Game/Weather.cpp` | 10 | 12 | |
| Game | `source/Game/World.cpp` | 5 | 1 | `CPhysicsWorld::InjectHooks()` currently disabled in `CWorld::InjectHooks()` |
| Game | `source/Game/Zones.cpp` | 28 | 19 | |
| Rage | `source/Rage/fiStream.cpp` | 7 | 1 | |
| Rage | `source/Rage/phArchetype.cpp` | 15 | 1 | |
| Rage | `source/Rage/phArticulatedCollider.cpp` | 40 | 34 | |
| Rage | `source/Rage/phBound.cpp` | 4 | 0 | Pure C++ |
| Rage | `source/Rage/phBoundBVH.cpp` | 8 | 1 | |
| Rage | `source/Rage/phBoundComposite.cpp` | 10 | 0 | Pure C++ |
| Rage | `source/Rage/phCollider.cpp` | 49 | 10 | |
| Rage | `source/Rage/phConstraint.cpp` | 5 | 0 | Pure C++ |
| Rage | `source/Rage/phInst.cpp` | 22 | 16 | |
| Rage | `source/Rage/phLevelNew.cpp` | 3 | 0 | Pure C++ |
| Rage | `source/Rage/phSimulator.cpp` | 1 | 1 | |

---

## Compatibility & Diagnostics (`dllmain.cpp`, `Tools/`)

- **Complete Edition Compatibility on `1.0.7.0`** *(for downgraded Complete Edition installs)*:
  - Multi-WTD DLC radio HUD logo fix
  - Stubbing missing Complete Edition script natives (e.g., `0x2C89A1F9` / `SCRT70`)
- **PDB-Backed VEH Crash Handler (`dllmain.cpp`):**
  - Resolves `gta4_reversed.pdb` symbols and source file/line numbers via `dbghelp.dll` (`StackWalk64` + raw `ESP` dump + `Access Violation` read/write details).
- **In-Game Test Menu (`source/Tools/DebugMenu.*`) & `[TEST]` Logger (`Core::Log::InfoOnce`):**
  - Dear ImGui D3D9 overlay (`F10` / `Insert` toggle, mouse-controlled with DirectInput8/WndProc isolation) with `World & Time`, `Player & Gameplay`, and `Test Events Log` tabs.

---

## Repository Structure

```text
source/
├── Core/        # Hook engine, logging (InfoOnce), math (Vector/Matrix), Pool helpers
├── Game/        # GTA IV game classes (CEntity, CPed, CVehicle, CCam, CWeaponInfo, CWorld, ...)
├── Rage/        # RAGE physics engine (phBound*, phArchetype, phInst, phCollider*, phLevelNew, ...)
├── Tools/       # In-game Dear ImGui D3D9 DebugMenu
└── dllmain.cpp  # ASI entry point, PDB VEH crash logger, compatibility & hook registration
third_party/
└── imgui/       # Vendored Dear ImGui (Win32 + D3D9 backends)
```

---

## Building

### Requirements
- Windows (x86 target)
- MSVC x86 C++20 toolchain (Visual Studio / Build Tools or Portable MSVC)
- CMake `3.20+` and Ninja (or Visual Studio generator)
- No external system dependencies required (`third_party/imgui` is vendored)

### Build Steps

You can run `build.bat` directly, or build manually from an **x86 Native Tools Command Prompt**:

```bat
cmake -S . -B build/Release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release
```

The compiled output is written to:
- `bin/Release/gta4_reversed.asi`
- `bin/Release/gta4_reversed.pdb`

### Running in Game
1. Make sure you have a legitimate GTA IV `1.0.7.0` installation with an ASI loader (e.g., Ultimate ASI Loader) and **ZolikaPatch** installed.
2. In `ZolikaPatch.ini`, **enable `LaunchWithPlayGTAIV=1` and `SkipLauncher=1`** (both must be enabled so `1.0.7.0` launches cleanly without base-game `RMN60` / `DFA` startup errors, which are unrelated to `gta4_reversed.asi`). Keep all other optional `ZolikaPatch` features disabled (`=0`) to avoid hook conflicts.
3. Copy `bin/Release/gta4_reversed.asi` (and optionally `.pdb` for crash stack traces) into your GTA IV root folder.
4. Launch the game (`PlayGTAIV.exe` / `GTAIV.exe`) and check `gta4_reversed.log` for initialization and any VEH diagnostics.

---

## Contributing

Contributions are very welcome! See [CONTRIBUTING.md](CONTRIBUTING.md) for coding conventions, hooking rules, struct verification guidelines, and good starting areas.
