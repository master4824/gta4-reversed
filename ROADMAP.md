# gta4-reversed Master Roadmap & Project Checklist

> **Oluşturulma / Güncelleme:** `2026-12-17` · Üretici: `python tools/gen_roadmap.py` · Hedef Binary: `GTAIV.exe 1.0.7.0` (x86)

Bu belge proje bitene kadar ana rehberdir. Her faz veya temizlik paketi sonrasında `python tools/gen_roadmap.py` çalıştırılarak otomatik güncellenebilir.

## 1. Genel Proje Metrikleri (Canlı Durum)

| Metrik | Mevcut | Toplam Hedef | Oran / Not |
| --- | ---: | ---: | --- |
| **Hooklanan Benzersiz Fonksiyon** | `4,563` | `43,742` | **`10.43%`** (`4,675` modül kaydı) |
| **GTAIV.exe Benzersiz Sanal Fonksiyonlar** | *(takip ediliyor)* | `9,894` | `3,481` vtable içerisinden (`__purecall` hariç) |
| **RTTI Sınıfları (PE/IDA)** | `372` başlandı | `4,019` | [Game Checklist](CHECKLIST_GAME_CLASSES.md) + [RAGE Checklist](CHECKLIST_RAGE_CLASSES.md) |
| **Kalan `Hook::Call` (İç — Zaten Hooklu Hedef)** | `2,279` | `0` | Hemen C++ çağrısına çevrilebilecek sıfır-risk borç |
| **Kalan `Hook::Call` (Dış — Henüz Hooksuz Hedef)** | `7,764` | `0` | Yeni Game/RAGE fonksiyonları açıldıkça eriyecek |
| **Kalan `Core::StaticRef<...>`** | `3,192` | `0` *(standalone için)* | `GTAIV.exe` bellek adreslerine bağlı global referanslar |
| **`0 Hook::Call` Modül Sayısı** | `9` | `87` | Şu anki fonksiyonlarında `Hook::Call` kalmayan `.cpp` dosyaları |

---

## 2. Proje Bitiş Yol Haritası (Faz 0 → Faz 6)

### Faz 0 — İç Borç Temizliği & Kalite Altyapısı (Şu Anki Öncelik)
- [x] Release build + QuickCheck parity doğrulama sistemi + ImGui DebugMenu
- [x] `CTask*` ailesinin (`331` sınıf) çekirdek hook kurulumu
- [ ] **İç `Hook::Call` temizliği (`2,279` çağrı):** Zaten repoda hooklanmış fonksiyonlara giden `Call`/`CallMethod(0x...)` satırlarını doğrudan C++ çağrılarına çevir
- [ ] **Ham offset temizliği (`CPed`, `CVehicle`, `CPedIntelligence`, `CEntity`):** `*(self + 0x...)` aritmetiğini gerçek struct üyelerine çevir (`VALIDATE_OFFSET` / `VALIDATE_SIZE` ile kilitle)
- [ ] **Devre dışı / problemli hookların onarımı:** `PedMoveBlend::ProcessMovement` (`0xA3A200`) gibi askıdaki fonksiyonları QuickCheck/oyun testi ile geri aç

### Faz 1 — Çekirdek Game Temeli (`Game` Altyapısı, `0 Hook::Call` Hedefi)
- [ ] `source/Core/Pool.cpp`, `Matrix.cpp`, `Vector.cpp`, `Hook.cpp`, `Log.cpp` tam kapsama
- [ ] `CEntity`, `CDynamicEntity`, `CPhysical`, `CBuilding`, `CDummyObject`, `CObject` (tüm vtable slotları + non-virtuals)
- [ ] `CModelInfo` (tüm alt sınıflar: `CBaseModelInfo`, `CVehicleModelInfo`, `CPedModelInfo`, `CTimeModelInfo`, `CWeaponModelInfo`)
- [ ] `CStreaming`, `CTxdStore`, `CIplStore`, `CFileMgr`, `CGame`, `CWorld`
- [ ] `CTimer`, `CClock`, `CWeather`, `CGeneral`, `CCheat`, `CStats`, `CPad` (`0 Hook::Call` hedefi)

### Faz 2 — Araçlar, Pedler, AI & Oynanış Yöneticileri
- [ ] `CVehicle`, `CAutomobile`, `CBike`, `CBoat`, `CHeli`, `CPlane`, `CTrain` (vtable + fizik/kontrol metodları)
- [ ] `CPed`, `CPlayerInfo`, `CWanted`, `CPedIntelligence`, `CPedData`, `CPedMoveBlend`, `CPedAudio`, `CIkManager`
- [ ] `CTask*` (`331` sınıf), `CEvent*` (`Events.cpp`, `EventsAI.cpp`, `EventHandler.cpp`), `CWeaponInfo`, `CPickups`, `CExplosion`, `CFire`
- [ ] Eksik dünya yöneticileri: `CPathFind`, `CCarGenerator`, `CPopulation`, `CRelationship`, `CStuntJumpManager`
- [ ] Script motoru köprüsü: `CTheScripts` + `rage::scrThread`

### Faz 3 — RAGE Çekirdek, Dosya Sistemi & Fizik (`rage::*` Temeli)
- [ ] `rage::fiStream`, `rage::fiDevice*`, `rage::fiPackfile` (RPF arşiv & dosya I/O)
- [ ] `rage::sysMemAllocator`, `rage::atArray`, `rage::pgBase`, `rage::pgDictionary`
- [ ] `rage::phBound*`, `rage::phArchetype*`, `rage::phInst*`, `rage::phCollider`, `rage::phArticulatedCollider`, `rage::phConstraint*`, `rage::phLevelNew`, `rage::phSimulator`
- [ ] `rage::fragType`, `rage::fragInst`, `rage::fragCacheEntry` (araç/obje parçalanma fiziği)

### Faz 4 — RAGE Animasyon, Ses & Partikül Sistemleri
- [ ] `rage::crSkeleton*`, `rage::crClip*`, `rage::crAnimation*`, `ART::*` / `NMutils::*` (Euphoria ragdoll)
- [ ] `rage::aud*` & `aud*` (`27` üst seviye ses sınıfı, radyo, konuşma, SFX karıştırıcı)
- [ ] `rage::ptx*` / `rmptfx*` (partikül efektleri)

### Faz 5 — RAGE Grafik Motoru (`grc*` / `grm*` / `rmc*`) & Render
- [ ] `rage::grcDevice`, `rage::grcTexture*`, `rage::grcViewport`, `rage::grcEffect` / shader sistemi
- [ ] `rage::grmModel`, `rage::grmGeometry`, `rage::rmcDrawable`, `CViewport*`, `CCam*`, `CCamera`
- [ ] D3D9 render döngüsü ve gölge/ışık/post-FX pipeline'ı

### Faz 6 — Ağ, Multiplayer & Bağımsız Derleme Hazırlığı
- [ ] `rage::net*` / `rage::rl*` / `CNetObj*` ağ senkronizasyonu
- [ ] Tüm `Game` ve `Rage` modüllerinde `0 Hook::Call` doğrulanması
- [ ] `Core::StaticRef` adreslerinin gerçek C++ global nesnelere taşınması (`GTAIV.exe` bellek bağımlılığının kaldırılması)

---

## 3. Alt Envanter Dosyaları (Tüm 4,019 Sınıf)

- **[CHECKLIST_GAME_CLASSES.md](CHECKLIST_GAME_CLASSES.md)** — Tüm `C*` (`701`), `CTask*` (`331`), `aud*` (`27`) RTTI sınıfları + Statik/Non-RTTI yöneticiler
- **[CHECKLIST_RAGE_CLASSES.md](CHECKLIST_RAGE_CLASSES.md)** — Tüm `rage::*` (`2,753`) ve `ART`/`NMutils`/Diğer (`207`) RTTI sınıfları

---

## 4. İlk Temizlenecek Modüller (En Yüksek İç `Hook::Call` Borcu — Sıfır Risk)

Bu dosyalar zaten C++ olarak hooklanmış fonksiyonları hâlâ adresle (`0x...`) çağırıyor; IDA gerekmeden doğrudan temizlenebilir:

| Modül | İç `Hook::Call` (Zaten Hooklu) | Dış `Hook::Call` | Hooklanan |
| --- | ---: | ---: | ---: |
| `source/Game/TasksCombatArrest.cpp` | **234** | 803 | 312 |
| `source/Game/TasksVehicleDrive.cpp` | **208** | 463 | 239 |
| `source/Game/Ped.cpp` | **173** | 357 | 159 |
| `source/Game/TasksSimpleMisc.cpp` | **167** | 269 | 232 |
| `source/Game/TasksComplexMiscA.cpp` | **139** | 448 | 141 |
| `source/Game/TasksComplexMiscB.cpp` | **120** | 396 | 135 |
| `source/Game/TasksMoveNav.cpp` | **108** | 549 | 245 |
| `source/Game/Automobile.cpp` | **100** | 239 | 46 |
| `source/Game/Vehicle.cpp` | **94** | 283 | 170 |
| `source/Game/Physical.cpp` | **92** | 116 | 62 |
| `source/Game/PedIntelligence.cpp` | **86** | 108 | 78 |
| `source/Game/PedMoveBlend.cpp` | **81** | 195 | 45 |
| `source/Game/PlayerDummyPed.cpp` | **77** | 130 | 43 |
| `source/Game/Entity.cpp` | **68** | 104 | 85 |
| `source/Game/FactoriesMisc.cpp` | **52** | 107 | 65 |

---

## 5. Mevcut 87 Modül Tamamlama Takibi

| Durum | Modül | Ana Sınıf | Hooklanan | Vtable Slot | İç Call | Dış Call | `StaticRef` |
| :---: | --- | --- | ---: | ---: | ---: | ---: | ---: |
| `[x]` | `source/Core/Matrix.cpp` | `CMatrix` | 1 | — | 0 | 0 | 0 |
| `[x]` | `source/Core/Pool.cpp` | `CPoolBase` | 9 | — | 0 | 0 | 0 |
| `[x]` | `source/Core/Vector.cpp` | `CVector` | 2 | — | 0 | 0 | 0 |
| `[~]` | `source/Game/AnimPlayer.cpp` | — | 60 | — | 3 | 51 | 24 |
| `[~]` | `source/Game/AnimScriptMisc.cpp` | — | 8 | — | 0 | 7 | 7 |
| `[~]` | `source/Game/Automobile.cpp` | `CAutomobile` | 46 | 116 | 100 | 239 | 165 |
| `[~]` | `source/Game/Bike.cpp` | `CBike` | 45 | 112 | 9 | 146 | 67 |
| `[~]` | `source/Game/Boat.cpp` | `CBoat` | 28 | 112 | 8 | 55 | 23 |
| `[x]` | `source/Game/Building.cpp` | `CBuilding` | 5 | 51 | 0 | 0 | 0 |
| `[~]` | `source/Game/Cam.cpp` | `CCam` | 47 | 11 | 2 | 31 | 16 |
| `[~]` | `source/Game/Camera.cpp` | `CCamera` | 61 | — | 12 | 54 | 0 |
| `[~]` | `source/Game/Cheat.cpp` | `CCheat` | 40 | — | 0 | 11 | 9 |
| `[~]` | `source/Game/Clock.cpp` | `CClock` | 19 | — | 0 | 4 | 12 |
| `[~]` | `source/Game/DummyObject.cpp` | `CDummyObject` | 13 | 51 | 0 | 1 | 5 |
| `[~]` | `source/Game/DynamicEntity.cpp` | `CDynamicEntity` | 40 | 55 | 29 | 59 | 36 |
| `[~]` | `source/Game/Effect2d.cpp` | `C2dEffect` | 23 | 30 | 0 | 2 | 2 |
| `[~]` | `source/Game/Entity.cpp` | `CEntity` | 85 | 51 | 68 | 104 | 28 |
| `[~]` | `source/Game/EventHandler.cpp` | — | 55 | — | 2 | 48 | 53 |
| `[~]` | `source/Game/Events.cpp` | — | 300 | — | 8 | 79 | 0 |
| `[~]` | `source/Game/EventsAI.cpp` | — | 129 | — | 16 | 133 | 0 |
| `[~]` | `source/Game/Explosion.cpp` | `CExplosion` | 64 | — | 38 | 225 | 21 |
| `[~]` | `source/Game/FactoriesMisc.cpp` | `CVehicleFactoryNY` | 65 | 6 | 52 | 107 | 59 |
| `[~]` | `source/Game/FileMgr.cpp` | `CFileMgr` | 21 | — | 0 | 17 | 7 |
| `[~]` | `source/Game/Fire.cpp` | — | 41 | — | 6 | 72 | 20 |
| `[~]` | `source/Game/Font.cpp` | `CFont` | 71 | — | 0 | 20 | 22 |
| `[~]` | `source/Game/Game.cpp` | `CGame` | 23 | — | 19 | 179 | 1 |
| `[~]` | `source/Game/Garages.cpp` | `CGarages` | 50 | — | 11 | 83 | 0 |
| `[x]` | `source/Game/General.cpp` | `CGeneral` | 4 | — | 0 | 0 | 0 |
| `[~]` | `source/Game/Heli.cpp` | `CHeli` | 52 | 117 | 23 | 176 | 108 |
| `[~]` | `source/Game/Hud.cpp` | — | 20 | — | 0 | 48 | 25 |
| `[~]` | `source/Game/IkManager.cpp` | — | 45 | — | 19 | 85 | 49 |
| `[~]` | `source/Game/InteriorPortal.cpp` | — | 41 | — | 30 | 76 | 40 |
| `[~]` | `source/Game/IplStore.cpp` | `CIplStore` | 33 | — | 2 | 52 | 16 |
| `[~]` | `source/Game/LoadingScreens.cpp` | `CLoadingScreens` | 7 | — | 0 | 10 | 2 |
| `[~]` | `source/Game/ModelInfo.cpp` | `CModelInfo` | 124 | — | 8 | 49 | 11 |
| `[~]` | `source/Game/Object.cpp` | `CObject` | 55 | 72 | 4 | 193 | 0 |
| `[~]` | `source/Game/Pad.cpp` | `CPad` | 22 | — | 1 | 12 | 9 |
| `[~]` | `source/Game/Ped.cpp` | `CPed` | 159 | 81 | 173 | 357 | 125 |
| `[~]` | `source/Game/PedAttractor.cpp` | `CPedAttractor` | 22 | 6 | 2 | 11 | 10 |
| `[~]` | `source/Game/PedAudio.cpp` | `CPedAudio` | 79 | — | 36 | 335 | 147 |
| `[~]` | `source/Game/PedData.cpp` | `CPedData` | 29 | 7 | 0 | 2 | 40 |
| `[~]` | `source/Game/PedFormation.cpp` | `CPedFormation` | 11 | 3 | 5 | 2 | 3 |
| `[~]` | `source/Game/PedIntelligence.cpp` | `CPedIntelligence` | 78 | 9 | 86 | 108 | 28 |
| `[~]` | `source/Game/PedMoveBlend.cpp` | `CPedMoveBlend` | 45 | — | 81 | 195 | 263 |
| `[~]` | `source/Game/Physical.cpp` | `CPhysical` | 62 | 72 | 92 | 116 | 10 |
| `[~]` | `source/Game/Pickups.cpp` | `CPickups` | 50 | — | 1 | 109 | 0 |
| `[~]` | `source/Game/Plane.cpp` | `CPlane` | 17 | 117 | 8 | 31 | 29 |
| `[~]` | `source/Game/PlayerDummyPed.cpp` | — | 43 | — | 77 | 130 | 58 |
| `[~]` | `source/Game/PlayerInfo.cpp` | `CPlayerInfo` | 34 | — | 28 | 92 | 80 |
| `[~]` | `source/Game/PortalTracker.cpp` | — | 30 | — | 3 | 95 | 46 |
| `[~]` | `source/Game/Radar.cpp` | `CRadar` | 27 | — | 0 | 7 | 10 |
| `[~]` | `source/Game/Scanners.cpp` | — | 37 | — | 48 | 68 | 37 |
| `[~]` | `source/Game/Stats.cpp` | `CStats` | 19 | — | 0 | 4 | 0 |
| `[~]` | `source/Game/Streaming.cpp` | `CStreaming` | 46 | — | 5 | 26 | 30 |
| `[~]` | `source/Game/Task.cpp` | `CTask` | 21 | 17 | 16 | 31 | 7 |
| `[~]` | `source/Game/TaskMove.cpp` | — | 16 | — | 2 | 0 | 0 |
| `[~]` | `source/Game/TasksCombat.cpp` | — | 41 | — | 0 | 42 | 1 |
| `[~]` | `source/Game/TasksCombatArrest.cpp` | — | 312 | — | 234 | 803 | 75 |
| `[~]` | `source/Game/TasksComplex.cpp` | — | 55 | — | 0 | 19 | 0 |
| `[~]` | `source/Game/TasksComplexMiscA.cpp` | — | 141 | — | 139 | 448 | 142 |
| `[~]` | `source/Game/TasksComplexMiscB.cpp` | — | 135 | — | 120 | 396 | 206 |
| `[~]` | `source/Game/TasksMove.cpp` | — | 21 | — | 0 | 4 | 0 |
| `[~]` | `source/Game/TasksMoveNav.cpp` | — | 245 | — | 108 | 549 | 318 |
| `[~]` | `source/Game/TasksSimple.cpp` | — | 31 | — | 4 | 20 | 0 |
| `[~]` | `source/Game/TasksSimpleMisc.cpp` | — | 232 | — | 167 | 269 | 162 |
| `[~]` | `source/Game/TasksVehicle.cpp` | — | 53 | — | 2 | 28 | 2 |
| `[~]` | `source/Game/TasksVehicleDrive.cpp` | — | 239 | — | 208 | 463 | 180 |
| `[~]` | `source/Game/Timer.cpp` | `CTimer` | 10 | — | 0 | 6 | 13 |
| `[~]` | `source/Game/Train.cpp` | `CTrain` | 64 | 111 | 9 | 37 | 0 |
| `[~]` | `source/Game/TxdStore.cpp` | `CTxdStore` | 23 | — | 0 | 3 | 1 |
| `[~]` | `source/Game/Vehicle.cpp` | `CVehicle` | 170 | 111 | 94 | 283 | 183 |
| `[~]` | `source/Game/Wanted.cpp` | `CWanted` | 33 | — | 38 | 59 | 39 |
| `[~]` | `source/Game/WeaponInfo.cpp` | `CWeaponInfo` | 70 | — | 12 | 127 | 53 |
| `[~]` | `source/Game/Weather.cpp` | `CWeather` | 10 | — | 0 | 4 | 6 |
| `[~]` | `source/Game/World.cpp` | `CPhysicsWorld` | 5 | — | 0 | 1 | 0 |
| `[~]` | `source/Game/Zones.cpp` | `CTheZones` | 28 | — | 0 | 14 | 0 |
| `[~]` | `source/Rage/fiStream.cpp` | `rage::fiStream` | 7 | — | 0 | 1 | 0 |
| `[~]` | `source/Rage/phArchetype.cpp` | `rage::phArchetype` | 15 | 21 | 0 | 1 | 3 |
| `[~]` | `source/Rage/phArticulatedCollider.cpp` | `rage::phArticulatedCollider` | 43 | 52 | 1 | 22 | 16 |
| `[x]` | `source/Rage/phBound.cpp` | `rage::phBound` | 4 | 52 | 0 | 0 | 4 |
| `[~]` | `source/Rage/phBoundBVH.cpp` | `rage::phBoundBVH` | 8 | 63 | 0 | 1 | 2 |
| `[x]` | `source/Rage/phBoundComposite.cpp` | `rage::phBoundComposite` | 10 | 54 | 0 | 0 | 2 |
| `[~]` | `source/Rage/phCollider.cpp` | `rage::phCollider` | 51 | 50 | 2 | 8 | 17 |
| `[x]` | `source/Rage/phConstraint.cpp` | `rage::phConstraint` | 5 | 3 | 0 | 0 | 1 |
| `[~]` | `source/Rage/phInst.cpp` | `rage::phInst` | 31 | 32 | 8 | 8 | 5 |
| `[x]` | `source/Rage/phLevelNew.cpp` | `rage::phLevelNew` | 3 | 1 | 0 | 0 | 1 |
| `[~]` | `source/Rage/phSimulator.cpp` | `rage::phSimulator` | 1 | 8 | 0 | 1 | 0 |
