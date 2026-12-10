# RaceMenu b7 CTD follow-up — 0.3.2

The supplied 0.3.1 log confirms all six original repairs were applied on Skyrim 1.7.104, before a new crash.
The new stack contains skee64.dll+0x2AE5F5, the return address after an indirect call in the local FacegenTint vector-deleting destructor.

Static disassembly of the confirmed b7 DLL:

    RVA 0x2AE5EF: FF 15 <disp32>    call qword ptr [skee64.dll + 0]
    RVA 0x2AE5F5:                  test dil, 1

The first eight bytes at skee64.dll+0 are 0x0000000300905A4D.
The new exception is an execute violation at exactly 0x0000000300905A4D.
This is direct binary evidence for the second invalid call site. It was omitted from the six-slot workaround in 0.3.1.
The caller at RVA 0x2AE1E8 calls the material destructor with flags=0, then at 0x2AE1ED separately frees the temporary material.

0.3.2 additionally replaces local RGBTint vtable slot 0 with the engine RGBTint deleting destructor from the same native vtable as the first six donors. The original delete flags are forwarded by the unchanged virtual call. The separate caller-side free remains unchanged.
The repair list is now 0, 1, 2, 4, 6, C, D. Installation and rollback use each slot's own expected original pointer; slot 0 originally points to skee64.dll+0x2AE5E0, unlike the six zero-RVA entries.
The original 14-entry fingerprint and 1.7.99/1.7.104 restriction remain in force.

The remaining slots 3/5/7/8/9/A/B were disassembled. They delegate to the base material's native vtable via AE ID 254737, or return the constant lighting material type. No equivalent PE-header indirect call appears in those wrappers. Engine-side behavior behind them is untested.

Validation:
- Build and DLL load/export/metadata/23-runtime Query checks PASS.
- Real binary fixture check: all 14 original entries, destructor instruction target, crash/header identity PASS.
- Existing rendering helpers/thunks and install() remain unchanged from 0.3.0.
- 0.3.1 user log confirms runtime native donor RVAs for slots 1/2/4/6/C/D were within SkyrimSE.exe.
- 0.3.2 slot 0 replacement and CTD resolution have NOT been run in game here.

Original b7 identification and first-crash analysis are retained in RaceMenu_b7_CTD_analysis.md as historical context. Its six-slot solution is superseded by this revision.
