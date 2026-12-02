#!/usr/bin/env python3
"""Static x86 ABI & stack-cleanup auditor against GTAIV.exe (1.0.7.0 x86)."""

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
    # Common __thiscall prologues:
    # 8B F1 (mov esi, ecx), 8B F9 (mov edi, ecx), 8B D9 (mov ebx, ecx), 8B E9 (mov ebp, ecx)
    # 56 8B F1, 57 8B F9, 55 8B EC ... 8B F1, C7 01 (mov [ecx], ...), 8B 41 / 8B 49 / 8B 51 / 8A 41 / 80 79 / 83 79 / F6 41
    # 55 8B EC 83 E4 F0 51 (push ecx)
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
    # Also check `push ecx` (0x51) right after `push ebp; mov ebp, esp` or `and esp, -16`
    if not reads_ecx and (b.startswith(b"\x55\x8b\xec\x51") or b.startswith(b"\x55\x8b\xec\x83\xe4\xf0\x51")):
        reads_ecx = True
    # Check `jmp rel32` thunk (E9 xx xx xx xx)
    if b.startswith(b"\xe9"):
        rel = struct.unpack_from("<i", b, 1)[0]
        return "jmp_thunk", rel
    return ("thiscall_like" if reads_ecx else "no_obvious_ecx"), b[:12].hex()


def main():
    if not GTAIV_EXE.exists():
        print(f"Missing {GTAIV_EXE}")
        return 1
    data, sections = load_pe_sections(GTAIV_EXE)

    files = [
        REPO_ROOT / "source/Game/TaskTypes.h",
        REPO_ROOT / "source/Game/TasksSimple.cpp",
        REPO_ROOT / "source/Game/TasksMove.cpp",
        REPO_ROOT / "source/Game/TasksVehicle.cpp",
        REPO_ROOT / "source/Game/TasksCombat.cpp",
        REPO_ROOT / "source/Game/TasksComplex.cpp",
    ]

    findings = []
    checked = 0
    for p in files:
        txt = p.read_text(encoding="utf-8")
        for m in re.finditer(r'Core::Hook::(Call|CallMethod|CallStdcall)<[^>]+>\s*\(\s*(0x[0-9A-Fa-f]+)', txt):
            kind = m.group(1)
            va = int(m.group(2), 16)
            ln = txt[:m.start()].count("\n") + 1
            off = va_to_offset(va, sections)
            if off is None:
                findings.append(f"[BAD_ADDR] {p.name}:{ln} {kind}(0x{va:08X}) not in PE!")
                continue
            checked += 1
            tag, info = inspect_prologue(data, off)
            if kind == "Call" and tag == "thiscall_like":
                findings.append(f"[ECX_BUG!] {p.name}:{ln} uses Call(0x{va:08X}) but prologue reads ECX! bytes={info}")
            elif kind == "CallStdcall" and tag == "thiscall_like":
                findings.append(f"[ECX_BUG!] {p.name}:{ln} uses CallStdcall(0x{va:08X}) but prologue reads ECX! bytes={info}")

    print(f"Audited {checked} Call/CallMethod/CallStdcall sites against GTAIV.exe x86 machine code.")
    print(f"Findings: {len(findings)}")
    for f in findings:
        print(" ", f)
    return 0


if __name__ == "__main__":
    sys.exit(main())
