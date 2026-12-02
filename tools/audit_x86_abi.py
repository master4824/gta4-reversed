#!/usr/bin/env python3
"""Static x86 ABI, hook-overlap, retn-size & GetTaskType auditor against GTAIV.exe (1.0.7.0 x86)."""

import pathlib
import re
import struct
import sys

GTAIV_EXE = pathlib.Path(r"C:\Fitgirl Grand Theft Auto IV\Grand Theft Auto IV - The Complete Edition\GTAIV.exe")
REPO_ROOT = pathlib.Path(r"C:\Users\Kayra\Downloads\gta4-reversed-main")


def load_pe_sections(exe_path: pathlib.Path):
    data = exe_path.read_bytes()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    if data[e_lfanew:e_lfanew + 4] != b"PE\x00\x00":
        raise RuntimeError("Invalid PE header")
    num_sec = struct.unpack_from("<H", data, e_lfanew + 6)[0]
    opt_size = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt_off = e_lfanew + 24
    image_base = struct.unpack_from("<I", data, opt_off + 28)[0]
    sec_off = opt_off + opt_size
    sections = []
    for i in range(num_sec):
        off = sec_off + i * 40
        vsize, va, rsize, roff = struct.unpack_from("<4I", data, off + 8)
        sections.append((image_base + va, image_base + va + max(vsize, rsize), roff, rsize))
    return data, sections


def va_to_offset(va: int, sections):
    for start, end, roff, rsize in sections:
        if start <= va < end:
            off = roff + (va - start)
            if off < roff + rsize:
                return off
    return None


def inspect_prologue(data: bytes, off: int):
    """Inspect first 24 bytes of function for ECX/LTCG register reads before writes."""
    b = data[off:off + 24]
    reads_ecx = False
    ecx_patterns = [
        b"\x8b\xf1", b"\x8b\xf9", b"\x8b\xd9", b"\x8b\xe9",
        b"\xc7\x01", b"\x8b\x41", b"\x8b\x49", b"\x8b\x51", b"\x8b\x59",
        b"\x8a\x41", b"\x80\x79", b"\x83\x79", b"\xf6\x41", b"\x39\x09",
    ]
    for pat in ecx_patterns:
        idx = b.find(pat)
        if 0 <= idx <= 12:
            reads_ecx = True
            break
    if not reads_ecx and (b.startswith(b"\x55\x8b\xec\x51") or b.startswith(b"\x55\x8b\xec\x83\xe4\xf0\x51")):
        reads_ecx = True
    if b.startswith(b"\xe9"):
        rel = struct.unpack_from("<i", b, 1)[0]
        return "jmp_thunk", rel
    return ("thiscall_like" if reads_ecx else "no_obvious_ecx"), b[:12].hex()


def load_bundle_retn_map():
    retn_map = {}
    bundle = REPO_ROOT / "old_bundles/tasks_mega_bundle.txt"
    if not bundle.exists():
        bundle = REPO_ROOT / "tasks_mega_bundle.txt"
    if bundle.exists():
        txt = bundle.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"(0x[0-9A-Fa-f]{8}):(r[0-9A-Fa-f]+|\?)\((\d+)\)", txt):
            va = int(m.group(1), 16)
            r = m.group(2)
            retn_map[va] = 0 if r == "r0" else (-1 if r == "?" else int(r[1:], 16))
    asm_dir = REPO_ROOT / "bundles_ctask_asm"
    if asm_dir.exists():
        for bp in sorted(asm_dir.glob("*.txt")):
            if "answer" in bp.name:
                continue
            txt = bp.read_text(encoding="utf-8", errors="replace")
            for m in re.finditer(r"(0x[0-9A-Fa-f]{8})\s*\|\s*retn\s+(0x[0-9A-Fa-f]+|\?)", txt):
                va = int(m.group(1), 16)
                r = m.group(2)
                retn_map[va] = -1 if r == "?" else int(r, 16)
    return retn_map


def load_task_enums():
    tt = REPO_ROOT / "source/Game/TaskTypes.h"
    if not tt.exists():
        return {}
    return {m.group(1): int(m.group(2)) for m in re.finditer(r"(TASK_[A-Z0-9_]+)\s*=\s*(\d+)", tt.read_text(encoding="utf-8"))}


def count_top_level_args(args_s: str) -> int:
    depth = 0
    args, cur = [], []
    for ch in args_s:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        if ch == "," and depth == 0:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(ch)
    if "".join(cur).strip():
        args.append("".join(cur).strip())
    return len(args)


def main():
    if not GTAIV_EXE.exists():
        print(f"Missing {GTAIV_EXE}")
        return 1
    data, sections = load_pe_sections(GTAIV_EXE)
    retn_map = load_bundle_retn_map()
    enums = load_task_enums()

    files = [REPO_ROOT / "source/Game/TaskTypes.h"] + sorted((REPO_ROOT / "source/Game").glob("Tasks*.cpp"))

    findings = []
    installed = {}
    called = []
    checked_calls = 0
    checked_hooks = 0
    checked_types = 0

    for p in files:
        txt = p.read_text(encoding="utf-8")

        # 1. Check Call / CallMethod / CallStdcall sites
        for m in re.finditer(
            r"(?:Core::Hook::)?(Call|CallMethod|CallStdcall)<([^>]+)>\s*\(\s*(0x[0-9A-Fa-f]+)\s*(?:,([^;]*?))?\)\s*(?:;|[,\)]|\n|\r|\?|:|&|\|)",
            txt,
        ):
            kind, va = m.group(1), int(m.group(3), 16)
            ln = txt[:m.start()].count("\n") + 1
            called.append((va, f"{p.name}:{ln}"))
            off = va_to_offset(va, sections)
            if off is None:
                findings.append(f"[BAD_ADDR] {p.name}:{ln} {kind}(0x{va:08X}) not in PE!")
                continue
            checked_calls += 1
            tag, info = inspect_prologue(data, off)
            if kind in ("Call", "CallStdcall") and tag == "thiscall_like":
                findings.append(f"[ECX_BUG!] {p.name}:{ln} uses {kind}(0x{va:08X}) but prologue reads ECX! bytes={info}")

        # 2. Check Core::Hook::Install hooks (retn N & GetTaskType IDs)
        for m in re.finditer(r"(?:Core::Hook::)?Install\s*\(\s*(0x[0-9A-Fa-f]+)\s*,\s*&([A-Za-z0-9_:]+)", txt):
            va = int(m.group(1), 16)
            fn = m.group(2)
            ln = txt[:m.start()].count("\n") + 1
            if va in installed:
                findings.append(f"[DUP_HOOK] {p.name}:{ln} 0x{va:08X} {fn} already installed at {installed[va]}")
            installed[va] = f"{p.name}:{ln}"
            checked_hooks += 1

            r = retn_map.get(va)
            if r is not None and r != -1:
                n_stack = None
                if "::" in fn:
                    fm = re.search(re.escape(fn) + r"\s*\(([^)]*)\)", txt)
                    if fm:
                        a_s = fm.group(1).strip()
                        n_stack = 0 if (not a_s or a_s == "void") else len([x for x in a_s.split(",") if x.strip()])
                else:
                    fm = re.search(r"(__cdecl|__fastcall|__stdcall)\s+" + re.escape(fn) + r"\s*\(([^)]*)\)", txt)
                    if fm:
                        cc, a_s = fm.group(1), fm.group(2).strip()
                        argc = 0 if (not a_s or a_s == "void") else len([x for x in a_s.split(",") if x.strip()])
                        n_stack = 0 if cc == "__cdecl" else (max(0, argc - 2) if cc == "__fastcall" else argc)
                if n_stack is not None and r != n_stack * 4:
                    findings.append(f"[RETN_MISMATCH] {p.name}:{ln} 0x{va:08X} {fn} expected_retn=0x{n_stack*4:X} actual=0x{r:X}")

            if "GetTaskType" in fn:
                off = va_to_offset(va, sections)
                if off is not None:
                    b = data[off:off + 10]
                    exe_val = struct.unpack_from("<I", b, 1)[0] if (b[0] == 0xB8 and b[5] == 0xC3) else (0 if b[:3] == b"\x33\xc0\xc3" else None)
                    if exe_val is not None:
                        fm = re.search(re.escape(fn) + r"\s*\([^)]*\)[^{]*\{([^}]*)\}", txt, re.S)
                        rm = re.search(r"return\s+(TASK_[A-Z0-9_]+)", fm.group(1)) if fm else None
                        if rm and enums.get(rm.group(1)) != exe_val:
                            findings.append(f"[WRONG_TASK_ID] {p.name}:{ln} 0x{va:08X} {fn}: {rm.group(1)}!={exe_val}")
                        checked_types += 1

    for va, loc in called:
        if va in installed:
            findings.append(f"[HOOK_CALL_OVERLAP] {loc} calls hooked 0x{va:08X} ({installed[va]})")

    print(f"Audited {checked_calls} calls, {checked_hooks} hooks, {checked_types} GetTaskType IDs (retn_map={len(retn_map)}).")
    print(f"Findings: {len(findings)}")
    for f in findings:
        print(" ", f)
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
