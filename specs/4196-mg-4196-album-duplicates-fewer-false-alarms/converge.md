# Converge draft (writer): MG-4196 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T015 code plants). T012 is met in the code by reading (row summary studio_album_duplicates.cpp:100
and output description :85 name the level; docs/cli/README.md row names it); only the generated catalogue waits (joiner).
T014 (build and run) open. SC-006 is research's measurement, not a test of this branch.

| Item | Entry point, input -> visible result | Stored | Code | Test (gate tier) |
|---|---|---|---|---|
| FR-001, FR-002, FR-004, SC-001 | `studio album duplicates --project P --json` on an album with a contour-only pair -> pair and album `level: worth_a_look`, verdict flagged, flags listed | nothing (read) | album_duplicates.cpp:339-351 | core.album_dup_hints_contour, core.album_dup_hints_studio (in-process studio command); plant planted-4196-no-level.patch |
| FR-003 | `studio album findings --project P --json` -> "worth a look: contour resembles OTHER" | nothing | composer/album_findings.cpp:153; studio_album_findings.cpp:48-54 | core.album_dup_hints_studio, album findings tests |
| SC-002 | copy in another mode never clear | | | core.album_dup_hints_mode |
| FR-005, FR-007, SC-003 | album with a declared motif and a bent reprise -> masked entry `kind: bent`, pair clear; near-misses not masked | nothing | album_duplicates.cpp:180-219, :360, :412 | core.album_dup_hints_bent; plants planted-4196-no-bent.patch, planted-4196-near-miss.patch |
| FR-006, SC-004 | report without level or bent keeps its bytes | | | core.album_dup_hints_same, core.r6_album_dup_guard, cli.r6_album_duplicates |
| FR-008 readers | controls baseline (MG-2704 reads verdict), autonomous album | | album_duplicate_controls.cpp:262 | core.album_dup_controls |
| FR-009, SC-005 | | | | the five hint modes, each with its planted answer |
| FR-010 | | | | in-process studio + library, offline |
