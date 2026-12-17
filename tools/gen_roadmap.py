#!/usr/bin/env python3
"""
Generate master roadmap & complete class checklists for gta4-reversed.

Outputs (written to --out-dir, default repo root):
  - ROADMAP.md                : Master phase plan, progress metrics & 87-module checklist
  - CHECKLIST_GAME_CLASSES.md : All Game (C*, CTask*, aud*, static/non-RTTI) classes
  - CHECKLIST_RAGE_CLASSES.md : All RAGE (rage::*) & third-party (ART/NMutils/Other) classes

Sources of truth:
  1. GTAIV.exe (1.0.7.0 x86) PE + MSVC RTTI + VTable inspection (all 4,019 RTTI classes)
  2. source/{Core,Game,Rage}/*.{h,cpp} (hooked addresses, internal/external Hook::Call, StaticRef, VALIDATE_SIZE)
  3. Optional --ida-json <file> mapping class name -> {"total_funcs": N, "non_virtual": M}
"""

from __future__ import annotations

import argparse
import collections
import ctypes
import datetime
import json
import os
import re
import struct
from pathlib import Path
from typing import Dict, List, Optional, Set, Tuple

DEFAULT_EXE = r"C:\Fitgirl Grand Theft Auto IV\Grand Theft Auto IV - The Complete Edition\GTAIV.exe"
PURECALL_VA = 0x00401210
TOTAL_IDA_FUNCS = 43742  # GTAIV.exe 1.0.7.0 x86 total functions from IDA


def setup_undecorate():
    dbg = ctypes.WinDLL("dbghelp.dll")
    fn = dbg.UnDecorateSymbolName
    fn.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
    fn.restype = ctypes.c_uint32
    return fn


_UNDECORATE = setup_undecorate()


def demangle_rtti(mangled: str) -> str:
    if len(mangled) < 5:
        return mangled
    buf = ctypes.create_string_buffer(2048)
    expr = ("??_7" + mangled[4:] + "6B@").encode("ascii", "ignore")
    if _UNDECORATE(expr, buf, 2048, 0x1000) > 0:
        s = buf.value.decode("ascii", "ignore")
        suffix = "::`vftable'"
        if s.endswith(suffix):
            return s[: -len(suffix)]
    # Fallback for function-local or edge RTTI names
    expr_r0 = ("??_R0" + mangled[1:] + "@8").encode("ascii", "ignore")
    if _UNDECORATE(expr_r0, buf, 2048, 0x0000) > 0:
        s = buf.value.decode("ascii", "ignore")
        for pfx in ("class ", "struct ", "union ", "enum "):
            if s.startswith(pfx):
                s = s[len(pfx) :]
        s = s.replace(" `RTTI Type Descriptor'", "")
        return s
    return mangled


def normalize_class_name(name: str) -> str:
    name = name.strip()
    if name in {
        "phCollider",
        "phArticulatedCollider",
        "phBound",
        "phBoundComposite",
        "phBoundGeometry",
        "phBoundBVH",
        "phArchetype",
        "phInst",
        "phInstGta",
        "phConstraint",
        "phLevelNew",
        "phSimulator",
        "fiStream",
    }:
        return "rage::" + name
    return name


def strip_cpp_comments(text: str) -> str:
    # Remove // line comments and /* ... */ block comments while preserving line structure
    text = re.sub(r"/\*[\s\S]*?\*/", "", text)
    lines = []
    for ln in text.splitlines():
        idx = ln.find("//")
        if idx >= 0:
            # Keep strings intact when // is inside quotes is rare in hook/call lines,
            # but strip only whole-line or trailing comments outside simple URLs.
            if not re.search(r'"[^"]*//[^"]*"', ln):
                ln = ln[:idx]
        lines.append(ln)
    return "\n".join(lines)


def parse_pe_rtti(exe_path: Path):
    pe = exe_path.read_bytes()
    pe_off = struct.unpack_from("<I", pe, 0x3C)[0]
    nsec = struct.unpack_from("<H", pe, pe_off + 6)[0]
    opt_sz = struct.unpack_from("<H", pe, pe_off + 20)[0]
    sec_off = pe_off + 24 + opt_sz
    img_base = struct.unpack_from("<I", pe, pe_off + 24 + 28)[0]

    sections = []
    for i in range(nsec):
        s = sec_off + i * 40
        name = pe[s : s + 8].rstrip(b"\x00").decode(errors="ignore")
        vsz, vaddr, rsz, rptr = struct.unpack_from("<IIII", pe, s + 8)
        sections.append((name, img_base + vaddr, img_base + vaddr + max(vsz, rsz), rptr, rptr + rsz))

    def va_to_off(va: int) -> Optional[int]:
        for _, s, e, rptr, rend in sections:
            if s <= va < e:
                off = rptr + (va - s)
                if off < rend:
                    return off
        return None

    def off_to_va(off: int) -> Optional[int]:
        for _, s, e, rptr, rend in sections:
            if rptr <= off < rend:
                return s + (off - rptr)
        return None

    def is_text(va: int) -> bool:
        for name, s, e, _, _ in sections:
            if name == ".text" and s <= va < e:
                return True
        return False

    td_pattern = re.compile(rb"\.\?A[UV][^\x00]{1,1024}\x00")
    tds: Dict[int, str] = {}
    for _, _, _, rptr, rend in sections:
        for m in td_pattern.finditer(pe, rptr, rend):
            td_va = off_to_va(m.start() - 8)
            if td_va is not None:
                tds[td_va] = m.group(0)[:-1].decode(errors="ignore")

    rdata = [x for x in sections if x[0] == ".rdata"][0]
    rdata_bytes = pe[rdata[3] : rdata[4]]
    rdata_base = rdata[1]
    rdata_end = rdata[2]

    cols: Dict[int, Tuple[int, int, int, int]] = {}
    for off in range(0, len(rdata_bytes) - 20, 4):
        sig, moff, cdoff, ptd, pcd = struct.unpack_from("<IIIII", rdata_bytes, off)
        if sig == 0 and ptd in tds and (rdata_base <= pcd < rdata_end):
            cols[rdata_base + off] = (ptd, moff, cdoff, pcd)

    vtables_by_td = collections.defaultdict(list)
    unique_vfuncs: Set[int] = set()
    total_vtable_count = 0

    for off in range(0, len(rdata_bytes) - 8, 4):
        val = struct.unpack_from("<I", rdata_bytes, off)[0]
        if val in cols:
            first_fn = struct.unpack_from("<I", rdata_bytes, off + 4)[0]
            if is_text(first_fn):
                vt_va = rdata_base + off + 4
                ptd, moff, _cdoff, pcd = cols[val]
                slots: List[int] = []
                p = off + 4
                while p + 4 <= len(rdata_bytes):
                    fn = struct.unpack_from("<I", rdata_bytes, p)[0]
                    if not is_text(fn):
                        break
                    slots.append(fn)
                    if fn != PURECALL_VA:
                        unique_vfuncs.add(fn)
                    p += 4
                vtables_by_td[ptd].append((vt_va, moff, pcd, slots))
                total_vtable_count += 1

    # Also build primary base lookup using ClassHierarchyDescriptor
    base_map: Dict[int, Optional[int]] = {}
    for td_va, vts in vtables_by_td.items():
        pcd = vts[0][2]
        base_td = None
        coff = va_to_off(pcd)
        if coff is not None and coff + 16 <= len(pe):
            _sig, _attrs, num_bases, p_arr = struct.unpack_from("<IIII", pe, coff)
            if num_bases > 1:
                arr_off = va_to_off(p_arr)
                if arr_off is not None and arr_off + 8 <= len(pe):
                    b_va = struct.unpack_from("<I", pe, arr_off + 4)[0]
                    boff = va_to_off(b_va)
                    if boff is not None and boff + 4 <= len(pe):
                        b_ptd = struct.unpack_from("<I", pe, boff)[0]
                        if b_ptd in tds:
                            base_td = b_ptd
        base_map[td_va] = base_td

    # Build normalized class records (deduplicating rare identical demangled names if any)
    rtti_classes = []
    for td_va, mangled in tds.items():
        name = demangle_rtti(mangled)
        vts = vtables_by_td.get(td_va, [])
        prim_vt = None
        prim_slots: List[int] = []
        total_slots = 0
        for vt_va, moff, _pcd, slots in vts:
            total_slots += len(slots)
            if moff == 0 and prim_vt is None:
                prim_vt = vt_va
                prim_slots = slots
        if prim_vt is None and vts:
            prim_vt = vts[0][0]
            prim_slots = vts[0][3]

        base_td = base_map.get(td_va)
        base_name = demangle_rtti(tds[base_td]) if base_td else ""
        base_slots: List[int] = []
        if base_td and base_td in vtables_by_td:
            for _bvt, bmoff, _bpcd, bslots in vtables_by_td[base_td]:
                if bmoff == 0:
                    base_slots = bslots
                    break
            if not base_slots:
                base_slots = vtables_by_td[base_td][0][3]

        own_virtuals = 0
        own_addrs: Set[int] = set()
        all_vt_addrs: Set[int] = set()
        for _vt_va, _moff, _pcd, slots in vts:
            for fn in slots:
                if fn != PURECALL_VA:
                    all_vt_addrs.add(fn)
        for idx, fn in enumerate(prim_slots):
            if fn == PURECALL_VA:
                continue
            if idx >= len(base_slots) or base_slots[idx] != fn:
                own_virtuals += 1
                own_addrs.add(fn)
        # Include any non-primary MI vtable functions in own_addrs if not primary
        if len(vts) > 1:
            for _vt_va, moff, _pcd, slots in vts:
                if moff != 0:
                    for fn in slots:
                        if fn != PURECALL_VA and fn not in own_addrs:
                            own_virtuals += 1
                            own_addrs.add(fn)

        rtti_classes.append(
            {
                "name": name,
                "mangled": mangled,
                "kind": "struct" if mangled.startswith(".?AU") else "class",
                "base": base_name,
                "vtable_count": len(vts),
                "primary_vtable": prim_vt,
                "primary_slots": len(prim_slots),
                "total_slots": total_slots,
                "own_virtuals": own_virtuals,
                "own_addrs": own_addrs,
                "all_vt_addrs": all_vt_addrs,
            }
        )

    return rtti_classes, total_vtable_count, len(unique_vfuncs)


def scan_sources(src_root: Path):
    module_stats = []
    all_hooked_addrs: Set[int] = set()
    class_hooked: Dict[str, Set[int]] = collections.defaultdict(set)
    class_files: Dict[str, Set[str]] = collections.defaultdict(set)
    validated_sizes: Dict[str, str] = {}

    # Scan headers for VALIDATE_SIZE
    for hdr in sorted(src_root.rglob("*.h")):
        if "third_party" in hdr.parts:
            continue
        clean = strip_cpp_comments(hdr.read_text(encoding="utf-8", errors="ignore"))
        for m in re.finditer(r"VALIDATE_SIZE\s*\(\s*([A-Za-z0-9_:]+)\s*,\s*([^)]+)\)", clean):
            cls = normalize_class_name(m.group(1))
            validated_sizes[cls] = m.group(2).strip()

    # First pass: collect all hooked addresses across Core, Game, Rage, dllmain
    raw_modules = []
    for folder in ("Core", "Game", "Rage"):
        d = src_root / folder
        if not d.exists():
            continue
        for cpp in sorted(d.glob("*.cpp")):
            if folder == "Core" and cpp.name in ("Hook.cpp", "Log.cpp"):
                continue
            rel = f"source/{folder}/{cpp.name}"
            text = cpp.read_text(encoding="utf-8", errors="ignore")
            clean = strip_cpp_comments(text)

            # Resolve local uintptr_t kAddr_* constants for Call* tracking
            addr_consts: Dict[str, int] = {}
            for cm in re.finditer(r"\b(?:constexpr\s+)?uintptr_t\s+(kAddr_\w+|ADDR_\w+)\s*=\s*(0x[0-9A-Fa-f]+)", clean):
                addr_consts[cm.group(1)] = int(cm.group(2), 16)

            # Default class from InjectHooks (prefer matching filename stem when multiple InjectHooks exist)
            inj_classes = [normalize_class_name(m.group(1)) for m in re.finditer(r"void\s+((?:\w+::)?\w+)::InjectHooks\s*\(", clean)]
            stem_norm = normalize_class_name(cpp.stem)
            default_cls = ""
            for cand in inj_classes:
                if cand.lower().endswith(stem_norm.lower()) or stem_norm.lower() in cand.lower():
                    default_cls = cand
                    break
            if not default_cls and inj_classes:
                default_cls = inj_classes[-1]
            if folder == "Rage" and default_cls and not default_cls.startswith("rage::"):
                default_cls = "rage::" + default_cls

            hooks_in_file = []

            # Pattern 1: Core::Hook::Install / Install / InstallTrampoline / InstallWithOrig
            for hm in re.finditer(
                r"\b(?:Core::Hook::)?Install(?:Trampoline|WithOrig)?\s*\(\s*(0x[0-9A-Fa-f]+)[uUlL]*\s*,\s*&?\s*([A-Za-z0-9_:]+)",
                clean,
            ):
                addr = int(hm.group(1), 16)
                sym = hm.group(2)
                cls = sym.rsplit("::", 1)[0] if "::" in sym else default_cls
                cls = normalize_class_name(cls) if cls else default_cls
                if folder == "Rage" and cls and not cls.startswith("rage::") and "::" not in cls:
                    cls = "rage::" + cls
                hooks_in_file.append((addr, cls))

            # Pattern 2: INSTALL_LTCG_HOOK(0xADDR, ..., &Class::Method, ...)
            for hm in re.finditer(
                r"\bINSTALL_LTCG_HOOK\s*\(\s*(0x[0-9A-Fa-f]+)[uUlL]*\s*,\s*[^,]+\s*,\s*&?\s*([A-Za-z0-9_:]+)",
                clean,
            ):
                addr = int(hm.group(1), 16)
                sym = hm.group(2)
                cls = sym.rsplit("::", 1)[0] if "::" in sym else default_cls
                cls = normalize_class_name(cls)
                if folder == "Rage" and cls and not cls.startswith("rage::"):
                    cls = "rage::" + cls
                hooks_in_file.append((addr, cls))

            # Pattern 3: INSTALL_LTCG_VTABLE_HOOK(vtable, slot, 0xADDR, ..., &Class::Method, ...)
            for hm in re.finditer(
                r"\bINSTALL_LTCG_VTABLE_HOOK\s*\([^,]+,\s*\d+\s*,\s*(0x[0-9A-Fa-f]+)[uUlL]*\s*,\s*[^,]+\s*,\s*&?\s*([A-Za-z0-9_:]+)",
                clean,
            ):
                addr = int(hm.group(1), 16)
                sym = hm.group(2)
                cls = sym.rsplit("::", 1)[0] if "::" in sym else default_cls
                cls = normalize_class_name(cls)
                if folder == "Rage" and cls and not cls.startswith("rage::"):
                    cls = "rage::" + cls
                hooks_in_file.append((addr, cls))

            # Pattern 4: PatchVtableMatches / PatchVtableSlot / PatchTrainVTableEntry
            for hm in re.finditer(
                r"\bPatch(?:VtableMatches|VtableSlot)\s*\([^,]+,\s*[^,]+,\s*(0x[0-9A-Fa-f]+)[uUlL]*\s*,\s*[^&]*&\s*([A-Za-z0-9_:]+)",
                clean,
            ):
                addr = int(hm.group(1), 16)
                sym = hm.group(2)
                cls = normalize_class_name(sym.rsplit("::", 1)[0] if "::" in sym else default_cls)
                hooks_in_file.append((addr, cls))

            for hm in re.finditer(
                r"\bPatchTrainVTableEntry\s*\(\s*(0x[0-9A-Fa-f]+)[uUlL]*",
                clean,
            ):
                addr = int(hm.group(1), 16)
                hooks_in_file.append((addr, default_cls or "CTrain"))

            # Collect Hook::Call* targets (both literal 0x... and kAddr_*)
            call_targets: List[Optional[int]] = []
            for cm in re.finditer(
                r"\b(?:Core::Hook::)?Call(?:Method|Stdcall)?\s*<[^>]+>\s*\(\s*(0x[0-9A-Fa-f]+|kAddr_\w+|ADDR_\w+)",
                clean,
            ):
                tok = cm.group(1)
                if tok.startswith(("0x", "0X")):
                    call_targets.append(int(tok, 16))
                else:
                    call_targets.append(addr_consts.get(tok))

            static_refs = len(re.findall(r"(?:Core::)?StaticRef\s*<", clean))

            for addr, cls in hooks_in_file:
                all_hooked_addrs.add(addr)
                if cls:
                    class_hooked[cls].add(addr)
                    class_files[cls].add(rel)

            raw_modules.append(
                {
                    "folder": folder,
                    "name": cpp.name,
                    "rel": rel,
                    "default_cls": default_cls,
                    "hook_count": len(hooks_in_file),
                    "unique_hook_count": len({a for a, _ in hooks_in_file}),
                    "call_targets": call_targets,
                    "static_refs": static_refs,
                }
            )

    # Second pass: classify each module's Hook::Call sites into internal vs external
    for mod in raw_modules:
        internal_calls = 0
        external_calls = 0
        unique_ext: Set[int] = set()
        for t in mod["call_targets"]:
            if t is not None and t in all_hooked_addrs:
                internal_calls += 1
            else:
                external_calls += 1
                if t is not None:
                    unique_ext.add(t)
        mod["total_calls"] = len(mod["call_targets"])
        mod["internal_calls"] = internal_calls
        mod["external_calls"] = external_calls
        mod["unique_ext_calls"] = len(unique_ext)
        module_stats.append(mod)

    return module_stats, all_hooked_addrs, class_hooked, class_files, validated_sizes


def classify_rtti_domain(name: str) -> str:
    if name.startswith("rage::"):
        sub = name[6:]
        if sub.startswith("ph"):
            return "Physics (`rage::ph*`)"
        if sub.startswith(("grc", "grm", "rmc", "shader", "grmModel", "grcEffect", "grcTexture")):
            return "Graphics & Shaders (`rage::grc*` / `grm*` / `rmc*`)"
        if sub.startswith("aud"):
            return "Audio Engine (`rage::aud*`)"
        if sub.startswith("cr"):
            return "Animation & Creatures (`rage::cr*`)"
        if sub.startswith("scr"):
            return "Script VM (`rage::scr*`)"
        if sub.startswith("fi"):
            return "File System & Archives (`rage::fi*`)"
        if sub.startswith(("rlConcreteLeaderboard", "rlConcreteMatchFilter", "rlConcreteStat")):
            return "RAGE Live Leaderboards & Filters (`rage::rlConcrete*`)"
        if sub.startswith(("net", "rl")):
            return "Networking & Live Core (`rage::net*` / `rl*`)"
        if sub.startswith("ptx") or sub.startswith("rmptfx"):
            return "Particles (`rage::ptx*` / `rmptfx*`)"
        if sub.startswith(("sys", "at", "dat", "pg", "diag", "bk", "io", "par", "frag")):
            return "RAGE Core, Containers, Paging & Frag (`rage::sys/at/pg/frag/par/...`)"
        return "RAGE Other (`rage::*`)"
    if name.startswith("CTask"):
        return "Game AI Tasks (`CTask*`)"
    if name.startswith("aud"):
        return "Game Audio (`aud*`)"
    if name.startswith("C"):
        return "Game Classes (`C*`)"
    if name.startswith(("ART::", "NMutils::", "NM")):
        return "NaturalMotion / Euphoria (`ART` / `NMutils`)"
    return "Other / CRT / Callbacks"


def write_roadmap_files(
    out_dir: Path,
    exe_path: Path,
    rtti_classes: list,
    total_vtables: int,
    unique_vfuncs: int,
    module_stats: list,
    all_hooked_addrs: Set[int],
    class_hooked: Dict[str, Set[int]],
    class_files: Dict[str, Set[str]],
    validated_sizes: Dict[str, str],
    ida_counts: Dict[str, dict],
):
    today = datetime.date.today().isoformat()
    total_mod_hooks = sum(m["hook_count"] for m in module_stats)
    total_unique_hooks = len(all_hooked_addrs)
    pct_funcs = (total_unique_hooks / TOTAL_IDA_FUNCS) * 100.0

    total_calls = sum(m["total_calls"] for m in module_stats)
    total_int_calls = sum(m["internal_calls"] for m in module_stats)
    total_ext_calls = sum(m["external_calls"] for m in module_stats)
    total_static_refs = sum(m["static_refs"] for m in module_stats)
    zero_call_mods = [m for m in module_stats if m["total_calls"] == 0 and m["hook_count"] > 0]

    rtti_by_name: Dict[str, dict] = {}
    for rc in rtti_classes:
        # Keep the entry with the highest total_slots if identical demangled names ever collide
        prev = rtti_by_name.get(rc["name"])
        if prev is None or rc["total_slots"] > prev["total_slots"]:
            rtti_by_name[rc["name"]] = rc

    # Count how many RTTI classes have >=1 hooked function in source/
    started_rtti = 0
    for rc in rtti_classes:
        if len(class_hooked.get(rc["name"], ())) > 0:
            started_rtti += 1

    # ------------------------------------------------------------------
    # 1. CHECKLIST_GAME_CLASSES.md
    # ------------------------------------------------------------------
    game_rtti = [
        rc
        for rc in rtti_classes
        if rc["name"].startswith(("C", "aud")) and not rc["name"].startswith("rage::")
    ]
    c_classes = sorted([r for r in game_rtti if r["name"].startswith("C") and not r["name"].startswith("CTask")], key=lambda x: x["name"].lower())
    ctask_classes = sorted([r for r in game_rtti if r["name"].startswith("CTask")], key=lambda x: x["name"].lower())
    aud_classes = sorted([r for r in game_rtti if r["name"].startswith("aud")], key=lambda x: x["name"].lower())

    # Static / non-RTTI Game classes present in source/ or known missing managers
    known_static_game = [
        ("CGame", "source/Game/Game.cpp", "Ana oyun başlatma, bölüm/episod döngüsü"),
        ("CWorld", "source/Game/World.cpp", "Dünya sektör taramaları, entity ekleme/çıkarma (CPhysicsWorld dahil)"),
        ("CTimer", "source/Game/Timer.cpp", "Kare zamanlayıcısı, TimeScale"),
        ("CClock", "source/Game/Clock.cpp", "Oyun saati ve gün sayacı"),
        ("CWeather", "source/Game/Weather.cpp", "Hava durumu geçişleri, yağmur/rüzgar/sis"),
        ("CCheat", "source/Game/Cheat.cpp", "Hile kodları ve hile aksiyonları"),
        ("CGeneral", "source/Game/General.cpp", "Açı/mesafe matematik yardımcıları (0 Hook::Call)"),
        ("CStreaming", "source/Game/Streaming.cpp", "Model/IMG streaming yükleyici"),
        ("CTxdStore", "source/Game/TxdStore.cpp", "Texture dictionary havuzu"),
        ("CModelInfo", "source/Game/ModelInfo.cpp", "Model bilgi dizisi & tipleri (alt sınıflar RTTI'da)"),
        ("CFileMgr", "source/Game/FileMgr.cpp", "Oyun dosya açma/okuma sarmalayıcıları"),
        ("CIplStore", "source/Game/IplStore.cpp", "Harita IPL yerleştirme havuzu"),
        ("CFont", "source/Game/Font.cpp", "HUD yazı çizimi (alt helper sınıfları RTTI'da)"),
        ("CRadar", "source/Game/Radar.cpp", "Mini-harita ve blip yönetimi"),
        ("CHud", "source/Game/Hud.cpp", "HUD elemanları ve yardım mesajları"),
        ("CLoadingScreens", "source/Game/LoadingScreens.cpp", "Yükleme ekranları"),
        ("CPad", "source/Game/Pad.cpp", "Klavye / gamepad girdi durumu"),
        ("CPickups", "source/Game/Pickups.cpp", "Silah / can / para pickup yöneticisi"),
        ("CTheZones", "source/Game/Zones.cpp", "Bölge/semt isimleri ve keşif durumu"),
        ("CGarages", "source/Game/Garages.cpp", "Garaj ve Pay'n'Spray mantığı"),
        ("CExplosion", "source/Game/Explosion.cpp", "Patlama oluşturma ve hasar yayılımı"),
        ("CStats", "source/Game/Stats.cpp", "Oyuncu istatistikleri"),
        ("CPlayerInfo", "source/Game/PlayerInfo.cpp", "Yerel/ağ oyuncu durumu"),
        ("CWanted", "source/Game/Wanted.cpp", "Aranma seviyesi ve polis yönlendirmesi"),
        ("CWeaponInfo", "source/Game/WeaponInfo.cpp", "Silah veri tablosu"),
        ("CCamera", "source/Game/Camera.cpp", "Ana kamera yöneticisi (CCam sınıfları RTTI'da)"),
        ("CPedIntelligence", "source/Game/PedIntelligence.cpp", "Ped görev & olay karar yöneticisi"),
        ("CPedData", "source/Game/PedData.cpp", "Ped kişilik/grup/animasyon verisi"),
        ("CPedMoveBlend", "source/Game/PedMoveBlend.cpp", "Ped hareket karışım denetleyicisi"),
        ("CPedAudio", "source/Game/PedAudio.cpp", "Ped konuşma ve ayak sesi yöneticisi"),
        ("CPedFormation", "source/Game/PedFormation.cpp", "Grup formasyon yöneticisi (alt sınıflar RTTI'da)"),
        ("CPedAttractor", "source/Game/PedAttractor.cpp", "Ped çekici noktaları (alt sınıflar RTTI'da)"),
        ("CFireManager / CFire", "source/Game/Fire.cpp", "Yangın simülasyonu (CFire RTTI kontrol edilmeli)"),
        ("CPools", "source/Core/Pool.cpp", "Entity/Task/Event havuz yöneticisi"),
        ("CPathFind", "(henüz yok)", "Araç & yaya navigasyon düğümleri (yol ağı)"),
        ("CCarGenerator / CTheCarGenerators", "(henüz yok)", "Park halindeki araç üreticileri"),
        ("CTheScripts", "(henüz yok)", "SCO script yöneticisi ve native kayıtları"),
        ("CPopulation", "(henüz yok)", "Trafik & yaya yoğunluk üretimi"),
        ("CRelationship", "(henüz yok)", "Ped grup ilişkileri / düşmanlık matrisi"),
        ("CShadows", "(henüz yok)", "Dinamik gölge projeksiyonu"),
        ("CStuntJumpManager", "(henüz yok)", "Stunt atlayış takibi"),
        ("CCamFollowVehicle / CCam* (kalan)", "source/Game/Cam.cpp", "Kamera mod alt sınıfları"),
    ]

    mod_by_file = {m["rel"]: m for m in module_stats}

    def render_rtti_rows(items: list) -> List[str]:
        rows = [
            "| Durum | Sınıf | Üst Sınıf | Vtable | Sanal Slot | Sınıfa Özgü Sanal | Hooklanan | Dosya |",
            "| :---: | --- | --- | --- | ---: | ---: | ---: | --- |",
        ]
        for rc in items:
            nm = rc["name"]
            hk_cnt = len(class_hooked.get(nm, ()))
            ida_info = ida_counts.get(nm)
            total_known = ida_info.get("total_funcs") if ida_info else None
            vt_str = f"`0x{rc['primary_vtable']:06X}`" if rc["primary_vtable"] else "*(yok)*"
            if rc["vtable_count"] > 1:
                vt_str += f" (+{rc['vtable_count'] - 1})"
            files = sorted(class_files.get(nm, ()))
            file_str = ", ".join(f"`{f}`" for f in files) if files else "—"
            if hk_cnt == 0:
                mark = "`[ ]`"
            elif total_known is not None and hk_cnt >= total_known:
                mark = "`[x]`"
            else:
                mark = "`[~]`"
            own_str = str(rc["own_virtuals"])
            if total_known is not None:
                own_str = f"{rc['own_virtuals']} / {total_known} top."
            rows.append(
                f"| {mark} | `{nm}` | `{rc['base'] or '—'}` | {vt_str} | {rc['total_slots']} | {own_str} | {hk_cnt} | {file_str} |"
            )
        return rows

    game_lines = [
        "# Game Classes Checklist (`C*`, `CTask*`, `aud*` & Static Managers)",
        "",
        f"> **Güncelleme:** `{today}` | Üretici: `tools/gen_roadmap.py` | Hedef: `GTAIV.exe 1.0.7.0` (x86)",
        "",
        "## Sayım Notu (Nasıl Okunmalı?)",
        "",
        "- **Vtable olan sınıflar (`RTTI`):** `Sanal Slot` sayısı `GTAIV.exe`'deki vtable boyutunu, `Sınıfa Özgü Sanal` ise üst sınıftan miras alınmayıp bu sınıfta yeni eklenen / override edilen sanal fonksiyon sayısını gösterir *(çift sayımı önler)*. `__purecall` (`0x00401210`) hariç tutulur.",
        "- **Non-virtual (statik / normal üye) fonksiyonlar:** `GTAIV.exe` PDB içermediği için non-virtual metod sayısı PE RTTI'da görünmez (ör. `CPed` 81 sanal slota sahipken `Ped.cpp`'de 159 fonksiyon hookludur çünkü non-virtual metodlar da dahildir). `tools/gen_roadmap.py --ida-json` verildiğinde toplam fonksiyon sayıları da otomatik eklenir.",
        "- **Durum işaretleri:** `[ ]` Başlanmadı · `[~]` Kısmen hooklandı (veya `Hook::Call` borcu var) · `[x]` Tamamlandı.",
        "",
        f"### Özet: **{len(c_classes)}** `C*` + **{len(ctask_classes)}** `CTask*` + **{len(aud_classes)}** `aud*` RTTI Sınıfı (`{len(game_rtti)}` toplam) + Statik/Non-RTTI Yöneticiler",
        "",
        "---",
        "",
        "## 1. Statik / Non-RTTI Game Yöneticileri",
        "",
        "| Durum | Sınıf / Modül | Dosya | Hooklanan | Kalan `Hook::Call` (İç / Dış) | Rolü |",
        "| :---: | --- | --- | ---: | --- | --- |",
    ]
    for cname, fpath, role in known_static_game:
        m = mod_by_file.get(fpath)
        if m:
            hk = m["hook_count"]
            calls_str = f"{m['total_calls']} ({m['internal_calls']} iç / {m['external_calls']} dış)"
            mark = "`[x]`" if m["total_calls"] == 0 and hk > 0 else "`[~]`"
            fdisp = f"`{fpath}`"
        else:
            hk = 0
            calls_str = "—"
            mark = "`[ ]`"
            fdisp = fpath
        game_lines.append(f"| {mark} | `{cname}` | {fdisp} | {hk} | {calls_str} | {role} |")

    game_lines += [
        "",
        "---",
        "",
        f"## 2. Game AI Task Sınıfları (`CTask*` — {len(ctask_classes)} sınıf)",
        "",
    ] + render_rtti_rows(ctask_classes) + [
        "",
        "---",
        "",
        f"## 3. Game Sınıfları (`C*` — {len(c_classes)} sınıf)",
        "",
    ] + render_rtti_rows(c_classes) + [
        "",
        "---",
        "",
        f"## 4. Game Audio Sınıfları (`aud*` — {len(aud_classes)} sınıf)",
        "",
    ] + render_rtti_rows(aud_classes)

    (out_dir / "CHECKLIST_GAME_CLASSES.md").write_text("\n".join(game_lines) + "\n", encoding="utf-8")

    # ------------------------------------------------------------------
    # 2. CHECKLIST_RAGE_CLASSES.md
    # ------------------------------------------------------------------
    rage_rtti = [
        rc
        for rc in rtti_classes
        if not (rc["name"].startswith(("C", "aud")) and not rc["name"].startswith("rage::"))
    ]
    grouped: Dict[str, list] = collections.defaultdict(list)
    for rc in rage_rtti:
        grouped[classify_rtti_domain(rc["name"])].append(rc)

    domain_order = [
        "Physics (`rage::ph*`)",
        "Graphics & Shaders (`rage::grc*` / `grm*` / `rmc*`)",
        "Audio Engine (`rage::aud*`)",
        "Animation & Creatures (`rage::cr*`)",
        "Script VM (`rage::scr*`)",
        "File System & Archives (`rage::fi*`)",
        "Networking & Live Core (`rage::net*` / `rl*`)",
        "RAGE Live Leaderboards & Filters (`rage::rlConcrete*`)",
        "Particles (`rage::ptx*` / `rmptfx*`)",
        "RAGE Core, Containers, Paging & Frag (`rage::sys/at/pg/frag/par/...`)",
        "RAGE Other (`rage::*`)",
        "NaturalMotion / Euphoria (`ART` / `NMutils`)",
        "Other / CRT / Callbacks",
    ]

    rage_lines = [
        "# RAGE Engine & Third-Party Classes Checklist (`rage::*`, `ART`, `NMutils`, Other)",
        "",
        f"> **Güncelleme:** `{today}` | Üretici: `tools/gen_roadmap.py` | Toplam: **{len(rage_rtti)}** RTTI sınıfı",
        "",
        "| Alt Sistem | Sınıf Sayısı | Başlanan | Toplam Sanal Slot | Sınıfa Özgü Sanal |",
        "| --- | ---: | ---: | ---: | ---: |",
    ]
    for dom in domain_order:
        items = grouped.get(dom, [])
        if not items:
            continue
        started = sum(1 for r in items if len(class_hooked.get(r["name"], ())) > 0)
        tot_slots = sum(r["total_slots"] for r in items)
        own_slots = sum(r["own_virtuals"] for r in items)
        rage_lines.append(f"| {dom} | {len(items)} | {started} | {tot_slots:,} | {own_slots:,} |")

    for dom in domain_order:
        items = sorted(grouped.get(dom, []), key=lambda x: x["name"].lower())
        if not items:
            continue
        rage_lines += ["", "---", "", f"## {dom} ({len(items)} sınıf)", ""]
        rage_lines += render_rtti_rows(items)

    (out_dir / "CHECKLIST_RAGE_CLASSES.md").write_text("\n".join(rage_lines) + "\n", encoding="utf-8")

    # ------------------------------------------------------------------
    # 3. ROADMAP.md (Master Checklist & Guidance)
    # ------------------------------------------------------------------
    top_internal = sorted(
        [m for m in module_stats if m["internal_calls"] > 0],
        key=lambda x: (-x["internal_calls"], x["rel"]),
    )[:15]

    roadmap_lines = [
        "# gta4-reversed Master Roadmap & Project Checklist",
        "",
        f"> **Oluşturulma / Güncelleme:** `{today}` · Üretici: `python tools/gen_roadmap.py` · Hedef Binary: `GTAIV.exe 1.0.7.0` (x86)",
        "",
        "Bu belge proje bitene kadar ana rehberdir. Her faz veya temizlik paketi sonrasında `python tools/gen_roadmap.py` çalıştırılarak otomatik güncellenebilir.",
        "",
        "## 1. Genel Proje Metrikleri (Canlı Durum)",
        "",
        "| Metrik | Mevcut | Toplam Hedef | Oran / Not |",
        "| --- | ---: | ---: | --- |",
        f"| **Hooklanan Benzersiz Fonksiyon** | `{total_unique_hooks:,}` | `{TOTAL_IDA_FUNCS:,}` | **`{pct_funcs:.2f}%`** (`{total_mod_hooks:,}` modül kaydı) |",
        f"| **GTAIV.exe Benzersiz Sanal Fonksiyonlar** | *(takip ediliyor)* | `{unique_vfuncs:,}` | `{total_vtables:,}` vtable içerisinden (`__purecall` hariç) |",
        f"| **RTTI Sınıfları (PE/IDA)** | `{started_rtti:,}` başlandı | `{len(rtti_classes):,}` | [Game Checklist](CHECKLIST_GAME_CLASSES.md) + [RAGE Checklist](CHECKLIST_RAGE_CLASSES.md) |",
        f"| **Kalan `Hook::Call` (İç — Zaten Hooklu Hedef)** | `{total_int_calls:,}` | `0` | Hemen C++ çağrısına çevrilebilecek sıfır-risk borç |",
        f"| **Kalan `Hook::Call` (Dış — Henüz Hooksuz Hedef)** | `{total_ext_calls:,}` | `0` | Yeni Game/RAGE fonksiyonları açıldıkça eriyecek |",
        f"| **Kalan `Core::StaticRef<...>`** | `{total_static_refs:,}` | `0` *(standalone için)* | `GTAIV.exe` bellek adreslerine bağlı global referanslar |",
        f"| **`0 Hook::Call` Modül Sayısı** | `{len(zero_call_mods)}` | `{len(module_stats)}` | Şu anki fonksiyonlarında `Hook::Call` kalmayan `.cpp` dosyaları |",
        "",
        "---",
        "",
        "## 2. Proje Bitiş Yol Haritası (Faz 0 → Faz 6)",
        "",
        "### Faz 0 — İç Borç Temizliği & Kalite Altyapısı (Şu Anki Öncelik)",
        "- [x] Release build + QuickCheck parity doğrulama sistemi + ImGui DebugMenu",
        "- [x] `CTask*` ailesinin (`331` sınıf) çekirdek hook kurulumu",
        f"- [ ] **İç `Hook::Call` temizliği (`{total_int_calls:,}` çağrı):** Zaten repoda hooklanmış fonksiyonlara giden `Call`/`CallMethod(0x...)` satırlarını doğrudan C++ çağrılarına çevir",
        "- [ ] **Ham offset temizliği (`CPed`, `CVehicle`, `CPedIntelligence`, `CEntity`):** `*(self + 0x...)` aritmetiğini gerçek struct üyelerine çevir (`VALIDATE_OFFSET` / `VALIDATE_SIZE` ile kilitle)",
        "- [ ] **Devre dışı / problemli hookların onarımı:** `PedMoveBlend::ProcessMovement` (`0xA3A200`) gibi askıdaki fonksiyonları QuickCheck/oyun testi ile geri aç",
        "",
        "### Faz 1 — Çekirdek Game Temeli (`Game` Altyapısı, `0 Hook::Call` Hedefi)",
        "- [ ] `source/Core/Pool.cpp`, `Matrix.cpp`, `Vector.cpp`, `Hook.cpp`, `Log.cpp` tam kapsama",
        "- [ ] `CEntity`, `CDynamicEntity`, `CPhysical`, `CBuilding`, `CDummyObject`, `CObject` (tüm vtable slotları + non-virtuals)",
        "- [ ] `CModelInfo` (tüm alt sınıflar: `CBaseModelInfo`, `CVehicleModelInfo`, `CPedModelInfo`, `CTimeModelInfo`, `CWeaponModelInfo`)",
        "- [ ] `CStreaming`, `CTxdStore`, `CIplStore`, `CFileMgr`, `CGame`, `CWorld`",
        "- [ ] `CTimer`, `CClock`, `CWeather`, `CGeneral`, `CCheat`, `CStats`, `CPad` (`0 Hook::Call` hedefi)",
        "",
        "### Faz 2 — Araçlar, Pedler, AI & Oynanış Yöneticileri",
        "- [ ] `CVehicle`, `CAutomobile`, `CBike`, `CBoat`, `CHeli`, `CPlane`, `CTrain` (vtable + fizik/kontrol metodları)",
        "- [ ] `CPed`, `CPlayerInfo`, `CWanted`, `CPedIntelligence`, `CPedData`, `CPedMoveBlend`, `CPedAudio`, `CIkManager`",
        "- [ ] `CTask*` (`331` sınıf), `CEvent*` (`Events.cpp`, `EventsAI.cpp`, `EventHandler.cpp`), `CWeaponInfo`, `CPickups`, `CExplosion`, `CFire`",
        "- [ ] Eksik dünya yöneticileri: `CPathFind`, `CCarGenerator`, `CPopulation`, `CRelationship`, `CStuntJumpManager`",
        "- [ ] Script motoru köprüsü: `CTheScripts` + `rage::scrThread`",
        "",
        "### Faz 3 — RAGE Çekirdek, Dosya Sistemi & Fizik (`rage::*` Temeli)",
        "- [ ] `rage::fiStream`, `rage::fiDevice*`, `rage::fiPackfile` (RPF arşiv & dosya I/O)",
        "- [ ] `rage::sysMemAllocator`, `rage::atArray`, `rage::pgBase`, `rage::pgDictionary`",
        "- [ ] `rage::phBound*`, `rage::phArchetype*`, `rage::phInst*`, `rage::phCollider`, `rage::phArticulatedCollider`, `rage::phConstraint*`, `rage::phLevelNew`, `rage::phSimulator`",
        "- [ ] `rage::fragType`, `rage::fragInst`, `rage::fragCacheEntry` (araç/obje parçalanma fiziği)",
        "",
        "### Faz 4 — RAGE Animasyon, Ses & Partikül Sistemleri",
        "- [ ] `rage::crSkeleton*`, `rage::crClip*`, `rage::crAnimation*`, `ART::*` / `NMutils::*` (Euphoria ragdoll)",
        "- [ ] `rage::aud*` & `aud*` (`27` üst seviye ses sınıfı, radyo, konuşma, SFX karıştırıcı)",
        "- [ ] `rage::ptx*` / `rmptfx*` (partikül efektleri)",
        "",
        "### Faz 5 — RAGE Grafik Motoru (`grc*` / `grm*` / `rmc*`) & Render",
        "- [ ] `rage::grcDevice`, `rage::grcTexture*`, `rage::grcViewport`, `rage::grcEffect` / shader sistemi",
        "- [ ] `rage::grmModel`, `rage::grmGeometry`, `rage::rmcDrawable`, `CViewport*`, `CCam*`, `CCamera`",
        "- [ ] D3D9 render döngüsü ve gölge/ışık/post-FX pipeline'ı",
        "",
        "### Faz 6 — Ağ, Multiplayer & Bağımsız Derleme Hazırlığı",
        "- [ ] `rage::net*` / `rage::rl*` / `CNetObj*` ağ senkronizasyonu",
        "- [ ] Tüm `Game` ve `Rage` modüllerinde `0 Hook::Call` doğrulanması",
        "- [ ] `Core::StaticRef` adreslerinin gerçek C++ global nesnelere taşınması (`GTAIV.exe` bellek bağımlılığının kaldırılması)",
        "",
        "---",
        "",
        "## 3. Alt Envanter Dosyaları (Tüm 4,019 Sınıf)",
        "",
        "- **[CHECKLIST_GAME_CLASSES.md](CHECKLIST_GAME_CLASSES.md)** — Tüm `C*` (`701`), `CTask*` (`331`), `aud*` (`27`) RTTI sınıfları + Statik/Non-RTTI yöneticiler",
        "- **[CHECKLIST_RAGE_CLASSES.md](CHECKLIST_RAGE_CLASSES.md)** — Tüm `rage::*` (`2,753`) ve `ART`/`NMutils`/Diğer (`207`) RTTI sınıfları",
        "",
        "---",
        "",
        "## 4. İlk Temizlenecek Modüller (En Yüksek İç `Hook::Call` Borcu — Sıfır Risk)",
        "",
        "Bu dosyalar zaten C++ olarak hooklanmış fonksiyonları hâlâ adresle (`0x...`) çağırıyor; IDA gerekmeden doğrudan temizlenebilir:",
        "",
        "| Modül | İç `Hook::Call` (Zaten Hooklu) | Dış `Hook::Call` | Hooklanan |",
        "| --- | ---: | ---: | ---: |",
    ]
    for m in top_internal:
        roadmap_lines.append(
            f"| `{m['rel']}` | **{m['internal_calls']}** | {m['external_calls']} | {m['hook_count']} |"
        )

    roadmap_lines += [
        "",
        "---",
        "",
        f"## 5. Mevcut {len(module_stats)} Modül Tamamlama Takibi",
        "",
        "| Durum | Modül | Ana Sınıf | Hooklanan | Vtable Slot | İç Call | Dış Call | `StaticRef` |",
        "| :---: | --- | --- | ---: | ---: | ---: | ---: | ---: |",
    ]
    for m in module_stats:
        cls = m["default_cls"]
        rc = rtti_by_name.get(cls)
        vt_str = str(rc["primary_slots"]) if rc and rc["primary_slots"] > 0 else "—"
        if m["hook_count"] == 0 and m["total_calls"] == 0:
            mark = "`[ ]`"
        elif m["total_calls"] == 0:
            mark = "`[x]`"
        else:
            mark = "`[~]`"
        cls_disp = f"`{cls}`" if cls else "—"
        roadmap_lines.append(
            f"| {mark} | `{m['rel']}` | {cls_disp} | {m['hook_count']} | {vt_str} | {m['internal_calls']} | {m['external_calls']} | {m['static_refs']} |"
        )

    (out_dir / "ROADMAP.md").write_text("\n".join(roadmap_lines) + "\n", encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description="Generate ROADMAP.md and class checklists from GTAIV.exe + source/")
    ap.add_argument("--repo", default=str(Path(__file__).resolve().parent.parent), help="Repository root path")
    ap.add_argument("--exe", default=DEFAULT_EXE, help="Path to GTAIV.exe (1.0.7.0 x86)")
    ap.add_argument("--ida-json", default=None, help="Optional JSON file mapping class name -> {total_funcs, non_virtual}")
    args = ap.parse_args()

    repo = Path(args.repo)
    exe_path = Path(args.exe)
    if not exe_path.exists():
        raise SystemExit(f"GTAIV.exe not found: {exe_path}")

    ida_counts: Dict[str, dict] = {}
    if args.ida_json:
        ida_counts = json.loads(Path(args.ida_json).read_text(encoding="utf-8"))

    rtti_classes, total_vtables, unique_vfuncs = parse_pe_rtti(exe_path)
    module_stats, all_hooked_addrs, class_hooked, class_files, validated_sizes = scan_sources(repo / "source")

    write_roadmap_files(
        out_dir=repo,
        exe_path=exe_path,
        rtti_classes=rtti_classes,
        total_vtables=total_vtables,
        unique_vfuncs=unique_vfuncs,
        module_stats=module_stats,
        all_hooked_addrs=all_hooked_addrs,
        class_hooked=class_hooked,
        class_files=class_files,
        validated_sizes=validated_sizes,
        ida_counts=ida_counts,
    )

    print(
        f"Generated ROADMAP.md, CHECKLIST_GAME_CLASSES.md, CHECKLIST_RAGE_CLASSES.md | "
        f"RTTI classes={len(rtti_classes)}, vtables={total_vtables}, unique_vfuncs={unique_vfuncs}, "
        f"modules={len(module_stats)}, unique_hooked={len(all_hooked_addrs)}"
    )


if __name__ == "__main__":
    main()
