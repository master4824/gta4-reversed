## Summary
<!-- Briefly describe which module(s) were implemented, expanded, or cleaned up. -->

## Type of Change
- [ ] New class / hook implementation (`GTAIV.exe 1.0.7.0`)
- [ ] `Hook::Call` / `FieldAt` cleanup (towards Pure C++)
- [ ] Struct / offset documentation (`VALIDATE_SIZE` / `VALIDATE_OFFSET`)
- [ ] Bug / crash fix

## Verification Checklist
- [ ] Verified all `1.0.7.0` addresses, calling conventions (`__thiscall` / `__stdcall` / `__cdecl` / `__fastcall`), and `retn` sizes against `GTAIV.exe`
- [ ] Added/preserved `VALIDATE_SIZE` / `VALIDATE_OFFSET` checks for typed struct members
- [ ] Ran `python tools/audit_x86_abi.py` on modified `.cpp` files (0 new ABI/duplicate-hook errors)
- [ ] Built Release x86 (`gta4_reversed.asi`) cleanly with `/W4`
- [ ] Tested in-game with `GTAIV.exe 1.0.7.0` and checked `gta4_reversed.log` for crashes/VEH errors
- [ ] Updated `README.md` module counts if hook or `Hook::Call` totals changed
