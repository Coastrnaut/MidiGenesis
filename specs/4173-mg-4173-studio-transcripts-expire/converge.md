# Converge: MG-4173 table (read only, no run; 2026-12-22, head before this note 32c5693303)

S = src/gui/provider_studio.cpp, T = src/qt/transcripts.cpp, PP = tests/qt/test_privacy_payload.cpp,
PS = tests/gui/test_provider_studio.cpp. "Asserted" = an assertion exists; nothing has run (T013 owed).

| Item | Code | Test (asserted) | Gap |
|---|---|---|---|
| FR-001 start, folder change | S:106, S:899-903 | PS:511 (start, second folder) | - |
| FR-002 after write, 60 min, no question | S:1151, S:100-104 | PS:511 (write with clock +7 d; timer name and interval) | timer firing itself not driven (interval asserted) |
| FR-003 retention 0 | T:142-143; S:843-865 | PP:305 (off store), PS:562 (set 0) | - |
| FR-004 ask first, decline keeps, no ask when nothing | S:843-866, S:282 | PS:562 | - |
| FR-005 note names, counts only | T:96-114 text(); S:868-875, S:906-919 | PP:342, PP:401, PS:511 | - |
| FR-006 undated stays (days > 0) | T:133-140 | PP:342 | - |
| FR-007 only studio transcripts | T:26-59, T:122-129, T:170-176 | PP:342 (foreign, sub-folder, outside, deleteAll) | links: excluded by NoSymLinks, not asserted (needs admin on Windows) |
| FR-008 no musical work | T lists only its folder | PP:342 (outside, .mid) | by construction |
| FR-009 no network | no network type in T or the S code paths | - | by construction |
| FR-010 no write over foreign | T:87-95 | PP:342 | - |
| SC-001 | T run() | PP:305, PS:511 | - |
| SC-002 | S:846-856 | PS:562 (2 files, then 1) | - |
| SC-003 | T:124-156 | PP:342, PP:401, PS:511 | - |
| SC-004 | T | PP:342 `unchanged()` | - |
| AC-1 planted no caller | S:106, 903, 1151, 103 | PS:511 | - |
| AC-2 | S:843-866 | PS:562 | - |
| AC-3 | T:128, 148-156; S:908-914 | PP:401 | - |
| AC-4 | T:59, 122-129 | PP:342 | - |

The analysis (findings and coverage) that held this table moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4173/analysis.md.
