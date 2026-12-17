# Game Classes Checklist (`C*`, `CTask*`, `aud*` & Static Managers)

> **Güncelleme:** `2026-12-17` | Üretici: `tools/gen_roadmap.py` | Hedef: `GTAIV.exe 1.0.7.0` (x86)

## Sayım Notu (Nasıl Okunmalı?)

- **Vtable olan sınıflar (`RTTI`):** `Sanal Slot` sayısı `GTAIV.exe`'deki vtable boyutunu, `Sınıfa Özgü Sanal` ise üst sınıftan miras alınmayıp bu sınıfta yeni eklenen / override edilen sanal fonksiyon sayısını gösterir *(çift sayımı önler)*. `__purecall` (`0x00401210`) hariç tutulur.
- **Non-virtual (statik / normal üye) fonksiyonlar:** `GTAIV.exe` PDB içermediği için non-virtual metod sayısı PE RTTI'da görünmez (ör. `CPed` 81 sanal slota sahipken `Ped.cpp`'de 159 fonksiyon hookludur çünkü non-virtual metodlar da dahildir). `tools/gen_roadmap.py --ida-json` verildiğinde toplam fonksiyon sayıları da otomatik eklenir.
- **Durum işaretleri:** `[ ]` Başlanmadı · `[~]` Kısmen hooklandı (veya `Hook::Call` borcu var) · `[x]` Tamamlandı.

### Özet: **701** `C*` + **334** `CTask*` + **27** `aud*` RTTI Sınıfı (`1062` toplam) + Statik/Non-RTTI Yöneticiler

---

## 1. Statik / Non-RTTI Game Yöneticileri

| Durum | Sınıf / Modül | Dosya | Hooklanan | Kalan `Hook::Call` (İç / Dış) | Rolü |
| :---: | --- | --- | ---: | --- | --- |
| `[~]` | `CGame` | `source/Game/Game.cpp` | 23 | 198 (19 iç / 179 dış) | Ana oyun başlatma, bölüm/episod döngüsü |
| `[~]` | `CWorld` | `source/Game/World.cpp` | 5 | 1 (0 iç / 1 dış) | Dünya sektör taramaları, entity ekleme/çıkarma (CPhysicsWorld dahil) |
| `[~]` | `CTimer` | `source/Game/Timer.cpp` | 10 | 6 (0 iç / 6 dış) | Kare zamanlayıcısı, TimeScale |
| `[~]` | `CClock` | `source/Game/Clock.cpp` | 19 | 4 (0 iç / 4 dış) | Oyun saati ve gün sayacı |
| `[~]` | `CWeather` | `source/Game/Weather.cpp` | 10 | 4 (0 iç / 4 dış) | Hava durumu geçişleri, yağmur/rüzgar/sis |
| `[~]` | `CCheat` | `source/Game/Cheat.cpp` | 40 | 11 (0 iç / 11 dış) | Hile kodları ve hile aksiyonları |
| `[x]` | `CGeneral` | `source/Game/General.cpp` | 4 | 0 (0 iç / 0 dış) | Açı/mesafe matematik yardımcıları (0 Hook::Call) |
| `[~]` | `CStreaming` | `source/Game/Streaming.cpp` | 46 | 31 (5 iç / 26 dış) | Model/IMG streaming yükleyici |
| `[~]` | `CTxdStore` | `source/Game/TxdStore.cpp` | 23 | 3 (0 iç / 3 dış) | Texture dictionary havuzu |
| `[~]` | `CModelInfo` | `source/Game/ModelInfo.cpp` | 124 | 57 (8 iç / 49 dış) | Model bilgi dizisi & tipleri (alt sınıflar RTTI'da) |
| `[~]` | `CFileMgr` | `source/Game/FileMgr.cpp` | 21 | 17 (0 iç / 17 dış) | Oyun dosya açma/okuma sarmalayıcıları |
| `[~]` | `CIplStore` | `source/Game/IplStore.cpp` | 33 | 54 (2 iç / 52 dış) | Harita IPL yerleştirme havuzu |
| `[~]` | `CFont` | `source/Game/Font.cpp` | 71 | 20 (0 iç / 20 dış) | HUD yazı çizimi (alt helper sınıfları RTTI'da) |
| `[~]` | `CRadar` | `source/Game/Radar.cpp` | 27 | 7 (0 iç / 7 dış) | Mini-harita ve blip yönetimi |
| `[~]` | `CHud` | `source/Game/Hud.cpp` | 20 | 48 (0 iç / 48 dış) | HUD elemanları ve yardım mesajları |
| `[~]` | `CLoadingScreens` | `source/Game/LoadingScreens.cpp` | 7 | 10 (0 iç / 10 dış) | Yükleme ekranları |
| `[~]` | `CPad` | `source/Game/Pad.cpp` | 22 | 13 (1 iç / 12 dış) | Klavye / gamepad girdi durumu |
| `[~]` | `CPickups` | `source/Game/Pickups.cpp` | 50 | 110 (1 iç / 109 dış) | Silah / can / para pickup yöneticisi |
| `[~]` | `CTheZones` | `source/Game/Zones.cpp` | 28 | 14 (0 iç / 14 dış) | Bölge/semt isimleri ve keşif durumu |
| `[~]` | `CGarages` | `source/Game/Garages.cpp` | 50 | 94 (11 iç / 83 dış) | Garaj ve Pay'n'Spray mantığı |
| `[~]` | `CExplosion` | `source/Game/Explosion.cpp` | 64 | 263 (38 iç / 225 dış) | Patlama oluşturma ve hasar yayılımı |
| `[~]` | `CStats` | `source/Game/Stats.cpp` | 19 | 4 (0 iç / 4 dış) | Oyuncu istatistikleri |
| `[~]` | `CPlayerInfo` | `source/Game/PlayerInfo.cpp` | 34 | 120 (28 iç / 92 dış) | Yerel/ağ oyuncu durumu |
| `[~]` | `CWanted` | `source/Game/Wanted.cpp` | 33 | 97 (38 iç / 59 dış) | Aranma seviyesi ve polis yönlendirmesi |
| `[~]` | `CWeaponInfo` | `source/Game/WeaponInfo.cpp` | 70 | 139 (12 iç / 127 dış) | Silah veri tablosu |
| `[~]` | `CCamera` | `source/Game/Camera.cpp` | 61 | 66 (12 iç / 54 dış) | Ana kamera yöneticisi (CCam sınıfları RTTI'da) |
| `[~]` | `CPedIntelligence` | `source/Game/PedIntelligence.cpp` | 78 | 194 (86 iç / 108 dış) | Ped görev & olay karar yöneticisi |
| `[~]` | `CPedData` | `source/Game/PedData.cpp` | 29 | 2 (0 iç / 2 dış) | Ped kişilik/grup/animasyon verisi |
| `[~]` | `CPedMoveBlend` | `source/Game/PedMoveBlend.cpp` | 45 | 276 (81 iç / 195 dış) | Ped hareket karışım denetleyicisi |
| `[~]` | `CPedAudio` | `source/Game/PedAudio.cpp` | 79 | 371 (36 iç / 335 dış) | Ped konuşma ve ayak sesi yöneticisi |
| `[~]` | `CPedFormation` | `source/Game/PedFormation.cpp` | 11 | 7 (5 iç / 2 dış) | Grup formasyon yöneticisi (alt sınıflar RTTI'da) |
| `[~]` | `CPedAttractor` | `source/Game/PedAttractor.cpp` | 22 | 13 (2 iç / 11 dış) | Ped çekici noktaları (alt sınıflar RTTI'da) |
| `[~]` | `CFireManager / CFire` | `source/Game/Fire.cpp` | 41 | 78 (6 iç / 72 dış) | Yangın simülasyonu (CFire RTTI kontrol edilmeli) |
| `[x]` | `CPools` | `source/Core/Pool.cpp` | 9 | 0 (0 iç / 0 dış) | Entity/Task/Event havuz yöneticisi |
| `[ ]` | `CPathFind` | (henüz yok) | 0 | — | Araç & yaya navigasyon düğümleri (yol ağı) |
| `[ ]` | `CCarGenerator / CTheCarGenerators` | (henüz yok) | 0 | — | Park halindeki araç üreticileri |
| `[ ]` | `CTheScripts` | (henüz yok) | 0 | — | SCO script yöneticisi ve native kayıtları |
| `[ ]` | `CPopulation` | (henüz yok) | 0 | — | Trafik & yaya yoğunluk üretimi |
| `[ ]` | `CRelationship` | (henüz yok) | 0 | — | Ped grup ilişkileri / düşmanlık matrisi |
| `[ ]` | `CShadows` | (henüz yok) | 0 | — | Dinamik gölge projeksiyonu |
| `[ ]` | `CStuntJumpManager` | (henüz yok) | 0 | — | Stunt atlayış takibi |
| `[~]` | `CCamFollowVehicle / CCam* (kalan)` | `source/Game/Cam.cpp` | 47 | 33 (2 iç / 31 dış) | Kamera mod alt sınıfları |

---

## 2. Game AI Task Sınıfları (`CTask*` — 334 sınıf)

| Durum | Sınıf | Üst Sınıf | Vtable | Sanal Slot | Sınıfa Özgü Sanal | Hooklanan | Dosya |
| :---: | --- | --- | --- | ---: | ---: | ---: | --- |
| `[~]` | `CTask` | `—` | `0xD87224` | 17 | 12 | 15 | `source/Game/Task.cpp` |
| `[~]` | `CTaskComplex` | `CTask` | `0xD872C4` | 21 | 9 | 4 | `source/Game/Task.cpp` |
| `[~]` | `CTaskComplexAimAndThrowProjectile` | `CTaskComplex` | `0xDCAE8C` | 21 | 7 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexArrestedAIPedAndDriveAway` | `CTaskComplex` | `0xD8EAE4` | 21 | 8 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexArrestPed` | `CTaskComplex` | `0xE9F48C` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexAvoidPlayerTargetting` | `CTaskComplex` | `0xD92BFC` | 21 | 7 | 0 | — |
| `[ ]` | `CTaskComplexBackOff` | `CTaskComplex` | `0xD8EA34` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexBeArrestedAndDrivenAway` | `CTaskComplex` | `0xD8EA8C` | 21 | 8 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCarDrive` | `CTaskComplex` | `0xD8131C` | 24 | 9 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarDriveBasic` | `CTaskComplex` | `0xD81264` | 22 | 8 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexCarDriveMission` | `CTaskComplexCarDrive` | `0xD813EC` | 24 | 5 | 2 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarDriveMissionFleeScene` | `CTaskComplexCarDriveMission` | `0xD816CC` | 24 | 3 | 4 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarDriveMissionKillPed` | `CTaskComplexCarDriveMission` | `0xD81734` | 24 | 3 | 4 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarDriveTimed` | `CTaskComplex` | `0xD812C4` | 21 | 6 | 6 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarDriveWander` | `CTaskComplexCarDrive` | `0xD81384` | 24 | 8 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCarReactToVehicleCollision` | `CTaskComplex` | `0xDCDFDC` | 21 | 7 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCarReactToVehicleCollisionGetOut` | `CTaskComplex` | `0xDCE04C` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCarSetTempAction` | `CTaskComplex` | `0xD8156C` | 21 | 7 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexChatScenario` | `CTaskComplexScenario` | `0xD6F554` | 24 | 8 | 0 | — |
| `[~]` | `CTaskComplexClearVehicleSeat` | `CTaskComplexVehicleSubtask` | `0xD881E4` | 25 | 6 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexClimbIntoVehicle` | `CTaskComplexVehicleSubtask` | `0xD8824C` | 25 | 7 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexClimbLadder` | `CTaskComplex` | `0xDCB194` | 21 | 7 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexClimbLadderFully` | `CTaskComplex` | `0xDCB1EC` | 21 | 7 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexCloseVehicleDoor` | `CTaskComplexVehicleSubtask` | `0xD8817C` | 25 | 6 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexCombat` | `CTaskComplex` | `0xD8E00C` | 21 | 10 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexCombatAdditionalTask` | `CTaskComplex` | `0xD8E6FC` | 21 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatAdvanceSubtask` | `CTaskComplexCombatSubtask` | `0xD8E144` | 26 | 10 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexCombatBustPed` | `CTaskComplexCombatSubtask` | `0xD8E454` | 26 | 9 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexCombatChargeSubtask` | `CTaskComplexCombatSubtask` | `0xD8E294` | 26 | 9 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexCombatClosestTargetInArea` | `CTaskComplex` | `0xD8E6A4` | 21 | 6 | 4 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatExecutePedSubtask` | `CTaskComplexCombatSubtask` | `0xD8E4C4` | 26 | 9 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatFireSubtask` | `CTaskComplexCombatSubtask` | `0xD8E0D4` | 26 | 10 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexCombatFlankSubtask` | `CTaskComplexCombatSubtask` | `0xD8E7AC` | 26 | 11 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatInvestigateSubtask` | `CTaskComplexCombatSubtask` | `0xD8E304` | 26 | 9 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatPersueInCarSubtask` | `CTaskComplexCombatSubtask` | `0xD8E374` | 26 | 9 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatPullFromCarSubtask` | `CTaskComplexCombatSubtask` | `0xD8E3E4` | 26 | 9 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatRetreatSubtask` | `CTaskComplexCombatSubtask` | `0xD8E224` | 26 | 10 | 8 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexCombatSeekCoverSubtask` | `CTaskComplexCombatSubtask` | `0xD8E1B4` | 26 | 10 | 4 | `source/Game/TasksCombat.cpp` |
| `[ ]` | `CTaskComplexCombatSubtask` | `CTaskComplex` | `0xD8E064` | 26 | 4 | 0 | — |
| `[~]` | `CTaskComplexControlMovement` | `CTaskComplex` | `0xD8664C` | 22 | 8 | 3 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexCop` | `CTaskComplex` | `0xE9F4E4` | 21 | 8 | 4 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexCopHelicopter` | `CTaskComplex` | `0xE9F134` | 21 | 7 | 3 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexDestroyCar` | `CTaskComplex` | `0xD8EDB4` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexDestroyCarArmed` | `CTaskComplex` | `0xD8EE0C` | 21 | 7 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexDie` | `CTaskComplex` | `0xD936CC` | 21 | 9 | 0 | — |
| `[~]` | `CTaskComplexDriveFireTruck` | `CTaskComplex` | `0xE9EF94` | 21 | 6 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexDrivePointRoute` | `CTaskComplex` | `0xD8179C` | 21 | 6 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexDriveToPoint` | `CTaskComplexCarDrive` | `0xD81454` | 24 | 6 | 9 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexDriveWanderForTime` | `CTaskComplexWaitForCondition` | `0xD6EFE4` | 22 | 6 | 2 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexDrivingScenario` | `CTaskComplexScenario` | `0xD6F41C` | 24 | 9 | 0 | — |
| `[~]` | `CTaskComplexEnterAnyCarAsDriver` | `CTaskComplex` | `0xD814BC` | 21 | 6 | 3 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexEscapeBlast` | `CTaskComplex` | `0xD904B4` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexEvasiveStep` | `CTaskComplex` | `0xD907BC` | 21 | 8 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexExtinguishFires` | `CTaskComplex` | `0xD92BA4` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexFallAndGetUp` | `CTaskComplex` | `0xDC2854` | 21 | 7 | 5 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexFleeAndDive` | `CTaskComplex` | `0xD903AC` | 21 | 9 | 8 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexFleeAnyMeans` | `CTaskComplex` | `0xD9045C` | 21 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexFleeShooting` | `CTaskComplexSmartFleeEntity` | `0xD90404` | 21 | 7 | 4 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexFollowLeaderAnyMeans` | `CTaskComplex` | `0xD8CA14` | 21 | 7 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexFollowLeaderInFormation` | `CTaskComplex` | `0xD8C9BC` | 21 | 6 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexFollowPatrolRoute` | `CTaskComplex` | `0xD85EFC` | 21 | 7 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexFollowPedFootsteps` | `CTaskComplex` | `0xD8CB24` | 22 | 8 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexGangDriveby` | `CTaskComplex` | `0xD8EEBC` | 21 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexGangHasslePed` | `CTaskComplex` | `0xD92004` | 21 | 8 | 0 | — |
| `[~]` | `CTaskComplexGetInCarScenario` | `CTaskComplexScenario` | `0xD6F3B4` | 24 | 8 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexGetOffBoat` | `CTaskComplex` | `0xD81674` | 21 | 7 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexGetOutOfWater` | `CTaskComplex` | `0xD85934` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexGetUpAndStandStill` | `CTaskComplex` | `0xDC28AC` | 21 | 6 | 4 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexGoIntoCover` | `CTaskComplex` | `0xD8E644` | 21 | 6 | 4 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexGoToAttractor` | `CTaskComplex` | `0xD8582C` | 21 | 8 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexGoToCarDoorAndStandStill` | `CTaskComplex` | `0xD8F34C` | 21 | 7 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexGoToPointAiming` | `CTaskComplex` | `0xD8564C` | 21 | 7 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexGoToPointAndStandStillTimed` | `CTaskComplexMoveGoToPointAndStandStill` | `0xD854D4` (+1) | 34 | 19 | 0 | — |
| `[~]` | `CTaskComplexGoToPointAnyMeans` | `CTaskComplex` | `0xD85884` | 21 | 6 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexGoToPointShooting` | `CTaskComplexGoToPointAiming` | `0xD85CC4` | 21 | 2 | 2 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexGun` | `CTaskComplex` | `0xD8C484` | 21 | 7 | 3 | `source/Game/TasksCombat.cpp` |
| `[~]` | `CTaskComplexHelicopterStrafe` | `CTaskComplex` | `0xD8E92C` | 21 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexHitResponse` | `CTaskComplex` | `0xD9377C` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexInjuredOnGround` | `CTaskComplex` | `0xD9361C` | 21 | 8 | 0 | — |
| `[ ]` | `CTaskComplexInvestigateDeadPed` | `CTaskComplex` | `0xD92AF4` | 21 | 7 | 0 | — |
| `[ ]` | `CTaskComplexInWater` | `CTaskComplex` | `0xD86B34` | 23 | 10 | 0 | — |
| `[~]` | `CTaskComplexJump` | `CTaskComplex` | `0xD92604` | 21 | 7 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexLeaveAnyCar` | `CTaskComplex` | `0xD59DD4` | 21 | 6 | 5 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexLeaveCarAndFlee` | `CTaskComplex` | `0xD811B4` | 21 | 6 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexLeaveCarAndWander` | `CTaskComplex` | `0xD8115C` | 21 | 6 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexMedicDriver` | `CTaskComplex` | `0xE9EF3C` | 21 | 6 | 3 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexMedicPassenger` | `CTaskComplex` | `0xE9EE8C` | 21 | 7 | 0 | — |
| `[ ]` | `CTaskComplexMedicTreatInjuredPed` | `CTaskComplex` | `0xE9EE34` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexMedicWandering` | `CTaskComplex` | `0xE9EEE4` | 21 | 6 | 1 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMelee` | `CTaskComplex` | `0xD68474` | 21 | 7 | 10 | `source/Game/TasksCombat.cpp` |
| `[ ]` | `CTaskComplexMobileChatScenario` | `CTaskComplexScenario` | `0xD6F5BC` | 24 | 8 | 0 | — |
| `[ ]` | `CTaskComplexMobileMakeCall` | `CTaskComplex` | `0xD6F1BC` | 21 | 8 | 0 | — |
| `[ ]` | `CTaskComplexMove` | `CTaskComplex` | `0xD873E4` (+1) | 34 | 14 | 0 | — |
| `[ ]` | `CTaskComplexMove_StepAwayFromCollisionObjects` | `CTaskComplexMove` | `0xDCC874` (+1) | 34 | 19 | 0 | — |
| `[~]` | `CTaskComplexMoveAboutInjured` | `CTaskComplex` | `0xD9382C` | 21 | 7 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMoveAroundCoverPoints` | `CTaskComplexMove` | `0xD85B3C` (+1) | 34 | 18 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexMoveAvoidOtherPedWhileWandering` | `CTaskComplexMove` | `0xDCC7E4` (+1) | 34 | 19 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMoveBeInFormation` | `CTaskComplexMove` | `0xD85E04` (+1) | 34 | 19 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMoveBetweenPointsScenario` | `CTaskComplexScenario` | `0xD6F484` | 24 | 10 | 9 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMoveCrossRoadAtTrafficLights` | `CTaskComplexMove` | `0xD85744` (+1) | 34 | 20 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexMoveCrowdAroundLocation` | `CTaskComplexMove` | `0xD85BCC` (+1) | 34 | 20 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexMoveFollowNavMeshRoute` | `CTaskComplexMove` | `0xD846FC` (+1) | 34 | 21 | 0 | — |
| `[~]` | `CTaskComplexMoveFollowPointRoute` | `CTaskComplexMove` | `0xD85E9C` (+1) | 35 | 21 | 8 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexMoveGetOntoMainNavMesh` | `CTaskComplexMove` | `0xD8466C` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveGetToPointContinuous` | `CTaskComplexMove` | `0xD85AAC` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveGoToPointAndStandStill` | `CTaskComplexMove` | `0xD85444` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveGoToPointRelativeToEntityAndStandStill` | `CTaskComplexMove` | `0xD85564` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveGoToPointStandStillAchieveHeading` | `CTaskComplexMove` | `0xD855F4` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveGoToShelterAndWait` | `CTaskComplexMove` | `0xD85C5C` (+1) | 34 | 19 | 0 | — |
| `[ ]` | `CTaskComplexMoveReturnToRoute` | `CTaskComplexMove` | `0xD845DC` (+1) | 34 | 18 | 0 | — |
| `[ ]` | `CTaskComplexMoveSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>` | `CTaskComplexMove` | `0xDAD9FC` (+1) | 34 | 21 | 0 | — |
| `[ ]` | `CTaskComplexMoveSeekEntity<CEntitySeekPosCalculatorStandard>` | `CTaskComplexMove` | `0xD6855C` (+1) | 34 | 21 | 0 | — |
| `[~]` | `CTaskComplexMoveSequence` | `CTaskComplexMove` | `0xD86E94` (+1) | 34 | 19 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexMoveWaitForTraffic` | `CTaskComplexMove` | `0xD857D4` (+1) | 34 | 19 | 0 | — |
| `[~]` | `CTaskComplexMoveWander` | `CTaskComplexMove` | `0xD85D54` (+1) | 34 | 19 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexNewExitVehicle` | `CTaskComplexVehicleSubtask` | `0xD882B4` | 25 | 8 | 4 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexNewGetInVehicle` | `CTaskComplexVehicleSubtask` | `0xD880AC` | 25 | 8 | 4 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexNewUseCover` | `CTaskComplex` | `0xD8E8CC` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexNM` | `CTaskComplex` | `0xDC1CC4` | 21 | 8 | 3 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexOnFire` | `CTaskComplex` | `0xD937D4` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexOpenVehicleDoor` | `CTaskComplexVehicleSubtask` | `0xD88114` | 25 | 7 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskComplexPickUpAndCarryObject` | `CTaskComplex` | `0xDCBA4C` | 21 | 7 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexPickUpObject` | `CTaskComplex` | `0xDCB99C` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexPlayerDrive` | `CTaskComplex` | `0xD815C4` | 21 | 7 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexPlayerGun` | `CTaskComplex` | `0xD809EC` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexPlayerIdles` | `CTaskComplex` | `0xD80A44` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexPlayerInCover` | `CTaskComplex` | `0xD80B8C` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexPlayerOnFoot` | `CTaskComplex` | `0xD8098C` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexPlayerPlaceCarBomb` | `CTaskComplex` | `0xD80BE4` | 21 | 7 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexPlayerSettingsTask` | `CTaskComplex` | `0xD80C3C` | 21 | 7 | 3 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexPoliceSniperScenario` | `CTaskComplexScenario` | `0xD6F624` | 24 | 9 | 0 | — |
| `[~]` | `CTaskComplexReact` | `CTaskComplex` | `0xD86C44` | 21 | 8 | 8 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexReactToGunAimedAt` | `CTaskComplex` | `0xD92B4C` | 21 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexReactToRanPedOver` | `CTaskComplex` | `0xD8161C` | 21 | 7 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexRevive` | `CTaskComplex` | `0xD93884` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexScenario` | `CTaskComplex` | `0xD6F214` | 24 | 4 | 0 | — |
| `[~]` | `CTaskComplexScreamInCarThenLeave` | `CTaskComplex` | `0xD8120C` | 21 | 7 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexSearchForPedInCar` | `CTaskComplex` | `0xE9F5EC` | 21 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexSearchForPedOnFoot` | `CTaskComplex` | `0xE9F53C` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexSearchWander` | `CTaskComplex` | `0xE9F594` | 21 | 6 | 4 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexSeatedScenario` | `CTaskComplexScenario` | `0xD6F2E4` | 24 | 10 | 11 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexSeekCover` | `CTaskComplex` | `0xDCB70C` | 23 | 9 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexSeekCoverShooting` | `CTaskComplexSeekCover` | `0xD8DFAC` | 23 | 3 | 3 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexSeekEntityAiming` | `CTaskComplex` | `0xD8CA6C` | 21 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset>` | `CTaskComplex` | `0xD8CAC4` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexSeperate` | `CTaskComplex` | `0xD8E5EC` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexSequence` | `CTaskComplex` | `0xD86E04` | 21 | 7 | 5 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexSetAndGuardArea` | `CTaskComplex` | `0xD8E534` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexShockingEvent` | `CTaskComplex` | `0xDCD094` | 22 | 1 | 0 | — |
| `[~]` | `CTaskComplexShockingEventFlee` | `CTaskComplexShockingEvent` | `0xDCD214` | 22 | 9 | 9 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexShockingEventGoto` | `CTaskComplexShockingEvent` | `0xDCD154` | 22 | 8 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexShockingEventHurryAway` | `CTaskComplexShockingEvent` | `0xDCD1B4` | 22 | 9 | 0 | — |
| `[ ]` | `CTaskComplexShockingEventWatch` | `CTaskComplexShockingEvent` | `0xDCD0F4` | 22 | 10 | 0 | — |
| `[~]` | `CTaskComplexShuffleBetweenSeats` | `CTaskComplex` | `0xD81514` | 21 | 7 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexSitDownThenIdleThenStandUp` | `CTaskComplex` | `0xD86DAC` | 21 | 7 | 0 | — |
| `[ ]` | `CTaskComplexSitIdle` | `CTaskComplex` | `0xD8675C` | 22 | 9 | 0 | — |
| `[~]` | `CTaskComplexSlideIntoCover` | `CTaskComplex` | `0xDCB76C` | 21 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexSmartFleeEntity` | `CTaskComplex` | `0xD90354` | 21 | 9 | 8 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexSmartFleePoint` | `CTaskComplex` | `0xD902FC` | 21 | 9 | 8 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskComplexStandGuard` | `CTaskComplex` | `0xD8E58C` | 22 | 8 | 0 | — |
| `[ ]` | `CTaskComplexStationaryScenario` | `CTaskComplexScenario` | `0xD6F27C` | 24 | 9 | 0 | — |
| `[~]` | `CTaskComplexStealCar` | `CTaskComplex` | `0xD81104` | 21 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexStuckInAir` | `CTaskComplex` | `0xDCC57C` | 21 | 6 | 3 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexThrowProjectile` | `CTaskComplex` | `0xDCAEE4` | 21 | 7 | 6 | `source/Game/TasksCombat.cpp` |
| `[ ]` | `CTaskComplexTrackEntity` | `CTaskComplex` | `0xD91FAC` | 21 | 7 | 0 | — |
| `[ ]` | `CTaskComplexTreatAccident` | `CTaskComplex` | `0xE9ED84` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexTurnToFaceEntityOrCoord` | `CTaskComplex` | `0xD858DC` | 21 | 6 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexUseAttractor` | `CTaskComplex` | `0xD868C4` | 21 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexUseClimbOnRoute` | `CTaskComplex` | `0xD8449C` | 21 | 7 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexUseDropDownOnRoute` | `CTaskComplex` | `0xD844F4` | 21 | 7 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexUseEffect` | `CTaskComplex` | `0xD86814` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexUseLadderOnRoute` | `CTaskComplex` | `0xD8454C` | 21 | 7 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskComplexUseMobilePhone` | `CTaskComplex` | `0xD86ADC` | 21 | 7 | 0 | — |
| `[~]` | `CTaskComplexUseMobilePhoneAndMovement` | `CTaskComplex` | `0xDAD804` | 21 | 7 | 3 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexUseSequence` | `CTaskComplex` | `0xD86B94` | 21 | 7 | 5 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexUseWaterCannon` | `CTaskComplex` | `0xE9EFEC` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexVehicleSubtask` | `CTaskComplex` | `0xD88044` | 25 | 5 | 0 | — |
| `[ ]` | `CTaskComplexWaitAtAttractor` | `CTaskComplex` | `0xD8686C` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexWaitForBus` | `CTaskComplex` | `0xD86974` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexWaitForCondition` | `CTaskComplex` | `0xD6EEC4` | 22 | 4 | 0 | — |
| `[~]` | `CTaskComplexWaitForDoorToBeOpen` | `CTaskComplexWaitForCondition` | `0xD6EF84` | 22 | 5 | 2 | `source/Game/TasksComplex.cpp` |
| `[ ]` | `CTaskComplexWaitForDryWeather` | `CTaskComplex` | `0xD8691C` | 21 | 6 | 0 | — |
| `[~]` | `CTaskComplexWaitForMyCarToStop` | `CTaskComplexWaitForCondition` | `0xD6EF24` | 22 | 4 | 2 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexWaitForSeatToBeFree` | `CTaskComplexWaitForCondition` | `0xD6F15C` | 22 | 5 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskComplexWaitForSteppingOut` | `CTaskComplexWaitForCondition` | `0xD87FE4` | 22 | 6 | 2 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexWaitForTime` | `CTaskComplexWaitForCondition` | `0xD6F044` | 22 | 5 | 1 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexWaitTillItsOkToStop` | `CTaskComplexWaitForCondition` | `0xD6F0A4` | 22 | 6 | 1 | `source/Game/TasksComplex.cpp` |
| `[~]` | `CTaskComplexWalkRoundCarWhileWandering` | `CTaskComplexMove` | `0xD908A4` (+1) | 34 | 19 | 7 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskComplexWalkRoundEntity` | `CTaskComplexMove` | `0xD9093C` (+1) | 34 | 21 | 0 | — |
| `[ ]` | `CTaskComplexWalkRoundFire` | `CTaskComplex` | `0xD90814` | 21 | 6 | 0 | — |
| `[ ]` | `CTaskComplexWalkWithPedScenario` | `CTaskComplexScenario` | `0xD6F4EC` | 24 | 8 | 0 | — |
| `[~]` | `CTaskComplexWander` | `CTaskComplex` | `0xD856A4` | 25 | 7 | 2 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexWanderCop` | `CTaskComplexWander` | `0xE9F644` | 25 | 9 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexWanderCriminal` | `CTaskComplexWander` | `0xE9F0CC` | 25 | 6 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexWanderFlee` | `CTaskComplexWander` | `0xD90294` | 25 | 7 | 7 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskComplexWanderingScenario` | `CTaskComplexScenario` | `0xD6F34C` | 24 | 9 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexWanderMedic` | `CTaskComplexWander` | `0xE9F044` | 25 | 6 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskComplexWanderStandard` | `CTaskComplexWander` | `0xD69794` | 25 | 6 | 2 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskInfo` | `—` | `0xD7F264` | 17 | 17 | 0 | — |
| `[ ]` | `CTaskInfoWithCloneTask` | `CTaskInfo` | `0xD7F2AC` | 17 | 10 | 0 | — |
| `[ ]` | `CTaskList` | `—` | `0xD86A24` | 1 | 1 | 0 | — |
| `[~]` | `CTaskMoveInterface` | `—` | `0xD871E8` | 13 | 10 | 1 | `source/Game/TaskMove.cpp` |
| `[ ]` | `CTaskSet` | `—` | `0xD70E00` | 1 | 1 | 0 | — |
| `[~]` | `CTaskSimple` | `CTask` | `0xD8726C` | 20 | 6 | 2 | `source/Game/Task.cpp` |
| `[ ]` | `CTaskSimpleAffectSecondaryBehaviour` | `CTaskSimple` | `0xD93174` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleAimGun` | `CTaskSimple` | `0xDCD67C` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleAnim` | `CTaskSimple` | `0xD8C64C` | 20 | 4 | 0 | — |
| `[~]` | `CTaskSimpleArrestPed` | `CTaskSimple` | `0xD8EE64` | 20 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleAssessInjuredPed` | `CTaskSimple` | `0xE9EDDC` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleBeHit` | `CTaskSimple` | `0xD8ED5C` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleBlendFromNM` | `CTaskSimple` | `0xDC1C6C` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleCarAlign` | `CTaskSimple` | `0xD8F3AC` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarCloseDoorFromInside` | `CTaskSimple` | `0xD8F4B4` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarCloseDoorFromOutside` | `CTaskSimple` | `0xD8F50C` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarGetIn` | `CTaskSimple` | `0xD8F564` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarGetOut` | `CTaskSimple` | `0xD8F66C` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarJumpOut` | `CTaskSimple` | `0xD8F6C4` | 20 | 6 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarOpenDoorFromOutside` | `CTaskSimple` | `0xD8F404` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarOpenLockedDoorFromOutside` | `CTaskSimple` | `0xD8F45C` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarSetPedInVehicle` | `CTaskSimple` | `0xD8F614` | 20 | 5 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskSimpleCarSetPedOut` | `CTaskSimple` | `0xD8F71C` | 20 | 5 | 3 | `source/Game/TasksVehicle.cpp` |
| `[~]` | `CTaskSimpleCarShuffle` | `CTaskSimple` | `0xD8F5BC` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarSlowBeDraggedOut` | `CTaskSimple` | `0xD8F7CC` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleCarSlowDragPedOut` | `CTaskSimple` | `0xD8F774` | 20 | 5 | 5 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleClearLookAt` | `CTaskSimple` | `0xD86A84` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleClimb` | `CTaskSimple` | `0xDCB45C` | 20 | 5 | 3 | `source/Game/TasksSimple.cpp` |
| `[~]` | `CTaskSimpleClimbLadder` | `CTaskSimple` | `0xDCB244` | 20 | 7 | 3 | `source/Game/TasksSimple.cpp` |
| `[~]` | `CTaskSimpleCombatRoll` | `CTaskSimple` | `0xD8DF54` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleCower` | `CTaskSimpleRunAnim` | `0xD8D1B4` | 21 | 3 | 0 | — |
| `[~]` | `CTaskSimpleCreateCarAndGetIn` | `CTaskSimple` | `0xD8F87C` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleDead` | `CTaskSimple` | `0xD93724` | 20 | 7 | 0 | — |
| `[ ]` | `CTaskSimpleDie` | `CTaskSimple` | `0xD935C4` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleDoNothing` | `CTaskSimple` | `0xD6F104` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleDuck` | `CTaskSimple` | `0xD931CC` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleDuckToggle` | `CTaskSimple` | `0xD865F4` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleFall` | `CTaskSimple` | `0xDC27A4` | 20 | 5 | 4 | `source/Game/TasksSimple.cpp` |
| `[~]` | `CTaskSimpleFireGun` | `CTaskSimple` | `0xDCD874` | 20 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimpleGetUp` | `CTaskSimple` | `0xDC27FC` | 20 | 5 | 4 | `source/Game/TasksSimple.cpp` |
| `[ ]` | `CTaskSimpleHandsUp` | `CTaskSimpleRunTimedAnim` | `0xD92C54` | 21 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleHitFromBack` | `CTaskSimpleRunAnim` | `0xD906FC` | 21 | 2 | 0 | — |
| `[ ]` | `CTaskSimpleHitFromFront` | `CTaskSimpleRunAnim` | `0xD938DC` | 21 | 2 | 0 | — |
| `[ ]` | `CTaskSimpleHitFromLeft` | `CTaskSimpleRunAnim` | `0xD934F4` | 21 | 2 | 0 | — |
| `[ ]` | `CTaskSimpleHitFromRight` | `CTaskSimpleRunAnim` | `0xD9355C` | 21 | 2 | 0 | — |
| `[ ]` | `CTaskSimpleHitHead` | `CTaskSimple` | `0xD90764` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleHitWall` | `CTaskSimpleRunAnim` | `0xD84354` | 21 | 2 | 0 | — |
| `[~]` | `CTaskSimpleIK` | `—` | `0xD79238` | 4 | 4 | 3 | `source/Game/IkManager.cpp` |
| `[ ]` | `CTaskSimpleInjuredOnGroundTransition` | `CTaskSimple` | `0xD93674` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleJumpBase` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[~]` | `CTaskSimpleJumpInAir` | `CTaskSimpleJumpBase` | `0xD926BC` | 21 | 21 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleJumpLand` | `CTaskSimpleJumpBase` | `0xD9271C` | 21 | 21 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleJumpLaunch` | `CTaskSimpleJumpBase` | `0xD9265C` | 21 | 21 | 4 | `source/Game/TasksSimple.cpp` |
| `[ ]` | `CTaskSimpleLeaveGroup` | `CTaskSimple` | `0xDAD964` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleLoadAnimPlayAnim` | `CTaskSimple` | `0xD8E874` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleMeleeActionResult` | `CTaskSimple` | `0xD684CC` | 20 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleMove` | `CTaskSimple` | `0xD87354` (+1) | 33 | 14 | 0 | — |
| `[ ]` | `CTaskSimpleMoveAchieveHeading` | `CTaskSimpleMove` | `0xD853B4` (+1) | 33 | 17 | 0 | — |
| `[~]` | `CTaskSimpleMoveBase` | `CTaskSimpleMove` | `0xD85144` (+1) | 35 | 12 | 2 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskSimpleMoveDoNothing` | `CTaskSimpleMove` | `0xD6973C` (+1) | 33 | 17 | 0 | — |
| `[~]` | `CTaskSimpleMoveGoToPoint` | `CTaskSimpleMoveBase` | `0xD851DC` (+1) | 37 | 21 | 7 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveGoToPointOnRoute` | `CTaskSimpleMoveGoToPoint` | `0xD8527C` (+1) | 37 | 18 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveInAir` | `CTaskSimpleMove` | `0xD807CC` (+1) | 33 | 17 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskSimpleMoveMeleeMovement` | `CTaskSimpleMove` | `0xD6841C` (+1) | 33 | 17 | 0 | — |
| `[~]` | `CTaskSimpleMoveNone` | `CTaskSimpleMove` | `0xD85024` (+1) | 33 | 17 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMovePathfindProblem` | `CTaskSimpleMoveStandStill` | `0xD850B4` (+1) | 33 | 15 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMovePlayer` | `CTaskSimpleMove` | `0xD80B34` (+1) | 33 | 17 | 4 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveSlideToCoord` | `CTaskSimpleMove` | `0xD85A1C` (+1) | 33 | 19 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveStandStill` | `CTaskSimpleMove` | `0xD86544` (+1) | 33 | 18 | 5 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveSwim` | `CTaskSimple` | `0xD80A9C` | 22 | 8 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveTrackingEntity` | `CTaskSimpleMoveBase` | `0xD8531C` (+1) | 35 | 18 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[~]` | `CTaskSimpleMoveWaitForNavMeshSpecialActionEvent` | `CTaskSimpleMoveStandStill` | `0xD84444` (+1) | 33 | 15 | 3 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskSimpleNetworkClone` | `CTaskSimple` | `0xE9FA9C` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleNewGangDriveBy` | `CTaskSimple` | `0xD8EF14` | 20 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleNM` | `CTaskSimple` | `0xDC1564` | 29 | 11 | 0 | — |
| `[ ]` | `CTaskSimpleNMBalance` | `CTaskSimpleNM` | `0xDC18AC` | 29 | 11 | 0 | — |
| `[ ]` | `CTaskSimpleNMBrace` | `CTaskSimpleNM` | `0xDC1744` | 29 | 11 | 0 | — |
| `[ ]` | `CTaskSimpleNMExplosion` | `CTaskSimpleNM` | `0xDC1924` | 29 | 7 | 0 | — |
| `[ ]` | `CTaskSimpleNMFallDown` | `CTaskSimpleNM` | `0xDC1BF4` | 29 | 8 | 0 | — |
| `[ ]` | `CTaskSimpleNMFlinch` | `CTaskSimpleNM` | `0xDC1B04` | 29 | 11 | 0 | — |
| `[ ]` | `CTaskSimpleNMHighFall` | `CTaskSimpleNM` | `0xDC1834` | 29 | 10 | 0 | — |
| `[~]` | `CTaskSimpleNMJumpRollFromRoadVehicle` | `CTaskSimpleNM` | `0xDC1A8C` | 29 | 8 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleNMOnFire` | `CTaskSimpleNM` | `0xDC199C` | 29 | 8 | 0 | — |
| `[ ]` | `CTaskSimpleNMPose` | `CTaskSimpleNM` | `0xDC16CC` | 29 | 7 | 0 | — |
| `[ ]` | `CTaskSimpleNMRelax` | `CTaskSimpleNM` | `0xDC15DC` | 29 | 7 | 0 | — |
| `[ ]` | `CTaskSimpleNMRollUpAndRelax` | `CTaskSimpleNMRelax` | `0xDC1654` | 29 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleNMScriptControl` | `CTaskSimpleNM` | `0xDC1A14` | 29 | 9 | 0 | — |
| `[ ]` | `CTaskSimpleNMShot` | `CTaskSimpleNM` | `0xDC17BC` | 29 | 11 | 0 | — |
| `[ ]` | `CTaskSimpleNMSit` | `CTaskSimpleNM` | `0xDC1B7C` | 29 | 7 | 0 | — |
| `[ ]` | `CTaskSimpleNone` | `CTaskSimple` | `0xD810AC` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleOpenDoor` | `CTaskSimple` | `0xD86C9C` | 20 | 6 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimplePathfindProblem` | `CTaskSimpleStandStill` | `0xD843B4` | 20 | 3 | 6 | `source/Game/TasksMoveNav.cpp` |
| `[ ]` | `CTaskSimplePause` | `CTaskSimple` | `0xD808DC` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimplePauseSystemTimer` | `CTaskSimple` | `0xD80934` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimplePickUpObject` | `CTaskSimple` | `0xDCB944` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimplePlayAnimAndSlideIntoCover` | `CTaskSimple` | `0xD8E984` | 20 | 6 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimplePlayAnimAndSlideOutOfCover` | `CTaskSimple` | `0xD8E9DC` | 20 | 6 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimplePlayerAimProjectile` | `CTaskSimple` | `0xDCAF44` | 20 | 6 | 6 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimplePlayerBeArrested` | `CTaskSimple` | `0xD8EFC4` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimplePlayRandomAmbients` | `CTaskSimple` | `0xD7C5FC` | 20 | 6 | 3 | `source/Game/TasksSimple.cpp` |
| `[ ]` | `CTaskSimplePlaySwatSignalAnim` | `CTaskSimple` | `0xD8E81C` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimplePlayUpperCombatAnim` | `CTaskSimple` | `0xD8E754` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimplePutDownObject` | `CTaskSimple` | `0xDCB9F4` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimplePutOnHelmet` | `CTaskSimple` | `0xD93224` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleReloadGun` | `CTaskSimple` | `0xDCDA3C` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleRunAnim` | `CTaskSimpleAnim` | `0xD8C6A4` | 20 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleRunDictAnim` | `CTaskSimpleAnim` | `0xD8C7AC` | 20 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleRunNamedAnim` | `CTaskSimpleAnim` | `0xD84F94` | 20 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleRunScriptAnim` | `CTaskSimpleAnim` | `0xD8C6FC` | 20 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleRunTimedAnim` | `CTaskSimpleAnim` | `0xD8C754` | 20 | 3 | 0 | — |
| `[ ]` | `CTaskSimpleSay` | `CTaskSimple` | `0xDAD754` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleSayAudio` | `CTaskSimple` | `0xD86D54` | 20 | 6 | 0 | — |
| `[~]` | `CTaskSimpleSetCharCombatDecisionMaker` | `CTaskSimple` | `0xDAD90C` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleSetCharDecisionMaker` | `CTaskSimple` | `0xDAD8B4` | 20 | 4 | 0 | — |
| `[~]` | `CTaskSimpleSetCharIgnoreWeaponRangeFlag` | `CTaskSimple` | `0xDAD7AC` | 20 | 4 | 4 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimpleSetPedAsAutoDriver` | `CTaskSimple` | `0xD8F824` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleShakeFist` | `CTaskSimple` | `0xD9311C` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleShovePed` | `CTaskSimple` | `0xD86CF4` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleShunt` | `CTaskSimpleRunAnim` | `0xD8F984` | 20 | 4 | 0 | — |
| `[ ]` | `CTaskSimpleSidewaysDive` | `CTaskSimple` | `0xD80824` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleSitDown` | `CTaskSimple` | `0xD86704` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleSlideToCoord` | `CTaskSimpleRunNamedAnim` | `0xD8598C` | 20 | 6 | 4 | `source/Game/TasksSimple.cpp` |
| `[~]` | `CTaskSimpleSmashCarWindow` | `CTaskSimple` | `0xD8F9DC` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[ ]` | `CTaskSimpleStandStill` | `CTaskSimple` | `0xD8659C` | 20 | 6 | 0 | — |
| `[ ]` | `CTaskSimpleStandUp` | `CTaskSimple` | `0xD867BC` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleStartCar` | `CTaskSimpleRunAnim` | `0xD8F92C` | 20 | 4 | 6 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleSwapWeapon` | `CTaskSimple` | `0xD8FD0C` | 20 | 5 | 4 | `source/Game/TasksSimple.cpp` |
| `[ ]` | `CTaskSimpleTakeOffHelmet` | `CTaskSimple` | `0xD9327C` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleThrowGrenadeFromVehicle` | `CTaskSimple` | `0xD8EF6C` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |
| `[~]` | `CTaskSimpleThrowProjectile` | `CTaskSimple` | `0xDCAF9C` | 20 | 6 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[ ]` | `CTaskSimpleTired` | `CTaskSimple` | `0xD866AC` | 20 | 7 | 0 | — |
| `[~]` | `CTaskSimpleTogglePedThreatScanner` | `CTaskSimple` | `0xDAD85C` | 20 | 5 | 5 | `source/Game/TasksCombatArrest.cpp` |
| `[~]` | `CTaskSimpleTriggerLookAt` | `CTaskSimple` | `0xD86A2C` | 20 | 5 | 2 | `source/Game/TasksSimple.cpp` |
| `[ ]` | `CTaskSimpleWaitForBus` | `CTaskSimple` | `0xD869CC` | 20 | 5 | 0 | — |
| `[ ]` | `CTaskSimpleWaitUntilAreaCodesMatch` | `CTaskSimpleStandStill` | `0xD86BEC` | 20 | 5 | 0 | — |
| `[~]` | `CTaskSimpleWaitUntilPedIsOutCar` | `CTaskSimple` | `0xD8F8D4` | 20 | 5 | 4 | `source/Game/TasksVehicleDrive.cpp` |

---

## 3. Game Sınıfları (`C*` — 701 sınıf)

| Durum | Sınıf | Üst Sınıf | Vtable | Sanal Slot | Sınıfa Özgü Sanal | Hooklanan | Dosya |
| :---: | --- | --- | --- | ---: | ---: | ---: | --- |
| `[~]` | `C2dEffect` | `—` | `0xD745B4` | 30 | 29 | 15 | `source/Game/Effect2d.cpp` |
| `[ ]` | `CAddModelInfoReferenceDC` | `CBaseDC` | `0xD5589C` | 6 | 4 | 0 | — |
| `[ ]` | `CAddTxdReferenceDC` | `CBaseDC` | `0xD55848` | 6 | 4 | 0 | — |
| `[ ]` | `CAlterWantedLevelEvent` | `CNetworkEvent` | `0xEA0514` | 24 | 5 | 0 | — |
| `[~]` | `CAnimAssociations` | `—` | `0xD77B24` | 3 | 3 | 4 | `source/Game/AnimScriptMisc.cpp` |
| `[~]` | `CAnimAssociationsNY` | `CAnimAssociations` | `0xE9ED28` | 3 | 2 | 2 | `source/Game/AnimScriptMisc.cpp` |
| `[ ]` | `CAnimatedBuilding` | `CDynamicEntity` | `0xDC3434` | 55 | 8 | 0 | — |
| `[~]` | `CAnimPlayer` | `—` | `0xD8ACB8` | 3 | 3 | 35 | `source/Game/AnimPlayer.cpp` |
| `[ ]` | `CAnimRequestHelper` | `—` | `0xD6CA04` | 1 | 1 | 0 | — |
| `[ ]` | `CAnimTaskInfo` | `CAnimTaskInfoBase` | `0xD7F45C` | 17 | 17 | 0 | — |
| `[ ]` | `CAnimTaskInfoBase` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CAtdNodeAnimChangePooledObject` | `rage::atDNode<CAnimChange,CAtdVirtualBase>` | `0xD84010` | 1 | 1 | 0 | — |
| `[ ]` | `CAtdNodeAnimPlayerPooledObject` | `rage::atDNode<CAnimPlayer,CAtdVirtualBase>` | `0xD84008` | 1 | 1 | 0 | — |
| `[ ]` | `CAtdNodeFrameAddress` | `rage::atDNode<CReplayMgr::CInterpInfo *,rage::datBase>` | `0xD529BC` | 1 | 1 | 0 | — |
| `[ ]` | `CAtdNodeNetworkArrayHandler` | `rage::atDNode<CNetworkArrayHandler *,rage::datBase>` | `0xEA0904` | 1 | 1 | 0 | — |
| `[ ]` | `CAtdVirtualBase` | `—` | `0xD83F7C` | 1 | 1 | 0 | — |
| `[~]` | `CAudioAttr` | `C2dEffect` | `0xD7D1C4` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[~]` | `CAutomobile` | `CVehicle` | `0xDB3C3C` | 116 | 33 | 46 | `source/Game/Automobile.cpp` |
| `[ ]` | `CBaseDC` | `—` | `0xD50380` | 6 | 3 | 0 | — |
| `[~]` | `CBaseModelInfo` | `CVirtualBase` | `0xD7CD04` | 15 | 15 | 37 | `source/Game/ModelInfo.cpp` |
| `[~]` | `CBike` | `CVehicle` | `0xDB4064` | 112 | 28 | 45 | `source/Game/Bike.cpp` |
| `[~]` | `CBoat` | `CVehicle` | `0xDCA0E4` | 112 | 21 | 24 | `source/Game/Boat.cpp` |
| `[~]` | `CBuilding` | `CEntity` | `0xDA3A3C` | 51 | 1 | 5 | `source/Game/Building.cpp` |
| `[ ]` | `CBuoyancyAttr` | `C2dEffect` | `0xD7D144` | 30 | 4 | 0 | — |
| `[~]` | `CCam` | `—` | `0xD80464` | 11 | 4 | 47 | `source/Game/Cam.cpp` |
| `[ ]` | `CCam1stPerson` | `CCam` | `0xDC7E04` | 11 | 8 | 0 | — |
| `[ ]` | `CCam2Player` | `CCam` | `0xDC82BC` | 11 | 8 | 0 | — |
| `[ ]` | `CCam2PlayerVeh` | `CCam` | `0xDC7C8C` | 11 | 8 | 0 | — |
| `[ ]` | `CCamAimWeapon` | `CCam` | `0xDB1F1C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamAimWeaponVeh` | `CCam` | `0xDC7B14` | 11 | 8 | 0 | — |
| `[ ]` | `CCamAnimated` | `CCam` | `0xDC6D24` | 11 | 8 | 0 | — |
| `[ ]` | `CCamBusted` | `CCam` | `0xDC8600` | 11 | 8 | 0 | — |
| `[ ]` | `CCamCinematic` | `CCam` | `0xDBC32C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamCinematicCamMan` | `CCam` | `0xDBE89C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamCinematicHeliChase` | `CCam` | `0xDC7694` | 11 | 9 | 0 | — |
| `[ ]` | `CCamCinematicVehOffset` | `CCam` | `0xDC687C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamCinematography` | `CCam` | `0xDC7374` | 11 | 8 | 0 | — |
| `[ ]` | `CCamCutscene` | `CCam` | `0xDB8D40` | 11 | 8 | 0 | — |
| `[ ]` | `CCamDebug` | `CCam` | `0xDC62F4` | 11 | 9 | 0 | — |
| `[ ]` | `CCamFinal` | `CCam` | `0xD73E70` | 11 | 9 | 0 | — |
| `[ ]` | `CCamFireTruck` | `CCam` | `0xDC71E4` | 11 | 8 | 0 | — |
| `[ ]` | `CCamFollowPed` | `CCam` | `0xDB2468` | 11 | 9 | 0 | — |
| `[ ]` | `CCamFollowVehicle` | `CCam` | `0xD82B10` | 11 | 10 | 0 | — |
| `[ ]` | `CCamFpsWeapon` | `CCam` | `0xDBC16C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamFree` | `CCam` | `0xDC6680` | 11 | 9 | 0 | — |
| `[ ]` | `CCamGame` | `CCam` | `0xD64490` | 11 | 8 | 0 | — |
| `[ ]` | `CCamHistory` | `CCam` | `0xDC7814` | 11 | 8 | 0 | — |
| `[ ]` | `CCamIdle` | `CCam` | `0xDBC6AC` | 11 | 8 | 0 | — |
| `[ ]` | `CCamIntermezzo` | `CCam` | `0xDB2F90` | 11 | 8 | 0 | — |
| `[ ]` | `CCamInterp` | `CCam` | `0xDBC4C8` | 11 | 8 | 0 | — |
| `[ ]` | `CCamMarket` | `CCam` | `0xDC64CC` | 11 | 9 | 0 | — |
| `[ ]` | `CCamPhoto` | `CCam` | `0xDC8434` | 11 | 8 | 0 | — |
| `[ ]` | `CCamPlayerSettings` | `CCam` | `0xD836C0` | 11 | 9 | 0 | — |
| `[ ]` | `CCamRadar` | `CCam` | `0xDC7054` | 11 | 9 | 0 | — |
| `[ ]` | `CCamReplay` | `CCam` | `0xDA639C` | 11 | 10 | 0 | — |
| `[ ]` | `CCamScript` | `CCam` | `0xDC879C` | 11 | 8 | 0 | — |
| `[ ]` | `CCamScripted` | `CCam` | `0xDC8140` | 11 | 9 | 0 | — |
| `[ ]` | `CCamScriptInstruction` | `—` | `0xD99828` | 3 | 1 | 0 | — |
| `[ ]` | `CCamScriptInstruction_ActivateCam` | `CCamScriptInstruction` | `0xD999A8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_ActivateViewport` | `CCamScriptInstruction` | `0xD99AB8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_AddInterpCustomSpeedGraphMarker` | `CCamScriptInstruction` | `0xD99D08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_AddPedToCinematographyAI` | `CCamScriptInstruction` | `0xD99B38` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_AttachCamToViewport` | `CCamScriptInstruction` | `0xD99AC8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_CamProcess` | `CCamScriptInstruction` | `0xD99CE8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DestroyAllCams` | `CCamScriptInstruction` | `0xD99978` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DestroyCam` | `CCamScriptInstruction` | `0xD99968` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DisableIntermezzoCams` | `CCamScriptInstruction` | `0xD99E88` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DoFadeIn_Q` | `CCamScriptInstruction` | `0xD99B78` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DoFadeIn_UNHACKED_Q` | `CCamScriptInstruction` | `0xD99B98` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DoFadeOut_Q` | `CCamScriptInstruction` | `0xD99B88` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_DoFadeOut_UNHACKED_Q` | `CCamScriptInstruction` | `0xD99BA8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_EnableCamCollision` | `CCamScriptInstruction` | `0xD99CC8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_EnableDebugCam` | `CCamScriptInstruction` | `0xD99C78` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_ForceTelescopeCam` | `CCamScriptInstruction` | `0xD99D28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_InheritRoll` | `CCamScriptInstruction` | `0xD99928` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_InsertSplineNode` | `CCamScriptInstruction` | `0xD999E8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_InterpolateToGameCam` | `CCamScriptInstruction` | `0xD99848` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_InterpolateToScriptCam` | `CCamScriptInstruction` | `0xD99858` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_PointCamAtObj_Q` | `CCamScriptInstruction` | `0xD99BF8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_PointCamAtPed_Q` | `CCamScriptInstruction` | `0xD99BE8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_PointCamAtVehicle_Q` | `CCamScriptInstruction` | `0xD99BD8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_PropagateCam` | `CCamScriptInstruction` | `0xD999D8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_ResetCamSplineCustomSpeedGraph` | `CCamScriptInstruction` | `0xD99E18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_ResetInterpCustomSpeedGraph` | `CCamScriptInstruction` | `0xD99D18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_Restore_Q` | `CCamScriptInstruction` | `0xD99B58` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_RestoreJumpCut_Q` | `CCamScriptInstruction` | `0xD99B68` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SequenceEmpty` | `CCamScriptInstruction` | `0xD99B28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SequenceStartProcessing` | `CCamScriptInstruction` | `0xD99B08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SequenceStopProcessing` | `CCamScriptInstruction` | `0xD99B18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SequenceWait` | `CCamScriptInstruction` | `0xD99AF8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamBehindPed_Q` | `CCamScriptInstruction` | `0xD99BB8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCameraControlsDisabledWithPlayerControls` | `CCamScriptInstruction` | `0xD99D98` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamInFrontPed_Q` | `CCamScriptInstruction` | `0xD99BC8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamLookAtPos_Q` | `CCamScriptInstruction` | `0xD99F08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamPos_Q` | `CCamScriptInstruction` | `0xD99EF8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamRot_Q` | `CCamScriptInstruction` | `0xD99F18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamSplineCustomSpeedGraph` | `CCamScriptInstruction` | `0xD99E28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCamTargetPed` | `CCamScriptInstruction` | `0xD99E08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCinematicButtonEnabled` | `CCamScriptInstruction` | `0xD99D48` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCinematicCam_Q` | `CCamScriptInstruction` | `0xD99C18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetCollideWithPeds` | `CCamScriptInstruction` | `0xD99D58` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetDollyZoomLock` | `CCamScriptInstruction` | `0xD99D78` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetDrunkCam` | `CCamScriptInstruction` | `0xD99D88` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFar` | `CCamScriptInstruction` | `0xD99898` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFarDOF` | `CCamScriptInstruction` | `0xD998B8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFollowPedPitchLimitDown` | `CCamScriptInstruction` | `0xD99E48` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFollowPedPitchLimitUp` | `CCamScriptInstruction` | `0xD99E38` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFollowVehicleCamOffset` | `CCamScriptInstruction` | `0xD99F28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFollowVehiclePitchLimitDown` | `CCamScriptInstruction` | `0xD99E68` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFollowVehiclePitchLimitUp` | `CCamScriptInstruction` | `0xD99E58` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetFOV` | `CCamScriptInstruction` | `0xD99878` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetGameCameraControlsActive` | `CCamScriptInstruction` | `0xD99C68` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetGameCamHeading` | `CCamScriptInstruction` | `0xD99C98` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetGameCamPitch` | `CCamScriptInstruction` | `0xD99CA8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetGameFollowVehicleCamSubMode` | `CCamScriptInstruction` | `0xD99CF8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintAdvancedParams` | `CCamScriptInstruction` | `0xD99DF8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintFOV` | `CCamScriptInstruction` | `0xD99DC8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintMoveInDist` | `CCamScriptInstruction` | `0xD99DD8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintMoveInDistDefault` | `CCamScriptInstruction` | `0xD99DE8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintTimes` | `CCamScriptInstruction` | `0xD99DA8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetHintTimesDefault` | `CCamScriptInstruction` | `0xD99DB8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpDetail_Rot_Style_Angles` | `CCamScriptInstruction` | `0xD99A78` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpDetail_Rot_Style_Quats` | `CCamScriptInstruction` | `0xD99A88` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpGraphTypePos` | `CCamScriptInstruction` | `0xD99A38` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpGraphTypeRot` | `CCamScriptInstruction` | `0xD99A48` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpolationTime_Q` | `CCamScriptInstruction` | `0xD99C08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpStateSrc` | `CCamScriptInstruction` | `0xD99A58` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpStyleCore` | `CCamScriptInstruction` | `0xD99A28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetInterpStyleDetailed` | `CCamScriptInstruction` | `0xD99A68` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookDampingParams` | `CCamScriptInstruction` | `0xD99958` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookTargetCam` | `CCamScriptInstruction` | `0xD99918` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookTargetEntity` | `CCamScriptInstruction` | `0xD99908` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookTargetOffset` | `CCamScriptInstruction` | `0xD99ED8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookTargetOffsetRelative` | `CCamScriptInstruction` | `0xD99948` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetLookTargetPos` | `CCamScriptInstruction` | `0xD99EB8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetMotionBlur` | `CCamScriptInstruction` | `0xD998C8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetName` | `CCamScriptInstruction` | `0xD99868` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetNear` | `CCamScriptInstruction` | `0xD99888` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetNearDOF` | `CCamScriptInstruction` | `0xD998A8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetPos` | `CCamScriptInstruction` | `0xD99E98` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetPosTargetEntity` | `CCamScriptInstruction` | `0xD998E8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetPosTargetOffset` | `CCamScriptInstruction` | `0xD99EC8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetPosTargetOffsetRelative` | `CCamScriptInstruction` | `0xD998F8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetProstituteCamActive` | `CCamScriptInstruction` | `0xD99D38` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetRoll` | `CCamScriptInstruction` | `0xD998D8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetRot` | `CCamScriptInstruction` | `0xD99EA8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetRotOrder` | `CCamScriptInstruction` | `0xD99E78` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetScreenFade` | `CCamScriptInstruction` | `0xD99EE8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetScriptFollowCamHeading` | `CCamScriptInstruction` | `0xD99CB8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetScriptModeActive` | `CCamScriptInstruction` | `0xD99838` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetShake` | `CCamScriptInstruction` | `0xD99988` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetSniperZoomFactor` | `CCamScriptInstruction` | `0xD99C88` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetSplineDuration` | `CCamScriptInstruction` | `0xD999F8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetSplineProgress` | `CCamScriptInstruction` | `0xD99A08` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetSplineSpeedConstant` | `CCamScriptInstruction` | `0xD99A18` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetSplineSpeedGraph` | `CCamScriptInstruction` | `0xD99B48` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetStockShake` | `CCamScriptInstruction` | `0xD99998` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetTelescopeCamAngleLimits` | `CCamScriptInstruction` | `0xD99D68` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetViewport` | `CCamScriptInstruction` | `0xD99A98` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetViewportDest` | `CCamScriptInstruction` | `0xD99AA8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetViewportMirrored` | `CCamScriptInstruction` | `0xD99C38` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetViewportPriority` | `CCamScriptInstruction` | `0xD99AE8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetViewportShape` | `CCamScriptInstruction` | `0xD99C28` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetWidescreenBorders` | `CCamScriptInstruction` | `0xD99C48` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SetWidescreenBordersInstant` | `CCamScriptInstruction` | `0xD99C58` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_SnapShotCam` | `CCamScriptInstruction` | `0xD99CD8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_UnAttachCam` | `CCamScriptInstruction` | `0xD999B8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_UnAttachCamFromViewport` | `CCamScriptInstruction` | `0xD99AD8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_UnInheritRollCam` | `CCamScriptInstruction` | `0xD99938` | 3 | 2 | 0 | — |
| `[ ]` | `CCamScriptInstruction_UnPointCam` | `CCamScriptInstruction` | `0xD999C8` | 3 | 2 | 0 | — |
| `[ ]` | `CCamSector` | `CCam` | `0xDC6154` | 11 | 9 | 0 | — |
| `[ ]` | `CCamShake` | `CCam` | `0xDC8914` | 11 | 8 | 0 | — |
| `[ ]` | `CCamSkeleton` | `CCam` | `0xDC8A8C` | 11 | 8 | 0 | — |
| `[ ]` | `CCamSpline` | `CCam` | `0xDC74FC` | 11 | 8 | 0 | — |
| `[ ]` | `CCamTrans` | `CCam` | `0xD720B4` | 11 | 8 | 0 | — |
| `[ ]` | `CCamViewFind` | `CCam` | `0xDC6A04` | 11 | 8 | 0 | — |
| `[ ]` | `CCamViewports` | `CCam` | `0xDC799C` | 11 | 9 | 0 | — |
| `[ ]` | `CCamViewSeq` | `CCam` | `0xDC6B94` | 11 | 8 | 0 | — |
| `[ ]` | `CCamWasted` | `CCam` | `0xDC7FA0` | 11 | 9 | 0 | — |
| `[ ]` | `CCamWeaponAiming` | `CCam` | `0xDC6EC8` | 11 | 8 | 0 | — |
| `[ ]` | `CChangeRadioStationEvent` | `CNetworkEvent` | `0xEA05E4` | 24 | 6 | 0 | — |
| `[ ]` | `CClearRenderTargetDC` | `CBaseDC` | `0xD55968` | 6 | 4 | 0 | — |
| `[ ]` | `CComplexClearVehicleSeatTaskInfo` | `CStatusTaskInfo` | `0xD80094` | 20 | 3 | 0 | — |
| `[ ]` | `CComplexClimbIntoVehicleTaskInfo` | `CStatusTaskInfo` | `0xD800EC` | 20 | 3 | 0 | — |
| `[ ]` | `CComplexClimbLadderTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FB6C` | 17 | 9 | 0 | — |
| `[ ]` | `CComplexCombatRetreatInfo` | `CTaskInfoWithCloneTask` | `0xD7F6E4` | 17 | 9 | 0 | — |
| `[ ]` | `CComplexFallAndGetUpTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F8C4` | 17 | 9 | 0 | — |
| `[ ]` | `CComplexGangDrivebyTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F964` | 17 | 10 | 0 | — |
| `[ ]` | `CComplexGunTaskInfo` | `CStatusAndTargetTaskInfo` | `0xD7F9AC` | 20 | 12 | 0 | — |
| `[ ]` | `CComplexJumpTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F87C` | 17 | 9 | 0 | — |
| `[ ]` | `CComplexNewExitVehicleTaskInfo` | `CVehicleTaskInfo` | `0xD7FA5C` | 21 | 12 | 0 | — |
| `[ ]` | `CComplexNewGetInVehicleTaskInfo` | `CVehicleTaskInfo` | `0xD7FA04` | 21 | 12 | 0 | — |
| `[ ]` | `CComplexNewUseCoverInfo` | `CTaskInfoWithCloneTask` | `0xD7FE44` | 17 | 10 | 0 | — |
| `[ ]` | `CComplexOnFireInfo` | `CTaskInfoWithCloneTask` | `0xD7FDB4` | 17 | 4 | 0 | — |
| `[ ]` | `CComplexOpenVehicleDoorTaskInfo` | `CStatusTaskInfo` | `0xD8003C` | 20 | 3 | 0 | — |
| `[ ]` | `CComplexPickUpAndCarryObjectTaskInfo` | `CStatusAndTargetTaskInfo` | `0xD7FAB4` | 20 | 13 | 0 | — |
| `[ ]` | `CComplexSlideIntoCoverInfo` | `CTaskInfoWithCloneTask` | `0xD7FDFC` | 17 | 10 | 0 | — |
| `[ ]` | `CCreatePickupEvent` | `CNetworkEvent` | `0xEA057C` | 24 | 6 | 0 | — |
| `[ ]` | `CCreateRenderListGroupDC` | `CBaseDC` | `0xD55B28` | 6 | 4 | 0 | — |
| `[ ]` | `CCustomShaderEffectAnimUVFX` | `CCustomShaderEffectBase` | `0xDD91FC` | 14 | 13 | 0 | — |
| `[ ]` | `CCustomShaderEffectBase` | `—` | `0xDCAC8C` | 9 | 9 | 0 | — |
| `[ ]` | `CCustomShaderEffectDC` | `CBaseDC` | `0xD55BD4` | 6 | 4 | 0 | — |
| `[ ]` | `CCustomShaderEffectPedBoneDamageFX` | `CCustomShaderEffectBase` | `0xDA7730` | 9 | 6 | 0 | — |
| `[ ]` | `CCustomShaderEffectPedProp` | `CCustomShaderEffectBase` | `0xDCC3D8` | 9 | 5 | 0 | — |
| `[ ]` | `CCustomShaderEffectVehicleFX` | `CCustomShaderEffectBase` | `0xDCBD3C` | 9 | 8 | 0 | — |
| `[ ]` | `CCutsceneObject` | `CObject` | `0xDB8F2C` | 72 | 20 | 0 | — |
| `[ ]` | `CDataBlockArrayHandler` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CDataBlockDC` | `CBaseDC` | `0xD555FC` | 6 | 5 | 0 | — |
| `[ ]` | `CDeadInfo` | `CTaskInfoWithCloneTask` | `0xD7FC44` | 17 | 10 | 0 | — |
| `[ ]` | `CDeltaBuffer` | `CMessageBuffer` | `0xEA0B38` | 3 | 1 | 0 | — |
| `[ ]` | `CDieInfo` | `CTaskInfoWithCloneTask` | `0xD7FBFC` | 17 | 4 | 0 | — |
| `[ ]` | `CDispatchOrderArrayHandler` | `CNetworkArrayHandler` | `0xE9F414` | 28 | 16 | 0 | — |
| `[ ]` | `CDoorBreakEvent` | `CNetworkEvent` | `0xEA07EC` | 24 | 6 | 0 | — |
| `[ ]` | `CDrawCommandAllocator` | `rage::sysMemAllocator` | `0xD5550C` | 29 | 8 | 0 | — |
| `[ ]` | `CDrawCurvedWindowDC` | `CBaseDC` | `0xD55AD4` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawDefLight` | `CBaseDC` | `0xD55688` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawEntityDC` | `CBaseDC` | `0xD55928` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawFragDC` | `CBaseDC` | `0xD55B9C` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawFragTypeDC` | `CBaseDC` | `0xD5566C` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawMobilePhoneCameraDC` | `CBaseDC` | `0xD55864` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPedDC` | `CBaseDC` | `0xD55B64` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPedPropDC` | `CBaseDC` | `0xD55650` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPedPropsDC` | `CBaseDC` | `0xD55B80` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPhoneDC_NY` | `CBaseDC` | `0xE9E968` | 6 | 3 | 0 | — |
| `[ ]` | `CDrawPlayerDC` | `CBaseDC` | `0xD55B48` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPolyLoadingClockDC` | `CBaseDC` | `0xD55AF0` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawPtxEffectInst` | `CBaseDC` | `0xD558D4` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawRadarCircleDC` | `CBaseDC` | `0xD55A2C` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawRadarMapSectionDC` | `CBaseDC` | `0xD559F4` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawRadioHudTextDC` | `CBaseDC` | `0xD55A10` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawRectDC` | `CBaseDC` | `0xD55AB8` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSkinnedEntityDC` | `CBaseDC` | `0xD55BB8` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSLODPedDC` | `CBaseDC` | `0xD55BF0` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSpriteDC` | `CBaseDC` | `0xD55A64` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSpriteInPerspectiveDC` | `CBaseDC` | `0xD55A80` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSpritePerspDC` | `CBaseDC` | `0xD55B0C` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawSpriteUVDC` | `CBaseDC` | `0xD55A9C` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawTriShapeDC` | `CBaseDC` | `0xD55A48` | 6 | 4 | 0 | — |
| `[ ]` | `CDrawWaterSurfaceDC` | `CBaseDC` | `0xD556A4` | 6 | 4 | 0 | — |
| `[~]` | `CDummyObject` | `CEntity` | `0xDA5994` | 51 | 3 | 13 | `source/Game/DummyObject.cpp` |
| `[~]` | `CDummyPed` | `CDynamicEntity` | `0xDAFA24` | 58 | 17 | 11 | `source/Game/PlayerDummyPed.cpp` |
| `[ ]` | `CDummyTask` | `—` | `0xDC30E0` | 12 | 9 | 0 | — |
| `[ ]` | `CDummyTask_Dead` | `CDummyTask_PlayAnim` | `0xDC324C` | 12 | 7 | 0 | — |
| `[ ]` | `CDummyTask_FallDownAndGetUp` | `CDummyTask` | `0xDC31E4` | 12 | 7 | 0 | — |
| `[ ]` | `CDummyTask_Flee` | `CDummyTask` | `0xDC317C` | 12 | 7 | 0 | — |
| `[ ]` | `CDummyTask_Injured` | `CDummyTask_PlayAnim` | `0xDC3280` | 12 | 5 | 0 | — |
| `[ ]` | `CDummyTask_PlayAnim` | `CDummyTask` | `0xDC3218` | 12 | 7 | 0 | — |
| `[ ]` | `CDummyTask_ShockingEventWatch` | `CDummyTask` | `0xDC31B0` | 12 | 6 | 0 | — |
| `[ ]` | `CDummyTask_Stationary` | `CDummyTask` | `0xDC3114` | 12 | 9 | 0 | — |
| `[ ]` | `CDummyTask_Wander` | `CDummyTask` | `0xDC3148` | 12 | 7 | 0 | — |
| `[~]` | `CDynamicEntity` | `CEntity` | `0xD82E14` | 55 | 22 | 35 | `source/Game/DynamicEntity.cpp` |
| `[ ]` | `CDynamicPickupsArrayHandler` | `CNetworkArrayHandler` | `0xEB5554` | 28 | 11 | 0 | — |
| `[ ]` | `CEndDrawListDC` | `CBaseDC` | `0xD55634` | 6 | 5 | 0 | — |
| `[~]` | `CEntity` | `CVirtualBase` | `0xD83BAC` | 51 | 51 | 85 | `source/Game/Entity.cpp` |
| `[~]` | `CEntityScanner` | `CExpensiveProcess` | `0xD8B794` | 2 | 2 | 4 | `source/Game/Scanners.cpp` |
| `[ ]` | `CEntitySeekPosCalculator` | `—` | `0xD683CC` | 2 | 2 | 0 | — |
| `[ ]` | `CEntitySeekPosCalculatorRadiusAngleOffset` | `CEntitySeekPosCalculator` | `0xDAD9B8` | 2 | 2 | 0 | — |
| `[ ]` | `CEntitySeekPosCalculatorStandard` | `CEntitySeekPosCalculator` | `0xD683D8` | 2 | 1 | 0 | — |
| `[ ]` | `CEntitySeekPosCalculatorXYOffset` | `CEntitySeekPosCalculator` | `0xD8C9A8` | 2 | 2 | 0 | — |
| `[~]` | `CEscalatorAttr` | `C2dEffect` | `0xD7CDC4` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[~]` | `CEvent` | `—` | `0xD70E1C` | 21 | 17 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventAcquaintancePed` | `CEventEditableResponse` | `0xD7154C` | 22 | 6 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventAcquaintancePedDislike` | `CEventAcquaintancePed` | `0xD8087C` | 22 | 5 | 4 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAcquaintancePedHate` | `CEventAcquaintancePed` | `0xD696A4` | 22 | 5 | 6 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAcquaintancePedHateBadlyLit` | `CEventAcquaintancePed` | `0xD8B404` | 22 | 6 | 4 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAcquaintancePedLike` | `CEventAcquaintancePed` | `0xD8B3A4` | 22 | 4 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAcquaintancePedRespect` | `CEventAcquaintancePed` | `0xD8B344` | 22 | 4 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAcquaintancePedWanted` | `CEventAcquaintancePed` | `0xD7CA74` | 22 | 5 | 5 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventAttractor` | `CEventEditableResponse` | `0xD71494` | 22 | 6 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventBuildingCollision` | `CEvent` | `0xD7115C` | 21 | 8 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventCallForCover` | `CEventEditableResponse` | `0xD8DEF4` | 22 | 8 | 6 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventCarUndriveable` | `CEvent` | `0xD71944` | 21 | 7 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventClimbLadderOnRoute` | `CEvent` | `0xD71CDC` | 21 | 7 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventClimbNavMeshOnRoute` | `CEvent` | `0xD71D34` | 21 | 7 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventCommunicateEvent` | `CEvent` | `0xD71B1C` | 21 | 10 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventCopCarBeingStolen` | `CEvent` | `0xD7188C` | 21 | 6 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventDamage` | `CEventEditableResponse` | `0xD92E94` | 22 | 15 | 15 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventDeadPed` | `CEventEditableResponse` | `0xD92F4C` | 22 | 8 | 6 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventDeath` | `CEvent` | `0xD92EF4` | 21 | 5 | 5 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventDraggedOutCar` | `CEventEditableResponse` | `0xD711B4` | 22 | 8 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventEditableResponse` | `CEvent` | `0xD70E84` | 22 | 3 | 4 | `source/Game/Events.cpp` |
| `[~]` | `CEventFactory` | `—` | `0xD70E10` | 2 | 1 | 3 | `source/Game/Events.cpp` |
| `[~]` | `CEventFactoryNY` | `CEventFactory` | `0xE9ED04` | 2 | 2 | 1 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventFireNearby` | `CEventEditableResponse` | `0xD719FC` | 22 | 8 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventFlushTasks` | `CEvent` | `0xD83874` | 21 | 7 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventGivePedTask` | `CEvent` | `0xD7166C` | 22 | 10 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventGlobalGroup` | `CEventGroup` | `0xD9008C` | 1 | 1 | 3 | `source/Game/EventHandler.cpp` |
| `[~]` | `CEventGroup` | `—` | `0xD90084` | 1 | 1 | 3 | `source/Game/EventHandler.cpp` |
| `[~]` | `CEventGunAimedAt` | `CEventEditableResponse` | `0xD715AC` | 22 | 10 | 8 | `source/Game/Events.cpp` |
| `[~]` | `CEventGunShot` | `CEventEditableResponse` | `0xD70F44` | 22 | 15 | 10 | `source/Game/Events.cpp` |
| `[~]` | `CEventGunShotBulletImpact` | `CEventGunShotWhizzedBy` | `0xD71ABC` | 22 | 5 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventGunShotWhizzedBy` | `CEventGunShot` | `0xD71A5C` | 22 | 6 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventHandler` | `—` | `0xD8D214` | 84 | 75 | 4 | `source/Game/EventHandler.cpp` |
| `[~]` | `CEventHandlerNY` | `CEventHandler` | `0xE9F274` | 84 | 20 | 19 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventHealthLow` | `CEventEditableResponse` | `0xD8B4C4` | 22 | 6 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventHealthReallyLow` | `CEventEditableResponse` | `0xD8B524` | 22 | 6 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventImminentDanger` | `CEvent` | `0xD7960C` | 21 | 7 | 6 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventInAir` | `CEvent` | `0xD716CC` | 21 | 7 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventInjuredCryForHelp` | `CEventEditableResponse` | `0xD93494` | 22 | 8 | 3 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventInWater` | `CEvent` | `0xD717DC` | 21 | 7 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventLeaderEnteredCarAsDriver` | `CEvent` | `0xD8B584` | 21 | 7 | 5 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventLeaderEnteredCover` | `CEvent` | `0xD8B6E4` | 21 | 8 | 3 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventLeaderExitedCarAsDriver` | `CEvent` | `0xD8B5DC` | 21 | 6 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventLeaderHolsteredWeapon` | `CEvent` | `0xD8B634` | 21 | 8 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventLeaderLeftCover` | `CEvent` | `0xD8B73C` | 21 | 7 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventLeaderUnholsteredWeapon` | `CEvent` | `0xD8B68C` | 21 | 8 | 2 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventMeleeAction` | `CEventEditableResponse` | `0xD70EE4` | 22 | 12 | 8 | `source/Game/Events.cpp` |
| `[~]` | `CEventMustLeaveBoat` | `CEvent` | `0xD71724` | 21 | 8 | 8 | `source/Game/Events.cpp` |
| `[~]` | `CEventNewTask` | `CEvent` | `0xD68374` | 21 | 8 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventObjectCollision` | `CEvent` | `0xD71104` | 21 | 8 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventOnFire` | `CEvent` | `0xD79664` | 21 | 8 | 5 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventPedCollisionWithPed` | `CEvent` | `0xD710AC` | 21 | 9 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventPedCollisionWithPlayer` | `CEventPedCollisionWithPed` | `0xD8B234` | 21 | 3 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventPedEnteredMyVehicle` | `CEventEditableResponse` | `0xD7132C` | 22 | 8 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventPedOnCarRoof` | `CEvent` | `0xD71C2C` | 21 | 7 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventPedToChase` | `CEvent` | `0xD713E4` | 21 | 6 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventPedToFlee` | `CEvent` | `0xD7143C` | 21 | 6 | 4 | `source/Game/Events.cpp` |
| `[~]` | `CEventPlayerCollisionWithPed` | `CEventPedCollisionWithPed` | `0xD8B28C` | 21 | 3 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventPlayerLockOnTarget` | `CEvent` | `0xD71BD4` | 21 | 6 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventPotentialBeWalkedInto` | `CEvent` | `0xD712D4` | 21 | 9 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventPotentialGetRunOver` | `CEventEditableResponse` | `0xD71214` | 22 | 9 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventPotentialWalkIntoFire` | `CEventEditableResponse` | `0xD7199C` | 22 | 7 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventPotentialWalkIntoVehicle` | `CEventEditableResponse` | `0xD71274` | 22 | 8 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventRanOverPed` | `CEvent` | `0xD70FFC` | 21 | 9 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventRevived` | `CEvent` | `0xD7138C` | 21 | 6 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventScanner` | `—` | `0xD8B7B8` | 4 | 4 | 3 | `source/Game/Scanners.cpp` |
| `[~]` | `CEventScannerNY` | `CEventScanner` | `0xE9F3C8` | 4 | 4 | 1 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventScriptCommand` | `CEvent` | `0xD7160C` | 22 | 10 | 9 | `source/Game/Events.cpp` |
| `[~]` | `CEventScriptedAttractor` | `CEventAttractor` | `0xD8B2E4` | 22 | 3 | 3 | `source/Game/EventsAI.cpp` |
| `[~]` | `CEventSeenCop` | `CEventAcquaintancePed` | `0xD8B464` | 22 | 5 | 4 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventSeenPanickedPed` | `CEventEditableResponse` | `0xD71B74` | 22 | 7 | 5 | `source/Game/Events.cpp` |
| `[~]` | `CEventShocking` | `CEvent` | `0xD70FA4` | 21 | 9 | 6 | `source/Game/Events.cpp` |
| `[~]` | `CEventShoutTargetPosition` | `CEventEditableResponse` | `0xD6EE64` | 22 | 8 | 7 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventSoundDynamic` | `CEventEditableResponse` | `0xD7BE64` | 22 | 10 | 7 | `source/Game/Events.cpp`, `source/Game/EventsAI.cpp` |
| `[~]` | `CEventStaticCountReachedMax` | `CEvent` | `0xD71C84` | 21 | 7 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventStuckInAir` | `CEvent` | `0xD71834` | 21 | 9 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventSwitch2NM` | `CEvent` | `0xD71D8C` | 21 | 9 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventVehicleCollision` | `CEvent` | `0xD71054` | 21 | 9 | 6 | `source/Game/Events.cpp` |
| `[ ]` | `CEventVehicleDamage` | `CEventEditableResponse` | `0xD718E4` | 22 | 9 | 0 | — |
| `[ ]` | `CEventVehicleDamageWeapon` | `CEventVehicleDamage` | `0xD6A9AC` | 22 | 3 | 0 | — |
| `[~]` | `CEventVehicleOnFire` | `CEventEditableResponse` | `0xD7177C` | 22 | 8 | 7 | `source/Game/Events.cpp` |
| `[~]` | `CEventVehicleToSteal` | `CEvent` | `0xD714F4` | 21 | 6 | 5 | `source/Game/Events.cpp` |
| `[ ]` | `CExpensiveProcess` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CExplosionAttr` | `C2dEffect` | `0xD7CD44` | 30 | 4 | 0 | — |
| `[ ]` | `CExplosionEventBase` | `CNetworkEvent` | `0xE9F954` | 24 | 3 | 0 | — |
| `[ ]` | `CFireEventBase` | `CNetworkEvent` | `0xEA030C` | 25 | 5 | 0 | — |
| `[ ]` | `CFontStringProcess` | `—` | `0xD598C0` | 3 | 2 | 0 | — |
| `[ ]` | `CGameClockAndWeatherEvent` | `CNetworkEvent` | `0xEA0034` | 24 | 7 | 0 | — |
| `[ ]` | `CGiveControlEvent` | `CNetworkEvent` | `0xE9FE94` | 24 | 11 | 0 | — |
| `[ ]` | `CGiveWeaponEvent` | `CNetworkEvent` | `0xEA016C` | 24 | 5 | 0 | — |
| `[ ]` | `CGrcResetToDefault` | `CBaseDC` | `0xDB91B4` | 6 | 4 | 0 | — |
| `[ ]` | `CGrcState_SetCullMode` | `CBaseDC` | `0xD557A0` | 6 | 4 | 0 | — |
| `[ ]` | `CGrcState_SetDepthBias` | `CBaseDC` | `0xD557F4` | 6 | 4 | 0 | — |
| `[ ]` | `CGrcState_SetDepthWrite` | `CBaseDC` | `0xD557BC` | 6 | 4 | 0 | — |
| `[ ]` | `CGrcState_SetLightingMode` | `CBaseDC` | `0xD557D8` | 6 | 4 | 0 | — |
| `[~]` | `CHeli` | `CAutomobile` | `0xD6B1CC` | 117 | 21 | 52 | `source/Game/Heli.cpp` |
| `[ ]` | `CHostVariablesVerifyEvent` | `CNetworkEvent` | `0xEA0854` | 24 | 7 | 0 | — |
| `[ ]` | `CHtmlDataNode` | `CHtmlNode` | `0xE9EC88` | 1 | 1 | 0 | — |
| `[ ]` | `CHtmlElementNode` | `CHtmlNode` | `0xE9EC80` | 1 | 1 | 0 | — |
| `[ ]` | `CHtmlNode` | `—` | `0xE9EC78` | 1 | 1 | 0 | — |
| `[ ]` | `CHtmlParser` | `rage::parStreamInXml` | `0xE9ECA0` | 10 | 1 | 0 | — |
| `[ ]` | `CHtmlScriptObjectMgr` | `—` | `0xE9F26C` | 1 | 1 | 0 | — |
| `[ ]` | `CHtmlTableElementNode` | `CHtmlElementNode` | `0xE9EC98` | 1 | 0 | 0 | — |
| `[ ]` | `CHtmlTableNode` | `CHtmlElementNode` | `0xE9EC90` | 1 | 1 | 0 | — |
| `[ ]` | `CHtmlTextFormat` | `CFontStringProcess` | `0xE9ECCC` | 3 | 2 | 0 | — |
| `[ ]` | `CHud_RenderBarDC` | `CBaseDC` | `0xD559A0` | 6 | 4 | 0 | — |
| `[ ]` | `CHud_RenderSpriteDC` | `CBaseDC` | `0xD559BC` | 6 | 4 | 0 | — |
| `[ ]` | `CHud_RenderWindowDC` | `CBaseDC` | `0xD559D8` | 6 | 4 | 0 | — |
| `[~]` | `CIkManager` | `CSimpleIkManager` | `0xD79228` | 3 | 3 | 29 | `source/Game/IkManager.cpp` |
| `[ ]` | `CInformFriendsEvent` | `—` | `0xD70E74` | 1 | 1 | 0 | — |
| `[ ]` | `CInformGroupEvent` | `—` | `0xD70E7C` | 1 | 1 | 0 | — |
| `[ ]` | `CInsertEndFenceDC` | `CBaseDC` | `0xD55810` | 6 | 4 | 0 | — |
| `[ ]` | `CInstanceModelInfo` | `CBaseModelInfo` | `0xD7D3C4` | 15 | 2 | 0 | — |
| `[~]` | `CInteriorInst` | `CBuilding` | `0xD88DB4` | 51 | 9 | 10 | `source/Game/InteriorPortal.cpp` |
| `[ ]` | `CIntermezzoEvent` | `—` | `0xDB2D10` | 12 | 5 | 0 | — |
| `[ ]` | `CIntermezzoEventFalling` | `CIntermezzoEvent` | `0xDB2F54` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventFallingThruAir` | `CIntermezzoEvent` | `0xDB2D44` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventGarage` | `CIntermezzoEvent` | `0xDB2ED8` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventIntro` | `CIntermezzoEvent` | `0xDB2F14` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventPlaceBomb` | `CIntermezzoEvent` | `0xDB2E58` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventPlayerJackedVehicle` | `CIntermezzoEvent` | `0xDB2E10` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventPlayerJackVehicle` | `CIntermezzoEvent` | `0xDB2D88` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventStuntJump` | `CIntermezzoEvent` | `0xDB2DD0` | 12 | 8 | 0 | — |
| `[ ]` | `CIntermezzoEventVaultWall` | `CIntermezzoEvent` | `0xDB2E98` | 12 | 8 | 0 | — |
| `[ ]` | `CInterpolator` | `—` | `0xD5297C` | 1 | 1 | 0 | — |
| `[ ]` | `CJackTaskInfo` | `CTaskInfo` | `0xD7F414` | 17 | 8 | 0 | — |
| `[ ]` | `CLadderInfo` | `C2dEffect` | `0xD7CEC4` | 30 | 4 | 0 | — |
| `[~]` | `CLightAttr` | `C2dEffect` | `0xDAECA4` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[~]` | `CLightShaftAttr` | `C2dEffect` | `0xD7CFC4` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[ ]` | `CLoader` | `—` | `0xD68944` | 16 | 2 | 0 | — |
| `[ ]` | `CLoaderDirect` | `CLoader` | `0xD68A14` | 16 | 15 | 0 | — |
| `[ ]` | `CLockRenderTargetDC` | `CBaseDC` | `0xD556C0` | 6 | 4 | 0 | — |
| `[ ]` | `CMarkAsNoLongerNeededEvent` | `CNetworkEvent` | `0xEA071C` | 24 | 5 | 0 | — |
| `[ ]` | `CMediaStreamReaderCallback` | `IWMReaderCallback` | `0xDA8D3C` | 5 | 5 | 0 | — |
| `[ ]` | `CMedicTaskInfo` | `CTargetTaskInfo` | `0xD7F33C` | 17 | 8 | 0 | — |
| `[ ]` | `CMeleeTaskInfo` | `CTargetTaskInfo` | `0xD7F384` | 17 | 8 | 0 | — |
| `[ ]` | `CMessageBuffer` | `rage::datBitBuffer` | `0xE9F8D4` | 3 | 3 | 0 | — |
| `[~]` | `CMissionCleanup` | `—` | `0xD735D8` | 2 | 2 | 2 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CMissionCleanupNY` | `CMissionCleanup` | `0xE9ED10` | 2 | 1 | 2 | `source/Game/FactoriesMisc.cpp` |
| `[ ]` | `CMloModelInfo` | `CBaseModelInfo` | `0xD7D404` | 15 | 4 | 0 | — |
| `[ ]` | `CMovementEventHandler` | `—` | `0xD928F4` | 4 | 4 | 0 | — |
| `[ ]` | `CMsgCloneSync::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6820` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgDenyJoin::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xE9FBC0` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgGetReadyToStartPlaying::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6734` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgHostData::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB672C` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgInformObjectIDs::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6744` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgJoinRequest::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6724` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgPackedCloneSyncAcks::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6828` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgPackedEventReliablesMsgs::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6798` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgPackedEvents::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6790` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgPackedReliables::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6830` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgPeerData::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB671C` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgReassignConfirm::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6840` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgReassignNegotiate::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6838` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgReassignResponse::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6848` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgStartedLocalPlayerPlaying::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB673C` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgTextStatus::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB6754` | 1 | 1 | 0 | — |
| `[ ]` | `CMsgVoiceStatus::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEB674C` | 1 | 1 | 0 | — |
| `[ ]` | `CNetBlenderBoat` | `CNetBlenderPhysical` | `0xEB6B34` | 16 | 2 | 0 | — |
| `[ ]` | `CNetBlenderDummyPed` | `CNetBlenderLinInterp` | `0xEB6AEC` | 16 | 10 | 0 | — |
| `[ ]` | `CNetBlenderHeli` | `CNetBlenderPhysical` | `0xEB6AA4` | 16 | 1 | 0 | — |
| `[ ]` | `CNetBlenderLinInterp` | `CNetworkBlender` | `0xEA0D8C` | 16 | 5 | 0 | — |
| `[ ]` | `CNetBlenderPed` | `CNetBlenderLinInterp` | `0xEB6A5C` | 16 | 10 | 0 | — |
| `[ ]` | `CNetBlenderPhysical` | `CNetBlenderLinInterp` | `0xEB6A14` | 16 | 10 | 0 | — |
| `[ ]` | `CNetCloneTask` | `—` | `0xEB4FB0` | 11 | 9 | 0 | — |
| `[ ]` | `CNetCloneTaskBeHit` | `CNetCloneTask` | `0xEB598C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexClimbLadder` | `CNetCloneTask` | `0xEB5C2C` | 11 | 6 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexCombatRetreat` | `CNetCloneTask` | `0xEB5E0C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexFallAndGetUp` | `CNetCloneTask` | `0xEB5BCC` | 11 | 4 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexGangDriveby` | `CNetCloneTask` | `0xEB59BC` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexGun` | `CNetCloneTask` | `0xEB5D4C` | 11 | 4 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexInAirAndLand` | `CNetCloneTask` | `0xEB5B9C` | 11 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexJump` | `CNetCloneTask` | `0xEB5B6C` | 11 | 4 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexNewExitVehicle` | `CNetCloneTaskVehicleBase` | `0xEB5D1C` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexNewGetInVehicle` | `CNetCloneTaskVehicleBase` | `0xEB5CEC` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexNewUseCover` | `CNetCloneTask` | `0xEB5E3C` | 11 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexOnFire` | `CNetCloneTask` | `0xEB5DDC` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskComplexSlideIntoCover` | `CNetCloneTask` | `0xEB5E6C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskDead` | `CNetCloneTask` | `0xEB5ADC` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskDie` | `CNetCloneTask` | `0xEB5AAC` | 11 | 7 | 0 | — |
| `[ ]` | `CNetCloneTaskPickUpAndCarryObject` | `CNetCloneTask` | `0xEB5D7C` | 11 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskPlayAnim` | `CNetCloneTask` | `0xEB5A4C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskPlayRandomAmbients` | `CNetCloneTask` | `0xEB5DAC` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskPlayScriptAnim` | `CNetCloneTask` | `0xEB5A7C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleCarDrive` | `CNetCloneTask` | `0xEB5CBC` | 11 | 6 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleClimb` | `CNetCloneTask` | `0xEB5BFC` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleMeleeActionResult` | `CNetCloneTask` | `0xEB4FE0` | 11 | 5 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNM` | `CNetCloneTask` | `0xEB5874` | 13 | 6 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMBalance` | `CNetCloneTaskSimpleNM` | `0xD7BEF8` | 13 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMBrace` | `CNetCloneTaskSimpleNM` | `0xEB58AC` | 13 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMExplosion` | `CNetCloneTaskSimpleNM` | `0xEB591C` | 13 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMFlinch` | `CNetCloneTaskSimpleNM` | `0xEB5954` | 13 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMHighFall` | `CNetCloneTaskSimpleNM` | `0xD7F1B8` | 13 | 4 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMJumpRoll` | `CNetCloneTaskSimpleNM` | `0xD7F228` | 13 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMOnFire` | `CNetCloneTaskSimpleNM` | `0xD7BEC0` | 13 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMRelax` | `CNetCloneTaskSimpleNM` | `0xD7F1F0` | 13 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleNMShot` | `CNetCloneTaskSimpleNM` | `0xEB58E4` | 13 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskSimplePlayerAimProjectile` | `CNetCloneTask` | `0xEB59EC` | 11 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleSidewaysDive` | `CNetCloneTask` | `0xEB5C5C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetCloneTaskSimpleThrowProjectile` | `CNetCloneTask` | `0xEB5A1C` | 11 | 4 | 0 | — |
| `[ ]` | `CNetCloneTaskSitDownIdleThenStand` | `CNetCloneTask` | `0xEB5B0C` | 11 | 6 | 0 | — |
| `[ ]` | `CNetCloneTaskStandOnObject` | `CNetCloneTask` | `0xEB5B3C` | 11 | 3 | 0 | — |
| `[ ]` | `CNetCloneTaskVehicleBase` | `CNetCloneTask` | `0xEB5C8C` | 11 | 2 | 0 | — |
| `[ ]` | `CNetObjAutomobile` | `CNetObjVehicle` | `0xEB62B4` | 80 | 16 | 0 | — |
| `[ ]` | `CNetObjBike` | `CNetObjVehicle` | `0xEB63FC` | 79 | 3 | 0 | — |
| `[ ]` | `CNetObjBoat` | `CNetObjVehicle` | `0xEB653C` | 79 | 7 | 0 | — |
| `[ ]` | `CNetObjDummyPed` | `CNetObjDynamicEntity` | `0xEB615C` | 74 | 74 | 0 | — |
| `[ ]` | `CNetObjDummyPed::CNetObjDummyPedSyncData` | `CNetworkObject::CNetObjSyncData` | `0xEB6288` | 10 | 10 | 0 | — |
| `[ ]` | `CNetObjDynamicEntity` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CNetObjEntity` | `CNetworkObject` | `0xEA0A0C` | 74 | 32 | 0 | — |
| `[ ]` | `CNetObjHeli` | `CNetObjAutomobile` | `0xEB5154` | 80 | 10 | 0 | — |
| `[ ]` | `CNetObjObject` | `CNetObjPhysical` | `0xEB529C` | 78 | 22 | 0 | — |
| `[ ]` | `CNetObjObject::CNetObjObjectSyncData` | `CNetworkObject::CNetObjSyncData` | `0xEB53D8` | 10 | 9 | 0 | — |
| `[ ]` | `CNetObjPed` | `CNetObjPhysical` | `0xEA0B74` | 79 | 46 | 0 | — |
| `[ ]` | `CNetObjPed::CNetObjPedSyncData` | `CNetworkObject::CNetObjSyncData` | `0xEA0CB4` | 10 | 10 | 0 | — |
| `[ ]` | `CNetObjPhysical` | `CNetObjDynamicEntity` | `0xEB5014` | 78 | 73 | 0 | — |
| `[ ]` | `CNetObjPlane` | `CNetObjAutomobile` | `0xEB600C` | 80 | 1 | 0 | — |
| `[ ]` | `CNetObjPlayer` | `CNetObjPed` | `0xEB5E9C` | 79 | 28 | 0 | — |
| `[ ]` | `CNetObjPlayer::CNetObjPlayerSyncData` | `CNetworkObject::CNetObjSyncData` | `0xEB5FDC` | 10 | 9 | 0 | — |
| `[ ]` | `CNetObjTrain` | `CNetObjVehicle` | `0xEB5734` | 79 | 2 | 0 | — |
| `[ ]` | `CNetObjVehicle` | `CNetObjPhysical` | `0xEB4E44` | 79 | 39 | 0 | — |
| `[ ]` | `CNetObjVehicle::CNetObjVehicleSyncData` | `CNetworkObject::CNetObjSyncData` | `0xEB4F84` | 10 | 10 | 0 | — |
| `[ ]` | `CNetworkArrayHandler` | `—` | `0xEA0CE4` | 28 | 21 | 0 | — |
| `[ ]` | `CNetworkArrayMgr` | `—` | `0xEA08E4` | 3 | 3 | 0 | — |
| `[ ]` | `CNetworkArrayMgr::CMsgArrayElements::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEA08F4` | 1 | 1 | 0 | — |
| `[ ]` | `CNetworkArrayMgr::CMsgArrayElementsAck::AutoIdDesc__` | `rage::AutoIdDescriptor_T<rage::netMessage>` | `0xEA08FC` | 1 | 1 | 0 | — |
| `[ ]` | `CNetworkArrayMgrNY` | `CNetworkArrayMgr` | `0xE9ED6C` | 3 | 3 | 0 | — |
| `[ ]` | `CNetworkBlender` | `—` | `0xEA0D58` | 11 | 5 | 0 | — |
| `[ ]` | `CNetworkEvent` | `—` | `0xE9F8E4` | 24 | 20 | 0 | — |
| `[ ]` | `CNetworkEventMgr::CAtdNodeNetworkEvent` | `rage::atDNode<CNetworkEvent *,rage::datBase>` | `0xE9F948` | 1 | 1 | 0 | — |
| `[ ]` | `CNetworkObject` | `—` | `0xEA090C` | 63 | 53 | 0 | — |
| `[ ]` | `CNetworkObject::CNetObjSyncData` | `—` | `0xEA0B48` | 10 | 2 | 0 | — |
| `[ ]` | `CNetworkObjectMgr::CAtdNodeNetworkObject` | `rage::atDNode<CNetworkObject *,rage::datBase>` | `0xE9FA88` | 1 | 1 | 0 | — |
| `[ ]` | `CNetworkObjectMgr::CAtdNodeSyncMessageInfo` | `rage::atDNode<CNetworkObjectMgr::SyncMessageObjectInfo,rage::datBase>` | `0xE9FA90` | 1 | 1 | 0 | — |
| `[ ]` | `CNetworkObjectReassignMgr::CAtdNodeReassignInfo` | `rage::atDNode<CNetworkObjectReassignMgr::CReassignObjectInfo *,rage::datBase>` | `0xEB6150` | 1 | 1 | 0 | — |
| `[ ]` | `CNewDrawListDC` | `CBaseDC` | `0xD55618` | 6 | 4 | 0 | — |
| `[~]` | `CObject` | `CPhysical` | `0xD6D47C` | 72 | 21 | 55 | `source/Game/Object.cpp` |
| `[ ]` | `CObjectIdFreedEvent` | `CNetworkEvent` | `0xE9FEFC` | 24 | 4 | 0 | — |
| `[ ]` | `CObjectScanner` | `CEntityScanner` | `0xD81CD8` | 2 | 1 | 0 | — |
| `[ ]` | `CObjInterp` | `CInterpolator` | `0xD52994` | 1 | 1 | 0 | — |
| `[ ]` | `CollisionShape` | `—` | `0xEBB998` | 12 | 5 | 0 | — |
| `[ ]` | `ContinuousConvexCollision` | `ConvexCast` | `0xEBCF74` | 1 | 0 | 0 | — |
| `[ ]` | `ConvexCast` | `—` | `0xEBCF6C` | 1 | 1 | 0 | — |
| `[ ]` | `ConvexCast::CastResult` | `—` | `0xEBCFA0` | 3 | 3 | 0 | — |
| `[ ]` | `ConvexPenetrationDepthSolver` | `—` | `0xEBCF88` | 2 | 1 | 0 | — |
| `[ ]` | `CParseAutomobile` | `CParseVehicle` | `0xEB691C` | 12 | 4 | 0 | — |
| `[ ]` | `CParseBike` | `CParseVehicle` | `0xEB69B4` | 11 | 1 | 0 | — |
| `[ ]` | `CParseBoat` | `CParseVehicle` | `0xEB6950` | 11 | 1 | 0 | — |
| `[ ]` | `CParseDummyPed` | `CParseDynamicEntity` | `0xEB6898` | 7 | 7 | 0 | — |
| `[ ]` | `CParseDynamicEntity` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CParseEntity` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CParseHeli` | `CParseAutomobile` | `0xEB6980` | 12 | 4 | 0 | — |
| `[ ]` | `CParseNetworkObject` | `—` | `0xEB6850` | 4 | 3 | 0 | — |
| `[ ]` | `CParseObject` | `CParsePhysical` | `0xEB69E4` | 10 | 10 | 0 | — |
| `[ ]` | `CParsePed` | `CParsePhysical` | `0xEB6864` | 12 | 12 | 0 | — |
| `[ ]` | `CParsePhysical` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[ ]` | `CParsePlayer` | `CParsePed` | `0xEB68B8` | 12 | 6 | 0 | — |
| `[ ]` | `CParseVehicle` | `CParsePhysical` | `0xEB68EC` | 11 | 11 | 0 | — |
| `[~]` | `CParticleAttr` | `C2dEffect` | `0xD74634` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[~]` | `CPed` | `CPhysical` | `0xD69844` | 81 | 48 | 159 | `source/Game/Ped.cpp` |
| `[~]` | `CPedAtmAttractor` | `CPedAttractor` | `0xDCCBB8` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedAttractor` | `—` | `0xDCCB80` | 6 | 5 | 10 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedDamageResponse` | `—` | `0xD92E88` | 1 | 1 | 1 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CPedData` | `—` | `0xE9EC30` | 7 | 7 | 26 | `source/Game/PedData.cpp` |
| `[ ]` | `CPedDataCop` | `CPedDataNY` | `0xE9F0AC` | 7 | 3 | 0 | — |
| `[ ]` | `CPedDataNY` | `CPedData` | `0xE9EC50` | 7 | 2 | 0 | — |
| `[~]` | `CPedFactory` | `—` | `0xD7A3B4` | 10 | 5 | 6 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CPedFactoryNY` | `CPedFactory` | `0xE9EC04` | 10 | 7 | 6 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CPedFormation` | `—` | `0xDCDC04` | 3 | 2 | 3 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_Arrowhead` | `CPedFormation` | `0xDCDC54` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_FollowInLine` | `CPedFormation` | `0xDCDC74` | 3 | 1 | 2 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_LineAbreast` | `CPedFormation` | `0xDCDC44` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_Loose` | `CPedFormation` | `0xDCDC14` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_SurroundFacingAhead` | `CPedFormation` | `0xDCDC34` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_SurroundFacingInwards` | `CPedFormation` | `0xDCDC24` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[~]` | `CPedFormation_V` | `CPedFormation` | `0xDCDC64` | 3 | 1 | 1 | `source/Game/PedFormation.cpp` |
| `[ ]` | `CPedGroupsArrayHandler` | `CNetworkArrayHandler` | `0xEB56BC` | 29 | 20 | 0 | — |
| `[~]` | `CPedIntelligence` | `—` | `0xD81CE8` | 9 | 5 | 70 | `source/Game/PedIntelligence.cpp` |
| `[~]` | `CPedIntelligenceFactory` | `—` | `0xD72834` | 2 | 1 | 3 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CPedIntelligenceFactoryNY` | `CPedIntelligenceFactory` | `0xE9ED1C` | 2 | 2 | 3 | `source/Game/FactoriesMisc.cpp` |
| `[ ]` | `CPedIntelligenceNY` | `CPedIntelligence` | `0xE9F3DC` | 9 | 9 | 0 | — |
| `[ ]` | `CPedInterp` | `CInterpolator` | `0xD5298C` | 1 | 1 | 0 | — |
| `[~]` | `CPedLookAtAttractor` | `CPedAttractor` | `0xDCCC48` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[ ]` | `CPedModelInfo` | `CBaseModelInfo` | `0xD7D344` | 15 | 12 | 0 | — |
| `[ ]` | `CPedMoveBlendBase` | `—` | `0xD88654` | 26 | 16 | 0 | — |
| `[ ]` | `CPedMoveBlendOnFoot` | `CPedMoveBlendBase` | `0xD886C4` | 26 | 17 | 0 | — |
| `[~]` | `CPedParkAttractor` | `CPedAttractor` | `0xDCCC64` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedPizzaAttractor` | `CPedAttractor` | `0xDCCC0C` | 7 | 2 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedScanner` | `CEntityScanner` | `0xD8B7AC` | 2 | 1 | 2 | `source/Game/Scanners.cpp` |
| `[~]` | `CPedSeatAttractor` | `CPedAttractor` | `0xDCCBD4` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedShelterAttractor` | `CPedAttractor` | `0xDCCC2C` | 6 | 5 | 4 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedStepAttractor` | `CPedAttractor` | `0xDCCC80` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedStopAttractor` | `CPedAttractor` | `0xDCCBF0` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPedTargetting` | `CTargetting` | `0xDC5820` | 14 | 14 | 16 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CPedTriggerScriptAttractor` | `CPedAttractor` | `0xDCCB9C` | 6 | 1 | 1 | `source/Game/PedAttractor.cpp` |
| `[~]` | `CPhysical` | `CDynamicEntity` | `0xD89F2C` | 72 | 26 | 62 | `source/Game/Physical.cpp` |
| `[~]` | `CPlane` | `CAutomobile` | `0xD86104` | 117 | 13 | 17 | `source/Game/Plane.cpp` |
| `[ ]` | `CPlayerInfoArrayHandler` | `CNetworkArrayHandler` | `0xEB5464` | 28 | 11 | 0 | — |
| `[~]` | `CPlayerPed` | `CPed` | `0xD819C4` | 82 | 18 | 15 | `source/Game/PlayerDummyPed.cpp` |
| `[ ]` | `CPlayerTauntEvent` | `CNetworkEvent` | `0xEA0784` | 24 | 6 | 0 | — |
| `[ ]` | `CPlayRandomAmbientsInfo` | `CTaskInfoWithCloneTask` | `0xD7FBB4` | 17 | 9 | 0 | — |
| `[ ]` | `CPlayStatBase` | `—` | `0xDB071C` | 5 | 5 | 0 | — |
| `[ ]` | `CPlayStatFloat` | `CPlayStatBase` | `0xD5B21C` | 5 | 3 | 0 | — |
| `[ ]` | `CPlayStatInt` | `CPlayStatBase` | `0xD5B204` | 5 | 3 | 0 | — |
| `[ ]` | `CPlayStatIntFloat` | `CPlayStatInt` | `0xD5B24C` | 5 | 3 | 0 | — |
| `[ ]` | `CPlayStatIntInt` | `CPlayStatInt` | `0xD5B234` | 5 | 3 | 0 | — |
| `[ ]` | `CPlayStatIntStr` | `CPlayStatInt` | `0xD5B264` | 5 | 3 | 0 | — |
| `[ ]` | `CPlayStatSessionInfo` | `CPlayStatBase` | `0xD5B27C` | 5 | 3 | 0 | — |
| `[~]` | `CPortalInst` | `CBuilding` | `0xDAADDC` | 51 | 11 | 10 | `source/Game/InteriorPortal.cpp` |
| `[~]` | `CPortalTracker` | `—` | `0xDA602C` | 5 | 5 | 25 | `source/Game/PortalTracker.cpp` |
| `[~]` | `CPortalVisTracker` | `CPortalTracker` | `0xDA6044` | 5 | 5 | 5 | `source/Game/PortalTracker.cpp` |
| `[ ]` | `CProcObjAttr` | `C2dEffect` | `0xD7CE44` | 30 | 4 | 0 | — |
| `[ ]` | `CPrtSysEntity` | `CEntity` | `0xDA992C` | 51 | 3 | 0 | — |
| `[ ]` | `CRagdollRequestEvent` | `CNetworkEvent` | `0xEA06B4` | 24 | 6 | 0 | — |
| `[ ]` | `CRAGE_SetRenderStateDC` | `CBaseDC` | `0xD55784` | 6 | 4 | 0 | — |
| `[ ]` | `CRemoveAllWeaponsEvent` | `CNetworkEvent` | `0xEA023C` | 24 | 5 | 0 | — |
| `[ ]` | `CRemoveWeaponEvent` | `CNetworkEvent` | `0xEA01D4` | 24 | 5 | 0 | — |
| `[ ]` | `CRenderFontBufferDC` | `CBaseDC` | `0xD55984` | 6 | 4 | 0 | — |
| `[ ]` | `CRenderPhase` | `—` | `0xD7223C` | 15 | 14 | 0 | — |
| `[ ]` | `CRenderPhaseBlit` | `CRenderPhase` | `0xD7DCE4` | 15 | 1 | 0 | — |
| `[ ]` | `CRenderPhaseCascadeShadows` | `CRenderPhase` | `0xD5BEAC` | 16 | 7 | 0 | — |
| `[ ]` | `CRenderPhaseCloudGeneration` | `CRenderPhase` | `0xDAA344` | 16 | 3 | 0 | — |
| `[ ]` | `CRenderPhaseDeferredLighting_LightsToScreen` | `CRenderPhase` | `0xDB9214` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhaseDeferredLighting_SceneToGBuffer` | `CRenderPhase` | `0xDB91D4` | 15 | 10 | 0 | — |
| `[ ]` | `CRenderPhaseDrawScene` | `CRenderPhase` | `0xD7DE24` | 15 | 9 | 0 | — |
| `[ ]` | `CRenderPhaseFrontEnd` | `CRenderPhase` | `0xE9F18C` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhaseHeight` | `CRenderPhase` | `0xDB944C` | 16 | 7 | 0 | — |
| `[ ]` | `CRenderPhaseHtml` | `CRenderPhase` | `0xE9F764` | 17 | 6 | 0 | — |
| `[ ]` | `CRenderPhaseInteriorReflection` | `CRenderPhase` | `0xDAA5B4` | 16 | 8 | 0 | — |
| `[ ]` | `CRenderPhaseMirrorReflection` | `CRenderPhase` | `0xDAA2B4` | 16 | 8 | 0 | — |
| `[ ]` | `CRenderPhasePhoneModel` | `CRenderPhase` | `0xE9F1CC` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhasePlayerSettings` | `CRenderPhase` | `0xE9F22C` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhasePostRenderViewport` | `CRenderPhase` | `0xD7DDA4` | 15 | 3 | 0 | — |
| `[ ]` | `CRenderPhasePreRenderViewport` | `CRenderPhase` | `0xD7DD64` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhaseRadar` | `CRenderPhase` | `0xD88A64` | 15 | 3 | 0 | — |
| `[ ]` | `CRenderPhaseRainUpdate` | `CRenderPhase` | `0xDAA38C` | 16 | 3 | 0 | — |
| `[ ]` | `CRenderPhaseReflection` | `CRenderPhase` | `0xDAA56C` | 16 | 7 | 0 | — |
| `[ ]` | `CRenderPhaseScript2d` | `CRenderPhase` | `0xD7DDE4` | 15 | 5 | 0 | — |
| `[ ]` | `CRenderPhaseSetDefaultRenderState` | `CRenderPhase` | `0xD7DD24` | 15 | 4 | 0 | — |
| `[ ]` | `CRenderPhaseTreeImposters` | `CRenderPhase` | `0xDB95F4` | 15 | 3 | 0 | — |
| `[ ]` | `CRenderPhaseWarpShadow` | `CRenderPhase` | `0xDAB00C` | 16 | 8 | 0 | — |
| `[ ]` | `CRenderPhaseWaterReflection` | `CRenderPhase` | `0xDAA26C` | 16 | 5 | 0 | — |
| `[ ]` | `CRenderPhaseWaterSurface` | `CRenderPhase` | `0xDAA2FC` | 16 | 3 | 0 | — |
| `[ ]` | `CReplayButton` | `CReplayWidget` | `0xDBBDEC` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayButtonBar` | `CReplayWidget` | `0xDBBDFC` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayControllerDC` | `CBaseDC` | `0xD558F0` | 6 | 4 | 0 | — |
| `[ ]` | `CReplayOverlay` | `CReplayWidget` | `0xDBAE1C` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayProgressBar` | `CReplayWidget` | `0xDBB984` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayRolloverMessage` | `CReplayWidget` | `0xDBB1EC` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayToolOverlay` | `CReplayOverlay` | `0xDBB718` | 3 | 3 | 0 | — |
| `[ ]` | `CReplayWidget` | `—` | `0xDBAE0C` | 3 | 1 | 0 | — |
| `[ ]` | `CRequestControlEvent` | `CNetworkEvent` | `0xE9FE2C` | 24 | 11 | 0 | — |
| `[ ]` | `CRequestExplosionEvent` | `CExplosionEventBase` | `0xEA0444` | 24 | 4 | 0 | — |
| `[ ]` | `CRequestFireEvent` | `CFireEventBase` | `0xEA0374` | 25 | 5 | 0 | — |
| `[ ]` | `CRequestPickupEvent` | `CNetworkEvent` | `0xE9FFCC` | 24 | 9 | 0 | — |
| `[ ]` | `CResurrectedLocalPlayerEvent` | `CNetworkEvent` | `0xEA0104` | 24 | 5 | 0 | — |
| `[ ]` | `CResurrectPlayerEvent` | `CNetworkEvent` | `0xEA009C` | 24 | 5 | 0 | — |
| `[ ]` | `CScenarioTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FC8C` | 17 | 9 | 0 | — |
| `[ ]` | `CScriptAnimTaskInfo` | `CAnimTaskInfoBase` | `0xD7F4A4` | 17 | 17 | 0 | — |
| `[ ]` | `CScriptClientVariablesArrayHandler` | `CDataBlockArrayHandler` | `0xEB5644` | 28 | 28 | 0 | — |
| `[~]` | `CScriptCommands` | `—` | `0xE9ED38` | 2 | 1 | 1 | `source/Game/AnimScriptMisc.cpp` |
| `[~]` | `CScriptCommandsNY` | `CScriptCommands` | `0xE9ED44` | 2 | 1 | 1 | `source/Game/AnimScriptMisc.cpp` |
| `[ ]` | `CScriptHostVariablesArrayHandler` | `CDataBlockArrayHandler` | `0xEB55CC` | 28 | 28 | 0 | — |
| `[ ]` | `CScrollBar` | `C2dEffect` | `0xD7D044` | 30 | 4 | 0 | — |
| `[ ]` | `CSequenceTaskInfo` | `CTaskInfo` | `0xD7F3CC` | 17 | 9 | 0 | — |
| `[ ]` | `CSessionSettingsChangedEvent` | `CNetworkEvent` | `0xE9FA24` | 24 | 5 | 0 | — |
| `[ ]` | `CSetClipPlaneDC` | `CBaseDC` | `0xD55714` | 6 | 4 | 0 | — |
| `[ ]` | `CSetClipPlaneEnableDC` | `CBaseDC` | `0xD55730` | 6 | 4 | 0 | — |
| `[ ]` | `CSetColorWrite` | `CBaseDC` | `0xD55768` | 6 | 4 | 0 | — |
| `[ ]` | `CSetCurrentViewportDC` | `CBaseDC` | `0xD556F8` | 6 | 4 | 0 | — |
| `[ ]` | `CSetCurrentViewportToNULL` | `CBaseDC` | `0xD5BE8C` | 6 | 4 | 0 | — |
| `[ ]` | `CSetGeometryVertexOffsets` | `CBaseDC` | `0xD558B8` | 6 | 4 | 0 | — |
| `[ ]` | `CSetLightingConstants` | `rage::ptxRenderSetup` | `0xD57278` | 5 | 5 | 0 | — |
| `[ ]` | `CSetLightingConstantsRain` | `rage::ptxRenderSetup` | `0xDBE3DC` | 6 | 6 | 0 | — |
| `[ ]` | `CSetReflctOccParamsDC` | `CBaseDC` | `0xD6B7A8` | 6 | 4 | 0 | — |
| `[ ]` | `CSetRenderLightsDC` | `CBaseDC` | `0xD6B770` | 6 | 4 | 0 | — |
| `[ ]` | `CSetShaderGPRAlloc` | `CBaseDC` | `0xD5574C` | 6 | 4 | 0 | — |
| `[ ]` | `CSetupDefLight` | `CBaseDC` | `0xD5594C` | 6 | 4 | 0 | — |
| `[ ]` | `CShaderFx_PopForcedTechnique` | `CBaseDC` | `0xD5813C` | 6 | 4 | 0 | — |
| `[ ]` | `CShaderFx_PushForcedTechnique` | `CBaseDC` | `0xD55880` | 6 | 4 | 0 | — |
| `[ ]` | `CSimpleAimPlayerProjectileInfo` | `CTaskInfoWithCloneTask` | `0xD7FE8C` | 17 | 10 | 0 | — |
| `[ ]` | `CSimpleCarDriveTaskInfo` | `CStatusTaskInfo` | `0xD7F90C` | 20 | 12 | 0 | — |
| `[ ]` | `CSimpleClimbTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FB24` | 17 | 9 | 0 | — |
| `[~]` | `CSimpleIkManager` | `—` | `0xD79218` | 3 | 3 | 7 | `source/Game/IkManager.cpp` |
| `[ ]` | `CSimpleMeleeActionResultTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F834` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMBalanceTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F60C` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMBraceTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FF1C` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMExplosionTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FFAC` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMFlinchTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FFF4` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMHighFallTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F534` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleNMJumpRollTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F654` | 17 | 3 | 0 | — |
| `[ ]` | `CSimpleNMOnFireTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F57C` | 17 | 3 | 0 | — |
| `[ ]` | `CSimpleNMRelaxTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F5C4` | 17 | 3 | 0 | — |
| `[ ]` | `CSimpleNMShotTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FF64` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleSidewaysDiveTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F69C` | 17 | 9 | 0 | — |
| `[ ]` | `CSimpleThrowProjectileInfo` | `CTaskInfoWithCloneTask` | `0xD7FED4` | 17 | 10 | 0 | — |
| `[ ]` | `CSitDownIdleThenStandTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FCD4` | 17 | 10 | 0 | — |
| `[ ]` | `CSitIdleTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FD1C` | 17 | 8 | 0 | — |
| `[ ]` | `CSmashMan_ResetDrawBuckets` | `CBaseDC` | `0xD6D45C` | 6 | 4 | 0 | — |
| `[ ]` | `CSmashMan_SetDrawBuckets` | `CBaseDC` | `0xD6D440` | 6 | 4 | 0 | — |
| `[~]` | `CSpawnPoint` | `C2dEffect` | `0xD7CF44` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |
| `[ ]` | `CStandUpTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7FD64` | 17 | 8 | 0 | — |
| `[ ]` | `CStartExplosionEvent` | `CExplosionEventBase` | `0xEA04AC` | 24 | 4 | 0 | — |
| `[ ]` | `CStartFireEvent` | `CFireEventBase` | `0xEA03DC` | 25 | 5 | 0 | — |
| `[ ]` | `CStartProjectileEvent` | `CNetworkEvent` | `0xE9F9BC` | 24 | 5 | 0 | — |
| `[ ]` | `CStaticPickupsArrayHandler` | `CNetworkArrayHandler` | `0xEB54DC` | 28 | 10 | 0 | — |
| `[ ]` | `CStatusAndTargetTaskInfo` | `CStatusTaskInfo` | `0xD7F784` | 20 | 8 | 0 | — |
| `[ ]` | `CStatusTaskInfo` | `CTaskInfoWithCloneTask` | `0xD7F72C` | 20 | 10 | 0 | — |
| `[ ]` | `CSwayableAttr` | `C2dEffect` | `0xD7D0C4` | 30 | 4 | 0 | — |
| `[ ]` | `CTargetTaskInfo` | `CTaskInfo` | `0xD7F2F4` | 17 | 9 | 0 | — |
| `[~]` | `CTargetting` | `CExpensiveProcess` | `0xDC57E4` | 14 | 9 | 6 | `source/Game/FactoriesMisc.cpp` |
| `[ ]` | `CTimeModelInfo` | `CBaseModelInfo` | `0xD7D444` | 15 | 3 | 0 | — |
| `[~]` | `CTrain` | `CVehicle` | `0xD78D4C` | 111 | 10 | 62 | `source/Game/Train.cpp` |
| `[ ]` | `CUnLockRenderTargetDC` | `CBaseDC` | `0xD556DC` | 6 | 4 | 0 | — |
| `[ ]` | `CUpdateGPSDestinationEvent` | `CNetworkEvent` | `0xEA064C` | 24 | 6 | 0 | — |
| `[ ]` | `CUseLightsInAreaDC` | `CBaseDC` | `0xD6B78C` | 6 | 4 | 0 | — |
| `[~]` | `CVehicle` | `CPhysical` | `0xD82164` | 111 | 51 | 151 | `source/Game/Vehicle.cpp` |
| `[ ]` | `CVehicleComponentControlEvent` | `CNetworkEvent` | `0xEA02A4` | 24 | 9 | 0 | — |
| `[~]` | `CVehicleFactory` | `—` | `0xD7B708` | 6 | 3 | 5 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CVehicleFactoryNY` | `CVehicleFactory` | `0xE9ED50` | 6 | 5 | 11 | `source/Game/FactoriesMisc.cpp` |
| `[~]` | `CVehicleModelInfo` | `CBaseModelInfo` | `0xD7D384` | 15 | 9 | 1 | `source/Game/ModelInfo.cpp` |
| `[~]` | `CVehicleScanner` | `CEntityScanner` | `0xD8B7A0` | 2 | 1 | 2 | `source/Game/Scanners.cpp` |
| `[ ]` | `CVehicleTaskInfo` | `CStatusAndTargetTaskInfo` | `0xD7F7DC` | 21 | 8 | 0 | — |
| `[ ]` | `CVehInterp` | `CInterpolator` | `0xD52984` | 1 | 1 | 0 | — |
| `[ ]` | `CViewport` | `—` | `0xD6232C` | 13 | 13 | 0 | — |
| `[ ]` | `CViewport3DScene` | `CViewport` | `0xD997A0` | 14 | 7 | 0 | — |
| `[ ]` | `CViewport_Callback_DC` | `CBaseDC` | `0xD5582C` | 6 | 4 | 0 | — |
| `[ ]` | `CViewportFrontend3DScene` | `CViewport` | `0xE9E9E4` | 14 | 8 | 0 | — |
| `[ ]` | `CViewportGame` | `CViewport3DScene` | `0xE9E8EC` | 15 | 4 | 0 | — |
| `[ ]` | `CViewportHtml` | `CViewport` | `0xE9F724` | 14 | 3 | 0 | — |
| `[ ]` | `CViewportMobilePhone` | `CViewport` | `0xE9E990` | 14 | 5 | 0 | — |
| `[ ]` | `CViewportPrimaryOrtho` | `CViewport` | `0xE9E92C` | 14 | 7 | 0 | — |
| `[ ]` | `CViewportRadar` | `CViewport` | `0xE9E8AC` | 14 | 6 | 0 | — |
| `[ ]` | `CViewportScripted` | `CViewport3DScene` | `0xD997DC` | 15 | 6 | 0 | — |
| `[ ]` | `CVirtualBase` | `—` | *(yok)* | 0 | 0 | 0 | — |
| `[~]` | `CWalkDontWalkAttr` | `C2dEffect` | `0xD7D2C4` | 30 | 3 | 1 | `source/Game/Effect2d.cpp` |
| `[ ]` | `CWeaponDamageEvent` | `CNetworkEvent` | `0xE9FF64` | 24 | 10 | 0 | — |
| `[~]` | `CWeaponHolsterInfo` | `CTaskInfo` | `0xD7F4EC` | 17 | 3 | 4 | `source/Game/FactoriesMisc.cpp` |
| `[ ]` | `CWeaponModelInfo` | `CBaseModelInfo` | `0xD7D484` | 15 | 6 | 0 | — |
| `[ ]` | `CWeightedTaskSet` | `CTaskSet` | `0xD70E08` | 1 | 0 | 0 | — |
| `[~]` | `CWorldPointAttr` | `C2dEffect` | `0xD7D244` | 30 | 4 | 1 | `source/Game/Effect2d.cpp` |

---

## 4. Game Audio Sınıfları (`aud*` — 27 sınıf)

| Durum | Sınıf | Üst Sınıf | Vtable | Sanal Slot | Sınıfa Özgü Sanal | Hooklanan | Dosya |
| :---: | --- | --- | --- | ---: | ---: | ---: | --- |
| `[ ]` | `audAmbientAudioEntity` | `audGtaAudioEntity` | `0xD948A4` | 7 | 3 | 0 | — |
| `[ ]` | `audBoatAudioEntity` | `audGtaAudioEntity` | `0xDCE8B4` | 7 | 3 | 0 | — |
| `[ ]` | `audCollisionAudioEntity` | `audGtaAudioEntity` | `0xD96BB0` | 7 | 4 | 0 | — |
| `[ ]` | `audCutsceneAudioEntity` | `audGtaAudioEntity` | `0xD9669C` | 7 | 3 | 0 | — |
| `[ ]` | `audDoorAudioEntity` | `audGtaAudioEntity` | `0xDC5CC0` | 7 | 1 | 0 | — |
| `[ ]` | `audEmitterAudioEntity` | `audGtaAudioEntity` | `0xD6ADCC` | 7 | 4 | 0 | — |
| `[ ]` | `audEntityRadioEmitter` | `audRadioEmitter` | `0xD5AD24` | 17 | 12 | 0 | — |
| `[ ]` | `audExplosionAudioEntity` | `audGtaAudioEntity` | `0xD95584` | 7 | 1 | 0 | — |
| `[ ]` | `audFireAudioEntity` | `audGtaAudioEntity` | `0xDCBF88` | 7 | 2 | 0 | — |
| `[ ]` | `audFrontendAudioEntity` | `audGtaAudioEntity` | `0xD54D78` | 7 | 5 | 0 | — |
| `[ ]` | `audGtaAudioEntity` | `rage::audEntity` | `0xD5295C` | 7 | 2 | 0 | — |
| `[ ]` | `audGtaOcclusionGroup` | `rage::audOcclusionGroupInterface` | `0xD9459C` | 4 | 4 | 0 | — |
| `[ ]` | `audGtaOcclusionGroupManager` | `rage::audOcclusionGroupManager` | `0xD50954` | 2 | 1 | 0 | — |
| `[ ]` | `audObjectAudioEntity` | `audGtaAudioEntity` | `0xDC561C` | 7 | 1 | 0 | — |
| `[ ]` | `audPedAudioEntity` | `audGtaAudioEntity` | `0xD91D70` | 7 | 5 | 0 | — |
| `[ ]` | `audPlaceableTracker` | `rage::audTracker` | `0xD69690` | 3 | 3 | 0 | — |
| `[ ]` | `audPoliceScanner` | `audGtaAudioEntity` | `0xD89D9C` | 7 | 3 | 0 | — |
| `[ ]` | `audRadioAudioEntity` | `audGtaAudioEntity` | `0xD5AD6C` | 7 | 5 | 0 | — |
| `[ ]` | `audRadioEmitter` | `—` | `0xD5ACDC` | 17 | 8 | 0 | — |
| `[ ]` | `audScriptAudioEntity` | `audGtaAudioEntity` | `0xD95C34` | 7 | 4 | 0 | — |
| `[ ]` | `audSmashableAudioEntity` | `audGtaAudioEntity` | `0xDC45F0` | 7 | 4 | 0 | — |
| `[ ]` | `audSpeechAudioEntity` | `audGtaAudioEntity` | `0xD697FC` | 7 | 2 | 0 | — |
| `[ ]` | `audSpeechManager` | `rage::audEntity` | `0xD964D4` | 6 | 2 | 0 | — |
| `[ ]` | `audStaticRadioEmitter` | `audRadioEmitter` | `0xD6AD84` | 17 | 15 | 0 | — |
| `[ ]` | `audVehicleAudioEntity` | `audGtaAudioEntity` | `0xD995D0` | 7 | 5 | 0 | — |
| `[ ]` | `audWeaponAudioEntity` | `audGtaAudioEntity` | `0xD95090` | 7 | 1 | 0 | — |
| `[ ]` | `audWeatherAudioEntity` | `audGtaAudioEntity` | `0xD97954` | 7 | 3 | 0 | — |
