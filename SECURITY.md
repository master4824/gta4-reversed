# Security Policy

## Scope

This policy covers memory-safety, crash, hook trampoline, and build/audit tooling issues in the `gta4-reversed` repository:
- Runtime ASI plugin (`source/Core/`, `source/Game/`, `source/Rage/`, `source/Tools/`, `source/dllmain.cpp`)
- Static/runtime verification scripts (`tools/`)

> **Note:** This repository contains **no copyrighted game binaries or assets**. It builds an open-source C++20 runtime ASI plugin (`gta4_reversed.asi`) intended solely for use with a legitimate copy of Grand Theft Auto IV (`1.0.7.0` x86).

## Reporting a Vulnerability or Crash

- **Sensitive security or memory-safety vulnerabilities:** Please use [GitHub Private Vulnerability Reporting / Security Advisories](https://github.com/master4824/gta4-reversed/security/advisories/new) so we can investigate before public disclosure.
- **Non-sensitive game crashes, physics/AI regressions, or x86 ABI bugs:** Please open a standard [Bug / Crash Report issue](https://github.com/master4824/gta4-reversed/issues/new/choose) and include the relevant tail of `gta4_reversed.log` and `gta4_reversed_raw_crash.txt` (do not upload proprietary game files).
