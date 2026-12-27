# Converge: The score keeps or reports each key change (MG-3920), 2026-12-22 (redo)

Read: spec.md (US1/AC1-4, FR-001..005, SC-001..003, edge cases), plan.md, tasks.md (T001-T006), the code
src/export/package.cpp:490-511 (toMusicXml report loop) and the test tests/core_standalone/musicxml_keeps_or_reports_check.cpp
with its registration tests/core/CMakeLists.txt:2449-2450. Constitution: core change stays Qt-free; offline.

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 earlier change in a bar reported `dropped`, "replaced by a later key change in bar N" | package.cpp:502-507; test :85 (bar 5) | none |
| FR-002 same-signature change reported `changed`, "same signature as before; written as no change" | package.cpp:508-509; test :86 (bar 6, D lydian after D major) | none |
| FR-003 tempos, doubled notes, lengths stay in the score | test :69-74 (every tempo), :89-96 (2 copies, tied length 3840) | none |
| FR-004 score bytes unchanged, MIDI bytes unchanged | the loop only calls `drop(...)` (package.cpp:498-510), the score text starts after it (:511); score pins in musicxml_fidelity_check passed in the touched-area run (tasks.md T006 note) | none |
| FR-005 offline | the test calls toMusicXml and readMusicXml only | none |
| SC-001 every tempo, key, copy and length in the score or the report | test :69-96 (keys: :83-87, bar 3 written, bar 5 last written + first reported, bar 6 reported) | none |
| SC-002 planted `silent-key` refused | test :107-110 | none |
| SC-003 existing pins and export tests unchanged | touched-area run of 22 tests passed (tasks.md T006 note) | none |
| US1/AC1 two changes in one bar | package.cpp:502-507; test :84-85 | none |
| US1/AC2 same signature | package.cpp:508-509; test :86 | none |
| US1/AC3 tempos, doubled note, 2-bar note read back | test :69-74, :89-96 | none |
| US1/AC4 all changes shown: no key item, bytes of today | test :111-116 (plain song: no key_change item); bytes: FR-004 row | none |
| Edge: change after the last measure gets no second item | package.cpp:500 (`continue` for `k.bar >= bars`), existing item :491-494 | LOW: not driven by this test; the existing item is checked by tests/core_standalone/musicxml_fidelity_check.cpp:153 |
| Edge: three changes in one bar, the first two dropped | package.cpp:503-504 (each change with a later one in its bar) | LOW: the test plants two, not three |
| Edge: change at bar 1 always written | package.cpp:508 (`k.bar > 0`) | none |
| Edge: restating the key in force is `changed` | package.cpp:508 (same key element) | none |
| Edge: items are per song (track -1) | package.cpp:505, 509 (track -1) | none |

Outcome: converged. The two LOW rows are code paths the test does not drive; the requirement text is met by the code
named. No convergence task appended (tasks.md unchanged).
