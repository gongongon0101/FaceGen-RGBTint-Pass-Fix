# RaceMenu 0.5.0.0 b7 — RGBTint material vtable investigation

## Identified binary

Archive: RaceMenu Anniversary Edition v0-5-0-0-b7 - Release.7z
skee64.dll SHA256: 35cd7d6e62a878aa86e600e7db80e5e1ce45b584ea2c93398486fbe97fbbc27c
PE TimeDateStamp: 0x6AE156A2
SizeOfImage: 0x7DC000
Preferred image base: 0x180000000

The user confirmed this release was in use. No full runtime memory dump or runtime DLL hash was supplied.

## Crash evidence (Skyrim 1.7.104)

The process attempted to execute 0x7FFF04ED0000, exactly the reported skee64.dll module base.
RAX pointed at skee64.dll+0x654D50, identified as the local RE::BSLightingShaderMaterialFacegenTint vftable.
RCX and R14 pointed at the tinted material instance.
The stack passed through SetShaderProperty at skee64.dll+0x2AE1D5, the return address immediately following its SetMaterial call.
The FaceGen fix logged ACTIVE and DATA_LOADED active=true but no TECHNIQUE_REPAIR or PASS_RETARGET.

## Static binary evidence

The table at RVA 0x654D50 contains 14 material virtual entries. The following six point to preferred image base + 0, rather than executable function bodies:

| Slot | Virtual operation |
|---|---|
| 0x01 | Create |
| 0x02 | CopyMembers |
| 0x04 | ComputeCRC32 |
| 0x06 | GetFeature |
| 0x0C | SaveBinary |
| 0x0D | LoadBinary |

Ordinary PE base relocation turns these into the loaded DLL base, matching the crash target exactly.
Other slots have executable RVAs: 0=0x2AE5E0, 3=0x3BD770, 5=0x3BD7F0, 7=0x3BD830, 8=0x3BD840, 9=0x3BD890, A=0x3BD8C0, B=0x3BD930.
Disassembly at 0x2AE16F installs this local vftable on a newly allocated 0xB0-byte RGBTint material. At 0x2AE1D0 it calls SetMaterial with this instance.
This is strong evidence for an invalid virtual target during material assignment, before the existing rendering-technique repair can help. The precise engine virtual-call instruction cannot be proven without the matching game executable or a dump.
The original b7 build sources were not supplied. The compiler/linker cause of the zero-RVA entries is not established.

## 0.3.1 experimental workaround

At kDataLoaded, on 1.7.99/1.7.104 only:
1. Require a loaded skee64.dll with the exact timestamp/image size above.
2. Require all 14 local vtable entries to match the observed b7 RVAs.
3. Resolve the engine RGBTint material vtable through CommonLib's AE ID 254751.
4. Require the six donor entries to be executable addresses within SkyrimSE.exe.
5. Replace only the six invalid slots, using compare-and-exchange and rolling back on an installation failure.
6. Log RACEMENU_B7_REPAIRED count=6 on success, or SKIP/INACTIVE on refusal.

This uses the game's same material class, rather than inventing a replacement object layout. The other eight entries and all original rendering-repair thunks remain unchanged.
No RaceMenu archive or DLL on disk is modified or redistributed. Changes exist only in process memory until exit.

## Validation and limits

0.3.1 built on Windows x64 and passed DLL load/export/version/23-runtime Query tests.
AE ID 254751 is present in the real 1.7.99 format-5 database (RVA 0x1B40110).
The 1.7.104 database, live vtable replacement and in-game behavior have NOT been tested here.
Binary fingerprint checks deliberately decline other RaceMenu builds or already altered tables.
This is a targeted experimental workaround. It is not evidence that all RaceMenu CTDs or the reported CTD have been resolved.
