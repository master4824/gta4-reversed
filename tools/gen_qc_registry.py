import argparse
import glob
import os
import re

SKIP_CLASSES = {
    "CStreaming", "CTxdStore", "CGame", "CFont", "CRadar", "CFileMgr",
    "rage::fiStream", "CIplStore", "CModelInfo", "CPad", "CPickups",
    "CTheZones", "CExplosion", "CGarages", "CLoadingScreens", "CCam",
    "CCamera", "CPlayerInfo", "CWanted", "CDummyObject", "CTimer",
    "CClock", "CWeather", "CCheat", "CStats", "CGeneral", "CPoolBase",
    "CWeaponInfo", "CVector", "CMatrix", "CPedData", "CPedIntelligence",
    "CPedMoveBlend", "CPedAudio", "rage::phBound", "rage::phBoundComposite",
    "rage::phBoundGeometry", "rage::phBoundBVH", "phArchetype", "rage::phInst",
    "phInstGta", "rage::phConstraint", "rage::phLevelNew", "rage::phSimulator",
    "CWorld",
}

CLASS_TO_POOL = {
    "rage::phCollider": "QC_POOL_COLLIDER",
    "rage::phArticulatedCollider": "QC_POOL_ART_COLLIDER",
    "CPhysicsWorld": "QC_POOL_INST",
    "CAutomobile": "QC_POOL_AUTO",
    "CVehicle": "QC_POOL_AUTO",
    "CPhysical": "QC_POOL_AUTO",
    "CDynamicEntity": "QC_POOL_AUTO",
    "CEntity": "QC_POOL_AUTO",
    "CPed": "QC_POOL_PED",
    "CObject": "QC_POOL_OBJECT",
    "CBuilding": "QC_POOL_BUILDING",
}

SKIP_METHOD_SUBSTRS = (
    "Ctor", "Dtor", "DeletingDtor", "Init", "Convert", "BlowUp",
    "CreateNetwork", "DetachFromDummy", "SetModelIndex", "PreRender",
    "Render", "ProcessLights", "Shutdown", "Alloc", "Free", "Load",
    "Save", "Release", "Destroy", "Add", "Remove", "Register", "Delete",
    "InjectHooks", "UpdatePhysicsInsts", "FixupInstance",
    "ProcessControl", "ProcessVehicleControl", "ProcessPhysics",
    "ProcessSpecialSystems", "ProcessAirControlAndRollover", "UpdateCarAI",
    "PlaceOnRoadProperly", "ProcessWheelProbes", "ProcessBlockedCarDialogue",
    "Cleanup", "CleanUp", "Prune", "ResolveReferences", "Create", "Replace",
    "WorldSectors", "SetPhysicsInst", "SetModel", "DrawHandler", "Audio",
    "Ptfx", "VtblStub", "Anim", "Skeleton", "Frag", "Network", "Attach",
    "Detach", "Teleport", "Warp",
)

def find_class_for_file(text):
    m = re.search(r'void\s+((?:\w+::)?\w+)::InjectHooks\s*\(\s*\)', text)
    if m:
        return m.group(1)
    return None

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    entries = []
    seen = set()

    for path in sorted(glob.glob(os.path.join(args.src, "**", "*.cpp"), recursive=True)):
        with open(path, encoding="utf-8", errors="ignore") as f:
            text = f.read()
        if "InjectHooks" not in text:
            continue

        # Extract InjectHooks body
        m_inj = re.search(r'void\s+((?:\w+::)?\w+)::InjectHooks\s*\(\s*\)\s*\{([\s\S]*?)\n\s*\}', text)
        if not m_inj:
            continue
        default_cls = m_inj.group(1)
        body = m_inj.group(2)

        # Match Core::Hook::Install(0xADDR, &Cls::Method) or INSTALL_LTCG_HOOK(0xADDR, ADDR, &Cls::Method, ...)
        for hm in re.finditer(
            r'(?:Core::Hook::Install|INSTALL_LTCG_HOOK)\s*\(\s*0x([0-9A-Fa-f]+)\s*,\s*(?:[0-9A-Fa-f]+\s*,\s*)?&((?:\w+::)?\w+)::(\w+)',
            body
        ):
            addr = int(hm.group(1), 16)
            cls = hm.group(2)
            method = hm.group(3)
            # Normalize rage:: prefix if needed
            if cls in ("phCollider", "phArticulatedCollider", "phBound", "phBoundComposite",
                       "phBoundGeometry", "phBoundBVH", "phInst", "phConstraint", "phLevelNew",
                       "phSimulator", "fiStream") and not cls.startswith("rage::"):
                cls = "rage::" + cls

            key = (addr, cls, method)
            if key in seen:
                continue
            seen.add(key)

            if cls in SKIP_CLASSES or cls not in CLASS_TO_POOL:
                entries.append((cls, method, addr, "QC_POOL_SKIP", "TIER_D_UNSUPPORTED_CLASS"))
                continue

            if any(sub in method for sub in SKIP_METHOD_SUBSTRS):
                entries.append((cls, method, addr, "QC_POOL_SKIP", "TIER_D_LIFECYCLE_OR_GLOBAL"))
                continue

            # Check if static method in header/cpp
            is_static = bool(re.search(r'\bstatic\b[^\n;]*\b' + re.escape(method) + r'\s*\(', text))
            if is_static:
                entries.append((cls, method, addr, "QC_POOL_SKIP", "TIER_D_STATIC"))
                continue

            pool_kind = CLASS_TO_POOL[cls]
            readonly_prefixes = ("Get", "Is", "Has", "Can", "Should", "Calc", "Check", "Compute", "Find", "Query", "Test")
            if pool_kind not in ("QC_POOL_COLLIDER", "QC_POOL_ART_COLLIDER") and not method.startswith(readonly_prefixes):
                entries.append((cls, method, addr, "QC_POOL_SKIP", "TIER_B_NEEDS_DEEP_CLONE"))
                continue

            entries.append((cls, method, addr, pool_kind, "TIER_AUTO"))

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as out:
        out.write("// Auto-generated by tools/gen_qc_registry.py - DO NOT EDIT\n")
        auto_cnt = 0
        skip_cnt = 0
        for cls, method, addr, pool, tier in entries:
            if tier == "TIER_AUTO":
                auto_cnt += 1
                out.write(f'QC_REG_AUTO({cls}, {method}, 0x{addr:06X}, {pool})\n')
            else:
                skip_cnt += 1
                out.write(f'QC_REG_SKIP("{cls}::{method}", 0x{addr:06X}, "{tier}")\n')
    print(f"Generated {args.out}: {auto_cnt} AUTO, {skip_cnt} SKIP (total {len(entries)})")

if __name__ == "__main__":
    main()
