# GTA IV (`1.0.7.0` x86) Class & Function Map

This document maps the real binary scope of `GTAIV.exe` (`1.0.7.0` x86) against the currently implemented modules in `gta4-reversed`. It contains **only metadata** (class names, RTTI/vtable addresses, virtual slot counts, and hook counts — no decompiled code).

---

## 1. Binary Overview (`GTAIV.exe 1.0.7.0`)

- **Total Functions:** `43,742`
- **RTTI Type Descriptors (`.?AV` / `.?AU`):** `4,019`
  - `rage::` (RAGE engine: physics, audio, graphics, streaming, net): `2,773`
  - `C*` (Game classes, excluding `CTask*`): `685`
  - `CTask*` (Ped/Vehicle AI task classes): `331`
  - `aud*` (Top-level audio classes): `27`
  - Other (`ART`, `NMutils`, callbacks, templates): `203`
- **Mapped Vtables:** `3,414` (`44,608` total virtual function slots across all vtables)
- **Currently Implemented Hooks:** `4,548` unique functions (`4,647` registrations across `87` `Core`/`Game`/`Rage` modules, plus compatibility hooks in `dllmain.cpp`)

> **Notes:**
> - Static/utility classes without virtual functions (`CTimer`, `CClock`, `CWeather`, `CWorld`, `CGeneral`, `CPickups`, `CGame`, `CFileMgr`, `CStreaming`, etc.) do not have RTTI entries or vtables; their total function count must be tracked via call-graph/namespace clustering in IDA.
> - `0 Hook::Call` in the table below indicates zero remaining address-based fallbacks inside the **currently implemented functions** of that file — it does **not** mean 100% of the class is reversed (compare `Hooked` vs `Vtable Slots`).

---

## 2. Implemented Modules vs. Vtable & Dependency Status

| Module | File | Hooked | Unique `Hook::Call` | Call Sites | IDA Vtable | Vtable Slots | Status |
| --- | --- | ---: | ---: | ---: | --- | ---: | --- |
| Core | `source/Core/Matrix.cpp` | 1 | 0 | 0 | — | — | 0 Hook::Call |
| Core | `source/Core/Pool.cpp` | 9 | 0 | 0 | — | — | 0 Hook::Call |
| Core | `source/Core/Vector.cpp` | 2 | 0 | 0 | — | — | 0 Hook::Call |
| Game | `source/Game/AnimPlayer.cpp` | 60 | 36 | 54 | — | — | Partial |
| Game | `source/Game/AnimScriptMisc.cpp` | 8 | 5 | 7 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Automobile.cpp` | 46 | 210 | 339 | — | — | Partial |
| Game | `source/Game/Bike.cpp` | 45 | 107 | 155 | — | — | Partial |
| Game | `source/Game/Boat.cpp` | 24 | 47 | 63 | — | — | Partial |
| Game | `source/Game/Building.cpp` | 5 | 0 | 0 | `0xDA3A3C` | 51 | 0 Hook::Call (partial class) |
| Game | `source/Game/Cam.cpp` | 47 | 17 | 33 | `0xD80464` | 11 | Partial |
| Game | `source/Game/Camera.cpp` | 61 | 49 | 67 | — | — | Partial |
| Game | `source/Game/Cheat.cpp` | 40 | 9 | 11 | — | — | Partial |
| Game | `source/Game/Clock.cpp` | 19 | 3 | 4 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/DummyObject.cpp` | 13 | 1 | 1 | `0xDA5994` | 51 | Low debt (<=10 calls) |
| Game | `source/Game/DynamicEntity.cpp` | 40 | 64 | 88 | `0xD82E14` | 55 | Partial |
| Game | `source/Game/Effect2d.cpp` | 23 | 1 | 2 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Entity.cpp` | 85 | 97 | 172 | `0xD83BAC` | 51 | Partial |
| Game | `source/Game/EventHandler.cpp` | 55 | 37 | 50 | — | — | Partial |
| Game | `source/Game/Events.cpp` | 300 | 57 | 87 | — | — | Partial |
| Game | `source/Game/EventsAI.cpp` | 129 | 83 | 149 | — | — | Partial |
| Game | `source/Game/Explosion.cpp` | 64 | 129 | 263 | — | — | Partial |
| Game | `source/Game/FactoriesMisc.cpp` | 60 | 84 | 159 | — | — | Partial |
| Game | `source/Game/FileMgr.cpp` | 21 | 13 | 17 | — | — | Partial |
| Game | `source/Game/Fire.cpp` | 41 | 51 | 78 | — | — | Partial |
| Game | `source/Game/Font.cpp` | 71 | 20 | 20 | — | — | Partial |
| Game | `source/Game/Game.cpp` | 23 | 145 | 198 | — | — | Partial |
| Game | `source/Game/Garages.cpp` | 50 | 51 | 94 | — | — | Partial |
| Game | `source/Game/General.cpp` | 4 | 0 | 0 | — | — | 0 Hook::Call |
| Game | `source/Game/Heli.cpp` | 52 | 114 | 199 | — | — | Partial |
| Game | `source/Game/Hud.cpp` | 20 | 34 | 48 | — | — | Partial |
| Game | `source/Game/IkManager.cpp` | 45 | 31 | 104 | — | — | Partial |
| Game | `source/Game/InteriorPortal.cpp` | 41 | 59 | 106 | — | — | Partial |
| Game | `source/Game/IplStore.cpp` | 33 | 30 | 54 | — | — | Partial |
| Game | `source/Game/LoadingScreens.cpp` | 7 | 9 | 10 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/ModelInfo.cpp` | 124 | 39 | 57 | `0xD7CD04` (Base) | 15 | Partial |
| Game | `source/Game/Object.cpp` | 55 | 81 | 197 | `0xD6D47C` | 72 | Partial |
| Game | `source/Game/Pad.cpp` | 22 | 5 | 13 | — | — | Partial |
| Game | `source/Game/Ped.cpp` | 159 | 253 | 530 | `0xD69844` | 81 | Partial |
| Game | `source/Game/PedAttractor.cpp` | 22 | 11 | 13 | — | — | Partial |
| Game | `source/Game/PedAudio.cpp` | 79 | 110 | 371 | — | — | Partial |
| Game | `source/Game/PedData.cpp` | 29 | 2 | 2 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/PedFormation.cpp` | 11 | 0 | 7 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/PedIntelligence.cpp` | 78 | 124 | 194 | — | — | Partial |
| Game | `source/Game/PedMoveBlend.cpp` | 45 | 93 | 276 | — | — | Partial |
| Game | `source/Game/Physical.cpp` | 62 | 93 | 208 | `0xD89F2C` | 72 | Partial |
| Game | `source/Game/Pickups.cpp` | 50 | 57 | 110 | — | — | Partial |
| Game | `source/Game/Plane.cpp` | 15 | 31 | 39 | — | — | Partial |
| Game | `source/Game/PlayerDummyPed.cpp` | 43 | 144 | 207 | — | — | Partial |
| Game | `source/Game/PlayerInfo.cpp` | 34 | 68 | 120 | — | — | Partial |
| Game | `source/Game/PortalTracker.cpp` | 30 | 40 | 98 | — | — | Partial |
| Game | `source/Game/Radar.cpp` | 27 | 5 | 7 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Scanners.cpp` | 37 | 63 | 116 | — | — | Partial |
| Game | `source/Game/Stats.cpp` | 19 | 4 | 4 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Streaming.cpp` | 46 | 24 | 31 | — | — | Partial |
| Game | `source/Game/Task.cpp` | 21 | 30 | 47 | — | — | Partial |
| Game | `source/Game/TaskMove.cpp` | 16 | 0 | 2 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/TasksCombat.cpp` | 41 | 28 | 42 | — | — | Partial |
| Game | `source/Game/TasksCombatArrest.cpp` | 312 | 464 | 1037 | — | — | Partial |
| Game | `source/Game/TasksComplex.cpp` | 55 | 16 | 19 | — | — | Partial |
| Game | `source/Game/TasksComplexMiscA.cpp` | 141 | 289 | 587 | — | — | Partial |
| Game | `source/Game/TasksComplexMiscB.cpp` | 135 | 243 | 516 | — | — | Partial |
| Game | `source/Game/TasksMove.cpp` | 21 | 4 | 4 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/TasksMoveNav.cpp` | 245 | 322 | 657 | — | — | Partial |
| Game | `source/Game/TasksSimple.cpp` | 31 | 20 | 24 | — | — | Partial |
| Game | `source/Game/TasksSimpleMisc.cpp` | 232 | 243 | 436 | — | — | Partial |
| Game | `source/Game/TasksVehicle.cpp` | 53 | 25 | 30 | — | — | Partial |
| Game | `source/Game/TasksVehicleDrive.cpp` | 239 | 343 | 671 | — | — | Partial |
| Game | `source/Game/Timer.cpp` | 10 | 5 | 6 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Train.cpp` | 61 | 34 | 46 | — | — | Partial |
| Game | `source/Game/TxdStore.cpp` | 23 | 3 | 3 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Vehicle.cpp` | 170 | 243 | 377 | `0xD82164` | 111 | Partial |
| Game | `source/Game/Wanted.cpp` | 33 | 45 | 97 | — | — | Partial |
| Game | `source/Game/WeaponInfo.cpp` | 70 | 54 | 139 | — | — | Partial |
| Game | `source/Game/Weather.cpp` | 10 | 4 | 4 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/World.cpp` | 5 | 1 | 1 | — | — | Low debt (<=10 calls) |
| Game | `source/Game/Zones.cpp` | 28 | 7 | 14 | — | — | Partial |
| Rage | `source/Rage/fiStream.cpp` | 7 | 1 | 1 | — | — | Low debt (<=10 calls) |
| Rage | `source/Rage/phArchetype.cpp` | 15 | 1 | 1 | `0xEBC19C` | 21 | Low debt (<=10 calls) |
| Rage | `source/Rage/phArticulatedCollider.cpp` | 40 | 10 | 23 | `0xEBC78C` | 52 | Partial |
| Rage | `source/Rage/phBound.cpp` | 4 | 0 | 0 | `0xEBB9CC` | 52 | 0 Hook::Call (partial class) |
| Rage | `source/Rage/phBoundBVH.cpp` | 8 | 1 | 1 | `0xEBC2A4` | 63 | Low debt (<=10 calls) |
| Rage | `source/Rage/phBoundComposite.cpp` | 10 | 0 | 0 | `0xEBBB2C` | 54 | 0 Hook::Call (partial class) |
| Rage | `source/Rage/phCollider.cpp` | 49 | 5 | 10 | `0xEBBD14` | 50 | Low debt (<=10 calls) |
| Rage | `source/Rage/phConstraint.cpp` | 5 | 0 | 0 | `0xEBC778` | 3 | 0 Hook::Call (partial class) |
| Rage | `source/Rage/phInst.cpp` | 22 | 13 | 16 | `0xEBBAA4` | 32 | Partial |
| Rage | `source/Rage/phLevelNew.cpp` | 3 | 0 | 0 | `0xEBBE30` | 1 | 0 Hook::Call (partial class) |
| Rage | `source/Rage/phSimulator.cpp` | 1 | 1 | 1 | `0xEBBCF0` | 8 | Low debt (<=10 calls) |

---

## 3. Major Unimplemented Subsystems (From IDA RTTI)

- **AI & Tasks (`CTask*`):** Primary `CTask*` RTTI family (`331` classes) is now hooked across `source/Game/Tasks*.cpp` and is undergoing struct/offset and `Hook::Call` cleanup.
- **Audio (`aud*` / `rage::aud*`):** Sound engine, radio, speech, SFX managers.
- **Graphics (`rage::grc*` / `rage::grm*`):** D3D9 device, shaders, drawables, textures.
- **Script Engine (`rage::scrThread`, `CTheScripts`):** Script VM & native registration.
- **Remaining World Gameplay Managers:** `CPathFind`, `CCarGenerator`, `CRelationship`, `CStuntJumpManager` (`CTheZones`, `CGarages`, and `CExplosion` are already hooked).

---

## 4. Reference SDKs & Methodology

Just as `gta-reversed` cross-references `plugin-sdk`, we can cross-reference public GTA IV `1.0.7.0` community SDKs:
- **[Zolika1351/iv-sdk](https://github.com/Zolika1351/iv-sdk):** Class headers, struct offsets, enums, and `1.0.7.0` addresses.
- **[ClonkAndre/IV-SDK-DotNet](https://github.com/ClonkAndre/IV-SDK-DotNet):** Managed wrappers and documented field semantics.

**Verification Rule:** Never copy structs blindly. Always verify every offset, calling convention (`__thiscall` `ECX` vs `__cdecl` vs `__usercall` in IDA disassembly), and struct size (`VALIDATE_SIZE` / `VALIDATE_OFFSET`) against `GTAIV.exe 1.0.7.0` before hooking.
