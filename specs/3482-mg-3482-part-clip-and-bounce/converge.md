# Outside converge: MG-3482
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (6)
Skill result: tasks_appended (Phase 5, T008..T009)

Code: `exporter::makePartClip` src/export/part_clip.cpp:27-106 and `writePartClip` :108-114 (header
include/midigenesis/export/part_clip.h). Product callers: none. A search of src/ and include/ finds no caller of
`makePartClip`, `writePartClip` or `part_clip.h` outside these two files. The spec says on purpose that "A CLI or studio
action is not part of this feature; it can come with the split", but by the outside converge rule a caller reached only
from tests counts as "not reached".
Gate tests: `backlog.mg3482.ac01` and `backlog.mg3482.ac02` (tier_gate, both Passed in gate 2; tests/core/CMakeLists.txt:3129-3137,
source tests/core_standalone/mg3482_part_clip_check.cpp), calling the core functions directly.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | none; core only: part_clip.cpp:27 (request), :59 name, :108-110 "<name>.mid"/".wav" | not reached | backlog.mg3482.ac01 (tier_gate) | Passed | file names "Night Drive - bass - chorus.mid"/".wav" | ac01 (:83, :95) | not reached |
| FR-002 | core only: part_clip.cpp:61-81 notes starting in the section, shifted; tempo/metre at section start :66-69 | not reached | backlog.mg3482.ac01 | Passed | sequence name = clip name | ac01 (:89-106; read-back title :100) | not reached |
| FR-003 | core only: part_clip.cpp:83-104 solo render, lead-in silence, length lead-in + section + tail | not reached | backlog.mg3482.ac02 | Passed | none | ac02 (:142-169: 6 s and 4 s exact, silent lead-in, sound present, empty part silent, wav frames) | not reached |
| FR-004 | core only: part_clip.cpp:28-29 bad_time, :38/:42 part, :52-54 section (before any write) | not reached | backlog.mg3482.ac01; backlog.mg3482.ac02 | Passed | "the song has no part '...'", "two parts are named '...'", "the song has no section '...'", "lead-in and tail must be zero or more seconds" | codes only (ac01 :112-122, ac02 :169); message text and "nothing written" not checked | not reached; nothing-written not tested |
| FR-005 | structural: `song` is `const Composition&` (:27); no network or provider in the file; mg_core only (tests/core/CMakeLists.txt:3132) | n/a | backlog.mg3482.ac01/ac02 | Passed | none | n/a | - |
| SC-001 | as FR-002 | not reached | backlog.mg3482.ac01 | Passed | none | ac01 | not reached |
| SC-002 | as FR-003 | not reached | backlog.mg3482.ac02 | Passed | none | ac02 (two lead-in/tail choices) | not reached |
| SC-003 | n/a (process): the split (AC-3 clip record, AC-4 time to first result, surfaces) is named in spec.md Notes; no proposed id is written there ("new ids for the lead to allocate") | n/a | - | - | none | n/a | - |

## Gaps
1. FR-001: no product entry point calls the export (src/export/part_clip.cpp:27, :108 have no caller in src/). Task T008.
2. FR-002: clip notes proved only on the core function. Task T008.
3. FR-003: audition proved only on the core function. Task T008.
4. FR-004: refusals not reached from a product path, and the test checks only the error codes, not that nothing is
   written (tests/core_standalone/mg3482_part_clip_check.cpp:112-122). Also, `writePartClip` writes the .mid before the
   .wav (:111), so a failed .wav write leaves the .mid behind. Tasks T008, T009.
5. SC-001: as 2.
6. SC-002: as 3.
No money, privacy, lost-work or wrong-notes flag (the export only reads the song).
